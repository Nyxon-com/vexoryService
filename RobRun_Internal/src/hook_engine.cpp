#include "hook_engine.h"
#include "il2cpp.h"
#include <cstring>
#include <algorithm>

namespace rr::hooks {

namespace {

std::mutex g_hookMutex;
std::vector<DataSlotHook> g_dataHooks;
std::vector<InlineHookEntry> g_inlineHooks;

bool HasPrefixByte(uint8_t b) {
    switch (b) {
        case 0xF0: case 0xF2: case 0xF3:
        case 0x2E: case 0x36: case 0x3E: case 0x26: case 0x64: case 0x65:
        case 0x66: case 0x67:
            return true;
        default:
            return false;
    }
}

struct DecodedInsn {
    size_t len = 0;
    bool hasRipRel = false;
    size_t dispOffset = 0;
    bool isRelCallOrJmp = false;
    bool isRelJcc = false;
    size_t relImmOffset = 0;
    size_t relImmSize = 0;
};

// Minimal exact x64 instruction length & RIP-relative analyzer for prologues
DecodedInsn DecodeX64Insn(const uint8_t* p) {
    DecodedInsn res{};
    size_t idx = 0;
    bool opSize66 = false;
    bool addrSize67 = false;
    bool rexW = false;

    while (idx < 6 && HasPrefixByte(p[idx])) {
        if (p[idx] == 0x66) opSize66 = true;
        if (p[idx] == 0x67) addrSize67 = true;
        ++idx;
    }

    if ((p[idx] & 0xF0) == 0x40) {
        if (p[idx] & 0x08) rexW = true;
        ++idx;
    }

    uint8_t op = p[idx++];
    bool twoByte = false;
    if (op == 0x0F) {
        twoByte = true;
        op = p[idx++];
        if (op == 0x38 || op == 0x3A) {
            op = p[idx++];
        }
    }

    auto parseModRM = [&]() {
        uint8_t modrm = p[idx++];
        uint8_t mod = (modrm >> 6) & 3;
        uint8_t reg = (modrm >> 3) & 7;
        uint8_t rm = modrm & 7;

        if (mod != 3 && rm == 4) {
            uint8_t sib = p[idx++];
            uint8_t base = sib & 7;
            if (mod == 0 && base == 5) {
                idx += 4;
            }
        }
        if (mod == 0 && rm == 5) {
            res.hasRipRel = !addrSize67;
            res.dispOffset = idx;
            idx += 4;
        } else if (mod == 1) {
            idx += 1;
        } else if (mod == 2) {
            idx += 4;
        }
        return reg;
    };

    if (!twoByte) {
        if (op == 0x90 || op == 0xC3 || op == 0xCC || op == 0xC9 || op == 0xF4 || (op >= 0x50 && op <= 0x5F)) {
            res.len = idx;
            return res;
        }
        if (op >= 0xB0 && op <= 0xB7) { res.len = idx + 1; return res; }
        if (op >= 0xB8 && op <= 0xBF) { res.len = idx + (rexW ? 8 : (opSize66 ? 2 : 4)); return res; }
        if (op == 0x68) { res.len = idx + (opSize66 ? 2 : 4); return res; }
        if (op == 0x6A) { res.len = idx + 1; return res; }
        if (op == 0xE8 || op == 0xE9) {
            res.isRelCallOrJmp = true;
            res.relImmOffset = idx;
            res.relImmSize = 4;
            res.len = idx + 4;
            return res;
        }
        if (op == 0xEB || (op >= 0x70 && op <= 0x7F)) {
            res.isRelJcc = (op != 0xEB);
            res.isRelCallOrJmp = (op == 0xEB);
            res.relImmOffset = idx;
            res.relImmSize = 1;
            res.len = idx + 1;
            return res;
        }
        if (op == 0xA8) { res.len = idx + 1; return res; }
        if (op == 0xA9 || op == 0x05 || op == 0x25 || op == 0x3D || op == 0x2D || op == 0x35 || op == 0x0D || op == 0x1D) {
            res.len = idx + (opSize66 ? 2 : 4);
            return res;
        }
        if (op == 0x04 || op == 0x24 || op == 0x3C || op == 0x2C || op == 0x34 || op == 0x0C || op == 0x1C) {
            res.len = idx + 1;
            return res;
        }
        if (op == 0xC2) { res.len = idx + 2; return res; }

        // Standard ModR/M opcodes
        if (op == 0x80 || op == 0x82 || op == 0x83 || op == 0xC0 || op == 0xC1 || op == 0xC6) {
            parseModRM();
            res.len = idx + 1;
            return res;
        }
        if (op == 0x81 || op == 0xC7) {
            parseModRM();
            res.len = idx + (opSize66 ? 2 : 4);
            return res;
        }
        if (op == 0x69) {
            parseModRM();
            res.len = idx + (opSize66 ? 2 : 4);
            return res;
        }
        if (op == 0x6B) {
            parseModRM();
            res.len = idx + 1;
            return res;
        }
        if (op == 0xF6) {
            uint8_t reg = parseModRM();
            if (reg == 0 || reg == 1) idx += 1;
            res.len = idx;
            return res;
        }
        if (op == 0xF7) {
            uint8_t reg = parseModRM();
            if (reg == 0 || reg == 1) idx += (opSize66 ? 2 : 4);
            res.len = idx;
            return res;
        }
        // Generic single ModR/M form: 00-3B, 63, 84-8F, D0-D3, FE, FF
        parseModRM();
        res.len = idx;
        return res;
    } else {
        if (op >= 0x80 && op <= 0x8F) {
            res.isRelJcc = true;
            res.relImmOffset = idx;
            res.relImmSize = 4;
            res.len = idx + 4;
            return res;
        }
        if (op == 0x1F) { // nop dword ptr [rax]
            parseModRM();
            res.len = idx;
            return res;
        }
        if (op == 0xBA || op == 0x71 || op == 0x72 || op == 0x73 || op == 0xC4 || op == 0xC5 || op == 0xC6 || op == 0x3A) {
            parseModRM();
            res.len = idx + 1;
            return res;
        }
        parseModRM();
        res.len = idx;
        return res;
    }
}

void EmitAbsJump64(uint8_t* dst, uintptr_t target) {
    dst[0] = 0xFF;
    dst[1] = 0x25;
    *reinterpret_cast<uint32_t*>(dst + 2) = 0;
    *reinterpret_cast<uintptr_t*>(dst + 6) = target;
}

void EmitAbsCall64(uint8_t* dst, uintptr_t target) {
    // call [rip+2]; jmp $+10; dq target
    dst[0] = 0xFF; dst[1] = 0x15; *reinterpret_cast<uint32_t*>(dst + 2) = 2;
    dst[6] = 0xEB; dst[7] = 0x08;
    *reinterpret_cast<uintptr_t*>(dst + 8) = target;
}

void* AllocNearbyMemory(uintptr_t targetAddr, size_t size) {
    SYSTEM_INFO si{};
    GetSystemInfo(&si);
    uintptr_t minAddr = targetAddr > 0x70000000ULL ? (targetAddr - 0x70000000ULL) : reinterpret_cast<uintptr_t>(si.lpMinimumApplicationAddress);
    uintptr_t maxAddr = targetAddr + 0x70000000ULL;
    uintptr_t addr = (targetAddr & ~static_cast<uintptr_t>(si.dwAllocationGranularity - 1));

    for (uintptr_t off = si.dwAllocationGranularity; off < 0x70000000ULL; off += si.dwAllocationGranularity) {
        if (addr > minAddr + off) {
            void* p = VirtualAlloc(reinterpret_cast<void*>(addr - off), size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
            if (p) return p;
        }
        if (addr + off < maxAddr) {
            void* p = VirtualAlloc(reinterpret_cast<void*>(addr + off), size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
            if (p) return p;
        }
    }
    return VirtualAlloc(nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
}

void RestoreDataSlotLocked(const DataSlotHook& hook) {
    if (!hook.slot) return;
    MEMORY_BASIC_INFORMATION mbi{};
    const bool alreadyWritable =
        VirtualQuery(hook.slot, &mbi, sizeof(mbi)) &&
        mbi.State == MEM_COMMIT &&
        !(mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) &&
        ((mbi.Protect & (PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0);
    if (alreadyWritable) {
        InterlockedExchangePointer(hook.slot, hook.original);
    } else {
        DWORD oldProt = 0;
        if (VirtualProtect(hook.slot, sizeof(void*), PAGE_READWRITE, &oldProt)) {
            InterlockedExchangePointer(hook.slot, hook.original);
            VirtualProtect(hook.slot, sizeof(void*), oldProt, &oldProt);
        }
    }
}

} // namespace

bool TryReadPointerSlot(void** slotAddr, void** outOrig) {
    return rr::il2cpp::SafeReadPtr(slotAddr, outOrig);
}

bool InstallPointerHook(void** slotAddr, void* replacement, void** outOrig) {
    if (!slotAddr || !replacement) return false;
    std::lock_guard<std::mutex> lock(g_hookMutex);

    for (const auto& h : g_dataHooks) {
        if (h.slot == slotAddr) {
            if (h.replacement != replacement) return false;
            if (outOrig) *outOrig = h.original;
            return true;
        }
    }

    void* orig = nullptr;
    if (!TryReadPointerSlot(slotAddr, &orig)) {
        return false;
    }

    MEMORY_BASIC_INFORMATION mbi{};
    const bool alreadyWritable =
        VirtualQuery(slotAddr, &mbi, sizeof(mbi)) &&
        mbi.State == MEM_COMMIT &&
        !(mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) &&
        ((mbi.Protect & (PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0);

    if (alreadyWritable) {
        InterlockedExchangePointer(slotAddr, replacement);
    } else {
        DWORD oldProt = 0;
        if (!VirtualProtect(slotAddr, sizeof(void*), PAGE_READWRITE, &oldProt))
            return false;
        InterlockedExchangePointer(slotAddr, replacement);
        VirtualProtect(slotAddr, sizeof(void*), oldProt, &oldProt);
    }

    if (outOrig) *outOrig = orig;
    g_dataHooks.push_back(DataSlotHook{ slotAddr, orig, replacement });
    return true;
}

bool RemovePointerHooksForDetour(void* replacement) {
    if (!replacement) return false;
    std::lock_guard<std::mutex> lock(g_hookMutex);
    bool removedAny = false;
    for (size_t i = g_dataHooks.size(); i > 0; --i) {
        const size_t idx = i - 1;
        if (g_dataHooks[idx].replacement != replacement) continue;
        RestoreDataSlotLocked(g_dataHooks[idx]);
        g_dataHooks.erase(g_dataHooks.begin() + static_cast<ptrdiff_t>(idx));
        removedAny = true;
    }
    return removedAny;
}

bool InstallIatHook(HMODULE mod, const char* importDll, const char* procName, void* replacement, void** outOrig) {
    if (!mod || !importDll || !procName || !replacement) return false;
    auto base = reinterpret_cast<uintptr_t>(mod);
    auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
    auto nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return false;

    const auto& impDir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (impDir.VirtualAddress == 0) return false;

    auto desc = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(base + impDir.VirtualAddress);
    for (; desc->Name != 0; ++desc) {
        const char* dllName = reinterpret_cast<const char*>(base + desc->Name);
        if (_stricmp(dllName, importDll) != 0) continue;

        auto origThunk = reinterpret_cast<const IMAGE_THUNK_DATA64*>(
            base + (desc->OriginalFirstThunk ? desc->OriginalFirstThunk : desc->FirstThunk));
        auto iatThunk = reinterpret_cast<IMAGE_THUNK_DATA64*>(base + desc->FirstThunk);

        for (; origThunk->u1.AddressOfData != 0; ++origThunk, ++iatThunk) {
            if (IMAGE_SNAP_BY_ORDINAL64(origThunk->u1.Ordinal)) continue;
            auto ibn = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(base + origThunk->u1.AddressOfData);
            if (strcmp(ibn->Name, procName) == 0) {
                return InstallPointerHook(reinterpret_cast<void**>(&iatThunk->u1.Function), replacement, outOrig);
            }
        }
    }
    return false;
}

bool InstallInlineHook(uintptr_t targetAddr, void* replacement, void** outTrampoline) {
    if (!targetAddr || !replacement) return false;
    std::lock_guard<std::mutex> lock(g_hookMutex);

    // Dedup first (mirrors the pointer hook): a different detour on the same
    // target is a hard conflict, never a silent success with the wrong
    // trampoline; an inactive entry cannot report success.
    for (const auto& h : g_inlineHooks) {
        if (h.target == targetAddr) {
            if (h.detour != replacement || !h.active) return false;
            if (outTrampoline) *outTrampoline = h.trampoline;
            return true;
        }
    }

    MEMORY_BASIC_INFORMATION memory{};
    if (!VirtualQuery(reinterpret_cast<void*>(targetAddr), &memory, sizeof(memory)) ||
        memory.State != MEM_COMMIT || (memory.Protect & (PAGE_GUARD | PAGE_NOACCESS)) ||
        !(memory.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) ||
        targetAddr + 32 > reinterpret_cast<uintptr_t>(memory.BaseAddress) + memory.RegionSize)
        return false;

    const uint8_t* code = reinterpret_cast<const uint8_t*>(targetAddr);
    size_t stolen = 0;
    std::vector<DecodedInsn> insns;
    while (stolen < 14 && stolen < 28) {
        DecodedInsn di = DecodeX64Insn(code + stolen);
        if (di.len == 0 || di.len > 15) return false;
        // Do not overwrite a neighbouring function when this entry point is tiny.
        if (code[stolen] == 0xC3 || code[stolen] == 0xC2 || code[stolen] == 0xCC ||
            code[stolen] == 0xC4 || code[stolen] == 0xC5 || code[stolen] == 0x62) return false;
        insns.push_back(di);
        stolen += di.len;
    }
    if (stolen < 14 || stolen > 32) return false;

    void* trampMem = AllocNearbyMemory(targetAddr, 256);
    if (!trampMem) return false;
    uint8_t* tramp = reinterpret_cast<uint8_t*>(trampMem);

    InlineHookEntry entry{};
    entry.target = targetAddr;
    entry.detour = replacement;
    entry.trampoline = trampMem;
    entry.stolenSize = stolen;
    memcpy(entry.origBytes, code, stolen);

    // Emit relocated prologue into trampoline
    size_t relocatedOffsets[32]{};
    size_t plannedSrc = 0;
    size_t plannedDst = 0;
    for (const auto& di : insns) {
        relocatedOffsets[plannedSrc] = plannedDst;
        plannedDst += di.isRelJcc ? 16 : (di.isRelCallOrJmp ?
            (code[plannedSrc] == 0xE8 ? 16 : 14) : di.len);
        plannedSrc += di.len;
    }
    if (plannedDst + 14 > 256) {
        VirtualFree(trampMem, 0, MEM_RELEASE);
        return false;
    }
    size_t srcOff = 0;
    size_t dstOff = 0;
    for (const auto& di : insns) {
        uintptr_t srcInsnAddr = targetAddr + srcOff;
        if (di.isRelCallOrJmp || di.isRelJcc) {
            int64_t rel = (di.relImmSize == 4)
                ? *reinterpret_cast<const int32_t*>(code + srcOff + di.relImmOffset)
                : *reinterpret_cast<const int8_t*>(code + srcOff + di.relImmOffset);
            uintptr_t absDest = static_cast<uintptr_t>(static_cast<int64_t>(srcInsnAddr + di.len) + rel);
            if (absDest >= targetAddr && absDest < targetAddr + stolen) {
                size_t targetOffset = static_cast<size_t>(absDest - targetAddr);
                size_t boundary = 0;
                for (const auto& instruction : insns) {
                    if (boundary == targetOffset) break;
                    boundary += instruction.len;
                }
                if (boundary != targetOffset) {
                    VirtualFree(trampMem, 0, MEM_RELEASE);
                    return false;
                }
                absDest = reinterpret_cast<uintptr_t>(tramp) + relocatedOffsets[targetOffset];
            }
            if (di.isRelJcc) {
                uint8_t condition = code[srcOff + di.relImmOffset - 1] & 0x0F;
                tramp[dstOff] = static_cast<uint8_t>(0x70 | (condition ^ 1));
                tramp[dstOff + 1] = 14;
                EmitAbsJump64(tramp + dstOff + 2, absDest);
                dstOff += 16;
            } else if (code[srcOff] == 0xE8) {
                EmitAbsCall64(tramp + dstOff, absDest);
                dstOff += 16;
            } else {
                EmitAbsJump64(tramp + dstOff, absDest);
                dstOff += 14;
            }
        } else if (di.hasRipRel) {
            memcpy(tramp + dstOff, code + srcOff, di.len);
            int32_t origDisp = *reinterpret_cast<const int32_t*>(code + srcOff + di.dispOffset);
            uintptr_t absTarget = static_cast<uintptr_t>(static_cast<int64_t>(srcInsnAddr + di.len) + origDisp);
            int64_t newDisp = static_cast<int64_t>(absTarget) - static_cast<int64_t>(reinterpret_cast<uintptr_t>(tramp + dstOff) + di.len);
            if (newDisp >= INT32_MIN && newDisp <= INT32_MAX) {
                *reinterpret_cast<int32_t*>(tramp + dstOff + di.dispOffset) = static_cast<int32_t>(newDisp);
            } else {
                VirtualFree(trampMem, 0, MEM_RELEASE);
                return false;
            }
            dstOff += di.len;
        } else {
            memcpy(tramp + dstOff, code + srcOff, di.len);
            dstOff += di.len;
        }
        srcOff += di.len;
    }

    EmitAbsJump64(tramp + dstOff, targetAddr + stolen);

    // Enforce W^X on trampoline memory before publishing it.
    DWORD trampOldProt = 0;
    if (!VirtualProtect(trampMem, 256, PAGE_EXECUTE_READ, &trampOldProt)) {
        VirtualFree(trampMem, 0, MEM_RELEASE);
        return false;
    }

    DWORD oldProt = 0;
    if (!VirtualProtect(reinterpret_cast<void*>(targetAddr), stolen, PAGE_EXECUTE_READWRITE, &oldProt)) {
        VirtualFree(trampMem, 0, MEM_RELEASE);
        return false;
    }
    uint8_t patch[32]{};
    memset(patch, 0x90, stolen);
    EmitAbsJump64(patch, reinterpret_cast<uintptr_t>(replacement));
    // Publish the original before another thread can enter the detour.
    if (outTrampoline) *outTrampoline = trampMem;
    FlushInstructionCache(GetCurrentProcess(), trampMem, 256);
    memcpy(reinterpret_cast<void*>(targetAddr), patch, stolen);
    VirtualProtect(reinterpret_cast<void*>(targetAddr), stolen, oldProt, &oldProt);
    FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(targetAddr), stolen);
    FlushInstructionCache(GetCurrentProcess(), trampMem, 256);

    entry.active = true;
    g_inlineHooks.push_back(entry);
    return true;
}

void RemoveAllHooks(bool releaseTrampolines) {
    std::lock_guard<std::mutex> lock(g_hookMutex);

    for (auto it = g_inlineHooks.rbegin(); it != g_inlineHooks.rend(); ++it) {
        if (!it->active) continue;
        DWORD oldProt = 0;
        if (VirtualProtect(reinterpret_cast<void*>(it->target), it->stolenSize, PAGE_EXECUTE_READWRITE, &oldProt)) {
            memcpy(reinterpret_cast<void*>(it->target), it->origBytes, it->stolenSize);
            VirtualProtect(reinterpret_cast<void*>(it->target), it->stolenSize, oldProt, &oldProt);
            FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(it->target), it->stolenSize);
        }
        if (releaseTrampolines && it->trampoline) VirtualFree(it->trampoline, 0, MEM_RELEASE);
    }
    g_inlineHooks.clear();

    for (auto it = g_dataHooks.rbegin(); it != g_dataHooks.rend(); ++it) {
        RestoreDataSlotLocked(*it);
    }
    g_dataHooks.clear();
}

} // namespace rr::hooks

#pragma once
#include "diagnostics.h"
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>

#ifdef RR_QUIET_DIAGNOSTICS
// Production DLL: no crash-report strings, VEH or unhandled-exception filter
// are compiled into the mapped image. Diagnostic test builds keep the full
// implementation below.
namespace rr::crash {
inline void EnsureFilter() {}
inline void Install() {}
inline void BeginSession(const char*) {}
inline void EndSession(LPVOID) {}
} // namespace rr::crash
#else

// Crash diagnostics that survive manual mapping (no CRT/TLS, no dbghelp).
// Everything is raw Win32 + ntdll unwind helpers and writes to the same log
// file as diagnostics::Log, bypassing silentDiagnostics.
//
// What a crash section contains:
//   - exception code/flags/address resolved to module+offset
//   - nested exception records and ExceptionInformation (AV read/write/fault addr)
//   - full register dump + instruction bytes at RIP
//   - x64 stack walk (RtlLookupFunctionEntry/RtlVirtualUnwind) up to 24 frames
//   - raw stack words at RSP
//   - module bases, session/build info, thread ids and runtime counters
//   - last first-chance fault-like exceptions, last 64 runtime markers, last
//     48 log messages (captured in memory even when disk logging is silent)

namespace rr::crash {

inline constexpr DWORD kCodeAccessViolation = 0xC0000005u;
inline constexpr DWORD kCodeInPageError = 0xC0000006u;
inline constexpr DWORD kCodeIllegalInstruction = 0xC000001Du;
inline constexpr DWORD kCodePrivInstruction = 0xC0000096u;
inline constexpr DWORD kCodeDatatypeMisalignment = 0x80000002u;
inline constexpr DWORD kCodeIntDivideByZero = 0xC0000094u;
inline constexpr DWORD kCodeIntOverflow = 0xC0000095u;
inline constexpr DWORD kCodeFloatDivideByZero = 0xC000008Eu;
inline constexpr DWORD kCodeStackOverflow = 0xC00000FDu;
inline constexpr DWORD kCodeStackBufferOverrun = 0xC0000409u;
inline constexpr DWORD kCodeHeapCorruption = 0xC0000374u;

struct OsVersionInfoW {
    ULONG size;
    ULONG major;
    ULONG minor;
    ULONG build;
    ULONG platform;
    WCHAR csd[128];
};

using FnRtlGetVersion = LONG(WINAPI*)(OsVersionInfoW*);
using FnRtlLookupFunctionEntry = PRUNTIME_FUNCTION(WINAPI*)(DWORD64, PDWORD64, PUNWIND_HISTORY_TABLE);
using FnRtlVirtualUnwind = PVOID(WINAPI*)(ULONG, DWORD64, DWORD64, PRUNTIME_FUNCTION, PCONTEXT,
                                          PVOID*, PDWORD64, PKNONVOLATILE_CONTEXT_POINTERS);

inline uintptr_t g_selfBase = 0;
inline size_t g_selfSize = 0x800000;
inline uintptr_t g_exeBase = 0;
inline FnRtlGetVersion g_getVersion = nullptr;
inline FnRtlLookupFunctionEntry g_lookup = nullptr;
inline FnRtlVirtualUnwind g_unwind = nullptr;
inline PVOID g_veh = nullptr;
inline volatile LONG g_installed = 0;
inline volatile LONG g_sessionStarted = 0;
inline volatile LONG g_reportLock = 0;
inline volatile ULONGLONG g_filterArmedMs = 0;

inline constexpr LONG kFirstChanceRingSize = 16;
struct FirstChanceEntry {
    ULONGLONG ms;
    DWORD tid;
    DWORD code;
    uintptr_t address;
};
inline FirstChanceEntry g_firstChance[kFirstChanceRingSize]{};
inline volatile LONG g_firstChanceSeq = 0;

inline bool IsFaultLike(DWORD code) {
    switch (code) {
    case kCodeAccessViolation:
    case kCodeInPageError:
    case kCodeIllegalInstruction:
    case kCodePrivInstruction:
    case kCodeDatatypeMisalignment:
    case kCodeIntDivideByZero:
    case kCodeIntOverflow:
    case kCodeFloatDivideByZero:
    case kCodeStackOverflow:
    case kCodeStackBufferOverrun:
    case kCodeHeapCorruption:
        return true;
    default:
        return false;
    }
}

inline void RecordFirstChance(DWORD code, uintptr_t address) {
    if (!IsFaultLike(code)) return;
    const LONG seq = InterlockedIncrement(&g_firstChanceSeq) - 1;
    FirstChanceEntry& entry = g_firstChance[seq % kFirstChanceRingSize];
    entry.ms = GetTickCount64();
    entry.tid = GetCurrentThreadId();
    entry.code = code;
    entry.address = address;
}

inline bool SameAllocation(uintptr_t addr, uintptr_t base) {
    if (!base) return false;
    MEMORY_BASIC_INFORMATION mbi{};
    if (VirtualQuery(reinterpret_cast<LPCVOID>(addr), &mbi, sizeof(mbi)) != sizeof(mbi)) return false;
    return reinterpret_cast<uintptr_t>(mbi.AllocationBase) == base;
}

inline bool SafeReadable(uintptr_t addr, size_t size) {
    if (!addr || size == 0) return false;
    MEMORY_BASIC_INFORMATION mbi{};
    if (VirtualQuery(reinterpret_cast<LPCVOID>(addr), &mbi, sizeof(mbi)) != sizeof(mbi)) return false;
    if (mbi.State != MEM_COMMIT) return false;
    if (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) return false;
    const uintptr_t regionEnd = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
    if (addr > regionEnd || size > regionEnd - addr) return false;
    return true;
}

inline void WideToUtf8(const wchar_t* src, char* dst, size_t dstSize) {
    if (!dst || dstSize == 0) return;
    size_t out = 0;
    if (src && src[0]) {
        for (size_t i = 0; src[i] && out + 1 < dstSize; ++i) {
            const wchar_t c = src[i];
            dst[out++] = (c >= 0x20 && c < 0x7F) ? static_cast<char>(c) : '?';
        }
    }
    dst[out] = '\0';
}

inline void DescribeAddress(uintptr_t addr, char* out, size_t outSize) {
    if (!out || outSize == 0) return;
    if (addr == 0) {
        snprintf(out, outSize, "null");
        return;
    }
    if (g_selfBase && addr >= g_selfBase && addr - g_selfBase < g_selfSize) {
        snprintf(out, outSize, "RobRunInternal.dll+0x%llX",
                 static_cast<unsigned long long>(addr - g_selfBase));
        return;
    }
    struct KnownModule {
        uintptr_t base;
        const char* name;
    };
    const KnownModule known[] = {
        { g_status.gameAssemblyBase, "GameAssembly.dll" },
        { g_status.dxgiBase, "dxgi.dll" },
        { g_status.unityPlayerBase, "UnityPlayer.dll" },
        { g_status.eosSdkBase, "EOSSDK.dll" },
        { g_exeBase, "ROB RUN.exe" },
    };
    for (const auto& module : known) {
        if (!module.base) continue;
        if (SameAllocation(addr, module.base)) {
            snprintf(out, outSize, "%s+0x%llX", module.name,
                     static_cast<unsigned long long>(addr - module.base));
            return;
        }
    }
    static const wchar_t* const kModules[] = {
        L"dxgi.dll", L"d3d11.dll", L"d3d12.dll", L"UnityPlayer.dll", L"GameAssembly.dll",
        L"user32.dll", L"ntdll.dll", L"kernel32.dll", L"win32u.dll", L"gdi32.dll",
        L"dcomp.dll", L"EOSSDK-Win64-Shipping.dll",
    };
    for (const wchar_t* module : kModules) {
        HMODULE handle = GetModuleHandleW(module);
        if (!handle) continue;
        const uintptr_t base = reinterpret_cast<uintptr_t>(handle);
        if (SameAllocation(addr, base)) {
            char name[64]{};
            WideToUtf8(module, name, sizeof(name));
            snprintf(out, outSize, "%s+0x%llX", name,
                     static_cast<unsigned long long>(addr - base));
            return;
        }
    }
    MEMORY_BASIC_INFORMATION mbi{};
    if (VirtualQuery(reinterpret_cast<LPCVOID>(addr), &mbi, sizeof(mbi)) == sizeof(mbi)) {
        const uintptr_t alloc = reinterpret_cast<uintptr_t>(mbi.AllocationBase);
        if (mbi.Type == MEM_IMAGE && alloc) {
            snprintf(out, outSize, "image@0x%llX+0x%llX(prot=0x%X)",
                     static_cast<unsigned long long>(alloc),
                     static_cast<unsigned long long>(addr - alloc), mbi.Protect);
        } else {
            snprintf(out, outSize, "mem@0x%llX+0x%llX(type=0x%X,prot=0x%X,state=0x%X)",
                     static_cast<unsigned long long>(alloc),
                     static_cast<unsigned long long>(addr - alloc),
                     mbi.Type, mbi.Protect, mbi.State);
        }
        return;
    }
    snprintf(out, outSize, "0x%llX(unmapped)", static_cast<unsigned long long>(addr));
}

inline void DumpContext(const CONTEXT* ctx) {
    if (!ctx) return;
    char line[1024]{};
    snprintf(line, sizeof(line),
             "CRASH ctx rip=0x%016llX rsp=0x%016llX rbp=0x%016llX rflags=0x%08lX cs=0x%04lX ss=0x%04lX",
             static_cast<unsigned long long>(ctx->Rip), static_cast<unsigned long long>(ctx->Rsp),
             static_cast<unsigned long long>(ctx->Rbp), static_cast<unsigned long>(ctx->EFlags),
             static_cast<unsigned long>(ctx->SegCs), static_cast<unsigned long>(ctx->SegSs));
    diagnostics::WriteFaultLine(line);
    snprintf(line, sizeof(line),
             "CRASH regs rax=0x%016llX rbx=0x%016llX rcx=0x%016llX rdx=0x%016llX",
             static_cast<unsigned long long>(ctx->Rax), static_cast<unsigned long long>(ctx->Rbx),
             static_cast<unsigned long long>(ctx->Rcx), static_cast<unsigned long long>(ctx->Rdx));
    diagnostics::WriteFaultLine(line);
    snprintf(line, sizeof(line),
             "CRASH regs rsi=0x%016llX rdi=0x%016llX r8=0x%016llX r9=0x%016llX",
             static_cast<unsigned long long>(ctx->Rsi), static_cast<unsigned long long>(ctx->Rdi),
             static_cast<unsigned long long>(ctx->R8), static_cast<unsigned long long>(ctx->R9));
    diagnostics::WriteFaultLine(line);
    snprintf(line, sizeof(line),
             "CRASH regs r10=0x%016llX r11=0x%016llX r12=0x%016llX r13=0x%016llX",
             static_cast<unsigned long long>(ctx->R10), static_cast<unsigned long long>(ctx->R11),
             static_cast<unsigned long long>(ctx->R12), static_cast<unsigned long long>(ctx->R13));
    diagnostics::WriteFaultLine(line);
    snprintf(line, sizeof(line),
             "CRASH regs r14=0x%016llX r15=0x%016llX dr0=0x%016llX dr1=0x%016llX dr2=0x%016llX dr3=0x%016llX dr6=0x%016llX dr7=0x%016llX",
             static_cast<unsigned long long>(ctx->R14), static_cast<unsigned long long>(ctx->R15),
             static_cast<unsigned long long>(ctx->Dr0), static_cast<unsigned long long>(ctx->Dr1),
             static_cast<unsigned long long>(ctx->Dr2), static_cast<unsigned long long>(ctx->Dr3),
             static_cast<unsigned long long>(ctx->Dr6), static_cast<unsigned long long>(ctx->Dr7));
    diagnostics::WriteFaultLine(line);

    // Instruction bytes at RIP (helps identify the exact instruction/opcode).
    uint8_t code[16]{};
    size_t codeLen = 0;
    const uintptr_t rip = static_cast<uintptr_t>(ctx->Rip);
    while (codeLen < sizeof(code) && SafeReadable(rip + codeLen, 1)) {
        code[codeLen] = *reinterpret_cast<const uint8_t*>(rip + codeLen);
        ++codeLen;
    }
    if (codeLen) {
        char hex[3 * sizeof(code) + 1]{};
        size_t pos = 0;
        for (size_t i = 0; i < codeLen && pos + 3 < sizeof(hex); ++i)
            pos += static_cast<size_t>(snprintf(hex + pos, sizeof(hex) - pos, "%02X ", code[i]));
        snprintf(line, sizeof(line), "CRASH bytes@rip(%zu): %s", codeLen, hex);
        diagnostics::WriteFaultLine(line);
    }
}

inline void DumpStack(const CONTEXT* ctx) {
    if (!ctx) return;
    const NT_TIB* tib = reinterpret_cast<const NT_TIB*>(NtCurrentTeb());
    const uintptr_t stackBase = reinterpret_cast<uintptr_t>(tib->StackBase);
    const uintptr_t stackLimit = reinterpret_cast<uintptr_t>(tib->StackLimit);
    char desc[192]{};
    char line[1024]{};

    // Raw stack words at RSP.
    const uintptr_t rsp0 = static_cast<uintptr_t>(ctx->Rsp);
    if (rsp0 >= stackLimit && rsp0 + 8 * 16 <= stackBase) {
        char words[16 * 18 + 1]{};
        size_t pos = 0;
        for (int i = 0; i < 16; ++i) {
            const unsigned long long value = *reinterpret_cast<const unsigned long long*>(rsp0 + i * 8);
            pos += static_cast<size_t>(snprintf(words + pos, sizeof(words) - pos, " %016llX", value));
        }
        snprintf(line, sizeof(line), "CRASH stack@rsp: %s", words);
        diagnostics::WriteFaultLine(line);
    }

    CONTEXT cursor = *ctx;
    for (int frame = 0; frame < 24; ++frame) {
        const uintptr_t rip = static_cast<uintptr_t>(cursor.Rip);
        if (!rip) break;
        DescribeAddress(rip, desc, sizeof(desc));
        snprintf(line, sizeof(line),
                 "CRASH frame[%02d] rip=0x%016llX %s rsp=0x%016llX rbp=0x%016llX",
                 frame, static_cast<unsigned long long>(rip), desc,
                 static_cast<unsigned long long>(cursor.Rsp),
                 static_cast<unsigned long long>(cursor.Rbp));
        diagnostics::WriteFaultLine(line);

        if (!g_lookup || !g_unwind) break;
        DWORD64 imageBase = 0;
        UNWIND_HISTORY_TABLE history{};
        PRUNTIME_FUNCTION fn = g_lookup(cursor.Rip, &imageBase, &history);
        if (fn) {
            PVOID handlerData = nullptr;
            ULONG64 establisher = 0;
            g_unwind(UNW_FLAG_NHANDLER, imageBase, cursor.Rip, fn, &cursor,
                     &handlerData, &establisher, nullptr);
        } else {
            const uintptr_t rsp = static_cast<uintptr_t>(cursor.Rsp);
            if (rsp < stackLimit || rsp + 8 > stackBase) break;
            cursor.Rip = *reinterpret_cast<const unsigned long long*>(rsp);
            cursor.Rsp = rsp + 8;
        }
        const uintptr_t nextRsp = static_cast<uintptr_t>(cursor.Rsp);
        if (nextRsp < stackLimit || nextRsp > stackBase) break;
    }
}

inline void DumpFirstChance() {
    const LONG seq = g_firstChanceSeq;
    const LONG count = seq < kFirstChanceRingSize ? seq : kFirstChanceRingSize;
    if (count <= 0) return;
    const ULONGLONG now = GetTickCount64();
    char desc[192]{};
    char line[512]{};
    diagnostics::WriteFaultLine("CRASH first-chance faults (oldest..newest):");
    for (LONG i = 0; i < count; ++i) {
        const LONG idx = (seq - count + i) % kFirstChanceRingSize;
        const FirstChanceEntry entry = g_firstChance[idx];
        DescribeAddress(entry.address, desc, sizeof(desc));
        const ULONGLONG ago = entry.ms <= now ? now - entry.ms : 0;
        snprintf(line, sizeof(line), "CRASH first-chance[%ld] ago_ms=%llu tid=%lu code=0x%08lX at=0x%llX %s",
                 i, static_cast<unsigned long long>(ago), static_cast<unsigned long>(entry.tid),
                 entry.code, static_cast<unsigned long long>(entry.address), desc);
        diagnostics::WriteFaultLine(line);
    }
}

inline void DumpMarkers() {
    const LONG seq = diagnostics::g_markerRingSeq;
    const LONG count = seq < diagnostics::kMarkerRingSize ? seq : diagnostics::kMarkerRingSize;
    if (count <= 0) return;
    const ULONGLONG now = GetTickCount64();
    char line[256]{};
    diagnostics::WriteFaultLine("CRASH recent markers (oldest..newest):");
    for (LONG i = 0; i < count; ++i) {
        const LONG idx = (seq - count + i) % diagnostics::kMarkerRingSize;
        const diagnostics::MarkerRingEntry entry = diagnostics::g_markerRing[idx];
        const ULONGLONG ago = entry.ms <= now ? now - entry.ms : 0;
        snprintf(line, sizeof(line), "CRASH marker[%ld] ago_ms=%llu tid=%lu mark=0x%lX",
                 i, static_cast<unsigned long long>(ago), static_cast<unsigned long>(entry.tid),
                 entry.value);
        diagnostics::WriteFaultLine(line);
    }
}

inline void DumpRecentLog(LONG maxEntries) {
    const LONG seq = diagnostics::g_logRingSeq;
    LONG count = seq < diagnostics::kLogRingSize ? seq : diagnostics::kLogRingSize;
    if (count > maxEntries) count = maxEntries;
    if (count <= 0) return;
    const ULONGLONG now = GetTickCount64();
    char line[512]{};
    diagnostics::WriteFaultLine("CRASH recent-log (oldest..newest):");
    for (LONG i = 0; i < count; ++i) {
        const LONG idx = (seq - count + i) % diagnostics::kLogRingSize;
        const diagnostics::LogRingEntry entry = diagnostics::g_logRing[idx];
        char text[diagnostics::kLogRingText]{};
        for (size_t k = 0; k + 1 < sizeof(text) && entry.text[k]; ++k) {
            const char c = entry.text[k];
            text[k] = (c == '\r' || c == '\n') ? ' ' : c;
        }
        const ULONGLONG ago = entry.ms <= now ? now - entry.ms : 0;
        snprintf(line, sizeof(line), "CRASH log[%ld] ago_ms=%llu tid=%lu %s",
                 i, static_cast<unsigned long long>(ago), static_cast<unsigned long>(entry.tid), text);
        diagnostics::WriteFaultLine(line);
    }
}

inline void WriteState(const char* prefix) {
    char line[1024]{};
    const ULONGLONG now = GetTickCount64();
    const ULONGLONG lastMain = g_status.lastMainThreadTickMs.load(std::memory_order_relaxed);
    const ULONGLONG mainAge = lastMain && lastMain <= now ? now - lastMain : 0;
    snprintf(line, sizeof(line),
             "%s state build=%s/%s pid=%lu prot=%d dll=%d init=%d present=%llu mainTick=%llu "
             "mainTid=%lu mainAge_ms=%llu updateHook=%d dxgiHook=%d aimHooks=%d local=%d entities=%d "
             "rendered=%u skeletons=%u camSync=%d menu=%d aim=%d silent=%d esp=%d reveal=%d",
             prefix, kRuntimeVersion, kRuntimeRevision, static_cast<unsigned long>(GetCurrentProcessId()),
             g_cfg.protectedLaunch ? 1 : 0, g_selfBase ? 1 : 0, g_status.gameAssemblyBase ? 1 : 0,
             static_cast<unsigned long long>(g_status.presentCount.load(std::memory_order_relaxed)),
             static_cast<unsigned long long>(g_status.mainTickCount.load(std::memory_order_relaxed)),
             static_cast<unsigned long>(g_status.mainThreadId.load(std::memory_order_relaxed)),
             static_cast<unsigned long long>(mainAge),
             g_status.unityUpdateHookActive ? 1 : 0, g_status.dxgiHookActive ? 1 : 0,
             g_status.aimHooksActive ? 1 : 0, g_status.hasLocalPlayer ? 1 : 0,
             g_status.espEntityCount,
             g_status.espRenderedCount.load(std::memory_order_relaxed),
             g_status.espSkeletonCount.load(std::memory_order_relaxed),
             g_status.espCameraSynchronized.load(std::memory_order_relaxed) ? 1 : 0,
             g_cfg.menuOpen ? 1 : 0, g_cfg.aimbotEnabled ? 1 : 0,
             g_cfg.silentAimEnabled ? 1 : 0, g_cfg.espEnabled ? 1 : 0,
             g_cfg.instantLootReveal ? 1 : 0);
    diagnostics::WriteFaultLine(line);
}

inline void WriteModules() {
    char line[1024]{};
    char exePath[MAX_PATH]{};
    wchar_t wideExe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, wideExe, MAX_PATH);
    WideToUtf8(wideExe, exePath, sizeof(exePath));
    snprintf(line, sizeof(line),
             "CRASH modules self=0x%llX+0x%llX exe=0x%llX gameAssembly=0x%llX dxgi=0x%llX unityPlayer=0x%llX eos=0x%llX",
             static_cast<unsigned long long>(g_selfBase),
             static_cast<unsigned long long>(g_selfSize),
             static_cast<unsigned long long>(g_exeBase),
             static_cast<unsigned long long>(g_status.gameAssemblyBase),
             static_cast<unsigned long long>(g_status.dxgiBase),
             static_cast<unsigned long long>(g_status.unityPlayerBase),
             static_cast<unsigned long long>(g_status.eosSdkBase));
    diagnostics::WriteFaultLine(line);
    snprintf(line, sizeof(line), "CRASH process exe=%s", exePath);
    diagnostics::WriteFaultLine(line);
}

inline void WriteReport(EXCEPTION_POINTERS* info, const char* source) {
    if (!info || !info->ExceptionRecord) return;
    if (InterlockedCompareExchange(&g_reportLock, 1, 0) != 0) {
        diagnostics::WriteFaultLine("CRASH nested exception while a report is already being written");
        return;
    }
    const EXCEPTION_RECORD* record = info->ExceptionRecord;
    const CONTEXT* ctx = info->ContextRecord;
    const DWORD tid = GetCurrentThreadId();
    char desc[192]{};
    char line[1024]{};

    // Protected sessions write no log during normal operation. On a crash,
    // open a one-shot temp file for this report only and close it afterwards.
    HANDLE crashFile = INVALID_HANDLE_VALUE;
    if (g_cfg.silentDiagnostics) {
        wchar_t tempDir[MAX_PATH]{};
        if (GetTempPathW(MAX_PATH, tempDir)) {
            wchar_t crashPath[MAX_PATH + 64]{};
            if (swprintf_s(crashPath, L"%srr_%lu_%llu.log", tempDir,
                           static_cast<unsigned long>(GetCurrentProcessId()),
                           static_cast<unsigned long long>(GetTickCount64())) > 0) {
                crashFile = CreateFileW(crashPath, GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                                        CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, nullptr);
                if (crashFile != INVALID_HANDLE_VALUE)
                    diagnostics::g_faultFileOverride = crashFile;
            }
        }
    }

    DescribeAddress(reinterpret_cast<uintptr_t>(record->ExceptionAddress), desc, sizeof(desc));
    snprintf(line, sizeof(line),
             "CRASH BEGIN source=%s code=0x%08lX flags=0x%08lX address=0x%llX(%s) tid=%lu tick_ms=%llu",
             source ? source : "?", record->ExceptionCode, record->ExceptionFlags,
             static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(record->ExceptionAddress)),
             desc, static_cast<unsigned long>(tid),
             static_cast<unsigned long long>(GetTickCount64()));
    diagnostics::WriteFaultLine(line);

    WriteModules();

    const EXCEPTION_RECORD* nested = record->ExceptionRecord;
    for (int depth = 1; nested && depth <= 4; ++depth, nested = nested->ExceptionRecord) {
        DescribeAddress(reinterpret_cast<uintptr_t>(nested->ExceptionAddress), desc, sizeof(desc));
        snprintf(line, sizeof(line), "CRASH nested[%d] code=0x%08lX address=0x%llX(%s)",
                 depth, nested->ExceptionCode,
                 static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(nested->ExceptionAddress)),
                 desc);
        diagnostics::WriteFaultLine(line);
    }

    const DWORD paramCount = record->NumberParameters < 15 ? record->NumberParameters : 15;
    for (DWORD i = 0; i < paramCount; ++i) {
        const unsigned long long value = static_cast<unsigned long long>(record->ExceptionInformation[i]);
        if (record->ExceptionCode == kCodeAccessViolation && i == 0) {
            const char* op = value == 0 ? "read" : value == 1 ? "write" : value == 8 ? "execute" : "?";
            snprintf(line, sizeof(line), "CRASH param[0] operation=%s(%llu)", op, value);
        } else if (record->ExceptionCode == kCodeAccessViolation && i == 1) {
            DescribeAddress(static_cast<uintptr_t>(value), desc, sizeof(desc));
            snprintf(line, sizeof(line), "CRASH param[1] faultAddress=0x%llX(%s)", value, desc);
        } else {
            snprintf(line, sizeof(line), "CRASH param[%lu]=0x%llX", static_cast<unsigned long>(i), value);
        }
        diagnostics::WriteFaultLine(line);
    }

    if (ctx) {
        DumpContext(ctx);
        DumpStack(ctx);
    } else {
        diagnostics::WriteFaultLine("CRASH no CONTEXT in exception pointers");
    }

    const NT_TIB* tib = reinterpret_cast<const NT_TIB*>(NtCurrentTeb());
    snprintf(line, sizeof(line),
             "CRASH thread tid=%lu stack=0x%llX..0x%llX teb=0x%llX",
             static_cast<unsigned long>(tid),
             static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(tib->StackLimit)),
             static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(tib->StackBase)),
             static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(tib->Self)));
    diagnostics::WriteFaultLine(line);
    WriteState("CRASH");

    DumpFirstChance();
    DumpMarkers();
    DumpRecentLog(48);
    diagnostics::WriteFaultLine("CRASH END");
    if (crashFile != INVALID_HANDLE_VALUE) {
        diagnostics::g_faultFileOverride = INVALID_HANDLE_VALUE;
        CloseHandle(crashFile);
    }
    InterlockedExchange(&g_reportLock, 0);
}

inline LONG CALLBACK CrashFilter(EXCEPTION_POINTERS* info) {
    WriteReport(info, "UNHANDLED-FILTER");
    // Terminate directly after the report: no WER dialog / wait for the user.
    return EXCEPTION_EXECUTE_HANDLER;
}

inline LONG CALLBACK CrashVeh(EXCEPTION_POINTERS* info) {
    if (!info || !info->ExceptionRecord) return EXCEPTION_CONTINUE_SEARCH;
    const DWORD code = info->ExceptionRecord->ExceptionCode;
    if (!IsFaultLike(code)) return EXCEPTION_CONTINUE_SEARCH;
    const uintptr_t address = reinterpret_cast<uintptr_t>(info->ExceptionRecord->ExceptionAddress);
    RecordFirstChance(code, address);
    // Fail-fast / stack overflow / heap corruption bypass the unhandled filter,
    // so emit the full report from the first-chance vector for those codes.
    if (code == kCodeStackBufferOverrun || code == kCodeStackOverflow || code == kCodeHeapCorruption) {
        WriteReport(info, "FIRST-CHANCE-FATAL");
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

inline void Install() {
    if (InterlockedCompareExchange(&g_installed, 1, 0) != 0) return;
    // Protected manual-map launch: do not register a VEH or replace the game's
    // unhandled-exception filter. Both entries would point into the private
    // mapped image, and EAC's process scan can enumerate them without touching
    // the image itself. The legacy il2cpp fault guard (installed separately)
    // still covers guarded managed calls.
    if (g_cfg.protectedLaunch || g_cfg.silentDiagnostics) return;
    g_selfBase = reinterpret_cast<uintptr_t>(rr::g_selfModule);
    g_selfSize = 0x800000;
    if (g_selfBase) {
        // The mapped image is one VirtualAlloc reservation with per-section
        // protections, so walk contiguous regions sharing this AllocationBase.
        uintptr_t cursor = g_selfBase;
        uintptr_t end = g_selfBase;
        for (int i = 0; i < 256; ++i) {
            MEMORY_BASIC_INFORMATION mbi{};
            if (VirtualQuery(reinterpret_cast<LPCVOID>(cursor), &mbi, sizeof(mbi)) != sizeof(mbi)) break;
            if (reinterpret_cast<uintptr_t>(mbi.AllocationBase) != g_selfBase) break;
            const uintptr_t regionEnd = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
            if (regionEnd > end) end = regionEnd;
            if (regionEnd <= cursor) break;
            cursor = regionEnd;
        }
        if (end > g_selfBase) g_selfSize = end - g_selfBase;
    }
    g_exeBase = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    if (ntdll) {
        g_getVersion = reinterpret_cast<FnRtlGetVersion>(GetProcAddress(ntdll, "RtlGetVersion"));
        g_lookup = reinterpret_cast<FnRtlLookupFunctionEntry>(GetProcAddress(ntdll, "RtlLookupFunctionEntry"));
        g_unwind = reinterpret_cast<FnRtlVirtualUnwind>(GetProcAddress(ntdll, "RtlVirtualUnwind"));
    }
    if (!g_veh) g_veh = AddVectoredExceptionHandler(0, &CrashVeh);
    SetUnhandledExceptionFilter(&CrashFilter);
    g_filterArmedMs = GetTickCount64();
}

inline void EnsureFilter() {
    // Protected launch: install once, never re-arm. Re-arming every few
    // seconds clobbers whatever the game/EAC installed and is itself a
    // detectable call pattern; direct launches keep the old retry.
    if (g_cfg.silentDiagnostics || g_cfg.protectedLaunch) return;
    const ULONGLONG now = GetTickCount64();
    if (now == g_filterArmedMs || now - g_filterArmedMs < 3000) return;
    g_filterArmedMs = now;
    SetUnhandledExceptionFilter(&CrashFilter);
}

inline void BeginSession(const char* mode) {
    Install();
    if (g_cfg.protectedLaunch || g_cfg.silentDiagnostics) return;
    InterlockedExchange(&g_sessionStarted, 1);
    char exePath[MAX_PATH]{};
    wchar_t wideExe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, wideExe, MAX_PATH);
    WideToUtf8(wideExe, exePath, sizeof(exePath));
    char os[96]{};
    if (g_getVersion) {
        OsVersionInfoW version{};
        version.size = sizeof(version);
        if (g_getVersion(&version) == 0) {
            snprintf(os, sizeof(os), "%lu.%lu build %lu", version.major, version.minor, version.build);
        }
    }
    if (!os[0]) snprintf(os, sizeof(os), "unknown");
    char line[1024]{};
    snprintf(line, sizeof(line),
             "SESSION start build=%s/%s pid=%lu mode=%s dll=0x%llX+0x%llX os=%s",
             kRuntimeVersion, kRuntimeRevision, static_cast<unsigned long>(GetCurrentProcessId()),
             mode ? mode : "?", static_cast<unsigned long long>(g_selfBase),
             static_cast<unsigned long long>(g_selfSize), os);
    diagnostics::WriteFaultLine(line);
    diagnostics::RecordLogRing(line);
    snprintf(line, sizeof(line), "SESSION exe=0x%llX path=%s gameAssembly=0x%llX dxgi=0x%llX",
             static_cast<unsigned long long>(g_exeBase), exePath,
             static_cast<unsigned long long>(g_status.gameAssemblyBase),
             static_cast<unsigned long long>(g_status.dxgiBase));
    diagnostics::WriteFaultLine(line);
    diagnostics::WriteFaultLine("SESSION symbols: resolve offsets relative to dll base");
}

inline void EndSession(LPVOID reserved) {
    // AppInit loads into every user32 host; only the game process starts a
    // session and should ever write a DETACH section.
    if (g_sessionStarted != 1) return;
    char line[512]{};
    snprintf(line, sizeof(line), "DETACH lpReserved=%p (%s)",
             reserved, reserved ? "process termination" : "FreeLibrary");
    diagnostics::WriteFaultLine(line);
    WriteState("DETACH");
    DumpFirstChance();
    const LONG markerSeq = diagnostics::g_markerRingSeq;
    const LONG markerCount = markerSeq < diagnostics::kMarkerRingSize ? markerSeq : diagnostics::kMarkerRingSize;
    if (markerCount > 0) {
        const ULONGLONG now = GetTickCount64();
        diagnostics::WriteFaultLine("DETACH last markers:");
        const LONG first = markerCount > 16 ? markerCount - 16 : 0;
        for (LONG i = first; i < markerCount; ++i) {
            const LONG idx = (markerSeq - markerCount + i) % diagnostics::kMarkerRingSize;
            const diagnostics::MarkerRingEntry entry = diagnostics::g_markerRing[idx];
            const ULONGLONG ago = entry.ms <= now ? now - entry.ms : 0;
            snprintf(line, sizeof(line), "DETACH marker ago_ms=%llu tid=%lu mark=0x%lX",
                     static_cast<unsigned long long>(ago), static_cast<unsigned long>(entry.tid),
                     entry.value);
            diagnostics::WriteFaultLine(line);
        }
    }
    DumpRecentLog(16);
}

} // namespace rr::crash

#endif // RR_QUIET_DIAGNOSTICS

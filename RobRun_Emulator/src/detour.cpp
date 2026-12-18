// robrun_eac_emu/detour.cpp
#include "detour.hpp"

#include <tlhelp32.h>

#include <algorithm>
#include <array>
#include <cstring>
#include <limits>
#include <vector>

namespace robrun::detour {

namespace {

enum class ImmKind : uint8_t {
    None = 0,
    Imm8,
    Imm16,
    Imm32,
    ImmZ,      // 2 if 66, else 4
    ImmV,      // 2 if 66 && !REX.W, 8 if REX.W, else 4
    ImmEnter,  // 3 (imm16 + imm8)
    Moffs,     // 4 if 67, else 8
    Rel8,      // 1-byte relative branch
    RelZ,      // 4-byte relative branch (2 if 66)
    GroupF6,   // imm8 if ModRM.reg in {0, 1}
    GroupF7,   // immZ if ModRM.reg in {0, 1}
};

struct OpcodeDesc {
    bool has_modrm{false};
    ImmKind imm{ImmKind::None};
    bool is_ret{false};
    bool is_uncond_jmp{false};
    bool is_rel_branch{false};
};

constexpr OpcodeDesc op(
    bool modrm,
    ImmKind imm = ImmKind::None,
    bool ret = false,
    bool uncond_jmp = false,
    bool rel_branch = false) noexcept {
    return OpcodeDesc{modrm, imm, ret, uncond_jmp, rel_branch};
}

constexpr std::array<OpcodeDesc, 256> build_one_byte_table() noexcept {
    std::array<OpcodeDesc, 256> t{};

    // 0x00..0x3F: ALU ops & prefixes
    for (int base = 0x00; base <= 0x38; base += 8) {
        t[base + 0] = op(true);                  // r/m8, r8
        t[base + 1] = op(true);                  // r/m, r
        t[base + 2] = op(true);                  // r8, r/m8
        t[base + 3] = op(true);                  // r, r/m
        t[base + 4] = op(false, ImmKind::Imm8);  // AL, imm8
        t[base + 5] = op(false, ImmKind::ImmZ);  // rAX, immZ
    }

    // 0x50..0x5F: push/pop r64
    // 0x63: MOVSXD r, r/m32
    t[0x63] = op(true);
    // 0x68, 0x6A: push imm
    t[0x68] = op(false, ImmKind::ImmZ);
    t[0x69] = op(true, ImmKind::ImmZ);
    t[0x6A] = op(false, ImmKind::Imm8);
    t[0x6B] = op(true, ImmKind::Imm8);

    // 0x70..0x7F: Jcc rel8
    for (int i = 0x70; i <= 0x7F; ++i) {
        t[i] = op(false, ImmKind::Rel8, false, false, true);
    }

    // 0x80..0x8F
    t[0x80] = op(true, ImmKind::Imm8);
    t[0x81] = op(true, ImmKind::ImmZ);
    t[0x82] = op(true, ImmKind::Imm8);
    t[0x83] = op(true, ImmKind::Imm8);
    for (int i = 0x84; i <= 0x8F; ++i) {
        t[i] = op(true);
    }

    // 0xA0..0xA3: moffs mov
    for (int i = 0xA0; i <= 0xA3; ++i) {
        t[i] = op(false, ImmKind::Moffs);
    }
    t[0xA8] = op(false, ImmKind::Imm8);
    t[0xA9] = op(false, ImmKind::ImmZ);

    // 0xB0..0xBF: mov reg, imm
    for (int i = 0xB0; i <= 0xB7; ++i) {
        t[i] = op(false, ImmKind::Imm8);
    }
    for (int i = 0xB8; i <= 0xBF; ++i) {
        t[i] = op(false, ImmKind::ImmV);
    }

    // 0xC0..0xCF
    t[0xC0] = op(true, ImmKind::Imm8);
    t[0xC1] = op(true, ImmKind::Imm8);
    t[0xC2] = op(false, ImmKind::Imm16, true);
    t[0xC3] = op(false, ImmKind::None, true);
    t[0xC6] = op(true, ImmKind::Imm8);
    t[0xC7] = op(true, ImmKind::ImmZ);
    t[0xC8] = op(false, ImmKind::ImmEnter);
    t[0xCA] = op(false, ImmKind::Imm16, true);
    t[0xCB] = op(false, ImmKind::None, true);
    t[0xCD] = op(false, ImmKind::Imm8);

    // 0xD0..0xD3: shift/rotate
    for (int i = 0xD0; i <= 0xD3; ++i) {
        t[i] = op(true);
    }
    // 0xD8..0xDF: x87 FPU
    for (int i = 0xD8; i <= 0xDF; ++i) {
        t[i] = op(true);
    }

    // 0xE0..0xEB
    t[0xE0] = op(false, ImmKind::Rel8, false, false, true);
    t[0xE1] = op(false, ImmKind::Rel8, false, false, true);
    t[0xE2] = op(false, ImmKind::Rel8, false, false, true);
    t[0xE3] = op(false, ImmKind::Rel8, false, false, true);
    t[0xE4] = op(false, ImmKind::Imm8);
    t[0xE5] = op(false, ImmKind::Imm8);
    t[0xE6] = op(false, ImmKind::Imm8);
    t[0xE7] = op(false, ImmKind::Imm8);
    t[0xE8] = op(false, ImmKind::RelZ, false, false, true);
    t[0xE9] = op(false, ImmKind::RelZ, false, true, true);
    t[0xEB] = op(false, ImmKind::Rel8, false, true, true);

    // 0xF6..0xFF
    t[0xF6] = op(true, ImmKind::GroupF6);
    t[0xF7] = op(true, ImmKind::GroupF7);
    t[0xFE] = op(true);
    t[0xFF] = op(true);

    return t;
}

constexpr std::array<OpcodeDesc, 256> build_two_byte_table() noexcept {
    std::array<OpcodeDesc, 256> t{};

    // Default most 0F xx opcodes have ModRM and no immediate, then clear exceptions.
    for (int i = 0x00; i <= 0xFF; ++i) {
        t[i] = op(true);
    }

    // No ModRM, no imm:
    const int no_modrm[] = {
        0x05, 0x06, 0x07, 0x08, 0x09, 0x0B, 0x0E,
        0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x37,
        0x77, 0xA0, 0xA1, 0xA2, 0xA8, 0xA9, 0xAA,
        0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE, 0xCF,
    };
    for (int code : no_modrm) {
        t[code] = op(false);
    }

    // 0F 80..8F: Jcc rel32
    for (int i = 0x80; i <= 0x8F; ++i) {
        t[i] = op(false, ImmKind::RelZ, false, false, true);
    }

    // ModRM + Imm8:
    const int modrm_imm8[] = {
        0x70, 0x71, 0x72, 0x73,
        0xA4, 0xAC, 0xBA,
        0xC2, 0xC4, 0xC5, 0xC6,
    };
    for (int code : modrm_imm8) {
        t[code] = op(true, ImmKind::Imm8);
    }

    return t;
}

constexpr auto kOneByteTable = build_one_byte_table();
constexpr auto kTwoByteTable = build_two_byte_table();

struct DecodedInsn {
    uint8_t length{0};
    uint8_t opcode_offset{0};
    uint8_t opcode_len{0};
    uint8_t modrm_offset{0};
    uint8_t disp_offset{0};
    uint8_t disp_size{0};
    uint8_t imm_offset{0};
    uint8_t imm_size{0};
    bool has_rex{false};
    bool rex_w{false};
    bool has_66{false};
    bool has_67{false};
    bool has_modrm{false};
    bool is_rip_relative{false};
    bool is_rel_branch{false};
    bool is_short_branch{false};
    bool is_ret{false};
    bool is_uncond_jmp{false};
};

bool is_legacy_prefix(uint8_t b) noexcept {
    switch (b) {
    case 0xF0:
    case 0xF2:
    case 0xF3:
    case 0x2E:
    case 0x36:
    case 0x3E:
    case 0x26:
    case 0x64:
    case 0x65:
    case 0x66:
    case 0x67:
        return true;
    default:
        return false;
    }
}

uint8_t resolve_imm_size(
    ImmKind kind,
    bool has_66,
    bool has_67,
    bool rex_w,
    uint8_t modrm) noexcept {
    switch (kind) {
    case ImmKind::None:
        return 0;
    case ImmKind::Imm8:
    case ImmKind::Rel8:
        return 1;
    case ImmKind::Imm16:
        return 2;
    case ImmKind::Imm32:
        return 4;
    case ImmKind::ImmZ:
    case ImmKind::RelZ:
        return has_66 ? 2 : 4;
    case ImmKind::ImmV:
        if (rex_w) {
            return 8;
        }
        return has_66 ? 2 : 4;
    case ImmKind::ImmEnter:
        return 3;
    case ImmKind::Moffs:
        return has_67 ? 4 : 8;
    case ImmKind::GroupF6: {
        const uint8_t reg = (modrm >> 3) & 0x07;
        return (reg <= 1) ? 1 : 0;
    }
    case ImmKind::GroupF7: {
        const uint8_t reg = (modrm >> 3) & 0x07;
        return (reg <= 1) ? (has_66 ? 2 : 4) : 0;
    }
    }
    return 0;
}

bool decode_x64(const uint8_t* code, size_t max_bytes, DecodedInsn& out) noexcept {
    out = {};
    if (code == nullptr || max_bytes == 0) {
        return false;
    }

    const size_t limit = (std::min)(max_bytes, size_t{15});
    size_t idx = 0;

    while (idx < limit && is_legacy_prefix(code[idx])) {
        if (code[idx] == 0x66) {
            out.has_66 = true;
        } else if (code[idx] == 0x67) {
            out.has_67 = true;
        }
        ++idx;
    }

    if (idx >= limit) {
        return false;
    }

    // Handle VEX 2-byte (C5), VEX 3-byte (C4), or EVEX (62) before REX
    bool vex_evex = false;
    bool vex_has_imm8 = false;
    if (code[idx] == 0xC5) {
        if (idx + 3 >= limit) {
            return false;
        }
        vex_evex = true;
        out.opcode_offset = static_cast<uint8_t>(idx);
        out.opcode_len = 3;
        idx += 3;
    } else if (code[idx] == 0xC4) {
        if (idx + 4 >= limit) {
            return false;
        }
        vex_evex = true;
        const uint8_t map = code[idx + 1] & 0x1F;
        out.rex_w = (code[idx + 2] & 0x80) != 0;
        vex_has_imm8 = (map == 3); // 0F 3A
        out.opcode_offset = static_cast<uint8_t>(idx);
        out.opcode_len = 4;
        idx += 4;
    } else if (code[idx] == 0x62) {
        if (idx + 5 >= limit) {
            return false;
        }
        vex_evex = true;
        const uint8_t map = code[idx + 1] & 0x03;
        out.rex_w = (code[idx + 2] & 0x80) != 0;
        vex_has_imm8 = (map == 3);
        out.opcode_offset = static_cast<uint8_t>(idx);
        out.opcode_len = 5;
        idx += 5;
    }

    OpcodeDesc desc{};
    if (vex_evex) {
        desc.has_modrm = true;
        desc.imm = vex_has_imm8 ? ImmKind::Imm8 : ImmKind::None;
    } else {
        if ((code[idx] & 0xF0) == 0x40) {
            out.has_rex = true;
            out.rex_w = (code[idx] & 0x08) != 0;
            ++idx;
            if (idx >= limit) {
                return false;
            }
        }

        out.opcode_offset = static_cast<uint8_t>(idx);
        const uint8_t op1 = code[idx++];
        if (op1 == 0x0F) {
            if (idx >= limit) {
                return false;
            }
            const uint8_t op2 = code[idx++];
            if (op2 == 0x38) {
                if (idx >= limit) {
                    return false;
                }
                ++idx; // op3
                out.opcode_len = 3;
                desc = op(true, ImmKind::None);
            } else if (op2 == 0x3A) {
                if (idx >= limit) {
                    return false;
                }
                ++idx; // op3
                out.opcode_len = 3;
                desc = op(true, ImmKind::Imm8);
            } else {
                out.opcode_len = 2;
                desc = kTwoByteTable[op2];
            }
        } else {
            out.opcode_len = 1;
            desc = kOneByteTable[op1];
        }
    }

    out.has_modrm = desc.has_modrm;
    out.is_ret = desc.is_ret;
    out.is_rel_branch = desc.is_rel_branch;
    out.is_short_branch = (desc.imm == ImmKind::Rel8);
    out.is_uncond_jmp = desc.is_uncond_jmp;

    uint8_t modrm = 0;
    if (desc.has_modrm) {
        if (idx >= limit) {
            return false;
        }
        out.modrm_offset = static_cast<uint8_t>(idx);
        modrm = code[idx++];

        const uint8_t mod = (modrm >> 6) & 0x03;
        const uint8_t reg = (modrm >> 3) & 0x07;
        const uint8_t rm = modrm & 0x07;

        if (!vex_evex && out.opcode_len == 1 && code[out.opcode_offset] == 0xFF && reg == 4) {
            out.is_uncond_jmp = true;
        }

        if (mod != 3 && rm == 4) {
            if (idx >= limit) {
                return false;
            }
            const uint8_t sib = code[idx++];
            const uint8_t base = sib & 0x07;
            if (mod == 0 && base == 5) {
                out.disp_offset = static_cast<uint8_t>(idx);
                out.disp_size = 4;
                idx += 4;
            }
        } else if (mod == 0 && rm == 5) {
            out.disp_offset = static_cast<uint8_t>(idx);
            out.disp_size = 4;
            out.is_rip_relative = !out.has_67;
            idx += 4;
        }

        if (mod == 1) {
            out.disp_offset = static_cast<uint8_t>(idx);
            out.disp_size = 1;
            idx += 1;
        } else if (mod == 2) {
            out.disp_offset = static_cast<uint8_t>(idx);
            out.disp_size = 4;
            idx += 4;
        }

        if (idx > limit) {
            return false;
        }
    }

    const uint8_t imm_sz = resolve_imm_size(desc.imm, out.has_66, out.has_67, out.rex_w, modrm);
    if (imm_sz > 0) {
        if (idx + imm_sz > limit) {
            return false;
        }
        out.imm_offset = static_cast<uint8_t>(idx);
        out.imm_size = imm_sz;
        idx += imm_sz;
    }

    if (idx > 15) {
        return false;
    }
    out.length = static_cast<uint8_t>(idx);
    return true;
}

void write_abs_jmp14(uint8_t* dst, const void* target_addr) noexcept {
    // FF 25 00 00 00 00 <8-byte address>
    dst[0] = 0xFF;
    dst[1] = 0x25;
    dst[2] = 0x00;
    dst[3] = 0x00;
    dst[4] = 0x00;
    dst[5] = 0x00;
    const uint64_t addr = reinterpret_cast<uintptr_t>(target_addr);
    std::memcpy(dst + 6, &addr, sizeof(addr));
}

bool fits_rel32(intptr_t delta) noexcept {
    return delta >= (std::numeric_limits<int32_t>::min)() &&
           delta <= (std::numeric_limits<int32_t>::max)();
}

void* alloc_near_region(const void* origin, size_t size) noexcept {
    SYSTEM_INFO si{};
    ::GetSystemInfo(&si);

    const uintptr_t gran = si.dwAllocationGranularity ? si.dwAllocationGranularity : 0x10000;
    const uintptr_t origin_addr = reinterpret_cast<uintptr_t>(origin);
    constexpr uintptr_t kSearchRadius = 0x70000000ULL;

    const uintptr_t min_user = reinterpret_cast<uintptr_t>(si.lpMinimumApplicationAddress);
    const uintptr_t max_user = reinterpret_cast<uintptr_t>(si.lpMaximumApplicationAddress);

    const uintptr_t low_bound =
        (origin_addr > min_user + kSearchRadius) ? (origin_addr - kSearchRadius) : min_user;
    const uintptr_t high_bound =
        (max_user - origin_addr > kSearchRadius) ? (origin_addr + kSearchRadius) : max_user;

    auto try_scan = [&](uintptr_t start, uintptr_t end, bool downward) -> void* {
        MEMORY_BASIC_INFORMATION mbi{};
        uintptr_t cur = start;
        while ((!downward && cur < end) || (downward && cur >= end)) {
            if (::VirtualQuery(reinterpret_cast<LPCVOID>(cur), &mbi, sizeof(mbi)) == 0) {
                break;
            }
            if (mbi.State == MEM_FREE && mbi.RegionSize >= size) {
                const uintptr_t region_start = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
                const uintptr_t region_end = region_start + mbi.RegionSize;
                uintptr_t cand = 0;
                if (downward) {
                    const uintptr_t top = (std::min)(region_end, start);
                    if (top >= size) {
                        cand = (top - size) & ~(gran - 1);
                    }
                    if (cand >= region_start && cand >= end) {
                        void* p = ::VirtualAlloc(
                            reinterpret_cast<LPVOID>(cand), size, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
                        if (p != nullptr) {
                            return p;
                        }
                    }
                } else {
                    const uintptr_t eff_start = (std::max)(region_start, start);
                    cand = (eff_start + gran - 1) & ~(gran - 1);
                    if (cand >= start && cand + size <= region_end && cand + size <= end) {
                        void* p = ::VirtualAlloc(
                            reinterpret_cast<LPVOID>(cand), size, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
                        if (p != nullptr) {
                            return p;
                        }
                    }
                }
            }
            if (downward) {
                const uintptr_t base = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
                if (base <= end + gran) {
                    break;
                }
                cur = base - gran;
            } else {
                const uintptr_t next = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
                if (next <= cur) {
                    break;
                }
                cur = next;
            }
        }
        return nullptr;
    };

    if (void* p = try_scan(origin_addr, low_bound, true)) {
        return p;
    }
    return try_scan(origin_addr, high_bound, false);
}

void* alloc_above_module(HMODULE mod, size_t size) noexcept {
    SYSTEM_INFO si{};
    ::GetSystemInfo(&si);

    const uintptr_t gran = si.dwAllocationGranularity ? si.dwAllocationGranularity : 0x10000;
    const uintptr_t base = reinterpret_cast<uintptr_t>(mod);
    const uintptr_t max_user = reinterpret_cast<uintptr_t>(si.lpMaximumApplicationAddress);
    const uintptr_t max_rva = base + 0xFFFF0000ULL;
    const uintptr_t end = (std::min)(max_user, max_rva);

    MEMORY_BASIC_INFORMATION mbi{};
    uintptr_t cur = base;
    while (cur < end && ::VirtualQuery(reinterpret_cast<LPCVOID>(cur), &mbi, sizeof(mbi)) != 0) {
        if (mbi.State == MEM_FREE && mbi.RegionSize >= size) {
            const uintptr_t region_start = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
            const uintptr_t region_end = region_start + mbi.RegionSize;
            const uintptr_t cand = (region_start + gran - 1) & ~(gran - 1);
            if (cand >= base && cand + size <= region_end && cand + size <= end) {
                void* p = ::VirtualAlloc(
                    reinterpret_cast<LPVOID>(cand), size, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
                if (p != nullptr) {
                    return p;
                }
            }
        }
        const uintptr_t next = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
        if (next <= cur) {
            break;
        }
        cur = next;
    }
    return nullptr;
}

struct SuspendedThread {
    HANDLE handle{nullptr};
};

// Fixed-capacity stack guard: performs zero heap allocations while threads are suspended.
class ThreadFreezeGuard {
public:
    ThreadFreezeGuard(uintptr_t range_start, uintptr_t range_end, uintptr_t remap_base) noexcept {
        const DWORD pid = ::GetCurrentProcessId();
        const DWORD self_tid = ::GetCurrentThreadId();
        HANDLE snap = ::CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
        if (snap == INVALID_HANDLE_VALUE) {
            return;
        }

        THREADENTRY32 te{};
        te.dwSize = sizeof(te);
        if (::Thread32First(snap, &te)) {
            do {
                if (te.dwSize >= FIELD_OFFSET(THREADENTRY32, th32OwnerProcessID) + sizeof(te.th32OwnerProcessID) &&
                    te.th32OwnerProcessID == pid && te.th32ThreadID != self_tid) {
                    if (count_ >= threads_.size()) {
                        break;
                    }
                    HANDLE h = ::OpenThread(
                        THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_SET_CONTEXT, FALSE, te.th32ThreadID);
                    if (h != nullptr) {
                        if (::SuspendThread(h) != static_cast<DWORD>(-1)) {
                            if (remap_base != 0) {
                                CONTEXT ctx{};
                                ctx.ContextFlags = CONTEXT_CONTROL;
                                if (::GetThreadContext(h, &ctx)) {
                                    if (ctx.Rip >= range_start && ctx.Rip < range_end) {
                                        ctx.Rip = remap_base + (ctx.Rip - range_start);
                                        ::SetThreadContext(h, &ctx);
                                    }
                                }
                            }
                            threads_[count_++].handle = h;
                        } else {
                            ::CloseHandle(h);
                        }
                    }
                }
                te.dwSize = sizeof(te);
            } while (::Thread32Next(snap, &te));
        }
        ::CloseHandle(snap);
    }

    ~ThreadFreezeGuard() {
        for (size_t i = 0; i < count_; ++i) {
            if (threads_[i].handle != nullptr) {
                ::ResumeThread(threads_[i].handle);
                ::CloseHandle(threads_[i].handle);
            }
        }
    }

    ThreadFreezeGuard(const ThreadFreezeGuard&) = delete;
    ThreadFreezeGuard& operator=(const ThreadFreezeGuard&) = delete;

private:
    std::array<SuspendedThread, 256> threads_{};
    size_t count_{0};
};

} // namespace

InlineHook::~InlineHook() {
    (void)remove();
}

InlineHook::InlineHook(InlineHook&& other) noexcept
    : target_(other.target_),
      detour_(other.detour_),
      alloc_base_(other.alloc_base_),
      relay_(other.relay_),
      trampoline_(other.trampoline_),
      original_slot_(other.original_slot_),
      original_bytes_(other.original_bytes_),
      stolen_len_(other.stolen_len_),
      patch_len_(other.patch_len_),
      installed_(other.installed_),
      last_error_(other.last_error_) {
    other.reset_state();
}

InlineHook& InlineHook::operator=(InlineHook&& other) noexcept {
    if (this != &other) {
        (void)remove();
        target_ = other.target_;
        detour_ = other.detour_;
        alloc_base_ = other.alloc_base_;
        relay_ = other.relay_;
        trampoline_ = other.trampoline_;
        original_slot_ = other.original_slot_;
        original_bytes_ = other.original_bytes_;
        stolen_len_ = other.stolen_len_;
        patch_len_ = other.patch_len_;
        installed_ = other.installed_;
        last_error_ = other.last_error_;
        other.reset_state();
    }
    return *this;
}

void InlineHook::reset_state() noexcept {
    target_ = nullptr;
    detour_ = nullptr;
    alloc_base_ = nullptr;
    relay_ = nullptr;
    trampoline_ = nullptr;
    original_slot_ = nullptr;
    original_bytes_.fill(0);
    stolen_len_ = 0;
    patch_len_ = 0;
    installed_ = false;
    last_error_ = "ok";
}

bool InlineHook::install(void* target, void* detour, void** original_out) noexcept {
    if (installed_) {
        last_error_ = "hook already installed";
        return false;
    }
    if (target == nullptr || detour == nullptr) {
        last_error_ = "null target or detour";
        return false;
    }

    constexpr size_t kPageAllocSize = 256;
    void* block = alloc_near_region(target, kPageAllocSize);
    bool use_near_jmp = (block != nullptr);

    if (use_near_jmp) {
        const intptr_t delta = reinterpret_cast<const uint8_t*>(block) -
                               (reinterpret_cast<const uint8_t*>(target) + 5);
        if (!fits_rel32(delta)) {
            ::VirtualFree(block, 0, MEM_RELEASE);
            block = nullptr;
            use_near_jmp = false;
        }
    }

    if (block == nullptr) {
        block = ::VirtualAlloc(nullptr, kPageAllocSize, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        if (block == nullptr) {
            last_error_ = "VirtualAlloc failed";
            return false;
        }
    }

    const size_t min_patch = use_near_jmp ? 5 : 14;
    const uint8_t* src = reinterpret_cast<const uint8_t*>(target);

    // Relay stub sits at block + 0 (14 bytes), trampoline starts at block + 16.
    uint8_t* relay_ptr = reinterpret_cast<uint8_t*>(block);
    write_abs_jmp14(relay_ptr, detour);

    uint8_t* tramp_base = relay_ptr + 16;
    size_t src_off = 0;
    size_t dst_off = 0;
    bool hit_terminator = false;

    while (src_off < min_patch) {
        DecodedInsn insn{};
        if (!decode_x64(src + src_off, 15, insn) || insn.length == 0) {
            ::VirtualFree(block, 0, MEM_RELEASE);
            last_error_ = "failed to decode prologue instruction";
            return false;
        }
        if (src_off + insn.length > kMaxBackupBytes) {
            ::VirtualFree(block, 0, MEM_RELEASE);
            last_error_ = "stolen prologue exceeds backup buffer";
            return false;
        }

        const uint8_t* insn_orig = src + src_off;
        uint8_t* insn_tramp = tramp_base + dst_off;

        if (insn.is_rip_relative) {
            int32_t orig_disp = 0;
            std::memcpy(&orig_disp, insn_orig + insn.disp_offset, sizeof(orig_disp));
            const uintptr_t abs_target = reinterpret_cast<uintptr_t>(insn_orig + insn.length) + orig_disp;
            const intptr_t new_disp = static_cast<intptr_t>(abs_target) -
                                      static_cast<intptr_t>(reinterpret_cast<uintptr_t>(insn_tramp + insn.length));
            if (!fits_rel32(new_disp)) {
                ::VirtualFree(block, 0, MEM_RELEASE);
                last_error_ = "RIP-relative instruction out of range for trampoline";
                return false;
            }
            std::memcpy(insn_tramp, insn_orig, insn.length);
            const int32_t disp32 = static_cast<int32_t>(new_disp);
            std::memcpy(insn_tramp + insn.disp_offset, &disp32, sizeof(disp32));
            dst_off += insn.length;
        } else if (insn.is_rel_branch) {
            int64_t rel = 0;
            if (insn.imm_size == 1) {
                rel = static_cast<int8_t>(insn_orig[insn.imm_offset]);
            } else if (insn.imm_size == 4) {
                int32_t r32 = 0;
                std::memcpy(&r32, insn_orig + insn.imm_offset, sizeof(r32));
                rel = r32;
            } else {
                ::VirtualFree(block, 0, MEM_RELEASE);
                last_error_ = "unsupported 16-bit relative branch";
                return false;
            }

            const uintptr_t abs_target = reinterpret_cast<uintptr_t>(insn_orig + insn.length) + rel;
            if (abs_target >= reinterpret_cast<uintptr_t>(src) &&
                abs_target < reinterpret_cast<uintptr_t>(src + min_patch)) {
                ::VirtualFree(block, 0, MEM_RELEASE);
                last_error_ = "internal loop inside prologue bytes";
                return false;
            }

            if (insn.is_short_branch) {
                const uint8_t op = insn_orig[insn.opcode_offset];
                if (op == 0xEB) {
                    const intptr_t new_disp = static_cast<intptr_t>(abs_target) -
                                              static_cast<intptr_t>(reinterpret_cast<uintptr_t>(insn_tramp + 5));
                    if (!fits_rel32(new_disp)) {
                        ::VirtualFree(block, 0, MEM_RELEASE);
                        last_error_ = "short jmp expansion out of range";
                        return false;
                    }
                    insn_tramp[0] = 0xE9;
                    const int32_t d32 = static_cast<int32_t>(new_disp);
                    std::memcpy(insn_tramp + 1, &d32, sizeof(d32));
                    dst_off += 5;
                } else if (op >= 0x70 && op <= 0x7F) {
                    const intptr_t new_disp = static_cast<intptr_t>(abs_target) -
                                              static_cast<intptr_t>(reinterpret_cast<uintptr_t>(insn_tramp + 6));
                    if (!fits_rel32(new_disp)) {
                        ::VirtualFree(block, 0, MEM_RELEASE);
                        last_error_ = "short jcc expansion out of range";
                        return false;
                    }
                    insn_tramp[0] = 0x0F;
                    insn_tramp[1] = static_cast<uint8_t>(0x80 + (op - 0x70));
                    const int32_t d32 = static_cast<int32_t>(new_disp);
                    std::memcpy(insn_tramp + 2, &d32, sizeof(d32));
                    dst_off += 6;
                } else {
                    ::VirtualFree(block, 0, MEM_RELEASE);
                    last_error_ = "unsupported loopcc branch in prologue";
                    return false;
                }
            } else {
                const intptr_t new_disp = static_cast<intptr_t>(abs_target) -
                                          static_cast<intptr_t>(reinterpret_cast<uintptr_t>(insn_tramp + insn.length));
                if (!fits_rel32(new_disp)) {
                    ::VirtualFree(block, 0, MEM_RELEASE);
                    last_error_ = "near branch relocation out of range";
                    return false;
                }
                std::memcpy(insn_tramp, insn_orig, insn.length);
                const int32_t d32 = static_cast<int32_t>(new_disp);
                std::memcpy(insn_tramp + insn.imm_offset, &d32, sizeof(d32));
                dst_off += insn.length;
            }
        } else {
            std::memcpy(insn_tramp, insn_orig, insn.length);
            dst_off += insn.length;
        }

        src_off += insn.length;

        if (insn.is_ret || insn.is_uncond_jmp) {
            hit_terminator = true;
            break;
        }
    }

    // If a tiny stub returns before min_patch, consume trailing alignment padding (0xCC / 0x90) if safe.
    if (hit_terminator && src_off < min_patch) {
        bool only_padding = true;
        for (size_t i = src_off; i < min_patch; ++i) {
            if (src[i] != 0xCC && src[i] != 0x90) {
                only_padding = false;
                break;
            }
        }
        if (!only_padding) {
            ::VirtualFree(block, 0, MEM_RELEASE);
            last_error_ = "function shorter than minimum patch size without padding";
            return false;
        }
        src_off = min_patch;
    }

    if (!hit_terminator) {
        write_abs_jmp14(tramp_base + dst_off, src + src_off);
    }

    DWORD old_tramp_prot = 0;
    ::VirtualProtect(block, kPageAllocSize, PAGE_EXECUTE_READ, &old_tramp_prot);
    ::FlushInstructionCache(::GetCurrentProcess(), block, kPageAllocSize);

    std::memcpy(original_bytes_.data(), src, src_off);
    stolen_len_ = src_off;
    patch_len_ = min_patch;
    target_ = target;
    detour_ = detour;
    alloc_base_ = block;
    relay_ = relay_ptr;
    trampoline_ = tramp_base;
    original_slot_ = original_out;

    if (original_out != nullptr) {
        *original_out = trampoline_;
    }

    std::array<uint8_t, 14> patch{};
    std::memset(patch.data(), 0x90, patch.size());
    if (use_near_jmp) {
        patch[0] = 0xE9;
        const int32_t rel = static_cast<int32_t>(
            reinterpret_cast<uintptr_t>(relay_ptr) - (reinterpret_cast<uintptr_t>(src) + 5));
        std::memcpy(patch.data() + 1, &rel, sizeof(rel));
    } else {
        write_abs_jmp14(patch.data(), detour);
    }

    {
        ThreadFreezeGuard freeze(
            reinterpret_cast<uintptr_t>(src),
            reinterpret_cast<uintptr_t>(src + src_off),
            reinterpret_cast<uintptr_t>(tramp_base));

        DWORD old_prot = 0;
        if (!::VirtualProtect(target, src_off, PAGE_EXECUTE_READWRITE, &old_prot)) {
            if (original_out != nullptr) {
                *original_out = nullptr;
            }
            ::VirtualFree(block, 0, MEM_RELEASE);
            reset_state();
            last_error_ = "VirtualProtect failed on target";
            return false;
        }

        std::memcpy(target, patch.data(), src_off);
        DWORD unused = 0;
        ::VirtualProtect(target, src_off, old_prot, &unused);
        ::FlushInstructionCache(::GetCurrentProcess(), target, src_off);
    }

    installed_ = true;
    last_error_ = "ok";
    return true;
}

bool InlineHook::remove() noexcept {
    if (!installed_) {
        return true;
    }

    bool restored = false;
    {
        ThreadFreezeGuard freeze(
            reinterpret_cast<uintptr_t>(trampoline_),
            reinterpret_cast<uintptr_t>(trampoline_) + stolen_len_,
            reinterpret_cast<uintptr_t>(target_));

        DWORD old_prot = 0;
        if (::VirtualProtect(target_, stolen_len_, PAGE_EXECUTE_READWRITE, &old_prot)) {
            std::memcpy(target_, original_bytes_.data(), stolen_len_);
            DWORD unused = 0;
            ::VirtualProtect(target_, stolen_len_, old_prot, &unused);
            ::FlushInstructionCache(::GetCurrentProcess(), target_, stolen_len_);
            restored = true;
        }
    }

    if (!restored) {
        last_error_ = "VirtualProtect failed during unhook";
        return false;
    }

    if (original_slot_ != nullptr) {
        *original_slot_ = target_;
    }

    if (alloc_base_ != nullptr) {
        ::VirtualFree(alloc_base_, 0, MEM_RELEASE);
    }

    reset_state();
    return true;
}

bool patch_iat(
    HMODULE module,
    const char* import_dll,
    const char* func_name,
    void* detour,
    void** original_out) noexcept {
    if (module == nullptr || func_name == nullptr || detour == nullptr) {
        return false;
    }

    const auto* base = reinterpret_cast<const uint8_t*>(module);
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) {
        return false;
    }

    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE ||
        nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC) {
        return false;
    }

    const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (dir.VirtualAddress == 0 || dir.Size == 0) {
        return false;
    }

    const auto* desc = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(base + dir.VirtualAddress);
    for (; desc->Name != 0; ++desc) {
        const char* dll_name = reinterpret_cast<const char*>(base + desc->Name);
        if (import_dll != nullptr && ::_stricmp(dll_name, import_dll) != 0) {
            continue;
        }

        const uintptr_t oft_rva = desc->OriginalFirstThunk ? desc->OriginalFirstThunk : desc->FirstThunk;
        auto* orig_thunk = reinterpret_cast<const IMAGE_THUNK_DATA64*>(base + oft_rva);
        auto* iat_thunk = reinterpret_cast<IMAGE_THUNK_DATA64*>(
            const_cast<uint8_t*>(base + desc->FirstThunk));

        for (; orig_thunk->u1.AddressOfData != 0; ++orig_thunk, ++iat_thunk) {
            if (IMAGE_SNAP_BY_ORDINAL64(orig_thunk->u1.Ordinal)) {
                continue;
            }
            const auto* ibn = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(
                base + orig_thunk->u1.AddressOfData);
            if (std::strcmp(ibn->Name, func_name) == 0) {
                DWORD old_prot = 0;
                if (!::VirtualProtect(&iat_thunk->u1.Function, sizeof(ULONGLONG), PAGE_READWRITE, &old_prot)) {
                    return false;
                }
                if (original_out != nullptr) {
                    *original_out = reinterpret_cast<void*>(iat_thunk->u1.Function);
                }
                iat_thunk->u1.Function = reinterpret_cast<ULONGLONG>(detour);
                DWORD unused = 0;
                ::VirtualProtect(&iat_thunk->u1.Function, sizeof(ULONGLONG), old_prot, &unused);
                return true;
            }
        }
    }

    return false;
}

namespace {

DWORD* find_eat_slot(HMODULE module, const char* export_name) noexcept {
    if (module == nullptr || export_name == nullptr) {
        return nullptr;
    }

    auto* base = reinterpret_cast<uint8_t*>(module);
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) {
        return nullptr;
    }

    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE ||
        nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC) {
        return nullptr;
    }

    const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (dir.VirtualAddress == 0 || dir.Size == 0) {
        return nullptr;
    }

    const auto* exp = reinterpret_cast<const IMAGE_EXPORT_DIRECTORY*>(base + dir.VirtualAddress);
    auto* funcs = reinterpret_cast<DWORD*>(base + exp->AddressOfFunctions);
    const auto* names = reinterpret_cast<const DWORD*>(base + exp->AddressOfNames);
    const auto* ordinals = reinterpret_cast<const WORD*>(base + exp->AddressOfNameOrdinals);

    for (DWORD i = 0; i < exp->NumberOfNames; ++i) {
        const char* name = reinterpret_cast<const char*>(base + names[i]);
        if (std::strcmp(name, export_name) == 0) {
            const WORD ord_idx = ordinals[i];
            if (ord_idx < exp->NumberOfFunctions) {
                return &funcs[ord_idx];
            }
            return nullptr;
        }
    }
    return nullptr;
}

bool apply_eat_patch(
    HMODULE module,
    const char* export_name,
    void* detour,
    DWORD** slot_out,
    DWORD* orig_rva_out,
    void** orig_va_out,
    void** relay_out,
    const char** err_out) noexcept {
    if (module == nullptr || export_name == nullptr || detour == nullptr) {
        if (err_out) *err_out = "invalid arguments";
        return false;
    }

    DWORD* slot = find_eat_slot(module, export_name);
    if (slot == nullptr) {
        if (err_out) *err_out = "export not found in EAT";
        return false;
    }

    void* relay = alloc_above_module(module, 64);
    if (relay == nullptr) {
        if (err_out) *err_out = "alloc_above_module failed";
        return false;
    }

    write_abs_jmp14(reinterpret_cast<uint8_t*>(relay), detour);
    DWORD unused_prot = 0;
    ::VirtualProtect(relay, 64, PAGE_EXECUTE_READ, &unused_prot);
    ::FlushInstructionCache(::GetCurrentProcess(), relay, 64);

    auto* base = reinterpret_cast<uint8_t*>(module);
    const uintptr_t rva64 = reinterpret_cast<uintptr_t>(relay) - reinterpret_cast<uintptr_t>(base);
    if (rva64 > (std::numeric_limits<DWORD>::max)()) {
        ::VirtualFree(relay, 0, MEM_RELEASE);
        if (err_out) *err_out = "EAT relay RVA overflow";
        return false;
    }

    DWORD old_prot = 0;
    if (!::VirtualProtect(slot, sizeof(DWORD), PAGE_READWRITE, &old_prot)) {
        ::VirtualFree(relay, 0, MEM_RELEASE);
        if (err_out) *err_out = "VirtualProtect failed on EAT slot";
        return false;
    }

    const DWORD old_rva = *slot;
    void* old_va = base + old_rva;
    *slot = static_cast<DWORD>(rva64);

    DWORD unused = 0;
    ::VirtualProtect(slot, sizeof(DWORD), old_prot, &unused);

    if (slot_out) *slot_out = slot;
    if (orig_rva_out) *orig_rva_out = old_rva;
    if (orig_va_out) *orig_va_out = old_va;
    if (relay_out) *relay_out = relay;
    if (err_out) *err_out = "ok";
    return true;
}

} // namespace

EatHook::~EatHook() {
    (void)remove();
}

EatHook::EatHook(EatHook&& other) noexcept
    : module_(other.module_),
      rva_slot_(other.rva_slot_),
      original_rva_(other.original_rva_),
      relay_(other.relay_),
      original_slot_(other.original_slot_),
      original_va_(other.original_va_),
      installed_(other.installed_),
      last_error_(other.last_error_) {
    other.reset_state();
}

EatHook& EatHook::operator=(EatHook&& other) noexcept {
    if (this != &other) {
        (void)remove();
        module_ = other.module_;
        rva_slot_ = other.rva_slot_;
        original_rva_ = other.original_rva_;
        relay_ = other.relay_;
        original_slot_ = other.original_slot_;
        original_va_ = other.original_va_;
        installed_ = other.installed_;
        last_error_ = other.last_error_;
        other.reset_state();
    }
    return *this;
}

void EatHook::reset_state() noexcept {
    module_ = nullptr;
    rva_slot_ = nullptr;
    original_rva_ = 0;
    relay_ = nullptr;
    original_slot_ = nullptr;
    original_va_ = nullptr;
    installed_ = false;
    last_error_ = "ok";
}

bool EatHook::install(
    HMODULE module,
    const char* export_name,
    void* detour,
    void** original_out) noexcept {
    if (installed_) {
        last_error_ = "EAT hook already installed";
        return false;
    }

    DWORD* slot = nullptr;
    DWORD orig_rva = 0;
    void* orig_va = nullptr;
    void* relay = nullptr;
    const char* err = "ok";

    if (!apply_eat_patch(module, export_name, detour, &slot, &orig_rva, &orig_va, &relay, &err)) {
        last_error_ = err;
        return false;
    }

    if (original_out != nullptr) {
        *original_out = orig_va;
    }

    module_ = module;
    rva_slot_ = slot;
    original_rva_ = orig_rva;
    relay_ = relay;
    original_slot_ = original_out;
    original_va_ = orig_va;
    installed_ = true;
    last_error_ = "ok";
    return true;
}

bool EatHook::remove() noexcept {
    if (!installed_) {
        return true;
    }

    DWORD old_prot = 0;
    if (rva_slot_ != nullptr && ::VirtualProtect(rva_slot_, sizeof(DWORD), PAGE_READWRITE, &old_prot)) {
        *rva_slot_ = original_rva_;
        DWORD unused = 0;
        ::VirtualProtect(rva_slot_, sizeof(DWORD), old_prot, &unused);
    }

    if (original_slot_ != nullptr) {
        *original_slot_ = original_va_;
    }

    if (relay_ != nullptr) {
        ::VirtualFree(relay_, 0, MEM_RELEASE);
    }

    reset_state();
    return true;
}

bool patch_eat(
    HMODULE module,
    const char* export_name,
    void* detour,
    void** original_out,
    void** relay_alloc_out) noexcept {
    void* orig_va = nullptr;
    void* relay = nullptr;
    if (!apply_eat_patch(module, export_name, detour, nullptr, nullptr, &orig_va, &relay, nullptr)) {
        return false;
    }
    if (original_out != nullptr) {
        *original_out = orig_va;
    }
    if (relay_alloc_out != nullptr) {
        *relay_alloc_out = relay;
    }
    return true;
}

} // namespace robrun::detour

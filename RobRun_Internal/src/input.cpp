#include "input.h"
#include "obf_str.h"
#include <atomic>
#include <cstddef>

namespace rr::input {
namespace {

using GetAsyncKeyStateFn = SHORT(WINAPI*)(int);

std::atomic<uint64_t> g_keyBits[4]{};
std::atomic<ULONGLONG> g_lastMainPollMs{0};
std::atomic<DWORD> g_windowThreadId{0};
std::atomic<GetAsyncKeyStateFn> g_dynAsyncKeyState{nullptr};
std::atomic<bool> g_dynResolved{false};

void StoreTable(const BYTE (&state)[256]) {
    uint64_t words[4]{};
    for (int vk = 1; vk < 255; ++vk) {
        if ((state[vk] & 0x80) != 0) {
            words[vk >> 6] |= (uint64_t{1} << (vk & 63));
        }
    }
    for (size_t i = 0; i < 4; ++i) {
        g_keyBits[i].store(words[i], std::memory_order_release);
    }
    g_lastMainPollMs.store(GetTickCount64(), std::memory_order_release);
}

bool ReadBit(int vk) {
    if (vk <= 0 || vk >= 255) return false;
    const uint64_t word = g_keyBits[vk >> 6].load(std::memory_order_acquire);
    return (word & (uint64_t{1} << (vk & 63))) != 0;
}

GetAsyncKeyStateFn ResolveLegacyFallback(bool protectedMode) {
    if (protectedMode) return nullptr;
    if (!g_dynResolved.load(std::memory_order_acquire)) {
        HMODULE user32 = GetModuleHandleW(RR_WS(L"user32.dll"));
        GetAsyncKeyStateFn fn = user32
            ? reinterpret_cast<GetAsyncKeyStateFn>(GetProcAddress(user32, RR_S("GetAsyncKeyState")))
            : nullptr;
        g_dynAsyncKeyState.store(fn, std::memory_order_release);
        g_dynResolved.store(true, std::memory_order_release);
    }
    return g_dynAsyncKeyState.load(std::memory_order_acquire);
}

bool SnapshotFresh(ULONGLONG maxAgeMs) {
    const ULONGLONG last = g_lastMainPollMs.load(std::memory_order_acquire);
    if (!last) return false;
    const ULONGLONG now = GetTickCount64();
    return now >= last && (now - last) <= maxAgeMs;
}

DWORD ActiveWindowThread(HWND window) {
    if (window && IsWindow(window)) {
        const DWORD tid = GetWindowThreadProcessId(window, nullptr);
        if (tid) {
            g_windowThreadId.store(tid, std::memory_order_release);
            return tid;
        }
    }
    if (HWND fg = GetForegroundWindow()) {
        DWORD fgPid = 0;
        const DWORD tid = GetWindowThreadProcessId(fg, &fgPid);
        if (tid && fgPid == GetCurrentProcessId()) {
            g_windowThreadId.store(tid, std::memory_order_release);
            return tid;
        }
    }
    if (HWND active = GetActiveWindow()) {
        const DWORD tid = GetWindowThreadProcessId(active, nullptr);
        if (tid) {
            g_windowThreadId.store(tid, std::memory_order_release);
            return tid;
        }
    }
    return g_windowThreadId.load(std::memory_order_acquire);
}

} // namespace

void PollWindowThread(HWND window) {
    const DWORD winTid = ActiveWindowThread(window);
    if (!winTid || GetCurrentThreadId() != winTid) return;
    BYTE state[256]{};
    if (GetKeyboardState(state)) {
        StoreTable(state);
    }
}

void SnapshotKeys(HWND window, bool captureAllKeys, std::array<bool, 256>& down, bool protectedMode) {
    down.fill(false);
    const DWORD winTid = ActiveWindowThread(window);
    if (winTid && GetCurrentThreadId() == winTid) {
        BYTE state[256]{};
        if (GetKeyboardState(state)) {
            StoreTable(state);
            const int end = captureAllKeys ? 255 : 255;
            for (int vk = 1; vk < end; ++vk) {
                down[static_cast<size_t>(vk)] = (state[vk] & 0x80) != 0;
            }
            return;
        }
    }
    if (SnapshotFresh(250)) {
        for (int vk = 1; vk < 255; ++vk) {
            down[static_cast<size_t>(vk)] = ReadBit(vk);
        }
        return;
    }
    if (const auto fn = ResolveLegacyFallback(protectedMode)) {
        for (int vk = 1; vk < 255; ++vk) {
            down[static_cast<size_t>(vk)] = (fn(vk) & 0x8000) != 0;
        }
    }
}

bool IsKeyDown(int vk, bool protectedMode) {
    if (vk <= 0 || vk >= 255) return false;
    const DWORD winTid = ActiveWindowThread(nullptr);
    if (winTid && GetCurrentThreadId() == winTid) {
        BYTE state[256]{};
        if (GetKeyboardState(state)) {
            StoreTable(state);
            return (state[vk] & 0x80) != 0;
        }
    }
    if (SnapshotFresh(250)) {
        return ReadBit(vk);
    }
    if (const auto fn = ResolveLegacyFallback(protectedMode)) {
        return (fn(vk) & 0x8000) != 0;
    }
    return false;
}

bool IsThreadShiftDown() {
    BYTE state[256]{};
    if (!GetKeyboardState(state)) return false;
    return ((state[VK_SHIFT] | state[VK_LSHIFT] | state[VK_RSHIFT]) & 0x80) != 0;
}

void Reset() {
    for (auto& w : g_keyBits) w.store(0, std::memory_order_release);
    g_lastMainPollMs.store(0, std::memory_order_release);
    g_windowThreadId.store(0, std::memory_order_release);
}

} // namespace rr::input

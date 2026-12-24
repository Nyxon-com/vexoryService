#include "input.h"
#include "config.h"
#include "obf_str.h"
#include <atomic>
#include <cstddef>

namespace rr::input {
namespace {

using GetAsyncKeyStateFn = SHORT(WINAPI*)(int);

std::atomic<uint64_t> g_keyBits[4]{};
std::atomic<ULONGLONG> g_lastMainPollMs{0};
std::atomic<DWORD> g_windowThreadId{0};
std::atomic<HWND> g_gameWindow{nullptr};
std::atomic<GetAsyncKeyStateFn> g_dynAsyncKeyState{nullptr};
std::atomic<bool> g_dynResolved{false};
std::atomic<GetAsyncKeyStateFn> g_testAsyncQuery{nullptr};

void RememberWindow(HWND window) {
    if (window && IsWindow(window)) {
        g_gameWindow.store(window, std::memory_order_release);
    }
}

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

void ReadBitInto(int vk, std::array<bool, 256>& down) {
    if (vk > 0 && vk < 255) down[static_cast<size_t>(vk)] = ReadBit(vk);
}

// Keys the menu/input poller consumes while not capturing a bind. Keeping this
// list bounded avoids copying 255 keyboard bits on every frame.
void PopulateHotKeys(const BYTE (&state)[256], std::array<bool, 256>& down) {
    const int fixedKeys[] = {VK_F4, VK_TAB, VK_LEFT, VK_RIGHT, VK_RETURN, VK_SPACE, VK_ESCAPE,
        VK_SHIFT, VK_LSHIFT, VK_RSHIFT, VK_LBUTTON, VK_RBUTTON, VK_MBUTTON, VK_XBUTTON1, VK_XBUTTON2,
        g_cfg.toggleMenuKey, g_cfg.unloadKey};
    for (const int vk : fixedKeys) {
        if (vk > 0 && vk < 255) down[static_cast<size_t>(vk)] = (state[vk] & 0x80) != 0;
    }
}

void PopulateHotKeysFromBits(std::array<bool, 256>& down) {
    const int fixedKeys[] = {VK_F4, VK_TAB, VK_LEFT, VK_RIGHT, VK_RETURN, VK_SPACE, VK_ESCAPE,
        VK_SHIFT, VK_LSHIFT, VK_RSHIFT, VK_LBUTTON, VK_RBUTTON, VK_MBUTTON, VK_XBUTTON1, VK_XBUTTON2,
        g_cfg.toggleMenuKey, g_cfg.unloadKey};
    for (const int vk : fixedKeys) ReadBitInto(vk, down);
}

GetAsyncKeyStateFn ResolveAsyncFallback() {
    if (const auto testFn = g_testAsyncQuery.load(std::memory_order_acquire)) return testFn;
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

void PopulateHotKeysAsync(GetAsyncKeyStateFn fn, std::array<bool, 256>& down) {
    const int fixedKeys[] = {VK_F4, VK_TAB, VK_LEFT, VK_RIGHT, VK_RETURN, VK_SPACE, VK_ESCAPE,
        VK_SHIFT, VK_LSHIFT, VK_RSHIFT, VK_LBUTTON, VK_RBUTTON, VK_MBUTTON, VK_XBUTTON1, VK_XBUTTON2,
        g_cfg.toggleMenuKey, g_cfg.unloadKey};
    for (const int vk : fixedKeys) {
        if (vk > 0 && vk < 255) down[static_cast<size_t>(vk)] = (fn(vk) & 0x8000) != 0;
    }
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
    if (HWND cached = g_gameWindow.load(std::memory_order_acquire)) {
        if (IsWindow(cached)) {
            const DWORD tid = GetWindowThreadProcessId(cached, nullptr);
            if (tid) {
                g_windowThreadId.store(tid, std::memory_order_release);
                return tid;
            }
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
    RememberWindow(window);
    const DWORD winTid = ActiveWindowThread(window);
    if (!winTid || GetCurrentThreadId() != winTid) return;
    BYTE state[256]{};
    if (GetKeyboardState(state)) {
        StoreTable(state);
    }
}

void SnapshotKeys(HWND window, bool captureAllKeys, std::array<bool, 256>& down, bool protectedMode) {
    (void)protectedMode;
    RememberWindow(window);
    down.fill(false);
    DWORD winTid = g_windowThreadId.load(std::memory_order_acquire);
    if (!winTid || GetCurrentThreadId() == winTid) winTid = ActiveWindowThread(window);
    if (winTid && GetCurrentThreadId() == winTid) {
        BYTE state[256]{};
        if (GetKeyboardState(state)) {
            StoreTable(state);
            if (captureAllKeys) {
                for (int vk = 1; vk < 255; ++vk) {
                    down[static_cast<size_t>(vk)] = (state[vk] & 0x80) != 0;
                }
            } else {
                PopulateHotKeys(state, down);
            }
            return;
        }
    }
    if (SnapshotFresh(250)) {
        if (captureAllKeys) {
            for (int vk = 1; vk < 255; ++vk) down[static_cast<size_t>(vk)] = ReadBit(vk);
        } else {
            PopulateHotKeysFromBits(down);
        }
        return;
    }
    // Render-thread fallback when the window-thread hook has not ticked yet
    // (boot/lobby/loading or when the script updater class is obfuscated).
    if (const auto fn = ResolveAsyncFallback()) {
        if (captureAllKeys) {
            for (int vk = 1; vk < 255; ++vk) {
                down[static_cast<size_t>(vk)] = (fn(vk) & 0x8000) != 0;
            }
        } else {
            PopulateHotKeysAsync(fn, down);
        }
    }
}

bool IsKeyDown(int vk, bool protectedMode) {
    (void)protectedMode;
    if (vk <= 0 || vk >= 255) return false;
    const DWORD selfTid = GetCurrentThreadId();
    const DWORD winTid = g_windowThreadId.load(std::memory_order_acquire);
    // PollWindowThread refreshes the bit table once per Unity main tick; reuse
    // it inside the tick instead of paying Win32 window/keyboard queries per key.
    if (winTid != 0 && selfTid == winTid && SnapshotFresh(50)) return ReadBit(vk);
    if (SnapshotFresh(250)) return ReadBit(vk);
    const DWORD activeTid = (winTid != 0) ? winTid : ActiveWindowThread(nullptr);
    if (activeTid && selfTid == activeTid) {
        BYTE state[256]{};
        if (GetKeyboardState(state)) {
            StoreTable(state);
            return (state[vk] & 0x80) != 0;
        }
    }
    if (const auto fn = ResolveAsyncFallback()) {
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
    g_gameWindow.store(nullptr, std::memory_order_release);
}

void SetAsyncQueryForTest(GetAsyncKeyStateFn fn) {
    g_testAsyncQuery.store(fn, std::memory_order_release);
}

} // namespace rr::input

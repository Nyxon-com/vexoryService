#pragma once

#include <windows.h>
#include <array>
#include <cstdint>

namespace rr::input {

// Captures the 256-key Win32 virtual key table from the window's own thread
// using GetKeyboardState (never calls hooked win32u!NtUserGetAsyncKeyState).
// Call periodically from Unity main-thread hooks (or directly from single-threaded tests).
void PollWindowThread(HWND window);

// Reads key states into `down` (`down[vk]` = true if held) for either the
// window's owning thread or the freshest main-thread snapshot. If `protectedMode`
// is false and no main-thread snapshot is active, falls back safely to a
// dynamically resolved query without creating a static GetAsyncKeyState IAT entry.
void SnapshotKeys(HWND window, bool captureAllKeys, std::array<bool, 256>& down, bool protectedMode);

// Queries whether virtual key `vk` is currently held, using the main-thread
// GetKeyboardState snapshot (or thread-local GetKeyboardState if on the foreground
// thread). In non-protected mode only, dynamically falls back if needed.
bool IsKeyDown(int vk, bool protectedMode);

// Returns true when Shift is held in the calling thread's message state
// (honors SetKeyboardState in tests without importing GetKeyState).
bool IsThreadShiftDown();

// Clears cached input snapshot state (useful when resetting tests or detaching).
void Reset();

// Test-only override for the dynamic async fallback query.
void SetAsyncQueryForTest(SHORT(WINAPI* fn)(int));

} // namespace rr::input

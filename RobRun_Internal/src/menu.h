#pragma once
#include <windows.h>
#include <array>

namespace rr::menu {

bool HandleWindowMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
bool IsCapturingInput();
struct InputSnapshot {
    std::array<bool, 256> down{};
    POINT cursor{};
    bool pointerValid = false;
    bool focused = false;
    ULONGLONG timeMs = 0;
};
void PollInput(HWND hWnd);
bool HasInputFocus(HWND hWnd);
void ResetInput(HWND hWnd);
void RenderFrame();
#ifdef RR_RENDERER_TESTING
namespace testing {
// A negative delta restores the monotonic frame clock.
void SetFrameDelta(float elapsedMs);
void PollInput(HWND hWnd, const InputSnapshot& snapshot);
void ResetInput(HWND hWnd);
bool ControlBounds(const void* target, float* rectangle);
bool ChoiceBounds(const void* target, int direction, float* rectangle);
bool NavigationBounds(int page, float* rectangle);
bool SubpageBounds(int page, float* rectangle);
bool ReadWalkPreview(float* playBounds, float* trackBounds, bool& playing, float& cycle);
void PanelBounds(float* rectangle);
}
#endif

} // namespace rr::menu

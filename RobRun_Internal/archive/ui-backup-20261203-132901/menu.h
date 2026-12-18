#pragma once
#include <windows.h>

namespace rr::menu {

bool HandleWindowMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
bool IsCapturingInput();
void PollCursor(HWND hWnd);
void PollHotkeys(HWND hWnd);
void RenderFrame();
#ifdef RR_RENDERER_TESTING
namespace testing {
bool ControlBounds(const void* target, float* rectangle);
bool ChoiceBounds(const void* target, int direction, float* rectangle);
bool NavigationBounds(int page, float* rectangle);
bool SubpageBounds(int page, float* rectangle);
void PanelBounds(float* rectangle);
}
#endif

} // namespace rr::menu

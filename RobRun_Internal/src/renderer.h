#pragma once
#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <cstdint>

namespace rr::renderer {

bool Initialize();
void Shutdown();

// Vtable-patch delivery: the kernel-side stager owns the slot write, so the
// internal only has to adopt the originals it was handed and expose detours
// with the real signatures. No dummy device and no vtable write in here.
void SetInjectedOriginals(void* originalPresent, void* originalResizeBuffers);
HRESULT STDMETHODCALLTYPE PresentDetour(IDXGISwapChain* swapChain, UINT syncInterval, UINT flags);
HRESULT STDMETHODCALLTYPE ResizeDetour(IDXGISwapChain* swapChain, UINT bufferCount,
                                       UINT width, UINT height, DXGI_FORMAT format,
                                       UINT swapChainFlags);

int GetScreenWidth();
int GetScreenHeight();
HWND GetGameWindow();

// Immediate-mode 2D draw primitives (RGBA 0xRRGGBBAA helper or ABGR packed)
uint32_t PackColor(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255);
void DrawRectFilled(float x, float y, float w, float h, uint32_t col);
void DrawRectGradientV(float x, float y, float w, float h, uint32_t colTop, uint32_t colBottom);
void DrawRectGradientH(float x, float y, float w, float h, uint32_t colLeft, uint32_t colRight);
void DrawRectOutline(float x, float y, float w, float h, float thickness, uint32_t col);
void DrawRoundedRectFilled(float x, float y, float w, float h, float radius, uint32_t col);
void DrawRoundedRectGradientV(float x, float y, float w, float h, float radius, uint32_t colTop, uint32_t colBottom);
void DrawRoundedRectOutline(float x, float y, float w, float h, float radius, float thickness, uint32_t col);
void DrawTriangleFilled(float x1, float y1, float x2, float y2, float x3, float y3, uint32_t col);
void DrawCircleFilled(float cx, float cy, float radius, uint32_t col, int segments = 16);
void DrawCircleOutline(float cx, float cy, float radius, float thickness, uint32_t col, int segments = 48);
void DrawLine(float x1, float y1, float x2, float y2, float thickness, uint32_t col);
void DrawGlowLine(float x1, float y1, float x2, float y2, float thickness,
                  uint32_t startColor, uint32_t endColor, float glow);
void DrawText(float x, float y, uint32_t col, const char* text, float scale = 1.0f);
void DrawTextRegular(float x, float y, uint32_t col, const char* text, float scale = 1.0f);
void DrawTextShadowed(float x, float y, uint32_t col, const char* text, float scale = 1.0f);
// Pixels are copied into an immutable native texture on first use; the pointer
// identifies a stable source atlas. Device resources are released by Shutdown.
bool DrawImageRgba(const uint32_t* pixels, uint32_t textureWidth, uint32_t textureHeight,
                   float x, float y, float width, float height,
                   float u0 = 0.0f, float v0 = 0.0f, float u1 = 1.0f, float v1 = 1.0f,
                   uint32_t color = 0xFFFFFFFFu);
float MeasureTextWidth(const char* text, float scale = 1.0f);
float MeasureTextWidthRegular(const char* text, float scale = 1.0f);
float GetTextHeight(float scale = 1.0f);
// Counts failed GPU uploads for RGBA image draws (atlas decode vs. driver).
uint32_t ImageUploadFailureCount();

// Applies a common fade to a group of already tinted primitives.
class ScopedOpacity {
public:
    explicit ScopedOpacity(float opacity);
    ~ScopedOpacity();
    ScopedOpacity(const ScopedOpacity&) = delete;
    ScopedOpacity& operator=(const ScopedOpacity&) = delete;
private:
    size_t first_;
    float opacity_;
};
#ifdef RR_RENDERER_TESTING
namespace testing { void SetDrawCallback(void (*callback)()); }
#endif

} // namespace rr::renderer

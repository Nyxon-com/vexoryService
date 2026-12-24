#include "renderer.h"
#include "eac_guard.h"
#include <cstdio>
#include <cstring>
#include <array>

namespace {
int drawCalls = 0;
int screenWidth = 800;
int screenHeight = 600;
struct Line { float x1, y1, x2, y2; uint32_t color; };
std::array<Line, 8192> lines{};
size_t lineCount = 0;
std::array<float, 4> lastOutline{};
uint32_t lastOutlineColor = 0;
bool hasOutline = false;
std::array<std::array<char, 96>, 512> drawnTexts{};
size_t drawnTextCount = 0;
void RecordText(const char* text) {
    if (!text || !*text || drawnTextCount >= drawnTexts.size()) return;
    std::snprintf(drawnTexts[drawnTextCount].data(), drawnTexts[drawnTextCount].size(), "%s", text);
    ++drawnTextCount;
}
}

extern "C" void RRTestResetDrawCalls() { drawCalls = 0; lineCount = 0; hasOutline = false; drawnTextCount = 0; }
extern "C" int RRTestDrawCalls() { return drawCalls; }
extern "C" void RRTestSetViewport(int width, int height) { screenWidth = width; screenHeight = height; }
extern "C" size_t RRTestLineCount() { return lineCount; }
extern "C" bool RRTestGetLine(size_t index, float* coordinates, uint32_t* color) {
    if (index >= lineCount || !coordinates || !color) return false;
    const auto& line = lines[index];
    coordinates[0] = line.x1;
    coordinates[1] = line.y1;
    coordinates[2] = line.x2;
    coordinates[3] = line.y2;
    *color = line.color;
    return true;
}
extern "C" bool RRTestLastOutline(float* rectangle, uint32_t* color) {
    if (!hasOutline || !rectangle || !color) return false;
    std::memcpy(rectangle, lastOutline.data(), sizeof(lastOutline));
    *color = lastOutlineColor;
    return true;
}
extern "C" bool RRTestHasDrawnText(const char* exactText) {
    if (!exactText) return false;
    for (size_t i = 0; i < drawnTextCount; ++i) {
        if (std::strcmp(drawnTexts[i].data(), exactText) == 0) return true;
    }
    return false;
}
extern "C" bool RRTestHasDrawnTextContaining(const char* needle) {
    if (!needle || !*needle) return false;
    for (size_t i = 0; i < drawnTextCount; ++i) {
        if (std::strstr(drawnTexts[i].data(), needle) != nullptr) return true;
    }
    return false;
}

// Feature tests isolate scheduling and model updates from a graphics device and
// from every anti-cheat integration. No protection callbacks run in this target.
namespace rr::eac_guard {
bool Initialize() { return true; }
void EnsureEosPInvokeGuard() {}
void MaintainStartupGuard(void*) {}
}

namespace rr::renderer {
bool Initialize() { return true; }
void Shutdown() {}
int GetScreenWidth() { return screenWidth; }
int GetScreenHeight() { return screenHeight; }
HWND GetGameWindow() { return nullptr; }
uint32_t PackColor(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    return static_cast<uint32_t>(r) | (static_cast<uint32_t>(g) << 8) |
        (static_cast<uint32_t>(b) << 16) | (static_cast<uint32_t>(a) << 24);
}
void DrawRectFilled(float, float, float, float, uint32_t) { ++drawCalls; }
void DrawRectGradientV(float, float, float, float, uint32_t, uint32_t) { ++drawCalls; }
void DrawRectGradientH(float, float, float, float, uint32_t, uint32_t) { ++drawCalls; }
void DrawRectOutline(float x, float y, float width, float height, float, uint32_t color) {
    ++drawCalls;
    lastOutline = {x, y, width, height};
    lastOutlineColor = color;
    hasOutline = true;
}
void DrawRoundedRectFilled(float, float, float, float, float, uint32_t) { ++drawCalls; }
void DrawRoundedRectOutline(float, float, float, float, float, float, uint32_t) { ++drawCalls; }
void DrawCircleFilled(float, float, float, uint32_t, int) { ++drawCalls; }
void DrawCircleOutline(float, float, float, float, uint32_t, int) { ++drawCalls; }
void DrawTriangleFilled(float, float, float, float, float, float, uint32_t) {}
void DrawLine(float x1, float y1, float x2, float y2, float, uint32_t color) {
    ++drawCalls;
    if (lineCount < lines.size()) lines[lineCount++] = {x1, y1, x2, y2, color};
}
void DrawGlowLine(float x1, float y1, float x2, float y2, float, uint32_t, uint32_t, float) {
    ++drawCalls;
    if (lineCount < lines.size()) lines[lineCount++] = {x1, y1, x2, y2, 0};
}
void DrawText(float, float, uint32_t, const char* text, float) { ++drawCalls; RecordText(text); }
void DrawTextRegular(float, float, uint32_t, const char* text, float) { ++drawCalls; RecordText(text); }
void DrawTextShadowed(float, float, uint32_t, const char* text, float) { ++drawCalls; RecordText(text); }
bool DrawImageRgba(const uint32_t*, uint32_t, uint32_t, float, float, float, float,
                  float, float, float, float, uint32_t) { ++drawCalls; return true; }
float MeasureTextWidth(const char* text, float scale) {
    return text ? static_cast<float>(std::strlen(text)) * 8.0f * scale : 0.0f;
}
float GetTextHeight(float scale) { return 12.0f * scale; }
float MeasureTextWidthRegular(const char* text, float scale) { return MeasureTextWidth(text, scale); }
}

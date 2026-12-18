#include "renderer.h"
#include "runtime.h"
#include "config.h"
#include "il2cpp.h"
#include "hook_engine.h"
#include "noclip.h"
#include "menu.h"
#include "diagnostics.h"
#include <d3dcompiler.h>
#include <vector>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <mutex>
#include <array>

namespace rr::renderer {

#ifdef RR_RENDERER_TESTING
// The renderer tests link this file without main.cpp, so the breadcrumb sink
// is stubbed out here rather than dragged in as a dependency.
namespace rr::runtime {
inline void Mark(unsigned long) {}
}
#endif

namespace {

struct Vertex2D {
    float x, y;
    float u, v;
    uint32_t col;
};

using fnPresent = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT);
using fnResizeBuffers = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT, UINT, DXGI_FORMAT, UINT);
using fnD3D11CreateDeviceAndSwapChain = HRESULT(WINAPI*)(
    IDXGIAdapter*, D3D_DRIVER_TYPE, HMODULE, UINT,
    const D3D_FEATURE_LEVEL*, UINT, UINT,
    const DXGI_SWAP_CHAIN_DESC*, IDXGISwapChain**,
    ID3D11Device**, D3D_FEATURE_LEVEL*, ID3D11DeviceContext**);
using fnD3DCompile = HRESULT(WINAPI*)(
    LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO*, ID3DInclude*,
    LPCSTR, LPCSTR, UINT, UINT, ID3DBlob**, ID3DBlob**);

fnPresent oPresent = nullptr;
fnResizeBuffers oResizeBuffers = nullptr;
WNDPROC oWndProc = nullptr;
std::recursive_mutex g_renderMutex;
std::atomic<HWND> g_hwnd{nullptr};
IDXGISwapChain* g_resizingSwapChain = nullptr;

struct WindowBinding { HWND window = nullptr; WNDPROC original = nullptr; };
constexpr size_t kMaxWindowBindings = 16;
std::array<WindowBinding, kMaxWindowBindings> g_windowBindings{};
std::mutex g_windowMutex;

IDXGISwapChain* g_swapChain = nullptr;
ID3D11Device* g_device = nullptr;
ID3D11DeviceContext* g_context = nullptr;
ID3D11RenderTargetView* g_rtv = nullptr;
ID3D11VertexShader* g_vs = nullptr;
ID3D11PixelShader* g_ps = nullptr;
ID3D11InputLayout* g_inputLayout = nullptr;
ID3D11Buffer* g_vb = nullptr;
ID3D11Buffer* g_cb = nullptr;
ID3D11BlendState* g_blend = nullptr;
ID3D11RasterizerState* g_rast = nullptr;
ID3D11DepthStencilState* g_dss = nullptr;
ID3D11SamplerState* g_sampler = nullptr;
ID3D11Texture2D* g_fontTex = nullptr;
ID3D11ShaderResourceView* g_fontSrv = nullptr;

std::atomic<int> g_width{1920};
std::atomic<int> g_height{1080};
bool g_initializedResources = false;
constexpr size_t kMaxVertices = 65532; // Whole triangles per dynamic-buffer upload.
constexpr size_t kMaxFrameVertices = kMaxVertices * 16;
std::vector<Vertex2D> g_vertices;
struct TextureBatch { size_t first = 0, count = 0; ID3D11ShaderResourceView* texture = nullptr; };
std::vector<TextureBatch> g_textureBatches;
size_t g_batchFirst = 0;
ID3D11ShaderResourceView* g_batchTexture = nullptr;
uint64_t g_textureFrame = 0;
constexpr size_t kMaxTextureBatches = 2048;
struct ImageTexture {
    const uint32_t* pixels = nullptr;
    uint32_t width = 0, height = 0;
    uint64_t lastFrame = 0;
    ID3D11ShaderResourceView* view = nullptr;
};
std::array<ImageTexture, 32> g_imageTextures{};
#ifdef RR_RENDERER_TESTING
void (*g_testDrawCallback)() = nullptr;
#endif

bool g_useGdiFont = false;
int g_atlasTexW = 96;
int g_atlasTexH = 56;
float g_whiteU = 2.0f / 96.0f;
float g_whiteV = 50.0f / 56.0f;
float g_gdiLineHeight = 16.0f;
float g_gdiRegularLineHeight = 16.0f;
struct GlyphMetric {
    float u0 = 0.0f;
    float v0 = 0.0f;
    float u1 = 0.0f;
    float v1 = 0.0f;
    float drawW = 8.0f;
    float advance = 8.0f;
};
GlyphMetric g_gdiGlyphs[95]{};
GlyphMetric g_gdiRegularGlyphs[95]{};

// Compact 5x7 font bitmaps for printable ASCII 32..126 (row-major 5-bit rows, 7 bytes per char)
static const uint8_t kFont5x7[95][7] = {
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // ' '
    {0x04,0x04,0x04,0x04,0x00,0x00,0x04}, // '!'
    {0x0A,0x0A,0x0A,0x00,0x00,0x00,0x00}, // '"'
    {0x0A,0x0A,0x1F,0x0A,0x1F,0x0A,0x0A}, // '#'
    {0x04,0x0F,0x14,0x0E,0x05,0x1E,0x04}, // '$'
    {0x18,0x19,0x02,0x04,0x08,0x13,0x03}, // '%'
    {0x08,0x14,0x14,0x08,0x15,0x12,0x0D}, // '&'
    {0x06,0x04,0x08,0x00,0x00,0x00,0x00}, // '''
    {0x02,0x04,0x08,0x08,0x08,0x04,0x02}, // '('
    {0x08,0x04,0x02,0x02,0x02,0x04,0x08}, // ')'
    {0x00,0x04,0x15,0x0E,0x15,0x04,0x00}, // '*'
    {0x00,0x04,0x04,0x1F,0x04,0x04,0x00}, // '+'
    {0x00,0x00,0x00,0x00,0x06,0x04,0x08}, // ','
    {0x00,0x00,0x00,0x1F,0x00,0x00,0x00}, // '-'
    {0x00,0x00,0x00,0x00,0x00,0x06,0x06}, // '.'
    {0x01,0x02,0x02,0x04,0x08,0x08,0x10}, // '/'
    {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}, // '0'
    {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}, // '1'
    {0x0E,0x11,0x01,0x06,0x08,0x10,0x1F}, // '2'
    {0x1F,0x01,0x02,0x06,0x01,0x11,0x0E}, // '3'
    {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}, // '4'
    {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}, // '5'
    {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}, // '6'
    {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}, // '7'
    {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}, // '8'
    {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}, // '9'
    {0x00,0x06,0x06,0x00,0x06,0x06,0x00}, // ':'
    {0x00,0x06,0x06,0x00,0x06,0x04,0x08}, // ';'
    {0x02,0x04,0x08,0x10,0x08,0x04,0x02}, // '<'
    {0x00,0x00,0x1F,0x00,0x1F,0x00,0x00}, // '='
    {0x08,0x04,0x02,0x01,0x02,0x04,0x08}, // '>'
    {0x0E,0x11,0x01,0x02,0x04,0x00,0x04}, // '?'
    {0x0E,0x11,0x17,0x15,0x17,0x10,0x0E}, // '@'
    {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}, // 'A'
    {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}, // 'B'
    {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}, // 'C'
    {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C}, // 'D'
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}, // 'E'
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}, // 'F'
    {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}, // 'G'
    {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}, // 'H'
    {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}, // 'I'
    {0x07,0x02,0x02,0x02,0x02,0x12,0x0C}, // 'J'
    {0x11,0x12,0x14,0x18,0x14,0x12,0x11}, // 'K'
    {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}, // 'L'
    {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}, // 'M'
    {0x11,0x11,0x19,0x15,0x13,0x11,0x11}, // 'N'
    {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}, // 'O'
    {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}, // 'P'
    {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}, // 'Q'
    {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}, // 'R'
    {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}, // 'S'
    {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}, // 'T'
    {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}, // 'U'
    {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}, // 'V'
    {0x11,0x11,0x11,0x15,0x15,0x1B,0x11}, // 'W'
    {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}, // 'X'
    {0x11,0x11,0x0A,0x04,0x04,0x04,0x04}, // 'Y'
    {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}, // 'Z'
    {0x0E,0x08,0x08,0x08,0x08,0x08,0x0E}, // '['
    {0x10,0x08,0x08,0x04,0x02,0x02,0x01}, // '\'
    {0x0E,0x02,0x02,0x02,0x02,0x02,0x0E}, // ']'
    {0x04,0x0A,0x11,0x00,0x00,0x00,0x00}, // '^'
    {0x00,0x00,0x00,0x00,0x00,0x00,0x1F}, // '_'
    {0x08,0x04,0x02,0x00,0x00,0x00,0x00}, // '`'
    {0x00,0x00,0x0E,0x01,0x0F,0x11,0x0F}, // 'a'
    {0x10,0x10,0x16,0x19,0x11,0x11,0x1E}, // 'b'
    {0x00,0x00,0x0E,0x10,0x10,0x11,0x0E}, // 'c'
    {0x01,0x01,0x0D,0x13,0x11,0x11,0x0F}, // 'd'
    {0x00,0x00,0x0E,0x11,0x1F,0x10,0x0E}, // 'e'
    {0x06,0x09,0x08,0x1C,0x08,0x08,0x08}, // 'f'
    {0x00,0x00,0x0F,0x11,0x0F,0x01,0x0E}, // 'g'
    {0x10,0x10,0x16,0x19,0x11,0x11,0x11}, // 'h'
    {0x04,0x00,0x0C,0x04,0x04,0x04,0x0E}, // 'i'
    {0x02,0x00,0x06,0x02,0x02,0x12,0x0C}, // 'j'
    {0x10,0x10,0x12,0x14,0x18,0x14,0x12}, // 'k'
    {0x0C,0x04,0x04,0x04,0x04,0x04,0x0E}, // 'l'
    {0x00,0x00,0x1A,0x15,0x15,0x11,0x11}, // 'm'
    {0x00,0x00,0x16,0x19,0x11,0x11,0x11}, // 'n'
    {0x00,0x00,0x0E,0x11,0x11,0x11,0x0E}, // 'o'
    {0x00,0x00,0x1E,0x11,0x1E,0x10,0x10}, // 'p'
    {0x00,0x00,0x0D,0x13,0x0F,0x01,0x01}, // 'q'
    {0x00,0x00,0x16,0x19,0x10,0x10,0x10}, // 'r'
    {0x00,0x00,0x0E,0x10,0x0E,0x01,0x1E}, // 's'
    {0x08,0x08,0x1C,0x08,0x08,0x09,0x06}, // 't'
    {0x00,0x00,0x11,0x11,0x11,0x13,0x0D}, // 'u'
    {0x00,0x00,0x11,0x11,0x11,0x0A,0x04}, // 'v'
    {0x00,0x00,0x11,0x11,0x15,0x15,0x0A}, // 'w'
    {0x00,0x00,0x11,0x0A,0x04,0x0A,0x11}, // 'x'
    {0x00,0x00,0x11,0x11,0x0F,0x01,0x0E}, // 'y'
    {0x00,0x00,0x1F,0x02,0x04,0x08,0x1F}, // 'z'
    {0x02,0x04,0x04,0x08,0x04,0x04,0x02}, // '{'
    {0x04,0x04,0x04,0x04,0x04,0x04,0x04}, // '|'
    {0x08,0x04,0x04,0x02,0x04,0x04,0x08}, // '}'
    {0x00,0x00,0x08,0x15,0x02,0x00,0x00}, // '~'
};

constexpr int kAtlasCellW = 6;
constexpr int kAtlasCellH = 8;
constexpr int kAtlasCols = 16;
constexpr int kAtlasRows = 7; // 6 rows for 96 glyphs + top/bottom white pixel row (cell 96 = solid white)
constexpr int kAtlasW = kAtlasCols * kAtlasCellW; // 96
constexpr int kAtlasH = kAtlasRows * kAtlasCellH; // 56

void ReleaseRenderTarget() {
    if (g_rtv) { g_rtv->Release(); g_rtv = nullptr; }
}

void SwitchTexture(ID3D11ShaderResourceView* next) {
    if (g_vertices.size() > g_batchFirst)
        g_textureBatches.push_back({g_batchFirst, g_vertices.size() - g_batchFirst, g_batchTexture});
    g_batchFirst = g_vertices.size();
    g_batchTexture = next;
}

ID3D11ShaderResourceView* ImageView(const uint32_t* pixels, uint32_t width, uint32_t height) {
    ImageTexture* slot = nullptr;
    for (auto& image : g_imageTextures) {
        if (image.pixels == pixels && image.width == width && image.height == height && image.view) {
            image.lastFrame = g_textureFrame;
            return image.view;
        }
        if (!image.view) slot = &image;
    }
    if (!slot) {
        for (auto& image : g_imageTextures)
            if (image.lastFrame != g_textureFrame && (!slot || image.lastFrame < slot->lastFrame)) slot = &image;
    }
    // A texture referenced by this frame's ordered draw list cannot be evicted.
    if (!slot || !g_device) return nullptr;
    D3D11_TEXTURE2D_DESC description{};
    description.Width = width; description.Height = height;
    description.MipLevels = 1; description.ArraySize = 1;
    description.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    description.SampleDesc.Count = 1;
    description.Usage = D3D11_USAGE_IMMUTABLE;
    description.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    const D3D11_SUBRESOURCE_DATA source{pixels, static_cast<UINT>(width * sizeof(uint32_t)), 0};
    ID3D11Texture2D* texture = nullptr;
    if (FAILED(g_device->CreateTexture2D(&description, &source, &texture)) || !texture) return nullptr;
    ID3D11ShaderResourceView* view = nullptr;
    const HRESULT result = g_device->CreateShaderResourceView(texture, nullptr, &view);
    texture->Release();
    if (FAILED(result) || !view) return nullptr;
    if (slot->view) slot->view->Release();
    *slot = {pixels, width, height, g_textureFrame, view};
    return view;
}

void CreateRenderTarget() {
    if (!g_swapChain || !g_device) return;
    ID3D11Texture2D* backBuf = nullptr;
    if (SUCCEEDED(g_swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuf))) && backBuf) {
        g_device->CreateRenderTargetView(backBuf, nullptr, &g_rtv);
        D3D11_TEXTURE2D_DESC desc{};
        backBuf->GetDesc(&desc);
        g_width = static_cast<int>(desc.Width);
        g_height = static_cast<int>(desc.Height);
        backBuf->Release();
    }
}

bool BuildGdiFontPixels(std::vector<uint32_t>& outPixels, int& outW, int& outH) {
    constexpr int kCellW = 32;
    constexpr int kCellH = 32;
    constexpr int kCols = 16;
    constexpr int kRowsPerWeight = 7;
    constexpr int kRows = kRowsPerWeight * 2;
    outW = kCols * kCellW; // 512
    outH = kRows * kCellH; // Both weights share a single texture and draw batch.

    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = outW;
    bmi.bmiHeader.biHeight = -outH; // top-down
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    void* dibBits = nullptr;
    HDC memDc = CreateCompatibleDC(nullptr);
    if (!memDc) return false;
    HBITMAP dib = CreateDIBSection(memDc, &bmi, DIB_RGB_COLORS, &dibBits, nullptr, 0);
    if (!dib || !dibBits) {
        if (dib) DeleteObject(dib);
        DeleteDC(memDc);
        return false;
    }
    rr::runtime::Mark(0xE8);

    HFONT font = CreateFontW(
        -16, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    HFONT regularFont = CreateFontW(
        -16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    if (!font || !regularFont) {
        if (font) DeleteObject(font);
        if (regularFont) DeleteObject(regularFont);
        DeleteObject(dib);
        DeleteDC(memDc);
        return false;
    }
    rr::runtime::Mark(0xE9);

    HGDIOBJ oldBmp = SelectObject(memDc, dib);
    HGDIOBJ oldFont = SelectObject(memDc, font);
    SetBkMode(memDc, TRANSPARENT);
    SetTextColor(memDc, RGB(255, 255, 255));
    std::memset(dibBits, 0, static_cast<size_t>(outW) * static_cast<size_t>(outH) * 4);

    for (int weight = 0; weight < 2; ++weight) {
        SelectObject(memDc, weight ? regularFont : font);
        auto* glyphs = weight ? g_gdiRegularGlyphs : g_gdiGlyphs;
        auto& lineHeight = weight ? g_gdiRegularLineHeight : g_gdiLineHeight;
        TEXTMETRICW tm{};
        lineHeight = GetTextMetricsW(memDc, &tm) && tm.tmHeight > 4
            ? static_cast<float>(tm.tmHeight) : 16.0f;
        for (int ch = 0; ch < 95; ++ch) {
            wchar_t wc = static_cast<wchar_t>(32 + ch);
            const int gx = (ch % kCols) * kCellW;
            const int gy = (ch / kCols + weight * kRowsPerWeight) * kCellH;
            SIZE sz{};
            GetTextExtentPoint32W(memDc, &wc, 1, &sz);
            const int advance = sz.cx >= 2 ? static_cast<int>(sz.cx) : 5;
            const int drawWidth = (std::min)(advance + 2, kCellW - 2);
            TextOutW(memDc, gx + 1, gy + 1, &wc, 1);
            auto& m = glyphs[ch];
            m.u0 = static_cast<float>(gx + 1) / static_cast<float>(outW);
            m.v0 = static_cast<float>(gy + 1) / static_cast<float>(outH);
            m.u1 = static_cast<float>(gx + 1 + drawWidth) / static_cast<float>(outW);
            m.v1 = static_cast<float>(gy + 1 + static_cast<int>(lineHeight)) / static_cast<float>(outH);
            m.drawW = static_cast<float>(drawWidth);
            m.advance = static_cast<float>(advance);
        }
    }

    GdiFlush();
    rr::runtime::Mark(0xEA);

    outPixels.assign(static_cast<size_t>(outW) * static_cast<size_t>(outH), 0x00FFFFFFu);
    const auto* raw = reinterpret_cast<const uint32_t*>(dibBits);
    const size_t total = static_cast<size_t>(outW) * static_cast<size_t>(outH);
    for (size_t i = 0; i < total; ++i) {
        uint32_t px = raw[i];
        uint32_t lum = (px >> 8) & 0xFFu; // R==G==B under ANTIALIASED_QUALITY
        outPixels[i] = 0x00FFFFFFu | (lum << 24);
    }

    // Solid white block at row 6, col 0 with clean margin for bilinear filtering
    const int blockY0 = 6 * kCellH;
    for (int r = 0; r < 24; ++r) {
        for (int c = 0; c < 24; ++c) {
            outPixels[static_cast<size_t>(blockY0 + r) * outW + c] = 0xFFFFFFFFu;
        }
    }
    g_whiteU = 12.0f / static_cast<float>(outW);
    g_whiteV = static_cast<float>(blockY0 + 12) / static_cast<float>(outH);

    SelectObject(memDc, oldFont);
    SelectObject(memDc, oldBmp);
    DeleteObject(font);
    DeleteObject(regularFont);
    DeleteObject(dib);
    DeleteDC(memDc);
    return true;
}

bool CreateDeviceResources(IDXGISwapChain* pSwapChain) {
    if (g_initializedResources) return true;
    g_swapChain = pSwapChain;
    rr::runtime::Mark(0xE0);
    if (FAILED(pSwapChain->GetDevice(IID_PPV_ARGS(&g_device))) || !g_device)
        return false;
    rr::runtime::Mark(0xE1);
    g_device->GetImmediateContext(&g_context);
    if (!g_context) return false;

    DXGI_SWAP_CHAIN_DESC sd{};
    pSwapChain->GetDesc(&sd);
    g_hwnd = sd.OutputWindow;
    g_width = static_cast<int>(sd.BufferDesc.Width);
    g_height = static_cast<int>(sd.BufferDesc.Height);
    CreateRenderTarget();
    rr::runtime::Mark(0xE2);

    HMODULE d3dc = GetModuleHandleW(L"d3dcompiler_47.dll");
    if (!d3dc) d3dc = LoadLibraryW(L"d3dcompiler_47.dll");
    if (!d3dc) return false;
    rr::runtime::Mark(0xE3);
    auto pD3DCompile = reinterpret_cast<fnD3DCompile>(GetProcAddress(d3dc, "D3DCompile"));
    if (!pD3DCompile) return false;
    rr::runtime::Mark(0xE4);

    static const char* kVsSrc =
        "cbuffer CB : register(b0) { float2 ScreenSize; float2 Pad; };\n"
        "struct VS_IN { float2 pos : POSITION; float2 uv : TEXCOORD0; float4 col : COLOR0; };\n"
        "struct PS_IN { float4 pos : SV_POSITION; float2 uv : TEXCOORD0; float4 col : COLOR0; };\n"
        "PS_IN main(VS_IN i) {\n"
        "  PS_IN o;\n"
        "  float nx = (i.pos.x / ScreenSize.x) * 2.0f - 1.0f;\n"
        "  float ny = 1.0f - (i.pos.y / ScreenSize.y) * 2.0f;\n"
        "  o.pos = float4(nx, ny, 0.0f, 1.0f);\n"
        "  o.uv = i.uv;\n"
        "  o.col = i.col;\n"
        "  return o;\n"
        "}\n";

    static const char* kPsSrc =
        "Texture2D FontTex : register(t0);\n"
        "SamplerState FontSamp : register(s0);\n"
        "struct PS_IN { float4 pos : SV_POSITION; float2 uv : TEXCOORD0; float4 col : COLOR0; };\n"
        "float4 main(PS_IN i) : SV_Target {\n"
        "  return i.col * FontTex.Sample(FontSamp, i.uv);\n"
        "}\n";

    ID3DBlob* vsBlob = nullptr;
    ID3DBlob* psBlob = nullptr;
    if (FAILED(pD3DCompile(kVsSrc, strlen(kVsSrc), nullptr, nullptr, nullptr, "main", "vs_4_0", 0, 0, &vsBlob, nullptr)))
        return false;
    if (FAILED(pD3DCompile(kPsSrc, strlen(kPsSrc), nullptr, nullptr, nullptr, "main", "ps_4_0", 0, 0, &psBlob, nullptr))) {
        vsBlob->Release();
        return false;
    }

    g_device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &g_vs);
    g_device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &g_ps);

    D3D11_INPUT_ELEMENT_DESC layoutDesc[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT,   0, 0,  D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,   0, 8,  D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR",    0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 16, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };
    g_device->CreateInputLayout(layoutDesc, 3, vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), &g_inputLayout);
    vsBlob->Release();
    psBlob->Release();

    D3D11_BUFFER_DESC vbd{};
    vbd.Usage = D3D11_USAGE_DYNAMIC;
    vbd.ByteWidth = static_cast<UINT>(kMaxVertices * sizeof(Vertex2D));
    vbd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    vbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    g_device->CreateBuffer(&vbd, nullptr, &g_vb);

    D3D11_BUFFER_DESC cbd{};
    cbd.Usage = D3D11_USAGE_DYNAMIC;
    cbd.ByteWidth = 16;
    cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    g_device->CreateBuffer(&cbd, nullptr, &g_cb);

    // Build antialiased Segoe UI atlas via GDI32 (fallback to compact 5x7 bitmap font).
    // Under a protected launch the GDI atlas path is skipped: it renders text
    // through the font driver inside the EAC-protected process, and the plain
    // bitmap atlas costs nothing but a slightly coarser face.
    std::vector<uint32_t> pixels;
    rr::runtime::Mark(0xE5);
    if (!::rr::g_cfg.protectedLaunch && BuildGdiFontPixels(pixels, g_atlasTexW, g_atlasTexH)) {
        g_useGdiFont = true;
    } else {
        g_useGdiFont = false;
        g_atlasTexW = kAtlasW;
        g_atlasTexH = kAtlasH;
        g_whiteU = 2.5f / static_cast<float>(kAtlasW);
        g_whiteV = (6.0f * kAtlasCellH + 2.5f) / static_cast<float>(kAtlasH);
        pixels.assign(kAtlasW * kAtlasH, 0x00FFFFFFu);
        for (int ch = 0; ch < 95; ++ch) {
            int gx = (ch % kAtlasCols) * kAtlasCellW;
            int gy = (ch / kAtlasCols) * kAtlasCellH;
            for (int r = 0; r < 7; ++r) {
                uint8_t bits = kFont5x7[ch][r];
                for (int c = 0; c < 5; ++c) {
                    if (bits & (1u << (4 - c))) {
                        pixels[(gy + r) * kAtlasW + (gx + c)] = 0xFFFFFFFFu;
                    }
                }
            }
        }
        for (int r = 0; r < kAtlasCellH; ++r) {
            for (int c = 0; c < kAtlasCellW; ++c) {
                pixels[(6 * kAtlasCellH + r) * kAtlasW + c] = 0xFFFFFFFFu;
            }
        }
    }

    D3D11_TEXTURE2D_DESC td{};
    td.Width = static_cast<UINT>(g_atlasTexW);
    td.Height = static_cast<UINT>(g_atlasTexH);
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_IMMUTABLE;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA initData{ pixels.data(), static_cast<UINT>(g_atlasTexW * 4), 0 };
    rr::runtime::Mark(0xE6);
    if (SUCCEEDED(g_device->CreateTexture2D(&td, &initData, &g_fontTex)) && g_fontTex) {
        g_device->CreateShaderResourceView(g_fontTex, nullptr, &g_fontSrv);
    }
    rr::runtime::Mark(0xE7);

    D3D11_BLEND_DESC bd{};
    bd.RenderTarget[0].BlendEnable = TRUE;
    bd.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    bd.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    bd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    g_device->CreateBlendState(&bd, &g_blend);

    D3D11_RASTERIZER_DESC rd{};
    rd.FillMode = D3D11_FILL_SOLID;
    rd.CullMode = D3D11_CULL_NONE;
    rd.DepthClipEnable = FALSE;
    g_device->CreateRasterizerState(&rd, &g_rast);

    D3D11_DEPTH_STENCIL_DESC dsd{};
    dsd.DepthEnable = FALSE;
    dsd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    g_device->CreateDepthStencilState(&dsd, &g_dss);

    D3D11_SAMPLER_DESC samp{};
    samp.Filter = g_useGdiFont ? D3D11_FILTER_MIN_MAG_MIP_LINEAR : D3D11_FILTER_MIN_MAG_MIP_POINT;
    samp.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    samp.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    samp.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    g_device->CreateSamplerState(&samp, &g_sampler);

    g_vertices.reserve(kMaxVertices);
    g_textureBatches.reserve(kMaxTextureBatches);
    if (!g_vs || !g_ps || !g_inputLayout || !g_vb || !g_cb || !g_fontSrv ||
        !g_blend || !g_rast || !g_dss || !g_sampler || !g_rtv) return false;
    g_initializedResources = true;
    diagnostics::Log("Renderer ready: %dx%d", g_width.load(), g_height.load());
    return true;
}

void FlushDrawList() {
    if (g_vertices.empty() || !g_context || !g_rtv || !g_vb || !g_cb || !g_vs || !g_ps || !g_fontSrv)
        return;

    SwitchTexture(g_fontSrv);

    // A failed upload must not submit stale geometry from the preceding frame.
    D3D11_MAPPED_SUBRESOURCE mr{};
    if (FAILED(g_context->Map(g_cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &mr))) return;
    const float cbData[4] = { static_cast<float>(g_width.load()), static_cast<float>(g_height.load()), 0.0f, 0.0f };
    memcpy(mr.pData, cbData, sizeof(cbData));
    g_context->Unmap(g_cb, 0);
    // Backup D3D11 state
    UINT numVp = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    D3D11_VIEWPORT oldVp[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE]{};
    g_context->RSGetViewports(&numVp, oldVp);

    ID3D11RenderTargetView* oldRtvs[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT]{};
    ID3D11DepthStencilView* oldDsv = nullptr;
    g_context->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, oldRtvs, &oldDsv);

    ID3D11BlendState* oldBlend = nullptr;
    FLOAT oldBlendFactor[4]{};
    UINT oldSampleMask = 0;
    g_context->OMGetBlendState(&oldBlend, oldBlendFactor, &oldSampleMask);

    ID3D11DepthStencilState* oldDss = nullptr;
    UINT oldStencilRef = 0;
    g_context->OMGetDepthStencilState(&oldDss, &oldStencilRef);

    ID3D11RasterizerState* oldRast = nullptr;
    g_context->RSGetState(&oldRast);

    D3D11_PRIMITIVE_TOPOLOGY oldTopo = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
    g_context->IAGetPrimitiveTopology(&oldTopo);

    ID3D11InputLayout* oldLayout = nullptr;
    g_context->IAGetInputLayout(&oldLayout);

    ID3D11Buffer* oldVb = nullptr;
    UINT oldStride = 0, oldOffset = 0;
    g_context->IAGetVertexBuffers(0, 1, &oldVb, &oldStride, &oldOffset);

    ID3D11VertexShader* oldVs = nullptr;
    ID3D11PixelShader* oldPs = nullptr;
    ID3D11GeometryShader* oldGs = nullptr;
    ID3D11HullShader* oldHs = nullptr;
    ID3D11DomainShader* oldDs = nullptr;
    ID3D11ClassInstance* oldVsInst[D3D11_SHADER_MAX_INTERFACES]{};
    ID3D11ClassInstance* oldPsInst[D3D11_SHADER_MAX_INTERFACES]{};
    ID3D11ClassInstance* oldGsInst[D3D11_SHADER_MAX_INTERFACES]{};
    ID3D11ClassInstance* oldHsInst[D3D11_SHADER_MAX_INTERFACES]{};
    ID3D11ClassInstance* oldDsInst[D3D11_SHADER_MAX_INTERFACES]{};
    UINT numVsInst = D3D11_SHADER_MAX_INTERFACES, numPsInst = D3D11_SHADER_MAX_INTERFACES;
    UINT numGsInst = D3D11_SHADER_MAX_INTERFACES, numHsInst = D3D11_SHADER_MAX_INTERFACES;
    UINT numDsInst = D3D11_SHADER_MAX_INTERFACES;
    g_context->VSGetShader(&oldVs, oldVsInst, &numVsInst);
    g_context->PSGetShader(&oldPs, oldPsInst, &numPsInst);
    g_context->GSGetShader(&oldGs, oldGsInst, &numGsInst);
    g_context->HSGetShader(&oldHs, oldHsInst, &numHsInst);
    g_context->DSGetShader(&oldDs, oldDsInst, &numDsInst);

    ID3D11Buffer* oldVsCb = nullptr;
    g_context->VSGetConstantBuffers(0, 1, &oldVsCb);
    ID3D11ShaderResourceView* oldPsSrv = nullptr;
    g_context->PSGetShaderResources(0, 1, &oldPsSrv);
    ID3D11SamplerState* oldPsSamp = nullptr;
    g_context->PSGetSamplers(0, 1, &oldPsSamp);

    // Bind 2D state
    D3D11_VIEWPORT vp{ 0.0f, 0.0f, static_cast<float>(g_width.load()), static_cast<float>(g_height.load()), 0.0f, 1.0f };
    g_context->RSSetViewports(1, &vp);
    g_context->OMSetRenderTargets(1, &g_rtv, nullptr);
    const FLOAT bf[4] = { 0, 0, 0, 0 };
    g_context->OMSetBlendState(g_blend, bf, 0xFFFFFFFF);
    g_context->OMSetDepthStencilState(g_dss, 0);
    g_context->RSSetState(g_rast);

    UINT stride = sizeof(Vertex2D), offset = 0;
    g_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    g_context->IASetInputLayout(g_inputLayout);
    g_context->IASetVertexBuffers(0, 1, &g_vb, &stride, &offset);
    g_context->VSSetShader(g_vs, nullptr, 0);
    // Host geometry/tessellation stages can otherwise discard the 2D triangles.
    g_context->GSSetShader(nullptr, nullptr, 0);
    g_context->HSSetShader(nullptr, nullptr, 0);
    g_context->DSSetShader(nullptr, nullptr, 0);
    g_context->VSSetConstantBuffers(0, 1, &g_cb);
    g_context->PSSetShader(g_ps, nullptr, 0);
    g_context->PSSetShaderResources(0, 1, &g_fontSrv);
    g_context->PSSetSamplers(0, 1, &g_sampler);

    // WRITE_DISCARD gives each submitted batch fresh storage while the GPU
    // finishes prior draws. Keep triangle boundaries and submit the entire list.
    const size_t completeVertices = g_vertices.size() - g_vertices.size() % 3;
    for (size_t first = 0; first < completeVertices; first += kMaxVertices) {
        const size_t drawCount = (std::min)(completeVertices - first, kMaxVertices);
        if (FAILED(g_context->Map(g_vb, 0, D3D11_MAP_WRITE_DISCARD, 0, &mr))) break;
        memcpy(mr.pData, g_vertices.data() + first, drawCount * sizeof(Vertex2D));
        g_context->Unmap(g_vb, 0);
        for (const auto& batch : g_textureBatches) {
            const size_t begin = (std::max)(first, batch.first);
            const size_t end = (std::min)(first + drawCount, batch.first + batch.count);
            if (end <= begin) continue;
            auto* texture = batch.texture ? batch.texture : g_fontSrv;
            g_context->PSSetShaderResources(0, 1, &texture);
            g_context->Draw(static_cast<UINT>(end - begin), static_cast<UINT>(begin - first));
        }
    }

    // Restore state
    g_context->RSSetViewports(numVp, oldVp);
    g_context->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, oldRtvs, oldDsv);
    g_context->OMSetBlendState(oldBlend, oldBlendFactor, oldSampleMask);
    g_context->OMSetDepthStencilState(oldDss, oldStencilRef);
    g_context->RSSetState(oldRast);
    g_context->IASetPrimitiveTopology(oldTopo);
    g_context->IASetInputLayout(oldLayout);
    g_context->IASetVertexBuffers(0, 1, &oldVb, &oldStride, &oldOffset);
    g_context->VSSetShader(oldVs, oldVsInst, numVsInst);
    g_context->PSSetShader(oldPs, oldPsInst, numPsInst);
    g_context->GSSetShader(oldGs, oldGsInst, numGsInst);
    g_context->HSSetShader(oldHs, oldHsInst, numHsInst);
    g_context->DSSetShader(oldDs, oldDsInst, numDsInst);
    g_context->VSSetConstantBuffers(0, 1, &oldVsCb);
    g_context->PSSetShaderResources(0, 1, &oldPsSrv);
    g_context->PSSetSamplers(0, 1, &oldPsSamp);

    for (auto* oldRtv : oldRtvs) if (oldRtv) oldRtv->Release();
    if (oldDsv) oldDsv->Release();
    if (oldBlend) oldBlend->Release();
    if (oldDss) oldDss->Release();
    if (oldRast) oldRast->Release();
    if (oldLayout) oldLayout->Release();
    if (oldVb) oldVb->Release();
    if (oldVs) oldVs->Release();
    if (oldPs) oldPs->Release();
    if (oldGs) oldGs->Release();
    if (oldHs) oldHs->Release();
    if (oldDs) oldDs->Release();
    if (oldVsCb) oldVsCb->Release();
    if (oldPsSrv) oldPsSrv->Release();
    if (oldPsSamp) oldPsSamp->Release();
    for (UINT i = 0; i < numVsInst; ++i) if (oldVsInst[i]) oldVsInst[i]->Release();
    for (UINT i = 0; i < numPsInst; ++i) if (oldPsInst[i]) oldPsInst[i]->Release();
    for (UINT i = 0; i < numGsInst; ++i) if (oldGsInst[i]) oldGsInst[i]->Release();
    for (UINT i = 0; i < numHsInst; ++i) if (oldHsInst[i]) oldHsInst[i]->Release();
    for (UINT i = 0; i < numDsInst; ++i) if (oldDsInst[i]) oldDsInst[i]->Release();
}

LRESULT CALLBACK Hook_WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    // Keep the original procedure by window, including callbacks already in flight
    // while a replacement swap chain changes the active render window.
    WNDPROC original = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_windowMutex);
        for (auto& binding : g_windowBindings) {
            if (binding.window != hWnd) continue;
            original = binding.original;
            if (msg == WM_NCDESTROY) binding = {};
            break;
        }
    }
    if (g_unloadRequested.load())
        return original ? CallWindowProcW(original, hWnd, msg, wParam, lParam)
                        : DefWindowProcW(hWnd, msg, wParam, lParam);
    if (menu::IsCapturingInput() && menu::HandleWindowMessage(hWnd, msg, wParam, lParam)) return 0;
    if ((msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN) && (lParam & 0x40000000) == 0) {
        // The menu toggle is polled from Present, not handled here: both paths
        // firing on one keypress toggled twice and the menu never moved.
        if (static_cast<int>(wParam) == g_cfg.unloadKey) {
            g_unloadRequested.store(true);
            return 0;
        }
    }

    if ((g_cfg.menuOpen || msg == WM_CANCELMODE || msg == WM_CAPTURECHANGED ||
         msg == WM_KILLFOCUS) && menu::HandleWindowMessage(hWnd, msg, wParam, lParam)) {
        return 0;
    }

    return original ? CallWindowProcW(original, hWnd, msg, wParam, lParam)
                    : DefWindowProcW(hWnd, msg, wParam, lParam);
}

HRESULT STDMETHODCALLTYPE Hook_Present(IDXGISwapChain* pSwapChain, UINT syncInterval, UINT flags) {
    fnPresent original = nullptr;
    {
        std::lock_guard<std::recursive_mutex> lock(g_renderMutex);
        original = oPresent;
        if (!g_unloadRequested.load() && !(flags & DXGI_PRESENT_TEST) &&
            g_resizingSwapChain != pSwapChain) {
            g_status.presentCount++;
#ifndef RR_RENDERER_TESTING
            // Threadless runtime: all world work happens here, on the render
            // thread, one throttled tick per frame.
            rr::runtime::Mark(0xC0);
            rr::runtime::Tick();
            rr::runtime::Mark(0xC1);
#endif
            if (g_swapChain && g_swapChain != pSwapChain) Shutdown();
            if (!g_initializedResources) {
                Shutdown(); // Discard every resource from a failed or previous device.
                #ifndef RR_RENDERER_TESTING
                rr::runtime::Mark(0xC2);
#endif
                if (!CreateDeviceResources(pSwapChain)) Shutdown();
                #ifndef RR_RENDERER_TESTING
                rr::runtime::Mark(0xC3);
#endif
                // The window procedure is deliberately NOT subclassed. Unity
                // reads the mouse through the game window's own messages, and
                // any wrapper here that forwards to the wrong original leaves
                // the hub UI unable to see a click. The overlay polls the
                // pointer and the hotkeys instead, so it needs nothing from the
                // window at all. RR_WNDPROC=1 restores the old behaviour.
                wchar_t enableWndProc[8]{};
                if (g_initializedResources && g_hwnd.load() && !oWndProc &&
                    GetEnvironmentVariableW(L"RR_WNDPROC", enableWndProc, 8) &&
                    enableWndProc[0] == L'1') {
                    const HWND window = g_hwnd.load();
                    std::lock_guard<std::mutex> windowLock(g_windowMutex);
                    WindowBinding* available = nullptr;
                    for (auto& binding : g_windowBindings) {
                        if (binding.window == window) { available = &binding; break; }
                        if (!available && (!binding.window || !IsWindow(binding.window))) available = &binding;
                    }
                    if (available) {
                        SetLastError(0);
                        const auto previous = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(
                            window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&Hook_WndProc)));
                        if (previous) {
                            oWndProc = previous == &Hook_WndProc ? available->original : previous;
                            *available = {window, oWndProc};
                        } else {
                            diagnostics::Log("Window input hook failed: %lu", GetLastError());
                        }
                    } else {
                        diagnostics::Log("Window input hook failed: window binding capacity reached");
                    }
                }
            }
            if (!g_rtv && g_initializedResources) CreateRenderTarget();
            // ResizeBuffers is not hooked under a protected launch: the game
            // calls it while it applies display settings during boot, and a
            // vtable patch there puts the mapped image on the stack at the
            // wrong moment. Watching the back buffer size here covers the same
            // case without a second detour.
            if (g_rtv && g_swapChain == pSwapChain) {
                DXGI_SWAP_CHAIN_DESC current{};
                if (SUCCEEDED(pSwapChain->GetDesc(&current)) &&
                    (static_cast<int>(current.BufferDesc.Width) != g_width.load() ||
                     static_cast<int>(current.BufferDesc.Height) != g_height.load())) {
                    ReleaseRenderTarget();
                    CreateRenderTarget();
                }
            }
            if (g_initializedResources && g_rtv) {
                g_vertices.clear();
                g_textureBatches.clear();
                g_batchFirst = 0;
                g_batchTexture = g_fontSrv;
                ++g_textureFrame;
                #ifndef RR_RENDERER_TESTING
                rr::runtime::Mark(0xC4);
#endif
                // No Update hook exists under a protected launch, so nothing
                // else releases the mouse cursor when the overlay opens. The
                // game re-locks it every frame, so this is re-asserted per
                // frame and released once on close.
#ifndef RR_RENDERER_TESTING
                static bool cursorReleased = false;
                menu::PollHotkeys(g_hwnd.load());
                if (rr::g_cfg.menuOpen) {
                    // Win32 only, and nothing is saved or restored: the game
                    // owns its own cursor state and re-installs it whenever it
                    // changes. Touching the clip rect behind its back is what
                    // left the pointer nailed to the middle of the window.
                    if (!cursorReleased) ShowCursor(TRUE); // balanced once per open
                    ClipCursor(nullptr);
                    SetCursor(LoadCursorW(nullptr, reinterpret_cast<LPCWSTR>(IDC_ARROW)));
                    menu::PollCursor(g_hwnd.load());
                    cursorReleased = true;
                } else if (cursorReleased) {
                    cursorReleased = false;
                    ShowCursor(FALSE);
                    ClipCursor(nullptr);
                }
#endif
                menu::RenderFrame();
#ifdef RR_RENDERER_TESTING
                if (g_testDrawCallback) g_testDrawCallback();
#endif
                #ifndef RR_RENDERER_TESTING
                rr::runtime::Mark(0xC5);
#endif
                FlushDrawList();
                #ifndef RR_RENDERER_TESTING
                rr::runtime::Mark(0xC6);
#endif
            }
        }
    }
    // DXGI may wait for the window thread; no overlay lock may cross this call.
    return original ? original(pSwapChain, syncInterval, flags) : S_OK;
}

// Delivered through a vtable slot the kernel stager wrote. Same body as the
// in-process hook; only the originals differ in who stored them.
HRESULT STDMETHODCALLTYPE Hook_Present(IDXGISwapChain* swapChain, UINT syncInterval, UINT flags);
HRESULT STDMETHODCALLTYPE Hook_ResizeBuffers(IDXGISwapChain* swapChain, UINT bufferCount,
                                             UINT width, UINT height, DXGI_FORMAT format,
                                             UINT swapChainFlags);

HRESULT STDMETHODCALLTYPE Hook_ResizeBuffers(
    IDXGISwapChain* pSwapChain, UINT bufferCount, UINT width, UINT height, DXGI_FORMAT newFormat, UINT swapChainFlags)
{
    fnResizeBuffers original = nullptr;
    bool tracked = false;
    {
        std::lock_guard<std::recursive_mutex> lock(g_renderMutex);
        original = oResizeBuffers;
        tracked = pSwapChain == g_swapChain && !g_unloadRequested.load();
        if (tracked) {
            g_resizingSwapChain = pSwapChain;
            ReleaseRenderTarget();
        }
    }
    const HRESULT hr = original ? original(pSwapChain, bufferCount, width, height, newFormat, swapChainFlags) : S_OK;
    if (tracked) {
        std::lock_guard<std::recursive_mutex> lock(g_renderMutex);
        if (g_resizingSwapChain == pSwapChain) g_resizingSwapChain = nullptr;
        if (SUCCEEDED(hr) && pSwapChain == g_swapChain && g_device && !g_unloadRequested.load())
            CreateRenderTarget();
    }
    return hr;
}

} // namespace

void SetInjectedOriginals(void* originalPresent, void* originalResizeBuffers) {
    std::lock_guard<std::recursive_mutex> lock(g_renderMutex);
    oPresent = reinterpret_cast<fnPresent>(originalPresent);
    oResizeBuffers = reinterpret_cast<fnResizeBuffers>(originalResizeBuffers);
    g_status.dxgiHookActive = oPresent != nullptr;
}

HRESULT STDMETHODCALLTYPE PresentDetour(IDXGISwapChain* pSwapChain, UINT syncInterval, UINT flags) {
#ifndef RR_RENDERER_TESTING
    rr::runtime::Mark(0xB0);
    rr::runtime::Adopt();
    rr::runtime::Mark(0xB1);
#endif
    return Hook_Present(pSwapChain, syncInterval, flags);
}

HRESULT STDMETHODCALLTYPE ResizeDetour(IDXGISwapChain* pSwapChain, UINT bufferCount,
                                       UINT width, UINT height, DXGI_FORMAT format,
                                       UINT swapChainFlags) {
    return Hook_ResizeBuffers(pSwapChain, bufferCount, width, height, format, swapChainFlags);
}

uint32_t PackColor(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    return (static_cast<uint32_t>(a) << 24) |
           (static_cast<uint32_t>(b) << 16) |
           (static_cast<uint32_t>(g) << 8)  |
           static_cast<uint32_t>(r);
}

int GetScreenWidth() { return g_width.load(); }
int GetScreenHeight() { return g_height.load(); }
HWND GetGameWindow() { return g_hwnd.load(); }
#ifdef RR_RENDERER_TESTING
namespace testing {
void SetDrawCallback(void (*callback)()) { g_testDrawCallback = callback; }
}
#endif

namespace {

constexpr size_t kRoundSegments = 6;
using CornerPoints = std::array<float, 4 * (kRoundSegments + 1)>;

void BuildRoundedCornerPoints(float x, float y, float w, float h, float r, CornerPoints& outPx, CornerPoints& outPy) {
    const float maxR = (std::min)(w, h) * 0.5f;
    r = std::clamp(r, 0.0f, maxR);
    constexpr float kHalfPi = 1.57079632679f;
    const float cx[4] = { x + w - r, x + w - r, x + r, x + r };
    const float cy[4] = { y + r,     y + h - r, y + h - r, y + r };
    const float a0[4] = { -kHalfPi,  0.0f,      kHalfPi, 2.0f * kHalfPi };

    for (size_t corner = 0; corner < 4; ++corner) {
        for (size_t s = 0; s <= kRoundSegments; ++s) {
            const size_t index = corner * (kRoundSegments + 1) + s;
            const float ang = a0[corner] + kHalfPi * (static_cast<float>(s) / static_cast<float>(kRoundSegments));
            outPx[index] = cx[corner] + std::cos(ang) * r;
            outPy[index] = cy[corner] + std::sin(ang) * r;
        }
    }
}

} // namespace

void DrawRectFilled(float x, float y, float w, float h, uint32_t col) {
    if (g_vertices.size() + 6 > kMaxFrameVertices) return;
    float x2 = x + w, y2 = y + h;
    g_vertices.push_back({ x,  y,  g_whiteU, g_whiteV, col });
    g_vertices.push_back({ x2, y,  g_whiteU, g_whiteV, col });
    g_vertices.push_back({ x2, y2, g_whiteU, g_whiteV, col });
    g_vertices.push_back({ x,  y,  g_whiteU, g_whiteV, col });
    g_vertices.push_back({ x2, y2, g_whiteU, g_whiteV, col });
    g_vertices.push_back({ x,  y2, g_whiteU, g_whiteV, col });
}

void DrawRectGradientV(float x, float y, float w, float h, uint32_t colTop, uint32_t colBottom) {
    if (g_vertices.size() + 6 > kMaxFrameVertices) return;
    float x2 = x + w, y2 = y + h;
    g_vertices.push_back({ x,  y,  g_whiteU, g_whiteV, colTop });
    g_vertices.push_back({ x2, y,  g_whiteU, g_whiteV, colTop });
    g_vertices.push_back({ x2, y2, g_whiteU, g_whiteV, colBottom });
    g_vertices.push_back({ x,  y,  g_whiteU, g_whiteV, colTop });
    g_vertices.push_back({ x2, y2, g_whiteU, g_whiteV, colBottom });
    g_vertices.push_back({ x,  y2, g_whiteU, g_whiteV, colBottom });
}

void DrawRectGradientH(float x, float y, float w, float h, uint32_t colLeft, uint32_t colRight) {
    if (g_vertices.size() + 6 > kMaxFrameVertices) return;
    float x2 = x + w, y2 = y + h;
    g_vertices.push_back({ x,  y,  g_whiteU, g_whiteV, colLeft });
    g_vertices.push_back({ x2, y,  g_whiteU, g_whiteV, colRight });
    g_vertices.push_back({ x2, y2, g_whiteU, g_whiteV, colRight });
    g_vertices.push_back({ x,  y,  g_whiteU, g_whiteV, colLeft });
    g_vertices.push_back({ x2, y2, g_whiteU, g_whiteV, colRight });
    g_vertices.push_back({ x,  y2, g_whiteU, g_whiteV, colLeft });
}

void DrawRectOutline(float x, float y, float w, float h, float t, uint32_t col) {
    DrawRectFilled(x, y, w, t, col);
    DrawRectFilled(x, y + h - t, w, t, col);
    DrawRectFilled(x, y + t, t, h - 2.0f * t, col);
    DrawRectFilled(x + w - t, y + t, t, h - 2.0f * t, col);
}

void DrawRoundedRectFilled(float x, float y, float w, float h, float radius, uint32_t col) {
    if (w <= 0.0f || h <= 0.0f) return;
    if (radius <= 0.5f) {
        DrawRectFilled(x, y, w, h, col);
        return;
    }
    CornerPoints px{}, py{};
    BuildRoundedCornerPoints(x, y, w, h, radius, px, py);
    size_t n = px.size();
    if (g_vertices.size() + n * 3 > kMaxFrameVertices) return;

    float midX = x + w * 0.5f;
    float midY = y + h * 0.5f;
    for (size_t i = 0; i < n; ++i) {
        size_t j = (i + 1) % n;
        g_vertices.push_back({ midX, midY, g_whiteU, g_whiteV, col });
        g_vertices.push_back({ px[i], py[i], g_whiteU, g_whiteV, col });
        g_vertices.push_back({ px[j], py[j], g_whiteU, g_whiteV, col });
    }
}

void DrawRoundedRectOutline(float x, float y, float w, float h, float radius, float thickness, uint32_t col) {
    if (w <= 0.0f || h <= 0.0f || thickness <= 0.0f) return;
    if (radius <= 0.5f) {
        DrawRectOutline(x, y, w, h, thickness, col);
        return;
    }
    CornerPoints ox{}, oy{}, ix{}, iy{};
    BuildRoundedCornerPoints(x, y, w, h, radius, ox, oy);
    float innerW = (std::max)(1.0f, w - 2.0f * thickness);
    float innerH = (std::max)(1.0f, h - 2.0f * thickness);
    float innerR = (std::max)(0.0f, radius - thickness);
    BuildRoundedCornerPoints(x + thickness, y + thickness, innerW, innerH, innerR, ix, iy);

    size_t n = ox.size();
    if (g_vertices.size() + n * 6 > kMaxFrameVertices) return;
    for (size_t i = 0; i < n; ++i) {
        size_t j = (i + 1) % n;
        g_vertices.push_back({ ox[i], oy[i], g_whiteU, g_whiteV, col });
        g_vertices.push_back({ ox[j], oy[j], g_whiteU, g_whiteV, col });
        g_vertices.push_back({ ix[j], iy[j], g_whiteU, g_whiteV, col });
        g_vertices.push_back({ ox[i], oy[i], g_whiteU, g_whiteV, col });
        g_vertices.push_back({ ix[j], iy[j], g_whiteU, g_whiteV, col });
        g_vertices.push_back({ ix[i], iy[i], g_whiteU, g_whiteV, col });
    }
}

void DrawCircleFilled(float cx, float cy, float radius, uint32_t col, int segments) {
    if (radius <= 0.25f || segments < 6) return;
    if (g_vertices.size() + static_cast<size_t>(segments) * 3 > kMaxFrameVertices) return;
    constexpr float kTwoPi = 6.28318530718f;
    for (int i = 0; i < segments; ++i) {
        float a0 = kTwoPi * (static_cast<float>(i) / static_cast<float>(segments));
        float a1 = kTwoPi * (static_cast<float>(i + 1) / static_cast<float>(segments));
        g_vertices.push_back({ cx, cy, g_whiteU, g_whiteV, col });
        g_vertices.push_back({ cx + std::cos(a0) * radius, cy + std::sin(a0) * radius, g_whiteU, g_whiteV, col });
        g_vertices.push_back({ cx + std::cos(a1) * radius, cy + std::sin(a1) * radius, g_whiteU, g_whiteV, col });
    }
}

void DrawCircleOutline(float cx, float cy, float radius, float thickness, uint32_t col, int segments) {
    if (radius <= 0.5f || thickness <= 0.1f || segments < 8) return;
    if (g_vertices.size() + static_cast<size_t>(segments) * 6 > kMaxFrameVertices) return;
    constexpr float kTwoPi = 6.28318530718f;
    float rOut = radius + thickness * 0.5f;
    float rIn = (std::max)(0.25f, radius - thickness * 0.5f);
    for (int i = 0; i < segments; ++i) {
        float a0 = kTwoPi * (static_cast<float>(i) / static_cast<float>(segments));
        float a1 = kTwoPi * (static_cast<float>(i + 1) / static_cast<float>(segments));
        float c0 = std::cos(a0), s0 = std::sin(a0);
        float c1 = std::cos(a1), s1 = std::sin(a1);
        g_vertices.push_back({ cx + c0 * rOut, cy + s0 * rOut, g_whiteU, g_whiteV, col });
        g_vertices.push_back({ cx + c1 * rOut, cy + s1 * rOut, g_whiteU, g_whiteV, col });
        g_vertices.push_back({ cx + c1 * rIn,  cy + s1 * rIn,  g_whiteU, g_whiteV, col });
        g_vertices.push_back({ cx + c0 * rOut, cy + s0 * rOut, g_whiteU, g_whiteV, col });
        g_vertices.push_back({ cx + c1 * rIn,  cy + s1 * rIn,  g_whiteU, g_whiteV, col });
        g_vertices.push_back({ cx + c0 * rIn,  cy + s0 * rIn,  g_whiteU, g_whiteV, col });
    }
}

void DrawLine(float x1, float y1, float x2, float y2, float thickness, uint32_t col) {
    if (g_vertices.size() + 6 > kMaxFrameVertices) return;
    float dx = x2 - x1, dy = y2 - y1;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.001f) return;
    float nx = (-dy / len) * (thickness * 0.5f);
    float ny = (dx / len) * (thickness * 0.5f);
    g_vertices.push_back({ x1 + nx, y1 + ny, g_whiteU, g_whiteV, col });
    g_vertices.push_back({ x2 + nx, y2 + ny, g_whiteU, g_whiteV, col });
    g_vertices.push_back({ x2 - nx, y2 - ny, g_whiteU, g_whiteV, col });
    g_vertices.push_back({ x1 + nx, y1 + ny, g_whiteU, g_whiteV, col });
    g_vertices.push_back({ x2 - nx, y2 - ny, g_whiteU, g_whiteV, col });
    g_vertices.push_back({ x1 - nx, y1 - ny, g_whiteU, g_whiteV, col });
}

float GetTextHeight(float scale) {
    if (g_useGdiFont) return g_gdiLineHeight * scale;
    return 14.0f * scale;
}

static float MeasureTextWidthImpl(const char* text, float scale, const GlyphMetric* glyphs) {
    if (!text) return 0.0f;
    if (g_useGdiFont) {
        float maxW = 0.0f, curW = 0.0f;
        for (const char* p = text; *p; ++p) {
            if (*p == '\n') {
                maxW = (std::max)(maxW, curW);
                curW = 0.0f;
                continue;
            }
            int code = static_cast<unsigned char>(*p);
            if (code < 32 || code > 126) code = '?';
            curW += glyphs[code - 32].advance * scale;
        }
        return (std::max)(maxW, curW);
    }
    size_t widest = 0, line = 0;
    for (const char* cursor = text; *cursor; ++cursor) {
        if (*cursor == '\n') { widest = (std::max)(widest, line); line = 0; }
        else ++line;
    }
    return static_cast<float>((std::max)(widest, line)) * (static_cast<float>(kAtlasCellW) * 2.0f) * scale;
}

float MeasureTextWidth(const char* text, float scale) {
    return MeasureTextWidthImpl(text, scale, g_gdiGlyphs);
}

float MeasureTextWidthRegular(const char* text, float scale) {
    return MeasureTextWidthImpl(text, scale, g_gdiRegularGlyphs);
}

static void DrawTextImpl(float x, float y, uint32_t col, const char* text, float scale,
                         const GlyphMetric* glyphs, float lineHeight) {
    if (!text) return;
    float cx = x;

    if (g_useGdiFont) {
        float gh = lineHeight * scale;
        for (const char* p = text; *p; ++p) {
            if (*p == '\n') {
                cx = x;
                y += gh + 2.0f * scale;
                continue;
            }
            if (g_vertices.size() + 6 > kMaxFrameVertices) break;
            int code = static_cast<unsigned char>(*p);
            if (code < 32 || code > 126) code = '?';
            const auto& m = glyphs[code - 32];
            float gw = m.drawW * scale;
            if (code != ' ') {
                g_vertices.push_back({ cx,      y,      m.u0, m.v0, col });
                g_vertices.push_back({ cx + gw, y,      m.u1, m.v0, col });
                g_vertices.push_back({ cx + gw, y + gh, m.u1, m.v1, col });
                g_vertices.push_back({ cx,      y,      m.u0, m.v0, col });
                g_vertices.push_back({ cx + gw, y + gh, m.u1, m.v1, col });
                g_vertices.push_back({ cx,      y + gh, m.u0, m.v1, col });
            }
            cx += m.advance * scale;
        }
        return;
    }

    const float fallbackScale = scale * 2.0f;
    float gw = 5.0f * fallbackScale;
    float gh = 7.0f * fallbackScale;
    float step = static_cast<float>(kAtlasCellW) * fallbackScale;

    for (const char* p = text; *p; ++p) {
        if (*p == '\n') {
            cx = x;
            y += static_cast<float>(kAtlasCellH + 1) * fallbackScale;
            continue;
        }
        if (g_vertices.size() + 6 > kMaxFrameVertices) break;
        int code = static_cast<unsigned char>(*p);
        if (code < 32 || code > 126) code = '?';
        int ch = code - 32;
        int colIdx = ch % kAtlasCols;
        int rowIdx = ch / kAtlasCols;

        float u0 = static_cast<float>(colIdx * kAtlasCellW) / static_cast<float>(kAtlasW);
        float v0 = static_cast<float>(rowIdx * kAtlasCellH) / static_cast<float>(kAtlasH);
        float u1 = static_cast<float>(colIdx * kAtlasCellW + 5) / static_cast<float>(kAtlasW);
        float v1 = static_cast<float>(rowIdx * kAtlasCellH + 7) / static_cast<float>(kAtlasH);

        g_vertices.push_back({ cx,      y,      u0, v0, col });
        g_vertices.push_back({ cx + gw, y,      u1, v0, col });
        g_vertices.push_back({ cx + gw, y + gh, u1, v1, col });
        g_vertices.push_back({ cx,      y,      u0, v0, col });
        g_vertices.push_back({ cx + gw, y + gh, u1, v1, col });
        g_vertices.push_back({ cx,      y + gh, u0, v1, col });
        cx += step;
    }
}

void DrawText(float x, float y, uint32_t col, const char* text, float scale) {
    DrawTextImpl(x, y, col, text, scale, g_gdiGlyphs, g_gdiLineHeight);
}

void DrawTextRegular(float x, float y, uint32_t col, const char* text, float scale) {
    DrawTextImpl(x, y, col, text, scale, g_gdiRegularGlyphs, g_gdiRegularLineHeight);
}

void DrawTextShadowed(float x, float y, uint32_t col, const char* text, float scale) {
    uint8_t a = static_cast<uint8_t>((col >> 24) & 0xFFu);
    uint32_t shadow = PackColor(4, 6, 10, static_cast<uint8_t>((a * 3) / 4));
    DrawText(x + 1.0f, y + 1.0f, shadow, text, scale);
    DrawText(x, y, col, text, scale);
}

bool DrawImageRgba(const uint32_t* pixels, uint32_t textureWidth, uint32_t textureHeight,
                   float x, float y, float width, float height,
                   float u0, float v0, float u1, float v1, uint32_t color) {
    if (!pixels || !g_initializedResources || !g_device || !g_context ||
        textureWidth == 0 || textureHeight == 0 || textureWidth > 16384 || textureHeight > 16384 ||
        !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(width) || !std::isfinite(height) ||
        !std::isfinite(u0) || !std::isfinite(v0) || !std::isfinite(u1) || !std::isfinite(v1) ||
        width <= 0.0f || height <= 0.0f || !std::isfinite(x + width) || !std::isfinite(y + height) ||
        u0 < 0.0f || v0 < 0.0f || u1 > 1.0f || v1 > 1.0f ||
        u1 <= u0 || v1 <= v0 || g_vertices.size() + 6 > kMaxFrameVertices ||
        g_textureBatches.size() + 2 >= kMaxTextureBatches) return false;
    auto* texture = ImageView(pixels, textureWidth, textureHeight);
    if (!texture) return false;
    SwitchTexture(texture);
    const float right = x + width, bottom = y + height;
    g_vertices.push_back({x, y, u0, v0, color});
    g_vertices.push_back({right, y, u1, v0, color});
    g_vertices.push_back({right, bottom, u1, v1, color});
    g_vertices.push_back({x, y, u0, v0, color});
    g_vertices.push_back({right, bottom, u1, v1, color});
    g_vertices.push_back({x, bottom, u0, v1, color});
    SwitchTexture(g_fontSrv);
    return true;
}

bool Initialize() {
    std::lock_guard<std::recursive_mutex> lock(g_renderMutex);
    if (g_status.dxgiHookActive) return true;
    HMODULE d3d11 = GetModuleHandleW(L"d3d11.dll");
    if (!d3d11) d3d11 = LoadLibraryW(L"d3d11.dll");
    if (!d3d11) return false;

    auto pCreate = reinterpret_cast<fnD3D11CreateDeviceAndSwapChain>(
        GetProcAddress(d3d11, "D3D11CreateDeviceAndSwapChain"));
    if (!pCreate) return false;

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"RRDummyDx11Class";
    RegisterClassExW(&wc);

    HWND tmpWnd = CreateWindowExW(
        0, wc.lpszClassName, L"", WS_OVERLAPPEDWINDOW,
        0, 0, 100, 100, nullptr, nullptr, wc.hInstance, nullptr);
    if (!tmpWnd) {
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return false;
    }

    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 1;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = tmpWnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    IDXGISwapChain* dummySc = nullptr;
    ID3D11Device* dummyDev = nullptr;
    ID3D11DeviceContext* dummyCtx = nullptr;
    D3D_FEATURE_LEVEL fl{};

    HRESULT hr = pCreate(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        nullptr, 0, D3D11_SDK_VERSION,
        &sd, &dummySc, &dummyDev, &fl, &dummyCtx);

    if (FAILED(hr) || !dummySc) {
        if (dummyCtx) dummyCtx->Release();
        if (dummyDev) dummyDev->Release();
        if (dummySc) dummySc->Release();
        DestroyWindow(tmpWnd);
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return false;
    }

    void** vtbl = *reinterpret_cast<void***>(dummySc);

    bool ok1 = hooks::InstallPointerHook(&vtbl[8], reinterpret_cast<void*>(&Hook_Present), reinterpret_cast<void**>(&oPresent));
    bool ok2 = hooks::InstallPointerHook(&vtbl[13], reinterpret_cast<void*>(&Hook_ResizeBuffers), reinterpret_cast<void**>(&oResizeBuffers));

    dummySc->Release();
    dummyCtx->Release();
    dummyDev->Release();
    DestroyWindow(tmpWnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);

    g_status.dxgiHookActive = ok1 && ok2;
    return g_status.dxgiHookActive;
}

void Shutdown() {
    std::lock_guard<std::recursive_mutex> lock(g_renderMutex);
    g_vertices.clear();
    g_textureBatches.clear();
    g_batchFirst = 0;
    g_batchTexture = nullptr;
    for (auto& image : g_imageTextures) {
        if (image.view) image.view->Release();
        image = {};
    }
    const HWND window = g_hwnd.load();
    if (window && oWndProc) {
        // Preserve a newer subclass that may still forward through our procedure.
        if (reinterpret_cast<WNDPROC>(GetWindowLongPtrW(window, GWLP_WNDPROC)) == &Hook_WndProc)
            SetWindowLongPtrW(window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(oWndProc));
        oWndProc = nullptr;
    }
    ReleaseRenderTarget();
    if (g_fontSrv) { g_fontSrv->Release(); g_fontSrv = nullptr; }
    if (g_fontTex) { g_fontTex->Release(); g_fontTex = nullptr; }
    if (g_sampler) { g_sampler->Release(); g_sampler = nullptr; }
    if (g_dss) { g_dss->Release(); g_dss = nullptr; }
    if (g_rast) { g_rast->Release(); g_rast = nullptr; }
    if (g_blend) { g_blend->Release(); g_blend = nullptr; }
    if (g_cb) { g_cb->Release(); g_cb = nullptr; }
    if (g_vb) { g_vb->Release(); g_vb = nullptr; }
    if (g_inputLayout) { g_inputLayout->Release(); g_inputLayout = nullptr; }
    if (g_ps) { g_ps->Release(); g_ps = nullptr; }
    if (g_vs) { g_vs->Release(); g_vs = nullptr; }
    if (g_context) { g_context->Release(); g_context = nullptr; }
    if (g_device) { g_device->Release(); g_device = nullptr; }
    g_initializedResources = false;
    g_swapChain = nullptr;
    g_hwnd = nullptr;
}

} // namespace rr::renderer


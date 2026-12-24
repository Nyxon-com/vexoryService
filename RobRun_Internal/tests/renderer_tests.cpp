#include "renderer.h"
#include "hook_engine.h"
#include "config.h"
#include "input.h"
#include "menu.h"
#include "appearance.h"
#include "esp_visuals.h"
#include "esp_preview_fixtures.h"
#include <d3d11.h>
#include <d3dcompiler.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <array>
#include <cmath>
#include <filesystem>
#include <limits>
#include <string>
#include <thread>
#include <vector>
namespace {
int checks = 0;
void Check(bool value, const char* label) {
    ++checks;
    if (!value) { std::fprintf(stderr,"FAIL: %s\n",label); std::exit(1); }
}
using Present = HRESULT (STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT);
using Resize = HRESULT (STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT, UINT, DXGI_FORMAT, UINT);
Present realPresent = nullptr;
Resize realResize = nullptr;
bool probePresent = false;
bool probeResize = false;
bool captureRequested = false;
std::filesystem::path captureFile;
struct CapturedFrame {
    UINT width = 0, height = 0;
    std::vector<uint32_t> pixels;
} captured;

void CaptureBackBuffer(IDXGISwapChain* swap) {
    ID3D11Texture2D* source = nullptr;
    Check(SUCCEEDED(swap->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&source))),
        "capture the rendered back buffer before original Present");
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    source->GetDevice(&device); device->GetImmediateContext(&context);
    D3D11_TEXTURE2D_DESC desc{}; source->GetDesc(&desc);
    Check(desc.Format == DXGI_FORMAT_R8G8B8A8_UNORM && desc.SampleDesc.Count == 1,
        "capture the isolated RGBA test surface");
    captured.width = desc.Width; captured.height = desc.Height;
    desc.Usage = D3D11_USAGE_STAGING; desc.BindFlags = 0;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ; desc.MiscFlags = 0;
    ID3D11Texture2D* staging = nullptr;
    Check(SUCCEEDED(device->CreateTexture2D(&desc, nullptr, &staging)), "create CPU-readable frame staging texture");
    context->CopyResource(staging, source);
    D3D11_MAPPED_SUBRESOURCE mapped{};
    Check(SUCCEEDED(context->Map(staging, 0, D3D11_MAP_READ, 0, &mapped)), "read completed GPU frame pixels");
    captured.pixels.resize(static_cast<size_t>(desc.Width) * desc.Height);
    for (UINT row = 0; row < desc.Height; ++row)
        std::memcpy(captured.pixels.data() + static_cast<size_t>(row) * desc.Width,
            static_cast<const unsigned char*>(mapped.pData) + static_cast<size_t>(row) * mapped.RowPitch,
            static_cast<size_t>(desc.Width) * sizeof(uint32_t));
    context->Unmap(staging, 0);
    staging->Release(); context->Release(); device->Release(); source->Release();
    if (!captureFile.empty()) {
        std::filesystem::create_directories(captureFile.parent_path());
        BITMAPFILEHEADER fileHeader{};
        BITMAPINFOHEADER imageHeader{};
        const DWORD imageBytes = captured.width * captured.height * 4;
        fileHeader.bfType = 0x4D42;
        fileHeader.bfOffBits = sizeof(fileHeader) + sizeof(imageHeader);
        fileHeader.bfSize = fileHeader.bfOffBits + imageBytes;
        imageHeader.biSize = sizeof(imageHeader);
        imageHeader.biWidth = static_cast<LONG>(captured.width);
        imageHeader.biHeight = -static_cast<LONG>(captured.height);
        imageHeader.biPlanes = 1; imageHeader.biBitCount = 32;
        imageHeader.biCompression = BI_RGB; imageHeader.biSizeImage = imageBytes;
        std::vector<uint32_t> bgra = captured.pixels;
        for (auto& pixel : bgra)
            pixel = (pixel & 0xFF00FF00u) | ((pixel & 0xFFu) << 16) | ((pixel >> 16) & 0xFFu);
        HANDLE file = CreateFileW(captureFile.c_str(), GENERIC_WRITE, 0, nullptr,
            CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        Check(file != INVALID_HANDLE_VALUE, "create native UI preview bitmap");
        const auto write = [&](const void* data, DWORD bytes) {
            DWORD written = 0;
            return WriteFile(file, data, bytes, &written, nullptr) && written == bytes;
        };
        Check(write(&fileHeader, sizeof(fileHeader)) && write(&imageHeader, sizeof(imageHeader)) &&
            write(bgra.data(), imageBytes), "write complete UI preview bitmap");
        CloseHandle(file);
    }
    captureRequested = false;
}

DWORD WINAPI ShutdownProbe(LPVOID) {
    rr::renderer::Shutdown();
    return 0;
}

void CheckOriginalCallHasNoOverlayLock(const char* label) {
    HANDLE thread = CreateThread(nullptr, 0, &ShutdownProbe, nullptr, 0, nullptr);
    Check(thread != nullptr, "start isolated DXGI lock probe");
    const DWORD result = WaitForSingleObject(thread, 5000);
    CloseHandle(thread);
    Check(result == WAIT_OBJECT_0, label);
}

HRESULT STDMETHODCALLTYPE HostPresent(IDXGISwapChain* swap, UINT sync, UINT flags) {
    if (captureRequested && !(flags & DXGI_PRESENT_TEST)) CaptureBackBuffer(swap);
    if (probePresent) {
        probePresent = false;
        CheckOriginalCallHasNoOverlayLock("original Present runs without the overlay mutex");
    }
    return realPresent(swap, sync, flags);
}

HRESULT STDMETHODCALLTYPE HostResize(IDXGISwapChain* swap, UINT count, UINT width, UINT height,
    DXGI_FORMAT format, UINT flags) {
    if (probeResize) {
        probeResize = false;
        CheckOriginalCallHasNoOverlayLock("original ResizeBuffers runs without the overlay mutex");
    }
    return realResize(swap, count, width, height, format, flags);
}

void* ReplaceTestSlot(void** slot, void* replacement) {
    DWORD protection = 0;
    Check(VirtualProtect(slot, sizeof(*slot), PAGE_READWRITE, &protection) != FALSE,
        "open isolated DXGI test slot");
    void* previous = *slot;
    *slot = replacement;
    DWORD unused = 0;
    Check(VirtualProtect(slot, sizeof(*slot), protection, &unused) != FALSE,
        "restore isolated DXGI test slot protection");
    return previous;
}
struct Surface {
    HWND window = nullptr;
    IDXGISwapChain* swap = nullptr;
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    Surface(int width, int height) {
        window = CreateWindowExW(0,L"STATIC",L"RR isolated render test",WS_OVERLAPPEDWINDOW,
            0,0,width,height,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        Check(window != nullptr,"create isolated window");
        DXGI_SWAP_CHAIN_DESC desc{};
        desc.BufferCount=1; desc.BufferDesc.Width=width; desc.BufferDesc.Height=height;
        desc.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
        desc.OutputWindow=window; desc.SampleDesc.Count=1; desc.Windowed=TRUE;
        D3D_FEATURE_LEVEL level{};
        HRESULT result=D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,
            nullptr,0,D3D11_SDK_VERSION,&desc,&swap,&device,&level,&context);
        Check(SUCCEEDED(result),"create real D3D11 device and swap chain");
    }
    ~Surface() { swap->Release(); context->Release(); device->Release(); DestroyWindow(window); }
};

LPARAM ClientPoint(HWND window, int x, int y) {
    RECT client{};
    Check(GetClientRect(window, &client) != FALSE, "read input coordinate space");
    return MAKELPARAM(x * (client.right - client.left) / rr::renderer::GetScreenWidth(),
                      y * (client.bottom - client.top) / rr::renderer::GetScreenHeight());
}

LPARAM ClientPoint(HWND window, float x, float y) {
    return ClientPoint(window, static_cast<int>(std::lround(x)), static_cast<int>(std::lround(y)));
}

void Click(Surface& surface, const float* rectangle, float fraction = 0.5f) {
    const auto point = ClientPoint(surface.window, rectangle[0] + rectangle[2] * fraction,
        rectangle[1] + rectangle[3] * 0.5f);
    SendMessageW(surface.window, WM_LBUTTONDOWN, MK_LBUTTON, point);
    SendMessageW(surface.window, WM_LBUTTONUP, 0, point);
}

void ClickControl(Surface& surface, const void* value, float fraction = 0.5f) {
    float bounds[4]{};
    Check(rr::menu::testing::ControlBounds(value, bounds), "find actual registered control bounds");
    Click(surface, bounds, fraction);
}

void SelectPage(Surface& surface, int page) {
    float bounds[4]{};
    Check(rr::menu::testing::NavigationBounds(page, bounds), "find actual sidebar navigation bounds");
    Click(surface, bounds); surface.swap->Present(0, 0);
}

void SelectSubpage(Surface& surface, int page) {
    float bounds[4]{};
    Check(rr::menu::testing::SubpageBounds(page, bounds), "find actual subpage navigation bounds");
    Click(surface, bounds); surface.swap->Present(0, 0);
}

void ClickChoice(Surface& surface, const void* value, int direction) {
    float bounds[4]{};
    Check(rr::menu::testing::ChoiceBounds(value,direction,bounds), "find actual previous or next choice target");
    Click(surface,bounds); surface.swap->Present(0,0);
}

void CheckChoiceInteraction(Surface& surface, int& value, int options) {
    float row[4]{}, previous[4]{}, next[4]{};
    Check(rr::menu::testing::ControlBounds(&value,row) && rr::menu::testing::ChoiceBounds(&value,-1,previous) &&
        rr::menu::testing::ChoiceBounds(&value,1,next), "choice exposes one row and two explicit mouse targets");
    for (const auto& target : {previous,next}) Check(target[0] >= row[0] && target[1] >= row[1] &&
        target[0] + target[2] <= row[0] + row[2] + 0.01f && target[1] + target[3] <= row[1] + row[3] + 0.01f,
        "choice arrow target stays within its scaled registered row");
    Check(previous[0] + previous[2] <= next[0] + 0.01f, "previous and next choice targets do not overlap");
    value = 0;
    Click(surface,row,0.1f);
    Check(value == 0, "clicking a choice label focuses without changing selection");
    const float currentOption[4] = {previous[0] + previous[2], previous[1],
        next[0] - previous[0] - previous[2], previous[3]};
    Click(surface,currentOption);
    Check(value == 0, "clicking the current option between arrow targets focuses without changing selection");
    ClickChoice(surface,&value,-1);
    Check(value == options - 1, "previous choice wraps from first option to final option");
    ClickChoice(surface,&value,1);
    Check(value == 0, "next choice wraps from final option to first option");
    SendMessageW(surface.window,WM_KEYDOWN,VK_RIGHT,0);
    Check(value == 1, "right arrow adjusts the currently focused choice");
    SendMessageW(surface.window,WM_KEYDOWN,VK_LEFT,0);
    Check(value == 0, "left arrow reverses a focused choice adjustment");
    SendMessageW(surface.window,WM_KEYDOWN,VK_RETURN,0);
    Check(value == 1 && GetCapture() != surface.window, "Enter selects next option without starting a pointer drag");
    surface.swap->Present(0,0);
}

void CheckPageMemoryAndChoices(Surface& surface) {
    using namespace rr;
    const Config config = g_cfg;
    float bounds[4]{};
    SelectPage(surface,0); SelectSubpage(surface,0);
    CheckChoiceInteraction(surface,g_cfg.aimBone,3);
    SelectSubpage(surface,1); SelectPage(surface,1); SelectPage(surface,0);
    Check(menu::testing::ControlBounds(&g_cfg.silentAimEnabled,bounds) && !menu::testing::ControlBounds(&g_cfg.aimbotEnabled,bounds),
        "Aim page remembers silent targeting after navigating away and back");
    const bool revealBefore = g_cfg.instantLootReveal;
    const bool aimBefore = g_cfg.aimbotEnabled, silentBefore = g_cfg.silentAimEnabled;
    const bool espBefore = g_cfg.espEnabled, noclipBefore = g_cfg.noclipEnabled;
    SelectPage(surface,6);
    Check(menu::testing::ControlBounds(&g_cfg.instantLootReveal,bounds) &&
        !menu::testing::ControlBounds(&g_cfg.silentAimEnabled,bounds),
        "Tools exposes its instant reveal switch and replaces prior Aim interaction zones");
    ClickControl(surface,&g_cfg.instantLootReveal);
    Check(g_cfg.instantLootReveal != revealBefore && g_cfg.aimbotEnabled == aimBefore &&
        g_cfg.silentAimEnabled == silentBefore && g_cfg.espEnabled == espBefore && g_cfg.noclipEnabled == noclipBefore,
        "Tools reveal switch toggles independently from targeting, ESP, and movement");
    SendMessageW(surface.window,WM_KEYDOWN,VK_SPACE,0);
    Check(g_cfg.instantLootReveal == revealBefore && !menu::IsCapturingInput(),
        "focused Tools switch supports keyboard activation without entering capture");
    const bool spinBefore = g_cfg.characterModelSpin;
    Check(menu::testing::ControlBounds(&g_cfg.characterModelSpin,bounds),
        "Tools exposes the 360 spin switch");
    ClickControl(surface,&g_cfg.characterModelSpin);
    Check(g_cfg.characterModelSpin != spinBefore && g_cfg.instantLootReveal == revealBefore,
        "360 spin toggles independently from instant reveal");
    ClickControl(surface,&g_cfg.characterModelSpin);
    Check(g_cfg.characterModelSpin == spinBefore, "360 spin switch toggles back off");
    const float speedBefore = g_cfg.characterModelSpinSpeed;
    Check(menu::testing::ControlBounds(&g_cfg.characterModelSpinSpeed,bounds),
        "Tools exposes the 360 spin speed slider");
    ClickControl(surface,&g_cfg.characterModelSpinSpeed,0.75f);
    Check(g_cfg.characterModelSpinSpeed > speedBefore && g_cfg.characterModelSpin == spinBefore,
        "360 spin speed slider adjusts speed independently from the toggle");
    float panel[4]{}, navigation[9][4]{};
    menu::testing::PanelBounds(panel);
    for (int page = 0; page < 9; ++page) {
        Check(menu::testing::NavigationBounds(page,navigation[page]), "every page is reachable from the navigation row");
        const auto& item = navigation[page];
        Check(item[0] >= panel[0] && item[1] >= panel[1] &&
            item[0] + item[2] <= panel[0] + panel[2] && item[1] + item[3] <= panel[1] + panel[3],
            "page navigation stays inside the fitted panel");
        for (int previous = 0; previous < page; ++previous)
            Check(item[0] >= navigation[previous][0] + navigation[previous][2] ||
                navigation[previous][0] >= item[0] + item[2] ||
                item[1] >= navigation[previous][1] + navigation[previous][3] ||
                navigation[previous][1] >= item[1] + item[3],
                "page hit targets do not overlap");
    }
    SelectPage(surface,8);
    Check(menu::testing::ControlBounds(&g_cfg.skinChangerEnabled,bounds),
        "Skins page exposes the skinchanger master toggle");
    ClickControl(surface,&g_cfg.skinChangerEnabled);
    Check(g_cfg.skinChangerEnabled == true, "Skins toggle enables skinchanger from UI click");
    SelectPage(surface,0);
    Check(menu::testing::ControlBounds(&g_cfg.silentAimEnabled,bounds) &&
        !menu::testing::ControlBounds(&g_cfg.instantLootReveal,bounds),
        "returning from Tools preserves Aim's silent targeting subpage and clears Tools hit targets");
    SelectSubpage(surface,2); SelectPage(surface,3); SelectSubpage(surface,0);
    CheckChoiceInteraction(surface,g_cfg.uiTheme,3);
    CheckChoiceInteraction(surface,g_cfg.uiAccentPreset,6);
    SelectSubpage(surface,2); SelectPage(surface,0);
    Check(menu::testing::ControlBounds(&g_cfg.noRecoil,bounds), "Aim retains its own weapon subpage independently of Appearance");
    SelectPage(surface,3);
    Check(menu::testing::ControlBounds(&g_cfg.espOutline,bounds), "Appearance remembers its rendering subpage independently of Aim");
    SelectPage(surface,5); SelectSubpage(surface,2); SelectPage(surface,4); SelectPage(surface,5);
    Check(menu::testing::ControlBounds(&g_cfg.preferDataHooksOnly,bounds) && !menu::testing::ControlBounds(&g_cfg.toggleMenuKey,bounds),
        "System remembers its advanced subpage without retaining keybind controls");
    SelectPage(surface,7); SelectSubpage(surface,2);
    Check(g_cfg.characterModel == 2, "Models tab selection switches the live character model setting");
    SelectPage(surface,0); SelectPage(surface,7);
    Check(g_cfg.characterModel == 2, "Models page reopens on the active model tab");
    SelectSubpage(surface,1);
    Check(g_cfg.characterModel == 1, "Garamaraman tab selects the first baked model");
    SelectSubpage(surface,0);
    Check(g_cfg.characterModel == 0, "Own character tab restores the default model selection");
    g_cfg = config;
    SelectPage(surface,5); SelectSubpage(surface,0);
    SelectPage(surface,3); SelectSubpage(surface,0);
    SelectPage(surface,0); SelectSubpage(surface,0);
}

void ClearSurface(Surface& surface) {
    ID3D11Texture2D* back = nullptr;
    Check(SUCCEEDED(surface.swap->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&back))),
        "access test back buffer for deterministic background");
    ID3D11RenderTargetView* view = nullptr;
    Check(SUCCEEDED(surface.device->CreateRenderTargetView(back, nullptr, &view)), "create background clear view");
    const float color[4] = {0.025f, 0.035f, 0.055f, 1.0f};
    surface.context->ClearRenderTargetView(view, color);
    view->Release(); back->Release();
}

void CheckPanelFits(const char* label) {
    float bounds[4]{}; rr::menu::testing::PanelBounds(bounds);
    Check(bounds[0] >= -0.01f && bounds[1] >= -0.01f &&
        bounds[0] + bounds[2] <= rr::renderer::GetScreenWidth() + 0.01f &&
        bounds[1] + bounds[3] <= rr::renderer::GetScreenHeight() + 0.01f, label);
}

void CenterPanel(Surface& surface) {
    float bounds[4]{}; rr::menu::testing::PanelBounds(bounds);
    const float sx = bounds[0] + bounds[2] * 0.5f, sy = bounds[1] + bounds[3] * 0.06f;
    const float dx = (static_cast<float>(rr::renderer::GetScreenWidth()) - bounds[2]) * 0.5f - bounds[0];
    const float dy = (static_cast<float>(rr::renderer::GetScreenHeight()) - bounds[3]) * 0.5f - bounds[1];
    SendMessageW(surface.window, WM_LBUTTONDOWN, MK_LBUTTON, ClientPoint(surface.window, sx, sy));
    SendMessageW(surface.window, WM_MOUSEMOVE, MK_LBUTTON, ClientPoint(surface.window, sx + dx, sy + dy));
    SendMessageW(surface.window, WM_LBUTTONUP, 0, ClientPoint(surface.window, sx + dx, sy + dy));
    surface.swap->Present(0, 0);
}

std::filesystem::path PreviewDirectory() {
    std::array<wchar_t, 32768> module{};
    const DWORD length = GetModuleFileNameW(nullptr, module.data(), static_cast<DWORD>(module.size()));
    Check(length && length < module.size(), "resolve UI-preview project location");
    auto directory = std::filesystem::path(module.data()).parent_path();
    for (int i = 0; i < 8 && directory.has_parent_path(); ++i) {
        if (std::filesystem::exists(directory / L"src" / L"renderer.cpp")) return directory / L"build" / L"ui-preview";
        directory = directory.parent_path();
    }
    Check(false, "find renderer project for UI-preview output");
    return {};
}

void CaptureUi(Surface& surface, const std::filesystem::path& directory, const wchar_t* filename,
               UINT expectedWidth = 1600, UINT expectedHeight = 900) {
    // Let navigation and page transitions finish before taking a still.
    rr::menu::testing::SetFrameDelta(80.0f);
    for (int frame = 0; frame < 5; ++frame) surface.swap->Present(0, 0);
    rr::menu::testing::SetFrameDelta(-1.0f);
    ClearSurface(surface); captureFile = directory / filename; captureRequested = true;
    surface.swap->Present(0, 0);
    Check(!captureRequested && captured.width == expectedWidth && captured.height == expectedHeight,
        "capture complete native UI page at the requested resolution before Present");
    CheckPanelFits("captured UI panel remains within the viewport");
    captureFile.clear();
}

void CheckInterfaceContrast() {
    using namespace rr;
    const Config config = g_cfg;
    for (int theme = 0; theme < 3; ++theme) {
        g_cfg.uiTheme = theme;
        const auto& palette = appearance::MenuTheme(theme);
        const uint32_t surfaces[] = {palette.surface, palette.sidebar, palette.card, palette.field};
        for (uint32_t background : surfaces) {
            Check(appearance::ContrastRatio(palette.text, background) >= 4.5f,
                "primary text contrasts with every theme surface");
            Check(appearance::ContrastRatio(palette.muted, background) >= 4.5f,
                "secondary text contrasts with every theme surface");
        }
        for (int preset = 0; preset < 7; ++preset) {
            g_cfg.uiAccentPreset = preset < 5 ? preset : 5;
            g_cfg.uiAccentHue = 174; g_cfg.uiAccentSaturation = 0;
            g_cfg.uiAccentValue = preset == 5 ? 0.0f : 1.0f;
            const uint32_t raw = appearance::Accent();
            const uint32_t accent = appearance::InterfaceAccent(theme == 2 ? palette.sidebar : palette.card);
            for (uint32_t background : surfaces) {
                Check(appearance::ContrastRatio(accent, background) >= 4.5f,
                    "interface accent text contrasts with every theme surface");
                Check(appearance::ContrastRatio(accent, appearance::BlendOver(appearance::WithAlpha(accent, 42), background)) >= 4.5f,
                    "interface accent remains readable over active-control tint");
            }
            for (int alpha : {210, 245, 255}) {
                const uint32_t fill = appearance::BlendOver(appearance::WithAlpha(accent, alpha), palette.card);
                Check(appearance::ContrastRatio(appearance::InterfaceOnAccent(fill), fill) >= 4.5f,
                    "primary-button text selects a readable light or dark label");
            }
            Check(appearance::Accent() == raw && g_cfg.uiAccentPreset == (preset < 5 ? preset : 5) &&
                g_cfg.uiAccentHue == 174 && g_cfg.uiAccentSaturation == 0 &&
                g_cfg.uiAccentValue == (preset == 5 ? 0.0f : 1.0f),
                "readable interface colors preserve the selected raw accent and stored HSV");
        }
    }
    g_cfg = config;
}

void CheckUiInteractions(Surface& surface) {
    using namespace rr;
    const Config config = g_cfg;
    SelectPage(surface, 0);
    SelectSubpage(surface, 0);
    std::array<BYTE, 256> previousKeys{}, shiftedKeys{};
    Check(GetKeyboardState(previousKeys.data()) != FALSE, "capture keyboard state before reverse navigation test");
    shiftedKeys = previousKeys; shiftedKeys[VK_SHIFT] |= 0x80;
    Check(SetKeyboardState(shiftedKeys.data()) != FALSE, "set thread-local Shift state for reverse navigation");
    SendMessageW(surface.window, WM_KEYDOWN, VK_TAB, 0);
    Check(SetKeyboardState(previousKeys.data()) != FALSE, "restore keyboard state after reverse navigation");
    const bool circleBefore = g_cfg.aimShowFov;
    SendMessageW(surface.window, WM_KEYDOWN, VK_SPACE, 0);
    Check(g_cfg.aimShowFov != circleBefore, "initial Shift+Tab focuses the final control rather than skipping it");
    g_cfg.aimShowFov = circleBefore;
    const bool aimBefore = g_cfg.aimbotEnabled;
    ClickControl(surface, &g_cfg.aimbotEnabled);
    Check(g_cfg.aimbotEnabled != aimBefore, "aim toggle uses current scaled registered bounds");
    g_cfg.aimbotEnabled = aimBefore;
    const bool cameraWallsBefore = g_cfg.aimIgnoreBehindWalls, silentWallsBefore = g_cfg.silentAimIgnoreBehindWalls;
    const float espRangeBefore = g_cfg.espMaxDistance, silentRangeBefore = g_cfg.silentAimMaxDistance;
    ClickControl(surface, &g_cfg.aimIgnoreBehindWalls);
    Check(g_cfg.aimIgnoreBehindWalls != cameraWallsBefore && g_cfg.silentAimIgnoreBehindWalls == silentWallsBefore,
        "camera obstruction toggle remains independent from silent targeting");
    ClickControl(surface, &g_cfg.aimMaxDistance, 0.25f);
    Check(g_cfg.aimMaxDistance > 120 && g_cfg.aimMaxDistance < 150 &&
        g_cfg.espMaxDistance == espRangeBefore && g_cfg.silentAimMaxDistance == silentRangeBefore,
        "camera distance slider applies its own 10-to-500-metre range independently of ESP and silent targeting");
    const std::array<const void*,11> cameraControls{{&g_cfg.aimbotEnabled, &g_cfg.aimRequireKey, &g_cfg.aimTeamCheck,
        &g_cfg.aimIgnoreDead, &g_cfg.aimBone, &g_cfg.aimKey, &g_cfg.aimFovPx, &g_cfg.aimSmooth,
        &g_cfg.aimMaxDistance, &g_cfg.aimIgnoreBehindWalls, &g_cfg.aimShowFov}};
    std::array<std::array<float,4>,11> cameraBounds{};
    float cameraPanel[4]{}; menu::testing::PanelBounds(cameraPanel);
    for (size_t i = 0; i < cameraControls.size(); ++i) {
        Check(menu::testing::ControlBounds(cameraControls[i], cameraBounds[i].data()),
            "camera controls including range and obstruction remain registered");
        const auto& current = cameraBounds[i];
        Check(current[0] >= cameraPanel[0] && current[1] >= cameraPanel[1] &&
            current[0] + current[2] <= cameraPanel[0] + cameraPanel[2] + 0.01f &&
            current[1] + current[3] <= cameraPanel[1] + cameraPanel[3] + 0.01f,
            "camera range and obstruction controls fit inside the scaled panel");
        for (size_t j = 0; j < i; ++j) {
            const auto& previous = cameraBounds[j];
            Check(current[0] + current[2] <= previous[0] || previous[0] + previous[2] <= current[0] ||
                current[1] + current[3] <= previous[1] || previous[1] + previous[3] <= current[1],
                "new camera range and obstruction interaction bounds do not overlap existing controls");
        }
    }
    ClickControl(surface, &g_cfg.aimKey);
    Check(menu::IsCapturingInput(), "activation key control starts key capture");
    SendMessageW(surface.window, WM_KEYDOWN, VK_INSERT, 0);
    Check(!menu::IsCapturingInput() && g_cfg.aimKey == VK_INSERT && g_cfg.menuOpen,
        "binding Insert consumes the key without toggling or closing the menu");
    ClickControl(surface, &g_cfg.aimKey);
    SendMessageW(surface.window, WM_KEYDOWN, VK_ESCAPE, 0);
    Check(!menu::IsCapturingInput() && g_cfg.aimKey == VK_INSERT,
        "Escape cancels key capture without changing its binding");
    ClickControl(surface, &g_cfg.aimKey);
    SendMessageW(surface.window, WM_RBUTTONDOWN, MK_RBUTTON, 0);
    Check(!menu::IsCapturingInput() && g_cfg.aimKey == VK_RBUTTON,
        "activation binding continues to accept a mouse button");
    g_cfg.aimKey = config.aimKey;

    float panel[4]{}; menu::testing::PanelBounds(panel);
    const float dragX = panel[0] + panel[2] * 0.5f, dragY = panel[1] + panel[3] * 0.06f;
    SendMessageW(surface.window, WM_LBUTTONDOWN, MK_LBUTTON, ClientPoint(surface.window, dragX, dragY));
    Check(GetCapture() == surface.window, "capture mouse during panel header drag");
    SendMessageW(surface.window, WM_KILLFOCUS, 0, 0);
    Check(GetCapture() != surface.window && !menu::IsCapturingInput(), "focus loss releases all panel input capture");
    SendMessageW(surface.window, WM_MOUSEMOVE, MK_LBUTTON, ClientPoint(surface.window, dragX + 100, dragY + 40));
    float after[4]{}; menu::testing::PanelBounds(after);
    Check(std::fabs(after[0] - panel[0]) < 0.01f && std::fabs(after[1] - panel[1]) < 0.01f,
        "focus loss prevents a stuck panel drag");
    POINT wheel{static_cast<LONG>(std::lround(panel[0] + panel[2] * 0.5f)),
        static_cast<LONG>(std::lround(panel[1] + panel[3] * 0.5f))};
    const LPARAM client = ClientPoint(surface.window, static_cast<int>(wheel.x), static_cast<int>(wheel.y));
    wheel = {static_cast<SHORT>(LOWORD(client)), static_cast<SHORT>(HIWORD(client))};
    Check(ClientToScreen(surface.window, &wheel) != FALSE, "map wheel test coordinates to desktop");
    Check(menu::HandleWindowMessage(surface.window, WM_MOUSEWHEEL, MAKEWPARAM(0, WHEEL_DELTA),
        MAKELPARAM(wheel.x, wheel.y)), "wheel hit testing converts desktop coordinates to scaled panel space");

    SelectSubpage(surface, 1);
    const bool silentBefore = g_cfg.silentAimEnabled;
    ClickControl(surface, &g_cfg.silentAimEnabled);
    Check(g_cfg.silentAimEnabled != silentBefore && g_cfg.aimbotEnabled == aimBefore,
        "silent control toggles independently from camera tracking");
    g_cfg.silentAimEnabled = silentBefore;
    const bool cameraWallsSelected = g_cfg.aimIgnoreBehindWalls;
    ClickControl(surface, &g_cfg.silentAimIgnoreBehindWalls);
    Check(g_cfg.silentAimIgnoreBehindWalls != silentWallsBefore && g_cfg.aimIgnoreBehindWalls == cameraWallsSelected,
        "silent obstruction toggle remains reachable and independent from camera targeting");
    SelectPage(surface, 1);
    const bool skeletonBefore = g_cfg.espSkeleton, smoothBefore = g_cfg.espSmooth;
    ClickControl(surface, &g_cfg.espSkeleton); ClickControl(surface, &g_cfg.espSmooth);
    Check(g_cfg.espSkeleton != skeletonBefore && g_cfg.espSmooth != smoothBefore,
        "skeleton and motion prediction remain independently reachable");
    const bool armorBefore = g_cfg.espArmorBar, healthBefore = g_cfg.espHealthBar;
    ClickControl(surface, &g_cfg.espArmorBar);
    Check(g_cfg.espArmorBar != armorBefore && g_cfg.espHealthBar == healthBefore,
        "armor and health have independent controls");
    g_cfg.espArmorBar = armorBefore;
    const bool iconBefore = g_cfg.espWeaponIcon, nameBefore = g_cfg.espWeaponName;
    ClickControl(surface, &g_cfg.espWeaponIcon); ClickControl(surface, &g_cfg.espWeaponName);
    Check(g_cfg.espWeaponIcon != iconBefore && g_cfg.espWeaponName != nameBefore,
        "equipped weapon name and icon controls toggle independently");
    ClickControl(surface, &g_cfg.espMaxDistance, 0.9f);
    Check(g_cfg.espMaxDistance > 340 && GetCapture() != surface.window,
        "ESP range slider updates from scaled coordinates and releases capture");

    SelectPage(surface, 3);
    g_cfg.uiAccentPreset = 0;
    ClickControl(surface, &g_cfg.uiAccentHue, 0.75f);
    Check(g_cfg.uiAccentHue > 260 && g_cfg.uiAccentHue < 280 && g_cfg.uiAccentPreset == 5,
        "custom hue slider selects a custom accent at the clicked hue");
    g_cfg.uiAccentPreset = 0;
    const float hueBefore = g_cfg.uiAccentHue;
    SendMessageW(surface.window, WM_KEYDOWN, VK_RIGHT, 0);
    Check(g_cfg.uiAccentHue > hueBefore && g_cfg.uiAccentPreset == 5,
        "keyboard hue adjustment selects the same custom accent as mouse adjustment");
    ClickControl(surface, &g_cfg.uiScale, 0.95f);
    surface.swap->Present(0, 0);
    Check(g_cfg.uiScale > 1.5f, "interface scale slider changes the user preference");
    CheckPanelFits("large interface scale is fitted to an 800x600 viewport");
    SelectSubpage(surface, 1);
    const bool customBefore = g_cfg.espCustomColors;
    ClickControl(surface, &g_cfg.espCustomColors);
    Check(g_cfg.espCustomColors != customBefore, "ESP role-color override is separately configurable");
    ClickControl(surface, &g_cfg.espLineThickness, 0.8f);
    Check(g_cfg.espLineThickness > 4.0f, "skeleton line-weight slider is reachable after scaling");
    SelectSubpage(surface, 2);
    const bool outlineBefore = g_cfg.espOutline, declutterBefore = g_cfg.espDeclutter, tierBefore = g_cfg.espWeaponTier;
    ClickControl(surface, &g_cfg.espOutline); ClickControl(surface, &g_cfg.espDeclutter); ClickControl(surface, &g_cfg.espWeaponTier);
    Check(g_cfg.espOutline != outlineBefore && g_cfg.espDeclutter != declutterBefore && g_cfg.espWeaponTier != tierBefore,
        "rendering tab exposes independent outlines, label decluttering, and verified variant display");
    ClickControl(surface, &g_cfg.espWeaponScale, 0.9f);
    Check(g_cfg.espWeaponScale > 1.3f, "equipment icon scaling remains reachable in the rendering tab");
    SelectPage(surface, 4);
    float hidden[4]{};
    Check(!menu::testing::ControlBounds(&g_cfg.espCustomColors, hidden),
        "profiles navigation replaces prior-page interaction zones");
    SelectPage(surface, 5);
    ClickControl(surface, &g_cfg.toggleMenuKey);
    const int menuKeyBefore = g_cfg.toggleMenuKey;
    SendMessageW(surface.window, WM_RBUTTONDOWN, MK_RBUTTON, 0);
    Check(menu::IsCapturingInput() && g_cfg.toggleMenuKey == menuKeyBefore,
        "menu shortcut rejects mouse input while retaining keyboard capture");
    surface.swap->Present(0, 0);
    SendMessageW(surface.window, WM_KEYDOWN, VK_F8, 0);
    Check(g_cfg.toggleMenuKey == VK_F8 && g_cfg.menuOpen, "system keybind page accepts a new menu shortcut");
    ClickControl(surface, &g_cfg.unloadKey);
    const int unloadKeyBefore = g_cfg.unloadKey;
    SendMessageW(surface.window, WM_XBUTTONDOWN, MAKEWPARAM(MK_XBUTTON1, XBUTTON1), 0);
    Check(menu::IsCapturingInput() && g_cfg.unloadKey == unloadKeyBefore && !g_unloadRequested.load(),
        "unload shortcut rejects side-mouse input without unloading or altering its binding");
    SendMessageW(surface.window, WM_KEYDOWN, VK_ESCAPE, 0);
    Check(!menu::IsCapturingInput() && g_cfg.unloadKey == unloadKeyBefore,
        "rejected keyboard-only shortcut capture remains cancellable");
    SendMessageW(surface.window, WM_KEYDOWN, VK_F8, 0);
    Check(!g_cfg.menuOpen, "new menu key closes the menu through its native window procedure");
    SendMessageW(surface.window, WM_KEYDOWN, VK_F4, 0);
    Check(g_cfg.menuOpen, "F4 remains available to recover a customized menu shortcut");
    ClickControl(surface, &g_cfg.toggleMenuKey);
    SendMessageW(surface.window, WM_SYSKEYDOWN, VK_MENU, 0);
    Check(g_cfg.toggleMenuKey == VK_MENU && g_cfg.menuOpen,
        "system-key capture binds Alt without toggling the menu");
    SendMessageW(surface.window, WM_SYSKEYDOWN, VK_MENU, 0);
    Check(!g_cfg.menuOpen, "Alt menu shortcut accepts a system-key message");
    SendMessageW(surface.window, WM_SYSKEYDOWN, VK_MENU, static_cast<LPARAM>(0x40000000));
    Check(!g_cfg.menuOpen, "repeated system-key message does not toggle the menu twice");
    SendMessageW(surface.window, WM_KEYDOWN, VK_F4, 0);
    Check(g_cfg.menuOpen, "F4 recovers the menu after an Alt shortcut");
    g_cfg = config;
    SelectPage(surface, 0);
    SelectSubpage(surface, 0);
}

void CheckPolledInput(Surface& surface) {
    using namespace rr;
    const Config config = g_cfg;
    const bool unloadBefore = g_unloadRequested.load();
    menu::InputSnapshot input{};
    input.focused = true;
    input.timeMs = 1000;
    const auto frame = [&](ULONGLONG elapsed = 16) {
        input.timeMs += elapsed;
        menu::testing::PollInput(surface.window, input);
    };
    const auto tap = [&](int key) {
        input.down[static_cast<size_t>(key)] = true; frame();
        input.down[static_cast<size_t>(key)] = false; frame();
    };
    const auto position = [&](float x, float y) {
        const auto packed = ClientPoint(surface.window, x, y);
        input.cursor = {static_cast<SHORT>(LOWORD(packed)), static_cast<SHORT>(HIWORD(packed))};
        input.pointerValid = true;
    };
    const auto overControl = [&](const void* value, float fraction = 0.5f) {
        float bounds[4]{};
        Check(menu::testing::ControlBounds(value, bounds), "find control for polled pointer input");
        position(bounds[0] + bounds[2] * fraction, bounds[1] + bounds[3] * 0.5f);
    };
    g_cfg.menuOpen = true;
    g_cfg.toggleMenuKey = VK_F8;
    menu::testing::ResetInput(surface.window); frame();

    input.down[VK_F8] = true; frame();
    Check(!g_cfg.menuOpen, "polling honors the configured menu shortcut");
    frame(1000);
    Check(!g_cfg.menuOpen, "holding the menu shortcut never toggles it repeatedly");
    input.down[VK_F8] = false; frame();
    tap(VK_F4);
    Check(g_cfg.menuOpen, "polled F4 recovers a customized menu shortcut");
    g_cfg.toggleMenuKey = VK_F4;
    tap(VK_F4);
    Check(!g_cfg.menuOpen, "F4 used as the configured shortcut toggles once rather than twice");
    tap(VK_F4);
    Check(g_cfg.menuOpen, "deduplicated F4 reopens the panel on the next press");
    g_cfg.toggleMenuKey = VK_F8;
    surface.swap->Present(0, 0);

    SelectPage(surface, 5);
    ClickControl(surface, &g_cfg.toggleMenuKey);
    tap(VK_F4);
    Check(g_cfg.toggleMenuKey == VK_F4 && g_cfg.menuOpen && !menu::IsCapturingInput(),
        "polled shortcut capture consumes the recovery key without closing the menu");
    ClickControl(surface, &g_cfg.toggleMenuKey);
    overControl(&g_cfg.toggleMenuKey);
    tap(VK_XBUTTON1);
    Check(menu::IsCapturingInput() && g_cfg.toggleMenuKey == VK_F4 && g_cfg.menuOpen,
        "polled keyboard-only binding rejects a side button without changing its shortcut");
    tap(VK_ESCAPE);
    Check(!menu::IsCapturingInput() && g_cfg.toggleMenuKey == VK_F4,
        "Escape cancels a rejected polled shortcut capture");
    g_cfg.toggleMenuKey = VK_F8;

    SelectPage(surface, 0); SelectSubpage(surface, 0);
    constexpr std::array<int, 5> mouseButtons{{VK_LBUTTON, VK_RBUTTON, VK_MBUTTON, VK_XBUTTON1, VK_XBUTTON2}};
    for (int button : mouseButtons) {
        ClickControl(surface, &g_cfg.aimKey);
        overControl(&g_cfg.aimKey);
        tap(button);
        Check(!menu::IsCapturingInput() && g_cfg.aimKey == button && g_cfg.menuOpen,
            "polled binding capture accepts each supported mouse button");
    }
    ClickControl(surface, &g_cfg.aimKey);
    tap('K');
    Check(g_cfg.aimKey == 'K' && !menu::IsCapturingInput(),
        "polled binding capture accepts an ordinary keyboard key");
    g_cfg.aimKey = config.aimKey;

    SelectPage(surface, 0); SelectSubpage(surface, 0);
    input.pointerValid = false;
    const bool circleBefore = g_cfg.aimShowFov;
    input.down[VK_SHIFT] = true; tap(VK_TAB);
    input.down[VK_SHIFT] = false; frame();
    tap(VK_SPACE);
    Check(g_cfg.aimShowFov != circleBefore,
        "polled Shift+Tab uses snapshot modifiers to focus the final control");
    g_cfg.aimShowFov = circleBefore;
    input.down[VK_SPACE] = true; frame();
    const bool circleAfterSpace = g_cfg.aimShowFov;
    frame(1000);
    Check(circleAfterSpace != circleBefore && g_cfg.aimShowFov == circleAfterSpace,
        "holding polled Space activates a focused toggle once without repeating");
    input.down[VK_SPACE] = false; frame();
    g_cfg.aimShowFov = circleBefore;
    input.down[VK_RETURN] = true; frame();
    const bool circleAfterEnter = g_cfg.aimShowFov;
    frame(1000);
    Check(circleAfterEnter != circleBefore && g_cfg.aimShowFov == circleAfterEnter,
        "holding polled Enter activates a focused toggle once without repeating");
    input.down[VK_RETURN] = false; frame();
    g_cfg.aimShowFov = circleBefore;
    SendMessageW(surface.window, WM_KEYDOWN, VK_SPACE, 0);
    const bool circleAfterNativeSpace = g_cfg.aimShowFov;
    SendMessageW(surface.window, WM_KEYDOWN, VK_SPACE, static_cast<LPARAM>(0x40000000));
    Check(circleAfterNativeSpace != circleBefore && g_cfg.aimShowFov == circleAfterNativeSpace,
        "native repeated Space keydown cannot reactivate the focused toggle");
    SendMessageW(surface.window, WM_KEYUP, VK_SPACE, 0);
    g_cfg.aimShowFov = circleBefore;
    SendMessageW(surface.window, WM_KEYDOWN, VK_RETURN, 0);
    const bool circleAfterNativeEnter = g_cfg.aimShowFov;
    SendMessageW(surface.window, WM_KEYDOWN, VK_RETURN, static_cast<LPARAM>(0x40000000));
    Check(circleAfterNativeEnter != circleBefore && g_cfg.aimShowFov == circleAfterNativeEnter,
        "native repeated Enter keydown cannot reactivate the focused toggle");
    SendMessageW(surface.window, WM_KEYUP, VK_RETURN, 0);
    g_cfg.aimShowFov = circleBefore;
    ClickControl(surface, &g_cfg.aimFovPx, 0.4f);
    const float radiusBefore = g_cfg.aimFovPx;
    input.down[VK_RIGHT] = true; frame();
    const float radiusAfterPress = g_cfg.aimFovPx;
    frame(1000);
    Check(radiusAfterPress > radiusBefore && g_cfg.aimFovPx > radiusAfterPress,
        "polled arrow navigation supports an initial adjustment and held-key repeat");
    input.down[VK_RIGHT] = false; frame();

    ClickControl(surface, &g_cfg.aimFovPx, 0.4f);
    const float radiusBeforeFocus = g_cfg.aimFovPx;
    input.focused = false; input.down[VK_RIGHT] = true; frame();
    input.focused = true; frame();
    frame(1000);
    Check(g_cfg.aimFovPx == radiusBeforeFocus,
        "an arrow held across focus transfer cannot adjust or repeat without a fresh press");
    input.down[VK_RIGHT] = false; frame();
    input.down[VK_RIGHT] = true; frame();
    Check(g_cfg.aimFovPx > radiusBeforeFocus,
        "releasing and pressing the arrow after focus transfer enables slider adjustment");
    input.down[VK_RIGHT] = false; frame();

    float panel[4]{};
    menu::testing::PanelBounds(panel);
    position(panel[0] + panel[2] * 0.5f, panel[1] + panel[3] * 0.04f);
    frame(); input.down[VK_LBUTTON] = true; frame();
    Check(GetCapture() == surface.window, "polled header press starts panel dragging");
    input.cursor = {-40, -40}; frame();
    input.down[VK_LBUTTON] = false; frame();
    Check(GetCapture() != surface.window, "polled release outside the client ends panel dragging");
    float releasedPanel[4]{};
    menu::testing::PanelBounds(releasedPanel);
    position(releasedPanel[0] + releasedPanel[2] * 0.7f, releasedPanel[1] + releasedPanel[3] * 0.4f);
    frame();
    menu::testing::PanelBounds(panel);
    Check(std::fabs(panel[0] - releasedPanel[0]) < 0.01f &&
        std::fabs(panel[1] - releasedPanel[1]) < 0.01f,
        "pointer movement after an outside release cannot continue a stale drag");
    surface.swap->Present(0, 0);
    overControl(&g_cfg.aimFovPx, 0.25f); frame();
    input.down[VK_LBUTTON] = true; frame();
    Check(GetCapture() == surface.window, "polled slider press starts pointer capture");
    RECT client{};
    Check(GetClientRect(surface.window, &client) != FALSE, "read client bounds for outside slider release");
    input.cursor = {client.right + 80, client.bottom + 80};
    input.down[VK_LBUTTON] = false; frame();
    const float releasedRadius = g_cfg.aimFovPx;
    Check(GetCapture() != surface.window, "polled release outside the client ends slider capture");
    overControl(&g_cfg.aimFovPx, 0.1f); frame();
    Check(g_cfg.aimFovPx == releasedRadius, "a released slider ignores later unpressed pointer movement");

    const bool activationBefore = g_cfg.aimRequireKey;
    overControl(&g_cfg.aimRequireKey);
    input.focused = false;
    input.down[VK_LBUTTON] = true; input.down[VK_F8] = true; frame();
    Check(g_cfg.menuOpen && g_cfg.aimRequireKey == activationBefore,
        "background polling ignores menu shortcuts and pointer activation");
    input.focused = true; frame();
    Check(g_cfg.menuOpen && g_cfg.aimRequireKey == activationBefore,
        "regaining focus primes already-held keys and buttons without activating them");
    input.down[VK_LBUTTON] = false; input.down[VK_F8] = false; frame();
    input.pointerValid = false;
    tap(VK_F8);
    Check(!g_cfg.menuOpen, "a fresh shortcut press works after focus returns");
    tap(VK_F4);
    Check(g_cfg.menuOpen, "recovery shortcut remains available after a focus transition");

    menu::testing::PanelBounds(panel);
    position(panel[0] + panel[2] * 0.5f, panel[1] + panel[3] * 0.04f);
    frame(); input.down[VK_LBUTTON] = true; frame();
    input.focused = false; frame();
    Check(GetCapture() != surface.window && !menu::IsCapturingInput(),
        "polled focus loss cancels active pointer and binding captures");
    input.down.fill(false); input.pointerValid = false; input.focused = true; frame();
    tap(config.unloadKey);
    Check(g_unloadRequested.load(), "polling delivers the configured unload shortcut");
    g_unloadRequested.store(unloadBefore);
    menu::testing::ResetInput(surface.window);
    g_cfg = config;
    surface.swap->Present(0, 0);
    SelectPage(surface, 0); SelectSubpage(surface, 0);
}

void CheckProtectedInputFallback(Surface& surface) {
    using namespace rr;
    const Config config = g_cfg;
    const bool protectedBefore = g_cfg.protectedLaunch;
    g_cfg.protectedLaunch = true;
    g_cfg.menuOpen = true;
    g_cfg.toggleMenuKey = VK_INSERT;
    SelectPage(surface, 0); SelectSubpage(surface, 0);

    // Part A: Main-thread PollWindowThread populates g_keyBits readable from worker threads.
    std::array<BYTE, 256> prevKeyboard{};
    Check(GetKeyboardState(prevKeyboard.data()) != FALSE, "save keyboard state for protected input test");
    std::array<BYTE, 256> simKeyboard = prevKeyboard;
    simKeyboard[VK_F4] = 0x80;
    simKeyboard[VK_LBUTTON] = 0x80;
    Check(SetKeyboardState(simKeyboard.data()) != FALSE, "simulate held keys in window thread table");
    input::Reset();
    input::PollWindowThread(surface.window);
    std::array<bool, 256> threadSnap{};
    std::thread([&]() {
        input::SnapshotKeys(surface.window, false, threadSnap, true);
    }).join();
    Check(threadSnap[VK_F4] && threadSnap[VK_LBUTTON],
        "worker thread SnapshotKeys reads fresh main-thread PollWindowThread snapshot in protected mode");
    Check(SetKeyboardState(prevKeyboard.data()) != FALSE, "restore thread keyboard state");

    // Part B: Zero PollWindowThread ticks (obfuscated/unhooked main updater) -> async fallback in protected mode.
    static std::array<bool, 256> s_asyncKeys{};
    s_asyncKeys.fill(false);
    input::Reset();
    input::SetAsyncQueryForTest(+[](int vk) -> SHORT {
        return (vk >= 0 && vk < 256 && s_asyncKeys[static_cast<size_t>(vk)]) ? static_cast<SHORT>(0x8000) : SHORT{0};
    });

    s_asyncKeys[VK_F4] = true;
    bool asyncIsDown = false;
    std::thread([&]() { asyncIsDown = input::IsKeyDown(VK_F4, true); }).join();
    Check(asyncIsDown, "IsKeyDown honors async fallback in protected mode when window snapshot is stale");
    s_asyncKeys[VK_F4] = false;

    menu::InputSnapshot snap{};
    snap.focused = true;
    snap.timeMs = 5000;
    menu::testing::ResetInput(surface.window);
    const auto workerFrame = [&](ULONGLONG elapsed = 16) {
        snap.timeMs += elapsed;
        std::thread([&]() {
            input::SnapshotKeys(surface.window, false, snap.down, true);
        }).join();
        menu::testing::PollInput(surface.window, snap);
    };
    const auto workerTap = [&](int vk) {
        s_asyncKeys[static_cast<size_t>(vk)] = true;
        workerFrame();
        s_asyncKeys[static_cast<size_t>(vk)] = false;
        workerFrame();
    };

    workerFrame();
    workerTap(VK_INSERT);
    Check(!g_cfg.menuOpen, "protected fallback INS closes the open menu on render thread");
    workerTap(VK_INSERT);
    Check(g_cfg.menuOpen, "protected fallback INS reopens the closed menu on render thread");

    workerTap(VK_F4);
    Check(!g_cfg.menuOpen, "protected fallback F4 closes the open menu on render thread");
    workerTap(VK_F4);
    Check(g_cfg.menuOpen, "protected fallback F4 reopens the closed menu on render thread");

    float aimRequireBounds[4]{};
    Check(menu::testing::ControlBounds(&g_cfg.aimRequireKey, aimRequireBounds),
        "locate control bounds for protected fallback click test");
    const auto packed = ClientPoint(surface.window,
        aimRequireBounds[0] + aimRequireBounds[2] * 0.5f,
        aimRequireBounds[1] + aimRequireBounds[3] * 0.5f);
    snap.cursor = {static_cast<SHORT>(LOWORD(packed)), static_cast<SHORT>(HIWORD(packed))};
    snap.pointerValid = true;
    const bool beforeClick = g_cfg.aimRequireKey;
    workerFrame();
    workerTap(VK_LBUTTON);
    Check(g_cfg.aimRequireKey != beforeClick,
        "protected fallback VK_LBUTTON click toggles control when main-thread polling is absent");

    s_asyncKeys.fill(false);
    input::SetAsyncQueryForTest(nullptr);
    input::Reset();
    menu::testing::ResetInput(surface.window);
    g_cfg = config;
    g_cfg.protectedLaunch = protectedBefore;
    surface.swap->Present(0, 0);
    SelectPage(surface, 0); SelectSubpage(surface, 0);
}

void CheckPageMotion(Surface& surface) {
    using namespace rr;
    using namespace rr::menu::testing;
    // Finish any panel opening left by earlier input tests.
    SetFrameDelta(75);
    for (int i = 0; i < 3; ++i) surface.swap->Present(0, 0);
    // Measure the position of a real control at the same instant at two rates.
    const auto positionAfter100ms = [&](int frames) {
        SetFrameDelta(0);
        SelectPage(surface, 1);
        SelectPage(surface, 3);
        SetFrameDelta(100.0f / frames);
        SelectSubpage(surface, 0);
        float start[4]{}, middle[4]{}, end[4]{};
        Check(ControlBounds(&g_cfg.uiScale, start), "new page accepts input during its first frame");
        for (int i = 1; i < frames; ++i) surface.swap->Present(0, 0);
        Check(ControlBounds(&g_cfg.uiScale, middle), "scale slider remains registered in transition");
        SetFrameDelta(75);
        surface.swap->Present(0, 0);
        surface.swap->Present(0, 0);
        Check(ControlBounds(&g_cfg.uiScale, end) && start[1] > middle[1] && middle[1] > end[1],
            "page moves upward and settles without overshoot");
        return middle[1];
    };
    const float slow = positionAfter100ms(6);
    const float fast = positionAfter100ms(12);
    Check(std::abs(slow - fast) < 0.01f, "60 and 120 Hz transitions agree at 100 ms");
    SetFrameDelta(-1);
}

void CheckWalkPreview(Surface& surface) {
    using namespace rr::menu::testing;
    float play[4]{}, timeline[4]{}, cycle = 0;
    bool playing = false;
    Check(ReadWalkPreview(play, timeline, playing, cycle), "Visuals exposes walk playback and timeline");
    Click(surface, timeline, 0.375f);
    surface.swap->Present(0, 0);
    Check(ReadWalkPreview(play, timeline, playing, cycle) && !playing && std::fabs(cycle - 0.375f) < 0.012f,
        "scrubbing selects and holds a pose");
    const float paused = cycle;
    SetFrameDelta(20);
    surface.swap->Present(0, 0);
    Check(ReadWalkPreview(play, timeline, playing, cycle) && cycle == paused, "paused walk holds its phase");
    SendMessageW(surface.window, WM_KEYDOWN, VK_RIGHT, 0);
    Check(ReadWalkPreview(play, timeline, playing, cycle) && std::fabs(cycle - paused - 0.01f) < 0.001f,
        "keyboard timeline adjustment steps one percent of a cycle");
    Click(surface, play);
    const float start = cycle;
    surface.swap->Present(0, 0);
    Check(ReadWalkPreview(play, timeline, playing, cycle) && playing &&
        std::abs(cycle - start - 20.0f / 1600.0f) < 0.0001f, "play resumes from the scrubbed pose");
    SetFrameDelta(-1);
}

void CheckClicksWithoutShots(Surface& surface) {
    using namespace rr;
    const Config config = g_cfg;
    const bool player = g_status.hasLocalPlayer;
    g_cfg.menuOpen = false;
    g_cfg.showHudWatermark = false;
    g_cfg.tracerEnabled = true;
    g_cfg.tracerRepeat = true;
    g_cfg.tracerIntervalMs = 160;
    g_cfg.tracerColorMode = 0;
    g_status.hasLocalPlayer = true;
    menu::testing::SetFrameDelta(80);
    for (int i = 0; i < 3; ++i) surface.swap->Present(0, 0);

    const auto capture = [&] {
        ClearSurface(surface);
        captureRequested = true;
        surface.swap->Present(0, 0);
        Check(!captureRequested, "capture the isolated frame with the menu closed");
    };
    capture();
    const auto baseline = captured.pixels;
    const auto click = ClientPoint(surface.window, 400, 300);
    for (UINT message : {WM_LBUTTONDOWN, WM_LBUTTONDBLCLK}) {
        SendMessageW(surface.window, message, MK_LBUTTON, click);
        SendMessageW(surface.window, WM_LBUTTONUP, 0, click);
        surface.swap->Present(0, 0);
        capture();
        Check(captured.pixels == baseline, "mouse clicks alone leave the frame unchanged");
    }

    menu::InputSnapshot snapshot{};
    snapshot.focused = snapshot.pointerValid = true;
    snapshot.cursor = {40, 40};
    menu::testing::ResetInput(surface.window);
    menu::testing::PollInput(surface.window, snapshot);
    snapshot.down[VK_LBUTTON] = true;
    menu::testing::PollInput(surface.window, snapshot);
    for (int i = 0; i < 5; ++i) surface.swap->Present(0, 0);
    capture();
    Check(captured.pixels == baseline, "held primary input cannot repeat a trail");
    snapshot.down[VK_LBUTTON] = false;
    menu::testing::PollInput(surface.window, snapshot);
    capture();
    Check(captured.pixels == baseline, "releasing primary input cannot emit a trail");

    g_status.hasLocalPlayer = player;
    g_cfg = config;
    menu::testing::ResetInput(surface.window);
    for (int i = 0; i < 3; ++i) surface.swap->Present(0, 0);
    menu::testing::SetFrameDelta(-1);
}

void CheckVisualPreviews(Surface& surface) {
    using namespace rr;
    const Config config = g_cfg;
    Check(SUCCEEDED(surface.swap->ResizeBuffers(1, 1600, 900, DXGI_FORMAT_UNKNOWN, 0)),
        "resize isolated UI surface for native visual previews");
    g_cfg.menuOpen = true; g_cfg.showHudWatermark = true; g_cfg.uiScale = 1.0f;
    g_cfg.uiOpacity = 0.97f; g_cfg.uiAccentPreset = Config{}.uiAccentPreset; g_cfg.uiTheme = 0;
    surface.swap->Present(0, 0); CenterPanel(surface);
    const auto directory = PreviewDirectory();
    CheckPageMotion(surface);
    const Config beforeTraces = g_cfg;
    SelectPage(surface, 1);
    SelectSubpage(surface, 1);
    ClickControl(surface, &g_cfg.tracerEnabled);
    Check(g_cfg.tracerEnabled && !g_cfg.espEnabled, "preview animation is independent of character visuals");
    CaptureUi(surface, directory, L"tracers.bmp");
    ClickChoice(surface, &g_cfg.tracerColorMode, 1);
    Check(g_cfg.tracerColorMode == 1, "solid color is selectable");
    ClickControl(surface, &g_cfg.tracerRepeat);
    surface.swap->Present(0, 0);
    ClickControl(surface, &g_cfg.tracerIntervalMs, 0.5f);
    Check(std::abs(g_cfg.tracerIntervalMs - 330) < 3, "repeat reveals an adjustable interval");
    CheckClicksWithoutShots(surface);
    g_cfg = beforeTraces;
    SelectSubpage(surface, 0);
    for (int theme : {0, 2}) {
        g_cfg.uiTheme = theme;
        SelectPage(surface, 0); SelectSubpage(surface, 0); CaptureUi(surface, directory, theme == 0 ? L"aim-midnight.bmp" : L"aim-light.bmp");
        SelectSubpage(surface, 1); CaptureUi(surface, directory, theme == 0 ? L"aim-silent-midnight.bmp" : L"aim-silent-light.bmp");
        SelectPage(surface, 1); CheckWalkPreview(surface); CaptureUi(surface, directory, theme == 0 ? L"esp-midnight.bmp" : L"esp-light.bmp");
        SelectPage(surface, 3); SelectSubpage(surface, 0); CaptureUi(surface, directory, theme == 0 ? L"appearance-midnight.bmp" : L"appearance-light.bmp");
        SelectPage(surface, 6); CaptureUi(surface, directory, theme == 0 ? L"tools-midnight.bmp" : L"tools-light.bmp");
        SelectPage(surface, 7); SelectSubpage(surface, 1);
        CaptureUi(surface, directory, theme == 0 ? L"models-garam-midnight.bmp" : L"models-garam-light.bmp");
        SelectSubpage(surface, 2);
        CaptureUi(surface, directory, theme == 0 ? L"models-sahur-midnight.bmp" : L"models-sahur-light.bmp");
        g_cfg.skinChangerEnabled = true;
        g_cfg.skinMaskIndex = 3;
        SelectPage(surface, 8); SelectSubpage(surface, 0);
        CaptureUi(surface, directory, theme == 0 ? L"skins-midnight.bmp" : L"skins-light.bmp");
        g_cfg.skinChangerEnabled = false;
        g_cfg.skinMaskIndex = -1;
    }
    g_cfg.uiTheme = 1;
    SelectPage(surface, 0); SelectSubpage(surface, 0); CaptureUi(surface, directory, L"aim-graphite.bmp");
    g_cfg.uiTheme = 0;
    SelectPage(surface, 3);
    SelectSubpage(surface, 1); CaptureUi(surface, directory, L"esp-style-midnight.bmp");
    SelectSubpage(surface, 2); CaptureUi(surface, directory, L"esp-rendering-midnight.bmp");
    SelectPage(surface, 4); CaptureUi(surface, directory, L"profiles-midnight.bmp");
    SelectPage(surface, 2); CaptureUi(surface, directory, L"movement-midnight.bmp");
    SelectPage(surface, 5); SelectSubpage(surface, 0); CaptureUi(surface, directory, L"system-midnight.bmp");
    SelectSubpage(surface, 1); CaptureUi(surface, directory, L"system-runtime-midnight.bmp");
    SelectSubpage(surface, 2); CaptureUi(surface, directory, L"system-advanced-midnight.bmp");
    SelectPage(surface, 0); SelectSubpage(surface, 1); CaptureUi(surface, directory, L"aim-silent-midnight.bmp");
    SelectSubpage(surface, 2); CaptureUi(surface, directory, L"aim-weapon-midnight.bmp");

    Check(SUCCEEDED(surface.swap->ResizeBuffers(1,800,600,DXGI_FORMAT_UNKNOWN,0)),
        "resize native menu preview surface to a supported scaled viewport");
    g_cfg.uiScale = 1.6f; surface.swap->Present(0,0); CenterPanel(surface);
    constexpr const wchar_t* scaledPages[] = {L"ui-aim-800.bmp",L"ui-esp-800.bmp",L"ui-movement-800.bmp",
        L"ui-appearance-800.bmp",L"ui-profiles-800.bmp",L"ui-system-800.bmp",L"ui-tools-800.bmp"};
    for (int page = 0; page < 7; ++page) {
        SelectPage(surface,page);
        if (page == 0 || page == 3 || page == 5) SelectSubpage(surface,0);
        CaptureUi(surface,directory,scaledPages[page],800,600);
    }
    SelectPage(surface,0); SelectSubpage(surface,1); CaptureUi(surface,directory,L"ui-aim-silent-800.bmp",800,600);
    SelectPage(surface,3); SelectSubpage(surface,1); CaptureUi(surface,directory,L"ui-esp-style-800.bmp",800,600);
    SelectSubpage(surface,2); CaptureUi(surface,directory,L"ui-rendering-800.bmp",800,600);
    Check(SUCCEEDED(surface.swap->ResizeBuffers(1,640,480,DXGI_FORMAT_UNKNOWN,0)),
        "resize native menu preview surface to the compact supported viewport");
    g_cfg.uiScale = 0.7f; surface.swap->Present(0,0); CenterPanel(surface);
    SelectPage(surface,0); SelectSubpage(surface,0); CaptureUi(surface,directory,L"ui-aim-compact-640.bmp",640,480);
    SelectSubpage(surface,1); CaptureUi(surface,directory,L"ui-aim-silent-compact-640.bmp",640,480);
    SelectPage(surface,5); SelectSubpage(surface,0); CaptureUi(surface,directory,L"ui-system-compact-640.bmp",640,480);
    SelectPage(surface,6); CaptureUi(surface,directory,L"ui-tools-compact-640.bmp",640,480);
    SelectPage(surface,1); CheckWalkPreview(surface); CaptureUi(surface,directory,L"ui-visuals-compact-640.bmp",640,480);
    SelectSubpage(surface,1); CaptureUi(surface,directory,L"tracers-compact.bmp",640,480);
    SelectSubpage(surface,0);
    Check(SUCCEEDED(surface.swap->ResizeBuffers(1,1600,900,DXGI_FORMAT_UNKNOWN,0)),
        "restore native menu preview surface after scaled captures");
    g_cfg.uiScale = 1.0f; g_cfg.uiTheme = 0; g_cfg.protectedLaunch = true;
    renderer::Shutdown();
    surface.swap->Present(0,0); CenterPanel(surface);
    const float regular = renderer::MeasureTextWidthRegular("Configuration and settings 123",1);
    const float semibold = renderer::MeasureTextWidth("Configuration and settings 123",1);
    Check(regular > 0 && semibold > 0 && std::fabs(regular - semibold) > 0.25f,
        "protected-mode resource creation retains distinct proportional regular and semibold fonts");
    SelectPage(surface,3); SelectSubpage(surface,0);
    CaptureUi(surface,directory,L"ui-prebuilt-font-midnight.bmp");
    SelectPage(surface,0); SelectSubpage(surface,0);
    CaptureUi(surface,directory,L"ui-protected-status-midnight.bmp");
    g_cfg = config;
    renderer::Shutdown();
    surface.swap->Present(0,0);
    SelectPage(surface, 0);
    SelectSubpage(surface, 0);
}

int espPreviewScene = 0;
rr::esp_visuals::FrameStats espPreviewStats{};
void EspPreviewFrame() {
    using namespace rr;
    const float width = static_cast<float>(renderer::GetScreenWidth());
    const float height = static_cast<float>(renderer::GetScreenHeight());
    const float sx = width / 1600, sy = height / 900;
    const float size = (std::min)(sx,sy);
    renderer::DrawRectGradientV(0,0,width,height,appearance::Rgb(46,53,62),appearance::Rgb(25,31,38));
    renderer::DrawText(36 * sx,28 * sy,appearance::Rgb(234,238,243),"ESP RENDER PREVIEW",(std::max)(0.75f,1.25f * size));
    renderer::DrawText(36 * sx,66 * sy,appearance::Rgb(155,167,182),
        "Synthetic snapshots / native drawing path / installed weapon atlas",(std::max)(0.50f,0.78f * size));
    renderer::DrawLine(36 * sx,108 * sy,width - 36 * sx,108 * sy,1,appearance::Rgb(85,96,110,100));
    // A subdued opaque background makes the real overlay's outlines inspectable.
    renderer::DrawRectFilled(0,690 * sy,width,height - 690 * sy,appearance::Rgb(30,36,43));
    renderer::DrawLine(0,690 * sy,width,690 * sy,1,appearance::Rgb(85,96,110,90));
    std::array<esp_visuals::Character,7> characters{};
    size_t count = 0;
    const auto add = [&](float x,float y,float bodyHeight,int id,const char* weapon,float distance,int role,int health) {
        auto character = test::EspCharacter(x * sx,y * sy,bodyHeight * sy,id,weapon);
        character.distanceM = distance; character.role = role; character.health = health;
        characters[count++] = character;
    };
    if (espPreviewScene == 1) {
        add(150,200,340,1,"kl545_m1",18,3,92);
        add(640,240,240,2,"kl545_m2",50,2,62);
        add(653,246,240,3,"kl545_m3",75,5,35);
        add(1592,160,200,4,"tag12k_m3",80,3,70);
        add(10,310,260,5,"tag12k_m1",28,2,40);
        add(1120,420,34,6,"kl545_m2",220,6,98);
        add(1120,270,100,7,"tag12k_m2",100,4,80);
    } else {
        add(350,220,350,1,"kl545_m1",24,2,92);
        add(800,220,350,2,"kl545_m2",38,3,62);
        add(1250,220,350,3,"kl545_m3",55,5,28);
        const char* captions[] = {"VERIFIED MK I","VERIFIED MK II","VERIFIED MK III"};
        for (int i = 0; i < 3; ++i) renderer::DrawText((260 + 450 * i) * sx,155 * sy,
            appearance::Rgb(155,167,182),captions[i],(std::max)(0.5f,0.8f * size));
    }
    espPreviewStats = esp_visuals::DrawFrame(std::span<const esp_visuals::Character>(characters.data(),count),
        renderer::GetScreenWidth(),renderer::GetScreenHeight(),g_cfg);
    const char* note = espPreviewScene == 1
        ? "Near text retains priority. Weapon icons stay enabled for small and crowded targets. Labels stay inside the viewport."
        : "Mk variants share their installed family silhouette; the adjacent badge identifies the verified tier.";
    renderer::DrawText(36 * sx,height - 40 * sy,appearance::Rgb(155,167,182),note,(std::max)(0.45f,0.75f * size));
}

void CheckEspRenderPreviews(Surface& surface) {
    using namespace rr;
    const Config config = g_cfg;
    g_cfg = Config{}; g_cfg.menuOpen = false; g_cfg.showHudWatermark = false;
    g_cfg.aimbotEnabled = g_cfg.silentAimEnabled = g_cfg.drawCrosshair = false;
    g_cfg.espEnabled = false; // The callback supplies synthetic draw-only snapshots.
    const auto directory = PreviewDirectory();
    renderer::testing::SetDrawCallback(&EspPreviewFrame);
    const auto capture = [&](UINT width,UINT height,const wchar_t* filename) {
        Check(SUCCEEDED(surface.swap->ResizeBuffers(1,width,height,DXGI_FORMAT_UNKNOWN,0)),"resize native ESP preview surface");
        ClearSurface(surface); captureFile = directory / filename; captureRequested = true;
        surface.swap->Present(0,0);
        Check(!captureRequested && captured.width == width && captured.height == height,
            "capture native ESP drawing at requested resolution");
        Check(espPreviewStats.characters >= 3 && espPreviewStats.skeletons >= 3,"native preview uses copied skeletons through production ESP draw path");
        captureFile.clear();
    };
    espPreviewScene = 0; capture(1600,900,L"esp-render-variants-1600.bmp");
    espPreviewScene = 1; capture(1600,900,L"esp-render-density-1600.bmp");
    Check(espPreviewStats.collisionSuppressed > 0,"crowded native preview exercises deterministic label collision suppression");
    capture(800,600,L"esp-render-density-800.bmp");
    espPreviewScene = 2; g_cfg.espBoxes = false; g_cfg.espHeadDot = false; g_cfg.espRoleTag = false;
    g_cfg.espWeaponScale = 0.72f; g_cfg.espSkeletonOpacity = 0.60f; g_cfg.espLabelOpacity = 0.30f;
    capture(1280,720,L"esp-render-minimal-1280.bmp");
    renderer::testing::SetDrawCallback(nullptr);
    g_cfg = config;
    Check(SUCCEEDED(surface.swap->ResizeBuffers(1,1600,900,DXGI_FORMAT_UNKNOWN,0)),"restore native menu preview surface after ESP captures");
    surface.swap->Present(0,0);
}

bool imagesAccepted = false;
void ImageFrame() {
    static constexpr uint32_t red[4] = {0xFF0000FFu, 0xFF0000FFu, 0xFF0000FFu, 0xFF0000FFu};
    static constexpr uint32_t yellow[4] = {0xFF00FFFFu, 0xFF00FFFFu, 0xFF00FFFFu, 0xFF00FFFFu};
    rr::renderer::DrawRectFilled(40, 40, 160, 160, rr::renderer::PackColor(0, 0, 255));
    imagesAccepted = rr::renderer::DrawImageRgba(red, 2, 2, 60, 60, 100, 100);
    rr::renderer::DrawRectFilled(80, 80, 20, 20, rr::renderer::PackColor(0, 255, 0));
    imagesAccepted = rr::renderer::DrawImageRgba(yellow, 2, 2, 110, 110, 70, 70) && imagesAccepted;
    rr::renderer::DrawRectFilled(130, 130, 30, 30, rr::renderer::PackColor(255, 0, 255));
    imagesAccepted = !rr::renderer::DrawImageRgba(nullptr, 2, 2, 0, 0, 20, 20) && imagesAccepted;
    imagesAccepted = !rr::renderer::DrawImageRgba(red, 0, 2, 0, 0, 20, 20) && imagesAccepted;
    imagesAccepted = !rr::renderer::DrawImageRgba(red, 2, 2, 0, 0, 20, 20, 1, 0, 0, 1) && imagesAccepted;
    imagesAccepted = !rr::renderer::DrawImageRgba(red, 2, 2, 0, 0,
        std::numeric_limits<float>::quiet_NaN(), 20) && imagesAccepted;
    rr::renderer::DrawTextRegular(220,60,rr::renderer::PackColor(245,245,245),"Regular body sample",1);
    rr::renderer::DrawText(220,96,rr::renderer::PackColor(245,245,245),"Semibold heading sample",1);
}

bool PixelIs(UINT x, UINT y, uint32_t rgb) {
    return x < captured.width && y < captured.height &&
        (captured.pixels[static_cast<size_t>(y) * captured.width + x] & 0xFFFFFFu) == (rgb & 0xFFFFFFu);
}

void CheckImagePipeline(Surface& surface) {
    using namespace rr;
    const Config config = g_cfg;
    const float regularWidth = renderer::MeasureTextWidthRegular("Customization and settings 123",1);
    const float headingWidth = renderer::MeasureTextWidth("Customization and settings 123",1);
    Check(regularWidth > 0 && headingWidth > 0 && std::fabs(regularWidth - headingWidth) > 0.25f,
        "body and heading text use distinct nonzero native font metrics");
    Check(std::fabs(renderer::MeasureTextWidthRegular("Customization and settings 123",0.7f) - regularWidth * 0.7f) < 0.02f,
        "regular body text width scales linearly with the interface");
    Check(std::fabs(renderer::MeasureTextWidthRegular("Settings\nx",1) - renderer::MeasureTextWidthRegular("Settings",1)) < 0.02f,
        "regular multiline width follows the widest line rather than adding line widths");
    g_cfg.menuOpen = false; g_cfg.showHudWatermark = false; g_cfg.espEnabled = false;
    g_cfg.aimbotEnabled = false; g_cfg.silentAimEnabled = false; g_cfg.drawCrosshair = false;
    const uint32_t pixel = 0xFFCC8844u;
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = 1; desc.Height = 1; desc.MipLevels = 1; desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_IMMUTABLE; desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA data{}; data.pSysMem = &pixel; data.SysMemPitch = sizeof(pixel);
    ID3D11Texture2D* texture = nullptr;
    ID3D11ShaderResourceView* resource = nullptr;
    Check(SUCCEEDED(surface.device->CreateTexture2D(&desc, &data, &texture)) &&
        SUCCEEDED(surface.device->CreateShaderResourceView(texture, nullptr, &resource)),
        "create independent host shader texture for state-restoration probe");
    surface.context->PSSetShaderResources(0, 1, &resource);
    renderer::testing::SetDrawCallback(&ImageFrame);
    ClearSurface(surface);
    captureFile.clear(); captureRequested = true;
    surface.swap->Present(0, 0);
    renderer::testing::SetDrawCallback(nullptr);
    Check(imagesAccepted && !captureRequested, "native RGBA drawing accepts valid images and rejects invalid bounds");
    size_t regularPixels = 0;
    for (UINT y = 60; y < (std::min)(90u,captured.height); ++y)
        for (UINT x = 220; x < (std::min)(520u,captured.width); ++x) {
            const uint32_t pixelValue = captured.pixels[static_cast<size_t>(y) * captured.width + x];
            if ((pixelValue & 255u) > 200 && ((pixelValue >> 8) & 255u) > 200 && ((pixelValue >> 16) & 255u) > 200) ++regularPixels;
        }
    Check(regularPixels > 20, "regular body sample produces visible pixels through the actual GPU font pipeline");
    Check(PixelIs(45, 45, renderer::PackColor(0, 0, 255)) && PixelIs(65, 65, renderer::PackColor(255, 0, 0)) &&
        PixelIs(85, 85, renderer::PackColor(0, 255, 0)), "GPU image and solid primitives retain first image overlap order");
    Check(PixelIs(115, 115, renderer::PackColor(255, 255, 0)) &&
        PixelIs(140, 140, renderer::PackColor(255, 0, 255)) && PixelIs(170, 170, renderer::PackColor(255, 255, 0)),
        "GPU texture switching preserves second image pixels and later solid geometry");
    ID3D11ShaderResourceView* restored = nullptr;
    surface.context->PSGetShaderResources(0, 1, &restored);
    Check(restored == resource, "RGBA image rendering restores the host pixel-shader resource");
    if (restored) restored->Release();
    ID3D11ShaderResourceView* empty = nullptr; surface.context->PSSetShaderResources(0, 1, &empty);
    resource->Release(); texture->Release();
    g_cfg = config;
}

void DenseFrame() {
    const auto color = rr::renderer::PackColor(255, 255, 255);
    // Fill the first upload with clipped triangles; only the final marker is visible.
    for (int i = 0; i < 12000; ++i)
        rr::renderer::DrawRectFilled(-100.0f, -100.0f, 2.0f, 2.0f, color);
    rr::renderer::DrawRectFilled(300.0f, 250.0f, 40.0f, 40.0f, color);
}

void CheckDenseFrame(Surface& surface) {
    const auto config = rr::g_cfg;
    rr::g_cfg.menuOpen = false;
    rr::g_cfg.showHudWatermark = false;
    rr::g_cfg.espEnabled = false;
    rr::g_cfg.aimbotEnabled = false;
    rr::g_cfg.drawCrosshair = false;
    D3D11_QUERY_DESC desc{D3D11_QUERY_OCCLUSION, 0};
    ID3D11Query* query = nullptr;
    Check(SUCCEEDED(surface.device->CreateQuery(&desc, &query)), "create dense overlay coverage query");
    rr::renderer::testing::SetDrawCallback(&DenseFrame);
    surface.context->Begin(query);
    surface.swap->Present(0, 0);
    surface.context->End(query);
    rr::renderer::testing::SetDrawCallback(nullptr);
    UINT64 covered = 0;
    HRESULT result = S_FALSE;
    const ULONGLONG deadline = GetTickCount64() + 5000;
    do {
        result = surface.context->GetData(query, &covered, sizeof(covered), 0);
        if (result != S_FALSE) break;
        Sleep(1);
    } while (GetTickCount64() < deadline);
    query->Release();
    rr::g_cfg = config;
    Check(result == S_OK && covered >= 1600,
        "render visible geometry beyond first vertex-buffer batch");
}

void CheckHostPipeline(Surface& surface) {
    using Compile = HRESULT (WINAPI*)(LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO*,
        ID3DInclude*, LPCSTR, LPCSTR, UINT, UINT, ID3DBlob**, ID3DBlob**);
    HMODULE compiler = LoadLibraryW(L"d3dcompiler_47.dll");
    Check(compiler != nullptr, "load isolated shader compiler");
    auto compile = reinterpret_cast<Compile>(GetProcAddress(compiler, "D3DCompile"));
    Check(compile != nullptr, "resolve shader compiler");
    const char* shader =
        "struct V { float4 p : SV_POSITION; };"
        "[maxvertexcount(3)] void Main(triangle V input[3], inout TriangleStream<V> output) {}";
    ID3DBlob* code = nullptr;
    ID3DBlob* errors = nullptr;
    HRESULT result = compile(shader, std::strlen(shader), nullptr, nullptr, nullptr,
        "Main", "gs_4_0", 0, 0, &code, &errors);
    if (errors) errors->Release();
    Check(SUCCEEDED(result) && code != nullptr, "compile host geometry stage that discards triangles");
    ID3D11GeometryShader* geometry = nullptr;
    Check(SUCCEEDED(surface.device->CreateGeometryShader(code->GetBufferPointer(),
        code->GetBufferSize(), nullptr, &geometry)), "create host geometry stage");
    code->Release();
    FreeLibrary(compiler);

    ID3D11RenderTargetView* targets[2]{};
    for (auto& target : targets) {
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = 800; desc.Height = 600; desc.MipLevels = 1; desc.ArraySize = 1;
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; desc.SampleDesc.Count = 1;
        desc.BindFlags = D3D11_BIND_RENDER_TARGET;
        ID3D11Texture2D* texture = nullptr;
        Check(SUCCEEDED(surface.device->CreateTexture2D(&desc, nullptr, &texture)), "create host render target");
        Check(SUCCEEDED(surface.device->CreateRenderTargetView(texture, nullptr, &target)), "create host render view");
        texture->Release();
    }
    surface.context->OMSetRenderTargets(2, targets, nullptr);
    surface.context->GSSetShader(geometry, nullptr, 0);
    D3D11_QUERY_DESC queryDesc{ D3D11_QUERY_OCCLUSION, 0 };
    ID3D11Query* query = nullptr;
    Check(SUCCEEDED(surface.device->CreateQuery(&queryDesc, &query)), "create overlay coverage query");
    surface.context->Begin(query);
    surface.swap->Present(0, 0);
    surface.context->End(query);
    UINT64 coveredSamples = 0;
    const ULONGLONG deadline = GetTickCount64() + 5000;
    do {
        result = surface.context->GetData(query, &coveredSamples, sizeof(coveredSamples), 0);
        if (result != S_FALSE) break;
        Sleep(1);
    } while (GetTickCount64() < deadline);
    Check(result == S_OK && coveredSamples > 0, "draw overlay while host geometry stage discards triangles");
    query->Release();

    ID3D11RenderTargetView* restored[2]{};
    surface.context->OMGetRenderTargets(2, restored, nullptr);
    Check(restored[0] == targets[0] && restored[1] == targets[1], "restore every host render target");
    for (auto* target : restored) if (target) target->Release();
    ID3D11GeometryShader* restoredGeometry = nullptr;
    surface.context->GSGetShader(&restoredGeometry, nullptr, nullptr);
    Check(restoredGeometry == geometry, "restore host geometry stage after overlay");
    if (restoredGeometry) restoredGeometry->Release();
    surface.context->GSSetShader(nullptr, nullptr, 0);
    surface.context->OMSetRenderTargets(0, nullptr, nullptr);
    geometry->Release();
    for (auto* target : targets) target->Release();
}

void CheckSkinThumbnailsPreserveAspect(Surface& surface) {
    using namespace rr;
    const Config saved = g_cfg;
    g_cfg.menuOpen = true;
    g_cfg.uiScale = 1.0f;
    g_cfg.skinMaskIndex = 0;
    g_cfg.skinBodyIndex = 0;
    g_cfg.skinFBodyIndex = 0;
    g_cfg.skinBagIndex = 0;
    SelectPage(surface, 8);
    SelectSubpage(surface, 2); // Costumes F (38x60 portrait thumbnails inside 84x84 showcase)
    menu::testing::SetFrameDelta(80.0f);
    for (int f = 0; f < 5; ++f) surface.swap->Present(0, 0);
    menu::testing::SetFrameDelta(-1.0f);

    ClearSurface(surface);
    captureRequested = true;
    surface.swap->Present(0, 0);
    Check(!captureRequested && !captured.pixels.empty(), "capture Skins Costumes F page");

    float enableRect[4]{};
    Check(menu::testing::ControlBounds(&g_cfg.skinChangerEnabled, enableRect),
          "locate Skins enable toggle bounds");
    // Showcase card is 220x116 positioned 42px below Enable skins; 88x88 tile box starts at (+10, +17).
    const int boxX = static_cast<int>(std::lround(enableRect[0] + 10.0f));
    const int boxY = static_cast<int>(std::lround(enableRect[1] + 59.0f));
    const int boxW = 88;
    const int boxH = 88;
    Check(boxX >= 0 && boxY >= 0 &&
              boxX + boxW < static_cast<int>(captured.width) &&
              boxY + boxH < static_cast<int>(captured.height),
          "showcase thumbnail box fits inside captured viewport");

    const auto pixelAt = [&](int x, int y) {
        return captured.pixels[static_cast<size_t>(y) * captured.width + static_cast<size_t>(x)];
    };
    const auto colorDiff = [](uint32_t a, uint32_t b) {
        const int d0 = std::abs(static_cast<int>(a & 0xFFu) - static_cast<int>(b & 0xFFu));
        const int d1 = std::abs(static_cast<int>((a >> 8) & 0xFFu) - static_cast<int>((b >> 8) & 0xFFu));
        const int d2 = std::abs(static_cast<int>((a >> 16) & 0xFFu) - static_cast<int>((b >> 16) & 0xFFu));
        return (std::max)({d0, d1, d2});
    };

    const uint32_t bg = pixelAt(boxX + 4, boxY + 4);
    const int midY = boxY + boxH / 2;
    bool leftGutterClean = true;
    bool rightGutterClean = true;
    for (int dx = 4; dx <= 12; ++dx) {
        if (colorDiff(pixelAt(boxX + dx, midY), bg) > 6) leftGutterClean = false;
        if (colorDiff(pixelAt(boxX + boxW - 1 - dx, midY), bg) > 6) rightGutterClean = false;
    }
    bool centerHasSprite = false;
    for (int x = boxX + 26; x <= boxX + boxW - 27; ++x) {
        for (int y = boxY + 20; y <= boxY + boxH - 21; y += 2) {
            if (colorDiff(pixelAt(x, y), bg) > 12) { centerHasSprite = true; break; }
        }
        if (centerHasSprite) break;
    }
    Check(leftGutterClean && rightGutterClean && centerHasSprite,
          "portrait costume thumbnail preserves aspect with symmetric dark margins");

    g_cfg = saved;
    SelectPage(surface, 0);
    SelectSubpage(surface, 0);
}
}
int main() {
    Check(SetEnvironmentVariableW(L"RR_WNDPROC", L"1") != FALSE,
        "explicitly select native message input for the existing window-message tests");
    CheckInterfaceContrast();
    Surface first(800,600);
    void** slots = *reinterpret_cast<void***>(first.swap);
    realPresent = reinterpret_cast<Present>(ReplaceTestSlot(&slots[8], reinterpret_cast<void*>(&HostPresent)));
    realResize = reinterpret_cast<Resize>(ReplaceTestSlot(&slots[13], reinterpret_cast<void*>(&HostResize)));
    Check(rr::renderer::Initialize(),"install renderer hooks");
    Check(rr::renderer::Initialize(),"renderer initialization is idempotent");
    first.swap->Present(0,0);
    Check(rr::g_status.presentCount==1,"render first frame");
    Check(rr::renderer::GetGameWindow()==first.window,"create the complete rendering pipeline");
    bool menuWasOpen=rr::g_cfg.menuOpen;
    SendMessageW(first.window,WM_KEYDOWN,VK_INSERT,0);
    Check(rr::g_cfg.menuOpen!=menuWasOpen,"menu keyboard toggle reaches the window hook");
    SendMessageW(first.window,WM_KEYDOWN,VK_INSERT,0);
    Check(rr::renderer::GetScreenWidth()==800 && rr::renderer::GetScreenHeight()==600,"read back buffer dimensions");
    CheckPanelFits("initial control center fits an 800x600 viewport");
    CheckPageMemoryAndChoices(first);
    CheckUiInteractions(first);
    CheckPolledInput(first);
    CheckProtectedInputFallback(first);
    CheckHostPipeline(first);
    CheckDenseFrame(first);
    CheckImagePipeline(first);
    CheckSkinThumbnailsPreserveAspect(first);
    const rr::Config defaults{};
    Check(defaults.espSkeleton && defaults.espSmooth, "skeleton and smooth ESP default to enabled");
    CheckVisualPreviews(first);
    CheckEspRenderPreviews(first);
    auto before=rr::g_status.presentCount.load();
    first.swap->Present(0,DXGI_PRESENT_TEST);
    Check(rr::g_status.presentCount==before,"skip test-only presentations");
    probeResize = true;
    Check(SUCCEEDED(first.swap->ResizeBuffers(1,1024,768,DXGI_FORMAT_UNKNOWN,0)),"resize without retained back buffer");
    first.swap->Present(0,0);
    Check(rr::renderer::GetScreenWidth()==1024,"recreate resized render target");
    {
        Surface second(640,480);
        second.swap->Present(0,0);
        Check(rr::renderer::GetScreenWidth()==640,"recreate resources for another device");
        Check(rr::renderer::GetGameWindow()==second.window,"bind rendering pipeline to replacement window");
        CheckPanelFits("control center fits a replacement 640x480 viewport");
        rr::renderer::Shutdown();
    }
    first.swap->Present(0,0);
    Check(rr::renderer::GetScreenWidth()==1024,"resume after swap chain replacement");
    probePresent = true;
    first.swap->Present(0,0);
    Check(rr::renderer::GetGameWindow() == nullptr, "allow concurrent cleanup during original Present");
    first.swap->Present(0,0);
    Check(rr::renderer::GetGameWindow() == first.window, "resume resources after concurrent cleanup");
    rr::g_unloadRequested=true;
    rr::renderer::Shutdown(); rr::hooks::RemoveAllHooks();
    before=rr::g_status.presentCount.load(); first.swap->Present(0,0);
    Check(rr::g_status.presentCount==before,"restore Present after stop");
    ReplaceTestSlot(&slots[8], reinterpret_cast<void*>(realPresent));
    ReplaceTestSlot(&slots[13], reinterpret_cast<void*>(realResize));
    std::printf("PASS: %d renderer lifecycle checks\n",checks);
}

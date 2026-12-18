// Wrapper for the HitlerjoeV2 EOSSDK emulator proxy (Nov 14 2026 build).
// Forwards all proxy exports to EOSSDK_HJ.dll and implements the five exports
// the current game EOS bindings import that the old proxy lacks.
#include <windows.h>
#include <cstdint>
#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace {
HMODULE g_self = nullptr;
}

extern "C" {

// EOS_AntiCheatClient_GetSystemConfig(handle, options, out_config) -> EOS_EResult
__declspec(dllexport) int32_t EOS_AntiCheatClient_GetSystemConfig(void* /*handle*/, const void* /*options*/, uint32_t* out_config) {
    if (out_config) *out_config = 0; // None: logged, game proceeds
    return 0;
}

// EOS_AntiCheatClient_GetPersistentSetting(handle, options, out_value) -> EOS_EResult
__declspec(dllexport) int32_t EOS_AntiCheatClient_GetPersistentSetting(void* /*handle*/, const void* /*options*/, void* out_value) {
    if (out_value) *reinterpret_cast<int32_t*>(out_value) = 0;
    return 0;
}

// EOS_AntiCheatClient_SetPersistentSetting(handle, options) -> EOS_EResult
__declspec(dllexport) int32_t EOS_AntiCheatClient_SetPersistentSetting(void* /*handle*/, const void* /*options*/) {
    return 0;
}

// EOS_Auth_CancelLogin(handle, options) -> EOS_EResult
__declspec(dllexport) int32_t EOS_Auth_CancelLogin(void* /*handle*/, const void* /*options*/) {
    return 0;
}

// EOS_Presence_HasExplicitPresence(handle, options) -> EOS_Bool
__declspec(dllexport) int32_t EOS_Presence_HasExplicitPresence(void* /*handle*/, const void* /*options*/) {
    return 0;
}

} // extern "C"

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID /*reserved*/) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_self = module;
        // The Nov 14 proxy refuses to initialise unless its own module path is
        // under \ROB RUN_Data\plugins\x86_64, so load that copy by full path
        // before any forwarded export resolves EOSSDK_HJ.dll by name.
        wchar_t path[MAX_PATH]{};
        GetModuleFileNameW(module, path, MAX_PATH);
        wchar_t* slash = wcsrchr(path, L'\\');
        if (slash) {
            *(slash + 1) = 0;
            wcscat_s(path, L"EOSSDK_HJ.dll");
            LoadLibraryW(path);
        }
    }
    return TRUE;
}

// robrun_eac_emu/dllmain.cpp
#include "eos_ac_hooks.hpp"

#include <windows.h>

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    switch (ul_reason_for_call) {
    case DLL_PROCESS_ATTACH:
        (void)robrun::emu::initialize_runtime(hModule);
        break;
    case DLL_PROCESS_DETACH: {
        const bool process_terminating = (lpReserved != nullptr);
        robrun::emu::shutdown_runtime(process_terminating);
        robrun::proxy::unload_real_version(process_terminating);
        break;
    }
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
    default:
        break;
    }
    return TRUE;
}

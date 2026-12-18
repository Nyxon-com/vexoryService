#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace {
void SignalEnvironmentEvent(const wchar_t* variable) {
    wchar_t name[256]{};
    const DWORD length = GetEnvironmentVariableW(variable, name, 256);
    if (!length || length >= 256) return;
    HANDLE event = OpenEventW(EVENT_MODIFY_STATE, FALSE, name);
    if (!event) return;
    SetEvent(event);
    CloseHandle(event);
}
}

BOOL APIENTRY DllMain(HMODULE, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH)
        SignalEnvironmentEvent(L"RR_LOADER_TEST_EVENT");
    else if (reason == DLL_PROCESS_DETACH)
        SignalEnvironmentEvent(L"RR_LOADER_TEST_UNLOADED_EVENT");
    return TRUE;
}

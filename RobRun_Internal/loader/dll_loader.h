#pragma once
#include <windows.h>
#include <string>

namespace rr::loader {

struct InjectOutcome {
    bool success = false;
    DWORD lastError = ERROR_SUCCESS;
    std::string stage;
    bool alreadyLoaded = false;
};

InjectOutcome ValidateDll(const std::wstring& input, std::wstring& fullPath);
InjectOutcome InjectByPid(DWORD pid, const std::wstring& dllPath);

} // namespace rr::loader

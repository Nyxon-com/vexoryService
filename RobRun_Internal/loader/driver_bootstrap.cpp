// language: C++, file: driver_bootstrap.cpp, target: Windows 11, MSVC
// Locates and maps the WmPort kernel driver before the loader injects.
// The mapper runs in its own elevated process; this process stays unelevated.

#include "driver_bootstrap.h"
#include "kernel_inject.h"

#include <shellapi.h>
#include <vector>

namespace rr::bootstrap {
namespace {

constexpr DWORD kMapperTimeoutMs = 120000;
constexpr int kProbeAttempts = 15;
constexpr DWORD kProbeIntervalMs = 400;

std::wstring DirectoryOf(const std::wstring& path) {
    const size_t slash = path.find_last_of(L"\\/");
    return slash == std::wstring::npos ? std::wstring() : path.substr(0, slash);
}

bool FileExists(const std::wstring& path) {
    const DWORD attributes = GetFileAttributesW(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY);
}

// Every supported layout for the delivery folder, nearest first. The build tree
// puts the loader three levels down; a shipped copy may sit beside it.
std::vector<std::wstring> MapperCandidates(const std::wstring& exeDir) {
    return {
        exeDir + L"\\KernelDelivery\\WmPort",
        exeDir + L"\\..\\KernelDelivery\\WmPort",
        exeDir + L"\\..\\..\\KernelDelivery\\WmPort",
        exeDir + L"\\..\\..\\..\\KernelDelivery\\WmPort",
        exeDir + L"\\..\\..\\..\\..\\KernelDelivery\\WmPort",
        exeDir + L"\\..\\..\\..\\RobRunInternal\\KernelDelivery\\WmPort",
    };
}

std::wstring FindMapperDir(std::wstring& scriptPath) {
    wchar_t modulePath[MAX_PATH]{};
    if (!GetModuleFileNameW(nullptr, modulePath, MAX_PATH)) return {};
    const std::wstring exeDir = DirectoryOf(modulePath);
    for (const std::wstring& candidate : MapperCandidates(exeDir)) {
        wchar_t full[MAX_PATH]{};
        if (!GetFullPathNameW(candidate.c_str(), MAX_PATH, full, nullptr)) continue;
        const std::wstring dir = full;
        const std::wstring script = dir + L"\\map-driver.cmd";
        if (!FileExists(script)) continue;
        if (!FileExists(dir + L"\\kd2.exe")) continue;
        if (!FileExists(dir + L"\\kernel-mode.sys")) continue;
        scriptPath = script;
        return dir;
    }
    return {};
}

DriverResult RunMapper(const std::wstring& mapperDir, const std::wstring& scriptPath) {
    DriverResult result{};
    result.scriptPath = scriptPath;
    result.mapperDir = mapperDir;

    SHELLEXECUTEINFOW info{};
    info.cbSize = sizeof(info);
    info.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI;
    info.lpVerb = L"runas";
    info.lpFile = scriptPath.c_str();
    info.lpDirectory = mapperDir.c_str();
    info.nShow = SW_SHOWNORMAL;

    if (!ShellExecuteExW(&info)) {
        result.error = GetLastError();
        // ERROR_CANCELLED is the user declining the elevation prompt, which is
        // not a failure of the mapper and gets its own status.
        result.status = result.error == ERROR_CANCELLED ? DriverStatus::Cancelled
                                                        : DriverStatus::Failed;
        return result;
    }

    if (info.hProcess) {
        WaitForSingleObject(info.hProcess, kMapperTimeoutMs);
        DWORD exitCode = 0;
        if (GetExitCodeProcess(info.hProcess, &exitCode)) result.error = exitCode;
        CloseHandle(info.hProcess);
    }

    // Best-effort log removal after elevated kd2 completes so no timestamped trace lingers.
    DeleteFileW((mapperDir + L"\\kd2.log").c_str());

    for (int attempt = 0; attempt < kProbeAttempts; ++attempt) {
        if (rr::kernel::DriverAvailable()) {
            result.status = DriverStatus::Mapped;
            result.error = ERROR_SUCCESS;
            return result;
        }
        Sleep(kProbeIntervalMs);
    }

    result.status = DriverStatus::Failed;
    if (result.error == ERROR_SUCCESS) result.error = ERROR_FILE_NOT_FOUND;
    return result;
}

} // namespace

bool IsProcessElevated() {
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) return false;
    TOKEN_ELEVATION elevation{};
    DWORD returned = 0;
    const bool elevated =
        GetTokenInformation(token, TokenElevation, &elevation, sizeof(elevation), &returned) &&
        elevation.TokenIsElevated != 0;
    CloseHandle(token);
    return elevated;
}

DriverResult EnsureWmPortDriver() {
    DriverResult result{};
    if (rr::kernel::DriverAvailable()) {
        result.status = DriverStatus::AlreadyLive;
        result.error = ERROR_SUCCESS;
        return result;
    }

    std::wstring scriptPath;
    const std::wstring mapperDir = FindMapperDir(scriptPath);
    if (mapperDir.empty()) {
        result.status = DriverStatus::Missing;
        result.error = ERROR_PATH_NOT_FOUND;
        return result;
    }

    return RunMapper(mapperDir, scriptPath);
}

} // namespace rr::bootstrap

// robrun_eac_emu/proxy_version.cpp
#include <windows.h>

#include <array>
#include <atomic>
#include <cwchar>
#include <mutex>

namespace robrun::proxy {

namespace {

using FnGetFileVersionInfoA = BOOL(WINAPI*)(LPCSTR, DWORD, DWORD, LPVOID);
using FnGetFileVersionInfoByHandle = BOOL(WINAPI*)(DWORD, HANDLE, LPVOID*, LPDWORD);
using FnGetFileVersionInfoExA = BOOL(WINAPI*)(DWORD, LPCSTR, DWORD, DWORD, LPVOID);
using FnGetFileVersionInfoExW = BOOL(WINAPI*)(DWORD, LPCWSTR, DWORD, DWORD, LPVOID);
using FnGetFileVersionInfoSizeA = DWORD(WINAPI*)(LPCSTR, LPDWORD);
using FnGetFileVersionInfoSizeExA = DWORD(WINAPI*)(DWORD, LPCSTR, LPDWORD);
using FnGetFileVersionInfoSizeExW = DWORD(WINAPI*)(DWORD, LPCWSTR, LPDWORD);
using FnGetFileVersionInfoSizeW = DWORD(WINAPI*)(LPCWSTR, LPDWORD);
using FnGetFileVersionInfoW = BOOL(WINAPI*)(LPCWSTR, DWORD, DWORD, LPVOID);
using FnVerFindFileA = DWORD(WINAPI*)(DWORD, LPCSTR, LPCSTR, LPCSTR, LPSTR, PUINT, LPSTR, PUINT);
using FnVerFindFileW = DWORD(WINAPI*)(DWORD, LPCWSTR, LPCWSTR, LPCWSTR, LPWSTR, PUINT, LPWSTR, PUINT);
using FnVerInstallFileA = DWORD(WINAPI*)(DWORD, LPCSTR, LPCSTR, LPCSTR, LPCSTR, LPCSTR, LPSTR, PUINT);
using FnVerInstallFileW = DWORD(WINAPI*)(DWORD, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, LPWSTR, PUINT);
using FnVerLanguageNameA = DWORD(WINAPI*)(DWORD, LPSTR, DWORD);
using FnVerLanguageNameW = DWORD(WINAPI*)(DWORD, LPWSTR, DWORD);
using FnVerQueryValueA = BOOL(WINAPI*)(LPCVOID, LPCSTR, LPVOID*, PUINT);
using FnVerQueryValueW = BOOL(WINAPI*)(LPCVOID, LPCWSTR, LPVOID*, PUINT);

struct VersionDispatchTable {
    HMODULE module{nullptr};
    std::atomic<bool> shutting_down{false};
    FnGetFileVersionInfoA get_file_version_info_a{nullptr};
    FnGetFileVersionInfoByHandle get_file_version_info_by_handle{nullptr};
    FnGetFileVersionInfoExA get_file_version_info_ex_a{nullptr};
    FnGetFileVersionInfoExW get_file_version_info_ex_w{nullptr};
    FnGetFileVersionInfoSizeA get_file_version_info_size_a{nullptr};
    FnGetFileVersionInfoSizeExA get_file_version_info_size_ex_a{nullptr};
    FnGetFileVersionInfoSizeExW get_file_version_info_size_ex_w{nullptr};
    FnGetFileVersionInfoSizeW get_file_version_info_size_w{nullptr};
    FnGetFileVersionInfoW get_file_version_info_w{nullptr};
    FnVerFindFileA ver_find_file_a{nullptr};
    FnVerFindFileW ver_find_file_w{nullptr};
    FnVerInstallFileA ver_install_file_a{nullptr};
    FnVerInstallFileW ver_install_file_w{nullptr};
    FnVerLanguageNameA ver_language_name_a{nullptr};
    FnVerLanguageNameW ver_language_name_w{nullptr};
    FnVerQueryValueA ver_query_value_a{nullptr};
    FnVerQueryValueW ver_query_value_w{nullptr};
};

VersionDispatchTable g_dispatch{};
std::once_flag g_init_once;

template <typename FnPtr>
void resolve_proc(HMODULE mod, const char* name, FnPtr& out) noexcept {
    out = reinterpret_cast<FnPtr>(::GetProcAddress(mod, name));
}

void load_real_version_dll() noexcept {
    if (g_dispatch.shutting_down.load(std::memory_order_acquire)) {
        return;
    }

    std::array<wchar_t, MAX_PATH + 32> system_path{};
    const UINT len = ::GetSystemDirectoryW(system_path.data(), MAX_PATH);

    HMODULE mod = nullptr;
    if (len > 0 && len < MAX_PATH) {
        if (system_path[len - 1] != L'\\') {
            system_path[len] = L'\\';
            std::wcscpy(system_path.data() + len + 1, L"version.dll");
        } else {
            std::wcscpy(system_path.data() + len, L"version.dll");
        }
        mod = ::LoadLibraryW(system_path.data());
    }

    if (mod == nullptr) {
        mod = ::LoadLibraryW(L"C:\\Windows\\System32\\version.dll");
    }

    if (mod == nullptr) {
        return;
    }

    g_dispatch.module = mod;
    resolve_proc(mod, "GetFileVersionInfoA", g_dispatch.get_file_version_info_a);
    resolve_proc(mod, "GetFileVersionInfoByHandle", g_dispatch.get_file_version_info_by_handle);
    resolve_proc(mod, "GetFileVersionInfoExA", g_dispatch.get_file_version_info_ex_a);
    resolve_proc(mod, "GetFileVersionInfoExW", g_dispatch.get_file_version_info_ex_w);
    resolve_proc(mod, "GetFileVersionInfoSizeA", g_dispatch.get_file_version_info_size_a);
    resolve_proc(mod, "GetFileVersionInfoSizeExA", g_dispatch.get_file_version_info_size_ex_a);
    resolve_proc(mod, "GetFileVersionInfoSizeExW", g_dispatch.get_file_version_info_size_ex_w);
    resolve_proc(mod, "GetFileVersionInfoSizeW", g_dispatch.get_file_version_info_size_w);
    resolve_proc(mod, "GetFileVersionInfoW", g_dispatch.get_file_version_info_w);
    resolve_proc(mod, "VerFindFileA", g_dispatch.ver_find_file_a);
    resolve_proc(mod, "VerFindFileW", g_dispatch.ver_find_file_w);
    resolve_proc(mod, "VerInstallFileA", g_dispatch.ver_install_file_a);
    resolve_proc(mod, "VerInstallFileW", g_dispatch.ver_install_file_w);
    resolve_proc(mod, "VerLanguageNameA", g_dispatch.ver_language_name_a);
    resolve_proc(mod, "VerLanguageNameW", g_dispatch.ver_language_name_w);
    resolve_proc(mod, "VerQueryValueA", g_dispatch.ver_query_value_a);
    resolve_proc(mod, "VerQueryValueW", g_dispatch.ver_query_value_w);
}

const VersionDispatchTable& ensure_loaded() noexcept {
    std::call_once(g_init_once, load_real_version_dll);
    return g_dispatch;
}

} // namespace

void preload_real_version() noexcept {
    (void)ensure_loaded();
}

void unload_real_version(bool process_terminating) noexcept {
    g_dispatch.shutting_down.store(true, std::memory_order_release);
    if (!process_terminating && g_dispatch.module != nullptr) {
        HMODULE mod = g_dispatch.module;
        g_dispatch.module = nullptr;
        ::FreeLibrary(mod);
    }
}

} // namespace robrun::proxy

extern "C" {

BOOL WINAPI Proxy_GetFileVersionInfoA(LPCSTR lptstrFilename, DWORD dwHandle, DWORD dwLen, LPVOID lpData) {
    const auto& dt = robrun::proxy::ensure_loaded();
    if (dt.get_file_version_info_a == nullptr) {
        ::SetLastError(ERROR_PROC_NOT_FOUND);
        return FALSE;
    }
    return dt.get_file_version_info_a(lptstrFilename, dwHandle, dwLen, lpData);
}

BOOL WINAPI Proxy_GetFileVersionInfoByHandle(DWORD dwFlags, HANDLE hFile, LPVOID* lplpData, LPDWORD pdwLen) {
    const auto& dt = robrun::proxy::ensure_loaded();
    if (dt.get_file_version_info_by_handle == nullptr) {
        ::SetLastError(ERROR_PROC_NOT_FOUND);
        return FALSE;
    }
    return dt.get_file_version_info_by_handle(dwFlags, hFile, lplpData, pdwLen);
}

BOOL WINAPI Proxy_GetFileVersionInfoExA(DWORD dwFlags, LPCSTR lpwstrFilename, DWORD dwHandle, DWORD dwLen, LPVOID lpData) {
    const auto& dt = robrun::proxy::ensure_loaded();
    if (dt.get_file_version_info_ex_a == nullptr) {
        ::SetLastError(ERROR_PROC_NOT_FOUND);
        return FALSE;
    }
    return dt.get_file_version_info_ex_a(dwFlags, lpwstrFilename, dwHandle, dwLen, lpData);
}

BOOL WINAPI Proxy_GetFileVersionInfoExW(DWORD dwFlags, LPCWSTR lpwstrFilename, DWORD dwHandle, DWORD dwLen, LPVOID lpData) {
    const auto& dt = robrun::proxy::ensure_loaded();
    if (dt.get_file_version_info_ex_w == nullptr) {
        ::SetLastError(ERROR_PROC_NOT_FOUND);
        return FALSE;
    }
    return dt.get_file_version_info_ex_w(dwFlags, lpwstrFilename, dwHandle, dwLen, lpData);
}

DWORD WINAPI Proxy_GetFileVersionInfoSizeA(LPCSTR lptstrFilename, LPDWORD lpdwHandle) {
    const auto& dt = robrun::proxy::ensure_loaded();
    if (dt.get_file_version_info_size_a == nullptr) {
        ::SetLastError(ERROR_PROC_NOT_FOUND);
        return 0;
    }
    return dt.get_file_version_info_size_a(lptstrFilename, lpdwHandle);
}

DWORD WINAPI Proxy_GetFileVersionInfoSizeExA(DWORD dwFlags, LPCSTR lpwstrFilename, LPDWORD lpdwHandle) {
    const auto& dt = robrun::proxy::ensure_loaded();
    if (dt.get_file_version_info_size_ex_a == nullptr) {
        ::SetLastError(ERROR_PROC_NOT_FOUND);
        return 0;
    }
    return dt.get_file_version_info_size_ex_a(dwFlags, lpwstrFilename, lpdwHandle);
}

DWORD WINAPI Proxy_GetFileVersionInfoSizeExW(DWORD dwFlags, LPCWSTR lpwstrFilename, LPDWORD lpdwHandle) {
    const auto& dt = robrun::proxy::ensure_loaded();
    if (dt.get_file_version_info_size_ex_w == nullptr) {
        ::SetLastError(ERROR_PROC_NOT_FOUND);
        return 0;
    }
    return dt.get_file_version_info_size_ex_w(dwFlags, lpwstrFilename, lpdwHandle);
}

DWORD WINAPI Proxy_GetFileVersionInfoSizeW(LPCWSTR lptstrFilename, LPDWORD lpdwHandle) {
    const auto& dt = robrun::proxy::ensure_loaded();
    if (dt.get_file_version_info_size_w == nullptr) {
        ::SetLastError(ERROR_PROC_NOT_FOUND);
        return 0;
    }
    return dt.get_file_version_info_size_w(lptstrFilename, lpdwHandle);
}

BOOL WINAPI Proxy_GetFileVersionInfoW(LPCWSTR lptstrFilename, DWORD dwHandle, DWORD dwLen, LPVOID lpData) {
    const auto& dt = robrun::proxy::ensure_loaded();
    if (dt.get_file_version_info_w == nullptr) {
        ::SetLastError(ERROR_PROC_NOT_FOUND);
        return FALSE;
    }
    return dt.get_file_version_info_w(lptstrFilename, dwHandle, dwLen, lpData);
}

DWORD WINAPI Proxy_VerFindFileA(
    DWORD uFlags,
    LPCSTR szFileName,
    LPCSTR szWinDir,
    LPCSTR szAppDir,
    LPSTR szCurDir,
    PUINT puCurDirLen,
    LPSTR szDestDir,
    PUINT puDestDirLen) {
    const auto& dt = robrun::proxy::ensure_loaded();
    if (dt.ver_find_file_a == nullptr) {
        ::SetLastError(ERROR_PROC_NOT_FOUND);
        return 0;
    }
    return dt.ver_find_file_a(uFlags, szFileName, szWinDir, szAppDir, szCurDir, puCurDirLen, szDestDir, puDestDirLen);
}

DWORD WINAPI Proxy_VerFindFileW(
    DWORD uFlags,
    LPCWSTR szFileName,
    LPCWSTR szWinDir,
    LPCWSTR szAppDir,
    LPWSTR szCurDir,
    PUINT puCurDirLen,
    LPWSTR szDestDir,
    PUINT puDestDirLen) {
    const auto& dt = robrun::proxy::ensure_loaded();
    if (dt.ver_find_file_w == nullptr) {
        ::SetLastError(ERROR_PROC_NOT_FOUND);
        return 0;
    }
    return dt.ver_find_file_w(uFlags, szFileName, szWinDir, szAppDir, szCurDir, puCurDirLen, szDestDir, puDestDirLen);
}

DWORD WINAPI Proxy_VerInstallFileA(
    DWORD uFlags,
    LPCSTR szSrcFileName,
    LPCSTR szDestFileName,
    LPCSTR szSrcDir,
    LPCSTR szDestDir,
    LPCSTR szCurDir,
    LPSTR szTmpFile,
    PUINT puTmpFileLen) {
    const auto& dt = robrun::proxy::ensure_loaded();
    if (dt.ver_install_file_a == nullptr) {
        ::SetLastError(ERROR_PROC_NOT_FOUND);
        return 0;
    }
    return dt.ver_install_file_a(
        uFlags, szSrcFileName, szDestFileName, szSrcDir, szDestDir, szCurDir, szTmpFile, puTmpFileLen);
}

DWORD WINAPI Proxy_VerInstallFileW(
    DWORD uFlags,
    LPCWSTR szSrcFileName,
    LPCWSTR szDestFileName,
    LPCWSTR szSrcDir,
    LPCWSTR szDestDir,
    LPCWSTR szCurDir,
    LPWSTR szTmpFile,
    PUINT puTmpFileLen) {
    const auto& dt = robrun::proxy::ensure_loaded();
    if (dt.ver_install_file_w == nullptr) {
        ::SetLastError(ERROR_PROC_NOT_FOUND);
        return 0;
    }
    return dt.ver_install_file_w(
        uFlags, szSrcFileName, szDestFileName, szSrcDir, szDestDir, szCurDir, szTmpFile, puTmpFileLen);
}

DWORD WINAPI Proxy_VerLanguageNameA(DWORD wLang, LPSTR szLang, DWORD cchLang) {
    const auto& dt = robrun::proxy::ensure_loaded();
    if (dt.ver_language_name_a == nullptr) {
        ::SetLastError(ERROR_PROC_NOT_FOUND);
        return 0;
    }
    return dt.ver_language_name_a(wLang, szLang, cchLang);
}

DWORD WINAPI Proxy_VerLanguageNameW(DWORD wLang, LPWSTR szLang, DWORD cchLang) {
    const auto& dt = robrun::proxy::ensure_loaded();
    if (dt.ver_language_name_w == nullptr) {
        ::SetLastError(ERROR_PROC_NOT_FOUND);
        return 0;
    }
    return dt.ver_language_name_w(wLang, szLang, cchLang);
}

BOOL WINAPI Proxy_VerQueryValueA(LPCVOID pBlock, LPCSTR lpSubBlock, LPVOID* lplpBuffer, PUINT puLen) {
    const auto& dt = robrun::proxy::ensure_loaded();
    if (dt.ver_query_value_a == nullptr) {
        ::SetLastError(ERROR_PROC_NOT_FOUND);
        return FALSE;
    }
    return dt.ver_query_value_a(pBlock, lpSubBlock, lplpBuffer, puLen);
}

BOOL WINAPI Proxy_VerQueryValueW(LPCVOID pBlock, LPCWSTR lpSubBlock, LPVOID* lplpBuffer, PUINT puLen) {
    const auto& dt = robrun::proxy::ensure_loaded();
    if (dt.ver_query_value_w == nullptr) {
        ::SetLastError(ERROR_PROC_NOT_FOUND);
        return FALSE;
    }
    return dt.ver_query_value_w(pBlock, lpSubBlock, lplpBuffer, puLen);
}

} // extern "C"

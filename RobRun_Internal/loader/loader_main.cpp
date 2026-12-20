#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <winsvc.h>
#include <conio.h>
#include "dll_loader.h"
#include "driver_bootstrap.h"
#include "kernel_inject.h"

#include <cstdio>
#include <cstdarg>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <string>
#include <vector>
#include <algorithm>
#include <cerrno>
#include <limits>

namespace {

constexpr const wchar_t* kGameExeName = L"ROB RUN.exe";
constexpr const wchar_t* kProtectedLauncherName = L"start_protected_game.exe";
constexpr const wchar_t* kGameAssemblyName = L"GameAssembly.dll";
constexpr const wchar_t* kDllFileName = L"RobRunInternal.dll";
constexpr const wchar_t* kSteamAppId = L"4262460";
constexpr const wchar_t* kProtectedLaunchEnv = L"SC_LAUNCH";
constexpr const wchar_t* kEacServiceName = L"EasyAntiCheat_EOS";
constexpr const wchar_t* kPlayerLogRelPath = L"\\AppData\\LocalLow\\Kefir\\ROB RUN\\Player.log";

bool g_ansiEnabled = false;
bool g_noPause = false;
bool g_skipBootstrap = false;

void InitConsole() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD mode = 0;
        if (GetConsoleMode(hOut, &mode)) {
            if (SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING)) {
                g_ansiEnabled = true;
            } else {
                g_ansiEnabled = (mode & ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
            }
        }
    }
}

// ANSI color helpers (gracefully degrade to empty strings if VT disabled)
const char* CReset()   { return g_ansiEnabled ? "\x1b[0m" : ""; }
const char* CBold()    { return g_ansiEnabled ? "\x1b[1m" : ""; }
const char* CDim()     { return g_ansiEnabled ? "\x1b[2m" : ""; }
const char* CCyan()    { return g_ansiEnabled ? "\x1b[38;2;56;189;248m" : ""; }
const char* CTeal()    { return g_ansiEnabled ? "\x1b[38;2;45;212;191m" : ""; }
const char* CGreen()   { return g_ansiEnabled ? "\x1b[38;2;74;222;128m" : ""; }
const char* CYellow()  { return g_ansiEnabled ? "\x1b[38;2;250;204;21m" : ""; }
const char* CRed()     { return g_ansiEnabled ? "\x1b[38;2;248;113;113m" : ""; }
const char* CMuted()   { return g_ansiEnabled ? "\x1b[38;2;148;163;184m" : ""; }
const char* CWhite()   { return g_ansiEnabled ? "\x1b[38;2;241;245;249m" : ""; }

void PrintClearScreen() {
    if (g_ansiEnabled) {
        std::printf("\x1b[2J\x1b[H");
    } else {
        std::printf("\n");
    }
}

void PrintBadge(const char* tag, const char* color, const char* fmt, ...) {
    std::printf("%s[%s]%s ", color, tag, CReset());
    va_list args;
    va_start(args, fmt);
    std::vprintf(fmt, args);
    va_end(args);
    std::printf("\n");
}

std::string WideToUtf8(const std::wstring& ws) {
    if (ws.empty()) return {};
    int needed = WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (needed <= 1) return {};
    std::string out(static_cast<size_t>(needed), '\0');
    WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), -1, &out[0], needed, nullptr, nullptr);
    out.resize(static_cast<size_t>(needed - 1));
    return out;
}

bool FileExistsW(const std::wstring& path) {
    DWORD attr = GetFileAttributesW(path.c_str());
    return attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY);
}

std::wstring GetDirectoryOf(const std::wstring& path) {
    size_t pos = path.find_last_of(L"\\/");
    return (pos == std::wstring::npos) ? L"." : path.substr(0, pos);
}

std::wstring ResolveDefaultDllPath() {
    wchar_t exePath[MAX_PATH] = {};
    if (GetModuleFileNameW(nullptr, exePath, MAX_PATH)) {
        std::wstring candidate = GetDirectoryOf(exePath) + L"\\" + kDllFileName;
        if (FileExistsW(candidate)) return candidate;
    }
    wchar_t cwd[MAX_PATH] = {};
    if (GetCurrentDirectoryW(MAX_PATH, cwd)) {
        std::wstring candidate = std::wstring(cwd) + L"\\" + kDllFileName;
        if (FileExistsW(candidate)) return candidate;
    }
    return kDllFileName;
}

std::wstring ReadRegistryStringW(HKEY root, const wchar_t* subkey, const wchar_t* valueName) {
    HKEY key = nullptr;
    if (RegOpenKeyExW(root, subkey, 0, KEY_READ | KEY_WOW64_32KEY, &key) != ERROR_SUCCESS) {
        if (RegOpenKeyExW(root, subkey, 0, KEY_READ, &key) != ERROR_SUCCESS) {
            return {};
        }
    }
    wchar_t buf[MAX_PATH * 2] = {};
    DWORD type = 0;
    DWORD cb = sizeof(buf);
    LONG rc = RegQueryValueExW(key, valueName, nullptr, &type, reinterpret_cast<LPBYTE>(buf), &cb);
    RegCloseKey(key);
    if (rc == ERROR_SUCCESS && (type == REG_SZ || type == REG_EXPAND_SZ)) {
        return std::wstring(buf);
    }
    return {};
}

std::wstring ResolveDefaultLauncherPath(const std::wstring& exePath) {
    return GetDirectoryOf(exePath) + L"\\" + kProtectedLauncherName;
}

std::wstring ResolveDefaultGameExePath() {
    std::vector<std::wstring> roots;
    std::wstring steamReg = ReadRegistryStringW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath");
    if (!steamReg.empty()) {
        for (auto& ch : steamReg) {
            if (ch == L'/') ch = L'\\';
        }
        roots.push_back(steamReg + L"\\steamapps\\common\\Rob Run\\ROB RUN.exe");
    }
    std::wstring steamMach = ReadRegistryStringW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Valve\\Steam", L"InstallPath");
    if (!steamMach.empty()) {
        roots.push_back(steamMach + L"\\steamapps\\common\\Rob Run\\ROB RUN.exe");
    }
    roots.push_back(L"C:\\Program Files (x86)\\Steam\\steamapps\\common\\Rob Run\\ROB RUN.exe");
    roots.push_back(L"C:\\Program Files\\Steam\\steamapps\\common\\Rob Run\\ROB RUN.exe");
    roots.push_back(L"D:\\SteamLibrary\\steamapps\\common\\Rob Run\\ROB RUN.exe");
    roots.push_back(L"E:\\SteamLibrary\\steamapps\\common\\Rob Run\\ROB RUN.exe");

    for (const auto& candidate : roots) {
        if (FileExistsW(candidate)) return candidate;
    }
    return roots.front();
}

std::vector<DWORD> FindProcessesByName(const wchar_t* exeName) {
    std::vector<DWORD> pids;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return pids;

    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, exeName) == 0) {
                pids.push_back(pe.th32ProcessID);
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return pids;
}

bool IsModuleLoadedInProcess(DWORD pid, const wchar_t* moduleName, bool* outAccessDenied = nullptr) {
    if (outAccessDenied) *outAccessDenied = false;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (snap == INVALID_HANDLE_VALUE) {
        if (outAccessDenied && GetLastError() == ERROR_ACCESS_DENIED) {
            *outAccessDenied = true;
        }
        return false;
    }

    MODULEENTRY32W me{};
    me.dwSize = sizeof(me);
    bool found = false;
    if (Module32FirstW(snap, &me)) {
        do {
            if (_wcsicmp(me.szModule, moduleName) == 0) {
                found = true;
                break;
            }
        } while (Module32NextW(snap, &me));
    }
    CloseHandle(snap);
    return found;
}

bool HasVisibleWindowForPid(DWORD pid) {
    struct Ctx { DWORD pid; bool found; } ctx{ pid, false };
    EnumWindows([](HWND hwnd, LPARAM lParam) -> BOOL {
        auto* c = reinterpret_cast<Ctx*>(lParam);
        if (!IsWindowVisible(hwnd)) return TRUE;
        DWORD wpid = 0;
        GetWindowThreadProcessId(hwnd, &wpid);
        if (wpid == c->pid) {
            RECT r{};
            if (GetWindowRect(hwnd, &r) && (r.right - r.left) > 120 && (r.bottom - r.top) > 120) {
                c->found = true;
                return FALSE;
            }
        }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&ctx));
    return ctx.found;
}

enum class ModuleWaitResult {
    Loaded,
    ProcessExited,
    AccessDenied,
    TimedOut
};

ModuleWaitResult WaitForRemoteModule(DWORD pid, HANDLE hProcOpt, const wchar_t* moduleName, DWORD timeoutMs, DWORD* outExitCode = nullptr) {
    const DWORD start = GetTickCount();
    const char* spinner = "|/-\\";
    int tick = 0;

    while (GetTickCount() - start < timeoutMs) {
        bool accessDenied = false;
        if (IsModuleLoadedInProcess(pid, moduleName, &accessDenied)) {
            if (g_ansiEnabled) std::printf("\r\x1b[K");
            return ModuleWaitResult::Loaded;
        }
        if (accessDenied) {
            if (g_ansiEnabled) std::printf("\r\x1b[K");
            return ModuleWaitResult::AccessDenied;
        }
        if (hProcOpt) {
            DWORD exitCode = STILL_ACTIVE;
            if (GetExitCodeProcess(hProcOpt, &exitCode) && exitCode != STILL_ACTIVE) {
                if (outExitCode) *outExitCode = exitCode;
                if (g_ansiEnabled) std::printf("\r\x1b[K");
                return ModuleWaitResult::ProcessExited;
            }
        } else {
            auto alive = FindProcessesByName(kGameExeName);
            if (std::find(alive.begin(), alive.end(), pid) == alive.end()) {
                if (g_ansiEnabled) std::printf("\r\x1b[K");
                return ModuleWaitResult::ProcessExited;
            }
        }

        double elapsed = (GetTickCount() - start) / 1000.0;
        std::printf("\r%s[%c]%s Waiting for %s (PID %lu)... %.1fs",
                    CCyan(), spinner[tick & 3], CReset(),
                    WideToUtf8(moduleName).c_str(), pid, elapsed);
        std::fflush(stdout);
        ++tick;
        Sleep(120);
    }

    if (g_ansiEnabled) std::printf("\r\x1b[K");
    return ModuleWaitResult::TimedOut;
}

using rr::loader::InjectOutcome;
using rr::loader::InjectByPid;

static void BootstrapKernelDriver();

// start_protected_game.exe does not forward RR_PROTECTED_LAUNCH into the game
// child reliably. Drop a PID-bound marker so DllMain can tell a genuine EAC
// session from a direct launch even when the environment was rebuilt.
static bool WriteProtectedMarker(const wchar_t* directory, DWORD pid) {
    wchar_t name[64]{};
    if (swprintf_s(name, L"cache_%lu.tmp",
                   static_cast<unsigned long>(pid)) < 0)
        return false;
    wchar_t marker[MAX_PATH + 64]{};
    if (swprintf_s(marker, L"%s%s", directory, name) < 0) return false;
    HANDLE file = CreateFileW(marker, GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                              CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    CloseHandle(file);
    return true;
}

bool MarkProtectedLaunch(DWORD pid, const std::wstring& dllPath) {
    if (!pid) return false;
    bool written = false;
    wchar_t temp[MAX_PATH]{};
    if (GetTempPathW(MAX_PATH, temp)) written |= WriteProtectedMarker(temp, pid);

    wchar_t dllDir[MAX_PATH]{};
    const DWORD length = GetFullPathNameW(dllPath.c_str(), MAX_PATH, dllDir, nullptr);
    if (length > 0 && length < MAX_PATH) {
        wchar_t* slash = wcsrchr(dllDir, L'\\');
        if (slash) {
            *(slash + 1) = L'\0';
            written |= WriteProtectedMarker(dllDir, pid);
        }
    }
    return written;
}

static void RemoveProtectedMarkers(DWORD pid, const std::wstring& dllPath) {
    if (!pid) return;
    wchar_t name[64]{};
    if (swprintf_s(name, L"cache_%lu.tmp",
                   static_cast<unsigned long>(pid)) < 0)
        return;
    wchar_t temp[MAX_PATH]{};
    if (GetTempPathW(MAX_PATH, temp)) {
        wchar_t marker[MAX_PATH + 64]{};
        if (swprintf_s(marker, L"%s%s", temp, name) >= 0) DeleteFileW(marker);
    }
    wchar_t dllDir[MAX_PATH]{};
    const DWORD length = GetFullPathNameW(dllPath.c_str(), MAX_PATH, dllDir, nullptr);
    if (length > 0 && length < MAX_PATH) {
        wchar_t* slash = wcsrchr(dllDir, L'\\');
        if (slash) {
            *(slash + 1) = L'\0';
            if (wcscat_s(dllDir, name) == 0) DeleteFileW(dllDir);
        }
    }
}

static void ClearProtectedModeRegistry() {
    HKEY key = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\SysCache", 0,
                      KEY_SET_VALUE, &key) == ERROR_SUCCESS && key) {
        RegDeleteValueW(key, L"Mode");
        RegCloseKey(key);
    }
    RegDeleteKeyW(HKEY_CURRENT_USER, L"Software\\SysCache");
}

void PrintBoxLine(const char* borderCol, const char* textCol, const char* content, int innerWidth = 76) {
    int len = static_cast<int>(std::strlen(content));
    int pad = std::max(0, innerWidth - len);
    std::printf("  %s│%s %s%s%*s%s%s│%s\n",
                borderCol, CReset(), textCol, content, pad, "", CReset(), borderCol, CReset());
}

void PrintAccessDeniedDiagnosis(DWORD pid, const InjectOutcome& out) {
    std::printf("\n");
    if (g_ansiEnabled) {
        char line1[128]{}, line2[128]{};
        std::snprintf(line1, sizeof(line1), "ACCESS DENIED (%s, GetLastError=%lu) on PID %lu",
                      out.stage.c_str(), out.lastError, pid);
        std::snprintf(line2, sizeof(line2), "Process memory access was denied. No attachment was performed.");
        std::printf("  %s╭──────────────────────────────────────────────────────────────────────────────╮%s\n", CRed(), CReset());
        PrintBoxLine(CRed(), CYellow(), line1);
        PrintBoxLine(CRed(), CWhite(), line2);
        PrintBoxLine(CRed(), CMuted(), "The game can continue running normally through Steam.");
        PrintBoxLine(CRed(), CGreen(), "Action: --steam opens the normal game. Attachment was not performed.");
        std::printf("  %s╰──────────────────────────────────────────────────────────────────────────────╯%s\n", CRed(), CReset());
    } else {
        std::printf("  [!] ACCESS DENIED (%s, GetLastError=%lu) on PID %lu.\n", out.stage.c_str(), out.lastError, pid);
        std::printf("      Process memory access was denied. No attachment was performed.\n");
        std::printf("      The game can continue running normally through Steam.\n");
        std::printf("      --steam opens the normal game without attaching a DLL.\n");
    }
}

void PrintSuccessBanner(DWORD pid, bool alreadyLoaded = false) {
    std::printf("\n");
    if (g_ansiEnabled) {
        char line1[128]{};
        std::snprintf(line1, sizeof(line1), "Requested DLL %s in PID %lu", alreadyLoaded ? "already loaded" : "loaded", pid);
        std::printf("  %s╭──────────────────────────────────────────────────────────────────────────────╮%s\n", CGreen(), CReset());
        PrintBoxLine(CGreen(), CTeal(), line1);
        PrintBoxLine(CGreen(), CWhite(), "Runtime startup is reported separately in RobRunInternal.log.");
        std::printf("  %s╰──────────────────────────────────────────────────────────────────────────────╯%s\n", CGreen(), CReset());
    } else {
        std::printf("  [OK] Requested DLL %s in PID %lu.\n", alreadyLoaded ? "already loaded" : "loaded", pid);
        std::printf("       Runtime startup is reported separately in RobRunInternal.log.\n");
    }
}

bool LaunchThroughSteam() {
    const auto running = FindProcessesByName(kGameExeName);
    if (!running.empty()) {
        PrintBadge("INFO", CTeal(), "ROB RUN is already running (PID %lu). No new instance was started.", running.front());
        return true;
    }

    const std::wstring uri = std::wstring(L"steam://rungameid/") + kSteamAppId;
    SHELLEXECUTEINFOW request{};
    request.cbSize = sizeof(request);
    request.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_FLAG_NO_UI;
    request.lpVerb = L"open";
    request.lpFile = uri.c_str();
    request.nShow = SW_SHOWNORMAL;
    if (!ShellExecuteExW(&request)) {
        PrintBadge("ERR", CRed(), "Steam launch failed (GetLastError=%lu). Open ROB RUN from the Steam library.", GetLastError());
        return false;
    }
    if (request.hProcess) CloseHandle(request.hProcess);
    PrintBadge("INFO", CTeal(), "Steam launch requested. No DLL will be loaded during startup.");

    const ULONGLONG deadline = GetTickCount64() + 30000;
    while (GetTickCount64() < deadline) {
        for (DWORD pid : FindProcessesByName(kGameExeName)) {
            if (HasVisibleWindowForPid(pid)) {
                PrintBadge("OK", CGreen(), "ROB RUN window detected (PID %lu). Steam controls sign-in.", pid);
                return true;
            }
        }
        Sleep(500);
    }
    PrintBadge("WARN", CYellow(), "No ROB RUN window was detected within 30 seconds. Check the Steam library.");
    return false;
}
bool TerminateRunningGameIfUserConfirms(const std::vector<DWORD>& gamePids, const std::vector<DWORD>& launcherPids) {
    if (gamePids.empty() && launcherPids.empty()) return true;

    std::printf("\n");
    PrintBadge("WARN", CYellow(), "An existing ROB RUN / launcher instance is currently running:");
    for (DWORD p : launcherPids) std::printf("        • start_protected_game.exe (PID %lu)\n", p);
    for (DWORD p : gamePids)     std::printf("        • ROB RUN.exe (PID %lu)\n", p);

    std::printf("\n  Terminate running game instance(s) and launch cleanly in the selected mode? [y/N]: ");
    std::fflush(stdout);
    char ans[32] = {};
    if (!std::fgets(ans, sizeof(ans), stdin)) return false;
    if (ans[0] != 'y' && ans[0] != 'Y') {
        PrintBadge("INFO", CMuted(), "Cancelled direct launch.");
        return false;
    }

    auto killList = [](const std::vector<DWORD>& pids) {
        for (DWORD p : pids) {
            HANDLE h = OpenProcess(PROCESS_TERMINATE, FALSE, p);
            if (h) {
                TerminateProcess(h, 0);
                WaitForSingleObject(h, 2500);
                CloseHandle(h);
            }
        }
    };
    killList(launcherPids);
    killList(gamePids);
    Sleep(400);
    return true;
}

bool LaunchAndInject(const std::wstring& dllPath, const std::wstring& exePath, bool interactive) {
    std::wstring fullPath;
    const auto validation = rr::loader::ValidateDll(dllPath, fullPath);
    if (!validation.success) {
        PrintBadge("ERR", CRed(), "%s failed (Win32=%lu)", validation.stage.c_str(), validation.lastError);
        return false;
    }
    if (!FileExistsW(exePath)) {
        PrintBadge("ERR", CRed(), "Game executable not found: %s", WideToUtf8(exePath).c_str());
        return false;
    }
    if (!FileExistsW(dllPath)) {
        PrintBadge("ERR", CRed(), "DLL not found: %s", WideToUtf8(dllPath).c_str());
        return false;
    }

    if (interactive) {
        auto runningGame = FindProcessesByName(kGameExeName);
        auto runningEac = FindProcessesByName(kProtectedLauncherName);
        if (!runningGame.empty() || !runningEac.empty()) {
            if (!TerminateRunningGameIfUserConfirms(runningGame, runningEac)) {
                return false;
            }
        }
    }

    if (FindProcessesByName(L"steam.exe").empty()) {
        PrintBadge("WARN", CYellow(), "steam.exe is not running — sign-in error E-0405 may occur if Steam is closed.");
    }

    SetEnvironmentVariableW(L"SteamAppId", kSteamAppId);
    SetEnvironmentVariableW(L"SteamGameId", kSteamAppId);

    std::wstring workDir = GetDirectoryOf(exePath);
    std::wstring cmdLine = L"\"" + exePath + L"\"";

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};

    PrintBadge("STEP", CCyan(), "Starting ROB RUN.exe directly (SteamAppId=%s)...", WideToUtf8(kSteamAppId).c_str());
    if (!CreateProcessW(exePath.c_str(), &cmdLine[0], nullptr, nullptr, FALSE,
                        CREATE_NEW_PROCESS_GROUP, nullptr, workDir.c_str(), &si, &pi)) {
        PrintBadge("ERR", CRed(), "CreateProcessW failed (GetLastError=%lu)", GetLastError());
        return false;
    }

    PrintBadge("INFO", CTeal(), "Spawned ROB RUN.exe (PID %lu). Waiting for IL2CPP initialization...", pi.dwProcessId);
    DWORD exitCode = 0;
    ModuleWaitResult waitRes = WaitForRemoteModule(pi.dwProcessId, pi.hProcess, kGameAssemblyName, 20000, &exitCode);

    if (waitRes == ModuleWaitResult::ProcessExited) {
        PrintBadge("ERR", CRed(), "ROB RUN.exe exited early (exit code 0x%lX).", exitCode);
        PrintBadge("TIP", CYellow(), "Make sure the Steam desktop client is open and signed in before running Mode [1].");
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        return false;
    }
    if (waitRes == ModuleWaitResult::TimedOut || waitRes == ModuleWaitResult::AccessDenied) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        PrintBadge("ERR", CRed(), "GameAssembly.dll is not accessible and ready; no DLL was loaded.");
        return false;
    } else {
        PrintBadge("OK", CGreen(), "GameAssembly.dll detected. Letting Unity finish early frame setup...");
        Sleep(350);
    }

    InjectOutcome res = InjectByPid(pi.dwProcessId, fullPath);
    if (!res.success) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        PrintBadge("ERR", CRed(), "%s failed (GetLastError=%lu)", res.stage.c_str(), res.lastError);
        if (res.lastError == ERROR_ACCESS_DENIED) {
            PrintAccessDeniedDiagnosis(pi.dwProcessId, res);
        }
        return false;
    }

    // Verify process remains alive and wait briefly for Unity window creation
    bool exitedRightAfter = false;
    bool winReady = false;
    for (int i = 0; i < 30; ++i) {
        DWORD postCode = STILL_ACTIVE;
        if (GetExitCodeProcess(pi.hProcess, &postCode) && postCode != STILL_ACTIVE) {
            exitCode = postCode;
            exitedRightAfter = true;
            break;
        }
        if (HasVisibleWindowForPid(pi.dwProcessId)) {
            winReady = true;
            break;
        }
        Sleep(120);
    }

    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    if (exitedRightAfter) {
        PrintBadge("ERR", CRed(), "ROB RUN.exe closed right after attach (exit code 0x%lX).", exitCode);
        return false;
    }

    PrintSuccessBanner(pi.dwProcessId);
    if (winReady) {
        PrintBadge("OK", CGreen(), "ROB RUN window is open! Press INSERT or F4 in-game to toggle menu.");
    } else {
        PrintBadge("INFO", CTeal(), "ROB RUN.exe is running (PID %lu); window is finishing startup.", pi.dwProcessId);
    }
    return true;
}

enum class ProtectedGameWait {
    Found,
    LauncherExited,
    TimedOut
};

ProtectedGameWait WaitForProtectedGame(HANDLE launcherProcess, DWORD timeoutMs, DWORD& gamePid) {
    const DWORD start = GetTickCount();
    const char* spinner = "|/-\\";
    unsigned tick = 0;

    while (GetTickCount() - start < timeoutMs) {
        DWORD launcherExit = STILL_ACTIVE;
        if (launcherProcess && GetExitCodeProcess(launcherProcess, &launcherExit) &&
            launcherExit != STILL_ACTIVE) {
            if (g_ansiEnabled) std::printf("\r\x1b[K");
            return ProtectedGameWait::LauncherExited;
        }

        auto running = FindProcessesByName(kGameExeName);
        if (!running.empty()) {
            gamePid = running.front();
            if (g_ansiEnabled) std::printf("\r\x1b[K");
            return ProtectedGameWait::Found;
        }

        const double elapsed = static_cast<double>(GetTickCount() - start) / 1000.0;
        std::printf("\r%s[%c]%s Waiting for protected ROB RUN.exe from start_protected_game.exe... %.1fs",
                    CCyan(), spinner[tick & 3], CReset(), elapsed);
        std::fflush(stdout);
        ++tick;
        Sleep(25);
    }

    if (g_ansiEnabled) std::printf("\r\x1b[K");
    return ProtectedGameWait::TimedOut;
}

std::wstring ResolvePlayerLogPath() {
    wchar_t profile[MAX_PATH * 2]{};
    const DWORD capacity = static_cast<DWORD>(sizeof(profile) / sizeof(profile[0]));
    const DWORD length = GetEnvironmentVariableW(L"USERPROFILE", profile, capacity);
    if (length == 0 || length >= capacity) return {};
    return std::wstring(profile) + kPlayerLogRelPath;
}

ULONGLONG FileTimeToU64(const FILETIME& ft) {
    return (static_cast<ULONGLONG>(ft.dwHighDateTime) << 32) | ft.dwLowDateTime;
}

bool ReadFileBounded(const std::wstring& path, std::string& out) {
    out.clear();
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ,
                              FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                              nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{};
    if (!GetFileSizeEx(file, &size) || size.QuadPart <= 0 || size.QuadPart > 8LL * 1024 * 1024) {
        CloseHandle(file);
        return false;
    }
    out.resize(static_cast<size_t>(size.QuadPart));
    DWORD read = 0;
    const BOOL ok = ReadFile(file, &out[0], static_cast<DWORD>(out.size()), &read, nullptr);
    CloseHandle(file);
    if (!ok) {
        out.clear();
        return false;
    }
    out.resize(read);
    return true;
}

std::string LogLineContaining(const std::string& text, const char* needle) {
    const size_t pos = text.find(needle);
    if (pos == std::string::npos) return {};
    size_t start = text.rfind('\n', pos);
    start = (start == std::string::npos) ? 0 : start + 1;
    size_t end = text.find('\n', pos);
    if (end == std::string::npos) end = text.size();
    std::string line = text.substr(start, end - start);
    while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t')) line.pop_back();
    return line;
}

enum class EacSessionWait {
    Ready,
    Failed,
    Exited,
    TimedOut
};

EacSessionWait WaitForEacUserModeSession(const std::wstring& logPath, const FILETIME& launchTime,
                                          DWORD gamePid, DWORD timeoutMs, std::string& outLine) {
    outLine.clear();
    if (logPath.empty()) return EacSessionWait::TimedOut;
    const ULONGLONG launchU64 = FileTimeToU64(launchTime);
    const DWORD start = GetTickCount();
    const char* spinner = "|/-\\";
    unsigned tick = 0;
    while (GetTickCount() - start < timeoutMs) {
        WIN32_FILE_ATTRIBUTE_DATA attr{};
        if (GetFileAttributesExW(logPath.c_str(), GetFileExInfoStandard, &attr)) {
            const ULONGLONG writeU64 = FileTimeToU64(attr.ftLastWriteTime);
            // Player.log is truncated on launch; ignore a stale file from an earlier run.
            if (writeU64 + 20000000ULL >= launchU64) {
                std::string text;
                if (ReadFileBounded(logPath, text)) {
                    const std::string configLine = LogLineContaining(text, "[EOS] AntiCheat system config");
                    const std::string connectedLine = LogLineContaining(text, "[EOS] AntiCheat interface successfully connected");
                    if (!configLine.empty() || !connectedLine.empty()) {
                        outLine = !configLine.empty() ? configLine : connectedLine;
                        if (g_ansiEnabled) std::printf("\r\x1b[K");
                        return EacSessionWait::Ready;
                    }
                    static const char* const kFailureTokens[] = {
                        "E-0501", "E-0502", "E-0503", "E-0403", "FailStart"
                    };
                    for (const char* token : kFailureTokens) {
                        const std::string line = LogLineContaining(text, token);
                        if (!line.empty()) {
                            outLine = line;
                            if (g_ansiEnabled) std::printf("\r\x1b[K");
                            return EacSessionWait::Failed;
                        }
                    }
                }
            }
        }
        const auto alive = FindProcessesByName(kGameExeName);
        if (std::find(alive.begin(), alive.end(), gamePid) == alive.end()) {
            if (g_ansiEnabled) std::printf("\r\x1b[K");
            return EacSessionWait::Exited;
        }
        const double elapsed = static_cast<double>(GetTickCount() - start) / 1000.0;
        std::printf("\r%s[%c]%s Waiting for EAC user-mode handshake (PID %lu, Player.log)... %.1fs",
                    CCyan(), spinner[tick & 3], CReset(), gamePid, elapsed);
        std::fflush(stdout);
        ++tick;
        Sleep(150);
    }
    if (g_ansiEnabled) std::printf("\r\x1b[K");
    return EacSessionWait::TimedOut;
}

bool IsEacServiceStopped() {
    SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
    if (!scm) return false;
    SC_HANDLE svc = OpenServiceW(scm, kEacServiceName, SERVICE_QUERY_STATUS);
    if (!svc) {
        const DWORD err = GetLastError();
        CloseServiceHandle(scm);
        return err == ERROR_SERVICE_DOES_NOT_EXIST;
    }
    SERVICE_STATUS status{};
    const bool ok = QueryServiceStatus(svc, &status) != FALSE;
    CloseServiceHandle(svc);
    CloseServiceHandle(scm);
    return ok && status.dwCurrentState == SERVICE_STOPPED;
}

bool StopEacService(DWORD* outError = nullptr) {
    if (outError) *outError = ERROR_SUCCESS;
    SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
    if (!scm) {
        const DWORD err = GetLastError();
        if (outError) *outError = err;
        return false;
    }
    SC_HANDLE svc = OpenServiceW(scm, kEacServiceName, SERVICE_STOP | SERVICE_QUERY_STATUS);
    if (!svc) {
        const DWORD err = GetLastError();
        CloseServiceHandle(scm);
        if (outError) *outError = err;
        return err == ERROR_SERVICE_DOES_NOT_EXIST;
    }
    SERVICE_STATUS status{};
    const BOOL ctrl = ControlService(svc, SERVICE_CONTROL_STOP, &status);
    const DWORD ctrlErr = ctrl ? ERROR_SUCCESS : GetLastError();
    const DWORD start = GetTickCount();
    bool stopped = false;
    while (GetTickCount() - start < 5000) {
        if (QueryServiceStatus(svc, &status) && status.dwCurrentState == SERVICE_STOPPED) {
            stopped = true;
            break;
        }
        Sleep(100);
    }
    CloseServiceHandle(svc);
    CloseServiceHandle(scm);
    if (!stopped) {
        if (outError) {
            *outError = (ctrlErr != ERROR_SUCCESS && ctrlErr != ERROR_SERVICE_NOT_ACTIVE) ? ctrlErr : ERROR_TIMEOUT;
        }
        return false;
    }
    return true;
}

bool MoveLegacyEmulatorFilesAside(const std::wstring& gameDir) {
    SYSTEMTIME st{};
    GetLocalTime(&st);
    wchar_t stamp[32]{};
    swprintf_s(stamp, L"%04u%02u%02u-%02u%02u%02u",
               static_cast<unsigned>(st.wYear), static_cast<unsigned>(st.wMonth),
               static_cast<unsigned>(st.wDay), static_cast<unsigned>(st.wHour),
               static_cast<unsigned>(st.wMinute), static_cast<unsigned>(st.wSecond));
    bool clean = true;
    for (const wchar_t* name : { L"version.dll", L"emu_config.ini" }) {
        const std::wstring src = gameDir + L"\\" + name;
        if (!FileExistsW(src)) continue;
        const std::wstring dst = src + L".eac-emu-bak-" + stamp;
        if (MoveFileExW(src.c_str(), dst.c_str(), MOVEFILE_REPLACE_EXISTING)) {
            PrintBadge("INFO", CTeal(), "Moved legacy emulator file out of the way: %s", WideToUtf8(name).c_str());
        } else {
            PrintBadge("ERR", CRed(), "Could not move %s out of the game folder (Win32=%lu); it must not load beside the real EAC client.",
                       WideToUtf8(name).c_str(), GetLastError());
            clean = false;
        }
    }
    return clean;
}

bool LaunchProtectedAndInject(const std::wstring& dllPath, const std::wstring& exePath,
                               const std::wstring& launcherPath, bool interactive) {
    std::wstring fullPath;
    const auto validation = rr::loader::ValidateDll(dllPath, fullPath);
    if (!validation.success) {
        PrintBadge("ERR", CRed(), "%s failed (Win32=%lu)", validation.stage.c_str(), validation.lastError);
        return false;
    }
    if (!FileExistsW(exePath)) {
        PrintBadge("ERR", CRed(), "Game executable not found: %s", WideToUtf8(exePath).c_str());
        return false;
    }
    if (!FileExistsW(launcherPath)) {
        PrintBadge("ERR", CRed(), "start_protected_game.exe not found: %s", WideToUtf8(launcherPath).c_str());
        PrintBadge("TIP", CYellow(), "Pass --launcher <path> if the EAC bootstrapper lives elsewhere.");
        return false;
    }

    wchar_t modulePath[MAX_PATH]{};
    std::wstring mapperPath;
    if (GetModuleFileNameW(nullptr, modulePath, MAX_PATH)) {
        const std::wstring parsed = GetDirectoryOf(modulePath);
        const std::wstring candidate = parsed + L"\\rr_mapper.dll";
        if (FileExistsW(candidate)) mapperPath = candidate;
    }
    if (mapperPath.empty()) {
        PrintBadge("ERR", CRed(), "rr_mapper.dll is missing beside loader; refusing LoadLibrary fallback in protected mode.");
        return false;
    }

    if (interactive) {
        auto runningGame = FindProcessesByName(kGameExeName);
        auto runningEac = FindProcessesByName(kProtectedLauncherName);
        if (!runningGame.empty() || !runningEac.empty()) {
            if (!TerminateRunningGameIfUserConfirms(runningGame, runningEac)) return false;
        }
    }

    if (FindProcessesByName(L"steam.exe").empty()) {
        PrintBadge("WARN", CYellow(), "steam.exe is not running -- E-0405 sign-in errors are likely.");
    }

    // Resolve the DXGI vtable offsets now, before EAC is loaded. The probe
    // window and its D3D11 device are short-lived loader-local artifacts; doing
    // this after start_protected_game would put them inside the EAC session.
    if (rr::kernel::PrimeDxgiProbe())
        PrintBadge("STEP", CCyan(), "DXGI vtable probe cached before launch.");

    // Map the kernel transport here, after every validation/confirmation has
    // passed but BEFORE the protected launcher starts: kd2's BYOVD driver load
    // is blocked once the EAC session is live.
    if (!g_skipBootstrap) BootstrapKernelDriver();

    SetEnvironmentVariableW(L"SteamAppId", kSteamAppId);
    SetEnvironmentVariableW(L"SteamGameId", kSteamAppId);

    const std::wstring workDir = GetDirectoryOf(exePath);
    std::wstring cmdLine = L"\"" + launcherPath + L"\" \"" + exePath + L"\"";

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};

    PrintBadge("STEP", CCyan(), "Starting %s with protected launcher (SteamAppId=%s)...",
               WideToUtf8(kProtectedLauncherName).c_str(), WideToUtf8(kSteamAppId).c_str());
    if (!CreateProcessW(launcherPath.c_str(), &cmdLine[0], nullptr, nullptr, FALSE,
                        CREATE_NEW_PROCESS_GROUP, nullptr, workDir.c_str(), &si, &pi)) {
        PrintBadge("ERR", CRed(), "CreateProcessW(start_protected_game.exe) failed (GetLastError=%lu)", GetLastError());
        ClearProtectedModeRegistry();
        return false;
    }

    DWORD gamePid = 0;
    const ProtectedGameWait launched = WaitForProtectedGame(pi.hProcess, 30000, gamePid);
    if (launched != ProtectedGameWait::Found) {
        DWORD exitCode = STILL_ACTIVE;
        if (launched == ProtectedGameWait::LauncherExited) {
            GetExitCodeProcess(pi.hProcess, &exitCode);
            PrintBadge("ERR", CRed(), "start_protected_game.exe exited (0x%lX) before ROB RUN.exe appeared.", exitCode);
            PrintBadge("TIP", CYellow(), "Run fix_eac.bat, then retry. The payload was not injected.");
        } else {
            PrintBadge("ERR", CRed(), "No ROB RUN.exe appeared within 30 seconds; no DLL was loaded.");
        }
        ClearProtectedModeRegistry();
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        return false;
    }

    PrintBadge("OK", CGreen(), "Protected ROB RUN.exe detected (PID %lu); EAC launcher active.", gamePid);

    // EOS is fully live by the time the window exists. The delivery below is
    // a Present vtable patch, not an early-bird load, so there is no race to
    // win: wait for the game to be rendering, then attach.
    PrintBadge("STEP", CCyan(), "Waiting for the game window before attaching...");
    const DWORD windowWaitStart = GetTickCount();
    while (GetTickCount() - windowWaitStart < 90000) {
        DWORD exitCode = STILL_ACTIVE;
        if (GetExitCodeProcess(pi.hProcess, &exitCode) && exitCode != STILL_ACTIVE) break;
        if (HasVisibleWindowForPid(gamePid)) break;
        Sleep(250);
    }
    Sleep(3000);

    InjectOutcome res{};
    {
        PrintBadge("STEP", CCyan(), "Patching Present vtable (threadless manual map).");
        rr::kernel::InjectOutcome kernel = rr::kernel::VtableInject(gamePid, mapperPath, fullPath);
        // Close our handle so the game runs cleanly while keeping WmPort resident until reboot.
        rr::kernel::CloseDevice();
        if (kernel.success) {
            PrintBadge("OK", CGreen(), "Present vtable delivery committed (stub 0x%llX).",
                       static_cast<unsigned long long>(kernel.remoteBase));
            res = {true, ERROR_SUCCESS, kernel.stage, false};
        } else {
            PrintBadge("WARN", CYellow(), "Vtable delivery failed (%s, GetLastError=%lu).",
                       kernel.stage.c_str(), kernel.lastError);
            res = {kernel.success, kernel.lastError, kernel.stage, false};
        }
        RemoveProtectedMarkers(gamePid, fullPath);
        ClearProtectedModeRegistry();
    }
    if (!res.success) {
        PrintBadge("ERR", CRed(), "%s failed (GetLastError=%lu)", res.stage.c_str(), res.lastError);
        if (res.lastError == ERROR_ACCESS_DENIED) PrintAccessDeniedDiagnosis(gamePid, res);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        return false;
    }

    bool exitedAfterAttach = false;
    for (unsigned i = 0; i < 30; ++i) {
        DWORD postCode = STILL_ACTIVE;
        if (GetExitCodeProcess(pi.hProcess, &postCode) && postCode != STILL_ACTIVE) {
            PrintBadge("ERR", CRed(), "EAC launcher exited right after attach (0x%lX).", postCode);
            exitedAfterAttach = true;
            break;
        }
        if (HasVisibleWindowForPid(gamePid)) break;
        Sleep(120);
    }

    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    if (exitedAfterAttach) {
        ClearProtectedModeRegistry();
        return false;
    }

    PrintSuccessBanner(gamePid, res.alreadyLoaded);
    if (!FindProcessesByName(kProtectedLauncherName).empty()) {
        PrintBadge("OK", CGreen(), "EAC session active; protected-mode hooks in effect (no HasAntiCheat clearing).");
    } else {
        PrintBadge("WARN", CYellow(), "EAC launcher is no longer running -- session attestation may be lost.");
    }
    PrintBadge("INFO", CTeal(), "Press INSERT or F4 in-game to toggle menu.");
    return true;
}

// Emulator mode: launch through start_protected_game.exe so the real EAC
// user-mode client performs the backend handshake, then stop EasyAntiCheat_EOS
// and terminate the bootstrapper the moment the session is initialised in
// Player.log. The game keeps the authenticated session; the kernel transport
// (WmPort, mapped before launch) delivers the DLL while the user-mode EAC
// service is down. The EAC kernel driver stays in Stop Pending until the game
// exits, so the DLL must go in through the kernel mapper, not usermode writes.
bool LaunchEmulatorAndInject(const std::wstring& dllPath, const std::wstring& exePath,
                             const std::wstring& launcherPath, bool interactive) {
    std::wstring fullPath;
    const auto validation = rr::loader::ValidateDll(dllPath, fullPath);
    if (!validation.success) {
        PrintBadge("ERR", CRed(), "%s failed (Win32=%lu)", validation.stage.c_str(), validation.lastError);
        return false;
    }
    if (!FileExistsW(exePath)) {
        PrintBadge("ERR", CRed(), "Game executable not found: %s", WideToUtf8(exePath).c_str());
        return false;
    }
    if (!FileExistsW(launcherPath)) {
        PrintBadge("ERR", CRed(), "start_protected_game.exe not found: %s", WideToUtf8(launcherPath).c_str());
        PrintBadge("TIP", CYellow(), "Pass --launcher <path> if the EAC bootstrapper lives elsewhere.");
        return false;
    }

    wchar_t modulePath[MAX_PATH]{};
    std::wstring mapperPath;
    if (GetModuleFileNameW(nullptr, modulePath, MAX_PATH)) {
        const std::wstring parsed = GetDirectoryOf(modulePath);
        const std::wstring candidate = parsed + L"\\rr_mapper.dll";
        if (FileExistsW(candidate)) mapperPath = candidate;
    }
    if (mapperPath.empty()) {
        PrintBadge("ERR", CRed(), "rr_mapper.dll is missing beside loader; refusing LoadLibrary fallback in emulator mode.");
        return false;
    }

    if (interactive) {
        auto runningGame = FindProcessesByName(kGameExeName);
        auto runningEac = FindProcessesByName(kProtectedLauncherName);
        if (!runningGame.empty() || !runningEac.empty()) {
            if (!TerminateRunningGameIfUserConfirms(runningGame, runningEac)) return false;
        }
    }

    if (FindProcessesByName(L"steam.exe").empty()) {
        PrintBadge("WARN", CYellow(), "steam.exe is not running -- E-0405 sign-in errors are likely.");
    }

    const std::wstring workDir = GetDirectoryOf(exePath);
    if (!MoveLegacyEmulatorFilesAside(workDir)) {
        PrintBadge("ERR", CRed(), "A legacy fake-responder file is still in the game folder; aborting before launch.");
        return false;
    }

    // Drop a stale EAC service left by a crashed session before the bootstrapper starts.
    DWORD svcError = ERROR_SUCCESS;
    (void)StopEacService(&svcError);

    // Same ordering as protected mode: DXGI probe + kernel transport are set up
    // before start_protected_game.exe so kd2's BYOVD load never races the EAC session.
    if (rr::kernel::PrimeDxgiProbe())
        PrintBadge("STEP", CCyan(), "DXGI vtable probe cached before launch.");
    if (!g_skipBootstrap) BootstrapKernelDriver();

    SetEnvironmentVariableW(L"SteamAppId", kSteamAppId);
    SetEnvironmentVariableW(L"SteamGameId", kSteamAppId);

    const std::wstring playerLog = ResolvePlayerLogPath();
    FILETIME launchTime{};
    GetSystemTimeAsFileTime(&launchTime);

    std::wstring cmdLine = L"\"" + launcherPath + L"\" \"" + exePath + L"\"";
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};

    PrintBadge("STEP", CCyan(), "Starting %s (emulator mode: real EAC user-mode handshake, then EAC service stopped)...",
               WideToUtf8(kProtectedLauncherName).c_str());
    if (!CreateProcessW(launcherPath.c_str(), &cmdLine[0], nullptr, nullptr, FALSE,
                        CREATE_NEW_PROCESS_GROUP, nullptr, workDir.c_str(), &si, &pi)) {
        PrintBadge("ERR", CRed(), "CreateProcessW(start_protected_game.exe) failed (GetLastError=%lu)", GetLastError());
        ClearProtectedModeRegistry();
        return false;
    }

    DWORD gamePid = 0;
    const ProtectedGameWait launched = WaitForProtectedGame(pi.hProcess, 30000, gamePid);
    if (launched != ProtectedGameWait::Found) {
        DWORD exitCode = STILL_ACTIVE;
        if (launched == ProtectedGameWait::LauncherExited) {
            GetExitCodeProcess(pi.hProcess, &exitCode);
            PrintBadge("ERR", CRed(), "start_protected_game.exe exited (0x%lX) before ROB RUN.exe appeared.", exitCode);
            PrintBadge("TIP", CYellow(), "Run fix_eac.bat, then retry. The payload was not injected.");
        } else {
            PrintBadge("ERR", CRed(), "No ROB RUN.exe appeared within 30 seconds; no DLL was loaded.");
        }
        ClearProtectedModeRegistry();
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        return false;
    }

    PrintBadge("OK", CGreen(), "Protected ROB RUN.exe detected (PID %lu); waiting for real EAC user-mode handshake...", gamePid);

    std::string sessionLine;
    const EacSessionWait session = WaitForEacUserModeSession(playerLog, launchTime, gamePid, 60000, sessionLine);
    if (session != EacSessionWait::Ready) {
        if (session == EacSessionWait::Failed) {
            PrintBadge("ERR", CRed(), "EAC user-mode session failed: %s", sessionLine.c_str());
        } else if (session == EacSessionWait::Exited) {
            PrintBadge("ERR", CRed(), "ROB RUN.exe exited before the EAC user-mode session was ready.");
        } else {
            PrintBadge("ERR", CRed(), "Timed out waiting for the EAC user-mode session in Player.log.");
        }
        PrintBadge("TIP", CYellow(), "No EAC service stop or DLL injection was performed.");
        if (pi.hProcess) {
            DWORD bootCode = STILL_ACTIVE;
            if (GetExitCodeProcess(pi.hProcess, &bootCode) && bootCode == STILL_ACTIVE) {
                TerminateProcess(pi.hProcess, 0);
                WaitForSingleObject(pi.hProcess, 2000);
            }
        }
        ClearProtectedModeRegistry();
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        return false;
    }
    if (!sessionLine.empty()) {
        PrintBadge("OK", CGreen(), "%s", sessionLine.c_str());
    }

    // The real user-mode client has completed the handshake. Drop the EAC
    // service and the bootstrapper now; the game keeps the authenticated session.
    PrintBadge("STEP", CCyan(), "Stopping EasyAntiCheat_EOS service (emulator mode)...");
    DWORD stopErr = ERROR_SUCCESS;
    if (StopEacService(&stopErr)) {
        PrintBadge("OK", CGreen(), "EasyAntiCheat_EOS STOPPED.");
    } else {
        PrintBadge("WARN", CYellow(), "EasyAntiCheat_EOS did not report STOPPED (Win32=%lu); continuing.", stopErr);
    }

    if (pi.hProcess) {
        DWORD bootCode = STILL_ACTIVE;
        if (GetExitCodeProcess(pi.hProcess, &bootCode) && bootCode == STILL_ACTIVE) {
            TerminateProcess(pi.hProcess, 0);
            WaitForSingleObject(pi.hProcess, 2000);
        }
    }
    for (DWORD launcherPid : FindProcessesByName(kProtectedLauncherName)) {
        HANDLE hLauncher = OpenProcess(PROCESS_TERMINATE, FALSE, launcherPid);
        if (hLauncher) {
            TerminateProcess(hLauncher, 0);
            WaitForSingleObject(hLauncher, 2000);
            CloseHandle(hLauncher);
        }
    }

    // The bootstrapper is intentionally gone in emulator mode, so watch the
    // game process itself while waiting for the window to become visible.
    PrintBadge("STEP", CCyan(), "Waiting for the game window before attaching...");
    HANDLE gameHandle = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, gamePid);
    bool gameExited = false;
    const DWORD windowWaitStart = GetTickCount();
    while (GetTickCount() - windowWaitStart < 90000) {
        if (gameHandle) {
            DWORD exitCode = STILL_ACTIVE;
            if (GetExitCodeProcess(gameHandle, &exitCode) && exitCode != STILL_ACTIVE) {
                gameExited = true;
                break;
            }
        } else {
            const auto alive = FindProcessesByName(kGameExeName);
            if (std::find(alive.begin(), alive.end(), gamePid) == alive.end()) {
                gameExited = true;
                break;
            }
        }
        if (HasVisibleWindowForPid(gamePid)) break;
        Sleep(250);
    }
    if (gameExited) {
        PrintBadge("ERR", CRed(), "ROB RUN.exe exited after the EAC service stop; no DLL was injected.");
        if (gameHandle) CloseHandle(gameHandle);
        ClearProtectedModeRegistry();
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        return false;
    }
    Sleep(3000);

    InjectOutcome res{};
    {
        PrintBadge("STEP", CCyan(), "Patching Present vtable (threadless manual map).");
        rr::kernel::InjectOutcome kernel = rr::kernel::VtableInject(gamePid, mapperPath, fullPath);
        // Close our handle so the game runs cleanly while keeping WmPort resident until reboot.
        rr::kernel::CloseDevice();
        if (kernel.success) {
            PrintBadge("OK", CGreen(), "Present vtable delivery committed (stub 0x%llX).",
                       static_cast<unsigned long long>(kernel.remoteBase));
            res = {true, ERROR_SUCCESS, kernel.stage, false};
        } else {
            PrintBadge("WARN", CYellow(), "Vtable delivery failed (%s, GetLastError=%lu).",
                       kernel.stage.c_str(), kernel.lastError);
            res = {kernel.success, kernel.lastError, kernel.stage, false};
        }
        RemoveProtectedMarkers(gamePid, fullPath);
        ClearProtectedModeRegistry();
    }
    if (!res.success) {
        PrintBadge("ERR", CRed(), "%s failed (GetLastError=%lu)", res.stage.c_str(), res.lastError);
        if (res.lastError == ERROR_ACCESS_DENIED) PrintAccessDeniedDiagnosis(gamePid, res);
        if (gameHandle) CloseHandle(gameHandle);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        return false;
    }

    bool exitedAfterAttach = false;
    for (unsigned i = 0; i < 30; ++i) {
        if (gameHandle) {
            DWORD postCode = STILL_ACTIVE;
            if (GetExitCodeProcess(gameHandle, &postCode) && postCode != STILL_ACTIVE) {
                PrintBadge("ERR", CRed(), "ROB RUN.exe exited right after attach (0x%lX).", postCode);
                exitedAfterAttach = true;
                break;
            }
        }
        if (HasVisibleWindowForPid(gamePid)) break;
        Sleep(120);
    }
    if (gameHandle) CloseHandle(gameHandle);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    if (exitedAfterAttach) {
        ClearProtectedModeRegistry();
        return false;
    }

    PrintSuccessBanner(gamePid, res.alreadyLoaded);
    const auto leftoverLaunchers = FindProcessesByName(kProtectedLauncherName);
    if (leftoverLaunchers.empty() && IsEacServiceStopped()) {
        PrintBadge("OK", CGreen(), "Emulator mode active: EasyAntiCheat_EOS STOPPED, start_protected_game.exe gone, game session kept alive.");
    } else {
        PrintBadge("WARN", CYellow(), "Emulator mode only partially active: EAC launcher/service still present.");
    }
    PrintBadge("INFO", CTeal(), "Press INSERT or F4 in-game to toggle menu.");
    return true;
}

bool WaitForAndInject(const std::wstring& dllPath, const std::wstring& /*exePath*/, bool interactive) {
    std::wstring fullPath;
    const auto validation = rr::loader::ValidateDll(dllPath, fullPath);
    if (!validation.success) {
        PrintBadge("ERR", CRed(), "%s failed (Win32=%lu)", validation.stage.c_str(), validation.lastError);
        return false;
    }
    auto existing = FindProcessesByName(kGameExeName);
    auto eac = FindProcessesByName(kProtectedLauncherName);

    DWORD targetPid = existing.empty() ? 0 : existing.front();
    if (targetPid == 0) {
        PrintBadge("WAIT", CCyan(), "Waiting for ROB RUN.exe (press Q or Esc to cancel)...");
        const char* spinner = "|/-\\";
        int tick = 0;
        while (targetPid == 0) {
            if (_kbhit()) {
                int ch = _getch();
                if (ch == 'q' || ch == 'Q' || ch == 27) {
                    std::printf("\n");
                    PrintBadge("INFO", CMuted(), "Wait cancelled.");
                    return false;
                }
            }
            existing = FindProcessesByName(kGameExeName);
            if (!existing.empty()) {
                targetPid = existing.front();
                if (g_ansiEnabled) std::printf("\r\x1b[K");
                break;
            }
            bool eacUp = !FindProcessesByName(kProtectedLauncherName).empty();
            std::printf("\r%s[%c]%s Listening for ROB RUN.exe%s...",
                        CCyan(), spinner[tick & 3], CReset(),
                        eacUp ? " (start_protected_game.exe detected)" : "");
            std::fflush(stdout);
            ++tick;
            Sleep(200);
        }
    }

    eac = FindProcessesByName(kProtectedLauncherName);
    PrintBadge("INFO", CTeal(), "Detected ROB RUN.exe (PID %lu)%s",
               targetPid, eac.empty() ? "" : " with start_protected_game.exe active");

    ModuleWaitResult waitRes = WaitForRemoteModule(targetPid, nullptr, kGameAssemblyName, 20000);
    if (waitRes == ModuleWaitResult::ProcessExited) {
        PrintBadge("ERR", CRed(), "Target PID %lu closed before GameAssembly.dll loaded.", targetPid);
        return false;
    }

    if (waitRes == ModuleWaitResult::TimedOut) {
        PrintBadge("ERR", CRed(), "GameAssembly.dll was not ready within 20 seconds; no DLL was loaded.");
        return false;
    }
    if (waitRes == ModuleWaitResult::AccessDenied) {
        PrintAccessDeniedDiagnosis(targetPid, {false, ERROR_ACCESS_DENIED, "Inspect GameAssembly.dll"});
        return false;
    }

    const bool protectedActive = !eac.empty();
    if (protectedActive) MarkProtectedLaunch(targetPid, fullPath);
    InjectOutcome res = InjectByPid(targetPid, fullPath);
    if (protectedActive) RemoveProtectedMarkers(targetPid, fullPath);
    if (res.success) {
        PrintSuccessBanner(targetPid, res.alreadyLoaded);
        return true;
    }

    if (res.lastError == ERROR_ACCESS_DENIED) {
        PrintAccessDeniedDiagnosis(targetPid, res);
        if (interactive) {
            std::printf("\n  Press %s[L]%s for normal Steam startup (--steam), or %s[Enter]%s to return: ",
                        CGreen(), CReset(), CMuted(), CReset());
            std::fflush(stdout);
            char choice[32] = {};
            if (std::fgets(choice, sizeof(choice), stdin) && (choice[0] == 'l' || choice[0] == 'L')) {
                return LaunchThroughSteam();
            }
        }
    } else {
        PrintBadge("ERR", CRed(), "%s failed (GetLastError=%lu)", res.stage.c_str(), res.lastError);
    }
    return false;
}

bool LaunchSteamAndAttach(const std::wstring& dllPath, const std::wstring& exePath, bool interactive) {
    std::wstring fullPath;
    const auto validation = rr::loader::ValidateDll(dllPath, fullPath);
    if (!validation.success) {
        PrintBadge("ERR", CRed(), "%s failed (Win32=%lu)", validation.stage.c_str(), validation.lastError);
        return false;
    }
    return LaunchThroughSteam() && WaitForAndInject(fullPath, exePath, interactive);
}

void DrawDashboardBanner(const std::wstring& dllPath, const std::wstring& exePath,
                         const std::vector<DWORD>& pids, const std::vector<DWORD>& eacPids) {
    std::string dllShort = WideToUtf8(dllPath);
    std::string exeShort = WideToUtf8(exePath);
    bool dllOk = FileExistsW(dllPath);
    bool exeOk = FileExistsW(exePath);

    if (g_ansiEnabled) {
        std::printf("\n");
        std::printf("  %s╭──────────────────────────────────────────────────────────────────────────────╮%s\n", CCyan(), CReset());
        std::printf("  %s│%s  %sROB RUN%s %sINTERNAL LOADER%s  %s•  x64 Runtime Utility%s                             %s│%s\n",
                    CCyan(), CReset(), CBold(), CWhite(), CTeal(), CReset(), CMuted(), CReset(), CCyan(), CReset());
        std::printf("  %s╰──────────────────────────────────────────────────────────────────────────────╯%s\n", CCyan(), CReset());
        std::printf("\n");

        if (pids.empty()) {
            std::printf("  %s●%s Game State : %sNot running%s\n", CMuted(), CReset(), CMuted(), CReset());
        } else if (!eacPids.empty()) {
            std::printf("  %s●%s Game State : %sRunning (PID %lu)%s  %s[PROTECTED / EAC ACTIVE]%s\n",
                        CYellow(), CReset(), CWhite(), pids.front(), CReset(), CRed(), CReset());
        } else {
            std::printf("  %s●%s Game State : %sRunning (PID %lu)%s  %s[RUNNING]%s\n",
                        CGreen(), CReset(), CWhite(), pids.front(), CReset(), CGreen(), CReset());
        }

        std::printf("  %s●%s Payload    : %s%s%s %s(%s)%s\n",
                    dllOk ? CGreen() : CRed(), CReset(), CWhite(), dllShort.c_str(), CReset(),
                    dllOk ? CGreen() : CRed(), dllOk ? "ready" : "missing", CReset());
        std::printf("  %s●%s Game Binary: %s%s%s %s(%s)%s\n",
                    exeOk ? CGreen() : CRed(), CReset(), CMuted(), exeShort.c_str(), CReset(),
                    exeOk ? CGreen() : CRed(), exeOk ? "found" : "missing", CReset());
        std::printf("\n");
        std::printf("  %sSelect Action:%s\n", CBold(), CReset());
        std::printf("    %s[1]%s %sLaunch via start_protected_game.exe and inject%s  %s(keeps EAC session)%s\n",
                    CGreen(), CReset(), CWhite(), CReset(), CMuted(), CReset());
        std::printf("    %s[2]%s %sAttach / Wait for a running ROB RUN.exe%s\n",
                    CCyan(), CReset(), CWhite(), CReset());
        std::printf("    %s[3]%s %sLaunch through Steam and attach DLL%s\n",
                    CTeal(), CReset(), CWhite(), CReset());
        std::printf("    %s[4]%s %sLaunch ROB RUN directly and inject%s  %s(legacy; ~60s kick)%s\n",
                    CYellow(), CReset(), CWhite(), CReset(), CMuted(), CReset());
        std::printf("    %s[5]%s %sLaunch via start_protected_game.exe + emulator mode and inject%s  %s(real EAC handshake, EAC service stopped)%s\n",
                    CTeal(), CReset(), CWhite(), CReset(), CMuted(), CReset());
        std::printf("    %s[6]%s %sExit%s\n",
                    CMuted(), CReset(), CMuted(), CReset());
        std::printf("\n");
    } else {
        std::printf("==========================================================================\n");
        std::printf("  RobRunLoader (x64)");
        if (pids.empty()) std::printf(" - ROB RUN.exe is NOT running\n");
        else std::printf(" - ROB RUN.exe running (PID %lu)%s\n", pids.front(), eacPids.empty() ? "" : " [EAC ACTIVE]");
        std::printf("==========================================================================\n");
        std::printf("  DLL : %s (%s)\n", dllShort.c_str(), dllOk ? "ready" : "MISSING");
        std::printf("  EXE : %s (%s)\n\n", exeShort.c_str(), exeOk ? "found" : "MISSING");
        std::printf("  [1] Launch via start_protected_game.exe and inject DLL\n");
        std::printf("  [2] Attach / Wait for a running ROB RUN.exe\n");
        std::printf("  [3] Launch through Steam and attach DLL\n");
        std::printf("  [4] Launch ROB RUN directly and inject DLL (legacy; ~60s kick)\n");
        std::printf("  [5] Launch via start_protected_game.exe + emulator mode and inject DLL\n");
        std::printf("  [6] Exit\n\n");
    }
}

void PrintUsage() {
    std::printf(
        "RobRunLoader (x64)\n"
        "Usage:\n"
        "  RobRunLoader.exe                 Interactive loader UI\n"
        "  RobRunLoader.exe --protected     Launch via start_protected_game.exe and inject DLL\n"
        "  RobRunLoader.exe --emulator      Launch via start_protected_game.exe in emulator mode (real EAC user-mode handshake, then EAC service stopped) and inject DLL\n"
        "  RobRunLoader.exe --launch        Launch ROB RUN directly and attach DLL\n"
        "  RobRunLoader.exe --steam         Launch through Steam without DLL injection\n"
        "  RobRunLoader.exe --launch-and-attach  Launch through Steam, then attach the DLL\n"
        "  RobRunLoader.exe --wait          Wait for ROB RUN.exe and GameAssembly.dll, then attach\n"
        "  RobRunLoader.exe --pid <pid>     Inject into a running PID\n"
        "  RobRunLoader.exe --dll <path>    Override RobRunInternal.dll path\n"
        "  RobRunLoader.exe --exe <path>    Override the ROB RUN.exe path\n"
        "  RobRunLoader.exe --launcher <path>  Override start_protected_game.exe path\n"
        "  RobRunLoader.exe --bootstrap-only Map kernel transport once without launching\n"
        "  RobRunLoader.exe --unload-driver Unload the resident kernel transport driver\n"
        "  RobRunLoader.exe --no-pause      Exit immediately without ENTER prompt\n"
        "  RobRunLoader.exe -h | --help     Show this help\n");
}

void WaitBeforeExitIfNeeded(bool pause) {
    if (!pause || g_noPause) return;
    std::printf("\n%s  Press ENTER to continue...%s", CMuted(), CReset());
    std::fflush(stdout);
    char buf[16] = {};
    std::fgets(buf, sizeof(buf), stdin);
}

// The kernel transport is mapped into memory by kd2.exe and leaves with the
// power. Bring it back here so the loader is still one click after a reboot.
static void BootstrapKernelDriver() {
    PrintBadge("STEP", CCyan(), "Checking kernel transport...");
    const rr::bootstrap::DriverResult result = rr::bootstrap::EnsureWmPortDriver();
    switch (result.status) {
    case rr::bootstrap::DriverStatus::AlreadyLive:
        PrintBadge("OK", CGreen(), "Kernel transport live.");
        break;
    case rr::bootstrap::DriverStatus::Mapped:
        PrintBadge("OK", CGreen(), "Kernel transport mapped from %s",
                   WideToUtf8(result.mapperDir).c_str());
        break;
    case rr::bootstrap::DriverStatus::Cancelled:
        PrintBadge("WARN", CYellow(), "Driver elevation declined; kernel delivery will fail.");
        break;
    case rr::bootstrap::DriverStatus::Missing:
        PrintBadge("WARN", CYellow(), "map-driver.cmd not found; expected under KernelDelivery\\WmPort.");
        break;
    case rr::bootstrap::DriverStatus::Failed:
        PrintBadge("ERR", CRed(), "Driver mapping failed (code %lu); see fix-driver.log.", result.error);
        break;
    }
}

} // namespace

int wmain(int argc, wchar_t** argv) {
    InitConsole();

    std::wstring dllPath = ResolveDefaultDllPath();
    std::wstring exePath = ResolveDefaultGameExePath();
    std::wstring launcherPath;
    bool doProtected = false;
    bool doEmulator = false;
    bool skipBootstrap = false;
    bool bootstrapOnly = false;
    bool unloadDriver = false;
    bool doLaunch = false;
    bool doSteamLaunch = false;
    bool doLaunchAttach = false;
    bool doWait = false;
    bool hasPid = false;
    unsigned modeCount = 0;
    DWORD targetPid = 0;

    for (int i = 1; i < argc; ++i) {
        if (std::wcscmp(argv[i], L"-h") == 0 || std::wcscmp(argv[i], L"--help") == 0) {
            PrintUsage();
            return 0;
        }
        if (std::wcscmp(argv[i], L"--protected") == 0) {
            doProtected = true;
            ++modeCount;
        } else if (std::wcscmp(argv[i], L"--emulator") == 0) {
            doEmulator = true;
            ++modeCount;
        } else if (std::wcscmp(argv[i], L"--launch") == 0) {
            doLaunch = true;
            ++modeCount;
        } else if (std::wcscmp(argv[i], L"--steam") == 0) {
            doSteamLaunch = true;
            ++modeCount;
        } else if (std::wcscmp(argv[i], L"--launch-and-attach") == 0) {
            doLaunchAttach = true;
            ++modeCount;
        } else if (std::wcscmp(argv[i], L"--wait") == 0) {
            doWait = true;
            ++modeCount;
        } else if (std::wcscmp(argv[i], L"--no-pause") == 0) {
            g_noPause = true;
        } else if (std::wcscmp(argv[i], L"--no-bootstrap") == 0) {
            skipBootstrap = true;
            g_skipBootstrap = true;
        } else if (std::wcscmp(argv[i], L"--bootstrap-only") == 0) {
            bootstrapOnly = true;
        } else if (std::wcscmp(argv[i], L"--unload-driver") == 0) {
            unloadDriver = true;
        } else if (std::wcscmp(argv[i], L"--pid") == 0) {
            if (++i >= argc || !*argv[i]) {
                PrintBadge("ERR", CRed(), "--pid requires a positive decimal process ID.");
                return 2;
            }
            for (const wchar_t* digit = argv[i]; *digit; ++digit) {
                if (*digit < L'0' || *digit > L'9') {
                    PrintBadge("ERR", CRed(), "--pid requires a positive decimal process ID.");
                    return 2;
                }
            }
            errno = 0;
            wchar_t* end = nullptr;
            const auto parsed = std::wcstoull(argv[i], &end, 10);
            if (errno == ERANGE || !end || *end || parsed == 0 ||
                parsed > std::numeric_limits<DWORD>::max()) {
                PrintBadge("ERR", CRed(), "--pid is outside the valid process ID range.");
                return 2;
            }
            targetPid = static_cast<DWORD>(parsed);
            hasPid = true;
            ++modeCount;
        } else if (std::wcscmp(argv[i], L"--dll") == 0 || std::wcscmp(argv[i], L"--exe") == 0 ||
                   std::wcscmp(argv[i], L"--launcher") == 0) {
            const bool isDll = std::wcscmp(argv[i], L"--dll") == 0;
            const bool isLauncher = std::wcscmp(argv[i], L"--launcher") == 0;
            const wchar_t* flag = isDll ? L"--dll" : (isLauncher ? L"--launcher" : L"--exe");
            if (++i >= argc || !*argv[i] || std::wcsncmp(argv[i], L"--", 2) == 0) {
                PrintBadge("ERR", CRed(), "%s requires a path.", flag);
                return 2;
            }
            if (isDll) dllPath = argv[i];
            else if (isLauncher) launcherPath = argv[i];
            else exePath = argv[i];
        } else {
            PrintBadge("ERR", CRed(), "Unknown argument: %s", WideToUtf8(argv[i]).c_str());
            PrintUsage();
            return 2;
        }
    }

    if (modeCount > 1) {
        PrintBadge("ERR", CRed(), "Choose one action: --protected, --emulator, --launch, --steam, --launch-and-attach, --wait, or --pid.");
        return 2;
    }
    if (launcherPath.empty()) launcherPath = ResolveDefaultLauncherPath(exePath);
    if (unloadDriver) {
        rr::kernel::ReleaseDevice();
        PrintBadge("OK", CGreen(), "Kernel transport unload requested.");
        return 0;
    }
    if (bootstrapOnly) {
        if (!skipBootstrap) BootstrapKernelDriver();
        WaitBeforeExitIfNeeded(true);
        return 0;
    }
    if (doProtected) {
        const bool ok = LaunchProtectedAndInject(dllPath, exePath, launcherPath, false);
        WaitBeforeExitIfNeeded(!ok);
        return ok ? 0 : 1;
    }
    if (doEmulator) {
        const bool ok = LaunchEmulatorAndInject(dllPath, exePath, launcherPath, false);
        WaitBeforeExitIfNeeded(!ok);
        return ok ? 0 : 1;
    }
    if (doSteamLaunch) {
        const bool ok = LaunchThroughSteam();
        WaitBeforeExitIfNeeded(!ok);
        return ok ? 0 : 1;
    }
    if (doLaunch) {
        const bool ok = LaunchAndInject(dllPath, exePath, false);
        WaitBeforeExitIfNeeded(!ok);
        return ok ? 0 : 1;
    }
    if (doLaunchAttach) {
        const bool ok = LaunchSteamAndAttach(dllPath, exePath, false);
        WaitBeforeExitIfNeeded(!ok);
        return ok ? 0 : 1;
    }
    if (doWait) {
        const bool ok = WaitForAndInject(dllPath, exePath, false);
        WaitBeforeExitIfNeeded(!ok);
        return ok ? 0 : 1;
    }
    if (hasPid) {
        // An explicit PID identifies the process directly. Runtime initialization
        // remains the DLL worker's responsibility rather than a process-name guess.
        // Only the actual game process may inherit the protected marker while a
        // launcher is alive: unrelated hosts injected with --pid stay in direct mode.
        auto targetIsGame = [&]() {
            HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, targetPid);
            if (!process) return false;
            wchar_t image[MAX_PATH]{};
            DWORD imageSize = MAX_PATH;
            const BOOL ok = QueryFullProcessImageNameW(process, 0, image, &imageSize);
            CloseHandle(process);
            if (!ok) return false;
            const wchar_t* base = wcsrchr(image, L'\\');
            return base && _wcsicmp(base + 1, kGameExeName) == 0;
        };
        const bool marked = targetIsGame() && !FindProcessesByName(kProtectedLauncherName).empty();
        if (marked) MarkProtectedLaunch(targetPid, dllPath);
        const InjectOutcome res = InjectByPid(targetPid, dllPath);
        if (marked) RemoveProtectedMarkers(targetPid, dllPath);
        if (res.success) {
            PrintSuccessBanner(targetPid, res.alreadyLoaded);
            return 0;
        }
        if (res.lastError == ERROR_ACCESS_DENIED) {
            PrintAccessDeniedDiagnosis(targetPid, res);
        } else {
            PrintBadge("ERR", CRed(), "%s failed (Win32=%lu)", res.stage.c_str(), res.lastError);
        }
        WaitBeforeExitIfNeeded(true);
        return 1;
    }

    // Interactive menu loop
    while (true) {
        PrintClearScreen();
        auto pids = FindProcessesByName(kGameExeName);
        auto eacPids = FindProcessesByName(kProtectedLauncherName);
        DrawDashboardBanner(dllPath, exePath, pids, eacPids);

        std::printf("  %sSelect [1-6]:%s ", CCyan(), CReset());
        std::fflush(stdout);

        char line[64] = {};
        if (!std::fgets(line, sizeof(line), stdin)) {
            return 0;
        }

        if (line[0] == '6' || line[0] == 'q' || line[0] == 'Q') {
            return 0;
        }
        // On a successful launch the loader must exit instead of parking at a
        // "Press ENTER" prompt or in the menu: leaving RobRunLoader.exe alive
        // with its console, strings and launch lineage beside the game gives
        // EAC's process scanner a long-lived artifact for the whole session.
        // Failures still pause so the console output can be read.
        if (line[0] == '1') {
            if (LaunchProtectedAndInject(dllPath, exePath, launcherPath, true)) return 0;
            WaitBeforeExitIfNeeded(true);
            continue;
        }
        if (line[0] == '5') {
            if (LaunchEmulatorAndInject(dllPath, exePath, launcherPath, true)) return 0;
            WaitBeforeExitIfNeeded(true);
            continue;
        }
        if (line[0] == '4') {
            if (LaunchAndInject(dllPath, exePath, true)) return 0;
            WaitBeforeExitIfNeeded(true);
            continue;
        }
        if (line[0] == '3') {
            if (LaunchSteamAndAttach(dllPath, exePath, true)) return 0;
            WaitBeforeExitIfNeeded(true);
            continue;
        }
        if (line[0] == '2') {
            if (WaitForAndInject(dllPath, exePath, true)) return 0;
            WaitBeforeExitIfNeeded(true);
            continue;
        }
    }
}

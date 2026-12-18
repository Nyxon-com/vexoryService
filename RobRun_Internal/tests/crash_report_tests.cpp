// language: C++, file: crash_report_tests.cpp, target: Windows 11, MSVC
// Spawns a copy of itself that installs the crash reporter and writes to a
// bad pointer, then checks the generated log for the full crash section.
#include "config.h"
#include "diagnostics.h"
#include "crash_report.h"
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <string>

namespace {

__declspec(noinline) void WriteBadPointer(volatile int* target) {
    *target = 42;
}

bool FileContains(const std::wstring& path, const char* needle) {
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                              nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    char data[65536]{};
    DWORD read = 0;
    const bool ok = ReadFile(file, data, sizeof(data) - 1, &read, nullptr) != FALSE;
    CloseHandle(file);
    if (!ok) return false;
    data[read] = '\0';
    return std::strstr(data, needle) != nullptr;
}

int RunChild() {
    rr::g_selfModule = GetModuleHandleW(nullptr);
    rr::crash::BeginSession("selftest");
    rr::diagnostics::RecordMarker(0xC4);
    rr::diagnostics::Log("selftest breadcrumb line");
    WriteBadPointer(reinterpret_cast<volatile int*>(0x1234));
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    if (argc > 1 && std::strcmp(argv[1], "--crash") == 0) return RunChild();

    wchar_t temp[MAX_PATH]{};
    if (!GetTempPathW(MAX_PATH, temp)) return 1;
    wchar_t self[MAX_PATH]{};
    if (!GetModuleFileNameW(nullptr, self, MAX_PATH)) return 1;
    wchar_t directory[MAX_PATH + 64]{};
    std::swprintf(directory, MAX_PATH + 64, L"%srr_crash_test_%lu", temp,
                  static_cast<unsigned long>(GetCurrentProcessId()));
    CreateDirectoryW(directory, nullptr);
    wchar_t child[MAX_PATH + 96]{};
    std::swprintf(child, MAX_PATH + 96, L"%s\\crash_child.exe", directory);
    if (!CopyFileW(self, child, FALSE)) {
        std::printf("FAIL: copy child exe (%lu)\n", GetLastError());
        return 1;
    }

    wchar_t command[MAX_PATH + 128]{};
    std::swprintf(command, MAX_PATH + 128, L"\"%s\" --crash", child);
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(child, command, nullptr, nullptr, FALSE, 0, nullptr, directory, &si, &pi)) {
        std::printf("FAIL: CreateProcess (%lu)\n", GetLastError());
        return 1;
    }
    const DWORD wait = WaitForSingleObject(pi.hProcess, 15000);
    DWORD exitCode = STILL_ACTIVE;
    GetExitCodeProcess(pi.hProcess, &exitCode);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    std::wstring logPath = std::wstring(directory) + L"\\RobRunInternal.log";
    bool ok = wait == WAIT_OBJECT_0 && exitCode != 0 && exitCode != STILL_ACTIVE;
    if (!ok) std::printf("FAIL: child did not terminate from the crash (wait=%lu exit=0x%lX)\n", wait, exitCode);
    const char* expected[] = {
        "SESSION start build=",
        "CRASH BEGIN source=UNHANDLED-FILTER",
        "code=0xC0000005",
        "operation=write",
        "CRASH ctx rip=",
        "CRASH regs rax=",
        "CRASH bytes@rip",
        "CRASH stack@rsp:",
        "CRASH frame[00]",
        "CRASH thread tid=",
        "CRASH state build=",
        "CRASH recent markers",
        "mark=0xC4",
        "CRASH recent-log",
        "selftest breadcrumb line",
        "CRASH END",
    };
    for (const char* needle : expected) {
        if (!FileContains(logPath, needle)) {
            std::printf("FAIL: log missing '%s'\n", needle);
            ok = false;
        }
    }
    DeleteFileW(logPath.c_str());
    DeleteFileW(child);
    RemoveDirectoryW(directory);
    if (!ok) return 1;
    std::printf("PASS: crash report contains context, stack walk, state and breadcrumbs\n");
    return 0;
}

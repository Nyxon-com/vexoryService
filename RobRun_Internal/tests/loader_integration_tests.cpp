#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>

#include <cstdio>
#include <cwchar>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
constexpr DWORD kLoaderTimeoutMs = 20000;
constexpr DWORD kHostTimeoutMs = 180000;
unsigned checks = 0;

void Check(bool condition, const char* message) {
    ++checks;
    if (!condition) throw std::runtime_error(message);
}

class Handle {
public:
    Handle() = default;
    explicit Handle(HANDLE value) : value_(value) {}
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    Handle(Handle&& other) noexcept : value_(std::exchange(other.value_, nullptr)) {}
    Handle& operator=(Handle&& other) noexcept {
        if (this != &other) {
            Reset();
            value_ = std::exchange(other.value_, nullptr);
        }
        return *this;
    }
    ~Handle() { Reset(); }
    HANDLE Get() const { return value_; }
    bool Valid() const { return value_ && value_ != INVALID_HANDLE_VALUE; }
private:
    void Reset() {
        if (Valid()) CloseHandle(value_);
        value_ = nullptr;
    }
    HANDLE value_ = nullptr;
};

std::wstring FullPath(const wchar_t* path) {
    const DWORD needed = GetFullPathNameW(path, 0, nullptr, nullptr);
    Check(needed != 0, "query absolute path length");
    std::vector<wchar_t> buffer(needed);
    const DWORD length = GetFullPathNameW(path, needed, buffer.data(), nullptr);
    Check(length != 0 && length < needed, "resolve absolute path");
    return std::wstring(buffer.data(), length);
}

std::wstring SelfPath() {
    std::vector<wchar_t> buffer(32768);
    const DWORD length = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
    Check(length != 0 && length < buffer.size(), "resolve fixture executable path");
    return std::wstring(buffer.data(), length);
}

std::wstring Quote(const std::wstring& value) {
    std::wstring output = L"\"";
    size_t slashes = 0;
    for (wchar_t ch : value) {
        if (ch == L'\\') { ++slashes; continue; }
        output.append(ch == L'\"' ? slashes * 2 + 1 : slashes, L'\\');
        output.push_back(ch);
        slashes = 0;
    }
    output.append(slashes * 2, L'\\');
    output.push_back(L'\"');
    return output;
}

std::wstring Command(const std::wstring& executable, const std::vector<std::wstring>& args) {
    std::wstring command = Quote(executable);
    for (const auto& arg : args) command += L" " + Quote(arg);
    return command;
}

bool ModulePresent(DWORD pid, const std::wstring& expected) {
    Handle process(OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid));
    if (!process.Valid()) return false;
    std::vector<wchar_t> path(32768);
    for (unsigned attempt = 0; attempt != 20; ++attempt) {
        Handle snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid));
        if (!snapshot.Valid()) {
            if (GetLastError() == ERROR_BAD_LENGTH) { Sleep(10); continue; }
            return false;
        }
        MODULEENTRY32W entry{};
        entry.dwSize = sizeof(entry);
        if (Module32FirstW(snapshot.Get(), &entry)) {
            do {
                // Toolhelp can transliterate Unicode even in MODULEENTRY32W.
                const DWORD length = GetModuleFileNameExW(process.Get(), entry.hModule,
                    path.data(), static_cast<DWORD>(path.size()));
                if (length && length < path.size() && _wcsicmp(path.data(), expected.c_str()) == 0)
                    return true;
            } while (Module32NextW(snapshot.Get(), &entry));
        }
        return false;
    }
    return false;
}

std::string Utf8(const std::wstring& value) {
    if (value.empty()) return {};
    const int size = WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (size <= 0) return "<UTF-8 conversion failed>";
    std::string bytes(static_cast<size_t>(size), '\0');
    if (!WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1, bytes.data(), size, nullptr, nullptr))
        return "<UTF-8 conversion failed>";
    bytes.resize(static_cast<size_t>(size - 1));
    return bytes;
}

void DumpLoadFailure(DWORD pid, HANDLE marker, const std::wstring& expected) {
    std::fprintf(stderr, "Fixture diagnostic: pid=%lu expected=%s attributes=%08lX marker_wait=%lu exact_present=%d\n",
        pid, Utf8(expected).c_str(), GetFileAttributesW(expected.c_str()),
        WaitForSingleObject(marker, 0), ModulePresent(pid, expected) ? 1 : 0);
    std::fprintf(stderr, "Expected UTF-16:");
    for (wchar_t ch : expected) std::fprintf(stderr, " %04X", static_cast<unsigned>(ch));
    std::fprintf(stderr, "\n");
    Handle snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid));
    if (!snapshot.Valid()) {
        std::fprintf(stderr, "Diagnostic module snapshot failed: %lu\n", GetLastError());
        return;
    }
    MODULEENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    if (!Module32FirstW(snapshot.Get(), &entry)) {
        std::fprintf(stderr, "Diagnostic first module failed: %lu\n", GetLastError());
        return;
    }
    unsigned count = 0;
    do {
        std::fprintf(stderr, "Host module: %s\n", Utf8(entry.szExePath).c_str());
    } while (++count < 64 && Module32NextW(snapshot.Get(), &entry));
}

class TemporaryDirectory {
public:
    TemporaryDirectory() {
        wchar_t parent[MAX_PATH]{};
        const DWORD length = GetTempPathW(MAX_PATH, parent);
        Check(length != 0 && length < MAX_PATH, "query temporary directory");
        wchar_t unique[MAX_PATH]{};
        Check(GetTempFileNameW(parent, L"rrl", 0, unique) != 0, "reserve unique temporary name");
        Check(DeleteFileW(unique) != FALSE, "remove temporary reservation");
        root = unique;
        Check(CreateDirectoryW(root.c_str(), nullptr) != FALSE, "create isolated test directory");
    }
    ~TemporaryDirectory() { Cleanup(root); }
    std::wstring Child(const wchar_t* name) const {
        const std::wstring path = root + L"\\" + name;
        Check(CreateDirectoryW(path.c_str(), nullptr) != FALSE, "create isolated payload directory");
        return path;
    }
    std::wstring root;
private:
    static void Cleanup(const std::wstring& directory) {
        WIN32_FIND_DATAW item{};
        HANDLE search = FindFirstFileW((directory + L"\\*").c_str(), &item);
        if (search != INVALID_HANDLE_VALUE) {
            do {
                if (std::wcscmp(item.cFileName, L".") == 0 || std::wcscmp(item.cFileName, L"..") == 0) continue;
                const std::wstring path = directory + L"\\" + item.cFileName;
                if ((item.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
                    if ((item.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) == 0) Cleanup(path);
                    else RemoveDirectoryW(path.c_str());
                } else {
                    SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_NORMAL);
                    DeleteFileW(path.c_str());
                }
            } while (FindNextFileW(search, &item));
            FindClose(search);
        }
        RemoveDirectoryW(directory.c_str());
    }
};

std::vector<wchar_t> HostEnvironment(const std::wstring& loaded, const std::wstring& unloaded) {
    wchar_t* source = GetEnvironmentStringsW();
    Check(source != nullptr, "read inherited environment");
    std::vector<std::wstring> variables;
    for (const wchar_t* cursor = source; *cursor; cursor += std::wcslen(cursor) + 1) {
        if (_wcsnicmp(cursor, L"RR_LOADER_TEST_EVENT=", 21) != 0 &&
            _wcsnicmp(cursor, L"RR_LOADER_TEST_UNLOADED_EVENT=", 30) != 0)
            variables.emplace_back(cursor);
    }
    FreeEnvironmentStringsW(source);
    variables.push_back(L"RR_LOADER_TEST_EVENT=" + loaded);
    variables.push_back(L"RR_LOADER_TEST_UNLOADED_EVENT=" + unloaded);
    // CreateProcess expects a case-insensitively sorted environment block.
    for (size_t i = 1; i < variables.size(); ++i) {
        size_t j = i;
        while (j && _wcsicmp(variables[j - 1].c_str(), variables[j].c_str()) > 0) {
            std::swap(variables[j - 1], variables[j]);
            --j;
        }
    }
    std::vector<wchar_t> block;
    for (const auto& variable : variables) {
        block.insert(block.end(), variable.begin(), variable.end());
        block.push_back(L'\0');
    }
    block.push_back(L'\0');
    return block;
}

class Host {
public:
    Host(const std::wstring& self, const std::wstring& workdir, const std::wstring& expected, unsigned sequence) {
        const std::wstring prefix = L"Local\\RRLoaderFixture_" + std::to_wstring(GetCurrentProcessId()) +
            L"_" + std::to_wstring(GetTickCount64()) + L"_" + std::to_wstring(sequence);
        const std::wstring shutdownName = prefix + L"_shutdown";
        const std::wstring releaseName = prefix + L"_release";
        const std::wstring readyName = prefix + L"_ready";
        const std::wstring loadedName = prefix + L"_loaded";
        const std::wstring unloadedName = prefix + L"_unloaded";
        shutdown = Handle(CreateEventW(nullptr, TRUE, FALSE, shutdownName.c_str()));
        release = Handle(CreateEventW(nullptr, FALSE, FALSE, releaseName.c_str()));
        Handle ready(CreateEventW(nullptr, TRUE, FALSE, readyName.c_str()));
        loaded = Handle(CreateEventW(nullptr, TRUE, FALSE, loadedName.c_str()));
        unloaded = Handle(CreateEventW(nullptr, TRUE, FALSE, unloadedName.c_str()));
        Check(shutdown.Valid() && release.Valid() && ready.Valid() && loaded.Valid() && unloaded.Valid(),
            "create fixture synchronization events");
        auto environment = HostEnvironment(loadedName, unloadedName);
        auto command = Command(self, {L"--host", shutdownName, releaseName, readyName, expected});
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        PROCESS_INFORMATION child{};
        Check(CreateProcessW(self.c_str(), command.data(), nullptr, nullptr, FALSE,
            CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT, environment.data(), workdir.c_str(), &startup, &child) != FALSE,
            "start isolated host child");
        process = Handle(child.hProcess);
        Handle thread(child.hThread);
        pid = child.dwProcessId;
        const bool isReady = WaitForSingleObject(ready.Get(), 5000) == WAIT_OBJECT_0;
        if (!isReady) Stop();
        Check(isReady, "fixture host became ready");
    }
    ~Host() { Stop(); }
    void Stop() {
        if (!process.Valid()) return;
        SetEvent(shutdown.Get());
        if (WaitForSingleObject(process.Get(), 5000) != WAIT_OBJECT_0) {
            TerminateProcess(process.Get(), 97);
            WaitForSingleObject(process.Get(), 5000);
        }
    }
    Handle shutdown, release, loaded, unloaded, process;
    DWORD pid = 0;
};

int RunHost(int argc, wchar_t** argv) {
    if (argc != 6) return 91;
    Handle shutdown(OpenEventW(SYNCHRONIZE, FALSE, argv[2]));
    Handle release(OpenEventW(SYNCHRONIZE, FALSE, argv[3]));
    Handle ready(OpenEventW(EVENT_MODIFY_STATE, FALSE, argv[4]));
    if (!shutdown.Valid() || !release.Valid() || !ready.Valid()) return 92;
    if (!SetEvent(ready.Get())) return 93;
    HANDLE events[] = {shutdown.Get(), release.Get()};
    const ULONGLONG deadline = GetTickCount64() + kHostTimeoutMs;
    while (GetTickCount64() < deadline) {
        const ULONGLONG now = GetTickCount64();
        if (now >= deadline) break;
        const DWORD remaining = static_cast<DWORD>(deadline - now);
        const DWORD result = WaitForMultipleObjects(2, events, FALSE, remaining);
        if (result == WAIT_OBJECT_0) return 0;
        if (result != WAIT_OBJECT_0 + 1) return 94;
        HMODULE module = GetModuleHandleW(argv[5]);
        if (!module || !FreeLibrary(module)) return 95;
    }
    return 96;
}

struct LoaderResult { DWORD exitCode; std::string output; };

LoaderResult RunLoader(const std::wstring& loader, const std::vector<std::wstring>& args,
    const std::wstring& directory, unsigned sequence) {
    const std::wstring capture = directory + L"\\loader-" + std::to_wstring(sequence) + L".txt";
    SECURITY_ATTRIBUTES security{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    Handle output(CreateFileW(capture.c_str(), GENERIC_WRITE, FILE_SHARE_READ, &security,
        CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr));
    Handle input(CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
        &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
    Check(output.Valid() && input.Valid(), "open bounded loader capture");
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdOutput = output.Get();
    startup.hStdError = output.Get();
    startup.hStdInput = input.Get();
    PROCESS_INFORMATION child{};
    auto command = Command(loader, args);
    Check(CreateProcessW(loader.c_str(), command.data(), nullptr, nullptr, TRUE,
        CREATE_NO_WINDOW, nullptr, directory.c_str(), &startup, &child) != FALSE,
        "start loader against isolated fixture");
    Handle process(child.hProcess);
    Handle thread(child.hThread);
    const DWORD result = WaitForSingleObject(process.Get(), kLoaderTimeoutMs);
    if (result != WAIT_OBJECT_0) {
        TerminateProcess(process.Get(), 98);
        WaitForSingleObject(process.Get(), 5000);
    }
    DWORD exitCode = 99;
    Check(GetExitCodeProcess(process.Get(), &exitCode) != FALSE, "read loader exit status");
    output = Handle();
    Handle file(CreateFileW(capture.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
    Check(file.Valid(), "reopen loader capture");
    std::string text(65536, '\0');
    DWORD read = 0;
    Check(ReadFile(file.Get(), text.data(), static_cast<DWORD>(text.size()), &read, nullptr) != FALSE,
        "read bounded loader capture");
    text.resize(read);
    if (result != WAIT_OBJECT_0) {
        std::fprintf(stderr, "Loader exceeded its bounded wait. Captured output:\n%s\n", text.c_str());
        Check(false, "loader finished within its bounded wait");
    }
    return {exitCode, text};
}

void ExpectExit(const LoaderResult& result, DWORD expected, const char* message) {
    if (result.exitCode != expected)
        std::fprintf(stderr, "%s: expected=%lu actual=%lu\n%s\n", message, expected,
            result.exitCode, result.output.c_str());
    Check(result.exitCode == expected, message);
}

std::wstring CopyPayload(const TemporaryDirectory& temporary, const wchar_t* folder,
    const wchar_t* name, const std::wstring& source) {
    const std::wstring target = temporary.Child(folder) + L"\\" + name;
    Check(CopyFileW(source.c_str(), target.c_str(), TRUE) != FALSE, "copy isolated payload binary");
    return target;
}

bool WaitForStartupLog(const std::wstring& path) {
    const ULONGLONG deadline = GetTickCount64() + 3000;
    do {
        Handle file(CreateFileW(path.c_str(), GENERIC_READ,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
            OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
        if (file.Valid()) {
            std::string contents(65536, '\0');
            DWORD read = 0;
            if (ReadFile(file.Get(), contents.data(), static_cast<DWORD>(contents.size()), &read, nullptr)) {
                contents.resize(read);
                if (contents.find("Starting runtime v") != std::string::npos) return true;
            }
        }
        Sleep(25);
    } while (GetTickCount64() < deadline);
    return false;
}
}

int wmain(int argc, wchar_t** argv) {
    if (argc > 1 && std::wcscmp(argv[1], L"--host") == 0) return RunHost(argc, argv);
    try {
        Check(argc == 4, "usage: RRLoaderIntegrationTests <loader> <RobRunInternal.dll> <fixture.dll>");
        const std::wstring loader = FullPath(argv[1]);
        const std::wstring actual = FullPath(argv[2]);
        const std::wstring fixture = FullPath(argv[3]);
        const std::wstring self = SelfPath();
        TemporaryDirectory temporary;
        unsigned sequence = 0;

        for (unsigned renamed = 0; renamed != 2; ++renamed) {
            const std::wstring payload = CopyPayload(temporary, renamed ? L"renamed payload" : L"normal payload",
                renamed ? L"Renamed Marker \u03A9.dll" : L"RobRunInternal.dll", fixture);
            Host host(self, temporary.root, payload, ++sequence);
            const std::vector<std::wstring> args = {L"--pid", std::to_wstring(host.pid), L"--dll", payload, L"--no-pause"};
            const auto initialLoad = RunLoader(loader, args, temporary.root, ++sequence);
            if (initialLoad.exitCode != 0) DumpLoadFailure(host.pid, host.loaded.Get(), payload);
            ExpectExit(initialLoad, 0, "explicit-PID DLL load succeeds");
            Check(WaitForSingleObject(host.loaded.Get(), 1000) == WAIT_OBJECT_0, "payload DllMain marker observed");
            Check(ModulePresent(host.pid, payload), "exact requested payload path is loaded");
            ExpectExit(RunLoader(loader, args, temporary.root, ++sequence), 0, "repeat attachment succeeds");
            Check(SetEvent(host.release.Get()) != FALSE, "request one fixture FreeLibrary");
            Check(WaitForSingleObject(host.unloaded.Get(), 2000) == WAIT_OBJECT_0,
                "one FreeLibrary unloads payload after repeat attachment (no extra reference)");
            for (unsigned attempt = 0; attempt != 100 && ModulePresent(host.pid, payload); ++attempt) Sleep(20);
            Check(!ModulePresent(host.pid, payload), "payload absent after single release");
        }

        {
            const std::wstring payload = CopyPayload(temporary, L"default sibling payload", L"RobRunInternal.dll", fixture);
            const std::wstring stagedLoader = payload.substr(0, payload.find_last_of(L'\\')) + L"\\RobRunLoader.exe";
            Check(CopyFileW(loader.c_str(), stagedLoader.c_str(), TRUE) != FALSE, "stage loader beside default DLL");
            Host host(self, temporary.root, payload, ++sequence);
            ExpectExit(RunLoader(stagedLoader, {L"--pid", std::to_wstring(host.pid), L"--no-pause"},
                temporary.root, ++sequence), 0, "default DLL resolves beside loader from a different working directory");
            Check(WaitForSingleObject(host.loaded.Get(), 1000) == WAIT_OBJECT_0, "default sibling payload marker observed");
            Check(ModulePresent(host.pid, payload), "default sibling DLL loaded from staged executable directory");
        }

        const std::wstring expected = temporary.root + L"\\missing.dll";
        Host rejectHost(self, temporary.root, expected, ++sequence);
        const std::wstring hostPid = std::to_wstring(rejectHost.pid);
        auto invoke = [&](std::vector<std::wstring> args) {
            args.push_back(L"--no-pause");
            return RunLoader(loader, args, temporary.root, ++sequence);
        };
        const auto missing = invoke({L"--pid", hostPid, L"--dll", expected});
        ExpectExit(missing, 1, "missing DLL rejected before loading");
        Check(!ModulePresent(rejectHost.pid, expected), "missing DLL never appears in host");
        const auto missingLaunch = invoke({L"--launch-and-attach", L"--dll", expected});
        ExpectExit(missingLaunch, 1, "launch-and-attach validates missing DLL before Steam startup");
        Check(missingLaunch.output.find("Steam launch requested") == std::string::npos &&
            missingLaunch.output.find("ROB RUN is already running") == std::string::npos,
            "missing launch-and-attach payload does not reach Steam launch path");
        const auto missingProtected = invoke({L"--protected", L"--dll", expected});
        ExpectExit(missingProtected, 1, "protected launch validates missing DLL before EAC bootstrap");
        Check(missingProtected.output.find("Waiting for protected") == std::string::npos &&
            missingProtected.output.find("Starting start_protected_game.exe") == std::string::npos,
            "invalid protected payload never reaches the EAC launcher");
        ExpectExit(invoke({L"--wait", L"--dll", expected}), 1, "wait validates missing DLL before waiting for a process");
        const std::wstring invalid = temporary.root + L"\\invalid.dll";
        {
            Handle file(CreateFileW(invalid.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr));
            Check(file.Valid(), "create invalid-PE fixture");
            const char bytes[] = "This file is deliberately not a PE DLL.\r\n";
            DWORD written = 0;
            Check(WriteFile(file.Get(), bytes, sizeof(bytes) - 1, &written, nullptr) != FALSE &&
                written == sizeof(bytes) - 1, "write invalid-PE fixture");
        }
        const auto invalidPe = invoke({L"--pid", hostPid, L"--dll", invalid});
        ExpectExit(invalidPe, 1, "invalid PE rejected before loading");
        Check(!ModulePresent(rejectHost.pid, invalid), "invalid PE never appears in host");
        ExpectExit(invoke({L"--pid", hostPid, L"--dll", loader}), 1, "executable PE rejected as DLL payload");
        for (const wchar_t* pid : {L"0", L"garbage", L"4294967296", L"12junk", L"-1", L"+1"})
            ExpectExit(invoke({L"--pid", pid, L"--dll", fixture}), 2, "strict PID validation rejects malformed input");
        ExpectExit(invoke({L"--wait", L"--pid", hostPid, L"--dll", fixture}), 2, "conflicting wait/PID modes rejected");
        ExpectExit(invoke({L"--protected", L"--pid", hostPid, L"--dll", fixture}), 2, "conflicting protected/PID modes rejected");
        ExpectExit(invoke({L"--steam", L"--pid", hostPid, L"--dll", fixture}), 2, "conflicting Steam/PID modes rejected");
        Check(WaitForSingleObject(rejectHost.loaded.Get(), 0) == WAIT_TIMEOUT, "rejected commands never run payload DllMain");
        Check(WaitForSingleObject(rejectHost.process.Get(), 0) == WAIT_TIMEOUT, "rejected commands preserve fixture host");

        const std::wstring smokeDll = CopyPayload(temporary, L"actual binary smoke", L"RobRunInternal.dll", actual);
        Host smoke(self, temporary.root, smokeDll, ++sequence);
        ExpectExit(invoke({L"--pid", std::to_wstring(smoke.pid), L"--dll", smokeDll}), 0,
            "actual built RobRunInternal.dll loads into fresh fixture host");
        Check(ModulePresent(smoke.pid, smokeDll), "actual built DLL module verified at exact isolated path");
        const std::wstring smokeLog = smokeDll.substr(0, smokeDll.find_last_of(L'\\')) + L"\\RobRunInternal.log";
        Check(WaitForStartupLog(smokeLog), "actual DLL worker emits isolated runtime startup log within 3 seconds");
        std::printf("PASS: %u loader integration checks. Actual DLL smoke test used an isolated host; no live game validation.\n", checks);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "FAIL: %s (Win32=%lu, checks=%u)\n", error.what(), GetLastError(), checks);
        return 1;
    }
}

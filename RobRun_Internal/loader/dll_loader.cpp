#include "dll_loader.h"
#include <tlhelp32.h>
#include <psapi.h>
#include <winternl.h>
#include <cstdint>
#include <cwchar>
#include <vector>

namespace rr::loader {
namespace {

constexpr DWORD kLoadTimeoutMs = 12000;
constexpr unsigned kSnapshotAttempts = 8;
constexpr unsigned kVerificationAttempts = 15;
constexpr DWORD kVerificationIntervalMs = 100;

class Handle {
public:
    explicit Handle(HANDLE value) : value_(value) {}
    ~Handle() {
        if (value_ && value_ != INVALID_HANDLE_VALUE) CloseHandle(value_);
    }
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    HANDLE get() const { return value_; }
    bool valid() const { return value_ && value_ != INVALID_HANDLE_VALUE; }
private:
    HANDLE value_;
};

struct RemoteModule {
    uintptr_t base = 0;
    DWORD size = 0;
    DWORD error = ERROR_MOD_NOT_FOUND;
};

using NtQueryInformationProcessFn = LONG (NTAPI*)(HANDLE, PROCESSINFOCLASS, PVOID, ULONG, PULONG);

// EAC hides its module list from Toolhelp. Walk the remote PEB loader list instead;
// every step is a bounded ReadProcessMemory so a protected process cannot spin us.
RemoteModule FindModuleViaPeb(HANDLE process, const std::wstring& nameOrPath, bool fullPath) {
    if (!process) return {0, 0, ERROR_INVALID_HANDLE};
    const HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    const auto query = ntdll
        ? reinterpret_cast<NtQueryInformationProcessFn>(GetProcAddress(ntdll, "NtQueryInformationProcess"))
        : nullptr;
    if (!query) return {0, 0, ERROR_PROC_NOT_FOUND};

    PROCESS_BASIC_INFORMATION info{};
    ULONG returned = 0;
    const LONG status = query(process, ProcessBasicInformation, &info, sizeof(info), &returned);
    if (status < 0 || !info.PebBaseAddress) return {0, 0, ERROR_ACCESS_DENIED};

    const uintptr_t peb = reinterpret_cast<uintptr_t>(info.PebBaseAddress);
    uintptr_t ldr = 0;
    if (!ReadProcessMemory(process, reinterpret_cast<const void*>(peb + 0x18), &ldr, sizeof(ldr), nullptr) || !ldr)
        return {0, 0, ERROR_INVALID_ADDRESS};

    uintptr_t head = 0;
    if (!ReadProcessMemory(process, reinterpret_cast<const void*>(ldr + 0x10), &head, sizeof(head), nullptr) || !head)
        return {0, 0, ERROR_INVALID_ADDRESS};

    constexpr unsigned kMaxModules = 512;
    constexpr uint32_t kMaxNameChars = 2048;
    uintptr_t node = head;
    for (unsigned i = 0; i < kMaxModules; ++i) {
        uintptr_t next = 0;
        uintptr_t base = 0;
        uint32_t imageSize = 0;
        uint16_t nameBytes = 0;
        uintptr_t nameBuffer = 0;

        if (!ReadProcessMemory(process, reinterpret_cast<const void*>(node), &next, sizeof(next), nullptr) || !next)
            break;
        ReadProcessMemory(process, reinterpret_cast<const void*>(node + 0x30), &base, sizeof(base), nullptr);
        ReadProcessMemory(process, reinterpret_cast<const void*>(node + 0x40), &imageSize, sizeof(imageSize), nullptr);
        ReadProcessMemory(process, reinterpret_cast<const void*>(node + (fullPath ? 0x48 : 0x58)),
                          &nameBytes, sizeof(nameBytes), nullptr);
        ReadProcessMemory(process, reinterpret_cast<const void*>(node + (fullPath ? 0x50 : 0x60)),
                          &nameBuffer, sizeof(nameBuffer), nullptr);

        if (nameBytes && nameBuffer && nameBytes <= kMaxNameChars * sizeof(wchar_t)) {
            std::vector<wchar_t> text(nameBytes / sizeof(wchar_t) + 1, 0);
            SIZE_T got = 0;
            if (ReadProcessMemory(process, reinterpret_cast<const void*>(nameBuffer),
                                  text.data(), nameBytes, &got) && got == nameBytes) {
                text[nameBytes / sizeof(wchar_t)] = 0;
                if (_wcsicmp(text.data(), nameOrPath.c_str()) == 0)
                    return {base, imageSize, ERROR_SUCCESS};
            }
        }

        node = next;
        if (node == head) break;
    }
    return {0, 0, ERROR_MOD_NOT_FOUND};
}

HANDLE SnapshotModules(DWORD pid) {
    for (unsigned i = 0; i < kSnapshotAttempts; ++i) {
        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
        if (snapshot != INVALID_HANDLE_VALUE || GetLastError() != ERROR_BAD_LENGTH)
            return snapshot;
        Sleep(10);
    }
    SetLastError(ERROR_BAD_LENGTH);
    return INVALID_HANDLE_VALUE;
}

RemoteModule FindModule(DWORD pid, const std::wstring& nameOrPath, bool fullPath, HANDLE process = nullptr) {
    if (fullPath && !process) return {0, 0, ERROR_INVALID_HANDLE};
    const Handle snapshot(SnapshotModules(pid));
    if (!snapshot.valid()) {
        const DWORD error = GetLastError();
        if (process && (error == ERROR_ACCESS_DENIED || error == ERROR_BAD_LENGTH))
            return FindModuleViaPeb(process, nameOrPath, fullPath);
        return {0, 0, error};
    }
    MODULEENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    if (!Module32FirstW(snapshot.get(), &entry)) {
        const DWORD error = GetLastError();
        if (process && error == ERROR_ACCESS_DENIED)
            return FindModuleViaPeb(process, nameOrPath, fullPath);
        return {0, 0, error};
    }
    std::vector<wchar_t> path(fullPath ? 32768 : 0);
    do {
        const wchar_t* candidate = entry.szModule;
        if (fullPath) {
            // Toolhelp can round-trip module names through the ANSI code page.
            // Query the module itself to retain its actual Unicode path.
            const DWORD length = GetModuleFileNameExW(process, entry.hModule,
                path.data(), static_cast<DWORD>(path.size()));
            if (!length) return {0, 0, GetLastError()};
            if (length >= path.size()) return {0, 0, ERROR_FILENAME_EXCED_RANGE};
            candidate = path.data();
        }
        if (_wcsicmp(candidate, nameOrPath.c_str()) == 0)
            return {reinterpret_cast<uintptr_t>(entry.modBaseAddr), entry.modBaseSize, ERROR_SUCCESS};
    } while (Module32NextW(snapshot.get(), &entry));
    const DWORD error = GetLastError();
    if (process && error == ERROR_NO_MORE_FILES)
        return FindModuleViaPeb(process, nameOrPath, fullPath);
    return {0, 0, error == ERROR_NO_MORE_FILES ? ERROR_MOD_NOT_FOUND : error};
}

bool ReadExact(HANDLE file, void* output, DWORD bytes) {
    DWORD read = 0;
    return ReadFile(file, output, bytes, &read, nullptr) && read == bytes;
}

InjectOutcome Failure(DWORD error, const char* stage) {
    return {false, error, stage};
}

InjectOutcome ResolveThreadEntry(DWORD pid, HANDLE process, LPTHREAD_START_ROUTINE& entry) {
    const HMODULE kernel = GetModuleHandleW(L"kernel32.dll");
    const FARPROC local = kernel ? GetProcAddress(kernel, "LoadLibraryW") : nullptr;
    if (!local) return Failure(GetLastError(), "Resolve LoadLibraryW");
    HMODULE owner = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(local), &owner))
        return Failure(GetLastError(), "Find LoadLibraryW owner module");
    wchar_t path[MAX_PATH]{};
    const DWORD length = GetModuleFileNameW(owner, path, MAX_PATH);
    if (!length || length >= MAX_PATH)
        return Failure(length ? ERROR_FILENAME_EXCED_RANGE : GetLastError(), "Resolve system module path");
    const wchar_t* basename = std::wcsrchr(path, L'\\');
    const auto remote = FindModule(pid, basename ? basename + 1 : path, false, process);
    if (!remote.base) {
        // Windows maps system DLLs at one session-wide base. An anti-cheat that
        // hides the remote module list cannot invalidate the local address here.
        entry = reinterpret_cast<LPTHREAD_START_ROUTINE>(local);
        return {true, ERROR_SUCCESS, "Resolved LoadLibraryW (session-wide base)"};
    }
    // Forwarded exports can belong to KernelBase rather than kernel32. Rebase
    // the actual owning module instead of reusing a local process address.
    const uintptr_t offset = reinterpret_cast<uintptr_t>(local) - reinterpret_cast<uintptr_t>(owner);
    if (offset >= remote.size)
        return Failure(ERROR_INVALID_ADDRESS, "LoadLibraryW RVA outside target module");
    entry = reinterpret_cast<LPTHREAD_START_ROUTINE>(remote.base + offset);
    return {true, ERROR_SUCCESS, "Resolved LoadLibraryW"};
}

} // namespace

InjectOutcome ValidateDll(const std::wstring& input, std::wstring& fullPath) {
    fullPath.clear();
    if (input.empty()) return Failure(ERROR_INVALID_PARAMETER, "DLL path is empty");
    const DWORD needed = GetFullPathNameW(input.c_str(), 0, nullptr, nullptr);
    if (!needed) return Failure(GetLastError(), "GetFullPathNameW");
    // Keep the supported input-path limit explicit and reject truncation.
    if (needed > MAX_PATH) return Failure(ERROR_FILENAME_EXCED_RANGE, "DLL path exceeds supported length");
    std::vector<wchar_t> buffer(needed);
    const DWORD length = GetFullPathNameW(input.c_str(), needed, buffer.data(), nullptr);
    if (!length || length >= needed)
        return Failure(length ? ERROR_INSUFFICIENT_BUFFER : GetLastError(), "GetFullPathNameW");
    fullPath.assign(buffer.data(), length);
    const Handle file(CreateFileW(fullPath.c_str(), GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, nullptr));
    if (!file.valid()) return Failure(GetLastError(), "Open DLL file");
    LARGE_INTEGER size{};
    if (!GetFileSizeEx(file.get(), &size)) return Failure(GetLastError(), "Read DLL file size");
    IMAGE_DOS_HEADER dos{};
    if (!ReadExact(file.get(), &dos, sizeof(dos)) || dos.e_magic != IMAGE_DOS_SIGNATURE || dos.e_lfanew <= 0)
        return Failure(ERROR_BAD_EXE_FORMAT, "DLL has no valid PE header");
    const auto required = static_cast<LONGLONG>(dos.e_lfanew) + static_cast<LONGLONG>(sizeof(IMAGE_NT_HEADERS64));
    if (required > size.QuadPart)
        return Failure(ERROR_BAD_EXE_FORMAT, "DLL PE header is truncated");
    LARGE_INTEGER position{};
    position.QuadPart = dos.e_lfanew;
    if (!SetFilePointerEx(file.get(), position, nullptr, FILE_BEGIN))
        return Failure(GetLastError(), "Seek DLL PE header");
    IMAGE_NT_HEADERS64 nt{};
    if (!ReadExact(file.get(), &nt, sizeof(nt)) || nt.Signature != IMAGE_NT_SIGNATURE ||
        nt.FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64 ||
        !(nt.FileHeader.Characteristics & IMAGE_FILE_DLL) ||
        nt.FileHeader.SizeOfOptionalHeader < sizeof(IMAGE_OPTIONAL_HEADER64) ||
        nt.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC || !nt.OptionalHeader.SizeOfImage)
        return Failure(ERROR_BAD_EXE_FORMAT, "DLL must be a valid Windows x64 DLL");
    return {true, ERROR_SUCCESS, "DLL validated"};
}

InjectOutcome InjectByPid(DWORD pid, const std::wstring& dllPath) {
    std::wstring fullPath;
    auto result = ValidateDll(dllPath, fullPath);
    if (!result.success) return result;
    const Handle process(OpenProcess(PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
        PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ | SYNCHRONIZE, FALSE, pid));
    if (!process.valid()) return Failure(GetLastError(), "OpenProcess");
    using QueryArchitecture = BOOL (WINAPI*)(HANDLE, USHORT*, USHORT*);
    const HMODULE kernel = GetModuleHandleW(L"kernel32.dll");
    const auto queryArchitecture = kernel
        ? reinterpret_cast<QueryArchitecture>(GetProcAddress(kernel, "IsWow64Process2")) : nullptr;
    if (queryArchitecture) {
        USHORT processMachine = IMAGE_FILE_MACHINE_UNKNOWN;
        USHORT nativeMachine = IMAGE_FILE_MACHINE_UNKNOWN;
        if (!queryArchitecture(process.get(), &processMachine, &nativeMachine))
            return Failure(GetLastError(), "Query target architecture");
        const USHORT machine = processMachine == IMAGE_FILE_MACHINE_UNKNOWN ? nativeMachine : processMachine;
        if (machine != IMAGE_FILE_MACHINE_AMD64)
            return Failure(ERROR_BAD_EXE_FORMAT, "Target must be an x64 process");
    } else {
        BOOL wow64 = FALSE;
        if (!IsWow64Process(process.get(), &wow64))
            return Failure(GetLastError(), "Query target architecture");
        SYSTEM_INFO native{};
        GetNativeSystemInfo(&native);
        if (wow64 || native.wProcessorArchitecture != PROCESSOR_ARCHITECTURE_AMD64)
            return Failure(ERROR_BAD_EXE_FORMAT, "Target must be an x64 process");
    }
    const auto existing = FindModule(pid, fullPath, true, process.get());
    if (existing.base) return {true, ERROR_SUCCESS, "DLL already loaded", true};
    // A hidden module list is not proof of absence; the inject path stays open.
    LPTHREAD_START_ROUTINE entry = nullptr;
    result = ResolveThreadEntry(pid, process.get(), entry);
    if (!result.success) return result;
    const SIZE_T bytes = (fullPath.size() + 1) * sizeof(wchar_t);
    void* remote = VirtualAllocEx(process.get(), nullptr, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remote) return Failure(GetLastError(), "VirtualAllocEx");
    SIZE_T written = 0;
    const BOOL writeOk = WriteProcessMemory(process.get(), remote, fullPath.c_str(), bytes, &written);
    if (!writeOk || written != bytes) {
        const DWORD error = writeOk ? ERROR_PARTIAL_COPY : GetLastError();
        VirtualFreeEx(process.get(), remote, 0, MEM_RELEASE);
        return Failure(error, "WriteProcessMemory");
    }
    const Handle thread(CreateRemoteThread(process.get(), nullptr, 0, entry, remote, 0, nullptr));
    if (!thread.valid()) {
        const DWORD error = GetLastError();
        VirtualFreeEx(process.get(), remote, 0, MEM_RELEASE);
        return Failure(error, "CreateRemoteThread");
    }
    const DWORD wait = WaitForSingleObject(thread.get(), kLoadTimeoutMs);
    if (wait != WAIT_OBJECT_0) {
        const DWORD error = wait == WAIT_TIMEOUT ? ERROR_TIMEOUT : GetLastError();
        // The thread may still read this allocation. The target owns it until
        // process exit when completion cannot be established safely.
        return Failure(error, "Wait for LoadLibraryW (DLL path retained in target; avoid retrying until it finishes)");
    }
    VirtualFreeEx(process.get(), remote, 0, MEM_RELEASE);
    for (unsigned i = 0; i < kVerificationAttempts; ++i) {
        const auto loaded = FindModule(pid, fullPath, true, process.get());
        if (loaded.base) return {true, ERROR_SUCCESS, "DLL loaded"};
        if (loaded.error == ERROR_ACCESS_DENIED || loaded.error == ERROR_INVALID_ADDRESS)
            return {true, ERROR_SUCCESS, "LoadLibraryW completed; module list hidden by protection"};
        if (loaded.error != ERROR_MOD_NOT_FOUND)
            return Failure(loaded.error, "Verify loaded DLL path");
        Sleep(kVerificationIntervalMs);
    }
    return Failure(ERROR_MOD_NOT_FOUND, "LoadLibraryW completed but requested DLL was not loaded; check dependencies and DllMain");
}

} // namespace rr::loader

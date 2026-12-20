/* WmPort client — the delivery path for the protected launch.
 *
 * EAC strips PROCESS_VM_OPERATION and PROCESS_VM_WRITE from usermode handles to
 * ROB RUN.exe, so VirtualAllocEx/CreateRemoteThread fail with error 5. The
 * WmPort driver is mapped into the kernel by kd2.exe (BYOVD, no test signing),
 * which keeps DSE on and EAC bootable, and performs the same work through a
 * kernel handle.
 *
 * The wire contract lives in KernelDelivery/WmPort/wm.h. Every structure here
 * must stay byte-identical to it.
 */
#include <windows.h>
#include <winioctl.h>
#include <winternl.h>
#include <d3d11.h>
#include <dxgi.h>
#include <psapi.h>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "kernel_inject.h"

namespace rr::kernel {
namespace {

constexpr ULONG kWmType = 0x4C;
constexpr ULONG WmCtl(ULONG fn) { return (kWmType << 16) | (fn << 2); }

constexpr ULONG kIoRead = WmCtl(0x901);
constexpr ULONG kIoWrite = WmCtl(0x902);
constexpr ULONG kIoWritePhys = WmCtl(0x903);
constexpr ULONG kIoBase = WmCtl(0x904);
constexpr ULONG kIoPeb = WmCtl(0x905);
constexpr ULONG kIoBatch = WmCtl(0x906);
constexpr ULONG kIoAlloc = WmCtl(0x907);
constexpr ULONG kIoThread = WmCtl(0x908);
constexpr ULONG kIoProtect = WmCtl(0x909);
constexpr ULONG kIoFree = WmCtl(0x90A);
constexpr ULONG kIoUnload = WmCtl(0x90B);
constexpr ULONG kIoVQuery = WmCtl(0x90C);

constexpr ULONG kMaxTransfer = 0x10000;
constexpr ULONG kBatchMax = 64;
constexpr ULONG kAllocCap = 0x2000000;

// Status block offsets, matching KernelDelivery/mapper/rr_mapper.h.
constexpr uint64_t kStatusState = 0;
constexpr uint64_t kStatusResult = 4;
constexpr uint64_t kStatusHookPresent = 8;
constexpr uint64_t kStatusHookResize = 16;

#pragma pack(push, 1)
struct Packet {
    ULONG key;
    ULONG size;
    ULONG pid;
    ULONG pad;
    ULONGLONG address;
};

struct AllocReq {
    ULONG key;
    ULONG pid;
    ULONG protect;
    ULONG pad;
    ULONGLONG size;
};

struct ThreadReq {
    ULONG key;
    ULONG pid;
    ULONGLONG start;
    ULONGLONG parameter;
    ULONG flags;
    ULONG pad;
};

struct FreeReq {
    ULONG key;
    ULONG pid;
    ULONG pad;
    ULONG pad2;
    ULONGLONG address;
};

struct VQueryReq {
    ULONG key;
    ULONG pid;
    ULONGLONG address;
};

struct VQueryResp {
    ULONGLONG base;
    ULONGLONG regionSize;
    ULONG state;
    ULONG protect;
    ULONG type;
    ULONG pad;
};

struct BatchItem {
    ULONG offset;
    ULONG size;
    ULONGLONG address;
};

struct BatchReq {
    ULONG key;
    ULONG count;
    ULONG total;
    ULONG pid;
    BatchItem items[kBatchMax];
};
#pragma pack(pop)

#ifndef RTL_CONSTANT_STRING
#define RTL_CONSTANT_STRING(s) { sizeof(s) - sizeof((s)[0]), sizeof(s), (PWSTR)s }
#endif

using NtCreateFileFn = NTSTATUS(WINAPI*)(PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES,
                                        PIO_STATUS_BLOCK, PLARGE_INTEGER, ULONG,
                                        ULONG, ULONG, ULONG, PVOID, ULONG);
using NtDeviceIoControlFileFn = NTSTATUS(WINAPI*)(HANDLE, HANDLE, PVOID, PVOID,
                                                 PIO_STATUS_BLOCK, ULONG, PVOID,
                                                 ULONG, PVOID, ULONG);

class Device {
public:
    ~Device() { Close(); }

    long lastStatus_ = 0;

    bool Open() {
        if (handle_) return true;

        HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
        auto createFile = reinterpret_cast<NtCreateFileFn>(
            GetProcAddress(ntdll, "NtCreateFile"));
        ioctl_ = reinterpret_cast<NtDeviceIoControlFileFn>(
            GetProcAddress(ntdll, "NtDeviceIoControlFile"));
        if (!createFile || !ioctl_) { Close(); return false; }

        DWORD bootId = 0;
        if (!ReadBootId(&bootId)) { Close(); return false; }
        key_ = MixKey(bootId ^ 0x7E4B29D5UL);

        wchar_t token[17] = {};
        MakeNameToken(bootId, token);
        for (int n = 9; n >= 0 && !handle_; --n) {
            wchar_t name[64] = {};
            if (n == 0) std::swprintf(name, 64, L"\\Device\\%s", token);
            else std::swprintf(name, 64, L"\\Device\\%s%d", token, n);
            UNICODE_STRING unicode{};
            unicode.Buffer = name;
            unicode.Length = static_cast<USHORT>(std::wcslen(name) * sizeof(wchar_t));
            unicode.MaximumLength = static_cast<USHORT>(unicode.Length + sizeof(wchar_t));

            OBJECT_ATTRIBUTES attributes{};
            InitializeObjectAttributes(&attributes, &unicode, OBJ_CASE_INSENSITIVE,
                                       nullptr, nullptr);
            IO_STATUS_BLOCK ios{};
            HANDLE candidate = nullptr;
            const NTSTATUS status = createFile(&candidate,
                                                 GENERIC_READ | GENERIC_WRITE,
                                                 &attributes, &ios, nullptr, 0,
                                                 FILE_SHARE_READ | FILE_SHARE_WRITE,
                                                 FILE_OPEN, 0, nullptr, 0);
            if (status >= 0 && candidate) handle_ = candidate;
            else if (status == static_cast<NTSTATUS>(0xC0000022L)) { // STATUS_ACCESS_DENIED (previous handle closing)
                lastStatus_ = status;
                Sleep(40);
                NTSTATUS retry = createFile(&candidate,
                                            GENERIC_READ | GENERIC_WRITE,
                                            &attributes, &ios, nullptr, 0,
                                            FILE_SHARE_READ | FILE_SHARE_WRITE,
                                            FILE_OPEN, 0, nullptr, 0);
                if (retry >= 0 && candidate) handle_ = candidate;
            }
        }
        if (!handle_) { Close(); return false; }
        return KeyWorks();
    }

    void Close() {
        if (handle_) { ::CloseHandle(handle_); handle_ = nullptr; }
        ioctl_ = nullptr;
        key_ = 0;
    }

    bool valid() const { return handle_ && ioctl_ && key_; }
    ULONG key() const { return key_; }

    bool Read(ULONG pid, uint64_t address, void* out, ULONG size) {
        if (!valid() || !out || size == 0 || size > kMaxTransfer) return false;
        Packet packet{};
        packet.key = key_;
        packet.size = size;
        packet.pid = pid;
        packet.address = address;

        IO_STATUS_BLOCK ios{};
        const NTSTATUS status = ioctl_(handle_, nullptr, nullptr, nullptr, &ios,
                                       kIoRead, &packet, sizeof(packet), out, size);
        return status >= 0 && ios.Information == size;
    }

    bool Write(ULONG pid, uint64_t address, const void* in, ULONG size) {
        if (!valid() || !in || size == 0 || size > kMaxTransfer) return false;

        std::vector<uint8_t> buffer(sizeof(Packet) + size);
        Packet* packet = reinterpret_cast<Packet*>(buffer.data());
        packet->key = key_;
        packet->size = size;
        packet->pid = pid;
        packet->address = address;
        std::memcpy(buffer.data() + sizeof(Packet), in, size);

        uint64_t unused = 0;
        IO_STATUS_BLOCK ios{};
        const NTSTATUS status = ioctl_(handle_, nullptr, nullptr, nullptr, &ios,
                                       kIoWrite, buffer.data(),
                                       static_cast<ULONG>(buffer.size()),
                                       &unused, sizeof(unused));
        return status >= 0;
    }

    // Same packet shape as Write, but the driver goes through the physical
    // page instead of MmCopyVirtualMemory, so a read-only image PTE (the DXGI
    // vtable page) can be patched without a protection change.
    bool WritePhysical(ULONG pid, uint64_t address, const void* in, ULONG size) {
        if (!valid() || !in || size == 0 || size > kMaxTransfer) return false;

        std::vector<uint8_t> buffer(sizeof(Packet) + size);
        Packet* packet = reinterpret_cast<Packet*>(buffer.data());
        packet->key = key_;
        packet->size = size;
        packet->pid = pid;
        packet->address = address;
        std::memcpy(buffer.data() + sizeof(Packet), in, size);

        uint64_t unused = 0;
        IO_STATUS_BLOCK ios{};
        const NTSTATUS status = ioctl_(handle_, nullptr, nullptr, nullptr, &ios,
                                       kIoWritePhys, buffer.data(),
                                       static_cast<ULONG>(buffer.size()),
                                       &unused, sizeof(unused));
        lastStatus_ = status;
        return status >= 0;
    }

    // Last NTSTATUS from a driver call, for diagnostics that need to name the
    // exact failure instead of guessing between a bad page and a bad ioctl.
    long lastStatus() const { return lastStatus_; }

    bool Alloc(ULONG pid, uint64_t size, ULONG protect, uint64_t* out) {
        *out = 0;
        if (!valid() || size == 0 || size > kAllocCap) return false;

        AllocReq request{};
        request.key = key_;
        request.pid = pid;
        request.protect = protect;
        request.size = size;

        uint64_t result = 0;
        IO_STATUS_BLOCK ios{};
        const NTSTATUS status = ioctl_(handle_, nullptr, nullptr, nullptr, &ios,
                                       kIoAlloc, &request, sizeof(request),
                                       &result, sizeof(result));
        if (status < 0 || ios.Information != sizeof(result) || !result) return false;
        *out = result;
        return true;
    }

    bool Protect(ULONG pid, uint64_t address, uint64_t size, ULONG protect,
                 ULONG* oldProtect) {
        *oldProtect = 0;
        if (!valid() || !address || !size) return false;

        struct ProtectReq {
            ULONG key;
            ULONG pid;
            ULONG protect;
            ULONG pad;
            uint64_t address;
            uint64_t size;
        } request{};
        request.key = key_;
        request.pid = pid;
        request.protect = protect;
        request.address = address;
        request.size = size;

        ULONG previous = 0;
        IO_STATUS_BLOCK ios{};
        const NTSTATUS status = ioctl_(handle_, nullptr, nullptr, nullptr, &ios,
                                       kIoProtect, &request, sizeof(request),
                                       &previous, sizeof(previous));
        if (status < 0 || ios.Information != sizeof(previous)) return false;
        *oldProtect = previous;
        return true;
    }

    bool BatchRead(ULONG pid, const BatchItem* items, ULONG count,
                   std::vector<uint8_t>* outBuffer, ULONG totalBytes,
                   uint8_t* outStatus) {
        if (!valid() || !items || count == 0 || count > kBatchMax ||
            !outBuffer || totalBytes == 0 ||
            totalBytes > kMaxTransfer - count) {
            return false;
        }
        const ULONG replyBytes = totalBytes + count;
        std::vector<uint8_t> ioBuf((std::max)(sizeof(BatchReq), static_cast<size_t>(replyBytes)), 0);
        BatchReq* req = reinterpret_cast<BatchReq*>(ioBuf.data());
        req->key = key_;
        req->count = count;
        req->total = totalBytes;
        req->pid = pid;
        std::memcpy(req->items, items, count * sizeof(BatchItem));

        IO_STATUS_BLOCK ios{};
        const NTSTATUS status = ioctl_(handle_, nullptr, nullptr, nullptr, &ios,
                                       kIoBatch, ioBuf.data(), sizeof(BatchReq),
                                       ioBuf.data(), replyBytes);
        lastStatus_ = status;
        if (status < 0 || ios.Information != replyBytes) return false;
        outBuffer->assign(ioBuf.begin(), ioBuf.begin() + totalBytes);
        if (outStatus) std::memcpy(outStatus, ioBuf.data() + totalBytes, count);
        return true;
    }

    bool Free(ULONG pid, uint64_t address) {
        if (!valid() || !address) return false;
        FreeReq request{};
        request.key = key_;
        request.pid = pid;
        request.address = address;
        uint64_t unused = 0;
        IO_STATUS_BLOCK ios{};
        const NTSTATUS status = ioctl_(handle_, nullptr, nullptr, nullptr, &ios,
                                       kIoFree, &request, sizeof(request),
                                       &unused, sizeof(unused));
        lastStatus_ = status;
        return status >= 0;
    }

    // Ask the driver to make its \Device and \Driver objects temporary and
    // delete the device object once this handle closes in Close().
    bool RequestUnload() {
        if (!valid()) return false;
        Packet packet{};
        packet.key = key_;
        uint64_t unused = 0;
        IO_STATUS_BLOCK ios{};
        const NTSTATUS status = ioctl_(handle_, nullptr, nullptr, nullptr, &ios,
                                       kIoUnload, &packet, sizeof(packet),
                                       &unused, sizeof(unused));
        return status >= 0;
    }

    bool StartThread(ULONG pid, uint64_t start, uint64_t parameter, ULONG* threadId) {
        *threadId = 0;
        if (!valid() || !start) return false;

        ThreadReq request{};
        request.key = key_;
        request.pid = pid;
        request.start = start;
        request.parameter = parameter;

        ULONG tid = 0;
        IO_STATUS_BLOCK ios{};
        const NTSTATUS status = ioctl_(handle_, nullptr, nullptr, nullptr, &ios,
                                       kIoThread, &request, sizeof(request),
                                       &tid, sizeof(tid));
        if (status < 0 || ios.Information != sizeof(tid) || !tid) return false;
        *threadId = tid;
        return true;
    }

    bool Peb(ULONG pid, uint64_t* out) {
        *out = 0;
        if (!valid()) return false;
        Packet packet{};
        packet.key = key_;
        packet.pid = pid;

        uint64_t result = 0;
        IO_STATUS_BLOCK ios{};
        const NTSTATUS status = ioctl_(handle_, nullptr, nullptr, nullptr, &ios,
                                       kIoPeb, &packet, sizeof(packet),
                                       &result, sizeof(result));
        if (status < 0 || ios.Information != sizeof(result) || !result) return false;
        *out = result;
        return true;
    }

    bool QueryMem(ULONG pid, uint64_t address, VQueryResp* out) {
        if (!out) return false;
        *out = {};
        if (!valid()) return false;
        VQueryReq request{};
        request.key = key_;
        request.pid = pid;
        request.address = address;
        IO_STATUS_BLOCK ios{};
        const NTSTATUS status = ioctl_(handle_, nullptr, nullptr, nullptr, &ios,
                                       kIoVQuery, &request, sizeof(request),
                                       out, sizeof(*out));
        return status >= 0 && ios.Information == sizeof(*out) && out->regionSize > 0;
    }

private:
    // Mirrors WmComputeKey() in wm_drv.c: SplitMix64 finaliser over the machine
    // BootId XOR the shared salt. Deriving it here means the driver never has
    // to write a key (or create any registry key) for the client to read.
    static ULONG Mix(ULONG seed) {
        uint64_t z = static_cast<uint64_t>(seed) + 0x9E3779B97F4A7C15ULL;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        z ^= z >> 31;
        return static_cast<ULONG>(z ^ (z >> 32));
    }

    static ULONG MixKey(ULONG seed) {
        const ULONG mixed = Mix(seed);
        return mixed ? mixed : 0x6C2D91E7UL;
    }

    // Mirrors WmMakeNameToken() in wm_drv.c.
    static void MakeNameToken(ULONG bootId, wchar_t out[17]) {
        static const wchar_t kHex[] = L"0123456789ABCDEF";
        static const wchar_t kPrefix[] = L"WmiData_";
        for (int i = 0; i < 8; ++i) out[i] = kPrefix[i];
        const ULONG value = Mix(bootId ^ 0xC38F5A17UL);
        for (int i = 0; i < 8; ++i)
            out[8 + i] = kHex[(value >> (28 - i * 4)) & 0xF];
        out[16] = L'\0';
    }

    static bool ReadBootId(DWORD* out) {
        *out = 0;
        HKEY key = nullptr;
        if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
                L"SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Memory Management\\PrefetchParameters",
                0, KEY_READ, &key) != ERROR_SUCCESS) {
            return false;
        }
        DWORD bootId = 0;
        DWORD size = sizeof(bootId);
        DWORD type = 0;
        const LONG result = RegQueryValueExW(key, L"BootId", nullptr, &type,
                                             reinterpret_cast<LPBYTE>(&bootId), &size);
        RegCloseKey(key);
        if (result != ERROR_SUCCESS || type != REG_DWORD || size != sizeof(bootId) || bootId == 0)
            return false;
        *out = bootId;
        return true;
    }

    // An aborted mapping can leave a key behind that belongs to an image which
    // never created its device. Prove the key by reading one word of our own
    // process before trusting it.
    bool KeyWorks() {
        volatile uint32_t probe = 0x5A5A1234u;
        uint32_t echo = 0;
        if (!Read(GetCurrentProcessId(), reinterpret_cast<uint64_t>(&probe),
                  &echo, sizeof(echo))) {
            return false;
        }
        return echo == probe;
    }

    HANDLE handle_ = nullptr;
    NtDeviceIoControlFileFn ioctl_ = nullptr;
    ULONG key_ = 0;
};

Device& Shared() {
    static Device device;
    return device;
}

bool ReadPointer(Device& device, ULONG pid, uint64_t address, uint64_t* out) {
    *out = 0;
    if (!device.Read(pid, address, out, sizeof(*out))) return false;
    return *out >= 0x10000ULL && *out < 0x00007FFFFFFFFFFFULL;
}

// PEB +0x18 Ldr, Ldr +0x10 InLoadOrderModuleList, entry +0x00 Flink,
// entry +0x30 DllBase, entry +0x58 BaseDllName (counted UNICODE_STRING).
bool RemoteModuleBase(Device& device, ULONG pid, const wchar_t* wanted, uint64_t* out) {
    *out = 0;
    uint64_t peb = 0;
    if (!device.Peb(pid, &peb)) return false;

    uint64_t ldr = 0;
    if (!ReadPointer(device, pid, peb + 0x18, &ldr)) return false;

    const uint64_t head = ldr + 0x10;
    uint64_t entry = 0;
    if (!ReadPointer(device, pid, head, &entry)) return false;

    for (int i = 0; i < 512; ++i) {
        if (entry == head) break;

        // Read Flink (+0x00), DllBase (+0x30), BaseDllName (+0x58) in a single IOCTL.
        uint8_t row[0x70]{};
        if (!device.Read(pid, entry, row, sizeof(row))) break;

        uint64_t next = 0;
        uint64_t dllBase = 0;
        uint16_t nameLen = 0;
        uint64_t nameBuf = 0;
        std::memcpy(&next, row + 0x00, sizeof(next));
        std::memcpy(&dllBase, row + 0x30, sizeof(dllBase));
        std::memcpy(&nameLen, row + 0x58, sizeof(nameLen));
        std::memcpy(&nameBuf, row + 0x60, sizeof(nameBuf));

        if (nameLen > 0 && nameLen < 512 && nameBuf >= 0x10000ULL && nameBuf < 0x00007FFFFFFFFFFFULL) {
            wchar_t text[256] = {};
            size_t chars = nameLen / sizeof(wchar_t);
            if (chars > 255) chars = 255;
            if (device.Read(pid, nameBuf, text, static_cast<ULONG>(chars * sizeof(wchar_t)))) {
                if (_wcsicmp(text, wanted) == 0) {
                    if (dllBase >= 0x10000ULL && dllBase < 0x00007FFFFFFFFFFFULL) {
                        *out = dllBase;
                        return true;
                    }
                    return false;
                }
            }
        }

        if (next < 0x10000ULL || next >= 0x00007FFFFFFFFFFFULL) break;
        entry = next;
    }
    return false;
}

bool RemoteExport(Device& device, ULONG pid, uint64_t moduleBase, const char* wanted,
                  uint64_t* out) {
    *out = 0;
    if (!wanted || !*wanted) return false;

    uint32_t peOffset = 0;
    if (!device.Read(pid, moduleBase + 0x3C, &peOffset, sizeof(peOffset))) return false;
    const uint64_t nt = moduleBase + peOffset;

    // Magic (+0x00) and IMAGE_DIRECTORY_ENTRY_EXPORT (+0x70..+0x78) in one read.
    uint8_t optHdr[0x78]{};
    if (!device.Read(pid, nt + 0x18, optHdr, sizeof(optHdr))) return false;
    uint16_t magic = 0;
    uint32_t exportRva = 0;
    uint32_t exportSize = 0;
    std::memcpy(&magic, optHdr, sizeof(magic));
    std::memcpy(&exportRva, optHdr + 0x70, sizeof(exportRva));
    std::memcpy(&exportSize, optHdr + 0x74, sizeof(exportSize));
    if (magic != 0x20B || !exportRva || !exportSize) return false;

    // Entire IMAGE_EXPORT_DIRECTORY (0x28 bytes) in one read.
    uint8_t dirBuf[0x28]{};
    if (!device.Read(pid, moduleBase + exportRva, dirBuf, sizeof(dirBuf))) return false;
    uint32_t nameCount = 0;
    uint32_t functionsRva = 0;
    uint32_t namesRva = 0;
    uint32_t ordinalsRva = 0;
    std::memcpy(&nameCount, dirBuf + 0x18, sizeof(nameCount));
    std::memcpy(&functionsRva, dirBuf + 0x1C, sizeof(functionsRva));
    std::memcpy(&namesRva, dirBuf + 0x20, sizeof(namesRva));
    std::memcpy(&ordinalsRva, dirBuf + 0x24, sizeof(ordinalsRva));
    if (nameCount == 0 || nameCount > 65536) return false;

    // Bulk read the AddressOfNames RVA array instead of reading 1 RVA per export.
    std::vector<uint32_t> nameRvas(nameCount);
    uint8_t* rawNames = reinterpret_cast<uint8_t*>(nameRvas.data());
    size_t remaining = static_cast<size_t>(nameCount) * sizeof(uint32_t);
    uint64_t srcAddr = moduleBase + namesRva;
    while (remaining > 0) {
        const ULONG chunk = static_cast<ULONG>((std::min)(remaining, static_cast<size_t>(kMaxTransfer)));
        if (!device.Read(pid, srcAddr, rawNames, chunk)) return false;
        rawNames += chunk;
        srcAddr += chunk;
        remaining -= chunk;
    }

    auto resolveAtIndex = [&](uint32_t index) -> bool {
        uint16_t ordinal = 0;
        if (!device.Read(pid, moduleBase + ordinalsRva + static_cast<uint64_t>(index) * 2,
                         &ordinal, sizeof(ordinal))) {
            return false;
        }
        uint32_t functionRva = 0;
        if (!device.Read(pid, moduleBase + functionsRva + static_cast<uint64_t>(ordinal) * 4,
                         &functionRva, sizeof(functionRva)) || !functionRva) {
            return false;
        }
        *out = moduleBase + functionRva;
        return true;
    };

    // Standard PE export name tables are sorted lexicographically; binary search
    // cuts ~1600 export probes down to ~11 reads.
    uint32_t lo = 0;
    uint32_t hi = nameCount;
    while (lo < hi) {
        const uint32_t mid = lo + (hi - lo) / 2;
        const uint32_t nameRva = nameRvas[mid];
        if (!nameRva) break;
        char text[128] = {};
        if (!device.Read(pid, moduleBase + nameRva, text, sizeof(text) - 1)) break;
        text[sizeof(text) - 1] = '\0';
        const int cmp = std::strcmp(text, wanted);
        if (cmp == 0) return resolveAtIndex(mid);
        if (cmp < 0) lo = mid + 1;
        else hi = mid;
    }

    // Fallback linear probe if a module has an unsorted export name table.
    for (uint32_t i = 0; i < nameCount; ++i) {
        if (!nameRvas[i]) continue;
        char text[128] = {};
        if (!device.Read(pid, moduleBase + nameRvas[i], text, sizeof(text) - 1)) continue;
        text[sizeof(text) - 1] = '\0';
        if (std::strcmp(text, wanted) == 0) return resolveAtIndex(i);
    }
    return false;
}

InjectOutcome Fail(DWORD error, const char* stage) {
    return {false, error, stage, 0, 0};
}

bool ReadWholeFile(const std::wstring& path, std::vector<uint8_t>* out) {
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ,
                              nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{};
    if (!GetFileSizeEx(file, &size) || size.QuadPart <= 0 ||
        size.QuadPart > 0x4000000) {
        CloseHandle(file);
        return false;
    }
    out->resize(static_cast<size_t>(size.QuadPart));
    DWORD read = 0;
    const bool ok = ReadFile(file, out->data(), static_cast<DWORD>(out->size()),
                             &read, nullptr) && read == out->size();
    CloseHandle(file);
    return ok;
}

uint32_t RvaToOffset(const std::vector<uint8_t>& image, uint32_t rva) {
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(image.data());
    if (image.size() < sizeof(IMAGE_DOS_HEADER) || dos->e_magic != IMAGE_DOS_SIGNATURE)
        return 0;
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(image.data() + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return 0;
    const auto* sections = reinterpret_cast<const IMAGE_SECTION_HEADER*>(
        reinterpret_cast<const uint8_t*>(&nt->OptionalHeader) +
        nt->FileHeader.SizeOfOptionalHeader);
    for (unsigned short i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        const uint32_t va = sections[i].VirtualAddress;
        const uint32_t span = std::max(sections[i].Misc.VirtualSize,
                                       sections[i].SizeOfRawData);
        if (rva >= va && rva < va + span) {
            return sections[i].PointerToRawData + (rva - va);
        }
    }
    return rva < nt->OptionalHeader.SizeOfHeaders ? rva : 0;
}

uint64_t MapperExport(const std::vector<uint8_t>& image, const char* wanted) {
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(image.data());
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(image.data() + dos->e_lfanew);
    const auto& directory = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (!directory.Size || !directory.VirtualAddress) return 0;
    const uint32_t at = RvaToOffset(image, directory.VirtualAddress);
    if (!at) return 0;
    const auto* table = reinterpret_cast<const IMAGE_EXPORT_DIRECTORY*>(image.data() + at);
    const auto* names = reinterpret_cast<const uint32_t*>(
        image.data() + RvaToOffset(image, table->AddressOfNames));
    const auto* ordinals = reinterpret_cast<const uint16_t*>(
        image.data() + RvaToOffset(image, table->AddressOfNameOrdinals));
    const auto* functions = reinterpret_cast<const uint32_t*>(
        image.data() + RvaToOffset(image, table->AddressOfFunctions));
    for (unsigned long i = 0; i < table->NumberOfNames; ++i) {
        const char* name = reinterpret_cast<const char*>(
            image.data() + RvaToOffset(image, names[i]));
        if (name && std::strcmp(name, wanted) == 0)
            return functions[ordinals[i]];
    }
    return 0;
}

bool WriteAll(Device& device, ULONG pid, uint64_t address,
              const uint8_t* data, size_t size) {
    while (size) {
        const ULONG chunk = static_cast<ULONG>(std::min<size_t>(size, 0x8000));
        if (!device.Write(pid, address, data, chunk)) return false;
        address += chunk;
        data += chunk;
        size -= chunk;
    }
    return true;
}

// Layout must match KernelDelivery/mapper/rr_mapper.h byte for byte.
#pragma pack(push, 1)
struct MapperHandoff {
    uint64_t magic;
    uint64_t internalImage;
    uint32_t internalSize;
    uint64_t pathAddress;
    uint64_t initName;
    uint64_t sleepAddress;
    uint8_t sleepOriginal[16];
    uint32_t sleepLength;
    uint32_t flags;
    uint64_t mapperBase;
    uint64_t realPresent;
    uint64_t vtableSlot;
    uint64_t hookPresent;
    uint64_t hookResize;
    uint32_t state;
    uint32_t result;
};
#pragma pack(pop)

// What StageMapper leaves behind in the target, for whichever launcher runs.
struct Staged {
    uint64_t mapperBase = 0;
    uint64_t entry = 0;
    uint64_t handoffAddress = 0;
    uint64_t blob = 0;
    uint64_t sleep = 0;
    uint8_t sleepOriginal[16]{};
    uint32_t sleepLength = 0;
};

} // namespace

InjectOutcome StageMapper(DWORD pid,
                          const std::wstring& mapperPath,
                          const std::wstring& internalPath,
                          uint32_t handoffFlags,
                          Staged* out) {
    if (!pid || mapperPath.empty() || internalPath.empty())
        return Fail(ERROR_INVALID_PARAMETER, "Mapper paths are empty");

    std::vector<uint8_t> mapperImage;
    std::vector<uint8_t> internalImage;
    if (!ReadWholeFile(mapperPath, &mapperImage))
        return Fail(ERROR_FILE_NOT_FOUND, "Read rr_mapper.dll");
    if (!ReadWholeFile(internalPath, &internalImage))
        return Fail(ERROR_FILE_NOT_FOUND, "Read RobRunInternal.dll");

    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(mapperImage.data());
    if (mapperImage.size() < sizeof(IMAGE_DOS_HEADER) ||
        dos->e_magic != IMAGE_DOS_SIGNATURE)
        return Fail(ERROR_BAD_EXE_FORMAT, "Mapper DOS header");
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(
        mapperImage.data() + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE)
        return Fail(ERROR_BAD_EXE_FORMAT, "Mapper NT header");

    const uint64_t preferred = nt->OptionalHeader.ImageBase;
    const uint64_t imageSize = nt->OptionalHeader.SizeOfImage;
    const uint64_t entryRva = MapperExport(mapperImage, "MapAndInit");
    if (!entryRva) return Fail(ERROR_PROC_NOT_FOUND, "Mapper MapAndInit export");

    Device& device = Shared();
    if (!device.Open())
        return Fail(ERROR_FILE_NOT_FOUND, "kernel transport not reachable");

    uint64_t mapperBase = 0;
    if (!device.Alloc(pid, imageSize, PAGE_READWRITE, &mapperBase))
        return Fail(ERROR_NOT_ENOUGH_MEMORY, "Allocate mapper image in target");
    {
        const int64_t delta = static_cast<int64_t>(mapperBase) - static_cast<int64_t>(preferred);
        if (delta) {
            const auto& directory =
                nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
            if (directory.Size && directory.VirtualAddress) {
                uint32_t at = RvaToOffset(mapperImage, directory.VirtualAddress);
                auto* block = reinterpret_cast<IMAGE_BASE_RELOCATION*>(mapperImage.data() + at);
                const uint8_t* end = mapperImage.data() + at + directory.Size;
                while (reinterpret_cast<const uint8_t*>(block) < end && block->SizeOfBlock) {
                    const uint16_t* entries =
                        reinterpret_cast<const uint16_t*>(block + 1);
                    const uint32_t count =
                        (block->SizeOfBlock - sizeof(IMAGE_BASE_RELOCATION)) / sizeof(uint16_t);
                    for (uint32_t i = 0; i < count; ++i) {
                        if ((entries[i] >> 12) == IMAGE_REL_BASED_DIR64) {
                            auto* slot = reinterpret_cast<uint64_t*>(
                                mapperImage.data() +
                                RvaToOffset(mapperImage, block->VirtualAddress +
                                                         (entries[i] & 0x0FFF)));
                            if (slot) *slot += static_cast<uint64_t>(delta);
                        }
                    }
                    block = reinterpret_cast<IMAGE_BASE_RELOCATION*>(
                        reinterpret_cast<uint8_t*>(block) + block->SizeOfBlock);
                }
            }
        }
    }

    const auto* sections = reinterpret_cast<const IMAGE_SECTION_HEADER*>(
        reinterpret_cast<const uint8_t*>(&nt->OptionalHeader) +
        nt->FileHeader.SizeOfOptionalHeader);
    if (!WriteAll(device, pid, mapperBase, mapperImage.data(),
                  nt->OptionalHeader.SizeOfHeaders))
        return Fail(ERROR_WRITE_FAULT, "Write mapper headers");
    for (unsigned short i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        const auto& section = sections[i];
        if (!section.SizeOfRawData || !section.PointerToRawData) continue;
        if (!WriteAll(device, pid, mapperBase + section.VirtualAddress,
                      mapperImage.data() + section.PointerToRawData,
                      section.SizeOfRawData))
            return Fail(ERROR_WRITE_FAULT, "Write mapper section");
    }

    // Resolve the mapper's IAT from this process. System DLLs share one
    // session-wide base, so the addresses are valid in the game as well.
    const auto& importDirectory =
        nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (importDirectory.Size && importDirectory.VirtualAddress) {
        const uint32_t importOffset = RvaToOffset(mapperImage, importDirectory.VirtualAddress);
        auto* imports = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(
            mapperImage.data() + importOffset);
        for (; imports->Name; ++imports) {
            const char* name = reinterpret_cast<const char*>(
                mapperImage.data() + RvaToOffset(mapperImage, imports->Name));
            HMODULE module = LoadLibraryA(name);
            if (!module) return Fail(ERROR_MOD_NOT_FOUND, "Resolve mapper import DLL");
            uint64_t thunkRva = imports->OriginalFirstThunk
                ? imports->OriginalFirstThunk : imports->FirstThunk;
            uint64_t iatRva = imports->FirstThunk;
            for (;;) {
                uint32_t thunkOffset = RvaToOffset(mapperImage, static_cast<uint32_t>(thunkRva));
                uint32_t iatOffset = RvaToOffset(mapperImage, static_cast<uint32_t>(iatRva));
                if (!thunkOffset || !iatOffset) break;
                const uint64_t thunk = *reinterpret_cast<const uint64_t*>(
                    mapperImage.data() + thunkOffset);
                if (!thunk) break;
                void* resolved = nullptr;
                if (thunk & (1ULL << 63)) {
                    resolved = GetProcAddress(module,
                        reinterpret_cast<LPCSTR>(static_cast<uintptr_t>(thunk & 0xFFFF)));
                } else {
                    const uint32_t nameOffset = RvaToOffset(mapperImage, static_cast<uint32_t>(thunk));
                    const auto* byName = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(
                        mapperImage.data() + nameOffset);
                    resolved = GetProcAddress(module, byName->Name);
                }
                if (!resolved) return Fail(ERROR_PROC_NOT_FOUND, "Resolve mapper import");
                if (!device.Write(pid, mapperBase + iatRva, &resolved, sizeof(resolved)))
                    return Fail(ERROR_WRITE_FAULT, "Write mapper IAT");
                thunkRva += sizeof(uint64_t);
                iatRva += sizeof(uint64_t);
            }
        }
    }

    // Lock the mapper image down to the protections its own section table
    // declares BEFORE arming anything that executes it. Leaving the whole
    // 0x1E000-byte allocation PAGE_EXECUTE_READWRITE made the mapper the most
    // obvious private RWX VAD in the target process.
    {
        const uint64_t headerBytes =
            (static_cast<uint64_t>(nt->OptionalHeader.SizeOfHeaders) + 0xFFF) & ~0xFFFULL;
        ULONG ignored = 0;
        if (headerBytes && !device.Protect(pid, mapperBase, headerBytes, PAGE_READONLY, &ignored))
            return Fail(ERROR_ACCESS_DENIED, "Protect mapper headers");
        for (unsigned short i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
            const auto& section = sections[i];
            const uint64_t size = section.Misc.VirtualSize
                ? section.Misc.VirtualSize : section.SizeOfRawData;
            if (!size) continue;
            const uint64_t aligned = (size + 0xFFF) & ~0xFFFULL;
            const bool exec = (section.Characteristics & IMAGE_SCN_MEM_EXECUTE) != 0;
            const bool write = (section.Characteristics & IMAGE_SCN_MEM_WRITE) != 0;
            DWORD protect = PAGE_READONLY;
            if (exec) protect = PAGE_EXECUTE_READ;
            else if (write) protect = PAGE_READWRITE;
            if (!device.Protect(pid, mapperBase + section.VirtualAddress, aligned, protect, &ignored))
                return Fail(ERROR_ACCESS_DENIED, "Protect mapper section");
        }
    }

    const char initName[] = "";

    // The mapper scrubs SizeOfImage bytes from the raw blob after mapping, so
    // the allocation must cover the mapped image size, not just the file size.
    uint32_t mappedImageSize = static_cast<uint32_t>(internalImage.size());
    if (internalImage.size() >= sizeof(IMAGE_DOS_HEADER)) {
        const auto* internalDos = reinterpret_cast<const IMAGE_DOS_HEADER*>(internalImage.data());
        if (internalDos->e_magic == IMAGE_DOS_SIGNATURE &&
            static_cast<size_t>(internalDos->e_lfanew) + sizeof(IMAGE_NT_HEADERS64) <= internalImage.size()) {
            const auto* internalNt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(
                internalImage.data() + internalDos->e_lfanew);
            if (internalNt->Signature == IMAGE_NT_SIGNATURE &&
                internalNt->OptionalHeader.SizeOfImage > mappedImageSize) {
                mappedImageSize = internalNt->OptionalHeader.SizeOfImage;
            }
        }
    }

    uint64_t blob = 0;
    if (!device.Alloc(pid, mappedImageSize, PAGE_READWRITE, &blob))
        return Fail(ERROR_NOT_ENOUGH_MEMORY, "Allocate internal blob");
    if (!WriteAll(device, pid, blob, internalImage.data(), internalImage.size()))
        return Fail(ERROR_WRITE_FAULT, "Write internal blob");
    SecureZeroMemory(internalImage.data(), internalImage.size());
    SecureZeroMemory(mapperImage.data(), mapperImage.size());

    uint64_t pathAddress = 0;
    uint64_t initNameAddress = 0;
    uint64_t handoffAddress = 0;
    const size_t pathBytes = (internalPath.size() + 1) * sizeof(wchar_t);
    if (!device.Alloc(pid, pathBytes + sizeof(initName) + sizeof(MapperHandoff) + 0x100,
                      PAGE_READWRITE, &pathAddress))
        return Fail(ERROR_NOT_ENOUGH_MEMORY, "Allocate handoff block");
    initNameAddress = pathAddress + 0x400;
    handoffAddress = initNameAddress + 0x100;
    if (!device.Write(pid, pathAddress, internalPath.c_str(), static_cast<ULONG>(pathBytes)))
        return Fail(ERROR_WRITE_FAULT, "Write internal path");
    if (!device.Write(pid, initNameAddress, initName, sizeof(initName)))
        return Fail(ERROR_WRITE_FAULT, "Write init name");

    // Resolve Sleep in the target, not in us. At very early injection the
    // target's kernel32 may not be mapped yet; retry briefly before falling
    // back to the session-wide local address.
    uint64_t remoteKernel32 = 0;
    for (int attempt = 0; attempt < 40 && !remoteKernel32; ++attempt) {
        RemoteModuleBase(device, pid, L"kernel32.dll", &remoteKernel32);
        if (!remoteKernel32) Sleep(25);
    }
    uint64_t sleep = 0;
    if (remoteKernel32)
        RemoteExport(device, pid, remoteKernel32, "Sleep", &sleep);
    if (!sleep) {
        HMODULE localKernel32 = GetModuleHandleW(L"kernel32.dll");
        sleep = reinterpret_cast<uint64_t>(GetProcAddress(localKernel32, "Sleep"));
    }
    if (!sleep) return Fail(ERROR_PROC_NOT_FOUND, "Resolve Sleep");

    uint8_t original[16]{};
    bool readSleep = false;
    for (int attempt = 0; attempt < 40 && !readSleep; ++attempt) {
        readSleep = device.Read(pid, sleep, original, sizeof(original));
        if (!readSleep) Sleep(25);
    }
    if (!readSleep) return Fail(ERROR_READ_FAULT, "Read original Sleep bytes");

    MapperHandoff handoff{};
    handoff.magic = 0x524D70314B434B55ULL;
    handoff.internalImage = blob;
    handoff.internalSize = static_cast<uint32_t>(internalImage.size());
    handoff.pathAddress = pathAddress;
    handoff.initName = initNameAddress;
    handoff.sleepAddress = sleep;
    std::memcpy(handoff.sleepOriginal, original, sizeof(original));
    handoff.sleepLength = sizeof(original);
    handoff.flags = handoffFlags;
    handoff.mapperBase = mapperBase;
    if (!device.Write(pid, handoffAddress, &handoff, sizeof(handoff)))
        return Fail(ERROR_WRITE_FAULT, "Write handoff");

    out->mapperBase = mapperBase;
    out->entry = mapperBase + entryRva;
    out->handoffAddress = handoffAddress;
    out->blob = blob;
    out->sleep = sleep;
    std::memcpy(out->sleepOriginal, original, sizeof(original));
    out->sleepLength = sizeof(original);

    return {true, ERROR_SUCCESS, "Manual map staged via kernel transport", blob, out->entry / 2};
}

} // namespace rr::kernel

namespace rr::kernel {

namespace {

struct DxgiProbe {
    uint64_t vtableRva = 0;
    uint64_t presentRva = 0;
    uint64_t resizeRva = 0;
};

DxgiProbe g_cachedProbe{};
bool g_cachedProbeValid = false;

// dxgi.dll maps at the same RVA in every process of the session, so the
// offsets of the shared IDXGISwapChain vtable and its Present slot transfer
// straight to the target. Probe once in this process instead of hard-coding
// a Windows build number.
bool ProbeDxgiVtable(DxgiProbe* out) {
    if (g_cachedProbeValid) {
        *out = g_cachedProbe;
        return true;
    }
    HMODULE dxgi = GetModuleHandleW(L"dxgi.dll");
    if (!dxgi) dxgi = LoadLibraryW(L"dxgi.dll");
    if (!dxgi) return false;

    MODULEINFO info{};
    if (!GetModuleInformation(GetCurrentProcess(), dxgi, &info, sizeof(info))) return false;
    const uintptr_t base = reinterpret_cast<uintptr_t>(info.lpBaseOfDll);
    const uintptr_t end = base + info.SizeOfImage;

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"SysDisplayHost";
    RegisterClassExW(&wc);
    HWND window = CreateWindowExW(0, wc.lpszClassName, L"", WS_OVERLAPPEDWINDOW,
                                  0, 0, 64, 64, nullptr, nullptr, wc.hInstance, nullptr);
    if (!window) {
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return false;
    }

    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 1;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = window;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    IDXGISwapChain* swapChain = nullptr;
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    D3D_FEATURE_LEVEL level{};
    const HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION,
        &sd, &swapChain, &device, &level, &context);

    bool ok = false;
    if (SUCCEEDED(hr) && swapChain) {
        void** vtable = *reinterpret_cast<void***>(swapChain);
        const uintptr_t vtableAddress = reinterpret_cast<uintptr_t>(vtable);
        const uintptr_t present = reinterpret_cast<uintptr_t>(vtable[8]);
        const uintptr_t resize = reinterpret_cast<uintptr_t>(vtable[13]);
        if (vtableAddress >= base && vtableAddress < end &&
            present >= base && present < end && resize >= base && resize < end) {
            out->vtableRva = vtableAddress - base;
            out->presentRva = present - base;
            out->resizeRva = resize - base;
            ok = true;
        }
    }

    if (context) context->Release();
    if (device) device->Release();
    if (swapChain) swapChain->Release();
    DestroyWindow(window);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
    if (ok) {
        g_cachedProbe = *out;
        g_cachedProbeValid = true;
    }
    return ok;
}

// Detour installed into vtable[8]. Saves the Present arguments, enters the
// mapper once, records its result and continues into the real Present. Every
// later frame falls straight through because the mapper is one-shot.
std::vector<uint8_t> BuildVtableStub(uint64_t entry, uint64_t handoff,
                                     uint64_t statusAddress, uint64_t realPresent) {
    (void)statusAddress; // kept in the signature for the call site's clarity
    std::vector<uint8_t> code;
    auto imm64 = [&code](uint8_t opcode, uint64_t value) {
        code.push_back(0x48);
        code.push_back(opcode);
        for (int i = 0; i < 8; ++i) code.push_back(static_cast<uint8_t>(value >> (8 * i)));
    };
    const auto emit = [&code](std::initializer_list<uint8_t> bytes) {
        code.insert(code.end(), bytes.begin(), bytes.end());
    };

    emit({0x48, 0x83, 0xEC, 0x58});              // sub rsp, 0x58
    emit({0x48, 0x89, 0x4C, 0x24, 0x30});        // mov [rsp+0x30], rcx
    emit({0x48, 0x89, 0x54, 0x24, 0x38});        // mov [rsp+0x38], rdx
    emit({0x4C, 0x89, 0x44, 0x24, 0x40});        // mov [rsp+0x40], r8
    imm64(0xB9, handoff);                        // mov rcx, handoff
    imm64(0xB8, entry);                          // mov rax, entry
    emit({0xFF, 0xD0});                          // call rax
    // The mapper publishes its own progress into the status block; the stub
    // used to stamp eax there afterwards and clobber the last real marker.
    emit({0x48, 0x8B, 0x4C, 0x24, 0x30});        // mov rcx, [rsp+0x30]
    emit({0x48, 0x8B, 0x54, 0x24, 0x38});        // mov rdx, [rsp+0x38]
    emit({0x4C, 0x8B, 0x44, 0x24, 0x40});        // mov r8, [rsp+0x40]
    emit({0x48, 0x83, 0xC4, 0x58});              // add rsp, 0x58
    imm64(0xB8, realPresent);                    // mov rax, realPresent
    emit({0xFF, 0xE0});                          // jmp rax
    return code;
}

std::vector<uint64_t> CollectProcessWindows(DWORD pid) {
    struct Ctx {
        DWORD pid;
        std::vector<uint64_t>* hwnds;
    };
    std::vector<uint64_t> result;
    Ctx ctx{pid, &result};
    EnumWindows([](HWND hwnd, LPARAM lp) -> BOOL {
        auto* c = reinterpret_cast<Ctx*>(lp);
        DWORD wpid = 0;
        GetWindowThreadProcessId(hwnd, &wpid);
        if (wpid == c->pid) c->hwnds->push_back(reinterpret_cast<uint64_t>(hwnd));
        return TRUE;
    }, reinterpret_cast<LPARAM>(&ctx));
    return result;
}

std::vector<uint64_t> FindTargetSwapChains(Device& device, DWORD pid, uint64_t expectedVptr) {
    std::vector<uint64_t> found;
    const auto hwnds = CollectProcessWindows(pid);
    if (hwnds.empty() || !expectedVptr) return found;

    const auto isPidHwnd = [&](uint64_t val) {
        for (uint64_t h : hwnds) if (h == val) return true;
        return false;
    };

    std::vector<uint8_t> chunk(kMaxTransfer);
    uint64_t cursor = 0x10000ULL;
    constexpr uint64_t kMaxUser = 0x00007FFFFFFE0000ULL;

    for (unsigned step = 0; step < 32768 && cursor < kMaxUser; ++step) {
        VQueryResp mbi{};
        if (!device.QueryMem(pid, cursor, &mbi)) break;
        const uint64_t regionEnd = mbi.base + mbi.regionSize;
        if (regionEnd <= cursor) break;
        cursor = regionEnd;

        if (mbi.state != MEM_COMMIT || mbi.type != MEM_PRIVATE || mbi.protect != PAGE_READWRITE)
            continue;
        if (mbi.regionSize < 0x1000 || mbi.regionSize > 32ULL * 1024 * 1024)
            continue;

        for (uint64_t off = 0; off < mbi.regionSize; off += kMaxTransfer) {
            const ULONG want = static_cast<ULONG>(
                (std::min<uint64_t>)(kMaxTransfer, mbi.regionSize - off));
            if (want < 0x100) break;
            if (!device.Read(pid, mbi.base + off, chunk.data(), want)) continue;

            for (ULONG pos = 0; pos + 8 <= want; pos += 8) {
                uint64_t val = 0;
                std::memcpy(&val, chunk.data() + pos, 8);
                if (val != expectedVptr) continue;

                const uint64_t objAddr = mbi.base + off + pos;
                std::vector<uint8_t> objBytes(0x400, 0);
                if (!device.Read(pid, objAddr, objBytes.data(), static_cast<ULONG>(objBytes.size())))
                    continue;
                bool matchedHwnd = false;
                for (size_t q = 8; q + 8 <= objBytes.size(); q += 8) {
                    uint64_t field = 0;
                    std::memcpy(&field, objBytes.data() + q, 8);
                    if (isPidHwnd(field)) { matchedHwnd = true; break; }
                }
                if (matchedHwnd) found.push_back(objAddr);
            }
        }
    }
    return found;
}

// Write one pointer into a live vtable slot. Preferred route is the physical
// page, which never asks the kernel to change a protection. Fallback is
// ZwProtectVirtualMemory through the driver, kept because a COW private page
// still presents the patched pointer to any in-process reader.
bool PatchSlot(Device& device, ULONG pid, uint64_t slot, uint64_t value, const char* what) {
    if (device.WritePhysical(pid, slot, &value, sizeof(value))) {
        std::printf("      %s: patched through physical page\n", what);
        return true;
    }
    const long physStatus = device.lastStatus_;

    const uint64_t page = slot & ~0xFFFULL;
    ULONG oldProtection = 0;
    if (!device.Protect(pid, page, 0x1000, PAGE_READWRITE, &oldProtection)) {
        std::printf("      %s: write-phys 0x%08lX, protect failed\n", what,
                    static_cast<unsigned long>(physStatus));
        return false;
    }
    const bool wrote = device.Write(pid, slot, &value, sizeof(value));
    ULONG ignored = 0;
    device.Protect(pid, page, 0x1000, oldProtection, &ignored);
    std::printf("      %s: %s (write-phys 0x%08lX)\n", what,
                wrote ? "patched through protect+write" : "write failed",
                static_cast<unsigned long>(physStatus));
    return wrote;
}

// Diagnostic: patch Present with a stub that only forwards to the real
// Present. If the game dies with this in place, the patch itself is the
// trigger and the mapper is not involved.
InjectOutcome VtableNoopTest(DWORD pid) {
    DxgiProbe probe{};
    if (!ProbeDxgiVtable(&probe))
        return Fail(ERROR_PROC_NOT_FOUND, "Probe dxgi Present vtable");

    Device& device = Shared();
    if (!device.Open()) return Fail(ERROR_FILE_NOT_FOUND, "kernel transport not reachable");
    uint64_t dxgiBase = 0;
    for (int attempt = 0; attempt < 1200 && !dxgiBase; ++attempt) {
        RemoteModuleBase(device, pid, L"dxgi.dll", &dxgiBase);
        if (!dxgiBase) Sleep(50);
    }
    if (!dxgiBase) return Fail(ERROR_MOD_NOT_FOUND, "dxgi.dll not loaded in target");

    const uint64_t vtable = dxgiBase + probe.vtableRva;
    uint64_t realPresent = 0;
    if (!device.Read(pid, vtable + 8 * 8, &realPresent, sizeof(realPresent)) || !realPresent)
        return Fail(ERROR_READ_FAULT, "Read live Present slot");

    std::vector<uint8_t> code;
    code.push_back(0x48);
    code.push_back(0xB8);
    for (int i = 0; i < 8; ++i) code.push_back(static_cast<uint8_t>(realPresent >> (8 * i)));
    code.push_back(0xFF);
    code.push_back(0xE0);

    uint64_t stub = 0;
    if (!device.Alloc(pid, 0x100, PAGE_READWRITE, &stub))
        return Fail(ERROR_NOT_ENOUGH_MEMORY, "Allocate noop stub");
    if (!device.Write(pid, stub, code.data(), static_cast<ULONG>(code.size())))
        return Fail(ERROR_WRITE_FAULT, "Write noop stub");
    {
        ULONG ignored = 0;
        if (!device.Protect(pid, stub, 0x1000, PAGE_EXECUTE_READ, &ignored))
            return Fail(ERROR_ACCESS_DENIED, "Protect noop stub");
    }
    if (!PatchSlot(device, pid, vtable + 8 * 8, stub, "noop stub"))
        return Fail(ERROR_WRITE_FAULT, "Patch Present slot");

    HANDLE proc = OpenProcess(SYNCHRONIZE, FALSE, pid);
    const DWORD before = WaitForSingleObject(proc, 0);
    std::printf("      noop stub installed at 0x%llX; watching for 12s\n",
                static_cast<unsigned long long>(stub));
    const DWORD wait = proc ? WaitForSingleObject(proc, 12000) : WAIT_FAILED;
    if (proc) CloseHandle(proc);
    if (wait == WAIT_TIMEOUT || (wait == WAIT_FAILED && before == WAIT_TIMEOUT))
        return {true, ERROR_SUCCESS, "Noop vtable patch survived", stub, 0};
    return Fail(ERROR_PROCESS_ABORTED, "Game exited with the noop vtable patch");
}

} // namespace

// Probe the DXGI vtable before the protected launch starts, so the transient
// probe window and D3D11 device belong to the pre-EAC phase only. VtableInject
// reuses the cached RVAs and creates no window/device while EAC is active.
bool PrimeDxgiProbe() {
    DxgiProbe probe{};
    return ProbeDxgiVtable(&probe);
}

InjectOutcome VtableInject(DWORD pid,
                           const std::wstring& mapperPath,
                           const std::wstring& internalPath) {
    if (GetEnvironmentVariableW(L"SC_VT_NOOP", nullptr, 0) > 0)
        return VtableNoopTest(pid);

    DxgiProbe probe{};
    if (!ProbeDxgiVtable(&probe))
        return Fail(ERROR_PROC_NOT_FOUND, "Probe dxgi Present vtable");

    Staged staged{};
    const InjectOutcome stagedOk =
        StageMapper(pid, mapperPath, internalPath, 0u, &staged);
    if (!stagedOk.success) return stagedOk;

    std::printf("      staged: mapper 0x%llX entry 0x%llX handoff 0x%llX blob 0x%llX\n",
                static_cast<unsigned long long>(staged.mapperBase),
                static_cast<unsigned long long>(staged.entry),
                static_cast<unsigned long long>(staged.handoffAddress),
                static_cast<unsigned long long>(staged.blob));

    Device& device = Shared();

    uint64_t dxgiBase = 0;
    for (int attempt = 0; attempt < 600 && !dxgiBase; ++attempt) {
        RemoteModuleBase(device, pid, L"dxgi.dll", &dxgiBase);
        if (!dxgiBase) Sleep(50);
    }
    if (!dxgiBase) return Fail(ERROR_MOD_NOT_FOUND, "dxgi.dll not loaded in target");

    const uint64_t vtable = dxgiBase + probe.vtableRva;
    uint64_t realPresent = 0;
    if (!device.Read(pid, vtable + 8 * 8, &realPresent, sizeof(realPresent)) || !realPresent)
        return Fail(ERROR_READ_FAULT, "Read live Present slot");
    uint64_t realResize = 0;
    device.Read(pid, vtable + 13 * 8, &realResize, sizeof(realResize));

    const uint64_t liveRva = realPresent > dxgiBase ? realPresent - dxgiBase : 0;
    std::printf("      probe: vtable RVA 0x%llX, Present RVA 0x%llX\n",
                static_cast<unsigned long long>(probe.vtableRva),
                static_cast<unsigned long long>(probe.presentRva));
    std::printf("      target: dxgi 0x%llX, vtable 0x%llX, Present 0x%llX (RVA 0x%llX)\n",
                static_cast<unsigned long long>(dxgiBase),
                static_cast<unsigned long long>(vtable),
                static_cast<unsigned long long>(realPresent),
                static_cast<unsigned long long>(liveRva));
    if (liveRva && liveRva != probe.presentRva)
        std::printf("      note: live Present RVA differs from the probe (hook already installed?)\n");

    constexpr size_t kShadowSlots = 64;
    std::vector<uint64_t> origTable(kShadowSlots, 0);
    const bool origOk = device.Read(pid, vtable, origTable.data(), static_cast<ULONG>(kShadowSlots * sizeof(uint64_t)));

    std::vector<uint64_t> swapChains;
    if (origOk) {
        for (int scTry = 0; scTry < 160 && swapChains.empty(); ++scTry) {
            swapChains = FindTargetSwapChains(device, pid, vtable);
            if (swapChains.empty()) Sleep(50);
        }
    }

    uint64_t shadowVtable = 0;
    if (origOk && !swapChains.empty()) {
        if (device.Alloc(pid, 0x1000, PAGE_READWRITE, &shadowVtable)) {
            std::vector<uint64_t> shadowData = origTable;
            shadowData[8] = realPresent;
            shadowData[13] = realResize;
            if (!device.Write(pid, shadowVtable, shadowData.data(),
                              static_cast<ULONG>(shadowData.size() * sizeof(uint64_t)))) {
                device.Free(pid, shadowVtable);
                shadowVtable = 0;
            }
        }
    }

    MapperHandoff handoff{};
    if (!device.Read(pid, staged.handoffAddress, &handoff, sizeof(handoff)))
        return Fail(ERROR_READ_FAULT, "Read handoff");
    handoff.realPresent = realPresent;
    handoff.vtableSlot = shadowVtable ? shadowVtable : vtable;
    if (!device.Write(pid, staged.handoffAddress, &handoff, sizeof(handoff)))
        return Fail(ERROR_WRITE_FAULT, "Publish live Present to handoff");

    // The status block lives at the top of the stub page. It carries the
    // mapper's progress and the detour pointers: the handoff page stops
    // accepting writes once the mapped image starts running, the stub page
    // does not.
    uint64_t stubAddress = 0;
    if (!device.Alloc(pid, 0x1000, PAGE_READWRITE, &stubAddress))
        return Fail(ERROR_NOT_ENOUGH_MEMORY, "Allocate vtable stub");
    // Status lives on its own RW page, separate from the stub page: once the
    // detour is committed the stub page drops to PAGE_EXECUTE_READ (a forever
    // RWX stub is exactly what an unbacked-memory scan hunts), while the
    // detour keeps writing poll/marker data into the status page.
    uint64_t statusPageAddress = 0;
    if (!device.Alloc(pid, 0x1000, PAGE_READWRITE, &statusPageAddress))
        return Fail(ERROR_NOT_ENOUGH_MEMORY, "Allocate status page");

    // The pages are recycled virtual memory, not fresh zeroes: a previous run's
    // handoff can still be sitting in them. Zeroing first means the state field
    // starts at RR_STATE_IDLE and the poll loop cannot read a stale verdict.
    const std::vector<uint8_t> blank(0x100, 0);
    if (!device.Write(pid, stubAddress, blank.data(), static_cast<ULONG>(blank.size())) ||
        !device.Write(pid, statusPageAddress, blank.data(), static_cast<ULONG>(blank.size())))
        return Fail(ERROR_WRITE_FAULT, "Clear stub/status pages");

    const uint64_t statusBlock = statusPageAddress;
    const uint64_t statusAddress = statusBlock + kStatusResult;
    const std::vector<uint8_t> stub =
        BuildVtableStub(staged.entry, staged.handoffAddress, statusAddress, realPresent);
    if (!device.Write(pid, stubAddress, stub.data(), static_cast<ULONG>(stub.size())))
        return Fail(ERROR_WRITE_FAULT, "Write vtable stub");

    handoff.initName = statusBlock;
    if (!device.Write(pid, staged.handoffAddress, &handoff, sizeof(handoff)))
        return Fail(ERROR_WRITE_FAULT, "Publish status block pointer");

    {
        // Verify the publish landed BEFORE arming the stub: if the handoff
        // page drops writes, the mapper would report into a stale address
        // while we poll a different page (and re-enter on every Present).
        MapperHandoff check{};
        uint8_t pre[8]{};
        const bool readbackOk = device.Read(pid, staged.handoffAddress, &check, sizeof(check));
        std::printf("      handoff readback: %s magic 0x%llX initName 0x%llX (expect 0x%llX)\n",
                    readbackOk ? "ok" : "FAILED",
                    static_cast<unsigned long long>(readbackOk ? check.magic : 0),
                    static_cast<unsigned long long>(readbackOk ? check.initName : 0),
                    static_cast<unsigned long long>(statusBlock));
        if (!readbackOk || check.initName != statusBlock) {
            std::printf("      handoff publish did not land; aborting before stub arm\n");
            return Fail(ERROR_WRITE_FAULT, "Verify handoff initName publish");
        }
        if (device.Read(pid, statusBlock, pre, sizeof(pre)))
            std::printf("      status pre-poll: %02X %02X %02X %02X %02X %02X %02X %02X\n",
                        pre[0], pre[1], pre[2], pre[3], pre[4], pre[5], pre[6], pre[7]);
    }

    // Write-then-execute: the stub page was RW while it was filled. Flip it to
    // RX before it becomes reachable through the Present slot; no RWX page is
    // ever exposed to a memory scanner.
    {
        ULONG stubOld = 0;
        if (!device.Protect(pid, stubAddress, 0x1000, PAGE_EXECUTE_READ, &stubOld))
            return Fail(ERROR_ACCESS_DENIED, "Protect vtable stub");
    }

    const auto armPresentSlot = [&](uint64_t targetFn, const char* what) -> bool {
        if (shadowVtable) {
            return device.Write(pid, shadowVtable + 8 * 8, &targetFn, sizeof(targetFn));
        }
        return PatchSlot(device, pid, vtable + 8 * 8, targetFn, what);
    };
    const auto restoreSwapChains = [&]() {
        if (shadowVtable) {
            for (uint64_t scObj : swapChains) {
                uint64_t curVptr = 0;
                if (device.Read(pid, scObj, &curVptr, sizeof(curVptr)) && curVptr == shadowVtable) {
                    device.Write(pid, scObj, &vtable, sizeof(vtable));
                }
            }
            device.Free(pid, shadowVtable);
            shadowVtable = 0;
        } else {
            uint64_t slotNow = 0;
            if (device.Read(pid, vtable + 8 * 8, &slotNow, sizeof(slotNow)) &&
                (slotNow == stubAddress || slotNow == realPresent)) {
                PatchSlot(device, pid, vtable + 8 * 8, realPresent, "Present restore");
            }
        }
    };

    if (!armPresentSlot(stubAddress, "Present stub")) {
        if (shadowVtable) device.Free(pid, shadowVtable);
        return Fail(ERROR_WRITE_FAULT, "Patch Present stub slot");
    }
    if (shadowVtable) {
        for (uint64_t scObj : swapChains) {
            if (!device.Write(pid, scObj, &shadowVtable, sizeof(shadowVtable))) {
                restoreSwapChains();
                return Fail(ERROR_WRITE_FAULT, "Swap instance vptr to shadow table");
            }
        }
        std::printf("      zero-CoW instance vtable active (%zu object(s), shadow 0x%llX)\n",
                    swapChains.size(), static_cast<unsigned long long>(shadowVtable));
    }
    uint32_t state = 0;
    uint32_t progress = 0;
    uint32_t readFailures = 0;
    int attempts = 0;
    uint8_t status[48]{};
    for (; attempts < 1200; ++attempts) {
        // One read of the whole block per poll: separate field reads can land
        // either side of a mapper write and report a value that never existed.
        if (!device.Read(pid, statusBlock, status, sizeof(status))) {
            // A transient failure is not a verdict; count it and keep polling.
            ++readFailures;
            Sleep(25);
            continue;
        }
        const uint32_t nowState = *reinterpret_cast<uint32_t*>(status + kStatusState);
        const uint32_t nowResult = *reinterpret_cast<uint32_t*>(status + kStatusResult);
        state = nowState;
        if (nowResult != progress) {
            progress = nowResult;
            std::printf("      mapper progress: %u\n", progress);
        }
        if (state >= 2) break;
        Sleep(25);
    }
    std::printf("      polled %d times, %u read failures\n", attempts, readFailures);
    if (state != 2) {
        std::printf("      mapper state %u, last progress %u\n", state, progress);
        std::printf("      status block:");
        for (int i = 0; i < 48; ++i) std::printf(" %02X", status[i]);
        std::printf("\n");
        if (status[24] || status[25] || status[26] || status[27] || status[28] || status[29] ||
            status[30] || status[31]) {
            uint64_t mapped = 0;
            uint32_t headers = 0;
            std::memcpy(&mapped, status + 24, sizeof(mapped));
            std::memcpy(&headers, status + 32, sizeof(headers));
            std::printf("      mapped image 0x%llX headers 0x%X\n",
                        static_cast<unsigned long long>(mapped), headers);
        }
        HANDLE proc = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
        if (proc) {
            DWORD code = 0;
            if (WaitForSingleObject(proc, 0) == WAIT_OBJECT_0 &&
                GetExitCodeProcess(proc, &code))
                std::printf("      target exit code: 0x%08lX\n", code);
            else
                std::printf("      target still running\n");
            CloseHandle(proc);
        }
        // Restore the slot so a failed delivery never leaves the forwarding
        // stub armed on Present (it would re-enter the mapper every frame).
        if (shadowVtable) {
            restoreSwapChains();
        } else {
            uint64_t slotNow = 0;
            if (device.Read(pid, vtable + 8 * 8, &slotNow, sizeof(slotNow)) && slotNow == stubAddress)
                PatchSlot(device, pid, vtable + 8 * 8, realPresent, "Present restore");
        }
        return Fail(ERROR_TIMEOUT, "Mapper never reached MAPPED state");
    }

    uint64_t hookPresent = 0;
    uint64_t hookResize = 0;
    device.Read(pid, statusBlock + kStatusHookPresent, &hookPresent, sizeof(hookPresent));
    device.Read(pid, statusBlock + kStatusHookResize, &hookResize, sizeof(hookResize));
    if (!hookPresent) {
        // Older handoff layout still writes the hooks in-process; fall back so
        // a partially-updated build still delivers.
        device.Read(pid, staged.handoffAddress + offsetof(MapperHandoff, hookPresent),
                    &hookPresent, sizeof(hookPresent));
        device.Read(pid, staged.handoffAddress + offsetof(MapperHandoff, hookResize),
                    &hookResize, sizeof(hookResize));
    }
    if (!hookPresent) {
        if (shadowVtable) {
            restoreSwapChains();
        } else {
            uint64_t slotNow = 0;
            if (device.Read(pid, vtable + 8 * 8, &slotNow, sizeof(slotNow)) && slotNow == stubAddress)
                PatchSlot(device, pid, vtable + 8 * 8, realPresent, "Present restore");
        }
        return Fail(ERROR_PROC_NOT_FOUND, "Internal published no Present detour");
    }

    // Diagnostic gate: map and stop, leaving the forward-only stub installed.
    // If the game survives this but dies when the slot points at the mapped
    // image, the mapping is clean and the detour call is what EAC sees.
    wchar_t mapOnly[8]{};
    if (GetEnvironmentVariableW(L"SC_MAP_ONLY", mapOnly, 8) && mapOnly[0] == L'1') {
        std::printf("      SC_MAP_ONLY: leaving the forwarding stub installed\n");
        ULONG stubOld = 0;
        device.Protect(pid, stubAddress, 0x1000, PAGE_EXECUTE_READ, &stubOld);
        return {true, ERROR_SUCCESS, "Present vtable delivery (map only)", stubAddress, 0};
    }

    if (!armPresentSlot(hookPresent, "Present detour")) {
        restoreSwapChains();
        return Fail(ERROR_WRITE_FAULT, "Install Present detour");
    }
    if (shadowVtable) {
        ULONG ignored = 0;
        device.Protect(pid, shadowVtable, 0x1000, PAGE_READONLY, &ignored);
    }
    // ResizeBuffers is intentionally never patched here: Adopt() reads slot 13
    // as the original ResizeBuffers, so patching it first would make the hook
    // call itself. The option is retired rather than left as a footgun.

    // The slot now points straight at the mapped image; the forwarding stub
    // only ever runs again if something re-points it. Drop its page to RX so
    // no RWX trampoline remains while we wait for the first Present.
    {
        ULONG stubOld = 0;
        if (device.Protect(pid, stubAddress, 0x1000, PAGE_EXECUTE_READ, &stubOld))
            std::printf("      Present stub page dropped to PAGE_EXECUTE_READ\n");
    }

    // Wait for the payload to finish Adopt() and write marker 24 into the
    // status block. Any earlier nonzero marker can be an intermediate phase
    // (Adopt still needs the handoff page); only 24 means the handoff/status
    // pointers have been released by the payload and every staging allocation
    // is dead weight.
    bool adopted = false;
    uint32_t lastMarker = 0;
    uint32_t lastCount = 0;
    for (int i = 0; i < 200; ++i) {
        uint8_t trace[8]{};
        if (device.Read(pid, statusBlock + 36, trace, sizeof(trace))) {
            uint32_t marker = 0;
            uint32_t count = 0;
            std::memcpy(&marker, trace, 4);
            std::memcpy(&count, trace + 4, 4);
            if (marker != lastMarker || count != lastCount) {
                std::printf("      detour marker 0x%X after %u calls\n", marker, count);
                lastMarker = marker;
                lastCount = count;
            }
            if (marker == 24) {
                adopted = true;
                break;
            }
        }
        Sleep(50);
    }

    const uint64_t handoffBlock = staged.handoffAddress & ~0xFFFULL;
    if (adopted) {
        // Give the payload's Adopt() a moment to clear g_statusBlock and
        // g_pendingHandoff after the marker write before the pages vanish.
        Sleep(250);
        const bool freedBlob = device.Free(pid, staged.blob);
        const bool freedHandoff = device.Free(pid, handoffBlock);
        const bool freedStatus = device.Free(pid, statusBlock);
        const bool freedStub = device.Free(pid, stubAddress);
        const bool freedMapper = device.Free(pid, staged.mapperBase);
        std::printf("      staging cleanup: blob=%d handoff=%d status=%d stub=%d mapper=%d\n",
                    freedBlob, freedHandoff, freedStatus, freedStub, freedMapper);
    } else {
        if (shadowVtable) {
            restoreSwapChains();
        } else {
            uint64_t slotNow = 0;
            if (device.Read(pid, vtable + 8 * 8, &slotNow, sizeof(slotNow)) &&
                (slotNow == stubAddress || slotNow == hookPresent)) {
                PatchSlot(device, pid, vtable + 8 * 8, realPresent, "Present restore");
            }
        }
        Sleep(100);
        const bool freedBlob = device.Free(pid, staged.blob);
        const bool freedHandoff = device.Free(pid, handoffBlock);
        const bool freedStatus = device.Free(pid, statusBlock);
        const bool freedStub = device.Free(pid, stubAddress);
        const bool freedMapper = device.Free(pid, staged.mapperBase);
        std::printf("      adoption marker not reached (last 0x%X); cleanup blob=%d handoff=%d status=%d stub=%d mapper=%d\n",
                    lastMarker, freedBlob, freedHandoff, freedStatus, freedStub, freedMapper);
    }

    (void)realResize;
    (void)hookResize;
    return {true, ERROR_SUCCESS, "Present vtable delivery", stubAddress, 0};
}

InjectOutcome ManualMapInject(DWORD pid,
                              const std::wstring& mapperPath,
                              const std::wstring& internalPath) {
    Staged staged{};
    const InjectOutcome stagedOk =
        StageMapper(pid, mapperPath, internalPath, 1u, &staged);
    if (!stagedOk.success) return stagedOk;

    Device& device = Shared();
    const uint64_t entry = staged.entry;
    uint8_t patch[16] = { 0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xE0,
                          0x90, 0x90, 0x90, 0x90 };
    std::memcpy(patch + 2, &entry, sizeof(entry));
    if (!PatchSlot(device, pid, staged.sleep, *reinterpret_cast<const uint64_t*>(patch), "Sleep head"))
        return Fail(ERROR_WRITE_FAULT, "Patch Sleep head");
    if (!device.WritePhysical(pid, staged.sleep + 8, patch + 8, 8))
        return Fail(ERROR_WRITE_FAULT, "Write Sleep tail");

    return {true, ERROR_SUCCESS, "Manual map staged via kernel transport",
            staged.blob, entry / 2};
}

bool DriverAvailable() {
    Device probe;
    return probe.Open();
}

void CloseDevice() {
    Shared().Close();
}

void ReleaseDevice() {
    Shared().RequestUnload();
    Shared().Close();
}

InjectOutcome InjectByPid(DWORD pid, const std::wstring& dllPath) {
    if (pid == 0) return Fail(ERROR_INVALID_PARAMETER, "Target pid is zero");
    if (dllPath.empty()) return Fail(ERROR_INVALID_PARAMETER, "DLL path is empty");
    if (dllPath.size() >= 1024) return Fail(ERROR_FILENAME_EXCED_RANGE, "DLL path too long");

    Device& device = Shared();
    if (!device.Open()) {
        return Fail(ERROR_FILE_NOT_FOUND,
                    "kernel transport not reachable (map driver first)");
    }

    // Resolve LoadLibraryW in the target itself. Windows normally shares one
    // kernel32 base across a session, but under an anti-cheat session that
    // assumption is worth verifying rather than betting the injection on.
    const uint64_t localKernel32 =
        reinterpret_cast<uint64_t>(GetModuleHandleW(L"kernel32.dll"));
    uint64_t remoteKernel32 = 0;
    bool found = false;
    // The PEB is not always readable in the first moments of a protected
    // process. Retry briefly, then fall back to our own kernel32 base: system
    // DLLs share one session-wide mapping, so the address is valid there too.
    for (int attempt = 0; attempt < 20 && !found; ++attempt) {
        found = RemoteModuleBase(device, pid, L"kernel32.dll", &remoteKernel32);
        if (!found) Sleep(25);
    }

    uint64_t loadLibrary = 0;
    if (!found || remoteKernel32 == localKernel32) {
        loadLibrary = reinterpret_cast<uint64_t>(
            GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "LoadLibraryW"));
    } else if (!RemoteExport(device, pid, remoteKernel32, "LoadLibraryW", &loadLibrary)) {
        return Fail(ERROR_PROC_NOT_FOUND, "LoadLibraryW not found in target kernel32");
    }
    if (!loadLibrary) return Fail(ERROR_PROC_NOT_FOUND, "LoadLibraryW resolved to null");

    const size_t bytes = (dllPath.size() + 1) * sizeof(wchar_t);
    uint64_t remotePath = 0;
    if (!device.Alloc(pid, bytes, PAGE_READWRITE, &remotePath)) {
        return Fail(GetLastError() ? GetLastError() : ERROR_NOT_ENOUGH_MEMORY,
                    "kernel transport allocate in target");
    }
    if (!device.Write(pid, remotePath, dllPath.c_str(), static_cast<ULONG>(bytes))) {
        return Fail(ERROR_WRITE_FAULT, "kernel transport write DLL path");
    }

    ULONG threadId = 0;
    if (!device.StartThread(pid, loadLibrary, remotePath, &threadId)) {
        return Fail(ERROR_THREAD_1_INACTIVE, "kernel transport start thread at LoadLibraryW");
    }

    return {true, ERROR_SUCCESS, "Injected via kernel transport", remotePath, threadId};
}

} // namespace rr::kernel

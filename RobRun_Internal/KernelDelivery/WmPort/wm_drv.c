#include <ntddk.h>

NTKERNELAPI PPEB PsGetProcessPeb(PEPROCESS Process);
NTKERNELAPI NTSTATUS PsLookupProcessByProcessId(HANDLE ProcessId, PEPROCESS* Process);
NTKERNELAPI UCHAR* NTAPI PsGetProcessImageFileName(PEPROCESS Process);
NTKERNELAPI NTSTATUS MmCopyVirtualMemory(
    PEPROCESS SourceProcess, PVOID SourceAddress,
    PEPROCESS TargetProcess, PVOID TargetAddress,
    SIZE_T BufferSize, KPROCESSOR_MODE PreviousMode, PSIZE_T ReturnSize);
NTKERNELAPI NTSTATUS IoCreateDriver(PUNICODE_STRING DriverName, PDRIVER_INITIALIZE InitializationFunction);
NTKERNELAPI VOID ObMakeTemporaryObject(PVOID Object);
NTKERNELAPI NTSTATUS ObOpenObjectByPointer(
    PVOID Object, ULONG HandleAttributes, PVOID PassedAccessState,
    ACCESS_MASK DesiredAccess, POBJECT_TYPE ObjectType,
    KPROCESSOR_MODE AccessMode, PHANDLE Handle);

NTSYSAPI NTSTATUS NTAPI ZwAllocateVirtualMemory(
    HANDLE ProcessHandle, PVOID* BaseAddress, ULONG_PTR ZeroBits,
    PSIZE_T RegionSize, ULONG AllocationType, ULONG Protect);
NTSYSAPI NTSTATUS NTAPI ZwFreeVirtualMemory(
    HANDLE ProcessHandle, PVOID* BaseAddress, PSIZE_T RegionSize, ULONG FreeType);
NTKERNELAPI NTSTATUS NTAPI ZwProtectVirtualMemory(
    HANDLE ProcessHandle, PVOID* BaseAddress, PSIZE_T RegionSize,
    ULONG NewProtect, PULONG OldProtect);
NTKERNELAPI NTSTATUS NTAPI ZwFlushInstructionCache(
    HANDLE ProcessHandle, PVOID BaseAddress, ULONG Length);
NTKERNELAPI NTSTATUS NTAPI RtlCreateUserThread(
    HANDLE ProcessHandle, PVOID SecurityDescriptor, BOOLEAN CreateSuspended,
    ULONG StackZeroBits, SIZE_T StackReserved, SIZE_T StackCommit,
    PVOID StartAddress, PVOID StartParameter, PHANDLE ThreadHandle, PCLIENT_ID ClientId);

typedef struct _KAPC_STATE {
    LIST_ENTRY ApcListHead[2];
    PVOID Process;
    BOOLEAN KernelApcInProgress;
    BOOLEAN KernelApcPending;
    BOOLEAN UserApcPending;
} KAPC_STATE, *PKAPC_STATE;

NTKERNELAPI VOID KeStackAttachProcess(PRKPROCESS Process, PKAPC_STATE ApcState);
NTKERNELAPI VOID KeUnstackDetachProcess(PKAPC_STATE ApcState);
NTSYSAPI NTSTATUS NTAPI ZwQueryVirtualMemory(
    HANDLE ProcessHandle, PVOID BaseAddress, ULONG MemoryInformationClass,
    PVOID MemoryInformation, SIZE_T MemoryInformationLength, PSIZE_T ReturnLength);

#ifndef PROCESS_CREATE_THREAD
#define PROCESS_CREATE_THREAD 0x0002
#endif
#ifndef PROCESS_QUERY_INFORMATION
#define PROCESS_QUERY_INFORMATION 0x0400
#endif
#ifndef PROCESS_VM_OPERATION
#define PROCESS_VM_OPERATION 0x0008
#endif
#ifndef MEM_COMMIT
#define MEM_COMMIT 0x1000
#endif
#ifndef MEM_RESERVE
#define MEM_RESERVE 0x2000
#endif
#ifndef MEM_RELEASE
#define MEM_RELEASE 0x8000
#endif
#ifndef PAGE_READONLY
#define PAGE_READONLY 0x02
#endif
#ifndef PAGE_READWRITE
#define PAGE_READWRITE 0x04
#endif
#ifndef PAGE_WRITECOPY
#define PAGE_WRITECOPY 0x08
#endif
#ifndef PAGE_EXECUTE_READ
#define PAGE_EXECUTE_READ 0x20
#endif
#ifndef PAGE_EXECUTE_READWRITE
#define PAGE_EXECUTE_READWRITE 0x40
#endif
#ifndef PAGE_EXECUTE_WRITECOPY
#define PAGE_EXECUTE_WRITECOPY 0x80
#endif

#include "wm.h"

#define WM_SALT        0x7E4B29D5UL
#define WM_NAME_SALT   0xC38F5A17UL
#define WM_NAME_CHARS  16   /* "WmiData_" (8) + 8 hex digits */
#define WM_XOR_W       0x5A3D
#define WM_XOR_A       0x6B

#define XW(c) ((USHORT)((USHORT)(c) ^ WM_XOR_W))
#define XA(c) ((UCHAR)((UCHAR)(c) ^ WM_XOR_A))

static ULONG g_key = 0;
static WCHAR g_nameToken[WM_NAME_CHARS + 1] = { 0 };
static volatile LONG g_unloadArmed = 0;
static volatile LONG g_openHandles = 0;
static volatile LONG g_ownerPid = 0;

// ---------------------------------------------------------------- string decode & process guards

static VOID WmDecodeW(const USHORT* enc, SIZE_T count, WCHAR* out) {
    for (SIZE_T i = 0; i < count; ++i)
        out[i] = (WCHAR)(enc[i] ^ WM_XOR_W);
    out[count] = L'\0';
}

static CHAR WmToLowerA(CHAR c) {
    return (c >= 'A' && c <= 'Z') ? (CHAR)(c + ('a' - 'A')) : c;
}

static BOOLEAN WmMatchXorCiA(const UCHAR* actual, const UCHAR* enc, SIZE_T encLen, BOOLEAN prefixOnly) {
    if (!actual) return FALSE;
    for (SIZE_T i = 0; i < encLen; ++i) {
        const CHAR a = WmToLowerA((CHAR)actual[i]);
        const CHAR b = WmToLowerA((CHAR)(enc[i] ^ WM_XOR_A));
        if (a == '\0' || a != b) return FALSE;
    }
    return prefixOnly ? TRUE : (actual[encLen] == '\0');
}

static BOOLEAN WmIsDisallowedCaller(PEPROCESS process) {
    static const UCHAR kEac[] = {
        XA('e'), XA('a'), XA('s'), XA('y'), XA('a'), XA('n'), XA('t'),
        XA('i'), XA('c'), XA('h'), XA('e'), XA('a'), XA('t')
    };
    static const UCHAR kGame[] = {
        XA('r'), XA('o'), XA('b'), XA(' '), XA('r'), XA('u'), XA('n'),
        XA('.'), XA('e'), XA('x'), XA('e')
    };
    static const UCHAR kLsass[] = {
        XA('l'), XA('s'), XA('a'), XA('s'), XA('s'), XA('.'), XA('e'), XA('x'), XA('e')
    };
    static const UCHAR kCsrss[] = {
        XA('c'), XA('s'), XA('r'), XA('s'), XA('s'), XA('.'), XA('e'), XA('x'), XA('e')
    };
    const UCHAR* name = PsGetProcessImageFileName(process);
    if (!name) return TRUE;
    if (WmMatchXorCiA(name, kEac, sizeof(kEac), TRUE)) return TRUE;
    if (WmMatchXorCiA(name, kGame, sizeof(kGame), FALSE)) return TRUE;
    if (WmMatchXorCiA(name, kLsass, sizeof(kLsass), FALSE)) return TRUE;
    if (WmMatchXorCiA(name, kCsrss, sizeof(kCsrss), FALSE)) return TRUE;
    return FALSE;
}

static BOOLEAN WmIsDisallowedTarget(PEPROCESS process) {
    static const UCHAR kEac[] = {
        XA('e'), XA('a'), XA('s'), XA('y'), XA('a'), XA('n'), XA('t'),
        XA('i'), XA('c'), XA('h'), XA('e'), XA('a'), XA('t')
    };
    static const UCHAR kSystem[] = { XA('s'), XA('y'), XA('s'), XA('t'), XA('e'), XA('m') };
    static const UCHAR kSmss[] = { XA('s'), XA('m'), XA('s'), XA('s'), XA('.'), XA('e'), XA('x'), XA('e') };
    static const UCHAR kCsrss[] = { XA('c'), XA('s'), XA('r'), XA('s'), XA('s'), XA('.'), XA('e'), XA('x'), XA('e') };
    static const UCHAR kLsass[] = { XA('l'), XA('s'), XA('a'), XA('s'), XA('s'), XA('.'), XA('e'), XA('x'), XA('e') };
    static const UCHAR kWininit[] = {
        XA('w'), XA('i'), XA('n'), XA('i'), XA('n'), XA('i'), XA('t'), XA('.'), XA('e'), XA('x'), XA('e')
    };
    static const UCHAR kWinlogon[] = {
        XA('w'), XA('i'), XA('n'), XA('l'), XA('o'), XA('g'), XA('o'), XA('n'), XA('.'), XA('e'), XA('x'), XA('e')
    };
    static const UCHAR kServices[] = {
        XA('s'), XA('e'), XA('r'), XA('v'), XA('i'), XA('c'), XA('e'), XA('s'), XA('.'), XA('e'), XA('x'), XA('e')
    };
    const UCHAR* name = PsGetProcessImageFileName(process);
    if (!name) return TRUE;
    if (WmMatchXorCiA(name, kEac, sizeof(kEac), TRUE)) return TRUE;
    if (WmMatchXorCiA(name, kSystem, sizeof(kSystem), FALSE)) return TRUE;
    if (WmMatchXorCiA(name, kSmss, sizeof(kSmss), FALSE)) return TRUE;
    if (WmMatchXorCiA(name, kCsrss, sizeof(kCsrss), FALSE)) return TRUE;
    if (WmMatchXorCiA(name, kLsass, sizeof(kLsass), FALSE)) return TRUE;
    if (WmMatchXorCiA(name, kWininit, sizeof(kWininit), FALSE)) return TRUE;
    if (WmMatchXorCiA(name, kWinlogon, sizeof(kWinlogon), FALSE)) return TRUE;
    if (WmMatchXorCiA(name, kServices, sizeof(kServices), FALSE)) return TRUE;
    return FALSE;
}

static NTSTATUS WmLookupTargetProcess(ULONG pid, BOOLEAN allowSelf, PEPROCESS* outProcess) {
    *outProcess = NULL;
    if (pid <= 4) return STATUS_ACCESS_DENIED;
    const ULONG selfPid = (ULONG)(ULONG_PTR)PsGetCurrentProcessId();
    if (pid == selfPid && !allowSelf) return STATUS_ACCESS_DENIED;

    PEPROCESS process = NULL;
    NTSTATUS status = PsLookupProcessByProcessId((HANDLE)(ULONG_PTR)pid, &process);
    if (!NT_SUCCESS(status)) return status;

    if (pid != selfPid && WmIsDisallowedTarget(process)) {
        ObDereferenceObject(process);
        return STATUS_ACCESS_DENIED;
    }
    *outProcess = process;
    return STATUS_SUCCESS;
}

// ---------------------------------------------------------------- session key & naming

static ULONG WmMix(ULONG seed) {
    ULONGLONG z = (ULONGLONG)seed + 0x9E3779B97F4A7C15ULL;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    z ^= z >> 31;
    return (ULONG)(z ^ (z >> 32));
}

static VOID WmMakeNameToken(ULONG bootId) {
    static const WCHAR kHex[] = L"0123456789ABCDEF";
    static const USHORT kPrefix[] = {
        XW('W'), XW('m'), XW('i'), XW('D'), XW('a'), XW('t'), XW('a'), XW('_')
    };
    WmDecodeW(kPrefix, sizeof(kPrefix) / sizeof(kPrefix[0]), g_nameToken);
    const ULONG value = WmMix(bootId ^ WM_NAME_SALT);
    for (ULONG i = 0; i < 8; ++i)
        g_nameToken[8 + i] = kHex[(value >> (28 - i * 4)) & 0xF];
    g_nameToken[WM_NAME_CHARS] = L'\0';
}

static NTSTATUS WmReadBootId(PULONG bootId) {
    static const USHORT kRegPath[] = {
        XW('\\'), XW('R'), XW('e'), XW('g'), XW('i'), XW('s'), XW('t'), XW('r'), XW('y'), XW('\\'),
        XW('M'), XW('a'), XW('c'), XW('h'), XW('i'), XW('n'), XW('e'), XW('\\'),
        XW('S'), XW('Y'), XW('S'), XW('T'), XW('E'), XW('M'), XW('\\'),
        XW('C'), XW('u'), XW('r'), XW('r'), XW('e'), XW('n'), XW('t'), XW('C'), XW('o'), XW('n'),
        XW('t'), XW('r'), XW('o'), XW('l'), XW('S'), XW('e'), XW('t'), XW('\\'),
        XW('C'), XW('o'), XW('n'), XW('t'), XW('r'), XW('o'), XW('l'), XW('\\'),
        XW('S'), XW('e'), XW('s'), XW('s'), XW('i'), XW('o'), XW('n'), XW(' '),
        XW('M'), XW('a'), XW('n'), XW('a'), XW('g'), XW('e'), XW('r'), XW('\\'),
        XW('M'), XW('e'), XW('m'), XW('o'), XW('r'), XW('y'), XW(' '),
        XW('M'), XW('a'), XW('n'), XW('a'), XW('g'), XW('e'), XW('m'), XW('e'), XW('n'), XW('t'), XW('\\'),
        XW('P'), XW('r'), XW('e'), XW('f'), XW('e'), XW('t'), XW('c'), XW('h'),
        XW('P'), XW('a'), XW('r'), XW('a'), XW('m'), XW('e'), XW('t'), XW('e'), XW('r'), XW('s')
    };
    static const USHORT kValName[] = {
        XW('B'), XW('o'), XW('o'), XW('t'), XW('I'), XW('d')
    };

    WCHAR pathBuf[128];
    WCHAR valBuf[16];
    UNICODE_STRING keyPath, valueName;
    OBJECT_ATTRIBUTES attributes;
    HANDLE keyHandle = NULL;
    ULONG result = 0;
    NTSTATUS status;

    *bootId = 0;
    WmDecodeW(kRegPath, sizeof(kRegPath) / sizeof(kRegPath[0]), pathBuf);
    WmDecodeW(kValName, sizeof(kValName) / sizeof(kValName[0]), valBuf);
    RtlInitUnicodeString(&keyPath, pathBuf);
    RtlInitUnicodeString(&valueName, valBuf);
    InitializeObjectAttributes(&attributes, &keyPath,
        OBJ_CASE_INSENSITIVE | OBJ_KERNEL_HANDLE, NULL, NULL);

    status = ZwOpenKey(&keyHandle, KEY_READ, &attributes);
    RtlSecureZeroMemory(pathBuf, sizeof(pathBuf));
    if (!NT_SUCCESS(status)) {
        RtlSecureZeroMemory(valBuf, sizeof(valBuf));
        return status;
    }

    UCHAR buffer[sizeof(KEY_VALUE_PARTIAL_INFORMATION) + sizeof(ULONG)] = { 0 };
    ULONG length = 0;
    status = ZwQueryValueKey(keyHandle, &valueName, KeyValuePartialInformation,
        buffer, sizeof(buffer), &length);
    RtlSecureZeroMemory(valBuf, sizeof(valBuf));
    if (NT_SUCCESS(status)) {
        PKEY_VALUE_PARTIAL_INFORMATION info = (PKEY_VALUE_PARTIAL_INFORMATION)buffer;
        if (info->Type == REG_DWORD && info->DataLength == sizeof(ULONG))
            result = *(ULONG*)info->Data;
        else
            status = STATUS_OBJECT_TYPE_MISMATCH;
    }

    ZwClose(keyHandle);
    *bootId = result;
    return status;
}

static ULONG WmComputeKey(ULONG bootId) {
    const ULONG key = WmMix(bootId ^ WM_SALT);
    return (key == 0) ? 0x6C2D91E7UL : key;
}

// ---------------------------------------------------------------- memory ops

static NTSTATUS WmCopyAcross(PEPROCESS sourceProcess, ULONG_PTR sourceAddress,
    PEPROCESS targetProcess, ULONG_PTR targetAddress, SIZE_T size, PSIZE_T transferred) {
    return MmCopyVirtualMemory(sourceProcess, (PVOID)sourceAddress,
        targetProcess, (PVOID)targetAddress, size, KernelMode, transferred);
}

static NTSTATUS WmReadRemote(ULONG pid, ULONG_PTR address,
    PVOID kernelBuffer, SIZE_T size) {
    PEPROCESS process = NULL;
    NTSTATUS status = WmLookupTargetProcess(pid, TRUE, &process);
    if (!NT_SUCCESS(status)) return status;

    SIZE_T transferred = 0;
    status = WmCopyAcross(process, address, PsGetCurrentProcess(),
        (ULONG_PTR)kernelBuffer, size, &transferred);
    ObDereferenceObject(process);

    if (NT_SUCCESS(status) && transferred != size)
        return STATUS_PARTIAL_COPY;
    return status;
}

static NTSTATUS WmWriteRemote(ULONG pid, ULONG_PTR address,
    PVOID kernelBuffer, SIZE_T size) {
    PEPROCESS process = NULL;
    NTSTATUS status = WmLookupTargetProcess(pid, FALSE, &process);
    if (!NT_SUCCESS(status)) return status;

    SIZE_T transferred = 0;
    status = WmCopyAcross(PsGetCurrentProcess(), (ULONG_PTR)kernelBuffer,
        process, address, size, &transferred);
    ObDereferenceObject(process);

    if (NT_SUCCESS(status) && transferred != size)
        return STATUS_PARTIAL_COPY;
    return status;
}

static ULONG64 WmReadPhysicalQword(ULONG64 physical) {
    PHYSICAL_ADDRESS page;
    page.QuadPart = (LONGLONG)(physical & ~0xFFFULL);
    PVOID mapped = MmMapIoSpaceEx(page, 0x1000, PAGE_READONLY);
    if (!mapped) return 0;
    const ULONG64 value = *(volatile ULONG64*)((PUCHAR)mapped + (physical & 0xFFF));
    MmUnmapIoSpace(mapped, 0x1000);
    return value;
}

/* Walk the currently-attached address space page tables to fetch the leaf PTE. */
static NTSTATUS WmGetLeafPteCurrent(ULONG_PTR va, ULONG64* outLeafPte) {
    *outLeafPte = 0;
    const ULONG64 dtb = __readcr3() & ~0xFFFULL;
    const ULONG64 cr4 = __readcr4();
    if (!dtb) return STATUS_UNSUCCESSFUL;

    const ULONG64 mask = 0x000FFFFFFFFFF000ULL;
    const int topShift = (cr4 & (1ULL << 12)) ? 48 : 39;

    ULONG64 table = dtb;
    for (int shift = topShift; shift > 12; shift -= 9) {
        const ULONG64 entry = WmReadPhysicalQword(table + 8 * ((va >> shift) & 0x1FF));
        if (!(entry & 1)) return STATUS_NOT_FOUND;
        if ((shift == 30 || shift == 21) && (entry & 0x80)) {
            *outLeafPte = entry;
            return STATUS_SUCCESS;
        }
        table = entry & mask;
    }

    const ULONG64 entry = WmReadPhysicalQword(table + 8 * ((va >> 12) & 0x1FF));
    if (!(entry & 1)) return STATUS_NOT_FOUND;
    *outLeafPte = entry;
    return STATUS_SUCCESS;
}

/* Page-fault-safe write helper for read-only / CoW vtable pages.
 * 1. Attach & lock the user VA with MDL (IoReadAccess) so transition/non-present
 *    PTEs fault cleanly into RAM (eliminates 0xC0000225 STATUS_NOT_FOUND).
 * 2. If the leaf PTE is already writable (private CoW page), remap only the MDL's
 *    system alias RW via MmProtectMdlSystemAddress (no ZwProtectVirtualMemory).
 * 3. If the leaf PTE is still a clean shared read-only section page, unlock the
 *    MDL and trigger process-private CoW via ZwProtectVirtualMemory -> copy ->
 *    restore so shared clean PFNs in dwm/other apps are never modified. */
static NTSTATUS WmWritePhysical(ULONG pid, ULONG_PTR va, const void* data, SIZE_T size) {
    if (va < 0x10000ULL || va >= 0x00007FFFFFFFFFFFULL || size == 0 || size > WM_MAX_TRANSFER)
        return STATUS_INVALID_PARAMETER;
    if (va + size < va || va + size > 0x00007FFFFFFFFFFFULL)
        return STATUS_INVALID_PARAMETER;

    PEPROCESS process = NULL;
    NTSTATUS status = WmLookupTargetProcess(pid, FALSE, &process);
    if (!NT_SUCCESS(status)) return status;

    const UCHAR* source = (const UCHAR*)data;
    while (size) {
        SIZE_T chunk = 0x1000 - (SIZE_T)(va & 0xFFF);
        if (chunk > size) chunk = size;

        KAPC_STATE apc;
        KeStackAttachProcess((PRKPROCESS)process, &apc);

        PMDL mdl = IoAllocateMdl((PVOID)va, (ULONG)chunk, FALSE, FALSE, NULL);
        if (!mdl) {
            KeUnstackDetachProcess(&apc);
            ObDereferenceObject(process);
            return STATUS_INSUFFICIENT_RESOURCES;
        }

        BOOLEAN locked = FALSE;
        __try {
            MmProbeAndLockPages(mdl, KernelMode, IoReadAccess);
            locked = TRUE;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            status = GetExceptionCode();
        }

        if (!locked) {
            IoFreeMdl(mdl);
            KeUnstackDetachProcess(&apc);
            ObDereferenceObject(process);
            return status;
        }

        ULONG64 leafPte = 0;
        status = WmGetLeafPteCurrent(va, &leafPte);
        if (NT_SUCCESS(status) && (leafPte & 0x2ULL) != 0) {
            PVOID sys = MmGetSystemAddressForMdlSafe(mdl, NormalPagePriority | MdlMappingNoExecute);
            if (!sys) {
                status = STATUS_INSUFFICIENT_RESOURCES;
            } else {
                status = MmProtectMdlSystemAddress(mdl, PAGE_READWRITE);
                if (NT_SUCCESS(status))
                    RtlCopyMemory(sys, source, chunk);
            }
            MmUnlockPages(mdl);
            IoFreeMdl(mdl);
            KeUnstackDetachProcess(&apc);
            if (!NT_SUCCESS(status)) {
                ObDereferenceObject(process);
                return status;
            }
        } else {
            MmUnlockPages(mdl);
            IoFreeMdl(mdl);
            KeUnstackDetachProcess(&apc);

            HANDLE hProc = NULL;
            status = ObOpenObjectByPointer(process, OBJ_KERNEL_HANDLE, NULL,
                                           PROCESS_VM_OPERATION, *PsProcessType,
                                           KernelMode, &hProc);
            if (!NT_SUCCESS(status)) {
                ObDereferenceObject(process);
                return status;
            }

            PVOID pBase = (PVOID)(va & ~0xFFFULL);
            SIZE_T pSize = 0x1000;
            ULONG oldProt = 0;
            status = ZwProtectVirtualMemory(hProc, &pBase, &pSize, PAGE_READWRITE, &oldProt);
            if (NT_SUCCESS(status)) {
                SIZE_T transferred = 0;
                status = WmCopyAcross(PsGetCurrentProcess(), (ULONG_PTR)source,
                                      process, va, chunk, &transferred);
                if (NT_SUCCESS(status) && transferred != chunk)
                    status = STATUS_PARTIAL_COPY;

                ULONG ignored = 0;
                ZwProtectVirtualMemory(hProc, &pBase, &pSize, oldProt, &ignored);
                ZwFlushInstructionCache(hProc, (PVOID)va, (ULONG)chunk);
            }
            ZwClose(hProc);
            if (!NT_SUCCESS(status)) {
                ObDereferenceObject(process);
                return status;
            }
        }

        va += chunk;
        source += chunk;
        size -= chunk;
    }

    ObDereferenceObject(process);
    return STATUS_SUCCESS;
}

static NTSTATUS WmAllocRemote(ULONG pid, SIZE_T size, ULONG protect,
    PULONG_PTR outAddress) {
    PEPROCESS process = NULL;
    HANDLE hProc = NULL;
    NTSTATUS status;
    PVOID base = NULL;
    SIZE_T region;

    *outAddress = 0;
    if (size == 0 || size > 0x2000000) return STATUS_INVALID_PARAMETER;
    if (protect != PAGE_READWRITE && protect != PAGE_EXECUTE_READ)
        return STATUS_INVALID_PARAMETER;

    status = WmLookupTargetProcess(pid, FALSE, &process);
    if (!NT_SUCCESS(status)) return status;

    status = ObOpenObjectByPointer(process, OBJ_KERNEL_HANDLE, NULL,
                                   PROCESS_VM_OPERATION, *PsProcessType,
                                   KernelMode, &hProc);
    if (NT_SUCCESS(status)) {
        region = size;
        status = ZwAllocateVirtualMemory(hProc, &base, 0, &region,
                                         MEM_COMMIT | MEM_RESERVE, protect);
        ZwClose(hProc);
    }
    ObDereferenceObject(process);

    if (!NT_SUCCESS(status)) return status;
    if (!base) return STATUS_UNSUCCESSFUL;
    *outAddress = (ULONG_PTR)base;
    return STATUS_SUCCESS;
}

static NTSTATUS WmStartThread(ULONG pid, ULONG_PTR startAddress,
    ULONG_PTR parameter, PULONG outThreadId) {
    PEPROCESS process = NULL;
    HANDLE hProc = NULL;
    HANDLE hThread = NULL;
    CLIENT_ID clientId = { 0 };
    NTSTATUS status;

    *outThreadId = 0;
    if (startAddress < 0x10000ULL || startAddress >= 0x00007FFFFFFFFFFFULL)
        return STATUS_INVALID_PARAMETER;

    status = WmLookupTargetProcess(pid, FALSE, &process);
    if (!NT_SUCCESS(status)) return status;

    status = ObOpenObjectByPointer(process, OBJ_KERNEL_HANDLE, NULL,
                                   PROCESS_CREATE_THREAD, *PsProcessType,
                                   KernelMode, &hProc);
    ObDereferenceObject(process);
    if (!NT_SUCCESS(status)) return status;

    status = RtlCreateUserThread(hProc, NULL, FALSE, 0, 0, 0,
                                 (PVOID)startAddress, (PVOID)parameter,
                                 &hThread, &clientId);
    ZwClose(hProc);
    if (!NT_SUCCESS(status)) return status;

    *outThreadId = (ULONG)(ULONG_PTR)clientId.UniqueThread;
    ZwClose(hThread);
    return STATUS_SUCCESS;
}

static NTSTATUS WmFreeRemote(ULONG pid, ULONG_PTR address) {
    PEPROCESS process = NULL;
    HANDLE hProc = NULL;
    NTSTATUS status;
    PVOID base;
    SIZE_T regionSize = 0;

    if (address < 0x10000ULL || address >= 0x00007FFFFFFFFFFFULL)
        return STATUS_INVALID_PARAMETER;

    status = WmLookupTargetProcess(pid, FALSE, &process);
    if (!NT_SUCCESS(status)) return status;

    status = ObOpenObjectByPointer(process, OBJ_KERNEL_HANDLE, NULL,
                                   PROCESS_VM_OPERATION, *PsProcessType,
                                   KernelMode, &hProc);
    if (NT_SUCCESS(status)) {
        base = (PVOID)address;
        status = ZwFreeVirtualMemory(hProc, &base, &regionSize, MEM_RELEASE);
        ZwClose(hProc);
    }
    ObDereferenceObject(process);
    return status;
}

static NTSTATUS WmProtectRemote(ULONG pid, ULONG_PTR address, SIZE_T size,
    ULONG protect, PULONG oldProtect) {
    PEPROCESS process = NULL;
    HANDLE hProc = NULL;
    PVOID base = (PVOID)address;
    SIZE_T region = size;
    NTSTATUS status;

    *oldProtect = 0;
    if (address < 0x10000ULL || address >= 0x00007FFFFFFFFFFFULL || !size || size > 0x2000000)
        return STATUS_INVALID_PARAMETER;
    if (protect != PAGE_READONLY && protect != PAGE_READWRITE &&
        protect != PAGE_EXECUTE_READ && protect != PAGE_WRITECOPY &&
        protect != PAGE_EXECUTE_WRITECOPY)
        return STATUS_INVALID_PARAMETER;

    status = WmLookupTargetProcess(pid, FALSE, &process);
    if (!NT_SUCCESS(status)) return status;

    status = ObOpenObjectByPointer(process, OBJ_KERNEL_HANDLE, NULL,
                                   PROCESS_VM_OPERATION, *PsProcessType,
                                   KernelMode, &hProc);
    ObDereferenceObject(process);
    if (!NT_SUCCESS(status)) return status;

    status = ZwProtectVirtualMemory(hProc, &base, &region, protect, oldProtect);
    ZwClose(hProc);
    return status;
}

typedef struct _WM_MBI64 {
    PVOID BaseAddress;
    PVOID AllocationBase;
    ULONG AllocationProtect;
    USHORT PartitionId;
    USHORT Pad1;
    SIZE_T RegionSize;
    ULONG State;
    ULONG Protect;
    ULONG Type;
    ULONG Pad2;
} WM_MBI64, *PWM_MBI64;

static NTSTATUS WmQueryVirtualMemory(ULONG pid, ULONG_PTR address, PWM_VQUERY_RESP outResp) {
    PEPROCESS process = NULL;
    HANDLE hProc = NULL;
    WM_MBI64 mbi;
    SIZE_T retLen = 0;
    NTSTATUS status;

    RtlZeroMemory(outResp, sizeof(*outResp));
    if (address >= 0x00007FFFFFFF0000ULL) return STATUS_INVALID_PARAMETER;

    status = WmLookupTargetProcess(pid, TRUE, &process);
    if (!NT_SUCCESS(status)) return status;

    status = ObOpenObjectByPointer(process, OBJ_KERNEL_HANDLE, NULL,
                                   PROCESS_QUERY_INFORMATION, *PsProcessType,
                                   KernelMode, &hProc);
    ObDereferenceObject(process);
    if (!NT_SUCCESS(status)) return status;

    RtlZeroMemory(&mbi, sizeof(mbi));
    status = ZwQueryVirtualMemory(hProc, (PVOID)address, 0, &mbi, sizeof(mbi), &retLen);
    ZwClose(hProc);
    if (!NT_SUCCESS(status)) return status;

    outResp->base = (ULONGLONG)(ULONG_PTR)mbi.BaseAddress;
    outResp->regionSize = (ULONGLONG)mbi.RegionSize;
    outResp->state = mbi.State;
    outResp->protect = mbi.Protect;
    outResp->type = mbi.Type;
    return STATUS_SUCCESS;
}

static NTSTATUS WmImageBaseOf(ULONG pid, PULONG_PTR imageBase) {
    PEPROCESS process = NULL;
    NTSTATUS status;

    *imageBase = 0;
    status = WmLookupTargetProcess(pid, TRUE, &process);
    if (!NT_SUCCESS(status)) return status;

    PPEB peb = PsGetProcessPeb(process);
    if (!peb) {
        ObDereferenceObject(process);
        return STATUS_UNSUCCESSFUL;
    }

    SIZE_T transferred = 0;
    status = WmCopyAcross(process, (ULONG_PTR)peb + 0x10,
        PsGetCurrentProcess(), (ULONG_PTR)imageBase, sizeof(ULONG_PTR), &transferred);
    ObDereferenceObject(process);

    if (NT_SUCCESS(status) && transferred != sizeof(ULONG_PTR))
        return STATUS_PARTIAL_COPY;
    return status;
}

// ---------------------------------------------------------------- dispatch

static NTSTATUS WmCreate(PDEVICE_OBJECT deviceObject, PIRP irp) {
    UNREFERENCED_PARAMETER(deviceObject);

    if (InterlockedCompareExchange(&g_unloadArmed, 0, 0) != 0 ||
        WmIsDisallowedCaller(PsGetCurrentProcess())) {
        irp->IoStatus.Status = STATUS_ACCESS_DENIED;
        irp->IoStatus.Information = 0;
        IoCompleteRequest(irp, IO_NO_INCREMENT);
        return STATUS_ACCESS_DENIED;
    }

    const LONG callerPid = (LONG)(ULONG_PTR)PsGetCurrentProcessId();
    for (;;) {
        const LONG cur = InterlockedCompareExchange(&g_ownerPid, callerPid, 0);
        if (cur == 0 || cur == callerPid) break;

        PEPROCESS ownerProc = NULL;
        if (NT_SUCCESS(PsLookupProcessByProcessId((HANDLE)(ULONG_PTR)cur, &ownerProc))) {
            ObDereferenceObject(ownerProc);
            irp->IoStatus.Status = STATUS_ACCESS_DENIED;
            irp->IoStatus.Information = 0;
            IoCompleteRequest(irp, IO_NO_INCREMENT);
            return STATUS_ACCESS_DENIED;
        }
        InterlockedCompareExchange(&g_ownerPid, callerPid, cur);
    }

    InterlockedIncrement(&g_openHandles);
    irp->IoStatus.Status = STATUS_SUCCESS;
    irp->IoStatus.Information = 0;
    IoCompleteRequest(irp, IO_NO_INCREMENT);
    return STATUS_SUCCESS;
}

static NTSTATUS WmClose(PDEVICE_OBJECT deviceObject, PIRP irp) {
    UNREFERENCED_PARAMETER(deviceObject);
    if (InterlockedDecrement(&g_openHandles) <= 0) {
        InterlockedExchange(&g_openHandles, 0);
        InterlockedExchange(&g_ownerPid, 0);
        if (InterlockedCompareExchange(&g_unloadArmed, 0, 0) != 0) {
            g_key = 0;
            RtlSecureZeroMemory(g_nameToken, sizeof(g_nameToken));
        }
    }
    irp->IoStatus.Status = STATUS_SUCCESS;
    irp->IoStatus.Information = 0;
    IoCompleteRequest(irp, IO_NO_INCREMENT);
    return STATUS_SUCCESS;
}

static NTSTATUS WmDispatch(PDEVICE_OBJECT deviceObject, PIRP irp) {
    UNREFERENCED_PARAMETER(deviceObject);

    PIO_STACK_LOCATION stack = IoGetCurrentIrpStackLocation(irp);
    ULONG controlCode = stack->Parameters.DeviceIoControl.IoControlCode;
    PVOID systemBuffer = irp->AssociatedIrp.SystemBuffer;
    ULONG inputLength = stack->Parameters.DeviceIoControl.InputBufferLength;
    ULONG outputLength = stack->Parameters.DeviceIoControl.OutputBufferLength;
    NTSTATUS status = STATUS_INVALID_PARAMETER;
    ULONG information = 0;

    const LONG callerPid = (LONG)(ULONG_PTR)PsGetCurrentProcessId();
    if (callerPid == 0 || callerPid != InterlockedCompareExchange(&g_ownerPid, 0, 0)) {
        irp->IoStatus.Status = STATUS_ACCESS_DENIED;
        irp->IoStatus.Information = 0;
        IoCompleteRequest(irp, IO_NO_INCREMENT);
        return STATUS_ACCESS_DENIED;
    }

    __try {
        if (inputLength >= sizeof(ULONG) && systemBuffer) {
            ULONG key = *(ULONG*)systemBuffer;

            if (key == 0 || key != g_key) {
                status = STATUS_ACCESS_DENIED;
            } else if (controlCode == WM_IO_READ) {
                WM_PACKET p;
                if (inputLength < sizeof(p)) {
                    status = STATUS_INVALID_PARAMETER;
                } else {
                    RtlCopyMemory(&p, systemBuffer, sizeof(p));
                    if (p.size == 0 || p.size > WM_MAX_TRANSFER || p.size > outputLength) {
                        status = STATUS_INVALID_PARAMETER;
                    } else {
                        status = WmReadRemote(p.pid, p.address, systemBuffer, (SIZE_T)p.size);
                        if (NT_SUCCESS(status)) information = (ULONG)p.size;
                    }
                }
            } else if (controlCode == WM_IO_WRITE) {
                WM_PACKET p;
                if (inputLength < sizeof(p)) {
                    status = STATUS_INVALID_PARAMETER;
                } else {
                    RtlCopyMemory(&p, systemBuffer, sizeof(p));
                    if (p.size == 0 || p.size > WM_MAX_TRANSFER || p.size > inputLength - sizeof(p)) {
                        status = STATUS_INVALID_PARAMETER;
                    } else {
                        status = WmWriteRemote(p.pid, p.address,
                            (PUCHAR)systemBuffer + sizeof(p), (SIZE_T)p.size);
                    }
                }
            } else if (controlCode == WM_IO_WRITE_PHYS) {
                WM_PACKET p;
                if (inputLength < sizeof(p)) {
                    status = STATUS_INVALID_PARAMETER;
                } else {
                    RtlCopyMemory(&p, systemBuffer, sizeof(p));
                    if (p.size == 0 || p.size > WM_MAX_TRANSFER || p.size > inputLength - sizeof(p)) {
                        status = STATUS_INVALID_PARAMETER;
                    } else {
                        status = WmWritePhysical(p.pid, p.address,
                            (PUCHAR)systemBuffer + sizeof(p), (SIZE_T)p.size);
                    }
                }
            } else if (controlCode == WM_IO_BASE) {
                WM_PACKET p;
                if (inputLength < sizeof(p) || outputLength < sizeof(ULONG_PTR)) {
                    status = (inputLength < sizeof(p)) ? STATUS_INVALID_PARAMETER : STATUS_BUFFER_TOO_SMALL;
                } else {
                    RtlCopyMemory(&p, systemBuffer, sizeof(p));
                    ULONG_PTR base = 0;
                    status = WmImageBaseOf(p.pid, &base);
                    if (NT_SUCCESS(status)) {
                        *(ULONG_PTR*)systemBuffer = base;
                        information = sizeof(ULONG_PTR);
                    }
                }
            } else if (controlCode == WM_IO_PEB) {
                WM_PACKET p;
                if (inputLength < sizeof(p) || outputLength < sizeof(ULONG_PTR)) {
                    status = (inputLength < sizeof(p)) ? STATUS_INVALID_PARAMETER : STATUS_BUFFER_TOO_SMALL;
                } else {
                    RtlCopyMemory(&p, systemBuffer, sizeof(p));
                    PEPROCESS process = NULL;
                    status = WmLookupTargetProcess(p.pid, TRUE, &process);
                    if (NT_SUCCESS(status)) {
                        PPEB peb = PsGetProcessPeb(process);
                        ObDereferenceObject(process);
                        if (!peb) {
                            status = STATUS_UNSUCCESSFUL;
                        } else {
                            *(ULONG_PTR*)systemBuffer = (ULONG_PTR)peb;
                            information = sizeof(ULONG_PTR);
                        }
                    }
                }
            } else if (controlCode == WM_IO_BATCH) {
                WM_BATCH req;
                if (inputLength >= sizeof(WM_BATCH))
                    RtlCopyMemory(&req, systemBuffer, sizeof(WM_BATCH));
                else
                    RtlZeroMemory(&req, sizeof(WM_BATCH));

                if (req.count == 0 || req.count > WM_BATCH_MAX ||
                    inputLength < sizeof(WM_BATCH) ||
                    req.count > outputLength ||
                    req.total > outputLength - req.count ||
                    req.total > WM_MAX_TRANSFER ||
                    req.count > WM_MAX_TRANSFER - req.total) {
                    status = STATUS_INVALID_PARAMETER;
                } else {
                    PEPROCESS process = NULL;
                    status = WmLookupTargetProcess(req.pid, TRUE, &process);
                    if (NT_SUCCESS(status)) {
                        PUCHAR base = (PUCHAR)systemBuffer;
                        PUCHAR flags = base + req.total;
                        RtlZeroMemory(base, (SIZE_T)req.total + (SIZE_T)req.count);

                        for (ULONG i = 0; i < req.count; i++) {
                            PWM_ITEM it = &req.items[i];
                            flags[i] = 0;
                            if (it->size == 0 ||
                                it->offset > req.total ||
                                it->size > req.total - it->offset ||
                                it->size > WM_MAX_TRANSFER) continue;
                            SIZE_T transferred = 0;
                            NTSTATUS st = WmCopyAcross(process, it->address,
                                PsGetCurrentProcess(), (ULONG_PTR)(base + it->offset),
                                (SIZE_T)it->size, &transferred);
                            if (NT_SUCCESS(st) && transferred == it->size)
                                flags[i] = 1;
                            else
                                RtlZeroMemory(base + it->offset, it->size);
                        }
                        ObDereferenceObject(process);
                        information = req.total + req.count;
                    }
                }
            } else if (controlCode == WM_IO_ALLOC) {
                WM_ALLOC_REQ req;
                if (inputLength < sizeof(req)) {
                    status = STATUS_INVALID_PARAMETER;
                } else {
                    RtlCopyMemory(&req, systemBuffer, sizeof(req));
                    ULONG_PTR allocated = 0;
                    if (outputLength < sizeof(ULONG_PTR) || req.size == 0) {
                        status = STATUS_BUFFER_TOO_SMALL;
                    } else {
                        status = WmAllocRemote(req.pid, (SIZE_T)req.size, req.protect, &allocated);
                        if (NT_SUCCESS(status)) {
                            *(ULONG_PTR*)systemBuffer = allocated;
                            information = (ULONG)sizeof(ULONG_PTR);
                        }
                    }
                }
            } else if (controlCode == WM_IO_THREAD) {
                WM_THREAD_REQ req;
                if (inputLength < sizeof(req)) {
                    status = STATUS_INVALID_PARAMETER;
                } else {
                    RtlCopyMemory(&req, systemBuffer, sizeof(req));
                    ULONG tid = 0;
                    if (outputLength < sizeof(ULONG)) {
                        status = STATUS_BUFFER_TOO_SMALL;
                    } else {
                        status = WmStartThread(req.pid, (ULONG_PTR)req.start,
                            (ULONG_PTR)req.parameter, &tid);
                        if (NT_SUCCESS(status)) {
                            *(ULONG*)systemBuffer = tid;
                            information = (ULONG)sizeof(ULONG);
                        }
                    }
                }
            } else if (controlCode == WM_IO_PROTECT) {
                WM_PROTECT_REQ req;
                if (inputLength < sizeof(req)) {
                    status = STATUS_INVALID_PARAMETER;
                } else {
                    RtlCopyMemory(&req, systemBuffer, sizeof(req));
                    ULONG oldProtect = 0;
                    if (outputLength < sizeof(ULONG)) {
                        status = STATUS_BUFFER_TOO_SMALL;
                    } else {
                        status = WmProtectRemote(req.pid, (ULONG_PTR)req.address,
                            (SIZE_T)req.size, req.protect, &oldProtect);
                        if (NT_SUCCESS(status)) {
                            *(ULONG*)systemBuffer = oldProtect;
                            information = (ULONG)sizeof(ULONG);
                        }
                    }
                }
            } else if (controlCode == WM_IO_FREE) {
                WM_FREE_REQ req;
                if (inputLength < sizeof(req)) {
                    status = STATUS_INVALID_PARAMETER;
                } else {
                    RtlCopyMemory(&req, systemBuffer, sizeof(req));
                    status = WmFreeRemote(req.pid, (ULONG_PTR)req.address);
                }
            } else if (controlCode == WM_IO_VQUERY) {
                WM_VQUERY_REQ req;
                if (inputLength < sizeof(req)) {
                    status = STATUS_INVALID_PARAMETER;
                } else if (outputLength < sizeof(WM_VQUERY_RESP)) {
                    status = STATUS_BUFFER_TOO_SMALL;
                } else {
                    RtlCopyMemory(&req, systemBuffer, sizeof(req));
                    WM_VQUERY_RESP resp;
                    status = WmQueryVirtualMemory(req.pid, (ULONG_PTR)req.address, &resp);
                    if (NT_SUCCESS(status)) {
                        RtlCopyMemory(systemBuffer, &resp, sizeof(resp));
                        information = (ULONG)sizeof(resp);
                    }
                }
            } else if (controlCode == WM_IO_UNLOAD) {
                if (InterlockedCompareExchange(&g_unloadArmed, 1, 0) == 0) {
                    if (deviceObject && deviceObject->DriverObject) {
                        deviceObject->DriverObject->DriverUnload = NULL;
                        deviceObject->DriverObject->MajorFunction[IRP_MJ_CREATE] = NULL;
                        deviceObject->DriverObject->MajorFunction[IRP_MJ_DEVICE_CONTROL] = NULL;
                        ObMakeTemporaryObject(deviceObject->DriverObject);
                    }
                    if (deviceObject) {
                        IoDeleteDevice(deviceObject);
                    }
                }
                status = STATUS_SUCCESS;
            }
        }
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        status = GetExceptionCode();
        information = 0;
    }

    irp->IoStatus.Status = status;
    irp->IoStatus.Information = information;
    IoCompleteRequest(irp, IO_NO_INCREMENT);
    return status;
}

// ---------------------------------------------------------------- init

static NTSTATUS WmInit(PDRIVER_OBJECT driverObject, PUNICODE_STRING registryPath) {
    static const USHORT kDevPrefix[] = {
        XW('\\'), XW('D'), XW('e'), XW('v'), XW('i'), XW('c'), XW('e'), XW('\\')
    };
    UNREFERENCED_PARAMETER(registryPath);

    UNICODE_STRING deviceName;
    PDEVICE_OBJECT device = NULL;
    NTSTATUS status = STATUS_OBJECT_NAME_COLLISION;
    WCHAR nameBuf[48];

    for (ULONG attempt = 0; attempt < 10 && status == STATUS_OBJECT_NAME_COLLISION; attempt++) {
        RtlZeroMemory(nameBuf, sizeof(nameBuf));
        const USHORT prefixLen = (USHORT)(sizeof(kDevPrefix) / sizeof(kDevPrefix[0]));
        WmDecodeW(kDevPrefix, prefixLen, nameBuf);
        USHORT pos = prefixLen;
        for (USHORT i = 0; i < WM_NAME_CHARS; i++) nameBuf[pos++] = g_nameToken[i];
        if (attempt > 0) {
            ULONG val = attempt;
            WCHAR digits[12];
            int dn = 0;
            do { digits[dn++] = (WCHAR)(L'0' + (val % 10)); val /= 10; } while (val);
            while (dn > 0 && pos + 1 < 48) nameBuf[pos++] = digits[--dn];
        }
        nameBuf[pos] = L'\0';
        RtlInitUnicodeString(&deviceName, nameBuf);

        status = IoCreateDevice(driverObject, 0, &deviceName, FILE_DEVICE_UNKNOWN,
            FILE_DEVICE_SECURE_OPEN, FALSE, &device);
    }
    RtlSecureZeroMemory(nameBuf, sizeof(nameBuf));
    if (!NT_SUCCESS(status)) return status;

    device->Flags |= DO_BUFFERED_IO;
    device->Flags &= ~DO_DEVICE_INITIALIZING;

    driverObject->MajorFunction[IRP_MJ_CREATE] = WmCreate;
    driverObject->MajorFunction[IRP_MJ_CLOSE] = WmClose;
    driverObject->MajorFunction[IRP_MJ_DEVICE_CONTROL] = WmDispatch;
    return STATUS_SUCCESS;
}

static VOID WmScrubSelfHeaders(PVOID anyCode) {
    ULONG_PTR cursor = ((ULONG_PTR)anyCode) & ~0xFFFULL;
    for (ULONG page = 0; page < 16; ++page, cursor -= 0x1000ULL) {
        if (!MmIsAddressValid((PVOID)cursor)) continue;
        if (*(USHORT*)cursor != 0x5A4D) continue;
        ULONG lfanew = *(ULONG*)(cursor + 0x3C);
        if (lfanew < 0x40 || lfanew > 0x300) continue;
        if (!MmIsAddressValid((PVOID)(cursor + lfanew + 0x18))) continue;
        if (*(ULONG*)(cursor + lfanew) != 0x4550) continue;
        if (*(USHORT*)(cursor + lfanew + 4) != 0x8664) continue;

        USHORT numSec = *(USHORT*)(cursor + lfanew + 6);
        USHORT optSize = *(USHORT*)(cursor + lfanew + 20);
        ULONG secOff = lfanew + 24 + optSize;
        for (USHORT i = 0; i < numSec && (secOff + 40 * (i + 1)) <= 0x1000; ++i) {
            PUCHAR secHdr = (PUCHAR)(cursor + secOff + 40 * i);
            if (MmIsAddressValid(secHdr)) RtlSecureZeroMemory(secHdr, 8);
        }
        RtlSecureZeroMemory((PVOID)(cursor + lfanew), 4);
        RtlSecureZeroMemory((PVOID)(cursor + 0x40), lfanew - 0x40);
        RtlSecureZeroMemory((PVOID)cursor, 0x3C);
        break;
    }
}

static NTSTATUS WmRegisterSync(VOID) {
    static const USHORT kDrvPrefix[] = {
        XW('\\'), XW('D'), XW('r'), XW('i'), XW('v'), XW('e'), XW('r'), XW('\\')
    };

    ULONG bootId = 0;
    if (!NT_SUCCESS(WmReadBootId(&bootId)) || bootId == 0) {
        LARGE_INTEGER systemTime;
        KeQuerySystemTime(&systemTime);
        bootId = systemTime.LowPart ^ systemTime.HighPart;
    }
    g_key = WmComputeKey(bootId);
    WmMakeNameToken(bootId);

    NTSTATUS status = STATUS_OBJECT_NAME_COLLISION;
    WCHAR nameBuf[48];
    for (ULONG attempt = 0; attempt < 10 && status == STATUS_OBJECT_NAME_COLLISION; attempt++) {
        UNICODE_STRING driverName;
        RtlZeroMemory(nameBuf, sizeof(nameBuf));
        const USHORT prefixLen = (USHORT)(sizeof(kDrvPrefix) / sizeof(kDrvPrefix[0]));
        WmDecodeW(kDrvPrefix, prefixLen, nameBuf);
        USHORT pos = prefixLen;
        for (USHORT i = 0; i < WM_NAME_CHARS; i++) nameBuf[pos++] = g_nameToken[i];
        if (attempt > 0) {
            ULONG val = attempt;
            WCHAR digits[12];
            int dn = 0;
            do { digits[dn++] = (WCHAR)(L'0' + (val % 10)); val /= 10; } while (val);
            while (dn > 0 && pos + 1 < 48) nameBuf[pos++] = digits[--dn];
        }
        nameBuf[pos] = L'\0';
        RtlInitUnicodeString(&driverName, nameBuf);

        status = IoCreateDriver(&driverName, WmInit);
    }
    RtlSecureZeroMemory(nameBuf, sizeof(nameBuf));
    return status;
}

NTSTATUS DriverEntry(PVOID parameterOne, PVOID parameterTwo) {
    UNREFERENCED_PARAMETER(parameterOne);
    UNREFERENCED_PARAMETER(parameterTwo);

    if (KeGetCurrentIrql() != PASSIVE_LEVEL) return STATUS_INVALID_LEVEL;
    const NTSTATUS status = WmRegisterSync();
    if (NT_SUCCESS(status)) {
        WmScrubSelfHeaders((PVOID)DriverEntry);
    }
    return status;
}

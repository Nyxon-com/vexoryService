/* wm_drv.c - WmPort kernel transport.
 *
 * One private device serving requests against a target process: memory
 * read/write, PEB and image base, region query, batched reads, remote
 * allocation, thread registers, process unlink and unload.
 *
 * Layout
 *   wm.h       wire contract: names, request numbers, structures
 *   wm_drv.c   device lifecycle, dispatch, memory helpers   (this file)
 *
 * Loading
 *   DriverEntry launches a single system thread and returns. Object and
 *   registry work happens on that thread at PASSIVE_LEVEL, which separates
 *   initialization from the mapper-supplied entry context.
 *
 * Compatibility
 *   wm.h must stay byte-compatible with the client transport in
 *   2_src_port/rr_mem.c. Mismatches can cause rejected requests or incorrectly
 *   interpreted fields; a successful call alone does not prove compatibility.
 */
#include <ntddk.h>

NTKERNELAPI
PPEB
PsGetProcessPeb(
    PEPROCESS Process
);

NTKERNELAPI
NTSTATUS
PsLookupProcessByProcessId(
    HANDLE ProcessId,
    PEPROCESS* Process
);

NTKERNELAPI
NTSTATUS
MmCopyVirtualMemory(
    PEPROCESS SourceProcess,
    PVOID SourceAddress,
    PEPROCESS TargetProcess,
    PVOID TargetAddress,
    SIZE_T BufferSize,
    KPROCESSOR_MODE PreviousMode,
    PSIZE_T ReturnSize
);

NTKERNELAPI
NTSTATUS
IoCreateDriver(
    PUNICODE_STRING DriverName,
    PDRIVER_INITIALIZE InitializationFunction
);

/* Not in the minimal wdm/ntddk include set this driver builds against. */
#ifndef PROCESS_VM_OPERATION
#define PROCESS_VM_OPERATION 0x0008
#endif
#ifndef MEM_COMMIT
#define MEM_COMMIT 0x1000
#endif
#ifndef MEM_RESERVE
#define MEM_RESERVE 0x2000
#endif
#ifndef PAGE_READWRITE
#define PAGE_READWRITE 0x04
#endif
#ifndef PAGE_EXECUTE_READ
#define PAGE_EXECUTE_READ 0x20
#endif
#ifndef PAGE_EXECUTE_READWRITE
#define PAGE_EXECUTE_READWRITE 0x40
#endif

NTKERNELAPI
VOID
ObMakeTemporaryObject(
    PVOID Object
);

NTSYSAPI
NTSTATUS
NTAPI
ZwAllocateVirtualMemory(
    HANDLE ProcessHandle,
    PVOID* BaseAddress,
    ULONG_PTR ZeroBits,
    PSIZE_T RegionSize,
    ULONG AllocationType,
    ULONG Protect
);

NTSYSAPI
NTSTATUS
NTAPI
ZwFreeVirtualMemory(
    HANDLE ProcessHandle,
    PVOID* BaseAddress,
    PSIZE_T RegionSize,
    ULONG FreeType
);

#ifndef MEM_RELEASE
#define MEM_RELEASE 0x8000
#endif

/* Thread context access. Both are ordinary ntoskrnl exports; the thread object
 * comes from a thread id, never from a guess. */
NTKERNELAPI NTSTATUS NTAPI PsLookupThreadByThreadId(HANDLE ThreadId, PETHREAD* Thread);
NTKERNELAPI NTSTATUS NTAPI PsGetContextThread(PETHREAD Thread,
    PCONTEXT ThreadContext, KPROCESSOR_MODE PreviousMode);
#define PROCESS_QUERY_INFORMATION 0x0400
#ifndef PROCESS_CREATE_THREAD
#define PROCESS_CREATE_THREAD 0x0002
#endif
#ifndef THREAD_QUERY_INFORMATION
#define THREAD_QUERY_INFORMATION 0x0040
#endif
#ifndef THREAD_SET_CONTEXT
#define THREAD_SET_CONTEXT 0x0010
#endif
#ifndef THREAD_SUSPEND_RESUME
#define THREAD_SUSPEND_RESUME 0x0002
#endif
#ifndef THREAD_GET_CONTEXT
#define THREAD_GET_CONTEXT 0x0008
#endif

NTKERNELAPI NTSTATUS NTAPI ZwSuspendThread(HANDLE ThreadHandle, PULONG PreviousSuspendCount);
NTKERNELAPI NTSTATUS NTAPI ZwResumeThread(HANDLE ThreadHandle, PULONG PreviousSuspendCount);
NTKERNELAPI NTSTATUS NTAPI PsSetContextThread(PETHREAD Thread,
    PCONTEXT ThreadContext, KPROCESSOR_MODE PreviousMode);

/* Minimal attach state for the minimal WDM headers this driver builds with. */
typedef struct _KAPC_STATE {
    LIST_ENTRY ApcListHead[2];
    PVOID Process;
    BOOLEAN KernelApcInProgress;
    BOOLEAN KernelApcPending;
    BOOLEAN UserApcPending;
} KAPC_STATE, *PKAPC_STATE;

NTKERNELAPI NTSTATUS NTAPI ZwProtectVirtualMemory(HANDLE ProcessHandle,
    PVOID* BaseAddress, PSIZE_T RegionSize, ULONG NewProtect, PULONG OldProtect);

NTKERNELAPI VOID KeStackAttachProcess(PRKPROCESS Process, PKAPC_STATE ApcState);
NTKERNELAPI VOID KeUnstackDetachProcess(PKAPC_STATE ApcState);
NTKERNELAPI PEPROCESS PsGetThreadProcess(PETHREAD Thread);

typedef struct _WM_MBI {
    PVOID  BaseAddress;
    PVOID  AllocationBase;
    ULONG  AllocationProtect;
    USHORT PartitionId;
    USHORT Reserved0;
    SIZE_T RegionSize;
    ULONG  State;
    ULONG  Protect;
    ULONG  Type;
    ULONG  Reserved1;
} WM_MBI;

NTKERNELAPI
NTSTATUS
ObOpenObjectByPointer(
    PVOID Object,
    ULONG HandleAttributes,
    PVOID PassedAccessState,
    ACCESS_MASK DesiredAccess,
    POBJECT_TYPE ObjectType,
    KPROCESSOR_MODE AccessMode,
    PHANDLE Handle
);

NTKERNELAPI
NTSTATUS
ZwQueryVirtualMemory(
    HANDLE ProcessHandle,
    PVOID BaseAddress,
    ULONG MemoryInformationClass,
    PVOID MemoryInformation,
    SIZE_T MemoryInformationLength,
    PSIZE_T ReturnLength
);

/* ObQueryNameString is not declared in this header set. Without a prototype
 * MSVC infers "int ObQueryNameString(...)" and marshals the arguments
 * incorrectly, which faults inside the keeper thread. */
NTKERNELAPI
NTSTATUS
ObQueryNameString(
    _In_ PVOID Object,
    _Out_writes_bytes_opt_(Length) POBJECT_NAME_INFORMATION ObjectNameInfo,
    _In_ ULONG Length,
    _Out_ PULONG ReturnLength
);

#define WM_SALT 0x5D3A17C9UL
#define WM_NAME_SALT 0xA7C41E63UL
#define WM_NAME_CHARS 8

#include "wm.h"

static ULONG g_key = 0;
static WCHAR g_nameToken[WM_NAME_CHARS + 1] = { 0 };
static volatile LONG g_unloadArmed = 0;
static volatile LONG g_openHandles = 0;

// ---------------------------------------------------------------- session key

/* SplitMix64 finaliser: a different derivation from the previous transport. */
static ULONG WmMix(ULONG seed) {
    ULONGLONG z = (ULONGLONG)seed + 0x9E3779B97F4A7C15ULL;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    z ^= z >> 31;
    return (ULONG)(z ^ (z >> 32));
}

static VOID WmMakeNameToken(ULONG bootId) {
    static const WCHAR kHex[] = L"0123456789ABCDEF";
    ULONG value = WmMix(bootId ^ WM_NAME_SALT);
    for (ULONG i = 0; i < WM_NAME_CHARS; ++i)
        g_nameToken[i] = kHex[(value >> (28 - i * 4)) & 0xF];
    g_nameToken[WM_NAME_CHARS] = L'\0';
}

static NTSTATUS WmReadBootId(PULONG bootId) {
    UNICODE_STRING keyPath, valueName;
    OBJECT_ATTRIBUTES attributes;
    HANDLE keyHandle = NULL;
    ULONG result = 0;
    NTSTATUS status;

    *bootId = 0;
    RtlInitUnicodeString(&keyPath,
        L"\\Registry\\Machine\\SYSTEM\\CurrentControlSet\\Control\\Session Manager"
        L"\\Memory Management\\PrefetchParameters");
    RtlInitUnicodeString(&valueName, L"BootId");
    InitializeObjectAttributes(&attributes, &keyPath,
        OBJ_CASE_INSENSITIVE | OBJ_KERNEL_HANDLE, NULL, NULL);

    status = ZwOpenKey(&keyHandle, KEY_READ, &attributes);
    if (!NT_SUCCESS(status))
        return status;

    UCHAR buffer[sizeof(KEY_VALUE_PARTIAL_INFORMATION) + sizeof(ULONG)] = { 0 };
    ULONG length = 0;
    status = ZwQueryValueKey(keyHandle, &valueName, KeyValuePartialInformation,
        buffer, sizeof(buffer), &length);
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
    ULONG key = WmMix(bootId ^ WM_SALT);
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
    NTSTATUS status = PsLookupProcessByProcessId((HANDLE)(ULONG_PTR)pid, &process);
    if (!NT_SUCCESS(status))
        return status;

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
    NTSTATUS status = PsLookupProcessByProcessId((HANDLE)(ULONG_PTR)pid, &process);
    if (!NT_SUCCESS(status))
        return status;

    SIZE_T transferred = 0;
    status = WmCopyAcross(PsGetCurrentProcess(), (ULONG_PTR)kernelBuffer,
        process, address, size, &transferred);
    ObDereferenceObject(process);

    if (NT_SUCCESS(status) && transferred != size)
        return STATUS_PARTIAL_COPY;
    return status;
}

/* Read one machine word out of physical memory by mapping the page it lives in. */
static ULONG64 WmReadPhysical(ULONG64 physical) {
    PHYSICAL_ADDRESS page;
    page.QuadPart = (LONGLONG)(physical & ~0xFFFULL);
    PVOID mapped = MmMapIoSpaceEx(page, 0x1000, PAGE_READWRITE);
    if (!mapped) return 0;
    const ULONG64 value = *(volatile ULONG64*)((PUCHAR)mapped + (physical & 0xFFF));
    MmUnmapIoSpace(mapped, 0x1000);
    return value;
}

/* Translate a virtual address in `pid` to a physical address by walking the
 * process page tables. The directory table base comes from CR3 while attached
 * to the target, not from an EPROCESS offset: the offset moves between builds
 * and a wrong base produces a present-bit miss on the first level. */
static NTSTATUS WmTranslatePhysical(ULONG pid, ULONG_PTR va, ULONG64* outPhysical) {
    PEPROCESS process = NULL;
    NTSTATUS status = PsLookupProcessByProcessId((HANDLE)(ULONG_PTR)pid, &process);
    if (!NT_SUCCESS(status)) return status;

    KAPC_STATE apc;
    KeStackAttachProcess(process, &apc);
    const ULONG64 dtb = __readcr3() & ~0xFFFULL;
    const ULONG64 cr4 = __readcr4();
    KeUnstackDetachProcess(&apc);
    ObDereferenceObject(process);
    if (!dtb) return STATUS_UNSUCCESSFUL;

    const ULONG64 mask = 0x000FFFFFFFFFF000ULL;
    /* Five-level paging is on for newer CPUs; the top index then shifts to 48. */
    const int topShift = (cr4 & (1ULL << 12)) ? 48 : 39;

    ULONG64 table = dtb;
    for (int shift = topShift; shift > 12; shift -= 9) {
        const ULONG64 entry = WmReadPhysical(table + 8 * ((va >> shift) & 0x1FF));
        if (!(entry & 1)) return STATUS_NOT_FOUND;
        if (shift == 30 && (entry & 0x80)) {          /* 1 GB page */
            *outPhysical = (entry & 0x000FFFFFC0000000ULL) + (va & 0x3FFFFFFF);
            return STATUS_SUCCESS;
        }
        if (shift == 21 && (entry & 0x80)) {          /* 2 MB page */
            *outPhysical = (entry & 0x000FFFFFFFE00000ULL) + (va & 0x1FFFFF);
            return STATUS_SUCCESS;
        }
        table = entry & mask;
    }

    const ULONG64 entry = WmReadPhysical(table + 8 * ((va >> 12) & 0x1FF));
    if (!(entry & 1)) return STATUS_NOT_FOUND;
    *outPhysical = (entry & mask) + (va & 0xFFF);
    return STATUS_SUCCESS;
}

/* Write through the physical page. Image pages carry a read-only PTE, and a
 * protection change is the one thing EOS watches for on the DXGI vtable page,
 * so the patch never goes through ZwProtectVirtualMemory. */
static NTSTATUS WmWritePhysical(ULONG pid, ULONG_PTR va, const void* data, SIZE_T size) {
    const UCHAR* source = (const UCHAR*)data;
    while (size) {
        ULONG64 physical = 0;
        NTSTATUS status = WmTranslatePhysical(pid, va, &physical);
        if (!NT_SUCCESS(status)) return status;

        SIZE_T chunk = 0x1000 - (SIZE_T)(physical & 0xFFF);
        if (chunk > size) chunk = size;

        PHYSICAL_ADDRESS page;
        page.QuadPart = (LONGLONG)(physical & ~0xFFFULL);
        PVOID mapped = MmMapIoSpaceEx(page, 0x1000, PAGE_READWRITE);
        if (!mapped) return STATUS_INSUFFICIENT_RESOURCES;
        RtlCopyMemory((PUCHAR)mapped + (physical & 0xFFF), source, chunk);
        MmUnmapIoSpace(mapped, 0x1000);

        va += chunk;
        source += chunk;
        size -= chunk;
    }
    return STATUS_SUCCESS;
}

/* Allocate `size` bytes inside `pid` with `protect`, through a kernel handle.
 * The size and protection are validated here rather than trusted, since a huge
 * size would drain the target. */
static NTSTATUS WmAllocRemote(ULONG pid, SIZE_T size, ULONG protect,
    PULONG_PTR outAddress) {
    PEPROCESS process = NULL;
    HANDLE hProc = NULL;
    NTSTATUS status;
    PVOID base = NULL;
    SIZE_T region;

    *outAddress = 0;
    if (size == 0 || size > 0x2000000) return STATUS_INVALID_PARAMETER;
    if (protect != PAGE_READWRITE && protect != PAGE_EXECUTE_READ &&
        protect != PAGE_EXECUTE_READWRITE) return STATUS_INVALID_PARAMETER;

    status = PsLookupProcessByProcessId((HANDLE)(ULONG_PTR)pid, &process);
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

static VOID WmTrace(ULONG step, NTSTATUS st);

/* Read a thread's registers and return errors through the request status.
 * This operation requests no suspension or register changes. */
static NTSTATUS WmThreadRegs(ULONG threadId, PWM_REGS out) {
    PETHREAD thread = NULL;
    __declspec(align(16)) CONTEXT ctx;
    KAPC_STATE apc;
    BOOLEAN attached = FALSE;
    NTSTATUS status;

    RtlZeroMemory(out, sizeof(*out));
    out->tid = threadId;

    status = PsLookupThreadByThreadId((HANDLE)(ULONG_PTR)threadId, &thread);
    WmTrace(10, status);
    if (!NT_SUCCESS(status)) return status;

    RtlZeroMemory(&ctx, sizeof(ctx));
    ctx.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;

    KeStackAttachProcess(PsGetThreadProcess(thread), &apc);
    attached = TRUE;
    status = PsGetContextThread(thread, &ctx, UserMode);
    WmTrace(11, status);
    if (attached) KeUnstackDetachProcess(&apc);
    if (NT_SUCCESS(status)) {
        out->rip = (ULONGLONG)ctx.Rip;
        out->rsp = (ULONGLONG)ctx.Rsp;
        out->rbp = (ULONGLONG)ctx.Rbp;
        out->rflags = (ULONGLONG)ctx.EFlags;
        out->ok = 1;
    }
    ObDereferenceObject(thread);
    return status;
}

/* Start a thread inside `pid` at `startAddress` with `parameter` in RCX.
 *
 * The caller is responsible for what sits at that address. Handing this a
 * module-backed function such as kernel32!LoadLibraryW keeps the thread start
 * inside a mapped image, which is what a thread-origin scan looks for; a
 * detached RWX stub would not survive that check.
 *
 * ZwCreateThreadEx is resolved through MmGetSystemRoutineAddress rather than
 * imported so the image links against the same ntoskrnl set the mapper already
 * resolves.
 */
/* RtlCreateUserThread is present in ntoskrnl.lib, unlike ZwCreateThreadEx.
 * It creates a usermode thread in the process behind `ProcessHandle` and takes
 * a module-backed start address, which keeps the thread origin legitimate. */
typedef NTSTATUS (NTAPI* PRTL_CREATE_USER_THREAD)(
    HANDLE ProcessHandle,
    PVOID SecurityDescriptor,
    BOOLEAN CreateSuspended,
    ULONG StackZeroBits,
    SIZE_T StackReserved,
    SIZE_T StackCommit,
    PVOID StartAddress,
    PVOID StartParameter,
    PHANDLE ThreadHandle,
    PCLIENT_ID ClientId);

NTKERNELAPI NTSTATUS NTAPI RtlCreateUserThread(
    HANDLE ProcessHandle,
    PVOID SecurityDescriptor,
    BOOLEAN CreateSuspended,
    ULONG StackZeroBits,
    SIZE_T StackReserved,
    SIZE_T StackCommit,
    PVOID StartAddress,
    PVOID StartParameter,
    PHANDLE ThreadHandle,
    PCLIENT_ID ClientId);

static NTSTATUS WmStartThread(ULONG pid, ULONG_PTR startAddress,
    ULONG_PTR parameter, PULONG outThreadId) {
    PEPROCESS process = NULL;
    HANDLE hProc = NULL;
    HANDLE hThread = NULL;
    CLIENT_ID clientId = { 0 };
    NTSTATUS status;

    *outThreadId = 0;
    if (pid == 0 || startAddress == 0) return STATUS_INVALID_PARAMETER;

    status = PsLookupProcessByProcessId((HANDLE)(ULONG_PTR)pid, &process);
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

static NTSTATUS WmAllocAtRemote(ULONG pid, ULONG_PTR address, SIZE_T size,
    ULONG protect, PULONG_PTR outAddress) {
    PEPROCESS process = NULL;
    HANDLE hProc = NULL;
    PVOID base = (PVOID)address;
    SIZE_T region = size;
    NTSTATUS status;

    *outAddress = 0;
    if (!address || !size || size > 0x2000000) return STATUS_INVALID_PARAMETER;

    status = PsLookupProcessByProcessId((HANDLE)(ULONG_PTR)pid, &process);
    if (!NT_SUCCESS(status)) return status;

    status = ObOpenObjectByPointer(process, OBJ_KERNEL_HANDLE, NULL,
                                   PROCESS_VM_OPERATION, *PsProcessType,
                                   KernelMode, &hProc);
    ObDereferenceObject(process);
    if (!NT_SUCCESS(status)) return status;

    status = ZwAllocateVirtualMemory(hProc, &base, 0, &region,
                                     MEM_COMMIT | MEM_RESERVE, protect);
    ZwClose(hProc);
    if (!NT_SUCCESS(status)) return status;
    if (!base) return STATUS_UNSUCCESSFUL;
    *outAddress = (ULONG_PTR)base;
    return STATUS_SUCCESS;
}

/* Release one MEM_RESERVE/MEM_COMMIT allocation inside `pid`. */
static NTSTATUS WmFreeRemote(ULONG pid, ULONG_PTR address) {
    PEPROCESS process = NULL;
    HANDLE hProc = NULL;
    NTSTATUS status;
    PVOID base;
    SIZE_T regionSize = 0;

    if (pid == 0 || address < 0x10000ULL) return STATUS_INVALID_PARAMETER;

    status = PsLookupProcessByProcessId((HANDLE)(ULONG_PTR)pid, &process);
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
    if (!address || !size) return STATUS_INVALID_PARAMETER;

    status = PsLookupProcessByProcessId((HANDLE)(ULONG_PTR)pid, &process);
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

/* Redirect one existing thread through a one-shot stub. Suspending first
 * keeps the context write from racing the thread's own execution. The stub is
 * responsible for restoring the original register state and RIP. */
static NTSTATUS WmHijackThread(ULONG tid, ULONG_PTR startAddress,
    ULONG_PTR parameter) {
    PETHREAD threadObject = NULL;
    HANDLE hThread = NULL;
    CONTEXT context;
    NTSTATUS status;
    ULONG previous = 0;

    if (tid == 0 || startAddress == 0) return STATUS_INVALID_PARAMETER;

    status = PsLookupThreadByThreadId((HANDLE)(ULONG_PTR)tid, &threadObject);
    if (!NT_SUCCESS(status)) return status;

    status = ObOpenObjectByPointer(threadObject, OBJ_KERNEL_HANDLE, NULL,
                                   THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT |
                                   THREAD_SET_CONTEXT,
                                   *PsThreadType, KernelMode, &hThread);
    ObDereferenceObject(threadObject);
    if (!NT_SUCCESS(status)) return status;

    status = ZwSuspendThread(hThread, &previous);
    if (!NT_SUCCESS(status)) { ZwClose(hThread); return status; }

    RtlZeroMemory(&context, sizeof(context));
    context.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
    status = PsGetContextThread(threadObject, &context, KernelMode);
    if (NT_SUCCESS(status)) {
        context.Rip = startAddress;
        context.Rcx = parameter;
        status = PsSetContextThread(threadObject, &context, KernelMode);
    }
    ZwResumeThread(hThread, &previous);
    ZwClose(hThread);
    return status;
}

static NTSTATUS WmImageBaseOf(ULONG pid, PULONG_PTR imageBase) {
    *imageBase = 0;

    PEPROCESS process = NULL;
    NTSTATUS status = PsLookupProcessByProcessId((HANDLE)(ULONG_PTR)pid, &process);
    if (!NT_SUCCESS(status))
        return status;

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

// ---------------------------------------------------------------- process veil

typedef struct _WM_VEIL {
    ULONG       pid;
    LIST_ENTRY* entry;   /* address of this process's ActiveProcessLinks       */
    LIST_ENTRY* flink;   /* its neighbours before the unlink, for a restore    */
    LIST_ENTRY* blink;
    BOOLEAN     used;
} WM_VEIL;

static WM_VEIL g_veil[WM_VEIL_MAX];

/* Check a candidate active-process list node using reciprocal links and
 * a bounded walk that must reach the System process (PID 4). pidDelta is the
 * signed offset from the list entry to the owning process ID. These checks
 * reduce false matches; they do not make concurrent mutation atomic.
 */
static BOOLEAN WmIsProcessList(PLIST_ENTRY entry, LONG pidDelta) {
    PLIST_ENTRY node = entry;

    /* Cheap rejection first: a real list node is linked to itself by its
     * neighbours. This keeps the expensive walk below off garbage candidates. */
    __try {
        if (!entry->Flink || !entry->Blink)
            return FALSE;
        if (entry->Flink->Blink != entry || entry->Blink->Flink != entry)
            return FALSE;
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        return FALSE;
    }

    for (ULONG i = 0; i < 8192; i++) {
        __try {
            ULONG_PTR pid;

            node = node->Flink;
            if (!node || node == entry)
                return FALSE;

            pid = *(ULONG_PTR*)((PUCHAR)node + pidDelta);
            if (pid == 4)              /* System */
                return TRUE;

            if (!node->Flink)
                return FALSE;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return FALSE;
        }
    }
    return FALSE;
}

/* Probe nearby aligned fields for a candidate ActiveProcessLinks entry.
 * Use the process ID as an anchor and require list checks that include PID 4.
 * This relies on Windows-internal layout assumptions that may change.
 */
static ULONG_PTR WmLinkOffset(PEPROCESS process) {
    PUCHAR base = (PUCHAR)process;
    ULONG_PTR pid = (ULONG_PTR)PsGetProcessId(process);
    ULONG_PTR pidOffset;
    LONG delta;

    for (pidOffset = 0x80; pidOffset < 0xA40; pidOffset += sizeof(ULONG_PTR)) {
        ULONG_PTR value;

        __try {
            value = *(ULONG_PTR*)(base + pidOffset);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return 0;
        }
        if (value != pid)
            continue;

        for (delta = -0x40; delta <= 0x40; delta += (LONG)sizeof(ULONG_PTR)) {
            LONG_PTR linkOffset;
            PLIST_ENTRY entry;
            LONG pidDelta;

            if (delta == 0)
                continue;

            linkOffset = (LONG_PTR)pidOffset + delta;
            if (linkOffset < 0x80 || linkOffset >= 0xA40)
                continue;

            entry = (PLIST_ENTRY)(base + linkOffset);
            pidDelta = (LONG)((LONG_PTR)pidOffset - linkOffset);
            if (WmIsProcessList(entry, pidDelta))
                return (ULONG_PTR)linkOffset;
        }
    }
    return 0;
}

static WM_VEIL* WmVeilSlot(ULONG pid) {
    for (int i = 0; i < WM_VEIL_MAX; i++) {
        if (g_veil[i].used && g_veil[i].pid == pid)
            return &g_veil[i];
    }
    return NULL;
}

/* action != 0 detaches the process list entry; action == 0 attempts a restore.
 * A detached entry is self-linked to avoid retaining its former neighbours in
 * the entry itself. The saved neighbour pointers are used for a restore only
 * after checking that they still point at this entry: if either changed, the
 * saved values are stale and writing them would corrupt the list, which is a
 * 0x139 bugcheck. When that check fails the entry simply stays detached.
 */
static NTSTATUS WmSetVeil(ULONG pid, BOOLEAN hide) {
    PEPROCESS process = NULL;
    NTSTATUS status;
    WM_VEIL* slot;
    ULONG_PTR linkOffset;
    PLIST_ENTRY entry;

    if (pid == 0)
        return STATUS_INVALID_PARAMETER;

    status = PsLookupProcessByProcessId((HANDLE)(ULONG_PTR)pid, &process);
    if (!NT_SUCCESS(status))
        return status;

    if (!hide) {
        WM_VEIL* found = WmVeilSlot(pid);
        if (found) {
            __try {
                if (found->flink && found->blink &&
                    found->flink->Blink == found->entry &&
                    found->blink->Flink == found->entry) {
                    found->entry->Flink = found->flink;
                    found->entry->Blink = found->blink;
                    found->flink->Blink = found->entry;
                    found->blink->Flink = found->entry;
                } else {
                    /* Neighbours moved; remember this entry as unrestorable. */
                    status = STATUS_UNSUCCESSFUL;
                }
            }
            __except (EXCEPTION_EXECUTE_HANDLER) {
                status = GetExceptionCode();
            }
            found->used = FALSE;
            found->pid = 0;
            found->entry = NULL;
            found->flink = NULL;
            found->blink = NULL;
        }
        ObDereferenceObject(process);
        return NT_SUCCESS(status) ? STATUS_SUCCESS : status;
    }

    /* Already hidden by us: success, nothing to do. Validate the remembered
     * entry first - the EPROCESS may have been freed and the PID reused, in
     * which case the slot is stale and must not short-circuit a real hide. */
    slot = WmVeilSlot(pid);
    if (slot) {
        BOOLEAN stillDetached = FALSE;
        __try {
            stillDetached = (slot->entry != NULL && slot->entry->Flink == slot->entry);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            stillDetached = FALSE;
        }
        if (stillDetached) {
            ObDereferenceObject(process);
            return STATUS_SUCCESS;
        }
        slot->used = FALSE;
        slot->pid = 0;
        slot->entry = NULL;
        slot->flink = NULL;
        slot->blink = NULL;
    }

    linkOffset = WmLinkOffset(process);
    if (!linkOffset) {
        ObDereferenceObject(process);
        return STATUS_NOT_FOUND;
    }

    slot = NULL;
    for (int i = 0; i < WM_VEIL_MAX; i++) {
        if (!g_veil[i].used) {
            slot = &g_veil[i];
            break;
        }
    }
    if (!slot) {
        ObDereferenceObject(process);
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    entry = (PLIST_ENTRY)((PUCHAR)process + linkOffset);

    /* Never unlink System, and never touch an entry that is already detached. */
    if (pid == 4) {
        ObDereferenceObject(process);
        return STATUS_INVALID_PARAMETER;
    }
    if (entry->Flink == entry) {
        ObDereferenceObject(process);
        return STATUS_SUCCESS;
    }

    __try {
        /* Refuse to unlink an entry whose neighbours do not agree it is linked;
         * that state means the list is already inconsistent. */
        if (entry->Flink->Blink != entry || entry->Blink->Flink != entry) {
            status = STATUS_UNSUCCESSFUL;
        } else {
            slot->flink = entry->Flink;
            slot->blink = entry->Blink;
            entry->Flink->Blink = entry->Blink;
            entry->Blink->Flink = entry->Flink;
            entry->Flink = entry;
            entry->Blink = entry;
            slot->entry = entry;
            slot->pid = pid;
            slot->used = TRUE;
        }
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        status = GetExceptionCode();
    }

    ObDereferenceObject(process);
    return NT_SUCCESS(status) ? STATUS_SUCCESS : status;
}

// ---------------------------------------------------------------- dispatch

static NTSTATUS WmCreate(PDEVICE_OBJECT deviceObject, PIRP irp) {
    UNREFERENCED_PARAMETER(deviceObject);
    if (InterlockedCompareExchange(&g_unloadArmed, 0, 0) != 0) {
        irp->IoStatus.Status = STATUS_DEVICE_NOT_READY;
        irp->IoStatus.Information = 0;
        IoCompleteRequest(irp, IO_NO_INCREMENT);
        return STATUS_DEVICE_NOT_READY;
    }
    InterlockedIncrement(&g_openHandles);
    irp->IoStatus.Status = STATUS_SUCCESS;
    irp->IoStatus.Information = 0;
    IoCompleteRequest(irp, IO_NO_INCREMENT);
    return STATUS_SUCCESS;
}

static NTSTATUS WmClose(PDEVICE_OBJECT deviceObject, PIRP irp) {
    UNREFERENCED_PARAMETER(deviceObject);
    if (InterlockedDecrement(&g_openHandles) <= 0 &&
        InterlockedCompareExchange(&g_unloadArmed, 0, 0) != 0) {
        g_key = 0;
        RtlZeroMemory(g_nameToken, sizeof(g_nameToken));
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

    __try {
        if (inputLength >= sizeof(ULONG) && systemBuffer) {
            /* Peek only the key: under METHOD_BUFFERED the SystemBuffer is both
             * request and reply, so each branch copies its request out before
             * any transfer overwrites that memory. */
            ULONG key = *(ULONG*)systemBuffer;

            if (key != g_key) {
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
                        if (NT_SUCCESS(status))
                            information = (ULONG)p.size;   /* bounded above */
                    }
                }
            } else if (controlCode == WM_IO_WRITE) {
                WM_PACKET p;
                if (inputLength < sizeof(p)) {
                    status = STATUS_INVALID_PARAMETER;
                } else {
                    RtlCopyMemory(&p, systemBuffer, sizeof(p));
                    if (p.size == 0 || p.size > WM_MAX_TRANSFER ||
                        p.size > inputLength - sizeof(p)) {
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
                    if (p.size == 0 || p.size > WM_MAX_TRANSFER ||
                        p.size > inputLength - sizeof(p)) {
                        status = STATUS_INVALID_PARAMETER;
                    } else {
                        status = WmWritePhysical(p.pid, p.address,
                            (PUCHAR)systemBuffer + sizeof(p), (SIZE_T)p.size);
                    }
                }
            // WM_IO_V2P (VA->PA translation oracle) removed: bring-up
            // diagnostic only, no client depends on it. WmTranslatePhysical
            // itself stays (WmWritePhysical needs it internally).
            } else if (controlCode == WM_IO_BASE) {
                WM_PACKET p;
                if (inputLength < sizeof(p)) {
                    status = STATUS_INVALID_PARAMETER;
                } else {
                    RtlCopyMemory(&p, systemBuffer, sizeof(p));
                    ULONG_PTR base = 0;
                    if (outputLength < sizeof(ULONG_PTR)) {
                        /* Never report success with nothing written: the caller
                         * would take a stale/zero buffer as the answer. */
                        status = STATUS_BUFFER_TOO_SMALL;
                    } else {
                        status = WmImageBaseOf(p.pid, &base);
                        if (NT_SUCCESS(status)) {
                            *(ULONG_PTR*)systemBuffer = base;
                            information = sizeof(ULONG_PTR);
                        }
                    }
                }
            } else if (controlCode == WM_IO_PEB) {
                WM_PACKET p;
                if (inputLength < sizeof(p)) {
                    status = STATUS_INVALID_PARAMETER;
                } else {
                    RtlCopyMemory(&p, systemBuffer, sizeof(p));
                    PEPROCESS process = NULL;
                    status = PsLookupProcessByProcessId((HANDLE)(ULONG_PTR)p.pid, &process);
                    if (NT_SUCCESS(status)) {
                        PPEB peb = PsGetProcessPeb(process);
                        ObDereferenceObject(process);
                        if (!peb) {
                            status = STATUS_UNSUCCESSFUL;
                        } else if (outputLength < sizeof(ULONG_PTR)) {
                            status = STATUS_BUFFER_TOO_SMALL;
                        } else {
                            *(ULONG_PTR*)systemBuffer = (ULONG_PTR)peb;
                            information = sizeof(ULONG_PTR);
                        }
                    }
                }
            } else if (controlCode == WM_IO_REGION) {
                WM_PACKET p;
                if (inputLength < sizeof(p)) {
                    status = STATUS_INVALID_PARAMETER;
                } else {
                    RtlCopyMemory(&p, systemBuffer, sizeof(p));
                    PEPROCESS process = NULL;
                    status = PsLookupProcessByProcessId((HANDLE)(ULONG_PTR)p.pid, &process);
                    if (NT_SUCCESS(status)) {
                        HANDLE h = NULL;
                        status = ObOpenObjectByPointer(process, OBJ_KERNEL_HANDLE, NULL,
                            PROCESS_QUERY_INFORMATION, *PsProcessType, KernelMode, &h);
                        if (NT_SUCCESS(status)) {
                            WM_MBI mbi;
                            SIZE_T ret = 0;
                            RtlZeroMemory(&mbi, sizeof(mbi));
                            status = ZwQueryVirtualMemory(h, (PVOID)p.address,
                                0 /* MemoryBasicInformation */, &mbi, sizeof(mbi), &ret);
                            if (NT_SUCCESS(status)) {
                                if (outputLength < sizeof(WM_REGION)) {
                                    status = STATUS_BUFFER_TOO_SMALL;
                                } else {
                                    PWM_REGION out = (PWM_REGION)systemBuffer;
                                    out->state = mbi.State;
                                    out->protect = mbi.Protect;
                                    out->type = mbi.Type;
                                    out->pad = 0;
                                    out->base = (ULONG_PTR)mbi.BaseAddress;
                                    out->size = mbi.RegionSize;
                                    information = sizeof(WM_REGION);
                                }
                            }
                            ZwClose(h);
                        }
                        ObDereferenceObject(process);
                    }
                }
            } else if (controlCode == WM_IO_BATCH) {
                /* Copy the request out of the system buffer first: the reply
                 * overwrites that same buffer from offset 0. */
                WM_BATCH req;
                if (inputLength >= sizeof(WM_BATCH))
                    RtlCopyMemory(&req, systemBuffer, sizeof(WM_BATCH));
                else
                    RtlZeroMemory(&req, sizeof(WM_BATCH));

                /* The reply is req.total data bytes followed by req.count
                 * status bytes, so BOTH must fit in the output buffer and in
                 * the transfer cap. The subtractions are written so they can
                 * never wrap. */
                if (req.count == 0 || req.count > WM_BATCH_MAX ||
                    inputLength < sizeof(WM_BATCH) ||
                    req.count > outputLength ||
                    req.total > outputLength - req.total ||
                    req.total > WM_MAX_TRANSFER ||
                    req.count > WM_MAX_TRANSFER - req.total) {
                    status = STATUS_INVALID_PARAMETER;
                } else {
                    PEPROCESS process = NULL;
                    status = PsLookupProcessByProcessId(
                        (HANDLE)(ULONG_PTR)req.pid, &process);
                    if (NT_SUCCESS(status)) {
                        PUCHAR base = (PUCHAR)systemBuffer;
                        PUCHAR flags = base + req.total;

                        /*
                         * Clear the WHOLE reply area before filling any of it.
                         * Only the requested ranges are written below, so a gap
                         * between them - or a range whose copy fails - would
                         * otherwise return stale system-buffer bytes, a
                         * kernel-memory disclosure to user mode.
                         */
                        RtlZeroMemory(base, (SIZE_T)req.total + (SIZE_T)req.count);

                        for (ULONG i = 0; i < req.count; i++) {
                            PWM_ITEM it = &req.items[i];
                            flags[i] = 0;
                            /* Range test must not overflow: offset+size could
                             * wrap 32-bit and let a huge offset through. */
                            if (it->size == 0 ||
                                it->offset > req.total ||
                                it->size > req.total - it->offset ||
                                it->size > WM_MAX_TRANSFER) continue;
                            SIZE_T transferred = 0;
                            NTSTATUS st = WmCopyAcross(process, it->address,
                                PsGetCurrentProcess(),
                                (ULONG_PTR)(base + it->offset),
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
                        status = WmAllocRemote(req.pid, (SIZE_T)req.size,
                                               req.protect, &allocated);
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
            } else if (controlCode == WM_IO_ALLOC_AT) {
                WM_ALLOC_AT_REQ req;
                if (inputLength < sizeof(req)) {
                    status = STATUS_INVALID_PARAMETER;
                } else {
                    RtlCopyMemory(&req, systemBuffer, sizeof(req));
                    ULONG_PTR allocated = 0;
                    if (outputLength < sizeof(ULONG_PTR) || !req.address) {
                        status = STATUS_BUFFER_TOO_SMALL;
                    } else {
                        status = WmAllocAtRemote(req.pid, (ULONG_PTR)req.address,
                                                  (SIZE_T)req.size, req.protect,
                                                  &allocated);
                        if (NT_SUCCESS(status)) {
                            *(ULONG_PTR*)systemBuffer = allocated;
                            information = (ULONG)sizeof(ULONG_PTR);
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
                                                  (SIZE_T)req.size, req.protect,
                                                  &oldProtect);
                        if (NT_SUCCESS(status)) {
                            *(ULONG*)systemBuffer = oldProtect;
                            information = (ULONG)sizeof(ULONG);
                        }
                    }
                }
            } else if (controlCode == WM_IO_HIJACK) {
                WM_HIJACK_REQ req;
                if (inputLength < sizeof(req)) {
                    status = STATUS_INVALID_PARAMETER;
                } else {
                    RtlCopyMemory(&req, systemBuffer, sizeof(req));
                    status = WmHijackThread(req.tid, (ULONG_PTR)req.start,
                                            (ULONG_PTR)req.parameter);
                }
            } else if (controlCode == WM_IO_CONTEXT) {
                WM_CTX_REQ req;
                if (inputLength < sizeof(req)) {
                    status = STATUS_INVALID_PARAMETER;
                } else {
                    RtlCopyMemory(&req, systemBuffer, sizeof(req));
                    if (outputLength < sizeof(WM_REGS) || req.tid == 0) {
                        status = STATUS_BUFFER_TOO_SMALL;
                    } else {
                        status = WmThreadRegs(req.tid, (PWM_REGS)systemBuffer);
                        if (NT_SUCCESS(status)) information = sizeof(WM_REGS);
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
            } else if (controlCode == WM_IO_VEIL) {
                // Process-list unlinking stayed out of this build (PatchGuard).
                status = STATUS_SUCCESS;
            } else if (controlCode == WM_IO_UNLOAD) {
                if (InterlockedCompareExchange(&g_unloadArmed, 1, 0) == 0) {
                    if (deviceObject && deviceObject->DriverObject) {
                        deviceObject->DriverObject->DriverUnload = NULL;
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

// ---------------------------------------------------------------- driver init

static NTSTATUS WmInit(PDRIVER_OBJECT driverObject, PUNICODE_STRING registryPath) {
    UNREFERENCED_PARAMETER(registryPath);

    UNICODE_STRING deviceName;
    PDEVICE_OBJECT device = NULL;
    NTSTATUS status;

    // Random-looking per-boot device name derived from the machine BootId.
    // Attempt 0 is the bare token; later attempts append a decimal suffix if
    // an earlier mapping this boot already took the name.
    status = STATUS_OBJECT_NAME_COLLISION;
    for (ULONG attempt = 0; attempt < 10 && status == STATUS_OBJECT_NAME_COLLISION; attempt++) {
        WCHAR nameBuf[48] = { 0 };
        const WCHAR base[] = L"\\Device\\";
        USHORT len = (USHORT)(sizeof(base) / sizeof(WCHAR) - 1);
        USHORT pos = 0;
        for (USHORT i = 0; i < len; i++) nameBuf[pos++] = base[i];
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
    if (!NT_SUCCESS(status)) {
        return status;
    }

    device->Flags |= DO_BUFFERED_IO;
    device->Flags &= ~DO_DEVICE_INITIALIZING;

    driverObject->MajorFunction[IRP_MJ_CREATE]         = WmCreate;
    driverObject->MajorFunction[IRP_MJ_CLOSE]          = WmClose;
    driverObject->MajorFunction[IRP_MJ_DEVICE_CONTROL] = WmDispatch;

    return STATUS_SUCCESS;
}

// ---------------------------------------------------------------- init thread

static VOID WmTrace(ULONG step, NTSTATUS st) {
    UNREFERENCED_PARAMETER(step);
    UNREFERENCED_PARAMETER(st);
}

static VOID WmStartup(PVOID context) {
    UNREFERENCED_PARAMETER(context);

    WmTrace(1, 0);

    // Clean system-thread context: registry + object namespace ops are legal.
    ULONG bootId = 0;
    if (!NT_SUCCESS(WmReadBootId(&bootId)) || bootId == 0) {
        LARGE_INTEGER systemTime;
        KeQuerySystemTime(&systemTime);
        bootId = systemTime.LowPart ^ systemTime.HighPart;
    }
    g_key = WmComputeKey(bootId);
    WmMakeNameToken(bootId);
    WmTrace(2, 0);

    // IoCreateDriver fails with STATUS_OBJECT_NAME_COLLISION if the name
    // already exists (previous mapping this boot, no unload path for it).
    // Probe sequential suffixes until a free name is found.
    NTSTATUS status = STATUS_OBJECT_NAME_COLLISION;
    for (ULONG attempt = 0; attempt < 10 && status == STATUS_OBJECT_NAME_COLLISION; attempt++) {
        WCHAR nameBuf[48] = { 0 };
        UNICODE_STRING driverName;
        const WCHAR base[] = L"\\Driver\\";
        USHORT len = (USHORT)(sizeof(base) / sizeof(WCHAR) - 1);
        USHORT pos = 0;
        for (USHORT i = 0; i < len; i++) nameBuf[pos++] = base[i];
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
        WmTrace(3, status); // IoCreateDriver
    }

    PsTerminateSystemThread(STATUS_SUCCESS);
}

// ---------------------------------------------------------------- entry

// Keep the mapped entry point limited to starting the initialization thread.
NTSTATUS DriverEntry(PVOID parameterOne, PVOID parameterTwo) {
    UNREFERENCED_PARAMETER(parameterOne);
    UNREFERENCED_PARAMETER(parameterTwo);

    HANDLE thread = NULL;
    NTSTATUS status = PsCreateSystemThread(&thread, THREAD_ALL_ACCESS,
        NULL, NULL, NULL, WmStartup, NULL);
    if (!NT_SUCCESS(status))
        return status;

    ZwClose(thread);
    return STATUS_SUCCESS;
}

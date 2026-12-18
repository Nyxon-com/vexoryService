// SmxRing — kernel delivery stage for a protected Unity/EOS process.
// Usermode handles to the game are stripped by EAC (ObRegisterCallbacks), so
// memory allocation and thread creation happen from kernel mode on a kernel handle.
#include <ntifs.h>
#include <ntddk.h>

#define SMX_DEVICE_NAME L"\\Device\\SmxRing"
#define SMX_LINK_NAME   L"\\??\\SmxRing"

#define IOCTL_SMX_INJECT CTL_CODE(FILE_DEVICE_UNKNOWN, 0x800, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_SMX_PING   CTL_CODE(FILE_DEVICE_UNKNOWN, 0x801, METHOD_BUFFERED, FILE_ANY_ACCESS)

// The usermode caller supplies LoadLibraryW's address. System DLLs share one
// session-wide base, so that address is valid in the target without a module scan.
typedef struct _SMX_INJECT_REQUEST {
    HANDLE ProcessId;
    PVOID  LoadLibraryW;
    USHORT PathLength;             // bytes, not including NUL
    WCHAR  Path[520];
} SMX_INJECT_REQUEST, *PSMX_INJECT_REQUEST;

typedef struct _SMX_INJECT_RESPONSE {
    NTSTATUS Status;
    HANDLE   ThreadId;
    PVOID    RemoteBase;
} SMX_INJECT_RESPONSE, *PSMX_INJECT_RESPONSE;

typedef NTSTATUS (NTAPI* PFN_ZW_CREATE_THREAD_EX)(
    PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES, HANDLE, PVOID, PVOID,
    ULONG, ULONG_PTR, SIZE_T, SIZE_T, PVOID);

static UNICODE_STRING g_zwCreateThreadExName = RTL_CONSTANT_STRING(L"ZwCreateThreadEx");

static NTSTATUS SmxDispatchCreateClose(PDEVICE_OBJECT device, PIRP irp) {
    UNREFERENCED_PARAMETER(device);
    irp->IoStatus.Status = STATUS_SUCCESS;
    irp->IoStatus.Information = 0;
    IoCompleteRequest(irp, IO_NO_INCREMENT);
    return STATUS_SUCCESS;
}

static NTSTATUS SmxInject(PIRP irp) {
    PSMX_INJECT_REQUEST request = (PSMX_INJECT_REQUEST)irp->AssociatedIrp.SystemBuffer;
    PSMX_INJECT_RESPONSE response = (PSMX_INJECT_RESPONSE)irp->AssociatedIrp.SystemBuffer;
    PEPROCESS process = NULL;
    KAPC_STATE apc;
    HANDLE processHandle = NULL;
    HANDLE threadHandle = NULL;
    CLIENT_ID cid;
    OBJECT_ATTRIBUTES attributes;
    PFN_ZW_CREATE_THREAD_EX createThread = NULL;
    PVOID remote = NULL;
    SIZE_T regionSize = 0x1000;
    NTSTATUS status;

    RtlZeroMemory(response, sizeof(*response));
    if (irp->IoStatus.Information < sizeof(*request)) {
        irp->IoStatus.Status = STATUS_INVALID_PARAMETER;
        return STATUS_INVALID_PARAMETER;
    }
    if (request->PathLength == 0 || request->PathLength >= sizeof(request->Path) ||
        (request->PathLength & 1) != 0 || !request->LoadLibraryW) {
        irp->IoStatus.Status = STATUS_INVALID_PARAMETER;
        return STATUS_INVALID_PARAMETER;
    }

    status = PsLookupProcessByProcessId(request->ProcessId, &process);
    if (!NT_SUCCESS(status)) {
        response->Status = status;
        irp->IoStatus.Status = STATUS_SUCCESS;
        irp->IoStatus.Information = sizeof(*response);
        return STATUS_SUCCESS;
    }

    createThread = (PFN_ZW_CREATE_THREAD_EX)MmGetSystemRoutineAddress(&g_zwCreateThreadExName);
    if (!createThread) {
        ObDereferenceObject(process);
        response->Status = STATUS_PROCEDURE_NOT_FOUND;
        irp->IoStatus.Status = STATUS_SUCCESS;
        irp->IoStatus.Information = sizeof(*response);
        return STATUS_SUCCESS;
    }

    KeStackAttachProcess(process, &apc);
    __try {
        // ZwCurrentProcess() resolves to the attached game process.
        // Only the path lives in the target. The thread starts at LoadLibraryW
        // itself: its address is inside kernel32, so the thread-start scan sees a
        // module-backed entry point rather than a detached RWX allocation.
        status = ZwAllocateVirtualMemory(ZwCurrentProcess(), &remote, 0, &regionSize,
                                         MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (NT_SUCCESS(status)) {
            RtlCopyMemory(remote, request->Path, request->PathLength + sizeof(WCHAR));
            response->RemoteBase = remote;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        status = GetExceptionCode();
    }
    KeUnstackDetachProcess(&apc);

    if (!NT_SUCCESS(status)) {
        ObDereferenceObject(process);
        response->Status = status;
        irp->IoStatus.Status = STATUS_SUCCESS;
        irp->IoStatus.Information = sizeof(*response);
        return STATUS_SUCCESS;
    }

    cid.UniqueProcess = request->ProcessId;
    cid.UniqueThread = 0;
    InitializeObjectAttributes(&attributes, NULL, OBJ_KERNEL_HANDLE, NULL, NULL);
    status = ZwOpenProcess(&processHandle, PROCESS_ALL_ACCESS, &attributes, &cid);
    if (!NT_SUCCESS(status)) {
        ObDereferenceObject(process);
        response->Status = status;
        irp->IoStatus.Status = STATUS_SUCCESS;
        irp->IoStatus.Information = sizeof(*response);
        return STATUS_SUCCESS;
    }

    status = createThread(&threadHandle, THREAD_ALL_ACCESS, &attributes, processHandle,
                          request->LoadLibraryW, response->RemoteBase,
                          FALSE, 0, 0, 0, NULL);
    if (NT_SUCCESS(status)) {
        PVOID threadObject = NULL;
        if (NT_SUCCESS(ObReferenceObjectByHandle(threadHandle, THREAD_ALL_ACCESS,
                                                 *PsThreadType, KernelMode,
                                                 &threadObject, NULL))) {
            response->ThreadId = (HANDLE)PsGetThreadId((PETHREAD)threadObject);
            ObDereferenceObject(threadObject);
        }
        ZwClose(threadHandle);
    } else {
        response->ThreadId = 0;
    }

    ZwClose(processHandle);
    ObDereferenceObject(process);
    response->Status = status;
    irp->IoStatus.Status = STATUS_SUCCESS;
    irp->IoStatus.Information = sizeof(*response);
    return STATUS_SUCCESS;
}

static NTSTATUS SmxDispatchControl(PDEVICE_OBJECT device, PIRP irp) {
    PIO_STACK_LOCATION stack = IoGetCurrentIrpStackLocation(irp);
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    UNREFERENCED_PARAMETER(device);

    switch (stack->Parameters.DeviceIoControl.IoControlCode) {
    case IOCTL_SMX_PING:
        irp->IoStatus.Information = 0;
        status = STATUS_SUCCESS;
        break;
    case IOCTL_SMX_INJECT:
        return SmxInject(irp);
    default:
        irp->IoStatus.Information = 0;
        break;
    }

    irp->IoStatus.Status = status;
    IoCompleteRequest(irp, IO_NO_INCREMENT);
    return status;
}

static VOID SmxUnload(PDRIVER_OBJECT driver) {
    UNICODE_STRING link;
    RtlInitUnicodeString(&link, SMX_LINK_NAME);
    IoDeleteSymbolicLink(&link);
    IoDeleteDevice(driver->DeviceObject);
}

NTSTATUS DriverEntry(PDRIVER_OBJECT driver, PUNICODE_STRING registryPath) {
    UNICODE_STRING deviceName;
    UNICODE_STRING linkName;
    PDEVICE_OBJECT device = NULL;
    NTSTATUS status;
    UNREFERENCED_PARAMETER(registryPath);

    RtlInitUnicodeString(&deviceName, SMX_DEVICE_NAME);
    RtlInitUnicodeString(&linkName, SMX_LINK_NAME);
    status = IoCreateDevice(driver, 0, &deviceName, FILE_DEVICE_UNKNOWN,
                            FILE_DEVICE_SECURE_OPEN, FALSE, &device);
    if (!NT_SUCCESS(status)) return status;
    status = IoCreateSymbolicLink(&linkName, &deviceName);
    if (!NT_SUCCESS(status)) {
        IoDeleteDevice(device);
        return status;
    }

    driver->MajorFunction[IRP_MJ_CREATE] = SmxDispatchCreateClose;
    driver->MajorFunction[IRP_MJ_CLOSE] = SmxDispatchCreateClose;
    driver->MajorFunction[IRP_MJ_DEVICE_CONTROL] = SmxDispatchControl;
    driver->DriverUnload = SmxUnload;
    return STATUS_SUCCESS;
}

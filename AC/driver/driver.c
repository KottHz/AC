//
// driver.c - Driver kernel-mode anti-cheat
//

#include "driver.h"

// Global variables
PDEVICE_OBJECT g_DeviceObject = NULL;
PVOID g_ObRegistrationHandle = NULL;
ULONG g_TargetPid = 0;
BOOLEAN g_SessionActive = FALSE;
KSPIN_LOCK g_EventLock;
EVENT_BUFFER g_EventBuffer;
KSPIN_LOCK g_HeartbeatLock;
HEARTBEAT_DATA g_HeartbeatData;
KTIMER g_HeartbeatTimer;
KDPC g_HeartbeatDpc;

// Driver Entry Point
NTSTATUS DriverEntry(
    _In_ PDRIVER_OBJECT DriverObject,
    _In_ PUNICODE_STRING RegistryPath
)
{
    UNREFERENCED_PARAMETER(RegistryPath);
    
    NTSTATUS status;
    
    KdPrint(("[AntiCheat] DriverEntry called\n"));
    
    // Initialize spin locks
    KeInitializeSpinLock(&g_EventLock);
    KeInitializeSpinLock(&g_HeartbeatLock);
    
    // Initialize event buffer
    RtlZeroMemory(&g_EventBuffer, sizeof(EVENT_BUFFER));
    
    // Initialize heartbeat
    RtlZeroMemory(&g_HeartbeatData, sizeof(HEARTBEAT_DATA));
    
    // Set up driver dispatch routines
    DriverObject->MajorFunction[IRP_MJ_CREATE] = DriverCreateClose;
    DriverObject->MajorFunction[IRP_MJ_CLOSE] = DriverCreateClose;
    DriverObject->MajorFunction[IRP_MJ_DEVICE_CONTROL] = DriverDeviceControl;
    DriverObject->DriverUnload = DriverUnload;
    
    // Create device object
    status = InitializeDriver(DriverObject);
    if (!NT_SUCCESS(status)) {
        KdPrint(("[AntiCheat] Failed to initialize driver: 0x%08X\n", status));
        return status;
    }
    
    KdPrint(("[AntiCheat] Driver loaded successfully\n"));
    return STATUS_SUCCESS;
}

// Driver Unload
VOID DriverUnload(_In_ PDRIVER_OBJECT DriverObject)
{
    UNREFERENCED_PARAMETER(DriverObject);
    
    KdPrint(("[AntiCheat] DriverUnload called\n"));
    
    // Stop heartbeat (se estiver ativo)
    if (g_SessionActive) {
        StopHeartbeat();
        UnregisterCallbacks();
    }
    
    // Cleanup
    CleanupDriver();
    
    KdPrint(("[AntiCheat] Driver unloaded\n"));
}

// Initialize Driver
NTSTATUS InitializeDriver(PDRIVER_OBJECT DriverObject)
{
    NTSTATUS status;
    UNICODE_STRING deviceName;
    UNICODE_STRING symbolicLink;
    
    // Create device name
    RtlInitUnicodeString(&deviceName, DEVICE_NAME);
    
    // Create device object
    status = IoCreateDevice(
        DriverObject,
        0,
        &deviceName,
        FILE_DEVICE_UNKNOWN,
        FILE_DEVICE_SECURE_OPEN,
        FALSE,
        &g_DeviceObject
    );
    
    if (!NT_SUCCESS(status)) {
        KdPrint(("[AntiCheat] Failed to create device: 0x%08X\n", status));
        return status;
    }
    
    // Create symbolic link
    RtlInitUnicodeString(&symbolicLink, SYMBOLIC_LINK);
    status = IoCreateSymbolicLink(&symbolicLink, &deviceName);
    
    if (!NT_SUCCESS(status)) {
        KdPrint(("[AntiCheat] Failed to create symbolic link: 0x%08X\n", status));
        IoDeleteDevice(g_DeviceObject);
        g_DeviceObject = NULL;
        return status;
    }
    
    // Set device flags
    g_DeviceObject->Flags |= DO_BUFFERED_IO;
    g_DeviceObject->Flags &= ~DO_DEVICE_INITIALIZING;
    
    return STATUS_SUCCESS;
}

// Cleanup Driver
VOID CleanupDriver(VOID)
{
    UNICODE_STRING symbolicLink;
    
    if (g_DeviceObject) {
        RtlInitUnicodeString(&symbolicLink, SYMBOLIC_LINK);
        IoDeleteSymbolicLink(&symbolicLink);
        IoDeleteDevice(g_DeviceObject);
        g_DeviceObject = NULL;
    }
}

// Create/Close Handler
NTSTATUS DriverCreateClose(
    _In_ PDEVICE_OBJECT DeviceObject,
    _In_ PIRP Irp
)
{
    UNREFERENCED_PARAMETER(DeviceObject);
    
    Irp->IoStatus.Status = STATUS_SUCCESS;
    Irp->IoStatus.Information = 0;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    
    return STATUS_SUCCESS;
}

// Device Control Handler
NTSTATUS DriverDeviceControl(
    _In_ PDEVICE_OBJECT DeviceObject,
    _In_ PIRP Irp
)
{
    UNREFERENCED_PARAMETER(DeviceObject);
    
    NTSTATUS status = STATUS_SUCCESS;
    PIO_STACK_LOCATION ioStack;
    ULONG ioControlCode;
    PVOID inputBuffer;
    ULONG inputBufferLength;
    PVOID outputBuffer;
    ULONG outputBufferLength;
    
    ioStack = IoGetCurrentIrpStackLocation(Irp);
    ioControlCode = ioStack->Parameters.DeviceIoControl.IoControlCode;
    inputBuffer = Irp->AssociatedIrp.SystemBuffer;
    inputBufferLength = ioStack->Parameters.DeviceIoControl.InputBufferLength;
    outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    outputBufferLength = ioStack->Parameters.DeviceIoControl.OutputBufferLength;
    
    switch (ioControlCode) {
        case IOCTL_SET_TARGET_PID:
            if (inputBufferLength >= sizeof(TARGET_PID_REQUEST)) {
                PTARGET_PID_REQUEST request = (PTARGET_PID_REQUEST)inputBuffer;
                g_TargetPid = request->TargetPid;
                KdPrint(("[AntiCheat] Target PID set to: %lu\n", g_TargetPid));
                Irp->IoStatus.Information = 0;
            } else {
                status = STATUS_BUFFER_TOO_SMALL;
            }
            break;
            
        case IOCTL_START_SESSION:
            if (!g_SessionActive) {
                status = RegisterCallbacks();
                if (NT_SUCCESS(status)) {
                    g_SessionActive = TRUE;
                    StartHeartbeat();
                    KdPrint(("[AntiCheat] Session started\n"));
                }
            } else {
                KdPrint(("[AntiCheat] Session already active\n"));
            }
            Irp->IoStatus.Information = 0;
            break;
            
        case IOCTL_STOP_SESSION:
            if (g_SessionActive) {
                StopHeartbeat();
                UnregisterCallbacks();
                g_SessionActive = FALSE;
                g_TargetPid = 0;
                RtlZeroMemory(&g_EventBuffer, sizeof(EVENT_BUFFER));
                KdPrint(("[AntiCheat] Session stopped\n"));
            }
            Irp->IoStatus.Information = 0;
            break;
            
        case IOCTL_GET_EVENTS:
            if (outputBufferLength >= sizeof(EVENT_BUFFER)) {
                KIRQL oldIrql;
                KeAcquireSpinLock(&g_EventLock, &oldIrql);
                RtlCopyMemory(outputBuffer, &g_EventBuffer, sizeof(EVENT_BUFFER));
                RtlZeroMemory(&g_EventBuffer, sizeof(EVENT_BUFFER));
                KeReleaseSpinLock(&g_EventLock, oldIrql);
                Irp->IoStatus.Information = sizeof(EVENT_BUFFER);
            } else {
                status = STATUS_BUFFER_TOO_SMALL;
            }
            break;
            
        case IOCTL_GET_HEARTBEAT:
            if (outputBufferLength >= sizeof(HEARTBEAT_DATA)) {
                KIRQL oldIrql;
                KeAcquireSpinLock(&g_HeartbeatLock, &oldIrql);
                RtlCopyMemory(outputBuffer, &g_HeartbeatData, sizeof(HEARTBEAT_DATA));
                KeReleaseSpinLock(&g_HeartbeatLock, oldIrql);
                Irp->IoStatus.Information = sizeof(HEARTBEAT_DATA);
            } else {
                status = STATUS_BUFFER_TOO_SMALL;
            }
            break;
            
        default:
            status = STATUS_INVALID_DEVICE_REQUEST;
            Irp->IoStatus.Information = 0;
            break;
    }
    
    Irp->IoStatus.Status = status;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    
    return status;
}

// Register Callbacks
NTSTATUS RegisterCallbacks(VOID)
{
    NTSTATUS status;
    OB_OPERATION_REGISTRATION obOperation;
    OB_CALLBACK_REGISTRATION obCallback;
    
    // TEMPORARIAMENTE COMENTADO PARA TESTE - ObRegisterCallbacks pode estar causando erro 1450
    /*
    // Register ObRegisterCallbacks for handle monitoring
    RtlZeroMemory(&obCallback, sizeof(OB_CALLBACK_REGISTRATION));
    obCallback.Version = ObGetFilterVersion();
    obCallback.OperationRegistrationCount = 1;
    // Altitude for our driver - inicializar diretamente no campo (não ponteiro)
    RtlInitUnicodeString(&obCallback.Altitude, L"320000");
    
    RtlZeroMemory(&obOperation, sizeof(OB_OPERATION_REGISTRATION));
    obOperation.ObjectType = PsProcessType;
    obOperation.Operations = OB_OPERATION_HANDLE_CREATE;
    obOperation.PreOperation = ObPreOperationCallback;
    obOperation.PostOperation = NULL;
    
    obCallback.OperationRegistration = &obOperation;
    
    status = ObRegisterCallbacks(&obCallback, &g_ObRegistrationHandle);
    if (!NT_SUCCESS(status)) {
        KdPrint(("[AntiCheat] Failed to register ObCallbacks: 0x%08X\n", status));
        return status;
    }
    */
    
    // Por enquanto, apenas marcar como registrado (para não quebrar o fluxo)
    g_ObRegistrationHandle = (PVOID)1; // Valor dummy para indicar que "registramos"
    
    // TEMPORARIAMENTE COMENTADO TODOS OS CALLBACKS PARA TESTE
    // Vamos ativar um por vez para identificar qual está causando o problema
    /*
    // Register thread notify routine
    status = PsSetCreateThreadNotifyRoutine(PsCreateThreadNotifyRoutine);
    if (!NT_SUCCESS(status)) {
        KdPrint(("[AntiCheat] Failed to register thread notify: 0x%08X\n", status));
        return status;
    }
    
    // Register process notify routine
    status = PsSetCreateProcessNotifyRoutine(PsCreateProcessNotifyRoutine, FALSE);
    if (!NT_SUCCESS(status)) {
        KdPrint(("[AntiCheat] Failed to register process notify: 0x%08X\n", status));
        PsRemoveCreateThreadNotifyRoutine(PsCreateThreadNotifyRoutine);
        return status;
    }
    
    // Register image notify routine
    status = PsSetLoadImageNotifyRoutine(PsLoadImageNotifyRoutine);
    if (!NT_SUCCESS(status)) {
        KdPrint(("[AntiCheat] Failed to register image notify: 0x%08X\n", status));
        PsSetCreateProcessNotifyRoutine(PsCreateProcessNotifyRoutine, TRUE);
        PsRemoveCreateThreadNotifyRoutine(PsCreateThreadNotifyRoutine);
        return status;
    }
    */
    
    KdPrint(("[AntiCheat] Driver initialized (callbacks disabled for testing)\n"));
    return STATUS_SUCCESS;
}

// Unregister Callbacks
VOID UnregisterCallbacks(VOID)
{
    // TEMPORARIAMENTE COMENTADO PARA TESTE
    /*
    if (g_ObRegistrationHandle && g_ObRegistrationHandle != (PVOID)1) {
        ObUnRegisterCallbacks(g_ObRegistrationHandle);
    }
    */
    
    // TEMPORARIAMENTE COMENTADO PARA TESTE
    /*
    PsRemoveCreateThreadNotifyRoutine(PsCreateThreadNotifyRoutine);
    // Remover process notify usando PsSetCreateProcessNotifyRoutine com Remove=TRUE
    PsSetCreateProcessNotifyRoutine(PsCreateProcessNotifyRoutine, TRUE);
    PsRemoveLoadImageNotifyRoutine(PsLoadImageNotifyRoutine);
    */
    
    g_ObRegistrationHandle = NULL;
    
    KdPrint(("[AntiCheat] All callbacks unregistered\n"));
}

// ObPreOperation Callback - Monitor handle opens
// TEMPORARIAMENTE COMENTADO PARA TESTE
OB_PREOP_CALLBACK_STATUS ObPreOperationCallback(
    PVOID RegistrationContext,
    POB_PRE_OPERATION_INFORMATION OperationInformation
)
{
    UNREFERENCED_PARAMETER(RegistrationContext);
    UNREFERENCED_PARAMETER(OperationInformation);
    
    // Callback desabilitado temporariamente para teste
    return OB_PREOP_SUCCESS;
    
    /*
    if (!g_SessionActive || g_TargetPid == 0) {
        return OB_PREOP_SUCCESS;
    }
    
    PEPROCESS targetProcess = (PEPROCESS)OperationInformation->Object;
    HANDLE targetProcessId = PsGetProcessId(targetProcess);
    
    // Check if handle is being opened to target process
    if ((ULONG)(ULONG_PTR)targetProcessId == g_TargetPid) {
        HANDLE sourceProcessId = PsGetCurrentProcessId();
        ULONG desiredAccess = OperationInformation->Parameters->CreateHandleInformation.DesiredAccess;
        
        WCHAR sourceProcessName[256] = {0};
        WCHAR targetProcessName[256] = {0};
        
        GetProcessName(sourceProcessId, sourceProcessName, sizeof(sourceProcessName));
        GetProcessName(targetProcessId, targetProcessName, sizeof(targetProcessName));
        
        AddEvent(
            EVENT_TYPE_HANDLE_OPENED,
            (ULONG)(ULONG_PTR)sourceProcessId,
            (ULONG)(ULONG_PTR)targetProcessId,
            desiredAccess,
            sourceProcessName,
            targetProcessName
        );
        
        KdPrint(("[AntiCheat] Process %lu opened handle to target %lu (access: 0x%08X)\n",
            (ULONG)(ULONG_PTR)sourceProcessId,
            (ULONG)(ULONG_PTR)targetProcessId,
            desiredAccess));
    }
    
    return OB_PREOP_SUCCESS;
    */
}

// Thread Notify Routine
VOID PsCreateThreadNotifyRoutine(
    HANDLE ProcessId,
    HANDLE ThreadId,
    BOOLEAN Create
)
{
    UNREFERENCED_PARAMETER(ThreadId);
    
    if (!g_SessionActive || g_TargetPid == 0) {
        return;
    }
    
    if (Create && (ULONG)(ULONG_PTR)ProcessId == g_TargetPid) {
        WCHAR processName[256] = {0};
        GetProcessName(ProcessId, processName, sizeof(processName));
        
        AddEvent(
            EVENT_TYPE_THREAD_CREATED,
            (ULONG)(ULONG_PTR)ProcessId,
            0,
            0,
            processName,
            L""
        );
        
        KdPrint(("[AntiCheat] Thread created in target process %lu\n",
            (ULONG)(ULONG_PTR)ProcessId));
    }
}

// Process Notify Routine
VOID PsCreateProcessNotifyRoutine(
    HANDLE ParentId,
    HANDLE ProcessId,
    BOOLEAN Create
)
{
    if (!g_SessionActive) {
        return;
    }
    
    if (Create) {
        WCHAR processName[256] = {0};
        GetProcessName(ProcessId, processName, sizeof(processName));
        
        AddEvent(
            EVENT_TYPE_PROCESS_CREATED,
            (ULONG)(ULONG_PTR)ParentId,
            (ULONG)(ULONG_PTR)ProcessId,
            0,
            processName,
            L""
        );
        
        KdPrint(("[AntiCheat] Process created: %lu (parent: %lu)\n",
            (ULONG)(ULONG_PTR)ProcessId,
            (ULONG)(ULONG_PTR)ParentId));
    }
}

// Image Load Notify Routine
VOID PsLoadImageNotifyRoutine(
    PUNICODE_STRING FullImageName,
    HANDLE ProcessId,
    PIMAGE_INFO ImageInfo
)
{
    UNREFERENCED_PARAMETER(ImageInfo);
    
    if (!g_SessionActive) {
        return;
    }
    
    // Only log driver loads (ProcessId == NULL) or loads in target process
    if (ProcessId == NULL || (ULONG)(ULONG_PTR)ProcessId == g_TargetPid) {
        WCHAR imageName[256] = {0};
        GetImageName(FullImageName, imageName, sizeof(imageName));
        
        WCHAR processName[256] = {0};
        if (ProcessId) {
            GetProcessName(ProcessId, processName, sizeof(processName));
        } else {
            // Simple copy for fixed string "SYSTEM"
            processName[0] = L'S';
            processName[1] = L'Y';
            processName[2] = L'S';
            processName[3] = L'T';
            processName[4] = L'E';
            processName[5] = L'M';
            processName[6] = L'\0';
        }
        
        AddEvent(
            EVENT_TYPE_IMAGE_LOADED,
            ProcessId ? (ULONG)(ULONG_PTR)ProcessId : 0,
            0,
            0,
            processName,
            imageName
        );
        
        KdPrint(("[AntiCheat] Image loaded: %wZ (process: %lu)\n",
            FullImageName,
            ProcessId ? (ULONG)(ULONG_PTR)ProcessId : 0));
    }
}

// Add Event to Buffer
VOID AddEvent(
    ULONG EventType,
    ULONG SourcePid,
    ULONG TargetPid,
    ULONG AccessMask,
    PWCHAR ProcessName,
    PWCHAR ImageName
)
{
    KIRQL oldIrql;
    LARGE_INTEGER systemTime;
    
    KeAcquireSpinLock(&g_EventLock, &oldIrql);
    
    if (g_EventBuffer.EventCount < 100) {
        EVENT_DATA* event = &g_EventBuffer.Events[g_EventBuffer.EventCount];
        
        event->EventType = EventType;
        event->SourcePid = SourcePid;
        event->TargetPid = TargetPid;
        event->AccessMask = AccessMask;
        
        KeQuerySystemTime(&systemTime);
        event->Timestamp = systemTime.QuadPart;
        
        if (ProcessName) {
            SIZE_T copyLen = 0;
            for (SIZE_T i = 0; i < 255 && ProcessName[i] != L'\0'; i++) {
                event->ProcessName[i] = ProcessName[i];
                copyLen = i + 1;
            }
            event->ProcessName[copyLen] = L'\0';
        } else {
            event->ProcessName[0] = L'\0';
        }
        
        if (ImageName) {
            SIZE_T copyLen = 0;
            for (SIZE_T i = 0; i < 255 && ImageName[i] != L'\0'; i++) {
                event->ImageName[i] = ImageName[i];
                copyLen = i + 1;
            }
            event->ImageName[copyLen] = L'\0';
        } else {
            event->ImageName[0] = L'\0';
        }
        
        g_EventBuffer.EventCount++;
    }
    
    KeReleaseSpinLock(&g_EventLock, oldIrql);
}

// Start Heartbeat
VOID StartHeartbeat(VOID)
{
    LARGE_INTEGER interval;
    
    // Initialize DPC
    KeInitializeDpc(&g_HeartbeatDpc, HeartbeatDpcRoutine, NULL);
    
    // Initialize timer (1 second interval)
    interval.QuadPart = -10 * 1000 * 1000; // 1 second in 100-nanosecond units
    KeInitializeTimer(&g_HeartbeatTimer);
    KeSetTimer(&g_HeartbeatTimer, interval, &g_HeartbeatDpc);
    
    KdPrint(("[AntiCheat] Heartbeat started\n"));
}

// Stop Heartbeat
VOID StopHeartbeat(VOID)
{
    KeCancelTimer(&g_HeartbeatTimer);
    KdPrint(("[AntiCheat] Heartbeat stopped\n"));
}

// Heartbeat DPC Routine
VOID HeartbeatDpcRoutine(
    PKDPC Dpc,
    PVOID DeferredContext,
    PVOID SystemArgument1,
    PVOID SystemArgument2
)
{
    UNREFERENCED_PARAMETER(Dpc);
    UNREFERENCED_PARAMETER(DeferredContext);
    UNREFERENCED_PARAMETER(SystemArgument1);
    UNREFERENCED_PARAMETER(SystemArgument2);
    
    if (!g_SessionActive) {
        return;
    }
    
    KIRQL oldIrql;
    LARGE_INTEGER systemTime;
    
    KeAcquireSpinLock(&g_HeartbeatLock, &oldIrql);
    
    KeQuerySystemTime(&systemTime);
    g_HeartbeatData.Timestamp = systemTime.QuadPart;
    g_HeartbeatData.Counter++;
    
    KeReleaseSpinLock(&g_HeartbeatLock, oldIrql);
    
    // Reschedule timer
    LARGE_INTEGER interval;
    interval.QuadPart = -10 * 1000 * 1000; // 1 second
    KeSetTimer(&g_HeartbeatTimer, interval, &g_HeartbeatDpc);
}

// Get Process Name
NTSTATUS GetProcessName(HANDLE ProcessId, PWCHAR Buffer, ULONG BufferSize)
{
    NTSTATUS status;
    PEPROCESS process;
    PCHAR processNameAnsi;
    ANSI_STRING ansiString;
    UNICODE_STRING unicodeString;
    
    if (!Buffer || BufferSize == 0) {
        return STATUS_INVALID_PARAMETER;
    }
    
    status = PsLookupProcessByProcessId(ProcessId, &process);
    if (!NT_SUCCESS(status)) {
        Buffer[0] = L'\0';
        return status;
    }
    
    processNameAnsi = PsGetProcessImageFileName(process);
    if (processNameAnsi) {
        RtlInitAnsiString(&ansiString, processNameAnsi);
        unicodeString.Buffer = Buffer;
        unicodeString.MaximumLength = (USHORT)BufferSize;
        unicodeString.Length = 0;
        
        status = RtlAnsiStringToUnicodeString(&unicodeString, &ansiString, FALSE);
        if (!NT_SUCCESS(status)) {
            Buffer[0] = L'\0';
        }
    } else {
        Buffer[0] = L'\0';
    }
    
    ObDereferenceObject(process);
    return STATUS_SUCCESS;
}

// Get Image Name
NTSTATUS GetImageName(PUNICODE_STRING FullImageName, PWCHAR Buffer, ULONG BufferSize)
{
    if (!Buffer || BufferSize == 0 || !FullImageName || !FullImageName->Buffer) {
        return STATUS_INVALID_PARAMETER;
    }
    
    // Extract filename from full path
    PWCHAR filename = NULL;
    for (USHORT i = FullImageName->Length / sizeof(WCHAR); i > 0; i--) {
        if (FullImageName->Buffer[i - 1] == L'\\') {
            filename = &FullImageName->Buffer[i];
            break;
        }
    }
    
    if (!filename) {
        filename = FullImageName->Buffer;
    }
    
    // Calculate copy size
    SIZE_T filenameLen = 0;
    SIZE_T maxLen = (BufferSize / sizeof(WCHAR)) - 1;
    
    // Find length of filename
    for (SIZE_T i = 0; i < maxLen && filename[i] != L'\0'; i++) {
        filenameLen++;
    }
    
    if (filenameLen > 0) {
        RtlCopyMemory(Buffer, filename, filenameLen * sizeof(WCHAR));
    }
    Buffer[filenameLen] = L'\0';
    
    return STATUS_SUCCESS;
}


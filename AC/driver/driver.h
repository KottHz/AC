//
// driver.h - Header do driver kernel-mode
//

#pragma once

// Definir macro para indicar que estamos compilando o driver
// (não usar _KERNEL_MODE pois é reservada)
#ifndef KERNEL_DRIVER_BUILD
#define KERNEL_DRIVER_BUILD
#endif

// Incluir headers do kernel na ordem correta
// wdm.h inclui ntddk.h, então incluímos wdm.h primeiro
#include <wdm.h>
#include <ntstrsafe.h>

// ntimage.h pode não estar disponível em todas as versões do WDK
// Se PIMAGE_INFO não estiver definido, definimos nós mesmos
#ifndef PIMAGE_INFO
typedef struct _IMAGE_INFO {
    union {
        ULONG Properties;
        struct {
            ULONG ImageAddressingMode : 8;
            ULONG SystemModeImage : 1;
            ULONG ImageMappedToAllPids : 1;
            ULONG Reserved : 22;
        } PropertiesStruct;
    } PropertiesUnion;
    PVOID ImageBase;
    ULONG ImageSelector;
    SIZE_T ImageSize;
    ULONG ImageSectionNumber;
} IMAGE_INFO, *PIMAGE_INFO;
#endif

#include "..\\shared\\ioctl.h"

// Definir tipos de callback se não estiverem definidos
#ifndef PCREATE_THREAD_NOTIFY_ROUTINE
typedef VOID (*PCREATE_THREAD_NOTIFY_ROUTINE)(
    _In_ HANDLE ProcessId,
    _In_ HANDLE ThreadId,
    _In_ BOOLEAN Create
);
#endif

#ifndef PCREATE_PROCESS_NOTIFY_ROUTINE
typedef VOID (*PCREATE_PROCESS_NOTIFY_ROUTINE)(
    _In_ HANDLE ParentId,
    _In_ HANDLE ProcessId,
    _In_ BOOLEAN Create
);
#endif

#ifndef PLOAD_IMAGE_NOTIFY_ROUTINE
typedef VOID (*PLOAD_IMAGE_NOTIFY_ROUTINE)(
    _In_opt_ PUNICODE_STRING FullImageName,
    _In_ HANDLE ProcessId,
    _In_opt_ PIMAGE_INFO ImageInfo
);
#endif

// Declarações explícitas de funções do kernel (caso não estejam nos headers)
NTKERNELAPI
NTSTATUS
PsLookupProcessByProcessId(
    _In_ HANDLE ProcessId,
    _Out_ PEPROCESS *Process
);

NTKERNELAPI
PCHAR
PsGetProcessImageFileName(
    _In_ PEPROCESS Process
);

NTKERNELAPI
NTSTATUS
PsSetCreateThreadNotifyRoutine(
    _In_ PCREATE_THREAD_NOTIFY_ROUTINE NotifyRoutine
);

NTKERNELAPI
NTSTATUS
PsRemoveCreateThreadNotifyRoutine(
    _In_ PCREATE_THREAD_NOTIFY_ROUTINE NotifyRoutine
);

NTKERNELAPI
NTSTATUS
PsSetCreateProcessNotifyRoutine(
    _In_ PCREATE_PROCESS_NOTIFY_ROUTINE NotifyRoutine,
    _In_ BOOLEAN Remove
);

// Nota: Não existe PsRemoveCreateProcessNotifyRoutine separada
// Use PsSetCreateProcessNotifyRoutine com Remove=TRUE para remover

NTKERNELAPI
NTSTATUS
PsSetLoadImageNotifyRoutine(
    _In_ PLOAD_IMAGE_NOTIFY_ROUTINE NotifyRoutine
);

NTKERNELAPI
VOID
PsRemoveLoadImageNotifyRoutine(
    _In_ PLOAD_IMAGE_NOTIFY_ROUTINE NotifyRoutine
);

NTKERNELAPI
HANDLE
PsGetProcessId(
    _In_ PEPROCESS Process
);

NTKERNELAPI
HANDLE
PsGetCurrentProcessId(
    VOID
);

// Forward declarations
DRIVER_INITIALIZE DriverEntry;
DRIVER_UNLOAD DriverUnload;
NTSTATUS DriverCreateClose(PDEVICE_OBJECT DeviceObject, PIRP Irp);
NTSTATUS DriverDeviceControl(PDEVICE_OBJECT DeviceObject, PIRP Irp);

// Callback routines
OB_PREOP_CALLBACK_STATUS ObPreOperationCallback(
    PVOID RegistrationContext,
    POB_PRE_OPERATION_INFORMATION OperationInformation
);

VOID PsCreateThreadNotifyRoutine(
    HANDLE ProcessId,
    HANDLE ThreadId,
    BOOLEAN Create
);

VOID PsCreateProcessNotifyRoutine(
    HANDLE ParentId,
    HANDLE ProcessId,
    BOOLEAN Create
);

VOID PsLoadImageNotifyRoutine(
    PUNICODE_STRING FullImageName,
    HANDLE ProcessId,
    PIMAGE_INFO ImageInfo
);

// Globals
extern PDEVICE_OBJECT g_DeviceObject;
extern PVOID g_ObRegistrationHandle;
extern ULONG g_TargetPid;
extern BOOLEAN g_SessionActive;
extern KSPIN_LOCK g_EventLock;
extern EVENT_BUFFER g_EventBuffer;
extern KSPIN_LOCK g_HeartbeatLock;
extern HEARTBEAT_DATA g_HeartbeatData;
extern PWORK_QUEUE_ITEM g_HeartbeatWorkItem;
extern KDPC g_HeartbeatDpc;
extern KTIMER g_HeartbeatTimer;

// Helper functions
NTSTATUS InitializeDriver(PDRIVER_OBJECT DriverObject);
VOID CleanupDriver(VOID);
NTSTATUS RegisterCallbacks(VOID);
VOID UnregisterCallbacks(VOID);
VOID AddEvent(ULONG EventType, ULONG SourcePid, ULONG TargetPid, ULONG AccessMask, PWCHAR ProcessName, PWCHAR ImageName);
VOID StartHeartbeat(VOID);
VOID StopHeartbeat(VOID);
VOID HeartbeatDpcRoutine(PKDPC Dpc, PVOID DeferredContext, PVOID SystemArgument1, PVOID SystemArgument2);
NTSTATUS GetProcessName(HANDLE ProcessId, PWCHAR Buffer, ULONG BufferSize);
NTSTATUS GetImageName(PUNICODE_STRING FullImageName, PWCHAR Buffer, ULONG BufferSize);


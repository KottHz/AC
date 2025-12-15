//
// ioctl.h - Definições compartilhadas entre driver e user-mode
//

#pragma once

// Incluir headers apropriados dependendo do contexto
// Usar KERNEL_DRIVER_BUILD em vez de _KERNEL_MODE (que é reservada)
#ifdef KERNEL_DRIVER_BUILD
    // Kernel-mode: usar headers do kernel
    // wdm.h já inclui ntddk.h, então não precisamos incluir ambos
    #include <wdm.h>
#else
    // User-mode: usar headers do Windows
    #include <windows.h>
#endif

// Device name e symbolic link
#define DEVICE_NAME L"\\Device\\AntiCheatDriver"
#define SYMBOLIC_LINK L"\\DosDevices\\AntiCheatDriver"
#define USER_DEVICE_NAME L"\\\\.\\AntiCheatDriver"

// IOCTL codes
#define FILE_DEVICE_ANTICHEAT 0x8000

#ifdef KERNEL_DRIVER_BUILD
    // Kernel-mode: CTL_CODE já definido em wdm.h
    #define IOCTL_SET_TARGET_PID \
        CTL_CODE(FILE_DEVICE_ANTICHEAT, 0x800, METHOD_BUFFERED, FILE_ANY_ACCESS)

    #define IOCTL_START_SESSION \
        CTL_CODE(FILE_DEVICE_ANTICHEAT, 0x801, METHOD_BUFFERED, FILE_ANY_ACCESS)

    #define IOCTL_STOP_SESSION \
        CTL_CODE(FILE_DEVICE_ANTICHEAT, 0x802, METHOD_BUFFERED, FILE_ANY_ACCESS)

    #define IOCTL_GET_EVENTS \
        CTL_CODE(FILE_DEVICE_ANTICHEAT, 0x803, METHOD_BUFFERED, FILE_ANY_ACCESS)

    #define IOCTL_GET_HEARTBEAT \
        CTL_CODE(FILE_DEVICE_ANTICHEAT, 0x804, METHOD_BUFFERED, FILE_ANY_ACCESS)
#else
    // User-mode: CTL_CODE definido em winioctl.h (incluído via windows.h)
    #include <winioctl.h>
    
    #define IOCTL_SET_TARGET_PID \
        CTL_CODE(FILE_DEVICE_ANTICHEAT, 0x800, METHOD_BUFFERED, FILE_ANY_ACCESS)

    #define IOCTL_START_SESSION \
        CTL_CODE(FILE_DEVICE_ANTICHEAT, 0x801, METHOD_BUFFERED, FILE_ANY_ACCESS)

    #define IOCTL_STOP_SESSION \
        CTL_CODE(FILE_DEVICE_ANTICHEAT, 0x802, METHOD_BUFFERED, FILE_ANY_ACCESS)

    #define IOCTL_GET_EVENTS \
        CTL_CODE(FILE_DEVICE_ANTICHEAT, 0x803, METHOD_BUFFERED, FILE_ANY_ACCESS)

    #define IOCTL_GET_HEARTBEAT \
        CTL_CODE(FILE_DEVICE_ANTICHEAT, 0x804, METHOD_BUFFERED, FILE_ANY_ACCESS)
#endif

// Estruturas de dados
typedef struct _TARGET_PID_REQUEST {
    ULONG TargetPid;
} TARGET_PID_REQUEST, *PTARGET_PID_REQUEST;

typedef struct _EVENT_DATA {
    ULONG EventType;
    ULONG SourcePid;
    ULONG TargetPid;
    ULONG AccessMask;
    ULONG64 Timestamp;
    WCHAR ProcessName[256];
    WCHAR ImageName[256];
} EVENT_DATA, *PEVENT_DATA;

typedef struct _EVENT_BUFFER {
    ULONG EventCount;
    EVENT_DATA Events[100]; // Buffer para até 100 eventos
} EVENT_BUFFER, *PEVENT_BUFFER;

typedef struct _HEARTBEAT_DATA {
    ULONG64 Timestamp;
    ULONG Counter;
} HEARTBEAT_DATA, *PHEARTBEAT_DATA;

// Tipos de eventos
#define EVENT_TYPE_HANDLE_OPENED     0x01
#define EVENT_TYPE_THREAD_CREATED    0x02
#define EVENT_TYPE_PROCESS_CREATED  0x03
#define EVENT_TYPE_IMAGE_LOADED     0x04
#define EVENT_TYPE_HEARTBEAT        0x05


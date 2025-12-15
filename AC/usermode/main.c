//
// main.c - Aplicativo user-mode para comunicação com o driver
//

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "..\\shared\\ioctl.h"

// Function prototypes
HANDLE OpenDevice(VOID);
VOID CloseDevice(HANDLE hDevice);
BOOL SetTargetPid(HANDLE hDevice, ULONG pid);
BOOL StartSession(HANDLE hDevice);
BOOL StopSession(HANDLE hDevice);
BOOL GetEvents(HANDLE hDevice, PEVENT_BUFFER eventBuffer);
BOOL GetHeartbeat(HANDLE hDevice, PHEARTBEAT_DATA heartbeat);
VOID PrintEvent(PEVENT_DATA event);
VOID PrintMenu(VOID);
VOID PrintEvents(EVENT_BUFFER* eventBuffer);
VOID PrintHeartbeat(HEARTBEAT_DATA* heartbeat);

// Main function
int main(int argc, char* argv[])
{
    HANDLE hDevice = INVALID_HANDLE_VALUE;
    ULONG targetPid = 0;
    int choice;
    BOOL sessionActive = FALSE;
    
    printf("========================================\n");
    printf("  Anti-Cheat User-Mode Application\n");
    printf("========================================\n\n");
    
    // Open device
    hDevice = OpenDevice();
    if (hDevice == INVALID_HANDLE_VALUE) {
        printf("ERROR: Failed to open device. Make sure the driver is loaded.\n");
        return 1;
    }
    
    printf("Device opened successfully.\n\n");
    
    // Main loop
    while (1) {
        PrintMenu();
        printf("Choice: ");
        
        if (scanf_s("%d", &choice) != 1) {
            printf("Invalid input.\n");
            while (getchar() != '\n'); // Clear input buffer
            continue;
        }
        
        switch (choice) {
            case 1: {
                // Set target PID
                printf("Enter target PID: ");
                if (scanf_s("%lu", &targetPid) == 1) {
                    if (SetTargetPid(hDevice, targetPid)) {
                        printf("Target PID set to: %lu\n", targetPid);
                    } else {
                        printf("ERROR: Failed to set target PID.\n");
                    }
                } else {
                    printf("Invalid PID.\n");
                    while (getchar() != '\n');
                }
                break;
            }
            
            case 2: {
                // Start session
                if (targetPid == 0) {
                    printf("ERROR: Please set target PID first.\n");
                    break;
                }
                if (StartSession(hDevice)) {
                    sessionActive = TRUE;
                    printf("Session started. Monitoring PID %lu...\n", targetPid);
                } else {
                    printf("ERROR: Failed to start session.\n");
                }
                break;
            }
            
            case 3: {
                // Stop session
                if (StopSession(hDevice)) {
                    sessionActive = FALSE;
                    targetPid = 0;
                    printf("Session stopped.\n");
                } else {
                    printf("ERROR: Failed to stop session.\n");
                }
                break;
            }
            
            case 4: {
                // Get events
                if (!sessionActive) {
                    printf("ERROR: Session not active. Start a session first.\n");
                    break;
                }
                EVENT_BUFFER eventBuffer = {0};
                if (GetEvents(hDevice, &eventBuffer)) {
                    PrintEvents(&eventBuffer);
                } else {
                    printf("ERROR: Failed to get events.\n");
                }
                break;
            }
            
            case 5: {
                // Get heartbeat
                if (!sessionActive) {
                    printf("ERROR: Session not active. Start a session first.\n");
                    break;
                }
                HEARTBEAT_DATA heartbeat = {0};
                if (GetHeartbeat(hDevice, &heartbeat)) {
                    PrintHeartbeat(&heartbeat);
                } else {
                    printf("ERROR: Failed to get heartbeat.\n");
                }
                break;
            }
            
            case 6: {
                // Exit
                if (sessionActive) {
                    StopSession(hDevice);
                }
                CloseDevice(hDevice);
                printf("Exiting...\n");
                return 0;
            }
            
            default:
                printf("Invalid choice.\n");
                break;
        }
        
        printf("\n");
    }
    
    return 0;
}

// Open Device
HANDLE OpenDevice(VOID)
{
    HANDLE hDevice = CreateFileW(
        USER_DEVICE_NAME,
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );
    
    return hDevice;
}

// Close Device
VOID CloseDevice(HANDLE hDevice)
{
    if (hDevice != INVALID_HANDLE_VALUE) {
        CloseHandle(hDevice);
    }
}

// Set Target PID
BOOL SetTargetPid(HANDLE hDevice, ULONG pid)
{
    TARGET_PID_REQUEST request = {0};
    DWORD bytesReturned;
    
    request.TargetPid = pid;
    
    return DeviceIoControl(
        hDevice,
        IOCTL_SET_TARGET_PID,
        &request,
        sizeof(request),
        NULL,
        0,
        &bytesReturned,
        NULL
    );
}

// Start Session
BOOL StartSession(HANDLE hDevice)
{
    DWORD bytesReturned;
    
    return DeviceIoControl(
        hDevice,
        IOCTL_START_SESSION,
        NULL,
        0,
        NULL,
        0,
        &bytesReturned,
        NULL
    );
}

// Stop Session
BOOL StopSession(HANDLE hDevice)
{
    DWORD bytesReturned;
    
    return DeviceIoControl(
        hDevice,
        IOCTL_STOP_SESSION,
        NULL,
        0,
        NULL,
        0,
        &bytesReturned,
        NULL
    );
}

// Get Events
BOOL GetEvents(HANDLE hDevice, PEVENT_BUFFER eventBuffer)
{
    DWORD bytesReturned;
    
    return DeviceIoControl(
        hDevice,
        IOCTL_GET_EVENTS,
        NULL,
        0,
        eventBuffer,
        sizeof(EVENT_BUFFER),
        &bytesReturned,
        NULL
    );
}

// Get Heartbeat
BOOL GetHeartbeat(HANDLE hDevice, PHEARTBEAT_DATA heartbeat)
{
    DWORD bytesReturned;
    
    return DeviceIoControl(
        hDevice,
        IOCTL_GET_HEARTBEAT,
        NULL,
        0,
        heartbeat,
        sizeof(HEARTBEAT_DATA),
        &bytesReturned,
        NULL
    );
}

// Print Menu
VOID PrintMenu(VOID)
{
    printf("--- Menu ---\n");
    printf("1. Set Target PID\n");
    printf("2. Start Session\n");
    printf("3. Stop Session\n");
    printf("4. Get Events\n");
    printf("5. Get Heartbeat\n");
    printf("6. Exit\n");
}

// Print Events
VOID PrintEvents(EVENT_BUFFER* eventBuffer)
{
    if (!eventBuffer) {
        return;
    }
    
    if (eventBuffer->EventCount == 0) {
        printf("No events to display.\n");
        return;
    }
    
    printf("\n=== Events (%lu) ===\n", eventBuffer->EventCount);
    
    for (ULONG i = 0; i < eventBuffer->EventCount; i++) {
        printf("\n[Event %lu]\n", i + 1);
        PrintEvent(&eventBuffer->Events[i]);
    }
    
    printf("\n");
}

// Print Event
VOID PrintEvent(PEVENT_DATA event)
{
    if (!event) {
        return;
    }
    
    // Convert timestamp to readable format
    FILETIME fileTime;
    SYSTEMTIME systemTime;
    fileTime.dwLowDateTime = (DWORD)(event->Timestamp & 0xFFFFFFFF);
    fileTime.dwHighDateTime = (DWORD)((event->Timestamp >> 32) & 0xFFFFFFFF);
    FileTimeToSystemTime(&fileTime, &systemTime);
    
    printf("Type: ");
    switch (event->EventType) {
        case EVENT_TYPE_HANDLE_OPENED:
            printf("HANDLE_OPENED");
            break;
        case EVENT_TYPE_THREAD_CREATED:
            printf("THREAD_CREATED");
            break;
        case EVENT_TYPE_PROCESS_CREATED:
            printf("PROCESS_CREATED");
            break;
        case EVENT_TYPE_IMAGE_LOADED:
            printf("IMAGE_LOADED");
            break;
        case EVENT_TYPE_HEARTBEAT:
            printf("HEARTBEAT");
            break;
        default:
            printf("UNKNOWN (0x%02X)", event->EventType);
            break;
    }
    printf("\n");
    
    printf("Time: %04d-%02d-%02d %02d:%02d:%02d.%03d\n",
        systemTime.wYear, systemTime.wMonth, systemTime.wDay,
        systemTime.wHour, systemTime.wMinute, systemTime.wSecond,
        systemTime.wMilliseconds);
    
    if (event->SourcePid != 0) {
        printf("Source PID: %lu", event->SourcePid);
        if (event->ProcessName[0] != L'\0') {
            wprintf(L" (%ls)", event->ProcessName);
        }
        printf("\n");
    }
    
    if (event->TargetPid != 0) {
        printf("Target PID: %lu\n", event->TargetPid);
    }
    
    if (event->AccessMask != 0) {
        printf("Access Mask: 0x%08X\n", event->AccessMask);
    }
    
    if (event->ImageName[0] != L'\0') {
        wprintf(L"Image: %ls\n", event->ImageName);
    }
    
    // Print event description
    switch (event->EventType) {
        case EVENT_TYPE_HANDLE_OPENED:
            printf("Description: Process opened handle to target process\n");
            break;
        case EVENT_TYPE_THREAD_CREATED:
            printf("Description: Thread created in target process\n");
            break;
        case EVENT_TYPE_PROCESS_CREATED:
            printf("Description: New process created during session\n");
            break;
        case EVENT_TYPE_IMAGE_LOADED:
            printf("Description: Driver/image loaded during session\n");
            break;
    }
}

// Print Heartbeat
VOID PrintHeartbeat(HEARTBEAT_DATA* heartbeat)
{
    if (!heartbeat) {
        return;
    }
    
    FILETIME fileTime;
    SYSTEMTIME systemTime;
    fileTime.dwLowDateTime = (DWORD)(heartbeat->Timestamp & 0xFFFFFFFF);
    fileTime.dwHighDateTime = (DWORD)((heartbeat->Timestamp >> 32) & 0xFFFFFFFF);
    FileTimeToSystemTime(&fileTime, &systemTime);
    
    printf("\n=== Heartbeat ===\n");
    printf("Counter: %lu\n", heartbeat->Counter);
    printf("Last Update: %04d-%02d-%02d %02d:%02d:%02d.%03d\n",
        systemTime.wYear, systemTime.wMonth, systemTime.wDay,
        systemTime.wHour, systemTime.wMinute, systemTime.wSecond,
        systemTime.wMilliseconds);
    printf("\n");
}


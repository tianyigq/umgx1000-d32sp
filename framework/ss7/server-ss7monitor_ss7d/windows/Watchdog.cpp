
#include "stdafx.h"

#include <stdio.h>
#include <windows.h>
#include <winsvc.h>
#include <conio.h>
#include <winioctl.h>
#include "ioctl.h"



SC_HANDLE   schSCManager = NULL;
LPCTSTR     DriverName = "WatchDogDev";
LPCTSTR     ServiceExe = "\\system32\\drivers\\WatchDog.sys";

HANDLE hDevice = INVALID_HANDLE_VALUE;
BOOL DriverOpened = FALSE;

// The following is returned by IOCTL.  It is true if the write succeeds.
BOOL    IoctlResult;
ULONG               ReturnedLength; // Number of bytes returned in output buffer

BOOL InstallDriver(SC_HANDLE SchSCManager,
                   LPCTSTR DriverName,
                   LPCTSTR serviceexe);

BOOL RemoveDriver(SC_HANDLE SchSCManager,
                  LPCTSTR DriverName);

BOOL StartDriver(SC_HANDLE SchSCManager,
                 LPCTSTR DriverName);

BOOL StopDriver(SC_HANDLE SchSCManager,
                LPCTSTR DriverName);

BOOL OpenDevice(LPCTSTR DriverName);

void DisplayLastError(LPCTSTR lpCaption)
{
#ifdef _DEBUG
    LPTSTR lpMessageBuffer;
    DWORD dwBufferLength;

    if (dwBufferLength = FormatMessage(
                             FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM,
                             NULL,
                             GetLastError(),
                             MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
                             (LPTSTR) & lpMessageBuffer,
                             0,
                             NULL))
    {
        MessageBox(NULL, lpMessageBuffer, lpCaption, MB_OK | MB_ICONERROR);
        LocalFree(lpMessageBuffer);
    }

#else
    return;

#endif
}


BOOL InstallDriver(
    SC_HANDLE  SchSCManager,
    LPCTSTR    DriverName,
    LPCTSTR    ServiceExe
)
{
    SC_HANDLE  schService;
    DWORD      err;
    TCHAR      SystemInfo[MAX_PATH];
    TCHAR    ServiceName[MAX_PATH];

    GetWindowsDirectory(SystemInfo, MAX_PATH);
    wsprintf(ServiceName, "%s%s", SystemInfo, ServiceExe);

    schService = CreateService(SchSCManager,
                               DriverName,
                               DriverName,
                               SERVICE_ALL_ACCESS,
                               SERVICE_KERNEL_DRIVER,
                               SERVICE_DEMAND_START,
                               SERVICE_ERROR_NORMAL,
                               ServiceName,
                               NULL,
                               NULL,
                               NULL,
                               NULL,
                               NULL
                              );

    if (schService == NULL)
    {
        err = GetLastError();
        DisplayLastError("InstallDriver");

        if (err == ERROR_SERVICE_EXISTS)
        {
            return TRUE;
        }
        else
        {
            DisplayLastError("fail: InstallDriver");
            return FALSE;
        }
    }

    CloseServiceHandle(schService);

    return TRUE;
}



BOOL RemoveDriver(
    SC_HANDLE  SchSCManager,
    LPCTSTR    DriverName
)
{
    SC_HANDLE  schService;
    BOOL       ret;

    schService = OpenService(SchSCManager,
                             DriverName,
                             SERVICE_ALL_ACCESS
                            );

    if (schService == NULL)
    {
        DisplayLastError("failure: OpenService");
        return FALSE;
    }

    ret = DeleteService(schService);

    if (!ret)
        DisplayLastError("failure: DeleteService");

    CloseServiceHandle(schService);

    return ret;
}



BOOL StartDriver(
    SC_HANDLE  SchSCManager,
    LPCTSTR    DriverName)
{
    SC_HANDLE  schService;
    BOOL       ret;
    DWORD      err;

    schService = OpenService(SchSCManager,
                             DriverName,
                             SERVICE_ALL_ACCESS
                            );

    if (schService == NULL)
    {
        DisplayLastError("StartDriver");
        return FALSE;
    }

    ret = StartService(schService, 0, NULL);

    if (!ret)
    {
        err = GetLastError();
        DisplayLastError("failure: StartService");
    }

    CloseServiceHandle(schService);

    return ret;
}

BOOL StopDriver(
    SC_HANDLE  SchSCManager,
    LPCTSTR    DriverName
)
{
    SC_HANDLE       schService;
    BOOL            ret;
    SERVICE_STATUS  serviceStatus;

    schService = OpenService(SchSCManager, DriverName, SERVICE_ALL_ACCESS);

    if (schService == NULL)
    {
        DisplayLastError("StopDriver");
        return FALSE;
    }

    ret = ControlService(schService,

                         SERVICE_CONTROL_STOP,
                         &serviceStatus
                        );

    if (!ret) DisplayLastError("StopDriver");

    CloseServiceHandle(schService);

    return ret;
}



BOOL OpenDevice(LPCTSTR    DriverName)
{
    char     completeDeviceName[64] = "";
    LPCTSTR  dosDeviceName = DriverName;
    BOOL     ret;

    strcat(completeDeviceName, "\\\\.\\");
    strcat(completeDeviceName, dosDeviceName);

    hDevice = CreateFile(completeDeviceName,
                         GENERIC_READ | GENERIC_WRITE,
                         0,
                         NULL,
                         OPEN_EXISTING,
                         FILE_ATTRIBUTE_NORMAL,
                         NULL
                        );

    if (hDevice == ((HANDLE) - 1))
    {
        DisplayLastError("CreateFile");
        ret = FALSE;
    }
    else
    {
        ret = TRUE;
    }

    return ret;
}

BOOL StartWatchdog(PPORT_WRITE_INPUT pPortWrite)
{
    schSCManager = OpenSCManager(NULL,
                                 NULL,
                                 SC_MANAGER_ALL_ACCESS);

    if (schSCManager)
    {
        if (InstallDriver(schSCManager, DriverName, ServiceExe))
            if (StartDriver(schSCManager, DriverName))
                if (OpenDevice(DriverName))
                    DriverOpened = TRUE;
    }
    else DisplayLastError("fail : OpenSCManager ");

    if (DriverOpened)
    {
        IoctlResult = DeviceIoControl(
                          hDevice,                // Handle to device
                          IOCTL_STARTWATCHDOG,              // IO Control code for Write
                          pPortWrite,           // Buffer to driver.  Holds port & data.
                          sizeof(PORT_WRITE_INPUT),             // Length of buffer in bytes.
                          NULL,                   // Buffer from driver.   Not used.
                          0,                      // Length of buffer in bytes.
                          &ReturnedLength,        // Bytes placed in outbuf.  Should be 0.
                          NULL                    // NULL means wait till I/O completes.
                      );

    }

    return(DriverOpened && IoctlResult);
}

BOOL ResetWatchdog(PPORT_WRITE_INPUT pPortWrite)
{
    if (DriverOpened)
    {
        IoctlResult = DeviceIoControl(
                          hDevice,                // Handle to device
                          IOCTL_RESETWATCHDOG,              // IO Control code for Write
                          pPortWrite,           // Buffer to driver.  Holds port & data.
                          sizeof(PORT_WRITE_INPUT),             // Length of buffer in bytes.
                          NULL,                   // Buffer from driver.   Not used.
                          0,                      // Length of buffer in bytes.
                          &ReturnedLength,        // Bytes placed in outbuf.  Should be 0.
                          NULL                    // NULL means wait till I/O completes.
                      );
    }

    return(DriverOpened && IoctlResult);
}

BOOL DisableWatchdog(PPORT_WRITE_INPUT pPortWrite)
{
    if (DriverOpened)
    {
        IoctlResult = DeviceIoControl(
                          hDevice,                // Handle to device
                          IOCTL_DISABLEWATCHDOG,              // IO Control code for Write
                          pPortWrite,           // Buffer to driver.  Holds port & data.
                          sizeof(ULONG),             // Length of buffer in bytes.
                          NULL,                   // Buffer from driver.   Not used.
                          0,                      // Length of buffer in bytes.
                          &ReturnedLength,        // Bytes placed in outbuf.  Should be 0.
                          NULL                    // NULL means wait till I/O completes.
                      );

        if (!IoctlResult) return FALSE;

        if (hDevice != INVALID_HANDLE_VALUE)
        {
            CloseHandle(hDevice);
            hDevice = INVALID_HANDLE_VALUE;
        }

        if (schSCManager != NULL)
        {
            StopDriver(schSCManager, DriverName);
            RemoveDriver(schSCManager, DriverName);
            CloseServiceHandle(schSCManager);
            schSCManager = NULL;
        }

        DriverOpened = FALSE;

        return TRUE;
    }

    return FALSE;
}
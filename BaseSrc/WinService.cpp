// WinService.cpp: implementation of the WinService class.
//
//////////////////////////////////////////////////////////////////////
#ifdef WIN32
#include "WinService.h"

#define SLF_CTR_LOGLEVEL0 129
#define SLF_CTR_LOGLEVEL1 130
#define SLF_CTR_LOGLEVEL2 131
#define SLF_CTR_LOGLEVEL3 132
#define SLF_CTR_LOGLEVEL4 133
#define SLF_CTR_LOGLEVEL5 134
#define SLF_CTR_LOGLEVEL6 135
#define SLF_CTR_LOGLEVEL7 136
#define SLF_CTR_LOGTYPE0	137
#define SLF_CTR_LOGTYPE1	138
#define SLF_CTR_LOGTYPE2	139
#define SLF_CTR_LOGTYPE3	140
#define SLF_CTR_LOGTYPE4	141
#define SLF_CTR_SHOWDETAIL0	142
#define SLF_CTR_SHOWDETAIL1	143
#define SLF_CTR_SHOWDETAIL2	144
#define SLF_CTR_SHOWDETAIL3	145
#define SLF_CTR_SHOWDETAIL4	146
#define SLF_CTR_SHOWDETAIL5	147
extern void ChangeSlaverLog(int nLogLevel,int nLogType);
void	SvrShutdownCleanup(void);

int		SvrIsShutdown();

int		SvrSetShutdown(void);

int		SvrInShutdown(int bForceCheck);

void	SvrBreakHandler(void);

void	SysSetBreakHandler(void (*BreakHandler) (void));

//外部实现的服务主函数
extern int Svrmain(int argc, char* argv[]);
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////
#define SHUTDOWN_CHECK_TIME         2
#define SERVER_SLEEP_TIMESLICE      2
#define SERVER_CLEANUP_WAIT		    4000



static char     szShutdownFile[MAX_PATH];
static bool     bServerShutdowning = false;
static bool     bServerShutdown = false;
extern BOOL		g_bDebugMode;
extern BOOL		g_bShutDown;

int      SvrSetShutdown(void)
{
///////////////////////////////////////////////////////////////////////////////
//  Set the shutdown flag and shutdown the library
///////////////////////////////////////////////////////////////////////////////
    bServerShutdowning = true;
	bServerShutdown = false;

	g_bShutDown = TRUE;
	MyShutDown();
    return (0);
}


int SvrInShutdown(int bForceCheck)
{
	
    time_t          tNow = time(NULL);
    static time_t   tLastCheck = 0;
    static int     bShutdown = 0;
	
    if (bForceCheck || (tNow > (tLastCheck + SHUTDOWN_CHECK_TIME)))
    {
        tLastCheck = tNow;
		
        if (bServerShutdowning)
		{
            bShutdown = 1;
		}
		else
		{
			bShutdown = 0;
		}
	}

    return (bShutdown);
}

int SvrIsShutdown()
{
	return bServerShutdown;
}

void     SvrShutdownCleanup(void)
{
    bServerShutdown = true;

	bServerShutdowning = false;

    Sleep(SERVER_CLEANUP_WAIT);

//	OutputDebugString("SvrShutdownCleanup.after Sleep");
}

int SvrStopServer(bool bWait)
{

///////////////////////////////////////////////////////////////////////////////
//  Set shutdown condition
///////////////////////////////////////////////////////////////////////////////
    SvrSetShutdown();

    if (bWait)
    {
        int             iWaitTime = 0;

        for (; SvrInShutdown(true); iWaitTime += SERVER_SLEEP_TIMESLICE)
		{
			//OutputDebugString("SvrStopServer.Sleep");
            Sleep(SERVER_SLEEP_TIMESLICE);
		}
    }

    return (0);
}


void SvrBreakHandler(void)
{
	/* Set shutdown condition */
	SvrSetShutdown();
}



///////////////////////////////////////////////////////////////////////////////
//  Comment this statement if You want a normal startup ( not as a service )
///////////////////////////////////////////////////////////////////////////////
#define SERVICE

#define NULFILE         "nul"





#ifndef SERVICE
///////////////////////////////////////////////////////////////////////////////
//  Normal startup
///////////////////////////////////////////////////////////////////////////////


#else           // #ifndef SERVICE

///////////////////////////////////////////////////////////////////////////////
//  Service startup
///////////////////////////////////////////////////////////////////////////////

#define SZDEPENDENCIES              _T("Tcpip\0")
#define SERVER_START_WAIT           8000
#define SERVER_STOP_WAIT            4000


static int      MnSetupStdHandles(void);
static VOID WINAPI ServiceCtrl(DWORD dwCtrlCode);
static VOID WINAPI ServiceMain(DWORD dwArgc, LPTSTR lpszArgv[]);
static BOOL     CmdInstallService(DWORD dwStartType);
static BOOL     CmdRemoveService(void);
static int      CmdDebugService(int argc, TCHAR * argv[]);
static BOOL     ReportStatusToSCMgr(DWORD dwCurrentState, DWORD dwWin32ExitCode,
                        DWORD dwWaitHint);
static LPTSTR   GetLastErrorText(LPTSTR lpszBuf, DWORD dwSize);
static VOID     AddToMessageLog(LPCTSTR lpszMsg);

static SERVICE_STATUS ssStatus;
static SERVICE_STATUS_HANDLE sshStatusHandle = NULL;
static DWORD    dwErr = 0;
static TCHAR    szErr[2048] = _T("");
static HANDLE g_hStopSvrEvent = NULL;

static int Run(int argc, LPTSTR argv[])
{
    int r = Svrmain(argc, argv);
	return r;
}

static int      MnSetupStdHandles(void)
{

    HANDLE      hInFile = CreateFile(NULFILE, GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            NULL, OPEN_EXISTING, 0, NULL);

    if (hInFile == INVALID_HANDLE_VALUE)
    {
        AddToMessageLog(_T("CreateFile"));
        return (-1);
    }

    HANDLE      hOutFile = CreateFile(NULFILE, GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            NULL, OPEN_EXISTING, 0, NULL);

    if (hOutFile == INVALID_HANDLE_VALUE)
    {
        AddToMessageLog(_T("CreateFile"));
        CloseHandle(hInFile);
        return (-1);
    }

    HANDLE      hErrFile = CreateFile(NULFILE, GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            NULL, OPEN_EXISTING, 0, NULL);

    if (hErrFile == INVALID_HANDLE_VALUE)
    {
        AddToMessageLog(_T("CreateFile"));
        CloseHandle(hOutFile);
        CloseHandle(hInFile);
        return (-1);
    }

    if (!SetStdHandle(STD_INPUT_HANDLE, hInFile) || !SetStdHandle(STD_OUTPUT_HANDLE, hOutFile) ||
            !SetStdHandle(STD_ERROR_HANDLE, hErrFile))
    {
        AddToMessageLog(_T("SetStdHandle"));
        CloseHandle(hErrFile);
        CloseHandle(hOutFile);
        CloseHandle(hInFile);
        return (-1);
    }

    return (0);

}

int main(int argc, TCHAR * argv[])
{

    SERVICE_TABLE_ENTRY DispTable[] =
    {
        {SZSERVICENAME, (LPSERVICE_MAIN_FUNCTION) ServiceMain},
        {NULL, NULL}
    };

    if (argc > 1)
    {
        if (_tcsicmp(_T("-install"), argv[1]) == 0)
        {
            CmdInstallService(SERVICE_AUTO_START);
            return (0);
        }
        else if (_tcsicmp(_T("-install-auto"), argv[1]) == 0)
        {
            CmdInstallService(SERVICE_AUTO_START);
            return (0);
        }
        else if (_tcsicmp(_T("-remove"), argv[1]) == 0)
        {
            CmdRemoveService();
            return (0);
        }
        else if (_tcsicmp(_T("-debug"), argv[1]) == 0)
        {
            g_bDebugMode = TRUE;
            CmdDebugService(argc, argv);
            return (0);
        }
    }
	else
	{
            g_bDebugMode = TRUE;
            CmdDebugService(argc, argv);
            return (0);
	}

    _tprintf(_T("%s -install *.ini    = Install the service with the config file\n"), argv[0]);
    _tprintf(_T("%s -remove           = Remove the service\n"), argv[0]);
    _tprintf(_T("%s -debug [*.ini] = Run as a console app for debugging with the config file or not\n"), argv[0]);


    _tprintf(_T("\nStartServiceCtrlDispatcher being called.\n"));
    _tprintf(_T("This may take several seconds.  Please wait.\n"));


///////////////////////////////////////////////////////////////////////////////
//  Setup std handles
///////////////////////////////////////////////////////////////////////////////
    if (MnSetupStdHandles() < 0)
        return (1);

///////////////////////////////////////////////////////////////////////////////
//  Service loop
///////////////////////////////////////////////////////////////////////////////
    if (!StartServiceCtrlDispatcher(DispTable))
        AddToMessageLog(_T("StartServiceCtrlDispatcher"));


    return (0);

}


#define ZeroData(d)             memset(&(d), 0, sizeof(d))

static void WINAPI ServiceMain(DWORD dwArgc, LPTSTR lpszArgv[])
{

    if ((sshStatusHandle = RegisterServiceCtrlHandler(SZSERVICENAME, ServiceCtrl)) != NULL)
    {
        ZeroData(ssStatus);

        ssStatus.dwServiceType = SERVICE_WIN32_OWN_PROCESS;
        ssStatus.dwServiceSpecificExitCode = 0;

        if (ReportStatusToSCMgr(SERVICE_START_PENDING, NO_ERROR, SERVER_START_WAIT))
        {
            ReportStatusToSCMgr(SERVICE_RUNNING, NO_ERROR, 0);

///////////////////////////////////////////////////////////////////////////////
//  Run server
///////////////////////////////////////////////////////////////////////////////
            int iSvrResult = Run((int) dwArgc, lpszArgv);
        }

        ReportStatusToSCMgr(SERVICE_STOPPED, dwErr, 0);
    }
    else
        AddToMessageLog(_T("RegisterServiceCtrlHandler"));

}


static VOID     AddToMessageLog2(LPCTSTR lpszMsg);
//extern void GetSlaverInfo(int nInfoType,char* szInfo);
//extern void ReadShareFile();
static VOID WINAPI ServiceCtrl(DWORD dwCtrlCode)
{
	//char szInfo[2048];
    switch (dwCtrlCode)
    {
        case (SERVICE_CONTROL_SHUTDOWN):
        case (SERVICE_CONTROL_STOP):
            {
				int nWaitCount = 0;
                ReportStatusToSCMgr(SERVICE_STOP_PENDING, NO_ERROR, SERVER_STOP_WAIT);

				g_hStopSvrEvent = CreateEvent(NULL, FALSE, TRUE, NULL);
				SetEvent(g_hStopSvrEvent);

///////////////////////////////////////////////////////////////////////////////
//  Signal the server to stop and wait for completion
///////////////////////////////////////////////////////////////////////////////
                SvrStopServer(false);

                while (SvrInShutdown(0))
                {
                    Sleep(SERVER_STOP_WAIT / 2);
                    ReportStatusToSCMgr(SERVICE_STOP_PENDING, NO_ERROR, SERVER_STOP_WAIT);
					nWaitCount++;

					//if(nWaitCount > 2) SvrShutdownCleanup();
                }


                ReportStatusToSCMgr(SERVICE_STOPPED, 0, 0);
            }
            break;
//		case SLF_CTR_LOGLEVEL0:
//			//ChangeSlaverLog(0,-1);
//			break;
//		case SLF_CTR_LOGLEVEL1:
//			ChangeSlaverLog(1,-1);
//			break;
//		case SLF_CTR_LOGLEVEL2:
//			ChangeSlaverLog(2,-1);
//			break;
//		case SLF_CTR_LOGLEVEL3:
//			ChangeSlaverLog(3,-1);
//			break;
//		case SLF_CTR_LOGLEVEL4:
//			ChangeSlaverLog(4,-1);
//			break;
//		case SLF_CTR_LOGLEVEL5:
//			ChangeSlaverLog(5,-1);
//			break;
//		case SLF_CTR_LOGLEVEL6:
//			ChangeSlaverLog(6,-1);
//			break;
//		case SLF_CTR_LOGLEVEL7:
//			ChangeSlaverLog(7,-1);
//			break;
//		case SLF_CTR_LOGTYPE0:
//			ChangeSlaverLog(-1,0);
//			break;
//		case SLF_CTR_LOGTYPE1:
//			ChangeSlaverLog(-1,1);
//			break;
//		case SLF_CTR_LOGTYPE2:
//			ChangeSlaverLog(-1,2);
//			break;
//		case SLF_CTR_LOGTYPE3:
//			ChangeSlaverLog(-1,3);
//			break;
//		case SLF_CTR_LOGTYPE4:
//			ChangeSlaverLog(-1,4);
//			break;
//		case SLF_CTR_SHOWDETAIL0:
//			GetSlaverInfo(0,szInfo);
//			AddToMessageLog2(szInfo);
//			break;
//		case SLF_CTR_SHOWDETAIL1:
//			GetSlaverInfo(1,szInfo);
//			AddToMessageLog2(szInfo);
//			break;
//		case SLF_CTR_SHOWDETAIL2:
//			GetSlaverInfo(2,szInfo);
//			AddToMessageLog2(szInfo);			
//			break;
//		case SLF_CTR_SHOWDETAIL3:
//			ReadShareFile();
//			break;
//		case SLF_CTR_SHOWDETAIL4:
//		case SLF_CTR_SHOWDETAIL5:
//			break;
        default:
            ReportStatusToSCMgr(ssStatus.dwCurrentState, NO_ERROR, 0);
    }

}



static BOOL     ReportStatusToSCMgr(DWORD dwCurrentState, DWORD dwWin32ExitCode,
                        DWORD dwWaitHint)
{

    static DWORD    dwCheckPoint = 1;
    BOOL            bResult = TRUE;

    if (!g_bDebugMode)
    {
        if (dwCurrentState == SERVICE_START_PENDING)
            ssStatus.dwControlsAccepted = 0;
        else
            ssStatus.dwControlsAccepted = SERVICE_ACCEPT_STOP | SERVICE_ACCEPT_SHUTDOWN;

        ssStatus.dwCurrentState = dwCurrentState;
        ssStatus.dwWin32ExitCode = dwWin32ExitCode;
        ssStatus.dwWaitHint = dwWaitHint;

        if ((dwCurrentState == SERVICE_RUNNING) || (dwCurrentState == SERVICE_STOPPED))
            ssStatus.dwCheckPoint = 0;
        else
            ssStatus.dwCheckPoint = dwCheckPoint++;


        if (!(bResult = SetServiceStatus(sshStatusHandle, &ssStatus)))
            AddToMessageLog(_T("SetServiceStatus"));

    }

    return (bResult);

}

#define CountOf(t)              (sizeof(t) / sizeof((t)[0]))
static VOID     AddToMessageLog2(LPCTSTR lpszMsg)
{

    HANDLE          hEventSource = NULL;
    LPTSTR          lpszStrings[2];
    TCHAR           szMsg[512] = _T(""),
                    szErrMsg[2048] = _T("");

    if (!g_bDebugMode)
    {
        _stprintf(szMsg, _T("%s info"), SZSERVICENAME);
        _stprintf(szErrMsg, _T("{%s}"), lpszMsg);

        lpszStrings[0] = szMsg;
        lpszStrings[1] = szErrMsg;

        if ((hEventSource = RegisterEventSource(NULL, SZSERVICENAME)) != NULL)
        {
            ReportEvent(hEventSource,   // handle of event source
                    128,    // event type
                    0,          // event category
                    0,          // event ID
                    NULL,       // current user's SID
                    2,          // strings in lpszStrings
                    0,          // no bytes of raw data
                    (const char **) lpszStrings,    // array of error strings
                    NULL);      // no raw data

            DeregisterEventSource(hEventSource);
        }
    }

}
static VOID     AddToMessageLog(LPCTSTR lpszMsg)
{

    HANDLE          hEventSource = NULL;
    LPTSTR          lpszStrings[2];
    TCHAR           szMsg[512] = _T(""),
                    szErrMsg[2048] = _T("");

    if (!g_bDebugMode)
    {
        dwErr = GetLastError();

        GetLastErrorText(szErr, CountOf(szErr));
        _stprintf(szMsg, _T("%s error: %d"), SZSERVICENAME, dwErr);
        _stprintf(szErrMsg, _T("{%s}: %s"), lpszMsg, szErr);

        lpszStrings[0] = szMsg;
        lpszStrings[1] = szErrMsg;

        if ((hEventSource = RegisterEventSource(NULL, SZSERVICENAME)) != NULL)
        {
            ReportEvent(hEventSource,   // handle of event source
                    EVENTLOG_ERROR_TYPE,    // event type
                    0,          // event category
                    0,          // event ID
                    NULL,       // current user's SID
                    2,          // strings in lpszStrings
                    0,          // no bytes of raw data
                    (const char **) lpszStrings,    // array of error strings
                    NULL);      // no raw data

            DeregisterEventSource(hEventSource);
        }
    }

}




static BOOL     CmdInstallService(DWORD dwStartType)
{

    SC_HANDLE       schService = NULL,
                    schSCManager = NULL;
    TCHAR           szPath[MAX_PATH] = _T("");

    if (GetModuleFileName(NULL, szPath, CountOf(szPath)) == 0)
    {
        _tprintf(_T("Unable to install %s - %s\n"), SZSERVICEDISPLAYNAME,
                GetLastErrorText(szErr, CountOf(szErr)));
        return (FALSE);
    }

    if ((schSCManager = OpenSCManager(NULL, NULL, SC_MANAGER_ALL_ACCESS)) != NULL)
    {
        schService = CreateService(
                schSCManager,   // SCManager database
                SZSERVICENAME,  // name of service
                SZSERVICEDISPLAYNAME,   // name to display
                SERVICE_ALL_ACCESS, // desired access
                SERVICE_WIN32_SHARE_PROCESS,  // service type
                dwStartType,    // start type
                SERVICE_ERROR_NORMAL,   // error control type
                szPath,         // service's binary
                NULL,           // no load ordering group
                NULL,           // no tag identifier
                SZDEPENDENCIES, // dependencies
                NULL,           // LocalSystem account
                NULL);          // no password

        if (schService != NULL)
        {
            _tprintf(_T("%s installed.\n"), SZSERVICEDISPLAYNAME);
            CloseServiceHandle(schService);
            CloseServiceHandle(schSCManager);

            return (TRUE);
        }
        else
            _tprintf(_T("CreateService failed - %s\n"),
                    GetLastErrorText(szErr, CountOf(szErr)));

        CloseServiceHandle(schSCManager);
    }
    else
        _tprintf(_T("OpenSCManager failed - %s\n"),
                GetLastErrorText(szErr, CountOf(szErr)));

    return (FALSE);

}



static BOOL     CmdRemoveService(void)
{

    SC_HANDLE       schService = NULL,
                    schSCManager = NULL;

    if ((schSCManager = OpenSCManager(NULL, NULL, SC_MANAGER_ALL_ACCESS)) != NULL)
    {
        schService = OpenService(schSCManager, SZSERVICENAME, SERVICE_ALL_ACCESS);

        if (schService != NULL)
        {
            if (ControlService(schService, SERVICE_CONTROL_STOP, &ssStatus))
            {
                _tprintf(_T("Stopping %s."), SZSERVICEDISPLAYNAME);
                Sleep(1000);

                while (QueryServiceStatus(schService, &ssStatus))
                {
                    if (ssStatus.dwCurrentState == SERVICE_STOP_PENDING)
                    {
                       _tprintf(_T("."));
                        Sleep(1000);
                    }
                    else
                        break;
                }

                if (ssStatus.dwCurrentState == SERVICE_STOPPED)
                    _tprintf(_T("\n%s stopped.\n"), SZSERVICEDISPLAYNAME);
                else
                    _tprintf(_T("\n%s failed to stop.\n"), SZSERVICEDISPLAYNAME);

            }

            if (DeleteService(schService))
            {
                _tprintf(_T("%s removed.\n"), SZSERVICEDISPLAYNAME);
                CloseServiceHandle(schService);
                CloseServiceHandle(schSCManager);

                return (TRUE);
            }
            else
                _tprintf(_T("DeleteService failed - %s\n"), GetLastErrorText(szErr, CountOf(szErr)));

            CloseServiceHandle(schService);
        }
        else
            _tprintf(_T("OpenService failed - %s\n"), GetLastErrorText(szErr, CountOf(szErr)));

        CloseServiceHandle(schSCManager);
    }
    else
        _tprintf(_T("OpenSCManager failed - %s\n"), GetLastErrorText(szErr, CountOf(szErr)));


    return (FALSE);

}



static int      CmdDebugService(int argc, LPTSTR argv[])
{

    _tprintf(_T("Debugging %s.\n"), SZSERVICEDISPLAYNAME);

///////////////////////////////////////////////////////////////////////////////
//  Run server
///////////////////////////////////////////////////////////////////////////////
    return (Run(argc, argv));

}



static LPTSTR   GetLastErrorText(LPTSTR lpszBuf, DWORD dwSize)
{

    DWORD           dwRet,
                    dwError = GetLastError();
    LPTSTR          lpszTemp = NULL;

    dwRet = FormatMessage(
            FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_ARGUMENT_ARRAY,
            NULL,
            dwError,
            LANG_NEUTRAL,
            (LPTSTR) & lpszTemp,
            0,
            NULL);

    if ((dwRet == 0) || ((long) dwSize < (long) (dwRet + 14)))
        lpszBuf[0] = TCHAR('\0');
    else
    {
        lpszTemp[lstrlen(lpszTemp) - 2] = TCHAR('\0');

        _stprintf(lpszBuf, _T("%s (0x%x)"), lpszTemp, dwError);
    }

    if (lpszTemp != NULL)
        LocalFree((HLOCAL) lpszTemp);

    return (lpszBuf);

}

static void (*SysBreakHandler) (void) = NULL;

static BOOL WINAPI SysBreakHandlerRoutine(DWORD dwCtrlType)
{
	BOOL bReturnValue = FALSE;

	switch (dwCtrlType) {
	case CTRL_C_EVENT:
	case CTRL_CLOSE_EVENT:
	case CTRL_SHUTDOWN_EVENT:
		if (SysBreakHandler != NULL)
			SysBreakHandler(), bReturnValue = TRUE;

		break;
	}

	return bReturnValue;
}


void SysSetBreakHandler(void (*BreakHandler) (void))
{
	if (SysBreakHandler == NULL)
		SetConsoleCtrlHandler(SysBreakHandlerRoutine,
				      (BreakHandler != NULL) ? TRUE: FALSE);
	SysBreakHandler = BreakHandler;
}



BOOL	g_bShutDown = FALSE;
BOOL	g_bDebugMode = FALSE;
BOOL WINAPI CtrlHandler( DWORD dwCtrlType );
int Svrmain(int argc, char* argv[])
{
	SysSetBreakHandler(SvrBreakHandler);
	SetConsoleCtrlHandler( CtrlHandler, TRUE );

	MySvrMain(argc,argv);

	SvrShutdownCleanup();

	return 0;
}

BOOL WINAPI CtrlHandler( DWORD dwCtrlType )
{
   // Dispatch Based On CtrlType
   switch( dwCtrlType )
   {
	  // 帐号注销时不关闭服务
	  case CTRL_LOGOFF_EVENT:
		  break;
   
      case CTRL_C_EVENT:
      case CTRL_BREAK_EVENT:
      case CTRL_CLOSE_EVENT:
      case CTRL_SHUTDOWN_EVENT:
      default:
		g_bShutDown = TRUE;
		MyShutDown();
        return TRUE;
   }

   return FALSE;
}

#endif          // #ifndef SERVICE

#endif	//#ifdef WIN32

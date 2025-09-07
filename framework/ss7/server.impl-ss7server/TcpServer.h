//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：TcpServer.h
//摘    要：服务器端网络版函数声明
//

#ifndef TCPSERVER_H
#define TCPSERVER_H

#ifdef OS_UNIX
#ifdef __cplusplus
extern "C"
{
#endif
#endif

#ifdef OS_MSWIN
    typedef BOOL (WINAPI* LPF_B_uCpIPpIP)(UCHAR, PIP, PIP);
    typedef UCHAR(WINAPI* LPF_UC_pIP)(PIP);  //added by ouyang 2002.10.15
#elif defined (OS_UNIX)
    typedef BOOL (WINAPI* LPF_B_uCpIPportpIPdw)(UCHAR, PIPPORT, PIP, DWORD);
    typedef UCHAR(WINAPI* LPF_UC_pIPdwpC)(PIP, DWORD, PCHAR);
	typedef UCHAR(WINAPI* LPF_UC_pIPpIPndwpC)(PIP, PIP,int, DWORD, PCHAR);
#endif
    typedef WORD(WINAPI* LPF_W_uCppuC)(UCHAR, PUCHAR*);

    typedef BOOL (WINAPI* LPF_B_uCpuC)(UCHAR, PUCHAR);

	typedef BOOL(WINAPI* LPF_B_nuCpuC)(int, UCHAR, PUCHAR);

    typedef BOOL (WINAPI* LPF_B_uCWpuC)(UCHAR, WORD, PUCHAR);

    typedef BOOL (WINAPI* LPF_B_uC)(UCHAR);
    typedef WORD(WINAPI* LPF_W_uC)(UCHAR);
    typedef BOOL (WINAPI* LPF_B_V)();
    typedef BOOL (WINAPI* LPF_B_pC)(char*);
    typedef BOOL (WINAPI* LPF_B_TCPIPMSGHANDLER)(TCPIPMSGHANDLER);
    typedef void (WINAPI* LPF_V_pWpWpWpW)(PWORD, PWORD, PWORD, PWORD);  //add by wangjiang 2002.5.16
    typedef VOID (WINAPI* LPF_V_B)(BOOL);
    typedef VOID (WINAPI* LPF_V_BB)(BOOL, BOOL);
#ifdef OS_UNIX
#ifdef __cplusplus
}

#endif
#endif


#ifdef OS_MSWIN
LPF_B_uCpIPpIP    TCPServerInit;
#elif defined (OS_UNIX)
LPF_B_uCpIPportpIPdw    TCPServerInit;  //by wy for multiport
#endif
LPF_B_V      TCPServerClose;
LPF_B_V      TCPServerOnTimer;
LPF_W_uC     TCPServerQueryFreeSendItem;
LPF_W_uC     TCPServerQueryRcvFreeSpace;
LPF_B_uCWpuC    TCPServerSendMsg;
LPF_B_pC     TCPServerGetErrMsg;
LPF_B_TCPIPMSGHANDLER  TCPServerSetRxMsgHandler;
LPF_V_pWpWpWpW    GetTcpServerVersion; //add by wangjiang 2002.5.16
//added by ouyang 2002.10.15
#ifdef OS_MSWIN
LPF_UC_pIP                  TCPServerGW2Start;
#elif defined (OS_UNIX)
LPF_UC_pIPdwpC                  TCPServerGW2Start; //by wy for multiport
LPF_UC_pIPpIPndwpC				TCPServerGW3Start;	//add by pgy for 3064
#endif
LPF_B_uCpuC                 GW2TCPSendMSG;
LPF_B_nuCpuC                 GW3TCPSendMSG;
LPF_B_V      TCPCheckBufferEmpty;
LPF_V_BB                    SetMaster;


HINSTANCE  hTCPServer;

BOOL ValidateTcpServerVersion(WORD wMajor, WORD wMinor, WORD wThird, WORD wBuild, LPSTR errmsg)
{
    WORD wRequiredMajor, wRequiredMinor, wRequiredThird, wRequiredBuild;

    wRequiredMajor = 3;
    wRequiredMinor = 4;
    wRequiredThird = 0;
    wRequiredBuild = 0;

    if (wMajor >= wRequiredMajor
            && wMinor >= wRequiredMinor
            && wThird >= wRequiredThird
            && wBuild >= wRequiredBuild)
        return TRUE;
    else
    {

#ifdef OS_MSWIN
        wsprintf(errmsg, "TcpServer.Dll %d.%d.%d.%d，please update to %d.%d.%d.%d version", wMajor, wMinor, wThird, wBuild);
#elif defined(OS_UNIX)
        wsprintf(errmsg, "libTcpServer.so %d.%d.%d.%d，please update to %d.%d.%d.%d Version", wMajor, wMinor, wThird, wBuild);
#endif
        return FALSE;
    }
}

#ifdef __unix__
extern  int b_use_sctp;
#endif

BOOL LoadDllTCPServer(LPSTR errmsg)
{

#ifdef OS_MSWIN
    char szDllFile[] = "TcpServer.DLL";
#elif defined(OS_UNIX)
    char szDllFile[64];
    if (b_use_sctp) 
	    sprintf(szDllFile,"libSctpServer.so");
    else 
	    sprintf(szDllFile,"libTcpServer.so");
#endif
    WORD wMajor, wMinor, wThird, wBuild; //add by wangjiang 2002.5.8

    hTCPServer = LoadLibrary(szDllFile);

    if (hTCPServer == NULL)
    {
        wsprintf(errmsg, "Starting No.7 Server failed: loading TCP/IP module failed\"%s\"!", szDllFile);

        return FALSE;
    }

#ifdef OS_MSWIN
    TCPServerInit = (LPF_B_uCpIPpIP) GetProcAddress(hTCPServer, "InitTcpServer");

#elif defined (OS_UNIX)
    TCPServerInit = (LPF_B_uCpIPportpIPdw) GetProcAddress(hTCPServer, "InitTcpServer");

#endif
    if (TCPServerInit == NULL)
    {
        wsprintf(errmsg, "Starting No.7 Server failed: \"InitTcpServer()\" not found! DLL=%s!", szDllFile);

        FreeLibrary(hTCPServer);
        return FALSE;
    }

    TCPServerClose = (LPF_B_V) GetProcAddress(hTCPServer, "CloseTcpServer");

    if (TCPServerClose == NULL)
    {
        wsprintf(errmsg, "Starting No.7 Server failed: \"CloseTcpServer()\" not found! %s!", szDllFile);

        FreeLibrary(hTCPServer);
        return FALSE;
    }

    TCPServerOnTimer = (LPF_B_V) GetProcAddress(hTCPServer, "TcpServerOnTimer");

    if (TCPServerOnTimer == NULL)
    {
        wsprintf(errmsg, "Starting No.7 Server failed: \"TcpServerOnTimer()\" not found! %s!", szDllFile);

        FreeLibrary(hTCPServer);
        return FALSE;
    }

    TCPServerQueryFreeSendItem = (LPF_W_uC) GetProcAddress(hTCPServer, "TcpServerQueryFreeSendItem");

    if (TCPServerQueryFreeSendItem == NULL)
    {
        wsprintf(errmsg, "Starting No.7 Server failed: \"TcpServerQueryFreeSendItem()\" not found! %s!", szDllFile);

        FreeLibrary(hTCPServer);
        return FALSE;
    }

    TCPServerQueryRcvFreeSpace = (LPF_W_uC) GetProcAddress(hTCPServer, "TcpServerQueryRcvFreeSpace");

    if (TCPServerQueryRcvFreeSpace == NULL)
    {
        wsprintf(errmsg, "Starting No.7 Server failed: \"TcpServerQueryRcvFreeSpace()\" not found! %s!", szDllFile);

        FreeLibrary(hTCPServer);
        return FALSE;
    }

    TCPServerSetRxMsgHandler = (LPF_B_TCPIPMSGHANDLER) GetProcAddress(hTCPServer, "SetRxMsgHandler");

    if (TCPServerSetRxMsgHandler == NULL)
    {
        wsprintf(errmsg, "Starting No.7 Server failed: \"SetRxMsgHandler()\" not found! %s!", szDllFile);

        FreeLibrary(hTCPServer);
        return FALSE;
    }

    TCPServerSendMsg = (LPF_B_uCWpuC) GetProcAddress(hTCPServer, "TcpServerSendMsg");

    if (TCPServerSendMsg == NULL)
    {
        wsprintf(errmsg, "Starting No.7 Server failed: \"TcpServerSendMsg()\" not found! %s!", szDllFile);

        FreeLibrary(hTCPServer);
        return FALSE;
    }

    TCPServerGetErrMsg = (LPF_B_pC) GetProcAddress(hTCPServer, "TcpServerGetErrMsg");

    if (TCPServerGetErrMsg == NULL)
    {
        wsprintf(errmsg, "Starting No.7 Server failed: \"TcpServerGetErrMsg()\" not found! %s!", szDllFile);

        FreeLibrary(hTCPServer);
        return FALSE;
    }

    //add by wangjiang 2002.5.16-------begin
    GetTcpServerVersion = (LPF_V_pWpWpWpW) GetProcAddress(hTCPServer, "GetTcpServerVersion");

    if (GetTcpServerVersion == NULL)
    {
        wsprintf(errmsg, "Starting No.7 Server failed: \"GetTcpServerVersion()\" not found! %s!", szDllFile);

        FreeLibrary(hMMFServer);
        return FALSE;
    }
    else
    {
        GetTcpServerVersion(&wMajor, &wMinor, &wThird, &wBuild);

        if (!ValidateTcpServerVersion(wMajor, wMinor, wThird, wBuild, errmsg))
            return FALSE;
    }

    //add by wangjiang 2002.5.16-------end

    //added by ouyang 2002.10.15  ---begin

#ifdef OS_MSWIN
    TCPServerGW2Start = (LPF_UC_pIP)GetProcAddress(hTCPServer, "TcpServerGW2Start");

#elif defined (OS_UNIX)
    TCPServerGW2Start = (LPF_UC_pIPdwpC)GetProcAddress(hTCPServer, "TcpServerGW2Start"); //by wy for multiport
	TCPServerGW3Start = (LPF_UC_pIPpIPndwpC)GetProcAddress(hTCPServer, "TcpServerGW3Start"); //by wy for multiport
#endif
	if (TCPServerGW2Start == NULL || TCPServerGW3Start == NULL)
    {
        wsprintf(errmsg, "Starting No.7 Server failed: \"TCPServerGw2Start()\" not found! %s!", szDllFile);

        FreeLibrary(hTCPServer);
        return FALSE;
    }

    GW2TCPSendMSG = (LPF_B_uCpuC)GetProcAddress(hTCPServer, "GW2TCPSendMSG");
	GW3TCPSendMSG = (LPF_B_nuCpuC)GetProcAddress(hTCPServer, "GW3TCPSendMSG");

	if (GW2TCPSendMSG == NULL || GW3TCPSendMSG == NULL)
    {
        wsprintf(errmsg, "Starting No.7 Server failed: \"GW2TCPSendMSG()\" not found! %s!", szDllFile);

        FreeLibrary(hTCPServer);
        return FALSE;
    }

    SetMaster = (LPF_V_BB)GetProcAddress(hTCPServer, "SetMaster");

    if (SetMaster == NULL)
    {
        wsprintf(errmsg, "Starting No.7 Server failed: \"GW2ConnectServer()\" not found! %s!", szDllFile);

        FreeLibrary(hTCPServer);
        return FALSE;
    }

    TCPCheckBufferEmpty = (LPF_B_V)GetProcAddress(hTCPServer, "TCPCheckBufferEmpty");

    if (TCPCheckBufferEmpty == NULL)
    {
        wsprintf(errmsg, "Starting No.7 Server failed: \"TCPCheckBufferEmpty()\" not found! %s!", szDllFile);

        FreeLibrary(hTCPServer);
        return FALSE;
    }

    return TRUE;
}

void FreeDllTCPServer()
{
    if (hTCPServer != NULL)
    {
        FreeLibrary(hTCPServer);
        hTCPServer = NULL;
    }
}

#endif

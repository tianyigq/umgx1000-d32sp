//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：Mmfserver.cpp
//摘    要：7号信令单机版服务器端控制模块
//
#ifndef MMFSERVER_H
#define MMFSERVER_H

#ifdef    OS_UNIX
#ifdef __cplusplus
extern "C"
{
#endif
#endif

#ifdef OS_MSWIN
    typedef BOOL (WINAPI* LPF_B_uCpIPpIP)(UCHAR, PIP, PIP);
#else
    typedef BOOL (WINAPI* LPF_B_uCpIPpIP)(UCHAR, PIPPORT, PIP);
#endif

    typedef WORD(WINAPI* LPF_W_uCppuC)(UCHAR, PUCHAR*);
    typedef BOOL (WINAPI* LPF_B_uCWpuC)(UCHAR, WORD, PUCHAR);
    typedef BOOL (WINAPI* LPF_B_uC)(UCHAR);
    typedef WORD(WINAPI* LPF_W_uC)(UCHAR);
    typedef BOOL (WINAPI* LPF_B_V)();
    typedef BOOL (WINAPI* LPF_B_pC)(char*);
    typedef BOOL (WINAPI* LPF_B_TCPIPMSGHANDLER)(TCPIPMSGHANDLER);
    typedef void (WINAPI* LPF_V_pWpWpWpW)(PWORD, PWORD, PWORD, PWORD);  //Add by wangjiang 2002.5.16

#ifdef OS_UNIX
#ifdef __cplusplus
}

#endif
#endif

LPF_B_uCpIPpIP    MMFServerInit;
LPF_B_V      MMFServerClose;
LPF_B_V      MMFServerOnTimer;
LPF_W_uC     MMFServerQueryFreeSendItem;
LPF_W_uC     MMFServerQueryRcvFreeSpace;
LPF_B_uCWpuC    MMFServerSendMsg;
LPF_B_pC     MMFServerGetErrMsg;
LPF_B_TCPIPMSGHANDLER  MMFServerSetRxMsgHandler;
LPF_V_pWpWpWpW    GetMMFServerVersion; //add by wangjiang 2002.5.16
LPF_B_uC     MMFServerClearSendBuf;


HINSTANCE  hMMFServer;

//append by wangjiang 2002.5.8------begin
BOOL ValidateMMFServerVersion(WORD wMajor, WORD wMinor, WORD wThird, WORD wBuild, LPSTR errmsg)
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
        wsprintf(errmsg, "MMFServer.Dll %d.%d.%d.%d, please update to %d.%d.%d.%d Version", wMajor, wMinor, wThird, wBuild);
#elif defined(OS_UNIX)
        wsprintf(errmsg, "libMmfServer.so %d.%d.%d.%d, please update to %d.%d.%d.%d Version", wMajor, wMinor, wThird, wBuild);
#endif
        return FALSE;
    }
}

BOOL LoadDllMMFServer(LPSTR errmsg)
{

#ifdef OS_MSWIN
    char szDllFile[] = "MmfServer.DLL";
#elif defined(OS_UNIX)
    char szDllFile[] =  "libMmfServer.so";
#endif
    WORD wMajor, wMinor, wThird, wBuild; //add by wangjiang 2002.5.8

    hMMFServer = LoadLibrary(szDllFile);

    if (hMMFServer == NULL)
    {
        wsprintf(errmsg, "Starting No.7 Server failed : Loading TCP/IP module failed\"%s\"!", szDllFile);

        return FALSE;
    }

    MMFServerInit = (LPF_B_uCpIPpIP) GetProcAddress(hMMFServer, "MMFServerInit");

    if (MMFServerInit == NULL)
    {
        wsprintf(errmsg, "Starting No.7 Server failed : \"MMFServerInit()\" not found! %s!", szDllFile);

        FreeLibrary(hMMFServer);
        return FALSE;
    }

    MMFServerClose = (LPF_B_V) GetProcAddress(hMMFServer, "MMFServerClose");

    if (MMFServerClose == NULL)
    {
        wsprintf(errmsg, "Starting No.7 Server failed : \"MMFServerClose()\" not found! %s!", szDllFile);

        FreeLibrary(hMMFServer);
        return FALSE;
    }

    MMFServerOnTimer = (LPF_B_V) GetProcAddress(hMMFServer, "MMFServerOnTimer");

    if (MMFServerOnTimer == NULL)
    {
        wsprintf(errmsg, "Starting No.7 Server failed : \"MMFServerOnTimer()\" not found! %s!", szDllFile);

        FreeLibrary(hMMFServer);
        return FALSE;
    }

    MMFServerQueryFreeSendItem = (LPF_W_uC) GetProcAddress(hMMFServer, "MMFServerQueryFreeSendItem");

    if (MMFServerQueryFreeSendItem == NULL)
    {
        wsprintf(errmsg, "Starting No.7 Server failed : \"MMFServerQueryFreeSendItem()\" not found! %s!", szDllFile);

        FreeLibrary(hMMFServer);
        return FALSE;
    }

    MMFServerQueryRcvFreeSpace = (LPF_W_uC) GetProcAddress(hMMFServer, "MMFServerQueryRcvFreeSpace");

    if (MMFServerQueryRcvFreeSpace == NULL)
    {
        wsprintf(errmsg, "Starting No.7 Server failed : \"MMFServerQueryRcvFreeSpace()\" not found! %s!", szDllFile);

        FreeLibrary(hMMFServer);
        return FALSE;
    }

    MMFServerSetRxMsgHandler = (LPF_B_TCPIPMSGHANDLER) GetProcAddress(hMMFServer, "MMFServerSetRxMsgHandler");

    if (MMFServerSetRxMsgHandler == NULL)
    {
        wsprintf(errmsg, "Starting No.7 Server failed : \"MMFServerSetRxMsgHandler()\" not found! %s!", szDllFile);

        FreeLibrary(hMMFServer);
        return FALSE;
    }

    MMFServerSendMsg = (LPF_B_uCWpuC) GetProcAddress(hMMFServer, "MMFServerSendMsg");

    if (MMFServerSendMsg == NULL)
    {
        wsprintf(errmsg, "Starting No.7 Server failed : \"MMFServerSendMsg()\" not found! %s!", szDllFile);

        FreeLibrary(hMMFServer);
        return FALSE;
    }

    MMFServerClearSendBuf = (LPF_B_uC) GetProcAddress(hMMFServer, "MMFServerClearSendBuf");

    MMFServerGetErrMsg = (LPF_B_pC) GetProcAddress(hMMFServer, "MMFServerGetErrMsg");

    if (MMFServerGetErrMsg == NULL)
    {
        wsprintf(errmsg, "Starting No.7 Server failed : \"MMFServerGetErrMsg()\" not found! %s!", szDllFile);

        FreeLibrary(hMMFServer);
        return FALSE;
    }

    //add by wangjiang 2002.5.16-------begin
    GetMMFServerVersion = (LPF_V_pWpWpWpW) GetProcAddress(hMMFServer, "GetMMFServerVersion");

    if (MMFServerGetErrMsg == NULL)
    {
        wsprintf(errmsg, "Starting No.7 Server failed : \"GetMMFServerVersion()\" not found! %s!", szDllFile);

        FreeLibrary(hMMFServer);
        return FALSE;
    }
    else
    {
        GetMMFServerVersion(&wMajor, &wMinor, &wThird, &wBuild);

        if (!ValidateMMFServerVersion(wMajor, wMinor, wThird, wBuild, errmsg))
            return FALSE;
    }

    //add by wangjiang 2002.5.16-------end

    return TRUE;
}

void FreeDllMMFServer()
{
    if (hMMFServer != NULL)
    {
        FreeLibrary(hMMFServer);
        hMMFServer = NULL;
    }
}

#endif      //end of MMFSERVER_H

//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：TcpClient.h
//摘    要：7号信令TUP客户端部分的声明
//

//*******************************************************************************
// 修改记录：
// 1.   标记：wangjiang for cPCI 2003.4.23
//  增加对SHD-30/60/120A-CT/CPCI SHT-16B-CT/CPCI卡以及热插拔的支持。
//*******************************************************************************

/*
typedef BOOL (*RXMSGHANDLER) (WORD, UCHAR, WORD, PUCHAR);
BOOL WINAPI StartTcpClient( PIP    pMasterIp,
       PIP    SlaveIp,
       RXMSGHANDLER Ss7EvtHandler,
       BOOL   bEnDbgVw,
       PUCHAR   szSsmErrMsg)
BOOL WINAPI CloseTcpClient(void)
BOOL WINAPI TcpClientOnTimer8ms(void);

WORD WINAPI TcpClientQueryFreeSendItem(void)
BOOL WINAPI TcpClientSendMsg(WORD wMsgLen, PUCHAR pucMsg)
*/

//typedef BOOL (*RXMSGHANDLER) (WORD, UCHAR, WORD, PUCHAR); //masked by wangjiang for cPCI 2003.4.23
typedef BOOL (*RXMSGHANDLER)(WORD, UCHAR, WORD, PUCHAR, int);   //add by wangjiang for cPCI 2003.4.23



typedef BOOL (WINAPI* TCPCLIENT_StartTcpClient_MsWin)(PIP, PIP, PIP,RXMSGHANDLER, BOOL, LPSTR); //by wy for multiport
typedef BOOL (WINAPI* TCPCLIENT_B_pIPdwdwpIPdwdwRXMSGHANDLERBpC)(PIP, DWORD, DWORD, PIP, DWORD, DWORD,PIP,RXMSGHANDLER, BOOL, LPSTR);

typedef BOOL (WINAPI* TCPCLIENT_B_V)(void);
typedef WORD(WINAPI* TCPCLIENT_W_V)(void);
typedef BOOL (WINAPI* TCPCLIENT_B_WpuC)(WORD, PUCHAR);
typedef void (WINAPI* TCPCLIENT_V_pWpWpWpW)(WORD*, WORD*, WORD*, WORD*);   //Appended by wangjiang 2002.5.8 for Version Check

//added by ouyang 2002.10.15
typedef BOOL (WINAPI* TCPCLIENT_B_WWpuC)(WORD, WORD, PUCHAR);
typedef WORD(WINAPI* TCPCLIENT_W_UC)(UCHAR);
extern void debug_print(int level, char *szlog);
#ifdef OS_MSWIN
TCPCLIENT_StartTcpClient_MsWin StartTcpClient;
#elif defined(OS_UNIX)
TCPCLIENT_StartTcpClient_MsWin StartTcpClient;
TCPCLIENT_B_pIPdwdwpIPdwdwRXMSGHANDLERBpC StartTcpClient_linux;
#endif
TCPCLIENT_B_V      CloseTcpClient;
//TCPCLIENT_B_WpuC     TcpClientSendMsg;
TCPCLIENT_B_WWpuC     TcpClientSendMsg;

TCPCLIENT_B_V      TcpClientOnTimer8ms;

//modified by ouyang 2002.10.15
//TCPCLIENT_W_V      TcpClientQueryFreeSendItem;
TCPCLIENT_W_UC      TcpClientQueryFreeSendItem;

TCPCLIENT_V_pWpWpWpW    GetTcpclntVersion;


HINSTANCE  hTcpClient;

//append by wangjiang 2002.5.16------begin
BOOL ValidateTcpclntVersion(WORD wMajor, WORD wMinor, WORD wThird, WORD wBuild, LPSTR errmsg)
{
//++++++++++START++++++++++++++ //add by wy for linux transplant Sun May  9 08:54:31 CST 2004
    int err_code;
    err_code = wMajor >= 3 ? (wMajor == 3 ? (wMinor >= 4 ? TRUE : FALSE) : TRUE) : FALSE;

    if (err_code) return TRUE;

//++++++++++END+++++++++++++++++ //add by wy for linux transplant
    wsprintf(errmsg, "Dll Version %d.%d.%d.%d less than 3.4.0.0, please use the newer Dll file", wMajor, wMinor, wThird, wBuild);
	debug_print(LOG_ERR,errmsg);
    return FALSE;
}

//append by wangjiang 2002.5.16------end

BOOL LoadDllTcpClient(char* pszDllFile, LPSTR errmsg)
{
    hTcpClient = LoadLibrary(pszDllFile);
    WORD wMajor, wMinor, wThird, wBuild; //add by wangjiang 2002.5.16

    if (hTcpClient == NULL)
    {
        wsprintf(errmsg, "Loading SS7 module '%s' failed!", pszDllFile); //add by wangjiang for 不再输出中文错误信息 2003.9.1
        debug_print(LOG_ERR,errmsg);
		return FALSE;
    }

#ifdef OS_MSWIN
    StartTcpClient = (TCPCLIENT_StartTcpClient_MsWin) GetProcAddress(hTcpClient, "StartTcpClient"); //by wy for multiport

#elif defined(OS_UNIX)
	StartTcpClient = (TCPCLIENT_StartTcpClient_MsWin) GetProcAddress(hTcpClient, "StartTcpClient");
	StartTcpClient_linux=(TCPCLIENT_B_pIPdwdwpIPdwdwRXMSGHANDLERBpC)StartTcpClient;
#endif
    if (StartTcpClient == NULL)
    {
        wsprintf(errmsg, "Loading SS7 module failed: \"StartTcpClient()\" not found! DLL=%s!", pszDllFile); //add by wangjiang for 不再输出中文错误信息 2003.9.1
        FreeLibrary(hTcpClient);
		debug_print(LOG_ERR,errmsg);
        return FALSE;
    }

    CloseTcpClient = (TCPCLIENT_B_V) GetProcAddress(hTcpClient, "CloseTcpClient");

    if (CloseTcpClient == NULL)
    {
        wsprintf(errmsg, "Loading SS7 module failed: \"CloseTcpClient()\" not found! DLL=%s!", pszDllFile); //add by wangjiang for 不再输出中文错误信息 2003.9.1
        FreeLibrary(hTcpClient);
		debug_print(LOG_ERR,errmsg);
        return FALSE;
    }

// TcpClientSendMsg = (TCPCLIENT_B_WpuC) GetProcAddress(hTcpClient, "TcpClientSendMsg");
    TcpClientSendMsg = (TCPCLIENT_B_WWpuC) GetProcAddress(hTcpClient, "TcpClientSendMsg");

    if (TcpClientSendMsg == NULL)
    {
        wsprintf(errmsg, "China No.7 control module boot failed：: \"TcpClientSendMsg()\" not found! DLL=%s!", pszDllFile);
        FreeLibrary(hTcpClient);
		debug_print(LOG_ERR,errmsg);
        return FALSE;
    }

    TcpClientOnTimer8ms = (TCPCLIENT_B_V) GetProcAddress(hTcpClient, "TcpClientOnTimer8ms");

    if (TcpClientOnTimer8ms == NULL)
    {
        wsprintf(errmsg, "China No.7 control module boot failed：: \"TcpClientOnTimer8ms()\" not found! DLL=%s!", pszDllFile);
        FreeLibrary(hTcpClient);
		debug_print(LOG_ERR,errmsg);
        return FALSE;
    }

// TcpClientQueryFreeSendItem = (TCPCLIENT_W_V) GetProcAddress(hTcpClient, "TcpClientQueryFreeSendItem");
    TcpClientQueryFreeSendItem = (TCPCLIENT_W_UC) GetProcAddress(hTcpClient, "TcpClientQueryFreeSendItem");

    if (TcpClientQueryFreeSendItem == NULL)
    {
        wsprintf(errmsg, "China No.7 control module boot failed：: \"TcpClientQueryFreeSendItem()\" not found! DLL=%s!", pszDllFile);
        FreeLibrary(hTcpClient);
		debug_print(LOG_ERR,errmsg);
        return FALSE;
    }

    GetTcpclntVersion = (TCPCLIENT_V_pWpWpWpW) GetProcAddress(hTcpClient, "GetTcpclntVersion");

    //if(TcpClientQueryFreeSendItem == NULL) //masked by wangjiang 2002.12.10

    if (GetTcpclntVersion == NULL) //add by wangjiang 2002.12.10
    {
        //masked by wangjiang for 不再输出中文错误信息 2003.9.1
        wsprintf(errmsg, "China No.7 control module boot failed：: \"GetTcpclntVersion()\" not found! DLL=%s!", pszDllFile);
        FreeLibrary(hTcpClient);
		debug_print(LOG_ERR,errmsg);
        return FALSE;
    }
    else
    {
        GetTcpclntVersion(&wMajor, &wMinor, &wThird, &wBuild);

        if (!ValidateTcpclntVersion(wMajor, wMinor, wThird, wBuild, errmsg))
            return FALSE;
    }

    return TRUE;
}



void FreeDllTcpClient()
{
    if (hTcpClient != NULL)
    {
        FreeLibrary(hTcpClient);
        hTcpClient = NULL;
    }
}

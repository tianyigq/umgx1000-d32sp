//#include "..\\Ss7Server\\Ss7server.h"
#include "resource.h"  // main symbols
#include "EnglishEditionLab.h"

typedef BOOL (WINAPI* SS7SERVER_B_V)(void);
typedef LPSTR (WINAPI* SS7SERVER_LPSTR_V)(void);
typedef WORD(WINAPI* SS7SERVER_W_puCppuC)(PUCHAR, PUCHAR*);
typedef PSERVER_INFO(WINAPI* SS7SERVER_pSERVERINFO_V)(void);
typedef PSS7CLIENT(WINAPI* SS7SERVER_pSS7CLIENT_V)(void);
typedef PSS7LINK(WINAPI* SS7SERVER_pSS7LINK_V)(void);
typedef PLINKSET(WINAPI* SS7SERVER_pLINKSET_V)(void);
typedef PDPC(WINAPI* SS7SERVER_pDPC_V)(void);

SS7SERVER_B_V   StartSs7Server;
SS7SERVER_B_V   CloseSs7Server;
SS7SERVER_pSERVERINFO_V GetServerInfo;
SS7SERVER_pSS7CLIENT_V GetClientInfo;
SS7SERVER_pSS7LINK_V GetSs7LinkInfo;
SS7SERVER_pLINKSET_V GetLinkSetInfo;
SS7SERVER_pDPC_V  GetDpcLinkInfo;
SS7SERVER_LPSTR_V  GetSs7ErrMsg;
SS7SERVER_W_puCppuC  GetMsuQueue;
SS7SERVER_B_V   GwSwitch;




HINSTANCE  hDllSs7Server;

BOOL LoadDllSs7Server(LPSTR errmsg)
{
    char szDllFile[] = "Ss7Server.DLL";
    CString cString;

    hDllSs7Server = LoadLibrary(szDllFile);

    if (hDllSs7Server == NULL)
    {
        cString.LoadString(IDS_Fail_StartSS7_1);
        wsprintf(errmsg, cString, szDllFile);
//  wsprintf(errmsg,"启动No.7信令服务器失败: 无法加载信令处理模块\"%s\"!",szDllFile);
        return FALSE;
    }

    StartSs7Server = (SS7SERVER_B_V) GetProcAddress(hDllSs7Server, "StartSs7Server");

    if (StartSs7Server == NULL)
    {
        cString.LoadString(IDS_Fail_StartSS7_2);
        wsprintf(errmsg, cString, szDllFile);
//  wsprintf(errmsg,"启动No.7信令服务器失败: \"StartSs7Server()\" not found! DLL=%s!",szDllFile);
        FreeLibrary(hDllSs7Server);
        return FALSE;
    }

    CloseSs7Server = (SS7SERVER_B_V) GetProcAddress(hDllSs7Server, "CloseSs7Server");

    if (CloseSs7Server == NULL)
    {
        cString.LoadString(IDS_Fail_StartSS7_3);
        wsprintf(errmsg, cString, szDllFile);
//  wsprintf(errmsg,"启动No.7信令服务器失败: \"CloseSs7Server()\" not found! DLL=%s!",szDllFile);
        FreeLibrary(hDllSs7Server);
        return FALSE;
    }

    GetServerInfo = (SS7SERVER_pSERVERINFO_V) GetProcAddress(hDllSs7Server, "GetServerInfo");

    if (GetServerInfo == NULL)
    {
        cString.LoadString(IDS_Fail_StartSS7_4);
        wsprintf(errmsg, cString, szDllFile);
//  wsprintf(errmsg,"启动No.7信令服务器失败: \"GetServerInfo()\" not found! DLL=%s!",szDllFile);
        FreeLibrary(hDllSs7Server);
        return FALSE;
    }


    GetClientInfo = (SS7SERVER_pSS7CLIENT_V) GetProcAddress(hDllSs7Server, "GetClientInfo");

    if (GetClientInfo == NULL)
    {
        cString.LoadString(IDS_Fail_StartSS7_5);
        wsprintf(errmsg, cString, szDllFile);
//  wsprintf(errmsg,"启动No.7信令服务器失败: \"GetClientInfo()\" not found! DLL=%s!",szDllFile);
        FreeLibrary(hDllSs7Server);
        return FALSE;
    }

    GetSs7LinkInfo = (SS7SERVER_pSS7LINK_V) GetProcAddress(hDllSs7Server, "GetSs7LinkInfo");

    if (GetSs7LinkInfo == NULL)
    {
        cString.LoadString(IDS_Fail_StartSS7_6);
        wsprintf(errmsg, cString, szDllFile);
//  wsprintf(errmsg,"启动No.7信令服务器失败: \"GetSs7LinkInfo()\" not found! DLL=%s!",szDllFile);
        FreeLibrary(hDllSs7Server);
        return FALSE;
    }

    GetLinkSetInfo = (SS7SERVER_pLINKSET_V) GetProcAddress(hDllSs7Server, "GetLinkSetInfo");

    if (GetLinkSetInfo == NULL)
    {
        cString.LoadString(IDS_Fail_StartSS7_7);
        wsprintf(errmsg, cString, szDllFile);
//  wsprintf(errmsg,"启动No.7信令服务器失败: \"GetLinkSetInfo()\" not found! DLL=%s!",szDllFile);
        FreeLibrary(hDllSs7Server);
        return FALSE;
    }

    GetDpcLinkInfo = (SS7SERVER_pDPC_V) GetProcAddress(hDllSs7Server, "GetDpcLinkInfo");

    if (GetDpcLinkInfo == NULL)
    {
        cString.LoadString(IDS_Fail_StartSS7_8);
        wsprintf(errmsg, cString, szDllFile);
//  wsprintf(errmsg,"启动No.7信令服务器失败: \"GetDpcLinkInfo()\" not found! DLL=%s!",szDllFile);
        FreeLibrary(hDllSs7Server);
        return FALSE;
    }

    GetSs7ErrMsg = (SS7SERVER_LPSTR_V) GetProcAddress(hDllSs7Server, "GetSs7ErrMsg");

    if (GetSs7ErrMsg == NULL)
    {
        cString.LoadString(IDS_Fail_StartSS7_9);
        wsprintf(errmsg, cString, szDllFile);
//  wsprintf(errmsg,"启动No.7信令服务器失败: \"GetSs7ErrMsg()\" not found! DLL=%s!",szDllFile);
        FreeLibrary(hDllSs7Server);
        return FALSE;
    }

    GetMsuQueue = (SS7SERVER_W_puCppuC) GetProcAddress(hDllSs7Server, "GetMsuQueue");

    if (GetMsuQueue == NULL)
    {
        cString.LoadString(IDS_Fail_StartSS7_10);
        wsprintf(errmsg, cString, szDllFile);
//  wsprintf(errmsg,"启动No.7信令服务器失败: \"GetMsuQueue()\" not found! DLL=%s!",szDllFile);
        FreeLibrary(hDllSs7Server);
        return FALSE;
    }

    GwSwitch = (SS7SERVER_B_V) GetProcAddress(hDllSs7Server, "GwSwitch");

    if (GwSwitch == NULL)
    {
        cString.LoadString(IDS_Fail_StartSS7_11);
        wsprintf(errmsg, cString, szDllFile);
//  wsprintf(errmsg,"启动No.7信令服务器失败: \"GwSwitch()\" not found! DLL=%s!",szDllFile);
        FreeLibrary(hDllSs7Server);
        return FALSE;
    }


    return TRUE;
}



void FreeDllSs7Server()
{
    if (hDllSs7Server != NULL)
    {
        FreeLibrary(hDllSs7Server);
        hDllSs7Server = NULL;
    }
}

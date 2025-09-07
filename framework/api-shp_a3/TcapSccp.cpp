
#ifdef OS_MSWIN
#include <windows.h>
#include <stdio.h>
#endif

#include "pcm.h"
#include "shssm.h"
#include "TcapSccp.h"
#include "mcmmn/Ss7Msu.h"
#include "../ss7/server.impl-ss7server/MsuQueue.h"


#include "Ss7Clnt.h"
#include "shpa3api.h"

extern BOOL Ss7SendMsu(WORD wLen, PVOID pV, int nDpcIndex); // appended by cxg for multi-DPC,2002.04.02
extern int  nMaxDpc;
extern DPCLIST DpcList[MAX_DPC];

//+++start+++ added by cxq for Tcap Sccp 加载, 2006.09.04
extern BOOL SsmApiIsOpen();
extern BOOL ValidateSs7Api(int mtp2api=0);
//+++ end +++ added by cxq for Tcap Sccp 加载, 2006.09.04

HINSTANCE hSccpDll;
HINSTANCE hTcapDll;


LPFSccp_I_IpB SccpSaveReceivedMessage;
LPFSccp_I_pIpB SccpGetReceivedMessage;
LPFSccp_I_pIpB MtpGetSccpMessage;
LPFSccp_I  SccpInit;
LPFSccp_I  SccpConfig;

LPFTcap_I_IpB  UserSendMessageToTcap;
LPFTcap_I_pIpB  UserGetTcapDlgMessage;
LPFTcap_I_pIIIpB UserGetTcapCmpMessage;
LPFTcap_I_pIpB  UserGetLocalMessage;
LPFTcap_pI_IpB  UserGetISMState;
LPFTcap_I   StartTcap;
LPFTcap_V_ppc  TcapGetErrorMsg;

BOOL LoadSccpDll(LPSTR errmsg)
{
#ifdef OS_MSWIN
    hSccpDll = GetModuleHandle("Sccp");

    if (hSccpDll == NULL)
    {
        hSccpDll = LoadLibrary("Sccp");

        if (hSccpDll == NULL)
        {
            wsprintf(errmsg, "Initialization failed while loading Sccp.dll!");
            return FALSE;
        }
    }

#elif defined(OS_UNIX)
    hSccpDll = LoadLibrary("libSccp.so");

    if (hSccpDll == NULL)
    {
        wsprintf(errmsg, "Initialization failed while loading libSccp.so!");
        return FALSE;
    }

#endif

    SccpSaveReceivedMessage = (LPFSccp_I_IpB)GetProcAddress(hSccpDll, "SccpSaveReceivedMessage");

    if (SccpSaveReceivedMessage == NULL)
    {
        wsprintf(errmsg, "Init error: \"SccpSaveReceivedMessage()\" not found! DLL=Sccp.dll!");
        FreeLibrary(hSccpDll);
        hSccpDll = NULL;
        return FALSE;
    }

    SccpGetReceivedMessage = (LPFSccp_I_pIpB)GetProcAddress(hSccpDll, "SccpGetReceivedMessage");

    if (SccpGetReceivedMessage == NULL)
    {
        wsprintf(errmsg, "Init error: \"SccpGetReceivedMessage()\" not found! DLL=Sccp.dll!");
        FreeLibrary(hSccpDll);
        hSccpDll = NULL;
        return FALSE;
    }

    MtpGetSccpMessage = (LPFSccp_I_pIpB)GetProcAddress(hSccpDll, "MtpGetSccpMessage");

    if (MtpGetSccpMessage == NULL)
    {
        wsprintf(errmsg, "Init error: \"MtpGetSccpMessage()\" not found! DLL=Sccp.dll!");
        FreeLibrary(hSccpDll);
        hSccpDll = NULL;
        return FALSE;
    }

    SccpInit = (LPFSccp_I)GetProcAddress(hSccpDll, "SccpInit");

    if (SccpInit == NULL)
    {
        wsprintf(errmsg, "Init error: \"SccpInit()\" not found! DLL=Sccp.dll!");
        FreeLibrary(hSccpDll);
        hSccpDll = NULL;
        return FALSE;
    }

    SccpConfig = (LPFSccp_I)GetProcAddress(hSccpDll, "SccpConfig");

    if (SccpConfig == NULL)
    {
        wsprintf(errmsg, "Init error: \"SccpConfig()\" not found! DLL=Sccp.dll!");
        FreeLibrary(hSccpDll);
        hSccpDll = NULL;
        return FALSE;
    }

    return TRUE;
}

BOOL LoadTcapDll(LPSTR errmsg)
{
#ifdef OS_MSWIN
    hTcapDll = GetModuleHandle("Tcap");

    if (hTcapDll == NULL)
    {
        hTcapDll = LoadLibrary("Tcap");

        if (hTcapDll == NULL)
        {
            wsprintf(errmsg, "Initialization failed while loading Tcap.dll!");
            return FALSE;
        }
    }

#elif defined(OS_UNIX)
    hTcapDll = LoadLibrary("libTcap.so");

    if (hTcapDll == NULL)
    {
        wsprintf(errmsg, "Initialization failed while loading libTcap.so!");
        return FALSE;
    }

#endif

    UserSendMessageToTcap = (LPFTcap_I_IpB)GetProcAddress(hTcapDll, "UserSendMessageToTcap");

    if (UserSendMessageToTcap == NULL)
    {
        wsprintf(errmsg, "Init error: \"UserSendMessageToTcap()\" not found! DLL=Tcap.dll!");
        FreeLibrary(hTcapDll);
        hTcapDll = NULL;
        return FALSE;
    }

    UserGetTcapDlgMessage = (LPFTcap_I_pIpB)GetProcAddress(hTcapDll, "UserGetTcapDlgMessage");

    if (UserGetTcapDlgMessage == NULL)
    {
        wsprintf(errmsg, "Init error: \"UserGetTcapDlgMessage()\" not found! DLL=Tcap.dll!");
        FreeLibrary(hTcapDll);
        hTcapDll = NULL;
        return FALSE;
    }

    UserGetTcapCmpMessage = (LPFTcap_I_pIIIpB)GetProcAddress(hTcapDll, "UserGetTcapCmpMessage");

    if (UserGetTcapCmpMessage == NULL)
    {
        wsprintf(errmsg, "Init error: \"UserGetTcapCmpMessage()\" not found! DLL=Tcap.dll!");
        FreeLibrary(hTcapDll);
        hTcapDll = NULL;
        return FALSE;
    }

    UserGetLocalMessage = (LPFTcap_I_pIpB)GetProcAddress(hTcapDll, "UserGetLocalMessage");

    if (UserGetLocalMessage == NULL)
    {
        wsprintf(errmsg, "Init error: \"UserGetLocalMessage()\" not found! DLL=Tcap.dll!");
        FreeLibrary(hTcapDll);
        hTcapDll = NULL;
        return FALSE;
    }

    UserGetISMState = (LPFTcap_pI_IpB)GetProcAddress(hTcapDll, "UserGetISMState");

    if (UserGetISMState == NULL)
    {
        wsprintf(errmsg, "Init error: \"UserGetISMState()\" not found! DLL=Tcap.dll!");
        FreeLibrary(hTcapDll);
        hTcapDll = NULL;
        return FALSE;
    }

    StartTcap = (LPFTcap_I)GetProcAddress(hTcapDll, "StartTcap");

    if (StartTcap == NULL)
    {
        wsprintf(errmsg, "Init error: \"StartTcap()\" not found! DLL=Tcap.dll!");
        FreeLibrary(hTcapDll);
        hTcapDll = NULL;
        return FALSE;
    }

    TcapGetErrorMsg = (LPFTcap_V_ppc)GetProcAddress(hTcapDll, "TcapGetErrorMsg");

    if (TcapGetErrorMsg == NULL)
    {
        wsprintf(errmsg, "Init error: \"TcapGetErrorMsg()\" not found! DLL=Tcap.dll!");
        FreeLibrary(hTcapDll);
        hTcapDll = NULL;
        return FALSE;
    }

    return TRUE;
}

int WINAPI SsmUserSendMessageToTcap(int nLen, BYTE *pucMsg)//发消息 消息长度， 消息体
{
    UCHAR       pucMsu[MAX_SS7MSUBYTES] = "";//接收从Sccp给Mtp3的消息
    int         nMsuExit = 0;
    WORD        wMsuLength = (WORD)nLen;
    int   nCounts = 0;
    int   nReturnValue = 0;

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateSs7Api()) return -1;

    nReturnValue = UserSendMessageToTcap(wMsuLength, pucMsg);//传入的消息长度

    if (nReturnValue == 1)
        return 0;

    return 1;
}

int WINAPI SsmUserGetTcapDlgMessage(int *pLen, BYTE *pucDlgInd)//长度对话消息体
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateSs7Api()) return -1;

    return UserGetTcapDlgMessage(pLen, pucDlgInd);
}

int WINAPI SsmUserGetTcapCmpMessage(int *pLen, int nCurDlgID, int nMsgStyle, BYTE *pucCmpInd)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateSs7Api()) return -1;

    return UserGetTcapCmpMessage(pLen, nCurDlgID, nMsgStyle, pucCmpInd);
}

int WINAPI SsmUserGetLocalMessage(int *pLen, BYTE *pucMsgInd)//获得L_Cancel 和 L_Reject
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateSs7Api()) return -1;

    return UserGetLocalMessage(pLen, pucMsgInd);
}

BYTE* WINAPI SsmUserGetISMState(int nID, BYTE *pucState)//调用ID状态
{
    if (!SsmApiIsOpen()) return NULL;

    if (!ValidateSs7Api()) return NULL;

    return UserGetISMState(nID, pucState);
}

BOOL WINAPI SsmStartTcap()
{
    if (!SsmApiIsOpen()) return FALSE;

    if (!ValidateSs7Api()) return FALSE;

    return StartTcap();
}

void Sccp8msOntimer()
{
    BOOL  bResult;
    PMSU_HEAD pSs7Head;
    DWORD  dwDpc;
    int   nDpcIndex;
    WORD        wLen;//从Sccp获得的消息长度
    UCHAR       pucMsu[MAX_SS7MSUBYTES] = "";//接收从Sccp给Mtp3的消息
    int         nMsuExit = 0;
    int   nCounts = 0;
    int   nReturnValue = 0;

    while (1)
    {
        nMsuExit = MtpGetSccpMessage((int *) & wLen, pucMsu);//提取Sccp消息

        if (nMsuExit)
        {
            nCounts++;
            pSs7Head = (PMSU_HEAD)(pucMsu + 16);
            // 检查DPC字段是否合法
            dwDpc = (pSs7Head->Dpc.ucMsa << 16) + (pSs7Head->Dpc.ucSsa << 8) + pSs7Head->Dpc.ucSp;

            for (nDpcIndex = 0; nDpcIndex < nMaxDpc; nDpcIndex++)
            {
                if (dwDpc == DpcList[nDpcIndex].dwDpc)
                {
                    break;
                }

                if (nDpcIndex == nMaxDpc - 1)
                {
                    return;
                }
            }

            if (DpcList[nDpcIndex].bQ_C4TAllocated)
            {
                EnterCriticalSection(&csSs7APILock);
                //bResult = Ss7SendMsu(wMsuLength, pucMsuBuf, nDpcIndex);//masked by ouyang for Ss7支持14点码,2003.10.21
                bResult = Ss7SendMsu(wLen - 16, &pucMsu[16], nDpcIndex);//added by ouyang for Ss7支持14点码,2003.10.21
                LeaveCriticalSection(&csSs7APILock);
            }

            if (!bResult)
            {
                return ;
            }
        }
        else
        {
            if (nCounts > 0)
            {
                return ;
            }
            else
            {
                return ;
            }
        }
    }
}

void WINAPI SsmTcapGetErrorMsg(char temp[100][50])
{
    if (!SsmApiIsOpen()) return;

    if (!ValidateSs7Api()) return;

    TcapGetErrorMsg(temp);
}

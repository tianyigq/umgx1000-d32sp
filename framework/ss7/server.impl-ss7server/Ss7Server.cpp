//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：Ss7server.cpp
//摘    要：7号信令服务器端控制模块
//

//*******************************************************************************
//修改记录：
// 1、 增加客户端向服务器消息：CLIENT_SsmReset复位请求
//  标记：by xxb,for SS7 客户端非法退出,通道不可用,2003.04.17
//
// 2.   标记：wangjiang for cPCI 2003.4.23
//  增加对SHD-30/60/120A-CT/CPCI SHT-16B-CT/CPCI卡以及热插拔的支持。
//*******************************************************************************

// Ss7Server.cpp : Defines the entry point for the DLL application.
//
#include "platform/compat.h"

#ifdef  OS_MSWIN
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <time.h>
#endif

#include "Ss7Msu.h"
#include "MsuQueue.h"
#include "TcpIp.h"
#include "syslog.h"
#include "Mtp3.h"
#include "Ss7Server.h"
#include "MmfServer.h"
#include "TcpServer.h"

#ifdef OS_MSWIN
#define  SS7SERVER_CFG_FILE  "\\Ss7Server.ini"
#endif

BOOL bLoadMmfServer = FALSE, bLoadTcpServer = FALSE;

BOOL bMMFServerStarted = FALSE;
BOOL bTCPServerStarted = FALSE;
BOOL bDllTCPIsLoaded = FALSE;
BOOL bDllMMFIsLoaded = FALSE;
BOOL bDllMTP3IsLoaded = FALSE;
BOOL bMsuMonitorQueueOK = FALSE;
DWORD g_dwCount = 0;

extern "C"
{
    BOOL WINAPI StartSs7Server(char* pCfgFileName);
    BOOL WINAPI CloseSs7Server(int nline);
    PSERVER_INFO WINAPI GetServerInfo();
    PSS7CLIENT WINAPI GetClientInfo();
    PLINKSET WINAPI GetLinkSetInfo();
    PSS7LINK WINAPI GetSs7LinkInfo();
    PDPC WINAPI GetDpcLinkInfo();
    LPSTR WINAPI GetSs7ErrMsg();
    WORD WINAPI GetMsuQueue(PUCHAR pucType, PUCHAR pucBuf);
    BOOL WINAPI GwSwitch(void);
}

SERVER_INFO  SInfo;
FIFO_QUEUE  Q_MsgSpy;
SS7CLIENT  Client[MAX_SS7_CLIENT];
SS7LINK   Ss7Link[MAX_SS7LINK];
LINKSET   LinkSet[MAX_LINKSET];  // appended by cxg for multi-DPC,2002.04.02
DPC   DpcList[MAX_DPC];   // appended by cxg for multi-DPC,2002.04.02
DPC   UP_DpcList[MAX_DPC]; // appended by xxb for  peijing stp,2003.09.11

UCHAR           ucSendSNTMsg;
UCHAR  ucConfigMtp3STP = 0;//added by xxb,for ss7可配置为信令转接点,2004.02.11

char  lpCfgFileName[MAX_PATH];
int  nSs7TimerPeriod;

#ifndef MPC8309_LINUX
#define MPC8309_LINUX
#endif


#ifdef OS_UNIX
int  OnSs7TimerRunFlag;
pthread_t   OnSs7TimerThreadId;
pthread_attr_t  OnSs7TimerThreadAttr;
#endif

static int gw1_base_port;
static int gw2_base_port;
static int gw3_base_port;
static int b_use_tcpip = 1;
int b_use_sctp = 0;
static char NetLinkDev[64];
static int bAutoHandleTup = 1;
static int bAutoHandleIsup = 1;
static int bPcmType = 0; //T1:1 ,E1:0

MMRESULT wSs7TimerId = NULL;
char  szErrMsg[2048];

int nSyslogLevel = 0;
//added by ouyang 2002.10.15
UCHAR       MTP3INFO[200];
int         TGW2 = 0;
int         TSync = 0;
unsigned short   usConnectSync = 0;//append by xxb,for 服务器与客户端连接同步,2003.06.24

WORD GetCicPcm(PUCHAR pucBuf);
void ChangeCicPcm(PUCHAR pucBuf, WORD wNewCicPcm);
UCHAR GetCicTs(PUCHAR pucBuf);
BOOL WINAPI CloseSs7Server(int nline);

//+++START+++ appended by cxg for double-gateway
BOOL bTCPGw2Started = FALSE;

BOOL OnSrvrEvnt(WORD wEvent, WORD wLen, PVOID pvMsg);
BOOL OnClntEvnt(UCHAR ucIpId, WORD wEvent, WORD wLen, PVOID pvMsg);
//BOOL GwCheckPauseL4SendMsu();
//BOOL GwCheckMtp3TxBufEmpty();
//BOOL GwCheckMtp3RxBufEmpty();
//BOOL GwCheckPauseSs7Link();
//BOOL GwCheckTestClntRxPathEmpty();
//void SaveGwEvent(UCHAR ucOldGwState, WORD wEvent, UCHAR ucNewGwState);
void QueryTcpipFreeSendItem();
BOOL SndCmdToClnt(UCHAR ucIpId, UCHAR ucCmd, UCHAR ucPara);

//+++END+++ appended by cxg for double-gateway

//added by ouyang 2002.10.15 for double gateway
BOOL OnGW2Evnt(WORD wEvent, WORD wLen, PVOID pvMsg);
VOID  ONGW2Int();
VOID ONGW3Int();
BOOL  CheckServerBufferEmpty();


BOOL  TransformSp14ToSp24(PMSU pSource, PMSU pResult);//added by ouyang for Ss7支持14点码,2003.10.21
BOOL  TransformSp24ToSp14(PMSU pSource, PMSU pResult);//added by ouyang for Ss7支持14点码,2003.10.21

void SendAllMtp2StatusToClient(PSS7CLIENT pC);
void SendMtp2StatusToClient(int nLinkNum, WORD wStatus);

char  szDbgVw[500], szDbgVw0[500];
BOOL  bDVSrvrProc;

/*
void debug_print(int level, char *szlog)
{
	char szTempBuf[256] = {0};
	strncpy(szTempBuf,szlog,255);
	szTempBuf[255] = '\0';
	if(level <= nSyslogLevel)	
		syslog(level, szTempBuf);
}
*/
void debug_print(int level, char *szlog)
{
	//printf("%s\n",szlog);
	char szTempBuf0[256] = {0};
	char szTempBuf1[256] = {0};
	if (strlen(szlog) > 200)
	{
		strncpy(szTempBuf0,szlog,200);
		szTempBuf0[200] = '\0';

		strncpy(szTempBuf1, &szlog[200], 200);
		szTempBuf1[200] = '\0';
		if(level <= nSyslogLevel)	
		{
			syslog(level, szTempBuf0);
			syslog(level, szTempBuf1);
		}
	}
	else
	{
		strncpy(szTempBuf0,szlog,200);
		szTempBuf0[200] = '\0';
		if(level <= nSyslogLevel)	
			syslog(level, szTempBuf0);
	}
}

char* MsgToS(UCHAR ucType, char* s)
{
    switch (ucType)
    {
    case SS7LNK_L2ToL3ChoMSU   : wsprintf(s,"SS7LNK_L2ToL3ChoMSU"); break;
    case SS7LNK_L2ToL3RcvMSU   : wsprintf(s,"SS7LNK_L2ToL3RcvMSU"); break;
    case SS7LNK_L2StatusToL3   : wsprintf(s,"SS7LNK_L2StatusToL3"); break;
    case SS7LNK_L2ErrCodeToL3   : wsprintf(s,"SS7LNK_L2ErrCodeToL3"); break;
    case MTP3_CmdFromL3ToL2    : wsprintf(s,"MTP3_CmdFromL3ToL2"); break;
    case MTP3_MsuFromL3ToL2    : wsprintf(s,"MTP3_MsuFromL3ToL2"); break;
    case CLIENT_MsuFromL4ToL3   : wsprintf(s,"CLIENT_MsuFromL4ToL3"); break;
    case MTP3_L3ToL4Msu     : wsprintf(s,"MTP3_L3ToL4Msu"); break;
    case SS7LNK_LinkReady    : wsprintf(s,"SS7LNK_LinkReady"); break;
    case SERVER_LinkReadyAck   : wsprintf(s,"SERVER_LinkReadyAck "); break;
    case SS7LNK_LinkExit    : wsprintf(s,"SS7LNK_LinkExit"); break;
    case SERVER_LinkLogoutAck   : wsprintf(s,"SERVER_LinkLogoutAck"); break;
    case SERVER_MTP3OK     : wsprintf(s,"SERVER_MTP3OK"); break;
    case SERVER_MTP3Unusuable   : wsprintf(s,"SERVER_MTP3Unusuable"); break;
    case CLIENT_SsmReady    : wsprintf(s,"CLIENT_SsmReady"); break;
    case SERVER_SsmReadyAck    : wsprintf(s,"SERVER_SsmReadyAck"); break;
    case CLIENT_SsmExit     : wsprintf(s,"CLIENT_SsmExit"); break;
    case SERVER_SsmExitAck    : wsprintf(s,"SERVER_SsmExitAck"); break;
    case SS7LNK_EnableMtp3SendL2Msu  : wsprintf(s,"SS7LNK_EnableMtp3SendL2Msu"); break;
    case SS7LNK_DisableMtp3SendL2Msu : wsprintf(s,"SS7LNK_DisableMtp3SendL2Msu"); break;
    case SERVER_DisableL4SendMsu  : wsprintf(s,"SERVER_DisableL4SendMsu"); break;
    case SERVER_EnableL4SendMsu   : wsprintf(s,"SERVER_EnableL4SendMsu"); break;
    case SERVER_DisableL2SendMsu  : wsprintf(s,"SERVER_DisableL2SendMsu"); break;
    case SERVER_EnableL2SendMsu   : wsprintf(s,"SERVER_EnableL2SendMsu"); break;
    case SERVER_DisableClientTcpipSend : wsprintf(s,"SERVER_DisableClientTcpipSend"); break;
    case SERVER_EnableClientTcpipSend : wsprintf(s,"SERVER_EnableClientTcpipSend "); break;
    case SS7LNK_Ss7LinkSync    : wsprintf(s,"SS7LNK_Ss7LinkSync"); break;
    case SYSCMD_FILLMSU     : wsprintf(s,"SYSCMD_FILLMSU"); break;
    case ERROR_RcvInvalidTupCic   : wsprintf(s,"ERROR_RcvInvalidTupCic"); break;
    case ERROR_UndefinedClientCic  : wsprintf(s,"ERROR_UndefinedClientCic"); break;
    case GW_ServerState     : wsprintf(s,"GW_ServerState"); break;
    case GW_QuerySwitch     : wsprintf(s,"GW_QuerySwitch"); break;
    case GW_Switch      : wsprintf(s,"GW_Switch"); break;
    case GW_EmrgSwitch     : wsprintf(s,"GW_EmrgSwitch"); break;
    case GW_SwitchAck     : wsprintf(s,"GW_SwitchAck"); break;
    case GW_QuerySwitchAck    : wsprintf(s,"GW_QuerySwitchAck"); break;
    case GW_NULL      : wsprintf(s,"GW_NULL"); break;
    case GW_PauseSs7Link    : wsprintf(s,"GW_PauseSs7Link"); break;
    case GW_PauseL4SendMsu    : wsprintf(s,"GW_PauseL4SendMsu"); break;
    case GW_PauseL4SendMsuAck   : wsprintf(s,"GW_PauseL4SendMsuAck"); break;
    case GW_TestClntRxPathEmpty   : wsprintf(s,"GW_TestClntRxPathEmpty"); break;
    case GW_TestClntRxPathEmptyAck  : wsprintf(s,"GW_TestClntRxPathEmptyAck"); break;
    case SERVER_Close     : wsprintf(s,"SERVER_Close"); break;
    case SERVER_CloseAck    : wsprintf(s,"SERVER_CloseAck"); break;
    case SERVER_DpcOpc     : wsprintf(s,"SERVER_DpcOpc"); break;
    case SERVER_TUPCicPcmNo    : wsprintf(s,"SERVER_TUPCicPcmNo"); break;
    case CLIENT_TUPCicPcmNoAckError  : wsprintf(s,"CLIENT_TUPCicPcmNoAckError"); break;
    case MNTR_RcvMsgOnUndefinedLink  : wsprintf(s,"MNTR_RcvMsgOnUndefinedLink"); break;
    case MNTR_LinkStatusChange   : wsprintf(s,"MNTR_LinkStatusChange"); break;
//added by ouyang 2002.10.15 for double gateway
    case GW_MTP3Info     :   wsprintf(s,"GW_MTP3Info"); break;
    case GW_MTP3InfoAck     :   wsprintf(s,"GW_MTP3InfoAck"); break;
    case GW_SetMasterError    :   wsprintf(s,"GW_SetMasterError"); break;
    case GW_SetSlave     :   wsprintf(s,"GW_SetSlave"); break;
    case GW_Sync      :   wsprintf(s,"GW_Sync"); break;
    case GW_SetSlaveAck     :   wsprintf(s,"GW_SetSlaveAck"); break;
    case GW_SetSlaveFail    :   wsprintf(s,"GW_SetSlaveFail"); break;
    case GW_SetSlaveOK     :   wsprintf(s,"GW_SetSlaveOK"); break;
    case GW_SwitchSuccess    :   wsprintf(s,"GW_SwitchSuccess"); break;
    case GW_Master      :   wsprintf(s,"GW_Master"); break;
    case GW_Slave      :   wsprintf(s,"GW_Slave"); break;

    case SERVER_ISUPCicPcmNo   : wsprintf(s,"SERVER_ISUPCicPcmNo"); break;
    default:

        wsprintf(s, "???=%u", ucType);
        break;
    }

    return s;
}


char* EvtToS(UCHAR ucType, char* s)
{
    switch (ucType)
    {
    case SOCKET_CONNECTED    : wsprintf(s,"SOCKET_CONNECTED");    break;
    case SOCKET_DISCONNECTED   : wsprintf(s,"SOCKET_DISCONNECTED");   break;
    case SOCKET_RCVMSG     : wsprintf(s,"SOCKET_RCVMSG");    break;
    case E_TIMER      : wsprintf(s,"E_TIMER");      break;
    case E_APP_SwitchCmd    : wsprintf(s,"E_APP_SwitchCmd");    break;
    case E_APP_ServerClose    : wsprintf(s,"E_APP_ServerClose");   break;

    case E_GW_PauseL4SendMsu   : wsprintf(s,"E_GW_PauseL4SendMsu");   break;
    case E_GW_TestClntRxPathEmpty  : wsprintf(s,"E_GW_TestClntRxPathEmpty");  break;
    case E_GW_PauseSs7Link    : wsprintf(s,"E_GW_PauseSs7Link");   break;
    case E_GW_Switch     : wsprintf(s,"E_GW_Switch");     break;
    case E_GW_EmrgSwitch    : wsprintf(s,"E_GW_EmrgSwitch");    break;

    default        : wsprintf(s,"???=%u", ucType);    break;
    }

    return s;
}

char* SSToS(UCHAR ucType, char* s)
{
    switch (ucType)
    {
    case SS_WAITACK_QuerySwitch   : wsprintf(s,"SS_WAITACK_QuerySwitch");   break;
    case SS_WAIT_PauseL4SendMsu   : wsprintf(s,"SS_WAIT_PauseL4SendMsu");   break;
    case SS_WAIT_Mtp3TxBufEmpty   : wsprintf(s,"SS_WAIT_Mtp3TxBufEmpty");   break;
    case SS_WAIT_PauseLink    : wsprintf(s,"SS_WAIT_PauseLink");    break;
    case SS_WAIT_Mtp3RxBufEmpty   : wsprintf(s,"SS_WAIT_Mtp3RxBufEmpty");   break;
    case SS_WAIT_ClntRxPathEmpty  : wsprintf(s,"SS_WAIT_ClntRxPathEmpty");   break;
    case SS_WAIT_CloseServerAck   : wsprintf(s,"SS_WAIT_CloseServerAck");   break;

    default        : wsprintf(s,"???=%u", ucType);     break;
    }

    return s;
}

char* SCToS(UCHAR ucType, char* s)
{
    switch (ucType)
    {
    case SC_DISCONNECTED    : wsprintf(s,"SC_DISCONNECTED");     break;
    case SC_CONNECTED     : wsprintf(s,"SC_CONNECTED");      break;
    case SC_ACTIVE      : wsprintf(s,"SC_ACTIVE");      break;
    case SC_WAIT_PauseL4SendMsuAck  : wsprintf(s,"SC_WAIT_PauseL4SendMsuAck");  break;
    case SC_WAIT_TestClntRxPathEmptyAck : wsprintf(s,"SC_WAIT_TestClntRxPathEmptyAck"); break;
    case SC_WAIT_PauseSs7LinkAck  : wsprintf(s,"SC_WAIT_PauseSs7LinkAck");   break;
    case SC_WAIT_SwitchAck    : wsprintf(s,"SC_WAIT_SwitchAck");    break;

    default        : wsprintf(s,"???=%u", ucType);     break;
    }

    return s;
}

void MakeRawMsuStr(WORD wLength, PUCHAR pMsuBuf, LPSTR lpStr)
{
    char t[9];
    WORD w;

    for (w = 0; w < wLength; w++)
    {
        wsprintf(t, " %02x", pMsuBuf[w]);
        strcat(lpStr, t);
    }
}



void DVClntEvnt(UCHAR ucIpId, WORD wEvent, UCHAR ucOldClientState, UCHAR ucNewClientState, BOOL bNoErrorFlag)
{
    if (bNoErrorFlag)
    {
        wsprintf(szDbgVw, "<Ss7S@OnClntEvnt> rcv \"%s\" from C@%hu",
                 EvtToS((UCHAR)wEvent, szDbgVw0),
                 ucIpId);
    }
    else
    {
        wsprintf(szDbgVw, "<Ss7S@OnClntEvnt> ERROR: rcv \"%s\" from C@%hu",
                 EvtToS((UCHAR)wEvent, szDbgVw0),
                 ucIpId);
    }

    if (ucNewClientState != 0xff)
    {
        strcat(szDbgVw, ":  ");
        SCToS(ucOldClientState, szDbgVw0);
        strcat(szDbgVw, szDbgVw0);
        strcat(szDbgVw, "==>");
        SCToS(ucNewClientState, szDbgVw0);
        strcat(szDbgVw, szDbgVw0);
    }

	if(bNoErrorFlag)
	{
		debug_print(LOG_INFO,szDbgVw);
	}
	else
	{
		debug_print(LOG_ERR,szDbgVw);
	}
//    OutputDebugString(szDbgVw);
}

void DVClntRcvMsg(UCHAR ucIpId, UCHAR ucMsgType, UCHAR ucOldClientState, UCHAR ucNewClientState, BOOL bNoErrorFlag)
{
    if (bNoErrorFlag)
        wsprintf(szDbgVw, "<Ss7S@OnClntEvnt>: rcv \"%s\" from C@%d  ", MsgToS(ucMsgType, szDbgVw0), ucIpId);
    else
        wsprintf(szDbgVw, "<Ss7S@OnClntEvnt> ERROR: rcv \"%s\" from C@%d  ", MsgToS(ucMsgType, szDbgVw0), ucIpId);

    if (ucNewClientState != 0xff)
    {
        SCToS(ucOldClientState, szDbgVw0);
        strcat(szDbgVw, szDbgVw0);
        strcat(szDbgVw, "==>");
        SCToS(ucNewClientState, szDbgVw0);
        strcat(szDbgVw, szDbgVw0);
    }

	if(bNoErrorFlag)
	{
		debug_print(LOG_INFO,szDbgVw);
	}
	else
	{
		debug_print(LOG_ERR,szDbgVw);
	}

//    OutputDebugString(szDbgVw);
}

void DVClntStateTrans(UCHAR ucIpId, UCHAR ucOldClientState, UCHAR ucNewClientState)
{
    wsprintf(szDbgVw, "<Ss7S@OnClntEvnt> . . . . . . on C@%hu: ", ucIpId);
    SCToS(ucOldClientState, szDbgVw0);
    strcat(szDbgVw, szDbgVw0);

    strcat(szDbgVw, "==>");

    SCToS(ucNewClientState, szDbgVw0);
    strcat(szDbgVw, szDbgVw0);

	debug_print(LOG_INFO,szDbgVw);
//    OutputDebugString(szDbgVw);
}




#ifdef OS_MSWIN
BOOL WINAPI DllMain(HANDLE hModule, DWORD dwReason, LPVOID lpReserved)
{
    switch (dwReason)
    {
    case DLL_PROCESS_ATTACH:

    case DLL_THREAD_ATTACH:
        break;

    case DLL_THREAD_DETACH:
        break;

    case DLL_PROCESS_DETACH:
        break;

    default:
        break;
    }

    return true;
}

#endif
BOOL GetSs7SrvrCfgFileName()
{
    HANDLE h;
#ifdef OS_MSWIN
//+++BEGIN+++ added by xxb,for 程序自动启动找不到配置文件,2004.09.17
    GetModuleFileName(NULL, lpCfgFileName, _MAX_PATH);
    char *p = &lpCfgFileName[strlen(lpCfgFileName)-1];

    while (*p != '\\') p--;

    if (p) *p = '\0';

//+++END+++ added by xxb,for 程序自动启动找不到配置文件,2004.09.17
// masked by xxb,for 程序自动启动找不到配置文件,2004.09.17
// GetCurrentDirectory(MAX_PATH,lpCfgFileName);

    lstrcat(lpCfgFileName, SS7SERVER_CFG_FILE);

    h = CreateFile(lpCfgFileName, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);

    //if(h == NULL) //masked by xxb,2002.8.5
    if (h == INVALID_HANDLE_VALUE)//appended by xxb,2002.8.5
    {
        GetWindowsDirectory(lpCfgFileName, MAX_PATH);
        lstrcat(lpCfgFileName, SS7SERVER_CFG_FILE);
        h = CreateFile(lpCfgFileName, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
        //if(h == NULL) //masked by xxb,2002.8.5

        if (h == INVALID_HANDLE_VALUE) //appended by xxb,2002.8.5
        {
            wsprintf(szErrMsg, "Can not find configuration file%s", SS7SERVER_CFG_FILE);
            return FALSE;
        }
    }

#elif defined(OS_UNIX)
    h = CreateFile(lpCfgFileName, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);

    if (h == INVALID_HANDLE_VALUE)
    {
        wsprintf(szErrMsg, "Can not find configuration file \"%s\"", lpCfgFileName);
		debug_print(LOG_ERR,szErrMsg);
        return FALSE;
    }

#endif
    CloseHandle(h);

    return TRUE;
}


BOOL ReadSs7SystemConfig(LPSTR lpfnCfg)
{
    char strRead[50], lpKey[50], szErrReason[100];
    LPCTSTR lpSec;
    DWORD dwA, dwB, dwC, dwD, dwE,dwPort;
    int d1, d2, d3; //added by xxb, for opc不能置为255.255.255,2005.08.04
	int i;

    lpSec = "Ss7SystemConfig";

    wsprintf(szErrMsg, "Error reading CFG-file: %s [%s] ", lpfnCfg, lpSec);

    // 从配置文件中读取"SpCodeLen="配置项
    SInfo.nSpCodeLen = (int) GetPrivateProfileInt(lpSec, "SpCodeLen", 24, lpfnCfg);

	SInfo.bAutoGetDPCOPC = (int) GetPrivateProfileInt(lpSec, "AutoGetDPCOPC", 0, lpfnCfg);

    // 从配置文件中读取"OPC=" 配置项
    strcpy(lpKey, "OPC");

    //+++begin+++ masked by xxb, for opc不能置为255.255.255,2005.08.04
    /* GetPrivateProfileString(lpSec, lpKey, "255.255.255", strRead,50,lpfnCfg);
     sscanf(strRead,"%d.%d.%d",&dwA,&dwB,&dwC);
     if(dwA==255 && dwB==255 && dwC==255)*/
    //+++end+++ masked by xxb, for opc不能置为255.255.255,2005.08.04

    //+++begin+++ added by xxb, for opc不能置为255.255.255,2005.08.04
    GetPrivateProfileString(lpSec, lpKey, "", strRead, sizeof(strRead) - 1, lpfnCfg);
    d1 = d2 = d3 = -1;
    sscanf(strRead, "%d.%d.%d", &d1, &d2, &d3);

    if (d1 == -1 && d2 == -1 && d3 == -1)
        //+++end+++ added by xxb, for opc不能置为255.255.255,2005.08.04
    {
        wsprintf(szErrReason, "\"%s=\" must be specified!", lpKey);

        strcat(szErrMsg, szErrReason);
		debug_print(LOG_ERR,szErrMsg);
        return FALSE;
    }

    //+++begin+++ added by xxb, for opc不能置为255.255.255,2005.08.04
    if ((SInfo.nSpCodeLen == 24 && (d1 > 255 || d1 < 0 || d2 > 255 || d2 < 0 || d3 > 255 || d3 < 0)) //8.8.8
            || (SInfo.nSpCodeLen == 14 && (d1 > 7 || d1 < 0 || d2 > 255 || d2 < 0 || d3 > 7 || d3 < 0)) //3.8.3 // modified by yushu for 061116-BUG-Mpathix Inc-采用SHD-120A-CT_PCI_SS7,配置14位点码时OPC配置出现错误,2006-11-17
       )
    {
        wsprintf(szErrReason, "specified \"%s=%s\" error! please checked!", lpKey, strRead);

        strcat(szErrMsg, szErrReason);
		debug_print(LOG_ERR,szErrMsg);
        return FALSE;
    }//+++end+++ added by xxb, for opc不能置为255.255.255,2005.08.04

    // SInfo.Opc.ucMsa = (UCHAR)dwA;//masked by xxb, for opc不能置为255.255.255,2005.08.04
    // SInfo.Opc.ucSp  = (UCHAR)dwC;//masked by xxb, for opc不能置为255.255.255,2005.08.04
    // SInfo.Opc.ucSsa = (UCHAR)dwB;//masked by xxb, for opc不能置为255.255.255,2005.08.04
    SInfo.Opc.ucMsa = (UCHAR)d1;//added by xxb, for opc不能置为255.255.255,2005.08.04


    //++Start++masked by mengjin for OPC读取错误，2005.8.11
    // SInfo.Opc.ucSp  = (UCHAR)d2;//added by xxb, for opc不能置为255.255.255,2005.08.04
    // SInfo.Opc.ucSsa = (UCHAR)d3;//added by xxb, for opc不能置为255.255.255,2005.08.04
    //++Start++masked by mengjin for OPC读取错误，2005.8.11

    //++Start++added by mengjin for OPC读取错误，2005.8.11
    SInfo.Opc.ucSsa  = (UCHAR)d2;//added by xxb, for opc不能置为255.255.255,2005.08.04

    SInfo.Opc.ucSp = (UCHAR)d3;//added by xxb, for opc不能置为255.255.255,2005.08.04

    //++Start++added by mengjin for OPC读取错误，2005.8.11
#ifndef CONVERTHIGHLOW
    SInfo.dwOpc = (SInfo.Opc.ucMsa << 16) + (SInfo.Opc.ucSsa << 8) + SInfo.Opc.ucSp;
#else
	SInfo.dwOpc = (SInfo.Opc.ucMsa << 8) + (SInfo.Opc.ucSsa << 16) + (SInfo.Opc.ucSp << 24);
#endif
    // 从配置文件中读取"ServerIP="配置项
    strcpy(lpKey, "ServerIP");

    GetPrivateProfileString(lpSec, lpKey, "127.0.0.1:5150", strRead, sizeof(strRead) - 1, lpfnCfg);

    dwPort = 5150;
    dwE =0; //default = 0;
    //sscanf(strRead, "%d.%d.%d.%d:%d", &dwA, &dwB, &dwC, &dwD, &dwPort);
	sscanf(strRead, "%d.%d.%d.%d-%d:%d", &dwA, &dwB, &dwC, &dwD,&dwE, &dwPort);//add by wang_hui 2011/07/11
#ifdef OS_UNIX
	    fprintf(stderr, "ServerIP:%d.%d.%d.%d:%d\n", dwA, dwB, dwC, dwD, dwPort);
#endif
    
    SInfo.Ip.field.dwA = dwA;

    SInfo.Ip.field.dwB = dwB;

    SInfo.Ip.field.dwC = dwC;

    SInfo.Ip.field.dwD = dwD;

    gw1_base_port = dwPort;

	SInfo.Ip.field.dwE = dwE;

    if (SInfo.Ip.dwIp == 0L)
    {
        wsprintf(szErrReason, "\"%s=\" must be specified!", lpKey);

        strcat(szErrMsg, szErrReason);
		debug_print(LOG_ERR,szErrMsg);
        return FALSE;
    }

    // 从配置文件中读取"SecondServerIP="配置项
    strcpy(lpKey, "SecondServerIP");

    GetPrivateProfileString(lpSec, lpKey, "0.0.0.0:5150", strRead, sizeof(strRead) - 1, lpfnCfg);

    dwPort = 5150;

    sscanf(strRead, "%d.%d.%d.%d:%d", &dwA, &dwB, &dwC, &dwD, &dwPort);
#ifdef OS_UNIX
	    fprintf(stderr, "SecondServerIP:%d.%d.%d.%d:%d\n", dwA, dwB, dwC, dwD, dwPort);
#endif

    SInfo.SlaveIp.field.dwA = dwA;

    SInfo.SlaveIp.field.dwB = dwB;

    SInfo.SlaveIp.field.dwC = dwC;

    SInfo.SlaveIp.field.dwD = dwD;

    gw2_base_port = dwPort;


    if (SInfo.SlaveIp.dwIp == 0L) SInfo.bDblGtwy = FALSE;
    else                         SInfo.bDblGtwy = TRUE;

	/////////////////////////////////////////////////////////////////////////////////////////////////////
	//read smg3064 link config
	// 从配置文件中读取"EnableLink="配置项
	SInfo.bEnableLink = (int)GetPrivateProfileInt(lpSec, "EnableLink", FALSE, lpfnCfg);
	SInfo.bPeerMTP3OK = FALSE;

	// 从配置文件中读取"SelfIP="配置项
	strcpy(lpKey, "IPself");

	GetPrivateProfileString(lpSec, lpKey, "0.0.0.0:5154", strRead, sizeof(strRead)-1, lpfnCfg);

	dwPort = 5154;

	sscanf(strRead, "%d.%d.%d.%d:%d", &dwA, &dwB, &dwC, &dwD, &dwPort);
#ifdef OS_UNIX
	fprintf(stderr, "IPself:%d.%d.%d.%d:%d\n", dwA, dwB, dwC, dwD, dwPort);
#endif

	SInfo.IpSelf.field.dwA = dwA;

	SInfo.IpSelf.field.dwB = dwB;

	SInfo.IpSelf.field.dwC = dwC;

	SInfo.IpSelf.field.dwD = dwD;

	gw3_base_port = dwPort;

	// 从配置文件中读取"MaxRemote="配置项
	SInfo.nMaxRemote = (int)GetPrivateProfileInt(lpSec, "MaxRemote", 0, lpfnCfg);

	if (SInfo.nMaxRemote > 0)
	{
		for (i = 0; i < SInfo.nMaxRemote; i++)
		{
			// 从配置文件中读取"IPRemote[x]="配置项
			sprintf(lpKey, "IPRemote[%d]",i);

			GetPrivateProfileString(lpSec, lpKey, "0.0.0.0", strRead, sizeof(strRead)-1, lpfnCfg);

			sscanf(strRead, "%d.%d.%d.%d:%d", &dwA, &dwB, &dwC, &dwD);
#ifdef OS_UNIX
			fprintf(stderr, "IPRemote:%d.%d.%d.%d\n", dwA, dwB, dwC, dwD);
#endif
			SInfo.IpRemote[i].field.dwA = dwA;

			SInfo.IpRemote[i].field.dwB = dwB;

			SInfo.IpRemote[i].field.dwC = dwC;

			SInfo.IpRemote[i].field.dwD = dwD;
		}
		//++start++ add by fangbo for DS-53994, 2017-05-15
		int n = 0;
		for (n = 0; n < 2; n++)
		{
			sprintf(lpKey, "CicPcmStart[%d]",n);
			SInfo.wCicPcmStart[n] = (int)GetPrivateProfileInt(lpSec, lpKey, 0, lpfnCfg);
			sprintf(lpKey, "CicPcmEnd[%d]",n);
			SInfo.wCicPcmEnd[n] = (int)GetPrivateProfileInt(lpSec, lpKey, 0, lpfnCfg);
		}
		//++end++ add by fangbo for DS-53994, 2017-05-15
	}


#ifdef OS_UNIX
    strcpy(lpKey, "NetLinkDev");

    GetPrivateProfileString(lpSec, lpKey, "eth256", strRead, sizeof(strRead) - 1, lpfnCfg);

    sscanf(strRead, "eth%d", &d1);

    sprintf(NetLinkDev, "eth%d", d1);

	/*++start++ add by fangbo for DS-55104, 2017-07-13 */
	LPCTSTR ss7Key = "SS7";
	LPCTSTR confile = "/usr/local/apache/htdocs/Config/ShConfig.ini";
	int mmfss7mes = (BOOL) GetPrivateProfileInt(ss7Key, "MmfMessage", 0, confile);
	if (0 == mmfss7mes)   //未开启
	{
    	b_use_tcpip = (BOOL) GetPrivateProfileInt(lpSec, "UseTcpIp", 1, lpfnCfg);
    	b_use_sctp = (BOOL) GetPrivateProfileInt(lpSec, "UseSctp", 0, lpfnCfg);		
	}
	else if (1 == mmfss7mes)    //开启
	{
		b_use_tcpip = 0;
    	b_use_sctp = 0;
	}
	/*++end++ add by fangbo for DS-55104, 2017-07-13 */

    if (b_use_tcpip)
    {
        bLoadMmfServer = FALSE;
        bLoadTcpServer = TRUE;
    }
    else
    {
        bLoadMmfServer = TRUE;
        bLoadTcpServer = FALSE;

    }

    bAutoHandleTup = (BOOL) GetPrivateProfileInt(lpSec, "AutoHandleTup", 0, lpfnCfg);

    bAutoHandleIsup = (BOOL) GetPrivateProfileInt(lpSec, "AutoHandleIsup", 0, lpfnCfg);
    bPcmType = (BOOL) GetPrivateProfileInt(lpSec, "PcmType", 0, lpfnCfg);
#endif
    bDVSrvrProc = (BOOL) GetPrivateProfileInt(lpSec, "EnableDebugViewSs7Server", 0, lpfnCfg);


    // 从配置文件中读取"HandlerTimer="配置项
    nSs7TimerPeriod = (int) GetPrivateProfileInt(lpSec, "HandlerTimer", 8, lpfnCfg);

    // 从配置文件中读取"EnableAutoSetSPC="配置项

    //added by ouyang for 周期性发smlt消息,2003.8.6
    ucSendSNTMsg = (UCHAR) GetPrivateProfileInt(lpSec, "SendSNT", 0, lpfnCfg);

    //added by xxb,for ss7可配置为信令转接点,2004.02.11
    ucConfigMtp3STP = (UCHAR) GetPrivateProfileInt(lpSec, "ConfigMtp3AsSTP", 0, lpfnCfg);

    //+++BEGIN+++ added by xxb, for Ss7子业务字段可配置,2005.02.28
    SInfo.ucSubService = 0x8;
    SInfo.ucSubService = (UCHAR) GetPrivateProfileInt(lpSec, "SubServicefield", 0x8, lpfnCfg);
    //+++END+++ added by xxb, for Ss7子业务字段可配置,2005.02.28

    SInfo.bConfigSTP = 0;

    wsprintf(szErrMsg, "");
    return TRUE;
}


BOOL ReadSs7ClientInfo(LPSTR lpfnCfg)
{
    UCHAR  u, k;
    char  strRead[50], lpKey[50], szErrReason[100];
    LPCTSTR  lpSec;
    DWORD  dwA, dwB, dwC, dwD, dwPort;

    PSS7CLIENT pC;

    lpSec = "Ss7ClientInfo";

    wsprintf(szErrMsg, "Error reading CFG-file: %s [%s] ", lpfnCfg, lpSec);

    // 从配置文件中读取"MaxSs7Client="配置项

    strcpy(lpKey, "MaxSs7Client");
    SInfo.ucMaxClient = (UCHAR) GetPrivateProfileInt(lpSec, lpKey, 1, lpfnCfg);

    if (SInfo.ucMaxClient > MAX_SS7_CLIENT)
    {
        wsprintf(szErrReason, " parameter %s out of range: 1-%d", lpKey, MAX_SS7_CLIENT);

        strcat(szErrMsg, szErrReason);
		debug_print(LOG_ERR,szErrMsg);
        CloseSs7Server(__LINE__);
        return FALSE;
    }

    // 从配置文件中读取"IP[]="配置项
    for (u = 0; u < SInfo.ucMaxClient; u++)
    {
	    int match_item;
        pC = &Client[u];

        dwPort=0;
        wsprintf(lpKey, "IP[%d]", u);
        GetPrivateProfileString(lpSec, lpKey, "0.0.0.0-0", strRead, sizeof(strRead) - 1, lpfnCfg);
        match_item = sscanf(strRead, "%d.%d.%d.%d-%d", &dwA, &dwB, &dwC, &dwD, &dwPort);
	if (match_item < 5) dwPort = 0;

        pC->Ip.field.dwA = dwA;
        pC->Ip.field.dwB = dwB;
        pC->Ip.field.dwC = dwC;
        pC->Ip.field.dwD = dwD;
        pC->Port = dwPort;

#ifdef OS_UNIX
		    	fprintf(stderr, "IP[%d]:%d.%d.%d.%d-%d\n", u, dwA, dwB, dwC, dwD, dwPort);
#endif
        if (pC->Ip.dwIp == 0L)
        {
            wsprintf(szErrReason, "\"%s\" must be specified!", lpKey);

            strcat(szErrMsg, szErrReason);
			debug_print(LOG_ERR,szErrMsg);
            CloseSs7Server(__LINE__);
            return FALSE;
        }
		
		for (k = 0; k < u; k++)
        {
            if (Client[k].Ip.dwIp == pC->Ip.dwIp && Client[k].Port == pC->Port)
            {
                wsprintf(szErrReason, "%s redefinition, please check key %s!!", strRead, lpKey);

                strcat(szErrMsg, szErrReason);
				debug_print(LOG_ERR,szErrMsg);
                CloseSs7Server(__LINE__);
                return FALSE;
    }
        }
    }

    wsprintf(szErrMsg, "");


    // 初始化Client数据结构

    for (u = 0; u < SInfo.ucMaxClient; u++)
    {
        pC = &Client[u];

#ifdef OS_MSWIN

        if (pC->Ip.dwIp == SInfo.Ip.dwIp)
        {
            pC->bUseMMF = TRUE;
            bLoadMmfServer = TRUE;
        }
        else
        {
            pC->bUseMMF = FALSE;
            bLoadTcpServer = TRUE;
        }

#elif defined(OS_UNIX)

        pC->bUseMMF = bLoadTcpServer ? FALSE : TRUE;

#endif

        pC->ucIpId  = u;
		

        pC->bActive = FALSE;

        pC->ucState = SC_DISCONNECTED;

        pC->ucSendMsgType = GW_NULL;

        pC->bEnTcpipClientSend = TRUE;

        pC->ucSendServerCloseFlag = FLAG_DONE;

        pC->ucGWState = NoSwitch;

        // 初始化队列Q_S4SysCmd
        wsprintf(strRead, "Q_S4SysCmd[%hu]", u);

        pC->bSysCmdQueueOK = FIFOInit(&pC->Q_S4SysCmd, 600, 600 * 6, 20 + 2, strRead);

        if (!pC->bSysCmdQueueOK)
        {
            CloseSs7Server(__LINE__);
            strcpy(szErrMsg, "SS7-SERVER Init error: can not allocate memory for SSM command-queue!");
			debug_print(LOG_ERR,szErrMsg);
            return FALSE;
        }

    }

    return TRUE;
}

void Sort(int *array,int nCount)
{
	int i,j,tmp;
	for(i=0; i<nCount; i++)
	{
		for(j=i+1; j<nCount; j++)
		{
			if(array[i] > array[j])
			{
				tmp = array[i];
				array[i] = array[j];
				array[j] = tmp;
			}
		}
	}
	
	return;
}

BOOL ReadSs7LinkInfo(LPSTR lpfnCfg)
{
    int   nIpId, nLocalPcmNo;
    int   n,i;
    char  strRead[50], lpKey[50], szErrReason[100];
	char		strRead2[50];
    LPCTSTR  lpSec;
    PSS7LINK pL;
	int arrLinkNo[MAX_SS7_CLIENT][255];
	int nCount[MAX_SS7_CLIENT];

    //+++BEGIN+++ appended by xxb,for BUG: NO check Ss7PcmLink redefinition,2003.06.25
    UCHAR  k;
    PSS7LINK pSL;
    //+++END+++ appended by xxb,for BUG: NO check Ss7PcmLink redefinition,2003.06.25

    lpSec = "Ss7PcmLinkInfo";

    wsprintf(szErrMsg, "Error reading CFG-file: %s [%s] ", lpfnCfg, lpSec);


    // 从配置文件中读取“MaxSs7Pcm=”配置项
    strcpy(lpKey, "MaxSs7Pcm");
    SInfo.nMaxSs7Link = (UCHAR) GetPrivateProfileInt(lpSec, lpKey, -1, lpfnCfg);

    if (SInfo.nMaxSs7Link == -1)
    {
        wsprintf(szErrReason, "%s= parameter %s must be specified!", lpKey, lpKey);

        strcat(szErrMsg, szErrReason);
		debug_print(LOG_ERR,szErrMsg);
        CloseSs7Server(__LINE__);
        return FALSE;
    }
    else if (SInfo.nMaxSs7Link > MAX_SS7LINK || SInfo.nMaxSs7Link == 0)
    {
        wsprintf(szErrReason, "%s=%d parameter %s out of range: 1-%d!", lpKey, SInfo.nMaxSs7Link, lpKey, MAX_SS7LINK);

        strcat(szErrMsg, szErrReason);
		debug_print(LOG_ERR,szErrMsg);
        CloseSs7Server(__LINE__);
        return FALSE;
    }

    // 从配置文件中读取“Ss7PcmLink[]=”配置项，并初始化Ss7Link结构
    memset(arrLinkNo,0,sizeof(int)*MAX_SS7_CLIENT*255);
	memset(nCount,0,sizeof(int)*MAX_SS7_CLIENT);
	for(n=0; n<SInfo.nMaxSs7Link; n++)
	{
		wsprintf(lpKey, "Ss7PcmLink[%d]", n);
        GetPrivateProfileString(lpSec, lpKey, "IP[255],LocalPCM[255]", strRead, sizeof(strRead) - 1, lpfnCfg);
        sscanf(strRead, "IP[%d],LocalPCM[%d]", &nIpId, &nLocalPcmNo);
		arrLinkNo[nIpId][nCount[nIpId]] = nLocalPcmNo;
		nCount[nIpId]++;
	}
	for(i=0; i<SInfo.ucMaxClient; i++)
	{//排序
		Sort(arrLinkNo[i],nCount[i]);
	}
    for (n = 0; n < SInfo.nMaxSs7Link; n++)
    {
        pL = &Ss7Link[n];

        wsprintf(lpKey, "Ss7PcmLink[%d]", n);
        GetPrivateProfileString(lpSec, lpKey, "IP[255],LocalPCM[255]", strRead, sizeof(strRead) - 1, lpfnCfg);
        sscanf(strRead, "IP[%d],LocalPCM[%d]", &nIpId, &nLocalPcmNo);
        pL->ucIpId = nIpId;
        pL->ucLocalPcmNo = nLocalPcmNo;

        if (pL->ucIpId == 255 && pL->ucLocalPcmNo == 255)
        {
            wsprintf(szErrReason, "%s= parameter %s must be specified!", lpKey, lpKey);

            strcat(szErrMsg, szErrReason);
			debug_print(LOG_ERR,szErrMsg);
            CloseSs7Server(__LINE__);
            return FALSE;
        }
        else if (pL->ucIpId >= SInfo.ucMaxClient)
        {
            wsprintf(szErrReason, "%s=%s parameter IP[%d] out of range: 0-%d", lpKey, strRead, pL->ucIpId, SInfo.ucMaxClient - 1);

            strcat(szErrMsg, szErrReason);
			debug_print(LOG_ERR,szErrMsg);
            CloseSs7Server(__LINE__);
            return FALSE;
        }
		for(i=0; i<nCount[nIpId]; i++)
		{
			if(nLocalPcmNo == arrLinkNo[nIpId][i])
				pL->ucLocalPcmNo = i;
		}

        //+++BEGIN+++ appended by xxb,for BUG: NO check Ss7PcmLink redefinition,2003.06.25
        for (k = 0; k < n; k++)
        {
            pSL = &Ss7Link[k];

            if (pSL->ucIpId == pL->ucIpId && pSL->ucLocalPcmNo == pL->ucLocalPcmNo)
            {
                wsprintf(szErrReason, "%s redefinition, please check key %s!!", strRead, lpKey);

                strcat(szErrMsg, szErrReason);
				debug_print(LOG_ERR,szErrMsg);
                CloseSs7Server(__LINE__);
                return FALSE;
            }
        }

        //+++BEGIN+++ appended by xxb,for BUG: NO check Ss7PcmLink redefinition,2003.06.25

        pL->bActive   = FALSE;

        pL->bMtp3OK   = FALSE; // appended by cxg for multi-DPC,2002.04.02

		pL->bOpcDpcGot = FALSE;

        pL->bEnTxL2Msu  = FALSE;

        pL->bEnL2SendMsu = TRUE;

        pL->dwSendMsuCnt = 0L;

        pL->dwRcvMsuCnt  = 0L;

        pL->dwRcvChoMsuCnt = 0L;

        pL->bChangingOver = FALSE; //add by wangjiang for cPCI 2003.4.23

        pL->dwSLTMCount = 0;

        pL->ucSLTM_NoAckErr = 0;


        pL->OldMtp2Status.Link_Status   = 0;

        pL->OldMtp2Status.L2_Obstacle   = 0;

        pL->OldMtp2Status.Poc_Obstacle   = 0;

        pL->OldMtp2Status.LSC_Link_Error  = 0;

        pL->OldMtp2Status.Change_Move_Completed = 0;

        pL->OldMtp2Status.CFSN     = 0;

        pL->OldMtp2Status.Error_Type   = 0;

        // appended by cxg for multi-DPC,2002.04.02 ++++START++++
        pL->OldL3Cmd.L3_L2_Indi           = 0;  // 低八位=1:启动MTP2  2:停止MTP2

        pL->OldL3Cmd.L3_L2_Emergy         = 0;  // 低八位=0:取消紧急 1:标志紧急

        pL->OldL3Cmd.L3_L2_Obstacle       = 0;  // 低八位=0:取消处理机故障  1:标志处理机故障

        pL->OldL3Cmd.ChangeOver           = 0;  //=1：正常倒换开始； =0：倒换结束

        pL->OldL3Cmd.EmergencyChangeOver  = 0;  //=1：紧急倒换开始； =0：倒换结束

        pL->OldL3Cmd.AFSN                 = 0;  //通知MTP2倒换开始的FSN编号

        // appended by cxg for multi-DPC,2002.04.02 ++++END++++

        wsprintf(strRead, "Q_L2Status[%hu]", n);

        pL->bQ_L2StatusOK = FIFOInit(&pL->Q_L2Status, 100, 100 * sizeof(MTP2_STATUS), sizeof(MTP2_STATUS), strRead);

        if (!pL->bQ_L2StatusOK)
        {
            CloseSs7Server(__LINE__);
            strcpy(szErrMsg, "SS7-SERVER Init error: can not allocate memory for SS7 L2-STATUS-QUEUE!");
			debug_print(LOG_ERR,szErrMsg);
            return FALSE;
        }

		//Start add by pgy for SC-5048 sp code len with 24 and 14
		wsprintf(strRead2,"SpCodeLen[%hu]",n);
		pL->nSpCodeLen = (int) GetPrivateProfileInt(lpSec,strRead2,SInfo.nSpCodeLen,lpfnCfg);
		//End add by pgy for SC-5048
    }

    SInfo.ucMaxSs7LinkOkCnt = 0;  // appended by cxg for multi-DPC,2002.04.02

    wsprintf(szErrMsg, "");
    return TRUE;
}

// appended by cxg for multi-DPC,2002.04.02  ++++START++++
BOOL ReadLinkSetInfo(LPSTR lpfnCfg)
{
    int   k, i, j, n;
    char  strRead[512], lpKey[60], szErrReason[1024], *s;
    LPCTSTR  lpSec;
    PLINKSET pLS, pLSX;

    int d1, d2, d3;//added by ouyang for 多opc,2004.7.5


    for (k = 0; k < MAX_LINKSET; k++)
    {
        pLS = &LinkSet[k];

        pLS->bMtp3OK    = FALSE;
        pLS->nOkLinkCnt = 0;  // appended by cxg for multi-DPC,2002.04.02
        pLS->nMaxLink   = 0;

        for (i = 0; i < MAX_LINKperSET; i++)
            pLS->nArSs7LinkIndex[i] = -1;
    }

    lpSec = "LinkSetInfo";

    wsprintf(szErrMsg, "Error reading CFG-file:  %s [%s] ", lpfnCfg, lpSec);

    strcpy(lpKey, "MaxLinkSet");
    SInfo.ucMaxLinkSet = (UCHAR) GetPrivateProfileInt(lpSec, lpKey, 255, lpfnCfg);

    if (SInfo.ucMaxLinkSet == 255)
    {
        wsprintf(szErrReason, "%s= parameter %s  must be specified!", lpKey, lpKey);

        strcat(szErrMsg, szErrReason);
		debug_print(LOG_ERR,szErrMsg);
        CloseSs7Server(__LINE__);
        return FALSE;
    }
    else if (SInfo.ucMaxLinkSet > MAX_LINKSET || SInfo.ucMaxLinkSet == 0)
    {
        wsprintf(szErrReason, "%s=%d parameter %s  must be specified! 1-%d!", lpKey, SInfo.ucMaxLinkSet, lpKey, MAX_LINKSET);

        strcat(szErrMsg, szErrReason);
		debug_print(LOG_ERR,szErrMsg);
        CloseSs7Server(__LINE__);
        return FALSE;
    }

    for (k = 0; k < SInfo.ucMaxLinkSet; k++)
    {
        pLS = &LinkSet[k];

        wsprintf(lpKey, "LinkSet[%d]", k);
        GetPrivateProfileString(lpSec, lpKey, "", strRead, sizeof(strRead) - 1, lpfnCfg);
        s = strRead;

        n = -1;
        sscanf(s, "Ss7PcmLink[%d]", &n);

        if (n < 0 || n >= SInfo.nMaxSs7Link)
        {
            if (n == -1) wsprintf(szErrReason, "%s=%s parameter %s  must be specified!", lpKey, strRead, lpKey);
            else        wsprintf(szErrReason, "%s=%s parameter %s  must be specified!", lpKey, strRead, lpKey);

            strcat(szErrMsg, szErrReason);
			debug_print(LOG_ERR,szErrMsg);
            CloseSs7Server(__LINE__);

            return FALSE;
        }

        if (k != 0) //检查是否存在重复定义
        {
            for (j = 0; j < k; j++)
            {
                pLSX = &LinkSet[j];

                for (i = 0; i < pLSX->nMaxLink; i++)
                {
                    if (n == pLSX->nArSs7LinkIndex[i])
                    {
                        wsprintf(szErrReason, "%s=%s parameter %s LinkSet[%d] repeat!", lpKey, strRead, lpKey, j);

                        strcat(szErrMsg, szErrReason);
						debug_print(LOG_ERR,szErrMsg);
                        CloseSs7Server(__LINE__);
                        return FALSE;
                    }
                }
            }
        }

        pLS->nArSs7LinkIndex[pLS->nMaxLink++] = n;

        //if((s=strchr(s,'+')) == NULL) continue; //masked by ouyang for 多opc,2004.7.5
        //if((s=strchr(s,'+')))  //added by ouyang for 多opc,2004.7.5

        while ((s = strchr(s, '+')) != NULL)
        {

            n = -1;
            sscanf(s, "+Ss7PcmLink[%d]", &n);

            if (n < 0 || n >= SInfo.nMaxSs7Link || n == pLS->nArSs7LinkIndex[pLS->nMaxLink-1])
            {
                wsprintf(szErrReason, "%s=%s parameter %s error!", lpKey, strRead, lpKey);

                strcat(szErrMsg, szErrReason);
				debug_print(LOG_ERR,szErrMsg);
                CloseSs7Server(__LINE__);
                return FALSE;
            }

            if (k != 0) //检查是否存在重复定义
            {
                for (j = 0; j < k; j++)
                {
                    pLSX = &LinkSet[j];

                    for (i = 0; i < pLSX->nMaxLink; i++)
                    {
                        if (n == pLSX->nArSs7LinkIndex[i])
                        {
#ifdef OS_NUIX
                            wsprintf(szErrReason, "duplicated \"%s=%s\" with \"LinkSet[%d]\"!", lpKey, strRead, j);
#elif defined(OS_MSWIN)
                            wsprintf(szErrReason, "%s=%s parameter %s LinkSet[%d] repeat!", lpKey, strRead, lpKey, j);
#endif

                            strcat(szErrMsg, szErrReason);
							debug_print(LOG_ERR,szErrMsg);
                            CloseSs7Server(__LINE__);
                            return FALSE;
                        }
                    }
                }
            }

            pLS->nArSs7LinkIndex[pLS->nMaxLink++] = n;

            s++;
        }

        //++Start++added by ouyang for 多opc,2004.7.5
        s = strRead;

        if ((s = strchr(s, ',')) == NULL)
        {
            pLS->Opc.ucMsa = SInfo.Opc.ucMsa;
            pLS->Opc.ucSsa = SInfo.Opc.ucSsa;
            pLS->Opc.ucSp  = SInfo.Opc.ucSp;
            pLS->dwOpc     = SInfo.dwOpc;
            continue;
        }

        d1 = d2 = d3 = -1;

        sscanf(s, ",%d.%d.%d", &d1, &d2, &d3);

        if (d1 == -1 && d2 == -1 && d3 == -1)//modify by xxb, for opc不能置为255.255.255,2005.08.04
        {
            wsprintf(szErrReason, "%s= must be specified!", lpKey);

            strcat(szErrMsg, szErrReason);
			debug_print(LOG_ERR,szErrMsg);
            CloseSs7Server(__LINE__);
            return FALSE;
        }

        if (d1 > 255 || d1 < 0 || d2 > 255 || d2 < 0 || d3 > 255 || d3 < 0)//add by pgy opc 不能超过255和小于0.
        {
            wsprintf(szErrReason, "%s= opc large than 255 or small than 0!", lpKey);

            strcat(szErrMsg, szErrReason);
			debug_print(LOG_ERR,szErrMsg);
            CloseSs7Server(__LINE__);
            return FALSE;
        }


        pLS->Opc.ucMsa = (UCHAR)d1;

        pLS->Opc.ucSsa = (UCHAR)d2;

        pLS->Opc.ucSp  = (UCHAR)d3;

#ifndef CONVERTHIGHLOW
        pLS->dwOpc     = (pLS->Opc.ucMsa << 16) + (pLS->Opc.ucSsa << 8) + pLS->Opc.ucSp;
#else
		pLS->dwOpc = (pLS->Opc.ucMsa << 8) + (pLS->Opc.ucSsa << 16) + (pLS->Opc.ucSp << 24);
#endif
        //++end++added by ouyang for 多opc,2004.7.5
    }

    for (i = 0; i < (int)SInfo.ucMaxLinkSet; i++)
    {
        pLS = &LinkSet[i];

        pLS->nDpcIndex = -1;

        for (j = 0; j < pLS->nMaxLink; j++)
        {
            PSS7LINK pSs7Link = &Ss7Link[pLS->nArSs7LinkIndex[j]];
            pSs7Link->nLinkSetNo   = i; // 信令链路所在链路组编号
            pSs7Link->nIndexInSet = j; // 信令链路所在链路组中的序号

			//+++begin+++ added by xxb, for opc不能置为255.255.255,2005.08.04
			d1=pLS->Opc.ucMsa;
	        d2=pLS->Opc.ucSsa;
			d3=pLS->Opc.ucSp;
			if ((pSs7Link->nSpCodeLen == 24 && (d1 > 255 || d1 < 0 || d2 > 255 || d2 < 0 || d3 > 255 || d3 < 0)) //8.8.8
                || (pSs7Link->nSpCodeLen == 14 && (d1 > 7 || d1 < 0 || d2 > 255 || d2 < 0 || d3 > 7 || d3 < 0)) //3.8.3
				)
			{
				wsprintf(szErrReason, "LinkSet[%d] opc %d.%d.%d error! please checked!",i, d1,d2,d3);
				
				strcat(szErrMsg, szErrReason);
				debug_print(LOG_ERR,szErrMsg);
				return FALSE;
			}//+++end+++ added by xxb, for opc不能置为255.255.255,2005.08.04
        }
    }

    wsprintf(szErrMsg, "");

    return TRUE;
}

//+++BEGIN+++ appended by xxb for  peijing stp,2003.09.11
BOOL ReadUP_DPCInfo(LPSTR lpfnCfg)
{
    int   k, i, d1, d2, d3;
    int   n;
    char  strRead[60], lpKey[60], szErrReason[100], *s;
    LPCTSTR  lpSec;

    for (k = 0; k < MAX_DPC; k++)
    {
        UP_DpcList[k].bEnL4SendMsu = FALSE;
        UP_DpcList[k].bMtp3OK      = FALSE;
        UP_DpcList[k].bMtp3StateChanged = TRUE;
        UP_DpcList[k].nSTPDpc[0] = -1;
        UP_DpcList[k].nSTPDpc[1] = -1;

        UP_DpcList[k].nMaxRouter = 0;

        for (i = 0; i < MAX_LINKSET; i++)
        {
            UP_DpcList[k].nLinkSetNo[i] = -1;
            UP_DpcList[k].nLinkSetNo1[i] = -1;
            UP_DpcList[k].nLinkSet1Backup[i] = -1;
        }
    }

    lpSec = "UP_DPCInfo";

    wsprintf(szErrMsg, "Error reading CFG-file: %s [%s] ", lpfnCfg, lpSec);


    strcpy(lpKey, "MaxUP_DPC");
    SInfo.ucMaxUP_Dpc = (UCHAR) GetPrivateProfileInt(lpSec, lpKey, 255, lpfnCfg);

    if (SInfo.ucMaxUP_Dpc == 255 || SInfo.ucMaxUP_Dpc == 0)
    {
        SInfo.ucMaxUP_Dpc = SInfo.ucMaxDpc;

        for (k = 0; k < SInfo.ucMaxDpc; k++)
        {
            UP_DpcList[k].Dpc.ucMsa = DpcList[k].Dpc.ucMsa;
            UP_DpcList[k].Dpc.ucSsa = DpcList[k].Dpc.ucSsa;
            UP_DpcList[k].Dpc.ucSp  = DpcList[k].Dpc.ucSp;
            UP_DpcList[k].dwDpc     = DpcList[k].dwDpc;

            UP_DpcList[k].nSTPDpc[0] = k;

            for (i = 0; i < MAX_LINKSET; i++)
            {
                UP_DpcList[k].nLinkSetNo[i] = DpcList[k].nLinkSetNo[i];
            }

            UP_DpcList[k].nMaxRouter++;
        }

        SInfo.bConfigSTP = 0;

        return TRUE;
    }
    else if (SInfo.ucMaxUP_Dpc > MAX_DPC)
    {
        wsprintf(szErrReason, "%s=%d parameter %s out of range: 1-%d!", lpKey, SInfo.ucMaxUP_Dpc, lpKey, MAX_DPC);

        CloseSs7Server(__LINE__);
        strcat(szErrMsg, szErrReason);
		debug_print(LOG_ERR,szErrMsg);
        return FALSE;
    }

    SInfo.bConfigSTP = 1;

    // UP_DPC[n]=x.x.x,LinkSet[n1]+LinkSet[n2],1

    for (k = 0; k < SInfo.ucMaxUP_Dpc; k++)
    {
        wsprintf(lpKey, "UP_DPC[%d]", k);
        GetPrivateProfileString(lpSec, lpKey, "", strRead, sizeof(strRead) - 1, lpfnCfg);
        s = strRead;

        d1 = d2 = d3 = -1;
        sscanf(s, "%d.%d.%d", &d1, &d2, &d3);

//  if(d1&&-1 || d2&&-1 || d3&&-1) //modify by xxb, for opc不能置为255.255.255,2005.08.04
        //modified by mengjin for Up_DPC.2005.9.7

        if (d1 == -1 && d2 == -1 && d3 == 1) //modify by xxb, for opc不能置为255.255.255,2005.08.04
        {
            wsprintf(szErrReason, "\"%s=\" must be specified!", lpKey);

            strcat(szErrMsg, szErrReason);
			debug_print(LOG_ERR,szErrMsg);
            CloseSs7Server(__LINE__);
            return FALSE;
        }

        //+++begin+++ added by xxb, for opc不能置为255.255.255,2005.08.04
        if ((SInfo.nSpCodeLen == 24 && (d1 > 255 || d1 < 0 || d2 > 255 || d2 < 0 || d3 > 255 || d3 < 0)) //8.8.8
                || (SInfo.nSpCodeLen == 14 && (d1 > 7 || d1 < 0 || d2 > 255 || d2 < 0 || d3 > 7 || d3 < 0)) //3.8.3
           )
        {
            wsprintf(szErrReason, "specified \"%s=%s\" error! please checked!", lpKey, s);

            strcat(szErrMsg, szErrReason);
			debug_print(LOG_ERR,szErrMsg);
            return FALSE;
        }//+++end+++ added by xxb, for opc不能置为255.255.255,2005.08.04

        UP_DpcList[k].Dpc.ucMsa = (UCHAR)d1;

        UP_DpcList[k].Dpc.ucSsa = (UCHAR)d2;

        UP_DpcList[k].Dpc.ucSp  = (UCHAR)d3;
#ifndef CONVERTHIGHLOW
        UP_DpcList[k].dwDpc     = (UP_DpcList[k].Dpc.ucMsa << 16) + (UP_DpcList[k].Dpc.ucSsa << 8) + UP_DpcList[k].Dpc.ucSp;
#else
		UP_DpcList[k].dwDpc     = (UP_DpcList[k].Dpc.ucMsa << 8) + (UP_DpcList[k].Dpc.ucSsa << 16) + (UP_DpcList[k].Dpc.ucSp << 24);
#endif
        if ((s = strchr(s, ',')) == NULL)
        {
            wsprintf(szErrReason, "\"%s=\" LinkSet[x] must be specified!", lpKey);
            strcat(szErrMsg, szErrReason);
			debug_print(LOG_ERR,szErrMsg);
            CloseSs7Server(__LINE__);
            return FALSE;
        }

        n = -1;

        sscanf(s, ",LinkSet[%d]", &n);

        if (n < 0 || n >= SInfo.ucMaxLinkSet)
        {
            wsprintf(szErrReason, "\"%s=%s\" error parameters!", lpKey, strRead);
            strcat(szErrMsg, szErrReason);
			debug_print(LOG_ERR,szErrMsg);
            CloseSs7Server(__LINE__);
            return FALSE;
        }

        UP_DpcList[k].nLinkSetNo[UP_DpcList[k].nMaxRouter] = n;

        if (LinkSet[n].nDpcIndex == -1)
        {
            wsprintf(szErrReason, "\"%s=%s\" error parameters!", lpKey, strRead);
            strcat(szErrMsg, szErrReason);
			debug_print(LOG_ERR,szErrMsg);
            CloseSs7Server(__LINE__);
            return FALSE;
        }

        UP_DpcList[k].nSTPDpc[0] = LinkSet[n].nDpcIndex;

        if ((s = strchr(s, '+')))
        {
            n = -1;
            sscanf(s, "+LinkSet[%d]", &n);

            if (n < 0 || n >= SInfo.ucMaxLinkSet)
            {
                wsprintf(szErrReason, "\"%s=%s\" error parameters!", lpKey, strRead);
                strcat(szErrMsg, szErrReason);
				debug_print(LOG_ERR,szErrMsg);
                CloseSs7Server(__LINE__);
                return FALSE;
            }

            UP_DpcList[k].nLinkSetNo1[UP_DpcList[k].nMaxRouter] = n;

            if (LinkSet[n].nDpcIndex == -1)
            {
                wsprintf(szErrReason, "\"%s=%s\" error parameters!", lpKey, strRead);
                strcat(szErrMsg, szErrReason);
				debug_print(LOG_ERR,szErrMsg);
                CloseSs7Server(__LINE__);
                return FALSE;
            }

            UP_DpcList[k].nSTPDpc[1] = LinkSet[n].nDpcIndex;

            if ((s = strchr(s, ',')))
            {
                n = -1;
                sscanf(s, ",%d", &n);

                if (n != 0 && n != 1)
                {
                    wsprintf(szErrReason, "\"%s=%s\" error parameters!", lpKey, strRead);
                    strcat(szErrMsg, szErrReason);
					debug_print(LOG_ERR,szErrMsg);
                    CloseSs7Server(__LINE__);
                    return FALSE;
                }

                UP_DpcList[k].nLinkSet1Backup[UP_DpcList[k].nMaxRouter] = n;
            }
            else UP_DpcList[k].nLinkSet1Backup[UP_DpcList[k].nMaxRouter] = 0;
        }

        UP_DpcList[k].nMaxRouter++;
    }

    wsprintf(szErrMsg, "");

    return TRUE;
}

//+++END+++ appended by xxb for  peijing stp,2003.09.11

BOOL ReadDPCInfo(LPSTR lpfnCfg)
{
    int   k, i, n, d1, d2, d3;
    char  strRead[60], lpKey[60], szErrReason[100], *s;
    LPCTSTR  lpSec;

    for (k = 0; k < MAX_DPC; k++)
    {
        DpcList[k].bEnL4SendMsu = FALSE;
        DpcList[k].bMtp3OK      = FALSE;
        DpcList[k].bMtp3StateChanged = TRUE;

        DpcList[k].nMaxRouter = 0;

        for (i = 0; i < MAX_LINKSET; i++)
            DpcList[k].nLinkSetNo[i] = -1;
    }

    lpSec = "DPCInfo";

    wsprintf(szErrMsg, "Error reading CFG-file: %s [%s] ", lpfnCfg, lpSec);

    strcpy(lpKey, "MaxDPC");
    SInfo.ucMaxDpc = (UCHAR) GetPrivateProfileInt(lpSec, lpKey, 255, lpfnCfg);

    if (SInfo.ucMaxDpc == 255)
    {
        wsprintf(szErrReason, "%s= parameter %s  must be specified!", lpKey, lpKey);

        strcat(szErrMsg, szErrReason);
		debug_print(LOG_ERR,szErrMsg);
        CloseSs7Server(__LINE__);
        return FALSE;
    }
    else if (SInfo.ucMaxDpc > MAX_DPC)
    {
        wsprintf(szErrReason, "%s=%d parameter %s out of range: 1-%d!", lpKey, SInfo.ucMaxDpc, lpKey, MAX_DPC);

        CloseSs7Server(__LINE__);
        strcat(szErrMsg, szErrReason);
		debug_print(LOG_ERR,szErrMsg);
        return FALSE;
    }

    for (k = 0; k < SInfo.ucMaxDpc; k++)
    {
        wsprintf(lpKey, "DPC[%d]", k);
        GetPrivateProfileString(lpSec, lpKey, "", strRead, sizeof(strRead) - 1, lpfnCfg);
        s = strRead;

        d1 = d2 = d3 = -1;
        sscanf(s, "%d.%d.%d", &d1, &d2, &d3);

        if (d1 == -1 && d2 == -1 && d3 == -1)//modify by xxb, for opc不能置为255.255.255,2005.08.04
        {
            wsprintf(szErrReason, "%s= must be specified!", lpKey);

            strcat(szErrMsg, szErrReason);
			debug_print(LOG_ERR,szErrMsg);
            CloseSs7Server(__LINE__);
            return FALSE;
        }

        //+++begin+++ added by xxb, for opc不能置为255.255.255,2005.08.04
        if ((SInfo.nSpCodeLen == 24 && (d1 > 255 || d1 < 0 || d2 > 255 || d2 < 0 || d3 > 255 || d3 < 0)) //8.8.8
                || (SInfo.nSpCodeLen == 14 && (d1 > 7 || d1 < 0 || d2 > 255 || d2 < 0 || d3 > 7 || d3 < 0)) //3.8.3
           )
        {
            wsprintf(szErrReason, "specified: %s=%s error! please checked!", lpKey, s);

            strcat(szErrMsg, szErrReason);
			debug_print(LOG_ERR,szErrMsg);
            return FALSE;
        }//+++end+++ added by xxb, for opc不能置为255.255.255,2005.08.04

        DpcList[k].Dpc.ucMsa = (UCHAR)d1;

        DpcList[k].Dpc.ucSsa = (UCHAR)d2;

        DpcList[k].Dpc.ucSp  = (UCHAR)d3;
#ifndef CONVERTHIGHLOW
        DpcList[k].dwDpc     = (DpcList[k].Dpc.ucMsa << 16) + (DpcList[k].Dpc.ucSsa << 8) + DpcList[k].Dpc.ucSp;
#else
		DpcList[k].dwDpc     = (DpcList[k].Dpc.ucMsa << 8) + (DpcList[k].Dpc.ucSsa << 16) + (DpcList[k].Dpc.ucSp << 24);
#endif
        if ((s = strchr(s, ',')) == NULL)
        {
            wsprintf(szErrReason, "%s=%s parameter %s  router must be specified!", lpKey, strRead, lpKey);

            strcat(szErrMsg, szErrReason);
			debug_print(LOG_ERR,szErrMsg);
            CloseSs7Server(__LINE__);
            return FALSE;
        }

        n = -1;

        sscanf(s, ",LinkSet[%d]", &n);

        if (n < 0 || n >= SInfo.ucMaxLinkSet)
        {
            wsprintf(szErrReason, "%s=%s parameter %s error!", lpKey, strRead, lpKey);

            strcat(szErrMsg, szErrReason);
			debug_print(LOG_ERR,szErrMsg);
            CloseSs7Server(__LINE__);
            return FALSE;
        }

        LinkSet[n].nDpcIndex = (int)k;

        DpcList[k].nLinkSetNo[DpcList[k].nMaxRouter] = n;
        DpcList[k].nMaxRouter++;
        //+++BEGIN+++ added by xxb,for DPC LinkSet重复配置检查,2004.05.10

        for (i = 0; i < k; i++)
        {
            //+++begin+++ masked by xxb,for 050919-new-北京中通集信-SS7支持多OPC对一DPC模式,2005.10.08
            /*
               if(DpcList[k].dwDpc==DpcList[i].dwDpc)
               {
            #ifdef OS_UNIX
            wsprintf(szErrReason,"\"%s=%s\" error parameters!",lpKey,strRead);
            #elif defined(OS_MSWIN)
            wsprintf(szErrReason,"%s=%s\n\n参数%s信令点重复设置!",lpKey,strRead,lpKey);
            #endif
            strcat(szErrMsg,szErrReason);
            CloseSs7Server(__LINE__);
            return FALSE;
            }*/
            //+++end+++ masked by xxb,for 050919-new-北京中通集信-SS7支持多OPC对一DPC模式,2005.10.08

            if (DpcList[k].nLinkSetNo[0] == DpcList[i].nLinkSetNo[0])
            {

#ifdef OS_UNIX
                wsprintf(szErrReason, "\"%s=%s\" error parameters!", lpKey, strRead);
#elif defined(OS_MSWIN)
                wsprintf(szErrReason, "%s=%s\n\n参数%s链路组重复设置!", lpKey, strRead, lpKey);
#endif
                strcat(szErrMsg, szErrReason);
				debug_print(LOG_ERR,szErrMsg);
                CloseSs7Server(__LINE__);
                return FALSE;
            }
        }

        //+++END+++ added by xxb,for DPC LinkSet重复配置检查,2004.05.10
    }

    wsprintf(szErrMsg, "");

    return TRUE;
}

// 函数功能：初始化队列Q_S4T
// 注意事项：
BOOL InitClientQ_S4T()
{
    UCHAR  uc, k;
    char  s[20];
    PSS7CLIENT pC;

    for (k = 0; k < SInfo.ucMaxClient; k++)
    {
        pC = &Client[k];

        //+++start+++ modified by xxb,for 060818-bug-北京友立信-准直联的配置Ss7Monitor非法,2006.9.7

        for (uc = 0; uc < MAX_DPC; uc++)
        {
            pC->bQ_S4OK[uc] = FALSE;
        }

        //for(uc=0; uc<SInfo.ucMaxDpc; uc++) //masked by xxb, for 准直联BUG,2005.07.11
        //for(uc=0; uc<SInfo.ucMaxUP_Dpc; uc++) //added by xxb, for 准直联BUG,2005.07.11
        UCHAR ucMaxUPDpcOrDpc;

        if (SInfo.ucMaxUP_Dpc > SInfo.ucMaxDpc)
        {
            ucMaxUPDpcOrDpc = SInfo.ucMaxUP_Dpc;
        }
        else ucMaxUPDpcOrDpc = SInfo.ucMaxDpc;

        for (uc = 0; uc < ucMaxUPDpcOrDpc; uc++)
            //+++end+++ modified by xxb,for 060818-bug-北京友立信-准直联的配置Ss7Monitor非法,2006.9.7
        {
            wsprintf(s, "C@%hu:Q_S4T[%hu]", k, uc);
            pC->bQ_S4OK[uc] = FIFOInit(&pC->Q_S4T[uc], MAX_S4_MSU, MAX_S4_MSU * 20, TCPIPMSGLEN, s);

            if (!pC->bQ_S4OK[uc])
            {
                CloseSs7Server(__LINE__);
                wsprintf(szErrMsg, "SS7-SERVER Init error: can not allocate memory for %s!", s);
				debug_print(LOG_ERR,szErrMsg);
                return FALSE;
            }
        }
    }

    return TRUE;
}

// appended by cxg for multi-DPC,2002.04.02  ++++END++++

BOOL ReadTUPRouter(LPSTR lpfnCfg)
{
    char  strRead[50], lpKey[50], szErrReason[100];
    LPCTSTR  lpSec;
    int   k;
    UCHAR  uc;
    PDPC  pDpcInfo;
    PTUP_ROUTER pTupRouter;

    // appended by cxg for multi-DPC,2002.04.02 ++++START++++

    for (uc = 0; uc < MAX_DPC; uc++)
    {
        //pDpcInfo = &DpcList[uc]; //Masked by xxb for  peijing stp,2003.09.11
        pDpcInfo = &UP_DpcList[uc]; //Appended by xxb for  peijing stp,2003.09.11


        for (k = 0; k < MAX_TUP_PCM; k++)
        {
            pTupRouter = &pDpcInfo->TupRtr[k];

            pTupRouter->ucIpId       = 255;
            pTupRouter->ucLocalPcmNo = 255;
        }
    }

    // appended by cxg for multi-DPC,2002.04.02 ++++END++++

    lpSec = "TUPRouter";

    wsprintf(szErrMsg, "Error reading CFG-file: %s [%s] ", lpfnCfg, lpSec);

// wsprintf(lpKey,"EnableAutoTupRouter");            // masked by cxg for multi-DPC,2002.04.02
// SInfo.bEnableAutoTupRouter = (BOOL) GetPrivateProfileInt(lpSec,lpKey,1,lpfnCfg); // masked by cxg for multi-DPC,2002.04.02

    wsprintf(lpKey, "DefaultTupRouterClientIpId");

    SInfo.ucTUPRouterIpId = (UCHAR) GetPrivateProfileInt(lpSec, lpKey, 255, lpfnCfg);

    if (SInfo.ucTUPRouterIpId >= SInfo.ucMaxClient && SInfo.ucTUPRouterIpId != 255)
    {
        wsprintf(szErrReason, "%s=%d  out of range: 0-%d", lpKey, SInfo.ucTUPRouterIpId, SInfo.ucMaxClient - 1);

        strcat(szErrMsg, szErrReason);
		debug_print(LOG_ERR,szErrMsg);
        CloseSs7Server(__LINE__);
        return FALSE;
    }

    //+++BEGIN+++ Masked by xxb for  peijing stp,2003.09.11
    /*
    for(uc=0; uc<SInfo.ucMaxDpc; uc++) // appended by cxg for multi-DPC,2002.04.02
    {         // appended by cxg for multi-DPC,2002.04.02
     pDpcInfo = &DpcList[uc];    // appended by cxg for multi-DPC,2002.04.02
     for(k=0; k<MAX_TUP_PCM; k++)
     {
    //   wsprintf(lpKey,"CIC_PCM[%d]",k);    // masked by cxg for multi-DPC,2002.04.02
      wsprintf(lpKey,"DPC[%hu]:CIC_PCM[%d]", uc, k); // appended by cxg for multi-DPC,2002.04.02
      GetPrivateProfileString(lpSec, lpKey, "IP[255],LocalPCM[255]", strRead,30,lpfnCfg);
      int nIpId,nLocalPcmNo;
      sscanf(strRead,"IP[%d],LocalPCM[%d]", &nIpId, &nLocalPcmNo);

      pDpcInfo->TupRtr[k].ucIpId       = (UCHAR) nIpId;  // appended by cxg for multi-DPC,2002.04.02
      pDpcInfo->TupRtr[k].ucLocalPcmNo = (UCHAR) nLocalPcmNo; // appended by cxg for multi-DPC,2002.04.02
      if(nIpId == 255) continue;

      if(nIpId >= SInfo.ucMaxClient)
      {
    #ifdef OS_LINUX
       wsprintf(szErrReason,"\"%s=%s\" out of range!",lpKey, strRead);
    #elif defined(OS_MSWIN)
       wsprintf(szErrReason,"%s=%s\n\n参数IP[%d]越界! 合法范围：0-%d",
            lpKey,
            strRead,
            nIpId,
            SInfo.ucMaxClient-1);
    #endif
       strcat(szErrMsg,szErrReason);
       CloseSs7Server(__LINE__);
       return FALSE;
      }
     }
    } // appended by cxg for multi-DPC,2002.04.02
    */
    //+++END+++ Masked by xxb for  peijing stp,2003.09.11

    //+++BEGIN+++ Appended by xxb for  peijing stp,2003.09.11
    //for(uc=0; uc<SInfo.ucMaxDpc; uc++) //masked by xxb, for 准直联BUG,2005.07.11
    for (uc = 0; uc < SInfo.ucMaxUP_Dpc; uc++) //added by xxb, for 准直联BUG,2005.07.11
    {
        pDpcInfo = &UP_DpcList[uc];

        for (k = 0; k < MAX_TUP_PCM; k++)
        {
            if (SInfo.bConfigSTP)
                wsprintf(lpKey, "UP_DPC[%hu]:CIC_PCM[%d]", uc, k);
            else
                wsprintf(lpKey, "DPC[%hu]:CIC_PCM[%d]", uc, k);

            GetPrivateProfileString(lpSec, lpKey, "IP[255],LocalPCM[255]", strRead, sizeof(strRead) - 1, lpfnCfg);

            int nIpId, nLocalPcmNo;

            sscanf(strRead, "IP[%d],LocalPCM[%d]", &nIpId, &nLocalPcmNo);

            pDpcInfo->TupRtr[k].ucIpId       = (UCHAR) nIpId;

            pDpcInfo->TupRtr[k].ucLocalPcmNo = (UCHAR) nLocalPcmNo;

            if (nIpId == 255) continue;

            if (nIpId >= SInfo.ucMaxClient)
            {
                wsprintf(szErrReason, "%s=%s parameter IP[%d] out of range: 0-%d",
                         lpKey,
                         strRead,
                         nIpId,
                         SInfo.ucMaxClient - 1);

                strcat(szErrMsg, szErrReason);
				debug_print(LOG_ERR,szErrMsg);
                CloseSs7Server(__LINE__);
                return FALSE;
            }
        }
    } //+++END+++ Appended by xxb for  peijing stp,2003.09.11

    wsprintf(szErrMsg, "");

    return TRUE;
}

//++Start++added by ouyang for isup,2003.9.20
BOOL ReadISUPRouter(LPSTR lpfnCfg)
{
    char  strRead[50], lpKey[50], szErrReason[100];
    char  key[81920];
    char  *str;
    LPCTSTR  lpSec;
    int   k, pcm;
    int   start, end;
    int  uc;
	unsigned short uc_short;
    PDPC  pDpcInfo;
    PTUP_ROUTER pTupRouter;
    DWORD  dw;

    lpSec = "ISUPRouter";

    // appended by cxg for multi-DPC,2002.04.02 ++++START++++

    for (uc = 0; uc < MAX_DPC; uc++)
    {
        //pDpcInfo = &DpcList[uc]; //Masked by xxb for  peijing stp,2003.12.15
        pDpcInfo = &UP_DpcList[uc]; //Appended by xxb for  peijing stp,2003.12.15
        pDpcInfo->nMaxIsupRtr = 0;

        for (k = 0; k < MAX_TUP_PCM; k++)
        {
            pTupRouter = &pDpcInfo->IsupRtr[k];
            
            pTupRouter->ucIpId       = 255;
            pTupRouter->ucLocalPcmNo = 255;
        }
    }

    // appended by cxg for multi-DPC,2002.04.02 ++++END++++

    wsprintf(szErrMsg, "Error reading CFG-file:  %s [%s] ", lpfnCfg, lpSec);

    wsprintf(lpKey, "DefaultISUPRouterClientIpId");

    SInfo.ucISUPRouterIpId = (UCHAR) GetPrivateProfileInt(lpSec, lpKey, 0, lpfnCfg);

    if (SInfo.ucISUPRouterIpId >= SInfo.ucMaxClient)
    {
        wsprintf(szErrReason, "%s=%d out of range: 0-%d", lpKey, SInfo.ucISUPRouterIpId, SInfo.ucMaxClient - 1);

        strcat(szErrMsg, szErrReason);
		debug_print(LOG_ERR,szErrMsg);
        CloseSs7Server(__LINE__);
        return FALSE;
    }

#if(1)
    // win98: GetPrivateProfileString(lpSec, NULL, "", key, sizeof(key), lpfnCfg) return key error.
    dw = GetPrivateProfileString(lpSec, NULL, "", key, sizeof(key), lpfnCfg);

    str = key;

    while (*str != '\0')
    {
        strcpy(lpKey, str);
        uc = SInfo.ucMaxUP_Dpc;

        if (strstr(lpKey, "CIC_NO"))
        {
            start = -1;
            end = -1;

            if (SInfo.bConfigSTP)
                sscanf(lpKey, "UP_DPC[%d]:CIC_NO[%d..%d]", &uc, &start, &end);
            else
                sscanf(lpKey, "DPC[%d]:CIC_NO[%d..%d]", &uc, &start, &end);

            if (uc == SInfo.ucMaxUP_Dpc || start == -1 || end == -1)
            {
                str += strlen(str) + 1;
                continue;
            }
        }
        else if (strstr(lpKey, "CIC_PCM"))
        {
            pcm = MAX_TUP_PCM;

            if (SInfo.bConfigSTP)
                sscanf(lpKey, "UP_DPC[%hu]:CIC_PCM[%u]", &uc_short, &pcm);
            else
                sscanf(lpKey, "DPC[%hu]:CIC_PCM[%u]", &uc_short, &pcm);
			
			uc = uc_short;

            if (uc == SInfo.ucMaxUP_Dpc || pcm == MAX_TUP_PCM)
            {
                str += strlen(str) + 1;
                continue;
            }

            start = pcm * 32;

            end = (pcm + 1) * 32 - 1;
        }
        else
        {
            str += strlen(str) + 1;
            continue;
        }

        pDpcInfo = &UP_DpcList[uc];

        k = pDpcInfo->nMaxIsupRtr;
        GetPrivateProfileString(lpSec, lpKey, "IP[255],LocalPCM[255]", strRead, 30, lpfnCfg);

        int nIpId, nLocalPcmNo;
        sscanf(strRead, "IP[%d],LocalPCM[%d]", &nIpId, &nLocalPcmNo);

        if (nIpId == 255)
        {
            str += strlen(str) + 1;
            continue;
        }

        pDpcInfo->IsupRtr[k].cic_start = start;

        pDpcInfo->IsupRtr[k].cic_end = end;
        pDpcInfo->IsupRtr[k].ucIpId       = (UCHAR) nIpId;  // appended by cxg for multi-DPC,2002.04.02
        pDpcInfo->IsupRtr[k].ucLocalPcmNo = (UCHAR) nLocalPcmNo; // appended by cxg for multi-DPC,2002.04.02

        if (nIpId >= SInfo.ucMaxClient)
        {
            wsprintf(szErrReason, "%s=%s parameter IP[%d] out of range: 0-%d",
                     lpKey,
                     strRead,
                     nIpId,
                     SInfo.ucMaxClient - 1);

            strcat(szErrMsg, szErrReason);
			debug_print(LOG_ERR,szErrMsg);
            CloseSs7Server(__LINE__);
            return FALSE;
        }

        pDpcInfo->nMaxIsupRtr++;

        str += strlen(str) + 1;
    }

#endif
#if(0)
    //masked by xxb, for 准直联BUG,2005.07.11
    //for(uc=0; uc<SInfo.ucMaxDpc; uc++) // appended by cxg for multi-DPC,2002.04.02
    for (uc = 0; uc < SInfo.ucMaxUP_Dpc; uc++) //added by xxb, for 准直联BUG,2005.07.11
    {         // appended by cxg for multi-DPC,2002.04.02
        pDpcInfo = &UP_DpcList[uc];    // appended by cxg for multi-DPC,2002.04.02

        for (k = 0; k < MAX_TUP_PCM; k++)
        {
            if (SInfo.bConfigSTP)
                wsprintf(lpKey, "UP_DPC[%hu]:CIC_PCM[%d]", uc, k);
            else
                wsprintf(lpKey, "DPC[%hu]:CIC_PCM[%d]", uc, k); // appended by cxg for multi-DPC,2002.04.02

            GetPrivateProfileString(lpSec, lpKey, "IP[255],LocalPCM[255]", strRead, sizeof(strRead) - 1, lpfnCfg);

            int nIpId, nLocalPcmNo;

            sscanf(strRead, "IP[%d],LocalPCM[%d]", &nIpId, &nLocalPcmNo);

            // pDpcInfo->IsupRtr[k].ucIpId       = (UCHAR) nIpId;  // appended by cxg for multi-DPC,2002.04.02
            // pDpcInfo->IsupRtr[k].ucLocalPcmNo = (UCHAR) nLocalPcmNo; // appended by cxg for multi-DPC,2002.04.02
            if (nIpId == 255 || nLocalPcmNo == 255) continue;

            if (nIpId >= SInfo.ucMaxClient)
            {
                wsprintf(szErrReason, "%s=%s\n\n parameter IP[%d] out of range: 0-%d",
                         lpKey,
                         strRead,
                         nIpId,
                         SInfo.ucMaxClient - 1);

                strcat(szErrMsg, szErrReason);
                CloseSs7Server(__LINE__);
                return FALSE;
            }

            pDpcInfo->IsupRtr[pDpcInfo->nMaxIsupRtr].cic_start = k * 32;

            pDpcInfo->IsupRtr[pDpcInfo->nMaxIsupRtr].cic_end = k * 32 + 31;
            pDpcInfo->IsupRtr[pDpcInfo->nMaxIsupRtr].ucIpId       = (UCHAR) nIpId;  // appended by cxg for multi-DPC,2002.04.02
            pDpcInfo->IsupRtr[pDpcInfo->nMaxIsupRtr].ucLocalPcmNo = (UCHAR) nLocalPcmNo; // appended by cxg for multi-DPC,2002.04.02
            pDpcInfo->nMaxIsupRtr++;
        }
    } // appended by cxg for multi-DPC,2002.04.02

#endif

    wsprintf(szErrMsg, "");

    return TRUE;
}

//++End++added by ouyang for isup,2003.9.20

BOOL ReadSCCPRouter(LPSTR lpfnCfg)
{
    char lpKey[50], szErrReason[100];
    LPCTSTR lpSec;

    lpSec = "SCCP";

    wsprintf(szErrMsg, "Error reading CFG-file: %s [%s] ", lpfnCfg, lpSec);

    wsprintf(lpKey, "DefaultSCCPRouterClientIpId");
    SInfo.ucSCCPRouterIpId = (UCHAR) GetPrivateProfileInt(lpSec, lpKey, 0, lpfnCfg);

    if (SInfo.ucSCCPRouterIpId >= SInfo.ucMaxClient)
    {
        wsprintf(szErrReason, "%s=%d  out of range: 0-%d", lpKey, SInfo.ucSCCPRouterIpId, SInfo.ucMaxClient - 1);

        strcat(szErrMsg, szErrReason);
		debug_print(LOG_ERR,szErrMsg);
        CloseSs7Server(__LINE__);
        return FALSE;
    }

    wsprintf(szErrMsg, "");

    return TRUE;
}

BOOL ReadDUP1Router(LPSTR lpfnCfg)
{
    char lpKey[50], szErrReason[100];
    LPCTSTR lpSec;

    lpSec = "DUP1";

    wsprintf(szErrMsg, "Error reading CFG-file: %s [%s] ", lpfnCfg, lpSec);

    wsprintf(lpKey, "DefaultDUP1RouterClientIpId");
    SInfo.ucDUP1RouterIpId = (UCHAR) GetPrivateProfileInt(lpSec, lpKey, 0, lpfnCfg);

    if (SInfo.ucDUP1RouterIpId >= SInfo.ucMaxClient)
    {
        wsprintf(szErrReason, "%s=%d out of range: 0-%d", lpKey, SInfo.ucDUP1RouterIpId, SInfo.ucMaxClient - 1);

        strcat(szErrMsg, szErrReason);
		debug_print(LOG_ERR,szErrMsg);
        CloseSs7Server(__LINE__);
        return FALSE;
    }

    wsprintf(szErrMsg, "");

    return TRUE;
}

BOOL ReadDUP2Router(LPSTR lpfnCfg)
{
    char lpKey[50], szErrReason[100];
    LPCTSTR lpSec;

    lpSec = "DUP2";

    wsprintf(szErrMsg, "Error reading CFG-file: %s [%s] ", lpfnCfg, lpSec);

    wsprintf(lpKey, "DefaultDUP2RouterClientIpId");
    SInfo.ucDUP2RouterIpId = (UCHAR) GetPrivateProfileInt(lpSec, lpKey, 0, lpfnCfg);

    if (SInfo.ucDUP2RouterIpId >= SInfo.ucMaxClient)
    {
        wsprintf(szErrReason, "%s=%d  out of range: 0-%d", lpKey, SInfo.ucDUP2RouterIpId, SInfo.ucMaxClient - 1);

        strcat(szErrMsg, szErrReason);
        CloseSs7Server(__LINE__);
		debug_print(LOG_ERR,szErrMsg);
        return FALSE;
    }

    wsprintf(szErrMsg, "");

    return TRUE;
}

#ifndef MPC8309_LINUX
#define MPC8309_LINUX
#endif
WORD GetCicPcm(PUCHAR pucBuf)
{
    WORD wCic;

    wCic   = *((PWORD)pucBuf);

    return (wCic&0x0fe0) >> 5;
}

void ChangeCicPcm(PUCHAR pucBuf, WORD wNewCicPcm)
{
    PWORD pwCic;

    pwCic = (PWORD)pucBuf;
    *pwCic = ((*pwCic) & 0xf01f) | (wNewCicPcm << 5);
}


UCHAR GetCicTs(PUCHAR pucBuf)
{
    WORD wCic;

    wCic   = *((PWORD)pucBuf);
    return (UCHAR)(wCic&0x001f);
}

BOOL SndCmdToClnt(UCHAR ucIpId, UCHAR ucCmd, UCHAR ucPara)
{
    TCP_MSG  TcpMsg;

    TcpMsg.ucType = ucCmd;
    TcpMsg.ucPara = ucPara;
    FIFOPush(&Client[ucIpId].Q_S4SysCmd, 0, TCPHEAD, (PUCHAR)(&TcpMsg));

    if (!bDVSrvrProc) return TRUE;

    switch (ucCmd)
    {
    case SERVER_LinkReadyAck :
    case SERVER_LinkLogoutAck :
    case SERVER_DisableL2SendMsu:
    case SERVER_EnableL2SendMsu :
        wsprintf(szDbgVw, "<Ss7S@SndCmdToClnt>:  snd \"%s\" on Link[%hu] to C@%hu",
                 MsgToS(ucCmd, szDbgVw0),
                 ucPara,
                 ucIpId);
		debug_print(LOG_INFO,szDbgVw);
//        OutputDebugString(szDbgVw);
        break;

    case SERVER_SsmReadyAck    :
    case SERVER_DpcOpc     :
    case SERVER_Close     :
    case SERVER_CloseAck    :
    case SERVER_SsmExitAck    :
//  case SERVER_DisableL4SendMsu  : // masked by cxg for multi-DPC,2002.04.02
//  case SERVER_EnableL4SendMsu   : // masked by cxg for multi-DPC,2002.04.02
    case SERVER_DisableClientTcpipSend :
    case SERVER_EnableClientTcpipSend :
        wsprintf(szDbgVw, "<Ss7S@SndCmdToClnt>:  snd \"%s\" to C@%hu",
                 MsgToS(ucCmd, szDbgVw0),
                 ucIpId);
		debug_print(LOG_INFO,szDbgVw);
//        OutputDebugString(szDbgVw);
        break;

        // appended by cxg for multi-DPC,2002.04.02  ++++START++++
    case SERVER_DisableL4SendMsu:
    case SERVER_EnableL4SendMsu:
        wsprintf(szDbgVw, "<Ss7S@SndCmdToClnt>:  snd \"%s\" on DPC[%hu] to C@%hu",
                 MsgToS(ucCmd, szDbgVw0),
                 ucPara,
                 ucIpId);
		debug_print(LOG_INFO,szDbgVw);
//        OutputDebugString(szDbgVw);
        break;
        // appended by cxg for multi-DPC,2002.04.02  ++++END++++

    case GW_ServerState   :
    case GW_QuerySwitch   :
    case GW_Switch    :
    case GW_EmrgSwitch   :
    case GW_SwitchAck   :
    case GW_QuerySwitchAck  :
    case GW_NULL    :
    case GW_PauseSs7Link  :
    case GW_PauseL4SendMsu  :
    case GW_PauseL4SendMsuAck :
    case GW_TestClntRxPathEmpty :
    case GW_TestClntRxPathEmptyAck:
        wsprintf(szDbgVw, "<Ss7S@SndCmdToClnt>:  snd \"%s\" to C@%hu",
                 MsgToS(ucCmd, szDbgVw0),
                 ucIpId);
//        OutputDebugString(szDbgVw);
		debug_print(LOG_INFO,szDbgVw);
        break;

    }

    return TRUE;
}


BOOL SendDpcOpcToClient(UCHAR ucIpId)
{
    // appended by cxg for multi-DPC,2002.04.02  ++++START++++
    UCHAR  uc;
    TCP_MSG  TcpMsg;
    PSPC  p = (PSPC)(TcpMsg.ucMsu);

    //++Start++masked by ouyang for 多OPC,2004.7.8
    /*
    // 发送OPC信息
    p->ucMsa = SInfo.Opc.ucMsa;
    p->ucSp  = SInfo.Opc.ucSp;
    p->ucSsa = SInfo.Opc.ucSsa;
    p++;

    //+++BEGIN+++ Appended by ouyang for beijing stp,2003.9.12
    // 发送DPC信息
    for(uc=0; uc<SInfo.ucMaxUP_Dpc; uc++)
    {
    (p+uc)->ucMsa = UP_DpcList[uc].Dpc.ucMsa;
    (p+uc)->ucSp  = UP_DpcList[uc].Dpc.ucSp;
    (p+uc)->ucSsa = UP_DpcList[uc].Dpc.ucSsa;
    }
    //+++END+++ Appended by ouyang for beijing stp,2003.9.12
     */
    //++End++masked by ouyang for 多OPC,2004.7.8

    //++Start++added by ouyang for 多OPC,2004.7.8
    // 发送OPC和DPC信息

    for (uc = 0; uc < SInfo.ucMaxUP_Dpc; uc++)
    {
        (p + uc*2)->ucMsa = LinkSet[UP_DpcList[uc].nLinkSetNo[0]].Opc.ucMsa;
        (p + uc*2)->ucSp  = LinkSet[UP_DpcList[uc].nLinkSetNo[0]].Opc.ucSp;
        (p + uc*2)->ucSsa = LinkSet[UP_DpcList[uc].nLinkSetNo[0]].Opc.ucSsa;

        (p + uc*2 + 1)->ucMsa = UP_DpcList[uc].Dpc.ucMsa;
        (p + uc*2 + 1)->ucSp  = UP_DpcList[uc].Dpc.ucSp;
        (p + uc*2 + 1)->ucSsa = UP_DpcList[uc].Dpc.ucSsa;
    }

    //++End++added by ouyang for 多OPC,2004.7.8


    //+++BEGIN+++ Masked by ouyang for beijing stp,2003.9.12
    /* // 发送DPC信息
     for(uc=0; uc<SInfo.ucMaxDpc; uc++)
     {
     (p+uc)->ucMsa = DpcList[uc].Dpc.ucMsa;
     (p+uc)->ucSp  = DpcList[uc].Dpc.ucSp;
     (p+uc)->ucSsa = DpcList[uc].Dpc.ucSsa;
     }
     */
    //+++END+++ Masked by ouyang for beijing stp,2003.9.12

    TcpMsg.ucType = SERVER_DpcOpc;

    //+++BEGIN+++ Masked by ouyang for beijing stp,2003.9.12
    // TcpMsg.ucPara = SInfo.ucMaxDpc;
    // FIFOPush(&Client[ucIpId].Q_S4SysCmd, 0, TCPHEAD+sizeof(SPC)*(1+SInfo.ucMaxDpc), (PUCHAR)(&TcpMsg));
    //+++END+++ Masked by ouyang for beijing stp,2003.9.12

    //+++BEGIN+++ Appended by ouyang for beijing stp,2003.9.12
    TcpMsg.ucPara = SInfo.ucMaxUP_Dpc;

    FIFOPush(&Client[ucIpId].Q_S4SysCmd, 0, TCPHEAD + sizeof(SPC)*SInfo.ucMaxUP_Dpc*2, (PUCHAR)(&TcpMsg));

    //FIFOPush(&Client[ucIpId].Q_S4SysCmd, 0, TCPHEAD+sizeof(SPC)*(1+SInfo.ucMaxUP_Dpc), (PUCHAR)(&TcpMsg));
    //+++END+++ Appended by ouyang for beijing stp,2003.9.12

    // appended by cxg for multi-DPC,2002.04.02  ++++END++++

    if (bDVSrvrProc)
    {
        wsprintf(szDbgVw, "<Ss7S@SndCmdToClnt>:  snd \"%s\" to C@%hu with MaxDpc=%hu",
                 MsgToS(SERVER_DpcOpc, szDbgVw0),
                 ucIpId,
                 //     SInfo.ucMaxDpc); //Masked by ouyang for beijing stp,2003.9.12
                 SInfo.ucMaxUP_Dpc);//Appended by ouyang for beijing stp,2003.9.12
		debug_print(LOG_INFO,szDbgVw);
//        OutputDebugString(szDbgVw);
    }

    //++Start++added by ouyang for Ss7支持14点码,2003.10.21
    TcpMsg.ucType = SERVER_SpCodeLen;

    TcpMsg.ucPara = (UCHAR)SInfo.nSpCodeLen;

    FIFOPush(&Client[ucIpId].Q_S4SysCmd, 0, TCPHEAD, (PUCHAR)(&TcpMsg));

    //++End++added by ouyang for Ss7支持14点码,2003.10.21
    return TRUE;
}


BOOL SendTupCicPcmNoToClient(UCHAR ucIpId)
{
    TCP_MSG  TcpMsg;
    UCHAR  k, uc;
    PTUP_ROUTER pTupRouter;

    //ouyang for beijing,2003.9.12

    for (uc = 0; uc < SInfo.ucMaxUP_Dpc ; uc++)
    {
        for (k = 0; k < MAX_TUP_PCM; k++)
        {
            pTupRouter = &UP_DpcList[uc].TupRtr[k];

            if (pTupRouter->ucIpId != ucIpId) continue;

            TcpMsg.ucType   = SERVER_TUPCicPcmNo;

            TcpMsg.ucPara   = uc;

            TcpMsg.ucMsu[0] = k;

            TcpMsg.ucMsu[1] = pTupRouter->ucLocalPcmNo;

            FIFOPush(&Client[ucIpId].Q_S4SysCmd, 0, TCPHEAD + 2, (PUCHAR)(&TcpMsg));

            if (bDVSrvrProc)
            {
                wsprintf(szDbgVw, "<Ss7S@SndCmdToClnt> ##:  snd \"%s\" with DPC[%hu]:CicPcm[%hu]=LclPcm[%hu] to C@%hu",
                         MsgToS(SERVER_TUPCicPcmNo, szDbgVw0),
                         uc,
                         k,
                         pTupRouter->ucLocalPcmNo,
                         ucIpId);
				debug_print(LOG_INFO,szDbgVw);
//                OutputDebugString(szDbgVw);
            }
        }
    }

    /*
    for(uc=0; uc<SInfo.ucMaxDpc; uc++)
    {
     for(k=0; k<MAX_TUP_PCM; k++)
     {
      pTupRouter = &DpcList[uc].TupRtr[k];
      if(pTupRouter->ucIpId != ucIpId) continue;

      TcpMsg.ucType   = SERVER_TUPCicPcmNo;
      TcpMsg.ucPara   = uc;
      TcpMsg.ucMsu[0] = k;
      TcpMsg.ucMsu[1] = pTupRouter->ucLocalPcmNo;
      FIFOPush(&Client[ucIpId].Q_S4SysCmd, 0, TCPHEAD+2, (PUCHAR)(&TcpMsg));

      if(bDVSrvrProc)
      {
       wsprintf(szDbgVw,"<Ss7S@SndCmdToClnt>:  snd \"%s\" with DPC[%hu]:CicPcm[%hu]=LclPcm[%hu] to C@%hu",
            MsgToS( SERVER_TUPCicPcmNo, szDbgVw0),
            uc,
            k,
            pTupRouter->ucLocalPcmNo,
            ucIpId);
       OutputDebugString(szDbgVw);
      }
     }
    }
    */

    return TRUE;
}

//++Start++added by ouyang for isup,2003.9.20
BOOL SendIsupCicPcmNoToClient(UCHAR ucIpId)
{
    TCP_MSG  TcpMsg;
    UCHAR  k, uc;
    PTUP_ROUTER pTupRouter;
    WORD  *pW;

    //+++BEGIN+++ Nasked ouyang for beijing stp,2003.9.12
    /*
    for(uc=0; uc<SInfo.ucMaxDpc; uc++)
    {
     for(k=0; k<MAX_TUP_PCM; k++)
     {
      pTupRouter = &DpcList[uc].IsupRtr[k];
      if(pTupRouter->ucIpId != ucIpId) continue;

      TcpMsg.ucType   = SERVER_ISUPCicPcmNo;
      TcpMsg.ucPara   = uc;
      TcpMsg.ucMsu[0] = k;
      TcpMsg.ucMsu[1] = pTupRouter->ucLocalPcmNo;
      FIFOPush(&Client[ucIpId].Q_S4SysCmd, 0, TCPHEAD+2, (PUCHAR)(&TcpMsg));

      if(bDVSrvrProc)
      {
       wsprintf(szDbgVw,"<Ss7S@SndCmdToClnt>:  snd \"%s\" with DPC[%hu]:CicPcm[%hu]=LclPcm[%hu] to C@%hu",
            MsgToS( SERVER_ISUPCicPcmNo, szDbgVw0),
            uc,
            k,
            pTupRouter->ucLocalPcmNo,
            ucIpId);
       OutputDebugString(szDbgVw);
      }
     }
    }
    */
    //+++END+++ Nasked ouyang for beijing stp,2003.9.12

    //+++BEGIN+++ Appended ouyang for beijing stp,2003.9.12

    for (uc = 0; uc < SInfo.ucMaxUP_Dpc ; uc++)
    {
        // for(k=0; k<MAX_TUP_PCM; k++)
        for (k = 0; k < UP_DpcList[uc].nMaxIsupRtr; k++)
        {
            pTupRouter = &UP_DpcList[uc].IsupRtr[k];

            if (pTupRouter->ucIpId != ucIpId) continue;

            TcpMsg.ucType   = SERVER_ISUPCicPcmNo;

            TcpMsg.ucPara   = uc;

            // TcpMsg.ucMsu[0] = k;
            // TcpMsg.ucMsu[1] = pTupRouter->ucLocalPcmNo;
            pW = (WORD *)TcpMsg.ucMsu;

            *pW++ = pTupRouter->ucLocalPcmNo;

            *pW++ = pTupRouter->cic_start;

            *pW = pTupRouter->cic_end;

            FIFOPush(&Client[ucIpId].Q_S4SysCmd, 0, TCPHEAD + 6, (PUCHAR)(&TcpMsg));

            if (bDVSrvrProc)
            {
                wsprintf(szDbgVw, "<Ss7S@SndCmdToClnt>:  snd \"%s\" with DPC[%hu]:CicPcm[%hu]=LclPcm[%hu] to C@%hu",
                         MsgToS(SERVER_ISUPCicPcmNo, szDbgVw0),
                         uc,
                         k,
                         pTupRouter->ucLocalPcmNo,
                         ucIpId);
				debug_print(LOG_INFO,szDbgVw);
 //               OutputDebugString(szDbgVw);
            }
        }
    }

    //+++END+++ Appended ouyang for beijing stp,2003.9.12

    return TRUE;
}

//++End++added by ouyang for isup,2003.9.20

void DV_S4TFull(char* s0, UCHAR ucDpcIndex, UCHAR ucIpId)
{
    char s[100];

    wsprintf(s, "<Ss7S@OnSrvrEvnt> ERROR: %s-L34MSU on DPC[%hu] to inactive C@%hu ignored",
             s0,
             ucDpcIndex,
             ucIpId);
	debug_print(LOG_ERR,szDbgVw);
//    OutputDebugString(s);
}



// appended by cxg for multi-DPC,2002.04.02 ++++START++++
void ReadTUPMsuToS4T(void)
{
    UCHAR  uc, ucIpId;
    TCP_MSG  TcpMsg;
    PMSU  pMsu = (PMSU)(TcpMsg.ucMsu);
    PSS7CLIENT pC;
    WORD  wLen, wCicPcm;
    PTUP_ROUTER pTupRouter;
//int k;

    for (uc = 0; uc < SInfo.ucMaxDpc; uc++)
    {
        // modify by xxb, for Ss7子业务字段可配置,2005.02.28
        while (Mtp3ReadL3ToL4Msu(SIO_TUP | (SInfo.ucSubService << 4), pMsu, DpcList[uc].nLinkSetNo[0]) == 1)
        {
            wCicPcm = GetCicPcm(&pMsu->ucMsgBuf[7]);
		/*	printf("*** %s,%d, wCicPcm=%d\n",__FUNCTION__,__LINE__,wCicPcm);
			for(k=0;k<pMsu->wLength;k++){
				printf("%x ",pMsu->ucMsgBuf[k]);

			}
			printf("\n");
			printf("***\n");
		*/
            //Masked by ouyang for beijing stp,2003.9.12
            //pTupRouter = &(DpcList[uc].TupRtr[wCicPcm]);

            //+++BEGIN+++ Appended by ouyang for beijing stp,2003.9.12
            // get opc informatiom.
            unsigned char ucTup_Dpc;
            unsigned char uc1, uc2, uc3;
            uc1 = pMsu->ucMsgBuf[4]; // sp
            uc2 = pMsu->ucMsgBuf[5]; // ssp
            uc3 = pMsu->ucMsgBuf[6]; // msp
			
            for (ucTup_Dpc = 0; ucTup_Dpc < SInfo.ucMaxUP_Dpc; ucTup_Dpc++)
            {
                if ((DpcList[uc].nLinkSetNo[0] == UP_DpcList[ucTup_Dpc].nLinkSetNo[0]
                        || DpcList[uc].nLinkSetNo[0] == UP_DpcList[ucTup_Dpc].nLinkSetNo1[0])//added by xxb,for 050919-new-北京中通集信-SS7支持多OPC对一DPC模式,2005.10.08
                        && UP_DpcList[ucTup_Dpc].Dpc.ucSp == uc1
                        && UP_DpcList[ucTup_Dpc].Dpc.ucSsa == uc2
                        && UP_DpcList[ucTup_Dpc].Dpc.ucMsa == uc3)
                {
                    break;
                }
            }

            if (ucTup_Dpc == SInfo.ucMaxUP_Dpc) continue;

            pTupRouter = &(UP_DpcList[ucTup_Dpc].TupRtr[wCicPcm]);
     
            //+++BEGIN+++ Appended by ouyang for beijing stp,2003.9.12
            if (pTupRouter->ucIpId == 255) // TUP消息中的CIC没有配置路由
            {
				//printf("cicpcm=%d,start=%d,end=%d\n",wCicPcm,SInfo.wCicPcmStart[0],SInfo.wCicPcmEnd[0]);
				if(SInfo.bEnableLink && wCicPcm >= SInfo.wCicPcmStart[uc] && wCicPcm <= SInfo.wCicPcmEnd[uc])
				{
					TcpMsg.ucType = MTP3_L3ToL4Msu;
					TcpMsg.ucPara = ucTup_Dpc;
            		wLen = TCPHEAD + sizeof(WORD) + pMsu->wLength; // sizeof(WORD)+pMsu->wLength为MSU结构的长度
	            	GW3TCPSendMSG(0,wLen, (PUCHAR)&TcpMsg);
				}
				else
				{
	                 //if(SInfo.ucTUPRouterIpId == 255) // 没有指定缺省TUP消息路由, 丢弃本消息
	                {
	                    TcpMsg.ucType   = ERROR_RcvInvalidTupCic;
	                    TcpMsg.ucPara   = (UCHAR)wCicPcm;    // 链路编号
	                    TcpMsg.ucMsu[0] = GetCicTs(&pMsu->ucMsgBuf[7]); // 时隙编号
	                    //Modify by ouyang for beijing stp,2003.9.12
	                    //TcpMsg.ucMsu[1] = uc;       // DPC编号
	                    //TcpMsg.ucMsu[1] = ucTup_Dpc;       // DPC编号

	                    FIFOPush(&Q_MsgSpy, 0, TCPHEAD + 2, (PUCHAR)(&TcpMsg));
	                    continue;
	                }
				}
                //ucIpId = SInfo.ucTUPRouterIpId;
            }
            else
            {
                // ChangeCicPcm(&pMsu->ucMsgBuf[7], (WORD)pTupRouter->ucLocalPcmNo); //transfer CIC/PCM field into Local PCM number of the target IP
                ucIpId = pTupRouter->ucIpId;
            }

            pC = &Client[ucIpId];

            if (!pC->bActive)  //客户端已经关闭，丢弃该MSU
            {
                //ouyang for beijing stp,2003.9.12
                // DV_S4TFull("TUP", uc, ucIpId);
                DV_S4TFull("TUP", ucTup_Dpc, ucIpId);
                continue;
            }

            TcpMsg.ucType = MTP3_L3ToL4Msu;

            //ouyang for beijing stp,2003.9.12
            TcpMsg.ucPara = ucTup_Dpc;
            TcpMsg.ucPara = pTupRouter->ucLocalPcmNo;
            //TcpMsg.ucPara = uc;
            wLen = TCPHEAD + sizeof(WORD) + pMsu->wLength; // sizeof(WORD)+pMsu->wLength为MSU结构的长度
            //ouyang for beijing stp,2003.9.12
            FIFOPush(&pC->Q_S4T[ucTup_Dpc], 0, wLen, (PUCHAR)(&TcpMsg));
            //FIFOPush(&pC->Q_S4T[uc], 0, wLen, (PUCHAR)(&TcpMsg));
        }
    }
}

// appended by cxg for multi-DPC,2002.04.02 ++++END++++


/*
void ReadISUPMsuToS4Queue(void)
{
 UCHAR  uc, ucIpId = SInfo.ucISUPRouterIpId;
 PSS7CLIENT pC = &Client[ucIpId];
 TCP_MSG  TcpMsg;
 PMSU  pMsu = (PMSU) (TcpMsg.ucMsu);
 WORD  wLen;

 for(uc=0; uc<SInfo.ucMaxDpc; uc++)   // appended by cxg for multi-DPC,2002.04.02
 {           // appended by cxg for multi-DPC,2002.04.02
  while( Mtp3ReadL3ToL4Msu(SIO_ISUP,pMsu,DpcList[uc].nLinkSetNo[0]) == 1 ) // appended by cxg for multi-DPC,2002.04.02
  {
   if(!pC->bActive)   //客户端已经关闭，丢弃该MSU
   {
    DV_S4TFull("ISUP", uc, ucIpId);
    continue;
   }

   TcpMsg.ucType = MTP3_L3ToL4Msu;
   TcpMsg.ucPara = uc;  // appended by cxg for multi-DPC,2002.04.02
   wLen = TCPHEAD + sizeof(WORD) + pMsu->wLength;
   FIFOPush(&pC->Q_S4T[uc], 0, wLen, (PUCHAR)(&TcpMsg)); // appended by cxg for multi-DPC,2002.04.02
  }
 }           // appended by cxg for multi-DPC,2002.04.02
}*/

//++Start++added by ouyang for isup,2003.9.20
void ReadISUPMsuToS4Queue(void)
{
    UCHAR  uc, ucIpId = SInfo.ucISUPRouterIpId;
    PSS7CLIENT pC = &Client[ucIpId];
    TCP_MSG  TcpMsg;
    PMSU  pMsu = (PMSU)(TcpMsg.ucMsu);
    WORD  wLen, wCicPcm, wCic;
    PTUP_ROUTER pTupRouter;
    for (uc = 0; uc < SInfo.ucMaxDpc; uc++)   // appended by cxg for multi-DPC,2002.04.02
    {           // appended by cxg for multi-DPC,2002.04.02
        // modify by xxb, for Ss7子业务字段可配置,2005.02.28
        while (Mtp3ReadL3ToL4Msu(SIO_ISUP | (SInfo.ucSubService << 4), pMsu, DpcList[uc].nLinkSetNo[0]) == 1) // appended by cxg for multi-DPC,2002.04.02
        {
            // wCicPcm = GetCicPcm(&pMsu->ucMsgBuf[8]);
            wCic = *((PWORD) & pMsu->ucMsgBuf[8]);

            //Masked by ouyang for beijing stp,2003.9.12
            //pTupRouter = &(DpcList[uc].IsupRtr[wCicPcm]);

            //+++BEGIN+++ Appended by ouyang for beijing stp,2003.9.12
            // get opc informatiom.
            unsigned char ucUP_Dpc;
            unsigned char uc1, uc2, uc3;
            uc1 = pMsu->ucMsgBuf[4]; // sp
            uc2 = pMsu->ucMsgBuf[5]; // ssp
            uc3 = pMsu->ucMsgBuf[6]; // msp

            for (ucUP_Dpc = 0; ucUP_Dpc < SInfo.ucMaxUP_Dpc; ucUP_Dpc++)
            {

				//printf("3333 uc=%d ucUP_Dpc=%d DpcList[uc].nLinkSetNo[0] = %d, UP_DpcList[ucUP_Dpc].nLinkSetNo[0] = %d, UP_DpcList[ucUP_Dpc].nLinkSetNo1[0] = %d\n", 
				//	uc,ucUP_Dpc,DpcList[uc].nLinkSetNo[0], UP_DpcList[ucUP_Dpc].nLinkSetNo[0], UP_DpcList[ucUP_Dpc].nLinkSetNo1[0]);

				if ((DpcList[uc].nLinkSetNo[0] == UP_DpcList[ucUP_Dpc].nLinkSetNo[0]
                        || DpcList[uc].nLinkSetNo[0] == UP_DpcList[ucUP_Dpc].nLinkSetNo1[0])//added by xxb,for 050919-new-北京中通集信-SS7支持多OPC对一DPC模式,2005.10.08
                        && UP_DpcList[ucUP_Dpc].Dpc.ucSp == uc1
                        && UP_DpcList[ucUP_Dpc].Dpc.ucSsa == uc2
                        && UP_DpcList[ucUP_Dpc].Dpc.ucMsa == uc3)
                {
                    break;
                }
            }

            if (ucUP_Dpc == SInfo.ucMaxUP_Dpc) continue;

            for (WORD w = 0; w < UP_DpcList[ucUP_Dpc].nMaxIsupRtr; w++)
            {
                pTupRouter = &(UP_DpcList[ucUP_Dpc].IsupRtr[w]);

                if (wCic >= pTupRouter->cic_start && wCic <= pTupRouter->cic_end)
                {
                    wCicPcm = w;
                    break;
                }
            }

            if (w == UP_DpcList[ucUP_Dpc].nMaxIsupRtr)
			{
				wCicPcm = wCic/32;
				//printf("cic=%d,cicpcm=%d,start=%d,end=%d\n",wCic,wCicPcm,SInfo.wCicPcmStart[0],SInfo.wCicPcmEnd[0]);
				//printf("uc=%d,ucUP_Dpc=%d,cicpcm=%d,start=%d,end=%d\n",uc,ucUP_Dpc,wCicPcm,SInfo.wCicPcmStart[uc],SInfo.wCicPcmEnd[uc]);
				if(SInfo.bEnableLink && wCicPcm >= SInfo.wCicPcmStart[uc] && wCicPcm <= SInfo.wCicPcmEnd[uc])
				{
					TcpMsg.ucType = MTP3_L3ToL4Msu;
					TcpMsg.ucPara = ucUP_Dpc;
            		wLen = TCPHEAD + sizeof(WORD) + pMsu->wLength; // sizeof(WORD)+pMsu->wLength为MSU结构的长度
	            	GW3TCPSendMSG(0,wLen, (PUCHAR)&TcpMsg);
				}

				//printf("aaa,wCicPcm=%d,w=%d,aa=%d,%d,%d,%d\n",wCicPcm,w,UP_DpcList[ucUP_Dpc].nMaxIsupRtr,wCic,pTupRouter->cic_start,pTupRouter->cic_end);
				continue;
            }
            pTupRouter = &(UP_DpcList[ucUP_Dpc].IsupRtr[wCicPcm]);

            //+++BEGIN+++ Appended by ouyang for beijing stp,2003.9.12
			//printf("pTupRouter->ucIpId =%d,wCicPcm=%d,w=%d\n",pTupRouter->ucIpId,wCicPcm,w);

            if (pTupRouter->ucIpId == 255) // TUP消息中的CIC没有配置路由
            {
                //if(SInfo.ucISUPRouterIpId == 255) // 没有指定缺省TUP消息路由, 丢弃本消息
                {
                    TcpMsg.ucType   = ERROR_RcvInvalidTupCic;
                    TcpMsg.ucPara   = (UCHAR)wCicPcm;    // 链路编号
                    TcpMsg.ucMsu[0] = GetCicTs(&pMsu->ucMsgBuf[8]); // 时隙编号
                    //TcpMsg.ucMsu[1] = uc;       // DPC编号
                    TcpMsg.ucMsu[1] = ucUP_Dpc;       // DPC编号
                    FIFOPush(&Q_MsgSpy, 0, TCPHEAD + 2, (PUCHAR)(&TcpMsg));
                    continue;
                }
                //ucIpId = SInfo.ucISUPRouterIpId;
            }
            else
            {
                //ChangeCicPcm(&pMsu->ucMsgBuf[8], (WORD)pTupRouter->ucLocalPcmNo); //transfer CIC/PCM field into Local PCM number of the target IP
                ucIpId = pTupRouter->ucIpId;
            }

            pC = &Client[ucIpId];

            if (!pC->bActive)  //客户端已经关闭，丢弃该MSU
            {
                //DV_S4TFull("TUP", uc, ucIpId);
                DV_S4TFull("ISUP", ucUP_Dpc, ucIpId);
                continue;
            }

            TcpMsg.ucType = MTP3_L3ToL4Msu;

            //TcpMsg.ucPara = uc;
            // TcpMsg.ucPara = ucUP_Dpc;
            TcpMsg.ucPara = pTupRouter->ucLocalPcmNo;
            wLen = TCPHEAD + sizeof(WORD) + pMsu->wLength; // sizeof(WORD)+pMsu->wLength为MSU结构的长度
            //FIFOPush(&pC->Q_S4T[uc], 0, wLen, (PUCHAR)(&TcpMsg));
            FIFOPush(&pC->Q_S4T[ucUP_Dpc], 0, wLen, (PUCHAR)(&TcpMsg));

        }
    }           // appended by cxg for multi-DPC,2002.04.02
}

//++End++added by ouyang for isup,2003.9.20

void ReadSCCPMsuToS4Queue(void)
{
    UCHAR  uc, ucIpId = SInfo.ucSCCPRouterIpId;
    PSS7CLIENT pC = &Client[ucIpId];
    TCP_MSG  TcpMsg;
    PMSU  pMsu = (PMSU)(TcpMsg.ucMsu);
    WORD  wLen;

    for (uc = 0; uc < SInfo.ucMaxDpc; uc++)   // appended by cxg for multi-DPC,2002.04.02
    {           // appended by cxg for multi-DPC,2002.04.02
        // modify by xxb, for Ss7子业务字段可配置,2005.02.28
        while (Mtp3ReadL3ToL4Msu(SIO_SCCP | (SInfo.ucSubService << 4), pMsu, DpcList[uc].nLinkSetNo[0]) == 1) // appended by cxg for multi-DPC,2002.04.02
        {
            if (!pC->bActive)  //客户端已经关闭，丢弃该MSU
            {
                DV_S4TFull("SCCP", uc, ucIpId);
                continue;
            }

            TcpMsg.ucType = MTP3_L3ToL4Msu;

            TcpMsg.ucPara = uc;  // appended by cxg for multi-DPC,2002.04.02
            wLen = TCPHEAD + sizeof(WORD) + pMsu->wLength;
            FIFOPush(&pC->Q_S4T[uc], 0, wLen, (PUCHAR)(&TcpMsg)); // appended by cxg for multi-DPC,2002.04.02
        }
    }           // appended by cxg for multi-DPC,2002.04.02
}

void ReadDUP1MsuToS4Queue(void)
{
    UCHAR  uc, ucIpId = SInfo.ucDUP1RouterIpId;
    PSS7CLIENT pC = &Client[ucIpId];
    TCP_MSG  TcpMsg;
    PMSU  pMsu = (PMSU)(TcpMsg.ucMsu);
    WORD  wLen;

    for (uc = 0; uc < SInfo.ucMaxDpc; uc++)   // appended by cxg for multi-DPC,2002.04.02
    {           // appended by cxg for multi-DPC,2002.04.02
        // modify by xxb, for Ss7子业务字段可配置,2005.02.28
        while (Mtp3ReadL3ToL4Msu(SIO_DUP1 | (SInfo.ucSubService << 4), pMsu, DpcList[uc].nLinkSetNo[0]) == 1) // appended by cxg for multi-DPC,2002.04.02
        {
            if (!pC->bActive)  //客户端已经关闭，丢弃该MSU
            {
                DV_S4TFull("DUP1", uc, ucIpId);
                continue;
            }

            TcpMsg.ucType = MTP3_L3ToL4Msu;

            TcpMsg.ucPara = uc;  // appended by cxg for multi-DPC,2002.04.02
            wLen = TCPHEAD + sizeof(WORD) + pMsu->wLength;
            FIFOPush(&pC->Q_S4T[uc], 0, wLen, (PUCHAR)(&TcpMsg)); // appended by cxg for multi-DPC,2002.04.02
        }
    }           // appended by cxg for multi-DPC,2002.04.02
}

void ReadDUP2MsuToS4Queue(void)
{
    UCHAR  uc, ucIpId = SInfo.ucDUP2RouterIpId;
    PSS7CLIENT pC = &Client[ucIpId];
    TCP_MSG  TcpMsg;
    PMSU  pMsu = (PMSU)(TcpMsg.ucMsu);
    WORD  wLen;

    for (uc = 0; uc < SInfo.ucMaxDpc; uc++)   // appended by cxg for multi-DPC,2002.04.02
    {           // appended by cxg for multi-DPC,2002.04.02
        // modify by xxb, for Ss7子业务字段可配置,2005.02.28
        while (Mtp3ReadL3ToL4Msu(SIO_DUP2 | (SInfo.ucSubService << 4), pMsu, DpcList[uc].nLinkSetNo[0]) == 1) // appended by cxg for multi-DPC,2002.04.02
        {
            if (!pC->bActive)  //客户端已经关闭，丢弃该MSU
            {
                DV_S4TFull("DUP2", uc, ucIpId);
                continue;
            }

            TcpMsg.ucType = MTP3_L3ToL4Msu;

            TcpMsg.ucPara = uc;  // appended by cxg for multi-DPC,2002.04.02
            wLen = TCPHEAD + sizeof(WORD) + pMsu->wLength;
            FIFOPush(&pC->Q_S4T[uc], 0, wLen, (PUCHAR)(&TcpMsg)); // appended by cxg for multi-DPC,2002.04.02
        }
    }           // appended by cxg for multi-DPC,2002.04.02
}

//取出Q_L2Status队列中的链路状态信息送到MTP3
void WriteLinkStatusFromS2ToMtp3(void)
{
    UCHAR   t;
    int    k;
	MTP2_STATUS Mtp2Status;
    PMTP2_STATUS pMtp2Status = &Mtp2Status;
    PSS7LINK  pL;

    for (k = 0; k < SInfo.nMaxSs7Link; k++)
    {
        pL = &Ss7Link[k];

        if (FIFOPop(&pL->Q_L2Status, &t, (PUCHAR)pMtp2Status))
        {
            //+++BEGIN+++ added by xxb,过滤非法MTP2状态值,2004.04.30
            if (pMtp2Status->Link_Status > 6
                    || pMtp2Status->L2_Obstacle > 12
                    || pMtp2Status->LSC_Link_Error > 1
                    || pMtp2Status->Poc_Obstacle > 3)
                continue;

            //+++END+++ added by xxb,过滤非法MTP2状态值,2004.04.30

            pMtp2Status->CFSN = pL->wCurFSN;

            Mtp3WriteLinkStatus(pL->nIndexInSet,
                                pMtp2Status,
                                pL->nLinkSetNo);
        }
    }
}

// 发送MTP3中链路命令到TCPIP (MTP3 ==> MTP2)
//void TransferL32CmdToTcpip(PSS7CLIENT pC) // masked by cxg for multi-DPC,2002.04.02
WORD TransferL32CmdToTcpip(PSS7CLIENT pC) // appended by cxg for multi-DPC,2002.04.02
{
    int   k;
    PSS7LINK pL;
    TCP_MSG  TcpMsg;
    PL3CMD  pOldL3Cmd, pL3Cmd = (PL3CMD)TcpMsg.ucMsu;

    for (k = 0; k < SInfo.nMaxSs7Link; k++)
    {
        pL = &Ss7Link[k];

        if (!pL->bActive || pL->ucIpId != pC->ucIpId) continue;   // appended by cxg for multi-DPC,2002.04.02

        if (Mtp3ReadL3ToL2Cmd(pL->nIndexInSet, pL3Cmd, pL->nLinkSetNo) == 1)
        {
            TcpMsg.ucType = MTP3_CmdFromL3ToL2;
            TcpMsg.ucPara = pL->ucLocalPcmNo; // 链路在本地PCM编号

            if (pC->bUseMMF) MMFServerSendMsg(pL->ucIpId, TCPHEAD + sizeof(L3CMD), (PUCHAR)(&TcpMsg));
            else            TCPServerSendMsg(pL->ucIpId, TCPHEAD + sizeof(L3CMD), (PUCHAR)(&TcpMsg));

            // 检查MTP3-->MTP2命令是否发生变化。如果变化则通知监视器
            pOldL3Cmd = &pL->OldL3Cmd;

            if (pOldL3Cmd->L3_L2_Indi          != pL3Cmd->L3_L2_Indi  ||
                    pOldL3Cmd->L3_L2_Obstacle      != pL3Cmd->L3_L2_Obstacle ||
                    pOldL3Cmd->ChangeOver          != pL3Cmd->ChangeOver  ||
                    pOldL3Cmd->EmergencyChangeOver != pL3Cmd->EmergencyChangeOver)
            {
                pOldL3Cmd->L3_L2_Indi          = pL3Cmd->L3_L2_Indi;
                pOldL3Cmd->L3_L2_Obstacle      = pL3Cmd->L3_L2_Obstacle;
                pOldL3Cmd->ChangeOver          = pL3Cmd->ChangeOver;
                pOldL3Cmd->EmergencyChangeOver = pL3Cmd->EmergencyChangeOver;

                FIFOPush(&Q_MsgSpy, k, TCPHEAD + sizeof(L3CMD), (PUCHAR)(&TcpMsg));
            }

            // appended by cxg for multi-DPC,2002.04.02 ++++END++++

            if (--pC->wTcpFreeItem < MIN_FREE_TCP_ITEM) break; // appended by cxg for multi-DPC,2002.04.02
        }
    }

    return pC->wTcpFreeItem;     // appended by cxg for multi-DPC,2002.04.02
}



// 发送MTP3中L2-MSU到TCPIP (MTP3 ==> MTP2)
// 注意：如果某个客户端中包含2条以上信令链路，本函数保证
//       每条信令链路上的L32MSU被均匀（交替）地发送出去
//void TransferL32MsuToTcpip(PSS7CLIENT pC) // masked by cxg for multi-DPC,2002.04.02
WORD TransferL32MsuToTcpip(PSS7CLIENT pC) // appended by cxg for multi-DPC,2002.04.02
{
    int   k;
    TCP_MSG  TcpMsg, ErrMsg;
    PMSU  pMsu = (PMSU)(TcpMsg.ucMsu);

    MSU         TempMsu;
    PMSU  pTempMsu = (PMSU)(&TempMsu);
    PSS7LINK pL;
    int   nLinkCnt;
    BOOL  bLinkMask[MAX_SS7LINK];
    WORD  wTotL2Msu[MAX_SS7LINK];

    PSNT_HEAD pSntHead;// Added by xxb, for SS7支持发送SLTM,2004.02.06

    for (k = 0, nLinkCnt = 0; k < SInfo.nMaxSs7Link; k++)
    {
        pL = &Ss7Link[k];

        if (pL->ucIpId != pC->ucIpId || !pL->bEnTxL2Msu) //非本客户端链路或流控禁止
        {
            bLinkMask[k] = TRUE;
        }
        else
        {
            bLinkMask[k] = FALSE;
            wTotL2Msu[k] = 0;
            nLinkCnt++;
        }
    }

    while (nLinkCnt > 0)
    {
        for (k = 0; k < SInfo.nMaxSs7Link; k++)
        {
            if (bLinkMask[k]) continue;

            pL = &Ss7Link[k];

//   if( !pC->wTcpFreeItem || wTotL2Msu[k]>=MAX_L2MsuCnt || !Mtp3ReadL3ToL2Msu(k,pMsu)) // masked by cxg for multi-DPC,2002.04.02
            //++Start++masked by ouyang for Ss7支持14点码,2003.10.21
            /*
            if( Mtp3ReadL3ToL2Msu(pL->nIndexInSet,pMsu,pL->nLinkSetNo) != 1) // appended by cxg for multi-DPC,2002.04.02
            {
             bLinkMask[k] = TRUE;
             nLinkCnt--;
             continue;
            }
            */
            //++End++masked by ouyang for Ss7支持14点码,2003.10.21

            //++Start++added by ouyang for Ss7支持14点码,2003.10.21
            if (pL->nSpCodeLen == 14)
            {
                if (Mtp3ReadL3ToL2Msu(pL->nIndexInSet, pTempMsu, pL->nLinkSetNo) != 1) // appended by cxg for multi-DPC,2002.04.02
                {
                    bLinkMask[k] = TRUE;
                    nLinkCnt--;
                    continue;
                }

                //+++BEGIN+++ Added by xxb, for SS7支持发送SLTM,2004.02.06
                if ((SIO_SNT | (SInfo.ucSubService << 4)) == pMsu->ucMsgBuf[0])// modify by xxb, for Ss7子业务字段可配置,2005.02.28
                {
                    pSntHead = (PSNT_HEAD)pMsu->ucMsgBuf;

                    if (SNT_SLTM == pSntHead->ucH1H0)
                    {
                        pL->dwSLTMCount++;

                        if (pL->dwSLTMCount > 3 && !pL->ucSLTM_NoAckErr)
                        {
                            pL->ucSLTM_NoAckErr = 1;
                            ErrMsg.ucType = SLTM_NOACK_ERR;
                            ErrMsg.ucPara = pSntHead->ucSlc;
                            ErrMsg.ucMsu[0] = pL->ucSLTM_NoAckErr;
                            FIFOPush(&Q_MsgSpy, 0, TCPHEAD + sizeof(UCHAR), (PUCHAR)(&ErrMsg));
                        }
                    }
                }

                //+++END+++ Added by xxb, for SS7支持发送SLTM,2004.02.06

                TransformSp24ToSp14(pTempMsu, pMsu);
            }
            else
            {
                if (Mtp3ReadL3ToL2Msu(pL->nIndexInSet, pMsu, pL->nLinkSetNo) != 1) // appended by cxg for multi-DPC,2002.04.02
                {
                    bLinkMask[k] = TRUE;
                    nLinkCnt--;
                    continue;
                }

                //+++BEGIN+++ Added by xxb, for SS7支持发送SLTM,2004.02.06
                if ((SIO_SNT | (SInfo.ucSubService << 4)) == pMsu->ucMsgBuf[0])// modify by xxb, for Ss7子业务字段可配置,2005.02.28
                {
                    pSntHead = (PSNT_HEAD)pMsu->ucMsgBuf;

                    if (SNT_SLTM == pSntHead->ucH1H0)
                    {
                        pL->dwSLTMCount++;

                        if (pL->dwSLTMCount > 3 && !pL->ucSLTM_NoAckErr)
                        {
                            pL->ucSLTM_NoAckErr = 1;
                            ErrMsg.ucType = SLTM_NOACK_ERR;
                            ErrMsg.ucPara = pSntHead->ucSlc;
                            ErrMsg.ucMsu[0] = pL->ucSLTM_NoAckErr;
                            FIFOPush(&Q_MsgSpy, 0, TCPHEAD + sizeof(UCHAR), (PUCHAR)(&ErrMsg));
                        }
                    }
                }

                //+++END+++ Added by xxb, for SS7支持发送SLTM,2004.02.06
            }

            //++End++added by ouyang for Ss7支持14点码,2003.10.21

            TcpMsg.ucType = MTP3_MsuFromL3ToL2;

            TcpMsg.ucPara = pL->ucLocalPcmNo;

            if (pC->bUseMMF) MMFServerSendMsg(pL->ucIpId, TCPHEAD + sizeof(WORD) + pMsu->wLength, (PUCHAR)(&TcpMsg));
            else            TCPServerSendMsg(pL->ucIpId, TCPHEAD + sizeof(WORD) + pMsu->wLength, (PUCHAR)(&TcpMsg));

            if (SInfo.bEnDisplayL32Msu) FIFOPush(&Q_MsgSpy, k, TCPHEAD + sizeof(WORD) + pMsu->wLength, (PUCHAR)(&TcpMsg));

            pL->dwSendMsuCnt++;  //更新显示消息计数器

            wTotL2Msu[k]++;

            pC->wTcpFreeItem--;

            if (wTotL2Msu[k] >= MAX_L2MsuCnt || // appended by cxg for multi-DPC,2002.04.02
                    pC->wTcpFreeItem < MIN_FREE_TCP_ITEM)    // appended by cxg for multi-DPC,2002.04.02
            {         // appended by cxg for multi-DPC,2002.04.02
                return pC->wTcpFreeItem;  // appended by cxg for multi-DPC,2002.04.02
            }         // appended by cxg for multi-DPC,2002.04.02
        }//end of for(k=0; k<(UCHAR)nMaxPcm; k++)
    }

    return pC->wTcpFreeItem; // appended by cxg for multi-DPC,2002.04.02
}



// 函数功能：
//  发送S4-QUEUE 中的MSU
// 注意事项：
//  当满足下列条件时本函数结束：
//  (1) 发送S4T-MSU总数达到MAX_L4MSUITEM
//  (2) TCPIP发送缓冲区条数满，即pC->wTcpFreeItem=0
//  (3) 队列Q_S4T空
//void TransferS4TToTcpip(PSS7CLIENT pC) // masked by cxg for multi-DPC,2002.04.02
WORD TransferS4TToTcpip(PSS7CLIENT pC)  // appended by cxg for multi-DPC,2002.04.02
{
    // appended by cxg for multi-DPC,2002.04.02 ++++START++++

    //UCHAR uc, ucPara, ucDpcCnt=SInfo.ucMaxDpc, *pUc;//masked by xxb, for 准直联BUG,2005.07.11
    UCHAR uc, ucPara, ucDpcCnt = SInfo.ucMaxUP_Dpc;//added by xxb, for 准直联BUG,2005.07.11
    UCHAR pUc[TCPIPMSGLEN];
    WORD wLen, wTotItem = 0;
    BOOL bMask[MAX_DPC];

//printf("@ %s,%d\n",__FUNCTION__,__LINE__);
    //for(uc=0; uc<SInfo.ucMaxDpc; uc++) bMask[uc] = FALSE; //masked by xxb, for 准直联BUG,2005.07.11

    for (uc = 0; uc < SInfo.ucMaxUP_Dpc; uc++) bMask[uc] = FALSE; //added by xxb, for 准直联BUG,2005.07.11

    while (ucDpcCnt)
    {
        //for(uc=0; uc<SInfo.ucMaxDpc; uc++)//masked by xxb, for 准直联BUG,2005.07.11
        for (uc = 0; uc < SInfo.ucMaxUP_Dpc; uc++)//added by xxb, for 准直联BUG,2005.07.11
        {
            if (bMask[uc]) continue;

            if (!(wLen = FIFOPop(&pC->Q_S4T[uc], &ucPara, pUc))) // 队列空
            {
                bMask[uc] = TRUE;
                ucDpcCnt--;
                continue;
            }
			
            if (pC->bUseMMF) MMFServerSendMsg(pC->ucIpId, wLen, pUc);
            else            TCPServerSendMsg(pC->ucIpId, wLen, pUc);

            pC->wTcpFreeItem--;

            wTotItem++;

            if (pC->wTcpFreeItem < MIN_FREE_TCP_ITEM || // TCPIP发送缓冲区满
                    wTotItem >= MAX_L4MSUITEM) // 已经到达最大发送条数限制
            {
                return pC->wTcpFreeItem;
            }
        }//end of for(uc=0; uc<SInfo.ucMaxUP_Dpc; uc++)
    }

    return pC->wTcpFreeItem; // appended by cxg for multi-DPC,2002.04.02

    // appended by cxg for multi-DPC,2002.04.02 ++++END++++
}

void ToMonitor(UCHAR ucMsgType, UCHAR ucIpId, UCHAR ucPara)
{
    TCP_MSG TcpMsg;

    TcpMsg.ucType   = ucMsgType;
    TcpMsg.ucPara   = ucPara;
    FIFOPush(&Q_MsgSpy, ucIpId, TCPHEAD, (PUCHAR)(&TcpMsg));
}


//更新MTP3状态
void UpdateMtp3State()
{
    BOOL  bMtp3OK;
    UCHAR  uc;
    int   n;
    PDPC  pD;
    PLINKSET pLS;

    for (uc = 0; uc < SInfo.ucMaxLinkSet; uc++)
    {
        pLS = &LinkSet[uc];

        bMtp3OK = Mtp3GetLinkSetUsable((LONG)uc);

        if (pLS->bMtp3OK != bMtp3OK)
        {
            pLS->bMtp3OK = bMtp3OK;

            //刷新监视程序中链路组的状态
            ToMonitor(pLS->bMtp3OK ? SERVER_MTP3OK : SERVER_MTP3Unusuable, 0, uc);
        }
    }

    for (uc = 0; uc < SInfo.ucMaxDpc; uc++)
    {
        pD = &DpcList[uc];

        pD->bMtp3StateChanged = FALSE; //added by ouyang for 多opc,2004.7.5

        bMtp3OK = FALSE;

        for (n = 0; n < pD->nMaxRouter; n++)
        {
            pLS = &LinkSet[pD->nLinkSetNo[n]];

            if ((bMtp3OK = pLS->bMtp3OK)) break;
        }

        if (pD->bMtp3OK != bMtp3OK)
        {
            pD->bMtp3OK = bMtp3OK;
            pD->bMtp3StateChanged = TRUE;

            //刷新监视程序中DPC的状态
            ToMonitor(pD->bMtp3OK ? SERVER_MTP3OK : SERVER_MTP3Unusuable, 1, uc);
        }
    }
}


//流量控制：客户端L4发送控制
void CheckL4SendFlowCtrl()
{
    DWORD dwFreeBytes;
    UCHAR k, u, ucType;
    BOOL bEnL4SendMsu;
    BOOL bDpcEnL4SendMsuChanged = FALSE;//added by xxb,for 准直联部分SP电路复原不成功,2005.10.31

    PDPC p;

    for (u = 0; u < SInfo.ucMaxDpc; u++)
    {
        p = &DpcList[u];

        dwFreeBytes = (DWORD)Mtp3GetL43FreeBytes(DpcList[u].nLinkSetNo[0]);

        if ((p->bEnL4SendMsu && dwFreeBytes < MTP3_L43_DISABLE)  ||
                (!p->bEnL4SendMsu && dwFreeBytes > MTP3_L43_ENABLE))
        {
            p->bEnL4SendMsu = !p->bEnL4SendMsu;
            bDpcEnL4SendMsuChanged = TRUE; //added by xxb,for 准直联部分SP电路复原不成功,2005.10.31
        }
    }

    if (bDpcEnL4SendMsuChanged) //added by xxb,for 准直联部分SP电路复原不成功,2005.10.31
    {
        for (u = 0; u < SInfo.ucMaxUP_Dpc; u++)
        {
            bEnL4SendMsu = FALSE;
            p = &UP_DpcList[u];

            if (DpcList[UP_DpcList[u].nSTPDpc[0]].bEnL4SendMsu)
                bEnL4SendMsu = TRUE;

            if (UP_DpcList[u].nSTPDpc[1] != -1)
            {
                if (DpcList[UP_DpcList[u].nSTPDpc[1]].bEnL4SendMsu)
                    bEnL4SendMsu = TRUE;
            }

            if (bEnL4SendMsu != p->bEnL4SendMsu)
            {
                ucType = bEnL4SendMsu ? SERVER_EnableL4SendMsu : SERVER_DisableL4SendMsu;
                p->bEnL4SendMsu = bEnL4SendMsu;//added by xxb,for 准直联部分SP电路复原不成功,2005.10.31

                for (k = 0; k < SInfo.ucMaxClient; k++)
                {
                    if (!Client[k].bActive) continue;

                    SndCmdToClnt(k, ucType, u);

                    ToMonitor(ucType, k, u);

                    //p->bEnL4SendMsu = bEnL4SendMsu;//masked by xxb,for 准直联部分SP电路复原不成功,2005.10.31
                }
            }
        } //end of for(u=0; u<SInfo.ucMaxUP_Dpc; u++)
    } //end of if (bDpcEnL4SendMsuChanged)
}

//流量控制：硬件层L2发送控制
void CheckL2SendFlowCtrl()
{
    UCHAR  ucType;
    int   k;
    PSS7LINK pL;
    WORD  wFreeSpace;

    for (k = 0; k < SInfo.nMaxSs7Link; k++)
    {
        pL = &Ss7Link[k];
        wFreeSpace = (WORD) Mtp3GetL23RFreeBytes(pL->nIndexInSet, pL->nLinkSetNo); // appended by cxg for multi-DPC,2002.04.02

        if ((pL->bEnL2SendMsu && wFreeSpace < MTP3_L23R_DISABLE) ||
                (!pL->bEnL2SendMsu && wFreeSpace > MTP3_L23R_ENABLE))
        {
            pL->bEnL2SendMsu = !pL->bEnL2SendMsu;

            ucType = pL->bEnL2SendMsu ? SERVER_EnableL2SendMsu : SERVER_DisableL2SendMsu;
            SndCmdToClnt(pL->ucIpId, ucType, pL->ucLocalPcmNo);

            ToMonitor(ucType, pL->ucIpId, pL->ucLocalPcmNo);  //显示流控信息
        }
    }
}


VOID CALLBACK OnSs7Timer(UINT uID, UINT uMsg, DWORD dwUser, DWORD dw1, DWORD dw2)
{
    UCHAR  k;
    PSS7CLIENT  pC;
    TCP_MSG  TcpMsg;
    DWORD  *p;

    QueryTcpipFreeSendItem();

    // 服务器与客户端连接同步.

    if (usConnectSync == 0)
    {
        for (k = 0; k < SInfo.ucMaxClient; k++)
        {
            pC = &Client[k];

            if (pC->ucState == SC_CONNECTED || pC->ucState == SC_ACTIVE)
            {
                //SndCmdToClnt(k, CONNECT_Sync, 0);
                TcpMsg.ucType = CONNECT_Sync;
                TcpMsg.ucPara = 0;
                p = (DWORD *)TcpMsg.ucMsu;
                *p = GetTickCount();

                if (pC->wTcpFreeItem)
                {
                    if (pC->bUseMMF) MMFServerSendMsg(pC->ucIpId, TCPHEAD + sizeof(DWORD), (PUCHAR)(&TcpMsg));
                    else            TCPServerSendMsg(pC->ucIpId, TCPHEAD + sizeof(DWORD), (PUCHAR)(&TcpMsg));

                    pC->wTcpFreeItem--;
                }
                else
                {
					;//没有空闲空间了，同步消息就不发了。因为现在ss7server已经非常繁忙，暂停客户端同步判断机制，以免忙上加忙！
					//这是一种策略，让网关链路真正稳定！
                }
            }
        }
    }

    usConnectSync++;

    usConnectSync &= 0x7f;  // 128 * 8ms = 1024ms.

// UpdateTcpipRcvBufInfo();      //更新监视程序TCPIP接收缓冲区 // masked by cxg for multi-DPC,2002.04.02

    OnSrvrEvnt(E_TIMER, 0, NULL);
	
    if (SInfo.bDblGtwy)
        ONGW2Int();//added by ouyang 2002.10.15 for double gateway
    if(SInfo.bEnableLink)
		ONGW3Int();
	
    for (k = 0; k < SInfo.ucMaxClient; k++)
        OnClntEvnt(k, E_TIMER, 0, NULL);
	if(SInfo.bEnableLink)
	{
		g_dwCount++;
		if(g_dwCount > 1250)// 1250*8 = 10s
		{
			g_dwCount = 0;
			SInfo.bPeerMTP3OK = FALSE;
		}
	}

    if (bMMFServerStarted) MMFServerOnTimer(); // 执行TCPIP

    if (bTCPServerStarted) TCPServerOnTimer(); // 执行TCPIP
}

#ifdef OS_UNIX  //add by wy 2006-03-20 
void* OnSs7TimerThread(void* delayMS)
{
    int delayms = *(int*)delayMS;
    delayms = 1000 * delayms;

    for (;OnSs7TimerRunFlag;)
    {
        usleep(delayms);
        OnSs7Timer(0, 0, 0, 0, 0);

    }

    return NULL;
}

#endif



BOOL CheckServerCloseAck()
{
    UCHAR k;

    for (k = 0; k < SInfo.ucMaxClient; k++)
    {
        if (Client[k].ucSendServerCloseFlag == FLAG_WAIT_ACK)
            return FALSE;
    }

    return TRUE;
}

//************************************************************************************************
//本函数处理服务器中的客户端收到下列事件时的状态转移：
// SOCKET_CONNECTED:  // TCPIP事件：与GW2的SOCKET连接成功
// SOCKET_DISCONNECTED: // TCPIP事件：与GW2的SOCKET连接断开
// SOCKET_RCVMSG:   // TCPIP事件：收到MSG
// E_APP_SwitchCmd:  // 用户命令
// E_APP_ServerClose:  // 用户命令：关闭服务器
// E_TIMER:    // 定时器事件：每8毫秒一次
//服务器中的客户端可能的状态：
// SS_DetectGW:
// SS_SLAVE:
// SS_MASTER:
// SS_WAITACK_QuerySwitch:  //等待GW2应答“启动网关切换证实”消息
// SS_WAIT_PauseL4SendMsu:  //等待所有客户端停发L4消息
// SS_WAIT_Mtp3TxBufEmpty:  //等待MTP3的发送缓冲区L43、L32 为空
// SS_WAIT_PauseLink:   //所有信令链路暂停
// SS_WAIT_Mtp3RxBufEmpty:  //等待本机MTP3的L23、L34发送缓冲区为空
// SS_WAIT_ClntRxPathEmpty: //等待L34→TCPIP→C4R通路上的所有缓冲区为空
// SS_WAIT_CloseServerAck:  //等待客户端应答“服务器关闭证实”消息

//************************************************************************************************
BOOL OnSrvrEvnt(WORD wEvent, WORD wLen, PVOID pvMsg)
{
    UCHAR  uc, k;
    //PTCP_MSG pTcpMsg = (PTCP_MSG) pvMsg;

    switch (wEvent)
    {

    case E_TIMER:  // 定时器事件：每8毫秒一次

        if (SInfo.bMaster) CheckL4SendFlowCtrl(); //流量控制：客户端L4发送控制

        if (SInfo.bMaster) CheckL2SendFlowCtrl(); //流量控制：硬件层L2发送控制
		
        WriteLinkStatusFromS2ToMtp3(); // 将S2队列中链路状态写入MTP3

        for (uc = 0; uc < SInfo.ucMaxLinkSet; uc++) Mtp3OnTimer((LONG)uc);

        UpdateMtp3State();    // 更新MTP3状态

        //  GetS4TFreeBytes();    // 取得各S4T缓冲区中剩余字节数 // masked by cxg for multi-DPC,2002.04.02
        if (SInfo.bMaster)
        {
            ReadTUPMsuToS4T();   // 将MTP3中TUP 缓冲区中消息转存到S4[IpId]
            ReadISUPMsuToS4Queue();   // 将MTP3中ISUP缓冲区中消息转存到S4[IpId]
            ReadSCCPMsuToS4Queue();   // 将MTP3中SCCP缓冲区中消息转存到S4[IpId]
            ReadDUP1MsuToS4Queue();   // 将MTP3中DUP1缓冲区中消息转存到S4[IpId]
            ReadDUP2MsuToS4Queue();   // 将MTP3中DUP2缓冲区中消息转存到S4[IpId]
        }

        break;

    case E_APP_ServerClose:  // 用户命令：关闭服务器

        switch (SInfo.ucState)
        {
        case SS_MASTER:

            for (k = 0; k < SInfo.ucMaxClient; k++)    // 向所有客户端发送“关闭服务器”消息
                OnClntEvnt(k, E_APP_ServerClose, 0, NULL);

            break;

            /*
              default:
              SaveGwEvent(SInfo.ucState, wEvent, SInfo.ucState);
              return FALSE;
             */
        }

        break;

    default:
        wsprintf(szDbgVw, "<Ss7S@OnSrvrEvnt> ERROR: Undefined event=%d", wEvent);
		debug_print(LOG_ERR,szDbgVw);
//        OutputDebugString(szDbgVw);
        break;
    }

    return TRUE;
}


//将MTP3状态通知客户端驱动程序
//void SendMtp3StatusToClient(PSS7CLIENT pC)//masked by ouyang for 多客户端问题,2004.1.12
void SendMtp3StatusToClient(PSS7CLIENT pC, BOOL bTrySend)//added by ouyang for 多客户端问题,2004.1.12
{
    //+++BEGIN+++ Masked by xxb,for beijing stp,2003.9.12
    /*
       UCHAR uc;
       for(uc=0; uc<SInfo.ucMaxDpc; uc++)
       {
       if (DpcList[uc].bMtp3StateChanged ) //append by xxb,2003.06.11
       {
       SndCmdToClnt(pC->ucIpId,
       DpcList[uc].bMtp3OK ? SERVER_MTP3OK : SERVER_MTP3Unusuable,
       uc);
       DpcList[uc].bMtp3StateChanged = FALSE;
       }
       }
     */
    //+++END+++ Masked by xxb,for beijing stp,2003.9.12

    //+++BEGIN+++ Appended by xxb,for beijing stp,2003.9.12
    UCHAR uc;
    int nMtp3StateChanged;
	TCP_MSG  TcpMsg;

    for (uc = 0, nMtp3StateChanged = 0; uc < SInfo.ucMaxDpc; uc++)
    {
        // if (DpcList[uc].bMtp3StateChanged || //append by xxb,2003.06.11
        //  bTrySend ) //added by ouyang for 多客户端问题,2004.1.12
        {//masked by liuby for 双网关 05.2.1
            nMtp3StateChanged++;
            //DpcList[uc].bMtp3StateChanged = FALSE;//masked by ouyang for 多opc,2004.7.5
        }
    }

    BOOL lbMtp3OK = FALSE;

    if (nMtp3StateChanged > 0)
    {
        /*
           for(uc=0; uc<SInfo.ucMaxDpc; uc++)
           {
           if(DpcList[uc].bMtp3OK) lbMtp3OK = TRUE;
           }
         */

        for (uc = 0; uc < SInfo.ucMaxUP_Dpc; uc++)
        {
            lbMtp3OK = FALSE;

            if (DpcList[UP_DpcList[uc].nSTPDpc[0]].bMtp3OK) lbMtp3OK = TRUE;
            else if (UP_DpcList[uc].nSTPDpc[1] != -1)
            {
                if (DpcList[UP_DpcList[uc].nSTPDpc[1]].bMtp3OK) lbMtp3OK = TRUE;
            }
			
			if(SInfo.bEnableLink && Ss7Link[0].OldMtp2Status.Link_Status!= 0)
			{
				TcpMsg.ucType = SERVER_MTP2LinkStatus;
				TcpMsg.ucPara = lbMtp3OK;
            	GW3TCPSendMSG(0,TCPHEAD, (PUCHAR)&TcpMsg);
			}
			if(SInfo.bEnableLink && SInfo.bPeerMTP3OK)
			{
				lbMtp3OK=TRUE;
			}

            //if(UP_DpcList[uc].bMtp3OK != lbMtp3OK
            // ||bTrySend ) //added by xxb for 多客户端问题,2004.03.24
            {
                SndCmdToClnt(pC->ucIpId,
                             lbMtp3OK ? SERVER_MTP3OK : SERVER_MTP3Unusuable,
                             uc);
                UP_DpcList[uc].bMtp3OK = lbMtp3OK;
            }
        }
    }//endif.

    //+++END+++ Appended by xxb,for beijing stp,2003.9.12
}


UCHAR GetNextState(PSS7CLIENT pC)
{
    pC->ucSendMsgType = GW_NULL;

    switch (pC->ucSendMsgType)
    {
    case GW_PauseL4SendMsu:    return SC_WAIT_PauseL4SendMsuAck;
    case GW_TestClntRxPathEmpty:  return SC_WAIT_TestClntRxPathEmptyAck;
    case GW_PauseSs7Link:    return SC_WAIT_PauseSs7LinkAck;
    case GW_Switch:
    case GW_EmrgSwitch:     return SC_WAIT_SwitchAck;
    }

    return pC->ucState;
}

//流量控制：TCPIP接收缓冲区控制
void FCClientTcpipSend(PSS7CLIENT pC)
{
    WORD  wFreeBytes;
    TCP_MSG  TcpMsg;

    if (pC->bUseMMF) wFreeBytes = MMFServerQueryRcvFreeSpace(pC->ucIpId);
    else            wFreeBytes = TCPServerQueryRcvFreeSpace(pC->ucIpId);

    if (pC->bEnTcpipClientSend && wFreeBytes < MAX_TCPIP_RCV_QUEUE*2 / 3)
    {
        pC->bEnTcpipClientSend = FALSE;

        TcpMsg.ucType = SERVER_DisableClientTcpipSend;
        FIFOPush(&pC->Q_S4SysCmd, pC->ucIpId, TCPHEAD, (PUCHAR)(&TcpMsg));

        FIFOPush(&Q_MsgSpy, pC->ucIpId, TCPHEAD, (PUCHAR)(&TcpMsg));
    }
    else if (!pC->bEnTcpipClientSend && wFreeBytes > MAX_TCPIP_RCV_QUEUE*4 / 5)
    {
        pC->bEnTcpipClientSend = TRUE;

        TcpMsg.ucType = SERVER_EnableClientTcpipSend;
        FIFOPush(&pC->Q_S4SysCmd, pC->ucIpId, TCPHEAD, (PUCHAR)(&TcpMsg));

        FIFOPush(&Q_MsgSpy, pC->ucIpId, TCPHEAD, (PUCHAR)(&TcpMsg));
    }
}


void QueryTcpipFreeSendItem()
{
    UCHAR  k;
    PSS7CLIENT pC;

    for (k = 0; k < SInfo.ucMaxClient; k++)
    {
        pC = &Client[k];

        if (pC->ucState == SC_DISCONNECTED) pC->wTcpFreeItem = 0;
        else if (pC->bUseMMF)               pC->wTcpFreeItem = MMFServerQueryFreeSendItem(k);
        else                               pC->wTcpFreeItem = TCPServerQueryFreeSendItem(k);
    }
}

// 发送S4-CMD缓冲区中的命令到TCPIP
//void TransferS4CmdToTcpip(PSS7CLIENT pC) // masked by cxg for multi-DPC,2002.04.02
WORD TransferS4CmdToTcpip(PSS7CLIENT pC) // appended by cxg for multi-DPC,2002.04.02
{
    UCHAR  t;
    WORD  wLen;
    UCHAR  pUc[TCPIPMSGLEN];

    if (pC->wTcpFreeItem < MIN_FREE_TCP_ITEM*5)
    {
        if (bDVSrvrProc)
        {
            wsprintf(szDbgVw, "<Ss7S@TransferS4CmdToTcpip>: tcpip-buffer to C@%hu full!", pC->ucIpId);
			debug_print(LOG_INFO,szDbgVw);
//            OutputDebugString(szDbgVw);
        }

        return pC->wTcpFreeItem;
    }

	int k;
//	printf("@ %s,%d\n",__FUNCTION__,__LINE__);
    while (wLen = FIFOPop(&pC->Q_S4SysCmd, &t, pUc))
    {
  /*  	printf("@@@ wLen:%d\n",wLen);
    	for(k=0;k<wLen;k++){
    		printf("%x ",pUc[k]);
		}
		printf("\n@@@\n");*/
        if (pC->bUseMMF) MMFServerSendMsg(pC->ucIpId, wLen, pUc);
        else            TCPServerSendMsg(pC->ucIpId, wLen, pUc);

        if (--pC->wTcpFreeItem < MIN_FREE_TCP_ITEM*5)	break;
    }

    return pC->wTcpFreeItem;    // appended by cxg for multi-DPC,2002.04.02
}

UCHAR ValidateSs7Link(UCHAR ucIpId, PTCP_MSG pTcpMsg)
{
    int   j;
    PSS7LINK pL;

    for (j = 0; j < SInfo.nMaxSs7Link; j++)
    {
        pL = &Ss7Link[j];

        if (pL->ucIpId == ucIpId && pL->ucLocalPcmNo == pTcpMsg->ucPara)
        {
            if (bDVSrvrProc)
            {
                switch (pTcpMsg->ucType)
                {
                case SS7LNK_LinkReady:
                case SS7LNK_LinkExit:
                case SS7LNK_DisableMtp3SendL2Msu:
                case SS7LNK_EnableMtp3SendL2Msu:
                    wsprintf(szDbgVw, "<Ss7S@OnClntEvnt>: rcv \"%s\" on Link[%hu] from C@%d",
                             MsgToS(pTcpMsg->ucType, szDbgVw0),
                             pTcpMsg->ucPara,
                             ucIpId);
					debug_print(LOG_INFO,szDbgVw);
//                    OutputDebugString(szDbgVw);
                    break;

                case SS7LNK_L2ToL3RcvMSU:
                case SS7LNK_L2ToL3ChoMSU:
                    break;

                case SS7LNK_L2StatusToL3:
                case SS7LNK_Ss7LinkSync:
                default:
                    break;
                }
            }

            if (pL->nIndexInSet == -1 || pL->nLinkSetNo == -1 || LinkSet[pL->nLinkSetNo].nDpcIndex == -1)
            {
                ToMonitor(MNTR_RcvMsgOnUndefinedLink, ucIpId, pTcpMsg->ucPara);
                return UNDEFINED_SS7LINKID;
            }

            return j;
        }
    }

    ToMonitor(MNTR_RcvMsgOnUndefinedLink, ucIpId, pTcpMsg->ucPara);

    return UNDEFINED_SS7LINKID;
}

// appended by cxg for multi-DPC,2002.04.02 ++++START++++

BOOL ValidateDpcIndex(UCHAR ucIpId, PTCP_MSG pTcpMsg)
{
    //if( pTcpMsg->ucPara >= SInfo.ucMaxDpc )
    if (pTcpMsg->ucPara >= SInfo.ucMaxUP_Dpc)
    {
        MsgToS(pTcpMsg->ucType, szDbgVw0);
        wsprintf(szDbgVw, "<Ss7S@OnClntEvnt> ERROR: rcv message on undefined DPC[%d] frm C@%hu",
                 pTcpMsg->ucPara,
                 ucIpId);
		debug_print(LOG_ERR,szDbgVw);
//        OutputDebugString(szDbgVw);
        return FALSE;
    }

    return TRUE;
}

// appended by cxg for multi-DPC,2002.04.02 ++++END++++

int WINAPI OnLinkUnregistered(int nLinkNumInSet, int nLinkSetNo)
{
    PSS7LINK pL = &Ss7Link[ LinkSet[nLinkSetNo].nArSs7LinkIndex[nLinkNumInSet] ];

    SndCmdToClnt(pL->ucIpId, SERVER_LinkLogoutAck,  pL->ucLocalPcmNo); //发送"链路注销证实"消息

    LinkSet[nLinkSetNo].nOkLinkCnt --;  //add by wangjiang for cPCI 2003.4.23

    //+++begin+++ unmasked by xxb, for 双网关263故障, 2005.06.27
    pL->bActive    = FALSE; //masked by wangjiang for cPCI 2003.4.23
    pL->bEnTxL2Msu = FALSE; //masked by wangjiang for cPCI 2003.4.23
	pL->bOpcDpcGot = FALSE;
    //+++end+++ unmasked by xxb, for 双网关263故障, 2005.06.27

    //+++begin+++ masked by xxb, for 双网关263故障, 2005.06.27
    /*
     //add by wangjiang for cPCI 2003.4.23---begin
     if((LinkSet[nLinkSetNo].nMaxLink == 2)
      && (LinkSet[nLinkSetNo].nOkLinkCnt ==1)) //双链路，退出一条时（SSM退出，拔卡）
     {
      pL->bChangingOver = TRUE;
     }
     else if((LinkSet[nLinkSetNo].nMaxLink == 2)
      && (LinkSet[nLinkSetNo].nOkLinkCnt ==0)) //双链路，SSM退出时，复位各个标记
     {
      LINKSET * pLS = &LinkSet[nLinkSetNo];
      for(int j=0; j<pLS->nMaxLink; j++)
      {
       PSS7LINK pSs7Link = &Ss7Link[pLS->nArSs7LinkIndex[j]];
       pSs7Link->bActive   = FALSE;
       pSs7Link->bEnTxL2Msu = FALSE;
       pSs7Link->bChangingOver = FALSE;
      }
     }
     else
     {
      pL->bActive    = FALSE;
      pL->bEnTxL2Msu = FALSE;
     }
     //add by wangjiang for cPCI 2003.4.23---end
     //+++end+++ masked by xxb, for 双网关263故障, 2005.06.27
    */
    return 0;
}

//************************************************************************************************
//本函数处理服务器中的客户端收到下列事件时的状态转移：
// SOCKET_CONNECTED:   // TCPIP事件：与客户端的SOCKET连接成功
// SOCKET_DISCONNECTED:  // TCPIP事件：与客户端的SOCKET连接断开
// SOCKET_RCVMSG:    // TCPIP事件：与客户端的SOCKET连接断开
// E_TIMER:     // 定时器事件：每8毫秒一次
// E_GW_PauseL4SendMsu:  // 网关命令：PauseL4SendMsu
// E_GW_TestClntRxPathEmpty: // 网关命令：TestClntRxPathEmpty
// E_GW_PauseSs7Link:   // 网关命令：PauseSs7Link
// E_GW_Switch:    // 网关命令：Switch 消息
// E_GW_EmrgSwitch:   // 网关命令：EmgSwitch 消息

//服务器中的客户端可能的状态：
// SC_DISCONNECTED:
// SC_CONNECTED:
// SC_ACTIVE:
// SC_WAIT_PauseL4SendMsuAck:
// SC_WAIT_TestClntRxPathEmptyAck:
// SC_WAIT_PauseSs7LinkAck:
// SC_WAIT_SwitchAck:

//当ucIpId为0x7f的时候是双网关之间的事件处理

//************************************************************************************************
BOOL OnClntEvnt(UCHAR ucIpId, WORD wEvent, WORD wLen, PVOID pvMsg)
{
    UCHAR   uc;
    int    j;
	PTCP_MSG  pTcpMsg;
	PMSU   pMsu;
	if(pvMsg){
    	  pTcpMsg = (PTCP_MSG) pvMsg;
    	  pMsu    = (PMSU)(pTcpMsg->ucMsu);
	}
	else{
		pTcpMsg = NULL;
		pMsu = NULL;
	}
    MSU             TempMsu;
    PMSU   pTempMsu    = (PMSU) & TempMsu;

    // PMSU_HEAD  pSs7Head;  // masked by cxg for multi-DPC,2002.04.02
    PSS7CLIENT  pC;
    PSS7LINK  pL;
    PMTP2_STATUS pCurS, pOldS;
    TCP_MSG   TcpMsg;
    char str[100];
    UCHAR i;
    MTP2_STATUS  Mtp2Stat;// append by xxb,for 服务器与客户端连接同步,2003.06.24

    WORD wCic;
    LONG lDpcIndex;
    int  n, nSTPIndex;

	int		k = 0;					//added by fw for SC-4491, 2010.5.14
	BOOL	bOpcDpcGetted = FALSE;	//added by fw for SC-4491, 2010.5.14

    //added by ouyang 2002.10.15
    //双网关的消息事件处理

	if (ucIpId == LINK_IPID)
    {
        if (SInfo.bEnableLink)
        {
            OnGW2Evnt(wEvent, wLen, pvMsg);
            return TRUE;
        } 
		else
			return FALSE;
	}

    if (ucIpId == SERVER_IPID)
    {
        if (SInfo.bDblGtwy)
        {
            OnGW2Evnt(wEvent, wLen, pvMsg);
            return TRUE;
        }
        else
            return FALSE;
    }

    if (ucIpId >= SInfo.ucMaxClient) //ERROR
    {
        wsprintf(szDbgVw, "<Ss7S@OnClntEvnt> ERROR: called by invalid IpId=%d, operation ignored!", ucIpId);
		debug_print(LOG_ERR,szDbgVw);
//        OutputDebugString(szDbgVw);
        return TRUE;
    }

    pC = &Client[ucIpId];


    switch (wEvent)
    {
    case E_TIMER:

        switch (pC->ucState)
        {
        case SC_CONNECTED:
            //if(SInfo.bMaster)
            TransferS4CmdToTcpip(pC); // 发送S4-CMD缓冲区中的命令到TCPIP
            break;

        case SC_ACTIVE:

            //masked by ouyang for 多客户端问题,2004.1.12
            //if(SInfo.bMaster) SendMtp3StatusToClient(pC);  //将MTP3状态通知客户端驱动程序

            //added by ouyang for 多客户端问题,2004.1.12

            if (SInfo.bMaster) SendMtp3StatusToClient(pC, FALSE);  //将MTP3状态通知客户端驱动程序

            FCClientTcpipSend(pC);     // 流量控制：TCPIP接收缓冲区控制

            // appended by cxg for multi-DPC,2002.04.02 ++++START++++
            // if(SInfo.bMaster)
            if (!TransferS4CmdToTcpip(pC)) break; // 发送S4-CMD缓冲区中的命令到TCPIP

            if (SInfo.bMaster)
            {
                if (!TransferL32CmdToTcpip(pC)) break; // 发送MTP3中链路命令到TCPIP (MTP3 ==> MTP2)

                if (!TransferL32MsuToTcpip(pC)) break; // 发送MTP3中L2-MSU到TCPIP (MTP3 ==> MTP2)

                if (!TransferS4TToTcpip(pC)) break; // 发送S4-QUEUE 中的MSU
            }

            // appended by cxg for multi-DPC,2002.04.02 ++++END++++
            break;

        default:
            break;
        }

        break;

    case SOCKET_CONNECTED:   // TCPIP事件：与客户端的SOCKET连接成功
        //  if(pC->ucState == SC_DISCONNECTED) //masked by liuby for 双网关 05.2.1
        //  {
        if (bDVSrvrProc) DVClntEvnt(ucIpId, wEvent, pC->ucState, SC_CONNECTED, TRUE);

        pC->ucState = SC_CONNECTED;

        //  }
        //  else DVClntEvnt(ucIpId, wEvent, pC->ucState, 0xff, FALSE);
        break;

    case SOCKET_DISCONNECTED:  // TCPIP事件：与客户端的SOCKET连接断开
        //+++BEGIN+++ append by xxb,for 服务器与客户端连接同步,2003.06.24
        if (SC_ACTIVE == pC->ucState || SC_CONNECTED == pC->ucState)
            for (j = 0; j < SInfo.nMaxSs7Link; j++)
            {
                pL = &Ss7Link[j];

                if (!pL->bActive) continue;

                if (pL->ucIpId == ucIpId)
                {
                    memset(&Mtp2Stat, 0, sizeof(MTP2_STATUS));
                    Mtp2Stat.Link_Status = 1;
                    pCurS = &Mtp2Stat;
                    pOldS = &pL->OldMtp2Status;
                    pL->wCurFSN = pCurS->CFSN;

                    if (pCurS->Link_Status       != pOldS->Link_Status  ||
                            pCurS->L2_Obstacle           != pOldS->L2_Obstacle  ||
                            pCurS->Poc_Obstacle          != pOldS->Poc_Obstacle  ||
                            pCurS->LSC_Link_Error        != pOldS->LSC_Link_Error ||
                            pCurS->Change_Move_Completed != pOldS->Change_Move_Completed)
                    {
                        FIFOPush(&pL->Q_L2Status, j, sizeof(MTP2_STATUS), &Mtp2Stat);
                        //FIFOPush(&Q_MsgSpy, j, wLen, (PUCHAR)pTcpMsg);

                        // appended by cxg for multi-DPC,2002.04.02 ++++START++++

                        if (pCurS->Link_Status != pOldS->Link_Status)
                        {
                            TcpMsg.ucType = MNTR_LinkStatusChange;
                            TcpMsg.ucPara = (UCHAR)pCurS->Link_Status;
                            FIFOPush(&Q_MsgSpy, j, TCPHEAD, (PUCHAR)(&TcpMsg));

                            if (pCurS->Link_Status == 5 || pOldS->Link_Status == 5)
                            {
                                PLINKSET pLS = &LinkSet[pL->nLinkSetNo];

                                if (pCurS->Link_Status == 5)
                                {
                                    pL->bMtp3OK = TRUE;
                                    SInfo.ucMaxSs7LinkOkCnt++;
                                }
                                else
                                {
                                    pL->bMtp3OK = FALSE;
                                    SInfo.ucMaxSs7LinkOkCnt--;
                                }
                            }
                        }

                        // appended by cxg for multi-DPC,2002.04.02 ++++END++++

                        /*
                        //add by wangjiang for cPCI 2003.4.23---begin
                        if(pL->bChangingOver
                        && (pCurS->Change_Move_Completed == 0)
                        && (pOldS->Change_Move_Completed == 1) )
                        {
                        pL->bActive = FALSE;
                        pL->bEnTxL2Msu = FALSE;
                        pL->bChangingOver = FALSE;
                        }
                        //add by wangjiang for cPCI 2003.4.23---end
                         *///masked by liuby for 双网关 05.2.1

                        pOldS->Link_Status    = pCurS->Link_Status           ;

                        pOldS->L2_Obstacle    = pCurS->L2_Obstacle           ;

                        pOldS->Poc_Obstacle    = pCurS->Poc_Obstacle          ;

                        pOldS->LSC_Link_Error   = pCurS->LSC_Link_Error        ;

                        pOldS->Change_Move_Completed = pCurS->Change_Move_Completed ;
                    }

                    if (Mtp3LogoutLink(pL->nIndexInSet, pL->nLinkSetNo)) // appended by cxg for multi-DPC,2002.04.02
                    {
                        OnLinkUnregistered(pL->nIndexInSet, pL->nLinkSetNo); // appended by cxg for multi-DPC,2002.04.02
                    }
                }
            }

        //+++END+++ append by xxb,for 服务器与客户端连接同步,2003.06.24

        pC->bActive = FALSE;

        switch (pC->ucState)
        {
        case SC_CONNECTED:
        case SC_ACTIVE:

            if (bDVSrvrProc) DVClntEvnt(ucIpId, wEvent, pC->ucState, SC_DISCONNECTED, TRUE);

            for (uc = 0; uc < SInfo.ucMaxDpc; uc++) FIFOClear(&pC->Q_S4T[uc]); // appended by cxg for multi-DPC,2002.04.02

            //added by ouyang 2002.10.15
            FIFOClear(&pC->Q_S4SysCmd);
			ToMonitor(CLIENT_SsmExit,0,ucIpId+100);	//标记客户端是因为socket而断开
            pC->ucState = SC_DISCONNECTED;

            break;

        default:
            DVClntEvnt(ucIpId, wEvent, pC->ucState, 0xff, FALSE);

            break;
        }

        break;

    case SOCKET_RCVMSG:
        switch (pTcpMsg->ucType)
        {
		case SYSLOG_LEVEL_CHANGE:
			nSyslogLevel = pTcpMsg->ucPara;
			 FIFOPush(&Q_MsgSpy, 0, wLen, (PUCHAR)pTcpMsg);
			break;

		case MSU_RECORD_CONTROL:
			FIFOPush(&Q_MsgSpy,0,wLen,(PUCHAR)pTcpMsg);
			break;
		case WEB_DisplayL32Msu:
			FIFOPush(&Q_MsgSpy, 0, wLen, (PUCHAR)pTcpMsg);
			break;
		case WEB_DisplayL23Msu:
			FIFOPush(&Q_MsgSpy, 0, wLen, (PUCHAR)pTcpMsg);
			break;
		case WEB_ShowDPCOPC:
			FIFOPush(&Q_MsgSpy, 0, wLen, (PUCHAR)pTcpMsg);
			break;
		case WEB_ShowSNT:
			FIFOPush(&Q_MsgSpy, 0, wLen, (PUCHAR)pTcpMsg);
			break;
		case WEB_ShowSNM:
			FIFOPush(&Q_MsgSpy, 0, wLen, (PUCHAR)pTcpMsg);
			break;
		case WEB_AutoTranslate:
			FIFOPush(&Q_MsgSpy, 0, wLen, (PUCHAR)pTcpMsg);
			break;
            //+++BEGIN+++ Added by xxb,for SS7 客户端非法退出,通道不可用,2003.04.17
        case CLIENT_SsmReset:   // TCPIP事件：收到客户端“复位”消息

            if (pC->ucState == SC_ACTIVE)
            {
                pC->ucState = SC_CONNECTED;

                if (pC->bUseMMF && MMFServerClearSendBuf)
                {
                    MMFServerClearSendBuf(pC->ucIpId);
                }
            }

            break;

            //+++END+++ Added by xxb,for SS7 客户端非法退出,通道不可用,2003.04.17

        case CLIENT_SsmReady:   // TCPIP事件：收到客户端“注册”消息

            switch (pC->ucState)
            {
            case SC_CONNECTED:
                wsprintf(szDbgVw, "<Ss7S@OnClntEvnt> message: rcv \"CLIENT_Ready\" %d", ucIpId);
//                OutputDebugString(szDbgVw);
				debug_print(LOG_INFO,szDbgVw);

                if (bDVSrvrProc) DVClntRcvMsg(ucIpId, pTcpMsg->ucType, pC->ucState, 0xff, TRUE);

                pC->bActive = TRUE;

                //added by ouyang 2002.10.15 ---begin
                FIFOClear(&pC->Q_S4SysCmd);

                TcpMsg.ucType = SERVER_SsmReadyAck;

                TcpMsg.ucPara = 0xFF;

                // +++begin+++ modify by xxb, for Ss7子业务字段可配置,2005.02.28
                TcpMsg.ucMsu[0] = SInfo.ucSubService;

                if (pC->bUseMMF)MMFServerSendMsg(pC->ucIpId, sizeof(TCP_MSG_HEAD) + 1, (PUCHAR)(&TcpMsg));
                else TCPServerSendMsg(pC->ucIpId, sizeof(TCP_MSG_HEAD) + 1, (PUCHAR)&TcpMsg);

                // +++end+++ modify by xxb, for Ss7子业务字段可配置,2005.02.28
                // SndCmdToClnt(ucIpId, SERVER_SsmReadyAck, 0);

                if (SInfo.bDblGtwy)
                {
                    if (SInfo.bMaster)
                    {
                        TcpMsg.ucType = GW_Master;
                        wsprintf(str, "SS7Server@Send Master to client %d", pC->ucIpId);

                    }
                    else
                    {
                        TcpMsg.ucType = GW_Slave;
                        wsprintf(str, "SS7Server@Send Slave to client %d", pC->ucIpId);
                    }

                    TcpMsg.ucPara = 0xFF;

                    TcpMsg.ucMsu[0] = 0;
//                    OutputDebugString(str);
					debug_print(LOG_INFO,szDbgVw);
                    TCPServerSendMsg(pC->ucIpId, sizeof(TCP_MSG_HEAD) + 1, (PUCHAR)&TcpMsg);
                }

                //added by ouyang 2002.10.15------end

                if (SInfo.bMaster)
                    SendDpcOpcToClient(ucIpId);


                if (SInfo.bMaster)
                {
                    SendTupCicPcmNoToClient(ucIpId);

                    SendIsupCicPcmNoToClient(ucIpId);//added by ouyang for isup,2003.9.20
                }

                // appended by cxg for multi-DPC,2002.04.02  ++++START++++
                // modified by ouyang 2002.10.15
                //added by ouyang for 多客户端问题,2004.1.12
                if (SInfo.bMaster) SendAllMtp2StatusToClient(pC);//added by ouyang for 提供链路状态,2004.7.7

                if (SInfo.bMaster) SendMtp3StatusToClient(pC, TRUE);  //将MTP3状态通知客户端驱动程序

                if (SInfo.bMaster)
                {
                    //+++begin+++ modified by xxb,for 准直联部分SP电路复原不成功,2005.10.31
                    //for(uc=0; uc<SInfo.ucMaxDpc; uc++)
                    for (uc = 0; uc < SInfo.ucMaxUP_Dpc; uc++)
                    {
                        if (UP_DpcList[uc].bEnL4SendMsu) SndCmdToClnt(ucIpId, SERVER_EnableL4SendMsu, uc);
                        else                         SndCmdToClnt(ucIpId, SERVER_DisableL4SendMsu, uc);
                    }//+++end+++ modified by xxb,for 准直联部分SP电路复原不成功,2005.10.31
                }

                // appended by cxg for multi-DPC,2002.04.02  ++++END++++

                if (pC->ucSendMsgType == GW_NULL)
                {
                    if (bDVSrvrProc) DVClntStateTrans(ucIpId, pC->ucState, SC_ACTIVE);

                    pC->ucState = SC_ACTIVE;
                }

				ToMonitor(CLIENT_SsmReady,0,ucIpId);

                break;

            default: //error:
                DVClntRcvMsg(ucIpId, pTcpMsg->ucType, pC->ucState, 0xff, FALSE);
                break;
            }

            break;

        case CLIENT_SsmExit:   // TCPIP事件：收到客户端“注销”消息
            pC->bActive = FALSE;

            switch (pC->ucState)
            {
            case SC_ACTIVE:

                if (bDVSrvrProc) DVClntRcvMsg(ucIpId, pTcpMsg->ucType, pC->ucState, SC_CONNECTED, TRUE);

                pC->ucState = SC_CONNECTED;

                if (SInfo.bMaster)
                    SndCmdToClnt(ucIpId, SERVER_SsmExitAck, 0); // appended by cxg for multi-DPC,2002.04.02

				ToMonitor(CLIENT_SsmExit,0,ucIpId);
                break;

            default: //error:
                DVClntRcvMsg(ucIpId, pTcpMsg->ucType, pC->ucState, 0xff, FALSE);

                break;
            }

            break;

        case CLIENT_TUPCicPcmNoAckError:   // TCPIP事件：客户端没有CIC中指定的PCM
            FIFOPush(&Q_MsgSpy, ucIpId, TCPHEAD + 2, (PUCHAR)pTcpMsg);
            break;

            //++Start++added by ouyang for isup,2003.9.20
        case CLIENT_ISUPCicPcmNoAckError://for isup
            FIFOPush(&Q_MsgSpy, ucIpId, TCPHEAD + 2, (PUCHAR)pTcpMsg);
            break;
            //++End++added by ouyang for isup,2003.9.20


        case SERVER_CloseAck:   // TCPIP事件：收到客户端“注销”消息
            pC->ucSendServerCloseFlag = FLAG_DONE;

            if (bDVSrvrProc) DVClntRcvMsg(ucIpId, pTcpMsg->ucType, pC->ucState, 0xff, TRUE);

            break;

        case CLIENT_MsuFromL4ToL3:
            if (!pC->bActive)
            {
                wsprintf(szDbgVw, "<Ss7S@OnClntEvnt> ERROR: rcv \"CLIENT_MsuFromL4ToL3\" frm inactive C@%hu", ucIpId);
//                OutputDebugString(szDbgVw);
				debug_print(LOG_ERR,szDbgVw);
                return TRUE;
            }

            if (!ValidateDpcIndex(ucIpId, pTcpMsg)) return TRUE;

            //+++begin+++ modified by xxb, for 060410-bug-成都某客户-Ss7准直联下信令分摊实现不了,2006.06.13
            if (UP_DpcList[pTcpMsg->ucPara].nLinkSet1Backup[0] == 1
                    || UP_DpcList[pTcpMsg->ucPara].nLinkSet1Backup[0] == -1)
            {
                nSTPIndex = 0;
            }
            else
            {
                wCic = *((PWORD) & pMsu->ucMsgBuf[7]);
                // nSTPIndex = (wCic>>1) & 0x1; //masked by xxb, for 060519-bug-昆明因美森-解决16E1的Isup信令负荷分担问题,2006.06.13
                nSTPIndex = (wCic >> 2) & 0x1; //added by xxb, for 060519-bug-昆明因美森-解决16E1的Isup信令负荷分担问题,2006.06.13
            }

            n = UP_DpcList[pTcpMsg->ucPara].nSTPDpc[nSTPIndex];

            if (DpcList[n].bMtp3OK)
            {
                lDpcIndex = n;
            }
            else if (UP_DpcList[pTcpMsg->ucPara].nLinkSet1Backup[0] == 1
                     || UP_DpcList[pTcpMsg->ucPara].nLinkSet1Backup[0] == 0)
            {
                nSTPIndex++;
                nSTPIndex &= 0x1;

                n = UP_DpcList[pTcpMsg->ucPara].nSTPDpc[nSTPIndex];

                if (n != -1 && DpcList[n].bMtp3OK) lDpcIndex = n;
                else
                {
                    wsprintf(szDbgVw, "<Ss7S@OnClntEvnt> ERROR: rcv \"CLIENT_MsuFromL4ToL3\" frm C@%hu ignored for STP Failed!!", ucIpId);
//                    OutputDebugString(szDbgVw);
					debug_print(LOG_ERR,szDbgVw);
                    return TRUE;
                }
            }
            else
            {
				if(SInfo.bEnableLink)
				{
					pTcpMsg->ucType = MTP3_MsuFromL3ToL2;
					pTcpMsg->ucPara = n;
            		wLen = TCPHEAD + sizeof(WORD) + pMsu->wLength; // sizeof(WORD)+pMsu->wLength为MSU结构的长度
	            	GW3TCPSendMSG(0,wLen, (PUCHAR)pTcpMsg);
				}
				else
				{
                	wsprintf(szDbgVw, "<Ss7S@OnClntEvnt> ERROR: rcv \"CLIENT_MsuFromL4ToL3\" frm C@%hu ignored for STP Failed!!", ucIpId);
					//OutputDebugString(szDbgVw);
					debug_print(LOG_ERR,szDbgVw);
				}
                return TRUE;
            }//+++end+++ modified by xxb, for 060410-bug-成都某客户-Ss7准直联下信令分摊实现不了,2006.06.13

            if (Mtp3WriteL4ToL3Msu(pMsu,  DpcList[lDpcIndex].nLinkSetNo[0]) == -4)
            {
                wsprintf(szDbgVw, "<Ss7S@OnClntEvnt> ERROR: rcv \"CLIENT_MsuFromL4ToL3\" frm C@%hu ignored for MTP3-L43 full", ucIpId);
//                OutputDebugString(szDbgVw);
				debug_print(LOG_ERR,szDbgVw);
                return TRUE;
            }

            break;

        case SS7LNK_LinkReady:

            if ((j = ValidateSs7Link(ucIpId, pTcpMsg)) == UNDEFINED_SS7LINKID) return TRUE;

            pL = &Ss7Link[j];

            Mtp3LoginLink(pL->nIndexInSet, pL->nLinkSetNo); // appended by cxg for multi-DPC,2002.04.02

            pL->bActive    = TRUE;

            pL->bEnTxL2Msu = TRUE;

            LinkSet[pL->nLinkSetNo].nOkLinkCnt++; //add by wangjiang for cPCI 2003.4.23

            if (SInfo.bMaster)
            {
                if (pL->bEnL2SendMsu) SndCmdToClnt(ucIpId, SERVER_EnableL2SendMsu,  pL->ucLocalPcmNo); //发送L2MSU流控信息
                else                 SndCmdToClnt(ucIpId, SERVER_DisableL2SendMsu, pL->ucLocalPcmNo);
            }

            SndCmdToClnt(ucIpId, SERVER_LinkReadyAck,  pL->ucLocalPcmNo); //发送“链路注册证实”消息

			ToMonitor(SS7LNK_LinkReady,ucIpId,j);

            break;

        case SS7LNK_LinkExit:

            if ((j = ValidateSs7Link(ucIpId, pTcpMsg)) == UNDEFINED_SS7LINKID) return TRUE;

            pL = &Ss7Link[j];

            if (Mtp3LogoutLink(pL->nIndexInSet, pL->nLinkSetNo)) // appended by cxg for multi-DPC,2002.04.02
            {
                OnLinkUnregistered(pL->nIndexInSet, pL->nLinkSetNo); // appended by cxg for multi-DPC,2002.04.02
            }

			ToMonitor(SS7LNK_LinkExit,ucIpId,j);
            break;

        case SS7LNK_DisableMtp3SendL2Msu:
        case SS7LNK_EnableMtp3SendL2Msu:

            if ((j = ValidateSs7Link(ucIpId, pTcpMsg)) == UNDEFINED_SS7LINKID) return TRUE;

            pL = &Ss7Link[j];

            pL->bEnTxL2Msu = (pTcpMsg->ucType == SS7LNK_DisableMtp3SendL2Msu) ? FALSE : TRUE;

            FIFOPush(&Q_MsgSpy, ucIpId, TCPHEAD, (PUCHAR)pTcpMsg);

            break;

        case SS7LNK_L2ToL3RcvMSU:
            if ((j = ValidateSs7Link(ucIpId, pTcpMsg)) == UNDEFINED_SS7LINKID) return TRUE;

            pL = &Ss7Link[j];

			//+++start+++ added by yy for SC-5410, 2010.09.27
            if (pMsu->wLength >= (WORD)Mtp3GetL23RFreeBytes(pL->nIndexInSet, pL->nLinkSetNo)) //MTP3-L23无法存放该消息 // appended by cxg for multi-DPC,2002.04.02
            {
                wsprintf(szDbgVw, "<Ss7S@OnClntEvnt> ERROR: rcv \"SS7LNK_L2ToL3RcvMSU\" on L@%hu frm C@%hu: len(=%hu) >= L23R !",
                         pTcpMsg->ucPara, ucIpId, pMsu->wLength);
//                OutputDebugString(szDbgVw);
				debug_print(LOG_ERR,szDbgVw);
                return TRUE;
            }

            //+++BEGIN+++ Added by xxb, for SS7支持发送SLTM,2004.02.06
            if ((SIO_SNT | (SInfo.ucSubService << 4)) == pMsu->ucMsgBuf[0])// modify by xxb, for Ss7子业务字段可配置,2005.02.28
            {
                PSNT_HEAD pSntHead;
                TCP_MSG  ErrMsg;
                pSntHead = (PSNT_HEAD)pMsu->ucMsgBuf;

                if (SNT_SLTA == pSntHead->ucH1H0)
                {
                    pL->dwSLTMCount = 0;

                    if (pL->ucSLTM_NoAckErr)
                    {
                        pL->ucSLTM_NoAckErr = 0;

                        ErrMsg.ucType = SLTM_NOACK_ERR;
                        ErrMsg.ucPara = pSntHead->ucSlc;
                        ErrMsg.ucMsu[0] = pL->ucSLTM_NoAckErr;
                        FIFOPush(&Q_MsgSpy, 0, TCPHEAD + sizeof(UCHAR), (PUCHAR)(&ErrMsg));
                    }
                }
            }

            //+++END+++ Added by xxb, for SS7支持发送SLTM,2004.02.06

            //++Start++added by ouyang for ss7支持14位点码,2003.10.21
            if (pL->nSpCodeLen == 14)
            {
                TransformSp14ToSp24(pMsu, pTempMsu);
                pMsu = pTempMsu;
            }
			//++End++added by ouyang for ss7支持14位点码,2003.10.21
			//+++end+++added by yy for SC-5410, 2010.09.27
		
			if (SInfo.bAutoGetDPCOPC && !pL->bOpcDpcGot)	//当前链路还未获取到dpc opc
			{
				//+++start+++ added by fw for SC-4491, 自动获取OPC/DPC, 2010.5.14
				for (k = 0; k < SInfo.ucMaxDpc; k++)
				{
					if ((pL->nLinkSetNo == DpcList[k].nLinkSetNo[0]) && (0 == SInfo.bConfigSTP) && (0 == ucConfigMtp3STP))	//直连环境中的信令点
					{
						DpcList[k].Dpc.ucSp		= pMsu->ucMsgBuf[4];
						DpcList[k].Dpc.ucSsa	= pMsu->ucMsgBuf[5];
						DpcList[k].Dpc.ucMsa	= pMsu->ucMsgBuf[6];
#ifndef CONVERTHIGHLOW
						DpcList[k].dwDpc = (pMsu->ucMsgBuf[6] << 16) + (pMsu->ucMsgBuf[5] << 8) + pMsu->ucMsgBuf[4];
#else
						DpcList[k].dwDpc = (pMsu->ucMsgBuf[6] << 8) + (pMsu->ucMsgBuf[5] << 16) + (pMsu->ucMsgBuf[4] << 24);
#endif
						
						UP_DpcList[k].Dpc.ucMsa = DpcList[k].Dpc.ucMsa;
						UP_DpcList[k].Dpc.ucSsa = DpcList[k].Dpc.ucSsa;
						UP_DpcList[k].Dpc.ucSp  = DpcList[k].Dpc.ucSp;
						UP_DpcList[k].dwDpc     = DpcList[k].dwDpc;
						
						UP_DpcList[k].nSTPDpc[0] = k;
						
						for (i = 0; i < MAX_LINKSET; i++)
						{
							UP_DpcList[k].nLinkSetNo[i] = DpcList[k].nLinkSetNo[i];
						}
						UP_DpcList[k].nMaxRouter++;
						
						MTP3_Set_Apogee_DPC(DpcList[k].dwDpc, pL->nLinkSetNo);	//更新MTP3的DPC信息
						bOpcDpcGetted = TRUE;
					}
				}
				if ((0 == SInfo.bConfigSTP) && (0 == ucConfigMtp3STP))
				{
					LinkSet[pL->nLinkSetNo].Opc.ucSp	= pMsu->ucMsgBuf[1];
					LinkSet[pL->nLinkSetNo].Opc.ucSsa	= pMsu->ucMsgBuf[2];
					LinkSet[pL->nLinkSetNo].Opc.ucMsa	= pMsu->ucMsgBuf[3];

#ifndef CONVERTHIGHLOW
					LinkSet[pL->nLinkSetNo].dwOpc = (pMsu->ucMsgBuf[3] << 16) + (pMsu->ucMsgBuf[2] << 8) + pMsu->ucMsgBuf[1];
#else
					LinkSet[pL->nLinkSetNo].dwOpc = (pMsu->ucMsgBuf[3] << 8) + (pMsu->ucMsgBuf[2] << 16) + (pMsu->ucMsgBuf[1] << 24);
#endif

					MTP3_Set_Local_OPC(LinkSet[pL->nLinkSetNo].dwOpc, pL->nLinkSetNo);	//更新MTP3的OPC信息
					bOpcDpcGetted = TRUE;
				}
				
				if (SInfo.bMaster && (bOpcDpcGetted && !pL->bOpcDpcGot) )
				{				
					SendDpcOpcToClient(ucIpId);
					pL->bOpcDpcGot=TRUE;
				}
				//+++end+++ added by fw for SC-4491, 2010.5.14
			}
			
            Mtp3WriteL2ToL3Msu(pL->nIndexInSet, MTP2RCVMSU, pMsu, pL->nLinkSetNo); // appended by cxg for multi-DPC,2002.04.02

            Ss7Link[j].dwRcvMsuCnt++;

            if (SInfo.bEnDisplayL23Msu) FIFOPush(&Q_MsgSpy, j, wLen, (PUCHAR)pTcpMsg);

            break;

        case SS7LNK_L2ToL3ChoMSU:
            if ((j = ValidateSs7Link(ucIpId, pTcpMsg)) == UNDEFINED_SS7LINKID) return TRUE;

            pL = &Ss7Link[j];

            if (pMsu->wLength >= (DWORD)Mtp3GetL23CFreeBytes(pL->nIndexInSet, pL->nLinkSetNo))  //MTP3-L23C无法存放该消息,丢弃 // appended by cxg for multi-DPC,2002.04.02
            {
                wsprintf(szDbgVw, "<Ss7S@OnClntEvnt> ERROR: rcv \"SS7LNK_L2ToL3ChoMSU\" on L@%hu frm C@%hu: len(=%hu) >= L23C !",
                         pTcpMsg->ucPara, ucIpId, pMsu->wLength);
//                OutputDebugString(szDbgVw);
				debug_print(LOG_ERR,szDbgVw);
                return TRUE;
            }

            //++Start++added by ouyang for ss7支持14位点码,2003.10.21
            if (pL->nSpCodeLen == 14)
            {
                TransformSp14ToSp24(pMsu, pTempMsu);
                pMsu = pTempMsu;
            }

            //++End++added by ouyang for ss7支持14位点码,2003.10.21

            Mtp3WriteL2ToL3Msu(pL->nIndexInSet, MTP2CHOMSU, pMsu, pL->nLinkSetNo); // appended by cxg for multi-DPC,2002.04.02

            Ss7Link[j].dwRcvChoMsuCnt++;

            if (SInfo.bEnDisplayL23Msu) FIFOPush(&Q_MsgSpy, j, wLen, (PUCHAR)pTcpMsg);

            break;

        case SS7LNK_L2StatusToL3: // 注意：MTP2-STATUS有变化才传递到MTP3和监视器
            if ((j = ValidateSs7Link(ucIpId, pTcpMsg)) == UNDEFINED_SS7LINKID) return TRUE;

            pL = &Ss7Link[j];

            if (!pL->bActive) // 客户端已经关闭，丢弃本消息
            {
                return TRUE;
            }

            pCurS = (PMTP2_STATUS)(pTcpMsg->ucMsu);

            pOldS = &pL->OldMtp2Status;
            pL->wCurFSN = pCurS->CFSN;

            if (pCurS->Link_Status           != pOldS->Link_Status  ||
                    pCurS->L2_Obstacle           != pOldS->L2_Obstacle  ||
                    pCurS->Poc_Obstacle          != pOldS->Poc_Obstacle  ||
                    pCurS->LSC_Link_Error        != pOldS->LSC_Link_Error ||
                    pCurS->Change_Move_Completed != pOldS->Change_Move_Completed)
            {
                FIFOPush(&pL->Q_L2Status, j, sizeof(MTP2_STATUS), pTcpMsg->ucMsu);
                FIFOPush(&Q_MsgSpy, j, wLen, (PUCHAR)pTcpMsg);

                SendMtp2StatusToClient(j, pCurS->Link_Status);//added by ouyang for 提供链路状态,2004.7.7

				if (bDVSrvrProc)//added by yy for SC-6088.
				{
					wsprintf(szDbgVw, "SS7S@OnCIntEvnt: Link Statue is Changed %u,%u,%u,%u,%u,%u,%u \n",
						pCurS->Link_Status,
						pCurS->L2_Obstacle,
						pCurS->Poc_Obstacle,
						pCurS->LSC_Link_Error,
						pCurS->CFSN,
						pCurS->Error_Type,
						pCurS->Change_Move_Completed);
//					OutputDebugString(szDbgVw);
					debug_print(LOG_INFO,szDbgVw);
				}

                // appended by cxg for multi-DPC,2002.04.02 ++++START++++

                if (pCurS->Link_Status != pOldS->Link_Status)
                {
                    TcpMsg.ucType = MNTR_LinkStatusChange;
                    TcpMsg.ucPara = (UCHAR)pCurS->Link_Status;
                    FIFOPush(&Q_MsgSpy, j, TCPHEAD, (PUCHAR)(&TcpMsg));

                    if (pCurS->Link_Status == 5 || pOldS->Link_Status == 5)
                    {
                        PLINKSET pLS = &LinkSet[pL->nLinkSetNo];

                        if (pCurS->Link_Status == 5)
                        {
                            pL->bMtp3OK = TRUE;
                            SInfo.ucMaxSs7LinkOkCnt++;
                        }
                        else
                        {
                            pL->bMtp3OK = FALSE;
                            SInfo.ucMaxSs7LinkOkCnt--;
                        }

                    }
                }

                // appended by cxg for multi-DPC,2002.04.02 ++++END++++

                //add by wangjiang for cPCI 2003.4.23---begin
                if (pL->bChangingOver
                        && (pCurS->Change_Move_Completed == 0)
                        && (pOldS->Change_Move_Completed == 1))
                {
                    pL->bActive = FALSE;
                    pL->bEnTxL2Msu = FALSE;
                    pL->bChangingOver = FALSE;
					pL->bOpcDpcGot = FALSE;
                }

                //add by wangjiang for cPCI 2003.4.23---end

                //++Start++added by liuby for 切换条件 05.2.1
                if (pOldS->Link_Status == 5 && pCurS->Link_Status != 5)
                {
                    if (Client[ucIpId].Ip.dwIp == SInfo.Ip.dwIp
                            && SInfo.bMaster == TRUE && SInfo.bGw2Connected)
                    {
                        OnGW2Evnt(E_GW_Switch, 0, NULL);
                    }
                }

                //++End++added by liuby for 切换条件 05.2.1

                pOldS->Link_Status    = pCurS->Link_Status           ;

                pOldS->L2_Obstacle    = pCurS->L2_Obstacle           ;

                pOldS->Poc_Obstacle    = pCurS->Poc_Obstacle          ;

                pOldS->LSC_Link_Error   = pCurS->LSC_Link_Error        ;

                pOldS->Change_Move_Completed = pCurS->Change_Move_Completed ;

                return TRUE;
            }

            break;

        case SS7LNK_Ss7LinkSync:

            if ((j = ValidateSs7Link(ucIpId, pTcpMsg)) == UNDEFINED_SS7LINKID) return TRUE;

            pL = &Ss7Link[j];

            pL->ucLinkSync    = pTcpMsg->ucMsu[0] & 0x03;

            break;

        case SS7LNK_L2ErrCodeToL3:
            break;

        case SYSCMD_FILLMSU:
            break;

            //added by ouyang 2002.10.15---begin
            //处理客户端发过来的网关切换消息
        case GW_SwitchAck:
            if (bDVSrvrProc) //OutputDebugString("SS7Server@OnCintEvnt:Receive SwitchAck Command from client\n");
			{
				char szDbg[100];
				sprintf(szDbg,"SS7Server@OnCintEvnt:Receive SwitchAck Command from client\n");
				debug_print(LOG_INFO,szDbg);
			}
            pC->ucGWState = SwitchClientOK;

            break;

            //下面是处理设置主服务器的冲突问题
        case GW_SetMasterError:
            if (!SInfo.bDblGtwy)return TRUE;

            if (bDVSrvrProc) //OutputDebugString("<Ss7S@OnCIntEvnt>rcv GW_SetMasterError Message!");
			{
				char szDbg[100];
				sprintf(szDbg,"<Ss7S@OnCIntEvnt>rcv GW_SetMasterError Message!\n");
				debug_print(LOG_INFO,szDbg);
			}

            SInfo.nGwSwitchResult = Collision;

            TcpMsg.ucType = GW_SetSlave;

            TcpMsg.ucPara = 0xff;

            TcpMsg.ucMsu[0] = 0x0;

            i = 0;

            while (i < SInfo.ucMaxClient)
            {
                if (Client[i].bActive)
                {
                    TCPServerSendMsg(i, TCPHEAD + 1, (PUCHAR)(&TcpMsg));

                    if (bDVSrvrProc) //OutputDebugString("<Ss7S@OnCIntEvnt>Snd GW_SetSlave Message!");
					{
						char szDbg[100];
						sprintf(szDbg,"<Ss7S@OnCIntEvnt>Snd GW_SetSlave Message!\n");
						debug_print(LOG_INFO,szDbg);
					}

                    break;
                }

                i++;
            }

            break;

        case GW_SetSlaveAck:

            if (!SInfo.bDblGtwy)return TRUE;

            if (bDVSrvrProc) //OutputDebugString("<Ss7S@OnCIntEvnt>rcv GW_SetSlaveACK Message!\n");
			{
				char szDbg[100];
				sprintf(szDbg,"<Ss7S@OnCIntEvnt>rcv GW_SetSlaveACK Message!\n");
				debug_print(LOG_INFO,szDbg);
			}

            if (SInfo.nGwSwitchResult == Collision)
            {
                TcpMsg.ucType = GW_SetSlave;
                TcpMsg.ucPara = 0xff;
                TcpMsg.ucMsu[0] = 0x0;
                i = ucIpId + 1;

                while (i < SInfo.ucMaxClient)
                {
                    if (Client[i].bActive)
                    {
                        TCPServerSendMsg(i, TCPHEAD + 1, (PUCHAR)(&TcpMsg));

                        if (bDVSrvrProc) //OutputDebugString("<Ss7S@OnCIntEvnt>Snd GW_SetSlave Message!\n");
						{
							char szDbg[100];
							sprintf(szDbg,"<Ss7S@OnCIntEvnt>Snd GW_SetSlave Message!\n");
							debug_print(LOG_INFO,szDbg);
						}

                        break;
                    }

                    i++;
                }

                //下面说明所有的客户端已接受了SETSLAVE命令，且没有失败，则发送设置从成功
                if (i == SInfo.ucMaxClient)
                {
                    TcpMsg.ucType = GW_SetSlaveOK;
                    TcpMsg.ucPara = 0xff;
                    TcpMsg.ucMsu[0] = 0x0;
                    UCHAR j;

                    for (j = 0;j < SInfo.ucMaxClient;j++)
                        if (Client[j].bActive)
                            TCPServerSendMsg(j, TCPHEAD + 1, (PUCHAR)(&TcpMsg));

                    SInfo.nGwSwitchResult = NoSwitch;

                    SInfo.bMaster = FALSE;

                    SInfo.ucState = SS_SLAVE;

                    if (bDVSrvrProc) //OutputDebugString("<Ss7S@OnCIntEvnt>Snd GW_SetSlaveOK Message!");
					{
						char szDbg[100];
						sprintf(szDbg,"<Ss7S@OnCIntEvnt>Snd GW_SetSlaveOK Message!\n");
						debug_print(LOG_INFO,szDbg);
					}

					//SInfo.bGw2Connected = TRUE;	//这里不应该置为true！主网关没有插网线啊！
                    SetMaster(SInfo.bMaster, !SInfo.bGw2Connected);
                }
            }

            break;

        case GW_SetSlaveFail:

            if (bDVSrvrProc) //OutputDebugString("<Ss7S@OnCIntEvnt>rcv GW_SetSlaveFail Message!");
			{
				char szDbg[100];
				sprintf(szDbg,"<Ss7S@OnCIntEvnt>rcv GW_SetSlaveFail Message!\n");
				debug_print(LOG_INFO,szDbg);
			}

            if (SInfo.nGwSwitchResult == Collision)
            {
                SInfo.nGwSwitchResult = NoSwitch;
                SInfo.bMaster = TRUE;
                SInfo.ucState = SS_MASTER;

            }

            break;


            //added by ouyang 2002.9.13---end

        default:

            if (bDVSrvrProc)
            {
                wsprintf(szDbgVw, "<Ss7S@OnClntEvnt> ERROR: rcv unexpected cmd=\"%s\" from C@%d",
                         MsgToS(pTcpMsg->ucType, szDbgVw0),
                         ucIpId);
				debug_print(LOG_ERR,szDbgVw);
//                OutputDebugString(szDbgVw);
            }

            break;
        }

        break;

    case E_APP_ServerClose: // 服务器命令：服务器即将关闭

        if (bDVSrvrProc) DVClntEvnt(ucIpId, wEvent, pC->ucState, 0xff, TRUE);

        if (SInfo.bMaster)//added by ouyang 2002.10.15
        {
            if (pC->ucState == SC_ACTIVE)
            {
                for (uc = 0; uc < SInfo.ucMaxDpc; uc++) // appended by cxg for multi-DPC,2002.04.02
                    SndCmdToClnt(pC->ucIpId, SERVER_MTP3Unusuable, uc); // appended by cxg for multi-DPC,2002.04.02

                SndCmdToClnt(ucIpId, SERVER_Close, 0);

                pC->ucSendServerCloseFlag = FLAG_WAIT_ACK;
            }
            else pC->ucSendServerCloseFlag = FLAG_SET;
        }

        break;

    default:
        DVClntEvnt(ucIpId, wEvent, pC->ucState, 0xff, FALSE);
        break;
    }

    return TRUE;
}


//************************************************************************************************
//+++END+++ appended by cxg for double-gateway
//************************************************************************************************

void InitMaxSs7Link()
{
    int  u;
    PSS7LINK pL;

    for (u = 0; u < MAX_SS7LINK; u++)
    {
        pL = &Ss7Link[u];

        pL->bQ_L2StatusOK = FALSE;
        pL->nIndexInSet = -1;
        pL->nLinkSetNo = -1;
        pL->ucIpId = -1;
    }
}

// 初始化Client数据结构
void InitMaxSs7Client()
{
    UCHAR  u, k;
    PSS7CLIENT pC;

    for (u = 0; u < MAX_SS7_CLIENT; u++)
    {
        pC = &Client[u];

        pC->bSysCmdQueueOK = FALSE;

//  pC->bQ_S4OK = FALSE;   // masked by cxg for multi-DPC,2002.04.02
        // appended by cxg for multi-DPC,2002.04.02 ++++START++++

        for (k = 0; k < MAX_DPC; k++)
        {
            pC->bQ_S4OK[k] = FALSE;
        }

        // appended by cxg for multi-DPC,2002.04.02 ++++END++++
    }
}

BOOL StartMtp3Handler()
{
    // appended by cxg for multi-DPC,2002.04.02 ++++START++++
    UCHAR u;

    if (!(bDllMTP3IsLoaded = LoadMtp3Dll(szErrMsg)))
    {
        CloseSs7Server(__LINE__);
        return FALSE;
    }

    for (u = 0; u < SInfo.ucMaxLinkSet; u++)
    {
        PLINKSET pLS = &LinkSet[u];

        int nResult = Mtp3RegisterLinkSet(pLS->nMaxLink,
                                          DpcList[pLS->nDpcIndex].dwDpc,
                                          //SInfo.dwOpc, //masked by ouyang for 多OPC,2004.7.5
                                          pLS->dwOpc, //added by ouyang for 多OPC,2004.7.5
                                          nSs7TimerPeriod);

        if (nResult != (int)u)
        {
            CloseSs7Server(__LINE__);
            wsprintf(szErrMsg, "Error setting %hu-th linkset!", u);
			debug_print(LOG_ERR,szErrMsg);
            return FALSE;
        }

        //added by ouyang for tianci,2003.8.6
        if (ucSendSNTMsg)
            StartSLTM(u);
    }

    Mtp3SetIsSTP(ucConfigMtp3STP);//added by xxb,for ss7可配置为信令转接点,2004.02.11

    // modify by xxb, for Ss7子业务字段可配置,2005.02.28
    Mtp3SetCallbackFunc(OnLinkUnregistered, SInfo.ucSubService);
    // appended by cxg for multi-DPC,2002.04.02 ++++END++++

    return TRUE;
}

//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~ API FUNCTION ~~~~~~~~~~~~~~~~~~~~~~~~~~
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifdef OS_MSWIN
BOOL WINAPI StartSs7Server()
#elif defined(OS_UNIX)
BOOL WINAPI StartSs7Server(char* pCfgFileName)
#endif
{
    UCHAR  u;
    char  t[200];

#ifdef OS_UNIX

    if (!pCfgFileName)
    {
        strcpy(szErrMsg, "SS7-SERVER Init Starts7Server(pCfgFileName=NULL)");
		debug_print(LOG_ERR,szErrMsg);
        return FALSE;
    }

    strncpy(lpCfgFileName, pCfgFileName, sizeof(lpCfgFileName));

#endif

    InitMaxSs7Client();
    InitMaxSs7Link();

    if (!GetSs7SrvrCfgFileName()) return FALSE;

    if (!ReadSs7SystemConfig(lpCfgFileName)) return FALSE;

    if (!ReadSs7ClientInfo(lpCfgFileName)) return FALSE;

    if (!ReadSs7LinkInfo(lpCfgFileName)) return FALSE;

    if (!ReadLinkSetInfo(lpCfgFileName)) return FALSE; // appended by cxg for multi-DPC,2002.04.02

    if (!ReadDPCInfo(lpCfgFileName)) return FALSE; // appended by cxg for multi-DPC,2002.04.02

    if (!ReadUP_DPCInfo(lpCfgFileName)) return FALSE; // appended by xxb for  peijing stp,2003.09.11

    if (!InitClientQ_S4T()) return FALSE;   // appended by cxg for multi-DPC,2002.04.02

    if (!ReadTUPRouter(lpCfgFileName)) return FALSE;

    if (!ReadISUPRouter(lpCfgFileName)) return FALSE;

    if (!ReadSCCPRouter(lpCfgFileName)) return FALSE;

    if (!ReadDUP1Router(lpCfgFileName)) return FALSE;

    if (!ReadDUP2Router(lpCfgFileName)) return FALSE;

    // 初始化队列Q_MsgSpy
    bMsuMonitorQueueOK = FIFOInit(&Q_MsgSpy, 2000, 40960, TCPIPMSGLEN, "Q_MsgSpy");

    if (!bMsuMonitorQueueOK)
    {
        CloseSs7Server(__LINE__);
        strcpy(szErrMsg, "SS7-SERVER Init error: can not allocate memory for SS7 MSU-MONITOR-QUEUE!");
		debug_print(LOG_ERR,szErrMsg);
        return FALSE;
    }

    if (!StartMtp3Handler()) return FALSE; // 启动MTP3处理代码

#ifdef OS_MSWIN
    IP ClientIpList[MAX_SS7_CLIENT];

#elif defined(OS_UNIX)
    IPPORT ClientIpList[MAX_SS7_CLIENT];

#endif
    for (u = 0; u < SInfo.ucMaxClient; u++)
    {
#ifdef OS_MSWIN
        ClientIpList[u].dwIp = Client[u].Ip.dwIp;
#elif defined(OS_UNIX)
        ClientIpList[u].Ip.dwIp = Client[u].Ip.dwIp;
        ClientIpList[u].Port = Client[u].Port;
#endif
    }

    //假如是双网关方式启动，MMFSERVER不启动
    if (SInfo.bDblGtwy)
    {
        bLoadMmfServer = FALSE;
        bLoadTcpServer = TRUE;

        for (u = 0;u < SInfo.ucMaxClient;u++)
            //   if(Client[u].bUseMMF)
            Client[u].bUseMMF = FALSE;

        //Mtp3_GWSetChangeOver();//added by liuby for 双网关 05.2.1
    }

	//关闭倒换倒回功能，倒换功能存在bug！
	Mtp3_GWSetChangeOver();//added by liuby for 双网关 05.2.1

    if (bLoadMmfServer)
    {
        if (!LoadDllMMFServer(szErrMsg))
        {
            CloseSs7Server(__LINE__);
            return FALSE;
        }

        bDllMMFIsLoaded = TRUE;

        if (!MMFServerInit(SInfo.ucMaxClient, ClientIpList, &SInfo.Ip))
        {
            MMFServerGetErrMsg(t);

            if (t[0] == '\0')	//错误信息为空
			{
#ifdef OS_MSWIN
                wsprintf(szErrMsg, "Start CPIP(MMF)module error: unkown reason");

#elif defined (OS_UNIX)
                wsprintf(szErrMsg, "TCPIP(MMF) Start Error use ipcs and ipcrm to remove the shm : unknown reason");

#endif
				debug_print(LOG_ERR,szErrMsg);
			}

            if (strlen(t))	//错误信息不为空
			{

#ifdef OS_MSWIN
                wsprintf(szErrMsg, "Start TCPIP(MMF)module error: \"%s\"", t);

#elif defined (OS_UNIX)
				wsprintf(szErrMsg, "TCPIP(MMF) Start Error use ipcs and ipcrm to remove the shm :%s", t);
#endif
				debug_print(LOG_ERR,szErrMsg);
			}

            CloseSs7Server(__LINE__);

            return FALSE;
        }
    }

    if (bLoadTcpServer)
    {
        if (!LoadDllTCPServer(szErrMsg))
        {
            CloseSs7Server(__LINE__);
            return FALSE;
        }

        bDllTCPIsLoaded = TRUE;

        TCPServerSetRxMsgHandler(OnClntEvnt); //开始侦听客户端模块
        bTCPServerStarted = TRUE;

#ifdef OS_MSWIN

        if (!TCPServerInit(SInfo.ucMaxClient, ClientIpList, &SInfo.Ip))
#elif defined(OS_UNIX)
        if (!TCPServerInit(SInfo.ucMaxClient, ClientIpList, &SInfo.Ip, gw1_base_port))
#endif
        {
            TCPServerGetErrMsg(t);
            wsprintf(szErrMsg, "Start TCPIP module error: \"%s\"", t);
			debug_print(LOG_ERR,szErrMsg);
            CloseSs7Server(__LINE__);
            return FALSE;
        }

    }

    //added by ouyang 2002.10.15
    if (SInfo.bDblGtwy) //双网关方式
    {
        SInfo.ucState = SS_DetectGW;
        SInfo.nGwSwitchResult = NoSwitch;
#ifdef OS_MSWIN
        UCHAR result = TCPServerGW2Start(&SInfo.SlaveIp);
#elif defined(OS_UNIX)
        UCHAR result = TCPServerGW2Start(&SInfo.SlaveIp, gw2_base_port, NetLinkDev);
#endif

        if (result == 0)
        {
            CloseSs7Server(__LINE__);
            return FALSE;
        }
        else
            if (result == 1)
            {
                SInfo.bMaster = TRUE;
                SInfo.ucState = SS_MASTER;
                SInfo.bGw2Connected = FALSE;
            }
            else
            {
                SInfo.bMaster = FALSE;
                SInfo.ucState = SS_SLAVE;
                SInfo.bGw2Connected = TRUE;
            }

        SetMaster(SInfo.bMaster, !SInfo.bGw2Connected);

        //启动侦听/检测GW2的SOCKET连接
        bTCPGw2Started = TRUE;

        if (bDVSrvrProc)
        {
            char str[100];

            wsprintf(str, "GW2 Start OK,is Master/Slave(1/0)%d", SInfo.bMaster);
			debug_print(LOG_INFO,szErrMsg);
//            OutputDebugString(str);
        }

    }
    else     //单网关方式
    {
        SInfo.ucState = SS_MASTER;
        SInfo.bMaster = TRUE;

        if (bDllMMFIsLoaded)
        {
            MMFServerSetRxMsgHandler(OnClntEvnt); //开始侦听客户端模块
            bMMFServerStarted = TRUE;
        }

        //  if(bDllTCPIsLoaded)
        //  {
        //   TCPServerSetRxMsgHandler(OnClntEvnt); //开始侦听客户端模块
        //   bTCPServerStarted = TRUE;
        //  }
    }

	//add for smg3064 link
	if (SInfo.bEnableLink && SInfo.nMaxRemote > 0)
	{
		UCHAR result = TCPServerGW3Start(&SInfo.IpSelf,SInfo.IpRemote,SInfo.nMaxRemote, gw3_base_port, NetLinkDev);
		if (result == 0)
		{
			CloseSs7Server(__LINE__);
			return FALSE;
		}
	}




#ifdef OS_UNIX
    //wSs7TimerId = timeSetEvent( nSs7TimerPeriod,nSs7TimerPeriod/2,(void*)OnSs7Timer,0,TIME_PERIODIC);
    OnSs7TimerRunFlag = TRUE;

    OnSs7TimerThreadId = NULL;

    pthread_attr_init(&OnSs7TimerThreadAttr);

    pthread_attr_setschedpolicy(&OnSs7TimerThreadAttr, SCHED_RR);

    pthread_create(&OnSs7TimerThreadId, &OnSs7TimerThreadAttr, OnSs7TimerThread, (void*)&nSs7TimerPeriod);

#elif  defined(OS_MSWIN)
    wSs7TimerId = timeSetEvent(nSs7TimerPeriod, nSs7TimerPeriod / 2, (LPTIMECALLBACK)OnSs7Timer, 0, TIME_PERIODIC);//modify by yy for 64 bit sc-3970

#endif

    return TRUE;
}


BOOL WINAPI CloseSs7Server(int nline)
{
    int  u, k;
    PSS7LINK pL;
    PSS7CLIENT pC;

	printf("CloseSs7Server line %d\n", nline);
    OnSrvrEvnt(E_APP_ServerClose, 0, NULL);

    for (u = 0; u < 100; u++)
    {
        if (CheckServerCloseAck()) break;

        Sleep(20);
    }

#ifdef OS_MSWIN
    if (wSs7TimerId != NULL) timeKillEvent(wSs7TimerId);

#elif defined(OS_UNIX)
    if (OnSs7TimerThreadId)
    {
        OnSs7TimerRunFlag = FALSE;
        pthread_join(OnSs7TimerThreadId, NULL);
        OnSs7TimerThreadId = NULL;

    }

#endif

    for (u = 0; u < MAX_SS7LINK; u++)
    {
        pL = &Ss7Link[u];

        if (pL->bQ_L2StatusOK)
        {
            FIFOFree(&pL->Q_L2Status);
            pL->bQ_L2StatusOK = FALSE;
        }
    }

    if (bTCPGw2Started)    //appended by cxg for double-gateway
    {         //appended by cxg for double-gateway
//  TCPServerGw2Close();   //appended by cxg for double-gateway
        bTCPGw2Started = FALSE;   //appended by cxg for double-gateway
    }         //appended by cxg for double-gateway


    if (bTCPServerStarted)
    {
        TCPServerClose();   // 关闭TcpServer.dll
        bTCPServerStarted  = FALSE;
    }

    if (bDllTCPIsLoaded)
    {
        FreeDllTCPServer();   // 卸载TcpServer.dll
        bDllTCPIsLoaded = FALSE;
    }


    if (bMMFServerStarted)
    {
        MMFServerClose();   // 关闭MmfServer.dll
        bMMFServerStarted = FALSE;
    }

    if (bDllMMFIsLoaded)
    {
        FreeDllMMFServer();   // 卸载MmfServer.dll
        bDllMMFIsLoaded = FALSE;
    }


    if (bDllMTP3IsLoaded)
    {
        Mtp3Close();
        FreeMtp3Dll();    // 卸载Mtp3.dll
        bDllMTP3IsLoaded = FALSE;
    }

    for (u = 0; u < MAX_SS7_CLIENT; u++)
    {
        pC = &Client[u];

        // appended by cxg for multi-DPC,2002.04.02  ++++START++++
        // for(k=0; k<SInfo.ucMaxDpc; k++) //masked by xxb,for 060818-bug-北京友立信-准直联的配置Ss7Monitor非法,2006.9.7

        for (k = 0; k < MAX_DPC; k++) //added by xxb,for 060818-bug-北京友立信-准直联的配置Ss7Monitor非法,2006.9.7
        {
            if (pC->bQ_S4OK[k])
            {
                FIFOFree(&pC->Q_S4T[k]);
                pC->bQ_S4OK[k] = FALSE;
            }
        }

        // appended by cxg for multi-DPC,2002.04.02  ++++END++++

        if (pC->bSysCmdQueueOK)
        {
            FIFOFree(&pC->Q_S4SysCmd);
            pC->bSysCmdQueueOK = FALSE;
        }
    }

    if (bMsuMonitorQueueOK)
    {
        FIFOFree(&Q_MsgSpy);
        bMsuMonitorQueueOK = FALSE;
    }

    return TRUE;
}

PSERVER_INFO WINAPI GetServerInfo()
{
    return &SInfo;
}

PSS7CLIENT WINAPI GetClientInfo()
{
    return &Client[0];
}

PSS7LINK WINAPI GetSs7LinkInfo()
{
    return &Ss7Link[0];
}

// appended by cxg for multi-DPC,2002.04.02  ++++START++++
PLINKSET WINAPI GetLinkSetInfo()
{
    return &LinkSet[0];
}

PDPC WINAPI GetDpcLinkInfo()
{
    return &DpcList[0];
}

// appended by cxg for multi-DPC,2002.04.02  ++++END++++

LPSTR WINAPI GetSs7ErrMsg()
{
    return szErrMsg;
}

WORD WINAPI GetMsuQueue(PUCHAR pucType, PUCHAR pucBuf)
{
    return FIFOPop(&Q_MsgSpy, pucType, pucBuf);
}


BOOL WINAPI GwSwitch(void)
{
    if (SInfo.bMaster
            && SInfo.bGw2Connected)
    {
        return OnGW2Evnt(E_GW_Switch, 0, NULL);
    }
    else return FALSE;
}


//added by ouyang 2002.10.15-----------begin
//处理接收到的双网关消息
VOID OnGW2MSG(WORD wLen, PVOID pvMsg)
{
    PTCP_MSG  pTcpMsg = (PTCP_MSG) pvMsg;
    TCP_MSG   TcpMsg;

	PMSU   pMsu;
    PSS7LINK  pL;
	BOOL bMtp3OK;

    switch (pTcpMsg->ucType)
    {
        //下面是从服务器部分消息
    case GW_Switch:

        if (!SInfo.bMaster)
        {
            TcpMsg.ucType = GW_SwitchAck;
            TcpMsg.ucPara = 0xff;
            TcpMsg.ucMsu[0] = 0x0;
            GW2TCPSendMSG(TCPHEAD + 1, (PUCHAR)&TcpMsg);
            SInfo.nGwSwitchResult = SwitchStart;

            if (bDVSrvrProc) //OutputDebugString("SS7Server@ongw2msg:Receive Switch Command from Master Server\n");
			{
				char szDbg[100];
				sprintf(szDbg,"SS7Server@ongw2msg:Receive Switch Command from Master Server\n");
				debug_print(LOG_INFO,szDbg);
			}
        }

        break;

    case GW_MTP3Info:

        if (!SInfo.bMaster)
        {
            if (pTcpMsg->ucPara != 0xFF)
                MTP3WriteInfo(pTcpMsg->ucPara, pTcpMsg->ucMsu);
            else
            {
                TcpMsg.ucType = GW_MTP3InfoAck;
                TcpMsg.ucPara = 0xff;
                TcpMsg.ucMsu[0] = 0x0;
                GW2TCPSendMSG(TCPHEAD + 1, (PUCHAR)&TcpMsg);
                SInfo.nGwSwitchResult = SwitchMTP3OK;
            }
        }

        break;

    case GW_SwitchSuccess:

        if (bDVSrvrProc) //OutputDebugString("SS7Server@ongw2msg:Receive Switch Success Command from Master Server\n");
		{
			char szDbg[100];
			sprintf(szDbg,"SS7Server@ongw2msg:Receive Switch Success Command from Master Server\n");
			debug_print(LOG_INFO,szDbg);
		}

        if (!SInfo.bMaster)
            SInfo.nGwSwitchResult = SwitchSuccess;

        break;

        //下面是主服务器部分消息
    case GW_Sync:
        if (bDVSrvrProc) //OutputDebugString("SS7Server@ongw2msg:Receive Sync Infomation from Master Server\n");
		{
			char szDbg[100];
			sprintf(szDbg,"SS7Server@ongw2msg:Receive Sync Infomation from Master Server\n");
			debug_print(LOG_INFO,szDbg);
		}

		SInfo.bGw2Connected = TRUE;	//收到心跳包了，肯定连接了

		if(SInfo.bEnableLink)
		{//开启级联功能的情况下需要回复ack
			TcpMsg.ucType = GW_SyncAck;
			TcpMsg.ucPara = 0xff;
			TcpMsg.ucMsu[0] = 0x00;
			GW3TCPSendMSG(0,TCPHEAD + 1, (PUCHAR)&TcpMsg);
		}
		else
		{
			if (pTcpMsg->ucMsu[0] != SInfo.bMaster)	//对方主从状态和自己不是相反的，则不再回复心跳包。让对方认为网络已断，发生紧急切换！
			{
				TcpMsg.ucType = GW_SyncAck;

				TcpMsg.ucPara = 0xff;

				TcpMsg.ucMsu[0] = 0x00;

				GW2TCPSendMSG(TCPHEAD + 1, (PUCHAR)&TcpMsg);
			}
			else
			{
				if (SInfo.bMaster)
				{
					CloseSs7Server(__LINE__);	//发现对方也是主，则自己退出！发现对方也是从，那么等待紧急切换
				}
			}
		}

        break;
	case GW_SyncAck:
		SInfo.bGw2Connected = TRUE;	//收到心跳响应包了，肯定连接了
		break;
    case GW_SwitchAck:
        if (SInfo.bMaster)
        {
            if (bDVSrvrProc) //OutputDebugString("SS7Server@OnGW2MSG:Receive SwitchAck Command from Slave Server\n");
			{
				char szDbg[100];
				sprintf(szDbg,"SS7Server@OnGW2MSG:Receive SwitchAck Command from Slave Server\n");
				debug_print(LOG_INFO,szDbg);
			}

            TcpMsg.ucType = GW_Switch;

            TcpMsg.ucPara = 0xff;

            TcpMsg.ucMsu[0] = 0x0;

            for (int i = 0;i < SInfo.ucMaxClient;i++)
            {
                if (Client[i].bActive)
                {
                    TCPServerSendMsg(i, TCPHEAD + 1, (PUCHAR)&TcpMsg);
                    Client[i].ucGWState = SwitchWaitClient;

                    if (bDVSrvrProc) //OutputDebugString("SS7Server@ongw2msg:Send Switch Command to clients\n");
					{
						char szDbg[100];
						sprintf(szDbg,"SS7Server@ongw2msg:Send Switch Command to clients\n");
						debug_print(LOG_INFO,szDbg);
					}
                }
                else
                    Client[i].ucGWState = NoSwitch;
            }

            if (bDVSrvrProc) //OutputDebugString("SS7Server@OnGW2msg:Send Switch Command to clients\n");
			{
				char szDbg[100];
				sprintf(szDbg,"SS7Server@OnGW2msg:Send Switch Command to clients\n");
				debug_print(LOG_INFO,szDbg);
			}

            SInfo.nGwSwitchResult = SwitchWaitClient;
        }

        break;

    case GW_MTP3InfoAck:

        if (SInfo.bMaster)
        {
            TcpMsg.ucType = GW_SwitchSuccess;
            TcpMsg.ucPara = 0xff;
            TcpMsg.ucMsu[0] = 0x0;
            GW2TCPSendMSG(TCPHEAD + 1, (PUCHAR)&TcpMsg);

            for (int i = 0;i < SInfo.ucMaxClient;i++)
                if (Client[i].bActive)
                    TCPServerSendMsg(Client[i].ucIpId, TCPHEAD + 1, (PUCHAR)(&TcpMsg));

            SInfo.nGwSwitchResult = SwitchSuccess;
        }

        break;
	case MTP3_L3ToL4Msu:
		if(SInfo.bEnableLink)
		{

			//printf("pTcpMsg->ucPara=%d\n",pTcpMsg->ucPara);
			pL = &Ss7Link[pTcpMsg->ucPara];
			if(pL->OldMtp2Status.Link_Status != 5)
			{
				for (int u = 0; u < SInfo.nMaxSs7Link; u++)
				{
					if(Ss7Link[u].OldMtp2Status.Link_Status == 5)
					{
						pL = &Ss7Link[u];
						break;
					}
				}
			}
			pMsu=(PMSU)pTcpMsg->ucMsu;

			//printf("get msu len=%d\n",pMsu->wLength);



			if (pMsu->wLength >= (WORD)Mtp3GetL23RFreeBytes(pL->nIndexInSet, pL->nLinkSetNo)) //MTP3-L23无法存放该消息
			{
				wsprintf(szDbgVw, "<Ss7S@OnClntEvnt> ERROR: rcv \"SS7LNK_L2ToL3RcvMSU\" on L@%hu frm C@%hu: len(=%hu) >= L23R !",
						 pTcpMsg->ucPara, 0, pMsu->wLength);
				debug_print(LOG_ERR,szDbgVw);
				break;
			}
			
			Mtp3WriteL2ToL3Msu(pL->nIndexInSet, MTP2RCVMSU, pMsu, pL->nLinkSetNo);	
		}
		break;
	case MTP3_MsuFromL3ToL2:
		int nResult;
		if(SInfo.bEnableLink)
		{
			pL = &Ss7Link[pTcpMsg->ucPara];
			if(pL->OldMtp2Status.Link_Status != 5)
			{
				for (int u = 0; u < SInfo.nMaxSs7Link; u++)
				{
					if(Ss7Link[u].OldMtp2Status.Link_Status == 5)
					{
						pL = &Ss7Link[u];
						break;
					}
				}
			}
			pMsu=(PMSU)pTcpMsg->ucMsu;
			pTcpMsg->ucType = MTP3_MsuFromL3ToL2; 
			pTcpMsg->ucPara = pL->ucLocalPcmNo; 

			TCPServerSendMsg(pL->ucIpId, TCPHEAD + sizeof(WORD) + pMsu->wLength, (PUCHAR)(pTcpMsg));
			if (SInfo.bEnDisplayL32Msu) FIFOPush(&Q_MsgSpy, 0, TCPHEAD + sizeof(WORD) + pMsu->wLength, (PUCHAR)(pTcpMsg));
            pL->dwSendMsuCnt++;  //更新显示消息计数器
		}
		break;
	case SERVER_MTP2LinkStatus:
		if(SInfo.bEnableLink)
		{
			g_dwCount = 0;
			bMtp3OK = pTcpMsg->ucPara;
			if(bMtp3OK)
			{
				SInfo.bPeerMTP3OK = TRUE;
			}
			else
			{
				SInfo.bPeerMTP3OK = FALSE;
			}
		}
		break;
    }
}

//这个函数主要的功能就是处理双网关之间的有关事务
BOOL OnGW2Evnt(WORD wEvent, WORD wLen, PVOID pvMsg)
{
    TCP_MSG   TcpMsg;
    char str[100];

    switch (wEvent)
    {
    case  SOCKET_CONNECTED:
        if (bDVSrvrProc) {
		wsprintf(str, "SS7Server@OnGW2Evnt:Socket connect Success,Master%d\n", SInfo.bMaster);
		
		debug_print(LOG_INFO,str);
 //       OutputDebugString(str);
	}

        SInfo.bGw2Connected = TRUE;

        break;

    case  SOCKET_DISCONNECTED:
        if (bDVSrvrProc) //OutputDebugString("SS7Server@OnGW2Evnt:Socket Disconnect\n");
		{
			char szDbg[100];
			sprintf(szDbg,"SS7Server@OnGW2Evnt:Socket Disconnect\n");
			debug_print(LOG_INFO,szDbg);
		}

        SInfo.bGw2Connected = FALSE;

        break;

    case SOCKET_RCVMSG:
        OnGW2MSG(wLen, pvMsg);

        break;

    case  E_GW_Switch:
        if (SInfo.nGwSwitchResult != NoSwitch)
            return TRUE;

        if (SInfo.bMaster && SInfo.bGw2Connected)
        {
            TcpMsg.ucType = GW_Switch;
            TcpMsg.ucPara = 0xff;
            TcpMsg.ucMsu[0] = 0x00;
            GW2TCPSendMSG(TCPHEAD + 1, (PUCHAR)&TcpMsg);
            SInfo.nGwSwitchResult = SwitchReady;

            if (bDVSrvrProc) //OutputDebugString("Send Switch Command to Slave Server\n");
			{
				char szDbg[100];
				sprintf(szDbg,"Send Switch Command to Slave Server\n");
				debug_print(LOG_INFO,szDbg);
			}

        }
        else
            return FALSE;

        return TRUE;

    case E_GW_EmrgSwitch:
        TcpMsg.ucType = GW_EmrgSwitch;

        TcpMsg.ucPara = 0xff;

        TcpMsg.ucMsu[0] = 0x0;

        for (int i = 0;i < SInfo.ucMaxClient;i++)
            TCPServerSendMsg(i, TCPHEAD + 1, (PUCHAR)(&TcpMsg));

        if (bDVSrvrProc)
        {
            wsprintf(str, "SS7S@OnGW2Evnt:Send EmrgSwitch  Command");
			debug_print(LOG_INFO,str);
//            OutputDebugString(str);
        }

        //++Start++added by liuby for 双网关 05.2.1
        // SInfo.nGwSwitchResult=SwitchSuccess;
        SInfo.bMaster = TRUE;

        SInfo.ucState = SS_MASTER;

        SInfo.nGwSwitchResult = NoSwitch;

        SetMaster(SInfo.bMaster, !SInfo.bGw2Connected);

        for (i = 0;i < SInfo.ucMaxClient;i++)
            Client[i].ucGWState = NoSwitch;

        //++End++added by liuby for 双网关 05.2.1
        break;

#ifdef OS_UNIX
#if 0
    case NetLink_Change:
        //if(SInfo.bMaster)
    {
        TCP_MSG  TcpMsg;
        int     netlink_running =
            ((TCP_MSG*)pvMsg)->ucPara;
        PL3CMD  pL3Cmd = (PL3CMD)TcpMsg.ucMsu;

        if (netlink_running)
            pL3Cmd->L3_L2_Indi = 0x0001; //START
        else
            pL3Cmd->L3_L2_Indi = 0x0002; //STOP

        fprintf(stderr, "\nSend To Link Cmd:%x",
                pL3Cmd->L3_L2_Indi);

        for (int k = 0; k < SInfo.ucMaxSs7Link; k++)
        {
            PSS7LINK pL;
            pL = &Ss7Link[k];
            TcpMsg.ucType = MTP3_CmdFromL3ToL2;
            TcpMsg.ucPara = pL->ucLocalPcmNo;// 链路在本地PCM编号
            TCPServerSendMsg(pL->ucIpId, TCPHEAD + sizeof(L3CMD), (PUCHAR)(&TcpMsg));
            pL->bActive = netlink_running;
        }
    }

    break;

#endif
#endif
    }

    return TRUE;

}

VOID ONDetectGW2()
{
// TCP_MSG   TcpMsg;
    int i, j;

    if (SInfo.nGwSwitchResult == Collision)TGW2 = 0;

    if ((!SInfo.bGw2Connected) && (!SInfo.bMaster))
    {
        if (++TGW2 > 100)
        {
            j = 0;

            for (i = 0;i < SInfo.ucMaxClient;i++)
            {
                if (Client[i].bActive)
                    j++;
            }

            if (j > 0)OnGW2Evnt(E_GW_EmrgSwitch, 0, NULL);

            TGW2 = 0;
        }
    }
    else
        TGW2 = 0;
}

VOID ONGW2Int()
{
    TCP_MSG   TcpMsg;
    int i;

    if ((!SInfo.bGw2Connected) && (SInfo.nGwSwitchResult != SwitchSuccess
                                   && (SInfo.nGwSwitchResult != Collision)))
    {
        SInfo.nGwSwitchResult = NoSwitch;

        for (i = 0;i < SInfo.ucMaxClient;i++)
            Client[i].ucGWState = NoSwitch;
    }

    switch (SInfo.nGwSwitchResult)
    {
    case NoSwitch:
        ONDetectGW2();

        if (++TSync >= 32)
        {
            //发同步信息给别的服务器
            //if (SInfo.bGw2Connected)
            {
                TcpMsg.ucType = GW_Sync;
                TcpMsg.ucPara = 0xff;
				TcpMsg.ucMsu[0] = SInfo.bMaster;	//将本端是主还是从信息发给对方校验
                GW2TCPSendMSG(TCPHEAD + 1, (PUCHAR)&TcpMsg);
            }


//             //发同步信息给客户端
//             if (!SInfo.bMaster)
//             {
//                 for (i = 0;i < SInfo.ucMaxClient;i++)
//                 {
//                     if (Client[i].bActive)
//                     {
//                         TcpMsg.ucType = GW_Sync;
//                         TcpMsg.ucPara = 0xff;
//                         TcpMsg.ucMsu[0] = 0x0;
//                         TCPServerSendMsg(i, TCPHEAD + 1, (PUCHAR)(&TcpMsg));
//                         Client[i].wTcpFreeItem--;
//                     }
//                 }
//             }

            TSync = 0;
        }

        break;

    case SwitchWaitClient:

        for (i = 0;i < SInfo.ucMaxClient;i++)
        {
            if (Client[i].bActive)
            {
                if (Client[i].ucGWState == SwitchClientOK)
                    continue;

                if (Client[i].ucGWState != SwitchWaitClient)
                {
                    TcpMsg.ucType = GW_Switch;
                    TcpMsg.ucPara = 0xff;
                    TcpMsg.ucMsu[0] = 0x0;

                    TCPServerSendMsg(i, TCPHEAD + 1, (PUCHAR)(&TcpMsg));
                    Client[i].ucGWState = SwitchWaitClient;
                    break;
                }
            }
        }

        if (i == SInfo.ucMaxClient)
            SInfo.nGwSwitchResult = SwitchClientOK;

        break;

    case SwitchClientOK:
        // if(CheckServerBufferEmpty())
    {
        // for( i=0;i<=4;i++) //masked by xxb, for 060516-bug-北京亚库-解决双网关不能切换以及Ss7Server.ini参数出错的问题,2006.06.13
        for (i = 0;i <= SInfo.ucMaxLinkSet;i++) //added by xxb, for 060516-bug-北京亚库-解决双网关不能切换以及Ss7Server.ini参数出错的问题,2006.06.13
        {
            TcpMsg.ucType = GW_MTP3Info;
            TcpMsg.ucPara = i;
            DWORD j = MTP3ReadInfo(i, TcpMsg.ucMsu);

            if (j == 0)
            {
                TcpMsg.ucPara = 0xFF;
                GW2TCPSendMSG(TCPHEAD + j, (PUCHAR)&TcpMsg);
                break;
            }
            else
                GW2TCPSendMSG(TCPHEAD + j, (PUCHAR)&TcpMsg);

        }

        SInfo.nGwSwitchResult = SwitchWaitMTP3;
    }

    break;

    case SwitchSuccess:

        if (SInfo.bMaster)
        {
            SInfo.bMaster = FALSE;
            SInfo.ucState = SS_SLAVE;
        }

        else
        {
            SInfo.bMaster = TRUE;
            SInfo.ucState = SS_MASTER;
        }

        SInfo.nGwSwitchResult = NoSwitch;

        SetMaster(SInfo.bMaster, !SInfo.bGw2Connected);

        for (i = 0;i < SInfo.ucMaxClient;i++)
            Client[i].ucGWState = NoSwitch;

        break;
    }
}

VOID ONGW3Int()
{
    TCP_MSG   TcpMsg;

	if (++TSync >= 32)
	{
		//发同步信息给别的服务器
		//if (SInfo.bGw2Connected)
		{
			TcpMsg.ucType = GW_Sync;
			TcpMsg.ucPara = 0xff;
			TcpMsg.ucMsu[0] = 0x0;	//将本端是主还是从信息发给对方校验
			GW3TCPSendMSG(0,TCPHEAD + 1, (PUCHAR)&TcpMsg);
		}
		TSync = 0;
	}
}

BOOL  CheckServerBufferEmpty()
{
    int i;
    //检查发送缓冲是否为空

    for (i = 0;i < SInfo.ucMaxClient;i++)
    {
        for (int j = 0;j < MAX_DPC;j++)
        {
            if (FIFOQueryFreeItem(&Client[i].Q_S4T[j]) < Client[i].Q_S4T[j].dwMaxQueue)
                return FALSE;
        }

        if (FIFOQueryFreeItem(&Client[i].Q_S4SysCmd) < Client[i].Q_S4SysCmd.dwMaxQueue)
            return FALSE;
    }

    if (!MTP3CheckBufferEmpty())
        return FALSE;

    if (!TCPCheckBufferEmpty())
        return FALSE;

    return TRUE;
}

//added by ouyang 2002.10.15 ------------end


//++Start++added by ouyang for Ss7支持14点码,2003.10.21
BOOL  TransformSp14ToSp24(PMSU pSource, PMSU pResult)
{
	unsigned char tmp;
    if (pSource->wLength < 6)
        return FALSE;

    pResult->ucMsgBuf[0] = pSource->ucMsgBuf[0];//SIO

    //DPC
    pResult->ucMsgBuf[1]  = pSource->ucMsgBuf[1] & 0x07; //0000 0xxx

    pResult->ucMsgBuf[2]  = (pSource->ucMsgBuf[1] & 0xf8) >> 3;//0000 0xxx xxxx x000

    pResult->ucMsgBuf[2] |= (pSource->ucMsgBuf[2] & 0x07) << 5;

    pResult->ucMsgBuf[3]  = (pSource->ucMsgBuf[2] & 0x38) >> 3;//00xx x000

    //OPC
    pResult->ucMsgBuf[4]  = (pSource->ucMsgBuf[2] & 0xc0) >> 6;//0000 000x xx00 0000

    pResult->ucMsgBuf[4] |= (pSource->ucMsgBuf[3] & 0x01) << 2;

    pResult->ucMsgBuf[5]  = (pSource->ucMsgBuf[3] & 0xfe) >> 1;//0000 000x xxxx xxx0

    pResult->ucMsgBuf[5] |= (pSource->ucMsgBuf[4] & 0x01) << 7;

    pResult->ucMsgBuf[6]  = (pSource->ucMsgBuf[4] & 0x0e) >> 1;//0000 xxx0

    switch (pSource->ucMsgBuf[0]&0x0f)// modify by xxb, for Ss7子业务字段可配置,2005.02.28
    {
    case SIO_TUP:
        //CIC:12->16
        pResult->ucMsgBuf[7]  = (pSource->ucMsgBuf[4] & 0xf0) >> 4; //0000 xxxx xxxx 0000
        pResult->ucMsgBuf[7] |= (pSource->ucMsgBuf[5] & 0x0f) << 4;
        pResult->ucMsgBuf[8]  = (pSource->ucMsgBuf[5] & 0xf0) >> 4; //xxxx 0000
#ifndef MARVELL_LINUX		
		tmp = pResult->ucMsgBuf[7];
		pResult->ucMsgBuf[7] = pResult->ucMsgBuf[8];
		pResult->ucMsgBuf[8] = tmp;
#endif
        memcpy(&pResult->ucMsgBuf[9], &pSource->ucMsgBuf[6], pSource->wLength - 6);
        pResult->wLength = pSource->wLength + 3;
        break;
	case SIO_SNT:
		//SLS:4->8
        pResult->ucMsgBuf[7]  = (pSource->ucMsgBuf[4] & 0xf0) >> 4; //xxxx 0000
        memcpy(&pResult->ucMsgBuf[8], &pSource->ucMsgBuf[5], pSource->wLength - 5);
		pResult->wLength = pSource->wLength + 3;
		break;
    default:
        //SLS:4->8
        pResult->ucMsgBuf[7]  = (pSource->ucMsgBuf[4] & 0xf0) >> 4; //xxxx 0000

        memcpy(&pResult->ucMsgBuf[8], &pSource->ucMsgBuf[5], pSource->wLength - 5);

#ifndef MARVELL_LINUX
		tmp = pResult->ucMsgBuf[8];
		pResult->ucMsgBuf[8] = pResult->ucMsgBuf[9];
		pResult->ucMsgBuf[9] = tmp;
#endif
        pResult->wLength = pSource->wLength + 3;
        break;
    }

    return TRUE;
}


BOOL  TransformSp24ToSp14(PMSU pSource, PMSU pResult)
{
	unsigned char tmp;
    if (pSource->wLength < 9)
        return FALSE;

    pResult->ucMsgBuf[0] = pSource->ucMsgBuf[0];//SIO

    //DPC
    pResult->ucMsgBuf[1]  = pSource->ucMsgBuf[1] & 0x07;        //0000 0xxx

    pResult->ucMsgBuf[1] |= (pSource->ucMsgBuf[2] & 0x1f) << 3;//0000 0xxx xxxx x000

    pResult->ucMsgBuf[2]  = (pSource->ucMsgBuf[2] & 0xe0) >> 5;

    pResult->ucMsgBuf[2] |= (pSource->ucMsgBuf[3] & 0x07) << 3;//00xx x000

    //OPC
    pResult->ucMsgBuf[2] |= (pSource->ucMsgBuf[4] & 0x03) << 6;//0000 000x xx00 0000

    pResult->ucMsgBuf[3]  = (pSource->ucMsgBuf[4] & 0x04) >> 2;

    pResult->ucMsgBuf[3] |= (pSource->ucMsgBuf[5] & 0x7f) << 1;//0000 000x xxxx xxx0

    pResult->ucMsgBuf[4]  = (pSource->ucMsgBuf[5] & 0x80) >> 7;

    pResult->ucMsgBuf[4] |= (pSource->ucMsgBuf[6] & 0x07) << 1;//0000 xxx0

    switch (pSource->ucMsgBuf[0]&0x0f)// modify by xxb, for Ss7子业务字段可配置,2005.02.28
    {
    case SIO_TUP:
#ifndef MARVELL_LINUX
		tmp = pSource->ucMsgBuf[7];
		pSource->ucMsgBuf[7] = pSource->ucMsgBuf[8];
		pSource->ucMsgBuf[8] = tmp;
#endif
        //CIC:12->16
        pResult->ucMsgBuf[4] |= (pSource->ucMsgBuf[7] & 0x0f) << 4; //0000 xxxx xxxx 0000
        pResult->ucMsgBuf[5]  = (pSource->ucMsgBuf[7] & 0xf0) >> 4;
        pResult->ucMsgBuf[5] |= (pSource->ucMsgBuf[8] & 0x0f) << 4; //xxxx 0000

        memcpy(&pResult->ucMsgBuf[6], &pSource->ucMsgBuf[9], pSource->wLength - 9);
        pResult->wLength = pSource->wLength - 3;
        break;
	case SIO_SNT:
		//SLS:4->8
        pResult->ucMsgBuf[4] |= (pSource->ucMsgBuf[7] & 0x0f) << 4; //xxxx 0000
		memcpy(&pResult->ucMsgBuf[5], &pSource->ucMsgBuf[8], pSource->wLength - 8);
        pResult->wLength = pSource->wLength - 3;
		break;
    default:
        //SLS:4->8
        pResult->ucMsgBuf[4] |= (pSource->ucMsgBuf[7] & 0x0f) << 4; //xxxx 0000

#ifndef MARVELL_LINUX
		tmp = pSource->ucMsgBuf[8];
		pSource->ucMsgBuf[8] = pSource->ucMsgBuf[9];
		pSource->ucMsgBuf[9] = tmp;
#endif

        memcpy(&pResult->ucMsgBuf[5], &pSource->ucMsgBuf[8], pSource->wLength - 8);
        pResult->wLength = pSource->wLength - 3;
        break;
    }

    return TRUE;
}

//++End++added by ouyang for Ss7支持14点码,2003.10.21

//++start++added by ouyang for 提供链路状态,2004.7.7
void SendMtp2StatusToClient(int nLinkNum, WORD wStatus)
{
    PSS7CLIENT pC;
    int i;
    TCP_MSG  TcpMsg;
    int *p;

    for (i = 0;i < SInfo.ucMaxClient; i++)
    {
        pC = &Client[i];

        if (!pC->bActive) continue;

        TcpMsg.ucType = SERVER_MTP2LinkStatus;

        TcpMsg.ucPara = 0;

        p = (int *)TcpMsg.ucMsu;

        *p++ = nLinkNum;

        *p = (int)wStatus;

        FIFOPush(&pC->Q_S4SysCmd, 0, TCPHEAD + 2*sizeof(int), (PUCHAR)(&TcpMsg));

        if (!bDVSrvrProc) continue;

        wsprintf(szDbgVw, "<Ss7S@SndCmdToClnt>:  snd #%d\"MTP2LinkStatus\" =%d to C@%hu",
                 nLinkNum,
                 wStatus,
                 pC->ucIpId);

		debug_print(LOG_INFO,szDbgVw);
//        OutputDebugString(szDbgVw);
    }

}

void SendAllMtp2StatusToClient(PSS7CLIENT pC)
{
    int i;
    TCP_MSG  TcpMsg;

    if (!pC->bActive) return;

    int *p;

    TcpMsg.ucType = SERVER_MaxLink;

    TcpMsg.ucPara = 0;

    p = (int *)TcpMsg.ucMsu;

    *p = SInfo.nMaxSs7Link;

    FIFOPush(&pC->Q_S4SysCmd, 0, TCPHEAD + sizeof(int), (PUCHAR)(&TcpMsg));

    if (bDVSrvrProc)
    {
        wsprintf(szDbgVw, "<Ss7S@SndCmdToClnt>:  snd \"SERVER_MaxLink\" =%d to C@%hu",
                 SInfo.nMaxSs7Link,
                 pC->ucIpId);
		debug_print(LOG_INFO,szDbgVw);
//        OutputDebugString(szDbgVw);
    }

    for (i = 0;i < SInfo.nMaxSs7Link; i++)
    {
        TcpMsg.ucType = SERVER_MTP2LinkStatus;
        TcpMsg.ucPara = 0;
        //TcpMsg.ucMsu[0] = (UCHAR)Ss7Link[i].OldMtp2Status.Link_Status;
        p = (int *)TcpMsg.ucMsu;
        *p++ = i;
        *p = (int)Ss7Link[i].OldMtp2Status.Link_Status;


        FIFOPush(&pC->Q_S4SysCmd, 0, TCPHEAD + 2*sizeof(int), (PUCHAR)(&TcpMsg));

        if (!bDVSrvrProc) continue;

        wsprintf(szDbgVw, "<Ss7S@SndCmdToClnt>:  snd #%d\"MTP2LinkStatus\" =%d to C@%hu",
                 i,
                 TcpMsg.ucMsu[0],
                 pC->ucIpId);
		debug_print(LOG_INFO,szDbgVw);
//        OutputDebugString(szDbgVw);
    }

}

//++End++added by ouyang for 提供链路状态,2004.7.7

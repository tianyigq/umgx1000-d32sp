//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//修改记录
//1、标记by xxh for open bus, 2003.6.24
// 开放总线，实现和异卡互连，实现从卡配置

//文件名称：Ssmapi.cpp
//摘    要：SSm输出函数部分
//
#include "platform/compat.h"

#if defined(OS_MSWIN)
#include <windows.h>
#include <stdio.h>
// #define dprintf(fmt, arg...)
#endif


#include "shssm.h"
#include "hwdll.h" //appended by xxb for 恒生,01.09,2002
#include "index.h"
#include "ss1func.h"
#include "stbusfunc.h"
#include "conf.h"
#include "pcm.h"
#include "DSTRouter.h" //added by yxh for DST, 2006.6.15
#include "Spy.h"//added by ouyang for spy,2003.7.28
#include "fskfunc.h" //added by yy for SC-5490
#include "SipExport.h"
#include "SipLogical.h"
#include "tup.h"
#include "Isup.h" //added by ouyang for isup,2003.9.20
#include "em.h" //added by LCL for support CAS, 2006.01.05
#include "emc.h" //added by fr for support em analog,2011.09.20

#include "IsdnCall.h"
#include "IPRecorder.h"
//+++start+++ added by cxq for 呼入通道所对应的link组,05.11.01
#include "Ss7Clnt.h"
#include "mediach.h"
//+++ end +++ added by cxq for 呼入通道所对应的link组,05.11.01
#include "../adapter-octvoc/octvoc_source/Common.h"

typedef struct _tagSIPTRUNKPARAM
{
	//该结构体由SMGSvr传递到A3，用于按中继方式配置SIP参数，需要同步修改

	BOOL bSendRel;                 //发送100rel
	BOOL bEnableSipSessionExpires; //会话定时器：
	int  nSipSessionExpiresMin;    //定时器最小时间(秒)
	int  nSipSessionExpires;	   //定时器超时时间(秒)
	BOOL bInviteAddToContent;      //INVITE消息To字段添加内容
	char szSipInviteToContent[128];
}SIPTRUNKPARAM,*PSIPTRUNKPARAM;

extern BOOL bOpenISDNApi;   //appended by cxg, 2002.08.12

extern DPCLIST DpcList[MAX_DPC]; //added by cxq for 呼入通道所对应的link组,05.11.01

extern BOOL bOpenIsupApi;   //added by ouyang for isup,2003.9.20`

extern u64 g_au64RtpLostFraction[4];
extern BOOL ValidatePcmNo(int nPcmNo);

extern void Ss1ToStep(PCH_INFO pCh, int nNewStep);

extern BOOL bAutoHandleIsdn;	//SC-2364 for SsmCheckIsdnMsu crash,when AutoHandleIsdn=1(default)

extern unsigned char l2atab[256]; //Add by pgy SC-3069 for PCM8 Mem Rec & Play,2009/06/11

extern DEBUG_OP DbgLog;

extern CRITICAL_SECTION csSipGlobalLock;

#define  HW_HALF_BUFSIZE		800

extern int g_nOctNum;

extern int GetHangupReasonType(PCH_INFO pCh);

extern BOOL ISDNApiIsOpen();
extern int ISDNPickup(int nUserOrNet, int ch);
extern int ISDNHangup(int nUserOrNet, int ch);
extern int ISDNSetHangupRzn(PCH_INFO pCh, int nReason);
//extern int ISDNSearchIdleCalloutCh(int nUserOrNet,DWORD dwSearchPcm=0xffffffff); //masked by xxj for OS-2863 指定通道区间搜索空闲呼出通道 2012.11.06
extern int ISDNSearchIdleCalloutCh(int nUserOrNet,DWORD dwSearchPcm = -1, int nSearchMode = SEARCH_ALLPCM); //masked by xxj for OS-2863 指定通道区间搜索空闲呼出通道 2012.11.06
extern int ISDNHangupEx(int nUserOrNet, int ch, int nReason);
extern int ISDNAutoDial(int nUserOrNet, int ch, LPCSTR szPhoNum); 
extern int ISDNSetDialAddr(int nUserOrNet, int ch, LPCSTR lpSubAddress,UCHAR ucSubAddressLen);
extern int ISDNAppendPhoNum(int nUserOrNet, int ch, LPCSTR szPhoNum);

extern int ISDNGetChStateKeepTime(int nUserOrNet, int ch);
extern int ISDNSetAutoCallDirection(int nUserOrNet, int ch, int nDirection);
extern int ISDNGetAutoCallDirection(int nUserOrNet, int ch, int * pnDirection);
extern int ISDNSetTxCallerId(int nUserOrNet, int ch, LPSTR pszTxCallerId);
extern int ISDNGetTxCallerId(int nUserOrNet, int ch, LPSTR pszTxCallerId);
extern int ISDNGetCallerId(int nUserOrNet, int ch, LPSTR szTxCallerId);
extern int ISDNGetPhoNumLen(int nUserOrNet, int ch);
extern int ISDNGetPhoNumStr(int nUserOrNet, int ch, LPSTR pszPhoNum);
extern VOID ISDNTxDtmf(PCH_INFO pCh, LPCSTR pszDtmf, int nLen);
extern int ISDNGet1stPhoNumStr(int nUserOrNet, int ch, LPSTR pszPhoNum);  //add by wangjiang 2002.5.19

extern int ISDNBlockLocalCh(int nUserOrNet, int ch); //add by wangjiang 2002.12.12
extern int ISDNUnBlockLocalCh(int nUserOrNet, int ch); //add by wangjiang 2002.12.12
extern int ISDNGetLocalChBlockStatus(int nUserOrNet, int ch); //add by xudong 2014.10.28

extern BOOL ValidateOvrlEnrgDtrmTime(WORD wMinTime, WORD wMaxTime); // added by xxh for 北京强讯, 2002.03.22
extern BOOL ValidateOvrlEnrgLevel(WORD value);      // added by xxh for 北京强讯, 2002.03.22

extern int  SetNoModuleChBusRec(PCH_INFO pCh, int bBusRec); //added by xxh for 10f, 2004.5.16

extern int ISDNSetKB(int nUserOrNet, int ch, BYTE btSigKB);    //add by JK shi for 支持SetKB功能
extern int ISDNEnableAutoSendKB(int nUserOrNet, int ch, BOOL bEnable); //add by JK shi for 支持SetKB功能
extern int ISDNGetAutoSendKBFlag(int nUserOrNet, int ch);    //add by JK shi for 支持SetKB功能
extern int ISDNGetKB(int nUserOrNet, int ch);       //add by JK shi for 支持SetKB功能
extern void ISDNSetMaxWaitAutoDialAnswerTime(WORD wSeconds);//added by yy for SC-3602, 2009.12.01 
extern int ISDNSetMaxWaitAutoDialAnswerTimeEx(int nUserOrNet, int ch, int wSeconds);// +++start+++ added by yy for SC-5215, 2010.08.24

extern int ISDNSetTxOriginalCallerID(int nUserOrNet, int ch, BYTE* pszTxCallerId);

extern int IsSpyPcm(int nLocPcm, int *nPcm); //add by JK Shi for 10F, 监控状态输出

extern void SetFskEchoCanc(PCH_INFO pCh, int nFlag); // added by xxh for FskEchoCancelDelay, 2005.1.10
extern int GetFskEchoCanc(PCH_INFO pCh);    // added by xxh for FskEchoCancelDelay, 2005.1.10

extern BOOL CheckIPForm(const LPSTR lpIPaddr);
extern int SipGetIPbyDomainName(char* DomainName, char *IPAddress);

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@ INITIALIZATION OPERATION  @@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

//add by JK Shi for Isdn消息输出,begin
extern PISDN_MSG_BUFFER Isdn_Msg_Buffer;
extern int DSS1_Get_Item(int nReadOffset, int nWriteOffset, int nIndexSize);
extern int DSS1_Get_PC_Free(int *pIndexBaseAddr, int nReadOffset, int nWriteOffset, int nIndexSize, int nBufferSize);
extern int CheckIsdnMsu(int LinkerNum);  //add by JK Shi for 北京强讯 检查消息使用 2005-7-18
//add by JK Shi for Isdn消息输出,end

//add for 大连天信-接收用户自定义主叫号码, 2006-11-21, begin
extern int ISDNGetUserCallerId(int nUserOrNet, int ch, LPSTR szTxCallerId);
//add for 大连天信-接收用户自定义主叫号码, 2006-11-21, end

extern UCHAR CharToIsupPhoNum(char c); //added by cxq for 带号码改发信息的REL, 2006.07.03
extern void ChannelToNextStep(PCH_INFO pCh, int nNewStep); // added by lgj for add SsmTxFlashEx, 2007.06.25


//add by JKS for 万腾-得到号码类型 2007.12.10, 0
extern int ISDNSetNumType(int nUserOrNet, int ch, int nNumClass, int nNumType);
extern int ISDNGetNumType(int nUserOrNet, int ch, int nNumClass, int* pNumType);
//add by JKS for 万腾-得到号码类型 2007.12.10, 1


//add by JK for 强讯-计费 2007.12.10
extern int ISDNSetCharge(int nUserOrNet, int ch, int ChargeFlag);
//add by JK for 强讯-计费 2007.12.10
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
extern int ISDNSetLogEnable(int nUserOrNet, int nLogEnable,int nLogCreatMode);
extern int ISDNSetLogAttribute(int nUserOrNet,int nLogCreatPeriod,int nLogMaxKeep,int nLogMaxPeriod,LPCSTR pLogFilePath);
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

extern void WriteLog(int ch,char *pMsg);
extern int	ISDNGetUserInfo(int nUserOrNet, int ch, PUCHAR pUUI);
extern  int	ISDNGetRedirReason(int nUserOrNet, int ch);	//added by wangfeng for sc-5268, 2010.09.07
extern int	ISDNGetRedirectNum(int nUserOrNet, int ch, LPSTR szRedirectNum);	//added by wangfeng for sc-5268, 2010.09.07
extern int	ISDNSetUserInfo(int nUserOrNet, int ch, PUCHAR pUUI,WORD wLen);
#ifdef OCT_LINUX
extern int GetMaxPcm(int nBId);
#endif
//++Start++ added by xiaxinjun for OS-1669 2012.07.17
#ifdef OS_MSWIN
void exec_cmdline( char *cmdline )
{
    STARTUPINFO si;
    PROCESS_INFORMATION pi;

    ZeroMemory( &si, sizeof(si) );
    si.cb = sizeof(si);
    ZeroMemory( &pi, sizeof(pi) );

    // Start the child process. 
    if( !CreateProcess( NULL,   // No module name (use command line)
        cmdline,        // Command line
        NULL,           // Process handle not inheritable
        NULL,           // Thread handle not inheritable
        FALSE,          // Set handle inheritance to FALSE
        0,              // No creation flags
        NULL,           // Use parent's environment block
        NULL,           // Use parent's starting directory 
        &si,            // Pointer to STARTUPINFO structure
        &pi )           // Pointer to PROCESS_INFORMATION structure
    ) 
    {
        printf( "CreateProcess failed (%d).\n", GetLastError() );
        return;
    }

    // Wait until child process exits.
    WaitForSingleObject( pi.hProcess, INFINITE );

    // Close process and thread handles. 
    CloseHandle( pi.hProcess );
    CloseHandle( pi.hThread );
}
#endif
//++End++ added by xiaxinjun for OS-1669 2012.07.17

// #ifdef __linux__//modify by yy for SC-5915
// pthread_key_t szDbgApi_key;
// pthread_key_t szDbgApi0_key;
// pthread_key_t DbgApiCh_key;
// 
// void free_dbgapi_buffer(void* buf)
// {
// 	free(buf);
// }
//#endif

//RETURN:
// -2:  Driver already loaded
// -1:  operation failed because error occured
//  0:  initialization succeeds
int WINAPI SsmStartCti(LPCSTR lpSsmCfgFileName, LPCSTR lpIndexCfgFileName)
{

#ifdef SHP_A3_TRACE
    // appended by cxg,02.20,2002 for API-DEBUG
    // Cfg.bApiDbg has not been initialized right now
	APIDEBUG_PROLOG();
	if (NULL == lpSsmCfgFileName && NULL == lpIndexCfgFileName)
		wsprintf(szDbgApi, "<API> SsmStartCti(NULL,NULL): ");
	else if (NULL == lpSsmCfgFileName)
		wsprintf(szDbgApi, "<API> SsmStartCti(NULL,\"%s\"): ", lpIndexCfgFileName);
	else if (NULL == lpIndexCfgFileName)
		wsprintf(szDbgApi, "<API> SsmStartCti(\"%s\",NULL): ", lpSsmCfgFileName);
    else 
		wsprintf(szDbgApi, "<API> SsmStartCti(\"%s\",\"%s\"): ", lpSsmCfgFileName, lpIndexCfgFileName);

#endif
    //+++start+++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    if ((lpSsmCfgFileName && strlen(lpSsmCfgFileName) >= MAX_PATH)
		|| (lpIndexCfgFileName && strlen(lpIndexCfgFileName) >= MAX_PATH))
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Length of lpSsmCfgFileName and lpIndexCfgFileName must less than %d", MAX_PATH);
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowError();
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	     return -1;
    }

    //+++ end +++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    char fnCfg[MAX_PATH] = ""; //added by xxb for 支持多卡多进程, 2004.09.01

    LPCTSTR lpSec, lpKey; //added by xxb for 支持多卡多进程, 2004.09.01

	/* +++ start +++ add by jince problem:OS-2111 */
    int ChApp;
	PCH_INFO pCh;
	/* +++ end +++ 2012.10.23*/

    //+++BEGIN+++ added by xxb for 支持多卡多进程, 2004.09.01
    if (!CheckConfigFile(lpSsmCfgFileName, "ShConfig.ini", fnCfg)) return -1;

	//++Start++ added by xiaxinjun for OS-1669 2012.07.17
#ifdef OS_MSWIN
	if (strcmp(Cfg.privatepatch, "voicegate") == 0)
	{
		exec_cmdline("ss7linkd /Unregserver");
		int	count = 0;
		while (IsSsmLoaded())
		{
			Sleep(20);
			count++;
			if (count>150) break;
		}
	}
#endif
	//++End++ added by xiaxinjun for OS-1669 2012.07.17

    //[SystemConfig] section
    lpSec = "SystemConfig";

    lpKey = "MultiCardMultiProcess";

    bMultiCardMultiProcess = GetPrivateProfileInt(lpSec, lpKey, 0, fnCfg);

    //bMultiCardMultiProcess =TRUE;
    //+++END+++ added by xxb for 支持多卡多进程, 2004.09.01
#ifdef OS_UNIX
    bMultiCardMultiProcess = TRUE;

#endif

    EnterCriticalSection(&csCloseBoardLock);//added by yy for MN-406 
    //if (!bMultiCardMultiProcess)//masked by jyp for 多卡多进程 SC-3299, 2009-8-11
    {
        if (IsSsmLoaded())
        {
#ifdef SHP_A3_TRACE
            //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
            wsprintf(szDbgApi0, "return=ERROR: SHP_A3.DLL already loaded");
            strcat(szDbgApi, szDbgApi0);
            //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
            OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
	    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
	    LeaveCriticalSection(&csCloseBoardLock);//added by yy for MN-406 
#endif
            return -2;
        }
    }

    OpenSsmApi(FALSE);

    if (!StartSsm(lpSsmCfgFileName, 0, NULL))
    {
#ifdef SHP_A3_TRACE
        //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
        wsprintf(szDbgApi0, "return=ERROR: %s", szSsmErrMsg);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
        //++++END++++ appended by cxg,02.20,2002 for API-DEBUG

		if(DbgLog.nSystemInfoLogEnable==OUTPUT_TO_LOG||DbgLog.nSystemInfoLogEnable==OUTPUT_TO_DEBUGVIEW)
		{
			PrintSystemInfo(szDbgApi,FALSE);
		}
#endif
		LeaveCriticalSection(&csCloseBoardLock);//added by yy for MN-406 
        return -1;
    }

    if (!LoadIndexIniFile(lpIndexCfgFileName))
    {
        char szErrMsgBuf[300];    //appended by cxg,09.28,2001
        strcpy(szErrMsgBuf, szSsmErrMsg); //appended by cxg,09.28,2001

        CloseSsm();

        strcpy(szSsmErrMsg, szErrMsgBuf); //appended by cxg,09.28,2001
#ifdef SHP_A3_TRACE
        //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
        wsprintf(szDbgApi0, "return=ERROR: %s", szSsmErrMsg);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
        //++++END++++ appended by cxg,02.20,2002 for API-DEBUG

		if(DbgLog.nSystemInfoLogEnable==OUTPUT_TO_LOG||DbgLog.nSystemInfoLogEnable==OUTPUT_TO_DEBUGVIEW)
		{
			PrintSystemInfo(szDbgApi,FALSE);
		}
#endif
		LeaveCriticalSection(&csCloseBoardLock);//added by yy for MN-406 
		return -1;
    }

    SetSsmLoadedFlag(TRUE);

    OpenSsmApi(TRUE);

	if(DbgLog.nSystemInfoLogEnable==OUTPUT_TO_LOG||DbgLog.nSystemInfoLogEnable==OUTPUT_TO_DEBUGVIEW)
	{
		PrintSystemInfo("1010101010101010010101010010101011110101010101110001",FALSE);
	}

#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowOK();

#endif

	SSM_VERSION dllVersion;		//added by wangfeng for sc-4127, 2010.06.01
	SsmGetDllVersion(&dllVersion);		//added by wangfeng for sc-4127, 2010.06.01

    if (Cfg.bLoadAsSIU) // Added by xxb,2002.12.24 for 独立网关
    {
        int i, j;

        for (i = 0; i < Cfg.nTotalBoards; i++)
        {
            if (Board[i].nMaxBoardCh == 60 && Board[i].nType == SSM_SHD_X0A_CT_PCI)
            {
                PCH_INFO pCh1, pCh2;

                for (int j = 0; j < 30; j++)
                {
                    pCh1 = Board[i].pCh + j;
                    pCh2 = Board[i].pCh + j + 30;
                    SsmTalkWith(pCh1->nAppCh, pCh2->nAppCh);
                }
            }
        }

        //+++start+++ added by cxq for SHD-120A-CT/SS7 支持配置项LoadShp_a3AsSIU=1, 2007.08.27
        for (i = 0; i < Cfg.nTotalBoards; i++)
        {
            if (Board[i].nMaxBoardCh == 120 && Board[i].nType == SSM_SHD_X0A_CT_PCI)
            {
                PCH_INFO pCh1, pCh2;

                for (j = 0; j < 60; j++)
                {
                    pCh1 = Board[i].pCh + j;
                    pCh2 = Board[i].pCh + j + 60;
                    SsmTalkWith(pCh1->nAppCh, pCh2->nAppCh);
                }
            }
        }

        //+++ end +++ added by cxq for SHD-120A-CT/SS7 支持配置项LoadShp_a3AsSIU=1, 2007.08.27
    } // end if(Cfg.bLoadAsSIU)

	/* +++ start +++ add by jince problem:OS-2111 初始化HungupReason*/
	for ( ChApp = 0 ;ChApp < Cfg.nMaxAppCh;ChApp++)
	{
        if (Board[pAppCh[ChApp].nBId].nType != SSM_SHN_1ST_GENERATION && 
			Board[pAppCh[ChApp].nBId].nType !=SSM_SHN_2ND_GENERATION)
        {
			continue;
        }
		else
		{
			pCh = &Board[pAppCh[ChApp].nBId].pCh[pAppCh[ChApp].nBCh];
			pCh->HangupReason = -1;
			pCh->nShaihaoResult = 0;
		}
	}
	/* +++ end +++ 2012.10.23*/

    LeaveCriticalSection(&csCloseBoardLock);//added by yy for MN-406 

    return 0;
}

//RETURN:
// -2:  Driver already loaded
// -1:  operation failed because error occured
//  0:  initialization succeeds
int WINAPI SsmStartCtiEx(LPCSTR lpSsmCfgFileName, LPCSTR lpIndexCfgFileName, BOOL bEnable, PEVENT_SET_INFO pEventSet)
{
// #ifdef __linux__//modify by yy for SC-5915
//     pthread_key_create(&szDbgApi_key,free_dbgapi_buffer);
//     pthread_key_create(&szDbgApi0_key,free_dbgapi_buffer);
//     pthread_key_create(&DbgApiCh_key,free_dbgapi_buffer);
//#endif
#ifdef SHP_A3_TRACE
    // appended by cxg,02.20,2002 for API-DEBUG
    // Cfg.bApiDbg has not been initialized right now
	APIDEBUG_PROLOG();
	if (NULL == lpSsmCfgFileName && NULL == lpIndexCfgFileName)
		wsprintf(szDbgApi, "<API> SsmStartCtiEx(NULL,NULL,%d,%p): ", bEnable, pEventSet);
	else if (NULL == lpSsmCfgFileName)
		wsprintf(szDbgApi, "<API> SsmStartCtiEx(NULL,\"%s\",%d,%p): ", lpIndexCfgFileName, bEnable, pEventSet);
	else if (NULL == lpIndexCfgFileName)
		wsprintf(szDbgApi, "<API> SsmStartCtiEx(\"%s\",NULL,%d,%p): ", lpSsmCfgFileName, bEnable, pEventSet);
    else 
		wsprintf(szDbgApi, "<API> SsmStartCtiEx(\"%s\",\"%s\",%d,%p): ", lpSsmCfgFileName, lpIndexCfgFileName, bEnable, pEventSet);

#endif
    //+++start+++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    if ((lpSsmCfgFileName && strlen(lpSsmCfgFileName) >= MAX_PATH)
		|| (lpIndexCfgFileName && strlen(lpIndexCfgFileName) >= MAX_PATH))
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Length of lpSsmCfgFileName and lpIndexCfgFileName must less than %d", MAX_PATH);
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowError();
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	     return -1;
    }

    //+++ end +++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    char fnCfg[MAX_PATH] = ""; //added by xxb for 支持多卡多进程, 2004.09.01

    LPCTSTR lpSec, lpKey; //added by xxb for 支持多卡多进程, 2004.09.01

    //+++BEGIN+++ added by xxb for 支持多卡多进程, 2004.09.01
    if (!CheckConfigFile(lpSsmCfgFileName, "ShConfig.ini", fnCfg)) return -1;
	//++Start++ added by xiaxinjun for OS-1669 2012.07.17
#ifdef OS_MSWIN
	if (strcmp(Cfg.privatepatch, "voicegate") == 0)
	{
		exec_cmdline("ss7linkd /Unregserver");
		int	count = 0;
		while (IsSsmLoaded())
		{
			Sleep(20);
			count++;
			if (count>150) break;
		}
	}
#endif
	//++End++ added by xiaxinjun for OS-1669 2012.07.17
    //[SystemConfig] section
    lpSec = "SystemConfig";

    lpKey = "MultiCardMultiProcess";

    bMultiCardMultiProcess = GetPrivateProfileInt(lpSec, lpKey, 0, fnCfg);

    //bMultiCardMultiProcess =TRUE;
    //+++END+++ added by xxb for 支持多卡多进程, 2004.09.01
#ifdef OS_UNIX
    bMultiCardMultiProcess = TRUE;

#endif

    //if (!bMultiCardMultiProcess)//masked by jyp for 多卡多进程 SC-3299, 2009-8-11
    {
        if (IsSsmLoaded())
        {
#ifdef SHP_A3_TRACE
            //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
            wsprintf(szDbgApi0, "return=ERROR: SHP_A3.DLL already loaded");
            strcat(szDbgApi, szDbgApi0);
            //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
            OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
            //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
#endif
            return -2;
        }
    }

    OpenSsmApi(FALSE);

    if (!StartSsm(lpSsmCfgFileName, bEnable, pEventSet))
    {
#ifdef SHP_A3_TRACE
        //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
        wsprintf(szDbgApi0, "return=ERROR: %s", szSsmErrMsg);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
        //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
#endif	
        return -1;
    }

    if (!LoadIndexIniFile(lpIndexCfgFileName))
    {
        char szErrMsgBuf[300];    //appended by cxg,09.28,2001
        strcpy(szErrMsgBuf, szSsmErrMsg); //appended by cxg,09.28,2001

        CloseSsm();

        strcpy(szSsmErrMsg, szErrMsgBuf); //appended by cxg,09.28,2001
#ifdef SHP_A3_TRACE
        //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
        wsprintf(szDbgApi0, "return=ERROR: %s", szSsmErrMsg);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
        //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
#endif
        return -1;
    }

    SetSsmLoadedFlag(TRUE);

    OpenSsmApi(TRUE);
#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowOK();

#endif

#ifdef OS_MSWIN
	SSM_VERSION dllVersion;		//added by wangfeng for sc-4127, 2010.06.01
	SsmGetDllVersion(&dllVersion);		//added by wangfeng for sc-4127, 2010.06.01
#endif

    if (Cfg.bLoadAsSIU) // Added by xxb,2002.12.24 for 独立网关
    {
        int i, j;

        for (i = 0; i < Cfg.nTotalBoards; i++)
        {
            if (Board[i].nMaxBoardCh == 60 && Board[i].nType == SSM_SHD_X0A_CT_PCI)
            {
                PCH_INFO pCh1, pCh2;

                for (int j = 0; j < 30; j++)
                {
                    pCh1 = Board[i].pCh + j;
                    pCh2 = Board[i].pCh + j + 30;
                    SsmTalkWith(pCh1->nAppCh, pCh2->nAppCh);
                }
            }
        }

        //+++start+++ added by cxq for SHD-120A-CT/SS7 支持配置项LoadShp_a3AsSIU=1, 2007.08.27
        for (i = 0; i < Cfg.nTotalBoards; i++)
        {
            if (Board[i].nMaxBoardCh == 120 && Board[i].nType == SSM_SHD_X0A_CT_PCI)
            {
                PCH_INFO pCh1, pCh2;

                for (j = 0; j < 60; j++)
                {
                    pCh1 = Board[i].pCh + j;
                    pCh2 = Board[i].pCh + j + 60;
                    SsmTalkWith(pCh1->nAppCh, pCh2->nAppCh);
                }
            }
        }

        //+++ end +++ added by cxq for SHD-120A-CT/SS7 支持配置项LoadShp_a3AsSIU=1, 2007.08.27
    } // end if(Cfg.bLoadAsSIU)

    return 0;
}

//++Start++ added by xiaxinjun for OS-1669 2012.07.17
//RETURN:
// -2:  Driver already loaded
// -1:  operation failed because error occured
//  0:  initialization succeeds
int WINAPI SsmStartCti_ss7d(LPSTR lpSsmCfgFileName, LPSTR lpIndexCfgFileName)
{
#ifdef OS_MSWIN
    //+++start+++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    if (strlen(lpSsmCfgFileName) >= MAX_PATH || strlen(lpIndexCfgFileName) >= MAX_PATH)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Length of lpSsmCfgFileName and lpIndexCfgFileName must less than %d", MAX_PATH);
        return -1;
    }

    //+++ end +++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    char fnCfg[MAX_PATH] = ""; //added by xxb for 支持多卡多进程, 2004.09.01

    LPCTSTR lpSec, lpKey; //added by xxb for 支持多卡多进程, 2004.09.01

#ifdef SHP_A3_TRACE
    // appended by cxg,02.20,2002 for API-DEBUG
    // Cfg.bApiDbg has not been initialized right now
	APIDEBUG_PROLOG();
    wsprintf(szDbgApi, "<API> SsmStartCti_ss7d(\"%s\",\"%s\"): ", lpSsmCfgFileName, lpIndexCfgFileName);

#endif
    //+++BEGIN+++ added by xxb for 支持多卡多进程, 2004.09.01
    if (!CheckConfigFile(lpSsmCfgFileName, "ShConfig.ini", fnCfg)) return -1;

    //[SystemConfig] section
    lpSec = "SystemConfig";

    lpKey = "MultiCardMultiProcess";

    bMultiCardMultiProcess = GetPrivateProfileInt(lpSec, lpKey, 0, fnCfg);

    //bMultiCardMultiProcess =TRUE;
    //+++END+++ added by xxb for 支持多卡多进程, 2004.09.01
#ifdef OS_UNIX
    bMultiCardMultiProcess = TRUE;

#endif

    //if (!bMultiCardMultiProcess)//masked by jyp for 多卡多进程 SC-3299, 2009-8-11
    {
        if (IsSsmLoaded())
        {
#ifdef SHP_A3_TRACE
            //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
            wsprintf(szDbgApi0, "return=ERROR: SHP_A3.DLL already loaded");
            strcat(szDbgApi, szDbgApi0);
            //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
            OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
            //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
#endif
            return -2;
        }
    }

    OpenSsmApi(FALSE);

    if (!StartSsm(lpSsmCfgFileName, 0, NULL))
    {
#ifdef SHP_A3_TRACE
        //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
        wsprintf(szDbgApi0, "return=ERROR: %s", szSsmErrMsg);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
        //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
#endif
        return -1;
    }

    if (!LoadIndexIniFile(lpIndexCfgFileName))
    {
        char szErrMsgBuf[300];    //appended by cxg,09.28,2001
        strcpy(szErrMsgBuf, szSsmErrMsg); //appended by cxg,09.28,2001

        CloseSsm();

        strcpy(szSsmErrMsg, szErrMsgBuf); //appended by cxg,09.28,2001
#ifdef SHP_A3_TRACE
        //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
        wsprintf(szDbgApi0, "return=ERROR: %s", szSsmErrMsg);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
        //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
#endif
        return -1;
    }

    SetSsmLoadedFlag(TRUE);

    OpenSsmApi(TRUE);
#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowOK();

#endif

    if (Cfg.bLoadAsSIU) // Added by xxb,2002.12.24 for 独立网关
    {
        int i, j;

        for (i = 0; i < Cfg.nTotalBoards; i++)
        {
            if (Board[i].nMaxBoardCh == 60 && Board[i].nType == SSM_SHD_X0A_CT_PCI)
            {
                PCH_INFO pCh1, pCh2;

                for (int j = 0; j < 30; j++)
                {
                    pCh1 = Board[i].pCh + j;
                    pCh2 = Board[i].pCh + j + 30;
                    SsmTalkWith(pCh1->nAppCh, pCh2->nAppCh);
                }
            }
        }

        //+++start+++ added by cxq for SHD-120A-CT/SS7 支持配置项LoadShp_a3AsSIU=1, 2007.08.27
        for (i = 0; i < Cfg.nTotalBoards; i++)
        {
            if (Board[i].nMaxBoardCh == 120 && Board[i].nType == SSM_SHD_X0A_CT_PCI)
            {
                PCH_INFO pCh1, pCh2;

                for (j = 0; j < 60; j++)
                {
                    pCh1 = Board[i].pCh + j;
                    pCh2 = Board[i].pCh + j + 60;
                    SsmTalkWith(pCh1->nAppCh, pCh2->nAppCh);
                }
            }
        }

        //+++ end +++ added by cxq for SHD-120A-CT/SS7 支持配置项LoadShp_a3AsSIU=1, 2007.08.27
    } // end if(Cfg.bLoadAsSIU)

    return 0;
#else
	return -1;
#endif
}
//++End++ added by xiaxinjun for OS-1669 2012.07.17


void WINAPI SsmSetDV(BOOL bEnable)
{
    Cfg.bApiDbg = bEnable;
}

BOOL WINAPI SsmGetDV(void)
{
    return Cfg.bApiDbg;
}

int WINAPI SsmCloseCti()
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmCloseCti( ): ");

#endif
    EnterCriticalSection(&csCloseBoardLock);//added by yy for MN-406 
    if (!IsSsmLoaded())
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
        {
            strcat(szDbgApi, "return=ERROR: SHP_A3.DLL not loaded");
            //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
            OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
        }    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG

#endif
	LeaveCriticalSection(&csCloseBoardLock);//added by yy for MN-406 
	return 1;
    }

    if (!bOpenSsmAPI)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
        {
            strcat(szDbgApi, "return=ERROR: SHP_A3.DLL not loaded");
            //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
            OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
        }    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG

#endif
	LeaveCriticalSection(&csCloseBoardLock);//added by yy for MN-406 
	return 1;
    }

    OpenSsmApi(FALSE);
// SS1StopCallProcOnExit(); // masked by cxg for event-driving mode, 2002.04.29
    //CloseConf();

    CloseSsm();
    UnloadIndex();
    SetSsmLoadedFlag(FALSE);
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();
#endif
	DbgLog.bCloseCti = TRUE;
	CloseLog(SHCTI_ALL_LOG);//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
// #ifdef __linux__//modiby by yy for SC-5915.
//     free_dbgapi_buffer(pthread_getspecific(szDbgApi_key));
//     free_dbgapi_buffer(pthread_getspecific(szDbgApi0_key));
//     free_dbgapi_buffer(pthread_getspecific(DbgApiCh_key));
// 
//     pthread_key_delete(szDbgApi_key);
//     pthread_key_delete(szDbgApi0_key);
//     pthread_key_delete(DbgApiCh_key);
//#endif
	//++Start++ added by xiaxinjun for OS-1669 2012.07.17
#ifdef OS_MSWIN	
	if (strcmp(Cfg.privatepatch, "voicegate") == 0)
	{
		exec_cmdline("ss7linkd /Service");
	}
#endif
	//++End++ added by xiaxinjun for OS-1669 2012.07.17
	LeaveCriticalSection(&csCloseBoardLock);//added by yy for MN-406 
    return 1;
}

//++Start++ added by xiaxinjun for OS-1669 2012.07.17
int WINAPI SsmCloseCti_ss7d()
{
#ifdef OS_MSWIN
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmCloseCti( ): ");

#endif
    if (!IsSsmLoaded())
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
        {
            strcat(szDbgApi, "return=ERROR: SHP_A3.DLL not loaded");
            //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
            OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
        }    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG

#endif
        return 1;
    }

    if (!bOpenSsmAPI)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
        {
            strcat(szDbgApi, "return=ERROR: SHP_A3.DLL not loaded");
            //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
            OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
        }    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG

#endif
        return 1;
    }

    OpenSsmApi(FALSE);

// SS1StopCallProcOnExit(); // masked by cxg for event-driving mode, 2002.04.29
    //CloseConf();

    CloseSsm();
    UnloadIndex();
    SetSsmLoadedFlag(FALSE);

#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return 1;
#else
	return 1;
#endif
}
//++End++ added by xiaxinjun for OS-1669 2012.07.17

int WINAPI SsmCloseCti8A8U()
{
    if (!IsSsmLoaded()) return 1;

    OpenSsmApi(FALSE);

    CloseSsm();

    UnloadIndex();

    SetSsmLoadedFlag(FALSE);

    return 1;
}

//+++start+++ added by xxh for Write api To Log, 2006.12.11
int WINAPI SsmSetLogOutput(int nAPIDbg, int nEventStart, int nEventEnd, int nChStart, int nChEnd, DWORD dwReserve)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetLogState(%d, %d, %d, %d, %d, %d): ", nAPIDbg, nEventStart, nEventEnd, nChStart, nChEnd, dwReserve);

#endif
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Unsupport this fouction!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();
#endif
        return -1;
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	/*
    if (nAPIDbg >= OUTPUT_MSG_API_END || nAPIDbg <= OUTPUT_DEBUG_NULL)
    {
        Cfg.bApiDbg = OUTPUT_DEBUG_NULL;
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowOK();

#endif
        return 1;
    }

    Cfg.bApiDbg = nAPIDbg;

    if (Cfg.bApiDbg == OUTPUT_MSG_TO_LOG
            || Cfg.bApiDbg == OUTPUT_MSG_API_TO_LOG
            || Cfg.bApiDbg == OUTPUT_API_TO_LOG
            || Cfg.bApiDbg == OUTPUT_API_TO_DEBUGVIEW)
    {
        Cfg.nEventStart = nEventStart;
        Cfg.nEventEnd = nEventEnd;
        Cfg.nChStart = nChStart;
        Cfg.nChEnd  = nChEnd;

        if (Cfg.hApiLog != INVALID_HANDLE_VALUE)
        {
            CloseHandle(Cfg.hApiLog);
            Cfg.hApiLog = INVALID_HANDLE_VALUE;
        }
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return 1;
	*/
	//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
}

//+++end+++  added by xxh for Write api To Log, 2006.12.11
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
int WINAPI SsmSetApiLogRange(int nChStart, int nChEnd, int nEventStart, int nEventEnd)
{
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetApiLogRange(%d, %d, %d, %d): ", nChStart, nChEnd,nEventStart, nEventEnd);
#endif
	if ((nChStart>nChEnd && nChEnd!=-1)||(nEventStart>nEventEnd && nEventEnd !=-1))
	{
        wsprintf(szSsmErrMsg, "parameters set error!");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg) DVApiShowError();
#endif
        return -1;
	}
    if (Cfg.bApiDbg == OUTPUT_DEBUG_NULL || Cfg.bApiDbg == OUTPUT_API_TO_DEBUGVIEW || Cfg.bApiDbg == OUTPUT_MSG_API_TO_DEBUGVIEW )//modified by tlg for 2012.05.11
    {
        Cfg.nEventStart = nEventStart;
        Cfg.nEventEnd = nEventEnd;
        Cfg.nChStart = nChStart;
        Cfg.nChEnd  = nChEnd;
    }
	else 
	{
        wsprintf(szSsmErrMsg, "Please Call SsmSetLogEnable() to Stop output log first!");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg) DVApiShowError();
#endif
        return -1;
	}
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();
#endif
    return 0;
}
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

void WINAPI SsmGetLastErrMsg(LPSTR szErrMsgBuf)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetLastErrMsg(0x%08lx): ", (unsigned long)szErrMsgBuf); // appended by cxg,02.20,2002 for API-DEBUG

#endif
	if (szErrMsgBuf==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : szErrMsgBuf is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return;
	}
	
    GetLastErrMsg(szErrMsgBuf);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
}

char *WINAPI SsmGetLastErrMsgA(void)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetLastErrMsgA(): "); // appended by cxg,02.20,2002 for API-DEBUG

    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return szSsmErrMsg;
}

//RETURN:
// 1: API not open to application yet
// 2: Invalid channel number
// 3: Operation not supported by hardware channel
// 4: Index operation is unusable
// 5: Invalid bus channel number
// 6: Operation not open to application yet
int WINAPI SsmGetLastErrCode()
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetLastErrCode( ): ");

#endif
    return (int) GetErrCode();
}



int WINAPI SsmGetMaxUsableBoard()
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetMaxUsableBoard( ): ");

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    int nResult = GetMaxUsableBoard();

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowINT(nResult);

#endif
    return nResult;
}

int WINAPI SsmGetMaxCfgBoard()
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetMaxCfgBoard( ): ");

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    int nResult = GetMaxCfgBoard();

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowINT(nResult);

#endif
    return nResult;
}


int WINAPI SsmGetRxDtmfBufSize()
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetRxDtmfBufSize( ): ");

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    int nResult = (int) GetRxDtmfBufSize();

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowINT(nResult);

#endif
    return nResult;
}



int WINAPI SsmGetAccreditId(int nBId)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetAccreditId(%d): ", nBId);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;
	if (nBId>MAX_BOARD) return -1;
    if (Board[nBId].nState != BS_USABLE)
	{
		//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowINT(-1);
#endif
		//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		return -1; //Add by wangjiang for CPCI 2002.10.11
	}
    int nResult = GetAccreditId(nBId);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowINT(nResult);

#endif
    return nResult;
}


//--START-- appended by cxg, 09.27,2001

int WINAPI SsmGetAccreditIdEx(int nBId)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetAccreditIdEx(%d): ", nBId);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;
	if (nBId>MAX_BOARD) return -1;
    if (Board[nBId].nState != BS_USABLE) return -1; //Add by wangjiang for CPCI 2002.10.11

    LONG l = GetAccreditId(nBId);

    if (l <= 0) return (int)l;

    int nResult = (int)(l & 0x3ff);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowINT(nResult);

#endif
    return nResult;
}


int  WINAPI SsmGetBoardName(int nBId, LPSTR lpBoardModel)
{
#ifdef SHP_A3_TRACE
	
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetBoardName(%d, %08x): ", nBId, lpBoardModel);
	
#endif
    if (SsmApiIsOpen() == FALSE) return -1;
	if (nBId>MAX_BOARD) return -1;
	if (Board[nBId].nState != BS_USABLE) return -1;
	
    if (nBId < 0 || nBId >= Cfg.nTotalBoards)
    {
        wsprintf(szDbgApi, "nBId : %d illegeal", nBId);
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError();
#endif
        return -1;
    }
    else if (lpBoardModel == NULL)
    {
        wsprintf(szDbgApi, "Invalid parameter : lpBoardModel");
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError();
#endif
        return -1;
    }
	
    lstrcpy(lpBoardModel, Cfg.pszModel[nBId]);
	
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();
#endif
    return 0;
}


int WINAPI SsmGetBoardModel(int nBId)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetBoardModel(%d): ", nBId);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;
	if (nBId>MAX_BOARD) return -1;
    if (Board[nBId].nState != BS_USABLE) return -1; //Add by wangjiang for CPCI 2002.10.11

    LONG l = GetAccreditId(nBId);

    if (l <= 0) return (int)l;

// int nResult = (int) ((l&0xfc00)>>10); masked by mengjin for USB，2005.6.20
    int nResult = (int)((l & 0x3fc00) >> 10);  //added by mengjin for 0x4X，2005.6.20

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowINT(nResult);

#endif
    return nResult;
}

//--END-- appended by cxg, 09.27,2001

//--BEGIN-- add by wl,2013-11-8 16:39:16
//获取底层PCM的数量
int WINAPI SsmGetDeviceMaxPcm(int nBId)
{
	return GetMaxPcm(nBId);
}
//--END-- add by wl,2013-11-8 16:39:16

//RETURN:
// -1:  error occured
// >=0: maximum channels in system
int WINAPI SsmGetMaxCh(void)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetMaxCh( ): ");

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    static int nSsmGetMaxCh = -100;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& nSsmGetMaxCh!=Cfg.nMaxAppCh) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        nSsmGetMaxCh = Cfg.nMaxAppCh;
        DVApiShowINT(nSsmGetMaxCh);
    }

#endif
    return Cfg.nMaxAppCh;
}

//Set listen mode.
// parameter:
// nMode: 1/0 bus listen/ no bus listen(record play).
//RETURN:
// -1:  error occured
// 0:  operation successed
int WINAPI SsmSetListenMode(int nMode)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetListenMode(%d): ", nMode);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    Cfg.nBusPlayListen = nMode;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return 0;
}

int WINAPI SsmGetHangupReasonType(int ch)
{
    if (SsmApiIsOpen() == FALSE) return 0;
    if (!ValidateAppCh(ch)) return 0;
    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
    
    return GetHangupReasonType(pCh);
}

//RETURN:
// -1: error occured
// 0 = ANALOG_CH,
// 1 = INTER_CH,
// 2 = USER_CH,
// 3 = REC_CH,
// 4 = SS1_CH,
// 5 = FAX_CH,
// 6 = TUP_CH
//  7 = ISDN_USER_CH, //add by wangjiang 2002.3.4
//  8 = ISDN_NET_CH  //add by wangjiang 2002.3.4
int WINAPI SsmGetChType(int ch)
{

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetChType(%d): ", ch);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
    
#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetChType!=pCh->nHwChType) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetChType = pCh->nHwChType;
        DVApiShowINT(ch, pCh->nHwChType);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return pCh->nHwChType;
}

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
// functions about application channel information
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

int WINAPI SsmPauseCard()
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmPauseCard( ): ");

#endif
    //add by wangjiang 2003.6.7----begin
    wErrorCode = C_ERROR_SSMAPI_UNOPENED;

    wsprintf(szSsmErrMsg, "Fata error: operation not supported!");

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return = -1: Fata error: operation not supported!");
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return -1;

    //add by wangjiang 2003.6.7----end

    //masked by wangjiang 2003.6.7
    //if(SsmApiIsOpen() == FALSE) return -1;
    //SuspendCard();
    //#ifdef SHP_A3_TRACE
    //if(Cfg.bApiDbg) DVApiShowOK();
    //#endif
    //return 0;
}

int WINAPI SsmRestartCard()
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmRestartCard( ): ");

#endif
    //add by wangjiang 2003.6.7----begin
    wErrorCode = C_ERROR_SSMAPI_UNOPENED;

    wsprintf(szSsmErrMsg, "Fata error: operation not supported!");

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return = -1: Fata error: operation not supported!");
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return -1;

    //add by wangjiang 2003.6.7----end

    //masked by wangjiang 2003.6.7
    //if(SsmApiIsOpen() == FALSE) return -1;
// ResumeCard();
// #ifdef SHP_A3_TRACE
// if(Cfg.bApiDbg) DVApiShowOK();
// #endif
// return 0;
}


//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
// functions about "index operation" information
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

//RETURN:
// -1:  error occured
// 0:  operation succeeds
int WINAPI SsmSetMaxIdxSeg(WORD wMaxIdxSeg)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetMaxIdxSeg(%d): ", wMaxIdxSeg);

#endif

	if (!SsmApiIsOpen()) return -1;

    if (!SetMaxIdxSeg(wMaxIdxSeg))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return 0;
}

//RETURN:
// -1:  error occured
// 0:  operation succeeds
int WINAPI SsmLoadIndexData(int nSegNo, LPCSTR pAlias, int nCodec, LPCSTR pVocFile, LONG lStartPos, LONG lLen)
{
    //+++start+++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    if (strlen(pVocFile) >= MAX_PATH)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Length of pVocFile must less than %d", MAX_PATH);
        return -1;
    }

    //+++ end +++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmLoadIndexData(%d, %s, %d, %s, %ld, %ld): ", nSegNo, pAlias, nCodec, pVocFile, lStartPos, lLen);

#endif

	if (!SsmApiIsOpen()) return -1;

    if (!IsIndexUsable())
    {
        SetErrCode(C_ERROR_INDEX_UNOPENED);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return -1;
    }

	if (pAlias==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pAlias is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
	if (pVocFile==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pVocFile is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
	
    if (!LoadIndexData(nSegNo, pAlias, nCodec, pVocFile, lStartPos, lLen))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return 0;
}

//RETURN:
// -1:  error occured
// 0:  operation succeeds
int WINAPI SsmFreeIndexData(int nSegNo)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFreeIndexData(%d): ", nSegNo);

#endif
	
	if (!SsmApiIsOpen()) return -1;

    if (!IsIndexUsable())
    {
        SetErrCode(C_ERROR_INDEX_UNOPENED);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return -1;
    }

    if (!FreeIndexData(nSegNo))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return 0;
}



int WINAPI SsmGetTotalIndexSeg()
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetTotalIndexSeg( ): ");

#endif
	
	if (!SsmApiIsOpen()) return -1;

    if (!IsIndexUsable())
    {
        SetErrCode(C_ERROR_INDEX_UNOPENED);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return 0;
    }

    int nResult = GetTotalIdxSegNo();

#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowINT(nResult);

#endif
    return nResult;
}

//+++start+++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.08
//RETURN:
// -1:  error occured
// 0:  operation succeeds
int WINAPI SsmLoadChIndexData(int ch, int nSegNo, LPCSTR pAlias, int nCodec, LPCSTR pVocFile, LONG lStartPos, LONG lLen)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmLoadChIndexData(%d, %d, %s, %d, %s, %ld, %ld): ", ch, nSegNo, pAlias, nCodec, pVocFile, lStartPos, lLen);

#endif
	
	if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch))
        return -1;

    if (!IsIndexUsable())
    {
        SetErrCode(C_ERROR_INDEX_UNOPENED);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }

	if (pAlias==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pAlias is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
	if (pVocFile==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pVocFile is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
	
    if (!LoadChIndexData(ch, nSegNo, pAlias, nCodec, pVocFile, lStartPos, lLen))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//RETURN:
// -1:  error occured
// 0:  operation succeeds
int WINAPI SsmFreeChIndexData(int ch, int nSegNo)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFreeChIndexData(%d, %d): ", ch, nSegNo);

#endif

	if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch))
        return -1;

    if (!IsIndexUsable())
    {
        SetErrCode(C_ERROR_INDEX_UNOPENED);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }

    if (!FreeChIndexData(ch, nSegNo))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//+++ end +++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.08


//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@ PLAY OPERATION @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

//PARAMETERS:
// nVolume: playing volume, scale=-6~6, default=0, 1=+3DB
//RETURN:
// -1:  error occured
// 0:  operation succeeds
int WINAPI SsmSetPlayVolume(int ch, int nVolume)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetPlayVolume(%d, %d): ", ch, nVolume);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    if (!SetChPlayVolume(pCh, nVolume))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}


//****************************************************************************
//FUNCTION:
// Set DTMF-stop-play flag
//PARAMETERS:
// ch:  channel number
// bDspf: =TRUE: enable DTMF-stop-play
//   =FALSE: disable DTMF-stop-play
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//****************************************************************************
int WINAPI SsmSetDtmfStopPlay(int ch, BOOL bDspf)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetDtmfStopPlay(%d, %d): ", ch, (int)bDspf);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    pCh->PlayOp.bDSPF = bDspf;

    SetDSPF(pCh, pCh->PlayOp.bDSPF);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//appended by xxb for 恒生,01.09,2002 +++++

//****************************************************************************
//FUNCTION:
// Set DTMF-stop-play char set
//PARAMETERS:
// ch:  channel number
// lpstrDtmfCharSet: char set to Set DTMF-stop-play
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//****************************************************************************
int WINAPI SsmSetDTMFStopPlayCharSet(int ch, LPCSTR lpstrDtmfCharSet)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetDTMFStopPlayCharSet(%d, %s): ", ch, lpstrDtmfCharSet);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

	if (NULL == lpstrDtmfCharSet)
	{
        wsprintf(szSsmErrMsg, "Invalid parameter: DtmfCharSet is NULL!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
	}

    //add by wangjiang for 增强容错性 2003.3.4----begin
    if (strlen(lpstrDtmfCharSet) >= 20)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Invalid Parameter ch %d, lpstrDtmfCharSet %s", ch, lpstrDtmfCharSet);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg)
            DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    //add by wangjiang for 增强容错性 2003.3.4----end

    //int nResult = HwSetDTMFStopPlayCharSet(pCh->nBId, pCh->nBCh, lpstrDtmfCharSet ); //masked by wangjiang for cPCI 2003.4.23
    int nResult = SetDTMFStopPlayCharSet(pCh, lpstrDtmfCharSet); //add by wangjiang for cPCI 2003.4.23

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return nResult;
}

//****************************************************************************
//FUNCTION:
// Get DTMF-stop-play char set
//PARAMETERS:
// ch:  channel number
// lpstrDtmfCharSet: pointer to buffer for DTMF-stop-play char set
//RETURN:
// -1:  error occured
// len: string length of DTMF-stop-play char set
//****************************************************************************
int WINAPI SsmGetDTMFStopPlayCharSet(int ch, LPSTR lpstrDtmfCharSet)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetDTMFStopPlayCharSet(%d, 0x%08lx): ", ch, (unsigned long)lpstrDtmfCharSet);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

// return HwGetDTMFStopPlayCharSet(pCh->nBId, pCh->nBCh, lpstrDtmfCharSet ); // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ replaced by cxg,02.20,2002 for API-DEBUG

    //int nResult = HwGetDTMFStopPlayCharSet(pCh->nBId, pCh->nBCh, lpstrDtmfCharSet ); //masked by wangjiang for cPCI 2003.4.23
    int nResult = GetDTMFStopPlayCharSet(pCh, lpstrDtmfCharSet);  //add by wangjiang for cPCI 2003.4.23

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (nResult >= 0) wsprintf(szDbgApi0, "return=%d: CharSet=%s", nResult, lpstrDtmfCharSet);
        else             wsprintf(szDbgApi0, "return=ERROR ");

        strcat(szDbgApi, szDbgApi0);

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return nResult;

    //++++END++++ replaced by cxg,02.20,2002 for API-DEBUG
}

//appended by xxb for 恒生,01.09,2002 -----

//****************************************************************************
//FUNCTION:
// Get DTMF-stop-play flag
//PARAMETERS:
// ch:  channel number
//RETURN:
// -1:  error occured
// 0:  DTMF-stop-play flag is off
// 1:  DTMF-stop-play flag is on
//****************************************************************************
int WINAPI SsmGetDtmfStopPlayFlag(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetDtmfStopPlayFlag(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    int nResult = (int) GetDSPF(pCh);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return nResult;
}


//****************************************************************************
//FUNCTION:
// Set BargeIn-stop-play flag
//PARAMETERS:
// ch:  channel number
// bDspf: =TRUE: enable BargeIn-stop-play
//   =FALSE: disable BargeIn-stop-play
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//****************************************************************************
int WINAPI SsmSetBargeinStopPlay(int ch, BOOL bBispf)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetBargeinStopPlay(%d, %d): ", ch, (int)bBispf);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    if (!QueryOpBargeIn(pCh, TRUE)) return -1;

    pCh->PlayOp.bBISPF = bBispf;

    SetBISPF(pCh, pCh->PlayOp.bBISPF);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}


//****************************************************************************
//FUNCTION:
// Get BargeIn-stop-play flag
//PARAMETERS:
// ch:  channel number
// bDspf: =TRUE: enable BargeIn-stop-play
//   =FALSE: disable BargeIn-stop-play
//RETURN:
// -1:  error occured
// 0:  BargeIn-stop-play flag is off
// 1:  BargeIn-stop-play flag is on
//****************************************************************************
int WINAPI SsmGetBargeinStopPlayFlag(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetBargeinStopPlayFlag(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    if (!QueryOpBargeIn(pCh, TRUE)) return -1;

    int nResult = (int) GetBISPF(pCh);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return nResult;
}



//****************************************************************************
//PARAMETERS:
// ch:    channel number
// pszFileName: file name to play.
// nFormat:  data CODEC format to play
//  -1=using default format
//  6=A_LAW
//  7=U_LAW
//  17=ADPCM
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//NOTE:
// 1. If 'pszFileName' is a standard wave file, then argument 'nFormat' is ignored,
//  2. IF 'pszFileName' is not a standard wave file and nFormat==-1, the default
//     CODEC format is used
//****************************************************************************
int WINAPI SsmPlayFile(int ch, LPCSTR pszFileName, int nFormat, DWORD dwStartPos, DWORD dwLen)
{
    //+++start+++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    if (strlen(pszFileName) >= MAX_PATH)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Length of pszFileName must less than %d", MAX_PATH);
        return -1;
    }

    //+++ end +++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmPlayFile(%d, %s, %d, %ld, %ld): ", ch, pszFileName, nFormat, dwStartPos, dwLen);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    if (pCh->nFunctionSwitch)
    {
        if (!QueryOpFunSelector(pCh, SW_PLAY_FILE)) return -1;
    }


    SetDSPF(pCh, pCh->PlayOp.bDSPF);

    if (QueryOpBargeIn(pCh, FALSE))  SetBISPF(pCh, pCh->PlayOp.bBISPF);

    //+++start+++ added by lgj for Support G729A, 2006.11.13
    if (G729A_EX == nFormat)
    {
        nFormat = G729A;
    }

    //+++ end +++ added by lgj for Support G729A, 2006.11.13

    EnterCriticalSection(&pCh->PlayOp.csPlayOp);
	if (!PlayFile(pCh, pszFileName, nFormat, dwStartPos, dwLen))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        LeaveCriticalSection(&pCh->PlayOp.csPlayOp);
		return -1;
    }
	LeaveCriticalSection(&pCh->PlayOp.csPlayOp);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}


//+++start+++ added by xxh for close all play, 2004.7.26
//****************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//****************************************************************************
int WINAPI SsmStopPlay(int ch)
{
    BOOL bResult;
    
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStopPlay(%d): ", ch);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PPLAY_OP pPO = &pCh->PlayOp;

    PMEMBLOCK_PLAYLIST pList = &pPO->MemBlockList;

    if (!QueryOpPlay(pCh)) return -1;

	EnterCriticalSection(&pCh->PlayOp.csPlayOp);
    switch (pPO->nType)
    {
    case PLAY_FILE:
    case PLAY_FILE_PAUSED:
        bResult = StopChPlayFile(pCh, CHKPLAY_APPLICATION_END, 1);
        break;
    case PLAY_FILELIST:
        bResult = StopPlayFileList(pCh, CHKPLAY_APPLICATION_END);
        break;
    case PLAY_INDEXLIST:
        bResult = StopPlayIndex(pCh, CHKPLAY_APPLICATION_END);
        break;
    case PLAY_MEM:
        bResult = StopPlayMem(pCh, CHKPLAY_APPLICATION_END, 1);
        break;
    case PLAY_MEMLIST:
        bResult = StopPlayMemList(pCh, CHKPLAY_APPLICATION_END);
        break;
    case PLAY_MEMBLOCK:
        bResult = StopPlayMemBlock(pCh, CHKPLAY_APPLICATION_END);
        break;
	case PLAY_FSK:
		bResult = StopSendFsk(pCh);//added by yy for SC-5490,2010.11.08
		break;
   

    case PLAY_NULL:
    default:
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Channel is not in playing state!");
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
// #ifdef SHP_A3_TRACE
// 		if(Cfg.bApiDbg)DVApiShowError(ch);
// #endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        bResult = FALSE;
        break;
    }
	LeaveCriticalSection(&pCh->PlayOp.csPlayOp);

    if (!bResult)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//+++end+++ added by xxh for close all play, 2004.7.26


int WINAPI SsmStopCurrentWork(int ch,int nType)
{
    BOOL bResult=TRUE;
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStopCurrentWork(%d,%d): ", ch,nType);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PPLAY_OP pPO = &pCh->PlayOp;
    PREC_OP pRec = &pCh->RecOp;

    PMEMBLOCK_PLAYLIST pList = &pPO->MemBlockList;

	switch(nType)
	{
	case 0:	//playing
		//stop all paly process
		switch (pPO->nType)
		{
		case PLAY_FILE:
		case PLAY_FILE_PAUSED:
			bResult = StopChPlayFile(pCh,CHKPLAY_APPLICATION_END, 1);
			break;
		case PLAY_FILELIST:
			bResult = StopPlayFileList(pCh,CHKPLAY_APPLICATION_END);
			break;
		case PLAY_INDEXLIST:
			bResult = StopPlayIndex(pCh,CHKPLAY_APPLICATION_END);
			break;
		case PLAY_MEM:
			bResult = StopPlayMem(pCh,CHKPLAY_APPLICATION_END,1);
			break;
		case PLAY_MEMLIST:
			bResult = StopPlayMemList(pCh,CHKPLAY_APPLICATION_END);
			break;
		case PLAY_MEMBLOCK:
			EnterCriticalSection(&pCh->PlayOp.csPlayOp);
			StopPlayMemBlock(pCh, CHKPLAY_APPLICATION_END);
			LeaveCriticalSection(&pCh->PlayOp.csPlayOp);
			bResult = TRUE;
			break;
		case PLAY_NULL:
			break;
		}
		break;

	case 1:	//recording
		//stop all rec process
		switch(pRec->nRecType)
		{
		case REC_FILE:
		case REC_FILE_PAUSED:
			EnterCriticalSection(&pCh->RecOp.csOpFile);//added by xxb, for录音文件句柄多线程保护,2004.07.16
			pCh->RecOp.nEndReason = CHKRECORD_APPLICATION_END; //added by xxb for 恒生,01.09,2002 +++++
			StopRecToFile(pCh, TRUE);
			LeaveCriticalSection(&pCh->RecOp.csOpFile);//added by xxb, for录音文件句柄多线程保护,2004.07.16
			bResult = TRUE;
			break;
		case REC_MEM:
			bResult = StopRecToMem(pCh);
			break;
		case REC_MEMBLOCK:
			bResult = StopRecordMemBlock(pCh);
			break;
		}
	    break;

	case 2:
		//取消wait dtmf任务
		EnterCriticalSection(&csThreadLock);
		CancelWaitDtmf(pCh);
		LeaveCriticalSection(&csThreadLock);
		bResult = TRUE;
	    break;
	}

    if (!bResult)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

int WINAPI SsmStopChannel(int ch)
{
    BOOL bResult;
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStopChannel(%d): ", ch);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PPLAY_OP pPO = &pCh->PlayOp;
    PREC_OP pRec = &pCh->RecOp;

    PMEMBLOCK_PLAYLIST pList = &pPO->MemBlockList;

	//stop all paly process
    switch (pPO->nType)
    {
    case PLAY_FILE:
    case PLAY_FILE_PAUSED:
        bResult = StopChPlayFile(pCh,CHKPLAY_APPLICATION_END,1);
        break;
    case PLAY_FILELIST:
        bResult = StopPlayFileList(pCh,CHKPLAY_APPLICATION_END);
        break;
    case PLAY_INDEXLIST:
        bResult = StopPlayIndex(pCh,CHKPLAY_APPLICATION_END);
        break;
    case PLAY_MEM:
        bResult = StopPlayMem(pCh,CHKPLAY_APPLICATION_END,1);
        break;
    case PLAY_MEMLIST:
        bResult = StopPlayMemList(pCh,CHKPLAY_APPLICATION_END);
        break;
    case PLAY_MEMBLOCK:
		EnterCriticalSection(&pCh->PlayOp.csPlayOp);
		StopPlayMemBlock(pCh, CHKPLAY_APPLICATION_END);
		LeaveCriticalSection(&pCh->PlayOp.csPlayOp);
		bResult = TRUE;
        break;
    case PLAY_NULL:
		break;
    }
	
	//stop all rec process
	switch(pRec->nRecType)
	{
	case REC_FILE:
	case REC_FILE_PAUSED:
		EnterCriticalSection(&pCh->RecOp.csOpFile);//added by xxb, for录音文件句柄多线程保护,2004.07.16
		pCh->RecOp.nEndReason = CHKRECORD_APPLICATION_END; //added by xxb for 恒生,01.09,2002 +++++
		StopRecToFile(pCh, TRUE);
		LeaveCriticalSection(&pCh->RecOp.csOpFile);//added by xxb, for录音文件句柄多线程保护,2004.07.16
		bResult = TRUE;
		break;
	case REC_MEM:
		bResult = StopRecToMem(pCh);
		break;
	case REC_MEMBLOCK:
		bResult = StopRecordMemBlock(pCh);
	    break;
	}

	//取消wait dtmf任务
    EnterCriticalSection(&csThreadLock);
    CancelWaitDtmf(pCh);
    LeaveCriticalSection(&csThreadLock);

	//hangup the channel
    switch (pCh->nHwChType)
    {
    case TUP_CH:

        if (TupApiIsOpen())
		{
			if (0xffff != pCh->wCicIndex)
			{
				bResult = TupHangup(TupCfg.pCicInfo + pCh->wCicIndex);
			}
		}
        break;

    case ISUP_CH:
		
        if (0xffff != pCh->wCicIndex)
		{
			bResult = IsupHangup(IsupCfg.pCicInfo + pCh->wCicIndex);
		}

        break;

    case ISDN_USER_CH:
        if (ISDNApiIsOpen())
		{
			bResult = (ISDNHangup(USER_SIDE, ch) != -1);
		}
        break;

    case ISDN_NET_CH:
        if (ISDNApiIsOpen())
		{
			bResult = (ISDNHangup(NET_SIDE, ch) != -1);
		}
        break;

    case ANALOG_CH:
        bResult = AnalogHangup(pCh);

        break;

    case SS1_CH:
        bResult = SS1Hangup(pCh);

        break;

    case EM_CH:   // added by LCL for support CAS, 2006.01.05
        bResult = EMHangup(pCh);

        break;

        //++START++ added by sniffxu for SHN Card and update by zyq 2007.10.15
    case SIP_CH:
        bResult = SipIcHangup(pCh);

        break;

        //++ END ++ added by sniffxu for SHN Card and update by zyq 2007.10.15
        //+++START+++ added by wza for voip-group-h323,2006.07.31
    case H323_CH:
        bResult = H323_DropCall(pCh, 0);

        break;
	}


    if (!bResult)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}



//****************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//****************************************************************************
int WINAPI SsmStopPlayFile(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStopPlayFile(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

	EnterCriticalSection(&pCh->PlayOp.csPlayOp);
    if (!StopChPlayFile(pCh, CHKPLAY_APPLICATION_END, 1))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        LeaveCriticalSection(&pCh->PlayOp.csPlayOp);
		return -1;
    }
	LeaveCriticalSection(&pCh->PlayOp.csPlayOp);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//RETURN:
// -1:  error occured
// 0:  operation succeeds
//****************************************************************************
int WINAPI SsmStopPlayFileEx(int ch, DWORD dwReserve)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStopPlayFileEx(%d, 0x%x): ", ch, dwReserve);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

	EnterCriticalSection(&pCh->PlayOp.csPlayOp);
    if (!StopChPlayFile(pCh, CHKPLAY_APPLICATION_END, 0))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        LeaveCriticalSection(&pCh->PlayOp.csPlayOp);
		return -1;
    }
	LeaveCriticalSection(&pCh->PlayOp.csPlayOp);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}


//****************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//****************************************************************************
int WINAPI SsmPausePlay(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmPausePlay(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    if (!PausePlayFile(pCh))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//****************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//****************************************************************************
int WINAPI SsmRestartPlay(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmRestartPlay(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    SetDSPF(pCh, pCh->PlayOp.bDSPF);

    if (QueryOpBargeIn(pCh, FALSE))  SetBISPF(pCh, pCh->PlayOp.bBISPF);

    if (!RestartPlayFile(pCh, 0, 0L))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//****************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//****************************************************************************
int WINAPI SsmFastFwdPlay(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFastFwdPlay(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    SetDSPF(pCh, pCh->PlayOp.bDSPF);

    if (QueryOpBargeIn(pCh, FALSE))  SetBISPF(pCh, pCh->PlayOp.bBISPF);

    if (!RestartPlayFile(pCh, 1, 0L))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//****************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//****************************************************************************
int WINAPI SsmFastBwdPlay(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFastBwdPlay(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    SetDSPF(pCh, pCh->PlayOp.bDSPF);

    if (QueryOpBargeIn(pCh, FALSE))  SetBISPF(pCh, pCh->PlayOp.bBISPF);

    if (!RestartPlayFile(pCh, 2, 0L))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//****************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//****************************************************************************
int WINAPI SsmSetPlayTime(int ch, DWORD dwTime)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetPlayTime(%d, %ld): ", ch, dwTime);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    SetDSPF(pCh, pCh->PlayOp.bDSPF);

    if (QueryOpBargeIn(pCh, FALSE))  SetBISPF(pCh, pCh->PlayOp.bBISPF);

    if (!RestartPlayFile(pCh, 3, dwTime))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//****************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//****************************************************************************
int WINAPI SsmSetPlayPrct(int ch, DWORD dwPercentage)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetPlayPrct(%d, %ld): ", ch, dwPercentage);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    SetDSPF(pCh, pCh->PlayOp.bDSPF);

    if (QueryOpBargeIn(pCh, FALSE))  SetBISPF(pCh, pCh->PlayOp.bBISPF);

    if (!RestartPlayFile(pCh, 4, dwPercentage))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//****************************************************************************
//RETURN:
// -1:  error occured
// >=0: played time in millisecond
//****************************************************************************
LONG WINAPI SsmGetPlayedTime(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetPlayedTime(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1L;

    if (!ValidateAppCh(ch)) return -1L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1L;

// return (LONG) GetPlayedTime(pCh);   // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ replaced by cxg,02.20,2002 for API-DEBUG
    DWORD dwResult = GetPlayedTime(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg && Cfg.bMask_SsmGetPlayedTime ) //&& pCh->dwSsmGetPlayedTime!=dwResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->dwSsmGetPlayedTime = dwResult;
        DVApiShowDWORD(ch, dwResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return (LONG) dwResult;

    //++++END++++ replaced by cxg,02.20,2002 for API-DEBUG
}

//++++START++++ added by cqb for SHCTI030902
//****************************************************************************
//RETURN:
// -1:  error occured
// >=0: played time in millisecond from file head
//****************************************************************************
LONG WINAPI SsmGetPlayedTimeEx(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetPlayedTimeEx(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1L;

    if (!ValidateAppCh(ch)) return -1L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1L;

    DWORD dwResult = GetPlayedTime(pCh , TRUE);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg && Cfg.bMask_SsmGetPlayedTime ) //&& pCh->dwSsmGetPlayedTimeEx!=dwResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->dwSsmGetPlayedTimeEx = dwResult;
        DVApiShowDWORD(ch, dwResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif

    return (LONG) dwResult;
}

//****************************************************************************
//RETURN:
// -1:  error occured
// 0:     success
//****************************************************************************
int  WINAPI SsmGetPlayingFileInfo(int ch , int *pnFormat , LONG *pnTotalTime)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetPlayingFileInfo(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    int nResult = GetPlayingFileInfo(pCh , pnFormat , pnTotalTime);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowDWORD(ch, (DWORD)nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//++++END++++

//****************************************************************************
//RETURN:
// -1:  error occured
// >=0: played percentage
//****************************************************************************
int WINAPI SsmGetPlayedPercentage(int ch)
{
	int nResult;
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetPlayedPercentage(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;
	nResult = GetPlayedPercentage(pCh);	
#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg && Cfg.bMask_SsmGetPlayedPercentage ) //&& pCh->nSsmGetPlayedPercentage!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetPlayedPercentage = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}


//****************************************************************************
//RETURN:
// -1:  error occured
// >=0: played percentage
//****************************************************************************
LONG WINAPI SsmGetDataBytesToPlay(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetDataBytesToPlay(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1L;

    if (!ValidateAppCh(ch)) return -1L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1L;

    LONG lResult = (LONG) GetDataBytesToPlay(pCh);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowDWORD(ch, (DWORD)lResult);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return lResult;
}


//****************************************************************************
//RETURN:
// -1:       error occured
// 0=CHKPLAY_PLAYING:   playing
// 1=CHKPLAY_NORMAL_END:  all data has been finished
// 2=CHKPLAY_DTMF_END:   play operation is stopped by DTMF key
// 3=CHKPLAY_BURGEIN:   play operation is stopped by barging in
// 4=CHKPLAY_REMOTEHANGUP_END: play operation is stopped by application
// 5=CHKPLAY_APPLICATION_END: recor operation is stopped by remote hangup
//  6=CHKPLAY_PAUSED:   play operation is paused
//****************************************************************************
int WINAPI SsmCheckPlay(int ch)
{
    int nResult; //appended by cxg for 代码整理, 2002.10.18
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmCheckPlay(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    //++START++ appended by cxg for 代码整理, 2002.10.18
    if (pCh->PlayOp.nType == PLAY_FILE_PAUSED)
        nResult = CHKPLAY_PAUSED;

    else if (pCh->PlayOp.nType != PLAY_NULL || !pCh->PlayOp.MemBlockList.bListIsEmpty)
        nResult = CHKPLAY_PLAYING;
    else
        nResult = pCh->PlayOp.nEndReason;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg) // && pCh->nSsmCheckPlay!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmCheckPlay = nResult;
        wsprintf(szDbgApi0, "R=(%d)", nResult);
        strcat(szDbgApi, szDbgApi0);

        switch (nResult)
        {
        case CHKPLAY_PLAYING:   strcat(szDbgApi,"CHKPLAY_PLAYING");    break;
        case CHKPLAY_NORMAL_END:  strcat(szDbgApi,"CHKPLAY_NORMAL_END");   break;
        case CHKPLAY_DTMF_END:   strcat(szDbgApi,"CHKPLAY_DTMF_END");   break;
        case CHKPLAY_BURGEIN:   strcat(szDbgApi,"CHKPLAY_BURGEIN");    break;
        case CHKPLAY_REMOTEHANGUP_END: strcat(szDbgApi,"CHKPLAY_REMOTEHANGUP_END"); break;
        case CHKPLAY_APPLICATION_END: strcat(szDbgApi,"CHKPLAY_APPLICATION_END");  break;
        case CHKPLAY_PAUSED:   strcat(szDbgApi,"CHKPLAY_PAUSED");    break;
		case CHKPLAY_LINKFROM_END:	 strcat(szDbgApi,"CHKPLAY_LINKFROM_END"); break;//Added by tlg for DS-6722
        case CHKPLAY_NETDISCONNECT:  strcat(szDbgApi,"CHKPLAY_NETDISCONNECT");  break;//Added by yxh for 网络文件放音改进, 2003.09.30
        default:      strcat(szDbgApi,"???");       break;
        }

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return nResult;

    //++END++ appended by cxg for 代码整理, 2002.10.18
}

//****************************************************************************
//RETURN:
// -1: error occured
// 0: PLAY_NULL
// 1: PLAY_FILE
// 2: PLAY_FILE_PAUSED
// 3: PLAY_FILELIST
// 4: PLAY_INDEXLIST
// 5: PLAY_MEM
// 6: PLAY_MEMLIST
//****************************************************************************
int WINAPI SsmGetPlayType(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetPlayType(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    int nResult = (int) GetPlayType(pCh);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return nResult;
}



//****************************************************************************
//PARAMETERS:
// ch:   channel number
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//NOTE:
// 1. String pointed to by pIdxStr must be NULL terminated
//  2. IF 'pszFileName' is not a standard wave file and nFormat==-1, the default
//     CODEC format is used
//****************************************************************************
int WINAPI SsmPlayIndexString(int ch, LPCSTR pszIdxStr, BOOL bCallWait)
{
#ifdef SHP_A3_TRACE
    // appended by cxg,02.20,2002 for API-DEBUG
    int nCopyLen;//Added by xxb for 列表放音中最大列表数不可调,2003.3.7
    char lszDbgStr[410]; //Added by xxb for 列表放音中最大列表数不可调,2003.3.7
#define SIZE_SZDBGAPI 1000  //DllMain() {lpvData = (LPVOID) LocalAlloc(LPTR, 1000);}//added by yy for SC-5490, 2010,10.22 
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        //Masked by xxb for 列表放音中最大列表数不可调,2003.3.7
        //wsprintf(szDbgApi,"<API> SsmPlayIndexString(%d, %s): ",ch, pszIdxStr);

        //+++BEGIN+++ Added by xxb for 列表放音中最大列表数不可调,2003.3.7
        if (strlen(pszIdxStr) + 100 > SIZE_SZDBGAPI)//modified by yy for SC-5490, 2010,10.22
        {
            nCopyLen = SIZE_SZDBGAPI - 100;//modified by yy for SC-5490, 2010,10.22

            if (nCopyLen > 0)
            {
                strncpy(lszDbgStr, pszIdxStr, nCopyLen);
                lszDbgStr[nCopyLen] = '\0';
            }
            else lszDbgStr[0] = '\0';

            wsprintf(szDbgApi, "<API> SsmPlayIndexString(%d, %s...): ", ch, lszDbgStr);
        }
        else wsprintf(szDbgApi, "<API> SsmPlayIndexString(%d, %s): ", ch, pszIdxStr);

        //+++END+++ Added by xxb for 列表放音中最大列表数不可调,2003.3.7
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!IsIndexUsable())
    {
        SetErrCode(C_ERROR_INDEX_UNOPENED);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) 
	{
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowINT(-1);
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		return -1;
	}


	pCh->PlayOp.bCallWait = bCallWait;

    if (pCh->nFunctionSwitch)
    {
        if (!QueryOpFunSelector(pCh, SW_PLAY_FILE)) return -1;
    }

#ifndef OCT_LINUX
    SetDSPF(pCh, pCh->PlayOp.bDSPF);

    if (QueryOpBargeIn(pCh, FALSE))  SetBISPF(pCh, pCh->PlayOp.bBISPF);
#endif

    EnterCriticalSection(&pCh->PlayOp.csPlayOp);
	if (!PlayIndexString(pCh, pszIdxStr))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        LeaveCriticalSection(&pCh->PlayOp.csPlayOp);
		return -1;
    }
	LeaveCriticalSection(&pCh->PlayOp.csPlayOp);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//****************************************************************************
//PARAMETERS:
// ch:   channel number
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//NOTE:
// 1. String pointed to by pIdxStr must be NULL terminated
//****************************************************************************
int WINAPI SsmPlayIndexList(int ch, WORD wIdxListLen, PWORD pwIdxList)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmPlayIndexList(%d, %hd, 0x%08lx): ", ch, wIdxListLen, (unsigned long)pwIdxList);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!IsIndexUsable())
    {
        SetErrCode(C_ERROR_INDEX_UNOPENED);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    if (pCh->nFunctionSwitch)
    {
        if (!QueryOpFunSelector(pCh, SW_PLAY_FILE)) return -1;
    }

    SetDSPF(pCh, pCh->PlayOp.bDSPF);

    if (QueryOpBargeIn(pCh, FALSE))  SetBISPF(pCh, pCh->PlayOp.bBISPF);

    EnterCriticalSection(&pCh->PlayOp.csPlayOp);
	if (!PlayIndexList(pCh, wIdxListLen, pwIdxList))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        LeaveCriticalSection(&pCh->PlayOp.csPlayOp);
		return -1;
    }
	LeaveCriticalSection(&pCh->PlayOp.csPlayOp);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}


//****************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//****************************************************************************
int WINAPI SsmStopPlayIndex(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStopPlayIndex(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    EnterCriticalSection(&pCh->PlayOp.csPlayOp);
	if (!StopPlayIndex(pCh, CHKPLAY_APPLICATION_END))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        LeaveCriticalSection(&pCh->PlayOp.csPlayOp);
		return -1;
    }
	LeaveCriticalSection(&pCh->PlayOp.csPlayOp);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}


//*******************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*******************************************************************************
int WINAPI SsmClearFileList(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmClearFileList(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    if (!ClearFileList(pCh))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//*******************************************************************************
//PARAMETERS:
// ch:    channel number
// pszFileName: file name to play.
// nFormat:  data CODEC format to play
//  -1=using default format
//  6=A_LAW
//  7=U_LAW
//  17=ADPCM
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*******************************************************************************
int WINAPI SsmAddToFileList(int ch, LPCSTR pszFileName, int nFormat, DWORD dwStartPos, DWORD dwLen)
{
    //+++start+++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    if (strlen(pszFileName) >= MAX_PATH)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Length of pszFileName must less than %d", MAX_PATH);
        return -1;
    }

    //+++ end +++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmAddToFileList(%d, %s, %d, %ld, %ld): ", ch, pszFileName, nFormat, dwStartPos, dwLen);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    if (!AddToFileList(pCh, pszFileName, nFormat, dwStartPos, dwLen))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//*******************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*******************************************************************************
int WINAPI SsmPlayFileList(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmPlayFileList(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    if (pCh->nFunctionSwitch)
    {
        if (!QueryOpFunSelector(pCh, SW_PLAY_FILE)) 
		{
#ifdef SHP_A3_TRACE
			
			if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
			
#endif
			return -1;
		}
    }

    SetDSPF(pCh, pCh->PlayOp.bDSPF);

    if (QueryOpBargeIn(pCh, FALSE))  SetBISPF(pCh, pCh->PlayOp.bBISPF);

    EnterCriticalSection(&pCh->PlayOp.csPlayOp);
	if (!PlayFileList(pCh))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        LeaveCriticalSection(&pCh->PlayOp.csPlayOp);
		return -1;
    }
	LeaveCriticalSection(&pCh->PlayOp.csPlayOp);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//*******************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*******************************************************************************
int WINAPI SsmStopPlayFileList(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStopPlayFileList(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    EnterCriticalSection(&pCh->PlayOp.csPlayOp);
	if (!StopPlayFileList(pCh, CHKPLAY_APPLICATION_END))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        LeaveCriticalSection(&pCh->PlayOp.csPlayOp);
		return -1;
    }
	LeaveCriticalSection(&pCh->PlayOp.csPlayOp);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}


//****************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//****************************************************************************
int WINAPI SsmPlayMem(int ch, int nFormat, LPBYTE pBuf, DWORD dwBufSize, DWORD dwStartOffset, DWORD dwStopOffset)
{
    DWORD dwMinBufSize;
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmPlayMem(%d, %d, 0x%08lx, %ld, %ld, %ld): ", ch, nFormat, (unsigned long)pBuf, dwBufSize, dwStartOffset, dwStopOffset);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    if (pCh->nFunctionSwitch)
    {
        if (!QueryOpFunSelector(pCh, SW_PLAY_FILE)) return -1;
    }

    if ((nFormat == 6
            || nFormat == 7
			|| nFormat == PCM_8  //Add by pgy SC-3069 for PCM8 Mem Rec,2009/06/10
            || nFormat == PCM_16//Add by cy SC-5809  for PCM16 Mem Play,2011/01/13
            || (nFormat == -1 && pCh->PlayOp.nHwDfltPlayCodec != 17))
            && Cfg.bUseAsIP)
        dwMinBufSize = PCM_LEN;
    else
        dwMinBufSize = ADPCM_LEN;

    if (dwBufSize < dwMinBufSize)
    {
        wsprintf(szSsmErrMsg, "SsmPlayMem() buffer size must > %d !", dwMinBufSize);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    SetDSPF(pCh, pCh->PlayOp.bDSPF);

    if (QueryOpBargeIn(pCh, FALSE))  SetBISPF(pCh, pCh->PlayOp.bBISPF);

    EnterCriticalSection(&pCh->PlayOp.csPlayOp);
	if (!PlayMem(pCh, nFormat, pBuf, dwBufSize, dwStartOffset, dwStopOffset))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        LeaveCriticalSection(&pCh->PlayOp.csPlayOp);
		return -1;
    }
	LeaveCriticalSection(&pCh->PlayOp.csPlayOp);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//****************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//****************************************************************************
int WINAPI SsmGetPlayOffset(int ch, DWORD* pdwPlayOffset)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetPlayOffset(%d, 0x%08lx): ", ch, (unsigned long)pdwPlayOffset);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

// if(!GetPlayOffset(pCh, pdwPlayOffset)) return -1;
// return 0;
    //++++START++++ replaced by cxg,02.20,2002 for API-DEBUG
    *pdwPlayOffset = HwGetPlayOffset(pCh->nBId, pCh->nBCh);

	if(pCh->PlayOp.nOrgCodec==PCM_16)// PCM_16 = pcm_8 *2
		*pdwPlayOffset *= 2;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg && Cfg.bMask_SsmGetPlayOffset ) //&& pCh->dwSsmGetPlayOffset!=(*pdwPlayOffset)) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->dwSsmGetPlayOffset = (*pdwPlayOffset);
        DVApiShowDWORD(ch, (DWORD)(*pdwPlayOffset));//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return 0;

    //++++END++++ replaced by cxg,02.20,2002 for API-DEBUG
}


//add by wangjiang 2002.12.25---begin
LONG WINAPI SsmGetDataBytesPlayed(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetDataBytesPlayed(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1L;

    if (!ValidateAppCh(ch)) return -1L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1L;

    LONG lResult = (LONG) GetDataBytesPlayed(pCh);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowDWORD(ch, (DWORD)lResult);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return lResult;
}

//add by wangjiang 2002.12.25---end

//****************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//****************************************************************************
int WINAPI SsmSetStopPlayOffset(int ch, DWORD dwStopPlayOffset)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetStopPlayOffset(%d, %ld): ", ch, dwStopPlayOffset);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    if (!SetStopPlayOffset(pCh, dwStopPlayOffset))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//****************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//****************************************************************************
int WINAPI SsmStopPlayMem(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStopPlayMem(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    EnterCriticalSection(&pCh->PlayOp.csPlayOp);
	if (!StopPlayMem(pCh, CHKPLAY_APPLICATION_END, 1))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        LeaveCriticalSection(&pCh->PlayOp.csPlayOp);
		return -1;
    }
	LeaveCriticalSection(&pCh->PlayOp.csPlayOp);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//****************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//****************************************************************************
int WINAPI SsmStopPlayMemEx(int ch, DWORD dwReserve)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStopPlayMemEx(%d, 0x%x): ", ch, dwReserve);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    EnterCriticalSection(&pCh->PlayOp.csPlayOp);
	if (!StopPlayMem(pCh, CHKPLAY_APPLICATION_END, 0))	//No Play_end Event
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        LeaveCriticalSection(&pCh->PlayOp.csPlayOp);
		return -1;
    }
	LeaveCriticalSection(&pCh->PlayOp.csPlayOp);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}


//*******************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*******************************************************************************
int WINAPI SsmClearPlayMemList(void)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmClearPlayMemList( ): ");

#endif

    if (!SsmApiIsOpen()) return -1;

    ClearPlayMemList();

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return 0;
}


//*******************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*******************************************************************************
int WINAPI SsmAddToPlayMemList(LPBYTE pBuf, DWORD dwDataLen, int nFormat)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmAddToPlayMemList(0x%08lx, %ld, %d): ", (unsigned long)pBuf, dwDataLen, nFormat);

#endif
    if (!SsmApiIsOpen()) return -1;

	if (pBuf==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pBuf is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
	
    if (!AddToPlayMemList(pBuf, dwDataLen, nFormat))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return 0;
}

//*******************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*******************************************************************************
int WINAPI SsmPlayMemList(int ch, PWORD pMemList, WORD wMemListLen)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmPlayMemList(%d, 0x%08lx, %hd): ", ch, (unsigned long)pMemList, wMemListLen);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    if (pCh->nFunctionSwitch)
    {
        if (!QueryOpFunSelector(pCh, SW_PLAY_FILE)) return -1;
    }

    SetDSPF(pCh, pCh->PlayOp.bDSPF);

    if (QueryOpBargeIn(pCh, FALSE))  SetBISPF(pCh, pCh->PlayOp.bBISPF);

    EnterCriticalSection(&pCh->PlayOp.csPlayOp);
	if (!PlayMemList(pCh, pMemList, wMemListLen))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        LeaveCriticalSection(&pCh->PlayOp.csPlayOp);
		return -1;
    }
	LeaveCriticalSection(&pCh->PlayOp.csPlayOp);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}



//*******************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*******************************************************************************
int WINAPI SsmStopPlayMemList(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStopPlayMemList(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    EnterCriticalSection(&pCh->PlayOp.csPlayOp);
	if (!StopPlayMemList(pCh, CHKPLAY_APPLICATION_END))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        LeaveCriticalSection(&pCh->PlayOp.csPlayOp);
		return -1;
    }
	LeaveCriticalSection(&pCh->PlayOp.csPlayOp);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}


//appended by xxb for 恒生,01.09,2002 +++++
//****************************************************************************
//FUNCTION:
// Set remote hangup stop play flag
//PARAMETERS:
// ch:  channel number
// bHangupStopPlayFlag: remote hangup stop play flag
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//****************************************************************************
int WINAPI SsmSetHangupStopPlayFlag(int ch, BOOL bHangupStopPlayFlag)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetHangupStopPlayFlag(%d, %d): ", ch, (int)bHangupStopPlayFlag);

#endif
    if (!SsmApiIsOpen()) return -1L;

    if (!ValidateAppCh(ch)) return -1L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1L;

    pCh->PlayOp.bEnHSPFlag = bHangupStopPlayFlag;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//RETURN:
// -1:  error occured
// 0:  operation succeeds
// nFormat
// 6  ALAW
// 7  ULAW
// 17  ADPCM
int WINAPI SsmPlayMemBlock(int ch,
                           int nFormat,
                           LPBYTE pBuf,
                           DWORD dwBufSize,
                           PLAYMEMBLOCKHANDLER OnPlayMemBlockDone,
                           PVOID pV)
{
	DWORD i; //Add by pgy SC-3069 for PCM8 Mem Rec & Play,2009/06/11
	LPBYTE pDataSrc=NULL; //Add by pgy SC-3069 for PCM8 Mem Rec & Play,2009/06/11
	LPBYTE pDataDes=NULL; //Add by pgy SC-3069 for PCM8 Mem Rec & Play,2009/06/11
	int nCodec; //Add by pgy SC-3069 for PCM8 Mem Rec & Play,2009/06/11
    DWORD dwMinBufSize;
	DWORD dw=0;  //Add by fr OS-521 for Enable PCM16 Mem Rec & Play,2011.09.27
	short *pw=NULL; //Add by fr OS-521 for Enable PCM16 Mem Rec & Play,2011.09.27
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmPlayMemBlock(%d, %d, 0x%08lx, %ld, 0x%08lx, 0x%08lx): ", ch, nFormat, (unsigned long)pBuf, dwBufSize, (unsigned long)OnPlayMemBlockDone, (unsigned long)pV);

#endif
    if (!SsmApiIsOpen()) return -1L;

    if (!ValidateAppCh(ch)) return -1L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1L;

    if (pCh->nFunctionSwitch)
    {
        if (!QueryOpFunSelector(pCh, SW_PLAY_FILE)) return -1;
    }

    if (nFormat != 6 
		&& nFormat != 7 
		&& nFormat != PCM_8 //Add by pgy SC-3069 for PCM8 Mem Rec & Play,2009/06/11
		&& nFormat != PCM_16 //Add by fr OS-521 for Enable PCM16 Mem Rec & Play,2011/09/27
		&& nFormat != 17
		)
    {
        wsprintf(szSsmErrMsg, "Parameter \'format=%d\' out of range", nFormat);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    if ((
		nFormat == 6 
		|| nFormat == 7
		|| nFormat == PCM_8 //Add by pgy SC-3069 for PCM8 Mem Rec & Play,2009/06/11
		|| nFormat == PCM_16 //Add by fr OS-521 for Enable PCM16 Mem Rec & Play,2011/09/27
		)
		&& Cfg.bUseAsIP)
        dwMinBufSize = PCM_LEN;
    else
        dwMinBufSize = ADPCM_LEN;

    if (dwBufSize < dwMinBufSize)
    {
        wsprintf(szSsmErrMsg, "PlayMemBlockbuffer must > %d !", dwMinBufSize);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    if (pCh->PlayOp.nType != PLAY_NULL && pCh->PlayOp.nType != PLAY_MEMBLOCK)
    {
        wsprintf(szSsmErrMsg, "Operation not open while channel is playing!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    if (pCh->PlayOp.bInStopMemBlock)
    {
        wsprintf(szSsmErrMsg, "Operation not open while channel is stopping play!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    PMEMBLOCK_PLAYLIST pList = &pCh->PlayOp.MemBlockList;

    EnterCriticalSection(&pList->ListLock);

    if ((pList->nInPos + 1) % MAX_PLAYMEMBLOCK == pList->nOutPos)
    {
        wsprintf(szSsmErrMsg, "PlayMemBlockList is full");
        LeaveCriticalSection(&pList->ListLock);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }
	
	//+++START+++ Add by pgy SC-3069 for PCM8 Mem Rec & Play,2009/06/11
	nCodec=nFormat;
	pList->MemBlockEntry[pList->nInPos].pPcm8Buf=NULL;
	pList->MemBlockEntry[pList->nInPos].pUserBuf=pBuf;
	if (nFormat == PCM_8)
	{
		nCodec = A_LAW;
		pList->MemBlockEntry[pList->nInPos].pPcm8Buf=(LPBYTE)GlobalAlloc(GPTR,dwBufSize);
		pDataSrc=pBuf;
		pDataDes=pList->MemBlockEntry[pList->nInPos].pPcm8Buf;
		for (i=0;i<dwBufSize;i++)	//Convert Pcm8 to Alaw
		{
				*pDataDes = l2atab[*pDataSrc];
				pDataSrc++;
				pDataDes++;
		}
	}
	//+++END+++ Add by pgy SC-3069 for PCM8 Mem Rec & Play,2009/06/11
	//++START++ Add by fr OS-521 for Enable PCM16 Mem Rec & Play,2011.09.27
	if(nFormat == PCM_16)  
	{
		//将PCM16转换成Alaw,同时将缓冲区大小改为原来的一半，PCM16,一个采样使用2字节表示，所以不存在奇数的情况。
		nCodec = A_LAW;
		dwBufSize = dwBufSize/2;   //将大小减半
		//利用PCM8当中结构体中定义的变量，在需要释放的地方判断pPcm8Buf不为NULL时就会释放
		pList->MemBlockEntry[pList->nInPos].pPcm8Buf=(LPBYTE)GlobalAlloc(GPTR,dwBufSize);
		ZeroMemory(pList->MemBlockEntry[pList->nInPos].pPcm8Buf,dwBufSize);
		pw = (short *)pBuf;
		for (dw = 0; dw < dwBufSize; dw++)
           pList->MemBlockEntry[pList->nInPos].pPcm8Buf[dw] = (UCHAR)TransLinearToAlaw(*(short*)(pBuf+(dw*2)) / 8);  //将数据转化成由PCM16转化成alaw

	}
	//++START++ Add by fr OS-521 for Enable PCM16 Mem Rec & Play,2011.09.27

    pList->MemBlockEntry[pList->nInPos].nFormat = nCodec; //Modify by pgy SC-3069 for PCM8 Mem Rec & Play,2009/06/11
	//+++START+++ Add by pgy SC-3069 for PCM8 Mem Rec & Play,2009/06/11
	if (nFormat == PCM_8)
	{
		pList->MemBlockEntry[pList->nInPos].pBuf = pList->MemBlockEntry[pList->nInPos].pPcm8Buf;
	}
	else if(nFormat == PCM_16)  //Add by fr OS-521 for Enable PCM16 Mem Rec & Play,2011.09.28 
	{
		pList->MemBlockEntry[pList->nInPos].pBuf = pList->MemBlockEntry[pList->nInPos].pPcm8Buf;
	}
	else
	{
		//+++END+++ Add by pgy SC-3069 for PCM8 Mem Rec & Play,2009/06/11
		pList->MemBlockEntry[pList->nInPos].pBuf = pBuf;
		//+++START+++ Add by pgy SC-3069 for PCM8 Mem Rec & Play,2009/06/11
	}
	//+++END+++ Add by pgy SC-3069 for PCM8 Mem Rec & Play,2009/06/11
    pList->MemBlockEntry[pList->nInPos].dwBufSize = dwBufSize;
    pList->MemBlockEntry[pList->nInPos].pOnPlayMemBlockDone = (PVOID)OnPlayMemBlockDone;
    pList->MemBlockEntry[pList->nInPos].pV = pV;

    pList->MemBlockEntry[pList->nInPos].dwStartOffset = 0;
    pList->MemBlockEntry[pList->nInPos].dwMappedStartPos = DWORD(-1);
    pList->MemBlockEntry[pList->nInPos].dwMappedEndPos = DWORD(-1);
    pList->MemBlockEntry[pList->nInPos].bPendingMark = TRUE;
    pList->MemBlockEntry[pList->nInPos].dwPlaySize = dwBufSize;
    pList->nInPos = (pList->nInPos + 1) % MAX_PLAYMEMBLOCK;

    pList->bListIsEmpty = (pList->nInPos == pList->nOutPos);

#if 1
	PPLAY_OP pPO;
	{
		pPO = &pCh->PlayOp;
		
		PMEMBLOCK_PLAYOBJECT pMemBlockObject;
		
		// memblock playlist is NULL, and have memory block to play
		// start memory double buffer play task            
		
		if (pPO->nType == PLAY_NULL && !pPO->MemBlockList.bListIsEmpty)
		{
			pPO->nCurCodec = nCodec; //added by xiaxinjun for Q5315-63 问题11 2012.07.19
			if ((pMemBlockObject = GetPlayObject(pPO)))
			{
				
				PVOICEIOINFO pHwpi;
				pHwpi = &pPO->PlayBufferInfo;
				
				pHwpi->pucBuffer  = pMemBlockObject->pBuf;
				pHwpi->dwBufSize  = pMemBlockObject->dwBufSize;
				pHwpi->dwFlag   = BUF_STATIC;
				pHwpi->dwNextOffset  = pMemBlockObject->dwStartOffset;
				pHwpi->dwEndOffset  = pHwpi->dwBufSize - 1;
				pHwpi->dwEndOfSSMOp  = DWORD(-1);//unreferenced.
				pHwpi->lpPlayEndProc = PlayEndProc;
				pHwpi->bCallBackPending = FALSE;
				
				//+++start+++ added by cxq for SsmPlayMemBlock，无法进入回调函数, 2008.01.03
				pPO->nType = PLAY_MEMBLOCK;
				pPO->nEndReason = CHKPLAY_PLAYING;
				pPO->dwDataLen = 0L;//added by yy for Q5315-3 dwDataLen清零操作
				//+++ end +++ added by cxq for SsmPlayMemBlock，无法进入回调函数, 2008.01.03
				
				HwDll[pCh->nBId].HwStartPlay(pCh->nBId, pCh->nBCh, pMemBlockObject->nFormat, pHwpi);
			}
		}
	}
#endif

    LeaveCriticalSection(&pList->ListLock);

#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//RETURN:
// -1:  error occured
// 0:  operation succeeds
int WINAPI SsmStopPlayMemBlock(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
	BOOL bResult=FALSE;
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStopPlayMemBlock(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1L;

    if (!ValidateAppCh(ch)) return -1L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1L;

    PPLAY_OP pPO = &pCh->PlayOp;


	EnterCriticalSection(&pCh->PlayOp.csPlayOp);
    bResult = StopPlayMemBlock(pCh, CHKPLAY_APPLICATION_END);
	LeaveCriticalSection(&pCh->PlayOp.csPlayOp);

#ifdef SHP_A3_TRACE
	
	if (bResult)
	{
		if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
	}
	else
	{
		wsprintf(szSsmErrMsg, "Error operation: channel is not playing MemBlock!");
        if (Cfg.bApiDbg) DVApiShowError(ch);
	}
#endif
    return (bResult?0:-1);
}

//appended by xxb for 恒生,01.09,2002 -----


//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@    RECORD OPERATION   @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@


//*******************************************************************************
//PARAMETERS:
// nVolume: playing volume, scale=-6~6, default=0, 1=+3DB
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*******************************************************************************
int WINAPI SsmSetRecVolume(int ch, int nVolume)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetRecVolume(%d, %d): ", ch, nVolume);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1;

    if (!SetChRecVolume(pCh, nVolume))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}


//*******************************************************************************
//RETURN:
// -1: error occured
// 0: REC_NULL
// 1: REC_FILE
// 2: REC_FILE_PAUSED
// 3: REC_MEM
//*******************************************************************************
int WINAPI SsmGetRecType(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetRecType(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1;

    int nResult = (int) SetGetRecType(pCh);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return nResult;
}


//+++++START+++++ added by yjl for SC-1915, 2008.11.12
/*
*	@brief	立体声函数
*	@pszFileName[IN]	用户指定的立体声录音文件名，以wav为结尾
*	@ch1[IN]	通道1编号
*	@ch2[IN]	通道2编号
*	@nFormat[IN]	录音文件格式
*	@return	1：启动立体声函数成功 -1：失败
*	@note	调用该函数前必须要调用SsmRecToFile录制相应的通道，否则该函数无效
 */
int WINAPI SsmRecStereoToFile(LPSTR pszFileName, DWORD ch1, DWORD ch2, int nFormat)
{
	if(strlen(pszFileName) >= MAX_PATH)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "Length of pszFileName must less than %d", MAX_PATH);
		return -1;
	}

#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmRecStereoToFile(%s, %d, %d, %d): ", pszFileName, ch1, ch2, nFormat);
#endif

	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch1)) return -1;
	if(!ValidateAppCh(ch2)) return -1;
	PCH_INFO pCh1 = &Board[pAppCh[ch1].nBId].pCh[pAppCh[ch1].nBCh];
	PCH_INFO pCh2 = &Board[pAppCh[ch2].nBId].pCh[pAppCh[ch2].nBCh];
	if(!QueryOpRec(pCh1)) return -1;
	if(!QueryOpRec(pCh2)) return -1;

	PREC_OP p1 = &pCh1->RecOp;
	PREC_OP p2 = &pCh2->RecOp;
	
	char szTempPath[MAX_PATH];


	if (nFormat == -1) nFormat = p1->nDfltRecCodec; 

	if (nFormat != A_LAW && nFormat != U_LAW)
	{
#ifdef SHP_A3_TRACE 
		wsprintf(szSsmErrMsg, "SsmRecStereoToFile failed.Unsupported foramt,stereo file only support A_LAW and U_LAW.");
		if(Cfg.bApiDbg) DVApiShowError();
#endif
		return -1;	
	}

	//检查两个通道的当前录音状态，并进行相应的操作！仅支持在REC_NULL和REC_FILE状态下进行立体声录音！
	if ((p1->nRecType != REC_NULL && p1->nRecType != REC_FILE)
		||(p2->nRecType != REC_NULL && p2->nRecType != REC_FILE)
		)
	{
#ifdef SHP_A3_TRACE 
		wsprintf(szSsmErrMsg, "SsmRecStereoToFile failed.one of stereo channels is recording to memroy now.");
		if(Cfg.bApiDbg) DVApiShowError();
#endif
		return -1;	
	}

	if (
		(p1->nRecType == REC_FILE && (p1->nCodec != A_LAW && p1->nCodec != U_LAW) )	//p1 recording and codec not a or u
		||(p2->nRecType == REC_FILE && (p2->nCodec != A_LAW && p2->nCodec != U_LAW) )	//p2 recording and codec not a or u
		||((p1->nRecType == REC_FILE && p2->nRecType == REC_FILE) && p1->nCodec != p2->nCodec)	//p1 p2 recording and codec not same
		)
	{
#ifdef SHP_A3_TRACE 
		wsprintf(szSsmErrMsg, "SsmRecStereoToFile failed.one of stereo channel is recording to file,but format is not A_LAW or U_ALW,or two channel's recording format not same!");
		if(Cfg.bApiDbg) DVApiShowError();
#endif
		return -1;	
	}

	if (p1->bStereoRec || p2->bStereoRec)	//one of stereo channel is already recording to stereo file.
	{
#ifdef SHP_A3_TRACE 
		wsprintf(szSsmErrMsg, "SsmRecStereoToFile failed.one of stereo channel is already recording to stereo file.");
		if(Cfg.bApiDbg) DVApiShowError();
#endif
		return -1;
	}


	/*	创建录音文件	*/
	HANDLE hFile = CreateFile(pszFileName,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,0,NULL);
	if(hFile == NULL)
	{
#ifdef SHP_A3_TRACE 
		wsprintf(szSsmErrMsg, "create stereo file failed!");
		if(Cfg.bApiDbg) DVApiShowError();
#endif
		return -1;
	}

	/*	初始化wav文件头	*/
	PCM_HEAD wavhead;
	strncpy(wavhead.riff,"RIFF",4);
	wavhead.rifflen  = 0xFFFFFFFF;
	strncpy(wavhead.wavefmt,"WAVEfmt ",8);
	wavhead.fmtsize=0x12;
	wavhead.pcm_format = nFormat;
	wavhead.mono = 2;
	wavhead.sample_rate=8000L;
	wavhead.avgbyte=8000L;
	wavhead.blockalign = 1;
	wavhead.bits =8;
	wavhead.cbsize=0;
	strncpy(wavhead.fact,"fact",4);
	wavhead.factsize = 4L;
	wavhead.factinfo = 0xFFFFFFFF - 50L;
	strncpy(wavhead.data,"data",4);
	wavhead.datalen  = 0xFFFFFFFF - 50L;
	
	/*	写wav文件头	*/
	DWORD dwHeadLen = 58L;
	DWORD dwDataWritten;
	SetFilePointer(hFile,0L,NULL,FILE_BEGIN);
	if(!WriteFile(hFile,(const char*)&wavhead, dwHeadLen,&dwDataWritten,NULL))
	{	
#ifdef SHP_A3_TRACE 
		wsprintf(szSsmErrMsg, "Write stereo file error! Maybe file is in use!");
		if(Cfg.bApiDbg) DVApiShowError();
#endif
		return -1;
	}


	p1->nOldRecType=p1->nRecType;	//记录老的录音状态，放在这里比较合理
	p2->nOldRecType=p2->nRecType;

	if (p1->nRecType == REC_NULL)	//no rec file channel,start rectofile
	{
		GetTempPath(MAX_PATH,szTempPath);
		GetTempFileName(szTempPath,"Syn",0,p1->szTempPath);
		if(!RecToFileA(pCh1,p1->szTempPath,nFormat,0,-1,-1,0, NULL,NULL, NULL))
		{
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowError(ch1);//add param "ch" //added by xxh for write api to log, 2006.12.19
#endif
			return -1;
		}
	}

	if (p2->nRecType == REC_NULL)	//no rec file channel,start rectofile
	{
		GetTempPath(MAX_PATH,szTempPath);
		GetTempFileName(szTempPath,"Syn",0,p2->szTempPath);
		if(!RecToFileA(pCh2,p2->szTempPath,nFormat,0,-1,-1,0, NULL,NULL, NULL))
		{
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowError(ch2);//add param "ch" //added by xxh for write api to log, 2006.12.19
#endif
			return -1;
		}
	}

	p1->bStereoRec = TRUE;
	p2->bStereoRec = TRUE;
	p1->nStereoCh = ch2;
	p2->nStereoCh = ch1;
	p1->hStereoFile = hFile;
	p2->hStereoFile = hFile;
	p1->dwStereoDataLen = 0;
	p2->dwStereoDataLen = 0;

#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) DVApiShowOK();
#endif
	return 0; 
}


/*
*	@brief	停止录制立体声文件
*	@ch1[IN]	通道1
*	@ch2[IN]	通道2
*	@return		-1:调用失败 0：成功
 */
int WINAPI SsmStopRecStereoToFile(DWORD ch1, DWORD ch2)
{
#ifdef SHP_A3_TRACE 
	 APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmStopRecStereoToFile(%d, %d): ", ch1, ch2);
#endif
	
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch1)) return -1;
	if(!ValidateAppCh(ch2)) return -1;
	PCH_INFO pCh1 = &Board[pAppCh[ch1].nBId].pCh[pAppCh[ch1].nBCh];
	PCH_INFO pCh2 = &Board[pAppCh[ch2].nBId].pCh[pAppCh[ch2].nBCh];
	if(!QueryOpRec(pCh1)) return -1;
	if(!QueryOpRec(pCh2)) return -1;

	PREC_OP p1 = &pCh1->RecOp;
	PREC_OP p2 = &pCh2->RecOp;

	
	if (!(p1->bStereoRec || p2->bStereoRec))
	{/*	必须保证已经调用了SsmRecStereoToFile且成功	*/
#ifdef SHP_A3_TRACE 
		wsprintf(szSsmErrMsg, "ch1 or ch2 is not recording to stereo file!");
		if(Cfg.bApiDbg) DVApiShowError();
#endif
		return -1;
	}

	if (!(p1->nStereoCh == ch2 && p2->nStereoCh == ch1))
	{/*	不是相关通道，没有意义，返回失败	*/
#ifdef SHP_A3_TRACE 
		wsprintf(szSsmErrMsg, "ch1 and ch2 are not relation of stereo channels!");
		if(Cfg.bApiDbg) DVApiShowError();
#endif
		return -1;
	}

	if (p1->nOldRecType == REC_NULL && p1->nRecType == REC_FILE)	//the channel old status is not rec to file.
	{
		EnterCriticalSection(&pCh1->RecOp.csOpFile);//added by xxb, for录音文件句柄多线程保护,2004.07.16
		StopRecToFile(pCh1, TRUE);
		pCh1->RecOp.nEndReason = CHKRECORD_APPLICATION_END; //added by xxb for 恒生,01.09,2002 +++++
		LeaveCriticalSection(&pCh1->RecOp.csOpFile);//added by xxb, for录音文件句柄多线程保护,2004.07.16

		DeleteFile(p1->szTempPath);	//delete temp file
	}

	if (p2->nOldRecType == REC_NULL && p2->nRecType == REC_FILE)	//the channel old status is not rec to file.
	{
		EnterCriticalSection(&pCh2->RecOp.csOpFile);//added by xxb, for录音文件句柄多线程保护,2004.07.16
		StopRecToFile(pCh2, TRUE);
		pCh2->RecOp.nEndReason = CHKRECORD_APPLICATION_END; //added by xxb for 恒生,01.09,2002 +++++
		LeaveCriticalSection(&pCh2->RecOp.csOpFile);//added by xxb, for录音文件句柄多线程保护,2004.07.16
		
		DeleteFile(p2->szTempPath);	//delete temp file
	}


	if(p1->bStereoRec)	UpdateStereoWavHead(pCh1);
	if (p1->hStereoFile != INVALID_HANDLE_VALUE) {CloseHandle(p1->hStereoFile);p1->hStereoFile = INVALID_HANDLE_VALUE;}
	if (p2->hStereoFile != INVALID_HANDLE_VALUE) {p2->hStereoFile = INVALID_HANDLE_VALUE;}

	p1->bStereoRec = FALSE;
	p2->bStereoRec = FALSE;
	
#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) DVApiShowOK();
#endif
	
	return 0;
}


/*
*	@brief	查询文件立体声录音任务的完成情况
*	@ch1[IN]	通道1
*	@ch2[IN]	通道2	
*	@return		0：正常结束 1：正在进行 2：单通道录音暂停 3：单通道录音结束 4：单通道录音出错 -1：失败
 */
int WINAPI SsmChkStereoToFile(DWORD ch1, DWORD ch2)
{
#ifdef SHP_A3_TRACE 
	 APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmChkStereoToFile(%d, %d): ",ch1, ch2);
#endif

	int nResult;

	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch1)) return -1;
	if(!ValidateAppCh(ch2)) return -1;
	PCH_INFO pCh1 = &Board[pAppCh[ch1].nBId].pCh[pAppCh[ch1].nBCh];
	PCH_INFO pCh2 = &Board[pAppCh[ch2].nBId].pCh[pAppCh[ch2].nBCh];

	if(!QueryOpRec(pCh1)) return -1;
	if(!QueryOpRec(pCh2)) return -1;
	PREC_OP p1 = &pCh1->RecOp;
	PREC_OP p2 = &pCh2->RecOp;


	if (p1->nStereoCh != ch2 || p2->nStereoCh != ch1)
	{/*	不是相关通道，没有意义，返回失败	*/
#ifdef SHP_A3_TRACE 
		wsprintf(szSsmErrMsg, "ch1 and ch2 are not relation of stereo channels!");
		if(Cfg.bApiDbg) DVApiShowError();
#endif
		return -1;
	}


	if(p1->bStereoRec && p2->bStereoRec)	//录音状态
	{
		nResult = 1;
	}
	else if (!p1->bStereoRec && !p2->bStereoRec)	//rec stereo normal stop,or not start.
	{
		nResult = 0;
	}
	else
	{
#ifdef SHP_A3_TRACE 
		wsprintf(szSsmErrMsg, "Error:ch1 and ch2 in different recording status.");
		if(Cfg.bApiDbg) DVApiShowError();
#endif
		nResult = -1;
	}

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg)
	{
		DVApiShowINT(ch1, nResult);
	}
#endif

	return nResult;	
}
//+++++ END +++++ added by yjl for SC-1915, 2008.11.12


//+++start+++	added by wangfeng for DST-24B Release, 2009.06.09
int WINAPI SsmDstGetWorkMode(int ch)
{
#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmDstGetWorkMode(%d): ",ch);
#endif
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch)) return -1;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	
	if(Board[pAppCh[ch].nBId].bDSTRecRawData)
		return 1;//原始数据采集模式
	else
		return 0;//普通工作模式
	
#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
#endif
	return 0;
}

int WINAPI SsmRecRawData(int ch, LPFNDSTRECRAWDATA lpfnDSTRecRawData)
{
#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmRecRawData(%d): ",ch);
#endif
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch)) return -1;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	
	if(!HwQueryOp(pAppCh[ch].nBId,pAppCh[ch].nBCh,HW_QUERY_OpRecRawData)) 
	{
		wsprintf(szSsmErrMsg, "The DST-24B/PCI(e)(+) must be the only card when recording raw wave files!");
		return -1;
	}
	
	RecRawData(pCh);
	lpfnDSTRecRawDataProcess = lpfnDSTRecRawData;
	
#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
#endif
	return 0;
}

int WINAPI SsmStopRecRawData(int ch)
{
#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmStopRecRawData(%d): ",ch);
#endif
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch)) return -1;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	
	StopRecRawData(pCh);
	lpfnDSTRecRawDataProcess = NULL;//动态原始码流
	
	return 0;
}

int WINAPI SsmSetRecRawCtrl0(int ch, WORD wCtrlData)
{
#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmSetRecRawCtrl0(): ");
#endif
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch)) return -1;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	
	SetRecRawCtrl0(pCh, wCtrlData);
	
#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) DVApiShowOK();
#endif
	return 0;
}

int WINAPI SsmSetRecRawCtrl1(int ch, WORD wCtrlData)
{
#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmSetRecRawCtrl1(): ");
#endif
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch)) return -1;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	
	SetRecRawCtrl1(pCh, wCtrlData);
	
#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) DVApiShowOK();
#endif
	return 0;
}

int WINAPI SsmStartRecBitFlow(int ch, LPFNDSTRECBITFLOW lpfnDSTRecBitFlow)
{
#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmStartRecBitFlow(%d): ",ch);
#endif
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch)) return -1;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	
	if(!HwQueryOp(pAppCh[ch].nBId,pAppCh[ch].nBCh,HW_QUERY_OpRecBitFlow)) 
	{
		wsprintf(szSsmErrMsg, "Operation not supported!");
		return -1;
	}
	
	StartRecBitFlow(pCh);
	Sleep(10);
	lpfnDSTRecBitFlowProcess = lpfnDSTRecBitFlow;
	
#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
#endif
	return 0;
}

int WINAPI SsmStopRecBitFlow(int ch)
{
#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmStopRecBitFlow(%d): ",ch);
#endif
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch)) return -1;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	
	StopRecBitFlow(pCh);
	lpfnDSTRecBitFlowProcess = NULL;
	
	return 0;
}
//+++ end +++	added by wangfeng for DST-24B Release, 2009.06.09

//*******************************************************************************
//PARAMETERS:
// pszFileName: file name to record to. If extended file name is not ".wav", a
//     non-filehead file is recorded.
// nFormat: specifies record format. If parameter "pszFileName" is a wave file, this
//    parameter is ignored.
//  =-1: using default record format
//  =6:  A_LAW
//  =7:  U_LAW
//  =17: ADPCM
// dwStartPos: start offset in file, not including file head for wave file.
// dwBytes: length(bytes) to record, affected by parameter "nMask";
// dwTime:  time in ms to record, affected by parameter "nMask";
// nMask:  determines whether parameter "dwBytes" or "wTime" is used to check end-of-recording
//  =0:  use dwBytes parameter
//  =1:  use dwTime parameter
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//NOTE:
// 1. If the pszFileName has no extension or it's extension is not ".wav", a non-wave file is
//    considered, which means no file head will be inserted in the file.
// 2. If file specified by pszFileName doesn't exist, a new file is created and recorded from the beginning
//    of the file, ignoring the parameter dwStartPos. If file pszFileName exists, the start recording position
//    will be the specified dwStartPos if it is less than or equal to the data length in file, or the end of file
//    if it is greater than data length in file.
// 3. Driver determines the CODEC format according to following condition:
//  (1) If pszFileName is a standard wave-file(that is, the file name has a ".wav" extension
//          and has correct wave file head), then parameter nFormat is ignored.
//      (2) If pszFileName is not a standard wave-file, nFormat is used. If nFormat=-1,
//          the default recording-format will be used, which can be specify in the configuration
//          file; otherwise nFormat is selected as the recording CODEC format.
//*******************************************************************************
int WINAPI SsmRecToFile(int ch, LPCSTR pszFileName, int nFormat,
                        DWORD dwStartPos, DWORD dwBytes, DWORD dwTime, int nMask)
{
    //+++start+++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    if (strlen(pszFileName) >= MAX_PATH)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Length of pszFileName must less than %d", MAX_PATH);
        return -1;
    }

    //+++ end +++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmRecToFile(%d, %s, %d, %ld, %ld, %ld, %d): ", ch, pszFileName, nFormat,
                                  dwStartPos, dwBytes, dwTime, nMask);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1;

    /*modified by jyp for sc-286,
     "bRunAsSpy"不是合适的用来区分FJ卡的变量,用IsValidSpyRecCh代替此段代码。
     IsValidSpyRecCh在函数RecToFileA中被调用。

     //+++START+++added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
     if(Board[pAppCh[ch].nBId].bRunAsSpy && ((G729A_EX==nFormat) || (GSM == nFormat)))
     {


      int nPcmTmp=-1, nCicTmp=-1;
      Board[pAppCh[ch].nBId].BChInPcm = HwGetCardType(pAppCh[ch].nBId) ? 23 : 30;
      if ( IsSpyPcm(pAppCh[ch].nLogicPcm, &nPcmTmp ) )
      {
       nCicTmp = Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh].nSpyPcm * Board[pAppCh[ch].nBId].BChInPcm +
        Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh].nSpyCic;


       if(Spy_ValidateCic(nCicTmp))
       {
        int nSpyCic  = pAppSpyCIC[nCicTmp].nSpyCic;
        int nSpyPcm  = pAppSpyCIC[nCicTmp].nSpyPcm;

        PSPYCICINFO pSpyCic = &pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic];
        PCH_INFO pCh0=pSpyCic->pCh[0];
                    PCH_INFO pCh1=pSpyCic->pCh[1];
        if((pCh0->RecOp.nRecType != REC_NULL) || (pCh1->RecOp.nRecType != REC_NULL))
        {
         wErrorCode = C_ERROR_INVALID_PARAMETER;
         wsprintf(szSsmErrMsg, "It is not support. This Cic is busy recording!.");
         return -1;
        }

       }
      }
     }
     //+++END+++added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
    */

    //add by wangjiang for fix bug 2003.4.15---begin
    if ((nMask == 1) && (dwTime >= 0x20000000))
        dwTime = 0xffffffff; //add by wangjiang for fix bug 2003.4.25

    //add by wangjiang for fix bug 2003.4.15---end

    pCh->RecOp.bSaveToFileOnBargin = FALSE;//appened by xxb,for BargIn录音回退, 2003.06.24

// if(!RecToFileA(pCh,pszFileName,nFormat,dwStartPos,dwBytes,dwTime,nMask, NULL))  //masked by sh for SsmRecToFileB, 2006.07.28

    //+++start+++ added by lgj for Support G729A, 2006.11.13
    if (G729A_EX == nFormat)
    {
        nFormat = G729A;
    }

    //+++ end +++ added by lgj for Support G729A, 2006.11.13

    /*
     int board, temp;
     SsmGetChHdInfo(ch, &board, &temp);
     if (SsmGetBoardModel(board) == 0x66)
     {
      wErrorCode = C_ERROR_INVALID_PARAMETER;
      wsprintf(szSsmErrMsg, "It is not support. Please Use SpyRecToFile() instead.");
      return -1;
     }
    */

	if(!RecToFileA(pCh,pszFileName,nFormat,dwStartPos,dwBytes,dwTime,nMask, NULL,NULL, NULL)) //added by sh for for SsmRecToFileB, 2006.07.28
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//*******************************************************************************
//PARAMETERS:
// pszFileName: file name to record to. If extended file name is not ".wav", a
//     non-filehead file is recorded.
// nFormat: specifies record format. If parameter "pszFileName" is a wave file, this
//    parameter is ignored.
//  =-1: using default record format
//  =6:  A_LAW
//  =7:  U_LAW
//  =17: ADPCM
// dwStartPos: start offset in file, not including file head for wave file.
// dwBytes: length(bytes) to record, affected by parameter "nMask";
// dwTime:  time in ms to record, affected by parameter "nMask";
// nMask:  determines whether parameter "dwBytes" or "wTime" is used to check end-of-recording
//  =0:  use dwBytes parameter
//  =1:  use dwTime parameter
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//NOTE:
// 1. If the pszFileName has no extension or it's extension is not ".wav", a non-wave file is
//    considered, which means no file head will be inserted in the file.
// 2. If file specified by pszFileName doesn't exist, a new file is created and recorded from the beginning
//    of the file, ignoring the parameter dwStartPos. If file pszFileName exists, the start recording position
//    will be the specified dwStartPos if it is less than or equal to the data length in file, or the end of file
//    if it is greater than data length in file.
// 3. Driver determines the CODEC format according to following condition:
//  (1) If pszFileName is a standard wave-file(that is, the file name has a ".wav" extension
//          and has correct wave file head), then parameter nFormat is ignored.
//      (2) If pszFileName is not a standard wave-file, nFormat is used. If nFormat=-1,
//          the default recording-format will be used, which can be specify in the configuration
//          file; otherwise nFormat is selected as the recording CODEC format.
//*******************************************************************************
int WINAPI SsmRecToFileA(int ch, LPCSTR pszFileName, int nFormat,
                         DWORD dwStartPos, DWORD dwBytes, DWORD dwTime, int nMask,
                         LPRECTOMEM pfnRecToMem)
{
    //+++start+++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    if (strlen(pszFileName) >= MAX_PATH)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Length of pszFileName must less than %d", MAX_PATH);
        return -1;
    }

    //+++ end +++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmRecToFileA(%d, %s, %d, %ld, %ld, %ld, %d, %08x): ", ch, pszFileName, nFormat,
                                  dwStartPos, dwBytes, dwTime, nMask, pfnRecToMem);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1;

    //+++START+++added by gaoliang for SC-1124pVoid=NULL时调用SsmRecToFileB函数几秒后程序崩溃2008/06/12
//	PREC_OP p = &pCh->RecOp;
//	p->SelRecFlag = 0;
    //+++END+++added by gaoliang for SC-1124pVoid=NULL时调用SsmRecToFileB函数几秒后程序崩溃2008/06/12
    //add by wangjiang for fix bug 2003.4.15---begin
    if ((nMask == 1) && (dwTime >= 0x20000000))
        dwTime = 0xffffffff; //add by wangjiang for fix bug 2003.4.25

    //add by wangjiang for fix bug 2003.4.15---end

    pCh->RecOp.bSaveToFileOnBargin = FALSE;//appened by xxb,for BargIn录音回退, 2003.06.24

// if(!RecToFileA(pCh,pszFileName,nFormat,dwStartPos,dwBytes,dwTime,nMask,pfnRecToMem))  //masked by sh for SsmRecToFileB, 2006.07.28

    //+++start+++ added by lgj for Support G729A, 2006.11.13
    if (G729A_EX == nFormat)
    {
        nFormat = G729A;
    }

    //+++ end +++ added by lgj for Support G729A, 2006.11.13
    /*
     int board, temp;
     SsmGetChHdInfo(ch, &board, &temp);
     if (SsmGetBoardModel(board) == 0x66)
     {
      wErrorCode = C_ERROR_INVALID_PARAMETER;
      wsprintf(szSsmErrMsg, "It is not support. Please Use SpyRecToFile() instead.");
      return -1;
     }
    */

	if(!RecToFileA(pCh,pszFileName,nFormat,dwStartPos,dwBytes,dwTime,nMask,pfnRecToMem,NULL,NULL))	//added by sh for for SsmRecToFileB, 2006.07.28
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//+++Start+++ added by sh for SsmRecToFileB, 2006.07.28

//*******************************************************************************
//PARAMETERS:
// pszFileName: file name to record to. If extended file name is not ".wav", a
//     non-filehead file is recorded.
// nFormat: specifies record format. If parameter "pszFileName" is a wave file, this
//    parameter is ignored.
//  =-1: using default record format
//  =6:  A_LAW
//  =7:  U_LAW
//  =17: ADPCM
// dwStartPos: start offset in file, not including file head for wave file.
// dwBytes: length(bytes) to record, affected by parameter "nMask";
// dwTime:  time in ms to record, affected by parameter "nMask";
// nMask:  determines whether parameter "dwBytes" or "wTime" is used to check end-of-recording
//  =0:  use dwBytes parameter
//  =1:  use dwTime parameter
// pfnRecToMem:Callback function pointer.
// pV:pointer for the use of pfnRecToMem.

//RETURN:
// -1:  error occured
// 0:  operation succeeds
//NOTE:
// 1. If the pszFileName has no extension or it's extension is not ".wav", a non-wave file is
//    considered, which means no file head will be inserted in the file.
// 2. If file specified by pszFileName doesn't exist, a new file is created and recorded from the beginning
//    of the file, ignoring the parameter dwStartPos. If file pszFileName exists, the start recording position
//    will be the specified dwStartPos if it is less than or equal to the data length in file, or the end of file
//    if it is greater than data length in file.
// 3. Driver determines the CODEC format according to following condition:
//  (1) If pszFileName is a standard wave-file(that is, the file name has a ".wav" extension
//          and has correct wave file head), then parameter nFormat is ignored.
//      (2) If pszFileName is not a standard wave-file, nFormat is used. If nFormat=-1,
//          the default recording-format will be used, which can be specify in the configuration
//          file; otherwise nFormat is selected as the recording CODEC format.
//*******************************************************************************

int WINAPI SsmRecToFileB(int ch, LPCSTR pszFileName, int nFormat,
                         DWORD dwStartPos, DWORD dwBytes, DWORD dwTime, int nMask,
                         LPRECTOMEMB pfnRecToMem, PVOID pV)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmRecToFileB(%d, %s, %d, %ld, %ld, %ld, %d, %08x, %08x): ", ch, pszFileName, nFormat,
                                  dwStartPos, dwBytes, dwTime, nMask, pfnRecToMem, pV);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1;

    //+++START+++added by gaoliang for SC-1124pVoid=NULL时调用SsmRecToFileB函数几秒后程序崩溃2008/06/12
//	PREC_OP p = &pCh->RecOp;
//	p->SelRecFlag = 1;
    //+++END+++added by gaoliang for SC-1124pVoid=NULL时调用SsmRecToFileB函数几秒后程序崩溃2008/06/12
    //add by wangjiang for fix bug 2003.4.15---begin
    if ((nMask == 1) && (dwTime >= 0x20000000))
        dwTime = 0xffffffff; //add by wangjiang for fix bug 2003.4.25

    //add by wangjiang for fix bug 2003.4.15---end

    pCh->RecOp.bSaveToFileOnBargin = FALSE;//appened by xxb,for BargIn录音回退, 2003.06.24

    //+++start+++ added by lgj for Support G729A, 2006.11.13
    if (G729A_EX == nFormat)
    {
        nFormat = G729A;
    }

    //+++ end +++ added by lgj for Support G729A, 2006.11.13
    /*
     int board, temp;
     SsmGetChHdInfo(ch, &board, &temp);
     if (SsmGetBoardModel(board) == 0x66)
     {
      wErrorCode = C_ERROR_INVALID_PARAMETER;
      wsprintf(szSsmErrMsg, "It is not support. Please Use SpyRecToFile() instead.");
      return -1;
     }
    */

	if(!RecToFileA(pCh,pszFileName,nFormat,dwStartPos,dwBytes,dwTime,nMask,NULL,pfnRecToMem,pV))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//+++ End +++ added by sh for SsmRecToFileB, 2006.07.28

//+++BEGIN+++ appened by xxb,for BargIn录音回退, 2003.06.24

//*******************************************************************************
//PARAMETERS:
// pszFileName: file name to record to. If extended file name is not ".wav", a
//     non-filehead file is recorded.
// nFormat: specifies record format. If parameter "pszFileName" is a wave file, this
//    parameter is ignored.
//  =-1: using default record format
//  =6:  A_LAW
//  =7:  U_LAW
//  =17: ADPCM
// dwStartPos: start offset in file, not including file head for wave file.
// dwBytes: length(bytes) to record, affected by parameter "nMask";
// dwTime:  time in ms to record, affected by parameter "nMask";
// nMask:  determines whether parameter "dwBytes" or "wTime" is used to check end-of-recording
//  =0:  use dwBytes parameter
//  =1:  use dwTime parameter
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//NOTE:
// 1. If the pszFileName has no extension or it's extension is not ".wav", a non-wave file is
//    considered, which means no file head will be inserted in the file.
// 2. If file specified by pszFileName doesn't exist, a new file is created and recorded from the beginning
//    of the file, ignoring the parameter dwStartPos. If file pszFileName exists, the start recording position
//    will be the specified dwStartPos if it is less than or equal to the data length in file, or the end of file
//    if it is greater than data length in file.
// 3. Driver determines the CODEC format according to following condition:
//  (1) If pszFileName is a standard wave-file(that is, the file name has a ".wav" extension
//          and has correct wave file head), then parameter nFormat is ignored.
//      (2) If pszFileName is not a standard wave-file, nFormat is used. If nFormat=-1,
//          the default recording-format will be used, which can be specify in the configuration
//          file; otherwise nFormat is selected as the recording CODEC format.
//*******************************************************************************
int WINAPI SsmRecToFileEx(int ch, LPCSTR pszFileName, int nFormat,
                          DWORD dwStartPos, DWORD dwBytes, DWORD dwTime, int nMask,
                          BOOL bSaveToFileOnBargin, DWORD dwRollbackTime)
{
    //+++start+++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    if (strlen(pszFileName) >= MAX_PATH)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Length of pszFileName must less than %d", MAX_PATH);
        return -1;
    }

    //+++ end +++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmRecToFileEx(%d, %s, %d, %ld, %ld, %ld, %d, %d, %ld): ", ch, pszFileName, nFormat,
                                  dwStartPos, dwBytes, dwTime, nMask, bSaveToFileOnBargin, dwRollbackTime);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1;

    //add by wangjiang for fix bug 2003.4.15---begin
    if ((nMask == 1) && (dwTime >= 0x20000000))
        dwTime = 0xffffffff; //add by wangjiang for fix bug 2003.4.25

    //add by wangjiang for fix bug 2003.4.15---end

    pCh->RecOp.bBarginDetected = FALSE;

    pCh->RecOp.bSaveToFileOnBargin = bSaveToFileOnBargin;

    if (pCh->RecOp.bSaveToFileOnBargin)
        pCh->RecOp.dwRollbackTime = dwRollbackTime;

    if (nFormat == A_LAW
            || nFormat == U_LAW
            || nFormat == ADPCM //added by xxb, for SsmRecToFileEx支持Adpcm,2004.11.05
            || ((nFormat == -1)
                && (pCh->RecOp.nDfltRecCodec == A_LAW
                    || pCh->RecOp.nDfltRecCodec == U_LAW
                    || pCh->RecOp.nDfltRecCodec == ADPCM))) //added by xxb, for SsmRecToFileEx支持Adpcm,2004.11.05
    {
        // if(!RecToFileA(pCh,pszFileName,nFormat,dwStartPos,dwBytes,dwTime,nMask, NULL)) //masked by sh for SsmRecToFileB, 2006.07.28
	//	if(!RecToFileA(pCh,pszFileName,nFormat,dwStartPos,dwBytes,dwTime,nMask, NULL, NULL))  //added by sh for SsmRecToFileB, 2006.07.28
		if(!RecToFileA(pCh,pszFileName,nFormat,dwStartPos,dwBytes,dwTime,nMask, NULL, NULL, NULL))  //modified by jyp, 2008.12.02
        {
#ifdef SHP_A3_TRACE

            if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
            return -1;
        }
    }
    else
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "nFormat=%d not supported", nFormat);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//+++END+++ appened by xxb,for BargIn录音回退, 2003.06.24

//*******************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*******************************************************************************
int WINAPI SsmStopRecToFile(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStopRecToFile(%d): ", ch);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1;

    /*
     //+++START+++added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
     if(Board[pAppCh[ch].nBId].bRunAsSpy && (pCh->RecOp.nRecType != REC_NULL))
     {

      int nPcmTmp=-1, nCicTmp=-1;
      Board[pAppCh[ch].nBId].BChInPcm = HwGetCardType(pAppCh[ch].nBId) ? 23 : 30;
      if ( IsSpyPcm(pAppCh[ch].nLogicPcm, &nPcmTmp ) )
      {
       nCicTmp = Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh].nSpyPcm * Board[pAppCh[ch].nBId].BChInPcm +
        Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh].nSpyCic;


       if(Spy_ValidateCic(nCicTmp))
       {
        int nSpyCic  = pAppSpyCIC[nCicTmp].nSpyCic;
        int nSpyPcm  = pAppSpyCIC[nCicTmp].nSpyPcm;

        PSPYCICINFO pSpyCic = &pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic];

        if(pSpyCic->nRecordState == 4)
         pSpyCic->nRecordState = 0;

       }
      }
     }
     //+++END+++added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
    */
	//+++STRART+++added by gaoliang for SC-3033 for SsmStopRecToFile 只能停止文件录音，添加判断和报错信息，防止误操作 2009/09/29
	if (pCh->RecOp.nRecType != REC_FILE 
		&& pCh->RecOp.nRecType != REC_FILE_PAUSED)
	{
		 wErrorCode = C_ERROR_OP_UNOPENED;
		 wsprintf(szSsmErrMsg, "channel is not recording To File!");
#ifdef SHP_A3_TRACE

	  		 if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
		 return -1;  
	}
	//+++END+++added by gaoliang for SC-3033 SsmStopRecToFile SsmStopRecToFile 只能停止文件录音，添加判断和报错信息，防止误操作 2009/09/29

	//add by pgy for SC-1915
	if (pCh->RecOp.bStereoRec)
	{
		 wErrorCode = C_ERROR_UNSUPPORTED_OP;
		 wsprintf(szSsmErrMsg, "Channel is recording to a stereo file,you must use SsmStopRecStereoToFile to stop stereo record first!");
#ifdef SHP_A3_TRACE
	  		 if (Cfg.bApiDbg) DVApiShowError(ch);
#endif
		 return -1;  
	}
	//end add by pgy for SC-1915

    EnterCriticalSection(&pCh->RecOp.csOpFile);//added by xxb, for录音文件句柄多线程保护,2004.07.16

    pCh->RecOp.nEndReason = CHKRECORD_APPLICATION_END; //added by xxb for 恒生,01.09,2002 +++++

    StopRecToFile(pCh, TRUE);

    LeaveCriticalSection(&pCh->RecOp.csOpFile);//added by xxb, for录音文件句柄多线程保护,2004.07.16

#ifdef SHP_A3_TRACE
    //if (Cfg.bApiDbg) DVApiShowOK();//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) DVApiShowOK(ch);//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#endif
    return 0;
}


//*******************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*******************************************************************************
int WINAPI SsmPauseRecToFile(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmPauseRecToFile(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1;

    if (!PauseRecToFile(pCh))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//*******************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*******************************************************************************
int WINAPI SsmRestartRecToFile(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmRestartRecToFile(%d): ", ch);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1;

    if (!RestartRecToFile(pCh))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//*******************************************************************************
//RETURN:
// -1:  error occured
// >=0: time length since last recording-to-file command is issued in millisecond
//*******************************************************************************
LONG WINAPI SsmGetRecTime(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetRecTime(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1L;

    if (!ValidateAppCh(ch)) return -1L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1L;

// return (LONG) GetRecTime(pCh);   // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ replaced by cxg,02.20,2002 for API-DEBUG
    //LONG lResult = (LONG) GetRecTime(pCh);
	long lResult;
	if(Board[pAppCh[ch].nBId].nType == SSM_IPR_R_SOFT)
	{
		lResult = pCh->RecOp.dwRecTime;
	}
	else
	{
		lResult = (long) GetRecTime(pCh);
	}

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg && Cfg.bMask_SsmGetRecTime ) //&& pCh->nSsmGetRecTime!=lResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetRecTime = lResult;
        DVApiShowDWORD(ch, (DWORD)lResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return lResult;

    //++++END++++ replaced by cxg,02.20,2002 for API-DEBUG
}

//*******************************************************************************
//RETURN:
// -1:  error occured
// >=0: bytes left to record to file
//*******************************************************************************
LONG WINAPI SsmGetDataBytesToRecord(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetDataBytesToRecord(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1L;

    if (!ValidateAppCh(ch)) return -1L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1L;

    LONG lnResult = (LONG) GetDataBytesToRecord(pCh);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowINT(ch, (int)lnResult);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return lnResult;
}


//*******************************************************************************
//RETURN:
// -1:  error occured
// 0:  the recording process is terminated.
// 1:  the recording operation is in process.
//*******************************************************************************
int WINAPI SsmChkRecToFile(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmChkRecToFile(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1;

    //int nResult = ChkRecToFile(pCh);	//masked by wangfeng for synIPR, 2011.06.16
	//+++start+++	added by wangfeng for synIPR, 2011.06.16
	int nResult;
	if(Board[pAppCh[ch].nBId].nType == SSM_IPR_R_SOFT)
	{
		nResult = IPRCheckRecordToFile(pCh);
	}
	else
	{
		nResult = ChkRecToFile(pCh);
	}
	//+++ end +++	added by wangfeng for synIPR, 2011.06.16

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmChkRecToFile!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmChkRecToFile = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}


//added by xxb for 恒生,01.09,2002 +++++
//****************************************************************************
//RETURN:
// -1:      error occured
// 0=CHKRECORD_RECORDING:   recording
// 1=CHKRECORD_APPLICATION_END: application end
// 2=CHKRECORD_DTMF_END:   record operation is stopped by DTMF key
// 3=CHKRECORD_REMOTEHANGUP_END: recor operation is stopped by remote hangup
//****************************************************************************
int WINAPI SsmCheckRecord(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmCheckRecord(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1;

    int nResult = pCh->RecOp.nEndReason;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return nResult;
}

//added by xxb for 恒生,01.09,2002 -----


//*******************************************************************************
//入口参数：
//  ch：   通道编号。
//  pszFileName： 录音文件名。
//  dwStartPos： 文件中以字节为单位的录音起始位置。
//  dwBytes:  指定录音的字节数。只有当参数nMask=1时有效。
//  dwTime：  指定录音的时间（单位：秒）。只有当参数nMask=0时有效。
//  nMask：   指定使用哪一个参数作为录音长度。
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*******************************************************************************
int WINAPI SsmRecToMem(int ch, int nFormat, LPBYTE pBuf, DWORD dwBufSize, DWORD dwStartOffset)
{
    DWORD dwMinBufSize;
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmRecToMem(%d, %d, 0x%08lx, %ld, %ld): ", ch, nFormat, (unsigned long)pBuf, dwBufSize, dwStartOffset);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1;

	if (pBuf==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pBuf is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
    //+++BEGIN+++ Masked by xxb,for MP3格式不支持内存录音,2003.3.7
    /*
    if (( nFormat == 6
     || nFormat == 7
     || ( nFormat == -1 && pCh->PlayOp.nHwDfltPlayCodec != 17 ) )
     && Cfg.bUseAsIP )
     dwMinBufSize = PCM_LEN;
    else
     dwMinBufSize = ADPCM_LEN;
     */
    //+++END+++ Masked by xxb,for MP3格式不支持内存录音,2003.3.7

    //+++start+++ added by lgj for Support G729A, 2006.11.13
    if (G729A_EX == nFormat)
    {
        nFormat = G729A;
    }

    //+++ end +++ added by lgj for Support G729A, 2006.11.13
    /*
     int board, temp;
     SsmGetChHdInfo(ch, &board, &temp);
     if (SsmGetBoardModel(board) == 0x66)
     {
      wErrorCode = C_ERROR_INVALID_PARAMETER;
      wsprintf(szSsmErrMsg, "It is not support. Please Use SpyRecToFile() instead.");
      return -1;
     }
    */

    //+++BEGIN+++ Added by xxb,for MP3格式不支持内存录音,2003.3.7
    if ((nFormat == A_LAW
            || nFormat == U_LAW
			|| nFormat == PCM_8 //Add by pgy SC-3069 for PCM8 Mem Rec,2009/06/10
            || nFormat == PCM_16 //Add by jyp for sc-4865
            || (nFormat == -1 && pCh->RecOp.nDfltRecCodec != ADPCM)
            || (nFormat == G729A && pCh->RecOp.bEnG729ARec) //added by yxh for DTR Support RecToMem, 2006.05.24
            || nFormat == MP3 && pCh->RecOp.bEnMp3Rec)
            && Cfg.bUseAsIP)
        dwMinBufSize = PCM_LEN;
    else if (nFormat == GSM && pCh->RecOp.bEnGsmRec) //added by cxq for gsm, 2007.01.12
    {
        dwMinBufSize = GSM_FRAME_LEN * 2;
    }
    else if (nFormat == GSM && (Cfg.nGsmCodecEnable&0x1)) //added by cxq for GSM RecToMem, 2006.08.22
    {
        dwMinBufSize = GSM_FRAME_LEN * 32;
    }
    else
        dwMinBufSize = ADPCM_LEN;

    //+++END+++ Added by xxb,for MP3格式不支持内存录音,2003.3.7

    if (dwBufSize < dwMinBufSize)
    {
        wsprintf(szSsmErrMsg, "SsmRecToMem() buffer size must > %d !", dwMinBufSize);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    if (!RecToMem(pCh, nFormat, pBuf, dwBufSize, dwStartOffset))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//*******************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*******************************************************************************
int WINAPI SsmStopRecToMem(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStopRecToMem(%d): ", ch);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1;

    if (!StopRecToMem(pCh))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}


//*******************************************************************************
//RETURN:
// -1:  error occured
// >=0: the current offset in recording buffer
//*******************************************************************************
LONG WINAPI SsmGetRecOffset(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetRecOffset(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1L;

    if (!ValidateAppCh(ch)) return -1L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1L;

// return GetRecOffset(pCh);    // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ replaced by cxg,02.20,2002 for API-DEBUG
    //+++start+++ added by cxq for GSM RecToMem, 2006.08.23
    LONG lResult;

    PREC_OP pRec = &pCh->RecOp;

    if ((pRec->nCodec == GSM) &&
            !pRec->bEnGsmRec &&
            (Cfg.nGsmCodecEnable & 0x1)
// 			&& // masked by yy for SC-2922, 2009.12.10
// 			(pRec->nRecType == REC_MEM
// 			||pRec->nRecType == REC_MEMBLOCK) //Add by pgy DPC-1 support DTP-120C serial cards,only men rec need this,文件录音offset无意义！,2009/01/13
			)
    {
        lResult = (LONG)pRec->dwGsmOffset;
    }
    else
    {
        lResult = (LONG) HwGetRecOffset(pCh->nBId, pCh->nBCh); // masked by xxb,2002.5.13
    }

// LONG lResult = (LONG) HwGetRecOffset(pCh->nBId,pCh->nBCh); // masked by cxq, 2006.08.23
    //+++ end +++ added by cxq for GSM RecToMem, 2006.08.23
#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg && Cfg.bMask_SsmGetRecOffset ) //&& pCh->lSsmGetRecOffset!=lResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        //pCh->lSsmGetRecOffset = lResult;
        DVApiShowDWORD(ch, (DWORD)lResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    //return pCh->lSsmGetRecOffset;//masked by xxb,for 内存录音SsmGetRecOffset值不变,2003.07.31
    return lResult; //appended by xxb,for 内存录音SsmGetRecOffset值不变,2003.07.31

    //++++END++++ replaced by cxg,02.20,2002 for API-DEBUG
}



//*******************************************************************************
//RETURN:
// -1:  error occured
// 1:  operation succeeds
//*******************************************************************************
//int WINAPI SsmSetRecAGC(int ch, BOOL bEnable)		//masked by wangfeng for sc-4650, 2010.04.30
int WINAPI SsmSetRecAGC(int ch, int nAGCSwitch)		//added by wangfeng for sc-4650, 2010.04.30
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	//if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetRecAGC(%d，%d): ", ch, (int)bEnable);	//masked by wangfeng for sc-4650, 2010.04.30
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetRecAGC(%d，%d): ", ch, nAGCSwitch);	//added by wangfeng for sc-4650, 2010.04.30

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRecAGC(pCh)) return -1;

    //SetRecAGC(pCh, bEnable);	//masked by wangfeng for sc-4650, 2010.04.30
	SetRecAGC(pCh, nAGCSwitch);	//added by wangfeng for sc-4650, 2010.04.30

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    //return 1;      // masked by cqb for 函数返回BUG , 2004.9.29
    return 0;      // appended by cqb for 函数返回BUG , 2004.9.29
}

//*******************************************************************************
//RETURN:
// -1:  error occured
// 0:  recording AGC is closed
// 1:  recording AGC is open
//*******************************************************************************
int WINAPI SsmGetRecAGCSwitch(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetRecAGCSwitch(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRecAGC(pCh)) return -1;

    int nResult = (int) GetRecAGCSwitch(pCh);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return nResult;
}

//*******************************************************************************
//RETURN:
// -1:  error occured
// 0:  Record-mixer operation is not supported on specified channel
// 1:  Record-mixer operation is supported on specified channel
//REMARKS:
// While recording process is started normally, only speech coming from specified channel
// can be recorded. If the application needs to record the mixing speech of incoming
// and outcoming voice( such as playing voice data, speech from the other speaker through
// bus, etc.), then the record mixer should be opened.
//*******************************************************************************
int WINAPI SsmQueryOpRecMixer(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmQueryOpRecMixer(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    int nResult = (int) QueryOpRecMixer(pCh);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return nResult;
}

//*******************************************************************************
//PARAMETERS:
// bEnRecMixer: flag to determine whether record-mixer is used or not
//  =TRUE:  use record-mixer while recording operation is launched.
//  =FALSE:  do not use record-mixer while recording operation is launched.
// nMixerVolume: mixer volume. scale=-6db..+6db, default=0db
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*******************************************************************************
int WINAPI SsmSetRecMixer(int ch, BOOL bEnRecMixer, int nMixerVolume)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetRecMixer(%d, %d, %d): ", ch, bEnRecMixer, nMixerVolume);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRecMixer(pCh)) return -1;

    SetRecMixer(pCh, bEnRecMixer, nMixerVolume);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//RETURN:
// -1:  error occured
// 0:  operation succeeds
int WINAPI SsmGetRecMixerState(int ch, int* pnEnRecMixer, int* pnMixerVolume)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetRecMixerState(%d, 0x%08lx, 0x%08lx): ", ch, (unsigned long)pnEnRecMixer, (unsigned long)pnMixerVolume);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRecMixer(pCh)) return -1;

    GetRecMixer(pCh, pnEnRecMixer, pnMixerVolume);

    //++++START++++ replaced by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return=OK, EnRecMixer=%d, MixerVlm=%d", *pnEnRecMixer, *pnMixerVolume);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    //++++END++++ replaced by cxg,02.20,2002 for API-DEBUG
    return 0;
}



//PARAMETERS:
// dwTime:  time(in ms) of bytes to truncate in the recorded file.
//RETURN:
// -1:  error occured
// 0:  operation succeeds
int WINAPI SsmSetTruncateTail(int ch, DWORD dwTime)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetTruncateTail(%d, %ld): ", ch, dwTime);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1;

    int nResult = SetTruncateTail(pCh, dwTime);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return nResult;
}


//RETURN:
// -1:  error occured
// =0:  Truncate-tail operation not enabled
// >0:  Truncate-tail time length
LONG WINAPI SsmGetTruncateTailTime(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetTruncateTailTime(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1L;

    if (!ValidateAppCh(ch)) return -1L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1L;

    LONG lResult = GetTruncateTailTime(pCh);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowDWORD(ch, (DWORD)lResult);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return lResult;
}
/* +++ start ++++ add by jince problem:DS-9823*/
int WINAPI SsmSetRcvRegisterCallBack(RCVREGISTER RcvRegisterCallBack, int nSupportSipAgent)
{
	int nResult = 0;

#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetRcvRegisterCallBack(): ");
	
#endif
	if (!SsmApiIsOpen()) return -1L;

    nResult = CbSynSipRcvRegisterSetCallBack(RcvRegisterCallBack, nSupportSipAgent);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg)
	{
		if (nResult == 0)
			DVApiShowOK();
		else
			DVApiShowError(); 
	}
#endif
    return nResult;
}
int WINAPI SsmSetRegisterToRemoteCallBack(REGISTERTOREMOTE RcvRegisterCallBack)
{
	int nResult = 0;

#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetRegisterToRemoteCallBack(): ");
	
#endif
	if (!SsmApiIsOpen()) return -1L;

    nResult = CbSynSipRegisterToRemoteSetCallBack(RcvRegisterCallBack);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg)
	{
		if (nResult == 0)
			DVApiShowOK();
		else
			DVApiShowError(); 
	}
#endif
    return nResult;
}
/* +++ end +++ */
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//nFormat
// 6  ALAW
// 7  ULAW
//17 ADPCM
int WINAPI SsmRecordMemBlock(int ch, int nFormat, LPBYTE pBuf,
                             DWORD dwBufSize, RECORDMEMBLOCKHANDLER OnRecMemBlockDone, PVOID pV)
{
    UCHAR ucWatchDog = 0; //Added by xxb for DTMF Stop record error,2003.2.19
    DWORD dwMinBufSize;
    // appended by cxg,02.20,2002 for API-DEBUG
	if (SsmGetChType(ch)==18 || SsmGetChType(ch)==19)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Unsupport operation");
        return -1;
	}
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmRecordMemBlock(%d, %d, 0x%08lx, %ld, 0x%08lx, 0x%08lx): ", ch, nFormat, (unsigned long)pBuf, dwBufSize, (unsigned long)OnRecMemBlockDone, (unsigned long)pV);

#endif
    if (!SsmApiIsOpen()) return -1L;

    if (!ValidateAppCh(ch)) return -1L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	PRECMDL_OP pRecCh = &pCh->RecMdlOp;

    if (!QueryOpRec(pCh)) return -1L;

    //+++BEGIN+++ Masked by xxb,for MP3格式不支持内存录音,2003.3.7
    /*if( nFormat != 6 && nFormat != 7 && nFormat != 17 )
    {
     wsprintf(szSsmErrMsg,"Invalid parameter: \'format=%d\'", nFormat);
     #ifdef SHP_A3_TRACE
     if(Cfg.bApiDbg) DVApiShowError();
     #endif
     return -1;
    }

    if( ( nFormat == 6 || nFormat == 7) && Cfg.bUseAsIP )
     dwMinBufSize = PCM_LEN;
    else
     dwMinBufSize = ADPCM_LEN;*/
    //+++END+++ Masked by xxb,for MP3格式不支持内存录音,2003.3.7

    //+++start+++ added by lgj for Support G729A, 2006.11.13
    if (G729A_EX == nFormat)
    {
        nFormat = G729A;
    }

    //+++ end +++ added by lgj for Support G729A, 2006.11.13
    /*
     int board, temp;
     SsmGetChHdInfo(ch, &board, &temp);
     if (SsmGetBoardModel(board) == 0x66)
     {
      wErrorCode = C_ERROR_INVALID_PARAMETER;
      wsprintf(szSsmErrMsg, "It is not support. Please Use SpyRecToFile() instead.");
      return -1;
     }
    */

    //+++BEGIN+++ Added by xxb,for MP3格式不支持内存录音,2003.3.7
    if (nFormat != U_LAW
            && nFormat != A_LAW
			&& nFormat != PCM_8 //Add by pgy SC-3069 for PCM8 Mem Rec,2009/06/10
			&& nFormat != PCM_16 //Add by fr OS-521 for Enable PCM16 Rec,2011.09.27
            //  &&nFormat!=ADPCM   //masked by mengjin for VOX Rec,2005.7.11
            && !(nFormat == ADPCM && pCh->RecOp.bEnADPCMRec) //added by mengjin for VOX Rec,2005.7.11
            && !(nFormat == MP3 && pCh->RecOp.bEnMp3Rec)
            && !(nFormat == G729A && pCh->RecOp.bEnG729ARec) //added by lgj for Support G729A, 2006.11.13
            && !(nFormat == VOX && pCh->RecOp.bEnVOXRec)  //added by mengjin for VOX Rec,2005.7.11
            && !(nFormat == GSM && (Cfg.nGsmCodecEnable&0x1)) //added by cxq for GSM RecordMemBlock, 2006.11.29
            && !(nFormat == GSM && pCh->RecOp.bEnGsmRec)) //added by cxq for gsm, 2007.01.15
    {
		wErrorCode = C_ERROR_INVALID_FORMAT;
        wsprintf(szSsmErrMsg, "Invalid parameter: \'format=%d\'", nFormat);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    if ((nFormat == U_LAW
            || nFormat == A_LAW
			|| nFormat == PCM_8 //Add by pgy SC-3069 for PCM8 Mem Rec,2009/06/10
			|| nFormat == PCM_16 //Add by fr OS-521 for Enable PCM16 Rec,2011.09.27
            || (nFormat == G729A && pCh->RecOp.bEnG729ARec) //added by lgj for Support G729A, 2006.11.13
            || (nFormat == MP3 && pCh->RecOp.bEnMp3Rec)) && Cfg.bUseAsIP)
        dwMinBufSize = PCM_LEN;
    else if (nFormat == GSM && pCh->RecOp.bEnGsmRec) //added by cxq for gsm, 2007.01.12
    {
        dwMinBufSize = GSM_FRAME_LEN * 2;
    }
	else if (nFormat == GSM && (Cfg.nGsmCodecEnable&0x1)) //added by cxq for GSM RecordMemBlock, 2006.11.30
    {
        dwMinBufSize = GSM_FRAME_LEN * 32;
    }
    else
        dwMinBufSize = ADPCM_LEN;

    //+++END+++ Added by xxb,for MP3格式不支持内存录音,2003.3.7

    if (dwBufSize < dwMinBufSize)
    {
		wErrorCode = C_ERROR_OP_FAILURE;
        wsprintf(szSsmErrMsg, "RecToMemBlockBuffer must > %d !", dwMinBufSize);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    if (pCh->RecOp.nRecType != REC_NULL
            && pCh->RecOp.nRecType != REC_MEMBLOCK
            && !(pCh->RecOp.nRecType == REC_RECOGNIZE && nFormat == Cfg.nRecognizeCodec))

    {
		wErrorCode = C_ERROR_OP_FAILURE;
        wsprintf(szSsmErrMsg, "operation not open while channel is recording!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

	//add by cy 2010-11-25 begin
	pRecCh->bEnPrerecordProc = FALSE;
	if (pRecCh->bIsPrerecording)
	{
        HwStopRecord(pCh->nBId, pCh->nBCh);
        pRecCh->bIsPrerecording = FALSE;
    }
	//add by cy 2010-11-25 end

    PMEMBLOCK_RECLIST pList = &pCh->RecOp.MemBlockRecList;

    EnterCriticalSection(&pList->ListLock);	//lock every thing

    if ((pList->rec_in_pos + 1) % MAX_RECMEMBLOCK == pList->rec_out_pos)
    {
		wErrorCode = C_ERROR_OP_FAILURE;
        wsprintf(szSsmErrMsg, "RecordToMemBlockList is full !");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
		LeaveCriticalSection(&pList->ListLock);
        return -1;
    }

    pList->MemBlockEntry[pList->rec_in_pos].nFormat = nFormat;

    pList->MemBlockEntry[pList->rec_in_pos].pBuf = pBuf;
    pList->MemBlockEntry[pList->rec_in_pos].dwBufSize = dwBufSize;
    pList->MemBlockEntry[pList->rec_in_pos].pOnRecMemBlockDone = OnRecMemBlockDone;
    pList->MemBlockEntry[pList->rec_in_pos].pV = pV;

    pList->MemBlockEntry[pList->rec_in_pos].dwWriteOffset = 0;
    pList->rec_in_pos = (pList->rec_in_pos + 1) % MAX_RECMEMBLOCK;


    PCH_INFO pListenCh = NULL;
    int chL = pCh->BusOp.pnListenerCh[0];

    if (chL != -1)  //本通道正在被其他通道无总线监听(录音放音).
        pListenCh = &Board[pAppCh[chL].nBId].pCh[pAppCh[chL].nBCh];


    if (pCh->RecOp.nRecType == REC_NULL)
    {
        if (pListenCh &&
			((( pListenCh->nBoardModel==SSM_SHT_8A_PCI || pCh->nBoardModel==SSM_SHT_8A_PCI
			|| pListenCh->nBoardModel==SSM_SHT_8B_PCI || pCh->nBoardModel==SSM_SHT_8B_PCI //Add by pgy SC-2952 8b listen,2009/05/25
			|| pListenCh->nBoardModel==SSM_SHF_4D_PCI || pCh->nBoardModel==SSM_SHF_4D_PCI	//added by netwolf for SHF,2010.12.03
			|| !Cfg.nBusPlayListen)
			&& pListenCh->nBId != pCh->nBId) ||
			pListenCh->nBoardModel == SSM_DST_24B_PCI || pCh->nBoardModel == SSM_DST_24B_PCI ||	//added by wangfeng for sc-3874, 2009.11.30
                 pListenCh->nBoardModel == SSM_ATP_24A_PCI ||
                 pCh->nBoardModel == SSM_ATP_24A_PCI))
        {
            UnLinkTwoCh(pCh, pListenCh);
        }

        //+++start+++ added by cxq for GSM RecordMemBlock, 2006.12.01
        if ((nFormat == GSM))
        {
            if (pCh->RecOp.bEnGsmRec)
            {
                pCh->RecOp.nCodec = nFormat; //Added by xxb,for MP3格式不支持内存录音,2003.3.7
                pCh->RecOp.dwDataLen = 0;
                pCh->RecOp.dwSysRecBufSize = Cfg.dwRecBufSize;

                HwStartRecord(pCh->nBId, pCh->nBCh, pCh->RecOp.puRecBuf, pCh->RecOp.dwSysRecBufSize, 0, nFormat);
                pCh->RecOp.dwLastRecOffset = 0;
				HwSetRecReadOffset(pCh->nBId,pCh->nBCh,&pCh->RecOp.dwLastRecOffset);
            }
            else if ((Cfg.nGsmCodecEnable & 0x1))
            {
                pCh->RecOp.nCodec = nFormat;
                pCh->RecOp.dwSysRecBufSize = 2560;//该长度正好输出8帧Gsm数据
                pCh->RecOp.dwDataLen = (0xFFFFFFFF / GSM_FRAME_LEN) * GSM_FRAME_LEN;
                HwStartRecord(pCh->nBId, pCh->nBCh, pCh->RecOp.puRecBuf, pCh->RecOp.dwSysRecBufSize, 0L, 7);
                pCh->RecOp.dwLastRecOffset = 0;
            }
            else
            {
                wsprintf(szSsmErrMsg, "nFormat =%d not supported!", nFormat);
#ifdef SHP_A3_TRACE

                if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
				LeaveCriticalSection(&pList->ListLock);
                return -1;
            }
        }

        //+++ end +++ added by cxq for GSM RecordMemBlock, 2006.12.01
        else
        {
            pCh->RecOp.nCodec = nFormat; //Added by xxb,for MP3格式不支持内存录音,2003.3.7
            pCh->RecOp.dwDataLen = 0;
            pCh->RecOp.dwSysRecBufSize = Cfg.dwRecBufSize;

            HwStartRecord(pCh->nBId, pCh->nBCh, pCh->RecOp.puRecBuf, pCh->RecOp.dwSysRecBufSize, 0, nFormat);
            pCh->RecOp.dwLastRecOffset = 0;
			HwSetRecReadOffset(pCh->nBId,pCh->nBCh,&pCh->RecOp.dwLastRecOffset);
        }

        //+++start+++ added by cxq for GSM RecordMemBlock, 2006.12.01
        if (nFormat == GSM &&
                !pCh->RecOp.bEnGsmRec &&
                (Cfg.nGsmCodecEnable & 0x1))
        {
            pCh->RecOp.nTimerStat = RECTIMER_FROM_A;
            pCh->RecOp.puGsmRecBuf = pBuf;
            pCh->RecOp.dwGsmOffset = 0L;
            pCh->RecOp.dwGsmRecBufSize = dwBufSize;
        }

        //+++ end +++ added by cxq for GSM RecordMemBlock, 2006.12.01
        pCh->RecOp.nRecType = REC_MEMBLOCK;

        pCh->RecOp.nEndReason = CHKRECORD_RECORDING;

        pCh->RecOp.nHwRecStep = CHKRECORD_RECORDING;

        if (pListenCh &&
			((( pListenCh->nBoardModel==SSM_SHT_8A_PCI || pCh->nBoardModel==SSM_SHT_8A_PCI
			|| pListenCh->nBoardModel==SSM_SHT_8B_PCI || pCh->nBoardModel==SSM_SHT_8B_PCI //Add by pgy SC-2952 8b listen,2009/05/25
			|| pListenCh->nBoardModel==SSM_SHF_4D_PCI || pCh->nBoardModel==SSM_SHF_4D_PCI	//added by netwolf for SHF,2010.12.03
			|| !Cfg.nBusPlayListen)
			&& pListenCh->nBId != pCh->nBId) ||
			pListenCh->nBoardModel == SSM_DST_24B_PCI || pCh->nBoardModel == SSM_DST_24B_PCI ||	//added by wangfeng for sc-3874, 2009.11.30
                 pListenCh->nBoardModel == SSM_ATP_24A_PCI ||
                 pCh->nBoardModel == SSM_ATP_24A_PCI))
        {
            LinkTwoCh(pCh, 0, pListenCh);
        }
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
	
	LeaveCriticalSection(&pList->ListLock);

    return 0;
}

//RETURN:
// -1:  error occured
// 0:  operation succeeds
int WINAPI SsmStopRecordMemBlock(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStopRecordMemBlock(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1L;

    if (!ValidateAppCh(ch)) return -1L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1L;

	if (!StopRecordMemBlock(pCh))
    {
        //+++BEGIN+++ added by xxb,for 调用失败时,没有设置错误信息,2004.04.10
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        //+++END+++ added by xxb,for 调用失败时,没有设置错误信息,2004.04.10

        return -1;  //add by wangjiang 2003.6.6
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//appended by xxb for 恒生,01.09,2002 +++++

//****************************************************************************
//FUNCTION:
// Set DTMF-stop-record char set
//PARAMETERS:
// ch:  channel number
// lpstrDtmfCharSet: char set to Set DTMF-stop-record
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//****************************************************************************
int WINAPI SsmSetDTMFStopRecCharSet(int ch, LPCSTR lpstrDtmfCharSet)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetDTMFStopRecCharSet(%d, %s): ", ch, lpstrDtmfCharSet);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1;

	if (NULL == lpstrDtmfCharSet)
	{
        wsprintf(szSsmErrMsg, "Invalid parameter: DtmfCharSet is NULL!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
	}

    if (strlen(lpstrDtmfCharSet) >= 19)
    {
        wsprintf(szSsmErrMsg, "Invalid parameter: length of CharSet must <19");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    strcpy(pCh->RecOp.szDtmfCharSet, lpstrDtmfCharSet);  //added by xxb,2002.01.28

    int nResult = HwSetDTMFStopRecCharSet(pCh->nBId, pCh->nBCh, lpstrDtmfCharSet);
	if (nResult == 1)	//modify return value 1 to 0  SC-2859
	{
		nResult = 0;
	}
	else
	{
		nResult = -1;
	}
#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return nResult;
}

//****************************************************************************
//FUNCTION:
// Get DTMF-stop-record char set
//PARAMETERS:
// ch:  channel number
// lpstrDtmfCharSet: pointer to buffer for DTMF-stop-record char set
//RETURN:
// -1:  error occured
// len: string length of DTMF-stop-record char set
//****************************************************************************
int WINAPI SsmGetDTMFStopRecCharSet(int ch, LPSTR lpstrDtmfCharSet)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetDTMFStopRecCharSet(%d, 0x%08lx): ", ch, (unsigned long)lpstrDtmfCharSet);

#endif
    if (!SsmApiIsOpen()) return -1L;

    if (!ValidateAppCh(ch)) return -1L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1L;

// return HwGetDTMFStopRecCharSet(pCh->nBId,pCh->nBCh, lpstrDtmfCharSet );// masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ replaced by cxg,02.20,2002 for API-DEBUG
    int nResult = HwGetDTMFStopRecCharSet(pCh->nBId, pCh->nBCh, lpstrDtmfCharSet);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (nResult >= 0) wsprintf(szDbgApi0, "return=%d: CharSet=%s", nResult, lpstrDtmfCharSet);
        else           wsprintf(szDbgApi0, "return=ERROR");

        strcat(szDbgApi, szDbgApi0);

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return nResult;

    //++++END++++ replaced by cxg,02.20,2002 for API-DEBUG
}

//****************************************************************************
//FUNCTION:
// Set remote hangup stop record flag
//PARAMETERS:
// ch:  channel number
// bHangupStopRecFlag: remote hangup stop record flag
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//****************************************************************************
int WINAPI SsmSetHangupStopRecFlag(int ch, BOOL bHangupStopRecFlag)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetHangupStopRecFlag(%d, %d): ", ch, (int)bHangupStopRecFlag);

#endif
    if (!SsmApiIsOpen()) return -1L;

    if (!ValidateAppCh(ch)) return -1L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1L;

    pCh->RecOp.bEnHSRFlag = bHangupStopRecFlag;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//appended by xxb for 恒生,01.09,2002 -----

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@   RxDTMF OPERATION   @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

//RETURN:
// -1:  error occured
// 0:  opeation succeeds
int WINAPI SsmClearRxDtmfBuf(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmClearRxDtmfBuf(%d): ", ch);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRxDtmf(pCh)) return -1;

    ClearRxDtmfBuf(pCh);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}


//add by cy for sc-5976 at 2011-3-15 begin
int WINAPI SsmClearRxMFBuf(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmClearRxMFBuf(%d): ", ch);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];


    if (!QueryOpRxDtmf(pCh)) return -1;

    PRXMF_OP p = &pCh->RxMFOp;
    p->wOut = p->wIn;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}
//add by cy for sc-5976 at 2011-3-15 end


//输入参数：
// bRun： =TRUE： 开启接收DTMF按键字符的功能
//   =FALSE：关闭接收DTMF按键字符的功能
//RETURN:
// -1:  error occured
// 0:  opeation succeeds
int WINAPI SsmEnableRxDtmf(int ch, BOOL bRun)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmEnableRxDtmf(%d, %d): ", ch, (int)bRun);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRxDtmf(pCh)) return -1;

    BOOL bResult = FALSE;

    switch (pCh->nHwChType)
    {
    case SS1_CH:

        switch (pCh->pCallOp->nAutoCallType)//modify "CallOp." to "pCallOp->" by xxb, for new no voice res circuit,2005.07.28
        {
        case SS1_AUTOCALL_DISABLE:
            bResult = TRUE;
            break;
        }

        break;

    case TUP_CH:
    case ISUP_CH://added by ouyang for isup,2003.9.20
        bResult = TRUE;
        break;

    case ISDN_USER_CH:  //add by wangjiang for ISDN 2002.3.5
    case ISDN_NET_CH:  //add by wangjiang for ISDN 2002.3.5
        bResult = TRUE;  //add by wangjiang for ISDN 2002.3.5
        break;

        //+++START+++ added by yxh for 2B+D, 2004.12.29
    case DTRC_CH:
        bResult = TRUE;
        break;
        //+++ END +++ added by yxh for 2B+D, 2004.12.29
	case SIP_CH:
		bResult = TRUE;		//added by sl for SIP, 2008.11.12
		break;
	case MEDIA_CH:
		bResult = TRUE;
		
    default:
        break;
    }

    if (bResult)
    {
        EnterCriticalSection(&csThreadLock);
        EnableRxDtmf(pCh, bRun);
        LeaveCriticalSection(&csThreadLock);

#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return 0;
    }

    wErrorCode = C_ERROR_OP_UNOPENED;

    wsprintf(szSsmErrMsg, "Operation unopen!");
#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return -1;
}


//RETURN:
// -1:  error occured
// 0:  receiving DTMF buffer is empty
// >0:  length of received DTMF chars
//NOTE:
// 1. All chars will not be removed from the loop buffer after reading operation.
// 2. Caller must ensure enough storage space for 'pszDtmf' , default=201;
int WINAPI SsmGetDtmfStr(int ch, LPSTR pszDtmf)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetDtmfStr(%d, 0x%08lx): ", ch, (unsigned long)pszDtmf);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRxDtmf(pCh)) return -1;
	
	if (pszDtmf==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pszDtmf is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
// return (int) GetDtmfStr(pCh, pszDtmf);  // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ replaced by cxg,02.20,2002 for API-DEBUG
    int nResult = (int) GetDtmfStr(pCh, pszDtmf);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetDtmfStr!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetDtmfStr = nResult;

        if (nResult > 0) wsprintf(szDbgApi0, "return=%d: CharSet=%s", nResult, pszDtmf);
        else          wsprintf(szDbgApi0, "return=%d", nResult);

        strcat(szDbgApi, szDbgApi0);

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return nResult;

    //++++END++++ replaced by cxg,02.20,2002 for API-DEBUG
}

//add by cy for sc-5976 at 2011-3-15 begin
//RETURN:
// -1:  error occured
// 0:  receiving DTMF buffer is empty
// >0:  length of received DTMF chars
//NOTE:
// 1. All chars will not be removed from the loop buffer after reading operation.
// 2. Caller must ensure enough storage space for 'pszDtmf' , default=201;
int WINAPI SsmGetMFStr(int ch, LPSTR pszMF)
{
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetMFStr(%d, 0x%08lx): ", ch, (unsigned long)pszMF);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRxDtmf(pCh)) return -1;

	if (pszMF==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pszMF is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
	
    int nResult = (int) GetMFStr(pCh, pszMF);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) 
	{
        pCh->nSsmGetDtmfStr = nResult;

        if (nResult > 0) wsprintf(szDbgApi0, "return=%d: CharSet=%s", nResult, pszMF);
        else          wsprintf(szDbgApi0, "return=%d", nResult);

        strcat(szDbgApi, szDbgApi0);

        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return nResult;
}
//add by cy for sc-5976 at 2011-3-15 end



char* WINAPI SsmGetDtmfStrA(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetDtmfStrA(%d): ", ch);

#endif

    if (SsmApiIsOpen() == FALSE) return NULL;

    if (!ValidateAppCh(ch)) return NULL;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRxDtmf(pCh)) return NULL;

    //++++START++++ replaced by cxg,02.20,2002 for API-DEBUG
    int nResult = (int) GetDtmfStrA(pCh);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg && pCh->nSsmGetDtmfStr != nResult)
    {
        pCh->nSsmGetDtmfStr = nResult;

        if (nResult > 0) wsprintf(szDbgApi0, "return=%d: CharSet=%s", nResult, pCh->RxDtmfOp.pszDtmf);
        else          wsprintf(szDbgApi0, "return=%d", nResult);

        strcat(szDbgApi, szDbgApi0);

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return pCh->RxDtmfOp.pszDtmf;

    //++++END++++ replaced by cxg,02.20,2002 for API-DEBUG
}


//RETURN:
// -1:  error occured
// other: length of received DTMF chars
int WINAPI SsmGetRxDtmfLen(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetRxDtmfLen(%d): ", ch);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRxDtmf(pCh)) return -1;

    int nResult = (int) GetRxDtmfLen(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetRxDtmfLen!=nResult)  //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetRxDtmfLen = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}


//RETURN:
// -1:  error occured
// 0:  receiving DTMF buffer is empty
// 1:  earliest DTMF char received (must be one of "1234567890*#abcd")
//NOTE:
// char will not be removed from the loop buffer after reading operation
int WINAPI SsmGet1stDtmf(int ch, char* pcDtmf)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGet1stDtmf(%d, 0x%08lx): ", ch, (unsigned long)pcDtmf);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRxDtmf(pCh)) return -1;

// if(!Get1stDtmf(pCh, pcDtmf)) return 0; // masked by cxg,02.20,2002 for API-DEBUG
// return 1;        // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ replaced by cxg,02.20,2002 for API-DEBUG
    int nResult;

    if (!Get1stDtmf(pCh, pcDtmf)) nResult = 0; // modified by xxb,2002.3.11
    else                          nResult = 1;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (nResult > 0) wsprintf(szDbgApi0, "return=%d: 1stDtmfChar=%c", nResult, *pcDtmf);
        else          wsprintf(szDbgApi0, "return=%d", nResult);

        strcat(szDbgApi, szDbgApi0);

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return nResult;

    //++++END++++ replaced by cxg,02.20,2002 for API-DEBUG
}


//RETURN:
// -1:  error occured
// 0:  receiving DTMF buffer is empty
// 1:  earliest DTMF char received (must be one of "1234567890*#abcd")
//NOTE:
// Char will be removed from the loop buffer after reading operation
int WINAPI SsmGet1stDtmfClr(int ch, char* pcDtmf)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGet1stDtmfClr(%d, 0x%08lx): ", ch, (unsigned long)pcDtmf);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRxDtmf(pCh)) return -1;

    int nResult = Get1stDtmfClr(pCh, pcDtmf) ? 1 : 0;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGet1stDtmfClr!=nResult)	//modifiedd by cxg, 2002.10.09 //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGet1stDtmfClr = nResult; //appended by cxg, 2002.10.09

        if (nResult > 0) wsprintf(szDbgApi0, "return=%d: 1stDtmfChar=%c", nResult, *pcDtmf);
        else          wsprintf(szDbgApi0, "return=%d", nResult);

        strcat(szDbgApi, szDbgApi0);

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return nResult;
}


//RETURN:
// -1:  error occured
// 0:  receiving DTMF buffer is empty
// 1:  DTMF char newly received (must be one of "1234567890*#abcd")
//NOTE:
// char will not be removed from the loop buffer after reading operation
int WINAPI SsmGetLastDtmf(int ch, char* pcDtmf)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetLastDtmf(%d, 0x%08lx): ", ch, (unsigned long)pcDtmf);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRxDtmf(pCh)) return -1;

// if(!GetLastDtmf(pCh, pcDtmf)) return 0; // masked by cxg,02.20,2002 for API-DEBUG
// return 1;        // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ replaced by cxg,02.20,2002 for API-DEBUG
    int nResult;

    if (!GetLastDtmf(pCh, pcDtmf)) nResult = 0; // modified by xxb,2002.3.11
    else                           nResult = 1;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (nResult > 0) wsprintf(szDbgApi0, "return=%d: LastDtmfChar=%c", nResult, *pcDtmf);
        else          wsprintf(szDbgApi0, "return=%d", nResult);

        strcat(szDbgApi, szDbgApi0);

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return nResult;

    //++++END++++ replaced by cxg,02.20,2002 for API-DEBUG
}


//****************************************************************************
//PARAMETERS:
// ch:   channel number
// wTimeOut: maximum waiting time( second )
// wMaxLen: maximum length to receive
// cEndChar: stopping char identifying the end of receiving operation
// bWithEndChar:
//  =TRUE: cEndChar is included in returned string
//  =FALSE: cEndChar is not included in returned string
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//****************************************************************************
int WINAPI SsmSetWaitDtmf(int ch, WORD wTimeOut, WORD wMaxLen, char cEndChar, BOOL bWithEndChar)
{
    char szEndChar[17];
    // appended by cxg,02.20,2002 for API-DEBUG
	DWORD dwTimeOut;//added by gaoliang for SC-3719 函数SsmSetWaitDtmf等待超时的时间不正确2009/10/22
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetWaitDtmf(%d, %d, %d, %c, %d): ", ch, wTimeOut, wMaxLen, cEndChar, (int)bWithEndChar);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRxDtmf(pCh)) return -1;

    //wTimeOut = wTimeOut * 1000 / Cfg.nSysIntTime; //add by wangjiang 2003.7.24 for 杭州亿利 //added by gaoliang for SC-3719 函数SsmSetWaitDtmf等待超时的时间不正确2009/10/22
	dwTimeOut = wTimeOut*1000/Cfg.nSysIntTime;	//added by gaoliang for SC-3719 函数SsmSetWaitDtmf等待超时的时间不正确2009/10/22
    szEndChar[0] = cEndChar;

    szEndChar[1] = '\0';

    EnterCriticalSection(&csThreadLock);

// if(!SetWaitDtmf(pCh, wTimeOut, wMaxLen, cEndChar, bWithEndChar))//masked by xxb, for 多个接收结束字符,2004.10.20
    if (!SetWaitDtmf(pCh, dwTimeOut, wMaxLen, szEndChar, bWithEndChar))//added by xxb, for 多个接收结束字符,2004.10.20
    {
        LeaveCriticalSection(&csThreadLock);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    LeaveCriticalSection(&csThreadLock);

#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//add by wangjiang 2003.7.24 for 杭州亿利----begin
//****************************************************************************
//PARAMETERS:
// ch:   channel number
// wTimeOut: maximum waiting time( milisecond )
// wMaxLen: maximum length to receive
// cEndChar: stopping char identifying the end of receiving operation
// bWithEndChar:
//  =TRUE: cEndChar is included in returned string
//  =FALSE: cEndChar is not included in returned string
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//****************************************************************************
int WINAPI SsmSetWaitDtmfEx(int ch, WORD wTimeOut, WORD wMaxLen, char cEndChar, BOOL bWithEndChar)
{
    char szEndChar[17];
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetWaitDtmfEx(%d, %d, %d, %c, %d): ", ch, wTimeOut, wMaxLen, cEndChar, (int)bWithEndChar);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRxDtmf(pCh)) return -1;

    wTimeOut /= Cfg.nSysIntTime; //add by wangjiang 2003.7.24 for 杭州亿利

    szEndChar[0] = cEndChar;

    szEndChar[1] = '\0';

    EnterCriticalSection(&csThreadLock);

// if(!SetWaitDtmf(pCh, wTimeOut, wMaxLen, cEndChar, bWithEndChar))//masked by xxb, for 多个接收结束字符,2004.10.20
    if (!SetWaitDtmf(pCh, (DWORD)wTimeOut, wMaxLen, szEndChar, bWithEndChar))//added by xxb, for 多个接收结束字符,2004.10.20
    {
        LeaveCriticalSection(&csThreadLock);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    LeaveCriticalSection(&csThreadLock);

#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}


//功能：取消通道当前正在进行的WaitDtmf的任务。
//参数：ch: 通道号。
//返回值：-1：失败。0：成功。
int WINAPI SsmCancelWaitDtmf(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmCancelWaitDtmf(%d): ", ch);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRxDtmf(pCh)) return -1;


    EnterCriticalSection(&csThreadLock);

    CancelWaitDtmf(pCh);

    LeaveCriticalSection(&csThreadLock);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//add by wangjiang 2003.7.24 for 杭州亿利----end


//****************************************************************************
//PARAMETERS:
// ch:   channel number
// pszDtmf: string pointer to store received DTMF chars.
//RETURN:
// -1: error occured
// 0=WAITDTMF_CHECKING: specified operation doesn't complete
// 1=WAITDTMF_TIMEOUT:  operation finished because time out occured
// 2=WAITDTMF_ENDCHAR  operation finished because end-char is received
// 3=WAITDTMF_MAXLEN  operation finished because maximum length reached
//NOTE:
// The caller must supply enough storage space(>=51 bytes) for pszDtmf.
//****************************************************************************
int WINAPI SsmChkWaitDtmf(int ch, LPSTR pszDtmf)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmChkWaitDtmf(%d, 0x%08lx): ", ch, (unsigned long)pszDtmf);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRxDtmf(pCh)) return -1;

	if (pszDtmf==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pszDtmf is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
// return (int) ChkWaitDtmf(pCh, pszDtmf); // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ replaced by cxg,02.20,2002 for API-DEBUG
    int nResult = (int) ChkWaitDtmf(pCh, pszDtmf);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmChkWaitDtmf!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmChkWaitDtmf = nResult;
        wsprintf(szDbgApi0, "return=%d: DtmfString=%s", nResult, pszDtmf);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return nResult;

    //++++END++++ replaced by cxg,02.20,2002 for API-DEBUG
}

//appended by xxb for 恒生,01.09,2002 +++++

//****************************************************************************
//PARAMETERS:
// ch:   channel number
// OnRcvDtmf: user specified function pointer to handle on receive dtmf.
//  pV:   user specified paramter.
//RETURN:
// -1: error occured
// 0: specified operation success.
//****************************************************************************
int WINAPI SsmSetRxDtmfHandler(int ch, RXDTMFHANDLER OnRcvDtmf, PVOID pV)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetRxDtmfHandler(%d, 0x%08lx, 0x%08lx): ", ch, (unsigned long)OnRcvDtmf, (unsigned long)pV);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRxDtmf(pCh)) return -1;

    pCh->RxDtmfOp.pfOnRcvDtmf = OnRcvDtmf;

    pCh->RxDtmfOp.pvUserp = pV;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//appended by xxb for 恒生,01.09,2002 -----









//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@ TXDTMF OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

//RETURN:
// -1: error occured
// 0: TxFlash operation not supported on specified channel
// 1: TxFlash operation is supported on specified channel
int WINAPI SsmQueryTxDtmf(int ch, LPSTR pszDtmf)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmQueryTxDtmf(%d, 0x%08lx): ", ch, (unsigned long)pszDtmf);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!pCh->bEnHwOpTxDtmf)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowINT(ch, 0);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return 0;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowINT(ch, 1);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 1;

    //++++END++++ replaced by cxg,02.20,2002 for API-DEBUG
}

//RETURN:
// -1: error occured
// 0: TxFlash operation not supported on specified channel
// 1: TxFlash operation is supported on specified channel
int WINAPI SsmQueryTxFlash(int ch, LPSTR pszDtmf)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmQueryTxFlash(%d, 0x%08lx): ", ch, (unsigned long)pszDtmf);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!pCh->TxDtmfOp.bEnHwOpTxFlash)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowINT(ch, 0);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return 0;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowINT(ch, 1);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 1;

    //++++END++++ replaced by cxg,02.20,2002 for API-DEBUG
}

int WINAPI SsmGetTxDtmfPara(int ch, PWORD pwOnTime, PWORD pwOffTime)
{
	/*add by qiwg 不支持 信令发送和RFC2833方式发送DTMF 20081202*/
	int					nDtmfSendType = -1;
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmQueryTxDtmf(%d, 0x%08lx, 0x%08lx): ", ch, (unsigned long)pwOnTime, (unsigned long)pwOffTime);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpTxDtmf(pCh)) return -1;
	if((SIP_CH == pCh->nHwChType) || (MEDIA_CH == pCh->nHwChType))
	{
		/*add by qiwg 不支持 信令发送和RFC2833方式发送DTMF 20081202*/
		nDtmfSendType = Cfg.SipCfg.IpCfg[pAppCh[ch].nBId].nSendDTMFType;
		if(nDtmfSendType == 0 || nDtmfSendType == 1)
		{
			wErrorCode = C_ERROR_DTMF_NOT_SUPPORT;
			wsprintf(szSsmErrMsg,"Error Can not support these DTMF Send!");
#ifdef SHP_A3_TRACE 
			if(Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
#endif		
			return -1;
		}
	}

    GetTxDtmfPara(pCh, pwOnTime, pwOffTime);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}


int WINAPI SsmSetTxDtmfPara(int ch, WORD wOnTime, WORD wOffTime)
{
	/*add by qiwg 不支持 信令发送和RFC2833方式发送DTMF 20081208*/
	int					nDtmfSendType = -1;
	/*add end*/
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetTxDtmfPara(%d, %d, %d): ", ch, wOnTime, wOffTime);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpTxDtmf(pCh)) return -1;
	if((SIP_CH == pCh->nHwChType) || (MEDIA_CH == pCh->nHwChType))
	{
		/*add by qiwg 不支持 信令发送和RFC2833方式发送DTMF 20081208*/
		nDtmfSendType = Cfg.SipCfg.IpCfg[pAppCh[ch].nBId].nSendDTMFType;
		if(nDtmfSendType == 0 || nDtmfSendType == 1)
		{
			wErrorCode = C_ERROR_DTMF_NOT_SUPPORT;
			wsprintf(szSsmErrMsg,"Error Can not support these DTMF Send!");
#ifdef SHP_A3_TRACE 
			if(Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
#endif		
			return -1;
		}
		
	}

    if (wOnTime < 40 || wOffTime < 40)
    {
        wsprintf(szSsmErrMsg, "Error parameter. wOnTime and wOffTime must be >=40ms!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }
	//+++begin+++ added by gaoliang for SC-1946, 2009.05.05
    if (!SetTxDtmfPara(pCh, wOnTime, wOffTime))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

int WINAPI SsmTxInfo(int ch, int cor_enable)
{
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmTxInfo(%d, %d): ", ch, cor_enable);

#endif

    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;  

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
    switch (pCh->nHwChType)
    {
        case SIP_CH:
            if (!SipIcSendInfo(pCh, cor_enable)) return -1;
            break;
    }
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}
//*******************************************************************************
//RETURN:
// -1: error occured
// 0: operation succeeds
//*******************************************************************************
int WINAPI SsmTxDtmf(int ch, LPCSTR pszDtmf, int nSpecifyDtmfType)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmTxDtmf(%d, %s): ", ch, pszDtmf);

#endif

    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

#if defined(S905X_LINUX)
	int	nBid = -1;
	int	nBCh = -1;
	int i = 0;

	nBid = GetBoardId(ch);
	nBCh = GetBChId(ch);

	PCH_INFO pCh = &Board[nBid].pCh[nBCh];
	int nLen = lstrlen(pszDtmf);
	 
	CbSipLogEx(INFO1, "SsmTxDtmf: nBCh %d Len=%d,pszDtmf=%s,nSpecifyDtmfType=%d", nBCh, nLen, pszDtmf, nSpecifyDtmfType);
	//printf("SsmTxDtmf: ch %d nBid %d nBCh %d nAppCh %d nBindCh %d pCh->nHwChType %d Len=%d,pszDtmf=%s\n", 
	//	ch, nBid, nBCh, pCh->nAppCh, pCh->nBindCh, pCh->nHwChType, nLen, pszDtmf);

	if (!ValidateTxDtmfString(pCh, pszDtmf, nLen)) 
		return -1;

	if (pCh->nHwChType == SIP_CH)
	{
		if (!SipIcSendDtmf(pCh, pszDtmf, nLen, nSpecifyDtmfType))
			return -1;
	}
	else
	{
        WriteTxDtmfBuf(pCh, pszDtmf);
	}

	return 0;

#else
	
    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpTxDtmf(pCh)) return -1;

    if (pCh->nFunctionSwitch)
    {
        if (!QueryOpFunSelector(pCh, SW_TX_DTMF)) return -1;
    }

    int nLen = lstrlen(pszDtmf);
    if (nLen == 0 || nLen > GetFreeTxDtmfBufSpace(pCh))
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Error length of DTMF string!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    switch (pCh->nHwChType)
    {
        //+++START+++ added by wza for voip-group-h323,2006.10.13
    case H323_CH:

        if (!H323_SendDtmf(pCh, pszDtmf)) return -1;

        break;

        //+++ END +++ added by wza for voip-group-h323,2006.10.13
        //++START++ added by sniffxu for SHN Card and update by zyq 2007.10.15
    case SIP_CH:
        if (!SipIcSendDtmf(pCh, pszDtmf, nLen, nSpecifyDtmfType)) return -1;

        break;
	case MEDIA_CH:
		if (!SipIcSendDtmfForMedia(pCh, pszDtmf, nLen)) return -1;
		break;

        //++ END ++ added by sniffxu for SHN Card and update by zyq 2007.10.15
    case SS1_CH:
        if (!SS1TxDtmf(pCh, pszDtmf, nLen))  return -1;

        break;

    case TUP_CH:
    case ISUP_CH://added by ouyang for isup,2003.9.20
        if (!TupTxDtmf(pCh, pszDtmf, nLen)) return -1;

        break;

        //add by wangjiang for ISDN 2002.3.25----begin
    case ISDN_USER_CH:
    case ISDN_NET_CH:
        ISDNTxDtmf(pCh, pszDtmf, nLen);

        break;

        //add by wangjiang for ISDN 2002.3.25----begin

    case EM_CH: //added by LCL for support CAS, 2006.01.05。 不加break
    case ANALOG_CH:
    default:
        if (!ValidateTxDtmfString(pCh, pszDtmf, nLen)) return -1;

        WriteTxDtmfBuf(pCh, pszDtmf);

        break;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
#endif
}


//*******************************************************************************
//RETURN:
// -1: error occured
// 0: operation succeeds
//*******************************************************************************
int WINAPI SsmStopTxDtmf(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStopTxDtmf(%d): ", ch);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpTxDtmf(pCh)) return -1;

    EnterCriticalSection(&csThreadLock);

    //TxDtmfHandler(pCh, E_APP_STOPTXDTMF);
    //+++START+++ added by wza for voip-group-h323,2007.11.01
    switch (pCh->nHwChType)
    {
    case SIP_CH:
        SipIcStopSendDtmf(pCh);
        break;
	case MEDIA_CH:
        SipIcStopSendDtmf(pCh);
        break;
    case H323_CH:
        H323_StopSendDtmf(pCh);
        break;
    default:
        break;
    }

    TxDtmfHandler(pCh, E_APP_STOPTXDTMF);

    //+++ END +++ added by wza for voip-group-h323,2007.11.01
    LeaveCriticalSection(&csThreadLock);

#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//*******************************************************************************
//RETURN:
// -1: error occured
// 0: end of sending DTMF string
// 1: sending DTMF string operation has not been finished
//*******************************************************************************
int WINAPI SsmChkTxDtmf(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmChkTxDtmf(%d): ", ch);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpTxDtmf(pCh)) return -1;

    int nResult = ChkTxDtmf(pCh) ? 0 : 1;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmChkTxDtmf!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmChkTxDtmf = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

//*******************************************************************************
//PARAMETERS:
// time: time length of transmitting flash in ms
//RETURN:
// -1: error occured
// 0: operation succeeds
//*******************************************************************************
int WINAPI SsmTxFlash(int ch, WORD time)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmTxFlash(%d, %d): ", ch, time);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpTxFlash(pCh)) return -1;

    if (time < 32 || time > 1000)
    {
        wsprintf(szSsmErrMsg, "Error parameter. Flash time must be >=32ms and <=1000ms!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    //begin modify by lgr for sc-533 support lineside flash
		if (GetChState(pCh)!=S_CALL_STANDBY)   ///liyun
		{	
			if(pCh->nHwChType == SS1_CH)
				Ss1Flash(pCh,time);
			else
				TxFlash(pCh, time);
		}
		else
		{    
			wsprintf(szSsmErrMsg,"Channel is idle ");
#ifdef SHP_A3_TRACE 
			if(Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
#endif
			return -1;
		}
    //end modify by lgr for sc-533 support lineside flash
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//+++start+++ added by lgj for add SsmTxFlashEx, 2007.06.25
int WINAPI SsmTxFlashEx(int ch, WORD time, int nChState, BOOL bIgnoreDlTn)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmTxFlashEx(%d, %d, %d, %d): ", ch, time,nChState,bIgnoreDlTn);//modified by gaoliang for sc-2957日志名字错误
#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpTxFlash(pCh)) return -1;

    if (time < 32 || time > 1000)
    {
        wsprintf(szSsmErrMsg, "Error parameter. Flash time must be >=32ms and <=1000ms!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }

	if (GetChState(pCh)!=S_CALL_STANDBY)   ///liyun
	{
		if(nChState != S_CALL_PICKUPED && nChState != S_CALL_TALKING)
		{
			wsprintf(szSsmErrMsg,"Error parameter. nChState is unavailable");
			return -1;
		}
		pCh->bIgnoreDlTn = bIgnoreDlTn;
		TxFlash(pCh, time);
		
		EnterCriticalSection(&csThreadLock);
		
		ChannelToNextStep(pCh, nChState);
		
		LeaveCriticalSection(&csThreadLock);
	}
	else
	{    
		wsprintf(szSsmErrMsg,"Channel is idle ");
#ifdef SHP_A3_TRACE 
		if(Cfg.bApiDbg) DVApiShowError(ch);
#endif
		return -1;
	}

#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//+++ end +++ added by lgj for add SsmTxFlashEx, 2007.06.25

//RETURN:
// -1:  error occured
// 0:  end of sending a flash
// 1:  sending
int WINAPI SsmChkTxFlash(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmChkTxFlash(%d): ", ch);

#endif

    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpTxFlash(pCh)) return -1;

    int nResult = ChkTxDtmf(pCh) ? 0 : 1;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmChkTxFlash!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmChkTxFlash = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

//++++START++++ appended by LM for 上海刘锦宏,2001.11.02

//RETURN:
// -1: error occured
// 0: operation succeeds
int WINAPI SsmSetTxFlashCharTime(int ch, WORD time)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetTxFlashCharTime(%d, %d): ", ch, time);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpTxFlash(pCh)) return -1;

    pCh->TxDtmfOp.wTxFlashCharTime = time;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

int WINAPI SsmGetTxFlashCharTime(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetTxFlashCharTime(%d): ", ch);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpTxFlash(pCh)) return -1;

    int nResult = (int)(pCh->TxDtmfOp.wTxFlashCharTime);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return nResult;
}

//++++END++++ appended by LM for 上海刘锦宏,2001.11.02






//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@ SEND TONE OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

//RETURN:
// -1: error occured.
// 0: sending tone operation is not supported by specified channel
// 1: sending tone operation is supported by specified channel
int WINAPI SsmQueryOpSendTone(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmQueryOpSendTone(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    int nResult = (int) pCh->bEnOpTxTone;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmQueryOpSendTone!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmQueryOpSendTone = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;

}

//PARAMETERS:
// nToneType:
//  0: DIAL_TONE
//  1: BUSY_TONE
//  2: RINGECHO_TONE
//  3: HANGUP_TONE
//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmSendTone(int ch, int nToneType)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSendTone(%d, %d): ", ch, nToneType);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpSendTone(pCh)) return -1;

    if (pCh->nFunctionSwitch)
    {
        if (!QueryOpFunSelector(pCh, SW_TX_TONE)) return -1;
    }


    if (!StartGenerateTone(pCh, nToneType, 0L, 0L, TRUE))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//appended by cxg for 南京通信设备厂,2002.04.12 ++++START++++
//输入参数：
// dwOnTime： 信号音高电平持续时间，单位为毫秒
// dwOffTime： 信号音低电平持续时间，单位为毫秒
//功能描述：
// 本函数在指定通道上启动发送指定占空比的信号音。信号音的频率可以
// 通过函数SsmSetTxTonePara设置
int WINAPI SsmSendToneEx(int ch, DWORD dwOnTime, DWORD dwOffTime)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSendToneEx(%d, %ld, %ld): ", ch, dwOnTime, dwOffTime);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpSendTone(pCh)) return -1;

    if (pCh->nFunctionSwitch)
    {
        if (!QueryOpFunSelector(pCh, SW_TX_TONE)) return -1;
    }

    if (!StartGenerateTone(pCh, USERDEFINED_TONE, dwOnTime, dwOffTime, TRUE))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//appended by cxg for 南京通信设备厂,2002.04.12 ++++START++++


//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmStopSendTone(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStopSendTone(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpSendTone(pCh)) return -1;

    if (!StopGenerateTone(pCh, TRUE))
    {
        wsprintf(szSsmErrMsg, "Specified channel is not sending tone!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//---start--- appended by cxg,2001.07.19

//*************************************************************************
//函数名称：int WINAPI SsmSetTxTonePara(int ch, int nFreq1, int nVolume1, int nFreq2, int nVolume2)
//输入参数： nFreq1：  频率1，单位Hz，取值范围：0Hz~3400Hz，缺省值为450Hz。
//    nVolume1： 频率1的音量，取值范围：-7~+6，-7表示不使用该频率，缺省值为0。
//    nFreq2： 频率2，单位Hz，取值范围：0Hz~3400Hz，缺省值为0（不使用本频率）。
//    nVolume2： 频率2的音量，取值范围：-7~+6，-7表示不使用该频率，缺省值为-7（不使用频率2）。
//功能描述： 设置本通道发送信号音时的频率和音量。
//操作查询： HW_QUERY_OpSetTxTonePara（27）
//*************************************************************************
int WINAPI SsmSetTxTonePara(int ch, int nFreq1, int nVolume1, int nFreq2, int nVolume2)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetTxTonePara(%d, %d, %d, %d, %d): ", ch, nFreq1, nVolume1, nFreq2, nVolume2);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpSendTone(pCh)) return -1;

    EnterCriticalSection(&csThreadLock);

    if (!SetTxTonePara(pCh, nFreq1, nVolume1, nFreq2, nVolume2))
    {
        LeaveCriticalSection(&csThreadLock);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    LeaveCriticalSection(&csThreadLock);

#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//*************************************************************************
//函数名称：int WINAPI SsmGetTxTonePara(int ch, int* pnFreq1, int* pnVolume1, int* pnFreq2, int* pnVolume2)
//输入参数： pnFreq1： 返回频率1值，单位Hz。
//pnVolume1： 返回频率1的音量，取值范围：-7~+6，-7表示不使用该频率。
//pnFreq2： 返回频率2值，单位Hz。
//pnVolume2： 返回频率2的音量，取值范围：-7~+6，-7表示不使用该频率。
//功能描述： 取得本通道发送信号音时的频率和音量。
//操作查询： HW_QUERY_OpSetTxTonePara（27）
//*************************************************************************
int WINAPI SsmGetTxTonePara(int ch, int* pnFreq1, int* pnVolume1, int* pnFreq2, int* pnVolume2)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetTxTonePara(%d, 0x%08lx, 0x%08lx, 0x%08lx,0x%08lx): ", ch, (unsigned long)pnFreq1, (unsigned long)pnVolume1, (unsigned long)pnFreq2, (unsigned long)pnVolume2);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpSendTone(pCh)) return -1;

    GetTxTonePara(pCh, pnFreq1, pnVolume1, pnFreq2, pnVolume2);

    //++++START++++ replaced by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return=OK:  F1=%dHz,Volume1=%d, F2=%dHz,Volume2=%d",
                 *pnFreq1, *pnVolume1, *pnFreq2, *pnVolume2);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    //++++END++++ replaced by cxg,02.20,2002 for API-DEBUG
    return 0;
}

//---end--- appended by cxg,2001.07.19

//+++START+++ added by yxh for ChkSendTone, 2005.06.08
//*************************************************************************
//函数名称：int WINAPI SsmChkSendTone(int ch, int* pnToneType)
//输入参数： pnToneType： 当正在发送信号音时，返回发送的信号音类型
//功能描述： 取得本通道是否正在发送信号音，并取得发送的信号音类型
//操作查询： HW_QUERY_OpSetTxTonePara（27）
//*************************************************************************
int WINAPI SsmChkSendTone(int ch, int* pnToneType)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmChkSendTone(%d, 0x%08lx): ", ch, (unsigned long)pnToneType);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpSendTone(pCh)) return -1;

    *pnToneType = pCh->nSendingToneType;

    int nResult;

    if (pCh->nSendingToneType == NULL_TONE)
    {
        nResult =  0;
    }
    else
    {
        nResult =  1;
    }

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmChkSendTone != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmChkSendTone = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

//+++ END +++ added by yxh for ChkSendTone, 2005.06.08


//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@ TONE ANALYZE OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

//++++START++++ appended by cxg,02.20,2002 for API-DEBUG
//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmQueryOpToneAnalyze(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmQueryOpToneAnalyze(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    int nResult = (int) pCh->bEnOpTA;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmQueryOpToneAnalyze!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmQueryOpToneAnalyze = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}



//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmClearToneAnalyzeResult(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmClearToneAnalyzeResult(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    ClearToneAnalyzeResult(pCh);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmStartToneAnalyze(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStartToneAnalyze(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    StartToneAnalyze(pCh, NULL);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmCloseToneAnalyze(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmCloseToneAnalyze(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    CloseToneAnalyze(pCh, NULL);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}


//RETURN:
// -1:  error occured.
// >=0: Overall evergy on line
LONG WINAPI SsmGetOverallEnergy(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetOverallEnergy(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

// return (LONG) GetOverallEnergy(pCh);   // masked by cxg,02.20,2002 for API-DEBUG
//++++START++++ replaced by cxg,02.20,2002 for API-DEBUG
    LONG lResult = (LONG) GetOverallEnergy(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->lSsmGetOverallEnergy!=lResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->lSsmGetOverallEnergy = lResult;
        DVApiShowDWORD(ch, (DWORD)lResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return lResult;

//++++END++++ replaced by cxg,02.20,2002 for API-DEBUG
}

//*************************************************************************
//RETURN:
// -1: error occured.
// 0 = CHKTONE_NO_RESULT:  no result yet
// 1 = CHKTONE_DIALTONE:  dial tone found
// 2 = CHKTONE_BUSYTONE:  busy tone found
// 3 = CHKTONE_ECHOTONE:  ring-echo tone found
// 4 = CHKTONE_ECHO_NOVOICE: no-voice found after ring-echo detected
// 5 = CHKTONE_NOVOICE:  no-voice found
// 6 = CHKTONE_VOICE:   voice found
// 7 = CHKTONE_VOICEF1:  voice of F1 found
// 8 = CHKTONE_VOICEF2:  voice of F2 found
//*************************************************************************
int WINAPI SsmGetToneAnalyzeResult(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetToneAnalyzeResult(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    int nResult = GetToneAnalyzeResult(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetToneAnalyzeResult!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
	{
        pCh->nSsmGetToneAnalyzeResult = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}



//*************************************************************************
//PARAMETERS:
// nSelFx: select which Voice frequence to detect
// =1:  select VocF1
// =2:  select VocF2
// bClear: declare whether clear the flag or not after reading the flag
// =TRUE: clear the flag after  reading it
// =FALSE: do not clear the flag after  reading it
//RETURN:
// -1: error occured.
//  0: VocFx not found
//  1: VocFx found
//*************************************************************************
int WINAPI SsmGetVocFxFlag(int ch, int nSelFx, BOOL bClear)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetVocFxFlag(%d, %d, %d): ", ch, nSelFx, (int)bClear);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    int nResult = (int) GetVocFxFlag(pCh, nSelFx, bClear);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (nSelFx == 1 && pCh->nSsmGetVocFxFlag_F1 != nResult)
        {
            pCh->nSsmGetVocFxFlag_F1 = nResult;
            DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
        }
        else if (nSelFx == 2 && pCh->nSsmGetVocFxFlag_F2 != nResult)
        {
            pCh->nSsmGetVocFxFlag_F2 = nResult;
            DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
        }
    }

#endif
    return nResult;
}


//*************************************************************************
//RETURN:
// -1: error occured.
// >0: count-length of busy tone
//*************************************************************************
int WINAPI SsmGetBusyToneLen(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetBusyToneLen(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    int nResult = (int) GetBusyToneLen(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetBusyToneLen!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetBusyToneLen = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

//*************************************************************************
//RETURN:
// WORD value
// Bit 15 (Tone Field)      : 0/1 for Tone on/off
// Bit 14 (?)               : (以后备用)
// Bit 13-0 (Duration)      : value in ms.
//*************************************************************************
WORD WINAPI SsmGetToneValue(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetToneValue(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return 0xFFFF;

    if (!ValidateAppCh(ch)) return 0xFFFF;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return 0xFFFF;

    WORD wResult = pCh->ToneChkOp.wToneValue;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->wSsmGetToneValue!=wResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->wSsmGetToneValue = wResult;
        DVApiShowINT(ch, wResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return wResult;
}

//*************************************************************************
//RETURN:
// -1: error occured.
//  0: operation successed.
//*************************************************************************
int  WINAPI SsmSetToneValue(int ch, WORD value)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetToneValue(%d,%u): ", ch, value);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    pCh->ToneChkOp.wToneValue = value;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//++++START++++ appended by CXG for 放宽背靠背忙音检测条件,2001.11.22
int WINAPI SsmGetBusyToneEx(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetBusyToneEx(%d): ", ch);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    int nResult = (int)(pCh->ToneChkOp.bIsExBusyTone);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetBusyToneEx!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetBusyToneEx = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

//++++END++++ appended by LM for 放宽背靠背忙音检测条件,2001.11.22


//*************************************************************************
//RETURN:
// -1: error occured.
// >0: count of busy tone
//*************************************************************************
int WINAPI SsmGetBusyToneCount(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetBusyToneCount(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    int nResult = (int) GetBusyToneCount(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetBusyToneCount!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetBusyToneCount = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

//*************************************************************************
//RETURN:
// -1:  error occured.
// >=0: time of ring echo tone lasts. (in seconds)
//*************************************************************************
int WINAPI SsmGetRingEchoToneTime(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetRingEchoToneTime(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    int nResult = (int) GetRingEchoToneTime(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetRingEchoToneTime!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetRingEchoToneTime = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}


//FUNCTION:
// Set tone signal parameters received on line to determine whether signal on line
// is tone signal or not
//PARAMETERS:
// wToneFreq1,wToneBW1: Frequence and belt width of tone F1, scale is 300Hz..3400Hz
//       and 40Hz..120Hz, default is 450Hz and 80Hz. These two parameters
//       can be specified in config file.
// wToneFreq2,wToneBW2: Frequence and belt width of tone F2, scale is 300Hz..3400Hz
//       and 40Hz..120Hz, default is 0Hz and 0Hz. These two parameters
//       can be specified in config file.
// dwIsToneRatio:   Ratio of in-belt energy sum of F1 and F2 to overall energy to
//       determine whether tone signal specified by (wToneFreq1,wToneBW1)
//       and (wToneFreq2,wToneBW2) appears or not.
//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmSetTonePara(int ch, WORD wToneFreq1, WORD wToneBW1, WORD wToneFreq2, WORD wToneBW2, DWORD dwIsToneRatio)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetTonePara(%d, %d, %d, %d, %d, %ld): ", ch, wToneFreq1, wToneBW1, wToneFreq2, wToneBW2, dwIsToneRatio);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    if (!SetTonePara(pCh, wToneFreq1, wToneBW1, wToneFreq2, wToneBW2, dwIsToneRatio))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

int WINAPI SsmGetTonePara(int ch, PWORD pwToneFreq1, PWORD pwToneBW1, PWORD pwToneFreq2, PWORD pwToneBW2, PDWORD pdwIsToneRatio)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetTonePara(%d, 0x%08lx, 0x%08lx, 0x%08lx, 0x%08lx, 0x%08lxd): ", ch, (unsigned long)pwToneFreq1, (unsigned long)pwToneBW1, (unsigned long)pwToneFreq2, (unsigned long)pwToneBW2, (unsigned long)pdwIsToneRatio);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    GetTonePara(pCh, pwToneFreq1, pwToneBW1, pwToneFreq2, pwToneBW2, pdwIsToneRatio);

    //++++START++++ replaced by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return=OK:  F1=%dHz,%dHz F2=%dHz,%dHz IsToneRatio=%ld",
                 *pwToneFreq1, *pwToneBW1, *pwToneFreq2, *pwToneBW2, *pdwIsToneRatio);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    //++++END++++ replaced by cxg,02.20,2002 for API-DEBUG
    return 0;
}

//FUNCTION:
// Set time length determining whether dial tone appears or not
//PARAMETERS:
// wIsDialToneDtrTime: Time length to set. Scale is >=1200ms, default is 1500ms,
//      which can be specified in config file.
//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmSetIsDialToneDtrTime(int ch, WORD wIsDialToneDtrTime)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetIsDialToneDtrTime(%d, %d): ", ch, wIsDialToneDtrTime);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    if (!SetIsDialToneDtrTime(pCh, wIsDialToneDtrTime))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

int WINAPI SsmGetIsDialToneDtrTime(int ch, PWORD pwIsDialToneDtrTime)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetIsDialToneDtrTime(%d, 0x%08lx): ", ch, (unsigned long)pwIsDialToneDtrTime);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    GetIsDialToneDtrTime(pCh, pwIsDialToneDtrTime);

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return=OK:  IsDialToneDtrmTime=%hdms", *pwIsDialToneDtrTime);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}

//FUNCTION:
// Set time length determining whether dial tone appears or not
//PARAMETERS:
// wIsDialToneDtrTime: Time length to set. Scale is >=1200ms, default is 1500ms,
//      which can be specified in config file.
//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmSet2ndIsDialToneDtrTime(int ch, WORD wIsDialToneDtrTime)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSet2ndIsDialToneDtrTime(%d, %d): ", ch, wIsDialToneDtrTime);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    if (!Set2ndIsDialToneDtrTime(pCh, wIsDialToneDtrTime))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

int WINAPI SsmGet2ndIsDialToneDtrTime(int ch, PWORD pwIsDialToneDtrTime)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGet2ndIsDialToneDtrTime(%d, 0x%08lx): ", ch, (unsigned long)pwIsDialToneDtrTime);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    Get2ndIsDialToneDtrTime(pCh, pwIsDialToneDtrTime);

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return=OK:  IsDialToneDtrmTime=%dms", *pwIsDialToneDtrTime);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}


//FUNCTION:
// Set period of busy tone.
//PARAMETERS:
// wBusyTonePeriod: Period of busy tone to set. Scale is 200ms..2000ms, default
//      is 700ms(350ms/ON,350ms/OFF), which can be specified in config file
//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmSetBusyTonePeriod(int ch, WORD wBusyTonePeriod)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetBusyTonePeriod(%d, %d): ", ch, wBusyTonePeriod);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    if (!SetBusyTonePeriod(pCh, wBusyTonePeriod))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

int WINAPI SsmGetBusyTonePeriod(int ch, PWORD pwBusyTonePeriod)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetBusyTonePeriod(%d, 0x%08lx): ", ch, (unsigned long)pwBusyTonePeriod);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    GetBusyTonePeriod(pCh, pwBusyTonePeriod);

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return=OK:  BusyTonePeriod=%dms", *pwBusyTonePeriod);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}

//FUNCTION:
// Set count determining whether busy tone appears or not.
//PARAMETERS:
// wIsBusyToneDtrCnt: Count to set. Scale is 1 to 10, default is 2, which
//      can be specified in config file
//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmSetIsBusyToneDtrCnt(int ch, WORD wIsBusyToneDtrCnt)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetIsBusyToneDtrCnt(%d, %d): ", ch, wIsBusyToneDtrCnt);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    if (!SetIsBusyToneDtrCnt(pCh, wIsBusyToneDtrCnt))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}


//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmGetIsBusyToneDtrCnt(int ch, PWORD pwIsBusyToneDtrCnt)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetIsBusyToneDtrCnt(%d, 0x%08lx): ", ch, (unsigned long)pwIsBusyToneDtrCnt);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    GetIsBusyToneDtrCnt(pCh, pwIsBusyToneDtrCnt);

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return=OK:  IsBusyToneDtrmCnt=%d", *pwIsBusyToneDtrCnt);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}


//FUNCTION:
// Set count determining whether busy tone appears or not.
//PARAMETERS:
// wIsBusyToneDtrCnt: Count to set. Scale is 1 to 10, default is 2, which
//      can be specified in config file
//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmSet2ndIsBusyToneDtrCnt(int ch, WORD wIsBusyToneDtrCnt)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSet2ndIsBusyToneDtrCnt(%d, %d): ", ch, wIsBusyToneDtrCnt);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    if (!Set2ndIsBusyToneDtrCnt(pCh, wIsBusyToneDtrCnt))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}


//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmGet2ndIsBusyToneDtrCnt(int ch, PWORD pwIsBusyToneDtrCnt)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGet2ndIsBusyToneDtrCnt(%d, 0x%08lx): ", ch, (unsigned long)pwIsBusyToneDtrCnt);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    Get2ndIsBusyToneDtrCnt(pCh, pwIsBusyToneDtrCnt);

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return=OK:  IsBusyToneDtrCnt=%d", *pwIsBusyToneDtrCnt);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}



//FUNCTION:
// Set parameters of echo-ring tone. These parameters can also be specified in config file.
//PARAMETERS:
// wRingEchoOnTime: Time length when the ehcoo-ring tone is on. Scale is 500ms to 1500ms,
//      default is 1000ms.
// wRingEchoOnTime: Time length when the ehcoo-ring tone is off. Scale is 1500ms to 6000ms,
//      default is 1000ms.
//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmSetRingEchoTonePara(int ch, WORD wRingEchoOnTime, WORD wRingEchoOffTime)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetRingEchoTonePara(%d, %d, %d): ", ch, wRingEchoOnTime, wRingEchoOffTime);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    if (!SetRingEchoTonePara(pCh, wRingEchoOnTime, wRingEchoOffTime))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmGetRingEchoTonePara(int ch, PWORD pwRingEchoOnTime, PWORD pwRingEchoOffTime)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetRingEchoTonePara(%d, 0x%08lx, 0x%08lx): ", ch, (unsigned long)pwRingEchoOnTime, (unsigned long)pwRingEchoOffTime);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    if(!GetRingEchoTonePara(pCh, pwRingEchoOnTime, pwRingEchoOffTime))
	{
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return=ERROR: It can't use SsmGetRingEchoTonePara when ToneDetectorMode=1");
        strcat(szDbgApi, szDbgApi0);
        OutputDbgviewMsg(ch, szDbgApi);
    }
#endif
	return -1;
	}

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return=OK:  RingEchoOnTime=%dms, RingEchoOffTime=%dms", *pwRingEchoOnTime, *pwRingEchoOffTime);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}

//FUNCTION:
// Set parameters of echo-ring tone. These parameters can also be specified in config file.
//PARAMETERS:
// wRingEchoOnTime: Time length when the ehcoo-ring tone is on. Scale is 500ms to 1500ms,
//      default is 1000ms.
// wRingEchoOnTime: Time length when the ehcoo-ring tone is off. Scale is 1500ms to 6000ms,
//      default is 1000ms.
//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmSet2ndRingEchoTonePara(int ch, WORD wRingEchoOnTime, WORD wRingEchoOffTime)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSet2ndRingEchoTonePara(%d, %hd, %hd): ", ch, wRingEchoOnTime, wRingEchoOffTime);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    if (!Set2ndRingEchoTonePara(pCh, wRingEchoOnTime, wRingEchoOffTime))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmGet2ndRingEchoTonePara(int ch, PWORD pwRingEchoOnTime, PWORD pwRingEchoOffTime)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGet2ndRingEchoTonePara(%d, 0x%08lx, 0x%08lx): ", ch, (unsigned long)pwRingEchoOnTime, (unsigned long)pwRingEchoOffTime);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    if(!Get2ndRingEchoTonePara(pCh, pwRingEchoOnTime, pwRingEchoOffTime))
	{	
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return=ERROR: It can not use SsmGet2ndRingEchoTonePara when ToneDetectorMode=1");
        strcat(szDbgApi, szDbgApi0);
        OutputDbgviewMsg(ch, szDbgApi);
    }
#endif
	return -1;
	}

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return=OK:  RingEchoOnTime=%dms, RingEchoOffTime=%dms", *pwRingEchoOnTime, *pwRingEchoOffTime);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}

//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmGetIsNoVocDtrmTime(int ch, PWORD pwIsNoVocDtrmTime)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetIsNoVocDtrmTime(%d, 0x%08lx): ", ch, (unsigned long)pwIsNoVocDtrmTime);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    GetIsNoVocDtrmTime(pCh, pwIsNoVocDtrmTime);

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return=OK:  IsNoVocDtrmTime=%dms", *pwIsNoVocDtrmTime);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}




//FUNCTION:
// Set parameters of Voice with special single frequence and belt width. the driver
// will use these parameters to detect whether this kind of voice appears.
// These parameters can also be specified in configuration file.
//PARAMETERS:
// wVocF1Freq,wVocF1BW: The central frequence and belt width of voice signal to detect.
//       Scale of wVocF1Freq is 300Hz to 3400Hz, 1100Hz by default
//       and scale of wVocF1BW is 40Hz to 120Hz, 80Hz by default.
// dwIsVocF1Ratio:   ratio of in-belt energy of Voice-F1 to overall energy. The
//       driver uses this ratio value to determine whether the voice with
//       special frequence appears or not. Scale is 15 to 80, 50 by default.
// wIsVocF1DtrTime:  Time length to set. When a voice signal with special frequence appears for
//       dwIsVocF1Ratio milliseconds continuously, the driver makes sure
//       that the special voice is found.
//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmSetVoiceFxPara(int ch, WORD wSelFx, WORD wFx, WORD wFxBW, DWORD dwIsVocFxRatio, WORD wIsVocFxDtrTime)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetVoiceFxPara(%d, %d, %d, %d, %ld, %d): ", ch, wSelFx, wFx, wFxBW, dwIsVocFxRatio, wIsVocFxDtrTime);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    if (!SetVoiceFreqFxPara(pCh, wSelFx, wFx, wFxBW, dwIsVocFxRatio, wIsVocFxDtrTime))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmGetVoiceFxPara(int ch, WORD wSelFx, PWORD pwFx, PWORD pwFxBW, PDWORD pdwIsVocFxRatio, PWORD pwIsVocFxDtrTime)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetVoiceFxPara(%d, %hd, 0x%08lx, 0x%08lx, 0x%08lx, 0x%08lx): ", ch, wSelFx, (unsigned long)pwFx, (unsigned long)pwFxBW, (unsigned long)pdwIsVocFxRatio, (unsigned long)pwIsVocFxDtrTime);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    if(!GetVoiceFreqFxPara(pCh, wSelFx, pwFx, pwFxBW, pdwIsVocFxRatio, pwIsVocFxDtrTime))
	{
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
		return -1;
	}
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (wSelFx == 1)
            wsprintf(szDbgApi0, "return=OK:  F1={%d,%d}Hz, IsVocF1Ratio=%ld, IsVocF1DtrTime=%dms", *pwFx, *pwFxBW, *pdwIsVocFxRatio, *pwIsVocFxDtrTime);
        else
            wsprintf(szDbgApi0, "return=OK:  F2={%d,%d}Hz, IsVocF2Ratio=%ld, IsVocF2DtrTime=%dms", *pwFx, *pwFxBW, *pdwIsVocFxRatio, *pwIsVocFxDtrTime);

        strcat(szDbgApi, szDbgApi0);

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}






//FUNCTION:
// Set time length determining whether voice is found on line or not.
// When a voice signal is detected on line, the driver checks if it is
// a actual voice signal. If it is and lasts for the time length specified
// by wIsVocDtrTime continuously, the driver makes sure that a voice signal
// is found.
// This parameter can also be specified in configuration file.
//PARAMETERS:
// wIsVocDtrTime: time length to determine whether no-voice is found or not.
//      scale=16ms..1024ms, default is 96ms
//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmSetVoiceOnDetermineTime(int ch, WORD wIsVocDtrTime)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetVoiceOnDetermineTime(%d, %d): ", ch, wIsVocDtrTime);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    if (!SetVoiceOnDetermineTime(pCh, wIsVocDtrTime))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmGetVoiceOnDetermineTime(int ch, PWORD pwIsVocDtrTime)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetVoiceOnDetermineTime(%d, 0x%08lx): ", ch, (unsigned long)pwIsVocDtrTime);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    GetVoiceOnDetermineTime(pCh, pwIsVocDtrTime);

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return=OK:  IsVocDtrTime=%dms", *pwIsVocDtrTime);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}


//FUNCTION:
// Set the minimum energy value determining whether a voice signal appears on
// line. Only when the energy calculate from the received voice data on line
// is greater than or equal to the value specified by dwMinVocDtrEnergy, can
// the driver determine that voice signal appears.
// This parameter can also be specified in configuration file.
//PARAMETERS:
// dwMinVocDtrEnergy: The minimum energy valuse to set, default is 100000.
//
//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmSetMinVocDtrEnergy(int ch, DWORD dwMinVocDtrEnergy)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetMinVocDtrEnergy(%d, %ld): ", ch, dwMinVocDtrEnergy);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    if (!SetMinVocDtrEnergy(pCh, dwMinVocDtrEnergy))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmGetMinVocDtrEnergy(int ch, PDWORD pdwMinVocDtrEnergy)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetMinVocDtrEnergy(%d, 0x%08lx): ", ch, (unsigned long)pdwMinVocDtrEnergy);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    GetMinVocDtrEnergy(pCh, pdwMinVocDtrEnergy);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->dwSsmGetMinVocDtrEnergy!=*pdwMinVocDtrEnergy) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->dwSsmGetMinVocDtrEnergy = *pdwMinVocDtrEnergy;
        wsprintf(szDbgApi0, "return=OK:  MinVocDtrmEnergy=%ld", *pdwMinVocDtrEnergy);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return 0;
}

//////////////////////////////////////////////////////////
//operation of detecting frequence of unknown tone signal
//////////////////////////////////////////////////////////
int WINAPI SsmQueryOpPeakFrqDetect(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmQueryOpPeakFrqDetect(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    int nResult = (int) pCh->bEnOpTA;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmQueryOpPeakFrqDetect != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmQueryOpPeakFrqDetect = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

int WINAPI SsmSetPeakFrqDetectBW(int ch, WORD nPeakBW)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetPeakFrqDetectBW(%d,%d): ", ch, nPeakBW);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    EnterCriticalSection(&csThreadLock);

    SetPeakBW(pCh, nPeakBW);

    LeaveCriticalSection(&csThreadLock);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return 0;
}

int WINAPI SsmGetPeakFrqDetectBW(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetPeakFrqDetectBW(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    int nResult = GetPeakBW(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetPeakFrqDetectBW != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetPeakFrqDetectBW = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

//+++start+++ added by xxh for provise interface of recplay en, 2005.7.12
DWORD WINAPI SsmGetRecPlayEnergy(int ch, DWORD dwMask)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetPlayRecEnergy(%d, %d): ", ch, dwMask);

#endif
    if (!SsmApiIsOpen()) return -1L;

    if (!ValidateAppCh(ch)) return -1L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1L;

    DWORD dwResult;

    if (dwMask == 0) //rec en
    {
        dwResult = pCh->dwCurRecEnergy;
    }
    else if (dwMask == 1) //play En
    {
        dwResult = pCh->dwCurPlayEnergy;
    }
    else
    {
        dwResult = -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        DVApiShowDWORD(ch, dwResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return dwResult;
}

//+++end+++  added by xxh for provise interface of recplay en, 2005.7.12

LONG WINAPI SsmGetPeakFrqEnergy(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetPeakFrqEnergy(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1L;

    if (!ValidateAppCh(ch)) return -1L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1L;

// return GetPeakEnergy(pCh);  // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    LONG lResult = GetPeakEnergy(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->lSsmGetPeakFrqEnergy != lResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->lSsmGetPeakFrqEnergy = lResult;
        DVApiShowDWORD(ch, (DWORD)lResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return lResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

int WINAPI SsmGetPeakFrq(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetPeakFrq(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    int nResult = GetPeakFreq(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetPeakFrq != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetPeakFrq = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

int WINAPI SsmStart2ndToneAnalyzer(int ch, BOOL bEn)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStart2ndToneAnalyzer(%d, %d): ", ch, (int)bEn);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    if(!SetEn2ndToneAnalyze(pCh, bEn))
	{
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowError(ch);
	return -1;
#endif
	}

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

int WINAPI SsmGet2ndToneAnalyzerState(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGet2ndToneAnalyzerState(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    int nResult = (int) GetEn2ndToneAnalyze(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGet2ndToneAnalyzerState != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGet2ndToneAnalyzerState = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

//FUNCTION:
// Set tone signal parameters received on line to determine whether signal on line
// is tone signal or not
//PARAMETERS:
// wToneFreq1,wToneBW1: Frequence and belt width of tone F1, scale is 300Hz..3400Hz
//       and 40Hz..120Hz, default is 450Hz and 80Hz. These two parameters
//       can be specified in config file.
// wToneFreq2,wToneBW2: Frequence and belt width of tone F2, scale is 300Hz..3400Hz
//       and 40Hz..120Hz, default is 0Hz and 0Hz. These two parameters
//       can be specified in config file.
// dwIsToneRatio:   Ratio of in-belt energy sum of F1 and F2 to overall energy to
//       determine whether tone signal specified by (wToneFreq1,wToneBW1)
//       and (wToneFreq2,wToneBW2) appears or not.
//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmSet2ndTonePara(int ch, WORD wToneFreq1, WORD wToneBW1, WORD wToneFreq2, WORD wToneBW2, DWORD dwIsToneRatio)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSet2ndTonePara(%d, %d, %d, %d, %d, %ld): ",
                                  ch, wToneFreq1, wToneBW1, wToneFreq2, wToneBW2, dwIsToneRatio);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    if (!Set2ndTonePara(pCh, wToneFreq1, wToneBW1, wToneFreq2, wToneBW2, dwIsToneRatio))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

int WINAPI SsmGet2ndTonePara(int ch, PWORD pwToneFreq1, PWORD pwToneBW1, PWORD pwToneFreq2, PWORD pwToneBW2, PDWORD pdwIsToneRatio)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGet2ndTonePara(%d, 0x%08lx, 0x%08lx, 0x%08lx, 0x%08lx, 0x%08lx): ", ch, (unsigned long)pwToneFreq1, (unsigned long)pwToneBW1, (unsigned long)pwToneFreq2, (unsigned long)pwToneBW2, (unsigned long)pdwIsToneRatio);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    Get2ndTonePara(pCh, pwToneFreq1, pwToneBW1, pwToneFreq2, pwToneBW2, pdwIsToneRatio);

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return=OK:  F1={%d,%d}Hz, F2={%d,%d}Hz, IsToneRatio=%ld", *pwToneFreq1, *pwToneBW1, *pwToneFreq2, *pwToneBW2, *pdwIsToneRatio);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}


//*************************************************************************
//RETURN:
// -1:                         error occured.
// 0 = CHKTONE_NO_RESULT:  no result yet
// 1 = CHKTONE_DIALTONE:  dial tone found
// 2 = CHKTONE_BUSYTONE:  busy tone found
// 3 = CHKTONE_ECHOTONE:  ring-echo tone found
//*************************************************************************
int WINAPI SsmGet2ndToneAnalyzeResult(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGet2ndToneAnalyzeResult(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    int nResult = (int) Get2ndToneAnalyzeResult(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) // && pCh->nSsmGet2ndToneAnalyzeResult != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGet2ndToneAnalyzeResult = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}


//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmClear2ndToneAnalyzeResult(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmClear2ndToneAnalyzeResult(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    Clear2ndToneAnalyzeResult(pCh);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//*************************************************************************
//RETURN:
// -1: error occured.
// >0: count-length of busy tone
//*************************************************************************
int WINAPI SsmGet2ndBusyToneLen(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGet2ndBusyToneLen(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    int nResult = (int) Get2ndBusyToneLen(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGet2ndBusyToneLen != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGet2ndBusyToneLen = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

//*************************************************************************
//RETURN:
// -1: error occured.
// >0: count of busy tone
//*************************************************************************
int WINAPI SsmGet2ndBusyToneCount(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGet2ndBusyToneCount(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    int nResult = (int) Get2ndBusyToneCount(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGet2ndBusyToneCount != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGet2ndBusyToneCount = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}


//FUNCTION:
// Set period of 2nd busy tone.
//PARAMETERS:
// wBusyTonePeriod: Period of 2nd busy tone to set. Scale is 200ms..2000ms, default
//      is 700ms(350ms/ON,350ms/OFF), which can be specified in config file
//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmSet2ndBusyTonePeriod(int ch, WORD wBusyTonePeriod)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSet2ndBusyTonePeriod(%d, %d): ", ch, wBusyTonePeriod);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    if (!Set2ndBusyTonePeriod(pCh, wBusyTonePeriod))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

int WINAPI SsmGet2ndBusyTonePeriod(int ch, PWORD pwBusyTonePeriod)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGet2ndBusyTonePeriod(%d, 0x%08lx): ", ch, (unsigned long)pwBusyTonePeriod);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    Get2ndBusyTonePeriod(pCh, pwBusyTonePeriod);

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return=OK:  BusyTonePeriod=%dms", *pwBusyTonePeriod);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}

//++++START++++ masked by LM for 上海刘锦宏,2001.11.02

//FUNCTION:
// Extend function of setting period of 1st/2nd busy tone period.
//PARAMETERS:
// nType:    =1: select 1st; =2: select 2nd.
// wMax:    maximum busy-tone-period to identify. range=1..4
// pwPeriod:   array containing period parameter in ms.
//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmSetBusyTonePeriodEx(int ch, int nType, WORD wMax, PWORD pwPeriod)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetBusyTonePeriodEx(%d, %d, %d, 0x%08lx): ", ch, nType, wMax, (unsigned long)pwPeriod);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    if (!SetBusyTonePeriodEx(pCh, nType, wMax, pwPeriod))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

// nType:    =1: select 1st; =2: select 2nd.
// pwPeriod:   array pointer to transfer each period in ms.
//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmGetBusyTonePeriodEx(int ch, int nType, PWORD pwPeriod)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetBusyTonePeriodEx(%d, %d, 0x%08lx): ", ch, nType, (unsigned long)pwPeriod);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

// return GetBusyTonePeriodEx(pCh, nType, pwPeriod); // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nResult = (int) GetBusyTonePeriodEx(pCh, nType, pwPeriod);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        int i;
        wsprintf(szDbgApi0, "return=%d:  BusyTonePeriod=", nResult);
        strcat(szDbgApi, szDbgApi0);

        for (i = 0; i < nResult; i++)
        {
            wsprintf(szDbgApi0, "%dms ", pwPeriod[i]);
            strcat(szDbgApi, szDbgApi0);
        }

        strcat(szDbgApi, szDbgApi0);

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

//++++END++++ masked by LM for 上海刘锦宏,2001.11.02




//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@ BARGEIN OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

//PARAMETERS:
// dwIsNoSoundDtrTime: time length to determine whether no-voice is found or not.
//      default is 5000ms
//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmSetNoSoundDtrmTime(int ch, DWORD dwIsNoSoundDtrTime)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetNoSoundDtrmTime(%d, %ld): ", ch, dwIsNoSoundDtrTime);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpBargeIn(pCh, TRUE)) return -1;

//+++BEGIN+++ modify by xxb, for 修改可能检测不到无声BUG,2004.09.08.
    //pCh->BargeInOp.dwIsNoSoundDtrTime = dwIsNoSoundDtrTime / BARGEIN_ANALYZE_PERIOD;
//     pCh->BargeInOp.dwNoSoundCnt = 0;	//no need change current nosound cnt.
// 	pCh->BargeInOp.bIsNoSound = FALSE;
    pCh->BargeInOp.dwIsNoSoundDtrTime = dwIsNoSoundDtrTime / BARGEIN_ANALYZE_PERIOD;
	if (pCh->BargeInOp.dwIsNoSoundDtrTime == 0)
	{
		pCh->BargeInOp.dwIsNoSoundDtrTime=1;
	}

//+++END+++ modify by xxb, for 修改可能检测不到无声BUG,2004.09.08.

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmSetIsBargeInDtrmTime(int ch, WORD wIsBargeInDtrmTime)
{
    int nResult;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetIsBargeInDtrmTime(%d, %d): ", ch, wIsBargeInDtrmTime);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpBargeIn(pCh, TRUE)) return -1;

    //nResult = SetIsBargeInDtrmTime(pCh, wIsBargeInDtrmTime, &csThreadLock);
	if (wIsBargeInDtrmTime<16)
	{
		wIsBargeInDtrmTime=16;
	}
	wIsBargeInDtrmTime -= wIsBargeInDtrmTime % 16;//added by xxj for MN-519 2012.08.13
    nResult = SetIsBargeInDtrmTime(pCh, wIsBargeInDtrmTime); //add by wangjiang for Ver4.0 2003.5.20

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (!nResult) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
        else         DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

//+++start+++ added by xxh for 10f, 2004.5.16
//无模块通道支持录音，BargIn检测，总线操作
//返回： 0 成功， -1 失败
// ch :通道号  nRec : 是否支持  1--支持 0-- 不支持
int WINAPI SsmSetNoModuleChBusRec(int ch, int nRec)
{
    int nResult;
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetNoModuleChBusRec(%d, %d): ", ch, nRec);

#endif
    if (!SsmApiIsOpen())      return -1;

    if (!ValidateAppCh(ch))     return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpBargeIn(pCh, TRUE))   return -1;

    nResult = SetNoModuleChBusRec(pCh, nRec);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (nResult == -1) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
        else    DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

//+++end+++  added by xxh for 10f, 2004.5.16


//+++start+++ added by yjl for SC-2816	配置项VoiceEnergyMinValue相应函数,2009/04/23
int WINAPI SsmSetVoiceEnergyMinValue(int ch, DWORD nVoiceEnergyMinValue)
{
	// appended by cxg,02.20,2002 for API-DEBUG
	int nResult;
#ifdef SHP_A3_TRACE 

	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmSetVoiceEnergyMinValue(%d, %d): ",ch,nVoiceEnergyMinValue);

#endif
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch)) return -1;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	
	if(!QueryOpBargeIn(pCh,TRUE)) return -1;
	
	nResult = (int) SetVoiceEnergyMinValue(pCh, nVoiceEnergyMinValue);
#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) 
	{
		if(!nResult) DVApiShowError(ch);
		else         DVApiShowOK(ch);
	}
#endif
	
	if (nResult)
		return 0;
	else
		return -1;
}
//+++ end +++ added by yjl for SC-2816	配置项VoiceEnergyMinValue相应函数,2009/04/23


//+++begin+++ added by hcq for SC-1939 to config RecordAndPlayUseAsIP. 2008.11.18
/***************************************************************************
* Config the status of record and play use as ip.
* ------------------------------------------------------------------------
*PARAMETERS:
*	bEnable: The status of use as ip.
*RETURN:
*	-1:		error occurred
*	0:		operation succeeds
***************************************************************************/
int WINAPI SsmSetRecordAndPlayUseAsIp(BOOL bEnable)
{
	int nResult = 0;
	
#ifdef SHP_A3_TRACE 

	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmSetRecordAndPlayUseAsIp(%d ): ", (int)bEnable);
#endif
	if(!SsmApiIsOpen()) return -1;
	
	Cfg.bUseAsIP = bEnable;
	
#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) DVApiShowOK();
#endif
	
	return nResult;
}

/***************************************************************************
* Obtain the status of record and play use as ip.
* ------------------------------------------------------------------------
*PARAMETERS:
*	none
*RETURN:
*	1:		use as ip
*	0:		no use as ip
***************************************************************************/
BOOL WINAPI SsmGetRecordAndPlayUseAsIp()
{
#ifdef SHP_A3_TRACE
	
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)	wsprintf(szDbgApi, "<API> SsmGetRecordAndPlayUseAsIp(): ");
#endif
    if (!SsmApiIsOpen()) return FALSE;

#ifdef SHP_A3_TRACE 
    if (Cfg.bApiDbg)	DVApiShowINT(Cfg.bUseAsIP);
#endif

	return Cfg.bUseAsIP;
}
//+++end+++ added by hcq for SC-1939 to config RecordAndPlayUseAsIP. 2008.11.18


//PARAMETERS:
// BargeInSens: bargein sensibility, scale=0-15, default=7
int WINAPI SsmSetBargeInSens(int ch, int nBargeInSens)
{
    // appended by cxg,02.20,2002 for API-DEBUG
    int nResult;
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetBargeInSens(%d, %d): ", ch, nBargeInSens);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpBargeIn(pCh, TRUE)) return -1;

    //add by wangjiang for 增强容错性 2003.3.4----begin
    //if(nBargeInSens <0 || nBargeInSens > 15) // masked by cqb for 030928 : 扩大Bargein敏感度调节范围 , 2003.10.16
    if (nBargeInSens < 0 || nBargeInSens > 31) // appended by cqb for 030928 : 扩大Bargein敏感度调节范围 , 2003.10.16
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Invalid Parameter ch %d, nBargeInSens %d", ch, nBargeInSens);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg)
            DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    //add by wangjiang for 增强容错性 2003.3.4----end

    //nResult = (int) SetBargeInSens(pCh, nBargeInSens, &csThreadLock);
    nResult = (int) SetBargeInSens(pCh, nBargeInSens); //add by wangjiang for Ver4.0 2003.5.20

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (!nResult) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
        else         DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    //return nResult;

    if (nResult)
        return 0;
    else
        return -1;
}

//RETURN:
// -1: error occured.
// >=0: time of no-sound lasts. ( in ms)
LONG WINAPI SsmGetNoSoundTime(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetNoSoundTime(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpBargeIn(pCh, TRUE)) return -1;

// return GetNoSoundTime(pCh);  // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ replaced by cxg,02.20,2002 for API-DEBUG
    LONG lResult = (LONG) GetNoSoundTime(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg && Cfg.bMask_SsmGetNoSoundTime ) //&& pCh->lSsmGetNoSoundTime!=lResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->lSsmGetNoSoundTime = lResult;
        DVApiShowDWORD(ch, (DWORD)lResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return lResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}



//RETURN:
// -1: error occured.
// >=0: dwIsNoSoundDtrTime in ms
LONG WINAPI SsmGetNoSoundDtrmTime(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetNoSoundDtrmTime(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpBargeIn(pCh, TRUE)) return -1;

    int nResult = (int) GetNoSoundDtrmTime(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetNoSoundDtrmTime != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetNoSoundDtrmTime = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}


//RETURN:
// -1:  error occured.
// >=0: IsBargeInDtrmTime
int WINAPI SsmGetIsBargeInDtrmTime(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetIsBargeInDtrmTime(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpBargeIn(pCh, TRUE)) return -1;

    int nResult = (int) GetIsBargeInDtrmTime(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetIsBargeInDtrmTime != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetIsBargeInDtrmTime = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}


//+++start+++ added by yjl for SC-2816	配置项VoiceEnergyMinValue相应函数,2009/04/23
DWORD WINAPI SsmGetVoiceEnergyMinValue(int ch)
{
#ifdef SHP_A3_TRACE 
	
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmGetVoiceEnergyMinValue(%d): ",ch);

#endif
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch)) return -1;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	
	if(!QueryOpBargeIn(pCh,TRUE)) return -1;
	
	DWORD nResult = (DWORD) GetVoiceEnergyMinValue(pCh);
#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg && pCh->nSsmGetVoiceEnergyMinValue != nResult)
	{
		pCh->nSsmGetVoiceEnergyMinValue = nResult;
		DVApiShowINT(ch, nResult);
	}
#endif
	return nResult;
}
//+++ end +++ added by yjl for SC-2816	配置项VoiceEnergyMinValue相应函数,2009/04/23


//RETURN:
// -1: error occured.
// >=0: BargeInSens
int WINAPI SsmGetBargeInSens(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetBargeInSens(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpBargeIn(pCh, TRUE)) return -1;

    int nResult = (int) GetBargeInSens(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetBargeInSens != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetBargeInSens = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}


//RETURN:
// -1: error occured.
// 0 = no bargein found
// 1 = bargein found
int WINAPI SsmDetectBargeIn(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmDetectBargeIn(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpBargeIn(pCh, TRUE)) return -1;

    int nResult = (int) GetBargeIn(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmDetectBargeIn != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmDetectBargeIn = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}


//RETURN:
// -1: error occured.
// 0 = NoSound specified by SsmSetNoSoundDtrmTime() is not found
// 1 = NoSound specified by SsmSetNoSoundDtrmTime() is found
int WINAPI SsmDetectNoSound(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmDetectNoSound(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpBargeIn(pCh, TRUE)) return -1;

    int nResult = (int) DetectNoSound(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmDetectNoSound != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmDetectNoSound = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}





//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@ RING DETECT OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

//++++START++++ appended by cxg,02.20,2002 for API-DEBUG
//RETURN:
// -1:  error occured.
// 0:  ring-detect is not supported
// 1:  ring-detect is supported
int WINAPI SsmQueryOpRingDetect(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmQueryOpRingDetect(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    int nResult = (int) pCh->bEnOpRingDetect;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmQueryOpRingDetect != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmQueryOpRingDetect = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}



//RETURN:
// -1:  error occured.
// 0:  ring-flag is off
// 1:  ring-flag is on
int WINAPI SsmGetRingFlag(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetRingFlag(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRingDetect(pCh)) return -1;

    int nResult = (int) GetRingFlag(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetRingFlag != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetRingFlag = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}


//RETURN:
// -1:  error occured.
// >=0: ring-counts
int WINAPI SsmGetRingCount(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetRingCount(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRingDetect(pCh)) return -1;

	int nResult = (int) GetRingCount(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetRingCount != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetRingCount = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

//added by yy for SC-6128, 2011.05.27
//RETURN:
// -1:  error occured.
// >=0: ring-counts
int WINAPI SsmGetCallBackRingCount(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetCallBackRingCount(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRingDetect(pCh)) return -1;

    int nResult = (int) GetCallBackRingCount(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetRingCount != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetRingCount = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}
//RETURN:
// -1: error occured.
// 0: operation succeeds
int WINAPI SsmClearRingCount(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmClearRingCount(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRingDetect(pCh)) return -1;

    ClearRingCount(pCh);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//RETURN:
// -1:  error occured.
// =0:  CallerId operation is not supported on specified channel
// =1:  CallerId operation is supported on specified channel
int WINAPI SsmChkOpCallerId(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmChkOpCallerId(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    int nResult = (int) QueryOpGetCallerId(pCh, FALSE);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmChkOpCallerId != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmChkOpCallerId = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}


//+++start+++ added by xxh for SsmGetCallerName, 2006.6.29
//RETURN:
// -1:  error occured.
// >=0: length of received caller ID string
int WINAPI SsmGetCallerName(int ch, LPSTR szCallerName)
{
    int nResult;
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetCallerName(%d, 0x%08lx): ", ch, (unsigned long)szCallerName);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

	if (szCallerName==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pszCallerName is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
	
    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpGetCallerId(pCh, TRUE)) return -1;

    nResult = (int) GetChCallerName(pCh, szCallerName);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetCallerId != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetCallerId = nResult;

        if (nResult > 0) wsprintf(szDbgApi0, "return=%d:  CallerName=%s", nResult, szCallerName);
        else            wsprintf(szDbgApi0, "return=%d", nResult);

        strcat(szDbgApi, szDbgApi0);

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return nResult;
}

//+++end+++  added by xxh for SsmGetCallername, 2006.6.29

//RETURN:
// -1:  error occured.
// >=0: length of received caller ID string
int WINAPI SsmGetCallerId(int ch, LPSTR szCallerId, int nGetPlace)
{
    int nResult; //add by wangjiang 2002.5.18

    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetCallerId(%d, 0x%08lx, %d): ", ch, (unsigned long)szCallerId, nGetPlace);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpGetCallerId(pCh, TRUE)) return -1;

	if (szCallerId==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : szCallerId is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
	
    //add by wangjiang for ISDN 2002.3.11---begin
    switch (pCh->nHwChType)
    {
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen()) return -1;

        nResult = ISDNGetCallerId(USER_SIDE, ch, szCallerId);

        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return -1;

        nResult = ISDNGetCallerId(NET_SIDE, ch, szCallerId);

        break;

        //++Start++ add by wza for voip-group-h323,2006.7.10
    case H323_CH:
        nResult = H323_GetCallerAddress(pCh, szCallerId);

        break;

        //++ End ++ add by wza for voip-group-h323,2006.7.10
        //++START++ added by sniffxu for SHN Card and update by zyq 2007.10.15
    case SIP_CH:
        nResult = (int)SipIcGetCallerId(pCh, szCallerId, nGetPlace);

        break;

        //++ END ++ added by sniffxu for SHN Card and update by zyq 2007.10.15
    default:
        nResult = (int) FetchCallerId(pCh, szCallerId); //add by wangjiang 2002.5.18
    }

    //add by wangjiang for ISDN 2002.3.11----end

    // return FetchCallerId(pCh, szCallerId); // masked by cxg,02.20,2002 for API-DEBUG
//++++START++++ appended by cxg,02.20,2002 for API-DEBUG
// int nResult = (int) FetchCallerId(pCh, szCallerId); //masked by wangjiang 2002.5.18
#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetCallerId != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetCallerId = nResult;

        if (nResult > 0) wsprintf(szDbgApi0, "return=%d:  CallerId=%s", nResult, szCallerId);
        else            wsprintf(szDbgApi0, "return=%d", nResult);

        strcat(szDbgApi, szDbgApi0);

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return nResult;

//++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

int WINAPI SsmGetUsertoUserInfo(int ch, LPSTR szUsertoUserInfo, PWORD pwUsertoUserInfoLen)
{
    int nResult = -1; 

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetUsertoUserInfo(%d, 0x%08lx): ", ch, (unsigned long)szUsertoUserInfo);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	
    if(pCh->nHwChType == SIP_CH)
    {
        nResult = (int)SipIcGetUsertoUserInfo(pCh, szUsertoUserInfo);
		*pwUsertoUserInfoLen = strlen(szUsertoUserInfo);
    }
	else if(pCh->nHwChType == ISUP_CH)
    {
		UCHAR ucInfo[272] = {0}; 
        nResult = (int)SsmGetIsupParameter(ch, 0x01, 0x20, ucInfo, 272, pwUsertoUserInfoLen);
		if (*pwUsertoUserInfoLen < 272)
		{
			strncpy(szUsertoUserInfo, (char *)ucInfo, *pwUsertoUserInfoLen);
		}
    }
	else if (pCh->nHwChType == ISDN_USER_CH || pCh->nHwChType == ISDN_NET_CH)
	{
		UCHAR ucInfo[300] = {0}; 
        nResult = (int)SsmGetIsdnParameter(ch, 0x05, 0x7E, 0, ucInfo, 300, pwUsertoUserInfoLen);
		if (*pwUsertoUserInfoLen < 300)
		{
			strncpy(szUsertoUserInfo, (char *)ucInfo, *pwUsertoUserInfoLen);
		}
	}
	
    return nResult;
}

char* WINAPI SsmGetCallerIdA(int ch)
{
    int nResult; //add by wangjiang 2002.5.18

    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetCallerIdA(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return NULL;

    if (!ValidateAppCh(ch)) return NULL;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;//modify "CallOp." to "pCallOp->" by xxb, for new no voice res circuit,2005.07.28

    if (!QueryOpGetCallerId(pCh, TRUE)) return NULL;

    //add by wangjiang for ISDN 2002.3.11---begin
    switch (pCh->nHwChType)
    {
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen()) return NULL;

        nResult = ISDNGetCallerId(USER_SIDE, ch, p->szRxCallerIdBuf);

		//sc4351
		if( nResult > 0 )
			p->nRxCallerIdLen = nResult ;			
		else
			p->nRxCallerIdLen = 0 ;	

		
        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return NULL;

        nResult = ISDNGetCallerId(NET_SIDE, ch, p->szRxCallerIdBuf);
		//sc4351
		if( nResult > 0 )
			p->nRxCallerIdLen = nResult ;			
		else
			p->nRxCallerIdLen = 0 ;	
        break;

    default:
        //+++BEGIN+++ appended by wj, for DTMF制式的只有在收到大于"DtmfCallerIDStyleLength"配置选项以上的DTMF字符才认为是真正主叫,2003.2.14
		if (pCh->nHwChType == REC_CH || pCh->nHwChType==ANALOG_CH)
		{
			//+++start+++	added by yjl for SC-2285,2009.01.20
 			if(p->nRxCallerIdLen > 0)	nResult = p->nRxCallerIdLen;
 			else	nResult = 0;
			//+++ end +++	added by yjl for SC-2285,2009.01.20
			
			if (pCh->RingChkOp.bCallerIdStyle==DTMF_CALLERID && p->nRxCallerIdLen <= Cfg.wDtmfCallerIDLength)
			{
				//+++start+++	added by yjl for SC-2285,2009.01.20
#ifdef SHP_A3_TRACE
				if(Cfg.bApiDbg)// && pCh->nSsmGetCallerIdA != nResult)//Modify by pgy SC-2778 for Api log output every time,2009/04/28
				{
					pCh->nSsmGetCallerIdA = nResult;
					if(nResult > 0) wsprintf(szDbgApi0,"length=%d:  CallerId=%s",nResult,p->szRxCallerIdBuf);
					else            wsprintf(szDbgApi0,"length=%d",nResult);
					strcat(szDbgApi, szDbgApi0);
					//OutputDebugString(szDbgApi);	//masked by xxh for write api to log, 2006.12.14
					OutputDbgviewMsg(ch, szDbgApi);		//added by xxh for write api to log, 2006.12.14
				}
#endif
				//+++ end +++	added by yjl for SC-2285,2009.01.20
				return NULL;		
			}
		}
        //+++END+++
        break;
    }

    p->szRxCallerIdBuf[p->nRxCallerIdLen] = '\0';

    //add by wangjiang for ISDN 2002.3.11----end

    // return FetchCallerId(pCh, szCallerId); // masked by cxg,02.20,2002 for API-DEBUG
//++++START++++ appended by cxg,02.20,2002 for API-DEBUG
// int nResult = (int) FetchCallerId(pCh, szCallerId); //masked by wangjiang 2002.5.18
#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg && pCh->nSsmGetCallerIdA != nResult)
    {
        pCh->nSsmGetCallerIdA = nResult;

        if (nResult > 0) wsprintf(szDbgApi0, "length=%d:  CallerId=%s", nResult, p->szRxCallerIdBuf);
        else            wsprintf(szDbgApi0, "length=%d", nResult);

        strcat(szDbgApi, szDbgApi0);

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return p->szRxCallerIdBuf;

//++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

//RETURN:
// -1:  error occured.
// >=0: length of received whole caller ID string
int WINAPI SsmGetCallerIdEx(int ch, LPSTR szCallerIdEx)
{
    // appended by cxg,02.20,2002 for API-DEBUG
	int nResult;
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetCallerIdEx(%d, 0x%08lx): ", ch, (unsigned long)szCallerIdEx);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpGetCallerId(pCh, TRUE)) return -1;

	if (szCallerIdEx==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : szCallerIdEx is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
// return FetchCallerIdEx(pCh, szCallerIdEx); // masked by cxg,02.20,2002 for API-DEBUG
//++++START++++ appended by cxg,02.20,2002 for API-DEBUG
	/*modify by qiweiguang for aj-142*/
	switch(pCh->nHwChType)
	{	
      case SIP_CH:
	    	nResult = (int)SipIcGetCallerIdEx(pCh, szCallerIdEx);
#ifdef SHP_A3_TRACE
			if(Cfg.bApiDbg ) //&& pCh->nSsmGetCallerIdEx != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
			{
				pCh->nSsmGetCallerIdEx = nResult;
				
				if (nResult > 0) wsprintf(szDbgApi0, "return=%d:  CallerId=%s", nResult, szCallerIdEx);
				else            wsprintf(szDbgApi0, "return=%d", nResult);
				
				strcat(szDbgApi, szDbgApi0);
				
				//OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
				OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
			}
#endif
			return nResult;
	        break;
      case SS7_CH:
      case ISDN_USER_CH:
      case ISDN_NET_CH:
      case ISUP_CH:
	        nResult = 0;
	        break;
      case REC_CH:
      case ANALOG_CH:
            nResult = (int) FetchCallerIdEx(pCh, szCallerIdEx);
			break;
	  default:
		    nResult = 0;																												                 break;
	}
#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetCallerIdEx != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetCallerIdEx = nResult;

        wsprintf(szDbgApi0, "return=%d", nResult);

        strcat(szDbgApi, szDbgApi0);

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return nResult;

//++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

//RETURN:
// -1:  error occured.
// >=0: length of remoteuri string
int WINAPI SsmGetRemoteUri(int ch, LPSTR szRemoteUri)
{
	int nResult;
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetRemoteUri(%d, 0x%08lx): ", ch, (unsigned long)szRemoteUri);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpGetCallerId(pCh, TRUE)) return -1;

	if (szRemoteUri==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : szRemoteUri is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
	switch(pCh->nHwChType)
	{	
      case SIP_CH:
	    	nResult = SipIcGetRemoteUri(pCh, szRemoteUri);
#ifdef SHP_A3_TRACE
			if(Cfg.bApiDbg )
			{
				pCh->nSsmGetCallerIdEx = nResult;
				
				if (nResult > 0) wsprintf(szDbgApi0, "return=%d:  CallerId=%s", nResult, szRemoteUri);
				else            wsprintf(szDbgApi0, "return=%d", nResult);
				
				strcat(szDbgApi, szDbgApi0);
				
				OutputDbgviewMsg(ch, szDbgApi);
			}
#endif
			return nResult;
	        break;
	  default:
		    nResult = 0;
			break;
	}
#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg )
    {
        pCh->nSsmGetCallerIdEx = nResult;

        wsprintf(szDbgApi0, "return=%d", nResult);

        strcat(szDbgApi, szDbgApi0);

        OutputDbgviewMsg(ch, szDbgApi);
    }

#endif
    return nResult;

}
//++++END++++ appended by xudong,2015.04.02


int WINAPI SsmGetLocalPortFromRequestURI(int ch)
{
   int nResult;
   
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetLocalPortFromRequestURI(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

	switch(pCh->nHwChType)
	{	
      case SIP_CH:
	    	nResult = SipIcGetLocalPortFromRequestURI(pCh);
	        break;
	  default:
		    nResult = 0;
			break;
	}
	
#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg )
    {
        OutputDbgviewMsg(ch, szDbgApi);
    }

#endif
    return nResult;
}

//RETURN:
// -1:  error occured.
// =0: length of received caller ID string
int WINAPI SsmClearCallerId(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmClearCallerId(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpGetCallerId(pCh, TRUE)) return -1;

    ClearCallerId(pCh);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//RETURN:
// -1:  error occured.
// =0: length of received caller ID string
int WINAPI SsmClearCallerIdEx(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    
	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmClearCallerIdEx(%d): ", ch);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpGetCallerId(pCh, TRUE)) return -1;

    ClearCallerIdEx(pCh);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

DWORD WINAPI GetCallerId(DWORD ch, char far *buf)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> GetCallerId(%ld, 0x%08lx): ", ch, (unsigned long)buf);

#endif
    if (!SsmApiIsOpen()) return 0;

    if (!ValidateAppCh(ch)) return 0;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpGetCallerId(pCh, TRUE)) return 0;

    PCALL_OP p = pCh->pCallOp;//modify "CallOp." to "pCallOp->" by xxb, for new no voice res circuit,2005.07.28

    if (p->nRxCallerIdLen == 0)
    {
#ifdef SHP_A3_TRACE

		if(Cfg.bApiDbg ) //&& pCh->nGetCallerId!=0) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
        {
            pCh->nGetCallerId = 0;
            DVApiShowINT(ch, 0);//add param "ch" //added by xxh for write api to log, 2006.12.19
        }

#endif
        return 0;
    }

#ifdef OS_MSWIN
    SYSTEMTIME t;

    GetSystemTime(&t);

    sprintf(buf, "xx%02d%02d%02d%02d", t.wMonth, t.wDay, t.wHour, t.wMinute);

#elif defined(OS_UNIX)
    time_t tt;

    struct tm *tp;

    time(&tt);

    tp = gmtime(&tt);/*use function localtime(&tt) to get local time*/

    sprintf(buf, "xx%02d%02d%02d%02d", (tp->tm_mon + 1), tp->tm_mday, tp->tm_hour, tp->tm_min);

#endif

    strcat(&buf[10], p->szRxCallerIdBuf);

    buf[0] = 0x04;

    buf[1] = 8 + p->nRxCallerIdLen;

    buf[buf[1] + 2 + 0] = 0x20;

    buf[buf[1] + 2 + 1] = 0x20;

    buf[buf[1] + 2 + 2] = 0x01;

    buf[buf[1] + 2 + 3] = '\0';

#ifdef SHP_A3_TRACE
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
	if(Cfg.bApiDbg ) //&& pCh->nGetCallerId!=p->nRxCallerIdLen) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nGetCallerId = p->nRxCallerIdLen;
        wsprintf(szDbgApi0, "return=1:  CallerId=%s", buf);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
#endif
    return 1;

}


//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@ CALL OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

//*************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*************************************************************************
int WINAPI SsmPickup(int ch)
{
    BOOL bResult = FALSE;
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmPickup(%d): ", ch);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
    switch (pCh->nHwChType)
    {
    case TUP_CH:

        if (!TupApiIsOpen()) return -1;

        if (0xffff == pCh->wCicIndex) return -1;

        bResult = TupPickup(TupCfg.pCicInfo + pCh->wCicIndex);

        break;

    case ISUP_CH:
        if (0xffff == pCh->wCicIndex) return -1;

        bResult = IsupPickup(IsupCfg.pCicInfo + pCh->wCicIndex);

        break;

    case ISDN_USER_CH:
        if (!ISDNApiIsOpen()) return -1;

        bResult = (ISDNPickup(USER_SIDE, ch) != -1);

        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return -1;

        bResult = (ISDNPickup(NET_SIDE, ch) != -1);

        break;

    case ANALOG_CH:
        bResult = AnalogPickup(pCh);

        break;

    case SS1_CH:
        bResult = Ss1Pickup(pCh);

        break;

    case EM_CH:     // added by LCL for support CAS, 2006.01.05
        bResult = EMPickup(pCh);

        break;

        //++START++ added by sniffxu for SHN Card and update by zyq 2007.10.15
    case SIP_CH:
        bResult = SipIcPickup(pCh);

        break;

        //++ END ++ added by sniffxu for SHN Card and update by zyq 2007.10.15
        //+++START+++ added by wza for voip-group-h323,2006.07.31
    case H323_CH:
        bResult = H323_AnswerCall(pCh);

        break;
        //+++ END +++ added by wza for voip-group-h323,2006.07.31

	//added by fr for analog EM at 20110916
	case EMC_CH:
		bResult = EMCPickup(pCh);

		break;
    //end added by fr for analog EM at 20110916

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Error: Operation not supported! ch=%d", pCh->nAppCh);
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowError();
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        break;
    }

	pCh->BargeInOp.bIsNoSound=FALSE;
	pCh->BargeInOp.dwNoSoundCnt=0L;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (bResult) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
        else        DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return bResult ? 0 : -1;
}

//+++begin+++ added by xxb, for 051123-new-郑州易得华-摘机函数能设置发计费或免费的ACM,2005.11.29
//*************************************************************************
//int nANX: 0计费未说明,1计费,2免费, TUP有效.
//
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*************************************************************************
int WINAPI SsmPickupANX(int ch, int nANX)
{
    BOOL bResult = FALSE;
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmPickupANX(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case TUP_CH:

        if (!TupApiIsOpen()) return -1;

        if (0xffff == pCh->wCicIndex) return -1;

        bResult = TupPickupANX(TupCfg.pCicInfo + pCh->wCicIndex, nANX);

        break;

    case ISUP_CH:
        if (0xffff == pCh->wCicIndex) return -1;

        bResult = IsupPickupANX((IsupCfg.pCicInfo + pCh->wCicIndex), nANX);

        break;

    case ISDN_USER_CH:
        if (!ISDNApiIsOpen()) return -1;

        bResult = (ISDNPickup(USER_SIDE, ch) != -1);

        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return -1;

        bResult = (ISDNPickup(NET_SIDE, ch) != -1);

        break;

    case ANALOG_CH:
        bResult = AnalogPickup(pCh);

        break;

    case SS1_CH:
        bResult = Ss1Pickup(pCh);

        break;

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Error: Operation not supported! ch=%d", pCh->nAppCh);
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowError();
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        break;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (bResult) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
        else        DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return bResult ? 0 : -1;
}//+++end+++ added by xxb, for 051123-new-郑州易得华-摘机函数能设置发计费或免费的ACM,2005.11.29

//*************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeed
//NOTE:
// 1. appended by cxg for 林闽电流冲击测试, 08.08,2002
// 2. THIS FUNCTION IS ONLY ADAPTIVE TO ANALOG CHANNEL
//*************************************************************************
int WINAPI SsmSetPickupNow(int ch, BOOL bFlag)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetPickupNow(%d,%d): ", ch, (int)bFlag);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (pCh->nHwChType == ANALOG_CH)
    {
        pCh->RingChkOp.bPickupNow = bFlag;
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return 0;
    }

    wErrorCode = C_ERROR_UNSUPPORTED_OP;

    wsprintf(szSsmErrMsg, "Operation not supported");
#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return -1;
}

// appended by cxg for 上海刘锦宏, 03.05,2002 ++++START++++
//*************************************************************************
//RETURN:
// -1:  error occured
// 0:  channel is in real-hangup state
// 1:  channel is in real-pickup state
//NOTE:
// THIS FUNCTION IS ONLY ADAPTIVE TO ANALOG CHANNEL
//*************************************************************************
int WINAPI SsmCheckActualPickup(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmCheckActualPickup(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    int nResult;

    switch (pCh->nHwChType)
    {
    case ANALOG_CH:
        nResult = (int) pCh->RingChkOp.bActualPickup;
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg ) //&& pCh->nSsmCheckActualPickup!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
        {
            pCh->nSsmCheckActualPickup = nResult;
            DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
        }

#endif
        return nResult;

    default:
        break;
    }

    wErrorCode = C_ERROR_UNSUPPORTED_OP;

    wsprintf(szSsmErrMsg, "Operation not supported");
#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return -1;
}

// appended by cxg for 上海刘锦宏, 03.05,2002 ++++END++++
/* +++ start +++ add by jince problem:OS-2111 */
int WINAPI SsmSetHangupReason(int ch,int nReason)
{
	BOOL nResult = TRUE;
#ifdef SHP_A3_TRACE
	
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetHangupReason(%d,%d): ", ch,nReason);
	
#endif
    if (!SsmApiIsOpen()) return -1;
	
    if (!ValidateAppCh(ch)) return -1;
	
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	
	if (pCh->nHwChType != SIP_CH)
	{
		nResult = FALSE;
	}
	else
	{
        if (nReason < 400 ||nReason > 606)//非4xx消息返回
        {
			nResult = FALSE;
        }
		else
		{
			pCh->HangupReason = nReason;
			pCh->nShaihaoResult = 0;
		}
	}
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (nResult) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
        else        DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }
#endif
    return nResult ? 0 : -1;
}
/* +++ end +++ 2012.10.22*/


int WINAPI SsmSetHangupReasonEx(int ch, int nReason,int nShaihaoResult)
{
	BOOL nResult = TRUE;
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetHangupReasonEx(%d,%d): ", ch, nReason);

#endif
	if (!SsmApiIsOpen()) return -1;

	if (!ValidateAppCh(ch)) return -1;

	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

	if (pCh->nHwChType != SIP_CH)
	{
		nResult = FALSE;
	}
	else
	{
		if (nReason < 400 || nReason > 606)//非4xx消息返回
		{
			nResult = FALSE;
		}
		else
		{
			pCh->HangupReason = nReason;
			pCh->nShaihaoResult = nShaihaoResult;
		}
	}
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg)
	{
		if (nResult) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
		else        DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
	}
#endif
	return nResult ? 0 : -1;
}

//*************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*************************************************************************
int WINAPI SsmHangup(int ch)
{
    BOOL bResult = FALSE;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmHangup(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case TUP_CH:

        if (!TupApiIsOpen()) return -1;

        if (0xffff == pCh->wCicIndex) return -1;

        bResult = TupHangup(TupCfg.pCicInfo + pCh->wCicIndex);
		HwDeActiveRtpSession(IP_BOARD_ID, pCh->nBCh+SGW_IP_CH_NUM);	//重建数字Term！
        break;

    case ISUP_CH:
        if (0xffff == pCh->wCicIndex) return -1;

        bResult = IsupHangup(IsupCfg.pCicInfo + pCh->wCicIndex);
		HwDeActiveRtpSession(IP_BOARD_ID, pCh->nBCh+SGW_IP_CH_NUM);	//重建数字Term！
        break;

    case ISDN_USER_CH:
        if (!ISDNApiIsOpen()) return -1;

        bResult = (ISDNHangup(USER_SIDE, ch) != -1);
		HwDeActiveRtpSession(IP_BOARD_ID, pCh->nBCh+SGW_IP_CH_NUM);	//重建数字Term！
        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return -1;

        bResult = (ISDNHangup(NET_SIDE, ch) != -1);
		HwDeActiveRtpSession(IP_BOARD_ID, pCh->nBCh+SGW_IP_CH_NUM);	//重建数字Term！
        break;

    case ANALOG_CH:
        bResult = AnalogHangup(pCh);

        break;

    case SS1_CH:
        bResult = SS1Hangup(pCh);
		if (bResult)	//1号信令特殊，SetKB之后马上挂机会导致发KB，等KD动作与重建term动作冲突！
		{
			HwDeActiveRtpSession(IP_BOARD_ID, pCh->nBCh + SGW_IP_CH_NUM);	//重建数字Term！
		}
        break;

    case EM_CH:   // added by LCL for support CAS, 2006.01.05
        bResult = EMHangup(pCh);

        break;

        //++START++ added by sniffxu for SHN Card and update by zyq 2007.10.15
    case SIP_CH:
        bResult = SipIcHangup(pCh);

        break;

        //++ END ++ added by sniffxu for SHN Card and update by zyq 2007.10.15
        //+++START+++ added by wza for voip-group-h323,2006.07.31
    case H323_CH:
        bResult = H323_DropCall(pCh, 0);

        break;

        //+++ END +++ added by wza for voip-group-h323,2006.07.31

	//added by fr for analog EM at 20110916
	case EMC_CH:
		bResult = EMCHangup(pCh);
		break;
    //end added by fr for analog EM at 20110916

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;

        wsprintf(szSsmErrMsg, "Error: Operation not supported! ch=%d", pCh->nAppCh);

        break;
    }

    pCh->BargeInOp.bIsNoSound=FALSE;
	pCh->BargeInOp.dwNoSoundCnt=0L;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (bResult) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
        else        DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

    }

#endif
    return bResult ? 0 : -1;
}

//+++start+++ added by xxb, for 西安德高-ISUP释放原因透传,2006.2.7
int WINAPI SsmHangupEx(int ch, UCHAR ucCauseVal)
{
    BOOL bResult = FALSE;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmHangupEx(%d, %x): ", ch, ucCauseVal);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case TUP_CH:

        if (!TupApiIsOpen()) return -1;

        if (0xffff == pCh->wCicIndex) return -1;

        bResult = TupHangup(TupCfg.pCicInfo + pCh->wCicIndex);

        break;

    case ISUP_CH:
        if (0xffff == pCh->wCicIndex) return -1;

        bResult = IsupHangupEx(IsupCfg.pCicInfo + pCh->wCicIndex, ucCauseVal);

        break;

    case ISDN_USER_CH:
        if (!ISDNApiIsOpen()) return -1;

        bResult = (ISDNHangup(USER_SIDE, ch) != -1);

        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return -1;

        bResult = (ISDNHangup(NET_SIDE, ch) != -1);

        break;

    case ANALOG_CH:
        bResult = AnalogHangup(pCh);

        break;

    case SS1_CH:
        bResult = SS1Hangup(pCh);

        break;

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Error: Operation not supported! ch=%d", pCh->nAppCh);
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowError();
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        break;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (bResult) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
        else        DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

    }

#endif
    return bResult ? 0 : -1;
}

//+++end+++ added by xxb, for 051220-bug-西安德高-ISUP释放原因透传,2006.2.7

//*************************************************************************
//PARAMETERS:
// wSearchMode: specifing type of channel to search for an idle channel
//     bit1 bit0  bit_x=1: search; =0: ignore
//     SS1_Ch ANALOG_CH
// dwPrecedence: reserve, should be set to 0.
//RETURN:
// -1:  error occured
// >=0: idle channel found to callout
//*************************************************************************
int WINAPI SsmSearchIdleCallOutCh(WORD wSearchMode, DWORD dwPrecedence)
{
    PCH_INFO pCh;
    PCALL_OP p;
    int i, ch, nResult; //changed position by wangjiang 2002.4.2
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSearchIdleCallOutCh(%d, %ld): ", wSearchMode, dwPrecedence);

#endif
    if (!SsmApiIsOpen()) return -1;

	u_short usFrom,usTo;
	usFrom = dwPrecedence;
	usTo   = dwPrecedence>>16;

    //++START++ appended by cxg, 2002.08.12
    if (
        (wSearchMode&0x400) && bOpenIsupApi && (nResult = IsupSearchIdleCalloutCh(4 , dwPrecedence)) != -1 ||  //added by jyp for sc-1472 对指定pcm搜索空闲通道,2008-8-15
        (wSearchMode & 0x80) && bOpenIsupApi && (nResult = IsupSearchIdleCalloutCh(3 , dwPrecedence)) != -1 ||
        (wSearchMode & 0x20) && bOpenIsupApi && (nResult = IsupSearchIdleCalloutCh(2)) != -1 ||
		(wSearchMode & 0x2000) && bOpenIsupApi && (nResult = IsupSearchIdleCalloutCh(5,dwPrecedence)) != -1  	//added by ym for OS-5969 增加PCM中继 指定通道范围进行空闲通道搜索 2015/1/7
    )
    {
        PISUPCIC_INFO pIsupCic = IsupCfg.pCicInfo + nResult;
        nResult = pIsupCic->pCh->nAppCh;
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowINT(nResult);

#endif
        return nResult;
    }
    else if (
        (wSearchMode&0x400) && bOpenTupApi  && (nResult = TupSearchIdleCalloutCh(4 , dwPrecedence)) != -1 ||  // search Idle ch in TUP CallOut channel of LinkSet added by jyp for sc-1472 对指定pcm搜索空闲通道,2008-8-15
        (wSearchMode & 0x40) && bOpenTupApi  && (nResult = TupSearchIdleCalloutCh(3 , dwPrecedence)) != -1 ||    // search Idle ch in TUP CallOut channel of LinkSet
        (wSearchMode & 0x04) && bOpenTupApi  && (nResult = TupSearchIdleCalloutCh(2)) != -1  ||// search in TUP CallOut channel
		(wSearchMode & 0x2000) && bOpenTupApi && (nResult = TupSearchIdleCalloutCh(5,dwPrecedence)) != -1 //added by ym for OS-5969 增加PCM中继 指定通道范围进行空闲通道搜索 2015/1/7
    )
    {
        PCIC_INFO pTupCic = TupCfg.pCicInfo + nResult;
        nResult = pTupCic->pCh->nAppCh;
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowINT(nResult);

#endif
        return nResult;
    }
    else if (	//在指定ISDN PCM中搜索,先搜索USER
        (wSearchMode&0x800) && bOpenISDNApi && (nResult = ISDNSearchIdleCalloutCh(USER_SIDE,dwPrecedence,SEARCH_SPECIFIEDPCM)) != -1 )
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowINT(nResult);

#endif
        return nResult;
    }
    else if (	//在指定ISDN PCM中搜索,后搜索NET
        (wSearchMode&0x800) && bOpenISDNApi && (nResult = ISDNSearchIdleCalloutCh(NET_SIDE,dwPrecedence,SEARCH_SPECIFIEDPCM)) != -1 )
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowINT(nResult);

#endif
        return nResult;
    }
	/* +++ start +++ add by jince problem:OS-2163 
	修改原因:bit8==1&&bit11==1时候表示需要控制sip通道范围
	参数dwPrecedence的低16bit表示chfrom，高16bit表示chto
	*/
	//+++Start+++ added by xxj for OS-2863 指定通道区间搜索空闲呼出通道 2012.11.06
	else if ((wSearchMode & 0x1000) && bOpenISDNApi && (nResult = ISDNSearchIdleCalloutCh(NET_SIDE, dwPrecedence, SEARCH_CHSECTION)) != -1 || //Search Idle Ch in net Side
			(wSearchMode & 0x1000) && bOpenISDNApi && (nResult = ISDNSearchIdleCalloutCh(USER_SIDE, dwPrecedence, SEARCH_CHSECTION)) != -1 ||//Search Idle Ch in User Side
			(wSearchMode & 0x1000) && (nResult = SipIcSearchIdleCalloutChB(usFrom,usTo)) != -1 ||
			(wSearchMode & 0x2000) && bOpenISDNApi && (nResult = ISDNSearchIdleCalloutCh(NET_SIDE, dwPrecedence, SEARCH_CHSECTION)) != -1 ||
			(wSearchMode & 0x2000) && bOpenISDNApi && (nResult = ISDNSearchIdleCalloutCh(USER_SIDE, dwPrecedence, SEARCH_CHSECTION)) != -1 
			)
	{	
	#ifdef SHP_A3_TRACE

			if (Cfg.bApiDbg) DVApiShowINT(nResult);

	#endif
			return nResult;
		
	}
	//+++End+++ added by xxj for OS-2863 指定通道区间搜索空闲呼出通道 2012.11.06
    else if ((wSearchMode&0x10) && bOpenISDNApi && (nResult = ISDNSearchIdleCalloutCh(NET_SIDE)) != -1 || //Search Idle Ch in net in net Side
        (wSearchMode&0x10) && bOpenISDNApi && (nResult = ISDNSearchIdleCalloutCh(NET_SIDE)) != -1 || //Search Idle Ch in net Side
        (wSearchMode & 0x08) && bOpenISDNApi && (nResult = ISDNSearchIdleCalloutCh(USER_SIDE)) != -1 || //Search Idle Ch in User Side
        (wSearchMode & 0x02) && (nResult = SS1SearchIdleCallOutCh(dwPrecedence)) != -1   ||           // search in SS1 CallOut channel
		(wSearchMode & 0x2000) && (nResult = SS1SearchIdleCallOutChInRange(usFrom,usTo)) != -1)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowINT(nResult);

#endif
        return nResult;
    }

    //+++START+++ moved by jyp for 模拟卡IP卡同时存在不查找IP卡(SC-876) 2008.4.28
    //+++START+++ add by wza for voip-group-h323 , 2006.07.13
    else if ((wSearchMode&0x200) && (nResult = H323_SearchIdleCh()) != -1)  // search in H323 CallOut channel
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowINT(nResult);//added by tlg for ds-1802 2011.08.16

#endif
        return nResult;
    }

    //+++ END +++ add by wza for voip-group-h323 , 2006.07.13

    //++START++ added by sniffxu for SHN Card and update by zyq 2007.10.15
    else if ((wSearchMode&0x100) && (nResult = SipIcSearchIdleCalloutCh()) != -1)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowINT(nResult);//added by tlg for ds-1802 2011.08.16

#endif
        return nResult;
    }

    //++ END ++ added by sniffxu for SHN Card and update by zyq 2007.10.15
    //+++END+++ moved by jyp for 模拟卡IP卡同时存在不查找IP卡(SC-876) 2008.4.28
    else if (wSearchMode&0x01) // search in ANALOG CallOut channel
    {
        for (i = 0; i < Cfg.nTotalBoards; i++)
        {
            if (Board[i].nState != BS_USABLE) continue;

            for (ch = 0; ch < Board[i].nMaxBoardCh; ch++)
            {
                pCh = &Board[i].pCh[ch];
                p = pCh->pCallOp;//modify "CallOp." to "pCallOp->" by xxb, for new no voice res circuit,2005.07.28

                if (pCh->nHwChType != ANALOG_CH) continue;

                if (p->wCallStep == S_CALL_STANDBY)
                {
                    if (!ValidateAppCh(pCh->nAppCh)) continue;//added by jyp for SC-1192, 2008-7-9

#ifdef SHP_A3_TRACE
		/******added by tlg for nResult don't initization 2011 8 03********/
				nResult=pCh->nAppCh;
		/********end by tlg 2011 8 03******/
                   
					if (Cfg.bApiDbg) DVApiShowINT(nResult);

#endif
                    return pCh->nAppCh;
                }
            }
        }
    }

    //add by wangjiang 2002.10.24--------BEGIN
    wErrorCode = C_ERROR_IdleChNotFound;

    wsprintf(szSsmErrMsg, "return=ERROR: Invalid Parameter(%d, %d), or can not find Idle Ch!", wSearchMode, dwPrecedence);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return=ERROR: Invalid Parameter(%d, %d), or can not find Idle Ch!", wSearchMode, dwPrecedence);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    //add by wangjiang 2002.10.24--------End

    return -1;

    //++END++ appended by cxg, 2002.08.12
}

/* +++ start +++ add by jince problem:OS-1827 */
char *hName = NULL;
char *hValue = NULL;

int	WINAPI SsmSipMsgSetHeader(char* h_Name,char* h_Value)
{
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSipMsgSetHeader(%s, %s): ", h_Name, h_Value);
#endif

	if (!SsmApiIsOpen()) 
	{
#ifdef SHP_A3_TRACE
		DVApiShowError();
#endif
		return -1;
	};
	
	if (h_Name == NULL || h_Value == NULL)
	{
#ifdef SHP_A3_TRACE
		       DVApiShowError();
#endif
		return -1;
	}
	
	hName = (char *)malloc(256);
	if (hName == NULL)
	{
#ifdef SHP_A3_TRACE
		DVApiShowError();
#endif
		return -1;
	}
	else
	{
    	memset(hName,0,256);
	}
	
	hValue = (char *)malloc(256);
	if (hValue == NULL)
	{
#ifdef SHP_A3_TRACE
		DVApiShowError();
#endif
		return -1;
	} 
	else
	{
	    memset(hValue,0,256);
	}

    strcpy(hName,h_Name);
	strcpy(hValue,h_Value);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        DVApiShowOK();
    }
#endif

	return 0;
}
/* +++ end +++ */


int	WINAPI SsmSipMsgIpSideIfSendToneByFieldPEarlyMedia(int nCh, int *p18xCode)
{
	SipChannel *pstSipCh=NULL;
	int res;
	SipChMgrFindCh(g_pSipCardMgr->hChMgr, nCh, &pstSipCh);
	if (pstSipCh == NULL)
		return -1;
	CbSynSipCommonMutexLock(pstSipCh->pChanLock);
	//根据收到180或者183的情况，决定是否发生回铃音 DS-57785 
	res = pstSipCh->nIPSideSendTone;	
	if (p18xCode != NULL)
		*p18xCode = pstSipCh->n18xCode;
	CbSynSipCommonMutexUnLock(pstSipCh->pChanLock);
	return res;
}

int	WINAPI SsmSipMsgSetHeaderA(int nCh,char* h_Name,char* h_Value)
{
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSipMsgSetHeaderA(%d,%08x, %08x): ",nCh, h_Name, h_Value);
#endif
	
	if (!SsmApiIsOpen()) 
	{
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError();
#endif
		return -1;
	};
	int nResult;
	if(!ValidateAppCh(nCh)) return -1;
	
	PCH_INFO pCh = &Board[pAppCh[nCh].nBId].pCh[pAppCh[nCh].nBCh];
	
	if (pCh->nHwChType != SIP_CH)
	{
		wsprintf(szSsmErrMsg,"Channel[%d] is not a SIP Channel!!\n",nCh);
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError();
#endif
		return -1;
	}
	
	if (!h_Name&& !h_Value)
	{
		nResult = SipMsgSetHeader(nCh, h_Name, h_Value);
		
		if (nResult == 0)
		{
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowOK();
#endif
		}
		else
		{
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowError();
#endif
		}
	}
	else if (h_Name == NULL || h_Value == NULL || h_Name[0] == '\0' || h_Value[0] == '\0')
	{
#ifdef SHP_A3_TRACE
		DVApiShowError();
#endif
		return -1;
	}
	
	nResult = SipMsgSetHeader(nCh, h_Name, h_Value);
	
	if (nResult == 0)
	{
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowOK();
#endif
	}
	else
	{
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError();
#endif
	}
	return nResult;
}
/* +++ end +++ */

//*************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*************************************************************************
int WINAPI SsmAutoDial(int ch, LPCSTR szPhoNum)
{
    int nResult = -1;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmAutoDial(%d, %s): ", ch, szPhoNum);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;//modify "CallOp." to "pCallOp->" by xxb, for new no voice res circuit,2005.07.28
	if(NULL == szPhoNum)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "error  Phone numbe is NULL(ch=%d)", ch);
#ifdef SHP_A3_TRACE
		
        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
		
#endif
        return -1;
	}
    // 被叫号码长度检查
    int nPhoNumLen = strlen(szPhoNum);

	/* +++ start +++ add by jince,problem:OS-1564 ,修改原因：如果是sip通道增加被叫号码长度 */
	if(SIP_CH == pCh->nHwChType)
	{
	   if(nPhoNumLen == 0 || nPhoNumLen > 128)
	   {
		   wErrorCode = C_ERROR_INVALID_PARAMETER;
	       wsprintf(szSsmErrMsg, "error length of Phone number=%d", nPhoNumLen);
#ifdef SHP_A3_TRACE
	   if (Cfg.bApiDbg) DVApiShowError(ch);
#endif
           return -1;
	   }
	}
	/* +++ end +++ */
	/*+++start+++ modify by jince problem:OS-1564 问题5 应包含临界值 */
    else if (nPhoNumLen == 0 || nPhoNumLen > AutoDialBUFSIZE)
	/*+++ end +++*/
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "error length of Phone number=%d", nPhoNumLen);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    // 清空被叫号码缓冲区
    memset(p->szAutoDialBuf, 0, AutoDialBUFSIZE);
	char buff[256] = {0};

    switch (pCh->nHwChType)
    {
    case ANALOG_CH:

        if (!ValidateTxDtmfString(pCh, szPhoNum, nPhoNumLen)) return -1;

        nResult = AnalogChAutoDial(pCh, szPhoNum);

        break;

    case SS1_CH:
        if (!Ss1QueryOpAutoDial(pCh)) return -1;

        nResult = SS1AutoDial(pCh, szPhoNum);

        break;

    case TUP_CH:
        if (!TupApiIsOpen()) return -1;

        //nResult = TupAutoDial(pCh, szPhoNum);
        if (0xffff == pCh->wCicIndex) return -1;

        nResult = TupAutoDial(TupCfg.pCicInfo + pCh->wCicIndex, szPhoNum);

        break;

        //++Start++added by ouyang for isup,2003.9.20
    case ISUP_CH:
        // nResult = IsupAutoDial(pCh,szPhoNum);//masked by xxb, for new no voice res circuit,2005.07.28
        if (0xffff == pCh->wCicIndex) return -1;//added by xxb, for new no voice res circuit,2005.07.28

        nResult = IsupAutoDial(IsupCfg.pCicInfo + pCh->wCicIndex, szPhoNum);//added by xxb, for new no voice res circuit,2005.07.28

        break;

        //++End++added by ouyang for isup,2003.9.20

    case ISDN_USER_CH:
        if (!ISDNApiIsOpen()) return -1;

        nResult = ISDNAutoDial(USER_SIDE, ch, szPhoNum);

        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return -1;

        nResult = ISDNAutoDial(NET_SIDE, ch, szPhoNum);

        break;

        //+++START+++ added by LCL for support CAS, 2006.01.05
    case EM_CH:
        nResult = EMAutoDial(pCh, szPhoNum);

        break;

        //+++ END +++ added by LCL for support CAS, 2006.01.05
        //++START++ added by sniffxu for SHN Card and update by zyq 2007.10.15
    case SIP_CH:
		
		//sprintf(buff, "%s;user=phone", szPhoNum);
        nResult = SipIcAutoDial(pCh, szPhoNum);

        break;

        //++ END ++ added by sniffxu for SHN Card and update by zyq 2007.10.15
        //+++START+++ added by wza for voip-group-h323,2006.10.14
    case H323_CH:
        nResult = H323_MakeCall(pCh, szPhoNum);

        break;

        //+++ END +++ added by wza for voip-group-h323,2006.10.14


    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Error: Operation not supported! ch=%d", pCh->nAppCh);
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowError();
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        break;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (nResult == -1) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
        else              DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

//+++BEGIN+++ added by ouyang for 提供主叫限制,2004.03.16
//*************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*************************************************************************
int WINAPI SsmAutoDialEx(int ch, LPCSTR szPhoNum, int nParam)
{
    int nResult = -1;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmAutoDialEx(%d, %s, %d): ", ch, szPhoNum, nParam);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;//modify "CallOp." to "pCallOp->" by xxb, for new no voice res circuit,2005.07.28

    // 被叫号码长度检查
    int nPhoNumLen = strlen(szPhoNum);

    if (nPhoNumLen == 0 || nPhoNumLen >= AutoDialBUFSIZE)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "error length of Phone number=%d", nPhoNumLen);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }

    // 清空被叫号码缓冲区
    memset(p->szAutoDialBuf, 0, AutoDialBUFSIZE);

    switch (pCh->nHwChType)
    {
    case ANALOG_CH:

        if (!ValidateTxDtmfString(pCh, szPhoNum, nPhoNumLen)) return -1;

        nResult = AnalogChAutoDial(pCh, szPhoNum);

        break;

    case SS1_CH:
        if (!Ss1QueryOpAutoDial(pCh)) return -1;

        nResult = SS1AutoDial(pCh, szPhoNum);

        break;

    case TUP_CH:
        if (!TupApiIsOpen()) return -1;

        if (0xffff == pCh->wCicIndex) return -1;

        nResult = TupAutoDialEx(TupCfg.pCicInfo + pCh->wCicIndex, szPhoNum, nParam);

        break;

    case ISUP_CH:
        if (0xffff == pCh->wCicIndex) return -1; // modified by xxb, for new no voice res circuit,2005.07.28

        nResult = IsupAutoDial(IsupCfg.pCicInfo + pCh->wCicIndex, szPhoNum);//added by xxb, for new no voice res circuit,2005.07.28

        break;

    case ISDN_USER_CH:
        if (!ISDNApiIsOpen()) return -1;

        nResult = ISDNAutoDial(USER_SIDE, ch, szPhoNum);

        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return -1;

        nResult = ISDNAutoDial(NET_SIDE, ch, szPhoNum);

        break;
	case SIP_CH:
        nResult = SipIcAutoDialByRegId(pCh, szPhoNum, nParam);

		break;
    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;

        wsprintf(szSsmErrMsg, "Error: Operation not supported! ch=%d", pCh->nAppCh);

        break;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (nResult == -1) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
        else              DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

//+++END+++ added by ouyang for 提供主叫限制,2004.03.16

//*************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*************************************************************************
int WINAPI SsmAppendPhoNum(int ch, LPCSTR szPhoNum)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmAppendPhoNum(%d, %s): ", ch, szPhoNum);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;//modify "CallOp." to "pCallOp->" by xxb, for new no voice res circuit,2005.07.28

    int nPhoNumLen;

    switch (pCh->nHwChType)
    {
    case ANALOG_CH:
        nPhoNumLen = strlen(szPhoNum);

        if (!ValidateTxDtmfString(pCh, szPhoNum, nPhoNumLen)) return -1;

        if (p->wCallStep == S_CALL_ANALOG_TXPHONUM  || p->wCallStep == S_CALL_ANALOG_WAITDIALRESULT) //modified by wangjiang 2002.1.21
        {
            //+++start+++added by cxq for USB LoopTest,3.17
            ClearToneAnalyzeResult(pCh);
            CloseToneAnalyze(pCh, NULL);
            //+++End+++added by cxq for USB LoopTest,3.17

            WriteTxDtmfBuf(pCh, szPhoNum);
            StartATrkCalleeConnectAnalysis(pCh); //Added by xxb for 模拟电话线被叫摘机检测新算法,2003.2.27
        }
        else strcat(p->szAutoDialBuf, szPhoNum);

        break;

    case SS1_CH:
        if (!Ss1QueryOpAutoDial(pCh)) return -1;

        if (!SS1AppendPhoNum(pCh, szPhoNum)) return -1;

        break;

    case TUP_CH:
        if (!TupApiIsOpen()) return -1;

        // if(!TupAppendPhoNum(pCh, szPhoNum)) return -1;
        if (0xffff == pCh->wCicIndex) return -1;

        if (!TupAppendPhoNum(TupCfg.pCicInfo + pCh->wCicIndex, szPhoNum)) return -1;

        break;

        //++Start++added by ouyang for isup,2003.9.20
    case ISUP_CH:
        // if(!IsupAppendPhoNum(pCh, szPhoNum)) return -1;//masked by xxb, for new no voice res circuit,2005.07.28
        if (0xffff == pCh->wCicIndex) return -1;//added by xxb, for new no voice res circuit,2005.07.28

        if (!IsupAppendPhoNum(IsupCfg.pCicInfo + pCh->wCicIndex, szPhoNum)) return -1;//added by xxb, for new no voice res circuit,2005.07.28

        break;

        //++End++added by ouyang for isup,2003.9.20

        //add by wangjiang for ISDN 2002.3.7---begin
    case ISDN_USER_CH:
        if (!ISDNApiIsOpen()) return -1;

        if (ISDNAppendPhoNum(USER_SIDE, ch, szPhoNum) == -1)
		{
			#ifdef SHP_A3_TRACE
				if (Cfg.bApiDbg) DVApiShowError(ch);

			#endif
			return -1;
		}

        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return -1;

        if (ISDNAppendPhoNum(NET_SIDE, ch, szPhoNum) == -1)
		{
			#ifdef SHP_A3_TRACE
				if (Cfg.bApiDbg) DVApiShowError(ch);

			#endif
			return -1;
		}

        break;

        //add by wangjiang for ISDN 2002.3.7---end

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;

        wsprintf(szSsmErrMsg, "Error: Operation not supported! ch=%d", pCh->nAppCh);

#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}


//*************************************************************************
//RETURN:
// -1:      error occured
// 0=DIAL_STANDBY:   no AutoDial is in process
// 1=DIAL_DIALING:   dialing
// 2=DIAL_ECHOTONE:  ring echo detected, but dial process not finished
// 3=DIAL_NO_DIALTONE:  no dial tone found, dial process stopped
// 4=DIAL_BUSYTONE:  busy tone found, dial process stopped
// 5=DIAL_ECHO_NOVOICE: no voice found after ring echo, dial process stopped
// 6=DIAL_NOVOICE:   no voice found, dial process stopped
// 7=DIAL_VOICE:   remote pickuped because voice found, dial process stopped
// 8=DIAL_VOICEF1:   remote pickuped because voice F1 found, dial process stopped
// 9=DIAL_VOICEF2:   remote pickuped because voice F2 found, dial process stopped
// 10=DIAL_NOANSWER:  no answer, dial process stopped
// DIAL_FAILURE=11,
// DIAL_INVALID_PHONUM=12
//*************************************************************************
int WINAPI SsmChkAutoDial(int ch)
{
    int nResult ; //add by wangjiang 2002.5.18

    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmChkAutoDial(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    //add by wangjiang 2002.4.2-----begin
    //modify by JKS for 修正chkautodial 事件返回错误, 2005-09-02
    switch (pCh->nHwChType)
    {
	/*Add bi qiweiguang 增加对SIP呼叫状态的支持SC-1187 20081229*/
	case SIP_CH:
		nResult =(int) SipIcChkAutoDial(pCh);
        break;

    default:
        //modify "CallOp." to "pCallOp->" by xxb, for new no voice res circuit,2005.07.28
        nResult = (int) pCh->pCallOp->wAutoDialResult; //add by wangjiang 2002.5.18
    }

    //add by wangjiang 2002.4.2-----end

// return (int) pCh->CallOp.wAutoDialResult; // masked by cxg,02.20,2002 for API-DEBUG
//++++START++++ appended by cxg,02.20,2002 for API-DEBUG
// int nResult = (int) pCh->CallOp.wAutoDialResult; //masked by wangjiang 2002.5.18
#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmChkAutoDial != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmChkAutoDial = nResult;
        wsprintf(szDbgApi0, "return=(%d)", nResult);
        strcat(szDbgApi, szDbgApi0);
        CHKAUTODIAL_TO_STRING(nResult, szDbgApi0)
        strcat(szDbgApi, szDbgApi0);

        switch (nResult)
        {
        case DIAL_NOANSWER      :
        case DIAL_NO_DIALTONE   :
        case DIAL_BUSYTONE      :
        case DIAL_INVALID_PHONUM:
        case DIAL_FAILURE       :
            //modify "CallOp." to "pCallOp->" by xxb, for new no voice res circuit,2005.07.28
            wsprintf(szDbgApi0, "  Reason=(%d)", pCh->pCallOp->wAutoDialFailReason);
            strcat(szDbgApi, szDbgApi0);
            //modify "CallOp." to "pCallOp->" by xxb, for new no voice res circuit,2005.07.28
            AUTODIAOFAILUREREASON_TO_STRING(pCh->pCallOp->wAutoDialFailReason, szDbgApi0);
            strcat(szDbgApi, szDbgApi0);
            break;
        }

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return nResult;

//++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

int WINAPI SsmGetAutoDialFailureReason(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetAutoDialFailureReason(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    int nResult = (int) pCh->pCallOp->wAutoDialFailReason;//modify "CallOp." to "pCallOp->" by xxb, for new no voice res circuit,2005.07.28

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetAutoDialFailureReason != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetAutoDialFailureReason = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

int WINAPI SsmGetBlockReason(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetBlockReason(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    int nResult = (int) pCh->pCallOp->nBlockingReason;//modify "CallOp." to "pCallOp->" by xxb, for new no voice res circuit,2005.07.28

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetBlockReason != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetBlockReason = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

//参数说明：
// pdwBlockState(输出):
//    返回指定通道本地闭塞状态。对于7号信令，可能是下列值(比特)的组合：
//    BLOCK_TupRcvSGB  本通道因收到对端SGB群闭塞信号而闭塞
//    BLOCK_TupRcvHGB  本通道因收到对端HGB群闭塞信号而闭塞
//    BLOCK_TupRcvMGB  本通道因收到对端MGB群闭塞信号而闭塞
//    BLOCK_TupRcvBLO  本通道因收到对端BLO电路闭塞信号而闭塞
//    BLOCK_AppBlockCic 本通道因应用程序SsmBlockLocalCh()函数调用而闭塞
//    BLOCK_AppBlockPCM 本通道因应用程序SsmBlockLocalPCM()函数调用而闭塞
//函数返回：
// -1： 调用失败；
// 0：  调用成功；
//功能描述：
// 本函数取得指定通道的本地闭塞情况。当某通道由于收到对端闭塞信号时，通道在完成当前
// 接续后（如果由无）即转移到对端闭塞状态；如果是因为SsmBlockLocalCh()函数调用或
// SsmBlockLocalPCM()函数调用而闭塞则转移到本地闭塞状态。通道处于闭塞状态时，驱动程序
// 不再处理应用程序的呼出接续请求，但对来话进行正常的接续处理。
int WINAPI SsmQueryLocalChBlockState(int ch, PDWORD pdwBlockState)
{
    int result = -1;//added by sniffxu for SHN Card and update by zyq 2007.10.15
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmQueryLocalChBlockState(%d, 0x%08lx): ", ch, (unsigned long)pdwBlockState);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case TUP_CH:
        // *pdwBlockState = TupQueryLocalCircuitBlockState(pCh);

        if (0xffff == pCh->wCicIndex) return -1;

        *pdwBlockState = TupQueryLocalCircuitBlockState(TupCfg.pCicInfo + pCh->wCicIndex);

        break;

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;

        wsprintf(szSsmErrMsg, "Operation not supported! ch=%d", pCh->nAppCh);

#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
	if(Cfg.bApiDbg ) //&& pCh->dwSsmQueryLocalChBlockState!=(*pdwBlockState)) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->dwSsmQueryLocalChBlockState = (*pdwBlockState);
        wsprintf(szDbgApi0, "return=OK:  BlockState=0x%lx", *pdwBlockState);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
#endif
    return 0;
}

//函数功能：
// 闭塞指定的本地通道。当通道处于本地闭塞状态时，该通道的自动呼出功能将被自动关闭。
// 当满足下列条件时通道将处于闭塞状态：
// 1、应用程序成功调用本函数
// 2、驱动程序收到对端交换机的闭塞命令。对于中国7号信令，包括收到了BLO消息、
//    MGB、SGB、HGB电路群闭塞消息
//函数返回：
// -1： 调用失败；
// 0：  调用成功；
int WINAPI SsmBlockLocalCh(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmBlockLocalCh(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case TUP_CH:

        if (!TupApiIsOpen()) return -1;

        if (0xffff == pCh->wCicIndex) return -1;

        // if(TupBlockLocalCircuit(pCh) == -1)
        if (TupBlockLocalCircuit(TupCfg.pCicInfo + pCh->wCicIndex) == -1)
        {
#ifdef SHP_A3_TRACE

            if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
            return -1;
        }

        break;

        //add by wangjiang 2002.12.12-------begin
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen()) return -1;

        if (ISDNBlockLocalCh(USER_SIDE, ch) == -1)
        {
#ifdef SHP_A3_TRACE

            if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
            return -1;
        }

        break;

    case ISDN_NET_CH:

        if (!ISDNApiIsOpen()) return -1;

        if (ISDNBlockLocalCh(NET_SIDE, ch) == -1)
        {
#ifdef SHP_A3_TRACE

            if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
            return -1;
        }

        break;

        //add by wangjiang 2002.12.12-------end

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported! ch=%d", pCh->nAppCh);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//函数功能：
// 解除闭塞指定的本地通道。当本地通道处于本地闭塞状态时，该通道的自动呼出功能将被自动关闭。
//函数返回：
// -1： 调用失败；
// 0：  调用成功；
int WINAPI SsmUnblockLocalCh(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmUnblockLocalCh(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case TUP_CH:

        if (!TupApiIsOpen()) return -1;

        if (0xffff == pCh->wCicIndex) return -1;

        // if(TupUnblockLocalCircuit(pCh) == -1)
        if (TupUnblockLocalCircuit(TupCfg.pCicInfo + pCh->wCicIndex) == -1)
        {
#ifdef SHP_A3_TRACE

            if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
            return -1;
        }

        break;

        //add by wangjiang 2002.12.12-------begin
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen()) return -1;

        if (ISDNUnBlockLocalCh(USER_SIDE, ch) == -1)
        {
#ifdef SHP_A3_TRACE

            if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
            return -1;
        }

        break;

    case ISDN_NET_CH:

        if (!ISDNApiIsOpen()) return -1;

        if (ISDNUnBlockLocalCh(NET_SIDE, ch) == -1)
        {
#ifdef SHP_A3_TRACE

            if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
            return -1;
        }

        break;

        //add by wangjiang 2002.12.12-------end

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported! ch=%d", pCh->nAppCh);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}



//参数说明：
// pdwBlockState(输出):
//  返回指定通道本地闭塞状态。对于7号信令，可能是下列值(比特)的组合：
//  BLOCK_TupRcvSGB  本PCM因收到对端SGB群闭塞信号而闭塞
//  BLOCK_TupRcvHGB  本PCM因收到对端HGB群闭塞信号而闭塞
//  BLOCK_TupRcvMGB  本PCM因收到对端MGB群闭塞信号而闭塞
//  BLOCK_AppBlockPCM 本PCM因应用程序SsmBlockLocalPCM()函数调用而闭塞
//函数返回：
// -1： 调用失败；
// 0：  调用成功；
//功能描述：
// 本函数取得指定PCM链路的本地闭塞情况。
//
int WINAPI SsmQueryLocalPCMBlockState(int nLocalPcmNo, PDWORD pdwBlockState)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmQueryLocalPCMBlockState(%d, 0x%08lx): ", nLocalPcmNo, (unsigned long)pdwBlockState);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocalPcmNo)) return -1;

    PPCM_INFO p = &PcmInfo[nLocalPcmNo];

    switch (p->nSSx)
    {
    case 7:

        if (!TupApiIsOpen()) return -1;

        *pdwBlockState = TupQueryLocalPCMBlockState((UCHAR)nLocalPcmNo);

        break;

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;

        wsprintf(szSsmErrMsg, "Operation not supported!");

#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
	if(Cfg.bApiDbg ) //&& p->dwSsmQueryLocalPCMBlockState!=(*pdwBlockState)) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        p->dwSsmQueryLocalPCMBlockState = (*pdwBlockState);
        wsprintf(szDbgApi0, "return=OK:  BlockState=0x%lx", *pdwBlockState);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
#endif
    return 0;
}

int WINAPI SsmBlockLocalPCM(int nLocalPcmNo)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmBlockLocalPCM(%d): ", nLocalPcmNo);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocalPcmNo)) return -1;

    PPCM_INFO p = &PcmInfo[nLocalPcmNo];

    switch (p->nSSx)
    {
    case 7:

        if (!TupApiIsOpen()) return -1;

        if (TupBlockLocalPCM((UCHAR)nLocalPcmNo) == -1)
        {
#ifdef SHP_A3_TRACE

            if (Cfg.bApiDbg) DVApiShowError();

#endif
            return -1;
        }

        break;

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return 0;
}



int WINAPI SsmUnblockLocalPCM(int nLocalPcmNo)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmUnblockLocalPCM(%d): ", nLocalPcmNo);

#endif
    if (!SsmApiIsOpen()) return -1;

    PPCM_INFO p = &PcmInfo[nLocalPcmNo];

    switch (p->nSSx)
    {
    case 7:

        if (!TupApiIsOpen()) return -1;

        if (TupUnblockLocalPCM((UCHAR)nLocalPcmNo) == -1)
        {
#ifdef SHP_A3_TRACE

            if (Cfg.bApiDbg) DVApiShowError();

#endif
            return -1;
        }

        break;

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return 0;
}

int WINAPI SsmQueryOpBlockRemoteCh(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmQueryOpBlockRemoteCh(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    int nResult;

    switch (pCh->nHwChType)
    {
    case TUP_CH:
        nResult = TupApiIsOpen() ? 1 : 0;
		if (!nResult)
		{
			return 0;
		}
        break;

        //++Start++added by ouyang for isup,2003.9.20
    case ISUP_CH:
        nResult = bOpenIsupApi ? 1 : 0;
        break;
        //++End++added by ouyang for isup,2003.9.20

    default:
        nResult = 0;
        break;
    }

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmQueryOpBlockRemoteCh!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmQueryOpBlockRemoteCh = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}


int WINAPI SsmBlockRemoteCh(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmBlockRemoteCh(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case TUP_CH:

        if (!TupApiIsOpen()) return -1;

//  if(!ValidateMtp3Usable()) return -1; // masked by cxg for multi-DPC,2002.04.02
        if (0xffff == pCh->wCicIndex) return -1;

        // if(TupBlockRemoteCic(pCh) == -1)
        if (TupBlockRemoteCic(TupCfg.pCicInfo + pCh->wCicIndex) == -1)
        {
#ifdef SHP_A3_TRACE

            if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
            return -1;
        }

        break;

        //++Start++added by ouyang for isup,2003.9.20
    case ISUP_CH:

        if (!bOpenIsupApi) return -1;

        // if(IsupBlockRemoteCic(pCh) == -1) //masked by xxb, for new no voice res circuit,2005.07.28
        if (0xffff == pCh->wCicIndex) return -1;//added by xxb, for new no voice res circuit,2005.07.28

        if (IsupBlockRemoteCic(IsupCfg.pCicInfo + pCh->wCicIndex) == -1)//added by xxb, for new no voice res circuit,2005.07.28
        {
#ifdef SHP_A3_TRACE

            if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
            return -1;
        }

        break;

        //++End++added by ouyang for isup,2003.9.20

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

int WINAPI SsmUnblockRemoteCh(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmUnblockRemoteCh(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;
	
    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case TUP_CH:

        if (!TupApiIsOpen()) return -1;

//  if(!ValidateMtp3Usable()) return -1; // masked by cxg for multi-DPC,2002.04.02
        if (0xffff == pCh->wCicIndex) return -1;

        //if(TupUnblockRemoteCic(pCh) == -1)
        if (TupUnblockRemoteCic(TupCfg.pCicInfo + pCh->wCicIndex) == -1)
        {
#ifdef SHP_A3_TRACE

            if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
            return -1;
        }

        break;

        //++Start++added by ouyang for isup,2003.9.20
    case ISUP_CH:

        if (!bOpenIsupApi) return -1;

        // if(IsupUnblockRemoteCic(pCh) == -1) //masked by xxb, for new no voice res circuit,2005.07.28
        if (0xffff == pCh->wCicIndex) return -1;//added by xxb, for new no voice res circuit,2005.07.28

        if (IsupUnblockRemoteCic(IsupCfg.pCicInfo + pCh->wCicIndex) == -1)//added by xxb, for new no voice res circuit,2005.07.28
        {
#ifdef SHP_A3_TRACE

            if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
            return -1;
        }

        break;

        //++End++added by ouyang for isup,2003.9.20

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

int WINAPI SsmGetLocalChBlockStatus(int ch)
{
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetLocalChBlockStatus(%d): ", ch);
#endif

	if (!SsmApiIsOpen()) return -1;
    if (!ValidateAppCh(ch)) return -1;
    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
    int nResult;
	switch (pCh->nHwChType)
    {//ISUP only
    case ISUP_CH:
		if (!bOpenIsupApi) nResult = -1;
        if (0xffff == pCh->wCicIndex) return -1;//added by xxb, for new no voice res circuit,2005.07.28
        
		nResult = IsupGetLocalChBlockStatus(IsupCfg.pCicInfo + pCh->wCicIndex);
		break;
	case ISDN_USER_CH:
		if (!ISDNApiIsOpen()) return -1;
		nResult = ISDNGetLocalChBlockStatus(USER_SIDE,ch);
		break;
	case ISDN_NET_CH:
		if (!ISDNApiIsOpen()) return -1;
		nResult = ISDNGetLocalChBlockStatus(NET_SIDE,ch);
		break;
	default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported!");
        nResult = -1;
        break;
	}

	return nResult;
}

int WINAPI SsmLoopBackPCM(int nPcmNo, DWORD dwMode)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmLoopBackPCM(%d, %ld): ", nPcmNo, dwMode);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nPcmNo)) return -1;

    PPCM_INFO p = &PcmInfo[nPcmNo];
	HwSetLoopBack(p->nBId, nPcmNo,dwMode);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return 0;
}

int WINAPI SsmSetPTT(int nCh, int operation)
{
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetPTT(%d,%d): ", nCh,operation);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(nCh)) return -1;

    PCH_INFO pCh = &Board[pAppCh[nCh].nBId].pCh[pAppCh[nCh].nBCh];
	HwSetPTT(pCh->nBId, pCh->nBCh, operation);
    return 0;
}

int WINAPI SsmGetRTPLostPacket(u64 *pu64RTPData)
{
    memcpy(pu64RTPData,g_au64RtpLostFraction,sizeof(g_au64RtpLostFraction));
    return 0;
}

int WINAPI SsmGetRemoteChBlockStatus(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetRemoteChBlockStatus(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    int nResult;

    switch (pCh->nHwChType)
    {
    case TUP_CH:

        if (!TupApiIsOpen()) nResult = -1;
        else if (0xffff == pCh->wCicIndex) nResult = -1;
        else nResult = TupGetRemoteChBlockStatus(TupCfg.pCicInfo + pCh->wCicIndex);

        break;

        //++Start++added by ouyang for isup,2003.9.20
    case ISUP_CH:
        if (!bOpenIsupApi) nResult = -1;

        // nResult = IsupGetRemoteChBlockStatus(pCh); //masked by xxb, for new no voice res circuit,2005.07.28
        if (0xffff == pCh->wCicIndex) return -1;//added by xxb, for new no voice res circuit,2005.07.28

        nResult = IsupGetRemoteChBlockStatus(IsupCfg.pCicInfo + pCh->wCicIndex);//added by xxb, for new no voice res circuit,2005.07.28

        break;

        //++End++added by ouyang for isup,2003.9.20

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;

        wsprintf(szSsmErrMsg, "Operation not supported!");

        nResult = -1;

        break;
    }

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetRemoteChBlockStatus!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetRemoteChBlockStatus = nResult;

        if (nResult == -1) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
        else              DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

int WINAPI SsmBlockRemotePCM(int nLocalPcmNo, DWORD dwBlockMode)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmBlockRemotePCM(%d, %ld): ", nLocalPcmNo, dwBlockMode);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocalPcmNo)) return -1;

    PPCM_INFO p = &PcmInfo[nLocalPcmNo];

    switch (p->nSSx)
    {
    case 7:

        if (p->nSs7_XUP != 1) //added by ouyang for isup,2003.9.20
        {
            if (!TupApiIsOpen()) return -1;

            //  if(!ValidateMtp3Usable()) return -1; // masked by cxg for multi-DPC,2002.04.02
            if (TupBlockRemotePCM((UCHAR)nLocalPcmNo, dwBlockMode) == -1)
            {
#ifdef SHP_A3_TRACE

                if (Cfg.bApiDbg) DVApiShowError();

#endif
                return -1;
            }
        }

        //++Start++added by ouyang for isup,2003.9.20
        else
        {
            if (!bOpenIsupApi) return -1;

            if (IsupBlockRemotePCM((UCHAR)nLocalPcmNo, dwBlockMode) == -1)
            {
#ifdef SHP_A3_TRACE

                if (Cfg.bApiDbg) DVApiShowError();

#endif
                return -1;
            }
        }

        //++End++added by ouyang for isup,2003.9.20
        break;

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;

        wsprintf(szSsmErrMsg, "Operation not supported!");

#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return 0;
}

int WINAPI SsmUnblockRemotePCM(int nLocalPcmNo, DWORD dwUnblockMode)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmUnblockRemotePCM(%d, %ld): ", nLocalPcmNo, dwUnblockMode);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocalPcmNo)) return -1;

    PPCM_INFO p = &PcmInfo[nLocalPcmNo];

    switch (p->nSSx)
    {
    case 7:

        if (p->nSs7_XUP != 1) //added by ouyang for isup,2003.9.20
        {
            if (!TupApiIsOpen()) return -1;

            //  if(!ValidateMtp3Usable()) return -1;  // masked by cxg for multi-DPC,2002.04.02
            if (TupUnblockRemotePCM((UCHAR)nLocalPcmNo, dwUnblockMode) == -1)
            {
#ifdef SHP_A3_TRACE

                if (Cfg.bApiDbg) DVApiShowError();

#endif
                return -1;
            }
        }

        //++Start++added by ouyang for isup,2003.9.20
        else
        {
            if (!bOpenIsupApi) return -1;

            if (IsupUnblockRemotePCM((UCHAR)nLocalPcmNo, dwUnblockMode) == -1)
            {
#ifdef SHP_A3_TRACE

                if (Cfg.bApiDbg) DVApiShowError();

#endif
                return -1;
            }
        }

        //++End++added by ouyang for isup,2003.9.20
        break;

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;

        wsprintf(szSsmErrMsg, "Operation not supported!");

#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return 0;
}

int WINAPI SsmGetRemotePCMBlockStatus(int nLocalPcmNo, DWORD dwBlockMode)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetRemotePCMBlockStatus(%d, %ld): ", nLocalPcmNo, dwBlockMode);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocalPcmNo)) return -1;

    int nResult;

    PPCM_INFO p = &PcmInfo[nLocalPcmNo];

    switch (p->nSSx)
    {
    case 7:

        if (p->nSs7_XUP != 1)
        {
            if (!TupApiIsOpen()) return -1;

            nResult = TupGetRemotePCMBlockStatus((UCHAR)nLocalPcmNo, dwBlockMode);

#ifdef SHP_A3_TRACE
			if(Cfg.bApiDbg ) //&& p->nSsmGetRemotePCMBlockStatus!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
            {
                p->nSsmGetRemotePCMBlockStatus = nResult;
                DVApiShowINT(nResult);
            }

#endif
        }

        //+++start+++ added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.24
        else
        {
            if (!bOpenIsupApi) return -1;

            nResult = IsupGetRemotePCMBlockStatus((UCHAR)nLocalPcmNo, dwBlockMode);

#ifdef SHP_A3_TRACE
			if(Cfg.bApiDbg) // && p->nSsmGetRemotePCMBlockStatus!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
            {
                p->nSsmGetRemotePCMBlockStatus = nResult;
                DVApiShowINT(nResult);
            }

#endif
        }

        //+++ end +++ added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.24
        return nResult;

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;

        wsprintf(szSsmErrMsg, "Operation not supported!");

#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return -1;
    }
}



//RETURN:
// -1: error occured
// 0: standby(hangup) state
// 1: pickuped state
// 2: ringing state, waiting pickup
// 3: talking state
// 4: waiting for dial tone state
// 5: dialing state
// 6: waiting for dial result state
// 7: pending state
// 8: off-line state(REC_CH only)
int WINAPI SsmGetChState(int ch)
{
    int nResult; //add by wangjiang 2002.5.19
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetChState(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    //+++START+++ added by LCL for 大容量坐席卡与60路复接卡一起使用时检测不到摘机. 2005.08.23
    if (Board[pAppCh[ch].nBId].bRunAsSpy)
    {
        //+++ END +++ added by LCL for 大容量坐席卡与60路复接卡一起使用时检测不到摘机. 2005.08.23
        //add by Jk Shi for 监控状态输出, 2004-10-22, begin
        int nPcmTmp = -1, nCic = -1, nSpySts = -1;
		int nCicResult=-1;
        //Board[pAppCh[ch].nBId].BChInPcm = HwGetCardType(pAppCh[ch].nBId) ? 23 : 30;  //added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14

        if (IsSpyPcm(pAppCh[ch].nLogicPcm, &nPcmTmp))
        {
            // nCicTmp=nPcmTmp*30 +(ch % 30) ;
            //nCicTmp = Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh].nSpyPcm * Board[pAppCh[ch].nBId].BChInPcm + Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh].nSpyCic;   //modified by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
			//same as SC-4028
			for (nCic=0;nCic<SpyInfo.nMaxSpyCIC;nCic++)
			{
				int nSpyCic = pAppSpyCIC[nCic].nSpyCic;
				int nSpyPcm = pAppSpyCIC[nCic].nSpyPcm;
				
				PSPYPCMINFO pS = &pSpyPCMInfo[nSpyPcm];
				
				PSPYCICINFO pSpyCicInfo = &pS->SpyCICInfo[nSpyCic];
				if(pSpyCicInfo->pCh[0]->nAppCh == ch 
					||pSpyCicInfo->pCh[1]->nAppCh == ch)
				{
					nCicResult=nCic;
					break;
				}
			}
			//end SC-4028

            if (Spy_ValidateCic(nCicResult))
            {
                nSpySts = Spy_GetState(nCicResult);
                return nSpySts;
            }
        }
        //add by Jk Shi for 监控状态输出, 2004-10-22, end
    }//added by LCL for 大容量坐席卡与60路复接卡一起使用时检测不到摘机. 2005.08.23

    nResult = GetChState(pCh);

// return GetChState(pCh); // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
// int nResult = GetChState(pCh); //masked by wangjiang 2002.5.19
#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetChState!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetChState = nResult;

        wsprintf(szDbgApi0, "return=(%d)", nResult);
        strcat(szDbgApi, szDbgApi0);
//  CHSTATE_TO_STRING(nResult, szDbgApi0); //masked by cxg,2002.08.16
        ChStateToS(nResult, szDbgApi0);   //masked by cxg,2002.08.16
        strcat(szDbgApi, szDbgApi0);

        if (nResult == S_CALL_PENDING)
        {
            //modify "CallOp." to "pCallOp->" by xxb, for new no voice res circuit,2005.07.28
            wsprintf(szDbgApi0, "  Reason=(%d)", pCh->pCallOp->nPendingReason);
            strcat(szDbgApi, szDbgApi0);
            //modify "CallOp." to "pcallOp->" by xxb, for new no voice res circuit,2005.07.28
            PENDINGREASON_TO_STRING(pCh->pCallOp->nPendingReason, szDbgApi0);
            strcat(szDbgApi, szDbgApi0);
        }

        OutputDbgviewMsg(ch, szDbgApi); //added by xxh for write api to log, 2006.9.21

        //OutputDebugString(szDbgApi);//masked by xxh for write api to log, 2006.9.21
    }

#endif
    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

int WINAPI SsmGetChStateEx(int ch,PSTATEEX pStateEx)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetChStateEx(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];


	if (NULL == pStateEx)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "Invalid parameter : pStateEx is Null!");
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError(ch);
#endif
		return  -1;
	}

	int nStatus=-1;

	//check if it record status
	if (QueryOpRec(pCh))	//enable record.
	{
		nStatus = pCh->RecOp.nEndReason;
		if (nStatus == 0)	//recording status
		{
			pStateEx->dwBytesRecorded=HwGetRecordedLen(pCh->nBId, pCh->nBCh);
			pStateEx->dwBytesPlayed=pCh->PlayOp.dwDataPlayed;
			pStateEx->dwBytesProcessed=HwGetRecordedLen(pCh->nBId, pCh->nBCh);
			pStateEx->nStateEx=S_EX_RECORDING;
#ifdef SHP_A3_TRACE
			if(Cfg.bApiDbg )
			{
				wsprintf(szDbgApi0, "return=(%d)", 0);
				strcat(szDbgApi, szDbgApi0);
				OutputDbgviewMsg(ch, szDbgApi); //added by xxh for write api to log, 2006.9.21
			}	
#endif
			return 0;
		}
	}

	//checking play
    if (QueryOpPlay(pCh))
	{
		nStatus = pCh->PlayOp.nEndReason;
		if (nStatus == 0)	//playing status
		{
			pStateEx->dwBytesRecorded=HwGetRecordedLen(pCh->nBId, pCh->nBCh);
			pStateEx->dwBytesPlayed=pCh->PlayOp.dwDataPlayed;
			pStateEx->dwBytesProcessed=pCh->PlayOp.dwDataPlayed;
			pStateEx->nStateEx=S_EX_PLAYING;
#ifdef SHP_A3_TRACE
			if(Cfg.bApiDbg )
			{
				wsprintf(szDbgApi0, "return=(%d)", 0);
				strcat(szDbgApi, szDbgApi0);
				OutputDbgviewMsg(ch, szDbgApi); //added by xxh for write api to log, 2006.9.21
			}	
#endif
			return 0;
		}
	}

	//getting dtmf
    if (QueryOpRxDtmf(pCh))
	{
		nStatus = pCh->RxDtmfOp.wWaitDtmfResult;
		if (nStatus == 0)	//checking dtmf status
		{
			pStateEx->nStateEx=S_EX_GETTINGDIGITS;
			pStateEx->dwBytesPlayed=pCh->PlayOp.dwDataPlayed;
			pStateEx->dwBytesRecorded=HwGetRecordedLen(pCh->nBId, pCh->nBCh);
#ifdef SHP_A3_TRACE
			if(Cfg.bApiDbg )
			{
				wsprintf(szDbgApi0, "return=(%d)", 0);
				strcat(szDbgApi, szDbgApi0);
				OutputDbgviewMsg(ch, szDbgApi); //added by xxh for write api to log, 2006.9.21
			}	
#endif
			return 0;
		}
	}

	
    if (QueryOpSendTone(pCh))
	{
		nStatus = pCh->nSendingToneType;
		if (nStatus != NULL_TONE)	//checking send tone status
		{
			pStateEx->nStateEx=S_EX_PLAYTONE;
			pStateEx->dwBytesPlayed=pCh->PlayOp.dwDataPlayed;
			pStateEx->dwBytesRecorded=HwGetRecordedLen(pCh->nBId, pCh->nBCh);
#ifdef SHP_A3_TRACE
			if(Cfg.bApiDbg )
			{
				wsprintf(szDbgApi0, "return=(%d)", 0);
				strcat(szDbgApi, szDbgApi0);
				OutputDbgviewMsg(ch, szDbgApi); //added by xxh for write api to log, 2006.9.21
			}	
#endif
			return 0;
		}

	}

	if (pCh->nHwChType == REC_CH)	//预录音，仅录音通道支持
	{
		nStatus = pCh->RecMdlOp.bIsPrerecording;
		if (nStatus)	//checking if pre recording
		{
			pStateEx->nStateEx=S_EX_PRERECORDING;
			pStateEx->dwBytesPlayed=pCh->PlayOp.dwDataPlayed;
			pStateEx->dwBytesRecorded=HwGetRecordedLen(pCh->nBId, pCh->nBCh);
#ifdef SHP_A3_TRACE
			if(Cfg.bApiDbg )
			{
				wsprintf(szDbgApi0, "return=(%d)", 0);
				strcat(szDbgApi, szDbgApi0);
				OutputDbgviewMsg(ch, szDbgApi); //added by xxh for write api to log, 2006.9.21
			}	
#endif
			return 0;
		}

	}
	
	nStatus = pCh->pCallOp->wAutoDialResult;
	if (nStatus == DIAL_DIALING
		|| nStatus == DIAL_ECHOTONE
		)	//checking if in autodial
	{
		pStateEx->nStateEx=S_EX_DIALING;
		pStateEx->dwBytesPlayed=pCh->PlayOp.dwDataPlayed;
		pStateEx->dwBytesRecorded=HwGetRecordedLen(pCh->nBId, pCh->nBCh);
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg )
		{
			wsprintf(szDbgApi0, "return=(%d)", 0);
			strcat(szDbgApi, szDbgApi0);
			OutputDbgviewMsg(ch, szDbgApi); //added by xxh for write api to log, 2006.9.21
		}	
#endif
		return 0;
	}


	nStatus = pCh->pCallOp->wCallStep;
	if (nStatus == S_CALL_UNAVAILABLE)
	{
		pStateEx->nStateEx=S_EX_NOTOPEND;
		pStateEx->dwBytesPlayed=pCh->PlayOp.dwDataPlayed;
		pStateEx->dwBytesRecorded=HwGetRecordedLen(pCh->nBId, pCh->nBCh);
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg )
		{
			wsprintf(szDbgApi0, "return=(%d)", 0);
			strcat(szDbgApi, szDbgApi0);
			OutputDbgviewMsg(ch, szDbgApi); //added by xxh for write api to log, 2006.9.21
		}	
#endif
		return 0;
	}

	
	nStatus = pCh->pCallOp->wCallStep;
	if (nStatus == S_CALL_OFFLINE)
	{
		pStateEx->nStateEx=S_EX_OFFLINE;
		pStateEx->dwBytesPlayed=pCh->PlayOp.dwDataPlayed;
		pStateEx->dwBytesRecorded=HwGetRecordedLen(pCh->nBId, pCh->nBCh);
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg )
		{
			wsprintf(szDbgApi0, "return=(%d)", 0);
			strcat(szDbgApi, szDbgApi0);
			OutputDbgviewMsg(ch, szDbgApi); //added by xxh for write api to log, 2006.9.21
		}	
#endif
		return 0;
	}



	pStateEx->nStateEx=S_EX_IDLE;	//last is idle
	pStateEx->dwBytesPlayed=pCh->PlayOp.dwDataPlayed;
	pStateEx->dwBytesRecorded=HwGetRecordedLen(pCh->nBId, pCh->nBCh);
#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg )
	{
		wsprintf(szDbgApi0, "return=(%d)", 0);
		strcat(szDbgApi, szDbgApi0);
		OutputDbgviewMsg(ch, szDbgApi); //added by xxh for write api to log, 2006.9.21
	}	
#endif
	return 0;

}


LONG WINAPI SsmGetChStateKeepTime(int ch)
{
    PCALL_OP p;
    LONG lResult;

    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetChStateKeepTime(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1L;

    if (!ValidateAppCh(ch)) return -1L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    p = pCh->pCallOp;//modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28

    //add by wangjiang for ISDN 2002.3.9---begin
    switch (pCh->nHwChType)
    {
	case SIP_CH:
	case H323_CH:
	case MEDIA_CH:
		{

			wErrorCode = C_ERROR_UNSUPPORTED_OP;
			/* +++ start +++ add by jince problem: problem:Q5315-32 问题5 日志显示不正常*/
			memset(szSsmErrMsg,0,sizeof(szSsmErrMsg));
			/* +++ edn +++ */
			wsprintf(szSsmErrMsg, "IP Channel Not Supported!");
	#ifdef SHP_A3_TRACE
			
			if (Cfg.bApiDbg) DVApiShowError(ch);
			
	#endif
			return  -1;
		}
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen()) return -1;

        lResult = (LONG) ISDNGetChStateKeepTime(USER_SIDE, ch);

        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return -1;

        lResult = (LONG) ISDNGetChStateKeepTime(NET_SIDE, ch);

        break;

    default:
        lResult = (LONG)p->dwTimeCnt * 8L; //add by wangjiang 2002.5.l9
    }

    //add by wangjiang for ISDN 2002.3.9---end


// return (LONG)p->dwTimeCnt*8L; // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
// lResult = (LONG)p->dwTimeCnt*8L; //masked by wangjiang 2002.5.19
#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg && Cfg.bMask_SsmGetChStateKeepTime ) //&& pCh->lSsmGetChStateKeepTime!=lResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->lSsmGetChStateKeepTime = lResult;
        DVApiShowDWORD(ch, (DWORD)lResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return lResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

int WINAPI SsmGetPendingReason(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetPendingReason(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;//modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28

    if (p->wCallStep != S_CALL_PENDING && p->wCallStep != S_CALL_Ss1InWaitFwdStop && p->wCallStep != S_CALL_Ss1InWaitPhoNum)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "channel is not in PENDING state!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

// return p->nPendingReason; // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
	if(SIP_CH == pCh->nHwChType)
	{
		p->nPendingReason = SipGetPendingReason(ch);
	}
	else
	{
		pCh->nSsmGetPendingReason = p->nPendingReason;
	}
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetPendingReason!=p->nPendingReason) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {

#ifdef SHP_A3_TRACE
        wsprintf(szDbgApi0, "return=(%d)", p->nPendingReason);
        strcat(szDbgApi, szDbgApi0);
        //modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28
        PENDINGREASON_TO_STRING(pCh->pCallOp->nPendingReason, szDbgApi0);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return p->nPendingReason;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

//PARAMETERS:
// bEnAutoCall： 自动接续使能标志。=TRUE：允许；=FALSE：禁止
// nDirection:  通道中继方向。=0：入中继；=1：出中继; =2：入中继/出中继
int WINAPI SsmSetAutoCallDirection(int ch, BOOL bEnAutoCall, int nDirection)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetAutoCallDirection(%d, %d, %d): ", ch, (int)bEnAutoCall, nDirection);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    int   nResult;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;//modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28

    switch (pCh->nHwChType)
    {
    case SS1_CH:
        nResult = SS1SetAutoCallDirection(pCh, bEnAutoCall, nDirection);
        break;

    case TUP_CH:
        // nResult = TupSetAutoCallDirection(pCh, bEnAutoCall, nDirection);

        if (0xffff == pCh->wCicIndex) return -1;

        nResult = TupSetAutoCallDirection(TupCfg.pCicInfo + pCh->wCicIndex, bEnAutoCall, nDirection);

        break;

    case ISUP_CH:
        if (0xffff == pCh->wCicIndex) return -1;

        return 0;

    case ISDN_USER_CH:
        if (!ISDNApiIsOpen()) return -1;

        nResult = ISDNSetAutoCallDirection(USER_SIDE, ch, nDirection);

        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return -1;

        nResult = ISDNSetAutoCallDirection(NET_SIDE, ch, nDirection);
		break;
	case SIP_CH:
		nResult = SipSetChCallDirection(ch,nDirection);
        break;

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;

        wsprintf(szSsmErrMsg, "operation not supported! ch=%d", ch);

        nResult = -1;

        break;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (nResult == -1) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
        else     DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

//PARAMETERS:
// pnDirection: 返回通道中继方向。=0：入中继；=1：出中继; =2：入中继/出中继
//RETURN:
// -1： 调用失败
// 0:  禁止自动接续。
// 1：  允许自动接续
int WINAPI SsmGetAutoCallDirection(int ch, int* pnDirection)
{
    int nBId;
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetAutoCallDirection(%d, 0x%08lx): ", ch, (unsigned long)pnDirection);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;//modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28

    int nResult;

    switch (pCh->nHwChType)
    {
    case SS1_CH:
        nResult = SS1GetAutoCallDirection(pCh, pnDirection);
        break;

    case TUP_CH:

        if (Board[pAppCh[ch].nBId].bRunAsSpy)
        {
            *pnDirection = 3;
            return 0;
        }

        if (0xffff == pCh->wCicIndex) return -1;

        nResult = TupGetAutoCallDirection(TupCfg.pCicInfo + pCh->wCicIndex, pnDirection);

        break;

        //++Start++added by ouyang for isup,2003.9.20
    case ISUP_CH:
        *pnDirection = 2;

        nResult = 1;

        break;

        //++End++added by ouyang for isup,2003.9.20

    case ANALOG_CH:
        *pnDirection = 2;

        nResult = 1;

        break;

        //Add by wangjiang for ISDN 2002.3.11----begin
    case ISDN_USER_CH:
        //++ add by Jk Shi for SpyMode 2003.10.9, CH State is identify(SSxSpy)
        nBId = pAppCh[ch].nBId;

        if (Board[nBId].bRunAsSpy)
        {
            *pnDirection = 3;
            nResult = 0;
        }  //++ add by Jk Shi for SpyMode 2003.10.9, end
        else
        {
            if (!ISDNApiIsOpen()) return -1;

            nResult = ISDNGetAutoCallDirection(USER_SIDE, ch, pnDirection);
        }

        break;

    case ISDN_NET_CH:
        //++ add by Jk Shi for SpyMode 2003.10.9, CH State is identify(SSxSpy)
        nBId = pAppCh[ch].nBId;

        if (Board[nBId].bRunAsSpy)
        {
            *pnDirection = 3;
            nResult = 0;
        }  //++ add by Jk Shi for SpyMode 2003.10.9, end
        else
        {
            if (!ISDNApiIsOpen()) return -1;

            nResult = ISDNGetAutoCallDirection(NET_SIDE, ch, pnDirection);
        }

        break;
   case SIP_CH:
	nResult = SipGetChCallDirection(ch, pnDirection);
	break;

        //Add by wangjiang for ISDN 2002.3.11----end

	//start added by fr for EMC at 2011.10.24
   case EMC_CH:
   //case EMV_CH:
        *pnDirection = 2;
        nResult = 1;
        break;
		//end added by fr for EMC at 2011.10.24
    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported!");
        nResult = -1;
        break;
    }

    if (nResult == -1)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nTemp = (nResult << 4) + (*pnDirection);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetAutoCallDirection!=nTemp) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetAutoCallDirection = nTemp;
        wsprintf(szDbgApi0, "return=OK:  AutoCallDirection=%d", *pnDirection);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
    return nResult;
}



//RETURN:
// -1:  error occured.
// >=0: length of received phone number
int WINAPI SsmGetPhoNumLen(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetPhoNumLen(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;//modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28

    //add by wangjiang for ISDN 2002.3.11---begin
    switch (pCh->nHwChType)
    {
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen()) return -1;

        p->nRxPhoNumPos = ISDNGetPhoNumLen(USER_SIDE, ch); //changed by wangjiang 2002.5.19

        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return -1;

        p->nRxPhoNumPos = ISDNGetPhoNumLen(NET_SIDE, ch);  //changed by wangjiang 2002.5.19

        break;

        //++START++ added by sniffxu for SHN Card and update by zyq 2007.10.15
    case SIP_CH:
        p->nRxPhoNumPos = SipIcGetPhoNumLen(pCh);

        break;

        //++ END ++ added by sniffxu for SHN Card and update by zyq 2007.10.15

    }

    //add by wangjiang for ISDN 2002.3.11----end
#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetPhoNumLen!=p->nRxPhoNumPos) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetPhoNumLen = p->nRxPhoNumPos;
        DVApiShowINT(ch, p->nRxPhoNumPos);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return p->nRxPhoNumPos;
}

//RETURN:
// -1:  error occured.
// >=0: length of received phone number
int WINAPI SsmGetPhoNumStr(int ch, LPSTR pszPhoNum)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetPhoNumStr(%d, 0x%08lx): ", ch, (unsigned long)pszPhoNum);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

	if (pszPhoNum==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pszPhoNum is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;//modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28

    //add by wangjiang for ISDN 2002.3.11---begin
    switch (pCh->nHwChType)
    {
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen()) return -1;

        p->nRxPhoNumPos = ISDNGetPhoNumStr(USER_SIDE, ch, pszPhoNum); //changed by wangjiang 2002.5.19

        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return -1;

        p->nRxPhoNumPos = ISDNGetPhoNumStr(NET_SIDE, ch, pszPhoNum);  //changed by wangjiang 2002.5.19

        break;

        //+++Start+++added by wza for voip-group-h323 ,2006.08.30
    case H323_CH:
        p->nRxPhoNumPos = H323_GetPhoNumStr(pCh, pszPhoNum);

        break;

        //+++ End +++added by wza for voip-group-h323 ,2006.08.30
        //++START++ added by sniffxu for SHN Card and update by zyq 2007.10.15
    case SIP_CH:
        p->nRxPhoNumPos = SipIcGetPhoNumStr(pCh, pszPhoNum);

        break;

        //++ END ++ added by sniffxu for SHN Card and update by zyq 2007.10.15

    default:
        strncpy(pszPhoNum, p->pcRxPhoNumBuf, p->nRxPhoNumPos); //add by wangjiang 2002.5.29

        pszPhoNum[p->nRxPhoNumPos] = '\0';      //add by wangjiang 2002.5.29
    }

    //add by wangjiang for ISDN 2002.3.11----end


#ifdef SHP_A3_TRACE
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetPhoNumStr!=p->nRxPhoNumPos) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetPhoNumStr = p->nRxPhoNumPos;

        if (p->nRxPhoNumPos > 0)
            wsprintf(szDbgApi0, "return=%d:  received phone-number=%s", p->nRxPhoNumPos, pszPhoNum);
        else
            wsprintf(szDbgApi0, "return=%d", p->nRxPhoNumPos);

        strcat(szDbgApi, szDbgApi0);

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
#endif
    return p->nRxPhoNumPos;
}

char* WINAPI SsmGetPhoNumStrA(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetPhoNumStrA(%d, 0x%08lx): ", ch);

#endif
    if (!SsmApiIsOpen()) return NULL;

    if (!ValidateAppCh(ch)) return NULL;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;//modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28

    //add by wangjiang for ISDN 2002.3.11---begin
    switch (pCh->nHwChType)
    {
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen()) return NULL;

        p->nRxPhoNumPos = ISDNGetPhoNumStr(USER_SIDE, ch, p->pcRxPhoNumBuf); //changed by wangjiang 2002.5.19

        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return NULL;

        p->nRxPhoNumPos = ISDNGetPhoNumStr(NET_SIDE, ch, p->pcRxPhoNumBuf); //changed by wangjiang 2002.5.19

        break;

    default:
        break;

    }

    p->pcRxPhoNumBuf[p->nRxPhoNumPos] = '\0';      //add by wangjiang 2002.5.29

    //add by wangjiang for ISDN 2002.3.11----end
#ifdef SHP_A3_TRACE
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG

	if(Cfg.bApiDbg ) //&& pCh->nSsmGetPhoNumStr!=p->nRxPhoNumPos) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetPhoNumStr = p->nRxPhoNumPos;

        if (p->nRxPhoNumPos > 0)
            wsprintf(szDbgApi0, "return=%d:  received phone-number=%s", p->nRxPhoNumPos, p->pcRxPhoNumBuf);
        else
            wsprintf(szDbgApi0, "return=%d", p->nRxPhoNumPos);

        strcat(szDbgApi, szDbgApi0);

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
#endif
    return p->pcRxPhoNumBuf;
}

//added by xxb,2002.5.17 begin

//RETURN:
// -1:  error occured.
// >=0: length of received phone number
int WINAPI SsmGet1stPhoNumLen(int ch)
{
    PUCHAR pszPhoNum[30]; //add by wangjiang 2002.5.20

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGet1stPhoNumLen(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

	if(pCh->nHwChType == IPRR_CH || pCh->nHwChType == IPRA_CH)	return -1;

    PCALL_OP p = pCh->pCallOp;//modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28

    //add by wangjiang for ISDN 2002.5.19---begin
    switch (pCh->nHwChType)
    {
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen()) return -1;

        p->nRx1stPhoNumPos = ISDNGet1stPhoNumStr(USER_SIDE, ch, (LPSTR) pszPhoNum);

        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return -1;

        p->nRx1stPhoNumPos = ISDNGet1stPhoNumStr(NET_SIDE, ch, (LPSTR) pszPhoNum);

        break;
    }

    //add by wangjiang for ISDN 2002.5.19----end
#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGet1stPhoNumLen!=p->nRx1stPhoNumPos) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGet1stPhoNumLen = p->nRx1stPhoNumPos;
        DVApiShowINT(ch, p->nRx1stPhoNumPos);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return p->nRx1stPhoNumPos;
}

//RETURN:
// -1:  error occured.
// >=0: length of received phone number
int WINAPI SsmGet1stPhoNumStr(int ch, LPSTR pszPhoNum)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGet1stPhoNumStr(%d, 0x%08lx): ", ch, (unsigned long)pszPhoNum);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

	if (pszPhoNum==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pszPhoNum is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}

	
    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

	if(pCh->nHwChType == IPRR_CH || pCh->nHwChType == IPRA_CH)	return -1;

    PCALL_OP p = pCh->pCallOp;//modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28

    //add by wangjiang for ISDN 2002.5.19---begin
    switch (pCh->nHwChType)
    {
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen()) return -1;

        p->nRx1stPhoNumPos = ISDNGet1stPhoNumStr(USER_SIDE, ch, pszPhoNum);

        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return -1;

        p->nRx1stPhoNumPos = ISDNGet1stPhoNumStr(NET_SIDE, ch, pszPhoNum);

        break;

    default:
		if (p->nRx1stPhoNumPos > 0)
		{
			strncpy(pszPhoNum, p->pcRx1stPhoNumBuf, p->nRx1stPhoNumPos); //modified by wangjiang 2002.5.29
			pszPhoNum[p->nRx1stPhoNumPos] = '\0';
		}
		
		break;
    }

    //add by wangjiang for ISDN 2002.5.19----end
#ifdef SHP_A3_TRACE
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
	if(Cfg.bApiDbg ) //&& pCh->nSsmGet1stPhoNumStr!=p->nRx1stPhoNumPos) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGet1stPhoNumStr = p->nRx1stPhoNumPos;

        if (p->nRx1stPhoNumPos > 0)
            wsprintf(szDbgApi0, "return=%d:  received first phone-number=%s", p->nRx1stPhoNumPos, pszPhoNum);
        else
            wsprintf(szDbgApi0, "return=%d", p->nRx1stPhoNumPos);

        strcat(szDbgApi, szDbgApi0);

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14;
    }

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
#endif
    return p->nRx1stPhoNumPos;
}

//RETURN:
// -1:  error occured.
// >=0: length of received phone number
char *WINAPI SsmGet1stPhoNumStrA(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGet1stPhoNumStrA(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return NULL;

    if (!ValidateAppCh(ch)) return NULL;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;//modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28

    //add by wangjiang for ISDN 2002.5.19---begin
    switch (pCh->nHwChType)
    {
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen()) return NULL;

        p->nRx1stPhoNumPos = ISDNGet1stPhoNumStr(USER_SIDE, ch, p->pcRx1stPhoNumBuf);

        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return NULL;

        p->nRx1stPhoNumPos = ISDNGet1stPhoNumStr(NET_SIDE, ch, p->pcRx1stPhoNumBuf);

        break;

    default:
        break;
    }

	if (p->nRx1stPhoNumPos > 0 && p->nRx1stPhoNumPos < RxPhoNumBUFSIZE)
	{
		p->pcRx1stPhoNumBuf[p->nRx1stPhoNumPos] = '\0';
	}

    //add by wangjiang for ISDN 2002.5.19----end
#ifdef SHP_A3_TRACE
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG

	if(Cfg.bApiDbg ) //&& pCh->nSsmGet1stPhoNumStr!=p->nRx1stPhoNumPos) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGet1stPhoNumStr = p->nRx1stPhoNumPos;

        if (p->nRx1stPhoNumPos > 0)
            wsprintf(szDbgApi0, "return=%d:  received first phone-number=%s", p->nRx1stPhoNumPos, p->pcRx1stPhoNumBuf);
        else
            wsprintf(szDbgApi0, "return=%d", p->nRx1stPhoNumPos);

        strcat(szDbgApi, szDbgApi0);

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
#endif
    return p->pcRx1stPhoNumBuf;
}

//added by xxb,2002.5.17 end

//RETURN:
// -1:  error occured.
// 0:  operation succeeds
int WINAPI SsmEnableAutoSendKB(int ch, BOOL bEnable)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmEnableAutoSendKB(%d, %d): ", ch, (int)bEnable);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;//modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28
	int nResult=0;//added by gaoliang for SC-3969 函数SsmEnableAutoSendKB在日志里面没有记录 2009/12/14
    //add by JK shi for 支持SetKB功能, begin
    if (pCh->nHwChType == ISDN_USER_CH)
    {
        if (!ISDNApiIsOpen()) return -1;

        //return  ISDNEnableAutoSendKB(USER_SIDE, ch, bEnable);//masked by gaoliang for SC-3969 函数SsmEnableAutoSendKB在日志里面没有记录 2009/12/14
		nResult = ISDNEnableAutoSendKB(USER_SIDE, ch, bEnable);//added by gaoliang for SC-3969 函数SsmEnableAutoSendKB在日志里面没有记录 2009/12/14
    }

    if (pCh->nHwChType == ISDN_NET_CH)
    {
        if (!ISDNApiIsOpen()) return -1;

        //return  ISDNEnableAutoSendKB(NET_SIDE, ch, bEnable);//masked by gaoliang for SC-3969 函数SsmEnableAutoSendKB在日志里面没有记录 2009/12/14
		nResult = ISDNEnableAutoSendKB(NET_SIDE, ch, bEnable);//added by gaoliang for SC-3969 函数SsmEnableAutoSendKB在日志里面没有记录 2009/12/14
    }

    //add by JK shi for 支持SetKB功能, end

    p->bAutoSendKB = bEnable;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowINT(ch,nResult);

#endif
    //return 0;//added by gaoliang for SC-3969 函数SsmEnableAutoSendKB在日志里面没有记录 2009/12/14
    return nResult;//added by gaoliang for SC-3969 函数SsmEnableAutoSendKB在日志里面没有记录 2009/12/14
}

//RETURN:
// -1:  error occured.
// 0:  operation succeeds
int WINAPI SsmGetAutoSendKBFlag(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetAutoSendKBFlag(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;//modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28

    //add by JK shi for 支持SetKB功能, begin
    if (pCh->nHwChType == ISDN_USER_CH)
    {
        if (!ISDNApiIsOpen()) return -1;

        return  ISDNGetAutoSendKBFlag(USER_SIDE, ch);
    }

    if (pCh->nHwChType == ISDN_NET_CH)
    {
        if (!ISDNApiIsOpen()) return -1;

        return  ISDNGetAutoSendKBFlag(NET_SIDE, ch);
    }

    //add by JK shi for 支持SetKB功能, end

    int nResult = (int)p->bAutoSendKB;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetAutoSendKBFlag!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetAutoSendKBFlag = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

int WINAPI SsmSetKB(int ch, BYTE btSigKB)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetKB(%d, %d): ", ch, (int)btSigKB);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    int   nResult;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;//modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28

    switch (pCh->nHwChType)
    {
    case SS1_CH:
        nResult = SS1SetKB(pCh, btSigKB) ? 0 : -1;
        break;

    case TUP_CH:

        if (!TupApiIsOpen()) return -1;

        if (0xffff == pCh->wCicIndex) return -1;

        p->btSigKB = btSigKB;

        nResult = TupSetKB(TupCfg.pCicInfo + pCh->wCicIndex, btSigKB);

        break;


        //++Start++added by ouyang for isup,2003.9.20
    case ISUP_CH:
        // p->btSigKB = btSigKB;//masked by xxb, for new no voice res circuit,2005.07.28
        // nResult = ISUP_SetKB(pCh, btSigKB);//masked by xxb, for new no voice res circuit,2005.07.28
        if (0xffff == pCh->wCicIndex) return -1;//added by xxb, for new no voice res circuit,2005.07.28

        p->btSigKB = btSigKB;//added by xxb, for new no voice res circuit,2005.07.28

        nResult = ISUP_SetKB(IsupCfg.pCicInfo + pCh->wCicIndex, btSigKB);//added by xxb, for new no voice res circuit,2005.07.28

        break;

        //++End++added by ouyang for isup,2003.9.20

        //add by JK shi for 支持SetKB功能, begin
    case ISDN_USER_CH:
        if (!ISDNApiIsOpen()) return -1;

        nResult = ISDNSetKB(USER_SIDE, ch, btSigKB);

        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return -1;

        nResult = ISDNSetKB(NET_SIDE, ch , btSigKB);

        break;

        //add by JK shi for 支持SetKB功能, end
	//+++start+++ added by xudong for SGW,2013.01.24
	case SIP_CH:
		nResult = SipSetKB(pCh,btSigKB);
		break;
	//+++ end +++ added by xudong for SGW,2013.01.24

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;

        wsprintf(szSsmErrMsg, "Operation not supported!");

        nResult = -1;

        break;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (nResult == -1) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
        else              DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

int WINAPI SsmSipVirtualSetKB(int ch, int* pnCurrPayload, int *pnRtpPayload, int * pnPtime, int *pnAmrAlign)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSipVirtualSetKB(%d): ", ch);

#endif
	if (!SsmApiIsOpen()) return -1;

	if (!ValidateAppCh(ch)) return -1;

	int   nResult;

	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

	switch (pCh->nHwChType)
	{
	case SIP_CH:
		nResult = SipVirtualSetKB(pCh, pnCurrPayload, pnRtpPayload,  pnPtime, pnAmrAlign);
		break;
		//+++ end +++ added by xudong for SGW,2013.01.24

	default:
		wErrorCode = C_ERROR_UNSUPPORTED_OP;

		wsprintf(szSsmErrMsg, "Operation not supported!");

		nResult = -1;

		break;
	}

#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg)
	{
		if (nResult == -1) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
		else              DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
	}

#endif
	return nResult;
}


int WINAPI SsmSetKD(int ch, BYTE btSigKD)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetKD(%d, %d): ", ch, (int)btSigKD);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;//modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28

    p->btSigKD = btSigKD;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

int WINAPI SsmSetKA(int ch, BYTE btSigKA)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetKA(%d, %d): ", ch, (int)btSigKA);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;//modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28

    p->btSigKA = btSigKA;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

/***********************************************************************
	函数名:SsmSipSetTxUserName
	函数功能:设置SIP URI里的UserName字段
	入参:ch:通道号,pszUserName:UserName字段
	出参:
	返回值:-1:出错
	修改人和日期:qiweiguang,20081225
	备注:只能在非注册的情况下，在发起呼叫前使用 add by qiweiguang for sc-2117
*/
int WINAPI SsmSipSetTxUserName(int ch, LPCSTR pszUserName)
{
	APIDEBUG_PROLOG();
#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmSipSetTxUserName(%d, %s): ",ch,pszUserName);
#endif
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch)) return -1;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	
	PCALL_OP p = pCh->pCallOp;//modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28 
	int nResult;
	if(strlen(pszUserName) >= TxUserNameSIZE)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg,"length of UserName string out of range! \"UserName=%s\"",pszUserName);
#ifdef SHP_A3_TRACE 
		if(Cfg.bApiDbg) DVApiShowError(ch);
#endif
		return -1;
	}
	if(Cfg.SipCfg.IpCfg[pAppCh[ch].nBId].nRegId >0 && 1 != Cfg.SipCfg.nSetUsername)	//modified by xudong for sc-5333, 2011.12.29
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "The Board is Registered");
#ifdef SHP_A3_TRACE 
		if(Cfg.bApiDbg) DVApiShowError(ch);
#endif
		return -1;
	}
	switch(pCh->nHwChType)
	{

	case SIP_CH:
		nResult = SipIcSetTxUserName(pCh, pszUserName);
		break;
	default:
		wErrorCode = C_ERROR_UNSUPPORTED_OP;
		wsprintf(szSsmErrMsg,"Operation not supported!");
		nResult = -1;
		break;
	}
	if(nResult == -1)
	{
#ifdef SHP_A3_TRACE 
		if(Cfg.bApiDbg) DVApiShowError(ch);
#endif
		return -1;
	}
#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) DVApiShowOK(ch);
#endif
	return nResult;
	
}

int WINAPI SsmSetTxCallerId(int ch, LPCSTR pszTxCallerId)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetTxCallerId(%d, 0x%08lx): ", ch, (unsigned long)pszTxCallerId);//modified by xiaxinjun for DS-10972 2012.07.02

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;//modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28
	
	char szTmpCallerId[TxCallerIdBUFSIZE * 2]; //缓冲区大一点 安全
	memset(szTmpCallerId,0,TxCallerIdBUFSIZE * 2);
	strncpy(szTmpCallerId,pszTxCallerId,TxCallerIdBUFSIZE - 1);

#if 0
    if (strlen(pszTxCallerId) >= TxCallerIdBUFSIZE)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "length of callerID string out of range! \"CallerId=%s\"", pszTxCallerId);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }
#endif

    int nResult;

    switch (pCh->nHwChType)
    {
    case SS1_CH:
        nResult = SS1SetTxCallerId(pCh, /*pszTxCallerId*/szTmpCallerId);
        break;

    case TUP_CH:

        if (!TupApiIsOpen()) return -1;

        if (0xffff == pCh->wCicIndex) return -1;

        nResult = TupSetTxCallerId(TupCfg.pCicInfo + pCh->wCicIndex, /*pszTxCallerId*/szTmpCallerId);

        break;

        //++Start++added by ouyang for isup,2003.9.20
    case ISUP_CH:
        // nResult = IsupSetTxCallerId(pCh, pszTxCallerId);//masked by xxb, for new no voice res circuit,2005.07.28
        if (0xffff == pCh->wCicIndex) return -1;//added by xxb, for new no voice res circuit,2005.07.28

        nResult = IsupSetTxCallerId(IsupCfg.pCicInfo + pCh->wCicIndex, /*pszTxCallerId*/szTmpCallerId);//added by xxb, for new no voice res circuit,2005.07.28

        break;

        //++End++added by ouyang for isup,2003.9.20

        //add by wangjiang for ISDN 2002.3.11---begin
    case ISDN_USER_CH:
        if (!ISDNApiIsOpen()) return -1;

        nResult = ISDNSetTxCallerId(USER_SIDE, ch, /*pszTxCallerId*/szTmpCallerId);

        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return -1;

        nResult = ISDNSetTxCallerId(NET_SIDE, ch, /*pszTxCallerId*/szTmpCallerId);

        break;

        //add by wangjiang for ISDN 2002.3.11----end
        //+++START+++ added by wza for voip-group-h323 ,2006.07.23
    case H323_CH:
        nResult = H323_SetTxCallerId(pCh, /*pszTxCallerId*/szTmpCallerId);

        break;

        //+++ END +++ added by wza for voip-group-h323 ,2006.07.23

        //++START++ added by sniffxu for SHN Card and update by zyq 2007.10.15
    case SIP_CH:
        nResult = SipIcSetTxCallerId(pCh, /*pszTxCallerId*/szTmpCallerId);

        break;

        //++ END ++ added by sniffxu for SHN Card and update by zyq 2007.10.15

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;

        wsprintf(szSsmErrMsg, "Operation not supported!");

        nResult = -1;

        break;
    }

    if (nResult == -1)
    {
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
	//++Start++ modified by xiaxinjun for DS-10972 2012.07.02
    //if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
	if (Cfg.bApiDbg)
	{
		wsprintf(szDbgApi0, "return=OK, pszTxCallerId=%s", /*pszTxCallerId*/szTmpCallerId);
		strcat(szDbgApi, szDbgApi0);
		OutputDbgviewMsg(ch, szDbgApi);  

	}
	//++End++ modified by xiaxinjun for DS-10972 2012.07.02

#endif
    return nResult;
}

int WINAPI SsmGetTxCallerId(int ch, LPSTR pszTxCallerId)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetTxCallerId(%d, 0x%08lx): ", ch, (unsigned long)pszTxCallerId);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;//modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28

    int nResult;

    switch (pCh->nHwChType)
    {
    case SS1_CH:
        nResult = SS1GetTxCallerId(pCh, pszTxCallerId);
        break;

    case TUP_CH:

        if (!TupApiIsOpen()) return -1;

        if (0xffff == pCh->wCicIndex) return -1;

        // nResult = TupGetTxCallerId(pCh, pszTxCallerId);
        nResult = TupGetTxCallerId(TupCfg.pCicInfo + pCh->wCicIndex, pszTxCallerId);

        break;

        //++Start++added by ouyang for isup,2003,9.20
    case ISUP_CH:
        if (0xffff == pCh->wCicIndex) return -1;

        nResult = IsupGetTxCallerId(IsupCfg.pCicInfo + pCh->wCicIndex, pszTxCallerId);

        break;

        //++End++added by ouyang for isup,2003,9.20

        //add by wangjiang for ISDN 2002.3.11---begin
    case ISDN_USER_CH:
        if (!ISDNApiIsOpen()) return -1;

        nResult = ISDNGetTxCallerId(USER_SIDE, ch, pszTxCallerId);

        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return -1;

        nResult = ISDNGetTxCallerId(NET_SIDE, ch, pszTxCallerId);

        break;

        //add by wangjiang for ISDN 2002.3.11----end
        //++START++ added by sniffxu for SHN Card and update by zyq 2007.10.15
    case SIP_CH:
        nResult = SipIcGetTxCallerId(pCh, pszTxCallerId);

        break;

        //++ END ++ added by sniffxu for SHN Card and update by zyq 2007.10.15
        //+++START+++ added by wza for voip-group-h323 ,2006.07.23
    case H323_CH:
        nResult = H323_GetTxCallerId(pCh, pszTxCallerId);

        break;

        //+++ END +++ added by wza for voip-group-h323 ,2006.07.23

    default:
        pszTxCallerId[0] = '\0';

        nResult = 0;

        break;
    }

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetTxCallerId!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetTxCallerId = nResult;

        if (nResult == -1)
        {
            DVApiShowError(ch);
        }//add param "ch" //added by xxh for write api to log, 2006.12.19
        else if (nResult == 0) DVApiShowINT(ch, 0);//add param "ch" //added by xxh for write api to log, 2006.12.19
        else
        {
            wsprintf(szDbgApi0, "return=%d:  local caller-ID =%s", nResult, pszTxCallerId);
            strcat(szDbgApi, szDbgApi0);
            //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
            OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
        }
    }

#endif
	return nResult;
}

int WINAPI SsmGetKA(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetKA(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;//modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28

    int nResult = (int) p->btSigKA;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetKA!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetKA = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

int WINAPI SsmGetKB(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetKB(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;//modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28

    //add by JK shi for 支持SetKB功能, begin
    if (pCh->nHwChType == ISDN_USER_CH)
    {
        if (!ISDNApiIsOpen()) return -1;

        return  ISDNGetKB(USER_SIDE, ch);
    }

    if (pCh->nHwChType == ISDN_NET_CH)
    {
        if (!ISDNApiIsOpen()) return -1;

        return  ISDNGetKB(NET_SIDE, ch);
    }

	if (pCh->nHwChType == SIP_CH)
	{
		return  SipGetKB(pCh);
	}

    //add by JK shi for 支持SetKB功能, end

    int nResult = (int) p->btSigKB;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetKB!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetKB = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

int WINAPI SsmGetKD(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetKD(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;//modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28

    int nResult = (int) p->btSigKD;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetKD!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetKD = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}




//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@ ADAPTIVE FILTER OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//RETURN:
// -1:  error occured
// 0:  Echo-killer operation is not supported
// 1:  Echo-killer operation is supported
int WINAPI SsmQueryOpEchoCanceller(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmQueryOpEchoCanceller(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    int nResult = (int) QueryOpEchoKiller(pCh, FALSE);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmQueryOpEchoCanceller!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmQueryOpEchoCanceller = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}


int WINAPI SsmSetEchoCanceller(int ch, BOOL bRun)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetEchoCanceller(%d, %d): ", ch, (int)bRun);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpEchoKiller(pCh, TRUE)) return -1;

    SetAdaptiveFilter(pCh, bRun);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//RETURN:
// -1:  error occured
// 0:  AdaptiveFilter is closed
// 1:  AdaptiveFilter is open
int WINAPI SsmGetEchoCancellerState(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetEchoCancellerState(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpEchoKiller(pCh, TRUE)) return -1;

    int nResult = (int) GetAdaptiveFilterState(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetEchoCancellerState!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetEchoCancellerState = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}


int WINAPI SsmSetEchoCancellerStudy(int ch, BOOL bRun)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetEchoCancellerStudy(%d, %d): ", ch, (int)bRun);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpEchoKiller(pCh, TRUE)) return -1;

    SetAdaptiveFilterStudy(pCh, bRun);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}


//RETURN:
// -1:  error occured
// 0:  Adaptive filter study routine is closed
// 1:  Adaptive filter study routine is opened
int WINAPI SsmGetEchoCancellerStudyState(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetEchoCancellerStudyState(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpEchoKiller(pCh, TRUE)) return -1;

    int nResult = (int) GetAdaptiveFilterStudyState(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetEchoCancellerStudyState!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetEchoCancellerStudyState = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

//RETURN:
// -1:  error occured
// >=0: echo-killer ratio. this value is updated every 16ms by driver
int WINAPI SsmGetEchoCancellerRatio(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetEchoCancellerRatio(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpEchoKiller(pCh, TRUE)) return -1;

    int nResult = (int) GetEchoKillerRatio(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetEchoCancellerRatio!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetEchoCancellerRatio = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

int WINAPI SsmSaveEchoCancellerPara(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSaveEchoCancellerPara(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpEchoKiller(pCh, TRUE)) return -1;

// return SaveEchoKillerPara(pCh);  // masked by cxg,02.20,2002 for API-DEBUG
    SaveEchoKillerPara(pCh);   // appended by cxg,02.20,2002 for API-DEBUG

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;       // appended by cxg,02.20,2002 for API-DEBUG
}



//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@ FUNCTIONS COMPATIBLE WITH SHP_8A3 BOARD DRIVER  @@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
enum
{
    ANALOG_BOARD_8A8U,
    USER_BOARD_8A8U
};

DWORD dw8A8UUserBoardPort[8];
BOOL b8A8UUseSTBUS = FALSE;
extern int  n8A8UMaxUserBoard;
extern BOOL b8A8UBoardAddrError;

/////////////////////////////////////////////////////////////////////////////////////
////////////////////// 8A8U: INIT OPERATOIN ///////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////

BOOL ValidatePortAddr(int cardStyle, DWORD address)
{
    BOOL bResult = FALSE;

    if (address == 0L) return FALSE;

    switch (cardStyle)
    {
    case ANALOG_BOARD_8A8U:

        switch (address)
        {
        case 0x240:
        case 0x248:
        case 0x260:
        case 0x268:
        case 0x340:
        case 0x348:
        case 0x360:
        case 0x368:
            bResult = TRUE;
            break;
        }

        break;

    case USER_BOARD_8A8U:

        switch (address)
        {
        case 0x230:
        case 0x238:
        case 0x250:
        case 0x258:
        case 0x330:
        case 0x338:
        case 0x350:
        case 0x358:
            bResult = TRUE;
            break;
        }

        break;
    }

    if (!bResult)
    {
        b8A8UBoardAddrError = TRUE;
        wsprintf(szSsmErrMsg, "Invalid board IO port address! PortAddress=%ld", address);
    }

    return bResult;
}

void WINAPI SetWorkMode(int mode)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SetWorkMode(%d): ", mode);

#endif
    b8A8UUseSTBUS = (BOOL)mode;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
}


void WINAPI SetUserCard(DWORD address1, DWORD address2, DWORD address3, DWORD address4,
                        DWORD address5, DWORD address6, DWORD address7, DWORD address8)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SetUserCard(%lx,%lx,%lx,%lx,%lx,%lx,%lx,%lx): ",
                 address1, address2, address3, address4,
                 address5, address6, address7, address8);
    }

#endif
// if(IsSsmLoaded() || n8A8UMaxUserBoard>0) return;  // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    if (IsSsmLoaded())
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return;
    }

    if (n8A8UMaxUserBoard > 0)
    {
        wsprintf(szSsmErrMsg, "User-board already specified!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return;
    }

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG

    if (ValidatePortAddr(USER_BOARD_8A8U, address1)) dw8A8UUserBoardPort[n8A8UMaxUserBoard++] = address1;

    if (ValidatePortAddr(USER_BOARD_8A8U, address2)) dw8A8UUserBoardPort[n8A8UMaxUserBoard++] = address2;

    if (ValidatePortAddr(USER_BOARD_8A8U, address3)) dw8A8UUserBoardPort[n8A8UMaxUserBoard++] = address3;

    if (ValidatePortAddr(USER_BOARD_8A8U, address4)) dw8A8UUserBoardPort[n8A8UMaxUserBoard++] = address4;

    if (ValidatePortAddr(USER_BOARD_8A8U, address5)) dw8A8UUserBoardPort[n8A8UMaxUserBoard++] = address5;

    if (ValidatePortAddr(USER_BOARD_8A8U, address6)) dw8A8UUserBoardPort[n8A8UMaxUserBoard++] = address6;

    if (ValidatePortAddr(USER_BOARD_8A8U, address7)) dw8A8UUserBoardPort[n8A8UMaxUserBoard++] = address7;

    if (ValidatePortAddr(USER_BOARD_8A8U, address8)) dw8A8UUserBoardPort[n8A8UMaxUserBoard++] = address8;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
}


DWORD  WINAPI InitCard(DWORD address1, DWORD address2, DWORD address3, DWORD address4,
                       DWORD address5, DWORD address6, DWORD address7, DWORD address8, DWORD IntNo)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> InitCard(0x%lx,0x%lx,0x%lx,0x%lx,0x%lx,0x%lx,0x%lx,0x%lx,%ld): ", address1, address2, address3, address4, address5, address6, address7, address8, IntNo);

#endif
    if (IsSsmLoaded() || b8A8UBoardAddrError)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return 0L;
    }

    char szIOPort[16][20];

    int  nMaxAnalogBoard = 0;

    if (ValidatePortAddr(ANALOG_BOARD_8A8U, address1)) wsprintf(szIOPort[nMaxAnalogBoard++], "0x%lx", address1);

    if (ValidatePortAddr(ANALOG_BOARD_8A8U, address2)) wsprintf(szIOPort[nMaxAnalogBoard++], "0x%lx", address2);

    if (ValidatePortAddr(ANALOG_BOARD_8A8U, address3)) wsprintf(szIOPort[nMaxAnalogBoard++], "0x%lx", address3);

    if (ValidatePortAddr(ANALOG_BOARD_8A8U, address4)) wsprintf(szIOPort[nMaxAnalogBoard++], "0x%lx", address4);

    if (ValidatePortAddr(ANALOG_BOARD_8A8U, address5)) wsprintf(szIOPort[nMaxAnalogBoard++], "0x%lx", address5);

    if (ValidatePortAddr(ANALOG_BOARD_8A8U, address6)) wsprintf(szIOPort[nMaxAnalogBoard++], "0x%lx", address6);

    if (ValidatePortAddr(ANALOG_BOARD_8A8U, address7)) wsprintf(szIOPort[nMaxAnalogBoard++], "0x%lx", address7);

    if (ValidatePortAddr(ANALOG_BOARD_8A8U, address8)) wsprintf(szIOPort[nMaxAnalogBoard++], "0x%lx", address8);

    int nTotalBoards = nMaxAnalogBoard + n8A8UMaxUserBoard;

    if (nTotalBoards == 0)
    {
        wsprintf(szSsmErrMsg, "Init failed: no board is specified!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return 0L;
    }

    int nBoardType[16];

    int k;

    for (k = 0; k < nMaxAnalogBoard; k++) nBoardType[k] = ANALOG_BOARD_8A8U;

    for (k = 0; k < n8A8UMaxUserBoard; k++)
    {
        nBoardType[k+nMaxAnalogBoard] = USER_BOARD_8A8U;
        wsprintf(szIOPort[k+nMaxAnalogBoard], "0x%lx", dw8A8UUserBoardPort[k]);
    }

    char szWhoSupplyClock[10], szSysIntNo[10];

    if (b8A8UUseSTBUS) wsprintf(szWhoSupplyClock, "0");   //always 0# board supplying clock
    else              wsprintf(szWhoSupplyClock, "%d", nTotalBoards);  //each board supplies clock

    wsprintf(szSysIntNo, "%ld", IntNo);       //always 0# board applying for INT

#ifdef OS_MSWIN
    char lpSec[50], lpKey[50], szWrStr[100], szCfgFile[50] = "ShConfig.ini";

#elif defined(OS_UNIX)
    char lpSec[50], lpKey[50], szWrStr[100], szCfgFile[50] = "/etc/shcti/ShConfig.ini";

#endif

    //writing to [SystemConfig] section

    strcpy(lpSec, "SystemConfig");

    int nSystemConfigExist = GetPrivateProfileInt(lpSec, "TotalBoards", 0, szCfgFile);

    if (!nSystemConfigExist) WritePrivateProfileSection(lpSec, NULL, szCfgFile); // [SystemConfig] section not exists

    wsprintf(szWrStr, "%d", nTotalBoards);

    WritePrivateProfileString(lpSec, "TotalBoards", szWrStr, szCfgFile);

    WritePrivateProfileString(lpSec, "WhoApplySysInt", "0", szCfgFile); //always 0# board applying for INT

    WritePrivateProfileString(lpSec, "WhoSupplySysClock", szWhoSupplyClock, szCfgFile);

    WritePrivateProfileString(lpSec, "SysIntNo", szSysIntNo, szCfgFile);

// WritePrivateProfileString(lpSec,"SysIntTime","8ms",szCfgFile);  //always set INT-time = 8ms //masked by LM for 上海刘锦宏,2001.11.02

    if (!nSystemConfigExist) // [SystemConfig] section not exists
    {
        WritePrivateProfileString(lpSec, "RecPlayTimer", "100ms", szCfgFile);
        WritePrivateProfileString(lpSec, "PlayBufSize", "32768", szCfgFile);
        WritePrivateProfileString(lpSec, "RecordBufSize", "32768", szCfgFile);
        WritePrivateProfileString(lpSec, "TxDtmfBufSize", "50", szCfgFile);
        WritePrivateProfileString(lpSec, "RxDtmfBufSize", "200", szCfgFile);

        WritePrivateProfileString(lpSec, "AutoClearCallerIdBufOnHangup", "0", szCfgFile);
        WritePrivateProfileString(lpSec, "CallerIdToRxDtmfBuf", "1", szCfgFile);
        WritePrivateProfileString(lpSec, "PrerecordEnable", "0", szCfgFile);
        WritePrivateProfileString(lpSec, "TruncateTailOnRecordToFile", "0", szCfgFile);
        WritePrivateProfileString(lpSec, "Enable2ndToneAnalyzer", "0", szCfgFile);

        WritePrivateProfileString(lpSec, "MaxWaitDialToneTime", "5", szCfgFile);
        WritePrivateProfileString(lpSec, "MaxWaitAutoDialAnswerTime", "25", szCfgFile);

        WritePrivateProfileString(lpSec, "DefaultTxFlashChar", "!", szCfgFile);
        WritePrivateProfileString(lpSec, "DefaultTxFlashTime", "500", szCfgFile);
        WritePrivateProfileString(lpSec, "DefaultTxDelayTime", "2000", szCfgFile);
        WritePrivateProfileString(lpSec, "MaxLocalFlashTime", "700", szCfgFile);

        WritePrivateProfileString(lpSec, "TonePara", "450,80,0,0,50", szCfgFile);
        WritePrivateProfileString(lpSec, "BusyTonePeriod", "700", szCfgFile);
        WritePrivateProfileString(lpSec, "IsBusyToneDetermineCount", "2", szCfgFile);
        WritePrivateProfileString(lpSec, "IsDialToneDetermineTime", "1500", szCfgFile);
        WritePrivateProfileString(lpSec, "RingEchoTonePara", "1000,4000", szCfgFile);

        WritePrivateProfileString(lpSec, "2ndTonePara", "1100,60,2100,60,50", szCfgFile);
        WritePrivateProfileString(lpSec, "2ndBusyTonePeriod", "700", szCfgFile);
        WritePrivateProfileString(lpSec, "2ndIsBusyToneDetermineCount", "2", szCfgFile);
        WritePrivateProfileString(lpSec, "2ndIsDialToneDetermineTime", "1500", szCfgFile);
        WritePrivateProfileString(lpSec, "2ndRingEchoTonePara", "1000,4000", szCfgFile);

        WritePrivateProfileString(lpSec, "VoiceFreqF1Para", "1100,60,50,250", szCfgFile);
        WritePrivateProfileString(lpSec, "VoiceFreqF2Para", "2100,60,50,250", szCfgFile);
        WritePrivateProfileString(lpSec, "VoiceOnDetermineTime", "96", szCfgFile);
        WritePrivateProfileString(lpSec, "MinimumVoiceDetermineEnergy", "100000", szCfgFile);
        WritePrivateProfileString(lpSec, "IsNoSoundDtrmTime", "5000", szCfgFile);

        WritePrivateProfileString(lpSec, "ConfMaxGroup", "64", szCfgFile);
        WritePrivateProfileString(lpSec, "ConfDefaultMaxGroupMember", "64", szCfgFile);
        WritePrivateProfileString(lpSec, "ConfDefaultMaxGroupSpeaker", "24", szCfgFile);
        WritePrivateProfileString(lpSec, "ConfDefaultMaxGroupSpeaking", "10", szCfgFile);
        WritePrivateProfileString(lpSec, "ConfDefaultMaxSilenceTime", "5", szCfgFile);
    }

    //writing to [AppChToBoardChTable] section

    strcpy(lpSec, "AppChToBoardChTable");

    WritePrivateProfileSection(lpSec, NULL, szCfgFile); //clear [AppChToBoardChTable] section

    wsprintf(szWrStr, "%d", nTotalBoards*8);

    WritePrivateProfileString(lpSec, "TotalAppCh", szWrStr, szCfgFile);

    int i;

    for (i = 0; i < nTotalBoards*8; i++)
    {
        wsprintf(lpKey, "AppCh[%d]", i);
        wsprintf(szWrStr, "%d,%d", i / 8, i % 8);
        WritePrivateProfileString(lpSec, lpKey, szWrStr, szCfgFile);
    }

    //writing to [BoardId=x] section

    for (i = 0; i < nTotalBoards; i++)
    {
        wsprintf(lpSec, "BoardId=%d", i);

        char strRead[50], strModel[50];
        DWORD dwResult = GetPrivateProfileString(lpSec, "BoardModel", "", strRead, 40, szCfgFile);
        _strupr(strRead);

        if (nBoardType[i] == ANALOG_BOARD_8A8U) strcpy(strModel, "SHP-8AIV");     //analog board
        else if (nBoardType[i] == USER_BOARD_8A8U)   strcpy(strModel, "SHP-8U"); //user board

        BOOL bBoardId_xExist = TRUE;

        if (strstr(strRead, strModel) == NULL) // [BoardId=x] section with specified board model not exist
        {
            bBoardId_xExist = FALSE;
            WritePrivateProfileSection(lpSec, NULL, szCfgFile); //clear [AppChToBoardChTable] section
        }

        if (nBoardType[i] == ANALOG_BOARD_8A8U) //analog board
        {
            WritePrivateProfileString(lpSec, "BoardModel", "SHP-8AIV", szCfgFile);
//   WritePrivateProfileString(lpSec,"BoardDllFile","SHP-8AIV.dll",szCfgFile); //masked by LM for 上海刘锦宏,2001.11.02
//   WritePrivateProfileString(lpSec,"BinFilePath","",szCfgFile);    //masked by LM for 上海刘锦宏,2001.11.02
            WritePrivateProfileString(lpSec, "IoBasePort", szIOPort[i], szCfgFile);
//   WritePrivateProfileString(lpSec,"MaxChOnBoard","8",szCfgFile);    //masked by LM for 上海刘锦宏,2001.11.02

            if (!bBoardId_xExist)
            {
                WritePrivateProfileString(lpSec, "ChannelStyle", "1,1,1,1,1,1,1,1", szCfgFile);
                WritePrivateProfileString(lpSec, "DefaultPlayVolume", "0,0,0,0,0,0,0,0", szCfgFile);
                WritePrivateProfileString(lpSec, "DefaultPlayFormat", "7,7,7,7,7,7,7,7", szCfgFile);
                WritePrivateProfileString(lpSec, "DefaultDtmfStopPlay", "1,1,1,1,1,1,1,1", szCfgFile);
                WritePrivateProfileString(lpSec, "DefaultBargeInStopPlay", "0,0,0,0,0,0,0,0", szCfgFile);
                WritePrivateProfileString(lpSec, "DefaultRecordVolume", "0,0,0,0,0,0,0,0", szCfgFile);
                WritePrivateProfileString(lpSec, "DefaultRecordMixerVolume", "0,0,0,0,0,0,0,0", szCfgFile);
                WritePrivateProfileString(lpSec, "DefaultRecordFormat", "7,7,7,7,7,7,7,7", szCfgFile);
                WritePrivateProfileString(lpSec, "CallerIdStyle", "1,1,1,1,1,1,1,1", szCfgFile);
                WritePrivateProfileString(lpSec, "TxDtmfTimePara", "{80,80},{80,80},{80,80},{80,80},{80,80},{80,80},{80,80},{80,80}", szCfgFile);
                WritePrivateProfileString(lpSec, "ReceiveDtmfSensitive", "4", szCfgFile);
                WritePrivateProfileString(lpSec, "OmitABCD", "0,0,0,0,0,0,0,0", szCfgFile);
                WritePrivateProfileString(lpSec, "DefaultPausePlayOnRxDtmf", "1,1,1,1,1,1,1,1", szCfgFile);
                WritePrivateProfileString(lpSec, "DtrmOnDtmfHighLevel", "0,0,0,0,0,0,0,0", szCfgFile);
                WritePrivateProfileString(lpSec, "DefaultSendToneFrequence", "450,0", szCfgFile);
                WritePrivateProfileString(lpSec, "DefaultSendToneVolume", "0,-7", szCfgFile);
                WritePrivateProfileString(lpSec, "VoiceEnergyMinValue", "100000", szCfgFile);
                WritePrivateProfileString(lpSec, "ConfirmSilenceTime", "2000", szCfgFile);
                WritePrivateProfileString(lpSec, "ConfirmAdjustFinishTime", "160", szCfgFile);
                WritePrivateProfileString(lpSec, "AutoSendDialTone", "0,0,0,0,0,0,0,0", szCfgFile);
                WritePrivateProfileString(lpSec, "BargeInSensitive", "4,4,4,4,4,4,4,4", szCfgFile);
                WritePrivateProfileString(lpSec, "BargeInDtrmTime", "32,32,32,32,32,32,32,32", szCfgFile);
                WritePrivateProfileString(lpSec, "DefaultStudyState", "1,1,1,1,1,1,1,1", szCfgFile);
            }
        }
        else if (nBoardType[i] == USER_BOARD_8A8U) //user board
        {
            WritePrivateProfileString(lpSec, "BoardModel", "SHP-8U", szCfgFile);
//   WritePrivateProfileString(lpSec,"BoardDllFile","SHP-8U.dll",szCfgFile);  //masked by LM for 上海刘锦宏,2001.11.02
            WritePrivateProfileString(lpSec, "IoBasePort", szIOPort[i], szCfgFile);
//   WritePrivateProfileString(lpSec,"MaxChOnBoard","8",szCfgFile);    //masked by LM for 上海刘锦宏,2001.11.02

            if (!bBoardId_xExist)
            {
                WritePrivateProfileString(lpSec, "ReceiveDtmfSensitive", "4", szCfgFile);
                WritePrivateProfileString(lpSec, "AutoSendDialTone", "0,0,0,0,0,0,0,0", szCfgFile);
                WritePrivateProfileString(lpSec, "TxDtmfTimePara", "{80,80},{80,80},{80,80},{80,80},{80,80},{80,80},{80,80},{80,80}", szCfgFile);
                WritePrivateProfileString(lpSec, "DtrmOnDtmfHighLevel", "0,0,0,0,0,0,0,0", szCfgFile);
            }
        }
    }

    //clear [BoardId=x] that is not necessary
    for (i = nTotalBoards; i < 16; i++)
    {
        wsprintf(lpSec, "BoardId=%d", i);
        WritePrivateProfileSection(lpSec, NULL, szCfgFile);
    }

    //make ShIndex.ini configuration file
//++++START++++ appended by cqb for Linux Transplant
#ifdef OS_MSWIN
    strcpy(szCfgFile, "ShIndex.ini");

#elif defined(OS_UNIX)
    strcpy(szCfgFile, "/etc/shcti/ShIndex.ini");

#endif
    wsprintf(lpSec, "System");

    DWORD dwMaxIndexSeg8A8U = (DWORD) GetPrivateProfileInt(lpSec, "MaxIndexSeg", 0, szCfgFile);

    if (dwMaxIndexSeg8A8U == 0L)
    {
        WritePrivateProfileSection(lpSec, NULL, szCfgFile);
        WritePrivateProfileString(lpSec, "MaxIndexSeg", "2000", szCfgFile);
    }

    APIDEBUG_8A8U_TOSSM        // appended by cxg,02.20,2002 for API-DEBUG

    int nResult = SsmStartCti("", "");

    if (nResult == -2 || nResult == -1)
    {
        APIDEBUG_8A8U_RETURN("InitCard()", "ERROR") // appended by cxg,02.20,2002 for API-DEBUG
        return 0;
    }

    if (SsmGetMaxUsableBoard() != SsmGetMaxCfgBoard()) //not all boards initialized successfully
    {
        SsmCloseCti8A8U();
        APIDEBUG_8A8U_RETURN("InitCard()", "ERROR") // appended by cxg,02.20,2002 for API-DEBUG
        return 0;
    }

    SetCallerIdToRxDtmfBuf();

    APIDEBUG_8A8U_RETURN("InitCard()", "OK") // appended by cxg,02.20,2002 for API-DEBUG
    return 1;
}

void WINAPI ShutCard(void)
{
// SsmCloseCti();   // masked by cxg,02.20,2002 for API-DEBUG

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShutCard( ): ");

#endif
    if (!IsSsmLoaded())
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg)
        {
            strcat(szDbgApi, "return=ERROR: SHP_A3.DLL not loaded");
            //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
            OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
        }

#endif
        return;
    }

    OpenSsmApi(FALSE);

// SS1StopCallProcOnExit();  // masked by cxg for event-driving mode, 2002.04.29
    CloseConf();

    CloseSsm();
    UnloadIndex();
    SetSsmLoadedFlag(FALSE);

#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

void WINAPI PauseCard(void)
{
// SsmPauseCard();  // masked by cxg,02.20,2002 for API-DEBUG

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> PauseCard( ): ");

#endif
    if (SsmApiIsOpen() == FALSE) return;

    SuspendCard();

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

void WINAPI RestartCard(void)
{
// SsmRestartCard();   // masked by cxg,02.20,2002 for API-DEBUG

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> RestartCard( ): ");

#endif
    if (SsmApiIsOpen() == FALSE) return ;

    ResumeCard();

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

void WINAPI GetErrorMsg(char *buf)
{
// SsmGetLastErrMsg(buf);  // masked by cxg,02.20,2002 for API-DEBUG

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> GetErrorMsg(0x%08lx): ", (unsigned long)buf);

#endif
    GetLastErrMsg(buf);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

DWORD WINAPI SetMaxSeg(DWORD inmaxsegment)
{
// return (SsmSetMaxIdxSeg((WORD)inmaxsegment)==0) ? 1L : 0L; // masked by cxg,02.20,2002 for API-DEBUG

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SetMaxSeg(%ld): ", inmaxsegment);

#endif
    if (!SetMaxIdxSeg((WORD)inmaxsegment))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return 0L;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return 1L;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

void WINAPI FreeIndexMem(DWORD segno)
{
// SsmFreeIndexData((int)segno);   // masked by cxg,02.20,2002 for API-DEBUG

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> FreeIndexMem(%ld): ", segno);

#endif
    if (!IsIndexUsable())
    {
        SetErrCode(C_ERROR_INDEX_UNOPENED);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return;
    }

    if (!FreeIndexData((int)segno))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

DWORD WINAPI LoadIndexFile(DWORD segno, LPSTR file_name, DWORD StartAdr, DWORD length)
{
    // masked by cxg,02.20,2002 for API-DEBUG
// LONG lLen = length;
// lLen = (length==0L) ? -1L : length;
// return (SsmLoadIndexData((int)segno,"",7,file_name,(LONG)StartAdr,lLen)==0) ? 1L: 0L;

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> LoadIndexFile(%ld,%s,%ld,%ld): ", segno, file_name, StartAdr, length);

#endif
    if (!IsIndexUsable())
    {
        SetErrCode(C_ERROR_INDEX_UNOPENED);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return 0L;
    }

    LONG lLen = (length == 0L) ? -1L : ((LONG)length);

    if (!LoadIndexData((int)segno, "", 7, file_name, (LONG)StartAdr, lLen))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return 0L;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return 1L;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}


/////////////////////////////////////////////////////////////////////////////////////
////////////////////// 8A8U: RECORD OPERATOIN ///////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////

void WINAPI SetRecVolume(DWORD ch, LONG volume)
{
// SsmSetRecVolume((int)ch,volume); // masked by cxg,02.20,2002 for API-DEBUG

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SetRecVolume(%ld,%ld): ", ch, volume);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh((int)ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return;

    if (!SetChRecVolume(pCh, (int)volume))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

DWORD WINAPI StartRecordFile(DWORD ch, LPSTR FileName)
{
    // masked by cxg,02.20,2002 for API-DEBUG
// return (SsmRecToFile((int)ch,FileName,7,0,0XFFFFFFFF,0,0)==0) ? 1L :0L;

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> StartRecordFile(%ld,%s): ", ch, FileName);

#endif
    if (!SsmApiIsOpen()) return 0L;

    if (!ValidateAppCh((int)ch)) return 0L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return 0L;

// if(!RecToFileA(pCh, FileName, 7, 0L, 0xffffffff, 0L, 0, NULL)) //masked by sh for SsmRecToFileB, 2006.07.28
//	if(!RecToFileA(pCh, FileName, 7, 0L, 0xffffffff, 0L, 0, NULL, NULL))  //added by sh for SsmRecToFileB, 2006.07.28
	if(!RecToFileA(pCh, FileName, 7, 0L, 0xffffffff, 0L, 0, NULL, NULL, NULL))  //modified by jyp, 2008.12.02
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return 0L;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 1L;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

void WINAPI StopRecordFile(DWORD ch)
{
    // masked by cxg,02.20,2002 for API-DEBUG
// SsmStopRecToFile((int)ch);

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> StopRecordFile(%ld): ", ch);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh((int)ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return;

    EnterCriticalSection(&pCh->RecOp.csOpFile);//added by xxb, for录音文件句柄多线程保护,2004.07.16

    pCh->RecOp.nEndReason = CHKRECORD_APPLICATION_END;

    StopRecToFile(pCh, TRUE);

    LeaveCriticalSection(&pCh->RecOp.csOpFile);//added by xxb, for录音文件句柄多线程保护,2004.07.16

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}


void WINAPI PauseRecord(DWORD ch)
{
    // masked by cxg,02.20,2002 for API-DEBUG
// SsmPauseRecToFile((int)ch);

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> PauseRecord(%ld): ", ch);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh((int)ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return;

    if (!PauseRecToFile(pCh))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

void WINAPI RestartRecord(DWORD ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> RestartRecord(%ld): ------>", ch);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    // masked by cxg,02.20,2002 for API-DEBUG
// SsmRestartRecToFile((int)ch);

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> RestartRecord(%ld): ", ch);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh((int)ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return;

    if (!RestartRecToFile(pCh))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

DWORD WINAPI GetRecordTime(DWORD ch)
{
    // masked by cxg,02.20,2002 for API-DEBUG
// int nResult = SsmGetRecTime((int)ch);
// return (nResult==-1) ? 0L : (DWORD)nResult;

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> GetRecordTime(%ld): ", ch);

#endif
    if (!SsmApiIsOpen()) return 0L;

    if (!ValidateAppCh((int)ch)) return 0L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return 0L;

    DWORD dwResult = GetRecTime(pCh);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg && Cfg.bMask_SsmGetRecTime && pCh->dw8A8U_GetRecordTime != dwResult)
    {
        pCh->dw8A8U_GetRecordTime = dwResult;
        DVApiShowDWORD(ch, dwResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return dwResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

//+++start+++ added by xxh for 10f, 2004.5.16
int SetNoModuleChBusRec(PCH_INFO pCh, int nBargeIn)
{
    PREC_OP  p;

    p = &pCh->RecOp;

    if (nBargeIn >= 1) p->bNoModuleChBusRec = 1;
    else    p->bNoModuleChBusRec = 0;

    HwSetNoModuleChBusRec(pCh->nBId, pCh->nBCh, (int)p->bNoModuleChBusRec);

    if (HwGetBoardType(pCh->nBId) == SSM_SHD_X0A_CT_PCI
            || HwGetBoardType(pCh->nBId) == SSM_SHD_X0A_CT_CPCI)
    {
        pCh->ucAlwaysDetectBI = HwDll[pCh->nBId].HwGetIsDetectBIOnIdle(pCh->nBId, pCh->nBCh);
        SetDetectBargeIn(pCh, pCh->ucAlwaysDetectBI);
    }

    return 0;
}

//+++end+++  added by xxh for 10f, 2004.5.16

/////////////////////////////////////////////////////////////////////////////////////
////////////////////// 8A8U: PLAY OPERATOIN ///////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////

void WINAPI SetPlayVolume(DWORD ch, LONG volume)
{
    // masked by cxg,02.20,2002 for API-DEBUG
// SsmSetPlayVolume((int)ch,volume);
#ifdef SHP_A3_TRACE
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SetPlayVolume(%ld,%ld): ", ch, volume);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh((int)ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return;

    if (!SetChPlayVolume(pCh, (int)volume))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

void WINAPI DTMFStop(DWORD ch, DWORD stop)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> DTMFStop(%ld, %ld): ", ch, stop);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh(ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return;

    pCh->PlayOp.bDSPF = (BOOL)stop;

    SetDSPF(pCh, pCh->PlayOp.bDSPF);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
}

//RETURN
// 0: playing
// 1: end of playing
// 2: playing-operation was stopped received dtmf
DWORD WINAPI CheckPlayingEnd(DWORD ch)
{
    // masked by cxg,02.20,2002 for API-DEBUG
// int  nResult = SsmCheckPlay((int)ch);
// if     (nResult == 0) return 0L;
// else if(nResult == 2) return 2L;
// return 1L;

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> CheckPlayingEnd(%ld): ", ch);

#endif
    if (!SsmApiIsOpen()) return 1L;

    if (!ValidateAppCh((int)ch)) return 1L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return 1L;

    int nResult;

    DWORD dwResult;

    if (pCh->PlayOp.nType != PLAY_NULL) nResult = CHKPLAY_PLAYING;
    else                                nResult = pCh->PlayOp.nEndReason;

    if (nResult == 0) dwResult = 0L;
    else if (nResult == 2) dwResult = 2L;
    else                  dwResult = 1L;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->dw8A8U_CheckPlayingEnd!=dwResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->dw8A8U_CheckPlayingEnd = dwResult;
        DVApiShowDWORD(ch, dwResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return dwResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

DWORD WINAPI GetPlayPercent(DWORD ch)
{
    // masked by cxg,02.20,2002 for API-DEBUG
// int nResult = SsmGetPlayedPercentage((int)ch);
// return (nResult==-1) ? 0L : (DWORD)nResult;

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> GetPlayPercent(%ld): ", ch);

#endif
    if (!SsmApiIsOpen()) return 0L;

    if (!ValidateAppCh((int)ch)) return 0L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return 0L;

    DWORD dwResult = (DWORD) GetPlayedPercentage(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg && Cfg.bMask_SsmGetPlayedPercentage ) //&& pCh->dw8A8U_GetPlayPercent!=dwResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->dw8A8U_GetPlayPercent = dwResult;
        DVApiShowDWORD(ch, dwResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return dwResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

DWORD WINAPI GetPlayTime(DWORD ch)
{
    // masked by cxg,02.20,2002 for API-DEBUG
// int nResult = SsmGetPlayedTime((int)ch);
// return (nResult==-1) ? 0L : (DWORD)nResult;

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> GetPlayTime(%ld): ", ch);

#endif
    if (!SsmApiIsOpen()) return 0L;

    if (!ValidateAppCh((int)ch)) return 0L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return 0L;

    DWORD dwResult = GetPlayedTime(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg && Cfg.bMask_SsmGetPlayedTime) // && pCh->dw8A8U_GetPlayTime!=dwResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->dw8A8U_GetPlayTime = dwResult;
        DVApiShowDWORD(ch, dwResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return dwResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

DWORD WINAPI StartPlayFile(DWORD ch, LPSTR FileName)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> StartPlayFile(%ld, %s): ", ch, FileName);

#endif
    if (!SsmApiIsOpen()) return 0L;

    if (!ValidateAppCh((int)ch)) return 0L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return 0L;

    if (pCh->nFunctionSwitch)
    {
        if (!QueryOpFunSelector(pCh, SW_PLAY_FILE)) return 0;
    }

    SetDSPF(pCh, FALSE);

    if (QueryOpBargeIn(pCh, FALSE))  SetBISPF(pCh, FALSE);

    EnterCriticalSection(&pCh->PlayOp.csPlayOp);
	LONG lResult = (long) PlayFile(pCh, FileName, 7, 0, 0xFFFFFFFF);
	LeaveCriticalSection(&pCh->PlayOp.csPlayOp);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowDWORD(ch, (DWORD)lResult);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return (DWORD) lResult;
}

void WINAPI StopPlayFile(DWORD ch)
{
    // masked by cxg,02.20,2002 for API-DEBUG
//    SsmStopPlayFile((int)ch);

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> StopPlayFile(%ld): ", ch);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh((int)ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return;

    EnterCriticalSection(&pCh->PlayOp.csPlayOp);
	if (!StopChPlayFile(pCh, CHKPLAY_APPLICATION_END, 1))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        LeaveCriticalSection(&pCh->PlayOp.csPlayOp);
		return;
    }
	LeaveCriticalSection(&pCh->PlayOp.csPlayOp);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

void WINAPI PausePlay(DWORD ch)
{
    // masked by cxg,02.20,2002 for API-DEBUG
// SsmPausePlay((int)ch);

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> PausePlay(%ld): ", ch);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh((int)ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return;

    if (!PausePlayFile(pCh))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

void WINAPI RestartPlay(DWORD ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> RestartPlay(%ld): ", ch);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh((int)ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return;

    SetDSPF(pCh, FALSE);

    if (QueryOpBargeIn(pCh, FALSE)) SetBISPF(pCh, FALSE);

    RestartPlayFile(pCh, 0, 0L);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
}

void WINAPI FastPlay(DWORD ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> FastPlay(%ld): ", ch);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh((int)ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return;

    SetDSPF(pCh, FALSE);

    if (QueryOpBargeIn(pCh, FALSE)) SetBISPF(pCh, FALSE);

    RestartPlayFile(pCh, 1, 0L);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
}

void WINAPI BackPlay(DWORD ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> BackPlay(%ld): ", ch);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh((int)ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return;

    SetDSPF(pCh, FALSE);

    if (QueryOpBargeIn(pCh, FALSE)) SetBISPF(pCh, FALSE);

    RestartPlayFile(pCh, 2, 0L);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
}

void WINAPI SetPlayPercent(DWORD ch, DWORD percent)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SetPlayPercent(%ld, %ld): ", ch, percent);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh((int)ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return;

    SetDSPF(pCh, FALSE);

    if (QueryOpBargeIn(pCh, FALSE)) SetBISPF(pCh, FALSE);

    RestartPlayFile(pCh, 4, (LONG)percent);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
}

void WINAPI SetPlayTime(DWORD ch, DWORD time)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SetPlayTime(%ld, %ld): ", ch, time);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh((int)ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return;

    SetDSPF(pCh, FALSE);

    if (QueryOpBargeIn(pCh, FALSE)) SetBISPF(pCh, FALSE);

    RestartPlayFile(pCh, 3, (LONG)time);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
}

void WINAPI PlayIndex(DWORD ch, char far* string)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> PlayIndex(%ld, %s) ", ch, string);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh(ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return;

    if (pCh->nFunctionSwitch)
    {
        if (!QueryOpFunSelector(pCh, SW_PLAY_FILE)) return;
    }

    SetDSPF(pCh, pCh->PlayOp.bDSPF);

    if (QueryOpBargeIn(pCh, FALSE)) SetBISPF(pCh, FALSE);

    EnterCriticalSection(&pCh->PlayOp.csPlayOp);
	PlayIndexString(pCh, string);
	LeaveCriticalSection(&pCh->PlayOp.csPlayOp);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
}

void WINAPI StopIndex(DWORD ch)
{
    // masked by cxg,02.20,2002 for API-DEBUG
// SsmStopPlayIndex((int)ch);

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> StopIndex(%ld): ", ch);

#endif

    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh((int)ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return;

    EnterCriticalSection(&pCh->PlayOp.csPlayOp);
	if (!StopPlayIndex(pCh, CHKPLAY_APPLICATION_END))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        LeaveCriticalSection(&pCh->PlayOp.csPlayOp);
		return;
    }
	LeaveCriticalSection(&pCh->PlayOp.csPlayOp);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

/////////////////////////////////////////////////////////////////////////////////////
////////////////////// 8A8U: DTMF OPERATOIN /////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////

//PARAMETERS:
// point: scale: >=1, default=2, 1 point=40ms
void WINAPI SetDialSpeed(DWORD point)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SetDialSpeed(%ld): ", point);

#endif
    if (SsmApiIsOpen() == FALSE) return;

    SetTxDtmfPara8A8U((WORD)point*40, (WORD)point*40);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
}

void WINAPI DTMFDial(DWORD ch, char *CodeStrPtr)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> DTMFDial(%ld,%s): ", ch, CodeStrPtr);

#endif
    if (SsmApiIsOpen() == FALSE) return;

    if (!ValidateAppCh(ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpTxDtmf(pCh)) return;

    int nLen = lstrlen(CodeStrPtr);
    if (nLen == 0 || nLen > GetFreeTxDtmfBufSpace(pCh))
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Error length of DTMF string!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return;
    }

    switch (pCh->nHwChType)
    {
    case SS1_CH:

        if (!SS1TxDtmf(pCh, CodeStrPtr, nLen)) return;

        break;

    case TUP_CH:
    case ISUP_CH://added by ouyang for isup,2003.9.20
        if (!TupTxDtmf(pCh, CodeStrPtr, nLen)) return;

        break;

    case ANALOG_CH:
    default:
        if (!ValidateTxDtmfString(pCh, CodeStrPtr, nLen)) return;

        WriteTxDtmfBuf(pCh, CodeStrPtr);

        break;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
}

//*******************************************************************************
//RETURN:
// -1: error occured
// 0: end of sending DTMF string
// 1: sending DTMF string operation has not been finished
//*******************************************************************************
DWORD WINAPI DTMFDialEnd(DWORD ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> DTMFDialEnd(%ld): ", ch);

#endif
    if (SsmApiIsOpen() == FALSE) return 1L;

    if (!ValidateAppCh(ch)) return 1L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpTxDtmf(pCh)) return 1L;

    LONG lResult;

    if (ChkTxDtmf(pCh)) lResult = 1L;
    else               lResult = 0L;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->l8A8U_DTMFDialEnd!=lResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->l8A8U_DTMFDialEnd = lResult;
        DVApiShowDWORD(ch, (DWORD)lResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return (DWORD) lResult;
}

void WINAPI Flash(DWORD ch, DWORD time)
{
// SsmTxFlash((int)ch, (WORD)time);  // masked by cxg,02.20,2002 for API-DEBUG

    //++++START++++ replaced by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> Flash(%ld, %ld): ", ch, time);

#endif
    if (SsmApiIsOpen() == FALSE) return;

    if (!ValidateAppCh((int)ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpTxFlash(pCh)) return;

    if (time < 32 || time > 1000)
    {
        wsprintf(szSsmErrMsg, "Error parameter. Flash time must be >=32ms and <=1000ms!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return;
    }

    TxFlash(pCh, (WORD)time);

#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    //++++END++++ replaced by cxg,02.20,2002 for API-DEBUG
}

DWORD WINAPI GetDTMF(DWORD ch)
{
// masked by cxg,02.20,2002 for API-DEBUG
// char  tempstr;
// int nResult = SsmGet1stDtmfClr((int)ch,&tempstr);
// if(nResult == 1) return (DWORD)tempstr;
// return  0;

    //++++START++++ replaced by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> GetDTMF(%ld): ", ch);

#endif
    if (SsmApiIsOpen() == FALSE) return 0L;

    if (!ValidateAppCh((int)ch)) return 0L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRxDtmf(pCh)) return 0L;

    DWORD dwResult;

    char tempstr;

    if (Get1stDtmfClr(pCh, &tempstr)) dwResult = (DWORD)tempstr;
    else                             dwResult = 0L;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->dw8A8U_GetDTMF!=dwResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->dw8A8U_GetDTMF = dwResult;

        if (dwResult > 0L) wsprintf(szDbgApi0, "return=%ld: 1stDtmfChar=%c", dwResult, tempstr);
        else            wsprintf(szDbgApi0, "return=%ld", dwResult);

        strcat(szDbgApi, szDbgApi0);

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return dwResult;

    //++++END++++ replaced by cxg,02.20,2002 for API-DEBUG
}

void WINAPI ClearDTMFBuf(DWORD ch)
{
// SsmClearRxDtmfBuf((int)ch); // masked by cxg,02.20,2002 for API-DEBUG

    //++++START++++ replaced by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ClearDTMFBuf(%ld): ", ch);

#endif
    if (SsmApiIsOpen() == FALSE) return;

    if (!ValidateAppCh((int)ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRxDtmf(pCh)) return;

    ClearRxDtmfBuf(pCh);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    //++++END++++ replaced by cxg,02.20,2002 for API-DEBUG
}

//???????????????????????????????????????????
/////add on
//return :
//       0: no dtmf; 1: have dtmf;
DWORD WINAPI GetDTMFStr(DWORD ch, char * buf)
{
// int nResult = SsmGetDtmfStr((int) ch,buf); // masked by cxg,02.20,2002 for API-DEBUG
// return (nResult==0||nResult==-1) ? 0 : 1L; // masked by cxg,02.20,2002 for API-DEBUG

    //++++START++++ replaced by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> GetDTMFStr(%ld, 0x%08lx): ", ch, (unsigned long)buf);

#endif
    if (SsmApiIsOpen() == FALSE) return 0;

    if (!ValidateAppCh((int)ch)) return 0;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRxDtmf(pCh)) return 0;

    LONG lResult = (LONG) GetDtmfStr(pCh, buf);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->l8A8U_GetDTMFStr!=lResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->l8A8U_GetDTMFStr = lResult;

        if (lResult > 0L) wsprintf(szDbgApi0, "return=%ld: DTMF=%s", lResult, buf);
        else           wsprintf(szDbgApi0, "return=%ld", lResult);

        strcat(szDbgApi, szDbgApi0);

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return (lResult <= 0L) ? 0L : 1L;

    //++++END++++ replaced by cxg,02.20,2002 for API-DEBUG
}

//RETURN:
// 0: receiving
// 1: operation finished because end-char is received or maximum length reached
// 2: operation failed because time out
DWORD WINAPI GetNum(DWORD ch, LPSTR buf, DWORD time, DWORD len, int endchar)
{
    char szEndChar[17];

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> GetNum(%ld, 0x%08lx, %ld, %ld, %c): ", ch, (unsigned long)buf, time, len, (char)endchar);

#endif
    if (SsmApiIsOpen() == FALSE) return 2L;

    if (!ValidateAppCh((int)ch)) return 2L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRxDtmf(pCh)) return 2L;

    if (!pCh->RxDtmfOp.b8A8UGetNumflag)
    {
        time = time * 1000 / Cfg.nSysIntTime; //add by wangjiang 2003.7.24 for 杭州亿利
        szEndChar[0] = (char)endchar;
        szEndChar[1] = '\0';
        EnterCriticalSection(&csThreadLock);
//  if(!SetWaitDtmf(pCh,(WORD)time,(WORD)len,(char)endchar,TRUE)) //masked by xxb, for 多个接收结束字符,2004.10.20

        if (!SetWaitDtmf(pCh, /*(WORD)*/time, (WORD)len, szEndChar, TRUE)) //added by xxb, for 多个接收结束字符,2004.10.20
        {
#ifdef SHP_A3_TRACE

            if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
            LeaveCriticalSection(&csThreadLock);

            return 2L;
        }
        else pCh->RxDtmfOp.b8A8UGetNumflag = TRUE;

        LeaveCriticalSection(&csThreadLock);
    }

    DWORD dwResult;

    switch (ChkWaitDtmf(pCh, buf))
    {
    case WAITDTMF_CHECKING:
        dwResult = 0L;
        break;

    case WAITDTMF_ENDCHAR:
    case WAITDTMF_MAXLEN:
        pCh->RxDtmfOp.b8A8UGetNumflag = FALSE;
        dwResult = 1L;
        break;

    case WAITDTMF_TIMEOUT:
        pCh->RxDtmfOp.b8A8UGetNumflag = FALSE;
        dwResult = 2L;
        break;
    }

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->dw8A8U_GetNum!=dwResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->dw8A8U_GetNum = dwResult;
        DVApiShowDWORD(ch, dwResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return dwResult;
}

/////////////////////////////////////////////////////////////////////////////////////
////////////////////// 8A8U: LINE CONTROL OPERATION /////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////

void WINAPI HangUp(DWORD ch)
{
    BOOL bResult;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> HangUp(%ld): ", ch);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh((int)ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case TUP_CH:

        if (!TupApiIsOpen()) return;

        //bResult = TupHangup(pCh);
        if (0xffff == pCh->wCicIndex) return;

        bResult = TupHangup(TupCfg.pCicInfo + pCh->wCicIndex);

        break;

        //++Start++added by ouyang for isup,2003.9.20
    case ISUP_CH:
        // bResult = IsupHangup(pCh);//masked by xxb, for new no voice res circuit,2005.07.28
        if (0xffff == pCh->wCicIndex) return;//added by xxb, for new no voice res circuit,2005.07.28

        bResult = IsupHangup(IsupCfg.pCicInfo + pCh->wCicIndex);//added by xxb, for new no voice res circuit,2005.07.28

        break;

        //++End++added by ouyang for isup,2003.9.20

    case ISDN_USER_CH:
        if (!ISDNApiIsOpen()) return;

        bResult = (ISDNHangup(USER_SIDE, ch) != -1);

        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return;

        bResult = (ISDNHangup(NET_SIDE, ch) != -1);

        break;

    case ANALOG_CH:
        bResult = AnalogHangup(pCh);

        break;

    case SS1_CH:
        bResult = SS1Hangup(pCh);

        break;

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;

        wsprintf(szSsmErrMsg, "Error: Operation not supported! ch=%d", pCh->nAppCh);

        break;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (bResult) DVApiShowOK(ch); //add param "ch" //added by xxh for write api to log, 2006.12.19
        else        DVApiShowError(ch);

    }

#endif
}

void WINAPI PickUp(DWORD ch)
{
    BOOL bResult = FALSE;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> PickUp(%ld): ", ch);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh((int)ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case TUP_CH:

        if (!TupApiIsOpen()) return;

        if (0xffff == pCh->wCicIndex) return;

        //bResult = TupPickup(pCh);
        bResult = TupPickup(TupCfg.pCicInfo + pCh->wCicIndex);

        break;

        //++Start++added by ouyang for isup,2003.9.20
    case ISUP_CH:
        // bResult = IsupPickup(pCh);//masked by xxb, for new no voice res circuit,2005.07.28
        if (0xffff == pCh->wCicIndex) return;//added by xxb, for new no voice res circuit,2005.07.28

        bResult = IsupPickup(IsupCfg.pCicInfo + pCh->wCicIndex);//added by xxb, for new no voice res circuit,2005.07.28

        break;

        //++End++added by ouyang for isup,2003.9.20

    case ISDN_USER_CH:
        if (!ISDNApiIsOpen()) return;

        bResult = (ISDNPickup(USER_SIDE, ch) != -1);

        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return;

        bResult = (ISDNPickup(NET_SIDE, ch) != -1);

        break;

    case ANALOG_CH:
        bResult = AnalogPickup(pCh);

        break;

    case SS1_CH:
        bResult = Ss1Pickup(pCh);

        break;

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;

        wsprintf(szSsmErrMsg, "Error: Operation not supported! ch=%d", pCh->nAppCh);

        break;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (bResult) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
        else        DVApiShowError(ch);
    }

#endif
}

///////////////////// RING GENERATING AND DETECTING ////////////////////////

DWORD WINAPI GetRing(DWORD ch)
{
    // masked by cxg,02.20,2002 for API-DEBUG
// int nResult = SsmGetRingFlag((int)ch);
// return (nResult==1) ? 1L : 0L;

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> GetRing(%ld): ", ch);

#endif
    if (!SsmApiIsOpen()) return 0L;

    if (!ValidateAppCh((int)ch)) return 0L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRingDetect(pCh)) return 0L;

    DWORD dwResult = (DWORD) GetRingFlag(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->dw8A8U_GetRing!=dwResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->dw8A8U_GetRing = dwResult;
        DVApiShowDWORD(ch, dwResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return dwResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

DWORD WINAPI DetectRing(DWORD ch)
{
    // masked by cxg,02.20,2002 for API-DEBUG
// int nResult = SsmGetRingCount((int)ch);
// return (nResult==-1) ? 0L : (DWORD)nResult;

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> DetectRing(%ld): ", ch);

#endif
    if (!SsmApiIsOpen()) return 0L;

    if (!ValidateAppCh((int)ch)) return 0L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRingDetect(pCh)) return 0L;

    DWORD dwResult = (DWORD) GetRingCount(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->dw8A8U_DetectRing!=dwResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->dw8A8U_DetectRing = dwResult;
        DVApiShowDWORD(ch, dwResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return dwResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

void WINAPI ClearRing(DWORD ch)
{
    // masked by cxg,02.20,2002 for API-DEBUG
// SsmClearRingCount((int)ch);

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ClearRing(%ld): ", ch);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh((int)ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRingDetect(pCh)) return;

    ClearRingCount(pCh);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}


/////////////////// SEND TONE /////////////////////////

void WINAPI SendBusyTone(int Ch)
{
    // masked by cxg,02.20,2002 for API-DEBUG
// SsmStopSendTone(Ch);
// SsmSendTone(Ch,1);

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SendBusyTone(%d): ", Ch);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh(Ch)) return;

    PCH_INFO pCh = &Board[pAppCh[Ch].nBId].pCh[pAppCh[Ch].nBCh];

    if (!QueryOpSendTone(pCh)) return;

    StopGenerateTone(pCh, TRUE);

    if (!StartGenerateTone(pCh, BUSY_TONE, 0L, 0L, TRUE))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(Ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(Ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

void WINAPI SendDialTone(int Ch)
{
    // masked by cxg,02.20,2002 for API-DEBUG
// SsmStopSendTone(Ch);
// SsmSendTone(Ch,0);

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SendDialTone(%d): ", Ch);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh(Ch)) return;

    PCH_INFO pCh = &Board[pAppCh[Ch].nBId].pCh[pAppCh[Ch].nBCh];

    if (!QueryOpSendTone(pCh)) return;

    StopGenerateTone(pCh, TRUE);

    if (!StartGenerateTone(pCh, DIAL_TONE, 0L, 0L, TRUE))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(Ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(Ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

void WINAPI SendRingEchoTone(int Ch)
{
    // masked by cxg,02.20,2002 for API-DEBUG
// SsmStopSendTone(Ch);
// SsmSendTone(Ch,2) ;

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SendRingEchoTone(%d): ", Ch);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh(Ch)) return;

    PCH_INFO pCh = &Board[pAppCh[Ch].nBId].pCh[pAppCh[Ch].nBCh];

    if (!QueryOpSendTone(pCh)) return;

    StopGenerateTone(pCh, TRUE);

    if (!StartGenerateTone(pCh, RINGECHO_TONE, 0L, 0L, TRUE))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(Ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(Ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

void WINAPI StopSendTone(int Ch)
{
    // masked by cxg,02.20,2002 for API-DEBUG
// SsmStopSendTone(Ch);

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> StopSendTone(%d): ", Ch);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh(Ch)) return;

    PCH_INFO pCh = &Board[pAppCh[Ch].nBId].pCh[pAppCh[Ch].nBCh];

    if (!QueryOpSendTone(pCh)) return;

    if (!StopGenerateTone(pCh, TRUE))
    {
        wsprintf(szSsmErrMsg, "Specified channel is not sending tone!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(Ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(Ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}


void WINAPI SetDelay(DWORD ch, DWORD delay)
{
    // masked by cxg,02.20,2002 for API-DEBUG
// SsmSetNoSoundDtrmTime((int)ch,delay*1000);

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SetDelay(%ld, %ld): ", ch, delay);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh((int)ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpBargeIn(pCh, TRUE)) return;

    pCh->BargeInOp.dwIsNoSoundDtrTime = (delay * 1000L) / BARGEIN_ANALYZE_PERIOD;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

//PARAMETRES:
// level: scale=0..10, lower the level value is, higher sensibility is set.
void  WINAPI SetLevel(DWORD ch, DWORD level)
{
    // appended by cxg,02.20,2002 for API-DEBUG
    int nResult;
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SetLevel(%ld, %ld): ", ch, level);

#endif
    if (level >= 11L)
    {
        // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            wsprintf(szDbgApi0, " warning: parameter out of range [0..10]! level=%ld", level);
            strcat(szDbgApi, szDbgApi0);
            //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
            OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
        }

#endif
        return;
    }

    int nBargeInSens;

    int LevelTab[11] = {15, 13, 11, 9, 7, 5, 4, 3, 2, 1, 0};

    if (level >= 11L) nBargeInSens = 0;
    else             nBargeInSens = LevelTab[level];

// SsmSetBargeInSens((int)ch,nBargeInSens); // masked by cxg,02.20,2002 for API-DEBUG

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh((int)ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpBargeIn(pCh, TRUE)) return;

    //nResult = (int) SetBargeInSens(pCh, nBargeInSens, &csThreadLock);
    nResult = (int) SetBargeInSens(pCh, nBargeInSens);  //add by wangjiang for Ver4.0 2003.5.20

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (!nResult) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
        else         DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

//RETURN:
// 0: no-vioce detected
// 1: no-vioce not detected
DWORD WINAPI DetectSound(DWORD ch)
{
    // masked by cxg,02.20,2002 for API-DEBUG
// return (SsmDetectNoSound((int)ch)==1) ? 0L : 1L;

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> DetectSound(%ld): ", ch);

#endif
    if (!SsmApiIsOpen()) return 1L;

    if (!ValidateAppCh((int)ch)) return 1L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpBargeIn(pCh, TRUE)) return 1L;

    DWORD dwResult = DetectNoSound(pCh) ? 0L : 1L;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->dw8A8U_DetectSound!=dwResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->dw8A8U_DetectSound = dwResult;
        DVApiShowDWORD(ch, dwResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return dwResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

void WINAPI SetPickSens(DWORD point)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SetPickSens(%ld): ", point);

#endif
    if (!SsmApiIsOpen()) return;

    DWORD dwMinVocDtrEnergy;

    if (point ==   0L) dwMinVocDtrEnergy = 10000L;
    else if (point <= 100L) dwMinVocDtrEnergy = point * 5000L;
    else if (point <= 200L) dwMinVocDtrEnergy = 500000L + (point - 100L) * 10000L;
    else                   dwMinVocDtrEnergy = 1500000L + (point - 200L) * 20000L;

    SetMinVocDtrEnergy8A8U(dwMinVocDtrEnergy);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
}

DWORD WINAPI GetPickUp(DWORD ch)
{
    // masked by cxg,02.20,2002 for API-DEBUG
// switch(SsmGetToneAnalyzeResult((int)ch))
// {
// case 6:
// case 7:
// case 8:
//  SsmClearToneAnalyzeResult((int)ch);
//  return 1;
// default:
//  return 0;
// }

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> GetPickUp(%ld): ", ch);

#endif
    if (!SsmApiIsOpen()) return 0L;

    if (!ValidateAppCh((int)ch)) return 0L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return 0L;

    DWORD dwResult;

    switch (pCh->ToneChkOp.nCurToneType)
    {
    case CHKTONE_VOICE:
    case CHKTONE_VOICEF1:
    case CHKTONE_VOICEF2:
        dwResult = 1L;
        ClearToneAnalyzeResult(pCh);
        break;

    default:
        dwResult = 0L;
        break;
    }

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->dw8A8U_GetPickUp!=dwResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->dw8A8U_GetPickUp = dwResult;
        DVApiShowDWORD(ch, dwResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return dwResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

DWORD WINAPI GetFax11(DWORD ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> GetFax11(%ld): ", ch);

#endif
    if (!SsmApiIsOpen()) return 0L;

    if (!ValidateAppCh((int)ch)) return 0L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return 0L;

    DWORD dwResult = GetVocFxFlag(pCh, 1, TRUE) ? 1L : 0L;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->dw8A8U_GetFax11!=dwResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->dw8A8U_GetFax11 = dwResult;
        DVApiShowDWORD(ch, dwResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return dwResult;
}

DWORD WINAPI GetFax21(DWORD ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> GetFax21(%ld): ", ch);

#endif
    if (!SsmApiIsOpen()) return 0L;

    if (!ValidateAppCh((int)ch)) return 0L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return 0L;

    DWORD dwResult = GetVocFxFlag(pCh, 2, TRUE) ? 1L : 0L;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->dw8A8U_GetFax21!=dwResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->dw8A8U_GetFax21 = dwResult;
        DVApiShowDWORD(ch, dwResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return dwResult;
}

DWORD WINAPI ToneCheck(DWORD ch)
{
    // masked by cxg,02.20,2002 for API-DEBUG
// switch (SsmGetToneAnalyzeResult((int)ch))
// {
// case 1:  return 2L;
// case 2:  return 1L;
// case 3:  return 3L;
// default: return 4L;
// }

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ToneCheck(%ld): ", ch);

#endif
    if (!SsmApiIsOpen()) return 4L;

    if (!ValidateAppCh((int)ch)) return 4L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return 4L;

    DWORD dwResult;

    switch (pCh->ToneChkOp.nCurToneType)
    {
    case 1:  dwResult = 2L; break;
    case 2:  dwResult = 1L; break;
    case 3:  dwResult = 3L; break;
    default: dwResult = 4L; break;
    }

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->dw8A8U_ToneCheck!=dwResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->dw8A8U_ToneCheck = dwResult;
        DVApiShowDWORD(ch, dwResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return dwResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

DWORD WINAPI GetBusyLen(DWORD ch)
{
    // masked by cxg,02.20,2002 for API-DEBUG
// int nResult = SsmGetBusyToneLen((int)ch);
// return (nResult==-1) ? 0 : (DWORD)nResult;

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> GetBusyLen(%ld): ", ch);

#endif
    if (!SsmApiIsOpen()) return 0L;

    if (!ValidateAppCh((int)ch)) return 0L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return 0L;

    DWORD dwResult = (DWORD) GetBusyToneLen(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->dw8A8U_GetBusyLen!=dwResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->dw8A8U_GetBusyLen = dwResult;
        DVApiShowDWORD(ch, dwResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return dwResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}





//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@ POWER-AMPLIFIER OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

//NOTE:
// This function is used only on SPP-D160 board for compatibility with PCM4/PCM8
// board driver
void WINAPI SetVolume(DWORD dwBoardId, DWORD dwVolume)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SetVolume(%ld, %ld): ", dwBoardId, dwVolume);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateBoardId((int)dwBoardId, FALSE)) return;

    PCH_INFO pCh = &Board[dwBoardId].pCh[0];

    if (!QueryOpPowerAmp(pCh, FALSE)) return;

    if (SetPowerAmpVlm(pCh, (int)dwVolume) == -1) return;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
}

//RETURN:
// -1:  error occured
// 0:  power amplifier is not supported by this channel
// 1:  power amplifier is supported by this channel
int WINAPI SsmQueryOpPowerAmp(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmQueryOpPowerAmp(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    int nResult = (int)QueryOpPowerAmp(pCh, FALSE);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmQueryOpPowerAmp!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmQueryOpPowerAmp = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

int WINAPI SsmSetPowerAmpVlm(int ch, int nVolume)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetPowerAmpVlm(%d, %d): ", ch, nVolume);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPowerAmp(pCh, TRUE)) return -1;

// return SetPowerAmpVlm(pCh, nVolume);  // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    if (SetPowerAmpVlm(pCh, nVolume) == -1) return -1;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

//NOTE:
// This function is for compatibility with PCM4/PCM8 board driver and can only used
// for REC_CH channel
void WINAPI PlayListen(DWORD dwBId, DWORD ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> PlayListen(%ld, %ld): ", dwBId, ch);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateBoardId((int)dwBId, FALSE)) return;

    PCH_INFO pChM = &Board[dwBId].pCh[0];      //suppose only channel 0 supports speaker operation

    if (!QueryOpBus(pChM)) return;

    if (!ValidateAppCh((int)ch)) return;

    PCH_INFO pChS = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpBus(pChS)) return;

// LinkToMonitor(pChS, pChM);  // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    if (!LinkToMonitor(pChS, pChM)) return;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

void WINAPI PlayListenNew(DWORD dwSpeakerCh, DWORD dwMonitorCh)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> PlayListenNew(%ld, %ld): ", dwSpeakerCh, dwMonitorCh);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh((int)dwSpeakerCh)) return;

    PCH_INFO pChS = &Board[pAppCh[dwSpeakerCh].nBId].pCh[pAppCh[dwSpeakerCh].nBCh];

    if (!QueryOpBus(pChS)) return;

    if (!ValidateAppCh((int)dwMonitorCh)) return;

    PCH_INFO pChM = &Board[pAppCh[dwMonitorCh].nBId].pCh[pAppCh[dwMonitorCh].nBCh];

    if (!QueryOpBus(pChM)) return;

// LinkToMonitor(pChS, pChM);  // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    if (!LinkToMonitor(pChS, pChM)) return;

#ifdef SHP_A3_TRACE
    //if (Cfg.bApiDbg) DVApiShowOK();//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	if (Cfg.bApiDbg)	//SC-4055
	{
		strcat(szDbgApi, "return=OK");
		OutputDbgviewMsg(dwSpeakerCh,dwMonitorCh,szDbgApi);
	}
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

//NOTE:
// This function is for compatibility with PCM4/PCM8 board driver and can only used
// for REC_CH channel
void WINAPI StopListen(DWORD dwBId)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> StopListen(%ld): ", dwBId);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateBoardId((int)dwBId, FALSE)) return;

    PCH_INFO pChM = &Board[dwBId].pCh[0];

    PSPKR_OP pM = &pChM->SpkrOp;

// if(pM->nSpeakerCh == -1) return; // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    if (pM->nSpeakerCh == -1)
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "operation not open");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return;
    }

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG

    PCH_INFO pChS = &Board[pAppCh[pM->nSpeakerCh].nBId].pCh[pAppCh[pM->nSpeakerCh].nBCh];

    UnLinkToMonitor(pChS->nAppCh, pChM->nAppCh);
}

//NOTE:
// This function is for compatibility with PCM4/PCM8 board driver and can only used
// for REC_CH channel
void WINAPI StopListenNew(DWORD dwSpeakerCh)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> StopListenNew(%ld): ", dwSpeakerCh);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh((int)dwSpeakerCh)) return;

    PCH_INFO pChS = &Board[pAppCh[dwSpeakerCh].nBId].pCh[pAppCh[dwSpeakerCh].nBCh];

    PSPKR_OP pS = &pChS->SpkrOp;

// if(pS->nMonitorCh == -1) return;  // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    if (pS->nMonitorCh == -1)
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "operation not open");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(dwSpeakerCh);

#endif
        return;
    }

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG

    PCH_INFO pChM = &Board[pAppCh[pS->nMonitorCh].nBId].pCh[pAppCh[pS->nMonitorCh].nBCh];

    UnLinkToMonitor(pChS->nAppCh, pChM->nAppCh);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(dwSpeakerCh);

#endif
}


//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@ POLAR REVERSE OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

//NOTE:
// This function is for compatibility with 8A8U board driver
DWORD WINAPI GetFZCount(DWORD ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> GetFZCount(%ld): ", ch);

#endif

    if (!SsmApiIsOpen()) return 0L;

    if (!ValidateAppCh((int)ch)) return 0L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPolarRvrs(pCh, TRUE)) return 0L;

// return (DWORD) GetPolarRvrsCnt(pCh);  // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    DWORD dwResult = (DWORD) pCh->PlrRvrsOp.wPolarRvrsCnt;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->dw8A8U_GetFZCount!=dwResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->dw8A8U_GetFZCount = dwResult;
        DVApiShowDWORD(ch, dwResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return dwResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG


}

int WINAPI SsmQueryOpPolarRvrs(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmQueryOpPolarRvrs(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    int nResult = (int) QueryOpPolarRvrs(pCh, FALSE);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmQueryOpPolarRvrs!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
	{
        pCh->nSsmQueryOpPolarRvrs = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

int WINAPI SsmGetPolarRvrsCount(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetPolarRvrsCount(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPolarRvrs(pCh, TRUE)) return -1;

    //+++start+++ added by jyp for sc-811 时发现的bug，顺手更正, [2008.4.11]
    if (!HwQueryOp(pAppCh[ch].nBId, pAppCh[ch].nBCh, HW_QUERY_OpDetectPolarRvrs))
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Unsupported operation! \"Ch=%d\"", pCh->nAppCh);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    //++++end++++ added by jyp for sc-811 时发现的bug，顺手更正, [2008.4.11]

    int nResult = (int) pCh->PlrRvrsOp.wPolarRvrsCnt;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg /*&& pCh->nSsmGetPolarRvrsCount!=nResult*/)
    {
//  pCh->nSsmGetPolarRvrsCount = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

//add by wangjiang 2002.5.23------begin

// Function name : SsmGetPciSerialNo
// Description     : Get the Pci Board Serial Number
// Return type  : DWORD WINAPI , if 0 failed. >0 the serial No
// Argument         : int nBId
DWORD WINAPI SsmGetPciSerialNo(int nBId)
{
    DWORD dwSerialNo;
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetPciSerialNo(%d): ", nBId);

#endif

    if (!SsmApiIsOpen()) return 0;

    if (!ValidateBoardId(nBId, FALSE)) return 0;

    dwSerialNo = HwGetSerialNo(nBId);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowDWORD(dwSerialNo);

#endif
    return dwSerialNo;
}

//add by wangjiang 2002.5.23------end


//add by wangjiang 2002.6.12------begin

// Function name : SsmSetFlag
// Description     :
// Return type  : int -1: unsupported operation. 1 : succeed. 0: failed.
// Argument         : int nBId
// Argument         : int nBCh
// Argument         : int nType
// Argument         : LONG lValue
int WINAPI SsmSetFlag(int ch, int nType, LONG lValue)
{
    int nBId, nBCh, nResult;
    WORD w;
    UCHAR uc;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmSetFlag(%d, %d, %d ): ", ch , nType, lValue);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    //Added by xxb for 模拟电话线被叫摘机检测新算法,2003.2.27
    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    /* //masked by cxg for looptest, 2002.08.27
     if(nType ==1 && (lValue<1 || lValue>6) )
     {
      wErrorCode = C_ERROR_INVALID_PARAMETER;
      wsprintf(szSsmErrMsg,"Parameter out of range! \"lValue=%d\"", lValue);
      APIDEBUG_APPEND_ERRMSG
      return -1;
     }

     nBId = pAppCh[ch].nBId;
     nBCh = pAppCh[ch].nBCh;
     nResult = HwDll[nBId].HwSetFlag(nBId, nBCh, nType, lValue);
    */
    //+START+ appended by cxg for looptest, 2002.08.27
    nBId = pAppCh[ch].nBId;

    nBCh = pAppCh[ch].nBCh;

	if(pCh->nHwChType == IPRR_CH || pCh->nHwChType == IPRA_CH)	return -1;

    switch (nType)
    {
        //+++BEGIN+++ Appended by xxb, for SsmRecToFileA回调时间可调, 2003.06.24
    case F_RECTOFILEA_CALLBACKTIME:
        //pCh->RecOp.dwAppSetCallbackTime = lValue;//masked by wangfeng for SC-1152, 2008.6.13
        //++Start++added by liuby for 小bug

        if (lValue < 16 || lValue > 4000)
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Parameter out of range! \"lValue=%d\"", lValue);
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        pCh->RecOp.dwAppSetCallbackTime = lValue;//added by wangfeng for SC-1152, 2008.6.13
		nResult = 1;//added by gaoliang for sc-1708 变量没有初始化，nType=6,7,8,14,16时会返回一个很大的值/2009/07/03
#ifdef OS_LINUX
        nResult = 1;
#endif
        //++End++added by liuby for 小bug
        break; //+++END+++ Appended by xxb, for SsmRecToFileA回调时间可调, 2003.06.24

    case F_RCVDTMFSENS:
        uc = (UCHAR) lValue;

        if (((uc & 0xF) < 1) || ((uc & 0xF) > 6)) //added by sh for 060921-bug-语音部-配置项ReceiveDtmfSensitive与设置函数的取值范围不一致， 2006.9.21
//  if(uc<=1 || uc>=6 ) //masked by sh for 060921-bug-语音部-配置项ReceiveDtmfSensitive与设置函数的取值范围不一致， 2006.9.21
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Parameter out of range! \"lValue=%d\"", lValue);
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        //+++START+++ added by sh for 060921-bug-语音部-配置项ReceiveDtmfSensitive与设置函数的取值范围不一致， 2006.9.21
        if ((uc >> 4) > 6)
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Parameter out of range! \"lValue=%d\"", lValue);
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        //+++ END +++ added by sh for 060921-bug-语音部-配置项ReceiveDtmfSensitive与设置函数的取值范围不一致， 2006.9.21

        nResult = HwSendMsgToSys(DLLCMD_SET_RCVDTMFSENS,
                                 nBId,
                                 nBCh,
                                 1,
                                 &uc,
                                 &csThreadLock);

        break;

    case F_TXDTMFAMP:
        nResult = HwSendMsgToSys(DLLCMD_SET_TXDTMFAMP,
                                 nBId,
                                 nBCh,
                                 sizeof(LONG),
                                 (PUCHAR) & lValue,
                                 &csThreadLock);

        break;

    case F_RCVPHONUMHOLDUP:
        if (lValue >= 0 && lValue < 3)
        {
            Board[nBId].pCh[nBCh].CallOp.ucRcvPhoNumHoldup = (UCHAR) lValue;
            nResult = 0;
        }
        else
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Parameter out of range! \"lValue=%d\"", lValue);
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        break;

        //+++BEGIN+++ Added by xxb for 模拟电话线被叫摘机检测新算法,2003.2.27
    case F_RELATIVEENGYHOOKDETECT:

        if (pCh->bEnOpBI && pCh->nHwChType == ANALOG_CH)
        {
            pCh->BargeInOp.bRelativeEngyHookDetect = (BOOL) lValue;
            nResult = 0;
        }
        else
        {
            wErrorCode = C_ERROR_UNSUPPORTED_OP;
            wsprintf(szSsmErrMsg, "Unsupported operation! \"nType=%d\"", nType);
            APIDEBUG_APPEND_ERRMSG
            nResult = -1;
        }

        break;

        //+++END+++ Added by xxb for 模拟电话线被叫摘机检测新算法,2003.2.27

        //+++BEGIN+++ Added by xxb,for 一号信令R2滤波点数不可调,2003.3.7
    case F_RXR2FILTERTIME: // nType =5

        if (lValue < 16 || lValue > 96)
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Parameter out of range! \"lValue=%d\"", lValue);
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        nResult = HwSendMsgToSys(DLLCMD_SET_RXR2FILTERTIME,

                                 nBId,
                                 nBCh,
                                 sizeof(LONG),
                                 (PUCHAR) & lValue,
                                 &csThreadLock);
        break;
        //+++BEGIN+++ Added by xxb,for 一号信令R2滤波点数不可调,2003.3.7

    case F_CALLERIDSTYLE:

        if (pCh->nBoardModel == SSM_ATP_24A_PCI) return 0;

        if (HwQueryOp(pCh->nBId, pCh->nBCh, HW_QUERY_OpCallerId))
        {
            if (lValue == 0) // DTMF CALLERID
            {
                if (pCh->RingChkOp.bCallerIdStyle == FSK_CALLERID)
                {
                    HwCloseCallerIdReceiver(pCh->nBId, pCh->nBCh);
                    EnableRxDtmf(pCh, TRUE);
                    pCh->RingChkOp.bCallerIdStyle = DTMF_CALLERID;
                }
            }
            else // FSK CallerId
            {
                if (pCh->RingChkOp.bCallerIdStyle == DTMF_CALLERID)
                {
                    HwStartCallerIdReceiver(pCh->nBId, pCh->nBCh);
                    EnableRxDtmf(pCh, FALSE);
                    pCh->RingChkOp.bCallerIdStyle = FSK_CALLERID;
                }
            }
			nResult = 1;//added by gaoliang for sc-1708 变量没有初始化，nType=6,7,8,14,16时会返回一个很大的值/2009/07/03
        }
        else
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "operation not supported or disable!ch=%d\n", pCh->nBCh);
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        break;

        //+++BEGIN+++ Added by xxb,for 来话上总线 DTMF切音,2004.04.19
    case F_InVoiceToBus:

        if (lValue != 0 && lValue != 1)
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Parameter out of range! \"lValue=%d\" must be 0 or 1 !!", lValue);
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        if (!HwQueryOp(pAppCh[ch].nBId, pAppCh[ch].nBCh, HW_QUERY_OpInVoiceToBus))
        {
            wErrorCode = C_ERROR_UNSUPPORTED_OP;
            wsprintf(szSsmErrMsg, "Unsupported operation! \"Ch=%d\"", pCh->nAppCh);
#ifdef SHP_A3_TRACE

            if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
            return -1;
        }

        uc = (UCHAR)lValue;

        nResult = HwSendMsgToSys(DLLCMD_SetInVoiceToBus,//modified by gaoliang for sc-1708 变量没有初始化，nType=6,7,8,14,16时会返回一个很大的值/2009/07/03
                       pCh->nBId,
                       //(UCHAR)pCh->nBCh,  //masked by yxh for 060720-bug-硬件组-16E1卡语音bin修改了DT切音效果不好的BUG，升级bin到最新驱动, 2006.7.20
                       pCh->nBCh, //added by yxh for 060720-bug-硬件组-16E1卡语音bin修改了DT切音效果不好的BUG，升级bin到最新驱动, 2006.7.20
                       sizeof(UCHAR),
                       (PUCHAR)&uc,
                       NULL);
        break;

    case F_ClearInVoiceOnRcvDtmf:

        if (lValue != 0 && lValue != 1)
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Parameter out of range! \"lValue=%d\" must be 0 or 1 !!", lValue);
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        if (!HwQueryOp(pAppCh[ch].nBId, pAppCh[ch].nBCh, HW_QUERY_OpClearInVoiceOnRcvDtmf))
        {
            wErrorCode = C_ERROR_UNSUPPORTED_OP;
            wsprintf(szSsmErrMsg, "Unsupported operation! \"Ch=%d\"", pCh->nAppCh);
#ifdef SHP_A3_TRACE

            if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
            return -1;
        }

        uc = (UCHAR)lValue;

        nResult = HwSendMsgToSys(DLLCMD_SetClearInVoiceOnRcvDtmf,
                                 pCh->nBId,
                                 //(UCHAR)pCh->nBCh,  //masked by yxh for 060720-bug-硬件组-16E1卡语音bin修改了DT切音效果不好的BUG，升级bin到最新驱动, 2006.7.20
                                 pCh->nBCh, //added by yxh for 060720-bug-硬件组-16E1卡语音bin修改了DT切音效果不好的BUG，升级bin到最新驱动, 2006.7.20
                                 sizeof(UCHAR),
                                 (PUCHAR) & uc,
                                 NULL);
        break;
        //+++END+++ Added by xxb,for 来话上总线 DTMF切音,2004.04.19

        //+++BEGIN+++ added by xxb,for 混音源上总线,2004.06.02
    case F_MixerResToBus:

        if (lValue != 0 && lValue != 1)
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Parameter out of range! \"lValue=%d\" must be 0 or 1 !!", lValue);
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        if (!HwQueryOp(pAppCh[ch].nBId, pAppCh[ch].nBCh, HW_QUERY_MixerResToBus))
        {
            wErrorCode = C_ERROR_UNSUPPORTED_OP;
            wsprintf(szSsmErrMsg, "Unsupported operation! \"Ch=%d\"", pCh->nAppCh);
#ifdef SHP_A3_TRACE

            if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
            return -1;
        }

        uc = (unsigned char)lValue;

        nResult = HwSendMsgToSys(DLLCMD_SetMixerResToBus,
                                 pCh->nBId,
                                 //(UCHAR)pCh->nBCh,  //masked by yxh for 060720-bug-硬件组-16E1卡语音bin修改了DT切音效果不好的BUG，升级bin到最新驱动, 2006.7.20
                                 pCh->nBCh, //added by yxh for 060720-bug-硬件组-16E1卡语音bin修改了DT切音效果不好的BUG，升级bin到最新驱动, 2006.7.20
                                 sizeof(UCHAR),
                                 (PUCHAR) & uc,
                                 NULL);
        break;
        //+++END+++ added by xxb,for 混音源上总线,2004.06.02

        //+++START+++ appended by cqb for 过滤语音中误判的DTMF , 2004.11.01
    case F_HighAndLowFreqEnScale:

        if (lValue < 0 || lValue > 100)
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Parameter out of range! \"lValue=%d\" must be 0~100!!", lValue);
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        uc = (UCHAR)lValue;

        nResult = HwSendMsgToSys(DLLCMD_SetHighAndLowFreqEnScale,
                                 pCh->nBId,
                                 //(UCHAR)pCh->nBCh,  //masked by yxh for 060720-bug-硬件组-16E1卡语音bin修改了DT切音效果不好的BUG，升级bin到最新驱动, 2006.7.20
                                 pCh->nBCh, //added by yxh for 060720-bug-硬件组-16E1卡语音bin修改了DT切音效果不好的BUG，升级bin到最新驱动, 2006.7.20
                                 sizeof(UCHAR),
                                 (PUCHAR) & uc,
                                 NULL);
        break;
    case F_DualAndAllFreqEnScale:

        if (lValue < 0 || lValue > 100)
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Parameter out of range! \"lValue=%d\" must be 0~100!!", lValue);
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        uc = (UCHAR)lValue;

        nResult = HwSendMsgToSys(DLLCMD_SetDualAndAllFreqEnScale,
                                 pCh->nBId,
                                 //(UCHAR)pCh->nBCh,  //masked by yxh for 060720-bug-硬件组-16E1卡语音bin修改了DT切音效果不好的BUG，升级bin到最新驱动, 2006.7.20
                                 pCh->nBCh, //added by yxh for 060720-bug-硬件组-16E1卡语音bin修改了DT切音效果不好的BUG，升级bin到最新驱动, 2006.7.20
                                 sizeof(UCHAR),
                                 (PUCHAR) & uc,
                                 NULL);
        break;
        //+++start+++ added by xxh for FskEchoCancelDelay, 2005.1.10
    case F_EchoCancelInFsk:

        if (!QueryOpFskEchoCancell(pCh)) return -1;

        SetFskEchoCanc(pCh, lValue);

        nResult = 1;

        break;

        //+++end+++  added by xxh for FskEchoCancelDelay, 2005.1.10

        //+++END+++ appended by cqb for 过滤语音中误判的DTMF , 2004.11.01
        //+++START+++ added by cxq for 广州同方振铃计数阀值, 2005.10.08
    case F_ChToRingingOnRingCnt:
        if (lValue < 0)
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Parameter out of range! \"lValue=%d\" must be >=0!!", lValue);
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        pCh->RingChkOp.wMaxRingCnt = (WORD)lValue;
		nResult = 1;//added by gaoliang for sc-1708 变量没有初始化，nType=6,7,8,14,16时会返回一个很大的值/2009/07/03
        break;
        //+++ END +++ added by cxq for 广州同方振铃计数阀值, 2005.10.08

        //+++START+++ added by yushu for 060808-BUG-上海灵讯-8B模拟卡多个外线通道在同一会议组时其中一个通道挂机，板卡检测到忙音后其他通道会误检测到忙音, 2006-11-7
    case F_ClearInVoiceOnRcv450Hz:

        if (lValue != 0 && lValue != 1)
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Parameter out of range! \"lValue=%d\" must be 0 or 1 !!", lValue);
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        if (!HwQueryOp(pAppCh[ch].nBId, pAppCh[ch].nBCh, HW_QUERY_OpClearInVoiceOnRcv450Hz))
        {
            wErrorCode = C_ERROR_UNSUPPORTED_OP;
            wsprintf(szSsmErrMsg, "Unsupported operation! \"Ch=%d\"", pCh->nAppCh);
#ifdef SHP_A3_TRACE

            if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
            return -1;
        }

        uc = (UCHAR)lValue;

        nResult = HwSendMsgToSys(DLLCMD_SetClearInVoiceOnRcv450Hz,
                                 pCh->nBId,
                                 pCh->nBCh,
                                 sizeof(UCHAR),
                                 (PUCHAR) & uc,
                                 NULL);
        break;
        //+++ END +++ added by yushu for 060808-BUG-上海灵讯-8B模拟卡多个外线通道在同一会议组时其中一个通道挂机，板卡检测到忙音后其他通道会误检测到忙音, 2006-11-7

        // +++begin+++ added by lgr for 上海凌汛上海凌汛收取主叫号码错误 2007.1.18
    case F_FSKMinGate:
        /*if (lValue < 0 && lValue > 255)
        {
         wErrorCode = C_ERROR_INVALID_PARAMETER;
         wsprintf(szSsmErrMsg,"Parameter out of range! \"lValue=%d\" must be 0 to 255 !!", lValue);
         APIDEBUG_APPEND_ERRMSG
         return -1;
        }*/

        if (!HwQueryOp(pAppCh[ch].nBId, pAppCh[ch].nBCh, HW_QUERY_OpSetFSKMinGate))
        {
            wErrorCode = C_ERROR_UNSUPPORTED_OP;
            wsprintf(szSsmErrMsg, "Unsupported operation! \"Ch=%d\"", pCh->nAppCh);
#ifdef SHP_A3_TRACE
            if (Cfg.bApiDbg) DVApiShowError();
#endif
            return -1;
        }

        w = (WORD)lValue;

        nResult = HwSendMsgToSys(DLLCMD_SetFSKMinGate,
                                 pCh->nBId,
                                 pCh->nBCh,
                                 sizeof(WORD),
                                 (PUCHAR) & w,
                                 NULL);
        break;
        //+++end+++ added by lgr for 上海凌汛收取主叫号码错误 2007.1.18
        //+++start+++ added by cxq for SHT-16C-CT/PCI/EC, 2007.07.25
    case F_SetAdjustCtl:

        if (lValue)
        {
            HwSetAdjustCtl(pCh->nBId, pCh->nBCh, 1);
        }
        else
        {
            HwSetAdjustCtl(pCh->nBId, pCh->nBCh, 0);
        }
		nResult = 1;//added by gaoliang for sc-1708 变量没有初始化，nType=6,7,8,14,16时会返回一个很大的值/2009/07/03

        break;

        //+++ end +++ added by cxq for SHT-16C-CT/PCI/EC, 2007.07.25

        //+++START+++added by gaoliang for SC-1109函数SsmSetFlag功能设置成功，但返回0失败2008/06/13
    case F_RCVPHONUMHOLDUPA:

        if (lValue >= 0 && lValue < 3)
        {
            Board[nBId].pCh[nBCh].CallOp.ucRcvPhoNumHoldup = (UCHAR) lValue;
            nResult = 1;
        }
        else
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Parameter out of range! \"lValue=%d\"", lValue);
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        break;

    case F_RELATIVEENGYHOOKDETECTA:

        if (lValue != 0 && lValue != 1)
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Parameter out of range! \"lValue=%d\" must be 0 or 1 !!", lValue);
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        if (pCh->bEnOpBI && pCh->nHwChType == ANALOG_CH)
        {
            pCh->BargeInOp.bRelativeEngyHookDetect = (BOOL) lValue;
            nResult = 1;
        }
        else
        {
            wErrorCode = C_ERROR_UNSUPPORTED_OP;
            wsprintf(szSsmErrMsg, "Unsupported operation! \"nType=%d\"", nType);
            APIDEBUG_APPEND_ERRMSG
            nResult = -1;
        }

        break;

    case F_RECTOFILEA_CALLBACKTIMEA:

        if (lValue < 16 || lValue > 4000)
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Parameter out of range! \"lValue=%d\"", lValue);
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        pCh->RecOp.dwAppSetCallbackTime = lValue;

        nResult = 1;
        break;
    case F_CALLERIDTYPE:

		if (pCh->nBoardModel == SSM_ATP_24A_PCI) return 0;  ////////liyun   修正ATP卡接收DTMF的问题。

        if (lValue != 0 && lValue != 1)
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Parameter out of range! \"lValue=%d\" must be 0 or 1 !!", lValue);
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        if (HwQueryOp(pCh->nBId, pCh->nBCh, HW_QUERY_OpCallerId))
        {
            if (lValue == 0) // DTMF CALLERID
            {
                if (pCh->RingChkOp.bCallerIdStyle == FSK_CALLERID)
                {
                    HwCloseCallerIdReceiver(pCh->nBId, pCh->nBCh);
                    EnableRxDtmf(pCh, TRUE);
                    pCh->RingChkOp.bCallerIdStyle = DTMF_CALLERID;
                }

                nResult = 1;
            }
            else // FSK CallerId
            {
                if (pCh->RingChkOp.bCallerIdStyle == DTMF_CALLERID)
                {
                    HwStartCallerIdReceiver(pCh->nBId, pCh->nBCh);
                    EnableRxDtmf(pCh, FALSE);
                    pCh->RingChkOp.bCallerIdStyle = FSK_CALLERID;
                }

                nResult = 1;
            }
        }
        else
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "operation not supported or disable!ch=%d\n", pCh->nBCh);
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        break;

    case F_InVoiceToBusA:

        if (lValue != 0 && lValue != 1)
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Parameter out of range! \"lValue=%d\" must be 0 or 1 !!", lValue);
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        if (!HwQueryOp(pAppCh[ch].nBId, pAppCh[ch].nBCh, HW_QUERY_OpInVoiceToBus))
        {
            wErrorCode = C_ERROR_UNSUPPORTED_OP;
            wsprintf(szSsmErrMsg, "Unsupported operation! \"Ch=%d\"", pCh->nAppCh);
#ifdef SHP_A3_TRACE

            if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
            return -1;
        }

        uc = (UCHAR)lValue;

        nResult = HwSendMsgToSys(DLLCMD_SetInVoiceToBus,
                                 pCh->nBId,
                                 pCh->nBCh,
                                 sizeof(UCHAR),
                                 (PUCHAR) & uc,
                                 NULL);
        break;
    case F_EchoCancelInFskA:

        if (lValue != 0 && lValue != 1)
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Parameter out of range! \"lValue=%d\" must be 0 or 1 !!", lValue);
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        if (!QueryOpFskEchoCancell(pCh)) return -1;

        SetFskEchoCanc(pCh, lValue);

        nResult = 1;

        break;

    case F_ChToRingingOnRingCntA:
        if (lValue < 0)
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Parameter out of range! \"lValue=%d\" must be >=0!!", lValue);
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

		if (lValue == 0)    ///liyun
			pCh->RingChkOp.wMaxRingCnt = 2;
		else
			pCh->RingChkOp.wMaxRingCnt = (WORD)lValue;

        nResult = 1;
        break;
    case F_SetAdjustCtlA:

        if (lValue != 0 && lValue != 1)
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Parameter out of range! \"lValue=%d\" must be 0 or 1 !!", lValue);
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        if (lValue)
        {
            HwSetAdjustCtl(pCh->nBId, pCh->nBCh, 1);
        }
        else
        {
            HwSetAdjustCtl(pCh->nBId, pCh->nBCh, 0);
        }

        nResult = 1;

        break;
        //+++END+++added by gaoliang for SC-1109函数SsmSetFlag功能设置成功，但返回0失败2008/06/13
		//+++start+++	added by wangfeng for sc-6102, 2011.04.11
	case F_CUTDTMFWHILERECORDING:
		if(lValue != 0 && lValue != 1)
		{
			wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Parameter out of range! \"lValue=%d\" must be 0 or 1 !!", lValue);
            APIDEBUG_APPEND_ERRMSG
				return -1;
		}

		if (!HwQueryOp(pCh->nBId, pCh->nBCh, HW_QUERY_OpCutDtmfWhileRecording))
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "operation not supported or disable!ch=%d\n", pCh->nBCh);
            APIDEBUG_APPEND_ERRMSG
				return -1;
        }

		uc = (UCHAR)lValue;
		nResult = HwSendMsgToSys(DLLCMD_CutDtmfWhileRecording, 
			nBId, 
			nBCh, 
			sizeof(UCHAR), 
			(PUCHAR)&uc,
			NULL);

		break;
		//+++ end +++	added by wangfeng for sc-6102, 2011.04.11
	/**start added by tlg for os-1643 2012.7.10********/
	case F_AlwaysDetectBargein:
		if(lValue != 0 && lValue != 1)
		{
			wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Parameter out of range! \"lValue=%d\" must be 0 or 1 !!", lValue);
            APIDEBUG_APPEND_ERRMSG
				return -1;
		}
		SetDetectBargeIn(pCh, lValue);
		nResult=1;
		break;
	/**end added by tlg for os-1643 2012.7.10********/

    default:
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Parameter out of range! \"nType=%d\"", nType);
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }

    //+END+ appended by cxg for looptest, 2002.08.27

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return nResult;
}


// Function name : SsmGetFlag
// Description     :
// Return type  : int -1: unsupported operation. 1 : succeed. 0: failed.
// Argument         : int ch
// Argument         : int nType
// Argument         : LONG* plValue
int WINAPI SsmGetFlag(int ch, int nType, LONG* plValue)
{
    int nBId, nBCh, nResult;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmGetFlag(%d, %d, %x ): ", ch, nType, plValue);
    }

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    //Added by xxb for 模拟电话线被叫摘机检测新算法,2003.2.27
    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    /* //masked by cxg for looptest, 2002.08.27
     nBId = pAppCh[ch].nBId;
     nBCh = pAppCh[ch].nBCh;

     nResult = HwDll[nBId].HwGetFlag(nBId, nBCh, nType, plValue);

     #ifdef SHP_A3_TRACE
     if(Cfg.bApiDbg) DVApiShowINT(nResult);
     #endif
    */
    //+START+ appended by cxg for looptest, 2002.08.27
    nBId = pAppCh[ch].nBId;

    nBCh = pAppCh[ch].nBCh;

	if(pCh->nHwChType == IPRR_CH || pCh->nHwChType == IPRA_CH)	return -1;

   switch (nType)
    {
        //+++BEGIN+++ Appended by xxb, for SsmRecToFileA回调时间可调, 2003.06.24
    case F_RECTOFILEA_CALLBACKTIME:
        *plValue = (LONG)pCh->RecOp.dwAppSetCallbackTime;
        break;//+++END+++ Appended by xxb, for SsmRecToFileA回调时间可调, 2003.06.24

    case F_RCVDTMFSENS:
    case F_TXDTMFAMP:
    case F_RXR2FILTERTIME:
        //+++BEGIN+++ Added by xxb,for 来话上总线 DTMF切音,2004.04.19
    case F_InVoiceToBus:
    case F_ClearInVoiceOnRcvDtmf:
        //+++END+++ Added by xxb,for 来话上总线 DTMF切音,2004.04.19
    case F_MixerResToBus: //added by xxb,for 混音源上总线,2004.06.02
        //+++START+++ appended by cqb for 过滤语音中误判的DTMF , 2004.11.01
    case F_HighAndLowFreqEnScale:
    case F_DualAndAllFreqEnScale:
        //+++END+++ appended by cqb for 过滤语音中误判的DTMF , 2004.11.01
    case F_FSKMinGate: //added by lgr for 上海凌汛收取主叫号码错误 2007.1.18
        nResult = HwDll[nBId].HwGetFlag(nBId, nBCh, nType, plValue);
        break;

    case F_RCVPHONUMHOLDUP:
        nResult = Board[nBId].pCh[nBCh].CallOp.ucRcvPhoNumHoldup;
        break;

        //+++BEGIN+++ Added by xxb for 模拟电话线被叫摘机检测新算法,2003.2.27
    case F_RELATIVEENGYHOOKDETECT:

        if (pCh->bEnOpBI && pCh->nHwChType == ANALOG_CH)
        {
            *plValue = (LONG)pCh->BargeInOp.bRelativeEngyHookDetect;
            nResult = 0;
        }
        else
        {
            wErrorCode = C_ERROR_UNSUPPORTED_OP;
            wsprintf(szSsmErrMsg, "Unsupported operation! \"nType=%d\"", nType);
            APIDEBUG_APPEND_ERRMSG
            nResult = -1;
        }

        break;

        //+++END+++ Added by xxb for 模拟电话线被叫摘机检测新算法,2003.2.27

    case F_CALLERIDSTYLE:

        if (pCh->bEnOpRingDetect)
        {
            *plValue = (LONG)pCh->RingChkOp.bCallerIdStyle;
            nResult = 1;
        }
        else return 0;

        break;

        //+++start+++ added by xxh for FskEchoCancelDelay, 2005.1.10
    case F_EchoCancelInFsk:
        * plValue = GetFskEchoCanc(pCh);

        return 0;

        //+++end+++ added by xxh for FskEchoCancelDelay, 2005.1.10

        //+++START+++ added by cxq for 广州同方振铃计数阀值, 2005.10.08
    case F_ChToRingingOnRingCnt:
        *plValue = (LONG)pCh->RingChkOp.wMaxRingCnt;

        break;

        //+++ END +++ added by cxq for 广州同方振铃计数阀值, 2005.10.08

        //+++start+++ added by xxb for 060105-new-北京华其先达-判别isdn在回铃状态时是否是因为alerting消息造成,2006.2.7
    case F_ISDNNet_WaitRemotePickup:
        if (pCh->nHwChType == ISDN_NET_CH &&
                pCh->CallOp.wCallStep == S_CALL_WAIT_REMOTE_PICKUP)
        {
            *plValue = (LONG)pCh->CallOp.nISDNNetWaitRemotePickup;
            return 0;
        }

        //add by JK for 天信-getflag得到消息类型 2007.12.10, 0
        else if (pCh->nHwChType == ISDN_USER_CH &&
                 (pCh->CallOp.wCallStep == S_CALL_WAIT_REMOTE_PICKUP) || (pCh->CallOp.wCallStep == S_ISDN_OUT_WAIT_ALERT))
        {
            *plValue = (LONG)pCh->CallOp.nISDNNetWaitRemotePickup;
            return 0;
        }

        //add by JK for 天信-getflag得到消息类型 2007.12.10, 1
        else return -1;

        break;

        //+++end+++ added by xxb for 060105-new-北京华其先达-判别isdn在回铃状态时是否是因为alerting消息造成,2006.2.7
//+++START+++added by gaoliang for SC-1109函数SsmSetFlag功能设置成功，但返回0失败2008/06/13
    case F_RCVPHONUMHOLDUPA:
        *plValue = (LONG)Board[nBId].pCh[nBCh].CallOp.ucRcvPhoNumHoldup;

        nResult = 0;

        break;

    case F_RELATIVEENGYHOOKDETECTA:
        if (pCh->bEnOpBI && pCh->nHwChType == ANALOG_CH)
        {
            *plValue = (LONG)pCh->BargeInOp.bRelativeEngyHookDetect;
            nResult = 0;
        }
        else
        {
            wErrorCode = C_ERROR_UNSUPPORTED_OP;
            wsprintf(szSsmErrMsg, "Unsupported operation! \"nType=%d\"", nType);
            APIDEBUG_APPEND_ERRMSG
            nResult = -1;
        }

        break;

    case F_RECTOFILEA_CALLBACKTIMEA:
        *plValue = (LONG)pCh->RecOp.dwAppSetCallbackTime;
        return 0;
    case F_CALLERIDTYPE:

        if (pCh->bEnOpRingDetect)
        {
            *plValue = (LONG)pCh->RingChkOp.bCallerIdStyle;
            nResult = 0;
        }
        else return -1;

        break;

    case F_InVoiceToBusA:
        nResult = HwDll[nBId].HwGetFlag(nBId, nBCh, nType, plValue);

        break;

    case F_EchoCancelInFskA:
        * plValue = GetFskEchoCanc(pCh);

        return 0;

    case F_ChToRingingOnRingCntA:
        *plValue = (LONG)pCh->RingChkOp.wMaxRingCnt;

        nResult = 0;

        break;

//+++END+++added by gaoliang for SC-1109函数SsmSetFlag功能设置成功，但返回0失败2008/06/13

        //+++START+++ added by yushu for 060808-BUG-上海灵讯-8B模拟卡多个外线通道在同一会议组时其中一个通道挂机，板卡检测到忙音后其他通道会误检测到忙音, 2006-11-7
        //by xxh edit
    case F_ClearInVoiceOnRcv450Hz:
        if (!HwQueryOp(pAppCh[ch].nBId, pAppCh[ch].nBCh, HW_QUERY_OpClearInVoiceOnRcv450Hz))
        {
            wErrorCode = C_ERROR_UNSUPPORTED_OP;
            wsprintf(szSsmErrMsg, "Unsupported operation! \"Ch=%d\"", pCh->nAppCh);
#ifdef SHP_A3_TRACE
            if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
#endif
            return -1;
        }

        nResult = HwDll[nBId].HwGetFlag(nBId, nBCh, nType, plValue);

        break;
        //+++ END +++ added by yushu for 060808-BUG-上海灵讯-8B模拟卡多个外线通道在同一会议组时其中一个通道挂机，板卡检测到忙音后其他通道会误检测到忙音, 2006-11-7



    default:
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Parameter out of range! \"nType=%d\"", nType);
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }

    //+END+ appended by cxg for looptest, 2002.08.27
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return=OK:  lValue = %d",
                 *plValue);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return nResult;
}

//add by wangjiang 2002.6.12------end

//+++start+++	added by wangfeng for sc-2459, 2009.04.03
int WINAPI SsmDstSetFlag(int ch, int nType, LONG lValue, PVOID pV)
{
	int nBId, nBCh, nResult;	
	WORD	w;
	
#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg){
		*DbgApiCh = ch;
		wsprintf(szDbgApi,"<API> SsmDstSetFlag(%d, %d, %d ): ", ch , nType, lValue);}
#endif
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch)) return -1;
	
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	
	nBId = pAppCh[ch].nBId;
	nBCh = pAppCh[ch].nBCh;
	switch(nType)
	{
	case F_SETVOICEDTMFFILTERFLAG:
		if(HwQueryOp(nBId, nBCh, HW_QUERY_OpCutDtmfWhileRecording))
		{
			w = (WORD)lValue;
			nResult = HwSendMsgToSys(DLLCMD_CutDtmfWhileRecording, 
				nBId, 
				nBCh, 
				sizeof(WORD), 
				(PUCHAR)&w,
				NULL);
		}
		else
		{
			wErrorCode = C_ERROR_UNSUPPORTED_OP;
			wsprintf(szSsmErrMsg,"Operation not supported on specified channel! \"nType=%d\"", nType);
			APIDEBUG_APPEND_ERRMSG
				return -1;
		}
		break;
	default:
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg,"Parameter out of range! \"nType=%d\"", nType);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	} 
	
#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) DVApiShowINT(ch, nResult);//add param "ch"	//added by xxh for write api to log, 2006.12.19
#endif
	
	return nResult;
}
//+++ end +++	added by wangfeng for sc-2459, 2009.04.03

//add by wangjiang 2002.7.30------begin
// Function name : SsmSetWaitAutoDialAnswerTime
// Description     : Set MaxWaitAutoDialAnswerTime as in the Shconfig.ini
//     : this function must be called before SsmAutoDial;
// Return type  : BOOL WINAPI , TURE: SUCCEED, FALSE: FAILED
// Argument         : WORD wSeconds
BOOL WINAPI SsmSetWaitAutoDialAnswerTime(WORD wSeconds)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetWaitAutoDialAnswerTime(%d): ", wSeconds);

#endif
    if (!SsmApiIsOpen()) return FALSE;

    if (wSeconds <= 0)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "wSeconds must > 0!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return FALSE;
    }

    Cfg.wMaxWaitAutoDialAnswerTime = wSeconds * 1000 / Cfg.nSysIntTime;

    //+++start+++ added by sh for supporting the other channels, 2008-03-05
    SS1Cfg.wSS1MaxWaitAutoDialAnswerTime = wSeconds * 1000 / Cfg.nSysIntTime;
    TupCfg.wTupMaxWaitAutoDialAnswerTime = wSeconds * 1000 / Cfg.nSysIntTime;
    IsupCfg.wIsupMaxWaitAutoDialAnswerTime = wSeconds * 1000 / Cfg.nSysIntTime;
	ISDNSetMaxWaitAutoDialAnswerTime(wSeconds);// added by yy for SC-3602, 2009.12.01
    //+++ end +++ added by sh for supporting the other channels, 2008-03-05
#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return TRUE;
}

//+++ Start +++	added by yy for SC-5215, 2010.08.24
// Function name : SsmSetWaitAutoDialAnswerTimeEx
// Description     : Set MaxWaitAutoDialAnswerTime as in the Shconfig.ini
//     : this function must be called before SsmAutoDial;
// Return type  : BOOL WINAPI , TURE: SUCCEED, FALSE: FAILED
// Argument         : int ch int nSeconds

int WINAPI SsmSetWaitAutoDialAnswerTimeEx(int ch, int nSeconds)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetWaitAutoDialAnswerTimeEx(%d, %d): ", ch, nSeconds);

#endif
	int nResult = -1;
    if (!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch)) return -1;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (nSeconds < 0)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "wSeconds must >= 0!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return -1;
    }
	
	switch (pCh->nHwChType)
    {
    case TUP_CH:

        if (!TupApiIsOpen()) return -1;

        if (0xffff == pCh->wCicIndex) return -1;

        nResult = TupSetMaxWaitAutoDialAnswerTime(TupCfg.pCicInfo + pCh->wCicIndex, nSeconds);

        break;

    case ISUP_CH:
        if (0xffff == pCh->wCicIndex) return -1;

        nResult = IsupSetMaxWaitAutoDialAnswerTime(IsupCfg.pCicInfo + pCh->wCicIndex, nSeconds);

        break;

    case ISDN_USER_CH:
        if (!ISDNApiIsOpen()) return -1;

        nResult = ISDNSetMaxWaitAutoDialAnswerTimeEx(USER_SIDE, ch, nSeconds);

        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return -1;

        nResult = ISDNSetMaxWaitAutoDialAnswerTimeEx(NET_SIDE, ch, nSeconds);

        break;

    case ANALOG_CH:
        nResult = AnalogSetMaxWaitAutoDialAnswerTime(pCh, nSeconds);

        break;

    case SS1_CH:
        nResult = SS1SetMaxWaitAutoDialAnswerTime(pCh, nSeconds);

        break;
	case SIP_CH:
        nResult = SipSetMaxWaitAutoDialAnswerTime(pCh, nSeconds);

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Error: Operation not supported! ch=%d", pCh->nAppCh);

#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowError();
#endif
        break;
    }
#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return nResult;
}
//+++ End +++	added by yy for SC-5215, 2010.08.24


// Function name : SsmGetWaitAutoDialAnswerTime
// Description     : Get MaxWaitAutoDialAnswerTime in the Cfg
// Return type  : BOOL WINAPI
// Argument         : WORD * pwSeconds
BOOL WINAPI SsmGetWaitAutoDialAnswerTime(WORD * pwSeconds)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetWaitAutoDialAnswerTime(%x): ", pwSeconds);

#endif
    if (!SsmApiIsOpen()) return FALSE;

    if (pwSeconds == NULL)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "pwSeconds must not be NULL!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return FALSE;
    }

    *pwSeconds = Cfg.wMaxWaitAutoDialAnswerTime * Cfg.nSysIntTime / 1000 ;

#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return TRUE;

}

//add by wangjiang 2002.7.30------end

//+++start+++	added by wangfeng for DST-24B Release, 2009.06.09
// Function name	: SsmGetDstChSNRofUplink(int ch)
// Description	    : Get uplink SNR value of DST channel
// Return type		: int WINAPI 
// Argument         : int ch
int WINAPI SsmGetDstChSNRofUplink(int ch)
{
#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmGetDstChSNRofUplink(%d): ", ch);
#endif
	if(!SsmApiIsOpen()) return -1;	
    if (!ValidateAppCh(ch)) return -1;

//	if(!HwQueryOp(pAppCh[ch].nBId,ch,HW_QUERY_OpSNR)) return -1;	//sc-3998
	if(!HwQueryOp(pAppCh[ch].nBId,pAppCh[ch].nBCh,HW_QUERY_OpSNR)) 
	{
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun for write api to log
#endif
		return -1;	//sc-3998
	}
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//added by liyun for write api to log
#endif	
	return pCh->ucSNR_Up;
}

// Function name	: SsmGetDstChSNRofDownlink(int ch)
// Description	    : Get downlink SNR value of DST channel
// Return type		: int WINAPI 
// Argument         : int ch
int WINAPI SsmGetDstChSNRofDownlink(int ch)
{
#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmGetDstChSNRofDownlink(%d): ", ch);
#endif
	if(!SsmApiIsOpen()) return -1;	
    if (!ValidateAppCh(ch)) return -1;

//	if(!HwQueryOp(pAppCh[ch].nBId,ch,HW_QUERY_OpSNR)) return -1;	//sc-3998
	if(!HwQueryOp(pAppCh[ch].nBId,pAppCh[ch].nBCh,HW_QUERY_OpSNR)) 
	{
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun for write api to log
#endif
		return -1;	//sc-3998
	}
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//added by liyun for write api to log
	
#endif	
	return pCh->ucSNR_Down;
}
//+++ end +++	added by wangfeng for DST-24B Release, 2009.06.09

//sc-4236
int WINAPI SsmGetDstChVoltageState(int ch)
{
#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmGetDstChVoltageState(%d): ", ch);
#endif
	if(!SsmApiIsOpen()) return -1;	
	if (!ValidateAppCh(ch)) return -1;

	if(!HwQueryOp(pAppCh[ch].nBId,pAppCh[ch].nBCh,HW_QUERY_OpVoltageState)) 
	{
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun for write api to log
#endif
		return -1;
	}
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//added by liyun for write api to log
#endif	
	return pCh->ucDSTVoltageState;
}
//sc-4236

//add by wangjiang 2002.8.14------begin
// Function name : SsmGetPolar
// Description     : 取得B型卡内线通道当前极性
// Description(new) : 取得B型卡内线, 外线, 录音通道当前极性
// Return type  : int WINAPI
// Argument         : int ch
int WINAPI SsmGetPolarState(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetPolarState(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    //if( !HwQueryOp(pAppCh[ch].nBId, ch,HW_QUERY_OpPolarRvrs) ) //masked by wangjiang 2002.8.27
// if( !HwQueryOp(pAppCh[ch].nBId, pAppCh[ch].nBCh, HW_QUERY_OpPolarRvrs) ) //add by wangjiang 2002.8.27//modified by jyp for 070329-bug-技术部-修正外线通道支持SsmSetPolarState的bug, 2007.4.16
// if( !HwQueryOp(pAppCh[ch].nBId, pAppCh[ch].nBCh, HW_QUERY_OpSendPolarRvrs))//modified by jyp for SC-811 SsmGetPolarState这个函数在4731及以前驱动中，可以对外线调用检测线路电压, [2008.4.11]
    if (!HwQueryOp(pAppCh[ch].nBId, pAppCh[ch].nBCh, HW_QUERY_OpSendPolarRvrs) && !HwQueryOp(pAppCh[ch].nBId, pAppCh[ch].nBCh, HW_QUERY_OpDetectPolarRvrs))
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Unsupported operation! \"Ch=%d\"", pCh->nAppCh);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    //int nResult = (int) HwGetPolarRvrs(pCh->nBId, pCh->nBCh); //masked by wangjiang for cPCI 2003.4.23

    POLAR_OP *p = &pCh->PlrRvrsOp; //add by wangjiang for cPCI 2003.4.23

    int nResult = p->ucPolarState ; //add by wangjiang for cPCI 2003.4.23

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
//  pCh->nSsmGetPolarRvrsCount = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}


// Function name : SsmSetPolar
// Description     : 设置B型卡坐席发送极性反转
// Return type  : int WINAPI
// Argument         : int ch
// Argument         : int nPolar
int WINAPI SsmSetPolarState(int ch, int nPolar)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetPolarState(%d,%d): ", ch,nPolar);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    //if( !HwQueryOp(pAppCh[ch].nBId, ch,HW_QUERY_OpPolarRvrs) ) //masked by wangjiang 2002.8.27
//++++start++++ masked by jyp for 070329-bug-技术部-修正外线通道支持SsmSetPolarState的bug, 2007.4.16
// if( !HwQueryOp(pAppCh[ch].nBId, pAppCh[ch].nBCh, HW_QUERY_OpPolarRvrs) ) //add by wangjiang 2002.8.27
//+++++end+++++ masked by jyp for 070329-bug-技术部-修正外线通道支持SsmSetPolarState的bug, 2007.4.16
//++++start++++  added by jyp for 070329-bug-技术部-修正外线通道支持SsmSetPolarState的bug, 2007.4.16
    if (!HwQueryOp(pAppCh[ch].nBId, pAppCh[ch].nBCh, HW_QUERY_OpSendPolarRvrs))
//+++++end+++++  added by jyp for 070329-bug-技术部-修正外线通道支持SsmSetPolarState的bug, 2007.4.16
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Unsupported operation! \"Ch=%d\"", pCh->nAppCh);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    if (nPolar < 0 || nPolar > 1)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Invalid Parameter! \"Ch=%d\"", pCh->nAppCh);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    int nResult = HwSetPolarState(pCh->nBId, pCh->nBCh, (UCHAR) nPolar);

    //add by wangjiang 2002.8.16---begin

    if (nResult == 0) //HwSetPolarState return FALSE.
    {
        wErrorCode = C_ERROR_SYSTEM;
        wsprintf(szSsmErrMsg, "Set Polar failed ! \"Ch=%d\"", pCh->nAppCh);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }
    else //HwSetPolarState return TRUE
        nResult = 0;

    //add by wangjiang 2002.8.16---end

    POLAR_OP *p = &pCh->PlrRvrsOp; //add by wangjiang for cPCI 2003.4.23

    p->ucPolarState = nPolar;  //add by wangjiang for cPCI 2003.4.23

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
//  pCh->nSsmGetPolarRvrsCount = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

//add by wangjiang 2002.8.14------end

//add by wangjiang 2002.8.22------begin

// Function name : SsmGetIntCount
// Description     :
// Return type  :
DWORD WINAPI SsmGetIntCount()
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetIntCount(): ");

#endif
	DWORD dwResult;
    if (!SsmApiIsOpen()) return 0xFFFFFFFF;

    //if(Cfg.nWhoSupplySysClock >= Cfg.nTotalBoards)//masked by xxh for open bus, 2003.6.24
    if ((Cfg.nWhoSupplySysClock >= Cfg.nTotalBoards) || (Cfg.nWhoSupplySysClock == -1))//added by xxh for open bus, 2003.6.24
        //return Board[0].dwHwIntCnt;//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		dwResult=Board[0].dwHwIntCnt;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    else
        //return Board[Cfg.nWhoSupplySysClock].dwHwIntCnt;//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		dwResult=Board[Cfg.nWhoSupplySysClock].dwHwIntCnt;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowDWORD(dwResult);
#endif
	return dwResult;
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

}

//add by wangjiang 2002.8.22------end

//add mjb for op-playdest 2002.08.29
int WINAPI SsmSetPlayDest(int ch, int nSelDest)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetPlayDest(%d,%d): ", ch, nSelDest);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

//+++BEGIN+++ added by xxb, for 10F call 0x00000000 error,2004.10.27
    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

//+++END+++ added by xxb, for 10F call 0x00000000 error,2004.10.27
    HwSetPlayDest(pAppCh[ch].nBId, pAppCh[ch].nBCh, nSelDest);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//added by mjb for 放音上总线的数据是否录回来 2003.01.14
int WINAPI SsmSetRecBack(int ch, int nRecBack)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetRecBack(%d,%d): ", ch, nRecBack);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!HwQueryOp(pAppCh[ch].nBId, pAppCh[ch].nBCh, HW_QUERY_OpRecBack))
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Unsupported operation! \"Ch=%d\"", pCh->nAppCh);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    HwSetRecBack(pAppCh[ch].nBId, pAppCh[ch].nBCh, nRecBack);

#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}


//added by ouyang 2002.12.4
// Function name : SsmSetUnimoduleState
// Description     : 设置B型卡联合模块直通状态
// Return type  : int WINAPI
// Argument         : int ch
// Argument         : int nLink 0表示直通，1表示断开
int WINAPI SsmSetUnimoduleState(int ch, int nLink)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetUnimoduleState(%d, %d): ", ch, nLink);//added %d nLink //modified by xxj for Q5321-53 2012.12.12

#endif
    if (!SsmApiIsOpen())
    {
        return -1;
    }

    if (!ValidateAppCh(ch))
    {
        return -1;
    }

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

//++++start++++ masked by jyp for 070329-bug-技术部-修正外线通道支持SsmSetPolarState的bug, 2007.4.16
// if( !HwQueryOp(pAppCh[ch].nBId, pAppCh[ch].nBCh, HW_QUERY_OpPolarRvrs)||(pCh->nHwChType!=ANALOG_CH) )
//+++++end+++++ masked by jyp for 070329-bug-技术部-修正外线通道支持SsmSetPolarState的bug, 2007.4.16
//++++start++++  added by jyp for 070329-bug-技术部-修正外线通道支持SsmSetPolarState的bug, 2007.4.16
// if(!HwQueryOp(pAppCh[ch].nBId, pAppCh[ch].nBCh, HW_QUERY_OpSendPolarRvrs)||(pCh->nHwChType!=ANALOG_CH) )//masked by gaoliang for SC-1806 调用函数SsmSetUnimoduleState对联合模块断开连接操作，函数返回提示为操作失败 /2008/10/15
    if (!HwQueryOp(pAppCh[ch].nBId, pAppCh[ch].nBCh, HW_QUERY_OpSetUnimoduleState) || (pCh->nHwChType != ANALOG_CH))//added by gaoliang for SC-1806 调用函数SsmSetUnimoduleState对联合模块断开连接操作，函数返回提示为操作失败 /2008/10/15
//+++++end+++++  added by jyp for 070329-bug-技术部-修正外线通道支持SsmSetPolarState的bug, 2007.4.16

    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Unsupported operation! \"Ch=%d\"", pCh->nAppCh);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    if (nLink < 0 || nLink > 1)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Invalid Parameter! \"Ch=%d\"", pCh->nAppCh);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    int nResult = HwSetPolarState(pCh->nBId, pCh->nBCh, (UCHAR) nLink);

    if (nResult == 0) //HwSetPolarState return FALSE.
    {
        wErrorCode = C_ERROR_SYSTEM;
        wsprintf(szSsmErrMsg, "Set UnimoduleState failed ! \"Ch=%d\"", pCh->nAppCh);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }
    else //HwSetPolarState return TRUE
        nResult = 0;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
//  pCh->nSsmGetPolarRvrsCount = nResult;
        DVApiShowINT(ch, nResult);
    }

#endif
    return nResult;
}

//add by wangjiang 2002.12.28 for open conference-----begin
//RETURN:
// -1: error occured.
// =0: operation succeed.
int WINAPI SsmGetOverallEnergyAllCh(int nBeginCh, int nChNum, PDWORD pdwEnergyTable)
{
    int nEndCh;
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmStartGetOverallEnergy(%d, %d, %x): ",
                 nBeginCh, nChNum, pdwEnergyTable);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(nBeginCh)) return -1;

    nEndCh = nBeginCh + nChNum - 1;

    if (!ValidateAppCh(nEndCh)) return -1;

	if (pdwEnergyTable==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pdwEnergyTable is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
    PCH_INFO pCh = &Board[pAppCh[nBeginCh].nBId].pCh[pAppCh[nBeginCh].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    pCh = &Board[pAppCh[nEndCh].nBId].pCh[pAppCh[nEndCh].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;


#ifdef OS_MSWIN
    __try
#endif
    {

        for (int k = nBeginCh; k < nBeginCh + nChNum; k++)
        {
            pCh = &Board[pAppCh[k].nBId].pCh[pAppCh[k].nBCh];
            *pdwEnergyTable++ = GetOverallEnergy(pCh);
        }
    }
#ifdef OS_MSWIN
    __except(EXCEPTION_EXECUTE_HANDLER)

    {
        wsprintf(szSsmErrMsg, "Invalid Parameter: pdwEnergyTable!");
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }
#endif

    APIDEBUG_RETURN_OK
    return 0;
}

//add by wangjiang 2002.12.28 for open conference-----end

//+++BEGIN+++ Added by xxb for 模拟电话线被叫摘机检测新算法,2003.2.27

//设置模拟电话线相对能量被叫摘机检测参数
//返回值 0:操作成功, -1:操作失败
int WINAPI SsmSetCalleeHookDetectP(int ch, // 通道号
                                   WORD wMulti, //预定倍数
                                   WORD wValidTime) //有效时间
{

    PCH_INFO pCh;
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmSetCalleeHookDetectP(%d, %u, %u ): ", ch , wMulti, wValidTime);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (pCh->bEnOpBI && pCh->nHwChType == ANALOG_CH)
    {
        if (wMulti == 1)
        {
            wsprintf(szSsmErrMsg, "Invalid Parameter: wMulti=%u!", wMulti);
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        if (wValidTime < (TONE_ANALYZE_PERIOD*2) && wValidTime > 0)
        {
            wsprintf(szSsmErrMsg, "Invalid Parameter: wValidTime=%u!", wValidTime);
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        if (wMulti == 0 && wValidTime == 0)
        {
            pCh->BargeInOp.wConfigMultiple = 4;//缺省值
            pCh->BargeInOp.wConfigValidCnt = 3;//缺省值
        }

        if (wMulti) pCh->BargeInOp.wConfigMultiple = wMulti;

        if (wValidTime) pCh->BargeInOp.wConfigValidCnt = wValidTime / TONE_ANALYZE_PERIOD;

#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg) DVApiShowINT(ch, 0);

#endif
        return 0;
    }
    else
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Unsupported operation! ");
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }
}

//读取模拟电话线相对能量被叫摘机检测参数
//返回值 0:操作成功, -1:操作失败
int WINAPI SsmGetCalleeHookDetectP(int ch, // 通道号
                                   PWORD pwMulti, //预定倍数
                                   PWORD pwValidTime) //有效时间
{

    PCH_INFO pCh;
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmSetCalleeHookDetectP(%d, %08x, %08x ): ", ch , pwMulti, pwValidTime);
    }

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (pCh->bEnOpBI && pCh->nHwChType == ANALOG_CH)
    {
        *pwMulti = pCh->BargeInOp.wConfigMultiple;
        *pwValidTime = pCh->BargeInOp.wConfigValidCnt * TONE_ANALYZE_PERIOD;
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowINT(ch, 0);

#endif
        return 0;
    }
    else
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Unsupported operation! ");
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }
}

//+++END+++ Added by xxb for 模拟电话线被叫摘机检测新算法,2003.2.27

//+++BEGIN+++ Added by xxb for 模拟电话线相对能量算法检测被叫摘机不适用于调用SsmTxDtmf()外拨及二次拨号,2003.3.7
int WINAPI SsmStartPickupAnalyze(int ch)
{
    PCH_INFO pCh;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmStartPickupAnalyze(%d): ", ch);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (pCh->bEnOpBI && pCh->nHwChType == ANALOG_CH)
    {
        PBARGEIN_OP pBargein;
        pBargein = &pCh->BargeInOp;

        pBargein->ucDetectionState = 1;
        pBargein->ucDetectionCnt = 0;
        pBargein->dwAverageEngy = 0;
        pBargein->dwMinEngy = 0xffffffff;
		APIDEBUG_RETURN_OK//added by gaoliang for sc-2789 日志文件SHLOG不能记录事件E_SYS_RemotePickup 2009/05/11
        return 0;
    }
    else
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Unsupported operation! ");
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }
}

int WINAPI SsmGetPickup(int ch)
{
    PCH_INFO pCh;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmGetPickup(%d): ", ch);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (pCh->bEnOpBI && pCh->nHwChType == ANALOG_CH)
    {
        //return (pCh->BargeInOp.ucDetectionState == 2);//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		int nResult=(pCh->BargeInOp.ucDetectionState == 2);
		APIDEBUG_RETURN_INT(nResult);
		return nResult;
		//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    }
    else
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Unsupported operation! ");
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }
}

//+++END+++ Added by xxb for 模拟电话线相对能量算法检测被叫摘机不适用于调用SsmTxDtmf()外拨及二次拨号,2003.3.7

//++Start++added by ouyang for adjustfilter,2003.3.19
//输入参数：
//      ch:通道号
//      wSize:滤波延迟的点数，0~31之间
//函数返回：
//  0：成功
//  -1：失败
//功能描述：
//    设置数字卡自适应滤波延迟的点数
//注意事项：
//    滤波延迟点数默认为12，点数不能大于31或小于0
int WINAPI SsmSetEchoCancelDelaySize(int ch, WORD wSize)
{
    PCH_INFO pCh;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetEchoCancelDelaySize(%d,%d): ", ch, wSize);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!HwQueryOp(pAppCh[ch].nBId, pAppCh[ch].nBCh, HW_QUERY_OpDelayFilterSize))
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Unsupported operation! \"Ch=%d\"", pCh->nAppCh);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    if (wSize > 31)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Invalid Parameter! \"Ch=%d\"", pCh->nAppCh);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    HwSetDelayFilterSize(pCh->nBId, pCh->nBCh, wSize);

#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg)
    {
        DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return 0;
}

//输入参数：
//      ch:通道号
//函数返回：
//  >=0：点数
//  -1：失败
//功能描述：
//    返回当前数字卡通道自适应滤波延迟的点数
WORD WINAPI SsmGetEchoCancelDelaySize(int ch)
{
    PCH_INFO pCh;
    WORD     wResult;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetEchoCancelDelaySize(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return WORD(-1);

    if (!ValidateAppCh(ch)) return WORD(-1);

    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!HwQueryOp(pAppCh[ch].nBId, pAppCh[ch].nBCh, HW_QUERY_OpDelayFilterSize))
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Unsupported operation! \"Ch=%d\"", pCh->nAppCh);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return WORD(-1);
    }

    wResult = HwGetDelayFilterSize(pCh->nBId, pCh->nBCh);

#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg)
    {
        DVApiShowINT(ch, wResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return wResult;
}

//++End++added by ouyang for adjustfilter,2003.3.19


//*************************************************************
//+++start+++ added by xxh for 北京强讯, 2002.03.22
//功能：设置全频能量的标识量
//参数：ch---通道
//  wOvrlEnrgLevel---设置参数
//返回：-1--失败
//  0--成功
int WINAPI SsmSetOvrlEnrgLevel(int ch, WORD wOvrlEnrgLevel)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetToneValue(%d,%u): ", ch, wOvrlEnrgLevel);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    if (!ValidateOvrlEnrgLevel(wOvrlEnrgLevel)) return -1;

    pCh->ToneChkOp.OvrlEnrgOP.wOutputFlag = wOvrlEnrgLevel;

    pCh->ToneChkOp.OvrlEnrgOP.wMaxTimeFlag = 0;

    pCh->ToneChkOp.OvrlEnrgOP.wInstantFlag &= 0x8000;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif

    return 0;
}


//功能：返回全频能量变化标识
//参数  ch--通道
//return:返回0xFFFF 失败
//   返回bit15：1/0--有/无信号
//    bit14：0
//    bit13~0：持续时间，单位8ms
WORD WINAPI SsmGetOvrlEnrgLevel(int ch)
{
    WORD wResult;
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetToneValue(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return 0xFFFF;

    if (!ValidateAppCh(ch)) return 0xFFFF;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return 0xFFFF;

    wResult = pCh->ToneChkOp.OvrlEnrgOP.wOutputFlag;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->wSsmGetOvrlEnrgLevel!=wResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->wSsmGetOvrlEnrgLevel = wResult;
        DVApiShowINT(ch, wResult);
    }

#endif
    return wResult;
}


//add by wangjiang for cPCI 2003.4.23--begin
int WINAPI SsmStopBoard(int nBId)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStopBoard(%d): ", nBId);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!QueryIsCompatcPCIBoard(nBId))
    {
        wErrorCode = C_ERROR_SYSTEM;
        wsprintf(szSsmErrMsg, "Board Can not be stopped.");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return -1;
    }

    switch (Board[nBId].nState)
    {
    case BS_NOT_INIT:
    case BS_STARTING:
    case BS_STOPPING:
    case BS_STOPPED:
        wErrorCode = C_ERROR_SYSTEM;
        wsprintf(szSsmErrMsg, "Board Can not be stopped.");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return -1;

    case BS_USABLE:
        Board[nBId].nState = BS_STOPPING;

        break;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return 0;
}


int WINAPI SsmStartBoard(int nBId)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStartBoard(%d): ", nBId);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!QueryIsCompatcPCIBoard(nBId))
    {
        wErrorCode = C_ERROR_SYSTEM;
        wsprintf(szSsmErrMsg, "Board Can not be started.");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return -1;
    }


    switch (Board[nBId].nState)
    {
    case BS_NOT_INIT:
    case BS_STARTING:
    case BS_STOPPING:
    case BS_USABLE:
        wErrorCode = C_ERROR_SYSTEM;
        wsprintf(szSsmErrMsg, "Board Can not be started.");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return -1;

    case BS_STOPPED:
        Board[nBId].nState = BS_STARTING;

        break;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return 0;
}

//add by wangjiang for cPCI 2003.4.23--end


//*******************************************************************************************
//功能：设置时间阀值
//参数：ch---通道
//  wMinTime---最小时间，滤波的时间门限值
//  wMaxTime---最大时间，在无跳变的情况下，标识量被重新赋值的时间门限
//返回：-1--失败
//  0--成功
int WINAPI SsmSetOvrlEnrgDtrmTime(int ch, WORD wMinTime, WORD wMaxTime)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetOvrlEnrgDtrmTime(%d, %d, %d): ", ch, wMinTime, wMaxTime);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1;

    if (!ValidateOvrlEnrgDtrmTime(wMinTime, wMaxTime)) return -1;

    if (wMinTime != 0)
    {
        wMinTime = (WORD)(OEF_QUERY_TIME / 2 + wMinTime);
        pCh->ToneChkOp.OvrlEnrgOP.wMinTime = (WORD) wMinTime / OEF_QUERY_TIME;
    }

    if (wMaxTime != 0)
    {
        wMaxTime = (WORD)(OEF_QUERY_TIME / 2 + wMaxTime);
        pCh->ToneChkOp.OvrlEnrgOP.wMaxTime = (WORD) wMaxTime / OEF_QUERY_TIME;
        pCh->ToneChkOp.OvrlEnrgOP.wMaxTimeFlag = 0;
        pCh->ToneChkOp.OvrlEnrgOP.wInstantFlag &= 0x8000;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//+++end+++  added by xxh for 北京强讯, 2002.03.22
//****************************************************************


//add by wangjiang 2003.7.3---begin
int WINAPI SsmGetChHdInfo(int ch, int * pnBId, int * pnBCh)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetChHdInfo(%d, 0x%x, 0x%x): ", ch, pnBId, pnBCh);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	if (pnBId==NULL||pnBCh==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pnBId or pnBCh is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
    if (pnBId != NULL)
        *pnBId = pCh->nBId;

    if (pnBCh != NULL)
        *pnBCh = pCh->nBCh;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//add by wangjiang 2003.7.3---end


//add by Jk Shi 2003.9.25, begin
//功能:通过板卡号和板卡上的通道号,得到应用通道号
//参数:  *AppchId 应用通道号
//   BrdId  板卡号
//   BrdChId  板卡通道号
int WINAPI SsmGetAppChId(int * AppchId, int BrdId, int BrdChId)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetAppChId(0x%x, %d, %d): ", AppchId, BrdId, BrdChId);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateBoardId(BrdId, TRUE)) return -1;

	if (AppchId==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : AppchId is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
    if (BrdChId < 0 || BrdChId >= Board[BrdId].nMaxBoardCh) return -1;

    PCH_INFO pCh = &Board[BrdId].pCh[BrdChId];

    *AppchId = pCh->nAppCh;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return 0;
}

//add by Jk Shi 2003.9.25, end



//add by wangjiang 2003.6.13----begin
//功能:将外线通道设置为通话状态. 用途:当外线自动呼出后,出现回铃后无声而挂起时,
//  有可能实际上是通话状态.但要由应用程序来决定.
//参数:  ch: 通道号
//   nState: 3,表示通道状态为通话.
int WINAPI SsmSetChState(int ch, int nState)
{
    PCALL_OP p;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetChState(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (pCh->nHwChType != ANALOG_CH || nState != S_CALL_TALKING)
        return -1;

    p = pCh->pCallOp;//modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28

    if (p->wCallStep == S_CALL_PENDING
            && (p->nPendingReason == ANALOGOUT_ECHO_NOVOICE
                || p->nPendingReason == ANALOGOUT_NOANSWER
                || p->nPendingReason == ANALOGOUT_NOVOICE
                || p->nPendingReason == ANALOGOUT_BUSYTONE //added by xxb,for 北京灵讯模拟外线通话后挂起可用函数设回通话状态,2004.07.27
                || p->nPendingReason == ANALOGOUT_TALKING_REMOTE_HANGUPED //added by xxb,for 北京灵讯模拟外线通话后挂起可用函数设回通话状态,2004.07.27
				|| p->nPendingReason == ANALOGOUT_NO_DIALTONE))	//added by fw for SC-4591, 2010.4.16
    {
        AnalogChCallProc(pCh, E_APP_SET_ANALOG_TO_TALKING);
    }
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowOK(ch);
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

    return 0;

}

//add by wangjiang 2003.6.13----end
//++Start++added by ouyang for spy,2003.7.28
int WINAPI SpyGetState(int nCic)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SpyGetState(%d): ", nCic);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!Spy_ValidateCic(nCic))return -1;

    int nResult = Spy_GetState(nCic);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) 
	{
		
        wsprintf(szDbgApi0, "return=%d", nResult);
        strcat(szDbgApi, szDbgApi0);
        Cic_OutputDbgviewMsg(nCic,szDbgApi);
	}

#endif
    return nResult;
}

int WINAPI SpyGetStateEx(int nCic,PSTATEEX pStateEx)
{
	int ch1,ch2;
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SpyGetStateEx(%d): ", nCic);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!Spy_ValidateCic(nCic))return -1;

	int nSpyCic = pAppSpyCIC[nCic].nSpyCic;
	int nSpyPcm = pAppSpyCIC[nCic].nSpyPcm;
	
	PSPYPCMINFO pS = &pSpyPCMInfo[nSpyPcm];
	
	PSPYCICINFO pSpyCicInfo = &pS->SpyCICInfo[nSpyCic];
	ch1=pSpyCicInfo->pCh[0]->nAppCh;
	ch2=pSpyCicInfo->pCh[1]->nAppCh;

    if (!ValidateAppCh(ch1)) return -1;
    if (!ValidateAppCh(ch2)) return -1;

    PCH_INFO pCh1 = &Board[pAppCh[ch1].nBId].pCh[pAppCh[ch1].nBCh];
    PCH_INFO pCh2 = &Board[pAppCh[ch2].nBId].pCh[pAppCh[ch2].nBCh];


	if (NULL == pStateEx)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "Invalid parameter : pStateEx is Null!");
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError(nCic);
#endif
		return  -1;
	}

	int nStatus=-1;

	//check if it record status
	if (QueryOpRec(pCh1))	//enable record.
	{
		nStatus = pCh1->RecOp.nEndReason;
		if (nStatus == 0)	//recording status
		{
			pStateEx->dwBytesRecorded=HwGetRecordedLen(pCh1->nBId, pCh1->nBCh);
			pStateEx->dwBytesProcessed=HwGetRecordedLen(pCh1->nBId, pCh1->nBCh);
			pStateEx->nStateEx=S_EX_RECORDING;
#ifdef SHP_A3_TRACE
			if(Cfg.bApiDbg )
			{
				wsprintf(szDbgApi0, "return=(%d)", 0);
				strcat(szDbgApi, szDbgApi0);
				OutputDbgviewMsg(nCic, szDbgApi); //added by xxh for write api to log, 2006.9.21
			}	
#endif
			return 0;
		}
	}

	if (QueryOpRec(pCh2))	//enable record.
	{
		nStatus = pCh2->RecOp.nEndReason;
		if (nStatus == 0)	//recording status
		{
			pStateEx->dwBytesRecorded=HwGetRecordedLen(pCh2->nBId, pCh2->nBCh);
			pStateEx->dwBytesProcessed=HwGetRecordedLen(pCh2->nBId, pCh2->nBCh);
			pStateEx->nStateEx=S_EX_RECORDING;
#ifdef SHP_A3_TRACE
			if(Cfg.bApiDbg )
			{
				wsprintf(szDbgApi0, "return=(%d)", 0);
				strcat(szDbgApi, szDbgApi0);
				OutputDbgviewMsg(nCic, szDbgApi); //added by xxh for write api to log, 2006.9.21
			}	
#endif
			return 0;
		}
	}


	//getting dtmf
    if (QueryOpRxDtmf(pCh1))
	{
		nStatus = pCh1->RxDtmfOp.wWaitDtmfResult;
		if (nStatus == 0)	//checking dtmf status
		{
			pStateEx->nStateEx=S_EX_GETTINGDIGITS;
			pStateEx->dwBytesRecorded=HwGetRecordedLen(pCh1->nBId, pCh1->nBCh);
#ifdef SHP_A3_TRACE
			if(Cfg.bApiDbg )
			{
				wsprintf(szDbgApi0, "return=(%d)", 0);
				strcat(szDbgApi, szDbgApi0);
				OutputDbgviewMsg(nCic, szDbgApi); //added by xxh for write api to log, 2006.9.21
			}	
#endif
			return 0;
		}
	}

    if (QueryOpRxDtmf(pCh2))
	{
		nStatus = pCh2->RxDtmfOp.wWaitDtmfResult;
		if (nStatus == 0)	//checking dtmf status
		{
			pStateEx->nStateEx=S_EX_GETTINGDIGITS;
			pStateEx->dwBytesRecorded=HwGetRecordedLen(pCh2->nBId, pCh2->nBCh);
#ifdef SHP_A3_TRACE
			if(Cfg.bApiDbg )
			{
				wsprintf(szDbgApi0, "return=(%d)", 0);
				strcat(szDbgApi, szDbgApi0);
				OutputDbgviewMsg(nCic, szDbgApi); //added by xxh for write api to log, 2006.9.21
			}	
#endif
			return 0;
		}
	}

	//get cic state
	nStatus = Spy_GetState(nCic);

	if (nStatus == S_CALL_UNAVAILABLE)
	{
		pStateEx->nStateEx=S_EX_NOTOPEND;
		pStateEx->dwBytesRecorded=(HwGetRecordedLen(pCh1->nBId, pCh1->nBCh)!=0)?HwGetRecordedLen(pCh1->nBId, pCh1->nBCh):HwGetRecordedLen(pCh2->nBId, pCh2->nBCh);
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg )
		{
			wsprintf(szDbgApi0, "return=(%d)", 0);
			strcat(szDbgApi, szDbgApi0);
			OutputDbgviewMsg(nCic, szDbgApi); //added by xxh for write api to log, 2006.9.21
		}	
#endif
		return 0;
	}


	pStateEx->nStateEx=S_EX_IDLE;	//last is idle
	pStateEx->dwBytesRecorded=(HwGetRecordedLen(pCh1->nBId, pCh1->nBCh)!=0)?HwGetRecordedLen(pCh1->nBId, pCh1->nBCh):HwGetRecordedLen(pCh2->nBId, pCh2->nBCh);
#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg )
	{
		wsprintf(szDbgApi0, "return=(%d)", 0);
		strcat(szDbgApi, szDbgApi0);
		OutputDbgviewMsg(nCic, szDbgApi); //added by xxh for write api to log, 2006.9.21
	}	
#endif
	return 0;

}



//+++START+++ Add by pgy SC-2608 for 提供哪一方先挂机的接口,2009/03/25
DWORD WINAPI SpyGetHangupInfo(int nCic)
{
#ifdef SHP_A3_TRACE 
    APIDEBUG_PROLOG();	
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SpyGetHangupInfo(%d): ", nCic);
#endif
	if(!SsmApiIsOpen()) return -1;
	if(!Spy_ValidateCic(nCic))return -1;

	DWORD dwResult = Spy_GetHangupInfo(nCic);

#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) DVApiShowINT(dwResult);
#endif
	return dwResult;
}
//+++END+++ Add by pgy SC-2608 for 提供哪一方先挂机的接口,2009/03/25


//返回主叫号码长度和主叫号码
int  WINAPI SpyGetCallerId(int nCic, char *pcCid)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SpyGetCallerId(%d): ", nCic);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!Spy_ValidateCic(nCic))return -1;

	if (pcCid ==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pszCallingPartyNumber  is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
	
    int nResult = Spy_GetCallerId(nCic, pcCid);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (nResult > 0)
            wsprintf(szDbgApi0, "return=%d:  received phone-number=%s", nResult, pcCid);
        else
            wsprintf(szDbgApi0, "return=%d", nResult);

        strcat(szDbgApi, szDbgApi0);

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        Cic_OutputDbgviewMsg(nCic,szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif

    return nResult;
}

int  WINAPI SpyGetCalleeId(int nCic, char *pcCid)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SpyGetCalleeId(%d): ", nCic);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!Spy_ValidateCic(nCic))return -1;

		if (pcCid==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pszCalledPartyNumber is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}

    int nResult = Spy_GetCalleeId(nCic, pcCid);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (nResult > 0)
            wsprintf(szDbgApi0, "return=%d:  received phone-number=%s", nResult, pcCid);
        else
            wsprintf(szDbgApi0, "return=%d", nResult);

        strcat(szDbgApi, szDbgApi0);

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        Cic_OutputDbgviewMsg(nCic,szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return nResult;
}


int  WINAPI SpyGetCalleeType(int nCic)
{
#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SpyGetCalleeType(%d): ", nCic);
#endif
	if(!SsmApiIsOpen()) return -1;		//modify by yy for SC-4153, 2010.01.15
	if(!Spy_ValidateCic(nCic))return -1;//modify by yy for SC-4153, 2010.01.15

	int nType = Spy_GetCalleeType(nCic);

#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) 
	{
		wsprintf(szDbgApi0,"return=%d",nType);
		//OutputDebugString(szDbgApi);	//masked by xxh for write api to log, 2006.12.14
		OutputDbgviewMsg(szDbgApi);		//added by xxh for write api to log, 2006.12.14
	}
#endif
	return nType;
}

int  WINAPI SpyGetCallerType(int nCic)
{
#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SpyGetCallerType(%d): ", nCic);
#endif
	if(!SsmApiIsOpen()) return -1;		//modify by yy for SC-4153, 2010.01.15
	if(!Spy_ValidateCic(nCic))return -1;//modify by yy for SC-4153, 2010.01.15

	int nType = Spy_GetCallerType(nCic);

#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) 
	{
		wsprintf(szDbgApi0,"return=%d",nType);
		//OutputDebugString(szDbgApi);	//masked by xxh for write api to log, 2006.12.14
		OutputDbgviewMsg(szDbgApi);		//added by xxh for write api to log, 2006.12.14
	}
#endif
	return nType;
}

int  WINAPI SpyGetCallInCh(int nCic)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SpyGetCallInCh(%d): ", nCic);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!Spy_ValidateCic(nCic))return -1;

    int nResult = Spy_GetCallInCh(nCic);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
	{
		if (nResult == -1)
		{
			DVApiShowError(nCic);
		}
		else
		{
			wsprintf(szDbgApi0, "return=%d", nResult);
            strcat(szDbgApi, szDbgApi0);
            Cic_OutputDbgviewMsg(nCic,szDbgApi);
		}
	}
#endif
    return nResult;
}

int  WINAPI SpyGetCallOutCh(int nCic)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SpyGetCallOutCh(%d): ", nCic);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!Spy_ValidateCic(nCic))return -1;

    int nResult = Spy_GetCallOutCh(nCic);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
	{
		if (nResult == -1)
		{
			DVApiShowError(nCic);
		}
		else
		{
			wsprintf(szDbgApi0, "return=%d", nResult);
			strcat(szDbgApi, szDbgApi0);
            Cic_OutputDbgviewMsg(nCic,szDbgApi);
		}
	}
#endif
    return nResult;
}

int  WINAPI SpyGetLinkStatus(int nSpyPcmNo, UCHAR ucFlag)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SpyGetLinkStatus(%d,%d): ", nSpyPcmNo, ucFlag);

#endif
    if (!SsmApiIsOpen()) return -1;

    //if(!Spy_ValidateCic(nSpyPcmNo))return -1;

    int nResult = Spy_GetLinkStatus(nSpyPcmNo, ucFlag);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowINT(nResult);

#endif
    return nResult;
}

int  WINAPI SpyGetMaxCic()
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SpyGetMaxCic(): ");

#endif
    if (!SsmApiIsOpen()) return -1;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowINT(SpyInfo.nMaxSpyCIC);

#endif
    return SpyInfo.nMaxSpyCIC;
}

int  WINAPI SpyRecToFile(int    nCic,      WORD  wDirection,
                         LPSTR  pszFileName, int   nCodecFormat,
                         DWORD  dwStartPos, DWORD dwBytes, DWORD dwTime,
                         int    nMask)
{
    BOOL bResult;
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SpyRecToFile(%d, %d, %s, %d, %ld, %ld, %ld, %d): ", nCic, wDirection, pszFileName, nCodecFormat,
                                  dwStartPos, dwBytes, dwTime, nMask);

#endif
    //+++start+++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25

    if (strlen(pszFileName) >= MAX_PATH)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Length of pszFileName must less than %d", MAX_PATH);
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowError();
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }

    //+++ end +++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25

    if (!SsmApiIsOpen()) return -1;

    if (!Spy_ValidateCic(nCic))return -1;

    if ((nMask == 1) && (dwTime >= 0x20000000))
        dwTime = 0xffffffff;


    //+++START+++added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
    if (G729A_EX == nCodecFormat)
    {
        nCodecFormat = G729A;
    }

    //+++END+++added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14

    bResult = Spy_RecToFile(nCic, wDirection, pszFileName,
                            nCodecFormat, dwStartPos, dwBytes,
                            dwTime, nMask, NULL, NULL, NULL);

    if (bResult)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowOK(nCic);

#endif
        return 0;
    }
    else
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(nCic);

#endif
        return -1;
    }
}

//+++start+++ added by yy for SC-4536, 文件录音接口
/*********************************************************************************/
//函数名:SpyRecToFileA
//功能:启动文件录音任务
//参数:
//nCic: in, SpyCic的逻辑编号;
//wDirection:: in,设置录音信号源，取值范围：
//				0：只录制主叫方的声音。驱动程序自动在与nCic绑定的主叫方通道上调用SsmRecToFile函数，因此，相关的输出消息也在主叫方通道上返回;
//				1：只录制被叫方的声音。驱动程序自动在与nCic绑定的被叫方通道上调用SsmRecToFile函数，因此，相关的输出消息也在被叫方通道上返回;
//				2：混合录制主叫方与被叫方的声音。驱动程序自动在与nCic绑定的被叫方通道上调用SsmRecToFile函数，因此，相关的输出消息也在被叫方通道上返回;
//pszFileName: in, 文件名称
//nCodecFormat: in,录音数据的编码格式;
//pBuf: in/out,录音缓冲区的首地址指针，由应用程序分配空间;
//dwTime: in,设置需要录制的语音数据的总时长，单位为毫秒。
//nMask: in,设置停止录音的方式。取值范围：
//              0：以dwBytes参数作为停止录音的条件
//              1：以dwTime参数作为停止录音的条件
//pfnCallbackA :in ,设置回调函数指针
//返回值: -1: 失败,
//		   0: 成功.
/*********************************************************************************/
int  WINAPI SpyRecToFileA(int    nCic,      WORD  wDirection,
                         LPSTR  pszFileName, int   nCodecFormat,
                         DWORD  dwStartPos, DWORD dwBytes, DWORD dwTime,
                         int    nMask, LPRECTOMEM pfnCallbackA)
{
    BOOL bResult;
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SpyRecToFileA(%d, %d, %s, %d, %ld, %ld, %ld, %d, %08x): ", nCic, wDirection, pszFileName, nCodecFormat,
                                  dwStartPos, dwBytes, dwTime, nMask, pfnCallbackA);

#endif

    if (strlen(pszFileName) >= MAX_PATH)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Length of pszFileName must less than %d", MAX_PATH);
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowError();
        return -1;
    }
#endif														
    if (!SsmApiIsOpen()) return -1;

    if (!Spy_ValidateCic(nCic))return -1;

    if ((nMask == 1) && (dwTime >= 0x20000000))
        dwTime = 0xffffffff;

    if (G729A_EX == nCodecFormat)
    {
        nCodecFormat = G729A;
    }
    bResult = Spy_RecToFile(nCic, wDirection, pszFileName,
                            nCodecFormat, dwStartPos, dwBytes,
                            dwTime, nMask, pfnCallbackA, NULL, NULL);

    if (bResult)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowOK(nCic);

#endif
        return 0;
    }
    else
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(nCic);

#endif
        return -1;
    }
}

//+++start+++ added by yy for SC-4536, 文件录音接口
/*********************************************************************************/
//函数名:SpyRecToFileB
//功能:启动文件录音任务
//参数:
//nCic: in, SpyCic的逻辑编号;
//wDirection:: in,设置录音信号源，取值范围：
//				0：只录制主叫方的声音。驱动程序自动在与nCic绑定的主叫方通道上调用SsmRecToFile函数，因此，相关的输出消息也在主叫方通道上返回;
//				1：只录制被叫方的声音。驱动程序自动在与nCic绑定的被叫方通道上调用SsmRecToFile函数，因此，相关的输出消息也在被叫方通道上返回;
//				2：混合录制主叫方与被叫方的声音。驱动程序自动在与nCic绑定的被叫方通道上调用SsmRecToFile函数，因此，相关的输出消息也在被叫方通道上返回;
//pszFileName: in, 文件名称
//nCodecFormat: in,录音数据的编码格式;
//pBuf: in/out,录音缓冲区的首地址指针，由应用程序分配空间;
//dwTime: in,设置需要录制的语音数据的总时长，单位为毫秒。
//nMask: in,设置停止录音的方式。取值范围：
//              0：以dwBytes参数作为停止录音的条件
//              1：以dwTime参数作为停止录音的条件
//pfnCallbackB :in ,设置回调函数指针
//pVoid: PVOID类型的指针，用于将应用程序的对象指针透明地传输给回调函数pfnCallbackB

//返回值: -1: 失败,
//		   0: 成功.
/*********************************************************************************/
int  WINAPI SpyRecToFileB(int    nCic,      WORD  wDirection,
                         LPSTR  pszFileName, int   nCodecFormat,
                         DWORD  dwStartPos, DWORD dwBytes, DWORD dwTime,
                         int    nMask, LPRECTOMEMB pfnCallbackB, PVOID pVoid)
{
    BOOL bResult;

#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SpyRecToFileB(%d, %d, %s, %d, %ld, %ld, %ld, %d, %08x, %08x): ", nCic, wDirection, pszFileName, nCodecFormat,
                                  dwStartPos, dwBytes, dwTime, nMask, pfnCallbackB, pVoid);

#endif

    if (strlen(pszFileName) >= MAX_PATH)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Length of pszFileName must less than %d", MAX_PATH);
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowError();
#endif
        return -1;
    }


    if (!SsmApiIsOpen()) return -1;

    if (!Spy_ValidateCic(nCic))return -1;

    if ((nMask == 1) && (dwTime >= 0x20000000))
        dwTime = 0xffffffff;

    if (G729A_EX == nCodecFormat)
    {
        nCodecFormat = G729A;
    }

    bResult = Spy_RecToFile(nCic, wDirection, pszFileName,
                            nCodecFormat, dwStartPos, dwBytes,
                            dwTime, nMask, NULL, pfnCallbackB,pVoid);

    if (bResult)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowOK(nCic);

#endif
        return 0;
    }
    else
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(nCic);

#endif
        return -1;
    }
}


int  WINAPI SpyStopRecToFile(int  nCic)
{
    BOOL bResult;
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SpyStopRecToFile(%d) ", nCic);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!Spy_ValidateCic(nCic))return -1;

	int nSpyCic  = pAppSpyCIC[nCic].nSpyCic;
    int nSpyPcm  = pAppSpyCIC[nCic].nSpyPcm;
	PSPYCICINFO pSpyCic = &pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic];
	PCH_INFO pCic = pSpyCic->pCh[pSpyCic->nRecordingCh];
	
	//////////////liyun//////////////////
	if (pCic->RecOp.nRecType != REC_FILE &&pCic->RecOp.nRecType != REC_FILE_PAUSED)
	{
		wErrorCode = C_ERROR_OP_UNOPENED;
		wsprintf(szSsmErrMsg, "Cic is not recording To File!");
#ifdef SHP_A3_TRACE
		
		if (Cfg.bApiDbg) DVApiShowError(nCic);
		
#endif
		return -1;  
	}
/////////////liyun//////////////////

    bResult = Spy_StopRecToFile(nCic, TRUE);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(nCic);

#endif
    return 0;
}

//++End++added by ouyang for spy,2003.7.28


//+++start+++ added by fw for SC-4536, 内存录音接口
/*********************************************************************************/
//函数名:SpyRecToMem
//功能:启动内存录音任务
//参数:
//nCic: in, SpyCic的逻辑编号;
//wDirection:: in,设置录音信号源，取值范围：
//				0：只录制主叫方的声音。驱动程序自动在与nCic绑定的主叫方通道上调用SsmRecToFile函数，因此，相关的输出消息也在主叫方通道上返回;
//				1：只录制被叫方的声音。驱动程序自动在与nCic绑定的被叫方通道上调用SsmRecToFile函数，因此，相关的输出消息也在被叫方通道上返回;
//				2：混合录制主叫方与被叫方的声音。驱动程序自动在与nCic绑定的被叫方通道上调用SsmRecToFile函数，因此，相关的输出消息也在被叫方通道上返回;
//nFormat: in,录音数据的编码格式;
//pBuf: in/out,录音缓冲区的首地址指针，由应用程序分配空间;
//dwBufSize: in,录音缓冲区的大小，单位为字节;
//dwStartOffset:in,起始录音位置在录音缓冲区中的偏移量,取值范围：[0,dwBufSize-1];
//返回值: -1: 失败,
//		   0: 成功.
/*********************************************************************************/
int WINAPI SpyRecToMem(int nCic, WORD wDirection, int nFormat, LPBYTE pBuf, DWORD dwBufSize, DWORD dwStartOffset)
{
	BOOL  bResult;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SpyRecToMem(%d, %d, %d, 0x%08lx, %ld, %ld): ", nCic, wDirection, nFormat, 
								pBuf, dwBufSize, dwStartOffset);

#endif

	if (pBuf==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pBuf is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
	
    if (!SsmApiIsOpen())
	{
		return -1;
	}

    if (!Spy_ValidateCic(nCic))
	{
		return -1;
	}

    if (G729A_EX == nFormat)
    {
        nFormat = G729A;
    }

	bResult = Spy_RecToMem(nCic, wDirection, nFormat, pBuf, dwBufSize, dwStartOffset);

    if (bResult)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowOK(nCic);

#endif
        return 0;
    }
    else
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(nCic);

#endif
        return -1;
    }
}

/*********************************************************************************/
//函数名:SpyStopRecToMem
//功能:终止内存录音任务
//参数:
//nCic: in, SpyCic的逻辑编号;
//返回值: 0: 成功.
/*********************************************************************************/
int WINAPI SpyStopRecToMem(int nCic)
{
    BOOL bResult;
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SpyStopRecToMem(%d) ", nCic);

#endif
    
	if (!SsmApiIsOpen()) 
	{
		return -1;
	}

    if (!Spy_ValidateCic(nCic))
	{
		return -1;
	}

    bResult = Spy_StopRecToMem(nCic);

#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowOK(nCic);

#endif

    return 0;
}

/*********************************************************************************/
//函数名:SpySetRecVolume
//功能:设置进入录音混音器的来话信号的音量调节器的增益
//参数:
//nCic: in, SpyCic的逻辑编号;
//wDirection:: in,音量调节器位置，取值范围：
//				0: 只调节主叫方音量, 用于SpyRecToMem只录制主叫方声音时;
//				1: 只调节被叫方音量, 用于SpyRecToMem只录制被叫方声音时;
//				2: 用于SpyRecToMem混合录制时,由于此时是在主叫方通道上进行录音操作,此时调节的也只是主叫方音量;
//nVolume: in,录音音量，取值范围：-7~+6.
//返回值: -1: 失败,
//		   0: 成功.
/*********************************************************************************/
int WINAPI SpySetRecVolume(int nCic, WORD wDirection, int nVolume)
{
	BOOL bResult;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SpySetRecVolume(%d, %d, %d) ", nCic, wDirection, nVolume);

#endif
    
	if (!SsmApiIsOpen()) 
	{
		return -1;
	}

    if (!Spy_ValidateCic(nCic))
	{
		return -1;
	}

	bResult = Spy_SetRecVolume(nCic, wDirection, nVolume);

    if (bResult)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowOK(nCic);

#endif
        return 0;
    }
    else
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(nCic);

#endif
        return -1;
    }
}

/*********************************************************************************/
//函数名:SpySetRecMixer
//功能: 设置进入录音混音器M3的其它信号源的音量调节器A2的增益.由于只有在SpyRecToMem混合录制时,主叫方通道才会
//	    打开混音功能,因此此函数只对SpyRecToMem混合录制时有效,调节的是主叫方通道上的音量调节器A2的增益.
//参数:
//nCic: in, SpyCic的逻辑编号;
//bEnRecMixer: 设置混音开关
//nMixerVolume: in,录音音量，取值范围：-7~+6.
//返回值: -1: 失败,
//		   0: 成功.
/*********************************************************************************/
int WINAPI SpySetRecMixer(int nCic, BOOL bEnRecMixer, int nMixerVolume)
{
	BOOL bResult;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SpySetRecMixer(%d, %d, %d) ", nCic, bEnRecMixer, nMixerVolume);

#endif
    
	if (!SsmApiIsOpen()) 
	{
		return -1;
	}

    if (!Spy_ValidateCic(nCic))
	{
		return -1;
	}

	bResult = Spy_SetRecMixer(nCic, bEnRecMixer, nMixerVolume);

    if (bResult)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowOK(nCic);

#endif
        return 0;
    }
    else
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(nCic);

#endif
        return -1;
    }
}
//+++end+++ added byf fw for SC-4536, 内存录音接口

//add by JK Shi for 设置原主叫号码
int WINAPI SsmSetTxOriginalCallerID(int ch, BYTE* pszTxCallerId)
{
    int nResult = -1;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	
	//if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetTxOriginalCallerID(%d, %s): ", ch, pszTxCallerId);  //modify from (%d): ",ch) to (%d,%s): ",ch,pszTxCallerId) by lgr for DEBUGVIEW显示有缺陷2007.5.30 //masked by xiaxinjun for DS-10972 2012.07.02
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetTxOriginalCallerID(%d, 0x%x): ", ch, (unsigned long)pszTxCallerId);  //added by xiaxinjun for DS-10972 2012.07.02
#endif
    if (!SsmApiIsOpen()) return -1;
	
    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;    //modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28

    if (NULL == pszTxCallerId)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Error: SsmSetTxOriginalCallerID(): pszTxCallerId is NULL!");
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowError(ch);
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }

    switch (pCh->nHwChType)
    {
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen()) return -1;

        nResult = ISDNSetTxOriginalCallerID(USER_SIDE, ch, pszTxCallerId);

        break;

    case ISDN_NET_CH :
        if (!ISDNApiIsOpen()) return -1;

        nResult = ISDNSetTxOriginalCallerID(NET_SIDE, ch, pszTxCallerId);

        break;

    case ISUP_CH:
        if (!bOpenIsupApi) return -1;

        if (0xffff == pCh->wCicIndex) return -1;

        nResult = ISUP_SetTxOriginalCalleeID(IsupCfg.pCicInfo + pCh->wCicIndex, pszTxCallerId);

        break;

    case TUP_CH:
        if (!TupApiIsOpen()) return -1;

        if (0xffff == pCh->wCicIndex) return -1;

        nResult = Tup_SetTxOriginalCalleeID(TupCfg.pCicInfo + pCh->wCicIndex, pszTxCallerId);

        break;

    default:
        break;
    }

#ifdef SHP_A3_TRACE
	//++Start++ modified by xiaxinjun for DS-10972 2012.07.02
    //if (Cfg.bApiDbg) DVApiShowINT(ch, nResult);
	if (Cfg.bApiDbg)
	{
		wsprintf(szDbgApi0, "return=%d, pszTxCallerId=%s", nResult, pszTxCallerId);
		strcat(szDbgApi, szDbgApi0);
		OutputDbgviewMsg(ch, szDbgApi);
	}
	//++End++ modified by xiaxinjun for DS-10972 2012.07.02

#endif
    return nResult;
}


//+++start+++ add by yjl for SC-3391 设置改发的号码，2009/8/24
int ISUP_SetTxRedirectingNum(PCH_INFO pCh, BYTE* pszTxRedirectingNum)
{
    PISUPCIC_INFO p = IsupCfg.pCicInfo + pCh->wCicIndex;
	PCALL_OP pCall = &p->CallOp;
	
	   int  nRedirectingNumber;
	   
	   if ((nRedirectingNumber = strlen((char *)pszTxRedirectingNum)) > 50)
	   {
		   wErrorCode = C_ERROR_INVALID_PARAMETER;
		   wsprintf(szSsmErrMsg, "Error: length of caller-ID out of range! pcm=%u ts=%u", p->ucLocalPcmNo, p->ucTs);
		   return -1;
	   }
	   
	   for (WORD k = 0; k < nRedirectingNumber; k++)
	   {
		   UCHAR u = CharToIsupPhoNum(pszTxRedirectingNum[k]);
		   
		   if (u == 0xff)
		   {
			   wErrorCode = C_ERROR_INVALID_PARAMETER;
			   wsprintf(szSsmErrMsg, "Error: phone number of callee-ID must be 0..9! pcm=%u ts=%u", p->ucLocalPcmNo, p->ucTs);
			   return -1;
		   }
		   
		   WORD r = k % 2, m = k / 2;
		   
		   pCall->szTxRedirectingNum[m] = (r == 0) ? u : (u << 4) | pCall->szTxRedirectingNum[m];
	   }
	   
	   pCall->nTxRedirectingNumLen = nRedirectingNumber;
	   
	   return pCall->nTxRedirectingNumLen;
}


int WINAPI  SsmSetTxRedirectingNum(int ch, BYTE* pszTxRedirectingNum)
{
	int nResult = -1;
	
#ifdef SHP_A3_TRACE
	
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetTxRedirectingNum(%d,0x081x): ", ch, (unsigned long)pszTxRedirectingNum);// modified by xiaxinjun for DS-10972 2012.07.02
	
#endif
    if (!SsmApiIsOpen()) return -1;
	
    if (!ValidateAppCh(ch)) return -1;
	
    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	
    PCALL_OP p = pCh->pCallOp;
	
    if (NULL == pszTxRedirectingNum)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Error: smSetTxRedirectingNum(): pszTxRedirectingNum is NULL!");
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowError(ch);
#endif
        return -1;
    }

	if (pCh->nHwChType == ISUP_CH)
	{
		nResult = ISUP_SetTxRedirectingNum(pCh, pszTxRedirectingNum);
	}
	else
	{
		wsprintf(szSsmErrMsg, "Error: smSetTxRedirectingNum(): 目前只支持ISUP协议!");
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowError(ch);
#endif
        return -1;
	}
#ifdef SHP_A3_TRACE
	//++Start++ modified by xiaxinjun for DS-10972 2012.07.02
	//if(Cfg.bApiDbg)DVApiShowOK(ch);
	if (Cfg.bApiDbg)
	{
		wsprintf(szDbgApi0, "return=OK, pszTxRedirectingNum=%s", pszTxRedirectingNum);
		strcat(szDbgApi, szDbgApi0);
		OutputDbgviewMsg(ch, szDbgApi);
	}
	//++Start++ modified by xiaxinjun for DS-10972 2012.07.02
#endif
	return nResult;
}
//+++ end +++ add by yjl for SC-3391 设置改发的号码，2009/8/24


//+++BEGIN+++ added by xxb, for 多个接收结束字符,2004.10.20
//****************************************************************************
//PARAMETERS:
// ch:   channel number
// wTimeOut: maximum waiting time( milisecond )
// wMaxLen: maximum length to receive
// szEndChar: stopping char string identifying the end of receiving operation
// bWithEndChar:
//  =TRUE: cEndChar is included in returned string
//  =FALSE: cEndChar is not included in returned string
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//****************************************************************************
int WINAPI SsmSetWaitDtmfExA(int ch, WORD wTimeOut, WORD wMaxLen, char* szEndChar, BOOL bWithEndChar)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetWaitDtmfEx(%d, %d, %d, %s, %d): ", ch, wTimeOut, wMaxLen, szEndChar, (int)bWithEndChar);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRxDtmf(pCh)) return -1;

    wTimeOut /= Cfg.nSysIntTime; //add by wangjiang 2003.7.24 for 杭州亿利

    EnterCriticalSection(&csThreadLock);

    if (!SetWaitDtmf(pCh, (DWORD)wTimeOut, wMaxLen, szEndChar, bWithEndChar))
    {
        LeaveCriticalSection(&csThreadLock);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    LeaveCriticalSection(&csThreadLock);

#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//+++END+++ added by xxb, for 多个接收结束字符,2004.10.20


//+++BEGIN+++ added by mengjin for 动态设置主叫类别,2004.11.22
int WINAPI SsmSetISUPCAT(int nch,  UCHAR ucCallerCAT)
{
//+++begin+++ masked by xxb,for 模拟数字混用系统通道与相应CIC不对应,2005.05.27
// PISUPCIC_INFO pCic;
// pCic = IsupCfg.pCicInfo + nch;
// pCic->ucCAT = ucCallerCAT;
// return 0;
//+++end+++ masked by xxb,for 模拟数字混用系统通道与相应CIC不对应,2005.05.27

//+++begin+++ added by xxb,for 模拟数字混用系统通道与相应CIC不对应,2005.05.27
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetISUPCAT(%d, 0x%02x): ", nch, ucCallerCAT);

#endif
    if (!SsmApiIsOpen()) return 0;

    if (!ValidateAppCh(nch)) return 0;

    PCH_INFO pCh = &Board[pAppCh[nch].nBId].pCh[pAppCh[nch].nBCh];

    PISUPCIC_INFO pCic;

    if (ISUP_CH == pCh->nHwChType && 0xffff != pCh->wCicIndex)
    {
        pCic = IsupCfg.pCicInfo + pCh->wCicIndex;
        pCic->ucCAT = ucCallerCAT;
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowOK(nch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return 0;
    }

    wsprintf(szSsmErrMsg, "Operation not supported!");

#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowError(nch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return -1;

//+++end+++ added by xxb,for 模拟数字混用系统通道与相应CIC不对应,2005.05.27
}

//+++END+++ added by mengjin for 动态设置主叫类别,2004.11.22

//+++START+++ added by yxh for SimulantScene, 2005.09.27
//int WINAPI DTRSendRawData2A3(int ch, UCHAR ucCmd, WORD wLen, PUCHAR pucData)	//masked by wangfeng for os-545, 2011.12.07
int WINAPI DTRSendRawData2A3(DWORD dwNum, PCHAR pszTime, int ch, UCHAR ucCmd, WORD wLen, PUCHAR pucData)	//added by wangfeng for os-545, 2011.12.07
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> DTRSendRawData(%d, 0x%08lx, 0x%08lx, 0x%08lx): ", ch, (ULONG)ucCmd, (ULONG)wLen, (unsigned long)pucData);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpDTRC(pCh, TRUE)) return -1;

    //if(!SendRawData2A3(pCh, ucCmd, wLen, pucData)) //masked by yxh for DST, 2006.6.15
    //if (!DSTRouterSendRawData2A3(pCh, ucCmd, wLen, pucData)) //added by yxh for DST, 2006.6.15	//masked by wangfeng for os-545, 2011.12.07
	if (!DSTRouterSendRawData2A3(dwNum, pszTime, pCh, ucCmd, wLen, pucData)) //added by wangfeng for os-545, 2011.12.07
    {
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
	    if (Cfg.bApiDbg) DVApiShowINT(ch,0);
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return 0;
    }
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
	 if (Cfg.bApiDbg) DVApiShowINT(ch,1);
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    return 1;
}

//+++ END +++ added by yxh for SimulantScene, 2005.09.27

//+++START+++ added by yxh for GetDKeyStr, 2005.09.02
//RETURN:
// -1:  error occured
// 0:  receiving DKey buffer is empty
// >0:  length of DKey chars
//NOTE:
// 2. Caller must ensure enough storage space for 'pszDKeyStr', len>=255;
int WINAPI DTRGetDKeyStr(int ch, LPSTR pszDKeyStr)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> DTRGetDKeyStr(%d, 0x%08lx): ", ch, (unsigned long)pszDKeyStr);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpDTRC(pCh, TRUE)) return -1;

    //int nResult = (int)GetDKeyStr(pCh, pszDKeyStr); //masked by yxh for DST, 2006.6.15
    int nResult = DSTRouterGetDKeyStr(pCh, pszDKeyStr); //added by yxh for DST, 2006.6.15

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nDTRGetDKeyStr!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nDTRGetDKeyStr = nResult;

        if (nResult > 0) wsprintf(szDbgApi0, "return=%d: CharSet=%s", nResult, pszDKeyStr);
        else          wsprintf(szDbgApi0, "return=%d", nResult);

        strcat(szDbgApi, szDbgApi0);

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return nResult;
}

//+++ END +++ added by yxh for GetDKeyStr, 2005.09.02

//+++START+++ added by yxh for 2B+D, 2004.12.23
//RETURN:
// -1:  error occured
// 0:  receiving LCD buffer is empty
// >0:  length of LCD chars
//NOTE:
// 2. Caller must ensure enough storage space for 'pszLCDStr', len>=255;
int WINAPI DTRGetLCDStr(int ch, LPSTR pszLCDStr)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> DTRGetLCDStr(%d, 0x%08lx): ", ch, (unsigned long)pszLCDStr);

#endif
    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpDTRC(pCh, TRUE)) return -1;

    //int nResult = (int)GetLCDStr(pCh, pszLCDStr); //masked by yxh for DST, 2006.6.15
    int nResult = (int)DSTRouterGetLCDStr(pCh, pszLCDStr); //added by yxh for DST, 2006.6.15

//+++start+++ added by lgj for DTRGetLCDStr 不能输出调试信息 bug, 2006.09.06
#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nDTRGetLCDStr!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nDTRGetLCDStr = nResult;

        if (nResult > 0) wsprintf(szDbgApi0, "return=%d: CharSet=%s", nResult, pszLCDStr);
        else          wsprintf(szDbgApi0, "return=%d", nResult);

        strcat(szDbgApi, szDbgApi0);

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.121.4
    }

#endif
//+++ end +++ added by lgj for DTRGetLCDStr 不能输出调试信息 bug, 2006.09.06
    return nResult;
}

//+++START+++ added by yxh for DST, 2006.6.26
//RETURN:
// -1:  error occured.
// =0:  length of received DKey string
int WINAPI DTRClearDKeyStr(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> DTRClearDKeyStr(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpDTRC(pCh, TRUE)) return -1;

    DSTRouterClearDKeyStr(pCh);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//+++ END +++ added by yxh for DST, 2006.6.26

//+++START+++ added by yxh for DTRGetLCDStrA, 2006.04.14
//RETURN:
// -1:  error occured
// 0:  receiving LCD buffer is empty
// >0:  length of LCD chars
//NOTE:
// 2. Caller must ensure enough storage space for 'pszLCDStr', len>=255;
char* WINAPI DTRGetLCDStrA(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> DTRGetLCDStrA(%d): ", ch);

#endif
    if (SsmApiIsOpen() == FALSE) return NULL;

    if (!ValidateAppCh(ch)) return NULL;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpDTRC(pCh, TRUE)) return NULL;

    //return pCh->DTRCOp.szLCDInfo; //masked by yxh for DST, 2006.6.15
    //+++START+++ added by yxh for DST, 2006.6.15
    return DSTRouterGetLCDStrA(pCh);

    //+++ END +++ added by yxh for DST, 2006.6.15
}

//+++ END +++ added by yxh for DTRGetLCDStrA, 2006.04.14

//*******************************************************************************
//PARAMETERS:
//  nGroup:  2B之一
// nDownVolume: playing volume, scale=-6~6, default=0, 1=+3DB
// nUpVolume: playing volume, scale=-6~6, default=0, 1=+3DB
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*******************************************************************************
int WINAPI DTRSetMixerVolume(int ch, int nGroup, int nDownVolume, int nUpVolume)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> DTRSetMixerVolume(%d, %d, %d, %d): ", ch, nGroup, nUpVolume, nDownVolume);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpDTRC(pCh, TRUE)) return -1;

    nGroup = 0;  //该值暂时只为0

    if (!SetDTRCChMixerVolume(pCh, nGroup, nDownVolume, nUpVolume))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//*******************************************************************************
//PARAMETERS:
//  nGroup:  2B之一
// pnDownVolume: 下行音量指针
// pnUpVolume:  上行音量指针
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*******************************************************************************
int WINAPI DTRGetMixerVolume(int ch, int nGroup, int* pnDownVolume, int* pnUpVolume)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> DTRGetMixerVolume(%d, %d, 0x%08lx, 0x%08lx): ", ch, nGroup, (unsigned long)pnUpVolume, (unsigned long)pnDownVolume);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpDTRC(pCh, TRUE)) return -1;

    nGroup = 0;  //该值暂时只为0

    if (!GetDTRCChMixerVolume(pCh, nGroup, pnDownVolume, pnUpVolume))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//+++ END +++ added by yxh for 2B+D, 2004.12.23

//+++begin+++ added by xxb, for 开放DSP本地放音增益系数接口, 2005.02.28
int WINAPI SsmSetPlayGain(int ch, WORD wGainLevel)
{
    UCHAR uc;
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetPlayGain(%d, %u): ", ch, wGainLevel);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    uc = (UCHAR) wGainLevel;

    if (!HwSendMsgToSys(DLLCMD_SETPLAYVOLUME,
                        pAppCh[ch].nBId,
                        pAppCh[ch].nBCh,
                        1,
                        &uc,
                        &csThreadLock))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

//+++end+++ added by xxb, for 开放DSP本地放音增益系数接口, 2005.02.28

//add by JK Shi for Isdn消息输出,begin
//成功取得消息return 长度(>0),   没有消息return 0,  取消息失败   return -1
int WINAPI SsmGetIsdnMsu(int nPcmId, PUCHAR pucMsuBuf)
{
    int RD_Offset = 0, WR_Offset = 0, nItem = 0,nMsgLen = 0,nMsgStartOffset = 0;
    int i = 0;
    PISDN_MSG_BUFFER  pIsdnMsg;

	char  szbuf[1024];
    //update by JK for 强讯, 2006.11.21, begin
    int  n, m;
    //update by JK for 强讯, 2006.11.21, end

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	*DbgApiCh=-1;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetIsdnMsu(%d): ", nPcmId);
#endif
    if (!SsmApiIsOpen()) return -1;

	
	if (pucMsuBuf==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pucMsuBuf is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
	
    if ((nPcmId < 0) || (nPcmId > nMaxPcm))
        return -1;

	//Start Add SC-2364 for SsmCheckIsdnMsu crash,when AutoHandleIsdn=1(default)
	if (bAutoHandleIsdn)
	{
		lstrcpy((char*)szSsmErrMsg, "AutoHandleIsdn = 1 ,need set as 0 !");	
		wErrorCode=C_ERROR_UNSUPPORTED_OP;
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	//End Add SC-2364 for SsmCheckIsdnMsu crash,when AutoHandleIsdn=1(default)
	//Start Add SC-2364 for SsmCheckIsdnMsu crash,when AutoHandleIsdn=1(default)
	if (NULL == Isdn_Msg_Buffer)
	{
		lstrcpy((char*)szSsmErrMsg, "Isdn Msg buffer not alloced!");	
		wErrorCode=C_ERROR_UNSUPPORTED_OP;
		return -1;
	}
	//End Add SC-2364 for SsmCheckIsdnMsu crash,when AutoHandleIsdn=1(default)

	pIsdnMsg =&(Isdn_Msg_Buffer[nPcmId]);

    RD_Offset = pIsdnMsg->nMsgIndexInRead;

    WR_Offset = pIsdnMsg->nMsgIndexInWrite;

    nItem = DSS1_Get_Item(RD_Offset, WR_Offset, ISDN_MSG_IDX_SIZE);

    if (nItem > 0)
    {
        nMsgLen = pIsdnMsg->nMsgIndexIn[RD_Offset];
        nMsgStartOffset = pIsdnMsg->nMsgIndexIn[RD_Offset+1];

//mask by JK for 强讯, 2006.11.21, begin
//  for (i=0; i<nMsgLen; i++)
//  {
//   *(pucMsuBuf+i) = pIsdnMsg->bMsgIn[nMsgStartOffset+i];
//  }
//mask by JK for 强讯, 2006.11.21, end

        //update by JK for 强讯, 2006.11.21, begin

        if (ISDN_MSG_BUF_SIZE - nMsgStartOffset  >=  nMsgLen)
        {
            memcpy(pucMsuBuf, pIsdnMsg->bMsgIn + nMsgStartOffset, nMsgLen);
        }
        else
        {
            memcpy(pucMsuBuf, pIsdnMsg->bMsgIn + nMsgStartOffset, (ISDN_MSG_BUF_SIZE - nMsgStartOffset));
            m = ISDN_MSG_BUF_SIZE - nMsgStartOffset;
            n = nMsgLen - m;
            memcpy(pucMsuBuf + m, pIsdnMsg->bMsgIn,  n);
        }

        //update by JK for 强讯, 2006.11.21, end

        pIsdnMsg->nMsgIndexInRead = (pIsdnMsg->nMsgIndexInRead + 2) % ISDN_MSG_IDX_SIZE;  //modify by JK Shi for 修正取得isdn消息的bug， 2005-12-02
#ifdef SHP_A3_TRACE	
		if(Cfg.bApiDbg)
		{
			for (i=0; i<nMsgLen; i++)
				wsprintf(szbuf+3*i, "%02x ", *(pucMsuBuf +i) ) ;
			wsprintf(szDbgApi + strlen(szDbgApi), "msg: %s", szbuf);

			APIDEBUG_RETURN_INT(nMsgLen);
		}
#endif
        return nMsgLen;
    }
    else
	{
#ifdef SHP_A3_TRACE	
		if(Cfg.bApiDbg)
		{
			APIDEBUG_RETURN_INT(0);
		}
#endif
    return 0;
	}
}


//发送成功return 0, 否则 return -1
int WINAPI SsmSendIsdnMsu(int nPcmId, int nMsgLen, PUCHAR pucMsuBuf)
{
    int In_Index_Current_addr, In_Current_addr;
    int nMsgOutWrite;

	char  szbuf[1024];
    int RD_Offset = 0, WR_Offset = 0,
                                   nItem = 0,
                                           nMsgStartOffset = 0,
                                                             FreeMem = 0;
    int i = 0;
    PISDN_MSG_BUFFER  pIsdnMsg;

    //update by JK for 强讯, 2006.11.21, begin
    int  n, m;
    //char sss[300];
    //memset(sss, 0, 300);
    //update by JK for 强讯, 2006.11.21, end

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
	{
		for (i=0; i<nMsgLen; i++)
			wsprintf(szbuf+3*i, "%02x ", *(pucMsuBuf +i) ) ;
		wsprintf(szDbgApi, "<API> SsmSendIsdnMsu(%d, %d): \nmsg: %s", nPcmId, nMsgLen,szbuf);
		
	}

#endif
    if (!SsmApiIsOpen()) return -1;

    if ((nPcmId < 0) || (nPcmId > nMaxPcm))
        return -1;

	//Start Add SC-2364 for SsmCheckIsdnMsu crash,when AutoHandleIsdn=1(default)
	if (bAutoHandleIsdn)
	{
		lstrcpy((char*)szSsmErrMsg, "AutoHandleIsdn = 1 ,need set as 0 !");	
		wErrorCode=C_ERROR_UNSUPPORTED_OP;
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError();
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		return -1;
	}
	//End Add SC-2364 for SsmCheckIsdnMsu crash,when AutoHandleIsdn=1(default)
	//Start Add SC-2364 for SsmCheckIsdnMsu crash,when AutoHandleIsdn=1(default)
	if (NULL == Isdn_Msg_Buffer)
	{
		lstrcpy((char*)szSsmErrMsg, "Isdn Msg buffer not alloced!");	
		wErrorCode=C_ERROR_UNSUPPORTED_OP;
		return -1;
	}
	//End Add SC-2364 for SsmCheckIsdnMsu crash,when AutoHandleIsdn=1(default)


	pIsdnMsg =&(Isdn_Msg_Buffer[nPcmId]);

	RD_Offset = pIsdnMsg->nMsgIndexOutRead;

	WR_Offset = pIsdnMsg->nMsgIndexOutWrite;

    nItem = DSS1_Get_Item(RD_Offset, WR_Offset, ISDN_MSG_IDX_SIZE);

    FreeMem = DSS1_Get_PC_Free(&(pIsdnMsg->nMsgIndexOut[0]),
                               pIsdnMsg->nMsgIndexOutRead,
                               pIsdnMsg->nMsgIndexOutWrite,
                               ISDN_MSG_IDX_SIZE,
                               ISDN_MSG_BUF_SIZE);

    if ((nItem < ISDN_MSG_MAX_ITEM) && (FreeMem > nMsgLen))
    {
        In_Current_addr = pIsdnMsg->nMsgOutWrite;
//mask by JK for 强讯, 2006.11.21, begin
//  for(i=0; i<nMsgLen; i++)
//  {
//   pIsdnMsg->bMsgOut[In_Current_addr]=*(pucMsuBuf+i);
//   In_Current_addr=(In_Current_addr+1)%ISDN_MSG_BUF_SIZE;
//  }
//mask by JK for 强讯, 2006.11.21, end

        //update by JK for 强讯, 2006.11.21, begin

        if (ISDN_MSG_BUF_SIZE - In_Current_addr  >=  nMsgLen)
        {
            memcpy(pIsdnMsg->bMsgOut + In_Current_addr, pucMsuBuf, nMsgLen);
        }
        else
        {
            memcpy(pIsdnMsg->bMsgOut + In_Current_addr, pucMsuBuf, (ISDN_MSG_BUF_SIZE - In_Current_addr));
            m = ISDN_MSG_BUF_SIZE - In_Current_addr;
            n = nMsgLen - m;
            memcpy(pIsdnMsg->bMsgOut + 0, pucMsuBuf + m,  n);
        }

        In_Current_addr = (In_Current_addr + nMsgLen) % ISDN_MSG_BUF_SIZE;

        //update by JK for 强讯, 2006.11.21, end

        nMsgOutWrite = pIsdnMsg->nMsgOutWrite;
        pIsdnMsg->nMsgOutWrite = In_Current_addr;

        In_Index_Current_addr = pIsdnMsg->nMsgIndexOutWrite;
        pIsdnMsg->nMsgIndexOut[In_Index_Current_addr] = nMsgLen;
        In_Index_Current_addr = (In_Index_Current_addr + 1) % ISDN_MSG_IDX_SIZE;
        pIsdnMsg->nMsgIndexOut[In_Index_Current_addr] = nMsgOutWrite;
        In_Index_Current_addr = (In_Index_Current_addr + 1) % ISDN_MSG_IDX_SIZE;
        pIsdnMsg->nMsgIndexOutWrite = In_Index_Current_addr;
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowOK();
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return 0;
    }
    else
    {
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowINT(-1);
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }
}

//add by JK Shi for 北京强讯 检查消息使用 2005-7-18
int WINAPI SsmCheckIsdnMsu(int nPcmId)
{
    int nResult = 0;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmCheckIsdnMsu(%d): ", nPcmId);//modify by gaoliang for SC-2442 驱动无法输出函数SsmGetIsdnMsu（），SsmCheckIsdnMsu（）日志/2009/07/15

#endif
    if (!SsmApiIsOpen()) return -1;

    if ((nPcmId < 0) || (nPcmId > nMaxPcm))
        return -1;


    nResult = CheckIsdnMsu(nPcmId);
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowINT(nResult);
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    return nResult;
}

//add by JK Shi for Isdn消息输出,end

//------start---added by cxq for query format,2005.05.17
int WINAPI SsmQueryPlayFormat(int ch, int nFormat)
{
	//+++START+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
	#ifdef SHP_A3_TRACE
		APIDEBUG_PROLOG();
		if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmQueryPlayFormat(%d ,%d): ", ch,nFormat);

	#endif
	//+++END+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
    if (!ValidateAppCh(ch))
	{
		//+++START+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
		#ifdef SHP_A3_TRACE
				if (Cfg.bApiDbg) DVApiShowError(ch);
		#endif
		//+++END+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
        return 0;
	}
    //+++start+++ added by lgj for Support G729A, 2006.11.13
    if (G729A_EX == nFormat)
    {
        nFormat = G729A;
    }

    //+++ end +++ added by lgj for Support G729A, 2006.11.13

    int       ret = 0;

    int       nCodec = nFormat;

    PCH_INFO  pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PREC_OP   pOpRec = &pCh->RecOp;

    PPLAY_OP  pOpPlay = &pCh->PlayOp;

    //if (!QueryOpRec(pCh)) //masked by xiaxinjun for Q5315-63 问题1 2012.07.17
	if (!QueryOpPlay(pCh)) //added by xiaxinjun for Q5315-63 问题1 2012.07.17
    {
		//+++START+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
		#ifdef SHP_A3_TRACE
				if (Cfg.bApiDbg) DVApiShowError(ch);
		#endif
		//+++END+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
        return 0;
    }

/*
    if (!SetCodecTrans1st(pCh->nHwCodecType, nCodec, &pOpRec->nTrans))
    {
		//+++START+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
		#ifdef SHP_A3_TRACE
				if (Cfg.bApiDbg) DVApiShowError(ch);
		#endif
		//+++END+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
       return 0;
    }
*/
    if (nCodec == PCM_8
            || nCodec == PCM_16 //added by xxh for SsmQueryXXXFormat, 2005.12.30
            || nCodec == A_LAW
            || nCodec == U_LAW
            //|| (nCodec==ADPCM)                         //masked by mengjin for VOX Rec,2005.7.4
            //|| (nCodec == ADPCM && pOpRec->bEnADPCMRec)  //added by mengjin for VOX Rec,2005.7.4 //masked by xiaxinjun for Q5315-63 问题1 2012.07.17
			|| (nCodec == ADPCM && pOpPlay->bEnADPCMDecode)  //added by xiaxinjun for Q5315-63 问题1 2012.07.17
            || nCodec == VOX
            // ||(nCodec==GSM && (Cfg.nGsmCodecEnable & 0x4)) //masked by xxh for SsmQueryXXXFormat, 2005.12.30
            || (nCodec == GSM && (Cfg.nGsmCodecEnable & 0x5)) //added by xxh for SsmQueryXXXFormat, 2005.12.30
            //||(nCodec==MP3 && (Cfg.nGsmCodecEnable & 0x4)))//masked by xxh for SsmQueryXXXFormat, 2005.12.30
            || (nCodec == G729A && (Cfg.nGsmCodecEnable & 0x10))//added by lgj for Support G729A, 2006.11.13
            || (nCodec == MP3 && (Cfg.nGsmCodecEnable & 0x11)))//added by xxh for SsmQueryXXXFormat, 2005.12.30
    {
        switch (nCodec)
        {
        case A_LAW:
        case U_LAW:
        case ADPCM:
            //case PCM_8:    //masked by xxh for SsmQueryXXXFormat, 2005.12.30
            //case MP3://硬解码支持  //masked by xxh for SsmQueryXXXFormat, 2005.12.30
            ret = 1;
            break;
            //+++start+++ added by xxh for SsmQueryXXXFormat, 2005.12.30
        case PCM_8:
        case PCM_16:
        case MP3:
        case G729A:  //added by lgj for Support G729A, 2006.11.13
            ret = 2;
            break;
            //+++end+++  added by xxh for SsmQueryXXXFormat, 2005.12.30
        case VOX:
            //++Start++added by mengjin for VOX Play,2005.8.9

            if (pOpPlay->bEnVOXHardDecode)
            {
                ret = 1;
            }

            //if(pOpPlay->bEnVOXHardDecode)//masked by xxh for SsmQueryXXXFormat, 2005.12.30
            if (pOpPlay->bEnVOXSoftDecode)//added by xxh for SsmQueryXXXFormat, 2005.12.30
            {
                ret = 2;
            }

            //++End++added by mengjin for VOX Play,2005.8.9
            break; //added by xxh for SsmQueryXXXFormat, 2005.12.30

        case GSM://软解码支持
            ret = 2;

            break;
        }
    }
    else
    {
		//+++START+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
		#ifdef SHP_A3_TRACE
				if (Cfg.bApiDbg) DVApiShowINT(ch,0);
		#endif
		//+++END+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
        return 0;
    }
	//+++START+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
	#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowINT(ch,ret);
	#endif
	//+++END+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
    return ret;
}


int WINAPI SsmQueryRecFormat(int ch, int nFormat)
{
	//+++START+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
	#ifdef SHP_A3_TRACE
		APIDEBUG_PROLOG();
		if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmQueryRecFormat(%d ,%d): ", ch,nFormat);

	#endif
	//+++END+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
    if (!ValidateAppCh(ch))
	{
		//+++START+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
		#ifdef SHP_A3_TRACE
				if (Cfg.bApiDbg) DVApiShowError(ch);
		#endif
		//+++END+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
        return 0;
	}
    //+++start+++ added by lgj for Support G729A, 2006.11.13
    if (G729A_EX == nFormat)
    {
        nFormat = G729A;
    }

    //+++ end +++ added by lgj for Support G729A, 2006.11.13

    int       ret = 0;

    int       nCodec = nFormat;

    PCH_INFO  pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PREC_OP   pOpRec = &pCh->RecOp;

    if (!QueryOpRec(pCh))
    {
		//+++START+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
		#ifdef SHP_A3_TRACE
				if (Cfg.bApiDbg) DVApiShowError(ch);
		#endif
		//+++END+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
        return 0;
    }
	// +++start+++ masked by yy for sc-3690, 2009.10.16
    //if (!SetRecCodecTrans(pCh->nHwCodecType, &nCodec, &pOpRec->nTrans))
    //{
    //   return 0;
    //}
	// +++end+++  masked by yy for sc-3690, 2009.10.16
    if ((nCodec == A_LAW)
            || (nCodec == U_LAW)
            //  || (nCodec==ADPCM)                          //masked by mengjin for VOX Rec,2005.7.4
            || (nCodec == ADPCM && pOpRec->bEnADPCMRec) //added by mengjin for VOX Rec,2005.7.4
            || (nCodec == PCM_8)
            || (nCodec == PCM_16) //added by xxh for SsmQueryXXXFormat, 2005.12.30
			//|| (nCodec==GSM && (Cfg.nGsmCodecEnable & 0x1))	//masked by yjl for SC-2284,2009.01.16
			|| (nCodec==GSM)	//added by yjl for SC-2284,2009.01.16
            //|| (nCodec==MP3 && (pOpRec->bEnMp3Rec||(Cfg.nGsmCodecEnable & 0x2)) )//masked by xxh for SsmQueryXXXFormat, 2005.12.30
            || (nCodec == MP3) //added by xxh for SsmQueryXXXFormat, 2005.12.30
            || (nCodec == G729A && pOpRec->bEnG729ARec)
            || (nCodec == VOX && pOpRec->bEnVOXRec)) //added by mengjin for VOX Rec,2005.7.4
    {
        switch (nCodec)
        {
        case A_LAW:
        case U_LAW:
        case ADPCM:
            //case PCM_8: //masked by xxh for SsmQueryXXXFormat, 2005.12.30
            //case MP3:
        case G729A://硬解码支持
        case VOX: //added by mengjin for VOX Rec,2005.7.4
            ret = 1;
            break;
            //+++start+++ added by xxh for SsmQueryXXXFormat, 2005.12.30
        case PCM_8:
        case PCM_16:
            ret = 2;
            break;
        case MP3:
            ret = 0;

            if (pOpRec->bEnMp3Rec)    ret = 1;
            else if (Cfg.nGsmCodecEnable & 0x3)  ret = 2;

            break;

            //+++end+++  added by xxh for SsmQueryXXXFormat, 2005.12.30
        case GSM://软解码支持
			//+++start+++	added by yjl for SC-2284,2009.01.16
			ret = 0;
			if(pOpRec->bEnGsmRec)				ret = 1;
			else if(Cfg.nGsmCodecEnable & 0x1)	ret = 2;
			//+++ end +++	added by yjl for SC-2284,2009.01.16
            break;
        }
    }
    else
    {
		//+++START+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
		#ifdef SHP_A3_TRACE
				if (Cfg.bApiDbg) DVApiShowINT(ch,0);
		#endif
		//+++END+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
        return 0;
    }
	//+++START+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
	#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowINT(ch,ret);
	#endif
	//+++END+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
    return ret;
}

//------end-----added by cxq for query format,2005.05.17

//---Start--- added by cxq for ISUP用户部分参数设置,05.06.06
int WINAPI SsmGetIsupUPPara(int nBCh, WORD wEventType, LPWORD pwLength, PUCHAR pucContent)
{
	//+++START+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
	#ifdef SHP_A3_TRACE
		APIDEBUG_PROLOG();
		if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetIsupUPPara(%d, %d, 0x%08x, 0x%08x): ", nBCh,wEventType,pwLength,pucContent);

	#endif
	//+++END+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
    if (!ValidateAppCh(nBCh))
	{
		//+++START+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
		#ifdef SHP_A3_TRACE
				if (Cfg.bApiDbg) DVApiShowError(nBCh);
		#endif
		//+++END+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
        return -1;
	}

	if (pucContent==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pucRawMsu is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}

	
    PCH_INFO pCh = &Board[pAppCh[nBCh].nBId].pCh[pAppCh[nBCh].nBCh];

//+++START+++ modified by yushu for 061016 - BUG - 软件部 - ISUP/TUP等协议相关API在非期望协议下调用时，添加异常处理,2006-11-22
    if (pCh->nHwChType != 11)
	{
		//+++START+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
		lstrcpy((char*)szSsmErrMsg, "The channel is not ISUP, unsupported!");	
		wErrorCode=C_ERROR_UNSUPPORTED_OP;
		#ifdef SHP_A3_TRACE
				if (Cfg.bApiDbg) DVApiShowError(nBCh);
		#endif
		//+++END+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
        return -1;
	}
//+++ END +++ modified by yushu for 061016 - BUG - 软件部 - ISUP/TUP等协议相关API在非期望协议下调用时，添加异常处理,2006-11-22

    int nResult= GetIsupUPPara(pCh, wEventType, pwLength, pucContent);
	//+++START+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
	#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowINT(nBCh,nResult);
	#endif
	//+++END+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
	return nResult;
}

int WINAPI SsmSetIsupUPPara(int nBCh, WORD wEventType, LPWORD pwLength, PUCHAR pucContent)
{
	//+++START+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
	#ifdef SHP_A3_TRACE
		APIDEBUG_PROLOG();
		if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetIsupUPPara(%d, %d, 0x%08lx, 0x%08lx): ", nBCh,wEventType,pwLength,pucContent);

	#endif
	//+++END+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
    //+++start+++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    if (*pwLength > 281)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Value of pwLength must less than or equal to 281");
		//+++START+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
		#ifdef SHP_A3_TRACE
				if (Cfg.bApiDbg) DVApiShowError(nBCh);
		#endif
		//+++END+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
        return -1;
    }

    //+++ end +++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    if (!ValidateAppCh(nBCh))
	{
		//+++START+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
		#ifdef SHP_A3_TRACE
				if (Cfg.bApiDbg) DVApiShowError(nBCh);
		#endif
		//+++END+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
        return -1;
	}
    PCH_INFO pCh = &Board[pAppCh[nBCh].nBId].pCh[pAppCh[nBCh].nBCh];

//+++START+++ modified by yushu for 061016 - BUG - 软件部 - ISUP/TUP等协议相关API在非期望协议下调用时，添加异常处理,2006-11-22
    if (pCh->nHwChType != 11)
	{
		//+++START+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
		#ifdef SHP_A3_TRACE
				if (Cfg.bApiDbg) DVApiShowError(nBCh);
		#endif
		//+++END+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
        return -1;
	}
//+++ END +++ modified by yushu for 061016 - BUG - 软件部 - ISUP/TUP等协议相关API在非期望协议下调用时，添加异常处理,2006-11-22

     int nResult=SetIsupUPPara(pCh, wEventType, pwLength, pucContent);
	//+++START+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
	#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowINT(nBCh,nResult);
	#endif
	//+++END+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
	 return nResult;
}

int WINAPI SsmSendIsupMsg(int nBCh, WORD wEventType)
{
	//+++START+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
	#ifdef SHP_A3_TRACE
		APIDEBUG_PROLOG();
		if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSendIsupMsg(%d, %d): ", nBCh,wEventType);
	#endif
	//+++END+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
    if (!ValidateAppCh(nBCh))
	{
		//+++START+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
		#ifdef SHP_A3_TRACE
				if (Cfg.bApiDbg) DVApiShowError(nBCh);
		#endif
		//+++END+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
        return -1;
	}
    PCH_INFO pCh = &Board[pAppCh[nBCh].nBId].pCh[pAppCh[nBCh].nBCh];

//+++START+++ modified by yushu for 061016 - BUG - 软件部 - ISUP/TUP等协议相关API在非期望协议下调用时，添加异常处理,2006-11-22
    if (pCh->nHwChType != 11)
	{
		lstrcpy((char*)szSsmErrMsg, "The channel is not ISUP, unsupported!");	
		wErrorCode=C_ERROR_UNSUPPORTED_OP;
		#ifdef SHP_A3_TRACE
				if (Cfg.bApiDbg) DVApiShowError(nBCh);
		#endif
        return -1;
	}
//+++ END +++ modified by yushu for 061016 - BUG - 软件部 - ISUP/TUP等协议相关API在非期望协议下调用时，添加异常处理,2006-11-22
    int nResult=SendIsupMsg(pCh, wEventType);
	//+++START+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
	#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowINT(nBCh,nResult);
	#endif
	//+++END+++added by gaoliang for sc-3462 驱动没有输出API日志/2009/05/14
	 return nResult;
}

//---End--- added by cxq for ISUP用户部分参数设置,05.06.06


//+++start+++ added by xxb, for get ISUP/ISDN release reason,2005.03.30
extern int DSS1GetDiscReason(int nUserOrNet, int nLinkerNo, int nCircuitNo, LPBYTE bDiscReason);
WORD WINAPI SsmGetReleaseReason(int ch)
{
    //+++start+++ added by xxh for SC-421, 2008.1.18
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API>SsmGetReleaseReason(%d): ", ch);

#endif
    //+++end+++  added by xxh for SC-421, 2008.1.8
    if (!SsmApiIsOpen()) return 0;

    if (!ValidateAppCh(ch)) return 0;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;  //modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28

    int nResult;

// BYTE bDiscReason;
    BYTE bDiscReason[50]; //modified by cxq for ISDN使用getreleasereason函数会出错, 2006.11.14

    /* //+++start+++ masked by xxh for SC-421, 2008.1.18
    switch(pCh->nHwChType)
    {
    case ISDN_USER_CH:
     if(!ISDNApiIsOpen()) return 0;
     //modified by cxq for ISDN使用getreleasereason函数会出错, 2006.11.14
    //  nResult = DSS1GetDiscReason(USER_SIDE, PcmInfo[pAppCh[ch].nLogicPcm ].nDSS1LinkId,
    //   pAppCh[ch].nTs, &bDiscReason);
     nResult = DSS1GetDiscReason(USER_SIDE, PcmInfo[pAppCh[ch].nLogicPcm ].nDSS1LinkId,
      pAppCh[ch].nTs, bDiscReason);
     if (-1 == nResult) return 0;
     else  //return bDiscReason;
      return nResult;//modified by cxq for ISDN使用getreleasereason函数会出错, 2006.11.14

    case ISDN_NET_CH :
     if(!ISDNApiIsOpen()) return 0;
     //modified by cxq for ISDN使用getreleasereason函数会出错, 2006.11.14
    //  nResult = DSS1GetDiscReason(NET_SIDE, PcmInfo[pAppCh[ch].nLogicPcm ].nDSS1LinkId,
    //   pAppCh[ch].nTs, &bDiscReason);
     nResult = DSS1GetDiscReason(NET_SIDE, PcmInfo[pAppCh[ch].nLogicPcm ].nDSS1LinkId,
      pAppCh[ch].nTs, bDiscReason);
     if (-1 == nResult) return 0;
     else  //return bDiscReason;
      return nResult;//modified by cxq for ISDN使用getreleasereason函数会出错, 2006.11.14

    case ISUP_CH:
     if(!bOpenIsupApi) return 0;
     return p->wReleaseReason;
    }
    return 0;
    */ //+++end+++ masked by xxh for SC-421, 2008.1.18

    //+++start+++ added by xxh for SC-421, 2008.1.18
    switch (pCh->nHwChType)
    {
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen()) nResult = 0;
        else
        {
            nResult = DSS1GetDiscReason(USER_SIDE, PcmInfo[pAppCh[ch].nLogicPcm ].nDSS1LinkId,
                                        pAppCh[ch].nTs, bDiscReason);

            if (-1 == nResult) nResult = 0;
        }

        break;

    case ISDN_NET_CH :

        if (!ISDNApiIsOpen()) nResult = 0;
        else
        {
            nResult = DSS1GetDiscReason(NET_SIDE, PcmInfo[pAppCh[ch].nLogicPcm ].nDSS1LinkId,
                                        pAppCh[ch].nTs, bDiscReason);

            if (-1 == nResult) nResult = 0;
        }

        break;

    case ISUP_CH:

        if (!bOpenIsupApi) nResult = 0;
        else nResult = p->wReleaseReason;

        break;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        APIDEBUG_RETURN_INT(nResult);
    }

#endif
    return nResult;

    //+++start+++ added by xxh for SC-421, 2008.1.18
}//+++end+++ added by xxb, for get ISUP/ISDN release reason,2005.03.30

//+++start+++ added by xxb,for API get CPG msu,2005.05.27.
int WINAPI SsmIsHaveCpg(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmIsHaveCpg(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp; //modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28

    PISUPCIC_INFO pCic;

    int nResult = -1;

    if (ISUP_CH == pCh->nHwChType)
    {
        if (0xffff != pCh->wCicIndex)
        {
            if (S_CALL_WAIT_REMOTE_PICKUP == p->wCallStep)
            {
                pCic = IsupCfg.pCicInfo + pCh->wCicIndex;
                nResult = pCic->nMsuCpgLen ? 1 : 0;
            }
        }
    }
    else
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported!");
    }

    if (nResult == -1)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return nResult;
}

int WINAPI SsmGetCpg(int ch, char* szmsg, int* msglen)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetCpg(%d, %08x, %08x): ", ch, szmsg, msglen);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;  //modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28

    PISUPCIC_INFO pCic;

    int nResult = -1;

    if (ISUP_CH == pCh->nHwChType)
    {
        if (0xffff != pCh->wCicIndex)
        {
            if (S_CALL_WAIT_REMOTE_PICKUP == p->wCallStep)
            {
                pCic = IsupCfg.pCicInfo + pCh->wCicIndex;

                if (pCic->nMsuCpgLen)
                {
                    memcpy(szmsg , &pCic->MsuCpg, pCic->nMsuCpgLen);
                    *msglen = pCic->nMsuCpgLen;
                    nResult = 0;
                }
            }
        }
    }
    else
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported!");
    }

    if (nResult == -1)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return nResult;
}

//+++end+++ added by xxb,for API get CPG msu,2005.05.27.

//+++begin+++ added by xxb, for Tup被叫锁定,2005.07.19
int WINAPI SsmSetCalleeHoldFlag(int ch, BOOL bFlag)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetCalleeHoldFlag(%d, %d): ", ch, bFlag);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;  //modify "CallOp." to "pCallOp" by xxb, for new no voice res circuit,2005.07.28

    PCIC_INFO pCic;

    int nResult = -1;

    if (TUP_CH == pCh->nHwChType)
    {
        if (0xffff != pCh->wCicIndex)
        {
            if (S_CALL_TALKING == p->wCallStep)
            {
                pCic = TupCfg.pCicInfo + pCh->wCicIndex;
                pCic->bCalleeHoldFlag = bFlag;
                nResult = 0;
            }
        }
    }
    else
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported!");
    }

    if (nResult == -1)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return nResult;
}

//+++end+++ added by xxb, for Tup被叫锁定,2005.07.19

//+++begin+++ added by xxb, for new no voice res circuit,2005.07.28
////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////sanhui gateway api///////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////
//RETURN:
// -1:  error occured.
// >=0: length of received caller ID string
int WINAPI ShgGetCallerId(int nLocPcmNo, int nTs, LPSTR szCallerId)
{
    int i, nRxCallerIdLen;
    PCALL_OP pCall = NULL;

    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs);
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            pCall = &p->CallOp;
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            pCall = &pTup->CallOp;
        }
    }

    if (NULL == pCall) return -1;

    if (pCall->nRxCallerIdLen == 0)
    {
        szCallerId[0] = '\0';
        return 0;
    }

    nRxCallerIdLen = 0;

    for (i = 0; i < pCall->nRxCallerIdLen; i++)
    {
        if (isprint(pCall->szRxCallerIdBuf[i])) // output printable character.
            szCallerId[nRxCallerIdLen++] = pCall->szRxCallerIdBuf[i];
    }

    szCallerId[nRxCallerIdLen] = '\0';

    return nRxCallerIdLen;
}

char* WINAPI ShgGetCallerIdA(int nLocPcmNo, int nTs)
{
    PCALL_OP pCall;

    if (!SsmApiIsOpen()) return NULL;

    if (!ValidatePcmNo(nLocPcmNo)) return NULL;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs);
        return NULL;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return NULL;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            pCall = &p->CallOp;

            pCall->szRxCallerIdBuf[pCall->nRxCallerIdLen] = '\0';

            return pCall->szRxCallerIdBuf;
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return NULL;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            pCall = &pTup->CallOp;

            pCall->szRxCallerIdBuf[pCall->nRxCallerIdLen] = '\0';

            return pCall->szRxCallerIdBuf;
        }
    }

    return NULL;
}


//RETURN:
// -1:  error occured.
// =0: length of received caller ID string
int WINAPI ShgClearCallerId(int nLocPcmNo, int nTs)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs);
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            p->CallOp.nRxCallerIdLen = 0;
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            pTup->CallOp.nRxCallerIdLen = 0;
        }
    }

    return -1;
}



//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@ CALL OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

//*************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*************************************************************************
int WINAPI ShgPickup(int nLocPcmNo, int nTs)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs);
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            BOOL bResult = IsupPickup(p);

            return bResult ? 0 : -1;
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            BOOL bResult = TupPickup(pTup);

            return bResult ? 0 : -1;
        }
    }

    return -1;
}


//*************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*************************************************************************
int WINAPI ShgHangup(int nLocPcmNo, int nTs)
{
    BOOL bResult = FALSE;

    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs);
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            bResult = IsupHangup(p);

            return bResult ? 0 : -1;
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            bResult = TupHangup(pTup);

            return bResult ? 0 : -1;
        }
    }

    return -1;
}

int WINAPI ShgHangupEx(int nLocPcmNo, int nTs, UCHAR ucCauseVal)
{
    BOOL bResult = FALSE;

    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs);
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            bResult = IsupHangupEx(p, ucCauseVal);

            return bResult ? 0 : -1;
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            bResult = TupHangup(pTup);

            return bResult ? 0 : -1;
        }
    }

    return -1;
}

//*************************************************************************
//PARAMETERS:
// wSearchMode: specifing type of channel to search for an idle channel
//     bit1 bit0  bit_x=1: search; =0: ignore
//     SS1_Ch ANALOG_CH
// dwPrecedence: reserve, should be set to 0.
//RETURN:
// -1:  error occured
// >=0: idle channel found to callout
//*************************************************************************
int WINAPI ShgSearchIdleCallOutCh(WORD wSearchMode, DWORD dwPrecedence)
{
    int nResult;

    if (!SsmApiIsOpen()) return -1;

    if ((wSearchMode&0x80) && bOpenIsupApi && (nResult = IsupSearchIdleCalloutCh(1 , dwPrecedence)) != -1 ||  // search Idle ch in ISUP Callout channel of LinkSet
            (wSearchMode & 0x20) && bOpenIsupApi && (nResult = IsupSearchIdleCalloutCh()) != -1   // search in ISUP CallOut channel//added by ouyang for isup,2003.9.20
       )
    {
        PISUPCIC_INFO p;
        p = IsupCfg.pCicInfo + nResult;
        return (int)p->ucLocalPcmNo*32 + (int)p->ucTs;
    }
    else if (
        (wSearchMode&0x40) && bOpenTupApi  && (nResult = TupSearchIdleCalloutCh(1 , dwPrecedence)) != -1 ||  // search Idle ch in TUP CallOut channel of LinkSet
        (wSearchMode & 0x04) && bOpenTupApi  && (nResult = TupSearchIdleCalloutCh()) != -1 // search in TUP CallOut channel
    )
    {
        PCIC_INFO pTup;
        pTup = TupCfg.pCicInfo + nResult;
        return (int)pTup->ucLocalPcmNo*32 + (int)pTup->ucTs;
    }

    wErrorCode = C_ERROR_IdleChNotFound;

    wsprintf(szSsmErrMsg, "return=ERROR: Invalid Parameter %d, or can not find Idle Ch!", wSearchMode);

    return -1;
}



//*************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*************************************************************************
int WINAPI ShgAutoDial(int nLocPcmNo, int nTs, LPSTR szPhoNum)
{
    int nResult = -1;

    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs);
        return -1;
    }

    // 被叫号码长度检查
    int nPhoNumLen = strlen(szPhoNum);

    if (nPhoNumLen == 0 || nPhoNumLen >= AutoDialBUFSIZE)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "error length of Phone number=%d", nPhoNumLen);
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            // 清空被叫号码缓冲区
            memset(p->CallOp.szAutoDialBuf, 0, AutoDialBUFSIZE);

            nResult = IsupAutoDial(p, szPhoNum);

            return nResult;
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            // 清空被叫号码缓冲区
            memset(pTup->CallOp.szAutoDialBuf, 0, AutoDialBUFSIZE);

            nResult = TupAutoDial(pTup, szPhoNum);

            return nResult;
        }
    }

    return -1;
}



//*************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*************************************************************************
int WINAPI ShgAppendPhoNum(int nLocPcmNo, int nTs, LPSTR szPhoNum)
{
    //+++start+++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    if (strlen(szPhoNum) > AutoDialBUFSIZE)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Length of szPhoNum must less than or equal to %d", AutoDialBUFSIZE);
        return -1;
    }

    //+++ end +++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs);
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            if (!IsupAppendPhoNum(p, szPhoNum)) return -1;

            return 0;
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            if (!TupAppendPhoNum(pTup, szPhoNum)) return -1;

            return 0;
        }
    }

    return -1;
}


//*************************************************************************
//RETURN:
// -1:      error occured
// 0=DIAL_STANDBY:   no AutoDial is in process
// 1=DIAL_DIALING:   dialing
// 2=DIAL_ECHOTONE:  ring echo detected, but dial process not finished
// 3=DIAL_NO_DIALTONE:  no dial tone found, dial process stopped
// 4=DIAL_BUSYTONE:  busy tone found, dial process stopped
// 5=DIAL_ECHO_NOVOICE: no voice found after ring echo, dial process stopped
// 6=DIAL_NOVOICE:   no voice found, dial process stopped
// 7=DIAL_VOICE:   remote pickuped because voice found, dial process stopped
// 8=DIAL_VOICEF1:   remote pickuped because voice F1 found, dial process stopped
// 9=DIAL_VOICEF2:   remote pickuped because voice F2 found, dial process stopped
// 10=DIAL_NOANSWER:  no answer, dial process stopped
// DIAL_FAILURE=11,
// DIAL_INVALID_PHONUM=12
//*************************************************************************
int WINAPI ShgChkAutoDial(int nLocPcmNo, int nTs)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs);
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            return (int)p->CallOp.wAutoDialResult;
        }
        else
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            return (int)pTup->CallOp.wAutoDialResult;
        }
    }

    return -1;
}

int WINAPI ShgGetAutoDialFailureReason(int nLocPcmNo, int nTs)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs);
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            return (int)p->CallOp.wAutoDialFailReason;
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            return (int)pTup->CallOp.wAutoDialFailReason;
        }
    }

    return -1;
}

//参数说明：
// pdwBlockState(输出):
//    返回指定通道本地闭塞状态。对于7号信令，可能是下列值(比特)的组合：
//    BLOCK_TupRcvSGB  本通道因收到对端SGB群闭塞信号而闭塞
//    BLOCK_TupRcvHGB  本通道因收到对端HGB群闭塞信号而闭塞
//    BLOCK_TupRcvMGB  本通道因收到对端MGB群闭塞信号而闭塞
//    BLOCK_TupRcvBLO  本通道因收到对端BLO电路闭塞信号而闭塞
//    BLOCK_AppBlockCic 本通道因应用程序SsmBlockLocalCh()函数调用而闭塞
//    BLOCK_AppBlockPCM 本通道因应用程序SsmBlockLocalPCM()函数调用而闭塞
//函数返回：
// -1： 调用失败；
// 0：  调用成功；
//功能描述：
// 本函数取得指定通道的本地闭塞情况。当某通道由于收到对端闭塞信号时，通道在完成当前
// 接续后（如果由无）即转移到对端闭塞状态；如果是因为SsmBlockLocalCh()函数调用或
// SsmBlockLocalPCM()函数调用而闭塞则转移到本地闭塞状态。通道处于闭塞状态时，驱动程序
// 不再处理应用程序的呼出接续请求，但对来话进行正常的接续处理。
int WINAPI ShgQueryLocalChBlockState(int nLocPcmNo, int nTs, PDWORD pdwBlockState)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs); // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx && 0 == PcmInfo[nLocPcmNo].nSs7_XUP)
    {
        PCIC_INFO pTup;

        if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

        pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

        *pdwBlockState = TupQueryLocalCircuitBlockState(pTup);
    }

    return -1;
}

//函数功能：
// 闭塞指定的本地通道。当通道处于本地闭塞状态时，该通道的自动呼出功能将被自动关闭。
// 当满足下列条件时通道将处于闭塞状态：
// 1、应用程序成功调用本函数
// 2、驱动程序收到对端交换机的闭塞命令。对于中国7号信令，包括收到了BLO消息、
//    MGB、SGB、HGB电路群闭塞消息
//函数返回：
// -1： 调用失败；
// 0：  调用成功；
int WINAPI ShgBlockLocalCh(int nLocPcmNo, int nTs)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs); // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx && 0 == PcmInfo[nLocPcmNo].nSs7_XUP)
    {
        PCIC_INFO pTup;

        if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

        pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

        if (TupBlockLocalCircuit(pTup) == -1)
        {
            return -1;
        }
    }

    return -1;
}

//函数功能：
// 解除闭塞指定的本地通道。当本地通道处于本地闭塞状态时，该通道的自动呼出功能将被自动关闭。
//函数返回：
// -1： 调用失败；
// 0：  调用成功；
int WINAPI ShgUnblockLocalCh(int nLocPcmNo, int nTs)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs); // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx && 0 == PcmInfo[nLocPcmNo].nSs7_XUP)
    {
        PCIC_INFO pTup;

        if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

        pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

        if (TupUnblockLocalCircuit(pTup) == -1)
        {
            return -1;
        }
    }

    return -1;
}



//参数说明：
// pdwBlockState(输出):
//  返回指定通道本地闭塞状态。对于7号信令，可能是下列值(比特)的组合：
//  BLOCK_TupRcvSGB  本PCM因收到对端SGB群闭塞信号而闭塞
//  BLOCK_TupRcvHGB  本PCM因收到对端HGB群闭塞信号而闭塞
//  BLOCK_TupRcvMGB  本PCM因收到对端MGB群闭塞信号而闭塞
//  BLOCK_AppBlockPCM 本PCM因应用程序SsmBlockLocalPCM()函数调用而闭塞
//函数返回：
// -1： 调用失败；
// 0：  调用成功；
//功能描述：
// 本函数取得指定PCM链路的本地闭塞情况。
//
int WINAPI ShgQueryLocalPCMBlockState(int nLocPcmNo, PDWORD pdwBlockState)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    PPCM_INFO p = &PcmInfo[nLocPcmNo];

    if ((7 == p->nSSx) && (0 == p->nSs7_XUP))
    {
        if (!TupApiIsOpen()) return -1;

        *pdwBlockState = TupQueryLocalPCMBlockState((UCHAR)nLocPcmNo);

        return 0;
    }

    wErrorCode = C_ERROR_UNSUPPORTED_OP;

    wsprintf(szSsmErrMsg, "Operation not supported!");
    return -1;
}

int WINAPI ShgBlockLocalPCM(int nLocPcmNo)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    PPCM_INFO p = &PcmInfo[nLocPcmNo];

    if ((7 == p->nSSx) && (0 == p->nSs7_XUP))
    {
        if (!TupApiIsOpen()) return -1;

        if (TupBlockLocalPCM((UCHAR)nLocPcmNo) == -1)
        {
            return -1;
        }

        return 0;
    }

    wErrorCode = C_ERROR_UNSUPPORTED_OP;

    wsprintf(szSsmErrMsg, "Operation not supported!");
    return -1;
}

int WINAPI ShgUnblockLocalPCM(int nLocPcmNo)
{
    if (!SsmApiIsOpen()) return -1;

    PPCM_INFO p = &PcmInfo[nLocPcmNo];

    if ((7 == p->nSSx) && (0 == p->nSs7_XUP))
    {
        if (!TupApiIsOpen()) return -1;

        if (TupUnblockLocalPCM((UCHAR)nLocPcmNo) == -1)
        {
            return -1;
        }

        return 0;
    }

    wErrorCode = C_ERROR_UNSUPPORTED_OP;

    wsprintf(szSsmErrMsg, "Operation not supported!");
    return -1;
}


int WINAPI ShgBlockRemoteCh(int nLocPcmNo, int nTs)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs); // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            if (!bOpenIsupApi) return -1;

            if (IsupBlockRemoteCic(p) == -1)
            {
                return -1;
            }

            return 0;
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            if (!bOpenTupApi) return -1;

            if (TupBlockRemoteCic(pTup) == -1)
            {
                return -1;
            }

            return 0;
        }
    }

    return -1;
}

int WINAPI ShgUnblockRemoteCh(int nLocPcmNo, int nTs)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs); // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            if (!bOpenIsupApi) return -1;

            if (IsupUnblockRemoteCic(p) == -1)
            {
                return -1;
            }

            return 0;
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            if (!bOpenTupApi) return -1;

            if (TupUnblockRemoteCic(pTup) == -1)
            {
                return -1;
            }

            return 0;
        }
    }

    return -1;
}

int WINAPI ShgGetRemoteChBlockStatus(int nLocPcmNo, int nTs)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs); // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            if (!bOpenIsupApi) return -1;

            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            return IsupGetRemoteChBlockStatus(p);
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            if (!bOpenTupApi) return -1;

            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            return TupGetRemoteChBlockStatus(pTup);
        }
    }

    return -1;
}

int WINAPI ShgBlockRemotePCM(int nLocPcmNo, DWORD dwBlockMode)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    PPCM_INFO p = &PcmInfo[nLocPcmNo];

    if (7 == p->nSSx)
    {
        if (p->nSs7_XUP == 1)
        {
            if (!bOpenIsupApi) return -1;

            if (IsupBlockRemotePCM((UCHAR)nLocPcmNo, dwBlockMode) == -1)
            {
                return -1;
            }

            return 0;
        }
        else if (p->nSs7_XUP == 0)
        {
            if (!TupApiIsOpen()) return -1;

            if (TupBlockRemotePCM((UCHAR)nLocPcmNo, dwBlockMode) == -1)
            {
                return -1;
            }

            return 0;
        }
    }

    wErrorCode = C_ERROR_UNSUPPORTED_OP;

    wsprintf(szSsmErrMsg, "Operation not supported!");
    return -1;
}

int WINAPI ShgUnblockRemotePCM(int nLocPcmNo, DWORD dwUnblockMode)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    PPCM_INFO p = &PcmInfo[nLocPcmNo];

    if (p->nSSx == 7)
    {
        if (p->nSs7_XUP == 1)
        {
            if (!bOpenIsupApi) return -1;

            if (IsupUnblockRemotePCM((UCHAR)nLocPcmNo, dwUnblockMode) == -1)
            {
                return -1;
            }

            return 0;
        }
        else if (p->nSs7_XUP == 0)
        {
            if (!TupApiIsOpen()) return -1;

            if (TupUnblockRemotePCM((UCHAR)nLocPcmNo, dwUnblockMode) == -1)
            {
                return -1;
            }

            return 0;
        }
    }

    wErrorCode = C_ERROR_UNSUPPORTED_OP;

    wsprintf(szSsmErrMsg, "Operation not supported!");
    return -1;
}

int WINAPI ShgGetRemotePCMBlockStatus(int nLocPcmNo, DWORD dwBlockMode)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    int nResult;

    PPCM_INFO p = &PcmInfo[nLocPcmNo];

    if (p->nSSx == 7 && p->nSs7_XUP == 0)
    {
        if (!TupApiIsOpen()) return -1;

        nResult = TupGetRemotePCMBlockStatus((UCHAR)nLocPcmNo, dwBlockMode);

        return nResult;
    }

    wErrorCode = C_ERROR_UNSUPPORTED_OP;

    wsprintf(szSsmErrMsg, "Operation not supported!");
    return -1;
}



//RETURN:
// -1: error occured
// 0: standby(hangup) state
// 1: pickuped state
// 2: ringing state, waiting pickup
// 3: talking state
// 4: waiting for dial tone state
// 5: dialing state
// 6: waiting for dial result state
// 7: pending state
// 8: off-line state(REC_CH only)
int WINAPI ShgGetChState(int nLocPcmNo, int nTs)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs); // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            return p->CallOp.wCallStep;
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            return pTup->CallOp.wCallStep;
        }
    }

    return -1;
}

LONG WINAPI ShgGetChStateKeepTime(int nLocPcmNo, int nTs)
{
    LONG lResult;

    if (!SsmApiIsOpen()) return -1L;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs); // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            lResult = (LONG)p->CallOp.dwTimeCnt * 8L; //add by wangjiang 2002.5.l9

            return lResult;
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            lResult = (LONG)pTup->CallOp.dwTimeCnt * 8L; //add by wangjiang 2002.5.l9

            return lResult;
        }
    }

    return -1;
}

int WINAPI ShgGetPendingReason(int nLocPcmNo, int nTs)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs); // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            return p->CallOp.nPendingReason;
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            return pTup->CallOp.nPendingReason;
        }
    }

    return -1;
}


//RETURN:
// -1:  error occured.
// >=0: length of received phone number
int WINAPI ShgGetPhoNumLen(int nLocPcmNo, int nTs)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs); // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            return p->CallOp.nRxPhoNumPos;
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            return pTup->CallOp.nRxPhoNumPos;
        }
    }

    return -1;
}

//RETURN:
// -1:  error occured.
// >=0: length of received phone number
int WINAPI ShgGetPhoNumStr(int nLocPcmNo, int nTs, LPSTR pszPhoNum)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs); // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            strncpy(pszPhoNum, p->CallOp.pcRxPhoNumBuf, p->CallOp.nRxPhoNumPos); //add by wangjiang 2002.5.29

            pszPhoNum[p->CallOp.nRxPhoNumPos] = '\0';

            return p->CallOp.nRxPhoNumPos;
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            strncpy(pszPhoNum, pTup->CallOp.pcRxPhoNumBuf, pTup->CallOp.nRxPhoNumPos); //add by wangjiang 2002.5.29

            pszPhoNum[pTup->CallOp.nRxPhoNumPos] = '\0';

            return pTup->CallOp.nRxPhoNumPos;
        }
    }

    return -1;
}

char* WINAPI ShgGetPhoNumStrA(int nLocPcmNo, int nTs)
{
    if (!SsmApiIsOpen()) return NULL;

    if (!ValidatePcmNo(nLocPcmNo)) return NULL;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs); // appended by cxg,02.20,2002 for API-DEBUG
        return NULL;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return NULL;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            p->CallOp.pcRxPhoNumBuf[p->CallOp.nRxPhoNumPos] = '\0';      //add by wangjiang 2002.5.29

            return p->CallOp.pcRxPhoNumBuf;
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return NULL;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            pTup->CallOp.pcRxPhoNumBuf[pTup->CallOp.nRxPhoNumPos] = '\0';      //add by wangjiang 2002.5.29

            return pTup->CallOp.pcRxPhoNumBuf;
        }
    }

    return NULL;
}

//added by xxb,2002.5.17 begin

//RETURN:
// -1:  error occured.
// >=0: length of received phone number
int WINAPI ShgGet1stPhoNumLen(int nLocPcmNo, int nTs)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs); // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            return p->CallOp.nRx1stPhoNumPos;
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            return pTup->CallOp.nRx1stPhoNumPos;
        }
    }

    return -1;
}

//RETURN:
// -1:  error occured.
// >=0: length of received phone number
int WINAPI ShgGet1stPhoNumStr(int nLocPcmNo, int nTs, LPSTR pszPhoNum)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs); // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            strncpy(pszPhoNum, p->CallOp.pcRx1stPhoNumBuf, p->CallOp.nRx1stPhoNumPos); //modified by wangjiang 2002.5.29

            pszPhoNum[p->CallOp.nRx1stPhoNumPos] = '\0';

            return p->CallOp.nRx1stPhoNumPos;
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            strncpy(pszPhoNum, pTup->CallOp.pcRx1stPhoNumBuf, pTup->CallOp.nRx1stPhoNumPos); //modified by wangjiang 2002.5.29

            pszPhoNum[pTup->CallOp.nRx1stPhoNumPos] = '\0';

            return pTup->CallOp.nRx1stPhoNumPos;
        }
    }

    return -1;
}

//RETURN:
// -1:  error occured.
// >=0: length of received phone number
char *WINAPI ShgGet1stPhoNumStrA(int nLocPcmNo, int nTs)
{
    if (!SsmApiIsOpen()) return NULL;

    if (!ValidatePcmNo(nLocPcmNo)) return NULL;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs); // appended by cxg,02.20,2002 for API-DEBUG
        return NULL;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return NULL;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            p->CallOp.pcRx1stPhoNumBuf[p->CallOp.nRx1stPhoNumPos] = '\0';

            return p->CallOp.pcRx1stPhoNumBuf;
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return NULL;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            pTup->CallOp.pcRx1stPhoNumBuf[pTup->CallOp.nRx1stPhoNumPos] = '\0';

            return pTup->CallOp.pcRx1stPhoNumBuf;
        }
    }

    return NULL;
}

//RETURN:
// -1:  error occured.
// 0:  operation succeeds
int WINAPI ShgEnableAutoSendKB(int nLocPcmNo, int nTs, BOOL bEnable)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs); // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            p->CallOp.bAutoSendKB = bEnable;

            return 0;
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            pTup->CallOp.bAutoSendKB = bEnable;

            return 0;
        }
    }

    return -1;
}

//RETURN:
// -1:  error occured.
// 0:  operation succeeds
int WINAPI ShgGetAutoSendKBFlag(int nLocPcmNo, int nTs)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs); // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            return (int)p->CallOp.bAutoSendKB;
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            return (int)pTup->CallOp.bAutoSendKB;
        }
    }

    return -1;
}

int WINAPI ShgSetKB(int nLocPcmNo, int nTs, BYTE btSigKB)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs); // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    int   nResult;

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            p->CallOp.btSigKB = btSigKB;

            nResult = ISUP_SetKB(p, btSigKB);

            return nResult;
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            pTup->CallOp.btSigKB = btSigKB;

            nResult = TupSetKB(pTup, btSigKB);

            return nResult;
        }
    }

    return -1;
}

int WINAPI ShgSetTxCallerId(int nLocPcmNo, int nTs, LPSTR pszTxCallerId)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs); // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    if (strlen(pszTxCallerId) >= TxCallerIdBUFSIZE)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "length of callerID string out of range! \"CallerId=%s\"", pszTxCallerId);
//  if(Cfg.bApiDbg) DVApiShowError();
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            return IsupSetTxCallerId(p, pszTxCallerId);
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            return TupSetTxCallerId(pTup, pszTxCallerId);
        }
    }

    return -1;
}

int WINAPI ShgGetTxCallerId(int nLocPcmNo, int nTs, LPSTR pszTxCallerId)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs); // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            return IsupGetTxCallerId(p, pszTxCallerId);
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            return TupGetTxCallerId(pTup, pszTxCallerId);
        }
    }

    return -1;
}


int WINAPI ShgGetKB(int nLocPcmNo, int nTs)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs); // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx)
    {
        if (1 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PISUPCIC_INFO p;

            if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

            p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            return (int)p->CallOp.btSigKB;
        }
        else if (0 == PcmInfo[nLocPcmNo].nSs7_XUP)
        {
            PCIC_INFO pTup;

            if (TupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_CIC_INDEX) return -1;

            pTup = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[nLocPcmNo][nTs];

            return (int)pTup->CallOp.btSigKB;
        }
    }

    return -1;
}

//+++BEGIN+++ added by mengjin for 动态设置主叫类别,2004.11.22
int WINAPI ShgSetISUPCAT(int nLocPcmNo, int nTs,  UCHAR ucCallerCAT)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs); // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    if (7 == PcmInfo[nLocPcmNo].nSSx && 1 == PcmInfo[nLocPcmNo].nSs7_XUP)
    {
        PISUPCIC_INFO p;

        if (IsupCfg.wCicToCicIdx[nLocPcmNo][nTs] == INVALID_ISUPCIC_INDEX) return -1;

        p = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocPcmNo][nTs];

        p->ucCAT = ucCallerCAT;

        return 0;
    }

    return -1;
}

//+++END+++ added by mengjin for 动态设置主叫类别,2004.11.22
//+++end+++ added by xxb, for new no voice res circuit,2005.07.28

//---Start--- added by cxq for 呼入通道所对应的link组,05.10.25
int WINAPI SsmGetInboundLinkSet(int nBCh, LPWORD pwLinkSetNo, LPSTR pszOpc, LPSTR pszDpc)
{
    int nResult = -1;
    int nPcmNo = -1;
    int nDpcIndex = -1;
    char OpcBuf[20];
    char DpcBuf[20];
    PISUPCIC_INFO pISUPCic = NULL;
    PCIC_INFO   pTupCic = NULL;

#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = nBCh; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmGetInboundLinkSet(%d, %08x, 0x%08lx, 0x%08lx): ", nBCh, pwLinkSetNo, pszOpc,pszDpc);
    }
	
#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(nBCh)) return -1;

    PCH_INFO pCh = &Board[pAppCh[nBCh].nBId].pCh[pAppCh[nBCh].nBCh];

    PCALL_OP p = pCh->pCallOp;

    if (pszOpc == NULL || pszDpc == NULL)
    {
        return -1;
    }

    memset(OpcBuf, 0, 20);

    memset(DpcBuf, 0, 20);

    switch (pCh->nHwChType)
    {
    case ANALOG_CH:
        nResult = -1;
        break;

    case SS1_CH:
        nResult = -1;
        break;

    case TUP_CH:

        if (0xffff == pCh->wCicIndex) return -1;

        pTupCic = TupCfg.pCicInfo + pCh->wCicIndex;

        nPcmNo = pTupCic->ucLocalPcmNo;

        nDpcIndex = PcmInfo[nPcmNo].nDpcIndex;

        *pwLinkSetNo = nDpcIndex;

        wsprintf(OpcBuf, "%d.%d.%d",
                 DpcList[nDpcIndex].Opc.ucMsa,
                 DpcList[nDpcIndex].Opc.ucSsa,
                 DpcList[nDpcIndex].Opc.ucSp);

        strcpy(pszOpc, OpcBuf);

        wsprintf(DpcBuf, "%d.%d.%d",
                 DpcList[nDpcIndex].Dpc.ucMsa,
                 DpcList[nDpcIndex].Dpc.ucSsa,
                 DpcList[nDpcIndex].Dpc.ucSp);

        strcpy(pszDpc, DpcBuf);

        nResult = 1;

        break;

    case ISUP_CH:
        if (0xffff == pCh->wCicIndex) return -1;//added by xxb, for new no voice res circuit,2005.07.28

        pISUPCic = IsupCfg.pCicInfo + pCh->wCicIndex;

        nPcmNo = pISUPCic->ucLocalPcmNo;

        nDpcIndex = PcmInfo[nPcmNo].nDpcIndex;

        *pwLinkSetNo = nDpcIndex;

        wsprintf(OpcBuf, "%d.%d.%d",
                 DpcList[nDpcIndex].Opc.ucMsa,
                 DpcList[nDpcIndex].Opc.ucSsa,
                 DpcList[nDpcIndex].Opc.ucSp);

        strcpy(pszOpc, OpcBuf);

        wsprintf(DpcBuf, "%d.%d.%d",
                 DpcList[nDpcIndex].Dpc.ucMsa,
                 DpcList[nDpcIndex].Dpc.ucSsa,
                 DpcList[nDpcIndex].Dpc.ucSp);

        strcpy(pszDpc, DpcBuf);

        nResult = 1;

        break;

    case ISDN_USER_CH:
    case ISDN_NET_CH:
        nResult = -1;

        break;
    }
#ifdef SHP_A3_TRACE
	if (nResult == -1)
    {
        if (Cfg.bApiDbg) DVApiShowError(nBCh);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }
	else
	{
		if (Cfg.bApiDbg) DVApiShowOK(nBCh);//add param "ch" //added by xxh for write api to log, 2006.12.19
	}
#endif
    return nResult;
}

//--- end --- added by cxq for 呼入通道所对应的link组,05.10.25

//+++begin+++ added by xxb, for 051116-new-北京亚库-实现从IAM消息里取转呼的原因值,2005.12.02
int WINAPI SsmGetRedirectionInfReason(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetRedirectionInfReason(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;

    int nResult = -1;

    if (ISUP_CH == pCh->nHwChType)
    {
        if (0xffff != pCh->wCicIndex)
        {
            nResult = IsupGetRedirectionInfReason(IsupCfg.pCicInfo + pCh->wCicIndex);
        }
    }

    //++START++ added by sniffxu for SHN Card and update by zyq 2007.10.15
    else if (SIP_CH == pCh->nHwChType)
    {
        nResult = SipIcGetRedirectionInfReason(pCh);
    }

    //++ END ++ added by sniffxu for SHN Card and update by zyq 2007.10.15

	//+++start+++	added by wangfeng for sc-5268, 2010.09.07
	else if (ISDN_USER_CH == pCh->nHwChType ) 
	{
		nResult = ISDNGetRedirReason(USER_SIDE, ch);
	}
    else if ( ISDN_NET_CH == pCh->nHwChType )
	{
		nResult = ISDNGetRedirReason(NET_SIDE, ch);
	}
	//+++ end +++	added by wangfeng for sc-5268, 2010.09.07
	else
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported!");
    }

    if (nResult == -1)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return nResult;
}//+++end+++ added by xxb, for 051116-new-北京亚库-实现从IAM消息里取转呼的原因值,2005.12.02

//+++start+++	added by wangfeng for sc-5268, 2010.09.07
int WINAPI SsmGetRedirectionInfNum(int ch, LPSTR szRedirectNum)
{
#ifdef SHP_A3_TRACE
	
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetRedirectionInfNum(%d): ", ch);
	
#endif
    if (!SsmApiIsOpen()) return -1;
	
    if (!ValidateAppCh(ch)) return -1;

	if (szRedirectNum==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : szRedirectNum is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
	
    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	
    PCALL_OP p = pCh->pCallOp;
	
    int nResult = -1;
	
	if (ISDN_USER_CH == pCh->nHwChType ) 
	{
		nResult = ISDNGetRedirectNum(USER_SIDE, ch, szRedirectNum);
	}
    else if ( ISDN_NET_CH == pCh->nHwChType )
	{
		nResult = ISDNGetRedirectNum(NET_SIDE, ch, szRedirectNum);
	}
	else
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported!");
    }
	
    if (nResult == -1)
    {
#ifdef SHP_A3_TRACE
		
        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
		
#endif
        return -1;
    }
	
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
	
#endif
    return nResult;
}
//+++ end +++	added by wangfeng for sc-5268, 2010.09.07

//+++START+++ added by yxh for 051121-new-北京慧点-使用9052、9030芯片的卡增加读写EEPROM中固定8字节接口, 2005.12.06
int WINAPI SsmReadBoardEepromShareSection(int nBId, PVOID pV, int nLen)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmReadBoardEepromShareSection(%d 0x%08lx %d): ", nBId, (unsigned long)pV, nLen);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (Board[nBId].nState != BS_USABLE) return -1;

    if (nLen != 8)
    {
        return -1;
    }

    if (HwRdWtEeprom(nBId, 0, pV, nLen))
    {
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowOK();
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return 0;
    }
    else
    {
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
            if (Cfg.bApiDbg) DVApiShowINT(-1);
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }
}

int WINAPI SsmWriteBoardEepromShareSection(int nBId, PVOID pV, int nLen)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmWriteBoardEepromShareSection(%d 0x%08lx %d): ", nBId, (unsigned long)pV, nLen);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (Board[nBId].nState != BS_USABLE) return -1;

    if (nLen != 8)
    {
        return -1;
    }

    if (HwRdWtEeprom(nBId, 1, pV, nLen))
    {
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowOK();
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return 0;
    }
    else
    {
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
            if (Cfg.bApiDbg) DVApiShowINT(-1);
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }
}

//+++ END +++ added by yxh for 051121-new-北京慧点-使用9052、9030芯片的卡增加读写EEPROM中固定8字节接口, 2005.12.06

//+++start+++ added by cxq, for Isup 主叫号码参数设置, 2005.12.06
int WINAPI SsmSetIsupFlag(int ch, int nType, DWORD dwValue, PVOID pV)
{
    int nRet = -1;
    PISUPCIC_INFO pCic = NULL;
    PCH_INFO pCh = NULL;
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetIsupFlag(%d, %d, %d, 0x%08lx): ", ch,nType,dwValue, (unsigned long)pV);
#endif

    if (!ValidateAppCh(ch))
        return -1;

    if (IsupCfg.wMaxCic <= 0)
        return -1;

    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

//+++START+++ modified by yushu for 061016 - BUG - 软件部 - ISUP/TUP等协议相关API在非期望协议下调用时，添加异常处理,2006-11-22
    if (pCh->nHwChType != 11)
        return -1;

//+++ END +++ modified by yushu for 061016 - BUG - 软件部 - ISUP/TUP等协议相关API在非期望协议下调用时，添加异常处理,2006-11-22

    pCic = IsupCfg.pCicInfo + pCh->wCicIndex;

    switch (nType)
    {
    case ISUP_CallerParam:
        pCic->wCallerNumParam = (WORD)dwValue;
        nRet = 1;
        break;
    case ISUP_PhoNumParam://added by cxq, for Isup 获取主被叫号码参数设置, 2005.12.14
        pCic->wPhoNumParam = (WORD)dwValue;
        nRet = 1;
        break;
        //+++start+++ added by cxq for 带号码改发信息的REL, 2006.07.03
    case ISUP_PhoNumREL:
    {
        if (!pV)
        {
            nRet = -1;
            break;
        }

        UCHAR u;

        WORD k, r, m;
        UCHAR ucMsgType[2];
        PISUP_RIREL p = (PISUP_RIREL)pV;

        pCic->bRiREL = TRUE;
        pCic->wRIMsg = p->wRIMsg;
        pCic->wRIPhoNumPara = p->wRIPhoNumPara;
        pCic->wPhoNumLen = p->wPhoNumLen;

        for (k = 0; k < p->wPhoNumLen; k++)
        {
            u = CharToIsupPhoNum(p->ucRIPhoNum[k]);

            if (u == 0xff)
            {
                wErrorCode = C_ERROR_INVALID_PARAMETER;
                wsprintf(szSsmErrMsg, "Error: phone number of caller-ID must be 0..9! pcm=%u ts=%u", pCic->ucLocalPcmNo, pCic->ucTs);
				APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
                return -1;
            }

            r = k % 2;

            m = k / 2;
            pCic->ucRIPhoNum[m] = (r == 0) ? u : (u << 4) | pCic->ucRIPhoNum[m];
        }

        ucMsgType[0] = C_ISUP_REL;

        ucMsgType[1] = C_ISUP_REL_RIPHO;

        if (!IsupOnCicEvent(E_ISUP_SETFlag, pCic, (PVOID)ucMsgType, 2, 0))
        {
            wErrorCode = C_ERROR_OP_UNOPENED;
            wsprintf(szSsmErrMsg, "operation not open! pcm=%u ts=%u", pCic->ucLocalPcmNo, pCic->ucTs);
			APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
            return -1;
        }

        nRet = 1;

        break;
    }

    case ISUP_PhoNumRELEx:
    {
        if (!pV)
        {
            nRet = -1;
            break;
        }

        UCHAR u;

        WORD k, r, m;
        UCHAR ucMsgType[2];
        PISUP_RIRELEX p = (PISUP_RIRELEX)pV;

        pCic->bRiREL = TRUE;
        pCic->wRIMsg = p->wRIMsg;
        pCic->wRIPhoNumPara = p->wRIPhoNumPara;
        pCic->wPhoNumLen = p->wPhoNumLen;

        for (k = 0; k < p->wPhoNumLen; k++)
        {
            u = CharToIsupPhoNum(p->ucRIPhoNum[k]);

            if (u == 0xff)
            {
                wErrorCode = C_ERROR_INVALID_PARAMETER;
                wsprintf(szSsmErrMsg, "Error: phone number of caller-ID must be 0..9! pcm=%u ts=%u", pCic->ucLocalPcmNo, pCic->ucTs);
				APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
                return -1;
            }

            r = k % 2;

            m = k / 2;
            pCic->ucRIPhoNum[m] = (r == 0) ? u : (u << 4) | pCic->ucRIPhoNum[m];
        }

        ucMsgType[0] = C_ISUP_REL;

        ucMsgType[1] = p->ucCauseInd;

        if (!IsupOnCicEvent(E_ISUP_SETFlag, pCic, (PVOID)ucMsgType, 2, 0))
        {
            wErrorCode = C_ERROR_OP_UNOPENED;
            wsprintf(szSsmErrMsg, "operation not open! pcm=%u ts=%u", pCic->ucLocalPcmNo, pCic->ucTs);
			APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
            return -1;
        }

        nRet = 1;

        break;
    }

    //+++ end +++ added by cxq for 带号码改发信息的REL, 2006.07.03
    case ISUP_REL_DENY_SetToOther://added by cxq, for Isup 呼叫被拒设置为其它情况, 2005.12.15

        switch (dwValue)
        {
        case C_ISUP_REL_UNN:
        case C_ISUP_REL_NORMAL_REL:
        case C_ISUP_REL_BUSY:
        case C_ISUP_REL_NOREPLY:
        case C_ISUP_REL_DENY:
        case C_ISUP_REL_LACKADDR:
        case C_ISUP_REL_NORMAL:
        case C_ISUP_REL_BLOCK:
	 case C_ISUP_USER_ABSENT:
            pCic->dwREL_DENY_SetToOther = dwValue;
            break;
        default:
			pCic->dwREL_DENY_SetToOther = dwValue;
            break;
        }

        nRet = 1;

        break;
//+++START+++ added by yushu for 060915-NEW-华盛通信-SsmSetIsupFlag支持设置7号信令ISUP原被叫参数,2006-11
    case DefaultIAM_OriginalCalleeParam:
        pCic->wOriginalCalleeParam = static_cast<unsigned short>(dwValue);
        nRet = 1;
        break;
//+++ END +++ added by yushu for 060915-NEW-华盛通信-SsmSetIsupFlag支持设置7号信令ISUP原被叫参数,2006-11
//+++start+++	added by xxh for SC-3241, 2009.3.28
	case ISUP_IAM_TMR:
		{
			pCic->ucTransmissionMediumRequire = (UCHAR)dwValue;
			nRet = 1;
		}
		break;
//+++End+++		added by xxh for SC-3241, 2009.3.28

    default:
        nRet = -1;
        break;
    }
	APIDEBUG_RETURN_INT(nRet);
    return nRet;
}

//+++ end +++ added by cxq, for Isup 主叫号码参数设置, 2005.12.06

//+++start+++ added by cxq, for Isup 获取主被叫号码参数设置, 2005.12.14
int WINAPI SsmGetIsupFlag(int ch, int nType, DWORD *pd)
{
    int nRet = -1;
    PISUPCIC_INFO pCic = NULL;
    PCH_INFO pCh = NULL;
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	*DbgApiCh=ch;
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetIsupFlag(): ");//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#endif

    if (!ValidateAppCh(ch))
        return -1;

    if (IsupCfg.wMaxCic <= 0)
        return -1;

    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

//+++START+++ modified by yushu for 061016 - BUG - 软件部 - ISUP/TUP等协议相关API在非期望协议下调用时，添加异常处理,2006-11-22
    if (pCh->nHwChType != 11)
        return -1;

//+++ END +++ modified by yushu for 061016 - BUG - 软件部 - ISUP/TUP等协议相关API在非期望协议下调用时，添加异常处理,2006-11-22
    pCic = IsupCfg.pCicInfo + pCh->wCicIndex;

    switch (nType)
    {
    case ISUP_CallerParam:
        *pd = pCic->wInboundCallerNumParam;
        nRet = 1;
        break;
    case ISUP_PhoNumParam:
        *pd = pCic->wInboundPhoNumParam;
        nRet = 1;
        break;
	//+++start+++	added by xxh for SC-3241, 2009.8.3
	case ISUP_IAM_TMR:
		*pd = pCic->ucTransmissionMediumRequire;
		nRet = 1;
		break;
	//+++end+++		added by xxh for SC-3241, 2009.8.3
    default:
        nRet = -1;
        break;
    }
	APIDEBUG_RETURN_INT(nRet);//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    return nRet;
}

//+++ end +++ added by cxq, for Isup 获取主被叫号码参数设置, 2005.12.14

//+++start+++ added by cxq for E_CHG_SpyState事件, 2005.11.18
int WINAPI SpyChToCic(int ch)
{
	int nCic=0;//added by yy for SC-4028
	int nResult=-1;//added by yy for SC-4028
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SpyChToCic(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!Board[pCh->nBId].bRunAsSpy)
        return -1;

    //int nCic = pCh->nSpyCic + pCh->nSpyPcm * (HwGetCardType(pAppCh[ch].nBId) ? 23 : 30);

	//+++start+++ added by yy for SC-4028, 2009.12.21
	for (nCic=0;nCic<SpyInfo.nMaxSpyCIC;nCic++)
	{
		int nSpyCic = pAppSpyCIC[nCic].nSpyCic;
		int nSpyPcm = pAppSpyCIC[nCic].nSpyPcm;
		
		PSPYPCMINFO pS = &pSpyPCMInfo[nSpyPcm];
		
		PSPYCICINFO pSpyCicInfo = &pS->SpyCICInfo[nSpyCic];
		if(pSpyCicInfo->pCh[0]->nAppCh == ch 
			||pSpyCicInfo->pCh[1]->nAppCh == ch)
		{
			nResult=nCic;
			break;
		}
	}
	//+++end+++ added by yy for SC-4028, 2009.12.21
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
      if (Cfg.bApiDbg) DVApiShowINT(ch,nResult);
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    return nResult;//modify by yy for SC-4028
}


int WINAPI SpyCicToCh(int nCic,int* pnCh1,int *pnCh2)
{
	int nResult=-1;
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SpyCicToCh(%d,0x%p,0x%p): ", nCic,pnCh1,pnCh2);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!Spy_ValidateCic(nCic))return -1;

	if (NULL == pnCh1 || NULL == pnCh2)
	{
        wsprintf(szSsmErrMsg, "the parameter pnCh1 or pnCh2 maybe null pointer!");
        wErrorCode = C_ERROR_INVALID_PARAMETER;
		nResult =-1;
#ifdef SHP_A3_TRACE
      if (Cfg.bApiDbg) DVApiShowError(nCic);
#endif
		return nResult;
	}

	int nSpyCic = pAppSpyCIC[nCic].nSpyCic;
	int nSpyPcm = pAppSpyCIC[nCic].nSpyPcm;
	
	PSPYPCMINFO pS = &pSpyPCMInfo[nSpyPcm];
	
	PSPYCICINFO pSpyCicInfo = &pS->SpyCICInfo[nSpyCic];
	*pnCh1=pSpyCicInfo->pCh[0]->nAppCh;
	*pnCh2=pSpyCicInfo->pCh[1]->nAppCh;
	
	nResult=0;
	
#ifdef SHP_A3_TRACE
      if (Cfg.bApiDbg) DVApiShowINT(nCic,nResult);
#endif
    return nResult;
}

//+++ end +++ added by cxq for E_CHG_SpyState事件, 2005.11.18

//+++start+++ added by xxb for 060215-new-北京讯鸟-支持通道的计时器功能,2006.2.15
int WINAPI StartTimer(int ch, WORD ClockType)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> StartTimer(%d, %u): ", ch, ClockType);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (ClockType >= MAX_CH_TIMER)
    {
        wsprintf(szSsmErrMsg, "ClockType=%u out of range!", ClockType);
        wErrorCode = C_ERROR_INVALID_PARAMETER;

#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    pCh->dwT[ClockType] = *pCh->pdwHwIntCnt;

    pCh->ucEnT[ClockType] = 1;

#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return 0;
}

DWORD WINAPI ElapseTime(int ch, WORD ClockType)
{
    ULONG ulResult;
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ElapseTime(%d, %u): ", ch, ClockType);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (ClockType >= MAX_CH_TIMER)
    {
        wsprintf(szSsmErrMsg, "ClockType=%u out of range!", ClockType);
        wErrorCode = C_ERROR_INVALID_PARAMETER;

#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    if (!pCh->ucEnT[ClockType])
    {
        wsprintf(szSsmErrMsg, "ClockType=%u timer of channel not started!", ClockType);
        wErrorCode = C_ERROR_OP_FAILURE;

#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
        return -1;
    }

    ulResult = *pCh->pdwHwIntCnt - pCh->dwT[ClockType];

#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowDWORD(ch, ulResult);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    return ulResult;
}

//+++end+++ added by xxb for 060215-new-北京讯鸟-支持通道的计时器功能,2006.2.15

//++Start++ added by mengjin for USB卡Line0输出, 2006.03.13
//RETURN:
// -1:  error occured
// 0:  operation succeeds
int WINAPI SsmSetLine0OutTo(BOOL bEnable)
{
    // appended by cxg,02.20,2002 for API-DEBUG
    int nResult;
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmSetLine0OutTo( %d): ", (int)bEnable);
    }

#endif

    if (!SsmApiIsOpen()) return -1;

    nResult = HwSetLine0OutTo(bEnable);

    APIDEBUG_RETURN_OK   // appended by cxg,02.20,2002 for API-DEBUG
    return nResult;
}

//++End++ added by mengjin for USB卡Line0输出, 2006.03.13

//+++start+++ added by cxq for Tup 呼叫获取摘机信息, 2006.06.21
int WINAPI SsmGetTupFlag(int ch, int nType, DWORD *pd)
{
    int nRet = -1;
    PCIC_INFO pCic = NULL;
    PCH_INFO pCh = NULL;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetTupFlag(%d, %d, %d): ", ch, nType, *pd);

#endif

    if (!ValidateAppCh(ch))
        return -1;

    if (TupCfg.wMaxCic <= 0)
        return -1;

    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

//+++START+++ modified by yushu for 061016 - BUG - 软件部 - ISUP/TUP等协议相关API在非期望协议下调用时，添加异常处理,2006-11-22
    if (pCh->nHwChType != 6)
        return -1;

//+++ END +++ modified by yushu for 061016 - BUG - 软件部 - ISUP/TUP等协议相关API在非期望协议下调用时，添加异常处理,2006-11-22
    pCic = TupCfg.pCicInfo + pCh->wCicIndex;

    switch (nType)
    {
    case Tup_ANX:
        *pd = (DWORD)pCic->wANX;
        nRet = 1;
        break;
    default:
        nRet = -1;
        break;
    }
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
            if (Cfg.bApiDbg) DVApiShowINT(nRet);
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    return nRet;
}

//+++ end +++ added by cxq for Tup 呼叫获取摘机信息, 2006.06.21

//+++start+++ added by xxb,for 060405-new-上海欣国-Isup驱动提供UserTouserInfo参数的配置项,2006.08.23
extern int SetIsupParameter(PCH_INFO pCh,
                                UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,
                                WORD wLength, PUCHAR pucContent);
extern int GetIsupParameter(PCH_INFO pCh, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,
                                PUCHAR pucContent, WORD wNumberOfBytesToWrite, LPWORD lpNumberOfBytesWritten);


int WINAPI SsmSetIsupParameter(int nBCh, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,
                               WORD wLength, PUCHAR pucContent)
{
//add by yz for 08.10.21 for Debug Trace
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        ZeroMemory(szSsmErrMsg, 300);
        wsprintf(szDbgApi, "<API> SsmSetIsupParameter(%d, %0x, %0x, %d, %0x): ", nBCh, ucMsgTypeCode, ucParamTypeCode, wLength, pucContent);
    }

#endif

    if (!ValidateAppCh(nBCh))
    {
#ifdef SHP_A3_TRACE
        wsprintf(szSsmErrMsg, "Channel Type Not Supported!");

        if (Cfg.bApiDbg) DVApiShowError(nBCh);//add param "nBCh" //added by yz for write api to log, 2008.10.21

#endif
        return -1;
    }

    PCH_INFO pCh = &Board[pAppCh[nBCh].nBId].pCh[pAppCh[nBCh].nBCh];

//+++START+++ modified by yushu for 061016 - BUG - 软件部 - ISUP/TUP等协议相关API在非期望协议下调用时，添加异常处理,2006-11-22

    if (pCh->nHwChType != 11)
    {
#ifdef SHP_A3_TRACE
        wsprintf(szSsmErrMsg, "Channel Type Not Supported!");

        if (Cfg.bApiDbg) DVApiShowError(nBCh);//add param "nBCh" //added by yz for write api to log, 2008.10.21

#endif
        return -1;
    }

//+++ END +++ modified by yushu for 061016 - BUG - 软件部 - ISUP/TUP等协议相关API在非期望协议下调用时，添加异常处理,2006-11-22
    if (SetIsupParameter(pCh, ucMsgTypeCode, ucParamTypeCode, wLength, pucContent) == -1)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(nBCh);//add param "nBCh" //added by yz for write api to log, 2008.10.21

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(nBCh);//add param "nBCh" //added by xxh for write api to log, 2006.10.21

#endif
    return 0;
}


int WINAPI SsmSetRtpEncrypt(int nValue)
{
#ifdef SHP_A3_TRACE
	if (nValue >= 0)
    {
        Cfg.SipCfg.nRtpEnableEncrypt = nValue;
    }
#endif
	return 0;
}

int WINAPI SsmPhoSendR2(int ch, int mode)
{
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
    PCALL_OP p = pCh->pCallOp;
	PSS1_OP pSS1 = &pCh->Ss1Op;

	if (mode == 1)
	{//确认接收，被叫号码接受未完全，请对端继续发送号码
		SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_send_next_DNIS_digit, 0xffffffff);
	    pSS1->nNextMFCStat = S_CALL_Ss1InWaitPhoNum;
	    Ss1ToStep(pCh, S_CALL_Ss1InWaitFwdStop);
	}
	else if (mode == 2)
	{//确认接收，被叫号码接受完全
		int bNeedRcvCallerId  = SS1Cfg.bNeedCallerId;
		if (bNeedRcvCallerId && (p->nRxCallerIdPos == 0))  //到达收号长度，收主叫号码
        {
            SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_send_calling_party_category, 0xffffffff);
            pSS1->nNextMFCStat = S_CALL_Ss1InWaitCallerID;
        }
        else               //到达收号长度，不收主叫号码
        {
            SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_switch_to_group_ii, 0xffffffff);
			pSS1->nNextMFCStat = S_CALL_Ss1InWaitKD;
        }
        Ss1ToStep(pCh, S_CALL_Ss1InWaitFwdStop);
	}
	else if (mode == 3)
	{
		SendR2(pCh, R2_MODE_BACKWARD, SS1Cfg.group_a_switch_to_group_ii, (DWORD)SS1Cfg.nA3pTime); // 发送A3p信号
        Ss1ToStep(pCh, S_CALL_Ss1InWaitStopSendA3p);
	}
	else
	{
		return -1;
	}
}


int WINAPI SsmGetIsupParameter(int nBCh, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,
                               PUCHAR pucContent, WORD wNumberOfBytesToWrite, LPWORD lpNumberOfBytesWritten)
{
	//add by yz for 08.10.21 for Debug Trace
	char TempDbgApi[1000];//added by tlg for OS-1046 2012.2.21
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        ZeroMemory(szSsmErrMsg, 300);
        wsprintf(szDbgApi, "<API> SsmGetIsupParameter(%d,0x%08lx,0x%08lx,0x%08lx,%d,0x%08lx):",nBCh,ucMsgTypeCode,ucParamTypeCode,pucContent,wNumberOfBytesToWrite,lpNumberOfBytesWritten);
    }
	
#endif
	
    if (!ValidateAppCh(nBCh))
    {
#ifdef SHP_A3_TRACE
		
        if (Cfg.bApiDbg) DVApiShowError(nBCh);//add param "nBCh" //added by yz for write api to log, 2008.10.21
		
#endif
        return -1;
    }
	
	if (pucContent==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pucContent is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
	
    PCH_INFO pCh = &Board[pAppCh[nBCh].nBId].pCh[pAppCh[nBCh].nBCh];
	
	//+++START+++ modified by yushu for 061016 - BUG - 软件部 - ISUP/TUP等协议相关API在非期望协议下调用时，添加异常处理,2006-11-22
	
    if (pCh->nHwChType != 11)
    {
#ifdef SHP_A3_TRACE
		
        if (Cfg.bApiDbg) DVApiShowError(nBCh);//add param "nBCh" //added by yz for write api to log, 2008.10.21
		
#endif
        return -1;
    }
	
	//+++ END +++ modified by yushu for 061016 - BUG - 软件部 - ISUP/TUP等协议相关API在非期望协议下调用时，添加异常处理,2006-11-22
	//modified by jyp for SC-2943 ,2009.5.14
    //if (!GetIsupParameter(pCh, ucMsgTypeCode, ucParamTypeCode, pucContent, wNumberOfBytesToWrite, lpNumberOfBytesWritten))
	int nResult =GetIsupParameter(pCh, ucMsgTypeCode, ucParamTypeCode, pucContent, wNumberOfBytesToWrite, lpNumberOfBytesWritten);
	/***start*Modify by tlg for OS-1046 **2012.02.21******/
	if ( nResult == 0 )
	{
#ifdef SHP_A3_TRACE	
		if (Cfg.bApiDbg)
		{
			memset(TempDbgApi,0,sizeof(TempDbgApi));
			wsprintf(TempDbgApi, "NumberOfBytesWritten=%d", *lpNumberOfBytesWritten);
			if ( *lpNumberOfBytesWritten > 0) strcat(TempDbgApi, ",Content:");
			unsigned short i,n;
			n = (*lpNumberOfBytesWritten > 272) ? 272 : (*lpNumberOfBytesWritten);
			for ( i = 0; i < n; i++ )
			{
				
				wsprintf(szDbgApi0,"%02x",pucContent[i]);
				strcat(TempDbgApi,szDbgApi0);
			}
			
			if (*lpNumberOfBytesWritten > 272) strcat(TempDbgApi, "...");
			
			strcat(szDbgApi, "return=OK, ");
			strcat(szDbgApi, TempDbgApi);
			OutputDbgviewMsg(nBCh, szDbgApi);
		}
#endif
	}
	else if	( -1 == nResult )
	{
		
#ifdef SHP_A3_TRACE
		
        if (Cfg.bApiDbg) //add param "nBCh" //added by yz for write api to log, 2008.10.21
		{
			DVApiShowError(nBCh);
		}
#endif
    }
	return nResult;
}
/***end*Modify by tlg for OS-1046 **2012.02.21******/
//+++end+++ added by xxb,for 060405-new-上海欣国-Isup驱动提供UserTouserInfo参数的配置项,2006.08.23

//+++START+++ Added by yushu for 061010-BUG-郑州大象-增加可以设置IAI中原被叫地址性质表示语的SsmSetTupParameter, 2006-11-7
extern int SetTupParameter(PCH_INFO pCh,
                               UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,
                               WORD wLength, PUCHAR pucContent);

int WINAPI SsmSetTupParameter(int nBCh, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,
                              WORD wLength, PUCHAR pucContent)
{
	int nResult;
#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
	*DbgApiCh=nBCh;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmSetTupParameter(%d,%d,%d,%d,0x%x): ", nBCh,ucMsgTypeCode,ucParamTypeCode,wLength,pucContent);
#endif

	if(!ValidateAppCh(nBCh))
		return -1;

    PCH_INFO pCh = &Board[pAppCh[nBCh].nBId].pCh[pAppCh[nBCh].nBCh];

	nResult=SetTupParameter(pCh, ucMsgTypeCode, ucParamTypeCode, 
					 wLength, pucContent);
#ifdef SHP_A3_TRACE
	APIDEBUG_RETURN_INT(nResult);
#endif
	return nResult;
}

//+++ END +++ Added by yushu for 061010-BUG-郑州大象-增加可以设置IAI中原被叫地址性质表示语的SsmSetTupParameter, 2006-11-7


//add for 大连天信-接收用户自定义主叫号码, 2006-11-21, begin
int WINAPI SsmGetUserCallerId(int ch, LPSTR szCallerId)
{
    int nResult;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetCallerId(%d, 0x%08lx): ", ch, (unsigned long)szCallerId);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpGetCallerId(pCh, TRUE)) return -1;

    switch (pCh->nHwChType)
    {
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen()) return -1;

        nResult = ISDNGetUserCallerId(USER_SIDE, ch, szCallerId);

        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return -1;

        nResult = ISDNGetUserCallerId(NET_SIDE, ch, szCallerId);

        break;

    default:
        nResult = (int) FetchCallerId(pCh, szCallerId); //add by wangjiang 2002.5.18
    }

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetCallerId != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetCallerId = nResult;

        if (nResult > 0) wsprintf(szDbgApi0, "return=%d:  CallerId=%s", nResult, szCallerId);
        else            wsprintf(szDbgApi0, "return=%d", nResult);

        strcat(szDbgApi, szDbgApi0);

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.121.4
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.121.4
    }

#endif
    return nResult;

}

//add for 大连天信-接收用户自定义主叫号码, 2006-11-21, end

//+++START+++ Add by pgy for SC-190 真人摘机检测,2008/06/12[origin code by schuhwy]
int WINAPI SsmGetAMDResult(int ch) //Add by pgy for SC-190 真人摘机检测,2008/06/12
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetAMDResult(%d): ", ch);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpToneAnalyze(pCh)) return -1; //目前AMD检测是必须在开启信号音检测的前提下，因为AMD的忙音和FAX信号音是靠信号音检测器检测的！

    int nResult = pCh->AMDOp.nAMDResult;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmCheckAMD!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmCheckAMD = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

int WINAPI SsmClearAMDResult(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmClearAMDResult(%d): ", ch);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    ClearAMDResult(pCh);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

int WINAPI SsmControlAMD(int ch, BOOL bStart)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmControlAMD(%d,%d): ", ch, bStart);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    ControlAMD(pCh, bStart);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

//+++END+++ Add by pgy for SC-190 真人摘机检测,2008/06/12[origin code by schuhwy]


//+++start+++ added by lgj for 24DST Release, 2007.01.15
#ifdef OS_MSWIN
BOOL GetDllVersion(LPCTSTR DllName, PSSM_VERSION pDLLVersion)
{
    HMODULE hModule;
    CHAR cSzFilePath[_MAX_PATH];
    DWORD dwVerInfoSize;
    DWORD dwDummyHandle; // will always be set to zero
    LPSTR lpVersion;
    VS_FIXEDFILEINFO *pVersionInfo = NULL;
    UINT dwVersionInfoLen;
    LPVOID lpVi;

    hModule  = GetModuleHandle(DllName);

    if (hModule == NULL)
    {
        wsprintf(szSsmErrMsg, "file named shp_a3 is not find, please check!");
        return FALSE;
    }

    dwVerInfoSize = GetModuleFileName(hModule, cSzFilePath, sizeof(cSzFilePath) / sizeof(cSzFilePath[0]));

    if (dwVerInfoSize <= 0)
    {
        return FALSE;
    }

    //get file version
    dwVerInfoSize = GetFileVersionInfoSize(cSzFilePath, &dwDummyHandle);

    if (dwVerInfoSize <= 0)
    {
        return FALSE;
    }

    lpVersion = (LPSTR) malloc(dwVerInfoSize);

    if (!GetFileVersionInfo(cSzFilePath, 0, dwVerInfoSize, lpVersion))
    {
		free(lpVersion); //add by liyue for sc-5766 2011-1-18	
        return FALSE;
    }

    if (!VerQueryValue(lpVersion, "\\", &lpVi, &dwVersionInfoLen))
	{
		free(lpVersion); //add by liyue for sc-5766 2011-1-18		
        return FALSE;
	}

    pVersionInfo = (VS_FIXEDFILEINFO*)lpVi;

    pDLLVersion->ucMajor = (UCHAR)HIWORD(pVersionInfo->dwFileVersionMS);

    pDLLVersion->ucMinor = (UCHAR)LOWORD(pVersionInfo->dwFileVersionMS);

    pDLLVersion->usInternal = (USHORT)HIWORD(pVersionInfo->dwFileVersionLS);

    pDLLVersion->usBuild = (USHORT)LOWORD(pVersionInfo->dwFileVersionLS);

    pDLLVersion->ucRelease = 0x20;

    pDLLVersion->ucFeature = 0x20;

	free(lpVersion); //add by liyue for sc-5766 2011-1-18
    return TRUE;
}

#endif

//RETURN:
// -1: error occured
// 0: operation succeeds
int WINAPI SsmGetDllVersion(PSSM_VERSION pDLLVersion)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	//if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetDllVersion( %08x): ", pDLLVersion);	//masked by wangfeng for sc-4127, 2010.06.01
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetDllVersion(): ");	//added by wangfeng for sc-4127, 2010.06.01

#endif
    if (!SsmApiIsOpen()) return -1;

#ifdef OS_MSWIN
    if (!GetDllVersion("shp_a3.dll", pDLLVersion))
    {
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
     if (Cfg.bApiDbg) DVApiShowINT(-1);
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }

#endif
#ifdef OS_LINUX
    pDLLVersion->ucMajor = DRIVER_VERSION_MAJOR;
    pDLLVersion->ucMinor = DRIVER_VERSION_MINOR;
    pDLLVersion->usInternal = DRIVER_VERSION_REVISION;
    pDLLVersion->usBuild = DRIVER_VERSION_BUILD;
    pDLLVersion->ucRelease = 0x20;
    pDLLVersion->ucFeature = 0x20;
#endif
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
	//if(Cfg.bApiDbg)DVApiShowOK();	//masked by wangfeng for sc-4127, 2010.06.01
	//+++start+++	added by wangfeng for sc-4127, 2010.06.01
	wsprintf(szDbgApi0, "%d.%d.%d.%d ", pDLLVersion->ucMajor, pDLLVersion->ucMinor, pDLLVersion->usInternal, pDLLVersion->usBuild);
	strcat(szDbgApi, szDbgApi0);
	if(Cfg.bApiDbg)	DVApiShowOK();
	//+++ end +++	added by wangfeng for sc-4127, 2010.06.01
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    return 0;
}

//+++ end +++ added by lgj for 24DST Release, 2007.01.15

//+++start+++ added by lgj for CPU 100%, 2007.06.26
//RETURN:
// -1: error occured
// 0: No A Mode
// 1: A Mode
int WINAPI SsmGetInterEventType()
{
    int EventType;
#ifdef SHP_A3_TRACE
	
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetInterEventType(): ");
	
#endif
    if (!SsmApiIsOpen()) return -1;

    if (nEventInterfaceType == 0)
    {
        EventType = 0;
    }
    else if (nEventInterfaceType == 1)
    {
        EventType = 1;
    }
    else
    {
        EventType = -1;
    }
#ifdef SHP_A3_TRACE
	if (EventType == -1)
    {
        if (Cfg.bApiDbg) DVApiShowError();//added by liyun
    }
	else
	{
		if (Cfg.bApiDbg) DVApiShowOK();//added by liyun
	}
#endif
    return EventType;
}

//+++ end +++ added by lgj for CPU 100%, 2007.06.26

//++START++ added by sniffxu for SHN Card and update by zyq 2007.10.15
/***************************************************************************
 * 获得当前通话使用的Codec
 * ------------------------------------------------------------------------
 * General:
 *
 ***************************************************************************/
int WINAPI SsmIpGetSessionCodecType(int ch)
{
    int nCodecType = -1;
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	/* +++ start +++ add by jince problem: problem:Q5315-32 问题5 日志显示不正常*/
	memset(szDbgApi,0,sizeof(szDbgApi));
	/* +++ edn +++ */
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmIpGetSessionCodecType/SsmIpGetUsingCodecType(%d)", ch);

#endif

    if (SsmApiIsOpen() == FALSE)
        return nCodecType;

    if (!ValidateAppCh(ch))
        return nCodecType;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case SIP_CH:
    {
        nCodecType = SipIcGetUsingCodecType(pCh);
        break;
    }

    //+++START+++ added by wza for voip-group-h323 ,2006.07.23
    case H323_CH:
    {
        nCodecType = H323_GetUsingCoderType(pCh);
        break;
    }

    //+++ END +++ added by wza for voip-group-h323 ,2006.07.23

    default:
    {
        nCodecType = -1;
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Error: Operation not supported! ch=%d", pCh->nAppCh);
        break;
    }
    }
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) 
	{
	/* +++ start +++ modify by jince problem:Q5315-32 问题5 test上点SsmIpGetSessionCodecType按钮，
	提示"not in Talking!"，curch=0 */
		if (nCodecType == -1)
	/* +++ end +++ */
			DVApiShowError(ch);//added by liyun
		else
			DVApiShowOK(ch);//added by liyun
	}
#endif
    return nCodecType;
}
//++START++ added by netwolf for sc-4454 兼容5100以前的发布版本
/***************************************************************************
 * 获得当前通话使用的Codec
 * ------------------------------------------------------------------------
 * General:
 *
 ***************************************************************************/
int WINAPI SsmIpGetUsingCodecType(int ch)
{
	return SsmIpGetSessionCodecType(ch);
}
//++ END ++ added by netwolf for sc-4454 兼容5100以前的发布版本

/***************************************************************************
 * 动态改变被叫方的Codec
 * ------------------------------------------------------------------------
 * General:
 *
 ***************************************************************************/
//++start++ mask by zyq for only use in looptest 2007.10.17
/*
int WINAPI  SsmIpSetCalleeCodecType(int ch, int nType)
{
 int ret = -1;

 if(SsmApiIsOpen() == FALSE)
  return ret;
 if(!ValidateAppCh(ch))
  return ret;

 PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
 switch(pCh->nHwChType)
 {
 case SIP_CH:
  {
   ret = SipIcSetCodecType(pCh, nType);
   break;
  }

 default:
  {
   ret = -1;
   wErrorCode = C_ERROR_UNSUPPORTED_OP;
   wsprintf(szSsmErrMsg,"Error: Operation not supported! ch=%d",pCh->nAppCh);
   break;
  }
 }

 return ret;
}
*/
//++ end ++ mask by zyq for only use in looptest 2007.10.17

/***************************************************************************
 * 动态改变DTMF发送方式
 * ------------------------------------------------------------------------
 * General:
 *
 ***************************************************************************/
//++start++ mask by zyq for only use in looptest 2007.10.17
/*
int WINAPI SsmIpSetTxDtmfMode(int ch, LPSTR pszDtmf, int mode)
{
 if(SsmApiIsOpen() == FALSE)
  return -1;

 if(!ValidateAppCh(ch))
  return -1;

 PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
 int nLen = lstrlen(pszDtmf);
 if(nLen==0 || nLen>GetFreeTxDtmfBufSpace(pCh))
 {
  wErrorCode = C_ERROR_INVALID_PARAMETER;
  wsprintf(szSsmErrMsg,"Error length of DTMF string!");
  return -1;
 }

 switch(pCh->nHwChType)
 {
 case SIP_CH:
  if(!SipIcSendDtmfEx(pCh, pszDtmf, nLen, mode))
   return -1;
  break;

 default:
  wErrorCode = C_ERROR_INVALID_PARAMETER;
  wsprintf(szSsmErrMsg, "Error: Operation not supported!");
  break;
 }

 return 0;
}
*/
//++ end ++ mask by zyq for only use in looptest 2007.10.17


/***************************************************************************
 * Set Forward Uri for Channel
 * ------------------------------------------------------------------------
 * General:
 *
 ***************************************************************************/
int WINAPI  SsmIpSetForwardNum(int ch, LPCSTR pszForwardNum)
{
    int nResult = 0;
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmIpSetForwardNum(%d,%s): ", ch,pszForwardNum);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    nResult = (int)IPSetChForwardNum(pCh, pszForwardNum);

#ifdef SHP_A3_TRACE	
	if (nResult == -1)
    {
        if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
    }
	else
	{
		if (Cfg.bApiDbg) DVApiShowOK(ch);//added by liyun
	}
#endif
    return nResult;
}

////////////////////////////////////////////
int WINAPI SsmSipSetMsgFieldParameter(int nCh,int nMsgType,DWORD dwParam, LPCSTR h_Name,LPCSTR h_Value)
{
	int nResult;
	
#ifdef SHP_A3_TRACE
	
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) 
	{
		if (h_Name != NULL && h_Value != NULL)
			wsprintf(szDbgApi, "<API> SsmSipSetMsgFieldParameter(%d, %d,%d,%s,%s): ", nCh, nMsgType,dwParam,h_Name,h_Value);
		else
            wsprintf(szDbgApi, "<API> SsmSipSetMsgFieldParameter(%d, NULL): ", nCh);
	}
#endif
    if (!SsmApiIsOpen()) return -1;
	
    if (!ValidateAppCh(nCh)) return -1;
	
    PCH_INFO pCh = &Board[pAppCh[nCh].nBId].pCh[pAppCh[nCh].nBCh];
	
	nResult = IPSipSetMsgFieldParameter(pCh,nMsgType,dwParam,h_Name,h_Value);
	
#ifdef SHP_A3_TRACE	
	if (nResult == -1)
    {
        if (Cfg.bApiDbg) DVApiShowError(nCh);
    }
	else
	{
		if (Cfg.bApiDbg) DVApiShowOK(nCh);
	}
#endif
    return nResult;
}


////////////////////////////////////////////


/***************************************************************************
 * Make Transfer Call
 * ------------------------------------------------------------------------
 * General:
 *
 ***************************************************************************/
int WINAPI  SsmIpInitiateTransfer(int ch, LPCSTR pszTransferTo)
{
    int nResult = 0;
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmIpInitiateTransfer(%d, %s): ", ch, pszTransferTo);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

	int nLen = 0;

	if (pszTransferTo != NULL)
	{
		nLen = strlen(pszTransferTo);
		if ( nLen > 200 )
		{
			wsprintf(szSsmErrMsg, "Error: username Too long!");
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowError(ch);
#endif
        return -1;
		}
	}

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    nResult = (int)IPInitiateTransfer(pCh, pszTransferTo);
#ifdef SHP_A3_TRACE	
	if (nResult == -1)
    {
        if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
    }
	else
	{
		if (Cfg.bApiDbg) DVApiShowOK(ch);//added by liyun
	}
#endif
    return nResult;
}

//++ END ++ added by sniffxu for SHN Card and update by zyq 2007.10.15


//add by JKS for 万腾-得到号码类型 2007.12.10, 0
int WINAPI SsmSetNumType(int ch, int nNumClass, int nNumType)
{
    int nResult = -1;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetNumType(%d, %d, %d): ", ch, nNumClass, nNumType);

#endif
    //modified by yz for Dbgview output 2008.9.8
    if (!SsmApiIsOpen())
    {
        nResult = -1;
        goto FAILED_SEG;
    }

    if (!ValidateAppCh(ch))
    {
        nResult = -1;
        goto FAILED_SEG;
    }

    PCH_INFO pCh;

    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpGetCallerId(pCh, TRUE))
    {
        nResult = -1;
        goto FAILED_SEG;
    }

    switch (pCh->nHwChType)
    {
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen())
        {
            nResult = -1;
            goto FAILED_SEG;
        }

        nResult = ISDNSetNumType(USER_SIDE, ch, nNumClass, nNumType);

        break;
    case ISDN_NET_CH:

        if (!ISDNApiIsOpen())
        {
            nResult = -1;
            goto FAILED_SEG;
        }

        nResult = ISDNSetNumType(NET_SIDE, ch, nNumClass, nNumType);

        break;
    default:
        wsprintf(szSsmErrMsg, "operation not supported by specified channel!");
    }

    //modified by yz for Dbgview output 2008.9.8
FAILED_SEG:

    if (nResult == 0)
    {
        APIDEBUG_RETURN_OK
        return nResult;
    }

    APIDEBUG_APPEND_ERRMSG

    return nResult;
}

int WINAPI SsmGetNumType(int ch, int nNumClass, int* pNumType)
{
    int nResult = -1;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetNumType(%d, %d ): ", ch, nNumClass);

#endif
    //modified by yz for Dbgview output 2008.9.8
    if (!SsmApiIsOpen())
    {
        nResult = -1;
        goto FAILED_SEG;
    }

    if (!ValidateAppCh(ch))
    {
        nResult = -1;
        goto FAILED_SEG;
    }

    PCH_INFO pCh;

    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpGetCallerId(pCh, TRUE))
    {
        nResult = -1;
        goto FAILED_SEG;
    }

    switch (pCh->nHwChType)
    {
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen())
        {
            nResult = -1;
            goto FAILED_SEG;
        }

        nResult = ISDNGetNumType(USER_SIDE, ch, nNumClass, pNumType);

        break;
    case ISDN_NET_CH:

        if (!ISDNApiIsOpen())
        {
            nResult = -1;
            goto FAILED_SEG;
        }

        nResult = ISDNGetNumType(NET_SIDE, ch, nNumClass, pNumType);

        break;
    default:
        wsprintf(szSsmErrMsg, "operation not supported by specified channel!");
    }

    //modified by yz for Dbgview output 2008.9.8
FAILED_SEG:

    if (nResult == 0) //
    {
        APIDEBUG_RETURN_OK
        return nResult;
    }

    APIDEBUG_APPEND_ERRMSG

    return nResult;
}

//add by JKS for 万腾-得到号码类型 2007.12.10, 1


int WINAPI  SsmIpGetMessageField(int ch, int type, LPSTR szBuffer, int *pSize)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmIpGetMessageField(%d, %d, %08x, %d): ", ch, type, szBuffer, pSize);

#endif
    if (SsmApiIsOpen() == FALSE)
        return -1;

    if (!ValidateAppCh(ch))
        return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (SIP_CH != pCh->nHwChType)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Error: Operation not supported!");
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
#endif
        return -1;
    }

    switch (type)
    {
    case TYPE_MESSAGE_CONTACT://contact消息取得

        if (SipIcGetContactList(pCh, szBuffer, pSize) < 0)
		{
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
#endif
            return -1;
		}

        break;

	//+++start+++ added by dwf for DS-7229,2012.02.23
    case TYPE_MESSAGE_SDP://SDP消息取得
        if (SipIcGetSDPMessage(pCh, szBuffer, pSize) < 0)
		{
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowError(ch);
#endif
            return -1;
		}
        break;
	//+++ end +++ added by dwf for DS-7229,2012.02.23

    default:
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Error: Operation not supported!");
        break;
    }
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK(ch);//added by liyun
#endif
    return 0;
}

/* +++ start +++ add by jince problem:DS-13429 函数说明：获取指定invite消息中指定头域的内容 */
int WINAPI  SsmIpGetMessageFieldA(int ch, LPSTR szType, LPSTR szBuffer, int *pSize)
{
	int              result = 0;
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmIpGetMessageFieldA(%d, %s, %08x, %d): ", ch, szType, szBuffer, pSize);
	
#endif
    if (SsmApiIsOpen() == FALSE)
        return -1;
	
    if (!ValidateAppCh(ch))
        return -1;
	
    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	
    if (SIP_CH != pCh->nHwChType)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Error: Operation not supported!");
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError(ch);
#endif
        return -1;
    }
	
	/* +++ start +++ add by jince problem:OS-4474 */
	if (szType == NULL ||szType[0] == '\0' || szBuffer == NULL || pSize == NULL)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SsmIpGetMessageFieldA() Error: Para Error.");
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError(ch);
#endif
        return -1;
	}	
	/* +++ end +++ 2014.1.24 */
	
	if ( SipIcGetMessageToStrA(pCh,szType,szBuffer,pSize) == -1 )
	{
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError(ch);
#endif
		return -1;
	}
	
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK(ch);
#endif
    return 0;
}
/* +++ end +++ 2012.9.26 */

//add by JK for 强讯-计费 2007.12.10
int WINAPI SsmSetCharge(int ch, int ChargeFlag)
{
    int nResult;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetCharge(%d, %d ): ", ch, ChargeFlag);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpGetCallerId(pCh, TRUE)) return -1;

    switch (pCh->nHwChType)
    {
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen()) return -1;

        nResult = ISDNSetCharge(USER_SIDE, ch, ChargeFlag);

        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return -1;

        nResult = ISDNSetCharge(NET_SIDE, ch,  ChargeFlag);

        break;

        //default:
    }
	APIDEBUG_RETURN_INT(nResult);
    return nResult;
}

//add by JK for 强讯-计费 2007.12.10
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
//******************************************************************************
/*
函数功能：设置是否输出指定类型的日志,以及日志输出方式
参数说明:
		nLogType		日志类型，取值范围0~6
		nLogEnable		设置是否输出日志
		nLogCreateMode	日志创建方式，只有nEnableLog设置为输出log时本参数才有效。
返回值：
		0	执行成功
		-1	执行失败
*/
//******************************************************************************
int WINAPI SsmSetLogEnable(int nLogType,int nLogEnable,int nLogCreateMode)
{
	int nResult;
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetLogEnable(%d, %d ,%d ): ", nLogType, nLogEnable,nLogCreateMode);
#endif
	if(!SsmApiIsOpen()) return -1;

	switch(nLogType)
	{
		//+++START++masked by gaoliang for ISDN接续日志网络侧和用户测试都合并到用户侧中 2009/12/02
		/*
	case SHCTI_ISDN_NET_LOG:
		if(!ISDNApiIsOpen()) return -1;
		nResult=ISDNSetLogEnable( NET_SIDE, nLogEnable, nLogCreateMode);
		break;
		*/
		//+++END++masked by gaoliang for ISDN接续日志网络侧和用户测试都合并到用户侧中 2009/12/02
	case SHCTI_ISDN_USER_LOG:
		if(!ISDNApiIsOpen()) return -1;
		nResult=ISDNSetLogEnable(USER_SIDE,nLogEnable,nLogCreateMode);
		break;
	case SHCTI_API_LOG:
	case SHCTI_SS1_LOG:
	case SHCTI_SPY_SS7_LOG:
	case SHCTI_SPY_SS1_LOG:
	case SHCTI_SPY_ISDN_LOG:
	case SHCTI_SYSTEM_INFO_LOG:
	case SHCTI_DST_LOG:	//added by wangfeng for os-545, 2011.12.12
		nResult=SetLogEnable(nLogType,nLogEnable,nLogCreateMode);
	    break;
	//case SHCTI_SIP_LOG:
	default:
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "Error: SsmSetLogEnable(%d ,%d ,%d) parameter 1 is invalid!",nLogType,nLogEnable,nLogCreateMode);
		nResult=-1;
	    break;
	}
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg)
	{
		if (nResult == -1) DVApiShowError();
		else              DVApiShowOK();
	}
#endif
	return nResult;
}
//******************************************************************************
/*
函数功能：设置日志的创建周期，保存日志文件数，终止周期，及输出路径。
参数说明:
		nLogCreatPeriod		生成日志周期，单位小时，取值范围 >1
		nLogMaxKeep			生成日志文件数目大于本参数设置的值时，最先生成的多出的日志将自动被删除。
							取值范围>0,如果=-1则从不删除，无限制。
		nLogMaxPeriod		累计日志创建周期达到本参数设置的次数后，自动停止输出日志。
							取值范围>0，如果= -1则不断创建，无限制。
		pLogFilePath		日志存放路径,如果设置为NULL，则是应用程序所在的当前路径，如：D:\
返回值：
		0	执行成功
		-1	执行失败
*/
//******************************************************************************
int WINAPI SsmSetLogAttribute(int nLogCreatePeriod,int nLogMaxKeep,int nLogMaxPeriod,LPCSTR pLogFilePath)
{
	int nResult;
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();	
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmSetLogAttribute(%d, %d, %d, %s): ", nLogCreatePeriod,nLogMaxKeep,nLogMaxPeriod,pLogFilePath);
#endif
	if(!SsmApiIsOpen()) return -1;

	if(ISDNApiIsOpen()) 
	{
		//masked by gaoliang for ISDN接续日志网络侧和用户测试都合并到用户侧中 2009/12/02
		//nResult=ISDNSetLogAttribute( NET_SIDE, nLogCreatePeriod, nLogMaxKeep, nLogMaxPeriod, pLogFilePath);
		nResult=ISDNSetLogAttribute( USER_SIDE, nLogCreatePeriod, nLogMaxKeep, nLogMaxPeriod, pLogFilePath);
	}
	nResult=SetLogAttribute(nLogCreatePeriod,nLogMaxKeep,nLogMaxPeriod,pLogFilePath);
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg)
	{
		if (nResult == -1) DVApiShowError();
		else              DVApiShowOK();
	}

#endif
	return nResult;
}
//******************************************************************************
/*
函数功能:获取日志的创建周期，保存日志文件数，终止周期，及输出路径。
参数说明:
		nLogCreatPeriod		生成日志周期，单位小时，取值范围 >1
		nLogMaxKeep			生成日志文件数目大于本参数设置的值时，最先生成的多出的日志将自动被删除。
							取值范围>0,如果=-1则从不删除，无限制。
		nLogMaxPeriod		累计日志创建周期达到本参数设置的次数后，自动停止输出日志。
							取值范围>0，如果= -1则不断创建，无限制。
		pLogFilePath		日志存放路径,如果设置为NULL，则是应用程序所在的当前路径，如：D:\
返回值：
		0	执行成功
		-1	执行失败
*/
//******************************************************************************
int WINAPI SsmGetLogAttribute(PINT pLogCreatePeriod,PINT pLogMaxKeep,PINT pLogMaxPeriod,LPSTR pLogFilePath)
{
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetLogAttribute(0x%08lx, 0x%08lx, 0x%08lx, 0x%08lx): ", (unsigned long)pLogCreatePeriod, (unsigned long)pLogMaxKeep, (unsigned long)pLogMaxPeriod,(unsigned long)pLogFilePath);

#endif
    if (!SsmApiIsOpen()) return -1;

    GetLogAttribute(pLogCreatePeriod, pLogMaxKeep, pLogMaxPeriod, pLogFilePath);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
		DVApiShowOK();
    }

#endif
    return 0;
}
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

//+++start+++ added by xudong for sip truck,2013.03.19
int WINAPI SsmSipRegisterIgnoreBId(BOOL bOnlyAddAuth, LPCSTR szRegSrvAddr, LPCSTR szOutBoundAddr, LPCSTR szUserName, LPCSTR szAuthUserName, LPCSTR szPasswd, LPCSTR szRealm, int nExpires, BOOL bImsNet, int nIPId, int nPortId, int nSipTransportProtocol, int siptrunkIndex)
{
	int nResult;
	
	/* ++ start ++ add by jince problem:Q5315-32 问题11，调用的时候需判断一下板卡是否打开*/
	if(!SsmApiIsOpen()) return -1;
	/* ++ end ++*/
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSipRegisterIgnoreBId(%d, %08x, %08x, %08x, %08x, %08x, %08x, %d, %d,%d,%d): ",bOnlyAddAuth,szRegSrvAddr, szOutBoundAddr,szUserName, szAuthUserName, szPasswd, szRealm, nExpires, bImsNet,nIPId,nSipTransportProtocol, siptrunkIndex);
	
#endif
	//需要检查参数的有效性 如要求：nExpires >=0
	
	
	if (szRegSrvAddr[0] == '\0' || szUserName[0] == '\0')
	{
		wsprintf(szSsmErrMsg,"SsmSipRegisterIgnoreBId : ServerAddress and Username can't be NULL!\n");
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError();
#endif
		return -1;
	}

	if (bImsNet)
	{
		if (szOutBoundAddr[0] == '\0')
		{
			
			wsprintf(szSsmErrMsg,"SsmSipRegisterIgnoreBId : szOutBoundAddr can't be NULL under IMS Network!\n");
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowError();
#endif
			return -1;
		}
		char szTemp[MAX_SIPIP_ADDR_LENGTH]={0};
		char szIPAdd[MAX_SIPIP_ADDR_LENGTH]={0};
		char szPort[16]={0};
		int i = 0;
		char* pSafe=NULL;
		strcpy(szTemp, szOutBoundAddr);
		
		char *token=strtok_r(szTemp,":",&pSafe);
		while(token!=NULL)
		{
			if (i++ == 0)
			{//IP
				memcpy(szIPAdd, token, sizeof(szIPAdd));
			}
			else
			{//port
				memcpy(szPort, token, sizeof(szPort));
			}
			token=strtok_r(NULL,":",&pSafe);
		}
		if (i > 2)
		{
			wsprintf(szSsmErrMsg,"SsmSipRegisterIgnoreBId : szOutBoundAddr DNS error1\n");
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowError();
#endif
		}
	
		memset(szTemp, 0, sizeof(szTemp));
		if (!CheckIPForm(szIPAdd))
		{
			if (SipGetIPbyDomainName(szIPAdd, szTemp) == -1)
			{
				wsprintf(szSsmErrMsg,"SsmSipRegisterIgnoreBId : szOutBoundAddr %s DNS error2\n", szIPAdd);
	#ifdef SHP_A3_TRACE
				if (Cfg.bApiDbg) DVApiShowError();
	#endif
				return -1;
			}
		} 
		else
		{
			strcpy(szTemp, szIPAdd);
		}

		memset(szIPAdd, 0, sizeof(szIPAdd));
		if (szPort[0] != '\0')
		{
			snprintf(szIPAdd, sizeof(szIPAdd), "%s:%s", szTemp, szPort);
		}
		else
		{
			snprintf(szIPAdd, sizeof(szIPAdd), "%s", szTemp);
		}
		szOutBoundAddr = szIPAdd;
	}
	//printf("%s\n", szOutBoundAddr);
	nResult = SipIcRegisterIgnoreBId(bOnlyAddAuth, szRegSrvAddr, szOutBoundAddr, szUserName, szAuthUserName, szPasswd, szRealm, nExpires, bImsNet, nIPId, nPortId, nSipTransportProtocol, siptrunkIndex);
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK();	
#endif
	
	return nResult;
}
//+++ end +++ added by xudong for sip truck,2013.03.19

int WINAPI SsmSipSendAbrogateRegIgnoreBId(BOOL bOnlyAddAuth, LPCSTR szRegSrvAddr, LPCSTR szOutBoundAddr, LPCSTR szUserName, LPCSTR szCallID, LPCSTR szFromTag, LPCSTR szAuthUserName, LPCSTR szPasswd, LPCSTR szRealm, int nExpires, BOOL bImsNet, int nIPId, int nSipTransportProtocol, int siptrunkIndex)
{
	int nResult;
	
	/* ++ start ++ add by jince problem:Q5315-32 问题11，调用的时候需判断一下板卡是否打开*/
	if(!SsmApiIsOpen()) return -1;
	/* ++ end ++*/
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSipSendAbrogateRegIgnoreBId(%d, %08x, %08x, %08x, %08x, %08x, %08x, %d, %d,%d,%d): ",bOnlyAddAuth,szRegSrvAddr, szOutBoundAddr,szUserName, szAuthUserName, szPasswd, szRealm, nExpires, bImsNet,nIPId,siptrunkIndex);
	
#endif
	//需要检查参数的有效性 如要求：nExpires >=0
	
	
	if (szRegSrvAddr[0] == '\0' || szUserName[0] == '\0')
	{
		wsprintf(szSsmErrMsg,"SsmSipSendAbrogateRegIgnoreBId : ServerAddress and Username can't be NULL!\n");
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError();
#endif
		return -1;
	}

	if (bImsNet)
	{
		if (szOutBoundAddr[0] == '\0' || szAuthUserName[0] == '\0')
		{
			
			wsprintf(szSsmErrMsg,"SsmSipSendAbrogateRegIgnoreBId : szOutBoundAddr and szAuthUserName can't be NULL under IMS Network!\n");
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowError();
#endif
			return -1;
		}
	}
	
	nResult = SipIcSendAbrogateRegIgnoreBId(bOnlyAddAuth, szRegSrvAddr, szOutBoundAddr, szUserName, szCallID, szFromTag, szAuthUserName, szPasswd, szRealm, nExpires, bImsNet, nIPId, nSipTransportProtocol, siptrunkIndex);
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK();	
#endif
	
	return nResult;
}

//++START++	added by wza for 240B Card 2007.12.24
int WINAPI SsmSipBoardRegister(int nBId, LPCSTR szRegSrvAddr, LPCSTR szUserName, LPCSTR szPasswd, LPCSTR szRealm, int nExpires)
{
	int nResult;

	/* ++ start ++ add by jince problem:Q5315-32 问题11，调用的时候需判断一下板卡是否打开*/
	if(!SsmApiIsOpen()) return -1;
	/* ++ end ++*/
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSipBoardRegister(%d, %08x, %08x, %08x, %08x, %d): ", nBId, szRegSrvAddr, szUserName, szPasswd, szRealm, nExpires);

#endif
	//需要检查参数的有效性 如要求：nExpires >=0

	if (nBId < 0 || nBId >= Cfg.nTotalBoards)
	{
		wsprintf(szSsmErrMsg,"Board Id [%d] is not a Valid ID !!\n", nBId);
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError();
#endif
		return -1;
	}

	if (Board[nBId].pCh->nHwChType != SIP_CH)
	{
		wsprintf(szSsmErrMsg,"Board[%d] is not a SIP Board!!\n",nBId);
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError();
#endif
		return -1;
	}

	if (szRegSrvAddr[0] == '\0' || szUserName[0] == '\0')
	{
		wsprintf(szSsmErrMsg,"SsmSipBoardRegister : ServerAddress and Username can't be NULL!\n");
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError();
#endif
		return -1;
	}


	nResult = SipIcBoardRegister(nBId, szRegSrvAddr, szUserName, szPasswd, szRealm, nExpires);
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK();	
#endif

	return nResult;
}

int WINAPI SsmSipSetRegisterInfo(int nCh,LPCSTR szRegSrvAddr,int nRegId)
{
#ifdef SHP_A3_TRACE
	
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSipSetRegisterInfo(ch=%d, %08x, %d): ", nCh,szRegSrvAddr,nRegId);
	
#endif
	PCH_INFO pCh;
	
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(nCh)) return -1;
	pCh = &Board[pAppCh[nCh].nBId].pCh[pAppCh[nCh].nBCh];
	memset(pCh->szRegSrvAddr,0,sizeof(pCh->szRegSrvAddr));
	pCh->nRegId = nRegId;
	strcpy(pCh->szRegSrvAddr,szRegSrvAddr);
	return 0;
}

int WINAPI SsmSipSetInviteInfo(int nCh,LPCSTR szSipName,LPCSTR szSipValue)
{
#ifdef SHP_A3_TRACE
	
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSipSetInviteInfo(ch=%d, %08x, %08x): ", nCh,szSipName,szSipValue);
	
#endif
	PCH_INFO pCh;
	
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(nCh)) return -1;
	pCh = &Board[pAppCh[nCh].nBId].pCh[pAppCh[nCh].nBCh];
	pCh->pSipName = strdup(szSipName);
	pCh->pSipValue = strdup(szSipValue);
	if (pCh->pSipName == NULL)
	{
		wsprintf(szSsmErrMsg,"SsmSipSetInviteInfo : malloc failed,pCh->pSipName is NULL!\n");
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError();
#endif
		return -1;
	}
	if (pCh->pSipValue == NULL)
	{
		wsprintf(szSsmErrMsg,"SsmSipSetInviteInfo : malloc failed,pCh->pSipValue is NULL!\n");
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError();
#endif
		free(pCh->pSipName);
		return -1;
	}
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK();
#endif	
	return 0;
}

int WINAPI SsmSipMultiChRegister(int nChFrom, int nChTo,LPCSTR szRegSrvAddr, LPCSTR szUserName, LPCSTR szPasswd, LPCSTR szRealm, int nExpires)
{
#ifdef SHP_A3_TRACE
	
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSipMultiChRegister(ch1=%d,ch2=%d, %08x, %08x, %08x, %08x, %d): ", nChFrom,nChTo,szRegSrvAddr,szUserName,szPasswd,szRealm,nExpires);
	
#endif
	int nChBegin = nChFrom , nChEnd = nChTo;
	PCH_INFO pCh;
	
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(nChFrom)) return -1;
	if(!ValidateAppCh(nChTo)) return -1;
	if(nChFrom > nChTo)
	{
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError();
#endif
		return -1;
	}
	

	
	if (szRegSrvAddr[0] == '\0' || szUserName[0] == '\0')
	{
		wsprintf(szSsmErrMsg,"SsmSipChRegister : ServerAddress and Username can't be NULL!\n");
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError();
#endif
		return -1;
	}

	/*** +++start+++ modify by jince problem: MN-394,下面的SipIcMultiChRegister函数会注册包括nChEnd的通道这里也需要检查一下***/
	for(nChBegin; nChBegin <= nChEnd; nChBegin++)
	/** end **/
	{
		pCh = &Board[pAppCh[nChBegin].nBId].pCh[pAppCh[nChBegin].nBCh];
		if (pCh->nHwChType != SIP_CH)
		{
			/* +++ start modify by jince problem:MN-394  这里应该显示该通道不是sip通道++++*/
			wsprintf(szSsmErrMsg,"Channel[%d] is not a SIP Channel!!\n",nChBegin);
			/* +++ end +++*/
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowError();
#endif
			return -1;
		}	
	}
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK();
#endif
	return SipIcMultiChRegister(nChFrom, nChTo,szRegSrvAddr, szUserName, szPasswd, szRealm, nExpires);

}

int WINAPI SsmSipChRegister(int nCh, LPCSTR szRegSrvAddr, LPCSTR szUserName, LPCSTR szPasswd, LPCSTR szRealm, int nExpires)
{
	int nResult;
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSipChRegister(%d, %08x, %08x, %08x, %08x, %d): ", nCh, szRegSrvAddr, szUserName, szPasswd, szRealm, nExpires);

#endif
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(nCh)) return -1;
	PCH_INFO pCh = &Board[pAppCh[nCh].nBId].pCh[pAppCh[nCh].nBCh];
	
	if (szRegSrvAddr[0] == '\0' || szUserName[0] == '\0')
	{
		wsprintf(szSsmErrMsg,"SsmSipChRegister : ServerAddress and Username can't be NULL!\n");
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError();
#endif
		return -1;
	}

	if (pCh->nHwChType != SIP_CH)
	{
		wsprintf(szSsmErrMsg,"Channel[%d] is not a SIP Channel!!\n",nCh);
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError();
#endif
		return -1;
	}	
	nResult = SipIcChRegister(nCh, szRegSrvAddr, szUserName, szPasswd, szRealm, nExpires);
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK();
#endif
	return nResult;
}

int WINAPI SsmSipSubScribe(int nCh, LPCSTR lpPhoNum)
{
	if(SsmApiIsOpen() == FALSE) 
		return -1;
	
	if(!ValidateAppCh(nCh)) 
		return -1;
	
	PCH_INFO pCh = &Board[pAppCh[nCh].nBId].pCh[pAppCh[nCh].nBCh];
	return SipIcSubScribe(pCh,lpPhoNum);
}

//++ END ++	added by wza for 240B Card 2007.12.24

int WINAPI SsmIpUpdateSystem(LPCSTR fileName)
{
	return SHNUpdateSystem(fileName);
}



/*add by qiweiguang sc-2325*/
int WINAPI	SsmSipGetReferStatus(int ch)
{
	APIDEBUG_PROLOG();
	int nResult;
#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmSipGetReferStatus(%d): ",ch);
#endif
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch)) return -1;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	
	nResult = GetReferState(pCh);
#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) 
	{
		if (nResult == -1)
		{
			DVApiShowError(ch);
		} 
		else
		{
			DVApiShowOK(ch);
		}
	}
#endif
	return nResult;

}
/*add end*/

int WINAPI SsmSetIpFlag(int ch,int Type,LPCSTR pszBuffer)
{
	int nReturn = 0;
	APIDEBUG_PROLOG();
#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmSetIpFlag(%d,%d, %s): ",ch,Type,pszBuffer);
#endif
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch)) return -1;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	if(pCh->nHwChType != SIP_CH)
	{
		wErrorCode = C_ERROR_UNSUPPORTED_OP;
		wsprintf(szSsmErrMsg,"Operation not supported!(chType=%d)",pCh->nHwChType);
		return -1;
	}
	if(pszBuffer[0] == '\0')
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg,"The String is NULL! ");
		return -1;
	}
	switch(Type)
	{
	case TYPE_SET_IP_IPADDR:
		if(!TransportISIpV4(pszBuffer) || strcmp(pszBuffer,"0.0.0.0")==0)
		{
			wErrorCode = C_ERROR_INVALID_PARAMETER;
			wsprintf(szSsmErrMsg,"The String is not a IP address \"szBuffer=%s\"",pszBuffer);
	#ifdef SHP_A3_TRACE 
			if(Cfg.bApiDbg) DVApiShowError(ch);
	#endif
			return -1;
		}
		nReturn = SipIcSetIpAddr(pCh, pszBuffer);
		break;
	default:
		wErrorCode = C_ERROR_UNSUPPORTED_OP;
		wsprintf(szSsmErrMsg,"Operation not supported!\n");

		break;
	}
	if(nReturn == -1)
	{
#ifdef SHP_A3_TRACE 
		if(Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
#endif
		return -1;
	}
#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
#endif
	return nReturn;
}
//+++START+++ added by netwolf for SC-3015
int	WINAPI	SsmSipGetBoardRegStatus(int nBId,LPSTR pszRegFailInfo)
{
	int nResult = 0;
#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmSipGetBoardRegStatus(%d,%s): ",nBId,pszRegFailInfo);
#endif
	nResult = SipIcGetBoardRegStatus(nBId,pszRegFailInfo);
#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) 
	{
		if (nResult == -1)
		{
			DVApiShowError();
		} 
		else
		{
			DVApiShowOK();
		}
	}
#endif
	return nResult;
}

int WINAPI SsmSipSetDscpCtrl(PVOID pDscpCtrl)
{
	int nResult = 0;
#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmSipSetDscpCtrl(%x): ", pDscpCtrl);
#endif
	nResult = SipIcSetDscpCtrl(pDscpCtrl);
#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) 
	{
		if (nResult == -1)
		{
			DVApiShowError();
		} 
		else
		{
			DVApiShowOK();
		}
	}
#endif
	return nResult;
}

int	WINAPI	SsmSipGetChRegStatus(int nChId,LPSTR pszRegFailInfo)
{
	int nResult = 0;
#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmSipGetChRegStatus(%d,%08x): ",nChId,pszRegFailInfo);
#endif
	
	nResult = SipIcGetChRegStatus(nChId,pszRegFailInfo);
	
#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) 
	{
		if (nResult == -1)
		{
			DVApiShowError();
		} 
		else
		{
			DVApiShowOK();
		}
	}
#endif
	return nResult;
}
//+++ END +++ added by netwolf for SC-3015
//add by JK for for sc-3041, obtain user-user information, 3-6-09
int WINAPI SsmGetUserInfo(int ch, PUCHAR pUUI)
{
	int nResult;

#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmGetUserInfo(%d, 0x%08lx): ", ch, (unsigned long)pUUI);
#endif

	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch)) return -1;
	
	if (pUUI==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pUUI is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
	
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	
	if(!QueryOpGetCallerId(pCh,TRUE)) return -1;

	switch(pCh->nHwChType)
	{
	case ISDN_USER_CH:
		if(!ISDNApiIsOpen()) return -1;
		nResult = ISDNGetUserInfo(USER_SIDE, ch, pUUI);
		break;
	case ISDN_NET_CH:
		if(!ISDNApiIsOpen()) return -1;
		nResult = ISDNGetUserInfo(NET_SIDE, ch, pUUI);
		break;
	default:
		nResult = (int) FetchCallerId(pCh, (char *)pUUI);
	}

#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) DVApiShowINT(ch, nResult);
#endif
	
	return nResult;
}


int  WINAPI SpyGetConId(int nCic,char *pcCid)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SpyGetConId(%d): ", nCic);
#endif
	if(!SsmApiIsOpen()) return -1;
	if(!Spy_ValidateCic(nCic))return -1;

	if (pcCid==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pcCid is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
	
	int nResult = Spy_GetConId(nCic,pcCid);

#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) 
	{
		if(nResult > 0)
			wsprintf(szDbgApi0,"return=%d:  received phone-number=%s",nResult,pcCid);
		else
			wsprintf(szDbgApi0,"return=%d", nResult);
		strcat(szDbgApi, szDbgApi0);
		OutputDbgviewMsg(szDbgApi);
	}
#endif
	return nResult;
}

/************************************************************************/
/*
函数名：SsmLockMediaCh
函数功能：锁定一个媒体通道.
函数入参：ch:通道号
函数出参：无
函数返回值：-1：函数调用失败
注意：
备注：qiweiguang 20091208创建
                                                                     */
/************************************************************************/

int WINAPI SsmLockMediaCh(int ch)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmLockMediaCh(%d): ", ch);
#endif
	int nResult = -1;
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch)) return -1;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	switch(pCh->nHwChType)
	{
	case MEDIA_CH:
		nResult = LockMediaCh(pCh);
		break;
	default:
		wErrorCode = C_ERROR_UNSUPPORTED_OP;
		nResult = -1;		
        wsprintf(szSsmErrMsg,"Channel[%d] is not a media Channel!![type=%d]\n",ch,pCh->nHwChType);
		break;
	}
	
#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) 
	{
		if(!nResult)
		{
			DVApiShowOK(ch);
		}
		else
		{
			wErrorCode = C_ERROR_OP_FAILURE;
			wsprintf(szSsmErrMsg,"Channel[%d] SsmLockMediaCh Failure\n",ch);
			DVApiShowError(ch);
		}
	}
#endif
			
	return nResult;
}



int WINAPI SsmGetMediaChParam(int ch, struct MediaParam *mParam)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmGetMediaChParam(%d): ", ch);
#endif
	int nResult = 0;	
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch)) return -1;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	
	switch(pCh->nHwChType)
	{
	case MEDIA_CH:
		nResult = GetMediaChParam(ch,mParam);
		break;
	default:
		wErrorCode = C_ERROR_UNSUPPORTED_OP;
		nResult = -1;
        wsprintf(szSsmErrMsg,"Channel[%d] is not a media Channel!![type=%d]\n",ch,pCh->nHwChType);
		break;
	}
	
#ifdef SHP_A3_TRACE 
		if(Cfg.bApiDbg) 
		{
			if(!nResult) 
			{
				DVApiShowOK(ch);
			}
			else 
			{
				wErrorCode = C_ERROR_OP_FAILURE;
				wsprintf(szSsmErrMsg,"Channel[%d] SsmGetMediaChParam Failure\n",ch);
				DVApiShowError(ch);
			}
		}
#endif		
		return nResult;
}


int WINAPI SsmOpenMediaCh(int ch, struct MediaParam *mParam)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmOpenMediaCh(%d): ", ch);
#endif
	int nResult = 0;
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch)) return -1;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
		
	switch(pCh->nHwChType)
	{
	case MEDIA_CH:
		nResult = OpenMediaCh(pCh, mParam);
		break;
	default:
		wErrorCode = C_ERROR_UNSUPPORTED_OP;
		nResult = -1;
        wsprintf(szSsmErrMsg,"Channel[%d] is not a media Channel!![type=%d]\n",ch,pCh->nHwChType);
		break;
	}

#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) 
	{
		if(!nResult)
		{
			DVApiShowOK(ch);
		}
		else    
		{
			wErrorCode = C_ERROR_OP_FAILURE;
			wsprintf(szSsmErrMsg,"Channel[%d] SsmOpenMediaCh Failure\n",ch);
			DVApiShowError(ch);
		}
	}
#endif
	return nResult;
}



int WINAPI SsmCloseMediaCh(int ch)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmCloseMediaCh(%d): ", ch);
#endif
	int nResult = 0;
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch)) return -1;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	
	switch(pCh->nHwChType)
	{
	case MEDIA_CH:
		nResult = CloseMediaCh(pCh);
		break;
	default:
		wErrorCode = C_ERROR_UNSUPPORTED_OP;
		nResult = -1;
        wsprintf(szSsmErrMsg,"Channel[%d] is not a media Channel!![type=%d]\n",ch,pCh->nHwChType);
		break;
	}
	
#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) 
	{
		if(!nResult)
		{
			DVApiShowOK(ch);
		}
		else  
		{
			wErrorCode = C_ERROR_OP_FAILURE;
			wsprintf(szSsmErrMsg,"Channel[%d] SsmCloseMediaCh Failure\n",ch);
			DVApiShowError(ch);
		}
	}
#endif			
	return nResult;
}

int	WINAPI SsmUnlockMediaCh(int ch)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmUnlockMediaCh(%d): ", ch);
#endif
	int nResult = 0;
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch)) return -1;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	switch(pCh->nHwChType)
	{
	case MEDIA_CH:
		nResult = ReleaseMediaCh(pCh);;
		break;
	default:
		wErrorCode = C_ERROR_UNSUPPORTED_OP;
		nResult = -1;
        wsprintf(szSsmErrMsg,"Channel[%d] is not a media Channel!![type=%d]\n",ch,pCh->nHwChType);
		break;
	}


#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) 
	{
		if(!nResult)			
		{
			DVApiShowOK(ch);
		}
		else 
		{
			wErrorCode = C_ERROR_OP_FAILURE;
			wsprintf(szSsmErrMsg,"Channel[%d] SsmUnlockMediaCh Failure\n",ch);
			DVApiShowError(ch);
		}
	}
#endif
	return nResult;
}

int	WINAPI SsmUpdateMediaCh (int ch, struct MediaParam *mParam)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmUpdateMediaCh(%d): ", ch);
#endif
	int nResult = 0;
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch)) return -1;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	switch(pCh->nHwChType)
	{
	case MEDIA_CH:
		
		{
			nResult = UpdateMediaCh(pCh, mParam);
			if(0 != nResult)
			{
				wErrorCode = C_ERROR_OP_FAILURE;
				wsprintf(szSsmErrMsg,"Channel[%d] SsmUpdateMediaCh Failure\n",ch);

			}
		}
		break;
	default:
		wErrorCode = C_ERROR_UNSUPPORTED_OP;
		nResult = -1;
		
        wsprintf(szSsmErrMsg,"Channel[%d] is not a media Channel!![type=%d]\n",ch,pCh->nHwChType);
		break;
	}

#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) 
	{
		if(!nResult) DVApiShowOK(ch);
		else        DVApiShowError(ch);
	}
#endif
	return nResult;
}


int WINAPI SsmIPGetStunPublicIP(int nBid,WORD nLocalPort,int nStunServerPort,LPSTR pstrStunServer,StunAddress4 *stunServerAdd,int flag)
{
	int nReturn = 0;
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmIPGetStunPublicIP(%d,%d,%d,%s,0x%x,%d): ",
		nBid,nLocalPort,nStunServerPort,pstrStunServer,stunServerAdd,flag);
#endif
	if ((Board[nBid].pCh->nHwChType != SIP_CH) &&  (Board[nBid].pCh->nHwChType != MEDIA_CH))
	{
		wsprintf(szSsmErrMsg,"Board[%d] is not a SIP or MEDIA Board!!\n",nBid);
		nReturn = -1;
	}
	else
	{
		nReturn = SipIcGetStunPublicIP(nBid,nLocalPort, nStunServerPort, pstrStunServer,stunServerAdd,flag);
	}
#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) 
	{
		if(nReturn > -1)
		{
			DVApiShowINT(nReturn);
		}
		else
		{
			wErrorCode = C_ERROR_OP_FAILURE;
			wsprintf(szSsmErrMsg,"SsmIPGetStunPublicIP Failure\n");
			DVApiShowError();
		}
	/*	if(!nReturn)
		{
			DVApiShowOK(0);
		}
		else   
		{
			wErrorCode = C_ERROR_OP_FAILURE;
			wsprintf(szSsmErrMsg,"SsmIPGetStunPublicIP Failure\n");
			DVApiShowError(0);
		}*/
	}
#endif
	return nReturn;
}

//add for pcm channel line state
int WINAPI SsmGetPcm32LineState(int ch)
{
    int nResult;
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetPcm32LineState(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    nResult = pCh->wPcm32LineSuatus;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg )
    {
        wsprintf(szDbgApi0, "return=(%d)", nResult);
        strcat(szDbgApi, szDbgApi0);
        OutputDbgviewMsg(ch, szDbgApi); 
    }

#endif
    return nResult;
}

extern int GetTupParameter(PCH_INFO pCh, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,
                     PUCHAR pucContent, WORD wNumberOfBytesToWrite, LPWORD lpNumberOfBytesWritten);

int WINAPI SsmGetTupParameter(int nBCh, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,
                               PUCHAR pucContent, WORD wNumberOfBytesToWrite, LPWORD lpNumberOfBytesWritten)
{
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmGetTupParameter(): ");
    }

#endif

    if (!ValidateAppCh(nBCh))
    {
        return -1;
    }

    PCH_INFO pCh = &Board[pAppCh[nBCh].nBId].pCh[pAppCh[nBCh].nBCh];

    if (pCh->nHwChType != TUP_CH)
    {
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg,"Not Tup Channel\n");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg) DVApiShowError(nBCh);//add param "nBCh" //added by yz for write api to log, 2008.10.21
#endif
        return -1;
    }

	if (-1==GetTupParameter(pCh, ucMsgTypeCode, ucParamTypeCode, pucContent, wNumberOfBytesToWrite, lpNumberOfBytesWritten))
    {
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg) DVApiShowError(nBCh);//add param "nBCh" //added by yz for write api to log, 2008.10.21
#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(nBCh);//add param "nBCh" //added by xxh for write api to log, 2006.10.21
#endif
    return 0;
}

//+++start+++ added by dwf for DS-5187 ,2011.12.12	
// Function name : SsmIpGetBoardMacAddress
// Description   : Get the IP Board mac address
// Return type   : int WINAPI , if -1 failed. 6 sucess, mac address length
// Argument      : int nBId
// Argument      : PUCHAR pucMacAddrBuff
int WINAPI SsmIpGetBoardMacAddress(int nBId,PUCHAR pucMacAddrBuff)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmIpGetBoardMacAddress(%d): ", nBId);

#endif

	if (NULL == pucMacAddrBuff)
	{
		wsprintf(szSsmErrMsg,"parameter pMacAddrBuff in <API> SsmIpGetBoardMacAddress can't be null!\n");
		return -1;
	}

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateBoardId(nBId, FALSE))
	{
		memset(pucMacAddrBuff,0,6);
		return -1;
	}
    if (!QueryIsPciBoard(nBId) && !QueryIsUsbBoard(nBId))
	{
		memset(pucMacAddrBuff,0,6);

		wErrorCode = C_ERROR_UNSUPPORTED_OP;
		wsprintf(szSsmErrMsg, "Query Is Not Pci and Usb Board! \"BoardId=%d\"", nBId);
#ifdef SHP_A3_TRACE 
		APIDEBUG_PROLOG();
		*DbgApiCh = -1;
		APIDEBUG_APPEND_ERRMSG
#endif
		return -1;
	}

	if(Cfg.nBoardModel[nBId] != SSM_SHN_2ND_GENERATION)
	{
		wsprintf(szSsmErrMsg,"Board[%d] is not the second generation IP board!\n",nBId);
		memset(pucMacAddrBuff,0,6);
		return -1;
	}

	//call the Sip layer for getting the mac address
	int nRetLength = SipIcIpGetBoardMacAddr(nBId, pucMacAddrBuff);  
	return nRetLength;

}
//+++ end +++ added by dwf for DS-5187 ,2011.12.12

//add by pgy for SC-5530
int WINAPI SsmGetIsdnParameter(int nBCh, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,UCHAR ucParamIndex,
                               PUCHAR pucContent, WORD wNumberOfBytesToWrite, LPWORD lpNumberOfBytesWritten)
{
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmGetIsdnParameter(%d,%d,%d,%d,0x%x,%d,0x%x): ",nBCh,ucMsgTypeCode,ucParamTypeCode,ucParamIndex,pucContent,wNumberOfBytesToWrite,lpNumberOfBytesWritten);
    }

#endif

    if (!ValidateAppCh(nBCh))
    {
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg) DVApiShowError(nBCh);//add param "nBCh" //added by yz for write api to log, 2008.10.21
#endif
        return -1;
    }

    PCH_INFO pCh = &Board[pAppCh[nBCh].nBId].pCh[pAppCh[nBCh].nBCh];


    if (pCh->nHwChType != ISDN_USER_CH && pCh->nHwChType != ISDN_NET_CH)
    {
#ifdef SHP_A3_TRACE
		wErrorCode = C_ERROR_UNSUPPORTED_OP;
		wsprintf(szSsmErrMsg,"channel is not isdn channel!\n");
        if (Cfg.bApiDbg) DVApiShowError(nBCh);//add param "nBCh" //added by yz for write api to log, 2008.10.21
#endif
        return -1;
    }

	if (pucContent==NULL||lpNumberOfBytesWritten==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pucContent or lpNumberOfBytesWritten is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError(nBCh);
        }
#endif
		return -1;
	}
	if (-1==GetIsdnParameter(pCh, ucMsgTypeCode, ucParamTypeCode,ucParamIndex, pucContent, wNumberOfBytesToWrite, lpNumberOfBytesWritten))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(nBCh);//add param "nBCh" //added by yz for write api to log, 2008.10.21

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(nBCh);//add param "nBCh" //added by xxh for write api to log, 2006.10.21

#endif
    return 0;
}

int WINAPI SsmGetIsdnRmtChNo(int nBCh)
{
	int nRmtAppch = 0;

#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmGetIsdnRmtChNo(%d): ",nBCh);
    }
#endif

    if (!ValidateAppCh(nBCh))
    {
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg) DVApiShowError(nBCh);//add param "nBCh" //added by yz for write api to log, 2008.10.21
#endif
        return -1;
    }

    PCH_INFO pCh = &Board[pAppCh[nBCh].nBId].pCh[pAppCh[nBCh].nBCh];


    if (pCh->nHwChType != ISDN_USER_CH && pCh->nHwChType != ISDN_NET_CH)
    {
#ifdef SHP_A3_TRACE
		wErrorCode = C_ERROR_UNSUPPORTED_OP;
		wsprintf(szSsmErrMsg,"channel is not isdn channel!\n");
        if (Cfg.bApiDbg) DVApiShowError(nBCh);//add param "nBCh" //added by yz for write api to log, 2008.10.21
#endif
        return -1;
    }
	
	nRmtAppch = GetISDNRmtAppCh(pCh);
	if (nRmtAppch == -1)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(nBCh);//add param "nBCh" //added by yz for write api to log, 2008.10.21

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(nBCh);//add param "nBCh" //added by xxh for write api to log, 2006.10.21

#endif

    return nRmtAppch;
}

int WINAPI SsmSetUserInfo(int ch, PUCHAR pUUI,WORD wLen)
{
	int nResult;

#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmSetUserInfo(%d, 0x%08lx,%d): ", ch, pUUI,wLen);
#endif

	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch)) return -1;
	
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

	switch(pCh->nHwChType)
	{
	case ISDN_USER_CH:
		if(!ISDNApiIsOpen()) return -1;
		nResult = ISDNSetUserInfo(USER_SIDE, ch, pUUI,wLen);
		break;
	case ISDN_NET_CH:
		if(!ISDNApiIsOpen()) return -1;
		nResult = ISDNSetUserInfo(NET_SIDE, ch, pUUI,wLen);
		break;
	default:
		nResult=-1;
		break;
	}

#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) DVApiShowINT(ch, nResult);
#endif
	
	return nResult;
}

//add by pgy for OS-581
int WINAPI SsmSetIsdnParameter(int nBCh, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,
                               PUCHAR pucContent, WORD wNumberOfBytesToWrite)
{
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmSetIsdnParameter(%d,%d,%d,0x%x,%d): ",nBCh,ucMsgTypeCode,ucParamTypeCode,pucContent,wNumberOfBytesToWrite);
    }

#endif

    if (!ValidateAppCh(nBCh))
    {
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg) DVApiShowError(nBCh);//add param "nBCh" //added by yz for write api to log, 2008.10.21
#endif
        return -1;
    }

    PCH_INFO pCh = &Board[pAppCh[nBCh].nBId].pCh[pAppCh[nBCh].nBCh];

    if (pCh->nHwChType != ISDN_USER_CH && pCh->nHwChType != ISDN_NET_CH)
    {
#ifdef SHP_A3_TRACE
		wErrorCode = C_ERROR_UNSUPPORTED_OP;
		wsprintf(szSsmErrMsg,"channel is not isdn channel!\n");
        if (Cfg.bApiDbg) DVApiShowError(nBCh);//add param "nBCh" //added by yz for write api to log, 2008.10.21
#endif
        return -1;
    }

	if (-1==SetIsdnParameter(pCh, ucMsgTypeCode, ucParamTypeCode, pucContent, wNumberOfBytesToWrite))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(nBCh);//add param "nBCh" //added by yz for write api to log, 2008.10.21

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(nBCh);//add param "nBCh" //added by xxh for write api to log, 2006.10.21

#endif
    return 0;
}


//++++start++++added by xzw for DS-30118
int WINAPI SsmSetIsdnParameterA(int nBCh, UCHAR ucMsgTypeCode, PUCHAR pucParamTypeCode,
                               PUCHAR pucContent, PUCHAR pucNumberOfBytesToWrite,WORD wNumberOfUnit)
{
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmSetIsdnParameterA(%d,%d,0x%x,0x%x,0x%x,%d): ",nBCh,ucMsgTypeCode,pucParamTypeCode,pucContent,pucNumberOfBytesToWrite,wNumberOfUnit);
    }

#endif

    if (!ValidateAppCh(nBCh))
    {
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg) DVApiShowError(nBCh);//add param "nBCh" //added by yz for write api to log, 2008.10.21
#endif
        return -1;
    }

    PCH_INFO pCh = &Board[pAppCh[nBCh].nBId].pCh[pAppCh[nBCh].nBCh];

    if (pCh->nHwChType != ISDN_USER_CH && pCh->nHwChType != ISDN_NET_CH)
    {
#ifdef SHP_A3_TRACE
		wErrorCode = C_ERROR_UNSUPPORTED_OP;
		wsprintf(szSsmErrMsg,"channel is not isdn channel!\n");
        if (Cfg.bApiDbg) DVApiShowError(nBCh);//add param "nBCh" //added by yz for write api to log, 2008.10.21
#endif
        return -1;
    }

	if (-1 == SetIsdnParameterA(pCh, ucMsgTypeCode, pucParamTypeCode,pucContent,pucNumberOfBytesToWrite,wNumberOfUnit))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(nBCh);//add param "nBCh" //added by yz for write api to log, 2008.10.21

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(nBCh);//add param "nBCh" //added by xxh for write api to log, 2006.10.21

#endif
    return 0;
}
//++++end++++added by xzw for DS-30118

//+++start+++ added by xudong for sip truck,2013.03.05
int WINAPI SsmSipGetRegStatus(int nRegId)
{
	//vector<PRegisterSipInfo>::iterator iter;
	map<int,PRegisterSipInfo>::iterator iter;
	PRegisterSipInfo pRegisterSipInfo;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();

	iter = g_mpRegisterSipInfo.find(nRegId);
	if(iter != g_mpRegisterSipInfo.end())
	{
		pRegisterSipInfo = (PRegisterSipInfo)iter->second;
		if (pRegisterSipInfo->isUpdateRegister)
		{
			return 0;
		}
	}
	
	wsprintf(szSsmErrMsg,"The RegId of %d register failed!\n",nRegId);
	return -1;
}

void WINAPI SsmSetActiveSessionInfo(int nCh,bool bChangeState)
{
	SetActiveSessionInfo(nCh,bChangeState);
}

int WINAPI SsmGetActiveSession(int ch)
{
	int nResult = -1;
	nResult = GetActiveSession(ch);
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmGetActiveSession(%d): return(%d) = %d", ch,ch,nResult);
#endif
	return nResult;
}

int WINAPI SsmGetTermsState(int nCh)
{
    int nResult;
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(nCh)) return -1;

    PCH_INFO pCh = &Board[pAppCh[nCh].nBId].pCh[pAppCh[nCh].nBCh];
    nResult = pCh->bOctTermsConnected;
    return nResult;
}

void WINAPI SsmGetHardwareMessage(unsigned short *message)
{
	HwGetHardwareMessage(message);	
}

extern char szCallId[SGW_IP_CH_NUM+1][500];

const char* const WINAPI SsmIPGetCallerId(int nCh)
{
	if((nCh <0) || (nCh >= SGW_IP_CH_NUM))
	{
		return NULL;
	}
	
	return (char*)&szCallId[nCh];
}

//+++ end +++ added by xudong for sip truck,2013.03.15
int WINAPI SsmSetChIPId(int ch, int nIPId, int nPortId, int nSipTransportProtocol, BOOL bUseSrtpInOffer, BOOL bIms, char *szOutBoundIP, int nOutBoundPort)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetChIPId(%d, %d, %d, %d, %d, %d, %s, %d): ", ch, nIPId, nPortId, nSipTransportProtocol, bUseSrtpInOffer, bIms, szOutBoundIP, nOutBoundPort);

#endif
	if (!SsmApiIsOpen()) return -1;

	if (!ValidateAppCh(ch)) return -1;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	if (pCh->nHwChType == SIP_CH)
	{
		SipSetChIPId(pCh->nAppCh, nIPId, nPortId, nSipTransportProtocol, bUseSrtpInOffer, bIms, szOutBoundIP, nOutBoundPort);
	}

#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
	return 0;
}

int WINAPI SsmSetIPOctId(int ch, int nDGTCh)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetIPOctId(%d, %d): ", ch, nDGTCh);

#endif
	if (!SsmApiIsOpen()) return -1;

	if (!ValidateAppCh(ch)) return -1;
	if (!ValidateAppCh(nDGTCh)) return -1;

	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	PCH_INFO pChDGT = &Board[pAppCh[nDGTCh].nBId].pCh[pAppCh[nDGTCh].nBCh];
	if (pCh->nHwChType == SIP_CH && pChDGT->nHwChType == SIP_CH)
	{

#ifdef SR500 //SR500基于SBO500改造而来，其通道是随机分配到两个OCT的，现在就不能随机分配了，必须固定，方便SMG3016向SR500固定的端口发包！
		if (ch < SGW_IP_CH_NUM/4) //前一半通道都使用第一片oct
		{
			pCh->octid = 0;
			pCh->octidused = 1;
			pChDGT->octid = 0;
			pChDGT->octidused = 1;
		}
		else //后一半都使用第二片oct
		{
			pCh->octid = 1;
			pCh->octidused = 2;
			pChDGT->octid = 1;
			pChDGT->octidused = 2;
		}
#else
		int i,RtpSessionCount[MAX_OCT_NUM] = {0};
		PCH_INFO pTempCh;
		for (i = 0;i < SGW_IP_CH_NUM;i ++)
		{
			pTempCh = &Board[pAppCh[i].nBId].pCh[pAppCh[i].nBCh];
			if (pTempCh->octidused == 1)
			{
				RtpSessionCount[0] ++;
			}
			else if (pTempCh->octidused == 2)
			{
				RtpSessionCount[1] ++;
			}
		}
		int nMaxRtpSessionCount = 0;
#if !defined(MARVELL_LINUX) || defined(MARVELL_A9_LINUX)
		nMaxRtpSessionCount = SGW_IP_CH_NUM - 1;
#else
		if (g_nOctNum == 1)
			nMaxRtpSessionCount = SGW_IP_CH_NUM - 1;
		else
			nMaxRtpSessionCount = SGW_IP_CH_NUM/2 - 1;
#endif	
		if (RtpSessionCount[0] < nMaxRtpSessionCount-6)
		{
			pCh->octid = 0;
			pCh->octidused = 1;
			pChDGT->octid = 0;
			pChDGT->octidused = 1;
		}
#if defined(MARVELL_LINUX) && !defined(MARVELL_A9_LINUX)
		else if (RtpSessionCount[1] < nMaxRtpSessionCount)
		{
			pCh->octid = 1;
			pCh->octidused = 2;
			pChDGT->octid = 1;
			pChDGT->octidused = 2;
		}
#endif
		else
		{
			pCh->octid = 0;
			pCh->octidused = 1;
			pChDGT->octid = 0;
			pChDGT->octidused = 1;
		}
#endif
		//拷贝sbo2000dsttrunkip到对方通道
		strcpy(pChDGT->szDstTrunkIp, pCh->szDstTrunkIp);
	//	strcpy(pChDGT->szSrcTrunkIp, pCh->szSrcTrunkIp);
	}
	else
	{
		pCh->octid = pChDGT->octid;
		pCh->octidused = pCh->octid + 1;
	}
	pCh->nBindCh = nDGTCh;
	pChDGT->nBindCh = ch;

#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
	return 0;
}

extern bool BuildBind_Recorder(int octid, unsigned long ulRemoteIP, unsigned short usRemotePort, int nIPId);
extern void BreakBind_Recorder();
int WINAPI SsmSetListener(int ch, BOOL bStart, LPCSTR strListenerIP, WORD wListenerPort,int nEth)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetListener(%d, %d, %s,%d,%d): ", ch, bStart, strListenerIP, wListenerPort,nEth);

#endif
	if (!SsmApiIsOpen()) return -1;

	if (!ValidateAppCh(ch)) return -1;

	if (nEth < 0) return -1;
	in_addr inRemote;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

	if (bStart)
	{
		HwStartRecorder(pCh->nBId, pCh->nBCh);

		inet_aton(strListenerIP, &inRemote);
		BuildBind_Recorder(pCh->octid, inRemote.s_addr, wListenerPort, nEth);
	}
	else
	{
		HwStopRecorder(pCh->nBId, pCh->nBCh);
		BreakBind_Recorder();
	}


#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
	return 0;
}


extern BOOL HwResetOctBoard(int nBId,char* strConfigFile);
extern void CbSynSipStackUpdatePayload(IN int *pCodecLst, IN int *pCodecTime, IN int nNum);
extern void CbSynSipStackSetPara(IN char *pName, IN unsigned long nValue);
extern void* CbSynSipStackGetIDSInfo();
extern int CbSynSipStackGetErrCount(int nType);
extern int CbSynSipStackCleanErrCount(int nType);
void * WINAPI SsmGetSipStackIDSInfo()
{
	return 	CbSynSipStackGetIDSInfo();
}

int WINAPI SsmGetSipStackErrCount(int nType)
{
	return 	CbSynSipStackGetErrCount(nType);
}

int WINAPI SsmSipStackCleanErrCount(int nType)
{
	return 	CbSynSipStackCleanErrCount(nType);
}

int WINAPI SsmSetSipPara(char *pName)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetSipPara(%s): ", pName);

#endif
	if (!SsmApiIsOpen()) return -1;
	LPSTR lpFile = "ShConfig.ini";
	int i = 0;
	if (pName != NULL)
	{
		if (strcmp(pName,"AudioCodecList") == 0)
		{
			char  strRead[100];
			int	  nCount = 0;
			char* pSperToken = NULL;
			int	  nAudioLstCount = 0;
			int	  nAudioListNum = 0;
			int	  nCode=-1;
			int	  dwDataAppend[MAX_AUDIO_CODEC_COUNT] = {-1};
			int   dwCodecTime[MAX_AUDIO_CODEC_COUNT] = {-1};   //打包时长
			char* pSafe=NULL;

			//这里是媒体设置中的编解码配置项
			int nSizeG711ALaw = GetPrivateProfileInt("BoardId=0","SizeG711A",20,lpFile);
			int nSizeG711ULaw = GetPrivateProfileInt("BoardId=0","SizeG711U",20,lpFile);
			int nSizeG729     = GetPrivateProfileInt("BoardId=0","SizeG729",20,lpFile);
			int nSizeG723     = GetPrivateProfileInt("BoardId=0","SizeG723",30,lpFile);;
			int nSizeIlbc     = GetPrivateProfileInt("BoardId=0","SizeIlbc",20,lpFile);
			int nSizeG722     = GetPrivateProfileInt("BoardId=0","SizeG722",20,lpFile);
			int nSizeAMR     = GetPrivateProfileInt("BoardId=0","SizeAMR",20,lpFile);
			int nSizeSilk     = GetPrivateProfileInt("BoardId=0", "SizeSilk", 20, lpFile);
			int nSizeOpus     = GetPrivateProfileInt("BoardId=0", "SizeOpus", 20, lpFile);
	        int nSizeSilk_8K  = GetPrivateProfileInt("BoardId=0", "SizeSilk_8K", 20, lpFile);
			int nSizeOpus_8K  = GetPrivateProfileInt("BoardId=0", "SizeOpus_8K", 20, lpFile);
			
			GetPrivateProfileString("BoardId=0", "AudioCodecList", "6,7,131,49", strRead, 50, lpFile);	
			nCount = 0;
			pSperToken = strtok_r(strRead, ",", &pSafe);
			while(NULL!=pSperToken && nCount<MAX_AUDIO_CODEC_COUNT)
			{
				nCode = atoi(pSperToken);
				if( 6 == nCode || 7 == nCode ||131 == nCode || 49 == nCode
					|| 4 == nCode || 9 == nCode || 96 == nCode || 98 == nCode
					|| 100 == nCode || 102 == nCode || 103 == nCode || 104 == nCode)
				{
					dwDataAppend[nCount] = nCode;
					if(6 == nCode)
					{
						dwDataAppend[nCount] = 8;
						dwCodecTime[nCount] = nSizeG711ALaw;
					}
					else if(7 == nCode)
					{	
						dwDataAppend[nCount] = 0;
						dwCodecTime[nCount] = nSizeG711ULaw;
					}
					else if(131 == nCode)
					{
						dwDataAppend[nCount] = 18;
						dwCodecTime[nCount] = nSizeG729;
					}
					else if(49 == nCode)
					{
						dwDataAppend[nCount] = 3;
					}
					else if (9 == nCode)
					{
						dwCodecTime[nCount] = nSizeG722;
					}
					else if (4 == nCode)
					{
						dwCodecTime[nCount] = nSizeG723;
					}
					else if (98 == nCode)
					{
						dwCodecTime[nCount] = nSizeIlbc;
					}
					else if (96 == nCode)
					{
						dwCodecTime[nCount] = nSizeAMR;
					}
					else if (100 == nCode)
					{
						dwCodecTime[nCount] = nSizeSilk;
					}
					else if (102 == nCode)
					{
						dwCodecTime[nCount] = nSizeOpus;
					}
					else if (103 == nCode)
					{
						dwCodecTime[nCount] = nSizeSilk_8K;
					}
					else if (104 == nCode)
					{
						dwCodecTime[nCount] = nSizeOpus_8K;
					}
					printf("%d->%d, %d",nCount,dwDataAppend[nCount], dwCodecTime[nCount]);
					nCount ++;
				}
				pSperToken = strtok_r(NULL, ",",&pSafe);
			}
			if(0 == nCount) 
			{
				wsprintf(szSsmErrMsg,"Board[%d] AudioCodecList config error\n",i);
				return FALSE;
			}
			CbSynSipStackUpdatePayload(dwDataAppend, dwCodecTime, nCount);
		}
		else if (strcmp(pName,"SendSipMsg") == 0)
		{
			Cfg.SipCfg.IpCfg[i].nSendSipMsg = GetPrivateProfileInt("BoardId=0", "SendSipMsg", 0, lpFile);
			if(Cfg.SipCfg.IpCfg[i].nSendSipMsg != 183) 
			{
				Cfg.SipCfg.IpCfg[i].nSendSipMsg = 0;				
			}
		}
		else if  (strcmp(pName,"MaxWaitAutoDialAnswerTime") == 0)
		{
			Cfg.SipCfg.wMaxWaitAutoDialAnswerTime = GetPrivateProfileInt("SIP", "MaxWaitAutoDialAnswerTime", 60, lpFile);
			Cfg.SipCfg.wMaxWaitAutoDialAnswerTime *= 1000;
		}
		else if  (strcmp(pName,"RegExpiresoffset") == 0)
		{
			Cfg.SipCfg.nRegExpiresoffset = GetPrivateProfileInt("SIP", "RegExpiresoffset", 100, lpFile);
		}
		else if (strcmp(pName,"RemoteCrashCheckInterval") == 0)
		{
			Cfg.SipCfg.dwRemoteCrashCheckInterval = GetPrivateProfileInt("SIP", "RemoteCrashCheckInterval", 0, lpFile);
			HwSetRTPTimeout(Cfg.SipCfg.dwRemoteCrashCheckInterval);
		}
		else if (strcmp(pName,"SetUserName") == 0)
		{
			Cfg.SipCfg.nSetUsername = GetPrivateProfileInt("SIP","SetUsername",0,lpFile);
		}
		else if (strcmp(pName,"SetDisplayName") == 0)
		{
			Cfg.SipCfg.nSetDisplayName = GetPrivateProfileInt("SIP","SetDisplayName",0,lpFile);
		}
		else if (strcmp(pName,"UseRport") == 0)
		{
			CbSynSipStackSetPara(pName, GetPrivateProfileInt("SIP","UseRport",0,lpFile));
		}
		else if (strcmp(pName, "SipEncryptChange") == 0)
		{//SipEncryptChange 没有实际意义
			CbSynSipStackSetPara(pName, 0);
		}
		else if (strcmp(pName, "Y2120MO") == 0)
		{
			CbSynSipStackSetPara(pName, true);
		}
		else if (strcmp(pName, "N2120MO") == 0)
		{
			CbSynSipStackSetPara(pName, false);
		}
#if !defined(SMG3064_FR) && !defined(SMG3064_MO)
		else if (strcmp(pName,"UseIvtSrcHost") == 0)
		{
			CbSynSipStackSetPara(pName,GetPrivateProfileInt("SIP","UseIvtSrcHost",0,lpFile));
		}
#endif
		else if (strcmp(pName,"EnableDscp") == 0)
		{		
#define DSCP_KEY "DSCPCtrl"
			DscpControl DscpCtrl;
			DscpCtrl.bEnableDscp = (BOOL)GetPrivateProfileInt(DSCP_KEY, "EnableDscp", FALSE, lpFile);
			// CS2 dscp (010000)
			DscpCtrl.nNetCtrl = GetPrivateProfileInt(DSCP_KEY, "Ctrl_Net", 16, lpFile);
			// EF dscp (101110)
			DscpCtrl.nRtpCtrl = GetPrivateProfileInt(DSCP_KEY, "Ctrl_Rtp", 46, lpFile);
			// AF31 dscp (011010)
			DscpCtrl.nSipCtrl = GetPrivateProfileInt(DSCP_KEY, "Ctrl_Sip", 26, lpFile);
			int nResult = SipIcSetDscpCtrl(&DscpCtrl);
		}
		else if (strcmp(pName, "ENABLEINVITE") == 0) //enable process inviete in sip stack
		{
			CbSynSipStackSetPara("DisableInvite", 0);
		}
		else if (strcmp(pName, "DISABLEINVITE") == 0) //disable process inviete in sip stack
		{
			CbSynSipStackSetPara("DisableInvite", 1);
		}
		else if (strcmp(pName, "ENABLETCPORTLS") == 0) //enable process tcp tls in sip stack
		{
			CbSynSipStackSetPara("EnableTcpOrTls", 1);
		}
		else if (strcmp(pName, "DISABLETCPORTLS") == 0) //disable process tcp tls in sip stack
		{
			CbSynSipStackSetPara("EnableTcpOrTls", 0);
		}
		else if (strcmp(pName,"Send100rel") == 0)
		{
			Cfg.SipCfg.IpCfg[i].nSend100rel = GetPrivateProfileInt("BoardId=0", "Send100rel", 0, lpFile);
		}
		else if (NULL != strstr(pName, "IsupReason"))
		{
			sscanf(pName,"IsupReason:%d,%x", &Cfg.SipCfg.nIsupReasonLen, &Cfg.SipCfg.nIsupReason);
		}
		else if (strcmp(pName,"PrackSendMode") == 0)
		{
			Cfg.SipCfg.IpCfg[i].nPrackSendMode = GetPrivateProfileInt("BoardId=0", "PrackSendMode", 2, lpFile);
		}
		else if (strcmp(pName,"RecvReferSetRelPara") == 0)
		{
			Cfg.SipCfg.nRecvReferSetRelPara = GetPrivateProfileInt("SIP", "RecvReferSetRelPara", 0, lpFile);
		}
		else if (strcmp(pName,"LocalSipPort") == 0)
		{
			char*				prefix = NULL; 
			char* 				pSafe = NULL;
			char				szLocalPort[BUFF_LEN_128] = {0};
			int 				i = 0;
			GetPrivateProfileString("SIP", "LocalSipPort", "5060", szLocalPort, BUFF_LEN_128-1, lpFile);
			prefix = strtok_r(szLocalPort, ",", &pSafe);  
		    while(prefix != NULL && i < MAX_SIP_PORT_NUM-1)
			{  
				Cfg.SipCfg.dwSipPortArray[i++] = atoi(prefix);
		        prefix = strtok_r(NULL, ",", &pSafe);  
		    }
			CbSynSipStackSetPara("LocalSipPort", (unsigned long)Cfg.SipCfg.dwSipPortArray);
		}
		else if (strcmp(pName,"APPRegisterExpire") == 0)
		{
			CbSynSipStackSetPara(pName,GetPrivateProfileInt("SIP","APPRegisterExpire",0,lpFile));
		}
	}

#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK();

#endif
	return 0;
}
int WINAPI SsmSetPstnPara(char *pName)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetSipPara(%s): ", pName);

#endif
	if (!SsmApiIsOpen()) return -1;
	LPSTR lpFile = "ShConfig.ini";
	char strKey[100];
	int i;

	for(i=0; i<MAX_EM_CH; i++)
	{
		sprintf(strKey,"Polarity%d",i);
		Cfg.nPolarity[i] = GetPrivateProfileInt("PSTNCOR",strKey,0,lpFile);
		sprintf(strKey,"Duration%d",i);
		Cfg.nPolarityDuration[i] = GetPrivateProfileInt("PSTNCOR",strKey,100,lpFile);

		sprintf(strKey,"Type%d",i);
		Cfg.nIPCorType[i] = GetPrivateProfileInt("IPCOR",strKey,1,lpFile);
		sprintf(strKey,"Threshold%d",i);
		Cfg.nThreshold[i] = GetPrivateProfileInt("IPCOR",strKey,-34,lpFile);
		sprintf(strKey,"VoiceDuration%d",i);
		Cfg.nVoiceDuration[i] = GetPrivateProfileInt("IPCOR",strKey,20,lpFile);
		sprintf(strKey,"SilenceDuration%d",i);
		Cfg.nSilenceDuration[i] = GetPrivateProfileInt("IPCOR",strKey,800,lpFile);
		sprintf(strKey,"MaxPttDuration%d",i);
		Cfg.nMaxPttDuration[i] = GetPrivateProfileInt("IPCOR",strKey,30,lpFile)*1000;
		sprintf(strKey,"EmCorFirst%d",i);
		Cfg.nEmCorFirst[i] = GetPrivateProfileInt("IPCOR",strKey,1,lpFile);
	}
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK();

#endif
	return 0;
}

int WINAPI SsmResetOctPara(int nBId)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmResetOctPara(%d): ", nBId);

#endif
	if (!SsmApiIsOpen()) return -1;
	LPSTR lpFile = "ShConfig.ini";
	if (nBId == 0)
	{
		Cfg.SipCfg.IpCfg[nBId].nSendDTMFType = GetPrivateProfileInt("BoardId=0", "SendDtmfType", 0, lpFile);
		Cfg.SipCfg.IpCfg[nBId].nSendDTMFBySipinfo = GetPrivateProfileInt("BoardId=0", "SendDtmfBySipinfo", 0, lpFile);
		CbSynSipStackSetPara("TelephoneEventsPt",GetPrivateProfileInt("BoardId=0","TelephoneEventsPt",101,lpFile));
	}
	HwResetOctBoard(nBId,lpFile);
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK();

#endif
	return 0;
}

int WINAPI SsmSetChRtpEncrypt(int ch,BOOL bEnable)
{
	int nResult = -1;
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetChRtpEncrypt(%d,%d): ", ch,bEnable);
#endif
	if (!SsmApiIsOpen()) return -1;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case SIP_CH:
		pCh->bEnableRtpEncrypt = bEnable;
		nResult = 0;
		break;
	default:
		break;
    }
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK();
#endif
	return nResult;
}


int WINAPI SsmSetBindFlag(int ch,BOOL bFlag)
{
	BOOL bResult = FALSE;
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetBindFlag(%d,%d): ", ch,bFlag);

#endif
	if (!SsmApiIsOpen()) return -1;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case SIP_CH:
		bResult = SipIcSetBindFlag(pCh,bFlag);
		break;
	default:
		break;
    }
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK();

#endif
	return bResult ? 0 : -1;
}


int WINAPI SsmSipSendOptions(char *pRemoteAddr, int nIPId, int nPortId, char *pName, char *pdata, int nSipTransportProtocol)
{
	int nResult = -1;
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSipSendOptions(%s,%d,%d,%s,%s,%d): ", pRemoteAddr, nIPId, nPortId, pName,pdata, nSipTransportProtocol);


#endif
	if (!SsmApiIsOpen()) return -1;

	nResult = SipIcSendOptions(pRemoteAddr, nIPId, nPortId, pName, pdata, nSipTransportProtocol);

#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK();

#endif
	return nResult;
}

int WINAPI SsmSipGetRemoteStatusByOptions(char *pRemoteAddr)
{
	int nResult = -1;
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetRemoteStatusByOptions(%s): ", pRemoteAddr);

#endif
	if (!SsmApiIsOpen()) return -1;
	nResult = SipIcGetRemoteStatusByOptions(pRemoteAddr);
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK();

#endif
	return nResult;
}

int WINAPI SsmSipFreeOptionsInfo()
{
	int nResult = -1;
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSipFreeOptionsInfo():");

#endif
	if (!SsmApiIsOpen()) return -1;
	nResult = SipIcFreeOptionsInfo();
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK();

#endif
	return nResult;
}
//+++START+++added by gb for DS-41134 增加平均通话时长，invite速率
int WINAPI SsmGetSipInviteNum(char* szRemoteHost)
{
	int nSipInviteNum = 0;
	nSipInviteNum = SipTrunkGetInviteNum(szRemoteHost);
	return nSipInviteNum;
}
//+++END+++added by gb for DS-41134 增加平均通话时长，invite速率
RtpTrunkEncrypt g_RtpTrunkEncrypt[MAX_SIP_TRUNKS] = {0};
SipTrunkCodecInfo g_SipTrunkCodecInfo[MAX_SIP_TRUNKS] = {0};
int WINAPI SsmSetSipTrunkCodecInfo(int nIndex, char *pCodec, int *pCodecTime, char* szIP, char *szOutBoundIP, char *szRegister, char *szRealm, int nSipEnableEncrypt, unsigned char *ucEncryptkey, bool bRtpEnableEncrypt)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetSipTrunkCodecInfo(%d, %s): ", nIndex, pCodec);

#endif
	if (!SsmApiIsOpen()) return -1;
	//if(nIndex < 0) return -1;;
	//Assert(nRemoteIp >= 0);
	//Assert(pCodec != NULL);
	int i = 0,nResult = -1;;
	int	  nCount = 0;
	char* pSperToken = NULL;
	int	  nCode = -1;
	int	  dwDataAppend[MAX_AUDIO_CODEC_COUNT] = {-1};
	int   dwCodecTime[MAX_AUDIO_CODEC_COUNT] = {-1};
	char* pSafe=NULL;
	if(pCodec != NULL)
	{
		nCount = 0;
		pSperToken = strtok_r(pCodec, ",", &pSafe);
		while(NULL!=pSperToken && nCount<MAX_AUDIO_CODEC_COUNT)
		{
			nCode = atoi(pSperToken);
			if( 6 == nCode || 7 == nCode ||131 == nCode || 49 == nCode
				|| 4 == nCode || 9 == nCode || 96 == nCode || 98 == nCode
				|| 100 == nCode || 102 == nCode || 103 == nCode || 104 == nCode)
			{
				dwDataAppend[nCount] = nCode;
				if(6 == nCode)
					dwDataAppend[nCount] = 8;
				else if(7 == nCode)
					dwDataAppend[nCount] = 0;
				else if(131 == nCode)
					dwDataAppend[nCount] = 18;
				else if(49 == nCode)
					dwDataAppend[nCount] = 3;

				dwCodecTime[nCount] = pCodecTime[nCode];

				nCount ++;
			}
			pSperToken = strtok_r(NULL, ",", &pSafe);
		}
		if(0 == nCount) 
		{
			wsprintf(szSsmErrMsg,"Board[%d] AudioCodecList config error\n",i);
			return FALSE;
		}
	}
	
	//rtp加密
	if (szIP != NULL)
		strcpy(g_RtpTrunkEncrypt[nIndex].szRemoteHost,szIP);

	if (szOutBoundIP != NULL)
		strcpy(g_RtpTrunkEncrypt[nIndex].szOutBoundIP,szOutBoundIP);

	g_RtpTrunkEncrypt[nIndex].bRtpEnableEncrypt = bRtpEnableEncrypt;

	g_SipTrunkCodecInfo[nIndex].nCodecCount = nCount;
	strcpy(g_SipTrunkCodecInfo[nIndex].szRemoteHost,szIP);
	
	memcpy((void *)g_SipTrunkCodecInfo[nIndex].nCodecLst, (void *)dwDataAppend, nCount*sizeof(int));
	g_SipTrunkCodecInfo[nIndex].nCodecLst[nCount] = '\0';

	memcpy((void *)g_SipTrunkCodecInfo[nIndex].nCodecTime, (void *)dwCodecTime, nCount*sizeof(int));
	g_SipTrunkCodecInfo[nIndex].nCodecTime[nCount] = '\0';

	nResult = SipIcSetTrunkAudioCodec(nIndex, nCount, dwDataAppend, dwCodecTime, szIP, szOutBoundIP, szRegister, szRealm, nSipEnableEncrypt, ucEncryptkey);
	

#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK();

#endif
	return nResult;
}

int WINAPI SsmSetParam(int nCh, int nSIPtrunkIndex, int nSendDTMFType, int nFaxMode, void *pstSipTrunkParam)
{
	PCH_INFO pCh = &Board[pAppCh[nCh].nBId].pCh[pAppCh[nCh].nBCh];
	pCh->nSIPtrunkIndex = nSIPtrunkIndex;
	pCh->nSendDTMFType = nSendDTMFType;
	pCh->nFaxMode = nFaxMode;
	if (pstSipTrunkParam != NULL)
	{
		pCh->bSendRel = ((SIPTRUNKPARAM *)pstSipTrunkParam)->bSendRel;
		pCh->bEnableSipSessionExpires = ((SIPTRUNKPARAM *)pstSipTrunkParam)->bEnableSipSessionExpires;
		pCh->nSipSessionExpiresMin = ((SIPTRUNKPARAM *)pstSipTrunkParam)->nSipSessionExpiresMin;
		if (pCh->nSipSessionExpiresMin< 90)	pCh->nSipSessionExpiresMin = 90;
		pCh->nSipSessionExpires = ((SIPTRUNKPARAM *)pstSipTrunkParam)->nSipSessionExpires;
		if (pCh->nSipSessionExpires < pCh->nSipSessionExpiresMin) pCh->nSipSessionExpires = pCh->nSipSessionExpiresMin ;
		pCh->bInviteAddToContent = ((SIPTRUNKPARAM *)pstSipTrunkParam)->bInviteAddToContent;
		strncpy(pCh->szSipInviteToContent, ((SIPTRUNKPARAM *)pstSipTrunkParam)->szSipInviteToContent,128);
	}
	return 0;
}

int WINAPI SsmCheckSend100Rel(int nCh)
{
	PCH_INFO pCh = &Board[pAppCh[nCh].nBId].pCh[pAppCh[nCh].nBCh];
	return pCh->nSend100Rel;
}

extern LPVOID   g_lpfnSipEventCallback;

int WINAPI SsmSetSipEventCallback(LPVOID lpfnCallback, LPVOID* lppfnSendRawMsg, LPVOID* lppfnSipStackMessAddAuthenticationInformEx)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetSipEventCallback(%x,%x): ", lpfnCallback, lppfnSendRawMsg);

#endif
	if (!SsmApiIsOpen()) return -1;
	
	g_lpfnSipEventCallback = lpfnCallback;	//上层回调函数指针
	*lppfnSendRawMsg = (LPVOID)CbSynSipSendRawMsg;	//synsip发消息函数指针
	*lppfnSipStackMessAddAuthenticationInformEx = (LPVOID)CbSipStackMessAddAuthenticationInformEx; //synsip添加认证信息到invite函数指针
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK();

#endif
	return 0;
}

int WINAPI SsmGetVos11KeyCallback(LPVOID lpfnCallback)
{
	CbSynSipStackGetVos11KeyCallback(lpfnCallback);
}


extern LPVOID   g_getSipTrunkRegUserInfoCallback;
int WINAPI SsmGetSipTrunkRegUserInfoCallback(LPVOID lpfnCallback)
{
#ifdef SHP_A3_TRACE
	
	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetSipTrunkRegUserInfoCallback(%x): ", lpfnCallback);

#endif
	if (!SsmApiIsOpen()) return -1;

	g_getSipTrunkRegUserInfoCallback = lpfnCallback;

#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK();

#endif
	return 0;
}

int WINAPI SsmDeviceIOCmd2(int nBId, PWORD cmdBuffer)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmDeviceIOCmd2(%d,%x): ", nBId, cmdBuffer);

#endif
	if (!SsmApiIsOpen()) return -1;

	HwDeviceIOCmd2(nBId, cmdBuffer);

#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK();

#endif
	return 0;
}

int WINAPI SsmDeviceIOSDHLoopBack(int nBId, int nMode)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmDeviceIOSDHLoopBack(%d,%d): ", nBId, nMode);

#endif
	if (!SsmApiIsOpen()) return -1;

	HwDeviceIOSDHLoopBack(nBId, nMode);

#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK();

#endif
	return 0;
}

/**added by zhahaobing for DS-55010 2017.08.17
 * 将变量转化为整型后返回
 * 用来实现号码变换
**/
int WINAPI SsmGetSipTrunkGroupToPhNumChange(int ch)
{

#ifdef SHP_A3_TRACE

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

	CbSipLogEx(INFO1,"pCh->sip_trunk_group_to_phone_change=%d\n",pCh->sip_trunk_group_to_phone_change);

    return pCh->sip_trunk_group_to_phone_change;
#endif
	return -1;
}

//根据通道号获取invite消息来源地址
void* WINAPI SsmGetInviteAddrFromIpLayer(int ch)
{

#ifdef SHP_A3_TRACE

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

	CbSipLogEx(INFO1,"pCh->sip_trunk_group_to_phone_change=%d\n",pCh->sip_trunk_group_to_phone_change);
	//printf("pCh->nBch=%d, pCh->remote_addr_from_iplayer = %s,at line %d in file %s.\n",pCh->nBCh,pCh->remote_addr_from_iplayer,__LINE__,__FILE__);

	if(strlen(pCh->remote_addr_from_iplayer) > 0)
	{
    	return pCh->remote_addr_from_iplayer;
	}
	else
	{
		return NULL;
	}
#endif
	//printf("at line %d in file %s.\n",__LINE__,__FILE__);

	return NULL;
}


int WINAPI SsmSipMsgSetDefaultAudioSDP(IN int nCh,IN LPVOID	pMsg, IN const char* addr, IN ULONG port,
										   BOOL bUseSrtpInOffer, int nSrtpCryptoSize, LPVOID srtpcrypto_generate)
{
	ULONG	ulLocalSipUsedEthPort;				//本地SIP端口
	SipChannel*	pChObj = NULL;
	int     result;

#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSipMsgSetDefaultAudioSDP(%d %s %d %d %d): ",nCh, addr, port, bUseSrtpInOffer, nSrtpCryptoSize);

#endif
	if (!SsmApiIsOpen()) return -1;

	if (port == 0)
	{
		port = g_pSipCardMgr->pRTPPortRangeFor2561B[GetBoardId(nCh)]->GetPort(GetBChId(nCh));
	}

	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, nCh, &pChObj);
	if (0 != result)
	{
		CbSipLogEx(ERR, "EC: not found channel in SsmSipMsgSetDefaultAudioSDP(chid=%04d)\n", nCh);
		return -1;
	}

	if (pChObj->nSipTransportProtocol == 2)
	{
		ulLocalSipUsedEthPort = Cfg.SipCfg.dwSipTlsPort;
	}
	else
	{
		ulLocalSipUsedEthPort = Cfg.SipCfg.dwSipPortArray[pChObj->nPortId];
	}

	int nBid = GetBoardId(nCh);
	CbSynSipMsgSetDefaultAudioSDP(nBid, (SynFormatMessage*)pMsg, addr, port, bUseSrtpInOffer, nSrtpCryptoSize, (SalSrtpCryptoAlgo *)srtpcrypto_generate, addr, ulLocalSipUsedEthPort);

#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK();

#endif
	return 0;
}

int WINAPI SsmStartMediaStreamsForOther(IN int nSiptrunkId, IN int chID, IN char * strremotesdp, OUT char* strlocalsdp, UCHAR enc_flag, UCHAR enc11_value, UCHAR sdp_flag)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStartMediaStreamsForOther(%d %d %d %d %d): ", nSiptrunkId,  chID, enc_flag, enc11_value, sdp_flag);

#endif
	if (!SsmApiIsOpen()) return -1;

	SipUtilsStartMediaStreamsForOther(nSiptrunkId, chID, strremotesdp, strlocalsdp, enc_flag, enc11_value, sdp_flag);

#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK();

#endif
	return 0;
}

int WINAPI SsmSipGetRtpCount(int nCh)
{
	return SipGetRtpCount(nCh);
}

int WINAPI SsmStopMediaStreamsForOther(IN int chID)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStopMediaStreamsForOther(%d): ", chID);

#endif
	if (!SsmApiIsOpen()) return -1;

	SipUtilsStopMediaStreamsForOther(chID);

#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg) DVApiShowOK();

#endif
	return 0;
}

extern int Sdp_Attr_CompPayload(int nPayload, char * a_att_value);
extern char* strlwr( char* str );
BOOL WINAPI SsmIsSDPSupportPayload(IN void *pRequestMsg, IN int nCh)
{
	int	pos = 0;
	int	nUsingPayload = -1;
	char* psztmp = NULL;
	SynSDPMedia*        pRemoteImageMed = NULL;
	SynSDPMessage*		pRemoteSDP = NULL;
	SynSDPMedia*		pRemoteMed = NULL;
	SynSDPAttribute*	pRemoteAttr = NULL;
	SynSDPConnection*   pConn = NULL;

	if(NULL == pRequestMsg)
	{
		return FALSE;
	}
	else
	{
		pRemoteSDP = CbSynSipSDPGetInfoFromMsg((SynFormatMessage* )pRequestMsg);		
	}

	if(NULL != pRemoteSDP)
	{
		//Get Media Information from SDP
		pRemoteMed = CbSynSipSDPGetMediaInfo(pRemoteSDP); 
		if((NULL == pRemoteMed || NULL == pRemoteMed->m_port))
		{
			CbSipLogEx(ERR, "EC: get remote media info fail in SsmIsSupportPayload\n");
			CbSynSipSDPFreeResource(pRemoteSDP);
			pRemoteSDP = NULL;
			return FALSE;
		}
		
		//Get C Line from Media Information
		pConn = CbSipSDPGetConnection(pRemoteSDP); 
		if(NULL == pConn || NULL == pConn->c_addr)
		{
			CbSipLogEx(ERR, "EC: get remote connect info fail in SsmIsSupportPayload\n");			
			CbSynSipSDPFreeResource(pRemoteSDP);
			pRemoteSDP = NULL;
			return FALSE;		
		}

		//Check the Payload is Supported
		char szRemoteHost[MAX_SIPIP_ADDR_LENGTH] = "";
		if(strlen(((SynFormatMessage* )pRequestMsg)->remote_addr_from_iplayer) > 0)
		{
			strcpy(szRemoteHost, ((SynFormatMessage* )pRequestMsg)->remote_addr_from_iplayer);	
		}
		while((pRemoteMed != NULL) && !CbSynSipCommonListIsEol(&pRemoteMed->m_payloads, pos))
		{
			psztmp = (char*)CbSynSipCommonListGetElement(&pRemoteMed->m_payloads, pos);
			if (NULL != psztmp)
			{
				int nPayload = atoi(psztmp);
				if (nPayload >= 0)
				{//动态payload和静态payload
					int nPos2 = 0;
					do
					{
						pRemoteAttr = (SynSDPAttribute*)CbSynSipCommonListGetElement(&pRemoteMed->a_attributes, nPos2);
						if (NULL == pRemoteAttr)
						{
							if (nPayload > 95 && nPayload < 128)//动态编码格式没有找到相对应的rtpmap，则认为不支持该编码格式
								nUsingPayload = -1;
							else//静态编码格式有很多软交换不会包含对应的rtpmap，导致也找不到。
								nUsingPayload = CbSynSipStackIsSupportPayload(GetBoardId(nCh), psztmp, szRemoteHost);
							break;
						}
						
						if (0 == CbSynSipCommonStrncasecmp(pRemoteAttr->a_att_field, "rtpmap", 6))
						{
							if (NULL != pRemoteAttr->a_att_value && Sdp_Attr_CompPayload(nPayload,pRemoteAttr->a_att_value) == 1)
							{
								if (nPayload > 95 && nPayload < 128)
								{
									strlwr(pRemoteAttr->a_att_value);
									if (strstr(pRemoteAttr->a_att_value, "amr") != NULL)
									{
										if (strstr(pRemoteAttr->a_att_value, "/8000") != NULL)
											nUsingPayload = CbSynSipStackIsSupportPayload(GetBoardId(nCh), "96", szRemoteHost);
										else
											nUsingPayload = -1;
									}
									else if (strstr(pRemoteAttr->a_att_value, "ilbc") != NULL)
									{
										if (strstr(pRemoteAttr->a_att_value, "/8000") != NULL)
											nUsingPayload = CbSynSipStackIsSupportPayload(GetBoardId(nCh), "98", szRemoteHost);
										else
											nUsingPayload = -1;
									}
									else if (strstr(pRemoteAttr->a_att_value, "silk") != NULL)
									{
										if (strstr(pRemoteAttr->a_att_value, "/8000") != NULL)
											nUsingPayload = CbSynSipStackIsSupportPayload(GetBoardId(nCh), "103", szRemoteHost);
										else if (strstr(pRemoteAttr->a_att_value, "/16000") != NULL)
											nUsingPayload = CbSynSipStackIsSupportPayload(GetBoardId(nCh), "100", szRemoteHost);
										else
											nUsingPayload = -1;
									}
									else if (strstr(pRemoteAttr->a_att_value, "opus") != NULL)
									{
										if (strstr(pRemoteAttr->a_att_value, "/8000") != NULL)
											nUsingPayload = CbSynSipStackIsSupportPayload(GetBoardId(nCh), "104", szRemoteHost);
										else if (strstr(pRemoteAttr->a_att_value, "/16000") != NULL)
											nUsingPayload = CbSynSipStackIsSupportPayload(GetBoardId(nCh), "102", szRemoteHost);
										else
											nUsingPayload = -1;
									}
									else
									{
										nUsingPayload = -1;
									}
								}
								else
								{//静态编码格式
									//采样率匹配
									nUsingPayload = CbSynSipStackIsSupportPayload(GetBoardId(nCh), psztmp, szRemoteHost);
									switch (nPayload)
									{
									case 0://PCMU
									case 3://GSM
									case 4://G723
									case 8://PCMA
									case 18://G729
										if (strstr(pRemoteAttr->a_att_value, "/8000") == NULL)
										{
											nUsingPayload = -1;
										}
										break;
									case 9://G722
										if (strstr(pRemoteAttr->a_att_value, "/16000") == NULL)
										{
											nUsingPayload = -1;
										}
										break;
									}
								}
								break;
							}
						}
						nPos2++;
					} while (pRemoteAttr != NULL);
				}
			}

			if(-1 != nUsingPayload)
				break;
			psztmp = NULL;			
			pos++;
		}

		//释放资源返回协商结果
		CbSynSipSDPFreeResource(pRemoteSDP);
		pRemoteSDP = NULL;
		if((NULL == psztmp))
		{	
			return FALSE;
		}
		else
		{
			return TRUE;
		}
	}
	
	return FALSE;
}

extern int SipSendHoldInCall(IN PCH_INFO pCh,int bHold);

int WINAPI  SsmSipChHold(int ch, BOOL bHold)
{
    int nResult = 0;
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSipChHold(%d,%d): ", ch,bHold);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    nResult = (int)SipSendHoldInCall(pCh, bHold);
#ifdef SHP_A3_TRACE	
	if (nResult == -1)
    {
        if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
    }
	else
	{
		if (Cfg.bApiDbg) DVApiShowOK(ch);//added by liyun
	}
#endif
    return nResult;
}

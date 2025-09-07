//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：IsdnCall.cpp
//摘    要：ISDN呼叫控制部分
//

//*******************************************************************************
// 修改记录：
// 1.   标记：wangjiang for cPCI 2003.4.23
//  增加对SHD-30/60/120A-CT/CPCI SHT-16B-CT/CPCI卡以及热插拔的支持。
//*******************************************************************************

#include "platform/compat.h"

#if defined(OS_MSWIN)
#include <windows.h>
#include <stdio.h>
#include <crtdbg.h>
#endif


//#define _DSS1DLL_CPP

#define _ISDNCALL_CPP

#include "pcm.h"
#include "shssm.h"

#include "IsdnCall.h"
#include "../adapter-octvoc/octvoc_source/Common.h"
BOOL bOpenISDNApi = FALSE;
CRITICAL_SECTION csISDNEventHandler; // critical section of ISDN event-handler

int  CALLBACK cc_eventhandler(int nLinkerNo, int nCircuitNo, int eventtype, int param1, void* param2);
extern BOOL ValidateDSS1Result(int nUserOrNet, int nResult);
extern void IsdnToNextStep(PCH_INFO pCh, int nNewStep);
extern int WINAPI SsmPcmTsToCh(int nLocalPcmNo, int nTs);
//add by JK Shi for 事件驱动状态修改,2004.11.4 begin
extern int nIsdnUserPend, nIsdnNetPend;
//add by JK Shi for 事件驱动状态修改,2004.11.4 end
extern DEBUG_OP DbgLog;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
//add by JK Shi for Isdn消息输出,begin
extern PISDN_MSG_BUFFER Isdn_Msg_Buffer;
int DSS1TXMsg(int LinkerNum, WORD *Length, PVOID *pMesg);
int DSS1RXMsg(int LinkerNum, WORD Length, PVOID *pMesg);

int DSS1_Get_PC_Free(int *pIndexBaseAddr, int nReadOffset, int nWriteOffset, int nIndexSize, int nBufferSize);
int DSS1_Get_Item(int nReadOffset, int nWriteOffset, int nIndexSize);
//add by JK Shi for Isdn消息输出,end

//add by JK Shi for fix-setkb-bug
int ISDNGetAutoSendKBFlag(int nUserOrNet, int ch);

extern BOOL bAutoHandleIsdn;	//SC-2364 for SsmCheckIsdnMsu crash,when AutoHandleIsdn=1(default)

extern int  ISDN_nNetSideMaxLink;	//added by yy for SC-3602, 2009.12.01
extern int  ISDN_nUserSideMaxLink;	//added by yy for SC-3602, 2009.12.01


//add by wangjiang for Ver4.0 2003.5.21-----begin
BOOL ValiateDSS1Version(WORD wMajor, WORD wMinor, WORD wThird, WORD wBuild)
{
    if (wMajor >= 4)
        return TRUE;
    else
        return FALSE;
}

//add by wangjiang for Ver4.0 2003.5.21-----end


// Function name : LoadDllDSS1
// Description     : Load Dll for DSS1
// Return type  : BOOL
// Argument         : LPSTR errmsg
// Argument         : int i :0 :User side Dll, 1: Net side dll.
BOOL LoadDllDSS1(LPSTR errmsg, int i)
{
    if (i != 0 && i != 1)
    {
#ifdef _DEBUG
        OutputDebugString("LoadDllDSS1, Invalid i value");
#endif
        return FALSE;
    }

    DSS1_dll[i].hDll = LoadLibrary(DSS1_dll[i].szDllFile);

    if (DSS1_dll[i].hDll == NULL)
    {
        wsprintf(errmsg, "Load Isdn dll Failed! %s", DSS1_dll[i].szDllFile);
        return FALSE;
    }

    DSS1_dll[i].DSS1GetVersion = (DSS1_V_pWpWpWpW) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetVersion");

    if (DSS1_dll[i].DSS1GetVersion == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1GetVersion()\" not found! DLL=%s!, Please use this dll higher than Ver4.0", DSS1_dll[i].szDllFile);
        return FALSE;
    }
    else
    {
        WORD wMajor, wMinor, wThird, wBuild;
        DSS1GetVersion(i, &wMajor, &wMinor, &wThird, &wBuild);

        if (!ValiateDSS1Version(wMajor, wMinor, wThird, wBuild))
            return FALSE;
    }


    //+++START+++ modified by ys for 30c/60c/30b-fj, 2007.05.30
    DSS1_dll[i].DSS1VarInit0 = (DSS1_B_LppVpB) GetProcAddress(DSS1_dll[i].hDll, "DSS1VarInit0");

    //+++ END +++ modified by ys for 30c/60c/30b-fj, 2007.05.30
    if (DSS1_dll[i].DSS1VarInit0 == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1VarInit0()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1SetMaxLinker = (DSS1_I_I) GetProcAddress(DSS1_dll[i].hDll, "DSS1SetMaxLinker");

    if (DSS1_dll[i].DSS1SetMaxLinker == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1SetMaxLinker()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1GetMaxLinker = (DSS1_I_V) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetMaxLinker");

    if (DSS1_dll[i].DSS1GetMaxLinker == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1GetMaxLinker()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1SetDialTimeOut = (DSS1_I_II) GetProcAddress(DSS1_dll[i].hDll, "DSS1SetDialTimeOut");

    if (DSS1_dll[i].DSS1SetDialTimeOut == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1SetDialTimeOut()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1GetDialTimeOut = (DSS1_I_I) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetDialTimeOut");

    if (DSS1_dll[i].DSS1GetDialTimeOut == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1GetDialTimeOut()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1SetRestartTimeOut = (DSS1_I_II) GetProcAddress(DSS1_dll[i].hDll, "DSS1SetRestartTimeOut");

    if (DSS1_dll[i].DSS1SetRestartTimeOut == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1SetRestartTimeOut()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1GetRestartTimeOut = (DSS1_I_I) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetRestartTimeOut");

    if (DSS1_dll[i].DSS1GetRestartTimeOut == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1GetRestartTimeOut()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    if (i == USER_SIDE)
    {
        DSS1_dll[i].DSS1SetEstablishTimeOut = (DSS1_I_II) GetProcAddress(DSS1_dll[i].hDll, "DSS1SetEstablishTimeOut");

        if (DSS1_dll[i].DSS1SetEstablishTimeOut == NULL)
        {
            wsprintf(errmsg, "Init error: \"DSS1SetEstablishTimeOut()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
            FreeLibrary(DSS1_dll[i].hDll);
            return FALSE;
        }
    }

    DSS1_dll[i].DSS1SetCircuitAttribute = (DSS1_I_III) GetProcAddress(DSS1_dll[i].hDll, "DSS1SetCircuitAttribute");

    if (DSS1_dll[i].DSS1SetCircuitAttribute == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1SetCircuitAttribute()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1GetCircuitAttribute = (DSS1_I_II) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetCircuitAttribute");

    if (DSS1_dll[i].DSS1GetCircuitAttribute == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1GetCircuitAttribute()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1SearchIdleCallOutCircuit = (DSS1_I_p) GetProcAddress(DSS1_dll[i].hDll, "DSS1SearchIdleCallOutCircuit");

    if (DSS1_dll[i].DSS1SearchIdleCallOutCircuit == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1SearchIdleCallOutCircuit()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1SearchNextIdleCallOutCircuit = (DSS1_I_IIpI) GetProcAddress(DSS1_dll[i].hDll, "DSS1SearchNextIdleCallOutCircuit");

    if (DSS1_dll[i].DSS1SearchNextIdleCallOutCircuit == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1SearchNextIdleCallOutCircuit()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    //+++Start+++ added by xxj for OS-2163 指定通道区间搜索空闲呼出通道 2012.11.06
	DSS1_dll[i].DSS1SearchNextIdleCallOutCircuitA = (DSS1_I_IIpB) GetProcAddress(DSS1_dll[i].hDll, "DSS1SearchNextIdleCallOutCircuitA");
	
	if (DSS1_dll[i].DSS1SearchNextIdleCallOutCircuitA == NULL)
	{
		wsprintf(errmsg, "Init error: \"DSS1SearchNextIdleCallOutCircuitA()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
		FreeLibrary(DSS1_dll[i].hDll);
		return FALSE;
	}
	//+++End+++ added by xxj for OS-2163 指定通道区间搜索空闲呼出通道 2012.11.06
	
	DSS1_dll[i].DSS1SetTxCallerId = (DSS1_I_IIlpB) GetProcAddress(DSS1_dll[i].hDll, "DSS1SetTxCallerId");

    if (DSS1_dll[i].DSS1SetTxCallerId == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1SetTxCallerId()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1SetTxSubAddress = (DSS1_I_IIlpBUc) GetProcAddress(DSS1_dll[i].hDll, "DSS1SetTxSubAddress");

    if (DSS1_dll[i].DSS1SetTxSubAddress == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1SetTxSubAddress()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1AutoDial = (DSS1_I_IIlpBlpBUc) GetProcAddress(DSS1_dll[i].hDll, "DSS1AutoDial");

    if (DSS1_dll[i].DSS1AutoDial == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1AutoDial()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

	DSS1_dll[i].DSS1SetSyslogLevel = (DSS1_I_I) GetProcAddress(DSS1_dll[i].hDll, "DSS1SetSyslogLevel");

    if (DSS1_dll[i].DSS1SetSyslogLevel == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1SetSyslogLevel()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1ChkAutoDial = (DSS1_I_II) GetProcAddress(DSS1_dll[i].hDll, "DSS1ChkAutoDial");

    if (DSS1_dll[i].DSS1ChkAutoDial == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1ChkAutoDial()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1GetChStat = (DSS1_I_II) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetChStat");

    if (DSS1_dll[i].DSS1GetChStat == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1GetChStat()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1GetCircuitStateKeepTime = (DSS1_I_II) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetCircuitStateKeepTime");

    if (DSS1_dll[i].DSS1GetCircuitStateKeepTime == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1GetCircuitStateKeepTime()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1GetPhoNumStr = (DSS1_I_IIlpB) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetPhoNumStr");

    if (DSS1_dll[i].DSS1GetPhoNumStr == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1GetPhoNumStr()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1GetPhoNumLen = (DSS1_I_II) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetPhoNumLen");

    if (DSS1_dll[i].DSS1GetPhoNumLen == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1GetPhoNumLen()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1GetSubAddress = (DSS1_I_IIlpB) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetSubAddress");

    if (DSS1_dll[i].DSS1GetSubAddress == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1GetSubAddress()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1GetCallerId = (DSS1_I_IIlpB) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetCallerId");

    if (DSS1_dll[i].DSS1GetCallerId == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1GetCallerId()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1GetCallerSubAddress = (DSS1_I_IIlpB) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetCallerSubAddress");

    if (DSS1_dll[i].DSS1GetCallerSubAddress == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1GetCallerSubAddress()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1GetTxCallerId = (DSS1_I_IIlpB) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetTxCallerId");

    if (DSS1_dll[i].DSS1GetTxCallerId == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1GetTxCallerId()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1GetTxCallerSubAddress = (DSS1_I_IIlpB) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetTxCallerSubAddress");

    if (DSS1_dll[i].DSS1GetTxCallerSubAddress == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1GetTxCallerSubAddress()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1GetDisplayMsg = (DSS1_I_IIlpB) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetDisplayMsg");

    if (DSS1_dll[i].DSS1GetDisplayMsg == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1GetDisplayMsg()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1Alerting = (DSS1_I_II) GetProcAddress(DSS1_dll[i].hDll, "DSS1Alerting");

    if (DSS1_dll[i].DSS1Alerting == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1Alerting()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

	DSS1_dll[i].ISDNControlWriteFile = (DSS1_I_I) GetProcAddress(DSS1_dll[i].hDll, "ISDNControlWriteFile");
	if (DSS1_dll[i].ISDNControlWriteFile == NULL)
    {
        wsprintf(errmsg, "Init error: \"ISDNControlWriteFile()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }


    DSS1_dll[i].DSS1PickUp = (DSS1_I_II) GetProcAddress(DSS1_dll[i].hDll, "DSS1PickUp");

    if (DSS1_dll[i].DSS1PickUp == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1PickUp()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1HangUp = (DSS1_I_III) GetProcAddress(DSS1_dll[i].hDll, "DSS1HangUp");

    if (DSS1_dll[i].DSS1HangUp == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1HangUp()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1GetLinkerStatus = (DSS1_I_I) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetLinkerStatus");

    if (DSS1_dll[i].DSS1GetLinkerStatus == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1GetLinkerStatus()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1Close = (DSS1_V_V) GetProcAddress(DSS1_dll[i].hDll, "DSS1Close");

    if (DSS1_dll[i].DSS1Close == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1Close()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1AppendPhoNum = (DSS1_I_IIlpB) GetProcAddress(DSS1_dll[i].hDll, "DSS1AppendPhoNum");

    if (DSS1_dll[i].DSS1AppendPhoNum == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1AppendPhoNum()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1GetRestartFailCic = (DSS1_I_IpU) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetRestartFailCic");

    if (DSS1_dll[i].DSS1GetRestartFailCic == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1GetRestartFailCic()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1MainLoop = (DSS1_V_V) GetProcAddress(DSS1_dll[i].hDll, "DSS1MainLoop");

    if (DSS1_dll[i].DSS1MainLoop == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1MainLoop()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1GetDiscReason = (DSS1_I_IIlpB) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetDiscReason");

    if (DSS1_dll[i].DSS1GetDiscReason == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1GetDiscReason()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }


    DSS1_dll[i].DSS1GetLastErrMsg = (DSS1_I_lpB) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetLastErrMsg");

    if (DSS1_dll[i].DSS1GetLastErrMsg == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1GetLastErrMsg()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1WriteLapdMsg = (DSS1_I_IWP) GetProcAddress(DSS1_dll[i].hDll, "DSS1WriteLapdMsg");

    if (DSS1_dll[i].DSS1WriteLapdMsg == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1WriteLapdMsg()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1ReadLapdMsg = (DSS1_I_IP) GetProcAddress(DSS1_dll[i].hDll, "DSS1ReadLapdMsg");

    if (DSS1_dll[i].DSS1ReadLapdMsg == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1ReadLapdMsg()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1UpdateLapdStatus = (DSS1_I_IP) GetProcAddress(DSS1_dll[i].hDll, "DSS1UpdateLapdStatus");

    if (DSS1_dll[i].DSS1UpdateLapdStatus == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1UpdateLapdStatus()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }


    DSS1_dll[i].DSS1UpdateLapdCommand = (DSS1_I_IP) GetProcAddress(DSS1_dll[i].hDll, "DSS1UpdateLapdCommand");

    if (DSS1_dll[i].DSS1UpdateLapdCommand == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1UpdateLapdCommand()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }


    DSS1_dll[i].DSS1GetReadLapdMsgLen = (DSS1_I_I) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetReadLapdMsgLen");

    if (DSS1_dll[i].DSS1GetReadLapdMsgLen == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1GetReadLapdMsgLen()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }


    DSS1_dll[i].DSS1GetMsgInFree = (DSS1_I_I) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetMsgInFree");

    if (DSS1_dll[i].DSS1GetMsgInFree == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1GetMsgInFree()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    //Add by wangjiang 2002.5.19-----begin

    //Mask by JK Shi for 设置原主叫号码
    //if(i == USER_SIDE)
    {
        DSS1_dll[i].DSS1GetFollowMeCallerId = (DSS1_I_IIlpB) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetFollowMeCallerId");

        if (DSS1_dll[i].DSS1GetFollowMeCallerId == NULL)
        {
            wsprintf(errmsg, "Init error: \"DSS1GetFollowMeCallerId()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
            FreeLibrary(DSS1_dll[i].hDll);
            return FALSE;
        }
    }

    //Add by wangjiang 2002.5.19-----end

    //Add by wangjiang for cPCI 2003.4.23---begin
    DSS1_dll[i].DSS1StartLinker = (DSS1_I_I) GetProcAddress(DSS1_dll[i].hDll, "DSS1StartLinker");

    if (DSS1_dll[i].DSS1StartLinker == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1StartLinker()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    DSS1_dll[i].DSS1StopLinker = (DSS1_I_I) GetProcAddress(DSS1_dll[i].hDll, "DSS1StopLinker");

    if (DSS1_dll[i].DSS1StopLinker == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1StopLinker()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    //Add by wangjiang for cPCI 2003.4.23---end

    //add by JK shi for 支持SetKB功能, begin
    DSS1_dll[i].Dss1SetKB = (DSS1_I_IIBt2) GetProcAddress(DSS1_dll[i].hDll, "Dss1SetKB");

    if (DSS1_dll[i].Dss1SetKB == NULL)
    {
        wsprintf(errmsg, "Init error: \"Dss1SetKB()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    };

    DSS1_dll[i].Dss1EnableAutoSendKB = (DSS1_I_IIBL) GetProcAddress(DSS1_dll[i].hDll, "Dss1EnableAutoSendKB");

    if (DSS1_dll[i].Dss1EnableAutoSendKB == NULL)
    {
        wsprintf(errmsg, "Init error: \"Dss1EnableAutoSendKB()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    };

    DSS1_dll[i].Dss1GetAutoSendKBFlag = (DSS1_I_II2) GetProcAddress(DSS1_dll[i].hDll, "Dss1GetAutoSendKBFlag");

    if (DSS1_dll[i].Dss1GetAutoSendKBFlag == NULL)
    {
        wsprintf(errmsg, "Init error: \"Dss1GetAutoSendKBFlag()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    };

    DSS1_dll[i].Dss1GetKB = (DSS1_I_II2) GetProcAddress(DSS1_dll[i].hDll, "Dss1GetKB");

    if (DSS1_dll[i].Dss1GetKB == NULL)
    {
        wsprintf(errmsg, "Init error: \"Dss1GetKB()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    };

    //add by JK shi for 支持SetKB功能, end

    //add by JK Shi for 设置原主叫号码, begin
    DSS1_dll[i].DSS1SetTxOriginalCallerID = (DSS1_I_IIlpB) GetProcAddress(DSS1_dll[i].hDll, "DSS1SetTxOriginalCallerID");

    if (DSS1_dll[i].DSS1SetTxOriginalCallerID == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1SetTxOriginalCallerID()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    };

    //add by JK Shi for 设置原主叫号码, end

    //+++start+++ added by sh for 新增函数设置ISDN主叫号码是否显示,2008-01-15
    DSS1_dll[i].DSS1SetCallerIdPresent = (DSS1_I_IIUc) GetProcAddress(DSS1_dll[i].hDll, "Dss1SetCallerIdPresent");

    if (DSS1_dll[i].DSS1SetCallerIdPresent == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1SetCallerIdPresent()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    };

    //+++ end +++ added by sh for 新增函数设置ISDN主叫号码是否显示,2008-01-15
    //add for 大连天信-接收用户自定义主叫号码, 2006-11-21, begin
    DSS1_dll[i].DSS1GetUserCallerId = (DSS1_I_IIlpB) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetUserCallerId");

    if (DSS1_dll[i].DSS1GetUserCallerId == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1GetUserCallerId()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

    //add for 大连天信-接收用户自定义主叫号码, 2006-11-21, end

    //add by JKS for 万腾-得到号码类型 2007.12.10, 0
    DSS1_dll[i].DSS1SetNumType = (DSS1_I_I4) GetProcAddress(DSS1_dll[i].hDll, "DSS1SetNumType");

    if (DSS1_dll[i].DSS1SetNumType == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1SetNumType()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    };

    DSS1_dll[i].DSS1GetNumType = (DSS1_I_I3pI) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetNumType");

    if (DSS1_dll[i].DSS1GetNumType == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1GetNumType()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    };

    //add by JKS for 万腾-得到号码类型 2007.12.10, 1



    //add by JK for 强讯-计费 2007.12.10
    DSS1_dll[i].DSS1SetCharge = (DSS1_I_III) GetProcAddress(DSS1_dll[i].hDll, "DSS1SetCharge");

    if (DSS1_dll[i].DSS1SetCharge == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1SetCharge()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    };

    //add by JK for 强讯-计费 2007.12.10
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	DSS1_dll[i].DSS1SetLogEnable= (DSS1_I_II) GetProcAddress(DSS1_dll[i].hDll, "DSS1SetLogEnable");
	if(DSS1_dll[i].DSS1SetLogEnable == NULL)
	{
		wsprintf(errmsg,"Init error: \"DSS1SetLogEnable()\" not found! DLL=%s!",DSS1_dll[i].szDllFile);
		FreeLibrary(DSS1_dll[i].hDll);
		return FALSE;
	};
	
	DSS1_dll[i].DSS1SetLogAttribute= (DSS1_I_I3pcS) GetProcAddress(DSS1_dll[i].hDll, "DSS1SetLogAttribute");
	if(DSS1_dll[i].DSS1SetLogAttribute == NULL)
	{
		wsprintf(errmsg,"Init error: \"DSS1SetLogAttribute()\" not found! DLL=%s!",DSS1_dll[i].szDllFile);
		FreeLibrary(DSS1_dll[i].hDll);
		return FALSE;
	};
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

	//add by JK for for sc-3041, obtain user-user information, 3-6-09
	DSS1_dll[i].DSS1GetUserInfo= (DSS1_I_IIlpB) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetUserInfo");
	if(DSS1_dll[i].DSS1GetUserInfo == NULL)
	{
		wsprintf(errmsg,"Init error: \"DSS1GetUserInfo()\" not found! DLL=%s!",DSS1_dll[i].szDllFile);
		FreeLibrary(DSS1_dll[i].hDll);
		return FALSE;
	}

	DSS1_dll[i].DSS1SetUserInfo= (LPFDSS1SetUserInfo) GetProcAddress(DSS1_dll[i].hDll, "DSS1SetUserInfo");
	if(DSS1_dll[i].DSS1SetUserInfo == NULL)
	{
		wsprintf(errmsg,"Init error: \"DSS1SetUserInfo()\" not found! DLL=%s!",DSS1_dll[i].szDllFile);
		FreeLibrary(DSS1_dll[i].hDll);
		return FALSE;
	}

	// +++start+++ added by yy for SC-3602, 2009.12.01
    DSS1_dll[i].DSS1SetMaxWaitAutoDialAnswerTime = (DSS1_V_W) GetProcAddress(DSS1_dll[i].hDll, "DSS1SetMaxWaitAutoDialAnswerTime");
	if(DSS1_dll[i].DSS1SetMaxWaitAutoDialAnswerTime == NULL)
	{
		wsprintf(errmsg,"Init error: \"DSS1SetMaxWaitAutoDialAnswerTime()\" not found! DLL=%s!",DSS1_dll[i].szDllFile);
		FreeLibrary(DSS1_dll[i].hDll);
		return FALSE;
	}
	// +++end+++ added by yy for SC-3602, 2009.12.01

	// +++start+++ added by yy for SC-5215, 2010.08.24
    DSS1_dll[i].DSS1SetMaxWaitAutoDialAnswerTimeEx = (DSS1_I_III) GetProcAddress(DSS1_dll[i].hDll, "DSS1SetMaxWaitAutoDialAnswerTimeEx");
	if(DSS1_dll[i].DSS1SetMaxWaitAutoDialAnswerTimeEx == NULL)
	{
		wsprintf(errmsg,"Init error: \"DSS1SetMaxWaitAutoDialAnswerTimeEx()\" not found! DLL=%s!",DSS1_dll[i].szDllFile);
		FreeLibrary(DSS1_dll[i].hDll);
		return FALSE;
	}
	// +++end+++ added by yy for SC-5215, 2010.08.24
	
	//+++start+++	added by sh for 获取PROGRESS消息, 2008-03-27
	DSS1_dll[i].DSS1GetProgressMsg = (DSS1_I_IIlpB) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetProgressMsg");
	if(DSS1_dll[i].DSS1GetProgressMsg == NULL)
	{
		wsprintf(errmsg,"Init error: \"DSS1GetProgressMsg()\" not found! DLL=%s!",DSS1_dll[i].szDllFile);
		FreeLibrary(DSS1_dll[i].hDll);
		return FALSE;
	}
	//+++ end +++	added by sh for 获取PROGRESS消息, 2008-03-27

	//+++start+++	added by wangfeng for sc-5268, 2010.09.07
    DSS1_dll[i].DSS1GetRedirReason = (DSS1_I_II) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetRedirReason");

    if (DSS1_dll[i].DSS1GetRedirReason == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1GetRedirReason()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }

	DSS1_dll[i].DSS1GetRedirectNum = (DSS1_I_IpS) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetRedirectNum");
	
    if (DSS1_dll[i].DSS1GetRedirectNum == NULL)
    {
        wsprintf(errmsg, "Init error: \"DSS1GetRedirectNum()\" not found! DLL=%s!", DSS1_dll[i].szDllFile);
        FreeLibrary(DSS1_dll[i].hDll);
        return FALSE;
    }
	//+++ end +++	added by wangfeng for sc-5268, 2010.09.07


	DSS1_dll[i].DSS1GetIsdnParameter = (LPFDSS1GetIsdnParameter) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetIsdnParameter");
	if(DSS1_dll[i].DSS1GetIsdnParameter == NULL)
	{
		wsprintf(errmsg,"Init error: \"DSS1GetIsdnParameter()\" not found! DLL=%s!",DSS1_dll[i].szDllFile);
		FreeLibrary(DSS1_dll[i].hDll);
		return FALSE;
	}

	DSS1_dll[i].DSS1SetIsdnParameter = (LPFDSS1SetIsdnParameter) GetProcAddress(DSS1_dll[i].hDll, "DSS1SetIsdnParameter");
	if(DSS1_dll[i].DSS1SetIsdnParameter == NULL)
	{
		wsprintf(errmsg,"Init error: \"DSS1SetIsdnParameter()\" not found! DLL=%s!",DSS1_dll[i].szDllFile);
		FreeLibrary(DSS1_dll[i].hDll);
		return FALSE;
	}

	//++++start+++++added by xzw for DS-30118
	DSS1_dll[i].DSS1SetIsdnParameterA = (LPFDSS1SetIsdnParameterA) GetProcAddress(DSS1_dll[i].hDll, "DSS1SetIsdnParameterA");
	if(DSS1_dll[i].DSS1SetIsdnParameterA == NULL)
	{
		wsprintf(errmsg,"Init error: \"DSS1SetIsdnParameterA()\" not found! DLL=%s!",DSS1_dll[i].szDllFile);
		FreeLibrary(DSS1_dll[i].hDll);
		return FALSE;
	}
	//++++end+++++++added by xzw for DS-30118

	DSS1_dll[i].DSS1GetRmtCircuitNo = (DSS1_I_II2) GetProcAddress(DSS1_dll[i].hDll, "DSS1GetRmtCircuitNo");
	if(DSS1_dll[i].DSS1GetRmtCircuitNo == NULL)
	{
		wsprintf(errmsg,"Init error: \"DSS1GetRmtCircuitNo()\" not found! DLL=%s!",DSS1_dll[i].szDllFile);
		FreeLibrary(DSS1_dll[i].hDll);
		return FALSE;
	}
	
    return TRUE;
}

void FreeDllDSS1(int nUserOrNet)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        if (DSS1_dll[nUserOrNet].hDll != NULL)
            FreeLibrary(DSS1_dll[nUserOrNet].hDll);
}


//Add by wangjiang for cPCI 2003.4.23-----begin
int DSS1StopLinker(int nUserOrNet, int LinkerNum)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1StopLinker(LinkerNum);
#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1StopLinker");
#endif
    return -1;
}


int DSS1StartLinker(int nUserOrNet, int LinkerNum)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1StartLinker(LinkerNum);
#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1StartLinker");
#endif
    return -1;
}

//Add by wangjiang for cPCI 2003.4.23-----end


//add by wangjiang for Ver4.0 2003.5.21---begin
void DSS1GetVersion(int nUserOrNet, WORD *pwMajor, WORD *pwMinor, WORD *pwThird, WORD *pwBuild)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        DSS1_dll[nUserOrNet].DSS1GetVersion(pwMajor, pwMinor, pwThird, pwBuild);
    else
    {
#ifdef _DEBUG
        OutputDebugString("ERROR! nUserOrNet Invalid. DSS1GetVersion");
#endif
    }
}

//add by wangjiang for Ver4.0 2003.5.21---end

//+++START+++ modified by ys for 30c/60c/30b-fj, 2007.05.30
BOOL DSS1VarInit0(int nUserOrNet, LPSTR lpCfgFile, BOOL * bUseT1)
//+++ END +++ modified by ys for 30c/60c/30b-fj, 2007.05.30
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
#if (__GNUC__ > 3)
		return DSS1_dll[nUserOrNet].DSS1VarInit0(lpCfgFile, reinterpret_cast<PVOID>(cc_eventhandler), bUseT1);

#else
		return DSS1_dll[nUserOrNet].DSS1VarInit0(lpCfgFile, (PVOID)cc_eventhandler, bUseT1);

#endif
#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid. DSS1VarInit0");
#endif

    return FALSE;
}

int DSS1SetMaxLinker(int nUserOrNet, int nMaxLinker)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1SetMaxLinker(nMaxLinker);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1SetMaxLinker ");
#endif

    return -1;
}

int  DSS1GetMaxLinker(int nUserOrNet)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1GetMaxLinker();

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetMaxLinker");
#endif

    return -1;
}

int DSS1SetDialTimeOut(int nUserOrNet, int nTimeOut)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1SetDialTimeOut(nUserOrNet,nTimeOut);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1SetDialTimeOut");
#endif

    return -1;
}

int DSS1GetDialTimeOut(int nUserOrNet)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1GetDialTimeOut(nUserOrNet);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetDialTimeOut.DSS1GetDialTimeOut");
#endif

    return -1;
}

int DSS1SetRestartTimeOut(int nUserOrNet, int nTimeOut)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1SetRestartTimeOut(nUserOrNet,nTimeOut);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1SetRestartTimeOut.DSS1SetRestartTimeOut");
#endif

    return -1;
}

int DSS1GetRestartTimeOut(int nUserOrNet)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1GetRestartTimeOut(nUserOrNet);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetRestartTimeOut");
#endif

    return -1;
}

int DSS1SetEstablishTimeOut(int nUserOrNet, int nTimeOut)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1SetEstablishTimeOut(nUserOrNet,nTimeOut);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1SetEstablishTimeOut");
#endif

    return -1;
}

int DSS1SetCircuitAttribute(int nUserOrNet, int nLinkerNo, int nCircuitNo, int nAttribute)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1SetCircuitAttribute(nLinkerNo,  nCircuitNo, nAttribute);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1SetCircuitAttribute");
#endif

    return -1;
}

int DSS1GetCircuitAttribute(int nUserOrNet, int nLinkerNo, int nCircuitNo)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1GetCircuitAttribute(nLinkerNo, nCircuitNo);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetCircuitAttribute");
#endif

    return -1;
}

int DSS1SearchIdleCallOutCircuit(int nUserOrNet, int *pLinkerNo)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1SearchIdleCallOutCircuit(pLinkerNo);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1SearchIdleCallOutCircuit");
#endif

    return -1;
}

int DSS1SearchNextIdleCallOutCircuit(int nUserOrNet, int nCic, int *pLinkerNo,BOOL bSpecifyLink)
{

//     if (nUserOrNet == 0 || nUserOrNet == 1)
//         return DSS1_dll[nUserOrNet].DSS1SearchNextIdleCallOutCircuit( nUserOrNet, nCic, pLinkerNo, bSpecifyLink);

	if (ISDN_nUserSideMaxLink)
	{
		return DSS1_dll[USER_SIDE].DSS1SearchNextIdleCallOutCircuit( nUserOrNet, nCic, pLinkerNo, bSpecifyLink);
	}
	else if(ISDN_nNetSideMaxLink)
	{
		return DSS1_dll[NET_SIDE].DSS1SearchNextIdleCallOutCircuit( nUserOrNet, nCic, pLinkerNo, bSpecifyLink);
	}

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1SearchIdleCallOutCircuit");
#endif

    return -1;
}

//+++Start+++ added by xxj for OS-2863 指定通道区间搜索空闲呼出通道 2012.11.06
int DSS1SearchNextIdleCallOutCircuitA(int nUserOrNet, int nCicFrom, int nCicTo, int *pLinkerNoFrom, int nLinkNoTo)
{
	if (ISDN_nUserSideMaxLink && nUserOrNet == 0
		|| ISDN_nNetSideMaxLink && nUserOrNet == 1)
	{
		return DSS1_dll[nUserOrNet].DSS1SearchNextIdleCallOutCircuitA( nCicFrom, nCicTo, pLinkerNoFrom, nLinkNoTo);
	}
	
#ifdef _DEBUG
	OutputDebugString("ERROR! nUserOrNet Invalid.DSS1SearchIdleCallOutCircuitA");
#endif
	
	return -1;
}
//+++End+++ added by xxj for OS-2863 指定通道区间搜索空闲呼出通道 2012.11.06

int DSS1SetTxCallerId(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszTxCallerId)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1SetTxCallerId(nLinkerNo, nCircuitNo, pszTxCallerId);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1SetTxCallerId");
#endif

    return -1;
}

int DSS1SetTxSubAddress(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszTxSubAddress,UCHAR ucSubAddressLen)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1SetTxSubAddress(nLinkerNo, nCircuitNo, pszTxSubAddress,ucSubAddressLen);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1SetTxSubAddress");
#endif

    return -1;
}

int DSS1AutoDial(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszPhoNum, BYTE* pszPhoSubAddress,UCHAR ucSubAddressLen)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1AutoDial(nLinkerNo,  nCircuitNo, pszPhoNum, pszPhoSubAddress,ucSubAddressLen);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1AutoDial");
#endif

    return -1;
}

int DSS1ChkAutoDial(int nUserOrNet, int nLinkerNo, int nCircuitNo)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1ChkAutoDial(nLinkerNo, nCircuitNo);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1ChkAutoDial");
#endif

    return -1;
}

int DSS1SetSyslogLevel(int nUserOrNet, int nLogLevel)
{
	if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1SetSyslogLevel(nLogLevel);
	return -1;
}

//+++start+++ added by sh for 新增函数设置ISDN主叫号码是否显示,2008-01-15
int DSS1SetCallerIdPresent(int nUserOrNet, int nLinkerNo, int nCircuitNo, UCHAR ucPresentation)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1SetCallerIdPresent(nLinkerNo, nCircuitNo, ucPresentation);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1SetCallerIdPresent");
#endif

    return -1;
}

//+++ end +++ added by sh for 新增函数设置ISDN主叫号码是否显示,2008-01-15

int  CALLBACK cc_eventhandler(int nLinkerNo, int nCircuitNo, int eventtype, int param1, void* param2)
{
    PCM_INFO *p;
    int i;
    int nBCh;
	PCH_INFO pCh;	

    if (nCircuitNo >= 32) return -1;

	for (i=0; i< nMaxPcm; i++)
	{
        p = &PcmInfo[i];
		if (p->nDSS1LinkId == nLinkerNo )
//			&& p->nSSx == 0) //added by xxb,for 同时运行网络和用户侧Dtmf,BargeIn检测不到BUG,2004.02.17
        {
            break;
        }
    }

    if (i == nMaxPcm) return -1;

    nBCh = p->nBCh[nCircuitNo];

    pCh = &Board[p->nBId].pCh[nBCh];

	switch(eventtype)
	{
	case E_CHG_ChState:
		if (param1 != -1) {
			switch(param1)
			{
			case S_CALL_STANDBY:
				pCh->bEnAMDHandler = FALSE;
				break;		
				
			case S_ISDN_OUT_PLS_APPEND_NO:
				if (pCh->bEnOpTA && !pCh->bEnTAHandler)
				{
					ClearToneAnalyzeResult(pCh);
					StartToneAnalyze(pCh,NULL);
				}
				if(!pCh->ucAlwaysRxDtmf) EnableRxDtmf(pCh, TRUE);			
				if(!pCh->ucAlwaysDetectBI) SetDetectBargeIn(pCh, TRUE);
				break;
			case S_ISDN_OUT_WAIT_ALERT:			
				if (pCh->bEnOpTA && !pCh->bEnTAHandler)
				{
					ClearToneAnalyzeResult(pCh);
					StartToneAnalyze(pCh,NULL);	//add by wangjiang for ISDN ToneAnalyze 2003.6.4
					/**********start by tlg for DS-3750********/
					if(!pCh->bEnAMDHandler) 
					{
						pCh->bEnAMDHandler=TRUE;
						ClearAMDResult(pCh);
						StartAMD(pCh);
					}
					/********end by tlg for DS-3750**********/
				}
				if(!pCh->ucAlwaysRxDtmf) EnableRxDtmf(pCh, TRUE);			
				if(!pCh->ucAlwaysDetectBI) SetDetectBargeIn(pCh, TRUE);			
				pCh->CallOp.nISDNNetWaitRemotePickup = 4;
				break;
				
			case S_CALL_WAIT_REMOTE_PICKUP:
				
				if(!pCh->ucAlwaysRxDtmf) EnableRxDtmf(pCh, TRUE);				
				pCh->CallOp.nISDNNetWaitRemotePickup = 5;				
				break;
				
			case S_CALL_TALKING:
				if (pCh->bEnOpTA && !pCh->bEnTAHandler)
				{
					ClearToneAnalyzeResult(pCh);
					StartToneAnalyze(pCh,NULL);	
				}
				
				if(pCh->bEnOpTA && !pCh->bEnAMDHandler) 
				{
					pCh->bEnAMDHandler=TRUE;
					ClearAMDResult(pCh);
					StartAMD(pCh);
				}
				
				if(!pCh->ucAlwaysRxDtmf) EnableRxDtmf(pCh, TRUE);			
				if(!pCh->ucAlwaysDetectBI) SetDetectBargeIn(pCh, TRUE);			
				break;
				
			case S_ISDN_IN_CALL_PROCEEDING:
			case S_CALL_RINGING:
				if(!pCh->ucAlwaysRxDtmf) EnableRxDtmf(pCh, TRUE);			
				if(!pCh->ucAlwaysDetectBI) SetDetectBargeIn(pCh, TRUE);
				break;		
				
			case S_ISDN_IN_WAIT_TALK:			
				if (pCh->bEnOpTA && !pCh->bEnTAHandler)
				{
					ClearToneAnalyzeResult(pCh);
					StartToneAnalyze(pCh,NULL);
				}
				break;
				
			case S_CALL_PENDING:

				if (pCh->CallOp.wCallStep == S_CALL_PENDING)//added by yy for SC-5539
				{
					break;
				}
//				pCh->CallOp.nPendingReason = (int)param2;
				pCh->CallOp.nPendingReason = (unsigned long)param2;
				
				if (pCh->CallOp.nPendingReason != PEND_WaitBckStpMsg)
				{
					//added by yy for SC-6251
					if ((unsigned long)param2 == PEND_AutoDialFailed)
					{
						pCh->pCallOp->wAutoDialFailReason = ATDL_WaitRemotePickupTimeout;
					}
					if(!pCh->ucAlwaysRxDtmf) EnableRxDtmf(pCh, FALSE);			
					if(!pCh->ucAlwaysDetectBI) SetDetectBargeIn(pCh, FALSE);
					
					StopRecAndPlayOnRemoteHangup(pCh);
				}
				break;
					
			default:
				break;
			}			
			IsdnToNextStep(pCh, param1);
		}
		break;
	case E_PROC_AutoDial:
		if (param1 != -1) 
		{
			SetAutoDialResult(pCh, param1);
			if (param1 == DIAL_FAILURE)
			{
				if (NULL != param2)
				{
					if ((*((WORD*)param2)) == 1)//modify by yy for SC-5723
					{
						pCh->pCallOp->wAutoDialFailReason=60+(*((WORD*)param2));	//temp deal
					}
					else
					{
						pCh->pCallOp->wAutoDialFailReason=100+(*((WORD*)param2));	//temp deal
					}
				}
			}
		}
		break;
	default:
		break;
	}	
    return 0;
}

int  DSS1GetChStat(int nUserOrNet, int nLinkerNo, int nCircuitNo)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1GetChStat(nLinkerNo, nCircuitNo);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetChStat");
#endif

    return -1;
}

int DSS1GetCircuitStateKeepTime(int nUserOrNet, int nLinkerNo, int nCircuitNo)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1GetCircuitStateKeepTime(nLinkerNo, nCircuitNo);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetCircuitStateKeepTime");
#endif

    return -1;
}

int DSS1GetPhoNumStr(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszPhoNum)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1GetPhoNumStr(nLinkerNo, nCircuitNo, pszPhoNum);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetPhoNumStr");
#endif

    return -1;
}

int DSS1GetPhoNumLen(int nUserOrNet, int nLinkerNo, int nCircuitNo)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1GetPhoNumLen(nLinkerNo, nCircuitNo);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetPhoNumLen");
#endif

    return -1;
}

int DSS1GetSubAddress(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszSubAddress)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1GetSubAddress(nLinkerNo, nCircuitNo, pszSubAddress);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetSubAddress");
#endif

    return -1;
}

int DSS1GetCallerId(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszCallerId)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1GetCallerId(nLinkerNo, nCircuitNo, pszCallerId);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetCallerId");
#endif

    return -1;
}

int DSS1GetCallerSubAddress(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszSubAddress)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1GetCallerSubAddress(nLinkerNo, nCircuitNo, pszSubAddress);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetCallerSubAddress");
#endif

    return -1;
}

int DSS1GetTxCallerId(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszTxCallerId)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1GetTxCallerId(nLinkerNo, nCircuitNo, pszTxCallerId);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetTxCallerId");
#endif

    return -1;
}

int DSS1GetTxCallerSubAddress(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszTxSubAddress)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1GetTxCallerSubAddress(nLinkerNo, nCircuitNo, pszTxSubAddress);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetTxCallerSubAddress");
#endif

    return -1;
}

int DSS1GetDisplayMsg(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pbDispMsg)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1GetDisplayMsg(nLinkerNo, nCircuitNo, pbDispMsg);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetDisplayMsg");
#endif

    return -1;
}

int DSS1Alerting(int nUserOrNet, int nLinkerNo, int nCircuitNo)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1Alerting(nLinkerNo, nCircuitNo);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1Alerting");
#endif

    return -1;
}

int DSS1PickUp(int nUserOrNet, int nLinkerNo, int nCircuitNo)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1PickUp(nLinkerNo, nCircuitNo);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1PickUp");
#endif

    return -1;
}

int DSS1HangUp(int nUserOrNet, int nLinkerNo, int nCircuitNo, int nReason)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1HangUp(nLinkerNo, nCircuitNo, nReason);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1HangUp");
#endif

    return -1;
}

int DSS1GetLinkerStatus(int nUserOrNet, int nLinkerNo)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1GetLinkerStatus(nLinkerNo);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetLinkerStatus");
#endif

    return -1;
}

void DSS1Close(int nUserOrNet)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        DSS1_dll[nUserOrNet].DSS1Close();

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1Close");
#endif

}

int DSS1AppendPhoNum(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszPhoNum)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1AppendPhoNum(nLinkerNo, nCircuitNo, pszPhoNum);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1AppendPhoNum");
#endif

    return -1;
}

int DSS1GetRestartFailCic(int nUserOrNet, int nLinkerNo, PUINT pRestartFailCic)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1GetRestartFailCic(nLinkerNo, pRestartFailCic);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetRestartFailCic");
#endif

    return -1;
}

void DSS1MainLoop(int nUserOrNet)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
    {
        DSS1_dll[nUserOrNet].DSS1MainLoop();
        return;
    }

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1MainLoop");
#endif
}

int DSS1GetDiscReason(int nUserOrNet, int nLinkerNo, int nCircuitNo, LPBYTE bDiscReason)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1GetDiscReason(nLinkerNo,  nCircuitNo, bDiscReason);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetDiscReason");
#endif

    return -1;
}

int DSS1GetFollowMeCallerId(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszCallerId)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1GetFollowMeCallerId(nLinkerNo, nCircuitNo, pszCallerId);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetFollowMeCallerId");
#endif

    return -1;
}

int DSS1GetLastErrMsg(int nUserOrNet, PUCHAR bErrMsg)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
    {
        char strErr[300];

        if (DSS1_dll[nUserOrNet].DSS1GetLastErrMsg((LPBYTE) strErr) != 0)
            lstrcpy((LPSTR) bErrMsg, strErr);

        return 0;
    }

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetLastErrMsg");
#endif

    return -1;
}


// Function name : DSS1WriteLapdMsg
// Description     : Write Msg fom HW layer to DSS1 Layer
// Return type  : int
// Argument         : int nUserOrNet
// Argument         : int LinkerNum
// Argument         : WORD Length
// Argument         : PVOID *pMesg
int DSS1WriteLapdMsg(int nUserOrNet, int LinkerNum, WORD Length, PVOID *pMesg)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1WriteLapdMsg(LinkerNum, Length, pMesg);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1WriteLapdMsg");
#endif

    return -1;
}

int DSS1ReadLapdMsg(int nUserOrNet, int LinkerNum, PVOID *pMesg)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1ReadLapdMsg(LinkerNum, pMesg);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1ReadLapdMsg");
#endif

    return -1;
}

int DSS1UpdateLapdStatus(int nUserOrNet, int LinkerNum, PVOID *pMesg)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1UpdateLapdStatus(LinkerNum, pMesg);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1UpdateLapdStatus");
#endif

    return -1;
}

int DSS1UpdateLapdCommand(int nUserOrNet, int LinkerNum, PVOID *pMesg)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1UpdateLapdCommand(LinkerNum, pMesg);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1UpdateLapdCommand");
#endif

    return -1;
}

int DSS1GetReadLapdMsgLen(int nUserOrNet, int LinkerNum)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1GetReadLapdMsgLen(LinkerNum);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetReadLapdMsgLen");
#endif

    return -1;
}

int DSS1GetMsgInFree(int nUserOrNet, int LinkerNum)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1GetMsgInFree(LinkerNum);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetMsgInFree");
#endif

    return -1;
}
// +++start+++ added by yy for SC-5215, 2010.08.24
int DSS1SetMaxWaitAutoDialAnswerTimeEx(int nUserOrNet, int nLinkerNum, int nCircuitNum, int nSeconds)
{
	if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1SetMaxWaitAutoDialAnswerTimeEx(nLinkerNum, nCircuitNum, nSeconds);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1SetMaxWaitAutoDialAnswerTimeEx");
#endif

    return -1;
}
//add by JK shi for 支持SetKB功能, begin
int Dss1SetKB(int nUserOrNet, int nLinkerNum, int nCircuitNum, BYTE btSigKB)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].Dss1SetKB(nLinkerNum, nCircuitNum, btSigKB);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.Dss1SetKB");
#endif

    return -1;
}

int Dss1EnableAutoSendKB(int nUserOrNet, int nLinkerNum, int nCircuitNum, BOOL bEnable)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].Dss1EnableAutoSendKB(nLinkerNum, nCircuitNum, bEnable);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.Dss1EnableAutoSendKB");
#endif

    return -1;
}

int Dss1GetAutoSendKBFlag(int nUserOrNet, int nLinkerNum, int nCircuitNum)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].Dss1GetAutoSendKBFlag(nLinkerNum, nCircuitNum);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.Dss1GetAutoSendKBFlag");
#endif

    return -1;
}

int Dss1GetKB(int nUserOrNet, int nLinkerNum, int nCircuitNum)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].Dss1GetKB(nLinkerNum, nCircuitNum);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.Dss1GetKB");
#endif

    return -1;
}

//add by JK shi for 支持SetKB功能, end

//add by JK Shi for 设置原主叫号码, begin
int DSS1SetTxOriginalCallerID(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszTxCallerId)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1SetTxOriginalCallerID(nLinkerNo, nCircuitNo, pszTxCallerId);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1SetTxOriginalCallerID");
#endif

    return -1;
};

//add by JK Shi for 设置原主叫号码, end


//add for 大连天信-接收用户自定义主叫号码, 2006-11-21, begin
int DSS1GetUserCallerId(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszCallerId)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1GetUserCallerId(nLinkerNo, nCircuitNo, pszCallerId);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetUserCallerId");
#endif

    return -1;
}

//add for 大连天信-接收用户自定义主叫号码, 2006-11-21, end

//add by JKS for 万腾-得到号码类型 2007.12.10, 0
int DSS1SetNumType(int nUserOrNet, int nLinkerNo, int nCircuitNo, int nNumClass, int nNumType)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1SetNumType(nLinkerNo, nCircuitNo, nNumClass, nNumType);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1SetNumType");
#endif

    return -1;
};

int DSS1GetNumType(int nUserOrNet, int nLinkerNo, int nCircuitNo, int nNumClass, int* pNumType)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1GetNumType(nLinkerNo, nCircuitNo, nNumClass, pNumType);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetNumType");
#endif

    return -1;
};

//add by JKS for 万腾-得到号码类型 2007.12.10, 1


//add by JK for 强讯-计费 2007.12.10
int DSS1SetCharge(int nUserOrNet, int nLinkerNo, int nCircuitNo, int ChargeFlag)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1SetCharge(nLinkerNo, nCircuitNo, ChargeFlag);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1SetCharge");
#endif

    return -1;
};

//add by JK for 强讯-计费 2007.12.10
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
int DSS1SetLogEnable(int nUserOrNet, int nLogEnable,int nLogCreatMode)
{
	//if(nUserOrNet==0 || nUserOrNet==1 )//modify by yy for SC-5966.
	if (ISDN_nUserSideMaxLink)
	{
		return DSS1_dll[USER_SIDE].DSS1SetLogEnable(nLogEnable, nLogCreatMode);
	}
	else if(ISDN_nNetSideMaxLink)
	{
		return DSS1_dll[NET_SIDE].DSS1SetLogEnable(nLogEnable, nLogCreatMode);
	}
#ifdef _DEBUG
	OutputDebugString("ERROR! nUserOrNet Invalid.DSS1SetLogEnable");
#endif
	return -1;
};

int DSS1SetLogAttribute(int nUserOrNet, int nLogCreatPeriod,int nLogMaxKeep,int nLogMaxPeriod,LPCSTR pLogFilePath)
{
	//if(nUserOrNet==0 || nUserOrNet==1 )//modify by yy for SC-5966.
	if (ISDN_nUserSideMaxLink)
	{
		return DSS1_dll[USER_SIDE].DSS1SetLogAttribute( nLogCreatPeriod, nLogMaxKeep, nLogMaxPeriod,pLogFilePath);
	}
	else if(ISDN_nNetSideMaxLink)
	{
		return DSS1_dll[NET_SIDE].DSS1SetLogAttribute( nLogCreatPeriod, nLogMaxKeep, nLogMaxPeriod,pLogFilePath);
	}		
#ifdef _DEBUG
	OutputDebugString("ERROR! nUserOrNet Invalid.DSS1SetLogAttribute");
#endif
	return -1;
};
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
// +++start+++ added by yy for SC-3602, 2009.12.01
void DSS1SetMaxWaitAutoDialAnswerTime(WORD wSeconds)
{
	if (ISDN_nUserSideMaxLink)
	{
		DSS1_dll[USER_SIDE].DSS1SetMaxWaitAutoDialAnswerTime(wSeconds);
	}
	else if(ISDN_nNetSideMaxLink)
	{
		DSS1_dll[NET_SIDE].DSS1SetMaxWaitAutoDialAnswerTime(wSeconds);
	}
}
// +++end+++ added by yy for SC-3602, 2009.12.01

//+++start+++	added by wangfeng for sc-5268, 2010.09.07
int DSS1GetRedirReason(int nUserOrNet, int nLinkerNo, int nCircuitNo)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1GetRedirReason(nLinkerNo, nCircuitNo);

#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetRedirReason");
#endif

    return -1;
}

int DSS1GetRedirectNum(int nUserOrNet, int nLinkerNo, int nCircuitNo, LPSTR szRedirectNum)
{
    if (nUserOrNet == 0 || nUserOrNet == 1)
        return DSS1_dll[nUserOrNet].DSS1GetRedirectNum(nLinkerNo, nCircuitNo, szRedirectNum);
	
#ifdef _DEBUG
    OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetRedirectNum");
#endif
	
    return -1;
}
//+++ end +++	added by wangfeng for sc-5268, 2010.09.07



//add by JK for for sc-3041, obtain user-user information, 3-6-09
int DSS1GetUserInfo(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszUUI)
{
	if(nUserOrNet==0 || nUserOrNet==1 )
		return DSS1_dll[nUserOrNet].DSS1GetUserInfo(nLinkerNo, nCircuitNo, pszUUI);
#ifdef _DEBUG
	OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetUserInfo");
#endif
	return -1;
}

//+++start+++	added by sh for 获取PROGRESS消息, 2008-03-27
int DSS1GetProgressMsg(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pbMsg)
{
	if(nUserOrNet==0 || nUserOrNet==1 )
		return DSS1_dll[nUserOrNet].DSS1GetProgressMsg(nLinkerNo, nCircuitNo, pbMsg);
#ifdef _DEBUG
	OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetProgressMsg");
#endif
	return -1;
}
//+++ end +++	added by sh for 获取PROGRESS消息, 2008-03-27

int DSS1SetUserInfo(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszUUI,WORD wLen)
{
	if(nUserOrNet==0 || nUserOrNet==1 )
		return DSS1_dll[nUserOrNet].DSS1SetUserInfo(nLinkerNo, nCircuitNo, pszUUI,wLen);
	OutputDebugString("ERROR! nUserOrNet Invalid.DSS1SetUserInfo");
	return -1;
}

BOOL CloseISDNApi()
{
    bOpenISDNApi = FALSE;
    return TRUE;
}

BOOL OpenISDNApi()
{
    bOpenISDNApi = TRUE;
    return TRUE;
}

BOOL ISDNApiIsOpen()
{
    if (!bOpenISDNApi)
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        //---------------------------
        wsprintf(szSsmErrMsg, "Error: Operation not supported because ISDNApi has not open!");
    }

    return bOpenISDNApi;
}

//modify by yy for SC-5855
// Function name : ChToLinker
// Description     : Transfer App Ch to DSS1 Linker
// Return type  : int -1: failed.   else succeed
// Argument         : int nUserOrNet
// Argument         : int ch
int ChToLinker(int nUserOrNet, int ch)
{
    int nDSS1LinkerNo = -1;

    //added by ouyang for spy,2003.7.28
    if (Board[PcmInfo[pAppCh[ch].nLogicPcm].nBId].bRunAsSpy) return -1;


    switch (nUserOrNet)
    {
    case USER_SIDE:
        nDSS1LinkerNo = PcmInfo[pAppCh[ch].nLogicPcm ].nDSS1LinkId;
        break;
    case NET_SIDE:
        nDSS1LinkerNo = PcmInfo[pAppCh[ch].nLogicPcm ].nDSS1LinkId;
        break;
    }

    return nDSS1LinkerNo;

}

//void ISDNCallProcInit(PCH_INFO pCh) //masked by wangjiang for cPCI 2003.4.23
void ISDNCallProcInit(PCH_INFO pCh, BOOL bFirstTime)  //add by wangjiang for cPCI 2003.4.23
{
    PCALL_OP pCall = pCh->pCallOp;
	//modify by yy for SC-5855
	int nUserOrNet;
	

	if (pCh->nHwChType == ISDN_USER_CH)
		nUserOrNet = USER_SIDE;
	else if (pCh->nHwChType == ISDN_NET_CH)
		nUserOrNet = NET_SIDE;
		
    //EnableRxDtmf(pCh, TRUE);
    EnableRxDtmf(pCh, pCh->ucAlwaysRxDtmf);
    ClearRxDtmfBuf(pCh);

    pCall->wCallStep = S_CALL_UNAVAILABLE;
    pCall->dwTimeCnt = 0;
    pCall->nHangupReason = 0;

    if (bFirstTime) //add by wangjiang for cPCI 2003.4.23
    {
        lstrcpy(pCall->szAutoDialSubAddr, "");
        lstrcpy(pCall->szTxCallerIdBuf , ISDNCfg.szCalloutCallerIdPcm[pAppCh[pCh->nAppCh].nLogicPcm]); //modify by yy for SC-5855
    } //add by wangjiang for cPCI 2003.4.23

// pCall->nAutoCallType = DSS1GetCircuitAttribute(USER_SIDE, nlink, ncircuit);
}


//void ISDNNetCallProcInit(PCH_INFO pCh) //masked by wangjiang for cPCI 2003.4.23
void ISDNNetCallProcInit(PCH_INFO pCh, BOOL bFirstTime) //add by wangjiang for cPCI 2003.4.23
{
    PCALL_OP pCall = pCh->pCallOp;
	//modify by yy for SC-5855
	int nUserOrNet;
	
	if (pCh->nHwChType == ISDN_USER_CH)
		nUserOrNet = USER_SIDE;
	else if (pCh->nHwChType == ISDN_NET_CH)
		nUserOrNet = NET_SIDE;

    //EnableRxDtmf(pCh, TRUE);
    EnableRxDtmf(pCh, pCh->ucAlwaysRxDtmf);
    ClearRxDtmfBuf(pCh);

    pCall->wCallStep = S_CALL_UNAVAILABLE;
    pCall->dwTimeCnt = 0;
    pCall->nHangupReason = 0;

    if (bFirstTime) //add by wangjiang for cPCI 2003.4.23
    {
        lstrcpy(pCall->szAutoDialSubAddr, "");
        lstrcpy(pCall->szTxCallerIdBuf , ISDNCfg.szCalloutCallerIdPcm[pAppCh[pCh->nAppCh].nLogicPcm]); //modify by yy for SC-5855
    } //add by wangjiang for cPCI 2003.4.23
}


////+++Start+++ added by xxj for OS-2863 指定通道区间搜索空闲呼出通道 2012.11.06
// Function name :	ChToCic
// Description :	Transfer App Ch to logic cic
// Return type :	int -1: failed.   else succeed
// Argument :		int nUserOrNet
// Argument :		int ch
int ChToCic(int nUserOrNet, int ch)
{
	int nDSS1CicNo = -1;
	
	//added by ouyang for spy,2003.7.28
	if (Board[PcmInfo[pAppCh[ch].nLogicPcm].nBId].bRunAsSpy) return -1;
	
	
	switch (nUserOrNet)
	{
	case USER_SIDE:
		nDSS1CicNo = pAppCh[ch].nTs;
		break;
	case NET_SIDE:
		nDSS1CicNo = pAppCh[ch].nTs;
		break;
	}
	
	return nDSS1CicNo;
}
//+++End+++ added by xxj for OS-2863 指定通道区间搜索空闲呼出通道 2012.11.06

UINT ISDNSearchSectionCh(int nUserOrNet, int nChFrom, int nChTo, PCHSEARCH pChSection, int nMaxChSection)
{
	int nCh = 0;
	int nPcmFrom = 0, nPcmTo = 0;
	int nTsFrom = 0, nTsTo = 0;
	int nChStart = 0, nChEnd = 0;
	BOOL bFoundStartCh = FALSE, bFoundEndCh = FALSE;
	int nChSecIndex = 0;
	
	if (nChFrom >= Cfg.nMaxAppCh ||
		nChTo >= Cfg.nMaxAppCh)
	{
		return -1;
	}
	nChStart = nChFrom;
	//在区间[nChFrom, nChTo]中搜寻所有满足nUserOrNet条件的ISDN通道区间
	do 
	{		
		for(nCh = nChStart; nCh <= nChTo; nCh++) //搜寻开始通道
		{
			PCH_INFO pChTemp = &Board[pAppCh[nCh].nBId].pCh[pAppCh[nCh].nBCh];
			
			if(pChTemp->nHwChType == (nUserOrNet ? ISDN_NET_CH : ISDN_USER_CH))
			{
				bFoundStartCh = TRUE;
				nChStart = nCh;
				break;
			}
		}
		if (bFoundStartCh) //搜寻到开始通道
		{	
			bFoundStartCh = FALSE;		
			for(nCh = nChStart; nCh <= nChTo; nCh++) //搜寻结束通道
			{
				PCH_INFO pChTemp = &Board[pAppCh[nCh].nBId].pCh[pAppCh[nCh].nBCh];
				if(pChTemp->nHwChType == (nUserOrNet ? ISDN_NET_CH : ISDN_USER_CH))
				{
					bFoundEndCh = TRUE;
					nChEnd = nCh;
					continue;
				}
				else
				{			
					break;
				}
			}
			
			if (bFoundEndCh) //搜寻到结束通道
			{					
				bFoundEndCh = FALSE;
				nPcmFrom = ChToLinker(nUserOrNet, nChStart);
				nPcmTo = ChToLinker(nUserOrNet, nChEnd);
				nTsFrom = ChToCic(nUserOrNet, nChStart);
				nTsTo = ChToCic(nUserOrNet, nChEnd);
				
				pChSection[nChSecIndex].nPcmFrom = nPcmFrom;
				pChSection[nChSecIndex].nPcmTo	= nPcmTo;
				pChSection[nChSecIndex].nTsFrom	= nTsFrom;
				pChSection[nChSecIndex].nTsTo	= nTsTo;
				++nChSecIndex;
			}
		}
		
		nChStart = nCh; //准备下一轮搜索
		
	} while(nChStart <= nChTo && nChEnd <= nChTo && nChSecIndex < nMaxChSection);
	
	return nChSecIndex;
}



// Function name : ValidateDSS1Result
// Description     : Check the Result after Call the DSS1 Functions
// Return type  :
// Argument         : int nUserOrNet
// Argument         : int nResult
BOOL ValidateDSS1Result(int nUserOrNet, int nResult)
{
    if (nResult != -1)
        return TRUE;

    DSS1GetLastErrMsg(nUserOrNet, (PUCHAR) szSsmErrMsg);

    wErrorCode = C_ERROR_SYSTEM ;

    return FALSE;

}

// Function name : ISDNPickup
// Description     : Pick up the ch
// Return type  : int , if -1 failed , if 0 success
// Argument         : int nUserOrNet
// Argument         : int ch
int ISDNPickup(int nUserOrNet, int ch)
{
    int  nResult = -1;
    int  nDSS1LinkerNo;
    int  nState;
    int  nChAttribute;
    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
    PCALL_OP p = pCh->pCallOp;
    

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wErrorCode = C_ERROR_SYSTEM ;
        wsprintf(szSsmErrMsg, "ISDN Pick up meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nState = DSS1GetChStat(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nState))
        return -1;

    nChAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nChAttribute))
        return -1;
    else if (nChAttribute == ISDN_CALL_IN_CH)
    {
//		if(nUserOrNet == USER_SIDE)		//user & net projects 2in1
        {
            switch (nState)
            {
			case S_ISDN_IN_CALL_PROCEEDING:	//confirm call in request, please pick up
			case S_CALL_RINGING:			//send alerting signal, please pick up
                nResult = DSS1PickUp(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);
                break;
            default:
            {
                wErrorCode = C_ERROR_OP_UNOPENED;
                wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
                return -1;
            }
            }
        }
/*			//user & net projects 2in1

        else if (nUserOrNet == NET_SIDE)
        {
            switch (nState)
            {
            case 9:  //DSS1_STATE_CALLIN_PLS_ALERT: //confirm call in request, please pick up
            case 10: //DSS1_STATE_PLS_PICKUP:   //send alerting signal, please pick up
                nResult = DSS1PickUp(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);
                break;
            default:
            {
                wErrorCode = C_ERROR_OP_UNOPENED;
                wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
                return -1;
            }
            }
        }
*/
    }
    else if (nChAttribute == ISDN_CALL_OUT_CH)
    {
		if (nState == S_CALL_STANDBY ||
			nState == S_CALL_LOCKED)	//stand by
            nResult = DSS1PickUp(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);
        else
        {
            wErrorCode = C_ERROR_OP_UNOPENED;
            wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
            return -1;
        }
    }
    else if (nChAttribute == ISDN_CALL_INOUT_CH)
    {
//		if(nUserOrNet == USER_SIDE)			//user & net projects 2in1
        {
            switch (nState)
            {
			case S_CALL_STANDBY:
			case S_ISDN_IN_CALL_PROCEEDING:
			case S_CALL_RINGING:
			case S_CALL_LOCKED:
                nResult = DSS1PickUp(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);
                break;
            default:
            {
                wErrorCode = C_ERROR_OP_UNOPENED;
                wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
                return -1;
            }
            }
        }

/*			//user & net projects 2in1

        else if (nUserOrNet == NET_SIDE)
        {
            switch (nState)
            {
            case DSS1_STATE_STANDBY:
            case 9:  //DSS1_STATE_CALLIN_PLS_ALERT: //confirm call in request, please pick up
            case 10: //DSS1_STATE_PLS_PICKUP:   //send alerting signal, please pick up
                nResult = DSS1PickUp(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);
                break;
            default:
            {
                wErrorCode = C_ERROR_OP_UNOPENED;
                wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
                return -1;
            }
            }
        }
*/

    }

    if (nResult == -1)
    {
        wErrorCode = C_ERROR_SYSTEM ;
        DSS1GetLastErrMsg(nUserOrNet, (PUCHAR) szSsmErrMsg);
    }
    return nResult;
}



// Function name : ISDNHangup
// Description     :
// Return type  : int if -1 failed , if 0 success
// Argument         : int nUserOrNet
// Argument         : int ch
int ISDNHangup(int nUserOrNet, int ch)
{
    int  nDSS1LinkerNo;
    int  nReason ;
    int  nResult;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
    PCALL_OP p = pCh->pCallOp;

    nReason = p->nHangupReason ;

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);
	
	if (nDSS1LinkerNo != -1)
        nResult = DSS1HangUp(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, nReason);
    else
    {
        wErrorCode = C_ERROR_SYSTEM ;
        wsprintf(szSsmErrMsg, "ISDN Hang up meet invalid parameter, ch = %d", ch);
        return -1;
    }

    if (nResult == -1)
    {
        wErrorCode = C_ERROR_SYSTEM ;
        DSS1GetLastErrMsg(nUserOrNet, (PUCHAR) szSsmErrMsg);
    }
    else
    {
        ClearRxDtmfBuf(pCh);
    }

    if (pCh->pCallOp->wCallStep != S_CALL_PENDING)
    {
        if (!pCh->ucAlwaysRxDtmf) EnableRxDtmf(pCh, FALSE);

        if (!pCh->ucAlwaysDetectBI) SetDetectBargeIn(pCh, FALSE);
    }

    //add by wangjiang for ISDN ToneAnalyze 2003.6.4---begin
    if (pCh->bEnOpTA)
    {
        ClearToneAnalyzeResult(pCh);
        CloseToneAnalyze(pCh, NULL);
    }

    //add by wangjiang for ISDN ToneAnalyze 2003.6.4---end

    return nResult;
}



// Function name : ISDNHangupEx, Hang up with reason
// Description     : int
// Return type  : int  if -1 failed , if 0 success
// Argument         : int nUserOrNet
// Argument         : int ch
// Argument         : int nReason 0: normal hang up. 1: user is busy. 2: empty callerId. 3: refuse this call
int ISDNSetHangupRzn(PCH_INFO pCh, int nReason)
{
    switch (nReason)
    {
    case 0:
    case 1:
    case 2:
    case 3:
    case 16:
    case 17:
    case 18:
    case 21:
    case 26:
        pCh->pCallOp->nHangupReason = nReason;
        break;
    default:
		pCh->pCallOp->nHangupReason = nReason;
		break;
    }

    return 0;
}

int SS1SetHangupRzn(PCH_INFO pCh, int nReason)
{
    switch (nReason)
    {
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
	pCh->pCallOp->nHangupReason = nReason;
	break;
    default:
	 pCh->pCallOp->nHangupReason = 4;	
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Invalid SS1 Hangup Reason, ch = %d", pCh->nAppCh);
        return -1;
    }

    return 0;
}
// Function name : ISDNSearchIdleCalloutCh
// Description     : find a idle ch in the isdn chs
// Return type  : int if >=0 idle ch ; if -1 failed
// Argument         : int nUserOrNet
// int nSearchPcm -1 表示在全部pcm中搜索. 其他值表示在指定pcm中搜索. 这个searchpcm是逻辑pcm号.
//int ISDNSearchIdleCalloutCh(int nUserOrNet,DWORD dwSearchPcm)//masked by xxj for OS-2863 指定通道区间搜索空闲呼出通道 2012.11.06
int ISDNSearchIdleCalloutCh(int nUserOrNet,DWORD dwSearchPcm, int nSearchMode)//added by xxj for OS-2863 指定通道区间搜索空闲呼出通道 2012.11.06
{
    int   nPcm, k;
    int   nTs;
    int   nSingal;
    PCH_INFO pCh;
    PPCM_INFO p;
	int nPcmFrom = 0, nPcmTo = 0;
	int nTsFrom = 0, nTsTo = 0;
	int nChFrom = 0, nChTo = 0;
	int nChSecIndex = 0;
	int nChSecCnt = 0;
	CHSEARCH ChSection[MAX_CHSECTION];

    if (nUserOrNet == USER_SIDE)  nSingal = SSX_ISDN;
    else if (nUserOrNet == NET_SIDE) nSingal = SSX_ISDN_NET;
    else
    {
        wErrorCode = C_ERROR_IdleChNotFound;
        wsprintf(szSsmErrMsg, "Can not find Idle ISDN Ch!");
        return -1;
    }


    if ((ISDNCfg.nUseISDNMode == 2 || nUserOrNet == ISDNCfg.nUseISDNMode))
    {
		//if (dwSearchPcm == 0xffffffff)	//搜索全部pcm //masked by xxj for OS-2863 指定通道区间搜索空闲呼出通道 2012.11.06
		if (nSearchMode == SEARCH_ALLPCM)//added by xxj for OS-2863 指定通道区间搜索空闲呼出通道 2012.11.06
		{
			nPcm = 0;
			nTs = -1;

			while ((nTs = DSS1SearchNextIdleCallOutCircuit(nUserOrNet, nTs, &nPcm, FALSE)) > 0)
			{
				for (k = 0; k < nMaxPcm; k++)
				{
					if (PcmInfo[k].nState != PCM_USABLE) continue;

					if (PcmInfo[k].nSSx == nSingal && PcmInfo[k].nDSS1LinkId == nPcm)
					{
						p = &PcmInfo[k];
						pCh = &(Board[p->nBId].pCh[p->nBCh[nTs]]);

						if (!ValidateAppCh(pCh->nAppCh)) break; //modified by jyp for SC-1192, 2008-8-12

						return pCh->nAppCh;
#if 0	
						//add by JK for 亿邦-摘机时可以得到通道 2007.12.10, 0
						nDSS1LinkerNo = ChToLinker(nUserOrNet, pCh->nAppCh);

						if (nDSS1LinkerNo == -1) return -1;

						nState = DSS1GetChStat(nUserOrNet, nDSS1LinkerNo, pAppCh[pCh->nAppCh].nTs);

						if ((nState == DSS1_STATE_STANDBY) ||
								(nState == 18) && (nUserOrNet == USER_SIDE) ||  //user-s pickup
								(nState == 13) && (nUserOrNet == NET_SIDE))  //net-s pickup
								return pCh->nAppCh;
						else
							return -1;

						//add by JK for 亿邦-摘机时可以得到通道 2007.12.10, 1
#endif
					}
				}
			}
        }
		else if (nSearchMode == SEARCH_CHSECTION) //搜索指定通道区间
		{
			nChFrom = dwSearchPcm & 0xFFFF;
			nChTo = dwSearchPcm>>16 & 0xFFFF;
			
			nChSecCnt = ISDNSearchSectionCh(nUserOrNet, nChFrom, nChTo, ChSection, MAX_CHSECTION);
			if (nChSecCnt == -1)
			{
				wErrorCode = C_ERROR_INVALID_APPCH;
				wsprintf(szSsmErrMsg, "Invalidate channel parameter!");
				return -1;
			}

			for (nChSecIndex = 0; nChSecIndex != nChSecCnt; ++nChSecIndex)
			{
				nPcmFrom = ChSection[nChSecIndex].nPcmFrom;
				nPcmTo	 = ChSection[nChSecIndex].nPcmTo;
				nTsFrom	 = ChSection[nChSecIndex].nTsFrom;
				nTsTo	 = ChSection[nChSecIndex].nTsTo;
				
				while ((nTsFrom = DSS1SearchNextIdleCallOutCircuitA(nUserOrNet, nTsFrom, nTsTo, &nPcmFrom, nPcmTo)) > 0)
				{
					for (k = 0; k < nMaxPcm; k++)
					{
						if (PcmInfo[k].nState != PCM_USABLE) continue;
						
						if (PcmInfo[k].nSSx == nSingal && PcmInfo[k].nDSS1LinkId == nPcmFrom)
						{
							p = &PcmInfo[k];
							pCh = &(Board[p->nBId].pCh[p->nBCh[nTsFrom]]);
							
							if (!ValidateAppCh(pCh->nAppCh)) break; //modified by jyp for SC-1192, 2008-8-12
							
							return pCh->nAppCh;
						}
					} //End of for (k = 0 ...
				} //End of While((nTsFrom = ...
			} //End of for(nChSecIndex = 0 ...
		} //End of else if (nSearchMode ...
		else if(SEARCH_SPECIFIEDPCM == nSearchMode)
		{
			int nTs  = -1;
			int nPcm = PcmInfo[dwSearchPcm].nDSS1LinkId;
			if (PcmInfo[dwSearchPcm].nState != PCM_USABLE) return -1;


			if (PcmInfo[dwSearchPcm].nSSx == nSingal)
			{
				if ((nTs = DSS1SearchNextIdleCallOutCircuit(nUserOrNet, nTs, &nPcm, TRUE)) < 0)
				{
					return -1;
				}

				p = &PcmInfo[dwSearchPcm];
				pCh = &(Board[p->nBId].pCh[p->nBCh[nTs]]);
					
				if (!ValidateAppCh(pCh->nAppCh)) return -1; //modified by jyp for SC-1192, 2008-8-12
					
				return pCh->nAppCh;

			}
		}

	}
	



    wErrorCode = C_ERROR_IdleChNotFound;

    wsprintf(szSsmErrMsg, "Can not find Idle ISDN Ch!");
    return -1;
}



// Function name : ISDNSetDialAddr
// Description     : Set ISDN Auto Dial Sub Address, can not used by call in ch
// Return type  : -1 : failed .   0 : succeed
// Argument         : int nUserOrNet
// Argument         : PCH_INFO pCh
// Argument         : LPSTR lpSubAddress
int ISDNSetDialAddr(int nUserOrNet, int ch, LPCSTR lpSubAddress,UCHAR ucSubAddressLen)
{
    PCALL_OP p;
    PCH_INFO pCh;

    int  nDSS1LinkerNo ;
    int  nChAttribute ;
    int  nlength = lstrlen(lpSubAddress);


    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
    p = pCh->pCallOp ;

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wErrorCode = C_ERROR_SYSTEM ;
        wsprintf(szSsmErrMsg, "ISDN Set Dial Address meet invalid parameter, ch = %d", ch);
        return -1;
    }

    if (nlength > 20)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Sub Address must no more than 20 chars");
        return -1;
    }

    nChAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nChAttribute))
        return -1;
    else if (nChAttribute == ISDN_CALL_IN_CH)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
        return -1;
    }
    else if (nChAttribute == ISDN_CALL_OUT_CH || nChAttribute == ISDN_CALL_INOUT_CH)
    {
		if (ucSubAddressLen == 0)
		{
			lstrcpy(p->szAutoDialSubAddr, lpSubAddress);
			p->ucAutoDialSubAddressLen=0;
		}
		else
		{
			memcpy(p->szAutoDialSubAddr,lpSubAddress,ucSubAddressLen);
			p->ucAutoDialSubAddressLen=ucSubAddressLen;
		}

        return 0;
    }

    wErrorCode = C_ERROR_SYSTEM;

    wsprintf(szSsmErrMsg, "Error! Invalid Ch Attribute, ch = %d", ch);
    return -1;
}


// Function name : ISDNAutoDial
// Description     :
// Return type  : -1 failed, 0 succeed
// Argument         : int nUserOrNet
// Argument         : int ch
// Argument         : LPSTR szPhoNum, no more than 20 chars
int ISDNAutoDial(int nUserOrNet, int ch , LPCSTR szPhoNum)
{
    int  nDSS1LinkerNo;
    int  nResult = -1;
    char szPhoSubAddr[21];
    int  nChAttribute;
    int  nState;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
    PCALL_OP p = pCh->pCallOp;

    if (lstrlen(szPhoNum) > 30)//modified by yy for SC-3844, 2009.12.01
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "ISDN auto dial phone No. must no more than 30");//modified by yy for SC-3844, 2009.12.01
        return -1;
    }

	if (p->ucAutoDialSubAddressLen == 0)
	{
		lstrcpy(szPhoSubAddr, p->szAutoDialSubAddr);
	}
	else
	{
		memcpy(szPhoSubAddr,p->szAutoDialSubAddr,p->ucAutoDialSubAddressLen);
	}

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wErrorCode = C_ERROR_SYSTEM;
        wsprintf(szSsmErrMsg, "ISDN auto dial meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nState = DSS1GetChStat(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nState))
        return -1;

    nChAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nChAttribute))
        return -1;
    else if (nChAttribute == ISDN_CALL_IN_CH)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
        return -1;
    }
    else if (nChAttribute == ISDN_CALL_OUT_CH || nChAttribute == ISDN_CALL_INOUT_CH)
    {
//		if(nUserOrNet == USER_SIDE)		//user & net projects 2in1
        {
            DSS1SetTxCallerId(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) p->szTxCallerIdBuf);

            switch (nState)
            {
			case S_CALL_PICKUPED:
			case  S_CALL_LOCKED:			//add by JK for sc-4198
                //masked by wangjiang 2002.11.27
                //case DSS1_STATE_BLOCK: //add by wangjiang 2002.11.19 用于在调用 SearchIdleCallOutCh 之后。
                nResult = DSS1AutoDial(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) szPhoNum, (PUCHAR) szPhoSubAddr,p->ucAutoDialSubAddressLen);

                if (nResult == -1)
                {
                    wErrorCode = C_ERROR_SYSTEM;
                    DSS1GetLastErrMsg(nUserOrNet, (PUCHAR) szSsmErrMsg);
                }

                return nResult;
			case S_CALL_STANDBY:	//stand by
#if 0
                nResult = DSS1PickUp(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

                if (!ValidateDSS1Result(nUserOrNet, nResult))
                    return -1;
#endif
                nResult = DSS1AutoDial(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) szPhoNum, (PUCHAR) szPhoSubAddr,p->ucAutoDialSubAddressLen);

                if (nResult == -1)
                {
                    wErrorCode = C_ERROR_SYSTEM;
                    DSS1GetLastErrMsg(nUserOrNet, (PUCHAR) szSsmErrMsg);
                }

                return nResult;

            default:
                wErrorCode = C_ERROR_OP_UNOPENED;
                wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
                return -1;
            }
        }

/*		//user & net projects 2in1

        else if (nUserOrNet == NET_SIDE)
        {
            DSS1SetTxCallerId(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR)  p->szTxCallerIdBuf);

            switch (nState)
            {
            case  13: //DSS1_STATE_PICKUP:
                nResult = DSS1AutoDial(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) szPhoNum, (PUCHAR) szPhoSubAddr);

                if (nResult == -1)
                {
                    wErrorCode = C_ERROR_SYSTEM;
                    DSS1GetLastErrMsg(nUserOrNet, (PUCHAR) szSsmErrMsg);
                }

                return nResult;

            case 0: //DSS1_STATE_STANDBY: //stand by
                nResult = DSS1PickUp(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

                if (!ValidateDSS1Result(nUserOrNet, nResult))
                    return -1;

                nResult = DSS1AutoDial(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) szPhoNum, (PUCHAR) szPhoSubAddr);

                if (nResult == -1)
                {
                    wErrorCode = C_ERROR_SYSTEM;
                    DSS1GetLastErrMsg(nUserOrNet, (PUCHAR) szSsmErrMsg);
                }

                return nResult;

            default:
                wErrorCode = C_ERROR_OP_UNOPENED;
                wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
                return -1;
            }
        }
*/
    }

    wErrorCode = C_ERROR_SYSTEM;

    wsprintf(szSsmErrMsg, "Error! Invalid Ch Attribute, ch = %d", ch);
    return -1;
}

int ISDNSetSyslogLevel(int nLogLevel)
{
	int nUserOrNet;
	PCH_INFO pCh = &Board[pAppCh[SGW_IP_CH_NUM].nBId].pCh[pAppCh[SGW_IP_CH_NUM].nBCh];
	if (pCh->nHwChType == ISDN_USER_CH)
	{
		nUserOrNet = USER_SIDE;
	}
	else if (pCh->nHwChType == ISDN_NET_CH)
	{
		nUserOrNet = NET_SIDE;
	}
	else
	{
		return -1;
	}
	return DSS1SetSyslogLevel(nUserOrNet,nLogLevel);
}


// Function name : ISDNAppendPhoNum
// Description     :
// Return type  : -1 failed.   0 succeed
// Argument         : int nUserOrNet
// Argument         : int ch
// Argument         : LPSTR szPhoNum, no more than 21 chars
int ISDNAppendPhoNum(int nUserOrNet, int ch, LPCSTR szPhoNum)
{
    int  nDSS1LinkerNo;
    int  nResult = -1;
    int  nChAttribute;
    int  nState;

    if (lstrlen(szPhoNum) > 20)
    {
        wsprintf(szSsmErrMsg, "ISDN Append phone No. must no more than 20");
        return -1;
    }

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Append phone No. meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nState = DSS1GetChStat(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nState))
        return -1;

    nChAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nChAttribute))
        return -1;
    else if (nChAttribute == ISDN_CALL_IN_CH)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
        return -1;
    }
    else if (nChAttribute == ISDN_CALL_OUT_CH || nChAttribute == ISDN_CALL_INOUT_CH)
    {
//		if(nUserOrNet == USER_SIDE)		//user & net projects 2in1
        {
            switch (nState)
            {
            case S_ISDN_OUT_PLS_APPEND_NO: //please append phone No.
            case S_ISDN_OUT_WAIT_NET_RESPONSE: //add by wangjiang 2002.7.19
                nResult = DSS1AppendPhoNum(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) szPhoNum);

                if (nResult == -1)
                    DSS1GetLastErrMsg(nUserOrNet, (PUCHAR) szSsmErrMsg);

                return nResult;

            default:
                wErrorCode = C_ERROR_OP_UNOPENED;

                wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);

                return -1;
            }
        }

/*		//user & net projects 2in1

        else if (nUserOrNet == NET_SIDE)
        {
            switch (nState)
            {
            case 3: //please append phone No.
                nResult = DSS1AppendPhoNum(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) szPhoNum);

                if (nResult == -1)
                    DSS1GetLastErrMsg(nUserOrNet, (PUCHAR) szSsmErrMsg);

                return nResult;

            default:
                wErrorCode = C_ERROR_OP_UNOPENED;

                wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);

                return -1;
            }
        }
*/
    }

    wsprintf(szSsmErrMsg, "Error! Invalid Ch Attribute, ch = %d", ch);

    return -1;
}


// +++BEGIN+++ added by xxb,for 事件驱动,2004.05.14
void IsdnToNextStep(PCH_INFO pCh, int nNewStep)
{
    PCALL_OP p = pCh->pCallOp;
    DWORD dw = p->wCallStep;

    if (p->wCallStep != nNewStep)
    {
		if (nNewStep == S_CALL_STANDBY)
		{
			if (Cfg.bAutoClearCallerIdBufOnHangup)
			{
				p->nRxPhoNumPos = 0;
				p->nRx1stPhoNumPos = 0;
				p->nRxCallerIdLen = 0; //ClearCallerId
				p->nRxCallerIdLenEx = 0; //ClearCallerIdEx
			}
		}
		
        dw <<= 16;
        p->dwTimeCnt = 0L;
        p->wCallStep = nNewStep;

		pCh->BargeInOp.bIsNoSound=FALSE;
        pCh->BargeInOp.dwNoSoundCnt=0L;

        dw |= p->wCallStep;

        if (NO_EVENT != nEventWorkMode)
        {
            EventFilter(E_CHG_ChState, pCh->nAppCh, dw);
        }

		//Add for E Card
		if (pCh->AdpFltrOp.bIsECard)
		{
			if (nNewStep == S_CALL_TALKING /*|| nNewStep == S_CALL_PICKUPED*/)	//进行回波操作
			{
				if (pCh->AdpFltrOp.bAdaptiveFilterCfgValue	//配置项为开启回波
					&& (!pCh->AdpFltrOp.bTalkWithFax)		//此时没有与传真通道相连
					)
				{
					SetAdaptiveFilter(pCh,TRUE);		//开启回波，内部会管理回波的真实状态。
				}		
			}
			else if (nNewStep == S_CALL_STANDBY)	//空闲
			{
				if (pCh->AdpFltrOp.bAdaptiveFilterCfgValue)	//配置项为开启回波
				{
					SetAdaptiveFilter(pCh,FALSE);		//关闭回波，内部会管理回波的真实状态。
				}
			}
		}
		//End add for E Card
    }
}// +++END+++ added by xxb,for 事件驱动,2004.05.14

int ISDNGetPhoNumStr(int nUserOrNet, int ch, LPSTR pszPhoNum);


int ISDNGetChStateKeepTime(int nUserOrNet, int ch)
{
    int  nDSS1LinkerNo;
    int  nResult;
    int  nState = 0;

    PCH_INFO pCh ;
    CALL_OP * p ;

    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
    p = pCh->pCallOp ;

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Get Channel State Keep Time meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nState = DSS1GetChStat(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nState))
        return -1;

//	if(nUserOrNet == USER_SIDE )		//user & net projects 2in1
    {
        switch (nState)
        {
        case S_CALL_TALKING:	//SC-3997
            nResult = DSS1GetCircuitStateKeepTime(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

            if (!ValidateDSS1Result(nUserOrNet, nResult))
                return -1;

            break;

        case S_CALL_RINGING:	//SC-3997
            nResult = DSS1GetCircuitStateKeepTime(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

            if (!ValidateDSS1Result(nUserOrNet, nResult))
                return -1;

            break;

        case S_CALL_WAIT_REMOTE_PICKUP: //SC-3997
            nResult = DSS1GetCircuitStateKeepTime(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

            if (!ValidateDSS1Result(nUserOrNet, nResult))
                return -1;

            nResult += p->dwTimeCnt ;

            break;

        case S_CALL_PENDING:
            nResult = DSS1GetCircuitStateKeepTime(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

            if (!ValidateDSS1Result(nUserOrNet, nResult))
                return -1;

            nResult += p->dwTimeCnt ;

            break;

        default:
            nResult = DSS1GetCircuitStateKeepTime(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

            if (!ValidateDSS1Result(nUserOrNet, nResult))
                return -1;

            //wErrorCode = C_ERROR_OP_UNOPENED;
            //wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
            //nResult = -1;
        }
    }

/*		//user & net projects 2in1

    else if (nUserOrNet == NET_SIDE)
    {
        switch (nState)
        {
        case 11: //DSS1_STATE_TALKING:
            nResult = DSS1GetCircuitStateKeepTime(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

            if (!ValidateDSS1Result(nUserOrNet, nResult))
                return -1;

            break;

        case 10: //DSS1_STATE_PLS_PICKUP:
            nResult = DSS1GetCircuitStateKeepTime(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

            if (!ValidateDSS1Result(nUserOrNet, nResult))
                return -1;

            break;

        case 4:  //等待被叫用户提醒/摘机
        case 5:  //等待被叫用户摘机
            nResult = DSS1GetCircuitStateKeepTime(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

            if (!ValidateDSS1Result(nUserOrNet, nResult))
                return -1;

            nResult += p->dwTimeCnt ;

            break;

        case 12: //呼叫正在拆除.
        case 14: //DSS1_STATE_WAIT_RELEASE_I:
            nResult = DSS1GetCircuitStateKeepTime(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

            if (!ValidateDSS1Result(nUserOrNet, nResult))
                return -1;

            nResult += p->dwTimeCnt ;

            break;

        default:
            nResult = DSS1GetCircuitStateKeepTime(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

            if (!ValidateDSS1Result(nUserOrNet, nResult))
                return -1;

//   wErrorCode = C_ERROR_OP_UNOPENED;
//   wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
//   nResult = -1;
        }
    }

*/

    return nResult;
}

int ISDNSetAutoCallDirection(int nUserOrNet, int ch, int nDirection)
{
    int  nDSS1LinkerNo;
    int  nResult = -1;
    int  nISDNCallAttribute;

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Set Auto Call Direction meet invalid parameter, ch = %d", ch);
        return -1;
    }

    switch (nDirection)
    {
    case 0:  //call in
        nISDNCallAttribute = ISDN_CALL_IN_CH;
        break;
    case 1:  //CALL OUT
        nISDNCallAttribute = ISDN_CALL_OUT_CH;
        break;
    case 2:  //CALL IN AND OUT
        nISDNCallAttribute = ISDN_CALL_INOUT_CH;
        break;
    default:
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Invalid parameter: direction out of range! \"ch=%d, direction=%d\"", ch, nDirection);
        return -1;
    }

    nResult = DSS1SetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, nISDNCallAttribute);

    if (nResult == -1)
        DSS1GetLastErrMsg(nUserOrNet, (PUCHAR) szSsmErrMsg);

    return nResult;
}

// Function name : ISDNGetAutoCallDirection
// Description     : Get Auto Call Direction
// Return type  : -1 failed.  1 succeed
// Argument         : int nUserOrNet
// Argument         : int ch
// Argument         : int  * pnDirection, the pointer to return the direction, 0: call in. 1: call out, 2: call in and out
int ISDNGetAutoCallDirection(int nUserOrNet, int ch, int  * pnDirection)
{
    int  nDSS1LinkerNo;
    int  nResult = -1;

    //++ add by Jk Shi for SpyMode 2003.10.9, CH State is identify(SSxSpy)
    int nBId;
    nBId = pAppCh[ch].nBId;

    if (Board[nBId].bRunAsSpy)
    {
        *pnDirection = 3;
        return 0;
    }

    //++ add by Jk Shi for SpyMode 2003.10.9, end


    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Get Auto Call Direction meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nResult = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nResult))
        return -1;

    switch (nResult)
    {
    case ISDN_CALL_IN_CH:  //call in
        *pnDirection = 0;
        break;
    case ISDN_CALL_OUT_CH:  //CALL OUT
        *pnDirection = 1;
        break;
    case ISDN_CALL_INOUT_CH:  //CALL IN AND OUT
        *pnDirection = 2;
        break;
    default:
        wsprintf(szSsmErrMsg, "Error: ISDN Get Auto Call Direction meets internal error ! \"ch=%d\"", ch);
        return -1;
    }

    return 1;

}


// Function name : ISDNSetTxCallerId
// Description     :
// Return type  : int
// Argument         : int nUserOrNet
// Argument         : int ch
// Argument         : LPSTR pszTxCallerId, Max Length ==20, not included '\0'
int ISDNSetTxCallerId(int nUserOrNet, int ch, LPSTR pszTxCallerId)
{
    int  nDSS1LinkerNo;
    int  nISDNCallAttribute;
    int  nCallerIdLen = 0 , i = 0;
    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
    PCALL_OP p = pCh->pCallOp;

    if (strlen(pszTxCallerId) >= TxISDNCallerIdBUFSIZE) //modified by yjl for SC-1565,2008.9.4
    {
		pszTxCallerId[TxISDNCallerIdBUFSIZE - 1] = 0;

#if 0
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Error: phone number of caller-ID must be 0..9! ch=%d", ch);
        return -1;
#endif
    }

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Set Tx CallerId meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nISDNCallAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nISDNCallAttribute))
        return -1;

    switch (nISDNCallAttribute)
    {
    case ISDN_CALL_IN_CH:  //call in
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
        return -1;
    case ISDN_CALL_OUT_CH:
    case ISDN_CALL_INOUT_CH:
//  nResult = DSS1SetTxCallerId(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) pszTxCallerId); //masked by wangjiang 2002.6.10

        while (*(pszTxCallerId + i) != '\0')
        {
            if ((*(pszTxCallerId + i) >= 0x30 && *(pszTxCallerId + i) <= 0x39) ||
                    *(pszTxCallerId + i) == '#' || *(pszTxCallerId + i) == '*')  //add by JKS for 主叫号码支持#, 2007-03-05
            {
                p->szTxCallerIdBuf[nCallerIdLen] = *(pszTxCallerId + i);
                nCallerIdLen++;
            }

            if (nCallerIdLen > 20)
                break;

            i++;
        }

        p->szTxCallerIdBuf[nCallerIdLen] = '\0'; //add by wangjiang 2002.8.1

		DSS1SetTxCallerId(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) p->szTxCallerIdBuf);	//add by pgy for SC-5695,传递到ISDN DLL.

        break;
    }

    return nCallerIdLen;
}


// Function name : ISDNGetTxCallerId
// Description     : ISDN Call Out Ch, Get the CallerId to send
// Return type  :  -1: failed. >=0 : length  of the call id
// Argument         : int nUserOrNet
// Argument         : int ch
// Argument         : LPSTR pszTxCallerId
int ISDNGetTxCallerId(int nUserOrNet, int ch, LPSTR pszTxCallerId)
{
    int  nDSS1LinkerNo;
    int  nResult = -1;
    int  nISDNCallAttribute;

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Get Tx CallerId meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nISDNCallAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nISDNCallAttribute))
        return -1;

    switch (nISDNCallAttribute)
    {
    case ISDN_CALL_IN_CH:  //call in
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
        return -1;
    case ISDN_CALL_OUT_CH:
    case ISDN_CALL_INOUT_CH:
        nResult = DSS1GetTxCallerId(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) pszTxCallerId);
        break;
    }

    if (nResult == -1)
        DSS1GetLastErrMsg(nUserOrNet, (PUCHAR) szSsmErrMsg);

    return nResult;

}



// Function name : ISDNGetCallerId
// Description     : ISDN Call In Ch, Get the Caller ID
// Return type  :  -1: failed. >=0 : length  of the call id
// Argument         : int nUserOrNet
// Argument         : int ch
// Argument         : LPSTR szTxCallerId
int ISDNGetCallerId(int nUserOrNet, int ch, LPSTR szTxCallerId)
{
    int  nDSS1LinkerNo;
    int  nResult = -1;
    int  nISDNCallAttribute;

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Get CallerId meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nISDNCallAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nISDNCallAttribute))
        return -1;

    switch (nISDNCallAttribute)
    {
    case ISDN_CALL_OUT_CH:  //call in
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
        return -1;
    case ISDN_CALL_IN_CH:
    case ISDN_CALL_INOUT_CH:
        nResult = DSS1GetCallerId(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) szTxCallerId);
        break;
    }

    if (nResult == -1)
        DSS1GetLastErrMsg(nUserOrNet, (PUCHAR)  szSsmErrMsg);

    return nResult;
}

//add by wangjiang 2002.5.19-----begin

// Function name : ISDNGetFollowMeCallerId
// Description     : ISDN Call In Ch, Get the Caller ID
// Return type  :  -1: failed. >=0 : length  of the call id
// Argument         : int nUserOrNet
// Argument         : int ch
// Argument         : LPSTR szTxCallerId
int ISDNGet1stPhoNumStr(int nUserOrNet, int ch, LPSTR szTxCallerId)
{
    int  nDSS1LinkerNo;
    int  nResult = -1;
    int  nISDNCallAttribute;

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Get CallerId meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nISDNCallAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nISDNCallAttribute))
        return -1;

    switch (nISDNCallAttribute)
    {
    case ISDN_CALL_OUT_CH:  //call in
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
        return -1;
    case ISDN_CALL_IN_CH:
    case ISDN_CALL_INOUT_CH:
        nResult = DSS1GetFollowMeCallerId(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) szTxCallerId);
        break;
    }

    if (nResult == -1)
        DSS1GetLastErrMsg(nUserOrNet, (PUCHAR)  szSsmErrMsg);

    return nResult;
}

//add by wangjiang 2002.5.19-----end

int ISDNGetPhoNumLen(int nUserOrNet, int ch)
{
    int  nDSS1LinkerNo;
    int  nResult = -1;
    int  nISDNCallAttribute;

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Get CallerId meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nISDNCallAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nISDNCallAttribute))
        return -1;

    switch (nISDNCallAttribute)
    {
    case ISDN_CALL_OUT_CH:  //call in
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
        return -1;
    case ISDN_CALL_IN_CH:
    case ISDN_CALL_INOUT_CH:
        nResult = DSS1GetPhoNumLen(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);
        break;
    }

    if (nResult == -1)
        DSS1GetLastErrMsg(nUserOrNet, (PUCHAR)  szSsmErrMsg);

    return nResult;
}



// Function name : ISDNGetPhoNumStr
// Description     :
// Return type  : -1 failed. >=0 the length of the pszPhoNum
// Argument         : int nUserOrNet
// Argument         : int ch
// Argument         : LPSTR pszPhoNum
int ISDNGetPhoNumStr(int nUserOrNet, int ch, LPSTR pszPhoNum)
{
    int  nDSS1LinkerNo;
    int  nResult = -1;
    int  nISDNCallAttribute;

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Get CallerId meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nISDNCallAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nISDNCallAttribute))
        return -1;

    switch (nISDNCallAttribute)
    {
    case ISDN_CALL_OUT_CH:  //call in
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
        return -1;
    case ISDN_CALL_IN_CH:
    case ISDN_CALL_INOUT_CH:
        nResult = DSS1GetPhoNumStr(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) pszPhoNum);
        break;
    }

    if (nResult == -1)
        DSS1GetLastErrMsg(nUserOrNet, (PUCHAR)  szSsmErrMsg);

    return nResult;
}

//+++start+++ added by sh for 新增函数设置ISDN主叫号码是否显示,2008-01-15
int ISDNSetCallerIdPresent(int nUserOrNet, int ch, UCHAR ucPresentation)
{
    int  nDSS1LinkerNo;
    int  nResult = -1;
    int  nISDNCallAttribute;

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Set CallerId presentation meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nISDNCallAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nISDNCallAttribute))
        return -1;

    switch (nISDNCallAttribute)
    {
    case ISDN_CALL_IN_CH:  //call in
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
        return -1;
    case ISDN_CALL_OUT_CH:
    case ISDN_CALL_INOUT_CH:
        nResult = DSS1SetCallerIdPresent(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, ucPresentation);
        break;
    }

    if (nResult == -1)
        DSS1GetLastErrMsg(nUserOrNet, (PUCHAR)  szSsmErrMsg);

    return nResult;
}

//+++ end +++ added by sh for 新增函数设置ISDN主叫号码是否显示,2008-01-15


// Function name : ISDNSetTxSubAddr
// Description     : Msut be called before AutoDial
// Return type  : -1 : failed.  0 : succeed.
// Argument         : int nUserOrNet
// Argument         : int ch
// Argument         : LPSTR pszSubAddr
int ISDNSetTxSubAddr(int nUserOrNet, int ch, LPCSTR pszSubAddr,UCHAR ucSubAddressLen)
{
    int  nDSS1LinkerNo;
    int  nResult = -1;
    int  nISDNCallAttribute;

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Set Tx Sub Address meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nISDNCallAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nISDNCallAttribute))
        return -1;

    switch (nISDNCallAttribute)
    {
    case ISDN_CALL_IN_CH:  //call in
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
        return -1;
    case ISDN_CALL_OUT_CH:
    case ISDN_CALL_INOUT_CH:
        nResult = DSS1SetTxSubAddress(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) pszSubAddr,ucSubAddressLen);
        break;
    }

    if (nResult == -1)
        DSS1GetLastErrMsg(nUserOrNet, (PUCHAR)  szSsmErrMsg);

    return nResult;
}


// Function name : ISDNGetSubAddr
// Description     :
// Return type  : -1 : failed.  0 : succeed.
// Argument         : int nUserOrNet
// Argument         : int ch
// Argument         : LPSTR pszSubAddr
int ISDNGetSubAddr(int nUserOrNet, int ch, LPSTR pszSubAddr)
{
    int  nDSS1LinkerNo;
    int  nResult = -1;
    int  nISDNCallAttribute;

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Get Sub Address meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nISDNCallAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nISDNCallAttribute))
        return -1;

    switch (nISDNCallAttribute)
    {
    case ISDN_CALL_OUT_CH:
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
        return -1;
    case ISDN_CALL_IN_CH:
    case ISDN_CALL_INOUT_CH:
        nResult = DSS1GetSubAddress(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) pszSubAddr);
        break;
    }

    if (nResult == -1)
        DSS1GetLastErrMsg(nUserOrNet, (PUCHAR)  szSsmErrMsg);

    return nResult;
}

// Function name : ISDNGetCallerSubAddr
// Description     :
// Return type  : -1 : failed.  0 : succeed.
// Argument         : int nUserOrNet
// Argument         : int ch
// Argument         : LPSTR pszSubAddr
int ISDNGetCallerSubAddr(int nUserOrNet, int ch, LPSTR pszSubAddr)
{
    int  nDSS1LinkerNo;
    int  nResult = -1;
    int  nISDNCallAttribute;

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Get Caller Sub Address meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nISDNCallAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nISDNCallAttribute))
        return -1;

    switch (nISDNCallAttribute)
    {
    case ISDN_CALL_OUT_CH:
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
        return -1;
    case ISDN_CALL_IN_CH:
    case ISDN_CALL_INOUT_CH:
        nResult = DSS1GetCallerSubAddress(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) pszSubAddr);
        break;
    }

    if (nResult == -1)
        DSS1GetLastErrMsg(nUserOrNet, (PUCHAR)  szSsmErrMsg);

    return nResult;
}

// Function name : ISDNGetTxCallerSubAddr
// Description     :
// Return type  : -1 : failed.  0 : succeed.
// Argument         : int nUserOrNet
// Argument         : int ch
// Argument         : LPSTR pszSubAddr
int ISDNGetTxCallerSubAddr(int nUserOrNet, int ch, LPSTR pszSubAddr)
{
    int  nDSS1LinkerNo;
    int  nResult = -1;
    int  nISDNCallAttribute;

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Get Tx Caller Sub Address meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nISDNCallAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nISDNCallAttribute))
        return -1;

    switch (nISDNCallAttribute)
    {
    case ISDN_CALL_IN_CH:
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
        return -1;
    case ISDN_CALL_OUT_CH:
    case ISDN_CALL_INOUT_CH:
        nResult = DSS1GetTxCallerSubAddress(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) pszSubAddr);
        break;
    }

    if (nResult == -1)
        DSS1GetLastErrMsg(nUserOrNet, (PUCHAR)  szSsmErrMsg);

    return nResult;
}


int ISDNGetDisplayMsg(int nUserOrNet, int ch, LPSTR lpDispMsg)
{
    int  nDSS1LinkerNo;
    int  nResult = -1;
    int  nISDNCallAttribute;
    int  nState;

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Get Tx Caller Sub Address meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nISDNCallAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nISDNCallAttribute))
        return -1;

    nState = DSS1GetChStat(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nState))
        return -1;

    switch (nISDNCallAttribute)
    {
    case ISDN_CALL_OUT_CH:
//		if(nUserOrNet == USER_SIDE)		//user & net projects 2in1
        {
            switch (nState)
            {
            case S_ISDN_OUT_WAIT_ALERT:
            case S_CALL_WAIT_REMOTE_PICKUP:
            case S_CALL_TALKING:
                nResult = DSS1GetDisplayMsg(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) lpDispMsg);

                if (!ValidateDSS1Result(nUserOrNet, nResult))
                    return -1;

                break;

            default:
                wErrorCode = C_ERROR_OP_UNOPENED;

                wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);

                return -1;
            }
        }

/*		//user & net projects 2in1

        else if (nUserOrNet == NET_SIDE)
        {
            switch (nState)
            {
            case 4:  //DSS1_STATE_WAIT_ALERT_I
            case 5:  //DSS1_STATE_WAIT_PICKUP_I:
            case 11: //DSS1_STATE_TALKING
                nResult = DSS1GetDisplayMsg(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) lpDispMsg);

                if (!ValidateDSS1Result(nUserOrNet, nResult))
                    return -1;

                break;

            default:
                wErrorCode = C_ERROR_OP_UNOPENED;

                wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);

                return -1;
            }
        }
*/
    case ISDN_CALL_IN_CH:
//		if(nUserOrNet == USER_SIDE)			//user & net projects 2in1
        {
            switch (nState)
            {
            case S_ISDN_IN_RCVING_NO:
            case S_ISDN_IN_CALL_PROCEEDING:
            case S_CALL_TALKING:
                nResult = DSS1GetDisplayMsg(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) lpDispMsg);

                if (!ValidateDSS1Result(nUserOrNet, nResult))
                    return -1;

                break;

            default:
                wErrorCode = C_ERROR_OP_UNOPENED;

                wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);

                return -1;
            }
        }

/*		//user & net projects 2in1
        else if (nUserOrNet == NET_SIDE)
        {
            switch (nState)
            {
            case 8:  //DSS1_STATE_RXING_NO_I:
            case 9:  //DSS1_STATE_CALLIN_PLS_ALERT:
            case 10: //Please pick up
            case 11: //DSS1_STATE_TALKING:
                nResult = DSS1GetDisplayMsg(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) lpDispMsg);

                if (!ValidateDSS1Result(nUserOrNet, nResult))
                    return -1;

                break;

            default:
                wErrorCode = C_ERROR_OP_UNOPENED;

                wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);

                return -1;
            }
        }
*/

    case ISDN_CALL_INOUT_CH:
//		if(nUserOrNet == USER_SIDE)			//user & net projects 2in1
        {
            switch (nState)
            {
            case S_ISDN_OUT_WAIT_ALERT:
            case S_CALL_WAIT_REMOTE_PICKUP:

            case S_ISDN_IN_RCVING_NO:
            case S_ISDN_IN_CALL_PROCEEDING:
            case S_CALL_TALKING:
                nResult = DSS1GetDisplayMsg(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) lpDispMsg);

                if (!ValidateDSS1Result(nUserOrNet, nResult))
                    return -1;

                break;

            default:
                wErrorCode = C_ERROR_OP_UNOPENED;

                wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);

                return -1;
            }
        }

/*			//user & net projects 2in1

        else if (nUserOrNet == NET_SIDE)
        {
            switch (nState)
            {
            case 4:  //DSS1_STATE_WAIT_ALERT_I
            case 5:  //DSS1_STATE_WAIT_PICKUP_I:

            case 8:  //DSS1_STATE_RXING_NO_I:
            case 9:  //DSS1_STATE_CALLIN_PLS_ALERT:
            case 10: //Please pick up
            case 11: //DSS1_STATE_TALKING:
                nResult = DSS1GetDisplayMsg(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) lpDispMsg);

                if (!ValidateDSS1Result(nUserOrNet, nResult))
                    return -1;

                break;

            default:
                wErrorCode = C_ERROR_OP_UNOPENED;

                wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);

                return -1;
            }
        }

*/
    }

    if (nResult == -1)
        DSS1GetLastErrMsg(nUserOrNet, (PUCHAR)  szSsmErrMsg);

    return nResult;
}


VOID ISDNTxDtmf(PCH_INFO pCh, LPCSTR pszDtmf, int nLen)
{
    PCALL_OP p = pCh->pCallOp;

    for (int k = 0; k < nLen; k++)
    {
        if (pszDtmf[k] >= '0' && pszDtmf[k] <= '9') // 0-9
            WriteTxDtmfBufChar(pCh, pszDtmf[k]);
        else if (pszDtmf[k] >= 'A' && pszDtmf[k] <= 'D') // A-D
            WriteTxDtmfBufChar(pCh, pszDtmf[k]);
        else if (pszDtmf[k] >= 'a' && pszDtmf[k] <= 'd') // a-d
            WriteTxDtmfBufChar(pCh, pszDtmf[k]);
        else if (pszDtmf[k] == '*' || pszDtmf[k] == '#')
            WriteTxDtmfBufChar(pCh, pszDtmf[k]);
        else
            WriteTxDtmfBufChar(pCh, ',');
    }

    return ;
}

//add by wangjiang 2002.12.12-------begin
int ISDNBlockLocalCh(int nUserOrNet, int ch)
{
    int  nDSS1LinkerNo;
    int  nResult;

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Block Local Ch meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nResult = DSS1SetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, 4);

    if (nResult == -1)
        DSS1GetLastErrMsg(nUserOrNet, (PUCHAR) szSsmErrMsg);

    return nResult;
}


int ISDNUnBlockLocalCh(int nUserOrNet, int ch)
{
    int  nDSS1LinkerNo;
    int  nResult;

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Block Local Ch meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nResult = DSS1SetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, 3);

    if (nResult == -1)
        DSS1GetLastErrMsg(nUserOrNet, (PUCHAR) szSsmErrMsg);

    return nResult;
}

//add by wangjiang 2002.12.12-------end

//add by xudong 2014.10.28------begin
int ISDNGetLocalChBlockStatus(int nUserOrNet, int ch)
{
    int  nDSS1LinkerNo;
	int	 nChAttribute;
    int  nResult;

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Block Local Ch meet invalid parameter, ch = %d", ch);
        return -1;
    }
	nChAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nChAttribute))
        return -1;
    else if (nChAttribute == ISDN_DISABLE_CH)
		return 1;
	else 
		return -1;
}
//add by xudong 2014.10.28------end

//-----------------------------------------------------------------
//
//  Ssm Functions
//
//-----------------------------------------------------------------

// Function name : SsmISDNSetDialSubAddr
// Description     : Set ISDN ch SubAddress, used in SsmAutoDial,
//     : Note: This function must be called before the SsmAutoDial
// Return type  : int -1 : failed.  0 : succeed.
// Argument         : int ch
// Argument         : int nReason
int WINAPI SsmISDNSetDialSubAddr(int ch, LPCSTR lpSubAddress)
{
#ifdef SHP_A3_TRACE
	
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmISDNSetDialSubAddr(%d, %08x): ", ch, lpSubAddress);
	
#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

	if (lpSubAddress==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : lpSubAddress is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
	
    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen()) 
		{
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
#endif
			return -1;
		}

#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowOK(ch);//added by liyun
#endif
        return ISDNSetDialAddr(USER_SIDE, ch, lpSubAddress, 0);

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) 
		{
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
#endif
			return -1;
		}

#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowOK(ch);//added by liyun
#endif

        return ISDNSetDialAddr(NET_SIDE, ch, lpSubAddress, 0);

    default:
        wErrorCode = C_ERROR_OP_UNOPENED;

        wsprintf(szSsmErrMsg, "SsmISDNSetDialSubAddr does not support non ISDN ch %d ", ch);

#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
#endif

        return -1;
    }
}

// Function name : SsmISDNSetDialSubAddrEx
// Description     : Set ISDN ch SubAddress, used in SsmAutoDial,
//     : Note: This function must be called before the SsmAutoDial
// Return type  : int -1 : failed.  0 : succeed.
// Argument         : int ch
// Argument         : int nReason
int WINAPI SsmISDNSetDialSubAddrEx(int ch, LPBYTE lpSubAddressEx, UCHAR ucSubAddressLen)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

	if (ucSubAddressLen == 0)
	{
        wErrorCode = C_ERROR_OP_UNOPENED;

        wsprintf(szSsmErrMsg, "Invalid ucSubAddressLen parameter.must not 0.");

        return -1;
	}

	if (lpSubAddressEx==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : lpSubAddressEx is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
	
    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen()) return -1;

        return ISDNSetDialAddr(USER_SIDE, ch, (LPCSTR)lpSubAddressEx,ucSubAddressLen);

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return -1;

        return ISDNSetDialAddr(NET_SIDE, ch, (LPCSTR)lpSubAddressEx,ucSubAddressLen);

    default:
        wErrorCode = C_ERROR_OP_UNOPENED;

        wsprintf(szSsmErrMsg, "SsmISDNSetDialSubAddrEx does not support non ISDN ch %d ", ch);

        return -1;
    }
}


//+++start+++ added by sh for 新增函数设置ISDN主叫号码是否显示,2008-01-15
int WINAPI SsmISDNSetCallerIdPresent(int ch, UCHAR ucPresentation)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmISDNSetCallerIdPresent(%d, %d): ", ch, (int)ucPresentation);

#endif

    int nResult;

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen()) return -1;

        nResult = ISDNSetCallerIdPresent(USER_SIDE, ch, ucPresentation);

        break;

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return -1;

        nResult = ISDNSetCallerIdPresent(NET_SIDE, ch, ucPresentation);

        break;

    default:
        wErrorCode = C_ERROR_OP_UNOPENED;

        wsprintf(szSsmErrMsg, "SsmISDNSetCallerIdPresent does not support non ISDN ch %d ", ch);

        nResult = -1;

        break;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (nResult == -1) DVApiShowError(ch);
        else              DVApiShowOK(ch);
    }

#endif
    return nResult;
}

//+++ end +++ added by sh for 新增函数设置ISDN主叫号码是否显示,2008-01-15


// Function name : SsmISDNSetTxSubAddr
// Description     :
// Return type  : int WINAPI
// Argument         : int ch
// Argument         : LPSTR lpSubAddress
int WINAPI SsmISDNSetTxSubAddr(int ch, LPCSTR lpSubAddress)
{
#ifdef SHP_A3_TRACE
	
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmISDNSetTxSubAddr(%d, %08x): ", ch, lpSubAddress);
	
#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

	if (lpSubAddress==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : lpSubAddress is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen()) 
		{
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
#endif
			return -1;
		}
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowOK(ch);//added by liyun
#endif
        return ISDNSetTxSubAddr(USER_SIDE, ch, lpSubAddress,0);

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) 
		{
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
#endif
			return -1;
		}
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowOK(ch);//added by liyun
#endif
        return ISDNSetTxSubAddr(NET_SIDE, ch, lpSubAddress,0);

    default:
        wErrorCode = C_ERROR_OP_UNOPENED;

        wsprintf(szSsmErrMsg, "SsmISDNSetTxSubAddr does not support non ISDN ch %d ", ch);
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
#endif
        return -1;
    }
}

// Function name : SsmISDNSetTxSubAddrEx
// Description     :
// Return type  : int WINAPI
// Argument         : int ch
// Argument         : LPSTR lpSubAddress
int WINAPI SsmISDNSetTxSubAddrEx(int ch, LPBYTE lpSubAddressEx,UCHAR ucSubAddressLen)
{
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

	if (ucSubAddressLen == 0)
	{
        wErrorCode = C_ERROR_OP_UNOPENED;

        wsprintf(szSsmErrMsg, "Invalid ucSubAddressLen parameter.must not 0.");

        return -1;
	}

	if (lpSubAddressEx==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : lpSubAddressEx is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen()) return -1;

        return ISDNSetTxSubAddr(USER_SIDE, ch, (LPCSTR)lpSubAddressEx,ucSubAddressLen);

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) return -1;

        return ISDNSetTxSubAddr(NET_SIDE, ch, (LPCSTR)lpSubAddressEx,ucSubAddressLen);

    default:
        wErrorCode = C_ERROR_OP_UNOPENED;

        wsprintf(szSsmErrMsg, "SsmISDNSetTxSubAddrEx does not support non ISDN ch %d ", ch);

        return -1;
    }
}


// Function name : SsmISDNGetTxCallerSubAddr
// Description     :
// Return type  : int WINAPI
// Argument         : int ch
// Argument         : LPSTR lpSubAddress
int WINAPI SsmISDNGetTxCallerSubAddr(int ch, LPSTR lpSubAddress)
{
#ifdef SHP_A3_TRACE
	
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmISDNGetTxCallerSubAddr(%d, %08x): ", ch, lpSubAddress);
	
#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen()) 
		{
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
#endif
			return -1;
		}
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowOK(ch);//added by liyun
#endif
        return ISDNGetTxCallerSubAddr(USER_SIDE, ch, lpSubAddress);

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) 
		{
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
#endif
			return -1;
		}
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowOK(ch);//added by liyun
#endif
        return ISDNGetTxCallerSubAddr(NET_SIDE, ch, lpSubAddress);

    default:
        wErrorCode = C_ERROR_OP_UNOPENED;

        wsprintf(szSsmErrMsg, "SsmISDNGetTxCallerSubAddr does not support non ISDN ch %d ", ch);
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
#endif
        return -1;
    }
}

// Function name : SsmISDNSetTxSubAddr
// Description     :
// Return type  : int WINAPI
// Argument         : int ch
// Argument         : LPSTR lpSubAddress
int WINAPI SsmISDNGetSubAddr(int ch, LPSTR lpSubAddress)
{
#ifdef SHP_A3_TRACE
	
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmISDNGetSubAddr(%d, %08x): ", ch, lpSubAddress);
	
#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

	if (lpSubAddress==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : lpSubAddress is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
	
    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen()) 
		{
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
#endif
			return -1;
		}
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowOK(ch);//added by liyun
#endif
        return ISDNGetSubAddr(USER_SIDE, ch, lpSubAddress);

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) 
		{
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
#endif
			return -1;
		}
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowOK(ch);//added by liyun
#endif
        return ISDNGetSubAddr(NET_SIDE, ch, lpSubAddress);

    default:
        wErrorCode = C_ERROR_OP_UNOPENED;

        wsprintf(szSsmErrMsg, "SsmISDNGetSubAddr does not support non ISDN ch %d ", ch);
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
#endif
        return -1;
    }
}

// Function name : SsmISDNSetTxSubAddr
// Description     :
// Return type  : int WINAPI
// Argument         : int ch
// Argument         : LPSTR lpSubAddress
int WINAPI SsmISDNGetCallerSubAddr(int ch, LPSTR lpSubAddress)
{
#ifdef SHP_A3_TRACE
	
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmISDNGetCallerSubAddr(%d,%08x): ", ch,lpSubAddress);
	
#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

	if (lpSubAddress==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : lpSubAddress is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen()) 
		{
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
#endif
			return -1;
		}
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowOK(ch);//added by liyun
#endif
        return ISDNGetCallerSubAddr(USER_SIDE, ch, lpSubAddress);

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) 
		{
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
#endif
			return -1;
		}
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowOK(ch);//added by liyun
#endif
        return ISDNGetCallerSubAddr(NET_SIDE, ch, lpSubAddress);

    default:
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "SsmISDNGetCallerSubAddr does not support non ISDN ch %d ", ch);
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
#endif
        return -1;
    }
}


int WINAPI SsmISDNGetDisplayMsg(int ch, LPSTR lpDispMsg)
{
#ifdef SHP_A3_TRACE
	
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmISDNGetDisplayMsg(%d,%08x): ", ch,lpDispMsg);
	
#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case ISDN_USER_CH:

        if (!ISDNApiIsOpen()) 
		{
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
#endif
			return -1;
		}
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowOK(ch);//added by liyun
#endif
        return ISDNGetDisplayMsg(USER_SIDE, ch, lpDispMsg);

    case ISDN_NET_CH:
        if (!ISDNApiIsOpen()) 
		{
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
#endif
			return -1;
		}
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowOK(ch);//added by liyun
#endif
        return ISDNGetDisplayMsg(NET_SIDE, ch, lpDispMsg);

    default:
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "SsmISDNGetDisplayMsg does not support non ISDN ch %d ", ch);
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
#endif
        return -1;
    }
}



// Function name : SsmSetISDNHangupRzn
// Description     : Set ISDN Hang up Reason , to infrom the other side  of the line, why i hang up.
// Return type  : int  -1: failed. 0: succeed
// Argument         : int ch
// Argument         : int 0: normal hang up. 1: user is busy. 2: empty callerId, reserved. 3: refuse this call
int WINAPI SsmISDNSetHangupRzn(int ch, int nReason)
{
#ifdef SHP_A3_TRACE
	
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmISDNSetHangupRzn(%d, %d): ", ch, nReason);
	
#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case ISDN_USER_CH:
    case ISDN_NET_CH:

        if (!ISDNApiIsOpen()) 
		{
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
#endif
			return -1;
		}
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowOK(ch);//added by liyun
#endif
        return ISDNSetHangupRzn(pCh, nReason);
    case SS1_CH:
	 return SS1SetHangupRzn(pCh, nReason);
    default:
        wErrorCode = C_ERROR_OP_UNOPENED;

        wsprintf(szSsmErrMsg, "Error: SsmSetISDNHangupRzn does not support non ISDN ch %d", ch);
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
#endif
        return -1;
    }
}



//add by wangjiang 2002.6.20------begin
// Function name : SsmISDNGetStatus
// Description     :
// Return type  : int WINAPI  -1:failed.  0 :succeed
// Argument         : int nPcmNo
// Argument         : int *pL3Start
// Argument         : int *pL2DStatus
// Argument         : int *pL2D_L3Atom
// Argument         : int * pL3_L2DAtom
// Argument         : int *pRef_ind
int WINAPI SsmISDNGetStatus(int nPcmNo, int *pL3Start, int *pL2DStatus, int *pL2D_L3Atom, int * pL3_L2DAtom, int *pRef_ind)
{
    PPCM_INFO p;

#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
 	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmISDNGetStatus(%d, %x, %x, %x, %x, %x): ",
 		nPcmNo, pL3Start, pL2DStatus, pL2D_L3Atom, pL3_L2DAtom, pRef_ind);
#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nPcmNo)) return -1;

    if (!ISDNApiIsOpen()) return -1;

    p = &PcmInfo[nPcmNo];

    *pL3Start    = (int)p->LapdToDss1Status.wL3_Start   ;

    *pL2DStatus  = (int)p->LapdToDss1Status.wL2D_Status ;

    *pL2D_L3Atom = (int)p->LapdToDss1Status.wL2D_L3_Atom;

    *pL3_L2DAtom = (int)p->Dss1ToLapdCmd.wL3_L2D_Atom;

    *pRef_ind    = (int)p->Dss1ToLapdCmd.wRef_Ind;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
	{
		DVApiShowOK();
	}
#endif

    return 0;

}

//add by wangjiang 2002.6.20------end

//add by JK shi for 支持SetKB功能, begin
int ISDNSetKB(int nUserOrNet, int ch, BYTE btSigKB)
{
    int  nDSS1LinkerNo, nResult;
    PCH_INFO pCh ;

    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Set KB meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nResult = Dss1SetKB(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, btSigKB);

    if (!ValidateDSS1Result(nUserOrNet, nResult))
        return -1;

    return nResult;
}

// +++start+++ added by yy for SC-5215, 2010.08.24
int ISDNSetMaxWaitAutoDialAnswerTimeEx(int nUserOrNet, int ch, int nSeconds)
{
	int  nDSS1LinkerNo, nResult;
    PCH_INFO pCh ;

    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Set KB meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nResult = DSS1SetMaxWaitAutoDialAnswerTimeEx(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, nSeconds);

    if (!ValidateDSS1Result(nUserOrNet, nResult))
        return -1;

    return nResult;
	
}

// +++start+++ added by yy for SC-3602, 2009.12.01
void ISDNSetMaxWaitAutoDialAnswerTime(WORD wSeconds)
{
	DSS1SetMaxWaitAutoDialAnswerTime(wSeconds);
}
// +++end+++ added by yy for SC-3602, 2009.12.01

int ISDNEnableAutoSendKB(int nUserOrNet, int ch, BOOL bEnable)
{
    int  nDSS1LinkerNo, nResult;
    PCH_INFO pCh ;

    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Enable Auto Send KB meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nResult = Dss1EnableAutoSendKB(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, bEnable);

    if (!ValidateDSS1Result(nUserOrNet, nResult))
        return -1;

    return nResult;
}

int ISDNGetAutoSendKBFlag(int nUserOrNet, int ch)
{
    int  nDSS1LinkerNo, nResult;
    PCH_INFO pCh ;

    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Get  Auto Send KB  Flag meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nResult = Dss1GetAutoSendKBFlag(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nResult))
        return -1;

    return nResult;
}

int ISDNGetKB(int nUserOrNet, int ch)
{
    int  nDSS1LinkerNo, nResult;
    PCH_INFO pCh ;

    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Get  Auto Send KB  Flag meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nResult = Dss1GetKB(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nResult))
        return -1;

    return nResult;
}

//add by JK shi for 支持SetKB功能, end

//add by JK Shi for 设置原主叫号码, begin
int ISDNSetTxOriginalCallerID(int nUserOrNet, int ch, BYTE* pszTxCallerId)
{
    int  nDSS1LinkerNo, nResult;
    PCH_INFO pCh ;

    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Set Original Caller Id meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nResult = DSS1SetTxOriginalCallerID(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, pszTxCallerId);

    if (!ValidateDSS1Result(nUserOrNet, nResult))
        return -1;

    return nResult;
}

//add by JK Shi for 设置原主叫号码, end


//add by JK Shi for Isdn消息输出,begin

int DSS1RXMsg(int LinkerNum, WORD Length, PVOID *pMesg)  //从驱动缓冲区中取出消息放在 Isdn_Msg_Buffer中
{
    char *ptr;
    ptr = (char *)pMesg;
    int Item, Pc_In_MsgFree;
    WORD MsgLen;
    //int i; //masked by xxh for delete it for compile warning, 2006.12.14
    int nMsgIndexInWrite , nMsgInWrite;
    PISDN_MSG_BUFFER  pIsdnBuf;

    //update by JK for 强讯, 2006.11.21, begin
    int  n, m;
    char sss[300];
    memset(sss, 0, 300);
    //update by JK for 强讯, 2006.11.21, end

    if (LinkerNum < 0 || LinkerNum >= nMaxPcm)
    {
        lstrcpy((char*)szSsmErrMsg, "Linker Number illegal !");
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        return -1;
    }

    pIsdnBuf = &(Isdn_Msg_Buffer[LinkerNum]);

    MsgLen = Length;

    Item = DSS1_Get_Item(pIsdnBuf->nMsgIndexInRead, pIsdnBuf->nMsgIndexInWrite, ISDN_MSG_IDX_SIZE);
    Pc_In_MsgFree = DSS1_Get_PC_Free(&(pIsdnBuf->nMsgIndexIn[0]),
                                     pIsdnBuf->nMsgIndexInRead,
                                     pIsdnBuf->nMsgIndexInWrite,
                                     ISDN_MSG_IDX_SIZE,
                                     ISDN_MSG_BUF_SIZE);

    if ((Item < ISDN_MSG_MAX_ITEM) && (Pc_In_MsgFree >= MsgLen))
    {
        nMsgInWrite = pIsdnBuf->nMsgInWrite;

//mask by JK for 强讯, 2006.11.21, begin
//  for(i=0;i<MsgLen;i++)
//  {
//   pIsdnBuf->bMsgIn[pIsdnBuf->nMsgInWrite]=(BYTE)*(ptr+i);
//   pIsdnBuf->nMsgInWrite=(pIsdnBuf->nMsgInWrite+1)%ISDN_MSG_BUF_SIZE;
//  }
//mask by JK for 强讯, 2006.11.21, end

        //update by JK for 强讯, 2006.11.21, begin

        if (ISDN_MSG_BUF_SIZE - nMsgInWrite  >=  MsgLen)
        {
            memcpy(pIsdnBuf->bMsgIn + nMsgInWrite, ptr, MsgLen);
        }
        else
        {
            memcpy(pIsdnBuf->bMsgIn + nMsgInWrite, ptr, (ISDN_MSG_BUF_SIZE - nMsgInWrite));
            m = ISDN_MSG_BUF_SIZE - nMsgInWrite;
            n = MsgLen - m;
            memcpy(pIsdnBuf->bMsgIn + 0, ptr + m,  n);
        }

        pIsdnBuf->nMsgInWrite = (pIsdnBuf->nMsgInWrite + MsgLen) % ISDN_MSG_BUF_SIZE;

        //update by JK for 强讯, 2006.11.21, end

        nMsgIndexInWrite = pIsdnBuf->nMsgIndexInWrite;
        pIsdnBuf->nMsgIndexIn[nMsgIndexInWrite] = MsgLen;
        nMsgIndexInWrite = (nMsgIndexInWrite + 1) % ISDN_MSG_IDX_SIZE;
        pIsdnBuf->nMsgIndexIn[nMsgIndexInWrite] = nMsgInWrite;
        nMsgIndexInWrite = (nMsgIndexInWrite + 1) % ISDN_MSG_IDX_SIZE;
        pIsdnBuf->nMsgIndexInWrite = nMsgIndexInWrite;
    }

    return 1;
}


int DSS1TXMsg(int LinkerNum, WORD *Length, PVOID *pMesg) //把Isdn_Msg_Buffer中的消息放到驱动缓冲区中
{
    unsigned char *ptr;
    ptr = (unsigned char *)pMesg;
    int Item;
    WORD MsgLen;
    //int i; //masked by xxh for delete it for compile warning, 2006.12.14
    int Frame_Base_Addr;
    PISDN_MSG_BUFFER  pIsdnBuf;

    //update by JK for 强讯, 2006.11.21, begin
    int  n, m;
    //update by JK for 强讯, 2006.11.21, end

    if (LinkerNum < 0 || LinkerNum >= nMaxPcm)
    {
        lstrcpy((char*)szSsmErrMsg, "Linker Number illegal !");
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        return -1;
    }

    pIsdnBuf = &(Isdn_Msg_Buffer[LinkerNum]);

    Item = DSS1_Get_Item(pIsdnBuf->nMsgIndexOutRead, pIsdnBuf->nMsgIndexOutWrite, ISDN_MSG_IDX_SIZE);

    if (Item > 0)
    {
        MsgLen = pIsdnBuf->nMsgIndexOut[pIsdnBuf->nMsgIndexOutRead];
        Frame_Base_Addr = pIsdnBuf->nMsgIndexOut[pIsdnBuf->nMsgIndexOutRead+1];

//mask by JK for 强讯, 2006.11.21, begin
//  for(i=0;i<MsgLen;i++)
//  {
//   *(ptr+i)=pIsdnBuf->bMsgOut[Frame_Base_Addr];
//   //update by JK Shi for fix 消息输出bug  2005-7-18
//   Frame_Base_Addr=(Frame_Base_Addr++)%ISDN_MSG_BUF_SIZE;   //
//  }
//mask by JK for 强讯, 2006.11.21, end

        //update by JK for 强讯, 2006.11.21, begin

        if (ISDN_MSG_BUF_SIZE - Frame_Base_Addr  >=  MsgLen)
        {
            memcpy(ptr, pIsdnBuf->bMsgOut + Frame_Base_Addr, MsgLen);
        }
        else
        {
            memcpy(ptr, pIsdnBuf->bMsgOut + Frame_Base_Addr, (ISDN_MSG_BUF_SIZE - Frame_Base_Addr));
            m = ISDN_MSG_BUF_SIZE - Frame_Base_Addr;
            n = MsgLen - m;
            memcpy(ptr + m, pIsdnBuf->bMsgOut,  n);
        }

        Frame_Base_Addr = (Frame_Base_Addr + MsgLen) % ISDN_MSG_BUF_SIZE;

        //update by JK for 强讯, 2006.11.21, end

        pIsdnBuf->nMsgIndexOutRead = ((pIsdnBuf->nMsgIndexOutRead + 2) % ISDN_MSG_IDX_SIZE);
        *Length = MsgLen;
        return 1;
    }
    else
    {
        *Length = 0;
        return 0;
    }
}

int DSS1_Get_Item(int nReadOffset, int nWriteOffset, int nIndexSize)
{
    int nItem;

    nItem = ((nWriteOffset - nReadOffset + nIndexSize) % nIndexSize) / 2;
    return nItem;
}


int DSS1_Get_PC_Free(int *pIndexBaseAddr, int nReadOffset, int nWriteOffset, int nIndexSize, int nBufferSize)
{
    int nFreeMem, nTempWriteOffset;

    nTempWriteOffset = (nWriteOffset - 1 + nIndexSize) % nIndexSize;
    nFreeMem = (*(pIndexBaseAddr + nTempWriteOffset) - *(pIndexBaseAddr + nReadOffset + 1) + nBufferSize) % nBufferSize;
    nFreeMem = nBufferSize - nFreeMem - *(pIndexBaseAddr + nTempWriteOffset - 1);

    if (nWriteOffset == nReadOffset)
        nFreeMem = nBufferSize;

    if (nWriteOffset - nReadOffset == 2)
        nFreeMem = nBufferSize - *(pIndexBaseAddr + nReadOffset);

    return nFreeMem;
}


int CheckIsdnMsu(int LinkerNum)    //add by JK Shi for 北京强讯 检查消息使用 2005-7-18
{
    int nItem, nReadOffset, nWriteOffset ;
    PISDN_MSG_BUFFER  pIsdnBuf;

	//Start Add SC-2364 for SsmCheckIsdnMsu crash,when AutoHandleIsdn=1(default)
	if (bAutoHandleIsdn)
	{
		lstrcpy((char*)szSsmErrMsg, "AutoHandleIsdn = 1 ,need set as 0 !");	
		wErrorCode=C_ERROR_UNSUPPORTED_OP;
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

    if (LinkerNum < 0 || LinkerNum >= nMaxPcm)
    {
        lstrcpy((char*)szSsmErrMsg, "Linker Number illegal !");
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        return -1;
    }

    nItem = 0;

    pIsdnBuf = &(Isdn_Msg_Buffer[LinkerNum]);
    nWriteOffset = pIsdnBuf->nMsgIndexInWrite;
    nReadOffset = pIsdnBuf->nMsgIndexInRead;

    nItem = ((nWriteOffset - nReadOffset + ISDN_MSG_IDX_SIZE) % ISDN_MSG_IDX_SIZE) / 2;

    return nItem;
// Item=DSS1_Get_Item(pIsdnBuf->nMsgIndexOutRead,pIsdnBuf->nMsgIndexOutWrite,ISDN_MSG_IDX_SIZE);

}

//add by JK Shi for Isdn消息输出,end

//add for 大连天信-接收用户自定义主叫号码, 2006-11-21, begin
int ISDNGetUserCallerId(int nUserOrNet, int ch, LPSTR szTxCallerId)
{
    int  nDSS1LinkerNo;
    int  nResult = -1;
    int  nISDNCallAttribute;

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Get User-CallerId meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nISDNCallAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nISDNCallAttribute))
        return -1;

    switch (nISDNCallAttribute)
    {
    case ISDN_CALL_OUT_CH:  //call in
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
        return -1;
    case ISDN_CALL_IN_CH:
    case ISDN_CALL_INOUT_CH:
        nResult = DSS1GetUserCallerId(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) szTxCallerId);
        break;
    }

    if (nResult == -1)
        DSS1GetLastErrMsg(nUserOrNet, (PUCHAR)  szSsmErrMsg);

    return nResult;
}

//add for 大连天信-接收用户自定义主叫号码, 2006-11-21, end


//add by JKS for 万腾-得到号码类型 2007.12.10, 0
int ISDNSetNumType(int nUserOrNet, int ch, int nNumClass, int nNumType)
{
    int  nDSS1LinkerNo;
    int  nResult;

    //add by yz for invalid parameter

    if (nNumClass != 1 && nNumClass != 2)
    {
        wsprintf(szSsmErrMsg, "ISDN Set Num-Class meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Set Num-Type meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nResult = DSS1SetNumType(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, nNumClass, nNumType);

    return nResult;
}

int ISDNGetNumType(int nUserOrNet, int ch, int nNumClass, int* pNumType)
{
    int  nDSS1LinkerNo;
    int  nResult;

    //add by yz for invalid parameter

    if (nNumClass != 1 && nNumClass != 2)
    {
        wsprintf(szSsmErrMsg, "ISDN Get Num-Class meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Get Num-Type meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nResult = DSS1GetNumType(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, nNumClass, pNumType);

    return nResult;
}

//add by JKS for 万腾-得到号码类型 2007.12.10, 1


//add by JK for 强讯-计费 2007.12.10
int ISDNSetCharge(int nUserOrNet, int ch, int ChargeFlag)
{
    int  nDSS1LinkerNo;
    int  nResult;

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Get Num-Type meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nResult = DSS1SetCharge(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, ChargeFlag);

    return nResult;
}

//add by JK for 强讯-计费 2007.12.10

//add by JK for for sc-3041, obtain user-user information, 3-6-09
int	ISDNGetUserInfo(int nUserOrNet, int ch, PUCHAR pUUI)
{
	int		nDSS1LinkerNo;
	int		nResult = -1;
	int		nISDNCallAttribute;

	nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

	if(nDSS1LinkerNo == -1)
	{
		wsprintf(szSsmErrMsg,"ISDN Get CallerId meet invalid parameter, ch = %d", ch);
		return -1;
	}

	nISDNCallAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

	if (!ValidateDSS1Result(nUserOrNet, nISDNCallAttribute ) )
		return -1;

	switch (nISDNCallAttribute)
	{
	case ISDN_CALL_OUT_CH:
		wErrorCode = C_ERROR_OP_UNOPENED;
		wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
		return -1;
	case ISDN_CALL_IN_CH:
	case ISDN_CALL_INOUT_CH:
		nResult = DSS1GetUserInfo(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) pUUI);
		break;
	}
	if (nResult == -1)
		DSS1GetLastErrMsg(nUserOrNet, (PUCHAR)  szSsmErrMsg);

	return nResult;
}

//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
int ISDNSetLogEnable(int nUserOrNet, int nLogEnable,int nLogCreatMode)
{
	int		nResult;
	//参数检查
	if (nLogEnable!=0 && nLogEnable!=1 && nLogEnable!=2)
	{
		if (nUserOrNet==NET_SIDE)
		wsprintf(szSsmErrMsg,"Error : SsmSetLogEnable(2,%d,%d) parameter 2 is invalid!",nLogEnable,nLogCreatMode);
		else
		wsprintf(szSsmErrMsg,"Error : SsmSetLogEnable(3,%d,%d) parameter 2 is invalid!",nLogEnable,nLogCreatMode);
		return -1;
	}
	if (nLogCreatMode!=0)
	{
		if (nUserOrNet==NET_SIDE)
			wsprintf(szSsmErrMsg,"Error : SsmSetLogEnable(2,%d,%d) parameter 3 is invalid!",nLogEnable,nLogCreatMode);
		else
			wsprintf(szSsmErrMsg,"Error : SsmSetLogEnable(3,%d,%d) parameter 3 is invalid!",nLogEnable,nLogCreatMode);
		return -1;
	}
	nResult = DSS1SetLogEnable(nUserOrNet, nLogEnable, nLogCreatMode);
	return nResult;
}

int ISDNSetLogAttribute(int nUserOrNet,int nLogCreatPeriod,int nLogMaxKeep,int nLogMaxPeriod,LPCSTR pLogFilePath)
{
	int		nResult;
	//参数检查
	 if (nLogCreatPeriod<1
		 ||(nLogMaxKeep<1&&nLogMaxKeep!=-1)
		 ||(nLogMaxPeriod<1&&nLogMaxPeriod!=-1))
	 {
		wsprintf(szSsmErrMsg,"Error : SsmSetLogAttribute(%d,%d,%d,...) parameters 1 must >=1,parameters 2,3 must >=1 or =-1",
			nLogCreatPeriod,nLogMaxKeep,nLogMaxPeriod);
		return -1;
	 }
	if(strlen(pLogFilePath)>MAX_PATH-60)
	{
		wsprintf(szSsmErrMsg,"Error : SsmSetLogAttribute(%d,%d,%d,...)  parameters 4 is too deep!");
		return -1;
	}
	nResult = DSS1SetLogAttribute(nUserOrNet,nLogCreatPeriod,nLogMaxKeep,nLogMaxPeriod, (LPSTR)pLogFilePath);
	return nResult;
}
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

//+++start+++	added by sh for 获取PROGRESS消息, 2008-03-27
int	ISDNGetProgressMsg(int nUserOrNet, int ch, BYTE* pbMsg)
{
	int		nDSS1LinkerNo;
	int		nResult;
	int		nISDNCallAttribute;

	nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

	if(nDSS1LinkerNo == -1)
	{
		wsprintf(szSsmErrMsg,"ISDN Get Progress Msg meet invalid parameter, ch = %d", ch);
		return -1;
	}

	nISDNCallAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

	if (!ValidateDSS1Result(nUserOrNet, nISDNCallAttribute ) )
		return -1;

	nResult = DSS1GetProgressMsg(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, pbMsg);

	if (nResult == -1)
		DSS1GetLastErrMsg(nUserOrNet, (PUCHAR)szSsmErrMsg);

	return nResult;
}
//+++ end +++	added by sh for 获取PROGRESS消息, 2008-03-27

//+++start+++	added by sh for 获取PROGRESS消息, 2008-03-27
int WINAPI SsmISDNGetProgressMsg(int ch, BYTE* pbMsg)
{
#ifdef SHP_A3_TRACE
	
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmISDNGetProgressMsg(%d, %u): ", ch, pbMsg);
	
#endif
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch)) return -1;

	if (pbMsg==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pbMsg is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
	
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

	switch(pCh->nHwChType)
	{
	case ISDN_USER_CH:
		if(!ISDNApiIsOpen()) 
		{
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
#endif
			return -1;
		}
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowOK(ch);//added by liyun
#endif
		return ISDNGetProgressMsg(USER_SIDE, ch, pbMsg);
	case ISDN_NET_CH:
		if(!ISDNApiIsOpen()) 
		{
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
#endif
			return -1;
		}
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowOK(ch);//added by liyun
#endif
		return ISDNGetProgressMsg(NET_SIDE, ch, pbMsg);
	default:
		wErrorCode = C_ERROR_OP_UNOPENED;
		wsprintf(szSsmErrMsg, "SsmISDNGetProgressMsg does not support non ISDN ch %d ", ch);
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError(ch);//added by liyun
#endif
		return -1;
	}
}
//+++ end +++	added by sh for 获取PROGRESS消息, 2008-03-27

//+++start+++	added by wangfeng for sc-5268, 2010.09.07
int	ISDNGetRedirReason(int nUserOrNet, int ch)
{
    int  nDSS1LinkerNo;
    int  nResult = -1;
    int  nChAttribute;
    int  nState;
    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
    PCALL_OP p = pCh->pCallOp;

    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Get Redir Reason meet invalid parameter, ch = %d", ch);
        return -1;
    }

    nState = DSS1GetChStat(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nState))
        return -1;

    nChAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);

    if (!ValidateDSS1Result(nUserOrNet, nChAttribute))
        return -1;
    else if (nChAttribute == ISDN_CALL_OUT_CH)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
        return -1;
    }
    else if (nChAttribute == ISDN_CALL_IN_CH || nChAttribute == ISDN_CALL_INOUT_CH)
    {
        nResult = DSS1GetRedirReason(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);
	}

    return nResult;
}

int ISDNGetRedirectNum(int nUserOrNet, int ch, LPSTR szRedirectNum)
{
	int  nDSS1LinkerNo;
    int  nResult = -1;
    int  nChAttribute;
    int  nState;
    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
    PCALL_OP p = pCh->pCallOp;
	
    nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);
	
    if (nDSS1LinkerNo == -1)
    {
        wsprintf(szSsmErrMsg, "ISDN Get Redir Reason meet invalid parameter, ch = %d", ch);
        return -1;
    }
	
    nState = DSS1GetChStat(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);
	
    if (!ValidateDSS1Result(nUserOrNet, nState))
        return -1;
	
    nChAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs);
	
    if (!ValidateDSS1Result(nUserOrNet, nChAttribute))
        return -1;
    else if (nChAttribute == ISDN_CALL_OUT_CH)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not opened, ch = %d", ch);
        return -1;
    }
    else if (nChAttribute == ISDN_CALL_IN_CH || nChAttribute == ISDN_CALL_INOUT_CH)
    {
        nResult = DSS1GetRedirectNum(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, szRedirectNum);
	}
	
    return nResult;
}
//+++ end +++	added by wangfeng for sc-5268, 2010.09.07


int GetIsdnParameter(PCH_INFO pCh, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,UCHAR ucParamIndex,
                     PUCHAR pucContent, WORD wNumberOfBytesToWrite, LPWORD lpNumberOfBytesWritten)
{
	int		nDSS1LinkerNo;
	int		nResult;
	int		nISDNCallAttribute;
	int		nUserOrNet=USER_SIDE;

	if (pCh->nHwChType == ISDN_USER_CH)
	{
		nUserOrNet=USER_SIDE;
	}
	else if (pCh->nHwChType == ISDN_NET_CH)
	{
		nUserOrNet=NET_SIDE;
	}

	nDSS1LinkerNo = ChToLinker(nUserOrNet, pCh->nAppCh);

	if(nDSS1LinkerNo == -1)
	{
		wsprintf(szSsmErrMsg,"GetIsdnParameter meet invalid parameter, ch = %d", pCh->nAppCh);
		return -1;
	}

	nISDNCallAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[pCh->nAppCh].nTs);

	if (!ValidateDSS1Result(nUserOrNet, nISDNCallAttribute ) )
		return -1;

	nResult = DSS1GetIsdnParameter(nUserOrNet, nDSS1LinkerNo, pAppCh[pCh->nAppCh].nTs, ucMsgTypeCode,ucParamTypeCode,ucParamIndex,pucContent,wNumberOfBytesToWrite,lpNumberOfBytesWritten);

	if (nResult == -1)
		DSS1GetLastErrMsg(nUserOrNet, (PUCHAR)szSsmErrMsg);

	return nResult;
}

int DSS1GetIsdnParameter(int nUserOrNet, int nLinkerNo, int nCircuitNo, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,UCHAR ucParamIndex,
                     PUCHAR pucContent, WORD wNumberOfBytesToWrite, LPWORD lpNumberOfBytesWritten)
{
	if(nUserOrNet==0 || nUserOrNet==1 )
		return DSS1_dll[nUserOrNet].DSS1GetIsdnParameter(nLinkerNo, nCircuitNo, ucMsgTypeCode,ucParamTypeCode,ucParamIndex,pucContent,wNumberOfBytesToWrite,lpNumberOfBytesWritten);
	OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetProgressMsg");
	return -1;
}

int GetISDNRmtAppCh(PCH_INFO pCh)
{
	int		nDSS1LinkerNo;
	int		nResult;
	int		nISDNCallAttribute;
	int		nUserOrNet=USER_SIDE;

	if (pCh->nHwChType == ISDN_USER_CH)
	{
		nUserOrNet=USER_SIDE;
	}
	else if (pCh->nHwChType == ISDN_NET_CH)
	{
		nUserOrNet=NET_SIDE;
	}

	nDSS1LinkerNo = ChToLinker(nUserOrNet, pCh->nAppCh);
	if(nDSS1LinkerNo == -1)
	{
		wsprintf(szSsmErrMsg,"GetIsdnParameter meet invalid parameter, ch = %d", pCh->nAppCh);
		return -1;
	}

	nISDNCallAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[pCh->nAppCh].nTs);
	if (!ValidateDSS1Result(nUserOrNet, nISDNCallAttribute ) )
		return -1;

	nResult = DSS1GetRmtCircuitNo(nUserOrNet, nDSS1LinkerNo, pAppCh[pCh->nAppCh].nTs);
	if (nResult == -1)
		DSS1GetLastErrMsg(nUserOrNet, (PUCHAR)szSsmErrMsg);

	return SsmPcmTsToCh(nDSS1LinkerNo, nResult);
}

int DSS1GetRmtCircuitNo(int nUserOrNet, int nLinkerNo, int nCircuitNo)
{
	if(nUserOrNet==0 || nUserOrNet==1 )
		return DSS1_dll[nUserOrNet].DSS1GetRmtCircuitNo(nLinkerNo, nCircuitNo);
	OutputDebugString("ERROR! nUserOrNet Invalid.DSS1GetRmtCircuitNo");
	return -1;
}

int SetIsdnParameter(PCH_INFO pCh, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,
                     PUCHAR pucContent, WORD wNumberOfBytesToWrite)
{
	int		nDSS1LinkerNo;
	int		nResult;
	int		nISDNCallAttribute;
	int		nUserOrNet=USER_SIDE;

	if (pCh->nHwChType == ISDN_USER_CH)
	{
		nUserOrNet=USER_SIDE;
	}
	else if (pCh->nHwChType == ISDN_NET_CH)
	{
		nUserOrNet=NET_SIDE;
	}

	nDSS1LinkerNo = ChToLinker(nUserOrNet, pCh->nAppCh);

	if(nDSS1LinkerNo == -1)
	{
		wsprintf(szSsmErrMsg,"GetIsdnParameter meet invalid parameter, ch = %d", pCh->nAppCh);
		return -1;
	}

	nISDNCallAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[pCh->nAppCh].nTs);

	if (!ValidateDSS1Result(nUserOrNet, nISDNCallAttribute ) )
		return -1;

	nResult = DSS1SetIsdnParameter(nUserOrNet, nDSS1LinkerNo, pAppCh[pCh->nAppCh].nTs, ucMsgTypeCode,ucParamTypeCode,pucContent,wNumberOfBytesToWrite);

	if (nResult == -1)
		DSS1GetLastErrMsg(nUserOrNet, (PUCHAR)szSsmErrMsg);

	return nResult;
}

int DSS1SetIsdnParameter(int nUserOrNet, int nLinkerNo, int nCircuitNo, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,
                     PUCHAR pucContent, WORD wNumberOfBytesToWrite)
{
	if(nUserOrNet==0 || nUserOrNet==1 )
		return DSS1_dll[nUserOrNet].DSS1SetIsdnParameter(nLinkerNo, nCircuitNo, ucMsgTypeCode,ucParamTypeCode,pucContent,wNumberOfBytesToWrite);
	OutputDebugString("ERROR! nUserOrNet Invalid.DSS1SetIsdnParameter");
	return -1;
}

//++++start++++added by xzw for DS-30118
int SetIsdnParameterA(PCH_INFO pCh, UCHAR ucMsgTypeCode, PUCHAR pucParamTypeCode,
                     PUCHAR pucContent, PUCHAR pucNumberOfBytesToWrite,	WORD wNumberOfUnit)
{
	int		nDSS1LinkerNo;
	int		nResult;
	int		nISDNCallAttribute;
	int		nUserOrNet=USER_SIDE;

	if (pCh->nHwChType == ISDN_USER_CH)
	{
		nUserOrNet=USER_SIDE;
	}
	else if (pCh->nHwChType == ISDN_NET_CH)
	{
		nUserOrNet=NET_SIDE;
	}

	nDSS1LinkerNo = ChToLinker(nUserOrNet, pCh->nAppCh);

	if(nDSS1LinkerNo == -1)
	{
		wsprintf(szSsmErrMsg,"GetIsdnParameter meet invalid parameter, ch = %d", pCh->nAppCh);
		return -1;
	}

	nISDNCallAttribute = DSS1GetCircuitAttribute(nUserOrNet, nDSS1LinkerNo, pAppCh[pCh->nAppCh].nTs);

	if (!ValidateDSS1Result(nUserOrNet, nISDNCallAttribute ) )
		return -1;

	nResult = DSS1SetIsdnParameterA(nUserOrNet, nDSS1LinkerNo, pAppCh[pCh->nAppCh].nTs, ucMsgTypeCode,pucParamTypeCode,pucContent,pucNumberOfBytesToWrite,wNumberOfUnit);

	if (nResult == -1)
		DSS1GetLastErrMsg(nUserOrNet, (PUCHAR)szSsmErrMsg);

	return nResult;
}

int DSS1SetIsdnParameterA(int nUserOrNet, int nLinkerNo, int nCircuitNo, UCHAR ucMsgTypeCode, PUCHAR pucParamTypeCode,
                     PUCHAR pucContent, PUCHAR pucNumberOfBytesToWrite,	WORD wNumberOfUnit)
{
	if(nUserOrNet==0 || nUserOrNet==1 )
		return DSS1_dll[nUserOrNet].DSS1SetIsdnParameterA(nLinkerNo, nCircuitNo, ucMsgTypeCode,pucParamTypeCode,pucContent,pucNumberOfBytesToWrite,	wNumberOfUnit);
	OutputDebugString("ERROR! nUserOrNet Invalid.DSS1SetIsdnParameterA");
	return -1;
}
//++++end++++added by xzw for DS-30118

int	ISDNSetUserInfo(int nUserOrNet, int ch, PUCHAR pUUI,WORD wLen)
{
	int		nDSS1LinkerNo;
	int		nResult;

	nDSS1LinkerNo = ChToLinker(nUserOrNet, ch);

	if(nDSS1LinkerNo == -1)
	{
		wsprintf(szSsmErrMsg,"ISDNSetUserInfo meet invalid parameter, ch = %d", ch);
		return -1;
	}


	nResult = DSS1SetUserInfo(nUserOrNet, nDSS1LinkerNo, pAppCh[ch].nTs, (PUCHAR) pUUI,wLen);

	if (nResult == -1)
		DSS1GetLastErrMsg(nUserOrNet, (PUCHAR)  szSsmErrMsg);

	return nResult;
}

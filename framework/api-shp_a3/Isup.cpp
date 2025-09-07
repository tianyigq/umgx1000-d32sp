//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：Isup.cpp
//摘    要：isup处理呼叫消息部分和其它辅助处理
//
//其呼叫处理流程参照Q.764的呼入呼出状态迁移图
//
#include "platform/compat.h"

#define _ISUP_CPP
#ifdef OS_MSWIN
#include <windows.h>
#endif
#include <stdio.h>
#include <queue>

#include "pcm.h"
#include "shssm.h"
#include "mcmmn/Ss7Msu.h"
#include "../ss7/server.impl-ss7server/MsuQueue.h"
#include "Ss7Clnt.h"   // appended by cxg for multi-DPC,2002.04.02

#include "Isup.h"
#include "tup.h"

#include "Isup_pack.h"
#include "Isup_Unpack.h"
#include "Isup_pcm.h"

extern int  nMaxDpc;
extern BOOL bDVSs7ClntProc;
extern FIFO_QUEUE Q_C4SysCmd[2];

extern SPC  Opc;
extern DPCLIST DpcList[MAX_DPC];
BOOL  bOpenIsupApi = FALSE;
void ClearIsupAutoCallResult(PCH_INFO pCh);
void CalculateIsupCicCtrl(PISUPCIC_INFO p);

void IsupInitLIFO();
void IsupInitFIFO();
void IsupPushLIFO(PISUPCIC_INFO pCic);
void IsupPushFIFO(PISUPCIC_INFO pCic);
int IsupPopLIFO(DWORD dwSearchMode , int nLinkSet);
int IsupPopFIFO(DWORD dwSearchMode , int nLinkSet);
void IsupRmvLIFO(PISUPCIC_INFO pCic);
void IsupRmvFIFO(PISUPCIC_INFO pCic);
void IsupAddToIdleCicQueue(PISUPCIC_INFO pCic);
extern BOOL ValidateMtp3Usable(UCHAR ucLocalPcmNo);   // appended by cxg for multi-DPC,2002.04.02
void IsupCallPendingProc(PCH_INFO pCh);
extern BOOL bAutoHandleIsup;
extern UCHAR CharToIsupPhoNum(char c); //added by xxb,for ISUP地址信号增加备用信号,2005.06.27
extern void debug_print(int level, char *szlog);
//modify "PCH_INFO pCh" to "PISUPCIC_INFO pCic" by xxb, for new no voice res circuit,2005.07.28
void IsupToNextStep(PISUPCIC_INFO pCic, int nNewStep)
{
    PCALL_OP p = &pCic->CallOp;
    DWORD dw = p->wCallStep;
    //+++START+++added by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008/07/04

    if (p->wCallStep != nNewStep)
    {
        dw <<= 16;
        p->dwTimeCnt = 0L;
        p->wCallStep = nNewStep;

        dw |= p->wCallStep;
      

        if (NO_EVENT != nEventWorkMode && pCic->pCh)
        {
            EventFilter(E_CHG_ChState, pCic->pCh->nAppCh, dw);
        }

		//Add for E Card
		if (pCic->pCh)
		{
			pCic->pCh->BargeInOp.bIsNoSound=FALSE;
			pCic->pCh->BargeInOp.dwNoSoundCnt=0L;

			if (pCic->pCh->AdpFltrOp.bIsECard)
			{
				if (nNewStep == S_CALL_TALKING /*|| nNewStep == S_CALL_PICKUPED*/)	//进行回波操作
				{
					if (pCic->pCh->AdpFltrOp.bAdaptiveFilterCfgValue	//配置项为开启回波
						&& (!pCic->pCh->AdpFltrOp.bTalkWithFax)		//此时没有与传真通道相连
						)
					{
						SetAdaptiveFilter(pCic->pCh,TRUE);		//开启回波，内部会管理回波的真实状态。
					}		
				}
				else if (nNewStep == S_CALL_STANDBY)	//空闲
				{
					if (pCic->pCh->AdpFltrOp.bAdaptiveFilterCfgValue)	//配置项为开启回波
					{
						SetAdaptiveFilter(pCic->pCh,FALSE);		//关闭回波，内部会管理回波的真实状态。
					}
				}
			}
		}
		//End add for E Card
    }

    //+++END+++added by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008/07/04
    //+++START+++masked by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008/07/04
    /*
    dw<<=16;
    p->dwTimeCnt = 0L;
    p->wCallStep = nNewStep;

    dw |= p->wCallStep;
    if (NO_EVENT != nEventWorkMode && pCic->pCh) {
     EventFilter(E_CHG_ChState, pCic->pCh->nAppCh, dw);
    }
    */
    //+++END+++masked by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008/07/04
}


void SetIsupAutoDialResult(PISUPCIC_INFO pCic, WORD wDialResult) // added by xxb, for new no voice res circuit,2005.07.28
{
    PCALL_OP p = &pCic->CallOp;
    p->wAutoDialResult = wDialResult;

    if (NO_EVENT != nEventWorkMode && pCic->pCh)
    {
        EventFilter(E_PROC_AutoDial, pCic->pCh->nAppCh, p->wAutoDialResult);
    }
}

BOOL CheckIsupSupport()
{
    int i;
	IsupCfg.wMaxIsupPcm = 0;

    for (i = 0; i < nMaxPcm; i++)
    {
        if (PcmInfo[i].nState != PCM_USABLE) continue;

        if (-1 != PcmInfo[i].nBId) //added by xxb, for new no voice res circuit,2005.07.28
        {
            if (Board[PcmInfo[i].nBId].bRunAsSpy)continue;//added by ouyang for spy,2003.7.28
        }

        if ((PcmInfo[i].nSSx == 7) && (PcmInfo[i].nSs7_XUP == 1))
			IsupCfg.wMaxIsupPcm ++;

    }

	if(IsupCfg.wMaxIsupPcm > 0)
        return TRUE;

    bAutoHandleIsup = FALSE;

    return FALSE;
}

BOOL InitIsupPcmInfo()
{
    PISUP_PCM p;
	int k,tot,u;

	IsupCfg.pIsupPcm = (PISUP_PCM) GlobalAlloc(GPTR, IsupCfg.wMaxIsupPcm*sizeof(ISUP_PCM));

    if (IsupCfg.pIsupPcm == NULL)
    {
        strcpy(szSsmErrMsg, "Init Failure: not enough memory for ISUP-PCM list!");
		debug_print(LOG_ERR,szSsmErrMsg);
        return FALSE;
    }
	memset(IsupCfg.pIsupPcm, 0, IsupCfg.wMaxIsupPcm*sizeof(ISUP_PCM));

    for (k = 0; k < MAX_ISUP_LINK; k++)
        IsupCfg.wLocalPcmNoToPcmIdx[k] = INVALID_ISUPPCM_INDEX;

    for (k = 0, tot = 0; k < nMaxPcm; k++)
    {
        if (PcmInfo[k].nState != PCM_USABLE) continue;

        if (Board[PcmInfo[k].nBId].bRunAsSpy)continue;//added by ouyang for spy,2003.7.28

        if ((PcmInfo[k].nSSx == 7)
                && (PcmInfo[k].nSs7_XUP == 1)) //Isup for isup
        {
            p = IsupCfg.pIsupPcm + tot;

            p->ucLocalPcmNo = (UCHAR) k;
            p->ucIsSs7Link = (PcmInfo[k].bTS16AsCircuit) ? 0 : 1;

            IsupCfg.wLocalPcmNoToPcmIdx[k] = tot;

            tot++;
        }
    }

	for(u=0; u<IsupCfg.wMaxIsupPcm; u++)
    {
        p = IsupCfg.pIsupPcm + u;


        p->dwLocalBlockReason = 0L;
        p->dwUnavailableFlag  = 0x03; //appended by cxg, 2002.09.02
        p->wBlockStatus = 0x0000;

        p->wCGRSStep[0] = S_ISUP_UNAVAILABLE;
        p->wHGBSStep[0] = S_ISUP_UNAVAILABLE;
        p->wMGBSStep[0] = S_ISUP_UNAVAILABLE;
        p->wCGRSStep[1] = S_ISUP_UNAVAILABLE;
        p->wHGBSStep[1] = S_ISUP_UNAVAILABLE;
        p->wMGBSStep[1] = S_ISUP_UNAVAILABLE;

        //+++start+++ added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27
        p->dwBlockRemoteWithMGBStatus = S_ISUP_IDLE;
        p->dwBlockRemoteWithHGBStatus = S_ISUP_IDLE;
        //+++ end +++ added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27

        p->wIsupPcmSync = 0xffff;  // appended by cxg for V3.31,南京
    }

    return TRUE;
}

void FreeIsupPcmInfo()
{
    if (IsupCfg.pIsupPcm)
        IsupCfg.pIsupPcm = (PISUP_PCM) GlobalFree((HGLOBAL)IsupCfg.pIsupPcm);
}

BOOL ReadIsupConfig(LPSTR lpstrCfgFile)
{
    WORD w, i;
    char strRead[300], lpKey[50], szErrReason[200];
    int n1, n2;
    UCHAR ucParaCnt;  //added by yxh for 改进SS7收号规则, 2003.11.14
    int n3,k;     //added by yxh for 改进SS7收号规则, 2003.11.14

    char lpSec[100];
    lstrcpy(lpSec, "ISUP");

#ifdef OS_MSWIN
    //wsprintf(szSsmErrMsg,"ShCti驱动程序启动失败：检测到配置文件下列错误:\n\n%s\n[%s]\n",lpstrCfgFile, lpSec);//masked by zyq for 060901-bug-美国 OptiStaff-SsmGetLastErrMsg返回中文信息, 2006.09.04
    wsprintf(szSsmErrMsg, "Initialization failed ：error in config file :\n\n%s\n[%s]\n", lpstrCfgFile, lpSec);//added by zyq for 060901-bug-美国 OptiStaff-SsmGetLastErrMsg返回中文信息, 2006.09.04

#elif defined(OS_UNIX)
    wsprintf(szSsmErrMsg, "Initialization failed when reading configuration file:\n\n%s\n[%s]\n", lpstrCfgFile, lpSec);
#endif

    IsupCfg.bCircuitReset = (BOOL) GetPrivateProfileInt(lpSec, "CircuitReset", 1, lpstrCfgFile);

    //+++begin+++ added by xxb,for ISUP地址信号增加备用信号,2005.06.27
    IsupCfg.AddressSignal[0] = '0';
    IsupCfg.AddressSignal[1] = '1';
    IsupCfg.AddressSignal[2] = '2';
    IsupCfg.AddressSignal[3] = '3';
    IsupCfg.AddressSignal[4] = '4';
    IsupCfg.AddressSignal[5] = '5';
    IsupCfg.AddressSignal[6] = '6';
    IsupCfg.AddressSignal[7] = '7';
    IsupCfg.AddressSignal[8] = '8';
    IsupCfg.AddressSignal[9] = '9';
    IsupCfg.AddressSignal[10] = 0;
    IsupCfg.AddressSignal[11] = 0;
    IsupCfg.AddressSignal[12] = 0;
    IsupCfg.AddressSignal[13] = 0;
    IsupCfg.AddressSignal[14] = 0;
    IsupCfg.AddressSignal[15] = 0xf;

    for (i = 10; i < 15; i++)
    {
        wsprintf(lpKey, "AddressSignal[%d]", i);
        DWORD dwResult = GetPrivateProfileString(lpSec, lpKey, "", strRead, sizeof(strRead) - 1, lpstrCfgFile);

        if (isdigit(strRead[0])&&strRead[0]!='0')//0本来就是默认值不用退出配置，网页限制1-9不能输入。
        {
            wsprintf(szErrReason, "%s=%s config error!\n", lpKey, strRead);
            strcat(szSsmErrMsg, szErrReason);
            return FALSE;
        }

        if (dwResult && strlen(strRead) > 0) IsupCfg.AddressSignal[i] = strRead[0];
    }//+++end+++ added by xxb,for ISUP地址信号增加备用信号,2005.06.27

    //------------------------------------------------------------------
    // read call-out-parameters from configuration file
    //------------------------------------------------------------------

    // added by yxh for IsupWaitRemotePickUp, 2005.11.28
    IsupCfg.wIsupMaxWaitAutoDialAnswerTime = (BOOL) GetPrivateProfileInt(lpSec, "MaxWaitAutoDialAnswerTime", 180, lpstrCfgFile);

    IsupCfg.wIsupMaxWaitAutoDialAnswerTime = (IsupCfg.wIsupMaxWaitAutoDialAnswerTime * 1000) / 8;

    IsupCfg.bDVIsupCallProc = (UCHAR) GetPrivateProfileInt(lpSec, "DebugViewIsupCallProc", 0, lpstrCfgFile);

// GetPrivateProfileString(lpSec, "CalloutCallerId", "", strRead,21,lpstrCfgFile); //masked by sh for ISUP设置主叫号码长度由20改为50位, 2007.6.12
    GetPrivateProfileString(lpSec, "CalloutCallerId", "", strRead, 100, lpstrCfgFile);  //added by sh for ISUP设置主叫号码长度由20改为50位, 2007.6.12

    w = strlen(strRead);

// if(w > 20) //masked by sh for ISUP设置主叫号码长度由20改为50位, 2007.6.12
    if (w >= TxCallerIdBUFSIZE) //added by sh for ISUP设置主叫号码长度由20改为50位, 2007.6.12
    {
        wsprintf(szErrReason, "CalloutCallerId=%s\n\nlength=%d of caller-ID out of range!", strRead,w);
        strcat(szSsmErrMsg, szErrReason);
		debug_print(LOG_ERR,szSsmErrMsg);
        return FALSE;
    }

// memset(IsupCfg.szCalloutCallerId,0,21);  //modified by cxq for isup 主叫号码,2005.6.29 //masked by sh for ISUP设置主叫号码长度由20改为50位, 2007.6.12
    memset(IsupCfg.szCalloutCallerId, 0, TxCallerIdBUFSIZE);  //added by sh for ISUP设置主叫号码长度由20改为50位, 2007.6.12

    for (i = 0; i < w; i++)
    {
        if (CharToIsupPhoNum(strRead[i]) == 0xff) //added by xxb,for ISUP地址信号增加备用信号,2005.06.27
        {
            wsprintf(szErrReason, "CalloutCallerId=%s\n\nphone number must be 0..9!", strRead);
            strcat(szSsmErrMsg, szErrReason);
			debug_print(LOG_ERR,szSsmErrMsg);
            return FALSE;
        }

        IsupCfg.szCalloutCallerId[i] = strRead[i];
    }

	//格式CalloutCallerId[n] 优先于格式CalloutCallerId
	//modify by yy for SC-5855
	for (k = 0; k < nMaxPcm; k++)
    {
		wsprintf(lpKey, "CalloutCallerId[%d]",k);

		GetPrivateProfileString(lpSec, lpKey, "Unknown", strRead, 100, lpstrCfgFile);
		
		WORD w = strlen(strRead);
		
		if (w >= TxCallerIdBUFSIZE) //modified by yjl for SC-1565,2008.9.4
		{
			wsprintf(szErrReason, "CalloutCallerId[%d]=%s\n\nlength=%d of caller-ID out of range!", k, strRead, w);
			strcat(szSsmErrMsg, szErrReason);
			debug_print(LOG_ERR,szSsmErrMsg);
			return FALSE;
		}
		
		memset(IsupCfg.szCalloutCallerIdPcm[k], 0, TxCallerIdBUFSIZE);
		
		//如果当前Pcm没有找到配置项CalloutCallerId[k] 则使用CalloutCallerId
		if (strcmp(strRead,"Unknown"))
		{
			for (WORD i = 0; i < w; i++)
			{
				if (CharToIsupPhoNum(strRead[i]) == 0xff) //added by xxb,for ISUP地址信号增加备用信号,2005.06.27
				{
					wsprintf(szErrReason, "CalloutCallerId=%s\n\nphone number must be 0..9!", strRead);
					strcat(szSsmErrMsg, szErrReason);
					debug_print(LOG_ERR,szSsmErrMsg);
					return FALSE;
				}
				IsupCfg.szCalloutCallerIdPcm[k][i] = strRead[i];
			}
		}
		else
		{
			lstrcpy(IsupCfg.szCalloutCallerIdPcm[k],IsupCfg.szCalloutCallerId);
		}
	}
	//modify by yy for SC-5855

    IsupCfg.ucSendSTSignal = (UCHAR) GetPrivateProfileInt(lpSec, "SetSTSignal", 0, lpstrCfgFile);
	IsupCfg.ucSendCalledSTSignal = (UCHAR) GetPrivateProfileInt(lpSec, "SetCalledSTSignal", 0, lpstrCfgFile);//added by yy for OS-1728, 2012.08.02

    // added by cxq for 用户业务信息,2005.6.29
    memset(IsupCfg.szSubscriberSI, 0, 20);
    i = GetPrivateProfileInt(lpSec, "bSubscriberSI", 0, lpstrCfgFile);

    if (i > 0)
    {
        GetPrivateProfileString(lpSec, "SubscriberSI", "", strRead, 100, lpstrCfgFile);
		const int SubSISize = 11;
		int nSubscriberSI[SubSISize];
		
		memset(nSubscriberSI, 0x0, sizeof(int)* SubSISize);
        sscanf(strRead, "%x,%x,%x,%x,%x,%x,%x,%x,%x,%x,%x",
               &nSubscriberSI[0], &nSubscriberSI[1], &nSubscriberSI[2],
               &nSubscriberSI[3], &nSubscriberSI[4], &nSubscriberSI[5],
               &nSubscriberSI[6], &nSubscriberSI[7], &nSubscriberSI[8],
               &nSubscriberSI[9], &nSubscriberSI[10]);

		for (int ii = 0; ii < SubSISize; ++ii)
		{
    		IsupCfg.szSubscriberSI[ii] = (char)nSubscriberSI[ii];
		}
        /*sscanf(strRead, "%x,%x,%x,%x,%x,%x,%x,%x,%x,%x,%x",
               &IsupCfg.szSubscriberSI[0], &IsupCfg.szSubscriberSI[1], &IsupCfg.szSubscriberSI[2],
               &IsupCfg.szSubscriberSI[3], &IsupCfg.szSubscriberSI[4], &IsupCfg.szSubscriberSI[5],
               &IsupCfg.szSubscriberSI[6], &IsupCfg.szSubscriberSI[7], &IsupCfg.szSubscriberSI[8],
               &IsupCfg.szSubscriberSI[9], &IsupCfg.szSubscriberSI[10], &IsupCfg.szSubscriberSI[11]);*/
    }

    // added by cxq for 任选前向呼叫表示语,2005.9.14
    IsupCfg.bOptionalFCI = GetPrivateProfileInt(lpSec, "bOptionalFCI", 0, lpstrCfgFile);

    if (IsupCfg.bOptionalFCI)
    {
        GetPrivateProfileString(lpSec, "OptionalFCI", "", strRead, 100, lpstrCfgFile);
        sscanf(strRead, "%x", &n1);
        IsupCfg.cOptionalFCI = n1;
    }

    //------------------------------------------------------------------
    // read call-in-parameters from configuration file
    //------------------------------------------------------------------

    IsupCfg.bAutoSendACM = (BOOL) GetPrivateProfileInt(lpSec, "AutoSendACM", 1, lpstrCfgFile);

    // added by liuby for 等待设置主叫号码 04.7.27
    IsupCfg.bAutoSendINF = (BOOL) GetPrivateProfileInt(lpSec, "AutoSendINF", 1, lpstrCfgFile);

    GetPrivateProfileString(lpSec, "DefaultIAM_CAT", "0x0a", strRead, 20, lpstrCfgFile);

    sscanf(strRead, "%x", &n1);

    IsupCfg.ucCAT = (UCHAR)n1;

    GetPrivateProfileString(lpSec, "DefaultIAM_ForwardCallInd", "0x0040", strRead, 20, lpstrCfgFile);

    sscanf(strRead, "%x", &n1);

    IsupCfg.wForwardCallInd = (WORD)n1;

    GetPrivateProfileString(lpSec, "DefaultCauseInd", "0x0000", strRead, 20, lpstrCfgFile);

    sscanf(strRead, "%x", &n1);

    IsupCfg.wCauseParam = (WORD)n1;

    GetPrivateProfileString(lpSec, "DefaultBackwardCallInd", "0x1416", strRead, 20, lpstrCfgFile);

    sscanf(strRead, "%x", &n1);

    IsupCfg.wBackwardCallInd = (WORD)n1;

    GetPrivateProfileString(lpSec, "DefaultIAM_CallerParam", "0x1001", strRead, 20, lpstrCfgFile);

    sscanf(strRead, "%x", &n1);

    IsupCfg.wCallerNumParam = (WORD)n1;

    // added by liuby for 原被叫地址 04.8.2
    GetPrivateProfileString(lpSec, "DefaultIAM_OriginalCalleeParam", "0x1001", strRead, 20, lpstrCfgFile);

    sscanf(strRead, "%x", &n1);

    IsupCfg.wOriginalCalleeParam = (WORD)n1;

	//add by yjl for SC-3391 设置改发的号码，2009/8/24
    GetPrivateProfileString(lpSec, "DefaultIAM_RedirectingNumber", "0x1001", strRead, 20, lpstrCfgFile);
	
    sscanf(strRead, "%x", &n1);
	
    IsupCfg.wRedirectingNumberParam = (WORD)n1;

    // added by ouyang for TMR可配置,2003.12.31
    GetPrivateProfileString(lpSec, "DefaultIAM_TransmissionMediumRequirment", "0x02", strRead, 20, lpstrCfgFile);

    sscanf(strRead, "%x", &n1);

    IsupCfg.ucTransmissionMediumRequire = (UCHAR)n1;

	//add by pgy SC-3618
	for (w=0;w<40;w++)
	{
		sprintf(lpKey, "DefaultIAM_TransmissionMediumRequirment[%d]", w);
		GetPrivateProfileString(lpSec, lpKey, "0x02", strRead, 20, lpstrCfgFile);
		
		sscanf(strRead, "%x", &n1);
		IsupCfg.ucTransmissionMediumRequireList[w] = (UCHAR)n1; 
	}
	//end add by pgy for SC-3618


    GetPrivateProfileString(lpSec, "DefaultIAM_CalleeParam", "0x1003", strRead, 20, lpstrCfgFile);

    sscanf(strRead, "%x", &n1);

    IsupCfg.wPhoNumParam = (WORD)n1;

    GetPrivateProfileString(lpSec, "DefaultNatureOfConnectionInd", "0x00", strRead, 20, lpstrCfgFile);

    sscanf(strRead, "%x", &n1);

    IsupCfg.ucNatureOfConnectionInd = (UCHAR)n1;

    // added by cxq, for Isup 呼叫被拒设置为其它情况, 2005.12.15
    GetPrivateProfileString(lpSec, "DefaultHangupRELInd", "0x15", strRead, 20, lpstrCfgFile);

    sscanf(strRead, "%x", &n1);

    switch (n1)
    {
    case C_ISUP_REL_UNN:
    case C_ISUP_REL_NORMAL_REL:
    case C_ISUP_REL_BUSY:
    case C_ISUP_REL_NOREPLY:
    case C_ISUP_REL_DENY:
    case C_ISUP_REL_LACKADDR:
    case C_ISUP_REL_NORMAL:
    case C_ISUP_REL_BLOCK:
        IsupCfg.dwREL_DENY_SetToOther = n1;
        break;
    default:
        IsupCfg.dwREL_DENY_SetToOther = C_ISUP_REL_DENY;
        break;
    }

    IsupCfg.ucDefaultRcvPhoNumLen = (UCHAR) GetPrivateProfileInt(lpSec, "DefaultRcvPhoNumLen", 0, lpstrCfgFile);

    if (IsupCfg.ucDefaultRcvPhoNumLen > 40)
    {
        wsprintf(szErrReason, "DefaultRcvPhoNumLen=%d\n\nValue of DefaultRcvPhoNumLen out of range!", IsupCfg.ucDefaultRcvPhoNumLen);
        strcat(szSsmErrMsg, szErrReason);
		debug_print(LOG_ERR,szSsmErrMsg);
        return FALSE;
    }

    if (IsupCfg.ucDefaultRcvPhoNumLen) // 采用定长收号方式
    {
        IsupCfg.bNeedCallerId = (BOOL) GetPrivateProfileInt(lpSec, "DefaultRcvCallerID", 0, lpstrCfgFile);
    }
    else if (!(IsupCfg.wMaxRule = (WORD)GetPrivateProfileInt(lpSec, "MaxPhoNumRule", 0, lpstrCfgFile)))
    {
        wsprintf(szErrReason, "MaxPhoNumRule=%d\n\nMaxPhoNumRule must be specified with value greater than 0!", IsupCfg.wMaxRule);
        strcat(szSsmErrMsg, szErrReason);
		debug_print(LOG_ERR,szSsmErrMsg);
        return FALSE;
    }
    else
    {
        if ((IsupCfg.pRule = (PISUP_RULE)GlobalAlloc(GPTR, IsupCfg.wMaxRule * sizeof(ISUP_RULE))) == NULL)
        {
            strcpy(szSsmErrMsg, "Init Failure: not enough memory for Isup phone number rule list!");
			debug_print(LOG_ERR,szSsmErrMsg);
            return FALSE;
        }

        IsupCfg.ucMaxPrefixLen = 0;

        for (w = 0; w < IsupCfg.wMaxRule; w++)
        {
            PCHAR pC;
            PISUP_RULE p = IsupCfg.pRule + w;
            sprintf(lpKey, "Rule[%d]", w);

            GetPrivateProfileString(lpSec, lpKey, "", strRead, 40, lpstrCfgFile);
            pC = strRead;

            if (strlen(strRead) == 0)
            {
                IsupCfg.pRule = (PISUP_RULE) GlobalFree((HGLOBAL)IsupCfg.pRule);
                wsprintf(szErrReason, "%s=\n\n%s must be specified!", lpKey, lpKey);
                strcat(szSsmErrMsg, szErrReason);
				debug_print(LOG_ERR,szSsmErrMsg);
                return FALSE;
            }
            else if (strRead[0] != '"' || strstr(&strRead[1], "\"") == NULL)
            {
                IsupCfg.pRule = (PISUP_RULE) GlobalFree((HGLOBAL)IsupCfg.pRule);
                wsprintf(szErrReason, "%s=%s\n\nprefix-format error!", lpKey, strRead);
                strcat(szSsmErrMsg, szErrReason);
				debug_print(LOG_ERR,szSsmErrMsg);
                return FALSE;
            }

            pC = strRead + 1;

            p->ucPrefixLen = 0;
            memset(p->szPrefix, 0, ISUP_MAX_PREFIX);

            while (*pC != '"' && p->ucPrefixLen < ISUP_MAX_PREFIX)
            {
                if (*pC < 0x30 || *pC > 0x39)
                {
                    IsupCfg.pRule = (PISUP_RULE) GlobalFree((HGLOBAL)IsupCfg.pRule);
                    wsprintf(szErrReason, "%s=%s\n\nprefix must be number 0..9!", lpKey, strRead);
                    strcat(szSsmErrMsg, szErrReason);
					debug_print(LOG_ERR,szSsmErrMsg);
                    return FALSE;
                }

                p->szPrefix[p->ucPrefixLen++] = *pC;

                pC++;
            }

            pC += 2;

            if (p->ucPrefixLen == 0)
            {
                IsupCfg.pRule = (PISUP_RULE) GlobalFree((HGLOBAL)IsupCfg.pRule);
                wsprintf(szErrReason, "%s=%s\n\nprefix can not be empty!", lpKey, strRead);
                strcat(szSsmErrMsg, szErrReason);
				debug_print(LOG_ERR,szSsmErrMsg);
                return FALSE;
            }

            //+++START+++added by yxh for 改进SS7收号规则, 2003.11.14
            ucParaCnt = 0;

            for (i = 0; i < strlen(pC); i++)
            {
                if (pC[i] == ',')
                    ucParaCnt++;
            }

            if (ucParaCnt == 1)
            {
                sscanf(pC, "%d,%d", &n1, &n2);
                n3 = 0;
            }
            else if (ucParaCnt == 2)
            {
                sscanf(pC, "%d,%d,%d", &n1, &n2, &n3);
            }
            else
            {
                IsupCfg.pRule = (PISUP_RULE) GlobalFree((HGLOBAL)IsupCfg.pRule);
                wsprintf(szErrReason, "%s=%s\n\nprefix-format error!!", lpKey, strRead);
                strcat(szSsmErrMsg, szErrReason);
				debug_print(LOG_ERR,szSsmErrMsg);
                return FALSE;
            }

            p->ucMaxPhoNum = (UCHAR) n1;

            p->bNeedCallerId = (UCHAR) n2;
            p->bPhoNumIsUnfixed = (UCHAR) n3;
            //+++ END +++added by yxh for 改进SS7收号规则, 2003.11.14

            //+++START+++masked by yxh for 改进SS7收号规则, 2003.11.14
            /*
            sscanf(pC,"%d,%d",&n1,&n2);
            p->ucMaxPhoNum = (UCHAR) n1;
            p->bNeedCallerId = (BOOL) n2;
            */
            //+++ END +++masked by yxh for 改进SS7收号规则, 2003.11.14

            if (p->ucMaxPhoNum < p->ucPrefixLen)
            {
                IsupCfg.pRule = (PISUP_RULE) GlobalFree((HGLOBAL)IsupCfg.pRule);
                wsprintf(szErrReason, "%s=%s\n\nMaxPhoNum must be greater or equal to length of prefix!", lpKey, strRead);
                strcat(szSsmErrMsg, szErrReason);
				debug_print(LOG_ERR,szSsmErrMsg);
                return FALSE;
            }

            if (p->ucPrefixLen > IsupCfg.ucMaxPrefixLen)
                IsupCfg.ucMaxPrefixLen = p->ucPrefixLen;
        }
    }

    // added by xxb, for 呼入摘机发送消息ANM/CON可配置,2005.05.27
    GetPrivateProfileString(lpSec, "DefaultCalledPickupMsg", "0x09", strRead, 20, lpstrCfgFile);

    sscanf(strRead, "%x", &n1);

    if (n1 != 0x07 && n1 != 0x09) n1 = 0x09;

    IsupCfg.ucCalledPickupMsgInd = (UCHAR)n1;

    //added by mengjin for RingToPending,2005.7.11
    IsupCfg.bRingToPending = (BOOL) GetPrivateProfileInt(lpSec, "RingToPending", 0, lpstrCfgFile);

    //added by xxb, for 060310-new-广州国联-Isup中增加配置项，选择原始被叫号码或者改发号码为第一被叫号码,2006.04.04
    IsupCfg.bSaveRGNTo1stPhoNumStr = (BOOL) GetPrivateProfileInt(lpSec, "SaveRGNTo1stPhoNumStr", 1, lpstrCfgFile);

	int nCnt;
	char *pHex;

    //+++start+++ added by xxb,for 060405-new-上海欣国-Isup驱动提供UserTouserInfo参数的配置项,2006.08.23
    IsupCfg.nUsr2UsrInfoLen = 0;

    GetPrivateProfileString(lpSec, "Usr2UsrInfo", "", strRead, 300, lpstrCfgFile);


    pHex = strRead;

    memset(IsupCfg.Usr2UsrInfo, 0, 131);

    nCnt = 0;

    while (*pHex != '\0')
    {
        switch (*pHex)
        {
        case '0':

            if (*(pHex + 1) == 'x' || *(pHex + 1) == 'X')
            {
                pHex += 2; continue;
            }
            else
            {
                if (nCnt == 2)
                {
                    IsupCfg.nUsr2UsrInfoLen++;nCnt = 0;
                }

                nCnt++;

                IsupCfg.Usr2UsrInfo[IsupCfg.nUsr2UsrInfoLen] <<= 4;
            }

            break;

        case '1':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
        case '7':
        case '8':
        case '9':

            if (nCnt == 2)
            {
                IsupCfg.nUsr2UsrInfoLen++;nCnt = 0;
            }

            nCnt++;

            IsupCfg.Usr2UsrInfo[IsupCfg.nUsr2UsrInfoLen] <<= 4;
            IsupCfg.Usr2UsrInfo[IsupCfg.nUsr2UsrInfoLen] += *pHex - '0';
            break;
        case 'a':
        case 'A':

            if (nCnt == 2)
            {
                IsupCfg.nUsr2UsrInfoLen++;nCnt = 0;
            }

            nCnt++;

            IsupCfg.Usr2UsrInfo[IsupCfg.nUsr2UsrInfoLen] <<= 4;
            IsupCfg.Usr2UsrInfo[IsupCfg.nUsr2UsrInfoLen] += 0xa;
            break;
        case 'b':
        case 'B':

            if (nCnt == 2)
            {
                IsupCfg.nUsr2UsrInfoLen++;nCnt = 0;
            }

            nCnt++;

            IsupCfg.Usr2UsrInfo[IsupCfg.nUsr2UsrInfoLen] <<= 4;
            IsupCfg.Usr2UsrInfo[IsupCfg.nUsr2UsrInfoLen] += 0xb;
            break;
        case 'c':
        case 'C':

            if (nCnt == 2)
            {
                IsupCfg.nUsr2UsrInfoLen++;nCnt = 0;
            }

            nCnt++;

            IsupCfg.Usr2UsrInfo[IsupCfg.nUsr2UsrInfoLen] <<= 4;
            IsupCfg.Usr2UsrInfo[IsupCfg.nUsr2UsrInfoLen] += 0xc;
            break;
        case 'd':
        case 'D':

            if (nCnt == 2)
            {
                IsupCfg.nUsr2UsrInfoLen++;nCnt = 0;
            }

            nCnt++;

            IsupCfg.Usr2UsrInfo[IsupCfg.nUsr2UsrInfoLen] <<= 4;
            IsupCfg.Usr2UsrInfo[IsupCfg.nUsr2UsrInfoLen] += 0xd;
            break;
        case 'e':
        case 'E':

            if (nCnt == 2)
            {
                IsupCfg.nUsr2UsrInfoLen++;nCnt = 0;
            }

            nCnt++;

            IsupCfg.Usr2UsrInfo[IsupCfg.nUsr2UsrInfoLen] <<= 4;
            IsupCfg.Usr2UsrInfo[IsupCfg.nUsr2UsrInfoLen] += 0xe;
            break;
        case 'f':
        case 'F':

            if (nCnt == 2)
            {
                IsupCfg.nUsr2UsrInfoLen++;nCnt = 0;
            }

            nCnt++;

            IsupCfg.Usr2UsrInfo[IsupCfg.nUsr2UsrInfoLen] <<= 4;
            IsupCfg.Usr2UsrInfo[IsupCfg.nUsr2UsrInfoLen] += 0xf;
            break;
        default:

            if (nCnt)
            {
                IsupCfg.nUsr2UsrInfoLen++;nCnt = 0;
            }

            break;
        }

        pHex++;
    }

    if (nCnt)
    {
        IsupCfg.nUsr2UsrInfoLen++;
    }

    //+++end+++ added by xxb,for 060405-new-上海欣国-Isup驱动提供UserTouserInfo参数的配置项,2006.08.23
	//+++START+++added by xxb for SC-2258 ISUP呼叫需要增加LOCATION NUMBER参数信息/2009/03/19
	IsupCfg.Len_LocationNumber = 0;
	GetPrivateProfileString(lpSec, "LocationNumber", "", strRead,300,lpstrCfgFile);	
	
	pHex = strRead;
	memset(IsupCfg.LocationNumber, 0, sizeof(IsupCfg.LocationNumber));
	nCnt = 0;
	while(*pHex != '\0')
	{
		switch(*pHex){
		case '0':
			if(*(pHex+1)=='x' || *(pHex+1)=='X') { pHex+=2; continue;}
			else {
				if(nCnt==2) {IsupCfg.Len_LocationNumber++;nCnt=0;}
				nCnt++;
				IsupCfg.LocationNumber[IsupCfg.Len_LocationNumber]<<=4;
			}
			break;
		case '1':
		case '2':
		case '3':
		case '4':
		case '5':
		case '6':
		case '7':
		case '8':
		case '9':
			if(nCnt==2) {IsupCfg.Len_LocationNumber++;nCnt=0;}
			nCnt++;
			IsupCfg.LocationNumber[IsupCfg.Len_LocationNumber]<<=4;
			IsupCfg.LocationNumber[IsupCfg.Len_LocationNumber] += *pHex - '0';
			break;
		case 'a':
		case 'A':
			if(nCnt==2) {IsupCfg.Len_LocationNumber++;nCnt=0;}
			nCnt++;
			IsupCfg.LocationNumber[IsupCfg.Len_LocationNumber]<<=4;
			IsupCfg.LocationNumber[IsupCfg.Len_LocationNumber] += 0xa;
			break;
		case 'b':
		case 'B':
			if(nCnt==2) {IsupCfg.Len_LocationNumber++;nCnt=0;}
			nCnt++;
			IsupCfg.LocationNumber[IsupCfg.Len_LocationNumber]<<=4;
			IsupCfg.LocationNumber[IsupCfg.Len_LocationNumber] += 0xb;
			break;
		case 'c':
		case 'C':
			if(nCnt==2) {IsupCfg.Len_LocationNumber++;nCnt=0;}
			nCnt++;
			IsupCfg.LocationNumber[IsupCfg.Len_LocationNumber]<<=4;
			IsupCfg.LocationNumber[IsupCfg.Len_LocationNumber] += 0xc;
			break;
		case 'd':
		case 'D':
			if(nCnt==2) {IsupCfg.Len_LocationNumber++;nCnt=0;}
			nCnt++;
			IsupCfg.LocationNumber[IsupCfg.Len_LocationNumber]<<=4;
			IsupCfg.LocationNumber[IsupCfg.Len_LocationNumber] += 0xd;
			break;
		case 'e':
		case 'E':
			if(nCnt==2) {IsupCfg.Len_LocationNumber++;nCnt=0;}
			nCnt++;
			IsupCfg.LocationNumber[IsupCfg.Len_LocationNumber]<<=4;
			IsupCfg.LocationNumber[IsupCfg.Len_LocationNumber] += 0xe;
			break;
		case 'f':
		case 'F':
			if(nCnt==2) {IsupCfg.Len_LocationNumber++;nCnt=0;}
			nCnt++;
			IsupCfg.LocationNumber[IsupCfg.Len_LocationNumber]<<=4;
			IsupCfg.LocationNumber[IsupCfg.Len_LocationNumber] += 0xf;
			break;
		default:
			if(nCnt) {IsupCfg.Len_LocationNumber++;nCnt=0;}
			break;
		}
		
		pHex++;
	}
	if(nCnt) {
		IsupCfg.Len_LocationNumber++;
	}
	//+++END+++added by xxb for SC-2258 ISUP呼叫需要增加LOCATION NUMBER参数信息/2009/03/19
    wsprintf(szSsmErrMsg, "");

    return TRUE;
}


BOOL InitIsupCicInfo(void)
{
	int	pcm, ts;
    WORD wMaxCic;
    PISUPCIC_INFO pCic;
    ISUP_PARAM *pParam; //added by xxb,for 060405-new-上海欣国-Isup驱动提供UserTouserInfo参数的配置项,2006.08.23
    PPCM_INFO pX;

    // calculate total Circuits to handle
    //+++start+++ modified by xxb for 060213-Bug-北京敏讯通,2006.2.14
    wMaxCic = 0;
	for(pcm=0; pcm<IsupCfg.wMaxIsupPcm; pcm++)
    {
        PISUP_PCM pM = IsupCfg.pIsupPcm + pcm;
        pX = &PcmInfo[pM->ucLocalPcmNo];

        for (ts = 0; ts < 32; ts++)
        {
            if (pX->nBId >= 0 && pX->nBCh[ts] == -1) continue;

            if (PcmInfo[pM->ucLocalPcmNo].nSs7SignalingTS & (1<<ts)) continue;

            wMaxCic++;
        }
    }//+++end+++ modified by xxb for 060213-Bug-北京敏讯通,2006.2.14

    IsupCfg.pCicInfo = (PISUPCIC_INFO) GlobalAlloc(GPTR, wMaxCic * sizeof(ISUPCIC_INFO));

    if (IsupCfg.pCicInfo == NULL)
    {
        strcpy(szSsmErrMsg, "Init Failure: not enough memory for CIC_INFO list!");
		debug_print(LOG_ERR,szSsmErrMsg);
        return FALSE;
    }

    memset(IsupCfg.pCicInfo, 0, wMaxCic*sizeof(ISUPCIC_INFO));

    for (pcm = 0; pcm < MAX_ISUP_LINK; pcm++)
        for (ts = 0; ts < 32; ts++)
            IsupCfg.wCicToCicIdx[pcm][ts] = INVALID_ISUPCIC_INDEX;


    IsupCfg.wMaxCic = 0;
	for(pcm=0; pcm<IsupCfg.wMaxIsupPcm; pcm++)
    {
        PISUP_PCM pM = IsupCfg.pIsupPcm + pcm;
        pM->pCicInfo = IsupCfg.pCicInfo + IsupCfg.wMaxCic;
        pX = &PcmInfo[pM->ucLocalPcmNo];

        for (ts = 0; ts < 32; ts++)
        {
            if (pX->nBId >= 0 && pX->nBCh[ts] == -1) continue;

            if (PcmInfo[pM->ucLocalPcmNo].nSs7SignalingTS & (1<<ts)) continue;

            pCic = IsupCfg.pCicInfo + IsupCfg.wMaxCic;

            //initialize physical location for each CIC
            pCic->ucLocalPcmNo = pM->ucLocalPcmNo;

			pCic->ucPcmMyCtrl = PcmInfo[pM->ucLocalPcmNo].nSs7MyCtrl;

            pCic->ucTs         = ts;

            pCic->wIndex       = IsupCfg.wMaxCic;


            //set physical location in CIC field in Isup-MSU to be transfered to SERVER
            // ChangeIsupCicPcm((PUCHAR)(&pCic->wCic), (WORD) pM->ucLocalPcmNo);
            // ChangeIsupCicTs( (PUCHAR)(&pCic->wCic), ts);
            pCic->wCic = ts;

            //create mapping: CIC <--> pCh
            pCic->pCh = (pX->nBCh[ts] == -1) ? NULL : &(Board[pX->nBId].pCh[pX->nBCh[ts]]);

            if (pCic->pCh != NULL)
            {
                pCic->pCh->wCicIndex = IsupCfg.wMaxCic;
                pCic->pCh->nHwChType = ISUP_CH;
                IsupSetTxCallerId(pCic, IsupCfg.szCalloutCallerIdPcm[pCic->ucLocalPcmNo]);//modify by yy for DS-577

                IsupSetSubscriberSI(pCic, IsupCfg.szSubscriberSI); // added by cxq for 用户业务信息,2005.6.29

                pCic->CallOp.cOptionalFCI = IsupCfg.cOptionalFCI; // added by cxq for 任选前向呼叫表示语,2005.9.14
                pCic->CallOp.bOptionalFCI = IsupCfg.bOptionalFCI; // added by cxq for 任选前向呼叫表示语,2005.9.14
            }

            pCic->bACM = FALSE;      // added by cxq for ISUP用户部分参数设置,05.06.07

            pCic->wACMLength = 0;     // added by cxq for ISUP用户部分参数设置,05.06.07
            memset(pCic->ucACMContent, 0, 281);  // added by cxq for ISUP用户部分参数设置,05.06.07

            pCic->bIAM = FALSE;      // added by cxq for ISUP用户部分参数设置,05.06.07
            pCic->wIAMLength = 0;     // added by cxq for ISUP用户部分参数设置,05.06.07
            memset(pCic->ucIAMContent, 0, 281);  // added by cxq for ISUP用户部分参数设置,05.06.07

            pCic->wInboundCallerNumParam = -1;  // added by cxq, for Isup 获取主被叫号码参数设置, 2005.12.14
            pCic->wInboundPhoNumParam = -1;   // added by cxq, for Isup 获取主被叫号码参数设置, 2005.12.14
			pCic->nMaxWaitAutoDialAnswerTime = 0;//added by yy for SC-5215, 2010.08.24

            pCic->dwREL_DENY_SetToOther = IsupCfg.dwREL_DENY_SetToOther; // added by cxq, for Isup 呼叫被拒设置为其它情况, 2005.12.15

            pCic->bRiREL = FALSE;     //added by cxq for 带号码改发信息的REL, 2006.07.03

            pCic->ucIAMIsupParamTotal_O = 0;  //added by xxb,for 060405-new-上海欣国-Isup驱动提供UserTouserInfo参数的配置项,2006.08.23

            pCic->ucANMIsupParamTotal_O = 0;  //added by lgr for 070516-bug-上海欣国-客户希望SsmSetIsupParameter能对ANM消息配置参数 2007.6.7

			pCic->ucACMIsupParamTotal_O = 0;  //added by fangbo for DS-56310, 2017-08-28

            IsupCfg.wCicToCicIdx[pM->ucLocalPcmNo][ts] = IsupCfg.wMaxCic++;
        }
    }

    for (pCic = IsupCfg.pCicInfo; pCic < IsupCfg.pCicInfo + IsupCfg.wMaxCic; pCic++)
    {
        pCic->ucIsUnderMyCtrl    = ISUPCIC_CONTROL_UNKNOWN;
        pCic->wACM       = IsupCfg.wBackwardCallInd;
        pCic->wBackwardCallInd    = IsupCfg.wBackwardCallInd;
        pCic->wCallerNumParam    = IsupCfg.wCallerNumParam;
		pCic->wRedirectingNumberParam = IsupCfg.wRedirectingNumberParam;//add by yjl for SC-3391 设置改发的号码，2009/8/24
        pCic->wOriginalCalleeParam       = IsupCfg.wOriginalCalleeParam;//added by liuby for 原被叫地址 04.8.2
        pCic->wCauseParam     = IsupCfg.wCauseParam;
        pCic->wForwardCallInd            = IsupCfg.wForwardCallInd;
        pCic->wPhoNumParam     = IsupCfg.wPhoNumParam;
        pCic->ucNatureOfConnectionInd  = IsupCfg.ucNatureOfConnectionInd;
        pCic->ucCAT = IsupCfg.ucCAT;

        //added by ouyang for TMR可配置,2003.12.31
        pCic->ucTransmissionMediumRequire  = IsupCfg.ucTransmissionMediumRequire;
		//Start add by pgy for SC-3618
		if (IsupCfg.ucTransmissionMediumRequire == 0xff)	//0xff mean use the list value,每个pcm一个承载类型
		{
			pCic->ucTransmissionMediumRequire = IsupCfg.ucTransmissionMediumRequireList[pCic->ucLocalPcmNo];
		}
		//End add by pgy for SC-3618

        pCic->wBlockCicStatus = 0x0000;
        pCic->wBLRStep    = S_ISUP_IDLE;
        pCic->wBLSStep    = S_ISUP_IDLE;
        pCic->wCRSStep    = S_ISUP_IDLE;
        pCic->wHLBStep    = S_ISUP_IDLE;
        pCic->wHRBStep    = S_ISUP_IDLE;
        pCic->nMsuCpgLen   = 0; //added by xxb,for API get CPG msu,2005.05.27.

        //+++start+++ added by xxb,for 060405-new-上海欣国-Isup驱动提供UserTouserInfo参数的配置项,2006.08.23

        if (IsupCfg.nUsr2UsrInfoLen)
        {
            pParam = &pCic->IsupIAMParam_O[pCic->ucIAMIsupParamTotal_O++];
            memcpy(pParam->ucContent, IsupCfg.Usr2UsrInfo, IsupCfg.nUsr2UsrInfoLen);
            pParam->ucType = C_ISUP_PARAM_UTUINF;
            pParam->ucLength = IsupCfg.nUsr2UsrInfoLen;
        }

        //+++end+++ added by xxb,for 060405-new-上海欣国-Isup驱动提供UserTouserInfo参数的配置项,2006.08.23
	 	//+++START+++added by xxb for SC-2258 ISUP呼叫需要增加LOCATION NUMBER参数信息/2009/03/19
		if (IsupCfg.Len_LocationNumber > 0) 
		{
			pParam = &pCic->IsupIAMParam_O[pCic->ucIAMIsupParamTotal_O++];
			memcpy(pParam->ucContent, IsupCfg.LocationNumber, IsupCfg.Len_LocationNumber);
			pParam->ucType = C_ISUP_PARAM_LN;
			pParam->ucLength = IsupCfg.Len_LocationNumber;			
		}
		//+++END+++added by xxb for SC-2258 ISUP呼叫需要增加LOCATION NUMBER参数信息/2009/03/19
	}

#ifdef _DEBUG
    char str[100];
	wsprintf(str,"isup maxcic=%d,MaxIsupPcm=%d",IsupCfg.wMaxCic,IsupCfg.wMaxIsupPcm);
	debug_print(LOG_ERR,str);
//    OutputDebugString(str);
#endif
    return TRUE;
}

void FreeIsupCicInfo()
{
    if (IsupCfg.pCicInfo)
	{
        IsupCfg.pCicInfo = (PISUPCIC_INFO) GlobalFree((HGLOBAL)IsupCfg.pCicInfo);
		IsupCfg.pCicInfo = NULL;// added by yy for SC-3542,2009.10.28
	}
	IsupCfg.wMaxCic = 0;// added by yy for SC-3542,2009.10.28
}

BOOL InitIsup(LPSTR lpstrCfgFile)
{
    if (!CheckIsupSupport())
        return TRUE;

    if (!InitIsupPcmInfo())
        return FALSE;

    if (!ReadIsupConfig(lpstrCfgFile))
    {
        FreeIsupPcmInfo();
        return FALSE;
    }

    if (!InitIsupCicInfo())
    {
        FreeIsupPcmInfo();
    }

    IsupInitFIFO();   //初始化主控电路FIFO表

    IsupInitLIFO();   //初始化非主控电路LIFO表
    return TRUE;
}

BOOL CloseIsup()
{
    FreeIsupPcmInfo();
    FreeIsupCicInfo();

	if (IsupCfg.pRule) {
		GlobalFree((HGLOBAL)IsupCfg.pRule);
		IsupCfg.pRule = NULL;
	}
    return TRUE;
}


void IsupOnTimer()
{
    int i, u;
    WORD wIndex, w;
    PISUPCIC_INFO pCic;
    PISUP_PCM p;

    for (i = 0; i < MAX_ISUP_LINK; i++)
    {
        wIndex = IsupCfg.wLocalPcmNoToPcmIdx[i];

        if (wIndex != INVALID_ISUPPCM_INDEX)
        {
            p = IsupCfg.pIsupPcm + wIndex;
            IsupHandlePcmEvent(E_ISUP_TIMER, p, NULL, 0);

            w = PcmInfo[p->ucLocalPcmNo].wPcmLinkStatus & 0x0002;

            if (p->wIsupPcmSync != w)
            {
                p->wIsupPcmSync = w;
                IsupHandlePcmEvent(w ? E_ISUP_PCM_LOS : E_ISUP_PCM_SYNC, p, NULL, 0);

                for (u = 0; u < 32; u++)
                {
                    // pCic = p->pCicInfo + u;
                    if (IsupCfg.wCicToCicIdx[i][u] == INVALID_ISUPCIC_INDEX) continue;

                    pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[i][u]];

                    IsupOnCicEvent(w ? E_ISUP_PCM_LOS : E_ISUP_PCM_SYNC, pCic, NULL, 0, F_ISUP_APP);
                }
            }
        }
    }

    for (i = 0;i < IsupCfg.wMaxCic; i++)
    {
        pCic = IsupCfg.pCicInfo + i;
        IsupOnCicEvent(E_ISUP_TIMER, pCic, NULL, 0, F_ISUP_SYS);
    }

}

void IsupOnMtp3StatusTrans(int nDpcIndex, BOOL bMtp3Ok)
{
    WORD  u;
    PISUP_PCM p;

	for(u=0; u<IsupCfg.wMaxIsupPcm; u++)
    {
        p = IsupCfg.pIsupPcm + u;

        if ((PcmInfo[p->ucLocalPcmNo].nDpcIndex == nDpcIndex) &&
                (PcmInfo[p->ucLocalPcmNo].nSs7_XUP == 1))
            IsupHandlePcmEvent(bMtp3Ok ? E_ISUP_MTP3_USED : E_ISUP_MTP3_UNUSED, p, NULL, 0);
    }

    //masked by ouyang for 多OPC，2004.7.8
    /*for(u=0; u<IsupCfg.wMaxCic; u++)
    {
     pCic = IsupCfg.pCicInfo + u;
     IsupOnCicEvent(bMtp3Ok?E_ISUP_MTP3_USED:E_ISUP_MTP3_UNUSED, pCic, NULL, 0, F_ISUP_APP);
    }*/
}


void IsupHandlePcmEvent(WORD wEvent, PISUP_PCM pIsupPcm, PUCHAR pMsuData, WORD wLen)
{
    int i;
    PISUP_MSU pMsu;
    PISUPCIC_INFO p;

    switch (wEvent)
    {
	case C_ISUP_CQM:	//Modify by pgy,SC-2781 CQR->CQM, CQR是群电路询问响应消息！
		ISUP_Send_CQR(pIsupPcm, pMsuData, wLen);	//Modify by pgy,SC-2781 CQR->CQM, CQR是群电路询问响应消息！
        break;
    case C_ISUP_GRS:
        ISUP_CGRR(wEvent, pIsupPcm, (PVOID)pMsuData, wLen, F_ISUP_SPRC);
        break;

    case C_ISUP_GRA:
        ISUP_CGRS(wEvent, pIsupPcm, (PVOID)pMsuData, wLen, F_ISUP_SPRC);
        break;

    case C_ISUP_CGB://群阻塞消息
        pMsu = (PISUP_MSU)pMsuData;

        if (pMsu->pData[0] == 0)//维护群阻断
            ISUP_MGBR(wEvent, pIsupPcm, (PVOID)pMsuData, wLen, F_ISUP_SPRC);
        else
            ISUP_HGBR(wEvent, pIsupPcm, (PVOID)pMsuData, wLen, F_ISUP_SPRC);

        break;

    case C_ISUP_CGBA:
        pMsu = (PISUP_MSU)pMsuData;

        if (pMsu->pData[0] == 0)//维护群阻断
        {
            ISUP_MGBS(wEvent, pIsupPcm, (PVOID)pMsuData, wLen, F_ISUP_SPRC);
            //+++start+++ S_ISUP_REMOTEBLOCK added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27

            if (pMsu->wCic == 1)
                pIsupPcm->bRetryGB1 = FALSE;
            else if (pMsu->wCic == 17)
                pIsupPcm->bRetryGB2 = FALSE;

            if (!pIsupPcm->bRetryGB1 && !pIsupPcm->bRetryGB2)
                IsupSetRemotePCMBlockStatus(pIsupPcm, 0, BLOCKREMOTE_Blocked);

            //+++ end +++ S_ISUP_REMOTEBLOCK added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27
        }
        else
        {
            ISUP_HGBS(wEvent, pIsupPcm, (PVOID)pMsuData, wLen, F_ISUP_SPRC);
            //+++start+++ S_ISUP_REMOTEBLOCK added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27

            if (pMsu->wCic == 1)
                pIsupPcm->bRetryGB1 = FALSE;
            else if (pMsu->wCic == 17)
                pIsupPcm->bRetryGB2 = FALSE;

            if (!pIsupPcm->bRetryGB1 && !pIsupPcm->bRetryGB2)
                IsupSetRemotePCMBlockStatus(pIsupPcm, 1, BLOCKREMOTE_Blocked);

            //+++ end +++ S_ISUP_REMOTEBLOCK added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27
        }

        break;

    case C_ISUP_CGU:
        pMsu = (PISUP_MSU)pMsuData;

        if (pMsu->pData[0] == 0)//维护群阻断
            ISUP_MGBR(wEvent, pIsupPcm, (PVOID)pMsuData, wLen, F_ISUP_SPRC);
        else
            ISUP_HGBR(wEvent, pIsupPcm, (PVOID)pMsuData, wLen, F_ISUP_SPRC);

        break;

    case C_ISUP_CGUA:
        pMsu = (PISUP_MSU)pMsuData;

        if (pMsu->pData[0] == 0)//维护群阻断
        {
            ISUP_MGBS(wEvent, pIsupPcm, (PVOID)pMsuData, wLen, F_ISUP_SPRC);
            //+++start+++ S_ISUP_REMOTEBLOCK added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27

            if (pMsu->wCic == 1)
                pIsupPcm->bRetryGB1 = FALSE;
            else if (pMsu->wCic == 17)
                pIsupPcm->bRetryGB2 = FALSE;

            if (!pIsupPcm->bRetryGB1 && !pIsupPcm->bRetryGB2)
                IsupSetRemotePCMBlockStatus(pIsupPcm, 0, BLOCKREMOTE_Unblocked);

            //+++ end +++ S_ISUP_IDLE added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27
        }
        else
        {
            ISUP_HGBS(wEvent, pIsupPcm, (PVOID)pMsuData, wLen, F_ISUP_SPRC);
            //+++start+++ S_ISUP_REMOTEBLOCK added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27

            if (pMsu->wCic == 1)
                pIsupPcm->bRetryGB1 = FALSE;
            else if (pMsu->wCic == 17)
                pIsupPcm->bRetryGB2 = FALSE;

            if (!pIsupPcm->bRetryGB1 && !pIsupPcm->bRetryGB2)
                IsupSetRemotePCMBlockStatus(pIsupPcm, 1, BLOCKREMOTE_Unblocked);

            //+++ end +++ S_ISUP_IDLE added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27
        }

        break;

    case E_ISUP_MTP3_UNUSED:
        ISUP_MGBS(wEvent, pIsupPcm, (PVOID)pMsuData, wLen, F_ISUP_SPRC);
        ISUP_HGBS(wEvent, pIsupPcm, (PVOID)pMsuData, wLen, F_ISUP_SPRC);
        ISUP_CGRS(wEvent, pIsupPcm, (PVOID)pMsuData, wLen, F_ISUP_SPRC);

        //++Start++added by ouyang for 多opc,2004.7.8

        for (i = 0; i < 32; i++)
        {
            // p = pIsupPcm->pCicInfo + i;;
            if (IsupCfg.wCicToCicIdx[pIsupPcm->ucLocalPcmNo][i] == INVALID_ISUPCIC_INDEX) continue;

            p = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[pIsupPcm->ucLocalPcmNo][i]];

            IsupOnCicEvent(E_ISUP_MTP3_UNUSED, p, NULL, 0, F_ISUP_APP);
        }

        //++End++added by ouyang for 多opc,2004.7.8
        break;

    case E_ISUP_TIMER:
        ISUP_MGBS(wEvent, pIsupPcm, (PVOID)pMsuData, wLen, F_ISUP_SPRC);

        ISUP_HGBS(wEvent, pIsupPcm, (PVOID)pMsuData, wLen, F_ISUP_SPRC);

        ISUP_CGRS(wEvent, pIsupPcm, (PVOID)pMsuData, wLen, F_ISUP_SPRC);
        for (i = 0; i < 32; i++)
        {
            // added by zhahaobing DS-60393
            if (IsupCfg.wCicToCicIdx[pIsupPcm->ucLocalPcmNo][i] == INVALID_ISUPCIC_INDEX) continue;

            p = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[pIsupPcm->ucLocalPcmNo][i]];

			ISUP_BLS(wEvent, p, F_ISUP_SYS);
        }

        break;

    case E_ISUP_MTP3_USED:
        ISUP_CGRS(wEvent, pIsupPcm, (PVOID)pMsuData, wLen, F_ISUP_SPRC);

        ISUP_MGBS(wEvent, pIsupPcm, (PVOID)pMsuData, wLen, F_ISUP_SPRC);

        ISUP_HGBS(wEvent, pIsupPcm, (PVOID)pMsuData, wLen, F_ISUP_SPRC);

        //+++start+++ added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27
//         IsupSetRemotePCMBlockStatus(pIsupPcm, 0, BLOCKREMOTE_Unblocked);
// 
//         IsupSetRemotePCMBlockStatus(pIsupPcm, 1, BLOCKREMOTE_Unblocked);

		//SC-5768 when mtp3 used just set the unblock status and not popup event.
		pIsupPcm->dwBlockRemoteWithMGBStatus = BLOCKREMOTE_Unblocked;
		pIsupPcm->dwBlockRemoteWithHGBStatus = BLOCKREMOTE_Unblocked;

        //+++ end +++ added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27

        //if (!pIsupPcm->wIsupPcmSync)//modify by yy for SC-5929
        //    ISUP_CGRS(E_ISUP_RESET, pIsupPcm, NULL, 0, F_ISUP_APP);

        //++Start++added by ouyang for 多opc,2004.7.8
        for (i = 0; i < 32; i++)
        {
            // p = pIsupPcm->pCicInfo + i;;
            if (IsupCfg.wCicToCicIdx[pIsupPcm->ucLocalPcmNo][i] == INVALID_ISUPCIC_INDEX) continue;

            p = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[pIsupPcm->ucLocalPcmNo][i]];

            IsupOnCicEvent(E_ISUP_MTP3_USED, p, NULL, 0, F_ISUP_APP);
        }

        //++End++added by ouyang for 多opc,2004.7.8
		//added by yy for SC-5929
        if (!pIsupPcm->wIsupPcmSync)
            ISUP_CGRS(E_ISUP_RESET, pIsupPcm, NULL, 0, F_ISUP_APP);

        
        break;

    case E_ISUP_PCM_SYNC:
        ISUP_CGRS(E_ISUP_RESET, pIsupPcm, NULL, 0, F_ISUP_APP);

        break;

    case E_ISUP_DISCONNECT:
        ISUP_MGBS(E_ISUP_MTP3_UNUSED, pIsupPcm, (PVOID)pMsuData, wLen, F_ISUP_SPRC);

        ISUP_HGBS(E_ISUP_MTP3_UNUSED, pIsupPcm, (PVOID)pMsuData, wLen, F_ISUP_SPRC);

        ISUP_CGRS(E_ISUP_MTP3_UNUSED, pIsupPcm, (PVOID)pMsuData, wLen, F_ISUP_SPRC);

        for (i = 0; i < 32; i++)
        {
            // p = pIsupPcm->pCicInfo + i;;
            if (IsupCfg.wCicToCicIdx[pIsupPcm->ucLocalPcmNo][i] == INVALID_ISUPCIC_INDEX) continue;

            p = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[pIsupPcm->ucLocalPcmNo][i]];

            IsupOnCicEvent(E_ISUP_MTP3_UNUSED, p, NULL, 0, F_ISUP_APP);
        }

        break;

    default:
        break;
    }
}

//+++START+++ added by yushu for 061027-NEW-上海欣国-增加ISUP信令中的消息类型C_ISUP_PARAM_UTUINF（用户到用户信息）, 2006-11-7

struct Usr_msg
{
    int channel;
    int size;
    unsigned char content[281];
};

std::queue<Usr_msg> usr_msgs;

void ISUP_USR(WORD wEvent, PISUPCIC_INFO p, PUCHAR pMsuData, WORD wLen)
{
    Usr_msg msg;

    if (usr_msgs.size() > 1000)
        return;

    msg.channel = p->pCh->nAppCh;

    msg.size = pMsuData[11 + pMsuData[11]];

    memcpy(msg.content, pMsuData + 11 + pMsuData[11] + 1, msg.size);

    usr_msgs.push(msg);

    if (NO_EVENT != nEventWorkMode)
    {
        EventFilter(E_RCV_Ss7IsupUtuinf, msg.channel, (ULONG)0);
    }

}

BOOL WINAPI SsmIsupGetUsr(int *ch, PUCHAR pucData, PUCHAR ucLen)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmIsupGetUsr(%d ,0x%x, %d)",*ch,pucData,ucLen);

#endif

    if (usr_msgs.size() == 0)
    {
#ifdef SHP_A3_TRACE

        //if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmIsupGetUsr: No More USR");//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        wsprintf(szSsmErrMsg, "No More USR");
		if(Cfg.bApiDbg)DVApiShowError(*ch);
		//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#endif
        return -1;
    }

    if (pucData == NULL)
    {
#ifdef SHP_A3_TRACE

        //if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmIsupGetUsr: illegal ptr");//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		wsprintf(szSsmErrMsg, "illegal ptr");
		if(Cfg.bApiDbg)DVApiShowError(*ch);
		//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#endif
        return -1;
    }

    Usr_msg msg = usr_msgs.front();

    memcpy(pucData, msg.content, msg.size);
    *ucLen = msg.size;
    *ch = msg.channel;

    usr_msgs.pop();

#ifdef SHP_A3_TRACE

    //if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmIsupGetUsr: OK.");
	if(Cfg.bApiDbg) DVApiShowOK(*ch);//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#endif
    return 0;

}

//+++ END +++ added by yushu for 061027-NEW-上海欣国-增加ISUP信令中的消息类型C_ISUP_PARAM_UTUINF（用户到用户信息）, 2006-11-7

void IsupHandleCicEvent(WORD wEvent, PISUPCIC_INFO p, PUCHAR pMsuData, WORD wLen)
{
    switch (wEvent)
    {
    case C_ISUP_RSC:
        ISUP_CRR(wEvent, p, F_ISUP_SPRC);
        break;

    case C_ISUP_RLC:
        ISUP_CRS(wEvent, p, F_ISUP_SPRC, 0);
        break;

    case C_ISUP_UBL:
    case C_ISUP_BLO:
        ISUP_BLR(wEvent, p, F_ISUP_SPRC);
        break;

    case C_ISUP_UBA:
        //+++start+++ added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27
        ISUP_BLS(wEvent, p, F_ISUP_SPRC);

        if (p->dwBlockRemoteCicStatus == BLOCKREMOTE_WaitUnblockAck)
        {
            p->dwBlockRemoteCicStatus = BLOCKREMOTE_Unblocked;

            if (NO_EVENT != nEventWorkMode)
            {
                EventFilter(E_CHG_RemoteChBlock, p->pCh->nAppCh, p->dwBlockRemoteCicStatus);
            }
        }

        break;

        //+++ end +++ added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27
    case C_ISUP_BLA:
        ISUP_BLS(wEvent, p, F_ISUP_SPRC);

        //+++start+++ added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27

        if (p->dwBlockRemoteCicStatus == BLOCKREMOTE_WaitBlockAck)
        {
            p->dwBlockRemoteCicStatus = BLOCKREMOTE_Blocked;

            if (NO_EVENT != nEventWorkMode)
            {
                EventFilter(E_CHG_RemoteChBlock, p->pCh->nAppCh, p->dwBlockRemoteCicStatus);
            }
        }

        //+++ end +++ added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27
        break;
    }
}

void IsupDispatch(WORD wLen, PUCHAR pMsuData, UCHAR ucDpcId)
{
    WORD  wLocPcm, wIndex;
	DWORD dw;
    UCHAR  ucCicTs;
    PISUP_MSU pMsu = (PISUP_MSU)pMsuData;
    PISUPCIC_INFO p;


// wLocPcm = GetIsupCicPcm((PUCHAR)&pMsu->wCic);
    wLocPcm = ucDpcId;
	ucCicTs = GetIsupCicTs(wLocPcm, pMsu->wCic);

    switch (pMsu->ucMessageType)
    {
    case C_ISUP_GRS:  //电路群复原消息
    case C_ISUP_GRA:  //电路群复原证实消息
    case C_ISUP_CGB:  //电路群阻塞消息
    case C_ISUP_CGBA: //电路群阻塞证实消息
    case C_ISUP_CGU:  //电路群解除阻塞消息
    case C_ISUP_CGUA: //电路群解除阻塞证实消息
    case C_ISUP_CQM:  //电路群询问消息
    case C_ISUP_CQR:  //电路群询问应答消息
        wIndex = IsupCfg.wLocalPcmNoToPcmIdx[wLocPcm];

        if (wIndex != INVALID_ISUPPCM_INDEX)
        {
            IsupHandlePcmEvent((WORD)(pMsu->ucMessageType), IsupCfg.pIsupPcm + wIndex, pMsuData, wLen);
			if (pMsu->ucMessageType == C_ISUP_CGB || pMsu->ucMessageType == C_ISUP_CGBA 
				|| pMsu->ucMessageType == C_ISUP_CGU || pMsu->ucMessageType == C_ISUP_CGUA)
			{
				if (NO_EVENT != nEventWorkMode)
				{
					EventFilter(E_CHG_ISUPPCMBLOCK, wLocPcm, pMsu->ucMessageType);
				}
			}
        }

        break;

    case C_ISUP_UBL:
    case C_ISUP_UBA:
    case C_ISUP_BLO:
    case C_ISUP_BLA:
    case C_ISUP_RSC:
        wIndex = IsupCfg.wCicToCicIdx[wLocPcm][ucCicTs];

        if (wIndex != INVALID_ISUPCIC_INDEX)
        {
            IsupHandleCicEvent((WORD)(pMsu->ucMessageType), IsupCfg.pCicInfo + wIndex, pMsuData, wLen);
			
			if (pMsu->ucMessageType == C_ISUP_UBL || pMsu->ucMessageType == C_ISUP_UBA 
				|| pMsu->ucMessageType == C_ISUP_BLO || pMsu->ucMessageType == C_ISUP_BLA)
			{
				if (NO_EVENT != nEventWorkMode)
				{
					PISUPCIC_INFO p = IsupCfg.pCicInfo + wIndex;
					EventFilter(E_CHG_ISUPCHBLOCK, p->pCh->nAppCh, pMsu->ucMessageType);
				}
			}
            return;
        }

        break;

    case C_ISUP_RLC:
        wIndex = IsupCfg.wCicToCicIdx[wLocPcm][ucCicTs];

        if (wIndex != INVALID_ISUPCIC_INDEX)
        {
            IsupHandleCicEvent((WORD)(pMsu->ucMessageType), IsupCfg.pCicInfo + wIndex, pMsuData, wLen);
            IsupOnCicEvent((WORD)(pMsu->ucMessageType), IsupCfg.pCicInfo + wIndex, pMsuData, wLen, F_ISUP_SPRC);
            return;
        }

        break;

//+++START+++ added by yushu for 061027-NEW-上海欣国-增加ISUP信令中的消息类型C_ISUP_PARAM_UTUINF（用户到用户信息）, 2006-11-7
    case C_ISUP_USR:
        wIndex = IsupCfg.wCicToCicIdx[wLocPcm][ucCicTs];

        if (wIndex != INVALID_ISUPCIC_INDEX)
        {
            ISUP_USR((WORD)(pMsu->ucMessageType), IsupCfg.pCicInfo + wIndex, pMsuData, wLen);
            return;
        }

        break;

//+++ END +++ added by yushu for 061027-NEW-上海欣国-增加ISUP信令中的消息类型C_ISUP_PARAM_UTUINF（用户到用户信息）, 2006-11-7
    default:
        wIndex = IsupCfg.wCicToCicIdx[wLocPcm][ucCicTs];

        if (wIndex != INVALID_ISUPCIC_INDEX)
        {
            //+++start+++ added by xxb,for 060628-bug-北京敏讯通-使用Isup协议，发现呼损率大,2006.9.15
            p = IsupCfg.pCicInfo + wIndex;

            if (!(PcmInfo[p->ucLocalPcmNo].dwSTUsed & (1 << ucCicTs)))
            {
                if (pMsu->ucMessageType == C_ISUP_IAM)
                {
                    ISUP_Send_REL(p, C_ISUP_REL_NORMAL);
                }
                else if (pMsu->ucMessageType == C_ISUP_REL)
                {
                    ISUP_Send_RLC(p);
                }
            }//+++end+++ added by xxb,for 060628-bug-北京敏讯通-使用Isup协议，发现呼损率大,2006.9.15
            else IsupOnCicEvent((WORD)(pMsu->ucMessageType), IsupCfg.pCicInfo + wIndex, pMsuData, wLen, F_ISUP_SPRC);

            return;
        }

        break;
    }
}

BOOL IsupStepToIdle(PISUPCIC_INFO p)
{
    PCALL_OP pCall = &p->CallOp;
    p->ucCallDirection = ISUP_CALL_NO;

    pCall->dwTimeCnt = 0;
    p->nMsuCpgLen = 0; //added by xxb,for API get CPG msu,2005.05.27.

    if (Cfg.bAutoClearCallerIdBufOnHangup)
    {
        pCall->nRxPhoNumPos = 0;
        pCall->nRx1stPhoNumPos = 0;
        pCall->nRxCallerIdLen = 0; //ClearCallerId
        pCall->nRxCallerIdLenEx = 0; //ClearCallerIdEx
    }

    if (p->pCh) ClearIsupAutoCallResult(p->pCh);

    if ((p->wHRBStep != S_ISUP_IDLE) ||
            (p->wBLRStep != S_ISUP_IDLE))
    {

        if ((pCall->wCallStep == S_CALL_STANDBY)         ||
                (pCall->wCallStep == S_ISUP_LocallyBlocked))
            IsupRmvFromIdleCicQueue(p);

        IsupToNextStep(p, S_ISUP_RemotelyBlocked);

        return TRUE;
    }

    if ((p->wBLSStep != S_ISUP_IDLE) ||
            (p->wHLBStep != S_ISUP_IDLE))
    {
        if ((p->wHLBStep == S_ISUP_IDLE) &&
                (pCall->wCallStep != S_CALL_STANDBY))
            IsupAddToIdleCicQueue(p);

        IsupToNextStep(p, S_ISUP_LocallyBlocked);

        return TRUE;
    }

    if (pCall->wCallStep != S_CALL_STANDBY)
    {
        IsupToNextStep(p, S_CALL_STANDBY);
        IsupAddToIdleCicQueue(p);
        //+++START+++ Add by pgy for SC-190 真人摘机检测,2008/06/17[origin code by schuhwy]

        if (p->pCh)
        {
            p->pCh->bEnAMDHandler = FALSE;
        }

        //+++END+++ Add by pgy for SC-190 真人摘机检测,2008/06/17[origin code by schuhwy]
    }

    return TRUE;
}

WORD IsupCheckPrefix(PISUPCIC_INFO p)
{
    WORD  i;

    UCHAR  j;
    PISUP_RULE pR;
    PCALL_OP pCall = &(p->CallOp);
    int   nNoMatch;

    for (i = 0, nNoMatch = 0; i < IsupCfg.wMaxRule; i++)
    {
        pR = IsupCfg.pRule + i;

        for (j = 0; j < pR->ucPrefixLen && j < pCall->nRxPhoNumPos; j++)
            if (pR->szPrefix[j] != pCall->pcRxPhoNumBuf[j])
                break;

        if (j == pR->ucPrefixLen) return i;

        if (j != pCall->nRxPhoNumPos) nNoMatch++;
    }

    if (nNoMatch == IsupCfg.wMaxRule)
    {
        return PREFIX_NOT_EXIST;
    }

    return PREFIX_NOT_FOUND;
}


//1:表示被叫符合收号规则，0表示号码错误，且释放了电路，2：表示号码不足
int IsupCheckPhoNum(PISUPCIC_INFO p, int* pbPhoNumIsUnfixed) //added by yxh for 改进SS7收号规则, 2003.11.14
{
    PCALL_OP pCall = &p->CallOp;
    WORD wRuleIdx ;

    *pbPhoNumIsUnfixed = 0;//added by yxh for 改进SS7收号规则, 2003.11.14

    if (IsupCfg.ucDefaultRcvPhoNumLen > 0) // 按定长方式收号
    {
        pCall->nMaxRxPhoNumLen = IsupCfg.ucDefaultRcvPhoNumLen;
        p->bNeedCallerId = IsupCfg.bNeedCallerId;
    }
    else         // 按字冠方式收号
    {
        wRuleIdx = IsupCheckPrefix(p);

        if (wRuleIdx == PREFIX_NOT_FOUND)
            return 2;

        else if (wRuleIdx == PREFIX_NOT_EXIST)
        {
            ISUP_Send_REL(p, C_ISUP_REL_UNN);
            p->ucEnT[5] = 1;
            p->dwT[5]  = T5;
            p->ucEnT[1] = 1;
            p->dwT[1] = T1;
            IsupToNextStep(p, S_ISUP_WaitRLC);
            p->ucWaitRLCType = ISUP_NOPENDING;
            return 0;
        }
        else            // prefix found
        {
            PISUP_RULE pRule = IsupCfg.pRule + wRuleIdx;

            if (pRule->bPhoNumIsUnfixed) // added by yxh for 改进SS7收号规则, 2003.11.14
                *pbPhoNumIsUnfixed = 1;

            pCall->nMaxRxPhoNumLen = pRule->ucMaxPhoNum;

            p->bNeedCallerId = pRule->bNeedCallerId;
        }
    }

    if (pCall->nRxPhoNumPos >= pCall->nMaxRxPhoNumLen) //被叫号码收齐
    {
        return 1;
    }

    return 2;
}

BOOL IsupOnCicEvent(WORD wEvent, PISUPCIC_INFO p, PVOID pvData, WORD wMsuLen, WORD wFuncModule)
{
    PCALL_OP pCall = &p->CallOp;

    //先将E_ISUP_MTP3_UNUSED,E_ISUP_PCM_LOS,
    //E_ISUP_MTP3_USED,E_ISUP_PCM_SYNC,E_ISUP_TIMER消息处理
    //但E_ISUP_TIMER还得给下面的程序处理用

    switch (wEvent)
    {
    case E_ISUP_MTP3_UNUSED:
    case E_ISUP_PCM_LOS:
        IsupToNextStep(p, S_CALL_UNAVAILABLE);
        p->ucCallDirection = ISUP_CALL_NO;
        IsupRmvFromIdleCicQueue(p);
        return TRUE;

    case E_ISUP_MTP3_USED:
        CalculateIsupCicCtrl(p);
        return TRUE;

    case E_ISUP_PCM_SYNC:
        return TRUE;

    case E_ISUP_TIMER:
        pCall->dwTimeCnt ++;
        break;
    }

    //按照标准的来话、去话流程来控制
    //S_CALL_UNAVAILABLE和S_ISUP_RESET两种状态收到任何消息都不处理
    switch (p->ucCallDirection)
    {
    case ISUP_CALL_OUT:
        return ISUP_CPCO_OnCicEvent(wEvent, p, pvData, wMsuLen, wFuncModule);//呼出
        break;
    default:
        return ISUP_CPCI_OnCicEvent(wEvent, p, pvData, wMsuLen, wFuncModule);//呼入或没有呼叫
        break;
    }

    return TRUE;
}


//呼出处理流程
//其要处理的状态只有空闲、摘机、等待拨号结果、等待远端摘机、通话和等待RLC
BOOL ISUP_CPCO_OnCicEvent(WORD wEvent, PISUPCIC_INFO p, PVOID pvData, WORD wMsuLen, WORD wFuncModule)
{
    PCALL_OP pCall = &p->CallOp;
    PUCHAR  pU = (PUCHAR)pvData;
    PISUP_MSU pMsu = (PISUP_MSU)pvData;
    WORD wTemp;
    //added by cxq for ISUP摘机后允许呼入, 2006.11.15
    int i;
    int nPhoNumIsUnfixed;

    switch (pCall->wCallStep)
    {
    case S_CALL_STANDBY://在空闲状态只能接收到E_ISUP_AUTODIAL事件
    case S_CALL_LOCKED:

        switch (wEvent)
        {
        case E_ISUP_PICKUP://这个事件实际不会发生，这主要方便以后修改

            if (pCall->wCallStep == S_CALL_STANDBY)
                IsupRmvFromIdleCicQueue(p);

            IsupToNextStep(p, S_CALL_PICKUPED);

            p->ucCallDirection = ISUP_CALL_OUT;

            return TRUE;

        case E_ISUP_AUTODIAL:
            if (pCall->wCallStep == S_CALL_STANDBY)
                IsupRmvFromIdleCicQueue(p);

            IsupToNextStep(p, S_ISUP_WaitDialAnswer);

            p->ucCallDirection = ISUP_CALL_OUT;

            ISUP_Send_IAM(p, (PUCHAR)pvData, wMsuLen);

            SetIsupAutoDialResult(p, DIAL_DIALING);

            return TRUE;

        case E_ISUP_TIMER:
            if ((pCall->dwTimeCnt > T5) && (pCall->wCallStep == S_CALL_LOCKED))
            {
                IsupStepToIdle(p);
            }

            break;

        default:
            return FALSE;
        }

        break;

    case S_ISUP_LocallyBlocked:

        switch (wEvent)
        {
        case E_ISUP_AUTODIAL:

            if ((p->wHLBStep != S_ISUP_IDLE) || (p->wHRBStep != S_ISUP_IDLE))
                return FALSE;

            IsupRmvFromIdleCicQueue(p);

            IsupToNextStep(p, S_ISUP_WaitDialAnswer);

            p->ucCallDirection = ISUP_CALL_OUT;

            ISUP_Send_IAM(p, (PUCHAR)pvData, wMsuLen);

            SetIsupAutoDialResult(p, DIAL_DIALING);

            return TRUE;

        default:
            return FALSE;
        }

        break;

    case S_CALL_PICKUPED:

        switch (wEvent)
        {
        case E_ISUP_HANGUP:
            IsupStepToIdle(p);
            return TRUE;

        case E_ISUP_AUTODIAL:
            IsupToNextStep(p, S_ISUP_WaitDialAnswer);
            p->ucCallDirection = ISUP_CALL_OUT;
            ISUP_Send_IAM(p, (PUCHAR)pvData, wMsuLen);
            SetIsupAutoDialResult(p, DIAL_DIALING);
            return TRUE;

        case C_ISUP_REL:
            //+++START+++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            CpyEventData(p, C_ISUP_REL, pvData, wMsuLen);
            //+++ END +++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            pCall->wReleaseReason = ISUP_GetRELInfo(p, (PUCHAR)pvData, wMsuLen);
            ISUP_Send_RLC(p);
            break;

        case E_ISUP_TIMER:

            if (pCall->dwTimeCnt > T5)
            {
                IsupStepToIdle(p);
            }

            break;

            //+++start+++ added by cxq for ISUP摘机后允许呼入, 2006.11.15
        case C_ISUP_IAM:
            p->ucCallDirection = ISUP_CALL_IN;

            CpyEventData(p, C_ISUP_IAM, pvData, wMsuLen);  //---Start--- added by cxq for ISUP用户部分参数设置,05.06.07
            ISUP_SaveIAMInfo(p, pvData, wMsuLen);

            if (pCall->wCallStep == S_CALL_STANDBY)
                IsupRmvFromIdleCicQueue(p);

            i = IsupCheckPhoNum(p, &nPhoNumIsUnfixed); // modified by yxh for 改进SS7收号规则, 2003.11.14

            if (i == 1)
            {

                if (nPhoNumIsUnfixed == 1) // added by yxh for 改进SS7收号规则, 2003.11.14
                {
					pCall->nPendingReason =  PEND_WaitBckStpMsg;
					IsupToNextStep(p, S_CALL_PENDING);					
                    return TRUE;
                }

                if (p->bNeedCallerId && (pCall->nRxCallerIdLen == 0))
                {
                    ISUP_Send_INR(p);
                    IsupToNextStep(p, S_ISUP_WaitINF);
                    return TRUE;
                }

                if (pCall->bAutoSendKB)
                {
					//Start Add by pgy , if(IAM need 导通检验 10 , 那么等待COT) SC-3220
					if (((pCall->ucContinuity>>2)&0x03) == 0x2)	//在前一电路上完成导通校验，其他情况暂不处理，比如0x1：在该电路上需要导通校验
					{
						IsupToNextStep(p, S_ISUP_WaitCOT);	//等待COT，直至T8超时
						return TRUE;
					}
					//End Add by pgy SC-3220
                    ISUP_Send_ACM(p);
                    IsupToNextStep(p, S_CALL_RINGING);
                }
                else
                {
					//added by yy for OS-7617 
				    if (((pCall->ucContinuity>>2)&0x03) == 0x2)   //在前一电路上完成导通校验，其他情况暂不处理，比如0x1：在该电路上需要导通校验 
					{ 
					   IsupToNextStep(p, S_ISUP_WaitCOT);   //等待COT，直至T8超时 
					   return TRUE; 
					} 

					pCall->nPendingReason =  PEND_WaitBckStpMsg;
					IsupToNextStep(p, S_CALL_PENDING);					
                }

                return TRUE;
            }
            else if (i == 2)
            {
                //if (nPhoNumIsUnfixed == 1) // added by yxh for 改进SS7收号规则, 2003.11.14
                {
					//added by yy for OS-7617 
				    if (((pCall->ucContinuity>>2)&0x03) == 0x2)   //在前一电路上完成导通校验，其他情况暂不处理，比如0x1：在该电路上需要导通校验 
					{ 
					   IsupToNextStep(p, S_ISUP_WaitCOT);   //等待COT，直至T8超时 
					   return TRUE; 
					} 

					pCall->nPendingReason =  PEND_WaitBckStpMsg;
					IsupToNextStep(p, S_CALL_PENDING);					
                    return TRUE;
                }

                IsupToNextStep(p, S_ISUP_WaitSAM);
            }
            else return TRUE;

            return TRUE;

            //+++ end +++ added by cxq for ISUP摘机后允许呼入, 2006.11.15

        default:
            return FALSE;
        }

        break;

    case S_ISUP_WaitDialAnswer:

        switch (wEvent)
        {
        case E_ISUP_APPENDPHONUM:
            ISUP_Send_SAM(p, (PUCHAR)pvData, wMsuLen);
            return TRUE;

        case E_ISUP_HANGUP:
            p->ucEnT[5] = 1;
            p->dwT[5]  = T5;
            p->ucEnT[1] = 1;
            p->dwT[1] = T1;

            if (wMsuLen) ISUP_Send_REL(p, pU[0]);
            else   ISUP_Send_REL(p, C_ISUP_REL_NORMAL_REL);

            IsupToNextStep(p, S_ISUP_WaitRLC);

            p->ucWaitRLCType = ISUP_NOPENDING;

            return TRUE;

        case E_ISUP_BLOCK:
            switch (wFuncModule)
            {
            case F_ISUP_BLR:
            case F_ISUP_MGBR:
                p->ucEnT[5] = 1;
                p->dwT[5]  = T5;
                p->ucEnT[1] = 1;
                p->dwT[1] = T1;
                ISUP_Send_REL(p, C_ISUP_REL_NORMAL_REL);
                p->ucWaitRLCType = ISUP_PENDING;
                IsupToNextStep(p, S_ISUP_WaitRLC);
                pCall->wAutoDialFailReason = ATDL_BlockedByRemote;
                SetIsupAutoDialResult(p, DIAL_FAILURE);
                break;
            }

            return TRUE;

        case E_ISUP_RELEASE:
            pCall->wAutoDialFailReason = ATDL_BlockedByRemote;
            pCall->nPendingReason = PEND_AutoDialFailed;

            if (p->pCh) IsupCallPendingProc(p->pCh);

            IsupToNextStep(p, S_CALL_PENDING);

            SetIsupAutoDialResult(p, DIAL_FAILURE);

            return TRUE;

        case E_ISUP_RESET:
            switch (wFuncModule)
            {
            case F_ISUP_CGRR:
            case F_ISUP_CRR:
                pCall->wAutoDialFailReason = ATDL_CircuitReset;
                pCall->nPendingReason = PEND_CircuitReset;
                IsupToNextStep(p, S_CALL_PENDING);
                SetIsupAutoDialResult(p, DIAL_FAILURE);

                if (p->pCh) IsupCallPendingProc(p->pCh);

                break;
            }

            return TRUE;

        case C_ISUP_ACM:
            CpyEventData(p, C_ISUP_ACM, pvData, wMsuLen); // added by cxq for ISUP用户部分参数设置,05.06.07

            pCall->btSigKB = pMsu->pData[0]; //added by mengjin for 南京浩多科技免费计费信息，2005.12.9

            p->nMsuCpgLen = 0; //added by xxb,for API get CPG msu,2005.05.27.

			/**********start by tlg for DS-3750********/
				if (p->pCh->bEnOpTA && !p->pCh->bEnTAHandler)
				{
					if (!p->pCh->ucAlwaysRxDtmf) 
					{
						EnableRxDtmf(p->pCh, TRUE);
					}	
					ClearToneAnalyzeResult(p->pCh);
					StartToneAnalyze(p->pCh,NULL);
					if(!p->pCh->bEnAMDHandler) 
					{
						p->pCh->bEnAMDHandler=TRUE;
						ClearAMDResult(p->pCh);
						StartAMD(p->pCh);
					}
				}
			/********end by tlg for DS-3750**********/
            IsupToNextStep(p, S_CALL_WAIT_REMOTE_PICKUP);
            SetIsupAutoDialResult(p, DIAL_ECHOTONE);
            return TRUE;

        case C_ISUP_INR:
            wTemp = ISUP_GetINRInfo(p, (PUCHAR)pvData, wMsuLen);
            //++Start++added by liuby for 等待设置主叫号码 04.7.27
            p->wINRData = wTemp;

            if ((wTemp & 0x0001))
            {
                if (p->CallOp.nTxCallerIdLen)//主叫号码
                {
                    ISUP_Send_INF(p, wTemp);
                    return TRUE;
                }
                else
                {
                    if (p->CallOp.bAutoSendINF)//是否自动回Inf
                    {
                        ISUP_Send_INF(p, wTemp);

                        return TRUE;
                    }

                    IsupToNextStep(p, S_ISUP_WaitSetCallerID);

                    return TRUE;
                }
            }

            //++End++added by liuby for 等待设置主叫号码 04.7.27
            ISUP_Send_INF(p, wTemp);

            return TRUE;

        case C_ISUP_IAM:
            if (!p->ucIsUnderMyCtrl)
            {
                p->ucCallDirection = ISUP_CALL_IN;
                IsupStepToIdle(p);
                pCall->wAutoDialFailReason = ATDL_DoubleOccupy;
                return ISUP_CPCI_OnCicEvent(wEvent, p, pvData, wMsuLen, wFuncModule);
            }

            return TRUE;

        case C_ISUP_CON:

			if (p->pCh)
            {
				//add bu yy for SC-5064 rec dt, 2010.07.26
                if (p->pCh->bEnOpTA)
                {
                    ClearToneAnalyzeResult(p->pCh);
                    StartToneAnalyze(p->pCh, NULL);
                }
#if !defined(TcNo7_EXPORTS)
                //+++START+++ Add by pgy for SC-190 真人摘机检测,2008/06/17[origin code by schuhwy]
                if (p->pCh->bEnOpTA && !p->pCh->bEnAMDHandler)
                {
                    p->pCh->bEnAMDHandler = TRUE;
                    ClearAMDResult(p->pCh);
                    StartAMD(p->pCh);
                }

                //+++END+++ Add by pgy for SC-190 真人摘机检测,2008/06/17[origin code by schuhwy]
#endif
				if (!p->pCh->ucAlwaysRxDtmf) EnableRxDtmf(p->pCh, TRUE);//add bu yy for SC-5064 rec dt, 2010.07.26

                if (!p->pCh->ucAlwaysDetectBI) SetDetectBargeIn(p->pCh, TRUE);//add bu yy for SC-5064 rec dt, 2010.07.26
            }

			IsupToNextStep(p, S_CALL_TALKING);

            SetIsupAutoDialResult(p, DIAL_VOICE);

            return TRUE;

        case C_ISUP_ANM:
            pCall->wAutoDialFailReason = ATDL_IllegalMessage;

            p->ucWaitRLCType = ISUP_PENDING;

            SetIsupAutoDialResult(p, DIAL_FAILURE);

            ISUP_CRS(E_ISUP_RESET, p, F_ISUP_SPRC, 0);

            return TRUE;

        case C_ISUP_REL:
            //+++START+++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            CpyEventData(p, C_ISUP_REL, pvData, wMsuLen);

            //+++ END +++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            pCall->wAutoDialFailReason = ATDL_RcvREL;

            pCall->wReleaseReason = ISUP_GetRELInfo(p, (PUCHAR)pvData, wMsuLen);

            switch (pCall->wReleaseReason)
            {
            case C_ISUP_REL_UNN :
            case C_ISUP_REL_LACKADDR:
                SetIsupAutoDialResult(p, DIAL_INVALID_PHONUM);
                break;
            case C_ISUP_REL_NORMAL_REL:
            case C_ISUP_REL_NORMAL:
            case C_ISUP_REL_DENY:
            case C_ISUP_REL_BLOCK :
                SetIsupAutoDialResult(p, DIAL_FAILURE);
                break;
            case C_ISUP_REL_BUSY:
                SetIsupAutoDialResult(p, DIAL_BUSYTONE);
                break;
            case C_ISUP_REL_NOREPLY:
                SetIsupAutoDialResult(p, DIAL_NOANSWER);
                break;
            default:
                SetIsupAutoDialResult(p, DIAL_FAILURE);
            }

            pCall->nPendingReason = PEND_AutoDialFailed;

            IsupToNextStep(p, S_CALL_PENDING);

            if (p->pCh) IsupCallPendingProc(p->pCh);

            ISUP_Send_RLC(p);

            return TRUE;

        case E_ISUP_TIMER:
            if (pCall->dwTimeCnt > T7)
            {
                p->ucEnT[5] = 1;
                p->dwT[5]  = T5;
                p->ucEnT[1] = 1;
                p->dwT[1] = T1;
                ISUP_Send_REL(p, C_ISUP_REL_NORMAL_REL);
                p->ucWaitRLCType = ISUP_PENDING;
                pCall->nPendingReason = PEND_AutoDialFailed;
                IsupToNextStep(p, S_ISUP_WaitRLC);
                pCall->wAutoDialFailReason = ATDL_BlockedByRemote;
                SetIsupAutoDialResult(p, DIAL_FAILURE);
            }

        default:

            return FALSE;
        }

        break;

    case S_CALL_WAIT_REMOTE_PICKUP:
        switch (wEvent)
        {
        case E_ISUP_HANGUP:
            p->ucEnT[5] = 1;
            p->dwT[5] = T5;
            p->ucEnT[1] = 1;
            p->dwT[1] = T1;

            if (wMsuLen) ISUP_Send_REL(p, pU[0]);
            else   ISUP_Send_REL(p, C_ISUP_REL_NORMAL_REL);

            IsupToNextStep(p, S_ISUP_WaitRLC);

            p->ucWaitRLCType = ISUP_NOPENDING;

            return TRUE;

        case E_ISUP_RESET:
            switch (wFuncModule)
            {
            case F_ISUP_CGRR:
            case F_ISUP_CRR:
                pCall->nPendingReason = PEND_CircuitReset;
                IsupToNextStep(p, S_CALL_PENDING);

                if (p->pCh) IsupCallPendingProc(p->pCh);

                break;
            }

            return TRUE;

        case E_ISUP_RELEASE:

            switch (wFuncModule)
            {
            case F_ISUP_HGBS:
            case F_ISUP_HGBR:
                pCall->nPendingReason = ISUP_HardCircuitBlock;
                IsupToNextStep(p, S_CALL_PENDING);

                if (p->pCh) IsupCallPendingProc(p->pCh);

                break;
            }

            return TRUE;

        case C_ISUP_ANM:

            if (p->pCh)
            {
				//add bu yy for SC-5064 rec dt, 2010.07.26
                if (p->pCh->bEnOpTA)
                {
                    ClearToneAnalyzeResult(p->pCh);
                    StartToneAnalyze(p->pCh, NULL);
                }
#if !defined(TcNo7_EXPORTS)
                //+++START+++ Add by pgy for SC-190 真人摘机检测,2008/06/17[origin code by schuhwy]
                if (p->pCh->bEnOpTA && !p->pCh->bEnAMDHandler)
                {
                    p->pCh->bEnAMDHandler = TRUE;
                    ClearAMDResult(p->pCh);
                    StartAMD(p->pCh);
                }

                //+++END+++ Add by pgy for SC-190 真人摘机检测,2008/06/17[origin code by schuhwy]
#endif
				if (!p->pCh->ucAlwaysRxDtmf) EnableRxDtmf(p->pCh, TRUE);//add bu yy for SC-5064 rec dt, 2010.07.26

                if (!p->pCh->ucAlwaysDetectBI) SetDetectBargeIn(p->pCh, TRUE);//add bu yy for SC-5064 rec dt, 2010.07.26
            }

            IsupToNextStep(p, S_CALL_TALKING);

            SetIsupAutoDialResult(p, DIAL_VOICE);

            return TRUE;

        case C_ISUP_CPG:
            memcpy((void*)&p->MsuCpg, pvData, wMsuLen);  // added by xxb,for API get CPG msu,2005.05.27.
            p->nMsuCpgLen = wMsuLen;      // added by xxb,for API get CPG msu,2005.05.27.
            //+++START+++added by gaoliang for SC-1300 客户希望我方驱动提供一个驱动收到cpg消息的事件2008/07/09

            if (NO_EVENT != nEventWorkMode && p->pCh)
            {
                EventFilter(E_RCV_Ss7IsupCpg, p->pCh->nAppCh, p->MsuCpg.pData[0]);
            }

            //+++END+++added by gaoliang for SC-1300 客户希望我方驱动提供一个驱动收到cpg消息的事件2008/07/09

            return TRUE;

        case C_ISUP_REL:
            //+++START+++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            CpyEventData(p, C_ISUP_REL, pvData, wMsuLen);

            //+++ END +++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            pCall->wAutoDialFailReason = ATDL_RcvREL;

            SetIsupAutoDialResult(p, DIAL_BUSYTONE);

            pCall->wReleaseReason = ISUP_GetRELInfo(p, (PUCHAR)pvData, wMsuLen);

            pCall->nPendingReason = PEND_AutoDialFailed;

            IsupToNextStep(p, S_CALL_PENDING);

            if (p->pCh) IsupCallPendingProc(p->pCh);

            ISUP_Send_RLC(p);

            return TRUE;

        case C_ISUP_RLC:
            p->ucEnT[5] = 1;

            p->dwT[5] = T5;

            p->ucEnT[1] = 1;

            p->dwT[1] = T1;

            ISUP_Send_REL(p, C_ISUP_REL_NORMAL_REL);

            IsupToNextStep(p, S_ISUP_WaitRLC);

            p->ucWaitRLCType = ISUP_PENDING;

            SetIsupAutoDialResult(p, DIAL_BUSYTONE);

            pCall->nPendingReason = PEND_AutoDialFailed;

            return TRUE;

        case E_ISUP_TIMER:
// +++start+++ added by yy for SC-5215, 2010.08.24
			if (p->nMaxWaitAutoDialAnswerTime > 0)
			{
			
				if (pCall->dwTimeCnt > p->nMaxWaitAutoDialAnswerTime)
				{
					p->ucEnT[5] = 1;
					p->dwT[5] = T5;
					p->ucEnT[1] = 1;
					p->dwT[1] = T1;
					ISUP_Send_REL(p, C_ISUP_REL_NORMAL_REL);
					IsupToNextStep(p, S_ISUP_WaitRLC);
					p->ucWaitRLCType = ISUP_PENDING;
					SetIsupAutoDialResult(p, DIAL_NOANSWER);
					pCall->wAutoDialFailReason = ATDL_WaitRemotePickupTimeout;//added by yy for SC-6251,2011.05.30.
					pCall->nPendingReason = PEND_AutoDialFailed;
				}
			}
			else
			{
				if (pCall->dwTimeCnt > IsupCfg.wIsupMaxWaitAutoDialAnswerTime)
				{
					p->ucEnT[5] = 1;
					p->dwT[5] = T5;
					p->ucEnT[1] = 1;
					p->dwT[1] = T1;
					ISUP_Send_REL(p, C_ISUP_REL_NORMAL_REL);
					IsupToNextStep(p, S_ISUP_WaitRLC);
					p->ucWaitRLCType = ISUP_PENDING;
					SetIsupAutoDialResult(p, DIAL_NOANSWER);
					pCall->wAutoDialFailReason = ATDL_WaitRemotePickupTimeout;//added by yy for SC-6251,2011.05.30.
					pCall->nPendingReason = PEND_AutoDialFailed;
				}

			}

            return TRUE;

        default:
            return FALSE;
        }

        break;

    case S_CALL_TALKING:

        switch (wEvent)
        {
        case E_ISUP_HANGUP:
            p->ucEnT[5] = 1;
            p->dwT[5] = T5;
            p->ucEnT[1] = 1;
            p->dwT[1] = T1;

            if (wMsuLen) ISUP_Send_REL(p, pU[0]);
            else   ISUP_Send_REL(p, C_ISUP_REL_NORMAL_REL);

            IsupToNextStep(p, S_ISUP_WaitRLC);

            p->ucWaitRLCType = ISUP_NOPENDING;

            return TRUE;

        case E_ISUP_RELEASE:
            switch (wFuncModule)
            {
            case F_ISUP_HGBS:
            case F_ISUP_HGBR:
                pCall->nPendingReason = ISUP_HardCircuitBlock;
                IsupToNextStep(p, S_CALL_PENDING);

                if (p->pCh) IsupCallPendingProc(p->pCh);

                break;
            }

            return TRUE;

        case E_ISUP_RESET:

            switch (wFuncModule)
            {
            case F_ISUP_CRR:
            case F_ISUP_CGRR:

                pCall->nPendingReason = PEND_CircuitReset;
                IsupToNextStep(p, S_CALL_PENDING);

                if (p->pCh) IsupCallPendingProc(p->pCh);

                break;
            }

            return TRUE;

        case C_ISUP_REL:
            //+++START+++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            CpyEventData(p, C_ISUP_REL, pvData, wMsuLen);
            //+++ END +++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            pCall->wReleaseReason = ISUP_GetRELInfo(p, (PUCHAR)pvData, wMsuLen);
            pCall->nPendingReason = PEND_CalleeHangupOnTalking;
            IsupToNextStep(p, S_CALL_PENDING);

            if (p->pCh) IsupCallPendingProc(p->pCh);

            return TRUE;

        case C_ISUP_RLC:
            p->ucEnT[5] = 1;

            p->dwT[5] = T5;

            p->ucEnT[1] = 1;

            p->dwT[1] = T1;

            ISUP_Send_REL(p, C_ISUP_REL_NORMAL);

            IsupToNextStep(p, S_ISUP_WaitRLC);

            pCall->nPendingReason = PEND_CalleeHangupOnTalking;

            p->ucWaitRLCType = ISUP_PENDING;

            return TRUE;

        case C_ISUP_SUS:
            p->ucEnT[6] = 1;

            p->dwT[6] = T6;

            IsupToNextStep(p, S_ISUP_Suspend);

            return TRUE;
		case C_ISUP_CPG:
            memcpy((void*)&p->MsuCpg, pvData, wMsuLen);
            p->nMsuCpgLen = wMsuLen;    
   
            if (NO_EVENT != nEventWorkMode && p->pCh)
            {
                EventFilter(E_RCV_Ss7IsupCpg, p->pCh->nAppCh, p->MsuCpg.pData[0]);
            }

            return TRUE;
        default:
            return FALSE;
        }

        break;

    case S_ISUP_WaitRLC:
    case S_CALL_PENDING:
        return ISUP_CPCI_OnCicEvent(wEvent, p, pvData, wMsuLen, wFuncModule);
        break;

    case S_ISUP_WaitSetCallerID:  // added by liuby 04.7.27 for 等待设置主叫号码

        switch (wEvent)
        {
        case E_ISUP_SetTxCallerID:
            ISUP_Send_INF(p, p->wINRData);
            IsupToNextStep(p, S_ISUP_WaitDialAnswer);
            return TRUE;

        case E_ISUP_APPENDPHONUM:
            ISUP_Send_SAM(p, (PUCHAR)pvData, wMsuLen);
            return TRUE;

        case E_ISUP_HANGUP:
            p->ucEnT[5] = 1;
            p->dwT[5]  = T5;
            p->ucEnT[1] = 1;
            p->dwT[1] = T1;

            if (wMsuLen) ISUP_Send_REL(p, pU[0]);
            else         ISUP_Send_REL(p, C_ISUP_REL_NORMAL_REL);

            IsupToNextStep(p, S_ISUP_WaitRLC);

            p->ucWaitRLCType = ISUP_NOPENDING;

            return TRUE;

        case E_ISUP_BLOCK:
            switch (wFuncModule)
            {
            case F_ISUP_BLR:
            case F_ISUP_MGBR:
                p->ucEnT[5] = 1;
                p->dwT[5]  = T5;
                p->ucEnT[1] = 1;
                p->dwT[1] = T1;
                ISUP_Send_REL(p, C_ISUP_REL_NORMAL_REL);
                IsupToNextStep(p, S_ISUP_WaitRLC);
                p->ucWaitRLCType = ISUP_PENDING;
                pCall->wAutoDialFailReason = ATDL_BlockedByRemote;
                SetIsupAutoDialResult(p, DIAL_FAILURE);
                break;
            }

            return TRUE;

        case E_ISUP_RELEASE:
            pCall->wAutoDialFailReason = ATDL_BlockedByRemote;
            pCall->nPendingReason = PEND_AutoDialFailed;
            IsupToNextStep(p, S_CALL_PENDING);

            if (p->pCh) IsupCallPendingProc(p->pCh);

            SetIsupAutoDialResult(p, DIAL_FAILURE);

            return TRUE;

        case E_ISUP_RESET:
            switch (wFuncModule)
            {
            case F_ISUP_CGRR:
            case F_ISUP_CRR:
                pCall->wAutoDialFailReason = ATDL_CircuitReset;
                pCall->nPendingReason = PEND_CircuitReset;
                IsupToNextStep(p, S_CALL_PENDING);
                SetIsupAutoDialResult(p, DIAL_FAILURE);

                if (p->pCh) IsupCallPendingProc(p->pCh);

                break;
            }

            return TRUE;

        case C_ISUP_ACM:

            CpyEventData(p, C_ISUP_ACM, pvData, wMsuLen); // added by cxq for ISUP用户部分参数设置,05.06.07

            p->nMsuCpgLen = 0; //added by xxb,for API get CPG msu,2005.05.27.
			/**********start by tlg for DS-3750********/
				if (p->pCh->bEnOpTA && !p->pCh->bEnTAHandler)
				{
					if (!p->pCh->ucAlwaysRxDtmf) 
					{
						EnableRxDtmf(p->pCh, TRUE);
					}	
					ClearToneAnalyzeResult(p->pCh);
					StartToneAnalyze(p->pCh,NULL);
					if(!p->pCh->bEnAMDHandler) 
					{
						p->pCh->bEnAMDHandler=TRUE;
						ClearAMDResult(p->pCh);
						StartAMD(p->pCh);
					}
				}
			/********end by tlg for DS-3750**********/
            IsupToNextStep(p, S_CALL_WAIT_REMOTE_PICKUP);

            SetIsupAutoDialResult(p, DIAL_ECHOTONE);
            return TRUE;

        case C_ISUP_IAM:

            if (!p->ucIsUnderMyCtrl)
            {
                p->ucCallDirection = ISUP_CALL_IN;
                IsupStepToIdle(p);
                pCall->wAutoDialFailReason = ATDL_DoubleOccupy;
                return ISUP_CPCI_OnCicEvent(wEvent, p, pvData, wMsuLen, wFuncModule);
            }

            return TRUE;

        case C_ISUP_CON:

			if (p->pCh)
            {
				//add bu yy for SC-5064 rec dt, 2010.07.26
                if (p->pCh->bEnOpTA)
                {
                    ClearToneAnalyzeResult(p->pCh);
                    StartToneAnalyze(p->pCh, NULL);
                }
#if !defined(TcNo7_EXPORTS)
                //+++START+++ Add by pgy for SC-190 真人摘机检测,2008/06/17[origin code by schuhwy]
                if (p->pCh->bEnOpTA && !p->pCh->bEnAMDHandler)
                {
                    p->pCh->bEnAMDHandler = TRUE;
                    ClearAMDResult(p->pCh);
                    StartAMD(p->pCh);
                }

                //+++END+++ Add by pgy for SC-190 真人摘机检测,2008/06/17[origin code by schuhwy]
#endif
				if (!p->pCh->ucAlwaysRxDtmf) EnableRxDtmf(p->pCh, TRUE);//add bu yy for SC-5064 rec dt, 2010.07.26

                if (!p->pCh->ucAlwaysDetectBI) SetDetectBargeIn(p->pCh, TRUE);//add bu yy for SC-5064 rec dt, 2010.07.26
            }

			IsupToNextStep(p, S_CALL_TALKING);

            SetIsupAutoDialResult(p, DIAL_VOICE);

            return TRUE;

        case C_ISUP_ANM:
            pCall->wAutoDialFailReason = ATDL_IllegalMessage;

            p->ucWaitRLCType = ISUP_PENDING;

            SetIsupAutoDialResult(p, DIAL_FAILURE);

            ISUP_CRS(E_ISUP_RESET, p, F_ISUP_SPRC, 0);

            return TRUE;

        case C_ISUP_REL:
            //+++START+++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            CpyEventData(p, C_ISUP_REL, pvData, wMsuLen);

            //+++ END +++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            pCall->wAutoDialFailReason = ATDL_RcvREL;

            pCall->wReleaseReason = ISUP_GetRELInfo(p, (PUCHAR)pvData, wMsuLen);

            switch (pCall->wReleaseReason)
            {
            case C_ISUP_REL_UNN :
            case C_ISUP_REL_LACKADDR:
                SetIsupAutoDialResult(p, DIAL_INVALID_PHONUM);
                break;
            case C_ISUP_REL_NORMAL_REL:
            case C_ISUP_REL_NORMAL:
            case C_ISUP_REL_DENY:
            case C_ISUP_REL_BLOCK :
                SetIsupAutoDialResult(p, DIAL_FAILURE);
                break;
            case C_ISUP_REL_BUSY:
                SetIsupAutoDialResult(p, DIAL_BUSYTONE);
                break;
            case C_ISUP_REL_NOREPLY:
                SetIsupAutoDialResult(p, DIAL_NOANSWER);
                break;
            default:
                SetIsupAutoDialResult(p, DIAL_FAILURE);
            }

            pCall->nPendingReason = PEND_AutoDialFailed;

            IsupToNextStep(p, S_CALL_PENDING);

            if (p->pCh) IsupCallPendingProc(p->pCh);

            ISUP_Send_RLC(p);

            return TRUE;

        case E_ISUP_TIMER:
            if (pCall->dwTimeCnt > 2000 / 8)
            {
                IsupToNextStep(p, S_ISUP_WaitDialAnswer);
                ISUP_Send_INF(p, p->wINRData);
            }

            return TRUE;

        default:
            return FALSE;
        }

        break;

    case S_ISUP_Suspend:  // added by xxb,for 处理暂停/恢复,2005.03.30

        switch (wEvent)
        {
        case E_ISUP_TIMER:

            if (pCall->dwTimeCnt > T6)
            {
                p->ucEnT[6] = 0;
                p->ucEnT[5] = 1;
                p->dwT[5] = T5;
                p->ucEnT[1] = 1;
                p->dwT[1] = T1;
                ISUP_Send_REL(p, 102);
                IsupToNextStep(p, S_ISUP_WaitRLC);
                pCall->nPendingReason = ISUP_RemoteSuspend;
                p->ucWaitRLCType = ISUP_PENDING;
            }

            return TRUE;

        case C_ISUP_RES:
            p->ucEnT[6] = 0;
            IsupToNextStep(p, S_CALL_TALKING);
#if !defined(TcNo7_EXPORTS)
            //+++START+++ Add by pgy for SC-190 真人摘机检测,2008/06/17[origin code by schuhwy]

            if (p->pCh)
            {
                if (p->pCh->bEnOpTA && !p->pCh->bEnAMDHandler)
                {
                    p->pCh->bEnAMDHandler = TRUE;
                    ClearAMDResult(p->pCh);
                    StartAMD(p->pCh);
                }
            }

            //+++END+++ Add by pgy for SC-190 真人摘机检测,2008/06/17[origin code by schuhwy]
#endif
            return TRUE;

        case C_ISUP_REL: //Release Ind.   // added by xxb for 西安德高-Isup中通道有时会在通话后暂停态停留2分钟,2006.2.15
            //+++START+++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            CpyEventData(p, C_ISUP_REL, pvData, wMsuLen);

            //+++ END +++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            pCall->wReleaseReason = ISUP_GetRELInfo(p, (PUCHAR)pvData, wMsuLen);

            pCall->nPendingReason = PEND_CalleeHangupOnSuspend;

            IsupToNextStep(p, S_CALL_PENDING);

            if (p->pCh) IsupCallPendingProc(p->pCh);

            return TRUE;

        case C_ISUP_RLC: //Call failure Ind. // added by xxb for 西安德高-Isup中通道有时会在通话后暂停态停留2分钟,2006.2.15
            p->ucEnT[5] = 1;

            p->dwT[5] = T5;

            p->ucEnT[1] = 1;

            p->dwT[1] = T1;

            ISUP_Send_REL(p, C_ISUP_REL_NORMAL);

            IsupToNextStep(p, S_ISUP_WaitRLC);

            pCall->nPendingReason = PEND_CalleeHangupOnSuspend;

            p->ucWaitRLCType = ISUP_PENDING;

            return TRUE;

        case E_ISUP_HANGUP:   // added by cxq for SUS 消息支持SsmHuangup, 2006.06.30
            if (wMsuLen) ISUP_Send_REL(p, pU[0]);
            else         ISUP_Send_REL(p, C_ISUP_REL_DENY);

            p->ucEnT[5] = 1;

            p->dwT[5] = T5;

            p->ucEnT[1] = 1;

            p->dwT[1] = T1;

            IsupToNextStep(p, S_ISUP_WaitRLC);

            p->ucWaitRLCType = ISUP_NOPENDING;

            return TRUE;

        default:
            break;
        }

        return FALSE;
    }

    return FALSE;
}


//呼入处理流程
//其要处理的状态只有空闲、等待SAM、等待INF、振铃、通话和等待RLC、远端闭塞、本地闭塞
BOOL ISUP_CPCI_OnCicEvent(WORD wEvent, PISUPCIC_INFO p, PVOID pvData, WORD wMsuLen, WORD wFuncModule)
{
    PCALL_OP pCall = &p->CallOp;
    PUCHAR  pU = (PUCHAR)pvData;
    PISUP_MSU pMsu = (PISUP_MSU)pvData;
    int i;
    int nPhoNumIsUnfixed;//added by yxh for 改进SS7收号规则, 2003.11.14

	if(wEvent == E_ISUP_SETFlag) // added by cxq for 带号码改发信息的REL, 2006.07.03
	{
		switch (*pU)
		{
		case C_ISUP_REL:
			pCall->wReleaseReason = ISUP_GetRELInfo(p, (PUCHAR)pvData, wMsuLen);
			pU ++;
			ISUP_Send_REL(p, *pU);
			p->ucEnT[5] = 1;
			p->dwT[5] = T5;
			p->ucEnT[1] = 1;
			p->dwT[1] = T1;
			IsupToNextStep(p, S_ISUP_WaitRLC);
			p->ucWaitRLCType = ISUP_NOPENDING;
			return TRUE;
		}
	}

    switch (pCall->wCallStep)
    {
    case S_CALL_STANDBY:
    case S_CALL_LOCKED:

        switch (wEvent)
        {
        case E_ISUP_PICKUP:

            if (pCall->wCallStep == S_CALL_STANDBY)
                IsupRmvFromIdleCicQueue(p);

            IsupToNextStep(p, S_CALL_PICKUPED);

            p->ucCallDirection = ISUP_CALL_OUT;

            return TRUE;

        case E_ISUP_AUTODIAL:
            p->ucCallDirection = ISUP_CALL_OUT;

            return ISUP_CPCO_OnCicEvent(wEvent, p, pvData, wMsuLen, wFuncModule);

        case E_ISUP_SearchIdleCh:
            if (pCall->wCallStep != S_CALL_STANDBY)
                return FALSE;

            p->ucCallDirection = ISUP_CALL_NO;

            IsupToNextStep(p, S_CALL_LOCKED);

            IsupRmvFromIdleCicQueue(p);

            return TRUE;

        case E_ISUP_RESET:
            switch (wFuncModule)
            {
            case F_ISUP_CRR:
            case F_ISUP_CGRR:
                IsupStepToIdle(p);
                break;
            }

            return TRUE;

        case E_ISUP_BLOCK:
            IsupStepToIdle(p);
            break;

        case E_ISUP_RELEASE:
            IsupStepToIdle(p);
            break;

        case C_ISUP_IAM:
            p->ucCallDirection = ISUP_CALL_IN;

            CpyEventData(p, C_ISUP_IAM, pvData, wMsuLen);  //---Start--- added by cxq for ISUP用户部分参数设置,05.06.07
            ISUP_SaveIAMInfo(p, pvData, wMsuLen);

            if (pCall->wCallStep == S_CALL_STANDBY)
                IsupRmvFromIdleCicQueue(p);

            i = IsupCheckPhoNum(p, &nPhoNumIsUnfixed); // modified by yxh for 改进SS7收号规则, 2003.11.14

            if (i == 1)
            {

                if (nPhoNumIsUnfixed == 1) // added by yxh for 改进SS7收号规则, 2003.11.14
                {
					pCall->nPendingReason =  PEND_WaitBckStpMsg;
                    IsupToNextStep(p, S_CALL_PENDING);
					
                    return TRUE;
                }

                if (p->bNeedCallerId && (pCall->nRxCallerIdLen == 0))
                {
                    ISUP_Send_INR(p);
                    IsupToNextStep(p, S_ISUP_WaitINF);
                    return TRUE;
                }

                if (pCall->bAutoSendKB)
                {
					//Start Add by pgy , if(IAM need 导通检验 10 , 那么等待COT) SC-3220
					if (((pCall->ucContinuity>>2)&0x03) == 0x2)	//在前一电路上完成导通校验，其他情况暂不处理，比如0x1：在该电路上需要导通校验
					{
						IsupToNextStep(p, S_ISUP_WaitCOT);	//等待COT，直至T8超时
						return TRUE;
					}
					//End Add by pgy SC-3220
					
                    ISUP_Send_ACM(p);
                    IsupToNextStep(p, S_CALL_RINGING);
                }
                else
                {
					//added by yy for OS-7617
					if (((pCall->ucContinuity>>2)&0x03) == 0x2)	//在前一电路上完成导通校验，其他情况暂不处理，比如0x1：在该电路上需要导通校验
					{
						IsupToNextStep(p, S_ISUP_WaitCOT);	//等待COT，直至T8超时
						return TRUE;
					}
					pCall->nPendingReason =  PEND_WaitBckStpMsg;
                    IsupToNextStep(p, S_CALL_PENDING);
					
                }

                return TRUE;
            }
            else if (i == 2)
            {
                //if (nPhoNumIsUnfixed == 1) // added by yxh for 改进SS7收号规则, 2003.11.14
                {
					//added by yy for OS-7617
					if (((pCall->ucContinuity>>2)&0x03) == 0x2)	//在前一电路上完成导通校验，其他情况暂不处理，比如0x1：在该电路上需要导通校验
					{
						IsupToNextStep(p, S_ISUP_WaitCOT);	//等待COT，直至T8超时
						return TRUE;
					}

					pCall->nPendingReason =  PEND_WaitBckStpMsg;
                    IsupToNextStep(p, S_CALL_PENDING);
					
                    return TRUE;
                }

                IsupToNextStep(p, S_ISUP_WaitSAM);
            }
            else return TRUE;

            return TRUE;

        case C_ISUP_REL:
            //+++START+++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            CpyEventData(p, C_ISUP_REL, pvData, wMsuLen);

            //+++ END +++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            pCall->wReleaseReason = ISUP_GetRELInfo(p, (PUCHAR)pvData, wMsuLen);

            ISUP_Send_RLC(p);

            break;

        case C_ISUP_RLC:  //不处理，抛弃
            break;

        case E_ISUP_TIMER:
            if ((pCall->dwTimeCnt > T5) && (pCall->wCallStep == S_CALL_LOCKED))
            {
                IsupStepToIdle(p);
            }

            break;
	  //start: added by wang_hui 
      case E_ISUP_HANGUP:
           IsupStepToIdle(p);
           return TRUE;
      //end 
        default:
            return FALSE;
        }

        break;

    case S_ISUP_WaitSAM:

        switch (wEvent)
        {
        case E_ISUP_HANGUP:

            if (wMsuLen) ISUP_Send_REL(p, pU[0]);
            else         ISUP_Send_REL(p, (UCHAR)p->dwREL_DENY_SetToOther);

            p->ucEnT[5] = 1;

            p->dwT[5] = T5;

            p->ucEnT[1] = 1;

            p->dwT[1] = T1;

            IsupToNextStep(p, S_ISUP_WaitRLC);

            p->ucWaitRLCType = ISUP_NOPENDING;

            return TRUE;

        case E_ISUP_BLOCK:
            if (wFuncModule == F_ISUP_MGBS)
            {
                IsupStepToIdle(p);
            }

            return TRUE;

        case E_ISUP_RESET:

            switch (wFuncModule)
            {
            case F_ISUP_CRR:
            case F_ISUP_CGRR:
                IsupStepToIdle(p);
                break;

            }

            return TRUE;

        case E_ISUP_RELEASE:

            switch (wFuncModule)
            {
            case F_ISUP_HGBS:
            case F_ISUP_HGBR:
                IsupStepToIdle(p);
                break;
            }

            return TRUE;

        case C_ISUP_SAM:
            ISUP_SaveSAMInfo(p, pvData, wMsuLen);

            //i = IsupCheckPhoNum(p);//masked by yxh for 改进SS7收号规则, 2003.11.14
            i = IsupCheckPhoNum(p, &nPhoNumIsUnfixed);//added by yxh for 改进SS7收号规则, 2003.11.14

            if (i == 1)
            {
                if (nPhoNumIsUnfixed == 1) //+++START+++added by yxh for 改进SS7收号规则, 2003.11.14
                {
					pCall->nPendingReason =  PEND_WaitBckStpMsg;
                    IsupToNextStep(p, S_CALL_PENDING);
					
                    return TRUE;
                }

                if (p->bNeedCallerId && (pCall->nRxCallerIdLen == 0))
                {
                    ISUP_Send_INR(p);
                    IsupToNextStep(p, S_ISUP_WaitINF);
                    return TRUE;
                }

                if (pCall->bAutoSendKB)
                {
                    ISUP_Send_ACM(p);
                    IsupToNextStep(p, S_CALL_RINGING);
                }
                else
                {
					pCall->nPendingReason = PEND_WaitBckStpMsg;
                    IsupToNextStep(p, S_CALL_PENDING);
					
                }

                return TRUE;
            }

            return TRUE;

        case C_ISUP_REL:
            //+++START+++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            CpyEventData(p, C_ISUP_REL, pvData, wMsuLen);
            //+++ END +++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            pCall->wReleaseReason = ISUP_GetRELInfo(p, (PUCHAR)pvData, wMsuLen);
            IsupStepToIdle(p);
            ISUP_Send_RLC(p);
            return TRUE;

        case C_ISUP_RLC:
            ISUP_Send_REL(p, C_ISUP_REL_NORMAL);
            p->ucEnT[5] = 1;
            p->dwT[5] = T5;
            p->ucEnT[1] = 1;
            p->dwT[1] = T1;
            IsupToNextStep(p, S_ISUP_WaitRLC);
            p->ucWaitRLCType = ISUP_NOPENDING;
            return TRUE;

        case E_ISUP_TIMER:

            if (pCall->dwTimeCnt > T5)
            {
                ISUP_Send_REL(p, C_ISUP_REL_LACKADDR);
                p->ucEnT[5] = 1;
                p->dwT[5] = T5;
                p->ucEnT[1] = 1;
                p->dwT[1] = T1;
                IsupToNextStep(p, S_ISUP_WaitRLC);
                p->ucWaitRLCType = ISUP_PENDING;
            }

            return TRUE;

        default:
            return FALSE;
        }

        break;

	//start add by pgy for wait COT SC-3220
	case S_ISUP_WaitCOT:
		switch(wEvent)
		{
		case E_ISUP_HANGUP:
			if (wMsuLen) ISUP_Send_REL(p, pU[0]);
			else         ISUP_Send_REL(p,(UCHAR)p->dwREL_DENY_SetToOther);
			p->ucEnT[5] = 1;
			p->dwT[5] = T5;
			p->ucEnT[1] = 1;
			p->dwT[1] = T1;
			IsupToNextStep(p, S_ISUP_WaitRLC);
			p->ucWaitRLCType = ISUP_NOPENDING;
			return TRUE;

		case E_ISUP_BLOCK:
			if(wFuncModule == F_ISUP_MGBS)
			{
				IsupStepToIdle(p);
			}
			return TRUE;

		case E_ISUP_RESET:
			switch(wFuncModule)
			{
			case F_ISUP_CRR:
			case F_ISUP_CGRR:
				IsupStepToIdle(p);
				break;

			}
			return TRUE;

		case E_ISUP_RELEASE:
			switch(wFuncModule)
			{
			 case F_ISUP_HGBS:
			 case F_ISUP_HGBR:
				IsupStepToIdle(p);
				break;
			}
			
			return TRUE;

		case C_ISUP_COT:
			if(0x01 == ISUP_GetCOTInfo(p, (PUCHAR)pvData, wMsuLen))	//导通校验成功
			{
				if(pCall->bAutoSendKB)//added by yy for OS-7617
				{
					ISUP_Send_ACM(p);
					IsupToNextStep(p, S_CALL_RINGING);
				}
				else
				{
					pCall->nPendingReason =  PEND_WaitBckStpMsg;
					IsupToNextStep(p, S_CALL_PENDING);
				}
			}
			else
			{
					ISUP_Send_REL(p,C_ISUP_REL_NORMAL_REL);
					p->ucEnT[5] = 1;
					p->dwT[5] = T5;
					p->ucEnT[1] = 1;
					p->dwT[1] = T1;
					IsupToNextStep(p, S_ISUP_WaitRLC);
					p->ucWaitRLCType = ISUP_PENDING;
					pCall->nPendingReason = PEND_AutoDialFailed;
			}
			return TRUE;

		case C_ISUP_REL:
			//+++START+++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
			CpyEventData(p, C_ISUP_REL, pvData, wMsuLen);
			//+++ END +++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
			pCall->wReleaseReason = ISUP_GetRELInfo(p, (PUCHAR)pvData, wMsuLen);
			IsupStepToIdle(p);
			ISUP_Send_RLC(p);
			return TRUE;

		case C_ISUP_RLC:
			ISUP_Send_REL(p,C_ISUP_REL_NORMAL);
			p->ucEnT[5] = 1;
			p->dwT[5] = T5;
			p->ucEnT[1] = 1;
			p->dwT[1] = T1;
			IsupToNextStep(p, S_ISUP_WaitRLC);
			p->ucWaitRLCType = ISUP_NOPENDING;
			return TRUE;

		case E_ISUP_TIMER:
			if(pCall->dwTimeCnt > T8 )
			{
				ISUP_Send_REL(p,C_ISUP_REL_NORMAL_REL);
				p->ucEnT[5] = 1;
				p->dwT[5] = T5;
				p->ucEnT[1] = 1;
				p->dwT[1] = T1;
				IsupToNextStep(p, S_ISUP_WaitRLC);
				p->ucWaitRLCType = ISUP_PENDING;
				pCall->nPendingReason = PEND_AutoDialFailed;
			}
			return TRUE;

		default:
			return FALSE;
		}
		break;
	//end add by pgy for wait COT SC-3220

    case S_ISUP_WaitINF:

        switch (wEvent)
        {
        case E_ISUP_HANGUP:

            if (wMsuLen) ISUP_Send_REL(p, pU[0]);
            else         ISUP_Send_REL(p, (UCHAR)p->dwREL_DENY_SetToOther);

            p->ucEnT[5] = 1;

            p->dwT[5] = T5;

            p->ucEnT[1] = 1;

            p->dwT[1] = T1;

            IsupToNextStep(p, S_ISUP_WaitRLC);

            p->ucWaitRLCType = ISUP_NOPENDING;

            return TRUE;

        case E_ISUP_BLOCK:
            if (wFuncModule == F_ISUP_MGBS)
            {
                IsupStepToIdle(p);
            }

            return TRUE;

        case E_ISUP_RESET:

            switch (wFuncModule)
            {
            case F_ISUP_CRR:
            case F_ISUP_CGRR:
                IsupStepToIdle(p);
                break;

            }

            return TRUE;

        case E_ISUP_RELEASE:

            switch (wFuncModule)
            {
            case F_ISUP_HGBS:
            case F_ISUP_HGBR:
                IsupStepToIdle(p);
                break;
            }

            return TRUE;

        case C_ISUP_INF:
            ISUP_GetINFInfo(p, (PUCHAR)pvData, wMsuLen);

            if (pCall->bAutoSendKB)
            {
                ISUP_Send_ACM(p);
                IsupToNextStep(p, S_CALL_RINGING);
            }
            else
            {
				pCall->nPendingReason = PEND_WaitBckStpMsg;
                IsupToNextStep(p, S_CALL_PENDING);
				
            }

            return TRUE;

        case C_ISUP_REL:
            //+++START+++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            CpyEventData(p, C_ISUP_REL, pvData, wMsuLen);
            //+++ END +++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            pCall->wReleaseReason = ISUP_GetRELInfo(p, (PUCHAR)pvData, wMsuLen);
            IsupStepToIdle(p);
            ISUP_Send_RLC(p);
            return TRUE;

        case C_ISUP_RLC:
            ISUP_Send_REL(p, C_ISUP_REL_NORMAL);
            p->ucEnT[5] = 1;
            p->dwT[5] = T5;
            p->ucEnT[1] = 1;
            p->dwT[1] = T1;
            IsupToNextStep(p, S_ISUP_WaitRLC);
            p->ucWaitRLCType = ISUP_NOPENDING;
            return TRUE;

        case C_ISUP_SAM:
            ISUP_SaveSAMInfo(p, pvData, wMsuLen);
            return TRUE;


        case E_ISUP_TIMER:

            if (pCall->dwTimeCnt > T1)  //10s
            {
                if (pCall->bAutoSendKB)
                {
                    ISUP_Send_ACM(p);
                    IsupToNextStep(p, S_CALL_RINGING);
                }
                else
                {
					pCall->nPendingReason = PEND_WaitBckStpMsg;
                    IsupToNextStep(p, S_CALL_PENDING);
					
                }
            }

            return TRUE;

        default:
            return FALSE;
        }

        break;

    case S_CALL_RINGING:

        switch (wEvent)
        {
        case E_ISUP_PICKUP:

            if (p->pCh)
            {
                if (p->pCh->bEnOpTA)
                {
                    ClearToneAnalyzeResult(p->pCh);
                    StartToneAnalyze(p->pCh, NULL);
                }
#if !defined(TcNo7_EXPORTS)
                //+++START+++ Add by pgy for SC-190 真人摘机检测,2008/06/17[origin code by schuhwy]
                if (p->pCh->bEnOpTA && !p->pCh->bEnAMDHandler)
                {
                    p->pCh->bEnAMDHandler = TRUE;
                    ClearAMDResult(p->pCh);
                    StartAMD(p->pCh);
                }

                //+++END+++ Add by pgy for SC-190 真人摘机检测,2008/06/17[origin code by schuhwy]
#endif
                if (!p->pCh->ucAlwaysRxDtmf) EnableRxDtmf(p->pCh, TRUE);

                if (!p->pCh->ucAlwaysDetectBI) SetDetectBargeIn(p->pCh, TRUE);
            }

            if (0x07 == IsupCfg.ucCalledPickupMsgInd) // added by xxb, for 呼入摘机发送消息ANM/CON可配置,2005.05.27
                ISUP_Send_CON(p);      // added by xxb, for 呼入摘机发送消息ANM/CON可配置,2005.05.27
            else ISUP_Send_ANM(p);      // added by xxb, for 呼入摘机发送消息ANM/CON可配置,2005.05.27

            IsupToNextStep(p, S_CALL_TALKING);

            return TRUE;

        case E_ISUP_HANGUP:
            if (wMsuLen) ISUP_Send_REL(p, pU[0]);
            else         ISUP_Send_REL(p, (UCHAR)p->dwREL_DENY_SetToOther);

            p->ucEnT[5] = 1;

            p->dwT[5] = T5;

            p->ucEnT[1] = 1;

            p->dwT[1] = T1;

            IsupToNextStep(p, S_ISUP_WaitRLC);

            p->ucWaitRLCType = ISUP_NOPENDING;

            return TRUE;

        case E_ISUP_APPENDPHONUM:
            return FALSE;

        case E_ISUP_BLOCK:
            return FALSE;

        case E_ISUP_RESET:
            switch (wFuncModule)
            {
            case F_ISUP_CRR:
            case F_ISUP_CGRR:
                IsupStepToIdle(p);
                break;
            }

            return TRUE;

        case E_ISUP_RELEASE:

            if ((wFuncModule == F_ISUP_HGBS) || (wFuncModule == F_ISUP_HGBR))
            {
                IsupStepToIdle(p);
            }

            return TRUE;

        case C_ISUP_RLC:
            ISUP_Send_REL(p, C_ISUP_REL_NORMAL);
            p->ucEnT[5] = 1;
            p->dwT[5] = T5;
            p->ucEnT[1] = 1;
            p->dwT[1] = T1;
            IsupToNextStep(p, S_ISUP_WaitRLC);
            p->ucWaitRLCType = ISUP_NOPENDING;
            return TRUE;

        case C_ISUP_REL:
            //+++START+++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            CpyEventData(p, C_ISUP_REL, pvData, wMsuLen);
            //+++ END +++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12

            if (IsupCfg.bRingToPending)
            {
                pCall->wReleaseReason = ISUP_GetRELInfo(p, (PUCHAR)pvData, wMsuLen);
				pCall->nPendingReason = PEND_RemoteHangupOnRinging;
                IsupToNextStep(p, S_CALL_PENDING);
				

                if (p->pCh) IsupCallPendingProc(p->pCh);

                return TRUE;
            }
            else
            {
                pCall->wReleaseReason = ISUP_GetRELInfo(p, (PUCHAR)pvData, wMsuLen);
                ISUP_Send_RLC(p);
                IsupStepToIdle(p);
                return TRUE;
            }

        case C_ISUP_SAM:

            ISUP_SaveSAMInfo(p, pvData, wMsuLen);
            return TRUE;

        default:
            return FALSE;
        }

        break;

    case S_CALL_TALKING:

        switch (wEvent)
        {
        case E_ISUP_PICKUP:
            return FALSE;

        case E_ISUP_HANGUP:

            if (wMsuLen) ISUP_Send_REL(p, pU[0]);
            else         ISUP_Send_REL(p, C_ISUP_REL_NORMAL_REL);

            p->ucEnT[5] = 1;

            p->dwT[5] = T5;

            p->ucEnT[1] = 1;

            p->dwT[1] = T1;

            IsupToNextStep(p, S_ISUP_WaitRLC);

            p->ucWaitRLCType = ISUP_NOPENDING;

            return TRUE;

        case E_ISUP_APPENDPHONUM:
            return FALSE;

        case E_ISUP_BLOCK://不作处理
            return FALSE;

        case E_ISUP_RESET:
            switch (wFuncModule)
            {
            case F_ISUP_CRR:
            case F_ISUP_CGRR:
				pCall->nPendingReason = PEND_CircuitReset;
                IsupToNextStep(p, S_CALL_PENDING);
				

                if (p->pCh) IsupCallPendingProc(p->pCh);

                break;
            }

            return TRUE;

        case E_ISUP_RELEASE:

            if ((wFuncModule == F_ISUP_HGBS) || (wFuncModule == F_ISUP_HGBR))
            {
				pCall->nPendingReason = ISUP_HardCircuitBlock;
                IsupToNextStep(p, S_CALL_PENDING);
				

                if (p->pCh) IsupCallPendingProc(p->pCh);
            }

            return TRUE;

        case C_ISUP_REL:
            //+++START+++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            CpyEventData(p, C_ISUP_REL, pvData, wMsuLen);
            //+++ END +++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            pCall->wReleaseReason = ISUP_GetRELInfo(p, (PUCHAR)pvData, wMsuLen);
			pCall->nPendingReason = PEND_RemoteHangupOnTalking;
            IsupToNextStep(p, S_CALL_PENDING);
			

            if (p->pCh) IsupCallPendingProc(p->pCh);

            return TRUE;

        case C_ISUP_CCL:
            //+++START+++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            CpyEventData(p, C_ISUP_CCL, pvData, wMsuLen);
            //+++ END +++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            pCall->wReleaseReason = C_ISUP_REL_NORMAL_REL;
			pCall->nPendingReason = PEND_RemoteHangupOnTalking;
            IsupToNextStep(p, S_CALL_PENDING);
			

            if (p->pCh) IsupCallPendingProc(p->pCh);

            return TRUE;

        case C_ISUP_RLC:
            ISUP_Send_REL(p, C_ISUP_REL_NORMAL);

            p->ucEnT[5] = 1;

            p->dwT[5] = T5;

            p->ucEnT[1] = 1;

            p->dwT[1] = T1;

            IsupToNextStep(p, S_ISUP_WaitRLC);

            pCall->nPendingReason = PEND_RemoteHangupOnTalking;

            p->ucWaitRLCType = ISUP_PENDING;

            return TRUE;

        case C_ISUP_SUS:  // modified by xxb,for 处理暂停/恢复,2005.03.30
            p->ucEnT[6] = 1;

            p->dwT[6] = T6;

            IsupToNextStep(p, S_ISUP_Suspend);

            return TRUE;

        default:
            return FALSE;
        }

        break;

    case S_ISUP_WaitRLC:

        switch (wEvent)
        {
        case E_ISUP_TIMER:

            if (p->ucEnT[1])
            {
                if (--p->dwT[1] == 0)
                {
					ISUP_Send_REL(p, p->CallOp.wReleaseReason);//modified by yy for SC-2580, 2009.04.08
                    p->dwT[1] = T1;
                }
            }

            if (p->ucEnT[5])
            {
                if (--p->dwT[5] == 0)
                {
                    p->ucEnT[1] = 0;
                    p->ucEnT[5] = 0;
                    ISUP_CRS(E_ISUP_RESET, p, F_ISUP_CPC, 1);
                }
            }

			ISUP_CRS(E_ISUP_TIMER, p, F_ISUP_SYS, 0);	//need timer event

            return TRUE;

        case E_ISUP_RESET:
            p->ucEnT[1] = 0;
            p->ucEnT[5] = 0;

            switch (wFuncModule)
            {
            case F_ISUP_CRR:
            case F_ISUP_CGRR:

                if (p->ucWaitRLCType == ISUP_PENDING)
                {
                    IsupToNextStep(p, S_CALL_PENDING);

                    if (p->pCh) IsupCallPendingProc(p->pCh);
                }
                else
                    IsupStepToIdle(p);

                break;
            }

            return TRUE;

        case E_ISUP_RELEASE:

            if ((wFuncModule == F_ISUP_HGBS) || (wFuncModule == F_ISUP_HGBR))
            {
                p->ucEnT[1] = 0;
                p->ucEnT[5] = 0;

                if (p->ucWaitRLCType == ISUP_PENDING)
                {
                    IsupToNextStep(p, S_CALL_PENDING);

                    if (p->pCh) IsupCallPendingProc(p->pCh);
                }
                else
                    IsupStepToIdle(p);
            }

            return TRUE;

        case C_ISUP_RLC:
            p->ucEnT[1] = 0;
            p->ucEnT[5] = 0;

            if (p->ucWaitRLCType == ISUP_PENDING)
            {
                if (p->pCh) IsupCallPendingProc(p->pCh);

                IsupToNextStep(p, S_CALL_PENDING);
            }
            else
                IsupStepToIdle(p);

            return TRUE;

        case C_ISUP_REL:
            //+++START+++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            CpyEventData(p, C_ISUP_REL, pvData, wMsuLen);

            //+++ END +++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            pCall->wReleaseReason = ISUP_GetRELInfo(p, (PUCHAR)pvData, wMsuLen);

            ISUP_Send_RLC(p);

            return TRUE;

        default:
            return FALSE;
        }

        break;

    case S_ISUP_LocallyBlocked:

        switch (wEvent)
        {
        case E_ISUP_PICKUP:

            if ((p->wBLRStep != S_ISUP_IDLE) ||
                    (p->wHLBStep != S_ISUP_IDLE) ||
                    (p->wHRBStep != S_ISUP_IDLE))
                return FALSE;

            IsupRmvFromIdleCicQueue(p);

            p->ucCallDirection = ISUP_CALL_OUT;

            IsupToNextStep(p, S_CALL_PICKUPED);

            return TRUE;

        case E_ISUP_AUTODIAL:
            if ((p->wBLRStep != S_ISUP_IDLE) ||
                    (p->wHLBStep != S_ISUP_IDLE) ||
                    (p->wHRBStep != S_ISUP_IDLE))
                return FALSE;

            p->ucCallDirection = ISUP_CALL_OUT;

            return ISUP_CPCO_OnCicEvent(wEvent, p, pvData, wMsuLen, F_ISUP_APP);

        case E_ISUP_UNBLOCK:
            IsupStepToIdle(p);

            return TRUE;

        case E_ISUP_SearchIdleCh:
            p->ucCallDirection = ISUP_CALL_NO;

            IsupToNextStep(p, S_CALL_LOCKED);

            IsupRmvFromIdleCicQueue(p);

            return TRUE;

        case C_ISUP_REL:
            //+++START+++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            CpyEventData(p, C_ISUP_REL, pvData, wMsuLen);

            //+++ END +++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            pCall->wReleaseReason = ISUP_GetRELInfo(p, (PUCHAR)pvData, wMsuLen);

            ISUP_Send_RLC(p);

            return TRUE;

        case C_ISUP_IAM:
            CpyEventData(p, C_ISUP_IAM, pvData, wMsuLen); // added by cxq for ISUP用户部分参数设置,05.06.07

            if (p->wBLRStep == S_ISUP_REMOTEBLOCK)
                ISUP_BLR(E_ISUP_UNBLOCK, p, F_ISUP_CPC);

            if (p->wHRBStep == S_ISUP_REMOTEBLOCK)
                ISUP_HRB(E_ISUP_UNBLOCK, p, F_ISUP_CPC);

            if (p->wBLSStep == S_ISUP_LOCALBLOCK)
                ISUP_BLS(E_ISUP_BLOCK, p, F_ISUP_CPC);

            return FALSE;

        default:
            return FALSE;
        }

        break;

    case S_ISUP_RemotelyBlocked:

        switch (wEvent)
        {
        case E_ISUP_PICKUP:
            return FALSE;
		//++Start++ added by xiaxinjun for OS-1669 2012.07.17
		case E_ISUP_RESET:
			switch (wFuncModule)
			{
            case F_ISUP_CRR:
            case F_ISUP_CGRR:
                IsupStepToIdle(p);
                break;
			}
		//++End++ added by xiaxinjun for OS-1669 2012.07.17
        case E_ISUP_UNBLOCK:
		//case E_ISUP_RESET:	//add by pgy for recvive CGB and next receive GRS. SC-4126 //masked by xiaxinjun for OS-1669 2012.07.17
            IsupStepToIdle(p);
            return TRUE;

        case C_ISUP_REL:
            //+++START+++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            CpyEventData(p, C_ISUP_REL, pvData, wMsuLen);
            //+++ END +++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            pCall->wReleaseReason = ISUP_GetRELInfo(p, (PUCHAR)pvData, wMsuLen);
            ISUP_Send_RLC(p);
            return TRUE;

        case C_ISUP_IAM:

            if (p->wBLRStep == S_ISUP_REMOTEBLOCK)
            {
                //ISUP_BLR(E_ISUP_UNBLOCK, p, F_ISUP_CPC);
            }

            if (p->wHRBStep == S_ISUP_REMOTEBLOCK)
                ISUP_HRB(E_ISUP_UNBLOCK, p, F_ISUP_CPC);


            if (p->wBLSStep == S_ISUP_LOCALBLOCK)
            {
                ISUP_BLS(E_ISUP_BLOCK, p, F_ISUP_CPC);
                return FALSE;
            }

            if (p->wHLBStep == S_ISUP_LOCALBLOCK)
            {
                return FALSE;
            }

            p->ucCallDirection = ISUP_CALL_IN;

            CpyEventData(p, C_ISUP_IAM, pvData, wMsuLen); //---Start--- added by cxq for ISUP用户部分参数设置,05.06.07
            ISUP_SaveIAMInfo(p, pvData, wMsuLen);


            //i = IsupCheckPhoNum(p);//masked by yxh for 改进SS7收号规则, 2003.11.14
            i = IsupCheckPhoNum(p, &nPhoNumIsUnfixed);//added by yxh for 改进SS7收号规则, 2003.11.14

            if (i == 1)
            {
                //+++START+++added by yxh for 改进SS7收号规则, 2003.11.14
                if (nPhoNumIsUnfixed == 1)
                {
					pCall->nPendingReason =  PEND_WaitBckStpMsg;
                    IsupToNextStep(p, S_CALL_PENDING);
					
                    return TRUE;
                }

                //+++ END +++added by yxh for 改进SS7收号规则, 2003.11.14

                if (p->bNeedCallerId && (pCall->nRxCallerIdLen == 0))
                {
                    ISUP_Send_INR(p);
                    IsupToNextStep(p, S_ISUP_WaitINF);
                    return TRUE;
                }

                if (pCall->bAutoSendKB)
                {
					//Start Add by pgy , if(IAM need 导通检验 10 , 那么等待COT) SC-3220
					if (((pCall->ucContinuity>>2)&0x03) == 0x2)	//在前一电路上完成导通校验，其他情况暂不处理，比如0x1：在该电路上需要导通校验
					{
						IsupToNextStep(p, S_ISUP_WaitCOT);	//等待COT，直至T8超时
						return TRUE;
					}
					//End Add by pgy SC-3220
                    ISUP_Send_ACM(p);
                    IsupToNextStep(p, S_CALL_RINGING);
                }
                else
                {
					//added by yy for OS-7617
					if (((pCall->ucContinuity>>2)&0x03) == 0x2)	//在前一电路上完成导通校验，其他情况暂不处理，比如0x1：在该电路上需要导通校验
					{
						IsupToNextStep(p, S_ISUP_WaitCOT);	//等待COT，直至T8超时
						return TRUE;
					}
                    pCall->nPendingReason =  PEND_WaitBckStpMsg;
                    IsupToNextStep(p, S_CALL_PENDING);
                }

                return TRUE;
            }
            else if (i == 2)
            {
                //+++START+++added by yxh for 改进SS7收号规则, 2003.11.14
                //if (nPhoNumIsUnfixed == 1)
                {
					//added by yy for OS-7617
					if (((pCall->ucContinuity>>2)&0x03) == 0x2)	//在前一电路上完成导通校验，其他情况暂不处理，比如0x1：在该电路上需要导通校验
					{
						IsupToNextStep(p, S_ISUP_WaitCOT);	//等待COT，直至T8超时
						return TRUE;
					}

                    pCall->nPendingReason =  PEND_WaitBckStpMsg;
                    IsupToNextStep(p, S_CALL_PENDING);
                    return TRUE;
                }

                //+++ END +++added by yxh for 改进SS7收号规则, 2003.11.14
                //pCall->wCallStep = S_ISUP_WaitSAM;
                IsupToNextStep(p, S_ISUP_WaitSAM);
            }
            else
                return TRUE;

        default:
            return FALSE;
        }

        break;

    case S_CALL_PENDING:

        switch (wEvent)
        {
        case E_ISUP_SETKB:

            if (pCall->nPendingReason != PEND_WaitBckStpMsg)
                return FALSE;

            switch (*pU)
            {
            case C_ISUP_ACM:
                ISUP_Send_ACM(p);
                IsupToNextStep(p, S_CALL_RINGING);
                break;

            case C_ISUP_REL:
                //+++START+++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
                CpyEventData(p, C_ISUP_REL, pvData, wMsuLen);
                //+++ END +++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
                pCall->wReleaseReason = ISUP_GetRELInfo(p, (PUCHAR)pvData, wMsuLen);
                pU ++;
                ISUP_Send_REL(p, *pU);
                p->ucEnT[5] = 1;
                p->dwT[5] = T5;
                p->ucEnT[1] = 1;
                p->dwT[1] = T1;
                IsupToNextStep(p, S_ISUP_WaitRLC);
                p->ucWaitRLCType = ISUP_NOPENDING;
                break;

            case C_ISUP_INR:  // added by ouyang for 深圳赛宁,2004.6.7
                ISUP_Send_INR(p);
                IsupToNextStep(p, S_ISUP_WaitINF);
                break;
            }

            return TRUE;

        case E_ISUP_PICKUP:

            if (pCall->nPendingReason != PEND_WaitBckStpMsg)
                return FALSE;

			if (p->pCh)
            {
				//add bu yy for SC-5064 rec dt, 2010.07.26
                if (p->pCh->bEnOpTA)
                {
                    ClearToneAnalyzeResult(p->pCh);
                    StartToneAnalyze(p->pCh, NULL);
                }
#if !defined(TcNo7_EXPORTS)
                //+++START+++ Add by pgy for SC-190 真人摘机检测,2008/06/17[origin code by schuhwy]
                if (p->pCh->bEnOpTA && !p->pCh->bEnAMDHandler)
                {
                    p->pCh->bEnAMDHandler = TRUE;
                    ClearAMDResult(p->pCh);
                    StartAMD(p->pCh);
                }

                //+++END+++ Add by pgy for SC-190 真人摘机检测,2008/06/17[origin code by schuhwy]
                
#endif
				if (!p->pCh->ucAlwaysRxDtmf) EnableRxDtmf(p->pCh, TRUE);//add bu yy for SC-5064 rec dt, 2010.07.26

                if (!p->pCh->ucAlwaysDetectBI) SetDetectBargeIn(p->pCh, TRUE);//add bu yy for SC-5064 rec dt, 2010.07.26
            }

            ISUP_Send_CON(p);

            IsupToNextStep(p, S_CALL_TALKING);
			
            return TRUE;

        case E_ISUP_HANGUP:
            if (pCall->nPendingReason == PEND_WaitBckStpMsg)
            {
                if (wMsuLen) ISUP_Send_REL(p, pU[0]);
                else         ISUP_Send_REL(p, (UCHAR)p->dwREL_DENY_SetToOther);

                p->ucEnT[5] = 1;

                p->dwT[5] = T5;

                p->ucEnT[1] = 1;

                p->dwT[1] = T1;

                IsupToNextStep(p, S_ISUP_WaitRLC);

                p->ucWaitRLCType = ISUP_NOPENDING;

                return TRUE;
            }

            if ((pCall->nPendingReason == PEND_RemoteHangupOnTalking) ||
                    (pCall->nPendingReason == PEND_CalleeHangupOnTalking) ||
                    (pCall->nPendingReason == PEND_RemoteHangupOnRinging))  //added by mengjin for RingToPending.2005.7.11
                ISUP_Send_RLC(p);

            IsupStepToIdle(p);

            return TRUE;

        case C_ISUP_REL:
            //+++START+++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            CpyEventData(p, C_ISUP_REL, pvData, wMsuLen);

            //+++ END +++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            pCall->wReleaseReason = ISUP_GetRELInfo(p, (PUCHAR)pvData, wMsuLen);

            if (pCall->nPendingReason == PEND_WaitBckStpMsg)
            {
                ISUP_Send_RLC(p);
                IsupStepToIdle(p);
                return TRUE;
            }

            break;

        case C_ISUP_IAM:
            CpyEventData(p, C_ISUP_IAM, pvData, wMsuLen); //---Start--- added by cxq for ISUP用户部分参数设置,05.06.07

            ISUP_Send_REL(p, C_ISUP_REL_BUSY);
            return TRUE;

        case E_ISUP_RESET:

            switch (wFuncModule)
            {
            case F_ISUP_CRR:
            case F_ISUP_CGRR:
                IsupStepToIdle(p);
                break;
            }

            return TRUE;

        case C_ISUP_SAM:

            if (pCall->nPendingReason == PEND_WaitBckStpMsg)
            {
                ISUP_SaveSAMInfo(p, pvData, wMsuLen);
            }

            return TRUE;


        case E_ISUP_TIMER:

            if (pCall->dwTimeCnt > T5)
            {
                if (pCall->nPendingReason == PEND_WaitBckStpMsg)
                {
                    ISUP_Send_REL(p, (UCHAR)p->dwREL_DENY_SetToOther);

                    p->ucEnT[5] = 1;
                    p->dwT[5] = T5;
                    p->ucEnT[1] = 1;
                    p->dwT[1] = T1;
                    IsupToNextStep(p, S_ISUP_WaitRLC);
                    p->ucWaitRLCType = ISUP_NOPENDING;
                    return TRUE;
                }

                if ((pCall->nPendingReason == PEND_RemoteHangupOnTalking) ||
                        (pCall->nPendingReason == PEND_CalleeHangupOnTalking))
                    ISUP_Send_RLC(p);

                IsupStepToIdle(p);
            }

            return TRUE;

        default:

            return FALSE;
        }

        break;

        //+++start+++ added by xxb,for 处理暂停/恢复,2005.03.30
    case S_ISUP_Suspend:

        switch (wEvent)
        {
        case E_ISUP_TIMER:

            if (pCall->dwTimeCnt > T6)
            {
                p->ucEnT[6] = 0;
                p->ucEnT[5] = 1;
                p->dwT[5] = T5;
                p->ucEnT[1] = 1;
                p->dwT[1] = T1;
                ISUP_Send_REL(p, 102);
                IsupToNextStep(p, S_ISUP_WaitRLC);
                pCall->nPendingReason = ISUP_RemoteSuspend;
                p->ucWaitRLCType = ISUP_PENDING;
            }

            return TRUE;

        case C_ISUP_RES:
            p->ucEnT[6] = 0;
            IsupToNextStep(p, S_CALL_TALKING);
#if !defined(TcNo7_EXPORTS)
            //+++START+++ Add by pgy for SC-190 真人摘机检测,2008/06/17[origin code by schuhwy]

            if (p->pCh)
            {
                if (p->pCh->bEnOpTA && !p->pCh->bEnAMDHandler)
                {
                    p->pCh->bEnAMDHandler = TRUE;
                    ClearAMDResult(p->pCh);
                    StartAMD(p->pCh);
                }
            }

            //+++END+++ Add by pgy for SC-190 真人摘机检测,2008/06/17[origin code by schuhwy]
#endif

            return TRUE;

        case C_ISUP_REL:  // added by xxb for 西安德高-Isup中通道有时会在通话后暂停态停留2分钟,2006.2.15
            //+++START+++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            CpyEventData(p, C_ISUP_REL, pvData, wMsuLen);

            //+++ END +++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
            pCall->wReleaseReason = ISUP_GetRELInfo(p, (PUCHAR)pvData, wMsuLen);
			pCall->nPendingReason = PEND_RemoteHangupOnSuspend;
            IsupToNextStep(p, S_CALL_PENDING);
					

            if (p->pCh) IsupCallPendingProc(p->pCh);

            return TRUE;

        case C_ISUP_RLC:  // added by xxb for 西安德高-Isup中通道有时会在通话后暂停态停留2分钟,2006.2.15
            ISUP_Send_REL(p, C_ISUP_REL_NORMAL);

            p->ucEnT[5] = 1;

            p->dwT[5] = T5;

            p->ucEnT[1] = 1;

            p->dwT[1] = T1;

            IsupToNextStep(p, S_ISUP_WaitRLC);

            pCall->nPendingReason = PEND_RemoteHangupOnSuspend;

            p->ucWaitRLCType = ISUP_PENDING;

            return TRUE;

        case E_ISUP_HANGUP:  // added by cxq for SUS 消息支持SsmHuangup, 2006.06.30
            if (wMsuLen) ISUP_Send_REL(p, pU[0]);
            else         ISUP_Send_REL(p, C_ISUP_REL_DENY);

            p->ucEnT[5] = 1;

            p->dwT[5] = T5;

            p->ucEnT[1] = 1;

            p->dwT[1] = T1;

            IsupToNextStep(p, S_ISUP_WaitRLC);

            p->ucWaitRLCType = ISUP_NOPENDING;

            return TRUE;

        default:
            break;
        }

        return FALSE;

        //+++end+++ added by xxb,for 处理暂停/恢复,2005.03.30
    }

    return FALSE;
}


int IsupAutoDial(PISUPCIC_INFO pCic, LPCSTR szPhoNum)
{
    int  i, k = 0;
    char szPhoBuf[70];
    WORD wLen = strlen(szPhoNum);

    for (i = 0; i < wLen; i++)
    {
        if (CharToIsupPhoNum(szPhoNum[i]) != 0xff) // modified by xxb,for ISUP地址信号增加备用信号,2005.06.27
        {
            szPhoBuf[k++] = szPhoNum[i];
        }
    }

    szPhoBuf[k] = '\0';

    EnterCriticalSection(&csSs7APILock);
    BOOL bResult = IsupOnCicEvent(E_ISUP_AUTODIAL, pCic, szPhoBuf, k, F_ISUP_APP);
    LeaveCriticalSection(&csSs7APILock);

    if (!bResult)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not open! pcm=%u ts=%u", pCic->ucLocalPcmNo, pCic->ucTs);
		debug_print(LOG_ERR,szSsmErrMsg);
    }

    return bResult ? 0 : -1;
}

int IsupSetTxCallerId(PISUPCIC_INFO pCic, LPSTR pszTxCallerId)
{
    PCALL_OP pCall = &pCic->CallOp;
    //+++start+++ added by sh for ISUP设置主叫号码长度由20改为50位, 2007.6.12
    int nLen;
    nLen = strlen(pszTxCallerId);

    if (nLen > 50)
        //+++ end +++ added by sh for ISUP设置主叫号码长度由20改为50位, 2007.6.12
// if((pCall->nTxCallerIdLen=strlen(pszTxCallerId)) > 21)//modified by cxq for isup 主叫号码,2005.6.29 //masked by sh for ISUP设置主叫号码长度由20改为50位, 2007.6.12
    {
		pszTxCallerId[50] = 0;
		nLen = 50;
#if 0
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Error: length of caller-ID out of range! pcm=%u ts=%u", pCic->ucLocalPcmNo, pCic->ucTs);
		debug_print(LOG_ERR,szSsmErrMsg);
        return -1;
#endif
    }

    //pCall->nTxCallerIdLen = nLen; //added by sh for ISUP设置主叫号码长度由20改为50位, 2007.6.12//masked by yy for Q5314-36

    WORD k;

    for (k = 0; k < nLen; k++)//modified by yy for Q5314-36
    {
        //+++begin+++ masked by xxb,for ISUP地址信号增加备用信号,2005.06.27
        // UCHAR u = pszTxCallerId[k] - 0x30;
        // if(u > 10)
        //+++end+++ masked by xxb,for ISUP地址信号增加备用信号,2005.06.27
        //+++begin+++ added by xxb,for ISUP地址信号增加备用信号,2005.06.27
        UCHAR u = CharToIsupPhoNum(pszTxCallerId[k]);

        if (u == 0xff)
            //+++end+++ added by xxb,for ISUP地址信号增加备用信号,2005.06.27
        {
			pCall->nTxCallerIdLen = 0;
			EnterCriticalSection(&csSs7APILock);
			
			// BOOL bResult = IsupOnCicEvent(E_ISUP_SetTxCallerID, IsupCfg.pCicInfo+pCh->wCicIndex, NULL, k,F_ISUP_APP);
			BOOL bResult = IsupOnCicEvent(E_ISUP_SetTxCallerID, pCic, NULL, 0, F_ISUP_APP);
			
			LeaveCriticalSection(&csSs7APILock);

            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Error: phone number of caller-ID must be 0..9! pcm=%u ts=%u", pCic->ucLocalPcmNo, pCic->ucTs);
            debug_print(LOG_ERR,szSsmErrMsg);
			return -1;
        }

        WORD r = k % 2, m = k / 2;

        pCall->szTxCallerIdBuf[m] = (r == 0) ? u : (u << 4) | pCall->szTxCallerIdBuf[m];
    }

	pCall->nTxCallerIdLen = nLen;//added by yy for Q5314-36

    if (IsupCfg.ucSendSTSignal && pCall->nTxCallerIdLen)
    {
        UCHAR u = 0x0f;
        WORD r = pCall->nTxCallerIdLen % 2, m = pCall->nTxCallerIdLen / 2;
        pCall->szTxCallerIdBuf[m] = (r == 0) ? u : (u << 4) | pCall->szTxCallerIdBuf[m];
        pCall->nTxCallerIdLen++;
    }

    //++Start++added by liuby 04.7.27 for 等待设置主叫号码
    EnterCriticalSection(&csSs7APILock);

// BOOL bResult = IsupOnCicEvent(E_ISUP_SetTxCallerID, IsupCfg.pCicInfo+pCh->wCicIndex, NULL, k,F_ISUP_APP);
    BOOL bResult = IsupOnCicEvent(E_ISUP_SetTxCallerID, pCic, NULL, k, F_ISUP_APP);

    LeaveCriticalSection(&csSs7APILock);

    //++End++added by liuby 04.7.27 for 等待设置主叫号码

    return pCall->nTxCallerIdLen;
}

int IsupGetTxCallerId(PISUPCIC_INFO pCic, LPSTR pszTxCallerId)
{
    PCALL_OP pCall = &pCic->CallOp;

    for (WORD k = 0; k < pCall->nTxCallerIdLen; k++)
    {
        WORD m = k / 2;
        UCHAR u = pCall->szTxCallerIdBuf[m];

        if (k % 2 == 0) u &= 0x0f;
        else  u >>= 4;

        //pszTxCallerId[k] += IsupCfg.AddressSignal[u]; //masked by xxh for IsupGetTxCallerId, 2006.4.14
        pszTxCallerId[k] = IsupCfg.AddressSignal[u]; //added by xxh for IsupGetTxCallerId, 2006.4.14
    }

    if (pszTxCallerId[pCall->nTxCallerIdLen-1] == 0xf)
    {
        pszTxCallerId[pCall->nTxCallerIdLen-1] = 0;
        return pCall->nTxCallerIdLen - 1;
    }
    else
        return pCall->nTxCallerIdLen;
}

BOOL IsupPickup(PISUPCIC_INFO pCic)
{
    PCALL_OP pCall = &pCic->CallOp;

    EnterCriticalSection(&csSs7APILock);
    BOOL bResult = IsupOnCicEvent(E_ISUP_PICKUP, pCic, NULL, 0, F_ISUP_APP);
    LeaveCriticalSection(&csSs7APILock);

    if (!bResult)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not open! pcm=%u ts=%u", pCic->ucLocalPcmNo, pCic->ucTs);
		debug_print(LOG_ERR,szSsmErrMsg);
    }

    return bResult;
}

//+++start+++ added by xxb for 051223-new-贵阳朗玛-Isup实现通道在摘机时能回计费或免费的应答消息,2005.2.8
BOOL IsupPickupANX(PISUPCIC_INFO pCic, int nANX)
{
    PCALL_OP pCall = &pCic->CallOp;

    //0计费未说明,1计费,2免费

    switch (nANX)
    {
    case 0:
        pCic->wBackwardCallInd = pCic->wBackwardCallInd & 0xfffc;
        break;
    case 1:
        pCic->wBackwardCallInd = (pCic->wBackwardCallInd & 0xfffc) | 0x2; //bitBA = 10
        break;
    case 2:
        pCic->wBackwardCallInd = (pCic->wBackwardCallInd & 0xfffc) | 0x1; //bitBA = 01
        break;
    default:
        pCic->wBackwardCallInd = IsupCfg.wBackwardCallInd;
        break;
    }

    EnterCriticalSection(&csSs7APILock);

    BOOL bResult = IsupOnCicEvent(E_ISUP_PICKUP, pCic, NULL, 0, F_ISUP_APP);
    LeaveCriticalSection(&csSs7APILock);

    if (!bResult)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not open! pcm=%u ts=%u", pCic->ucLocalPcmNo, pCic->ucTs);
		debug_print(LOG_ERR,szSsmErrMsg);
    }

    return bResult;
}//+++end+++ added by xxb for 051223-new-贵阳朗玛-Isup实现通道在摘机时能回计费或免费的应答消息,2005.2.8


BOOL IsupHangup(PISUPCIC_INFO pCic)
{
    PCALL_OP pCall = &pCic->CallOp;

    EnterCriticalSection(&csSs7APILock);
    BOOL bResult = IsupOnCicEvent(E_ISUP_HANGUP, pCic, NULL, 0, F_ISUP_APP);
    LeaveCriticalSection(&csSs7APILock);

    if (!bResult)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not open! pcm=%u ts=%u", pCic->ucLocalPcmNo, pCic->ucTs);
		debug_print(LOG_ERR,szSsmErrMsg);
    }

    //fix SC-4926 by xzg 2010.7.1 when hangup, reset ACMContent and IAMContent
    pCic->bACM = FALSE;      
    pCic->wACMLength = 0;     
    memset(pCic->ucACMContent, 0, 281);  
    pCic->bIAM = FALSE;      
    pCic->wIAMLength = 0;     
    memset(pCic->ucIAMContent, 0, 281);  


    return bResult;
}

BOOL IsupHangupEx(PISUPCIC_INFO pCic, UCHAR ucCauseVal)
{
    UCHAR uc = ucCauseVal;
    PCALL_OP pCall = &pCic->CallOp;

    EnterCriticalSection(&csSs7APILock);
    BOOL bResult = IsupOnCicEvent(E_ISUP_HANGUP, pCic, &uc, 1, F_ISUP_APP);
    LeaveCriticalSection(&csSs7APILock);

    if (!bResult)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not open! pcm=%u ts=%u", pCic->ucLocalPcmNo, pCic->ucTs);
		debug_print(LOG_ERR,szSsmErrMsg);
    }

    //fix SC-4926 by xzg 2010.7.1 when hangup, reset ACMContent and IAMContent
    pCic->bACM = FALSE;      
    pCic->wACMLength = 0;     
    memset(pCic->ucACMContent, 0, 281);  
    pCic->bIAM = FALSE;      
    pCic->wIAMLength = 0;     
    memset(pCic->ucIAMContent, 0, 281); 

    return bResult;
}


void IsupCallProcInit(PCH_INFO pCh, BOOL bFirstTime)
{
    if (pCh->wCicIndex == -1) return;

    PISUPCIC_INFO p = IsupCfg.pCicInfo + pCh->wCicIndex;

    PCALL_OP pCall = &p->CallOp;

    EnableRxDtmf(pCh, pCh->ucAlwaysRxDtmf);

    ClearRxDtmfBuf(pCh);

    if (bFirstTime)
    {
        IsupSetTxCallerId(IsupCfg.pCicInfo + pCh->wCicIndex, IsupCfg.szCalloutCallerIdPcm[p->ucLocalPcmNo]);//modify by yy for DS-577 

        pCall->dwUnavailableFlag = UNAVAILABLE_PcmSyncLos |  // appended by cxg for V3.31,南京
                                   UNAVAILABLE_Mtp3Unusuable;
    }

    pCall->bAutoSendKB = IsupCfg.bAutoSendACM;

    pCall->bAutoSendINF = IsupCfg.bAutoSendINF;//added by liuby for 等待设置主叫号码 04.7.27
    pCall->dwLocalBlockFlag = 0L;
    IsupToNextStep(p, S_CALL_UNAVAILABLE);
}

void InitIsupCallProc(PISUPCIC_INFO p)
{
    PCH_INFO pCh = p->pCh;
    PCALL_OP pCall = &p->CallOp;

    if (pCh)
    {
        EnableRxDtmf(pCh, pCh->ucAlwaysRxDtmf);
        ClearRxDtmfBuf(pCh);
    }

    memset(pCall->szAutoDialBuf, 0, AutoDialBUFSIZE);

    pCall->nTxPhoNumPos = 0;
    pCall->nTxPhoNumLen = 0;

    memset(pCall->pcRxPhoNumBuf, 0, RxPhoNumBUFSIZE);
    pCall->nRxPhoNumPos = 0;
    memset(pCall->pcRx1stPhoNumBuf, 0, RxPhoNumBUFSIZE);
    pCall->nRx1stPhoNumPos = 0;

    pCall->nMaxRxPhoNumLen = 0;

    memset(pCall->szRxCallerIdBuf, 0, RxCallerIdBUFSIZE);
    pCall->nRxCallerIdPos = 0;
    pCall->nRxCallerIdLen = 0;
    //pCall->dwDtmfCallerIDInterTimeOut = Cfg.dwDtmfCallerIDInterTimeOut; //masked by yxh for 代码整理, 2007.07.05

    memset(pCall->szRxCallerIdExBuf, 0, RxCallerIdExBUFSIZE);
    pCall->nRxCallerIdLenEx = 0;
    pCall->nRxCallerIdWaitTime = 0;
    pCall->nRxOldCallerIdLenEx = 0;

    pCall->wAutoDialResult = DIAL_STANDBY;
    pCall->dwTimeCnt = 0L;
    pCall->bPickup = FALSE;

    pCall->bCallIn = FALSE;

    IsupSetTxCallerId(p, IsupCfg.szCalloutCallerIdPcm[p->ucLocalPcmNo]);
    pCall->dwUnavailableFlag = UNAVAILABLE_PcmSyncLos |  // appended by cxg for V3.31,南京
                               UNAVAILABLE_Mtp3Unusuable;

    pCall->bAutoSendKB = IsupCfg.bAutoSendACM;
    pCall->bAutoSendINF = IsupCfg.bAutoSendINF; //added by liuby for 等待设置主叫号码 04.7.27
    pCall->dwLocalBlockFlag = 0L;
    IsupToNextStep(p, S_CALL_UNAVAILABLE);
}


BOOL IsupAppendPhoNum(PISUPCIC_INFO pCic, LPCSTR szPhoNum)
{
    int  i, k = 0;
    WORD wLen = strlen(szPhoNum);
    char szPhoBuf[70];

    for (i = 0; i < wLen; i++) // Modified by xxb,for ISUP地址信号增加备用信号,2005.06.27
    {
        if (CharToIsupPhoNum(szPhoNum[i]) != 0xff) szPhoBuf[k++] = szPhoNum[i];
    }

    szPhoBuf[k] = '\0';

    EnterCriticalSection(&csSs7APILock);
    BOOL bResult = IsupOnCicEvent(E_ISUP_APPENDPHONUM, pCic, szPhoBuf, k, F_ISUP_APP);
    LeaveCriticalSection(&csSs7APILock);

    if (!bResult)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not open! pcm=%u ts=%u", pCic->ucLocalPcmNo, pCic->ucTs);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
		debug_print(LOG_ERR,szSsmErrMsg);
    }

    return bResult;
}


void ClearIsupAutoCallResult(PCH_INFO pCh)
{
    if (pCh->bEnOpTA)
    {
        ClearToneAnalyzeResult(pCh);
        CloseToneAnalyze(pCh, NULL);
    }

    if (Cfg.bAutoClearCallerIdBufOnHangup)
    {
        pCh->pCallOp->nRxPhoNumPos = 0;
        pCh->pCallOp->nRx1stPhoNumPos = 0;
        ClearCallerId(pCh);
        ClearCallerIdEx(pCh);
    }

    CancelWaitDtmf(pCh);

    TxDtmfHandler(pCh, E_APP_STOPTXDTMF);
    ClearRxDtmfBuf(pCh);

    if (!pCh->ucAlwaysRxDtmf) EnableRxDtmf(pCh, FALSE);

    if (!pCh->ucAlwaysDetectBI) SetDetectBargeIn(pCh, FALSE);
}


void OnRcvISUPCicPcmNo(UCHAR ucIpId, PTCP_MSG pTcpMsg)
{
    int  nDpcNo, nLocalPcmNo, ts;
// WORD wCicPcm;
    WORD *pW;
    TCP_MSG TcpMsg;
    WORD cic_start, cic_end;
    PISUPCIC_INFO pIsupCic;

    nDpcNo      = (int)  pTcpMsg->ucPara;
// wCicPcm     = (WORD) pTcpMsg->ucMsu[0];
    pW = (WORD *)pTcpMsg->ucMsu;
    nLocalPcmNo = *pW++;
    cic_start = *pW++;
    cic_end = *pW;

// DumpMemory(ucIpId, (unsigned char *)pTcpMsg, 8);

    if (nDpcNo >= nMaxDpc || nLocalPcmNo >= (UCHAR)nMaxPcm ||
            PcmInfo[nLocalPcmNo].nSs7_XUP != 1)
    {
        TcpMsg.ucType   = CLIENT_ISUPCicPcmNoAckError;
        TcpMsg.ucPara   = pTcpMsg->ucPara;
        TcpMsg.ucMsu[0] = pTcpMsg->ucMsu[0];
        TcpMsg.ucMsu[1] = pTcpMsg->ucMsu[1];
        FIFOPush(&Q_C4SysCmd[ucIpId], 0, TCPHEAD + 2, (PUCHAR)(&TcpMsg));
#ifdef SHP_A3_TRACE
#ifdef _DEBUG
        wsprintf(szDVStr,
                 "<Ss7C@Ss7EvtHandler> ERROR: rcv \"SERVER_ISUPCicPcmNo\" frm ");
        wsprintf(szDVStr0,
                 "S@%hu with DPC[%hu]:Cic_No[%hu:%hu]=LclPcm[%hu]",
                 ucIpId,
                 nDpcNo,
                 cic_start, cic_end,
                 nLocalPcmNo);
        strcat(szDVStr, szDVStr0);
		debug_print(LOG_ERR,szDVStr);
//        OutputDebugString(szDVStr);
#endif
#endif
        return;
    }


    PcmInfo[nLocalPcmNo].nDpcIndex = nDpcNo;

// PcmInfo[nLocalPcmNo].wCicPcm   = wCicPcm;
    PcmInfo[nLocalPcmNo].wCicPcm   = 0;
	PcmInfo[nLocalPcmNo].cic_start = cic_start;
	PcmInfo[nLocalPcmNo].cic_end = cic_end;

    for (ts = 0; ts < 32; ts++)
    {
        if (IsupCfg.wCicToCicIdx[nLocalPcmNo][ts] == INVALID_ISUPCIC_INDEX)
            continue;

        pIsupCic = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[nLocalPcmNo][ts];

        pIsupCic->wCic = ts + (cic_start/32)*32;
    }

    if (bDVSs7ClntProc)
    {
#ifdef SHP_A3_TRACE
#ifdef _DEBUG
        wsprintf(szDVStr,
                 "<Ss7C@Ss7EvtHandler>: rcv \"SERVER_ISUPCicPcmNo\" frm ");
        wsprintf(szDVStr0,
                 "S@%hu with DPC[%hu]:Cic_No[%hu:%hu]=LclPcm[%hu]",
                 ucIpId,
                 nDpcNo,
                 cic_start, cic_end,
                 nLocalPcmNo);
        strcat(szDVStr, szDVStr0);
		debug_print(LOG_INFO,szDVStr);
//        OutputDebugString(szDVStr);
#endif
#endif
    }
}

// +++start+++ added by yy for SC-5215, 2010.08.24
int IsupSetMaxWaitAutoDialAnswerTime(PISUPCIC_INFO pCic, int nSeconds)
{
	pCic->nMaxWaitAutoDialAnswerTime = nSeconds * 1000 / Cfg.nSysIntTime;
	return 0;
}

BOOL ISUP_SetKB(PISUPCIC_INFO pCic, BYTE btSigKB)
{
    UCHAR ucMsgType[2];
    PISUPCIC_INFO p = pCic;

    switch (btSigKB)
    {
    case 1:  //空闲计费
    case 6:
        //p->wACM = (IsupCfg.wBackwardCallInd & 0xfff0) | 0x0006;
        //added by xxb for 051223-new-贵阳朗玛-Isup实现通道在摘机时能回计费或免费的应答消息,2005.2.8
        //p->wBackwardCallInd = (p->wBackwardCallInd & 0xfffc) | 0x0002;

		p->wACM = IsupCfg.wBackwardCallInd;
        p->wBackwardCallInd = p->wBackwardCallInd;
        ucMsgType[0] = C_ISUP_ACM;
        break;
    case 7:  //空闲免费
        //p->wACM = (IsupCfg.wBackwardCallInd & 0xfff0) | 0x0005;
        //added by xxb for 051223-new-贵阳朗玛-Isup实现通道在摘机时能回计费或免费的应答消息,2005.2.8
        //p->wBackwardCallInd = (p->wBackwardCallInd & 0xfffc) | 0x0001;

		p->wACM = IsupCfg.wBackwardCallInd;
        p->wBackwardCallInd = p->wBackwardCallInd;
        ucMsgType[0] = C_ISUP_ACM;
        break;

    case 2:  //被叫忙
        ucMsgType[0] = C_ISUP_REL;
        ucMsgType[1] = C_ISUP_REL_BUSY;
        break;
    case 3:  //地址不全
        ucMsgType[0] = C_ISUP_REL;
        ucMsgType[1] = C_ISUP_REL_LACKADDR;
        break;
        break;
    case 4:  //呼叫拒绝
        ucMsgType[0] = C_ISUP_REL;
        ucMsgType[1] = C_ISUP_REL_DENY;
        break;
    case 5:  //无应答
        ucMsgType[0] = C_ISUP_REL;
        ucMsgType[1] = C_ISUP_REL_NOREPLY;
        break;

        //++Start++added by ouyang for 深圳赛宁,2004.6.7
    case 8:  //无应答
        ucMsgType[0] = C_ISUP_INR;
        break;
        //++end++added by ouyang for 深圳赛宁,2004.6.7

        //++Start++added by mengjin for 东信,2005.5.17
    case 9:  //无应答
        ucMsgType[0] = C_ISUP_REL;
        ucMsgType[1] = C_ISUP_USER_ABSENT;
        break;
        //++End++added by mengjin for 东信,2005.5.17
        //++Start++added by gb 
    case 10:  
        ucMsgType[0] = C_ISUP_REL;
        ucMsgType[1] = C_ISUP_REL_UNN;
	 //++End++added by gb
        break;
    default: //其他呼叫失败，目前不支持
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Error: KB=%d out of range! pcm=%u ts=%u", btSigKB, pCic->ucLocalPcmNo, pCic->ucTs);
		debug_print(LOG_ERR,szSsmErrMsg);
        return FALSE;
    }

    if (!IsupOnCicEvent(E_ISUP_SETKB, p, (PVOID)ucMsgType, 2, 0))
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not open! pcm=%u ts=%u", pCic->ucLocalPcmNo, pCic->ucTs);
		debug_print(LOG_ERR,szSsmErrMsg);
        return FALSE;
    }

    return TRUE;
}

void CalculateIsupCicCtrl(PISUPCIC_INFO p)
{
    DWORD dwDpc = DpcList[PcmInfo[p->ucLocalPcmNo].nDpcIndex].dwDpc; // appended by cxg for multi-DPC,2002.04.02
    //DWORD dwSpc = (Opc.ucMsa<<16) + (Opc.ucSsa<<8) + Opc.ucSp;  // masked by ouyang for 多OPC,2004.7.8
    DWORD dwSpc = DpcList[PcmInfo[p->ucLocalPcmNo].nDpcIndex].dwOpc;    //added by ouyang for 多OPC,2004.7.8
	if (p->ucPcmMyCtrl == 1) //本端主控偶
	{
		if ((p->ucTs % 2) == 0) p->ucIsUnderMyCtrl = 0x01; // 偶数电路，本端主控
			else                 p->ucIsUnderMyCtrl = 0x00; // 奇数电路，对端主控
	}
	else if(p->ucPcmMyCtrl == 2) //对端主控偶
	{
		if ((p->ucTs % 2) == 0) p->ucIsUnderMyCtrl = 0x00; // 偶数电路，对端主控
			else                 p->ucIsUnderMyCtrl = 0x01; // 奇数电路，本端主控
	}
	else
	{
		if (dwSpc > dwDpc)   //本地信令点编码大
			if ((p->ucTs % 2) == 0) p->ucIsUnderMyCtrl = 0x01; // 偶数电路，本端主控
			else                 p->ucIsUnderMyCtrl = 0x00; // 奇数电路，对端主控
		else       //本地信令点编码小
			if ((p->ucTs % 2) == 0) p->ucIsUnderMyCtrl = 0x00; // 偶数电路，对端主控
			else                 p->ucIsUnderMyCtrl = 0x01; // 奇数电路，本端主控
	}

// if (p->ucLocalPcmNo == 0)
// 	printf("---------------------------p->ucPcmMyCtrl %d\n", p->ucPcmMyCtrl);
}



// 首先从主控电路FIFO缓冲区中寻找，其次从非主控电路LIFO缓冲区中寻找
int  IsupSearchIdleCalloutCh(DWORD dwSearchMode, int nLinkSet) // appended by cqb for 031024 : 指定信令链路组搜索空闲通道 , 2003.10.30
{
    EnterCriticalSection(&csSs7APILock);
    int cic;

    if ((cic = IsupPopFIFO(dwSearchMode, nLinkSet)) == -1) cic = IsupPopLIFO(dwSearchMode, nLinkSet); // 指定信令链路组搜索空闲通道 , 2003.10.30

    if (cic != -1)
    {
        IsupOnCicEvent(E_ISUP_SearchIdleCh, IsupCfg.pCicInfo + cic, NULL, 0, F_ISUP_APP);
    }

    LeaveCriticalSection(&csSs7APILock);

    return cic;
}


PISUPCIC_INFO pLifoCur;  // 非主控电路LIFO缓冲区的当前指针
PISUPCIC_INFO pFifoHead;  // 主控电路FIFO缓冲区链表的头指针
PISUPCIC_INFO pFifoTail;  // 主控电路FIFO缓冲区链表的尾指针

void IsupInitLIFO()
{
    PISUPCIC_INFO pCic;

    for (WORD w = 0; w < IsupCfg.wMaxCic; w++)
    {
        pCic = IsupCfg.pCicInfo + w;

        pCic->wLast = 0xffff;
        pCic->wNext = 0xffff;
    }

    pLifoCur = NULL;
}

void IsupPushLIFO(PISUPCIC_INFO pCic)
{
    if (pLifoCur == NULL)    // LIFO 空,没有数据
    {
        pCic->wNext = pCic->wLast = 0xffff;
        pLifoCur = pCic;
    }
    else
    {
        if (pCic->wLast != 0xffff || pCic->wNext != 0xffff)
        {
			return;
        }
		pLifoCur->wNext = pCic->wIndex;

        pCic->wLast = pLifoCur->wIndex;
        pCic->wNext = 0xffff;
        pLifoCur = pCic;
    }
}

//Modified by cqb for 031024 : 指定信令链路组搜索空闲通道 , 2003.10.30
int IsupPopLIFO(DWORD dwSearchMode , int nLinkSet)
{
    int nCicIdx = -1;
    PISUPCIC_INFO pLast;

    pLast = NULL;        //appended by cqb for 031024 : 指定信令链路组搜索空闲通道 , 2003.10.30
    PISUPCIC_INFO pCic = NULL;

	u_short usFrom,usTo;
	usFrom = nLinkSet;
	usTo   = nLinkSet>>16;

    if (pLifoCur != NULL)
    {
        if (0 == dwSearchMode)        // 搜索所有空闲电路
        {
            nCicIdx = (int)pLifoCur->wIndex;

            if (pLifoCur->wLast == 0xffff) pLifoCur = NULL;
            else
            {
                pLast = IsupCfg.pCicInfo + pLifoCur->wLast;
                pLifoCur->wLast = 0xffff;
                pLast->wNext = 0xffff;
                pLifoCur = pLast;
            }

            return nCicIdx;
        }
        else if (1 == dwSearchMode)       // 搜索指定信令链路组空闲电路
        {
            pCic = pLifoCur;

            do
            {
                if (nLinkSet == PcmInfo[pCic->ucLocalPcmNo].nDpcIndex)
                    break;

                if (0xffff == pCic->wLast)
                    return -1;
            }
            while (pCic = IsupCfg.pCicInfo + pCic->wLast);
        }
        else if (2 == dwSearchMode)       // 搜索空闲通道
        {
            pCic = pLifoCur;

            do
            {
                if (pCic->pCh && ValidateAppCh(pCic->pCh->nAppCh))//modified by jyp for sc-1192, 返回-1,2008-8-4
                    break;

                if (0xffff == pCic->wLast)
                    return -1;
            }
            while (pCic = IsupCfg.pCicInfo + pCic->wLast);
        }
        else if (3 == dwSearchMode)       // 搜索指定信令链路组空闲通道
        {
            pCic = pLifoCur;

            do
            {
                if (nLinkSet == PcmInfo[pCic->ucLocalPcmNo].nDpcIndex && pCic->pCh && ValidateAppCh(pCic->pCh->nAppCh))//modified by jyp for sc-1192, 返回-1,2008-8-4
                    break;

                if (0xffff == pCic->wLast)
                    return -1;
            }
            while (pCic = IsupCfg.pCicInfo + pCic->wLast);
        }

        //+++++START+++++ added by jyp for sc-1472 对指定pcm搜索空闲通道,2008-8-15
        else if (4 == dwSearchMode)       // 搜索指定链路空闲通道
        {
            pCic = pLifoCur;

            do
            {
                if (nLinkSet == pCic->ucLocalPcmNo && pCic->pCh && ValidateAppCh(pCic->pCh->nAppCh))
                    break;

                if (0xffff == pCic->wLast)
                    return -1;
            }
            while (pCic = IsupCfg.pCicInfo + pCic->wLast);
        } //+++++ END +++++ added by jyp for sc-1472 对指定pcm搜索空闲通道,2008-8-15
		//+++START+++added by ym for OS-5969 增加PCM中继 2015/1/7
		else if (5 == dwSearchMode)     
        {
            pCic = pLifoCur;

            do
            {
                if ((pCic->pCh->nAppCh>=usFrom) && (pCic->pCh->nAppCh<=usTo) && pCic->pCh && ValidateAppCh(pCic->pCh->nAppCh))
                    break;

                if (0xffff == pCic->wLast)
                    return -1;
            }
            while (pCic = IsupCfg.pCicInfo + pCic->wLast);
        }//+++END+++added by ym for OS-5969 增加PCM中继 2015/1/7
        else return -1;
		/*
        if (pCic == pLifoCur)
        {
            nCicIdx = pLifoCur->wIndex;

            if (pLifoCur->wLast == 0xffff) pLifoCur = NULL;
            else
            {
                pLast = IsupCfg.pCicInfo + pLifoCur->wLast;
                pLifoCur->wLast = 0xffff;
                pLast->wNext = 0xffff;
                pLifoCur = pLast;
            }
        }
        else if (0xffff == pCic->wLast)
        {
            PISUPCIC_INFO pCic1 = NULL;
            nCicIdx = pCic->wIndex;
            pCic1 = IsupCfg.pCicInfo + pCic->wNext;
            pCic1->wLast = 0xffff;
            pCic->wNext  = 0xffff;
        }
        else
        {
            nCicIdx = pCic->wIndex;
            PISUPCIC_INFO pCic1 = NULL , pCic2 = NULL;
            pCic1 = IsupCfg.pCicInfo + pCic->wNext;
            pCic2 = IsupCfg.pCicInfo + pCic->wLast;
            pCic1->wLast = pCic2->wIndex;
            pCic2->wNext = pCic1->wIndex;
        }
		*/
		nCicIdx = pCic->wIndex;
		IsupRmvLIFO(pCic);
    }

    return nCicIdx;
}

void IsupRmvLIFO(PISUPCIC_INFO pCic)
{
    PISUPCIC_INFO pLast, pNext;

    if (pCic->wNext == 0xffff)
    {
        if (pCic->wLast == 0xffff)
        {
            if (pCic == pLifoCur) pLifoCur = NULL; // pCic is the only one unit in the LIFO buffer
            else        ; // pCic is not in the LIFO buffer
        }
        else          // pCic is the newest
        {
            pLifoCur = IsupCfg.pCicInfo + pCic->wLast;
            pLifoCur->wNext = 0xffff;
            pCic->wLast = 0xffff;
        }
    }
    else        // pCic is not the newest one
    {
        if (pCic->wLast == 0xffff) // and pCic is the oldest one
        {
            pNext = IsupCfg.pCicInfo + pCic->wNext;
            pNext->wLast = 0xffff;

            pCic->wNext = 0xffff;
        }
        else       // pCic is in the middle of the LIFO buffer
        {
            pLast = IsupCfg.pCicInfo + pCic->wLast;
            pNext = IsupCfg.pCicInfo + pCic->wNext;
            pLast->wNext = pNext->wIndex;
            pNext->wLast = pLast->wIndex;

            pCic->wLast = 0xffff;
            pCic->wNext = 0xffff;
        }
    }
}


void IsupInitFIFO()
{
    PISUPCIC_INFO pCic;

    for (WORD w = 0; w < IsupCfg.wMaxCic; w++)
    {
        pCic = IsupCfg.pCicInfo + w;

        pCic->wLast = 0xffff;
        pCic->wNext = 0xffff;
    }

    pFifoHead = pFifoTail = NULL;
}


void IsupPushFIFO(PISUPCIC_INFO pCic)
{
    if (pFifoTail == NULL)    // FIFO 空,没有数据
    {
        pCic->wNext = pCic->wLast = 0xffff;
        pFifoHead = pFifoTail = pCic;
    }
    else
    {
        if (pCic->wLast != 0xffff || pCic->wNext != 0xffff)
        {
			return;
        }
		pFifoTail->wNext = pCic->wIndex;

        pCic->wLast = pFifoTail->wIndex;
        pCic->wNext = 0xffff;
        pFifoTail = pCic;
    }
}

// Modified by cqb for 031024 : 指定信令链路组搜索空闲通道 , 2003.10.30
int IsupPopFIFO(DWORD dwSearchMode , int nLinkSet)
{
    PISUPCIC_INFO pCic;

    pCic = NULL;        //appended by cqb for 031024 : 指定信令链路组搜索空闲通道 , 2003.10.30

	u_short usFrom,usTo;
	usFrom = nLinkSet;
	usTo   = nLinkSet>>16;
	
    if (pFifoHead == pFifoTail)     // 链头等于链尾
    {
        if (pFifoHead == NULL) return -1; // FIFO 空,没有数据
        else        // 只有一个数据
        {
            if ((0 == dwSearchMode) ||                // 搜索所有信令链路组空闲通道
                    ((1 == dwSearchMode) && (nLinkSet == PcmInfo[pFifoHead->ucLocalPcmNo].nDpcIndex))  || // 搜索指定信令链路组的空闲通道
                    ((2 == dwSearchMode) && (pFifoHead->pCh) && ValidateAppCh(pFifoHead->pCh->nAppCh)) ||  // 搜索有语音通道绑定的电路//modified by jyp for sc-1192, 返回-1,2008-8-4
                    ((3 == dwSearchMode) && (nLinkSet == PcmInfo[pFifoHead->ucLocalPcmNo].nDpcIndex) && pFifoHead->pCh && ValidateAppCh(pFifoHead->pCh->nAppCh)) // 搜索指定信令链路组的空闲通道    //modified by jyp for sc-1192, 返回-1,2008-8-4
                    || ((4 == dwSearchMode) && (nLinkSet == pFifoHead->ucLocalPcmNo) && pFifoHead->pCh && ValidateAppCh(pFifoHead->pCh->nAppCh)) // 搜索指定链路的空闲通道    //added by jyp for sc-1472,2008-8-15
					|| ((5 == dwSearchMode) && (pFifoHead->pCh->nAppCh >=usFrom) && (pFifoHead->pCh->nAppCh <=usTo)&& pFifoHead->pCh && ValidateAppCh(pFifoHead->pCh->nAppCh)) // 搜索指定通道范围的空闲通道    //added by ym for OS-5969,2015/1/7

               )
            {
                pCic = pFifoHead;
                pFifoHead = pFifoTail = NULL;
                pCic->wNext = pCic->wLast = 0xffff;
            }
            else return -1;
        }
    }
    else
    {
        if (0 == dwSearchMode)      // 搜索所有信令链路组空闲电路
        {
            pCic = pFifoHead;
            pFifoHead = IsupCfg.pCicInfo + pCic->wNext; // make pFifoHead points to the next unit
            pFifoHead->wLast = 0xffff;
            pCic->wNext = pCic->wLast = 0xffff;
            return pCic->wIndex;
        }
        else if (1 == dwSearchMode)     // 搜索指定信令链路组的空闲电路
        {
            pCic = pFifoHead;

            do
            {
                if (nLinkSet == PcmInfo[pCic->ucLocalPcmNo].nDpcIndex)
                    break;

                if (0xffff == pCic->wNext)
                    return -1;
            }
            while (pCic = IsupCfg.pCicInfo + pCic->wNext);
        }
        else if (2 == dwSearchMode)     // 搜索空闲通道
        {
            pCic = pFifoHead;

            do
            {
                if (pCic->pCh && ValidateAppCh(pCic->pCh->nAppCh))//modified by jyp for sc-1192, 返回-1,2008-8-4
                    break;

                if (0xffff == pCic->wNext)
                    return -1;
            }
            while (pCic = IsupCfg.pCicInfo + pCic->wNext);
        }
        else if (3 == dwSearchMode)     // 搜索指定信令链路组的空闲通道
        {
            pCic = pFifoHead;

            do
            {
                if (nLinkSet == PcmInfo[pCic->ucLocalPcmNo].nDpcIndex && pCic->pCh && ValidateAppCh(pCic->pCh->nAppCh))//modified by jyp for sc-1192, 返回-1,2008-8-4
                    break;

                if (0xffff == pCic->wNext)
                    return -1;
            }
            while (pCic = IsupCfg.pCicInfo + pCic->wNext);
        }

        //+++++START+++++ added by jyp for sc-1472 对指定pcm搜索空闲通道,2008-8-15
        else if (4 == dwSearchMode)
        {
            pCic = pFifoHead;

            do
            {
                if (nLinkSet == pCic->ucLocalPcmNo && pCic->pCh && ValidateAppCh(pCic->pCh->nAppCh))
                    break;

                if (0xFFFF == pCic->wNext)
                    return -1;
            }
            while (pCic = IsupCfg.pCicInfo + pCic->wNext);
        }//+++++ END +++++ added by jyp for sc-1472 对指定pcm搜索空闲通道,2008-8-15
		//+++START+++added by ym for OS-5969 增加PCM中继 2015/1/7
        else if (5 == dwSearchMode)
        {
            pCic = pFifoHead;
            do
            {
                if ((pCic->pCh->nAppCh >=usFrom) && (pCic->pCh->nAppCh <=usTo) && pCic->pCh && ValidateAppCh(pCic->pCh->nAppCh))
                    break;

                if (0xFFFF == pCic->wNext)
                    return -1;
            }
            while (pCic = IsupCfg.pCicInfo + pCic->wNext);
        }	//+++END+++added by ym for OS-5969 增加PCM中继 2015/1/7
        else return -1;

//         if (pCic == pFifoHead)
//         {
//             WORD wNext = pFifoHead->wNext;
//             pFifoHead->wNext = 0xffff;
//             pFifoHead = IsupCfg.pCicInfo + wNext;
//             pFifoHead->wLast = 0xffff;
//         }
//         else if (pCic == pFifoTail)
//         {
//             WORD wLast = pFifoTail->wLast;
//             pFifoTail->wLast = 0xffff;
//             pFifoTail = IsupCfg.pCicInfo + wLast;
//             pFifoTail->wNext = 0xffff;
//         }
//         else
//         {
//             PISUPCIC_INFO pCic1 = NULL , pCic2 = NULL;
//             pCic1 = IsupCfg.pCicInfo + pCic->wLast;
//             pCic2 = IsupCfg.pCicInfo + pCic->wNext;
//             pCic1->wNext = pCic2->wIndex;
//             pCic2->wLast = pCic1->wIndex;
//         }
// 
//         pCic->wNext = pCic->wLast = 0xffff;
		IsupRmvFIFO(pCic);
    }

    return pCic->wIndex;
}

void IsupRmvFIFO(PISUPCIC_INFO pCic)
{
    PISUPCIC_INFO pLast, pNext;

    if (pCic->wLast != 0xffff)
    {
        pLast = IsupCfg.pCicInfo + pCic->wLast;

        if (pCic->wNext != 0xffff)
        {
            pNext = IsupCfg.pCicInfo + pCic->wNext;
            pLast->wNext = pNext->wIndex;
            pNext->wLast = pLast->wIndex;
            pCic->wLast = pCic->wNext = 0xffff;
        }
        else  // pCic is at the tail of the link-table
        {
            pLast->wNext = 0xffff;
            pFifoTail = pLast;
            pCic->wLast = 0xffff;
        }
    }
    else // pCic is at the head of the link-table
    {
        if (pCic->wNext != 0xffff) // there are more than 1 unit in the FIFO
        {
            pNext = IsupCfg.pCicInfo + pCic->wNext;
            pNext->wLast = 0xffff;
            pFifoHead = pNext;
            pCic->wNext = 0xffff;
        }
        else  // pCic is at the tail of the link-table
        {
            if (pCic == pFifoHead) pFifoHead = pFifoTail = NULL;
        }
    }
}


void IsupAddToIdleCicQueue(PISUPCIC_INFO pCic)
{
    switch (pCic->ucIsUnderMyCtrl)
    {
    case CIC_CONTROL_Y:    // under-control-circuit, use FIFO
        IsupPushFIFO(pCic);
        return;

    case CIC_CONTROL_N:    // non-under-control-circuit, use LIFO
        IsupPushLIFO(pCic);
        return;

    case CIC_CONTROL_UNKNOWN:  //PushLIFO(p);
        return;

    default:  //error occured
        break;
    }
}

void IsupRmvFromIdleCicQueue(PISUPCIC_INFO pCic)
{
    switch (pCic->ucIsUnderMyCtrl)
    {
    case CIC_CONTROL_Y:    // under-control-circuit, use FIFO
        IsupRmvFIFO(pCic);
        return;

    case CIC_CONTROL_N:    // non-under-control-circuit, use LIFO
        IsupRmvLIFO(pCic);
        return;

    case CIC_CONTROL_UNKNOWN:  // PushLIFO(p);
        return;

    default:  //error occured
        break;
    }
}

BOOL CloseIsupApi()
{
    bOpenIsupApi = FALSE;
    return TRUE;
}

BOOL OpenIsupApi()
{
    bOpenIsupApi = TRUE;
    return TRUE;
}


int IsupBlockRemoteCic(PISUPCIC_INFO pCic)
{
    UCHAR ucLocalPcmNo = pCic->ucLocalPcmNo;

    if (!ValidateMtp3Usable(ucLocalPcmNo)) return -1;     // appended by cxg for multi-DPC,2002.04.02
	//printf("in %s at line %d\n",__func__,__LINE__);
    EnterCriticalSection(&csSs7APILock);

    ISUP_BLS(E_ISUP_BLOCK, pCic, F_ISUP_APP);

    LeaveCriticalSection(&csSs7APILock);

    //+++start+++ added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27
    pCic->dwBlockRemoteCicStatus = BLOCKREMOTE_WaitBlockAck;

    if (NO_EVENT != nEventWorkMode)
    {
        EventFilter(E_CHG_RemoteChBlock, pCic->pCh->nAppCh, pCic->dwBlockRemoteCicStatus);
    }

    //+++ end +++ added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27

    return 0 ;
}

int IsupUnblockRemoteCic(PISUPCIC_INFO pCic)
{
    UCHAR ucLocalPcmNo = pCic->ucLocalPcmNo;

    if (!ValidateMtp3Usable(ucLocalPcmNo)) return -1;     // appended by cxg for multi-DPC,2002.04.02

    EnterCriticalSection(&csSs7APILock);

    ISUP_BLS(E_ISUP_UNBLOCK, pCic, F_ISUP_APP);

    LeaveCriticalSection(&csSs7APILock);

    //+++start+++ added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27
    pCic->dwBlockRemoteCicStatus = BLOCKREMOTE_WaitUnblockAck;

    if (NO_EVENT != nEventWorkMode)
    {
        EventFilter(E_CHG_RemoteChBlock, pCic->pCh->nAppCh, pCic->dwBlockRemoteCicStatus);
    }

    //+++ end +++ added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27

    return 0 ;
}


void IsupCallPendingProc(PCH_INFO pCh)
{
    PCALL_OP pCall = pCh->pCallOp;

    switch (pCall->nPendingReason)
    {
    case PEND_SsxUnusable:    // 数字中继通道：信令不可用
    case PEND_CircuitReset:    // 数字中继通道：电路复原
    case PEND_PcmSyncLos:    // 数字中继通道：基本祯同步丢失时间超过100ms
    case PEND_CalleeHangupOnTalking: // 自动呼出：通话建立后被叫先挂机
    case PEND_RemoteHangupOnTalking: // 自动呼入：通话时主叫先挂机
    case ISUP_HardCircuitBlock:
    case ISUP_RemoteSuspend:
        StopRecAndPlayOnRemoteHangup(pCh); //added by xxb for 恒生,01.09,2002
        break;
    }
}

int IsupBlockRemotePCM(UCHAR ucLocalPcmNo, DWORD dwBlockMode)
{
    if (!ValidateMtp3Usable(ucLocalPcmNo)) return -1;     // appended by cxg for multi-DPC,2002.04.02

    EnterCriticalSection(&csSs7APILock);

    int nResult = 0;

    PISUP_PCM p = IsupCfg.pIsupPcm + IsupCfg.wLocalPcmNoToPcmIdx[ucLocalPcmNo];

    switch (dwBlockMode)
    {
    case 0:
        ISUP_MGBS(E_ISUP_BLOCK, p, NULL, 0, F_ISUP_APP);

        //+++start+++ S_ISUP_WAIT_CGBA added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27
        p->bRetryGB1 = TRUE;
        p->bRetryGB2 = TRUE;
        IsupSetRemotePCMBlockStatus(p, 0, BLOCKREMOTE_WaitBlockAck);
        //+++ end +++ S_ISUP_WAIT_CGBA added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27
        break;
    case 1:
        ISUP_HGBS(E_ISUP_BLOCK, p, NULL, 0, F_ISUP_APP);

        //+++start+++ S_ISUP_WAIT_CGBA added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27
        p->bRetryGB1 = TRUE;
        p->bRetryGB2 = TRUE;
        IsupSetRemotePCMBlockStatus(p, 1, BLOCKREMOTE_WaitBlockAck);
        //+++ end +++ S_ISUP_WAIT_CGBA added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27
        break;
    default: nResult = -1;
    }

    LeaveCriticalSection(&csSs7APILock);

    return nResult;

}

int IsupUnblockRemotePCM(UCHAR ucLocalPcmNo, DWORD dwBlockMode)
{
    if (!ValidateMtp3Usable(ucLocalPcmNo)) return -1;     // appended by cxg for multi-DPC,2002.04.02

    EnterCriticalSection(&csSs7APILock);

    int nResult = 0;

    PISUP_PCM p = IsupCfg.pIsupPcm + IsupCfg.wLocalPcmNoToPcmIdx[ucLocalPcmNo];

    switch (dwBlockMode)
    {
    case 0:
        ISUP_MGBS(E_ISUP_UNBLOCK, p, NULL, 0, F_ISUP_APP);
        //+++start+++ S_ISUP_WAIT_CGBA added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27
        p->bRetryGB1 = TRUE;
        p->bRetryGB2 = TRUE;
        IsupSetRemotePCMBlockStatus(p, 0, BLOCKREMOTE_WaitUnblockAck);
        //+++ end +++ S_ISUP_WAIT_CGBA added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27
        break;
    case 1:
        ISUP_HGBS(E_ISUP_UNBLOCK, p, NULL, 0, F_ISUP_APP);
        //+++start+++ S_ISUP_WAIT_CGBA added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27
        p->bRetryGB1 = TRUE;
        p->bRetryGB2 = TRUE;
        IsupSetRemotePCMBlockStatus(p, 1, BLOCKREMOTE_WaitUnblockAck);
        //+++ end +++ S_ISUP_WAIT_CGBA added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27
        break;
    default: nResult = -1;
    }

    LeaveCriticalSection(&csSs7APILock);

    return nResult;
}


int IsupGetRemoteChBlockStatus(PISUPCIC_INFO pCic)
{
    //modified by yjl for SC-1449,2008.9.2
    /*
    int nResult = 0;
    if(pCic->wBLSStep == S_ISUP_LOCALBLOCK) nResult |= 0x01;
    if(pCic->wHLBStep == S_ISUP_LOCALBLOCK) nResult |= 0x02;
    */

    //+++start+++ added by yjl for SC-1449,2008.9.2
    int nResult = 0;

    if (pCic->wBLSStep == S_ISUP_LOCALBLOCK || pCic->wHLBStep == S_ISUP_LOCALBLOCK) nResult |= 0x01;
    else if (pCic->wBLSStep == S_ISUP_WAIT_BLA || pCic->wHLBStep == S_ISUP_WAIT_BLA) nResult |= 0x02;
    else  if (pCic->wBLSStep == S_ISUP_WAIT_UBA || pCic->wHLBStep == S_ISUP_WAIT_UBA) nResult |= 0x03;
    else nResult |= 0;

    //+++ end +++ added by yjl for SC-1449,2008.9.2

    return nResult;
}

int IsupGetLocalChBlockStatus(PISUPCIC_INFO pCic)
{
	int nResult = 0;

    if (pCic->wBLRStep == S_ISUP_REMOTEBLOCK || pCic->wHRBStep == S_ISUP_REMOTEBLOCK) nResult |= 0x01;
    else nResult |= 0;

	return nResult;
}

//+++start+++ added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.16
int IsupGetRemotePCMBlockStatus(UCHAR ucLocalPcmNo, DWORD dwBlockMode)
{
    if (!ValidateMtp3Usable(ucLocalPcmNo)) return -1;

    PISUP_PCM p = IsupCfg.pIsupPcm + IsupCfg.wLocalPcmNoToPcmIdx[ucLocalPcmNo];

    switch (dwBlockMode)
    {
    case 0: return p->dwBlockRemoteWithMGBStatus;
    case 1: return p->dwBlockRemoteWithHGBStatus;
    }

    return 0;
}

void IsupSetRemotePCMBlockStatus(PISUP_PCM p, WORD wBlockMode, WORD wRemotePCMBlockStatus)
{
    DWORD dw;

    switch (wBlockMode)
    {
    case 0: p->dwBlockRemoteWithMGBStatus = wRemotePCMBlockStatus;break;
    case 1: p->dwBlockRemoteWithHGBStatus = wRemotePCMBlockStatus;break;
    default: return;
    }

    if (NO_EVENT != nEventWorkMode)
    {
        dw = wBlockMode;
        dw <<= 16;
        dw |= wRemotePCMBlockStatus;
        EventFilter(E_CHG_RemotePCMBlock, p->ucLocalPcmNo, dw);
    }
}

//+++ end +++ added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.16

//---Start--- added by cxq for ISUP用户部分参数设置,05.06.06
int GetIsupUPPara(PCH_INFO pCh, WORD wEventType, LPWORD pwLength, PUCHAR pucContent)
{
    int    nRet = -2;
    PISUPCIC_INFO p = IsupCfg.pCicInfo + pCh->wCicIndex;

    switch (wEventType)
    {
    case C_ISUP_IAM:

        if (pwLength != NULL && pucContent != NULL)
        {
            *pwLength = p->wIAMLength;
            memcpy(pucContent, p->ucIAMContent, p->wIAMLength);

            nRet = 1;
        }

        break;

    case C_ISUP_ACM:

        if (pwLength != NULL && pucContent != NULL)
        {
            *pwLength = p->wACMLength;
            memcpy(pucContent, p->ucACMContent, p->wACMLength);

            nRet = 1;
        }

        break;

    case C_ISUP_ANM:
        break;
    case C_ISUP_REL:
        //+++START+++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12

        if (pwLength != NULL && pucContent != NULL)
        {
            *pwLength = p->wRELLength;
            memcpy(pucContent, p->ucRELContent, p->wRELLength);

            nRet = 1;
        }

        //+++ END +++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
        break;

    default:
        break;
    }

    return nRet;
}

int SetIsupUPPara(PCH_INFO pCh, WORD wEventType, LPWORD pwLength, PUCHAR pucContent)
{
    int    nRet = -2;
    PISUPCIC_INFO p = IsupCfg.pCicInfo + pCh->wCicIndex;

    switch (wEventType)
    {
    case C_ISUP_IAM:

        if (VerifyIAM(pwLength, pucContent))
        {
            p->bIAM = TRUE;
            p->wIAMLength = *pwLength;
            memcpy(p->ucIAMContent, pucContent, *pwLength);
            nRet = 1;
        }
        else
        {
            nRet = -3;
        }

        break;

    case C_ISUP_ACM:

        if (VerifyACM(pwLength, pucContent))
        {
            p->bACM = TRUE;
            p->wACMLength = *pwLength;
            memcpy(p->ucACMContent, pucContent, *pwLength);
            nRet = 1;
        }
        else
        {
            nRet = -3;
        }

        break;

    default:
        break;
    }

    return nRet;
}

BOOL VerifyIAM(LPWORD pwLength, PUCHAR pucContent)
{
    int    nLen, nLen1;
    WORD   wLength = *pwLength;
    WORD   wCurLength = 0;
    ISUP_MSU  Isup_Msu;
    PUCHAR   pU = (PUCHAR) & Isup_Msu;

    memcpy(pU, pucContent, wLength);

    if (wLength < 20)
        return FALSE;

    //取得被叫号码
    pU += 16;

    nLen = (int) * pU;//被叫号码位置

    pU += nLen;

    nLen1 = (int) * pU;//被叫号码参数长度

    pU++;

    wCurLength = wCurLength + 16 + nLen + 1;

    if (nLen1 < 3)
        return FALSE;

    pU += nLen1;

    wCurLength += nLen1;

    while ((*pU) != 0x00)
    {
        nLen1 = *(pU + 1);//参数长度
        pU += nLen1 + 2;
        wCurLength += nLen1 + 2;
    }

    wCurLength++;

    if (wCurLength != wLength)
        return FALSE;

    return TRUE;
}

BOOL VerifyACM(LPWORD pwLength, PUCHAR pucContent)
{
    int    nLen;
    WORD   wLength = *pwLength;
    WORD   wCurLength = 0;
    ISUP_MSU  Isup_Msu;
    PUCHAR   pU = (PUCHAR) & Isup_Msu;

    memcpy(pU, pucContent, wLength);

    if (wLength < 13)
        return FALSE;

    pU += 13;

    wCurLength = wCurLength + 13;

    //+++begin+++ modified by xxb, for 060512-bug-昆明因美森-Isup手动回带有任选参数acm交换机收不到消息,2006.06.13
    wCurLength++;

    if ((*pU) != 0x00)
    {
        if ((*pU) == 0x01)
        {
            pU++;

            while ((*pU) != 0x00)
            {
                nLen = *(pU + 1);//参数长度
                pU += nLen + 2;
                wCurLength += nLen + 2;
            }

            wCurLength++;
        }
        else return FALSE;
    }//+++end+++ modified by xxb, for 060512-bug-昆明因美森-Isup手动回带有任选参数acm交换机收不到消息,2006.06.13

    if (wCurLength != wLength)
        return FALSE;

    return TRUE;
}

int SendIsupMsg(PCH_INFO pCh, WORD wEventType)
{
    int    nRet = -2;
    PISUPCIC_INFO p = IsupCfg.pCicInfo + pCh->wCicIndex;
    PCALL_OP  pCall = &p->CallOp;

    switch (wEventType)
    {
    case C_ISUP_ACM:

        if (pCall->wCallStep == S_CALL_PENDING)
        {
            if (ISUP_Send_ACM(p))
            {
                IsupToNextStep(p, S_CALL_RINGING);
                nRet = 1;
            }
            else
            {//发送失败
                nRet = -3;
            }
        }
        else
        {
            nRet = -3;
        }

        break;

    default:
        break;
    }

    return nRet;
}

BOOL CpyEventData(PISUPCIC_INFO p, WORD wEvent, PVOID pvData, WORD wMsuLen)
{
    BOOL bRet = TRUE;
    PUCHAR  pU = (PUCHAR)pvData;

    switch (wEvent)
    {
    case C_ISUP_IAM:
        p->wIAMLength = wMsuLen;
        memcpy(p->ucIAMContent, pU, wMsuLen);
        break;
    case C_ISUP_ACM:

        if (wMsuLen >= 14)
        {
            p->wACMLength = wMsuLen;
            memcpy(p->ucACMContent, pU, wMsuLen);
        }
        else
        {
            bRet = FALSE;
        }

        break;

    case C_ISUP_ANM:
    case C_ISUP_REL:
        //+++START+++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
        p->wRELLength = wMsuLen;
        memcpy(p->ucRELContent, pU, wMsuLen);
        break;
        //+++ END +++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
    default:
        bRet = FALSE;
        break;
    }

    return bRet;
}

//---End--- added by cxq for ISUP用户部分参数设置,05.06.06

//++Start++added by cxq for 用户业务信息,2005.6.29
void IsupSetSubscriberSI(PISUPCIC_INFO p, LPSTR pszSubscriberSI)
{
    int nLen;

    nLen = strlen(IsupCfg.szSubscriberSI);

    if (nLen <= 0)
    {
        return;
    }

    p->CallOp.nSubscriberSILen = nLen;

    strcpy(p->CallOp.szSubscriberSI, IsupCfg.szSubscriberSI);
}

//++ End ++added by cxq for 用户业务信息,2005.6.29

//+++begin+++ added by xxb, for 051116-new-北京亚库-实现从IAM消息里取转呼的原因值,2005.12.02
enum REDIRECTION_REASON
{
    RI_UNKNOW_UNAVAILABLE = 0x00,  //不知/不可获得
    RI_USER_BUSY   = 0x01,  //用户忙
    RI_NO_REPLY    = 0x02,  //无应答
    RI_UNCONDITIONAL  = 0x03,  //无条件
    RI_DEFLECTION_ALERTING = 0x04,  //通知时偏转
    RI_DEFLECTION_RESPONSE = 0x05,  //偏转立即响应
    RI_UNREACHABLE   = 0x06,  //移动用户不可达到
};

int IsupGetRedirectionInfReason(PISUPCIC_INFO p)
{
    UCHAR *pU, uOptionalPara, u;
    int nLen;

    if (!p->wIAMLength) return RI_UNKNOW_UNAVAILABLE;

    pU = p->ucIAMContent;

    pU += 17;

    if (*pU == 0)
    {
        return RI_UNKNOW_UNAVAILABLE;
    }

    pU += *pU;

    while (*pU && pU < p->ucIAMContent + p->wIAMLength)
    {
        uOptionalPara = *pU++;
        nLen = *pU++;

        if (uOptionalPara == C_ISUP_PARAM_RI && nLen == 2)
        {
            u = pU[1];
            return u >> 4;
        }

        pU += nLen;
    }

    return RI_UNKNOW_UNAVAILABLE;
}//+++end+++ added by xxb, for 051116-new-北京亚库-实现从IAM消息里取转呼的原因值,2005.12.02


//Start Add by pgy for  SC-5348 客户需要获取除可选字段以外的字段,需要程序增加一些非标准标志
#define MSU_DPC 0xE0
#define MSU_OPC 0xE1
#define MSU_SLS 0xE2
#define MSU_CIC 0xE3
#define IAM_NCI 0xE4
#define IAM_FCI 0xE5
#define IAM_CPC 0xE6
#define IAM_TMR 0xE7
#define IAM_AT_CALLSUB 0xE8
#define IAM_AT_CALLEDSUB 0xE9
//End Add by pgy for SC-5348


//+++start+++ added by xxb,for 060405-new-上海欣国-Isup驱动提供UserTouserInfo参数的配置项,2006.08.23
int GetIsupParameter(PCH_INFO pCh, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,
                     PUCHAR pucContent, WORD wNumberOfBytesToWrite, LPWORD lpNumberOfBytesWritten)
{
    PISUPCIC_INFO p = IsupCfg.pCicInfo + pCh->wCicIndex;
    UCHAR *pU, uOptionalPara;
    int nLen;

	UCHAR ucBuffer[256];
	UCHAR *pUSub,uSubPara;
	int nSubLen;

	memset(ucBuffer,0,256);

    switch (ucMsgTypeCode)
    {
    case C_ISUP_IAM:
		//for SC-5348
		switch(ucParamTypeCode)
		{
		case MSU_CIC:	//get cic
			if (!p->wIAMLength) return -1;

			pU = p->ucIAMContent;
			
			memcpy(pucContent,pU+8,2);

			*lpNumberOfBytesWritten=2;
			return 0;
			break;
		case IAM_TMR: //get tmr
			if (!p->wIAMLength) return -1;

			pU = p->ucIAMContent;
			
			memcpy(pucContent,pU+15,1);

			*lpNumberOfBytesWritten=1;

			return 0;
		    break;
		case IAM_AT_CALLSUB:
			if (!p->wIAMLength) return -1;
			
			pU = p->ucIAMContent;
			
			pU += 17;
			
			if (*pU == 0)
			{
				return -1;
			}
			
			pU += *pU;
			
			while (*pU && pU < p->ucIAMContent + p->wIAMLength)
			{
				uOptionalPara = *pU++;
				nLen = *pU++;
				
				if (uOptionalPara == 0x03 && nLen <= 256)	//get Access transport
				{
					memcpy(ucBuffer, pU, nLen);

					//continue to get calling subaddress
					pUSub=ucBuffer;
					nSubLen=nLen;
					while (*pUSub && pUSub < ucBuffer + nSubLen)
					{
						uSubPara=*pUSub++;
						nSubLen=*pUSub++;
						if (uSubPara == 0x6D && nLen <= wNumberOfBytesToWrite) //get calling subaddress
						{
							memcpy(pucContent, pUSub, nSubLen);
							*lpNumberOfBytesWritten = nSubLen;
							return 0;
						}
						pUSub+=nSubLen;
					}
				}
				
				pU += nLen;
			}
			break;
		case IAM_AT_CALLEDSUB:
			if (!p->wIAMLength) return -1;
			
			pU = p->ucIAMContent;
			
			pU += 17;
			
			if (*pU == 0)
			{
				return -1;
			}
			
			pU += *pU;
			
			while (*pU && pU < p->ucIAMContent + p->wIAMLength)
			{
				uOptionalPara = *pU++;
				nLen = *pU++;
				
				if (uOptionalPara == 0x03 && nLen <= 256)	//get Access transport
				{
					memcpy(ucBuffer, pU, nLen);

					//continue to get called subaddress
					pUSub=ucBuffer;
					nSubLen=nLen;
					while (*pUSub && pUSub < ucBuffer + nSubLen)
					{
						uSubPara=*pUSub++;
						nSubLen=*pUSub++;
						if (uSubPara == 0x71 && nLen <= wNumberOfBytesToWrite) //get called subaddress
						{
							memcpy(pucContent, pUSub, nSubLen);
							*lpNumberOfBytesWritten = nSubLen;
							return 0;
						}
						pUSub+=nSubLen;
					}
				}
				
				pU += nLen;
			}
			break;
		default:	//Other Option Params
			if (!p->wIAMLength) return -1;
			
			pU = p->ucIAMContent;
			
			pU += 17;
			
			if (*pU == 0)
			{
				return -1;
			}
			
			pU += *pU;
			
			while (*pU && pU < p->ucIAMContent + p->wIAMLength)
			{
				uOptionalPara = *pU++;
				nLen = *pU++;
				
				if (uOptionalPara == ucParamTypeCode && nLen <= wNumberOfBytesToWrite)
				{
					memcpy(pucContent, pU, nLen);
					*lpNumberOfBytesWritten = nLen;
					return 0;
				}
				
				pU += nLen;
			}
		    break;
		}
        break;

    case C_ISUP_ACM:
        //+++start+++ added by cxq for acm消息字段及内容, 2007.10.19

        if (!p->wACMLength) return -1;

        pU = p->ucACMContent;

        pU += 13;

        if (*pU == 0)
        {
            return -1;
        }

        pU += *pU;

        while (*pU && pU < p->ucACMContent + p->wACMLength)
        {
            uOptionalPara = *pU++;
            nLen = *pU++;

            if (uOptionalPara == ucParamTypeCode && nLen <= wNumberOfBytesToWrite)
            {
                memcpy(pucContent, pU, nLen);
                *lpNumberOfBytesWritten = nLen;
                return 0;
            }

            pU += nLen;
        }

        //+++ end +++ added by cxq for acm消息字段及内容, 2007.10.19
        break;

    case C_ISUP_ANM:
        break;

    case C_ISUP_REL:
        break;

    default:
        break;
    }

    wsprintf(szSsmErrMsg, "operation failed for parameter error!");
	debug_print(LOG_ERR,szSsmErrMsg);
    return -1;
}

int SetIsupParameter(PCH_INFO pCh,
                     UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,
                     WORD wLength, PUCHAR pucContent)
{
    int i, j;
	UCHAR tmp;
    PISUPCIC_INFO p = IsupCfg.pCicInfo + pCh->wCicIndex;
    ISUP_PARAM *pParam, *pParam1;

    switch (ucMsgTypeCode)
    {
    case C_ISUP_IAM:

        for (i = 0; i < p->ucIAMIsupParamTotal_O; i++)
        {
            pParam = &p->IsupIAMParam_O[i];

            if (pParam->ucType == ucParamTypeCode) break;
        }

        if (wLength && pucContent)
        {
            if (i == p->ucIAMIsupParamTotal_O)
            {
                pParam = &p->IsupIAMParam_O[p->ucIAMIsupParamTotal_O++];
            }

            memcpy(pParam->ucContent, pucContent, wLength);
#ifdef MARVELL_LINUX
			if(ucParamTypeCode == 0x13)
			{
				tmp = pParam->ucContent[0];
				pParam->ucContent[0] = pParam->ucContent[1];
				pParam->ucContent[1] = tmp;
			}
#endif

            pParam->ucType = ucParamTypeCode;
            pParam->ucLength = (unsigned char)wLength;
            return 0;
        }
        else if (i < p->ucIAMIsupParamTotal_O) //clear parameter.
        {
            for (j = i + 1; j < p->ucIAMIsupParamTotal_O; j++)
            {
                pParam = &p->IsupIAMParam_O[j-1];
                pParam1 = &p->IsupIAMParam_O[j];
                memcpy(pParam->ucContent, pParam1->ucContent, pParam1->ucLength);
                pParam->ucType = pParam1->ucType;
                pParam->ucLength = pParam1->ucLength;
            }

            p->ucIAMIsupParamTotal_O--;

            return 0;
        }

        break;

    case C_ISUP_ACM:

		//+++start+++ add by fangbo for DS-56310
		for (i = 0; i < p->ucACMIsupParamTotal_O; i++)
        {
            pParam = &p->IsupACMParam_O[i];

            if (pParam->ucType == ucParamTypeCode) break;
        }

		if (wLength && pucContent)
		{
			if (i == p->ucACMIsupParamTotal_O)
			{
				pParam = &p->IsupACMParam_O[p->ucACMIsupParamTotal_O++];
			}

			memcpy(pParam->ucContent, pucContent, wLength);

			pParam->ucType = ucParamTypeCode;
			pParam->ucLength = (unsigned char)wLength;
			
			return 0;
		}
		else if (i < p->ucACMIsupParamTotal_O) //clear parameter.
		{
			for (j = i + 1; j < p->ucACMIsupParamTotal_O; j++)
			{
				pParam = &p->IsupACMParam_O[j-1];
				pParam1 = &p->IsupACMParam_O[j];
				memcpy(pParam->ucContent, pParam1->ucContent, pParam1->ucLength);
				pParam->ucType = pParam1->ucType;
				pParam->ucLength = pParam1->ucLength;
			}

			p->ucACMIsupParamTotal_O--;

			return 0;

		}
		//+++end+++ add by fangbo for DS-56310
		
        break;
        //begin add by lgr for 070516-bug-上海欣国-客户希望SsmSetIsupParameter能对ANM消息配置参数 2007.6.7
    case C_ISUP_ANM:

        for (i = 0; i < p->ucANMIsupParamTotal_O; i++)
        {
            pParam = &p->IsupANMParam_O[i];

            if (pParam->ucType == ucParamTypeCode) break;
        }

        if (wLength && pucContent)
        {
            if (i == p->ucANMIsupParamTotal_O)
            {
                pParam = &p->IsupANMParam_O[p->ucANMIsupParamTotal_O++];
            }

            memcpy(pParam->ucContent, pucContent, wLength);

            pParam->ucType = ucParamTypeCode;
            pParam->ucLength = (unsigned char)wLength;
            return 0;
        }
        else if (i < p->ucANMIsupParamTotal_O) //clear parameter.
        {
            for (j = i + 1; j < p->ucANMIsupParamTotal_O; j++)
            {
                pParam = &p->IsupANMParam_O[j-1];
                pParam1 = &p->IsupANMParam_O[j];
                memcpy(pParam->ucContent, pParam1->ucContent, pParam1->ucLength);
                pParam->ucType = pParam1->ucType;
                pParam->ucLength = pParam1->ucLength;
            }

            p->ucANMIsupParamTotal_O--;

            return 0;
        }

        break;

        //end add by lgr for 070516-bug-上海欣国-客户希望SsmSetIsupParameter能对ANM消息配置参数 2007.6.7
    default:
        break;
    }

    wsprintf(szSsmErrMsg, "operation failed for parameter error!");
	debug_print(LOG_ERR,szSsmErrMsg);
    return -1;
}

//+++end+++ added by xxb,for 060405-new-上海欣国-Isup驱动提供UserTouserInfo参数的配置项,2006.08.23

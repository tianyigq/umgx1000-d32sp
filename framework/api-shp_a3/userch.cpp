//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：UserCh.cpp
//摘    要：坐席模块功能实现
//

//*******************************************************************************
// 修改记录：
// 1.   标记：wangjiang for cPCI 2003.4.23
//  增加对SHD-30/60/120A-CT/CPCI SHT-16B-CT/CPCI卡以及热插拔的支持。
//*******************************************************************************
#include "platform/compat.h"
#if defined(OS_MSWIN)
#include <windows.h>
// #define dprintf(fmt, arg...)
#endif

#define _USERCH_CPP
#include "shssm.h"
#include "hwdll.h"
#include "userchfunc.h"

#define CALLERID_FSK_MDF 1
#define CALLERID_FSK_SDF 0

#define FSK_PHONUM  0 //主叫号码参数
#define FSK_TIME    1 //时间参数
#define FSK_NAME    2 //姓名参数

unsigned char ucFskCRC;
int    nFSKCIDBitLen;
DWORD   dwFSKCIDBits;
DWORD   dwFSKCIDMaxBits;


//+++BEGIN+++ appended by xxb, for 坐席振铃时发送FSK主叫,2003.6.26
extern BOOL StopSendFsk(PCH_INFO pCh);// modified by yy for 改变函数类型为BOOL SC-2612, 2009.04.22
extern int CheckSendFsk(PCH_INFO pCh);
//+++END+++ appended by xxb, for 坐席振铃时发送FSK主叫,2003.6.26

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@ HARDWARE OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
// BOOL HwGetHookFlag(int nBId, int nBCh);
// void HwStartRing(int nBId, int nBCh);
// void HwStopRing(int nBId, int nBCh);
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
BOOL GetHwOpInterProcAddr(int totboard, LPSTR errmsg)
{
    int i, ch, tot;

    for (i = 0; i < totboard; i++)
    {
        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
        {
            if (HwQueryOp(i, ch, HW_QUERY_OpInter)) tot++;
        }

        if (tot)
        {
            HwDll[i].HwGetHookFlag = (LPFHw_B_II) GetProcAddress(HwDll[i].hDll, "HwGetHookFlag");

            if (HwDll[i].HwGetHookFlag == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetHookFlag()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }
		 //start added by fr for EMC at 2011.10.24
		else 
		{
			    for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
				{
					if(HwGetChType(i,ch) == EMC_CH)
					{
						    HwDll[i].HwGetHookFlag = (LPFHw_B_II) GetProcAddress(HwDll[i].hDll, "HwGetHookFlag");

							if (HwDll[i].HwGetHookFlag == NULL)
							{
								wsprintf(errmsg, "Init error: \"HwGetHookFlag()\" not found! DLL=%s!", HwDll[i].szDllFile);
								return FALSE;
							}
							break;
					}
				}
		}
		//end added by fr for EMC at 2011.10.24


        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
        {
            if (HwQueryOp(i, ch, HW_QUERY_OpRing)) tot++;
        }

        if (tot)
        {
            HwDll[i].HwGetUserIsRcvDtmfOnIdle = (LPFHw_I_II)GetProcAddress(HwDll[i].hDll, "HwGetUserIsRcvDtmfOnIdle");

            if (HwDll[i].HwGetUserIsRcvDtmfOnIdle == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetUserIsRcvDtmfOnIdle()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }
    }

    return TRUE;
}

BOOL HwGetHookFlag(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetHookFlag(nBId, nBCh);
}

void HwStartRing(int nBId, int nBCh)
{
    if (!HwSendMsgToSys(DLLCMD_STARTRING,
                        nBId,
                        nBCh,
                        0,
                        NULL,
                        NULL))
    {
#ifdef _DEBUG
        DbgPrint("fatal error @HwStartRing(%d,%d) HwSendMsgToSys invoke error!!", nBId, nBCh);
#endif
    }

    //+++START+++ added by LCL for RingCounter, 2005.09.19
    else
    {
        PCH_INFO pCh = &Board[nBId].pCh[nBCh];
        pCh->bIsRing = TRUE;
        pCh->nRingCounter = 0;
    }

    //+++ END +++ added by LCL for RingCounter, 2005.09.19
}

//+++START+++ Add by pgy SC-3002 for ring period,2009/05/27
void HwSetRingPeroid(int nBId, int nBCh,WORD wHigh,WORD wLow)
{
	WORD wData[2];
	wData[0]=wHigh;
	wData[1]=wLow;
	if (!HwSendMsgToSys(DLLCMD_SetRingPeroid,
							 nBId,
							 nBCh, 
							 sizeof(WORD)*2, 
							 (PUCHAR)&wData,
							 NULL))
	{
#ifdef _DEBUG
		DbgPrint("fatal error HwSetRingPeroid(%d,%d,%d,%d) HwSendMsgToSys invoke error!!",nBId,nBCh,wHigh,wLow);
#endif
	}
	//+++ END +++ added by LCL for RingCounter, 2005.09.19
}
//+++END+++ Add by pgy SC-3002 for ring period,2009/05/27

int HwGetUserIsRcvDtmfOnIdle(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetUserIsRcvDtmfOnIdle(nBId, nBCh);
}

void HwStopRing(int nBId, int nBCh)
{
    if (!HwSendMsgToSys(DLLCMD_STOPRING,
                        nBId,
                        nBCh,
                        0,
                        NULL,
                        NULL))
    {
#ifdef _DEBUG
        DbgPrint("fatal error @HwStopRing(%d,%d) HwSendMsgToSys invoke error!!", nBId, nBCh);
#endif
    }

    //+++START+++ added by LCL for RingCounter, 2005.09.19
    else
    {
        PCH_INFO pCh = &Board[nBId].pCh[nBCh];
        pCh->bIsRing = FALSE;
        pCh->nRingCounter = 0;
    }

    //+++ END +++ added by LCL for RingCounter, 2005.09.19
}


//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@ ROUTINE OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

// +++BEGIN+++ added by xxb,for 事件驱动,2004.05.14
void UserToNextStep(PCH_INFO pCh, int nNewStep)
{
    PCALL_OP p = &pCh->CallOp;
    DWORD dw = p->wCallStep;
    //+++START+++added by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008/07/04

    if (p->wCallStep != nNewStep)
    {
        dw <<= 16;
        p->dwTimeCnt = 0L;
        p->wCallStep = nNewStep;

        dw |= p->wCallStep;

        if (NO_EVENT != nEventWorkMode)
        {
            EventFilter(E_CHG_ChState, pCh->nAppCh, dw);
        }
    }

    //+++END+++added by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008/07/04
    //+++START+++masked by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008/07/04
    /*
    dw<<=16;
    p->dwTimeCnt = 0L;
    p->wCallStep = nNewStep;

    dw |= p->wCallStep;
    if (NO_EVENT != nEventWorkMode) {//added by xxb,for 事件驱动,2004.05.14
     EventFilter(E_CHG_ChState, pCh->nAppCh, dw);
    }
    */
    //+++END+++masked by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008/07/04
}// +++END+++ added by xxb,for 事件驱动,2004.05.14

BOOL ReadUserChCfgInfo(LPSTR lpFile)
{
    LPCTSTR lpSec = "SystemConfig";

    UserChCfg.wMaxLocalFlashTime = (int) GetPrivateProfileInt(lpSec, "MaxLocalFlashTime", 700, lpFile);

    if (UserChCfg.wMaxLocalFlashTime < 32 || UserChCfg.wMaxLocalFlashTime > 2000)
    {
        wErrorCode = C_ERROR_INIT_FAILURE;
        wsprintf(szSsmErrMsg, "Config-file error: MaxLocalFlashTime out of range!");
        return FALSE;
    }

    UserChCfg.wMaxLocalFlashTime /= Cfg.nSysIntTime;

    //UserChCfg.wLocalHookFilterTime = 64/Cfg.nSysIntTime; // Masked by xxb,2002.12.24
    UserChCfg.wLocalHookFilterTime = 16 / Cfg.nSysIntTime; // 两点滤波
    return TRUE;
}

void InitInterOp(int nBId)
{
    PINTER_OP p;
    PCH_INFO pCh;

    for (int ch = 0; ch < Board[nBId].nMaxBoardCh; ch++)
    {
        pCh = &Board[nBId].pCh[ch];
        p = &pCh->InterOp;

        //+++START+++ added by LCL for RingCounter, 2005.09.19
        pCh->bIsRing = FALSE;
        pCh->nRingCounter = 0;
        pCh->nSsmCheckSendRing = -100;
        //+++ END +++ added by LCL for RingCounter, 2005.09.19

        pCh->bEnOpInter = HwQueryOp(nBId, ch, HW_QUERY_OpInter);
        p->bEnOpRing = HwQueryOp(nBId, ch, HW_QUERY_OpRing);

        if (pCh->bEnOpInter)
        {
            p->wFilterOnCnt = 0;
            p->wFilterOffCnt = 0;
            p->bHookPickup = HOOK_HANGUP;
            p->wFilterStep = S_INTERFILTER_DETECT_HIGH;

            p->bIsSendingRing = FALSE; //appended by cxg,2001.09.21

            p->wFlashCount = 0;
            p->wHookCount = 0;
            p->nStep = S_INTER_HANGUP;

            p->wLocalHookOnTime = HwGetUserHookFilterTime(nBId, ch) / Cfg.nSysIntTime; //changed by wangjiang for 增加坐席摘机设置 2003.3.5

            p->n1stRingOffDelay = -1;
        }
    }
}

BOOL SetLocalFlashTime(int nFlashTime)
{
    if (nFlashTime < 32 || nFlashTime > 2000)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Parameter out of range!");
        return FALSE;
    }

    UserChCfg.wMaxLocalFlashTime = (WORD)nFlashTime / Cfg.nSysIntTime;

    return TRUE;
}

//NOTE:
// This function executes every Cfg.nSysIntTime ms
void InterChHandler(PCH_INFO pCh, int nEvent)
{
    BOOL  bHookState;
    PINTER_OP p = &pCh->InterOp;

    bHookState = HwGetHookFlag(pCh->nBId, pCh->nBCh);

    //100 ms Filting of hook flag

    switch (p->wFilterStep)
    {
    case S_INTERFILTER_DETECT_HIGH:

        if (bHookState == HOOK_HANGUP) p->wFilterOnCnt = 0;

        //else if(++p->wFilterOnCnt == UserChCfg.wLocalHookFilterTime) //masked by wangjiang for 增加坐席摘机设置 2003.3.3
        else if (++p->wFilterOnCnt == p->wLocalHookOnTime) //add by wangjiang for 增加坐席摘机设置 2003.3.3
        {
            p->bHookPickup = HOOK_PICKUP;
            p->wFilterOffCnt = 0;
            p->wFilterStep = S_INTERFILTER_DETECT_LOW;
        }

        break;

    case S_INTERFILTER_DETECT_LOW:

        if (bHookState == HOOK_PICKUP) p->wFilterOffCnt = 0;
        else if (++p->wFilterOffCnt == UserChCfg.wLocalHookFilterTime)
        {
            p->bHookPickup = HOOK_HANGUP;
            p->wFilterOnCnt = 0;
            p->wFilterStep = S_INTERFILTER_DETECT_HIGH;
        }

        break;
    }

    switch (p->nStep)
    {
    case S_INTER_HANGUP:

        if (p->bHookPickup == HOOK_PICKUP) //local hook is in pickup state
        {
            p->wFlashCount = 0;
            p->nStep = S_INTER_PICKUP;

            if (NO_EVENT != nEventWorkMode)  //added by xxb,for 事件驱动,2004.05.14
            {
                EventFilter(E_CHG_HookState, pCh->nAppCh, pCh->InterOp.nStep != S_INTER_HANGUP);
            }

            UserChChCallProc(pCh, E_HOOK_PICKUP);
        }

        break;

    case S_INTER_PICKUP:

        if (p->bHookPickup == HOOK_HANGUP) //local hook is in hangup state
        {
            p->wHookCount = 1;
            p->nStep = S_INTER_CHECK_FLASH;
        }

        break;

    case S_INTER_CHECK_FLASH:

        if (p->bHookPickup == HOOK_HANGUP) //local hook is in hangup state
        {
            p->wHookCount++;

            if (p->wHookCount == UserChCfg.wMaxLocalFlashTime)
            {
                p->wFlashCount = 0;
                p->nStep = S_INTER_HANGUP;

                if (NO_EVENT != nEventWorkMode) //added by xxb,for 事件驱动,2004.05.14
                {
                    EventFilter(E_CHG_HookState, pCh->nAppCh, pCh->InterOp.nStep != S_INTER_HANGUP);
                }

                UserChChCallProc(pCh, E_HOOK_HANGUP);
            }
        }
        else //local hook is in pickup state
        {
            p->wFlashCount ++;

            if (NO_EVENT != nEventWorkMode)  //added by xxb,for 事件驱动,2004.05.14
            {
                EventFilter(E_CHG_FlashCount, pCh->nAppCh, p->wFlashCount);
            }

            p->nStep = S_INTER_PICKUP;
        }

        break;

    default:
        p->wHookCount = 0;
        p->wFlashCount = 0;
        p->nStep = S_INTER_HANGUP;

        if (NO_EVENT != nEventWorkMode)  //added by xxb,for 事件驱动,2004.05.14
        {
            EventFilter(E_CHG_HookState, pCh->nAppCh, pCh->InterOp.nStep != S_INTER_HANGUP);
        }

        break;
    }
}



BOOL ChkInterOp(PCH_INFO pCh)
{
    if (!pCh->bEnOpInter)
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported on specified channel!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(pCh->nAppCh);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    }

    return pCh->bEnOpInter;
}

BOOL ChkInterRingOp(PCH_INFO pCh)
{
    if (!pCh->InterOp.bEnOpRing)
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported on specified channel!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(pCh->nAppCh);//add param "ch" //added by xxh for write api to log, 2006.12.19

#endif
    }

    return pCh->InterOp.bEnOpRing;
}

/*// masked by cxg for 坐席振铃.深圳海力邦, 2002.04.26
void InterStartRing(PCH_INFO pCh)
{
 if(pCh->InterOp.nStep == S_INTER_HANGUP)
 {
  HwStartRing(pCh->nBId, pCh->nBCh);
  pCh->InterOp.bIsSendingRing = TRUE;
 }
}

void InterStopRing(PCH_INFO pCh)
{
 HwStopRing(pCh->nBId, pCh->nBCh);
 pCh->InterOp.bIsSendingRing = FALSE; //appended by cxg,2001.09.21
}

*/

//+++start+++ added by xxh for send cid to user, 2004.8.20

unsigned char* InsertMarkSignal(unsigned char *p, int nMarkSignalLen)
{
    dwFSKCIDBits  += ((0x07ff >> (11 - nMarkSignalLen)) << nFSKCIDBitLen);
    nFSKCIDBitLen += nMarkSignalLen;

    while (nFSKCIDBitLen >= 8)
    {
        *p++ = (unsigned char)(dwFSKCIDBits & 0xff);

        dwFSKCIDBits = dwFSKCIDBits >> 8;
        nFSKCIDBitLen -= 8;
        dwFSKCIDMaxBits += 8;
    }

    return p;
}

unsigned char* InsertData(BYTE btData, unsigned char *p)
{
    ucFskCRC += btData;

    dwFSKCIDBits += ((0x0100 | ((DWORD)btData)) << 1) << nFSKCIDBitLen;  // 前插入0、后插入1
    nFSKCIDBitLen += 10;      // 增加了 10 bits

    while (nFSKCIDBitLen >= 8)
    {
        *p++ = (unsigned char)(dwFSKCIDBits & 0xff);

        dwFSKCIDBits = dwFSKCIDBits >> 8;
        nFSKCIDBitLen -= 8;
        dwFSKCIDMaxBits += 8;
    }

    return p;
}

DWORD GenerateCID(unsigned char *pBuf, BOOL bFskFrmMode, int *pnPara, int *pnParaMode, int nFskSeizureSignalLen, int nFskMarkSignalHeadLen, int nMarkSignalLen, char *pcTxCallerId, char *pcTxFskName)
{
    int i, n, r, nPara;
    SYSTEMTIME time;
    char s[100], sDV[500], sTime[10], *pC;
    unsigned char*p = pBuf;

    // 填写同步信号（信道占用信号）and 标志信号
    n = nFskSeizureSignalLen / 8;
    r = nFskSeizureSignalLen % 8;

    for (i = 0; i < n; i++) *p++ = 0xaa;

    if (r > 0) *p++ = ((0xff >> r) << r) + (0xaa & (0xff >> (8 - r)));  //最后r个同步信号比特+最先8-r个标志信号比特

    n = (nFskMarkSignalHeadLen - (8 - nFskSeizureSignalLen % 8)) / 8;

    for (i = 0; i < n; i++) *p++ = 0xff;

    nFSKCIDBitLen = (nFskMarkSignalHeadLen - (8 - nFskSeizureSignalLen % 8)) % 8;

    dwFSKCIDBits = 0xff >> (8 - nFSKCIDBitLen);

    dwFSKCIDMaxBits = (nFskMarkSignalHeadLen + nFskSeizureSignalLen) - nFSKCIDBitLen;

    ucFskCRC = 0;

    GetLocalTime(&time);

    wsprintf(sTime, "%02d%02d%02d%02d", time.wMonth, time.wDay, time.wHour, time.wMinute);

    if (bFskFrmMode == CALLERID_FSK_SDF) // 单祯模式
    {
        //设置消息类型为单祯模式并插入标志信号
        p = InsertData(0x04, p);
        p = InsertMarkSignal(p, nMarkSignalLen);

        //设置消息长度并插入标志信号
        p = InsertData(*pnParaMode + 8, p);
        p = InsertMarkSignal(p, nMarkSignalLen);

        //设置8字节时间字段
        //wsprintf(sDV, "SDF参数：时间=%s  ",sTime);//masked by zyq for 060901-bug-美国 OptiStaff-SsmGetLastErrMsg返回中文信息, 2006.09.04
        wsprintf(sDV, "SDF Parameter：Time=%s  ", sTime);//added by zyq for 060901-bug-美国 OptiStaff-SsmGetLastErrMsg返回中文信息, 2006.09.04

        for (i = 0; i < 8; i++) p = InsertData((unsigned char)sTime[i], p);

        p = InsertMarkSignal(p, nMarkSignalLen);

        //设置主叫号码字段
        if (*pnParaMode > 0)
        {
            //wsprintf(s,"主叫=%s  ", pcTxCallerId); strcat(sDV,s);//masked by zyq for 060901-bug-美国 OptiStaff-SsmGetLastErrMsg返回中文信息, 2006.09.04
            wsprintf(s, "CallerId=%s  ", pcTxCallerId);//added by zyq for 060901-bug-美国 OptiStaff-SsmGetLastErrMsg返回中文信息, 2006.09.04

            for (i = 0; i < *pnParaMode; i++) p = InsertData(pcTxCallerId[i], p);
        }

        p = InsertMarkSignal(p, nMarkSignalLen);  //插入标志信号
    }
    else        // 多祯模式
    {
        //设置消息类型为多祯并插入标志信号
        p = InsertData(0x80, p);
        p = InsertMarkSignal(p, nMarkSignalLen);

        //计算并消息体长度

        for (n = 0, i = 0; n < 3; n++)
            if (pnParaMode[n] > 0) i += 2 + pnParaMode[n];

        p = InsertData((unsigned char)i, p);

        p = InsertMarkSignal(p, nMarkSignalLen);

        //设置参数信息
        //wsprintf(sDV, "MDF参数：");//masked by zyq for 060901-bug-美国 OptiStaff-SsmGetLastErrMsg返回中文信息, 2006.09.04
        wsprintf(sDV, "MDF Parameter：");//added by zyq for 060901-bug-美国 OptiStaff-SsmGetLastErrMsg返回中文信息, 2006.09.04

        for (n = 0; n < 3; n++)
        {
            if (pnParaMode[n] == 0) continue;

            switch (pnPara[n])
            {
            case FSK_TIME:  nPara = 0x01;       pC = sTime;   break;
            case FSK_NAME:  nPara = (pnParaMode[n]==1)?0x08:0x07; pC = pcTxFskName; break;
            case FSK_PHONUM: nPara = (pnParaMode[n]==1)?0x04:0x02; pC = pcTxCallerId; break;
            }

            p = InsertData(nPara, p);           //参数类型

            p = InsertMarkSignal(p, nMarkSignalLen);
            p = InsertData(pnParaMode[n], p);         //参数长度=pCh->nParaMode
            p = InsertMarkSignal(p, nMarkSignalLen);

            for (i = 0; i < pnParaMode[n]; i++) p = InsertData(pC[i], p); //参数内容

            p = InsertMarkSignal(p, nMarkSignalLen);

            //使用DEBUGVIEW显示发送FSK信息
            //+++START+++ masked by zyq for 060901-bug-美国 OptiStaff-SsmGetLastErrMsg返回中文信息, 2006.09.04
            /*
            if     (pnPara[n] == FSK_TIME)   wsprintf(s,"时间=%s  ",pC);
            else if(pnPara[n] == FSK_PHONUM) wsprintf(s,"主叫=%s  ",pC);
            else                             wsprintf(s,"姓名=%s  ",pC);
            */
            //+++ END +++ masked by zyq for 060901-bug-美国 OptiStaff-SsmGetLastErrMsg返回中文信息, 2006.09.04
            //+++START+++ added by zyq for 060901-bug-美国 OptiStaff-SsmGetLastErrMsg返回中文信息, 2006.09.04
            if (pnPara[n] == FSK_TIME)   wsprintf(s, "Time=%s  ", pC);
            else if (pnPara[n] == FSK_PHONUM) wsprintf(s, "CallerId=%s  ", pC);
            else                             wsprintf(s, "Name=%s  ", pC);

            //+++ END +++ added by zyq for 060901-bug-美国 OptiStaff-SsmGetLastErrMsg返回中文信息, 2006.09.04
            strcat(sDV, s);
        }
    }

    //设置校验和
    ucFskCRC = (~ucFskCRC) + 1;

    wsprintf(s, "CRC=%02x  ", ucFskCRC); //显示发送FSK信息

    strcat(sDV, s);

    p = InsertData(ucFskCRC, p);

    if (nFSKCIDBitLen)
    {
        *p++ = (unsigned char)(dwFSKCIDBits & 0xff);
        dwFSKCIDMaxBits += nFSKCIDBitLen;
    }

    //+++START+++ masked by zyq for 060901-bug-美国 OptiStaff-SsmGetLastErrMsg返回中文信息, 2006.09.04
    /*
    if(nFskSeizureSignalLen > 0)
    {
     wsprintf(s,"同步码长=%d ", nFskSeizureSignalLen);
     strcat(sDV,s);
    }
    if(nFskMarkSignalHeadLen > 0)
    {
     wsprintf(s,"同步结束码长=%d ", nFskMarkSignalHeadLen);
     strcat(sDV,s);
    }
    if(nMarkSignalLen > 0)
    {
     wsprintf(s,"标志位长度=%d",nMarkSignalLen);
     strcat(sDV,s);
    }*/
    //+++ END +++ masked by zyq for 060901-bug-美国 OptiStaff-SsmGetLastErrMsg返回中文信息, 2006.09.04
    //+++START+++ added by zyq for 060901-bug-美国 OptiStaff-SsmGetLastErrMsg返回中文信息, 2006.09.04
#ifdef _DEBUG
    if (nFskSeizureSignalLen > 0)
    {
        wsprintf(s, "the length of synchronized signal=%d ", nFskSeizureSignalLen);//add by zyq for translating to English 2006.9.4
        strcat(sDV, s);
    }

    if (nFskMarkSignalHeadLen > 0)
    {
        wsprintf(s, "the length of finished synchronized signal=%d ", nFskMarkSignalHeadLen);//add by zyq for translating to English 2006.9.4
        strcat(sDV, s);
    }

    if (nMarkSignalLen > 0)
    {
        wsprintf(s, "the length of sign bits=%d", nMarkSignalLen);
        strcat(sDV, s);
    }

    //+++ END +++ added by zyq for 060901-bug-美国 OptiStaff-SsmGetLastErrMsg返回中文信息, 2006.09.04
    OutputDebugString(sDV);
#endif
    return dwFSKCIDMaxBits;
}

BOOL GetCIDFromStrBuf(LPSTR szCIDStr, int nLen, unsigned char *pBitCID, DWORD * pdwBitSize)
{

    struct FSK_CALLERID
    {
        //测试FSK制式CALLERID所需变量
        int  nCIDLen;
        BOOL bFskFrmMode;
        int  nPara[3];
        int  nParaMode[3];
        int  nFskSeizureSignalLen;
        int  nFskMarkSignalHeadLen;
        int  nMarkSignalLen;
        DWORD dwMsgLen;
        DWORD dwParaType;
        char szTxFskName[21];
        char szCID[30];
    }pA;

    pA.nCIDLen = nLen;

    if (pA.nCIDLen <= 0)
    {
        wsprintf(szSsmErrMsg, "No CallerID, Len = %d!", pA.nCIDLen);
        return FALSE;
    }
    else if (pA.nCIDLen > 20)
    {
        pA.nCIDLen = 20;
    }

    memcpy(pA.szCID, szCIDStr, pA.nCIDLen);

    //+++start+++ masked by xxh for FskCid, 2005.8.31
    //pA.nFskSeizureSignalLen  = 100; //300之内自定
    //pA.nFskMarkSignalHeadLen = 100;
    //pA.nMarkSignalLen   = 10;
    //+++end+++  masked by xxh for fskCid, 2005.8.31
    //+++start+++ added by xxh for fskcid, 2005.8.31
    pA.nFskSeizureSignalLen  = 150 % (300 + 1 - 96) + 96;//100; //300之内自定
    pA.nFskMarkSignalHeadLen = 150 % (180 + 1 - 80) + 80;//100;
    pA.nMarkSignalLen   = 150 % 11;//10;
    //+++end+++  added by xxh for fskcid, 2005.8.31

    pA.bFskFrmMode    = CALLERID_FSK_SDF;

    pA.nParaMode[0] = pA.nCIDLen;


    *pdwBitSize = GenerateCID(pBitCID,
                              pA.bFskFrmMode,
                              pA.nPara,
                              pA.nParaMode,
                              pA.nFskSeizureSignalLen,
                              pA.nFskMarkSignalHeadLen,
                              pA.nMarkSignalLen,
                              pA.szCID,
                              pA.szTxFskName);
    return TRUE;
}

//+++end+++ added by xxh for send cid to user, 2004.8.20


//+++BEGIN+++ appended by xxb, for 坐席振铃时发送FSK主叫,2003.6.26
BOOL InterStartRingEx(PCH_INFO pCh, LPSTR pBuf, DWORD dwMaxBit, DWORD dw1stRingOffDelay)
{
    DWORD dw;
    PBOARD_INFO pB = &Board[pCh->nBId];
    PFSK_OP p = &pCh->FskOp;

    if (pCh->InterOp.nStep != S_INTER_HANGUP && pCh->nHwChType != MAGNET_CH)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation disabled when channel pickuped!");
        return FALSE;
    }
    else if (pB->bGenerateRingEx && pB->nMaxGenerateRingUserCh >= 4) // 每块板卡同时最多允许4个坐席通道振铃
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation disabled when more than 4 channel is generating ring!");
        return FALSE;
    }
    else if (pCh->InterOp.bIsSendingRing) // 如果坐席通道已经在振铃，直接返回成功
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation disabled when specified channel=%d is generating ring!", pCh->nAppCh);
        return FALSE;
    }

    p->pFskDataBuf = (LPBYTE) GlobalAlloc(GMEM_FIXED, dwMaxBit / 8L + 1L);

    if (p->pFskDataBuf == NULL)
    {
        wErrorCode = C_ERROR_MEMORY_FAILURE;
        wsprintf(szSsmErrMsg, "Init error: Allocating memory for FSK data failed! ch=%d", pCh->nAppCh);
        return FALSE;
    }

    memcpy(p->pFskDataBuf, pBuf, dwMaxBit / 8L + 1L);

    p->dwFskMaxBit = dwMaxBit;

    dw = dw1stRingOffDelay;

    if (dw > 1500)  dw = 1500;
    else if (dw < 500) dw = 500;

    pCh->InterOp.nAppSetDelay = dw / 8 + 1;

    EnterCriticalSection(&csThreadLock);

    pCh->InterOp.bEnableSendFSK = TRUE;

    HwStartRing(pCh->nBId, pCh->nBCh);

    if (pB->bGenerateRingEx) pB->nMaxGenerateRingUserCh++;

    pCh->InterOp.bIsSendingRing = TRUE;

    LeaveCriticalSection(&csThreadLock);

    return TRUE;
}

//+++END+++ appended by xxb, for 坐席振铃时发送FSK主叫,2003.6.26

// START of appended by cxg for 坐席振铃.深圳海力邦, 2002.04.26
BOOL InterStartRing(PCH_INFO pCh)
{
    PBOARD_INFO pB = &Board[pCh->nBId];

    //if(pCh->InterOp.nStep != S_INTER_HANGUP)       //masked by ouyang for MAGNET MODULE 2003.1.18

    if (pCh->InterOp.nStep != S_INTER_HANGUP && pCh->nHwChType != MAGNET_CH) //added by ouyang for MAGNET MODULE 2003.1.18
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation disabled when channel pickuped!");
        return FALSE;
    }
    else if (pB->bGenerateRingEx && pB->nMaxGenerateRingUserCh >= 4) // 每块板卡同时最多允许4个坐席通道振铃
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation disabled when more than 4 channel is generating ring!");
        return FALSE;
    }
    else if (pCh->InterOp.bIsSendingRing) // 如果坐席通道已经在振铃，直接返回成功
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation disabled when specified channel=%d is generating ring!", pCh->nAppCh);
        return FALSE;
    }

    EnterCriticalSection(&csThreadLock);

    pCh->InterOp.bEnableSendFSK = FALSE;//appended by xxb, for 坐席振铃时发送FSK主叫,2003.6.26
    HwStartRing(pCh->nBId, pCh->nBCh);

    if (pB->bGenerateRingEx) pB->nMaxGenerateRingUserCh++;

    pCh->InterOp.bIsSendingRing = TRUE;

    LeaveCriticalSection(&csThreadLock);

    return TRUE;
}

void InterStopRing(PCH_INFO pCh)
{
    PFSK_OP p; //added by xxb, for FIX SsmStartRingWithFskCID内存泄漏,2004.07.14

    if (!pCh->InterOp.bIsSendingRing) return;

    EnterCriticalSection(&csThreadLock);

    HwStopRing(pCh->nBId, pCh->nBCh);

    PBOARD_INFO pB = &Board[pCh->nBId];

    if (pB->bGenerateRingEx) pB->nMaxGenerateRingUserCh--;

    pCh->InterOp.bIsSendingRing = FALSE;

    LeaveCriticalSection(&csThreadLock);

    //+++BEGIN+++ appended by xxb, for 坐席振铃时发送FSK主叫,2003.6.26
    pCh->InterOp.n1stRingOffDelay = -1;

    if (pCh->InterOp.bEnableSendFSK)
    {
        p = &pCh->FskOp;

		EnterCriticalSection(&pCh->PlayOp.csPlayOp);	//SC-5592 此段代码需要保护
        if (CheckSendFsk(pCh) == 1) StopSendFsk(pCh);		
        if (p->pFskDataBuf != NULL)
        {
            p->pFskDataBuf = (LPBYTE) GlobalFree((HGLOBAL)p->pFskDataBuf); //added by xxb, for FIX SsmStartRingWithFskCID内存泄漏,2004.07.14
            p->pFskDataBuf =  NULL;
        }
		LeaveCriticalSection(&pCh->PlayOp.csPlayOp);
    }//+++END+++ appended by xxb, for 坐席振铃时发送FSK主叫,2003.6.26
}

// END of appended by cxg for 坐席振铃.深圳海力邦, 2002.04.26


//RETURN:
// FALSE: the local hook is in hangup state
// TRUE: the local hook is in pickup state
BOOL GetHookState(PCH_INFO pCh)
{
    return (pCh->InterOp.nStep != S_INTER_HANGUP);
}

BOOL GetASDT(PCH_INFO pCh)
{
    PINTER_OP p = &pCh->InterOp;
    return p->bEnAutoSendDialTone;
}

void SetASDT(PCH_INFO pCh, BOOL bEnAutoSendDialTone)
{
    PINTER_OP p = &pCh->InterOp;
    p->bEnAutoSendDialTone = bEnAutoSendDialTone;
}


//void UserChCallProcInit(PCH_INFO pCh) //masked by wangjiang for cPCI 2003.4.23
void UserChCallProcInit(PCH_INFO pCh, BOOL bFirstTime) //add by wangjiang for cPCI 2003.4.23
{
    PCALL_OP p = &pCh->CallOp;
    PINTER_OP pUserCh = &pCh->InterOp;

    if (HwGetUserIsRcvDtmfOnIdle(pCh->nBId, pCh->nBCh))
    {
        EnableRxDtmf(pCh, TRUE);
    }
    else
    {
        EnableRxDtmf(pCh, FALSE);
    }

    ClearRxDtmfBuf(pCh);

    if (bFirstTime) //add by wangjiang for cPCI 2003.4.23
    {    //add by wangjiang for cPCI 2003.4.23
        pUserCh->bEnAutoSendDialTone = HwQueryOp(pCh->nBId, pCh->nBCh, HW_QUERY_ASDT);
        pUserCh->bStopDialToneOnDtmf = HwQueryOp(pCh->nBId, pCh->nBCh, HW_QUERY_STOPDIALTONEONDTMF); //appended by cxg,2001.09.21
    } //add by wangjiang for cPCI 2003.4.23

    //p->wCallStep = S_CALL_STANDBY;
    UserToNextStep(pCh, S_CALL_STANDBY);
}



//NOTE:
//***************************************************************************
//本模块处理下列事件：
// E_HOOK_PICKUP,    // 坐席内线：    摘机
// E_HOOK_HANGUP,    // 坐席内线：    挂机
void UserChChCallProc(PCH_INFO pCh, int nEvent)
{
    PCALL_OP p = &pCh->CallOp;
    PINTER_OP pUserCh = &pCh->InterOp;


    switch (nEvent)
    {

    case E_HOOK_PICKUP:

        if (p->wCallStep == S_CALL_STANDBY)
        {
//            DbgPrint("%d -- %d   -- %d", pUserCh->bEnAutoSendDialTone, pUserCh->bIsSendingRing, pCh->bEnOpTxTone);

            if (pUserCh->bEnAutoSendDialTone && !pUserCh->bIsSendingRing && pCh->bEnOpTxTone)
            {
                StartGenerateTone(pCh, DIAL_TONE, 0L, 0L, FALSE);
            }

            ClearRxDtmfBuf(pCh);

            if (!HwGetUserIsRcvDtmfOnIdle(pCh->nBId, pCh->nBCh))
            {
                EnableRxDtmf(pCh, TRUE);
            }

            //p->dwTimeCnt = 0L;
            //p->wCallStep = S_CALL_PICKUPED;
			pCh->BargeInOp.bIsNoSound=FALSE;
	        pCh->BargeInOp.dwNoSoundCnt=0L;
            UserToNextStep(pCh, S_CALL_PICKUPED);

            HwSetChPickupState(pCh->nBId, pCh->nBCh, TRUE); //instruct the hardware layer that PICKUP is detected

			//Add by pgy for DS-475 user ch get tone detect result
			if (pCh->bEnOpTA)
			{
				ClearToneAnalyzeResult(pCh);
				StartToneAnalyze(pCh, NULL);
				
				pCh->bEnTAHandler = FALSE;	//坐席通道不启动信号音检测器
			}
			//End Add by pgy for DS-475 user ch get tone detect result
        }

        break;

    case E_HOOK_HANGUP:

        if (p->wCallStep == S_CALL_PICKUPED)
        {
            StopRecAndPlayOnRemoteHangup(pCh); //added by xxb for 恒生,01.09,2002

            if (!HwGetUserIsRcvDtmfOnIdle(pCh->nBId, pCh->nBCh))
            {
                EnableRxDtmf(pCh, FALSE);
            }

            CancelWaitDtmf(pCh);

            ClearRxDtmfBuf(pCh);
            TxDtmfHandler(pCh, E_APP_STOPTXDTMF);
            StopGenerateTone(pCh, FALSE);
            //p->dwTimeCnt = 0L;
            //p->wCallStep = S_CALL_STANDBY;
			pCh->BargeInOp.bIsNoSound=FALSE;
	        pCh->BargeInOp.dwNoSoundCnt=0L;
            UserToNextStep(pCh, S_CALL_STANDBY);

            HwSetChPickupState(pCh->nBId, pCh->nBCh, FALSE); //instruct the hardware layer that HANGUP is detected

			//Add by pgy for DS-475 user ch get tone detect result
            if (pCh->bEnOpTA)
			{
				ClearToneAnalyzeResult(pCh);
				CloseToneAnalyze(pCh, NULL);
			}
			//End Add by pgy for DS-475 user ch get tone detect result
        }

        break;

        //+++START+++ added by LCL for RingCounter, 2005.09.19
    case E_SYS_RING_OK:
    {
        pCh->nRingCounter++;
    }

    break;
    //+++ END +++ added by LCL for RingCounter, 2005.09.19
    }// end of switch(nEvent)
}

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@ API FUNCTION @@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

//RETURN:
// -1:  error occured
// 0:  opeation succeeds
int WINAPI SsmSetLocalFlashTime(int nFlashTime)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetLocalFlashTime(%d): ", nFlashTime);

#endif
    if (!SsmApiIsOpen()) return -1;

    BOOL bResult = SetLocalFlashTime(nFlashTime);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (bResult) DVApiShowOK();
        else        DVApiShowError();
    }

#endif
    return bResult ? 0 : -1;
}

void WINAPI SetFlashTime(int time)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SetFlashTime(%d): ", time);

#endif
    if (!SsmApiIsOpen()) return;

    BOOL bResult = SetLocalFlashTime(time);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (bResult) DVApiShowOK();
        else        DVApiShowError();
    }

#endif
}



int WINAPI SsmSetASTOD(int ch, BOOL bEnAutoStopToneOnDtmf)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetASTOD(%d,%d): ", ch, (int)bEnAutoStopToneOnDtmf);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!ChkInterOp(pCh)) return -1;

    pCh->InterOp.bStopDialToneOnDtmf = bEnAutoStopToneOnDtmf;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

int WINAPI SsmGetASTOD(int ch)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetASTOD(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!ChkInterOp(pCh)) return -1;

    int nResult = (int) pCh->InterOp.bStopDialToneOnDtmf;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetASTOD!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetASTOD = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

//RETURN:
// -1:  error occured
// 0:  opeation succeeds
int WINAPI SsmSetASDT(int ch, BOOL bEnAutoSendDialTone)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetASDT(%d,%d): ", ch, (int)bEnAutoSendDialTone);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!ChkInterOp(pCh)) return -1;

    SetASDT(pCh, bEnAutoSendDialTone);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}


//RETURN:
// -1:  error occured
// 0:  ASDT function is closed
// 1:  ASDT function is opened
int WINAPI SsmGetASDT(int ch)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetASDT(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!ChkInterOp(pCh)) return -1;

    int nResult = (int) GetASDT(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetASDT!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetASDT = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

//RETURN:
// -1:  error occured
// >=0: flash counts
int WINAPI SsmGetFlashCount(int ch)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetFlashCount(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    //+++START+++added by gaoliang for SC-1621客户用模拟卡录音模块，想在录音通道上检测到话机的闪断.2008/09/16
    if (ChkInterOp(pCh))
    {
        int nResult = (int) pCh->InterOp.wFlashCount;
#ifdef SHP_A3_TRACE

		if(Cfg.bApiDbg ) //&& pCh->nSsmGetFlashCount!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
        {
            pCh->nSsmGetFlashCount = nResult;
            DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
        }

#endif
        return nResult;
    }
    else if (QueryOpRec(pCh))
    {
        int nResult = (int) pCh->RecMdlOp.wFlashCount;
#ifdef SHP_A3_TRACE

		if(Cfg.bApiDbg ) //&& pCh->nSsmGetFlashCount!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
        {
            pCh->nSsmGetFlashCount = nResult;
            DVApiShowINT(ch, nResult);
        }

#endif
        return nResult;
    }

    return -1;

    //+++END+++added by gaoliang for SC-1621客户用模拟卡录音模块，想在录音通道上检测到话机的闪断.2008/09/16
    //+++START+++masked by gaoliang for SC-1621客户用模拟卡录音模块，想在录音通道上检测到话机的闪断.2008/09/16
    /*
    if(!ChkInterOp(pCh)) return -1;

    int nResult = (int) pCh->InterOp.wFlashCount;
    #ifdef SHP_A3_TRACE
    if(Cfg.bApiDbg && pCh->nSsmGetFlashCount!=nResult)
    {
     pCh->nSsmGetFlashCount = nResult;
     DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }
    #endif
    return nResult;
    */
    //+++END+++masked by gaoliang for SC-1621客户用模拟卡录音模块，想在录音通道上检测到话机的闪断.2008/09/16
}

DWORD WINAPI GetFlash(DWORD ch)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> GetFlash(%ld): ", ch);

#endif
    if (!SsmApiIsOpen()) return 0L;

    if (!ValidateAppCh(ch)) return 0L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!ChkInterOp(pCh)) return 0L;

    int nResult = pCh->InterOp.wFlashCount;

    if (nResult > 0) pCh->InterOp.wFlashCount = 0;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->n8A8U_GetFlash!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->n8A8U_GetFlash = nResult;
        DVApiShowINT(ch, nResult);
    }

#endif
    return (DWORD)nResult;
}



//RETURN:
// -1:  error occured
// 0:  operation succeeds
int WINAPI SsmClearFlashCount(int ch)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmClearFlashCount(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    //+++START+++added by gaoliang for SC-1621客户用模拟卡录音模块，想在录音通道上检测到话机的闪断.2008/09/16
    if (ChkInterOp(pCh))
    {
        pCh->InterOp.wFlashCount = 0;

#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
        return 0;
    }
    else if (QueryOpRec(pCh))
    {
        pCh->RecMdlOp.wFlashCount = 0;
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
        return 0;
    }
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
     if (Cfg.bApiDbg) DVApiShowINT(ch,-1);
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    return -1;

    //+++END+++added by gaoliang for SC-1621客户用模拟卡录音模块，想在录音通道上检测到话机的闪断.2008/09/16
    //+++START+++masked by gaoliang for SC-1621客户用模拟卡录音模块，想在录音通道上检测到话机的闪断.2008/09/16
    /*
    if(!ChkInterOp(pCh)) return -1;

    pCh->InterOp.wFlashCount = 0;

    #ifdef SHP_A3_TRACE
    if(Cfg.bApiDbg) DVApiShowOK();
    #endif
    return 0;
    */
    //+++END+++masked by gaoliang for SC-1621客户用模拟卡录音模块，想在录音通道上检测到话机的闪断.2008/09/16
}


//RETURN :
// 0: hungup
// 1: pickup;
DWORD WINAPI DetectInter(DWORD ch)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> DetectInter(%ld): ", ch);

#endif
    if (!SsmApiIsOpen()) return 0L;

    if (!ValidateAppCh(ch)) return 0L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!ChkInterOp(pCh)) return 0L;

    int nResult = GetHookState(pCh) ? 1 : 0;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->n8A8U_DetectInter!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->n8A8U_DetectInter = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return (DWORD)nResult;
}


//RETURN:
// -1: error occured.
// 0: hanguped
// 1: pickuped
int WINAPI SsmGetHookState(int ch)
{
	int nResult;
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetHookState(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

	//added by fr for analog EM at 20110911
	if(pCh->nHwChType == EMC_CH)
		nResult = HwGetHookFlag(pCh->nBId,pCh->nBCh);
    else 
	//added by fr for analog EM at 20110911
	{
		if (!ChkInterOp(pCh)) return -1;
		nResult = GetHookState(pCh) ? 1 : 0;
	}

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetHookState!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetHookState = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}



//RETURN:
// -1:  error occured
// 0:  opeation succeeds
int WINAPI SsmStartRing(int ch)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStartRing(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!ChkInterOp(pCh)) return -1;

    if (!ChkInterRingOp(pCh)) return -1;

    //++START++added by ouyang for Magnet Module 2003.1.18
    if (pCh->nHwChType == MAGNET_CH)
        if (pCh->RingChkOp.bFilterLevel || pCh->RingChkOp.wRingCnt > 0)
        {
            wErrorCode = C_ERROR_OP_UNOPENED;
            wsprintf(szSsmErrMsg, "Channel is Ringing !");
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
			if(Cfg.bApiDbg)DVApiShowError(ch);
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
           return -1;
        }

    //++END++added by ouyang for Magnet Module 2003.1.18

// InterStartRing(pCh);   // masked by cxg for 坐席振铃.深圳海力邦, 2002.04.26
// #ifdef SHP_A3_TRACE
//  if(Cfg.bApiDbg) DVApiShowOK(); // masked by cxg for 坐席振铃.深圳海力邦, 2002.04.26
// #endif
// return 0;      // masked by cxg for 坐席振铃.深圳海力邦, 2002.04.26

    // START of appended by cxg for 坐席振铃.深圳海力邦, 2002.04.26

    BOOL bResult = InterStartRing(pCh);

    //++START++added by ouyang for Magnet Module 2003.1.18
    if (bResult)
    {
        if (pCh->nHwChType == MAGNET_CH)
        {
            EnterCriticalSection(&csThreadLock);
            MagnetChCallProc(pCh, E_HANDLER_SENDRING);
            LeaveCriticalSection(&csThreadLock);
        }
    }

    //++END++added by ouyang for Magnet Module 2003.1.18

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (bResult) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
        else        DVApiShowError(ch);
    }

#endif
    return bResult ? 0 : -1;

    // END of appended by cxg for 坐席振铃.深圳海力邦, 2002.04.26
}

//RETURN:
//	-1:		error occured
//	0:		opeation succeeds
int WINAPI SsmSetRingPeriod(int ch,WORD wHigh,WORD wLow)
{
#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmSetRingPeriod(%d,%d,%d): ",ch,wHigh,wLow);
#endif
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateAppCh(ch)) return -1;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

	if(!ChkInterOp(pCh)) return -1;
	if(!ChkInterRingOp(pCh)) return -1;

	if (wHigh < 16 || wLow < 16)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg,"High or low param of ring period to low,must > 16 ms");
		return -1;
	}

	HwSetRingPeroid(pCh->nBId, pCh->nBCh,wHigh/8,wLow/8);

#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg)
	{
		DVApiShowOK(ch);
	}
#endif
	return 0;
	// END of appended by cxg for 坐席振铃.深圳海力邦, 2002.04.26 
}

//+++BEGIN+++ appended by xxb, for 坐席振铃时发送FSK主叫,2003.6.26
//RETURN:
// -1:  error occured
// 0:  opeation succeeds
int WINAPI SsmStartRingWithFskCID(int ch, LPSTR pBuf, DWORD dwMaxBit, DWORD dw1stRingOffDelay)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStartRingWithFskCID(%d, %08x, %u, %u): ", ch, pBuf, dwMaxBit, dw1stRingOffDelay);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!ChkInterOp(pCh)) return -1;

    if (!ChkInterRingOp(pCh)) return -1;

    //++START++added by ouyang for Magnet Module 2003.1.18
    if (pCh->nHwChType == MAGNET_CH)
        if (pCh->RingChkOp.bFilterLevel || pCh->RingChkOp.wRingCnt > 0)
        {
            wErrorCode = C_ERROR_OP_UNOPENED;
            wsprintf(szSsmErrMsg, "Channel is Ringing !");
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
			if(Cfg.bApiDbg)DVApiShowError(ch);
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
            return -1;
        }

    //++END++added by ouyang for Magnet Module 2003.1.18

// InterStartRing(pCh);   // masked by cxg for 坐席振铃.深圳海力邦, 2002.04.26
// #ifdef SHP_A3_TRACE
//  if(Cfg.bApiDbg) DVApiShowOK(); // masked by cxg for 坐席振铃.深圳海力邦, 2002.04.26
// #endif
// return 0;      // masked by cxg for 坐席振铃.深圳海力邦, 2002.04.26

    // START of appended by cxg for 坐席振铃.深圳海力邦, 2002.04.26

    BOOL bResult = InterStartRingEx(pCh, pBuf, dwMaxBit, dw1stRingOffDelay);

    //++START++added by ouyang for Magnet Module 2003.1.18
    if (bResult)
    {
        if (pCh->nHwChType == MAGNET_CH)
        {
            EnterCriticalSection(&csThreadLock);
            MagnetChCallProc(pCh, E_HANDLER_SENDRING);
            LeaveCriticalSection(&csThreadLock);
        }
    }

    //++END++added by ouyang for Magnet Module 2003.1.18

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (bResult) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
        else        DVApiShowError(ch);
    }

#endif
    return bResult ? 0 : -1;

    // END of appended by cxg for 坐席振铃.深圳海力邦, 2002.04.26
}//+++END+++ appended by xxb, for 坐席振铃时发送FSK主叫,2003.6.26

//+++start+++ added by xxh for send cid to user, 2004.8.20
//RETURN:
// -1:  error occured
// 0:  opeation succeeds
int WINAPI SsmStartRingWithCIDStr(int ch, LPSTR pBuf, DWORD dwLen, DWORD dw1stRingOffDelay)
{
	int CIDLen;
	char pCIDBuf[30];
			
	memset(pCIDBuf,0,sizeof(pCIDBuf));
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
	{
		if( pBuf == NULL)
		{
				wsprintf(szDbgApi, "<API> SsmStartRingWithCIDStr(%d, 0x%x, %u, %u): ", ch, pBuf, dwLen, dw1stRingOffDelay);
		}
		else
		{
			CIDLen = strlen(pBuf);
			if(CIDLen>20)
			{
				CIDLen=20;
				memcpy(pCIDBuf,pBuf,CIDLen);
				wsprintf(szDbgApi, "<API> SsmStartRingWithCIDStr(%d, %s, %u, %u): ", ch, pCIDBuf, dwLen, dw1stRingOffDelay);
			}
			else
			{
				wsprintf(szDbgApi, "<API> SsmStartRingWithCIDStr(%d, %s, %u, %u): ", ch,pBuf,dwLen, dw1stRingOffDelay);
			}
		}
	}

#endif

    if (!SsmApiIsOpen())   return -1;

    if (!ValidateAppCh(ch))  return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!ChkInterOp(pCh))  return -1;

    if (!ChkInterRingOp(pCh)) return -1;

    unsigned char sCID[500]; //FSK Cid Data

    DWORD   dwMaxBitToSend; //FSK Cid len

    if (pCh->nHwChType == MAGNET_CH)
        if (pCh->RingChkOp.bFilterLevel || pCh->RingChkOp.wRingCnt > 0)
        {
            wErrorCode = C_ERROR_OP_UNOPENED;
            wsprintf(szSsmErrMsg, "Channel is Ringing !");
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
			if(Cfg.bApiDbg)DVApiShowError(ch);
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
            return -1;
        }

#ifdef OCT_LINUX
	pCh->pucFskData = (unsigned char *)pBuf;
	pCh->nFskLen = dwLen; 
#endif

    if (!GetCIDFromStrBuf(pBuf, (int)dwLen, sCID, &dwMaxBitToSend))
    {
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg)	//SC-3029
		{
			DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
		}
#endif
        return -1;
    }
#ifdef OCT_LINUX
    BOOL bResult = InterStartRingEx(pCh, pBuf, dwLen, dw1stRingOffDelay);
#else

    BOOL bResult = InterStartRingEx(pCh, (char *)sCID, dwMaxBitToSend, dw1stRingOffDelay);
#endif

    if (bResult)
    {
        if (pCh->nHwChType == MAGNET_CH)
        {
            EnterCriticalSection(&csThreadLock);
            MagnetChCallProc(pCh, E_HANDLER_SENDRING);
            LeaveCriticalSection(&csThreadLock);
        }
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (bResult) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
        else        DVApiShowError(ch);
    }

#endif
    return bResult ? 0 : -1;
}

//+++end+++ added by xxh for send cid to user, 2004.8.20


void WINAPI StartSendRing(int ch)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> StartSendRing(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh(ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!ChkInterOp(pCh)) return;

    if (!ChkInterRingOp(pCh)) return;

    //++START++added by ouyang for Magnet Module 2003.1.18
    if (pCh->nHwChType == MAGNET_CH)
        if (pCh->RingChkOp.bFilterLevel || pCh->RingChkOp.wRingCnt > 0)
        {
            wErrorCode = C_ERROR_OP_UNOPENED;
            wsprintf(szSsmErrMsg, "Channel has Ring Signal!");
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
			if(Cfg.bApiDbg)DVApiShowError(ch);
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
            return ;
        }

    //++END++added by ouyang for Magnet Module 2003.1.18

// InterStartRing(pCh);   // masked by cxg for 坐席振铃.深圳海力邦, 2002.04.26
// #ifdef SHP_A3_TRACE
//  if(Cfg.bApiDbg) DVApiShowOK(); // masked by cxg for 坐席振铃.深圳海力邦, 2002.04.26
// #endif

    // START of appended by cxg for 坐席振铃.深圳海力邦, 2002.04.26
    BOOL bResult = InterStartRing(pCh);

    //++START++added by ouyang for Magnet Module 2003.1.18
    if (bResult)
    {
        if (pCh->nHwChType == MAGNET_CH)
        {
            EnterCriticalSection(&csThreadLock);
            MagnetChCallProc(pCh, E_HANDLER_SENDRING);
            LeaveCriticalSection(&csThreadLock);
        }
    }

    //++END++added by ouyang for Magnet Module 2003.1.18

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (bResult) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
        else        DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    // END of appended by cxg for 坐席振铃.深圳海力邦, 2002.04.26
}

//+++START+++ added by LCL for RingCounter, 2005.09.19
//RETURN:
// -1:  error occured
//  0:  Not Ringing Now
//  1:  Ringing Now
int WINAPI SsmCheckSendRing(int ch, int *pnCnt)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmCheckSendRing(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!ChkInterOp(pCh)) return -1;

    if (!ChkInterRingOp(pCh)) return -1;

    int nResult;

    if (pCh->bIsRing)
    {
        nResult =  1;
    }
    else
    {
        nResult =  0;
    }

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmCheckSendRing != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmCheckSendRing = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif

    *pnCnt = pCh->nRingCounter;

    return nResult;
}

//+++ END +++ added by LCL for RingCounter, 2005.09.19

//RETURN:
// -1:  error occured
// 0:  opeation succeeds
int WINAPI SsmStopRing(int ch)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStopRing(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!ChkInterOp(pCh)) return -1;

    if (!ChkInterRingOp(pCh)) return -1;

    InterStopRing(pCh);

    //++START++added by ouyang for Magnet Module 2003.1.18
    if (pCh->nHwChType == MAGNET_CH)
    {
        EnterCriticalSection(&csThreadLock);
        MagnetChCallProc(pCh, E_HANDLER_STOPRING);
        LeaveCriticalSection(&csThreadLock);
    }

    //++END++added by ouyang for Magnet Module 2003.1.18

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

void WINAPI StopSendRing(int ch)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> StopSendRing(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh(ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!ChkInterOp(pCh)) return;

    if (!ChkInterRingOp(pCh)) return;

    InterStopRing(pCh);

    //added by ouyang for Magnet module 2003.1.18....begin
    if (pCh->nHwChType == MAGNET_CH)
    {
        EnterCriticalSection(&csThreadLock);
        MagnetChCallProc(pCh, E_HANDLER_STOPRING);
        LeaveCriticalSection(&csThreadLock);
    }

    //added by ouyang for Magnet module 2003.1.18....end

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
}

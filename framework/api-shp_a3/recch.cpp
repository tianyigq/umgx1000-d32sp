//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：recCh.cpp
//摘    要：录音通道处理的有关函数
//

//*******************************************************************************
//修改记录:
// 1. 标记: add by wangjiang for 增加录音通道清振铃计数延时配置 2003.4.16
//
// 2. Fix BUG: DEBUG环境启动录音通道的录音操作总是失败
//  标记：by xxb,for DEBUG环境启动录音通道的录音操作总是失败,2003.04.16
//
// 3.   标记：wangjiang for cPCI 2003.4.23
//  增加对SHD-30/60/120A-CT/CPCI SHT-16B-CT/CPCI卡以及热插拔的支持。
// 4.   标记：by cqb for 031223 : 修复8B卡无总线跨卡监听时循环放音BUG 2003.12.26
//*******************************************************************************

#include "platform/compat.h"
#if defined(OS_MSWIN)
#include <windows.h>
#include <conio.h>
#include <stdio.h>
// #define dprintf(fmt, arg...)
#endif

#define _RECCH_CPP

#include "shssm.h"
#include "hwdll.h"
#include "recchfunc.h"
#include "Gsm.h"
#include "math.h"

extern void ChannelToNextStep(PCH_INFO pCh, int nNewStep); // added by xxb,for 事件驱动,2004.05.14
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@ RECORD MODULE OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
// int HwGetIsHangupDtrmVoltage(int nBId, int nBCh);
// BOOL HwGetIgnoreLineVoltageFlag(int nBId, int nBCh);
// void HwSetMicGain(int nBId, int nBCh, int nGain);
// int  HwGetMicGain(int nBId, int nBCh);
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

BOOL GetHwOpADCProcAddr(int totboard, LPSTR errmsg)
{
    int i, ch, tot;

    for (i = 0; i < totboard; i++)
    {
        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
        {
            if (HwQueryOp(i, ch, HW_QUERY_OpADC)) tot++;
        }

        if (tot)
        {
            HwDll[i].HwGetIsHangupDtrmVoltage = (LPFHw_I_II) GetProcAddress(HwDll[i].hDll, "HwGetIsHangupDtrmVoltage");

            if (HwDll[i].HwGetIsHangupDtrmVoltage == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetIsHangupDtrmVoltage()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetIgnoreLineVoltageFlag = (LPFHw_B_II) GetProcAddress(HwDll[i].hDll, "HwGetIgnoreLineVoltageFlag");

            if (HwDll[i].HwGetIgnoreLineVoltageFlag == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetIgnoreLineVoltageFlag()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }

        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
        {
            if (HwQueryOp(i, ch, HW_QUERY_OpMicGain)) tot++;
        }

        if (tot)
        {
            HwDll[i].HwSetMicGain = (LPFHw_V_III) GetProcAddress(HwDll[i].hDll, "HwSetMicGain");

            if (HwDll[i].HwSetMicGain == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwSetMicGain()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetMicGain = (LPFHw_I_II) GetProcAddress(HwDll[i].hDll, "HwGetMicGain");

            if (HwDll[i].HwGetMicGain == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetMicGain()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }

    }

    return TRUE;
}

int HwGetIsHangupDtrmVoltage(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetIsHangupDtrmVoltage(nBId, nBCh);
}

BOOL HwGetIgnoreLineVoltageFlag(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetIgnoreLineVoltageFlag(nBId, nBCh);
}

void HwSetMicGain(int nBId, int nBCh, int nGain)
{
    HwDll[nBId].HwSetMicGain(nBId, nBCh, nGain);
}

int  HwGetMicGain(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetMicGain(nBId, nBCh);
}

BOOL HwGetIsAnalogToRec(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetIsAnalogToRec(nBId, nBCh);
}

BOOL HwSetRecReadOffset(int nBId, int nBCh,LPDWORD pdwRecReadOffset)
{
    return HwDll[nBId].HwSetRecReadOffset(nBId, nBCh, pdwRecReadOffset);
}


//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@ RECORD MODULE OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
// int  HwGetIsHangupDtrmVoltage(int nBId, int nBCh);
// void HwSetMicGain(int nBId, int nBCh, int nGain);
// int  HwGetMicGain(int nBId, int nBCh);
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

BOOL ReadRecChCfgInfo(LPSTR lpFile)
{
    LPCTSTR lpSec = "SystemConfig";

    RecChCfg.bEnSsmOpPrerecord = (BOOL) GetPrivateProfileInt(lpSec, "PrerecordEnable", 0, lpFile);
    RecChCfg.nPrerecordMode = (int) GetPrivateProfileInt(lpSec, "PrerecordMode", PRERECORD_ONSOUND, lpFile);
    RecChCfg.wInsertTime = (WORD) GetPrivateProfileInt(lpSec, "PrerecordInsertTime", 500, lpFile);
    RecChCfg.wOffLineSet = (WORD) GetPrivateProfileInt(lpSec, "OffLineSet", 5, lpFile); //add by wangjiang 2002.8.16
    RecChCfg.wMaxOffLineCnt = (WORD) GetPrivateProfileInt(lpSec, "OffLineDetermineTime", 200, lpFile); //add by wangjiang 2002.12.11
    RecChCfg.wMaxOffLineCnt /= Cfg.nSysIntTime;  //add by wangjiang 2002.12.11
    RecChCfg.wClearRingDelay = (WORD) GetPrivateProfileInt(lpSec, "RecChClearRingDelayTime", 0, lpFile); //add by wangjiang for 增加录音通道清振铃计数延时配置 2003.4.16
    RecChCfg.wClearRingDelay = RecChCfg.wClearRingDelay * (1000 / 8); //add by wangjiang for 增加录音通道清振铃计数延时配置 2003.4.16
    RecChCfg.nLineOnCnt = (int)GetPrivateProfileInt(lpSec, "LineOncnt", 25, lpFile);//added by sh for 录音模块上的模拟线被拔掉后会误判到摘机, 2006.08.11
	RecChCfg.wMp3IsOnlyRead = (WORD)GetPrivateProfileInt(lpSec, "Mp3IsOnlyRead", 1, lpFile);//added by xxh for SC-2129
	RecChCfg.ucJudgeLineVoltage=(UCHAR)GetPrivateProfileInt(lpSec,"JudgeLineVoltage", 15, lpFile); //Add by pgy SC-2489 录音通道也能调节振铃检测电压,2009/03/03

    if (RecChCfg.bEnSsmOpPrerecord)
    {
        if (RecChCfg.nPrerecordMode != PRERECORD_ONSOUND && RecChCfg.nPrerecordMode != PRERECORD_ALWAYS)
        {
            wErrorCode = C_ERROR_INIT_FAILURE;
            wsprintf(szSsmErrMsg, "Config-file error: PrerecordMode=%d out of range!", RecChCfg.nPrerecordMode);
            return FALSE;
        }

        if (RecChCfg.wInsertTime > Cfg.dwRecBufSize / 2L / 8L)
        {
            wErrorCode = C_ERROR_INIT_FAILURE;
            wsprintf(szSsmErrMsg, "Config-file error: PrerecordInsertTime=%d out of range!", RecChCfg.wInsertTime);
            return FALSE;
        }
    }

    RecChCfg.bEnPulseDetect = (BOOL) GetPrivateProfileInt(lpSec, "EnablePulseKeyDetect", 0, lpFile);

    if (RecChCfg.bEnPulseDetect != 0 && RecChCfg.bEnPulseDetect != 1)
    {
        wErrorCode = C_ERROR_INIT_FAILURE;
        wsprintf(szSsmErrMsg, "Config-file error: EnablePulseKeyDetect=%d out of range!", RecChCfg.bEnPulseDetect);
        return FALSE;
    }

    // appended by xbb for support GSM,2002.4.8
    RecChCfg.nPrerecordCodec = GetPrivateProfileInt(lpSec, "PrerecordCodec", 6, lpFile);

    if (RecChCfg.nPrerecordCodec != 6 && RecChCfg.nPrerecordCodec != 7
            && RecChCfg.nPrerecordCodec != 17 && RecChCfg.nPrerecordCodec != 49
            && RecChCfg.nPrerecordCodec != 85	// mp3
			&& RecChCfg.nPrerecordCodec != 1	//PCM8 for SC-5762
			) 
    {
        wErrorCode = C_ERROR_INIT_FAILURE;
        wsprintf(szSsmErrMsg, "Config-file error: PrerecordCodec=%d is invalid codec!", RecChCfg.nPrerecordCodec);
        return FALSE;
    }

    //added by ouyang for 检测闪断有错,2004.4.7
    RecChCfg.wMaxFlashFilterTime = (int) GetPrivateProfileInt(lpSec, "MaxRecChFlashFilterTime", 200, lpFile) / 8;

    return TRUE;
}

void InitRecMdlOp(int nBId)
{
    PCH_INFO pCh;
    PRECMDL_OP p;

    for (int ch = 0; ch < Board[nBId].nMaxBoardCh; ch++)
    {
        pCh = &Board[nBId].pCh[ch];
        p = &pCh->RecMdlOp;

        pCh->bEnOpRecMdl = HwQueryOp(nBId, ch, HW_QUERY_OpADC);

        if (pCh->bEnOpRecMdl)
        {
            p->wIsHangupDtrmVoltage = (WORD) HwGetIsHangupDtrmVoltage(nBId, ch) * 2;
            p->bIgnoreRecChVoltage = HwGetIgnoreLineVoltageFlag(pCh->nBId, pCh->nBCh);
			
			pCh->bIsAnalogToRec = HwGetIsAnalogToRec(pCh->nBId,pCh->nBCh);

            p->bEnPulseDetect = RecChCfg.bEnPulseDetect;

            p->wOldVabs = 0;

            p->wLineOnCnt = 0;
            p->wLineOffCnt = 0;
            p->bIsOffLine = FALSE;

            p->bRingLevel = FALSE;

            p->wHangupCnt = 0;
            p->wPickupCnt = 0;
            p->wPulseCnt = 0;
            p->wFlashCount = 0;//added by gaoliang for SC-1621客户用模拟卡录音模块，想在录音通道上检测到话机的闪断.2008/09/16
            p->wClearRingDelayCnt = 0;  //add by wangjiang for 增加录音通道清振铃计数延时配置 2003.4.16

            p->wChState = S_RECCH_HANGUP;
        }

        p->bEnOpMicGain = HwQueryOp(nBId, ch, HW_QUERY_OpMicGain);

        if (p->bEnOpMicGain)
        {
            p->nMicGain = HwGetMicGain(nBId, ch);
        }
    }
}

//NOTE:
// This function MUST executes every 8 ms
void RecMdlProc(PCH_INFO pCh, int nEvent)
{
    PRECMDL_OP p = &pCh->RecMdlOp;

    //sht-16b-ct 2002.08.02
    //sht-16b-ct 2002.08.02
// if( pCh->nBoardModel==SHT_16B_CT_PCI
//  &&  (pCh->nHwChType==ANALOG_CH )  //masked by ouyang for Magnet Module 2003.1.18
    //if( pCh->nBoardModel==SSM_SHT_16B_CT_PCI

    if ((pCh->nBoardModel == SSM_SHT_16B_CT_PCI || pCh->nBoardModel == SSM_SHT_16B_CT_CPCI) //Add by wangjiang for cPCI 2003.4.23
            && (pCh->nHwChType == ANALOG_CH || pCh->nHwChType == MAGNET_CH))//added by ouyang for Magnet Module 2003.1.18
    {
        return;
    }

    //added mjb SHT_8B_PCI 2002.09.19
// if( pCh->nBoardModel==SHT_8B_PCI
//  && (pCh->nHwChType==ANALOG_CH )//masked by ouyang for Magnet Module 2003.1.18
    if (pCh->nBoardModel == SSM_SHT_8B_PCI
            && (pCh->nHwChType == ANALOG_CH || pCh->nHwChType == MAGNET_CH))//added by ouyang for Magnet Module 2003.1.18
    {
        return;
    }

    //++Start++added by mengjin for USB,2005.6.2
    if (pCh->nBoardModel == SSM_SHT_XA_USB
            && (pCh->nHwChType == ANALOG_CH || pCh->nHwChType == MAGNET_CH))//added by ouyang for Magnet Module 2003.1.18
    {
        return;
    }

    //++End++added by mengjin for USB,2005.6.2

    //if(p->bIgnoreRecChVoltage) p->wCurVabs = 5;
    if (p->bIgnoreRecChVoltage)
    {

        //p->wCurVabs = RecChCfg.wOffLineSet; //add by wangjiang 2002.8.16 //masked by cqb for 忽略电压返回0, 2003.10.14
        //++++START++++ add by cqb for SHCTI030902
        if (p->wChState != S_RECCH_PICKUP)
        {
            p->wHangupCnt = 0;
            p->wPulseCnt = 0;
            p->wPickupCnt = 0;
            p->bRingLevel = FALSE;
            HwSetChPickupState(pCh->nBId, pCh->nBCh, TRUE); //instruct the hardware layer that PICKUP is detected
            pCh->BargeInOp.bIsNoSound=FALSE;
			pCh->BargeInOp.dwNoSoundCnt=0L;            
			CloseRingDetect(pCh);
            p->wChState = S_RECCH_PICKUP;
            //++++START++++ added by cqb for 031124 : 传是否忽略电压检测到SYS层 , 2003.11.24
            ClearVocF1Flag(pCh);
            ClearVocF2Flag(pCh);

            if (pCh->bEnOpTA)
            {
                ClearToneAnalyzeResult(pCh);
                StartToneAnalyze(pCh, NULL);
            }

            if (pCh->RingChkOp.bCallerIdStyle == FSK_CALLERID
                    && pCh->nBoardModel != SSM_ATP_24A_PCI)
            {
                EnableRxDtmf(pCh, TRUE);
            }

            pCh->CallOp.dwTimeCnt = 0L;

            pCh->CallOp.wCallStep = S_CALL_PICKUPED;
            //++++END++++
        }

        return;

        //++++END++++
    }

    //if(p->wCurVabs < 5)   //wCurVabs < 2.5V: off-line detected
    if (p->wCurVabs < RecChCfg.wOffLineSet) //add by wangjiang 2002.8.16
    {
        p->wLineOnCnt = 0;
        p->wLineOffCnt++;
        //if(p->wLineOffCnt == 25) //masked by wangjiang 2002.12.11

        if (p->wLineOffCnt == RecChCfg.wMaxOffLineCnt) //added by wangjiang 2002.12.11
        {
            p->bIsOffLine = TRUE;
            p->bRingLevel = FALSE;
        }

        //if(p->wLineOffCnt > 25) p->wLineOffCnt = 25;
        //added by wangjiang 2002.12.11
        if (p->wLineOffCnt > RecChCfg.wMaxOffLineCnt) p->wLineOffCnt = RecChCfg.wMaxOffLineCnt;
    }
    else
    {
        p->wLineOffCnt = 0;
        p->wLineOnCnt++;

        if (p->wLineOnCnt == 25) p->bIsOffLine = FALSE;

        if (p->wLineOnCnt > 25) p->wLineOnCnt = 25;
    }

    switch (p->wChState)
    {
    case S_RECCH_OFFLINE:

        if (!p->bIsOffLine)
        {
            p->wPickupCnt = 0;
            p->wHangupCnt = 0;
            p->wPulseCnt = 0;
            p->bRingLevel = FALSE;

            p->wLineOffCnt = 0;
            p->wChState = S_RECCH_HANGUP;
        }

        break;

    case S_RECCH_HANGUP:

        if (p->bIsOffLine) p->wChState = S_RECCH_OFFLINE;
        else if (p->wCurVabs <= p->wIsHangupDtrmVoltage) //pickup-level detected
        {
            p->wPickupCnt++;
            //if(p->wPickupCnt == 25) //25*8ms=200ms: PICKUP detected //masked by sh for 录音模块上的模拟线被拔掉后会误判到摘机, 2006.08.11

            if (p->wPickupCnt == RecChCfg.nLineOnCnt) //added by sh for 录音模块上的模拟线被拔掉后会误判到摘机, 2006.08.11
            {
                p->wHangupCnt = 0;
                p->wPulseCnt = 0;
                p->wPickupCnt = 0;
                p->bRingLevel = FALSE;
                p->wFlashCount = 0;//added by gaoliang for SC-1621客户用模拟卡录音模块，想在录音通道上检测到话机的闪断.2008/09/16
                HwSetChPickupState(pCh->nBId, pCh->nBCh, TRUE); //instruct the hardware layer that PICKUP is detected
				pCh->BargeInOp.bIsNoSound=FALSE;
			    pCh->BargeInOp.dwNoSoundCnt=0L;
                CloseRingDetect(pCh);
                p->wChState = S_RECCH_PICKUP;

                // added by xxb,2002.9.18

                if (pCh->bEnOpPolarRvrs) // appended by cxg for new polar-reverse, 2002.04.27
                    PolarRvrsProc(pCh, E_HANDLER_ACTUALPICKUP); // appended by cxg for new polar-reverse, 2002.04.27

            }
        }
        else
        {
            p->wPickupCnt = 0;
            //+++start+++ modified by cxq for 振铃计数, 2006.05.10
//   WORD wVring = (p->wCurVabs>p->wOldVabs) ? p->wCurVabs-p->wOldVabs : p->wOldVabs-p->wCurVabs;
            WORD wVring;

            if (p->ucOldPolarState == pCh->PlrRvrsOp.ucPolarState)
            {
                wVring = (p->wCurVabs > p->wOldVabs) ? p->wCurVabs - p->wOldVabs : p->wOldVabs - p->wCurVabs;
            }
            else
            {
                wVring = p->wOldVabs + p->wCurVabs;
            }

//    p->bRingLevel = (wVring>20) ? TRUE : FALSE; //masked by linmin,2001.07.13
//   p->bRingLevel = (wVring>15) ? TRUE : FALSE; //appended by linmin,2001.07.13
            //p->bRingLevel = (wVring > 20) ? TRUE : FALSE; //appended by linmin,2001.07.13
			p->bRingLevel = (wVring>RecChCfg.ucJudgeLineVoltage) ? TRUE : FALSE;	 //Modify by pgy SC-2489 录音通道也能调节振铃检测电压,2009/03/03
            p->ucOldPolarState = pCh->PlrRvrsOp.ucPolarState;

            //+++ end +++ modified by cxq for 振铃计数, 2006.05.10
        }

        break;

    case S_RECCH_PICKUP:

        if (p->bIsOffLine)
        {
            HwSetChPickupState(pCh->nBId, pCh->nBCh, FALSE); //instruct the hardware layer that HANGUP is detected
            p->wChState = S_RECCH_OFFLINE;

            p->wClearRingDelayCnt = 0;  //add by wangjiang for 增加录音通道清振铃计数延时配置 2003.4.16
            pCh->RingChkOp.wApiRingCnt = 0; //add by wangjiang for 增加录音通道清振铃计数延时配置 2003.4.16
			pCh->RingChkOp.wCallBackRingCnt = 0;//added by yy for SC-6128, 2011.05.27

            //added by xxb,2002.9.18

            if (pCh->bEnOpPolarRvrs) // appended by cxg for new polar-reverse, 2002.04.27
                PolarRvrsProc(pCh, E_APP_HANGUP); // appended by cxg for new polar-reverse, 2002.04.27

        }
        else if (p->wCurVabs > p->wIsHangupDtrmVoltage) //HANGUP-level detected
        {
            p->wPickupCnt = 0;
            p->wHangupCnt = 1;
            p->wChState = S_RECCH_PICKUP_CntPulseLow;
        }
        else
        {
            //add by wangjiang for 增加录音通道清振铃计数延时配置 2003.4.16--begin
            p->wClearRingDelayCnt++;

            if (p->wClearRingDelayCnt > RecChCfg.wClearRingDelay)
            {
                pCh->RingChkOp.wApiRingCnt = 0;
				pCh->RingChkOp.wCallBackRingCnt = 0;//added by yy for SC-6128, 2011.05.27
                p->wClearRingDelayCnt = 0;
            }

            //add by wangjiang for 增加录音通道清振铃计数延时配置 2003.4.16--end

            p->wPickupCnt++;

//    if(p->wPickupCnt==50 && p->wPulseCnt>0)  //wPickupCnt=50*8ms=400ms //masked by linmin,2001.07.13
            if (p->wPickupCnt == 20 && p->wPulseCnt > 0)  //wPickupCnt=50*8ms=400ms //appended by linmin,2001.07.13
            {
                if (p->bEnPulseDetect)
                {
                    switch (p->wPulseCnt)
                    {
                    case 1:  DTMF_OnRcvDtmfChar(pCh, '1', 1); break;
					case 2:  DTMF_OnRcvDtmfChar(pCh, '2', 1); break;
					case 3:  DTMF_OnRcvDtmfChar(pCh, '3', 1); break;
					case 4:  DTMF_OnRcvDtmfChar(pCh, '4', 1); break;
					case 5:  DTMF_OnRcvDtmfChar(pCh, '5', 1); break;
					case 6:  DTMF_OnRcvDtmfChar(pCh, '6', 1); break;
					case 7:  DTMF_OnRcvDtmfChar(pCh, '7', 1); break;
					case 8:  DTMF_OnRcvDtmfChar(pCh, '8', 1); break;
					case 9:  DTMF_OnRcvDtmfChar(pCh, '9', 1); break;
					case 10: DTMF_OnRcvDtmfChar(pCh, '0', 1); break;
                    }
                }

                p->wPulseCnt = 0;
            }

            if (p->wPickupCnt > 50) p->wPickupCnt = 50;
        }

        break;


    case S_RECCH_PICKUP_CntPulseLow:

        if (p->bIsOffLine)
        {
            HwSetChPickupState(pCh->nBId, pCh->nBCh, FALSE); //instruct the hardware layer that HANGUP is detected
            p->wChState = S_RECCH_OFFLINE;

            //added by xxb,2002.9.18

            if (pCh->bEnOpPolarRvrs) // appended by cxg for new polar-reverse, 2002.04.27
                PolarRvrsProc(pCh, E_APP_HANGUP); // appended by cxg for new polar-reverse, 2002.04.27

        }
        else if (p->wCurVabs <= p->wIsHangupDtrmVoltage) //PICKUP-level detected
        {
            p->wPickupCnt = 1;
            p->wChState = S_RECCH_PICKUP_CntPulseHigh;
        }

        //else if(++p->wHangupCnt > 25) //25*8ms=200ms  //masked by ouyang for 检测闪断有错,2004.4.7
        else if (++p->wHangupCnt > RecChCfg.wMaxFlashFilterTime) //added by ouyang for 检测闪断有错,2004.4.7
        {
            p->wPickupCnt = 0;
            HwSetChPickupState(pCh->nBId, pCh->nBCh, FALSE);  //instruct the hardware layer that HANGUP is detected
            p->wFlashCount = 0;//added by gaoliang for SC-1621客户用模拟卡录音模块，想在录音通道上检测到话机的闪断.2008/09/16
            p->wChState = S_RECCH_HANGUP;

            //added by xxb,2002.9.18

            if (pCh->bEnOpPolarRvrs) // appended by cxg for new polar-reverse, 2002.04.27
                PolarRvrsProc(pCh, E_APP_HANGUP); // appended by cxg for new polar-reverse, 2002.04.27

        }

        break;

    case S_RECCH_PICKUP_CntPulseHigh:

        if (p->bIsOffLine)
        {
            HwSetChPickupState(pCh->nBId, pCh->nBCh, FALSE);  //instruct the hardware layer that HANGUP is detected
            p->wChState = S_RECCH_OFFLINE;

            //added by xxb,2002.9.18

            if (pCh->bEnOpPolarRvrs) // appended by cxg for new polar-reverse, 2002.04.27
                PolarRvrsProc(pCh, E_APP_HANGUP); // appended by cxg for new polar-reverse, 2002.04.27

        }
        else if (p->wCurVabs <= p->wIsHangupDtrmVoltage) //PICKUP-level detected
        {
            p->wPickupCnt++;
//    if(p->wPickupCnt == 3) //wPickupCnt=3*8ms=24ms //masked by linmin,2001.07.13

            if (p->wPickupCnt == 2) //wPickupCnt=3*8ms=24ms //appended by linmin,2001.07.13
            {
//     if(p->wHangupCnt>=3 && p->wHangupCnt<=13) p->wPulseCnt++; //masked by linmin,2001.07.13
                if (p->wHangupCnt >= 2 && p->wHangupCnt <= 13) p->wPulseCnt++; //appended by linmin,2001.07.13

                //+++START+++added by gaoliang for SC-1621客户用模拟卡录音模块，想在录音通道上检测到话机的闪断.2008/09/16
                p->wFlashCount++;

                EventFilter(E_CHG_FlashCount, pCh->nAppCh, p->wFlashCount);

                //+++END+++added by gaoliang for SC-1621客户用模拟卡录音模块，想在录音通道上检测到话机的闪断.2008/09/16
                p->wHangupCnt = 0;

                p->wChState = S_RECCH_PICKUP;
            }
        }
        else //error occured, ignore previous wHangupCnt and recount it
        {
            p->wHangupCnt = 1;
            p->wChState = S_RECCH_PICKUP_CntPulseLow;
        }

        break;
    }

    p->wOldVabs = p->wCurVabs;
}




BOOL QueryOpADC(PCH_INFO pCh, BOOL bShowErrMsg)
{
    PRECMDL_OP p = &pCh->RecMdlOp;

    if (!pCh->bEnOpRecMdl && bShowErrMsg)
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported on specified channel! ch=%d", pCh->nAppCh);
#ifdef SHP_A3_TRACE 
		APIDEBUG_PROLOG();
        *DbgApiCh = pCh->nAppCh; //added by xxh for write api to log, 2006.12.19
        APIDEBUG_APPEND_ERRMSG // appended by cxg,02.20,2002 for API-DEBUG
#endif
    }

    return pCh->bEnOpRecMdl;
}



WORD GetIsHangupDtrmVoltage(PCH_INFO pCh)
{
    PRECMDL_OP p = &pCh->RecMdlOp;
    return p->wIsHangupDtrmVoltage / 2;
}

void SetIsHangupDtrmVoltage(PCH_INFO pCh, WORD wDtrmValtage)
{
    PRECMDL_OP p = &pCh->RecMdlOp;
    p->wIsHangupDtrmVoltage = wDtrmValtage * 2;
}



BOOL QueryOpMicGain(PCH_INFO pCh, BOOL bShowErrMsg)
{
    PRECMDL_OP p = &pCh->RecMdlOp;

    if (!p->bEnOpMicGain && bShowErrMsg)
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported on specified channel! ch=%d", pCh->nAppCh);
#ifdef SHP_A3_TRACE 
		APIDEBUG_PROLOG();
        *DbgApiCh = pCh->nAppCh; //added by xxh for write api to log, 2006.12.19
        APIDEBUG_APPEND_ERRMSG // appended by cxg,02.20,2002 for API-DEBUG
#endif
    }

    return p->bEnOpMicGain;
}

BOOL SetMicGain(PCH_INFO pCh, int nGain)
{
    PRECMDL_OP p = &pCh->RecMdlOp;

    if (nGain < 0 || nGain > 1)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Parameter out of range! \"Gain=%d\"", nGain);
        return FALSE;
    }

    if (p->nMicGain != nGain) HwSetMicGain(pCh->nBId, pCh->nBCh, nGain);

    p->nMicGain = nGain;

    return TRUE;
}

int GetMicGain(PCH_INFO pCh)
{
    PRECMDL_OP p = &pCh->RecMdlOp;
    return p->nMicGain;
}


//void RecChCallProcInit(PCH_INFO pCh) //masked  by wangjiang for cPCI 2003.4.23
void RecChCallProcInit(PCH_INFO pCh, BOOL bFirstTime) //add by wangjiang for cPCI 2003.4.23
{
    PRINGCHK_OP pRing = &pCh->RingChkOp;
    PRECMDL_OP p = &pCh->RecMdlOp;

    if (pCh->nBoardModel == SSM_ATP_24A_PCI)
        EnableRxDtmf(pCh, TRUE);
    else EnableRxDtmf(pCh, !(pRing->bCallerIdStyle == FSK_CALLERID));

    ClearRxDtmfBuf(pCh);

    p->bIsPrerecording = FALSE;//Added by xxb,for DEBUG环境启动录音通道的录音操作总是失败,2003.04.16

    if (bFirstTime) //add by wangjiang for cPCI 2003.4.23
    {    //add by wangjiang for cPCI 2003.4.23
        p->nPrerecordMode = RecChCfg.nPrerecordMode;
        //if(Cfg.nGsmCodecEnable>0)//masked by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
        //+++START+++added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14

        if (RecChCfg.nPrerecordCodec == A_LAW
                || RecChCfg.nPrerecordCodec == U_LAW
                || (RecChCfg.nPrerecordCodec == ADPCM && pCh->RecOp.bEnADPCMRec)
                || (RecChCfg.nPrerecordCodec == GSM && (pCh->RecOp.bEnGsmRec || Cfg.nGsmCodecEnable > 0))
                || (RecChCfg.nPrerecordCodec == MP3 && (pCh->RecOp.bEnMp3Rec || Cfg.nGsmCodecEnable > 0))
				|| RecChCfg.nPrerecordCodec == PCM_8	//支持PCM8预录音
				)
            //+++END+++added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
            p->nPrerecordCodec = RecChCfg.nPrerecordCodec; //Appended by xxb for support GSM,2002.4.8
        else
            p->nPrerecordCodec = HwGetDfltRecCodec(pCh->nBId, pCh->nBCh);


//  p->dwInsertData = AdjustDataLen(p->nPrerecordCodec, DataLenForXms(p->nPrerecordCodec,RecChCfg.wInsertTime)); //masked by mengjin for VOX Play,2005.8.9
        p->dwInsertData = AdjustDataLen(p->nPrerecordCodec, DataLenForXms(p->nPrerecordCodec, RecChCfg.wInsertTime, &pCh->PlayOp)); //added by mengjin for VOX Play,2005.8.9

        //+++START+++added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
        if (p->nPrerecordCodec == GSM && !pCh->RecOp.bEnGsmRec)
            p->dwInsertData = (p->dwInsertData / 1.625) * 8;

        if (p->nPrerecordCodec ==  MP3 && !pCh->RecOp.bEnMp3Rec)
            p->dwInsertData *= 8;
        else if (p->nPrerecordCodec ==  MP3
                 && pCh->RecOp.bEnMp3Rec
                 && pCh->RecOp.mp3_bps == 2)
        {
            p->dwInsertData *= 2;
        }

        //+++END+++added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
//  p->wInsertTime = (WORD)CalculateDataTime(p->nPrerecordCodec, p->dwInsertData); masked by mengjin for VOX Play,2005.8.9
        p->wInsertTime = (WORD)CalculateDataTime(p->nPrerecordCodec, p->dwInsertData, &pCh->PlayOp); //added by mengjin for VOX Play,2005.8.9

        //+++START+++added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
        if (p->nPrerecordCodec == GSM && pCh->RecOp.bEnGsmRec)
        {
            p->wInsertTime = (p->wInsertTime * 8 / 1.625);
        }
        else if (p->nPrerecordCodec ==  MP3
                 && pCh->RecOp.bEnMp3Rec)

        {
            p->wInsertTime = RecChCfg.wInsertTime;
        }

        //+++END+++added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14

        p->bEnSsmOpPrerecord = RecChCfg.bEnSsmOpPrerecord;
    } //add by wangjiang for cPCI 2003.4.23

    p->bEnPrerecordProc   = TRUE;

    pCh->CallOp.wCallStep = S_CALL_STANDBY;
}

int SetPrerecord(PCH_INFO pCh, BOOL bEnable, int nMode, WORD wInsertTime, int nFormat)
{
    PRECMDL_OP p = &pCh->RecMdlOp;

    if (pCh->nHwChType != REC_CH 
		&& pCh->nHwChType != ANALOG_CH) //added by xxj for DS-12253 2012.08.14
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported by specified channel! ch=%d", pCh->nAppCh);
        return -1;
    }

    if (bEnable)
    {
        int nCodec = nFormat;
        //if(!IsValidCodec(nCodec,pCh->RecOp.bEnMp3Rec)) //masked by yxh for 2B+D rec, 2004.12.20

        if (!IsValidCodec(nCodec, &pCh->RecOp)) //added by yxh for 2B+D rec, 2004.12.20
        {
            return -1;
        }
		
		/* does not need trans for pcm8 and pcm16 now! trans is in hwdll!
        if (!SetRecCodecTrans(pCh->nHwCodecType, &nCodec, &nTrans)) return -1;

        if (nTrans != TRANS_OFF)
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Invalid CODEC format! Format=%d", nFormat);
            return -1;
        }
		*/

        if (nMode != PRERECORD_ONSOUND && nMode != PRERECORD_ALWAYS)
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Invalid pre-record mode! mode=%d", nMode);
            return -1;
        }

        if ((DWORD)wInsertTime > Cfg.dwRecBufSize / 2L / 8L) //wInsertTime MUST <= Cfg.dwRecBufSize/2
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Invalid insert-time for pre-record ! InsertTime=%d", wInsertTime);
            return -1;
        }
    }

	p->nPrerecordCodec = nFormat; //added by xxj for DS-12253 2012.08.14

    if (p->bEnSsmOpPrerecord)
    {
        p->bEnPrerecordProc = FALSE;
        //if(p->bIsPrerecording) HwStopRecord(pCh->nBId,pCh->nBCh); // masked by cqb for 031223 : 修复8B卡无总线跨卡监听时循环放音BUG , 2003.1.3
        //++++START++++ appended by cqb for 031223 : 修复8B卡无总线跨卡监听时循环放音BUG , 2003.1.3

        if (p->bIsPrerecording || pCh->RecOp.nChListenedRec >= 0)
        {
            PREC_OP pRec = &pCh->RecOp;

            if (pRec->nChListenedRec >= 0)
            {
                StartPreRecordToMem(pCh);
            }
        }

        //++++END++++ appended by cqb for 031223 : 修复8B卡无总线跨卡监听时循环放音BUG , 2003.1.3
    }

    //p->nPrerecordCodec = nFormat; //masked by xxj for DS-12253 2012.08.14

    p->nPrerecordMode = nMode;
// p->dwInsertData = AdjustDataLen(nFormat, DataLenForXms(nFormat,wInsertTime));  //masked by mengjin for VOX Play,2005.8.9
    p->dwInsertData = AdjustDataLen(nFormat, DataLenForXms(nFormat, wInsertTime, &pCh->PlayOp)); ////added by mengjin for VOX Play,2005.8.9
    //+++START+++added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14

    if (p->nPrerecordCodec == GSM && !pCh->RecOp.bEnGsmRec)
        p->dwInsertData = (p->dwInsertData / 1.625) * 8;

    if (p->nPrerecordCodec ==  MP3 && !pCh->RecOp.bEnMp3Rec)
        p->dwInsertData *= 8;
    else if (p->nPrerecordCodec ==  MP3
             && pCh->RecOp.bEnMp3Rec
             && pCh->RecOp.mp3_bps == 2)
    {
        p->dwInsertData *= 2;
    }

    //+++END+++added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14

// p->wInsertTime = (WORD)CalculateDataTime(nFormat, p->dwInsertData);   //masked by mengjin for VOX Play,2005.8.9
    p->wInsertTime = (WORD)CalculateDataTime(nFormat, p->dwInsertData, &pCh->PlayOp);   //added by mengjin for VOX Play,2005.8.9

    //+++START+++added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
    if (p->nPrerecordCodec == GSM && pCh->RecOp.bEnGsmRec)
    {
        p->wInsertTime = (p->wInsertTime * 8 / 1.625);
    }
    else if (p->nPrerecordCodec ==  MP3
             && pCh->RecOp.bEnMp3Rec)
    {
        p->wInsertTime = wInsertTime;
    }

    //+++END+++added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14

    p->bIsPrerecording = FALSE;

    p->bEnSsmOpPrerecord = bEnable;

    p->bEnPrerecordProc = TRUE;

    return 0;
}

BOOL GetPrerecordState(PCH_INFO pCh, int* pnMode, PWORD pwInsertTime, int* pnFormat)
{
    PRECMDL_OP p = &pCh->RecMdlOp;

    if (pCh->nHwChType != REC_CH
		&& pCh->nHwChType != ANALOG_CH) return FALSE;

    if (p->bEnSsmOpPrerecord)
    {
        *pnMode = p->nPrerecordMode;
        *pwInsertTime = p->wInsertTime;
        *pnFormat = p->nPrerecordCodec;
    }

    return p->bEnSsmOpPrerecord;
}

void StartPreRecordToMem(PCH_INFO pCh)
{
    PREC_OP p = &pCh->RecOp;
    PRECMDL_OP pRecCh = &pCh->RecMdlOp;

    p->dwRecordedDataLen = 0L;
	p->dwRecTime = 0L;//added by yy for SC-5825, 2011.01.26
    p->nCodec = pRecCh->nPrerecordCodec;
    //p->nTrans = TRANS_OFF; masked by jyp for SC-4865, 在HwDll中进行内部格式转换

    //++++START++++ appended by cqb for 031223 : 修复8B卡无总线跨卡监听时循环放音BUG , 2003.12.26

	/*
    if ((GSM == p->nCodec) || ((MP3 == p->nCodec) && !p->bEnMp3Rec))
        p->dwSysRecBufSize = (Cfg.dwRecBufSize / 16000) * 16000;
    else
        p->dwSysRecBufSize = Cfg.dwRecBufSize;
	*/
	Set_RecOp_dwSysRecBufSize(p);

    PCH_INFO pListenCh = NULL;

    if (p->nChListenedRec >= 0)
    {
        HwStopRecord(pCh->nBId , pCh->nBCh);

        if (p->nCodec == A_LAW)
            memset(p->puRecBuf, 0xdd, p->dwSysRecBufSize);
        else if (p->nCodec == U_LAW ||
                 p->nCodec == GSM   ||
                 (p->nCodec == MP3 && !p->bEnMp3Rec))
            memset(p->puRecBuf, 0xff, p->dwSysRecBufSize);
        else if (p->nCodec == ADPCM)
            memset(p->puRecBuf, 0x0, p->dwSysRecBufSize);

        int      ch = pCh->BusOp.pnListenerCh[0];

        if (-1 != ch)
        {
            pListenCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
            HwStopPlay(pListenCh->nBId , pListenCh->nBCh);
        }
    }

    //++++END++++ appended by cqb for 031223 : 修复8B卡无总线跨卡监听时循环放音BUG , 2003.12.26

    if (p->nCodec == GSM)  // appended by xxb for support GSM,2002.4.8
    {
        if (p->bEnGsmRec)
            HwStartRecord(pCh->nBId, pCh->nBCh, p->puRecBuf, p->dwSysRecBufSize, 0L, GSM);
        else if (Cfg.nGsmCodecEnable & 0x1)
            HwStartRecord(pCh->nBId, pCh->nBCh, p->puRecBuf, p->dwSysRecBufSize, 0L, 7);
    }
    else if (p->nCodec == MP3)  // appended by xxb for support MP3,2002.9.26
    {
        if (p->bEnMp3Rec)
        {
            //p->dwSysRecBufSize = Cfg.dwRecBufSize;     // masked by cqb for 031223 : 修复8B卡无总线跨卡监听时循环放音BUG , 2003.12.26
            HwStartRecord(pCh->nBId, pCh->nBCh, p->puRecBuf, p->dwSysRecBufSize, 0L, MP3);
        }
        else
        {
            //p->dwSysRecBufSize = Cfg.dwRecBufSize;
            //p->dwSysRecBufSize = (Cfg.dwRecBufSize/16000)*16000;  // masked by cqb for 031223 : 修复8B卡无总线跨卡监听时循环放音BUG , 2003.12.26
            HwStartRecord(pCh->nBId, pCh->nBCh, p->puRecBuf, p->dwSysRecBufSize, 0L, 7);
        }
    }
    else
    {
        //p->dwSysRecBufSize = Cfg.dwRecBufSize;      // masked by cqb for 031223 : 修复8B卡无总线跨卡监听时循环放音BUG , 2003.12.26
        HwStartRecord(pCh->nBId, pCh->nBCh, p->puRecBuf, p->dwSysRecBufSize, 0L, p->nCodec);
    }

    //++++START++++ appended by cqb for 031223 : 修复8B卡无总线跨卡监听时循环放音BUG , 2003.12.26
    if (NULL != pListenCh)
    {
#define HW_BUF_SIZE 768
        DWORD dwPlayStartOffset = HwGetRecOffset(pCh->nBId, pCh->nBCh);

        if (p->nCodec == ADPCM)
            dwPlayStartOffset = (dwPlayStartOffset / ADPCM_LEN) * ADPCM_LEN;

        if (dwPlayStartOffset >= 2*HW_BUF_SIZE)
            dwPlayStartOffset -= 2 * HW_BUF_SIZE;
        else
            dwPlayStartOffset += p->dwSysRecBufSize - 2 * HW_BUF_SIZE;

        if (GSM == p->nCodec)
            HwStartPlay(pListenCh->nBId , pListenCh->nBCh , p->puRecBuf , p->dwSysRecBufSize , dwPlayStartOffset , 7);
        else if (MP3 == p->nCodec)
        {
            if (p->bEnMp3Rec)
            {
                HwStartPlay(pListenCh->nBId , pListenCh->nBCh , p->puRecBuf , p->dwSysRecBufSize , dwPlayStartOffset , MP3);
            }
            else
            {
                HwStartPlay(pListenCh->nBId , pListenCh->nBCh , p->puRecBuf , p->dwSysRecBufSize , dwPlayStartOffset , 7);
            }
        }
        else
            HwStartPlay(pListenCh->nBId , pListenCh->nBCh , p->puRecBuf , p->dwSysRecBufSize , dwPlayStartOffset , p->nCodec);
    }

    //++++END++++ appended by cqb for 031223 : 修复8B卡无总线跨卡监听时循环放音BUG , 2003.12.26
}

BOOL StartPreRecToFile(PCH_INFO pCh)
{
    //+++START+++masked by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
    /*
    PREC_OP p = &pCh->RecOp;
    PRECMDL_OP pRecCh = &pCh->RecMdlOp;

    pRecCh->bIsPrerecording = FALSE;
    DWORD dwRecOffset = HwGetRecOffset(pCh->nBId,pCh->nBCh);
    DWORD dwPreRecordedLen = HwGetRecordedLen(pCh->nBId,pCh->nBCh);
    if(dwPreRecordedLen <= pRecCh->dwInsertData) //1st loop of pre-recording
    {
     if(dwRecOffset >= Cfg.dwRecBufSize/2) // dwRecOffset is in buf_B
      if(!WriteBufToFile(pCh, TRUE)) return TRUE; //end of recording
      else p->nTimerStat = RECTIMER_FROM_B;
     else p->nTimerStat = RECTIMER_FROM_A;
    }
    else if(dwRecOffset >= pRecCh->dwInsertData) //needn't loop back
    {
     pRecCh->dwInsertPos = AdjustDataLen(p->nCodec, dwRecOffset-pRecCh->dwInsertData);
     if(pRecCh->dwInsertPos < Cfg.dwRecBufSize/2)
      if(dwRecOffset < Cfg.dwRecBufSize/2) p->nTimerStat = RECTIMER_FROM_PRERECORD_A;
      else if(!WritePrerecordBufToFile(pCh, TRUE)) return TRUE; //end of recording
      else p->nTimerStat = RECTIMER_FROM_B;
     else p->nTimerStat = RECTIMER_FROM_PRERECORD_B;
    }
    else //dwInsertPos should be rewinded
    {
     pRecCh->dwInsertPos = AdjustDataLen(p->nCodec, Cfg.dwRecBufSize-(pRecCh->dwInsertData-dwRecOffset));
     if(!WritePrerecordBufToFile(pCh, FALSE)) return TRUE; //end of recording
     if(dwRecOffset >= Cfg.dwRecBufSize/2) // dwRecOffset is in buf_B
      if(!WriteBufToFile(pCh, TRUE)) return TRUE; //end of recording
      else p->nTimerStat = RECTIMER_FROM_B;
     else p->nTimerStat = RECTIMER_FROM_A;
    }
    p->nRecType = REC_FILE;
    return TRUE;
    */
    //+++END+++masked by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
    //+++START+++added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
    PREC_OP p = &pCh->RecOp;
    PRECMDL_OP pRecCh = &pCh->RecMdlOp;

    pRecCh->bIsPrerecording = FALSE;
    DWORD dwRecOffset = HwGetRecOffset(pCh->nBId, pCh->nBCh);
    DWORD dwPreRecordedLen = HwGetRecordedLen(pCh->nBId, pCh->nBCh);

    if (dwPreRecordedLen <= pRecCh->dwInsertData) //1st loop of pre-recording
    {
        if (dwRecOffset >= p->dwSysRecBufSize / 2) // dwRecOffset is in buf_B
            if (!WriteBufToFile(pCh, TRUE)) return FALSE; //end of recording
            else p->nTimerStat = RECTIMER_FROM_B;
        else p->nTimerStat = RECTIMER_FROM_A;
    }
    else if (dwRecOffset >= pRecCh->dwInsertData) //needn't loop back
    {
        pRecCh->dwInsertPos = AdjustDataLen(p->nCodec, dwRecOffset - pRecCh->dwInsertData);

        if (pRecCh->dwInsertPos < p->dwSysRecBufSize / 2)
            if (dwRecOffset < p->dwSysRecBufSize / 2) p->nTimerStat = RECTIMER_FROM_PRERECORD_A;
            else if (!WritePrerecordBufToFile(pCh, TRUE)) return FALSE; //end of recording
            else p->nTimerStat = RECTIMER_FROM_B;
        else p->nTimerStat = RECTIMER_FROM_PRERECORD_B;
    }
    else //dwInsertPos should be rewinded
    {
        pRecCh->dwInsertPos = AdjustDataLen(p->nCodec, p->dwSysRecBufSize - (pRecCh->dwInsertData - dwRecOffset));

        if (!WritePrerecordBufToFile(pCh, FALSE)) return FALSE; //end of recording

        if (dwRecOffset >= p->dwSysRecBufSize / 2) // dwRecOffset is in buf_B
            if (!WriteBufToFile(pCh, TRUE)) return FALSE; //end of recording
            else p->nTimerStat = RECTIMER_FROM_B;
        else p->nTimerStat = RECTIMER_FROM_A;
    }

    p->nRecType = REC_FILE;

    return TRUE;
    //+++END+++added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
}

//RETURN:
// TRUE: not end of recording
// FALSE: end of recording
//NOTE:
// 1. Caller MUST ensure that p->dwInsertPos is located at the START POSITION OF A WHOLE FRAME
BOOL WritePrerecordBufToFile(PCH_INFO pCh, BOOL bFromBufA)
{
    PREC_OP p = &pCh->RecOp;
    PRECMDL_OP pRecCh = &pCh->RecMdlOp;
    DWORD dwToWrite, dwWritten;
    //DWORD dwHalfRecBufSize = Cfg.dwRecBufSize/2;
    DWORD dwHalfRecBufSize = p->dwSysRecBufSize / 2;
    LPBYTE pBuf;
    //+++START+++added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
    LPBYTE pDestBuf;
    unsigned char* pTemp;//added by sh for modifying *.mp3 file header from WAV to ID3,2007-11-6
    //+++END+++added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14

    pBuf = p->puRecBuf + pRecCh->dwInsertPos;
    //+++START+++masked by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
    /*
    if(bFromBufA) dwToWrite = Cfg.dwRecBufSize/2 - pRecCh->dwInsertPos;
    else          dwToWrite = Cfg.dwRecBufSize - pRecCh->dwInsertPos;
    */
    //+++END+++masked by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
    //+++START+++added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14

    if (bFromBufA) dwToWrite = p->dwSysRecBufSize / 2 - pRecCh->dwInsertPos;
    else          dwToWrite = p->dwSysRecBufSize - pRecCh->dwInsertPos;

    //+++END+++added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14

    if (p->nCodec == GSM &&
            !p->bEnGsmRec &&
            (Cfg.nGsmCodecEnable & 0x1))
    {
        //dwToWrite = pfnCompressBlock(pCh->nAppCh,(char *)pBuf,(char *)pBuf,NULL,NULL,dwToWrite,0);//masked by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
        //+++END+++added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
        dwToWrite = pfnCompressBlock(pCh->nAppCh, (char *)pBuf, (char *)p->puCompressDestBuf, NULL, NULL, dwToWrite, 0,FALSE,FALSE);
        dwToWrite = (p->dwDataLen < dwToWrite) ? p->dwDataLen : dwToWrite;
        pDestBuf = p->puCompressDestBuf;
        //+++START+++added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
    }

    //else if(p->nCodec == MP3)//masked by gaoliang for SC-1100客户要求我方支持MP3预录制/2008/11/7
    else if (p->nCodec == MP3 && !p->bEnMp3Rec)//added by gaoliang for SC-1100客户要求我方支持MP3预录制/2008/11/7
    {
        //masked by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
        //dwToWrite = pfnCompressBlock(pCh->nAppCh,(char *)pBuf,(char *)pBuf,(char *)p->puCompressBuf,&p->cbCompressRemain,dwToWrite,2);
        //+++START+++added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
        pTemp = p->puCompressDestBuf; //added by sh for modifying *.mp3 file header from WAV to ID3,2007-11-6

        if (p->bMp3TimeRec)
        {
            dwToWrite = (p->dwDataLen < dwToWrite) ? p->dwDataLen : dwToWrite;
            p->dwDataLen -= dwToWrite;
            p->dwMp3Sample += dwToWrite;
            dwToWrite = pfnCompressBlock(pCh->nAppCh, (char *)pBuf, (char *)p->puCompressDestBuf, (char *)p->puCompressBuf, &p->cbCompressRemain, dwToWrite, 2,FALSE,FALSE);
            //+++start+++ added by sh for modifying *.mp3 file header from WAV to ID3,2007-11-6

            if (!p->bCheckMp3Frame)
            {
                while (dwToWrite)
                {
                    if ((*pTemp & 0xff) == 0xff) //0xFF
                    {
                        pTemp++;
                        dwToWrite--;

                        if (dwToWrite == 0) break;

                        if ((*pTemp & 0xff) == 0xe2) //0xE2
                        {
                            pTemp++;
                            dwToWrite--;

                            if (dwToWrite == 0) break;

                            //modified by cy begin for sc-5749 2010.12.23
							if(Cfg.nMp3EncodingBitRate == 1)
							{
								if ((*pTemp & 0xff) == 0x18) //0x18
								{
									pTemp++;
									dwToWrite--;

									if (dwToWrite == 0) break;

									if ((*pTemp & 0xff) == 0xc8) //0xC8
									{// possible MP3 frame header
									  p->bCheckMp3Frame = TRUE;
									  pTemp -= 3;
									  dwToWrite += 3;
								 	  break; 
									}
							    }
							}
							else if(Cfg.nMp3EncodingBitRate == 2)
							{
								if ((*pTemp & 0xff) == 0x28) //0x18
								{
									pTemp++;
									dwToWrite--;

									if (dwToWrite == 0) break;

									if ((*pTemp & 0xff) == 0xc8) //0xC8
									 {// possible MP3 frame header
									    p->bCheckMp3Frame = TRUE;
									  pTemp -= 3;
									  dwToWrite += 3;
									  break;
									}
							    }
							}
							else if(Cfg.nMp3EncodingBitRate == 3)
							{
								if ((*pTemp & 0xff) == 0x48) //0x18
								{
									pTemp++;
									dwToWrite--;

									if (dwToWrite == 0) break;

									if ((*pTemp & 0xff) == 0xc8) //0xC8
									 {// possible MP3 frame header
									    p->bCheckMp3Frame = TRUE;
									  pTemp -= 3;
									  dwToWrite += 3;
									  break;
									}
							    }
							}
                            
							//modified by cy end for sc-5749 2010.12.23

                        }
                    }
                    else
                    {
                        pTemp++;
                        dwToWrite--;
                    }
                }
            }

            //+++ end +++ added by sh for modifying *.mp3 file header from WAV to ID3,2007-11-6
            p->dwMp3Sample -= p->cbCompressRemain;
        }
        else
        {
            p->dwMp3Sample += dwToWrite;//added by xxh for soft mp3 rec, 2006.7.18
            dwToWrite = pfnCompressBlock(pCh->nAppCh, (char *)pBuf, (char *)p->puCompressDestBuf, (char *)p->puCompressBuf, &p->cbCompressRemain, dwToWrite, 2,FALSE,FALSE);
            //+++start+++ added by sh for modifying *.mp3 file header from WAV to ID3,2007-11-6

            if (!p->bCheckMp3Frame)
            {
                while (dwToWrite)
                {
                    if ((*pTemp & 0xff) == 0xff) //0xFF
                    {
                        pTemp++;
                        dwToWrite--;

                        if (dwToWrite == 0) break; //added by xxh for mp3 rec bug, 2007.6.22

                        if ((*pTemp & 0xff) == 0xe2) //0xE2
                        { // possible MP3 frame header
                            pTemp++;
                            dwToWrite--;

                            if (dwToWrite == 0) break; //added by xxh for mp3 rec bug, 2007.6.22

                                //modified by cy begin for sc-5749 2010.12.23
							if(Cfg.nMp3EncodingBitRate == 1)
							{
								if ((*pTemp & 0xff) == 0x18) //0x18
								{
									pTemp++;
									dwToWrite--;
									
									if (dwToWrite == 0) break; //added by xxh for mp3 rec bug, 2007.6.22
									
									if ((*pTemp & 0xff) == 0xc8) //0xC8
									{
										p->bCheckMp3Frame = TRUE;
										pTemp -= 3;
										dwToWrite += 3;
										break;
									}
								}
							}
							else if(Cfg.nMp3EncodingBitRate == 2)
							{
								if ((*pTemp & 0xff) == 0x28) //0x18
								{
									pTemp++;
									dwToWrite--;
									
									if (dwToWrite == 0) break; //added by xxh for mp3 rec bug, 2007.6.22
									
									if ((*pTemp & 0xff) == 0xc8) //0xC8
									{
										p->bCheckMp3Frame = TRUE;
										pTemp -= 3;
										dwToWrite += 3;
										break;
									}
								}
							}
							else if(Cfg.nMp3EncodingBitRate == 3)
							{
								if ((*pTemp & 0xff) == 0x48) //0x18
								{
									pTemp++;
									dwToWrite--;
									
									if (dwToWrite == 0) break; //added by xxh for mp3 rec bug, 2007.6.22
									
									if ((*pTemp & 0xff) == 0xc8) //0xC8
									{
										p->bCheckMp3Frame = TRUE;
										pTemp -= 3;
										dwToWrite += 3;
										break;
									}
								}
							}
							//modified by cy end for sc-5749 2010.12.23
 
                        }
                    }
                    else
                    {
                        pTemp++;
                        dwToWrite--;
                    }
                }
            }

            //+++ end +++ added by sh for modifying *.mp3 file header from WAV to ID3,2007-11-6
            p->dwMp3Sample -= p->cbCompressRemain;

            dwToWrite = (p->dwDataLen < dwToWrite) ? p->dwDataLen : dwToWrite;
        }

        //pDestBuf = p->puCompressDestBuf;//masked by sh for modifying *.mp3 file header from WAV to ID3,2007-11-6
        pDestBuf = pTemp;//added by sh for modifying *.mp3 file header from WAV to ID3,2007-11-6

        //+++end+++  added by xxh for time mp3 rec, 2006.8.30
        //+++END+++added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
    }

    //+++START+++added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
    else
    {
        dwToWrite = (p->dwDataLen < dwToWrite) ? p->dwDataLen : dwToWrite;
        //TransDataFormat(pBuf, dwToWrite, p->nTrans);masked by jyp for SC-4865, 在HwDll中进行内部格式转换
        pDestBuf = pBuf;
    }

    //+++END+++added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
    //+++BEGIN+++ modify by xxb, for录音文件句柄多线程保护,2004.07.16
#ifdef OS_MSWIN
    __try
#endif
    {
        EnterCriticalSection(&p->csOpFile);
        //++Start++added by ouyang for rec fail,2003.6.25
        //if(!WriteFile(p->hFile,(const LPBYTE)pBuf,dwToWrite,&dwWritten,NULL))//masked by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14

        if (!WriteFile(p->hFile, (const LPBYTE)pDestBuf, dwToWrite, &dwWritten, NULL))//added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
{
    p->nEndReason = CHECKRECORD_FILE_WRITE_ERROR;
    StopRecToFile(pCh, TRUE);
#ifdef OS_UNIX
        LeaveCriticalSection(&p->csOpFile);
#endif
        return FALSE;
    }

    //++End++added by ouyang for rec fail,2003.6.25

    //masked by ouyang for rec fail,2003.6.25
    //WriteFile(p->hFile,(const LPBYTE)pBuf,dwToWrite,&dwWritten,NULL);

		//+++++mask start+++++++ modified by jyp for SC-2059, 2008.12.03
		/*
		LPRECTOMEMB pfn;
		//masked by gaoliang for SC-1124pVoid=NULL时调用SsmRecToFileB函数几秒后程序崩溃2008/06/12
		//if(p->lpfnRecToMem && p->pV == NULL)
		//added by gaoliang for SC-1124pVoid=NULL时调用SsmRecToFileB函数几秒后程序崩溃2008/06/12
		if(p->lpfnRecToMem && p->SelRecFlag == 0)
			//p->lpfnRecToMem(pCh->nAppCh,pBuf,dwToWrite);//masked by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
			p->lpfnRecToMem(pCh->nAppCh,pDestBuf,dwToWrite);//added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
		//masked by gaoliang for SC-1124pVoid=NULL时调用SsmRecToFileB函数几秒后程序崩溃2008/06/12
		//else if(p->lpfnRecToMem && p->pV != NULL)
		//added by gaoliang for SC-1124pVoid=NULL时调用SsmRecToFileB函数几秒后程序崩溃2008/06/12
		else if(p->lpfnRecToMem && p->SelRecFlag == 1)
		{
			pfn = (LPRECTOMEMB)p->lpfnRecToMem;
			//pfn(pCh->nAppCh,pBuf,dwToWrite,p->pV);//masked by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
			pfn(pCh->nAppCh,pDestBuf,dwToWrite,p->pV);//added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
		}
		*/
		//+++++modified start+++++++ modified by jyp for SC-2059, 2008.12.03
		//Callback_RecToFile(pCh, pBuf,dwToWrite);
		Callback_RecToFile(pCh, pDestBuf,dwToWrite);	//added by jyp for SC-1100客户要求我方支持MP3预录, when add SC-1100
		//+++++modified end+++++++ modified by jyp for SC-2059, 2008.12.03
    //+++START+++masked by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
    /*
    if( p->dwDataLen > dwToWrite)
     p->dwDataLen -= dwToWrite;
    else
    */
    //+++END+++masked by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
    //+++START+++added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
    if (!p->bMp3TimeRec)   //added by xxh for Time mp3 Rec, 2006.8.30
    p->dwDataLen -= dwToWrite;

    if (p->dwDataLen <= 0L) //added by xxh for gsm time, 2003.11.17
        //+++END+++added by gaoliang for SC-1100客户要求我方支持MP3预录制2008/12/14
    {
        p->dwDataLen = 0;
        HwStopRecord(pCh->nBId, pCh->nBCh);

            if (p->nIsWav == 1)
                UpdateWavHead(pCh, TRUE);

            CloseHandle(p->hFile);

            //+++start+++ added by sh for 播放数据长度小于1S声音文件有问题，2007.6.12
#ifdef OS_MSWIN
            //if (p->bDotMp3File)//(*.mp3)
			if(p->bDotMp3File && RecChCfg.wMp3IsOnlyRead)	//added by xxh for SC-2129
                SetFileAttributes(p->szFileName, FILE_ATTRIBUTE_READONLY);

#elif defined(OS_LINUX)
            //if (p->bDotMp3File)//(*.mp3)
	        if(p->bDotMp3File && RecChCfg.wMp3IsOnlyRead)	//added by xxh for SC-2129
                chmod(p->szFileName, 0444);

#endif
            //+++ end +++ added by sh for 播放数据长度小于1S声音文件有问题，2007.6.12

            p->hFile = INVALID_HANDLE_VALUE;

            p->nRecType = REC_NULL;

            pRecCh->bEnPrerecordProc = TRUE; //reopen pre-recoreding flag for REC_CH channel

#ifdef OS_UNIX
            LeaveCriticalSection(&p->csOpFile);

#endif
            return FALSE;
        }
    }

#ifdef OS_MSWIN
    __finally
#endif
    {
        LeaveCriticalSection(&p->csOpFile);
    }//+++END+++ modify by xxb, for录音文件句柄多线程保护,2004.07.16

    return TRUE;
}


//NOTE:
// 1. This function must be executed every Cfg.nSysIntTime ms
void RecChCallProc(PCH_INFO pCh)
{
    PCALL_OP p = &pCh->CallOp;
    PRECMDL_OP pRecCh = &pCh->RecMdlOp;
    PRINGCHK_OP pRing = &pCh->RingChkOp;
	PRXMF_OP pRxMf = &pCh->RxMFOp;//add by cy for sc-5976 at 2011-3-15

    switch (p->wCallStep)
    {
    case S_CALL_OFFLINE:      //REC_CH only
        p->dwTimeCnt++;

        if (pRecCh->wChState == S_RECCH_HANGUP)
        {
            p->dwTimeCnt = 0L;
            //p->wCallStep = S_CALL_STANDBY;
            ChannelToNextStep(pCh, S_CALL_STANDBY);
        }

        break;

    case S_CALL_STANDBY:
        p->dwTimeCnt++;

        if (pRecCh->wChState == S_RECCH_PICKUP)
        {
            ClearVocF1Flag(pCh);
            ClearVocF2Flag(pCh);

            if (pCh->bEnOpTA)
            {
                ClearToneAnalyzeResult(pCh);
                StartToneAnalyze(pCh, NULL);
            }

            if (pRing->bCallerIdStyle == FSK_CALLERID
                    && pCh->nBoardModel != SSM_ATP_24A_PCI)
            {
                EnableRxDtmf(pCh, TRUE);
            }

            p->dwTimeCnt = 0L;

            //p->wCallStep = S_CALL_PICKUPED;
            ChannelToNextStep(pCh, S_CALL_PICKUPED);
        }
        else if (pRecCh->wChState == S_RECCH_OFFLINE)
        {
            //p->wCallStep = S_CALL_ANALOG_CLEAR;
            ChannelToNextStep(pCh, S_CALL_ANALOG_CLEAR);
        }
        else if (pRing->wRingCnt > 0) //SC-4111 modify by pgy ,录音通道在监控到一声振铃即进入振铃状态，为监控需要！
        {
            p->dwTimeCnt = 0L;
            //p->wCallStep = S_CALL_RINGING;
            ChannelToNextStep(pCh, S_CALL_RINGING);
        }

        break;

    case S_CALL_PICKUPED:
        p->dwTimeCnt++;

        if (pRecCh->bEnSsmOpPrerecord && pRecCh->bEnPrerecordProc)
        {
            if (!pRecCh->bIsPrerecording)
            {
                if ((pRecCh->nPrerecordMode == PRERECORD_ONSOUND && pCh->BargeInOp.bFiltedBargeIn) ||
                        pRecCh->nPrerecordMode == PRERECORD_ALWAYS)
                {
                    StartPreRecordToMem(pCh);
                    pRecCh->bIsPrerecording = TRUE;
                }
            }
            else if (pRecCh->nPrerecordMode == PRERECORD_ONSOUND && pCh->BargeInOp.bIsNoSound)
            {
                if (pCh->RecOp.nChListenedRec < 0)  // appended by cqb for 031223 : 修复8B卡无总线跨卡监听时循环放音BUG , 2003.12.26
                    HwStopRecord(pCh->nBId, pCh->nBCh);

                pRecCh->bIsPrerecording = FALSE;
            }
        }

        if (pRecCh->wChState == S_RECCH_OFFLINE || pRecCh->wChState == S_RECCH_HANGUP)
        {
            if (pRecCh->bEnSsmOpPrerecord && pRecCh->bEnPrerecordProc && pRecCh->bIsPrerecording)
            {
                if (pCh->RecOp.nChListenedRec < 0)  // appended by cqb for 031223 : 修复8B卡无总线跨卡监听时循环放音BUG , 2003.12.26
                    HwStopRecord(pCh->nBId, pCh->nBCh);

                pRecCh->bIsPrerecording = FALSE;
            }

            //p->wCallStep = S_CALL_ANALOG_CLEAR;
            ChannelToNextStep(pCh, S_CALL_ANALOG_CLEAR);
        }

        break;

    case S_CALL_RINGING:
        p->dwTimeCnt++;

        if (pRecCh->wChState == S_RECCH_OFFLINE)     p->wCallStep = S_CALL_ANALOG_CLEAR;
        else if (pRecCh->wChState == S_RECCH_PICKUP)
        {
            ClearVocF1Flag(pCh);
            ClearVocF2Flag(pCh);

            if (pCh->bEnOpTA)
            {
                ClearToneAnalyzeResult(pCh);
                StartToneAnalyze(pCh, NULL);
            }

            if (pRing->bCallerIdStyle == FSK_CALLERID
                    && pCh->nBoardModel != SSM_ATP_24A_PCI)
            {
                EnableRxDtmf(pCh, TRUE);
            }

            p->dwTimeCnt = 0L;

            //p->wCallStep = S_CALL_PICKUPED;
            ChannelToNextStep(pCh, S_CALL_PICKUPED);
        }
        else if (pRing->wRingCnt == 0)
        {
            p->dwTimeCnt = 0L;
            //p->wCallStep = S_CALL_STANDBY;
            ChannelToNextStep(pCh, S_CALL_STANDBY);
        }

        break;

    case S_CALL_ANALOG_CLEAR:
        CancelWaitDtmf(pCh);  //appended by cxg for XXXWaitDtmf, 10.08,2001
        StartRingDetect(pCh);
        ClearRxDtmfBuf(pCh);

		//add by cy for sc-5976 at 2011-3-15 begin
		pRxMf->wOut = pRxMf->wIn;
		//add by cy for sc-5976 at 2011-3-15 end
		
        if (pRing->bCallerIdStyle == FSK_CALLERID
                && pCh->nBoardModel != SSM_ATP_24A_PCI)
        {
            EnableRxDtmf(pCh, FALSE);
        }

        if (!(pCh->nHwChType == REC_CH && pCh->ucEnableIdleChTA)) //added by xxh for 上海复原 录音功能, 2005.10.17
        {
            ClearToneAnalyzeResult(pCh);

            if (pCh->bEnOpTA) CloseToneAnalyze(pCh, NULL);
        }

        if (Cfg.bAutoClearCallerIdBufOnHangup)
        {
            ClearCallerId(pCh);
            ClearCallerIdEx(pCh);
        }

        p->dwTimeCnt = 0L;

        if (pRecCh->wChState == S_RECCH_OFFLINE)
        {
            //p->wCallStep = S_CALL_OFFLINE;
            ChannelToNextStep(pCh, S_CALL_OFFLINE);
        }
        else if (pRecCh->wChState == S_RECCH_HANGUP)
        {
            //p->wCallStep = S_CALL_STANDBY;
            ChannelToNextStep(pCh, S_CALL_STANDBY);
        }

        break;
    }// end of switch(p->wCallStep)
}




//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@ API: RECORD MODULE @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

//++++START++++ appended by cxg,02.20,2002 for API-DEBUG
//RETURN:
// -1:  error occured
// 0:  ADC-operation is not supported on specified channel
// 1:  ADC-operation is supported on specified channel
int WINAPI SsmQueryOpADC(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmQueryOpADC(%d): ", ch);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    int nResult = (int) QueryOpADC(pCh, FALSE);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmQueryOpADC!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmQueryOpADC = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

#endif
    return nResult;
}

//++++END++++ appended by cxg,02.20,2002 for API-DEBUG


//RETURN:
// -1:  error occured
// >=0: voltage on line(V)
int WINAPI SsmGetLineVoltage(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmGetLineVoltage(%d): ", ch);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpADC(pCh, TRUE)) return -1;

// return (int) GetAdcVoltage(pCh);  // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nResult = (int)(pCh->RecMdlOp.wCurVabs / 2);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetLineVoltage!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetLineVoltage = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

#endif
    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

//RETURN:
// -1:  error occured
// >=0: voltage on line(V)
DWORD WINAPI GetLevel(DWORD ch)
{
// return (DWORD) SsmGetLineVoltage((int)ch); // masked by cxg,02.20,2002 for API-DEBUG

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> GetLevel(%ld): ", ch);
    }

#endif
    if (!SsmApiIsOpen()) return 0L;

    if (!ValidateAppCh((int)ch)) return 0L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpADC(pCh, TRUE)) return 0L;

    DWORD dwResult = (DWORD)(pCh->RecMdlOp.wCurVabs / 2);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->dw8A8U_GetLevel!=dwResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->dw8A8U_GetLevel = dwResult;
        APIDEBUG_RETURN_LONG(dwResult);
    }

#endif
    return dwResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

//RETURN:
// -1:  error occured
//  >=0: line-voltage to determine if hangup/pickup is detected for REC_CH
int WINAPI SsmGetDtrmLineVoltage(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmGetDtrmLineVoltage(%d): ", ch);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh((int)ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpADC(pCh, TRUE)) return -1;

// return GetIsHangupDtrmVoltage(pCh);  // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nResult = (int) GetIsHangupDtrmVoltage(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetDtrmLineVoltage!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetDtrmLineVoltage = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

#endif
    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

//RETURN:
// -1:  error occured
//  0:  operation succeeds
int WINAPI SsmSetDtrmLineVoltage(int ch, WORD wDtrmValtage)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmSetDtrmLineVoltage(%d, %d): ", ch, wDtrmValtage);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpADC(pCh, TRUE)) return -1;

    SetIsHangupDtrmVoltage(pCh, wDtrmValtage);

    APIDEBUG_RETURN_OK   // appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}

void WINAPI SetJudge(DWORD ch, DWORD Judge)
{
// SsmSetDtrmLineVoltage((int)ch, (WORD)Judge);  // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SetJudge(%ld, %ld): ", ch, Judge);
    }

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh((int)ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpADC(pCh, TRUE)) return;

    SetIsHangupDtrmVoltage(pCh, (WORD)Judge);

    APIDEBUG_RETURN_OK
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}


//RETURN:
// 1: pickup detected
// 0: hangup detected
//NOTE:
// This function is for compatibility with PCM4/PCM8 board driver and can only used
// for REC_CH channel
DWORD WINAPI DetectPickUp(DWORD ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> DetectPickUp(%ld): ", ch);
    }

#endif
    if (!SsmApiIsOpen()) return 0L;

    if (!ValidateAppCh((int)ch)) return 0L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    /* // masked by cxg,02.20,2002 for API-DEBUG
     //RETURN of GetChState()
     // 0: standby(hangup) state
     // 1: pickuped state
     // 2: ringing state, waiting pickup
     // 3: talking state
     // 4: waiting for dial tone state
     // 5: dialing state
     // 6: waiting for dial result state
     // 7: pending state
     // 8: off-line state(REC_CH only)
     switch(GetChState(pCh))
     {
     case 0:
     case 2:
      return 0L;

     default:
      return 1L;
     }
     return 0L;
    */
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    DWORD dwResult;

    if (pCh->CallOp.wCallStep == S_CALL_PICKUPED) dwResult = 1L;
    else                                         dwResult = 0L;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->dw8A8U_DetectPickUp!=dwResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->dw8A8U_DetectPickUp = dwResult;
        APIDEBUG_RETURN_LONG(dwResult);
    }

#endif
    return dwResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

//RETURN:
// 1: off-line detected
// 0: on-line detected
//NOTE:
// This function is for compatibility with PCM4/PCM8 board driver and can only used
// for REC_CH channel
DWORD WINAPI DetectEmpty(DWORD ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> DetectEmpty(%ld): ", ch);
    }

#endif
    if (!SsmApiIsOpen()) return 1L;

    if (!ValidateAppCh((int)ch)) return 1L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    /* // masked by cxg,02.20,2002 for API-DEBUG
     //RETURN of GetChState()
     // 0: standby(hangup) state
     // 1: pickuped state
     // 2: ringing state, waiting pickup
     // 3: talking state
     // 4: waiting for dial tone state
     // 5: dialing state
     // 6: waiting for dial result state
     // 7: pending state
     // 8: off-line state(REC_CH only)
     if(GetChState(pCh) == 8) return 1L;
     return 0L;
    */
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    DWORD dwResult;

    if (pCh->CallOp.wCallStep == S_CALL_OFFLINE) dwResult = 1L;
    else                                        dwResult = 0L;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->dw8A8U_DetectEmpty!=dwResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->dw8A8U_DetectEmpty = dwResult;
        APIDEBUG_RETURN_LONG(dwResult);
    }

#endif
    return dwResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

//NOTE:
// This function is for compatibility with PCM4/PCM8 board driver and can only used
// for REC_CH channel
void WINAPI SetSoundJudgeLevel(DWORD ch, DWORD level)
{
    BOOL bResult;
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SetSoundJudgeLevel(%ld, %ld): ", ch, level);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh((int)ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpBargeIn(pCh, TRUE)) return;

    int nBargeInSens;

    //                0  1  2 3 4 5 6 7
    int LevelTab[8] = {14, 12, 10, 8, 6, 4, 2, 0};

    if (level >= 8L) nBargeInSens = 0;
    else            nBargeInSens = LevelTab[level];

    //bResult = SetBargeInSens(pCh, nBargeInSens, &csThreadLock);
    bResult = SetBargeInSens(pCh, nBargeInSens); //add by wangjiang for Ver4.0 2003.5.20

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (!bResult) DVApiShowError(ch);
        else         DVApiShowOK(ch);
    }

#endif
}

//NOTE:
// This function is for compatibility with PCM4/PCM8 board driver and can only used
// for REC_CH channel
DWORD WINAPI GetSoundJudgeLevel(DWORD ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SetSoundJudgeLevel(%ld): ", ch);
    }

#endif
    if (!SsmApiIsOpen()) return 0L;

    if (!ValidateAppCh((int)ch)) return 0L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpBargeIn(pCh, TRUE)) return 0L;

    /* // masked by cxg,02.20,2002 for API-DEBUG
     switch(GetBargeInSens(pCh))
     {
     case 15: case 14: return 0L;
     case 13: case 12: return 1L;
     case 11: case 10: return 2L;
     case  9: case  8: return 3L;
     case  7: case  6: return 4L;
     case  5: case  4: return 5L;
     case  3: case  2: return 6L;
     case  1: case  0: return 7L;
     }
     return 0L;
    */
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    DWORD dwResult;

    switch (GetBargeInSens(pCh))
    {
    case 15:
    case 14: dwResult = 0L; break;
    case 13:
    case 12: dwResult = 1L; break;
    case 11:
    case 10: dwResult = 2L; break;
    case  9:
    case  8: dwResult = 3L; break;
    case  7:
    case  6: dwResult = 4L; break;
    case  5:
    case  4: dwResult = 5L; break;
    case  3:
    case  2: dwResult = 6L; break;
    case  1:
    case  0: dwResult = 7L; break;
    }

    APIDEBUG_RETURN_LONG(dwResult);

    return dwResult;
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}


int WINAPI SsmQueryOpMicGain(int ch)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmQueryOpMicGain(%d): ", ch);
    }

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    int nResult = (int) QueryOpMicGain(pCh, FALSE);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmQueryOpMicGain!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmQueryOpMicGain = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

#endif

    return nResult;
}

//PARAMETERS:
// nGain: =1: high gain(20DB); =0: normal gain
int WINAPI SsmSetMicGain(int ch, int nGain)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmSetMicGain(%d, %d): ", ch, nGain);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpMicGain(pCh, TRUE)) return -1;

    if (!SetMicGain(pCh, nGain))
    {
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }

    APIDEBUG_RETURN_OK

    return 0;
}

int WINAPI SsmGetMicGain(int ch)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmSetMicGain(%d): ", ch);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpMicGain(pCh, TRUE)) return -1;

    int nResult = (int) GetMicGain(pCh);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg && pCh->nSsmGetMicGain != nResult)
    {
        pCh->nSsmGetMicGain = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

#endif
    return nResult;
}



//PARAMETERS:
// bEnable: =FALSE/TRUE: disable/enable pre-record operation
// nMode:  =0/1: start pre-record on sound/always
// wInsertTime: //time in ms to insert pre-recorded data to file.
//RETURN:
// -1:  error occured
// 0:  operation succeeds
int WINAPI SsmSetPrerecord(int ch, BOOL bEnable, int nMode, WORD wInsertTime, int nFormat)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmSetPrerecord(%d, %d, %d, %d, %d): ",
                 ch, (int)bEnable, nMode, wInsertTime, nFormat);
    }

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1;

//eturn SetPrerecord(pCh, bEnable, nMode, wInsertTime, nFormat);  // masked by cxg,02.20,2002 for API-DEBUG
    //+++start+++ added by lgj for Support G729A, 2006.11.13
    if (G729A_EX == nFormat)
    {
        nFormat = G729A;
    }

    //+++ end +++ added by lgj for Support G729A, 2006.11.13

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nResult = (int) SetPrerecord(pCh, bEnable, nMode, wInsertTime, nFormat);

    if (nResult == -1)
    {
        APIDEBUG_APPEND_ERRMSG
    }
    else
    {
        APIDEBUG_RETURN_OK
    }

    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

//RETURN:
// -1:  error occured
// =0:  pre-recording operation is disabled
// =1:  pre-recording operation is enabled, and pnFormat is the returned format
int WINAPI SsmGetPrerecordState(int ch, int* pnMode, PWORD pwInsertTime, int* pnFormat)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetPrerecordState(%d, 0x%08lx, 0x%08lx, 0x%08lx): ", ch, (unsigned long)pnMode, (unsigned long)pwInsertTime, (unsigned long)pnFormat);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1;

// return (int) GetPrerecordState(pCh, pnMode, pwInsertTime, pnFormat);  // masked by cxg,02.20,2002 for API-DEBUG

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nResult = (int) GetPrerecordState(pCh, pnMode, pwInsertTime, pnFormat);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return=%d:  Mode=%d, InsertTime=%d, Format=%d", nResult, *pnMode, *pwInsertTime, *pnFormat);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

//++++START++++ appended by cxg for 陶向东,2001.11.02

//RETURN:
// -1:  error occured
// 0:  operation succeeds
int WINAPI SsmSetIgnoreLineVoltage(int ch, BOOL bEnable)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmSetIgnoreLineVoltage(%d, %d): ", ch, (int)bEnable);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1;

    //++++START++++ appended by cqb BUG : 调用SsmSetIgnoreLineVoltage函数设置不需要忽略电压检测时，还是把电压值置为0 , 2003/12/26
    if (bEnable)
        pCh->RecMdlOp.wCurVabs     = 0;

    //++++END++++ appended by cqb BUG : 调用SsmSetIgnoreLineVoltage函数设置不需要忽略电压检测时，还是把电压值置为0 , 2003/12/26

    pCh->RecMdlOp.bIgnoreRecChVoltage = bEnable;

    HwSetIgnoreLineVoltage(pAppCh[ch].nBId , pAppCh[ch].nBCh , bEnable); // added by cqb for 031124 : 传是否忽略电压检测到SYS层 , 2003.11.24

    APIDEBUG_RETURN_OK   // appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}

//RETURN:
// -1:  error occured
// =0:  ignore-line-voltage is disabled
// =1:  ignore-line-voltage is enabled
int WINAPI SsmGetIgnoreLineVoltage(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmGetIgnoreLineVoltage(%d): ", ch);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1;

// return (int) (pCh->RecMdlOp.bIgnoreRecChVoltage);  // masked by cxg,02.20,2002 for API-DEBUG

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nResult = (int)(pCh->RecMdlOp.bIgnoreRecChVoltage);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetIgnoreLineVoltage!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetIgnoreLineVoltage = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

#endif
    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

//++++END++++ appended by cxg for 陶向东,2001.11.02


//RETURN:
// -1:  error occured
// =0:  not analog to rec
// =1:  is analog to rec
int WINAPI SsmGetIsAnalogToRec(int ch)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch;
        wsprintf(szDbgApi, "<API> SsmGetIsAnalogToRec(%d): ", ch);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpRec(pCh)) return -1;


    int nResult = (int)(pCh->bIsAnalogToRec);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg )
    {
        APIDEBUG_RETURN_INT(nResult);
    }

#endif
    return nResult;
}

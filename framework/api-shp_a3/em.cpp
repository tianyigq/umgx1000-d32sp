//
//Copyright @2005, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：em.cpp
//摘    要：支持广州亿景EM中继通道
//作    者：李春良
//日    期：2005年07月

//*******************************************************************************
//修改记录：

//*******************************************************************************


#include "platform/compat.h"

#if defined(OS_MSWIN)
#include <windows.h>
#include <conio.h>
#include <stdio.h>
#endif

#define _EM_CPP
#include "shssm.h"
#include "hwdll.h"
#include "em.h"

void EMToStep(PCH_INFO pCh, int nNewStep)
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

		pCh->BargeInOp.bIsNoSound=FALSE;
	    pCh->BargeInOp.dwNoSoundCnt=0L;

        if (NO_EVENT != nEventWorkMode)
        {
            EventFilter(E_CHG_ChState, pCh->nAppCh, dw);
        }
    }
    //+++END+++added by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008/07/04
    //+++START+++masked by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008/07/04
    /*
    dw <<= 16;
    p->dwTimeCnt = 0L;
    p->wCallStep = nNewStep;

    dw |= p->wCallStep;
    if (NO_EVENT != nEventWorkMode)
    {
     EventFilter(E_CHG_ChState, pCh->nAppCh, dw);
    }
    */
    //+++END+++masked by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008/07/04
}

BOOL EMCallProc(PCH_INFO pCh, int nEvent)
{
    PCALL_OP p = &pCh->CallOp;
    PRINGCHK_OP pRing = &pCh->RingChkOp;
    int i = 0;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "EM DbgInfo: Evt=%d  ch=%d  step=%d", nEvent, pCh->nAppCh, p->wCallStep);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(pCh->nAppCh, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif

    switch (nEvent)
    {
    case E_TIMER_8MS:
        p->dwTimeCnt++;
        pCh->dwEmPickTime++;

        if (pCh->dwEmPickTime > 65)
        {
            pCh->dwEmPickTime = 65;
        }

        switch (p->wCallStep)
        {
        case S_CALL_EM_TXPHONUM:

            if (pCh->dwEmPickTime > 64)
            {
                if (!pCh->bWriteAutoDialBufFlag)
                {
                    WriteTxDtmfBuf(pCh, p->szAutoDialBuf);  //将号码写入AutoDialBuf
                    pCh->bWriteAutoDialBufFlag = TRUE;
                }

                if (ChkTxDtmf(pCh))
                {
                    EMToStep(pCh, S_CALL_WAIT_REMOTE_PICKUP); //等待被叫应答
                }
            }

            break;
        }

        break;

    case E_EM_CAS00:

        switch (p->wCallStep)
        {
        case S_CALL_PICKUPED:
        case S_CALL_EM_TXPHONUM:
        case S_CALL_WAIT_REMOTE_PICKUP: //等待
        case S_CALL_EM_WaitIdleCAS:    //等待示闲
        case S_CALL_RINGING:
            EMToStep(pCh, S_CALL_STANDBY);
            break;

        case S_CALL_TALKING:
            p->nPendingReason = EM_REMOTE_HANGUP;
            EMToStep(pCh, S_CALL_PENDING); //对方拆线
            break;
        }

        break;

    case E_EM_CAS01:
        break;

    case E_EM_CAS10:

        switch (p->wCallStep)
        {
        case S_CALL_STANDBY:  //本端空闲，对端摘机
            ClearRxDtmfBuf(pCh);
            EMToStep(pCh, S_CALL_RINGING);
            break;

        case S_CALL_PICKUPED:           //摘机
        case S_CALL_EM_TXPHONUM:    //拨号
        case S_CALL_WAIT_REMOTE_PICKUP: //等待被叫应答
            EMToStep(pCh, S_CALL_TALKING);
            break;
        }

        break;

    case E_EM_CAS11:
        p->nPendingReason = EM_CH_ERROR; //通道故障
        EMToStep(pCh, S_CALL_EM_WaitIdleCAS);
        break;

    case E_APP_PICKUP:

        switch (p->wCallStep)
        {
        case S_CALL_STANDBY:
            ClearRxDtmfBuf(pCh);
            EMToStep(pCh, S_CALL_PICKUPED);
            EMSendCAS(pCh, 0x08);
            pCh->dwEmPickTime = 0;
            break;

        case S_CALL_RINGING:
            EMToStep(pCh, S_CALL_TALKING);
            EMSendCAS(pCh, 0x08);
            break;
        }

        break;

    case E_APP_HANGUP:

        switch (p->wCallStep)
        {
        case S_CALL_PICKUPED:  //摘机
        case S_CALL_EM_TXPHONUM: //正在拨号
        case S_CALL_WAIT_REMOTE_PICKUP: //等待对端应答
        case S_CALL_PENDING:  //挂起
        case S_CALL_STANDBY:
        case S_CALL_RINGING:
            ClearRxDtmfBuf(pCh);
            EMToStep(pCh, S_CALL_STANDBY);
            EMSendCAS(pCh, 0);
            break;

        case S_CALL_TALKING:  //通话
            ClearRxDtmfBuf(pCh);
            EMToStep(pCh, S_CALL_EM_WaitIdleCAS);
            EMSendCAS(pCh, 0);
            break;
        }

        break;

    case E_APP_AUTODIAL:    // 应用程序：    自动拨号命令

        switch (p->wCallStep)
        {
        case S_CALL_PICKUPED:
            SetAutoDialResult(pCh, DIAL_DIALING);
            pCh->bWriteAutoDialBufFlag = FALSE;
            EMToStep(pCh, S_CALL_EM_TXPHONUM);
            break;
        }

        break;
    }

	pCh->BargeInOp.bIsNoSound=FALSE;
	pCh->BargeInOp.dwNoSoundCnt=0L;
    return TRUE;
}

void CB_OnSysCmd(PCH_INFO pCh, UCHAR ucCmd, PUCHAR pucData)
{
    switch (ucCmd)
    {
    case SYS_CB_CAS:
        //接收SYS传上来的CAS
        pCh->ucEMCas = pucData[0];

        switch ((pCh->ucEMCas >> 2) & 0x03)
        {
        case 0:
            EMCallProc(pCh, E_EM_CAS00);
            break;

        case 1:
            EMCallProc(pCh, E_EM_CAS01);
            break;

        case 2:
            EMCallProc(pCh, E_EM_CAS10);
            break;

        case 3:
            EMCallProc(pCh, E_EM_CAS11);
            break;
        }

        if (NO_EVENT != nEventWorkMode) //added by xxb,for 事件驱动,2004.05.14
        {
            EventFilter(E_RCV_CAS, pCh->nAppCh, pCh->ucEMCas);
        }

        break;

    default:
        break;
    }
}

void CbCh_OnSysCmd(PCH_INFO pCh, UCHAR ucCmd, WORD wCbChStatus)
{

    pCh->wCbChStatus = wCbChStatus;

    if (NO_EVENT != nEventWorkMode)
    {
        EventFilter(E_CHG_CbChStatus, pCh->nAppCh, pCh->wCbChStatus);
    }
}

BOOL EMPickup(PCH_INFO pCh)
{
    BOOL bResult;
    EnterCriticalSection(&csThreadLock);
    bResult = EMCallProc(pCh, E_APP_PICKUP);
    LeaveCriticalSection(&csThreadLock);
    return bResult;
}

BOOL EMHangup(PCH_INFO pCh)
{
    BOOL bResult;
    EnterCriticalSection(&csThreadLock);
    bResult = EMCallProc(pCh, E_APP_HANGUP);
    LeaveCriticalSection(&csThreadLock);
    return bResult;
}


void EMSendCAS(PCH_INFO pCh, BYTE btCas)
{
    HwSendMsgToSys(DLLCMD_EMSENDCAS,
                   pCh->nBId,
                   pCh->nBCh,
                   sizeof(UCHAR),
                   &btCas,
                   NULL);
}

void EMInitCallProc(PCH_INFO pCh, BOOL bFirstTime)
{
    PCALL_OP p = &pCh->CallOp;
    EnableRxDtmf(pCh, TRUE); //始终接收DTMF
    ClearRxDtmfBuf(pCh);
    pCh->ucEMCas = 0x0f;
    p->wCallStep = S_CALL_EM_WaitIdleCAS;
    //p->wCallStep = S_CALL_STANDBY;
    return;
}

int EMAutoDial(PCH_INFO pCh, LPCSTR szPhoNum)
{
    PCALL_OP p = &pCh->CallOp;

    if (p->wCallStep != S_CALL_PICKUPED)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation disabled when not pickuped! ch=%d", pCh->nAppCh);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return -1;
    }

    EnterCriticalSection(&csThreadLock);

    strcpy(p->szAutoDialBuf, szPhoNum);
    EMCallProc(pCh, E_APP_AUTODIAL);

    LeaveCriticalSection(&csThreadLock);
    return 0;
}

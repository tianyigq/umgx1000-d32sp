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
#include "pcm.h"
#include "MCMMN/Ss7Msu.h"

#include "tup.h"
#include "Isup.h" //added by ouyang for isup,2003.9.20

//extern BOOL ValidateMtp3Usable(); // masked by cxg for multi-DPC,2002.04.02

extern BOOL bOpenIsupApi;//added by ouyang for isup,2003.9.20

extern BOOL ValidatePcmNo(int nPcmNo);
#define  HW_HALF_BUFSIZE  800

extern BOOL QueryOpGetCallerId(PCH_INFO pCh, BOOL bShowErrMsg);


//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@ INITIALIZATION OPERATION  @@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//RETURN:
// -2:  Driver already loaded
// -1:  operation failed because error occured
//  0:  initialization succeeds
int WINAPI ShgStart(LPSTR lpSsmCfgFileName)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    // Cfg.bApiDbg has not been initialized right now
    wsprintf(szDbgApi, "<API> ShgStart(\"%s\"): ", lpSsmCfgFileName);

    if (IsSsmLoaded())
    {
        //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
        wsprintf(szDbgApi0, "return=ERROR: SHP_A3.DLL already loaded");
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
        //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
        return -2;
    }

    OpenSsmApi(FALSE);

    if (!StartSsm(lpSsmCfgFileName))
    {
        //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
        wsprintf(szDbgApi0, "return=ERROR: %s", szSsmErrMsg);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
        //++++END++++ appended by cxg,02.20,2002 for API-DEBUG

        return -1;
    }

    SetSsmLoadedFlag(TRUE);

    OpenSsmApi(TRUE);

    if (Cfg.bApiDbg) DVApiShowOK();


    return 0;
}

int WINAPI ShgClose()
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgClose( ): ");

    if (!IsSsmLoaded())
    {
        if (Cfg.bApiDbg) //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
        {
            strcat(szDbgApi, "return=ERROR: SHP_A3.DLL not loaded");
            //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
            OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
        }    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG

        return 1;
    }

    if (!bOpenSsmAPI)
    {
        if (Cfg.bApiDbg) //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
        {
            strcat(szDbgApi, "return=ERROR: SHP_A3.DLL not loaded");
            //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
            OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
        }    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG

        return 1;
    }

    OpenSsmApi(FALSE);

    CloseSsm();
    SetSsmLoadedFlag(FALSE);
#ifdef OS_UNIX
    // Appended by zgy in 11.30.2001 // begin
    rm_shm(); // remove share memory
    // Appended by zgy in 11.30.2001 // end
#endif

    if (Cfg.bApiDbg) DVApiShowOK();

    return 1;
}


void WINAPI ShgGetLastErrMsg(LPSTR szErrMsgBuf)
{
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgGetLastErrMsg(0x%08lx): ", (unsigned long)szErrMsgBuf); // appended by cxg,02.20,2002 for API-DEBUG

    GetLastErrMsg(szErrMsgBuf);

    if (Cfg.bApiDbg) DVApiShowOK();
}

char *WINAPI ShgGetLastErrMsgA(void)
{
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgGetLastErrMsgA(): "); // appended by cxg,02.20,2002 for API-DEBUG

    if (Cfg.bApiDbg) DVApiShowOK();

    return szSsmErrMsg;
}

//RETURN:
// 1: API not open to application yet
// 2: Invalid channel number
// 3: Operation not supported by hardware channel
// 4: Index operation is unusable
// 5: Invalid bus channel number
// 6: Operation not open to application yet

int WINAPI ShgGetLastErrCode()
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgGetLastErrCode( ): ");

    return (int) GetErrCode();
}





//RETURN:
// -1:  error occured
// >=0: maximum channels in system
int WINAPI ShgGetMaxCh(void)
{
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgGetMaxCh( ): ");

    if (SsmApiIsOpen() == FALSE) return -1;

    static int nSsmGetMaxCh = -100;

    if (Cfg.bApiDbg && nSsmGetMaxCh != Cfg.nMaxAppCh)
    {
        nSsmGetMaxCh = Cfg.nMaxAppCh;
        DVApiShowINT(nSsmGetMaxCh);
    }

    return Cfg.nMaxAppCh;
}





//RETURN:
// -1:  error occured.
// >=0: length of received caller ID string
int WINAPI ShgGetCallerId(int ch, LPSTR szCallerId)
{
    int nResult; //add by wangjiang 2002.5.18

    // appended by cxg,02.20,2002 for API-DEBUG

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgGetCallerId(%d, 0x%08lx): ", ch, (unsigned long)szCallerId);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpGetCallerId(pCh, TRUE)) return -1;

    nResult = (int) FetchCallerId(pCh, szCallerId); //add by wangjiang 2002.5.18

    if (Cfg.bApiDbg && pCh->nSsmGetCallerId != nResult)
    {
        pCh->nSsmGetCallerId = nResult;

        if (Cfg.bApiDbg)
        {
            if (nResult > 0) wsprintf(szDbgApi0, "return=%d:  CallerId=%s", nResult, szCallerId);
            else            wsprintf(szDbgApi0, "return=%d", nResult);

            strcat(szDbgApi, szDbgApi0);

            //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
            OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
        }
    }

    return nResult;

//++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

char* WINAPI ShgGetCallerIdA(int ch)
{
    int nResult; //add by wangjiang 2002.5.18

    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG

    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgGetCallerIdA(%d): ", ch);

    if (!SsmApiIsOpen()) return NULL;

    if (!ValidateAppCh(ch)) return NULL;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;

    if (!QueryOpGetCallerId(pCh, TRUE)) return NULL;

    p->szRxCallerIdBuf[p->nRxCallerIdLen] = '\0';

    nResult = p->nRxCallerIdLen;

    if (Cfg.bApiDbg && pCh->nSsmGetCallerId != nResult)
    {
        pCh->nSsmGetCallerId = nResult;

        if (Cfg.bApiDbg)
        {
            if (nResult > 0) wsprintf(szDbgApi0, "return=%d:  CallerId=%s", nResult, p->szRxCallerIdBuf);
            else            wsprintf(szDbgApi0, "return=%d", nResult);

            strcat(szDbgApi, szDbgApi0);

            //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
            OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
        }
    }

    return p->szRxCallerIdBuf;

//++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}


//RETURN:
// -1:  error occured.
// =0: length of received caller ID string
int WINAPI ShgClearCallerId(int ch)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgClearCallerId(%d): ", ch);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpGetCallerId(pCh, TRUE)) return -1;

    ClearCallerId(pCh);

    if (Cfg.bApiDbg) DVApiShowOK();

    return 0;
}



//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@ CALL OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

//*************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*************************************************************************
int WINAPI ShgPickup(int ch)
{
    BOOL bResult = FALSE;

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgPickup(%d): ", ch);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case TUP_CH:

        if (!TupApiIsOpen()) return -1;

        //bResult = TupPickup(pCh);
        if (-1 == pCh->wCicIndex) return -1;

        bResult = TupPickup(TupCfg.pCicInfo + pCh->wCicIndex);

        break;

        //++Start++added by ouyang for isup,2003.9.20
    case ISUP_CH:
        if (-1 == pCh->wCicIndex) return -1;

        bResult = IsupPickup(IsupCfg.pCicInfo + pCh->wCicIndex);

        break;

        //++Start++added by ouyang for isup,2003.9.20

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;

        wsprintf(szSsmErrMsg, "Error: Operation not supported! ch=%d", pCh->nAppCh);

        break;
    }

    if (Cfg.bApiDbg)
    {
        if (bResult) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
        else        DVApiShowError(ch);
    }

    return bResult ? 0 : -1;
}


//*************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*************************************************************************
int WINAPI ShgHangup(int ch)
{
    BOOL bResult = FALSE;

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgHangup(%d): ", ch);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case TUP_CH:

        if (!TupApiIsOpen()) return -1;

        //bResult = TupHangup(pCh);
        if (0xffff == pCh->wCicIndex) return -1;

        bResult = TupHangup(TupCfg.pCicInfo + pCh->wCicIndex);

        break;

        //++Start++added by ouyang for isup,2003.9.20
    case ISUP_CH:
        if (-1 == pCh->wCicIndex) return -1;

        bResult = IsupHangup(IsupCfg.pCicInfo + pCh->wCicIndex);

        break;

        //++End++added by ouyang for isup,2003.9.20

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;

        wsprintf(szSsmErrMsg, "Error: Operation not supported! ch=%d", pCh->nAppCh);

        break;
    }

    if (Cfg.bApiDbg)
    {
        if (bResult) DVApiShowOK(ch);
        else        DVApiShowError(ch);

    }

    return bResult ? 0 : -1;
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
    int nResult; //changed position by wangjiang 2002.4.2

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgSearchIdleCallOutCh(%d, %ld): ", wSearchMode, dwPrecedence);

    if (!SsmApiIsOpen()) return -1;

    //++START++ appended by cxg, 2002.08.12
    if (//++++START++++ appended by cqb for 031024 : 指定信令链路组搜索空闲通道 , 2003.10.30
        (wSearchMode&0x80) && bOpenIsupApi && (nResult = IsupSearchIdleCalloutCh(1 , dwPrecedence)) != -1 ||  // search Idle ch in ISUP Callout channel of LinkSet
        (wSearchMode & 0x40) && bOpenTupApi  && (nResult = TupSearchIdleCalloutCh(1 , dwPrecedence)) != -1 ||    // search Idle ch in TUP CallOut channel of LinkSet
        //++++END++++
        (wSearchMode & 0x20) && bOpenIsupApi && (nResult = IsupSearchIdleCalloutCh()) != -1          ||  // search in ISUP CallOut channel//added by ouyang for isup,2003.9.20
        (wSearchMode & 0x04) && bOpenTupApi  && (nResult = TupSearchIdleCalloutCh()) != -1) // search in TUP CallOut channel
    {
        if (Cfg.bApiDbg) DVApiShowINT(nResult);

        return nResult;
    }

    wErrorCode = C_ERROR_IdleChNotFound;

    wsprintf(szSsmErrMsg, "return=ERROR: Invalid Parameter %d, or can not find Idle Ch!", wSearchMode);

    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return=ERROR: Invalid Parameter %d, or can not find Idle Ch!", wSearchMode);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

    //add by wangjiang 2002.10.24--------End

    return -1;

    //++END++ appended by cxg, 2002.08.12
}



//*************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*************************************************************************
int WINAPI ShgAutoDial(int ch, LPSTR szPhoNum)
{
    int nResult = -1;

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgAutoDial(%d, %s): ", ch, szPhoNum);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;

    // 被叫号码长度检查
    int nPhoNumLen = strlen(szPhoNum);

    if (nPhoNumLen == 0 || nPhoNumLen >= AutoDialBUFSIZE)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "error length of Phone number=%d", nPhoNumLen);

        if (Cfg.bApiDbg) DVApiShowError(ch);

        return -1;
    }

    // 清空被叫号码缓冲区
    memset(p->szAutoDialBuf, 0, AutoDialBUFSIZE);

    switch (pCh->nHwChType)
    {

    case TUP_CH:

        if (!TupApiIsOpen()) return -1;

        //nResult = TupAutoDial(pCh, szPhoNum);
        if (-1 == pCh->wCicIndex) return -1;

        nResult = TupAutoDial(TupCfg.pCicInfo + pCh->wCicIndex, szPhoNum);

        break;

        //++Start++added by ouyang for isup,2003.9.20
    case ISUP_CH:
        if (-1 == pCh->wCicIndex) return -1;

        nResult = IsupAutoDial(IsupCfg.pCicInfo + pCh->wCicIndex, szPhoNum);

        break;

        //++End++added by ouyang for isup,2003.9.20

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;

        wsprintf(szSsmErrMsg, "Error: Operation not supported! ch=%d", pCh->nAppCh);

        break;
    }

    if (Cfg.bApiDbg)
    {
        if (nResult == -1) DVApiShowError(ch); //added by xxh for write api to log, 2006.12.19
        else              DVApiShowOK(ch);
    }

    return nResult;
}



//*************************************************************************
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*************************************************************************
int WINAPI ShgAppendPhoNum(int ch, LPSTR szPhoNum)
{
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgAppendPhoNum(%d, %s): ", ch, szPhoNum);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;

    switch (pCh->nHwChType)
    {
    case TUP_CH:

        if (!TupApiIsOpen()) return -1;

        //if(!TupAppendPhoNum(pCh, szPhoNum)) return -1;
        if (0xffff == pCh->wCicIndex) return -1;

        if (!TupAppendPhoNum(TupCfg.pCicInfo + pCh->wCicIndex, szPhoNum)) return -1;

        break;

        //++Start++added by ouyang for isup,2003.9.20
    case ISUP_CH:
        if (-1 == pCh->wCicIndex) return -1;

        if (!IsupAppendPhoNum(IsupCfg.pCicInfo + pCh->wCicIndex, szPhoNum)) return -1;

        break;

        //++End++added by ouyang for isup,2003.9.20

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;

        wsprintf(szSsmErrMsg, "Error: Operation not supported! ch=%d", pCh->nAppCh);

        if (Cfg.bApiDbg) DVApiShowError(ch); //added by xxh for write api to log, 2006.12.19

        return -1;
    }

    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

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
int WINAPI ShgChkAutoDial(int ch)
{
    int nResult ; //add by wangjiang 2002.5.18

    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG

    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgChkAutoDial(%d): ", ch);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    nResult = (int) pCh->pCallOp->wAutoDialResult; //add by wangjiang 2002.5.18

    if (Cfg.bApiDbg && pCh->nSsmChkAutoDial != nResult)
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
            wsprintf(szDbgApi0, "  Reason=(%d)", pCh->pCallOp->wAutoDialFailReason);
            strcat(szDbgApi, szDbgApi0);
            AUTODIAOFAILUREREASON_TO_STRING(pCh->pCallOp->wAutoDialFailReason, szDbgApi0);
            strcat(szDbgApi, szDbgApi0);
            break;
        }

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

    return nResult;

//++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

int WINAPI ShgGetAutoDialFailureReason(int ch)
{
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgGetAutoDialFailureReason(%d): ", ch);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    int nResult = (int) pCh->pCallOp->wAutoDialFailReason;

    if (Cfg.bApiDbg && pCh->nSsmGetAutoDialFailureReason != nResult)
    {
        pCh->nSsmGetAutoDialFailureReason = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

    return nResult;
}

int WINAPI ShgGetBlockReason(int ch)
{
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgGetBlockReason(%d): ", ch);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    int nResult = (int) pCh->pCallOp->nBlockingReason;

    if (Cfg.bApiDbg && pCh->nSsmGetBlockReason != nResult)
    {
        pCh->nSsmGetBlockReason = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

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
int WINAPI ShgQueryLocalChBlockState(int ch, PDWORD pdwBlockState)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgQueryLocalChBlockState(%d, 0x%08lx): ", ch, (unsigned long)pdwBlockState);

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

        if (Cfg.bApiDbg) DVApiShowError(ch); //added by xxh for write api to log, 2006.12.19

        return -1;
    }

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg && pCh->dwSsmQueryLocalChBlockState != (*pdwBlockState))
    {
        pCh->dwSsmQueryLocalChBlockState = (*pdwBlockState);
        wsprintf(szDbgApi0, "return=OK:  BlockState=0x%lx", *pdwBlockState);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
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
int WINAPI ShgBlockLocalCh(int ch)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgBlockLocalCh(%d): ", ch);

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
            if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

            return -1;
        }

        break;

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported! ch=%d", pCh->nAppCh);

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

        return -1;
    }

    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

    return 0;
}

//函数功能：
// 解除闭塞指定的本地通道。当本地通道处于本地闭塞状态时，该通道的自动呼出功能将被自动关闭。
//函数返回：
// -1： 调用失败；
// 0：  调用成功；
int WINAPI ShgUnblockLocalCh(int ch)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgUnblockLocalCh(%d): ", ch);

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
            if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

            return -1;
        }

        break;

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported! ch=%d", pCh->nAppCh);

        if (Cfg.bApiDbg) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

        return -1;
    }

    if (Cfg.bApiDbg) DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19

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
int WINAPI ShgQueryLocalPCMBlockState(int nLocalPcmNo, PDWORD pdwBlockState)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgQueryLocalPCMBlockState(%d, 0x%08lx): ", nLocalPcmNo, (unsigned long)pdwBlockState);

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

        if (Cfg.bApiDbg) DVApiShowError();

        return -1;
    }

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg && p->dwSsmQueryLocalPCMBlockState != (*pdwBlockState))
    {
        p->dwSsmQueryLocalPCMBlockState = (*pdwBlockState);
        wsprintf(szDbgApi0, "return=OK:  BlockState=0x%lx", *pdwBlockState);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}

int WINAPI ShgBlockLocalPCM(int nLocalPcmNo)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgBlockLocalPCM(%d): ", nLocalPcmNo);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocalPcmNo)) return -1;

    PPCM_INFO p = &PcmInfo[nLocalPcmNo];

    switch (p->nSSx)
    {
    case 7:

        if (!TupApiIsOpen()) return -1;

        if (TupBlockLocalPCM((UCHAR)nLocalPcmNo) == -1)
        {
            if (Cfg.bApiDbg) DVApiShowError();

            return -1;
        }

        break;

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported!");

        if (Cfg.bApiDbg) DVApiShowError();

        return -1;
    }

    if (Cfg.bApiDbg) DVApiShowOK();

    return 0;
}



int WINAPI ShgUnblockLocalPCM(int nLocalPcmNo)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgUnblockLocalPCM(%d): ", nLocalPcmNo);

    if (!SsmApiIsOpen()) return -1;

    PPCM_INFO p = &PcmInfo[nLocalPcmNo];

    switch (p->nSSx)
    {
    case 7:

        if (!TupApiIsOpen()) return -1;

        if (TupUnblockLocalPCM((UCHAR)nLocalPcmNo) == -1)
        {
            if (Cfg.bApiDbg) DVApiShowError();

            return -1;
        }

        break;

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported!");

        if (Cfg.bApiDbg) DVApiShowError();

        return -1;
    }

    if (Cfg.bApiDbg) DVApiShowOK();

    return 0;
}


int WINAPI ShgBlockRemoteCh(int ch)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgBlockRemoteCh(%d): ", ch);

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
            if (Cfg.bApiDbg) DVApiShowError();

            return -1;
        }

        break;

        //++Start++added by ouyang for isup,2003.9.20
    case ISUP_CH:

        if (!bOpenIsupApi) return -1;

        if (-1 == pCh->wCicIndex) return -1;

        if (IsupBlockRemoteCic(IsupCfg.pCicInfo + pCh->wCicIndex) == -1)
        {
            if (Cfg.bApiDbg) DVApiShowError();

            return -1;
        }

        break;

        //++End++added by ouyang for isup,2003.9.20

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported!");

        if (Cfg.bApiDbg) DVApiShowError();

        return -1;
    }

    if (Cfg.bApiDbg) DVApiShowOK();

    return 0;
}

int WINAPI ShgUnblockRemoteCh(int ch)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgUnblockRemoteCh(%d): ", ch);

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
            if (Cfg.bApiDbg) DVApiShowError();

            return -1;
        }

        break;

        //++Start++added by ouyang for isup,2003.9.20
    case ISUP_CH:

        if (!bOpenIsupApi) return -1;

        if (-1 == pCh->wCicIndex) return -1;

        if (IsupUnblockRemoteCic(IsupCfg.pCicInfo + pCh->wCicIndex) == -1)
        {
            if (Cfg.bApiDbg) DVApiShowError();

            return -1;
        }

        break;

        //++End++added by ouyang for isup,2003.9.20

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported!");

        if (Cfg.bApiDbg) DVApiShowError();

        return -1;
    }

    if (Cfg.bApiDbg) DVApiShowOK();

    return 0;
}

int WINAPI ShgGetRemoteChBlockStatus(int ch)
{
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgGetRemoteChBlockStatus(%d): ", ch);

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
        else if (-1 == pCh->wCicIndex) nResult = -1;
        else nResult = IsupGetRemoteChBlockStatus(IsupCfg.pCicInfo + pCh->wCicIndex);

        break;

        //++End++added by ouyang for isup,2003.9.20

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;

        wsprintf(szSsmErrMsg, "Operation not supported!");

        nResult = -1;

        break;
    }

    if (Cfg.bApiDbg && pCh->nSsmGetRemoteChBlockStatus != nResult)
    {
        pCh->nSsmGetRemoteChBlockStatus = nResult;

        if (nResult == -1)
        {
            if (Cfg.bApiDbg) DVApiShowError(ch);
        }//add param "ch" //added by xxh for write api to log, 2006.12.19
        else              DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

    return nResult;
}

int WINAPI ShgBlockRemotePCM(int nLocalPcmNo, DWORD dwBlockMode)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgBlockRemotePCM(%d, %ld): ", nLocalPcmNo, dwBlockMode);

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
                if (Cfg.bApiDbg) DVApiShowError();

                return -1;
            }
        }

        //++Start++added by ouyang for isup,2003.9.20
        else
        {
            if (!bOpenIsupApi) return -1;

            if (IsupBlockRemotePCM((UCHAR)nLocalPcmNo, dwBlockMode) == -1)
            {
                if (Cfg.bApiDbg) DVApiShowError();

                return -1;
            }
        }

        //++End++added by ouyang for isup,2003.9.20
        break;

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;

        wsprintf(szSsmErrMsg, "Operation not supported!");

        if (Cfg.bApiDbg) DVApiShowError();

        return -1;
    }

    if (Cfg.bApiDbg) DVApiShowOK();

    return 0;
}

int WINAPI ShgUnblockRemotePCM(int nLocalPcmNo, DWORD dwUnblockMode)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgUnblockRemotePCM(%d, %ld): ", nLocalPcmNo, dwUnblockMode);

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
                if (Cfg.bApiDbg) DVApiShowError();

                return -1;
            }
        }

        //++Start++added by ouyang for isup,2003.9.20
        else
        {
            if (!bOpenIsupApi) return -1;

            if (IsupUnblockRemotePCM((UCHAR)nLocalPcmNo, dwUnblockMode) == -1)
            {
                if (Cfg.bApiDbg) DVApiShowError();

                return -1;
            }
        }

        //++End++added by ouyang for isup,2003.9.20
        break;

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;

        wsprintf(szSsmErrMsg, "Operation not supported!");

        if (Cfg.bApiDbg) DVApiShowError();

        return -1;
    }

    if (Cfg.bApiDbg) DVApiShowOK();

    return 0;
}

int WINAPI ShgGetRemotePCMBlockStatus(int nLocalPcmNo, DWORD dwBlockMode)
{
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgGetRemotePCMBlockStatus(%d, %ld): ", nLocalPcmNo, dwBlockMode);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocalPcmNo)) return -1;

    int nResult;

    PPCM_INFO p = &PcmInfo[nLocalPcmNo];

    switch (p->nSSx)
    {
    case 7:

        if (!TupApiIsOpen()) return -1;

        nResult = TupGetRemotePCMBlockStatus((UCHAR)nLocalPcmNo, dwBlockMode);

        if (Cfg.bApiDbg && p->nSsmGetRemotePCMBlockStatus != nResult)
        {
            p->nSsmGetRemotePCMBlockStatus = nResult;
            DVApiShowINT(nResult);
        }

        return nResult;

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported!");

        if (Cfg.bApiDbg) DVApiShowError();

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
int WINAPI ShgGetChState(int ch)
{
    int nResult; //add by wangjiang 2002.5.19

    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG

    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgGetChState(%d): ", ch);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    nResult = GetChState(pCh); //add by wangjiang 2002.5.19

    if (Cfg.bApiDbg && pCh->nSsmGetChState != nResult)
    {
        pCh->nSsmGetChState = nResult;

        wsprintf(szDbgApi0, "return=(%d)", nResult);
        strcat(szDbgApi, szDbgApi0);
        ChStateToS(nResult, szDbgApi0);   //masked by cxg,2002.08.16
        strcat(szDbgApi, szDbgApi0);

        if (nResult == S_CALL_PENDING)
        {
            wsprintf(szDbgApi0, "  Reason=(%d)", pCh->pCallOp->nPendingReason);
            strcat(szDbgApi, szDbgApi0);
            PENDINGREASON_TO_STRING(pCh->pCallOp->nPendingReason, szDbgApi0);
            strcat(szDbgApi, szDbgApi0);
        }

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi); //added by xxh for write api to log, 2006.12.14
    }

    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

LONG WINAPI ShgGetChStateKeepTime(int ch)
{
    PCALL_OP p;
    LONG lResult;

    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG

    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgGetChStateKeepTime(%d): ", ch);

    if (!SsmApiIsOpen()) return -1L;

    if (!ValidateAppCh(ch)) return -1L;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    p = pCh->pCallOp;

    lResult = (LONG)p->dwTimeCnt * 8L; //add by wangjiang 2002.5.l9

    if (Cfg.bApiDbg &&  pCh->lSsmGetChStateKeepTime != lResult)
    {
        pCh->lSsmGetChStateKeepTime = lResult;
        DVApiShowDWORD(ch, (DWORD)lResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

    return lResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

int WINAPI ShgGetPendingReason(int ch)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgGetPendingReason(%d): ", ch);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;

    if (p->wCallStep != S_CALL_PENDING)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "channel is not in PENDING state!");

        if (Cfg.bApiDbg) DVApiShowError();

        return -1;
    }

// return p->nPendingReason; // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg && pCh->nSsmGetPendingReason != p->nPendingReason)
    {
        pCh->nSsmGetPendingReason = p->nPendingReason;

        wsprintf(szDbgApi0, "return=(%d)", p->nPendingReason);
        strcat(szDbgApi, szDbgApi0);
        PENDINGREASON_TO_STRING(pCh->pCallOp->nPendingReason, szDbgApi0);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi); //added by xxh for write api to log, 2006.12.14
    }

    return p->nPendingReason;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}





//RETURN:
// -1:  error occured.
// >=0: length of received phone number
int WINAPI ShgGetPhoNumLen(int ch)
{
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgGetPhoNumLen(%d): ", ch);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;

    //add by wangjiang for ISDN 2002.3.11----end

    if (Cfg.bApiDbg && pCh->nSsmGetPhoNumLen != p->nRxPhoNumPos)
    {
        pCh->nSsmGetPhoNumLen = p->nRxPhoNumPos;
        DVApiShowINT(ch, p->nRxPhoNumPos);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

    return p->nRxPhoNumPos;
}

//RETURN:
// -1:  error occured.
// >=0: length of received phone number
int WINAPI ShgGetPhoNumStr(int ch, LPSTR pszPhoNum)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgGetPhoNumStr(%d, 0x%08lx): ", ch, (unsigned long)pszPhoNum);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;

    strncpy(pszPhoNum, p->pcRxPhoNumBuf, p->nRxPhoNumPos); //add by wangjiang 2002.5.29

    pszPhoNum[p->nRxPhoNumPos] = '\0';      //add by wangjiang 2002.5.29


    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg && pCh->nSsmGetPhoNumStr != p->nRxPhoNumPos)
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
    return p->nRxPhoNumPos;
}

char* WINAPI ShgGetPhoNumStrA(int ch)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgGetPhoNumStrA(%d, 0x%08lx): ", ch);

    if (!SsmApiIsOpen()) return NULL;

    if (!ValidateAppCh(ch)) return NULL;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;

    p->pcRxPhoNumBuf[p->nRxPhoNumPos] = '\0';      //add by wangjiang 2002.5.29

    //add by wangjiang for ISDN 2002.3.11----end

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg && pCh->nSsmGetPhoNumStr != p->nRxPhoNumPos)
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
    return p->pcRxPhoNumBuf;
}

//added by xxb,2002.5.17 begin

//RETURN:
// -1:  error occured.
// >=0: length of received phone number
int WINAPI ShgGet1stPhoNumLen(int ch)
{

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgGet1stPhoNumLen(%d): ", ch);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;


    if (Cfg.bApiDbg && pCh->nSsmGet1stPhoNumLen != p->nRx1stPhoNumPos)
    {
        pCh->nSsmGet1stPhoNumLen = p->nRx1stPhoNumPos;
        DVApiShowINT(ch, p->nRx1stPhoNumPos);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

    return p->nRx1stPhoNumPos;
}

int WINAPI ShgGetChType(int ch)
{
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgGetChType(%d): ", ch);

    if (SsmApiIsOpen() == FALSE) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (Cfg.bApiDbg && pCh->nSsmGetChType != pCh->nHwChType)
    {
        pCh->nSsmGetChType = pCh->nHwChType;
        DVApiShowINT(ch, pCh->nHwChType);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

    return pCh->nHwChType;
}

//RETURN:
// -1:  error occured.
// >=0: length of received phone number
int WINAPI ShgGet1stPhoNumStr(int ch, LPSTR pszPhoNum)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgGet1stPhoNumStr(%d, 0x%08lx): ", ch, (unsigned long)pszPhoNum);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;

    strncpy(pszPhoNum, p->pcRx1stPhoNumBuf, p->nRx1stPhoNumPos); //modified by wangjiang 2002.5.29

    pszPhoNum[p->nRx1stPhoNumPos] = '\0';

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg && pCh->nSsmGet1stPhoNumStr != p->nRx1stPhoNumPos)
    {
        pCh->nSsmGet1stPhoNumStr = p->nRx1stPhoNumPos;

        if (p->nRx1stPhoNumPos > 0)
            wsprintf(szDbgApi0, "return=%d:  received first phone-number=%s", p->nRx1stPhoNumPos, pszPhoNum);
        else
            wsprintf(szDbgApi0, "return=%d", p->nRx1stPhoNumPos);

        strcat(szDbgApi, szDbgApi0);

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
    return p->nRx1stPhoNumPos;
}

//RETURN:
// -1:  error occured.
// >=0: length of received phone number
char *WINAPI ShgGet1stPhoNumStrA(int ch)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgGet1stPhoNumStrA(%d): ", ch);

    if (!SsmApiIsOpen()) return NULL;

    if (!ValidateAppCh(ch)) return NULL;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;


    p->pcRx1stPhoNumBuf[p->nRx1stPhoNumPos] = '\0';

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg && pCh->nSsmGet1stPhoNumStr != p->nRx1stPhoNumPos)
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
    return p->pcRx1stPhoNumBuf;
}

//RETURN:
// -1:  error occured.
// 0:  operation succeeds
int WINAPI ShgEnableAutoSendKB(int ch, BOOL bEnable)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgEnableAutoSendKB(%d, %d): ", ch, (int)bEnable);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;

    p->bAutoSendKB = bEnable;

    if (Cfg.bApiDbg) DVApiShowOK();

    return 0;
}

//RETURN:
// -1:  error occured.
// 0:  operation succeeds
int WINAPI ShgGetAutoSendKBFlag(int ch)
{
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgGetAutoSendKBFlag(%d): ", ch);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;

    int nResult = (int)p->bAutoSendKB;

    if (Cfg.bApiDbg && pCh->nSsmGetAutoSendKBFlag != nResult)
    {
        pCh->nSsmGetAutoSendKBFlag = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

    return nResult;
}

int WINAPI ShgSetKB(int ch, BYTE btSigKB)
{
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgSetKB(%d, %d): ", ch, (int)btSigKB);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    int   nResult;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;

    switch (pCh->nHwChType)
    {

    case TUP_CH:

        if (!TupApiIsOpen()) return -1;

        if (0xffff == pCh->wCicIndex) return -1;

        p->btSigKB = btSigKB;

        nResult = TupSetKB(TupCfg.pCicInfo + pCh->wCicIndex, btSigKB);

        break;


        //++Start++added by ouyang for isup,2003.9.20
    case ISUP_CH:
        if (-1 == pCh->wCicIndex) return -1;

        p->btSigKB = btSigKB;

        nResult = ISUP_SetKB(IsupCfg.pCicInfo + pCh->wCicIndex, btSigKB);

        break;

        //++End++added by ouyang for isup,2003.9.20

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;

        wsprintf(szSsmErrMsg, "Operation not supported!");

        nResult = -1;

        break;
    }

    if (Cfg.bApiDbg)
    {
        if (nResult == -1) DVApiShowError();
        else              DVApiShowOK();
    }

    return nResult;
}

//+++start+++ added by sh for 增加设置发送原被叫号码函数, 2007-10-31
int WINAPI ShgSetTxOriginalCalleeId(int ch, LPSTR pszTxCallerId)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgSetTxOriginalCalleeId(%d, %s): ", ch, pszTxCallerId);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;

    if (strlen(pszTxCallerId) >= TxCallerIdBUFSIZE)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "length of calleeID string out of range! \"CallerId=%s\"", pszTxCallerId);

        if (Cfg.bApiDbg) DVApiShowError();

        return -1;
    }

    int nResult;

    switch (pCh->nHwChType)
    {
    case TUP_CH:

        if (!TupApiIsOpen()) return -1;

        if (-1 == pCh->wCicIndex) return -1;

        nResult = Tup_SetTxOriginalCalleeID(TupCfg.pCicInfo + pCh->wCicIndex, (BYTE*)pszTxCallerId);

        break;

    case ISUP_CH:
        if (!bOpenIsupApi) return -1;

        if (-1 == pCh->wCicIndex) return -1;

        nResult = ISUP_SetTxOriginalCalleeID(IsupCfg.pCicInfo + pCh->wCicIndex, (BYTE*)pszTxCallerId);

        break;

    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;

        wsprintf(szSsmErrMsg, "Operation not supported!");

        nResult = -1;

        break;
    }

    if (nResult == -1)
    {
        if (Cfg.bApiDbg) DVApiShowError();

        return -1;
    }

    if (Cfg.bApiDbg) DVApiShowOK();

    return nResult;
}

//+++ end +++ added by sh for 增加设置发送原被叫号码函数, 2007-10-31
int WINAPI ShgSetTxCallerId(int ch, LPSTR pszTxCallerId)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgSetTxCallerId(%d, %s): ", ch, pszTxCallerId);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;

    if (strlen(pszTxCallerId) >= TxCallerIdBUFSIZE)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "length of callerID string out of range! \"CallerId=%s\"", pszTxCallerId);

        if (Cfg.bApiDbg) DVApiShowError();

        return -1;
    }

    int nResult;

    switch (pCh->nHwChType)
    {

    case TUP_CH:

        if (!TupApiIsOpen()) return -1;

        if (-1 == pCh->wCicIndex) return -1;

        nResult = TupSetTxCallerId(TupCfg.pCicInfo + pCh->wCicIndex, pszTxCallerId);

        break;

        //++Start++added by ouyang for isup,2003.9.20
    case ISUP_CH:
        if (-1 == pCh->wCicIndex) return -1;

        nResult = IsupSetTxCallerId(IsupCfg.pCicInfo + pCh->wCicIndex, pszTxCallerId);

        break;

        //++End++added by ouyang for isup,2003.9.20


    default:
        wErrorCode = C_ERROR_UNSUPPORTED_OP;

        wsprintf(szSsmErrMsg, "Operation not supported!");

        nResult = -1;

        break;
    }

    if (nResult == -1)
    {
        if (Cfg.bApiDbg) DVApiShowError();

        return -1;
    }

    if (Cfg.bApiDbg) DVApiShowOK();

    return nResult;
}

int WINAPI ShgGetTxCallerId(int ch, LPSTR pszTxCallerId)
{
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgGetTxCallerId(%d, 0x%08lx): ", ch, (unsigned long)pszTxCallerId);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;

    int nResult;

    switch (pCh->nHwChType)
    {

    case TUP_CH:

        if (!TupApiIsOpen()) return -1;

        if (0xffff == pCh->wCicIndex) return -1;

        //nResult = TupGetTxCallerId(pCh, pszTxCallerId);
        nResult = TupGetTxCallerId(TupCfg.pCicInfo + pCh->wCicIndex, pszTxCallerId);

        break;

        //++Start++added by ouyang for isup,2003,9.20
    case ISUP_CH:
        if (0xffff == pCh->wCicIndex) return -1;

        nResult = IsupGetTxCallerId(IsupCfg.pCicInfo + pCh->wCicIndex, pszTxCallerId);

        break;

        //++End++added by ouyang for isup,2003,9.20

    default:
        pszTxCallerId[0] = '\0';

        nResult = 0;

        break;
    }

    if (Cfg.bApiDbg && pCh->nSsmGetTxCallerId != nResult)
    {
        pCh->nSsmGetTxCallerId = nResult;

        if (nResult == -1)
        {
            if (Cfg.bApiDbg) DVApiShowError(ch);
        }//add param "ch" //added by xxh for write api to log, 2006.12.19
        else if (nResult == 0) DVApiShowINT(0);
        else
        {
            wsprintf(szDbgApi0, "return=%d:  local caller-ID =%s", nResult, pszTxCallerId);
            strcat(szDbgApi, szDbgApi0);
            //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
            OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
        }
    }

    return nResult;
}


int WINAPI ShgGetKB(int ch)
{
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgGetKB(%d): ", ch);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;

    int nResult = (int) p->btSigKB;

    if (Cfg.bApiDbg && pCh->nSsmGetKB != nResult)
    {
        pCh->nSsmGetKB = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

    return nResult;
}

//++End++added by ouyang for spy,2003.7.28
//+++start+++ added by xxb,for API get CPG msu,2005.05.11.
int WINAPI ShgIsHaveCpg(int ch)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgIsHaveCpg(%d): ", ch);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;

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
        if (Cfg.bApiDbg) DVApiShowError();

        return -1;
    }

    if (Cfg.bApiDbg) DVApiShowOK();

    return nResult;
}

int WINAPI ShgGetCpg(int ch, char* szmsg, int* msglen)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgGetCpg(%d, %08x, %08x): ", ch, szmsg, msglen);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;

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
        if (Cfg.bApiDbg) DVApiShowError();

        return -1;
    }

    if (Cfg.bApiDbg) DVApiShowOK();

    return nResult;
}

//+++end+++ added by xxb,for API get CPG msu,2005.05.11.

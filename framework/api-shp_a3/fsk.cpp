#include "platform/compat.h"

#ifdef OS_UNIX
#include <math.h>
#elif defined(OS_MSWIN)
#include <windows.h>
#include <math.h>
// #define dprintf(fmt, arg...)
#endif

#define _FSK_CPP

#define FSK_DEBUG 0

#include "shssm.h"
#include "hwdll.h"
#include "fskfunc.h"

BOOL g_IsZXJ10Config=FALSE;

//-------------------------------------------------------
//------------------[FSKConfig] section------------------
//-------------------------------------------------------
BOOL ReadFskConfig(LPCTSTR lpFile)
{
    LPCTSTR lpSec = "FSKConfig";

    int nFreqBit0 = GetPrivateProfileInt(lpSec, "FreqBit0", 2200, lpFile);

    if (nFreqBit0 < 300 || nFreqBit0 > 3400)
    {
        wErrorCode = C_ERROR_INIT_FAILURE;
        wsprintf(szSsmErrMsg, "Config-file error: \"FreqBit0=%d\" out of range!", nFreqBit0);
        return FALSE;
    }

    int nFreqBit1 = GetPrivateProfileInt(lpSec, "FreqBit1", 1200, lpFile);

    if (nFreqBit1 < 300 || nFreqBit1 > 3400)
    {
        wErrorCode = C_ERROR_INIT_FAILURE;
        wsprintf(szSsmErrMsg, "Config-file error: \"FreqBit1=%d\" out of range!", nFreqBit1);
        return FALSE;
    }
	//+++START+++ Add by pgy SC-2554 for ZXJ10 Switch,2009/03/30
	g_IsZXJ10Config= (BOOL)GetPrivateProfileInt(lpSec,"IsZXJ10",0,lpFile);
	//+++END+++ Add by pgy SC-2554 for ZXJ10 Switch,2009/03/30
// int nBaudrate = GetPrivateProfileInt(lpSec,"Baudrate",2400,lpFile); //masked by wangjiang 2002.11.15
    int nBaudrate = GetPrivateProfileInt(lpSec, "Baudrate", 1200, lpFile); //add by wangjiang 2002.11.15

    if (nBaudrate < 300 || nBaudrate > 3400)
    {
        wErrorCode = C_ERROR_INIT_FAILURE;
        wsprintf(szSsmErrMsg, "Config-file error: \"Baudrate=%d\" out of range! ", nBaudrate);
        return FALSE;
    }

    int nMdlAmp = GetPrivateProfileInt(lpSec, "MdlAmp", 128, lpFile);

    if (nMdlAmp < 0 || nMdlAmp > 255)
    {
        wErrorCode = C_ERROR_INIT_FAILURE;
        wsprintf(szSsmErrMsg, "Config-file error: \"MdlAmp=%d\" out of range!", nMdlAmp);
        return FALSE;
    }

    SetFskPara(nFreqBit0, nFreqBit1, nBaudrate, nMdlAmp);

    return TRUE;
}


void SetFskPara(int nFreqBit0, int nFreqBit1, int nBaudrate, int nMdlAmp)
{
    Fsk.lFreqBit0 = (LONG)nFreqBit0;
    Fsk.lFreqBit1 = (LONG)nFreqBit1;
    Fsk.lBaudrate = (LONG)nBaudrate;
    Fsk.lMdlAmp   = (LONG)nMdlAmp;

    Fsk.lBitKeepTime = C_FSK_ADJ_RATE / Fsk.lBaudrate; // maximum time-length a bit lasts

    for (int i = 0; i < C_SIN_POINTS; i++)
    {
        double dbSin = sin(2.0 * 3.1415926 * double(i) / double(C_SIN_POINTS));
        Fsk.btTable[i] = TransLinearToAlaw(int(dbSin * 16.0 * double(Fsk.lMdlAmp)));
    }

    Fsk.lTimeStep = C_FSK_ADJ_RATE / 8000L;

    Fsk.l2PaiF0 = C_SIN_POINTS * Fsk.lFreqBit0;
    Fsk.l2PaiF1 = C_SIN_POINTS * Fsk.lFreqBit1;
    Fsk.lBit0PhaseStep = Fsk.l2PaiF0 * Fsk.lTimeStep / C_FSK_ADJ_RATE;
    Fsk.lBit1PhaseStep = Fsk.l2PaiF1 * Fsk.lTimeStep / C_FSK_ADJ_RATE;
}

//RETURN:
// TRUE: end of sending FSK
// FALSE: some FSK data waits to be send.
BOOL ModulateFskToBuf(PCH_INFO pCh, BOOL bToBufA)
{
    PFSK_OP p = &pCh->FskOp;
    PPLAY_OP pPlayOp = &pCh->PlayOp;
    BYTE btBit;
	double lTime,lPhase;
    DWORD dwTot = 0L, dwStopOffset = 0xffffffff;
    DWORD dwHalfPlayBufSize = Cfg.dwPlayBufSize / 2L;
    LPBYTE pBuf = (bToBufA) ? pPlayOp->puPlayBuf : pPlayOp->puPlayBuf + dwHalfPlayBufSize;
    BOOL bEndOfSendFsk = FALSE;
	
	if (p->dwFskRmnBytes)
	{
		memcpy(pBuf, &p->btFskRmnByteBuf[0], p->dwFskRmnBytes);
		dwTot += p->dwFskRmnBytes;
		p->dwFskRmnBytes = 0L;
	}
	
	while (p->dwFskBitPos < p->dwFskMaxBit && dwTot < dwHalfPlayBufSize)
	{
		if (NULL == p->pFskDataBuf)
		{
			return FALSE;
		}
		
		btBit = (p->pFskDataBuf[p->dwFskBitPos/8L] >> (p->dwFskBitPos % 8L)) & 0x01;
		
		lTime = p->lFskStartTime;
		//lPhase = (p->lFskStartPhase + ((btBit?Fsk.l2PaiF1:Fsk.l2PaiF0) * p->lFskStartTime + C_HALF_FSK_ADJ_RATE) / C_FSK_ADJ_RATE) % C_SIN_POINTS;
		lPhase = (p->lFskStartPhase + ((btBit?Fsk.l2PaiF1:Fsk.l2PaiF0) * p->lFskStartTime) / C_FSK_ADJ_RATE);
		lPhase = lPhase-(((int)(lPhase/C_SIN_POINTS))*C_SIN_POINTS);
		while (1)
		{
			if(dwTot == dwHalfPlayBufSize) p->btFskRmnByteBuf[p->dwFskRmnBytes++] = Fsk.btTable[((LONG)lPhase)];
			else                           pBuf[dwTot++]                          = Fsk.btTable[((LONG)lPhase)];
			lTime += Fsk.lTimeStep;           // get next sample time
			
			if (lTime > Fsk.lBitKeepTime) break;       //next bit
			
			lPhase += (btBit ? Fsk.lBit1PhaseStep : Fsk.lBit0PhaseStep);  //get next sample phase
			
			if (lPhase >= C_SIN_POINTS) lPhase -= C_SIN_POINTS;
		}
		
		p->lFskStartTime  = lTime - Fsk.lBitKeepTime;
		
		//p->lFskStartPhase = (lPhase + ((btBit?Fsk.l2PaiF1:Fsk.l2PaiF0) * (Fsk.lTimeStep-p->lFskStartTime) + C_HALF_FSK_ADJ_RATE) / C_FSK_ADJ_RATE) % C_SIN_POINTS;
		p->lFskStartPhase = (lPhase + ((btBit?Fsk.l2PaiF1:Fsk.l2PaiF0) * (Fsk.lTimeStep-p->lFskStartTime) ) / C_FSK_ADJ_RATE);
		p->lFskStartPhase = p->lFskStartPhase-(((int)(p->lFskStartPhase/C_SIN_POINTS))*C_SIN_POINTS);
		p->dwFskBitPos++;
	}
	
	if (p->bIsZXJ10 && p->dwFskBitPos == p->dwFskMaxBit)	//SC-2554 Only for ZXJ10,last add 20 0xaa
	{
		if (dwTot<dwHalfPlayBufSize)
		{
			for (int i=0;i<20;i++)
			{
				if(dwTot == dwHalfPlayBufSize) p->btFskRmnByteBuf[p->dwFskRmnBytes++] = Fsk.btTable[C_SIN_POINTS/4];
				else                           pBuf[dwTot++]                          = Fsk.btTable[C_SIN_POINTS/4];			
			}
			p->bIsZXJ10=FALSE;
		}
	}
#if FSK_DEBUG
	DWORD dwWritten;
	
	WriteFile(p->fhFsk, (const LPBYTE)pBuf, dwTot, &dwWritten, NULL);
	
#endif
	
	if(p->dwFskBitPos==p->dwFskMaxBit && p->dwFskRmnBytes==0L && !p->bIsZXJ10)	//no last 0xaa need add.
	{
		dwStopOffset = bToBufA ? dwTot - 1L : dwHalfPlayBufSize + dwTot - 1L;
		bEndOfSendFsk = TRUE;
	}
	
	HwSetStopPlayOffset(pCh->nBId, pCh->nBCh, dwStopOffset);
	
    return bEndOfSendFsk;
}


BOOL StartSendFSK(PCH_INFO pCh, LPSTR pBuf, DWORD dwMaxBit)
{
    PFSK_OP p = &pCh->FskOp;
    PPLAY_OP pPlayOp = &pCh->PlayOp;

    if (pPlayOp->nType != PLAY_NULL || p->pFskDataBuf != NULL)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Channel is busy playing or sending FSK, stop it first! ch=%d", pCh->nAppCh);
        return FALSE;
    }

    p->pFskDataBuf = (LPBYTE) GlobalAlloc(GMEM_FIXED, dwMaxBit / 8L + 1L);

    if (p->pFskDataBuf == NULL)
    {
        wErrorCode = C_ERROR_MEMORY_FAILURE;
        wsprintf(szSsmErrMsg, "Init error: Allocating memory for FSK data failed! ch=%d", pCh->nAppCh);
        return FALSE;
    }
	p->bIsZXJ10=g_IsZXJ10Config;	//SC-2554 last add 0xaa

    memcpy(p->pFskDataBuf, pBuf, dwMaxBit / 8L + 1L);

    p->dwFskMaxBit = dwMaxBit;
    p->dwFskBitPos = 0L;
    p->dwFskRmnBytes = 0L;
    p->lFskStartPhase = 0L;
    p->lFskStartTime = 0L;

    pPlayOp->dwDataPlayed = 0L;    //for calculating play-time and play%
    pPlayOp->dwDataLen = 0L; //for calculating play-time and play%
    pPlayOp->nCurCodec = A_LAW;    //for calculating play-time and play%

#if FSK_DEBUG
    char fn[30];
    wsprintf(fn, "Fsk%d.pcm", pCh->nAppCh);
    p->fhFsk = CreateFile(fn, GENERIC_WRITE, NULL, NULL, CREATE_ALWAYS, 0, NULL);
#endif

    HwSetDSPF(pCh->nBId, pCh->nBCh, FALSE);       //close DSPF function

    if (QueryOpBargeIn(pCh, FALSE)) HwSetBISPF(pCh->nBId, pCh->nBCh, FALSE); //close BISPF function

    BOOL bResult = ModulateFskToBuf(pCh, TRUE); //TO_BUF_A

    HwStartPlay(pCh->nBId, pCh->nBCh, pPlayOp->puPlayBuf, Cfg.dwPlayBufSize, 0L, pPlayOp->nCurCodec);

    pPlayOp->nEndReason = CHKPLAY_PLAYING; // added by xxb,2002.03.11

    if (!bResult) pPlayOp->nTimerStat = PSTIMER_FSK_B;
    else         pPlayOp->nTimerStat = PSTIMER_WAIT_HWSTOP;

    pPlayOp->nType = PLAY_FSK;

    return TRUE;
}

#ifdef OCT_LINUX
//+++BEGIN+++ appended by xxb, for 坐席振铃时发送FSK主叫,2003.6.26
BOOL SendFSKCallerID(PCH_INFO pCh)
{
    //HwStartSendFSK(pCh->nBId, pCh->nBCh, pCh->pucFskData, pCh->nFskLen);
    return 0;
}
#else
//+++BEGIN+++ appended by xxb, for 坐席振铃时发送FSK主叫,2003.6.26
BOOL SendFSKCallerID(PCH_INFO pCh)
{
    PFSK_OP p = &pCh->FskOp;
    PPLAY_OP pPlayOp = &pCh->PlayOp;

    if (pPlayOp->nType != PLAY_NULL)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Channel is busy playing or sending FSK, stop it first! ch=%d", pCh->nAppCh);
		
        if (p->pFskDataBuf != NULL)
        {
            p->pFskDataBuf = (LPBYTE) GlobalFree((HGLOBAL)p->pFskDataBuf); //added by xxb, for FIX SsmStartRingWithFskCID内存泄漏,2004.07.14
            p->pFskDataBuf =  NULL;
        }		

        return FALSE;
    }

    p->dwFskBitPos = 0L;

    p->dwFskRmnBytes = 0L;
    p->lFskStartPhase = 0L;
    p->lFskStartTime = 0L;

    pPlayOp->dwDataPlayed = 0L;    //for calculating play-time and play%
    pPlayOp->dwDataLen = 0L; //for calculating play-time and play%
    pPlayOp->nCurCodec = A_LAW;    //for calculating play-time and play%

#if FSK_DEBUG
    char fn[30];
    wsprintf(fn, "Fsk%d.pcm", pCh->nAppCh);
    p->fhFsk = CreateFile(fn, GENERIC_WRITE, NULL, NULL, CREATE_ALWAYS, 0, NULL);
#endif

    HwSetDSPF(pCh->nBId, pCh->nBCh, FALSE);       //close DSPF function

    if (QueryOpBargeIn(pCh, FALSE)) HwSetBISPF(pCh->nBId, pCh->nBCh, FALSE); //close BISPF function

    BOOL bResult = ModulateFskToBuf(pCh, TRUE); //TO_BUF_A

    HwStartPlay(pCh->nBId, pCh->nBCh, pPlayOp->puPlayBuf, Cfg.dwPlayBufSize, 0L, pPlayOp->nCurCodec);

    pPlayOp->nEndReason = CHKPLAY_PLAYING; // added by xxb,2002.03.11

    if (!bResult) pPlayOp->nTimerStat = PSTIMER_FSK_B;
    else         pPlayOp->nTimerStat = PSTIMER_WAIT_HWSTOP;

    pPlayOp->nType = PLAY_FSK;

    return TRUE;
}
#endif

//+++END+++ appended by xxb, for 坐席振铃时发送FSK主叫,2003.6.26

//RETURN:
// 0: end of sending
// 1: sending
int CheckSendFsk(PCH_INFO pCh)
{
    PPLAY_OP pPlayOp = &pCh->PlayOp;

    if (pPlayOp->nType == PLAY_FSK) return 1;

    return 0;
}

//RETURN:
// FALSE: error occured
// TRUE: operation succeeds

//+++START+++ modified by yy for 改变函数类型为BOOL SC-2612, 2009.04.22
BOOL StopSendFsk(PCH_INFO pCh)
{
	PFSK_OP  p = &pCh->FskOp;
	PPLAY_OP pPlayOp = &pCh->PlayOp;	
	
	if(pPlayOp->nType != PLAY_FSK) 
	{
		wsprintf(szSsmErrMsg, "Channel is not in PLAY_FSK state!");//added by yy for SC-2612, 2009.04.22
		return FALSE;//modified by yy, 2009.04.22
	}
	
	if (PSTIMER_IDLE == pPlayOp->nTimerStat)
	{
		//+++Start+++//added by yy for SC-2612,2009.04.29
		if (NO_EVENT != nEventWorkMode)
		{
			DWORD dw = SENDFSK_END;
			EventFilter(E_PROC_SendFSK, pCh->nAppCh, dw);
		}
		//+++End+++//added by yy for SC-2612,2009.04.29
	}
	//+++Start+++ Added by yy for SC-2612, 2009.4.8
	else
	{	
		if (NO_EVENT != nEventWorkMode)	
		{   
			DWORD dw = SENDFSK_STOP;//Added by yy for SC-2612, 2009.04.29
			EventFilter(E_PROC_SendFSK, pCh->nAppCh, dw);
		}		
	}
	//+++End+++ Added by yy for SC-2612, 2009.4.8
	
	InterlockedExchange((LONG*)(&pPlayOp->nTimerStat), PSTIMER_IDLE);
	HwStopPlay(pCh->nBId,pCh->nBCh);	
	
	if(p->pFskDataBuf != NULL) {
		p->pFskDataBuf = (LPBYTE) GlobalFree((HGLOBAL)p->pFskDataBuf);
		p->pFskDataBuf = NULL;
	}
	HwSetDSPF(pCh->nBId,pCh->nBCh, pPlayOp->bDSPF);									//resume DSPF function
	if(QueryOpBargeIn(pCh,FALSE)) HwSetBISPF(pCh->nBId,pCh->nBCh,pPlayOp->bBISPF);	//resume BISPF function
	
#if FSK_DEBUG
	CloseHandle(p->fhFsk);
#endif
	pPlayOp->nType = PLAY_NULL;
	
	return TRUE;// modified by yy, 2009.04.22
}
//+++END+++ modified by yy for 改变函数类型为BOOL SC-2612, 2009.04.22

//+++start+++ added by xxh for FskEchoCancelDelay, 2005.1.10
void SetFskEchoCanc(PCH_INFO pCh, int nFlag)
{
    HwSetFskEchoCancDelay(pCh->nBId, pCh->nBCh, nFlag);
}

int GetFskEchoCanc(PCH_INFO pCh)
{
    return HwGetFskEchoCancDelay(pCh->nBId, pCh->nBCh);
}

//+++end+++  added by xxh for FskEchoCancelDelay, 2005.1.10

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@ API FUNCTION @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

//入口参数：
// nFreqBit0： 比特0的载波频率，取值范围：300Hz~3400Hz，缺省值为2200Hz
// nFreqBit1： 比特1的载波频率，取值范围：300Hz~3400Hz，缺省值为1200Hz
// nBaudrate： 波特率，取值范围：300bps~3400bps，缺省值为2400bps
// nMdlAmp： 调制幅度，取值范围：0~255，缺省值为128。
//函数返回：
// -1： 调用失败
// 0：  调用成功
int WINAPI SsmSetFskPara(int nFreqBit0, int nFreqBit1, int nBaudrate, int nMdlAmp)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetFskPara(%d,%d,%d,%d): ", nFreqBit0, nFreqBit1, nBaudrate, nMdlAmp);

#endif
    if (!SsmApiIsOpen()) return -1;

    if ((nFreqBit0 < 300 || nFreqBit0 > 3400) ||
            (nFreqBit1 < 300 || nFreqBit1 > 3400) ||
            (nBaudrate < 300 || nBaudrate > 3400) ||
            (nMdlAmp < 0     || nMdlAmp > 255))
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Parameter out of range!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return -1;
    }

    SetFskPara(nFreqBit0, nFreqBit1, nBaudrate, nMdlAmp);

#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return 0;
}

//入口参数：
// pnFreqBit0： 比特0的载波频率，取值范围：300Hz~3400Hz，缺省值为2200Hz
// pnFreqBit1： 比特1的载波频率，取值范围：300Hz~3400Hz，缺省值为1200Hz
// pnBaudrate： 波特率，取值范围：300bps~3400bps，缺省值为2400bps
// pnMdlAmp：  调制幅度，取值范围：0~255，缺省值为128。
//函数返回：
// -1： 调用失败
// 0：  调用成功
int WINAPI SsmGetFskPara(int* pnFreqBit0, int* pnFreqBit1, int* pnBaudrate, int* pnMdlAmp)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetFskPara(0x%08lx,0x%08lx,0x%08lx,0x%08lx): ", (unsigned long)pnFreqBit0, (unsigned long)pnFreqBit1, (unsigned long)pnBaudrate, (unsigned long)pnMdlAmp);

#endif
    if (!SsmApiIsOpen()) return -1;

    *pnFreqBit0 = (int)Fsk.lFreqBit0;

    *pnFreqBit1 = (int)Fsk.lFreqBit1;

    *pnBaudrate = (int)Fsk.lBaudrate;

    *pnMdlAmp   = (int)Fsk.lMdlAmp;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return=OK:  F_bit0=%d, F_bit1=%d, Baudrate=%d, MdlAmp=%d",
                 *pnFreqBit0, *pnFreqBit1, *pnBaudrate, *pnMdlAmp);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return 0;
}

//入口参数：
// pS：   指向待调制FSK数据缓冲区的首地址指针。
// nSrcLen：  数据长度（字节数）
// nSyncLen：  同步码长度（0/1翻转波形，比特数）
// nSyncOffLen： 同步码结束标志比特长度（全1波形，比特数）
// pD：   存放转换后数据的缓冲区指针
//函数返回：
// -1： 调用失败。
// 0：  调用成功
int WINAPI SsmTransFskData(unsigned char* pS,
                           int nSrcLen,
                           int nSyncLen,
                           int nSyncOffLen,
                           unsigned char* pD)
{
    int    i, n, r, nOff = nSyncOffLen;
    DWORD   dwData;

#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
        wsprintf(szDbgApi,
                 "<API> SsmTransFskData(0x%08lx,%d,%d,%d,0x%08lx): ",
                 (unsigned long)pS,
                 nSrcLen,
                 nSyncLen,
                 nSyncOffLen,
                 (unsigned long)pD);

#endif

	if (pS==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pSrc is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
	if (pD==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pStream is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
	
    // 填写同步信号
    n = nSyncLen / 8;

    r = nSyncLen % 8;

    for (i = 0; i < n; i++) *pD++ = 0xaa;

    if (r)
    {
        *pD++ = ((0xff >> r) << r) + (0xaa & (0xff >> (8 - r)));  //最后r个同步信号比特+最先8-r个标志信号比特
        nOff = (nSyncOffLen < 8 - r) ? 0 : nSyncOffLen - (8 - r);
    }

    // 填写同步结束信号
    n = nOff / 8;

    r  = nOff % 8;

    for (i = 0; i < n; i++) *pD++ = 0xff;

    dwData = 0xff >> (8 - r);

    for (i = 0; i < nSrcLen; i++)
    {
        dwData += ((0x0100 | ((DWORD)pS[i])) << 1) << r;  // 前插入0、后插入1
        r  += 10;      // 增加了 10 bits

        while (r >= 8)
        {
            *pD++ = (unsigned char)(dwData & 0xff);

            dwData = dwData >> 8;
            r -= 8;
        }
    }

    if (r) *pD++ = (unsigned char)(dwData & 0xff);

	if (g_IsZXJ10Config)	//SC-2354,V卡后面加了0，我们也加
	{
		*pD++ = (unsigned char)0x00;	//add two 00
		*pD++ = (unsigned char)0x00;	//add two 00
	}

	DWORD dwResult = (DWORD) (nSyncLen+nSyncOffLen+10*nSrcLen+2*8);
	
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowDWORD(dwResult);

#endif
    return dwResult;
}

#ifdef OCT_LINUX
int WINAPI SsmStartSendFSK(int ch, LPSTR pBuf, DWORD dwMaxBit)
{
    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
    //HwStartSendFSK(pCh->nBId, pCh->nBCh,(unsigned char *)pBuf, dwMaxBit);
}
#else
//入口参数：
// pBuf：  指向待调制FSK数据缓冲区的首地址指针。
// dwMaxBit： 发送二进制码流的比特数。
//函数返回：
// -1： 调用失败。
// 0：  调用成功
int WINAPI SsmStartSendFSK(int ch, LPSTR pBuf, DWORD dwMaxBit)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStartSendFSK(%d,0x%08lx,%ld): ", ch, (unsigned long)pBuf, dwMaxBit);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    if (!QueryOpFunSelector(pCh, SW_PLAY_FILE)) return -1;

    if (dwMaxBit == 0L)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
        return 0;
    }

    EnterCriticalSection(&pCh->PlayOp.csPlayOp);
	if (!StartSendFSK(pCh, pBuf, dwMaxBit))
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
#endif

//入口参数：
//函数返回：
// -1： 调用失败。
// 0：  发送FSK结束
// 1：  正在发送FSK
int WINAPI SsmCheckSendFsk(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmCheckSendFsk(%d): ", ch);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

    int nResult = CheckSendFsk(pCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmCheckSendFsk!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmCheckSendFsk = nResult;
        DVApiShowINT(ch, nResult);//add param "ch" //added by xxh for write api to log, 2006.12.19
    }

#endif
    return nResult;
}

//入口参数：
//函数返回：
// -1： 调用失败。
// 0：  调用成功
int WINAPI SsmStopSendFsk(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStopSendFsk(%d): ", ch);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpPlay(pCh)) return -1;

	EnterCriticalSection(&pCh->PlayOp.csPlayOp);	
	//+++Start+++ Added by yy for SC-2612, 2009.04.22
	if (!StopSendFsk(pCh))
    {
#ifdef SHP_A3_TRACE		
        if (Cfg.bApiDbg) DVApiShowError();		
#endif
        LeaveCriticalSection(&pCh->PlayOp.csPlayOp);
		return -1;
    }
	//+++End+++ added by yy for SC-2612, 2009.04.22
	LeaveCriticalSection(&pCh->PlayOp.csPlayOp);
	
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
    return 0;
}

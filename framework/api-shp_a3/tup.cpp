//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：tup.cpp
//摘    要：7号信令TUP实现模块
//


//*******************************************************************************
//修改日志：
// 1 标记“by cxg,2002.09.06”:
//  陈晓刚：改正了Tup.cpp中的一个BUG，即当被叫收齐被叫号码后又受到后续地
//  址信息，不向对方发送SEC消息，只是简单地将SAO消息丢弃。
// 2 标记“by cxg,2002.09.10”:
//  陈晓刚：1、改正了Tup.cpp中函数TupAutoDial()有关DEBUGVIEW的一个BUG
//    2、增加了状态S_CALL_LocalBlock对事件E_MTP3_Unavailable的响应
// 3.   标记：wangjiang for cPCI 2003.4.23
//  增加对SHD-30/60/120A-CT/CPCI SHT-16B-CT/CPCI卡以及热插拔的支持。
// 4.   标记: by cqb for SHCTI030902 2003.09.16
//      增加支持对于SS7，支持在“振铃”状态下直接调用SsmHangup函数
//*******************************************************************************

#include "platform/compat.h"
#define _TUP_CPP
#if defined(OS_MSWIN)
#include <windows.h>
#include <stdio.h>
// #define dprintf(fmt, arg...)
#endif

#include "pcm.h"
#include "shssm.h"
#include "hwdll.h"
#include "tup.h"

#include "Ss7Clnt.h"   // appended by cxg for multi-DPC,2002.04.02

#define C_TIME_2S   250         //  2S =  2*1000ms/8ms = 250
#define C_TIME_5S 625   //  5S =  5*1000ms/8ms = 625
#define C_TIME_10S 1250  // 10S = 10*1000ms/8ms = 1250
#define C_TIME_20S 2500  // 20S = 20S*1000ms/8ms = 2500
#define C_TIME_30S 3750  // 30S = 30S*1000ms/8ms = 3750
#define C_TIME_40S 5000  // 40S = 40S*1000ms/8ms = 5000
#define C_TIME_50S 6250  // 50S = 50S*1000ms/8ms = 6250
#define C_TIME_60S 7500  // 60S = 60S*1000ms/8ms = 7500


//extern SPC Dpc;          // masked by cxg for multi-DPC,2002.04.02
//extern BOOL bSs7ServiceState;       // masked by cxg for multi-DPC,2002.04.02
//BOOL  bOldSs7ServiceState = FALSE;     // masked by cxg for multi-DPC,2002.04.02
//extern BOOL Ss7SendMsu(WORD wlen, PVOID pV);   // masked by cxg for multi-DPC,2002.04.02
extern SPC  Opc;
extern int  nMaxDpc;         // appended by cxg for multi-DPC,2002.04.02
extern DPCLIST DpcList[MAX_DPC];       // appended by cxg for multi-DPC,2002.04.02
extern BOOL Ss7SendMsu(WORD wLen, PVOID pV, int nDpcIndex); // appended by cxg for multi-DPC,2002.04.02
extern BOOL ValidateMtp3Usable(UCHAR ucLocalPcmNo);   // appended by cxg for multi-DPC,2002.04.02

extern void debug_print(int level, char *szlog);

WORD  wSysTimer;  //ms

static PCIC_INFO pLifoCur;  // 非主控电路LIFO缓冲区的当前指针
static PCIC_INFO pFifoHead;  // 主控电路FIFO缓冲区链表的头指针
static PCIC_INFO pFifoTail;  // 主控电路FIFO缓冲区链表的尾指针

TUP_MSU  TxTupMsu;
TUP_ACM  TxTupACM;
TUP_GRQ  TxTupGRQ;
TUP_HEAD TxTupHead;

//UCHAR ucDefaultGRMStatus[2] = {0xff, 0x7f};

WORD GetCicPcm(PUCHAR pucBuf);
void ChangeCicPcm(PUCHAR pucBuf, WORD wNewCicPcm);
void ChangeCicTs(PUCHAR pucBuf, UCHAR ucCicTs);
UCHAR GetCicTs(PUCHAR pucBuf);

UCHAR CheckTupSupport();
BOOL TupApiIsOpen();
BOOL InitTupPcmInfo();
BOOL ReadPhoNumInfo(LPSTR lpstrCfgFile);
BOOL InitCicInfo(void);
void FreeTupPcmInfo();
void FreePhoNumInfo(void);
void FreeCicInfo(void);
BOOL TupSendMsu(WORD wlen, PVOID pV); // appended by cxg for multi-DPC,2002.04.02

void ClearTupAutoCallResult(PCIC_INFO pCic);

UCHAR GetGRMStatusBit(UCHAR ucStartCic, PUCHAR pucStatusField, UCHAR ucCic);
BOOL HandlePcmEvent(WORD wEvent, PTUP_PCM p, PTUP_MSU pTupMsu);
void GenerateCicEvent(WORD wEvent, WORD wCicPcm, WORD wCic, UCHAR ucRange);
void GenerateRcvGRACicEvent(PTUP_PCM p, PTUP_MSU pTupMsu);
void GenerateBlockByRemoteCicEvent(WORD wEvent, PTUP_PCM p, PTUP_MSU pTupMsu);

BOOL OnCicEvnt(WORD wEvent, PCIC_INFO p, PVOID pvData, WORD wMsuLen);
void AppendRxPhoNumFromSAO(PCIC_INFO p, PUCHAR pucPhoNum);
void AppendRxPhoNumFromSAM(PCIC_INFO p, PUCHAR pucPhoNum);
WORD CheckPrefix(PCIC_INFO p);
BOOL SaveInfoIAMorIAI(PCIC_INFO p, PTUP_HEAD pH);
void SaveInfoGSM(PCIC_INFO p, PTUP_HEAD pH);
UCHAR CharToTupPhoNum(char c);

void InitLIFO();
void InitFIFO();
void PushLIFO(PCIC_INFO pCic);
void PushFIFO(PCIC_INFO pCic);
//++++START++++ masked by cqb for 031024 : 指定信令链路组搜索空闲通道 , 2003.10.30
//int PopLIFO();
//int PopFIFO();
//++++END++++
//++++START++++ appended by cqb for 031024 : 指定信令链路组搜索空闲通道 , 2003.10.30
int PopLIFO(DWORD dwSearchMode , int nLinkSet);
int PopFIFO(DWORD dwSearchMode , int nLinkSet);
//++++END++++
void RmvLIFO(PCIC_INFO pCic);
void RmvFIFO(PCIC_INFO pCic);
void AddToIdleCicQueue(PCIC_INFO pCic);
void RmvFromIdleCicQueue(PCIC_INFO pCic);

BOOL SendBSM_GRQ(PCIC_INFO pCic, WORD wLocalCic, UCHAR ucGRQ);
BOOL SendSBM_ACM(PCIC_INFO pCic, WORD wLocalCic, UCHAR ucACM);
BOOL SendFSM_GSM(PCIC_INFO pCic, UCHAR ucMP);
BOOL SendFAM_IAM(PCIC_INFO pCic, PCHAR pcPhoNum, WORD wPhoNumLen);
BOOL SendFAM_SAM(PCIC_INFO pCic, PCHAR pcPhoNum, WORD wPhoNumLen);
BOOL SendUBM_XXX(PCIC_INFO pCic, WORD wLocalCic, UCHAR ucH1H0);
BOOL SendUBM_EUM(WORD wLocalCic, PUCHAR pucData);
BOOL SendNUB_XXX(PCIC_INFO pCic, WORD wLocalCic, UCHAR ucH1H0);
BOOL SendCSM_XXX(PCIC_INFO pCic, WORD wLocalCic, UCHAR ucH1H0);
BOOL SendCCM_XXX(PCIC_INFO pCic, WORD wLocalCic, UCHAR ucH1H0);
BOOL SendGRM_XXX(UCHAR ucLocalPcmNo, UCHAR ucH1H0, WORD wCic, UCHAR ucRange, PUCHAR pucStatus);
void SendBlockGRM(UCHAR ucGRM_XXX, PTUP_PCM p);
void SendGRM_GRS(PTUP_PCM p);
BOOL SendGRM_GRA(PTUP_PCM p, PTUP_MSU pTupMsu);
BOOL SendGRM_XBA(UCHAR ucGRM_XBA, PTUP_PCM p, PTUP_MSU pTupMsu);


PCHAR TranslateCicState(WORD wCallStep, PCHAR s1);
PCHAR TranslateEvent(WORD wEvent, PCHAR s2);

int Tup_SetTxOriginalCalleeID(PCIC_INFO pCic, BYTE* pszTxCallerId);  //added by liuby 04.8.2 for 原被叫地址 04.8.2


void SetRemotePCMBlockStatus(PTUP_PCM p, WORD wBlockMode, WORD wRemotePCMBlockStatus);

void TupToNextStep(PCIC_INFO pCic, int nNewStep) // added by xxb,for 事件驱动,2004.05.14
{
    PCALL_OP p = &pCic->CallOp;
    DWORD dw = p->wCallStep;

    //+++START+++added by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008.7.3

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
					pCic->bT4OutToPending = FALSE; //added by xiaxinjun for DS-11121 2012.07.06
					if (pCic->pCh->AdpFltrOp.bAdaptiveFilterCfgValue)	//配置项为开启回波
					{
						SetAdaptiveFilter(pCic->pCh,FALSE);		//关闭回波，内部会管理回波的真实状态。
					}
				}
			}
		}
		//End add for E Card
    }

    //+++END+++added by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008.7.3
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

void SetTupAutoDialResult(PCIC_INFO pCic, WORD wDialResult)
{
#if !defined(TcNo7_EXPORTS)
    PCALL_OP p = &pCic->CallOp;
    p->wAutoDialResult = wDialResult;

    if (NO_EVENT != nEventWorkMode && pCic->pCh)
        EventFilter(E_PROC_AutoDial, pCic->pCh->nAppCh, p->wAutoDialResult);
#endif
}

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

void ChangeCicTs(PUCHAR pucBuf, UCHAR ucCicTs)
{
    PWORD pwCic;

    pwCic = (PWORD)pucBuf;
    *pwCic = ((*pwCic) & 0xffe0) | ((WORD)ucCicTs);
}


UCHAR GetCicTs(PUCHAR pucBuf)
{
    WORD wCic;

    wCic   = *((PWORD)pucBuf);
    return (UCHAR)(wCic&0x001f);
}

// appended by cxg for multi-DPC,2002.04.02
BOOL TupSendMsu(WORD wLen, PVOID pV)
{
    PUCHAR  pucData  = (PUCHAR) pV;
    PMSU_HEAD pSs7Head = (PMSU_HEAD)pV;

    int nLocalPcmNo = (int) GetCicPcm(&pucData[7]);
    int nDpcIndex = PcmInfo[nLocalPcmNo].nDpcIndex;
    PSPC pDpc = &DpcList[nDpcIndex].Dpc;

    // 将MSU中的本地PCM编号翻译成服务器配置中CIC字段

    if (PcmInfo[nLocalPcmNo].wCicPcm == 0xffff)
    {
//#ifdef SHP_A3_TRACE
        wsprintf(szDVStr,
                 "<TUP@TupSendMsu> ERROR: CicPcm for LocalPcm[%d] undefined",
                 nLocalPcmNo);

        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "%s", szDVStr);
		debug_print(LOG_ERR,szSsmErrMsg);
//#endif
        return FALSE;
    }

    ChangeCicPcm(&pucData[7], PcmInfo[nLocalPcmNo].wCicPcm);

    // 设置DPC字段
    pSs7Head->Dpc.ucSp  = pDpc->ucSp ;
    pSs7Head->Dpc.ucSsa = pDpc->ucSsa;
    pSs7Head->Dpc.ucMsa = pDpc->ucMsa;

    // 设置OPC字段
    pSs7Head->Opc.ucSp  = DpcList[nDpcIndex].Opc.ucSp;
    pSs7Head->Opc.ucSsa = DpcList[nDpcIndex].Opc.ucSsa;
    pSs7Head->Opc.ucMsa = DpcList[nDpcIndex].Opc.ucMsa;

    return Ss7SendMsu(wLen, pV, nDpcIndex);
}


void TupSetBlockFlag(WORD wEvent, PCALL_OP pCall)
{
    switch (wEvent)
    {
    case E_PCM_RcvMGB:   pCall->dwLocalBlockFlag |= BLOCK_TupRcvMGB;  return;
    case E_PCM_RcvSGB:   pCall->dwLocalBlockFlag |= BLOCK_TupRcvSGB;  return;
    case E_PCM_RcvHGB:   pCall->dwLocalBlockFlag |= BLOCK_TupRcvHGB;  return;
    case C_TUP_BLO:    pCall->dwLocalBlockFlag |= BLOCK_TupRcvBLO;  return;
    case E_APP_BlockLocalCic: pCall->dwLocalBlockFlag |= BLOCK_AppBlockCic; return;

    case E_PCM_RcvMGU:   pCall->dwLocalBlockFlag &= (~BLOCK_TupRcvMGB); return;
    case E_PCM_RcvSGU:   pCall->dwLocalBlockFlag &= (~BLOCK_TupRcvSGB); return;
    case E_PCM_RcvHGU:   pCall->dwLocalBlockFlag &= (~BLOCK_TupRcvHGB); return;
    case C_TUP_UBL:    pCall->dwLocalBlockFlag &= (~BLOCK_TupRcvBLO); return;
    case E_APP_UnblockLocalCic: pCall->dwLocalBlockFlag &= (~BLOCK_AppBlockCic);return;
    }
}

WORD TupSetChToIdle(PCIC_INFO pCic, PCALL_OP pCall)
{
    if (pCall->dwUnavailableFlag) return S_CALL_UNAVAILABLE;
    else if (!pCall->dwLocalBlockFlag)
    {
        AddToIdleCicQueue(pCic);
        //+++START+++ Add by pgy for SC-190 真人摘机检测,2008/06/17[origin code by schuhwy]

        if (pCic->pCh)
        {
            pCic->pCh->bEnAMDHandler = FALSE;
        }

        //+++END+++ Add by pgy for SC-190 真人摘机检测,2008/06/17[origin code by schuhwy]
        return S_CALL_STANDBY;
    }
    else if (pCall->dwLocalBlockFlag & BLOCK_AppBlockCic)
        return S_CALL_LocalBlock;
    else
        return S_CALL_RemoteBlock;
}

void TupClearLocalBlockFlag(PCALL_OP pCall)
{
    pCall->dwLocalBlockFlag &= (~BLOCK_TupRcvMGB);
    pCall->dwLocalBlockFlag &= (~BLOCK_TupRcvSGB);
    pCall->dwLocalBlockFlag &= (~BLOCK_TupRcvHGB);
    pCall->dwLocalBlockFlag &= (~BLOCK_TupRcvBLO);
}

extern BOOL bAutoHandleTup;//added by ouyang for isup,2003.9.20

BOOL InitTup(LPSTR lpstrCfgFile, WORD wTimer)
{
    if (bAutoHandleTup) bAutoHandleTup = CheckTupSupport();//added by ouyang for isup,2003.9.20

    if (!CheckTupSupport()) return TRUE;

    if (!InitTupPcmInfo()) return TRUE;

    if (!ReadPhoNumInfo(lpstrCfgFile))
    {
        FreeTupPcmInfo();
        return FALSE;
    }

    if (!InitCicInfo())
    {
        FreePhoNumInfo();
        FreeTupPcmInfo();
        return FALSE;
    }

    InitFIFO();   //初始化主控电路FIFO表

    InitLIFO();   //初始化非主控电路LIFO表

    TxTupMsu.ucSIO = SIO_TUP;

    TxTupACM.ucSIO = SIO_TUP;
    TxTupACM.ucH1H0 = C_TUP_ACM;
    TxTupACM.wCic   = 0;

    TxTupGRQ.ucSIO  = SIO_TUP;
    TxTupGRQ.ucH1H0 = C_TUP_GRQ;
    TxTupGRQ.wCic   = 0;

    TxTupHead.ucSIO  = SIO_TUP;
    TxTupHead.wCic   = 0;

    wSysTimer  = wTimer;

    return TRUE;
}


BOOL CloseTup()
{
    FreeCicInfo();
    FreePhoNumInfo();
    FreeTupPcmInfo();

    return TRUE;
}


BOOL CloseTupApi()
{
    bOpenTupApi = FALSE;
    return TRUE;
}

BOOL OpenTupApi()
{
    bOpenTupApi = TRUE;
    return TRUE;
}

BOOL TupApiIsOpen()
{
    if (!bOpenTupApi)
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Error: Operation not supported because AutoHandleTup is disabled!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
		debug_print(LOG_ERR,szSsmErrMsg);
    }

    return bOpenTupApi;
}

BOOL PrepareCloseTUP()
{
    return TRUE;
}


//void TupDispatch(WORD wLen, PUCHAR pMsuData) // masked by cxg for multi-DPC,2002.04.02
void TupDispatch(WORD wLen, PUCHAR pMsuData, UCHAR ucDpcId) // appended by cxg for multi-DPC,2002.04.02
{
    WORD  wCicPcm, wIndex;
    UCHAR  ucCicTs;
    int   n;
    PTUP_HEAD pH = (PTUP_HEAD) pMsuData;


    wCicPcm = GetCicPcm(&pMsuData[7]);
    ucCicTs = GetCicTs(&pMsuData[7]);

    for (n = 0; n < nMaxPcm; n++)
    {
        //  if( PcmInfo[n].wCicPcm==wCicPcm && PcmInfo[n].nDpcIndex==ucDpcId)
        {
            switch (pH->ucH1H0&0x0f)
            {
            case 0x08:  // circuit group supervision messages (GRM)
                wIndex = TupCfg.wLocalPcmNoToPcmIdx[wCicPcm];

                if (wIndex != INVALID_PCM_INDEX)
                {
                    HandlePcmEvent((WORD)(pH->ucH1H0), TupCfg.pTupPcm + wIndex, (PTUP_MSU)pMsuData);
                    return;
                }

                break;

            default:
                wIndex = TupCfg.wCicToCicIdx[wCicPcm][ucCicTs];

                if (wIndex != INVALID_CIC_INDEX)
                {
                    OnCicEvnt((WORD)pH->ucH1H0, TupCfg.pCicInfo + wIndex, pH, 0);
                    return;
                }

                //+++BEGIN+++ Appended by xxb,for process ts16 msu,2003.12.09
                //else if(ucCicTs == 16 && PcmInfo[n].wCicPcm==wCicPcm)
                //else if(PcmInfo[n].wCicPcm==wCicPcm && ucCicTs == PcmInfo[n].nSs7SignalingTS)
                if (PcmInfo[n].wCicPcm == wCicPcm && !(PcmInfo[n].dwSTUsed & (1 << ucCicTs)))
                {
                    switch (pH->ucH1H0)
                    {
                    case C_TUP_IAM:
                    case C_TUP_IAI:
                    case C_TUP_RSC:
                        TxTupHead.wCic   = *((WORD*) & pMsuData[7]);
                        TxTupHead.ucH1H0 = C_TUP_BLO;
                        TupSendMsu(sizeof(TUP_HEAD), &TxTupHead);
                        break;

                    case C_TUP_CLF:
                        TxTupHead.wCic   = *((WORD*) & pMsuData[7]);
                        TxTupHead.ucH1H0 = C_TUP_RLG;
                        TupSendMsu(sizeof(TUP_HEAD), &TxTupHead);
                        break;
                    }
                }

                //+++END+++ Appended by xxb,for process ts16 msu,2003.12.09
                break;
            }
        }
    }

#ifdef _DEBUG
    wsprintf(szDVStr,
             "<TUP@TupDispatch> ERROR: rcv invalid TUP-MSU! DPC=%hu.%hu.%hu  OPC=%hu.%hu.%hu  PCM:TS=%hu:%hu",
             pH->Dpc.ucMsa, pH->Dpc.ucSsa, pH->Dpc.ucSp,
             pH->Opc.ucMsa, pH->Opc.ucSsa, pH->Opc.ucSp,
             wCicPcm, ucCicTs);

//    OutputDebugString(szDVStr);
	debug_print(LOG_INFO,szSsmErrMsg);
#endif
}


// appended by cxg for multi-DPC,2002.04.02 ++++START++++
void TupOnMtp3StatusTrans(int nDpcIndex, BOOL bMtp3Ok)
{
	WORD		u;
    PTUP_PCM p;

	for(u=0; u<TupCfg.wMaxTupPcm; u++)
    {
        p = TupCfg.pTupPcm + u;

        if (PcmInfo[p->ucLocalPcmNo].nDpcIndex == nDpcIndex &&
                (PcmInfo[p->ucLocalPcmNo].nSs7_XUP == 0)) //added by ouyang for isup,2003.9.20
            HandlePcmEvent(bMtp3Ok ? E_MTP3_Usable : E_MTP3_Unavailable, p, NULL);
    }
}

// appended by cxg for multi-DPC,2002.04.02 ++++END++++


//NOTE: this function must be invoked every 8 ms
void TupOnTimer()
{
    char  s[200];
	WORD		w, u;
    PTUP_PCM pPcm;
    PCIC_INFO pCic;
    int  ts, range;
	DWORD dwStatus = 0,dw;
	PUCHAR	 p_convert_ch;
	UCHAR convert_ch;
	int i=0;

	for(u=0; u<TupCfg.wMaxTupPcm; u++)
    {
        pPcm = TupCfg.pTupPcm + u;

        w = PcmInfo[pPcm->ucLocalPcmNo].wPcmLinkStatus & 0x0002;

        if (pPcm->wTupPcmSync != w)
        {
            pPcm->wTupPcmSync = w;

            if (TupCfg.bDVTupCallProc)
            {
                if (w) wsprintf(s, "<Tup@TupOnTimer>: CicPcm[%hu] rcv \"E_TUPPCM_SyncLos\"", u);
                else  wsprintf(s, "<Tup@TupOnTimer>: CicPcm[%hu] rcv \"E_TUPPCM_Sync\"", u);
				
				debug_print(LOG_INFO,szSsmErrMsg);
//                OutputDebugString(s);
            }

            HandlePcmEvent(w ? E_TUPPCM_SyncLos : E_TUPPCM_Sync, pPcm, NULL);

            if (!(pPcm->dwUnavailableFlag & UNAVAILABLE_Mtp3Unusuable))
                HandlePcmEvent(E_MTP3_Usable, pPcm, NULL);
        }

        pPcm->dwRxMGBTimerCnt++;

        pPcm->dwRxHGBTimerCnt++;
        pPcm->dwRxSGBTimerCnt++;

        pPcm->dwRxMGUTimerCnt++;
        pPcm->dwRxHGUTimerCnt++;
        pPcm->dwRxSGUTimerCnt++;

        if (TupCfg.ucSendGRMRange == 0)
        {
            if (pPcm->bRetryGRS) // 需要重发GRS
            {
                if (++pPcm->dwRetryGRSTimer == C_TIME_10S)
                {
                    SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_GRS, 1, 0, NULL);
                    SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_GRS, 1, 0, NULL);
                    pPcm->dwRetryGRSTimer = 0L;
                }
            }

            if (pPcm->bRetryMGB) // 需要重发MGB
            {
                if (++pPcm->dwRetryMGBTimer == C_TIME_10S)
                {
                    SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_MGB, 1, 0, NULL);
                    SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_MGB, 1, 0, NULL);
                    pPcm->dwRetryMGBTimer = 0L;
                }
            }

            if (pPcm->bRetryHGB) // 需要重发HGB
            {
                if (++pPcm->dwRetryHGBTimer == C_TIME_10S)
                {
                    SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_HGB, 1, 0, NULL);
                    SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_HGB, 1, 0, NULL);
                    pPcm->dwRetryHGBTimer = 0L;
                }
            }

            if (pPcm->bRetrySGB) // 需要重发SGB
            {
                if (++pPcm->dwRetrySGBTimer == C_TIME_10S)
                {
                    SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_SGB, 1, 0, NULL);
                    SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_SGB, 1, 0, NULL);
                    pPcm->dwRetrySGBTimer = 0L;
                }
            }

            if (pPcm->bRetryMGU) // 需要重发MGU
            {
                if (++pPcm->dwRetryMGUTimer == C_TIME_10S)
                {
                    SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_MGU, 1, 0, NULL);
                    SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_MGU, 1, 0, NULL);
                    pPcm->dwRetryMGUTimer = 0L;
                }
            }

            if (pPcm->bRetryHGU) // 需要重发HGU
            {
                if (++pPcm->dwRetryHGUTimer == C_TIME_10S)
                {
                    SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_HGU, 1, 0, NULL);
                    SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_HGU, 1, 0, NULL);
                    pPcm->dwRetryHGUTimer = 0L;
                }
            }

            if (pPcm->bRetrySGU) // 需要重发SGU
            {
                if (++pPcm->dwRetrySGUTimer == C_TIME_10S)
                {
                    SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_SGU, 1, 0, NULL);
                    SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_SGU, 1, 0, NULL);
                    pPcm->dwRetrySGUTimer = 0L;
                }
            }
        }
        else
        {
            for (int n = 0; n < PcmInfo[pPcm->ucLocalPcmNo].wBeginRangeCnt; n++)
            {
                ts = (PcmInfo[pPcm->ucLocalPcmNo].wStBeginRange[n] >> 8) & 0xff;
                range = PcmInfo[pPcm->ucLocalPcmNo].wStBeginRange[n] & 0xff;

				dwStatus = 0;
				for (i = ts;i <= ts + range;i++)
				{
					dwStatus |= (1 << (i - ts));
				}
#ifdef CONVERTHIGHLOW
				dw = dwStatus;
				p_convert_ch = (PUCHAR) (&dw);
				convert_ch = p_convert_ch[0];
				p_convert_ch[0] = p_convert_ch[3];
				p_convert_ch[3] = convert_ch;
				convert_ch = p_convert_ch[1];
				p_convert_ch[1] = p_convert_ch[2];
				p_convert_ch[2] = convert_ch;
				dwStatus = dw;
#endif

                if (pPcm->bRetryGRS1[n]) // 重发GRSn
                {
                    if (++pPcm->dwRetryGRS1Timer[n] == C_TIME_10S)
                    {
						if ((PcmInfo[pPcm->ucLocalPcmNo].wPcmLinkStatus & 0x0002) == 0x0)
                    	{
                        		SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_GRS, ts, range, NULL);
                        		SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_GRS, ts, range, NULL);
                    	}
                        pPcm->dwRetryGRS1Timer[n] = 0L;
                    }
                }

                if (pPcm->bRetryMGB1[n]) // 重发MGBn
                {
                    if (++pPcm->dwRetryMGB1Timer[n] == C_TIME_10S)
                    {
                        SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_MGB, ts, range, (PUCHAR)&dwStatus);
                        SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_MGB, ts, range, (PUCHAR)&dwStatus);
                        pPcm->dwRetryMGB1Timer[n] = 0L;
                    }
                }


                if (pPcm->bRetryHGB1[n]) // 重发HGBn
                {
                    if (++pPcm->dwRetryHGB1Timer[n] == C_TIME_10S)
                    {
                        SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_HGB, ts, range, (PUCHAR)&dwStatus);
                        SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_HGB, ts, range, (PUCHAR)&dwStatus);
                        pPcm->dwRetryHGB1Timer[n] = 0L;
                    }
                }


                if (pPcm->bRetrySGB1[n]) // 重发SGBn
                {
                    if (++pPcm->dwRetrySGB1Timer[n] == C_TIME_10S)
                    {
                        SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_SGB, ts, range, (PUCHAR)&dwStatus);
                        SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_SGB, ts, range, (PUCHAR)&dwStatus);
                        pPcm->dwRetrySGB1Timer[n] = 0L;
                    }
                }


                if (pPcm->bRetryMGU1[n]) // 重发MGUn
                {
                    if (++pPcm->dwRetryMGU1Timer[n] == C_TIME_10S)
                    {
                        SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_MGU, ts, range, (PUCHAR)&dwStatus);
                        SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_MGU, ts, range, (PUCHAR)&dwStatus);
                        pPcm->dwRetryMGU1Timer[n] = 0L;
                    }
                }

                if (pPcm->bRetryHGU1[n]) // 重发HGUn
                {
                    if (++pPcm->dwRetryHGU1Timer[n] == C_TIME_10S)
                    {
                        SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_HGU, ts, range, (PUCHAR)&dwStatus);
                        SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_HGU, ts, range, (PUCHAR)&dwStatus);
                        pPcm->dwRetryHGU1Timer[n] = 0L;
                    }
                }

                if (pPcm->bRetrySGU1[n]) // 重发SGUn
                {
                    if (++pPcm->dwRetrySGU1Timer[n] == C_TIME_10S)
                    {
                        SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_SGU, ts, range, (PUCHAR)&dwStatus);
                        SendGRM_XXX(pPcm->ucLocalPcmNo, C_TUP_SGU, ts, range, (PUCHAR)&dwStatus);
                        pPcm->dwRetrySGU1Timer[n] = 0L;
                    }
                }
            }
        }
	}//end of for(u=0; u<TupCfg.wMaxTupPcm; u++)

    for (w = 0; w < TupCfg.wMaxCic; w++)
    {
        pCic = TupCfg.pCicInfo + w;

        /*switch(++pCic->CallOp.dwTimeCnt)
        {
         case C_TIME_2S://added by liuby 04.7.25 for 等待设置主叫号码
         case C_TIME_5S:
         case C_TIME_10S:
         case C_TIME_20S:
         case C_TIME_30S:
         case C_TIME_40S:
         case C_TIME_50S:
         case C_TIME_60S:
          OnCicEvnt(E_TUP_TIMER, pCic, NULL, (WORD)(pCic->CallOp.dwTimeCnt));
          break;
        }*/
        pCic->CallOp.dwTimeCnt++;
        OnCicEvnt(E_TUP_TIMER, pCic, NULL, (WORD)(pCic->CallOp.dwTimeCnt));

        //modified by mengjin for 070903-bug-保定创进-配置项"MaxWaitAutoDialAnswerTime"不精确,2007.9.3

    }

}


UCHAR CharToTupPhoNum(char c)
{
    //+++begin+++ masked by xxb,for TUP地址信号增加备用信号,2005.06.27
    /* switch(c)
     {
     case '0': return 0x00;
     case '1': return 0x01;
     case '2': return 0x02;
     case '3': return 0x03;
     case '4': return 0x04;
     case '5': return 0x05;
     case '6': return 0x06;
     case '7': return 0x07;
     case '8': return 0x08;
     case '9': return 0x09;
     default:  return 0xff;
     }*/
    //+++end+++ masked by xxb,for TUP地址信号增加备用信号,2005.06.27

    //+++begin+++ added by xxb,for TUP地址信号增加备用信号,2005.06.27
    if (c == 0 || c == 0xf) return 0xff;

    for (int i = 0;i < 16;i++)
    {
        if (TupCfg.AddressSignal[i] == c) return i;
    }

    return 0xff;

    //+++end+++ added by xxb,for TUP地址信号增加备用信号,2005.06.27
}

//DESCRIPTION:
// check if digital trunk using SS7 exists
UCHAR CheckTupSupport()
{
    int k;

	TupCfg.wMaxTupPcm = 0;

    for (k = 0; k < nMaxPcm; k++)
    {
        if (PcmInfo[k].nState != PCM_USABLE) continue;

        if (PcmInfo[k].nBId != -1)
        {
            if (Board[PcmInfo[k].nBId].bRunAsSpy)continue;//added by ouyang for spy,2003.7.28
        }

        if ((PcmInfo[k].nSSx == 7)
                && (PcmInfo[k].nSs7_XUP == 0)) //是TUP added by ouyang for isup,2003.9.20
        {
			TupCfg.wMaxTupPcm ++;
        }
    }

	return TupCfg.wMaxTupPcm;
}

void ClearPcmCounter(PTUP_PCM p)
{
    p->ucRxMGUCnt                 = 0L;
    p->ucRxHGUCnt                 = 0L;
    p->ucRxSGUCnt                 = 0L;
    p->ucRxMGBCnt                 = 0L;
    p->ucRxHGBCnt                 = 0L;
    p->ucRxSGBCnt                 = 0L;
    p->dwRxMGBTimerCnt            = 0L;
    p->dwRxHGBTimerCnt            = 0L;
    p->dwRxSGBTimerCnt            = 0L;
    p->dwRxMGUTimerCnt            = 0L;
    p->dwRxHGUTimerCnt            = 0L;
    p->dwRxSGUTimerCnt            = 0L;

    p->ucRxGRSCnt                 = 0L;
    p->ucRxGRSTimer               = 0L;

    p->bRetryGRS      = FALSE;
    p->dwRetryGRSTimer            = 0L;
    p->bRetryMGB      = FALSE;
    p->dwRetryMGBTimer            = 0L;
    p->bRetryHGB      = FALSE;
    p->dwRetryHGBTimer            = 0L;
    p->bRetrySGB      = FALSE;
    p->dwRetrySGBTimer            = 0L;
    p->bRetryMGU      = FALSE;
    p->dwRetryMGUTimer            = 0L;
    p->bRetryHGU      = FALSE;
    p->dwRetryHGUTimer            = 0L;
    p->bRetrySGU      = FALSE;
    p->dwRetrySGUTimer            = 0L;

    for (int i = 0; i < 16; i++)
    {
        p->bRetryGRS1[i] = FALSE;
        p->dwRetryGRS1Timer[i] = 0L;
        p->bRetryMGB1[i] = FALSE;
        p->dwRetryMGB1Timer[i] = 0L;
        p->bRetryHGB1[i] = FALSE;
        p->dwRetryHGB1Timer[i] = 0L;
        p->bRetrySGB1[i] = FALSE;
        p->dwRetrySGB1Timer[i] = 0L;
        p->bRetryMGU1[i] = FALSE;
        p->dwRetryMGU1Timer[i] = 0L;
        p->bRetryHGU1[i] = FALSE;
        p->dwRetryHGU1Timer[i] = 0L;
        p->bRetrySGU1[i] = FALSE;
        p->dwRetrySGU1Timer[i] = 0L;
    }
}

BOOL InitTupPcmInfo()
{
    PTUP_PCM p;
	int k,tot,u;

	TupCfg.pTupPcm = (PTUP_PCM) GlobalAlloc(GPTR, TupCfg.wMaxTupPcm*sizeof(TUP_PCM));

    if (TupCfg.pTupPcm == NULL)
    {
        strcpy(szSsmErrMsg, "Init Failure: not enough memory for TUP-PCM list!");
		debug_print(LOG_ERR,szSsmErrMsg);
        return FALSE;
    }
	memset(TupCfg.pTupPcm, 0, TupCfg.wMaxTupPcm*sizeof(TUP_PCM));

    for (k = 0; k < MAX_TUP_LINK; k++)
        TupCfg.wLocalPcmNoToPcmIdx[k] = INVALID_PCM_INDEX;

    for (k = 0, tot = 0; k < nMaxPcm; k++)
    {
        if (PcmInfo[k].nState != PCM_USABLE) continue;

        if (PcmInfo[k].nBId != -1)
        {
            if (Board[PcmInfo[k].nBId].bRunAsSpy)continue;//added by ouyang for spy,2003.7.28
        }

        if ((PcmInfo[k].nSSx == 7)
                && (PcmInfo[k].nSs7_XUP == 0)) //是TUP added by ouyang for isup,2003.9.20
        {
            p = TupCfg.pTupPcm + tot;

            p->ucLocalPcmNo = (UCHAR) k;
            p->ucIsSs7Link = (PcmInfo[k].bTS16AsCircuit) ? 0 : 1;

            TupCfg.wLocalPcmNoToPcmIdx[k] = tot;

            tot++;
        }
    }

	for(u=0; u<TupCfg.wMaxTupPcm; u++)
    {
        p = TupCfg.pTupPcm + u;

        p->dwBlockRemoteWithHGBStatus = BLOCKREMOTE_Unblocked;
        p->dwBlockRemoteWithMGBStatus = BLOCKREMOTE_Unblocked;
        p->dwBlockRemoteWithSGBStatus = BLOCKREMOTE_Unblocked;

        p->dwLocalBlockReason = 0L;
        p->dwUnavailableFlag  = 0x03; //appended by cxg, 2002.09.02

        ClearPcmCounter(p);

        p->wState = S_PCM_UNAVAILABLE;
        p->wTupPcmSync = 0xffff;  // appended by cxg for V3.31,南京
    }

    return TRUE;
}


BOOL ReadPhoNumInfo(LPSTR lpstrCfgFile)
{
    WORD w, i;
    char strRead[50], lpKey[50], szErrReason[200];
    char strPreMsg[300];  //added by xxh for error msg, 2004.6.25
    int n1, n2, k;
    UCHAR ucParaCnt;//added by yxh for 改进SS7收号规则, 2003.11.14
    int n3;//added by yxh for 改进SS7收号规则, 2003.11.14
    int n4;//Appended by xxb,for 按配置长度收取被叫号码,2003.11.27

    char lpSec[100];
    lstrcpy(lpSec, "TUP");
    wsprintf(strPreMsg, "%s", szSsmErrMsg); //added by xxh for error msg, 2004.6.25
    wsprintf(szSsmErrMsg, "Initialization failed: errors found in the configuration file: \n\n%s\n[%s]\n", lpstrCfgFile, lpSec); //addd by wangjiang for 不再输出中文错误信息 2003.9.1

    //+++begin+++ added by xxb,for TUP地址信号增加备用信号,2005.06.27
    TupCfg.AddressSignal[0] = '0';
    TupCfg.AddressSignal[1] = '1';
    TupCfg.AddressSignal[2] = '2';
    TupCfg.AddressSignal[3] = '3';
    TupCfg.AddressSignal[4] = '4';
    TupCfg.AddressSignal[5] = '5';
    TupCfg.AddressSignal[6] = '6';
    TupCfg.AddressSignal[7] = '7';
    TupCfg.AddressSignal[8] = '8';
    TupCfg.AddressSignal[9] = '9';
    TupCfg.AddressSignal[10] = 0;
    TupCfg.AddressSignal[11] = 0;
    TupCfg.AddressSignal[12] = 0;
    TupCfg.AddressSignal[13] = 0;
    TupCfg.AddressSignal[14] = 0;
    TupCfg.AddressSignal[15] = 0xf;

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

        if (dwResult && strlen(strRead) > 0) TupCfg.AddressSignal[i] = strRead[0];
    }//+++end+++ added by xxb,for TUP地址信号增加备用信号,2005.06.27

    //------------------------------------------------------------------
    // read call-out-parameters from configuration file
    //------------------------------------------------------------------

    //+++START+++ added by yxh for TupWaitRemotePickUp, 2005.06.07
    TupCfg.wTupMaxWaitAutoDialAnswerTime = (BOOL) GetPrivateProfileInt(lpSec, "MaxWaitAutoDialAnswerTime", 60, lpstrCfgFile);

    TupCfg.wTupMaxWaitAutoDialAnswerTime = (TupCfg.wTupMaxWaitAutoDialAnswerTime * 1000) / 8;

    //+++ END +++ added by yxh for TupWaitRemotePickUp, 2005.06.07

    TupCfg.bDVTupCallProc = (UCHAR) GetPrivateProfileInt(lpSec, "DebugViewTupCallProc", 0, lpstrCfgFile);

    GetPrivateProfileString(lpSec, "CalloutIAM_MsgPntr", "0x0000", strRead, 10, lpstrCfgFile);

    sscanf(strRead, "%x", &n1);

    TupCfg.wCalloutIAM_MsgPntr = (WORD) n1;

    GetPrivateProfileString(lpSec, "CalloutIAM_CAT", "0x18", strRead, 10, lpstrCfgFile);

    sscanf(strRead, "%x", &n1);

    TupCfg.ucCalloutIAM_CAT = (UCHAR) n1;

	//+++start+++ added by fw for SC-4355, 2010.3.11
	GetPrivateProfileString(lpSec, "CallerAddrInd", "0x02", strRead, 10, lpstrCfgFile);
	sscanf(strRead, "%x", &n1);
	TupCfg.ucCallerAddrInd = (UCHAR) n1;
	//+++end+++ added by fw for SC-4355, 2010.3.11

    GetPrivateProfileString(lpSec, "CalloutCallerId", "", strRead, 50, lpstrCfgFile); //modified by yjl for SC-1565,2008.9.4

    w = strlen(strRead);

    if (w >= TxTUPCallerIdBUFSIZE) //modified by yjl for SC-1565,2008.9.4
    {
        wsprintf(szErrReason, "CalloutCallerId=%s\n\nlength=%d of caller-ID out of range!", strRead,w);
        strcat(szSsmErrMsg, szErrReason);
		debug_print(LOG_ERR,szSsmErrMsg);
        return FALSE;
    }

    memset(TupCfg.szCalloutCallerId, 0, TxTUPCallerIdBUFSIZE);

    for (i = 0; i < w; i++)
    {
        // if(strRead[i]<0x30 && strRead[i]>0x39) //masked by xxb,for TUP地址信号增加备用信号,2005.06.27
        if (CharToTupPhoNum(strRead[i]) == 0xff) //added by xxb,for TUP地址信号增加备用信号,2005.06.27
        {
            wsprintf(szErrReason, "CalloutCallerId=%s\n\nphone number must be 0..9!", strRead);
            strcat(szSsmErrMsg, szErrReason);
            return FALSE;
        }

        TupCfg.szCalloutCallerId[i] = strRead[i];
    }


	//格式CalloutCallerId[n] 优先于格式CalloutCallerId
	//modify by yy for SC-5855
	for (k = 0; k < nMaxPcm; k++)
    {
		wsprintf(lpKey, "CalloutCallerId[%d]",k);

		GetPrivateProfileString(lpSec, lpKey, "Unknown", strRead, 50, lpstrCfgFile);
		
		WORD w = strlen(strRead);
		
		if (w >= TxTUPCallerIdBUFSIZE) //modified by yjl for SC-1565,2008.9.4
		{
			wsprintf(szErrReason, "CalloutCallerId[%d]=%s\n\nlength=%d of caller-ID out of range!", k, strRead, w);
			strcat(szSsmErrMsg, szErrReason);
			debug_print(LOG_ERR,szSsmErrMsg);
			return FALSE;
		}
		
		memset(TupCfg.szCalloutCallerIdPcm[k], 0, TxTUPCallerIdBUFSIZE);
		
		//如果当前Pcm没有找到配置项CalloutCallerId[k] 则使用CalloutCallerId
		if (strcmp(strRead,"Unknown"))
		{
			for (WORD i = 0; i < w; i++)
			{
				if (CharToTupPhoNum(strRead[i]) == 0xff) //added by xxb,for TUP地址信号增加备用信号,2005.06.27
				{
					wsprintf(szErrReason, "CalloutCallerId=%s\n\nphone number must be 0..9!", strRead);
					strcat(szSsmErrMsg, szErrReason);
					debug_print(LOG_ERR,szSsmErrMsg);
					return FALSE;
				}
				TupCfg.szCalloutCallerIdPcm[k][i] = strRead[i];
			}
		}
		else
		{
			lstrcpy(TupCfg.szCalloutCallerIdPcm[k],TupCfg.szCalloutCallerId);
		}
	}
	//modify by yy for SC-5855

    //+++BEGIN+++ Appended by xxb,for 发送IAI主叫信息指示位可配置,2003.11.27

#ifdef OS_UNIX
    unsigned int uc;

#elif defined(OS_MSWIN)
    UCHAR uc;

#endif
    GetPrivateProfileString(lpSec, "CallingIndicatorBit", "0x10", strRead, 10, lpstrCfgFile);

    sscanf(strRead, "%x", &uc);

    if (uc&0x04) TupCfg.ucCallingIndicatorBit = 0x04;
    else   TupCfg.ucCallingIndicatorBit = 0x10;

    //+++END+++ Appended by xxb,for 发送IAI主叫信息指示位可配置,2003.11.27

    //added by ouyang for send ST Signal,2003.3.20
    TupCfg.ucSendSTSignal = (UCHAR) GetPrivateProfileInt(lpSec, "SetSTSignal", 0, lpstrCfgFile);

	TupCfg.ucSendCalledSTSignal = (UCHAR) GetPrivateProfileInt(lpSec, "SetCalledSTSignal", 0, lpstrCfgFile);//added by yy for OS-1728, 2012.08.02

    TupCfg.ucSendGRMRange = (UCHAR) GetPrivateProfileInt(lpSec, "SendGRMRange", 1, lpstrCfgFile);

    //------------------------------------------------------------------
    // read call-in-parameters from configuration file
    //------------------------------------------------------------------



    TupCfg.bAutoSendACM = (BOOL) GetPrivateProfileInt(lpSec, "AutoSendACM", 1, lpstrCfgFile);

    //+++START+++ added by yushu for 060918-BUG-深圳天资-TUP中在接收GRA时临时忽略状态指示域
    TupCfg.IgnoreBlockInGra = GetPrivateProfileInt(lpSec, "IgnoreBlockInGra", 0, lpstrCfgFile);

    //+++ END +++ added by yushu for 060918-BUG-深圳天资-TUP中在接收GRA时临时忽略状态指示域
    //++Start++added by liuby for 等待设置主叫号码 04.7.27
    TupCfg.bAutoSendGSM = (BOOL) GetPrivateProfileInt(lpSec, "AutoSendGSM", 1, lpstrCfgFile);

    //++End++added by liuby for 等待设置主叫号码 04.7.27

    //++Start++added by liuby for 04.8.2
    TupCfg.ucOriginalCalleeAddrInd = (UCHAR) GetPrivateProfileInt(lpSec, "OriginalCalleeAddrInd", 0x02, lpstrCfgFile);

    //++End++added by liuby for 04.8.2

    GetPrivateProfileString(lpSec, "DefaultACM", "0x05", strRead, 20, lpstrCfgFile);

    sscanf(strRead, "%x", &n1);

    TupCfg.ucDefaultACM = (UCHAR)n1;

    //+++BEGIN+++ Added by xxb,for GRQ repuest type indicators can config,2003.12.22
    GetPrivateProfileString(lpSec, "ReqTypeIndicators", "0x3", strRead, 20, lpstrCfgFile);

    sscanf(strRead, "%x", &n1);

    TupCfg.ucReqTypeIndicators = ((UCHAR)n1) & 0x3f;

    //+++END+++ Added by xxb,for GRQ repuest type indicators can config,2003.12.22

    TupCfg.ucDefaultRcvPhoNumLen = (UCHAR) GetPrivateProfileInt(lpSec, "DefaultRcvPhoNumLen", 0, lpstrCfgFile);

    if (TupCfg.ucDefaultRcvPhoNumLen > 40)
    {
        wsprintf(szErrReason, "DefaultRcvPhoNumLen=%d\n\nValue of DefaultRcvPhoNumLen out of range!", TupCfg.ucDefaultRcvPhoNumLen);
        strcat(szSsmErrMsg, szErrReason);
		debug_print(LOG_ERR,szSsmErrMsg);
        return FALSE;
    }

    if (TupCfg.ucDefaultRcvPhoNumLen) // 采用定长收号方式
    {
        //Appended by xxb,for 按配置长度收取被叫号码,2003.11.27
        TupCfg.bRcvPhoNumCfgLen = (BOOL) GetPrivateProfileInt(lpSec, "RcvPhoNumCfgLen", 0, lpstrCfgFile);

        TupCfg.bNeedCallerId = (BOOL) GetPrivateProfileInt(lpSec, "DefaultRcvCallerID", 0, lpstrCfgFile);
    }
    else if (!(TupCfg.wMaxRule = (WORD)GetPrivateProfileInt(lpSec, "MaxPhoNumRule", 0, lpstrCfgFile)))
    {
        wsprintf(szErrReason, "MaxPhoNumRule=%d\n\nMaxPhoNumRule must be specified with value greater than 0!", TupCfg.wMaxRule);
        strcat(szSsmErrMsg, szErrReason);
		debug_print(LOG_ERR,szSsmErrMsg);
        return FALSE;
    }
    else
    {
        if ((TupCfg.pRule = (PTUP_RULE)GlobalAlloc(GPTR, TupCfg.wMaxRule * sizeof(TUP_RULE))) == NULL)
        {
            strcpy(szSsmErrMsg, "Init Failure: not enough memory for TUP phone number rule list!");
			debug_print(LOG_ERR,szSsmErrMsg);
            return FALSE;
        }

        TupCfg.ucMaxPrefixLen = 0;

        for (w = 0; w < TupCfg.wMaxRule; w++)
        {
            PCHAR pC;
            PTUP_RULE p = TupCfg.pRule + w;
            sprintf(lpKey, "Rule[%d]", w);

            GetPrivateProfileString(lpSec, lpKey, "", strRead, 40, lpstrCfgFile);
            pC = strRead;

            if (strlen(strRead) == 0)
            {
                TupCfg.pRule = (PTUP_RULE) GlobalFree((HGLOBAL)TupCfg.pRule);
                wsprintf(szErrReason, "%s=\n\n%s must be specified!", lpKey, lpKey);
                strcat(szSsmErrMsg, szErrReason);
				debug_print(LOG_ERR,szSsmErrMsg);
                return FALSE;
            }
            else if (strRead[0] != '"' || strstr(&strRead[1], "\"") == NULL)
            {
                TupCfg.pRule = (PTUP_RULE) GlobalFree((HGLOBAL)TupCfg.pRule);
                wsprintf(szErrReason, "%s=%s\n\nprefix-format error!", lpKey, strRead);
                strcat(szSsmErrMsg, szErrReason);
				debug_print(LOG_ERR,szSsmErrMsg);
                return FALSE;
            }

            pC = strRead + 1;

            p->ucPrefixLen = 0;
            memset(p->szPrefix, 0, TUP_MAX_PREFIX);

            while (*pC != '"' && p->ucPrefixLen < TUP_MAX_PREFIX)
            {
                if (*pC < 0x30 || *pC > 0x39)
                {
                    TupCfg.pRule = (PTUP_RULE) GlobalFree((HGLOBAL)TupCfg.pRule);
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
                TupCfg.pRule = (PTUP_RULE) GlobalFree((HGLOBAL)TupCfg.pRule);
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
                n4 = 0;//Appended by xxb,for 按配置长度收取被叫号码,2003.11.27
            }
            else if (ucParaCnt == 2)
            {
                sscanf(pC, "%d,%d,%d", &n1, &n2, &n3);
                n4 = 0;//Appended by xxb,for 按配置长度收取被叫号码,2003.11.27
            }

            //+++BEGIN+++ Appended by xxb,for 按配置长度收取被叫号码,2003.11.27
            else if (ucParaCnt == 3)
            {
                sscanf(pC, "%d,%d,%d,%d", &n1, &n2, &n3, &n4);
            }

            //+++END+++ Appended by xxb,for 按配置长度收取被叫号码,2003.11.27
            else
            {
                TupCfg.pRule = (PTUP_RULE) GlobalFree((HGLOBAL)TupCfg.pRule);
                wsprintf(szErrReason, "%s=%s\n\nprefix-format error!!", lpKey, strRead);
                strcat(szSsmErrMsg, szErrReason);
				debug_print(LOG_ERR,szSsmErrMsg);
                return FALSE;
            }

            p->ucMaxPhoNum = (UCHAR) n1;

            p->bNeedCallerId = (UCHAR) n2;
            p->bPhoNumIsUnfixed = (UCHAR) n3;
            p->bRcvPhoNumCfgLen = n4; //Appended by xxb,for 按配置长度收取被叫号码,2003.11.27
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
                TupCfg.pRule = (PTUP_RULE) GlobalFree((HGLOBAL)TupCfg.pRule);
                wsprintf(szErrReason, "%s=%s\n\nMaxPhoNum must be greater or equal to length of prefix!", lpKey, strRead);
                strcat(szSsmErrMsg, szErrReason);
				debug_print(LOG_ERR,szSsmErrMsg);
                return FALSE;
            }

            if (p->ucPrefixLen > TupCfg.ucMaxPrefixLen)
                TupCfg.ucMaxPrefixLen = p->ucPrefixLen;
        }
    }

    //added by mengjin for RingToPending,2005.7.11
    TupCfg.bRingToPending = (BOOL) GetPrivateProfileInt(lpSec, "RingToPending", 0, lpstrCfgFile);

    //added by wy for HangupRingSendCBK,added by cxq for Linux to window, 2006.01.18
    TupCfg.bHangupRingSendCBK = GetPrivateProfileInt(lpSec, "HangupRingSendCBK", 0, lpstrCfgFile);

    // +++begin+++ added by xxb, for TUP设置了主叫发送IAM, 2005.07.19
    TupCfg.nConnectReqMsg = GetPrivateProfileInt(lpSec, "ConnectReqMsg", 0, lpstrCfgFile);

    if (TupCfg.nConnectReqMsg < 0 || TupCfg.nConnectReqMsg > 2) //set default.
    {
        TupCfg.nConnectReqMsg = 0;
    }// ++end+++ added by xxb, for TUP设置了主叫发送IAM, 2005.07.19

    //wsprintf(szSsmErrMsg,"");    //masked by xxh for error msg, 2004.6.25
    wsprintf(szSsmErrMsg, "%s", strPreMsg); //added by xxh for error msg, 2004.6.25
	debug_print(LOG_INFO,szSsmErrMsg);
    return TRUE;
}

BOOL InitCicInfo(void)
{
	int	pcm, ts;
    WORD wMaxCic;
    PCIC_INFO pCic;

    // calculate total Circuits to handle
    wMaxCic = 0;
	for(pcm=0; pcm<TupCfg.wMaxTupPcm; pcm++)
    {
        PTUP_PCM pM = TupCfg.pTupPcm + pcm;

        for (ts = 1; ts < 32; ts++)
        {
//   if(ts==16 && pM->ucIsSs7Link) continue;
            if (PcmInfo[pM->ucLocalPcmNo].nSs7SignalingTS & (1<<ts)) continue;

            wMaxCic++;
        }
    }

    TupCfg.pCicInfo = (PCIC_INFO) GlobalAlloc(GPTR, wMaxCic * sizeof(CIC_INFO));

    if (TupCfg.pCicInfo == NULL)
    {
        strcpy(szSsmErrMsg, "Init Failure: not enough memory for CIC_INFO list!");
		debug_print(LOG_ERR,szSsmErrMsg);
        return FALSE;
    }

    memset(TupCfg.pCicInfo, 0, wMaxCic*sizeof(CIC_INFO));

    for (pcm = 0; pcm < MAX_TUP_LINK; pcm++)
        for (ts = 0; ts < 32; ts++)
            TupCfg.wCicToCicIdx[pcm][ts] = INVALID_CIC_INDEX;


    TupCfg.wMaxCic = 0;
	for(pcm=0; pcm<TupCfg.wMaxTupPcm; pcm++)
    {
        PTUP_PCM pM = TupCfg.pTupPcm + pcm;

        for (ts = 1; ts < 32; ts++)
        {
//   if(ts==16 && pM->ucIsSs7Link) continue;
            if (PcmInfo[pM->ucLocalPcmNo].nSs7SignalingTS & (1<<ts)) continue;

            pCic = TupCfg.pCicInfo + TupCfg.wMaxCic;

			pCic->ucPcmMyCtrl = PcmInfo[pM->ucLocalPcmNo].nSs7MyCtrl;

            //initialize physical location for each CIC
            pCic->ucLocalPcmNo = pM->ucLocalPcmNo;

            pCic->ucTs         = ts;

            pCic->wIndex       = TupCfg.wMaxCic;

            //set physical location in CIC field in TUP-MSU to be transfered to SERVER
            ChangeCicPcm((PUCHAR)(&pCic->wCic), (WORD) pM->ucLocalPcmNo);

            ChangeCicTs((PUCHAR)(&pCic->wCic), ts);

            //create mapping: CIC <--> pCh
            PPCM_INFO pX = &PcmInfo[pM->ucLocalPcmNo];

            pCic->pCh = (pX->nBCh[ts] == -1) ? NULL : &(Board[pX->nBId].pCh[pX->nBCh[ts]]);

            if (pCic->pCh != NULL) 
			{
				pCic->pCh->wCicIndex = TupCfg.wMaxCic;
			}

            //initialize call-out parameters for each CIC
            pCic->wCalloutIAM_MsgPntr = TupCfg.wCalloutIAM_MsgPntr;

            pCic->ucCalloutIAM_CAT    = TupCfg.ucCalloutIAM_CAT;

            pCic->dwBlockRemoteCicStatus = BLOCKREMOTE_Unblocked;

            pCic->bNeedSendCFL = FALSE;

            pCic->btRemoteHangupType = C_TUP_CLF;

            pCic->bRSCTimer = FALSE;//added by ouyang for TUP不能进入空闲,2004.6.12

            pCic->wANX = 0;//added by cxq for Tup 呼叫获取摘机信息, 2006.06.21
			pCic->nMaxWaitAutoDialAnswerTime = 0;// +++start+++ added by yy for SC-5215, 2010.08.24
			pCic->bT4OutToPending = FALSE;//added by xiaxinjun for DS-11121 2012.07.06
			pCic->wIAMLength = 0;     
			memset(pCic->ucIAMContent, 0, 281);

            TupCfg.wCicToCicIdx[pM->ucLocalPcmNo][ts] = TupCfg.wMaxCic++;

			pCic->ucCallerAddrInd = TupCfg.ucCallerAddrInd;		//added by fw for SC-4355, 2010.3.11
        }
    }

    for (pCic = TupCfg.pCicInfo; pCic < TupCfg.pCicInfo + TupCfg.wMaxCic; pCic++)
    {
        pCic->ucIsUnderMyCtrl = CIC_CONTROL_UNKNOWN;
        pCic->ucACM           = TupCfg.ucDefaultACM;
        pCic->ucGRQ           = TupCfg.ucReqTypeIndicators;
    }

    return TRUE;
}


void FreeCicInfo(void)
{
	if (TupCfg.pCicInfo)
	{
		TupCfg.pCicInfo = (PCIC_INFO) GlobalFree((HGLOBAL)TupCfg.pCicInfo);
		TupCfg.pCicInfo = NULL; // added by yy for SC-3542,2009.10.28
	}
    TupCfg.wMaxCic = 0;// added by yy for SC-3542,2009.10.28
}

void FreePhoNumInfo(void)
{
    TupCfg.pRule = (PTUP_RULE) GlobalFree((HGLOBAL)TupCfg.pRule);
}

void FreeTupPcmInfo()
{
    TupCfg.pTupPcm = (PTUP_PCM) GlobalFree((HGLOBAL)TupCfg.pTupPcm);
}

void GetTupErrMsg(LPSTR lpstrErrMsg)
{
    strcpy(lpstrErrMsg, szSsmErrMsg);
}



PCHAR TranslateCicState(WORD wCallStep, PCHAR s)
{
    switch (wCallStep)
    {
    case S_CALL_STANDBY    : wsprintf(s,"S_CALL_STANDBY    "); break;
    case S_CALL_PICKUPED   : wsprintf(s,"S_CALL_PICKUPED    "); break;
    case S_CALL_RINGING    : wsprintf(s,"S_CALL_RINGING    "); break;
    case S_CALL_TALKING    : wsprintf(s,"S_CALL_TALKING    "); break;
    case S_CALL_PENDING    : wsprintf(s,"S_CALL_PENDING    "); break;
    case S_CALL_WAIT_REMOTE_PICKUP : wsprintf(s,"S_CALL_WAIT_REMOTE_PICKUP "); break;
    case S_CALL_UNAVAILABLE   : wsprintf(s,"S_CALL_UNAVAILABLE   "); break;
    case S_CALL_LOCKED    : wsprintf(s,"S_CALL_LOCKED    "); break;
    case S_CALL_RemoteBlock   : wsprintf(s,"S_CALL_RemoteBlock   "); break;
    case S_TUP_WaitPcmReset   : wsprintf(s,"S_TUP_WaitPcmReset   "); break;
    case S_TUP_WaitSAM    : wsprintf(s,"S_TUP_WaitSAM    "); break;
    case S_TUP_WaitGSM    : wsprintf(s,"S_TUP_WaitGSM    "); break;
    case S_TUP_WaitCLF    : wsprintf(s,"S_TUP_WaitCLF    "); break;
    case S_TUP_WaitPrefix   : wsprintf(s,"S_TUP_WaitPrefix   "); break;
    case S_TUP_WaitDialAnswer  : wsprintf(s,"S_TUP_WaitDialAnswer  "); break;
    case S_TUP_WaitRLG    : wsprintf(s,"S_TUP_WaitRLG    "); break;
    default:
        wsprintf(s, "unexpected S=%d", wCallStep);
        break;
    }

    return s;
}

PCHAR TranslateEvent(WORD wEvent, PCHAR s)
{
    switch (wEvent)
    {
    case E_MTP3_Usable  : wsprintf(s,"E_MTP3_Usable"); break;
    case E_MTP3_Unavailable : wsprintf(s,"E_MTP3_Unavailable"); break;
    case E_TUPPCM_Sync  : wsprintf(s,"E_TUPPCM_Sync"); break;
    case E_TUPPCM_SyncLos : wsprintf(s,"E_TUPPCM_SyncLos"); break;

    case E_PCM_RcvGRA  : wsprintf(s,"E_PCM_RcvGRA"); break;
    case E_PCM_Rcv2GRS  : wsprintf(s,"E_PCM_Rcv2GRS"); break;
    case E_PCM_RcvMGB  : wsprintf(s,"E_PCM_RcvMGB"); break;
    case E_PCM_RcvMGU  : wsprintf(s,"E_PCM_RcvMGU"); break;
    case E_PCM_RcvHGB  : wsprintf(s,"E_PCM_RcvHGB"); break;
    case E_PCM_RcvHGU  : wsprintf(s,"E_PCM_RcvHGU"); break;
    case E_PCM_RcvSGB  : wsprintf(s,"E_PCM_RcvSGB"); break;
    case E_PCM_RcvSGU  : wsprintf(s,"E_PCM_RcvSGU"); break;
    case E_PCM_ClrLclBlckFlg: wsprintf(s,"E_PCM_ClrLclBlckFlg"); break;
    case E_APP_LocalPickup : wsprintf(s,"E_APP_LocalPickup"); break;
    case E_APP_LocalHangup : wsprintf(s,"E_APP_LocalHangup"); break;
    case E_APP_AutoDial  : wsprintf(s,"E_APP_AutoDial"); break;
    case E_APP_SearchIdleCh : wsprintf(s,"E_APP_SearchIdleCh"); break;
    case E_APP_AppendPhoNum : wsprintf(s,"E_APP_AppendPhoNum"); break;
    case E_APP_SetBckStpMsg : wsprintf(s,"E_APP_SetBckStpMsg"); break;
    case E_APP_BlockLocalCic: wsprintf(s,"E_APP_BlockCircuit"); break;
    case E_TUP_TIMER  : wsprintf(s,"E_TIMER"); break;
    case E_ErrorSendMsu  : wsprintf(s,"E_ErrorSendMsu"); break;
    case C_TUP_IAM   : wsprintf(s,"IAM"); break;
    case C_TUP_IAI   : wsprintf(s,"IAI"); break;
    case C_TUP_SAM   : wsprintf(s,"SAM"); break;
    case C_TUP_SAO   : wsprintf(s,"SAO"); break;
    case C_TUP_GSM   : wsprintf(s,"GSM"); break;
    case C_TUP_COT   : wsprintf(s,"COT"); break;
    case C_TUP_CCF   : wsprintf(s,"CCF"); break;
    case C_TUP_GRQ   : wsprintf(s,"GRQ"); break;
    case C_TUP_ACM   : wsprintf(s,"ACM"); break;
    case C_TUP_CHG   : wsprintf(s,"CHG"); break;
    case C_TUP_SEC   : wsprintf(s,"SEC"); break;
    case C_TUP_CGC   : wsprintf(s,"CGC"); break;
    case C_TUP_NNC   : wsprintf(s,"NNC"); break;
    case C_TUP_ADI   : wsprintf(s,"ADI"); break;
    case C_TUP_CFL   : wsprintf(s,"CFL"); break;
    case C_TUP_SSB   : wsprintf(s,"SSB"); break;
    case C_TUP_UNN   : wsprintf(s,"UNN"); break;
    case C_TUP_LOS   : wsprintf(s,"LOS"); break;
    case C_TUP_SST   : wsprintf(s,"SST"); break;
    case C_TUP_ACB   : wsprintf(s,"ACB"); break;
    case C_TUP_DPN   : wsprintf(s,"DPN"); break;
    case C_TUP_EUM   : wsprintf(s,"EUM"); break;
    case C_TUP_ANU   : wsprintf(s,"ANU"); break;
    case C_TUP_ANC   : wsprintf(s,"ANC"); break;
    case C_TUP_ANN   : wsprintf(s,"ANN"); break;
    case C_TUP_CBK   : wsprintf(s,"CBK"); break;
    case C_TUP_CLF   : wsprintf(s,"CLF"); break;
    case C_TUP_RAN   : wsprintf(s,"RAN"); break;
    case C_TUP_FOT   : wsprintf(s,"FOT"); break;
    case C_TUP_CCL   : wsprintf(s,"CCL"); break;
    case C_TUP_RLG   : wsprintf(s,"RLG"); break;
    case C_TUP_BLO   : wsprintf(s,"BLO"); break;
    case C_TUP_BLA   : wsprintf(s,"BLA"); break;
    case C_TUP_UBL   : wsprintf(s,"UBL"); break;
    case C_TUP_UBA   : wsprintf(s,"UBA"); break;
    case C_TUP_CCR   : wsprintf(s,"CCR"); break;
    case C_TUP_RSC   : wsprintf(s,"RSC"); break;
    case C_TUP_MGB   : wsprintf(s,"MGB"); break;
    case C_TUP_MBA   : wsprintf(s,"MBA"); break;
    case C_TUP_MGU   : wsprintf(s,"MGU"); break;
    case C_TUP_MUA   : wsprintf(s,"MUA"); break;
    case C_TUP_HGB   : wsprintf(s,"HGB"); break;
    case C_TUP_HBA   : wsprintf(s,"HBA"); break;
    case C_TUP_HGU   : wsprintf(s,"HGU"); break;
    case C_TUP_HUA   : wsprintf(s,"HUA"); break;
    case C_TUP_GRS   : wsprintf(s,"GRS"); break;
    case C_TUP_GRA   : wsprintf(s,"GRA"); break;
    case C_TUP_SGB   : wsprintf(s,"SGB"); break;
    case C_TUP_SBA   : wsprintf(s,"SBA"); break;
    case C_TUP_SGU   : wsprintf(s,"SGU"); break;
    case C_TUP_SUA   : wsprintf(s,"SUA"); break;
    case C_TUP_ACC   : wsprintf(s,"ACC"); break;
    case C_TUP_MPM   : wsprintf(s,"MPM"); break;
    case C_TUP_OPR   : wsprintf(s,"OPR"); break;
    case C_TUP_SLB   : wsprintf(s,"SLB"); break;
    case C_TUP_STB   : wsprintf(s,"STB"); break;
    case C_TUP_MAL   : wsprintf(s,"MAL"); break;
    default:
        wsprintf(s, "undefined E=%d", wEvent);
        break;
    }

    return s;
}

#ifdef _DEBUG
//void WriteTupErrorLog(int nCh, WORD wState, WORD wEvent)
#define WriteTupErrorLog(pcm, ts, wState, wEvent) \
    { \
        wsprintf(szDVStr, "<TUP@OnCicEvnt> ERROR: pcm_%u ts_%u rcv \"%s\" when \"%s\"", \
                 (pcm), \
                 (ts), \
                 TranslateEvent((wEvent), szDVStr0), \
                 TranslateCicState((wState), szDVStr1)); \
				 debug_print(LOG_ERR,szDVStr);\
    }
#else
#define WriteTupErrorLog(pcm, ts, wState, wEvent) {}
#endif

#ifdef _DEBUG
//void WriteTupWarningLog(int nCh, WORD wState, WORD wEvent)
#define WriteTupWarningLog(pcm, ts, wState, wEvent) \
    { \
        wsprintf(szDVStr, "<TUP@OnCicEvnt> WARNING: pcm_%u ts=%u rcv \"%s\" when \"%s\"", \
                 (pcm), \
                 (ts), \
                 TranslateEvent((wEvent), szDVStr0), \
                 TranslateCicState((wState), szDVStr1)); \
				 debug_print(LOG_WARNING,szDVStr);\
    }
#else
#define WriteTupWarningLog(pcm, ts, wState, wEvent) {}
#endif

void GenerateBlockByRemoteCicEvent(WORD wEvent, PTUP_PCM p, PTUP_MSU pTupMsu)
{
    WORD wCicId;
    UCHAR u, ucTs, ucRange;

    ucTs    = GetCicTs((PUCHAR)(&pTupMsu->wCic));
    ucRange = pTupMsu->Ex.ucRange;

    if (ucTs >= 32 || ucRange >= 32) return;

    if (ucRange == 0)
    {
        for (u = ucTs; u < 32; u++)
        {
            wCicId = TupCfg.wCicToCicIdx[p->ucLocalPcmNo][u];

            if (wCicId == INVALID_CIC_INDEX) continue;

            OnCicEvnt(wEvent, TupCfg.pCicInfo + wCicId, NULL, 0);
        }
    }
    else
    {
        for (u = ucTs; u <= ucTs + ucRange; u++)
        {
            if (u >= 32) return;

            wCicId = TupCfg.wCicToCicIdx[p->ucLocalPcmNo][u];

            if (wCicId == INVALID_CIC_INDEX) continue;

            //检查MGB/HGB/SGB、MGU/HGU/SGU中的状态字段

            if (GetGRMStatusBit(ucTs, &(pTupMsu->Ex.ucEx[1]), u))
                OnCicEvnt(wEvent, TupCfg.pCicInfo + wCicId, NULL, 0);
        }
    }
}

UCHAR GetGRMStatusBit(UCHAR ucStartCic, PUCHAR pucStatusField, UCHAR ucCic)
{
    UCHAR ucBytePos, ucBitPos;


    ucBytePos = (ucCic - ucStartCic) / 8;
    ucBitPos  = (ucCic - ucStartCic) % 8;
    return pucStatusField[ucBytePos] & (0x01 << ucBitPos);
}

void GenerateRcvGRACicEvent(PTUP_PCM p, PTUP_MSU pTupMsu)
{
    WORD wCicId;
    UCHAR u, ucTs, ucRange;

    ucTs    = GetCicTs((PUCHAR)(&pTupMsu->wCic));
    ucRange = pTupMsu->Ex.ucRange;

    if (ucTs >= 32 || ucRange >= 32) return;

    if (ucRange == 0)
    {
        for (u = ucTs; u < 32; u++)
        {
            wCicId = TupCfg.wCicToCicIdx[p->ucLocalPcmNo][u];

            if (wCicId == INVALID_CIC_INDEX) continue;

            OnCicEvnt(E_PCM_RcvGRA, TupCfg.pCicInfo + wCicId, NULL, 0);
        }
    }
    else
    {
        for (u = ucTs; u <= ucTs + ucRange; u++)
        {
            if (u >= 32) return;

            wCicId = TupCfg.wCicToCicIdx[p->ucLocalPcmNo][u];

            if (wCicId == INVALID_CIC_INDEX) continue;

            OnCicEvnt(E_PCM_RcvGRA, TupCfg.pCicInfo + wCicId, NULL, 0);

            //+++START+++ added by yushu for 060918-BUG-深圳天资-TUP中在接收GRA时临时忽略状态指示域
            if (!TupCfg.IgnoreBlockInGra)
            {
                //+++ END +++ added by yushu for 060918-BUG-深圳天资-TUP中在接收GRA时临时忽略状态指示域
                //处理GRA中的状态字段
                if (GetGRMStatusBit(ucTs, &(pTupMsu->Ex.ucEx[1]), u))
                    OnCicEvnt(E_PCM_RcvMGB, TupCfg.pCicInfo + wCicId, NULL, 0);

                //+++START+++ added by yushu for 060918-BUG-深圳天资-TUP中在接收GRA时临时忽略状态指示域
            }

            //+++ END +++ added by yushu for 060918-BUG-深圳天资-TUP中在接收GRA时临时忽略状态指示域
        }
    }
}


void GenerateCicEvent(WORD wEvent, WORD wCicPcm, WORD wCicTs, UCHAR ucRange)
{
    WORD i, wCicId;

// if (wCicTs==1 && PcmInfo[wCicPcm].nSs7SignalingTS==1)  wCicTs = 2;

    if (wCicTs >= 32 || ucRange >= 32) return;

    if (ucRange == 0)
    {
        for (i = wCicTs; i < 32; i++)
        {
            wCicId = TupCfg.wCicToCicIdx[wCicPcm][i];

            if (wCicId == INVALID_CIC_INDEX) continue;

            if (!(PcmInfo[wCicPcm].dwSTUsed & (1 << i))) continue;

            OnCicEvnt(wEvent, TupCfg.pCicInfo + wCicId, NULL, 0);
        }
    }
    else
    {
        for (i = wCicTs; i <= wCicTs + ucRange; i++)
        {
            if (i >= 32) return;

            wCicId = TupCfg.wCicToCicIdx[wCicPcm][i];

            if (wCicId == INVALID_CIC_INDEX) continue;

            if (!(PcmInfo[wCicPcm].dwSTUsed & (1 << i))) continue;

            switch (wEvent)
            {
            case C_TUP_MGB:
            case C_TUP_HGB:
            case C_TUP_SGB:
                OnCicEvnt(wEvent, TupCfg.pCicInfo + wCicId, NULL, 0);
                break;

            default:
                OnCicEvnt(wEvent, TupCfg.pCicInfo + wCicId, NULL, 0);
                break;
            }
        }
    }
}



BOOL SendGRM_XXX(UCHAR ucLocalPcmNo, UCHAR ucH1H0, WORD wCicTs, UCHAR ucRange, PUCHAR pucStatus)
{
	int nStatusLen=0;
	int i=0;
    ChangeCicTs((PUCHAR)(&TxTupMsu.wCic), (UCHAR)wCicTs);
    ChangeCicPcm((PUCHAR)(&TxTupMsu.wCic), (WORD) ucLocalPcmNo);
    TxTupMsu.ucH1H0     = ucH1H0;
    TxTupMsu.Ex.ucRange = ucRange;

    if (pucStatus != NULL)
    {
		nStatusLen=(ucRange+7)/8+1;
		for(i=0;i<nStatusLen;i++)
		{
			TxTupMsu.Ex.ucEx[i+1] = *(pucStatus+i);
		}
        return TupSendMsu(11 + nStatusLen, &TxTupMsu);
    }
    else return TupSendMsu(11, &TxTupMsu);
}






void SendBlockGRM(UCHAR ucGRM_XXX, PTUP_PCM p)
{
	DWORD dwStatus = 0,dw;
	PUCHAR	 p_convert_ch;
	UCHAR convert_ch;
	int i=0;
    if (TupCfg.ucSendGRMRange == 0)
    {
        SendGRM_XXX(p->ucLocalPcmNo, ucGRM_XXX, 1, 0, NULL);
        SendGRM_XXX(p->ucLocalPcmNo, ucGRM_XXX, 1, 0, NULL);

        switch (ucGRM_XXX)
        {
        case C_TUP_MGB:
            p->bRetryMGB  = TRUE;
            p->dwRetryMGBTimer  = 0L;
            break;
        case C_TUP_HGB:
            p->bRetryHGB  = TRUE;
            p->dwRetryHGBTimer  = 0L;
            break;
        case C_TUP_SGB:
            p->bRetrySGB  = TRUE;
            p->dwRetrySGBTimer  = 0L;
            break;
        case C_TUP_MGU:
            p->bRetryMGU  = TRUE;
            p->dwRetryMGUTimer  = 0L;
            break;
        case C_TUP_HGU:
            p->bRetryHGU  = TRUE;
            p->dwRetryHGUTimer  = 0L;
            break;
        case C_TUP_SGU:
            p->bRetrySGU  = TRUE;
            p->dwRetrySGUTimer  = 0L;
            break;
        }
    }
    else
    {
        PPCM_INFO pPcm = &PcmInfo[p->ucLocalPcmNo];
        int  ts, range;

        for (int n = 0; n < pPcm->wBeginRangeCnt; n++)
        {
            if (pPcm->wStBeginRange[n])
            {
                ts = pPcm->wStBeginRange[n] >> 8;
                range = pPcm->wStBeginRange[n] & 0xff;

				dwStatus = 0;
				for (i = ts;i <= ts + range;i++)
				{
					dwStatus |= (1 << (i - ts));
				}
            }
            else continue;
#ifdef CONVERTHIGHLOW
				dw = dwStatus;
				p_convert_ch = (PUCHAR) (&dw);
				convert_ch = p_convert_ch[0];
				p_convert_ch[0] = p_convert_ch[3];
				p_convert_ch[3] = convert_ch;
				convert_ch = p_convert_ch[1];
				p_convert_ch[1] = p_convert_ch[2];
				p_convert_ch[2] = convert_ch;
				dwStatus = dw;
#endif

            SendGRM_XXX(p->ucLocalPcmNo, ucGRM_XXX, ts , range, (PUCHAR)&dwStatus);

            SendGRM_XXX(p->ucLocalPcmNo, ucGRM_XXX, ts , range, (PUCHAR)&dwStatus);

            switch (ucGRM_XXX)
            {
            case C_TUP_MGB:
                p->bRetryMGB1[n]       = TRUE;
                p->dwRetryMGB1Timer[n] = 0L;
                break;
            case C_TUP_HGB:
                p->bRetryHGB1[n]       = TRUE;
                p->dwRetryHGB1Timer[n] = 0L;
                break;
            case C_TUP_SGB:
                p->bRetrySGB1[n]       = TRUE;
                p->dwRetrySGB1Timer[n] = 0L;
                break;
            case C_TUP_MGU:
                p->bRetryMGU1[n]       = TRUE;
                p->dwRetryMGU1Timer[n] = 0L;
                break;
            case C_TUP_HGU:
                p->bRetryHGU1[n]       = TRUE;
                p->dwRetryHGU1Timer[n] = 0L;
                break;
            case C_TUP_SGU:
                p->bRetrySGU1[n]       = TRUE;
                p->dwRetrySGU1Timer[n] = 0L;
                break;
            }
        }
    }
}

void SendGRM_GRS(PTUP_PCM p)
{
    if (TupCfg.ucSendGRMRange == 0)
    {
        SendGRM_XXX(p->ucLocalPcmNo, C_TUP_GRS, 1, 0, NULL);
        SendGRM_XXX(p->ucLocalPcmNo, C_TUP_GRS, 1, 0, NULL);
        p->bRetryGRS    = TRUE;
        p->dwRetryGRSTimer = 0L;
    }
    else
    {
        p->dwCicStatus = 0xffffffff;

        PPCM_INFO pPcm = &PcmInfo[p->ucLocalPcmNo];
        int  ts, range;

        for (int n = 0; n < pPcm->wBeginRangeCnt; n++)
        {
            if (pPcm->wStBeginRange[n])
            {
                ts = pPcm->wStBeginRange[n] >> 8;
                range = pPcm->wStBeginRange[n] & 0xff;
            }
            else continue;

            SendGRM_XXX(p->ucLocalPcmNo, C_TUP_GRS, ts, range, NULL);

            SendGRM_XXX(p->ucLocalPcmNo, C_TUP_GRS, ts, range, NULL);

            p->bRetryGRS1[n] = TRUE;

            p->dwRetryGRS1Timer[n] = 0L;
        }
    }
}

BOOL SendGRM_GRA(PTUP_PCM p, PTUP_MSU pTupMsu)
{
    UCHAR u, ucMaxBytes;
    UCHAR ucTs;//added by ouyang for beijing,2003.9.14
    int i, j;

    ChangeCicTs((PUCHAR)(&TxTupMsu.wCic), GetCicTs((PUCHAR)(&pTupMsu->wCic)));
    ChangeCicPcm((PUCHAR)(&TxTupMsu.wCic), (WORD) p->ucLocalPcmNo);
    TxTupMsu.ucH1H0     = C_TUP_GRA;
    TxTupMsu.Ex.ucRange = pTupMsu->Ex.ucRange;

    if (pTupMsu->Ex.ucRange == 0)
        return TupSendMsu(11, &TxTupMsu);

    ucMaxBytes = (pTupMsu->Ex.ucRange + 1) / 8 + (((pTupMsu->Ex.ucRange + 1) % 8 == 0) ? 0 : 1);

    //for(u=0; u<ucMaxBytes; u++) TxTupMsu.Ex.ucEx[1+u] = 0; //masked by ouyang for beijing,2003.9.14
    //++Start++added by ouyang for beijing,2003.9.14
    ucTs = GetCicTs((PUCHAR)(&pTupMsu->wCic));//added by ouyang for beijing,2003.9.14

    for (u = 0; u < ucMaxBytes; u++)
    {
        TxTupMsu.Ex.ucEx[1+u] = 0;

        for (i = 0; i < 8; i++)
        {
            j = ucTs + i + u * 8;

            if (/*(j == PcmInfo[p->ucLocalPcmNo].nSs7SignalingTS) */
                !(PcmInfo[p->ucLocalPcmNo].dwSTUsed & (1 << j))
                && (j < ucTs + pTupMsu->Ex.ucRange + 1))
            {
                TxTupMsu.Ex.ucEx[1+u] |= 0x01 << i;
            }
        }
    }

    //++End++added by ouyang for beijing,2003.9.14

    return TupSendMsu(11 + ucMaxBytes, &TxTupMsu);
}

BOOL SendGRM_XBA(UCHAR ucGRM_XBA, PTUP_PCM p, PTUP_MSU pTupMsu)
{
    UCHAR u, ucMaxBytes;

    ChangeCicTs((PUCHAR)(&TxTupMsu.wCic), GetCicTs((PUCHAR)(&pTupMsu->wCic)));
    ChangeCicPcm((PUCHAR)(&TxTupMsu.wCic), (WORD) p->ucLocalPcmNo);
    TxTupMsu.ucH1H0     = ucGRM_XBA;
    TxTupMsu.Ex.ucRange = pTupMsu->Ex.ucRange;

    if (pTupMsu->Ex.ucRange == 0)
        return TupSendMsu(11, &TxTupMsu);
    else
    {
        ucMaxBytes = (pTupMsu->Ex.ucRange + 1) / 8 + (((pTupMsu->Ex.ucRange + 1) % 8 == 0) ? 0 : 1);

        for (u = 0; u < ucMaxBytes; u++) TxTupMsu.Ex.ucEx[1+u] = pTupMsu->Ex.ucEx[1+u];

        return TupSendMsu(11 + ucMaxBytes, &TxTupMsu);
    }
}


BOOL HandlePcmEvent(WORD wEvent, PTUP_PCM p, PTUP_MSU pTupMsu)
{
    UCHAR ucCicTs;

    PPCM_INFO pPcm = &PcmInfo[p->ucLocalPcmNo];
    int  ts, range;
    int  n;

    switch (wEvent)
    {
    case E_MTP3_Unavailable:
        p->dwUnavailableFlag |= UNAVAILABLE_Mtp3Unusuable;//appended by xxb,2002.8.5
        GenerateCicEvent(E_MTP3_Unavailable, p->ucLocalPcmNo, 1, 0);
        ClearPcmCounter(p);
        p->wState = S_PCM_UNAVAILABLE;
        break;

    case E_MTP3_Usable:
        p->dwUnavailableFlag &= (~UNAVAILABLE_Mtp3Unusuable); // set MTP3 falg usable
		//added by ym for DS-38570 TUP和ISUP状态不一致 增加限制条件 pPcm->wCicPcm != 0xffff 这样只有客户端在收到CIC之后，才能发GRS，若没有配CIC就
		//不会产生电路复原了，与ISUP保持一致 2014/07/09
		if (!p->wTupPcmSync && pPcm->wCicPcm != 0xffff) // added by xxb,2002.8.3
        {
            GenerateCicEvent(E_MTP3_Usable, p->ucLocalPcmNo, 1, 0);
            SendGRM_GRS(p);
            p->wState = S_PCM_WAIT_GRA;
        }

        return TRUE;

        // appended by cxg for V3.31,南京 __START__
    case E_TUPPCM_Sync:
        p->dwUnavailableFlag &= (~UNAVAILABLE_PcmSyncLos);//appended by xxb,2002.8.5
        GenerateCicEvent(wEvent, p->ucLocalPcmNo, 1, 0);
        return TRUE;

    case E_TUPPCM_SyncLos:
        p->dwUnavailableFlag |= UNAVAILABLE_PcmSyncLos;//appended by xxb,2002.8.5
        GenerateCicEvent(wEvent, p->ucLocalPcmNo, 1, 0);
        return TRUE;
        // appended by cxg for V3.31,南京 __END__

        //+++BEGIN+++ appened by xxb,for 七号信令服务器与客户端连接非正常断开,客户端状态错误, 2003.06.24
    case E_NET_DISCONNECTED:
        GenerateCicEvent(wEvent, p->ucLocalPcmNo, 1, 0);
        return TRUE;
        //+++END+++ appened by xxb,for 七号信令服务器与客户端连接非正常断开,客户端状态错误, 2003.06.24

    case C_TUP_GRS:  // GCircuit group reset message
        ucCicTs = GetCicTs((PUCHAR)(&pTupMsu->wCic));

        if (++p->ucRxGRSCnt == 1L)
        {
            p->OldGRS.wCic       = pTupMsu->wCic;
            p->OldGRS.Ex.ucRange = pTupMsu->Ex.ucRange;
            p->ucRxGRSTimer = 0L;
            return TRUE;
        }

        if (p->OldGRS.wCic != pTupMsu->wCic || p->OldGRS.Ex.ucRange != pTupMsu->Ex.ucRange) // unexpected GRS
        {
            p->OldGRS.wCic       = pTupMsu->wCic;
            p->OldGRS.Ex.ucRange = pTupMsu->Ex.ucRange;
            p->ucRxGRSTimer = 0L;
            return TRUE;
        }

	  if(pPcm->wPcmLinkStatus == 0x0)
        	SendGRM_GRA(p, pTupMsu); //应答GRA消息

        if (p->wState != S_PCM_USABLE) return TRUE; //本端正在启动时，按照自己的方式复原

        if (p->ucRxGRSTimer <= C_TIME_5S) // 电路群复原程序：4.4.1.15.2.III
        {
            GenerateCicEvent(E_PCM_ClrLclBlckFlg, p->ucLocalPcmNo, ucCicTs, pTupMsu->Ex.ucRange);
            GenerateCicEvent(E_PCM_Rcv2GRS, p->ucLocalPcmNo, ucCicTs, pTupMsu->Ex.ucRange);
            p->wState = S_PCM_USABLE;
        }
        else if (pTupMsu->Ex.ucRange != 0) // 电路群复原程序：4.4.1.15.2.I
            GenerateCicEvent(E_PCM_Rcv2GRS, p->ucLocalPcmNo, ucCicTs, pTupMsu->Ex.ucRange);
        else        // 电路群复原程序：4.4.1.15.2.II
            GenerateCicEvent(C_TUP_RSC, p->ucLocalPcmNo, ucCicTs, pTupMsu->Ex.ucRange);

        if (p->dwBlockRemoteWithHGBStatus == BLOCKREMOTE_Blocked      || // 电路复原程序：4.4.1.15.2.I.b / II.a
                p->dwBlockRemoteWithHGBStatus == BLOCKREMOTE_WaitBlockAck)
        {
            SendBlockGRM(C_TUP_HGB, p);
        }

        if (p->dwBlockRemoteWithSGBStatus == BLOCKREMOTE_Blocked      ||
                p->dwBlockRemoteWithSGBStatus == BLOCKREMOTE_WaitBlockAck)
        {
            SendBlockGRM(C_TUP_SGB, p);
        }

        if (p->dwBlockRemoteWithMGBStatus == BLOCKREMOTE_Blocked      ||
                p->dwBlockRemoteWithMGBStatus == BLOCKREMOTE_WaitBlockAck)
        {
            SendBlockGRM(C_TUP_MGB, p);
        }

        p->ucRxGRSCnt = 0;

        p->ucRxGRSTimer = 0L;

        break;

    case C_TUP_GRA:  // Circuit group reset-acknowledgement message
        ucCicTs = GetCicTs((PUCHAR)(&pTupMsu->wCic));

        switch (p->wState)
        {
        case S_PCM_WAIT_GRA:

            if (TupCfg.ucSendGRMRange == 0) // 按照全0范围字段发送的GRS
            {
                if (pTupMsu->Ex.ucRange != 0) return TRUE;

                p->bRetryGRS = FALSE;
            }
            else       // 按照非全0范围字段发送的GRS
            {
                for (n = 0; n < pPcm->wBeginRangeCnt; n++)
                {
                    ts = pPcm->wStBeginRange[n] >> 8;
                    range = pPcm->wStBeginRange[n] & 0xff;

                    if (pTupMsu->Ex.ucRange == range && ucCicTs == ts)
                    {
                        p->bRetryGRS1[n] = FALSE;
                        break;
                    }
                }

				//Add by pgy for SC-3133
				if (pTupMsu->Ex.ucRange == 0x1f)//SC-3133 for support range 1f in GRA!
				{
					for(n=0; n<pPcm->wBeginRangeCnt; n++) 
					{
						p->bRetryGRS1[n] = FALSE;
					}
				}
				else
				{
					if (n==pPcm->wBeginRangeCnt) return TRUE; 
				}
				//End Add by pgy for SC-3133
            }

            GenerateCicEvent(E_PCM_ClrLclBlckFlg, p->ucLocalPcmNo, ucCicTs, pTupMsu->Ex.ucRange);

            GenerateRcvGRACicEvent(p, pTupMsu);

            if (p->dwBlockRemoteWithHGBStatus == BLOCKREMOTE_Blocked      || // 电路复原程序：4.4.1.15.2.I.b / II.a
                    p->dwBlockRemoteWithHGBStatus == BLOCKREMOTE_WaitBlockAck)
            {
                SendBlockGRM(C_TUP_HGB, p);
            }

            if (p->dwBlockRemoteWithSGBStatus == BLOCKREMOTE_Blocked      ||
                    p->dwBlockRemoteWithSGBStatus == BLOCKREMOTE_WaitBlockAck)
            {
                SendBlockGRM(C_TUP_SGB, p);
            }

            if (p->dwBlockRemoteWithMGBStatus == BLOCKREMOTE_Blocked      ||
                    p->dwBlockRemoteWithMGBStatus == BLOCKREMOTE_WaitBlockAck)
            {
                SendBlockGRM(C_TUP_MGB, p);
            }

            for (n = 0; n < pPcm->wBeginRangeCnt; n++)
            {
                if (p->bRetryGRS1[n] == TRUE) break;
            }

            if (n == pPcm->wBeginRangeCnt) p->wState = S_PCM_USABLE;

            break;

        default:
            break;
        }

        break;

        //闭塞对端PCM：发送群闭塞消息处理

    case E_APP_BlockRemoteWithMGB:

        if (p->dwBlockRemoteWithMGBStatus != BLOCKREMOTE_Unblocked) return TRUE;

        SendBlockGRM(C_TUP_MGB, p);

        //p->dwBlockRemoteWithMGBStatus = BLOCKREMOTE_WaitBlockAck;
        SetRemotePCMBlockStatus(p, 1, BLOCKREMOTE_WaitBlockAck);

        return TRUE;

    case E_APP_BlockRemoteWithHGB:
        if (p->dwBlockRemoteWithHGBStatus != BLOCKREMOTE_Unblocked) return TRUE;

        SendBlockGRM(C_TUP_HGB, p);

        //p->dwBlockRemoteWithHGBStatus = BLOCKREMOTE_WaitBlockAck;
        SetRemotePCMBlockStatus(p, 2, BLOCKREMOTE_WaitBlockAck);

        return TRUE;

    case E_APP_BlockRemoteWithSGB:
        if (p->dwBlockRemoteWithSGBStatus != BLOCKREMOTE_Unblocked) return TRUE;

        SendBlockGRM(C_TUP_SGB, p);

        //p->dwBlockRemoteWithSGBStatus = BLOCKREMOTE_WaitBlockAck;
        SetRemotePCMBlockStatus(p, 3, BLOCKREMOTE_WaitBlockAck);

        return TRUE;

    case C_TUP_MBA:  // Maintenance oriented group blockingacknowledgement message
        ucCicTs = GetCicTs((PUCHAR)(&pTupMsu->wCic));

        if (TupCfg.ucSendGRMRange == 0) // 本端按照全0范围字段发送的GRM
        {
            if (pTupMsu->Ex.ucRange != 0) return TRUE;

            p->bRetryMGB = FALSE;

            if (p->dwBlockRemoteWithMGBStatus == BLOCKREMOTE_WaitBlockAck)
            {
                //p->dwBlockRemoteWithMGBStatus = BLOCKREMOTE_Blocked;
                SetRemotePCMBlockStatus(p, 1, BLOCKREMOTE_Blocked);
            }
        }
        else       // 本端按照非全0范围字段发送的GRM
        {
            for (n = 0; n < pPcm->wBeginRangeCnt; n++)
            {
                ts = pPcm->wStBeginRange[n] >> 8;
                range = pPcm->wStBeginRange[n] & 0xff;

                if (pTupMsu->Ex.ucRange == range && ucCicTs == ts)
                {
                    p->bRetryMGB1[n] = FALSE;
                    break;
                }
            }

            if (n == pPcm->wBeginRangeCnt) return TRUE;

            if (p->dwBlockRemoteWithMGBStatus == BLOCKREMOTE_WaitBlockAck)
            {
                for (n = 0; n < pPcm->wBeginRangeCnt; n++)
                {
                    if (p->bRetryMGB1[n] == TRUE) break;
                }

                if (n == pPcm->wBeginRangeCnt) SetRemotePCMBlockStatus(p, 1, BLOCKREMOTE_Blocked);
            }
        }

        return TRUE;

    case C_TUP_HBA:  // Hardware failure oriented group blocking-acknowlgement message
        ucCicTs = GetCicTs((PUCHAR)(&pTupMsu->wCic));

        if (TupCfg.ucSendGRMRange == 0) // 本端按照全0范围字段发送的GRM
        {
            if (pTupMsu->Ex.ucRange != 0) return TRUE;

            p->bRetryHGB = FALSE;

            if (p->dwBlockRemoteWithHGBStatus == BLOCKREMOTE_WaitBlockAck)
            {
                //p->dwBlockRemoteWithHGBStatus = BLOCKREMOTE_Blocked;
                SetRemotePCMBlockStatus(p, 2, BLOCKREMOTE_Blocked);
            }
        }
        else       // 本端按照非全0范围字段发送的GRM
        {
            for (n = 0; n < pPcm->wBeginRangeCnt; n++)
            {
                ts = pPcm->wStBeginRange[n] >> 8;
                range = pPcm->wStBeginRange[n] & 0xff;

                if (pTupMsu->Ex.ucRange == range && ucCicTs == ts)
                {
                    p->bRetryHGB1[n] = FALSE;
                    break;
                }
            }

            if (n == pPcm->wBeginRangeCnt) return TRUE;

            if (p->dwBlockRemoteWithHGBStatus == BLOCKREMOTE_WaitBlockAck)
            {
                for (n = 0; n < pPcm->wBeginRangeCnt; n++)
                {
                    if (p->bRetryHGB1[n] == TRUE) break;
                }

                if (n == pPcm->wBeginRangeCnt) SetRemotePCMBlockStatus(p, 2, BLOCKREMOTE_Blocked);
            }
        }

        return TRUE;

    case C_TUP_SBA:  // Software generated group blockingacknow
        ucCicTs = GetCicTs((PUCHAR)(&pTupMsu->wCic));

        if (TupCfg.ucSendGRMRange == 0) // 本端按照全0范围字段发送的GRM
        {
            if (pTupMsu->Ex.ucRange != 0) return TRUE;

            p->bRetrySGB = FALSE;

            if (p->dwBlockRemoteWithSGBStatus == BLOCKREMOTE_WaitBlockAck)
            {
                //p->dwBlockRemoteWithSGBStatus = BLOCKREMOTE_Blocked;
                SetRemotePCMBlockStatus(p, 3, BLOCKREMOTE_Blocked);
            }
        }
        else       // 本端按照非全0范围字段发送的GRM
        {
            for (n = 0; n < pPcm->wBeginRangeCnt; n++)
            {
                ts = pPcm->wStBeginRange[n] >> 8;
                range = pPcm->wStBeginRange[n] & 0xff;

                if (pTupMsu->Ex.ucRange == range && ucCicTs == ts)
                {
                    p->bRetrySGB1[n] = FALSE;
                    break;
                }
            }

            if (n == pPcm->wBeginRangeCnt) return TRUE;

            if (p->dwBlockRemoteWithSGBStatus == BLOCKREMOTE_WaitBlockAck)
            {
                for (n = 0; n < pPcm->wBeginRangeCnt; n++)
                {
                    if (p->bRetrySGB1[n] == TRUE) break;
                }

                if (n == pPcm->wBeginRangeCnt) SetRemotePCMBlockStatus(p, 3, BLOCKREMOTE_Blocked);
            }
        }

        return TRUE;


        //解除闭塞对端PCM：发送群解除闭塞消息处理

    case E_APP_UnblockRemoteWithMGU: //使用MGU消息解除闭塞对端PCM

        if (p->dwBlockRemoteWithMGBStatus != BLOCKREMOTE_Blocked) return TRUE;

        SendBlockGRM(C_TUP_MGU, p);

        //p->dwBlockRemoteWithMGBStatus = BLOCKREMOTE_WaitUnblockAck;
        SetRemotePCMBlockStatus(p, 1, BLOCKREMOTE_WaitUnblockAck);

        return TRUE;

    case E_APP_UnblockRemoteWithHGU: //使用HGU消息解除闭塞对端PCM
        if (p->dwBlockRemoteWithHGBStatus != BLOCKREMOTE_Blocked) return TRUE;

        SendBlockGRM(C_TUP_HGU, p);

        //p->dwBlockRemoteWithHGBStatus = BLOCKREMOTE_WaitUnblockAck;
        SetRemotePCMBlockStatus(p, 2, BLOCKREMOTE_WaitUnblockAck);

        return TRUE;

    case E_APP_UnblockRemoteWithSGU: //使用SGU消息解除闭塞对端PCM
        if (p->dwBlockRemoteWithSGBStatus != BLOCKREMOTE_Blocked) return TRUE;

        SendBlockGRM(C_TUP_SGU, p);

        //p->dwBlockRemoteWithSGBStatus = BLOCKREMOTE_WaitUnblockAck;
        SetRemotePCMBlockStatus(p, 3, BLOCKREMOTE_WaitUnblockAck);

        return TRUE;

    case C_TUP_MUA:  // Maintenance oriented group unblocking message
        ucCicTs = GetCicTs((PUCHAR)(&pTupMsu->wCic));

        if (TupCfg.ucSendGRMRange == 0) // 本端按照全0范围字段发送的GRM
        {
            if (pTupMsu->Ex.ucRange != 0) return TRUE;

            p->bRetryMGU = FALSE;

            if (p->dwBlockRemoteWithMGBStatus == BLOCKREMOTE_WaitUnblockAck)
            {
                //p->dwBlockRemoteWithMGBStatus = BLOCKREMOTE_Unblocked;
                SetRemotePCMBlockStatus(p, 1, BLOCKREMOTE_Unblocked);
            }
        }
        else       // 本端按照非全0范围字段发送的GRM
        {
            for (n = 0; n < pPcm->wBeginRangeCnt; n++)
            {
                ts = pPcm->wStBeginRange[n] >> 8;
                range = pPcm->wStBeginRange[n] & 0xff;

                if (pTupMsu->Ex.ucRange == range && ucCicTs == ts)
                {
                    p->bRetryMGU1[n] = FALSE;
                    break;
                }
            }

            if (n == pPcm->wBeginRangeCnt) return TRUE;

            if (p->dwBlockRemoteWithMGBStatus == BLOCKREMOTE_WaitUnblockAck)
            {
                for (n = 0; n < pPcm->wBeginRangeCnt; n++)
                {
                    if (p->bRetryMGU1[n] == TRUE) break;
                }

                if (n == pPcm->wBeginRangeCnt) SetRemotePCMBlockStatus(p, 1, BLOCKREMOTE_Unblocked);
            }
        }

        return TRUE;

    case C_TUP_HUA:  // Hardware failure oriented group unblocking-acknowledgement message
        ucCicTs = GetCicTs((PUCHAR)(&pTupMsu->wCic));

        if (TupCfg.ucSendGRMRange == 0) // 本端按照全0范围字段发送的GRM
        {
            if (pTupMsu->Ex.ucRange != 0) return TRUE;

            p->bRetryHGU = FALSE;

            if (p->dwBlockRemoteWithHGBStatus == BLOCKREMOTE_WaitUnblockAck)
            {
                //p->dwBlockRemoteWithHGBStatus = BLOCKREMOTE_Unblocked;
                SetRemotePCMBlockStatus(p, 2, BLOCKREMOTE_Unblocked);
            }
        }
        else       // 本端按照非全0范围字段发送的GRM
        {
            for (n = 0; n < pPcm->wBeginRangeCnt; n++)
            {
                ts = pPcm->wStBeginRange[n] >> 8;
                range = pPcm->wStBeginRange[n] & 0xff;

                if (pTupMsu->Ex.ucRange == range && ucCicTs == ts)
                {
                    p->bRetryHGU1[n] = FALSE;
                    break;
                }
            }

            if (n == pPcm->wBeginRangeCnt) return TRUE;

            if (p->dwBlockRemoteWithHGBStatus == BLOCKREMOTE_WaitUnblockAck)
            {
                for (n = 0; n < pPcm->wBeginRangeCnt; n++)
                {
                    if (p->bRetryHGU1[n] == TRUE) break;
                }

                if (n == pPcm->wBeginRangeCnt) SetRemotePCMBlockStatus(p, 2, BLOCKREMOTE_Unblocked);
            }
        }

        return TRUE;

    case C_TUP_SUA:  // Sortware generated group unblocking-acknowledgement message
        ucCicTs = GetCicTs((PUCHAR)(&pTupMsu->wCic));

        if (TupCfg.ucSendGRMRange == 0) // 本端按照全0范围字段发送的GRM
        {
            if (pTupMsu->Ex.ucRange != 0) return TRUE;

            p->bRetrySGU = FALSE;

            if (p->dwBlockRemoteWithSGBStatus == BLOCKREMOTE_WaitUnblockAck)
            {
                //p->dwBlockRemoteWithSGBStatus = BLOCKREMOTE_Unblocked;
                SetRemotePCMBlockStatus(p, 3, BLOCKREMOTE_Unblocked);
            }
        }
        else       // 本端按照非全0范围字段发送的GRM
        {
            for (n = 0; n < pPcm->wBeginRangeCnt; n++)
            {
                ts = pPcm->wStBeginRange[n] >> 8;
                range = pPcm->wStBeginRange[n] & 0xff;

                if (pTupMsu->Ex.ucRange == range && ucCicTs == ts)
                {
                    p->bRetrySGU1[n] = FALSE;
                    break;
                }
            }

            if (n == pPcm->wBeginRangeCnt) return TRUE;

            if (p->dwBlockRemoteWithSGBStatus == BLOCKREMOTE_WaitUnblockAck)
            {
                for (n = 0; n < pPcm->wBeginRangeCnt; n++)
                {
                    if (p->bRetrySGU1[n] == TRUE) break;
                }

                if (n == pPcm->wBeginRangeCnt) SetRemotePCMBlockStatus(p, 3, BLOCKREMOTE_Unblocked);
            }
        }

        return TRUE;

        //处理收到对端的群闭塞消息

    case C_TUP_MGB:  // Maintenance oriented group blocking message

        if (++p->ucRxMGBCnt == 1)
        {
            p->OldRcvMGB.wCic       = pTupMsu->wCic;
            p->OldRcvMGB.Ex.ucRange = pTupMsu->Ex.ucRange;
            p->dwRxMGBTimerCnt      = 0L;
            return TRUE;
        }

        if ((p->ucRxMGBCnt >= 2 && p->dwRxMGBTimerCnt > C_TIME_5S) ||
                p->OldRcvMGB.wCic != pTupMsu->wCic                   ||
                p->OldRcvMGB.Ex.ucRange != pTupMsu->Ex.ucRange)
        {
            p->OldRcvMGB.wCic       = pTupMsu->wCic;
            p->OldRcvMGB.Ex.ucRange = pTupMsu->Ex.ucRange;
            p->ucRxMGBCnt      = 1;
            p->dwRxMGBTimerCnt = 0L;
            return TRUE;
        }

        GenerateBlockByRemoteCicEvent(E_PCM_RcvMGB, p, pTupMsu);

        SendGRM_XBA(C_TUP_MBA, p, pTupMsu);
        p->ucRxMGBCnt = 0;
        p->dwLocalBlockReason |= BLOCK_TupRcvMGB;
        break;

    case C_TUP_HGB:  // Hardware failure oriented group blocking message

        if (++p->ucRxHGBCnt == 1)
        {
            p->OldRcvHGB.wCic       = pTupMsu->wCic;
            p->OldRcvHGB.Ex.ucRange = pTupMsu->Ex.ucRange;
            p->dwRxHGBTimerCnt      = 0L;
            return TRUE;
        }

        if ((p->ucRxHGBCnt >= 2 && p->dwRxHGBTimerCnt > C_TIME_5S) ||
                p->OldRcvHGB.wCic != pTupMsu->wCic                   ||
                p->OldRcvHGB.Ex.ucRange != pTupMsu->Ex.ucRange)
        {
            p->OldRcvHGB.wCic       = pTupMsu->wCic;
            p->OldRcvHGB.Ex.ucRange = pTupMsu->Ex.ucRange;
            p->ucRxHGBCnt      = 1;
            p->dwRxHGBTimerCnt = 0L;
            return TRUE;
        }

        GenerateBlockByRemoteCicEvent(E_PCM_RcvHGB, p, pTupMsu);

        SendGRM_XBA(C_TUP_HBA, p, pTupMsu);
        p->ucRxHGBCnt = 0;
        p->dwLocalBlockReason |= BLOCK_TupRcvHGB;
        break;

    case C_TUP_SGB:  // Software generated group blocking message

        if (++p->ucRxSGBCnt == 1)
        {
            p->OldRcvSGB.wCic       = pTupMsu->wCic;
            p->OldRcvSGB.Ex.ucRange = pTupMsu->Ex.ucRange;
            p->dwRxSGBTimerCnt      = 0L;
            return TRUE;
        }

        if ((p->ucRxSGBCnt >= 2 && p->dwRxSGBTimerCnt > C_TIME_5S) ||
                p->OldRcvSGB.wCic != pTupMsu->wCic                   ||
                p->OldRcvSGB.Ex.ucRange != pTupMsu->Ex.ucRange)
        {
            p->OldRcvSGB.wCic       = pTupMsu->wCic;
            p->OldRcvSGB.Ex.ucRange = pTupMsu->Ex.ucRange;
            p->ucRxSGBCnt    = 1;
            p->dwRxSGBTimerCnt      = 0L;
            return TRUE;
        }

        GenerateBlockByRemoteCicEvent(E_PCM_RcvSGB, p, pTupMsu);

        SendGRM_XBA(C_TUP_SBA, p, pTupMsu);
        p->ucRxSGBCnt      = 0;
        p->dwLocalBlockReason |= BLOCK_TupRcvSGB;
        break;

    case E_APP_BlockLocalPCM:
        GenerateCicEvent(E_APP_BlockLocalCic, p->ucLocalPcmNo, 1, 0);
        p->dwLocalBlockReason |= BLOCK_AppBlockPCM;
        return TRUE;

    case C_TUP_MGU:   // Maintenance oriented group unblocking message

        if (++p->ucRxMGUCnt == 1)
        {
            p->OldRcvMGU.wCic       = pTupMsu->wCic;
            p->OldRcvMGU.Ex.ucRange = pTupMsu->Ex.ucRange;
            p->dwRxMGUTimerCnt      = 0L;
            return TRUE;
        }

        if ((p->ucRxMGUCnt >= 2 && p->dwRxMGUTimerCnt > C_TIME_5S) ||
                p->OldRcvMGU.wCic != pTupMsu->wCic                   ||
                p->OldRcvMGU.Ex.ucRange != pTupMsu->Ex.ucRange)
        {
            p->OldRcvMGU.wCic       = pTupMsu->wCic;
            p->OldRcvMGU.Ex.ucRange = pTupMsu->Ex.ucRange;
            p->ucRxMGUCnt    = 1;
            p->dwRxMGUTimerCnt      = 0L;
            return TRUE;
        }

        GenerateBlockByRemoteCicEvent(E_PCM_RcvMGU, p, pTupMsu);

        SendGRM_XBA(C_TUP_MUA, p, pTupMsu);
        p->ucRxMGUCnt = 0;
        p->dwLocalBlockReason &= (~BLOCK_TupRcvMGB);
        return TRUE;

    case C_TUP_HGU:   // Hardware failure oriented group blocking message

        if (++p->ucRxHGUCnt == 1)
        {
            p->OldRcvHGU.wCic       = pTupMsu->wCic;
            p->OldRcvHGU.Ex.ucRange = pTupMsu->Ex.ucRange;
            p->dwRxHGUTimerCnt      = 0L;
            return TRUE;
        }

        if ((p->ucRxHGUCnt >= 2 && p->dwRxHGUTimerCnt > C_TIME_5S) ||
                p->OldRcvHGU.wCic != pTupMsu->wCic                   ||
                p->OldRcvHGU.Ex.ucRange != pTupMsu->Ex.ucRange)
        {
            p->OldRcvHGU.wCic       = pTupMsu->wCic;
            p->OldRcvHGU.Ex.ucRange = pTupMsu->Ex.ucRange;
            p->ucRxHGUCnt    = 1;
            p->dwRxHGUTimerCnt      = 0L;
            return TRUE;
        }

        GenerateBlockByRemoteCicEvent(E_PCM_RcvHGU, p, pTupMsu);

        SendGRM_XBA(C_TUP_HUA, p, pTupMsu);
        p->ucRxHGUCnt = 0;
        p->dwLocalBlockReason &= (~BLOCK_TupRcvHGB);
        return TRUE;

    case C_TUP_SGU:   // Software generated group unblocking message

        if (++p->ucRxSGUCnt == 1)
        {
            p->OldRcvSGU.wCic       = pTupMsu->wCic;
            p->OldRcvSGU.Ex.ucRange = pTupMsu->Ex.ucRange;
            p->dwRxSGUTimerCnt      = 0L;
            return TRUE;
        }

        if ((p->ucRxSGUCnt >= 2 && p->dwRxSGUTimerCnt > C_TIME_5S) ||
                p->OldRcvSGU.wCic != pTupMsu->wCic                   ||
                p->OldRcvSGU.Ex.ucRange != pTupMsu->Ex.ucRange)
        {
            p->OldRcvSGU.wCic       = pTupMsu->wCic;
            p->OldRcvSGU.Ex.ucRange = pTupMsu->Ex.ucRange;
            p->ucRxSGUCnt    = 1;
            p->dwRxSGUTimerCnt      = 0L;
            return TRUE;
        }

        GenerateBlockByRemoteCicEvent(E_PCM_RcvSGU, p, pTupMsu);

        SendGRM_XBA(C_TUP_SUA, p, pTupMsu);
        p->ucRxSGUCnt = 0;
        p->dwLocalBlockReason &= (~BLOCK_TupRcvSGB);
        return TRUE;

    case E_APP_UnblockLocalPCM:
        GenerateCicEvent(E_APP_UnblockLocalCic, p->ucLocalPcmNo, 1, 0);
        p->dwLocalBlockReason &= (~BLOCK_AppBlockPCM);
        return TRUE;

    default:
        break;
    }

    return TRUE;
}




void InitLIFO()
{
    PCIC_INFO pCic;

    for (WORD w = 0; w < TupCfg.wMaxCic; w++)
    {
        pCic = TupCfg.pCicInfo + w;

        pCic->wLast = 0xffff;
        pCic->wNext = 0xffff;
    }

    pLifoCur = NULL;
}

void PushLIFO(PCIC_INFO pCic)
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

//int PopLIFO()         //masked by cqb for 031024 : 指定信令链路组搜索空闲通道 , 2003.10.30
int PopLIFO(DWORD dwSearchMode , int nLinkSet) //appended by cqb for 031024 : 指定信令链路组搜索空闲通道 , 2003.10.30
{
    int nCicIdx = -1;
    PCIC_INFO pLast;
    PCIC_INFO pCic = NULL;

    pLast = NULL;        //appended by cqb for 031024 : 指定信令链路组搜索空闲通道 , 2003.10.30

	u_short usFrom,usTo;
	usFrom = nLinkSet;
	usTo   = nLinkSet>>16;

    if (pLifoCur != NULL)
    {
        if (0 == dwSearchMode)        // 搜索所有空闲电路
        {
            nCicIdx = pLifoCur->wIndex;

            if (pLifoCur->wLast == 0xffff) pLifoCur = NULL;
            else
            {
                pLast = TupCfg.pCicInfo + pLifoCur->wLast;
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
            while (pCic = TupCfg.pCicInfo + pCic->wLast);
        }
        else if (2 == dwSearchMode)       // 搜索所有空闲电路通道
        {
            pCic = pLifoCur;

            do
            {
                if (pCic->pCh && ValidateAppCh(pCic->pCh->nAppCh))//modified by jyp for sc-1192, 返回-1,2008-8-4
                    break;

                if (0xffff == pCic->wLast)
                    return -1;
            }
            while (pCic = TupCfg.pCicInfo + pCic->wLast);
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
            while (pCic = TupCfg.pCicInfo + pCic->wLast);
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
            while (pCic = TupCfg.pCicInfo + pCic->wLast);
        }
        //+++++ END +++++ added by jyp for sc-1472 对指定pcm搜索空闲通道,2008-8-15
		//+++START+++added by ym for OS-5969 增加PCM中继 2015/1/7
        else if (5 == dwSearchMode)       // 搜索指定链路空闲通道
        {
            pCic = pLifoCur;

            do
            {
                if ((pCic->pCh->nAppCh>=usFrom) && (pCic->pCh->nAppCh<=usTo) && pCic->pCh && ValidateAppCh(pCic->pCh->nAppCh))
                    break;

                if (0xffff == pCic->wLast)
                    return -1;
            }
            while (pCic = TupCfg.pCicInfo + pCic->wLast);
        }
       //+++END+++added by ym for OS-5969 增加PCM中继 2015/1/7

        else return -1;
		/*
        if (pCic == pLifoCur)
        {
            nCicIdx = pLifoCur->wIndex;

            if (pLifoCur->wLast == 0xffff) pLifoCur = NULL;
            else
            {
                pLast = TupCfg.pCicInfo + pLifoCur->wLast;
                pLifoCur->wLast = 0xffff;
                pLast->wNext = 0xffff;
                pLifoCur = pLast;
            }
        }
        else if (0xffff == pCic->wLast)
        {
            PCIC_INFO pCic1 = NULL;
            nCicIdx = pCic->wIndex;
            pCic1 = TupCfg.pCicInfo + pCic->wNext;
            pCic1->wLast = 0xffff;
            pCic->wNext  = 0xffff;
        }
        else
        {
            nCicIdx = pCic->wIndex;
            PCIC_INFO pCic1 = NULL , pCic2 = NULL;
            pCic1 = TupCfg.pCicInfo + pCic->wNext;
            pCic2 = TupCfg.pCicInfo + pCic->wLast;
            pCic1->wLast = pCic2->wIndex;
            pCic2->wNext = pCic1->wIndex;
        }
		*/
		nCicIdx = pCic->wIndex;
		RmvLIFO(pCic);
    }

    return nCicIdx;
}

void RmvLIFO(PCIC_INFO pCic)
{
    PCIC_INFO pLast, pNext;

    if (pCic->wNext == 0xffff)
    {
        if (pCic->wLast == 0xffff)
        {
            if (pCic == pLifoCur) pLifoCur = NULL; // pCic is the only one unit in the LIFO buffer
            else        ; // pCic is not in the LIFO buffer
        }
        else          // pCic is the newest
        {
            pLifoCur = TupCfg.pCicInfo + pCic->wLast;
            pLifoCur->wNext = 0xffff;
            pCic->wLast = 0xffff;
        }
    }
    else        // pCic is not the newest one
    {
        if (pCic->wLast == 0xffff) // and pCic is the oldest one
        {
            pNext = TupCfg.pCicInfo + pCic->wNext;
            pNext->wLast = 0xffff;

            pCic->wNext = 0xffff;
        }
        else       // pCic is in the middle of the LIFO buffer
        {
            pLast = TupCfg.pCicInfo + pCic->wLast;
            pNext = TupCfg.pCicInfo + pCic->wNext;
            pLast->wNext = pNext->wIndex;
            pNext->wLast = pLast->wIndex;

            pCic->wLast = 0xffff;
            pCic->wNext = 0xffff;
        }
    }
}


void InitFIFO()
{
    PCIC_INFO pCic;

    for (WORD w = 0; w < TupCfg.wMaxCic; w++)
    {
        pCic = TupCfg.pCicInfo + w;

        pCic->wLast = 0xffff;
        pCic->wNext = 0xffff;
    }

    pFifoHead = pFifoTail = NULL;
}


void PushFIFO(PCIC_INFO pCic)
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

//int PopFIFO()         //masked by cqb for 031024 : 指定信令链路组搜索空闲通道 , 2003.10.30
int PopFIFO(DWORD dwSearchMode , int nLinkSet)  //appended by cqb for 031024 : 指定信令链路组搜索空闲通道 , 2003.10.30
{
    PCIC_INFO pCic;

    pCic = NULL;        //appended by cqb for 031024 : 指定信令链路组搜索空闲通道 , 2003.10.30

	u_short usFrom,usTo;
	usFrom = nLinkSet;
	usTo   = nLinkSet>>16;
	
    if (pFifoHead == pFifoTail)     // 链头等于链尾
    {
        if (pFifoHead == NULL) return -1; // FIFO 空,没有数据
        else        // 只有一个数据
        {
            if ((0 == dwSearchMode) ||          // 搜索所有信令链路组的空闲电路
                    ((1 == dwSearchMode) && (nLinkSet == PcmInfo[pFifoHead->ucLocalPcmNo].nDpcIndex)) || // 搜索指定信令链路组的空闲电路
                    ((2 == dwSearchMode) && (pFifoHead->pCh) && ValidateAppCh(pFifoHead->pCh->nAppCh)) || // 搜索所有信令链路组空闲通道//modified by jyp for sc-1192, 返回-1,2008-8-4
                    ((3 == dwSearchMode) && (nLinkSet == PcmInfo[pFifoHead->ucLocalPcmNo].nDpcIndex) && (pFifoHead->pCh) && ValidateAppCh(pFifoHead->pCh->nAppCh)) // 搜索指定信令链路组的空闲通道//modified by jyp for sc-1192, 返回-1,2008-8-4
                    || ((4 == dwSearchMode) && (nLinkSet == pFifoHead->ucLocalPcmNo) && (pFifoHead->pCh) && ValidateAppCh(pFifoHead->pCh->nAppCh)) // 搜索指定链路的空闲通道    //added by jyp for sc-1472,2008-8-15
					|| ((5 == dwSearchMode) && (pFifoHead->pCh->nAppCh >=usFrom) && (pFifoHead->pCh->nAppCh <=usTo)&& pFifoHead->pCh && ValidateAppCh(pFifoHead->pCh->nAppCh)) // 搜索指定通道范围的空闲通道    //added by ym for OS-5969,2015/1/7

               )
            {
                pCic = pFifoHead;
                pFifoHead = pFifoTail = NULL;
                pCic->wNext = pCic->wLast = 0xffff;
            }
            else
                return -1;
        }
    }
    else
    {
        if (0 == dwSearchMode)      // 搜索所有信令链路组空闲电路
        {
            pCic = pFifoHead;
            pFifoHead = TupCfg.pCicInfo + pCic->wNext; // make pFifoHead points to the next unit
            pFifoHead->wLast = 0xffff;
            pCic->wNext = pCic->wLast = 0xffff;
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
            while (pCic = TupCfg.pCicInfo + pCic->wNext);
        }
        else if (2 == dwSearchMode)     // 搜索所有信令链路组空闲通道
        {
            pCic = pFifoHead;

            do
            {
                if (pCic->pCh && ValidateAppCh(pCic->pCh->nAppCh))//modified by jyp for sc-1192, 返回-1,2008-8-4
                    break;

                if (0xffff == pCic->wNext)
                    return -1;
            }
            while (pCic = TupCfg.pCicInfo + pCic->wNext);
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
            while (pCic = TupCfg.pCicInfo + pCic->wNext);
        }

        //+++++START+++++ added by jyp for sc-1472 对指定pcm搜索空闲通道,2008-8-15
        else if (4 == dwSearchMode)     // 搜索指定链路的空闲通道
        {
            pCic = pFifoHead;

            do
            {
                if (nLinkSet == pCic->ucLocalPcmNo && pCic->pCh && ValidateAppCh(pCic->pCh->nAppCh))
                    break;

                if (0xffff == pCic->wNext)
                    return -1;
            }
            while (pCic = TupCfg.pCicInfo + pCic->wNext);
        }//+++++ END +++++ added by jyp for sc-1472 对指定pcm搜索空闲通道,2008-8-15
		//+++START+++added by ym for OS-5969 增加PCM中继 2015/1/7
        else if (5 == dwSearchMode)    
        {
            pCic = pFifoHead;
            do
            {
                if ((pCic->pCh->nAppCh >=usFrom) && (pCic->pCh->nAppCh <=usTo)&& pCic->pCh && ValidateAppCh(pCic->pCh->nAppCh))
                    break;

                if (0xffff == pCic->wNext)
                    return -1;
            }
            while (pCic = TupCfg.pCicInfo + pCic->wNext);
        } 	//+++END+++added by ym for OS-5969 增加PCM中继 2015/1/7   
        else
            return -1;
		/*
        if (pCic == pFifoHead)
        {
            WORD wNext = pFifoHead->wNext;
            pFifoHead->wNext = 0xffff;
            pFifoHead = TupCfg.pCicInfo + wNext;
            pFifoHead->wLast = 0xffff;
        }
        else if (pCic == pFifoTail)
        {
            WORD wLast = pFifoTail->wLast;
            pFifoTail->wLast = 0xffff;
            pFifoTail = TupCfg.pCicInfo + wLast;
            pFifoTail->wNext = 0xffff;
        }
        else
        {
            PCIC_INFO pCic1 = NULL , pCic2 = NULL;
            pCic1 = TupCfg.pCicInfo + pCic->wLast;
            pCic2 = TupCfg.pCicInfo + pCic->wNext;
            pCic1->wNext = pCic2->wIndex;
            pCic2->wLast = pCic1->wIndex;
        }

        pCic->wNext = pCic->wLast = 0xffff;
		*/
		RmvFIFO(pCic);
    }

    return pCic->wIndex;
}

void RmvFIFO(PCIC_INFO pCic)
{
    PCIC_INFO pLast, pNext;

    if (pCic->wLast != 0xffff)
    {
        pLast = TupCfg.pCicInfo + pCic->wLast;

        if (pCic->wNext != 0xffff)
        {
            pNext = TupCfg.pCicInfo + pCic->wNext;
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
            pNext = TupCfg.pCicInfo + pCic->wNext;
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


void AddToIdleCicQueue(PCIC_INFO pCic)
{
    switch (pCic->ucIsUnderMyCtrl)
    {
    case CIC_CONTROL_Y:    // under-control-circuit, use FIFO
        PushFIFO(pCic);
        return;

    case CIC_CONTROL_N:    // non-under-control-circuit, use LIFO
        PushLIFO(pCic);
        return;

    case CIC_CONTROL_UNKNOWN:  //PushLIFO(p);
        return;

    default:  //error occured
        break;
    }
}

void RmvFromIdleCicQueue(PCIC_INFO pCic)
{
    switch (pCic->ucIsUnderMyCtrl)
    {
    case CIC_CONTROL_Y:    // under-control-circuit, use FIFO
        RmvFIFO(pCic);
        return;

    case CIC_CONTROL_N:    // non-under-control-circuit, use LIFO
        RmvLIFO(pCic);
        return;

    case CIC_CONTROL_UNKNOWN:  // PushLIFO(p);
        return;

    default:  //error occured
        break;
    }
}



BOOL SendFSM_GSM(PCIC_INFO pCic, UCHAR ucMP)
{
    TxTupMsu.wCic   = pCic->wCic;
    TxTupMsu.ucH1H0 = C_TUP_GSM;

    PCALL_OP pCall = &(pCic->CallOp);
    WORD wMsuLen = sizeof(TUP_HEAD);

    TxTupMsu.Ex.ucEx[0] = 0x00;
    PUCHAR pu = &TxTupMsu.Ex.ucEx[1];  // now pu --> 主叫用户类别
    wMsuLen++;

    //if(ucMP&0xfe) // 比特A：请求主叫用户类别 //Masked by xxb,for 处理GRQ消息参数的BUG,2003.11.27

    if (ucMP&0x01) // 比特A：请求主叫用户类别 //Appended by xxb,for 处理GRQ消息参数的BUG,2003.11.27
    {
        TxTupMsu.Ex.ucEx[0] |= 0x01;
        *pu = pCic->ucCalloutIAM_CAT;
        pu++;  // now pu --> “主叫用户线标识”部分:字节0
        wMsuLen++;
    }

    //if(ucMP&0xfd) // 比特B：请求主叫用户线标识 //Masked by xxb,for 处理GRQ消息参数的BUG,2003.11.27
    if (ucMP&0x02) // 比特B：请求主叫用户线标识 //Appended by xxb,for 处理GRQ消息参数的BUG,2003.11.27
    {          //填写“主叫用户线标识”部分
        TxTupMsu.Ex.ucEx[0] |= 0x02;

        *pu = ((UCHAR)(pCall->nTxCallerIdLen << 4)) & 0xf0;

		//+++start+++ added by fw for SC-4453, 添加地址表示语, 2010.3.19
		*pu = (*pu) | (pCic->ucCallerAddrInd & 0x0f);
		//+++end+++ added by fw for SC-4453, 添加地址表示语, 2010.3.19

        pu++;    // now pu --> “主叫用户线标识”部分:主叫用户线标识
        wMsuLen++;

        WORD wAddrLen = (WORD)((pCall->nTxCallerIdLen + 1) / 2);
        memcpy(pu, pCall->szTxCallerIdBuf, wAddrLen);
        pu += wAddrLen;
        wMsuLen += wAddrLen;
    }

    return TupSendMsu(wMsuLen, &TxTupMsu);
}


BOOL SendBSM_GRQ(PCIC_INFO pCic, WORD wLocalCic, UCHAR ucGRQ)
{
    TxTupGRQ.wCic  = wLocalCic;
    TxTupGRQ.ucRTP = ucGRQ;

    return TupSendMsu(sizeof(TUP_GRQ), &TxTupGRQ);
}

BOOL SendSBM_ACM(PCIC_INFO pCic, WORD wLocalCic, UCHAR ucACM)
{
    TxTupACM.wCic = wLocalCic;
    TxTupACM.ucMsgPointer = ucACM;

    return TupSendMsu(sizeof(TUP_ACM), &TxTupACM);
}

BOOL SendFAM_IAM(PCIC_INFO pCic, PCHAR pcPhoNum, WORD wPhoNumLen)
{
    WORD i, r, wAddrLen, wMsuLen;
    PWORD pW;
    PUCHAR pU;
    UCHAR u;
    PCALL_OP pCall = &(pCic->CallOp);

    // set CIC field in IAM to LocalPcmNo:Ts
    TxTupMsu.wCic  = pCic->wCic;

    // set H1H0 field in IAM

    if (1 == TupCfg.nConnectReqMsg)
        TxTupMsu.ucH1H0 = C_TUP_IAM;
    else if (2 == TupCfg.nConnectReqMsg)
        TxTupMsu.ucH1H0 = C_TUP_IAI;
    else  // by xxb, for "设置原被叫号码，在不设主叫的前提下呼叫，发现并没有把原被叫号码发送出去",2006.04.04
    {
        TxTupMsu.ucH1H0 = (pCall->nTxCallerIdLen > 0 || pCall->nTxOriginalCalleeIdLen > 0) ? C_TUP_IAI : C_TUP_IAM;
    }

    // set caller-address-type field in IAM
    TxTupMsu.Ex.ucEx[0] = pCic->ucCalloutIAM_CAT;

    // set message-pointer field in IAM
    wAddrLen = (wPhoNumLen & 0x000f);

    pW = (PWORD)(&TxTupMsu.Ex.ucEx[1]);

//     //by xxb, for IAI带原被叫外呼改发呼叫表示语比特I置1,否则置0, 2005.12.13
//     if (TxTupMsu.ucH1H0 == C_TUP_IAI && pCall->nTxOriginalCalleeIdLen > 0)
//         *pW = ((pCic->wCalloutIAM_MsgPntr & 0x0fff) | 0x100) | (wAddrLen << 12);
//     else
//         *pW = (pCic->wCalloutIAM_MsgPntr & 0x0eff) | (wAddrLen << 12);

    // set actual phone number field in IAM
    pU = (PUCHAR)(&TxTupMsu.Ex.ucEx[3]);

    for (i = 0; i < wAddrLen; i++)
    {
        r = i % 2;

        if ((u = CharToTupPhoNum(pcPhoNum[i])) == 0xff)
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Phone Number must be 0..9! pcm==%u ts=%u", pCic->ucLocalPcmNo, pCic->ucTs);
            return FALSE;
        }

        *pU = (r == 0) ? u : (u << 4) | (*pU);

        if (r == 1) pU++;
    }

	//+++start+++ added by yy for OS-1728, 2012.08.02
	if (TupCfg.ucSendCalledSTSignal && wAddrLen)
	{
		UCHAR uTS = 0x0f;
		r = wAddrLen % 2;
		*pU = (r == 0) ? uTS : (uTS << 4) | *pU;
		wAddrLen++;
	}

    if (TxTupMsu.ucH1H0 == C_TUP_IAI && pCall->nTxOriginalCalleeIdLen > 0)
        *pW = ((pCic->wCalloutIAM_MsgPntr & 0x0fff) | 0x100) | (wAddrLen << 12);
    else
        *pW = (pCic->wCalloutIAM_MsgPntr & 0x0eff) | (wAddrLen << 12);
	//+++end+++
#ifdef CONVERTHIGHLOW
	char *p_convert_ch = (char *)pW;
	char convert_ch = p_convert_ch[0];
	p_convert_ch[0]  = p_convert_ch[1];
	p_convert_ch[1] = convert_ch;
#endif

    wMsuLen = sizeof(TUP_HEAD) + 3 + (wAddrLen + 1) / 2;

    // added by xxb, for TUP设置了主叫发送IAM, 2005.07.19

    if (C_TUP_IAM == TxTupMsu.ucH1H0) return TupSendMsu(wMsuLen, &TxTupMsu);

    pU = ((PUCHAR)(&TxTupMsu)) + wMsuLen;

    if (!(wAddrLen = (pCall->nTxCallerIdLen + 1) / 2) && !pCall->nTxOriginalCalleeIdLen) // no caller-ID to transmit
    {
        *pU = 0x00;
        return TupSendMsu(wMsuLen + 1, &TxTupMsu);
    }

    // set 1st-pointer-octet field in IAI

    // by liuby for 原被叫地址 04.8.2
    if (TxTupMsu.ucH1H0 == C_TUP_IAI && pCall->nTxOriginalCalleeIdLen > 0)
        *pU = TupCfg.ucCallingIndicatorBit | 0x20;
    else
        *pU = TupCfg.ucCallingIndicatorBit;

    pU++;

    // set 地址信号数量(4bit)：地址表示语(4bit) field in IAI
    *pU = ((UCHAR)(pCall->nTxCallerIdLen)) << 4;

    *pU = (*pU) | (pCic->ucCallerAddrInd & 0x0f); // by ouyang for 提供主叫限制,2004.03.16

    pU++;

    // set caller-ID field in IAI
    memcpy(pU, pCall->szTxCallerIdBuf, wAddrLen);

    // by liuby for 原被叫地址 04.8.2
    if (TxTupMsu.ucH1H0 == C_TUP_IAI && pCall->nTxOriginalCalleeIdLen > 0)
    {
        pU += wAddrLen;

        *pU = ((UCHAR)(pCall->nTxOriginalCalleeIdLen)) << 4;
        *pU = (*pU) | (pCall->ucOriginalCalleeAddrInd & 0x0f);
        pU++;

        memcpy(pU, pCall->szTxOriginalCalleeIdBuf, (pCall->nTxOriginalCalleeIdLen + 1) / 2);
        wAddrLen += (pCall->nTxOriginalCalleeIdLen + 1) / 2 + 1;
    }

    pCall->nTxOriginalCalleeIdLen = 0; // by xxb, for SsmSetTxOriginalCallerID呼出后原被叫清空,2005.12.13

    return TupSendMsu(wMsuLen + 2 + wAddrLen, &TxTupMsu);
}

BOOL SendFAM_SAM(PCIC_INFO pCic, PCHAR pcPhoNum, WORD wPhoNumLen)
{
    WORD i, r;
    UCHAR u;
    PUCHAR pU;

    // set CIC field in SAM or SAO to LocalPcmNo:Ts
    TxTupMsu.wCic  = pCic->wCic;

    if (wPhoNumLen == 1) // only 1 phone number, use SAO
    {
        // set H1H0 field in SAO
        TxTupMsu.ucH1H0 = C_TUP_SAO;

        // set phone number field in SAO

        if ((TxTupMsu.Ex.ucEx[0] = CharToTupPhoNum(pcPhoNum[0])) == 0xff)
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Error: phone number must be 0..9! pcm=%u ts=%u", pCic->ucLocalPcmNo, pCic->ucTs);
			debug_print(LOG_ERR,szSsmErrMsg);
            return FALSE;
        }

        return TupSendMsu(sizeof(TUP_HEAD) + 1, &TxTupMsu);
    }
    else
    {
        // set H1H0 field in SAM
        TxTupMsu.ucH1H0 = C_TUP_SAM;

        // set address-pointer field in SAM
        TxTupMsu.Ex.ucEx[0] = wPhoNumLen << 4;

        // set actual phone number field in IAM
        pU = (PUCHAR)(&TxTupMsu.Ex.ucEx[1]);

        for (i = 0; i < wPhoNumLen; i++)
        {
            r = i % 2;

            if ((u = CharToTupPhoNum(pcPhoNum[i])) == 0xff)
            {
                wErrorCode = C_ERROR_INVALID_PARAMETER;
                wsprintf(szSsmErrMsg, "Error: phone number must be 0..9! pcm=%u ts=%u", pCic->ucLocalPcmNo, pCic->ucTs);
                debug_print(LOG_ERR,szSsmErrMsg);
				return FALSE;
            }

            *pU = (r == 0) ? u : (u << 4) | (*pU);

            if (r == 1) pU++;
        }

        return TupSendMsu(sizeof(TUP_HEAD) + 1 + (wPhoNumLen + 1) / 2, &TxTupMsu);
    }
}



BOOL SendUBM_XXX(PCIC_INFO pCic, WORD wLocalCic, UCHAR ucH1H0)
{
    TxTupHead.wCic   = wLocalCic;
    TxTupHead.ucH1H0 = ucH1H0;

    return TupSendMsu(sizeof(TUP_HEAD), &TxTupHead);
}

BOOL SendNUB_XXX(PCIC_INFO pCic, WORD wLocalCic, UCHAR ucH1H0)
{
    TxTupHead.wCic   = wLocalCic;
    TxTupHead.ucH1H0 = ucH1H0;

    return TupSendMsu(sizeof(TUP_HEAD), &TxTupHead);
}

BOOL SendUBM_EUM(WORD wLocalCic, PUCHAR pucData)
{
    TxTupMsu.wCic   = wLocalCic;
    TxTupMsu.ucH1H0 = pucData[0];
    memcpy(TxTupMsu.Ex.ucEx, pucData + 1, 4);
    return TupSendMsu(sizeof(TUP_HEAD) + 4, &TxTupMsu);
}

BOOL SendCSM_XXX(PCIC_INFO pCic, WORD wLocalCic, UCHAR ucH1H0)
{
    TxTupHead.wCic   = wLocalCic;
    TxTupHead.ucH1H0 = ucH1H0;

    return TupSendMsu(sizeof(TUP_HEAD), &TxTupHead);
}

BOOL SendCCM_XXX(PCIC_INFO pCic, WORD wLocalCic, UCHAR ucH1H0)
{
    TxTupHead.wCic   = wLocalCic;
    TxTupHead.ucH1H0 = ucH1H0;

    return TupSendMsu(sizeof(TUP_HEAD), &TxTupHead);
}

BOOL SendNCB_XXX(PCIC_INFO pCic, WORD wLocalCic, UCHAR ucH1H0) //国内呼叫监视消息
{
    TxTupHead.wCic   = wLocalCic;
    TxTupHead.ucH1H0 = ucH1H0;

    return TupSendMsu(sizeof(TUP_HEAD), &TxTupHead);
}

//RETURN:
// PREFIX_NOT_FOUND: prefix not found
// PREFIX_NOT_EXIST: prefix not exist, error occured
// other:    index of prefix in the prefix-list
WORD CheckPrefix(PCIC_INFO p)
{
    WORD  i;

    UCHAR  j;
    PTUP_RULE pR;
    PCALL_OP pCall = &(p->CallOp);
// BOOL  bFound = FALSE;//masked by xxb,for 收号规则改进, 2004.07.03
    int   nNoMatch;// added by xxb,for 收号规则改进, 2004.07.03

    for (i = 0, nNoMatch = 0; i < TupCfg.wMaxRule; i++)
    {
        pR = TupCfg.pRule + i;
        //+++BEGIN+++ masked by xxb,for 收号规则改进, 2004.07.03
//   if(pCall->nRxPhoNumPos < pR->ucPrefixLen) continue;
//
//  for(j=0; j<pR->ucPrefixLen; j++) if(pR->szPrefix[j] != pCall->pcRxPhoNumBuf[j]) break;
//  if(j == pR->ucPrefixLen) return i;
        //+++END+++ masked by xxb,for 收号规则改进, 2004.07.03

        //+++BEGIN+++ added by xxb,for 收号规则改进, 2004.07.03

        for (j = 0; j < pR->ucPrefixLen && j < pCall->nRxPhoNumPos; j++) if (pR->szPrefix[j] != pCall->pcRxPhoNumBuf[j]) break;

        if (j == pR->ucPrefixLen) return i;

        if (j != pCall->nRxPhoNumPos) nNoMatch++;

        //+++END+++ added by xxb,for 收号规则改进, 2004.07.03
    }

    //+++BEGIN+++ masked by xxb,for 收号规则改进, 2004.07.03
// if(pCall->nRxPhoNumPos >= TupCfg.ucMaxPrefixLen)
// {
//  return PREFIX_NOT_EXIST;
// }
    //+++END+++ masked by xxb,for 收号规则改进, 2004.07.03

    //+++BEGIN+++ added by xxb,for 收号规则改进, 2004.07.03
    if (nNoMatch == TupCfg.wMaxRule)
    {
        return PREFIX_NOT_EXIST;
    }

    //+++END+++ added by xxb,for 收号规则改进, 2004.07.03
    return PREFIX_NOT_FOUND;
}

void AppendRxPhoNumFromSAO(PCIC_INFO p, PUCHAR pucPhoNum)
{
    PCALL_OP pCall = &(p->CallOp);
    WORD  wRuleIdx;
    PUCHAR pU = pucPhoNum + sizeof(TUP_HEAD);
    int  n = pCall->nRxPhoNumPos;
    PTUP_RULE pRule;

    //pCall->pcRxPhoNumBuf[n++] = 0x30 + ((*pU)&0x0f);//Masked by xxb for 非法号码,2004.03.24

    //++Start++added by xxb for 非法号码,2004.03.24
    //+++begin+++ masked by xxb,for TUP地址信号增加备用信号,2005.06.27
    //char cRxCalleeId = 0x30 + ((*pU)&0x0f);
    //if( cRxCalleeId >= '0' && cRxCalleeId <= '9')
    //{
    // pCall->pcRxPhoNumBuf[n++] = cRxCalleeId;
    //}
    //+++end+++ masked by xxb,for TUP地址信号增加备用信号,2005.06.27

    //+++begin+++ added by xxb,for TUP地址信号增加备用信号,2005.06.27
    unsigned char uc = ((*pU) & 0x0f);

    if (TupCfg.AddressSignal[uc] != 0 && TupCfg.AddressSignal[uc] != 0xf)
    {
        pCall->pcRxPhoNumBuf[n++] = TupCfg.AddressSignal[uc];
    }//+++end+++ added by xxb,for TUP地址信号增加备用信号,2005.06.27

    //++End++added by xxb for 非法号码,2004.03.24

    //+++BEGIN+++ Appended by xxb,for 按配置长度收取被叫号码,2003.11.27
    if (n >= pCall->nMaxRxPhoNumLen) //被叫号码收齐
    {
        if (TupCfg.ucDefaultRcvPhoNumLen == 0)
        {
            wRuleIdx = CheckPrefix(p);

            if (wRuleIdx != PREFIX_NOT_FOUND && wRuleIdx != PREFIX_NOT_EXIST)
            {
                pRule = TupCfg.pRule + wRuleIdx;

                if (pRule->bRcvPhoNumCfgLen && !pRule->bPhoNumIsUnfixed)
                    n = pCall->nMaxRxPhoNumLen;
            }
        }
        else if (TupCfg.ucDefaultRcvPhoNumLen > 0)
        {
            if (TupCfg.bRcvPhoNumCfgLen) n = pCall->nMaxRxPhoNumLen;
        }
    }

    pCall->nRxPhoNumPos = n;

    //+++END+++ Appended by xxb,for 按配置长度收取被叫号码,2003.11.27

    if (NO_EVENT != nEventWorkMode && p->pCh)
    {
        EventFilter(E_CHG_RxPhoNumBuf, p->pCh->nAppCh, pCall->nRxPhoNumPos);
    }
}


void AppendRxPhoNumFromSAM(PCIC_INFO p, PUCHAR pucPhoNum)
{
    PCALL_OP pCall = &(p->CallOp);
    WORD wRuleIdx;
    UCHAR r, i, u, len;
    PUCHAR pU = pucPhoNum + sizeof(TUP_HEAD);
    int  n = pCall->nRxPhoNumPos;
    PTUP_RULE pRule;
// char cRxCalleeId; //masked by xxb,for TUP地址信号增加备用信号,2005.06.27


    len = ((*pU) & 0xf0) >> 4;
    pU++;

    for (i = 0, u = *pU; i < len; i++)
    {
        r = i % 2;
        u = *pU;

        //pCall->pcRxPhoNumBuf[n++] = 0x30 + (r ? (u&0xf0)>>4 : (u&0x0f)); //Masked by xxb for 非法号码,2004.03.24

        //++Start++added by xxb for 非法号码,2004.03.24
        //+++begin+++ masked by xxb,for TUP地址信号增加备用信号,2005.06.27
        // cRxCalleeId = 0x30 + (r ? (u&0xf0)>>4 : (u&0x0f));
        // if( cRxCalleeId >= '0' && cRxCalleeId <= '9')
        // {
        //  pCall->pcRxPhoNumBuf[n++] = cRxCalleeId;
        // }
        //+++end+++ masked by xxb,for TUP地址信号增加备用信号,2005.06.27

        //+++begin+++ added by xxb,for TUP地址信号增加备用信号,2005.06.27
        u = (r ? (u & 0xf0) >> 4 : (u & 0x0f));

        if (TupCfg.AddressSignal[u] != 0 && TupCfg.AddressSignal[u] != 0xf)
        {
            pCall->pcRxPhoNumBuf[n++] = TupCfg.AddressSignal[u];
        }

        //+++end+++ added by xxb,for TUP地址信号增加备用信号,2005.06.27
        //++End++added by xxb for 非法号码,2004.03.24

        if (r == 1) pU++;
    }

    //+++BEGIN+++ Appended by xxb,for 按配置长度收取被叫号码,2003.11.27
    if (n >= pCall->nMaxRxPhoNumLen) //被叫号码收齐
    {
        if (TupCfg.ucDefaultRcvPhoNumLen == 0)
        {
            wRuleIdx = CheckPrefix(p);

            if (wRuleIdx != PREFIX_NOT_FOUND && wRuleIdx != PREFIX_NOT_EXIST)
            {
                pRule = TupCfg.pRule + wRuleIdx;

                if (pRule->bRcvPhoNumCfgLen && !pRule->bPhoNumIsUnfixed)
                    n = pCall->nMaxRxPhoNumLen;
            }
        }
        else if (TupCfg.ucDefaultRcvPhoNumLen > 0)
        {
            if (TupCfg.bRcvPhoNumCfgLen) n = pCall->nMaxRxPhoNumLen;
        }
    }

    pCall->nRxPhoNumPos = n;

    //+++END+++ Appended by xxb,for 按配置长度收取被叫号码,2003.11.27

    if (NO_EVENT != nEventWorkMode && p->pCh)
    {
        EventFilter(E_CHG_RxPhoNumBuf, p->pCh->nAppCh, pCall->nRxPhoNumPos);
    }
}


BOOL SaveInfoIAMorIAI(PCIC_INFO p, PTUP_HEAD pH)
{
    UCHAR uc1stPointerOctet, uc;
    WORD i, r, m, wAddrLen, j;
    PCALL_OP pCall = &(p->CallOp);
    PUCHAR  pU    = ((PUCHAR)pH) + sizeof(TUP_HEAD);
//masked by xxb,for TUP地址信号增加备用信号,2005.06.27
// CHAR cRxCallerId;
//masked by xxb,for TUP地址信号增加备用信号,2005.06.27
// CHAR    cRxCalleeId;//added by ouyang for 非法号码,2003.6.25

    //clear phone number receiving buffer

    pCall->nRxCallerIdPos = 0;
    pCall->nRxPhoNumPos = 0;
    pCall->nRx1stPhoNumPos = 0;// added by xxb,2002.5.17
    pCall->nRxCallerIdLen = 0;
    memset(pCall->szRxCallerIdBuf, 0, RxCallerIdBUFSIZE);

    pCall->btSigKD = pCall->btSigKA = *pU;
    pU++;

    p->MsgPointer.w = *((PWORD)pU);
    pU += 2;

    // retrieve phone number and save them
    j = 0;//added by ouyang for 非法号码,2003.6.17

    if ((wAddrLen = p->MsgPointer.bit.wAddrLen) >= RxPhoNumBUFSIZE) return FALSE;

    for (i = 0; i < wAddrLen; i++)
    {
        r = i % 2;
        m = i / 2;

        //++Start++added by ouyang for 非法号码,2003.6.25
        //+++begin+++ masked by xxb,for TUP地址信号增加备用信号,2005.06.27
        // cRxCalleeId = 0x30 + ((r==0) ? (*(pU+m))&0x0f : ((*(pU+m))&0xf0)>>4);
        // if( cRxCalleeId >= '0' && cRxCalleeId <= '9')
        // {
        //  pCall->pcRxPhoNumBuf[j++] = cRxCalleeId;
        // }
        //+++end+++ masked by xxb,for TUP地址信号增加备用信号,2005.06.27

        //+++begin+++ added by xxb,for TUP地址信号增加备用信号,2005.06.27
        uc = ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

        if (TupCfg.AddressSignal[uc] != 0 && TupCfg.AddressSignal[uc] != 0xf)
        {
            pCall->pcRxPhoNumBuf[j++] = TupCfg.AddressSignal[uc];
        }

        //+++end+++ added by xxb,for TUP地址信号增加备用信号,2005.06.27
        //++End++added by ouyang for 非法号码,2003.6.25

        //masked by ouyang for 非法号码,2003.6.25
        //pCall->pcRxPhoNumBuf[i] = 0x30 + ((r==0)?(*(pU+m))&0x0f:((*(pU+m))&0xf0)>>4);
    }

    //pCall->nRxPhoNumPos = wAddrLen;//masked by ouyang for 非法号码,2003.6.25
    pCall->nRxPhoNumPos = j;  //added by ouyang for 非法号码,2003.6.25

    if (NO_EVENT != nEventWorkMode && p->pCh)
    {
        EventFilter(E_CHG_RxPhoNumBuf, p->pCh->nAppCh, pCall->nRxPhoNumPos);
    }

    pU += (wAddrLen + 1) / 2;

    // retrieve caller-ID information in IAI and save them if any

    if (pH->ucH1H0 == C_TUP_IAI)
    {
        uc1stPointerOctet = *pU;
        pU++;

        // retrieve caller-ID information
        //+++BEGIN+++ Appended by xxb, for IAI主叫信息由附加主叫信息位指示,2003.11.27

        if (uc1stPointerOctet&0x04) // caller-ID field is supplied
        {
            p->ucCallerIdFlag = *pU;
            pU++;

            // modify by xxb,2002.5.27 begin
            wAddrLen = (p->ucCallerIdFlag & 0xf0) >> 4;

            if (wAddrLen >= RxCallerIdBUFSIZE) //error occured
            {
                pCall->nRxCallerIdLen = 0;
                return FALSE;
            }

            for (i = 0, j = 0; i < wAddrLen; i++)
            {
                r = i % 2;
                m = i / 2;
                //+++begin+++ masked by xxb,for TUP地址信号增加备用信号,2005.06.27
                // cRxCallerId = 0x30 + ((r==0) ? (*(pU+m))&0x0f : ((*(pU+m))&0xf0)>>4);
                // if( cRxCallerId >= '0' && cRxCallerId <= '9')
                // {
                //  pCall->szRxCallerIdBuf[j++] = cRxCallerId;
                // }
                //+++end+++ masked by xxb,for TUP地址信号增加备用信号,2005.06.27

                //+++begin+++ added by xxb,for TUP地址信号增加备用信号,2005.06.27
                uc = ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

                if (TupCfg.AddressSignal[uc] != 0 && TupCfg.AddressSignal[uc] != 0xf)
                {
                    pCall->szRxCallerIdBuf[j++] = TupCfg.AddressSignal[uc];
                }

                //+++end+++ added by xxb,for TUP地址信号增加备用信号,2005.06.27
            }

            pCall->nRxCallerIdLen = j;

            pU += (wAddrLen + 1) / 2;
            // modify by xxb,2002.5.27 end
        }//+++END+++ Appended by xxb, for IAI主叫信息由附加主叫信息位指示,2003.11.27

        if (uc1stPointerOctet&0x10) // caller-ID field is supplied
        {
            p->ucCallerIdFlag = *pU;
            pU++;

            // modify by xxb,2002.5.27 begin
            wAddrLen = (p->ucCallerIdFlag & 0xf0) >> 4;
            //+++START+++ modified by yushu for 061124 - BUG - 北京加恩科技 - 采用TUP信令，交换机送主叫号码16位时，驱动取不到主叫号码, 2007-01-09
			
 //           if (wAddrLen == 0)
//                wAddrLen = 0x10;

            //+++ END +++ modified by yushu for 061124 - BUG - 北京加恩科技 - 采用TUP信令，交换机送主叫号码16位时，驱动取不到主叫号码, 2007-01-09
            if (wAddrLen >= RxCallerIdBUFSIZE) //error occured
            {
                pCall->nRxCallerIdLen = 0;
                return FALSE;
            }

            for (i = 0, j = 0; i < wAddrLen; i++)
            {
                r = i % 2;
                m = i / 2;
                //+++begin+++ masked by xxb,for TUP地址信号增加备用信号,2005.06.27
                // cRxCallerId = 0x30 + ((r==0) ? (*(pU+m))&0x0f : ((*(pU+m))&0xf0)>>4);
                // if( cRxCallerId >= '0' && cRxCallerId <= '9')
                // {
                //  pCall->szRxCallerIdBuf[j++] = cRxCallerId;
                // }
                //+++end+++ masked by xxb,for TUP地址信号增加备用信号,2005.06.27

                //+++begin+++ added by xxb,for TUP地址信号增加备用信号,2005.06.27
                uc = ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

                if (TupCfg.AddressSignal[uc] != 0 && TupCfg.AddressSignal[uc] != 0xf)
                {
                    pCall->szRxCallerIdBuf[j++] = TupCfg.AddressSignal[uc];
                }

                //+++end+++ added by xxb,for TUP地址信号增加备用信号,2005.06.27
            }

            pCall->nRxCallerIdLen = j;

            pU += (wAddrLen + 1) / 2;
            // modify by xxb,2002.5.27 end
        }

        // retrieve orginal callee address information
        if (uc1stPointerOctet&0x20) // orginal callee address field is supplied
        {
            p->ucOrginalAddrFlag = *pU;
            pU++;

            wAddrLen = (((p->ucOrginalAddrFlag & 0xf0) >> 4) + 1) / 2;

            if (wAddrLen <= 8) memcpy(p->ucOrginalAddrBuf, pU, wAddrLen);

            // added by xxb,2002.5.17 begin
            pCall->nRx1stPhoNumPos = (p->ucOrginalAddrFlag & 0xf0) >> 4;

            if (pCall->nRx1stPhoNumPos >= RxPhoNumBUFSIZE) //error occured
            {
                pCall->nRx1stPhoNumPos = 0;
                return FALSE;
            }

            j = 0;//added by ouyang for 非法号码,2003.6.17

            for (i = 0; i < pCall->nRx1stPhoNumPos; i++)
            {
                r = i % 2;
                m = i / 2;

                uc = ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

                if (TupCfg.AddressSignal[uc] != 0 && TupCfg.AddressSignal[uc] != 0xf
                        && j < RxPhoNumBUFSIZE - 1)
                {
                    pCall->pcRx1stPhoNumBuf[j++] = TupCfg.AddressSignal[uc];
                }
            }

            pCall->nRx1stPhoNumPos = j;//added by ouyang for 非法号码,2003.6.25

            // added by xxb,2002.5.17 end
        }

    }

    return TRUE;
}



void SaveInfoGSM(PCIC_INFO p, PTUP_HEAD pH)
{
    UCHAR t, flag, r, m, i;
    WORD wAddrLen;
    PUCHAR  pU = ((PUCHAR)pH) + sizeof(TUP_HEAD);
    PCALL_OP pCall = &(p->CallOp);
// char cRxCallerId;

    //added by xxb, for Original called address, 2003.12.22
    UCHAR j;
// CHAR cRxCalleeId;

    flag = *pU;    // retrieve “响应类型表示语”
    pU++;

    if (flag&0x01) //响应类型表示语/比特A：主叫用户类别表示语
    {
        p->ucCat = *pU;  // retrieve “主叫用户类别”
        pU++;
    }

    if (flag&0x02) //响应类型表示语/比特B：主叫用户线标识表示语
    {
        p->ucCallerIdFlag = *pU;
        pU++;

        for (i = 0, wAddrLen = (p->ucCallerIdFlag & 0xf0) >> 4; i < wAddrLen; i++)
        {
            r = i % 2;
            m = i / 2;
            //+++begin+++ masked by xxb,for TUP地址信号增加备用信号,2005.06.27
            // cRxCallerId = 0x30 + ((r==0) ? (*(pU+m))&0x0f : ((*(pU+m))&0xf0)>>4);
            // if( cRxCallerId >= '0' && cRxCallerId <= '9' )
            //  pCall->szRxCallerIdBuf[pCall->nRxCallerIdLen++] = cRxCallerId;
            //+++end+++ masked by xxb,for TUP地址信号增加备用信号,2005.06.27

            //+++begin+++ added by xxb,for TUP地址信号增加备用信号,2005.06.27
            t = ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

            if (TupCfg.AddressSignal[t] != 0 && TupCfg.AddressSignal[t] != 0xf)
            {
                pCall->szRxCallerIdBuf[pCall->nRxCallerIdLen++] = TupCfg.AddressSignal[t];
            }

            //+++end+++ added by xxb,for TUP地址信号增加备用信号,2005.06.27
        }

        pU += (wAddrLen + 1) / 2;
    }

    if (flag&0x04) //响应类型表示语/比特C：来话中继和转接交换局标识表示语
    {
        t = *pU;
        pU++;

        if ((t&0x0f) == 1) pU += 3;     //采用信号点编码
        else              pU += (((t & 0xf0) >> 4) + 1) / 2; //主叫用户线表示的一部分

        t = *pU;

        pU++;

        pU += t;
    }

    if (flag&0x08) //响应类型表示语/比特D：原被叫地址表示语
    {
        p->ucOrginalAddrFlag = *pU;
        pU++;

        memcpy(p->ucOrginalAddrBuf, pU, (((p->ucOrginalAddrFlag&0xf0) >> 4) + 1) / 2);

        //+++BEGIN+++ added by xxb, for Original called address, 2002.5.17
        pCall->nRx1stPhoNumPos = (p->ucOrginalAddrFlag & 0xf0) >> 4;

        if (pCall->nRx1stPhoNumPos >= RxPhoNumBUFSIZE) //error occured
        {
            pCall->nRx1stPhoNumPos = 0;
            return;
        }

        j = 0;

        for (i = 0; i < pCall->nRx1stPhoNumPos; i++)
        {
            r = i % 2;
            m = i / 2;

            t = ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

            if (TupCfg.AddressSignal[t] != 0 && TupCfg.AddressSignal[t] != 0xf
                    && j < RxPhoNumBUFSIZE - 1)
            {
                pCall->pcRx1stPhoNumBuf[j++] = TupCfg.AddressSignal[t];
            }
        }

        pCall->nRx1stPhoNumPos = j;

        //+++END+++ added by xxb, for Original called address, 2003.12.22
    }
}


void CalculateTupCicCtrl(PCIC_INFO p)
{
// DWORD dwDpc = (Dpc.ucMsa<<16) + (Dpc.ucSsa<<8) + Dpc.ucSp;   // masked by cxg for multi-DPC,2002.04.02
// DWORD dwSpc = (Opc.ucMsa<<16) + (Opc.ucSsa<<8) + Opc.ucSp;   // masked by cxg for multi-DPC,2002.04.02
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
}

#ifdef SHP_A3_TRACE
//void DVTupCallProc(PCIC_INFO p, WORD wEvent)
#define DVTupCallProc(p, wEvent) \
    { \
        wsprintf(szDVStr, "<TUP> pcm=%u ts=%u: rcv \"%s\" when \"%s\"", \
                 (p)->ucLocalPcmNo, \
                 (p)->ucTs, \
                 TranslateEvent((wEvent), szDVStr0), \
                 TranslateCicState((p)->CallOp.wCallStep,szDVStr1)); \
				 debug_print(LOG_ERR,szDVStr);\
    }
#else
#define DVTupCallProc(p, wEvent) {}
#endif

// append by xxb,2002.4.25
void CallPendingProc(PCH_INFO pCh)
{
    PCALL_OP pCall = pCh->pCallOp;

    switch (pCall->nPendingReason)
    {
    case PEND_SsxUnusable:    // 数字中继通道：信令不可用
    case PEND_CircuitReset:    // 数字中继通道：电路复原
    case PEND_PcmSyncLos:    // 数字中继通道：基本祯同步丢失时间超过100ms
    case PEND_CalleeHangupOnTalking: // 自动呼出：通话建立后被叫先挂机
    case PEND_RemoteHangupOnTalking: // 自动呼入：通话时主叫先挂机
    case PEND_CalleeHangupOnWaitRemotePickUp:// added by cqb for SHCTI030902 数字中继通道：自动呼出后等待被叫挂机时检测到被叫用户先挂机
        StopRecAndPlayOnRemoteHangup(pCh); //added by xxb for 恒生,01.09,2002
        break;
    }
}
extern MSU  g_tempMsu;

BOOL OnCicEvnt(WORD wEvent, PCIC_INFO p, PVOID pvData, WORD wMsuLen)
{
    WORD  wRuleIdx;
    PCALL_OP pCall = &(p->CallOp);
    PUCHAR  pU;
    PTUP_RULE pRule;
    int   nANX;

    switch (wEvent)
    {
        //------------------ handles event generated by CIC timer--------------------------
    case E_TUP_TIMER:

        switch (pCall->wCallStep)
        {
        case S_CALL_LOCKED:
        case S_CALL_PICKUPED:

            if (wMsuLen == C_TIME_60S) // 通道被申请后20秒内没有后续操作，则自动释放
            {
                WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);
                ClearTupAutoCallResult(p);
                TupToNextStep(p, TupSetChToIdle(p, pCall));
                return TRUE;
            }

            break;

        case S_TUP_WaitDialAnswer:

            if (wMsuLen == C_TIME_30S)
            {
                WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);
                SetTupAutoDialResult(p, DIAL_FAILURE);
                pCall->wAutoDialFailReason = ATDL_WaitDialAnsTimeout;
                pCall->nPendingReason = PEND_AutoDialFailed;  // 呼出失败：地址不全
                TupToNextStep(p, S_CALL_PENDING);

                if (p->pCh) CallPendingProc(p->pCh);

                return TRUE;
            }

            break;

        case S_CALL_WAIT_REMOTE_PICKUP:  // 自动呼出时等待被叫用户摘机: 60秒后被叫仍然没有摘机

			if (p->nMaxWaitAutoDialAnswerTime > 0)
			{
				if (wMsuLen >= p->nMaxWaitAutoDialAnswerTime) //added by yxh for TupWaitRemotePickUp, 2005.06.07
				{
					SendCSM_XXX(p, p->wCic, C_TUP_CLF);//added by gaoliang for sc-3209 主叫挂起时，被叫仍为振铃 /2009/07/08
					p->bT4OutToPending = TRUE;//added by xiaxinjun for DS-11121 2012.07.05
					SetTupAutoDialResult(p, DIAL_NOANSWER);
					pCall->wAutoDialFailReason = ATDL_WaitRemotePickupTimeout;
					pCall->nPendingReason = PEND_AutoDialFailed;  // 呼出失败：地址不全
					TupToNextStep(p, S_CALL_PENDING);//reverted by xiaxinjun for DS-11121 2012.07.05 
					//TupToNextStep(p, S_TUP_WaitRLG);//added by gaoliang for sc-3209 主叫挂起时，被叫仍为振铃 /2009/07/08 //masked by xiaxinjun for DS-11121 2012.07.05
					if (p->pCh) CallPendingProc(p->pCh);

					return TRUE;
				}
			}
			else
			{
				if (wMsuLen >= TupCfg.wTupMaxWaitAutoDialAnswerTime)//added by yxh for TupWaitRemotePickUp, 2005.06.07
				{
					SendCSM_XXX(p, p->wCic, C_TUP_CLF);//added by gaoliang for sc-3209 主叫挂起时，被叫仍为振铃 /2009/07/08 
					p->bT4OutToPending = TRUE;//added by xiaxinjun for DS-11121 2012.07.05
					SetTupAutoDialResult(p, DIAL_NOANSWER);
					pCall->wAutoDialFailReason = ATDL_WaitRemotePickupTimeout;
					pCall->nPendingReason = PEND_AutoDialFailed;  // 呼出失败：地址不全
					TupToNextStep(p, S_CALL_PENDING);//reverted by xiaxinjun for DS-11121 2012.07.05 
					//TupToNextStep(p, S_TUP_WaitRLG);//added by gaoliang for sc-3209 主叫挂起时，被叫仍为振铃 /2009/07/08 //masked by xiaxinjun for DS-11121 2012.07.05
					if (p->pCh) CallPendingProc(p->pCh);

					return TRUE;
				}

			}
            

            break;

        case S_TUP_WaitGSM:

            switch (wMsuLen)
            {
            case C_TIME_5S:
                WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);

                if (pCall->bAutoSendKB)  //收号结束，由驱动程序自动发送ACM
                {
                    SendSBM_ACM(p, p->wCic, p->ucACM);
                    TupToNextStep(p, S_CALL_RINGING);
                }
                else       //收号结束，等候应用程序设置发送后向建立消息(成功或不成功)
                {
                    pCall->nPendingReason = PEND_WaitBckStpMsg;
                    TupToNextStep(p, S_CALL_PENDING);

                    if (p->pCh) CallPendingProc(p->pCh);
                }

                return TRUE;
            }

            break;

        case S_TUP_WaitPrefix:
        case S_TUP_WaitSAM:

            switch (wMsuLen)
            {
            case C_TIME_20S:
                WriteTupWarningLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent); //appended by cxg,2002.09.06
                SendUBM_XXX(p, p->wCic, C_TUP_ADI);
                TupToNextStep(p, S_TUP_WaitCLF);

                p->bNeedSendCFL = TRUE;//added by ouyang for TUP不能进入空闲,2004.6.12
                return TRUE;
            }

            return TRUE;

        case S_TUP_WaitCLF:  // 4.4.6.4.2.b): 收不到主叫方拆线信号的处理

            switch (wMsuLen)
            {
            case C_TIME_10S:
            case C_TIME_20S:
            case C_TIME_30S:
            case C_TIME_40S:
            case C_TIME_50S:

                if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

                if (p->bNeedSendCFL) SendUBM_XXX(p, p->wCic, C_TUP_CFL);

                return TRUE;

            case C_TIME_60S:
                WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);

                p->bNeedSendCFL = FALSE;

                SendCSM_XXX(p, p->wCic, C_TUP_RSC);

                p->bRSCTimer = TRUE; // added by ouyang for TUP不能进入空闲,2004.6.12

                TupToNextStep(p, S_TUP_WaitRLG);

                return TRUE;
            }

            break;

        case S_TUP_WaitRLG:

            if (p->bRSCTimer) // added by ouyang for TUP不能进入空闲,2004.6.12
            {
                if (wMsuLen == C_TIME_10S)
                {
                    WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);
                    pCall->dwTimeCnt = 0;
                    SendCSM_XXX(p, p->wCic, C_TUP_RSC);
                }

                return TRUE;
            }

            switch (wMsuLen)
            {
            case C_TIME_10S:
            case C_TIME_20S:
            case C_TIME_30S:
            case C_TIME_40S:
            case C_TIME_50S:

                if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

                SendCSM_XXX(p, p->wCic, C_TUP_CLF);

                return TRUE;

            case C_TIME_60S:
                WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);

                pCall->dwTimeCnt = 0;

                SendCSM_XXX(p, p->wCic, C_TUP_RSC);

                p->bRSCTimer = TRUE;//added by ouyang for TUP不能进入空闲,2004.6.12

                return TRUE;
            }

            break;

        case S_TUP_WaitSetCallerID:  // added by liuby for 等待设置主叫号码 04.7.25

            switch (wMsuLen)
            {
            case C_TIME_2S:

                if (!SendFSM_GSM(p, p->ucGRQ_RTP)) return FALSE;

                TupToNextStep(p, S_TUP_WaitDialAnswer);

                //发送空的主叫

                return TRUE;
            }

            break;
        }
        break;



        //------------------ handles TUP-MSU for single CIC --------------------------
    case C_TUP_IAM:
    case C_TUP_IAI:

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        switch (pCall->wCallStep)
        {
        case S_TUP_WaitDialAnswer:  // 检出同抢
        case S_TUP_WaitSetCallerID://added by liuby 04.7.25 for 等待设置主叫号码

            if (p->ucIsUnderMyCtrl)  // 本方主控电路: 丢弃IAM/IAI，本方呼出继续进行。
            {
                return TRUE;
            }
            else       // 非本方主控电路: 本方放弃呼出，完成对方接续。
            {
                WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);
                SetTupAutoDialResult(p, DIAL_FAILURE);
                pCall->wAutoDialFailReason = ATDL_DoubleOccupy;
            }        //注意：上述代码完成后将直接执行“case S_CALL_PICKUPED:”以后代码

        case S_CALL_STANDBY:
        case S_CALL_LOCKED:
        case S_CALL_PICKUPED:
        case S_CALL_LocalBlock:
        case S_CALL_RemoteBlock:
            p->ucH1H0 = (UCHAR) wEvent;

			if (wEvent == C_TUP_IAM)	//save IAM msu
			{
				p->wIAMLength = g_tempMsu.wLength;
				memcpy(p->ucIAMContent, g_tempMsu.ucMsgBuf, g_tempMsu.wLength);
			}

            SaveInfoIAMorIAI(p, (PTUP_HEAD)pvData);

            RmvFromIdleCicQueue(p);

            if (TupCfg.ucDefaultRcvPhoNumLen > 0) // 按定长方式收号
            {
                pCall->nMaxRxPhoNumLen = TupCfg.ucDefaultRcvPhoNumLen;
                p->bNeedCallerId = TupCfg.bNeedCallerId;
            }
            else         // 按字冠方式收号
            {
                if ((wRuleIdx = CheckPrefix(p)) == PREFIX_NOT_FOUND) //局号未收齐
                {
                    TupToNextStep(p, S_TUP_WaitPrefix);
                    return TRUE;
                }
                else if (wRuleIdx == PREFIX_NOT_EXIST)   //收到未定义局号
                {
                    SendUBM_XXX(p, p->wCic, C_TUP_UNN);
                    TupToNextStep(p, S_TUP_WaitCLF);

                    p->bNeedSendCFL = TRUE;//added by ouyang for TUP不能进入空闲,2004.6.12
                    return TRUE;
                }
                else            // prefix found
                {
                    pRule = TupCfg.pRule + wRuleIdx;

                    if (pRule->bPhoNumIsUnfixed) // by yxh for 改进SS7收号规则, 2003.11.14
                    {
                        pCall->nPendingReason = PEND_WaitBckStpMsg;
                        TupToNextStep(p, S_CALL_PENDING);

                        if (p->pCh) CallPendingProc(p->pCh);

                        return TRUE;
                    }

                    pCall->nMaxRxPhoNumLen = pRule->ucMaxPhoNum;

                    p->bNeedCallerId = pRule->bNeedCallerId;
                }
            }

            if (pCall->nRxPhoNumPos >= pCall->nMaxRxPhoNumLen) //被叫号码收齐
            {
                //+++BEGIN+++ Appended by xxb,for 按配置长度收取被叫号码,2003.11.27
                if (TupCfg.ucDefaultRcvPhoNumLen > 0)
                {
                    if (TupCfg.bRcvPhoNumCfgLen) pCall->nRxPhoNumPos = pCall->nMaxRxPhoNumLen;
                }
                else if (pRule)
                {
                    if (pRule->bRcvPhoNumCfgLen && !pRule->bPhoNumIsUnfixed)
                        pCall->nRxPhoNumPos = pCall->nMaxRxPhoNumLen;
                }

                //+++END+++ Appended by xxb,for 按配置长度收取被叫号码,2003.11.27

                if (p->bNeedCallerId && pCall->nRxCallerIdLen == 0)  //需要接收callerID
                {
                    SendBSM_GRQ(p, p->wCic, p->ucGRQ);

                    TupToNextStep(p, S_TUP_WaitGSM);
                    return TRUE;
                }
                else if (pCall->bAutoSendKB)  //收号结束，由驱动程序自动决定发送ACM的值 ????
                {
                    SendSBM_ACM(p, p->wCic, p->ucACM);
                    TupToNextStep(p, S_CALL_RINGING);
                    return TRUE;
                }
                else        //收号结束，等候应用程序设置发送后向建立消息(成功或不成功)
                {
                    pCall->nPendingReason = PEND_WaitBckStpMsg;
                    TupToNextStep(p, S_CALL_PENDING);

                    if (p->pCh) CallPendingProc(p->pCh);

                    return TRUE;
                }
            }
			else
			{
				if (!pCall->bAutoSendKB)	//号码还未收完，继续收号
				{

					pCall->nPendingReason = PEND_WaitBckStpMsg;
					TupToNextStep(p, S_CALL_PENDING);

					if (p->pCh) CallPendingProc(p->pCh);

					return TRUE;
				}
			}

            TupToNextStep(p, S_TUP_WaitSAM); //被叫号码没有收齐

            return TRUE;

        default:
            SendUBM_XXX(p, p->wCic, C_TUP_SEC);
            WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);
            return FALSE;
        }

        break;

    case C_TUP_SAO:
    case C_TUP_SAM:

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        if (wEvent == C_TUP_SAO) AppendRxPhoNumFromSAO(p, (PUCHAR)pvData);
        else                    AppendRxPhoNumFromSAM(p, (PUCHAR)pvData);

        switch (pCall->wCallStep)
        {
        case S_TUP_WaitSAM:
        case S_TUP_WaitPrefix:

            if (pCall->wCallStep == S_TUP_WaitPrefix)
            {
                if ((wRuleIdx = CheckPrefix(p)) == PREFIX_NOT_FOUND) //局号未收齐
                {
                    TupToNextStep(p, S_TUP_WaitPrefix);
                    return TRUE;
                }
                else if (wRuleIdx == PREFIX_NOT_EXIST)   //收到未定义局号
                {
                    SendUBM_XXX(p, p->wCic, C_TUP_UNN);
                    TupToNextStep(p, S_TUP_WaitCLF);
                    p->bNeedSendCFL = TRUE;//added by ouyang for TUP不能进入空闲,2004.6.12
                    return TRUE;
                }
                else            // prefix found
                {
                    pRule = TupCfg.pRule + wRuleIdx;

                    if (pRule->bPhoNumIsUnfixed) // added by yxh for 改进SS7收号规则, 2003.11.14
                    {
                        pCall->nPendingReason = PEND_WaitBckStpMsg;
                        TupToNextStep(p, S_CALL_PENDING);

                        if (p->pCh) CallPendingProc(p->pCh);

                        return TRUE;
                    }

                    pCall->nMaxRxPhoNumLen = pRule->ucMaxPhoNum;

                    p->bNeedCallerId = pRule->bNeedCallerId;
                }
            }

            if (pCall->nRxPhoNumPos >= pCall->nMaxRxPhoNumLen) //被叫号码收齐
            {
                if (p->bNeedCallerId && pCall->nRxCallerIdLen == 0)  //需要接收callerID
                {
                    SendBSM_GRQ(p, p->wCic, p->ucGRQ);

                    TupToNextStep(p, S_TUP_WaitGSM);
                    return TRUE;
                }
                else if (pCall->bAutoSendKB)  //收号结束，由驱动程序自动决定发送ACM的值 ????
                {
                    SendSBM_ACM(p, p->wCic, p->ucACM);
                    TupToNextStep(p, S_CALL_RINGING);
                    return TRUE;
                }
                else        //收号结束，等候应用程序设置发送后向建立消息(成功或不成功)
                {
                    pCall->nPendingReason = PEND_WaitBckStpMsg;
                    TupToNextStep(p, S_CALL_PENDING);

                    if (p->pCh) CallPendingProc(p->pCh);

                    return TRUE;
                }
            }

            TupToNextStep(p, S_TUP_WaitSAM);

            return TRUE;

        default:

            if (pCall->wCallStep == S_CALL_PENDING     //appended by cxg,2002.09.06
                    && pCall->nPendingReason == PEND_WaitBckStpMsg)  //appended by cxg,2002.09.06
            {              //appended by cxg,2002.09.06
                break;            //appended by cxg,2002.09.06
            }              //appended by cxg,2002.09.06
            else             //appended by cxg,2002.09.06
            {              //appended by cxg,2002.09.06
                WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);
                return FALSE;
            }              //appended by cxg,2002.09.06
        }

        break;

    case C_TUP_GSM:

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        switch (pCall->wCallStep)
        {
        case S_TUP_WaitGSM:
            SaveInfoGSM(p, (PTUP_HEAD)pvData);

            if (pCall->bAutoSendKB)   //收号结束，由驱动程序自动决定发送ACM的值
            {
                SendSBM_ACM(p, p->wCic, p->ucACM);
                TupToNextStep(p, S_CALL_RINGING);
                return TRUE;
            }
            else        //收号结束，等候应用程序设置发送ACM的值
            {
                pCall->nPendingReason = PEND_WaitBckStpMsg;
                TupToNextStep(p, S_CALL_PENDING);

                if (p->pCh) CallPendingProc(p->pCh);

                return TRUE;
            }

            break;
        }

        WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);

        break;

    case C_TUP_CLF:

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        switch (pCall->wCallStep)
        {
        case S_CALL_TALKING:

            if (pCall->btCallDir == C_AUTOCALL_IN) // 呼入：主叫先挂机
            {
                p->btRemoteHangupType = C_TUP_CLF;
                pCall->nPendingReason = PEND_RemoteHangupOnTalking;
                TupToNextStep(p, S_CALL_PENDING);

                if (p->pCh) CallPendingProc(p->pCh);

                return TRUE;
            }

            break;

        case S_TUP_WaitCLF:
        case S_TUP_WaitPrefix:
        case S_TUP_WaitSAM:
        case S_TUP_WaitGSM:
        case S_CALL_PENDING:
            SendCCM_XXX(p, p->wCic, C_TUP_RLG); // 4.4.6.5.a
            ClearTupAutoCallResult(p);
            TupToNextStep(p, TupSetChToIdle(p, pCall));
            return TRUE;

        case S_CALL_RINGING: // added by mengjin for RingToPending,2005.7.11

            if (TupCfg.bRingToPending)
            {
                p->btRemoteHangupType = C_TUP_CLF;
                pCall->nPendingReason = PEND_RemoteHangupOnRinging;
                TupToNextStep(p, S_CALL_PENDING);

                if (p->pCh) CallPendingProc(p->pCh);

                return TRUE;
            }
            else
            {
                SendCCM_XXX(p, p->wCic, C_TUP_RLG); // 4.4.6.5.a
                ClearTupAutoCallResult(p);
                TupToNextStep(p, TupSetChToIdle(p, pCall));
                return TRUE;
            }
        }

        SendCCM_XXX(p, p->wCic, C_TUP_RLG); // 4.4.6.5.a

        WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);
        break;

    case C_TUP_CCL: //主叫用户挂机信号

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        switch (pCall->wCallStep)
        {
        case S_CALL_TALKING:

            if (pCall->btCallDir == C_AUTOCALL_IN)     // 自动呼入：主叫先挂机
            {
                if (p->bCalleeHoldFlag) // added by xxb, for Tup被叫锁定,2005.07.19
                {
                    SendNCB_XXX(p, p->wCic, C_TUP_OPR);
                }
                else
                {
                    p->btRemoteHangupType = C_TUP_CCL;
                    pCall->nPendingReason = PEND_RemoteHangupOnTalking; // 挂起原因：主叫先挂机
                    TupToNextStep(p, S_CALL_PENDING);

                    if (p->pCh) CallPendingProc(p->pCh);
                }

                return TRUE;
            }
            else
            {
            }

            break;
        }

        WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);

        break;



        //———————————————————————————————————————
        //————————————————呼出自动接续—————————————————
        //———————————————————————————————————————

    case C_TUP_GRQ:

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        switch (pCall->wCallStep)
        {
        case S_TUP_WaitDialAnswer:
            //**Start** added by liuby 04.7.25 for 等待设置主叫号码

            if (pCall->nTxCallerIdLen == 0 && (((PTUP_MSU)pvData)->Ex.ucGRQ_RTP) & 0x02)
            {//主叫长度为零并且对端请求主叫
                if (pCall->bAutoSendGSM)
                {
                    if (!SendFSM_GSM(p, ((PTUP_MSU)pvData)->Ex.ucGRQ_RTP))
                        return FALSE;

                    TupToNextStep(p, S_TUP_WaitDialAnswer);

                    return TRUE;
                }

                p->ucGRQ_RTP = (((PTUP_MSU)pvData)->Ex.ucGRQ_RTP);

                TupToNextStep(p, S_TUP_WaitSetCallerID);
                return TRUE;
            }

            //**End** added by liuby 04.7.25 for 等待设置主叫号码
            if (!SendFSM_GSM(p, ((PTUP_MSU)pvData)->Ex.ucGRQ_RTP)) return FALSE;

            TupToNextStep(p, S_TUP_WaitDialAnswer);

            return TRUE;
        }

        WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);

        break;


    case C_TUP_ACM:

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        switch (pCall->wCallStep)
        {
        case S_TUP_WaitDialAnswer:
        case S_TUP_WaitSetCallerID://added by liuby 04.7.25 for 等待设置主叫号码
            //pCall->btSigKB         = *(((PCHAR)pvData)+sizeof(TUP_HEAD)+1);  //save ACM to btSigKB//masked by ouyang for KB值总是为0,2003.3.21
            pCall->btSigKB         = *(((PCHAR)pvData) + sizeof(TUP_HEAD));  //save ACM to btSigKB  //added by ouyang for KB值总是为0,2003.3.21
            SetTupAutoDialResult(p, DIAL_ECHOTONE);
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
            TupToNextStep(p, S_CALL_WAIT_REMOTE_PICKUP);
            return TRUE;
        }

        WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);

        break;

    case C_TUP_CFL:

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        if (pCall->wCallStep == S_CALL_WAIT_REMOTE_PICKUP) // appended by cqb for 031126 : 振铃时挂机BUG , 2003.11.29
        {
            pCall->nPendingReason  = PEND_CalleeHangupOnWaitRemotePickUp;

            SetTupAutoDialResult(p, DIAL_FAILURE);  // appended by wy HangupRingSendCBK,added by cxq for Linux to window, 2006.01.18
            pCall->wAutoDialFailReason = ATDL_RcvCFL; // appended by wy HangupRingSendCBK,added by cxq for Linux to window, 2006.01.18
            TupToNextStep(p, S_CALL_PENDING);

            if (p->pCh) CallPendingProc(p->pCh);

            break;
        }

        //+++start+++ added by cxq for TUP 通话状态收到不正常消息CFL, 2007.09.11
        else if (pCall->wCallStep == S_CALL_TALKING)
        {
            pCall->nPendingReason  = PEND_CalleeHangupOnTalking;

            TupToNextStep(p, S_CALL_PENDING);

            if (p->pCh) CallPendingProc(p->pCh);

            break;
        }

        //+++ end +++ added by cxq for TUP 通话状态收到不正常消息CFL, 2007.09.11

        SendCSM_XXX(p, p->wCic, C_TUP_CLF);  // 呼叫故障信号：4.4.6.3

        switch (pCall->wCallStep)
        {
        case S_TUP_WaitDialAnswer:
        case S_TUP_WaitSetCallerID:    //added by liuby 04.7.25 for 等待设置主叫号码
            SetTupAutoDialResult(p, DIAL_FAILURE);
            pCall->wAutoDialFailReason = ATDL_RcvCFL;
            pCall->nPendingReason  = PEND_AutoDialFailed;  // 呼出失败：地址不全
            TupToNextStep(p, S_CALL_PENDING);

            if (p->pCh) CallPendingProc(p->pCh);

            break;
        }

        WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);

        break;

    case C_TUP_SSB:  // Srbscriber-busy signal(electical) // 呼出失败：呼叫遇被叫忙
    case C_TUP_SLB:  // Subscriber Local busy signal   // 呼出失败：呼叫遇被叫忙(被叫用户市忙)
    case C_TUP_STB:  // Subscriber toll busy signal   // 呼出失败：呼叫遇被叫忙(被叫用户长忙)
    case C_TUP_SEC:  // Switching-equipment-congestion signal
    case C_TUP_CGC:  // Circuit-group-congestion signal
    case C_TUP_NNC:  // National-network-congestion signal
    case C_TUP_LOS:  // Line-out-of-service signal
    case C_TUP_SST:  // Send-special-information tone signal
    case C_TUP_ACB:  // Access barred signal
    case C_TUP_DPN:  // Digital path notwork management message group
    case C_TUP_EUM:  // Extended unsuccessful backward setup information message
    case C_TUP_ADI:  // Address incomplete signal
    case C_TUP_UNN:

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        switch (pCall->wCallStep)
        {
        case S_TUP_WaitDialAnswer:
        case S_TUP_WaitSetCallerID://added by liuby 04.7.25 for 等待设置主叫号码
        case S_CALL_WAIT_REMOTE_PICKUP: // appended by cqb for 031126 : 振铃时挂机BUG , 2003.11.27

            switch (wEvent)
            {
            case C_TUP_SSB:
            case C_TUP_SLB:
            case C_TUP_STB:
                SetTupAutoDialResult(p, DIAL_BUSYTONE);
                break;
            case C_TUP_UNN:
                SetTupAutoDialResult(p, DIAL_INVALID_PHONUM);
                break;
            case C_TUP_SEC:
            case C_TUP_CGC:
            case C_TUP_NNC:
            case C_TUP_LOS:
            case C_TUP_SST:
            case C_TUP_ACB:
            case C_TUP_DPN:
            case C_TUP_EUM:
            case C_TUP_ADI:
                SetTupAutoDialResult(p, DIAL_FAILURE);
                break;
            }

            switch (wEvent)
            {
            case C_TUP_SSB: pCall->wAutoDialFailReason = ATDL_RcvSSB; break;
            case C_TUP_SLB: pCall->wAutoDialFailReason = ATDL_RcvSLB; break;
            case C_TUP_STB: pCall->wAutoDialFailReason = ATDL_RcvSTB; break;
            case C_TUP_UNN: pCall->wAutoDialFailReason = ATDL_RcvUNN; break;
            case C_TUP_SEC: pCall->wAutoDialFailReason = ATDL_RcvSEC; break;
            case C_TUP_CGC: pCall->wAutoDialFailReason = ATDL_RcvCGC; break;
            case C_TUP_NNC: pCall->wAutoDialFailReason = ATDL_RcvNNC; break;
            case C_TUP_LOS: pCall->wAutoDialFailReason = ATDL_RcvLOS; break;
            case C_TUP_SST: pCall->wAutoDialFailReason = ATDL_RcvSST; break;
            case C_TUP_ACB: pCall->wAutoDialFailReason = ATDL_RcvACB; break;
            case C_TUP_DPN: pCall->wAutoDialFailReason = ATDL_RcvDPN; break;
            case C_TUP_EUM: pCall->wAutoDialFailReason = ATDL_RcvEUM; break;
            case C_TUP_ADI: pCall->wAutoDialFailReason = ATDL_RcvADI; break;
            }

            pCall->nPendingReason  = PEND_AutoDialFailed;  // 呼出失败：地址不全

            TupToNextStep(p, S_CALL_PENDING);

            if (p->pCh) CallPendingProc(p->pCh);

            return TRUE;
        }

        WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);

        break;

    case C_TUP_ANU:    // 呼出：应答信号、计费未说明
    case C_TUP_ANC:    // 呼出：应答信号、计费
    case C_TUP_ANN:    // 呼出：应答信号、免费
        p->wANX = wEvent;  //added by cxq for Tup 呼叫获取摘机信息, 2006.06.21

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        switch (pCall->wCallStep)
        {
        case S_TUP_WaitDialAnswer:
        case S_CALL_WAIT_REMOTE_PICKUP:

            if (p->pCh)
            {
                if (!p->pCh->ucAlwaysRxDtmf) EnableRxDtmf(p->pCh, TRUE);

                if (!p->pCh->ucAlwaysDetectBI) SetDetectBargeIn(p->pCh, TRUE);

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
            }

            SetTupAutoDialResult(p, DIAL_VOICE);

            pCall->btCallDir       = C_AUTOCALL_OUT;
            TupToNextStep(p, S_CALL_TALKING);
            return TRUE;
        }

        WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);

        break;

    case C_TUP_CBK:    // 呼出：被叫挂机信号

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        switch (pCall->wCallStep)
        {
        case S_CALL_TALKING:
        case S_CALL_WAIT_REMOTE_PICKUP: //added by cxq for Linux to window, 2006.01.18

            if (pCall->wCallStep == S_CALL_TALKING)
            {
                pCall->nPendingReason = PEND_CalleeHangupOnTalking; // appended by cqb for 031126 : 振铃时挂机BUG , 2003.11.27
            }
            else if (pCall->wCallStep == S_CALL_WAIT_REMOTE_PICKUP)
            {
                pCall->nPendingReason = PEND_CalleeHangupOnWaitRemotePickUp;

                SetTupAutoDialResult(p, DIAL_FAILURE);  // appended by wy HangupRingSendCBK
                pCall->wAutoDialFailReason = ATDL_RcvCBK; // appended by wy HangupRingSendCBK
            }

            TupToNextStep(p, S_CALL_PENDING);

            if (p->pCh) CallPendingProc(p->pCh);

            return TRUE;

        case S_TUP_WaitRLG: //呼出时主叫、被叫同时挂机
            return TRUE;
        }

        WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);

        break;

    case C_TUP_RLG:    // 呼出：收到释放监护信号

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        switch (pCall->wCallStep)
        {
        case S_TUP_WaitRLG:
            ClearTupAutoCallResult(p);
            TupToNextStep(p, TupSetChToIdle(p, pCall)); 
            p->bRSCTimer = FALSE;//added by ouyang for TUP不能进入空闲,2004.6.12
            return TRUE;

        case S_TUP_WaitPcmReset:  // added by xxb, for TUP支持单电路复原,2005.05.27

            if (TRUE == p->bRSCTimer)
            {
                TupToNextStep(p, TupSetChToIdle(p, pCall));
                p->bRSCTimer = FALSE;
                return TRUE;
            }

            break;
        }

        WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);

        break;

    case E_TUPPCM_Sync:

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        pCall->dwUnavailableFlag &= (~UNAVAILABLE_PcmSyncLos);

        if (pCall->wCallStep != S_CALL_UNAVAILABLE)
            WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);//added by ouyang for tup假空闲,2004.1.12

        return TRUE;

    case E_TUPPCM_SyncLos:
        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        pCall->dwUnavailableFlag |= UNAVAILABLE_PcmSyncLos;

        switch (pCall->wCallStep)
        {
        case S_TUP_WaitDialAnswer:
        case S_TUP_WaitSetCallerID://added by liuby 04.7.25 for 等待设置主叫号码
        case S_CALL_TALKING:
        case S_CALL_PENDING:
            SetTupAutoDialResult(p, DIAL_FAILURE);
            pCall->wAutoDialFailReason = ATDL_PcmSyncLos;
            pCall->nPendingReason = PEND_PcmSyncLos;  // 通话时MTP3不可用
            TupToNextStep(p, S_CALL_PENDING);

            if (p->pCh) CallPendingProc(p->pCh);

            return TRUE;

        case S_CALL_STANDBY:
            RmvFromIdleCicQueue(p);

            break;

        default:
//   WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);
            break;
        }

        TupToNextStep(p, S_CALL_UNAVAILABLE);

        return TRUE;

        //------------------ handles event coming from SS7-SERVER -------------

    case E_MTP3_Usable:      // MTP3 is in service now

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        pCall->dwUnavailableFlag &= (~UNAVAILABLE_Mtp3Unusuable); // appended by cxg for V3.31,南京

        switch (pCall->wCallStep)
        {
        case S_CALL_UNAVAILABLE:
            CalculateTupCicCtrl(p);
            TupToNextStep(p, S_TUP_WaitPcmReset);
            break;

        default:
            WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);
            break;
        }

        return TRUE;

        //+++BEGIN+++ appened by xxb,for 七号信令服务器与客户端连接非正常断开,客户端状态错误, 2003.06.24

    case E_NET_DISCONNECTED:

        switch (pCall->wCallStep)
        {
        case S_TUP_WaitDialAnswer:
        case S_TUP_WaitSetCallerID://added by liuby 04.7.25 for 等待设置主叫号码
        case S_CALL_WAIT_REMOTE_PICKUP:
        case S_CALL_TALKING:
        case S_CALL_PENDING:

            switch (pCall->wCallStep)
            {
            case S_TUP_WaitDialAnswer:
            case S_TUP_WaitSetCallerID://added by liuby 04.7.25 for 等待设置主叫号码
            case S_CALL_WAIT_REMOTE_PICKUP:
                SetTupAutoDialResult(p, DIAL_FAILURE);
                pCall->wAutoDialFailReason = ATDL_Mtp3Unusable;
                break;
            }

            pCall->nPendingReason = PEND_SsxUnusable;     // 通话时MTP3不可用

            TupToNextStep(p, S_CALL_PENDING);

            if (p->pCh) CallPendingProc(p->pCh);

            return TRUE;

        case S_CALL_STANDBY:
            RmvFromIdleCicQueue(p);

            break;

        case S_CALL_LocalBlock:  //appended by cxg, 2002.09.10
        case S_CALL_UNAVAILABLE: //appended by cxg, 2002.09.02
            break;     //appended by cxg, 2002.09.02

        default:
            WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);

            break;
        }

        TupToNextStep(p, S_CALL_UNAVAILABLE);

        return TRUE;

        //+++END+++ appened by xxb,for 七号信令服务器与客户端连接非正常断开,客户端状态错误, 2003.06.24

    case E_MTP3_Unavailable:

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        pCall->dwUnavailableFlag |= UNAVAILABLE_Mtp3Unusuable; // appended by cxg for V3.31,南京

        switch (pCall->wCallStep)
        {
        case S_TUP_WaitDialAnswer:
        case S_TUP_WaitSetCallerID://added by liuby 04.7.25 for 等待设置主叫号码
        case S_CALL_WAIT_REMOTE_PICKUP:
        case S_CALL_TALKING:
        case S_CALL_PENDING:

            switch (pCall->wCallStep)
            {
            case S_TUP_WaitDialAnswer:
            case S_TUP_WaitSetCallerID://added by liuby 04.7.25 for 等待设置主叫号码
            case S_CALL_WAIT_REMOTE_PICKUP:
                SetTupAutoDialResult(p, DIAL_FAILURE);
                pCall->wAutoDialFailReason = ATDL_Mtp3Unusable;
                break;
            }

            pCall->nPendingReason = PEND_SsxUnusable;     // 通话时MTP3不可用

            TupToNextStep(p, S_CALL_PENDING);

            if (p->pCh) CallPendingProc(p->pCh);

            return TRUE;

        case S_CALL_STANDBY:
            RmvFromIdleCicQueue(p);

            break;

        case S_CALL_LocalBlock:  //appended by cxg, 2002.09.10
        case S_CALL_UNAVAILABLE: //appended by cxg, 2002.09.02
            break;     //appended by cxg, 2002.09.02

        default:
            WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);

            break;
        }

        TupToNextStep(p, S_CALL_UNAVAILABLE);

        return TRUE;


        //收到电路群/电路复原消息：启动复原程序

    case E_PCM_ClrLclBlckFlg:

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        TupClearLocalBlockFlag(pCall);  //取消由对端产生的闭塞（4.4.1.15.1.e）

        switch (pCall->wCallStep)
        {
        case S_CALL_LocalBlock:
        case S_CALL_RemoteBlock:
            TupToNextStep(p, TupSetChToIdle(p, pCall));
            return TRUE;
        }

        return TRUE;

    case E_PCM_RcvGRA:
    case E_PCM_Rcv2GRS:
    case C_TUP_RSC:

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        // added by ouyang for 贵州朗玛,2003.6.25
        if (p->dwBlockRemoteCicStatus == BLOCKREMOTE_Blocked    ||
                p->dwBlockRemoteCicStatus == BLOCKREMOTE_WaitBlockAck)
        {
            SendCCM_XXX(p, p->wCic, C_TUP_BLO);
            p->dwBlockRemoteCicStatus = BLOCKREMOTE_WaitBlockAck;

            if (NO_EVENT != nEventWorkMode)
            {
                EventFilter(E_CHG_RemoteChBlock, p->pCh->nAppCh, p->dwBlockRemoteCicStatus);
            }
        }

        //++End++added by ouyang for 贵州朗玛,2003.6.25

        if (wEvent != E_PCM_RcvGRA) TupClearLocalBlockFlag(pCall); //取消由对端产生的闭塞（4.4.1.15.1.e）

        switch (pCall->wCallStep)
        {
        case S_TUP_WaitPcmReset:

            if (wEvent == C_TUP_RSC)
            {
                SendCCM_XXX(p, p->wCic, C_TUP_RLG);

                //+++begin+++ added by xxb, for TUP支持单电路复原,2005.05.27
                PTUP_PCM pTupPM = &TupCfg.pTupPcm[TupCfg.wLocalPcmNoToPcmIdx[p->ucLocalPcmNo]];
                pTupPM->dwCicStatus &= ~(1 << (p->wCic % 32));

                if (0 == (pTupPM->dwCicStatus & PcmInfo[p->ucLocalPcmNo].dwSTUsed))
                {
                    for (int i = 0; i < 16; i++)
                    {
                        pTupPM->bRetryGRS1[i] = FALSE;
                        pTupPM->dwRetryGRS1Timer[i] = 0L;
                    }

                    pTupPM->wState = S_PCM_USABLE;

                    PCIC_INFO pCic;
                    int t;

                    for (t = 1; t < 32; t++)
                    {
                        if (PcmInfo[p->ucLocalPcmNo].nSs7SignalingTS & (1<<t)) continue;

                        if (TupCfg.wCicToCicIdx[p->ucLocalPcmNo][t] == INVALID_CIC_INDEX) continue;

                        pCic = TupCfg.pCicInfo + TupCfg.wCicToCicIdx[p->ucLocalPcmNo][t];

                        SendCSM_XXX(pCic, pCic->wCic, C_TUP_RSC);

                        pCic->bRSCTimer = TRUE;//added by ouyang for TUP不能进入空闲,2004.6.12

                        pCic++;
                    }
                }

                //+++end+++ added by xxb, for TUP支持单电路复原,2005.05.27

                return TRUE;
            }

            TupToNextStep(p, TupSetChToIdle(p, pCall));

            p->bRSCTimer = FALSE; //added by ouyang for TUP不能进入空闲,2004.6.12
            return TRUE;

        case S_TUP_WaitRLG:
            TupToNextStep(p, TupSetChToIdle(p, pCall));
            p->bRSCTimer = FALSE; //added by ouyang for TUP不能进入空闲,2004.6.12
            return TRUE;

        case S_CALL_STANDBY:    // 电路复原程序：4.4.1.15.1.c
        case S_CALL_PICKUPED:
        case S_CALL_LOCKED:
        case S_CALL_LocalBlock:
        case S_CALL_RemoteBlock:

            if (wEvent == C_TUP_RSC) SendCCM_XXX(p, p->wCic, C_TUP_RLG);

            //added by ouyang for 搜索空闲通道BUG,2004.5.25
            if (pCall->wCallStep == S_CALL_STANDBY) RmvFromIdleCicQueue(p); // 通道离开空闲状态，将其从空闲电路队列中抹去

            TupToNextStep(p, TupSetChToIdle(p, pCall));

            return TRUE;

        case S_TUP_WaitDialAnswer:   // 电路复原程序：4.4.1.15.1.b/f
        case S_TUP_WaitSetCallerID://added by liuby 04.7.25 for 等待设置主叫号码
        case S_CALL_WAIT_REMOTE_PICKUP:
            SetTupAutoDialResult(p, DIAL_FAILURE);

            pCall->wAutoDialFailReason = ATDL_CircuitReset;

            pCall->nPendingReason = PEND_CircuitReset;

            TupToNextStep(p, S_CALL_PENDING);

            if (p->pCh) CallPendingProc(p->pCh);

            SendCSM_XXX(p, p->wCic, C_TUP_CLF); //回送拆线信号

            return TRUE;

        case S_CALL_TALKING: // 电路复原程序：4.4.1.15.1.a
            if (pCall->btCallDir == C_AUTOCALL_IN)
            {
                p->btRemoteHangupType = C_TUP_CLF;
                pCall->nPendingReason = PEND_RemoteHangupOnTalking;
                TupToNextStep(p, S_CALL_PENDING);

                if (p->pCh) CallPendingProc(p->pCh);
            }
            else    // 电路复原程序：4.4.1.15.1.b
            {
                pCall->nPendingReason = PEND_CalleeHangupOnTalking;
                TupToNextStep(p, S_CALL_PENDING);

                if (p->pCh) CallPendingProc(p->pCh);

                if (wEvent == C_TUP_RSC) SendCSM_XXX(p, p->wCic, C_TUP_CLF); //????????????
            }

            return TRUE;

        case S_CALL_PENDING:
			ClearTupAutoCallResult(p);

			TupClearLocalBlockFlag(pCall);   // 电路复原程序：4.4.1.15.1.e

			TupToNextStep(p, TupSetChToIdle(p, pCall));

			SendCCM_XXX(p, p->wCic, C_TUP_RLG);

            return TRUE;

        case S_CALL_RINGING: // 电路复原程序：4.4.1.15.1.a
        case S_TUP_WaitSAM:
        case S_TUP_WaitPrefix:
        case S_TUP_WaitGSM:
        case S_TUP_WaitCLF:
            ClearTupAutoCallResult(p);

            TupClearLocalBlockFlag(pCall);   // 电路复原程序：4.4.1.15.1.e

            TupToNextStep(p, TupSetChToIdle(p, pCall));

            SendCCM_XXX(p, p->wCic, C_TUP_RLG);

            return TRUE;
        }

        WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);

        break;


        // 消息处理：闭塞本地PCM/电路
    case E_PCM_RcvMGB:
    case C_TUP_BLO:    // Blocking signal on single circuit
    case E_APP_BlockLocalCic:      // this event is generated by SsmBlockCh()

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        TupSetBlockFlag(wEvent, pCall);

        if (wEvent == C_TUP_BLO) SendCCM_XXX(p, p->wCic, C_TUP_BLA); // 发送闭塞证实信号

        switch (pCall->wCallStep)
        {
        case S_CALL_STANDBY:
        case S_CALL_LOCKED:
        case S_CALL_PICKUPED:

            if (pCall->wCallStep == S_CALL_STANDBY) RmvFromIdleCicQueue(p); // 通道离开空闲状态，将其从空闲电路队列中抹去

            TupToNextStep(p, TupSetChToIdle(p, pCall));

            break;

        case S_TUP_WaitDialAnswer:   // 闭塞程序：4.4.5.1
        case S_TUP_WaitSetCallerID://added by liuby 04.7.25 for 等待设置主叫号码
            SetTupAutoDialResult(p, DIAL_FAILURE);

            pCall->wAutoDialFailReason = ATDL_BlockedByRemote;

            pCall->nPendingReason = PEND_AutoDialFailed;  // 呼出状态转移到“挂起”

            TupToNextStep(p, S_CALL_PENDING);

            if (p->pCh) CallPendingProc(p->pCh);

            break;
        }

        return TRUE;

    case E_PCM_RcvSGB:
    case E_PCM_RcvHGB:

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        TupSetBlockFlag(wEvent, pCall);

        if (wEvent == C_TUP_BLO) SendCCM_XXX(p, p->wCic, C_TUP_BLA); // 发送闭塞证实信号

        switch (pCall->wCallStep)
        {
        case S_CALL_STANDBY:
        case S_CALL_LOCKED:
        case S_CALL_PICKUPED:

            if (pCall->wCallStep == S_CALL_STANDBY) RmvFromIdleCicQueue(p); // 通道离开空闲状态，将其从空闲电路队列中抹去

            TupToNextStep(p, TupSetChToIdle(p, pCall));

            break;

        case S_TUP_WaitDialAnswer:   // 闭塞程序：4.4.5.1
        case S_TUP_WaitSetCallerID://added by liuby 04.7.25 for 等待设置主叫号码
            SetTupAutoDialResult(p, DIAL_FAILURE);

            pCall->wAutoDialFailReason = ATDL_BlockedByRemote;

            pCall->nPendingReason = PEND_AutoDialFailed;  // 呼出状态转移到“挂起”

            TupToNextStep(p, S_CALL_PENDING);

            if (p->pCh) CallPendingProc(p->pCh);

            break;

        case S_CALL_TALKING:
            if (pCall->btCallDir == C_AUTOCALL_IN) break;

        case S_CALL_WAIT_REMOTE_PICKUP:
            if (wEvent == E_PCM_RcvSGB)  p->btRemoteHangupType = C_TUP_SGB;
            else if (wEvent == E_PCM_RcvHGB) p->btRemoteHangupType = C_TUP_HGB;

            pCall->nPendingReason = PEND_RcvHGBOrSGB;

            TupToNextStep(p, S_CALL_PENDING);

            if (p->pCh) CallPendingProc(p->pCh);

            break;
        }

        return TRUE;

        // 消息处理：解除电路闭塞

    case E_PCM_RcvMGU:
    case E_PCM_RcvHGU:
    case E_PCM_RcvSGU:
    case C_TUP_UBL:     // UnBLocking signal on single circuit
    case E_APP_UnblockLocalCic:  // this event is generated by SsmUnBlockCh()

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        TupSetBlockFlag(wEvent, pCall);

        switch (pCall->wCallStep) //判定状态转移
        {
        case S_CALL_RemoteBlock:
        case S_CALL_LocalBlock:
            TupToNextStep(p, TupSetChToIdle(p, pCall));
            break;

        default:
            WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);
            break;
        }

        if (wEvent == C_TUP_UBL) SendCCM_XXX(p, p->wCic, C_TUP_UBA); // 发送解除闭塞证实信号

        return TRUE;


        // 闭塞/解除闭塞对端电路消息处理

    case E_APP_BlockRemoteCic:
        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        SendCCM_XXX(p, p->wCic, C_TUP_BLO);

        p->dwBlockRemoteCicStatus = BLOCKREMOTE_WaitBlockAck;

        if (NO_EVENT != nEventWorkMode)
        {
            EventFilter(E_CHG_RemoteChBlock, p->pCh->nAppCh, p->dwBlockRemoteCicStatus);
        }

        pCall->dwTimeCnt = 0;

        return TRUE;

    case C_TUP_BLA:    // Blocking signal

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        if (p->dwBlockRemoteCicStatus == BLOCKREMOTE_WaitBlockAck)
        {
            p->dwBlockRemoteCicStatus = BLOCKREMOTE_Blocked;

            if (NO_EVENT != nEventWorkMode)
            {
                EventFilter(E_CHG_RemoteChBlock, p->pCh->nAppCh, p->dwBlockRemoteCicStatus);
            }

            return TRUE;
        }

        WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);

        break;

    case E_APP_UnblockRemoteCic:

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        SendCCM_XXX(p, p->wCic, C_TUP_UBL);

        p->dwBlockRemoteCicStatus = BLOCKREMOTE_WaitUnblockAck;

        if (NO_EVENT != nEventWorkMode)
        {
            EventFilter(E_CHG_RemoteChBlock, p->pCh->nAppCh, p->dwBlockRemoteCicStatus);
        }

        pCall->dwTimeCnt = 0;

        return TRUE;

    case C_TUP_UBA:    // UnBLocking signal

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        if (p->dwBlockRemoteCicStatus == BLOCKREMOTE_WaitUnblockAck)
        {
            p->dwBlockRemoteCicStatus = BLOCKREMOTE_Unblocked;

            if (NO_EVENT != nEventWorkMode)
            {
                EventFilter(E_CHG_RemoteChBlock, p->pCh->nAppCh, p->dwBlockRemoteCicStatus);
            }

            return TRUE;
        }

        WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);

        break;


        //------------------ handles event coming from application ----------------------

    case E_APP_LocalPickup:   // this event is generated by SsmPickup()

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        switch (pCall->wCallStep)
        {
        case S_CALL_RINGING:
            //+++begin+++ modified by xxb, for 051123-new-郑州易得华-摘机函数能设置发计费或免费的ACM,2005.11.29

            if (wMsuLen == sizeof(int))
            {
                nANX = *((int *)pvData);

                switch (nANX)
                {
                case 0:
                    SendCSM_XXX(p, p->wCic, C_TUP_ANU);
                    break;
                case 1:
                    SendCSM_XXX(p, p->wCic, C_TUP_ANC);
                    break;
                case 2:
                    SendCSM_XXX(p, p->wCic, C_TUP_ANN);
                    break;
                default:

                    switch (p->ucACM&0x03)
                    {
                    case 0:
                    case 3: SendCSM_XXX(p, p->wCic, C_TUP_ANU);break;
                    case 1: SendCSM_XXX(p, p->wCic, C_TUP_ANC);break;
                    case 2: SendCSM_XXX(p, p->wCic, C_TUP_ANN); break;
                    }
                }
            }
            else
            {
                switch (p->ucACM&0x03)
                {
                case 0:
                case 3: SendCSM_XXX(p, p->wCic, C_TUP_ANU);break;
                case 1: SendCSM_XXX(p, p->wCic, C_TUP_ANC);break;
                case 2: SendCSM_XXX(p, p->wCic, C_TUP_ANN); break;
                }
            }//+++end+++ modified by xxb, for 051123-new-郑州易得华-摘机函数能设置发计费或免费的ACM,2005.11.29

            if (p->pCh)
            {
                if (!p->pCh->ucAlwaysRxDtmf) EnableRxDtmf(p->pCh, TRUE);

                if (!p->pCh->ucAlwaysDetectBI) SetDetectBargeIn(p->pCh, TRUE);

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
            }

            pCall->btCallDir = C_AUTOCALL_IN;

            TupToNextStep(p, S_CALL_TALKING);
            p->bCalleeHoldFlag = FALSE; //added by xxb, for Tup被叫锁定,2005.07.19
            return TRUE;

        case S_CALL_LOCKED:
            pCall->btCallDir = C_AUTOCALL_OUT;
            TupToNextStep(p, S_CALL_PICKUPED);
            return TRUE;

        case S_CALL_STANDBY:
            RmvFromIdleCicQueue(p);
            pCall->btCallDir = C_AUTOCALL_OUT;
            TupToNextStep(p, S_CALL_PICKUPED);
            return TRUE;

        case S_CALL_RemoteBlock:
        case S_CALL_LocalBlock:
            wErrorCode = C_ERROR_OP_UNOPENED;
            wsprintf(szSsmErrMsg, "operation not open when blocked! pcm=%u,ts=%u", p->ucLocalPcmNo, p->ucTs);
            return FALSE;
        }

        WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);

        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not open! pcm=%u,ts=%u", p->ucLocalPcmNo, p->ucTs);
        return FALSE;

    case E_APP_LocalHangup:   // this event is generated by SsmHangup()

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        switch (pCall->wCallStep)
        {
        case S_CALL_LOCKED:
        case S_CALL_PICKUPED:
            ClearTupAutoCallResult(p);
            TupToNextStep(p, TupSetChToIdle(p, pCall));
            return TRUE;

        case S_TUP_WaitDialAnswer:    //送出IAM/IAI但未收到任何应答消息前，应用程序挂机
        case S_TUP_WaitSetCallerID://added by liuby 04.7.25 for 等待设置主叫号码
            SendCSM_XXX(p, p->wCic, C_TUP_CLF);
            SetTupAutoDialResult(p, DIAL_STANDBY);
            pCall->wAutoDialFailReason = ATDL_Cancel;
            TupToNextStep(p, S_TUP_WaitRLG);

            p->bRSCTimer = FALSE;//added by ouyang for TUP不能进入空闲,2004.6.12
            return TRUE;

        case S_CALL_WAIT_REMOTE_PICKUP:     //自动呼出：等待被叫用户摘机
            SendCSM_XXX(p, p->wCic, C_TUP_CLF);
            SetTupAutoDialResult(p, DIAL_STANDBY);
            pCall->wAutoDialFailReason = ATDL_Cancel;
            TupToNextStep(p, S_TUP_WaitRLG);

            p->bRSCTimer = FALSE;//added by ouyang for TUP不能进入空闲,2004.6.12
            return TRUE;

        case S_CALL_UNAVAILABLE:
        case S_TUP_WaitSAM:
        case S_TUP_WaitPrefix:
        case S_TUP_WaitGSM:
        case S_CALL_LocalBlock:
        case S_CALL_RemoteBlock:
            return TRUE;

        case S_CALL_RINGING:
            //+++start+++ added by cxq for Linux to window, 2006.01.18

            if (TupCfg.bHangupRingSendCBK) //add by wy for HangupRingSendCBK
                SendUBM_XXX(p, p->wCic, C_TUP_CBK);
            else
                SendUBM_XXX(p, p->wCic, C_TUP_CFL);  // appended by cqb for 031126 : 振铃时挂机BUG , 2003.11.27

            //+++ end +++ added by cxq for Linux to window, 2006.01.18

            p->bNeedSendCFL  = FALSE;

            TupToNextStep(p, S_TUP_WaitCLF);

            return TRUE;

        case S_CALL_TALKING:
            if (pCall->btCallDir == C_AUTOCALL_IN) // 呼入：被叫先挂机
            {
                SendCSM_XXX(p, p->wCic, C_TUP_CBK);
                p->bNeedSendCFL = FALSE;
                TupToNextStep(p, S_TUP_WaitCLF);
            }
            else          // 自动呼出：主叫先挂机
            {
                SendCSM_XXX(p, p->wCic, C_TUP_CLF);
                TupToNextStep(p, S_TUP_WaitRLG);

                p->bRSCTimer = FALSE;//added by ouyang for TUP不能进入空闲,2004.6.12
            }

            return TRUE;

        case S_CALL_PENDING:

            switch (pCall->nPendingReason)  // 挂起
            {
            case PEND_RemoteHangupOnTalking:  // 自动呼入：通话时主叫先挂机

                if (p->btRemoteHangupType == C_TUP_CLF)
                {
                    SendCCM_XXX(p, p->wCic, C_TUP_RLG);
                    ClearTupAutoCallResult(p);
                    TupToNextStep(p, TupSetChToIdle(p, pCall));
                }
                else
                {
                    SendCSM_XXX(p, p->wCic, C_TUP_CBK);
                    p->bNeedSendCFL = FALSE;
                    TupToNextStep(p, S_TUP_WaitCLF);
                }

                return TRUE;

            case PEND_CalleeHangupOnTalking: // 自动呼出：通话建立后被叫先挂机
            case PEND_AutoDialFailed:    // 自动呼出：失败
            case PEND_CalleeHangupOnWaitRemotePickUp: // 自动呼出：等待被叫摘机时被叫先挂机 added by cqb for SHCTI030902
                ClearTupAutoCallResult(p);
				if (!p->bT4OutToPending)//added by xiaxinjun for DS-11121 2012.07.06
				{					
					SendCSM_XXX(p, p->wCic, C_TUP_CLF);
					TupToNextStep(p, S_TUP_WaitRLG); 
				}
				else
				{
					TupToNextStep(p, TupSetChToIdle(p, pCall)); //added by xiaxinjun for DS-11121 2012.07.06
				}
                p->bRSCTimer = FALSE;//added by ouyang for TUP不能进入空闲,2004.6.12

                return TRUE;

            case PEND_SsxUnusable:
            case PEND_PcmSyncLos:
            case PEND_CircuitReset:
                ClearTupAutoCallResult(p);
                TupToNextStep(p, TupSetChToIdle(p, pCall));
                return TRUE;

            case PEND_RcvHGBOrSGB:
                ClearTupAutoCallResult(p);
                SendCSM_XXX(p, p->wCic, C_TUP_CLF);
                TupToNextStep(p, TupSetChToIdle(p, pCall));
                return TRUE;

            case PEND_RemoteHangupOnRinging:

                if (p->btRemoteHangupType == C_TUP_CLF)
                {
                    SendCCM_XXX(p, p->wCic, C_TUP_RLG);
                    ClearTupAutoCallResult(p);
                    TupToNextStep(p, TupSetChToIdle(p, pCall));
                }
				return TRUE;
				
			case PEND_WaitBckStpMsg:
				SendCCM_XXX(p, p->wCic, C_TUP_CFL);
                ClearTupAutoCallResult(p);
                TupToNextStep(p, TupSetChToIdle(p, pCall));

                return TRUE;
            }

            break;
        }

        WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);

        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not open! pcm=%u,ts=%u", p->ucLocalPcmNo, p->ucTs);
		debug_print(LOG_ERR,szSsmErrMsg);
        return FALSE;

    case E_APP_SetBckStpMsg:      // this event is generated by SsmSetBckSetupMsg()

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        switch (pCall->wCallStep)
        {
        case S_CALL_PENDING:

            if (pCall->nPendingReason == PEND_WaitBckStpMsg)
            {
                pU = (PUCHAR)pvData;

                switch (pU[0])    // pvData[0] is H1H0
                {
                case C_TUP_ACM:       // 被叫地址全
                    SendSBM_ACM(p, p->wCic, pU[1]);
                    TupToNextStep(p, S_CALL_RINGING);
                    return TRUE;

                case C_TUP_SEC:  // Switching-equipment-congestion signal
                case C_TUP_CGC:  // Circuit-group-congestion signal
                case C_TUP_ADI:  // Address incomplete signal
                case C_TUP_CFL:  // Call-failure  signal
                case C_TUP_SSB:  // Srbscriber-busy signal(electical)
                case C_TUP_UNN:  // 空号
                case C_TUP_LOS:  // Line-out-of-service signal
                case C_TUP_SST:  // Send-special-information tone signal
                case C_TUP_ACB:  // Access barred signal
                case C_TUP_DPN:  // Digital path notwork management message group
                    SendUBM_XXX(p, p->wCic, pU[0]);
                    p->bNeedSendCFL = TRUE; // 4.4.6.4.2.b)
                    TupToNextStep(p, S_TUP_WaitCLF);
                    return TRUE;

                case C_TUP_SLB:  // Subscriber Local busy signal   // 被叫用户市忙
                case C_TUP_STB:  // Subscriber toll busy signal   // 被叫用户长忙
                    SendNUB_XXX(p, p->wCic, pU[0]);
                    p->bNeedSendCFL = TRUE; // 4.4.6.4.2.b)
                    TupToNextStep(p, S_TUP_WaitCLF);
                    return TRUE;

                case C_TUP_EUM:  // Extended unsuccessful backward setup information message
                    SendUBM_EUM(p->wCic, (PUCHAR)pvData);
                    p->bNeedSendCFL = TRUE; // 4.4.6.4.2.b)
                    TupToNextStep(p, S_TUP_WaitCLF);
                    return TRUE;

                case C_TUP_GRQ:  // added by ouyang for 深圳赛宁,2004.6.7
                    SendBSM_GRQ(p, p->wCic, p->ucGRQ | 0x03);
                    TupToNextStep(p, S_TUP_WaitGSM);
                    return TRUE;
                }
            }

            break;
        }

        WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);

        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not open! pcm=%u,ts=%u", p->ucLocalPcmNo, p->ucTs);
		debug_print(LOG_ERR,szSsmErrMsg);
        break;

    case E_APP_SearchIdleCh:      // this event is generated by SsmAutoDial()

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        switch (pCall->wCallStep)
        {
        case S_CALL_STANDBY:
            TupToNextStep(p, S_CALL_LOCKED);
            return TRUE;
        }

        WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);

        return FALSE;

    case E_APP_AutoDial:      // this event is generated by SsmAutoDial()

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        switch (pCall->wCallStep)
        {
        case S_CALL_STANDBY:
        case S_CALL_PICKUPED:
        case S_CALL_LOCKED:

            if (!SendFAM_IAM(p, (PCHAR)pvData, wMsuLen)) return FALSE;

            if (pCall->wCallStep == S_CALL_STANDBY) RmvFromIdleCicQueue(p);

            SetTupAutoDialResult(p, DIAL_DIALING);

            TupToNextStep(p, S_TUP_WaitDialAnswer);

            return TRUE;
        }

        WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);

        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not open! pcm=%u,ts=%u", p->ucLocalPcmNo, p->ucTs);
		debug_print(LOG_ERR,szSsmErrMsg);
        break;

    case E_APP_AppendPhoNum:      // this event is generated by SsmAppendPhoNum()

        if (TupCfg.bDVTupCallProc) DVTupCallProc(p, wEvent);

        switch (pCall->wCallStep)
        {
        case S_TUP_WaitDialAnswer:
        case S_TUP_WaitSetCallerID://added by liuby 04.7.25 for 等待设置主叫号码

            if (!SendFAM_SAM(p, (PCHAR)pvData, wMsuLen)) return FALSE;

            pCall->dwTimeCnt = 0;

            return TRUE;

        case S_CALL_WAIT_REMOTE_PICKUP:   //地址收齐，忽略追加的被叫号码
            return TRUE;
        }

        WriteTupErrorLog(p->ucLocalPcmNo, p->ucTs, pCall->wCallStep, wEvent);

        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "operation not open! pcm=%u,ts=%u", p->ucLocalPcmNo, p->ucTs);
		debug_print(LOG_ERR,szSsmErrMsg);
        break;

    case E_TUP_SetTxCallerID: // added by liuby 04.7.27 for 等待设置主叫号码

        switch (pCall->wCallStep)
        {
        case S_TUP_WaitSetCallerID:

            if (!SendFSM_GSM(p, p->ucGRQ_RTP))
                break;

            TupToNextStep(p, S_TUP_WaitDialAnswer);

            return TRUE;
        }

        break;

    default:
#ifdef _DEBUG
        wsprintf(szDVStr, "<TUP@OnCicEvnt> ERROR: rcv unexpected event=\"%s\" on ch_%d when \"%s\"",
                 TranslateEvent(wEvent, szDVStr0),
                 p->pCh->nAppCh,
                 TranslateCicState(pCall->wCallStep, szDVStr1));
//        OutputDebugString(szDVStr);
		debug_print(LOG_ERR,szSsmErrMsg);
#endif
        break;
    }

    return FALSE;
}


void TupCallProcInit(PCIC_INFO pCic, BOOL bFirstTime)
{
    PCALL_OP pCall = &pCic->CallOp;

    if (pCic->pCh)
    {
        EnableRxDtmf(pCic->pCh, pCic->pCh->ucAlwaysRxDtmf);
        ClearRxDtmfBuf(pCic->pCh);
    }

    if (bFirstTime)
    {
        TupSetTxCallerId(pCic, TupCfg.szCalloutCallerIdPcm[pCic->ucLocalPcmNo]);//modify by yy for DS-577 

        pCall->dwUnavailableFlag = UNAVAILABLE_PcmSyncLos |  // appended by cxg for V3.31,南京
                                   UNAVAILABLE_Mtp3Unusuable;
    }

    pCall->bAutoSendKB = TupCfg.bAutoSendACM; //add by wangjiang for cPCI 2003.4.23

    pCall->bAutoSendGSM = TupCfg.bAutoSendGSM;//added by liuby for 等待设置主叫号码 04.7.27
    pCall->ucOriginalCalleeAddrInd = TupCfg.ucOriginalCalleeAddrInd;//added by liuby for 原被叫地址 04.8.2
    pCall->dwLocalBlockFlag = 0L;    //add by wangjiang for cPCI 2003.4.23
    TupToNextStep(pCic, S_CALL_UNAVAILABLE);
}

void ClearTupAutoCallResult(PCIC_INFO pCic)
{
    if (pCic->pCh)
    {
        if (pCic->pCh->bEnOpTA)
        {
            ClearToneAnalyzeResult(pCic->pCh);
            CloseToneAnalyze(pCic->pCh, NULL);
        }

        CancelWaitDtmf(pCic->pCh);

        TxDtmfHandler(pCic->pCh, E_APP_STOPTXDTMF);
        ClearRxDtmfBuf(pCic->pCh);

        if (!pCic->pCh->ucAlwaysRxDtmf) EnableRxDtmf(pCic->pCh, FALSE);

        if (!pCic->pCh->ucAlwaysDetectBI) SetDetectBargeIn(pCic->pCh, FALSE);
    }

    if (Cfg.bAutoClearCallerIdBufOnHangup)
    {
        pCic->CallOp.nRxPhoNumPos = 0;
        pCic->CallOp.nRx1stPhoNumPos = 0;// added by xxb,2002.5.17
        pCic->CallOp.nRxCallerIdLen = 0;
        pCic->CallOp.nRxCallerIdLenEx = 0;
    }
}


int TupSetAutoCallDirection(PCIC_INFO pCic, BOOL bEnAutoCall, int nDirection)
{
    return 0;
}



//PARAMETERS:
// pnDirection: 返回通道中继方向。
//  =0：入中继；
//  =1：出中继;
//  =2：入中继/出中继双向
//RETURN:
// -1： 调用失败
// 0:  禁止自动接续。
// 1：  允许自动接续
//int TupGetAutoCallDirection(PCH_INFO pCh, int* pnDirection)
int TupGetAutoCallDirection(PCIC_INFO pCic, int* pnDirection)
{
    //++ add by Jk Shi for SpyMode 2003.10.9, CH State is identify(SSxSpy)
    int nBId;

    if (pCic->pCh)
    {
        nBId = pCic->pCh->nBId;

        if (Board[nBId].bRunAsSpy)
        {
            *pnDirection = 3;
            return 0;
        }
    }

    //++ add by Jk Shi for SpyMode 2003.10.9, end

    if (!bOpenTupApi) return 0;

    *pnDirection = 2;

    return 1;
}




BOOL TupTxDtmf(PCH_INFO pCh, LPCSTR pszDtmf, int nLen)
{
    PCALL_OP p = &pCh->CallOp;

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

    return TRUE;
}


BOOL TupPickup(PCIC_INFO pCic)
{
    EnterCriticalSection(&csSs7APILock);
    BOOL bResult = OnCicEvnt(E_APP_LocalPickup, pCic, NULL, 0);
    LeaveCriticalSection(&csSs7APILock);

    return bResult;
}

//+++begin+++ added by xxb, for 051123-new-郑州易得华-摘机函数能设置发计费或免费的ACM,2005.11.29
BOOL TupPickupANX(PCIC_INFO pCic, int nANX)
{
    EnterCriticalSection(&csSs7APILock);
    BOOL bResult = OnCicEvnt(E_APP_LocalPickup, pCic, (void *) & nANX, sizeof(int));
    LeaveCriticalSection(&csSs7APILock);

    return bResult;
}

//+++end+++ added by xxb, for 051123-new-郑州易得华-摘机函数能设置发计费或免费的ACM,2005.11.29

BOOL TupHangup(PCIC_INFO pCic)
{
    EnterCriticalSection(&csSs7APILock);
    BOOL bResult = OnCicEvnt(E_APP_LocalHangup, pCic, NULL, 0);
    LeaveCriticalSection(&csSs7APILock);

	pCic->wIAMLength = 0;     
    memset(pCic->ucIAMContent, 0, 281);

    return bResult;
}

// 首先从主控电路FIFO缓冲区中寻找，其次从非主控电路LIFO缓冲区中寻找
//int TupSearchIdleCalloutCh()         // masked by cqb for 031024 : 指定信令链路组搜索空闲通道 , 2003.10.30
int TupSearchIdleCalloutCh(DWORD dwSearchMode , int nLinkSet) // appended by cqb for 031024 : 指定信令链路组搜索空闲通道 , 2003.10.30
{
    EnterCriticalSection(&csSs7APILock);

    int cic; //modified ch->cic by xxb, for 051123-bug-四川超逸科技-ssmsearchidleCallOutCh会非法出错,2005.11.29
    //if((ch=PopFIFO()) == -1) ch = PopLIFO();            // masked by cqb for 031024 : 指定信令链路组搜索空闲通道 , 2003.10.30

    if ((cic = PopFIFO(dwSearchMode , nLinkSet)) == -1) cic = PopLIFO(dwSearchMode , nLinkSet);  // appended by cqb for 031024 : 指定信令链路组搜索空闲通道 , 2003.10.30

    if (cic != -1)
    {
        //+++begin+++ masked by xxb, for 051123-bug-四川超逸科技-ssmsearchidleCallOutCh会非法出错,2005.11.29
        // PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
        // OnCicEvnt(E_APP_SearchIdleCh, TupCfg.pCicInfo + pCh->wCicIndex, NULL, 0);
        //+++end+++ masked by xxb, for 051123-bug-四川超逸科技-ssmsearchidleCallOutCh会非法出错,2005.11.29

        //added by xxb, for 051123-bug-四川超逸科技-ssmsearchidleCallOutCh会非法出错,2005.11.29
        OnCicEvnt(E_APP_SearchIdleCh, TupCfg.pCicInfo + cic, NULL, 0);
    }

    LeaveCriticalSection(&csSs7APILock);

    return cic;
}


int TupAutoDial(PCIC_INFO pCic, LPCSTR szPhoNum)
{
    int  i, k = 0;
    char szPhoBuf[70];
    WORD wLen = strlen(szPhoNum);

    for (i = 0; i < wLen; i++)
    {
        //if (isdigit(szPhoNum[i])) //masked by xxb,for TUP地址信号增加备用信号,2005.06.27
        if (CharToTupPhoNum(szPhoNum[i]) != 0xff) //added by xxb,for TUP地址信号增加备用信号,2005.06.27
        {
            szPhoBuf[k++] = szPhoNum[i];
        }
    }

    szPhoBuf[k] = '\0';

    //maximum 15 char can be transfered in each MSU

    if (k > 30)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "phone-number-length must <= 30");
        return -1;
    }

    BOOL bResult;

    if (k < 16)
    {
        EnterCriticalSection(&csSs7APILock);
        bResult = OnCicEvnt(E_APP_AutoDial, pCic, szPhoBuf, k);
        LeaveCriticalSection(&csSs7APILock);
    }
    else
    {
        char pszAppendPhoNum[30];
        memcpy(pszAppendPhoNum, szPhoBuf + 15, k - 15);

        szPhoBuf[15] = '\0';
        EnterCriticalSection(&csSs7APILock);
        bResult = OnCicEvnt(E_APP_AutoDial, pCic, szPhoBuf, 15);

        if (bResult)
            OnCicEvnt(E_APP_AppendPhoNum, pCic, pszAppendPhoNum, k - 15);

        LeaveCriticalSection(&csSs7APILock);
    }

    return bResult ? 0 : -1;
}

//++Start++added by ouyang for 提供主叫限制,2004.03.16
int TupAutoDialEx(PCIC_INFO pCic, LPCSTR szPhoNum, WORD wParam)
{
    int  i, k = 0;
    char szPhoBuf[70];

    char    szAppendPhoBuf[70];//added by ouyang for tianci,2003.7.23
    WORD wLen = strlen(szPhoNum);

    for (i = 0; i < wLen; i++)
    {
        if (CharToTupPhoNum(szPhoNum[i]) != 0xff) szPhoBuf[k++] = szPhoNum[i];
    }

    szPhoBuf[k] = '\0';

    if (k > 30)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "phone-number-length must <= 30");
        return -1;
    }

    pCic->ucCallerAddrInd = (UCHAR)(wParam & 0x0f);

    if (k > 15)
    {
        for (i = 15; i < k; i++)
        {
            szAppendPhoBuf[i-15] = szPhoBuf[i];
        }

        szPhoBuf[15] = '\0';

        szAppendPhoBuf[k] = '\0';

        EnterCriticalSection(&csSs7APILock);
        BOOL bResult = OnCicEvnt(E_APP_AutoDial, pCic, szPhoBuf, 15);
        OnCicEvnt(E_APP_AppendPhoNum, pCic, szAppendPhoBuf, k - 15);
        LeaveCriticalSection(&csSs7APILock);
        return bResult ? 0 : -1;    //appended by cxg,2002.09.10
    }
    else
    {
        EnterCriticalSection(&csSs7APILock);
        BOOL bResult = OnCicEvnt(E_APP_AutoDial, pCic, szPhoBuf, k);
        LeaveCriticalSection(&csSs7APILock);
        return bResult ? 0 : -1;    //appended by cxg,2002.09.10
    }

}

//++End++added by ouyang for 提供主叫限制,2004.03.16

BOOL TupAppendPhoNum(PCIC_INFO pCic, LPCSTR szPhoNum)
{
    int  i, k = 0;
    WORD wLen = strlen(szPhoNum);
    char szPhoBuf[70];

    for (i = 0; i < wLen; i++)
    {
        //added by xxb,for TUP地址信号增加备用信号,2005.06.27
        if (CharToTupPhoNum(szPhoNum[i]) != 0xff) szPhoBuf[k++] = szPhoNum[i];
    }

    szPhoBuf[k] = '\0';

    if (k >= 16)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "phone-number-length must <= 16");
		debug_print(LOG_ERR,szSsmErrMsg);
        return FALSE;
    }

    EnterCriticalSection(&csSs7APILock);

    BOOL bResult = OnCicEvnt(E_APP_AppendPhoNum, pCic, szPhoBuf, k);
    LeaveCriticalSection(&csSs7APILock);

    if (!bResult)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
    }

    return bResult;
}


int TupSetTxCallerId(PCIC_INFO pCic, LPSTR pszTxCallerId)
{
    PCALL_OP pCall = &pCic->CallOp;
    UCHAR u;

	int nLen = strlen(pszTxCallerId);//added by yy for Q5314-36

    if (nLen >= TxTUPCallerIdBUFSIZE) //modified by yjl for SC-1565,2008.9.4
    {
		pszTxCallerId[TxTUPCallerIdBUFSIZE - 1] = 0;
		nLen = TxTUPCallerIdBUFSIZE - 1;
#if 0
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Error: length of caller-ID out of range! pcm=%u ts=%u", pCic->ucLocalPcmNo, pCic->ucTs);
        debug_print(LOG_ERR,szSsmErrMsg);
		return -1;
#endif
    }

    //pCall->nTxCallerIdLen = strlen(pszTxCallerId); //added by yjl for SC-1565,2008.9.4

    WORD k;

    for (k = 0; k < nLen; k++)
    {
        u = CharToTupPhoNum(pszTxCallerId[k]);

        if (u == 0xff)
        {
			pCall->nTxCallerIdLen = 0;
			EnterCriticalSection(&csSs7APILock);
			
			BOOL bResult = OnCicEvnt(E_TUP_SetTxCallerID, pCic, NULL, 0); //add by wangjiang 2002.7.31
			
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

    if (TupCfg.ucSendSTSignal && pCall->nTxCallerIdLen)
    {
        UCHAR u = 0x0f;
        WORD r = pCall->nTxCallerIdLen % 2, m = pCall->nTxCallerIdLen / 2;
        pCall->szTxCallerIdBuf[m] = (r == 0) ? u : (u << 4) | pCall->szTxCallerIdBuf[m];
        pCall->nTxCallerIdLen++;
    }

    //**Start**added by liuby for 等待设置主叫号码 04.7.25
    EnterCriticalSection(&csSs7APILock);

    BOOL bResult = OnCicEvnt(E_TUP_SetTxCallerID, pCic, NULL, k); //add by wangjiang 2002.7.31

    LeaveCriticalSection(&csSs7APILock);

    //**End**added by liuby for 等待设置主叫号码 04.7.25

    return pCall->nTxCallerIdLen;
}



//int TupGetTxCallerId(PCH_INFO pCh, LPSTR pszTxCallerId)
int TupGetTxCallerId(PCIC_INFO pCic, LPSTR pszTxCallerId)
{
    PCALL_OP pCall = &pCic->CallOp;

    for (WORD k = 0; k < pCall->nTxCallerIdLen; k++)
    {
        WORD m = k / 2;
        UCHAR u = pCall->szTxCallerIdBuf[m];

        pszTxCallerId[k] = (k % 2 == 0) ? u & 0x0f : (u & 0xf0) >> 4;
        pszTxCallerId[k] += 0x30;
    }

    if (pszTxCallerId[pCall->nTxCallerIdLen-1] == 0x3f)
    {
        pszTxCallerId[pCall->nTxCallerIdLen-1] = 0;
        return pCall->nTxCallerIdLen - 1;
    }
    else
        return pCall->nTxCallerIdLen;
}

int TupSetMaxWaitAutoDialAnswerTime(PCIC_INFO pCic, int nSeconds)
{
	pCic->nMaxWaitAutoDialAnswerTime = nSeconds * 1000 / Cfg.nSysIntTime;
	return 0;
}

//int TupSetKB(PCH_INFO pCh, BYTE btSigKB)
int TupSetKB(PCIC_INFO pCic, BYTE btSigKB)
{
    UCHAR ucH1H0[2];
    WORD wDataLen;
// PCIC_INFO pCic = TupCfg.pCicInfo+pCh->wCicIndex;

// if(pCh->wCicIndex == 0xffff)return FALSE;//added by ouyang for spy,2003.7.28

    switch (btSigKB)
    {
    case 1:   // MFC_BKWD_KB1: 被叫用户空闲/被叫用户空闲互不控制复原(计费);
    case 6:   // MFC_BKWD_KB6: 被叫用户空闲主叫控制复原
        ucH1H0[0] = C_TUP_ACM;

        if ((pCic->ucACM & 0x03) != 0x01) // Appended by xxb,2002.10.8++
        {
            pCic->ucACM = TupCfg.ucDefaultACM & 0xFC;
            pCic->ucACM |= 0x01;
        } // Appended by xxb,2002.10.8--

        ucH1H0[1] = pCic->ucACM;

        wDataLen = 2;

        break;

        // Appended by xxb,2002.9.26++
    case 7:   // MFC_BKWD_KB1: 被叫用户空闲/被叫用户空闲互不控制复原(免费);
        ucH1H0[0] = C_TUP_ACM;

        if ((pCic->ucACM & 0x03) != 0x02)
        {
            pCic->ucACM = TupCfg.ucDefaultACM & 0xFC;
            pCic->ucACM |= 0x02;
        }

        ucH1H0[1] = pCic->ucACM;

        wDataLen = 2;
        break;
        // Appended by xxb,2002.9.26--

    case 2:   // MFC_BKWD_KB2: 被叫用户市忙
        ucH1H0[0] = C_TUP_SLB;
        wDataLen = 1;
        break;

    case 3:   // MFC_BKWD_KB3: 被叫用户长忙
        ucH1H0[0] = C_TUP_STB;
        wDataLen = 1;
        break;

    case 4:   // MFC_BKWD_KB4: 被叫用户忙或机键拥塞
        ucH1H0[0] = C_TUP_SEC;
        wDataLen = 1;
        break;
    case 5:   // MFC_BKWD_KB5: 被叫用户为空号
        ucH1H0[0] = C_TUP_UNN;
        wDataLen = 1;
        break;

        //++Start++added by ouyang for 深圳赛宁,2004.6.7
    case 8:   // 请求主叫号码
        ucH1H0[0] = C_TUP_GRQ;
        wDataLen = 1;
        break;

    case 9:   // 交换机拥塞信号
        ucH1H0[0] = C_TUP_SEC;
        wDataLen = 1;
        break;
    case 10:   // 电路群拥塞信号
        ucH1H0[0] = C_TUP_CGC;
        wDataLen = 1;
        break;
    case 11:   //地址不权信号
        ucH1H0[0] = C_TUP_ADI;
        wDataLen = 1;
        break;
    case 12:   // 呼叫故障信号
        ucH1H0[0] = C_TUP_CFL;
        wDataLen = 1;
        break;
    case 13:   // 线路不工作信号
        ucH1H0[0] = C_TUP_LOS;
        wDataLen = 1;
        break;
    case 14:   // 发送专用信息信号
        ucH1H0[0] = C_TUP_SST;
        wDataLen = 1;
        break;
    case 15:   // 接入拒绝信号
        ucH1H0[0] = C_TUP_ACB;
        wDataLen = 1;
        break;
    case 16:   // 不提供数字通路信号
        ucH1H0[0] = C_TUP_DPN;
        wDataLen = 1;
        break;
    case 17:   // 忙
        ucH1H0[0] = C_TUP_SSB;
        wDataLen = 1;
        break;
        //++End++added by ouyang for 深圳赛宁,2004.6.7

    default:
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Error: KB=%d out of range! pcm=%u ts=%u", btSigKB, pCic->ucLocalPcmNo, pCic->ucTs);
        debug_print(LOG_ERR,szSsmErrMsg);
		return -1;
    }

    EnterCriticalSection(&csSs7APILock);

    BOOL bResult = OnCicEvnt(E_APP_SetBckStpMsg, pCic, ucH1H0, wDataLen);
    LeaveCriticalSection(&csSs7APILock);

    return bResult ? 0 : -1;
}


//int TupBlockLocalCircuit(PCH_INFO pCh)
int TupBlockLocalCircuit(PCIC_INFO pCic)
{
// if(pCh->wCicIndex == 0xffff)return FALSE;//added by ouyang for spy,2003.7.28

    EnterCriticalSection(&csSs7APILock);
    BOOL bResult = OnCicEvnt(E_APP_BlockLocalCic, pCic, NULL, 0);
    LeaveCriticalSection(&csSs7APILock);
    return bResult ? 0 : -1;
}

//int TupUnblockLocalCircuit(PCH_INFO pCh)
int TupUnblockLocalCircuit(PCIC_INFO pCic)
{
// if(pCh->wCicIndex == 0xffff)return FALSE;//added by ouyang for spy,2003.7.28

    EnterCriticalSection(&csSs7APILock);
    BOOL bResult = OnCicEvnt(E_APP_UnblockLocalCic, pCic, NULL, 0);
    LeaveCriticalSection(&csSs7APILock);
    return bResult ? 0 : -1;
}


//DWORD TupQueryLocalCircuitBlockState(PCH_INFO pCh)
DWORD TupQueryLocalCircuitBlockState(PCIC_INFO pCic)
{
    return pCic->CallOp.dwLocalBlockFlag;
}

int TupBlockLocalPCM(UCHAR ucLocalPcmNo)
{
    EnterCriticalSection(&csSs7APILock);
    BOOL bResult = HandlePcmEvent(E_APP_BlockLocalPCM, TupCfg.pTupPcm + TupCfg.wLocalPcmNoToPcmIdx[ucLocalPcmNo], NULL);
    LeaveCriticalSection(&csSs7APILock);
    return bResult ? 0 : -1;
}

int TupUnblockLocalPCM(UCHAR ucLocalPcmNo)
{
    EnterCriticalSection(&csSs7APILock);
    BOOL bResult = HandlePcmEvent(E_APP_UnblockLocalPCM, TupCfg.pTupPcm + TupCfg.wLocalPcmNoToPcmIdx[ucLocalPcmNo], NULL);
    LeaveCriticalSection(&csSs7APILock);
    return bResult ? 0 : -1;
}

DWORD TupQueryLocalPCMBlockState(UCHAR ucLocalPcmNo)
{
    return (TupCfg.pTupPcm + TupCfg.wLocalPcmNoToPcmIdx[ucLocalPcmNo])->dwLocalBlockReason;
}



//int TupBlockRemoteCic(PCH_INFO pCh)
int TupBlockRemoteCic(PCIC_INFO pCic)
{
// if(pCh->wCicIndex == 0xffff)return FALSE;//added by ouyang for spy,2003.7.28

    UCHAR ucLocalPcmNo = pCic->ucLocalPcmNo; // appended by cxg for multi-DPC,2002.04.02

    if (!ValidateMtp3Usable(ucLocalPcmNo)) return -1;     // appended by cxg for multi-DPC,2002.04.02

    EnterCriticalSection(&csSs7APILock);

    BOOL bResult = OnCicEvnt(E_APP_BlockRemoteCic, pCic, NULL, 0);

    LeaveCriticalSection(&csSs7APILock);

    return bResult ? 0 : -1;
}

//int TupGetRemoteChBlockStatus(PCH_INFO pCh)
int TupGetRemoteChBlockStatus(PCIC_INFO pCic)
{
// if(pCh->wCicIndex == 0xffff)return FALSE;//added by ouyang for spy,2003.7.28

    return pCic->dwBlockRemoteCicStatus;
}

//int TupUnblockRemoteCic(PCH_INFO pCh)
int TupUnblockRemoteCic(PCIC_INFO pCic)
{
// if(pCh->wCicIndex == 0xffff)return FALSE;//added by ouyang for spy,2003.7.28

    UCHAR ucLocalPcmNo = pCic->ucLocalPcmNo; // appended by cxg for multi-DPC,2002.04.02

    if (!ValidateMtp3Usable(ucLocalPcmNo)) return -1;     // appended by cxg for multi-DPC,2002.04.02

    EnterCriticalSection(&csSs7APILock);

    BOOL bResult = OnCicEvnt(E_APP_UnblockRemoteCic, pCic, NULL, 0);

    LeaveCriticalSection(&csSs7APILock);

    return bResult ? 0 : -1;
}


BOOL TupValidateBlockMode(DWORD dwBlockMode)
{
    if (dwBlockMode < 1 || dwBlockMode > 3)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Invalid Parameter! dwBlockMode must be 1..3!");
        debug_print(LOG_ERR,szSsmErrMsg);
		return FALSE;
    }

    return TRUE;
}

int TupBlockRemotePCM(UCHAR ucLocalPcmNo, DWORD dwBlockMode)
{
    if (!ValidateMtp3Usable(ucLocalPcmNo)) return -1;     // appended by cxg for multi-DPC,2002.04.02

    if (!TupValidateBlockMode(dwBlockMode)) return -1;

    EnterCriticalSection(&csSs7APILock);

    BOOL bResult;

    PTUP_PCM p = TupCfg.pTupPcm + TupCfg.wLocalPcmNoToPcmIdx[ucLocalPcmNo];

    switch (dwBlockMode)
    {
    case 1: bResult = HandlePcmEvent(E_APP_BlockRemoteWithMGB, p, NULL); break;
    case 2: bResult = HandlePcmEvent(E_APP_BlockRemoteWithHGB, p, NULL); break;
    case 3: bResult = HandlePcmEvent(E_APP_BlockRemoteWithSGB, p, NULL); break;
    }

    LeaveCriticalSection(&csSs7APILock);

    return bResult ? 0 : -1;
}

int TupGetRemotePCMBlockStatus(UCHAR ucLocalPcmNo, DWORD dwBlockMode)
{
    if (!TupValidateBlockMode(dwBlockMode)) return -1;

    PTUP_PCM p = TupCfg.pTupPcm + TupCfg.wLocalPcmNoToPcmIdx[ucLocalPcmNo];

    switch (dwBlockMode)
    {
    case 1: return p->dwBlockRemoteWithMGBStatus;
    case 2: return p->dwBlockRemoteWithHGBStatus;
    case 3: return p->dwBlockRemoteWithSGBStatus;
    }

    return 0;
}

void SetRemotePCMBlockStatus(PTUP_PCM p, WORD wBlockMode, WORD wRemotePCMBlockStatus)
{
    DWORD dw;

    switch (wBlockMode)
    {
    case 1: p->dwBlockRemoteWithMGBStatus = wRemotePCMBlockStatus;break;
    case 2: p->dwBlockRemoteWithHGBStatus = wRemotePCMBlockStatus;break;
    case 3: p->dwBlockRemoteWithSGBStatus = wRemotePCMBlockStatus;break;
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

int TupUnblockRemotePCM(UCHAR ucLocalPcmNo, DWORD dwUnblockMode)
{
    if (!ValidateMtp3Usable(ucLocalPcmNo)) return -1;     // appended by cxg for multi-DPC,2002.04.02

    if (!TupValidateBlockMode(dwUnblockMode)) return -1;

    EnterCriticalSection(&csSs7APILock);

    BOOL bResult;

    PTUP_PCM p = TupCfg.pTupPcm + TupCfg.wLocalPcmNoToPcmIdx[ucLocalPcmNo];

    switch (dwUnblockMode)
    {
    case 1: bResult = HandlePcmEvent(E_APP_UnblockRemoteWithMGU, p, NULL); break;
    case 2: bResult = HandlePcmEvent(E_APP_UnblockRemoteWithHGU, p, NULL); break;
    case 3: bResult = HandlePcmEvent(E_APP_UnblockRemoteWithSGU, p, NULL); break;
    }

    LeaveCriticalSection(&csSs7APILock);

    return bResult ? 0 : -1;
}


//Add by wangjiang for cPCI 2003.4.23---begin
void TupOnStartBoard(int nBId)
{
    PTUP_PCM pPcm;
	WORD		w, u;

	for(u=0; u<TupCfg.wMaxTupPcm; u++)
    {
        pPcm = TupCfg.pTupPcm + u;

        if (PcmInfo[pPcm->ucLocalPcmNo].nBId != nBId)
            continue;

        w = PcmInfo[pPcm->ucLocalPcmNo].wPcmLinkStatus & 0x0002;

        HandlePcmEvent(w ? E_TUPPCM_SyncLos : E_TUPPCM_Sync, pPcm, NULL);
    }

}


void TupOnStopBoard(int nBId)
{
	WORD		u;
    PTUP_PCM pPcm;

	for(u=0; u<TupCfg.wMaxTupPcm; u++)
    {
        pPcm = TupCfg.pTupPcm + u;

        if (PcmInfo[pPcm->ucLocalPcmNo].nBId != nBId)
            continue;

        TupBlockRemotePCM(pPcm->ucLocalPcmNo, 0);
    }
}

//Add by wangjiang for cPCI 2003.4.23---end


int Tup_SetTxOriginalCalleeID(PCIC_INFO pCic, BYTE* pszTxCallerId)
{
    PCALL_OP pCall = &pCic->CallOp;
    int  n1stCalleeNumlen;

    if ((n1stCalleeNumlen = strlen((char *)pszTxCallerId)) > 16)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Error: length of caller-ID out of range! pcm=%u ts=%u", pCic->ucLocalPcmNo, pCic->ucTs);
        return -1;
    }

    for (WORD k = 0; k < n1stCalleeNumlen; k++)
    {
        UCHAR u = pszTxCallerId[k] - 0x30;

        if (u > 10)
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Error: phone number of callee-ID must be 0..9! pcm=%u ts=%u", pCic->ucLocalPcmNo, pCic->ucTs);
            return -1;
        }

        WORD r = k % 2, m = k / 2;

        pCall->szTxOriginalCalleeIdBuf[m] = (r == 0) ? u : (u << 4) | pCall->szTxOriginalCalleeIdBuf[m];
    }

    pCall->nTxOriginalCalleeIdLen = n1stCalleeNumlen;

    return pCall->nTxOriginalCalleeIdLen;

}

//+++START+++ Added by yushu for 061010-BUG-郑州大象-增加可以设置IAI中原被叫地址性质表示语的SsmSetTupParameter, 2006-11-7
int SetTupParameter(PCH_INFO pCh,
                    UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,
                    WORD wLength, PUCHAR pucContent)
{
	PCIC_INFO p = TupCfg.pCicInfo+pCh->wCicIndex;
	switch(ucMsgTypeCode)
	{
	case C_TUP_IAI:
		switch(ucParamTypeCode)
		{
		case C_TUP_IAI_OriginalCalleeAddrInd:
			p->CallOp.ucOriginalCalleeAddrInd = *pucContent & 0x0f;
			return 0;
			//+++START+++ Add by pgy SC-2478 for IAM IAI TUP,2009/02/27
		case C_TUP_IAI_IAM_CallOut_Cat:
			p->ucCalloutIAM_CAT=(*pucContent) & 0xff;
			return 0;
			//+++END+++ Add by pgy SC-2478 for IAM IAI TUP,2009/02/27

			//+++start+++ added by fw for SC-4355, 2010.3.11
		case C_TUP_IAI_CALLERADDRIND:
			p->ucCallerAddrInd = (*pucContent) & 0x0f;
			return 0;
			//+++end+++ added by fw for SC-4355, 2010.3.11 
		}
		break;
			//+++START+++ Add by pgy SC-2478 for IAM IAI TUP,2009/02/27
	case C_TUP_IAM:
		switch(ucParamTypeCode)
		{
		case C_TUP_IAI_IAM_CallOut_Cat:
			p->ucCalloutIAM_CAT=(*pucContent) & 0xff;
			return 0;
		}
		break;
		//+++END+++ Add by pgy SC-2478 for IAM IAI TUP,2009/02/27
	default:
		break;
	}

    wsprintf(szSsmErrMsg, "operation failed for parameter error!");

    return -1;
}

//+++ END +++ Added by yushu for 061010-BUG-郑州大象-增加可以设置IAI中原被叫地址性质表示语的SsmSetTupParameter, 2006-11-7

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


int GetTupParameter(PCH_INFO pCh, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,
                     PUCHAR pucContent, WORD wNumberOfBytesToWrite, LPWORD lpNumberOfBytesWritten)
{
    PCIC_INFO p = TupCfg.pCicInfo + pCh->wCicIndex;
    UCHAR *pU;

    switch (ucMsgTypeCode)
    {
		//+++start+++ added by netwolf for 获取默认的主叫号码参数
	case C_TUP_IAI:
		switch(ucParamTypeCode)
		{		
		case C_TUP_IAI_CALLERADDRIND:
			*pucContent = p->ucCallerAddrInd & 0x0f;
			*lpNumberOfBytesWritten = 1;
			return 0;
		}
		break;
		//+++ end +++ added by netwolf for 获取默认的主叫号码参数
    case C_TUP_IAM:
		switch(ucParamTypeCode)
		{
		case MSU_CIC:	//get cic
			if (!p->wIAMLength) return -1;

			pU = p->ucIAMContent;
			
			memcpy(pucContent,pU+7,2);

			*lpNumberOfBytesWritten=2;
			return 0;
			break;
		default:
			break;
		}
	}

	wsprintf(szSsmErrMsg,"Unknown Message type code\n");
	debug_print(LOG_ERR,szSsmErrMsg);
	return -1;
}

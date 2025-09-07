//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：SS1Spy.cpp
//摘    要：1号信令监控功能实现
//

//当前版本：4.0
//作    者：殷小洪
//完成日期：2003年07月31日

#include "platform/compat.h"
#if defined(OS_MSWIN)
#include <windows.h>
#include <conio.h>
#include <stdio.h>
#endif

#define _SS1SPY_CPP
#include "pcm.h"
#include "shssm.h"
#include "hwdll.h"
#include "SS1SpyFunc.h"
#include "Spy.h"
#include "tup.h"    //added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#define RcvSs1SpyR2BUFSIZE 100

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@ SS1SPY OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
/*
//begin added by lgr for Ss1spy cas and r2 Write log 2007.11.22
void Ss1SpyPrintLog(int ch , BYTE ucValue, BOOL bCas);
int nSs1SpyOldDay = 0;
FILE *lpSpySs1LogFile = NULL;
extern BOOL bSpyPrtFile;
//end added by lgr for Ss1spy cas and r2 Write log 2007.11.22
*/
//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
void Ss1SpyPrintMsg(int ch , BYTE ucValue, BOOL bCas);
extern DEBUG_OP DbgLog;
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14


//***************************************************************************
//NOTE：初始化，分配内存空间
//***************************************************************************
BOOL Spy_SS1Init(void)
{
    PUCHAR      pucBdSs1SpyR2;
    PSS1_SPY_R2 pChSs1SpyR2;
    PBOARD_INFO pB;
    PCH_INFO pCh;
    int   nMaxCh;
    int   i, j, k;
    DWORD dwChBuf = (DWORD)sizeof(SS1_SPY_R2) * RcvSs1SpyR2BUFSIZE;
	
    for (i = 0; i < Cfg.nTotalBoards; i++)
    {
        pB = &Board[i];
        nMaxCh = pB->nMaxBoardCh;
        //+++START+++ masked by yxh for Spy SS1 and SS7, 2005.05.18
        /*
        if(!(pB->bRunAsSpy) || PcmInfo[pB->ucLocalPcmNo[0]].nSSx != 1)
		continue;
        */
        //+++ END +++ masked by yxh for Spy SS1 and SS7, 2005.05.18
        //+++START+++ added by yxh for FreeSS1SpyBufBug, 2005.09.01
		
        if (!pB->bRunAsSpy)
        {
            continue;
        }
		
        //+++ END +++ added by yxh for FreeSS1SpyBufBug, 2005.09.01
		
        pucBdSs1SpyR2 = (PUCHAR)GlobalAlloc(GPTR, dwChBuf * nMaxCh);
		
        if (pucBdSs1SpyR2 == NULL)
        {
            wErrorCode = C_ERROR_MEMORY_FAILURE;
            wsprintf(szSsmErrMsg, "Malloc memory for SS1Spy failed!");
            Spy_SS1Close();
            return FALSE;
        }
		
        for (j = 0; j < nMaxCh; j++)
        {
            pCh = &(pB->pCh[j]);
            (pCh->Ss1SpyOp).pSs1SpyR2 = (PSS1_SPY_R2)(pucBdSs1SpyR2 + dwChBuf * j);
            pChSs1SpyR2 = (pCh->Ss1SpyOp).pSs1SpyR2;
			
            for (k = 0; k < RcvSs1SpyR2BUFSIZE; k++)  //对申请的空间初始化
            {
                pChSs1SpyR2[k].dwStartIntCnt = 0;
                pChSs1SpyR2[k].dwKeepIntCnt  = 0;
                pChSs1SpyR2[k].ucOrient      = 2;
                pChSs1SpyR2[k].ucValue      = 50;
            }
			
            (pCh->Ss1SpyOp).nRcvSs1SpyR2Cnt = 0;
            (pCh->Ss1SpyOp).nRxR1Cnt = 0;
        }
    }
	
    return TRUE;
}

//***************************************************************************
//NOTE：结束时释放内存
//***************************************************************************
void Spy_SS1Close(void)
{
    PSS1_SPY_R2 pSs1SpyR2;
    PBOARD_INFO pB;
    PCH_INFO pCh;
    int i, j;
	//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	/*	
    //begin added by lgr for Ss1spy cas and r2 Write log 2007.11.22
    if (lpSpySs1LogFile)
    {
	fclose(lpSpySs1LogFile);
	lpSpySs1LogFile = NULL;
    }
    //end added by lgr for Ss1spy cas and r2 Write log 2007.11.22
	*/
	//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	
    for (i = 0; i < Cfg.nTotalBoards; i++)
    {
        pB = &Board[i];
        //+++START+++ masked by yxh for Spy SS1 and SS7, 2005.05.18
        /*
        if(!(pB->bRunAsSpy) || PcmInfo[pB->ucLocalPcmNo[0]].nSSx != 1)
		continue;
        */
        //+++ END +++ masked by yxh for Spy SS1 and SS7, 2005.05.18
        //+++START+++ added by yxh for FreeSS1SpyBufBug, 2005.09.01
		
        if ((!pB->bRunAsSpy) || (pB->pCh == NULL))
        {
            continue;
        }
		
        //+++ END +++ added by yxh for FreeSS1SpyBufBug, 2005.09.01
		
        pSs1SpyR2 = pB->pCh[0].Ss1SpyOp.pSs1SpyR2;
		
        if (pSs1SpyR2 != NULL)
        {
            GlobalFree(pSs1SpyR2);
			
            for (j = 0; j < pB->nMaxBoardCh; j++)
            {
                pCh = &(pB->pCh[j]);
                (pCh->Ss1SpyOp).nRcvSs1SpyR2Cnt = 0;
                (pCh->Ss1SpyOp).pSs1SpyR2       = NULL;
	            (pCh->Ss1SpyOp).nRxR1Cnt = 0;
            }
        }
    }
}

//***************************************************************************
//NOTE：初始化PSS1SPY_OP
//***************************************************************************
void  Spy_SS1BasicProcInit(int nBId)
{
    int   ch;
    PSS1SPY_OP p;
    PCH_INFO pCh;
	
    for (ch = 0; ch < Board[nBId].nMaxBoardCh; ch++)
    {
        pCh = &Board[nBId].pCh[ch];
        p   = &pCh->Ss1SpyOp;
		
        p->bEnHwOpSS1 = HwQueryOp(nBId, ch, HW_QUERY_OpSS1);
        p->pSs1SpyR2  = NULL;
        p->nRcvSs1SpyR2Cnt = 0;
		
        p->nRxR1Cnt = 0;

        if (p->bEnHwOpSS1)
        {
            p->btRxCAS = 0x88;
            p->bEnRxR2 = FALSE;
            p->btRxR2  = 0;
            p->btSigKD = 0;
            p->bEnRxR1 = FALSE;
			p->bEnRxDTMF = FALSE;
            p->btRxR1  = 0;
            p->nR1RcvStep  = 0;
			p->nCaller = 0;
        }
    }
}

//***************************************************************************
//NOTE：初始化PCALL_OP
//***************************************************************************
void Spy_SS1InitCallProc(PCH_INFO pCh)
{
    PCALL_OP p   = &pCh->CallOp;
	
    p->wCallStep  = S_SPY_SS1RESET;
    p->bPhoNumIntegrity = FALSE;   //号码是否完整
}

//***************************************************************************
//NOTE：状态转移
//***************************************************************************
void Spy_SS1ToStep(PCH_INFO pCh, WORD wNewStep)
{
    PCALL_OP pCallOp = &pCh->CallOp;
	
    if (wNewStep != S_SPY_STANDBY)
    {
        int nSpyPcm, nSpyCic;
        nSpyPcm = pCh->nSpyPcm;
        nSpyCic = pCh->nSpyCic;
		
		//+++start+++ modified by fw for SC-4666, 增加保护, 防止nSpyPcm, nSpyCic为-1时进行越界访问, 2010.4.28
		if ((nSpyCic >= 0) && (nSpyPcm >= 0))
		{
			pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic].pCallInCh = pCh;			
		}
		//+++end+++ modified by fw for SC-4666, 2010.4.28		
    }
	pCallOp->dwTimeCnt = 0L;  //状态转移
	pCallOp->wCallStep = wNewStep;
}

//***************************************************************************
//NOTE: 处理SS1SpyCallProc函数调用出错
//***************************************************************************
#ifdef SHP_A3_TRACE
//void Spy_DVShowSS1OnEventError(PCH_INFO pCh, int nEvent)
#ifdef _DEBUG
#define Spy_DVShowSS1OnEventError(pCh, nEvent) \
do{ \
	wsprintf(szDVStr, \
	"<SSM@Spy_SS1OnEvent> ERROR on Ch=%d: rcv E=%s when S=%s", \
	(pCh)->nAppCh, \
	EvntToS((nEvent), szDVStr0), \
	ChStateToS((int)(pCh)->CallOp.wCallStep, szDVStr1)); \
	OutputDebugString(szDVStr); \
}while(0)
#else
#define Spy_DVShowSS1OnEventError(pCh, nEvent) {}
#endif
#else
#define Spy_DVShowSS1OnEventError(pCh, nEvent) {}
#endif
//***************************************************************************
//NOTE: 将消息解释并分发
//***************************************************************************
void Spy_SS1OnRcvMsg(WORD wEvent, PCH_INFO pCh, PUCHAR pucData, int nLen)
{
    PSS1SPY_OP pSs1SpyOp;       //电路中收到信令的通道(active)
    PCALL_OP pCallOp;
    PCH_INFO pPartnerCh=NULL;       //电路中的另一通道(inactive)
    PSS1SPY_OP pPartnerSs1SpyOp;
    PCALL_OP pPartnerCallOp;
    PSS1_SPY_R2 pSs1SpyR2;
	
    PSS1_SPY_R1 pSs1SpyR1;
	int nCic =0;

	for (nCic=0;nCic<SpyInfo.nMaxSpyCIC;nCic++)
	{
		int nSpyCic = pAppSpyCIC[nCic].nSpyCic;
		int nSpyPcm = pAppSpyCIC[nCic].nSpyPcm;
		
		PSPYPCMINFO pS = &pSpyPCMInfo[nSpyPcm];
		
		PSPYCICINFO pSpyCicInfo = &pS->SpyCICInfo[nSpyCic];
	
		if(pSpyCicInfo->pCh[0]->nAppCh == pCh->nAppCh)
		{
			pPartnerCh=pSpyCicInfo->pCh[1];
			break;
		}
		else if (pSpyCicInfo->pCh[1]->nAppCh == pCh->nAppCh)
		{
			pPartnerCh=pSpyCicInfo->pCh[0];
			break;
		}
	}

	if (pPartnerCh == NULL)	//not found partner ch!
	{
		return;
	}
	

    pCallOp        = &pCh->CallOp;
	
    pSs1SpyOp    = &pCh->Ss1SpyOp;
    pPartnerCallOp    = &pPartnerCh->CallOp;
    pPartnerSs1SpyOp  = &pPartnerCh->Ss1SpyOp;
    pSs1SpyR2    = NULL;
	
    switch (wEvent)
    {
    case E_SPY_RCV_R2:         //接收到R2
		
        if (pSs1SpyOp->bEnRxR2)      //R2会在接收号码以外的时间出现，用条件加以过滤
        {
            pSs1SpyR2       = (PSS1_SPY_R2)pucData;
			
            pSs1SpyOp->btRxR2 = pSs1SpyR2->ucValue;

			if(DbgLog.nSpySs1LogEnable)
				Ss1SpyPrintMsg(pCh->nAppCh ,pSs1SpyOp->btRxR2 ,0);
			
            if (!Spy_SS1OnRcvR2(pCh, pucData, nLen)) //将R2信息结构存储
            {
#ifdef SHP_A3_TRACE
#ifdef _DEBUG
                wsprintf(szDVStr,
                         "<SSM@Spy_SS1OnRcvR2> ERROR on Ch=%d: rcv E=%s when S=%s",
                         pCh->nAppCh,
                         EvntToS(wEvent, szDVStr0),
                         ChStateToS((int)pCh->CallOp.wCallStep, szDVStr1));
                OutputDebugString(szDVStr);
#endif
#endif
            }
			
            if (pSs1SpyR2->ucOrient == 1)   //R2为后向时作为事件
            {
                Spy_SS1OnEvent(wEvent, pPartnerCh, pCh);
            }
            else if (pSs1SpyR2->ucOrient == 0)  //R2为前向时作为事件，专为获得KD值而设
            {
                Spy_SS1OnEvent(wEvent, pPartnerCh, pCh);
            }
        }
		
        break;
		
	case E_SPY_RCV_R1:	//接收到R1(T1 CAS)
		pSs1SpyR1   = (PSS1_SPY_R1)pucData;
        if (pSs1SpyOp->bEnRxR1)      //R1会在接收号码以外的时间出现，用条件加以过滤
        {
            pSs1SpyOp->btRxR1 = pSs1SpyR1->ucValue;

			if(DbgLog.nSpySs1LogEnable)
				Ss1SpyPrintMsg(pCh->nAppCh ,pSs1SpyOp->btRxR1 ,2);

			switch(SS1Cfg.nRBSType)
			{
			case RBSTYPE_EM:	//E&M Signalling
				Spy_SS1OnEvent_EM(wEvent,pCh,pPartnerCh);
				break;
			}
		}
		break;

	case E_SPY_RCV_DTMF:	//接收到DTMF(T1 CAS)
        if (pSs1SpyOp->bEnRxDTMF)      //R1会在接收号码以外的时间出现，用条件加以过滤
        {
			pSs1SpyOp->btRxR1 = pucData[0];

			if(DbgLog.nSpySs1LogEnable)
				Ss1SpyPrintMsg(pCh->nAppCh,pSs1SpyOp->btRxR1,2);

			switch(SS1Cfg.nRBSType)
			{
			case RBSTYPE_EMWINK:	//E&M WINK Signalling
				Spy_SS1OnEvent_EMWINK(wEvent,pCh,pPartnerCh);
				break;
			case RBSTYPE_EM2:
				Spy_SS1OnEvent_EM2(wEvent,pCh,pPartnerCh);
				break;
			}
		}
		break;


    case E_SPY_RCV_CAS:  //接收到CAS
        pSs1SpyOp->btRxCAS = pucData[0];

		if(DbgLog.nSpySs1LogEnable)
			Ss1SpyPrintMsg(pCh->nAppCh ,pSs1SpyOp->btRxCAS ,1);
		
		if (NO_EVENT != nEventWorkMode)
		{
			EventFilter(E_RCV_SPY_CAS, pCh->nAppCh, pSs1SpyOp->btRxCAS & 0x0f);
		}
		
		switch(SS1Cfg.nRBSType)
		{
		case RBSTYPE_EM:	//E&M Signalling self and other 每个cas处理两遍,先收到的认为是self,另外一边是other.
			switch ((pSs1SpyOp->btRxCAS >> 2) & 0x03)
			{
			case 0:
				Spy_SS1OnEvent_EM(E_SPY_SELF_CAS00, pCh, pPartnerCh);
				Spy_SS1OnEvent_EM(E_SPY_OTHER_CAS00, pPartnerCh, pCh);
				break;
			case 1:
				Spy_SS1OnEvent_EM(E_SPY_SELF_CAS01, pCh, pPartnerCh);
				Spy_SS1OnEvent_EM(E_SPY_OTHER_CAS01, pPartnerCh, pCh);
				break;
			case 2:
				Spy_SS1OnEvent_EM(E_SPY_SELF_CAS10, pCh, pPartnerCh);
				Spy_SS1OnEvent_EM(E_SPY_OTHER_CAS10, pPartnerCh, pCh);
				break;
			case 3:
				Spy_SS1OnEvent_EM(E_SPY_SELF_CAS11, pCh, pPartnerCh);
				Spy_SS1OnEvent_EM(E_SPY_OTHER_CAS11, pPartnerCh, pCh);
				break;
			default:
				break;
			}
			break;

		case RBSTYPE_EMWINK:	//E&M Wink Signalling
			switch ((pSs1SpyOp->btRxCAS >> 2) & 0x03)
			{
			case 0:
				Spy_SS1OnEvent_EMWINK(E_SPY_SELF_CAS00, pCh, pPartnerCh);
				Spy_SS1OnEvent_EMWINK(E_SPY_OTHER_CAS00, pPartnerCh, pCh);
				break;
			case 1:
				Spy_SS1OnEvent_EMWINK(E_SPY_SELF_CAS01, pCh, pPartnerCh);
				Spy_SS1OnEvent_EMWINK(E_SPY_OTHER_CAS01, pPartnerCh, pCh);
				break;
			case 2:
				Spy_SS1OnEvent_EMWINK(E_SPY_SELF_CAS10, pCh, pPartnerCh);
				Spy_SS1OnEvent_EMWINK(E_SPY_OTHER_CAS10, pPartnerCh, pCh);
				break;
			case 3:
				Spy_SS1OnEvent_EMWINK(E_SPY_SELF_CAS11, pCh, pPartnerCh);
				Spy_SS1OnEvent_EMWINK(E_SPY_OTHER_CAS11, pPartnerCh, pCh);
				break;
			default:
				break;
			}
			break;

		case RBSTYPE_EM2:	//E&M 2 Signalling
			switch ((pSs1SpyOp->btRxCAS >> 2) & 0x03)
			{
			case 0:
				Spy_SS1OnEvent_EM2(E_SPY_SELF_CAS00, pCh, pPartnerCh);
				Spy_SS1OnEvent_EM2(E_SPY_OTHER_CAS00, pPartnerCh, pCh);
				break;
			case 1:
				Spy_SS1OnEvent_EM2(E_SPY_SELF_CAS01, pCh, pPartnerCh);
				Spy_SS1OnEvent_EM2(E_SPY_OTHER_CAS01, pPartnerCh, pCh);
				break;
			case 2:
				Spy_SS1OnEvent_EM2(E_SPY_SELF_CAS10, pCh, pPartnerCh);
				Spy_SS1OnEvent_EM2(E_SPY_OTHER_CAS10, pPartnerCh, pCh);
				break;
			case 3:
				Spy_SS1OnEvent_EM2(E_SPY_SELF_CAS11, pCh, pPartnerCh);
				Spy_SS1OnEvent_EM2(E_SPY_OTHER_CAS11, pPartnerCh, pCh);
				break;
			default:
				break;
			}
			break;

		default:
			switch ((pSs1SpyOp->btRxCAS >> 2) & 0x03)
			{
			case 0:
				Spy_SS1OnEvent(E_SPY_SELF_CAS00, pCh, pPartnerCh);
				Spy_SS1OnEvent(E_SPY_OTHER_CAS00, pPartnerCh, pCh);
				break;
			case 1:
				Spy_SS1OnEvent(E_SPY_SELF_CAS01, pCh, pPartnerCh);
				Spy_SS1OnEvent(E_SPY_OTHER_CAS01, pPartnerCh, pCh);
				break;
			case 2:
				Spy_SS1OnEvent(E_SPY_SELF_CAS10, pCh, pPartnerCh);
				Spy_SS1OnEvent(E_SPY_OTHER_CAS10, pPartnerCh, pCh);
				break;
			case 3:
				Spy_SS1OnEvent(E_SPY_SELF_CAS11, pCh, pPartnerCh);
				Spy_SS1OnEvent(E_SPY_OTHER_CAS11, pPartnerCh, pCh);
				break;
			default:
#ifdef SHP_A3_TRACE
#ifdef _DEBUG
				
				wsprintf(szDVStr,
					"<SSM@Spy_SS1OnRcvMsg> ERROR on Ch=%d: rcv event=%s in undeclared state S=%d",
					pCh->nAppCh,
					EvntToS(wEvent, szDVStr0),
					(int)pCh->CallOp.wCallStep);
				OutputDebugString(szDVStr);
#endif
#endif
				break;
			}
			break;
		}

		//+++end+++ modified by fw for SC-4588, 2010.4.21
		break;

	case E_SPY_TIMER:    //8MS定时器
		Spy_SS1OnEvent(wEvent, pCh, pPartnerCh);
		break;
    case E_SPY_CICPCMSYN_OK:  //电路同步建立
    case E_SPY_CICPCMSYN_LOS:  //电路失步
		switch(SS1Cfg.nRBSType)
		{
		case RBSTYPE_EM:
			Spy_SS1OnEvent_EM(wEvent, pCh, pPartnerCh);
			break;
		case RBSTYPE_EMWINK:
			Spy_SS1OnEvent_EMWINK(wEvent, pCh, pPartnerCh);
		case RBSTYPE_EM2:
			Spy_SS1OnEvent_EM2(wEvent, pCh, pPartnerCh);
			break;
		default:
			Spy_SS1OnEvent(wEvent, pCh, pPartnerCh);
			break;
		}
        break;

    default:
#ifdef SHP_A3_TRACE
#ifdef _DEBUG
			wsprintf(szDVStr,
				"<SSM@Spy_SS1OnRcvMsg> ERROR on Ch=%d: rcv undeclared event=%d when S=%s",
				pCh->nAppCh,
				wEvent,
				ChStateToS((int)pCh->CallOp.wCallStep, szDVStr1));
			OutputDebugString(szDVStr);
#endif
#endif
			break;
    }
}

//***************************************************************************
//NOTE:设置R2接收开关,实际开关是在sys里做了.
//***************************************************************************
void Spy_SS1SetRcvR2Switch(PCH_INFO pCh, PCH_INFO pPartnerCh, BOOL bMode)
{
    pCh->Ss1SpyOp.bEnRxR2   = bMode;
    pPartnerCh->Ss1SpyOp.bEnRxR2 = bMode;
	//Add by pgy for SC-3453,客户特殊应用，一方为DTMF主叫方式，一方为R2主叫方式,如果需要接收r2,那么关闭dt,如果不需要,那么根据dt配置项来决定.
	if (bMode)
	{
		EnableRxDtmf(pCh, FALSE);
		EnableRxDtmf(pPartnerCh, FALSE);
	}
	else
	{
		EnableRxDtmf(pCh, pCh->ucAlwaysRxDtmf);
		EnableRxDtmf(pPartnerCh, pCh->ucAlwaysRxDtmf);
	}	
	//Add by pgy for SC-3453
}

//***************************************************************************
//NOTE:设置R1接收开关,实际开关是在这里做了.
//***************************************************************************
BOOL Spy_SS1SetRcvR1Switch(PCH_INFO pCh, BOOL bMode)
{
    UCHAR ucData[1];
	
    pCh->Ss1SpyOp.bEnRxR1   = bMode;

    ucData[0] = (UCHAR) (bMode&0xFF);
    return HwSendMsgToSys(DLLCMD_SETRXR1MODE,
		pCh->nBId,
		pCh->nBCh,
		1,
		ucData,
		NULL);
}

//***************************************************************************
//NOTE:设置DTMF接收开关
//***************************************************************************
void Spy_SS1SetRcvDtmfSwitch(PCH_INFO pCh, PCH_INFO pPartnerCh, BOOL bMode)
{
    pCh->RxDtmfOp.bEnRxDtmf     = bMode;
    pPartnerCh->RxDtmfOp.bEnRxDtmf = bMode;
	
    if (bMode)
    {
        ClearRxDtmfBuf(pCh);
        ClearRxDtmfBuf(pPartnerCh);
    }
}

//***************************************************************************
//NOTE:设置信号音分析开关
//***************************************************************************
void Spy_SS1SetToneAnalyzeSwitch(PCH_INFO pCh, PCH_INFO pPartnerCh, BOOL bMode)
{
    if (bMode)
    {
        if (pCh->bEnOpTA)
        {
            ClearToneAnalyzeResult(pCh);
            StartToneAnalyze(pCh, NULL);
        }
		
        if (pPartnerCh->bEnOpTA)
        {
            ClearToneAnalyzeResult(pPartnerCh);
            StartToneAnalyze(pPartnerCh, NULL);
        }
    }
    else
    {
        if (pCh->bEnOpTA)
        {
            ClearToneAnalyzeResult(pCh);
            CloseToneAnalyze(pCh, NULL);
        }
		
        if (pPartnerCh->bEnOpTA)
        {
            ClearToneAnalyzeResult(pPartnerCh);
            CloseToneAnalyze(pPartnerCh, NULL);
        }
    }
}

//****************************************************************************
//输入参数：
// wEvent     : 消息
//  pCh        : 处理消息的通道
//  pPartnerCh : 另一协作通道
//功能描述     : 处理消息，实现状态转移
//RETURN:
// FALSE    : 消息处理成功
// TRUE       : 消息处理失败
//****************************************************************************
BOOL Spy_SS1OnEvent(WORD wEvent, PCH_INFO pCh, PCH_INFO pPartnerCh)
{
    char  pcCallingPhoNum[50];
    char  pcCalledPhoNum[50];
    int   nCallingNumLen;
    int   nCalledNumLen;
    BOOL  bNeedAnaPhoNum;
	
    PCALL_OP pCallOp;
    PSS1SPY_OP pSs1SpyOp;
	
    PCALL_OP pPartnerCallOp;
    PSS1SPY_OP pPartnerSs1SpyOp;
	
    PRXDTMF_OP pRxDtmfOp;
    PRXDTMF_OP pPartnerRxDtmfOp;
	
    UCHAR  ucNumAnaResult;     //号码分析结果
	
    //+++start+++ added by cxq for E_CHG_SpyState事件, 2005.11.17
    int i;
    int nSpyCic, nSpyPcm, nCicState;
    PSPYCICINFO pCic = NULL;
    PSPYPCMINFO pS = NULL;
    DWORD dw;
    //+++ end +++ added by cxq for E_CHG_SpyState事件, 2005.11.17
	
    ucNumAnaResult    = 0;
    nCallingNumLen    = 0;
    nCalledNumLen     = 0;
    bNeedAnaPhoNum    = FALSE;
	
    pCallOp           = &pCh->CallOp;
    pSs1SpyOp    = &pCh->Ss1SpyOp;
	
    pPartnerCallOp   = &pPartnerCh->CallOp;
    pPartnerSs1SpyOp  = &pPartnerCh->Ss1SpyOp;
	
    pRxDtmfOp    = &pCh->RxDtmfOp;
    pPartnerRxDtmfOp  = &pPartnerCh->RxDtmfOp;
	
    memset(pcCallingPhoNum, '\0' , 50);
    memset(pcCalledPhoNum, '\0', 50);
	
	
    switch (wEvent)
    {
    case E_SPY_SELF_CAS00:   //事件处理：pCh的信令CAS00
        switch (pCallOp->wCallStep)
        {
        case S_SPY_SS1RESET:
            break;
			
        case S_SPY_STANDBY:
			
            switch ((pPartnerSs1SpyOp->btRxCAS >> 2) & 0x03)
            {
            case 2:
                Spy_SS1ToStep(pCh, S_SPY_SS1WAITBWDACK);
                pCallOp->nRxCallerIdLen   = 0; //开始新的监控，将上次主、被叫号码清除
                pCallOp->nRxPhoNumPos   = 0;
                pPartnerCallOp->nRxCallerIdLen = 0;
                pPartnerCallOp->nRxPhoNumPos = 0;
                break;
            case 3:
                Spy_SS1ToStep(pCh, S_SPY_RCVPHONUM);
                Spy_SS1SetRcvR2Switch(pCh, pPartnerCh, TRUE);
                pCallOp->nRxCallerIdLen   = 0; //开始新的监控，将上次主、被叫号码清除
                pCallOp->nRxPhoNumPos   = 0;
                pPartnerCallOp->nRxCallerIdLen = 0;
                pPartnerCallOp->nRxPhoNumPos = 0;
                break;
            default:
                break;
            }
			
            break;
			
			case S_SPY_SS1WAITBWDACK:
			case S_SPY_RCVPHONUM:
			case S_SPY_SS1WAITKB:
			case S_SPY_RINGING:
			case S_SPY_TALKING:
				break;
			default:
				Spy_DVShowSS1OnEventError(pCh, wEvent);
				Spy_SS1ToStep(pCh, S_SPY_STANDBY);
				break;
        }
		
        break;
		
		case E_SPY_SELF_CAS01:   //事件处理：pCh的信令CAS01
			switch (pCallOp->wCallStep)
			{
			case S_SPY_SS1RESET:
			case S_SPY_STANDBY:
				break;
			case S_SPY_SS1WAITBWDACK:
			case S_SPY_RINGING:
				Spy_SS1ToStep(pCh, S_SPY_STANDBY);
				break;
			case S_SPY_RCVPHONUM:
			case S_SPY_SS1WAITKB:
				Spy_SS1ToStep(pCh, S_SPY_STANDBY);
				Spy_SS1SetRcvR2Switch(pCh, pPartnerCh, FALSE);
				bNeedAnaPhoNum = TRUE;
				break;
			case S_SPY_TALKING:
				Spy_SS1ToStep(pCh, S_SPY_STANDBY);
				Spy_SS1SetRcvDtmfSwitch(pCh, pPartnerCh, FALSE);
				Spy_SS1SetToneAnalyzeSwitch(pCh, pPartnerCh, FALSE);
				break;
			default:
				Spy_DVShowSS1OnEventError(pCh, wEvent);
				Spy_SS1ToStep(pCh, S_SPY_STANDBY);
				break;
			}
			
			break;
			
			case E_SPY_SELF_CAS10:   //事件处理：pCh的信令CAS10
				switch (pCallOp->wCallStep)
				{
				case S_SPY_SS1RESET:
					break;
				case S_SPY_SS1WAITBWDACK:
					Spy_SS1ToStep(pCh, S_SPY_STANDBY);
					break;
				case S_SPY_STANDBY:
					break;
				case S_SPY_RCVPHONUM:
				case S_SPY_SS1WAITKB:
					Spy_SS1ToStep(pCh, S_SPY_STANDBY);
					Spy_SS1SetRcvR2Switch(pCh, pPartnerCh, FALSE);
					bNeedAnaPhoNum = TRUE;
					break;
				case S_SPY_RINGING:
					Spy_SS1ToStep(pCh, S_SPY_STANDBY);
					break;
				case S_SPY_TALKING:
					Spy_SS1ToStep(pCh, S_SPY_STANDBY);
					Spy_SS1SetRcvDtmfSwitch(pCh, pPartnerCh, FALSE);
					Spy_SS1SetToneAnalyzeSwitch(pCh, pPartnerCh, FALSE);
					break;
				default:
					Spy_DVShowSS1OnEventError(pCh, wEvent);
					Spy_SS1ToStep(pCh, S_SPY_STANDBY);
					break;
				}
				
				break;
				
				case E_SPY_SELF_CAS11:   //事件处理：pCh的信令CAS11
					switch (pCallOp->wCallStep)
					{
					case S_SPY_SS1RESET:
					case S_SPY_STANDBY:
						break;
					case S_SPY_SS1WAITBWDACK:
						Spy_SS1ToStep(pCh, S_SPY_STANDBY);
						break;
					case S_SPY_RCVPHONUM:
					case S_SPY_SS1WAITKB:
						Spy_SS1ToStep(pCh, S_SPY_STANDBY);
						Spy_SS1SetRcvR2Switch(pCh, pPartnerCh, FALSE);
						bNeedAnaPhoNum = TRUE;
						break;
					case S_SPY_RINGING:
						Spy_SS1ToStep(pCh, S_SPY_STANDBY);
						break;
					case S_SPY_TALKING:
						Spy_SS1ToStep(pCh, S_SPY_STANDBY);
						Spy_SS1SetRcvDtmfSwitch(pCh, pPartnerCh, FALSE);
						Spy_SS1SetToneAnalyzeSwitch(pCh, pPartnerCh, FALSE);
						break;
					default:
						Spy_DVShowSS1OnEventError(pCh, wEvent);
						Spy_SS1ToStep(pCh, S_SPY_STANDBY);
						break;
					}
					
					break;
					
					case E_SPY_OTHER_CAS00:   //事件处理：pPartnerCh的信令CAS00
						switch (pCallOp->wCallStep)
						{
						case S_SPY_SS1RESET:
						case S_SPY_STANDBY:
							break;
						case S_SPY_SS1WAITBWDACK:
							Spy_SS1ToStep(pCh, S_SPY_STANDBY);
							break;
						case S_SPY_RCVPHONUM:
						case S_SPY_SS1WAITKB:
							Spy_SS1ToStep(pCh, S_SPY_STANDBY);
							Spy_SS1SetRcvR2Switch(pCh, pPartnerCh, FALSE);
							bNeedAnaPhoNum = TRUE;
							break;
						case S_SPY_RINGING:
							Spy_SS1ToStep(pCh, S_SPY_STANDBY);
							break;
						case S_SPY_TALKING:
							Spy_SS1ToStep(pCh, S_SPY_STANDBY);
							Spy_SS1SetRcvDtmfSwitch(pCh, pPartnerCh, FALSE);
							Spy_SS1SetToneAnalyzeSwitch(pCh, pPartnerCh, FALSE);
							break;
						default:
							Spy_DVShowSS1OnEventError(pCh, wEvent);
							Spy_SS1ToStep(pCh, S_SPY_STANDBY);
							break;
						}
						
						break;
						
						case E_SPY_OTHER_CAS01:   //事件处理：pPartnerCh的信令CAS01
							switch (pCallOp->wCallStep)
							{
							case S_SPY_SS1RESET:
							case S_SPY_STANDBY:
								break;
							case S_SPY_SS1WAITBWDACK:
								Spy_SS1ToStep(pCh, S_SPY_STANDBY);
								break;
							case S_SPY_RCVPHONUM:
								if (SS1Cfg.bSpySs1NoR2)	//ss1 without r2 signal!
								{
									Spy_SS1ToStep(pCh, S_SPY_TALKING);	//收完号码被叫摘机
									Spy_SS1SetRcvR2Switch(pCh, pPartnerCh, FALSE);
									bNeedAnaPhoNum = FALSE;
									EnableRxDtmf(pCh, TRUE);	//需要真实打开
									EnableRxDtmf(pPartnerCh, TRUE); ////需要真实打开
								}
								else
								{
									Spy_SS1ToStep(pCh, S_SPY_STANDBY);
									Spy_SS1SetRcvR2Switch(pCh, pPartnerCh, FALSE);
									bNeedAnaPhoNum = TRUE;
								}
								break;
							case S_SPY_SS1WAITKB:
								Spy_SS1ToStep(pCh, S_SPY_TALKING);
								Spy_SS1SetRcvR2Switch(pCh, pPartnerCh, FALSE);
								Spy_SS1SetRcvDtmfSwitch(pCh, pPartnerCh, TRUE);
								Spy_SS1SetToneAnalyzeSwitch(pCh, pPartnerCh, TRUE);
								bNeedAnaPhoNum = TRUE;
								break;
							case S_SPY_RINGING:
								Spy_SS1ToStep(pCh, S_SPY_TALKING);
								Spy_SS1SetRcvDtmfSwitch(pCh, pPartnerCh, TRUE);
								Spy_SS1SetToneAnalyzeSwitch(pCh, pPartnerCh, TRUE);
								break;
							case S_SPY_TALKING:
								break;
							default:
								Spy_DVShowSS1OnEventError(pCh, wEvent);
								Spy_SS1ToStep(pCh, S_SPY_STANDBY);
								break;
							}
							
							break;
							
							case E_SPY_OTHER_CAS10:   //事件处理：pPartnerCh的信令CAS10
								switch (pCallOp->wCallStep)
								{
								case S_SPY_SS1RESET:
								case S_SPY_STANDBY:
								case S_SPY_SS1WAITBWDACK:
									break;
								case S_SPY_RCVPHONUM:
								case S_SPY_SS1WAITKB:
									Spy_SS1ToStep(pCh, S_SPY_STANDBY);
									Spy_SS1SetRcvR2Switch(pCh, pPartnerCh, FALSE);
									bNeedAnaPhoNum = TRUE;
									break;
								case S_SPY_RINGING:
									Spy_SS1ToStep(pCh, S_SPY_STANDBY);
									break;
								case S_SPY_TALKING:
									Spy_SS1ToStep(pCh, S_SPY_STANDBY);
									Spy_SS1SetRcvDtmfSwitch(pCh, pPartnerCh, FALSE);
									Spy_SS1SetToneAnalyzeSwitch(pCh, pPartnerCh, FALSE);
									break;
								default:
									Spy_DVShowSS1OnEventError(pCh, wEvent);
									Spy_SS1ToStep(pCh, S_SPY_STANDBY);
									break;
								}
								
								break;
								
								case E_SPY_OTHER_CAS11:   //事件处理：pPartnerCh的信令CAS11
									switch (pCallOp->wCallStep)
									{
									case S_SPY_SS1RESET:
									case S_SPY_STANDBY:
										break;
									case S_SPY_SS1WAITBWDACK:
										Spy_SS1ToStep(pCh, S_SPY_RCVPHONUM);
										if (SS1Cfg.bSpySs1NoR2)	//ss1 without r2 signal!
										{
											Spy_SS1SetRcvR2Switch(pCh, pPartnerCh, FALSE);	//只是上层开关,底层也有开关
											EnableRxDtmf(pCh, TRUE);	//需要真实打开
											EnableRxDtmf(pPartnerCh, TRUE); ////需要真实打开
										}
										else
										{
											Spy_SS1SetRcvR2Switch(pCh, pPartnerCh, TRUE);
										}
										break;
									case S_SPY_RCVPHONUM:
									case S_SPY_SS1WAITKB:
									case S_SPY_RINGING:
										break;
									case S_SPY_TALKING:
										//+++START+++ added by yxh for BrazilSs1Spy, 2005.08.23
										/*
										Spy_SS1ToStep(pCh, S_SPY_STANDBY);
										Spy_SS1SetRcvDtmfSwitch(pCh, pPartnerCh, FALSE);
										Spy_SS1SetToneAnalyzeSwitch(pCh, pPartnerCh, FALSE);
										*/
										//+++ END +++ added by yxh for BrazilSs1Spy, 2005.08.23
										break;
									default:
										Spy_DVShowSS1OnEventError(pCh, wEvent);
										Spy_SS1ToStep(pCh, S_SPY_STANDBY);
										break;
									}
									
									break;
									
									case E_SPY_RCV_R2:    //事件处理：R2信令
										switch (pCallOp->wCallStep)
										{
										case S_SPY_STANDBY:          //此处专门接收KD，此时前向为等待KB，后向为空闲，故选择此状态
											
											if (pPartnerCallOp->wCallStep == S_SPY_SS1WAITKB)
											{
												pPartnerSs1SpyOp->btSigKD = pPartnerSs1SpyOp->btRxR2;
											}
											
											break;
											
										case S_SPY_RCVPHONUM:
											
											if (SS1Cfg.group_a_send_next_DNIS_digit == pPartnerSs1SpyOp->btRxR2 ||
												SS1Cfg.group_a_send_previous_DNIS_digit == pPartnerSs1SpyOp->btRxR2 ||
												SS1Cfg.group_a_send_DNIS_digit_n_minus_2 == pPartnerSs1SpyOp->btRxR2 ||
												SS1Cfg.group_a_send_DNIS_digit_n_minus_3 == pPartnerSs1SpyOp->btRxR2 ||
												SS1Cfg.group_a_repeat_all_DNIS_digits == pPartnerSs1SpyOp->btRxR2)
											{
											}
											else if (SS1Cfg.group_a_switch_to_group_ii == pPartnerSs1SpyOp->btRxR2)
											{
												Spy_SS1ToStep(pCh, S_SPY_SS1WAITKB);
											}
											else if (SS1Cfg.group_a_send_calling_party_category == pPartnerSs1SpyOp->btRxR2 ||
												SS1Cfg.group_a_send_next_ANI_digit == pPartnerSs1SpyOp->btRxR2)
											{
											}
											else if (SS1Cfg.group_a_network_congestion == pPartnerSs1SpyOp->btRxR2 ||
												SS1Cfg.group_a_unassigned_number == pPartnerSs1SpyOp->btRxR2)
											{
												Spy_SS1ToStep(pCh, S_SPY_STANDBY);
												Spy_SS1SetRcvR2Switch(pCh, pPartnerCh, FALSE);
												bNeedAnaPhoNum     = TRUE;
											}
											else if (SS1Cfg.group_a_immediate_connect == pPartnerSs1SpyOp->btRxR2)
											{
												Spy_SS1ToStep(pCh, S_SPY_RINGING);
												bNeedAnaPhoNum = TRUE;
												Spy_SS1SetRcvR2Switch(pCh, pPartnerCh, FALSE);
											}
											else
											{
												Spy_DVShowSS1OnEventError(pCh, wEvent);
												Spy_SS1ToStep(pCh, S_SPY_STANDBY);
												Spy_SS1SetRcvR2Switch(pCh, pPartnerCh, FALSE);
												bNeedAnaPhoNum     = TRUE;
											}
											break;
											
										case S_SPY_SS1WAITKB:
											
											if (SS1Cfg.mfcr2_Protocol != MFCR2_PROT_CHINA)
											{
												if (SS1Cfg.group_b_line_free_charge == pPartnerSs1SpyOp->btRxR2 ||
													SS1Cfg.group_b_line_free_no_charge == pPartnerSs1SpyOp->btRxR2)
												{
													Spy_SS1ToStep(pCh, S_SPY_RINGING);
												}
												else if (SS1Cfg.group_b_line_busy == pPartnerSs1SpyOp->btRxR2 ||
													SS1Cfg.group_b_network_congestion == pPartnerSs1SpyOp->btRxR2 ||
													SS1Cfg.group_b_unassigned_number == pPartnerSs1SpyOp->btRxR2 ||
													SS1Cfg.group_b_line_out_of_order == pPartnerSs1SpyOp->btRxR2)
												{
													Spy_SS1ToStep(pCh, S_SPY_STANDBY);
												}
												else if	(SS1Cfg.group_b_send_special_information_tone == pPartnerSs1SpyOp->btRxR2)
												{
													//todo.
												}
												else
												{
													Spy_DVShowSS1OnEventError(pCh, wEvent);
													Spy_SS1ToStep(pCh, S_SPY_STANDBY);
												}
											}
											else
											{
												if (pSs1SpyOp->btSigKD == 1 || pSs1SpyOp->btSigKD == 2 || pSs1SpyOp->btSigKD == 6)
												{
													switch (pPartnerSs1SpyOp->btRxR2)
													{
													case 1:
														Spy_SS1ToStep(pCh, S_SPY_RINGING);
														break;
													case 2:
													case 3:
													case 4:
													case 5:
													case 6:
														Spy_SS1ToStep(pCh, S_SPY_STANDBY);
														break;
													default:
														Spy_DVShowSS1OnEventError(pCh, wEvent);
														Spy_SS1ToStep(pCh, S_SPY_STANDBY);
														break;
													}
												}
												else if (pSs1SpyOp->btSigKD == 3 || pSs1SpyOp->btSigKD == 4)
												{
													switch (pPartnerSs1SpyOp->btRxR2)
													{
													case 1:
													case 6:
														Spy_SS1ToStep(pCh, S_SPY_RINGING);
														break;
													case 2:
													case 3:
													case 4:
													case 5:
														Spy_SS1ToStep(pCh, S_SPY_STANDBY);
														break;
													default:
														Spy_DVShowSS1OnEventError(pCh, wEvent);
														Spy_SS1ToStep(pCh, S_SPY_STANDBY);
														break;
													}
												}
											}
											
											bNeedAnaPhoNum = TRUE;
											
											Spy_SS1SetRcvR2Switch(pCh, pPartnerCh, FALSE);
											break;
											
										default:
											Spy_DVShowSS1OnEventError(pCh, wEvent);
											Spy_SS1ToStep(pCh, S_SPY_STANDBY);
											break;
        }
		
        break;
	case E_SPY_TIMER:    //事件处理：8MS事件
		break;
    case E_SPY_CICPCMSYN_OK:  //事件处理：电路同步建立
		
        switch (pCallOp->wCallStep)
        {
        case S_SPY_SS1RESET:
            Spy_SS1ToStep(pCh, S_SPY_STANDBY);
            break;
			
        default:
            break;
        }
		
        Spy_DVShowSS1OnEventError(pCh, wEvent);
        pSs1SpyOp->btRxCAS = 0x88;
        pSs1SpyOp->btRxR2  = 0;
        pSs1SpyOp->btSigKD = 0;
        break;
		
		case E_SPY_CICPCMSYN_LOS:  //事件处理：电路失步
			
			switch (pCallOp->wCallStep)
			{
			case S_SPY_SS1RESET:
				break;
			case S_SPY_STANDBY:
			case S_SPY_SS1WAITBWDACK:
			case S_SPY_RINGING:
				Spy_SS1ToStep(pCh, S_SPY_SS1RESET);
				break;
			case S_SPY_RCVPHONUM:
			case S_SPY_SS1WAITKB:
				Spy_SS1ToStep(pCh, S_SPY_SS1RESET);
				Spy_SS1SetRcvR2Switch(pCh, pPartnerCh, FALSE);
				bNeedAnaPhoNum     = TRUE;
				break;
			case S_SPY_TALKING:
				Spy_SS1ToStep(pCh, S_SPY_SS1RESET);
				Spy_SS1SetRcvDtmfSwitch(pCh, pPartnerCh, FALSE);
				Spy_SS1SetToneAnalyzeSwitch(pCh, pPartnerCh, FALSE);
				break;
			default:
				Spy_DVShowSS1OnEventError(pCh, wEvent);
				Spy_SS1ToStep(pCh, S_SPY_SS1RESET);
				break;
			}
			
			switch (pPartnerCallOp->wCallStep)
			{
			case S_SPY_SS1RESET:
				break;
			case S_SPY_STANDBY:
				break;
			case S_SPY_SS1WAITBWDACK:
				Spy_SS1ToStep(pPartnerCh, S_SPY_STANDBY);
				break;
			case S_SPY_RCVPHONUM:
				Spy_SS1ToStep(pPartnerCh, S_SPY_STANDBY);
				Spy_SS1SetRcvR2Switch(pCh, pPartnerCh, FALSE);
				bNeedAnaPhoNum     = TRUE;
				break;
			case S_SPY_SS1WAITKB:
				Spy_SS1ToStep(pPartnerCh, S_SPY_STANDBY);
				Spy_SS1SetRcvR2Switch(pCh, pPartnerCh, FALSE);
				bNeedAnaPhoNum = TRUE;
				break;
			case S_SPY_RINGING:
				Spy_SS1ToStep(pPartnerCh, S_SPY_STANDBY);
				break;
			case S_SPY_TALKING:
				Spy_SS1ToStep(pPartnerCh, S_SPY_STANDBY);
				Spy_SS1SetRcvDtmfSwitch(pCh, pPartnerCh, FALSE);
				Spy_SS1SetToneAnalyzeSwitch(pCh, pPartnerCh, FALSE);
				break;
			default:
				Spy_DVShowSS1OnEventError(pCh, wEvent);
				Spy_SS1ToStep(pPartnerCh, S_SPY_STANDBY);
				break;
			}
//			Spy_SS1ToStep(pCh, S_CALL_UNAVAILABLE);			//add for sc4323, 2010-7-20
			pSs1SpyOp->btRxCAS = 0x88;
			
			pSs1SpyOp->btRxR2  = 0;
			pSs1SpyOp->btSigKD = 0;
			pPartnerSs1SpyOp->btRxCAS = 0x88;
			pPartnerSs1SpyOp->btRxR2  = 0;
			pPartnerSs1SpyOp->btSigKD = 0;
			break;
			
			default:
				Spy_DVShowSS1OnEventError(pCh, wEvent);
				break;
    }
	
    if (bNeedAnaPhoNum)
    {
        ucNumAnaResult = Spy_SS1PhoNumAnalyze(pCh, pPartnerCh, pcCallingPhoNum, &nCallingNumLen, pcCalledPhoNum, &nCalledNumLen);
		
        strcpy(pCh->CallOp.szRxCallerIdBuf, pcCallingPhoNum);
        pCh->CallOp.nRxCallerIdLen = nCallingNumLen;
        strcpy(pCh->CallOp.pcRxPhoNumBuf, pcCalledPhoNum);
        pCh->CallOp.nRxPhoNumPos = nCalledNumLen;
		
        strcpy(pPartnerCh->CallOp.szRxCallerIdBuf, pcCallingPhoNum);
        pPartnerCh->CallOp.nRxCallerIdLen = nCallingNumLen;
        strcpy(pPartnerCh->CallOp.pcRxPhoNumBuf, pcCalledPhoNum);
        pPartnerCh->CallOp.nRxPhoNumPos = nCalledNumLen;
		
        if (ucNumAnaResult == 1) //接收号码完整
        {
            pCh->CallOp.bPhoNumIntegrity = TRUE;
            pPartnerCh->CallOp.bPhoNumIntegrity = TRUE;
        }
        else      //接收号码不完整
        {
            pCh->CallOp.bPhoNumIntegrity = FALSE;
            pPartnerCh->CallOp.bPhoNumIntegrity = FALSE;
        }
    }
	
    //+++start+++ added by cxq for E_CHG_SpyState事件, 2005.11.17
    if (NO_EVENT != nEventWorkMode)//added by cxq for Pci高阻复接卡和其它卡共存时，复接卡不是Id=0，则Test无法启动, 2006.10.24
    {
        for (i = 0; i < SpyInfo.nMaxSpyCIC; i++)
        {
            nSpyCic = pAppSpyCIC[i].nSpyCic;
            nSpyPcm = pAppSpyCIC[i].nSpyPcm;
            pS = &pSpyPCMInfo[nSpyPcm];
            pCic = &pS->SpyCICInfo[nSpyCic];
			
            if (pCic->wCICType == SPY_SS1)
            {
                nCicState = Spy_GetState(i);
				
                if (pCic->nCicState != nCicState)
                {
                    dw = pCic->nCicState;
                    dw <<= 16;
                    dw |= nCicState;
					
                    pCic->nCicState = nCicState;
                    EventFilter(E_CHG_SpyState, i, dw);
                }
            }
        }
    }
	
    //+++ end +++ added by cxq for E_CHG_SpyState事件, 2005.11.17
	pCh->BargeInOp.bIsNoSound=FALSE;  
	pCh->BargeInOp.dwNoSoundCnt=0L;
    return TRUE;
}

//+++start+++ added by fw for SC-4588, 2010.6.7

// [11:54:55:437]   ch=47	CAS=f 主叫摘机
// 11:54:56.643 dt出现时间       接收主叫(dtmf在主叫方出现，发给交换机，被叫方开始有肚肚的振林音)
// [11:55:00:281]   ch=23	CAS=f 被叫摘机
// 11:55:00.743 dt结束+回铃时间  
// [11:55:10:843]   ch=47	CAS=0 主叫挂机
// [11:55:11:328]   ch=23	CAS=0 被叫挂机
//此模式下无R1信令，用dtmf传送主叫
void Spy_SS1OnEvent_EMWINK(WORD wEvent, PCH_INFO pCh, PCH_INFO pPartnerCh)
{
    PCALL_OP	pCallOp;
    PCALL_OP	pPartnerCallOp;
	PSS1SPY_OP pSs1SpyOp;
	PSS1SPY_OP pPartnerSs1SpyOp;

    pCallOp           = &pCh->CallOp;
    pSs1SpyOp    = &pCh->Ss1SpyOp;

    pPartnerCallOp   = &pPartnerCh->CallOp;
    pPartnerSs1SpyOp  = &pPartnerCh->Ss1SpyOp;

    //+++start+++ added by cxq for E_CHG_SpyState事件, 2005.11.17
    int i;
    int nSpyCic, nSpyPcm, nCicState;
    PSPYCICINFO pCic = NULL;
    PSPYPCMINFO pS = NULL;
    DWORD dw;
    //+++ end +++ added by cxq for E_CHG_SpyState事件, 2005.11.17

    switch (wEvent)
    {
    case E_SPY_SELF_CAS00:   //事件处理：pCh的信令CAS00

		if (pSs1SpyOp->nCaller == 0)
		{
			switch (pCallOp->wCallStep)
			{
			case S_SPY_SS1RESET:
				break;
			case S_SPY_STANDBY:
				break;
			case S_SPY_RCVPHONUM:
			case S_SPY_TALKING:
				Spy_SS1ToStep(pCh, S_SPY_STANDBY);
				break;
			default:
				break;
			}
		}
		else if (pSs1SpyOp->nCaller == 1) //主叫挂机
		{
			switch (pCallOp->wCallStep)
			{
			case S_SPY_SS1RESET:
				break;
			case S_SPY_STANDBY:
				break;
			case S_SPY_RCVPHONUM:
			case S_SPY_TALKING:
				Spy_SS1ToStep(pCh, S_SPY_STANDBY);	
				Spy_SS1ToStep(pPartnerCh, S_SPY_STANDBY);	
				pSs1SpyOp->nCaller=0;
				pPartnerSs1SpyOp->nCaller=0;
				pSs1SpyOp->bEnRxDTMF=FALSE;	//禁止接收DTMF主叫
				pPartnerSs1SpyOp->bEnRxDTMF=FALSE;	//禁止接收DTMF主叫
				EnableRxDtmf(pCh, FALSE);
				EnableRxDtmf(pPartnerCh, FALSE);

				pCallOp->nRxCallerIdLen   = 0; //开始新的监控，将上次主、被叫号码清除
				pCallOp->nRxPhoNumPos   = 0;
				pPartnerCallOp->nRxCallerIdLen = 0;
				pPartnerCallOp->nRxPhoNumPos = 0;

				break;
			default:
				break;
			}
		}


        break;

    case E_SPY_SELF_CAS01:   //事件处理：pCh的信令CAS01

        switch (pCallOp->wCallStep)
        {
        case S_SPY_SS1RESET:
        case S_SPY_STANDBY:
            break;
        default:
            break;
        }
        break;

    case E_SPY_SELF_CAS10:   //事件处理：pCh的信令CAS10

        switch (pCallOp->wCallStep)
        {
        case S_SPY_SS1RESET:
        case S_SPY_STANDBY:
            break;
        default:
            break;
        }
        break;

    case E_SPY_SELF_CAS11:   //事件处理：pCh的信令CAS11

		if (pSs1SpyOp->nCaller == 0)
		{
			switch (pCallOp->wCallStep)
			{
			case S_SPY_SS1RESET:
				break;
			case S_SPY_STANDBY:	
				pSs1SpyOp->nCaller=1;			////自己为主叫
				pPartnerSs1SpyOp->nCaller=2;	//另外一方为被叫
				pSs1SpyOp->bEnRxDTMF=TRUE;	//允许接收DTMF主叫
				pPartnerSs1SpyOp->bEnRxDTMF=TRUE;
//				DbgPrint("to rcv dtmf caller");
				Spy_SS1ToStep(pCh, S_SPY_RCVPHONUM);	//进入收号状态
				EnableRxDtmf(pCh, TRUE);
				EnableRxDtmf(pPartnerCh, TRUE);

				pCallOp->nRxCallerIdLen   = 0; //开始新的监控，将上次主、被叫号码清除
				pCallOp->nRxPhoNumPos   = 0;
				pPartnerCallOp->nRxCallerIdLen = 0;
				pPartnerCallOp->nRxPhoNumPos = 0;
				ClearRxDtmfBuf(pCh);
				ClearRxDtmfBuf(pPartnerCh);
				break;
			case S_SPY_TALKING:
				break;
			default:
				break;
			}
		}
      break;

    case E_SPY_OTHER_CAS00:   //事件处理：pPartnerCh的信令CAS00

		if (pSs1SpyOp->nCaller == 1)
		{
			switch (pCallOp->wCallStep)
			{
			case S_SPY_SS1RESET:
			case S_SPY_STANDBY:
				break;
			case S_SPY_RBSWAITACK:
				break;
			case S_SPY_RBSSENDACK:
				break;
			case S_SPY_RCVPHONUM:
				break;
			case S_SPY_TALKING:
				break;
			default:
				break;
			}
		}
        break;

    case E_SPY_OTHER_CAS01:   //事件处理：pPartnerCh的信令CAS01

        switch (pCallOp->wCallStep)
        {
        case S_SPY_SS1RESET:
        case S_SPY_STANDBY:
            break;

        default:
            break;
        }
        break;

    case E_SPY_OTHER_CAS10:   //事件处理：pPartnerCh的信令CAS10

        switch (pCallOp->wCallStep)
        {
        case S_SPY_SS1RESET:
        case S_SPY_STANDBY:
            break;

        default:
            break;
        }
        break;

    case E_SPY_OTHER_CAS11:   //事件处理：pPartnerCh的信令CAS11

		if (pSs1SpyOp->nCaller == 1)	//主叫方收到对方应答，即被叫摘机应答，进入通话
		{
			switch (pCallOp->wCallStep)
			{
			case S_SPY_SS1RESET:
				break;
			case S_SPY_STANDBY:
				break;
			case S_SPY_RCVPHONUM:
				pSs1SpyOp->bEnRxDTMF=FALSE;	//禁止接收DTMF主叫
				pPartnerSs1SpyOp->bEnRxDTMF=FALSE;	//禁止接收DTMF主叫
				Spy_SS1ToStep(pCh, S_SPY_TALKING);	//进入通话状态
				EnableRxDtmf(pCh, TRUE);
				EnableRxDtmf(pPartnerCh, TRUE);
				break;
			case S_SPY_TALKING:
				break;
			default:
				break;
			}
		}
		break;

	case E_SPY_RCV_DTMF:
//		DbgPrint("pch=%d,rcv dtmf=%d,s=%d",pCh->nAppCh,pSs1SpyOp->btRxR1,pCallOp->wCallStep);
		if (pCallOp->wCallStep == S_SPY_RCVPHONUM)			//第一阶段,被叫号码,无主叫号码!
		{
			if (pCallOp->nRxPhoNumPos < RxPhoNumBUFSIZE)
			{
				pCallOp->pcRxPhoNumBuf[pCallOp->nRxPhoNumPos++]=pSs1SpyOp->btRxR1;
			}

			//复制一份到patenerop
			if (pPartnerCallOp->nRxPhoNumPos < RxPhoNumBUFSIZE)
			{
				pPartnerCallOp->pcRxPhoNumBuf[pPartnerCallOp->nRxPhoNumPos++]=pSs1SpyOp->btRxR1;
			}
		}
		break;

    case E_SPY_CICPCMSYN_OK:  //事件处理：电路同步建立

        pSs1SpyOp->btRxCAS = 0x00;

        switch (pCallOp->wCallStep)
        {
        case S_SPY_SS1RESET:
            Spy_SS1ToStep(pCh, S_SPY_STANDBY);
			pSs1SpyOp->nCaller=0;
			pPartnerSs1SpyOp->nCaller=0;
            break;
			
        default:
            break;
        }
		
		break;
		case E_SPY_CICPCMSYN_LOS:  //事件处理：电路失步
            Spy_SS1ToStep(pCh, S_SPY_SS1RESET);
			break;
		default:
			break;
    }


    //+++start+++ added by cxq for E_CHG_SpyState事件, 2005.11.17
    if (NO_EVENT != nEventWorkMode)//added by cxq for Pci高阻复接卡和其它卡共存时，复接卡不是Id=0，则Test无法启动, 2006.10.24
    {
        for (i = 0; i < SpyInfo.nMaxSpyCIC; i++)
        {
            nSpyCic = pAppSpyCIC[i].nSpyCic;
            nSpyPcm = pAppSpyCIC[i].nSpyPcm;
            pS = &pSpyPCMInfo[nSpyPcm];
            pCic = &pS->SpyCICInfo[nSpyCic];

            if (pCic->wCICType == SPY_SS1)
            {
                nCicState = Spy_GetState(i);

                if (pCic->nCicState != nCicState)
                {
                    dw = pCic->nCicState;
                    dw <<= 16;
                    dw |= nCicState;

                    pCic->nCicState = nCicState;
                    EventFilter(E_CHG_SpyState, i, dw);
                }
            }
        }
    }

    //+++ end +++ added by cxq for E_CHG_SpyState事件, 2005.11.17

}


// cas流程分析:
// 1.a主叫方0->f 表示准备发起呼叫
// 2.b被叫方0->f 表示应答呼叫
// 3.b被叫方f->0 表示主叫方可以开始传送r1 (主叫)
// 4.b被叫方0->f 表示结束接收主叫 可以先忽略
// 5.b被叫方f->0 表示主叫方可以再次传送r1 (被叫)
// talking?
// 6.a主叫方f->0表示空闲

void Spy_SS1OnEvent_EM(WORD wEvent, PCH_INFO pCh, PCH_INFO pPartnerCh)
{
    PCALL_OP	pCallOp;
    PCALL_OP	pPartnerCallOp;
	PSS1SPY_OP pSs1SpyOp;
	PSS1SPY_OP pPartnerSs1SpyOp;

    pCallOp           = &pCh->CallOp;
    pSs1SpyOp    = &pCh->Ss1SpyOp;

    pPartnerCallOp   = &pPartnerCh->CallOp;
    pPartnerSs1SpyOp  = &pPartnerCh->Ss1SpyOp;

    //+++start+++ added by cxq for E_CHG_SpyState事件, 2005.11.17
    int i;
    int nSpyCic, nSpyPcm, nCicState;
    PSPYCICINFO pCic = NULL;
    PSPYPCMINFO pS = NULL;
    DWORD dw;
    //+++ end +++ added by cxq for E_CHG_SpyState事件, 2005.11.17

    switch (wEvent)
    {
    case E_SPY_SELF_CAS00:   //事件处理：pCh的信令CAS00

		if (pSs1SpyOp->nCaller == 0)
		{
			switch (pCallOp->wCallStep)
			{
			case S_SPY_SS1RESET:
				break;
			case S_SPY_STANDBY:
				break;
			case S_SPY_RCVPHONUM:
			case S_SPY_TALKING:
				Spy_SS1ToStep(pCh, S_SPY_STANDBY);	
				Spy_SS1SetRcvR1Switch(pCh,FALSE);	//关闭R1接收开关
				EnableRxDtmf(pCh, FALSE);
				EnableRxDtmf(pPartnerCh, FALSE);
				break;
			default:
				break;
			}
		}
		else if (pSs1SpyOp->nCaller == 1)
		{
			switch (pCallOp->wCallStep)
			{
			case S_SPY_SS1RESET:
				break;
			case S_SPY_STANDBY:
				break;
			case S_SPY_RBSWAITACK:
			case S_SPY_RBSSENDACK:
			case S_SPY_RCVPHONUM:
			case S_SPY_TALKING:
				Spy_SS1ToStep(pCh, S_SPY_STANDBY);	
				Spy_SS1ToStep(pPartnerCh, S_SPY_STANDBY);	
				Spy_SS1SetRcvR1Switch(pCh,FALSE);	//主叫挂机关闭R1接收开关
				pSs1SpyOp->nCaller=0;
				pPartnerSs1SpyOp->nCaller=0;
				EnableRxDtmf(pCh, FALSE);
				EnableRxDtmf(pPartnerCh, FALSE);
				break;
			default:
				break;
			}
		}


        break;

    case E_SPY_SELF_CAS01:   //事件处理：pCh的信令CAS01

        switch (pCallOp->wCallStep)
        {
        case S_SPY_SS1RESET:
        case S_SPY_STANDBY:
            break;
        default:
            break;
        }
        break;

    case E_SPY_SELF_CAS10:   //事件处理：pCh的信令CAS10

        switch (pCallOp->wCallStep)
        {
        case S_SPY_SS1RESET:
        case S_SPY_STANDBY:
            break;
        default:
            break;
        }
        break;

    case E_SPY_SELF_CAS11:   //事件处理：pCh的信令CAS11

		if (pSs1SpyOp->nCaller == 0)
		{
			switch (pCallOp->wCallStep)
			{
			case S_SPY_SS1RESET:
				break;
			case S_SPY_STANDBY:	
				pSs1SpyOp->nCaller=1;			////自己为主叫
				pPartnerSs1SpyOp->nCaller=2;	//另外一方为被叫
				Spy_SS1ToStep(pCh, S_SPY_RBSWAITACK);	//等待被叫应答f
				pCallOp->nRxCallerIdLen   = 0; //开始新的监控，将上次主、被叫号码清除
				pCallOp->nRxPhoNumPos   = 0;
				pPartnerCallOp->nRxCallerIdLen = 0;
				pPartnerCallOp->nRxPhoNumPos = 0;
				ClearRxDtmfBuf(pCh);
				ClearRxDtmfBuf(pPartnerCh);
				break;
			case S_SPY_RBSSENDACK:
				break;
			case S_SPY_TALKING:
			case S_SPY_RBSWAITACK:
				break;
			default:
				break;
			}
			
		}
      break;

    case E_SPY_OTHER_CAS00:   //事件处理：pPartnerCh的信令CAS00

		if (pSs1SpyOp->nCaller == 1)
		{
			switch (pCallOp->wCallStep)
			{
			case S_SPY_SS1RESET:
			case S_SPY_STANDBY:
				break;
			case S_SPY_RBSWAITACK:
				break;
			case S_SPY_RBSSENDACK:	//被叫方回复0,进入收号状态
				Spy_SS1SetRcvR1Switch(pCh,TRUE);	//打开R1接收开关
				Spy_SS1ToStep(pCh, S_SPY_RCVPHONUM);	//主叫方进入收号阶段
				pSs1SpyOp->nR1RcvStep=0;	//第一阶段
				break;
			case S_SPY_RCVPHONUM:
				pSs1SpyOp->nR1RcvStep=1;	//再次收到0进入第二阶段收号
				break;
			case S_SPY_TALKING:
				break;
			default:
				break;
			}
		}
        break;

    case E_SPY_OTHER_CAS01:   //事件处理：pPartnerCh的信令CAS01

        switch (pCallOp->wCallStep)
        {
        case S_SPY_SS1RESET:
        case S_SPY_STANDBY:
            break;

        default:
            break;
        }
        break;

    case E_SPY_OTHER_CAS10:   //事件处理：pPartnerCh的信令CAS10

        switch (pCallOp->wCallStep)
        {
        case S_SPY_SS1RESET:
        case S_SPY_STANDBY:
            break;

        default:
            break;
        }
        break;

    case E_SPY_OTHER_CAS11:   //事件处理：pPartnerCh的信令CAS11

		if (pSs1SpyOp->nCaller == 1)	//被叫方应答
		{
			switch (pCallOp->wCallStep)
			{
			case S_SPY_SS1RESET:
				break;
			case S_SPY_STANDBY:
				break;
			case S_SPY_RBSWAITACK:
				Spy_SS1ToStep(pCh, S_SPY_RBSSENDACK);		//被叫方应答f
				break;
			case S_SPY_RCVPHONUM:
				break;
			case S_SPY_RBSSENDACK:
			case S_SPY_TALKING:
				break;
			default:
				break;
			}
		}
		break;

	case E_SPY_RCV_R1:
		if (pSs1SpyOp->nR1RcvStep == 0)			//第一阶段
		{

			if (pCallOp->nRxCallerIdLen < RxCallerIdBUFSIZE)
			{
				pCallOp->szRxCallerIdBuf[pCallOp->nRxCallerIdLen++]=pSs1SpyOp->btRxR1;
			}

			if (pPartnerCallOp->nRxCallerIdLen < RxCallerIdBUFSIZE)
			{
				pPartnerCallOp->szRxCallerIdBuf[pPartnerCallOp->nRxCallerIdLen++]=pSs1SpyOp->btRxR1;
			}
		}
		else if (pSs1SpyOp->nR1RcvStep == 1)	//第二阶段
		{
			if (pCallOp->nRxPhoNumPos < RxPhoNumBUFSIZE)
			{
				pCallOp->pcRxPhoNumBuf[pCallOp->nRxPhoNumPos++]=pSs1SpyOp->btRxR1;
			}

			if (pPartnerCallOp->nRxPhoNumPos < RxPhoNumBUFSIZE)
			{
				pPartnerCallOp->pcRxPhoNumBuf[pPartnerCallOp->nRxPhoNumPos++]=pSs1SpyOp->btRxR1;
			}

			if (pSs1SpyOp->btRxR1 == 'a')	//第二阶段收到结束符号，进入通话，关闭r1接收。
			{
				Spy_SS1ToStep(pCh, S_SPY_TALKING);
				Spy_SS1SetRcvR1Switch(pCh,FALSE);
				EnableRxDtmf(pCh, TRUE);
				EnableRxDtmf(pPartnerCh, TRUE);
			}
		}
		break;

    case E_SPY_CICPCMSYN_OK:  //事件处理：电路同步建立

        pSs1SpyOp->btRxCAS = 0x00;
        pSs1SpyOp->btRxR1  = 0;

        switch (pCallOp->wCallStep)
        {
        case S_SPY_SS1RESET:
            Spy_SS1ToStep(pCh, S_SPY_STANDBY);
            break;
			
        default:
            break;
        }
		
		break;
		case E_SPY_CICPCMSYN_LOS:  //事件处理：电路失步
            Spy_SS1ToStep(pCh, S_SPY_SS1RESET);
			break;
		default:
			break;
    }


    //+++start+++ added by cxq for E_CHG_SpyState事件, 2005.11.17
    if (NO_EVENT != nEventWorkMode)//added by cxq for Pci高阻复接卡和其它卡共存时，复接卡不是Id=0，则Test无法启动, 2006.10.24
    {
        for (i = 0; i < SpyInfo.nMaxSpyCIC; i++)
        {
            nSpyCic = pAppSpyCIC[i].nSpyCic;
            nSpyPcm = pAppSpyCIC[i].nSpyPcm;
            pS = &pSpyPCMInfo[nSpyPcm];
            pCic = &pS->SpyCICInfo[nSpyCic];

            if (pCic->wCICType == SPY_SS1)
            {
                nCicState = Spy_GetState(i);

                if (pCic->nCicState != nCicState)
                {
                    dw = pCic->nCicState;
                    dw <<= 16;
                    dw |= nCicState;

                    pCic->nCicState = nCicState;
                    EventFilter(E_CHG_SpyState, i, dw);
                }
            }
        }
    }

    //+++ end +++ added by cxq for E_CHG_SpyState事件, 2005.11.17


}
//+++end+++ added by fw for SC-4588, 2010.6.7


//12-13 00:31:08.170 ch=0116 Event:         E_RCV_SPY_CAS(0x52) Ref:0x74 Param:0xf 主叫摘机
//12-13 00:31:08.280 ch=0092 Event:         E_RCV_SPY_CAS(0x52) Ref:0x5c Param:0xf 被叫应答
//12-13 00:31:08.505 ch=0092 Event:         E_RCV_SPY_CAS(0x52) Ref:0x5c Param:0x0 被叫准备收dtmf被叫
//12-13 00:31:10.225 ch=0092 Event:         E_RCV_SPY_CAS(0x52) Ref:0x5c Param:0xf 被叫进入通话
//12-13 00:31:16.348 ch=0116 Event:         E_RCV_SPY_CAS(0x52) Ref:0x74 Param:0x8 主叫挂机
//12-13 00:31:16.358 ch=0116 Event:         E_RCV_SPY_CAS(0x52) Ref:0x74 Param:0x0 主叫挂机
//12-13 00:31:16.558 ch=0092 Event:         E_RCV_SPY_CAS(0x52) Ref:0x5c Param:0x0 被叫挂机
//此模式下无R1信令，用dtmf传送被叫
void Spy_SS1OnEvent_EM2(WORD wEvent, PCH_INFO pCh, PCH_INFO pPartnerCh)
{
    PCALL_OP	pCallOp;
    PCALL_OP	pPartnerCallOp;
	PSS1SPY_OP pSs1SpyOp;
	PSS1SPY_OP pPartnerSs1SpyOp;

    pCallOp           = &pCh->CallOp;
    pSs1SpyOp    = &pCh->Ss1SpyOp;

    pPartnerCallOp   = &pPartnerCh->CallOp;
    pPartnerSs1SpyOp  = &pPartnerCh->Ss1SpyOp;

    //+++start+++ added by cxq for E_CHG_SpyState事件, 2005.11.17
    int i;
    int nSpyCic, nSpyPcm, nCicState;
    PSPYCICINFO pCic = NULL;
    PSPYPCMINFO pS = NULL;
    DWORD dw;
    //+++ end +++ added by cxq for E_CHG_SpyState事件, 2005.11.17

    switch (wEvent)
    {
    case E_SPY_SELF_CAS00:   //事件处理：pCh的信令CAS00

		if (pSs1SpyOp->nCaller == 0)
		{
			switch (pCallOp->wCallStep)
			{
			case S_SPY_SS1RESET:
				break;
			case S_SPY_STANDBY:
				break;
			case S_SPY_RCVPHONUM:
				break;
			case S_SPY_TALKING:
				Spy_SS1ToStep(pCh, S_SPY_STANDBY);
				break;
			default:
				break;
			}
		}
		else if (pSs1SpyOp->nCaller == 1) //主叫挂机
		{
			switch (pCallOp->wCallStep)
			{
			case S_SPY_SS1RESET:
				break;
			case S_SPY_STANDBY:
				break;
			case S_SPY_RBSWAITACK:
			case S_SPY_RBSSENDACK:
			case S_SPY_RCVPHONUM:
			case S_SPY_TALKING:
				Spy_SS1ToStep(pCh, S_SPY_STANDBY);	
				Spy_SS1ToStep(pPartnerCh, S_SPY_STANDBY);	
				pSs1SpyOp->nCaller=0;
				pPartnerSs1SpyOp->nCaller=0;
				pSs1SpyOp->bEnRxDTMF=FALSE;	//禁止接收DTMF主叫
				pPartnerSs1SpyOp->bEnRxDTMF=FALSE;	//禁止接收DTMF主叫
				EnableRxDtmf(pCh, FALSE);
				EnableRxDtmf(pPartnerCh, FALSE);

				pCallOp->nRxCallerIdLen   = 0; //开始新的监控，将上次主、被叫号码清除
				pCallOp->nRxPhoNumPos   = 0;
				pPartnerCallOp->nRxCallerIdLen = 0;
				pPartnerCallOp->nRxPhoNumPos = 0;

				break;
			default:
				break;
			}
		}


        break;

    case E_SPY_SELF_CAS01:   //事件处理：pCh的信令CAS01

        switch (pCallOp->wCallStep)
        {
        case S_SPY_SS1RESET:
        case S_SPY_STANDBY:
            break;
        default:
            break;
        }
        break;

    case E_SPY_SELF_CAS10:   //事件处理：pCh的信令CAS10

        switch (pCallOp->wCallStep)
        {
        case S_SPY_SS1RESET:
        case S_SPY_STANDBY:
            break;
        default:
            break;
        }
        break;

    case E_SPY_SELF_CAS11:   //事件处理：pCh的信令CAS11

		if (pSs1SpyOp->nCaller == 0)
		{
			switch (pCallOp->wCallStep)
			{
			case S_SPY_SS1RESET:
				break;
			case S_SPY_STANDBY:	
				pSs1SpyOp->nCaller=1;			////自己为主叫
				pPartnerSs1SpyOp->nCaller=2;	//另外一方为被叫
				Spy_SS1ToStep(pCh, S_SPY_RBSWAITACK);	//等待被叫应答收号

				pCallOp->nRxCallerIdLen   = 0; //开始新的监控，将上次主、被叫号码清除
				pCallOp->nRxPhoNumPos   = 0;
				pPartnerCallOp->nRxCallerIdLen = 0;
				pPartnerCallOp->nRxPhoNumPos = 0;
				ClearRxDtmfBuf(pCh);
				ClearRxDtmfBuf(pPartnerCh);
				break;
			case S_SPY_TALKING:
				break;
			default:
				break;
			}
		}
      break;

    case E_SPY_OTHER_CAS00:   //事件处理：pPartnerCh的信令CAS00

		if (pSs1SpyOp->nCaller == 1)
		{
			switch (pCallOp->wCallStep)
			{
			case S_SPY_SS1RESET:
			case S_SPY_STANDBY:
				break;
			case S_SPY_RBSWAITACK:
				break;
			case S_SPY_RBSSENDACK:
				pSs1SpyOp->bEnRxDTMF=TRUE;	//允许接收DTMF主叫
				pPartnerSs1SpyOp->bEnRxDTMF=TRUE;
				Spy_SS1ToStep(pCh, S_SPY_RCVPHONUM);	//进入收号状态
				EnableRxDtmf(pCh, TRUE);
				EnableRxDtmf(pPartnerCh, TRUE);
				break;
			case S_SPY_RCVPHONUM:
				break;
			case S_SPY_TALKING:
				break;
			default:
				break;
			}
		}
        break;

    case E_SPY_OTHER_CAS01:   //事件处理：pPartnerCh的信令CAS01

        switch (pCallOp->wCallStep)
        {
        case S_SPY_SS1RESET:
        case S_SPY_STANDBY:
            break;

        default:
            break;
        }
        break;

    case E_SPY_OTHER_CAS10:   //事件处理：pPartnerCh的信令CAS10

        switch (pCallOp->wCallStep)
        {
        case S_SPY_SS1RESET:
        case S_SPY_STANDBY:
            break;

        default:
            break;
        }
        break;

    case E_SPY_OTHER_CAS11:   //事件处理：pPartnerCh的信令CAS11

		if (pSs1SpyOp->nCaller == 1)	//主叫方收到对方应答，被叫准备进入收号阶段
		{
			switch (pCallOp->wCallStep)
			{
			case S_SPY_SS1RESET:
				break;
			case S_SPY_STANDBY:
				break;
			case S_SPY_RBSWAITACK:
				Spy_SS1ToStep(pCh,S_SPY_RBSSENDACK);	//回复应答
				break;
			case S_SPY_RCVPHONUM:
				pSs1SpyOp->bEnRxDTMF=FALSE;	//禁止接收DTMF主叫
				pPartnerSs1SpyOp->bEnRxDTMF=FALSE;	//禁止接收DTMF主叫
				Spy_SS1ToStep(pCh, S_SPY_TALKING);	//进入通话状态
				EnableRxDtmf(pCh, TRUE);
				EnableRxDtmf(pPartnerCh, TRUE);
				break;
			case S_SPY_TALKING:
				break;
			default:
				break;
			}
		}
		break;

	case E_SPY_RCV_DTMF:
//		DbgPrint("pch=%d,rcv dtmf=%d,s=%d",pCh->nAppCh,pSs1SpyOp->btRxR1,pCallOp->wCallStep);
		if (pCallOp->wCallStep == S_SPY_RCVPHONUM)			//第一阶段,被叫号码,无主叫号码!
		{
			if (pCallOp->nRxPhoNumPos < RxPhoNumBUFSIZE)
			{
				pCallOp->pcRxPhoNumBuf[pCallOp->nRxPhoNumPos++]=pSs1SpyOp->btRxR1;
			}

			//复制一份到patenerop
			if (pPartnerCallOp->nRxPhoNumPos < RxPhoNumBUFSIZE)
			{
				pPartnerCallOp->pcRxPhoNumBuf[pPartnerCallOp->nRxPhoNumPos++]=pSs1SpyOp->btRxR1;
			}
		}
		break;

    case E_SPY_CICPCMSYN_OK:  //事件处理：电路同步建立

        pSs1SpyOp->btRxCAS = 0x00;

        switch (pCallOp->wCallStep)
        {
        case S_SPY_SS1RESET:
            Spy_SS1ToStep(pCh, S_SPY_STANDBY);
			pSs1SpyOp->nCaller=0;
			pPartnerSs1SpyOp->nCaller=0;
            break;
			
        default:
            break;
        }
		
		break;
		case E_SPY_CICPCMSYN_LOS:  //事件处理：电路失步
            Spy_SS1ToStep(pCh, S_SPY_SS1RESET);
			break;
		default:
			break;
    }


    //+++start+++ added by cxq for E_CHG_SpyState事件, 2005.11.17
    if (NO_EVENT != nEventWorkMode)//added by cxq for Pci高阻复接卡和其它卡共存时，复接卡不是Id=0，则Test无法启动, 2006.10.24
    {
        for (i = 0; i < SpyInfo.nMaxSpyCIC; i++)
        {
            nSpyCic = pAppSpyCIC[i].nSpyCic;
            nSpyPcm = pAppSpyCIC[i].nSpyPcm;
            pS = &pSpyPCMInfo[nSpyPcm];
            pCic = &pS->SpyCICInfo[nSpyCic];

            if (pCic->wCICType == SPY_SS1)
            {
                nCicState = Spy_GetState(i);

                if (pCic->nCicState != nCicState)
                {
                    dw = pCic->nCicState;
                    dw <<= 16;
                    dw |= nCicState;

                    pCic->nCicState = nCicState;
                    EventFilter(E_CHG_SpyState, i, dw);
                }
            }
        }
    }

    //+++ end +++ added by cxq for E_CHG_SpyState事件, 2005.11.17

}


//***************************************************************************
//NOTE:收集R2
//***************************************************************************
BOOL Spy_SS1OnRcvR2(PCH_INFO pCh, PUCHAR pucData, int nLen)
{
    PSS1SPY_OP  pSs1SpyOp;
    PSS1_SPY_R2 pSs1SpyR2;
    pSs1SpyOp = &(pCh->Ss1SpyOp);
    pSs1SpyR2 = pSs1SpyOp->pSs1SpyR2;
	
    if (pSs1SpyOp->nRcvSs1SpyR2Cnt >= (RcvSs1SpyR2BUFSIZE - 1))
    {
        return FALSE; //数组越界
    }
	
    pSs1SpyR2[(pSs1SpyOp->nRcvSs1SpyR2Cnt)++] = *((PSS1_SPY_R2)pucData); //没有指针成员的结构对象复制
	
    return TRUE;
}

//****************************************************************************
//输入参数：
// pFirstCh        : 链路之通道一
//  pSecondCh       : 链路之通道二
//  pcCallingPhoNum : 存贮主叫号码的指针
//  pnCallingNumLen : 存贮主叫号码长度的指针
//  pcCalledPhoNum  : 存贮被叫号码的指针
//  pnCalledNumLen  : 存贮被叫号码长度的指针
//功能描述     : 分析接收到的R2，从中提取被叫号码、主叫号码
//RETURN:
// 0             : 分析对象异常，返回主叫、被叫号码为空，主叫、被叫号码长度为0
// 1               : 分析过程正常，返回号码完整
//  2    : 分析过程异常，返回号码不完整
//****************************************************************************
UCHAR Spy_SS1PhoNumAnalyze(PCH_INFO pFirstCh, PCH_INFO pSecondCh, char* pcCallingPhoNum, int* pnCallingNumLen, char* pcCalledPhoNum, int* pnCalledNumLen)
{
    PSS1SPY_OP pFwdSs1SpyOp;
    PSS1SPY_OP pBwdSs1SpyOp;
	
    PSS1_SPY_R2 pFwdSs1SpyR2;
    PSS1_SPY_R2 pBwdSs1SpyR2;
    PSS1_SPY_R2 pSs1SpyR2;
	
    UCHAR  ucFwdCursor;
    UCHAR  ucBwdCursor;
    UCHAR  ucTempCursor;
    UCHAR  ucPrevBwdR2;
	
    BOOL  bIsCallingNum;
    BOOL  bNeedQuery;
    BOOL  bStopAnalyse;
    BOOL  bAppearA3;  //分析过程中的记录，便于分析号码的完整性、可信度
    BOOL  bAbnormal;
	
    int   nCallingNumLen;
    int   nCalledNumLen;
	
    pFwdSs1SpyOp = &(pFirstCh->Ss1SpyOp);
    pSs1SpyR2 = pFwdSs1SpyOp->pSs1SpyR2;
	
    if (pSs1SpyR2[0].ucOrient == 0)
    {
        pFwdSs1SpyOp = &(pFirstCh->Ss1SpyOp);
        pBwdSs1SpyOp = &(pSecondCh->Ss1SpyOp);
    }
    else if (pSs1SpyR2[0].ucOrient == 1)
    {
        pFwdSs1SpyOp = &(pSecondCh->Ss1SpyOp);
        pBwdSs1SpyOp = &(pFirstCh->Ss1SpyOp);
    }
    else  //方向异常，不做分析
    {
        *pnCallingNumLen = 0;
        *pnCalledNumLen  = 0;
        pcCallingPhoNum[*pnCallingNumLen] = '\0';
        pcCalledPhoNum[*pnCalledNumLen]   = '\0';
        return 0;
    }
	
    pFwdSs1SpyR2 = pFwdSs1SpyOp->pSs1SpyR2;   //前向R2
	
    pBwdSs1SpyR2 = pBwdSs1SpyOp->pSs1SpyR2;   //后向R2
	
    nCallingNumLen = 0;
    nCalledNumLen  = 0;
	
    ucFwdCursor    = 0;
    ucBwdCursor    = 0;
    ucPrevBwdR2    = 1;
	
    bIsCallingNum  = FALSE;
    bNeedQuery    = FALSE;
    bStopAnalyse   = FALSE;
    bAppearA3    = FALSE;
    bAbnormal    = FALSE;
	
    while ((ucFwdCursor < pFwdSs1SpyOp->nRcvSs1SpyR2Cnt) && (ucBwdCursor < pBwdSs1SpyOp->nRcvSs1SpyR2Cnt) && (!bStopAnalyse))
    {
        if (bNeedQuery)
        {
            for (ucTempCursor = 0; ucTempCursor < pFwdSs1SpyOp->nRcvSs1SpyR2Cnt; ucTempCursor++)
            {
                if ((pFwdSs1SpyR2[ucTempCursor].dwStartIntCnt <= pBwdSs1SpyR2[ucBwdCursor].dwStartIntCnt)
					&& ((pFwdSs1SpyR2[ucTempCursor].dwStartIntCnt + pFwdSs1SpyR2[ucTempCursor].dwKeepIntCnt) <= (pBwdSs1SpyR2[ucBwdCursor].dwStartIntCnt + pBwdSs1SpyR2[ucBwdCursor].dwKeepIntCnt))
					&& (pBwdSs1SpyR2[ucBwdCursor].dwStartIntCnt <= (pFwdSs1SpyR2[ucTempCursor].dwStartIntCnt + pFwdSs1SpyR2[ucTempCursor].dwKeepIntCnt)))
                {
                    ucFwdCursor = ucTempCursor;
                    bNeedQuery  = FALSE;
                    break;
                }
            }
			
            if (bNeedQuery) //查找失败,对后向R2进行处理(失败的过程中也会有有意义的后向R2存在),前向R2不合理(丢弃).
            {
                ucPrevBwdR2 = pBwdSs1SpyR2[ucBwdCursor].ucValue;
				
				if ((ucPrevBwdR2 == SS1Cfg.group_a_network_congestion) || 
					(ucPrevBwdR2 == SS1Cfg.group_a_unassigned_number) ||
					(ucPrevBwdR2 == SS1Cfg.group_a_switch_to_group_ii) ||
					(ucPrevBwdR2 == SS1Cfg.group_a_immediate_connect)
					)
                {
                    bStopAnalyse = TRUE;
					
                    if (ucPrevBwdR2 == SS1Cfg.group_a_switch_to_group_ii)
                    {
                        bAppearA3 = TRUE;
                    }
                }
				else if (ucPrevBwdR2 == SS1Cfg.group_a_send_previous_DNIS_digit)
				{
					if (nCalledNumLen >= 1)
					{
						nCalledNumLen -= 1;
					}
				}
				else if (ucPrevBwdR2 == SS1Cfg.group_a_send_DNIS_digit_n_minus_2)
				{
					if (nCalledNumLen >= 2)
                    {
						nCalledNumLen -= 2;
                    }
				}
				else if (ucPrevBwdR2 == SS1Cfg.group_a_send_DNIS_digit_n_minus_3)
				{
					if (nCalledNumLen >= 3)
					{
						nCalledNumLen -= 3;
					}
				}
				else if (ucPrevBwdR2 == SS1Cfg.group_a_repeat_all_DNIS_digits)
				{
					nCalledNumLen = 0;
				}
				else if ((ucPrevBwdR2 == SS1Cfg.group_a_send_calling_party_category || ucPrevBwdR2 == SS1Cfg.group_a_send_calling_party_category) 
					&& bIsCallingNum == FALSE)
                {
					bIsCallingNum = TRUE;
				}
				
                ucBwdCursor += 1;
				
                bNeedQuery   = FALSE;
            }
			
            bAbnormal = TRUE;
        }
        else
        {
			if ((pFwdSs1SpyR2[ucFwdCursor].dwStartIntCnt <= pBwdSs1SpyR2[ucBwdCursor].dwStartIntCnt)
				&& ((pFwdSs1SpyR2[ucFwdCursor].dwStartIntCnt + pFwdSs1SpyR2[ucFwdCursor].dwKeepIntCnt) <= (pBwdSs1SpyR2[ucBwdCursor].dwStartIntCnt + pBwdSs1SpyR2[ucBwdCursor].dwKeepIntCnt))
				&& (pBwdSs1SpyR2[ucBwdCursor].dwStartIntCnt <= (pFwdSs1SpyR2[ucFwdCursor].dwStartIntCnt + pFwdSs1SpyR2[ucFwdCursor].dwKeepIntCnt)))
			{
				
				if (ucPrevBwdR2 == SS1Cfg.group_a_send_next_DNIS_digit ||
					ucPrevBwdR2 == SS1Cfg.group_a_send_next_ANI_digit ||
					ucPrevBwdR2 == SS1Cfg.group_a_send_calling_party_category)
				{
					if (bIsCallingNum == FALSE && ucPrevBwdR2 == SS1Cfg.group_a_send_calling_party_category)
						bIsCallingNum = TRUE;
					else 
					{
                        if (bIsCallingNum == TRUE)
                        {
							if (ucPrevBwdR2 == SS1Cfg.group_a_send_next_ANI_digit)
							{
								if (pFwdSs1SpyR2[ucFwdCursor].ucValue == 0x0f) //主叫号码发送完毕
								{
									bIsCallingNum = FALSE;
								}
								else
								{
									pcCallingPhoNum[nCallingNumLen] = (pFwdSs1SpyR2[ucFwdCursor].ucValue >= 10)
										? 0x30 : (0x30 + pFwdSs1SpyR2[ucFwdCursor].ucValue);
									nCallingNumLen += 1;
								}
							}
							//SS1Cfg.group_a_send_next_DNIS_digit == SS1Cfg.group_a_send_next_ANI_digit code can't go there.
							else if (ucPrevBwdR2 == SS1Cfg.group_a_send_next_DNIS_digit)
							{
								bIsCallingNum = FALSE;
								if (pFwdSs1SpyR2[ucFwdCursor].ucValue <= 10)
								{
									pcCalledPhoNum[nCalledNumLen]   = (pFwdSs1SpyR2[ucFwdCursor].ucValue == 10)
										? 0x30 : (0x30 + pFwdSs1SpyR2[ucFwdCursor].ucValue);
									nCalledNumLen  += 1;
								}
							}
						}
						else
						{
							if (pFwdSs1SpyR2[ucFwdCursor].ucValue <= 10)
							{
								pcCalledPhoNum[nCalledNumLen]   = (pFwdSs1SpyR2[ucFwdCursor].ucValue == 10)
									? 0x30 : (0x30 + pFwdSs1SpyR2[ucFwdCursor].ucValue);
								nCalledNumLen  += 1;
							}
                        }
					}
				}
				else if (ucPrevBwdR2 == SS1Cfg.group_a_send_previous_DNIS_digit ||
					ucPrevBwdR2 == SS1Cfg.group_a_send_DNIS_digit_n_minus_2 ||
					ucPrevBwdR2 == SS1Cfg.group_a_send_DNIS_digit_n_minus_3 ||
					ucPrevBwdR2 == SS1Cfg.group_a_repeat_all_DNIS_digits)
				{
					if (ucPrevBwdR2 == SS1Cfg.group_a_send_previous_DNIS_digit)
					{
                        if (nCalledNumLen >= 1)
                        {
                            nCalledNumLen -= 1;
                        }
					}
					else if (ucPrevBwdR2 == SS1Cfg.group_a_send_DNIS_digit_n_minus_2)
                    {
						if (nCalledNumLen >= 2)
                        {
							nCalledNumLen -= 2;
                        }
                    }
					else if (ucPrevBwdR2 == SS1Cfg.group_a_send_DNIS_digit_n_minus_3)
					{
						if (nCalledNumLen >= 3)
						{
							nCalledNumLen -= 3;
						}
					}
					else //(ucPrevBwdR2 == SS1Cfg.group_a_repeat_all_DNIS_digits).
					{
						nCalledNumLen = 0;
					}
					
					if (pFwdSs1SpyR2[ucFwdCursor].ucValue <= 10)
					{
						pcCalledPhoNum[nCalledNumLen]   = (pFwdSs1SpyR2[ucFwdCursor].ucValue == 10)
							? 0x30 : (0x30 + pFwdSs1SpyR2[ucFwdCursor].ucValue);
						nCalledNumLen  += 1;
					}
				}
				
				
				ucPrevBwdR2 = pBwdSs1SpyR2[ucBwdCursor].ucValue;
				
                if ((ucPrevBwdR2 == SS1Cfg.group_a_network_congestion) || 
					(ucPrevBwdR2 == SS1Cfg.group_a_unassigned_number) ||
					(ucPrevBwdR2 == SS1Cfg.group_a_switch_to_group_ii) ||
					(ucPrevBwdR2 == SS1Cfg.group_a_immediate_connect)
					)
				{
					bStopAnalyse = TRUE;
					
                    if (ucPrevBwdR2 == SS1Cfg.group_a_switch_to_group_ii)
					{
						bAppearA3 = TRUE;
					}
				}
				
				ucFwdCursor += 1;
				
				ucBwdCursor += 1;
                }
                else
                {
                    bNeedQuery = TRUE;
                    bAbnormal  = TRUE;
                }
            }
        }
		
		pcCallingPhoNum[nCallingNumLen] = '\0';
		
		pcCalledPhoNum[nCalledNumLen]   = '\0';
		
		*pnCallingNumLen = nCallingNumLen;
		*pnCalledNumLen  = nCalledNumLen;
		
		for (ucTempCursor = 0; ucTempCursor < RcvSs1SpyR2BUFSIZE; ucTempCursor++) //对通道缓存置初始状态
		{
			pSs1SpyR2 = pFwdSs1SpyOp->pSs1SpyR2;
			
			pSs1SpyR2[ucTempCursor].dwStartIntCnt = 0;
			pSs1SpyR2[ucTempCursor].dwKeepIntCnt  = 0;
			pSs1SpyR2[ucTempCursor].ucOrient   = 2;
			pSs1SpyR2[ucTempCursor].ucValue    = 50;
			
			pSs1SpyR2 = pBwdSs1SpyOp->pSs1SpyR2;
			pSs1SpyR2[ucTempCursor].dwStartIntCnt = 0;
			pSs1SpyR2[ucTempCursor].dwKeepIntCnt  = 0;
			pSs1SpyR2[ucTempCursor].ucOrient   = 2;
			pSs1SpyR2[ucTempCursor].ucValue    = 50;
		}
		
		pFwdSs1SpyOp->nRcvSs1SpyR2Cnt = 0;
		
		pBwdSs1SpyOp->nRcvSs1SpyR2Cnt = 0;
		
		if (bAppearA3 && (!bAbnormal)) //分析号码正常，号码完整
		{
			return 1;
		}
		
		return 2;      //出现过异常，号码不完整
}

//函数功能：将驱动程序收到的一号信令相关的CAS和R输出到日志文件或者DebugView
void Ss1SpyPrintMsg(int ch , BYTE ucValue, BOOL bCas) //bcas: 1:cas 0:R2 2:R1
{
	char	szSpySs1LogFileName[MAX_PATH];
	char	szInPutDbgInfo[1024];
	char	szFileForSeatch[MAX_PATH];
	char	szFileForSeatchTemp[MAX_PATH];
	HANDLE  hFileSearch;
	WIN32_FIND_DATA FileData;
	SYSTEMTIME ttime,*t;
	t=&ttime;
	int nSS1SpyFlushError=0;//add

	if (ch == -1)	//error ch!
	{
		return;
	}
	GetLocalTime(t);
	EnterCriticalSection(&DbgLog.csOpSpySs1LogFile);
	if (DbgLog.nSpySs1LogEnable==OUTPUT_TO_LOG&&t->wHour != DbgLog.nSpySs1LogOldHour
		||DbgLog.nSpySs1LogEnable==OUTPUT_TO_LOG&&DbgLog.nSpySs1LogOldHour==-1)//过了一个小时
	{
		
		if (++DbgLog.nSpySs1LogHourCnt>DbgLog.nLogCreatPeriod
			||DbgLog.nSpySs1LogOldHour==-1)//达到一个日志周期
		{
			DbgLog.nSpySs1LogHourCnt=1;
			if (DbgLog.nSpySs1LogCreatMode==CREAT_LOG_FILE_BY_CH)
			{
				if (DbgLog.bIsGetChType==FALSE)
				{
					/****start added by tlg for Q5315-8 BUG26**2012.07.19***/
					int nBId;
					for(nBId = 0;nBId < Cfg.nTotalBoards;nBId++)
					{
						if(Board[nBId].nState !=BS_USABLE)
						{
							break;
						}
					}
					if( nBId == Cfg.nTotalBoards )
					{
						GetChTypeForLog();
					}
					/****end added by tlg for Q5315-8 BUG26**2012.07.19***/
					DbgLog.bIsGetChType=TRUE;
				}
				for (int i=0;i<Cfg.nMaxAppCh;i++)
				{
					if (DbgLog.nChTypeForLog[i]==SPYSS1_CH_FOR_LOG)
					{
						if (DbgLog.lpSpySs1LogFileHandleList[i])
						{
							fclose(DbgLog.lpSpySs1LogFileHandleList[i]);
						}
					}
				}
			}
			else if (DbgLog.lpSpySs1LogFileHandle)
			{
				fclose(DbgLog.lpSpySs1LogFileHandle);
			}
			if (++DbgLog.nSpySs1LogPeriodCnt>DbgLog.nLogMaxPeriod&&DbgLog.nLogMaxPeriod!=-1)//达到自动停止日志输出的最大周期数目
			{
				CloseLog(SHCTI_SPY_SS1_LOG);
				DbgLog.nSpySs1LogEnable=OUTPUT_DEBUG_NULL_EX;
				DbgLog.nSpySs1LogHourCnt=0;
				DbgLog.nSpySs1LogPeriodCnt=0;
				DbgLog.nSpySs1LogOldHour=-1;
				
			}
			else
			{
				if (DbgLog.nSpySs1LogPeriodCnt>DbgLog.nLogMaxKeep&&DbgLog.nLogMaxKeep!=-1)
				{
					if (DbgLog.nSpySs1LogCreatMode==CREAT_LOG_FILE_BY_CH)
					{
						for (int i=0;i<Cfg.nMaxAppCh;i++)
						{
							if(DbgLog.nChTypeForLog[i]==SPYSS1_CH_FOR_LOG)
								DeleteFile(DbgLog.lpSpySs1LogByChFileList[i][(DbgLog.nSpySs1LogPeriodCnt-1)%DbgLog.nLogMaxKeep]);
						}
					}
					else
						DeleteFile(DbgLog.lpSpySs1LogFileList[(DbgLog.nSpySs1LogPeriodCnt-1)%DbgLog.nLogMaxKeep]);
				}
				
				strcpy(szFileForSeatch, DbgLog.szSetLogDirectory);
#ifdef OS_LINUX
				strcat(szFileForSeatch, "/ShCtiLog");
#elif defined(OS_MSWIN)
				strcat(szFileForSeatch, "\\ShCtiLog");
#endif
				hFileSearch = FindFirstFile(szFileForSeatch, &FileData);
				if (hFileSearch==INVALID_HANDLE_VALUE)
				{
					CreateDirectory(szFileForSeatch, NULL);
				}
				FindClose(hFileSearch);
				
#ifdef OS_LINUX
				strcat(szFileForSeatch, "/ShCtiSpySs1Log");
#elif defined(OS_MSWIN)
				strcat(szFileForSeatch, "\\ShCtiSpySs1Log");
#endif
				hFileSearch = FindFirstFile(szFileForSeatch, &FileData);
				if (hFileSearch==INVALID_HANDLE_VALUE)
				{
					CreateDirectory(szFileForSeatch, NULL);
				}
				FindClose(hFileSearch);
				
				if (DbgLog.nSpySs1LogCreatMode==CREAT_LOG_FILE_BY_CH)
				{
					strcpy(szFileForSeatchTemp,szFileForSeatch);
					for (int i=0;i<Cfg.nMaxAppCh;i++)
					{
						if (DbgLog.nChTypeForLog[i]==SPYSS1_CH_FOR_LOG)
						{
#ifdef OS_LINUX
							sprintf(szSpySs1LogFileName,"/ShCtiSpySs1_Ch%04d_%04d%02d%02d%02d.log",i,t->wYear,t->wMonth,t->wDay,t->wHour);
#elif defined(OS_MSWIN)
							sprintf(szSpySs1LogFileName,"\\ShCtiSpySs1_Ch%04d_%04d%02d%02d%02d.log",i,t->wYear,t->wMonth,t->wDay,t->wHour);
#endif
							strcat(szFileForSeatch, szSpySs1LogFileName);
							if (DbgLog.nLogMaxKeep!=-1)
							{
								strcpy(DbgLog.lpSpySs1LogByChFileList[i][(DbgLog.nSpySs1LogPeriodCnt-1)%DbgLog.nLogMaxKeep],szFileForSeatch);
							}
							if (DbgLog.bLogOverWrite==TRUE)
							{
								DbgLog.lpSpySs1LogFileHandleList[i] = fopen(szFileForSeatch,"w");
							} 
							else
							{
								DbgLog.lpSpySs1LogFileHandleList[i] = fopen(szFileForSeatch,"aw");
							}
							strcpy(szFileForSeatch,szFileForSeatchTemp);
						}
					}
				}
				else
				{
#ifdef OS_LINUX
					sprintf(szSpySs1LogFileName,"/ShCtiSpySs1_%04d%02d%02d%02d.log",t->wYear,t->wMonth,t->wDay,t->wHour);
#elif defined(OS_MSWIN)
					sprintf(szSpySs1LogFileName,"\\ShCtiSpySs1_%04d%02d%02d%02d.log",t->wYear,t->wMonth,t->wDay,t->wHour);
#endif
					strcat(szFileForSeatch, szSpySs1LogFileName);
					if (DbgLog.nLogMaxKeep!=-1)
					{
						strcpy(DbgLog.lpSpySs1LogFileList[(DbgLog.nSpySs1LogPeriodCnt-1)%DbgLog.nLogMaxKeep],szFileForSeatch);
					}
					if (DbgLog.bLogOverWrite==TRUE)
					{
						DbgLog.lpSpySs1LogFileHandle = fopen(szFileForSeatch,"w");
					} 
					else
					{
						DbgLog.lpSpySs1LogFileHandle = fopen(szFileForSeatch,"aw");
					}
				}
			}
		}
		DbgLog.nSpySs1LogOldHour=t->wHour;
	}
	LeaveCriticalSection(&DbgLog.csOpSpySs1LogFile);
	
	//输出信息到日志文件或者DebugView
	if(bCas == 1)
	{
		if(DbgLog.nSpySs1LogEnable==OUTPUT_TO_LOG)//写入日志文件
		{
			EnterCriticalSection(&DbgLog.csOpSpySs1LogFile);
			if (DbgLog.nSpySs1LogCreatMode==CREAT_LOG_FILE_BY_CH
				&&DbgLog.lpSpySs1LogFileHandleList[ch])
			{
				fprintf(DbgLog.lpSpySs1LogFileHandleList[ch],"[%02d:%02d:%02d:%03d]   ch=%d\tCAS=%x\n",			
					t->wHour,t->wMinute, t->wSecond, t->wMilliseconds , ch, ucValue);
				nSS1SpyFlushError=fflush(DbgLog.lpSpySs1LogFileHandleList[ch]);
			}
			else if(DbgLog.lpSpySs1LogFileHandle)//检查文件句柄
			{
				fprintf(DbgLog.lpSpySs1LogFileHandle,"[%02d:%02d:%02d:%03d]   ch=%d\tCAS=%x\n",			
					t->wHour,t->wMinute, t->wSecond, t->wMilliseconds , ch, ucValue);
				nSS1SpyFlushError=fflush(DbgLog.lpSpySs1LogFileHandle);
			}
			LeaveCriticalSection(&DbgLog.csOpSpySs1LogFile);
		}
		else if(DbgLog.nSpySs1LogEnable==OUTPUT_TO_DEBUGVIEW)//输出到DebugView
		{
			wsprintf(szInPutDbgInfo,"[%02d:%02d:%02d:%03d]   ch=%d\tCAS=%x\n",			
				t->wHour,t->wMinute, t->wSecond, t->wMilliseconds , ch, ucValue);
			OutputDebugString(szInPutDbgInfo);
		}
	}
	else if (bCas == 2)
	{
		if(DbgLog.nSpySs1LogEnable==OUTPUT_TO_LOG)//写入日志文件
		{
			EnterCriticalSection(&DbgLog.csOpSpySs1LogFile);
			if (DbgLog.nSpySs1LogCreatMode==CREAT_LOG_FILE_BY_CH
				&&DbgLog.lpSpySs1LogFileHandleList[ch])
			{
				fprintf(DbgLog.lpSpySs1LogFileHandleList[ch],"[%02d:%02d:%02d:%03d]   ch=%d\tR1=%c\n",
					t->wHour,t->wMinute,t->wSecond,t->wMilliseconds,ch,ucValue);
				nSS1SpyFlushError=fflush(DbgLog.lpSpySs1LogFileHandleList[ch]);
			}
			else if(DbgLog.lpSpySs1LogFileHandle)//检查文件句柄
			{
				fprintf(DbgLog.lpSpySs1LogFileHandle,"[%02d:%02d:%02d:%03d]   ch=%d\tR1=%c\n",
					t->wHour,t->wMinute,t->wSecond,t->wMilliseconds,ch,ucValue);
				nSS1SpyFlushError=fflush(DbgLog.lpSpySs1LogFileHandle);
			}
			LeaveCriticalSection(&DbgLog.csOpSpySs1LogFile);
		}
		else if(DbgLog.nSpySs1LogEnable==OUTPUT_TO_DEBUGVIEW)//输出到DebugView
		{
			wsprintf(szInPutDbgInfo,"[%02d:%02d:%02d:%03d]   ch=%d\tR1=%c\n",
				t->wHour,t->wMinute,t->wSecond,t->wMilliseconds,ch,ucValue);
			OutputDebugString(szInPutDbgInfo);
		}
	}
	else if(bCas == 0)
	{
		if(DbgLog.nSpySs1LogEnable==OUTPUT_TO_LOG)//写入日志文件
		{
			EnterCriticalSection(&DbgLog.csOpSpySs1LogFile);
			if (DbgLog.nSpySs1LogCreatMode==CREAT_LOG_FILE_BY_CH
				&&DbgLog.lpSpySs1LogFileHandleList[ch])
			{
				fprintf(DbgLog.lpSpySs1LogFileHandleList[ch],"[%02d:%02d:%02d:%03d]   ch=%d\tR2=%x\n",
					t->wHour,t->wMinute,t->wSecond,t->wMilliseconds,ch,ucValue);
				nSS1SpyFlushError=fflush(DbgLog.lpSpySs1LogFileHandleList[ch]);
			}
			else if(DbgLog.lpSpySs1LogFileHandle)//检查文件句柄
			{
				fprintf(DbgLog.lpSpySs1LogFileHandle,"[%02d:%02d:%02d:%03d]   ch=%d\tR2=%x\n",
					t->wHour,t->wMinute,t->wSecond,t->wMilliseconds,ch,ucValue);
				nSS1SpyFlushError=fflush(DbgLog.lpSpySs1LogFileHandle);
			}
			LeaveCriticalSection(&DbgLog.csOpSpySs1LogFile);
		}
		else if(DbgLog.nSpySs1LogEnable==OUTPUT_TO_DEBUGVIEW)//输出到DebugView
		{
			wsprintf(szInPutDbgInfo,"[%02d:%02d:%02d:%03d]   ch=%d\tR2=%x\n",
				t->wHour,t->wMinute,t->wSecond,t->wMilliseconds,ch,ucValue);
			OutputDebugString(szInPutDbgInfo);
		}
	}
	if(nSS1SpyFlushError!=0)
		DbgLog.nSpySs1LogEnable=0;

}
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

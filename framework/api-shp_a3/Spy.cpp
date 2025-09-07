/*
 * Copyright @2003,杭州三汇信息工程有限公司语音开发部
 * All rights reserved.
 *
 * 文件名称：Spy.cpp
 * 摘    要：ISDN、SS7和SS1信令监控。
 *
 *
 * 当前版本：4.0
 * 作    者：欧阳添倍
 * 完成日期：2003年05月30日
*/

#define _SPY_CPP
#include "platform/compat.h"
#ifdef OS_MSWIN
#include <windows.h>
#endif
#include <stdio.h>
#include "mcmmn/Ss7Msu.h"

#include "pcm.h"
#include "shssm.h"
#include "hwdll.h"

#include "Spy.h"
#include "SS1SpyFunc.h"

#include "spyCtrlConstDef.h"
#include "SpyISDN.h"

#include "SpyDL_ISDN.h"
#include <time.h>

#include "SpyDASS2_DL.h" //Add by pgy SC-2370 for DASS2 Spy,2009/02/23
#include "SpyDASS2_Msg.h" //Add by pgy SC-2370 for DASS2 Spy,2009/02/23


extern "C"
{
#include "mcmmn/mFIFO.h"
}

//+++start+++ added by cxq for SS7监控原始信令, 2007.07.31
#include "../ss7/server.impl-ss7server/MsuQueue.h"
//+++ end +++ added by cxq for SS7监控原始信令, 2007.07.31

//主要提供下面6个函数给相应的部分进行调度
BOOL Spy_CheckSupport();        //是否有监控板卡
BOOL Spy_Init(char *pcFileName);//初始化监控
void Spy_InitCic();         //初始化监控电路信息

BOOL Spy_OnSysToDllCmd(UCHAR ucLocalPcmNo, PFIFOMSGITEM pItem);//对从SYS传上来的监控数据进行处理
void Spy_OnTimer();        //8MS定时调度
void Spy_Close();       //关闭监控


void Spy_FreeSS7Buf();
void Spy_FreeIsdnBuf();
void Spy_FreeDASS2Buf(); //Add by pgy SC-2370 for DASS2 Spy,2009/02/23

BOOL Spy_InitSS7Buf();
BOOL Spy_InitIsdnBuf();
BOOL Spy_InitDASS2Buf(); //Add by pgy SC-2370 for DASS2 Spy,2009/02/23

BOOL Spy_Ss7OnRcvMsg(WORD wEvent, UCHAR ucLocalPcmId, PUCHAR pucData, WORD wDataLen);
void Spy_IsdnOnRcvMsg(WORD wEvent, UCHAR ucLocalPcmId, PUCHAR pucData, WORD wDataLen);

BOOL Spy_CheckSS7Support();
BOOL Spy_CheckSS1Support();
BOOL Spy_CheckIsdnSupport();
BOOL Spy_CheckDASS2Support(); //Add by pgy SC-2370 for DASS2 Spy,2009/02/23

BOOL bHandleSS7Spy  = FALSE;
BOOL bHandleSS1Spy  = FALSE;
BOOL bHandleIsdnSpy = FALSE;
BOOL bHandleDASS2Spy = FALSE; //Add by pgy SC-2370 for DASS2 Spy,2009/02/23

//SS7的MTP2处理部分
extern void Spy_Ss7MTP2Handler(WORD wEvent, UCHAR ucPcmId);
extern BOOL Spy_InitSs7MTP2Handler(UCHAR ucPcmId, PUCHAR pucTBuf, PUCHAR pucRBuf, PUCHAR pucOutBuf);
extern void Spy_CloseSs7MTP2Handler(UCHAR ucPcmId);
//ss7处理TUP部分
extern BOOL Spy_TUPDispatch(UCHAR ucLocalPcmNo, PUCHAR pucData, WORD wDataLen);
extern BOOL Spy_TUPDispatch2(UCHAR ucLocalPcmNo, PUCHAR pucData, WORD wDataLen);
extern void Spy_TupGenerateEvent(PSPYLINKSET p, WORD wEvent, PUCHAR pucData, WORD wDataLen, UCHAR ucFlag);

//+++START+++ added by yxh for SpyIsup, 2003.09.24
//ss7处理ISUP部分
extern BOOL Spy_IsupDispatch(UCHAR ucLocalPcmNo, PUCHAR pucData, WORD wDataLen);
extern BOOL Spy_IsupDispatch2(UCHAR ucLocalPcmNo, PUCHAR pucData, WORD wDataLen);
extern void Spy_IsupGenerateEvent(PSPYLINKSET pLS, WORD wEvent, PUCHAR pucData, WORD wDataLen, UCHAR ucFlag);
//+++END+++  added by yxh for SpyIsup, 2003.09.24


extern void Spy_Reset_SingleDirect_Linker(BYTE ucDirect) ;

extern int  TransformSp14ToSp24Ex(PUCHAR pSource, PUCHAR pResult, int nLen);	//SC-4038 for spy ss7 14bit spcode

//add by JK Shi for 增强监控需要, begin
// BOOL bSpyPrtFile;//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
//add by JK Shi for 增强监控需要, end
//+++BEGIN+++ Added by pgy for SC-933复接卡增加SS7监控日志,2008/05/21
//extern void SpyPrintMsgToFile(BYTE ucMsg_Direct, PUCHAR pucMsg_Data, WORD wMsg_Len);//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
//+++END+++ Added by pgy for SC-933复接卡增加SS7监控日志,2008/05/21
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
DEBUG_OP DbgLog;
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
//+++start+++ added by cxq for SS7监控原始信令, 2007.07.31
extern BOOL bHandleSpy;
FIFO_QUEUE Q_SPYSS7;
BOOL bQ_SPYSS7Allocated = FALSE;
BOOL bOpenSpySS7Msu = FALSE;
//+++ end +++ added by cxq for SS7监控原始信令, 2007.07.31

//+++start+++ added by wangfeng for get event of SsmGetSs7SpyMsu, 2008.04.29
EVENT_INFO Ss7SpyMsuEvent; //
//+++end+++   added by wangfeng for get event of SsmGetSs7SpyMsu, 2008.04.29

//+++START+++ Add by pgy SC-2370 for DASS2 Spy,2009/02/23
extern PDASS2MSGLINK g_pDass2ML[MAX_DASS2_ML_PCM][MAX_DASS2_ML_TS];
//+++END+++ Add by pgy SC-2370 for DASS2 Spy,2009/02/23


void Spy_GetStateMsg(PFIFOMSGITEM pItem, UCHAR ucPcmId, UCHAR ucSSX)
{
    PSPYISDN pSpyIsdn = &SpyInfo.SpyIsdn;

    switch (ucSSX)
    {
    case SPY_ISDN:

        if (pItem->Msg.ucN[0] == 0x87)
        {
           // pSpyIsdn->pSpyPCMInfo[ucPcmId / 2]->SingleSpyPcmInfo[ucPcmId % 2].ucLinkState = 0;//modefiy by *tlg*for SC-6424
            Spy_IsdnOnRcvMsg(E_SPY_LAPD_UNUSABLE,
                             ucPcmId,
                             pItem->Msg.ucN + 4,
                             pItem->Head.wDataLen - 4);
        }
        else
        {
           // pSpyIsdn->pSpyPCMInfo[ucPcmId / 2]->SingleSpyPcmInfo[ucPcmId % 2].ucLinkState = 1;////modefiy by *tlg*for SC-6424
            Spy_IsdnOnRcvMsg(E_SPY_LAPD_USABLE,
                             ucPcmId,
                             pItem->Msg.ucN + 4,
                             pItem->Head.wDataLen - 4);
        }

        break;

    case SPY_SS7_LINK:

        if (pItem->Msg.ucN[0] == 1)
            Spy_Ss7OnRcvMsg(E_SPY_MTP2USABLE,
                            ucPcmId,
                            pItem->Msg.ucN, 1);
        else
            Spy_Ss7OnRcvMsg(E_SPY_MTP2UNUSABLE,
                            ucPcmId,
                            pItem->Msg.ucN, 1);

        break;

    default:
        return;
    }
}

//消息排序部分
void Spy_SortMsg(PUCHAR *ppucBuf, PUCHAR pucPcmId, int nBufCount, UCHAR ucSSX, DWORD tm)
{
    int i, j, nTotal;
    PFIFOMSGITEM pItem[4];
    int nPosition;

    if (nBufCount > 4)
        return ;

    for (i = 0, nTotal = 0; i < nBufCount; i++)
    {
        pItem[i] = FIFO_PopMsg((PFIFOQUEUE)ppucBuf[i]);

        if (pItem[i] == NULL) continue;

        nTotal++;

        while (pItem[i]->Head.wDataLen == 1)//去除状态消息
        {
            Spy_GetStateMsg(pItem[i], pucPcmId[i], ucSSX);
            pItem[i] = FIFO_PopMsg((PFIFOQUEUE)ppucBuf[i]);

            if (pItem[i] == NULL)
            {
                nTotal--;
                break;
            }
        }
    }

    while (nTotal)
    {
        //找到中断计数最小的消息，有nPosition保存其位置
        for (i = 0; i < nBufCount; i++)
        {
            if (pItem[i] != NULL) break;
        }

        nPosition = i;

        for (j = i + 1; j < nBufCount; j++)
        {
            if (pItem[j] == NULL) continue;

		//	if (pItem[nPosition]->Msg.dwN[0] > pItem[j]->Msg.dwN[0])
			if ((tm - pItem[nPosition]->Msg.dwN[0]) < (tm - pItem[j]->Msg.dwN[0]))
            {
                nPosition = j;
            }
        }

        switch (ucSSX)
        {
        case SPY_ISDN:
            Spy_IsdnOnRcvMsg(E_SPY_RCV_IFRAME,
                             pucPcmId[nPosition],
                             pItem[nPosition]->Msg.ucN + 4,
                             pItem[nPosition]->Head.wDataLen - 4);
            break;	
        case SPY_SS7_LINK:
            Spy_Ss7OnRcvMsg(E_SPY_RCV_MSU,
                            pucPcmId[nPosition],
                            pItem[nPosition]->Msg.ucN + 4,
                            pItem[nPosition]->Head.wDataLen - 4);

            //+++start++ masked by wangfeng for get event of SsmGetSs7SpyMsu, 2008.04.29
            /*
            //+++start+++ added by cxq for SS7监控原始信令, 2007.07.31
            if(bOpenSpySS7Msu)
            {
             FIFOPush(&Q_SPYSS7, SPY_SS7_LINK, pItem[nPosition]->Head.wDataLen - 4, pItem[nPosition]->Msg.ucN + 4);
            }
            //+++ end +++ added by cxq for SS7监控原始信令, 2007.07.31
            */
            //+++end+++ masked by wangfeng for get event of SsmGetSs7SpyMsu, 2008.04.29
            //+++start+++ added by wangfeng for get event of SsmGetSs7SpyMsu, 2008.04.29

            if (bOpenSpySS7Msu)
            {
                FIFOPush(&Q_SPYSS7, SPY_SS7_LINK, pItem[nPosition]->Head.wDataLen - 4, pItem[nPosition]->Msg.ucN + 4);
                EventFilter(E_RCV_Ss7SpyMsu, 0, 0);
            }

            //+++end+++   added by wangfeng for get event of SsmGetSs7SpyMsu, 2008.04.29
            break;

        default:
            break;
        }

        pItem[nPosition] = FIFO_PopMsg((PFIFOQUEUE)ppucBuf[nPosition]);

        if (pItem[nPosition] == NULL)
        {
            nTotal--;
            continue;
        }

        while (pItem[nPosition]->Head.wDataLen == 1)//去除状态消息
        {
            Spy_GetStateMsg(pItem[nPosition], pucPcmId[nPosition], ucSSX);
            pItem[nPosition] = FIFO_PopMsg((PFIFOQUEUE)ppucBuf[i]);

            if (pItem[nPosition] == NULL)
            {
                nTotal--;
                break;
            }
        }
    }
}


//监控消息的调度
void Spy_OnTimer()
{
    int i;
	int j;
    PUCHAR pucBuf[4];
    UCHAR  ucPcmId[4];
	UCHAR  ucTs;
    //+++start+++ added by cxq for E_CHG_SpyState事件, 2005.11.17
    int nSpyCic, nSpyPcm, nCicState;
    PSPYCICINFO pCic = NULL;
    PSPYPCMINFO pS = NULL;
    DWORD dw;
    //+++ end +++ added by cxq for E_CHG_SpyState事件, 2005.11.17

	//add for sc4323, 2010-7-20, 链路断开，通道为不可用状态
	PSINGLESPYPCMINFO pSS;
	PPCM_INFO p;
	//add for sc4323, 2010-7-20

	if (bHandleSS1Spy)
	{
		PSPYSS1 pSpySS1 = &SpyInfo.SpySS1;
		for (i = 0; i < pSpySS1->nMaxSpyPcm; i++)
		{
			pS = pSpySS1->pSpyPCMInfo[i];	

			pSS = &pS->SingleSpyPcmInfo[0];
			p = &PcmInfo[pSS->ucLocalPcmNo];
			if ( (p->wPcmLinkStatus & 0x0002) &&
				 ( p->wTimeCnt < 0xfff0 ) )
			{
					p->wTimeCnt++ ;
			}

			pSS = &pS->SingleSpyPcmInfo[1];
			p = &PcmInfo[pSS->ucLocalPcmNo];
			if ( (p->wPcmLinkStatus & 0x0002) &&
				 ( p->wTimeCnt < 0xfff0 ) )
			{
					p->wTimeCnt++ ;
			}
		}
		for (ucTs = 0; ucTs < 32; ucTs++)
		{
			if ((p->nBCh[ucTs] >= 0))
			{
				Spy_SS1OnRcvMsg(E_SPY_TIMER, &(Board[p->nBId].pCh[p->nBCh[ucTs]]), NULL, 0);
			}
		}
	}

    if (bHandleIsdnSpy)//处理ISDN监控
    {
        PSPYISDN pSpyIsdn = &SpyInfo.SpyIsdn;

        for (i = 0; i < pSpyIsdn->nMaxSpyPcm; i++)//监控ISDN  LAPD
        {
			//add for sc4323, 2010-7-20
			pS = pSpyIsdn->pSpyPCMInfo[i];	

			pSS = &pS->SingleSpyPcmInfo[0];
			p = &PcmInfo[pSS->ucLocalPcmNo];
			if ( (p->wPcmLinkStatus & 0x0002) &&
				 ( p->wTimeCnt < 0xfff0 ) )
			{
					p->wTimeCnt++ ;
			}

			pSS = &pS->SingleSpyPcmInfo[1];
			p = &PcmInfo[pSS->ucLocalPcmNo];
			if ( (p->wPcmLinkStatus & 0x0002) &&
				 ( p->wTimeCnt < 0xfff0 ) )
			{
					p->wTimeCnt++ ;
			}
			//add for sc4323, 2010-7-20


			SpyIsdnLapdHandler(E_SPY_TIMER, i);
        }

        for (i = 0; i < pSpyIsdn->nMaxSpyPcm; i++)
        {
            //ISDN监控排序调度
            PSPYPCMINFO pS = pSpyIsdn->pSpyPCMInfo[i];
            PSINGLESPYPCMINFO pSS;

            pSS = &pS->SingleSpyPcmInfo[0];
            pucBuf[0] = (PUCHAR)pSS->pSOBuf;
            ucPcmId[0] = i * 2;

            pSS = &pS->SingleSpyPcmInfo[1];
            pucBuf[1] = (PUCHAR)pSS->pSOBuf;
            ucPcmId[1] = i * 2 + 1;

			Spy_SortMsg(pucBuf, ucPcmId, 2, SPY_ISDN, pS->timetick);

            PLINKER pmyLinker ;

            for (j = 0; j < MAX_LINKER_NUM; j++)
            {
                pmyLinker = pLinker[i*2][j];
                SpyIsdnStatusUpdate(pSS->ucLocalPcmNo, i*2, pmyLinker);

                pmyLinker = pLinker[i*2+1][j];
                SpyIsdnStatusUpdate(pSS->ucLocalPcmNo, i*2 + 1, pmyLinker);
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

				if(pCic->wCICType == SPY_ISDN)//&& pCic->nCicState == -1)
                {
					/*//modify by yy for SC-5692
					dw = pCic->nCicState;
					dw<<=16;
					dw |= S_CALL_STANDBY;

					pCic->nCicState = S_CALL_STANDBY;
					EventFilter(E_CHG_SpyState, i, dw);
					*/
					//added by yy for SC-5692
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

	//+++START+++ Add by pgy SC-2370 for DASS2 Spy,2009/02/23
	if (bHandleDASS2Spy)	//处理DASS2监控
	{
		PSPYDASS2 pSpyDass2 = &SpyInfo.SpyDASS2;
		
		

		for(i=0; i<pSpyDass2->nMaxSpyPcm; i++)//监控ISDN  LAPD
		{
			UCHAR uMsg[MAX_MSGBYTES];
			WORD MsgLen= 0;
			pS = pSpyDass2->pSpyPCMInfo[i];	

			pSS = &pS->SingleSpyPcmInfo[0];
			p = &PcmInfo[pSS->ucLocalPcmNo];
			if ( (p->wPcmLinkStatus & 0x0002) &&
				 ( p->wTimeCnt < 0xfff0 ) )
			{
					p->wTimeCnt++ ;
			}
			SpyDASS2LapdHandler(E_SPY_TIMER,i,uMsg,&MsgLen);
			if (MsgLen>0)
			{
				SpyDASS2AnalyseMsg(
				i,
				uMsg,
				MsgLen);
			}
			
		}

		//+++start+++	added by cxq for E_CHG_SpyState事件, 2005.11.17
		if (NO_EVENT != nEventWorkMode)//added by cxq for Pci高阻复接卡和其它卡共存时，复接卡不是Id=0，则Test无法启动, 2006.10.24
		{
			for (i=0; i<SpyInfo.nMaxSpyCIC; i++)
			{
				nSpyCic = pAppSpyCIC[i].nSpyCic;
				nSpyPcm = pAppSpyCIC[i].nSpyPcm;
				pS = &pSpyPCMInfo[nSpyPcm];
				pCic = &pS->SpyCICInfo[nSpyCic];
				
				if(pCic->wCICType == SPY_DASS2)
				{
					nCicState = Spy_GetState(i);
					if(pCic->nCicState != nCicState)
					{
						dw = pCic->nCicState;
						dw<<=16;
						dw |= nCicState;

						pCic->nCicState = nCicState;
						EventFilter(E_CHG_SpyState, i, dw);
					}
				}
			}
		}
		//+++ end +++	added by cxq for E_CHG_SpyState事件, 2005.11.17		
	}
	//+++END+++ Add by pgy SC-2370 for DASS2 Spy,2009/02/23

	
    if (bHandleSS7Spy)//处理ISS7监控
    {
        //PSPYLINKSET pSpyLinkSet = &SpyInfo.SpyLinkSet;
        PSPYLINKSET pSpyLinkSet;
		int j;

		for (j=0; j<SpyInfo.nTotalSpyLinkSet; j++) {
			pSpyLinkSet = &SpyInfo.pSpyLinkSet[j];		
			for(i=0; i<pSpyLinkSet->nMaxSpyPcm; i++)//监控ss7的MTP2部分
			{
				PSPYPCMINFO pS = pSpyLinkSet->pSpyPCMInfo[i];

				PFIFOMSGITEM pItem[2];
				// todo 重发处理.
				while ((pItem[0] = FIFO_PopMsg((PFIFOQUEUE)pS->Q_SpyIFrm)))
				{		
					pS->timetick = pItem[0]->Msg.UC2DW1.dw;

					PSINGLESPYPCMINFO pSS = &pS->SingleSpyPcmInfo[pItem[0]->Msg.UC2DW1.uc1];

					FIFOMSGITEM   FIFOMsgItem;
					PFIFOMSGITEM  pFIFOMsgItem = &FIFOMsgItem;
					
					pFIFOMsgItem->Head.ucCommand = pItem[0]->Head.ucCommand;
					pFIFOMsgItem->Head.wPara = pItem[0]->Head.wPara;
					pFIFOMsgItem->Head.wDataLen = pItem[0]->Head.wDataLen-2;
					memcpy(pFIFOMsgItem->Msg.ucN, pItem[0]->Msg.ucN+2, pFIFOMsgItem->Head.wDataLen);

					FIFO_AppendMsg(pSS->pTXHDLCMsgBuf,
								sizeof(FIFOMSGHEAD)+pFIFOMsgItem->Head.wDataLen,
								(PUCHAR)pFIFOMsgItem);				
				}				
			}
		}

        int t = 0;

        for (j = 0; j < SpyInfo.nTotalSpyLinkSet; j++)
        {
            pSpyLinkSet = &SpyInfo.pSpyLinkSet[j];

            for (i = 0; i < pSpyLinkSet->nMaxSpyPcm; i++)//监控ss7的MTP2部分
            {

				//add for sc4323, 2010-7-20
				pS = pSpyLinkSet->pSpyPCMInfo[i];
				pSS = &pS->SingleSpyPcmInfo[0];
				p = &PcmInfo[pSS->ucLocalPcmNo];
				if ( (p->wPcmLinkStatus & 0x0002) &&
					 ( p->wTimeCnt < 0xfff0 ) )
				{
						p->wTimeCnt++ ;
				}

				pSS = &pS->SingleSpyPcmInfo[1];
				p = &PcmInfo[pSS->ucLocalPcmNo];
				if ( (p->wPcmLinkStatus & 0x0002) &&
					 ( p->wTimeCnt < 0xfff0 ) )
				{
						p->wTimeCnt++ ;
				}
				//add for sc4323, 2010-7-20

                Spy_Ss7MTP2Handler(E_SPY_TIMER, t++);
                Spy_Ss7MTP2Handler(E_SPY_TIMER, t++);
            }

            if (pSpyLinkSet->nMaxSpyPcm) //SS7监控排序调度
            {
                PSINGLESPYPCMINFO pSS;
                PSPYPCMINFO pS = pSpyLinkSet->pSpyPCMInfo[0];

                pSS = &pS->SingleSpyPcmInfo[0];
                pucBuf[0] = (PUCHAR)pSS->pSOBuf;
                ucPcmId[0] = pSS->ucLocalPcmNo;

                pSS = &pS->SingleSpyPcmInfo[1];
                pucBuf[1] = (PUCHAR)pSS->pSOBuf;
                ucPcmId[1] = pSS->ucLocalPcmNo;


                if (pSpyLinkSet->nMaxSpyPcm == 1)
					Spy_SortMsg(pucBuf, ucPcmId, 2, SPY_SS7_LINK, pS->timetick);
                else
                {
                    pS = pSpyLinkSet->pSpyPCMInfo[1];
                    pSS = &pS->SingleSpyPcmInfo[0];
                    pucBuf[2] = (PUCHAR)pSS->pSOBuf;
                    ucPcmId[2] = pSS->ucLocalPcmNo;

                    pSS = &pS->SingleSpyPcmInfo[1];
                    pucBuf[3] = (PUCHAR)pSS->pSOBuf;
                    ucPcmId[3] = pSS->ucLocalPcmNo;
					Spy_SortMsg(pucBuf, ucPcmId, 4, SPY_SS7_LINK, pS->timetick);
                }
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

                if (pCic->wCICType == SPY_SS7_LINK || pCic->wCICType == SPY_SS7_CIC)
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
}

//void SpyPrintMsgToFile(BYTE ucMsg_Direct, PUCHAR pucMsg_Data, WORD wMsg_Len);//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
//处理从SYS层送上来的监控消息
BOOL Spy_OnSysToDllCmd(UCHAR ucLocalPcmNo, PFIFOMSGITEM pItem)
{
    UCHAR  ucSpyPcmNo; //监控PCM的编号
    UCHAR  ucPosition; //监控PCM的位置(0或1)

    PSPYPCMINFO pS;
    ucSpyPcmNo = (UCHAR)PcmInfo[ucLocalPcmNo].wSpyPcmId;

    if (ucSpyPcmNo >= SpyInfo.nMaxSpyPCM) //非法的pcm编号
        return TRUE;


    pS = &pSpyPCMInfo[ucSpyPcmNo];

    if (pS->wSpySSXType == SPY_SS7_CIC)//如果是SS7的纯话路PCM,则信令没有
        return TRUE;

	if (pItem->Msg.ucN[1]==0xff ||
		pItem->Msg.ucN[0] != 0x10 || (pItem->Msg.ucN[1] != 0x0 && pItem->Msg.ucN[1] != 0x1) || pItem->Msg.ucN[2] != 0x00)
	{
		//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		/*
		if (bSpyPrtFile) {
			SpyPrintMsgToFile(ucLocalPcmNo, pItem->Msg.ucN+1, pItem->Head.wDataLen-1);
		}
		*/
		//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		if(DbgLog.nSpyIsdnLogEnable)
		  IsdnSpyPrintMsg(ucLocalPcmNo, pItem->Msg.ucN+1, pItem->Head.wDataLen-1,NULL,FALSE);
		if(DbgLog.nSpySs7LogEnable)
		{
 			 Ss7SpyPrintMsg(ucLocalPcmNo, pItem->Msg.ucN+1, pItem->Head.wDataLen-1,FALSE);
		}
		//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		return TRUE;
	}

	ucPosition = pItem->Msg.ucN[1];

    FIFOMSGITEM   FIFOMsgItem;

    PFIFOMSGITEM  pFIFOMsgItem = &FIFOMsgItem;

    pFIFOMsgItem->Head.ucCommand = pItem->Head.ucCommand;
	pFIFOMsgItem->Head.wPara = pItem->Head.wPara + ucPosition;
	//为了去除bin文件里面生成的10
    pFIFOMsgItem->Head.wDataLen = pItem->Head.wDataLen - 1;
	memcpy(pFIFOMsgItem->Msg.ucN, pItem->Msg.ucN+1, pFIFOMsgItem->Head.wDataLen);

	FIFO_AppendMsg(pS->Q_SpyIFrm,
				sizeof(FIFOMSGHEAD)+pFIFOMsgItem->Head.wDataLen,
				(PUCHAR)pFIFOMsgItem);
#if 0
    PSINGLESPYPCMINFO pSS = &pS->SingleSpyPcmInfo[ucPosition];
    FIFO_AppendMsg(pSS->pTXHDLCMsgBuf,
                   sizeof(FIFOMSGHEAD) + pFIFOMsgItem->Head.wDataLen,
                   (PUCHAR)pFIFOMsgItem);
	if (bSpyPrtFile)
	{
		SpyPrintMsgToFile(ucLocalPcmNo+ucPosition, pItem->Msg.ucN+3, pItem->Head.wDataLen - 3);
	}
#endif
    return TRUE;
}


//将消息按照DPC/OPC,CIC方式分发到自定义的E1，ts,返回值为本地E1，本函数为主要分析函数.
int Spy_GetCicMap(PUCHAR pucData, WORD wDataLen,int * pnLocalTs,int nSs7Type)
{
	int nDPC1,nDPC2,nDPC3;
	int nOPC1,nOPC2,nOPC3;
	int i=0;
	int nLocalPcm=-1;

	WORD * p = NULL;
    WORD wCIC_PCM =-1;
    WORD wCic =-1;

	if (nSs7Type == 0)	//TUP
	{
		p			= (WORD *)(pucData + 1);
		wCIC_PCM	= (WORD)(p[3] & 0x0fe0) >> 5;
		wCic		= (WORD)(p[3] & 0x001f);
	}
	else if (nSs7Type == 1)	//ISUP
	{
		p			= (WORD *)(pucData + 2);
		wCIC_PCM	= (WORD)(p[3] & 0x0fe0) >> 5;
		wCic		= (WORD)(p[3] & 0x001f);
	}
	else
	{
		return -1;
	}


	//get dpc opc from msu
	nDPC1=pucData[3];
	nDPC2=pucData[2];
	nDPC3=pucData[1];
	nOPC1=pucData[6];
	nOPC2=pucData[5];
	nOPC3=pucData[4];
	
	
	for (i =0; i<SpyInfo.nTotalCicMap;i++)
	{
		if (
			((SpyInfo.pCicMapInfo[i].nDPC1 == nDPC1 && SpyInfo.pCicMapInfo[i].nDPC2 == nDPC2 && SpyInfo.pCicMapInfo[i].nDPC3 == nDPC3)
			&& (SpyInfo.pCicMapInfo[i].nOPC1 == nOPC1 && SpyInfo.pCicMapInfo[i].nOPC2 == nOPC2 && SpyInfo.pCicMapInfo[i].nOPC3 == nOPC3))
			&& SpyInfo.pCicMapInfo[i].nCIC_PCM == wCIC_PCM && SpyInfo.pCicMapInfo[i].nCIC == wCic
			)
		{
			nLocalPcm = SpyInfo.pCicMapInfo[i].nLocalPcm;
			*pnLocalTs = SpyInfo.pCicMapInfo[i].nLocalTs;
			break;
		}
	}

	//DbgPrint("D:%d,%d,%d,O:%d,%d,%d,wCIC_PCM=%d,wCic=%d,return=%d",nDPC1,nDPC2,nDPC3,nOPC1,nOPC2,nOPC3,wCIC_PCM,wCic,nLocalPcm);
	return nLocalPcm;
}


//将SS7消息分发到SS7分发处理模块
BOOL Spy_Ss7OnRcvMsg(WORD wEvent, UCHAR ucLocalPcmId, PUCHAR pucData, WORD wDataLen)
{
// PSPYLINKSET pSpyLinkSet = &SpyInfo.SpyLinkSet;
    PSPYLINKSET pSpyLinkSet;
    UCHAR       ucSpyPcmId = (UCHAR)PcmInfo[ucLocalPcmId].wSpyPcmId;
    UCHAR       ucFlag = PcmInfo[ucLocalPcmId].ucFlag;
    PSPYPCMINFO pS = &pSpyPCMInfo[ucSpyPcmId];
    int i;
    WORD wTemp;
	UCHAR		pucMsu24[MAX_SS7MSUBYTES];	//SC-4038 24bit msu buffer
	WORD		wMsuLen24;					//SC-4038 24bit msu len

    pSpyLinkSet = &SpyInfo.pSpyLinkSet[pS->nIdxSpyLinkSet];

    switch (wEvent)
    {
    case E_SPY_RCV_MSU:
		//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		if(DbgLog.nSpySs7LogEnable)
		{
 			 Ss7SpyPrintMsg(ucLocalPcmId, pucData, wDataLen,FALSE);
		}
		//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		
		//Start add by pgy for 14bit spy SC-4038
		if (SpyInfo.nSpySpCodeLen == 14)	//14bit点码
		{
			wMsuLen24=TransformSp14ToSp24Ex(pucData,pucMsu24,wDataLen);
		}
		else
		{
			wMsuLen24=wDataLen;
			memcpy(pucMsu24,pucData,wDataLen);
		}
		//End add by pgy for 14bit spy SC-4038

        //+++START+++ added by yxh for SpyIsup, 2003.09.24
        switch (pucData[0] & 0x0f)
        {
        case SIO_TUP & 0x0f:
			if (0 == SpyInfo.nTotalCicMap)
			{
				Spy_TUPDispatch(ucLocalPcmId, pucMsu24, wMsuLen24);
			}
			else
			{
				Spy_TUPDispatch2(ucLocalPcmId, pucMsu24, wMsuLen24);
			}
            break;
        case SIO_ISUP & 0x0f:
			if (0 == SpyInfo.nTotalCicMap)
			{
				Spy_IsupDispatch(ucLocalPcmId, pucMsu24, wMsuLen24);
			}
			else
			{
				Spy_IsupDispatch2(ucLocalPcmId, pucMsu24, wMsuLen24);
			}
            break;
        default:
            break;
        }

        //+++END+++   added by yxh for SpyIsup, 2003.09.24
        break;

    case E_SPY_MTP2UNUSABLE:
        pS->SingleSpyPcmInfo[ucFlag].ucLinkState = 0;

        pS->ucSpyLinkStatus = 0;

        wTemp = 0;

        for (i = 0; i < pSpyLinkSet->nMaxSpyPcm; i++)
        {
            pS = pSpyLinkSet->pSpyPCMInfo[i];

            if (pS->ucSpyLinkStatus == 1)
                wTemp = 1;
        }

        if (pSpyLinkSet->wMTP3State != wTemp)
        {
            pSpyLinkSet->wMTP3State = wTemp;

            if (wTemp == 0)
            {
                Spy_TupGenerateEvent(pSpyLinkSet, E_SPY_MTP3_UNUSABLE, NULL, 0, 0);
                Spy_IsupGenerateEvent(pSpyLinkSet, E_SPY_MTP3_UNUSABLE, NULL, 0, 0);//added by yxh for SpyIsup, 2003.09.24
            }
        }

        break;

    case E_SPY_MTP2USABLE:
        pS->SingleSpyPcmInfo[ucFlag].ucLinkState = 1;

        if (pS->SingleSpyPcmInfo[1-ucFlag].ucLinkState)
        {
            pS->ucSpyLinkStatus = 1;
            wTemp = 0;

            for (i = 0; i < pSpyLinkSet->nMaxSpyPcm; i++)
            {
                pS = pSpyLinkSet->pSpyPCMInfo[i];

                if (pS->ucSpyLinkStatus == 1)
                    wTemp = 1;
            }

            if (wTemp && (!pSpyLinkSet->wMTP3State))
            {
                pSpyLinkSet->wMTP3State = 1;

                Spy_TupGenerateEvent(pSpyLinkSet, E_SPY_MTP3_USABLE, NULL, 0, 0);
                Spy_IsupGenerateEvent(pSpyLinkSet, E_SPY_MTP3_USABLE, NULL, 0, 0);//added by yxh for SpyIsup, 2003.09.24
            }
        }

        break;

    default:
        return TRUE;
    }

    return TRUE;
}



//将ISDN消息分发到ISDN分发处理模块
void Spy_IsdnOnRcvMsg(WORD wEvent, UCHAR ucLocalPcmId, PUCHAR pucData, WORD wDataLen)
{
    LINKER myLinker ;

    switch (wEvent)
    {
    case E_SPY_RCV_IFRAME:
        SpyIsdnAnalyseMsg(ucLocalPcmId, pucData, wDataLen, &myLinker);
        break;

    case E_SPY_LAPD_USABLE:
        break;

    case E_SPY_LAPD_UNUSABLE:
        break;

    default:
        return;
    }
}



BOOL Spy_ReadConfig(LPSTR lpFileName)
{
    char szErrReason[100];

    char szStr[100], szStr1[100], *p;
    int nResult1, nResult2, i, j, nBId, nBId1;
	int nFirstSpyPcm;
    int ucLclPcmNo, k, nSpyPcmNo;
    int nSpyPcm, nstart, nend, nSpyCic;
    int m;//added by yxh for SpyIsup, 2003.09.26
    //+++START+++ added by yxh for SpyConfigError, 2005.09.26
    BOOL bUseFlag[255];
    char szOldErrMsg[300];
    //+++ END +++ added by yxh for SpyConfigError, 2005.09.26
    PSPYPCMINFO pS;
    PSPYLINKSET pSpyLinkSet;
    LPSTR lpSec = "SpyPcm";

    //+++START+++ added by yxh for SpyConfigError, 2005.09.26
    strcpy(szOldErrMsg, szSsmErrMsg);
    //+++ END +++ added by yxh for SpyConfigError, 2005.09.26
    wsprintf(szSsmErrMsg, "fail to start ShCti driver：following errors in configuration file are detected:\n\n%s\n[%s]\n", lpFileName, lpSec);

    SpyInfo.nTotalSpyLink = 0;
    SpyInfo.nMaxSpyPCM   = (int) GetPrivateProfileInt(lpSec, "TotalSpyPcm", 0, lpFileName);

    if (!SpyInfo.nMaxSpyPCM)
    {
        wErrorCode = C_ERROR_INIT_FAILURE;
        wsprintf(szErrReason, "\"%s\"=%d is invalid! ", "TotalSpyPcm", SpyInfo.nMaxSpyPCM);
        strcat(szSsmErrMsg, szErrReason);
        return FALSE;
    }

	//SC-3367
    SpyInfo.nISDNProtocolType   = (int) GetPrivateProfileInt(lpSec, "ISDNProtocolType", 0, lpFileName);
	//SC-3367

	//SC-4316 by pgy for T1 trans E1 line  2010.3.5
	BOOL bT1TransE1Line = (BOOL) GetPrivateProfileInt(lpSec, "SpyT1TransE1Line", 0, lpFileName);
	//SC-4316 by pgy for T1 trans E1 line  2010.3.5

    pSpyPCMInfo = (PSPYPCMINFO) ExAllocatePool(NonPagedPoolMustSucceed, sizeof(SPYPCMINFO) * SpyInfo.nMaxSpyPCM);

    if (pSpyPCMInfo == NULL)
    {
        wErrorCode = C_ERROR_INIT_FAILURE;
        wsprintf(szSsmErrMsg, " fail to allocate memory! ");
        return FALSE;
    }
	if (SpyInfo.nMaxSpyPCM!=0)
	{
        GetPrivateProfileString(lpSec, "SpyPCM[0]", "Pcm[-1],Pcm[-1]", szStr, 199, lpFileName);
        sscanf(szStr, "Pcm[%d],Pcm[%d]", &nFirstSpyPcm, &nResult2);
	}
    for (i = 0; i < SpyInfo.nMaxSpyPCM; i++)
    {
		wsprintf(szStr1, "SpyT1TransE1Line[%d]", i);
        (pSpyPCMInfo+i)->bT1TransE1Line = (int) GetPrivateProfileInt(lpSec, szStr1, bT1TransE1Line, lpFileName);

        wsprintf(szStr1, "SpyPCM[%d]", i);
        GetPrivateProfileString(lpSec, szStr1, "Pcm[-1],Pcm[-1]", szStr, 199, lpFileName);
        sscanf(szStr, "Pcm[%d],Pcm[%d]", &nResult1, &nResult2);

        if ((nResult1 >= nMaxPcm) || (nResult1 < 0) || (nResult2 >= nMaxPcm) || (nResult2 < 0))
        {
            wErrorCode = C_ERROR_INIT_FAILURE;
            wsprintf(szErrReason, "\"%s\"  parameter is out of range! ", szStr);
            strcat(szSsmErrMsg, szErrReason);
            ExFreePool(pSpyPCMInfo);
            return FALSE;

        }
		DbgLog.nArrPcmMap[(nResult1-nFirstSpyPcm)/2]=i;
		
        nBId  = PcmInfo[nResult1].nBId;

        nBId1 = PcmInfo[nResult2].nBId;

        if (-1 == nBId || -1 == nBId1 //added by xxb, for new no voice res circuit,2005.07.28
                || !Board[nBId].bRunAsSpy)//是否进行监控用
        {
            wErrorCode = C_ERROR_INIT_FAILURE;
            wsprintf(szErrReason, "\"Board[%d]\" is not a monitoring board!", nBId);
            strcat(szSsmErrMsg, szErrReason);
            ExFreePool(pSpyPCMInfo);
            return FALSE;
        }

        if (nBId != nBId1)  //是否在同一块板卡上
        {
            wErrorCode = C_ERROR_INIT_FAILURE;
            wsprintf(szErrReason, "\"SpyPcm[%d]\"  error !%s is not on the same board!", i, szStr);
            strcat(szSsmErrMsg, szErrReason);
            ExFreePool(pSpyPCMInfo);
            return FALSE;
        }


        if (PcmInfo[nResult1].nBPcm % 2 != 0)//PCM在板卡上的编号是否是偶数
        {
            wErrorCode = C_ERROR_INIT_FAILURE;
            wsprintf(szErrReason, "\"PCM[%d]\"  is not even-numbered on the board!", nResult1);
            strcat(szSsmErrMsg, szErrReason);
            ExFreePool(pSpyPCMInfo);
            return FALSE;
        }

        if (PcmInfo[nResult1].nBPcm + 1 != PcmInfo[nResult2].nBPcm)//是否是连续的两个PCM
        {
            wErrorCode = C_ERROR_INIT_FAILURE;
            wsprintf(szErrReason, "on-board Pcm[%d] must be nubmered after Pcm[%d]!", nResult2, nResult1);
            strcat(szSsmErrMsg, szErrReason);
            ExFreePool(pSpyPCMInfo);
            return FALSE;
        }

        for (j = 0; j < i; j++)
        {
            ucLclPcmNo = pSpyPCMInfo[j].SingleSpyPcmInfo[0].ucLocalPcmNo;

            if (ucLclPcmNo == nResult1)
            {
                wErrorCode = C_ERROR_INIT_FAILURE;
                wsprintf(szErrReason, "\"SpyPCM[%d] and SpyPCM[%d]\" repeated configuration !", i, j);
                strcat(szSsmErrMsg, szErrReason);
                ExFreePool(pSpyPCMInfo);
                return FALSE;
            }
        }

        pS = &pSpyPCMInfo[i];

        pS->SingleSpyPcmInfo[0].ucLocalPcmNo = (UCHAR)nResult1;
        pS->SingleSpyPcmInfo[1].ucLocalPcmNo = (UCHAR)nResult2;

        switch (PcmInfo[nResult1].nSSx)
        {
        case 0:
        case 2: pS->wSpySSXType = SPY_ISDN;  break;
        case 1: pS->wSpySSXType = SPY_SS1;  break;
        case 7: pS->wSpySSXType = SPY_SS7_CIC; break;
		case 3:	pS->wSpySSXType = SPY_DASS2;	break; //Add by pgy SC-2370 for DASS2 Spy,2009/02/23
        }

        PcmInfo[nResult1].wSpyPcmId = i;

        PcmInfo[nResult1].ucFlag = 0;

        PcmInfo[nResult2].wSpyPcmId = i;
        PcmInfo[nResult2].ucFlag = 1;

        pS->SingleSpyPcmInfo[0].ucLinkState = 0;
        pS->SingleSpyPcmInfo[1].ucLinkState = 0;
        pS->ucSpyLinkStatus = 0;
        pS->nSpyIsdnId = -1;

    }

    //+++START+++ added by yxh for SpyConfigError, 2005.09.26
    memset(bUseFlag, FALSE, sizeof(BOOL)*255);

    //+++ END +++ added by yxh for SpyConfigError, 2005.09.26
    if (bHandleSS7Spy)
    {
        lpSec = "SS7Spy";

        //+++start+++ added by cxq for SS7监控原始信令, 2007.07.31
        bOpenSpySS7Msu = GetPrivateProfileInt(lpSec, "bOpenSpySS7Msu", 0, lpFileName);
        //+++ end +++ added by cxq for SS7监控原始信令, 2007.07.31
		
		SpyInfo.nSpySpCodeLen = GetPrivateProfileInt(lpSec, "SpySpCodeLen", 24, lpFileName);	//SC-4038 pgy

		SpyInfo.nTotalCicMap = GetPrivateProfileInt(lpSec, "TotalCicMap", 0, lpFileName);	//SC-4801 pgy

        SpyInfo.nTotalSpyLinkSet = GetPrivateProfileInt(lpSec, "TotalSpyLinkSet", -1, lpFileName);
        int nResult = GetPrivateProfileInt(lpSec, "TotalSpyLinkPcm", -1, lpFileName);

        if (SpyInfo.nTotalSpyLinkSet <= 0
                && (nResult <= 0 || nResult > 2))
        {
            wErrorCode = C_ERROR_INIT_FAILURE;
            wsprintf(szErrReason, "\"%s\" parameter is out of range! ", "TotalSpyLinkSet or TotalSpyLinkPcm");
            strcat(szSsmErrMsg, szErrReason);
            ExFreePool(pSpyPCMInfo);
            return FALSE;
        }

        if (SpyInfo.nTotalSpyLinkSet > 0)
        {
            SpyInfo.pSpyLinkSet = (PSPYLINKSET)GlobalAlloc(GPTR, sizeof(SPYLINKSET) * SpyInfo.nTotalSpyLinkSet);

            if (NULL == SpyInfo.pSpyLinkSet)
            {
                wErrorCode = C_ERROR_INIT_FAILURE;
                wsprintf(szErrReason, "Out of memory! ");
                strcat(szSsmErrMsg, szErrReason);
                ExFreePool(pSpyPCMInfo);
                return FALSE;
            }

            //TotalSpyLinkSet=n
            //SpyLinkSet[i]=SpyPcm[x]+SpyPcm[y]
            //SpyLinkSet[i].SpyCICPcm[j]=SpyPcm[m]
            //SpyLinkSet[i].SpyIsupCICPcm[j]=SpyPcm[m]
            for (i = 0; i < SpyInfo.nTotalSpyLinkSet; i++)
            {
                pSpyLinkSet = &SpyInfo.pSpyLinkSet[i];
                pSpyLinkSet->nMaxSpyPcm = 0;
                wsprintf(szStr, "SpyLinkSet[%d]", i);
                GetPrivateProfileString(lpSec, szStr, "", szStr1, 199, lpFileName);
                nResult1 = -1;
                sscanf(szStr1, "SpyPcm[%d]", &nResult1);

                if ((nResult1 >= SpyInfo.nMaxSpyPCM) || (nResult1 < 0))
                {
                    wErrorCode = C_ERROR_INIT_FAILURE;
                    wsprintf(szErrReason, "\"%s\"  parameter is out of range! ", szStr);
                    strcat(szSsmErrMsg, szErrReason);
                    ExFreePool(pSpyPCMInfo);
                    GlobalFree(SpyInfo.pSpyLinkSet);
                    return FALSE;
                }

                pS = &pSpyPCMInfo[nResult1];

                ucLclPcmNo = pS->SingleSpyPcmInfo[0].ucLocalPcmNo;

                if (PcmInfo[ucLclPcmNo].nSSx != 7)
                {
                    wErrorCode = C_ERROR_INIT_FAILURE;
                    wsprintf(szErrReason, "\"SpyLinkPcm[%d]\" error configuration,PCM[%d] is unavailable to No.7 signaling!", i, ucLclPcmNo);
                    strcat(szSsmErrMsg, szErrReason);
                    ExFreePool(pSpyPCMInfo);
                    GlobalFree(SpyInfo.pSpyLinkSet);
                    return FALSE;
                }

                if (pS->wSpySSXType == SPY_SS7_LINK)
                {
                    wErrorCode = C_ERROR_INIT_FAILURE;
                    wsprintf(szErrReason, "\"SpyLinkPcm[%d]\" repeated configuration!", i);
                    strcat(szSsmErrMsg, szErrReason);
                    ExFreePool(pSpyPCMInfo);
                    GlobalFree(SpyInfo.pSpyLinkSet);
                    return FALSE;
                }

                pSpyLinkSet->pSpyPCMInfo[pSpyLinkSet->nMaxSpyPcm++] = pS;

                pS->wSpySSXType = SPY_SS7_LINK;
                pS->nIdxSpyLinkSet = i;

                if ((p = strchr(szStr1, '+')))
                {
                    nResult1 = -1;
                    sscanf(p, "+SpyPcm[%d]", &nResult1);

                    if ((nResult1 >= SpyInfo.nMaxSpyPCM) || (nResult1 < 0))
                    {
                        wErrorCode = C_ERROR_INIT_FAILURE;
                        wsprintf(szErrReason, "\"%s\"  parameter is out of range! ", szStr);
                        strcat(szSsmErrMsg, szErrReason);
                        ExFreePool(pSpyPCMInfo);
                        GlobalFree(SpyInfo.pSpyLinkSet);
                        return FALSE;
                    }

                    pS = &pSpyPCMInfo[nResult1];

                    ucLclPcmNo = pS->SingleSpyPcmInfo[0].ucLocalPcmNo;

                    if (PcmInfo[ucLclPcmNo].nSSx != 7)
                    {
                        wErrorCode = C_ERROR_INIT_FAILURE;
                        wsprintf(szErrReason, "\"SpyLinkPcm[%d]\" error configuration,PCM[%d] is unavailable to No.7 signaling!", i, ucLclPcmNo);
                        strcat(szSsmErrMsg, szErrReason);
                        ExFreePool(pSpyPCMInfo);
                        GlobalFree(SpyInfo.pSpyLinkSet);
                        return FALSE;
                    }

                    if (pS->wSpySSXType == SPY_SS7_LINK)
                    {
                        wErrorCode = C_ERROR_INIT_FAILURE;
                        wsprintf(szErrReason, "\"SpyLinkPcm[%d]\" repeated configuration!", i);
                        strcat(szSsmErrMsg, szErrReason);
                        ExFreePool(pSpyPCMInfo);
                        GlobalFree(SpyInfo.pSpyLinkSet);
                        return FALSE;
                    }

                    pSpyLinkSet->pSpyPCMInfo[pSpyLinkSet->nMaxSpyPcm++] = pS;

                    pS->wSpySSXType = SPY_SS7_LINK;
                    pS->nIdxSpyLinkSet = i;
                }

                k = 0;

                if (pSpyLinkSet->nMaxSpyPcm)
                {
                    for (m = 0; m < 128; m++)
                    {
                        wsprintf(szStr, "SpyLinkSet[%d].SpyCICPcm[%d]", i, m);
                        GetPrivateProfileString(lpSec, szStr, "SpyPcm[255]", szStr1, 30, lpFileName);

                        sscanf(szStr1, "SpyPcm[%d]", &nSpyPcmNo);

                        if (nSpyPcmNo == 255)
                            continue;

                        if ((nSpyPcmNo < 0) || (nSpyPcmNo >= SpyInfo.nMaxSpyPCM))
                        {
                            wErrorCode = C_ERROR_INIT_FAILURE;
                            wsprintf(szErrReason, "\"%s\"  parameter is out of range! ", szStr);
                            strcat(szSsmErrMsg, szErrReason);
                            ExFreePool(pSpyPCMInfo);
                            GlobalFree(SpyInfo.pSpyLinkSet);
                            return FALSE;
                        }

                        pS = &pSpyPCMInfo[nSpyPcmNo];

                        ucLclPcmNo = pS->SingleSpyPcmInfo[0].ucLocalPcmNo;

                        if (PcmInfo[ucLclPcmNo].nSSx != 7)
                        {
                            wErrorCode = C_ERROR_INIT_FAILURE;
                            wsprintf(szErrReason, "\"%s\"  error configuration! ", szStr);
                            strcat(szSsmErrMsg, szErrReason);
                            ExFreePool(pSpyPCMInfo);
                            GlobalFree(SpyInfo.pSpyLinkSet);
                            return FALSE;
                        }

                        //+++START+++ masked by yxh for SpyConfigError, 2005.09.26
                        /*
                        for (j=0; j<k; j++)
                        {
                         nSpyPcmNo1 = pSpyLinkSet->Spy_CIC_PCM.nSpyPcmNum[j];
                         if (nSpyPcmNo1 == nSpyPcmNo)
                         {
                          wErrorCode = C_ERROR_INIT_FAILURE;
                          wsprintf(szErrReason,"\"SpyCICPcm[%d] andSpyCICPcm[%d]\" repeated configuration!",i,pSpyLinkSet->Spy_CIC_PCM.nCIC_PCM[j]);
                          strcat(szSsmErrMsg,szErrReason);
                          ExFreePool(pSpyPCMInfo);
                          GlobalFree(SpyInfo.pSpyLinkSet);
                          return FALSE;
                         }
                        }
                        */
                        //+++ END +++ masked by yxh for SpyConfigError, 2005.09.26
                        //+++START+++ added by yxh for SpyConfigError, 2005.09.26
                        if (bUseFlag[nSpyPcmNo])
                        {
                            wErrorCode = C_ERROR_INIT_FAILURE;
                            wsprintf(szErrReason, "SpyLinkSet[%d].SpyCICPcm[%d] repeated configuration!", i, m);
                            strcat(szSsmErrMsg, szErrReason);
                            ExFreePool(pSpyPCMInfo);
                            GlobalFree(SpyInfo.pSpyLinkSet);
                            return FALSE;
                        }

                        //+++ END +++ added by yxh for SpyConfigError, 2005.09.26

                        pSpyLinkSet->Spy_CIC_PCM.nCIC_PCM[k] = m;

                        pSpyLinkSet->Spy_CIC_PCM.nSpyPcmNum[k] = nSpyPcmNo;

                        //+++START+++ added by yxh for SpyConfigError, 2005.09.26
                        bUseFlag[nSpyPcmNo] = TRUE;

                        //+++ END +++ added by yxh for SpyConfigError, 2005.09.26
                        k++;
                    }
                }

                pSpyLinkSet->Spy_CIC_PCM.nMaxSpyPcm = k;

                m = 0;

                if (pSpyLinkSet->nMaxSpyPcm)
                {
                    for (k = 0; k < 128; k++)
                    {
                        wsprintf(szStr, "SpyLinkSet[%d].SpyIsupCICPcm[%d]", i, k);
                        GetPrivateProfileString(lpSec, szStr, "SpyPcm[255]", szStr1, 30, lpFileName);

                        sscanf(szStr1, "SpyPcm[%d]", &nSpyPcmNo);

                        if (nSpyPcmNo == 255)
                            continue;

                        if ((nSpyPcmNo < 0) || (nSpyPcmNo >= SpyInfo.nMaxSpyPCM))
                        {
                            wErrorCode = C_ERROR_INIT_FAILURE;
                            wsprintf(szErrReason, "\"%s\"  parameter is out of range! ", szStr);
                            strcat(szSsmErrMsg, szErrReason);
                            ExFreePool(pSpyPCMInfo);
                            GlobalFree(SpyInfo.pSpyLinkSet);
                            return FALSE;
                        }

                        pS = &pSpyPCMInfo[nSpyPcmNo];

                        ucLclPcmNo = pS->SingleSpyPcmInfo[0].ucLocalPcmNo;

                        if (PcmInfo[ucLclPcmNo].nSSx != 7)
                        {
                            wErrorCode = C_ERROR_INIT_FAILURE;
                            wsprintf(szErrReason, "\"%s\"  error configuration! ", szStr);
                            strcat(szSsmErrMsg, szErrReason);
                            ExFreePool(pSpyPCMInfo);
                            GlobalFree(SpyInfo.pSpyLinkSet);
                            return FALSE;
                        }

                        //+++START+++ masked by yxh for SpyConfigError, 2005.09.26
                        /*
                        for (j=0; j<m; j++)
                        {
                         nSpyPcmNo1 = pSpyLinkSet->Spy_ISUP_CIC_PCM.nSpyPcmNum[j];
                         if (nSpyPcmNo1 == nSpyPcmNo)
                         {
                          wErrorCode = C_ERROR_INIT_FAILURE;
                          wsprintf(szErrReason,"\"SpyIsupCICPcm[%d] and SpyIsupCICPcm[%d]\" repeated configuration! ",i,pSpyLinkSet->Spy_ISUP_CIC_PCM.nCIC_PCM[j]);
                          strcat(szSsmErrMsg,szErrReason);
                          ExFreePool(pSpyPCMInfo);
                          GlobalFree(SpyInfo.pSpyLinkSet);
                          return FALSE;
                         }
                        }

                        for (j=0; j<m; j++)
                        {
                         nSpyPcmNo1 = pSpyLinkSet->Spy_CIC_PCM.nSpyPcmNum[j];
                         if (nSpyPcmNo1 == nSpyPcmNo)
                         {
                          wErrorCode = C_ERROR_INIT_FAILURE;
                          wsprintf(szErrReason,"\"SpyIsupCICPcm[%d] and SpyCICPcm[%d]\" repeated configuration!",i,pSpyLinkSet->Spy_CIC_PCM.nCIC_PCM[j]);
                          strcat(szSsmErrMsg,szErrReason);
                          ExFreePool(pSpyPCMInfo);
                          GlobalFree(SpyInfo.pSpyLinkSet);
                          return FALSE;
                         }
                        }
                        */
                        //+++ END +++ masked by yxh for SpyConfigError, 2005.09.26
                        //+++START+++ added by yxh for SpyConfigError, 2005.09.26
                        if (bUseFlag[nSpyPcmNo])
                        {
                            wErrorCode = C_ERROR_INIT_FAILURE;
                            wsprintf(szErrReason, "SpyLinkSet[%d].SpyIsupCICPcm[%d] repeated configuration!", i, k);
                            strcat(szSsmErrMsg, szErrReason);
                            ExFreePool(pSpyPCMInfo);
                            GlobalFree(SpyInfo.pSpyLinkSet);
                            return FALSE;
                        }

                        //+++ END +++ added by yxh for SpyConfigError, 2005.09.26

                        pSpyLinkSet->Spy_ISUP_CIC_PCM.nCIC_PCM[m] = k;

                        pSpyLinkSet->Spy_ISUP_CIC_PCM.nSpyPcmNum[m] = nSpyPcmNo;

                        //+++START+++ added by yxh for SpyConfigError, 2005.09.26
                        bUseFlag[nSpyPcmNo] = TRUE;

                        //+++ END +++ added by yxh for SpyConfigError, 2005.09.26
                        m++;
                    }
                }

                pSpyLinkSet->Spy_ISUP_CIC_PCM.nMaxSpyPcm = m;

                SpyInfo.nTotalSpyLink += pSpyLinkSet->nMaxSpyPcm;
            }
        }
        else if (nResult == 1 || nResult == 2)
        {
            //pSpyLinkSet = &SpyInfo.SpyLinkSet;
            SpyInfo.nTotalSpyLinkSet = 1;
            SpyInfo.pSpyLinkSet = (PSPYLINKSET)GlobalAlloc(GPTR, sizeof(SPYLINKSET) * SpyInfo.nTotalSpyLinkSet);

            if (NULL == SpyInfo.pSpyLinkSet)
            {
                wErrorCode = C_ERROR_INIT_FAILURE;
                wsprintf(szErrReason, "Out of memory! ");
                strcat(szSsmErrMsg, szErrReason);
                ExFreePool(pSpyPCMInfo);
                return FALSE;
            }

            pSpyLinkSet = &SpyInfo.pSpyLinkSet[0];

            pSpyLinkSet->nMaxSpyPcm = GetPrivateProfileInt(lpSec, "TotalSpyLinkPcm", 0, lpFileName);

            if ((pSpyLinkSet->nMaxSpyPcm > 2) || (pSpyLinkSet->nMaxSpyPcm < 0))
            {
                wErrorCode = C_ERROR_INIT_FAILURE;
                wsprintf(szErrReason, "\"%s\" parameter is out of range! ", szStr);
                strcat(szSsmErrMsg, szErrReason);
                ExFreePool(pSpyPCMInfo);
                GlobalFree(SpyInfo.pSpyLinkSet);
                return FALSE;
            }

            for (i = 0; i < pSpyLinkSet->nMaxSpyPcm; i++)
            {
                wsprintf(szStr, "SpyLinkPcm[%d]", i);
                GetPrivateProfileString(lpSec, szStr, "SpyPcm[-1]", szStr1, 199, lpFileName);

                sscanf(szStr1, "SpyPcm[%d]", &nResult1);

                if ((nResult1 >= SpyInfo.nMaxSpyPCM) || (nResult1 < 0))
                {
                    wErrorCode = C_ERROR_INIT_FAILURE;
                    wsprintf(szErrReason, "\"%s\"  parameter is out of range! ", szStr);
                    strcat(szSsmErrMsg, szErrReason);
                    ExFreePool(pSpyPCMInfo);
                    GlobalFree(SpyInfo.pSpyLinkSet);
                    return FALSE;
                }

                pS = &pSpyPCMInfo[nResult1];

                ucLclPcmNo = pS->SingleSpyPcmInfo[0].ucLocalPcmNo;

                if (PcmInfo[ucLclPcmNo].nSSx != 7)
                {
                    wErrorCode = C_ERROR_INIT_FAILURE;
                    wsprintf(szErrReason, "\"SpyLinkPcm[%d]\" error configuration,PCM[%d] is unavailable to No.7 signaling!", i, ucLclPcmNo);
                    strcat(szSsmErrMsg, szErrReason);
                    ExFreePool(pSpyPCMInfo);
                    GlobalFree(SpyInfo.pSpyLinkSet);
                    return FALSE;
                }


                if (pS->wSpySSXType == SPY_SS7_LINK)
                {
                    wErrorCode = C_ERROR_INIT_FAILURE;
                    wsprintf(szErrReason, "\"SpyLinkPcm[%d]\" repeated configuration!", i);
                    strcat(szSsmErrMsg, szErrReason);
                    ExFreePool(pSpyPCMInfo);
                    GlobalFree(SpyInfo.pSpyLinkSet);
                    return FALSE;
                }

                pSpyLinkSet->pSpyPCMInfo[i] = pS;

                pS->wSpySSXType = SPY_SS7_LINK;
                pS->nIdxSpyLinkSet = 0;
            }

            k = 0;

            if (pSpyLinkSet->nMaxSpyPcm)
            {
                for (i = 0; i < 128; i++)
                {
                    wsprintf(szStr, "SpyCICPcm[%d]", i);
                    GetPrivateProfileString(lpSec, szStr, "SpyPcm[255]", szStr1, 30, lpFileName);

                    sscanf(szStr1, "SpyPcm[%d]", &nSpyPcmNo);

                    if (nSpyPcmNo == 255)
                        continue;

                    if ((nSpyPcmNo < 0) || (nSpyPcmNo >= SpyInfo.nMaxSpyPCM))
                    {
                        wErrorCode = C_ERROR_INIT_FAILURE;
                        wsprintf(szErrReason, "\"%s\"  parameter is out of range! ", szStr);
                        strcat(szSsmErrMsg, szErrReason);
                        ExFreePool(pSpyPCMInfo);
                        GlobalFree(SpyInfo.pSpyLinkSet);
                        return FALSE;
                    }

                    pS = &pSpyPCMInfo[nSpyPcmNo];

                    ucLclPcmNo = pS->SingleSpyPcmInfo[0].ucLocalPcmNo;

                    if (PcmInfo[ucLclPcmNo].nSSx != 7)
                    {
                        wErrorCode = C_ERROR_INIT_FAILURE;
                        wsprintf(szErrReason, "\"%s\"  error configuration! ", szStr);
                        strcat(szSsmErrMsg, szErrReason);
                        ExFreePool(pSpyPCMInfo);
                        GlobalFree(SpyInfo.pSpyLinkSet);
                        return FALSE;
                    }

                    //+++START+++ masked by yxh for SpyConfigError, 2005.09.26
                    /*
                    for (j=0; j<k; j++)
                    {
                     nSpyPcmNo1 = pSpyLinkSet->Spy_CIC_PCM.nSpyPcmNum[j];
                     if (nSpyPcmNo1 == nSpyPcmNo)
                     {
                      wErrorCode = C_ERROR_INIT_FAILURE;
                      wsprintf(szErrReason,"\"SpyCICPcm[%d] andSpyCICPcm[%d]\" repeated configuration!",i,pSpyLinkSet->Spy_CIC_PCM.nCIC_PCM[j]);
                      strcat(szSsmErrMsg,szErrReason);
                      ExFreePool(pSpyPCMInfo);
                      GlobalFree(SpyInfo.pSpyLinkSet);
                      return FALSE;
                     }
                    }
                    */
                    //+++ END +++ masked by yxh for SpyConfigError, 2005.09.26

                    //+++START+++ added by yxh for SpyConfigError, 2005.09.26
                    if (bUseFlag[nSpyPcmNo])
                    {
                        wErrorCode = C_ERROR_INIT_FAILURE;
                        wsprintf(szErrReason, "SpyCICPcm[%d] repeated configuration!", i);
                        strcat(szSsmErrMsg, szErrReason);
                        ExFreePool(pSpyPCMInfo);
                        GlobalFree(SpyInfo.pSpyLinkSet);
                        return FALSE;
                    }

                    //+++ END +++ added by yxh for SpyConfigError, 2005.09.26

                    pSpyLinkSet->Spy_CIC_PCM.nCIC_PCM[k] = i;

                    pSpyLinkSet->Spy_CIC_PCM.nSpyPcmNum[k] = nSpyPcmNo;

                    //+++START+++ added by yxh for SpyConfigError, 2005.09.26
                    bUseFlag[nSpyPcmNo] = TRUE;

                    //+++ END +++ added by yxh for SpyConfigError, 2005.09.26
                    k++;
                }
            }

            pSpyLinkSet->Spy_CIC_PCM.nMaxSpyPcm = k;

            //+++START+++ added by yxh for SpyIsup, 2003.09.26
            m = 0;

            if (pSpyLinkSet->nMaxSpyPcm)
            {
                for (i = 0; i < 128; i++)
                {
                    wsprintf(szStr, "SpyIsupCICPcm[%d]", i);
                    GetPrivateProfileString(lpSec, szStr, "SpyPcm[255]", szStr1, 30, lpFileName);

                    sscanf(szStr1, "SpyPcm[%d]", &nSpyPcmNo);

                    if (nSpyPcmNo == 255)
                        continue;

                    if ((nSpyPcmNo < 0) || (nSpyPcmNo >= SpyInfo.nMaxSpyPCM))
                    {
                        wErrorCode = C_ERROR_INIT_FAILURE;
                        wsprintf(szErrReason, "\"%s\"  parameter is out of range! ", szStr);
                        strcat(szSsmErrMsg, szErrReason);
                        ExFreePool(pSpyPCMInfo);
                        GlobalFree(SpyInfo.pSpyLinkSet);
                        return FALSE;
                    }

                    pS = &pSpyPCMInfo[nSpyPcmNo];

                    ucLclPcmNo = pS->SingleSpyPcmInfo[0].ucLocalPcmNo;

                    if (PcmInfo[ucLclPcmNo].nSSx != 7)
                    {
                        wErrorCode = C_ERROR_INIT_FAILURE;
                        wsprintf(szErrReason, "\"%s\"  error configuration! ", szStr);
                        strcat(szSsmErrMsg, szErrReason);
                        ExFreePool(pSpyPCMInfo);
                        GlobalFree(SpyInfo.pSpyLinkSet);
                        return FALSE;
                    }

                    //+++START+++ masked by yxh for SpyConfigError, 2005.09.26
                    /*
                    for (j=0; j<m; j++)
                    {
                     nSpyPcmNo1 = pSpyLinkSet->Spy_ISUP_CIC_PCM.nSpyPcmNum[j];
                     if (nSpyPcmNo1 == nSpyPcmNo)
                     {
                      wErrorCode = C_ERROR_INIT_FAILURE;
                      wsprintf(szErrReason,"\"SpyIsupCICPcm[%d] and SpyIsupCICPcm[%d]\" repeated configuration! ",i,pSpyLinkSet->Spy_ISUP_CIC_PCM.nCIC_PCM[j]);
                      strcat(szSsmErrMsg,szErrReason);
                      ExFreePool(pSpyPCMInfo);
                      GlobalFree(SpyInfo.pSpyLinkSet);
                      return FALSE;
                     }
                    }

                    for (j=0; j<m; j++)
                    {
                     nSpyPcmNo1 = pSpyLinkSet->Spy_CIC_PCM.nSpyPcmNum[j];
                     if (nSpyPcmNo1 == nSpyPcmNo)
                     {
                      wErrorCode = C_ERROR_INIT_FAILURE;
                      wsprintf(szErrReason,"\"SpyIsupCICPcm[%d] and SpyCICPcm[%d]\" repeated configuration!",i,pSpyLinkSet->Spy_CIC_PCM.nCIC_PCM[j]);
                      strcat(szSsmErrMsg,szErrReason);
                      ExFreePool(pSpyPCMInfo);
                      GlobalFree(SpyInfo.pSpyLinkSet);
                      return FALSE;
                     }
                    }
                    */
                    //+++ END +++ masked by yxh for SpyConfigError, 2005.09.26

                    //+++START+++ added by yxh for SpyConfigError, 2005.09.26
                    if (bUseFlag[nSpyPcmNo])
                    {
                        wErrorCode = C_ERROR_INIT_FAILURE;
                        wsprintf(szErrReason, "SpyIsupCICPcm[%d] repeated configuration!", i);
                        strcat(szSsmErrMsg, szErrReason);
                        ExFreePool(pSpyPCMInfo);
                        GlobalFree(SpyInfo.pSpyLinkSet);
                        return FALSE;
                    }

                    //+++ END +++ added by yxh for SpyConfigError, 2005.09.26

                    pSpyLinkSet->Spy_ISUP_CIC_PCM.nCIC_PCM[m] = i;

                    pSpyLinkSet->Spy_ISUP_CIC_PCM.nSpyPcmNum[m] = nSpyPcmNo;

                    //+++START+++ added by yxh for SpyConfigError, 2005.09.26
                    bUseFlag[nSpyPcmNo] = TRUE;

                    //+++ END +++ added by yxh for SpyConfigError, 2005.09.26
                    m++;
                }
            }

            pSpyLinkSet->Spy_ISUP_CIC_PCM.nMaxSpyPcm = m;

            //+++END+++ added by yxh for SpyIsup, 2003.09.26
            SpyInfo.nTotalSpyLink = pSpyLinkSet->nMaxSpyPcm;
        }

        if (SpyInfo.nTotalSpyLink)
        {
            SpyInfo.pSpyMtp2Info = (PSPYMTP2INFO)GlobalAlloc(GPTR, sizeof(SPYMTP2INFO) * SpyInfo.nTotalSpyLink * 2);

            if (NULL == SpyInfo.pSpyMtp2Info)
            {
                Spy_FreeSS7Buf();
                return FALSE;
            }
        }

		if(SpyInfo.nTotalCicMap)
		{
			SpyInfo.pCicMapInfo = (PCicMapInfo)GlobalAlloc(GPTR, sizeof(CicMapInfo) * SpyInfo.nTotalCicMap);

            if (NULL == SpyInfo.pCicMapInfo)
            {
                Spy_FreeSS7Buf();
                return FALSE;
            }

			//Read DPC OPC list to spyinfo
			for (i=0;i<SpyInfo.nTotalCicMap;i++)
			{
				wsprintf(szStr, "CicMap[%d]", i);
				GetPrivateProfileString(lpSec, szStr, "[-1.-1.-1][-1.-1.-1][-1][-1]-[-1][-1]", szStr1, 100, lpFileName);
				sscanf(szStr1, "[%d.%d.%d][%d.%d.%d][%d][%d]-[%d][%d]", &SpyInfo.pCicMapInfo[i].nDPC1,&SpyInfo.pCicMapInfo[i].nDPC2,&SpyInfo.pCicMapInfo[i].nDPC3,
					&SpyInfo.pCicMapInfo[i].nOPC1,&SpyInfo.pCicMapInfo[i].nOPC2,&SpyInfo.pCicMapInfo[i].nOPC3,
					&SpyInfo.pCicMapInfo[i].nCIC_PCM,&SpyInfo.pCicMapInfo[i].nCIC,
					&SpyInfo.pCicMapInfo[i].nLocalPcm,&SpyInfo.pCicMapInfo[i].nLocalTs);
			}

		}
    }
    else
    {
        //pSpyLinkSet = &SpyInfo.SpyLinkSet;
        //pSpyLinkSet = &SpyInfo.pSpyLinkSet[0];
        //pSpyLinkSet->nMaxSpyPcm = 0;
        //pSpyLinkSet->Spy_CIC_PCM.nMaxSpyPcm = 0;
        //pSpyLinkSet->Spy_ISUP_CIC_PCM.nMaxSpyPcm = 0;//added by yxh for SpyIsup, 2003.09.26
        SpyInfo.nTotalSpyLinkSet = 0;
        SpyInfo.pSpyLinkSet = NULL;
    }


    lpSec = "AppSpyCICTable";

    SpyInfo.nMaxSpyCIC = GetPrivateProfileInt(lpSec, "TotalAppSpyCIC", 0, lpFileName);
	//add by cy 2010-11-29 begin
	if(Cfg.nMaxAppCh<SpyInfo.nMaxSpyCIC)
	{
		wErrorCode = C_ERROR_INIT_FAILURE;
        wsprintf(szErrReason, "\"(TotalAppCh=%d)<(TotalAppSpyCIC=%d)\" parameter out of range!", Cfg.nMaxAppCh,SpyInfo.nMaxSpyCIC);
        strcat(szSsmErrMsg, szErrReason);
        ExFreePool(pSpyPCMInfo);
        GlobalFree(SpyInfo.pSpyLinkSet);
        return FALSE;
	}
	//add by cy 2010-11-29 end
    nSpyCic = 0;

    pAppSpyCIC = (PAPP_SPYCIC) ExAllocatePool(NonPagedPoolMustSucceed, sizeof(APP_SPYCIC) * SpyInfo.nMaxSpyCIC);

    if (pAppSpyCIC == NULL)
    {
        wErrorCode = C_ERROR_INIT_FAILURE;
        wsprintf(szSsmErrMsg, " fail to allocate memory! ");
        ExFreePool(pSpyPCMInfo);

        if (SpyInfo.pSpyLinkSet) GlobalFree(SpyInfo.pSpyLinkSet);

        return FALSE;
    }

    while (nSpyCic < SpyInfo.nMaxSpyCIC)
    {
        wsprintf(szStr, "AppSpyCIC[%d]", nSpyCic);
        GetPrivateProfileString(lpSec, szStr, "SpyPcm[-1],-1", szStr1, 30, lpFileName);

        if (strstr(szStr1, "..") != NULL)
        {
            sscanf(szStr1, "SpyPcm[%d],%d..%d", &nSpyPcm, &nstart, &nend);

            if ((nstart > nend) ||
                    (nstart < 0) ||
                    (nend   > (HwGetCardType(PcmInfo[pSpyPCMInfo[nSpyPcm].SingleSpyPcmInfo[0].ucLocalPcmNo].nBId) ? 23 : 30)) ||
                    (nSpyCic + nend - nstart + 1 > SpyInfo.nMaxSpyCIC) ||
                    (nSpyPcm >= SpyInfo.nMaxSpyPCM) ||
                    (nSpyPcm < 0))
            {
                wErrorCode = C_ERROR_INIT_FAILURE;
                wsprintf(szErrReason, "\"%s=%s\"  parameter out of range!", szStr, szStr1);
                strcpy(szSsmErrMsg, szErrReason);
                ExFreePool(pSpyPCMInfo);
                ExFreePool(pAppSpyCIC);

                if (SpyInfo.pSpyLinkSet) GlobalFree(SpyInfo.pSpyLinkSet);

                return FALSE;
            }

            for (k = nstart; k <= nend; k++)
            {
                pAppSpyCIC[nSpyCic+k-nstart].nSpyPcm = nSpyPcm;
                pAppSpyCIC[nSpyCic+k-nstart].nSpyCic = k;

				pSpyPCMInfo[nSpyPcm].SpyCICInfo[k].nAppSpyCIC = nSpyCic+k-nstart;
#if 0
				DbgPrint("pAppSpyCIC[%d].nSpyPcm=%d pAppSpyCIC[%d].nSpyCic=%d",
					nSpyCic+k-nstart,
					nSpyPcm,
					nSpyCic+k-nstart,
					k);
#endif

            }

            nSpyCic += nend - nstart + 1;

        }
        else
        {
            sscanf(szStr1, "SpyPcm[%d],%d", &pAppSpyCIC[nSpyCic].nSpyPcm, &pAppSpyCIC[nSpyCic].nSpyCic);

            if ((pAppSpyCIC[nSpyCic].nSpyCic < 0) ||
                    (pAppSpyCIC[nSpyCic].nSpyCic > 29) ||
                    (pAppSpyCIC[nSpyCic].nSpyPcm >= SpyInfo.nMaxSpyPCM) ||
                    (pAppSpyCIC[nSpyCic].nSpyPcm < 0))
            {
                wErrorCode = C_ERROR_INIT_FAILURE;
                wsprintf(szErrReason, "\"%s=%s\"  parameter out of range!", szStr, szStr1);
                strcpy(szSsmErrMsg, szErrReason);
                ExFreePool(pSpyPCMInfo);
                ExFreePool(pAppSpyCIC);

                if (SpyInfo.pSpyLinkSet) GlobalFree(SpyInfo.pSpyLinkSet);

                return FALSE;
            }
			pSpyPCMInfo[pAppSpyCIC[nSpyCic].nSpyPcm].SpyCICInfo[pAppSpyCIC[nSpyCic].nSpyCic].nAppSpyCIC = nSpyCic;
            nSpyCic++;
        }
    }

    //add by JK Shi for 增强监控需要, begin
    // bSpyPrtFile = (BOOL) GetPrivateProfileInt("SpyPcm", "SpyPrintLog", 0, lpFileName);//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

    //add by JK Shi for 增强监控需要, end

    //+++START+++ added by yxh for SpyConfigError, 2005.09.26
    //成功返回前把原错误信息拷贝回szSsmErrMsg
    strcpy(szSsmErrMsg, szOldErrMsg);

    //+++ END +++ added by yxh for SpyConfigError, 2005.09.26
    return TRUE;
}

//初始化信令监控
BOOL Spy_Init(char *pcFileName)
{
    bHandleSS7Spy = Spy_CheckSS7Support();

    PSPYISDN    pSpyIsdn    = &SpyInfo.SpyIsdn;
	PSPYDASS2    pSpyDass2    = &SpyInfo.SpyDASS2; //Add by pgy SC-2370 for DASS2 Spy,2009/02/23
    PSPYSS1     pSpySs1     = &SpyInfo.SpySS1;
// PSPYLINKSET pSpyLinkSet = &SpyInfo.SpyLinkSet;
    PSPYPCMINFO pS;
    PSINGLESPYPCMINFO pSS ;
    int i, j;
    PSPYLINKSET pSpyLinkSet;

    if (!Spy_ReadConfig(pcFileName))
        return FALSE;

    //+++start+++ added by cxq for SS7监控原始信令, 2007.07.31
    if (!FIFOInit(&Q_SPYSS7, 2000, 40960, TCPIPMSGLEN, "Q_SPYSS7"))
    {
        strcpy(szSsmErrMsg, "can not allocate memory for SS7 UP-MSU-QUEUE!");
        return FALSE;
    }

    bQ_SPYSS7Allocated = TRUE;

    //+++ end +++ added by cxq for SS7监控原始信令, 2007.07.31

    if ((bHandleSS1Spy = Spy_CheckSS1Support()))//SS1初始化
    {
        if (!Spy_SS1Init())
        {
            wErrorCode = C_ERROR_INIT_FAILURE;
            wsprintf(szSsmErrMsg, "fail to allocate memory!  ");
            Spy_Close();
            return FALSE;
        }
    }


    if (bHandleSS7Spy)//SS7初始化
    {
        if (!Spy_InitSS7Buf())
        {

            wErrorCode = C_ERROR_INIT_FAILURE;
            wsprintf(szSsmErrMsg, " fail to allocate memory!  ");
            Spy_Close();
            return FALSE;
        }

        int t = 0;

        for (j = 0; j < SpyInfo.nTotalSpyLinkSet; j++)
        {
            pSpyLinkSet = &SpyInfo.pSpyLinkSet[j];

            for (i = 0; i < pSpyLinkSet->nMaxSpyPcm; i++)
            {
                pS = pSpyLinkSet->pSpyPCMInfo[i];
                pSS = &pS->SingleSpyPcmInfo[0];
				PcmInfo[pSS->ucLocalPcmNo].wTimeCnt =0 ;			//add for sc4323, 2010-7-20
				
                Spy_InitSs7MTP2Handler(t++,
                                       (PUCHAR)pSS->pTXHDLCMsgBuf,
                                       (PUCHAR)pSS->pRXHDLCMsgBuf,
                                       (PUCHAR)pSS->pSOBuf);

                pSS = &pS->SingleSpyPcmInfo[1];
				PcmInfo[pSS->ucLocalPcmNo].wTimeCnt =0 ;			//add for sc4323, 2010-7-20

                Spy_InitSs7MTP2Handler(t++,
                                       (PUCHAR)pSS->pTXHDLCMsgBuf,
                                       (PUCHAR)pSS->pRXHDLCMsgBuf,
                                       (PUCHAR)pSS->pSOBuf);
            }
        }
    }

    if ((bHandleIsdnSpy = Spy_CheckIsdnSupport()))//ISDN初始化
    {
        SpyIsdnInitDataLinker(pSpyIsdn->nMaxSpyPcm*2);

        if (!Spy_InitIsdnBuf())
        {
            Spy_Close();
            return FALSE;
        }

        for (i = 0; i < pSpyIsdn->nMaxSpyPcm; i++)
        {
			int x;
            pS = pSpyIsdn->pSpyPCMInfo[i];

            pSS = &pS->SingleSpyPcmInfo[0];
			PcmInfo[pSS->ucLocalPcmNo].wTimeCnt =0 ;			//add for sc4323, 2010-7-20

			for (x=0;x<128;x++) {
				pSS->data[x].wLength = 0;
			}
            SpyIsdnInitLapdHandler(i*2,
                                   (PUCHAR)pSS->pTXHDLCMsgBuf,
								  (PUCHAR)pSS->data,
                                   (PUCHAR)pSS->pSOBuf);

            pSS = &pS->SingleSpyPcmInfo[1];
			PcmInfo[pSS->ucLocalPcmNo].wTimeCnt =0 ;			//add for sc4323, 2010-7-20

			for (x=0;x<128;x++) {
				pSS->data[x].wLength = 0;
			}
            SpyIsdnInitLapdHandler(i*2 + 1,
                                   (PUCHAR)pSS->pTXHDLCMsgBuf,
								  (PUCHAR)pSS->data,
                                   (PUCHAR)pSS->pSOBuf);
        }

        SpyIsdnInitLinker(pSpyIsdn->nMaxSpyPcm*2);
    }

		//+++START+++ Add by pgy SC-2370 for DASS2 Spy,2009/02/23
	if((bHandleDASS2Spy = Spy_CheckDASS2Support()))//ISDN初始化
	{	
		if(!Spy_InitDASS2Buf())
		{
			Spy_Close();
			return FALSE;
		}
		
		SpyDASS2InitMsgLink(pSpyDass2->nMaxSpyPcm*2);
	}
	//+++END+++ Add by pgy SC-2370 for DASS2 Spy,2009/02/23

    return TRUE;
}

void Spy_InitCic()
{
    int i, j, nBId, nBCh;
    UCHAR ucLclPcmNo;

    PSPYCICINFO pCic;
    PSPYPCMINFO pS;

    for (i = 0; i < SpyInfo.nMaxSpyPCM; i++) //初始化
    {
        pS = &pSpyPCMInfo[i];
        ucLclPcmNo   = pS->SingleSpyPcmInfo[0].ucLocalPcmNo;
        PPCM_INFO pPcm = &PcmInfo[ucLclPcmNo];
        nBId = pPcm->nBId;

 		int k=0;
       // for (j=0; j<30; j++)//初始化电路信息
        for (j = 0; j < 32; j++)//初始化电路信息,每个pcm 最多32时隙   //modified by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14 //Add by pgy SC-3438 60b fj spy 31 voc,2009/08/26
        {
			if (pPcm->nBCh[j] < 0)
			{
				continue;
			}

            pCic = &pS->SpyCICInfo[k];

            pCic->nBId = nBId;
            // nBCh = pPcm->nBPcm * 30 + j;
            nBCh = pPcm->nBCh[j];       //modified by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14

            pCic->nCicState = -1;//added by cxq for E_CHG_SpyState事件, 2005.11.18
			pCic->dwHangupInfo = -1 ;

            pCic->pCh[0] = &Board[nBId].pCh[nBCh];
            PCH_INFO pCh = pCic->pCh[0];

            pCh->nSpyCic = k;
            pCh->nSpyPcm = i;
            pCh->bSpyEnableRxDtmfOp = TRUE; //added by LCL for spy模式下需要打开AlwaysEnableRxDtmf才能收DTMF的BUG, 2005.06.30

            EnableRxDtmf(pCh, pCh->ucAlwaysRxDtmf);//added by cxq for FJ卡中AlwaysEnableRxDtmf无效, 2007.04.03

            if (pCh->nHwChType != SS1_CH)
            {
                pCh->CallOp.wCallStep = S_SPY_STANDBY;
            }

            // pCic->pCh[1] = &Board[nBId].pCh[nBCh + 30];
            pCic->pCh[1] = &Board[nBId].pCh[nBCh + pPcm->wMaxChOnPcm];     //modified by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14 //Add by pgy SC-3438 60b fj spy 31 voc,2009/08/26

            pCh = pCic->pCh[1];

            pCh->nSpyCic = k;
			//+++START+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/12
			if(strcmp(Cfg.pszModel[nBId],"DTP-30C/PCIe")==0
				|| strcmp(Cfg.pszModel[nBId],"DTP-30C/PCIe+")==0
				|| strcmp(Cfg.pszModel[nBId],"DTP-60C/PCIe")==0
				|| strcmp(Cfg.pszModel[nBId],"DTP-60C/PCIe+")==0
				|| strcmp(Cfg.pszModel[nBId],"DTP-120C/PCIe")==0
				|| strcmp(Cfg.pszModel[nBId],"DTP-120C/PCIe+")==0
				//+++start+++	added by wangfeng for sc-4558, 2010.04.09
				||strcmp(Cfg.pszModel[nBId],"DTP-30C/PCI")==0
				|| strcmp(Cfg.pszModel[nBId],"DTP-30C/PCI+")==0
				|| strcmp(Cfg.pszModel[nBId],"DTP-60C/PCI")==0
				|| strcmp(Cfg.pszModel[nBId],"DTP-60C/PCI+")==0
				|| strcmp(Cfg.pszModel[nBId],"DTP-120C/PCI")==0
				|| strcmp(Cfg.pszModel[nBId],"DTP-120C/PCI+")==0
				//+++ end +++	added by wangfeng for sc-4558, 2010.04.09
				)
			{
				pCic->nCardType=1;	//the cic is dtp cards
			}
			else
			{
				pCic->nCardType=0;	
			}
			//+++END+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/12

            pCh->nSpyPcm = i;

            pCh->bSpyEnableRxDtmfOp = TRUE; //added by LCL for spy模式下需要打开AlwaysEnableRxDtmf才能收DTMF的BUG, 2005.06.30

            EnableRxDtmf(pCh, pCh->ucAlwaysRxDtmf);//added by cxq for FJ卡中AlwaysEnableRxDtmf无效, 2007.04.03

            if (pCh->nHwChType != SS1_CH)
            {
                pCh->CallOp.wCallStep = S_SPY_STANDBY;
            }

            pCic->pCallInCh = pCic->pCh[0];

            pCic->nRecordState = 0;

            switch (pPcm->nSSx)
            {
            case 0:
            case 2:
                pCic->wCICType = SPY_ISDN;
                break;

            case 1:
                pCic->wCICType = SPY_SS1;
                break;

            default:
                pCic->wCICType = pPcm->nSSx;
            }
			k++;	
        }
    }
}

//初始化缓冲
BOOL Spy_InitSS7Buf()
{
    int i;
    char pcSzname[40];

    //分配缓冲内存

    for (i = 0; i < SpyInfo.nMaxSpyPCM; i++)
    {
        PSPYPCMINFO pS = &pSpyPCMInfo[i];

        if (pS->wSpySSXType != SPY_SS7_LINK)
            continue;

        PSINGLESPYPCMINFO pSS = &pS->SingleSpyPcmInfo[0];

        wsprintf(pcSzname, "Spy%2d0TX", i);

        pSS->pTXHDLCMsgBuf = FIFO_AllocMem(pcSzname, MAX_RCV_HDLC_BUFSIZE, szSsmErrMsg);

        if (pSS->pTXHDLCMsgBuf == NULL)
        {
            Spy_FreeSS7Buf();
            return FALSE;
        }

        wsprintf(pcSzname, "SpySO%2d0", i);

        pSS->pSOBuf = FIFO_AllocMem(pcSzname, MAX_SO_BUFSIZE, szSsmErrMsg);

        if (pSS->pSOBuf == NULL)
        {
            Spy_FreeSS7Buf();
            return FALSE;
        }

        pS->SingleSpyPcmInfo[0].pRXHDLCMsgBuf = NULL;

        /*wsprintf(pcSzname,"Spy%2d0RX",i);
        pS->SingleSpyPcmInfo[0].pRXHDLCMsgBuf = FIFO_AllocMem(pcSzname, MAX_RCV_HDLC_BUFSIZE, szSsmErrMsg);
        if (pS->SingleSpyPcmInfo[0].pRXHDLCMsgBuf == NULL)
        {
         FreeSpyBuf();
         return FALSE;
        }*/

        pSS = &pS->SingleSpyPcmInfo[1];

        wsprintf(pcSzname, "Spy%2d1TX", i);
        pSS->pTXHDLCMsgBuf = FIFO_AllocMem(pcSzname, MAX_RCV_HDLC_BUFSIZE, szSsmErrMsg);

        if (pSS->pTXHDLCMsgBuf == NULL)
        {
            Spy_FreeSS7Buf();
            return FALSE;
        }

        pS->SingleSpyPcmInfo[1].pRXHDLCMsgBuf = NULL;

        /*wsprintf(pcSzname,"Spy%2d1RX",i);
        pS->SingleSpyPcmInfo[1].pRXHDLCMsgBuf = FIFO_AllocMem(pcSzname, MAX_RCV_HDLC_BUFSIZE, szSsmErrMsg);
        if (pS->SingleSpyPcmInfo[1].pRXHDLCMsgBuf == NULL)
        {
         FreeSpyBuf();
         return FALSE;
        }*/


        wsprintf(pcSzname, "SpySO%2d1", i);
        pSS->pSOBuf = FIFO_AllocMem(pcSzname, MAX_SO_BUFSIZE, szSsmErrMsg);

        if (pSS->pSOBuf == NULL)
        {
            Spy_FreeSS7Buf();
            return FALSE;
        }


		pS->Q_SpyIFrm = FIFO_AllocMem(pcSzname, MAX_ISDN_BUFSIZE, szSsmErrMsg);
		if(pS->Q_SpyIFrm == NULL)
		{
			Spy_FreeSS7Buf();
			return FALSE;
		}
	}

    PSPYLINKSET pSpyLinkSet;

    for (i = 0; i < SpyInfo.nTotalSpyLinkSet; i++)
    {
        pSpyLinkSet = &SpyInfo.pSpyLinkSet[i];
        pSpyLinkSet->Q_SpyMsu = NULL;

        if (pSpyLinkSet->nMaxSpyPcm)
        {
            wsprintf(pcSzname, "SpySS7Msg%d", i);
            pSpyLinkSet->Q_SpyMsu = FIFO_AllocMem(pcSzname, MAX_MSU_BUFSIZE, szSsmErrMsg);

            if (pSpyLinkSet->Q_SpyMsu == NULL)
            {
                Spy_FreeSS7Buf();
                return FALSE;
            }
        }

        pSpyLinkSet->wMTP3State = 0;
    }

    return TRUE;
}

BOOL Spy_InitIsdnBuf()
{
    int i;
    char pcSzname[40];

    //分配缓冲内存

    for (i = 0; i < SpyInfo.nMaxSpyPCM; i++)
    {
        PSPYPCMINFO pS = &pSpyPCMInfo[i];

        if (pS->wSpySSXType != SPY_ISDN)
            continue;

        PSINGLESPYPCMINFO pSS = &pS->SingleSpyPcmInfo[0];

        wsprintf(pcSzname, "Spy%2d0TX", i);

        pSS->pTXHDLCMsgBuf = FIFO_AllocMem(pcSzname, MAX_RCV_HDLC_BUFSIZE, szSsmErrMsg);

        if (pSS->pTXHDLCMsgBuf == NULL)
        {
            Spy_FreeIsdnBuf();
            return FALSE;
        }

        wsprintf(pcSzname, "SpySO%2d0", i);

        pSS->pSOBuf = FIFO_AllocMem(pcSzname, MAX_SO_BUFSIZE, szSsmErrMsg);

        if (pSS->pSOBuf == NULL)
        {
            Spy_FreeIsdnBuf();
            return FALSE;
        }

        pS->SingleSpyPcmInfo[0].pRXHDLCMsgBuf = NULL;

        /*wsprintf(pcSzname,"Spy%2d0RX",i);
        pS->SingleSpyPcmInfo[0].pRXHDLCMsgBuf = FIFO_AllocMem(pcSzname, MAX_RCV_HDLC_BUFSIZE, szSsmErrMsg);
        if (pS->SingleSpyPcmInfo[0].pRXHDLCMsgBuf == NULL)
        {
         FreeSpyBuf();
         return FALSE;
        }*/

        pSS = &pS->SingleSpyPcmInfo[1];

        wsprintf(pcSzname, "Spy%2d1TX", i);
        pSS->pTXHDLCMsgBuf = FIFO_AllocMem(pcSzname, MAX_RCV_HDLC_BUFSIZE, szSsmErrMsg);

        if (pSS->pTXHDLCMsgBuf == NULL)
        {
            Spy_FreeIsdnBuf();
            return FALSE;
        }

        pS->SingleSpyPcmInfo[1].pRXHDLCMsgBuf = NULL;

        /*wsprintf(pcSzname,"Spy%2d1RX",i);
        pS->SingleSpyPcmInfo[1].pRXHDLCMsgBuf = FIFO_AllocMem(pcSzname, MAX_RCV_HDLC_BUFSIZE, szSsmErrMsg);
        if (pS->SingleSpyPcmInfo[1].pRXHDLCMsgBuf == NULL)
        {
         FreeSpyBuf();
         return FALSE;
        }*/


        wsprintf(pcSzname, "SpySO%2d1", i);
        pSS->pSOBuf = FIFO_AllocMem(pcSzname, MAX_SO_BUFSIZE, szSsmErrMsg);

        if (pSS->pSOBuf == NULL)
        {
            Spy_FreeIsdnBuf();
            return FALSE;
        }

        wsprintf(pcSzname, "SpyIFrm%2d", i);

        pS->Q_SpyIFrm = FIFO_AllocMem(pcSzname, MAX_ISDN_BUFSIZE, szSsmErrMsg);

        if (pS->Q_SpyIFrm == NULL)
        {
            Spy_FreeIsdnBuf();
            return FALSE;
        }
    }


    return TRUE;
}

//+++START+++ Add by pgy SC-2370 for DASS2 Spy,2009/02/23
BOOL Spy_InitDASS2Buf()
{
	int i;
	char pcSzname[40];

	//分配缓冲内存
	for (i=0; i<SpyInfo.nMaxSpyPCM; i++)
	{
		PSPYPCMINFO pS = &pSpyPCMInfo[i];
		if(pS->wSpySSXType != SPY_DASS2 )
			continue;
		wsprintf(pcSzname,"SpyDASS2IFrm%2d",i);
		pS->Q_SpyIFrm = FIFO_AllocMem(pcSzname, MAX_ISDN_BUFSIZE, szSsmErrMsg);

		if(pS->Q_SpyIFrm == NULL)
		{
			Spy_FreeDASS2Buf();
			return FALSE;
		}
	}
	
		
	return TRUE;
}
//+++END+++ Add by pgy SC-2370 for DASS2 Spy,2009/02/23
//+++START+++ Add by pgy SC-2370 for DASS2 Spy,2009/02/23
void Spy_FreeDASS2Buf()
{
	int i;
	for(i=0; i<SpyInfo.nMaxSpyPCM; i++)
	{
		PSPYPCMINFO pS = &pSpyPCMInfo[i];

		if(pS->wSpySSXType != SPY_DASS2)
			continue;
		if(pS->Q_SpyIFrm != NULL)
		{
			FIFO_FreeMem(pS->Q_SpyIFrm);
			pS->Q_SpyIFrm = NULL;
		}

	}

}
//+++END+++ Add by pgy SC-2370 for DASS2 Spy,2009/02/23
// 释放信令监控缓冲区
void Spy_FreeSS7Buf()
{
    int i, j;

    for (i = 0; i < SpyInfo.nMaxSpyPCM; i++)
    {
        PSPYPCMINFO pS = &pSpyPCMInfo[i];

        if (pS->wSpySSXType != SPY_SS7_LINK)
            continue;

        for (j = 0;j < 2;j++)
        {
            PSINGLESPYPCMINFO pSS = &pS->SingleSpyPcmInfo[j];

            if (pSS->pTXHDLCMsgBuf != NULL)
                FIFO_FreeMem(pSS->pTXHDLCMsgBuf);

            if (pSS->pRXHDLCMsgBuf != NULL)
                FIFO_FreeMem(pSS->pRXHDLCMsgBuf);

            if (pSS->pSOBuf != NULL)
                FIFO_FreeMem(pSS->pSOBuf);

        }

		if(pS->Q_SpyIFrm != NULL)
		{
			FIFO_FreeMem(pS->Q_SpyIFrm);
			pS->Q_SpyIFrm = NULL;
		}
	}

    PSPYLINKSET pSpyLinkSet;

    for (i = 0; i < SpyInfo.nTotalSpyLinkSet; i++)
    {
        pSpyLinkSet = &SpyInfo.pSpyLinkSet[i];

        if (pSpyLinkSet->Q_SpyMsu != NULL)
        {
            FIFO_FreeMem(pSpyLinkSet->Q_SpyMsu);
            pSpyLinkSet->Q_SpyMsu = NULL;//added by liuby for 监控缓冲区问题
        }
    }

    if (SpyInfo.pSpyLinkSet)
    {
        GlobalFree(SpyInfo.pSpyLinkSet);
        SpyInfo.pSpyLinkSet = NULL;
    }

    if (SpyInfo.pSpyMtp2Info)
    {
        GlobalFree(SpyInfo.pSpyMtp2Info);
        SpyInfo.pSpyMtp2Info = NULL;
    }

	if (SpyInfo.pCicMapInfo)
	{
        GlobalFree(SpyInfo.pCicMapInfo);
        SpyInfo.pCicMapInfo = NULL;
	}
}

void Spy_FreeIsdnBuf()
{
    int i, j;

    for (i = 0; i < SpyInfo.nMaxSpyPCM; i++)
    {
        PSPYPCMINFO pS = &pSpyPCMInfo[i];

        if (pS->wSpySSXType != SPY_ISDN)
            continue;

        for (j = 0;j < 2;j++)
        {
            PSINGLESPYPCMINFO pSS = &pS->SingleSpyPcmInfo[j];

            if (pSS->pTXHDLCMsgBuf != NULL)
                FIFO_FreeMem(pSS->pTXHDLCMsgBuf);

            if (pSS->pRXHDLCMsgBuf != NULL)
                FIFO_FreeMem(pSS->pRXHDLCMsgBuf);

            if (pSS->pSOBuf != NULL)
                FIFO_FreeMem(pSS->pSOBuf);

        }

        if (pS->Q_SpyIFrm != NULL)
        {
            FIFO_FreeMem(pS->Q_SpyIFrm);
            pS->Q_SpyIFrm = NULL;
        }

    }

}

void Spy_Close()
{
    bHandleSS7Spy  = FALSE;
    bHandleSS1Spy  = FALSE;
    bHandleIsdnSpy = FALSE;
	bHandleDASS2Spy = FALSE; //Add by pgy SC-2370 for DASS2 Spy,2009/02/23

    //+++start+++ added by cxq for SS7监控原始信令, 2007.07.31

    if (bQ_SPYSS7Allocated)
    {
        FIFOFree(&Q_SPYSS7);
        bQ_SPYSS7Allocated = FALSE;
    }

    //+++ end +++ added by cxq for SS7监控原始信令, 2007.07.31

    Spy_FreeSS7Buf();

    Spy_FreeIsdnBuf();
	Spy_FreeDASS2Buf(); //Add by pgy SC-2370 for DASS2 Spy,2009/02/23

    Spy_SS1Close();//added by yxh for SS1Spy,2003.06.17

    if (pAppSpyCIC != NULL)
	{
        ExFreePool(pAppSpyCIC);
		pAppSpyCIC = NULL;
	}

    if (pSpyPCMInfo != NULL)
	{
        ExFreePool(pSpyPCMInfo);
		pSpyPCMInfo = NULL;
	}

    SpyIsdnCloseAllDataLinker();

    SpyIsdnCloseAllLinker();
	//+++START+++ Add by pgy SC-2370 for DASS2 Spy,2009/02/23
	SpyDASS2CloseAllMsgLink();
	//+++END+++ Add by pgy SC-2370 for DASS2 Spy,2009/02/23
    SpyInfo.nMaxSpyPCM = 0;
}

int Spy_GetState(int nCic)
{
    int nSpyCic = pAppSpyCIC[nCic].nSpyCic;
    int nSpyPcm = pAppSpyCIC[nCic].nSpyPcm;

    PSPYPCMINFO pS = &pSpyPCMInfo[nSpyPcm];

    PSPYCICINFO pSpyCicInfo = &pS->SpyCICInfo[nSpyCic];

    if (pSpyCicInfo->wCICType == SPY_ISDN)
    {
        return (WORD)SpyIsdnGetState(nCic);
    }

	//+++START+++ Add by pgy SC-2370 for DASS2 Spy Log,2009/04/27
	if (pSpyCicInfo->wCICType == SPY_DASS2)
	{
		return SpyDass2GetState(nCic);
	}
	//+++END+++ Add by pgy SC-2370 for DASS2 Spy,2009/04/27

    PCALL_OP p = &pSpyCicInfo->pCallInCh->CallOp;

	//add for sc4323, 2010-7-20
	PPCM_INFO p0, p1;
	p0 = &PcmInfo[pS->SingleSpyPcmInfo[0].ucLocalPcmNo ];
	p1 = &PcmInfo[pS->SingleSpyPcmInfo[1].ucLocalPcmNo ];

	if ( (p0->wTimeCnt > Cfg.nSpyWaitUnavailableTime )  || (p1->wTimeCnt >Cfg.nSpyWaitUnavailableTime) )
		return S_CALL_UNAVAILABLE ;
	//add for sc4323, 2010-7-20


    if (pSpyCicInfo->wCICType == SPY_SS1)
    {
        switch (p->wCallStep)
        {
        case S_SPY_SS1RESET:
        case S_SPY_STANDBY:
            return S_SPY_STANDBY;
            break;

        case S_SPY_RCVPHONUM:
        case S_SPY_SS1WAITBWDACK:
        case S_SPY_SS1WAITKB:
            return S_SPY_RCVPHONUM;
            break;

        default:
            return p->wCallStep;
        }
    }

    return p->wCallStep;
}

//+++START+++ Add by pgy SC-2608 for 提供哪一方先挂机的接口,2009/03/25
DWORD Spy_GetHangupInfo(int nCic)
{
	int nSpyCic = pAppSpyCIC[nCic].nSpyCic;
	int nSpyPcm = pAppSpyCIC[nCic].nSpyPcm;
	PSPYPCMINFO	pS = &pSpyPCMInfo[nSpyPcm];
	PSPYCICINFO pSpyCicInfo = &pS->SpyCICInfo[nSpyCic];
	
	return pSpyCicInfo->dwHangupInfo;
}
//+++END+++ Add by pgy SC-2608 for 提供哪一方先挂机的接口,2009/03/25



int  Spy_GetCallerId(int nCic, char *pcCid)
{
    int nSpyCic = pAppSpyCIC[nCic].nSpyCic;
    int nSpyPcm = pAppSpyCIC[nCic].nSpyPcm;
    pcCid[0] = 0;

    PSPYCICINFO pSpyCicInfo = &pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic];

    if (pSpyCicInfo->wCICType == SPY_ISDN)
    {
        return SpyIsdnGetCallerId(nCic, pcCid);
    }

	//+++START+++ Add by pgy SC-2370 for DASS2 Spy Log,2009/04/28
	if(pSpyCicInfo->wCICType == SPY_DASS2)
	{
		return SpyDass2GetCallerId(nCic,pcCid);
	}
	//+++END+++ Add by pgy SC-2370 for DASS2 Spy,2009/04/28
	
    PCALL_OP p = &pSpyCicInfo->pCallInCh->CallOp;

    int nRxCallerIdLen = 0;

    for (int i = 0; i < p->nRxCallerIdLen; i++)
    {
        if (isprint(p->szRxCallerIdBuf[i])) // output printable character
            pcCid[nRxCallerIdLen++] = p->szRxCallerIdBuf[i];
    }

    pcCid[nRxCallerIdLen] = '\0';

    return nRxCallerIdLen;
}

int  Spy_GetCalleeId(int nCic, char *pcCid)
{
    int nSpyCic = pAppSpyCIC[nCic].nSpyCic;
    int nSpyPcm = pAppSpyCIC[nCic].nSpyPcm;
    pcCid[0] = 0;

    PSPYCICINFO pSpyCicInfo = &pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic];

    if (pSpyCicInfo->wCICType == SPY_ISDN)
    {
        return SpyIsdnGetCalleeId(nCic, pcCid);
    }
	//+++START+++ Add by pgy SC-2370 for DASS2 Spy,2009/02/23
	if(pSpyCicInfo->wCICType == SPY_DASS2)
	{
		return SpyDASS2GetCalleeId(nCic,pcCid);
	}
	//+++END+++ Add by pgy SC-2370 for DASS2 Spy,2009/02/23
    PCALL_OP p = &pSpyCicInfo->pCallInCh->CallOp;

    strncpy(pcCid, p->pcRxPhoNumBuf, p->nRxPhoNumPos);
    pcCid[p->nRxPhoNumPos] = '\0';
    return p->nRxPhoNumPos;
}

int  Spy_GetCalleeType(int nCic)
{
	int nSpyCic = pAppSpyCIC[nCic].nSpyCic;
	int nSpyPcm = pAppSpyCIC[nCic].nSpyPcm;

	PSPYCICINFO pSpyCicInfo = &pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic];

	if(pSpyCicInfo->wCICType == SPY_ISDN)
	{
		return SpyIsdnGetCalleeType(nCic);
	}
			
	return -1;
}


int  Spy_GetCallerType(int nCic)
{
	int nSpyCic = pAppSpyCIC[nCic].nSpyCic;
	int nSpyPcm = pAppSpyCIC[nCic].nSpyPcm;

	PSPYCICINFO pSpyCicInfo = &pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic];

	if(pSpyCicInfo->wCICType == SPY_ISDN)
	{
		return SpyIsdnGetCallerType(nCic);
	}
			
	return -1;
}

int  Spy_GetCallInCh(int nCic)
{
    int nSpyCic = pAppSpyCIC[nCic].nSpyCic;
    int nSpyPcm = pAppSpyCIC[nCic].nSpyPcm;
    PSPYCICINFO pSpyCicInfo = &pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic];

    if (pSpyCicInfo->wCICType == SPY_ISDN)
    {
        int nCh;
        //if((nCh=SpyIsdnGetCallInCh(nCic)) != -1)  //mask by JK for 空闲时无法得到in/out通道
        nCh = SpyIsdnGetCallInCh(nCic);   //add by JK for 空闲时无法得到in/out通道
        return nCh;
    }

    return pSpyCicInfo->pCallInCh->nAppCh;
}

int  Spy_GetCallOutCh(int nCic)
{
    int nSpyCic = pAppSpyCIC[nCic].nSpyCic;
    int nSpyPcm = pAppSpyCIC[nCic].nSpyPcm;
    PSPYCICINFO pSpyCicInfo = &pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic];

    if (pSpyCicInfo->wCICType == SPY_ISDN)
    {
        int nCh;
        //if((nCh=SpyIsdnGetCallOutCh(nCic)) != -1)    //mask by JK for 空闲时无法得到in/out通道
        nCh = SpyIsdnGetCallOutCh(nCic);     //add by JK for 空闲时无法得到in/out通道
        return nCh;
    }

    int nCh1, nCh2, nCallInCh;

    nCallInCh = pSpyCicInfo->pCallInCh->nAppCh;
    nCh1 = pSpyCicInfo->pCh[0]->nAppCh;
    nCh2 = pSpyCicInfo->pCh[1]->nAppCh;

    if (nCh1 == nCallInCh)
        return nCh2;
    else
        return nCh1;
}

BOOL Spy_ValidateCic(int nCic)
{
    if ((nCic >= SpyInfo.nMaxSpyCIC) || (nCic < 0))
    {
        wsprintf(szSsmErrMsg, "Spy Cic number out of range! AppSpyCic=%d", nCic);
        wErrorCode = C_ERROR_INVALID_APPSPYCIC;

#ifdef SHP_A3_TRACE

		APIDEBUG_PROLOG();
        if (Cfg.bApiDbg)
        {
            wsprintf(szDbgApi0, "return=ERROR: Cic=%d out of range!", nCic);
            strcat(szDbgApi, szDbgApi0);
			OutputDbgviewMsg(szDbgApi); //Modify by pgy SC-2778 for Api log output every time,2009/04/28
        }

#endif
        return FALSE;

    }

    return TRUE;
}


BOOL Spy_RecToFile(int    nCic,      WORD  wDirection,
                   LPSTR  pszFileName, int   nCodecFormat,
                   DWORD  dwStartPos, DWORD dwBytes, DWORD dwTime,
                   int    nMask, LPRECTOMEM pfnCallbackA, LPRECTOMEMB pfnCallbackB, PVOID pV)
{
    int nSpyCic  = pAppSpyCIC[nCic].nSpyCic;
    int nSpyPcm  = pAppSpyCIC[nCic].nSpyPcm;

    int nCh1, nCh2, nCallInCh;
    PSPYCICINFO pSpyCic = &pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic];

//     if (pSpyCic->nRecordState)
//     {
//         wErrorCode = C_ERROR_OP_UNOPENED;
//         wsprintf(szSsmErrMsg, "Cic %d is busy recording!",nCic);
//         return FALSE;
//    }

    nCallInCh = pSpyCic->pCallInCh->nBCh;

    if (pSpyCic->wCICType == SPY_ISDN)
    {
        //+++START+++ masked by yxh for 代码整理, 2007.07.05
        /*
        nCallInCh = Spy_GetCallInCh(nCic);
        nCallInCh = pAppCh[nCallInCh].nBCh;
        */
        //+++ END +++ masked by yxh for 代码整理, 2007.07.05

		//+++start+++ masked by fw for SC-4536, Spy_GetCallInCh(nCic)为-1时存在问题, 2010.4.6
        //nCallInCh = pAppCh[Spy_GetCallInCh(nCic)].nBCh; //added by yxh for 代码整理, 2007.07.05
		nCallInCh = Spy_GetCallInCh(nCic);
		if (nCallInCh != -1)
		{
			nCallInCh = pAppCh[nCallInCh].nBCh;
		}
		//+++end+++ masked by fw for SC-4536, Spy_GetCallInCh(nCic)为-1时存在问题, 2010.4.6
    }

    nCh1 = pSpyCic->pCh[0]->nBCh;

    nCh2 = pSpyCic->pCh[1]->nBCh;

    if (nCallInCh == nCh1)
        pSpyCic->nRecordingCh = 0;
    else
        pSpyCic->nRecordingCh = 1;

    PCH_INFO pCh;
	pCh = pSpyCic->pCh[pSpyCic->nRecordingCh];
	if (pCh->RecOp.nRecType != REC_NULL)
    {
        if (pCh->RecOp.nRecType == REC_RECOGNIZE
                && (nCodecFormat == Cfg.nRecognizeCodec
                    || (Cfg.nRecognizeCodec == 7 && (nCodecFormat == GSM || nCodecFormat == MP3))))
            ;
        else
        {
            wErrorCode = C_ERROR_OP_UNOPENED;
			wsprintf(szSsmErrMsg, "Cic %d is busy recording!",nCic);
            return FALSE;
        }
    }
    switch (wDirection)
    {
    case 0:
        pCh = pSpyCic->pCh[pSpyCic->nRecordingCh];

        if (RecToFileA(pCh, pszFileName,
                       nCodecFormat, dwStartPos, dwBytes,
                       //      dwTime, nMask,NULL))//masked by sh for SsmRecToFileB, 2006.07.28
//						  dwTime, nMask, NULL, NULL))//added  by sh for SsmRecToFileB, 2006.07.28
						  dwTime, nMask, pfnCallbackA, pfnCallbackB, pV))//added  by jyp for SsmRecToFileB, 2008.12.02
        {
            pSpyCic->nRecordState = 1;
            return TRUE;
        }
        else
        {
            pSpyCic->nRecordState = 0;
            return FALSE;
        }

        break;

    case 1:
        pSpyCic->nRecordingCh = 1 - pSpyCic->nRecordingCh;

        pCh = pSpyCic->pCh[pSpyCic->nRecordingCh];

        if (RecToFileA(pCh, pszFileName,
                       nCodecFormat, dwStartPos, dwBytes,
                       //      dwTime, nMask,NULL)) //masked by sh for SsmRecToFileB, 2006.07.28
		//				  dwTime, nMask, NULL, NULL)) //added by sh for SsmRecToFileB, 2006.07.28
						  dwTime, nMask, pfnCallbackA, pfnCallbackB, pV))//added  by jyp for SsmRecToFileB, 2008.12.02
        {
            pSpyCic->nRecordState = 2;
            return TRUE;
        }
        else
        {
            pSpyCic->nRecordState = 0;
            return FALSE;
        }

        break;

    case 2:
		if (pSpyCic->nCardType == 0) //Add by pgy for DPC-1 support DTP-120C serial cards,2008/12/12
		{
			if (nCallInCh == nCh1)
			{
				pCh = pSpyCic->pCh[1];
				int ts = pCh->BusOp.nTs;
				int st = pCh->BusOp.nST;
				
				PCH_INFO pChS = pCh;
				
				pCh = pSpyCic->pCh[0];
				
				if (!HwDll[pCh->nBId].HwLinkFromBus(pCh->nBId, pCh->nBCh, st, ts))	//内部会设置下总线音量的缺省值
				{
					wErrorCode = C_ERROR_UNSUPPORTED_OP;
					wsprintf(szSsmErrMsg, "cic %d spy rec to file failed. link from bus failed.", nCic);
					return FALSE;
				}
			}
			else
			{
				pCh = pSpyCic->pCh[0];
				int ts = pCh->BusOp.nTs;
				int st = pCh->BusOp.nST;
				PCH_INFO pChS = pCh;
				
				pCh = pSpyCic->pCh[1];
				
				if (!HwDll[pCh->nBId].HwLinkFromBus(pCh->nBId, pCh->nBCh, st, ts))	//内部会设置下总线音量的缺省值
				{
					wErrorCode = C_ERROR_UNSUPPORTED_OP;
					wsprintf(szSsmErrMsg, "cic %d spy rec to file failed. link from bus failed.", nCic);
					return FALSE;
				}
			}
			
			GetRecMixer(pCh, &(pSpyCic->nOldMixer), &pSpyCic->nOldMixerVolume);
			
			if (pSpyCic->nOldMixerVolume == -7)
			{
				SetRecMixer(pCh, TRUE, 0);    //混音开关打开
				
				//+++start+++ masked by jyp for 使G729a和其他格式操作一样 SC-1647
				//   SetG729RecMixer(pCh, TRUE, 0);    //混音开关打开    //added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
				//+++ end +++ masked by jyp for 使G729a和其他格式操作一样 SC-1647
			}
			
			else
			{
				SetRecMixer(pCh, TRUE, pSpyCic->nOldMixerVolume);    //混音开关打开
				
				//+++start+++ masked by jyp for 使G729a和其他格式操作一样 SC-1647
				//   SetG729RecMixer(pCh, TRUE, pSpyCic->nOldMixerVolume);    //混音开关打开   //added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
				//+++ end +++ masked by jyp for 使G729a和其他格式操作一样 SC-1647
			}
			
			
			if (RecToFileA(pCh, pszFileName,
				nCodecFormat, dwStartPos, dwBytes,
				//      dwTime, nMask,NULL)) //masked by sh for SsmRecToFileB, 2006.07.28
				//		dwTime, nMask, NULL, NULL)) //added by sh for SsmRecToFileB, 2006.07.28
						dwTime, nMask, pfnCallbackA, pfnCallbackB, pV))//added  by jyp for SsmRecToFileB, 2008.12.02
			{
				pSpyCic->nRecordState = 3;
				return TRUE;
			}
			else
			{
				pSpyCic->nRecordState = 0;
				return FALSE;
			}
		}
		else if (pSpyCic->nCardType == 1)	//DTP cards. //Add by pgy for DPC-1 support DTP-120C serial cards,2008/12/12
		{
			pCh = pSpyCic->pCh[pSpyCic->nRecordingCh];
			
			GetRecMixer(pCh, &(pSpyCic->nOldMixer), &pSpyCic->nOldMixerVolume);

			if (pSpyCic->nOldMixerVolume == -7)
			{
				SetRecMixer(pCh,TRUE,0);	//打开混音器，混音器自动在停止录音时关闭！
			}
			else
			{
				SetRecMixer(pCh, TRUE, pSpyCic->nOldMixerVolume);
			}

			
			if(RecToFileA(pCh, pszFileName, 
				nCodecFormat, dwStartPos,dwBytes,
				//dwTime, nMask,NULL))//masked by sh for SsmRecToFileB, 2006.07.28
				//dwTime, nMask, NULL, NULL))//added  by sh for SsmRecToFileB, 2006.07.28
				dwTime, nMask, pfnCallbackA, pfnCallbackB, pV))//added  by jyp for SsmRecToFileB, 2008.12.02
			{
				pSpyCic->nRecordState= 3;
				return TRUE;
			}
			else
			{
				pSpyCic->nRecordState = 0;
				return FALSE;
			}
		}
        break;

    default:
		wErrorCode = C_ERROR_UNSUPPORTED_OP;
		wsprintf(szSsmErrMsg, "cic %d spy rec to file failed.unknown spy record direction.", nCic);
        return FALSE;
    }

    return TRUE;
}


BOOL Spy_StopRecToFile(int nCic, BOOL bCloseFile)
{
    int nSpyCic  = pAppSpyCIC[nCic].nSpyCic;
    int nSpyPcm  = pAppSpyCIC[nCic].nSpyPcm;
    int nTS, nST;
//  int nCh1, nCh2, nCallInCh;	//masked by fw for SC-4536, 2010.4.7
    PSPYCICINFO pSpyCic = &pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic];

//+++start+++ masked by fw for SC-4536, 2010.4.7
//     nCallInCh = pSpyCic->pCallInCh->nBCh;
// 
//     if (pSpyCic->wCICType == SPY_ISDN)
//     {
//         nCallInCh = Spy_GetCallInCh(nCic);
// 		if (nCallInCh != -1)
// 		{
// 			nCallInCh = pAppCh[nCallInCh].nBCh;
// 		}
//     }
// 
//     nCh1 = pSpyCic->pCh[0]->nBCh;
// 
//     nCh2 = pSpyCic->pCh[1]->nBCh;
//+++end+++ masked by fw for SC-4536, 2010.4.7

    PCH_INFO pCh;

    switch (pSpyCic->nRecordState)
    {
    case 1:
    case 2:
        pCh = pSpyCic->pCh[pSpyCic->nRecordingCh];
        pSpyCic->nRecordState = 0;
        EnterCriticalSection(&pCh->RecOp.csOpFile);//added by xxb, for录音文件句柄多线程保护,2004.07.16
        pCh->RecOp.nEndReason = CHKRECORD_APPLICATION_END; 
		StopRecToFile(pCh, bCloseFile);
        LeaveCriticalSection(&pCh->RecOp.csOpFile);//added by xxb, for录音文件句柄多线程保护,2004.07.16
        return TRUE;

    case 3:
		if (pSpyCic->nCardType == 0) //Add by pgy for DPC-1 support DTP-120C serial cards,2008/12/12
		{
			pCh = pSpyCic->pCh[1 - pSpyCic->nRecordingCh];
			nTS = pCh->BusOp.nTs;
			nST = pCh->BusOp.nST;
			
			pCh = pSpyCic->pCh[pSpyCic->nRecordingCh];
			
			HwDll[pCh->nBId].HwUnLinkFromBus(pCh->nBId, pCh->nBCh, nST, nTS);
			
			pSpyCic->nRecordState = 0;
			
			SetRecMixer(pCh, pSpyCic->nOldMixer, pSpyCic->nOldMixerVolume);    //混音开关打开
			//+++start+++ masked by jyp for 使G729a和其他格式操作一样 SC-1647
			//  SetG729RecMixer(pCh, pSpyCic->nOldMixer, pSpyCic->nOldMixerVolume);
			//+++ end +++ masked by jyp for 使G729a和其他格式操作一样 SC-1647
			EnterCriticalSection(&pCh->RecOp.csOpFile); //added by xxb, for录音文件句柄多线程保护,2004.07.16
			pCh->RecOp.nEndReason = CHKRECORD_APPLICATION_END; //added by xxb for 恒生,01.09,2002 +++++
			StopRecToFile(pCh, bCloseFile);
			LeaveCriticalSection(&pCh->RecOp.csOpFile); //added by xxb, for录音文件句柄多线程保护,2004.07.16
			return TRUE;
		}
		else if (pSpyCic->nCardType == 1)	//DTP cards. //Add by pgy for DPC-1 support DTP-120C serial cards,2008/12/12
		{
			pCh = pSpyCic->pCh[pSpyCic->nRecordingCh];
			pSpyCic->nRecordState = 0;
			SetRecMixer(pCh,pSpyCic->nOldMixer, pSpyCic->nOldMixerVolume);	//关闭混音器，混音器自动在停止录音时关闭，这里只是为了防止没有关闭成功！
			EnterCriticalSection(&pCh->RecOp.csOpFile);//added by xxb, for录音文件句柄多线程保护,2004.07.16
			pCh->RecOp.nEndReason = CHKRECORD_APPLICATION_END; 
			StopRecToFile(pCh, bCloseFile);
			LeaveCriticalSection(&pCh->RecOp.csOpFile);//added by xxb, for录音文件句柄多线程保护,2004.07.16
			return TRUE;
		}
        break;

    default:
        return TRUE;
    }

	return FALSE;
}


//+++start+++ added by fw for SC-4536, 2010.4.6
BOOL Spy_RecToMem(int nCic, WORD wDirection, int nFormat, LPBYTE pBuf, DWORD dwBufSize, DWORD dwStartOffse)
{
    int nSpyCic  = pAppSpyCIC[nCic].nSpyCic;
    int nSpyPcm  = pAppSpyCIC[nCic].nSpyPcm;

    int nCh1, nCh2, nCallInCh;
    PSPYCICINFO pSpyCic = &pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic];

	DWORD dwMinBufSize;
    PCH_INFO pCh;

    if (pSpyCic->nRecordState)
    {
		wsprintf(szSsmErrMsg, "Channel is busy recording!");
        return FALSE;
    }

    nCallInCh = pSpyCic->pCallInCh->nBCh;

    if (pSpyCic->wCICType == SPY_ISDN)
    {
        //+++START+++ masked by yxh for 代码整理, 2007.07.05
        /*
        nCallInCh = Spy_GetCallInCh(nCic);
        nCallInCh = pAppCh[nCallInCh].nBCh;
        */
        //+++ END +++ masked by yxh for 代码整理, 2007.07.05

		//+++start+++ masked by fw for SC-4536, Spy_GetCallInCh(nCic)为-1时数组越界, 2010.4.6
        //nCallInCh = pAppCh[Spy_GetCallInCh(nCic)].nBCh; //added by yxh for 代码整理, 2007.07.05
		nCallInCh = Spy_GetCallInCh(nCic);
		if (nCallInCh != -1)
		{
			nCallInCh = pAppCh[nCallInCh].nBCh;
		}
		//+++end+++ masked by fw for SC-4536, Spy_GetCallInCh(nCic)为-1时数组越界, 2010.4.6
    }

    nCh1 = pSpyCic->pCh[0]->nBCh;

    nCh2 = pSpyCic->pCh[1]->nBCh;

    if (nCallInCh == nCh1)
	{
        pSpyCic->nRecordingCh = 0;
	}
    else
	{
        pSpyCic->nRecordingCh = 1;
	}

    switch (wDirection)
    {
    case 0:		//只录制主叫方声音
        pCh = pSpyCic->pCh[pSpyCic->nRecordingCh];
		pSpyCic->nRecordState = 1;
        break;

    case 1:		//只录制被叫方声音
        pSpyCic->nRecordingCh = 1 - pSpyCic->nRecordingCh;
        pCh = pSpyCic->pCh[pSpyCic->nRecordingCh];
		pSpyCic->nRecordState = 2;
        break;

    case 2:		//混合录制主被叫声音
		if (pSpyCic->nCardType == 0) //Add by pgy for DPC-1 support DTP-120C serial cards,2008/12/12
		{
			if (nCallInCh == nCh1)
			{
				pCh = pSpyCic->pCh[1];
				int ts = pCh->BusOp.nTs;
				int st = pCh->BusOp.nST;
				
				PCH_INFO pChS = pCh;
				
				pCh = pSpyCic->pCh[0];
				
				if (!HwDll[pCh->nBId].HwLinkFromBus(pCh->nBId, pCh->nBCh, st, ts))	//内部会设置下总线音量的缺省值
				{
					return FALSE;
				}
			}
			else
			{
				pCh = pSpyCic->pCh[0];
				int ts = pCh->BusOp.nTs;
				int st = pCh->BusOp.nST;
				PCH_INFO pChS = pCh;
				
				pCh = pSpyCic->pCh[1];
				
				if (!HwDll[pCh->nBId].HwLinkFromBus(pCh->nBId, pCh->nBCh, st, ts))	//内部会设置下总线音量的缺省值
				{
					return FALSE;
				}
			}
			
			GetRecMixer(pCh, &(pSpyCic->nOldMixer), &pSpyCic->nOldMixerVolume);
			
			if (pSpyCic->nOldMixerVolume == -7)
			{
				SetRecMixer(pCh, TRUE, 0);    //混音开关打开
				
				//+++start+++ masked by jyp for 使G729a和其他格式操作一样 SC-1647
				//   SetG729RecMixer(pCh, TRUE, 0);    //混音开关打开    //added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
				//+++ end +++ masked by jyp for 使G729a和其他格式操作一样 SC-1647
			}
			
			else
			{
				SetRecMixer(pCh, TRUE, pSpyCic->nOldMixerVolume);    //混音开关打开
				
				//+++start+++ masked by jyp for 使G729a和其他格式操作一样 SC-1647
				//   SetG729RecMixer(pCh, TRUE, pSpyCic->nOldMixerVolume);    //混音开关打开   //added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
				//+++ end +++ masked by jyp for 使G729a和其他格式操作一样 SC-1647
			}
		}
		else if (pSpyCic->nCardType == 1)	//DTP cards. //Add by pgy for DPC-1 support DTP-120C serial cards,2008/12/12
		{
			pCh = pSpyCic->pCh[pSpyCic->nRecordingCh];
			
			GetRecMixer(pCh, &(pSpyCic->nOldMixer), &pSpyCic->nOldMixerVolume);

			if (pSpyCic->nOldMixerVolume == -7)
			{
				SetRecMixer(pCh, TRUE, 0);	//打开混音器，混音器自动在停止录音时关闭！
			}
			else
			{
				SetRecMixer(pCh, TRUE, pSpyCic->nOldMixerVolume);
			}
		}
		pSpyCic->nRecordState = 3;
        break;

    default:
        return FALSE;
    }

	//+++BEGIN+++ Added by xxb,for MP3格式不支持内存录音,2003.3.7
	if ((nFormat == A_LAW
			|| nFormat == U_LAW
			|| nFormat == PCM_8 //Add by pgy SC-3069 for PCM8 Mem Rec,2009/06/10
			|| (nFormat == -1 && pCh->RecOp.nDfltRecCodec != ADPCM)
			|| (nFormat == G729A && pCh->RecOp.bEnG729ARec) //added by yxh for DTR Support RecToMem, 2006.05.24
			|| nFormat == MP3 && pCh->RecOp.bEnMp3Rec)
			&& Cfg.bUseAsIP)
	{
		dwMinBufSize = PCM_LEN;
	}
	else if (nFormat == GSM && pCh->RecOp.bEnGsmRec) //added by cxq for gsm, 2007.01.12
	{
		dwMinBufSize = GSM_FRAME_LEN * 2;
	}
	else if (nFormat == GSM && (Cfg.nGsmCodecEnable&0x1)) //added by cxq for GSM RecToMem, 2006.08.22
	{
		dwMinBufSize = GSM_FRAME_LEN * 32;
	}
	else
	{
		dwMinBufSize = ADPCM_LEN;
	}

	//+++END+++ Added by xxb,for MP3格式不支持内存录音,2003.3.7

	if (dwBufSize < dwMinBufSize)
	{
		pSpyCic->nRecordState = 0;
		wsprintf(szSsmErrMsg, "SsmRecToMem() buffer size must > %d !", dwMinBufSize);
		return FALSE;
	}
	
    if (RecToMem(pCh, nFormat, pBuf, dwBufSize, dwStartOffse))
    {
        return TRUE;
    }
    else
    {
        pSpyCic->nRecordState = 0;
        return FALSE;
    }

    return TRUE;
}

BOOL Spy_StopRecToMem(int nCic)
{
    int nSpyCic  = pAppSpyCIC[nCic].nSpyCic;
    int nSpyPcm  = pAppSpyCIC[nCic].nSpyPcm;
    int nTS, nST;
    PSPYCICINFO pSpyCic = &pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic];

    PCH_INFO pCh;

    switch (pSpyCic->nRecordState)
    {
    case 1:
    case 2:
        pCh = pSpyCic->pCh[pSpyCic->nRecordingCh];
        pSpyCic->nRecordState = 0;
        EnterCriticalSection(&pCh->RecOp.csOpFile);//added by xxb, for录音文件句柄多线程保护,2004.07.16
        pCh->RecOp.nEndReason = CHKRECORD_APPLICATION_END; 
		StopRecToMem(pCh);
        LeaveCriticalSection(&pCh->RecOp.csOpFile);//added by xxb, for录音文件句柄多线程保护,2004.07.16
        return TRUE;

    case 3:
		if (pSpyCic->nCardType == 0) //Add by pgy for DPC-1 support DTP-120C serial cards,2008/12/12
		{
			pCh = pSpyCic->pCh[1 - pSpyCic->nRecordingCh];
			nTS = pCh->BusOp.nTs;
			nST = pCh->BusOp.nST;
			
			pCh = pSpyCic->pCh[pSpyCic->nRecordingCh];
			
			HwDll[pCh->nBId].HwUnLinkFromBus(pCh->nBId, pCh->nBCh, nST, nTS);
			
			pSpyCic->nRecordState = 0;
			
			SetRecMixer(pCh, pSpyCic->nOldMixer, pSpyCic->nOldMixerVolume);    //混音开关打开
			//+++start+++ masked by jyp for 使G729a和其他格式操作一样 SC-1647
			//  SetG729RecMixer(pCh, pSpyCic->nOldMixer, pSpyCic->nOldMixerVolume);
			//+++ end +++ masked by jyp for 使G729a和其他格式操作一样 SC-1647
			EnterCriticalSection(&pCh->RecOp.csOpFile); //added by xxb, for录音文件句柄多线程保护,2004.07.16
			pCh->RecOp.nEndReason = CHKRECORD_APPLICATION_END; //added by xxb for 恒生,01.09,2002 +++++
			StopRecToMem(pCh);
			LeaveCriticalSection(&pCh->RecOp.csOpFile); //added by xxb, for录音文件句柄多线程保护,2004.07.16
			return TRUE;
		}
		else if (pSpyCic->nCardType == 1)	//DTP cards. //Add by pgy for DPC-1 support DTP-120C serial cards,2008/12/12
		{
			pCh = pSpyCic->pCh[pSpyCic->nRecordingCh];
			pSpyCic->nRecordState = 0;
			SetRecMixer(pCh,pSpyCic->nOldMixer, pSpyCic->nOldMixerVolume);	//关闭混音器，混音器自动在停止录音时关闭，这里只是为了防止没有关闭成功！
			EnterCriticalSection(&pCh->RecOp.csOpFile);//added by xxb, for录音文件句柄多线程保护,2004.07.16
			pCh->RecOp.nEndReason = CHKRECORD_APPLICATION_END; 
			StopRecToMem(pCh);
			LeaveCriticalSection(&pCh->RecOp.csOpFile);//added by xxb, for录音文件句柄多线程保护,2004.07.16
			return TRUE;
		}
        break;

    default:
        return TRUE;
    }

	return FALSE;
}

BOOL Spy_SetRecVolume(int nCic, WORD wDirection, int nVolume)
{
    int nSpyCic  = pAppSpyCIC[nCic].nSpyCic;
    int nSpyPcm  = pAppSpyCIC[nCic].nSpyPcm;
    int nCh1, nCh2, nCallInCh;
    PSPYCICINFO pSpyCic = &pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic];
	int nCallInIndex = 0;
	PCH_INFO pCh;
	BOOL bResult = FALSE;

    nCallInCh = pSpyCic->pCallInCh->nBCh;

    if (pSpyCic->wCICType == SPY_ISDN)
    {
        nCallInCh = Spy_GetCallInCh(nCic);
		if(nCallInCh != -1)		//防止数组越界
		{
			nCallInCh = pAppCh[nCallInCh].nBCh;
		}
    }

    nCh1 = pSpyCic->pCh[0]->nBCh;

    nCh2 = pSpyCic->pCh[1]->nBCh;

    if (nCallInCh == nCh1)
	{
        nCallInIndex = 0;
	}
    else
	{
        nCallInIndex = 1;
	}

	switch(wDirection)
	{
	case 0:	//只调节主叫方音量
		pCh = pSpyCic->pCh[nCallInIndex];
		bResult = SetChRecVolume(pCh, nVolume);
		break;
	case 1: //只调节被叫方音量
		pCh = pSpyCic->pCh[1 - nCallInIndex];
		bResult = SetChRecVolume(pCh, nVolume);
		break;
	case 2:	//调节主叫方和被叫方音量//SpyRecToMem在wDirection为2时实际上是在主叫方通道上录制声音
		pCh = pSpyCic->pCh[nCallInIndex];
		bResult = SetChRecVolume(pCh, nVolume);

		pCh = pSpyCic->pCh[1 - nCallInIndex];
		bResult = SetChRecVolume(pCh, nVolume);
		break;
	default:
		break;
	}

	return bResult;
}

BOOL Spy_SetRecMixer(int nCic, BOOL bEnRecMixer, int nMixerVolume)
{
	int nSpyCic  = pAppSpyCIC[nCic].nSpyCic;
    int nSpyPcm  = pAppSpyCIC[nCic].nSpyPcm;
    int nCh1, nCh2, nCallInCh;
    PSPYCICINFO pSpyCic = &pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic];
	int nCallInIndex = 0;
	PCH_INFO pCh;

	if (nMixerVolume > 6 || nMixerVolume < -7)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Parameter out of range! RecordVolume=%d", nMixerVolume);
		return FALSE;
	}

    nCallInCh = pSpyCic->pCallInCh->nBCh;

    if (pSpyCic->wCICType == SPY_ISDN)
    {
        nCallInCh = Spy_GetCallInCh(nCic);
		if (nCallInCh != -1)	//防止数组越界
		{
			nCallInCh = pAppCh[nCallInCh].nBCh;
		}
    }

    nCh1 = pSpyCic->pCh[0]->nBCh;

    nCh2 = pSpyCic->pCh[1]->nBCh;

    if (nCallInCh == nCh1)
	{
        nCallInIndex = 0;
	}
    else
	{
        nCallInIndex = 1;
	}

	pCh = pSpyCic->pCh[nCallInIndex];

	if (0 == pSpyCic->nRecordState)			//不在录音时,只调节主叫方通道的混音音量,不打开混音
	{
		SetRecMixer(pCh, FALSE, nMixerVolume);
	}
	else if (3 == pSpyCic->nRecordState)	//在混音录音时,可设置混音的开关跟音量
	{
		SetRecMixer(pCh, bEnRecMixer, nMixerVolume);
	}
	else									//其他模式录音时,不可设置混音开关及音量
	{
		wsprintf(szSsmErrMsg, "SpyCic RecordState:%d", pSpyCic->nRecordState);
		return FALSE;					
	}

	return TRUE;
}
//+++end+++ added by fw for SC-4536, 2010.4.6


int Spy_GetLinkStatus(int nSpyPcmNo, UCHAR ucFlag)
{
    if (nSpyPcmNo >= SpyInfo.nMaxSpyPCM)return -1;

    if ((ucFlag != 0) && (ucFlag != 1)) return -1;

    return pSpyPCMInfo[nSpyPcmNo].SingleSpyPcmInfo[ucFlag].ucLinkState;
}


BOOL Spy_CheckSupport()
{
    //是否有可用监控PCM
    for (int i = 0; i < nMaxPcm; i++)
    {
        if (PcmInfo[i].nState != PCM_USABLE)continue;

        //+++begin+++ masked by xxb, for new no voice res circuit,2005.07.28
        // if (Board[PcmInfo[i].nBId].nState !=BS_USABLE) continue;
        //
        // if(Board[PcmInfo[i].nBId].bRunAsSpy)
        //  return TRUE;
        //+++end+++ masked by xxb, for new no voice res circuit,2005.07.28
        //+++begin+++ added by xxb, for new no voice res circuit,2005.07.28
        if (-1 != PcmInfo[i].nBId)
        {
            if (Board[PcmInfo[i].nBId].nState != BS_USABLE) continue;

            if (Board[PcmInfo[i].nBId].bRunAsSpy)
                return TRUE;
        }//+++end+++ added by xxb, for new no voice res circuit,2005.07.28

    }

    return FALSE;
}

BOOL Spy_CheckSS7Support()
{
    //是否有可用监控PCM
    for (int i = 0; i < nMaxPcm; i++)
    {
        //+++begin+++ masked by xxb, for new no voice res circuit,2005.07.28
        // if((Board[PcmInfo[i].nBId].bRunAsSpy) && (PcmInfo[i].nSSx == 7))
        //  return TRUE;
        //+++end+++ masked by xxb, for new no voice res circuit,2005.07.28
        //+++begin+++ added by xxb, for new no voice res circuit,2005.07.28
        if (-1 != PcmInfo[i].nBId)
        {
            if ((Board[PcmInfo[i].nBId].bRunAsSpy) && (PcmInfo[i].nSSx == 7))
                return TRUE;
        }//+++end+++ added by xxb, for new no voice res circuit,2005.07.28
    }

    return FALSE;
}

BOOL Spy_CheckIsdnSupport()
{
    PSPYPCMINFO p ;
    PSPYISDN    pSpyIsdn = &SpyInfo.SpyIsdn;
    int i;

    pSpyIsdn->nMaxSpyPcm = 0;

    for (i = 0; i < SpyInfo.nMaxSpyPCM; i++)
    {
        p = &pSpyPCMInfo[i];

        if (p->wSpySSXType == SPY_ISDN)
        {
            pSpyIsdn->pSpyPCMInfo[pSpyIsdn->nMaxSpyPcm] = p;
            p->nSpyIsdnId = pSpyIsdn->nMaxSpyPcm;
            pSpyIsdn->nMaxSpyPcm ++;
        }
    }

    for (i = 0; i < nMaxPcm; i++)
    {
        //+++begin+++ masked by xxb, for new no voice res circuit,2005.07.28
        // if((Board[PcmInfo[i].nBId].bRunAsSpy) && ((PcmInfo[i].nSSx == 0) ||(PcmInfo[i].nSSx == 2)))
        //  return TRUE;
        //+++end+++ masked by xxb, for new no voice res circuit,2005.07.28
        //+++begin+++ added by xxb, for new no voice res circuit,2005.07.28
        if (-1 != PcmInfo[i].nBId)
        {
            if ((Board[PcmInfo[i].nBId].bRunAsSpy) && ((PcmInfo[i].nSSx == 0) || (PcmInfo[i].nSSx == 2)))
                return TRUE;
        }//+++end+++ added by xxb, for new no voice res circuit,2005.07.28
    }

    return FALSE;
}

//+++START+++ Add by pgy SC-2370 for DASS2 Spy,2009/02/23
BOOL Spy_CheckDASS2Support()
{
	PSPYPCMINFO p ;
	PSPYDASS2    pSpyDass2 = &SpyInfo.SpyDASS2;
	int i;

	pSpyDass2->nMaxSpyPcm = 0; 

	for(i=0; i<SpyInfo.nMaxSpyPCM; i++)
	{
		p = &pSpyPCMInfo[i];
		if(p->wSpySSXType == SPY_DASS2)
		{
			pSpyDass2->pSpyPCMInfo[pSpyDass2->nMaxSpyPcm] = p;
			p->nSpyIsdnId = pSpyDass2->nMaxSpyPcm;
			pSpyDass2->nMaxSpyPcm ++;
		}
	}

	for (i=0; i<nMaxPcm; i++)
	{
		if (-1 != PcmInfo[i].nBId) {
			if((Board[PcmInfo[i].nBId].bRunAsSpy) && ((PcmInfo[i].nSSx == 3)))
				return TRUE;
		}
	}
	return FALSE;
}
//+++END+++ Add by pgy SC-2370 for DASS2 Spy,2009/02/23

BOOL Spy_CheckSS1Support()
{
    PSPYSS1    pSpySs1 = &SpyInfo.SpySS1;
    PSPYPCMINFO p;
    pSpySs1->nMaxSpyPcm = 0;
    int i;

    for (i = 0; i < SpyInfo.nMaxSpyPCM; i++)
    {
        p = &pSpyPCMInfo[i];

        if (p->wSpySSXType == SPY_SS1)
        {
            pSpySs1->pSpyPCMInfo[pSpySs1->nMaxSpyPcm] = p;
            pSpySs1->nMaxSpyPcm ++;
        }
    }

    for (i = 0; i < nMaxPcm; i++)
    {
        //+++begin+++ masked by xxb, for new no voice res circuit,2005.07.28
        // if((Board[PcmInfo[i].nBId].bRunAsSpy) && (PcmInfo[i].nSSx == 1))
        //  return TRUE;
        //+++end+++ masked by xxb, for new no voice res circuit,2005.07.28
        //+++begin+++ added by xxb, for new no voice res circuit,2005.07.28
        if (-1 != PcmInfo[i].nBId)
        {
            if ((Board[PcmInfo[i].nBId].bRunAsSpy) && (PcmInfo[i].nSSx == 1))
                return TRUE;
        }//+++end+++ added by xxb, for new no voice res circuit,2005.07.28
    }

    return FALSE;

}


//add by JK Shi for 10F, 监控状态输出, begin
int IsSpyPcm(int nLocPcm, int *nPcm)
{
    int i = 0, j = 1, nResult = 0;

    if (PcmInfo[nLocPcm].wSpyPcmId != 0xffff)
    {
        *nPcm = PcmInfo[nLocPcm].wSpyPcmId;
        nResult = 1;
    }


    return nResult;
}

//add by JK Shi for 10F, 监控状态输出, end

//+++start+++ added by cxq for SS7监控原始信令, 2007.07.31
int WINAPI SsmGetSs7SpyMsu(PUCHAR pucMsuBuf)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmGetSs7SpyMsu(0x%08lx): ", pucMsuBuf);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!bHandleSpy) return -1;

	if (pucMsuBuf==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : ppucMsuBuf is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
	
    UCHAR uc;

    int nResult = (int) FIFOPop(&Q_SPYSS7, &uc, pucMsuBuf);

    int nSsmGetSpySs7Msu = -100;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (nResult > 0)
        {
            nSsmGetSpySs7Msu = nResult;
            wsprintf(szDbgApi0, "return=%d", nResult);
            strcat(szDbgApi, szDbgApi0);

            if (nResult > 0)
            {
                wsprintf(szDbgApi0, ": data=");
                strcat(szDbgApi, szDbgApi0);
                int n = (nResult > 50) ? 50 : nResult;
                int k;
                PUCHAR pucMsu = pucMsuBuf;

                for (k = 0; k < n; k++)
                {
                    wsprintf(szDbgApi0, "%02x ", pucMsu[k]);
                    strcat(szDbgApi, szDbgApi0);
                }

                if (nResult > 50) strcat(szDbgApi, "......");

                //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
                OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
            }
        }
        else if (nSsmGetSpySs7Msu != nResult)
        {
            nSsmGetSpySs7Msu = nResult;
            APIDEBUG_RETURN_INT(nResult);
        }
    }

#endif
    return nResult;
}

//+++ end +++ added by cxq for SS7监控原始信令, 2007.07.31


int  Spy_GetConId(int nCic,char *pcCid)
{
	int nSpyCic = pAppSpyCIC[nCic].nSpyCic;
	int nSpyPcm = pAppSpyCIC[nCic].nSpyPcm;
	pcCid[0] = 0;

	PSPYCICINFO pSpyCicInfo = &pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic];

	if(pSpyCicInfo->wCICType == SPY_ISDN)
	{
		return SpyIsdnGetConId(nCic,pcCid);
	}

	return 0;

}
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
//将驱动程序收到的1帧消息输出到日志文件或者DebugView
void Ss7SpyPrintMsg(BYTE ucMsg_Direct, PUCHAR pucMsg_Data, WORD wMsg_Len,BOOL bUpdatePara)
{
	char	szLogFileName[MAX_PATH];
	char	szPcapFileName[MAX_PATH];
	char	szInPutDbgInfo[1024];
	char	szPcapFilePath[MAX_PATH];
	char	szFileForSeatch[MAX_PATH];
	char	buf[1024];
	HANDLE	hFileSearch;
	WIN32_FIND_DATA FileData;
	SYSTEMTIME		ttime,*t;
	BYTE bt[1024];
	t=&ttime;
	int	nFlushError=0;//add

	GetLocalTime(t);
	EnterCriticalSection(&DbgLog.csOpSpySs7LogFile);
	if (DbgLog.nSpySs7LogEnable==OUTPUT_TO_LOG&&t->wHour != DbgLog.nSpySs7LogOldHour
		||DbgLog.nSpySs7LogEnable==OUTPUT_TO_LOG&&DbgLog.nSpySs7LogOldHour==-1)//过了一个小时
	{
		
		if (++DbgLog.nSpySs7LogHourCnt>DbgLog.nLogCreatPeriod
			||DbgLog.nSpySs7LogOldHour==-1)//达到一个日志周期
		{
			DbgLog.nSpySs7LogHourCnt=1;
			if (DbgLog.lpSpySs7LogFileHandle)
			{
				fclose(DbgLog.lpSpySs7LogFileHandle);
			}
			if (++DbgLog.nSpySs7LogPeriodCnt>DbgLog.nLogMaxPeriod&&DbgLog.nLogMaxPeriod!=-1)//达到自动停止日志输出的最大周期数目
			{
				CloseLog(SHCTI_SPY_SS7_LOG);
				DbgLog.nSpySs7LogEnable=OUTPUT_DEBUG_NULL_EX;
				DbgLog.nSpySs7LogHourCnt=0;
				DbgLog.nSpySs7LogPeriodCnt=0;
				DbgLog.nSpySs7LogOldHour=-1;
				
			}
			else
			{
				if (DbgLog.nSpySs7LogPeriodCnt>DbgLog.nLogMaxKeep&&DbgLog.nLogMaxKeep!=-1)
				{
					DeleteFile(DbgLog.lpSpySs7LogFileList[(DbgLog.nSpySs7LogPeriodCnt-1)%DbgLog.nLogMaxKeep]);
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
				strcat(szFileForSeatch, "/ShCtiSpySs7Log");
#elif defined(OS_MSWIN)
				strcat(szFileForSeatch, "\\ShCtiSpySs7Log");
#endif
				hFileSearch = FindFirstFile(szFileForSeatch, &FileData);
				if (hFileSearch==INVALID_HANDLE_VALUE)
				{
					CreateDirectory(szFileForSeatch, NULL);
				}
				FindClose(hFileSearch);
#ifdef OS_LINUX
				sprintf(szLogFileName,"/ShCtiSpySs7_%04d%02d%02d%02d.log",t->wYear,t->wMonth,t->wDay,t->wHour);
#elif defined(OS_MSWIN)
				sprintf(szLogFileName,"\\ShCtiSpySs7_%04d%02d%02d%02d.log",t->wYear,t->wMonth,t->wDay,t->wHour);
#endif
				strcat(szFileForSeatch, szLogFileName);
				if (DbgLog.nLogMaxKeep!=-1)
				{
					strcpy(DbgLog.lpSpySs7LogFileList[(DbgLog.nSpySs7LogPeriodCnt-1)%DbgLog.nLogMaxKeep],szFileForSeatch);
				}
				if (DbgLog.bLogOverWrite==TRUE)
				{
					DbgLog.lpSpySs7LogFileHandle = fopen(szFileForSeatch,"w");
				} 
				else
				{
					DbgLog.lpSpySs7LogFileHandle = fopen(szFileForSeatch,"aw");
				}
			}
		}
		DbgLog.nSpySs7LogOldHour=t->wHour;
	}
	if (DbgLog.nSpySs7LogEnable==OUTPUT_TO_PCAPLOG&&t->wHour != DbgLog.nSpySs7LogOldHour
		||DbgLog.nSpySs7LogEnable==OUTPUT_TO_PCAPLOG&&DbgLog.nSpySs7LogOldHour==-1)//过了一个小时
	{
		
		if (++DbgLog.nSpySs7LogHourCnt>DbgLog.nLogCreatPeriod
			||DbgLog.nSpySs7LogOldHour==-1)//达到一个日志周期
		{
			DbgLog.nSpySs7LogHourCnt=1;
			if (DbgLog.pSS7PcapFile)
			{
				fclose(DbgLog.pSS7PcapFile);
			}
			if (++DbgLog.nSpySs7LogPeriodCnt>DbgLog.nLogMaxPeriod&&DbgLog.nLogMaxPeriod!=-1)//达到自动停止日志输出的最大周期数目
			{
				CloseLog(SHCTI_SPY_SS7_LOG);
				DbgLog.nSpySs7LogEnable=OUTPUT_DEBUG_NULL_EX;
				DbgLog.nSpySs7LogHourCnt=0;
				DbgLog.nSpySs7LogPeriodCnt=0;
				DbgLog.nSpySs7LogOldHour=-1;
				
			}
			else
			{
				if (DbgLog.nSpySs7LogPeriodCnt>DbgLog.nLogMaxKeep&&DbgLog.nLogMaxKeep!=-1)
				{
					DeleteFile(DbgLog.lpSS7PcapFileList[(DbgLog.nSpySs7LogPeriodCnt-1)%DbgLog.nLogMaxKeep]);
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
				strcat(szFileForSeatch, "/ShCtiSpySs7Log");
#elif defined(OS_MSWIN)
				strcat(szFileForSeatch, "\\ShCtiSpySs7Log");
#endif
				hFileSearch = FindFirstFile(szFileForSeatch, &FileData);
				if (hFileSearch==INVALID_HANDLE_VALUE)
				{
					CreateDirectory(szFileForSeatch, NULL);
				}
				FindClose(hFileSearch);
#ifdef OS_LINUX
				sprintf(szPcapFileName,"/ShCtiSpySs7_%04d%02d%02d%02d.pcap",t->wYear,t->wMonth,t->wDay,t->wHour);
#elif defined(OS_MSWIN)
				sprintf(szPcapFileName,"\\ShCtiSpySs7_%04d%02d%02d%02d.pcap",t->wYear,t->wMonth,t->wDay,t->wHour);
#endif
				strcpy(szPcapFilePath,szFileForSeatch);
				strcat(szPcapFilePath, szPcapFileName);
				if (DbgLog.nLogMaxKeep!=-1)
				{
					strcpy(DbgLog.lpSS7PcapFileList[(DbgLog.nSpySs7LogPeriodCnt-1)%DbgLog.nLogMaxKeep],szFileForSeatch);
				}
				if (DbgLog.bLogOverWrite==TRUE)
				{
					DbgLog.pSS7PcapFile = fopen(szPcapFilePath,"wb");
					init_pcap_file(DbgLog.pSS7PcapFile,141);
				} 
				else
					{
						FILE *stream;
						if ((stream  = fopen(szPcapFilePath, "r" )) == NULL)
						{
							DbgLog.pSS7PcapFile = fopen(szPcapFilePath,"ab");
							init_pcap_file(DbgLog.pSS7PcapFile,141);
						}
						else
						{
							fclose(stream);
							DbgLog.pSS7PcapFile = fopen(szPcapFilePath,"ab");
						}
						
					}
			}
		}
		DbgLog.nSpySs7LogOldHour=t->wHour;
	}
	LeaveCriticalSection(&DbgLog.csOpSpySs7LogFile);
	
	if(bUpdatePara == TRUE) return;//更新日志相关控制变量

	//获取输出的信息
	memset(buf,0,1024);
	for(int i=0;i<wMsg_Len;i++)
	{
		wsprintf(buf+i*3," %02x ",(unsigned char )*(pucMsg_Data+i));
	}


	//输出信息到日志文件或者DebugView
	if(DbgLog.nSpySs7LogEnable==OUTPUT_TO_LOG)//写入日志文件
	{
		EnterCriticalSection(&DbgLog.csOpSpySs7LogFile);
		if(DbgLog.lpSpySs7LogFileHandle)//检查文件句柄
		{
			fprintf(DbgLog.lpSpySs7LogFileHandle,"[%d] [%02d:%02d:%02d:%03d] %s\n",		\
				ucMsg_Direct,t->wHour,t->wMinute,t->wSecond,t->wMilliseconds,buf);
			nFlushError=fflush(DbgLog.lpSpySs7LogFileHandle);
		}
		LeaveCriticalSection(&DbgLog.csOpSpySs7LogFile);
	}
	else if (DbgLog.nSpySs7LogEnable==OUTPUT_TO_PCAPLOG)
	{
			EnterCriticalSection(&DbgLog.csOpSpySs7LogFile);
			ZeroMemory(bt,1024);
			pchartobyte(buf,bt);
			dump_pcap(DbgLog.pSS7PcapFile,(strlen(buf))/3,bt);
			LeaveCriticalSection(&DbgLog.csOpSpySs7LogFile);
	}
	else if(DbgLog.nSpySs7LogEnable==OUTPUT_TO_DEBUGVIEW)//输出到DebugView
	{
		wsprintf(szInPutDbgInfo,"[%d] [%02d:%02d:%02d:%03d] %s\n",		\
				ucMsg_Direct,t->wHour,t->wMinute,t->wSecond,t->wMilliseconds,buf);
		OutputDebugString(szInPutDbgInfo);
	}

	if(nFlushError!=0)
		DbgLog.nSpySs7LogEnable=0;

}
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

/*
 * Copyright @2003,杭州三汇信息工程有限公司语音开发部
 * All rights reserved.
 *
 * 文件名称：SpyTup.cpp
 * 摘    要：SS7信令监控。
 *
 * 当前版本：4.0
 * 作    者：欧阳添倍
 * 完成日期：2003年06月20日
*/
#include "platform/compat.h"
#include "pcm.h"
#include "shssm.h"
#include "Spy.h"
#include "mcmmn/Ss7Msu.h"

BOOL Spy_TupOnEvent(WORD wEvent, PCH_INFO pCh, PUCHAR pucData, WORD wDataLen, UCHAR ucFlag);
void Spy_TupGenerateEvent(PSPYLINKSET p, WORD wEvent, PUCHAR pucData, WORD wDataLen, UCHAR ucFlag);

void Spy_TupToStep(PCH_INFO pCh, WORD wStep)
{
	int nSpyPcm, nSpyCic;

    nSpyCic = pCh->nSpyCic;
    nSpyPcm = pCh->nSpyPcm;	

	//+++start+++ added by fw for SC-4666, 防止越界访问, 2010.4.28
	if ((nSpyPcm < 0) || (nSpyCic < 0))
	{
		pCh->CallOp.wCallStep = wStep;
		return;
	}
	//+++end+++ added by fw for SC-4666, 2010.4.28	

    if (wStep != S_SPY_STANDBY)//状态改变说明该通道是来话通道
    {
//         int nSpyPcm, nSpyCic;	//masked by fw for SC-4666, 2010.4.28
//         nSpyCic = pCh->nSpyCic;
//         nSpyPcm = pCh->nSpyPcm;
        pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic].pCallInCh = pCh;
    }

    if ((pCh->CallOp.wCallStep != wStep) && (wStep == S_SPY_STANDBY))
    {
        //ClearRxDtmfBuf(pCh);
//         int nSpyPcm, nSpyCic;	//masked by fw for SC-4666, 2010.4.28
//         nSpyPcm = pCh->nSpyPcm;
//         nSpyCic = pCh->nSpyCic;
        ClearRxDtmfBuf(pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic].pCh[0]);
        ClearRxDtmfBuf(pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic].pCh[1]);

    }

    //+++START+++ added by LCL for TUP在spy模式下需要打开AlwaysEnableRxDtmf才能收DTMF的BUG，2005.06.30
    if (wStep == S_SPY_TALKING)
    {
//        int nSpyPcm, nSpyCic;		//masked by fw for SC-4666, 2010.4.28
        PCH_INFO pChTemp;
//         nSpyPcm = pCh->nSpyPcm;
//         nSpyCic = pCh->nSpyCic;

        pChTemp = pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic].pCh[0];
		//+++START+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/30
		if(pChTemp->bEnOpTA && !pChTemp->bEnTAHandler)
		{
			ClearToneAnalyzeResult(pChTemp);
			StartToneAnalyze(pChTemp,NULL);	//Start TA
		}
		//+++END+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/30
        if (!pChTemp->ucAlwaysRxDtmf)EnableRxDtmf(pChTemp, TRUE);

        pChTemp = pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic].pCh[1];
		//+++START+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/30
		if(pChTemp->bEnOpTA && !pChTemp->bEnTAHandler)
		{
			ClearToneAnalyzeResult(pChTemp);
			StartToneAnalyze(pChTemp,NULL);	//Start TA
		}
		//+++END+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/30
        if (!pChTemp->ucAlwaysRxDtmf)EnableRxDtmf(pChTemp, TRUE);
    }
    else if (pCh->CallOp.wCallStep == S_SPY_TALKING)
    {
        int nSpyPcm, nSpyCic;
        PCH_INFO pChTemp;
        nSpyPcm = pCh->nSpyPcm;
        nSpyCic = pCh->nSpyCic;

        pChTemp = pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic].pCh[0];
		//+++START+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/30
		if(pChTemp->bEnOpTA && !pChTemp->bEnTAHandler)
		{
			ClearToneAnalyzeResult(pChTemp);
			StartToneAnalyze(pChTemp,NULL);	//Start TA
		}
		//+++END+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/30
        if (!pChTemp->ucAlwaysRxDtmf)EnableRxDtmf(pChTemp, FALSE);

        pChTemp = pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic].pCh[1];
		//+++START+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/30
		if(pChTemp->bEnOpTA && !pChTemp->bEnTAHandler)
		{
			ClearToneAnalyzeResult(pChTemp);
			StartToneAnalyze(pChTemp,NULL);	//Start TA
		}
		//+++END+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/30
        if (!pChTemp->ucAlwaysRxDtmf)EnableRxDtmf(pChTemp, FALSE);
    }

    //+++ END +++ added by LCL for TUP在spy模式下需要打开AlwaysEnableRxDtmf才能收DTMF的BUG，2005.06.30

    pCh->CallOp.wCallStep = wStep;

    pCh->BargeInOp.bIsNoSound=FALSE;
	pCh->BargeInOp.dwNoSoundCnt=0L;
    return;
}

int Spy_GetPcmNo(PSPYLINKSET p, WORD wCIC_PCM)
{
    //PSPY_CIC_PCM pSpyCICPCM = &SpyInfo.SpyLinkSet.Spy_CIC_PCM;
    PSPY_CIC_PCM pSpyCICPCM = &p->Spy_CIC_PCM;

    for (int i = 0; i < pSpyCICPCM->nMaxSpyPcm; i++)
    {
        if (pSpyCICPCM->nCIC_PCM[i] == (int)wCIC_PCM)
            return i;
    }

    return -1;

}

BOOL Spy_SaveIAMorIAI(PCH_INFO pCh, PUCHAR pucData)
{
    UCHAR uc1stPointerOctet;
    WORD i, r, m, wAddrLen, j;
    PCALL_OP pCall = &(pCh->CallOp);
    PUCHAR  pU    = pucData + sizeof(TUP_HEAD);
    PTUP_HEAD   pH    = (PTUP_HEAD)pucData;
    CHAR cRxCallerId;

    //clear phone number receiving buffer

    pCall->nRxCallerIdPos = 0;
    pCall->nRxPhoNumPos = 0;
    pCall->nRx1stPhoNumPos = 0;// added by xxb,2002.5.17
    pCall->nRxCallerIdLen = 0;
    memset(pCall->szRxCallerIdBuf, 0, RxCallerIdBUFSIZE);

    pCall->btSigKD = pCall->btSigKA = *pU;
    pU += 2;


    // retrieve phone number and save them

    if ((wAddrLen = (((*pU) & 0xf0) >> 4)) >= RxPhoNumBUFSIZE) return FALSE;

    pU++;

    for (i = 0; i < wAddrLen; i++)
    {
        r = i % 2;
        m = i / 2;
        pCall->pcRxPhoNumBuf[i] = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);
    }

    pCall->nRxPhoNumPos = wAddrLen;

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
            wAddrLen = ((*pU) & 0xf0) >> 4;
            pU++;

            // modify by xxb,2002.5.27 begin

            if (wAddrLen >= RxCallerIdBUFSIZE) //error occured
            {
                pCall->nRxCallerIdLen = 0;
                return FALSE;
            }

            for (i = 0, j = 0; i < wAddrLen; i++)
            {
                r = i % 2;
                m = i / 2;
                cRxCallerId = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

                if (cRxCallerId >= '0' && cRxCallerId <= '9')
                {
                    pCall->szRxCallerIdBuf[j++] = cRxCallerId;
                }
            }

            pCall->nRxCallerIdLen = j;

            pU += (wAddrLen + 1) / 2;
            // modify by xxb,2002.5.27 end
        }//+++END+++ Appended by xxb, for IAI主叫信息由附加主叫信息位指示,2003.11.27

        if (uc1stPointerOctet&0x10) // caller-ID field is supplied
        {
            wAddrLen = ((*pU) & 0xf0) >> 4;
            pU++;

            // modify by xxb,2002.5.27 begin

            if (wAddrLen >= RxCallerIdBUFSIZE) //error occured
            {
                pCall->nRxCallerIdLen = 0;
                return FALSE;
            }

            for (i = 0, j = 0; i < wAddrLen; i++)
            {
                r = i % 2;
                m = i / 2;
                cRxCallerId = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

                if (cRxCallerId >= '0' && cRxCallerId <= '9')
                {
                    pCall->szRxCallerIdBuf[j++] = cRxCallerId;
                }
            }

            pCall->nRxCallerIdLen = j;

            pU += (wAddrLen + 1) / 2;
            // modify by xxb,2002.5.27 end
        }

        // retrieve orginal callee address information
        if (uc1stPointerOctet&0x20) // orginal callee address field is supplied
        {

            // added by xxb,2002.5.17 begin
            pCall->nRx1stPhoNumPos = ((*pU) & 0xf0) >> 4;
            pU++;

            if (pCall->nRx1stPhoNumPos >= RxPhoNumBUFSIZE) //error occured
            {
                pCall->nRx1stPhoNumPos = 0;
                return FALSE;
            }

            for (i = 0; i < pCall->nRx1stPhoNumPos; i++)
            {
                r = i % 2;
                m = i / 2;
                pCall->pcRx1stPhoNumBuf[i] = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);
            }
        }
    }

    return TRUE;
}

void Spy_SaveInfoGSM(PCH_INFO pCh, PUCHAR pucData)
{
    UCHAR flag, r, m, i;
    WORD wAddrLen;
    PUCHAR  pU = pucData + sizeof(TUP_HEAD);
    PCALL_OP pCall = &(pCh->CallOp);
    char cRxCallerId;

    flag = *pU;    // retrieve “响应类型表示语”
    pU++;

    if (flag&0x01) //响应类型表示语/比特A：主叫用户类别表示语
    {
        pU++;
    }


    if (flag&0x02) //响应类型表示语/比特B：主叫用户线标识表示语
    {
        wAddrLen = ((*pU) & 0xf0) >> 4;
        pU++;

        for (i = 0; i < wAddrLen; i++)
        {
            r = i % 2;
            m = i / 2;
            cRxCallerId = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

            if (cRxCallerId >= '0' && cRxCallerId <= '9')
                pCall->szRxCallerIdBuf[pCall->nRxCallerIdLen++] = cRxCallerId;
        }

        pU += (wAddrLen + 1) / 2;
    }
}

void Spy_AppendRxPhoNumFromSAO(PCALL_OP pCall, PUCHAR pucPhoNum)
{
    PUCHAR pU = pucPhoNum + sizeof(TUP_HEAD);
    pCall->pcRxPhoNumBuf[pCall->nRxPhoNumPos++] = 0x30 + ((*pU) & 0x0f);
}


void Spy_AppendRxPhoNumFromSAM(PCALL_OP pCall, PUCHAR pucPhoNum)
{
    UCHAR r, i, u, len;
    PUCHAR pU = pucPhoNum + sizeof(TUP_HEAD);

    len = ((*pU) & 0xf0) >> 4;
    pU++;

    for (i = 0, u = *pU; i < len; i++)
    {
        r = i % 2;
        u = *pU;
        pCall->pcRxPhoNumBuf[pCall->nRxPhoNumPos++] = 0x30 + (r ? (u & 0xf0) >> 4 : (u & 0x0f));

        if (r == 1) pU++;
    }
}


BOOL Spy_TUPDispatch(UCHAR ucLocalPcmNo, PUCHAR pucData, WORD wDataLen)
{
    int i;
    WORD * p = (WORD *)(pucData + 1);
    WORD wCIC_PCM = (WORD)(p[3] & 0x0fe0) >> 5;
    WORD wCic     = (WORD)(p[3] & 0x001f);

    WORD wCicIndex = 0xFFFF;

	PPCM_INFO pPcm; //Add by pgy SC-3438 60b fj spy 31 voc,2009/08/26
	UCHAR ucRealLocalPcmNo; //Add by pgy SC-3438 60b fj spy 31 voc,2009/08/26

    UCHAR ucFlag = PcmInfo[ucLocalPcmNo].ucFlag;

    PSPYLINKSET pSpyLinkSet = &SpyInfo.pSpyLinkSet[pSpyPCMInfo[PcmInfo[ucLocalPcmNo].wSpyPcmId].nIdxSpyLinkSet];

    //PSPY_CIC_PCM pSpyCICPCM = &SpyInfo.SpyLinkSet.Spy_CIC_PCM;
    PSPY_CIC_PCM pSpyCICPCM = &pSpyLinkSet->Spy_CIC_PCM;

    if ((i = Spy_GetPcmNo(pSpyLinkSet, wCIC_PCM)) != -1)
    {
		 //Add by pgy SC-3438 60b fj spy 31 voc,2009/08/26
		ucRealLocalPcmNo=pSpyPCMInfo[pSpyCICPCM->nSpyPcmNum[i]].SingleSpyPcmInfo[0].ucLocalPcmNo;
		pPcm=&PcmInfo[ucRealLocalPcmNo];
		if (pPcm->wMaxChOnPcm == 31)	//Only support E1 SS7 now! not support ISDN T1 spy!
		{
			wCicIndex=wCic-1;
			if (wCicIndex == 0xFFFF)
				return TRUE;
		}
		else
		{
			if (wCic < PcmInfo[ucRealLocalPcmNo].nSs7SignalingTS)
			{
				wCicIndex = wCic - 1;
			}
			else if (wCic > PcmInfo[ucRealLocalPcmNo].nSs7SignalingTS)
			{
				wCicIndex = wCic - 2;
			}
			if (wCicIndex == 0xFFFF)
				return TRUE;	
		}
		 //Add by pgy SC-3438 60b fj spy 31 voc,2009/08/26

        if ((pucData[9] & 0x0f) == 0x08)//电路群消息
        {
            Spy_TupGenerateEvent(pSpyLinkSet, E_SPY_RCV_MSU, pucData, wDataLen, ucFlag);
        }
        else
        {
            Spy_TupOnEvent(E_SPY_RCV_MSU,
                           pSpyPCMInfo[pSpyCICPCM->nSpyPcmNum[i]].SpyCICInfo[wCicIndex].pCh[0],
                           pucData, wDataLen, ucFlag);

            Spy_TupOnEvent(E_SPY_RCV_MSU,
                           pSpyPCMInfo[pSpyCICPCM->nSpyPcmNum[i]].SpyCICInfo[wCicIndex].pCh[1],
                           pucData, wDataLen, 1 - ucFlag);
        }
    }

    return TRUE;
}

BOOL Spy_TUPDispatch2(UCHAR ucLocalPcmNo, PUCHAR pucData, WORD wDataLen)
{
    WORD wCicIndex = 0xFFFF;
	
	PPCM_INFO pPcm; //Add by pgy SC-3438 60b fj spy 31 voc,2009/08/26
	UCHAR ucRealLocalPcmNo; //Add by pgy SC-3438 60b fj spy 31 voc,2009/08/26
	
	WORD wCic=-1;
	
	//获取用户自定义CIC映射
	int nLocalTs=-1;
	int nLocalPcm=-1;
	nLocalPcm=Spy_GetCicMap(pucData,wDataLen,&nLocalTs,0);
	if (nLocalPcm == -1 || nLocalTs == -1)
	{
		return FALSE;
	}
	else
	{
		ucLocalPcmNo=nLocalPcm;
		wCic=nLocalTs;
	}
	
	if (ucLocalPcmNo >= nMaxPcm || PcmInfo[ucLocalPcmNo].wSpyPcmId == 0xFFFF)	//非有效的pcm或者非监控pcm
	{
		return -1;
	}
	
	
    UCHAR ucFlag = PcmInfo[ucLocalPcmNo].ucFlag;
	
    PSPYLINKSET pSpyLinkSet = &SpyInfo.pSpyLinkSet[pSpyPCMInfo[PcmInfo[ucLocalPcmNo].wSpyPcmId].nIdxSpyLinkSet];
	
    //PSPY_CIC_PCM pSpyCICPCM = &SpyInfo.SpyLinkSet.Spy_CIC_PCM;
    PSPY_CIC_PCM pSpyCICPCM = &pSpyLinkSet->Spy_CIC_PCM;
	
	
	//Add by pgy SC-3438 60b fj spy 31 voc,2009/08/26
	ucRealLocalPcmNo=ucLocalPcmNo;//pSpyPCMInfo[i].SingleSpyPcmInfo[0].ucLocalPcmNo;

	pPcm=&PcmInfo[ucRealLocalPcmNo];
	if (pPcm->wMaxChOnPcm == 31)	//Only support E1 SS7 now! not support ISDN T1 spy!
	{
		wCicIndex=wCic-1;
		if (wCicIndex == 0xFFFF)
			return TRUE;
	}
	else
	{
		if (wCic < PcmInfo[ucRealLocalPcmNo].nSs7SignalingTS)
		{
			wCicIndex = wCic - 1;
		}
		else if (wCic > PcmInfo[ucRealLocalPcmNo].nSs7SignalingTS)
		{
			wCicIndex = wCic - 2;
		}
		if (wCicIndex == 0xFFFF)
			return TRUE;
	}	//Add by pgy SC-3438 60b fj spy 31 voc,2009/08/26
	
	
	if ((pucData[9] & 0x0f) == 0x08)//电路群消息
	{
		Spy_TupGenerateEvent(pSpyLinkSet, E_SPY_RCV_MSU, pucData, wDataLen, ucFlag);
	}
	else
	{
		Spy_TupOnEvent(E_SPY_RCV_MSU,
			pSpyPCMInfo[PcmInfo[ucLocalPcmNo].wSpyPcmId].SpyCICInfo[wCicIndex].pCh[0],
			pucData, wDataLen, ucFlag);
		
		Spy_TupOnEvent(E_SPY_RCV_MSU,
			pSpyPCMInfo[PcmInfo[ucLocalPcmNo].wSpyPcmId].SpyCICInfo[wCicIndex].pCh[1],
			pucData, wDataLen, 1 - ucFlag);
		
	}
	
    return TRUE;
}


BOOL Spy_TupOnEvent(WORD wEvent, PCH_INFO pCh, PUCHAR pucData, WORD wDataLen, UCHAR ucFlag)
{
    PTUP_HEAD p = (PTUP_HEAD)pucData;

    switch (wEvent)
    {
    case E_SPY_RCV_MSU:

        switch (p->ucH1H0)
        {
        case C_TUP_IAI://初始地址信号
        case C_TUP_IAM:

            if (ucFlag == 0) //&& (pCh->CallOp.wCallStep==S_SPY_STANDBY))
            {
                Spy_TupToStep(pCh, S_SPY_RCVPHONUM);
                Spy_SaveIAMorIAI(pCh, pucData);
            }

            /*
            if ((ucFlag==0) && (pCh->CallOp.wCallStep==S_SPY_STANDBY))
            {
             Spy_TupToStep(pCh,S_SPY_RCVPHONUM);
             Spy_SaveIAMorIAI(pCh,pucData);
            }*/

            break;

        case C_TUP_SAO://追加号码
        case C_TUP_SAM:
        case C_TUP_GSM:
            if ((ucFlag == 0) && (pCh->CallOp.wCallStep == S_SPY_RCVPHONUM))
            {
                switch (p->ucH1H0)
                {
                case C_TUP_SAO:
                    Spy_AppendRxPhoNumFromSAO(&pCh->CallOp, pucData);
                    break;

                case C_TUP_SAM:
                    Spy_AppendRxPhoNumFromSAM(&pCh->CallOp, pucData);
                    break;

                case C_TUP_GSM:
                    Spy_SaveInfoGSM(pCh, pucData);
                    break;
                }
            }

            break;

        case C_TUP_ACM:

            if ((ucFlag == 1) && (pCh->CallOp.wCallStep == S_SPY_RCVPHONUM))
            {
                Spy_TupToStep(pCh, S_SPY_RINGING);
                pCh->CallOp.btSigKB = *(pucData + sizeof(TUP_HEAD));
            }//收到反方向的ACM消息

            //if ((ucFlag==0) && (pCh->CallOp.wCallStep==S_SPY_RCVPHONUM))
            if ((ucFlag == 0) || (pCh->CallOp.wCallStep == S_SPY_TALKING))
            {
                Spy_TupToStep(pCh, S_SPY_STANDBY);
            }//收到同方向的ACM消息

            break;

        case C_TUP_GRQ:
            if (ucFlag == 0)//收到同方向的GRQ消息
                Spy_TupToStep(pCh, S_SPY_STANDBY);

            break;

        case C_TUP_ANC://应答消息，计费、免费、未说明
        case C_TUP_ANN:
        case C_TUP_ANU:
            if ((ucFlag == 1) &&
                    ((pCh->CallOp.wCallStep == S_SPY_RINGING)   ||
                     (pCh->CallOp.wCallStep == S_SPY_RCVPHONUM) ||
                     (pCh->CallOp.wCallStep == S_SPY_TALKING)))
            {
                Spy_TupToStep(pCh, S_SPY_TALKING);
            }
            else
                Spy_TupToStep(pCh, S_SPY_STANDBY);

            //if(ucFlag == 0)//收到同方向的被叫摘机消息
            //{
            // Spy_TupToStep(pCh,S_CALL_STANDBY);
            //}
            break;

        case C_TUP_CCL://主叫挂机信号
        case C_TUP_CLF://主叫拆线信号
        case C_TUP_RSC://电路复原消息
        case C_TUP_GRS://电路群复原消息
        case C_TUP_ADI://后向建立不成功(UBM)消息
        case C_TUP_SEC:
        case C_TUP_CGC:
        case C_TUP_NNC:
        case C_TUP_CFL:
        case C_TUP_SSB:
        case C_TUP_UNN:
        case C_TUP_LOS:
        case C_TUP_SST:
        case C_TUP_ACB:
        case C_TUP_DPN:
        case C_TUP_EUM:
        case C_TUP_SLB://国内后向建立不成功(NUB)消息
        case C_TUP_STB:
        case C_TUP_CBK://被叫挂机
        case C_TUP_RLG:
            Spy_TupToStep(pCh, S_SPY_STANDBY);

            break;
        }

        break;

    case E_SPY_MTP3_UNUSABLE:
        Spy_TupToStep(pCh, S_SPY_STANDBY);
        pCh->CallOp.wCallStep = S_SPY_STANDBY;
        break;

    default:
        break;
    }

	pCh->BargeInOp.bIsNoSound=FALSE;
	pCh->BargeInOp.dwNoSoundCnt=0L;
    return TRUE;
}


//产生群消息
void Spy_TupGenerateEvent(PSPYLINKSET pLS, WORD wEvent, PUCHAR pucData, WORD wDataLen, UCHAR ucFlag)
{
    int i, j;
// PSPY_CIC_PCM pSpyCICPCM = &SpyInfo.SpyLinkSet.Spy_CIC_PCM;
    PSPY_CIC_PCM pSpyCICPCM = &pLS->Spy_CIC_PCM;
    WORD wCIC_PCM;
    WORD wCic;
    PTUP_HEAD p;
    PSPYPCMINFO pS;
    PSPYCICINFO pCic;
    //+++START+++ Add by pgy DPC-1 support DTP-120C serial cards,2009/01/05
    int nBId;
    UCHAR ucLclPcmNo;
    PPCM_INFO pPcm;
    //+++END+++ Add by pgy DPC-1 support DTP-120C serial cards,2009/01/05

    switch (wEvent)
    {
    case E_SPY_RCV_MSU:
        p = (PTUP_HEAD)pucData;

        wCIC_PCM = (p->wCic & 0x0fe0) >> 5;
        wCic     = p->wCic & 0x001f;
        i = Spy_GetPcmNo(pLS, wCIC_PCM);

        if (i == -1) return;

        pS = &pSpyPCMInfo[pSpyCICPCM->nSpyPcmNum[i]];

        switch (p->ucH1H0)
        {
        case C_TUP_GRS:

            if (pucData[10] == 0)
            {
                pCic = pS->SpyCICInfo;

                for (int j = 0; j < 30; j++)
                {

                    Spy_TupOnEvent(E_SPY_RCV_MSU,
                                   pCic->pCh[0],
                                   pucData, wDataLen, ucFlag);

                    Spy_TupOnEvent(E_SPY_RCV_MSU,
                                   pCic->pCh[1],
                                   pucData, wDataLen, 1 - ucFlag);
                    pCic ++;
                }

            }
            else
            {
                UCHAR ucRange = *(pucData + sizeof(TUP_HEAD));

                if (ucRange > 29)
                    ucRange = 29;

                for (j = 0; j < ucRange + 1; j++)
                {
                    WORD wCicIndex;

                    if (PcmInfo[pS->SingleSpyPcmInfo[0].ucLocalPcmNo].nSs7SignalingTS == 1)
                    {
                        wCicIndex = j + wCic - 2;
                    }
                    else
                    {
                        if (j + wCic < 16)
                            wCicIndex = j + wCic - 1;
                        else
                            wCicIndex = j + wCic - 2;
                    }

                    Spy_TupOnEvent(E_SPY_RCV_MSU,

                                   pS->SpyCICInfo[wCicIndex].pCh[0],
                                   pucData, wDataLen, ucFlag);

                    Spy_TupOnEvent(E_SPY_RCV_MSU,
                                   pS->SpyCICInfo[wCicIndex].pCh[1],
                                   pucData, wDataLen, 1 - ucFlag);

                }
            }

            break;

        default:
            return;
        }

        break;

    case E_SPY_MTP3_UNUSABLE:

        for (i = 0; i < pLS->Spy_CIC_PCM.nMaxSpyPcm; i++)
        {
            //+++START+++ Add by pgy DPC-1 support DTP-120C serial cards,2009/01/05
            pS = &pSpyPCMInfo[i];
            ucLclPcmNo   = pS->SingleSpyPcmInfo[0].ucLocalPcmNo;
            pPcm = &PcmInfo[ucLclPcmNo];
            nBId = pPcm->nBId;
            //+++END+++ Add by pgy DPC-1 support DTP-120C serial cards,2009/01/05

            for (j = 0; j < (Board[nBId].bUseT1 ? 23 : 30); j++) //Modify by pgy DPC-1 support DTP-120C serial cards,2009/01/05
            {
                Spy_TupOnEvent(E_SPY_MTP3_UNUSABLE,
                               pSpyPCMInfo[pSpyCICPCM->nSpyPcmNum[i]].SpyCICInfo[j].pCh[0],
                               NULL, 0, 0);

                Spy_TupOnEvent(E_SPY_MTP3_UNUSABLE,
                               pSpyPCMInfo[pSpyCICPCM->nSpyPcmNum[i]].SpyCICInfo[j].pCh[1],
                               NULL, 0, 0);
            }
        }

        break;

    default:
        return;
    }
}


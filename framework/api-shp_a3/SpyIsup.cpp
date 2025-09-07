/*
 * Copyright @2003,杭州三汇信息工程有限公司语音开发部
 * All rights reserved.
 *
 * 文件名称：SpyIsup.cpp
 * 摘    要：ISUP监控。
 *
 * 当前版本：4.0
 * 作    者：殷小洪
 * 完成日期：2003年09月23日
*/

#include "pcm.h"
#include "shssm.h"
#include "Spy.h"
#include "mcmmn/Ss7Msu.h"
#include "Isup.h"

BOOL Spy_IsupOnEvent(WORD wEvent, PCH_INFO pCh, PUCHAR pucData, WORD wDataLen, UCHAR ucFlag);
void Spy_IsupGenerateEvent(PSPYLINKSET pLS, WORD wEvent, PUCHAR pucData, WORD wDataLen, UCHAR ucFlag);

void Spy_IsupToStep(PCH_INFO pCh, WORD wStep)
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

    if (wStep != S_SPY_STANDBY)  //状态改变说明该通道是来话通道
    {
        pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic].pCallInCh = pCh;
    }

    if ((pCh->CallOp.wCallStep != wStep) && (wStep == S_SPY_STANDBY))
    {
        ClearRxDtmfBuf(pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic].pCh[0]);
        ClearRxDtmfBuf(pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic].pCh[1]);
    }

    //+++START+++ added by LCL for ISUP在spy模式下需要打开AlwaysEnableRxDtmf才能收DTMF的BUG，2005.06.30
    if (wStep == S_SPY_TALKING)
    {
        PCH_INFO pChTemp;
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
        PCH_INFO pChTemp;
        pChTemp = pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic].pCh[0];
		//+++START+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/30
		if (pChTemp->bEnOpTA && pChTemp->bEnTAHandler)
		{
			ClearToneAnalyzeResult(pChTemp);
			CloseToneAnalyze(pChTemp,NULL);	//Close TA
		}
		//+++END+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/30
        if (!pChTemp->ucAlwaysRxDtmf)EnableRxDtmf(pChTemp, FALSE);

        pChTemp = pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic].pCh[1];
		//+++START+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/30
		if (pChTemp->bEnOpTA && pChTemp->bEnTAHandler)
		{
			ClearToneAnalyzeResult(pChTemp);
			CloseToneAnalyze(pChTemp,NULL);	//Close TA
		}
		//+++END+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/30
        if (!pChTemp->ucAlwaysRxDtmf)EnableRxDtmf(pChTemp, FALSE);
    }

    //+++ END +++ added by LCL for ISUP在spy模式下需要打开AlwaysEnableRxDtmf才能收DTMF的BUG，2005.06.30

    pCh->CallOp.wCallStep = wStep;

    pCh->BargeInOp.bIsNoSound=FALSE;
	pCh->BargeInOp.dwNoSoundCnt=0L;
    return;
}

int Spy_IsupGetPcmNo(PSPYLINKSET p, WORD wCIC_PCM)
{
    //PSPY_ISUP_CIC_PCM pSpyCICPCM = &SpyInfo.SpyLinkSet.Spy_ISUP_CIC_PCM;
    PSPY_ISUP_CIC_PCM pSpyCICPCM = &p->Spy_ISUP_CIC_PCM;

    for (int i = 0; i < pSpyCICPCM->nMaxSpyPcm; i++)
    {
        if (pSpyCICPCM->nCIC_PCM[i] == (int)wCIC_PCM)
            return i;
    }

    return -1;
}

BOOL Spy_IsupSaveIAM(PCH_INFO pCh, PUCHAR pucData, WORD wDataLen)
{
    UCHAR  u, r, m, k, j;
    WORD  w, wV, wAddrLen;
    PUCHAR  pU;
    PUCHAR  pucTemp;//added by cxq for Spy ISUP 取得第一被叫号码, 2007.06.22
    UCHAR  uch; //added by cxq for Spy ISUP 取得第一被叫号码, 2007.06.22
    PCALL_OP pCall = &(pCh->CallOp);

    pU = pucData + 18;
    wV = 18;

    //clear phone number receiving buffer
    pCall->nRxCallerIdPos = 0;
    pCall->nRx1stPhoNumPos = 0;
    pCall->nRxCallerIdLen = 0;
    pCall->nRxPhoNumPos = 0;
    memset(pCall->szRxCallerIdBuf, 0, RxCallerIdBUFSIZE);
    memset(pCall->pcRxPhoNumBuf, 0, RxPhoNumBUFSIZE);

    // retrieve phone number and save them
    w = *pU; //整个被叫号码数据段的长度
    pU++; wV++;
    u = *pU; //地址性质指示码
    pU++; wV++;
    r = *pU; //号码计划
    w -= 2;  //减去头上两个字节

    if (u & 0x80)
    {
        wAddrLen = 2 * w - 1;
    }
    else
    {
        wAddrLen = 2 * w;
    }

    if (wAddrLen > RxPhoNumBUFSIZE)
        return FALSE;

    pU++; wV++;

    //+++START+++ masked by yxh for ISUPSpyRcvNum, 2005.05.30
    /*
    for(u=0; u<wAddrLen; u++)
    {
     r = u % 2;
     m = u / 2;
     pCall->pcRxPhoNumBuf[u] = 0x30 + ((r==0)?(*(pU+m))&0x0f:((*(pU+m))&0xf0)>>4);
    }
    pCall->nRxPhoNumPos = wAddrLen;
    */
    //+++ END +++ masked by yxh for ISUPSpyRcvNum, 2005.05.30
    //+++START+++ added by yxh for ISUPSpyRcvNum, 2005.05.30
    for (u = 0, k = 0; u < wAddrLen; u++)
    {
        r = u % 2;
        m = u / 2;
        j = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

        if (j >= 0x30 && j <= 0x39)
        {
            pCall->pcRxPhoNumBuf[k++] = j;
        }
    }

    pCall->nRxPhoNumPos = k;

    //+++ END +++ added by yxh for ISUPSpyRcvNum, 2005.05.30
    pU += (wAddrLen + 1) / 2; wV += (wAddrLen + 1) / 2;

    while ((*pU) && (wV < wDataLen))
    {
        if (*pU == C_ISUP_PARAM_CGPN)
        {
            pU++; wV++;
            w = *pU; //主叫号码部分长度
            pU++; wV++;
            u = *pU; //地址性质指示码
            pU++; wV++; //号码计划
            w -= 2;  //减去头上两个字节

            if (u & 0x80)
            {
                wAddrLen = 2 * w - 1;
            }
            else
            {
                wAddrLen = 2 * w;
            }

            if (wAddrLen > RxCallerIdBUFSIZE)
                return FALSE;

            pU++; wV++;

            //+++START+++ masked by yxh for ISUPSpyRcvNum, 2005.05.30
            /*
            for(u=0; u<wAddrLen; u++)
            {
             r = u % 2;
             m = u / 2;
             pCall->szRxCallerIdBuf[u] = 0x30 + ((r==0)?(*(pU+m))&0x0f:((*(pU+m))&0xf0)>>4);
            }
            pCall->nRxCallerIdLen = wAddrLen;
            */
            //+++ END +++ masked by yxh for ISUPSpyRcvNum, 2005.05.30
            //+++START+++ added by yxh for ISUPSpyRcvNum, 2005.05.30
            for (u = 0, k = 0; u < wAddrLen; u++)
            {
                r = u % 2;
                m = u / 2;
                j = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

                if (j >= 0x30 && j <= 0x39)
                {
                    pCall->szRxCallerIdBuf[k++] = j;
                }
            }

            pCall->nRxCallerIdLen = k;

            //+++ END +++ added by yxh for ISUPSpyRcvNum, 2005.05.30
            pU += (wAddrLen + 1) / 2; wV += (wAddrLen + 1) / 2;
        }

        //+++start+++ added by cxq for Spy ISUP 取得第一被叫号码, 2007.06.22
        else if ((*pU) == C_ISUP_PARAM_OCN ||
                 ((*pU) == C_ISUP_PARAM_RGN))
        {
            wAddrLen = *(pU + 1);//参数长度
            pucTemp = pU + 4;

            k = 0;

            for (u = 0; u < wAddrLen - 2; u++)
            {
                uch = (*pucTemp) & 0x0f;

                if ((uch >= 0) && (uch <= 9))
                {
                    pCall->pcRx1stPhoNumBuf[k] = uch + 0x30;
                    k++;
                }

                if (((*(pU + 2)) & 0x80) && (u == wAddrLen - 3))
                    continue;

                uch = ((*pucTemp) & 0xf0) >> 4;

                if ((uch >= 0) && (uch <= 9))
                {
                    pCall->pcRx1stPhoNumBuf[k] = uch + 0x30;
                    k++;
                }

                pucTemp ++;
            }

            pCall->nRx1stPhoNumPos = k;

            pCall->pcRx1stPhoNumBuf[k] = 0;

            pU += wAddrLen + 2;
            wV += wAddrLen + 2;
        }

        //+++ end +++ added by cxq for Spy ISUP 取得第一被叫号码, 2007.06.22
        else
        {
            u = *pU; //参数
            pU++; wV++;
            w = *pU; //长度
            pU += w + 1; wV += w + 1;
        }
    }

    return TRUE;
}

BOOL Spy_IsupSaveSAM(PCH_INFO pCh, PUCHAR pucData, WORD wDataLen)
{
    UCHAR  u, r, m, g, k, j;
    WORD  w, wV, wAddrLen;
    PCALL_OP pCall = &(pCh->CallOp);
    PUCHAR  pU;

    pU = pucData + 11;
    wV = 11;

    u = *pU;
    pU += u; wV += u;
    w = *pU; //后续号码部分长度
    pU++; wV++;
    u = *pU; //奇偶位
    pU++; wV++;
    w--;  //减去一位

    if (u & 0x80)
    {
        wAddrLen = 2 * w - 1;
    }
    else
    {
        wAddrLen = 2 * w;
    }

    g = pCall->nRxPhoNumPos;

    if (g + wAddrLen > RxPhoNumBUFSIZE)
        return FALSE;

    //+++START+++ masked by yxh for ISUPSpyRcvNum, 2005.05.30
    /*
    for(u=0; u<wAddrLen; u++)
    {
     r = u % 2;
     m = u / 2;
     pCall->pcRxPhoNumBuf[g+u] = 0x30 + ((r==0)?(*(pU+m))&0x0f:((*(pU+m))&0xf0)>>4);
    }
    pCall->nRxPhoNumPos = g+wAddrLen;
    */
    //+++START+++ masked by yxh for ISUPSpyRcvNum, 2005.05.30
    //+++START+++ added by yxh for ISUPSpyRcvNum, 2005.05.30
    for (u = 0, k = 0; u < wAddrLen; u++)
    {
        r = u % 2;
        m = u / 2;
        j = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

        if (j >= 0x30 && j <= 0x39)
        {
            pCall->pcRxPhoNumBuf[g + k] = j;
            k++;
        }
    }

    pCall->nRxPhoNumPos = g + k;

    //+++ END +++ added by yxh for ISUPSpyRcvNum, 2005.05.30
    return TRUE;
}

BOOL Spy_IsupSaveINF(PCH_INFO pCh, PUCHAR pucData, WORD wDataLen)
{
    UCHAR  u, r, m, g, k, j;
    WORD  w, wV, wAddrLen;
    PCALL_OP pCall = &(pCh->CallOp);
    PUCHAR  pU;

    pU = pucData + 14;
    wV = 14;

    while ((*pU) && (wV < wDataLen))
    {
        if (*pU == C_ISUP_PARAM_CGPN)
        {
            pU++; wV++;
            w = *pU; //主叫号码部分长度
            pU++; wV++;
            u = *pU; //地址性质指示码
            pU++; wV++; //号码计划
            w -= 2;  //减去头上两个字节

            if (u & 0x80)
            {
                wAddrLen = 2 * w - 1;
            }
            else
            {
                wAddrLen = 2 * w;
            }

            g = pCall->nRxCallerIdLen;

            if ((g + wAddrLen) > RxCallerIdBUFSIZE)
                return FALSE;

            pU++; wV++;

            //+++START+++ masked by yxh for ISUPSpyRcvNum, 2005.05.30
            /*
            for(u=0; u<wAddrLen; u++)
            {
             r = u % 2;
             m = u / 2;
             pCall->szRxCallerIdBuf[g+u] = 0x30 + ((r==0)?(*(pU+m))&0x0f:((*(pU+m))&0xf0)>>4);
            }
            pCall->nRxCallerIdLen = g + wAddrLen;
            */
            //+++ END +++ masked by yxh for ISUPSpyRcvNum, 2005.05.30
            //+++START+++ added by yxh for ISUPSpyRcvNum, 2005.05.30
            for (u = 0, k = 0; u < wAddrLen; u++)
            {
                r = u % 2;
                m = u / 2;
                j = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

                if (j >= 0x30 && j <= 0x39)
                {
                    pCall->szRxCallerIdBuf[g + k] = j;
                    k++;
                }
            }

            pCall->nRxCallerIdLen = g + k;

            //+++ END +++ added by yxh for ISUPSpyRcvNum, 2005.05.30
            pU += (wAddrLen + 1) / 2; wV += (wAddrLen + 1) / 2;
        }
        else
        {
            u = *pU; //参数
            pU++; wV++;
            w = *pU; //长度
            pU += w + 1; wV += w + 1;
        }
    }

    return TRUE;
}

BOOL Spy_IsupDispatch(UCHAR ucLocalPcmNo, PUCHAR pucData, WORD wDataLen)
{
    int i;
    WORD * p = (WORD *)(pucData + 2);
    WORD wCIC_PCM = (WORD)(p[3] & 0x0fe0) >> 5;
    WORD wCic     = (WORD)(p[3] & 0x001f);
    UCHAR ucMsgNum;

	PPCM_INFO pPcm; //Add by pgy SC-3438 60b fj spy 31 voc,2009/08/26
	UCHAR ucRealLocalPcmNo; //Add by pgy SC-3438 60b fj spy 31 voc,2009/08/26,消息真正对应的本地pcm

    WORD wCicIndex = 0xFFFF;

    UCHAR ucFlag = PcmInfo[ucLocalPcmNo].ucFlag;

    PSPYLINKSET pSpyLinkSet = &SpyInfo.pSpyLinkSet[pSpyPCMInfo[PcmInfo[ucLocalPcmNo].wSpyPcmId].nIdxSpyLinkSet];

    //PSPY_ISUP_CIC_PCM pSpyCICPCM = &SpyInfo.SpyLinkSet.Spy_ISUP_CIC_PCM;
    PSPY_ISUP_CIC_PCM pSpyCICPCM = &pSpyLinkSet->Spy_ISUP_CIC_PCM;

    if ((i = Spy_IsupGetPcmNo(pSpyLinkSet, wCIC_PCM)) != -1)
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

        ucMsgNum = pucData[10];   //取出消息编号

        if ((ucMsgNum == C_ISUP_CQR) //群电路消息
                || (ucMsgNum == C_ISUP_GRS)
                || (ucMsgNum == C_ISUP_CGB)
                || (ucMsgNum == C_ISUP_CGU)
                || (ucMsgNum == C_ISUP_CGBA)
                || (ucMsgNum == C_ISUP_CGUA)
                || (ucMsgNum == C_ISUP_GRA)
                || (ucMsgNum == C_ISUP_CQM))
        {
            Spy_IsupGenerateEvent(pSpyLinkSet, E_SPY_RCV_MSU, pucData, wDataLen, ucFlag);
        }
        else
        {
            Spy_IsupOnEvent(E_SPY_RCV_MSU,
                            pSpyPCMInfo[pSpyCICPCM->nSpyPcmNum[i]].SpyCICInfo[wCicIndex].pCh[0],
                            pucData, wDataLen, ucFlag);

            Spy_IsupOnEvent(E_SPY_RCV_MSU,
                            pSpyPCMInfo[pSpyCICPCM->nSpyPcmNum[i]].SpyCICInfo[wCicIndex].pCh[1],
                            pucData, wDataLen, 1 - ucFlag);
        }
    }

    return TRUE;
}

BOOL Spy_IsupDispatch2(UCHAR ucLocalPcmNo, PUCHAR pucData, WORD wDataLen)
{
    UCHAR ucMsgNum;

	PPCM_INFO pPcm; //Add by pgy SC-3438 60b fj spy 31 voc,2009/08/26
	UCHAR ucRealLocalPcmNo; //Add by pgy SC-3438 60b fj spy 31 voc,2009/08/26,消息真正对应的本地pcm

    WORD wCicIndex = 0xFFFF;

	WORD wCic=-1;

	//获取用户自定义CIC映射
	int nLocalTs=-1;
	int nLocalPcm=-1;
	nLocalPcm=Spy_GetCicMap(pucData,wDataLen,&nLocalTs,1);
	if (nLocalPcm == -1 || nLocalTs == -1)
	{
		return FALSE;
	}
	else
	{
		ucLocalPcmNo=nLocalPcm;
		wCic=nLocalTs;
	}

	if (ucLocalPcmNo >= nMaxPcm || PcmInfo[ucLocalPcmNo].wSpyPcmId == 0xFFFF) //非有效的pcm或者非监控pcm
	{
		return -1;
	}


    UCHAR ucFlag = PcmInfo[ucLocalPcmNo].ucFlag;

    PSPYLINKSET pSpyLinkSet = &SpyInfo.pSpyLinkSet[pSpyPCMInfo[PcmInfo[ucLocalPcmNo].wSpyPcmId].nIdxSpyLinkSet];

    //PSPY_ISUP_CIC_PCM pSpyCICPCM = &SpyInfo.SpyLinkSet.Spy_ISUP_CIC_PCM;
    PSPY_ISUP_CIC_PCM pSpyCICPCM = &pSpyLinkSet->Spy_ISUP_CIC_PCM;


	//Add by pgy SC-3438 60b fj spy 31 voc,2009/08/26
	ucRealLocalPcmNo=ucLocalPcmNo;
	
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
	
	ucMsgNum = pucData[10];   //取出消息编号
	
	if ((ucMsgNum == C_ISUP_CQR) //群电路消息
		|| (ucMsgNum == C_ISUP_GRS)
		|| (ucMsgNum == C_ISUP_CGB)
		|| (ucMsgNum == C_ISUP_CGU)
		|| (ucMsgNum == C_ISUP_CGBA)
		|| (ucMsgNum == C_ISUP_CGUA)
		|| (ucMsgNum == C_ISUP_GRA)
		|| (ucMsgNum == C_ISUP_CQM))
	{
		Spy_IsupGenerateEvent(pSpyLinkSet, E_SPY_RCV_MSU, pucData, wDataLen, ucFlag);
	}
	else
	{
		Spy_IsupOnEvent(E_SPY_RCV_MSU,
			pSpyPCMInfo[PcmInfo[ucLocalPcmNo].wSpyPcmId].SpyCICInfo[wCicIndex].pCh[0],
			pucData, wDataLen, ucFlag);
		
		Spy_IsupOnEvent(E_SPY_RCV_MSU,
			pSpyPCMInfo[PcmInfo[ucLocalPcmNo].wSpyPcmId].SpyCICInfo[wCicIndex].pCh[1],
			pucData, wDataLen, 1 - ucFlag);
	}

    return TRUE;
}

BOOL Spy_IsupOnEvent(WORD wEvent, PCH_INFO pCh, PUCHAR pucData, WORD wDataLen, UCHAR ucFlag)
{
    UCHAR ucMsgNum;

    switch (wEvent)
    {
    case E_SPY_RCV_MSU:
        ucMsgNum = pucData[10];

        switch (ucMsgNum)
        {
        case C_ISUP_IAM://初始地址信号

            if (ucFlag == 0)
            {
                Spy_IsupToStep(pCh, S_SPY_RCVPHONUM);
                Spy_IsupSaveIAM(pCh, pucData, wDataLen);
            }

            break;

        case C_ISUP_SAM://追加号码

            if ((ucFlag == 0) && (pCh->CallOp.wCallStep == S_SPY_RCVPHONUM))
            {
                Spy_IsupSaveSAM(pCh, pucData, wDataLen);
            }

            break;

        case C_ISUP_ACM:

            if ((ucFlag == 1) && (pCh->CallOp.wCallStep == S_SPY_RCVPHONUM))
            {
                Spy_IsupToStep(pCh, S_SPY_RINGING);
            }//收到反方向的ACM消息

            if ((ucFlag == 0) || (pCh->CallOp.wCallStep == S_SPY_TALKING))
            {
                Spy_IsupToStep(pCh, S_SPY_STANDBY);
            }//收到同方向的ACM消息

            break;

        case C_ISUP_ANM: //应答
        case C_ISUP_CON: //号码收全并摘机
            if ((ucFlag == 1) &&
                    ((pCh->CallOp.wCallStep == S_SPY_RINGING)   ||
                     (pCh->CallOp.wCallStep == S_SPY_RCVPHONUM) ||
                     (pCh->CallOp.wCallStep == S_SPY_TALKING)))
            {
                Spy_IsupToStep(pCh, S_SPY_TALKING);
            }
            else
                Spy_IsupToStep(pCh, S_SPY_STANDBY);

            break;

        case C_ISUP_INF://可能存在主叫号码
            Spy_IsupSaveINF(pCh, pucData, wDataLen);

            break;

        case C_ISUP_REL: //释放
        case C_ISUP_RLC: //释放完成
        case C_ISUP_RSC: //电路复原
        case C_ISUP_GRS: //群电路复原
        case C_ISUP_CGB: //电路群阻断
            Spy_IsupToStep(pCh, S_SPY_STANDBY);

            break;
        }

        break;

    case E_SPY_MTP3_UNUSABLE:
        Spy_IsupToStep(pCh, S_SPY_STANDBY);
        break;

    default:
        break;
    }
    pCh->BargeInOp.bIsNoSound=FALSE;
    pCh->BargeInOp.dwNoSoundCnt=0L;
    return TRUE;
}


//产生群消息
void Spy_IsupGenerateEvent(PSPYLINKSET pLS, WORD wEvent, PUCHAR pucData, WORD wDataLen, UCHAR ucFlag)
{
    int i, j;
    WORD wCIC_PCM, wCic, wCicIndex;
    WORD *pW;
    PSPYPCMINFO pS;
    UCHAR u, ucRange;
    UCHAR *pU;
    PSPY_ISUP_CIC_PCM pSpyCICPCM = &pLS->Spy_ISUP_CIC_PCM;
    //+++START+++ Add by pgy DPC-1 support DTP-120C serial cards,2009/01/05
    int nBId;
    UCHAR ucLclPcmNo;
    PPCM_INFO pPcm;
    //+++END+++ Add by pgy DPC-1 support DTP-120C serial cards,2009/01/05

    switch (wEvent)
    {
    case E_SPY_RCV_MSU:
        pW = (WORD *)(pucData + 2);
        wCIC_PCM = (WORD)(pW[3] & 0x0fe0) >> 5;
        wCic     = (WORD)(pW[3] & 0x001f);
        i = Spy_IsupGetPcmNo(pLS, wCIC_PCM);  //得到与本地PCM对应的监控PCM

        if (i == -1) return;

        pS = &pSpyPCMInfo[pSpyCICPCM->nSpyPcmNum[i]];

        pU = pucData + 11;

        switch (pucData[10])
        {
        case C_ISUP_GRS:
        case C_ISUP_CGB:

            if (pucData[10] == C_ISUP_GRS)
            {
                u = *pU;
                pU += u;
                pU++;
            }
            else
            {
                u = *pU;   //电路群监视消息类型指示码
                pU++;

                if (!(u & 0x01)) //只有是硬件故障时处理
                    break;

                u = *pU;

                pU += u;

                pU++;
            }

            //公共部分
            ucRange = *pU;  //范围

            if (ucRange > 29)
                ucRange = 29;

            for (j = 0; j < ucRange + 1; j++)
            {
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

                if ((wCicIndex >= 0) && (wCicIndex < 30))
                {
                    Spy_IsupOnEvent(E_SPY_RCV_MSU,
                                    pS->SpyCICInfo[wCicIndex].pCh[0],
                                    pucData, wDataLen, ucFlag);

                    Spy_IsupOnEvent(E_SPY_RCV_MSU,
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

        for (i = 0; i < pLS->Spy_ISUP_CIC_PCM.nMaxSpyPcm; i++)
        {
            //+++START+++ Add by pgy DPC-1 support DTP-120C serial cards,2009/01/05
            pS = &pSpyPCMInfo[i];
            ucLclPcmNo   = pS->SingleSpyPcmInfo[0].ucLocalPcmNo;
            pPcm = &PcmInfo[ucLclPcmNo];
            nBId = pPcm->nBId;
            //+++END+++ Add by pgy DPC-1 support DTP-120C serial cards,2009/01/05

            for (j = 0; j < (Board[nBId].bUseT1 ? 23 : 30); j++) //Modify by pgy DPC-1 support DTP-120C serial cards,2009/01/05
            {
                Spy_IsupOnEvent(E_SPY_MTP3_UNUSABLE,
                                pSpyPCMInfo[pSpyCICPCM->nSpyPcmNum[i]].SpyCICInfo[j].pCh[0],
                                NULL, 0, 0);

                Spy_IsupOnEvent(E_SPY_MTP3_UNUSABLE,
                                pSpyPCMInfo[pSpyCICPCM->nSpyPcmNum[i]].SpyCICInfo[j].pCh[1],
                                NULL, 0, 0);
            }
        }

        break;

    default:
        return;
    }
}

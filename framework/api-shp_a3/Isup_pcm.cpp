//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：Isup_pcm.cpp
//摘    要：isup处理PCM消息部分，主要处理监视消息
//
//其处理流程参照Q.764状态迁移图
#include "platform/compat.h"

#define _ISUP_PCM_CPP

#ifdef OS_MSWIN
#include <windows.h>
#endif
#include <stdio.h>
#include "pcm.h"
#include "shssm.h"
#include "mcmmn/Ss7Msu.h"

#include "Isup.h"
#include "tup.h"

#include "Isup_pack.h"
#include "Isup_Unpack.h"
#include "Isup_pcm.h"
//masked by xxb, for new no voice res circuit,2005.07.28
//extern void IsupToNextStep(PCH_INFO pCh, int nNewStep);//added by xxb,for 事件驱动,2004.05.14
//added by xxb, for new no voice res circuit,2005.07.28
extern void IsupToNextStep(PISUPCIC_INFO pCic, int nNewStep);

WORD GetIsupCicPcm(PUCHAR pucBuf)
{
    WORD wCic;

    wCic   = *((PWORD)pucBuf);
    return (wCic&0x0fe0) >> 5;
}

void ChangeIsupCicPcm(PUCHAR pucBuf, WORD wNewCicPcm)
{
    PWORD pwCic;

    pwCic = (PWORD)pucBuf;
    *pwCic = ((*pwCic) & 0xf01f) | (wNewCicPcm << 5);
}

void ChangeIsupCicTs(PUCHAR pucBuf, UCHAR ucCicTs)
{
    PWORD pwCic;

    pwCic = (PWORD)pucBuf;
    *pwCic = ((*pwCic) & 0xffe0) | ((WORD)ucCicTs);
}


UCHAR GetIsupCicTs(UCHAR ucLocalPcmNo, WORD wCic)
{
	WORD wIndex;

	for (int ts=0; ts<32; ts++) {		
		wIndex = IsupCfg.wCicToCicIdx[ucLocalPcmNo][ts];
		if(wIndex != INVALID_ISUPCIC_INDEX) {
			if ((IsupCfg.pCicInfo+wIndex)->wCic == wCic)
			{
				return ts;
}
		}
	}

	return 0xFF;
}


//本地阻断发送
//4个状态：空闲、等待BLA、本地阻塞、等待UBA
void ISUP_BLS(WORD wEvent, PISUPCIC_INFO p, WORD wFuncModule)
{
    //printf("wBLSStep=%x,wFuncModule=%x,at line %d\n",p->wBLSStep,wFuncModule,__LINE__);
    switch (p->wBLSStep)
    {
    case S_ISUP_IDLE://空闲状态

        switch (wFuncModule)
        {
        case F_ISUP_APP:

            if (wEvent == E_ISUP_BLOCK)
            {
                ISUP_Send_BLO(p);
                p->dwT[13] = T13 ;
                p->dwT[12] = T12 ;
                p->ucEnT[13] = 1;
                p->ucEnT[12] = 1;
                p->wBLSStep = S_ISUP_WAIT_BLA;
				//printf("wEvent = 0x%x,wFuncModule = 0x%x.\n",wEvent, wFuncModule);
                //IsupOnCicEvent(wEvent, p, NULL, 0, F_ISUP_BLS);
            }

            break;

        case F_ISUP_SPRC:

            if (wEvent == C_ISUP_BLA)
            {
                ISUP_Send_UBL(p);
                p->dwT[15] = T15 ;
                p->ucEnT[15] = 1;
                p->dwT[14] = T14 ;
                p->ucEnT[14] = 1;
                p->wBLSStep = S_ISUP_WAIT_UBA;
                IsupOnCicEvent(E_ISUP_BLOCK, p, NULL, 0, F_ISUP_BLR);
            }

            break;

        case F_ISUP_MGBS:

            if (wEvent == E_ISUP_BLOCK)
            {
                p->wBLSStep = S_ISUP_LOCALBLOCK;
                IsupOnCicEvent(E_ISUP_BLOCK, p, NULL, 0, F_ISUP_BLR);
            }

            break;

        }

        break;

    case S_ISUP_WAIT_BLA://等待BLA状态

        switch (wFuncModule)
        {
        case F_ISUP_SPRC:

            if (wEvent == C_ISUP_BLA)
            {
                p->ucEnT[13] = 0;
                p->ucEnT[12] = 0;
                p->wBLSStep = S_ISUP_LOCALBLOCK;
                IsupOnCicEvent(E_ISUP_BLOCK, p, NULL, 0, F_ISUP_BLS);
				//printf("block procedure is S_ISUP_LOCALBLOCK,zhahaobing\n");
            }

            break;

        case F_ISUP_CRS:
        case F_ISUP_CGRS:

            if (wEvent == E_ISUP_UNBLOCK)
            {
                p->ucEnT[13] = 0;
                p->ucEnT[12] = 0;
                p->wBLSStep = S_ISUP_IDLE;
                IsupOnCicEvent(E_ISUP_UNBLOCK, p, NULL, 0, F_ISUP_BLR);
            }

            break;

        case F_ISUP_MGBS:

            if (wEvent == E_ISUP_BLOCK)
            {
                p->ucEnT[13] = 0;
                p->ucEnT[12] = 0;
                p->wBLSStep = S_ISUP_LOCALBLOCK;
            }

            break;

        case F_ISUP_CRR:
        case F_ISUP_CPC:

            if (wEvent == E_ISUP_BLOCK)
            {
                ISUP_Send_BLO(p);
                p->dwT[13] = T13 ;
                p->dwT[12] = T12 ;
                p->ucEnT[13] = 1;
                p->ucEnT[12] = 1;
            }

            break;
        }

        if (wEvent == E_ISUP_TIMER)
        {
            if (p->ucEnT[13])
            {
                if (--p->dwT[13] == 0)
                {
                    p->ucEnT[12] = 0;
                    ISUP_Send_BLO(p);
                    p->dwT[13] = T13 ;
                }
            }

            if (p->ucEnT[12])
            {
                if (--p->dwT[12] == 0)
                {
                    ISUP_Send_BLO(p);
                    p->dwT[12] = T12 ;
                }
            }

        }

        break;

    case  S_ISUP_LOCALBLOCK://本地阻塞

        switch (wFuncModule)
        {
        case F_ISUP_SPRC:

            if (wEvent == C_ISUP_UBA)
            {
                ISUP_Send_BLO(p);
                p->dwT[13] = T13 ;
                p->dwT[12] = T12 ;
                p->ucEnT[13] = 1;
                p->ucEnT[12] = 1;
                p->wBLSStep = S_ISUP_WAIT_BLA;
            }

            break;

        case F_ISUP_APP:

            if (wEvent == E_ISUP_UNBLOCK)
            {
                ISUP_Send_UBL(p);
                p->dwT[14] = T14;
                p->dwT[15] = T15;
                p->ucEnT[14] = 1;
                p->ucEnT[15] = 1;
                p->wBLSStep = S_ISUP_WAIT_UBA;
            }

            break;

        case F_ISUP_CRR:
        case F_ISUP_CPC:

            if (wEvent == E_ISUP_BLOCK)
            {
                ISUP_Send_BLO(p);
                p->dwT[13] = T13;
                p->dwT[12] = T12;
                p->ucEnT[13] = 1;
                p->ucEnT[12] = 1;
                p->wBLSStep = S_ISUP_WAIT_BLA;
            }

            break;

        case F_ISUP_CRS:
        case F_ISUP_CGRS:
        case F_ISUP_MGBS:

            if (wEvent == E_ISUP_UNBLOCK)
            {
                p->wBLSStep = S_ISUP_IDLE;
                IsupOnCicEvent(E_ISUP_UNBLOCK, p, NULL, 0, F_ISUP_BLR);
            }

            break;
        }

        break;

    case S_ISUP_WAIT_UBA://等待UBA状态

        switch (wFuncModule)
        {
        case F_ISUP_SPRC:

            if (wEvent == C_ISUP_UBA)
            {
                p->ucEnT[14] = 0;
                p->ucEnT[15] = 0;
                p->wBLSStep = S_ISUP_IDLE;
                IsupOnCicEvent(E_ISUP_UNBLOCK, p, NULL, 0, F_ISUP_BLR);
            }

            break;

        case F_ISUP_MGBS:

            if (wEvent == E_ISUP_BLOCK)
            {
                p->ucEnT[14] = 0;
                p->ucEnT[15] = 0;
                p->wBLSStep = S_ISUP_LOCALBLOCK;
            }

            break;
        }

        if (wEvent == E_ISUP_TIMER)
        {
            if (p->ucEnT[14])
            {
                if (--p->dwT[14] == 0)
                {
                    ISUP_Send_UBL(p);
                    p->dwT[14] = T14;
                    p->ucEnT[14] = 1;
                    p->wBLSStep = S_ISUP_WAIT_UBA;
                }
            }

            if (p->ucEnT[15])
            {
                if (--p->dwT[15] == 0)
                {
                    ISUP_Send_UBL(p);
                    p->dwT[15] = T15;
                    p->ucEnT[14] = 0;
                    p->wBLSStep = S_ISUP_WAIT_UBA;
                }
            }
        }

        break;
    }
}

//阻断接收
void ISUP_BLR(WORD wEvent, PISUPCIC_INFO p, WORD wFuncModule)
{
    switch (p->wBLRStep)
    {
    case S_ISUP_IDLE:

        switch (wFuncModule)
        {
        case F_ISUP_SPRC:

            if (wEvent == C_ISUP_BLO)
            {
                p->wBLRStep = S_ISUP_REMOTEBLOCK;
                IsupOnCicEvent(E_ISUP_BLOCK, p, NULL, 0, F_ISUP_BLR);
                ISUP_Send_BLA(p);
				if (strcmp(Cfg.privatepatch, "voicegate") == 0) ISUP_Send_RSC(p); //added by xiaxinjun for OS-1669 2012.07.17
            }

            if (wEvent == C_ISUP_UBL)
            {
                ISUP_Send_UBA(p);
            }

            break;

        case F_ISUP_MGBR:
        case F_ISUP_CGRS:

            if (wEvent == E_ISUP_BLOCK)
            {
                p->wBLRStep = S_ISUP_REMOTEBLOCK;
                IsupOnCicEvent(E_ISUP_BLOCK, p, NULL, 0, F_ISUP_BLR);
            }

			if (wEvent == E_ISUP_UNBLOCK)
			{
				p->wBLRStep = S_ISUP_IDLE;
				p->wBLSStep = S_ISUP_IDLE;
				IsupOnCicEvent(E_ISUP_UNBLOCK, p, NULL, 0, F_ISUP_MGBR);
			}

            break;
        }

        break;

    case S_ISUP_REMOTEBLOCK://远端阻塞

        switch (wFuncModule)
        {
        case F_ISUP_SPRC:

            if (wEvent == C_ISUP_BLO)
            {
                ISUP_Send_BLA(p);
            }

            if (wEvent == C_ISUP_UBL)
            {
                ISUP_Send_UBA(p);
                p->wBLRStep = S_ISUP_IDLE;
                IsupOnCicEvent(E_ISUP_UNBLOCK, p, NULL, 0, F_ISUP_BLR);
            }

            break;

        case F_ISUP_CRR:
        case F_ISUP_CGRR:
        case F_ISUP_CRS:
        case F_ISUP_CPC:
        case F_ISUP_MGBR:
        case F_ISUP_CGRS:

            if (wEvent == E_ISUP_UNBLOCK)
            {
                p->wBLRStep = S_ISUP_IDLE;
                IsupOnCicEvent(E_ISUP_UNBLOCK, p, NULL, 0, F_ISUP_BLR);
            }

            break;
        }

        break;
    }
}


//群维护性阻断发送
void ISUP_MGBS(WORD wEvent, PISUP_PCM p, PVOID pV, WORD wLen, WORD wFuncModule)
{
    PISUPCIC_INFO pCic;
    int  i, n;
    //WORD wCic;
    PISUP_MSU pMsu = (PISUP_MSU)pV;
    PPCM_INFO pPcm = &PcmInfo[p->ucLocalPcmNo];
    int  ts, range;

    //WORD wStatue[2] = {0x7fff,0x7fff};
    DWORD dwStatus,dw;
	PUCHAR	 p_convert_ch;
	UCHAR convert_ch;
    switch (wEvent)
    {
    case E_ISUP_MTP3_UNUSED:

        for (n = 0; n < pPcm->wBeginRangeCnt; n++)
        {
            p->wMGBSStep[n] = S_ISUP_UNAVAILABLE;
            p->ucEnT18_20[0][n] = 0;
            p->ucEnT19_21[0][n] = 0;
        }

        return;

    case E_ISUP_MTP3_USED:

        for (n = 0; n < pPcm->wBeginRangeCnt; n++)
        {
            p->wMGBSStep[n] = S_ISUP_IDLE;
        }

        return;
    }


    //for(n=0; n<2; n++)
    for (n = 0; n < pPcm->wBeginRangeCnt; n++)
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
        else
        {
            continue;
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

        switch (p->wMGBSStep[n])
        {
        case S_ISUP_IDLE:

            switch (wFuncModule)
            {
            case F_ISUP_APP:

                if (wEvent == E_ISUP_BLOCK)
                {
                    //for(i=n*15; i<n*15+15; i++)
                    //{
                    // pCic = p->pCicInfo + i;
                    for (i = ts;i <= ts + range;i++)
                    {
                        pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][i]];
                        ISUP_BLS(wEvent, pCic, F_ISUP_MGBS);
                    }

                    // pCic = p->pCicInfo + n * 15;
                    // wCic = pCic->wCic;
                    //
                    // ISUP_Send_CGB(p,wCic,(PUCHAR)wStatue,2,0,14);
                    pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][ts]];

                    ISUP_Send_CGB(p, pCic->wCic, (PUCHAR)&dwStatus, (range + 7) / 8, 0, range);

                    p->dwT18_20[0][n] = T18;

                    p->ucEnT18_20[0][n] = 1;

                    p->dwT19_21[0][n] = T19;

                    p->ucEnT19_21[0][n] = 1;

                    p->wMGBSStep[n] = S_ISUP_WAIT_CGBA;
                }

                if (wEvent == E_ISUP_UNBLOCK)
                {
                    // pCic = p->pCicInfo + n * 15;
                    // wCic = pCic->wCic;
                    // ISUP_Send_CGUB(p,wCic,(PUCHAR)wStatue,2,0,14);
                    pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][ts]];
                    ISUP_Send_CGUB(p, pCic->wCic, (PUCHAR)&dwStatus, (range + 7) / 8, 0, range);

                    p->dwT18_20[0][n] = T20;
                    p->ucEnT18_20[0][n] = 1;
                    p->dwT19_21[0][n] = T21;
                    p->ucEnT19_21[0][n] = 1;
                    p->wMGBSStep[n] = S_ISUP_WAIT_CGUA;
                }

                break;

            case F_ISUP_SPRC://抛弃，不作任何处理
                break;

            }

            break;

        case S_ISUP_WAIT_CGBA:

            switch (wFuncModule)
            {
            case F_ISUP_SPRC:

                if (wEvent == C_ISUP_CGBA)
                {
                    if ((pMsu->wCic & 0x001f) < 16)
                    {
                        if (n == 0)
                        {
                            p->ucEnT18_20[0][n] = 0;
                            p->ucEnT19_21[0][n] = 0;
                            p->wMGBSStep[n] = S_ISUP_IDLE;
                        }
                    }
                    else
                    {
                        if (n == 1)
                        {
                            p->ucEnT18_20[0][n] = 0;
                            p->ucEnT19_21[0][n] = 0;
                            p->wMGBSStep[n] = S_ISUP_IDLE;
                        }
                    }
                }

                break;

            case F_ISUP_CGRS:

                if (wEvent == E_ISUP_RESET)
                {
                    p->ucEnT18_20[0][n] = 0;
                    p->ucEnT19_21[0][n] = 0;
                    p->wMGBSStep[n] = S_ISUP_IDLE;
                }

                break;
            }

            if (wEvent == E_ISUP_TIMER)
            {
                if (p->ucEnT18_20[0][n])
                {
                    if (--p->dwT18_20[0][n] == 0)
                    {
                        p->dwT18_20[0][n] = T18;
                        // pCic = p->pCicInfo + n * 15;
                        // wCic = pCic->wCic;
                        // ISUP_Send_CGB(p,wCic,(PUCHAR)wStatue,2,0,14);
                        pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][ts]];
                        ISUP_Send_CGB(p, pCic->wCic, (PUCHAR)&dwStatus, (range + 7) / 8, 0, range);
                    }
                }

                if (p->ucEnT19_21[0][n])
                {
                    if (--p->dwT19_21[0][n] == 0)
                    {
                        p->dwT19_21[0][n] = T19;
                        p->ucEnT18_20[0][n] = 0;
                        // pCic = p->pCicInfo + n * 15;
                        // wCic = pCic->wCic;
                        // ISUP_Send_CGB(p,wCic,(PUCHAR)wStatue,2,0,14);
                        pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][ts]];
                        ISUP_Send_CGB(p, pCic->wCic, (PUCHAR)&dwStatus, (range + 7) / 8, 0, range);
                    }
                }
            }

            break;

        case S_ISUP_WAIT_CGUA:

            switch (wFuncModule)
            {
            case F_ISUP_SPRC:

                if (wEvent == C_ISUP_CGUA)
                {
                    //if((pMsu->wCic & 0x001f)<16)
                    //{
                    // if(n != 0) return;
                    //}
                    //else
                    //{
                    // if(n != 1)return;
                    //}

                    //for(i=n*15;i<n*15+15;i++)
                    //{
                    // pCic = p->pCicInfo + i;
                    for (i = ts;i <= ts + range;i++)
                    {
                        pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][i]];
                        ISUP_BLS(E_ISUP_UNBLOCK, pCic, F_ISUP_MGBS);
                    }

                    p->ucEnT18_20[0][n] = 0;

                    p->ucEnT19_21[0][n] = 0;
                    p->wMGBSStep[n] = S_ISUP_IDLE;

                }

                break;

            case F_ISUP_CGRS:

                if (wEvent == E_ISUP_RESET)
                {
                    p->ucEnT18_20[0][n] = 0;
                    p->ucEnT19_21[0][n] = 0;
                    p->wMGBSStep[n] = S_ISUP_IDLE;
                }

                break;
            }

            if (wEvent == E_ISUP_TIMER)
            {
                if (p->ucEnT18_20[0][n])
                {
                    if (--p->dwT18_20[0][n] == 0)
                    {
                        p->dwT18_20[0][n] = T20;
                        // pCic = p->pCicInfo + n * 15;
                        // wCic = pCic->wCic;
                        // ISUP_Send_CGUB(p,wCic,(PUCHAR)wStatue,2,0,14);
                        pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][ts]];
                        ISUP_Send_CGUB(p, pCic->wCic, (PUCHAR)&dwStatus, (range + 7) / 8, 0, range);
                        p->ucEnT19_21[0][n] = 0;
                    }
                }

                if (p->ucEnT19_21[0][n])
                {
                    if (--p->dwT19_21[0][n] == 0)
                    {
                        p->dwT19_21[0][n] = T21;
                        // pCic = p->pCicInfo + n * 15;
                        // wCic = pCic->wCic;
                        // ISUP_Send_CGUB(p,wCic,(PUCHAR)wStatue,2,0,15);
                        pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][ts]];
                        ISUP_Send_CGUB(p, pCic->wCic, (PUCHAR)&dwStatus, (range + 7) / 8, 0, range);
                        p->ucEnT18_20[0][n] = 0;
                    }
                }
            }

            break;
        }
    }

    return;
}

//群维护性阻断接收
void ISUP_MGBR(WORD wEvent, PISUP_PCM p, PVOID pV, WORD wLen, WORD wFuncModule)
{
    PISUP_MSU pMsu = (PISUP_MSU)pV;
    WORD wCic = pMsu->wCic;
	UCHAR ucTs = GetIsupCicTs(p->ucLocalPcmNo, pMsu->wCic);
    PUCHAR pU = pMsu->pData;
    PISUPCIC_INFO pCic;
    PPCM_INFO pPcm = &PcmInfo[p->ucLocalPcmNo];

    pU ++;
    UCHAR ucI = *pU;
    pU += ucI + 1;
    unsigned short wCicIdx;

    UCHAR ucRange, ucRange1 = *pU;
    pU++;

    if (ucRange1 + ucTs > 31)
        ucRange = 32;
    else
        ucRange = ucRange1 + ucTs + 1;

    int i, j;

    switch (wEvent)
    {
    case C_ISUP_CGB:

        for (i = ucTs; i < ucRange; i++)
        {
            //+++start+++ masked by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30
            // if ((i==0) || (i==16))
            //  continue;
            //
            // if(i<16)
            //  pCic = p->pCicInfo + i - 1;
            // else
            //  pCic = p->pCicInfo + i - 2;
            //+++end+++ masked by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30

            if (!(pPcm->dwSTUsed & (1 << i)))
                continue;

            //+++start+++ added by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30
            wCicIdx = IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][i];

            if (INVALID_ISUPCIC_INDEX == wCicIdx) continue;

            pCic = &IsupCfg.pCicInfo[wCicIdx];

            //+++end+++ added by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30

            IsupOnCicEvent(E_ISUP_BLOCK, pCic, NULL, 0, F_ISUP_MGBR);

            ISUP_BLR(E_ISUP_BLOCK, pCic, F_ISUP_MGBR);
        }

        j = (ucRange1 + 1) / 8;

        if ((ucRange1 + 1) % 8)
            j++;

        //+++start+++ masked by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30
        //if(ucTs<16)
        // pCic = p->pCicInfo + ucTs - 1;
        //else
        // pCic = p->pCicInfo + ucTs - 2;
        //
        //ISUP_Send_CGBA(p, pCic->wCic, pU, j, 0, ucRange1);
        //+++end+++ masked by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30

        //added by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30
        ISUP_Send_CGBA(p, pMsu->wCic, pU, j, 0, ucRange1);

        break;

    case C_ISUP_CGU:
        for (i = ucTs; i < ucRange; i++)
        {
            //+++start+++ masked by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30
            //if ((i==0) || (i==16))
            // continue;
            //
            //if(i<16)
            // pCic = p->pCicInfo + i - 1;
            ///else
            // pCic = p->pCicInfo + i - 2;
            //+++end+++ masked by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30

            if (!(pPcm->dwSTUsed & (1 << i)))
                continue;

            //+++start+++ added by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30
            wCicIdx = IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][i];

            if (INVALID_ISUPCIC_INDEX == wCicIdx) continue;

            pCic = &IsupCfg.pCicInfo[wCicIdx];

            //+++start+++ added by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30

            IsupOnCicEvent(E_ISUP_UNBLOCK, pCic, NULL, 0, F_ISUP_MGBR);

            ISUP_BLR(E_ISUP_UNBLOCK, pCic, F_ISUP_MGBR);
        }

        j = (ucRange1 + 1) / 8;

        if ((ucRange1 + 1) % 8)
            j++;

        //+++start+++ masked by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30
        //if(ucTs<16)
        // pCic = p->pCicInfo + ucTs - 1;
        //else
        // pCic = p->pCicInfo + ucTs - 2;
        //
        //ISUP_Send_CGUA(p, pCic->wCic, pU, j, 0, ucRange1);
        //+++end+++ masked by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30

        //added by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30
        ISUP_Send_CGUA(p, pMsu->wCic, pU, j, 0, ucRange1);

        break;
    }
}

//本地硬阻断
void ISUP_HLB(WORD wEvent, PISUPCIC_INFO p, WORD wFuncModule)
{
    switch (wFuncModule)
    {
    case F_ISUP_HGBS:

        if ((p->wHLBStep == S_ISUP_IDLE) &&
                (wEvent == E_ISUP_BLOCK))
        {
            p->wHLBStep = S_ISUP_LOCALBLOCK;
        }

        if ((p->wHLBStep == S_ISUP_LOCALBLOCK) &&
                (wEvent == E_ISUP_UNBLOCK))
        {
            p->wHLBStep = S_ISUP_IDLE;
        }

        break;

    case F_ISUP_CRS:
    case F_ISUP_CGRS:

        if ((p->wHLBStep == S_ISUP_LOCALBLOCK) &&
                (wEvent == E_ISUP_UNBLOCK))
        {
            p->wHLBStep = S_ISUP_IDLE;
        }

        break;
    }
}

//远端硬阻断
void ISUP_HRB(WORD wEvent, PISUPCIC_INFO p, WORD wFuncModule)
{
    switch (wFuncModule)
    {
    case F_ISUP_HGBR:

        if ((p->wHRBStep == S_ISUP_IDLE) && (wEvent == E_ISUP_BLOCK))
        {
            p->wHRBStep = S_ISUP_REMOTEBLOCK;

        }

        if ((p->wHRBStep == S_ISUP_REMOTEBLOCK) && (wEvent == E_ISUP_UNBLOCK))
        {
            p->wHRBStep = S_ISUP_IDLE;
        }

        break;

    case F_ISUP_CRS:
    case F_ISUP_CGRS:
    case F_ISUP_CRR:
    case F_ISUP_CGRR:
    case F_ISUP_CPC:

        if ((p->wHRBStep == S_ISUP_REMOTEBLOCK) && (wEvent == E_ISUP_UNBLOCK))
        {
            p->wHRBStep = S_ISUP_IDLE;
        }

        break;
    }
}

//群硬件阻断发送
void ISUP_HGBS(WORD wEvent, PISUP_PCM p, PVOID pV, WORD wLen, WORD wFuncModule)
{
    //WORD wStatus[2] = {0x7fff,0x7fff};
    DWORD dwStatus,dw;
    int i, n;
    PISUPCIC_INFO pCic;
    PISUP_MSU pMsu = (PISUP_MSU)pV;
    PPCM_INFO pPcm = &PcmInfo[p->ucLocalPcmNo];
    int  ts, range;
	PUCHAR	 p_convert_ch;
	UCHAR convert_ch;

    for (n = 0; n < pPcm->wBeginRangeCnt; n++)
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
        else
        {
            continue;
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
        switch (wEvent)
        {
        case  E_ISUP_MTP3_UNUSED:
            p->wHGBSStep[n] = S_ISUP_UNAVAILABLE;
            p->ucEnT18_20[1][n] = 0;
            p->ucEnT19_21[1][n] = 0;
            continue;

        case E_ISUP_MTP3_USED:
            p->wHGBSStep[n] = S_ISUP_IDLE;
            continue;
        }

        switch (p->wHGBSStep[n])
        {
        case S_ISUP_IDLE:

            switch (wFuncModule)
            {
            case F_ISUP_APP:

                if (wEvent == E_ISUP_BLOCK)
                {
                    p->dwT18_20[1][n] = T18;
                    p->ucEnT18_20[1][n] = 1;
                    p->dwT19_21[1][n] = T19;
                    p->ucEnT19_21[1][n] = 1;
                    //for(i=n*15; i<n*15+15; i++)
                    //{
                    // pCic = p->pCicInfo + i;

                    for (i = ts;i <= ts + range;i++)
                    {
                        pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][i]];
                        ISUP_HLB(E_ISUP_BLOCK, pCic, F_ISUP_HGBS);
                        IsupOnCicEvent(E_ISUP_RELEASE, pCic, NULL, 0, F_ISUP_HGBS);
                    }

                    // pCic = p->pCicInfo + n * 15;
                    // ISUP_Send_CGB(p, pCic->wCic, (PUCHAR)wStatus, 2, 1 , 14);
                    pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][ts]];

                    ISUP_Send_CGB(p, pCic->wCic, (PUCHAR)&dwStatus, (range + 7) / 8, 1 , range);

                    p->wHGBSStep[n] = S_ISUP_WAIT_CGBA;
                }

                if (wEvent == E_ISUP_UNBLOCK)
                {
                    p->dwT18_20[1][n] = T20;
                    p->ucEnT18_20[1][n] = 1;
                    p->dwT19_21[1][n] = T21;
                    p->ucEnT19_21[1][n] = 1;
                    // pCic = p->pCicInfo + n * 15;
                    // ISUP_Send_CGUB(p, pCic->wCic, (PUCHAR)wStatus, 2, 1 , 14);
                    pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][ts]];
                    ISUP_Send_CGUB(p, pCic->wCic, (PUCHAR)&dwStatus, (range + 7) / 8, 1 , range);
                    p->wHGBSStep[n] = S_ISUP_WAIT_CGUA;
                }

                break;

            case F_ISUP_CRR:
            case F_ISUP_CGRR:
            case F_ISUP_CPC:

                if (wEvent == E_ISUP_BLOCK)
                {
                    p->dwT18_20[1][n] = T18;
                    p->ucEnT18_20[1][n] = 1;
                    p->dwT19_21[1][n] = T19;
                    p->ucEnT19_21[1][n] = 1;
                    // pCic = p->pCicInfo + 15 * n;
                    // ISUP_Send_CGB(p, pCic->wCic, (PUCHAR)wStatus, 2, 1 , 14);
                    pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][ts]];
                    ISUP_Send_CGB(p, pCic->wCic, (PUCHAR)&dwStatus, (range + 7) / 8, 1 , range);
                    p->wHGBSStep[n] = S_ISUP_WAIT_CGBA;
                }

                break;

            case F_ISUP_SPRC://不作处理
                break;
            }

            break;

        case S_ISUP_WAIT_CGBA:

            switch (wFuncModule)
            {
            case F_ISUP_SPRC:

                if (wEvent == C_ISUP_CGBA)
                {
                    if ((pMsu->wCic & 0x001f) < 16)
                    {
                        if (n == 0)
                        {
                            p->ucEnT18_20[1][n] = 0;
                            p->ucEnT19_21[1][n] = 0;
                            p->wHGBSStep[n] = S_ISUP_IDLE;
                        }
                    }
                    else
                    {
                        if (n == 1)
                        {
                            p->ucEnT18_20[1][n] = 0;
                            p->ucEnT19_21[1][n] = 0;
                            p->wHGBSStep[n] = S_ISUP_IDLE;
                        }
                    }
                }

                break;

            case F_ISUP_CGRS:

                if (wEvent == E_ISUP_RESET)
                {
                    p->ucEnT18_20[1][n] = 0;
                    p->ucEnT19_21[1][n] = 0;
                    p->wHGBSStep[n] = S_ISUP_IDLE;
                }
            }

            if (wEvent == E_ISUP_TIMER)
            {
                if (p->ucEnT18_20[1][n])
                {
                    if (--p->dwT18_20[1][n] == 0)
                    {
                        // pCic = p->pCicInfo + n * 15;
                        p->dwT18_20[1][n] = T18;
                        // ISUP_Send_CGB(p, pCic->wCic, (PUCHAR)wStatus, 2, 1 , 14);
                        pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][ts]];
                        ISUP_Send_CGB(p, pCic->wCic, (PUCHAR)&dwStatus, (range + 7) / 8, 1 , range);
                    }
                }

                if (p->ucEnT19_21[1][n])
                {
                    if (--p->dwT19_21[1][n] == 0)
                    {
                        // pCic = p->pCicInfo + n * 15;
                        p->dwT19_21[1][n] = T19;
                        p->ucEnT18_20[1][n] = 0;
                        // ISUP_Send_CGB(p, pCic->wCic, (PUCHAR)wStatus, 2, 1 , 14);
                        pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][ts]];
                        ISUP_Send_CGB(p, pCic->wCic, (PUCHAR)&dwStatus, (range + 7) / 8, 1 , range);
                    }
                }
            }

            break;

        case S_ISUP_WAIT_CGUA:

            switch (wFuncModule)
            {
            case F_ISUP_SPRC:

                if (wEvent == C_ISUP_CGUA)
                {
                    //if((pMsu->wCic & 0x001f)<16)
                    //{
                    // if(n != 0) return;
                    //}
                    //else
                    //{
                    // if(n != 1)  return;
                    //}
                    //
                    //for(i=n*15;i<n*15+15;i++)
                    //{
                    // pCic = p->pCicInfo + i;
                    for (i = ts;i <= ts + range; i++)
                    {
                        pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][i]];

                        ISUP_HLB(E_ISUP_UNBLOCK, pCic, F_ISUP_HGBS);
                        IsupOnCicEvent(E_ISUP_UNBLOCK, pCic, NULL, 0, F_ISUP_HGBS);
                    }

                    p->ucEnT18_20[1][n] = 0;

                    p->ucEnT19_21[1][n] = 0;
                    p->wHGBSStep[n] = S_ISUP_IDLE;
                }

                break;

            case F_ISUP_CGRS:

                if (wEvent == E_ISUP_RESET)
                {
                    p->ucEnT18_20[1][n] = 0;
                    p->ucEnT19_21[1][n] = 0;
                    p->wHGBSStep[n] = S_ISUP_IDLE;
                }
            }

            if (wEvent == E_ISUP_TIMER)
            {
                if (p->ucEnT18_20[1][n])
                {
                    if (--p->dwT18_20[1][n] == 0)
                    {
                        // pCic = p->pCicInfo + n * 15;
                        p->dwT18_20[1][n] = T18;
                        // ISUP_Send_CGUB(p, pCic->wCic, (PUCHAR)wStatus, 2, 1 , 14);
                        pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][ts]];
                        ISUP_Send_CGUB(p, pCic->wCic, (PUCHAR)&dwStatus, (range + 7) / 8, 1 , range);
                    }
                }

                if (p->ucEnT19_21[1][n])
                {
                    if (--p->dwT19_21[1][n] == 0)
                    {
                        // pCic = p->pCicInfo + n * 15;
                        p->dwT19_21[1][n] = T19;
                        p->ucEnT18_20[1][n] = 0;
                        // ISUP_Send_CGUB(p, pCic->wCic, (PUCHAR)wStatus, 2, 1 , 14);
                        pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][ts]];
                        ISUP_Send_CGUB(p, pCic->wCic, (PUCHAR)&dwStatus, (range + 7) / 8, 1 , range);
                    }
                }
            }

            break;
        }
    }

}


//群硬件阻断接收
void ISUP_HGBR(WORD wEvent, PISUP_PCM p, PVOID pV, WORD wLen, WORD wFuncModule)
{

    PISUP_MSU pMsu = (PISUP_MSU)pV;
    WORD wCic = pMsu->wCic;
	UCHAR ucTs = GetIsupCicTs(p->ucLocalPcmNo, pMsu->wCic);
    PUCHAR pU = pMsu->pData;
    PISUPCIC_INFO pCic;
    PPCM_INFO pPcm = &PcmInfo[p->ucLocalPcmNo];

    pU ++;
    UCHAR ucI = *pU;
    pU += ucI + 1;
    unsigned short wCicIdx;

    UCHAR ucRange, ucRange1 = *pU;
    pU++;

    if (ucRange1 + ucTs > 31)
        ucRange = 32;
    else
        ucRange = ucRange1 + ucTs + 1;

    int i, j;

    switch (wEvent)
    {
    case C_ISUP_CGB:

        for (i = ucTs; i < ucRange; i++)
        {
            //+++start+++ masked by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30
            //if ((i==0) || (i==16))
            // continue;
            //
            //if(i<16)
            // pCic = p->pCicInfo + i - 1;
            //else
            // pCic = p->pCicInfo + i - 2;
            //+++end+++ masked by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30

            if (!(pPcm->dwSTUsed & (1 << i)))
                continue;

            //+++start+++ added by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30
            wCicIdx = IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][i];

            if (INVALID_ISUPCIC_INDEX == wCicIdx) continue;

            pCic = &IsupCfg.pCicInfo[wCicIdx];

            //+++end+++ added by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30

            ISUP_HRB(E_ISUP_BLOCK, pCic, F_ISUP_HGBR);

            IsupOnCicEvent(E_ISUP_RELEASE, pCic, NULL, 0, F_ISUP_HGBR);
        }

        j = (ucRange1 + 1) / 8;

        if ((ucRange1 + 1) % 8)
            j++;

        //+++start+++ masked by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30
        //if(ucTs<16)
        // pCic = p->pCicInfo + ucTs - 1;
        //else
        // pCic = p->pCicInfo + ucTs - 2;
        //
        //ISUP_Send_CGBA(p, pCic->wCic, pU, j, 1, ucRange1);
        //+++end+++ masked by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30

        //added by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30
        ISUP_Send_CGBA(p, pMsu->wCic, pU, j, 1, ucRange1);

        break;

    case C_ISUP_CGU:
        for (i = ucTs; i < ucRange; i++)
        {
            //+++end+++ masked by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30
            //if ((i==0) || (i==16))
            // continue;
            //
            //if(i<16)
            // pCic = p->pCicInfo + i - 1;
            //else
            // pCic = p->pCicInfo + i - 2;
            //+++end+++ masked by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30

            if (!(pPcm->dwSTUsed & (1 << i)))
                continue;

            //+++start+++ added by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30
            wCicIdx = IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][i];

            if (INVALID_ISUPCIC_INDEX == wCicIdx) continue;

            pCic = &IsupCfg.pCicInfo[wCicIdx];

            //+++end+++ added by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30

            ISUP_HRB(E_ISUP_UNBLOCK, pCic, F_ISUP_HGBR);

            IsupOnCicEvent(E_ISUP_UNBLOCK, pCic, NULL, 0, F_ISUP_HGBR);
        }

        j = (ucRange1 + 1) / 8;

        if ((ucRange1 + 1) % 8)
            j++;

        //+++start+++ masked by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30
        //if(ucTs<16)
        // pCic = p->pCicInfo + ucTs - 1;
        //else
        // pCic = p->pCicInfo + ucTs - 2;
        //
        //ISUP_Send_CGUA(p, pCic->wCic, pU, j, 1, ucRange1);
        //+++end+++ masked by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30

        //added by xxb,for 060627-bug-大庆爱玛新公司-cgu回复的gua不一致,2006.8.30
        ISUP_Send_CGUA(p, pMsu->wCic, pU, j, 1, ucRange1);

        break;
    }
}

//单电路复原发送
void ISUP_CRS(WORD wEvent, PISUPCIC_INFO p, WORD wFuncModule, UCHAR ucT5)
{
    switch (p->wCRSStep)
    {
    case S_ISUP_IDLE:

        if ((wFuncModule == F_ISUP_CPC) || (wEvent == E_ISUP_RESET))
        {
            if (p->wBLSStep == S_ISUP_LOCALBLOCK)
			{
                //ISUP_BLS(E_ISUP_UNBLOCK, p, F_ISUP_CRS);
			}

            if (p->wBLRStep == S_ISUP_REMOTEBLOCK)
			{
                //ISUP_BLR(E_ISUP_UNBLOCK, p, F_ISUP_CRS);
			}

            if (p->wHLBStep == S_ISUP_LOCALBLOCK)
                ISUP_HLB(E_ISUP_UNBLOCK, p, F_ISUP_CRS);

            if (p->wHRBStep == S_ISUP_REMOTEBLOCK)
                ISUP_HRB(E_ISUP_UNBLOCK, p, F_ISUP_CRS);

            if (ucT5)
            {
                p->ucEnT[16] = 1;
                p->dwT[16]  = T16;
                p->ucCRSFlag = 1;
            }
            else
                p->ucCRSFlag = 0;

            p->ucEnT[17] = 1;

            p->dwT[17]  = T17;

            ISUP_Send_RSC(p);

            //+++begin+++ masked by xxb, for new no voice res circuit,2005.07.28
            // if(p->pCh->CallOp.wCallStep != S_ISUP_WaitRLC)
            //  p->pCh->CallOp.dwTimeCnt = 0;
            //+++end+++ masked by xxb, for new no voice res circuit,2005.07.28
            //+++begin+++ added by xxb, for new no voice res circuit,2005.07.28
            if (p->CallOp.wCallStep != S_ISUP_WaitRLC)
                p->CallOp.dwTimeCnt = 0;

            //+++end+++ added by xxb, for new no voice res circuit,2005.07.28

            // IsupToNextStep(p->pCh, S_ISUP_WaitRLC);//masked by xxb, for new no voice res circuit,2005.07.28
            IsupToNextStep(p, S_ISUP_WaitRLC);//added by xxb, for new no voice res circuit,2005.07.28

            p->ucEnT[5] = 0;

            p->ucEnT[1] = 0;

            p->wCRSStep = S_ISUP_WAIT_RLC;
        }

        break;

    case S_ISUP_WAIT_RLC:

        switch (wEvent)
        {
        case  E_ISUP_TIMER:

            if (p->ucEnT[17])
            {
                if (--p->dwT[17] == 0)
                {
                    if (p->wBLSStep == S_ISUP_LOCALBLOCK)
                        ISUP_BLS(E_ISUP_UNBLOCK, p, F_ISUP_CRS);

                    if (p->wBLRStep == S_ISUP_REMOTEBLOCK)
                        ISUP_BLR(E_ISUP_UNBLOCK, p, F_ISUP_CRS);

                    if (p->wHLBStep == S_ISUP_LOCALBLOCK)
                        ISUP_HLB(E_ISUP_UNBLOCK, p, F_ISUP_CRS);

                    if (p->wHRBStep == S_ISUP_REMOTEBLOCK)
                        ISUP_HRB(E_ISUP_UNBLOCK, p, F_ISUP_CRS);

                    p->ucEnT[16] = 0;

                    p->dwT[17]  = T17;

                    ISUP_Send_RSC(p);

                    p->wCRSStep = S_ISUP_WAIT_RLC;

                }
            }

            if (p->ucEnT[16])
            {
                if (--p->dwT[16] == 0)
                {
                    if (p->wBLSStep == S_ISUP_LOCALBLOCK)
                        ISUP_BLS(E_ISUP_UNBLOCK, p, F_ISUP_CRS);

                    if (p->wBLRStep == S_ISUP_REMOTEBLOCK)
                        ISUP_BLR(E_ISUP_UNBLOCK, p, F_ISUP_CRS);

                    if (p->wHLBStep == S_ISUP_LOCALBLOCK)
                        ISUP_HLB(E_ISUP_UNBLOCK, p, F_ISUP_CRS);

                    if (p->wHRBStep == S_ISUP_REMOTEBLOCK)
                        ISUP_HRB(E_ISUP_UNBLOCK, p, F_ISUP_CRS);

                    p->dwT[16] = T16;

                    ISUP_Send_RSC(p);

                    p->wCRSStep = S_ISUP_WAIT_RLC;

                }
            }

            break;

        case C_ISUP_RLC:
            p->wCRSStep = S_ISUP_IDLE;
            IsupStepToIdle(p);
            p->ucEnT[16] = 0;
            p->ucEnT[17] = 0;
            break;
        }

        break;
    }
}


//单电路复原接收
void ISUP_CRR(WORD wEvent, PISUPCIC_INFO p, WORD wFuncModule)
{
    if (wEvent == C_ISUP_RSC)
    {
        if (p->wBLSStep == S_ISUP_LOCALBLOCK)
            ISUP_BLS(E_ISUP_BLOCK, p, F_ISUP_CRS);

        if (p->wBLRStep == S_ISUP_REMOTEBLOCK)
            ISUP_BLR(E_ISUP_UNBLOCK, p, F_ISUP_CRS);

        //目前这样处理，不合规范
        if (p->wHLBStep == S_ISUP_LOCALBLOCK)
            ISUP_HLB(E_ISUP_UNBLOCK, p, F_ISUP_CRS);

        if (p->wHRBStep == S_ISUP_REMOTEBLOCK)
            ISUP_HRB(E_ISUP_BLOCK, p, F_ISUP_CRS);

        IsupOnCicEvent(E_ISUP_RESET, p, NULL, 0, F_ISUP_CRR);

        ISUP_Send_RLC(p);
    }
}


//群电路复原发送
void ISUP_CGRS(WORD wEvent, PISUP_PCM p, PVOID pV, WORD wLen, WORD wFuncModule)
{
    int i, n;
    PISUPCIC_INFO pCic;
    PISUP_MSU pMsu = (PISUP_MSU)pV;
    PUCHAR  pU;
    UCHAR ucLength;
    WORD wCic;
	DWORD dwStatus, dw;

    PPCM_INFO pPcm = &PcmInfo[p->ucLocalPcmNo];
    int  ts, range;
	
	PUCHAR	 p_convert_ch;
	UCHAR convert_ch;


    for (n = 0;n < pPcm->wBeginRangeCnt;n++)
    {
        if (pPcm->wStBeginRange[n])
        {
            ts = pPcm->wStBeginRange[n] >> 8;
            range = pPcm->wStBeginRange[n] & 0xff;

			if (ts < (pPcm->cic_start%32))	//cic_start和cic_end起过滤作用，在这个范围外的要干掉
			{
				if (range >((pPcm->cic_start % 32) - ts))	//range 还有吗？
				{
					range -= ((pPcm->cic_start % 32) - ts);	//range相应减少
					ts = (pPcm->cic_start % 32);
				}
				else
				{
					continue;
				}
			}

			if (ts+range > (pPcm->cic_end%32))
			{
				if ((pPcm->cic_end % 32) > ts )	//range 还有吗？
				{
					range = (pPcm->cic_end % 32) - ts;
				}
				else
				{
					continue;
				}
			}

        }
        else
        {
            continue;
        }

        switch (wEvent)
        {
        case E_ISUP_MTP3_UNUSED:
            p->wCGRSStep[n] = S_ISUP_UNAVAILABLE;
            p->ucEnT23[n] = 0;
            p->ucEnT22[n] = 0;
            continue;

        case E_ISUP_MTP3_USED:
            p->wCGRSStep[n] = S_ISUP_IDLE;
            continue;
        }

        switch (p->wCGRSStep[n])
        {
        case S_ISUP_IDLE:

            if (wEvent == E_ISUP_RESET)
            {
                for (i = ts;i <= ts + range;i++)
                {
                    pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][i]];

                    if (pCic->wBLSStep == S_ISUP_LOCALBLOCK)
                        ISUP_BLS(E_ISUP_UNBLOCK, pCic, F_ISUP_CRS);

                    if (pCic->wHLBStep == S_ISUP_LOCALBLOCK)
                        ISUP_HLB(E_ISUP_UNBLOCK, pCic, F_ISUP_CRS);

                    if (pCic->wHRBStep == S_ISUP_REMOTEBLOCK)
                        ISUP_HRB(E_ISUP_UNBLOCK, pCic, F_ISUP_CRS);

                    if (IsupCfg.bCircuitReset)
                    {
                        IsupToNextStep(pCic, S_ISUP_WaitReset);
                        IsupRmvFromIdleCicQueue(pCic);
                    }
                    else
                    {
                        IsupRmvFromIdleCicQueue(pCic);
                        IsupStepToIdle(pCic);
                    }
                }

                if (IsupCfg.bCircuitReset)
                {
                    pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][ts]];
                    ISUP_Send_GRS(p, pCic->wCic, range);
                    p->ucEnT23[n] = 1;
                    p->dwT23[n] = T23;
                    p->ucEnT22[n] = 1;
                    p->dwT22[n] = T22;
                    p->wCGRSStep[n] = S_ISUP_WAIT_GRA;
                }
            }

            break;

        case S_ISUP_WAIT_GRA:

            switch (wEvent)
            {
             case E_ISUP_RESET:
		for (i = ts;i <= ts + range;i++)
                {
                    pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][i]];

                    if (pCic->wBLSStep == S_ISUP_LOCALBLOCK)
                        ISUP_BLS(E_ISUP_UNBLOCK, pCic, F_ISUP_CRS);

                    if (pCic->wHLBStep == S_ISUP_LOCALBLOCK)
                        ISUP_HLB(E_ISUP_UNBLOCK, pCic, F_ISUP_CRS);

                    if (pCic->wHRBStep == S_ISUP_REMOTEBLOCK)
                        ISUP_HRB(E_ISUP_UNBLOCK, pCic, F_ISUP_CRS);


                    if (IsupCfg.bCircuitReset)
                    {
                        IsupToNextStep(pCic, S_ISUP_WaitReset);
                        IsupRmvFromIdleCicQueue(pCic);
                    }
                    else
                    {
                        IsupRmvFromIdleCicQueue(pCic);
                        IsupStepToIdle(pCic);
                    }
                }
		   break;
            case C_ISUP_GRA:
                pU = pMsu->pData;
                wCic = pMsu->wCic & 0x001f;

				/*//mask by yy for SC-5010
                if((wCic<16) && (n==1))	//SC-3262
                  continue;
                if((wCic>16) && (n==0))
                  continue;
				  */
				
				//add by yy for SC-5010, 2010.07.20
				if((wCic<ts) && (n==1))	//SC-3262
                  continue;
                if((wCic>ts) && (n==0))
                  continue;

                ucLength = *pU;
                pU += ucLength + 2;

				//add by ym for SMG131-25 2014/6/10
				dwStatus = *((DWORD *)pU);	//不管哪种范围，都使用dword。如果范围较小，后面会自动补0，即使补的不是0，也不会被使用到
								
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
                //for(i=n*15;i<n*15+15;i++)
                //{
                // pCic = p->pCicInfo + i;
                //
                // if(wStatus & (0x01<<(i-n*15)))
                for (i = ts;i <= ts + range;i++)
                {
                    pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][i]];

                    if (dwStatus & (0x01 << (i - ts)))
						ISUP_BLR(E_ISUP_BLOCK, pCic, F_ISUP_CGRS);
                    else
                        ISUP_BLR(E_ISUP_UNBLOCK, pCic, F_ISUP_CGRS);

                    IsupStepToIdle(pCic);
                }

                p->ucEnT22[n] = 0;

                p->ucEnT23[n] = 0;
                p->wCGRSStep[n] = S_ISUP_IDLE;
                break;

            case E_ISUP_TIMER:

                if (p->ucEnT22[n])
                {
                    if (--p->dwT22[n] == 0)
                    {
                        //for(i=n*15; i<n*15+15; i++)
                        //{
                        // pCic = p->pCicInfo + i;
                        for (i = ts;i <= ts + range;i++)
                        {
                            pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][i]];

                            if (pCic->wBLSStep == S_ISUP_LOCALBLOCK)
                                ISUP_BLS(E_ISUP_UNBLOCK, pCic, F_ISUP_CGRS);

                            if (pCic->wHLBStep == S_ISUP_LOCALBLOCK)
                                ISUP_HLB(E_ISUP_UNBLOCK, pCic, F_ISUP_CGRS);

                            if (pCic->wHRBStep == S_ISUP_REMOTEBLOCK)
                                ISUP_HRB(E_ISUP_UNBLOCK, pCic, F_ISUP_CGRS);
                        }

                        // pCic = p->pCicInfo + n * 15;
                        // ISUP_Send_GRS(p,pCic->wCic,14);
                        pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][ts]];
			    if(pPcm->wPcmLinkStatus == 0x0)
                        	ISUP_Send_GRS(p, pCic->wCic, range);

                        p->dwT22[n] = T22;
                    }
                }

                if (p->ucEnT23[n])
                {
                    if (--p->dwT23[n] == 0)
                    {
                        //for(i=n*15; i<n*15+15; i++)
                        //{
                        // pCic = p->pCicInfo + i;
                        for (i = ts;i <= ts + range;i++)
                        {
                            pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][i]];

                            if (pCic->wBLSStep == S_ISUP_LOCALBLOCK)
                                ISUP_BLS(E_ISUP_UNBLOCK, pCic, F_ISUP_CGRS);


                            if (pCic->wHLBStep == S_ISUP_LOCALBLOCK)
                                ISUP_HLB(E_ISUP_UNBLOCK, pCic, F_ISUP_CGRS);

                            if (pCic->wHRBStep == S_ISUP_REMOTEBLOCK)
                                ISUP_HRB(E_ISUP_UNBLOCK, pCic, F_ISUP_CGRS);

                        }

                        // pCic = p->pCicInfo + n * 15;
                        // ISUP_Send_GRS(p,pCic->wCic,14);
                        pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][ts]];
                        if(pPcm->wPcmLinkStatus == 0x0)
                          	ISUP_Send_GRS(p, pCic->wCic, range);

                        p->dwT23[n] = T23;

                        p->ucEnT22[n] = 0;
                    }
                }

                break;
            }
        }
    }

}

//群电路复原接收
void ISUP_CGRR(WORD wEvent, PISUP_PCM p, PVOID pV, WORD wLen, WORD wFuncModule)
{
    int i, j;
    PISUPCIC_INFO pCic;
    PISUP_MSU pMsu;
    PUCHAR  pU;
	UCHAR ucRange, ucLength;

    UCHAR  ucData[4] = {0, 0, 0, 0};
    PPCM_INFO pPcm = &PcmInfo[p->ucLocalPcmNo];
	UCHAR ucTs;

    switch (wEvent)
    {
    case C_ISUP_GRS:
        pMsu = (PISUP_MSU)pV;
        pU = pMsu->pData;

		ucTs = GetIsupCicTs(p->ucLocalPcmNo, pMsu->wCic);
		if (0xFF == ucTs) return;

        ucLength = *pU;
        pU += ucLength + 1;
        ucRange = *pU;

		if (ucRange + ucTs > 31)
            return;

		for (i = ucTs; i < ucTs + ucRange + 1; i++)
        {
            if (
				(!(pPcm->dwSTUsed & (1 << i)))
				|| (i<(pPcm->cic_start % 32))	//cic范围在定义范围外，gra状态设置为不可用
				|| (i>(pPcm->cic_end % 32))		//cic范围在定义范围外，gra状态设置为不可用
				)
            {
				j = (i - ucTs) / 8;
				ucData[j] |= 0x01 << ((i - ucTs) % 8);
                continue;
            }

            //pCic = p->pCicInfo + ucCount;
            pCic = &IsupCfg.pCicInfo[IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][i]];

            if (pCic->wBLRStep == S_ISUP_REMOTEBLOCK)
                ISUP_BLR(E_ISUP_UNBLOCK, pCic, F_ISUP_CGRR);

            if (pCic->wHRBStep == S_ISUP_REMOTEBLOCK)
                ISUP_HRB(E_ISUP_UNBLOCK, pCic, F_ISUP_CGRR);

            IsupOnCicEvent(E_ISUP_RESET, pCic, NULL, 0, F_ISUP_CGRR);

            if ((pCic->wHLBStep == S_ISUP_LOCALBLOCK) ||
                    (pCic->wBLSStep == S_ISUP_LOCALBLOCK) ||
                    (pCic->wBLSStep == S_ISUP_WAIT_BLA))
            {
				j = (i - ucTs) / 8;
				ucData[j] |= 0x01 << ((i - ucTs) % 8);
            }

            if (pCic->wBLSStep == S_ISUP_WAIT_UBA)
            {
                pCic->ucEnT[14] = 0;
                pCic->ucEnT[15] = 0;
                pCic->wBLSStep = S_ISUP_IDLE;
            }
        }

        j = (ucRange + 1) / 8;

        if ((ucRange + 1) % 8) j++;
		
	 if(pPcm->wPcmLinkStatus == 0x0)
       	ISUP_Send_GRA(p, ucData, j, pMsu->wCic, ucRange);

        break;
    }
}

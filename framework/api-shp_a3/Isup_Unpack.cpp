//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：Isup_unpack.cpp
//摘    要：isup消息解包部分
//

#include "platform/compat.h"
#ifdef OS_MSWIN
#include <windows.h>
#endif
#include <stdio.h>

#define _ISUP_UNPACK_CPP

#include "pcm.h"
#include "shssm.h"
#include "mcmmn/Ss7Msu.h"
#include "Isup.h"
#include "Isup_Unpack.h"


//目前只保存了主被叫号码和原被叫号码
void ISUP_SaveIAMInfo(PISUPCIC_INFO p, PVOID pV, WORD wLen)
{
    int nLen, nLen1, i, j;
// PCH_INFO pCh = p->pCh;//masked by xxb, for new no voice res circuit,2005.07.28
    PUCHAR   pU = (PUCHAR)pV;
// PCALL_OP pCall = &p->pCh->CallOp;//masked by xxb, for new no voice res circuit,2005.07.28
    PCALL_OP pCall = &p->CallOp;//added by xxb, for new no voice res circuit,2005.07.28
    PUCHAR pucTemp;
    UCHAR  uch;
    PISUP_MSU pIE;//added by xxb,for get Calling party's category,2005.03.30
    WORD *pw = NULL;//added by cxq, for Isup 获取主被叫号码参数设置, 2005.12.14
    
    PUCHAR	 p_convert_ch;
	UCHAR convert_ch;

    pCall->nRxCallerIdLen = 0;
    pCall->nRx1stPhoNumPos = 0;
    pCall->nRxCallerIdPos = 0;
    pCall->nRxPhoNumPos = 0;
    pCall->wReleaseReason = 0; //added by xxb, for get ISUP/ISDN release reason,2005.03.30

    if (wLen < 20)
        return;

    //+++start+++ added by xxb,for get Calling party's category,2005.03.30
    pIE = (PISUP_MSU)pV;

    pCall->btSigKD = pCall->btSigKA = pIE->pData[3];

    //+++end+++ added by xxb,for get Calling party's category,2005.03.30

	pCall->ucContinuity = pIE->pData[0];	//SC-3220 by pgy


    //取得被叫号码
    pU += 16;

    nLen = (int) * pU;//被叫号码位置

    pU += nLen;

    nLen1 = (int) * pU;//被叫号码参数长度

    pU++;

    if (nLen1 < 3)
        return;

    pucTemp = pU + 2;//被叫号码参数的号码位置

    //+++start+++ added by cxq, for Isup 获取主被叫号码参数设置, 2005.12.14
    pw = (WORD *)pU;

    p->wInboundPhoNumParam = *pw;
#ifdef CONVERTHIGHLOW
	p_convert_ch = (PUCHAR) &p->wInboundPhoNumParam;
	convert_ch = p_convert_ch[0];
	p_convert_ch[0] = p_convert_ch[1];
	p_convert_ch[1] = convert_ch;
#endif

    //+++ end +++ added by cxq, for Isup 获取主被叫号码参数设置, 2005.12.14
    j = 0;

    for (i = 0; i < nLen1 - 2; i++)
    {
        uch = (*pucTemp) & 0x0f;

        if (IsupCfg.AddressSignal[uch] != 0 && IsupCfg.AddressSignal[uch] != 0xf
                && j < RxPhoNumBUFSIZE - 1)
        {
            pCall->pcRxPhoNumBuf[j] = IsupCfg.AddressSignal[uch];
            j++;
        }

        if (((*pU) & 0x80) && (i == nLen1 - 3))
            continue;

        uch = ((*pucTemp) & 0xf0) >> 4;

        if (IsupCfg.AddressSignal[uch] != 0 && IsupCfg.AddressSignal[uch] != 0xf
                && j < RxPhoNumBUFSIZE - 1)
        {
            pCall->pcRxPhoNumBuf[j] = IsupCfg.AddressSignal[uch];
            j++;
        }

        pucTemp ++;
    }

    pCall->nRxPhoNumPos = j;

    //added "&& p->pCh" by xxb, for new no voice res circuit,2005.07.28

    if (NO_EVENT != nEventWorkMode && p->pCh)  //added by xxb,for 事件驱动,2004.09.08
    {
        EventFilter(E_CHG_RxPhoNumBuf, p->pCh->nAppCh, pCall->nRxPhoNumPos);
    }

    pCall->pcRxPhoNumBuf[j] = 0;

    if (nLen) pU = ((PUCHAR)pV) + 17;//如果有可选参数
    else     return;

    nLen = *pU;

    pU += nLen;

    if (nLen + 17 > wLen)
        return;

    while ((*pU) != 0x00)
    {
        nLen1 = *(pU + 1);//参数长度

        if ((*pU) == C_ISUP_PARAM_CGPN)//如果是主叫号码参数
        {
            pucTemp = pU + 4;
            //+++start+++ added by cxq, for Isup 获取主被叫号码参数设置, 2005.12.14
            pw = (WORD *)(pU + 2);
            p->wInboundCallerNumParam = *pw;
#ifdef CONVERTHIGHLOW
			p_convert_ch = (PUCHAR) &p->wInboundCallerNumParam;
			convert_ch = p_convert_ch[0];
			p_convert_ch[0] = p_convert_ch[1];
			p_convert_ch[1] = convert_ch;
#endif
            //+++ end +++ added by cxq, for Isup 获取主被叫号码参数设置, 2005.12.14

            j = 0;

            for (i = 0; i < nLen1 - 2; i++)
            {
                uch = (*pucTemp) & 0x0f;
                //+++begin+++ masked by xxb,for ISUP地址信号增加备用信号,2005.06.27
                // if((uch >= 0) && (uch <= 9))
                // {
                //  pCall->szRxCallerIdBuf[j] = uch + 0x30;
                //  j++;
                // }
                //+++end+++ masked by xxb,for ISUP地址信号增加备用信号,2005.06.27

                //+++begin+++ added by xxb,for ISUP地址信号增加备用信号,2005.06.27

                if (IsupCfg.AddressSignal[uch] != 0 && IsupCfg.AddressSignal[uch] != 0xf)
                {
                    pCall->szRxCallerIdBuf[j] = IsupCfg.AddressSignal[uch];
                    j++;
                }//+++end+++ added by xxb,for ISUP地址信号增加备用信号,2005.06.27

                if (((*(pU + 2)) & 0x80) && (i == nLen1 - 3))
                    continue;

                uch = ((*pucTemp) & 0xf0) >> 4;

                //+++begin+++ masked by xxb,for ISUP地址信号增加备用信号,2005.06.27
                // if((uch >= 0) && (uch <= 9))
                // {
                //  pCall->szRxCallerIdBuf[j] = uch + 0x30;
                //  j++;
                // }
                //+++end+++ masked by xxb,for ISUP地址信号增加备用信号,2005.06.27

                //+++begin+++ added by xxb,for ISUP地址信号增加备用信号,2005.06.27
                if (IsupCfg.AddressSignal[uch] != 0 && IsupCfg.AddressSignal[uch] != 0xf)
                {
                    pCall->szRxCallerIdBuf[j] = IsupCfg.AddressSignal[uch];
                    j++;
                }//+++end+++ added by xxb,for ISUP地址信号增加备用信号,2005.06.27

                pucTemp ++;
            }

            pCall->nRxCallerIdLen = j;

            pCall->szRxCallerIdBuf[j] = 0;
        }

        if ((*pU) == C_ISUP_PARAM_OCN ||
                ((*pU) == C_ISUP_PARAM_RGN
                 && IsupCfg.bSaveRGNTo1stPhoNumStr)//added by xxb, for 060310-new-广州国联-Isup中增加配置项，选择原始被叫号码或者改发号码为第一被叫号码,2006.04.04
           )//如果是原被叫号码参数
        {
            pucTemp = pU + 4;

            j = 0;

            for (i = 0; i < nLen1 - 2; i++)
            {
                uch = (*pucTemp) & 0x0f;

                if (IsupCfg.AddressSignal[uch] != 0 && IsupCfg.AddressSignal[uch] != 0xf
                        && j < RxPhoNumBUFSIZE - 1)
                {
                    pCall->pcRx1stPhoNumBuf[j] = IsupCfg.AddressSignal[uch];
                    j++;
                }

                if (((*(pU + 2)) & 0x80) && (i == nLen1 - 3))
                    continue;

                uch = ((*pucTemp) & 0xf0) >> 4;

                if (IsupCfg.AddressSignal[uch] != 0 && IsupCfg.AddressSignal[uch] != 0xf
                        && j < RxPhoNumBUFSIZE - 1)
                {
                    pCall->pcRx1stPhoNumBuf[j] = IsupCfg.AddressSignal[uch];
                    j++;
                }

                pucTemp ++;
            }

            pCall->nRx1stPhoNumPos = j;

            pCall->pcRx1stPhoNumBuf[j] = 0;
        }

        pU += nLen1 + 2;
    }

    return;
}

void ISUP_SaveSAMInfo(PISUPCIC_INFO p, PVOID pV, WORD wLen)
{
    PISUP_MSU pMsu = (PISUP_MSU)pV;
    PUCHAR    pU = pMsu->pData;
// PCALL_OP pCall = &p->pCh->CallOp;//masked by xxb, for new no voice res circuit,2005.07.28
    PCALL_OP pCall = &p->CallOp;//added by xxb, for new no voice res circuit,2005.07.28
    UCHAR i, j, ucLen, ucOdd, uch;

    i = *pU;
    pU += i;

    ucLen = *pU;//号码长度
    pU++;
    i = *pU;   //号码个数的奇偶
    ucOdd = i & 0x80;

    pU ++;//号码位置
    j = pCall->nRxPhoNumPos;

    for (i = 0; i < ucLen - 1; i++)
    {
        uch = (*pU) & 0x0f;

        if (IsupCfg.AddressSignal[uch] != 0 && IsupCfg.AddressSignal[uch] != 0xf
                && j < RxPhoNumBUFSIZE - 1)
        {
            pCall->pcRxPhoNumBuf[j] = IsupCfg.AddressSignal[uch];
            j++;
        }

        if (ucOdd && (i == ucLen - 2))
            continue;

        uch = ((*pU) & 0xf0) >> 4;

        if (IsupCfg.AddressSignal[uch] != 0 && IsupCfg.AddressSignal[uch] != 0xf
                && j < RxPhoNumBUFSIZE - 1)
        {
            pCall->pcRxPhoNumBuf[j] = IsupCfg.AddressSignal[uch];
            j++;
        }

        pU ++;
    }

    pCall->nRxPhoNumPos = j;

    //added "&& p->pCh" by xxb, for new no voice res circuit,2005.07.28

    if (NO_EVENT != nEventWorkMode && p->pCh)  //added by xxb,for 事件驱动,2004.09.08
    {
        EventFilter(E_CHG_RxPhoNumBuf, p->pCh->nAppCh, pCall->nRxPhoNumPos);
    }

    return;
}

WORD ISUP_GetRELInfo(PISUPCIC_INFO p, PUCHAR pucData, WORD wLen)
{
    PISUP_MSU pMsu = (PISUP_MSU)pucData;
    PUCHAR    pU;
    UCHAR i, j;

    if (pMsu->ucMessageType != C_ISUP_REL)
        return 0;

    pU = pMsu->pData;

    i = *pU;

    pU += i;

    j = *pU;

    if (j < 2)
        return 0;

    pU++;

    i = *pU;

    if (i & 0x80) return (*(pU + 1)) & 0x7f;
    else         return (*(pU + 2)) & 0x7f;

}

WORD ISUP_GetINRInfo(PISUPCIC_INFO p, PUCHAR pucData, WORD wLen)
{
    PISUP_MSU pMsu = (PISUP_MSU)pucData;
    WORD    *pW = (WORD *)pMsu->pData;
#ifdef CONVERTHIGHLOW
	PUCHAR	p_convert_ch;
	UCHAR convert_ch;

	p_convert_ch = (PUCHAR) pW;
	convert_ch = p_convert_ch[0];
	p_convert_ch[0] = p_convert_ch[1];
	p_convert_ch[1] = convert_ch;
#endif
    return *pW;
}

BOOL ISUP_GetINFInfo(PISUPCIC_INFO p, PUCHAR pucData, WORD wLen)
{
    PISUP_MSU pMsu = (PISUP_MSU)pucData;
    PUCHAR pU = pMsu->pData;
    UCHAR ucData = *pU;
    UCHAR ucLen, ucOdd, uch;
    int i, j;
// PCALL_OP pCall = &p->pCh->CallOp;//masked by xxb, for new no voice res circuit,2005.07.28
    PCALL_OP pCall = &p->CallOp;//added by xxb, for new no voice res circuit,2005.07.28
    pCall->nRxCallerIdLen = 0;
    pCall->nRxCallerIdPos = 0;

    if ((ucData & 0x03) == 0x03)
    {
        pU += 2;
        ucLen = *pU;
        pU += ucLen;

        while (*pU != 0x00)
        {
            if (*pU == C_ISUP_PARAM_CGPN)
            {
                j = 0;
                ucLen = *(pU + 1) - 2;
                ucOdd = *(pU + 2) & 0x80;
                pU += 4;

                for (i = 0; i < ucLen; i++)
                {
                    uch = *pU & 0x0f;

                    if ((uch >= 0) && (uch <= 9))
                    {
                        pCall->szRxCallerIdBuf[j] = uch + 0x30;
                        j++;
                    }

                    if (ucOdd && (i == ucLen - 1))
                    {
                        pU ++;
                        continue;
                    }

                    uch = (*pU & 0xf0) >> 4;

                    if ((uch >= 0) && (uch <= 9))
                    {
                        pCall->szRxCallerIdBuf[j] = uch + 0x30;
                        j++;
                    }

                    pU ++;
                }

                pCall->nRxCallerIdLen = j;
            }
            else
            {
                ucLen = *(pU + 1);
                pU += ucLen + 2;
            }
        }
    }

    return TRUE;
}

//Start Add by pgy for SC-3220
BOOL ISUP_GetCOTInfo(PISUPCIC_INFO p, PUCHAR pucData, WORD wLen)
{
	PISUP_MSU pMsu = (PISUP_MSU)pucData;
	PUCHAR pU = pMsu->pData;
	UCHAR ucData = *pU;
	return ucData&0x01;	//返回值0 导通校验失败，返回值1 导通校验成功
}
//End Add by pgy for SC-3220
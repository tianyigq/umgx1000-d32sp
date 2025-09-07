#include "platform/compat.h"

#ifdef OS_MSWIN
#include <windows.h>
#endif
#include <stdio.h>
//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：Isup_pack.cpp
//摘    要：isup消息装载部分
//

#define _ISUP_PACK_CPP

#include "pcm.h"

#include "shssm.h"
#include "mcmmn/Ss7Msu.h"
#include "../ss7/server.impl-ss7server/MsuQueue.h"
#include "Ss7Clnt.h"   // appended by cxg for multi-DPC,2002.04.02
#include "Isup.h"
#include "Isup_pack.h"
#include "Isup_pcm.h"

extern SPC  Opc;
extern int  nMaxDpc;         // appended by cxg for multi-DPC,2002.04.02
extern DPCLIST DpcList[MAX_DPC];       // appended by cxg for multi-DPC,2002.04.02
extern BOOL Ss7SendMsu(WORD wLen, PVOID pV, int nDpcIndex); // appended by cxg for multi-DPC,2002.04.02
extern BOOL ValidateMtp3Usable(UCHAR ucLocalPcmNo);   // appended by cxg for multi-DPC,2002.04.02
extern UCHAR ucSubService;// added by xxb, for Ss7子业务字段可配置,2005.02.28
BOOL ISUP_Pack(PISUP_INFO p);

void IsupSetMsuRouteLabel(WORD nLocalPcmNo, PVOID pV)
{

    PUCHAR  pucData  = (PUCHAR) pV;
    PMSU_HEAD pSs7Head = (PMSU_HEAD)pV;

    int nDpcIndex = PcmInfo[nLocalPcmNo].nDpcIndex;
    PSPC pDpc = &DpcList[nDpcIndex].Dpc;

    // 设置DPC字段
    pSs7Head->Dpc.ucSp  = pDpc->ucSp ;
    pSs7Head->Dpc.ucSsa = pDpc->ucSsa;
    pSs7Head->Dpc.ucMsa = pDpc->ucMsa;

    // 设置OPC字段
    pSs7Head->Opc.ucSp  = DpcList[nDpcIndex].Opc.ucSp;
    pSs7Head->Opc.ucSsa = DpcList[nDpcIndex].Opc.ucSsa;
    pSs7Head->Opc.ucMsa = DpcList[nDpcIndex].Opc.ucMsa;
    //++End++added by ouyang for 多opc,2004.7.8

#ifdef CONVERTHIGHLOW
	pucData[7] = pucData[9] & 0x0f; //SLC用CIC的低4位 CIC是一个word，它的低4位是第二个字节的低4位！
#else
    pucData[7] = pucData[8] & 0x0f; //SLC用CIC的低4位
#endif

}

BOOL IsupSendMsu(WORD wLen, PVOID pV)
{

    PUCHAR  pucData  = (PUCHAR) pV;
    PMSU_HEAD pSs7Head = (PMSU_HEAD)pV;

    int nLocalPcmNo = (int) GetIsupCicPcm(&pucData[8]);
    int nDpcIndex = PcmInfo[nLocalPcmNo].nDpcIndex;
    PSPC pDpc = &DpcList[nDpcIndex].Dpc;

    // 将MSU中的本地PCM编号翻译成服务器配置中CIC字段
    /* if(PcmInfo[nLocalPcmNo].wCicPcm == 0xffff)
     {
    #ifdef SHP_A3_TRACE
      wsprintf(szDVStr,
        "<ISUP@IsupSendMsu> ERROR: CicPcm for LocalPcm[%d] undefined",
        nLocalPcmNo);
      OutputDebugString(szDVStr);
    #endif
      return FALSE;
     }
     ChangeIsupCicPcm(&pucData[8], PcmInfo[nLocalPcmNo].wCicPcm);
     */

    // 设置DPC字段
    pSs7Head->Dpc.ucSp  = pDpc->ucSp ;
    pSs7Head->Dpc.ucSsa = pDpc->ucSsa;
    pSs7Head->Dpc.ucMsa = pDpc->ucMsa;

    //++Start++masked by ouyang for 多opc,2004.7.8
    /*
    // 设置OPC字段
    pSs7Head->Opc.ucSp  = Opc.ucSp;
    pSs7Head->Opc.ucSsa = Opc.ucSsa;
    pSs7Head->Opc.ucMsa = Opc.ucMsa;
    */
    //++End++masked by ouyang for 多opc,2004.7.8

    //++Start++added by ouyang for 多opc,2004.7.8
    // 设置OPC字段
    pSs7Head->Opc.ucSp  = DpcList[nDpcIndex].Opc.ucSp;
    pSs7Head->Opc.ucSsa = DpcList[nDpcIndex].Opc.ucSsa;
    pSs7Head->Opc.ucMsa = DpcList[nDpcIndex].Opc.ucMsa;
    //++End++added by ouyang for 多opc,2004.7.8
#ifdef CONVERTHIGHLOW
	pucData[7] = pucData[9] & 0x0f; //SLC用CIC的低4位 CIC是一个word，它的低4位是第二个字节的低4位！
#else
    pucData[7] = pucData[8] & 0x0f; //SLC用CIC的低4位
#endif

    return Ss7SendMsu(wLen, pV, nDpcIndex);
}

// modified by xxb,for ISUP地址信号增加备用信号,2005.06.27
UCHAR CharToIsupPhoNum(char c)
{
    if (c == 0 || c == 0xf) return 0xff;

    for (int i = 0;i < 16;i++)
    {
        if (IsupCfg.AddressSignal[i] == c)
            return i;
    }

    return 0xff;
}


//目前只支持发送必选的参数和主叫号码参数
BOOL ISUP_Send_IAM(PISUPCIC_INFO p, PUCHAR pucPhoNum, WORD wLen)
{
    PISUP_PARAM pParam, pParam1;
    ISUP_INFO Isup;
    PISUP_INFO pIsup = &Isup;
    WORD *pw;

	PUCHAR	 p_convert_ch;
	UCHAR convert_ch;

    int i, r, u;
    //+++start+++ added by cxq for 函数优先, 2007.07.17
    int bOFCI = 0;
    int bUSI = 0;
    int bOCN = 0;
    int bCGPN = 0;
	int bRGN = 0;
    //+++ end +++ added by cxq for 函数优先, 2007.07.17
	
    if (p->bIAM == TRUE)
    {
        int    nLen, nLen1, nLen2;
        ISUP_MSU  Isup_Msu;
        PISUP_MSU  pMsu = (PISUP_MSU) & Isup_Msu;
        PUCHAR   pU = (PUCHAR) & Isup_Msu;
        PUCHAR   pU1 = NULL;

        memcpy(pMsu, p->ucIAMContent, p->wIAMLength);
        pMsu->wCic = p->wCic;
        pMsu->ucSIO = (ucSubService << 4) | (SIO_ISUP & 0x0f);

        //改被叫
        //取得被叫号码
        pU += 16;
        nLen = (int) * pU;//被叫号码位置
        pU += nLen;
        nLen1 = (int) * pU;//被叫号码参数长度
        pU1 = pU;
        pU1++;
		
        pw = (WORD *)pU1;
        *pw = p->wPhoNumParam;
#ifdef CONVERTHIGHLOW
		p_convert_ch = (PUCHAR) pw;
		convert_ch = p_convert_ch[0];
		p_convert_ch[0] = p_convert_ch[1];
		p_convert_ch[1] = convert_ch;
#endif

		//modified by yy for OS-1728, 2012.08.02
        //if (wLen % 2) pU1[0] |= 0x80;
        //else         pU1[0] &= 0x7f;

        pU1 += 2;

        for (i = 0; i < wLen; i++)
        {
            r = i % 2;

            if ((u = CharToIsupPhoNum(pucPhoNum[i])) == 0xff)
            {
                wErrorCode = C_ERROR_INVALID_PARAMETER;
                wsprintf(szSsmErrMsg, "Phone Number must be 0..9! pcm=%u ts=%u", p->ucLocalPcmNo, p->ucTs);
                return FALSE;
            }

            *pU1 = (r == 0) ? u : (u << 4) | (*pU1);

            if (r == 1) pU1++;
        }

		//+++start+++ added by yy for OS-1728, 2012.08.02
		if (IsupCfg.ucSendCalledSTSignal && wLen)
		{
			UCHAR uTS = 0x0f;
			r = wLen % 2;
			*pU1 = (r == 0) ? uTS : (uTS << 4) | *pU1;
			wLen++;
		}

		if (wLen % 2) pU[1] |= 0x80;
        else         pU[1] &= 0x7f;
		//+++end+++

        nLen2 = 2 + (wLen + 1) / 2;

        *pU = nLen2;
        pU += nLen2 + 1;

        //移位
        pU1 = p->ucIAMContent + 19 + nLen1;
        memcpy(pU, pU1, p->wIAMLength - 19 - nLen1);
        p->wIAMLength = p->wIAMLength + nLen2 - nLen1;

        //if (!IsupSendMsu(p->wIAMLength, (PVOID)pMsu))	//SC-2932
		IsupSetMsuRouteLabel(p->ucLocalPcmNo, (PVOID)pMsu);	

#ifdef CONVERTHIGHLOW
		p_convert_ch = (PUCHAR) & Isup_Msu;
		convert_ch = p_convert_ch[12];
		p_convert_ch[12] = p_convert_ch[13];
		p_convert_ch[13] = convert_ch;
#endif
		
		if (!Ss7SendMsu(p->wIAMLength, (PVOID)pMsu, PcmInfo[p->ucLocalPcmNo].nDpcIndex))
        {
            wErrorCode = C_ERROR_OP_UNOPENED;
            wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
            return FALSE;
        }

        p->bIAM = FALSE;
    }
    else
    {
        pIsup->wCic = p->wCic;
        pIsup->wLocPcm = p->ucLocalPcmNo;
        pIsup->ucMessageType = C_ISUP_IAM;
        pIsup->ucOption = 1;
        pIsup->ucIsupParamTotal_F = 0;
        pIsup->ucIsupParamTotal_V = 0;
        pIsup->ucIsupParamTotal_O = 0;

        pParam = &pIsup->IsupParam_F[0];
        pParam->ucLength = 1;
        pParam->ucContent[0] = p->ucNatureOfConnectionInd;//连接性质表示语

        pParam = &pIsup->IsupParam_F[1];
        pParam->ucLength = 2;
        pw = (WORD *)pParam->ucContent;
        *pw = p->wForwardCallInd;//前向呼叫表示语
#ifdef CONVERTHIGHLOW
		p_convert_ch = (PUCHAR) pw;
		convert_ch = p_convert_ch[0];
		p_convert_ch[0] = p_convert_ch[1];
		p_convert_ch[1] = convert_ch;
#endif

        pParam = &pIsup->IsupParam_F[2];
        pParam->ucLength = 1;
        pParam->ucContent[0] = p->ucCAT;          //主叫用户表示语

        pParam = &pIsup->IsupParam_F[3];
        pParam->ucLength = 1;
        pParam->ucContent[0] = p->ucTransmissionMediumRequire;  //网络资源表示语,目前支持64Kbps无限制, by ouyang for TMR可配置,2003.12.31

        pIsup->ucIsupParamTotal_F = 4;



        //下面处理可变固定部分
        pParam = &pIsup->IsupParam_V[0];

        pw = (WORD *)pParam->ucContent;
        *pw = p->wPhoNumParam;
#ifdef CONVERTHIGHLOW
		p_convert_ch = (PUCHAR) pw;
		convert_ch = p_convert_ch[0];
		p_convert_ch[0] = p_convert_ch[1];
		p_convert_ch[1] = convert_ch;
#endif

		//modified by yy for OS-1728, 2012.08.02
        //if (wLen % 2) pParam->ucContent[0] |= 0x80;
        //else         pParam->ucContent[0] &= 0x7f;


        PUCHAR pU = &pParam->ucContent[2];

        for (i = 0; i < wLen; i++)
        {
            r = i % 2;

            if ((u = CharToIsupPhoNum(pucPhoNum[i])) == 0xff)
            {
                wErrorCode = C_ERROR_INVALID_PARAMETER;
                wsprintf(szSsmErrMsg, "Phone Number must be 0..9! pcm=%u ts=%u", p->ucLocalPcmNo, p->ucTs);
                return FALSE;
            }

            *pU = (r == 0) ? u : (u << 4) | (*pU);

            if (r == 1) pU++;

        }

		//+++start+++ added by yy for OS-1728, 2012.08.02
		if (IsupCfg.ucSendCalledSTSignal && wLen)
		{
			UCHAR uTS = 0x0f;
			r = wLen % 2;
			*pU = (r == 0) ? uTS : (uTS << 4) | *pU;
			wLen++;
		}

		if (wLen % 2) pParam->ucContent[0] |= 0x80;
        else         pParam->ucContent[0] &= 0x7f;
		//++end+++

        pParam->ucLength = 2 + (wLen + 1) / 2;

        pIsup->ucIsupParamTotal_V = 1;

        //任选部分参数
        pParam = &pIsup->IsupParam_O[0];
        pIsup->ucIsupParamTotal_O = 0;

        //added by xxb,for 上海欣国-Isup驱动提供UserTouserInfo参数的配置项,2006.08.23

        for (i = 0; i < p->ucIAMIsupParamTotal_O; i++)
        {
            pParam1 = &p->IsupIAMParam_O[i];

            switch (pParam1->ucType)
            {
            case C_ISUP_PARAM_OFCI:
                bOFCI = 1;
                break;
            case C_ISUP_PARAM_USI:
                bUSI = 1;
                break;
            case C_ISUP_PARAM_OCN:
                bOCN = 1;
                break;
            case C_ISUP_PARAM_CGPN:
                bCGPN = 1;
                break;
			case C_ISUP_PARAM_RGN:
				bRGN = 1;
				break;
            }

            pParam = &pIsup->IsupParam_O[pIsup->ucIsupParamTotal_O++];

            memcpy(pParam->ucContent, pParam1->ucContent, pParam1->ucLength);
            pParam->ucLength = pParam1->ucLength;
            pParam->ucType = pParam1->ucType;
        }
		

		if (p->CallOp.nTxRedirectingNumLen && bRGN == 0)
		{//改发的号码
			pParam = &pIsup->IsupParam_O[pIsup->ucIsupParamTotal_O];
			pParam->ucType = C_ISUP_PARAM_RGN;
			pw = (WORD *)pParam->ucContent;
            *pw = p->wRedirectingNumberParam;
			
#ifdef CONVERTHIGHLOW
			p_convert_ch = (PUCHAR) pw;
			convert_ch = p_convert_ch[0];
			p_convert_ch[0] = p_convert_ch[1];
			p_convert_ch[1] = convert_ch;
#endif

            if (p->CallOp.nTxRedirectingNumLen % 2)
                pParam->ucContent[0] |= 0x80;
            else
                pParam->ucContent[0] &= 0x7f;

// #ifdef CONVERTHIGHLOW
// 			p_convert_ch = (PUCHAR) pw;
// 			convert_ch = p_convert_ch[0];
// 			p_convert_ch[0] = p_convert_ch[1];
// 			p_convert_ch[1] = convert_ch;
// #endif

			
            pU = &pParam->ucContent[2];
			
            memcpy(pU, p->CallOp.szTxRedirectingNum, (p->CallOp.nTxRedirectingNumLen + 1) / 2);
			
            pParam->ucLength = 2 + (p->CallOp.nTxRedirectingNumLen + 1) / 2;
			
            pIsup->ucIsupParamTotal_O++;
		}

        if (p->CallOp.nTxCallerIdLen && bCGPN == 0)// 如果有主叫号码，则发送
        {
            pParam = &pIsup->IsupParam_O[pIsup->ucIsupParamTotal_O];
            pParam->ucType = C_ISUP_PARAM_CGPN;

            pw = (WORD *)pParam->ucContent;
            *pw = p->wCallerNumParam;//用户号码

#ifndef CONVERTHIGHLOW
            if (p->CallOp.nTxCallerIdLen % 2)
                pParam->ucContent[0] |= 0x80;
            else
                pParam->ucContent[0] &= 0x7f;
#else
			if (p->CallOp.nTxCallerIdLen % 2)
                pParam->ucContent[1] |= 0x80;
            else
                pParam->ucContent[1] &= 0x7f;
#endif

//#if 0
#ifdef CONVERTHIGHLOW
			p_convert_ch = (PUCHAR) pw;
			convert_ch = p_convert_ch[0];
			p_convert_ch[0] = p_convert_ch[1];
			p_convert_ch[1] = convert_ch;
//#endif
#endif
            pU = &pParam->ucContent[2];

            memcpy(pU, p->CallOp.szTxCallerIdBuf, (p->CallOp.nTxCallerIdLen + 1) / 2);

            pParam->ucLength = 2 + (p->CallOp.nTxCallerIdLen + 1) / 2;

            pIsup->ucIsupParamTotal_O++;
        }

        // by liuby for 原被叫地址 04.8.2
        pParam = &pIsup->IsupParam_O[pIsup->ucIsupParamTotal_O];

        if (p->CallOp.nTxOriginalCalleeIdLen && bOCN == 0)//如果原被叫地址存在，则发送
        {
            pParam->ucType = C_ISUP_PARAM_OCN;

            pw = (WORD *)pParam->ucContent;
            *pw = p->wOriginalCalleeParam; //原被叫参数

#ifdef CONVERTHIGHLOW
			p_convert_ch = (PUCHAR) pw;
			convert_ch = p_convert_ch[0];
			p_convert_ch[0] = p_convert_ch[1];
			p_convert_ch[1] = convert_ch;
#endif

            if (p->CallOp.nTxOriginalCalleeIdLen % 2)
                pParam->ucContent[0] |= 0x80;
            else
                pParam->ucContent[0] &= 0x7f;

// #ifdef CONVERTHIGHLOW
// 			p_convert_ch = (PUCHAR) pw;
// 			convert_ch = p_convert_ch[0];
// 			p_convert_ch[0] = p_convert_ch[1];
// 			p_convert_ch[1] = convert_ch;
// #endif

            pU = &pParam->ucContent[2];

            memcpy(pU, p->CallOp.szTxOriginalCalleeIdBuf, (p->CallOp.nTxOriginalCalleeIdLen + 1) / 2);

            pParam->ucLength = 2 + (p->CallOp.nTxOriginalCalleeIdLen + 1) / 2;

            pIsup->ucIsupParamTotal_O++;

            p->CallOp.nTxOriginalCalleeIdLen = 0; //added by xxb, for SsmSetTxOriginalCallerID呼出后原被叫清空,2005.12.13
        }

        // 根据操作结果，进一步操作
        //+++ END +++ added by yushu for 061010-BUG-上海欣国-使SsmSetIsupFlag支持设置IAM的用户服务信息域, 2006-11-7
        if (bUSI == 0)
        {
            // by cxq for 用户业务信息,2005.6.29
            //+++START+++ added by yushu for 061010-BUG-上海欣国-使SsmSetIsupFlag支持设置IAM的用户服务信息域, 2006-11-7
            // 查找是否自定义
            for (i = 0; i < p->ucIAMIsupParamTotal_O; i++)
            {
                if (p->IsupIAMParam_O[i].ucType == C_ISUP_PARAM_USI)
                    break;
            }

            pParam = &pIsup->IsupParam_O[pIsup->ucIsupParamTotal_O];

            //+++START+++ added by yushu for 061010-BUG-上海欣国-使SsmSetIsupFlag支持设置IAM的用户服务信息域, 2006-11-7

            if (i == p->ucIAMIsupParamTotal_O) // 没有自定义
            {
                //+++ END +++ added by yushu for 061010-BUG-上海欣国-使SsmSetIsupFlag支持设置IAM的用户服务信息域, 2006-11-7
                if (p->CallOp.nSubscriberSILen)
                {
                    pParam->ucType = C_ISUP_PARAM_USI;

                    memcpy(pParam->ucContent, p->CallOp.szSubscriberSI, p->CallOp.nSubscriberSILen);

                    pParam->ucLength = p->CallOp.nSubscriberSILen;
                    pIsup->ucIsupParamTotal_O++;
                    //+++START+++ added by yushu for 061010-BUG-上海欣国-使SsmSetIsupFlag支持设置IAM的用户服务信息域, 2006-11-7
                }
            }
            else //有自定义
            {
                pParam->ucType = C_ISUP_PARAM_USI;

                memcpy(pParam->ucContent, p->IsupIAMParam_O[i].ucContent, p->IsupIAMParam_O[i].ucLength);

                pParam->ucLength = p->IsupIAMParam_O[i].ucLength;
                pIsup->ucIsupParamTotal_O++;
                //+++ END +++ added by yushu for 061010-BUG-上海欣国-使SsmSetIsupFlag支持设置IAM的用户服务信息域, 2006-11-7
            }
        }

        // by cxq for 任选前向呼叫表示语,2005.9.14
        pParam = &pIsup->IsupParam_O[pIsup->ucIsupParamTotal_O];

        if (p->CallOp.bOptionalFCI && bOFCI == 0)
        {
            pParam->ucType = C_ISUP_PARAM_OFCI;

            pParam->ucContent[0] = p->CallOp.cOptionalFCI;

            pParam->ucLength = 1;
            pIsup->ucIsupParamTotal_O++;
        }

        //+++ end +++ modified by cxq for 函数优先, 2007.07.17

        if (!ISUP_Pack(pIsup))
        {
            wErrorCode = C_ERROR_OP_UNOPENED;
            wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
            return FALSE;
        }
    }

    p->CallOp.wReleaseReason = 0; //added by xxb, for get ISUP/ISDN release reason,2005.03.30

    return TRUE;
}

BOOL ISUP_Send_ACM(PISUPCIC_INFO p)
{
    PISUP_PARAM pParam;
    ISUP_INFO Isup;
    PISUP_INFO pIsup = &Isup;
    WORD  *pwData ;

	PUCHAR	 p_convert_ch;
	UCHAR convert_ch;

    //---Start--- added by cxq for ISUP用户部分参数设置,05.06.07
    if (p->bACM == TRUE)
    {
        ISUP_MSU  Isup_Msu;
        PISUP_MSU  pMsu = (PISUP_MSU) & Isup_Msu;

        memcpy(pMsu, p->ucACMContent, p->wACMLength);
        pMsu->wCic = p->wCic;
        pMsu->ucSIO = /*SIO_ISUP*/(ucSubService << 4) | (SIO_ISUP & 0x0f);

        //if (!IsupSendMsu(p->wACMLength, (PVOID)pMsu))// 	 SC-2932
		IsupSetMsuRouteLabel(p->ucLocalPcmNo, (PVOID)pMsu);
		if (!Ss7SendMsu(p->wACMLength, (PVOID)pMsu, PcmInfo[p->ucLocalPcmNo].nDpcIndex))
        {
            wErrorCode = C_ERROR_OP_UNOPENED;
            wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
            return FALSE;
        }

        p->bACM = FALSE;
    }

    //---End--- added by cxq for ISUP用户部分参数设置,05.06.07
    else
    {
    	PISUP_PARAM pParam1;
        pIsup->wCic = p->wCic;
        pIsup->wLocPcm = p->ucLocalPcmNo;
        pIsup->ucMessageType = C_ISUP_ACM;
        pIsup->ucOption = 1;
        pIsup->ucIsupParamTotal_F = 0;
        pIsup->ucIsupParamTotal_V = 0;
        pIsup->ucIsupParamTotal_O = 0;

        //处理后向呼叫表示语
        pParam = &pIsup->IsupParam_F[0];
        pParam->ucLength = 2;
        pwData = (WORD *)pParam->ucContent;
        *pwData = p->wACM;
#ifdef CONVERTHIGHLOW
		p_convert_ch = (PUCHAR) pwData;
		convert_ch = p_convert_ch[0];
		p_convert_ch[0] = p_convert_ch[1];
		p_convert_ch[1] = convert_ch;
#endif
        pIsup->ucIsupParamTotal_F = 1;

		/*+++start+++ add by fangbo for DS-56310, 2017-08-30 */
		pParam = &pIsup->IsupParam_O[0];
		pParam->ucLength = 2;
		pParam->ucType = C_ISUP_PARAM_CI;
		pwData = (WORD *)pParam->ucContent;
		*pwData = p->wBackwardCallInd;

#ifdef CONVERTHIGHLOW
		p_convert_ch = (PUCHAR) pwData;
		convert_ch = p_convert_ch[0];
		p_convert_ch[0] = p_convert_ch[1];
		p_convert_ch[1] = convert_ch;
#endif
		pIsup->ucIsupParamTotal_O = 0;

		for (int i = 0; i < p->ucACMIsupParamTotal_O; i++)
        {
            pParam1 = &p->IsupACMParam_O[i];

			pParam = &pIsup->IsupParam_O[pIsup->ucIsupParamTotal_O];
            memcpy(pParam->ucContent, pParam1->ucContent, pParam1->ucLength);
            pParam->ucLength = pParam1->ucLength;
            pParam->ucType = pParam1->ucType;

			pIsup->ucIsupParamTotal_O++;
        }
		/*+++end+++ add by fangbo for DS-56310, 2017-08-30 */

        if (!ISUP_Pack(pIsup))
        {
            wErrorCode = C_ERROR_OP_UNOPENED;
            wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
            return FALSE;
        }
    }

    return TRUE;
}

BOOL ISUP_Send_ANM(PISUPCIC_INFO p)
{
    ISUP_INFO Isup;
    PISUP_INFO pIsup = &Isup;
    WORD  *pwData;
	
	PUCHAR	 p_convert_ch;
	UCHAR convert_ch;
	

    PISUP_PARAM pParam, pParam1;  // added by lgr for 070516-bug-上海欣国-客户希望SsmSetIsupParameter能对ANM消息配置参数 2007.6.7
    pIsup->wCic = p->wCic;
    pIsup->wLocPcm = p->ucLocalPcmNo;
    pIsup->ucMessageType = C_ISUP_ANM;
    pIsup->ucOption = 1;
    pIsup->ucIsupParamTotal_F = 0;
    pIsup->ucIsupParamTotal_V = 0;
    pIsup->ucIsupParamTotal_O = 0;

    //+++begin+++ added by xxb, for ANM消息增加后向指示可选消息单元,2005.05.27
    pParam = &pIsup->IsupParam_O[0];
    pwData = (WORD *)pParam->ucContent;

    pParam->ucType = C_ISUP_PARAM_BCI;
    pParam->ucLength = 2;
    *pwData = p->wBackwardCallInd;
#ifdef CONVERTHIGHLOW
	p_convert_ch = (PUCHAR) pwData;
	convert_ch = p_convert_ch[0];
	p_convert_ch[0] = p_convert_ch[1];
	p_convert_ch[1] = convert_ch;
#endif
    pIsup->ucIsupParamTotal_O = 1;
    //+++end+++ added by xxb, for ANM消息增加后向指示可选消息单元,2005.05.27

    //begin added by lgr //added by lgr for 070516-bug-上海欣国-客户希望SsmSetIsupParameter能对ANM消息配置参数 2007.6.7

    for (int i = 0; i < p->ucANMIsupParamTotal_O; i++)
    {
        pParam1 = &p->IsupANMParam_O[i];

        if (pParam1->ucType != C_ISUP_PARAM_BCI)
        {
            pParam = &pIsup->IsupParam_O[pIsup->ucIsupParamTotal_O++];
            memcpy(pParam->ucContent, pParam1->ucContent, pParam1->ucLength);
            pParam->ucLength = pParam1->ucLength;
            pParam->ucType = pParam1->ucType;
        }
    }

    //end added by lgr //added by lgr for 070516-bug-上海欣国-客户希望SsmSetIsupParameter能对ANM消息配置参数 2007.6.7

    if (!ISUP_Pack(pIsup))
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
        return FALSE;
    }

    return TRUE;

}

BOOL ISUP_Send_REL(PISUPCIC_INFO p, UCHAR ucCause)
{
    PISUP_PARAM pParam;
    ISUP_INFO Isup;
    PISUP_INFO pIsup = &Isup;
    WORD  *pwData ;
    PUCHAR pU;
	
	PUCHAR	 p_convert_ch;
	UCHAR convert_ch;
	
	

    pIsup->wCic = p->wCic;
    pIsup->wLocPcm = p->ucLocalPcmNo;
    pIsup->ucMessageType = C_ISUP_REL;
    pIsup->ucOption = 1;
    pIsup->ucIsupParamTotal_F = 0;
    pIsup->ucIsupParamTotal_V = 0;
    pIsup->ucIsupParamTotal_O = 0;

    pParam = &pIsup->IsupParam_V[0];
    pU = pParam->ucContent;
    pwData = (WORD *)pParam->ucContent;

    if (p->wCauseParam & 0x0080)
    {
        *pU++ = (UCHAR)(p->wCauseParam & 0x00ff);
        *pU = ucCause | 0x80;
        pParam->ucLength = 2;
    }
    else
    {
        *pwData = p->wCauseParam | 0x8000;
#ifdef CONVERTHIGHLOW
		p_convert_ch = (PUCHAR) pwData;
		convert_ch = p_convert_ch[0];
		p_convert_ch[0] = p_convert_ch[1];
		p_convert_ch[1] = convert_ch;
#endif
        pU += 2;
        *pU = ucCause | 0x80;
        pParam->ucLength = 3;
    }

    pIsup->ucIsupParamTotal_V = 1;

    //+++start+++ added by cxq for 带号码改发信息的REL, 2006.07.03

    if (p->bRiREL)
    {
        pParam = &pIsup->IsupParam_O[pIsup->ucIsupParamTotal_O];
        pParam->ucType = C_ISUP_PARAM_RI;
        pwData = (WORD *)pParam->ucContent;
        *pwData = p->wRIMsg;//改发信息
#ifdef CONVERTHIGHLOW
		p_convert_ch = (PUCHAR) pwData;
		convert_ch = p_convert_ch[0];
		p_convert_ch[0] = p_convert_ch[1];
		p_convert_ch[1] = convert_ch;
#endif

        pParam->ucLength = 2;
        pIsup->ucIsupParamTotal_O++;

        pParam = &pIsup->IsupParam_O[pIsup->ucIsupParamTotal_O];
        pParam->ucType = C_ISUP_PARAM_RN;
        pwData = (WORD *)pParam->ucContent;
        *pwData = p->wRIPhoNumPara;//改发号码
#ifdef CONVERTHIGHLOW
		p_convert_ch = (PUCHAR) pwData;
		convert_ch = p_convert_ch[0];
		p_convert_ch[0] = p_convert_ch[1];
		p_convert_ch[1] = convert_ch;
#endif

        if (p->wPhoNumLen % 2)
            pParam->ucContent[0] |= 0x80;
        else
            pParam->ucContent[0] &= 0x7f;

        pU = &pParam->ucContent[2];

        memcpy(pU, p->ucRIPhoNum, (p->wPhoNumLen + 1) / 2);

        pParam->ucLength = 2 + (p->wPhoNumLen + 1) / 2;

        pIsup->ucIsupParamTotal_O++;

        p->bRiREL = FALSE;
    }

    //+++ end +++ added by cxq for 带号码改发信息的REL, 2006.07.03

    if (!ISUP_Pack(pIsup))
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
        return FALSE;
    }

    //added by xxb, for get ISUP/ISDN release reason,2005.03.30
    //p->pCh->CallOp.wReleaseReason = ucCause;//masked by xxb, for new no voice res circuit,2005.07.28
    p->CallOp.wReleaseReason = ucCause;//added by xxb, for new no voice res circuit,2005.07.28

    return TRUE;
}

BOOL ISUP_Send_RLC(PISUPCIC_INFO p)
{
    ISUP_INFO Isup;
    PISUP_INFO pIsup = &Isup;


    pIsup->wCic = p->wCic;
    pIsup->wLocPcm = p->ucLocalPcmNo;
    pIsup->ucMessageType = C_ISUP_RLC;
    pIsup->ucOption = 1;
    pIsup->ucIsupParamTotal_F = 0;
    pIsup->ucIsupParamTotal_V = 0;
    pIsup->ucIsupParamTotal_O = 0;

    if (!ISUP_Pack(pIsup))
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
        return FALSE;
    }

    return TRUE;

}

//+++START+++ added by yushu for 061027-NEW-上海欣国-增加ISUP信令中的消息类型C_ISUP_PARAM_UTUINF（用户到用户信息）, 2006-11-7
BOOL ISUP_Send_USR(PISUPCIC_INFO p, PUCHAR pucData, UCHAR ucLen)
{
    PISUP_PARAM pParam;
    ISUP_INFO Isup;
    PISUP_INFO pIsup = &Isup;

    pIsup->wCic = p->wCic;
    pIsup->wLocPcm = p->ucLocalPcmNo;
    pIsup->ucMessageType = C_ISUP_USR;
    pIsup->ucOption = 0;
    pIsup->ucIsupParamTotal_F = 0;
    pIsup->ucIsupParamTotal_V = 0;
    pIsup->ucIsupParamTotal_O = 0;

    pParam = &pIsup->IsupParam_V[0];
    memcpy(pParam->ucContent, pucData, ucLen);
    pParam->ucLength = ucLen;
    pIsup->ucIsupParamTotal_V = 1;

    if (!ISUP_Pack(pIsup))
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
        return FALSE;
    }

    return TRUE;

}

BOOL ISUP_Send_CPG(PISUPCIC_INFO p, UCHAR ucEventInfo)
{
	PISUP_PARAM pParam;
	ISUP_INFO Isup;
	PISUP_INFO pIsup = &Isup;

	pIsup->wCic = p->wCic;
	pIsup->wLocPcm = p->ucLocalPcmNo;
	pIsup->ucMessageType = C_ISUP_CPG;
	pIsup->ucOption = 0;
	pIsup->ucIsupParamTotal_F = 0;
	pIsup->ucIsupParamTotal_V = 0;
	pIsup->ucIsupParamTotal_O = 0;

	pParam = &pIsup->IsupParam_F[0];
	memcpy(pParam->ucContent, &ucEventInfo, 1);
	pParam->ucLength = 1;
	pIsup->ucIsupParamTotal_F = 1;

	if (!ISUP_Pack(pIsup))
	{
		wErrorCode = C_ERROR_OP_UNOPENED;
		wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
		return FALSE;
	}

	return TRUE;

}


#if !defined(TcNo7_EXPORTS)
BOOL WINAPI SsmIsupSendUsr(int ch, PUCHAR pucData, UCHAR ucLen)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmIsupSendUsr(%d, 0x%x ,%d): ", ch,pucData,ucLen);

#endif

    if (!ValidateAppCh(ch) || IsupCfg.wMaxCic <= 0 || pucData == NULL || ucLen < 2 || ucLen > 130)
    {
//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
/*
#ifdef SHP_A3_TRACE
        wsprintf(szDbgApi, "<API> SsmIsupSendUsr(%d, ...): Parameter error", ch);
#endif
*/
//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Parameter error");
		//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowError(ch);
		#endif
		//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }

    if (SsmGetChType(ch) != 11) //ISUP
    {
//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
/*
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmIsupSendUsr(%d, ...): Not an ISUP channel", ch);

#endif
*/
//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

        wErrorCode = C_ERROR_UNSUPPORTED_OP;

        wsprintf(szSsmErrMsg, "Not an ISUP channel");
		//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowError(ch);
		#endif
		//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }

    PISUPCIC_INFO pCic = IsupCfg.pCicInfo + Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh].wCicIndex;
//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
/*
#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmIsupSendUsr(%d, ...): OK", ch);

#endif
    return ISUP_Send_USR(pCic, pucData, ucLen);
*/
//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	int nResult=ISUP_Send_USR(pCic, pucData, ucLen);
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg)
	{
		if (nResult == 0) DVApiShowError(ch);
		else              DVApiShowOK(ch);
	}
#endif
	return nResult;
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

}

#endif
//+++ END +++ added by yushu for 061027-NEW-上海欣国-增加ISUP信令中的消息类型C_ISUP_PARAM_UTUINF（用户到用户信息）, 2006-11-7


BOOL ISUP_Send_RSC(PISUPCIC_INFO p)
{
    ISUP_INFO Isup;
    PISUP_INFO pIsup = &Isup;

    pIsup->wCic = p->wCic;
    pIsup->wLocPcm = p->ucLocalPcmNo;
    pIsup->ucMessageType = C_ISUP_RSC;
    pIsup->ucOption = 0;
    pIsup->ucIsupParamTotal_F = 0;
    pIsup->ucIsupParamTotal_V = 0;
    pIsup->ucIsupParamTotal_O = 0;

    if (!ISUP_Pack(pIsup))
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
        return FALSE;
    }

    return TRUE;
}

BOOL ISUP_Send_BLO(PISUPCIC_INFO p)
{
    ISUP_INFO Isup;
    PISUP_INFO pIsup = &Isup;


    pIsup->wCic = p->wCic;
    pIsup->wLocPcm = p->ucLocalPcmNo;
    pIsup->ucMessageType = C_ISUP_BLO;
    pIsup->ucOption = 0;
    pIsup->ucIsupParamTotal_F = 0;
    pIsup->ucIsupParamTotal_V = 0;
    pIsup->ucIsupParamTotal_O = 0;

    if (!ISUP_Pack(pIsup))
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
        return FALSE;
    }

    return TRUE;
}

BOOL ISUP_Send_BLA(PISUPCIC_INFO p)
{
    ISUP_INFO Isup;
    PISUP_INFO pIsup = &Isup;

    pIsup->wCic = p->wCic;
    pIsup->wLocPcm = p->ucLocalPcmNo;
    pIsup->ucMessageType = C_ISUP_BLA;
    pIsup->ucOption = 0;
    pIsup->ucIsupParamTotal_F = 0;
    pIsup->ucIsupParamTotal_V = 0;
    pIsup->ucIsupParamTotal_O = 0;

    if (!ISUP_Pack(pIsup))
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
        return FALSE;
    }

    return TRUE;
}

BOOL ISUP_Send_UBL(PISUPCIC_INFO p)
{
    ISUP_INFO Isup;
    PISUP_INFO pIsup = &Isup;

    pIsup->wCic = p->wCic;
    pIsup->wLocPcm = p->ucLocalPcmNo;
    pIsup->ucMessageType = C_ISUP_UBL;
    pIsup->ucOption = 0;
    pIsup->ucIsupParamTotal_F = 0;
    pIsup->ucIsupParamTotal_V = 0;
    pIsup->ucIsupParamTotal_O = 0;

    if (!ISUP_Pack(pIsup))
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
        return FALSE;
    }

    return TRUE;

}

BOOL ISUP_Send_UBA(PISUPCIC_INFO p)
{
    ISUP_INFO Isup;
    PISUP_INFO pIsup = &Isup;

    pIsup->wCic = p->wCic;
    pIsup->wLocPcm = p->ucLocalPcmNo;
    pIsup->ucMessageType = C_ISUP_UBA;
    pIsup->ucOption = 0;
    pIsup->ucIsupParamTotal_F = 0;
    pIsup->ucIsupParamTotal_V = 0;
    pIsup->ucIsupParamTotal_O = 0;

    if (!ISUP_Pack(pIsup))
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
        return FALSE;
    }

    return TRUE;
}

BOOL ISUP_Send_SAM(PISUPCIC_INFO p, PUCHAR pucPhoNum, WORD wLen)
{
    PISUP_PARAM pParam;
    ISUP_INFO Isup;
    PISUP_INFO pIsup = &Isup;
    PUCHAR pU;
    int i, u, r;
// PCH_INFO pCh = p->pCh;//masked by xxb, for new no voice res circuit,2005.07.28

    pIsup->wCic = p->wCic;
    pIsup->wLocPcm = p->ucLocalPcmNo;
    pIsup->ucMessageType = C_ISUP_SAM;
    pIsup->ucOption = 1;
    pIsup->ucIsupParamTotal_F = 0;
    pIsup->ucIsupParamTotal_V = 0;
    pIsup->ucIsupParamTotal_O = 0;

    pParam = &pIsup->IsupParam_V[0];
    pU = pParam->ucContent;
    *pU++ = (UCHAR)((wLen % 2) << 7);

    for (i = 0; i < wLen; i++)
    {
        r = i % 2;

        if ((u = CharToIsupPhoNum(pucPhoNum[i])) == 0xff)
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            // wsprintf(szSsmErrMsg,"PhoneNumber must be 0..9! ch=%d", pCh->nAppCh);//masked by xxb, for new no voice res circuit,2005.07.28
            wsprintf(szSsmErrMsg, "Phone Number must be 0..9! pcm=%u ts=%u", p->ucLocalPcmNo, p->ucTs); //added by xxb, for new no voice res circuit,2005.07.28
            return FALSE;
        }

        *pU = (r == 0) ? u : (u << 4) | (*pU);

        if (r == 1) pU++;
    }

    pParam->ucLength = 1 + (wLen + 1) / 2;

    pIsup->ucIsupParamTotal_V = 1;

    if (!ISUP_Pack(pIsup))
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
        return FALSE;
    }

    return TRUE;
}

BOOL ISUP_Send_CON(PISUPCIC_INFO p)
{
    PISUP_PARAM pParam;
    ISUP_INFO Isup;
    PISUP_INFO pIsup = &Isup;
    WORD  *pwData ;
	PUCHAR	 p_convert_ch;
	UCHAR convert_ch;


    pIsup->wCic = p->wCic;
    pIsup->wLocPcm = p->ucLocalPcmNo;
    pIsup->ucMessageType = C_ISUP_CON;
    pIsup->ucOption = 1;
    pIsup->ucIsupParamTotal_F = 0;
    pIsup->ucIsupParamTotal_V = 0;
    pIsup->ucIsupParamTotal_O = 0;

    pParam = &pIsup->IsupParam_F[0];
    pwData = (WORD *)pParam->ucContent;

    *pwData = p->wBackwardCallInd;
#ifdef CONVERTHIGHLOW
	p_convert_ch = (PUCHAR) pwData;
	convert_ch = p_convert_ch[0];
	p_convert_ch[0] = p_convert_ch[1];
	p_convert_ch[1] = convert_ch;
#endif
    pParam->ucLength = 2;


    pIsup->ucIsupParamTotal_F = 1;

    if (!ISUP_Pack(pIsup))
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
        return FALSE;
    }

    return TRUE;

}

//STATUS部分在pucData里表示
BOOL ISUP_Send_GRA(PISUP_PCM p, PUCHAR pucData, WORD wLen, WORD wCic, UCHAR ucRange)
{
    PISUP_PARAM pParam;
    ISUP_INFO Isup;
    PISUP_INFO pIsup = &Isup;
    PUCHAR pU;
    pIsup->wCic = wCic;
    pIsup->wLocPcm = p->ucLocalPcmNo;
    pIsup->ucMessageType = C_ISUP_GRA;
    pIsup->ucOption = 0;
    pIsup->ucIsupParamTotal_F = 0;
    pIsup->ucIsupParamTotal_V = 0;
    pIsup->ucIsupParamTotal_O = 0;

    pParam = &pIsup->IsupParam_V[0];
    pU = pParam->ucContent;
    *pU++ = ucRange;
    memcpy(pU, pucData, wLen);
    pParam->ucLength = (UCHAR)wLen + 1;
    pIsup->ucIsupParamTotal_V = 1;

    if (!ISUP_Pack(pIsup))
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
        return FALSE;
    }

    return TRUE;

}


BOOL ISUP_Send_GRS(PISUP_PCM p, WORD wCic, UCHAR ucRange)
{
    PISUP_PARAM pParam;
    ISUP_INFO Isup;
    PISUP_INFO pIsup = &Isup;
    pIsup->wCic = wCic;
    pIsup->wLocPcm = p->ucLocalPcmNo;
    pIsup->ucMessageType = C_ISUP_GRS;
    pIsup->ucOption = 0;
    pIsup->ucIsupParamTotal_F = 0;
    pIsup->ucIsupParamTotal_V = 0;
    pIsup->ucIsupParamTotal_O = 0;

    pParam = &pIsup->IsupParam_V[0];
    pParam->ucContent[0] = ucRange;
    pParam->ucLength = 1;
    pIsup->ucIsupParamTotal_V = 1;

    if (!ISUP_Pack(pIsup))
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
        return FALSE;
    }

    return TRUE;

}

BOOL ISUP_Send_CGB(PISUP_PCM p, WORD wCic, PUCHAR pucData, UCHAR ucLen, UCHAR ucBType, UCHAR ucRange)
{
    PISUP_PARAM pParam;
    ISUP_INFO Isup;
    PISUP_INFO pIsup = &Isup;
    PUCHAR pU;

    pIsup->wCic = wCic;
    pIsup->wLocPcm = p->ucLocalPcmNo;
    pIsup->ucMessageType = C_ISUP_CGB;
    pIsup->ucOption = 0;
    pIsup->ucIsupParamTotal_F = 0;
    pIsup->ucIsupParamTotal_V = 0;
    pIsup->ucIsupParamTotal_O = 0;

    pParam = &pIsup->IsupParam_F[0];
    pParam->ucContent[0] = ucBType;
    pParam->ucLength = 1;
    pIsup->ucIsupParamTotal_F = 1;

    pParam = &pIsup->IsupParam_V[0];
    pU = pParam->ucContent;
    *pU++ = ucRange;
    memcpy(pU, pucData, ucLen);
    pParam->ucLength = ucLen + 1;
    pIsup->ucIsupParamTotal_V = 1;

    if (!ISUP_Pack(pIsup))
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
        return FALSE;
    }

    return TRUE;
}

BOOL ISUP_Send_CGBA(PISUP_PCM p, WORD wCic, PUCHAR pucData, UCHAR ucLen, UCHAR ucBType, UCHAR ucRange)
{
    PISUP_PARAM pParam;
    ISUP_INFO Isup;
    PISUP_INFO pIsup = &Isup;
    PUCHAR pU;

    pIsup->wCic = wCic;
    pIsup->wLocPcm = p->ucLocalPcmNo;
    pIsup->ucMessageType = C_ISUP_CGBA;
    pIsup->ucOption = 0;
    pIsup->ucIsupParamTotal_F = 0;
    pIsup->ucIsupParamTotal_V = 0;
    pIsup->ucIsupParamTotal_O = 0;

    pParam = &pIsup->IsupParam_F[0];
    pParam->ucContent[0] = ucBType;
    pParam->ucLength = 1;
    pIsup->ucIsupParamTotal_F = 1;

    pParam = &pIsup->IsupParam_V[0];
    pU = pParam->ucContent;
    *pU++ = ucRange;
    memcpy(pU, pucData, ucLen);
    pParam->ucLength = ucLen + 1;
    pIsup->ucIsupParamTotal_V = 1;

    if (!ISUP_Pack(pIsup))
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
        return FALSE;
    }

    return TRUE;

}

BOOL ISUP_Send_CGUB(PISUP_PCM p, WORD wCic, PUCHAR pucData, UCHAR ucLen, UCHAR ucBType, UCHAR ucRange)
{
    PISUP_PARAM pParam;
    ISUP_INFO Isup;
    PISUP_INFO pIsup = &Isup;
    PUCHAR pU;

    pIsup->wCic = wCic;
    pIsup->wLocPcm = p->ucLocalPcmNo;
    pIsup->ucMessageType = C_ISUP_CGU;
    pIsup->ucOption = 0;
    pIsup->ucIsupParamTotal_F = 0;
    pIsup->ucIsupParamTotal_V = 0;
    pIsup->ucIsupParamTotal_O = 0;

    pParam = &pIsup->IsupParam_F[0];
    pParam->ucContent[0] = ucBType;
    pParam->ucLength = 1;
    pIsup->ucIsupParamTotal_F = 1;

    pParam = &pIsup->IsupParam_V[0];
    pU = pParam->ucContent;
    *pU++ = ucRange;
    memcpy(pU, pucData, ucLen);
    pParam->ucLength = ucLen + 1;
    pIsup->ucIsupParamTotal_V = 1;

    if (!ISUP_Pack(pIsup))
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
        return FALSE;
    }

    return TRUE;

}

BOOL ISUP_Send_CGUA(PISUP_PCM p, WORD wCic, PUCHAR pucData, UCHAR ucLen, UCHAR ucBType, UCHAR ucRange)
{
    PISUP_PARAM pParam;
    ISUP_INFO Isup;
    PISUP_INFO pIsup = &Isup;
    PUCHAR pU;

    pIsup->wCic = wCic;
    pIsup->wLocPcm = p->ucLocalPcmNo;
    pIsup->ucMessageType = C_ISUP_CGUA;
    pIsup->ucOption = 0;
    pIsup->ucIsupParamTotal_F = 0;
    pIsup->ucIsupParamTotal_V = 0;
    pIsup->ucIsupParamTotal_O = 0;

    pParam = &pIsup->IsupParam_F[0];
    pParam->ucContent[0] = ucBType;
    pParam->ucLength = 1;
    pIsup->ucIsupParamTotal_F = 1;

    pParam = &pIsup->IsupParam_V[0];
    pU = pParam->ucContent;
    *pU++ = ucRange;
    memcpy(pU, pucData, ucLen);
    pParam->ucLength = ucLen + 1;
    pIsup->ucIsupParamTotal_V = 1;

    if (!ISUP_Pack(pIsup))
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
        return FALSE;
    }

    return TRUE;
}


BOOL ISUP_Send_INF(PISUPCIC_INFO p, WORD wData)
{
    PISUP_PARAM pParam, pParam1;
    ISUP_INFO Isup;
    PISUP_INFO pIsup = &Isup;
    PUCHAR pU;
// PCH_INFO pCh = p->pCh; //masked by xxb, for new no voice res circuit,2005.07.28

    pIsup->wCic = p->wCic;
    pIsup->wLocPcm = p->ucLocalPcmNo;
    pIsup->ucMessageType = C_ISUP_INF;
    pIsup->ucOption = 1;
    pIsup->ucIsupParamTotal_F = 1;
    pIsup->ucIsupParamTotal_V = 0;
    pIsup->ucIsupParamTotal_O = 0;

    pParam1 = &pIsup->IsupParam_F[0];
    pParam1->ucContent[0] = 0x84;
    pParam1->ucContent[1] = 0;
    pParam1->ucLength = 2;

    if (wData & 0x0008)//主叫用户类别
    {
        pParam = &pIsup->IsupParam_O[pIsup->ucIsupParamTotal_O];
        pIsup->ucIsupParamTotal_O ++;
        pParam->ucType = C_ISUP_PARAM_CPC;

        pParam->ucContent[0] = p->ucCAT;          //主叫用户表示语
        pParam->ucLength = 1;
        pParam1->ucContent[0] |= 0x20;

    }

    //if ((wData & 0x0001) && (pCh->CallOp.nTxCallerIdLen))//主叫号码//masked by xxb, for new no voice res circuit,2005.07.28
    if ((wData & 0x0001) && (p->CallOp.nTxCallerIdLen))//主叫号码 //added by xxb, for new no voice res circuit,2005.07.28
    {
        pParam = &pIsup->IsupParam_O[pIsup->ucIsupParamTotal_O];
        pIsup->ucIsupParamTotal_O ++;
        pParam1->ucContent[0] |= 0x03 ;
        pParam->ucType = C_ISUP_PARAM_CGPN;

        // if(pCh->CallOp.nTxCallerIdLen % 2) //masked by xxb, for new no voice res circuit,2005.07.28

        if (p->CallOp.nTxCallerIdLen % 2) //added by xxb, for new no voice res circuit,2005.07.28
            pParam->ucContent[0] = 0x81;//用户号码
        else
            pParam->ucContent[0] = 0x01;

        pParam->ucContent[1] = 0x10;//ISDN号码计划，主叫全，显示允许，用户提供且不限制

        pU = &pParam->ucContent[2];

        // memcpy(pU, pCh->CallOp.szTxCallerIdBuf, (pCh->CallOp.nTxCallerIdLen+1)/2);//masked by xxb, for new no voice res circuit,2005.07.28
        memcpy(pU, p->CallOp.szTxCallerIdBuf, (p->CallOp.nTxCallerIdLen + 1) / 2);//added by xxb, for new no voice res circuit,2005.07.28

        // pParam->ucLength = 2 + (pCh->CallOp.nTxCallerIdLen + 1) / 2;//masked by xxb, for new no voice res circuit,2005.07.28
        pParam->ucLength = 2 + (p->CallOp.nTxCallerIdLen + 1) / 2;//added by xxb, for new no voice res circuit,2005.07.28

    }

    if (!ISUP_Pack(pIsup))
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
        return FALSE;
    }

    return TRUE;
}

BOOL ISUP_Send_INR(PISUPCIC_INFO p)
{
    PISUP_PARAM pParam;
    ISUP_INFO Isup;
    PISUP_INFO pIsup = &Isup;

    pIsup->wCic = p->wCic;
    pIsup->wLocPcm = p->ucLocalPcmNo;
    pIsup->ucMessageType = C_ISUP_INR;
    pIsup->ucOption = 1;
    pIsup->ucIsupParamTotal_F = 1;
    pIsup->ucIsupParamTotal_V = 0;
    pIsup->ucIsupParamTotal_O = 0;

    pParam = &pIsup->IsupParam_F[0];
    pParam->ucContent[0] = 0x0b;
    pParam->ucContent[1] = 0;
    pParam->ucLength = 2;

    if (!ISUP_Pack(pIsup))
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
        return FALSE;
    }

    return TRUE;
}

BOOL ISUP_Pack(PISUP_INFO p)
{
    int i, nLength, n, m;
    ISUP_MSU Isup_Msu;
    PISUP_MSU pMsu = (PISUP_MSU) & Isup_Msu;
    PUCHAR pU = pMsu->pData;
    PUCHAR pU1;
    PISUP_PARAM pParam;

    if ((p->ucIsupParamTotal_F > 5) ||
            (p->ucIsupParamTotal_V > 3) ||
            (p->ucIsupParamTotal_O > 30))
        return FALSE;

    pMsu->wCic = p->wCic;

    // modify by xxb, for Ss7子业务字段可配置,2005.02.28
    pMsu->ucSIO = /*SIO_ISUP*/(ucSubService << 4) | (SIO_ISUP & 0x0f);

    pMsu->ucMessageType = p->ucMessageType;

    nLength = 0;

    for (i = 0; i < p->ucIsupParamTotal_F; i++)//取F部分内容
    {
        pParam = &p->IsupParam_F[i];

        memcpy(pU, pParam->ucContent, pParam->ucLength);
        pU += pParam->ucLength;
        nLength += pParam->ucLength;
    }

    //下面对V部分进行处理
    if (p->ucOption)
        n = 1;
    else
        n = 0;

    m = n + p->ucIsupParamTotal_V;

    n = n + p->ucIsupParamTotal_V;

    for (i = 0; i < p->ucIsupParamTotal_V; i++)//取V部分内容
    {
        pParam = &p->IsupParam_V[i];
        *pU = n ;
        pU1 = pU + n;
        *pU1 = pParam->ucLength;
        pU1 ++;
        memcpy(pU1, pParam->ucContent, pParam->ucLength);

        n += pParam->ucLength;
        pU ++;
        m += 1 + pParam->ucLength;
    }

    nLength += m;

    if (p->ucOption)
    {
        if (p->ucIsupParamTotal_O)
            *pU = n;
        else
            *pU = 0;

        pU += n;

        for (i = 0; i < p->ucIsupParamTotal_O; i++)//取O部分内容
        {
            pParam = &p->IsupParam_O[i];

            *pU++ = pParam->ucType;
            *pU++ = pParam->ucLength;

            memcpy(pU, pParam->ucContent, pParam->ucLength);
            pU += pParam->ucLength;
            nLength += pParam->ucLength + 2;
        }

        if (p->ucIsupParamTotal_O)
        {
            *pU = 0x00;
            nLength ++;
        }
    }

    if (nLength > 263)
        return FALSE;

    nLength += 11;//SIO:1+SPC:6+SLC:1+CIC:2+TYPE:1=11

    if (PcmInfo[p->wLocPcm].wCicPcm == 0xffff)
    {
#ifdef SHP_A3_TRACE
#ifdef _DEBUG
        wsprintf(szDVStr,
                 "<ISUP@IsupSendMsu> ERROR: CicPcm for LocalPcm[%d] undefined",
                 p->wLocPcm);
        OutputDebugString(szDVStr);
#endif
#endif
        return FALSE;
    }

    IsupSetMsuRouteLabel(p->wLocPcm, (PVOID)pMsu);

    return Ss7SendMsu(nLength, (PVOID)pMsu, PcmInfo[p->wLocPcm].nDpcIndex);
    //return IsupSendMsu(nLength,(PVOID)pMsu);
}

BOOL ISUP_Send_CQR(PISUP_PCM p,PUCHAR pMsuData, WORD wLen)	//Modify by pgy,SC-2781 CQM->CQR, CQR是群电路询问响应消息！
{
    PISUP_MSU pMsu = (PISUP_MSU)pMsuData;
    UCHAR ucRange = pMsu->pData[2];
    WORD wCic = pMsu->wCic & 0x001f;
    int i;
    PISUP_PARAM pParam;
    ISUP_INFO Isup;
    PISUP_INFO pIsup = &Isup;
    PISUPCIC_INFO pCic;
    PUCHAR pU;

	int nTmp=0;
	if(wCic+ucRange > 31)	//Modify by pgy for range=1e
	{
		nTmp=31-wCic;
		if (nTmp>=0)
		{
			ucRange=nTmp;
		}
		else
		{
			return 0;	//invalid cic!
		}
	}
	
    pIsup->ucOption = 0;

    pIsup->wCic = pMsu->wCic;

    pIsup->wLocPcm = p->ucLocalPcmNo;

	pIsup->ucMessageType = C_ISUP_CQR;	//Modify by pgy,SC-2781 CQM->CQR, CQR是群电路询问响应消息！

    pIsup->ucIsupParamTotal_F = 0;

    pIsup->ucIsupParamTotal_V = 2;

    pIsup->ucIsupParamTotal_O = 0;

    pParam = &pIsup->IsupParam_V[0];

    pParam->ucLength = pMsu->pData[1];		//从CQM消息中取得range参数，SC-4126，range 参数设置错误  	SC-6349 !! range&status,status不用,长度为1!!!

    pParam->ucContent[0] = pMsu->pData[2];	//从CQM消息中取得range参数，SC-4126，range 参数设置错误  	SC-6349 !! range&status,status不用,长度为1!!!

    pParam = &pIsup->IsupParam_V[1];

    pParam->ucLength = ucRange + 1;

    pU = pParam->ucContent;

	/*
    j = wCic;

    if ((j > 0) && (j < 16)) j = j - 1;
    else j = j - 2;
	*/

    for (i = wCic; i < wCic + ucRange + 1; i++)
    {
        if ((i == 0) || (i == PcmInfo[p->ucLocalPcmNo].nSs7SignalingTS))	//跳过信令时隙
        {
            *pU = 0x03;
            pU ++;
			continue;
        }

        //pCic = p->pCicInfo + j;
		if (IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][i] != INVALID_ISUPCIC_INDEX)	//判断电路是否有效
		{
			pCic = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[p->ucLocalPcmNo][i];
		}
		else 
		{
			*pU = 0x03;
            pU ++;
			continue;
		}

        *pU = 0;
        // if(pCic->pCh->CallOp.wCallStep  != S_CALL_UNAVAILABLE) //masked by xxb, for new no voice res circuit,2005.07.28

        if (pCic->CallOp.wCallStep  != S_CALL_UNAVAILABLE)//added by xxb, for new no voice res circuit,2005.07.28
        {
            if (pCic->wBLSStep != S_ISUP_IDLE) *pU = 0x01;

            if ((pCic->wBLRStep != S_ISUP_IDLE)) *pU |= 0x02;

            //+++begin+++ masked by xxb, for new no voice res circuit,2005.07.28
            // if ((pCic->ucCallDirection == ISUP_CALL_NO)            ||
            //  (pCic->pCh->CallOp.wCallStep == S_CALL_PICKUPED)   ||
            //  (pCic->pCh->CallOp.wCallStep == S_CALL_LOCKED))
            //+++end+++ masked by xxb, for new no voice res circuit,2005.07.28
            //+++begin+++ added by xxb, for new no voice res circuit,2005.07.28
            if ((pCic->ucCallDirection == ISUP_CALL_NO)       ||
                    (pCic->CallOp.wCallStep == S_CALL_PICKUPED)   ||
                    (pCic->CallOp.wCallStep == S_CALL_LOCKED))
                //+++end+++ added by xxb, for new no voice res circuit,2005.07.28
            {
                *pU |= 0x0c;
            }
            else if (pCic->ucCallDirection == ISUP_CALL_IN)
            {
                *pU |= 0x04;
            }
            else
            {
                *pU |= 0x08;
            }

            if (pCic->wHLBStep != S_ISUP_IDLE) *pU = 0x1c;

            if ((pCic->wHRBStep != S_ISUP_IDLE)) *pU |= 0x2c;
        }
        else
            *pU = 0;

        //j ++;

        pU ++;
    }

    if (!ISUP_Pack(pIsup))
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
        return FALSE;
    }

    return TRUE;
}


// by liuby 04.8.2 for 原被叫地址 04.8.2
int ISUP_SetTxOriginalCalleeID(PISUPCIC_INFO p, BYTE* pszTxCallerId)
{
    PCALL_OP pCall = &p->CallOp; // by xxb, for new no voice res circuit,2005.07.28
    int  n1stCalleeNumlen;

    if ((n1stCalleeNumlen = strlen((char *)pszTxCallerId)) > 50)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Error: length of caller-ID out of range! pcm=%u ts=%u", p->ucLocalPcmNo, p->ucTs);
        return -1;
    }

    for (WORD k = 0; k < n1stCalleeNumlen; k++)
    {
        UCHAR u = CharToIsupPhoNum(pszTxCallerId[k]);

        if (u == 0xff)
        {
            wErrorCode = C_ERROR_INVALID_PARAMETER;
            wsprintf(szSsmErrMsg, "Error: phone number of callee-ID must be 0..9! pcm=%u ts=%u", p->ucLocalPcmNo, p->ucTs);
            return -1;
        }

        WORD r = k % 2, m = k / 2;

        pCall->szTxOriginalCalleeIdBuf[m] = (r == 0) ? u : (u << 4) | pCall->szTxOriginalCalleeIdBuf[m];
    }

    pCall->nTxOriginalCalleeIdLen = n1stCalleeNumlen;

    return pCall->nTxOriginalCalleeIdLen;
}

//++End++added by liuby 04.8.2 for 原被叫地址 04.8.2

BOOL WINAPI SsmIsupSendCpg(int ch, UCHAR ucEventInfo)
{
	PISUPCIC_INFO pCic = NULL;
	PCH_INFO pCh = NULL;
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmIsupSendCpg(%d, 0x%x): ", ch, ucEventInfo);

#endif

	if (!ValidateAppCh(ch))
	{
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError(ch);
#endif
		return -1;
	}


	if (IsupCfg.wMaxCic <= 0)
	{
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError(ch);
#endif
		return -1;
	}
		

	pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

	if (pCh->nHwChType != ISUP_CH)
	{
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg) DVApiShowError(ch);
#endif
		return -1;
	}


	pCic = IsupCfg.pCicInfo + pCh->wCicIndex;

	int nResult = ISUP_Send_CPG(pCic, ucEventInfo);
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg)
	{
		if (nResult == 0) DVApiShowError(ch);
		else              DVApiShowOK(ch);
	}
#endif
	return nResult;

}


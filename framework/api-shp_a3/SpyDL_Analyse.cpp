
/******************************************************************************\
 Copyright  2003  Hangzhou Synway Digital Information Technology Co.,Ltd.
       All Rights Reserved.;

 文件名称:

  DL_Analyse.cpp (Spy_DataLinkAnalyse.cpp)


 摘要信息:

  以下的代码描述(Descript)了数据链路处理过程中的一些函数(Function)或过程(Procedure)。
 这些模块(Module)将用以对数据链路上的数据序列进行分析(Analyse)、处理(Process)和记录(Record)。

  包括17个声明部分。


 修订纪录:
  初版发行:    J.K. Shi   Jul-15-2003


\******************************************************************************/
#define _SPYDL_ISDN_CPP

#include "platform/compat.h"
#ifdef OS_MSWIN
#include <windows.h>
#endif
//#include <stdio.h>

#include "SpyDL_ISDNConstDef.h"
#include "SpyDL_CtrlConstDef.h"
#include "SpyDL_ISDN.h"

#include "pcm.h"
#include "shssm.h"

#include "Spy.h"

extern "C"
{
#include "mcmmn/mFIFO.h"
}


//每各方向上的消息接收定时器,=15s
WORD gT1RecMsgRetry[MAX_DL_GROUP] = {MAX_RETRY, MAX_RETRY, MAX_RETRY, MAX_RETRY, MAX_RETRY, MAX_RETRY, MAX_RETRY, MAX_RETRY, MAX_RETRY};

//最大的数据链路数,全局,初始化=0
BYTE gMaxDataLinkerNum = 0;

PUCHAR p[MAX_DL_GROUP][3];
BOOL   bDLInitOK[MAX_DL_GROUP] = {FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE,
                                  FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE
                                 };
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
/*
void SpyPrintErrToFile(BYTE ucMsg_Direct, char *errbuf);
extern BOOL bSpyPrtFile;
*/
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
extern DEBUG_OP DbgLog;
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
/******************************************************************************\
 在此区域内的代码在最新的程序中并没有被执行,保留只是为了方便阅读及理解

//++ mask by JK 2003-08-18, begin

//function begin SAPIIsQ931
BYTE SAPIIsQ931(PUCHAR pucDL_Data)
{
 BYTE ucTmpVar;
 ucTmpVar=*(pucDL_Data+0) & 0xfc;
 if (Q931==ucTmpVar)
  return SUCCEED;
 else
  return UNEXPECT_SAPI;
}
//function end SAPIIsQ931

//function begin Reset_Group_DL
void  Reset_Group_DL(BYTE ucDirect)
{
 BYTE i;
 Spy_Reset_SingleDirect_DL(ucDirect);
 if (ucDirect%2)
  i=ucDirect-1;
 else
  i=ucDirect+1;
 Spy_Reset_SingleDirect_DL(i);
}
//function end Reset_Group_DL

//function begin ISProcessingTEI
BYTE ISProcessingTEI(BYTE ucDL_Direct, PDLPI pdlpi)
{
 BYTE ucTEI,
   ucDirect;

 ucTEI=pdlpi->ucTEI;
 ucDirect=ucDL_Direct;
 if ( (DL_USING==pDataLinker[ucDirect][ucTEI]->ucDL_Used) &&
   (DLPI_USING==pDataLinker[ucDirect][ucTEI]->dlpi.ucDLPI_Used) &&
   (ucTEI==pDataLinker[ucDirect][ucTEI]->dlpi.ucTEI) )
   return FOUNDED_TEI;
 else
  return NO_FOUND_TEI;
}
//function end ISProcessingTEI

//function begin SetDLPIInfo
void SetDLPIInfo(PDLPI pDestdlpi, PDLPI pSrcdlpi)
{
 int nSize;
 nSize=sizeof(DLPI);
 memcpy(pDestdlpi,pSrcdlpi,nSize);
 pDestdlpi->ucDLPI_Used=DLPI_USING;
}
//function end SetDLPIInfo

//function begin SpyIsdnCloseLapdHandler
void SpyIsdnCloseLapdHandler(UCHAR ucId)
{
 for(int i=0; i<MAX_DL_NUM; i++)
 {
  bDLInitOK[i] =FALSE;
 }
}
//function end SpyIsdnCloseLapdHandler


//++ mask by JK 2003-08-08, end
\******************************************************************************/



//function begin Spy_ChkDLDataFmt
BYTE Spy_ChkDLDataFmt(PUCHAR pucDL_Data, WORD wDL_Len)
{
    if (wDL_Len < 3)
        return LESS_LEN;
	//Start Add SC-2314 监控端ISDN,接续端TUP&ISUP，Test 崩溃,检查链路层帧是否过短 2009/2/12
	if (wDL_Len == 3)
	{
		if((*(pucDL_Data+2) & 0x01) == 0x00 
			|| (*(pucDL_Data+2) & 0x03) == 0x01
			)
		{
			return LESS_LEN;
		}
	}
	//End Add SC-2314 监控端ISDN,接续端TUP&ISUP，Test 崩溃 2009/2/12
    if (*(pucDL_Data + 0) & 0x01)
        return INVALID_ADDR_EXT;

    return SUCCEED;
}

//function end Spy_ChkDLDataFmt



//function begin Spy_ResetDLPI
void Spy_ResetDLPI(PDLPI pdlpi)
{
    pdlpi->ucDLPI_Used = INIT_DLPI_NON_USED;
    pdlpi->ucSAPI = INIT_DLPI_SAPI;
    pdlpi->ucTEI = INIT_DLPI_TEI;
    pdlpi->ucUserSide = INIT_DLPI_USERSIDE;
    pdlpi->ucCmd_Resp = INIT_DLPI_CMD_RESP;
}

//function end Spy_ResetDLPI



//function begin Spy_Reset_DL_Status
void Spy_Reset_DL_Status(PDLSTATUS pDLStatus)
{
    pDLStatus->ucStatus = INIT_DL_STATUS;
    pDLStatus->wTimer = INIT_DL_TIMER;
}

//function end Spy_Reset_DL_Status



//function begin Spy_Reset_One_DataLink
void Spy_Reset_One_DataLink(PDATALINK pDataLink)
{
    pDataLink->ucDL_Used = INIT_DL_NON_USED;
    pDataLink->ucSend_No = INIT_DL_SEND_NO;
	pDataLink->ucReceive_No = 0xff;
    pDataLink->ucDL_Frame = INIT_DL_FRAME;
    pDataLink->wL2_Len = INIT_DL_LENGTH;
    pDataLink->ucConfirmed = INIT_DL_CONFIRM;
	pDataLink->ucSendLast_No = 0xff;
    Spy_Reset_DL_Status(&pDataLink->DLStatus);
    Spy_ResetDLPI(&pDataLink->dlpi);
}

//function end ResetDataLink



//function begin Spy_Reset_SingleDirect_DL
void  Spy_Reset_SingleDirect_DL(BYTE ucDirect)
{
    for (unsigned char i = 0; i < MAX_DL_NUM; i++)
        Spy_Reset_One_DataLink(pDataLinker[ucDirect][i]);
}

//function end Spy_Reset_SingleDirect_DL



//function begin SpyIsdnInitDataLinker
void SpyIsdnInitDataLinker(BYTE nDataLinkerNum)
{
    BYTE i = 0, j = 0;

    for (i = 0; i < nDataLinkerNum; i++)
    {
		for (j=0; j<MAX_DL_NUM; j++) {
            pDataLinker[i][j] = (PDATALINK)GlobalAlloc(GPTR, sizeof(DATALINK));
			Spy_Reset_One_DataLink(pDataLinker[i][j]);
		}
	}
    gMaxDataLinkerNum = nDataLinkerNum;
}

//function end SpyIsdnInitDataLinker



//function begin SpyIsdnCloseDataLinker
void SpyIsdnCloseDataLinker(BYTE nDataLinkerNo)
{
    BYTE i = 0, j = 0, n = 0;
    i = nDataLinkerNo;

    if (nDataLinkerNo % 2)
        j = nDataLinkerNo - 1;
    else
        j = nDataLinkerNo + 1;

    for (n = 0; n < MAX_DL_NUM;n++)
    {
        if (pDataLinker[i][n])
            GlobalFree(pDataLinker[i][n]);

        if (pDataLinker[j][n])
            GlobalFree(pDataLinker[j][n]);
    }
}

//function end SpyIsdnCloseDataLinker



//function begin SpyIsdnCloseAllDataLinker
void SpyIsdnCloseAllDataLinker(void)
{
    BYTE i = 0, j = 0;

    for (i = 0; i < gMaxDataLinkerNum; i++)
    {
        for (j = 0; j < MAX_DL_NUM; j++)
        {
            if (pDataLinker[i][j])
            {
                GlobalFree(pDataLinker[i][j]);
                pDataLinker[i][j] = NULL;
            }
        }
    }
}

//function end SpyIsdnCloseAllDataLinker



//function begin Spy_GetCurrentDLPI
void Spy_GetCurrentDLPI(PUCHAR pucDL_Data, PDLPI pdlpi)
{
    pdlpi->ucCmd_Resp = *(pucDL_Data + 0) & 0x02;
    pdlpi->ucSAPI = (*(pucDL_Data + 0) >> 2) & 0x3f;  //high 6 bit
    pdlpi->ucTEI = (*(pucDL_Data + 1) >> 1) & 0x7f;   //high 7 bit
    pdlpi->ucDLPI_Used = DLPI_USING;

    if (pdlpi->ucCmd_Resp)
        pdlpi->ucUserSide = S_NETSIDE;
    else
        pdlpi->ucUserSide = S_USERSIDE;
}

//function end Spy_GetCurrentDLPI



//function begin Spy_SetDataLinkInfo
void Spy_SetDataLinkInfo(BYTE ucDL_Direct, PDATALINK pdl)
{
    int nSize;
    BYTE i;
    nSize = sizeof(DATALINK);
    i = pdl->dlpi.ucTEI;
    memcpy(pDataLinker[ucDL_Direct][i], pdl, nSize);
}

//function end Spy_SetDataLinkInfo

//function begin Spy_GetCurrentCtrl
void Spy_GetCurrentCtrl(BYTE ucDL_Direct, PUCHAR pucDL_Data, PDATALINK pdl)
{
    BYTE ucTmp_Frm, ucTmp_Octet;
    ucTmp_Octet = *(pucDL_Data + 2);
    ucTmp_Frm = ucTmp_Octet & 0x01;

    if (0x00 == ucTmp_Frm)
    {
        pdl->ucDL_Frame = I_FRAME;
        pdl->ucSend_No = (*(pucDL_Data + 2) >> 1) & 0x7f;
		pdl->ucReceiveNo = ( *(pucDL_Data+3) >>1 ) & 0x7f;
        pdl->wL2_Len = 4;
    }
    else
    {
        ucTmp_Frm = ucTmp_Octet & 0x03;

        if (0x01 == ucTmp_Frm)
        {
            pdl->ucDL_Frame = ucTmp_Octet & 0x0d;
			pdl->ucReceiveNo = ( *(pucDL_Data+3) >>1 ) & 0x7f;
            pdl->wL2_Len = 4;
        }
        else
        {
            pdl->ucDL_Frame = ucTmp_Octet & 0xef;
            pdl->ucSend_No = INIT_DL_SEND_NO;
			pdl->ucReceiveNo=INIT_DL_RECEIVE_NO;
			pdl->ucReceive_No = INIT_DL_RECEIVE_NO;
            pdl->wL2_Len = 3;
        }
	}	
}

//function end Spy_GetCurrentCtrl

void Spy_ReceiveIFrame_Ctrl(BYTE ucDL_Direct, PDATALINK pdl)
{
	FIFOMSGITEM   FIFOMsgItem;
	PFIFOMSGITEM  pFIFOMsgItem = &FIFOMsgItem;	
	IFRAME *piframe;
	UCHAR		ucId;

	if (pdl->ucReceive_No == 0xff) {
		pdl->ucReceive_No = pdl->ucReceiveNo;
	}
	else {
		if (ucDL_Direct%2) ucId = ucDL_Direct-1;
		else ucId = ucDL_Direct+1;

		while (pdl->ucReceive_No != pdl->ucReceiveNo) {
			piframe = (IFRAME *)p[ucId][1];
			piframe += pdl->ucReceive_No;
			if (piframe->wLength>0 && piframe->wLength <=260) {
				pFIFOMsgItem->Head.ucCommand = 1;
				pFIFOMsgItem->Head.wDataLen = piframe->wLength;
				memcpy(pFIFOMsgItem->Msg.ucN, piframe->ucMsgBuf,  pFIFOMsgItem->Head.wDataLen);
				FIFO_AppendMsg((PFIFOQUEUE)p[ucId][2], pFIFOMsgItem->Head.wDataLen + sizeof(FIFOMSGHEAD), (PUCHAR)pFIFOMsgItem);
				piframe->wLength = 0;
			}
			else {
				if (DbgLog.nSpyIsdnLogEnable) {
					char str[100];				
					sprintf(str, "Receive Number Err %u__NR=%u %u.", pdl->ucReceive_No, pdl->ucReceiveNo, piframe->wLength);
					IsdnSpyPrintMsg(ucId,NULL,0, str,FALSE);
					piframe->wLength = 0;
				}				
			}
			
			pdl->ucReceive_No++;
			pdl->ucReceive_No &= 0x7f;
		}
	}
}

//function begin Spy_IsFrameType
BYTE Spy_IsFrameType(BYTE ucFrame)
{
    switch (ucFrame)
    {
    case I_FRAME :
    case UI_FRAME :
    case RR_FRAME :
    case RNR_FRAME :
    case REJ_FRAME :
    case SREJ_FRAME :
    case DISC_FRAME :
    case UA_FRAME :
    case DM_FRAME :
    case SABME_FRAME :
    case FRMR_FRAME :
        return 0x01;
    default :
        return 0x00;
    }
}

//function end Spy_IsFrameType



//function begin Spy_DataLinkAnalyse
BYTE Spy_DataLinkAnalyse(BYTE ucDL_Direct, PUCHAR pucDL_Data, WORD wDL_Len, PDATALINK pdl)
{
    BYTE ucErr_Code = INIT_DL_ERRORCODE;
    BYTE ucFrame = INIT_DL_FRAME,
                   ucTmpTEI = 0x00,
                              ucTmpSAPI = 0x00,
                                          ucExistTEI = 0x01;

	//Spy_Reset_One_DataLink(pdl);

    ucErr_Code = Spy_ChkDLDataFmt(pucDL_Data, wDL_Len);

    if (SUCCEED == ucErr_Code)    //数据格式检查
    {
        Spy_GetCurrentDLPI(pucDL_Data, &pdl->dlpi);
		Spy_GetCurrentCtrl(ucDL_Direct, pucDL_Data, pdl);
        ucTmpTEI = pdl->dlpi.ucTEI;
        ucTmpSAPI = pdl->dlpi.ucSAPI;

        if (Q931 == ucTmpSAPI)
        {
		//	if (DL_NON_USED==pDataLinker[ucDL_Direct][ucTmpTEI]->ucDL_Used)
            {
                ucExistTEI = 0x00;
                pdl->ucDL_Used = DL_USING;
                Spy_SetDataLinkInfo(ucDL_Direct, pdl);
            }

            ucFrame = pdl->ucDL_Frame;

            switch (ucFrame)
            {
            case SABME_FRAME :
            {
                if (S_T1_READY == T1Status[ucDL_Direct].ucT1Status)
                {
                    T1Status[ucDL_Direct].ucT1Status = S_T1_NOT_READY;
                    T1Status[ucDL_Direct].wT1Timer = T_T1_RESEND;
                }

                pdl->DLStatus.ucStatus = S_DL_TEI_UNASSIGN;

                pdl->DLStatus.wTimer = T_DL_T200;
                break;
            }

            case I_FRAME :
            {
                T1Status[ucDL_Direct].ucT1Status = S_T1_READY;
                T1Status[ucDL_Direct].wT1Timer = T_T1_NORMAL;
                pdl->ucConfirmed = DL_CONFIRM;
                pdl->DLStatus.ucStatus = S_DL_MUTIFRAME;
                pdl->DLStatus.wTimer = T_DL_T200;
                ucErr_Code = SUCCEED;
                break;
            }

            default :
            {
                if (Spy_IsFrameType(ucFrame))
                {
                    T1Status[ucDL_Direct].ucT1Status = S_T1_READY;
                    T1Status[ucDL_Direct].wT1Timer = T_T1_NORMAL;
                    ucErr_Code = NON_I_FRAME;
                }
                else
                {
                    Spy_Reset_One_DataLink(pdl);
                    ucErr_Code = INVALID_FRAME;
                }
            }
            }
        }
        else
            ucErr_Code = UNEXPECT_SAPI;
    }

    return ucErr_Code;

}

//function end Spy_DataLinkAnalyse



//function begin Spy_GetInterruptCount
DWORD Spy_GetInterruptCount(PUCHAR pucDL_Data)
{
    DWORD dwIntCnt = 0, *pdwIntCnt = NULL;
    pdwIntCnt = &dwIntCnt;
    memcpy(pdwIntCnt, pucDL_Data, DWSIZE);
    return dwIntCnt;
}

//function end Spy_GetInterruptCount


//function begin Spy_DLAnalyse
BYTE  Spy_DLAnalyse(BYTE ucIn_Direct, PUCHAR pucIn_Data, WORD wIn_Len, PUCHAR pucOut_Data, PWORD pwOut_Len)
{
    DWORD dwInterruptCount = 0;
    PUCHAR pucDL_Data = NULL, pucTmpOut_Data = NULL;
    WORD wDL_Len = 0, wTmpOut_Len = 0;
	DATALINK *Tmp_DL = pDataLinker[ucIn_Direct][0];
    BYTE RET_VAL = INIT_OUT_ERRORCODE;

    gT1RecMsgRetry[ucIn_Direct] = MAX_RETRY;

    //得到中断计数
    dwInterruptCount = Spy_GetInterruptCount(pucIn_Data);

    //得到L2+L3数据包的首地址
    pucDL_Data = pucIn_Data + 4;

    if (wIn_Len > 4)
        wDL_Len = wIn_Len - 4;
    else
        return LESS_LEN;

	RET_VAL=Spy_DataLinkAnalyse(ucIn_Direct, pucDL_Data, wDL_Len, Tmp_DL);

    if ((SUCCEED == RET_VAL) && /* (DL_CONFIRM==Tmp_DL.ucConfirmed) ) */
		( (I_FRAME==Tmp_DL->ucDL_Frame) || (RR_FRAME==Tmp_DL->ucDL_Frame) ) )
    {
		WORD wL3_Len=wDL_Len-Tmp_DL->wL2_Len;
        wTmpOut_Len = wL3_Len + DWSIZE;
        memcpy(pucOut_Data, &dwInterruptCount, DWSIZE);
		memcpy(pucOut_Data+DWSIZE, pucDL_Data+Tmp_DL->wL2_Len, wL3_Len);		
        *pwOut_Len = wTmpOut_Len;
    }
    else
    {
        memset(pucOut_Data, '0', 1);
        *pwOut_Len = 0;
        return INIT_OUT_ERRORCODE;
    }

    return RET_VAL;
}

//function end Spy_DLAnalyse



//function begin Spy_DL_StatusUpdate
void  Spy_DL_StatusUpdate(BYTE ucIn_Direct, PDATALINK pDataLink)
{
	if( gT1RecMsgRetry[ucIn_Direct] >0 )//added by tlg for SC-6424
    gT1RecMsgRetry[ucIn_Direct]--;

    if (0x00 == gT1RecMsgRetry[ucIn_Direct])
    {
		gT1RecMsgRetry[ucIn_Direct] = MAX_RETRY;//added by tlg for SC-6424
        T1Status[ucIn_Direct].ucT1Status = S_T1_DISC;
        T1Status[ucIn_Direct].wT1Timer = T_T1_NORMAL;
        return ;
    }

    switch (pDataLink->ucDL_Frame)
    {
    case RR_FRAME :
    case UA_FRAME :
    case UI_FRAME :
    case I_FRAME :
    {
        BYTE i = 0x00, n = 0x00;
        PDATALINK pTmp_dl;

        for (i = 0; i < MAX_DL_NUM; i++)
        {
            pTmp_dl = pDataLinker[ucIn_Direct][i];
            pTmp_dl->DLStatus.wTimer--;
			//	if (0==pTmp_dl->DLStatus.wTimer)
			//		Spy_Reset_One_DataLink(pTmp_dl);
        }

        break;
    }

    case SABME_FRAME :
    {
        if (S_T1_NOT_READY == T1Status[ucIn_Direct].ucT1Status)
        {
            if (0x00 == T1Status[ucIn_Direct].wT1Timer)
            {
                T1Status[ucIn_Direct].ucT1Status = S_T1_DISC;
                T1Status[ucIn_Direct].wT1Timer = T_T1_NORMAL;
            }
            else
            {
                T1Status[ucIn_Direct].wT1Timer--;
            }
        }

        break;
    }

    default :
    {
        //do nothing
        ;
    }
    }
}

//function end Spy_DL_StatusUpdate



//isdn的LAPD处理部分
//function begin SpyIsdnLapdHandler
void SpyIsdnLapdHandler(WORD wEvent, UCHAR SpyPcm)
{
	
    FIFOMSGITEM   FIFOMsgItem;
    PFIFOMSGITEM  pFIFOMsgItem = &FIFOMsgItem;
    PDATALINK pDataLink;
	UCHAR	ucId, ucOppId;
	IFRAME *piframe;

	PFIFOMSGITEM pItem[2];
	
    if (!bDLInitOK)
        return;
#if 0
	pItem[0] = FIFO_PopMsg((PFIFOQUEUE)p[SpyPcm*2][0]);
	pItem[1] = FIFO_PopMsg((PFIFOQUEUE)p[SpyPcm*2+1][0]);	

	while(pItem[0] != NULL || pItem[1] != NULL) {		
		if (pItem[0] == NULL) {
			ucId = SpyPcm*2+1;
			ucOppId = SpyPcm*2;
		}
		else if (pItem[1] == NULL) {
			ucId = SpyPcm*2;
			ucOppId = SpyPcm*2 +1;
		}
		else {
			DWORD delta0, delta1;
			DWORD cur_tick;
			
			cur_tick = GetTickCount();
			delta0 = cur_tick - pItem[0]->Msg.dwN[0];
			delta1 = cur_tick - pItem[1]->Msg.dwN[0];
			if (delta0 >= delta1) {
				ucId = SpyPcm*2;
				ucOppId = SpyPcm*2+1;
			}
			else {
				ucId = SpyPcm*2+1;
				ucOppId = SpyPcm*2;
			}
		}

		if(Spy_DLAnalyse( ucId, pItem[ucId%2]->Msg.ucN, pItem[ucId%2]->Head.wDataLen, pFIFOMsgItem->Msg.ucN, &(pFIFOMsgItem->Head.wDataLen)) == 0)
		{			
			piframe = (IFRAME *)p[ucId][1];
			piframe += pDataLinker[ucId][0]->ucSend_No;
			memcpy(piframe->ucMsgBuf, pFIFOMsgItem->Msg.ucN, pFIFOMsgItem->Head.wDataLen);
			piframe->wLength = pFIFOMsgItem->Head.wDataLen;			

			if ((pDataLinker[ucId][0]->ucSendLast_No+1)%128 != pDataLinker[ucId][0]->ucSend_No
				&& pDataLinker[ucId][0]->ucSendLast_No != 0xff) {
				if (DbgLog.nSpyIsdnLogEnable) {
					char str[100];				
					sprintf(str, "Send Number Err s=[%d -> %d] r=%d.", 
						pDataLinker[ucId][0]->ucSendLast_No, pDataLinker[ucId][0]->ucSend_No, pDataLinker[ucOppId][0]->ucReceive_No);
					IsdnSpyPrintMsg(ucId,NULL,0,str,FALSE);					
				}
			}
			pDataLinker[ucId][0]->ucSendLast_No = pDataLinker[ucId][0]->ucSend_No;
		}
		
		pItem[ucId%2] = FIFO_PopMsg((PFIFOQUEUE)p[ucId][0]);		
	}
#endif
	
	PSPYPCMINFO pS = SpyInfo.SpyIsdn.pSpyPCMInfo[SpyPcm];
	
	while ((pItem[0] = FIFO_PopMsg((PFIFOQUEUE)pS->Q_SpyIFrm)))
	{		
		pS->timetick = pItem[0]->Msg.UC2DW1.dw;

		if (pItem[0]->Msg.UC2DW1.uc1 == 1) {
			ucId = SpyPcm*2+1;
			ucOppId = SpyPcm*2;
        }
		else if (pItem[0]->Msg.UC2DW1.uc1 == 0) {
			ucId = SpyPcm*2;
			ucOppId = SpyPcm*2 +1;
		}
		else continue;		

		if(Spy_DLAnalyse( ucId, pItem[0]->Msg.ucN+2, pItem[0]->Head.wDataLen-2, pFIFOMsgItem->Msg.ucN, &(pFIFOMsgItem->Head.wDataLen)) == 0)
		{			
			piframe = (IFRAME *)p[ucId][1];
			piframe += pDataLinker[ucId][0]->ucSend_No;
			memcpy(piframe->ucMsgBuf, pFIFOMsgItem->Msg.ucN, pFIFOMsgItem->Head.wDataLen);
			piframe->wLength = pFIFOMsgItem->Head.wDataLen;			
		
			if ((pDataLinker[ucId][0]->ucSendLast_No+1)%128 != pDataLinker[ucId][0]->ucSend_No
				&& pDataLinker[ucId][0]->ucSendLast_No != 0xff) {
				if (DbgLog.nSpyIsdnLogEnable) {
					char str[100];				
					sprintf(str, "Send Number Err s=[%d -> %d] r=%d.", 
						pDataLinker[ucId][0]->ucSendLast_No, pDataLinker[ucId][0]->ucSend_No, pDataLinker[ucOppId][0]->ucReceive_No);
					IsdnSpyPrintMsg(ucId,NULL,0,str,FALSE);					
				}
			}
			pDataLinker[ucId][0]->ucSendLast_No = pDataLinker[ucId][0]->ucSend_No;
		}		
	}

	ucId = SpyPcm*2;
    pDataLink = pDataLinker[ucId][0];  //pDataLink既是pDataLinker[ucId]的首地址,又是pDataLinker[ucId][0]的首地址
	Spy_ReceiveIFrame_Ctrl(ucId, pDataLink);
    Spy_DL_StatusUpdate(ucId, pDataLink);

    if (T1Status[ucId].ucOldT1Status != T1Status[ucId].ucT1Status)
    {
        T1Status[ucId].ucOldT1Status = T1Status[ucId].ucT1Status;
        pFIFOMsgItem->Head.ucCommand = 2;
        pFIFOMsgItem->Head.wDataLen = 1;
        pFIFOMsgItem->Msg.ucN[0] = T1Status[ucId].ucT1Status;
        FIFO_AppendMsg((PFIFOQUEUE)p[ucId][2], pFIFOMsgItem->Head.wDataLen + sizeof(FIFOMSGHEAD), (PUCHAR)pFIFOMsgItem);
    }

	ucId = SpyPcm*2 + 1;
	pDataLink = pDataLinker[ucId][0];		//pDataLink既是pDataLinker[ucId]的首地址,又是pDataLinker[ucId][0]的首地址
	Spy_ReceiveIFrame_Ctrl(ucId, pDataLink);
	Spy_DL_StatusUpdate(ucId, pDataLink);

	if (T1Status[ucId].ucOldT1Status != T1Status[ucId].ucT1Status)
	{
		T1Status[ucId].ucOldT1Status = T1Status[ucId].ucT1Status;
		pFIFOMsgItem->Head.ucCommand = 2;
		pFIFOMsgItem->Head.wDataLen = 1;
		pFIFOMsgItem->Msg.ucN[0] = T1Status[ucId].ucT1Status;
		FIFO_AppendMsg((PFIFOQUEUE)p[ucId][2], pFIFOMsgItem->Head.wDataLen + sizeof(FIFOMSGHEAD), (PUCHAR)pFIFOMsgItem);
	}
    return;
}

//function end SpyIsdnLapdHandler



//function begin SpyIsdnInitLapdHandler
BOOL SpyIsdnInitLapdHandler(UCHAR ucId, PUCHAR pucTBuf, PUCHAR pucRBuf, PUCHAR pucOutBuf)
{
    p[ucId][0] = pucTBuf;
    p[ucId][1] = pucRBuf;
    p[ucId][2] = pucOutBuf;
    bDLInitOK[ucId] = TRUE;
    T1Status[ucId].ucOldT1Status = 0xFF;
    return TRUE;
}

//function end SpyIsdnInitLapdHandler

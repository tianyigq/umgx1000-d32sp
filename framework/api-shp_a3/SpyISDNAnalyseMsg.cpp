
/******************************************************************************\
 Copyright  2003  Hangzhou Synway Digital Information Technology Co.,Ltd.
       All Rights Reserved.;

 文件名称:

  ISDNAnalyseMsg.cpp (ISDNAnalyseMessage.cpp)


 摘要信息:

  以下的代码描述(Descript)了消息处理过程中的一些函数(Function)或过程(Procedure)。
 这些模块(Module)将用以对消息进行分析(Analyse)、处理(Process)和记录(Record)。

  包括22个声明部分。


 修订纪录:
  初版发行:    J.K. Shi   Jun-05-2003
  2nd发行:    J.K. Shi   Jul-15-2003
   1. 优化一些细节


\******************************************************************************/
#define _SPYISDN_CPP
#include "platform/compat.h"

#ifdef OS_MSWIN
#include <windows.h>
#endif

#include "hwdll.h"   //added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14

#include "SpyISDNConstDef.h"
#include "spyCtrlConstDef.h"
#include "SpyISDN.h"

#include "pcm.h"
#include "shssm.h"

#include "Spy.h"
//+++START+++ modified by ys for 30c/60c/30b-fj, 2007.05.30
#include "hwdll.h"
//+++ END +++ modified by ys for 30c/60c/30b-fj, 2007.05.30

//add by JK Shi for 增强监控需要, begin
#include "string.h"
#include "stdio.h"
#include <time.h>
//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
/*
void SpyPrintMsgToFile(BYTE ucMsg_Direct, PUCHAR pucMsg_Data, WORD wMsg_Len);
void SpyPrintErrToFile(BYTE ucMsg_Direct, char *errbuf);

FILE *lpSpyLogFile = NULL;
int nSpyIFrameCnt = 0;

extern BOOL bSpyPrtFile;  //是否将消息输出
*/
//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
extern DEBUG_OP DbgLog;
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
void SpyPrintDebugToFile(BYTE ucMsg_Direct, UCHAR ucCircuit_No, UCHAR ucMsg_Type, UCHAR ucCall_Status);

//add by JK Shi for 增强监控需要, end

BYTE ucUse_Linker_No = 0;

//最大的数据链路数,全局,初始化=0
BYTE gMaxLinkerNum = 0;
extern void init_pcap_file(FILE* f,int linktype);
//add for 深圳软银-01消息包含1e信息 by JK, 2008-04-08;
void Spy_Prog_IEProcess(PUCHAR pucMsg_Data, PWORD pwMsg_Offset, PUCHAR pucIE_Len, PUCHAR pucErr_Code)
{
    int nProg_Len = 0;
    WORD wOffset = *(pwMsg_Offset);
    wOffset++;
    nProg_Len = *(pucMsg_Data + wOffset);  //得到信息单元的长度
    *(pucIE_Len) = nProg_Len;
    *(pwMsg_Offset) = wOffset;

    *pucErr_Code = 0;
    return;

}

//add for 深圳软银-01消息包含1e信息 by JK, 2008-04-08;

//function begin Spy_Reset_CallRef
void Spy_Reset_CallRef(PCALLREFINFO pCallRefInfo)
{
    pCallRefInfo->ucCallRef_Used = INIT_CR_NON_USED;
    pCallRefInfo->ucCallRef_Flag = INIT_CR_FLAG;
    pCallRefInfo->ucCallRef_Len = INIT_CR_LEN;
    pCallRefInfo->ucCallRef_Value = INIT_CR_VALUE;
    pCallRefInfo->ucCircuit_No = INIT_CR_CIRCUIT;
}

//function end Spy_Reset_CallRef



//function begin Spy_Reset_CallNum
void Spy_Reset_CallNum(PCALLNUMINFO pCallNumInfo)
{
    pCallNumInfo->ucCallNum_Used = INIT_CN_NON_USED;
    pCallNumInfo->ucCalled_Num[0] = INIT_CN_NUM;
    pCallNumInfo->ucCalled_Num_Len = INIT_CN_NUM_LEN;
    pCallNumInfo->ucCalled_SubAddr[0] = INIT_CN_SUBADDR;
    pCallNumInfo->ucCalled_SubAddr_Len = INIT_CN_SUBADDR_LEN;
    pCallNumInfo->ucCalling_Num[0] = INIT_CN_NUM;
    pCallNumInfo->ucCalling_Num_Len = INIT_CN_NUM_LEN;
    pCallNumInfo->ucCalling_SubAddr[0] = INIT_CN_SUBADDR;
    pCallNumInfo->ucCalling_SubAddr_Len = INIT_CN_SUBADDR_LEN;
    pCallNumInfo->ucSend_Complete = INIT_CN_NON_COMPLETE;
	pCallNumInfo->ucCalled_Num_Type=0x00;
	pCallNumInfo->ucCalling_Num_Type =0x00;
	
	pCallNumInfo->ucConnect_Num[0]=INIT_CN_NUM;
	pCallNumInfo->ucConnect_Len =INIT_CN_NUM_LEN;
}

//function end Spy_Reset_CallNum



//function begin Spy_Reset_Channel
void Spy_Reset_Channel(PCHANNELINFO pChannelInfo)
{
    pChannelInfo->ucChannel_Used = INIT_CH_NON_USED;
    pChannelInfo->ucChannel_Sele = INIT_CH_SELE;
    pChannelInfo->ucExclusive = INIT_CH_EXCL;
    pChannelInfo->ucNum_Map[0] = INIT_CH_NUM;
    pChannelInfo->ucNum_Map_Flag = INIT_CH_FLAG;
    pChannelInfo->ucNum_Map_Len = INIT_CH_LEN;
}

//function end Spy_Reset_Channel



//function begin Spy_Reset_CallStatus
void Spy_Reset_CallStatus(PCALLSTATUS pCallStatus)
{
    pCallStatus->ucCallStatus_Used = INIT_CS_NON_USED;
    pCallStatus->ucCall_Status = INIT_CS_NULL;
    pCallStatus->wCall_Timer = INIT_CS_TIMER_NULL;
}

//function end Spy_Reset_CallStatus



//function begin Spy_Reset_CauseCode
void Spy_Reset_CauseCode(PCAUSECODE pCauseCode)
{
    pCauseCode->ucCauseCode_Used = INIT_CC_NON_USED;
    pCauseCode->ucCause_Code = INIT_CC_NULL;
}

//function end Spy_Reset_ErrorCode



//function begin Spy_Reset_ErrorCode
void Spy_Reset_ErrorCode(PERRORCODE pErrorCode)
{
    pErrorCode->ucErrorCode_Used = INIT_EC_NON_USED;
    pErrorCode->ucError_Code = INIT_EC_NULL;
}

//function end Spy_Reset_ErrorCode


//add by JK for spy-state-change-notify
void  Spy_State_Change( BYTE ucMsg_Direct, int nCic )
{

	DWORD dw;
	int	pcm_cic;
	int	st = S_CALL_STANDBY ;

	if (nCic == INIT_CR_CIRCUIT) return;

	PSPYPCMINFO spypcm = SpyInfo.SpyIsdn.pSpyPCMInfo[ucMsg_Direct/2];
	BOOL bUseT1 = HwGetCardType(PcmInfo[spypcm->SingleSpyPcmInfo[0].ucLocalPcmNo].nBId);
	if (bUseT1) {
		if (nCic>0 && nCic<25) 
			pcm_cic = nCic -1;
		else 
			return;
	}
	else {
		if (nCic>16 && nCic<32) 
			pcm_cic = nCic -2;
		else if (nCic>0 && nCic < 16) 
			pcm_cic = nCic -1;
		else 
			return;
	}

	dw = spypcm->SpyCICInfo[pcm_cic].nCicState;
	if ( dw != S_CALL_STANDBY)
	{
		dw<<=16;
		dw |= st;
				
		spypcm->SpyCICInfo[pcm_cic].nCicState = st;
		if (EventFilter(E_CHG_SpyState, spypcm->SpyCICInfo[pcm_cic].nAppSpyCIC, dw) < 0)
		{
			;
		}
	}
}
//add by JK for spy-state-change-notify


//function begin Spy_Reset_One_Linker
void Spy_Reset_One_Linker(PLINKER pLinker)
{
	//add by JK for spy-state-change-notify
	Spy_State_Change( pLinker->ucMsg_Direct, pLinker->CallRefInfo.ucCircuit_No);

	pLinker->ucLinker_Used=LINKER_NONUSE;
    pLinker->ucMsg_Type = INIT_RESVERD_MSG;
    Spy_Reset_CallRef(&pLinker->CallRefInfo);
    Spy_Reset_CallNum(&pLinker->CallNumInfo);
    Spy_Reset_Channel(&pLinker->ChannelInfo);
    Spy_Reset_CallStatus(&pLinker->CallStatus);
    Spy_Reset_CauseCode(&pLinker->CauseCode);
    Spy_Reset_ErrorCode(&pLinker->ErrorCode);
}

//function end Spy_Reset_One_Linker



//function begin Spy_Reset_SingleDirect_Linker
void Spy_Reset_SingleDirect_Linker(BYTE ucDirect)
{
    for (BYTE i = 0; i < MAX_LINKER_NUM; i++)
        Spy_Reset_One_Linker(pLinker[ucDirect][i]);
}

//function end Spy_Reset_SingleDirect_Linker



//function begin Spy_Reset_Group_Linker
void Spy_Reset_Group_Linker(BYTE ucDirect)
{
    BYTE i;
    Spy_Reset_SingleDirect_Linker(ucDirect);

    if (ucDirect % 2)
        i = ucDirect - 1;
    else
        i = ucDirect + 1;

    Spy_Reset_SingleDirect_Linker(i);
}

//function end Spy_Reset_Group_Linker


//function begin Spy_Init_Full_Linker
void Spy_Init_Full_Linker(void)
{
    for (BYTE i = 0; i < MAX_LINKER_GROUP; i++)
        Spy_Reset_SingleDirect_Linker(i);
}

//function end Spy_Init_Full_Linker



//function begin Spy_IsProcessingCR
BYTE Spy_IsProcessingCR(BYTE ucMsg_Direct, PCALLREFINFO pCallRefInfo, PLINKER *pUsedLink, BYTE ucMsg_Type)
{
    //add by JK Shi for 增强监控需要, begin
    WORD ucCRValue = 0;
    BYTE ucCRFlag = 0,
                    ucDirect = 0;
    BYTE RET_VAL;
    //add by JK Shi for 增强监控需要, end

	ucCRFlag = pCallRefInfo->ucCallRef_Flag;
	ucCRValue = pCallRefInfo->ucCallRef_Value;
	ucDirect = ucMsg_Direct;
	
    //策略:如果消息的类型是回复类型(CRFlag1--- ----),则检查反方向消息队列中
    //是否存在相同的呼叫参考值(CRV),不再执行呼叫参考标记(CRF)的检查,呼叫参考
    //标记常置为"MSGFLAG_SRC"
    //找到相同的CR返回->FOUNDED_CRV;否则返回->NO_FOUND_CRV;

    if (MSGFLAG_DEST == ucCRFlag)
    {
        if (ucDirect % 2)
            ucDirect--;
        else
            ucDirect++;
    }      //ucDirect指向反向队列

    RET_VAL = NO_FOUND_CRV;

    for (BYTE i = 0; i < MAX_LINKER_NUM; i++)
    {
        if ((LINKER_USING == pLinker[ucDirect][i]->ucLinker_Used) &&
                (ucCRValue == pLinker[ucDirect][i]->CallRefInfo.ucCallRef_Value))
        {
            RET_VAL = FOUNDED_CRV;
            *pUsedLink = pLinker[ucDirect][i];
            break;
        }
    }

    // add for fixed Spy-System by JK Shi, 2005.04.28"
    if (RET_VAL == NO_FOUND_CRV)
    {
        *pUsedLink = NULL;
		if (ucMsg_Type == SETUP) {
			for (BYTE i=0; i<MAX_LINKER_NUM; i++)
			{
            if (LINKER_NONUSE == pLinker[ucDirect][i]->ucLinker_Used)
            {
					*pUsedLink = pLinker[ucDirect][i];
					break;
				}
			}
		}
	}	
    // add for fixed Spy-System by JK Shi, 2005.04.28"

    return RET_VAL;
}

//function end Spy_IsProcessingCR



//function begin Spy_ChkMsgFmt
BYTE Spy_ChkMsgFmt(PUCHAR pucMsg_Data, WORD wMsg_Len)
{
    BYTE ucTmpVar;
    ucTmpVar = *(pucMsg_Data + 0);

    if (ucTmpVar != PROTOCOL_INDI)
        return INVALID_PROTOCOL;

    ucTmpVar = *(pucMsg_Data + 1) & 0xf0;   //Spare:0000(b)

    if (ucTmpVar > 0)
        return INVALID_CFSPARE;

    ucTmpVar = *(pucMsg_Data + 1) & 0x0f;

    if (ucTmpVar > 2)     //0:Global Call reFerence 1,2:Normal
        return INVALID_CFLEN;

	if(ucTmpVar == 0)	//虚呼叫参考,长度0，则最短消息长度为3
	{
		if (wMsg_Len < 3)	//最短有效消息长度为3(呼叫参考长度为0),如一条CONNECT消息: 08 00 07
			return LESS_LEN;
	}
	else if(ucTmpVar == 1)
	{
		if (wMsg_Len < 4)	//最短有效消息长度为4(呼叫参考长度为1),如一条CONNECT消息: 08 01 95 07
			return LESS_LEN;
	}
	else if(ucTmpVar == 2)
	{
		if (wMsg_Len < 5)	//最短有效消息长度为5(呼叫参考长度为2),如一条CONNECT消息: 08 02 00 95 07
			return LESS_LEN;
	}

    return SUCCEED;
}

//function end Spy_ChkMsgFmt



//function begin Spy_FindNumEnd
BYTE Spy_FindNumEnd(PCHAR pcNum_Data, BYTE ucNum_Len)
{
    BYTE ucResult;

    for (BYTE i = 0; i < ucNum_Len; i++)
        if ('#' == *(pcNum_Data + i))
        {
            ucResult = NUM_SEND_COMP;
            break;
        }
        else
            ucResult = NUM_SEND_NON_COMP;

    return ucResult;
}

//function end Spy_FindNumEnd


//function begin Spy_GetCurrentMsgCR
void Spy_GetCurrentMsgCR(PUCHAR pucMsg_Data, PUCHAR pucErr_Code, PCALLREFINFO pCallRefInfo)
{
    BYTE cTmp_CRLen;

    //add by JK Shi for 增强监控需要, begin
    BYTE CR1_1, CR2_2;
    //add by JK Shi for 增强监控需要, end

    cTmp_CRLen = *(pucMsg_Data + 1) & 0x0f;
	if (cTmp_CRLen == 2)
    {
        //pCallRefInfo->ucCallRef_Value=*(pucMsg_Data+1+cTmp_CRLen) & 0x7f;
        //add by JK Shi for 增强监控需要, begin
        CR1_1 = *(pucMsg_Data + 2)  & 0x7f ;
        CR2_2 = *(pucMsg_Data + 3)  ;

        pCallRefInfo->ucCallRef_Value = (CR1_1 << 8)  |  CR2_2;
        //add by JK Shi for 增强监控需要, end

        pCallRefInfo->ucCallRef_Len = cTmp_CRLen;
        *pucErr_Code = SUCCEED;
    }
	else if (cTmp_CRLen == 1)
	{
		//pCallRefInfo->ucCallRef_Value=*(pucMsg_Data+1+cTmp_CRLen) & 0x7f;
		//add by JK Shi for 增强监控需要, begin
		CR1_1 = *(pucMsg_Data+2)  & 0x7f ;
		
		pCallRefInfo->ucCallRef_Value= CR1_1;
		//add by JK Shi for 增强监控需要, end

		pCallRefInfo->ucCallRef_Len=cTmp_CRLen;
		*pucErr_Code=SUCCEED;
	}
    else
    {
        pCallRefInfo->ucCallRef_Len = cTmp_CRLen;
        pCallRefInfo->ucCallRef_Value = DUMMY_CALL;
        *pucErr_Code = INVALID_CALLREF;
    }

    pCallRefInfo->ucCallRef_Flag = *(pucMsg_Data + 2) & 0x80;

    pCallRefInfo->ucCallRef_Used = CALLREF_USING;

    return ;
}

//function end Spy_GetCurrentMsgCR



//function begin Spy_GetChannelInfo
void Spy_GetChannelInfo(PUCHAR pucIE_Channel_Data, BYTE nIE_Channel_Len, PUCHAR pucErr_Code, PCHANNELINFO pIE_ChannelInfo)
{
    BYTE ucTmp_IE_Offset = 0,
                           ucInterface_ID = 0,
                                            ucInterface_Type = 0,
                                                               ucInterface_Ext = 0,
                                                                                 ucTmp_Num_Map_Flag = 0;

    *pucErr_Code = SUCCEED;
    ucInterface_ID = *pucIE_Channel_Data & 0x40;
    ucInterface_Type = *pucIE_Channel_Data & 0x20;
    pIE_ChannelInfo->ucChannel_Sele = *pucIE_Channel_Data & 0x03;
    pIE_ChannelInfo->ucExclusive = *pucIE_Channel_Data & 0x08;

    if (INTERFACE_IMPLIC != ucInterface_ID)   //存在Interface Identifier Octets
    {
        ucTmp_IE_Offset++;
        ucInterface_Ext = *(pucIE_Channel_Data + ucTmp_IE_Offset) & 0x80;

        while ((0x00 == ucInterface_Ext) && (ucTmp_IE_Offset < nIE_Channel_Len))
        {
            ucTmp_IE_Offset++;
            ucInterface_Ext = *(pucIE_Channel_Data + ucTmp_IE_Offset) & 0x80;
        }

        if (ucTmp_IE_Offset >= nIE_Channel_Len)
        {
            *pucErr_Code = INVALID_SEQU;
            return ;
        }
    }

    if (BASE_INTERFACE == ucInterface_Type)   //仅是基本接口
    {
        pIE_ChannelInfo->ucNum_Map_Flag = ONLY_BASE; //基本接口,目前体系中不会出现
        pIE_ChannelInfo->ucNum_Map_Len = 1;
        pIE_ChannelInfo->ucNum_Map[0] = pIE_ChannelInfo->ucChannel_Sele;
        pIE_ChannelInfo->ucChannel_Used = CHANNEL_USING;

        *pucErr_Code = SUCCEED;

        // add for fixed Spy-System by JK Shi, 2005.04.28"
        pIE_ChannelInfo->ucSpyPend_Ch = 0x51;
        // add for fixed Spy-System by JK Shi, 2005.04.28"

        //Linker # ?
    }
    else
    {
        ucTmp_IE_Offset++;

        if (ucTmp_IE_Offset >= nIE_Channel_Len)
            *pucErr_Code = MISSING_MUST;
        else
        {
            ucTmp_Num_Map_Flag = *(pucIE_Channel_Data + ucTmp_IE_Offset) & 0x10;
            pIE_ChannelInfo->ucNum_Map_Flag = ucTmp_Num_Map_Flag;
            ucTmp_IE_Offset++;

            if (CH_MAP == ucTmp_Num_Map_Flag)   //图
            {
                char i;

                for (i = 0; ucTmp_IE_Offset < nIE_Channel_Len; i++, ucTmp_IE_Offset++)
                    pIE_ChannelInfo->ucNum_Map[i] = *(pucIE_Channel_Data + ucTmp_IE_Offset);

                pIE_ChannelInfo->ucNum_Map_Len = i;
            }
            else
            {
                pIE_ChannelInfo->ucNum_Map[0] = *(pucIE_Channel_Data + ucTmp_IE_Offset) & 0x7f;
                pIE_ChannelInfo->ucNum_Map_Len = 1;
            }

            pIE_ChannelInfo->ucChannel_Used = CHANNEL_USING;

            *pucErr_Code = SUCCEED;
        }

        // add for fixed Spy-System by JK Shi, 2005.04.28"
        pIE_ChannelInfo->ucSpyPend_Ch = 0x61;

        // add for fixed Spy-System by JK Shi, 2005.04.28"
    }

    return ;
}

//function end Spy_GetChannelInfo



//function begin Spy_GetCallingNumInfo
void Spy_GetCallingNumInfo(PUCHAR pucIE_CallingNum_Data, BYTE nIE_CallingNum_Len, PUCHAR pucErr_Code, PCALLNUMINFO pCallNumInfo)
{
    BYTE ucTmp_IE_Offset = 0,
                           ucCallingNum_Ext = 0,
                                              ucTmp_IE_Octet = 0;

    *pucErr_Code = SUCCEED;
    ucCallingNum_Ext = *pucIE_CallingNum_Data & 0x80;
	//取得号码类型
	pCallNumInfo->ucCalling_Num_Type=(*(pucIE_CallingNum_Data+ucTmp_IE_Offset)>>4)&0x07;

    while ((0x00 == ucCallingNum_Ext) && (ucTmp_IE_Offset < nIE_CallingNum_Len))
    {
        ucTmp_IE_Offset++;
//  ucCallingNum_Ext=*pucIE_CallingNum_Data & 0x80;  /*update this bug(pointer NOT Move)  07.24 J.K. Shi*/
        ucCallingNum_Ext = *(pucIE_CallingNum_Data + ucTmp_IE_Offset) & 0x80;
    }

    if (ucTmp_IE_Offset >= nIE_CallingNum_Len)
    {
        *pucErr_Code = MISSING_MUST;
        return ;
    }

    ucTmp_IE_Octet = *(pucIE_CallingNum_Data + ucTmp_IE_Offset) & 0x80;

    if (0x00 == ucTmp_IE_Octet) //被叫侧
    {
        //do nothing
    }
    else        //主叫侧
    {
		//add by JK for sc-2260, begin
		if (*(pucIE_CallingNum_Data+ucTmp_IE_Offset) & 0x03  == 0x02)
		{
				; //nothing
		}
		else
		{
			ucTmp_IE_Offset++;
		}
		//add by JK for sc-2260, end
    }

    if (ucTmp_IE_Offset >= nIE_CallingNum_Len)
    {
        *pucErr_Code = MISSING_MUST;
        return ;
    }

    unsigned char i;

    for (i = 0; ucTmp_IE_Offset < nIE_CallingNum_Len; ucTmp_IE_Offset++, i++)
        pCallNumInfo->ucCalling_Num[i] = *(pucIE_CallingNum_Data + ucTmp_IE_Offset) & 0x7f;

	if ( *(pucIE_CallingNum_Data+ucTmp_IE_Offset-2) == 0x81 || *(pucIE_CallingNum_Data+ucTmp_IE_Offset-2) == 0x82)
	{
		for (i=0; ucTmp_IE_Offset<nIE_CallingNum_Len-2; ucTmp_IE_Offset++,i++)
			pCallNumInfo->ucCalling_Num[i]=*(pucIE_CallingNum_Data+ucTmp_IE_Offset+2) & 0x7f;
	}
    pCallNumInfo->ucCalling_Num_Len = i;

    pCallNumInfo->ucCallNum_Used = CALLNUM_USING;

    *pucErr_Code = SUCCEED;

    return ;
}

//function end Spy_GetCallingNumInfo



//function begin Spy_GetCallingSubAddrInfo
void Spy_GetCallingSubAddrInfo(PUCHAR pucIE_CallingSubAddr_Data, BYTE nIE_CallingSubAddr_Len, PUCHAR pucErr_Code, PCALLNUMINFO pCallNumInfo)
{
    BYTE ucTmp_IE_Offset = 0;

    *pucErr_Code = SUCCEED;
    ucTmp_IE_Offset++;

    if (ucTmp_IE_Offset >= nIE_CallingSubAddr_Len)
    {
        *pucErr_Code = MISSING_MUST;
        return ;
    }

    unsigned char i;

    for (i = 0; ucTmp_IE_Offset < nIE_CallingSubAddr_Len; ucTmp_IE_Offset++)
        pCallNumInfo->ucCalling_SubAddr[i++] = *(pucIE_CallingSubAddr_Data + ucTmp_IE_Offset);

    pCallNumInfo->ucCalling_SubAddr_Len = i;

    pCallNumInfo->ucCallNum_Used = CALLNUM_USING;

    *pucErr_Code = SUCCEED;

    return ;
}

//function end Spy_GetCallingSubAddrInfo



//function begin Spy_GetCalledNumInfo
void Spy_GetCalledNumInfo(PUCHAR pucIE_CalledNum_Data, BYTE nIE_CalledNum_Len, PUCHAR pucErr_Code, PCALLNUMINFO pCallNumInfo)
{
    BYTE ucTmp_IE_Offset = 0;

    *pucErr_Code = SUCCEED;

	//取得号码类型
	pCallNumInfo->ucCalled_Num_Type=(*(pucIE_CalledNum_Data+ucTmp_IE_Offset)>>4)&0x07;


    ucTmp_IE_Offset++;

    if (ucTmp_IE_Offset >= nIE_CalledNum_Len)
    {
        *pucErr_Code = MISSING_MUST;
        return ;
    }

    unsigned char i;

    for (i = 0; i < nIE_CalledNum_Len - 1; ucTmp_IE_Offset++)
    {
        pCallNumInfo->ucCalled_Num[pCallNumInfo->ucCalled_Num_Len + i] = *(pucIE_CalledNum_Data + ucTmp_IE_Offset);
        i++;
    }  //add by JK, 这样修改可解决:只保留最后号码位的问题

    pCallNumInfo->ucCalled_Num_Len += i;

    pCallNumInfo->ucCallNum_Used = CALLNUM_USING;

    *pucErr_Code = SUCCEED;

    return ;
}

//function end Spy_GetCalledNumInfo

//fixed bug by JKS for 台湾创讯 2008.1.10
void Spy_GetCalledNumInfo2(PUCHAR pucIE_CalledNum_Data, BYTE nIE_CalledNum_Len, PUCHAR pucErr_Code, PCALLNUMINFO pCallNumInfo)
{
    unsigned char i;
    BYTE ucTmp_IE_Offset = 0;

    *pucErr_Code = SUCCEED;

    if (ucTmp_IE_Offset >= nIE_CalledNum_Len)
    {
        *pucErr_Code = MISSING_MUST;
        return ;
    }

    for (i = 0; i < nIE_CalledNum_Len; ucTmp_IE_Offset++)
    {
        pCallNumInfo->ucCalled_Num[pCallNumInfo->ucCalled_Num_Len + i] = *(pucIE_CalledNum_Data + ucTmp_IE_Offset);
        i++;
    }  //add by JK, 这样修改可解决:只保留最后号码位的问题

    pCallNumInfo->ucCalled_Num_Len += i;

    pCallNumInfo->ucCallNum_Used = CALLNUM_USING;

    *pucErr_Code = SUCCEED;

    return ;
}

//fixed bug by JKS for 台湾创讯 2008.1.10



//function begin Spy_GetCalledSubAddrInfo
void Spy_GetCalledSubAddrInfo(PUCHAR pucIE_CalledSubAddr_Data, BYTE nIE_CalledSubAddr_Len, PUCHAR pucErr_Code, PCALLNUMINFO pCallNumInfo)
{
    BYTE ucTmp_IE_Offset = 0;

    *pucErr_Code = SUCCEED;
    ucTmp_IE_Offset++;

    if (ucTmp_IE_Offset >= nIE_CalledSubAddr_Len)
    {
        *pucErr_Code = MISSING_MUST;
        return ;
    }

    unsigned char i;

    for (i = 0; ucTmp_IE_Offset < nIE_CalledSubAddr_Len; ucTmp_IE_Offset++)
        pCallNumInfo->ucCalled_SubAddr[i++] = *(pucIE_CalledSubAddr_Data + ucTmp_IE_Offset);

    pCallNumInfo->ucCalled_SubAddr_Len = i;

    pCallNumInfo->ucCallNum_Used = CALLNUM_USING;

    *pucErr_Code = SUCCEED;

    return ;
}

//function end Spy_GetCalledSubAddrInfo



//function begin Spy_GetCauseInfo
void Spy_GetCauseInfo(PUCHAR pucIE_Disconnect_Data, BYTE nIE_Disconnect_Len, PUCHAR pucErr_Code, PCAUSECODE pCauseCode)
{
    BYTE ucTmp_IE_Offset = 0,
                           ucCause_Ext = 0,
                                         ucCodIngStd = 0;

    *pucErr_Code = SUCCEED;

	ucCause_Ext=*(pucIE_Disconnect_Data+ucTmp_IE_Offset) & 0x80;

    while ((0x00 == ucCause_Ext) && (ucTmp_IE_Offset < nIE_Disconnect_Len))
    {
        ucTmp_IE_Offset++;
		ucCause_Ext=*(pucIE_Disconnect_Data+ucTmp_IE_Offset) & 0x80;
    }

    if (ucTmp_IE_Offset >= nIE_Disconnect_Len)
    {
        *pucErr_Code = MISSING_MUST;
        return ;
    }

    ucCodIngStd = *pucIE_Disconnect_Data & 0x60;

    if (ucCodIngStd)
        ucTmp_IE_Offset++;

    ucTmp_IE_Offset++;

    if (ucTmp_IE_Offset >= nIE_Disconnect_Len)
    {
        *pucErr_Code = MISSING_MUST;
        return ;
    }

    pCauseCode->ucCause_Code = *pucIE_Disconnect_Data & 0x7f;

    pCauseCode->ucCauseCode_Used = CAUSECODE_USING;
    *pucErr_Code = SUCCEED;

    return ;
}

//function end Spy_GetCauseInfo



//function begin Spy_Channel_IEProcess
void Spy_Channel_IEProcess(PUCHAR pucMsg_Data, PWORD pwMsg_Offset, PUCHAR pucIE_Len, PUCHAR pucErr_Code, PCHANNELINFO pChannelInfo)
{
    int nChannel_Len = 0;
    WORD wOffset = *(pwMsg_Offset);
    wOffset++;
    nChannel_Len = *(pucMsg_Data + wOffset);  //得到信息单元的长度
    *(pucIE_Len) = nChannel_Len;
    *(pwMsg_Offset) = wOffset;

    Spy_GetChannelInfo(pucMsg_Data + wOffset + 1, nChannel_Len, pucErr_Code, pChannelInfo);
}

//function end Spy_Channel_IEProcess



//function begin Spy_CallingNum_IEProcess
void Spy_CallingNum_IEProcess(PUCHAR pucMsg_Data, PWORD pwMsg_Offset, PUCHAR pucIE_Len, PUCHAR pucErr_Code, PCALLNUMINFO pCallNumInfo)
{
    int nNum_Len = 0;
    WORD wOffset = *(pwMsg_Offset);
    wOffset++;
    nNum_Len = *(pucMsg_Data + wOffset);  //得到信息单元的长度
    *(pucIE_Len) = nNum_Len;
    *(pwMsg_Offset) = wOffset;

    Spy_GetCallingNumInfo(pucMsg_Data + wOffset + 1, nNum_Len, pucErr_Code, pCallNumInfo);
}

//function end Spy_CallingNum_IEProcess



//function begin Spy_CallingSubAddr_IEProcess
void Spy_CallingSubAddr_IEProcess(PUCHAR pucMsg_Data, PWORD pwMsg_Offset, PUCHAR pucIE_Len, PUCHAR pucErr_Code, PCALLNUMINFO pCallNumInfo)
{
    int nSubAddr_Len = 0;
    WORD wOffset = *(pwMsg_Offset);
    wOffset++;
    nSubAddr_Len = *(pucMsg_Data + wOffset);  //得到信息单元的长度
    *(pucIE_Len) = nSubAddr_Len;
    *(pwMsg_Offset) = wOffset;

    Spy_GetCallingSubAddrInfo(pucMsg_Data + wOffset + 1, nSubAddr_Len, pucErr_Code, pCallNumInfo);
}

//function end Spy_CallingSubAddr_IEProcess



//function begin Spy_CalledNum_IEProcess
void Spy_CalledNum_IEProcess(PUCHAR pucMsg_Data, PWORD pwMsg_Offset, PUCHAR pucIE_Len, PUCHAR pucErr_Code, PCALLNUMINFO pCallNumInfo)
{
    int nNum_Len = 0;
    WORD wOffset = *(pwMsg_Offset);
    wOffset++;
    nNum_Len = *(pucMsg_Data + wOffset);  //得到信息单元的长度
    *(pucIE_Len) = nNum_Len;
    *(pwMsg_Offset) = wOffset;

    Spy_GetCalledNumInfo(pucMsg_Data + wOffset + 1, nNum_Len, pucErr_Code, pCallNumInfo);
}

//function end Spy_CalledNum_IEProcess


//fixed bug by JKS for 台湾创讯 2008.1.10
void Spy_CalledNum2_IEProcess(PUCHAR pucMsg_Data, PWORD pwMsg_Offset, PUCHAR pucIE_Len, PUCHAR pucErr_Code, PCALLNUMINFO pCallNumInfo)
{
    int nNum_Len = 0;
    WORD wOffset = *(pwMsg_Offset);
    wOffset++;
    nNum_Len = *(pucMsg_Data + wOffset);  //得到信息单元的长度
    *(pucIE_Len) = nNum_Len;
    *(pwMsg_Offset) = wOffset;

    Spy_GetCalledNumInfo2(pucMsg_Data + wOffset + 1, nNum_Len, pucErr_Code, pCallNumInfo);
}

//fixed bug by JKS for 台湾创讯 2008.1.10


//function begin Spy_CalledSubAddr_IEProcess
void Spy_CalledSubAddr_IEProcess(PUCHAR pucMsg_Data, PWORD pwMsg_Offset, PUCHAR pucIE_Len, PUCHAR pucErr_Code, PCALLNUMINFO pCallNumInfo)
{
    int nSubAddr_Len = 0;
    WORD wOffset = *(pwMsg_Offset);
    wOffset++;
    nSubAddr_Len = *(pucMsg_Data + wOffset);  //得到信息单元的长度
    *(pucIE_Len) = nSubAddr_Len;
    *(pwMsg_Offset) = wOffset;

    Spy_GetCalledSubAddrInfo(pucMsg_Data + wOffset + 1, nSubAddr_Len, pucErr_Code, pCallNumInfo);
}

//function end Spy_CalledSubAddr_IEProcess



//function begin Spy_Cause_IEProcess
void Spy_Cause_IEProcess(PUCHAR pucMsg_Data, PWORD pwMsg_Offset, PUCHAR pucIE_Len, PUCHAR pucErr_Code, PCAUSECODE pCauseCode)
{
    int nCause_Len;
    WORD wOffset = *(pwMsg_Offset);
    wOffset++;
    nCause_Len = *(pucMsg_Data + wOffset);  //得到信息单元的长度
    *(pucIE_Len) = nCause_Len;
    *(pwMsg_Offset) = wOffset;

    Spy_GetCauseInfo(pucMsg_Data + wOffset + 1, nCause_Len, pucErr_Code, pCauseCode);
}

//function end Spy_Cause_IEProcess



//function begin Spy_FromSlotMap
BYTE Spy_FromSlotMap(PUCHAR pucCH_Map, BYTE ucCH_Map_Len)
{
    BYTE CircuitNo = 0;
    BYTE ucOctet, ucTmp_Octet;

    for (BYTE i = 1; i <= ucCH_Map_Len; i++)
    {
        ucOctet = *(pucCH_Map + ucCH_Map_Len - i);

        if (ucOctet > 0)
        {
            for (BYTE n = 0; n < 8; n++)
            {
                ucTmp_Octet = (ucOctet >> n) & 0x01;

                if (ucTmp_Octet > 0)
                    break ;
                else
                    CircuitNo = CircuitNo + 1;
            }

            break ;
        }
        else
            CircuitNo = CircuitNo + 8;
    }

    return CircuitNo;
}

//function end Spy_FromSlotMap



//function begin Spy_GetCircuitNo
BYTE Spy_GetCircuitNo(BYTE ucSpyPcmNo,PCHANNELINFO pChannelInfo)
{
    PUCHAR pucCH_Map = pChannelInfo->ucNum_Map;
    BYTE ucCH_Map_Len = pChannelInfo->ucNum_Map_Len;

    BYTE CircuitNo;

    if (ucCH_Map_Len == 1)
        CircuitNo = *pucCH_Map;
    else
        CircuitNo = Spy_FromSlotMap(pucCH_Map, ucCH_Map_Len);

	//START Add by pgy for SC-4316 T1 trans E1 line spy(ISDN)
	if (SpyInfo.SpyIsdn.pSpyPCMInfo[ucSpyPcmNo]->bT1TransE1Line)
	{
		if (CircuitNo > 15 && CircuitNo < 31) CircuitNo++;
	}
	//End   Add by pgy for SC-4316 T1 trans E1 line spy(ISDN)
    return CircuitNo;
}

//function end Spy_GetCircuitNo



//function begin Spy_IsSetupIE
BOOL Spy_IsSetupIE(BYTE ucIE)
{
    switch (ucIE)
    {
    case SEND_COMP :
    case REPEAT_INDI :
    case BEARER :
    case CHANNEL_INDI :
    case PROGRESS_INDI :
    case NETWORK_SPEC :
    case DISPLAY :
    case KEYPAD :
    case SIGNAL :
    case CALLING_NUM :
    case CALLING_SUBADDR :
    case CALLED_NUM :
    case CALLED_SUBADDR :
    case REDIRECT_NUM :
    case NETWORK_SEL :
    case LOW_COMPATIBE :
    case HIGH_COMPATIBE :
    case USER_USER :

        //add by JK for 巴西朝华-修正不能通话的bug， begin
    case 0x4c :
    case 0x4d :
    case 0x1c :
    case 0x50 :
        //add by JK for 巴西朝华-修正不能通话的bug， end
    {
        return 0x01;
    }

    default :
    {
        return 0x00;
    }
    }
}

//function end Spy_IsSetupIE



//function begin Spy_IsResumeAckIE
BOOL Spy_IsResumeAckIE(BYTE ucIE)
{
    switch (ucIE)
    {
    case CHANNEL_INDI :
    case PROGRESS_INDI :
    case DISPLAY :
    case SIGNAL : return 0x01;
    default :  return 0x00;
    }
}

//function end Spy_IsResumeAckIE



//function begin Spy_IsAlertIE
BOOL Spy_IsAlertIE(BYTE ucIE)
{
    switch (ucIE)
    {
    case CHANNEL_INDI :
    case DISPLAY : return 0x01;
    default : return 0x00;
    }
}

//function end Spy_IsAlertIE



//function begin Spy_IsConnectIE
BOOL Spy_IsConnectIE(BYTE ucIE)
{
    switch (ucIE)
    {
    case BEARER :
    case CHANNEL_INDI :
    case PROGRESS_INDI :
    case DISPLAY :
    case DATE_TIME :
    case SIGNAL :
    case LOW_COMPATIBE :
    case HIGH_COMPATIBE :
    case 0x4c:  return 0x01;    //add by JK for 荷兰客户-Conn消息中包含0x4c内容, 2006-07-17
    default :  return 0x00;
    }
}

//function end Spy_IsConnectIE



//function begin Spy_IsDisconnectIE
BOOL Spy_IsDisconnectIE(BYTE ucIE)
{
    switch (ucIE)
    {
    case CAUSE :
    case PROGRESS_INDI :
    case DISPLAY :
    case SIGNAL :
    case SHIFT : return 0x01;
    default : return 0x00;
    }
}

//function end Spy_IsDisconnectIE



//function begin Spy_IsInfoIE
BOOL Spy_IsInfoIE(BYTE ucIE)
{
    switch (ucIE)
    {
    case SEND_COMP :
    case DISPLAY :
    case KEYPAD :
    case SIGNAL :
    case CALLED_NUM :
    case SHIFT : return 0x01;
    default :  return 0x00;
    }
}

//function end Spy_IsInfoIE



//function begin Spy_IsMsgCode
BOOL Spy_IsMsgCode(BYTE ucMsg)
{
    switch (ucMsg)
    {
    case ALERTING :
    case CALL_PROC :
    case PROGRESS :
    case SETUP :
    case CONNECT :
    case SETUP_ACK :
    case CONNECT_ACK :
    case USER_INFO :
    case SUSPEND_REJ :
    case RESUME_REJ :
    case HOLD :
    case SUSPEND :
    case RESUME :
    case HOLD_ACK :
    case SUSPEND_ACK :
    case RESUME_ACK :
    case HOLD_REJ :
    case RETRIEVE :
    case RETRIEVE_ACK :
    case RETRIEVE_REJ :
    case DISCONNECT :
    case RELEASE :
    case RELEASE_COM :
    case RESTART :
    case RESTART_ACK :
    case SEGMENT :
    case FACILITY :
    case REGISTER :
    case NOTIFY :
    case STATUS_ENQ :
    case CONGEST_CTRL :
    case INFORMATION :
    case STATUS : return 0x01;
    default : return 0x00;
    }
}

//function end Spy_IsMsgCode



//function begin Spy_Setup_MsgProcess
BYTE Spy_Setup_MsgProcess(PUCHAR pucMsg_Data, WORD wMsg_Len, PWORD pwMsg_Offset, PCALLNUMINFO pCallNumInfo, PCHANNELINFO pChannelInfo)
{
    BYTE ucTmp_IE_Type = 0,
                         ucTmp_IE_Len = 0,
                                        *pucTmp_IE;

    WORD wTmp_Msg_Offset = 0;
    BYTE RET_VAL = SUCCEED,
                   ucExist_Bearer = 0x00;

    wTmp_Msg_Offset = *pwMsg_Offset;

    // add for fixed Spy-System by JK Shi, 2005.04.28"
    BOOL bIECH = FALSE;
    // add for fixed Spy-System by JK Shi, 2005.04.28"

    while (wTmp_Msg_Offset < wMsg_Len - 1)
    {
        wTmp_Msg_Offset++;
        pucTmp_IE = pucMsg_Data + wTmp_Msg_Offset;
        ucTmp_IE_Type = *pucTmp_IE; //得到信息单元的类型

        switch (ucTmp_IE_Type)
        {
        case SEND_COMP :
        {
            pCallNumInfo->ucSend_Complete = NUM_SEND_COMP;
            ucTmp_IE_Len = 0;
            break;
        }

        case CHANNEL_INDI :
        {
            // add for fixed Spy-System by JK Shi, 2005.04.28"
            bIECH = TRUE;
            // add for fixed Spy-System by JK Shi, 2005.04.28"

            Spy_Channel_IEProcess(pucMsg_Data, &wTmp_Msg_Offset, &ucTmp_IE_Len, &RET_VAL, pChannelInfo);
            break;
        }

        case CALLING_NUM :
        {
            Spy_CallingNum_IEProcess(pucMsg_Data, &wTmp_Msg_Offset, &ucTmp_IE_Len, &RET_VAL, pCallNumInfo);
            break;
        }

        case CALLING_SUBADDR :
        {
            Spy_CallingSubAddr_IEProcess(pucMsg_Data, &wTmp_Msg_Offset, &ucTmp_IE_Len, &RET_VAL, pCallNumInfo);
            break;
        }

        case CALLED_NUM :
        {
            Spy_CalledNum_IEProcess(pucMsg_Data, &wTmp_Msg_Offset, &ucTmp_IE_Len, &RET_VAL, pCallNumInfo);
            break;
        }

        case CALLED_SUBADDR :
        {
            Spy_CalledSubAddr_IEProcess(pucMsg_Data, &wTmp_Msg_Offset, &ucTmp_IE_Len, &RET_VAL, pCallNumInfo);
            break;
        }

        case BEARER :
        {
            ucExist_Bearer = 0x01;
            wTmp_Msg_Offset++;
            ucTmp_IE_Len = *(pucMsg_Data + wTmp_Msg_Offset);
            break;
        }

		//add by JKS for sc-2008, begin
        case KEYPAD:
        {
            Spy_CalledNum2_IEProcess(pucMsg_Data, &wTmp_Msg_Offset, &ucTmp_IE_Len, &RET_VAL, pCallNumInfo);
            break;
        }
		//add by JKS for sc-2008, end

        default :
        {
            //if (Spy_IsSetupIE(ucTmp_IE_Type) || SpyInfo.nISDNProtocolType == 1)	//SC-3367 cornet
            {
                if (ucTmp_IE_Type > 0x7f)
                    ucTmp_IE_Len = 0;
                else
                {
                    wTmp_Msg_Offset++;
                    ucTmp_IE_Len = *(pucMsg_Data + wTmp_Msg_Offset);
                }

                RET_VAL = UNKNOW_PROC;
            }
			//	else
			//		return UNRECOG_ELEMENT;
        }
        }

        wTmp_Msg_Offset += ucTmp_IE_Len;
    }

    *(pwMsg_Offset) = wTmp_Msg_Offset;

    // add  for fixed Spy-System by JK Shi, 2005.04.28"

    if (bIECH == FALSE)
        pChannelInfo->ucSpyPend_Ch = 0x51;

    // add  for fixed Spy-System by JK Shi, 2005.04.28"

    if (ucExist_Bearer)
        return RET_VAL;
    else
        return MISSING_MUST;
}

//function end Spy_Setup_MsgProcess



//function begin Spy_ResumeAck_MsgProcess
BYTE Spy_ResumeAck_MsgProcess(PUCHAR pucMsg_Data, WORD wMsg_Len, PWORD pwMsg_Offset, PCHANNELINFO pChannelInfo)
{
    BYTE ucTmp_IE_Type = 0,
                         ucTmp_IE_Len = 0,
                                        *pucTmp_IE;
    WORD wTmp_Msg_Offset = 0;
    BYTE RET_VAL = SUCCEED;

    wTmp_Msg_Offset = *pwMsg_Offset;

    while (wTmp_Msg_Offset < wMsg_Len - 1)
    {
        wTmp_Msg_Offset++;
        pucTmp_IE = pucMsg_Data + wTmp_Msg_Offset;
        ucTmp_IE_Type = *pucTmp_IE; //得到信息单元的类型

        switch (ucTmp_IE_Type)
        {
        case CHANNEL_INDI :
        {
            Spy_Channel_IEProcess(pucMsg_Data, &wTmp_Msg_Offset, &ucTmp_IE_Len, &RET_VAL, pChannelInfo);
            break;
        }

        default :
        {
            //if (Spy_IsResumeAckIE(ucTmp_IE_Type) || SpyInfo.nISDNProtocolType == 1)	//SC-3367
            {
                if (ucTmp_IE_Type > 0x7f)
                    ucTmp_IE_Len = 0;
                else
                {
                    wTmp_Msg_Offset++;
                    ucTmp_IE_Len = *(pucMsg_Data + wTmp_Msg_Offset);
                }

                RET_VAL = UNKNOW_PROC;
            }
				//else
				//	return UNRECOG_ELEMENT;
        }
        }

        wTmp_Msg_Offset += ucTmp_IE_Len;
    }

    *(pwMsg_Offset) = wTmp_Msg_Offset;

    return RET_VAL;
}

//function end Spy_ResumeAck_MsgProcess



//function begin Spy_Alert_MsgProcess
BYTE Spy_Alert_MsgProcess(PUCHAR pucMsg_Data, WORD wMsg_Len, PWORD pwMsg_Offset, PCHANNELINFO pChannelInfo)
{
    BYTE ucTmp_IE_Type = 0,
                         ucTmp_IE_Len = 0,
                                        *pucTmp_IE;
    WORD wTmp_Msg_Offset = 0;
    BYTE RET_VAL = SUCCEED;

    wTmp_Msg_Offset = *pwMsg_Offset;

    while (wTmp_Msg_Offset < wMsg_Len - 1)
    {
        wTmp_Msg_Offset++;
        pucTmp_IE = pucMsg_Data + wTmp_Msg_Offset;
        ucTmp_IE_Type = *pucTmp_IE; //得到信息单元的类型

        switch (ucTmp_IE_Type)
        {
        case CHANNEL_INDI :
        {
            Spy_Channel_IEProcess(pucMsg_Data, &wTmp_Msg_Offset, &ucTmp_IE_Len, &RET_VAL, pChannelInfo);
            break;
        }

        //add for 深圳软银-01消息包含1e信息 by JK, 2008-04-08;
        case 0x1e:
        {
            Spy_Prog_IEProcess(pucMsg_Data, &wTmp_Msg_Offset, &ucTmp_IE_Len, &RET_VAL);
            break;
        }

        //add for 深圳软银-01消息包含1e信息 by JK, 2008-04-08;
        default :
        {
            //if (Spy_IsAlertIE(ucTmp_IE_Type) || SpyInfo.nISDNProtocolType == 1)	//SC-3367
            {
                if (ucTmp_IE_Type > 0x7f)
                    ucTmp_IE_Len = 0;
                else
                {
                    wTmp_Msg_Offset++;
                    ucTmp_IE_Len = *(pucMsg_Data + wTmp_Msg_Offset);
                }

                RET_VAL = UNKNOW_PROC;
            }
				//else
				//	return UNRECOG_ELEMENT;
        }
        }

        wTmp_Msg_Offset += ucTmp_IE_Len;
    }

    *(pwMsg_Offset) = wTmp_Msg_Offset;

    return RET_VAL;
}

//function end Spy_Alert_MsgProcess



//function begin Spy_Connect_MsgProcess
BYTE Spy_Connect_MsgProcess(PUCHAR pucMsg_Data, WORD wMsg_Len, PWORD pwMsg_Offset, PCHANNELINFO pChannelInfo, PCALLNUMINFO pCallNumInfo)
{
    BYTE ucTmp_IE_Type = 0,
                         ucTmp_IE_Len = 0,
                                        *pucTmp_IE;
    WORD wTmp_Msg_Offset = 0;
    BYTE RET_VAL = SUCCEED;
	int  i;
	BYTE	*pucIE_Data;

    wTmp_Msg_Offset = *pwMsg_Offset;

    while (wTmp_Msg_Offset < wMsg_Len - 1)
    {
        wTmp_Msg_Offset++;
        pucTmp_IE = pucMsg_Data + wTmp_Msg_Offset;
        ucTmp_IE_Type = *pucTmp_IE; //得到信息单元的类型

        switch (ucTmp_IE_Type)
        {
        case CHANNEL_INDI :
        {
            Spy_Channel_IEProcess(pucMsg_Data, &wTmp_Msg_Offset, &ucTmp_IE_Len, &RET_VAL, pChannelInfo);
            break;
        }
		case 0x1c:
			{
				wTmp_Msg_Offset++;
				ucTmp_IE_Len=*(pucMsg_Data+wTmp_Msg_Offset);
				break;
			}
		case 0x4c: //
			{
				wTmp_Msg_Offset++;
				ucTmp_IE_Len=*(pucMsg_Data+wTmp_Msg_Offset);

				pucIE_Data = pucMsg_Data+wTmp_Msg_Offset+1;
				i = 0;
				/* To follow Q.931 (4.5.1), we must search for start of octet 4 by
				   walking through all bytes until one with ext bit (8) set to 1 */
				do {
					;
				} while(!(pucIE_Data[i++]& 0x80));

				memcpy(pCallNumInfo->ucConnect_Num, pucIE_Data+i, ucTmp_IE_Len-i);				
				pCallNumInfo->ucConnect_Len = ucTmp_IE_Len-i;
				pCallNumInfo->ucConnect_Num[pCallNumInfo->ucConnect_Len] = '\0';
				break;
			}

        default :
        {
            //if (Spy_IsConnectIE(ucTmp_IE_Type) || SpyInfo.nISDNProtocolType == 1)	//SC-3367
            {
                if (ucTmp_IE_Type > 0x7f)
                    ucTmp_IE_Len = 0;
                else
                {
                    wTmp_Msg_Offset++;
                    ucTmp_IE_Len = *(pucMsg_Data + wTmp_Msg_Offset);
                }

                RET_VAL = UNKNOW_PROC;
            }
				//else
				//	return UNRECOG_ELEMENT;
        }
        }

        wTmp_Msg_Offset += ucTmp_IE_Len;
    }

    *(pwMsg_Offset) = wTmp_Msg_Offset;

    return RET_VAL;
}

//function end Spy_Connect_MsgProcess



//function begin Spy_Disconnect_MsgProcess
BYTE Spy_Disconnect_MsgProcess(PUCHAR pucMsg_Data, WORD wMsg_Len, PWORD pwMsg_Offset, PCAUSECODE pCauseCode)
{
    BYTE ucTmp_IE_Type = 0,
                         ucTmp_IE_Len = 0,
                                        *pucTmp_IE;
    WORD wTmp_Msg_Offset = 0;
    BYTE RET_VAL = SUCCEED;

    wTmp_Msg_Offset = *pwMsg_Offset;

    while (wTmp_Msg_Offset < wMsg_Len - 1)
    {
        wTmp_Msg_Offset++;
        pucTmp_IE = pucMsg_Data + wTmp_Msg_Offset;
        ucTmp_IE_Type = *pucTmp_IE; //得到信息单元的类型

        switch (ucTmp_IE_Type)
        {
        case CAUSE :
        {
            Spy_Cause_IEProcess(pucMsg_Data, &wTmp_Msg_Offset, &ucTmp_IE_Len, &RET_VAL, pCauseCode);
            break;
        }

        default :
        {
            //if (Spy_IsDisconnectIE(ucTmp_IE_Type)|| SpyInfo.nISDNProtocolType == 1)
            {
                if (ucTmp_IE_Type > 0x7f)
                    ucTmp_IE_Len = 0;
                else
                {
                    wTmp_Msg_Offset++;
                    ucTmp_IE_Len = *(pucMsg_Data + wTmp_Msg_Offset);
                }

                RET_VAL = UNKNOW_PROC;
            }
				//else
				//	return UNRECOG_ELEMENT;
        }
        }

        wTmp_Msg_Offset += ucTmp_IE_Len;
    }

    *(pwMsg_Offset) = wTmp_Msg_Offset;

    return RET_VAL;
}

//function end Spy_Disconnect_MsgProcess



//function begin Spy_Information_MsgProcess
BYTE Spy_Information_MsgProcess(PUCHAR pucMsg_Data, WORD wMsg_Len, PWORD pwMsg_Offset, PCALLNUMINFO pCallNumInfo, PCHANNELINFO pChannelInfo)
{
    BYTE ucTmp_IE_Type = 0,
                         ucTmp_IE_Len = 0,
                                        *pucTmp_IE;
    WORD wTmp_Msg_Offset = 0;
    BYTE RET_VAL = SUCCEED;

    wTmp_Msg_Offset = *pwMsg_Offset;

    while (wTmp_Msg_Offset < wMsg_Len - 1)
    {
        wTmp_Msg_Offset++;
        pucTmp_IE = pucMsg_Data + wTmp_Msg_Offset;
        ucTmp_IE_Type = *pucTmp_IE; //得到信息单元的类型

        switch (ucTmp_IE_Type)
        {
        case SEND_COMP :
        {
            pCallNumInfo->ucSend_Complete = NUM_SEND_COMP;
            ucTmp_IE_Len = 0;
            break;
        }

        case CALLED_NUM :
        {
            Spy_CalledNum_IEProcess(pucMsg_Data, &wTmp_Msg_Offset, &ucTmp_IE_Len, &RET_VAL, pCallNumInfo);
            break;
        }

        //fixed bug by JKS for 台湾创讯 2008.1.10
        case KEYPAD:
        {
            Spy_CalledNum2_IEProcess(pucMsg_Data, &wTmp_Msg_Offset, &ucTmp_IE_Len, &RET_VAL, pCallNumInfo);
            break;
        }

        //fixed bug by JKS for 台湾创讯 2008.1.10

        default :
        {
            //if (Spy_IsInfoIE(ucTmp_IE_Type) || SpyInfo.nISDNProtocolType == 1)	//SC-3367
            {
                if (ucTmp_IE_Type > 0x7f)
                    ucTmp_IE_Len = 0;
                else
                {
                    wTmp_Msg_Offset++;
                    ucTmp_IE_Len = *(pucMsg_Data + wTmp_Msg_Offset);
                }

                RET_VAL = UNKNOW_PROC;
            }
				//else
				//	return UNRECOG_ELEMENT;
        }
        }

        wTmp_Msg_Offset += ucTmp_IE_Len;
    }

    *(pwMsg_Offset) = wTmp_Msg_Offset;

    return RET_VAL;
}

//function end Spy_Information_MsgProcess



void Spy_SetErrorCode(PERRORCODE pDestErrorCode, PERRORCODE pSrcErrorCode)
{
    if (pSrcErrorCode->ucErrorCode_Used)
    {
        BYTE nSize;
        nSize = sizeof(ERRORCODE);
        memcpy(pDestErrorCode, pSrcErrorCode, nSize);
    }
}

//function end Spy_SetErrorCode



//function begin Spy_SetCauseCode
void Spy_SetCauseCode(PCAUSECODE pDestCauseCode, PCAUSECODE pSrcCauseCode)
{
    if (pSrcCauseCode->ucCauseCode_Used)
    {
        BYTE nSize;
        nSize = sizeof(CAUSECODE);
        memcpy(pDestCauseCode, pSrcCauseCode, nSize);
    }
}

//function end Spy_SetCauseCode



//function begin Spy_SetCallStatus
void Spy_SetCallStatus(PCALLSTATUS pDestCallStatus, PCALLSTATUS pSrcCallStatus)
{
    if (pSrcCallStatus->ucCall_Status)
    {
        BYTE nSize;
        nSize = sizeof(CALLSTATUS);
        memcpy(pDestCallStatus, pSrcCallStatus, nSize);
    }
}

//function end Spy_SetCallStatus



//function begin Spy_SetChannelInfo
void Spy_SetChannelInfo(PCHANNELINFO pDestChannelInfo, PCHANNELINFO pSrcChannelInfo)
{
    if ((pSrcChannelInfo->ucChannel_Used) && (CH_EXCLUSIVE != pSrcChannelInfo->ucExclusive))
    {
        BYTE nSize;
        nSize = sizeof(CHANNELINFO);
        memcpy(pDestChannelInfo, pSrcChannelInfo, nSize);
    }
}

//function end Spy_SetChannelInfo



//function begin Spy_SetCallNumInfo
void Spy_SetCallNumInfo(PCALLNUMINFO pDestCallNumInfo, PCALLNUMINFO pSrcCallNumInfo)
{
    if (pSrcCallNumInfo->ucCallNum_Used)
    {
        int nCount = 0;
        BYTE ucCalledNumLen = 0,
                              ucCalledSubAddrLen = 0,
                                                   ucCallingNumLen = 0,
                                                                     ucCallingSubAddrLen = 0;

        ucCalledNumLen = pSrcCallNumInfo->ucCalled_Num_Len;
        ucCalledSubAddrLen = pSrcCallNumInfo->ucCalled_SubAddr_Len;
        ucCallingNumLen = pSrcCallNumInfo->ucCalling_Num_Len;
        ucCallingSubAddrLen = pSrcCallNumInfo->ucCalling_SubAddr_Len;

        if (ucCalledNumLen)
        {
            BYTE i;
            i = pDestCallNumInfo->ucCalled_Num_Len;
            nCount = 0;

            while ((i < MAX_NUM_LENGTH - 1) && (nCount < ucCalledNumLen))
            {
                pDestCallNumInfo->ucCalled_Num[i] = pSrcCallNumInfo->ucCalled_Num[nCount];
                nCount++;
                i++;
            }

            pDestCallNumInfo->ucCalled_Num_Len = i;
        }

        if (ucCalledSubAddrLen)
        {
            for (nCount = 0; nCount < ucCalledSubAddrLen; nCount++)
                pDestCallNumInfo->ucCalled_SubAddr[nCount] = pSrcCallNumInfo->ucCalled_SubAddr[nCount];

            pDestCallNumInfo->ucCalled_SubAddr_Len = ucCalledSubAddrLen;
        }

        if (ucCallingNumLen)
        {
            for (nCount = 0; nCount < ucCallingNumLen; nCount++)
                pDestCallNumInfo->ucCalling_Num[nCount] = pSrcCallNumInfo->ucCalling_Num[nCount];

            pDestCallNumInfo->ucCalling_Num_Len = ucCallingNumLen;
        }

        if (ucCallingSubAddrLen)
        {
            for (nCount = 0; nCount < ucCallingSubAddrLen; nCount++)
                pDestCallNumInfo->ucCalling_SubAddr[nCount] = pSrcCallNumInfo->ucCalling_SubAddr[nCount];

            pDestCallNumInfo->ucCalling_SubAddr_Len = ucCallingSubAddrLen;
        }

        if (pSrcCallNumInfo->ucSend_Complete)
            pDestCallNumInfo->ucSend_Complete = pSrcCallNumInfo->ucSend_Complete;

        pDestCallNumInfo->ucCallNum_Used = CALLNUM_USING;
    }
}

//function end Spy_SetCallNumInfo



//function begin Spy_SetCallRefInfo
void Spy_SetCallRefInfo(PCALLREFINFO pDestCallRefInfo, PCALLREFINFO pSrcCallRefInfo)
{
    if ((pSrcCallRefInfo->ucCallRef_Used) &&
            (pSrcCallRefInfo->ucCallRef_Value != pDestCallRefInfo->ucCallRef_Value) &&
            (pSrcCallRefInfo->ucCallRef_Flag != pDestCallRefInfo->ucCallRef_Flag))
    {
        BYTE nSize;
        nSize = sizeof(CALLREFINFO);
        memcpy(pDestCallRefInfo, pSrcCallRefInfo, nSize);
    }
}

//function end Spy_SetCallRefInfo

//function begin SpyIsdnInitLinker
void SpyIsdnInitLinker(BYTE nLinkerNo)
{

    BYTE i = 0, j = 0;

    for (i = 0; i < nLinkerNo;i++)
    {
        for (j = 0; j < MAX_LINKER_NUM;j++)
            pLinker[i][j] = (PLINKER)GlobalAlloc(GPTR, sizeof(LINKER));
    }

    gMaxLinkerNum = nLinkerNo;

    return ;
}

//function end SpyIsdnInitLinker



//function begin SpyIsdnCloseLinker
void SpyIsdnCloseLinker(BYTE nLinkerNo)
{
    BYTE i = 0, j = 0, n = 0;
    i = nLinkerNo;

    if (nLinkerNo % 2)
        j = nLinkerNo - 1;
    else
        j = nLinkerNo + 1;

    for (n = 0; n < MAX_LINKER_NUM;n++)
    {
        if (pLinker[i][n])
            GlobalFree(pLinker[i][n]);

        if (pLinker[j][n])
            GlobalFree(pLinker[j][n]);
    }

    return ;
}

//function end SpyIsdnCloseLinker


//function begin SpyIsdnCloseAllLinker
void SpyIsdnCloseAllLinker(void)
{
    BYTE i = 0, j = 0;

    for (i = 0; i < gMaxLinkerNum;i++)
    {
        for (j = 0; j < MAX_LINKER_NUM;j++)
        {
            if (pLinker[i][j])
            {
                GlobalFree(pLinker[i][j]);
                pLinker[i][j] = NULL;
            }
        }
    }

    return ;
}

//function end SpyIsdnCloseAllLinker


void SpyIsdnUpdataState(LINKER	*pTmp_Linker, BYTE ucMsg_Direct, UCHAR ucCircuit_No, UCHAR ucMsg_Type, UCHAR ucCall_Status)
{
	DWORD dw;
	int	pcm_cic;
	int	st;
	PCH_INFO pCh;
	LINKER *pLink;

	if (ucCircuit_No == INIT_CR_CIRCUIT) return;

	PSPYPCMINFO spypcm = SpyInfo.SpyIsdn.pSpyPCMInfo[ucMsg_Direct/2];
	BOOL bUseT1 = HwGetCardType(PcmInfo[spypcm->SingleSpyPcmInfo[0].ucLocalPcmNo].nBId);
	if (bUseT1) {
		if (ucCircuit_No>0 && ucCircuit_No<25) pcm_cic = ucCircuit_No -1; //1..24
		else return;
	}
	else {
		if (ucCircuit_No>16 && ucCircuit_No<32) pcm_cic = ucCircuit_No-2;//17..31
		else if (ucCircuit_No>0 && ucCircuit_No<16) pcm_cic = ucCircuit_No-1;//1..15
		else return;
	}

	int i;
	int j = spypcm->nSpyIsdnId * 2;

	for(i=0; i<MAX_LINKER_NUM; i++)
	{
		pLink = pLinker[j][i];
		if(pLink->ucLinker_Used)
		{
			if(pLink->CallRefInfo.ucCircuit_No == ucCircuit_No && pLink != pTmp_Linker)
			{
				if (DbgLog.nSpyIsdnLogEnable) SpyPrintDebugToFile(ucMsg_Direct, ucCircuit_No, ucMsg_Type, 252);	//-4 to 252
				Spy_Reset_One_Linker(pLink);
			}
		}

		pLink = pLinker[j+1][i];
		if(pLink->ucLinker_Used)
		{
			if(pLink->CallRefInfo.ucCircuit_No == ucCircuit_No && pLink != pTmp_Linker)
			{
				if (DbgLog.nSpyIsdnLogEnable) SpyPrintDebugToFile(ucMsg_Direct, ucCircuit_No, ucMsg_Type, 251);	//-5 to 251
				Spy_Reset_One_Linker(pLink);
			}
		}
	}
	//added by wanghui for spy_isdn getnotime about DS-4750
    pCh = spypcm->SpyCICInfo[pcm_cic].pCh[0];
	pCh->BargeInOp.bIsNoSound=FALSE;
	pCh->BargeInOp.dwNoSoundCnt=0L;
    pCh = spypcm->SpyCICInfo[pcm_cic].pCh[1];
	pCh->BargeInOp.bIsNoSound=FALSE;
	pCh->BargeInOp.dwNoSoundCnt=0L;
	//end

	switch(ucCall_Status) 
	{
	case S_CALL_INITIATED:
		st = S_SPY_RCVPHONUM;
		break;

	case S_CALL_ALERTING:
		st = S_SPY_RINGING;
		break;

	case S_CALL_ACTIVE:
		pCh = spypcm->SpyCICInfo[pcm_cic].pCh[0];
		if(pCh->bSpyEnableRxDtmfOp)
		{
			if(!pCh->ucAlwaysRxDtmf)EnableRxDtmf(pCh,TRUE);
			pCh->bSpyEnableRxDtmfOp = FALSE;
		}
		pCh = spypcm->SpyCICInfo[pcm_cic].pCh[1];
		if(pCh->bSpyEnableRxDtmfOp)
		{
			if(!pCh->ucAlwaysRxDtmf)EnableRxDtmf(pCh,TRUE);
			pCh->bSpyEnableRxDtmfOp = FALSE;
		}
		st = S_SPY_TALKING;
		break;

	default:
		pCh = spypcm->SpyCICInfo[pcm_cic].pCh[0];
		if(!pCh->bSpyEnableRxDtmfOp)
		{
			ClearRxDtmfBuf(pCh); 
			if(!pCh->ucAlwaysRxDtmf)EnableRxDtmf(pCh,FALSE);
			pCh->bSpyEnableRxDtmfOp = TRUE;
		}
		pCh = spypcm->SpyCICInfo[pcm_cic].pCh[1];
		if(!pCh->bSpyEnableRxDtmfOp)
		{
			ClearRxDtmfBuf(pCh); 
			if(!pCh->ucAlwaysRxDtmf)EnableRxDtmf(pCh,FALSE);
			pCh->bSpyEnableRxDtmfOp = TRUE;
		}
		st = S_SPY_STANDBY;
		break;
	}

#if 1			
	if (spypcm->SpyCICInfo[pcm_cic].nCicState != st)
	{
		if (NO_EVENT != nEventWorkMode) {
			dw = spypcm->SpyCICInfo[pcm_cic].nCicState;
			dw<<=16;
			dw |= st;
					
			spypcm->SpyCICInfo[pcm_cic].nCicState = st;
			if (EventFilter(E_CHG_SpyState, spypcm->SpyCICInfo[pcm_cic].nAppSpyCIC, dw) < 0)
			{
				;
			}

			if (DbgLog.nSpyIsdnLogEnable) SpyPrintDebugToFile(ucMsg_Direct, ucCircuit_No, ucMsg_Type, ucCall_Status);
		}
	}
#endif
}

void SpyIsdnUpdataHangupInfo(LINKER	*pTmp_Linker, BYTE ucMsg_Direct, UCHAR ucCircuit_No, DWORD dwHangupInfo)
{
	DWORD dw;
	int	pcm_cic;

	if (ucCircuit_No == INIT_CR_CIRCUIT) return;

	PSPYPCMINFO spypcm = SpyInfo.SpyIsdn.pSpyPCMInfo[ucMsg_Direct/2];
	BOOL bUseT1 = HwGetCardType(PcmInfo[spypcm->SingleSpyPcmInfo[0].ucLocalPcmNo].nBId);
	if (bUseT1) 
	{
		if (ucCircuit_No>0 && ucCircuit_No<25) pcm_cic = ucCircuit_No -1; //1..24
		else return;
	}
	else 
	{
		if (ucCircuit_No>16 && ucCircuit_No<32) pcm_cic = ucCircuit_No-2;//17..31
		else if (ucCircuit_No>0 && ucCircuit_No<16) pcm_cic = ucCircuit_No-1;//1..15
		else return;
	}

	if (NO_EVENT != nEventWorkMode) 
	{
		dw = dwHangupInfo;
		spypcm->SpyCICInfo[pcm_cic].dwHangupInfo=dwHangupInfo;	//record hangup info for api
		if (EventFilter(E_CHG_SpyHangupInfo, spypcm->SpyCICInfo[pcm_cic].nAppSpyCIC, dw) < 0)
		{
			;
		}
	}
}


//function begin SpyIsdnAnalyseMsg
BYTE SpyIsdnAnalyseMsg(BYTE ucMsg_Direct, PUCHAR pucMsg_Data, WORD wMsg_Len, PLINKER pOutLinker/*unreferenced_parameter*/)
{
    BYTE ucErr_Code = INIT_EC_NULL,
                      ucMsg_Type = INIT_RESVERD_MSG;
    WORD wMsg_Offset = INIT_OFFSET;

    LINKER   *pTmp_Linker;
    CALLREFINFO  tmp_CallRefInfo;

    PCALLREFINFO pCallRefInfo;
    PCALLNUMINFO pCallNumInfo;
    PCHANNELINFO pChannelInfo;
    PCALLSTATUS  pCallStatus;
    PERRORCODE  pErrorCode;
    PCAUSECODE  pCauseCode;
	DWORD	dwHangupInfo=-1;
	//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	/*
	if (bSpyPrtFile)
	{
        SpyPrintMsgToFile(ucMsg_Direct, pucMsg_Data, wMsg_Len);
	}
    //add by JK Shi for 增强监控需要, end
	*/
	//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	if (DbgLog.nSpyIsdnLogEnable)//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		IsdnSpyPrintMsg(ucMsg_Direct, pucMsg_Data, wMsg_Len,NULL,FALSE);//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    ucErr_Code = Spy_ChkMsgFmt(pucMsg_Data, wMsg_Len);
	if (SUCCEED != ucErr_Code)
	{
		if (DbgLog.nSpyIsdnLogEnable) SpyPrintDebugToFile(ucMsg_Direct, -1, -1, 255);	//-1 to 255
		return ucErr_Code;
	}
	
	Spy_Reset_CallRef(&tmp_CallRefInfo);

	//得到当前的呼叫参考值
	Spy_GetCurrentMsgCR(pucMsg_Data, &ucErr_Code, &tmp_CallRefInfo);
	if (SUCCEED != ucErr_Code)
	{
		if (DbgLog.nSpyIsdnLogEnable) SpyPrintDebugToFile(ucMsg_Direct, -1, -1, 254);	//-2 to 254
		return ucErr_Code;
	}
	
	wMsg_Offset = 2 + tmp_CallRefInfo.ucCallRef_Len;
	ucMsg_Type=*(pucMsg_Data+wMsg_Offset);			//得到消息类型

	ucErr_Code=Spy_IsProcessingCR(ucMsg_Direct, &tmp_CallRefInfo, &pTmp_Linker, ucMsg_Type);

    if (pTmp_Linker)
    {
		pCallRefInfo = &pTmp_Linker->CallRefInfo;
		pCallNumInfo = &pTmp_Linker->CallNumInfo;
		pChannelInfo = &pTmp_Linker->ChannelInfo;
		pCallStatus = &pTmp_Linker->CallStatus;
		pErrorCode = &pTmp_Linker->ErrorCode;
		pCauseCode = &pTmp_Linker->CauseCode;

		pTmp_Linker->ucMsg_Direct = ucMsg_Direct;
	}
	else {
		if (DbgLog.nSpyIsdnLogEnable) SpyPrintDebugToFile(ucMsg_Direct, -1, ucMsg_Type, 253);	//-3 to 253
		return ucErr_Code;
	}

	switch (ucMsg_Type)
	{
	case SETUP :
		Spy_Reset_One_Linker(pTmp_Linker);
		ucErr_Code=Spy_Setup_MsgProcess(pucMsg_Data, wMsg_Len, &wMsg_Offset, pCallNumInfo, pChannelInfo);

		if ( (SUCCEED==ucErr_Code) || (UNKNOW_PROC==ucErr_Code) )
		{
			pCallStatus->ucCall_Status =S_CALL_INITIATED;
			pCallStatus->wCall_Timer=TIMER_INITIATED;
			pCallStatus->ucCallStatus_Used=CALLSTATUS_USING;
		}

		pErrorCode->ucError_Code=ucErr_Code;

		pErrorCode->ucErrorCode_Used=ERRORCODE_USING;
		pTmp_Linker->ucLinker_Used=LINKER_USING;
		pTmp_Linker->ucMsg_Type=ucMsg_Type;		
		memcpy(&pTmp_Linker->CallRefInfo, &tmp_CallRefInfo, sizeof(CALLREFINFO));			
		if (pChannelInfo->ucExclusive == CH_EXCLUSIVE)
		{
			pCallRefInfo->ucCircuit_No=Spy_GetCircuitNo(ucMsg_Direct/2,pChannelInfo);
			SpyIsdnUpdataState(pTmp_Linker, ucMsg_Direct, pCallRefInfo->ucCircuit_No, pTmp_Linker->ucMsg_Type, pCallStatus->ucCall_Status);
		}
		break;


	case RESUME_ACK:
		Spy_Reset_One_Linker(pTmp_Linker);
		ucErr_Code=Spy_ResumeAck_MsgProcess(pucMsg_Data, wMsg_Len, &wMsg_Offset, pChannelInfo);

		if ( (SUCCEED==ucErr_Code) || (UNKNOW_PROC==ucErr_Code) )
		{
			pCallStatus->ucCall_Status =S_CALL_INITIATED;
			pCallStatus->wCall_Timer=TIMER_INITIATED;
			pCallStatus->ucCallStatus_Used=CALLSTATUS_USING;							
		}

		pErrorCode->ucError_Code=ucErr_Code;

		pErrorCode->ucErrorCode_Used=ERRORCODE_USING;
		pTmp_Linker->ucLinker_Used=LINKER_USING;
		pTmp_Linker->ucMsg_Type=ucMsg_Type;
		memcpy(&pTmp_Linker->CallRefInfo, &tmp_CallRefInfo, sizeof(CALLREFINFO));
		pTmp_Linker->CallRefInfo.ucCircuit_No=Spy_GetCircuitNo(ucMsg_Direct/2,pChannelInfo);			
		break;

		// add for fixed Spy-System by JK Shi, 2005.04.28"
	case SETUP_ACK:
		{
			ucErr_Code=Spy_Alert_MsgProcess(pucMsg_Data, wMsg_Len, &wMsg_Offset, pChannelInfo);
			//add by JK Shi for 增强监控需要, begin
			//if ( (SUCCEED==ucErr_Code) || (UNKNOW_PROC==ucErr_Code) )
			//add by JK Shi for 增强监控需要, end
			{
				pCallStatus->ucCall_Status =S_CALL_INITIATED;
				pCallStatus->wCall_Timer=TIMER_INITIATED;
				pCallStatus->ucCallStatus_Used=CALLSTATUS_USING;							
			}

			pErrorCode->ucError_Code=ucErr_Code;
			pErrorCode->ucErrorCode_Used=ERRORCODE_USING;
			pTmp_Linker->ucLinker_Used=LINKER_USING;
			pTmp_Linker->ucMsg_Type=ucMsg_Type;						
			pCallRefInfo->ucCircuit_No=Spy_GetCircuitNo(ucMsg_Direct/2,pChannelInfo);
			SpyIsdnUpdataState(pTmp_Linker, ucMsg_Direct, pCallRefInfo->ucCircuit_No, pTmp_Linker->ucMsg_Type, pCallStatus->ucCall_Status);
			break;
		}

		// add for fixed Spy-System by JK Shi, 2005.04.28"

		//add by JK Shi for 增强监控需要, begin
	case CALL_PROC:
		//add by JK Shi for 增强监控需要, end
	case ALERTING :
		if (pCallStatus->ucCall_Status != S_CALL_ACTIVE)
		{
			ucErr_Code=Spy_Alert_MsgProcess(pucMsg_Data, wMsg_Len, &wMsg_Offset, pChannelInfo);
			//add by JK Shi for 增强监控需要, begin
			//if ( (SUCCEED==ucErr_Code) || (UNKNOW_PROC==ucErr_Code) )
			//add by JK Shi for 增强监控需要, end
			{
				pCallStatus->ucCall_Status =S_CALL_ALERTING;
				pCallStatus->wCall_Timer=TIMER_ALERTING;
				pCallStatus->ucCallStatus_Used=CALLSTATUS_USING;							
			}

			pErrorCode->ucError_Code=ucErr_Code;
			pErrorCode->ucErrorCode_Used=ERRORCODE_USING;
			pTmp_Linker->ucLinker_Used=LINKER_USING;
			pTmp_Linker->ucMsg_Type=ucMsg_Type;
			pCallRefInfo->ucCircuit_No=Spy_GetCircuitNo(ucMsg_Direct/2,pChannelInfo);
			SpyIsdnUpdataState(pTmp_Linker, ucMsg_Direct, pCallRefInfo->ucCircuit_No, pTmp_Linker->ucMsg_Type, pCallStatus->ucCall_Status);
		}
		break;

	case CONNECT :
		{
			ucErr_Code=Spy_Connect_MsgProcess(pucMsg_Data, wMsg_Len, &wMsg_Offset, pChannelInfo, pCallNumInfo);

			if ( (SUCCEED==ucErr_Code) || (UNKNOW_PROC==ucErr_Code) )
			{
				pCallStatus->ucCall_Status =S_CALL_ACTIVE;
				pCallStatus->wCall_Timer=TIMER_NULL;
				pCallStatus->ucCallStatus_Used=CALLSTATUS_USING;							
			}

			pErrorCode->ucError_Code=ucErr_Code;

			pErrorCode->ucErrorCode_Used=ERRORCODE_USING;
			pTmp_Linker->ucLinker_Used=LINKER_USING;
			pTmp_Linker->ucMsg_Type=ucMsg_Type;
			pCallRefInfo->ucCircuit_No=Spy_GetCircuitNo(ucMsg_Direct/2,pChannelInfo);
			SpyIsdnUpdataState(pTmp_Linker, ucMsg_Direct, pCallRefInfo->ucCircuit_No, pTmp_Linker->ucMsg_Type, pCallStatus->ucCall_Status);
			break;
		}

	case CONNECT_ACK :
		{
			pCallStatus->ucCall_Status =S_CALL_ACTIVE;
			pCallStatus->wCall_Timer=TIMER_NULL;
			pCallStatus->ucCallStatus_Used=CALLSTATUS_USING;

			pErrorCode->ucError_Code=SUCCEED;
			pErrorCode->ucErrorCode_Used=ERRORCODE_USING;
			pTmp_Linker->ucLinker_Used=LINKER_USING;
			pTmp_Linker->ucMsg_Type=ucMsg_Type;
			
			SpyIsdnUpdataState(pTmp_Linker, ucMsg_Direct, pCallRefInfo->ucCircuit_No, pTmp_Linker->ucMsg_Type, pCallStatus->ucCall_Status);
			break;
		}

	case DISCONNECT :
		{
			ucErr_Code=Spy_Disconnect_MsgProcess(pucMsg_Data, wMsg_Len, &wMsg_Offset, pCauseCode);

			if ( (SUCCEED==ucErr_Code) || (UNKNOW_PROC==ucErr_Code) )
			{
				pCallStatus->ucCall_Status =S_CALL_HANGUP;
				pCallStatus->wCall_Timer=TIMER_HANGUP;
				pCallStatus->ucCallStatus_Used=CALLSTATUS_USING;
			}
			pErrorCode->ucError_Code=SUCCEED;

			pErrorCode->ucErrorCode_Used=ERRORCODE_USING;
			pTmp_Linker->ucLinker_Used=LINKER_USING;
			pTmp_Linker->ucMsg_Type=ucMsg_Type;
			
			SpyIsdnUpdataState(pTmp_Linker, ucMsg_Direct, pCallRefInfo->ucCircuit_No, pTmp_Linker->ucMsg_Type, pCallStatus->ucCall_Status);

			//根据呼叫参考标记判断是哪一方先挂机,start 
			dwHangupInfo=ucMsg_Direct<<16;
			dwHangupInfo|=(tmp_CallRefInfo.ucCallRef_Flag & 0x80)?0:1;
			SpyIsdnUpdataHangupInfo(pTmp_Linker,ucMsg_Direct,pCallRefInfo->ucCircuit_No,dwHangupInfo);
			//end

			//add by JK for "Linker reset after Rcv DISCONNECT mesasage"
			Spy_Reset_One_Linker(pTmp_Linker);
			break;
		}

	case RELEASE :
	case RELEASE_COM :
		{
			pCallStatus->ucCall_Status =S_CALL_NULL;
			pCallStatus->wCall_Timer=TIMER_NULL;
			pCallStatus->ucCallStatus_Used=CALLSTATUS_USING;

			pErrorCode->ucError_Code=SUCCEED;
			pErrorCode->ucErrorCode_Used=ERRORCODE_USING;
			pTmp_Linker->ucLinker_Used = LINKER_NONUSE;
			pTmp_Linker->ucMsg_Type=ucMsg_Type;
			SpyIsdnUpdataState(pTmp_Linker, ucMsg_Direct, pCallRefInfo->ucCircuit_No, pTmp_Linker->ucMsg_Type, pCallStatus->ucCall_Status);
			Spy_Reset_One_Linker(pTmp_Linker);						

			break;
		}

	case INFORMATION :
//SC-5456 不处理FACILITY消息.
//	case FACILITY:			//add by JK for 希腊监控录音状态不对应, 2006-04-07
		{
			ucErr_Code=Spy_Information_MsgProcess(pucMsg_Data, wMsg_Len, &wMsg_Offset, pCallNumInfo, pChannelInfo);

			if ( (SUCCEED==ucErr_Code) || (UNKNOW_PROC==ucErr_Code) )
			{
// 				//add by JK for 希腊监控录音状态不对应, 2006-04-07 begin
// 				if (pCallStatus->ucCall_Status != S_CALL_ACTIVE)
// 				{
// 					pCallStatus->ucCall_Status =S_CALL_INITIATED;
// 				}
// 
// 				//add by JK for 希腊监控录音状态不对应, 2006-04-07 end
				pCallStatus->wCall_Timer=TIMER_INITIATED;

				pCallStatus->ucCallStatus_Used=CALLSTATUS_USING;							
			}

			pErrorCode->ucError_Code=ucErr_Code;

			pErrorCode->ucErrorCode_Used=ERRORCODE_USING;
			pTmp_Linker->ucLinker_Used=LINKER_USING;
			pTmp_Linker->ucMsg_Type=ucMsg_Type;			
			SpyIsdnUpdataState(pTmp_Linker, ucMsg_Direct, pCallRefInfo->ucCircuit_No, pTmp_Linker->ucMsg_Type, pCallStatus->ucCall_Status);
			break;
		}
	
	default:
		if ( Spy_IsMsgCode(ucMsg_Type) )
			ucErr_Code=UNKNOW_PROC;
		else
			ucErr_Code=	UNRECOG_MSG;

		pErrorCode->ucError_Code=ucErr_Code;

		pErrorCode->ucErrorCode_Used=ERRORCODE_USING;

		pTmp_Linker->ucLinker_Used=LINKER_USING;

		pTmp_Linker->ucMsg_Type=ucMsg_Type;
	}

    return ucErr_Code;   //返回错误代码
}

//function end SpyIsdnAnalyseMsg


//function begin SpyIsdnStatusUpdate
extern BOOL HwGetWhetherAllowingStateMachineTimeoutInSpyISDN(int);

void SpyIsdnStatusUpdate(int LocalPcmNo, BYTE ucMsg_Direct, PLINKER pOutLinker)
{
#if 0
    switch (pOutLinker->CallStatus.ucCall_Status)
    {
    case S_CALL_INITIATED :
    case S_CALL_ALERTING :
    case S_CALL_HANGUP :
    {
        if (HwGetWhetherAllowingStateMachineTimeoutInSpyISDN(PcmInfo[LocalPcmNo].nBId))
            pOutLinker->CallStatus.wCall_Timer--;  //fixed bug by JKS for 台湾创讯 2008.1.10

        if (0 == pOutLinker->CallStatus.wCall_Timer)
        {
            pOutLinker->CallStatus.ucCall_Status = S_CALL_NULL;
            pOutLinker->CallStatus.wCall_Timer = TIMER_NULL;
            pOutLinker->CallStatus.ucCallStatus_Used = CALLSTATUS_USING;

            pOutLinker->ErrorCode.ucError_Code = SUCCEED;
            pOutLinker->ErrorCode.ucErrorCode_Used = ERRORCODE_USING;
            pOutLinker->ucLinker_Used = LINKER_NONUSE;
            Spy_Reset_One_Linker(pOutLinker);
        }

        break;
    }

    default :
    {
        //do nothing
        ;
    }

    }
#endif
}

//function end SpyIsdnStatusUpdate

//function begin SpyIsdnGetLinker
int SpyIsdnGetLinker(int nCic, PLINKER *ppLink)
{
    int nSpyCic  = pAppSpyCIC[nCic].nSpyCic;
    int nSpyPcm  = pAppSpyCIC[nCic].nSpyPcm;

    if (pSpyPCMInfo[nSpyPcm].nSpyIsdnId == -1)
        return -1;

    UCHAR  ucTs;

    int    i;


    //+++START+++masked by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
    /*
    if(nSpyCic > 14)
     ucTs =(UCHAR)(nSpyCic + 2);
    else
     ucTs =(UCHAR)(nSpyCic + 1);
        */
    //+++END+++masked by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14





    //+++START+++added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
    PLINKER pLink;

    pLink = pLinker[pSpyPCMInfo[nSpyPcm].nSpyIsdnId * 2][0];

    pLink->bUseT1 = HwGetCardType(PcmInfo[pSpyPCMInfo[nSpyPcm].SingleSpyPcmInfo[0].ucLocalPcmNo].nBId); // temporary

    if (pLink->bUseT1)
    {
        ucTs = (UCHAR)(nSpyCic + 1);
    }
    else
    {
        if (nSpyCic > 14)
            ucTs = (UCHAR)(nSpyCic + 2);
        else
            ucTs = (UCHAR)(nSpyCic + 1);
    }

    //+++END+++added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14


    int j = pSpyPCMInfo[nSpyPcm].nSpyIsdnId * 2;

    for (i = 0; i < MAX_LINKER_NUM; i++)
    {
        pLink = pLinker[j][i];

        if (pLink->ucLinker_Used)
        {
            if (pLink->CallRefInfo.ucCircuit_No == ucTs)
            {
                //add by JK for 西安10所-修正bug, 2006-04-07, begin
                if (pLinker[j+1][i]->CallRefInfo.ucCircuit_No == ucTs) //同1组链路的另外的方向上也存在对这个通道的监控信息
                {
                    Spy_Reset_One_Linker(pLinker[j+1][i]);
                }

                //add by JK for 西安10所-修正bug, 2006-04-07, end

                break;
            }
        }
    }

    if (i == MAX_LINKER_NUM)
    {
        j = pSpyPCMInfo[nSpyPcm].nSpyIsdnId * 2 + 1;

        for (i = 0; i < MAX_LINKER_NUM; i++)
        {
            pLink = pLinker[j][i];

            if (pLink->ucLinker_Used)
            {
                if (pLink->CallRefInfo.ucCircuit_No == ucTs)
                {
                    //add by JK for 西安10所-修正bug, 2006-04-07, begin
                    if (pLinker[j-1][i]->CallRefInfo.ucCircuit_No == ucTs) //同1组链路的另外的方向上也存在对这个通道的监控信息
                    {
                        Spy_Reset_One_Linker(pLinker[j-1][i]);
                    }

                    //add by JK for 西安10所-修正bug, 2006-04-07, end

                    break;
                }
            }
        }
    }

    if (i == MAX_LINKER_NUM)
        return -1;

    *ppLink = pLink;

    return j % 2;
}

//function end SpyIsdnGetLinker



//function begin SpyIsdnGetCallerId
int SpyIsdnGetCallerId(int nCic, char *pucCId)
{
    PLINKER pLink = NULL;

    if (SpyIsdnGetLinker(nCic , &pLink) == -1)
        return 0;

    memcpy(pucCId, pLink->CallNumInfo.ucCalling_Num, pLink->CallNumInfo.ucCalling_Num_Len);

    pucCId[pLink->CallNumInfo.ucCalling_Num_Len] = 0;

    return pLink->CallNumInfo.ucCalling_Num_Len;
}

//function end SpyIsdnGetCallerId



//function begin SpyIsdnGetCalleeId
int SpyIsdnGetCalleeId(int nCic, char *pucCId)
{
    PLINKER pLink = NULL;

    if (SpyIsdnGetLinker(nCic , &pLink) == -1)
        return 0;

    memcpy(pucCId, pLink->CallNumInfo.ucCalled_Num, pLink->CallNumInfo.ucCalled_Num_Len);

    pucCId[pLink->CallNumInfo.ucCalled_Num_Len] = 0;

    return pLink->CallNumInfo.ucCalled_Num_Len;
}

//function end SpyIsdnGetCalleeId

int SpyIsdnGetCallerType(int nCic)
{
	PLINKER pLink = NULL;
	if(SpyIsdnGetLinker(nCic , &pLink) == -1)
		return -1;

	return pLink->CallNumInfo.ucCalling_Num_Type;
}

int SpyIsdnGetCalleeType(int nCic)
{
	PLINKER pLink = NULL;
	if(SpyIsdnGetLinker(nCic , &pLink) == -1)
		return -1;

	return pLink->CallNumInfo.ucCalled_Num_Type;
}

//function begin SpyIsdnGetCallInCh
int SpyIsdnGetCallInCh(int nCic)
{
    int nSpyCic  = pAppSpyCIC[nCic].nSpyCic;
    int nSpyPcm  = pAppSpyCIC[nCic].nSpyPcm;
    int j;
    PLINKER pLink = NULL;

    if ((j = SpyIsdnGetLinker(nCic , &pLink)) == -1)
	{
        wErrorCode = C_ERROR_OP_FAILURE;
        wsprintf(szSsmErrMsg, "can not get linker , cic=%d", nCic);
        return -1;
	}
    PSPYCICINFO pCic = &pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic];

    //add by JK for 空闲时无法得到in/out通道, 2008-04-08;
    if (pLink->CallStatus.ucCall_Status == S_CALL_NULL)
	{
        wErrorCode = C_ERROR_OP_FAILURE;
        wsprintf(szSsmErrMsg, "can not get CallIn channel when cic was idle , cic=%d", nCic);
        return -1;
	}
    //add by JK for 空闲时无法得到in/out通道, 2008-04-08;

    return  pCic->pCh[j]->nAppCh;
}

//function end SpyIsdnGetCallInCh



//function begin SpyIsdnGetCallOutCh
int SpyIsdnGetCallOutCh(int nCic)
{
    int nSpyCic  = pAppSpyCIC[nCic].nSpyCic;
    int nSpyPcm  = pAppSpyCIC[nCic].nSpyPcm;
    PLINKER pLink = NULL;
    int j;

    if ((j = SpyIsdnGetLinker(nCic , &pLink)) == -1)
	{
        wErrorCode = C_ERROR_OP_FAILURE;
        wsprintf(szSsmErrMsg, "can not get linker , cic=%d", nCic);
        return -1;
	}

    PSPYCICINFO pCic = &pSpyPCMInfo[nSpyPcm].SpyCICInfo[nSpyCic];

    //add by JK for 空闲时无法得到in/out通道, 2008-04-08;
    if (pLink->CallStatus.ucCall_Status == S_CALL_NULL)
	{
        wErrorCode = C_ERROR_OP_FAILURE;
        wsprintf(szSsmErrMsg, "can not get CallOut channel when cic was idle , cic=%d", nCic);
        return -1;
	}

    //add by JK for 空闲时无法得到in/out通道, 2008-04-08;
    return  pCic->pCh[1 - j]->nAppCh;
}

//function end SpyIsdnGetCallOutCh



//function begin SpyIsdnGetState
int SpyIsdnGetState(int nCic)
{
    PLINKER pLink = NULL;

    //+++ START +++ added by LCL for ISDN在spy模式下需要打开AlwaysEnableRxDtmf才能收DTMF的BUG，2005.06.30
    int nSpyCic = pAppSpyCIC[nCic].nSpyCic;
    int nSpyPcm = pAppSpyCIC[nCic].nSpyPcm;
    PSPYPCMINFO pS = &pSpyPCMInfo[nSpyPcm];
    PSPYCICINFO pCic = &pS->SpyCICInfo[nSpyCic];
    PCH_INFO pCh;
    //+++  END  +++ added by LCL for ISDN在spy模式下需要打开AlwaysEnableRxDtmf才能收DTMF的BUG，2005.06.30

	//add for sc4323, 2010-7-20
	PPCM_INFO p0, p1;
	p0 = &PcmInfo[pS->SingleSpyPcmInfo[0].ucLocalPcmNo ];
	p1 = &PcmInfo[pS->SingleSpyPcmInfo[1].ucLocalPcmNo ];
	//add for sc4323, 2010-7-20

	//added by yy for SC-5359, 2010.09.19
	if ( (p0->wTimeCnt > Cfg.nSpyWaitUnavailableTime )  || (p1->wTimeCnt >Cfg.nSpyWaitUnavailableTime) )
	{
		pCh = pCic->pCh[0];

        if (!pCh->bSpyEnableRxDtmfOp)
        {
            ClearRxDtmfBuf(pCh);

            if (!pCh->ucAlwaysRxDtmf)EnableRxDtmf(pCh, FALSE);

            pCh->bSpyEnableRxDtmfOp = TRUE;
        }
		
		if(pCh->bEnOpTA && !pCh->bEnTAHandler)
		{
			ClearToneAnalyzeResult(pCh);
			StartToneAnalyze(pCh,NULL);	//Start TA
		}
	
        pCh = pCic->pCh[1];

        if (!pCh->bSpyEnableRxDtmfOp)
        {
            ClearRxDtmfBuf(pCh);

            if (!pCh->ucAlwaysRxDtmf)EnableRxDtmf(pCh, FALSE);

            pCh->bSpyEnableRxDtmfOp = TRUE;
        }

		if (pCh->bEnOpTA && pCh->bEnTAHandler)
		{
			ClearToneAnalyzeResult(pCh);
			CloseToneAnalyze(pCh,NULL);	//Close TA
		}
		return S_CALL_UNAVAILABLE ;
	}
	//added by yy for SC-5359, 2010.09.19

    if (SpyIsdnGetLinker(nCic , &pLink) == -1)
    {
        //+++ START +++ added by LCL for ISDN在spy模式下需要打开AlwaysEnableRxDtmf才能收DTMF的BUG，2005.06.30
        pCh = pCic->pCh[0];

        if (!pCh->bSpyEnableRxDtmfOp)
        {
            ClearRxDtmfBuf(pCh);

            if (!pCh->ucAlwaysRxDtmf)EnableRxDtmf(pCh, FALSE);

            pCh->bSpyEnableRxDtmfOp = TRUE;
        }
		//+++START+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/30
		if (pCh->bEnOpTA && pCh->bEnTAHandler)
		{
			ClearToneAnalyzeResult(pCh);
			CloseToneAnalyze(pCh,NULL);	//Close TA
		}
		//+++END+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/30
        pCh = pCic->pCh[1];

        if (!pCh->bSpyEnableRxDtmfOp)
        {
            ClearRxDtmfBuf(pCh);

            if (!pCh->ucAlwaysRxDtmf)EnableRxDtmf(pCh, FALSE);

            pCh->bSpyEnableRxDtmfOp = TRUE;
        }

        //+++  END  +++ added by LCL for ISDN在spy模式下需要打开AlwaysEnableRxDtmf才能收DTMF的BUG，2005.06.30
		//+++START+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/30
		if (pCh->bEnOpTA && pCh->bEnTAHandler)
		{
			ClearToneAnalyzeResult(pCh);
			CloseToneAnalyze(pCh,NULL);	//Close TA
		}
		//+++END+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/30

		/*//masked by yy for SC-5359, 2010.09.19
		//add for sc4323, 2010-7-20
		if ( (p0->wTimeCnt > 80 )  || (p1->wTimeCnt >80) )
			return S_CALL_UNAVAILABLE ;
		//add for sc4323, 2010-7-20
		*/

        return S_CALL_STANDBY;
    }

    switch (pLink->CallStatus.ucCall_Status)
    {
    case S_CALL_INITIATED:
        return S_SPY_RCVPHONUM;
        break;

    case S_CALL_ALERTING:
        return S_SPY_RINGING;
        break;

    case S_CALL_ACTIVE:
        //+++ START +++ added by LCL for ISDN在spy模式下需要打开AlwaysEnableRxDtmf才能收DTMF的BUG，2005.06.30
        pCh = pCic->pCh[0];

        if (pCh->bSpyEnableRxDtmfOp)
        {
            if (!pCh->ucAlwaysRxDtmf)EnableRxDtmf(pCh, TRUE);

            pCh->bSpyEnableRxDtmfOp = FALSE;
        }
		//+++START+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/30
		if(pCh->bEnOpTA && !pCh->bEnTAHandler)
		{
			ClearToneAnalyzeResult(pCh);
			StartToneAnalyze(pCh,NULL);	//Start TA
		}
		//+++END+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/30
        pCh = pCic->pCh[1];

        if (pCh->bSpyEnableRxDtmfOp)
        {
            if (!pCh->ucAlwaysRxDtmf)EnableRxDtmf(pCh, TRUE);

            pCh->bSpyEnableRxDtmfOp = FALSE;
        }

        //+++  END  +++ added by LCL for ISDN在spy模式下需要打开AlwaysEnableRxDtmf才能收DTMF的BUG，2005.06.30
		//+++START+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/30
		if(pCh->bEnOpTA && !pCh->bEnTAHandler)
		{
			ClearToneAnalyzeResult(pCh);
			StartToneAnalyze(pCh,NULL);	//Start TA
		}
		//+++END+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/30
        return S_SPY_TALKING;

        break;

    default:
        //+++ START +++ added by LCL for ISDN在spy模式下需要打开AlwaysEnableRxDtmf才能收DTMF的BUG，2005.06.30
        pCh = pCic->pCh[0];

        if (!pCh->bSpyEnableRxDtmfOp)
        {
            ClearRxDtmfBuf(pCh);

            if (!pCh->ucAlwaysRxDtmf)EnableRxDtmf(pCh, FALSE);

            pCh->bSpyEnableRxDtmfOp = TRUE;
        }
		//+++START+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/30
		if(pCh->bEnOpTA && !pCh->bEnTAHandler)
		{
			ClearToneAnalyzeResult(pCh);
			StartToneAnalyze(pCh,NULL);	//Start TA
		}
		//+++END+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/30
        pCh = pCic->pCh[1];

        if (!pCh->bSpyEnableRxDtmfOp)
        {
            ClearRxDtmfBuf(pCh);

            if (!pCh->ucAlwaysRxDtmf)EnableRxDtmf(pCh, FALSE);

            pCh->bSpyEnableRxDtmfOp = TRUE;
        }

        //+++  END  +++ added by LCL for ISDN在spy模式下需要打开AlwaysEnableRxDtmf才能收DTMF的BUG，2005.06.30
		//+++START+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/30
		if (pCh->bEnOpTA && pCh->bEnTAHandler)
		{
			ClearToneAnalyzeResult(pCh);
			CloseToneAnalyze(pCh,NULL);	//Close TA
		}
		//+++END+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/30

		/*//masked by yy for SC-5359, 2010.09.19
		//add for sc4323, 2010-7-20
		if ( (p0->wTimeCnt > 80 )  || (p1->wTimeCnt >80) )
			return S_CALL_UNAVAILABLE ;
		//add for sc4323, 2010-7-20
		*/

        return S_SPY_STANDBY;
    }
}

//function end SpyIsdnGetState


//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
/*
//add by JK Shi for 增强监控需要, begin
void SpyPrintMsgToFile(BYTE ucMsg_Direct, PUCHAR pucMsg_Data, WORD wMsg_Len)
{
    //FILE *fp;
    char timebuf[64];
    char buf[1024];
	static SYSTEMTIME loctime;
    SYSTEMTIME ttime, *t;
    int i;
    t = &ttime;

    if (wMsg_Len > 300)
        return ;

    GetLocalTime(t);

    wsprintf(timebuf, "%02d:%02d:%02d:%03d", t->wHour, t->wMinute, t->wSecond, t->wMilliseconds);

    nSpyIFrameCnt++;

	if(lpSpyLogFile == NULL)
    {
		wsprintf(buf, "SpyIFrame-%04d-%02d-%02d.log", t->wYear, t->wMonth, t->wDay);
		if( (lpSpyLogFile=fopen( buf, "w" ) ) == NULL )
		   return ;
    }
	if (loctime.wDay != t->wDay)
    {
		if(lpSpyLogFile) fclose(lpSpyLogFile);
		wsprintf(buf, "SpyIFrame-%04d-%02d-%02d.log", t->wYear, t->wMonth, t->wDay);
		if( (lpSpyLogFile=fopen( buf, "w" ) ) == NULL )
            return ;
    }

	loctime = ttime;

    memset(buf, 0, 1024);

    int kk = 0;

    for (i = 0;i < wMsg_Len;i++)
    {
        if (i == 20 || i == 40)
        {
            wsprintf(buf + kk + i*3, " %02x \n\t\t\t", (unsigned char)*(pucMsg_Data + i));
            kk = i / 5;
        }
        else
            wsprintf(buf + kk + i*3, " %02x ", (unsigned char)*(pucMsg_Data + i));

    }

	fprintf(lpSpyLogFile,"[%d, %s] %s\n",ucMsg_Direct,timebuf,buf);	

	fflush(lpSpyLogFile);
}
//add by JK Shi for 增强监控需要, end


//add by JK Shi for 增强监控需要, begin
void SpyPrintDebugToFile(BYTE ucMsg_Direct, UCHAR ucCircuit_No, UCHAR ucMsg_Type, UCHAR ucCall_Status)
{
	//FILE *fp;
	char timebuf[64];
	char buf[1024];
	SYSTEMTIME ttime,*t;
	t=&ttime;
	
	GetLocalTime(t);
	wsprintf(timebuf,"%02d:%02d:%02d:%03d",t->wHour,t->wMinute,t->wSecond,t->wMilliseconds);

	if(lpSpyLogFile == NULL)
	{
		wsprintf(buf, "SpyIFrame-%04d-%02d-%02d.log", t->wYear, t->wMonth, t->wDay);
		if( (lpSpyLogFile=fopen( buf, "w" ) ) == NULL )
		   return ;
    }

	buf[0] = '\0';
	wsprintf(buf, "Circuit = %u, Msg = %02x, Status = %u", ucCircuit_No, ucMsg_Type, ucCall_Status);

	fprintf(lpSpyLogFile,"[%d, %s] %s\n",ucMsg_Direct,timebuf,buf);	
	
    fflush(lpSpyLogFile);
}

//add by JK Shi for 增强监控需要, end

void SpyPrintErrToFile(BYTE ucMsg_Direct, char *errbuf)
{
	//FILE *fp;
	char timebuf[64];
	char buf[1024];
	SYSTEMTIME ttime,*t;
	t=&ttime;
	
	GetLocalTime(t);
	wsprintf(timebuf,"%02d:%02d:%02d:%03d",t->wHour,t->wMinute,t->wSecond,t->wMilliseconds);

	if(lpSpyLogFile == NULL)
	{
		wsprintf(buf, "SpyIFrame-%04d-%02d-%02d.log", t->wYear, t->wMonth, t->wDay);
		if( (lpSpyLogFile=fopen( buf, "w" ) ) == NULL )
		   return ;
	}
	
	fprintf(lpSpyLogFile,"[%d, %s] %s\n",ucMsg_Direct,timebuf,errbuf);		
	fflush(lpSpyLogFile);
}
*/
//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

int SpyIsdnGetConId(int nCic,char *pucCId)
{
	PLINKER pLink = NULL;
	if(SpyIsdnGetLinker(nCic , &pLink) == -1)
		return 0;

	memcpy(pucCId, pLink->CallNumInfo.ucConnect_Num ,pLink->CallNumInfo.ucConnect_Len );
	pucCId[pLink->CallNumInfo.ucConnect_Len] = 0;

	return pLink->CallNumInfo.ucConnect_Len;
}

//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
void SpyPrintDebugToFile(BYTE ucMsg_Direct, UCHAR ucCircuit_No, UCHAR ucMsg_Type, UCHAR ucCall_Status)
{
	char buf[1024];
	wsprintf(buf, "Circuit = %u, Msg = %02x, Status = %u", ucCircuit_No, ucMsg_Type, ucCall_Status);
	IsdnSpyPrintMsg(ucMsg_Direct,NULL,0,buf,FALSE);

}

void IsdnSpyPrintMsg(BYTE ucMsg_Direct, PUCHAR pucMsg_Data, WORD wMsg_Len,PCHAR pcErrMsg,BOOL bUpdatePara)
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
	char bufTmp[1024];
	t=&ttime;
	int nIsdnSpyFlushError=0;//add
	GetLocalTime(t);
	EnterCriticalSection(&DbgLog.csOpSpyIsdnLogFile);
	if (DbgLog.nSpyIsdnLogEnable==OUTPUT_TO_LOG&&t->wHour != DbgLog.nSpyIsdnLogOldHour
		||DbgLog.nSpyIsdnLogEnable==OUTPUT_TO_LOG&&DbgLog.nSpyIsdnLogOldHour==-1)//过了一个小时
	{
		
		if (++DbgLog.nSpyIsdnLogHourCnt>DbgLog.nLogCreatPeriod
			||DbgLog.nSpyIsdnLogOldHour==-1)//达到一个日志周期
		{
			DbgLog.nSpyIsdnLogHourCnt=1;
			if (DbgLog.lpSpyIsdnLogFileHandle)
			{
				fclose(DbgLog.lpSpyIsdnLogFileHandle);
			}
			if (++DbgLog.nSpyIsdnLogPeriodCnt>DbgLog.nLogMaxPeriod&&DbgLog.nLogMaxPeriod!=-1)//达到自动停止日志输出的最大周期数目
			{
				CloseLog(SHCTI_SPY_ISDN_LOG);
				DbgLog.nSpyIsdnLogEnable=OUTPUT_DEBUG_NULL_EX;
				DbgLog.nSpyIsdnLogHourCnt=0;
				DbgLog.nSpyIsdnLogPeriodCnt=0;
				DbgLog.nSpyIsdnLogOldHour=-1;
				
			}
			else
			{
				if (DbgLog.nSpyIsdnLogPeriodCnt>DbgLog.nLogMaxKeep&&DbgLog.nLogMaxKeep!=-1)
				{
					DeleteFile(DbgLog.lpSpyIsdnLogFileList[(DbgLog.nSpyIsdnLogPeriodCnt-1)%DbgLog.nLogMaxKeep]);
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
				strcat(szFileForSeatch, "/ShCtiSpyIsdnLog");
#elif defined(OS_MSWIN)
				strcat(szFileForSeatch, "\\ShCtiSpyIsdnLog");
#endif
				hFileSearch = FindFirstFile(szFileForSeatch, &FileData);
				if (hFileSearch==INVALID_HANDLE_VALUE)
				{
					CreateDirectory(szFileForSeatch, NULL);
				}
				FindClose(hFileSearch);

#ifdef OS_LINUX
				sprintf(szLogFileName,"/ShCtiSpyIsdn_%04d%02d%02d%02d.log",t->wYear,t->wMonth,t->wDay,t->wHour);
#elif defined(OS_MSWIN)
				sprintf(szLogFileName,"\\ShCtiSpyIsdn_%04d%02d%02d%02d.log",t->wYear,t->wMonth,t->wDay,t->wHour);
#endif
				strcat(szFileForSeatch, szLogFileName);
				if (DbgLog.nLogMaxKeep!=-1)
				{
					strcpy(DbgLog.lpSpyIsdnLogFileList[(DbgLog.nSpyIsdnLogPeriodCnt-1)%DbgLog.nLogMaxKeep],szFileForSeatch);
				}
				if (DbgLog.bLogOverWrite==TRUE)
				{
					DbgLog.lpSpyIsdnLogFileHandle = fopen(szFileForSeatch,"w");
				} 
				else
				{
					DbgLog.lpSpyIsdnLogFileHandle = fopen(szFileForSeatch,"aw");
				}
			}
		}
		DbgLog.nSpyIsdnLogOldHour=t->wHour;
	}
	else if (DbgLog.nSpyIsdnLogEnable==OUTPUT_TO_PCAPLOG&&t->wHour != DbgLog.nSpyIsdnLogOldHour
		||DbgLog.nSpyIsdnLogEnable==OUTPUT_TO_PCAPLOG&&DbgLog.nSpyIsdnLogOldHour==-1)
	{
		if (++DbgLog.nSpyIsdnLogHourCnt>DbgLog.nLogCreatPeriod
			||DbgLog.nSpyIsdnLogOldHour==-1)//达到一个日志周期
		{
			DbgLog.nSpyIsdnLogHourCnt=1;	
			if (DbgLog.pIsdnPcapFile)
			{
				for(int l=0;l<SpyInfo.nMaxSpyPCM;l++)
			{
				if (DbgLog.pIsdnPcapFile[l]!=NULL)
				{
					fclose(DbgLog.pIsdnPcapFile[l]);
					DbgLog.pIsdnPcapFile[l]=NULL;
				}
			}
			}
			if (++DbgLog.nSpyIsdnLogPeriodCnt>DbgLog.nLogMaxPeriod&&DbgLog.nLogMaxPeriod!=-1)//达到自动停止日志输出的最大周期数目
			{
				CloseLog(SHCTI_SPY_ISDN_LOG);
				DbgLog.nSpyIsdnLogEnable=OUTPUT_DEBUG_NULL_EX;
				DbgLog.nSpyIsdnLogHourCnt=0;
				DbgLog.nSpyIsdnLogPeriodCnt=0;
				DbgLog.nSpyIsdnLogOldHour=-1;
				
			}
			else
			{
				for(int k=0;k<SpyInfo.nMaxSpyPCM;k++)
				{
					if (DbgLog.nSpyIsdnLogPeriodCnt>DbgLog.nLogMaxKeep&&DbgLog.nLogMaxKeep!=-1)
					{
						DeleteFile(DbgLog.lpIsdnPcapFileList[(DbgLog.nSpyIsdnLogPeriodCnt-1)%DbgLog.nLogMaxKeep][k]);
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
					strcat(szFileForSeatch, "/ShCtiSpyIsdnLog");
#elif defined(OS_MSWIN)
					strcat(szFileForSeatch, "\\ShCtiSpyIsdnLog");
#endif
					hFileSearch = FindFirstFile(szFileForSeatch, &FileData);
					if (hFileSearch==INVALID_HANDLE_VALUE)
					{
						CreateDirectory(szFileForSeatch, NULL);
					}
					FindClose(hFileSearch);
					
#ifdef OS_LINUX
					sprintf(szPcapFileName,"/ShCtiSpyIsdn_%04d%02d%02d%02d_%02d.Pcap",t->wYear,t->wMonth,t->wDay,t->wHour,k);
					
#elif defined(OS_MSWIN)
					sprintf(szPcapFileName,"\\ShCtiSpyIsdn_%04d%02d%02d%02d_%02d.Pcap",t->wYear,t->wMonth,t->wDay,t->wHour,k);
					
#endif
					strcpy(szPcapFilePath,szFileForSeatch);
					strcat(szPcapFilePath, szPcapFileName);
					if (DbgLog.nLogMaxKeep!=-1)
					{
						strcpy(DbgLog.lpIsdnPcapFileList[(DbgLog.nSpyIsdnLogPeriodCnt-1)%DbgLog.nLogMaxKeep][k],szPcapFilePath);
					}
					if (DbgLog.bLogOverWrite==TRUE)
					{
						DbgLog.pIsdnPcapFile[k] = fopen(szPcapFilePath,"wb");
						init_pcap_file(DbgLog.pIsdnPcapFile[k],177);
					} 
					else
					{
						FILE *stream;
						if ((stream  = fopen(szPcapFilePath, "r" )) == NULL)
						{
							DbgLog.pIsdnPcapFile[k] = fopen(szPcapFilePath,"ab");
							init_pcap_file(DbgLog.pIsdnPcapFile[k],177);
						}
						else
						{
							fclose(stream);
							DbgLog.pIsdnPcapFile[k] = fopen(szPcapFilePath,"ab");
						}
						
					}
				}
				
			}
		}
		DbgLog.nSpyIsdnLogOldHour=t->wHour;
	}
	LeaveCriticalSection(&DbgLog.csOpSpyIsdnLogFile);

	if(bUpdatePara==TRUE) return;//更新日志相关控制变量

	if (pcErrMsg==NULL)
	{
		//获取输出的信息
		memset(buf,0,1024);
		for(int i=0;i<wMsg_Len;i++)
		{
			wsprintf(buf+i*3," %02x ",(unsigned char )*(pucMsg_Data+i));
		}
	}
	else
		strcpy(buf,pcErrMsg);

	//输出信息到日志文件或者DebugView
	if(DbgLog.nSpyIsdnLogEnable==OUTPUT_TO_LOG)//写入日志文件
	{
		EnterCriticalSection(&DbgLog.csOpSpyIsdnLogFile);
		if(DbgLog.lpSpyIsdnLogFileHandle)//检查文件句柄
		{
			fprintf(DbgLog.lpSpyIsdnLogFileHandle,"[%d] [%02d:%02d:%02d:%03d] %s\n",		\
				ucMsg_Direct,t->wHour,t->wMinute,t->wSecond,t->wMilliseconds,buf);
			nIsdnSpyFlushError=fflush(DbgLog.lpSpyIsdnLogFileHandle);
		}
		LeaveCriticalSection(&DbgLog.csOpSpyIsdnLogFile);
	}
	else if (DbgLog.nSpyIsdnLogEnable==OUTPUT_TO_PCAPLOG)
	{
		if (pcErrMsg==NULL)
		{
			EnterCriticalSection(&DbgLog.csOpSpyIsdnLogFile);
			ZeroMemory(bufTmp,1024);
			ZeroMemory(bt,1024);
			if (ucMsg_Direct%2 == 0)
			{
				strcpy(bufTmp," 03 00 00 00 00 00 01 00 00 00 00 00 00 00 00 30 00 01 24 3a");
			}
			else
			{
				strcpy(bufTmp," 03 00 00 00 00 00 00 00 00 00 00 00 00 00 00 30 00 01 24 3a");
			}
			pchartobyte(bufTmp,bt);
			pchartobyte(buf,bt+20);
			dump_pcap(DbgLog.pIsdnPcapFile[DbgLog.nArrPcmMap[ucMsg_Direct/2]],(strlen(buf))/3+20,bt);
			LeaveCriticalSection(&DbgLog.csOpSpyIsdnLogFile);
		}
	}
	else if(DbgLog.nSpyIsdnLogEnable==OUTPUT_TO_DEBUGVIEW)//输出到DebugView
	{
		wsprintf(szInPutDbgInfo,"[%d] [%02d:%02d:%02d:%03d] %s\n",		\
				ucMsg_Direct,t->wHour,t->wMinute,t->wSecond,t->wMilliseconds,buf);
		OutputDebugString(szInPutDbgInfo);
	}

	if(nIsdnSpyFlushError!=0)
		DbgLog.nSpyIsdnLogEnable=0;

}
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

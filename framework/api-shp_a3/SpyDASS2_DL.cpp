#include "SpyDASS2_DL.h"

#include "pcm.h"
#include "shssm.h"

#include "Spy.h"

extern "C" {
	#include "mcmmn/mFIFO.h"
}
extern DEBUG_OP DbgLog;

//DASS2的LAPD处理部分
//pMsg:返回的L3的数据;pMsgLen:返回的L3的长度.
void SpyDASS2LapdHandler(WORD wEvent, UCHAR ucSpyPcmId,PUCHAR pMsg,PWORD pMsgLen)
{
	PFIFOMSGITEM pItem;

	PSPYPCMINFO pS = SpyInfo.SpyDASS2.pSpyPCMInfo[ucSpyPcmId];
		pItem = FIFO_PopMsg((PFIFOQUEUE)pS->Q_SpyIFrm);
		if(pItem == NULL)
			return;
		//orignal message:+6是为了去除bin文件里面生成的数据（2个判断方向的字节和4个计数的字节），
		//加上前面去除了10,放到队列的数据为L2+L3.
		if (pItem->Head.wDataLen>6)//过滤非法帧
		{
			if(Spy_DASS2DLAnalyse(ucSpyPcmId, pItem->Msg.ucN[0],pItem->Msg.ucN+6, pItem->Head.wDataLen-6, pMsg, pMsgLen) == 0)
			{
				if (DbgLog.nSpyIsdnLogEnable) {
					IsdnSpyPrintMsg(pItem->Msg.ucN[0], pItem->Msg.ucN+6, pItem->Head.wDataLen-6,NULL,FALSE);
				}
			}
		}
	return;
}

//pucIn_Data:(in)L2+L3的数据
//wIn_Len:(in)L2+L3的数据长度
//pucOut_Data:(out)L3的数据
//pwOut_Len:(out)L3的数据长度
BYTE  Spy_DASS2DLAnalyse(BYTE ucGroup, UCHAR direction, PUCHAR pucIn_Data, WORD wIn_Len, PUCHAR pucOut_Data, PWORD pwOut_Len)
{
	DWORD dwInterruptCount=0;
	PUCHAR pucDL_Data=pucIn_Data;	//DL_Data 第二层数据首地址
	WORD wDL_Len=0, wTmpOut_Len=0;
	DASS2DATALINK Tmp_DL;
	BYTE RET_VAL=0x00;
	wDL_Len=wIn_Len;

	//下面进行L2消息处理
	if (wDL_Len < 3)			//L2消息长度检查
	{
		return ERROR_LESSLEN;
	}

	if ( *(pucDL_Data+0) & 0x01 )	 //第一个字节bit0必须为0
	{
		return ERROR_INVALID_EA;
	}
	if (*(pucDL_Data+0) & 0x04!= 0x01)//第一个字节bit2必须为1
	{
		return ERROR_INVALID_EA;
	}
	if ( (*(pucDL_Data+1) & 0x01) != 0x01 )	 //第二个字节bit0必须为1
	{
		return ERROR_INVALID_EA;
	}
	if (*(pucDL_Data+1) & 0xC0)//第二个字节bit7,bit6必须为00
	{
		return ERROR_INVALID_EA;
	}

	//分析地址域
	if (!(   *(pucDL_Data+0) == 0x0C	//SABMR from PBX,UA From ET
		|| *(pucDL_Data+0) == 0x0E	//UA from PBX,SABMR form ET
		|| *(pucDL_Data+0) == 0x04	//UI(C) from PBX,UI(R) from ET,sigianl
		|| *(pucDL_Data+0) == 0x44	//UI(C) from PBX,UI(R) from ET,tie-line
		|| *(pucDL_Data+0) == 0x06	//UI(C) from ET,UI(R) from PBX,sigianl
		|| *(pucDL_Data+0) == 0x46	//UI(C) from ET,UI(R) from PBX,tie-line
		))	//所有有效的地址取值，无法直接区分出来是那种帧
	{
		return ERROR_INVALID_FRAME;
	}

	Tmp_DL.ucDL_TimeSlot=((*(pucDL_Data+1))>>1) & 0x1F;

	if (Tmp_DL.ucDL_TimeSlot == 0)
	{
		return ERROR_INVALID_TS;
	}
	
	//分析控制域,一个八比特组（octet）
	if (*(pucDL_Data+2) == 0xEF)
	{
		Tmp_DL.ucDL_Frame=SABMR_FRAME;

		
	}
	else if (*(pucDL_Data+2) == 0x63)
	{
		Tmp_DL.ucDL_Frame=UA_FRAME;
	}
	else
	{
		if ( (*(pucDL_Data+2) & 0xef) == 0x03)
		{
			Tmp_DL.ucDL_Frame=UI_FRAME;
		}
		else
		{
			return ERROR_INVALID_FRAME;
		}
	}

	//下面需要对不同的帧进行不同的处理
	if (Tmp_DL.ucDL_Frame == UI_FRAME)	//只有UI(C)才有消息域
	{
		WORD wL3_Len=wDL_Len-3;	//取得第三层消息的长度
		if (wL3_Len < 1 )	//无第三层消息
		{
			return ERROR_NO_INFO;
		}
		else
		{
			wTmpOut_Len=wL3_Len+2;	//In front of msg,we add Interrupt count for Spy_SortMsg,and Add TimeSlot for SpyDASS2AnalyseMsg 
			memcpy(pucOut_Data,&direction,1);
			memcpy(pucOut_Data+1,&Tmp_DL.ucDL_TimeSlot,1);	//add TimeSlot
			memcpy(pucOut_Data+2, pucDL_Data+3, wL3_Len);	//add Layer 3 MSG.
			*pwOut_Len=wTmpOut_Len;
		}
	}

	return RET_VAL;
}

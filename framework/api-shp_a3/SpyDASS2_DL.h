#ifndef __SPYDASS2_DL_H__
#define __SPYDASS2_DL_H__

#include "platform/compat.h"
#ifdef OS_MSWIN
#include <windows.h>
#endif

//定义错误码
//消息错误(1-------,其中1111----保留)
#define  ERROR_LESSLEN				0x01		//数据序列长度太短
#define  ERROR_INVALID_EA			0x02		//无效的地址扩展位(0)
#define  ERROR_INVALID_FRAME		0x03		//地址域不正确
#define  ERROR_INVALID_TS			0x04		//时隙域不正确
#define  ERROR_NO_INFO				0x05		//无第三层消息


//定义帧格式
#define  UI_FRAME		0
#define  SABMR_FRAME	1
#define  UA_FRAME		2

//数据链路结构定义
typedef struct tagDASS2DataLink
{
	BYTE		ucDL_Frame;	//Frame type
	BYTE		ucDL_TimeSlot;
} DASS2DATALINK, *PDASS2DATALINK;

void SpyDASS2LapdHandler(WORD wEvent, UCHAR ucId,PUCHAR pMsg,PWORD pMsgLen);
BYTE  Spy_DASS2DLAnalyse(BYTE ucGroup, UCHAR direction, PUCHAR pucIn_Data, WORD wIn_Len, PUCHAR pucOut_Data, PWORD pwOut_Len);

#endif
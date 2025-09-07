#ifndef __SPYDASS2_MSG_H__
#define __SPYDASS2_MSG_H__

#include "platform/compat.h"
#ifdef OS_MSWIN
#include <windows.h>
#endif
#include "shssm.h"

#define  MAX_DASS2_ML_PCM		0x20	//Max Spy Pcm in system 
#define  MAX_DASS2_ML_TS		0x80	//max time slot in pcm


//消息类型定义
#define MSG_ISRMC	0x00
#define MSG_ISRMI	0x01
#define MSG_SSRMI	0x0b
#define MSG_SSRMC	0x0c
#define MSG_CS		0x04
#define MSG_ICIC	0x00
#define MSG_ICII	0x01
#define MSG_SCII	0x0b
#define MSG_SCIC	0x0c
#define MSG_CAM		0x09
#define MSG_CA		0x07
#define MSG_NAM		0x09
#define MSG_NIM		0x06
#define MSG_CCM		0x05
#define MSG_CRM_CCF_CIM		0x08
#define MSG_RMC		0x02
#define MSG_RMI		0x03
#define MSG_RRM		0x0a
#define MSG_WSR		0x0e
#define MSG_SRW		0x0e
#define MSG_SESR	0x0d
#define MSG_SM		0x20
#define MSG_UUDC	0x22
#define MSG_UUDI	0x23
#define MSG_UDC		0x21
#define MSG_MIMC	0x43

//呼叫状态定义
#define CALL_NULL			0x00			//NULL
#define CALL_INITIATED		0x01			//起始，收到ISRMC
#define CALL_RINGING		0x02			//振铃，收到CAM
#define CALL_TALKING		0x03			//通话，收到CCM
#define CALL_HANGUP			0x04			//挂机


//清除原因定义
#define CAUSE_NULL	0xFF


//消息分割符定义
#define SEL_SIS_START1	'*'
#define SEL_SIS_START2	'#'
#define SEL_SIS_END		'#'
#define IND_SIS_START	'*'
#define IND_SIS_END		'#'
#define PARAM_SEP		'*'


#define MAX_SIS_NUM		20	//max 20 Supplementary Information Strings
#define MAX_SIS_LEN		45	//max length of one sis
#define MAX_DA_LEN		10	//max length of DA
#define MAX_SIS_CODE_LEN 10 //max length of SIS code 
#define MAX_PARAM_NUM	10	//max num of params
#define MAX_PARAM_LEN	20	//max length of param

//Call Number Max Length
#define MAX_NUM_LEN 0x30	//最大长度21


//链路结构定义
typedef struct tagDASS2MSGLINK
{
	//Msg Type
	BYTE	ucMsg_Type;
	//SIC
	BYTE	ucSicData;
	BYTE	ucSicType;
	BYTE	ucSicExtBit;
	//Selection Field,which contain some more sis with DA end or only DA
	WORD	wTotalSelSIS;
	CHAR	szSelSIS[MAX_SIS_NUM][MAX_SIS_LEN];	//Information max is 45octs
	CHAR	szSelDA[MAX_DA_LEN];	//DA is follow with last # of SIS,if have
	//Indicate Field
	WORD	wTotalIndSIS;
	CHAR	szIndSIS[MAX_SIS_NUM][MAX_SIS_LEN];	//Information max is 45octs

	//Call Info
//	BYTE	ucCalling_Num[MAX_NUM_LEN];
//	BYTE	ucCalling_Num_Len;
//	BYTE	ucCalled_Num[MAX_NUM_LEN];
//	BYTE	ucCalled_Num_Len;
//	BYTE	ucCallStatus;	//call status,ringing,connect,idle,etc.
	//Cause Field
	BYTE	ucClearCause;	//clear cause	
} DASS2MSGLINK, *PDASS2MSGLINK;	//表示一通话路


void SpyDASS2CloseAllMsgLink(void);
void SpyDASS2InitMsgLink(BYTE nLinkerNo);
int SpyDASS2GetCalleeId(int nCic,char *pucCId);
int SpyDASS2AnalyseMsg(UCHAR ucLocalPcmId, PUCHAR pucMsg_Data, WORD wMsg_Len);

int SpyDASS2GetSIC(PUCHAR pucMsg_Data,WORD wMsg_Len,WORD wMsg_Offset,PDASS2MSGLINK pLink);
int SpyDASS2GetSelField(PUCHAR pucMsg_Data,WORD wMsg_Len,WORD wMsg_Offset,PDASS2MSGLINK pLink,PCALL_OP p);
int SpyDASS2_ProcessSIS(PCHAR pSis,PDASS2MSGLINK pLink,PCALL_OP p);

int SpyDASS2GetIndField(PUCHAR pucMsg_Data,WORD wMsg_Len,WORD wMsg_Offset,PDASS2MSGLINK pLink);
int SpyDass2GetState(int nCic);
int SpyDASS2ResetLink(PDASS2MSGLINK pLink);
int SpyDass2GetCallerId(int nCic,char *pucCId);


#endif
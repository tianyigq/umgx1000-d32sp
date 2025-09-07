#ifndef   DIGITALTELREC_H
#define   DIGITALTELREC_H



//
//Copyright @2004, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：DigitalTelRec.h
//摘    要：数字电话录音结构变量定义
//

//定义事件
enum
{
    E_DTRC_8MS = 0,    //8ms事件
    E_DTRC_STATE_NORMAL,  //线路正常
    E_DTRC_STATE_TEL_FAULT,  //电话机故障
    E_DTRC_STATE_LINE_FAULT, //线路故障

    E_DTRC_UP_PICKUP,   //上行：摘机
    E_DTRC_UP_HANGUP,   //上行：挂机
    E_DTRC_UP_DIAL,    //上行：拨号
    E_DTRC_UP_FUNCTION,   //上行：功能键
    E_DTRC_UP_UNKNOW,   //上行：未知

    E_DTRC_DOWN_LED,   //下行：灯信息
    E_DTRC_DOWN_LCD,   //下行：显示信息
    E_DTRC_DOWN_AUDIO,   //下行：语音通道打开关闭
    E_DTRC_DOWN_UNKNOW,   //下行：未知

    E_DTRC_VOX,     //VOX打开关闭

    E_DTRC_DOWN_RING_OPEN,    //下行：振铃开始
    E_DTRC_DOWN_RING_REMOTE_CLOSE,  //下行：远端结束呼叫，振铃结束
    E_DTRC_DOWN_AUDIO_OPEN,    //下行：语音通道打开
    E_DTRC_DOWN_AUDIO_CLOSE,   //下行：语音通道关闭
    E_DTRC_VOX_OPEN,     //VOX打开
    E_DTRC_VOX_CLOSE,     //VOX关闭
};

//语音通道状态
enum
{
    DTRC_AUDIO_CLOSE = 0,  //语音通道处于打开状态
    DTRC_AUDIO_OPEN  = 1,  //语音通道处于关闭状态
    DTRC_AUDIO_RING  = 2,  //语音通道处于振铃状态
};

//摘挂机状态
enum
{
    DTRC_HOOK_HANGUP = 0,  //挂机状态
    DTRC_HOOK_PICKUP = 1,  //摘机状态
};

//VOX状态
enum
{
    DTRC_VOX_CLOSE = 0,   //VOX关闭
    DTRC_VOX_OPEN  = 1,   //VOX打开
};

//振铃状态
enum
{
    DTRC_RING_CLOSE = 0,  //不在振铃
    DTRC_RING_OPEN = 1,   //正在振铃
};

//#define MAX_LCD_LEN 255	//sc-6006
#define MAX_LCD_LEN 500	//sc-6006
#define MAX_DKEY_LEN 255
#define MAX_MSGBUF_LEN 255

//+++start+++ added by lgj for 24DST Release, 2007.01.15
#define MAX_LINE_LEN 50
#define MAX_LINE 3
//+++ end +++ added by lgj for 24DST Release, 2007.01.15

#pragma pack(1)

//+++start+++ added by lgj for 24DST Release, 2007.01.15

typedef struct tagPHONE_LCD
{
    char szLcd[MAX_LINE_LEN];
    UCHAR ucLineEndPos;
    UCHAR ucWriteCurPos;
}PHONE_LCD, *PPHONE_LCD;

//+++ end +++ added by lgj for 24DST Release, 2007.01.15

typedef struct tagDTRC_OP
{
    //BOOL bHwEnOpDTRC; //masked by yxh for DST, 2006.6.15
    char szLCDInfo[MAX_LCD_LEN];
//    UCHAR ucCurLCDEndPos;		//sc-6006
	WORD ucCurLCDEndPos;	//sc-6006
    char szDKeyInfo[MAX_DKEY_LEN];
    UCHAR ucCurDKeyEndPos;
    BOOL bIncomingCall;    //是否是呼入
    UCHAR ucCurAudioState;
    UCHAR ucCurHookState;
    UCHAR ucCurVoxState;
    UCHAR ucCurRingState;
// BOOL  bRcvCallerID;  //masked by lgj for Meridian bug, 2006.03.13
    BOOL bAllowAudioOpen;
    UCHAR ucCurMsg[MAX_MSGBUF_LEN];
    UCHAR ucCurMsgLen;
    //+++START+++ added by yxh for TOSHIBA, 2005.11.01
    UCHAR ucRcvLCDMode;
    //+++ END +++ added by yxh for TOSHIBA, 2005.11.01
    DWORD dwRingCount; //added by yxh for NEC DTP-32D-IU, 2005.11.08
    BOOL bRcvLCD;   //added by lgj for Meridian bug, 2006.03.13
    //+++START+++ added by yxh for Alcatel4300, 2005.12.27
    UCHAR ucRcvUpCas;
    UCHAR ucPreCas;
    //+++ END +++ added by yxh for Alcatel4300, 2005.12.27
    UCHAR ucLampVal;  //added by lgj for kxt-7630一直振铃 bug, 2006.07.18
    //+++start+++ added by lgj for NorStar,2006.11.06
    WORD wRingtime;
    BOOL bAllowRingClose;
    //+++ end +++ added by lgj for NorStar,2006.11.06
    //+++START+++ added by yxh for DST, 2006.6.15
    WORD wCallStep;
    //+++ END +++ added by yxh for DST, 2006.6.15
    //+++start+++ added by lgj for 24DST Release, 2007.01.15
    WORD wAudioNum;
    PHONE_LCD szPhoneLcd[MAX_LINE];
    //+++ end +++ added by lgj for 24DST Release, 2007.01.15
    //+++start+++ added by lgj for 北京强讯, 2007.06.25
    int nInitiator; //发起方 -1:电话机　0:没有发起 1:交换机
    UCHAR ucInitiatorNum;
    //+++ end +++ added by lgj for 北京强讯, 2007.06.25
    //+++start+++ added by lgj for 台湾hold按下后通道变空闲,2007.06.26
    BOOL bHoldPrs;
    BOOL bSpeakerLampOn;
    //+++ end +++ added by lgj for 台湾hold按下后通道变空闲,2007.06.26
    UCHAR PreLcdInfo;
	UCHAR ucToshibaRingCnt;		//added by wangfeng for 香港东芝DKT2020话机, 2009.11.05
}DTRC_OP, *PDTRC_OP;

#pragma pack()
#endif

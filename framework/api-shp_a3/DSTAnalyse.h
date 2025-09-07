//
//Copyright @2006, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：DSTAnalyse.h
//摘    要：数字电话录音卡使用SHRDecode.dll进行D信道信令分析模块结构变量定义
//
#ifndef __DSTANALYSE_H__
#define __DSTANALYSE_H__

#define MAX_LIGHT_NUM 20 //added by lgj for ChannelState prove, 2007.07.19
#define MAX_LIGHT_EVENT_NUM 40 //重复事件过滤

typedef struct tagLIGHT
{
    DWORD dwLightState;
    DWORD dwLightInfo;
}LIGHT, *PLIGHT;


#pragma pack(1)

typedef struct tagDSTANALYSE_INFO
{
    char szLCDInfo[MAX_LCD_LEN];
//    UCHAR ucCurLCDEndPos;		//sc-6006
	WORD ucCurLCDEndPos;	//sc-6006
    char szDKeyInfo[MAX_DKEY_LEN];
    UCHAR ucCurDKeyEndPos;
    UCHAR ucDstNumType;
    DWORD dwLampNum; //added by lgj for 上海涵易2616振铃出错, 2007.04.19
    //+++start+++ added by lgj for ChannelState prove, 2007.07.19
    BOOL  bHandSet; //FALSE 手柄挂机 TRUE:手柄摘机
    BOOL  bSpeakerLamp;//FALSE 免提灯免 TRUE:免提灯亮
    LIGHT Light[MAX_LIGHT_NUM];//灯信息
    //+++ end +++ added by lgj for ChannelState prove, 2007.07.19

    //+++START+++   added by yjl for SC-115 SC-107 SC-110, 2008.01.21
    DWORD state;

    bool panasonic_ring;
    WORD panasonic_outside_or_inside;
    bool panasonic_outside_ring;

    int panasonic_status;
    //+++ END +++   added by yjl for SC-115 SC-107 SC-110, 2008.01.21
	BOOL bStateRing;	//added by wangfeng for sc-3022, 2009.06.03
	BOOL bAvayaRing;	//added by wangfeng for sc-3850 越南AVAYA状态机
	BOOL bSpeakerBtnPressed;	//sc-4784
}DSTANALYSE_INFO, *PDSTANALYSE_INFO;

//重复事件过滤
typedef struct tagDSTEVENTREPEAT_LIGHT_INFO{
	WORD	wEventCode;
	UCHAR	ucLightNo;
	UCHAR	ucLightKind;
}DSTEVENTREPEAT_LIGHT_INFO, *PDSTEVENTREPEAT_LIGHT_INFO;

typedef struct tapDSTEVENTREPEAT_EVENTCODE_INFO{
	WORD	wEventCode;
}DSTEVENTREPEAT_EVENTCODE_INFO, *PDSTEVENTREPEAT_EVENTCODE_INFO;

typedef struct tagDSTEVENTREPEAT_SUBREASON_INFO{
	WORD	wSubReason;
}DSTEVENTREPEAT_SUBREASON_INFO, *PDSTEVENTREPEAT_SUBREASON_INFO;

typedef struct tagDSTEVENTREPEAT_BOOL_INFO{
	BOOL bOutput;
}DSTEVENTREPEAT_BOOL_INFO, *PDSTEVENTREPEAT_BOOL_INFO;

typedef struct tagDSTEVENTREPEAT_LCD_info{
	BOOL bOutput;
	UCHAR pucBuffer[DSTEVENT_BUFFER_MAXLEN];
}DSTEVENTREPEAT_LCD_INFO, *PDSTEVENTREPEAT_LCD_INFO;

typedef struct tagDSTEVENTREPEAT_FILTER_INFO{
	DSTEVENTREPEAT_LIGHT_INFO DSTEventRepeatLightInfo[MAX_LIGHT_EVENT_NUM];
	DSTEVENTREPEAT_LIGHT_INFO DSTEventRepeatLineLightInfo[MAX_LIGHT_EVENT_NUM];
	DSTEVENTREPEAT_EVENTCODE_INFO DSTEventRepeatHookInfo;
	DSTEVENTREPEAT_SUBREASON_INFO DSTEventRepeatAudioInfo;
	DSTEVENTREPEAT_EVENTCODE_INFO DSTEventRepeatMsgLightInfo;
	DSTEVENTREPEAT_EVENTCODE_INFO DSTEventRepeatSpeakerLightInfo;	
	DSTEVENTREPEAT_EVENTCODE_INFO DSTEventRepeatIntercomLightInfo;
	DSTEVENTREPEAT_EVENTCODE_INFO DSTEventRepeatSpeeddialLightInfo;
	DSTEVENTREPEAT_EVENTCODE_INFO DSTEventRepeatDNDLightInfo;
	DSTEVENTREPEAT_EVENTCODE_INFO DSTEventRepeatMuteLightInfo;
	DSTEVENTREPEAT_EVENTCODE_INFO DSTEventRepeatConferenceLightInfo;
	DSTEVENTREPEAT_EVENTCODE_INFO DSTEventRepeatFeatureLightInfo;
	DSTEVENTREPEAT_EVENTCODE_INFO DSTEventRepeatMicLightInfo;
	DSTEVENTREPEAT_EVENTCODE_INFO DSTEventRepeatAnswerLightInfo;
	DSTEVENTREPEAT_EVENTCODE_INFO DSTEventRepeatFlashBtnInfo;
	DSTEVENTREPEAT_BOOL_INFO DSTEventRepeatRingoffInfo;
	DSTEVENTREPEAT_LCD_INFO DSTEventRepeatLCDInfo;
}DSTEVENTREPEAT_FILTER_INFO, *PDSTEVENTREPEAT_FILTER_INFO;
//重复事件过滤

#pragma pack()
#endif

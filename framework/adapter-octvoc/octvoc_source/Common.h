#pragma once

//struct
#pragma pack(1)
typedef struct _tagOpenResource
{
	char szOCTIP[20];
//	unsigned long ulVocalloHostEthPort; //全部为0试试
}COpenResource,*PCOpenResource;

typedef struct _tagIPSideInfo
{
	unsigned short usRtpPortLow;  //x86下host序  小端在前
	unsigned short usRtpPortHigh;
	char  szHostIPAddr[20]; //host ip

	//这部分是用来初始化 NetworkResource 的 
	char szOctIPAddr[4][20];  //oct ip列表
//	unsigned long ulVocalloHostEthPort; //全部为0试试
	int nDtmfSendType;//0 rfc2833 2 带内
	int nDtmfPayload;//rfc2833的负载值

	int nSizeG711ALaw;
	int nSizeG711ULaw;
	int nSizeGSM;
	int nSizeG729;
	int nSizeG723;
	int nSizeIlbc;
	int nSizeG722;
	int nSizeAMR;
	int nSizeSilk;
	int nSizeOpus;
	int nSizeSilk_8K;
	int nSizeOpus_8K;

	int nRateG711ALaw;
	int nRateG711ULaw;
	int nRateGSM;
	int nRateG729;
	int nRateG723;
	int nRateIlbc;
	int nRateG722;
	int nRateAMR;
	int nRateSilk;
	int nRateOpus;
	int nRateSilk_8K;
	int nRateOpus_8K;
	int nRecModeEnable;

#if 0
	unsigned long  ulPktEncodingType;
	unsigned long  ulRtpPayloadType;
	char           szOctRtcpCname[100];
	char           szHostRtcpCname[100];
#endif
}CIPSideInfo,*PCIPSideInfo;

typedef struct _tagToneGeneratePara
{
	int nType;
	int nFrequency0;
	int nFrequency1;
	int nDuration;
	unsigned int ToneHandle;
}ToneGeneratePara;

typedef struct _tagToneGenerateCfg
{
	int nMaxToneParaUnit;
	ToneGeneratePara *pTGPara;
}ToneGenerateCfg;

#pragma pack()

enum
{
    SYSCMD_INTERRUPT,
	SYSCMD_SENDTONE,
	SYSCMD_STOPSENDTONE,
	SYSCMD_START_DETECTEDR2,
	SYSCMD_STOP_DETECTEDR2,
	SYSCMD_SET_TA_PARA,
	SYSCMD_START_TA,
	SYSCMD_STOP_TA,
		
	SYSCMD_INITIP,

	SYSCMD_INITTDM,

	SYSCMD_CLOSEOCT,	 
	
	SYSCMD_CONNECT_TERMS,
	SYSCMD_DISCONNECT_TERMS,

	SYSCMD_ACTIVE_RTP_SESSION,

	SYSCMD_STARTCAPTURE,
	SYSCMD_STOPCAPTURE,
	
	SYSCMD_START_RCVFSK,
	SYSCMD_STOP_RCVFSK,
	SYSCMD_SENDFSK,
	SYSCMD_STOP_SENDFSK,
	SYSCMD_START_DETECT_VOICE,
	SYSCMD_OPEN_EC,
	SYSCMD_CLOSE_EC,
	SYSCMD_OPEN_CapPacket,
	SYSCMD_CLOSE_CapPacket,
	SYSCMD_SET_OCT_SYSLOGLEVEL,
	SYSCMD_MODIFY_T38_ATTRIBUTE,
	SYSCMD_START_PLAY_LIST,
	SYSCMD_STOP_PLAY,
	SYSCMD_LOAD_DATA,
	SYSCMD_FREE_INDEX_DATA,
	SYSCMD_DEACTIVE_RTP_SESSION,
	SYSCMD_RESETIP,
	SYSCMD_RESETTDM,
	SYSCMD_STARTRECORDER,
	SYSCMD_STOPRECORDER,
	SYSCMD_NULL,
};

enum
{
	OCTCMD_INTERRUPT,
	OCTCMD_DETECTED_DTMF,
	OCTCMD_DETECTED_R2,
	OCTCMD_DETECTED_TONE,
	OCTCMD_FINISH_PLAY,
	OCTCMD_INITBOARD_CB,
	OCTCMD_CONNECT_TERMS_CB,
	OCTCMD_DISCONNECT_TERMS_CB,
	OCTCMD_DETECTED_FSK,
	OCTCMD_ACTIVE_RTP_SESSION_CB,
	OCTCMD_STARTCAPTURE_CB,
	OCTCMD_STOPCAPTURE_CB,
	OCTCMD_RESETOCT,
	OCTCMD_DEACTIVE_RTP_SESSION_CB,
	OCTCMD_GET_RTP_LOSTPACKET_CB,
	OCTCMD_NULL,
};

extern const int OCT_SUCCESS;
extern const int OCT_FAIL;


enum
{
	DTMF,
	TONE,
	FR2,//前向R2
	BR2,//后向R2
	FILE_BUF,
};

enum
{
	GENERATE_DIAL_TONE = 0, 
	GENERATE_ECHO_TONE = 1,
	GENERATE_BUSY_TONE = 2,
	GENERATE_END_TONE  = 3,
};

#if defined(SBC_500) || (SBC_1000)||defined(SBC60)
#define OCT_BOARD_NUM 1 //1块ip卡 1块120D
#else
#define OCT_BOARD_NUM 2 //1块ip卡 1块120D
#endif

#define IP_BOARD_ID   0
#define TDM_BOARD_ID  1

#define MAX_OCT_NUM 2

#if !defined(MARVELL_LINUX) || defined(MARVELL_A9_LINUX)
#define SGW_IP_CH_NUM  128
#define REAL_OCT_NUM 1
#else
#ifdef SBC_500

#if defined(SMG3064_FR)|| defined(SBO2000_FR)
#define SGW_IP_CH_NUM  16
#else 
#if defined(SR120)
#define SGW_IP_CH_NUM  256
#else
#define SGW_IP_CH_NUM  1024		//两片oct，每片512个通道。
#endif
#endif

#define REAL_OCT_NUM 2

#else
#ifdef SBC_1000
#define SGW_IP_CH_NUM  2048		//两片oct，每片1024个通道。
#define REAL_OCT_NUM 2
#else
#define SGW_IP_CH_NUM  512		//两片oct，每片256个通道。
#define REAL_OCT_NUM 2
#endif
#endif
#endif
//#define SGW_TDM_CH_NUM 30   //一块卡16 两块32

#ifndef MARVELL_LINUX
#define SGW_IP_CH_NUM  128
#else
#ifdef SBC_500
#ifdef SMG3064_FR
#define SGW_IP_CH_NUM  16
#else
#define SGW_IP_CH_NUM  1024		//两片oct，每片512个通道。
#endif

#else
#ifdef SBC_1000
#define SGW_IP_CH_NUM  2048		//两片oct，每片1024个通道。
#else
#define SGW_IP_CH_NUM  512		//两片oct，每片256个通道。
#endif
#endif
#endif

#ifdef SBC200
#define SGW_IP_CH_NUM  2048
#endif

#ifdef SBC60
#define SGW_IP_CH_NUM  128
#endif

#ifdef SMG2060L
#define SGW_IP_CH_NUM  128
#endif

#ifdef B60L
#define SGW_IP_CH_NUM  128
#endif

#ifdef UMG4EM
#define SGW_IP_CH_NUM  128
#endif


#define OCT_DEBUG

#ifdef OCT_DEBUG
#define OCT_ASSERT(expr) \
	do{\
		if(!(expr))\
		{\
			printf("assert fail at %s\n%d\n'%s'\n",__FILE__,__LINE__,#expr);\	
			abort();\
		}\
	} while(0)
#else
#define OCT_ASSERT(expr) {expr};
#endif

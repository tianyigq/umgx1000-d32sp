/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#define OCTVC1_OPT_DECLARE_DEFAULTS

/***************************  INCLUDE FILES  *********************************/

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Vocallo API header files */
#include "vocallo/cpp/octvc1_cpp_api.h"
#include "vocallo/cpp/octvc1_cpp_api_swap.h"
#include "vocallo/cpp/octvc1_cpp_default.h"
#include "vocallo/main/octvc1_main_api.h"
#include "vocallo/main/octvc1_main_api_swap.h"
#include "vocallo/main/octvc1_main_default.h"
#include "vocallo/main/octvc1_main_version.h"
#include "vocallo/net/octvc1_net_api.h"
#include "vocallo/net/octvc1_net_api_swap.h"
#include "vocallo/net/octvc1_net_default.h"
#include "vocallo/pkt_api/octvc1_pkt_api.h"
#include "vocallo/pkt_api/octvc1_pkt_api_default.h"
#include "vocallo/vspmp_voc/octvc1_vspmp_voc_api.h"
#include "vocallo/vspmp_voc/octvc1_vspmp_voc_api_swap.h"
#include "vocallo/vspmp_voc/octvc1_vspmp_voc_default.h"
#include "vocallo/octvc1_id2string.h"

/* Octasic applications' common header files */
#include "oct_common_conio.h"
#include "oct_common_macro.h"

/* Vocallo samples' common header files */
#include "octvocsamples_pkt_api_session.h"
#include "octvocsamples_string_utils.h"
#include "octvocsamples_main_api_stats.h"

#include "../../../common/platform/typedef.h"
#include "../../../common/mcmmn/mFIFO.h"

#include "Common.h"
/* Verbose OCTVC1 return code */
#define OCTVC1_RC2STRING_DECLARE
#include "vocallo/octvc1_rc2string.h"

#define FALSE 0
#define TREU 1
#define INVALID_HANDLE_VALUE  -1

/***************************  DEFINES  ***************************************/

/*
 * Voice termination profile index.
 */
#define cOCTVOCSAMPLES_TERM_PROFILE_INDEX 0

//#define SGW_TDM_CH_NUM 32
#define NUM_OF_ADDED_FAX_PORT 0

#define cOCTVEBAPI_PHY_0_MDIO_ADDRESS						(2)
/***************************  TYPE DEFINITIONS  ******************************/

/*
 * This structure contains application configuration data.
 */
typedef struct tOCTVOCSAMPLES_APP_CFG_TAG
{
    /* Packet API's physical network interfaces for commands and responses. */
    tOCT_UINT8          abyProcessorCtrlMacAddr[6];                             /* Processor control port's MAC address. */
    tOCT_UINT8          abyVocalloCtrlMacAddr[6];                               /* Vocallo control port's MAC address (port 0 or 1). */
    /* Host's settings. */
    tOCTVC1_UDP_ADDRESS HostRtpUdpAddress;                                      /* Host's RTP UDP address. */
    tOCTVC1_UDP_ADDRESS HostRtcpUdpAddress;                                     /* Host's RTCP UDP address. */
    char                szHostRtcpCname[cOCTVC1_NET_MAX_CNAME_LENGTH + 1];      /* Host's RTCP canonical name. */
    /* Vocallo's settings. */
    tOCT_UINT32         ulVocalloHostEthPort;                                   /* Vocallo host's Ethernet port (port 0 or 1). */
    tOCTVC1_IP_ADDRESS  VocalloHostIpAddr;                                      /* Vocallo host's IP address. */
    tOCTVC1_IP_ADDRESS  VocalloHostNetworkMask;                                 /* Vocallo host's network mask. */
    tOCT_UINT32         ulRtpMemberRtpUdpPort;                                  /* RTP member's RTP UDP port. */
    tOCT_UINT32         ulRtpMemberRtcpUdpPort;                                 /* RTP member's RTCP UDP port. */
    tOCT_UINT32         ulRtpPayloadType;                                       /* RTP member's RTP payload type */
    tOCT_UINT32         ulPktEncodingType;                                      /* RTP member's packet encoding type */
    char                szRtpMemberRtcpCname[cOCTVC1_NET_MAX_CNAME_LENGTH + 1]; /* RTP member's RTCP canonical name. */
    tOCT_UINT32		ulTxEnableSilenceSuppressionFlag;
    tOCT_UINT32		ulJitterBuffer;
    tOCT_UINT32		ulFskMode;
    tOCT_INT32		lDtmfEnergy;
    tOCT_INT32		lToneEnergy;
    tOCT_INT32		lEchoMask;
    tOCT_INT32		lDebugLevel;
    tOCT_INT32		lT38FaxRateManagement;
    tOCT_INT32		lT38EcmEnableFlag;
    tOCT_INT32		lT38FaxUdpEC;
    tOCT_INT32		lT38MaxBitRate;
    tOCT_INT32		lT38Version;
    tOCT_INT32		lFaxMode;
    tOCT_INT32		lPassThroughPayload;
	tOCT_INT32		lPlaylistEnergy;
	tOCT_INT32		lIPEnergy;
	tOCT_INT32		nEnableIPAGC;
    tOCT_INT32		lIPTxAgcEnergy;
    tOCT_INT32		lTDMEnergy;
	tOCT_INT32		nEnablePSTNAGC;
    tOCT_INT32		lTDMTxAgcEnergy;
	tOCT_INT32		l1100hzMinDurationMs;
	tOCT_INT32		l2100hzMinDurationMs;
	tOCT_UINT32		ulRxAdaptiveNoiseReductionFlag;
	tOCT_UINT32		ulRxJitterMode;
	tOCT_UINT32		ulRxJitterMinDelay;
	tOCT_UINT32		ulRxJitterUnderrunLead;
	tOCT_UINT32		ulRxJitterOverrunLead;
	tOCT_UINT32		ulRxJitterDelayDecreaseRatio;
	tOCT_UINT32		ulRxJitterDelayIncreaseMax;
	tOCT_INT32		lSilenceDetectFlag;			//是否开启静音检测
	tOCT_INT32 		lSilenceEnergyThreshold;	//静音检测能量门限
	tOCT_INT32 		lSilenceTimeThreshold;		//静音结案测时间门限
	tOCT_INT32		lDtmfOnTime;
	tOCT_INT32		lDtmfOffTime;
} tOCTVOCSAMPLES_APP_CFG, *tPOCTVOCSAMPLES_APP_CFG, **tPPOCTVOCSAMPLES_APP_CFG;

/*
 * This structure contains application context data.
 */
typedef struct tOCTVOCSAMPLES_APP_CTX_TAG
{
    tOCTVOCSAMPLES_PKT_API_INFO PktApiInfo;    /* Packet API information. */
    tOCTVC1_HANDLE              ahEthLinks[2]; /* Ethernet link handles. */
    tOCTVC1_HANDLE              hVocalloHost;  /* Vocallo host's handle. */
    tOCTVC1_HANDLE              hForwarder;        /* Forwarder's handle. */
    tOCT_UINT32                 ulForwarderFifoId; /* Forwarder's FIFO ID. */    
    tOCTVC1_HANDLE              hVocTerm;      /* Voice termination's handle. */
    tOCTVC1_HANDLE              hRtpSession;   /* RTP session's handle. */
    tOCT_UINT32                 ulRtpMemberId; /* RTP member's ID. */
    tOCTVC1_HANDLE_OBJECT       hUserTone[12];
//    tOCT_UINT32		 	uEchoRingCnt;
//    tOCT_UINT32			uBusyToneCnt;
//    tOCT_UINT32			uDialToneCnt;
//    tOCT_UINT32			uNoVocCnt;
} tOCTVOCSAMPLES_APP_CTX, *tPOCTVOCSAMPLES_APP_CTX, **tPPOCTVOCSAMPLES_APP_CTX;

/*
* This structure defines a DTMF tone.
*/
typedef struct tOCTVOCSAMPLES_DTMF_TONE_TAG
{
    tOCT_UINT8  byDigit;      /* Digit associated with the DTMF tone. */
    tOCTVC1_TONE_ID_ENUM ulToneId;     /* Tone Identifier. */
} tOCTVOCSAMPLES_DTMF_TONE, *tPOCTVOCSAMPLES_DTMF_TONE, **tPPOCTVOCSAMPLES_DTMF_TONE;

/***************************  CONSTANTS  *************************************/

/*
 * DTMF tone lookup table.
 */
const tOCTVOCSAMPLES_DTMF_TONE g_aDtmfToneLut[] =
{
    { 1, cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_1 }, { 2, cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_2 }, 
    { 3, cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_3 }, { 4, cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_4 },
    { 5, cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_5 }, { 6, cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_6 },
    { 7, cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_7 }, { 8, cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_8 },
    { 9, cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_9 }, { 0, cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_0 },
    { 10, cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_A }, { 11, cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_B },
    { 12, cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_C }, { 13, cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_D },
    { 14, cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_STAR }, { 15, cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_POUND }
};

/*
 * FR2 tone lookup table.
 */
const tOCTVOCSAMPLES_DTMF_TONE g_aFkR2Lut[] = 
{
	{ 1  , cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY1  },
	{ 2  , cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY2	 },						
	{ 3  , cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY3	 },						
	{ 4  , cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY4	 },						
	{ 5  , cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY5	 },						
	{ 6  , cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY6	 },						
	{ 7  , cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY7	 },						
	{ 8  , cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY8	 },						
	{ 9  , cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY9	 },						
	{ 10 , cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY10 },						
	{ 11 , cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY11 },							
	{ 12 , cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY12 },							
	{ 13 , cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY13 },							
	{ 14 , cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY14 },							
	{ 15 , cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY15 }
};
/*
 * BR2 tone lookup table.
 */
const tOCTVOCSAMPLES_DTMF_TONE g_aBkR2Lut[] = 
{
	{ 1  , cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY1  },
	{ 2  , cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY2	 },						
	{ 3  , cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY3	 },						
	{ 4  , cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY4	 },						
	{ 5  , cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY5	 },						
	{ 6  , cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY6	 },						
	{ 7  , cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY7	 },						
	{ 8  , cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY8	 },						
	{ 9  , cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY9	 },						
	{ 10 , cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY10 },						
	{ 11 , cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY11 },							
	{ 12 , cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY12 },							
	{ 13 , cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY13 },							
	{ 14 , cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY14 },							
	{ 15 , cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY15 }
};


#define cOCTVOCSAMPLES_NUM_DTMF_TONES (sizeof(g_aDtmfToneLut) / sizeof(g_aDtmfToneLut[0]))
#define cOCTVOCSAMPLES_NUM_FR2_TONES (sizeof(g_aFkR2Lut) / sizeof(g_aFkR2Lut[0]))
#define cOCTVOCSAMPLES_NUM_BR2_TONES (sizeof(g_aBkR2Lut) / sizeof(g_aBkR2Lut[0]))

/***************************  GLOBAL VARIABLES  ******************************/

/*
 * Application configuration data.
 *
 * Note: The values used in this sample are provided as a guide for supplying
 *       the real values in the actual system.
 */
tOCTVOCSAMPLES_APP_CFG g_AppCfg =
{
    /* Packet API's physical network interfaces for commands and responses. */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },                            /* Processor control port's MAC address. */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },                            /* Vocallo control port's MAC address (port 0 or 1). */
    /* Host's settings. */
    //{ { cOCTVC1_IP_VERSION_ENUM_4, { 0xC0A80064, 0, 0, 0 } }, 49152 }, /* Host's RTP UDP address [192.168.0.100:49152]. */
    { { cOCTVC1_IP_VERSION_ENUM_4, { 0xC97B7335, 0, 0, 0 } }, 49152 }, /* Host's RTP UDP address [201.123.115.53:49152]. */
    //{ { cOCTVC1_IP_VERSION_ENUM_4, { 0xC0A80064, 0, 0, 0 } }, 49153 }, /* Host's RTCP UDP address [192.168.0.100:49153]. */
    { { cOCTVC1_IP_VERSION_ENUM_4, { 0xC97B7335, 0, 0, 0 } }, 49153 }, /* Host's RTCP UDP address [201.123.115.54:49153]. */
    "host@octasic.com",                                                /* Host's RTCP canonical name. */
    /* Vocallo's settings. */
    1,                                                                 /* Vocallo host's Ethernet port (port 0 or 1). */
    //{ cOCTVC1_IP_VERSION_ENUM_4, { 0xC0A80040, 0, 0, 0 } },            /* Vocallo host's IP address [192.168.0.64]. */
    { cOCTVC1_IP_VERSION_ENUM_4, { 0xC97B7336, 0, 0, 0 } },            /* Vocallo host's IP address [201.123.115.54]. */
    { cOCTVC1_IP_VERSION_ENUM_4, { 0xFFFFFF00, 0, 0, 0 } },            /* Vocallo host's network mask [255.255.255.0]. */
    49152,                                                             /* RTP member's RTP UDP port. */
    49153,                                                             /* RTP member's RTCP UDP port. */
    0,                                                                 /* RTP member's RTP payload type */
    cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_U_LAW,                              /* RTP member's packet encoding type */
    "rtp_member@octasic.com",                                           /* RTP member's RTCP canonical name. */
    cOCT_TRUE,
};

const char szOctRtcpCname[]           = "host@octasic.com";
const char szHostRtcpCname[]          = "rtp_member@octasic.com";
//const unsigned long ulPktEncodingType = cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW;
//const unsigned long  ulRtpPayloadType = 8;
enum
{
	NO_RESULT,
	DIAL_TONE,
	BUSY_TONE,
	BUSY_TONE1,
	BUSY_TONE2,
	BUSY_TONE3,
	ECHO_RING_TONE,
	ECHO_NOVOC_TONE,
	NOVOC_TONE,
    G168_1100,
    G168_2100,
    V21_FLAG,
};

enum
{
    CHKTONE_NO_RESULT,
    CHKTONE_DIALTONE,
    CHKTONE_BUSYTONE,
    CHKTONE_ECHOTONE,
    CHKTONE_ECHO_NOVOICE,
    CHKTONE_NOVOICE,
    CHKTONE_G168_1100,
    CHKTONE_G168_2100,
    CHKTONE_V21_FLAGS,
    CHKTONE_VOICE,
    CHKTONE_VOICEF1,
    CHKTONE_VOICEF2,
    CHKTONE_APPOINTEDTONE,  //added by yxh for user-defined tone, 2004.10.28

    PWR_NOVOICE, //9
    PWR_TONE,  //10
    PWR_VOICEF1,
    PWR_VOICEF2,
    PWR_VOICE,

    STA_WAIT_HIGH,
    STA_COUNT_HIGH,
    STA_COUNT_LOW,


    SFILTER_DETECT_HIGH,
    SFILTER_DETECT_LOW
};

enum                    
{                       
    T38_VERSION,        
    T38_MAX_RATE,
    T38_RATE_MANAGEMENT,
    T38_UDP_EC,  
    T38_NULL,       
};

enum
{
    VBD_MODE, 
    T38_MODE, 
    DISABLE,  
};

enum
{
	PCM8 = 1,
	A_LAW = 6,
	U_LAW = 7,
	PCM16 = -2,
	VOX = 23,
	/*下面两个格式A3似乎不支持*/
	WAV = 24,
	G726 = 25,
};


typedef struct tOCTVOCSAMPLES_DEV_PORT_INFO_TAG
{
    tOCT_UINT8  abyPort0MacAddr[6]; /* Vocallo device's port 0 MAC address. */
    tOCT_UINT32 fIsPort0Reachable;  /* Flag: cOCT_TRUE if port 0 is reachable. */
    tOCT_UINT8  abyPort1MacAddr[6]; /* Vocallo device's port 1 MAC address. */
    tOCT_UINT32 fIsPort1Reachable;  /* Flag: cOCT_TRUE if port 1 is reachable. */
} tOCTVOCSAMPLES_DEV_PORT_INFO, *tPOCTVOCSAMPLES_DEV_PORT_INFO, **tPPOCTVOCSAMPLES_DEV_PORT_INFO;

typedef struct tOCTVOC_PKT_API_INFO_TAG
{
    tPOCTVC1_PKT_API_INST pPktApiInst;          /* Packet API instance. */
    tPOCTVC1_PKT_API_CNCT pPktApiCnct;          /* Packet API connection. */
    tPOCTVC1_PKT_API_SESS pPktApiSess;          /* Packet API session. */
    tOCT_UINT32           ulPktApiCnctPortIdx;  /* Packet API connection port index. */
} tOCTVOC_PKT_API_INFO, *tPOCTVOC_PKT_API_INFO, **tPPOCTVOC_PKT_API_INFO;

typedef struct tOCTVOC_APP_CTX_TAG
{
    tOCTVOC_PKT_API_INFO        PktApiInfo;    /* Packet API information. */
    tOCTVC1_HANDLE              ahEthLinks[2]; /* Ethernet link handles. */
    tOCTVC1_HANDLE              hVocalloHost;  /* Vocallo host's handle. */
    tOCTVC1_HANDLE              hForwarder;        /* Forwarder's handle. */
    tOCT_UINT32                 ulForwarderFifoId; /* Forwarder's FIFO ID. */ 
	
	tOCTVC1_HANDLE_OBJECT       hUserTone[12];
	tOCT_UINT32                 ulVocalloHostEthPort;
	tOCTVC1_HANDLE_OBJECT       hPlayTone;
	
//    tOCT_UINT32		 	uEchoRingCnt;
//    tOCT_UINT32			uBusyToneCnt;
//    tOCT_UINT32			uDialToneCnt;
//    tOCT_UINT32			uNoVocCnt;
    tOCT_UINT32                    ulTracingActiveFlag;     /* Tracing enable flag. */
    tOCTVC1_MAIN_TRACING_MODE_ENUM ulTracingMode;           /* Tracing mode. */
    tOCTVC1_MAIN_TRACING_TYPE_ENUM ulTracingType;           /* Tracing type. */
    tOCTVC1_HANDLE_OBJECT          ahBuffer[cOCTVC1_MAIN_TRACING_START_MAX_NUM_BUFFER]; /* Vocallo buffer handle. */
    tOCT_UINT32                    ulBufferSize;            /* Vocallo buffer size in bytes. */
    FILE                           *hPcapFile;              /* Pcap file handle. */
	ToneGenerateCfg				TGCfg[GENERATE_END_TONE];
} tOCTVOC_APP_CTX, *tPOCTVOC_APP_CTX, **tPPOCTVOC_APP_CTX;
//tOCTVOC_APP_CTX g_AppCtx;

unsigned char byOctMac[2][6]  = {0};
unsigned char byHostMac[6] = {0};

struct _OCT_BRDINFO;
typedef struct _OCT_BRDINFO OCT_BRDINFO;
typedef struct _OCT_BRDINFO* POCT_BRDINFO;

typedef void (*PSYSTOOCT_CMD_ROUTINE)(
    POCT_BRDINFO,
    PFIFOMSGITEM
);

typedef struct _BCH_INFO
{
    WORD  wBCh;    
//tdm
    tOCTVC1_HANDLE hVocTerm;
//ip
//	tOCTVC1_HANDLE hVocTermIP;
	tOCTVC1_HANDLE hRtpSession;
	tOCT_UINT32    ulRtpMemberId;
//
    int nRcv;
    BOOL bDetectToneEn;
    int uBusyToneCnt[4];
	int nBusyToneT1[4];
    int uEchoRingCnt;
    int uDialToneCnt;
    int uNoVocCnt;
	struct
    {
	    tOCTVC1_HANDLE_OBJECT BufferId;
	    unsigned int BufferLength;
	    int PlayType;
	    long dwHighLevelKeepTime;
	    long dwLowLevelKeepTime;
	    int ToneType;
    }PlayOutInfo;
	
    int nDtmfTone;
    int nToneType;
    tOCTVC1_HANDLE_OBJECT ulDtmfTone;
    int nDT_Tone;
    long dwHighLevelKeepTime;
    long dwLowLevelKeepTime;
    int nBId;
    WORD *pwFskData;
    int nFskLen;
    POCT_BRDINFO pB;
    DWORD dwIntCnt;
	DWORD dwLastBusyToneTime;

	struct
	{
		unsigned short usRtpPort;
		unsigned short usRtcpPort;
		unsigned long  ulHostIPAddr;
//		BOOL           bActive;
	}RtpMemberInfo;

	/*此节用于静音检测*/
	int nCurrentEnergy;
	int nDetectionCnt;
	int nAverageEnergy;
	int nValidEnergyCnt;
	unsigned char ucDetectionState;
	int nEnergyDValue;
	int nCumulationEnergy;
	int nTmpEnergy[4];
	int nSilenceDuration;
	struct timeval timeSilenceStart;
	struct timeval timeSilenceCurrent;
	BOOL bSendDetectedEnergyCmd;


	int nConnectCh;
    int nConnectBCh;  //
    int nConnectBId;  //Board
    BOOL bCaptureFlag;
    BOOL bEcOpen;
    int nOperState;
    BOOL bDetectFaxTone;
	int octid;
	FILE*  pfTapData;
	BOOL   bHaveTapData;
	int ndetecteTonetype;//for r2 -1 未开启检测任何东西，0：检测DTMF 1：检测 R2 
	int chts;	//记录下ch的ts和pcm用于重建
	int pcm;
	unsigned long ulEncodingCode;
	int nRtpPayload;	//RTP format flag
	int nOctPayload;	//oct rtp payload flag
	BOOL bCloseFail;


}BCH_INFO, *PBCH_INFO;

struct _OCT_BRDINFO
{
    HANDLE hDevice;
    PSYSTOOCT_CMD_ROUTINE pSysToOctCmdRoutine[SYSCMD_NULL];
    PFIFOQUEUE pQ_SysToOct;
    PFIFOQUEUE pQ_OctToSys;
    int nBId;
    PBCH_INFO pChInfo;
    DWORD dwIntCount;
	int nDtmfSendType;
	int nDtmfPayload;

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

	DWORD dwRunCount;
};

typedef struct _MMAP_ADDR
{
    PFIFOQUEUE pQ_SysToOct;
    PFIFOQUEUE pQ_OctToSys;
}MMAP_ADDR;

typedef struct _T38_ATTR
{
    tOCT_UINT32  ulFaxVersion;
    tOCT_UINT32  ulFaxMaxRate;
    tOCT_UINT32  ulFaxRateManagement;
    tOCT_UINT32  ulFaxEccType;
    tOCT_UINT32  ulPortDiffer;
    //tOCT_UINT32  ulOperState; 这个不属于传真属性，传真状态没必要记录，传真-语音状态切换由其他函数完成
}T38_ATTR;

typedef struct _PLAY_BUF
{
	unsigned int handle;
	unsigned int len;
	int format;
} PLAY_BUF;


char *term_stat[4] = {"INVALID","VOICE","VB_DATA","FAX_RELAY"};
char *fax_stat[12] = {"NONE","IDLE","PREPARE","NEGOTIATING","TRAINR","TRAINT","CONNECTED","EOP","PROCINTERRUPT","EOF","PI","DISCONNECT"};

//temp function
extern tOCT_UINT32	OctOsalGetTimeMs( tOCTOSAL_CONTEXT f_Context );
//function

int GetOctMac(tPOCTVOC_PKT_API_INFO pApiInfo,char* pOctMac);

//instance
int InitOctInstance(tPOCTVOC_PKT_API_INFO pApiInfo,char* szHostMAC);

//connection
int InitOctConnection(tPOCTVOC_PKT_API_INFO pApiInfo,int octid);

//session
int InitOctSession(tPOCTVOC_PKT_API_INFO pApiInfo);

int Close_OctBoard();

int Init_OctBoard();

//export functions
//int OCTInitApplication(char* szHostMAC);

int OCTCloseApplication(int octid);

int OCTOpenNetworkResources(PCOpenResource openS,int octid);

int OCTCloseNetworkResources(int octid);

int OCTCreate_IPSide(PCIPSideInfo pIPInfo);

int OCTClose_IPSide();

int OCTClose_TDMSide(int nBId);

int OCTCreate_TDMSide(int nBId,unsigned int* ts, int nPayload, int nCardType,int nAuthPCM);

int OCTConnectTerms(int nBId1,int ch1,int nBId2,int ch2);

int OCTDisconnectTerms(int nBId1,int ch1,int nBId2,int ch2);

int OctGetFaxStat(PBCH_INFO pCh);

int OctFreeBuf(int octid, int index);


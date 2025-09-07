#if !defined(HWDLL_H__A0AE2190_1232_11d7_A074_00E04C68629B__INCLUDED_)
#define HWDLL_H__A0AE2190_1232_11d7_A074_00E04C68629B__INCLUDED_


#ifdef OS_MSWIN
#include <windows.h>
#include <windowsx.h>
#include <winioctl.h>
#include <stdio.h>
#include <conio.h>
#include <mmsystem.h>
#pragma comment(lib,"winmm.lib")
#endif

#ifdef OS_MSWIN
#include "..\Mcmmn\mFIFO.h"
#include "..\Mcmmn\mSTCT.h" //add by wangjiang 2002.11.14
#elif defined(OS_UNIX)
#include "platform/compat.h"
#include "common/mcmmn/mFIFO.h"
#include "common/mcmmn/mSTCT.h"
#endif

#ifdef WIN32
#define SynsSem HANDLE
#endif
/*
enum{
 ANALOG_CH=0,
 INTER_CH=1,
 USER_CH=2,
 REC_CH=3,
 SS1_CH=4,
 FAX_CH=5,
 SS7_CH=6,
 ISDN_USER_CH=7,
 ISDN_NET_CH = 8,
 SOFTFAX_CH = 9
};
*/

#define MAX_LEN  30
//#define BUF_SIZE 768
#define PCM_LEN  192
#define ADPCM_LEN 768
#define MAX_CARD_NUM 20
#define MAX_REAL_CARD_NUM (MAX_CARD_NUM + 2)	//added by netwolf for SynIPR，不能改变原先太多东西,2011.05.20
#define  MAX_PCM_NUM  4
#define MAX_MP3CH_NUM 16
#define MAX_GSMCH_NUM 16 //added by cxq for gsm, 2006.12.26

#pragma pack(1)

typedef struct _HWDLL_RCVFSK
{
    DWORD  dwTotalBytes;
    int   nStep;
    FIFOQUEUE RxFskQ;
}HWDLL_RCVFSK, *PHWDLL_RCVFSK;


typedef struct _HWDLL_REC
{
    int   nDfltFormat; //缺省录音格式
    int   nMixerRecVol;
    //BOOL  bAGC;	//masked by wangfeng for sc-4650, 2010.04.30
	int nAGCSwitch;	//added by wangfeng for sc-4650, 2010.04.30
    char  szDtmfStopRecCharSet[17]; // DTMF停录音字符集
    UCHAR  ucHangupStopRec; //对方挂机停录音开关

    LPBYTE  pBuf;
    DWORD  dwSize;
    DWORD  dwRecOffset;
    DWORD  dwReadOffset;

    DWORD  dwTotalBytes;
    int   nStep;
    PVOC_FIFOQUEUE pVQ_SysChToDll;

    int   nMp3RecVol;
    BOOL  bMp3AGC;

    LPBYTE  pMP3Buf;
    DWORD  dwMP3Size;

    DWORD  dwMP3RecOffset;
    DWORD  dwMP3TotalBytes;
    int   nMP3Step;
    DWORD  dwBadDataLen;
    int   nRecFromBus; //added by xxh for 10f, 2004.5.16

    int   nGsmStep;//added by cxq for gsm, 2006.12.26

	//+++start+++	added by wangfeng for synIPR, 2011.06.21
	BOOL bHangupStopRec;
	BOOL bEnableInBandDTMFChk;
	int nRecorderMixerType;
	int nRecorderPriVlm;
	int nRecorderSecVlm;
	//+++ end +++	added by wangfeng for synIPR, 2011.06.21

    void (*pfn_reclisten)(int nBId, int nBCh, LPBYTE pBuf, DWORD dwSize);
    int   nRecFmt;
}HWDLL_REC, *PHWDLL_REC;


typedef struct _HWDLL_PLAY
{
    UCHAR   ucDfltFormat;
    BOOL   bDSPF;
    BOOL   bBISPF;
    UCHAR   ucHangupStopPly;
    char   szDtmfStopPlyCharSet[17];
    DWORD   dwTotalBytes;
    DWORD   dwSysFreeBytes;
    UCHAR   bFirstData; //added by xxh for multi thread play, 2006.6.29

    PVOICEIOINFO pPlayBufferInfo;
    UCHAR   ucPlayStep;
    PVOC_FIFOQUEUE pVQ_DllChToSys;
}HWDLL_PLAY, *PHWDLL_PLAY;


typedef struct _HWDLL_TONE
{
    int  nF1Gain;
    int  nF2Gain;
    WORD wF1Freq;
    WORD wF2Freq;
}HWDLL_TONE, *PHWDLL_TONE;

//+++START+++ added by helei, merged by jyp,2006.10.13

typedef struct _HWDLL_STRM_IP_INFO
{
    PVOC_FIFOQUEUE  pVQ_Strm;
    int    nCodec;
    UCHAR   ucStep;
    PDWORD   pdwUser;
    DWORD   dwSysFreeBytes; // for down stream
    DWORD   dwSysDataBytes; // for up stream
// HANDLE   hFile;   // 测试文件
    DWORD   dwPackLen;  // 包数据量：A_LAW/U_LAW-240, G729A-60
    DWORD   dwIntCnt;  //

    //+++START+++ added by helei, merged by jyp for voip-group,2007.1.12
    HANDLE   hLog;
    //+++ END +++ added by helei, merged by jyp for voip-group,2007.1.12

}HWDLL_STRM_IP_INFO, *PHWDLL_STRM_IP_INFO;

typedef struct _HWDLL_CHN_IP_INFO
{
    HWDLL_STRM_IP_INFO dwnStrm;
    HWDLL_STRM_IP_INFO upStrm;
    UCHAR      ucDTMFRcvMode; // 0 - inband; 1 - outband, 2006.09.14
    int       nChType;
//++++start++++ modified by jyp for VOIP, UCHAR的值不能大于255 2007.6.26
// UCHAR      ucRTPPackLen;
    WORD      wRTPPackLen;
//+++++end+++++ modified by jyp for VOIP, UCHAR的值不能大于255 2007.6.26
    UCHAR      ucRTPPackLen_G729;
// UCHAR      ucRTPRcvPackLen_G729;
// UCHAR      ucRTPSndPackLen_G729;
    FIFOQUEUE     FQDwnStrm;
    UCHAR      szDwnStrmBuf[513]; //added by helei, merged by jyp for voip-group,2007.4.19
}HWDLL_CHN_IP_INFO, *PHWDLL_CHN_IP_INFO;

//+++ END +++ added by helei, merged by jyp,2006.10.13

typedef struct _HWDLL_CHINFO
{
    UCHAR  ucChType;
    HWDLL_REC Rec;
    HWDLL_PLAY Play;
    HWDLL_TONE Tone;
    HWDLL_RCVFSK RcvFsk;
    UCHAR  ucDtmfSensitive;
    WORD  wDtmfAmp;
    UCHAR  ucIsMagnetModule;
    UCHAR  ucUserSendPolarEn;
    UCHAR  ucStopTxDialToneOnDtmf;
    UCHAR  ucAutoSendDialTone;
    UCHAR  ucHangupDtrmVoltage;
    UCHAR  ucCallerIdStyle;

    PFIFOQUEUE pFaxRxQ;
    PFIFOQUEUE pFaxTxQ;


    UCHAR ucRxR2FilterTime;
    UCHAR ucAdaptiveFilter;
    WORD wDelayFilterSize;
    UCHAR ucRecBack;

    UCHAR ucUnimoduleState; //模块卡
    WORD wUserHookFilterTime; //模块卡
    UCHAR ucRcvDtmfOnIdle; //模块卡
    UCHAR ucIgnoreLineVoltage; //模块卡
    UCHAR ucMicGain;
    WORD wTxDtmfOnTime;
    WORD wTxDtmfOffTime;

    UCHAR ucBargeInSens;  //add by wangjiang 2003.5.29
    WORD wBargeInDtrmTime; //add by wangjiang 2003.5.29

    UCHAR ucSpeakVlm;   //add by wangjiang for 10楼设置总线连接音量 2003.7.23

    UCHAR   ucDisablePolarReverse;//add by ouyang for 增加判断远端挂机检测条件设置 2003.7.15
    UCHAR ucAlwaysDetectBI;

    WORD wPeakBW; 

    
    UCHAR ucInVoiceToBus;
    UCHAR ucClearInVoiceOnRxDtmf;
    
    //+++START+++ added by yushu for 060808-BUG-上海灵讯-8B模拟卡多个外线通道在同一会议组时其中一个通道挂机，板卡检测到忙音后其他通道会误检测到忙音, 2006-11-7
    UCHAR ucClearInVoiceOnRx450Hz;
    //+++ END +++ added by yushu for 060808-BUG-上海灵讯-8B模拟卡多个外线通道在同一会议组时其中一个通道挂机，板卡检测到忙音后其他通道会误检测到忙音, 2006-11-7

    UCHAR bNoModuleChBusRec;  //added by xxh for 10f, 2004.5.16
    UCHAR ucMixerResToBus; 

    //+++START++++ appended by cqb for 过滤语音中误判的DTMF , 2004.11.01
    UCHAR   ucHighAndLowFreqEnScale;
    UCHAR ucDualAndAllFreqEnScale;

	//add by cy for sc-5976 at 2011-3-15 begin
	UCHAR ucMFDualAndAllFreqEnScale;
	UCHAR ucMFFreqOffset;
	UCHAR ucDTMFFreqOffset;
	//add by cy for sc-5976 at 2011-3-15 end
    //+++END++++ appended by cqb for 过滤语音中误判的DTMF , 2004.11.01
    int  wConfMode;

    //+++START+++ added by yxh for 2B+D, 2005.01.26
    int nGroup1DownVolume;
    int nGroup1UpVolume;
    int nGroup2DownVolume;
    int nGroup2UpVolume;
    //+++ END +++ added by yxh for 2B+D, 2005.01.26
    UCHAR ucFskEchoCancDelay; //added by xxh for FskEchoCancelDelay, 2005.1.10

    //+++START+++ added by LCL for ChBank, 2005.06.02
    UCHAR ucRingHook;
    //+++ END +++ added by LCL for ChBank, 2005.06.02

    //+++START+++ added by yxh for Siemens AC, 2005.07.15
    UCHAR ucPhoneType;
    //+++ END +++ added by yxh for Siemens AC, 2005.07.15
	UCHAR ucChannelSet;		//added by wangfeng for SC-3566, 2009.09.18
    UCHAR ucEnableRecChTA; //added by xxh for 上海复原 录音功能, 2005.10.14

    //+++START+++ added by LCL for support CAS, 2006.01.05
    UCHAR ucCBChannelType;  //通道类型定义
    //+++ END +++ added by LCL for support CAS, 2006.01.05

    int   nListenVlmInConf; //added by xxh for SetListenVlmInConf, 2005.11.16
    UCHAR ucFilterInvalidCID; //added by xxh for Erroneous Fsk CID, 2006.6.29
    WORD usFSKMinGate;  //added by lgr for 上海凌汛收取主叫号码错误 2007.1.18
    int  pcm;		//板卡上的pcm编号，与逻辑pcm编号无关，CHBANK也有此值
    int  ts;
    int  ch_pcm;	//对应板卡上的pcm的时序号，与逻辑pcm编号无关，CHBANK也有此值
    //+++START+++ added by helei, merged by jyp,2006.10.13
    HWDLL_CHN_IP_INFO chIpInfo;
    //+++ END +++ added by helei, merged by jyp,2006.10.13

    UCHAR ucAnalogToRec; //added by xxh for Analog to Rec, 2007.3.22

    int  nNoContact;//存放会议中的屏蔽通道号//added by xxh for setcontact in conf, 2007.11.25

	int	nAppendWith;	//存放虚拟传真通道与真实语音通道的对应关系，2010.12.03
	BOOL bWorking;		//虚拟通道正在使用中，2010.12.13
	int nConnect;		//虚拟通道正与其他通道绑定中

#ifdef SEND_LENGTH_STATIC
	LONGLONG	nSendLength;
	LONGLONG	nSendNum;
	int			nSendLoop;
#endif
}HWDLL_CHINFO, *PHWDLL_CHINFO;

typedef struct _CM_PARTIAL_PCM_DESCRIPTOR
{
    union
    {

        struct
        {
ULONG PcmClockMode: 2;
ULONG PcmLinkType: 1;
ULONG Twitter14ms: 1;
ULONG ADICtrl: 1;
ULONG RcvEqualizerPlus: 2;
ULONG Reserved: 1;
ULONG TwitterCtrl: 8;
        }PcmWorkModeCtrl;

        DWORD dwPcmWorkMode;
    }u;
    UCHAR ucPcmSSx;
    UCHAR ucUseTimeSlot16;
    DWORD dwEnableAutoCall;
    DWORD dwAutoCallDirection;
    DWORD  nSs7SignalingTS;
	DWORD  nSs7MyCtrl; 
//+++START+++  modified by yushu for 061207 - NEW - 企网信息 - 需要提供16E1-8E1链路告警信息, 2007-01-08
    int AutomaticAisGeneration;
    int AutomaticRaiGereration;
//+++ END +++  modified by yushu for 061207 - NEW - 企网信息 - 需要提供16E1-8E1链路告警信息, 2007-01-08

    int   nMaxChOnPcm;
    int   nTsToBCh[32];
    DWORD  dwSs7CircuitMap;

	int		nStartBCh;

}CM_PARTIAL_PCM_DESCRIPTOR, *PCM_PARTIAL_PCM_DESCRIPTOR;

typedef struct _CM_FULL_PCM_DESCRIPTOR
{
    UCHAR Count;
    CM_PARTIAL_PCM_DESCRIPTOR PartialDescriptors[1];
}CM_FULL_PCM_DESCRIPTOR, *PCM_FULL_PCM_DESCRIPTOR;

enum
{
    T8,
    T16A,
    T16B,
    DIGITAL,
    R16A,  //added by yxh for 2B+D, 2004.12.07
    //T120A,      //added by LCL for ChBank, 2005.06.02
    T4,         //added by mengjin for USB,2005.8.18
    V240A,  //added by xxh for support shv, 2006.8.30
    R24A,  //added by lgj for 24DST Release, 2007.01.15
	SHN_SERIALS,			// added by helei, merged by jyp,2006.10.13
    ATP24A,  //added by cxq for ATP-24A/PCI, 2008.01.29
	PCM32,
	SHF4D,
	IPR_SOFT,	//added by netwolf for SynIPR,2011.05.23
};
//+++START+++ added by helei, merged by jyp,2006.10.13
typedef int (WINAPI * _TxIPDataToRtp)(PDWORD pdwTxUser,  int nCoderType, BYTE * pBuffer, int nLength);
typedef int (WINAPI * _RxIPDataFromRtp)(PDWORD pdwRxUser,  int nCoderType, BYTE * pBuffer, int nLength);  // added by helei, merged by jyp,2006.11.29

typedef struct _HWDLL_BRD_IP_INFO
{
    USHORT    usCHN_IP_DwnStrmQueueLen;
    USHORT    usCHN_IP_UpStrmQueueLen;
    USHORT    usCHN_IP_DwnStrmQueueLen_G729;
    _TxIPDataToRtp  txIPDataToRtp;
    _RxIPDataFromRtp rxIPDataFromRtp;
}HWDLL_BRD_IP_INFO, *PHWDLL_BRD_IP_INFO;



#pragma pack()
typedef struct _HWDLL_BRDINFO
{
	struct _HWDLL_BRDINFO_MAPTO_KERNEL kernel_output;

#ifdef OS_UNIX
    UCHAR uKnlBId;
#endif
#ifdef OS_MSWIN
    LPOVERLAPPED uKnlBId;
#endif

	BOOL	bDSTRecRawData;//add by yy fro SC-5953
	WORD	wRingHook;
    BOOL    bEnable;
    int     nBIdToPciId;
    WORD    wMaxBCh;
    PCM_FULL_PCM_DESCRIPTOR pPcmInfo;
    unsigned char  DefaultToneCheckState;
    HANDLE    hDevice;

    CRITICAL_SECTION csQ_DllToSys;
    POP_BUS    pOpBus;  //数字卡总线结构
    POP_TB_BUS   pOpTBus; //模拟卡总线结构 //add by wangjiang 2003.6.7
    POP_HDC_BUS   pOpHDCBus; //16E1高密度卡(HDC)总线结构 //added by yxh for 16E1 Init, 2004.05.28
    POP_N_BUS   pOpNBus; //IP卡总线结构, add by helei, merged by jyp,
	POP_SHF_BUS	pOpSHFBus;	//SHF总线结构

    PHWDLL_CHINFO  pHwDllChInfo;
    USHORT    usCHN_PlayQueueLen;
    USHORT    usCHN_RecordQueueLen;
    UCHAR    ucDsp3WorkMode;
    UCHAR    ucMaxFaxChNum;
    WORD    wMp3RecTsTable[MAX_MP3CH_NUM];

    DWORD    dwNewSerialNo;  //记录热插拔时, 从监视程序读到的序列号.//add by wangjiang 2003.5.25
    BOOL    bReOpenDevice;  //标记是否需要重新打开设备,热插拔时使用. //add by wangjiang 2003.5.25

    BOOL                bRunAsSpy;//added by ouyang for spy,2003.6.18
	BOOL	bSpySyncAndCCS;	//added by wangfeng for sc-5143数字卡录制同步信息和信令数据功能, 2010.08.23

    //+++START+++ added by yxh for 深圳海力邦, 2004.11.15
    BOOL    bToneAnalyzeAtRcvFsk; //接收FSK数据时是否信号音分析
    DWORD    dwTAARFDetermineEnergy; //接收FSK数据时信号音分析的能量高低判别值
    //+++ END +++ added by yxh for 深圳海力邦, 2004.11.15

    //+++START+++ added by yxh for 2B+D, 2004.12.22
    WORD    wPBXType;
    //+++ END +++ added by yxh for 2B+D, 2004.12.22

    int     nBoardClass;
    int     nBoradId;
    //+++START+++ added by yxh for 2B+D Play, 2005.04.08
    WORD    wDTRCPlayTs;
    //+++ END +++ added by yxh for 2B+D Play, 2005.04.08

    //+++START+++ Added by cxq, for 电话会议自适应滤波,2005.05.31
    BOOL    bLoadFskBin;
    //+++ END +++ Added by cxq, for 电话会议自适应滤波,2005.05.31
    UCHAR ucUsageMode; //added by LCL for 数字卡通过配置可使用CAS方式的ChannelBank, 2006.03.08
    //+++START+++ modified by ys for 30c/60c/30b-fj, 2007.05.30
    BOOL    bUseT1;
    int     BChInPcm;
    //+++ END +++ modified by ys for 30c/60c/30b-fj, 2007.05.30
    int  nCardType;
    WORD DspCodec;


    //+++START+++ added by helei, merged by jyp,2006.10.13
    HWDLL_BRD_IP_INFO brdIpInfo;
    //+++ END +++ added by helei, merged by jyp,2006.10.13
    UCHAR ucToneDetectorBin;//added by sh for New Tone Detector, 2008-05-13.
    unsigned short locST2pcm[8];
    unsigned short pcm2locST[8];

	UCHAR  ucCertificate; //授权号

	DWORD  dwValidPeriod;	//授权有效期，synIPR专用，单位为分钟
	DWORD  dwUsedPeriod;	//已经使用的授权时间，单位为分钟
	BOOL   bAuthExpired;	//授权是否过期标志

    WORD    wDspCoder;          //added by mengjin for 60B GSM Rec,2007.8.8
    BOOL AllowTimeoutInSpyISDN;
    //int  nbf531bin;  //Mark by pgy for Instead use wDspCoder //0:no bin!,1:gsm,2:g729,Add by pgy for APE-1 Support ATP-24A/PCIe & ATP-24A/PCIe+,2008/08/21
    char ldr531[20];
    WORD usAgeMode; //added by xxh for D for CB, 2008.7.21
#if defined(LPC_LINUX) || defined(S905X_LINUX)
	DWORD dwEchoMask;		//回波抵消开关
#endif
	char szlocalip[256]; //设备IP地址
	int nRTPTimeOut;
	int nDSCP;
	DWORD dwMaxJitterDelay;	//最大的JitterBuffer延迟时间
	DWORD dwMinJitterDelay;	//最小的JitterBuffer延迟时间
	int nRTPAutoDir;
	int nMinPort;
	int nMaxPort;
	int nUseIPv6;
	int nT38EcmEnable;
	INT32	nG711A;
	INT32	nG711U;
	INT32	nG729A;
	INT32   nOmitABCD;
	int nTransportProtocol;
}HWDLL_BRDINFO, *PHWDLL_BRDINFO;
#pragma pack(1)


typedef struct _DEVICE_DESCRIPTOR
{
    HANDLE hDevice;
    DWORD dwDevSerialNum;
    DWORD dwDeviceID;
    UCHAR ucUsed; //add by wangjiang 2002.5.24
	DWORD dwDspMarkId;
}DEVICE_DESCRIPTOR;

typedef struct _MMAP_ADDR
{
    PFIFOQUEUE pQ_SysToOct;
    PFIFOQUEUE pQ_OctToSys;
}MMAP_ADDR;



/* +++ start +++ add by jince problem: 	OS-12487 D型FAX */
#include "HwFax.h"
/* +++ end +++ 2018.8.25 */

#define RECORDER_KEY_ID 0	//Recorder的锁索引
#define ANALYZER_KEY_ID 1	//Analyzer的锁索引

#pragma pack()

#endif //!defined(HWDLL_H__A0AE2190_1232_11d7_A074_00E04C68629B__INCLUDED_)

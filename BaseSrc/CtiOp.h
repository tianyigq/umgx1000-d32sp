/* $Id: CtiOp.h 2012-02-14 16:59 netwolf$ *
 * 板卡操作统一接口头文件
 * 
 * 
*/

#ifndef __CTIOP_H__
#define __CTIOP_H__
#include "CmmHeader.h"
#include "Inc/Shpa3api.h"
#define CTI_TIME_PERIOD	128	//CTI定时器爆发的时间周期
#define PROCESS_COUNT	1	//CTI定时器处理周期5周期处理一次
#if defined(MARVELL_A9_LINUX) && !defined(B60L)
	#define CTI_TIME_PERIOD_S	160	//CTI定时器爆发的时间周期
#else
	#define CTI_TIME_PERIOD_S	128	//CTI定时器爆发的时间周期
#endif
//监听客户端RTP接收端口
#if defined(SMG3064_MO)
#define LISTENER_PORT 14192 //前置路由模块的监听转发关系的接收转发端口，固定的（g_RtpFwdArr[SGW_IP_CH_NUM - 1].usPort + 4）。
#else
#if defined(SBO2000_MO)
#define LISTENER_PORT 22384
#else
#define LISTENER_PORT 60002
#endif
#endif

#define RMT_LISTENER_PORT 60012

#if !defined(SBC_500) && !defined(SBC_1000) && !defined(SBC60) && !defined(SMG3064_SH) && !defined(SMG3064_MO)	|| defined(SMG3064_FR)		
//+++start+++ added by ykf for DS-49347 限制同一被叫号码外呼次数
extern map<string, int> g_pstnOutLimitMap; 
extern pthread_mutex_t g_pstnOutLimitMutex;
extern pthread_mutex_t g_pstnOutLimitFileMutex;
//+++end+++ added by ykf for DS-49347
#endif

#if defined(SMG3016) || defined(P1010)
//++start++ add by fangbo for DS-51651, 2017-02-16
extern map<string, int> g_CallerIdCntMap;
extern pthread_mutex_t g_CallerIdCntMutex;
//++end++ add by fangbo for DS-51651, 2017-02-16
#endif

char* strlwr( char* str );

//通道定义

//-----------------------------------------------------------------------
// 通道状态常量定义，函数CtiGetChState()的返回值
//-----------------------------------------------------------------------
enum
{
    CTI_CALL_STANDBY = 0,    //“空闲”状态
    CTI_CALL_PICKUPED = 1,   //“摘机”状态
    CTI_CALL_RINGING = 2,    //“振铃”状态
    CTI_CALL_TALKING = 3,    //“通话”状态

    CTI_CALL_ANALOG_WAITDIALTONE  = 4, // “等待拨号音”状态  （模拟通道）
    CTI_CALL_ANALOG_TXPHONUM      = 5, // “拨号”状态        （模拟通道）
    CTI_CALL_ANALOG_WAITDIALRESULT = 6,  // “等待拨号结果”状态（模拟通道）

    CTI_CALL_PENDING            = 7, // “挂起”状态
    CTI_CALL_OFFLINE            = 8, // “断线”状态        （录音通道）
    CTI_CALL_WAIT_REMOTE_PICKUP = 9, // “等待被叫摘机”状态
    CTI_CALL_ANALOG_CLEAR      = 10, //  **内部状态**       （模拟通道）
    CTI_CALL_UNAVAILABLE       = 11, // “通道不可用”状态
    CTI_CALL_LOCKED            = 12, // “呼出锁定”状态

    CTI_CALL_RemoteBlock      = 19, // “对端闭塞”状态
    CTI_CALL_LocalBlock        = 20, // “本端闭塞”状态

    CTI_CALL_Ss1InWaitPhoNum  = 30, // “等待接收被叫号码”状态   （No.1信令呼入）
    CTI_CALL_Ss1InWaitFwdStop = 31, // “等待前向停发”状态    （No.1信令呼入）
    CTI_CALL_Ss1InWaitCallerID = 32,  // “等待接收CALLERID号码”状态  （No.1信令呼入）
    CTI_CALL_Ss1InWaitKD      = 33, // “等待接收KD信号”状态   （No.1信令呼入）
    CTI_CALL_Ss1InWaitKDStop  = 34, // “等待KD信号停发”状态   （No.1信令呼入）
    CTI_CALL_SS1_SAYIDLE      = 35, // “发送示闲信令”状态    （No.1信令）
    CTI_CALL_SS1WaitIdleCAS   = 36, // “等待对端示闲”状态    （No.1信令）
    CTI_CALL_SS1PhoNumHoldup  = 37, // “冗余号码拦截”状态    （No.1信令）
    CTI_CALL_Ss1InWaitStopSendA3p = 38,  // “等待停发A3p信号”状态   （No.1信令）


    CTI_CALL_Ss1OutWaitBwdAck       = 40, // “等待后向占用证实信令”状态  （No.1信令呼出）
    CTI_CALL_Ss1OutTxPhoNum         = 41, // “发送被叫号码”状态    （No.1信令呼出）
    CTI_CALL_Ss1OutWaitAppendPhoNum = 42, // “等待应用程序追加电话号码”状态 （No.1信令呼出）
    CTI_CALL_Ss1OutTxCallerID       = 43, // “发送主叫号码”状态    （No.1信令呼出）
    CTI_CALL_Ss1OutWaitKB           = 44, // “等待接收KB信号”状态   （No.1信令呼出）
    CTI_CALL_Ss1OutDetectA3p        = 45, // “检测A3p信号(脉冲)”状态  （No.1信令呼出）

  
    CTI_TUP_WaitPcmReset    = 70,   // “等待电路群复原”状态  （No.7信令TUP协议）
    CTI_TUP_WaitSAM         = 71,   // “等待后续地址消息”状态  （No.7信令TUP协议）
    CTI_TUP_WaitGSM         = 72,   // “等待GSM消息”状态   （No.7信令TUP协议）
    CTI_TUP_WaitCLF         = 73,   // “等待主叫拆线信号”状态  （No.7信令TUP协议）
    CTI_TUP_WaitPrefix      = 74,   // “等待接收入局字冠”状态  （No.7信令TUP协议）
    CTI_TUP_WaitDialAnswer  = 75,   // “等待拨号结果”状态   （No.7信令TUP协议）
    CTI_TUP_WaitRLG         = 76,   // “等待释放监护信号”状态  （No.7信令TUP协议）
    CTI_TUP_WaitSetCallerID = 77,         //  "等待设置主叫"状态          （No.7信令TUP协议）

    CTI_ISDN_OUT_WAIT_NET_RESPONSE = 81, //ISDN：等待网络响应
    CTI_ISDN_OUT_PLCTI_APPEND_NO  = 82, //ISDN：请追加号码
    CTI_ISDN_IN_CHK_CALL_IN   = 83, //ISDN：检测到呼入
    CTI_ISDN_IN_RCVING_NO    = 84, //ISDN：正在接收号码
    CTI_ISDN_IN_WAIT_TALK    = 85, //ISDN：准备进入通话
    CTI_ISDN_OUT_WAIT_ALERT   = 86, //ISDN: 等待对方发提醒信号

    CTI_ISDN_CALL_BEGIN    = 87, //ISDN：呼出时为刚发起呼叫，呼入时为刚检测到呼入
    CTI_ISDN_WAIT_HUANGUP    = 88, //ISDN:等待释放完成

    CTI_ISDN_IN_CALL_PROCEEDING = 89,
		
    CTI_CALL_SENDRING                 = 100,  //磁石模块正在发送振铃


    CTI_ISUP_WaitSAM                 = 120,// ISUP:等待后继号码
    CTI_ISUP_WaitRLC                 = 121,// ISUP:等待释放完成消息
    CTI_ISUP_WaitReset               = 122,// ISUP:电路复原
    CTI_ISUP_LocallyBlocked          = 123,// ISUP:本地闭塞，即本地闭塞远端呼出
    CTI_ISUP_RemotelyBlocked         = 124,// ISUP:远端闭塞，即远端闭塞本端呼出
    CTI_ISUP_WaitDialAnswer          = 125,// ISUP:等待呼出结果
    CTI_ISUP_WaitINF                 = 126,// ISUP:等待主叫号码
    CTI_ISUP_WaitSetCallerID         = 127,// ISUP:等待设置主叫

    CTI_DTRC_ACTIVE       = 128,// DTRC:被监控话路处于非空闲状态
    CTI_ISUP_Suspend       = 129,// ISUP:通话后收到暂停

    CTI_CALL_EM_TXPHONUM      = 130, // “拨号”状态  （EM通道）
    CTI_CALL_EM_WaitIdleCAS   = 131, // “等待对端示闲”状态 （EM通道）
    CTI_CALL_VOIP_DIALING  = 132,     //VoIP主叫拨号状态
    CTI_CALL_VOIP_WAIT_CONNECTED = 133,  //VoIP被叫摘机等待进入通话状态
    CTI_CALL_VOIP_CHANNEL_UNUSABLE = 134,  //VoIP通道目前不可用

    CTI_CALL_DISCONECT = 135,    //USB断线

    CTI_CALL_SS1WaitFlashEnd = 136,
    CTI_CALL_FlashEnd = 137,
    CTI_CALL_SIGNAL_ERROR = 139,	//added by wangfeng for DST-24B Release, 2009.06.12
    CTI_CALL_FRAME_ERROR = 140,	//added by wangfeng for DST-24B Release, 2009.06.12
    
    //通道状态值150-159为IP卡预留
    CTI_CALL_VOIP_SESSION_PROCEEDING = 150,		//SIP会话处理中
	CTI_CALL_VOIP_REG_ING	= 151,			//SIP通道注册中
	CTI_CALL_VOIP_REG_FAILED	= 152,		//SIP通道注册失败
	CTI_CALL_VOIP_CALL_ON_HOLD = 153,		//Call on hold, added by xudong for sc-5427, 2011.12.29

	CTI_ISDN_CHPREFERENCE = 172,
	CTI_CALL_REFER             = 180,      //refer消息
};

//-----------------------------------------------------------------------
// 通道类型定义，函数CtiGetChType()的返回值
//-----------------------------------------------------------------------
enum CTI_CH_TYPE
{
    CTI_ANALOG_CH = 0,	//模拟
    CTI_USER_CH = 2,	//座席
    CTI_REC_CH = 3,		//录音
    CTI_SS1_CH = 4,		//1号
    CTI_TUP_CH = 6,		//TUP
    CTI_ISDN_USER_CH = 7,	//ISDN USER
    CTI_ISDN_NET_CH = 8,	//ISDN NET
    CTI_ISUP_CH   = 11,		//ISUP
    CTI_SIP_CH = 16,			//SIP
	CTI_OTHER_CH = 20,		//驱动定义，但这里目前用不到的其他通道类型
    CTI_IDL_CH = 21,
	CTI_GSM_CH = 27,	//GSM 手机模块
};

//-----------------------------------------------------------------------
// 通用事件定义，回调函数中的附加信息
// 跟synway驱动的事件ID一模一样
//-----------------------------------------------------------------------
enum CTI_CH_EVENT
{
	CTI_CHG_LineVoltage = 0x0008,
	CTI_CHG_RcvDTMF = 0x0c,
	CTI_PROC_SendDTMF = 0x000d,
	CTI_PROC_PlayEnd = 0x000f,
	CTI_CHG_RingFlag = 0x1d,
	CTI_CHG_ChState = 0x18,
	CTI_PROC_AutoDial = 0x0019,
	CTI_CHG_RingCount = 0x001e,
	CTI_CHG_CIDExBuf = 0x001f,
	CTI_CHG_FlashCount = 0x0023,
	CTI_CHG_ToneAnalyze = 0x0025,
	CTI_SYS_BargeIn = 0x002e,
	CTI_SYS_TIMEOUT = 0x0030,
	CTI_CHG_REDIRECT = 0x007d,
	CTI_RCV_Ss7IsupCpg = 0x0048,
#ifdef DIGITAL_GW
	CTI_CHG_BUSY = 0x007e,
#else
	CTI_NET_CUTOFF_ESCAPE = 0x007e,
#endif
	CTI_CHG_ISUPCHBLOCK = 0x007f,
	CTI_CHG_ISUPPCMBLOCK = 0x0080,
	CTI_CHG_COR = 0X0081,
	CTI_RCV_PRACK = 0x004b,
};

//-----------------------------------------------------------------------
// 信号音类型定义
// 跟synway驱动的信号音ID一模一样
//-----------------------------------------------------------------------
enum CTI_TONE_ANALYZE
{
	CTI_TONE_ANALYZEING = 0,	//信号音正在分析
	CTI_TONE_DAIL = 1,			//拨号音
	CTI_TONE_BUSY = 2,			//忙音
	CTI_TONE_ECHO = 3,			//回铃音
	CTI_TONE_ECHO_SILENT = 4,	//检测到回铃音后，线路保持静默
	CTI_TONE_SILENT	= 5,		//检测到无声
	CTI_TONE_ANSWER	= 6,		//检测到语音应答信号。
								//对于模拟电话线，通常表示被叫用户是否应答（摘机）
	CTI_TONE_UNSUPPORT	= 7,	//暂时不支持
};

enum
{
	CTI_ANALOGOUT_ECHO_NOVOICE = 2,
    CTI_PEND_WaitBckStpMsg = 10,   //数字中继通道：等待应用程序设置被叫用户状态
    CTI_PEND_IP_REMOTE_CLOSED = 70,
    CTI_PEND_IP_REMOTE_REJECTED = 72,
	CTI_PEND_IP_INVITE_NORESPONSE = 76, //IP通道发送invite没有回复
};

#define MAX_REC_PACKET_SIZE	16384	//CTIRecToFileB、CTIRecToFileB每次回调回来的录音字节数


//动态设置RTP加密是否启用
int CtiSetRtpEncrypt(int nValue);

//获取最后一次的错误提示信息
void CtiGetLastError(char* szErr);
/******************************************************************************
 *	CtiInit
 * ----------------------------------------------------------------------------
 *	General: 板卡驱动初始化函数。
 *
 *	lpSsmCfgFileName、lpIndexCfgFileName: 三汇驱动用到的配置文件，你懂的
 *
 *	nCTIType: 用哪个公司的CTI驱动, 默认用三汇的
 *
 *	return:	 0成功，其他失败
 *****************************************************************************/
int CtiInit( LPSTR lpSsmCfgFileName, LPSTR lpIndexCfgFileName,int nCTIType = CTI_SYNWAY);
//卸载板卡
int CtiUnInit();
/******************************************************************************
 *	CtiGetChType
 * ----------------------------------------------------------------------------
 *	General: 获取通道类型。
 *
 *	nCh: 需要查询的通道号
 *
 *	return:	 CTI_CH_TYPE
 *****************************************************************************/
int CtiGetChType(int nCh);
/******************************************************************************
 *	CtiGetSipStackIDSInfo
 * ----------------------------------------------------------------------------
 *	General: 获取sip协议栈畸形包信息。
 *
 *
 *	return:	 void*
 *****************************************************************************/
void * CtiGetSipStackIDSInfo();
/******************************************************************************
 *	CtiGetSipStackErrCount
 * ----------------------------------------------------------------------------
 *	General: 获取sip协议栈异常消息统计信息。
 *
 *
 *	return:	 异常消息个数
 *****************************************************************************/
int CtiGetSipStackErrCount(int nType);
/******************************************************************************
 *	CtiSipStackCleanErrCount
 * ----------------------------------------------------------------------------
 *	General: 清除sip协议栈异常消息统计信息。
 *
 *
 *	return:	 异常消息个数
 *****************************************************************************/
int CtiSipStackCleanErrCount(int nType);
/******************************************************************************
 *	CtiSipMsgSetDefaultAudioSDP
 * ----------------------------------------------------------------------------
 *	General: 设置默认sdp信息。
 *
 *
 *	return:	 int
 *****************************************************************************/
int CtiSipMsgSetDefaultAudioSDP(int nCh, LPVOID	pMsg,
	 const char* addr, ULONG port, BOOL bUseSrtpInOffer, int nSrtpCryptoSize, LPVOID srtpcrypto_generate);

/******************************************************************************
 *	CtiStartMediaStreamsForOther
 * ----------------------------------------------------------------------------
 *	General: 开启媒体流。
 *
 *
 *	return:	 int
 *****************************************************************************/
int CtiStartMediaStreamsForOther(int nSiptrunkId, int chID, char * strremotesdp, char* strlocalsdp, UCHAR enc_flag, UCHAR enc11_value, UCHAR sdp_flag);

/******************************************************************************
 *	CtiStopMediaStreamsForOther
 * ----------------------------------------------------------------------------
 *	General: 关闭媒体流。
 *
 *
 *	return:	 int 
 *****************************************************************************/
int CtiStopMediaStreamsForOther(int chID);
/******************************************************************************
 *	CtiSipGetRtpCount
 * ----------------------------------------------------------------------------
 *	General: RTP统计。
 *
 *
 *	return:	 int 
 *****************************************************************************/
int CtiSipGetRtpCount(int chID);
/******************************************************************************
 *	CtiIsSDPSupportPayload
 * ----------------------------------------------------------------------------
 *	General: 关闭媒体流。
 *
 *
 *	return:	 int 
 *****************************************************************************/
BOOL CtiIsSDPSupportPayload(void *pRequestMsg, int nCh);

/******************************************************************************
 *	CtiGetChState
 * ----------------------------------------------------------------------------
 *	General: 获取通道状态。
 *
 *	nCh: 需要查询的通道号
 *
 *	return:	 CTI_CH_CALL_STATE
 *****************************************************************************/
int CtiGetChState(int nCh);

/******************************************************************************
 *	CtiGetLineVoltage
 * ----------------------------------------------------------------------------
 *	General: 获取通道电压。
 *
 *	nCh: 需要查询的通道号
 *
 *	return:	 通道上的电压
 *****************************************************************************/
int CtiGetLineVoltage(int nCh);

/******************************************************************************
 *	CtiCheckValidVersion
 * ----------------------------------------------------------------------------
 *	General: 检测是否为有效驱动版本呢。
 *
 *	lpAuthFileName: 授权文件名称
 *
 *	return:	 TRUE有效版本，FALSE无效版本
 *****************************************************************************/
BOOL CtiCheckValidVersion(LPSTR lpAuthFileName);

//	通道绑定，封装SsmTalkWith，参数、返回值亦与之相同
int CtiTalkWith(int nCh1,int nCh2);
//	取消通道绑定，封装SsmStopTalkWith，参数、返回值亦与之相同
int CtiStopTalkWith(int nCh1,int nCh2);
//	通道绑定，封装SsmTalkWithEx，参数、返回值亦与之相同
int CtiTalkWithEx(int nCh1,int nVlm1,int nCh2,int nVlm2);
//	录音到文件，封装SsmRecToFile，参数、返回值亦与之相同
int CtiRecToFile(int nCh, LPSTR pszFileName, int nFormat, DWORD dwStartPos, DWORD dwBytes, DWORD dwTime, int nMask);
//	CtiStopRecToFile	停止录音到文件，封装SsmStopRecToFile，参数、返回值亦与之相同
int CtiStopRecToFile(int nCh);
//	录音到文件，封装SsmRecToFileB，参数、返回值亦与之相同
typedef void (CALLBACK *pfnRecFileCallbackB) (int nCh, LPBYTE lpData, DWORD dwDataLen, PVOID pVoid);
int CtiRecToFileB(int nCh,LPSTR pszFileName,int nFormat,DWORD dwStartPos,DWORD dwBytes,DWORD dwTime,int nMask,pfnRecFileCallbackB pfnCallbackB, PVOID pVoid);
//	录音到文件按，封装SsmRecToMem，参数、返回值亦与之相同
int CtiRecToMem(int nCh, int nFormat, LPBYTE pBuf, DWORD dwBufSize, DWORD dwStartOffset);
//	停止录音到文件，封装SsmStopRecToFile，参数、返回值亦与之相同
int CtiStopRecToMem(int nCh);
//	获取主叫信息，封装SsmGetCallerId，参数、返回值亦与之相同
int CtiGetCallerId(int nCh, LPSTR szCallerId, int nGetPlace);
//  获取usertouser 字段
int CtiGetUsertoUserInfo(int nCh, LPSTR szUsertoUserInfo);
//	获取被叫方号码信息，封装SsmGetPhoNumStr，参数、返回值亦与之相同
int CtiGetPhoNumStr(int nCh, LPSTR pszPhoNum,int nGetPlace);
//	设置混音录音，封装SsmSetRecMixer，参数、返回值亦与之相同
int CtiSetRecMixer(int nCh, BOOL bEnRecMixer, int nMixerVolume);
//	设置录音音量，封装SsmSetRecVolume，参数、返回值亦与之相同
int CtiSetRecVolume(int nCh, int nVolume);
//	获取DTMF，封装SsmGet1stDtmfClr，参数、返回值亦与之相同
int CtiGetDTMF(int nCh, char* pcDtmf);
//获取DTMF，封装SsmGetDtmfStrA
char* CtiGetDtmfStrA(int nCh);
//	获取DTMF，封装SsmGetLastDtmf，参数、返回值亦与之相同
int CtiTxDTMF(int nCh, char* pcDtmf);
//  发送DTMF，封装SsmTxDTMF，参数、返回值亦与之相同
int CtiGetLastDTMF(int nCh, char* pcDtmf);
//	获取最大通道数，封装SsmGetMaxCh，参数、返回值亦与之相同
int CtiGetMaxCh();
//	获取信号音检测器的检测结果，封装SsmGetToneAnalyzeResult，参数、返回值亦与之相同
int CtiGetToneAnalyzeResult(int nCh);
//	清空DTMF接收缓冲区，封装SsmClearRxDtmfBuf，参数、返回值亦与之相同
int CtiClearRxDtmfBuf(int nCh);
//	获取通道在当前状态的保持时间，封装SsmGetChStateKeepTime，参数、返回值亦与之相同
long CtiGetChStateKeepTime(int nCh);
//	获取通道在持续录音的时间长度，封装SsmGetRecTime，参数、返回值亦与之相同
long CtiGetRecTime(int nCh);
//	设置通道的控制属性
int	CtiSetFlag(int ch, int nType, long lPara);

int CtiGetMaxPcm();
int CtiGetDeviceMaxPcm(int nBId);
int CtiSetIPOctId(int nCh, int nDGTCh);
int CtiSetChIPId(int nCh, int nIPId, int nPortId, int nSipTransportProtocol, BOOL bUseSrtpInOffer, BOOL bIms, char *szOutBoundIP, int nOutBoundPort);
int CtiSipChHold(int ch, BOOL bHold);
int CtiSipChHold(int ch, BOOL bHold);
int CtiGetPcmInfoEx(int nPcmNo, int* pnSSxMode,  int* pnUsePcmTS16,int *pnStartAppCh,int *pnEndAppCh);
int CtiPcmTsToCh(int nLocalPcmNo, int nTs);
int CtiChToPcmTs(int ch, int* pnLocalPcmNo, int* pnTs);
int CtiEnableRxDtmf(int ch, BOOL bRun);
char* CtiGetCallerIdA(int ch);
char* CtiGet1stPhoNumStrA(int ch);
int CtiTxDtmf(int ch, LPCSTR pszDtmf, int nSpecifyDtmfType);
int CtiTxInfo(int ch ,int cor_enable);
int CtiTxFlash(int ch, WORD time);
int CtiSetTxCallerId(int ch, LPCSTR pszTxCallerId,LPCSTR pszUserName);
int CtiSetTxOriginalCallerID(int nCh, LPCSTR pszTxCallerId);
int CtiSetTxRedirectingNum(int nCh, LPCSTR pszTxRedirectingNum);
int CtiGetTxCallerId(int ch, LPSTR pszTxCallerId);
int CtiGetContactId(int nCh, LPSTR pszContactId);
int CtiGetCallerIdEx(int ch, LPSTR pszTxCallerId);
int CtiGetIsdnRmtChNo(int nCh);
int CtiGetReferId(int ch, LPSTR pszReferId);
int CtiSetUnDoRefer(int ch, BOOL bUnDoRefer);
int CtiSetSendNotify(int ch, int nId);
int CtiGetPhoNumStr(int ch, LPSTR pszPhoNum);
int CtiSearchIdleCallOutCh(WORD wSearchMode, DWORD dwPrecedence);
int CtiPickup(int ch);
int CtiHangup(int ch);
int CtiAutoDial(int ch, LPCSTR szPhoNum);
int CtiAppendPhoNum(int ch, LPCSTR szPhoNum);
int CtiGetPendingReason(int ch);
int CtiGetReleaseReason(int ch);
int CtiGetAutoDialFailureReason(int ch);
int CtiSendTone(int ch, int nToneType);
int CtiStopSendTone(int ch);
int CtiStartRingWithCIDStr(int ch, LPSTR pBuf, DWORD dwLen, DWORD dw1stRingOffDelay);
int CtiStartRing(int ch);
int CtiSetKB(int ch, BYTE btSigKB);
int CtiStopRing(int ch);
int CtiIsHaveCpg(int ch);
int CtiGetCpg(int ch, char* szmsg, int* msglen);
int CtiIpInitiateTransfer(int ch, LPSTR pszTransferTo);
int CtiSipGetReferStatus(int ch);
int CtiSipRegisterIgnoreBId(BOOL bOnlyAddAuth, LPCSTR szRegSrvAddr, LPCSTR szOutBoundAddr, LPCSTR szUserName, LPCSTR szAuthUserName, LPCSTR szPasswd, LPCSTR szRealm, int nExpires, BOOL bImsNet, int nIPId, int nPortId, int nSipTransportProtocol, int siptrunkIndex);
int CtiSipSendAbrogateRegIgnoreBId(BOOL bOnlyAddAuth, LPCSTR szRegSrvAddr, LPCSTR szOutBoundAddr, LPCSTR szUserName, LPCSTR szCallID, LPCSTR szFromTag, LPCSTR szAuthUserName, LPCSTR szPasswd, LPCSTR szRealm, int nExpires, BOOL bImsNet, int nIPId, int nSipTransportProtocol);
int CtiSipGetRegStatus(int nRegId);
int CtiSipSetRegInfo(int nCh,LPCSTR szRegSrvAddr,int nRegId);
int CtiSipSetInviteInfo(int nCh,LPCSTR szSipName,LPCSTR szSipValue);
int CtiAutoDialEx(int ch, LPCSTR szPhoNum, int nParam);
int CtiSetHangupRzn(int nCh, int nReason, int nShaihaoResult);
int CtiGetHangupReasonType(int nCh);
int CtiIpGetMessageFieldA(int ch, LPSTR szType, LPSTR szBuffer, int *pSize);
int CtiGetActiveSession(int nLine,int ch);
void CtiSetActiveSessionInfo(int ch,bool bDontChangeState);
int CtiGetTermsState(int nCh);
unsigned short CtiGetCPLDVersion(int num);
unsigned short CtiGetSlotNum();
const char* const CtiIPGetCallerId(int nCh);
int CtiIPGetStunPublicIP(int nBid,WORD nLocalPort,int nStunServerPort,LPSTR pstrStunServer,StunAddress4 *stunServerAdd,int flag);
void CtiSetSyslogLevel(int nLevel);
void CtiDisplayMSUInfo(int nDisplayL32Msu,int nDisplayL23Msu,int nShowDPCOPC,int nShowSNT,int nShowSNM,int nAutoTranslate,int nMaster);
int CtiGetPcmLinkStatus(int nPcmNo, PWORD pwPcmLinkStatus);
int CtiGetMtp2Status(int nLinkNum);
int CtiISDNGetStatus(int nPcmNo, int *pL3Start, int *pL2DStatus, int *pL2D_L3Atom, int * pL3_L2DAtom, int *pRef_ind);
int CtiSetIsupFlag(int ch, int nType, DWORD dwValue, PVOID pV);
int CtiGetIsupParameter(int nCh, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,PUCHAR pucContent, WORD wNumberOfBytesToWrite, LPWORD lpNumberOfBytesWritten);
int CtiSetIsupParameter(int nBCh,UCHAR ucMsgTypeCode,UCHAR ucParamTypeCode,WORD wLength,PUCHAR pucContent);
int CtiSetNumType(int ch, int nNumClass, int nNumType);
int CtiSetTupParameter(int nBCh, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode, WORD wLength, PUCHAR pucContent);
int CtiSetIsdnParameter(int nBCh, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,
		                PUCHAR pucContent, WORD wNumberOfBytesToWrite);
int CtiGetIsupFlag(int ch, int nType, DWORD* pdwValue);
int CtiGetNumType(int ch, int nNumClass, int* pnNumType);
int CtiGetTupParameter(int nBCh, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,PUCHAR pucContent, WORD wNumberOfBytesToWrite, LPWORD lpNumberOfBytesWritten);
int CtiBlockRemoteCh(int nCh);
int CtiUnblockRemoteCh(int nCh);
int CtiBlockLocalCh(int nCh);
int CtiUnblockLocalCh(int nCh);
int CtiGetRemoteChBlockStatus(int nCh);
int CtiGetLocalChBlockStatus(int nCh);
int CtiBlockRemotePcm(int nPcm, DWORD dwMode);
int CtiUnblockRemotePcm(int nPcm, DWORD dwMode);
int CtiSetLoopBackPcm(int nLoopBackPcm, DWORD dwMode);
int CtiSetPTT(int nCh, int operation);
int CtiGetRTPLostPacket(u64 *pau64RTPData);
int CtiBlockLocalPcm(int nPcm);
int CtiUnblockLocalPcm(int nPcm);
int CtiGetRemotePcmBlockStatus(int nPcm, DWORD dwMode);
int CtiGetLocalPcmBlockStatus(int nPcm);
int CtiGetIsdnParameter(int nBCh, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,UCHAR ucParamIndex,
						PUCHAR pucContent, WORD wNumberOfBytesToWrite, LPWORD lpNumberOfBytesWritten);
/******************************************************************************
 *	pfnCallBack
 * ----------------------------------------------------------------------------
 *	General: 用来注册的回调函数指针。
 *
 *	nCh: 通道号
 *
 *	nState:录音回调时0表示停止录音，1表示开始录音，通道状态回调时表示具体的通道状态
 *
 *	nAppend: 附加信息
 *
 *	dwParam: 附加信息2
 *
 *	return:	 无
 *****************************************************************************/
#define RECOP_START 1
#define RECOP_STOP	0
typedef void (*pfnCallBack)(int nCh,int nState,int nAppend,DWORD dwParam);
//注册录音回调
void CtiRecCB(pfnCallBack cb);
//注册通道状态改变回调
void CtiChStateCB(pfnCallBack cb);

int CtiGetPolarState(int nCh);
int CtiSetPolarState(int nCh, int nPolar);
int CtiGetPhyLinkStat(int **stat);
int CtiSetRcvRegisterCallBack(RCVREGISTER RcvRegisterCallBack, int nSupportSipAgent);
int CtiSipMsgIpSideIfSendToneByFieldPEarlyMedia(int nCh, int *p18xCode);
int CtiLoadIndexData(int nSegNo, LPSTR pAlias, int nCodec, LPSTR pVocFile, long lStartPos, long lLen);
int CtiFreeIndexData(int nSegNo);
int CtiPlayIndexString(int nCh, LPSTR pszIdxStr,BOOL bCallWait = FALSE);
int CtiStopPlay(int nCh);
int CtiRegisterToRemoteCallBack(REGISTERTOREMOTE RcvRegisterCallBack);
int CtiSipMsgSetHeaderA(int nCh,char* h_Name,char* h_Value);
int CtiSetSipPara(char *pName);
int CtiSetPstnPara(char *pName);
int CtiResetOctPara(int nBId);
int CtiSetChRtpEncrypt(int nCh, BOOL bEnable);
int CtiSetBindFlag(int nCh, BOOL bFlag);

int CtiSipSendOptions(char *pRemoteAddr, int nIPId, int nPortId, char *pName, char *pdata,int nSipTransportProtocol) ;

int CtiSipGetRemoteStatusByOptions(char *pRemoteAddr);
int CtiSipFreeOptionsInfo();
int CtiGetRemoteUri(int nCh, LPSTR pszRemoteUri);
int CtiGetLocalPortFromRequestURI(int nCh);

int CtiSetPcmPowerDown(int nPcmNo, int nPowerMode,int nType);
int CtiSetListener(int ch, BOOL bStart, LPCSTR strListenerIP, WORD wListenerPort,int nEth);
int CtiSetSipTrunkCodecInfo(int nIndex, char *pCodec, int *pCodecTime, char *szIP, char *szOutBoundIP, char *szRegister, char *szRealm, int nSipEnableEncrypt, unsigned char *ucEncryptkey, bool bRtpEnableEncrypt);
int CtiSetParam(int nCh, int nSIPtrunkIndex, int nSendDTMFType, int nFaxMode, void *pstSipTrunkParam);
int CtiCheckSend100Rel(int nCh);
int CtiGetSipInviteNum(char* szRemoteHost);
int CtiGetIPbyDomainName(char* DomainName, char *IPAddress);
int CtiSetSipEventCallback(LPVOID lpfnCallback, LPVOID* lppfnSendRawMsg,LPVOID* lppfnSipStackMessAddAuthenticationInformEx);
int CtiGetVos11KeyCallback(LPVOID lpfnCallback);
int CtiGetSipTrunkRegUserInfo(LPVOID lpfnCallback);
int CtiDeviceIOCmd2(int nBId, PWORD cmdBuffer);
int CtiDeviceIOSDHLoopBack(int nBId, int nMode);
int GetSIPUserName(LPSTR pszURL, LPSTR szUserName);
int GetSIPDisplayName(LPSTR pszURL, LPSTR szDisplayName);
int CtiPhoSendR2(int nCh, int type);
int CtiGetSipGroupToPhNumChange(int channel);
void* CtiGetInviteAddrFromIpLayer(int channel);

#endif

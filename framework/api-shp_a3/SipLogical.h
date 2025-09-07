/* SipLogical.h  */
#ifndef __SYNWAY_A3_SIPCALLOUT_H__
#define __SYNWAY_A3_SIPCALLOUT_H__

#include "../../protocol/voip.sip-synsip/SynStack.h"
#include "SipObjects.h"
#include "RtpFwd.h"
extern SynSipMutex*	CbSynSipCommonMutexInit();
extern void			CbSynSipCommonMutexDestory(IN SynSipMutex* _mut);

#ifdef __cplusplus
extern "C"
{
#endif

struct SipUtilsPortRange
{
	SipUtilsPortRange():port(0),minport(0),maxport(0) 
	{
		pMutex = CbSynSipCommonMutexInit();
	}

	~SipUtilsPortRange()
	{
		CbSynSipCommonMutexDestory(pMutex);
		pMutex=NULL;
	}

	int 	GetPort(int increment);
	int		GetNumPorts() const;
	int		GetMaxPort();
	void	LoadConfig( int minValue = 1024, int maxValue = 65535);
	
private:
	SipUtilsPortRange(const SipUtilsPortRange&);
	SipUtilsPortRange& operator=(const SipUtilsPortRange&);

private:
	int	port, minport, maxport;
	SynSipMutex*	pMutex;
};

typedef struct OctChInfo
{
	int nChState;
	bool bDontChangeState; //是否改变通道状态

	//记录相关信息，用于热备
	int octid;
	int nCurrPayload;
	int nRtpPayload;
	int nPtime;
	int nAmrAlign;

}*POctChInfo;

typedef struct 
{
	SynSipCallMgrHandle	hCallMgr;				//Call Manager Handle
	SipChannelMgr*		hChMgr;					//Channel Manager Handle
	SipUtilsPortRange*	pRTPPortRangeFor32A;	//RTP Port Range for 32A
	SipUtilsPortRange*	pRTPPortRangeFor2561B[MAX_BOARD];	//RTP Port Range for B-model,changed by netwolf for sc-5993
	BOOL				bStopSipThread;
	BOOL				bPauseSipThread;
} SipCardManager;


extern	SipCardManager*	g_pSipCardMgr;			//Globe Application Data
extern	DWORD			g_dwReferDid;			//The Notify Did for Refer

int SipDestorySipStack(IN SipCardManager*& pBuf);
int SipCallLegDialOut(IN char* pFromUrl, IN	LPCSTR pToUrl, IN char* pRouteAddr,IN void* pAppBuf,
					  IN char* pNatAddr, IN	int dwNatPort, IN int ChID, IN BOOL bHoldChannel);
//+++start+++ added by xudong for sip truck,2013.03.18
int SipCallLegDialOutByRegId(IN char* pFromUrl, IN	LPCSTR pToUrl, IN char* pRouteAddr,IN void* pAppBuf, 
							 IN char* pNatAddr, IN	int dwNatPort, IN int ChID,IN int nRegId,IN BOOL bHoldChannel);
//+++ end +++ added by xudong for sip truck,2013.03.18
int	SipSetChIPId(IN int ChID, IN int nIPId, int nPortId, int nSipTransportProtocol, BOOL bUseSrtpInOffer, BOOL bIms, char *szOutBoundIP, int nOutBoundPort);
int SipGetLocalIdentity(IN int ChID, OUT char* szLocalIdentity);
int	SipGetLocalIdentity_ipv6(IN int ChID, OUT char*	szLocalIdentity);
int	SipGetLocalIdentityByRegId(IN int ChID, IN int nRegId, OUT char*	szLocalIdentity);
int SipCallLegTransferTo(IN int ChID, IN LPCSTR pszReferTo);
int ProcessSipEvent();
int ProcessSipEventRoute();
#ifdef SIP_SINGLE_THREAD
void ProcessSipEvent2(SynSipEventHandle	hEvent);
void ProcessSipLock(BOOL bLock);
#endif
// +++Start+++ modified by hunnad for autodialresult,2007.12.11
int SipUtilsCallDetachWithChannel(IN SipChannel*	pChObj, 
								 IN	ESipCallState eCallState,
								 IN	ESipCallStateChgRs eCallRs,
								 IN	int	wDialResult, 
								 IN	int	wFailReason,
								 IN  BOOL bDialOut);
// +++End+++ modified by hunnad for autodialresult,2007.12.11
int	OptionsHangup(int iAppCh);
int SipUtilsChannelDetachWithCall(IN SipChannel* pChObj, IN	ESipChState	eChState);
									  
//对呼叫消息的SDP部分进行处理，启动语音流
// 参数bSDPinACK用于指示SDP是否在ACK中，实际是一个BOOL值
int SipUtilsStartMediaStreams(IN SipEvent*	pEvent, IN	BOOL isCallee, IN	int	bSDPinACK,
	IN SynFormatMessage*	pAckMsg, IN	SynSipCallHandle hCall, IN SynSDPMessage* pLocalSDP,
	IN SynSDPMessage* pRemoteSDP, UCHAR enc_flag, UCHAR enc11_value);
int	ProcessRecvInvite(IN SynSipEventHandle  hEvent);
//+++start+++added by ym for DS-36066 客户希望我方中继网关能支持Sip replaces 2014/05/07
int	ProcessRecvInviteWithReplaces(IN SynSipEventHandle  hEvent, IN SipChannel * pSipCh, char *szCallerID);
//+++end+++added  by ym for DS-36066 客户希望我方中继网关能支持Sip replaces  2014/05/07
int	ProcessRecvAck(IN SynSipEventHandle  hEvent);
int	ProcessRecv1xx(IN SynSipEventHandle  hEvent);
int	ProcessRecv180(IN SynSipEventHandle  hEvent);
int	ProcessRecvOther18x(IN SynSipEventHandle  hEvent);
int	ProcessRecv200(IN SynSipEventHandle  hEvent);

//Handle Recv Error Response(4xx ~ 6xx) Event.
int	ProcessRecvErrResp(IN SynSipEventHandle  hEvent);

// Handle Recv 3xx Event.
int	ProcessRecvRedirect(IN SynSipEventHandle  hEvent);

//+++START+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21
//处理300消息呼叫失败后的重新选择
int ProcessMultipleChoices(IN SipChannel* pCh, IN SynSipCallHandle hCall);
//+++END+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21

//在这个状态下，不要直接删除Call对象，统一交给Hangup来释放.
int	ProcessReleased(IN SynSipEventHandle  hEvent);

//关闭Call的语音通道，状态迁移到挂起
//(增加该event的操作目的是在某些closed情况下, 向release迁移需要等待一定的时间,因此在此事先将channel释放.)
int	ProcessClosed(IN SynSipEventHandle hEvent, IN BOOL isTimeout);

int	ProcessRecvNewMsgInCall(IN SynSipEventHandle  hEvent);

//处理所有A3未进行默认处理的消息
int	ProcessUnknowMsg(IN SynSipEventHandle  hEvent);

int	ProcessRecvReinvite(IN SynSipEventHandle  hEvent);
int	ProcessNetworkDisconn(IN SynSipEventHandle  hEvent);
int	ProcessNetworkResume(IN SynSipEventHandle  hEvent);
int	ProcessRegisterFailed(IN SynSipEventHandle  hEvent);
int	ProcessRegisterSucced(IN SynSipEventHandle  hEvent);
int GetBoardId(int ch);	//wza
int GetBChId(int ch);
int GetRegisteredBoardID(IN char* szUsername);
int GetRegisteredBoardIDByDomain(IN char* szDomain);	//added by netwolf for OS-301，仅通过域名判断空闲通道
ESynCardType SIPGetBoardType(int nBId);
int	SipUtilsStartMediaStreams2(IN int Did, IN BOOL isCallee,IN int bSDPinRsp,
	IN SynFormatMessage* pRspMsg, IN SynSipCallHandle hCall, IN SynSDPMessage* pLocalSDP,
	IN SynSDPMessage* pRemoteSDP, UCHAR enc_flag, UCHAR enc11_value);
int SipGetRtpCount(int chID);
int CheckSipCardMgr(SipCardManager* pSipCardMgr,int nFlag);
int SipUtilsCallDetachWithChannel2(IN SipChannel* pChObj, IN	ESipCallState eCallState, IN ESipCallStateChgRs	eCallRs, 
								   IN int wDialResult, 
								   IN int wFailReason,
								  IN BOOL bDialOut);
void ModifyOctT38Attr(int ChID, osip_body *pBodyTmp);
int WriteToFile1(char *filename,char* info);

int	SipUtilsStartMediaStreamsForOther(IN int nSiptrunkId, IN int chID, IN char * strremotesdp,OUT char* strlocalsdp, UCHAR enc_flag, UCHAR enc11_value, UCHAR sdp_flag);
int	SipUtilsStopMediaStreamsForOther(IN int chID);
int SipUtilsBindIPAndTDMCh();

/*+++start+++ add by cwj for mn-1132*/
//由于A3层在解析过程中有可能出现头字段丢失或者解析不正确，防止崩溃
enum
{
	SIP_VIA_HEADER =0 ,
	SIP_FROM_HEADER,
	SIP_TO_HEADER,
	SIP_CONTACT_HEADER,
	SIP_CALLID_HEADER,
	SIP_CONTERT_TYPE_HEADER,
	SIP_MAX_HEADER
};
int ValidSipMsgHeader(IN SipEvent*pEvent,IN int nHeaderType = -1);
/*+++end+++*/


//全局呼叫信息结构体
//SGW_IP_CH_NUM  最大IP通道数，SBC500是1024个IP通道
typedef struct tagOCTSESSIONINFO
{
	int octid;
	int nPayload;
	int nRtpPayload;
	int nPtime;
	int nAmrAlign;
}OCTSESSIONINFO, *POCTSESSIONINFO;

typedef struct tagOCTCONNECTINFO
{
	int nConnectCh; //连接的通道，以第一个通道为基础，另外一个通道的连接通道是自己。
}OCTCONNECTINFO, *POCTCONNECTINFO;

typedef struct tagNETFORWARDINFO
{
	struct local_remote_info info_local;
	struct local_remote_info info_remote;

	struct local_remote_info info_rtcp_local;
	struct local_remote_info info_rtcp_remote;

}NETFORWARDINFO, *PNETFORWARDINFO;

typedef struct tagCALLDATA
{
	OCTSESSIONINFO OctSessionInfo[SGW_IP_CH_NUM]; //oct session信息
	OCTCONNECTINFO OctConnectInfo[SGW_IP_CH_NUM]; //oct连接信息
	NETFORWARDINFO NetForwardInfo[SGW_IP_CH_NUM]; //网络转发信息
}CALLDATA,*PCALLDATA;



/* +++ start +++ add by jince problem: 	OS-12487 D型FAX */
#if    defined(S905X_LINUX)
#define MAX_UINT8	0xFF
#define MAX_UINT16	0xFFFF
#define MAX_UINT32	0xFFFFFFFF
#define MAX_INT32	0x7FFFFFFF
#define IP_VERSION_V4 4
#define IP_VERSION_V6 6
//传真模式
typedef enum _T38_FaxMode
{
	TFM_VBD,
	TFM_T38,
	TFM_Disable,
}T38_FaxMode;

//T38训练方式
typedef enum _T38_Rate_Management
{
	TRM_LocalTCF	= 1,
	TRM_TransferTCF	= 2,
}T38_Rate_Management;

//T38译码模式
typedef enum _T38_FacConvOpt
{
	TF_HFBMR,
	TF_HTMMR,
	TF_TJBIG,
}T38_FacConvOpt;

//T38纠错模式
typedef enum _T38_EC_MODE
{
	TEM_RED,
	TEM_FEC,
}T38_EC_MODE;
#endif
/* +++ end +++ 2018.8.25 */








#ifdef __cplusplus
}
#endif

#endif // !defined(__SYNWAY_A3_SIPCALLOUT_H__)

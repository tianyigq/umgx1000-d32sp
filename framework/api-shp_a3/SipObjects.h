/*  SipObjects.h  */
#ifndef __SYNWAY_A3_SIPCALLS_H__
#define __SYNWAY_A3_SIPCALLS_H__

#pragma warning (disable : 4786)

#include "../../protocol/voip.sip-synsip/ortp.h"
#include "../../protocol/voip.sip-synsip/SynEvent.h"
#include "../../protocol/voip.sip-synsip/SynCommonUtils.h"
#include "../../protocol/voip.sip-synsip/SynSdp.h"

/* Head files in C++ */
#include <string>
#include <iostream>
#include <list>
#include <map>
#include <vector>
using namespace std;

#ifdef __cplusplus
extern "C"
{
#endif

SYN_DECLARE_HANDLE(SynSipCallHandle);
SYN_DECLARE_HANDLE(SynSipCallMgrHandle);
SYN_DECLARE_HANDLE(SynSipRTPInfoHangdle);

//数据定义的转换
typedef struct
{
	const char*		strValue;
	int				enumValue;
} ConvertValue;	    //将Enum转换成String

typedef struct
{
	int				newValue;
	int				srcValue;
} ConvertIntValue;	//将SynSIP状态标识转换成A3状态标识


extern ConvertValue cvCallObjState[];			//描述当前Call状态
extern ConvertValue cvCallChangeReasonState[];	//描述当前Call状态改变的原因

//会话方向
typedef enum
{
	e_SIP_DIRECTION_UNDEFINED = -1,
	e_SIP_DIRECTION_INCOMING,				//Incoming 
	e_SIP_DIRECTION_OUTGOING				//Outgoing 
} ESipCallDire;


//会话内的Subscribe状态
typedef enum 
{
	e_SIP_CALLIN_SUBCRSTATE_UNKNOWN,        //Unknown Subscription State
	e_SIP_CALLIN_SUBCRSTATE_PENDING,        //Pending Subscription State
	e_SIP_CALLIN_SUBCRSTATE_ACTIVE,         //Active Subscription State
	e_SIP_CALLIN_SUBCRSTATE_TERMINATED      //Terminated Subscription State
} ESipCallSubs;


//会话的内部状态，该状态表现SynSIP的CallLeg状态机
typedef enum
{
   	e_SIP_CALL_STATE_UNDEFINED = -1,
   	e_SIP_CALL_STATE_IDLE,					//0，空闲
   	e_SIP_CALL_STATE_UNUSABLE,				//1，通道不可用	
	e_SIP_CALL_STATE_CONNECTED,				//2，通话
	e_SIP_CALL_STATE_PENDING,				//3，会话终止    	
	e_SIP_CALL_STATE_DIALING,				//4，主叫拨号
	e_SIP_CALL_STATE_PROCEEDING,			//5，主叫拨号
	e_SIP_CALL_STATE_RINGBACK,				//6，回铃
	e_SIP_CALL_STATE_REDIRECTED,			//7，转寄
	e_SIP_CALL_STATE_RINGING,				//8，被叫震铃
	e_SIP_CALL_STATE_ACCEPTED,				//9，被叫等待进入通话
	e_SIP_CALL_STATE_LOCK,					//10, 通道处于Lock状态
	e_SIP_CALL_STATE_SESSION_PROCEEDING,	//11, 队列正在进行
	e_SIP_CALL_STATE_ON_HOLD				//call on hold
} ESipCallState;


//会话的内部状态发生改变时，原因值
typedef enum
{
    e_CALL_REASON_UNDEFINED = -1,
    e_CALL_REASON_LOCAL_INVITING,			//本端发送INVITE请求(主叫)
    e_CALL_REASON_LOCAL_SENTACK,			//本端发送ACK消息(主叫)
	e_CALL_REASON_LOCAL_CANCEL,				//本端取消呼叫(主叫)
    e_CALL_REASON_LOCAL_RECVPROVRESP,		//本端接收到临时响应(主叫)
    e_CALL_REASON_WAIT200_TIMEOUT,			//本端2xx超时(主叫)
    e_CALL_REASON_REMOTE_ACCEPTED,			//远端接受呼叫请求(主叫)
	e_CALL_REASON_REMOTE_REJECT,			//收到4xx ~ 6xx错误响应(主叫)
    e_CALL_REASON_REMOTE_REDIRECTED,		//本端收到3xx响应(主叫)
	e_CALL_REASON_WAITUSER_TIMEOUT,			//等待用户调用SsmPickup超时(被叫)
    e_CALL_REASON_LOCAL_REJECT,				//本端拒绝呼叫请求(被叫)
    e_CALL_REASON_LOCAL_ACCEPTED,			//本端接受呼叫请求(被叫)
    e_CALL_REASON_LOCAL_RECVACK,			//本端接收到ACK消息(被叫)
	e_CALL_REASON_LOCAL_CONFIG_NOACK,       //本地配置不收200OK的ACK
    e_CALL_REASON_REMOTE_INVITING,			//收到INVITE请求(被叫)	
    e_CALL_REASON_LOCAL_CLOSED,				//本端进行主动关闭
    e_CALL_REASON_REMOTE_CLOSED,			//本端recv BYE
	e_CALL_REASON_NETWORK_ERROR,			//收到网络错误事件
	e_CALL_REASON_OPERATOR_FAIL,			//执行函数时操作失败,进行主动关闭操作  
    e_CALL_REASON_EVENT_RELEASE,			//执行对挂机操作的释放动作
	e_CALL_REASON_EVENT_SESSION_PROCEEDING,	//收到18X状态信息
	e_CALL_REASON_EVENT_ON_HOLD,			//收到onhold消息，added by xudong for sc-5427, 2011.12.29
	/** start add by jince problem:DS-8908  呼叫转移成功后，释放呼叫**/
	e_CALL_REASON_EVRNT_REFER_ACCEPT,
	e_CALL_REASON_EVRNT_REFER_REFUSE,
	/** end **/
	e_CALL_REASON_EVENT_STUN_FAILED,		//call过程中stun失败 added by xxj for DS-16668 2013.02.27
	e_CALL_REASON_UNKNOWN
} ESipCallStateChgRs;


//会话的音频通道状态
typedef enum
{
    e_SIP_CALL_AUDIO_CLOSED = -1,
    e_SIP_CALL_AUDIO_OPEN = 1
} ESipCallAudioFlag;

//SIP通道的状态
typedef enum 
{
	e_SIP_CHANNEL_UNINITIALIZE = -1,
	e_SIP_CHANNEL_IDLE,
	e_SIP_CHANNEL_USED,
	e_SIP_CHANNEL_LOCK,
	e_SIP_CHANNEL_HOLD,	//内部状态,当前被保留等待某件事件处理完,在此状态下禁止对其操作
	e_SIP_CHANNEL_UNUSABLE,
	e_SIP_CHANNEL_REGING,	//注册中
	e_SIP_CHANNEL_REGFAILED,	//注册失败
	e_SIP_MEDIA_LOCK,
	e_SIP_MEDIA_OPEN,
	e_SIP_STUN_FAILED
} ESipChState;


/*add by qiweiguang for sc-2325*/
#if 1
//Refer后的状态
typedef enum
{
   	e_SIP_REFER_STATE_IDLE,		

   	e_SIP_REFER_STATE_TRYING,		/*100*/
	e_SIP_REFER_STATE_RINGBACK,	/*180*/
	e_SIP_REFER_STATE_SUCCESSFUL,/*200ok ,3XX*/
	e_SIP_REFER_STATE_FAIL,/*4xx,5XX,6XX消息*/
	e_SIP_REFER_STATE_UNUSABLE = 40,

} ESipReferState;
#endif
/*add end*/

//描述定位一个会话的索引键，用于SynSIP抛出的事件
typedef struct
{
	int	nCID;  
	int	nDID; 
} SipCallKey;	

//SipCall管理器，是SipCall对象（包括Active call和Pending Call）的链表
typedef struct
{
	list<SynSipCallHandle>	lstPendingCall;				//非活动的CALL对象 
	map<int, SynSipCallHandle> 	mapActiveCall;			//活动的会话对象	
	SynSipMutex*			pMgrMutex;					//操作锁
} SipCallMgr;

struct SipRecvRtpInfo
{
	BOOL	bSameIpaddr;
	DWORD	dwRecvRtpCount;
	DWORD	dwWaitRtpTime;
};

//+++START+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21
//存储300路由的urls
typedef struct stMultipleChoicesAddr
{
	char         szUrl[MAX_SIPIP_ADDR_LENGTH];
}stMultipleChoicesAddr;
//+++END+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21

//描述一个会话，对应osip的一个通话(Session?)
typedef struct 
{
	int						nAppCh;										//CALL的AppCh号				
	BOOL					bInitialized;								//CALL是否允许后续操作
	SipCallMgr*				pMgr;										//CALL Manager的指针
	int						nTransactionID;								//CALL当前激活的TID
	int						nCallID;									//CALL当前激活的CID
	int						nDialogID;									//CALL当前唯一的DID
	ESipCallDire			eDirection;									//CALL的呼叫方向
	SynSipMutex*			pMutexLock;									//CALL对象操作锁
	ESipCallState			eState;										//CALL对象当前状态
	ESipCallStateChgRs		eReason;									//CALL对象当前状态迁移原因
	char 					szCallerDisplayname[MAX_SIPIP_ADDR_LENGTH];	//主叫的DISPLAYNAME
	char 					szCallerUri[MAX_SIPIP_ADDR_LENGTH];			//主叫的SIP URL
	/*add by qiweiguang for aj-142 主叫的扩展信息20090112*/
	char                    szCallerDisplaynameEx[MAX_SIPIP_ADDR_LENGTH];//存放主叫DisplayName的原始数据
	char                    szCallerUriEx[MAX_SIPIP_ADDR_LENGTH];//存放主叫SIP URL的原始数据
	/*add end qwg*/
	char					szCalleeDisplayname[MAX_SIPIP_ADDR_LENGTH];	//被叫的DISPLAYNAME
	char 					szCalleeUri[MAX_SIPIP_ADDR_LENGTH];			//被叫的SIP URL
	char 					szRemoteSdpAaudioIp[MAX_SIPIP_ADDR_LENGTH]; //远端的SDP中音频通道地址
	int						nRemoteSdpAudioPort;						//远端的SDP中音频通道端口
	ULONG					nLocalSdpAudioPort;							//本端的SDP中音频通道端口 @2007.7.17
	ESipCallAudioFlag		nEnableAudio;     							//语音流启动标志(1启动,-1关闭)
	RtpSession*				pRtpSession;								//RTP流Session的句柄
	ULONG					dwSendTimestamp;							//RTP流发送时间戳
	SynSipMutex*			pTsMutexLock;								//RTP流发送时的锁
	ULONG					dwRecvTimestamp;							//RTP流接收时间戳	
	int						nCurrPayload;								//内部使用的Payload 
	int						nRtpPayload;							   //RTP流中使用的Payload
	int						nPtime;									   //协商后的ptime，0表示使用默认值
	ESipMediaControlType	nLocalSendrecv;								//_SENDRECV,_SENDONLY,_RECVONLY
	ESipMediaControlType 	nRemoteSendrecv;							//_SENDRECV,_SENDONLY,_RECVONLY
	int						nDynTvNumber;								//RFC2833中远端使用的Payload协商值
	void*					pAppBuf;									//应用程序传入的数据
	BOOL					bStateAutoTransfer;							//空闲状态自动迁移允许标志
	// +++Start++ added by hunnad for get contact uri from invite message,2007.11.6
	list<char *>			lstContact;									// Contact地址列表
	// +++End+++ added by hunnad for get contact uri from invite message,2007.11.6
	ESipReferState			eReferState;
	/*add by qiweiguang for sc-2411*/
	BOOL					IsOPTIONSRevResp;
	ULONG           		dwSentOptionsTime;//发送Options的频率
	BOOL					IsSentOptions;
	/*add end*/
	unsigned long           dwAutoHangupTime;
	//+++start+++ added by dwf for DS-7229,2012.02.23
	char*					szRemoteSDPMsg;
	int						nSDPLength;
	//+++ end +++ added by dwf for DS-7229,2012.02.23
	/* +++ start +++ add by jince problem:DS-13429 修改原因：添加invite消息体 */
    SynFormatMessage*		InComInviteMsg; 
    int             		nRemotePort;
	/* +++ end +++ 2012.9.27 */
	char 					szRegUserName[MAX_SIPIP_ADDR_LENGTH];
	BOOL 					bFaxFlag;
	char 					szLocalSipPort[MAX_SIP_PORT_LENGTH];  //接收该SIP消息的本端端口
	char 					szRemoteUri[MAX_SIPIP_ADDR_LENGTH];	
	int						nRSeqNum;
	int						nInfoSeqList[MAX_SIPIP_ADDR_LENGTH];
	int						nInfoSeqSize;
	SynSDPMessage*			pRemoteSDPInfo; // added by ykf for DS-51027 客户使用SBO要实现两个功能  2017.01.03
	BOOL					bUseSrtpInOffer;					//本端发起的sdp是否使用srtp
	int						nSrtpCryptoSize;					//存储的srtp加密key的数量
	SalSrtpCryptoAlgo 		srtpcrypto_generate[SDP_CRYPTO_LINE_MAX];	//存储当前通道产生的srtp加密key，用于构建sdp时使用！之所以这么做是为了防止一个会话出现不同的本端key！
	bool					bReIvt; //是否对ReIvt进行回复 added by ykf for DS-51027
	int 					nHangupReasonType;   //add by ykf 
} SipCall;

struct SipChRegister
{
	char szChServerAddress[MAX_SIPIP_ADDR_LENGTH];	//Sip URL for Registar Server.
	char szChUserName[MAX_SIPIP_ADDR_LENGTH];		// Register User Name
	char szChDisplayName[MAX_SIPIP_ADDR_LENGTH];		// Register DisplayName
	char szChPassword[MAX_SIPIP_ADDR_LENGTH];		// Register Password
	char szChRealm[MAX_SIPIP_ADDR_LENGTH];		// Register Realm
	char szChLocalIdentity[MAX_SIPIP_ADDR_LENGTH];
	char szChRegFaileInfo[MAX_SIPIP_ADDR_LENGTH];	//the sip register failed result
	/* +++ start +++ add by jince problem:OS-3812 */
	char szChOutBoundProxyAddr[MAX_SIPIP_ADDR_LENGTH];	
	char szChAuthUserName[MAX_SIPIP_ADDR_LENGTH];
	/* +++ end +++ 2013.11.6 */
	int	 nChRegId;
	int	 nChOldRegId;
	int	 nChRegExpires;								//Sip Register Expires Value.
	BOOL bChUnRegistering;							//标志已经发送取消注册请求，等待结果中
	int	 nChRetryRegCount;
	BOOL isUpdateRegister;
	/* +++ start +++ add by jince problem:Q5315-32 问题35 */
	BOOL isUnResponseRegisterFailed;
	/* +++ end +++ */
	int	 nMultiChReg;//多通道注册标志
	int	 nChBegin;
	int	 nChEnd;
};

typedef struct 
{
	int					nAppCh;										//CALL的AppCh号				
	char 				szRemoteSdpAaudioIp[MAX_SIPIP_ADDR_LENGTH]; //远端的SDP中音频通道地址
	NtInt32s			nRemoteSdpAudioPort;						//远端的SDP中音频通道端口
	NtInt32u			nLocalSdpAudioPort;							//本端的SDP中音频通道端口 @2007.7.17
	ESipCallAudioFlag	nEnableAudio;     							//语音流启动标志(1启动,-1关闭)
	
	RtpSession*			pRtpSession;								//RTP流Session的句柄
	NtInt32u			dwSendTimestamp;							//RTP流发送时间戳
	NtInt32u			dwRecvTimestamp;							//RTP流接收时间戳	
	NtInt32s				nCurrPayload;								//RTP流中使用的Payload
	ESipMediaControlType	nLocalSendrecv;								//_SENDRECV,_SENDONLY,_RECVONLY
	ESipMediaControlType 	nRemoteSendrecv;							//_SENDRECV,_SENDONLY,_RECVONLY
	NtInt32s				nDynTvNumber;								//RFC2833中远端使用的Payload协商值
	SynSipMutex*			pTsMutexLock;
	void*				pAppBuf;									//应用程序传入的数据
	
} RTPInfo;

typedef struct
{
   int    nMsgType;
   DWORD  dwParam;
   char   szSipMsgFieldName[256];
   char   szSipMsgFieldValue[512];
}stSipMsgFieldParamter;	


typedef struct stInviteHeader
{
    char            szInviteHeaderName[512];
	char            szInviteHeaderValue[512];
}stInviteHeader;			       			
//描述SIP对话中通道，对应一个硬件通道
#define MAX_USER_INVITE_HEADER 20 //最大允许上层设置的invite头数量
typedef struct 
{
	int				dwID;											//通道的AppCh号
	ESipChState		eState;											//通道的状态
	/* +++ start +++ add by jince problem:Q5321-90 修改原因：记录先前通道状态 */
	ESipChState     PreState;
	/* +++ end +++ 2012.12.19 */
	BOOL			bEnCallerStr;									//是否已指定过通道的主叫号码
	char			szCaller[MAX_SIPIP_ADDR_LENGTH];				//通道的主叫号码,仅在呼出时有意义	
	int				nOnlyAudioType;									//用于动态改变被叫方的Codec
	char			bForward;										//是否指定需要转寄
	char			szForwardUri[MAX_SIPIP_ADDR_LENGTH];			//通道的转寄号码,仅在呼入时有意义
	BOOL			bStopTxDtmf;//add by wza 2007.11.1				//是否停止发送DTMF	
	SipChRegister	SipChRegInfo;
	SynSipMutex*	pChanLock;										//操作锁
	int				nDirection;										//呼叫方向.0：允许呼入不允许呼出；1：允许呼出不允许呼入; 2：允许呼入呼出
	BOOL            bEnUserNameStr;                                                     /*是否已指定通道的UserName*/
	char            szUserName[MAX_SIPIP_ADDR_LENGTH];              /*指定的UserName*/
	BOOL			bEnIpAddr;
	char			szNewIPAddr[MAX_SIPIP_ADDR_LENGTH];    /*指定的IP地址*/
	int				nStunPublicPort;
	char			szStunPublicAdd[MAX_SIPIP_ADDR_LENGTH];
	int				nSipPendingReason;
	SipRecvRtpInfo  Siprecvrtpinfo;
	int				nCurrPayload;

	stSipMsgFieldParamter stSipMsgFiledPara[10];
	int              nTotalSipMsgField;
	/* +++ start +++ add by jince problem:OS-4474 */
	stInviteHeader  stInviteheader[MAX_USER_INVITE_HEADER];
	int             nInviteheadernum;
	BOOL			bBindFlag;
	/* +++ end +++ 2014.1.21 */
	int				nIPId;	//0:网口1地址,1:网口2地址
	int				nPortId; //本地SIP端口 ID

	//+++START+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21
	int				nMultipleChoicesTag;//标志收到300 且需要选择下一个IP地址进行呼叫
	int				nNextSelPosIndex;
	int				nMultipleChoicesAddrNum;
	stMultipleChoicesAddr stMCAddr[10];
	//+++END+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21

	int				nSipTransportProtocol;	//0:UDP 1:TCP 2::TLS
	BOOL			bUseSrtpInOffer;		//use srtp

	int 			nIPSideSendTone;  //DS-57785  特殊需求带P-Early-Media并且参数值为inactive 需要网关IP侧放回铃音

	int				n18xCode;		//当前通道收到的180或者181,182,183值。为0表示没有收到过！

	BOOL            bIms;          //sip注册IMS使能开关   add by fangbo for SMG2170-1  bug27, 2018-02-05
	
	char			szOutBoundIP[MAX_SIPIP_ADDR_LENGTH];
	int             nOutBoundPort;     
} SipChannel;


//SipChannel管理器，是SipChannel对象的链表
typedef struct
{
	list<SipChannel*>	lstChannel;	
	SynSipMutex*		pChanMgrLock;
	list<SipChannel*>::iterator	NextSearchIterPostion;
	BOOL				bInitialized;
} SipChannelMgr;

enum MediaType
{
	MEDIA_AUDIO = 0,
	MEDIA_IMAGE,
};

//销毁Call内部资源，Call本身销毁由CallManager负责.
//销毁Call时，不会发送任何SIP消息和事件。	
int	 SipCallDestruct(IN SynSipCallHandle hCall);

//接受呼入请求
//1) 执行正确,返回正确并将状态迁移到Acceped状态.
//2) 执行失败,返回失败并将状态迁移到Terminated状态.
int SipCallAccept(IN SynSipCallHandle hCall,IN char* pNatContactAddr, IN ULONG pNatContactPort, char *szCallerID);

//进行呼叫转移
int	 SipCallTransfer(IN SynSipCallHandle hCall, IN LPCSTR pszReferTo);

// +++Start+++ modified by hunnad for autodialresult,2007.12.11
void  SipCallClose(IN   SynSipCallHandle				hCall,
				   IN   ESipCallStateChgRs				eReason,
				   IN	BOOL							bChangeState,
				   IN	int								wDialResult,
				   IN	int								wFailReason,
				   IN   BOOL							bDialOut);
// +++End+++ modified by hunnad for autodialresult,2007.12.11

// +++Start+++ added by hunnad for autodialresult,2007.12.11
int	SipCallSetAutoDialResultAndState(IN  SynSipCallHandle		hCall,
												 IN  ESipCallState			eState,
												 IN  ESipCallStateChgRs		eReason,
												 IN  int					dwDialResult,
												 IN  int					dwFailReason);

// +++End+++ added by hunnad for autodialresult,2007.12.11 

//正常结束当前的Call,本函数不处理语音流
//在呼叫结束时,如果使用了函数DetachChannelStepX函数,
//会导致Audio操作失败,所以在函数SipCallClose()基础上去掉Audio操作.
void  SipCallCloseNotProcessAC(IN SynSipCallHandle	hCall);

//强制结束Call对象，Call本身的资源不会被销毁.
//1) 不会发送任何SIP消息，但是会触发“CallRelease”事件。
//2) 会检查当前Audio的情况，并进行关闭.
//3) 检查当前Call状态，并更新当前Call的状态。
void  SipCallTerminate(IN SynSipCallHandle	hCall, IN ESipCallStateChgRs eReason);

//发起一个呼叫
int SipCallMake(IN int nCh, IN SynSipCallHandle	hCall,IN LPCSTR pFrom, IN LPCSTR pTo,
				IN char* pRouteAddr,IN void* pAppData,IN char* pNatAddr, IN ULONG dwNatPort, IN BOOL bPopStateEvent);
//通过注册ID发起一个呼叫 added by xudong for sip truck,2013.03.18
int  SipCallMakeByRegId(IN	int	nCh,IN	int	nRegId,IN SynSipCallHandle	hCall,IN LPCSTR pFrom,IN LPCSTR pTo,IN char* pRouteAddr,IN void* pAppData,
				 IN	char* pNatAddr, IN ULONG dwNatPort,IN BOOL bPopStateEvent);

//发送一个带外方式的DTMF消息包
int	SipCallSendOutboundDtmf(IN 	SynSipCallHandle hCall,IN	int nDtChar);

//接收一个RTP数据包
int	SipRtpRecvPackage(IN SynSipCallHandle hCall, IN unsigned char* pInBuffer, IN int len);

//发送RTP数据包
int	SipRtpSendPackage(IN SynSipCallHandle hCall, IN const char* pszBuffer,IN int	nBufferLen);

int	SipRtpSendDtmfPackage(IN SynSipCallHandle hCall, IN const char dtmfChar);

//设置Call对象的DID
void SipCallSetDialogID(IN  SynSipCallHandle hCall,IN int did);

//设置Call对象的TID
void SipCallSetTransactionID(IN SynSipCallHandle hCall,IN int tid);

//远端的SDP中描述的Audio通道IP地址和端口
//1. 调用Get函数时，用户负责分配pAddr的内存，最好大于50个字符.
//2. 调用Set函数时，pAddr的字符长度应小于50个字符.
void SipCallSetRemoteSDPInfo(IN SynSipCallHandle hCall,IN int port,IN  char* pAddr); 

//设置当前会话对象Audio是否开启标志
int  SipCallGetAudioRunFlag(IN SynSipCallHandle hCall,IN ESipCallAudioFlag*	nFlag);
void SipCallSetAudioRunFlag(IN SynSipCallHandle	hCall, IN ESipCallAudioFlag	nFlag);

//设置会话的语音方向，只说/只听/听说,
//1) 去掉操作锁，因为Set操作的执行不允许重入。
//2) 参数bLocal：指示是本端的特性还是远端的特性.
void SipCallSetAudioDirection(IN SynSipCallHandle hCall,IN BOOL bLocal,IN ESipMediaControlType direct);

//获得和改变Call状态
int  SipCallGetCurrState(IN SynSipCallHandle hCall, OUT ESipCallState*	peState, IN BOOL bNeedLock);
int  SipCallSetCurrState(IN SynSipCallHandle hCall, IN  ESipCallState eState,
						IN ESipCallStateChgRs	eReason,IN BOOL bNeedsLock);

//获得会话的方向，也就是主叫还是被叫
//去掉操作锁，因为设置的操作仅在创建Active Call才进行。
int SipCallGetDirection(IN	SynSipCallHandle hCall,OUT	ESipCallDire* peDirect);


//设置Caller的信息:displayname,SIP Uri;该值的获得:被叫INVITE、主叫180/200中
//1) 调用Get函数时，用户负责分配pszCallerDisplayname/pszCallerSipUri的内存，最好大于256个字符.
//2) 调用Set函数时，pszCallerDisplayname/pszCallerSipUri字符长度应小于256个字符.
void SipCallSetCallerInfo(IN SynSipCallHandle hCall, IN char* pszCallerDisplayname, //<256
						  IN char*	pszCallerSipUri);	  //<256


/*add by qiweiguang for aj-142*/
void SipCallSetCallerExInfo(IN SynSipCallHandle hCall, IN char* pszCallerDisplayname, //<256
						  IN char*	pszCallerSipUri);	  //<256
/*add end*/

//设置INVITE消息的Request URI的值
void SipCallSetCalleeInfo(IN SynSipCallHandle hCall, IN char* pszCalleeDisplayname, //<256
						  IN char* pszCalleeSipUri);	  //<256

//取得Contact字段的值
//added for 北京亿通网讯
int	SipCallSetContactList(IN  SynSipCallHandle hCall, IN SynSipList contactList);
int	SipCallGetContactList(IN SynSipCallHandle hCall, OUT char	*szBuffer, IN OUT int *pSize);


//获得和设置当前RTP Handle句柄。
//去掉操作锁，因为设置的操作仅允许线程单入。
int	 SipCallGetRtpSessionHandle(IN SynSipCallHandle hCall, OUT RtpSession**	ppSession);
void SipCallSetRtpSessionHandle(IN SynSipCallHandle hCall,IN	RtpSession* pSession);

//获得当前与Call绑定的通道号。
//去掉操作锁，因为不存在多线程设置的情况。
void SipCallSetAppChID(IN SynSipCallHandle hCall, IN int nChID);


//获得当前是否允许进行向空闲迁移的标志
int	 SipCallGetHangupFlag(IN SynSipCallHandle hCall, OUT BOOL* pbFlag);
void SipCallSetHangupFlag(IN SynSipCallHandle hCall);

//构造Call Manager对象
int	 SipCallMgrConstruct(OUT SynSipCallMgrHandle* phCallMgr);

//Destructs the call-leg manager freeing all resources.
//对当前CallMgr维护的Map for Active Call和Map for Pending Call中
//所有元素都进行销毁，销毁Call时，不产生SIP消息和SIP Event.
void SipCallMgrDestruct(IN SynSipCallMgrHandle hCallMgr);

//将所有Active Call终止,将其移到Pending CallObj中,用于处理网络错误等事件.
void SipCallMgrTerminateCalls(IN int nBId, IN ESipCallStateChgRs eReason);


//创建Active Call对象
//Creates a new Outgoing call-leg and replace handles with the
//application.  The new call-leg assumes the Idle state.
int  SipCallMgrCreateActiveCall(IN int ch,IN SynSipCallMgrHandle hCallMgr, IN ESipCallDire eDirection,
							   IN ESipCallState	eInitState, OUT SynSipCallHandle* phCall);

//以Call指针为索引，删除Call对象
void SipCallMgrDeleteActiveCallByHandle(IN SynSipCallMgrHandle hCallMgr,IN SynSipCallHandle	hCall);

//以通道为索引，删除Call对象
int  SipCallMgrDeleteActiveCallByCh(IN SynSipCallMgrHandle hCallMgr,IN ULONG ch);

//删除Pending Call对象
void SipCallMgrDeletePendingCall(IN SynSipCallMgrHandle	hCallMgr,IN	SynSipCallHandle hCall);

//通过Call Key来定位一个Call对象
//bUseDidFlag指示是否使用参数pKey中的did值来定位，
//某些时候，did可能未创建或是已销毁，此时可不将did作为Call Key的一部分。
int  SipCallMgrFindActiveCallByKey(IN SynSipCallMgrHandle hCallMgr,IN SipCallKey* pKey, 
								  IN BOOL	bUseDidFlag, OUT SynSipCallHandle* phCall);

//通过被叫号码来找
int  SipCallMgrFindActiveCallByCalledID(IN SynSipCallMgrHandle hCallMgr, IN char * strCalledID, OUT char *szCallerID, OUT SynSipCallHandle* phCall);

//通过通道来定位一个Call对象
int  SipCallMgrFindActiveCallByCh(IN SynSipCallMgrHandle hCallMgr,IN int ch, OUT SynSipCallHandle* phCall);

//+++start+++added by ym for DS-36066 客户希望我方中继网关能支持Sip replaces 2014/05/07
//通过Call-ID来定位一个Call对象
int  SipCallMgrFindActiveCallByCallID(IN SynSipCallMgrHandle hCallMgr, IN char * strCallID, OUT SynSipCallHandle* phCall);
//+++end+++added  by ym for DS-36066 客户希望我方中继网关能支持Sip replaces  2014/05/07

//通过cid来定位一个Pending Call对象
int  SipCallMgrFindPendingCall(IN SynSipCallMgrHandle hCallMgr,IN int	dwCid, OUT SynSipCallHandle* phCall);

//通过Call Object找到对应的通道号
int  SipCallMgrFindCh(	IN  SynSipCallMgrHandle	hCallMgr,IN	SynSipCallHandle hCall,	OUT int* ch);

//以通道号码为索引，将Call对象从Active中迁移到Pending List中
int  SipCallMgrDetachActiveCallByCh(IN SynSipCallMgrHandle	hCallMgr,IN int ch,OUT SynSipCallHandle* phCall);

//以Call为索引，将Call对象从Active中迁移到Pending List中
int  SipCallMgrDetachActiveCallByHandle(IN	SynSipCallMgrHandle hCallMgr,IN SynSipCallHandle hCall,OUT int* h);

void SipChInitialize(IN SipChannel* pCh, IN int nCh);
void SipChDestruct(IN SipChannel* pCh);
ESipChState SipChGetCurrentState(IN SipChannel*	pCh, IN BOOL bNeedLock);
void SipChSetCurrentState(IN SipChannel* pCh, IN ESipChState eState, IN BOOL	bClearTime);

//Get/Set Dynamic Caller String
int SipChGetCallerId(IN SipChannel* pSipCh, IN BOOL* pbEnCallerStr,IN int nCallerStrLen, IN char* pszCallerStr);

/*取得UserName qiweiguang*/
int	SipChGetUserName(IN SipChannel* pSipCh, OUT BOOL* pbEnUserNameStr,IN int nUserNameStrLen,OUT char* pszUserName);

//Get/Set Forwarding Uri String
//如果想取消之前设置的Forward，只需将bForwardFlag设置成FALSE
int  SipChGetForward(IN SipChannel* pCh,IN BOOL* pbForwardFlag, IN int	nForwardStrLen,IN char* pszForwardUri);
int	 SipChSetForward(IN SipChannel* pCh,IN BOOL bForwardFlag, IN LPCSTR pszForwardStr); //<256
int  SipChMgrSearchIdleCh(int nBId, IN SipChannelMgr* pChMgr,IN ESipChState eState, OUT SipChannel** ppCh);
int  SipChMgrSearchIdleCh2(int nBId, IN SipChannelMgr* pChMgr,IN ESipChState eState, OUT SipChannel** ppCh);
int  SipChMgrConstruct(IN	ULONG count,OUT SipChannelMgr** ppChMgr);
void SipChMgrDestruct(IN SipChannelMgr* pChMgr);
int  SipChMgrCreateCh(IN SipChannelMgr* pChMgr, IN  int nCh);
int  SipChMgrFindCh(IN	SipChannelMgr*	pChMgr, IN	int nCh,OUT SipChannel** ppCh);
int  SipChMgrFindSipChByRegId(IN int nRegId, OUT SipChannel** ppCh);
/* +++ start +++modify by jince problem: DS-8426 增加contact判断 */
int  SipChMgrFindSipChByUsername(IN LPCSTR szUsername, IN LPCSTR szRegSrvAddr,OUT SipChannel** ppCh,char *szContact);
/* +++ end +++*/
void SipChMgrSetChannelsState(IN int nBId, IN ESipChState eState);

/*add by qiweiguang sc-2325*/
int	SipCallGetReferState(IN  SynSipCallHandle hCall, OUT	ESipReferState* peReferState);
ESynsipReturn	SipCallSetReferState(IN SynSipCallHandle	hCall,IN ESipReferState eReferState);
ESipReferState SipGetReferStateByBody(IN const char* pstrBody);
/*add end*/
int	SipChGetIPAddr(IN SipChannel* pSipCh, OUT BOOL* pbEnIPAddr,IN int nIPAddrLen,OUT char* pszIPAddr);
/*add by qiweiguang for sc-2411*/
int	SipCallSendOptions(IN SynSipCallHandle hCall);
/*add end*/
//+++start+++ added by xudong for DS-3685
int SipCallCheckRtpTimeOut(IN SipCall *pCall, IN DWORD dwMaxInterval);
//+++ end +++ added by xudong for DS-3685
char* SipRetCodeAnalyze(int value);
void SipSetChFailedInfo(IN int nBId, IN char* pszFailedInfo);
void	SipRTPSetRtpSessionHandle(IN	SynSipRTPInfoHangdle	hRTPInfo,
								  IN	RtpSession*			pSession);
ESynsipReturn	SipRTPGetRtpSessionHandle(IN	SynSipRTPInfoHangdle	hRTPInfo,
										  OUT	RtpSession**		ppSession);
NtInt32s	SipRtpSendPackageA(IN SynSipRTPInfoHangdle		hRTPInfo,
							   IN const NtChar*			pszBuffer,
							   IN NtInt32s				nBufferLen);
NtInt32s	SipRtpRecvPackageA(IN SynSipRTPInfoHangdle	hRTPInfo,							  
							   IN unsigned char*		pInBuffer,
							   IN int				len);
int	SipRtpSendDtmfPackageForMedia(IN SynSipRTPInfoHangdle	hRTPInfo,IN const char dtmfChar);
void strReplace(char *result, char *source, char* s1, char *s2);
void getIPandPort(char *src, char *user, int nlenuser, char *ipaddr, int nlenip, int *port);
int JudgeStunIntranet(char* pRemoteAddr,char *pLocalAddr, char *pLocalMask);
int  SipSendReInvite(IN SynSipCallHandle	hCall, unsigned char ucMedia);
#ifdef __cplusplus
}
#endif

#endif /*__SYNWAY_A3_SIPCALLS_H__*/


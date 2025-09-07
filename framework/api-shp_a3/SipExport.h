/*  SipExport.h  */
#ifndef __SYNWAY_SIPEXPORT_H__
#define __SYNWAY_SIPEXPORT_H__

#include "../../protocol/voip.sip-synsip/SynStack.h"
#include "../../protocol/voip.sip-synsip/SynMsg.h"
#include "../../protocol/voip.sip-synsip/SynSdp.h"
#include "../../protocol/voip.sip-synsip/SynEvent.h"
#include "../../protocol/voip.sip-synsip/ortp.h"
#include "../../protocol/voip.sip-synsip/SynCommonUtils.h"
#include "shpa3api.h"


//聪明锁，省去了加锁解锁的麻烦过程
//但也不会加锁一大块代码
class SmartLock
{
public:
	SmartLock(CRITICAL_SECTION* lock)
	{
		m_bLocked = FALSE;
		m_pLock = lock;
	}
	~SmartLock()
	{
		if(m_pLock && m_bLocked)
			LeaveCriticalSection(m_pLock);
	}
	void SLock()	//加锁
	{
		if(!m_bLocked && m_pLock)
		{
			m_bLocked = TRUE;
			EnterCriticalSection(m_pLock);
		}
	}
	void SUnLock()	//解锁
	{
		if(m_bLocked && m_pLock)
		{
			m_bLocked = FALSE;
			LeaveCriticalSection(m_pLock);
		}
	}
private:
	CRITICAL_SECTION* m_pLock;
	bool m_bLocked;	
};


typedef int (WINAPI *pfnstunParseServerName)(char* name, StunAddress4 *addr);
typedef NatType (WINAPI *pfnstunNatType)(StunAddress4 *dest, bool verbose, 
									 bool* preservePort, /* if set, is return for if NAT preservers ports or not */
									 bool* hairpin ,  /* if set, is the return for if NAT will hairpin packets */
									 WORD port, /* port to use for the test, 0 to choose random port */
									StunAddress4* sAddr, /* NIC to use */
									int flag);
typedef int (WINAPI *pfnSynSipStackInit)(IN CFG_SIP* pCfgSip);

/* +++ start +++ add by jince problem:OS-1902 */
typedef int (WINAPI *pfnSynSipCheckNetChanged)(IN int nBoardID,IN int *NetConnectFlag);
/* +++ end +++ */

//把各个板卡的配置传递到sip stack中
typedef int (WINAPI *pfnSynSipStackReadCfg)(IN int nBoardId, IN CFG_SIP* pCfgSip);

//设置Ims网络环境
typedef int (WINAPI *pfnSynSipSetImsNetwork)(IN BOOL bImsNetwork, IN int siptrunkIndex);

//设置Dscp值
typedef int (WINAPI *pfnSynSipSetDscpCtrl)(IN PDscpControl pDscpCtrl);

//销毁SIP Stack 实例
typedef void (WINAPI *pfnSynSipStackDestruct)(void);

//查询当前是否支持pNum指定的Audio格式
typedef int (WINAPI *pfnSynSipStackIsSupportPayload)(IN int nBoardId, IN char* pNum, IN char* szRemoteHost);

typedef int (WINAPI *pfnCbSynSipStackGetVos11KeyCallback)(IN void* pf);

typedef int (WINAPI *pfnSynSipSetTrunkAudioCodec)(IN int nIndex, IN unsigned int nCodecCount, IN int *nAudioCodec, IN int *nCodecTime, IN char* szIP, char *szOutBoundIP, char *szRegister, char *szRealm, int bSipEnableEncrypt, unsigned char *ucEncryptkey);
typedef int (WINAPI *pfnSynSipGetIpbyDomainName)(IN char * szDomainName, OUT char* szIP);
//+++START+++added by gb for DS-41134 增加平均通话时长，invite速率

typedef int (WINAPI *pfnSynSipGetTrunkInviteNum)(IN char* szRemoteHost);
//+++END+++added by gb for DS-41134 增加平均通话时长，invite速率
typedef void (WINAPI *pfnSynSipStackUpdatePayload)(IN int *pCodecLst, IN int *pCodecTime, IN int nNum);

typedef void (WINAPI *pfnSynSipStackSetPara)(IN char *pName, IN unsigned long nValue);

//直接销毁Call对象，不发送任何SIP消息,
//函数的第2个参数用于指示是否要报告一个Call Release消息给应用层.
typedef int (WINAPI *pfnSynSipCallLegTerminated)(IN ULONG dwCallID, IN BOOL	bSendRelease);

typedef void* (WINAPI *pfnSynSipStackGetIDSInfo)();

typedef int (WINAPI *pfnSynSipStackGetErrCount)(IN int nType);
typedef int (WINAPI *pfnSynSipStackCleanErrCount)(IN int nType);
//编译并发送一个新的Register消息
typedef int (WINAPI *pfnSynSipStackRegisterMake)(IN	int	nBId,IN LPCSTR pUserName, IN LPCSTR pAuthUserName, IN LPCSTR pPassword, IN LPCSTR pRealm, IN char* pFromUrl, IN	LPCSTR pRegServerUrl, 
	IN	char* pContactAddr, IN	LPCSTR pRouterServerUrl, IN int nExpires, IN int nExpiresoffset, OUT int* pRegId, IN int nSipTransportProtocol, IN LPCSTR pLocalSipUsedEthIp, IN unsigned long ulLocalSipUsedEthPort);
typedef int (WINAPI *pfnSynSipStackSendAbrogateRegMake)(IN	int	nBId,IN LPCSTR pUserName, IN LPCSTR pCallID, IN LPCSTR pFromTag, IN LPCSTR pAuthUserName, IN LPCSTR pPassword, IN LPCSTR pRealm, IN char* pFromUrl, IN	LPCSTR pRegServerUrl, 
	IN	char* pContactAddr, IN	LPCSTR pRouterServerUrl, IN int nExpires, IN int nExpiresoffset, OUT int* pRegId,IN int nSipTransportProtocol, IN LPCSTR pLocalSipUsedEthIp, IN unsigned long ulLocalSipUsedEthPort);
//编译一个新的Authorization消息
typedef int (WINAPI *pfnSynSipStackAuthorizationMake)(IN int nBId, IN LPCSTR pUserName, IN LPCSTR pAuthUserName, IN LPCSTR pPassword, IN LPCSTR pRealm, IN char* pFromUrl, IN int nExpires);
/* +++ start +++ add by jince problem:Q5315-32 问题35 */
typedef int (WINAPI *pfnSynSipStackReleaseRegObjByRID)(IN int RID);
/* +++ end +++ */
typedef int (WINAPI *pfnSynSipStackRegisterUpdate)(IN int nProtocolType,IN int nExpires,IN int nExpiresoffset,IN int nRegId);

/* +++ start +++ add by jince problem:DS-46956  */
typedef int (WINAPI *pfnSynSipStackRegSendRegister)(IN signed int		nRegId);
/* +++ end +++ 2016.6.24 */

//处理Call请求的401/407响应事件，自动发送一个带认证信息的INVITE消息到远端(重复3次)
typedef int (WINAPI *pfnSynSipStackProcessRetryAction)(IN SynSipEventHandle phEvent);

typedef int (WINAPI *pfnSynSipStackProcessRetryActionEx)(IN SynSipEventHandle phEvent,IN char* szRegUserName);

/********************************SIP Message Layer Export Functions*************************************/
//编译一个新的INVITE消息
typedef int (WINAPI *pfnSynSipMsgBuildInitialInvite)(IN int nCh,IN int nBid,IN	const char* pToUrl, IN const char* pFromUrl,IN const char* pRouteAddr, 
	IN const char* pNatAddress, IN const ULONG dwNatPort, IN const char* pLocalSipUsedEthIp, IN unsigned long ulLocalSipUsedEthPort, IN const int nSipTransportProtocol, IN const int nSipSessionExpiresEnable, OUT SynFormatMessage**	ppInviteMsg);

//在SIP消息的头域增加Support字段，pValue是该字段的值，SynSIP中该值为固定的"100rel"
typedef int (WINAPI *pfnSynSipMsgSetSupported)(IN SynFormatMessage*	pMsg, IN const char* pValue);


//设置SDP消息中缺省的Audio信息，本函数会以传入的SDP消息为准
typedef int (WINAPI *pfnSynSipMsgSetAudioSDP)(IN SynFormatMessage* pMsg, IN SynSDPMessage* sdp);

//设置SDP消息中缺省的Audio信息，本函数会以配置指定的格式来完成SDP包，
//最后的2个参数都是填写在SDP包中的本端IP地址信息.
typedef int (WINAPI *pfnSynSipMsgSetDefaultAudioSDP)(IN int	nBoardId,IN SynFormatMessage* pMsg
	, IN const char*	addr, IN const LONG port,BOOL bUseSrtpInOffer, int nSrtpCryptoSize, SalSrtpCryptoAlgo *srtpcrypto_generate
	, IN const char *pLocalSipUsedEthIp, IN unsigned long ulLocalSipUsedEthPort);


typedef int (WINAPI *pfnSynSipMsgSetDefaultAudioSDPforSBO2000)(IN int	nBoardId,IN SynFormatMessage* pMsg,
													 IN const char*	addr, IN const char* sbofraddr, IN const LONG port); 

//设置消息的route字段，第2个参数是字段的值
typedef int (WINAPI *pfnSynSipMsgSetServiceRoute)(IN SynFormatMessage* pMsg,IN const char*	pRouteList);


//释放编译出的消息de数据
typedef void (WINAPI *pfnSynSipMsgFree)(IN	SynFormatMessage* pMsg);	

//消息级锁，所有在发送和编译消息时都最好调用加锁解琐操作
typedef int (WINAPI *pfnSynSipMsgLock)();
typedef int (WINAPI *pfnSynSipMsgUnLock)();

//发送INVITE消息，第2个参数是获得的cid的值
typedef int (WINAPI *pfnSynSipMsgSendInitialInvite)(IN SynFormatMessage* pMsg, OUT int*	pdwCallID);

typedef int (WINAPI *pfnSynSipMsgSetCallParams)(IN ULONG dwCallID, IN int nIPId, IN int nPortId);

//设置和获得Application Data的指针
typedef int (WINAPI *pfnSynSipMsgSetCallAppHandle)(IN ULONG dwCallID, IN void*	pAppData);
typedef int (WINAPI *pfnSynSipMsgGetCallAppHandle)(IN ULONG dwCallID, OUT void** pAppData);

//发送INVITE请求的响应，第3个参数指示了响应消息的具体内容，如果没有SDP内容，可以填写为NULL
typedef int (WINAPI *pfnSynSipMsgSendResp4Call)(IN ULONG dwTransactionID, 
												IN ULONG status, IN SynFormatMessage*	pMsg);

//编译一个INVITE请求的响应，一般的只针对有SDP内容的2XX响应
typedef int (WINAPI *pfnSynSipMsgBuildResp4Call)(IN ULONG dwTransactionID, IN ULONG status,
					IN char* pNatAddr,IN const ULONG dwNatPort,OUT SynFormatMessage** ppInviteMsg);

//设置jc是否开启会话定时器
typedef int (WINAPI *pfnSynSipSetSessionExpires)(IN ULONG dwCallID, IN int SipSessionExpires);

//在消息层上终止一个Call，该操作将判断当前Call的状态并决定发送何种终止Call的消息
typedef int (WINAPI *pfnSynSipMsgTerminatedCall)(IN ULONG dwCallID, IN ULONG dwDialogID);

//编译和发送一个在CallLeg内的PRACK消息
typedef int (WINAPI *pfnSynSipMsgBuildPrackInCall)(IN int dwTransID, INOUT SynFormatMessage** ppPrackMsg);
typedef int (WINAPI *pfnSynSipMsgSendPrackInCall)(IN int dwTransID, IN SynFormatMessage* pPrackMsg);

//编译和发送INVITE的最终响应
typedef int (WINAPI *pfnSynSipMsgBuildAckInCall)(IN	int	dwDialogID, INOUT SynFormatMessage** ppAckMsg);
typedef int (WINAPI *pfnSynSipMsgSendAckInCall)(IN int	dwDialogID, IN SynFormatMessage*pAckMsg);

//编译一个CallLeg内部的NOTIFY消息
typedef int (WINAPI *pfnSynSipMsgBuildNotifyInCall)(IN	ULONG dwDialogID,
													IN	int nSubscriptionStatus,INOUT SynFormatMessage** ppMsg);

//编译一个CallLeg内部的INFO消息，一般用于带外DTMF消息
typedef int (WINAPI *pfnSynSipMsgBuildInfoInCall)(IN ULONG dwDialogID,OUT SynFormatMessage** ppMsg);


//编译一个CallLeg内部的Refer消息
typedef int (WINAPI *pfnSynSipMsgBuildReferInCall)(IN ULONG	dwDialogID,
												   IN const char* pReferTo, OUT	SynFormatMessage** ppMsg);

//指定消息的Content-Type的值
typedef int (WINAPI *pfnSynSipMsgSetContentType)(IN	SynFormatMessage* pMsg, IN const char* pValue);

//指定消息的Contact的值
typedef int (WINAPI *pfnSynSipMsgSetContact)(IN	SynFormatMessage* pMsg, IN const char* pValue);

//清除消息的Contact的值
typedef int (WINAPI *pfnSynSipMsgDeleteContact)(IN SynFormatMessage* msg);

//使用本函数，用来发送所有位于CallLeg内的消息，第一个参数dwJID指示did
typedef int (WINAPI *pfnSynSipMsgSendRequestInCall)(IN	ULONG dwJID,IN SynFormatMessage* pMsg);


/*add by qiweiguang for sc-2411*/
//编译一个Call内的OPTIONS消息
typedef int (WINAPI *pfnSynSipMsgBuildOptionsInCall)(IN ULONG dwDialogID,OUT SynFormatMessage** ppMsg);
/*add end*/

//发送一个OPTIONS的应答消息
typedef int (WINAPI *pfnSynSipMsgSendOptionsAnswerInCall)(IN int dwTransID, 
														  IN ULONG status,IN SynFormatMessage* pMsg);


//获得指定消息的头域数据化的值，充分利用本函数可以获得消息的所有头域
typedef int (WINAPI *pfnSynSipMsgGetHeaderByName)(IN SynFormatMessage* pMsg, IN const char*	pName,
												 IN ULONG pos, IN SynFormatStrHeader** dest);

//对消息的指定头部的进行设置
typedef int (WINAPI *pfnSynSipMsgSetHeader)(IN	SynFormatMessage* pMsg, IN const char* hName, IN const char* hValue);

//指定消息的BODY的值，用于DTMF的带外发送，经过扩展可用于许多扩展应用
typedef int (WINAPI *pfnSynSipMsgSetMsgBody)(IN	SynFormatMessage* pMsg,IN const char* pBuf,IN int length);

/*add by qiweiguang for sc-2325*/
//获得指定消息的body数据化的值，充分利用本函数可以获得消息的所有头域
typedef int (WINAPI *pfnSynSipMsgGetBodyByName)(IN SynFormatMessage* pMsg, IN const char*	pName,
												 IN ULONG pos, IN SynFormatStrBody** dest);
/*add end*/

/********************************SDP Common Interface Export Functions*********************************/
//从指定的消息中获得SDP内容，本函数是SDP层与消息层的交汇
typedef SynSDPMessage* (WINAPI *pfnSynSipSDPGetInfoFromMsg)(IN SynFormatMessage* pMsg);

//+++start+++ added by dwf for DS-7229,2012.02.24
//从指定的消息中获得原始SDP内容，本函数是SDP层与消息层的交汇
typedef osip_body_t* (WINAPI *pfnSynSipSDPGetaOriginalInfoFromMsg)(IN SynFormatMessage* pMsg);
//++++end++++ added by dwf for DS-7229,2012.02.24

//获得会话的远端SDP数据，jid是did
typedef SynSDPMessage* (WINAPI *pfnSynSipSDPGetRemoteInfoFromID)(IN int nDid);	

//获得会话的本端SDP数据，jid是did
typedef SynSDPMessage* (WINAPI *pfnSynSipSDPGetLocalInfoFromID)(IN int nDid, IN int bUseAck);

//获得SDP数据
typedef SynSDPMessage* (WINAPI *pfnSynSipSDPGetInfoFromMessage)(IN SynFormatMessage* pMessage);

//呼叫请求的SDP协商，不同于SynSipMsgSetDefaultAudioSDP函数，本函数用于2XX响应消息的SDP协商
//最后一个参数是为LoopTest测试使用的，用于指定只使用一种指定的Audio格式
typedef int (WINAPI *pfnSynSipSDPBuildCallResp)(IN	int	nBoardId, IN LONG dwCallID,IN char* pLocalUdpAddr,
	IN LONG dwLocalRtpPort, INOUT SynFormatMessage*	pInviteMsg, IN int nSetAudioType, int nSrtpCryptoSize, SalSrtpCryptoAlgo *srtpcrypto_generate);

typedef int (WINAPI *pfnSynSipSDPBuildCallRespSBO2000)(IN	int	nBoardId, IN LONG dwCallID, IN char* sbofraddr, IN char* pLocalUdpAddr,
	IN LONG dwLocalRtpPort, INOUT SynFormatMessage*	pInviteMsg, IN int nSetAudioType, int nSrtpCryptoSize, SalSrtpCryptoAlgo *srtpcrypto_generate);

//呼叫请求的SDP协商，用于构建ACK响应的SDP，和re-INVITE的2xx响应SDP;
//第2个参数sdp，指的是远端的SDP消息体，以此为基础构建本端SDP内容。
typedef int (WINAPI *pfnSynSipSDPCompleteSdp)(IN	int	nBoardId,IN ULONG dwCallID, IN	SynSDPMessage* sdp,IN char* pLocalUDPAddr,
	IN ULONG dwLocalRtpPort, INOUT SynFormatMessage* pInviteMsg, int nSrtpCryptoSize, SalSrtpCryptoAlgo *srtpcrypto_generate);
typedef int (WINAPI *pfnSynSipSDPCompleteSdp_sbo2000update)(IN int nBoardId,IN unsigned long dwCallID, IN SynSDPMessage* sdp,IN	char* pLocalUDPAddr,
											  IN char* sbofraddr,IN unsigned long dwLocalRtpPort,INOUT SynFormatMessage* pInviteMsg);
typedef int (WINAPI *pfnSynSipSDPCompleteOther)(IN int nSiptrunkId, IN int nBoardId, IN char* strremotesdp, OUT SynSDPMessage** premotesdp, OUT SynSDPMessage** plocalsdp, OUT char* strlocalsdp, IN	char* pLocalUDPAddr, IN unsigned long dwLocalRtpPort);

//获得SDP整体数据内容
typedef SynSDPMedia* (WINAPI *pfnSynSipSDPGetMediaInfo)(IN SynSDPMessage* pSDP);

//Rport是否获取了外网地址和端口。
typedef int (WINAPI *pfnCbSynSipLearnedAddrByRport)(IN const char *pLocalSipUsedEthIp, IN unsigned long ulLocalSipUsedEthPort);

typedef void (WINAPI *pfnCbSynSipGetLearnedAddr)(IN const char *pLocalSipUsedEthIp, IN unsigned long ulLocalSipUsedEthPort, OUT char *addr, IN int size);

typedef int (WINAPI *pfnCbSynSipGetLearnedPort)(IN const char *pLocalSipUsedEthIp, IN unsigned long ulLocalSipUsedEthPort);

typedef int (WINAPI *pfnCbSynSipGetIpbyhost)(char * host, char *ip);

//获得SDP消息体的数据化内容，充分利用本函数可获得整个SDP消息体
typedef SynSDPConnection* (WINAPI *pfnSipSDPGetConnection)(IN SynSDPMessage* pSDP);

//获得SDP消息中媒体数据的发送和接收的方向
typedef ESipMediaControlType (WINAPI *pfnSynSipSDPAnalyseAttr)(IN SynSDPMessage* sdp, IN SynSDPMedia* med);

//释放SDP数据结构
typedef void (WINAPI *pfnSynSipSDPFreeResource)(IN SynSDPMessage* sdp);


typedef int (WINAPI *pfnSynSipMsgBuildOptionsOutCall)(const char *to, const char *from, const char *route, const char *pLocalSipUsedEthIp, unsigned long ulLocalSipUsedEthPort, char *pName, char *pData, int nSipTransportProtocol, SynFormatMessage** ppMsg);

typedef int	(WINAPI *pfnSynSipMsgSendOptionsOutCall)(SynFormatMessage* pMsg);


/****************************Common Platform Interface Export Functions*********************************/
//检查url是否符合SIP Uri规范
typedef int (WINAPI *pfnSynSipCommonCheckUrl)(IN char* url);

//从word中删除开头和结尾处的所有空格
typedef void (WINAPI *pfnSynSipCommonClrspace)(IN char* word); 

//比较2个串是否一致
typedef int (WINAPI *pfnSynSipCommonStrcasecmp)(IN const char* s1, IN const char* s2);

//比较2个串是否一致，指定字符个数
typedef int (WINAPI *pfnSynSipCommonStrncasecmp)(IN const char* s1, IN const char* s2, IN size_t len);

typedef SynSipMutex* (WINAPI *pfnSynSipCommonMutexInit)();
typedef void (WINAPI *pfnSynSipCommonMutexDestory)(IN SynSipMutex* _mut);

typedef int (WINAPI *pfnSynSipCommonMutexLock)(IN SynSipMutex* _mut);
typedef int (WINAPI *pfnSynSipCommonMutexUnLock)(IN SynSipMutex* _mut);

//将指定的from/to/contact 头域数据转换成字符串
typedef int (WINAPI *pfnSynSipCommonConverUrl)(IN const SynFormatFTHeader* header, OUT char** dest);

///将指定的SIP Uri数据转换成字符串
typedef int (WINAPI *pfnSynSipCommonConverSipURL)(IN const SynFormatSipURI*	header, OUT char** dest);

/*add by qiweiguang for aj-142 20090112*/
///将指定的SIP Uri数据不编码转换成字符串
typedef int (WINAPI *pfnSynSipCommonConverSipURLEx)(IN const SynFormatSipURI*	header, OUT char** dest);
/*add end 20090112*/

/* +++ start +++ add by jince problem:DS-13429 */
typedef int (WINAPI *pfnSynSipMessageToStrA)(IN SynFormatMessage *sip,IN LPSTR szType,OUT LPSTR dest,OUT int *message_lenth);

typedef int (WINAPI *pfnSynSipMessageClone)(IN const SynFormatMessage *sip,osip_message_t ** dest);

typedef void (WINAPI *pfnSynSipMessageFree)(IN SynFormatMessage *sip);
/* +++ end +++ 2012.9.26 */
typedef int (WINAPI *pfnSynSipSDPSetConnect)(IN SynSDPMessage *pSDP,IN char * c_addr);//Q5327-17

typedef BOOL (WINAPI *pfnIsIPv6)(IN LPCSTR pszIPV6Addr);

typedef int (WINAPI *pfnSynSipSDPSetConnect)(IN SynSDPMessage *pSDP,IN char * c_addr);//Q5327-17

typedef int (WINAPI *pfnSynSipSDPBuildHold)(IN int dwCallID,IN int bHold,IN SynSDPMessage* pSDP,INOUT SynFormatMessage*	pInviteMsg);
///获得指定列表位置的Subject头域的数据
typedef int (WINAPI *pfnSynSipMsgGetPosSubject)(IN const SynFormatMessage* sip, IN int pos, IN SynFormatStrHeader** dest);

//free一个resource操作，仅针对malloc的释放
typedef int (WINAPI *pfnSynSipCommonFreeResource)(IN void* resource);

//获得本端IP地址，函数会Guess本端的地址
typedef int (WINAPI *pfnSynSipCommonGetLocalIP)(IN int family, INOUT char* address, IN int size);

//将SIP响应代码转换成可读的字符串
typedef const char* (WINAPI *pfnSynSipCommonCodeToReason)(IN int code);

//检查pUri的"sip:/sips:"头、"user@"部分，如果没有头部增加，如果没有user@部分则增加"unknown@"
typedef int (WINAPI *pfnSynSipCommonUpdateUriScheme)(IN LPCSTR pUri, INOUT char* pszUpdateUri);

//检查pUri的"sip:/sips:"头、"host"部分
typedef int (WINAPI *pfnSynSipCommonUpdateHostScheme)(IN LPCSTR pUri, IN	char* pRegSrvAddr, INOUT char* pszUpdateUri);

//判断当前位置是否是List的结尾
typedef int (WINAPI *pfnSynSipCommonListIsEol)(IN	const SynSipList* li, IN int i);

//获得List中指定位置的元素
typedef void* (WINAPI *pfnSynSipCommonListGetElement)(IN const SynSipList* li, IN int i);

//删除List中指定位置的元素
typedef int (WINAPI *pfnSynSipPortListRemoveElement)(IN SynSipList* li, IN int i);

//插入一个元素到指定位置的List中
typedef int (WINAPI *pfnSynSipPortListAddElement)(IN SynSipList* li, IN void* el, IN int i);

//创建一个线程
typedef SynSipThread* (WINAPI *pfnSynSipPortThreadCreate)(IN int stacksize, IN void *(*func)(void*), IN void* arg);

//Join等待一个工作线程的结束
typedef int (WINAPI *pfnSynSipCommonThreadJoin)(IN SynSipThread* thread);



/*********************************SIP Event Capture Export Functions********************************/
//设置定时器的时间，在每次定时器溢出时读取一次事件
 typedef int (WINAPI *pfnSynSipEventGetEvent)(IN  int dwSec,IN  int dwMilliSec,OUT SynSipEventHandle* phEvent);

//销毁一个事件事例，每次事件处理完成都应调用本函数,
//第2个参数isException指示是否要对事件中的消息数据结构进行释放.
typedef void (WINAPI *pfnSynSipEventDestruct)(IN SynSipEventHandle	hEvent, IN BOOL isException);
#ifdef SIP_SINGLE_THREAD
typedef void(WINAPI *MySipProcessEvent)(SynSipEventHandle hEvent);
typedef void (WINAPI *pfnSynSipRegProcessEvent)(IN MySipProcessEvent fun);
typedef void(WINAPI *MySipProcessLock)(BOOL bLock);
typedef void (WINAPI *pfnSynSipRegProcessLock)(IN MySipProcessLock fun);
#endif
//向事件管道中抛出一个CallRelease事件，A3层在收到该事件后，应执行删除Call动作.
typedef void (WINAPI *pfnSynSipEventReportHangup)(IN void* pAppData);



/***********************************RTP Stack Export Functions*****************************************/
//初始化RTP Stack
typedef void (WINAPI *pfnrtpInitStack)();

//销毁RTP Stack
typedef void (WINAPI *pfnrtpDestoryStack)();

//是否起用RTP Stack自带的Scheduler调度线程
typedef void (WINAPI *pfnrtpInitScheduler)();

//显示当前RTP统计信息
typedef void (WINAPI *pfnrtpDisplayGlobalStats)();

//创建一个新的Rtp Session
typedef RtpSession*	(WINAPI *pfnrtpNewSession)(int mode);

//销毁一个Rtp Session
typedef void (WINAPI *pfnrtpDestorySession)(RtpSession*	pSession);

//通过时间戳模式，发送一个Rtp数据包
typedef int (WINAPI *pfnrtpSendWithTsForSession)(RtpSession* pSession, const char*	pSendBuffer,
												 int dwSendBuffLen, unsigned int dwSendUserTimestamp);

typedef int (WINAPI *pfnrtpSendWithPtForSession)(RtpSession* pSession,const char* pSendBuffer,int dwSendBuffLen, 
												 unsigned int dwSendUserTimestamp, int nPt);

//通过时间戳模式，接收一个Rtp数据包
typedef int (WINAPI *pfnrtpRecvWithTsForSession)(RtpSession* pSession, char* pRecvBuffer, int dwRecvBuffLen,
												 unsigned int dwRecvUserTimestamp, int* pUseSameTs);

typedef int (WINAPI *pfnrtpDataCheckTimeOut)(RtpSession* pSession, int nAppCh, DWORD dwMaxInterval);

//通过时间戳模式，发送一个Dtmf RFC2833的Rtp数据包
typedef int	(WINAPI *pfnrtpSendDtmfForSession)(RtpSession* session, char dtmf, unsigned int	userts,
											   unsigned int stepts, int tvPayload);

//是否起用动态的Jitter Buffer调整
typedef void (WINAPI *pfnrtpEnableAdaptiveJitterForSession)(RtpSession* session, bool_t val);

//指定RTP Profile的数据，第2个参数如果为NULL,则默认设置gSynwaydVoipProfile为Profile
typedef void (WINAPI *pfnrtpSetProfileForSession)(RtpSession* session, RtpProfile* profile);

//设置Session的工作模式
typedef void (WINAPI *pfnrtpSetBlockModeForSession)(RtpSession* session, int yesno);

//设置Scheduler的工作模式
typedef void (WINAPI *pfnrtpSetSchedulerModeForSession)(RtpSession* session, int yesno);

//设置Session使用的Audio Payload NUmber
typedef int (WINAPI *pfnrtpSetPayloadForSession)(RtpSession* session, int pt);

//设置Session的发送目的地
typedef int (WINAPI *pfnrtpSetRemoteAddrForSession)(RtpSession* session, const char* addr, int port);

//设置Session使用的本端地址
typedef int (WINAPI *pfnrtpSetLocalAddrForSession)(RtpSession*	session, const char* addr, int port);

typedef void (WINAPI *pfnrtpSetJitterCompensationForSession)(RtpSession* session, int milisec);

//设置Profile中index的Pt类型
typedef void (WINAPI *pfnrtpSetProfileWithPayload)(RtpProfile*	prof, int index, PayloadType* pt);

//设置Profile中DTMF电话事件的index值
typedef void (WINAPI *pfnrtpSetTelEventPlNumber)(RtpProfile* prof, int index);

//设置Session的信号
typedef int (WINAPI *pfnrtpSetSignalHandlerForSession)(RtpSession*	session, const char* signal, 
													   RtpCallback	cb, unsigned long user_data);

//取消Session的信号
typedef int (WINAPI *pfnrtpDisconnSignalHandlerForSession)(RtpSession* session, const char*	signal, RtpCallback	cb);

//提前关闭RTP Stack使用的socket，这个函数将RTP销毁分为2个部分进行，保证RTP端口的快速起用
typedef int (WINAPI *pfnrtpPrepareCloseSocket)(RtpSession*	pSession);

//++start++ add by zyq for SC-635 voice bad performance 2008.3.7
/**********************************************************************************************
*	Reset一个Session的接收变量，在接收的时间戳发生跳变时调用
*
*********************************************************************************************/
typedef void (WINAPI *pfnrtpSessionRcvReset)(RtpSession*	session);	
//++ end ++ add by zyq for SC-635 voice bad performance 2008.3.7

//Reset一个Session，将复位定时器、TS等
typedef void (WINAPI *pfnrtpSessionReset)(RtpSession*	session);

typedef int (WINAPI *pfnSipLog)(unsigned level, char* chfr, ...);


/***********************************M537 DLL Export Functions*****************************************/
typedef struct _tagStunReturnAddr (WINAPI *pfnSTUNGetPublicIP)(int boardID, UINT32 LocalPort,int stunServerPort, char * stunServerAddr,int flag);
typedef BOOL (WINAPI* pfnLoadM537DLL)		 (void);
/*add by qiweiguang 卸载dll 20090120*/
typedef BOOL (WINAPI* pfnFreeM537DLL)		 (void);
/*add end*/
typedef void (WINAPI* pfnUinitM537)			 (void);
typedef int	 (WINAPI* pfnInitLinuxBoard)	 (int boardID, char *fileName);
typedef int	 (WINAPI* pfnSIPGetRTPPort)		 (int boardID);
typedef int	 (WINAPI* pfnRTPNewSession)		 (int boardID, int appCh, int mode, char *localIP, int localPort,
											    char *remoteIP, int remotePort, int recvPayload, int sendPayload,int rtpAutoDir);
typedef void (WINAPI* pfnRTPDestroySession)  (int boardID, int appCh);
typedef int (WINAPI *pfnCheckRtpDataTimeOut)(int boardID, int appCh, DWORD dwMaxInterval);
typedef int	 (WINAPI* pfnRTPSendDtmf)		 (int boardID, int appCh, char *szDTMF);
typedef int	 (WINAPI* pfnSetBoardIP)		 (int boardID, char *szIP, char *szNetmask, char *szGateway, char *szDNS,int nStartPort);
typedef int	 (WINAPI* pfnRTPSignalConnect)	 (char *signalName, RTPCallback cb);
typedef int (WINAPI *pfnRTPSetDtmfPayload) (int boardID,int ProtocolType, int boardCh,int DtmfPayload);
typedef int	(WINAPI *pfnRTPSetPacketSize) (int boardID,int appCh,RTPCodecSize sRtpCodecSize);
/* +++ start +++ add by jince problem:OS-1773 */
typedef int	(WINAPI *pfnRTPSetSessionDscp) (int boardID,int DSCP);
/* +++ end +++*/
/********************************Subscribe and Notify  Functions***********************************/
typedef int (WINAPI* pfnSynSipSubscribeBuildInitialRequest)	(int nBid, osip_message_t ** sub, const char *to,
															const char *from, const char *route, 
															const char *event, int expires, 
															IN const char *pLocalSipUsedEthIp, IN unsigned long ulLocalSipUsedEthPort);

typedef int (WINAPI* pfnSynSipSubscribeSendInitialRequest)(osip_message_t* subscribe);

typedef int (WINAPI *pfnIpGetBoardMacAddr)(int boardID, PUCHAR pucBoardMacAddr);//added by dwf for DS-5187 ,2011.12.12
typedef int (WINAPI* pfnMSHNBDbgCmd)(int nBoardId,SHNBDbgCmd* pShnBCmd);
/* +++ start +++ add by jince problem:DS-9823*/
typedef int (WINAPI *pfnSynSipRcvRegisterSetCallBack)(RCVREGISTER  RcvRegisterCallBackA, int nSupportSipAgent);
typedef int (WINAPI *pfnSynSipRegisterToRemoteSetCallBack)(REGISTERTOREMOTE RcvRegisterCallBackA);
/* +++ end +++ */
typedef int (WINAPI *pfnSynSipMsgSetDefaultImageSDP)(IN int	nBoardId,IN SynFormatMessage* pMsg,
													 IN const char*	addr, IN const LONG port); 
typedef int (WINAPI *pfnSynSipMsgBuildReInviteInCall)(IN unsigned long dwDialogID, OUT   SynFormatMessage** ppMsg); 

typedef int (WINAPI *pfnSynSipGetSipEvent)(OUT osip_event_t** ppSipEvent);
typedef void (WINAPI *pfnSynSipFreeSipEvent)(IN osip_event_t* pSipEvent,int nNeedProcess);
typedef int (WINAPI *pfnSynSipSendRawMsg)(osip_message_t* sip, char*	host, int port, const char* pLocalSipUsedEthIp, unsigned long ulLocalSipUsedEthPort);
typedef int (WINAPI *pfnSipStackMessAddAuthenticationInformEx)(osip_message_t* req, osip_message_t* last_response, char* szRegUserName);
typedef BOOL (WINAPI *pfnSynSipIsIPv6)(LPCSTR szIPV6Addr);

//定义SynSIP的所有导出函数指针
typedef struct tagVoipSipDll
{
	char										szDllFile[MAX_PATH];
	HINSTANCE									hDllInstance;

	//SIP Stack Manager
	pfnSynSipStackInit							CbSynSipStackInit;
	/* +++ start +++ add by jince problem:OS-1902 */
	pfnSynSipCheckNetChanged                    CbSipCheckNetChanged;
	/* ++ end ++ */
	pfnSynSipStackReadCfg						CbSynSipStackReadCfg;
	pfnSynSipSetImsNetwork						CbSynSipSetImsNetwork;
	pfnSynSipSetDscpCtrl						CbSynSipSetDscpCtrl;
	pfnSynSipStackDestruct						CbSynSipStackDestruct;
	pfnSynSipStackIsSupportPayload				CbSynSipStackIsSupportPayload;
	pfnSynSipSetTrunkAudioCodec				CbSynSipSetTrunkAudioCodec;
	pfnCbSynSipStackGetVos11KeyCallback				CbSynSipStackGetVos11KeyCallback;
    pfnSynSipGetIpbyDomainName         	    CbSynSipGetIPbyDomainName;
	//+++START+++added by gb for DS-41134 增加平均通话时长，invite速率
	pfnSynSipGetTrunkInviteNum					CbSynSipGetTrunkInviteNum;
	//+++END+++added by gb for DS-41134 增加平均通话时长，invite速率
	pfnSynSipStackUpdatePayload				CbSynSipStackUpdatePayload;
	pfnSynSipStackSetPara						CbSynSipStackSetPara;
	pfnSynSipCallLegTerminated					CbSynSipCallLegTerminated;
	pfnSynSipStackRegisterMake					CbSynSipStackRegisterMake;
	pfnSynSipStackSendAbrogateRegMake           CbSynSipStackSendAbrogateRegMake;
	pfnSynSipStackGetIDSInfo              CbSynSipStackGetIDSInfo;
	pfnSynSipStackGetErrCount              CbSynSipStackGetErrCount;
	pfnSynSipStackCleanErrCount              CbSynSipStackCleanErrCount;
	pfnSynSipStackAuthorizationMake				CbSynSipStackAuthorizationMake;
	/* +++ start +++ add by jince problem:Q5315-32 问题35 */
	pfnSynSipStackReleaseRegObjByRID            CbSynSipStackReleaseRegObjByRID;
	/* +++ end +++*/
	pfnSynSipStackRegisterUpdate				CbSynSipStackRegisterUpdate;
	pfnSynSipStackProcessRetryAction			CbSynSipStackProcessRetryAction;
	pfnSynSipStackProcessRetryActionEx			CbSynSipStackProcessRetryActionEx;
	pfnSynSipStackRegSendRegister               CbSynSipStackRegSendRegister;//DS-46956
	//SIP Message Layer
	pfnSynSipMsgBuildInitialInvite				CbSynSipMsgBuildInitialInvite;
	pfnSynSipMsgSetSupported					CbSynSipMsgSetSupported;
	pfnSynSipMsgSetAudioSDP						CbSynSipMsgSetAudioSDP;
	pfnSynSipMsgSetDefaultAudioSDP				CbSynSipMsgSetDefaultAudioSDP;
	pfnSynSipMsgSetDefaultAudioSDPforSBO2000	CbSynSipMsgSetDefaultAudioSDPforSBO2000;
	pfnSynSipMsgSetServiceRoute					CbSynSipMsgSetServiceRoute;
	pfnSynSipMsgFree							CbSynSipMsgFree;
	pfnSynSipMsgLock							CbSynSipMsgLock;
	pfnSynSipMsgUnLock							CbSynSipMsgUnLock;
	pfnSynSipMsgGetHeaderByName					CbSynSipMsgGetHeaderByName;
	pfnSynSipMsgSendInitialInvite				CbSynSipMsgSendInitialInvite;
	pfnSynSipMsgSetCallParams					CbSynSipMsgSetCallParams;
	pfnSynSipMsgSetCallAppHandle				CbSynSipMsgSetCallAppHandle;
	pfnSynSipMsgGetCallAppHandle				CbSynSipMsgGetCallAppHandle;
	pfnSynSipMsgSendResp4Call					CbSynSipMsgSendResp4Call;
	pfnSynSipMsgBuildResp4Call					CbSynSipMsgBuildResp4Call;
	pfnSynSipSetSessionExpires                  CbSynSipSetSessionExpires;
	pfnSynSipMsgTerminatedCall					CbSynSipMsgTerminatedCall;
	pfnSynSipMsgBuildPrackInCall				CbSynSipMsgBuildPrackInCall;
	pfnSynSipMsgSendPrackInCall					CbSynSipMsgSendPrackInCall;
	pfnSynSipMsgBuildAckInCall					CbSynSipMsgBuildAckInCall;
	pfnSynSipMsgSendAckInCall					CbSynSipMsgSendAckInCall;
	pfnSynSipMsgBuildNotifyInCall				CbSynSipMsgBuildNotifyInCall;
	pfnSynSipMsgBuildInfoInCall					CbSynSipMsgBuildInfoInCall;
	pfnSynSipMsgBuildReferInCall				CbSynSipMsgBuildReferInCall;
	pfnSynSipMsgSetContentType					CbSynSipMsgSetContentType;
	pfnSynSipMsgSetContact						CbSynSipMsgSetContact;
	pfnSynSipMsgDeleteContact				    CbSynSipMsgDeleteContact;
	pfnSynSipMsgSetMsgBody						CbSynSipMsgSetMsgBody;
	pfnSynSipMsgSendRequestInCall				CbSynSipMsgSendRequestInCall;
	/*add by qiweiguang for sc-2411*/
	pfnSynSipMsgBuildOptionsInCall              CbSynSipMsgBuildOptionsInCall;
	/*add end*/
	pfnSynSipMsgSendOptionsAnswerInCall			CbSynSipMsgSendOptionsAnswerInCall;
	pfnSynSipMsgSetHeader						CbSynSipMsgSetHeader;
	/*add by qiweiguang for sc-2325*/
	pfnSynSipMsgGetBodyByName					CbSynSipMsgGetBodyByName;
/*add end*/

	//SDP Common Interface
	pfnSynSipSDPBuildCallResp					CbSynSipSDPBuildCallResp;
	pfnSynSipSDPBuildCallRespSBO2000			CbSynSipSDPBuildCallRespSBO2000;
	pfnSynSipSDPAnalyseAttr						CbSynSipSDPAnalyseAttr;
	pfnSynSipSDPCompleteSdp						CbSynSipSDPCompleteSdp;
	pfnSynSipSDPCompleteSdp_sbo2000update       CbSynSipSDPCompleteSdp_sbo2000update;
	pfnSynSipSDPCompleteOther					CbSynSipSDPCompleteOther;
	
	pfnSipSDPGetConnection						CbSipSDPGetConnection;
	pfnSynSipSDPFreeResource					CbSynSipSDPFreeResource;
	pfnSynSipSDPGetMediaInfo					CbSynSipSDPGetMediaInfo;
	pfnSynSipSDPGetInfoFromMsg					CbSynSipSDPGetInfoFromMsg;
	//+++start+++ added by dwf for DS-7229,2012.02.24
	pfnSynSipSDPGetaOriginalInfoFromMsg			CbSynSipSDPGetOriginalInfoFromMsg;
	//+++ end +++ added by dwf for DS-7229,2012.02.24
	pfnSynSipSDPGetRemoteInfoFromID				CbSynSipSDPGetRemoteInfoFromID;
	pfnSynSipSDPGetLocalInfoFromID				CbSynSipSDPGetLocalInfoFromID;
	pfnSynSipSDPGetRemoteInfoFromID				CbSynSipSDPGetRemoteInfoFromTransID;
	pfnSynSipSDPGetLocalInfoFromID				CbSynSipSDPGetLocalInfoFromTransID;
	pfnSynSipSDPGetInfoFromMessage				CbSynSipSDPGetInfoFromMessage;

	//Common Platform Interface
	pfnSynSipCommonCheckUrl						CbSynSipCommonCheckUrl;
	pfnSynSipCommonClrspace						CbSynSipCommonClrspace;
	pfnSynSipCommonStrcasecmp					CbSynSipCommonStrcasecmp;
	pfnSynSipCommonStrncasecmp					CbSynSipCommonStrncasecmp;
	pfnSynSipCommonMutexInit					CbSynSipCommonMutexInit;
	pfnSynSipCommonMutexDestory					CbSynSipCommonMutexDestory;
	pfnSynSipCommonMutexLock					CbSynSipCommonMutexLock;
	pfnSynSipCommonMutexUnLock					CbSynSipCommonMutexUnLock;
	pfnSynSipCommonConverUrl					CbSynSipCommonConverUrl;
	pfnSynSipCommonConverSipURL					CbSynSipCommonConverSipURL;
	/*add by qiweiguang for aj-142 20090112*/
	pfnSynSipCommonConverSipURLEx              CbSynSipCommonConverSipURLEx;
	/*add end 20090112*/
	/* +++ start +++ add by jince problem:DS-13429 */
	pfnSynSipMessageToStrA                      CbSynSipMessageToStrA;
	pfnSynSipMessageClone                       CbSynSipMessageClone;
    pfnSynSipMessageFree                        CbSynSipMessageFree;
	pfnSynSipSDPSetConnect                      CbSynSipSDPSetConnect;
	pfnSynSipSDPBuildHold						CbSynSipSDPBuildHold;
	/* +++ end +++ 2012.9.26 */
	pfnSynSipMsgGetPosSubject					CbSynSipMsgGetPosSubject;
	pfnSynSipCommonFreeResource					CbSynSipCommonFreeResource;
	pfnSynSipCommonGetLocalIP					CbSynSipCommonGetLocalIP;
	pfnSynSipCommonCodeToReason					CbSynSipCommonCodeToReason;
	pfnSynSipCommonUpdateUriScheme				CbSynSipCommonUpdateUriScheme;
	pfnSynSipCommonUpdateHostScheme				CbSynSipCommonUpdateHostScheme;
	pfnSynSipCommonListIsEol					CbSynSipCommonListIsEol;
	pfnSynSipCommonListGetElement				CbSynSipCommonListGetElement;
	pfnSynSipPortListRemoveElement				CbSynSipPortListRemoveElement;
	pfnSynSipPortListAddElement					CbSynSipPortListAddElement;
	pfnSynSipPortThreadCreate					CbSynSipPortThreadCreate;
	pfnSynSipCommonThreadJoin					CbSynSipCommonThreadJoin;

	//SIP Event Capture
	pfnSynSipEventGetEvent						CbSynSipEventGetEvent;
	pfnSynSipEventDestruct						CbSynSipEventDestruct;
#ifdef SIP_SINGLE_THREAD
	pfnSynSipRegProcessEvent					CbSynSipRegProcessEvent;
	pfnSynSipRegProcessLock						CbSynSipRegProcessLock;
#endif
	pfnSynSipEventReportHangup					CbSynSipEventReportHangup;

	//RTP Manager
	pfnrtpInitStack								CbrtpInitStack;
	pfnrtpDestoryStack							CbrtpDestoryStack;
	pfnrtpInitScheduler							CbrtpInitScheduler;
	pfnrtpDisplayGlobalStats					CbrtpDisplayGlobalStats;
	pfnrtpNewSession							CbrtpNewSession;
	pfnrtpDestorySession						CbrtpDestorySession;
	pfnrtpSendWithTsForSession					CbrtpSendWithTsForSession;
	pfnrtpSendWithPtForSession					CbrtpSendWithPtForSession;	
	pfnrtpRecvWithTsForSession					CbrtpRecvWithTsForSession;
	pfnrtpDataCheckTimeOut						CbrtpDataCheckTimeOut;
	pfnrtpSendDtmfForSession					CbrtpSendDtmfForSession;
	pfnrtpEnableAdaptiveJitterForSession		CbrtpEnableAdaptiveJitterForSession;
	pfnrtpSetProfileForSession					CbrtpSetProfileForSession;
	pfnrtpSetBlockModeForSession				CbrtpSetBlockModeForSession;
	pfnrtpSetSchedulerModeForSession			CbrtpSetSchedulerModeForSession;
	pfnrtpSetPayloadForSession					CbrtpSetPayloadForSession;
	pfnrtpSetRemoteAddrForSession				CbrtpSetRemoteAddrForSession;
	pfnrtpSetLocalAddrForSession				CbrtpSetLocalAddrForSession;
	pfnrtpSetJitterCompensationForSession		CbrtpSetJitterCompensationForSession;
	pfnrtpSetProfileWithPayload					CbrtpSetProfileWithPayload;
	pfnrtpSetTelEventPlNumber					CbrtpSetTelEventPlNumber;
	pfnrtpSetSignalHandlerForSession			CbrtpSetSignalHandlerForSession;
	pfnrtpDisconnSignalHandlerForSession		CbrtpDisconnSignalHandlerForSession;
	pfnrtpPrepareCloseSocket					CbrtpPrepareCloseSocket;
	pfnrtpSessionReset							CbrtpSessionReset;
	//++start++ add by zyq for SC-635 voice bad performance 2008.3.7
	pfnrtpSessionRcvReset						CbrtpSessionRcvReset;
	//++ end ++ add by zyq for SC-635 voice bad performance 2008.3.7

	pfnLoadM537DLL								CbLoadM537DLL;
	/*add by qiweiguang 增加卸载dll函数 20090120*/
	pfnFreeM537DLL								CbFreeM537DLL;
	/*add end*/
	pfnUinitM537								CbUinitM537;
	pfnInitLinuxBoard							CbInitLinuxBoard;
	pfnSIPGetRTPPort							CbSIPGetRTPPort;
	pfnRTPNewSession							CbM537RTPNewSession;
	pfnCheckRtpDataTimeOut						CbCheckRtpDataTimeOut;
	pfnRTPDestroySession						CbRTPDestroySession;
	pfnRTPSendDtmf								CbM537RTPSendDtmf;
	pfnSetBoardIP								CbM537SetBoardIP;
	pfnRTPSignalConnect							CbRTPSignalConnect;
	pfnRTPSetDtmfPayload                            CbRTPSetDtmfPayload;
	pfnRTPSetPacketSize							CbM537RTPSetPacketSize;
	/* +++ start +++ add by jince problem:OS-1773 */
	pfnRTPSetSessionDscp                        CbM537RTPSetSessionDscp;
	/* +++ end +++ */
	pfnSTUNGetPublicIP							CbSTUNGetPublicIP;
	pfnSynSipSubscribeBuildInitialRequest		CbSynSipSubscribeBuildInitialRequest;
	pfnSynSipSubscribeSendInitialRequest		CbSynSipSubscribeSendInitialRequest;

	pfnSipLog									CbSipLog;
	pfnstunNatType								CbstunNatType;
	pfnstunParseServerName						CbstunParseServerName;
	pfnSynSipMsgBuildOptionsOutCall				CbSynSipMsgBuildOptionsOutCall;
	pfnSynSipMsgSendOptionsOutCall				CbSynSipMsgSendOptionsOutCall;
	pfnMSHNBDbgCmd								CbMSHNBDbgCmd;
	pfnIpGetBoardMacAddr						CbIpGetBoardMacAddr;//added by dwf for DS-5187 ,2011.12.12
	/* +++ start +++ add by jince problem:DS-9823*/
	pfnSynSipRcvRegisterSetCallBack             CbSynSipRcvRegisterSetCallBack;
	pfnSynSipRegisterToRemoteSetCallBack		CbSynSipRegisterToRemoteSetCallBack;
	pfnSynSipMsgSetDefaultImageSDP				CbSynSipMsgSetDefaultImageSDP;
	pfnSynSipMsgBuildReInviteInCall				CbSynSipMsgBuildReInviteInCall;
	pfnSynSipSDPGetMediaInfo				CbSynSipSDPGetImageMediaInfo;
	pfnSynSipGetSipEvent				CbSynSipGetSipEvent;
	pfnSynSipFreeSipEvent				CbSynSipFreeSipEvent;
	pfnSynSipSendRawMsg				CbSynSipSendRawMsg;
	pfnSipStackMessAddAuthenticationInformEx				CbSipStackMessAddAuthenticationInformEx;
	/* +++ end +++ */

	/*+++start added by ym for DS-43236 2016/01/05*/
	pfnCbSynSipLearnedAddrByRport		CbSynSipLearnedAddrByRport;
	pfnCbSynSipGetLearnedAddr			CbSynSipGetLearnedAddr;
	pfnCbSynSipGetLearnedPort			CbSynSipGetLearnedPort;
	/*+++end added by ym for DS-43236 2016/01/05*/
	pfnCbSynSipGetIpbyhost              CbSynSipGetIpbyhost;
	pfnSynSipIsIPv6								CbSynSipIsIPv6;
} VOIP_SIP_DLL, *PVOIP_SIP_DLL;


//定义一个全局的对象保存当前SynSIP输出的函数指针
extern VOIP_SIP_DLL	gVoipSipDllExport; 

//装载和卸载SynSIP库
BOOL	LoadDllForSipStack(LPSTR errmsg);
void	FreeDllForSipStack();
/*add by qiweiguang 只是卸载dll 20090120*/
void OnlyFreeDllForSipStack();
/*add end*/

//初始化SIP Stack 实例
int CbSynSipStackInit(IN CFG_SIP* pCfgSip);

/* +++ start +++ add by jince problem:OS-1902 */
int CbSipCheckNetChanged(IN int nBoardID,IN int *NetConnectFlag);
/* +++ end +++ */

int CbSynSipStackReadCfg(IN int	nBoardId, IN CFG_SIP* pCfgSip);

//设置Ims网络环境
int CbSynSipSetImsNetwork(IN BOOL bImsNetWork, IN int siptrunkIndex);

int  CbSynSipSetDscpCtrl(IN PDscpControl pDscpCtrl);

//销毁SIP Stack 实例
void CbSynSipStackDestruct(void);

//查询当前是否支持pNum指定的Audio格式
int CbSynSipStackIsSupportPayload(IN int nBoardId, IN char* pNum, IN char* szRemoteHost);

int CbSynSipSetTrunkAudioCodec(IN int nIndex, IN unsigned int nCodecCount, IN int *nAudioCodec, IN int *nCodecTime, IN char* szIP, char *szOutBoundIP, char *szRegister, char *szRealm, int bSipEnableEncrypt, unsigned char *ucEncryptkey);

int CbSynSipStackGetVos11KeyCallback(void * pf);


int CbSynSipGetIPbyDomainName(IN char * szDomainName, OUT char* szIP);

//+++START+++added by gb for DS-41134 增加平均通话时长，invite速率
int CbSynSipGetTrunkInviteNum(IN char* szRemoteHost);
//+++END+++added by gb for DS-41134 增加平均通话时长，invite速率

void CbSynSipStackUpdatePayload(IN int *pCodecLst, IN int *pCodecTime, IN int nNum);

void CbSynSipStackSetPara(IN char *pName, IN unsigned long nValue);

//获取sip IDS统计信息
void* CbSynSipStackGetIDSInfo();

int CbSynSipStackGetErrCount(int nType);
int CbSynSipStackCleanErrCount(int nType);
//直接销毁Call对象，不发送任何SIP消息,
//函数的第2个参数用于指示是否要报告一个Call Release消息给应用层.
int	CbSynSipCallLegTerminated(IN ULONG dwCallID, IN BOOL bSendRelease);

//编译并发送一个新的Register消息
int CbSynSipStackRegisterMake(IN int nBId,IN LPCSTR pUserName, IN LPCSTR pAuthUserName, IN LPCSTR pPassword, IN LPCSTR pRealm, IN char* pFromUrl, IN LPCSTR pRegServerUrl, 
	IN char* pContactAddr, IN LPCSTR pRouterServerUrl, IN int nExpires,  IN int nExpiresoffset, OUT int* pRegId, IN int nSipTransportProtocol, IN LPCSTR pLocalSipUsedEthIp, IN unsigned long ulLocalSipUsedEthPort);
int CbSynSipStackSendAbrogateRegMake(IN int nBId, IN LPCSTR pUserName, IN LPCSTR pCallID, IN LPCSTR pFromTag, IN LPCSTR pAuthUserName, IN LPCSTR pPassword, IN LPCSTR pRealm, IN char*	pFromUrl, IN LPCSTR pRegServerUrl, 
	IN char* pContactAddr, IN LPCSTR pRouterServerUrl, IN  int	nExpires, IN  int nExpiresoffset, OUT int* pRegId, IN int nSipTransportProtocol, IN LPCSTR pLocalSipUsedEthIp, IN unsigned long ulLocalSipUsedEthPort);
//编译一个新的Authorization消息
int CbSynSipStackAuthorizationMake(IN int nBId,IN LPCSTR pUserName, IN LPCSTR pAuthUserName, IN LPCSTR pPassword, IN LPCSTR pRealm, IN char* pFromUrl, IN int nExpires);
/* +++ start +++ add by jince problem: Q5315-32 问题35 */
int CbSynSipStackReleaseRegObjByRID(IN int RID);
/* +++ end +++ */

//编译并发送一个更新的Register消息
int CbSynSipStackRegisterUpdate(IN int nProtocolType, IN int nExpires, IN int nExpiresoffset, IN int nRegId);

/* +++ start +++ add by jince problem:DS-46956  */
int CbSynSipStackRegSendRegister(IN int nRegId);
/* +++ end +++ 2016.6.24 */

//处理Call请求的401/407响应事件，自动发送一个带认证信息的INVITE消息到远端(重复3次)
int CbSynSipStackProcessRetryAction(IN SynSipEventHandle phEvent);
int CbSynSipStackProcessRetryActionEx(IN SynSipEventHandle phEvent,IN char* szRegUsername);
//编译一个新的INVITE消息
int	CbSynSipMsgBuildInitialInvite(IN int nCh,IN int nBid,IN const char* pToUrl,IN const char* pFromUrl,IN const char* pRouteAddr, 
	IN const char* pNatAddress, IN const ULONG dwNatPort, IN const char* pLocalSipUsedEthIp, IN unsigned long ulLocalSipUsedEthPort, IN const int nSipTransportProtocol, IN const int nSipSessionExpiresEnable, OUT SynFormatMessage** ppInviteMsg);

//在SIP消息的头域增加Support字段，pValue是该字段的值，SynSIP中该值为固定的"100rel"
int	CbSynSipMsgSetSupported(IN SynFormatMessage* pMsg, IN const char* pValue);

int	CbSynSipMsgSetAudioSDP(IN SynFormatMessage* pMsg, IN SynSDPMessage* sdp); 

//设置SDP消息中缺省的Audio信息，本函数会以配置指定的格式来完成SDP包，
//最后的2个参数都是填写在SDP包中的本端IP地址信息.
int	CbSynSipMsgSetDefaultAudioSDP(IN int nBoardId, IN SynFormatMessage* pMsg,
	IN const char* addr, IN const ULONG port, BOOL bUseSrtpInOffer, int nSrtpCryptoSize, SalSrtpCryptoAlgo *srtpcrypto_generate, 
	IN const char *pLocalSipUsedEthIp, IN unsigned long ulLocalSipUsedEthPort);

int	CbSynSipMsgSetDefaultAudioSDPforSBO2000(IN int nBoardId, IN SynFormatMessage* pMsg,
								  IN const char* addr, IN const char* sbofraddr, IN const ULONG port); 

//设置消息的route字段，第2个参数是字段的值
int	CbSynSipMsgSetServiceRoute(IN SynFormatMessage*	pMsg, IN const char* pRouteList);

//释放编译出的消息de数据
void CbSynSipMsgFree(SynFormatMessage*	pMsg);

//消息级锁，所有在发送和编译消息时都最好调用加锁解琐操作
int	CbSynSipMsgLock();
int	CbSynSipMsgUnLock();

//获得指定消息的头域数据化的值，充分利用本函数可以获得消息的所有头域
int	CbSynSipMsgGetHeaderByName(IN SynFormatMessage*	pMsg, IN const char* pName, IN ULONG pos, IN SynFormatStrHeader** dest);

//发送INVITE消息，第2个参数是获得的cid的值
int	CbSynSipMsgSendInitialInvite(IN SynFormatMessage* pMsg, OUT int* pdwCallID);

int	CbSynSipMsgSetCallParams(IN ULONG dwCallID, IN int nIPId, IN int nPortId);
//设置和获得Application Data的指针
int	CbSynSipMsgSetCallAppHandle(IN ULONG dwCallID, IN void* pAppData);
int	CbSynSipMsgGetCallAppHandle(IN ULONG dwCallID, IN void**	pAppData);

//发送INVITE请求的响应，第3个参数指示了响应消息的具体内容，如果没有SDP内容，可以填写为NULL
int	CbSynSipMsgSendResp4Call(IN ULONG dwTransactionID, IN ULONG	status, IN SynFormatMessage* pMsg);

//编译一个INVITE请求的响应，一般的只针对有SDP内容的2XX响应
int	CbSynSipMsgBuildResp4Call(IN ULONG	dwTransactionID, IN ULONG status,IN char* pNatAddr,
							  IN const ULONG dwNatPort,  OUT SynFormatMessage**	ppInviteMsg);

//设置jc是否开启会话定时器
int	CbSynSipSetSessionExpires(IN ULONG dwCallID, IN int SipSessionExpires);

//在消息层上终止一个Call，该操作将判断当前Call的状态并决定发送何种终止Call的消息
int	CbSynSipMsgTerminatedCall(IN ULONG dwCallID, IN ULONG	dwDialogID);

//编译和发送一个在CallLeg内的PRACK消息
int	CbSynSipMsgBuildPrackInCall(IN int	dwTransID, 	IN SynFormatMessage**	ppPrackMsg);
int	CbSynSipMsgSendPrackInCall(IN int	dwTransID, IN SynFormatMessage*	pPrackMsg);

//编译和发送INVITE的最终响应ACK
int	CbSynSipMsgBuildAckInCall(IN int dwDialogID,IN SynFormatMessage**	ppAckMsg);
int	CbSynSipMsgSendAckInCall(IN int dwDialogID, IN SynFormatMessage*	pAckMsg);

//编译一个CallLeg内部的NOTIFY消息
int	CbSynSipMsgBuildNotifyInCall(IN	ULONG dwDialogID, IN int nSubscriptionStatus, OUT SynFormatMessage** ppMsg);

//编译一个CallLeg内部的INFO消息，一般用于带外DTMF消息
int	CbSynSipMsgBuildInfoInCall(IN	ULONG dwDialogID,OUT SynFormatMessage**	ppMsg);

//编译一个Call内的Refer消息
int CbSynSipMsgBuildReferInCall(IN ULONG dwDialogID,IN	const char* pReferTo,OUT SynFormatMessage**	ppMsg);

//指定消息的Content-Type的值
int	CbSynSipMsgSetContentType(IN SynFormatMessage* pMsg, IN const char* pValue);

//指定消息的Contact的值
int	CbSynSipMsgSetContact(IN SynFormatMessage* pMsg, IN char* pValue);

//清除消息的Contact的值
int CbSynSipMsgDeleteContact(IN SynFormatMessage* msg);

//指定消息的BODY的值，用于DTMF的带外发送，经过扩展可用于许多扩展应用
int	CbSynSipMsgSetMsgBody(IN SynFormatMessage* pMsg, IN const char* pBuf, IN int length);

//使用本函数，用来发送所有位于CallLeg内的消息，第一个参数dwJID指示did
int	CbSynSipMsgSendRequestInCall(IN ULONG dwJID, IN SynFormatMessage* pMsg);

/*add by qiweiguang for sc-2411*/
int CbSynSipMsgBuildOptionsInCall(IN ULONG dwDialogID, OUT	SynFormatMessage** ppMsg);
/*add end*/

//发送一个OPTIONS的应答消息
int	CbSynSipMsgSendOptionsAnswerInCall(IN int dwTransID,IN ULONG status, IN SynFormatMessage* pMsg);

//对消息的指定头部的进行设置
int	CbSynSipMsgSetHeader(IN SynFormatMessage* pMsg, IN const char* hName, IN const char* hValue);

//呼叫请求的SDP协商，不同于SynSipMsgSetDefaultAudioSDP函数，本函数用于2XX响应消息的SDP协商
//最后一个参数是为LoopTest测试使用的，用于指定只使用一种指定的Audio格式.
int	CbSynSipSDPBuildCallResp(IN	int	nBoardId,IN	int dwCallID, IN char* pLocalUdpAddr, IN int dwLocalRtpPort,
	INOUT SynFormatMessage* pInviteMsg, IN int nSetAudioType, int nSrtpCryptoSize, SalSrtpCryptoAlgo *srtpcrypto_generate);


int	CbSynSipSDPBuildCallRespSBO2000(IN	int	nBoardId,IN	int dwCallID, IN char* sbofraddr, IN char* pLocalUdpAddr, IN int dwLocalRtpPort,
	INOUT SynFormatMessage* pInviteMsg, IN int nSetAudioType, int nSrtpCryptoSize, SalSrtpCryptoAlgo *srtpcrypto_generate);



int CbSynSipMsgBuildOptionsOutCall(const char *to,const char *from, const char *route, const char *pLocalSipUsedEthIp, unsigned long ulLocalSipUsedEthPort, char *pName, char *pData, int nSipTransportProtocol, SynFormatMessage** ppMsg);


int CbSynSipMsgSendOptionsOutCall(SynFormatMessage* pMsg);

//获得SDP消息中媒体数据的发送和接收的方向
ESipMediaControlType	CbSynSipSDPAnalyseAttr(IN SynSDPMessage* sdp, IN SynSDPMedia* med);

//呼叫请求的SDP协商，用于构建ACK响应的SDP，和re-INVITE的2xx响应SDP;
//第2个参数sdp，指的是远端的SDP消息体，以此为基础构建本端SDP内容。
int	CbSynSipSDPCompleteSdp(IN	int	nBoardId,IN ULONG	dwCallID, IN SynSDPMessage* sdp, IN char*pLocalUDPAddr,
	IN ULONG	dwLocalRtpPort, INOUT SynFormatMessage*	 pInviteMsg, int nSrtpCryptoSize, SalSrtpCryptoAlgo *srtpcrypto_generate);
int	CbSynSipSDPCompleteSdp_sbo2000update(IN int nBoardId,IN unsigned long dwCallID, IN SynSDPMessage* sdp,IN	char* pLocalUDPAddr,
						  IN char* sbofraddr,IN unsigned long dwLocalRtpPort,INOUT SynFormatMessage* pInviteMsg);
int WINAPI CbSynSipSDPCompleteOther(IN int nSiptrunkId,IN int nBoardId, IN char* strremotesdp, OUT SynSDPMessage** premotesdp, OUT SynSDPMessage** plocalsdp, OUT char* strlocalsdp, IN	char* pLocalUDPAddr, IN unsigned long dwLocalRtpPort);

//获得SDP消息体的数据化内容，充分利用本函数可获得整个SDP消息体
SynSDPConnection*	CbSipSDPGetConnection(IN SynSDPMessage* pSDP);

//释放SDP数据结构
void CbSynSipSDPFreeResource(IN SynSDPMessage* sdp);

//获得SDP整体数据内容
SynSDPMedia* CbSynSipSDPGetMediaInfo(IN SynSDPMessage* pSDP);

//从指定的消息中获得SDP内容，本函数是SDP层与消息层的交汇
SynSDPMessage*	CbSynSipSDPGetInfoFromMsg(IN SynFormatMessage* pMsg);

//+++start+++ added by dwf for DS-7229,2012.02.24
//从指定的消息中获得SDP内容，本函数是SDP层与消息层的交汇
osip_body_t*	CbSynSipSDPGetOriginalInfoFromMsg(IN SynFormatMessage* pMsg);
//+++ end +++ added by dwf for DS-7229,2012.02.24

//获得会话的远端SDP数据，jid是did
SynSDPMessage*	CbSynSipSDPGetRemoteInfoFromID(IN int nDid);	

//获得会话的本端SDP数据，jid是did
SynSDPMessage*	CbSynSipSDPGetLocalInfoFromID(IN int nDid, IN int bUseAck);	

//获得会话的远端SDP数据，jid是tid
SynSDPMessage*	CbSynSipSDPGetRemoteInfoFromTransID(IN int tid);	

//获得会话的本端SDP数据，jid是tid
SynSDPMessage*	CbSynSipSDPGetLocalInfoFromTransID(IN int tid, IN int bUseAck);	

//获得SDP数据
SynSDPMessage*	CbSynSipSDPGetInfoFromMessage(IN SynFormatMessage* pMessage);

//检查url是否符合SIP Uri规范
int	CbSynSipCommonCheckUrl(IN char* url);

//从word中删除开头和结尾处的所有空格
void	CbSynSipCommonClrspace(IN char* word); 

//比较2个串是否一致
int	CbSynSipCommonStrcasecmp(IN const char* s1, IN const char* s2);

//比较2个串是否一致，指定字符个数
int	CbSynSipCommonStrncasecmp(IN const char* s1, IN const char* s2, IN size_t len);

SynSipMutex*	CbSynSipCommonMutexInit();
void			CbSynSipCommonMutexDestory(IN SynSipMutex* _mut); 

int	CbSynSipCommonMutexLock(IN SynSipMutex* _mut);
int	CbSynSipCommonMutexUnLock(IN SynSipMutex* _mut);

//将指定的from/to/contact 头域数据转换成字符串
int	CbSynSipCommonConverUrl(IN const SynFormatFTHeader* header, OUT char** dest);

//将指定的SIP Uri数据转换成字符串
int	CbSynSipCommonConverSipURL(IN const SynFormatSipURI* header, OUT char** dest);

/*add by qiweiguang for AJ-142  20090112*/
//将指定的SIP Uri数据不经过编码转换成字符串
int	CbSynSipCommonConverSipURLEx(IN const SynFormatSipURI* header, OUT char** dest);
/*add end*/

/* +++ start +++ add by jince problem:DS-13429 */
/* 将Sip消息中指定字段转成字符串 */
int CbSynSipMessageToStrA(IN SynFormatMessage *sip,IN LPSTR szType,OUT LPSTR dest,OUT int *message_lenth);

/* 拷贝Sip消息 */
int CbSynSipMessageClone(IN const osip_message_t * sip, OUT osip_message_t ** dest);

/* 释放Sip消息 */
void CbSynSipMessageFree(IN SynFormatMessage *sip);
/* +++ end +++ 2012.9.26 */

//获得指定列表位置的Subject头域的数据
int	CbSynSipMsgGetPosSubject(IN const SynFormatMessage*	sip, IN int pos, IN SynFormatStrHeader** dest);

int CbSynSipSDPSetConnect(IN SynSDPMessage *pSDP,IN char * c_addr);

int	CbSynSipSDPBuildHold(IN int dwCallID,IN int bHold,IN SynSDPMessage* pSDP,INOUT SynFormatMessage*	pInviteMsg);

//free一个resource操作，仅针对malloc的释放
int	CbSynSipCommonFreeResource(IN void* resource);

//获得本端IP地址，函数会Guess本端的地址
int	CbSynSipCommonGetLocalIP(IN	int	family,INOUT char* address, IN int size);

//将SIP响应代码转换成可读的字符串
const char*	CbSynSipCommonCodeToReason(IN int code);

//检查pUri的"sip:/sips:"头、"user@"部分，如果没有头部增加，如果没有user@部分则增加"unknown@"
int	CbSynSipCommonUpdateUriScheme(IN LPCSTR pUri, INOUT char* pszUpdateUri);

//检查pUri的"sip:/sips:"头、"host"部分
int	CbSynSipCommonUpdateHostScheme(IN LPCSTR pUri, IN char* pRegSrvAddr, INOUT char* pszUpdateUri);

//判断当前位置是否是List的结尾
int	CbSynSipCommonListIsEol(IN const SynSipList* li, IN int i);

//获得List中指定位置的元素
void*	CbSynSipCommonListGetElement(IN const SynSipList* li, IN int i);

//删除List中指定位置的元素
int	CbSynSipPortListRemoveElement(IN SynSipList* li, IN int i);

//插入一个元素到指定位置的List中
int	CbSynSipPortListAddElement(IN SynSipList* li, IN void* el, IN int i);

SynSipThread*	CbSynSipPortThreadCreate(IN int stacksize, IN void *(*func) (void *), IN void* arg);

//Join等待一个工作线程的结束
int	CbSynSipCommonThreadJoin(IN SynSipThread* thread);

//设置定时器的时间，在每次定时器溢出时读取一次事件
int CbSynSipEventGetEvent(IN  int dwSec, IN  int dwMilliSec, OUT SynSipEventHandle* phEvent);

//销毁一个事件事例，每次事件处理完成都应调用本函数,
//第2个参数isException指示是否要对事件中的消息数据结构进行释放.
void  CbSynSipEventDestruct(IN SynSipEventHandle hEvent, IN BOOL isException);
#ifdef SIP_SINGLE_THREAD
void  CbSynSipRegProcessEvent(IN MySipProcessEvent func);
void CbSynSipRegProcessLock(IN MySipProcessLock func);
#endif
//向事件管道中抛出一个CallRelease事件，A3层在收到该事件后，应执行删除Call动作.
void  CbSynSipEventReportHangup(IN void* pAppData);

void  CbrtpInitStack();
void  CbrtpDestoryStack();

//是否起用RTP Stack自带的Scheduler调度线程
void  CbrtpInitScheduler();

//显示当前RTP统计信息
void  CbrtpDisplayGlobalStats();

//创建一个新的Rtp Session
RtpSession*		CbrtpNewSession(int mode);

//销毁一个Rtp Session
void CbrtpDestorySession(RtpSession*	pSession);


//通过时间戳模式，发送一个Rtp数据包
int CbrtpSendWithTsForSession(RtpSession* pSession,  const char* pSendBuffer, 
							  int dwSendBuffLen, unsigned int dwSendUserTimestamp);

int CbrtpSendWithPtForSession(RtpSession* pSession,  const char* pSendBuffer, 
							  int dwSendBuffLen, unsigned int dwSendUserTimestamp, int nPt);

//通过时间戳模式，接收一个Rtp数据包
int CbrtpRecvWithTsForSession(RtpSession* pSession, char* pRecvBuffer, int dwRecvBuffLen,
							  unsigned int dwRecvUserTimestamp, int* pUseSameTs);
//+++start+++ added by xudong for DS-3685
int CbrtpDataCheckTimeOut(RtpSession* pSession, int nAppCh, DWORD dwMaxInterval);
//+++ end +++ added by xudong for DS-3685
//通过时间戳模式，发送一个Dtmf RFC2833的Rtp数据包
//参数tvPayload, 指示发送DTMF时应使用的Payload Number(为了符合远端的tv值)
int	CbrtpSendDtmfForSession(RtpSession* session, char dtmf, unsigned int userts, unsigned int stepts, int tvPayload);

//是否起用动态的Jitter Buffer调整
void CbrtpEnableAdaptiveJitterForSession(RtpSession* session, bool_t val);

//指定RTP Profile的数据，第2个参数如果为NULL,则默认设置gSynwaydVoipProfile为Profile
void CbrtpSetProfileForSession(RtpSession* session, RtpProfile* profile);

//设置Session的工作模式
void CbrtpSetBlockModeForSession(RtpSession* session, int yesno);

//设置Scheduler的工作模式
void CbrtpSetSchedulerModeForSession(RtpSession* session, int yesno);

//设置Session使用的Audio Payload NUmber
int CbrtpSetPayloadForSession(RtpSession* session, int pt);

//设置Session的发送目的地
int CbrtpSetRemoteAddrForSession(RtpSession* session, const char* addr, int port);

//设置Session使用的本端地址
int CbrtpSetLocalAddrForSession(RtpSession*	session, const char* addr, int port);

void CbrtpSetJitterCompensationForSession(RtpSession* session, int milisec);

void CbrtpSetProfileWithPayload(RtpProfile*	prof, int index, PayloadType* pt);

//设置Profile中DTMF电话事件的index值
void CbrtpSetTelEventPlNumber(RtpProfile* prof, int index);

//设置Session的信号
int CbrtpSetSignalHandlerForSession(RtpSession*	session,const char*	signal, RtpCallback	cb,	unsigned long user_data);

//取消Session的信号
int CbrtpDisconnSignalHandlerForSession(RtpSession*	session, const char*signal,  RtpCallback	cb);

//提前关闭RTP Stack使用的socket，这个函数将RTP销毁分为2个部分进行，保证RTP端口的快速起用
int CbrtpPrepareCloseSocket(RtpSession*	pSession);

//Reset一个Session，将复位定时器、TS等
void CbrtpSessionReset(RtpSession*	session);

//++start++ add by zyq for SC-635 voice bad performance 2008.3.7
/***************************************************************************
* CbrtpSessionReset
* ------------------------------------------------------------------------
* General: Reset一个Session的接收变量，在接收的时间戳发生跳变时调用
*
* 
*             
***************************************************************************/
void CbrtpSessionRcvReset(RtpSession*	session);	
//++ end ++ add by zyq for SC-635 voice bad performance 2008.3.7

//拷贝指定长度的字符串，本函数并非从SynSIP中导出
char* CbSynSipCommonStrncpy(IN char* dest, IN const char* src, IN size_t length);

#define CbSipLogEx gVoipSipDllExport.CbSipLog

int  CbM537InitLinuxBoard (int boardID, char *fileName);
/*add by qiweiguang 20090120*/
void CbFreeM537DLL(void);
/*add end*/
void CbUinitM537 (void);
int  CbSIP240GetRTPPort(int boardID);
int  CbM537RTPNewSession(int boardID, int appCh, int mode, char *localIP, int localPort,
						 char *remoteIP, int remotePort, int recvPayload, int sendPayload,int rtpAutoDir);
int CbM537CheckRtpDataTimeOut(int boardID, int appCh, DWORD dwMaxInterval);
int	CbM537RTPSetPacketSize(int boardID,int appCh,RTPCodecSize sRtpCodecSize);
/* +++ start +++ add by jince problem:OS-1773 */
int CbM537RTPSetSessionDscp(int boardID,int Dscp);
/* +++ end +++ */
int CbM537RTPSetDtmfPayload(int boardID,int ProtocolType, int boardCh,int DtmfPayload);
void CbM537RTPDestroySession(int boardID, int appCh);
int  CbM537RTPSendDtmf(int boardID, int appCh, char *szDTMF);
int  CbM537SetBoardIP(int boardID, char *szIP, char *szNetmask, char *szGateway, char *szDNS,int nStartPort);
int  CbM537SetRecvDtmfCallBack(char *signalName, RTPCallback cb);

int  CbSynSipSubscribeBuildInitialRequest(int nBid, osip_message_t ** sub, const char *to,
										 const char *from, const char *route, const char *event, int expires,
										 IN const char *pLocalSipUsedEthIp, IN unsigned long ulLocalSipUsedEthPort);

int  CbSynSipSubscribeSendInitialRequest(osip_message_t* subscribe);
int	CbSynSipMsgGetBodyByName(IN SynFormatMessage*	pMsg, IN const char* pName,IN ULONG	pos,IN SynFormatStrBody**	dest);
NatType  CbstunNatType(StunAddress4 *dest, 
				   bool verbose, 
				   bool* preservePort, 
				   bool* hairpin , 
				   WORD port,
				   StunAddress4* sAddr,
				   int flag);
int  CbstunParseServerName( char* name, StunAddress4 *addr);
struct _tagStunReturnAddr CbM537STUNGetPublicIP(int boardID,UINT32 LocalPort,int StunServerPort, char *StunServerAddr,int flag);
int  CbIpGetBoardMacAddr(int boardID, PUCHAR pucBoardMacAddr);//added by dwf for DS-5187 ,2011.12.12	

int CbMSHNBDbgCmd(int nBoardId,SHNBDbgCmd* pShnBCmd);

int	CbSynSipMsgSetDefaultImageSDP(IN int nBoardId, IN SynFormatMessage* pMsg,
   				  IN const char* addr, IN const ULONG port); 

int     CbSynSipMsgBuildReInviteInCall(IN unsigned long dwDialogID, OUT   SynFormatMessage** ppMsg); 

int     CbSynSipGetSipEvent(OUT   osip_event_t** ppSipEvent);
void    CbSynSipFreeSipEvent(IN   osip_event_t* pSipEvent,int nNeedProcess);
int WINAPI CbSynSipSendRawMsg(osip_message_t* sip, char*	host, int port, const char* pLocalSipUsedEthIp, unsigned long ulLocalSipUsedEthPort);
int WINAPI CbSipStackMessAddAuthenticationInformEx(osip_message_t* req, osip_message_t* last_response, char* szRegUserName);

SynSDPMedia* CbSynSipSDPGetImageMediaInfo(IN SynSDPMessage* pSDP);
int CbSynSipLearnedAddrByRport(IN const char *pLocalSipUsedEthIp, IN unsigned long ulLocalSipUsedEthPort);
void CbSynSipGetLearnedAddr(IN const char *pLocalSipUsedEthIp, IN unsigned long ulLocalSipUsedEthPort, OUT char * addr, IN int size);
int	CbSynSipGetLearnedPort(IN const char *pLocalSipUsedEthIp, IN unsigned long ulLocalSipUsedEthPort);
int CbSynSipGetIpbyhost(char *host, char *ip);
BOOL CbIsIPv6(LPCSTR pszIPV6Addr);

#endif /* __SYNWAY_SIPEXPORT_H__ */



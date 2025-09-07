/*
 * SipObjects.cpp
 */
#include "../../protocol/voip.sip-synsip/SynMsg.h"
#include "../../protocol/voip.sip-synsip/SynSdp.h"
#include "SipObjects.h"
#include "SipMedia.h"
#include "SipLogical.h"
#include "SipExport.h"
#include "event.h"
#include "shssm.h"
#include "../adapter-octvoc/octvoc_source/Common.h"
#include "platform/compat.h"

extern CRITICAL_SECTION csSipGlobalLock;  //added by xudong
extern char szCallId[SGW_IP_CH_NUM + 1][500];

extern _SipMsg4Ch SipMsg4Ch[SGW_IP_CH_NUM];
extern int fax_signalling;
extern char *strlwr(char *str);
#if defined(S905X_LINUX)
extern int SipFaxInvite(PCH_INFO pCh);
#else
extern int SipFaxInvite(int ChID);
#endif
//述Call的状态，用于表现日志
ConvertValue cvCallObjState[] =
{
	{"IDLE",          (int)e_SIP_CALL_STATE_IDLE},
	{"UNUSABLE",      (int)e_SIP_CALL_STATE_UNUSABLE},
	{"CONNECTED",	  (int)e_SIP_CALL_STATE_CONNECTED},	// modified by hunnad
	{"TERMINATED",	  (int)e_SIP_CALL_STATE_PENDING},
	{"DIALING",		  (int)e_SIP_CALL_STATE_DIALING},
	{"PROCEEDING",	  (int)e_SIP_CALL_STATE_PROCEEDING},
	{"RINGBACK",      (int)e_SIP_CALL_STATE_RINGBACK},
	{"REDIRECTED",    (int)e_SIP_CALL_STATE_REDIRECTED},
	{"RINGING",       (int)e_SIP_CALL_STATE_RINGING},
	{"PICKUP",		  (int)e_SIP_CALL_STATE_ACCEPTED},
	{"LOCK",		  (int)e_SIP_CALL_STATE_LOCK},
	{"SESSION PROCEEDING",		  (int)e_SIP_CALL_STATE_SESSION_PROCEEDING},
	{"CALL_ONHOLD",		  (int)e_SIP_CALL_STATE_ON_HOLD},	//added by xudong for DS-10408,2012.08.20
	{NULL,			  (int)e_SIP_CALL_STATE_UNDEFINED}
};

//述Call状态改变的原因，用于表现日志
ConvertValue cvCallChangeReasonState[] =
{
	{"Send Inviting",				(int)e_CALL_REASON_LOCAL_INVITING},
	{"Recv Inviteing",				(int)e_CALL_REASON_REMOTE_INVITING},
	{"Reject Incoming Call",		(int)e_CALL_REASON_LOCAL_REJECT},
	{"Remote Rejected",				(int)e_CALL_REASON_REMOTE_REJECT},
	{"Accept Incoming Call",		(int)e_CALL_REASON_LOCAL_ACCEPTED},
	{"Callout Accepted",		    (int)e_CALL_REASON_REMOTE_ACCEPTED},
	{"Recv Ack",					(int)e_CALL_REASON_LOCAL_RECVACK},
	{"Send Ack",		            (int)e_CALL_REASON_LOCAL_SENTACK},
	{"Recv Redirected",				(int)e_CALL_REASON_REMOTE_REDIRECTED},
	{"Close Call",					(int)e_CALL_REASON_LOCAL_CLOSED},
	{"Recv BYE",				    (int)e_CALL_REASON_REMOTE_CLOSED},
	{"Recv 1xx",					(int)e_CALL_REASON_LOCAL_RECVPROVRESP},
	{"Wait 2xx Timeout",		    (int)e_CALL_REASON_WAIT200_TIMEOUT},
	{"Wait User Pickup Timeout",    (int)e_CALL_REASON_WAITUSER_TIMEOUT},
	{"Network Error",               (int)e_CALL_REASON_NETWORK_ERROR},
	{"Unknow",						(int)e_CALL_REASON_UNKNOWN},
	{"Send Cancel",					(int)e_CALL_REASON_LOCAL_CANCEL},
	{"Local Operator Fail",			(int)e_CALL_REASON_OPERATOR_FAIL},
	{"Process Release",				(int)e_CALL_REASON_EVENT_RELEASE},	
	{"Recv other 18X",				(int)e_CALL_REASON_EVENT_SESSION_PROCEEDING},
	{"Recv On_hold",				(int)e_CALL_REASON_EVENT_ON_HOLD},//added by xudong for sc-5427, 2011.12.29
	{NULL,							(int)e_CALL_REASON_UNDEFINED}
};

//述Call状态与通道状态的对应关系
ConvertIntValue cvA3State[] =
{
	{S_CALL_STANDBY,				(int)e_SIP_CALL_STATE_IDLE},
	{S_CALL_UNAVAILABLE,			(int)e_SIP_CALL_STATE_UNUSABLE},
	{S_CALL_TALKING,				(int)e_SIP_CALL_STATE_CONNECTED},
	{S_CALL_PENDING,			    (int)e_SIP_CALL_STATE_PENDING}, 	
	{S_CALL_VOIP_DIALING,			(int)e_SIP_CALL_STATE_DIALING},
	{S_CALL_VOIP_DIALING,			(int)e_SIP_CALL_STATE_PROCEEDING},	
	{S_CALL_LOCKED,					(int)e_SIP_CALL_STATE_REDIRECTED}, //Not Using
	{S_CALL_WAIT_REMOTE_PICKUP,		(int)e_SIP_CALL_STATE_RINGBACK},
	{S_CALL_RINGING,				(int)e_SIP_CALL_STATE_RINGING},
	{S_CALL_VOIP_WAIT_CONNECTED,	(int)e_SIP_CALL_STATE_ACCEPTED},
	{S_CALL_LOCKED,					(int)e_SIP_CALL_STATE_LOCK},	
	{S_CALL_VOIP_SESSION_PROCEEDING,					(int)e_SIP_CALL_STATE_SESSION_PROCEEDING},
	{S_CALL_VOIP_CALL_ON_HOLD,		(int)e_SIP_CALL_STATE_ON_HOLD},//added by xudong for sc-5427 ,2011.12.29
	{0xFFFF,						(int)e_SIP_CALL_STATE_UNDEFINED}
};

//表述CALL状态与通道状态的对应关系2
ConvertIntValue cvA3State2[] =
{
	{S_CALL_STANDBY,				(int)e_SIP_CHANNEL_IDLE},
	{S_CALL_STANDBY,				(int)e_SIP_CHANNEL_USED},
	{S_CALL_LOCKED,					(int)e_SIP_CHANNEL_LOCK},
	{S_CALL_VOIP_CHANNEL_UNUSABLE,	(int)e_SIP_CHANNEL_UNUSABLE},
	{S_CALL_VOIP_REG_ING,			(int)e_SIP_CHANNEL_REGING},	
	{S_CALL_VOIP_REG_FAILED,		(int)e_SIP_CHANNEL_REGFAILED}, 
	{0xFFFF,						(int)e_SIP_CHANNEL_UNINITIALIZE}
};


/*add by qiweiguang for sc-2325*/

//述REFER的状态，用于表现日志
ConvertValue cvReferState[] =
{
	{"IDLE",          (int)e_SIP_REFER_STATE_IDLE},
	{"TRYING",      (int)e_SIP_REFER_STATE_TRYING},
	{"RINGBACK",	  (int)e_SIP_REFER_STATE_RINGBACK},	// modified by hunnad
	{"SUCCESSFUL",	  (int)e_SIP_REFER_STATE_SUCCESSFUL},
	{"FAIL",		  (int)e_SIP_REFER_STATE_FAIL},
	{NULL,	  (int)e_SIP_REFER_STATE_UNUSABLE}
};

/*add end*/

/*start added by netwolf for failed result*/
//述Call状态改变的原因，用于表现日志
ConvertValue cvRetCodeAnalyze[] =
{
	{"100 Trying",			100},
	{"180 Ringing",			180},
	{"181 Call Is Being Forwarded",			181},
	{"182 Queued",			182},
	{"183 Session Progress",			183},
	{"200 OK",			200},
	{"300 Multiple Choices",			300},
	{"301 Moved Permanently",			301},
	{"302 Moved Temporarily",			302},
	{"305 Use Proxy",			305},
	{"380 Alternative Service",			380},
	{"400 Bad Request",			400},
	{"401 Unauthorized",			401},
	{"402 Payment Required",			402},
	{"403 Forbidden",			403},
	{"404 Not Found",			404},
	{"405 Method Not Allowed",			405},
	{"406 Not Acceptable",			406},
	{"407 Proxy Authentication Required",			407},
	{"408 Request Timeout",			408},
	{"410 Gone",			410},
	{"413 Request Entity Too Large",			413},
	{"414 Request-URI Too LONG",			414},
	{"415 Unsupported Media Type",			415},
	{"416 Unsupported URI Scheme",			416},
	{"420 Bad Extension",			420},
	{"421 Extension Required",			421},
	{"423 Interval Too Brief",			423},
	{"480 Temporarily Unavailable",			480},
	{"481 Call/Transaction Does Not Exist",			481},
	{"482 Loop Detected",			482},
	{"483 Too Many Hops",			483},
	{"484 Address Incomplete",			484},
	{"485 Ambiguous",			485},
	{"486 Busy Here",			486},
	{"487 Request Terminated",			487},
	{"488 Not Acceptable Here",			488},
	{"491 Request Pending",			491},
	{"493 Undecipherable",			493},
	{"500 Server Internal Error",			500},
	{"501 Not Implemented",			501},
	{"502 Bad Gateway",			502},
	{"503 Service Unavailable",			503},
	{"504 Server Time-out",			504},
	{"505 Version Not Supported",			505},
	{"513 Message Too Large",			513},
	{"600 Busy Everywhere",			600},
	{"603 Decline",			603},
	{"604 Does Not Exist Anywhere",			604},
	{"606 Not Acceptable",			606},
};

extern BOOL CheckIPForm(const LPSTR lpIPaddr);
extern int SipGetIPbyDomainName(char* DomainName, char *IPAddress);
//+++start+++ add by fangbo for DS-46898, 2016-06-23
void AddMatter(char *inStr, char *strTo, char *outStr)
{
	char *p = NULL, *q = NULL;
	q = inStr;

	p = strchr(inStr, '+');
	if (NULL != p)
	{
		int i = 0;
		while(*q != '\0')
		{
			if (*q == '+')
				*q = '=';
			
			inStr[i] = *q;
			i++;
			q++;
		}
		inStr[i] = '\0';
	}

	p = strstr(strTo, inStr);
	if (NULL != p)
		sprintf(outStr, strTo);
	else
		sprintf(outStr, "<%s;%s>", strTo, inStr);
}
//+++end+++ add by fangbo for DS-46898, 2016-06-23

char* SipRetCodeAnalyze(int value)
{
	ConvertValue* val = cvRetCodeAnalyze;
	
	while(val->strValue != NULL)
	{
		if (value == val->enumValue)
			return (char*)val->strValue;
		val++;
	}
	
	return (char*)"-?-";
}
/*end added by netwolf for failed result*/
//Enum类型数据转换
static char* SipUtilsEnum2String(int value, ConvertValue* cvTable)
{
	ConvertValue* val = cvTable;
	
	while(val->strValue != NULL)
	{
		if (value == val->enumValue)
			return (char*)val->strValue;
		val++;
	}
	
	return (char*)"-?-";
}


static int  SipUtilsEnum2Enum(int value, ConvertIntValue* cvTable)
{
	ConvertIntValue* val = cvTable;
	
	while(val->newValue != 0xFFFF)
	{
		if (value == val->srcValue)
			return (int)val->newValue;
		
		val++;
	}
	
	return -1;
}


//======================########  Sip Call Object   ########====================//
//设置Call对象的DID
void SipCallSetDialogID(IN SynSipCallHandle	hCall,IN int did)
{
	SipCall*		pCall = (SipCall*)hCall;

	if(NULL==pCall || TRUE!=pCall->bInitialized)
		return;

	CbSynSipCommonMutexLock(pCall->pMutexLock);
	{
		pCall->nDialogID = did;
	}
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);

	return;	
}


//设置Call对象的TID
void SipCallSetTransactionID(IN SynSipCallHandle hCall,IN int tid)
{
	SipCall*		pCall = (SipCall*)hCall;

	if(NULL==pCall || TRUE!=pCall->bInitialized)
		return;

	CbSynSipCommonMutexLock(pCall->pMutexLock);
	{
		pCall->nTransactionID = tid;
	}
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);

	return;	
}


//远端的SDP中描述的Audio通道IP地址和端口
//调用Set函数时，pAddr的字符长度应小于50个字符.
void SipCallSetRemoteSDPInfo(IN  SynSipCallHandle hCall, IN	int port,IN char* pAddr)
{
	SipCall* pCall = (SipCall*)hCall;

	if(NULL==pCall || TRUE!=pCall->bInitialized)
		return;

	CbSynSipCommonMutexLock(pCall->pMutexLock);
	{
		pCall->nRemoteSdpAudioPort = port;
		if(NULL != pAddr)
		{
			//CbSynSipCommonStrncpy((pCall->szRemoteSdpAaudioIp), pAddr, MAX_SIPIP_ADDR_LENGTH-1);
			char ip[MAX_SIPIP_ADDR_LENGTH]={0};
			if (!CheckIPForm(pAddr))
			{
				if(SipGetIPbyDomainName(pAddr,ip) == -1)
				{
					CbSynSipCommonStrncpy(ip, pAddr, strlen(pAddr));
				}
			}
			else
			{
				CbSynSipCommonStrncpy(ip, pAddr, strlen(pAddr));
			}
			CbSynSipCommonStrncpy((pCall->szRemoteSdpAaudioIp), ip, strlen(ip));
		}
	}
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);


	return;
}


//获得和改变Call状态
int	SipCallGetCurrState(IN  SynSipCallHandle hCall, OUT	ESipCallState* peState, IN BOOL bNeedLock)
{
	SipCall* pCall = (SipCall*)hCall;
	SmartLock smtLock(&csSipGlobalLock);
	if(NULL==pCall || TRUE!=pCall->bInitialized || NULL==peState)
		return -1;
	if(bNeedLock)
	{
		//EnterCriticalSection(&csSipGlobalLock);
		smtLock.SLock();
	}
	CbSynSipCommonMutexLock(pCall->pMutexLock);
	{
		*peState = pCall->eState;
	}
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);
	if(bNeedLock)
	{
		//LeaveCriticalSection(&csSipGlobalLock);
		smtLock.SUnLock();
	}
	return 0;
}

inline int SipCallStateToChState(ESipCallState eCallState)
{
	switch(eCallState) 
	{
	case e_SIP_CALL_STATE_IDLE:
		return S_CALL_STANDBY;
		
	case e_SIP_CALL_STATE_CONNECTED:
		return S_CALL_TALKING;
		
	case e_SIP_CALL_STATE_PENDING:
		return S_CALL_PENDING;
		
	case e_SIP_CALL_STATE_DIALING:
	case e_SIP_CALL_STATE_PROCEEDING:
		return S_CALL_VOIP_DIALING; 
		
	case e_SIP_CALL_STATE_RINGBACK:
		return S_CALL_WAIT_REMOTE_PICKUP;
		
	case e_SIP_CALL_STATE_REDIRECTED:
		printf("set S_CALL_LOCKED line %d\n", __LINE__);
		return S_CALL_LOCKED; 
		
	case e_SIP_CALL_STATE_RINGING:
		return S_CALL_RINGING;
		
	case e_SIP_CALL_STATE_ACCEPTED:
		return S_CALL_VOIP_WAIT_CONNECTED; 
	case e_SIP_CALL_STATE_SESSION_PROCEEDING:
		return S_CALL_VOIP_SESSION_PROCEEDING;
	case e_SIP_CALL_STATE_ON_HOLD:
		return S_CALL_VOIP_CALL_ON_HOLD;	
	default:
		return S_CALL_VOIP_CHANNEL_UNUSABLE;
	}
}
int	SipCallSetCurrState(IN SynSipCallHandle	hCall,IN ESipCallState eState,
						IN ESipCallStateChgRs eReason,IN BOOL bNeedsLock)
{
	int			result = 0;
	SipCall*	pCall = (SipCall*)hCall;
	BOOL		bErrTransfer = FALSE;
	DWORD		dw = 0;

	if(NULL==pCall || TRUE!=pCall->bInitialized)
		return -1;

	
	if(TRUE == bNeedsLock)
		CbSynSipCommonMutexLock(pCall->pMutexLock);
	
	switch(pCall->eState)
	{
	case e_SIP_CALL_STATE_IDLE:
		if(e_SIP_CALL_STATE_PENDING == eState && !Cfg.SipCfg.nUseSipKB)
			bErrTransfer = TRUE;				
		break;		
		
	case e_SIP_CALL_STATE_UNUSABLE:
		if(e_SIP_CALL_STATE_IDLE != eState)
			bErrTransfer = TRUE;
		break;		
		
	case e_SIP_CALL_STATE_CONNECTED:
		if( e_SIP_CALL_STATE_IDLE != eState && e_SIP_CALL_STATE_UNUSABLE != eState && e_SIP_CALL_STATE_PENDING != eState
			&& e_SIP_CALL_STATE_ON_HOLD != eState && e_SIP_CALL_STATE_LOCK != eState)	//modified by xudong for sc-5427, 2011.12.29
			bErrTransfer = TRUE;
		break;		
		
	case e_SIP_CALL_STATE_PENDING:
		if( e_SIP_CALL_STATE_IDLE != eState && e_SIP_CALL_STATE_UNUSABLE != eState )
		{
			if (Cfg.SipCfg.nUseSipKB && ((e_SIP_CALL_STATE_RINGING == eState) || (e_SIP_CALL_STATE_PENDING == eState)))
			{
			}
			else
				bErrTransfer = TRUE;
		}
		break;		
		
	case e_SIP_CALL_STATE_RINGBACK:
		if( e_SIP_CALL_STATE_PROCEEDING == eState && e_SIP_CALL_STATE_DIALING == eState )
			bErrTransfer = TRUE;
		break;		
		
	case e_SIP_CALL_STATE_RINGING:
		if(e_SIP_CALL_STATE_PENDING == eState)
			bErrTransfer = TRUE;
		break;		
		
	case e_SIP_CALL_STATE_ACCEPTED:
		if(e_SIP_CALL_STATE_RINGING == eState)
			bErrTransfer = TRUE;
		break;		
	case e_SIP_CALL_STATE_ON_HOLD:		//added by xudong for sc-5427, 2011.12.29
		if(e_SIP_CALL_STATE_IDLE != eState && e_SIP_CALL_STATE_CONNECTED != eState && e_SIP_CALL_STATE_PENDING != eState)
			bErrTransfer = TRUE;
		break;	
	default:
		break;
	}
	
	if((pCall->eState==eState && eState != e_SIP_CALL_STATE_SESSION_PROCEEDING) || (TRUE==bErrTransfer))
	{
		CbSipLogEx(ERR, "Call: Forbidden Change State(%s->%s,call=0x%x)\n",	\
			SipUtilsEnum2String(pCall->eState,cvCallObjState),	\
			SipUtilsEnum2String(eState,cvCallObjState), pCall);
		result = -1;
	}
	else
	{
		pCall->eReason = eReason;

		//+++start+++ added by netwolf for sc-5154,2010.08.12
		{
			PCH_INFO pCh = NULL;
			pCh = &Board[pAppCh[pCall->nAppCh].nBId].pCh[pAppCh[pCall->nAppCh].nBCh];
			if(pCh)
			{
				pCh->CallOp.dwTimeCnt = 0;
				pCh->CallOp.wCallStep =SipCallStateToChState(eState);
			}
		}
		//+++ end +++ added by netwolf for sc-5154,2010.08.12	
	
		result = 0;
		if((NO_EVENT!=nEventWorkMode) && (-1<pCall->nAppCh))
		{
			dw = SipUtilsEnum2Enum(pCall->eState, cvA3State);
			dw <<= 16;
			dw |= SipUtilsEnum2Enum(eState, cvA3State);
			EventFilter(E_CHG_ChState, pCall->nAppCh, dw);
		}
		SipCbClearStateTimeCount(pCall->nAppCh);
		
		CbSipLogEx(INFO1, "Call: state changed(%s->%s,call=0x%x,chid=%04d,reason=%s,event=0x%x)\n",	\
			SipUtilsEnum2String(pCall->eState,cvCallObjState), SipUtilsEnum2String(eState,cvCallObjState),	\
			pCall, pCall->nAppCh, SipUtilsEnum2String(eReason, cvCallChangeReasonState), dw);

		pCall->eState = eState;
	}
	
	if(TRUE == bNeedsLock)
		CbSynSipCommonMutexUnLock(pCall->pMutexLock);
	
	return result;
}

void SipCallSetCallerInfo(IN SynSipCallHandle hCall, IN char* pszCallerDisplayname,IN char*	pszCallerSipUri)
{
	SipCall* pCall = (SipCall*)hCall;

	if(NULL==pCall || TRUE!=pCall->bInitialized)
		return;
	
	CbSynSipCommonMutexLock(pCall->pMutexLock);
	{
		if(NULL != pszCallerDisplayname)
			CbSynSipCommonStrncpy((pCall->szCallerDisplayname), pszCallerDisplayname, MAX_SIPIP_ADDR_LENGTH-1);
		else
			pCall->szCallerDisplayname[0] = '\0';
		
		CbSynSipCommonStrncpy((pCall->szCallerUri), pszCallerSipUri, MAX_SIPIP_ADDR_LENGTH-1);
	}
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);

	return;	
}

/*add by qiweiguang for aj-142*/
void SipCallSetCallerExInfo(IN SynSipCallHandle hCall, IN char* pszCallerDisplayname,IN char*	pszCallerSipUri)
{
	SipCall* pCall = (SipCall*)hCall;

	if(NULL==pCall || TRUE!=pCall->bInitialized)
		return;
	
	CbSynSipCommonMutexLock(pCall->pMutexLock);
	{
		if(NULL != pszCallerDisplayname)
			CbSynSipCommonStrncpy((pCall->szCallerDisplayname), pszCallerDisplayname, MAX_SIPIP_ADDR_LENGTH-1);
		else
			pCall->szCallerDisplayname[0] = '\0';
		
		CbSynSipCommonStrncpy((pCall->szCallerUriEx), pszCallerSipUri, MAX_SIPIP_ADDR_LENGTH-1);
	}
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);

	return;	
}
/*add end qwg*/

void SipCallSetCalleeInfo(IN SynSipCallHandle hCall,IN char* pszCalleeDisplayname, IN char* pszCalleeSipUri)	
{
	SipCall* pCall = (SipCall*)hCall;
	
	if(NULL==pCall || TRUE!=pCall->bInitialized)
		return;
	
	CbSynSipCommonMutexLock(pCall->pMutexLock);
	{
		
		CbSynSipCommonStrncpy((pCall->szCalleeDisplayname), pszCalleeDisplayname, MAX_SIPIP_ADDR_LENGTH-1);
		CbSynSipCommonStrncpy((pCall->szCalleeUri), pszCalleeSipUri, MAX_SIPIP_ADDR_LENGTH-1);
	}
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);
	
	return;
}

//设置当前会话对象Audio是否开启标志
int	SipCallGetAudioRunFlag(IN SynSipCallHandle hCall,IN ESipCallAudioFlag*	nFlag)
{
	SipCall* pCall = (SipCall*)hCall;

	if(NULL==pCall || TRUE!=pCall->bInitialized || NULL==nFlag){
		printf("SipCallGetAudioRunFlag bInitialized=%d\n",pCall->bInitialized);
		return -1;

	}

	CbSynSipCommonMutexLock(pCall->pMutexLock);
	{
		*nFlag = pCall->nEnableAudio;
	}
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);

	return 0;
}

void SipCallSetAudioRunFlag(IN SynSipCallHandle hCall, IN ESipCallAudioFlag nFlag)
{
	SipCall* pCall = (SipCall*)hCall;

	if(NULL==pCall || TRUE!=pCall->bInitialized)
		return;
	
	CbSynSipCommonMutexLock(pCall->pMutexLock);
	{
		pCall->nEnableAudio = nFlag;
	}
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);
	
	return;
}

//设置会话的语音方向，只说/只听/听说,
//1) 去掉操作锁，因为Set操作的执行不允许重入。
//2) 参数bLocal：指示是本端的特性还是远端的特性.
void SipCallSetAudioDirection(IN SynSipCallHandle hCall, IN BOOL bLocal, IN ESipMediaControlType direct)
{
	SipCall*	pCall = (SipCall*)hCall;

	if(NULL==pCall || TRUE!=pCall->bInitialized)
		return;

	if(bLocal)
		pCall->nLocalSendrecv = direct;
	else
		pCall->nRemoteSendrecv = direct;

	return;
}


//获得会话的方向，也就是主叫还是被叫
//1) 去掉操作锁，因为设置的操作仅在创建Active Call才进行。
int	SipCallGetDirection(IN SynSipCallHandle hCall, OUT	ESipCallDire* peDirect)
{
	SipCall*		pCall = (SipCall*)hCall;

	if(NULL==pCall || TRUE!=pCall->bInitialized || NULL==peDirect)
		return -1;
	
	*peDirect = pCall->eDirection;

	return 0;
}


//获得和设置当前RTP Handle句柄。
//去掉操作锁，因为设置的操作仅允许线程单入。
int	SipCallGetRtpSessionHandle(IN SynSipCallHandle hCall, OUT RtpSession** ppSession)
{
	SipCall*		pCall = (SipCall*)hCall;

	if(NULL==pCall || TRUE!=pCall->bInitialized || NULL==ppSession)
		return -1;
	
	*ppSession = pCall->pRtpSession;

	return 0;
}


void SipCallSetRtpSessionHandle(IN SynSipCallHandle	hCall,IN RtpSession* pSession)
{
	SipCall*	pCall = (SipCall*)hCall;

	if(NULL==pCall || TRUE!=pCall->bInitialized)
		return;

	pCall->pRtpSession = pSession;

	return;
}


void SipCallSetAppChID(IN SynSipCallHandle hCall, IN int nChID)
{
	SipCall*		pCall = (SipCall*)hCall;
	
	if(NULL==pCall || TRUE!=pCall->bInitialized)
		return;
		
	pCall->nAppCh = nChID;			
	
	return;
}

//获得当前是否允许进行向空闲迁移的标志
int	SipCallGetHangupFlag(IN	SynSipCallHandle hCall, OUT BOOL*	pbFlag)
{
	SipCall* pCall = (SipCall*)hCall;
	
	if(NULL==pCall || NULL==pbFlag)
		return -1;

	CbSynSipCommonMutexLock(pCall->pMutexLock);
	{
		*pbFlag = pCall->bStateAutoTransfer;
	}
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);
		  
	return 0;
}

void SipCallSetHangupFlag(IN	SynSipCallHandle hCall)
{
	SipCall* pCall = (SipCall*)hCall;
	
	if(NULL==pCall || TRUE!=pCall->bInitialized)
		return;
	
	try {
		CbSynSipCommonMutexLock(pCall->pMutexLock);
		{
			pCall->bStateAutoTransfer = TRUE;
			pCall->bInitialized = FALSE;
		}
		CbSynSipCommonMutexUnLock(pCall->pMutexLock);
	}
	catch (...) {
		return;
	}
	
	return;
}


//设置Call中ContactList列表
int	SipCallGetContactList(IN SynSipCallHandle hCall, OUT char *szBuffer,IN OUT int *pSize)
{
	int	result = 0;
	SipCall*		pCall = (SipCall*)hCall;
	list<char *>::iterator	iter;
	int		pos = 0;
	int		len = 0;
	
	if(NULL == pCall || TRUE != pCall->bInitialized)
		return -1;
	
	for(iter = pCall->lstContact.begin(); iter != pCall->lstContact.end(); iter++ )
	{
		if(NULL != *iter)
		{
			len = strlen(*iter) + 1;
			if((*pSize) - pos < len)
				result = -1;
			else
				strcpy(szBuffer + pos, *iter);
			
			pos += len;
		}
	}
	
	memset(szBuffer + pos, 0, 1);
	pos++;
	*pSize = pos;

	return result;
}

int	SipCallSetContactList(IN  SynSipCallHandle hCall, IN SynSipList contactList)
{
	int			result = 0;
	SipCall*	pCall = (SipCall*)hCall;
	int			nIndex = 0;
	char*		szSipUrl = NULL;
	__node_t*	node;
	
	if(NULL==pCall || TRUE!=pCall->bInitialized )
		return -1;

	node = contactList.node;

	for(nIndex = 0; nIndex < contactList.nb_elt; nIndex ++)
	{
		if(NULL != node && NULL != node->element)
		{
			CbSynSipCommonConverSipURL(((osip_contact_t *)node->element)->url, &szSipUrl);
			if(NULL != szSipUrl)
				pCall->lstContact.push_back (szSipUrl);
			else
				return -1;

			node = (__node_t *)node->next;
		}
	}
	return 0;
}

//销毁Call内部资源，Call本身销毁由CallManager负责，销毁Call时，不会发送任何SIP消息和事件。	
int	 SipCallDestruct(IN SynSipCallHandle hCall)
{
	int			result = 0;
	SipCall*	pCall = (SipCall*) hCall;
	list<char *>::iterator	iter;
	int			chID = -1;

	if(NULL == pCall)
		return -1;

	/*
	result = SipCallMgrFindCh(g_pSipCardMgr->hCallMgr, hCall, &chID);
	if(0 != result)
	{
		CbSipLogEx(ERR,"EC: not found the call(call=0x%x)\n",hCall);
		return -1;
	}
	*/

	// 语音未关闭的情况不应该出现!
	if(e_SIP_CALL_AUDIO_OPEN == pCall->nEnableAudio)
	{
		pCall->nEnableAudio = e_SIP_CALL_AUDIO_CLOSED;
		sipSoundClose((SipCall*)hCall);
	}

	// 终止Call对象，如果Stack中对象未销毁则强制删除
	if(pCall->nCallID > 0)
		CbSynSipCallLegTerminated(pCall->nCallID, FALSE);
			
	// RTP Session对象在此销毁
	if(NULL != pCall->pRtpSession)
	{
		CbrtpDestorySession(pCall->pRtpSession);
		pCall->pRtpSession = NULL;
	}

	// 销毁ContactList
	for(iter = pCall->lstContact.begin(); iter != pCall->lstContact.end(); iter++ )
	{
		if(NULL != *iter)
			CbSynSipCommonFreeResource(*iter);
	}
	pCall->lstContact.clear();

	// 在此销毁对象内数据结构
	CbSynSipCommonMutexDestory(pCall->pTsMutexLock);
	pCall->pTsMutexLock = NULL;
	CbSynSipCommonMutexDestory(pCall->pMutexLock);
	pCall->pMutexLock = NULL;

	
	/* +++ start +++ add by jince problem:DS-13429 释放invite消息*/
	if (NULL != pCall->InComInviteMsg)
	{
		CbSynSipMessageFree(pCall->InComInviteMsg);
		pCall->InComInviteMsg = NULL;
	}
	/* +++ end +++ */

	CbSipLogEx(INFO1, "Call: destruct call object ok(call=0x%x)\n",hCall);
	return 0;
}


//强制结束Call对象，Call本身的资源不会被销毁.
//1) 不会发送任何SIP消息，但是会触发“CallRelease”事件。
//2) 会检查当前Audio的情况，并进行关闭.
//3) 检查当前Call状态，并更新当前Call的状态。
void  SipCallTerminate(IN SynSipCallHandle hCall, IN ESipCallStateChgRs eReason)
{
	int		 result = 0;
	SipCall* pCall = (SipCall*)hCall;

	if(NULL==pCall || TRUE!=pCall->bInitialized)
		return;

	// 检查语音流标志，并关闭Audio Stream
	if(e_SIP_CALL_AUDIO_OPEN == pCall->nEnableAudio)
	{
		pCall->nEnableAudio = e_SIP_CALL_AUDIO_CLOSED;
		sipSoundClose((SipCall*)hCall);
	}

	CbSynSipCommonMutexLock(pCall->pMutexLock);
	{
		// 检查Stack中CID对象，并触发Release事件抛出
		if(pCall->nCallID > 0)
			CbSynSipCallLegTerminated(pCall->nCallID, TRUE);
		SipCallSetCurrState(hCall,e_SIP_CALL_STATE_UNUSABLE,eReason,FALSE);		
	}	
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);
	
	return;
}

// +++Start+++ modified by hunnad for autodialresult,2007.12.11
//正常结束当前的Call,将根据状态触发4xx, Cancel, Bye的消息被发送到对端
void  SipCallClose(IN	SynSipCallHandle		hCall,
				   IN	ESipCallStateChgRs		eReason, 
				   IN	BOOL					bChangeState,
				   IN	int						wDialResult,
				   IN	int						wFailReason,
				   IN   BOOL					bDialOut)
{
	int		 result = 0;
	SipCall* pCall = (SipCall*)hCall;
	int		 chID = -1;

	if(NULL==pCall || TRUE!=pCall->bInitialized)
		return;

	result = SipCallMgrFindCh(g_pSipCardMgr->hCallMgr, hCall, &chID);
	if(0 != result)
	{
		CbSipLogEx(ERR,"EC: not found chid in ProcessRecvRedirect(call=0x%x)\n",hCall);
		return;
	}

	if(e_SIP_CALL_AUDIO_OPEN == pCall->nEnableAudio)
	{
		pCall->nEnableAudio = e_SIP_CALL_AUDIO_CLOSED;
		sipSoundClose((SipCall*)hCall);
	}

	CbSynSipCommonMutexLock(pCall->pMutexLock);
	{
		if(e_SIP_CALL_STATE_PENDING == pCall->eState)
		{
			CbSynSipCommonMutexUnLock(pCall->pMutexLock);
			CbSipLogEx(WARN, "Call: call terminating(call=0x%x)\n",hCall);
			return;
		}

		//if(pCall->nDialogID > 0)	//marsked by netwolf,dialog不存在时也是可以结束呼叫的，比如只收到100trying
			CbSynSipMsgTerminatedCall(pCall->nCallID, pCall->nDialogID);

		
		if(TRUE == bChangeState)
		{
			if(TRUE == bDialOut)
				SipCbSetAutoDialResult(pCall->nAppCh, wDialResult, wFailReason);
			
			SipCallSetCurrState(hCall, e_SIP_CALL_STATE_PENDING, eReason, FALSE);
		}
	}
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);
	
	return;
}
// +++End+++ modified by hunnad for autodialresult,2007.12.11

//正常结束当前的Call,本函数不处理语音流
//1) 在呼叫结束时,如果使用了函数DetachChannelStepX函数,会导致Audio操作失败,所以在函数SipCallClose()基础上去掉Audio操作.
void  SipCallCloseNotProcessAC(IN SynSipCallHandle hCall)
{
	int			result = 0;
	SipCall*				pCall = (SipCall*)hCall;

	if(NULL==pCall || TRUE!=pCall->bInitialized)
		return;

	CbSynSipCommonMutexLock(pCall->pMutexLock);
	{
		//if(pCall->nDialogID > 0)	//marsked by netwolf,dialog不存在时也是可以结束呼叫的，比如只收到100trying
			CbSynSipMsgTerminatedCall(pCall->nCallID, pCall->nDialogID);
	}
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);
	
	return;
}

//+++start+++ added by xudong for sip truck,2013.03.18
int  SipCallMakeByRegId(IN	int	nCh,IN	int	nRegId,IN SynSipCallHandle	hCall,IN LPCSTR pFrom,IN LPCSTR pTo,IN char* pRouteAddr,IN void* pAppData,
				 IN	char* pNatAddr, IN ULONG dwNatPort,IN BOOL bPopStateEvent)
{
	int								i,result = 0;
	SynFormatMessage*				pInviteMsg = NULL;
	SipCall*						pCall = (SipCall*)hCall;
	int								dwRtpPort = -1;
	char							strFrom[MAX_SIPIP_ADDR_LENGTH] = {'\0'};
	char							strTo[MAX_SIPIP_ADDR_LENGTH] = {'\0'};
	int								dwCallID = -1;
	int								nBid = -1;
	unsigned long 					ulLocalSipUsedEthPort = -1;  //本地 SIP 端口号， 用于发送消息时找 socket
	LPCSTR							pLocalSipUsedEthIp = NULL;	//本地网卡IP，用于发送消息时找 socket
	char  							szLocalAddress[MAX_SIPIP_ADDR_LENGTH]; //本地地址 可以是MapIp(映射IP)  本地网卡IP (优先级递减)
	int								nCurRegId = 0;	
	SipChannel*						pChObj = NULL;
	char							szServerAddress[MAX_SIPIP_ADDR_LENGTH];
	StunAddress4 					g_stunServerAdd;
	NatType 						nreturn;
	bool 							preservePort = false;
	bool 							hairpin = false;
	StunAddress4 					stunServerAdd;
	char *							pIP = NULL;
	struct in_addr 					inaddr;
	struct _tagStunReturnAddr 		ss;
	int								nIntranet = 1;//是否在同一个网段
	
	//vector<PRegisterSipInfo>::iterator iter;
	map<int,PRegisterSipInfo>::iterator iter;
	PRegisterSipInfo pRegisterSipInfo = NULL;
	if(NULL==pCall || TRUE!=pCall->bInitialized)
		return -1;

	nBid = GetBoardId(nCh);
	// 1. Check Channel Numbet, Hold the Channel Object
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	iter = g_mpRegisterSipInfo.find(nRegId);
	if(iter == g_mpRegisterSipInfo.end())
	{
		CbSipLogEx(ERR, "LC: not found regisertId(%d)\n",nCh);
		return -1;
	}
	else
	{
		pRegisterSipInfo = (PRegisterSipInfo)iter->second;
	}
	strcpy(pCall->szRegUserName,pRegisterSipInfo->szRegUserName);
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, nCh, &pChObj);
	if(result!=0 || pChObj==NULL)
	{
		CbSipLogEx(ERR, "LC: channel(chid=%04d) is invalid in SipCallLegDialOut\n",nCh);
		return -1;
	}
	//nIntranet = JudgeStunIntranet(pTo);
	if (pRegisterSipInfo->nRegisterID >0 && pRegisterSipInfo->isUpdateRegister)
	{
		nCurRegId = pRegisterSipInfo->nRegisterID;
		strncpy(szServerAddress,pRegisterSipInfo->szRegServerAddress,MAX_SIPIP_ADDR_LENGTH);
	}
	else
	{ 

		nCurRegId = Cfg.SipCfg.IpCfg[nBid].nRegId;
		strncpy(szServerAddress,Cfg.SipCfg.IpCfg[nBid].szRegServerAddress,MAX_SIPIP_ADDR_LENGTH);

	}	

	CbSynSipCommonMutexLock(pCall->pMutexLock);
	{
		PCH_INFO pCh = &Board[pAppCh[nCh].nBId].pCh[pAppCh[nCh].nBCh];

		// 1. Check and Update "from/to/router" Filed
		if(nCurRegId > 0) //更新TO部分
		{
			// Check the Dial is IP-Address?
			if(TRUE == TransportISIpV4(pTo) || TRUE == CbIsIPv6(pTo)) //Todo:移到SynSIP中处理
			{
				CbSynSipCommonUpdateUriScheme(pTo, strTo);
			}
			else
			{
				CbSynSipCommonUpdateHostScheme(pTo, szServerAddress, strTo);
			}
		}
		else
		{
			CbSynSipCommonUpdateUriScheme(pTo, strTo);
		}

		CbSynSipCommonUpdateUriScheme(pFrom, strFrom); //更新FROM部分	

		// Check SIP URL format for all
		if(CbSynSipCommonCheckUrl(strFrom) != 0)
		{
			CbSynSipCommonMutexUnLock(pCall->pMutexLock);			
			CbSipLogEx(ERR, "Call: from is invalid in make call(call=0x%x)\n",hCall);
			return -1;
		}
		
		if(CbSynSipCommonCheckUrl(strTo) != 0)
		{
			CbSynSipCommonMutexUnLock(pCall->pMutexLock);	
			
			CbSipLogEx(ERR, "Call: to is invalid in make call(call=0x%x)\n",hCall);

			return -1;
		}
		
		CbSynSipCommonClrspace(pRouteAddr);
		

		// 2. Check Call's State, only IDLE and REDIRECTED is Allow
		switch(pCall->eState) 
		{
		case e_SIP_CALL_STATE_IDLE:
		case e_SIP_CALL_STATE_LOCK:
		case e_SIP_CALL_STATE_REDIRECTED:
			break;

		default:
			CbSynSipCommonMutexUnLock(pCall->pMutexLock);

			CbSipLogEx(ERR, "Call: state is error in make call(call=0x%x)\n",hCall);

			return -1;
		}

		//+++start+++ add by fangbo for DS-46898, 2016-06-23
		char toBuf[MAX_SIPIP_ADDR_LENGTH] = {0};
#if defined(SBC200) ||defined(SBC60) 
		if (1 == pCh->bInviteAddToContent)
		{
			//+++start+++ add by fangbo for DS-46898, 2016-06-23  To字段添加user=phone
			AddMatter(pCh->szSipInviteToContent, strTo, toBuf);
			//+++end+++ add by fangbo for DS-46898, 2016-06-23
			//////////////////////////
		}
#else
		if (1 == Cfg.SipCfg.nEnableInviteTo)
		{
			//+++start+++ add by fangbo for DS-46898, 2016-06-23  To字段添加user=phone
			AddMatter(Cfg.SipCfg.szAddInviteTobuf, strTo, toBuf);
			//+++end+++ add by fangbo for DS-46898, 2016-06-23
			//////////////////////////
		}
#endif
		else
			sprintf(toBuf, strTo);
		//+++end+++ add by fangbo for DS-46898, 2016-06-23

		if (CbIsIPv6(strTo))
		{
			strncpy(szLocalAddress, Cfg.SipCfg.szSipIPV6Array[pChObj->nIPId], MAX_SIPIP_ADDR_LENGTH);
			pLocalSipUsedEthIp = Cfg.SipCfg.szSipIPV6Array[pChObj->nIPId];
		}
		else
		{
			nIntranet = JudgeStunIntranet(strTo, Cfg.SipCfg.szSipIPArray[pChObj->nIPId], Cfg.SipCfg.szSubnetArray[pChObj->nIPId]);
			if(1 == Cfg.SipCfg.nEnableNatArray[pChObj->nIPId] && Cfg.SipCfg.szMapIPArray[pChObj->nIPId] != '\0' && (1 == Cfg.SipCfg.nAlwaysMapAddr || 0 == nIntranet))
			{
				strncpy(szLocalAddress, Cfg.SipCfg.szMapIPArray[pChObj->nIPId], MAX_SIPIP_ADDR_LENGTH);
			}
			else
			{
				strncpy(szLocalAddress, Cfg.SipCfg.szSipIPArray[pChObj->nIPId], MAX_SIPIP_ADDR_LENGTH);
			}
			pLocalSipUsedEthIp = Cfg.SipCfg.szSipIPArray[pChObj->nIPId];
		}
		if (pChObj->nSipTransportProtocol == 2)
		{
			ulLocalSipUsedEthPort = Cfg.SipCfg.dwSipTlsPort;
		}
		else
		{
			ulLocalSipUsedEthPort = Cfg.SipCfg.dwSipPortArray[pChObj->nPortId];
		}
		
		// 3. Build a INVITE Message
		if(pRegisterSipInfo != NULL)
		{
			result = CbSynSipMsgBuildInitialInvite(nCh,nBid,toBuf, strFrom, 
				pChObj->bIms ? pRegisterSipInfo->szOutBoundAddr : pRouteAddr, 
				pNatAddr, dwNatPort, pLocalSipUsedEthIp, ulLocalSipUsedEthPort, pChObj->nSipTransportProtocol, pCh->bEnableSipSessionExpires, &pInviteMsg);
		}
		if((0!=result) || (NULL==pInviteMsg))
		{
			CbSynSipCommonMutexUnLock(pCall->pMutexLock);			
			CbSipLogEx(ERR, "Call: build invite fail in make call(call=0x%x)\n",hCall);
			return result;
		}

		sprintf((char*)&szCallId[nCh], "%s@%s", pInviteMsg->call_id->number, pInviteMsg->call_id->host);

		/* 将整个invite消息寄存到PCall */
		CbSynSipMessageClone(pInviteMsg, &pCall->InComInviteMsg);
		if (pCall->InComInviteMsg == NULL)
		{
			CbSipLogEx(INFO1,"EC:Copy Invite Message Failed line %d.\n", __LINE__);
		}

		CbSipLogEx(INFO1, "SipCallMakeByRegId: chid=%04d, callid=%s clone OK!\n", nCh, szCallId[nCh]);

		/* +++ start +++ add by jince problem:OS-1827 */
		extern char *hName;
        extern char *hValue;
		if (hName != NULL && hValue != NULL)
		{
			CbSynSipMsgSetHeader(pInviteMsg,hName,hValue);
			free(hName);
			free(hValue);
			hName = NULL;
			hValue =NULL;
		}
		/* +++ end +++  */

#if defined(SBC200) ||defined(SBC60) 
		/* ++++ start +++++ add by jince 问题单号：DS-35175 */
		if (pCh->bEnableSipSessionExpires 
		&& (pCh->nSipSessionExpiresMin != 0)
		&& (pCh->nSipSessionExpires != 0))
		{
			char szSessExpire[512];
			memset(szSessExpire, 0, 512);
			sprintf(szSessExpire, "%d", pCh->nSipSessionExpires);
			CbSynSipMsgSetHeader(pInviteMsg, "Session-Expires", szSessExpire);

			memset(szSessExpire, 0, 512);
			sprintf(szSessExpire, "%d", pCh->nSipSessionExpiresMin);
			CbSynSipMsgSetHeader(pInviteMsg, "Min-SE", szSessExpire);

			//CbSynSipMsgSetHeader(pInviteMsg, "Supported", "timer");
		}
#else
		/* ++++ start +++++ add by jince 问题单号：DS-35175 */
		if (Cfg.SipCfg.bSipSessionExpiresEnable 
			&& (Cfg.SipCfg.nSipSessionExpiresMin != 0) 
			&& (Cfg.SipCfg.nSipSessionExpires != 0))
		{
			char szSessExpire[512];
			memset(szSessExpire, 0, 512);
			sprintf(szSessExpire, "%d", Cfg.SipCfg.nSipSessionExpires);
			CbSynSipMsgSetHeader(pInviteMsg, "Session-Expires", szSessExpire);

			memset(szSessExpire, 0, 512);
			sprintf(szSessExpire, "%d", Cfg.SipCfg.nSipSessionExpiresMin);
			CbSynSipMsgSetHeader(pInviteMsg, "Min-SE", szSessExpire);

			//CbSynSipMsgSetHeader(pInviteMsg, "Supported", "timer");
		}
#endif
		
		/* +++++ end ++++++ 2015.1.7 */
		// +++Start+++ modified by hunnad for support 100rel in INVITE(rfc3262)
		// 4. Add Supported Filed for INVITE Message
		// CbSynSipMsgSetSupported(pInviteMsg, g_pSupportedValue);
		// +++End+++ modified by hunnad for support 100rel in INVITE(rfc3262)


		// 6 Build a SDP Body for INVITE Message
		dwRtpPort = g_pSipCardMgr->pRTPPortRangeFor2561B[nBid]->GetPort(GetBChId(nCh));		//changed by netwolf for sc-5993

		if (pCh->pSipName != NULL && pCh->pSipValue != NULL)
		{
			if (!strncmp(pCh->pSipName,"to->username",sizeof(pCh->pSipName)))
			{
				CbSynSipMsgSetHeader(pInviteMsg,"to->username",pCh->pSipValue);
				//strcpy(pInviteMsg->to->url->username, pCh->pSipValue);
			}
			free(pCh->pSipName);
			free(pCh->pSipValue);
			pCh->pSipName = NULL;
			pCh->pSipValue = NULL;
		}
		//+++start+++ added by ykf for DS-51027 客户使用SBO要实现两个功能 2017.01.03	
		if (Cfg.SipCfg.nDealMedia == 0)
		{//不处理媒体流，让2个终端直接通信
			SynSipCallHandle pBindhCall;
			SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nBindCh, &pBindhCall);
			SipCall *pBindCall = (SipCall*)pBindhCall;
			if (pBindCall != NULL && pBindCall->pRemoteSDPInfo != NULL)
			{
				result = CbSynSipMsgSetAudioSDP(pInviteMsg,pBindCall->pRemoteSDPInfo);
				CbSynSipSDPFreeResource(pBindCall->pRemoteSDPInfo);
				pBindCall->pRemoteSDPInfo = NULL;
			}
			else
			{
				result = -1;
				CbSipLogEx(ERR, "Call: SipCallMakeByRegId pInIvtSdp not sdp in make call(call=0x%x)\n",hCall);
			}
		}
		//+++end+++ added by ykf for DS-51027
		else
		{
			result = CbSynSipMsgSetDefaultAudioSDP(nBid, pInviteMsg, szLocalAddress, dwRtpPort, pCall->bUseSrtpInOffer, pCall->nSrtpCryptoSize, pCall->srtpcrypto_generate, pLocalSipUsedEthIp, ulLocalSipUsedEthPort);
			pCall->nLocalSdpAudioPort = dwRtpPort;
		}
		if(0 != result)
		{
			CbSynSipCommonMutexUnLock(pCall->pMutexLock);
			CbSipLogEx(ERR, "Call: SipCallMakeByRegId add SDP fail in make call(call=0x%x)\n",hCall);
			return result;
		}
		
		/* +++ start +++ add by jince problem:OS-4474 */
        CbSynSipCommonMutexLock(pChObj->pChanLock);
		for (i = 0; i < pChObj->nInviteheadernum;i++)
		{
			CbSynSipMsgSetHeader(pInviteMsg,pChObj->stInviteheader[i].szInviteHeaderName,pChObj->stInviteheader[i].szInviteHeaderValue);
		}
		CbSynSipCommonMutexUnLock(pChObj->pChanLock);
		/* +++ end +++  */

		/*
		 *	Todo: pServiceRoute设置的其流程如下:
		 *		0. 服务器在register的2XX响应中携带Service-Route通知用户取得服务的路由.
		 *		1. 检查: 设置了注册能力;注册已成功;注册中收到的2XX带有路由表.
		 *		2. 检查: 第1步都成功后,会将数据写入到全局.
		 *		3. 问题: 在第3步还应检查当前这个port是否被其他程序占用,
		 *				同时需要对端口的释放进行工作
		 */


		// 7. Send the INVITE Message to Remote Address
		result = CbSynSipMsgSendInitialInvite(pInviteMsg, &dwCallID); 
		if((0 != result) || (1 > dwCallID))
		{
			CbSynSipCommonMutexUnLock(pCall->pMutexLock);
			CbSipLogEx(ERR, "Call: send invite fail in make call(call=0x%x)\n",hCall);
			return result;
		}
		
		// 8. Assign z for the Call Object
		pCall->nCallID = dwCallID;
		pCall->pAppBuf = pAppData;
		result = CbSynSipMsgSetCallAppHandle(pCall->nCallID, pAppData);
		if(0 != result)
		{
			CbSynSipCommonMutexUnLock(pCall->pMutexLock);
			CbSipLogEx(ERR, "CallObj:set apphandle fail in make call(call=0x%x)\n",hCall);
			return result;
		}
		//set ipid
		result = CbSynSipMsgSetCallParams(pCall->nCallID, pChObj->nIPId, pChObj->nPortId);
		if (0 != result)
		{
			CbSynSipCommonMutexUnLock(pCall->pMutexLock);
			CbSipLogEx(ERR, "CallObj:set ipid fail in make call(call=0x%x)\n", hCall);
			return result;
		}

//		CbSipLogEx(0,"ch[%d] send invite in A3, callid=[%d]\n",pCall->nAppCh,dwCallID);//for sipp test
		// 9. the "bPopStateEvent",if CallOut behind Event Process,not EventFilters
		if(bPopStateEvent)
		{
			pCall->eState = e_SIP_CALL_STATE_DIALING;
		}
		else
		{
			SipCallSetCurrState(hCall, e_SIP_CALL_STATE_DIALING, e_CALL_REASON_LOCAL_INVITING, FALSE);
		}
	}
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);

	CbSipLogEx(INFO3, "Call: make call ok(call=0x%x,%s=>%s)\n",hCall,pFrom,pTo);
	
	return 0;
}
//+++ end +++ added by xudong for sip truck,2013.03.18
extern void ConverUrlToIpaddr(char *pSrc,char *pDst, int includeusername);
extern void uri_unescape (char *string);

int  SipCallMake(IN	int	nCh,IN SynSipCallHandle	hCall,IN LPCSTR pFrom,IN LPCSTR pTo,IN char* pRouteAddr,IN void* pAppData,
				 IN	char* pNatAddr, IN ULONG dwNatPort, IN BOOL bPopStateEvent)
{
	int								i, result = 0;
	SynFormatMessage*				pInviteMsg = NULL;
	SipCall*						pCall = (SipCall*)hCall;
	int								dwRtpPort = -1;
	char							strFrom[MAX_SIPIP_ADDR_LENGTH] = {'\0'};
	char							strTo[MAX_SIPIP_ADDR_LENGTH] = {'\0'};
	int								dwCallID = -1;
	int								nBid = -1;
	unsigned long 					ulLocalSipUsedEthPort = -1;  //本地 SIP 端口号， 用于发送消息时找 socket
	char *							pLocalSipUsedEthIp = NULL;	//本地网卡IP，用于发送消息时找 socket
	char  							szLocalAddress[MAX_SIPIP_ADDR_LENGTH]; //本地地址 可以是MapIp(映射IP)  本地网卡IP (优先级递减)
	int								nCurRegId = 0;	
	SipChannel*						pChObj = NULL;
	char							szServerAddress[MAX_SIPIP_ADDR_LENGTH];
	StunAddress4 					g_stunServerAdd;
	NatType 						nreturn;
	bool 							preservePort = false;
	bool 							hairpin = false;
	StunAddress4 					stunServerAdd;
	char *							pIP = NULL;
	struct in_addr 					inaddr;
	struct _tagStunReturnAddr 		ss;
	int								nIntranet = 1;//是否在同一个网段
	
	if(NULL==pCall || TRUE!=pCall->bInitialized)
		return -1;
	PCH_INFO pCh = &Board[pAppCh[nCh].nBId].pCh[pAppCh[nCh].nBCh];
	nBid = GetBoardId(nCh);
	// 1. Check Channel Numbet, Hold the Channel Object
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, nCh, &pChObj);
	if(result!=0 || pChObj==NULL)
	{
		CbSipLogEx(ERR, "LC: channel(chid=%04d) is invalid in SipCallLegDialOut\n",nCh);
		return -1;
	}

	if (pChObj->SipChRegInfo.nChRegId > 0)
	{
		nCurRegId = pChObj->SipChRegInfo.nChRegId;
		strncpy(szServerAddress,pChObj->SipChRegInfo.szChServerAddress,MAX_SIPIP_ADDR_LENGTH);
	} 
	else
	{ 

		nCurRegId = Cfg.SipCfg.IpCfg[nBid].nRegId;
		strncpy(szServerAddress,Cfg.SipCfg.IpCfg[nBid].szRegServerAddress,MAX_SIPIP_ADDR_LENGTH);

	}	
	char szMyTo[1024] = "";
	char szMyFrom[512] = "";
	char szRTo[512] = "";
	char szRFromHost[512] = "";
	char szRToUserName[512] = "";
	char szReplaces[512] = "";
	char szReferedby[512] = "";
	char szXsipXAuthidentity[512] = "";
	char szREFERENCES[512] = "";
	char *pRplace = NULL;
	char *pTmp = NULL;
	char *pTmp1 = NULL;
	char *pIppbx = NULL;

	//printf("SipCallMake %s\n",szMyTo);
	char stemp[1024] = {0};
	sprintf(stemp, "%s", pFrom);
	strcpy(szMyFrom, (LPCSTR)strlwr(stemp));   //小写
	sprintf(stemp, "%s", pTo);
	strcpy(szMyTo, (LPCSTR)strlwr(stemp));

	//to
	if ((strstr(szMyTo, "sip:")!= NULL) || (strstr(szMyTo, "sips:")!= NULL))
	{
		pTmp = strstr(szMyTo, ":");
		pTmp1 = strstr(szMyTo, ";");
		if (pTmp != NULL && pTmp1 != NULL)
		{
			strncpy(szRTo, pTmp+1, pTmp1-(pTmp+1));
		}

		//如果是带ippbx的强制去掉ippbx
		pIppbx = strstr(szRTo, "ippbx");
		if (pIppbx != NULL)
		{
			pTmp = strstr(szMyTo, ":");
			pTmp1 = strstr(szMyTo, "@");
			if (pTmp != NULL && pTmp1 != NULL)
			{
				strncpy(szRToUserName, pTmp+1, pTmp1-(pTmp+1));
				sprintf(szRTo, "%s@%s", szRToUserName, pIppbx+6);
			}
		}	
	}  
	//printf("szTo %s, szMyTo: %s\n", szRTo, szMyTo);
	pRplace = strstr(szMyTo, "replaces=");
	if (pRplace != NULL)
	{
		//replace
		pTmp = strstr(pRplace, "&");
		if (pTmp != NULL)
		{
			strncpy(szReplaces, pRplace+9, pTmp-(pRplace+9));
		}
		else
		{
			pTmp = strstr(pRplace, ">");
			if (pTmp != NULL)
			{
				strncpy(szReplaces, pRplace+9, pTmp-(pRplace+9));
			}
		}

		//X-sipX-Authidentity
		pTmp = strstr(szMyTo, "x-sipx-authidentity=");
		if (pTmp != NULL)
		{
			pTmp1 = strstr(pTmp, "&");
			if (pTmp1 != NULL)
			{
				strncpy(szXsipXAuthidentity, pTmp+20, pTmp1-(pTmp+20));
			}
			else
			{
				pTmp1 = strstr(pTmp, ">");
				if (pTmp1 != NULL)
				{
					strncpy(szXsipXAuthidentity, pTmp+20, pTmp1-(pTmp+20));
				}
			}
		}

		//X-sipX-Authidentity
		pTmp = strstr(szMyTo, "references=");
		if (pTmp != NULL)
		{
			pTmp1 = strstr(pTmp, "&");
			if (pTmp1 != NULL)
			{
				strncpy(szREFERENCES, pTmp+11, pTmp1-(pTmp+11));
			}
			else
			{
				pTmp1 = strstr(pTmp, ">");
				if (pTmp1 != NULL)
				{
					strncpy(szREFERENCES, pTmp+11, pTmp1-(pTmp+11));
				}
			}
		}

		//Referred-By
		pTmp = strstr(szMyTo, "referred-by=");
		if (pTmp != NULL)
		{
			strcpy(szReferedby, pTmp+12);
		}
	}

	if (CbIsIPv6(pNatAddr))
	{
		strncpy(szLocalAddress, Cfg.SipCfg.szSipIPV6Array[pChObj->nIPId], MAX_SIPIP_ADDR_LENGTH);
		pLocalSipUsedEthIp = Cfg.SipCfg.szSipIPV6Array[pChObj->nIPId];
	}
	else
	{
		nIntranet = JudgeStunIntranet(strTo, Cfg.SipCfg.szSipIPArray[pChObj->nIPId], Cfg.SipCfg.szSubnetArray[pChObj->nIPId]);
		if(1 == Cfg.SipCfg.nEnableNatArray[pChObj->nIPId] && Cfg.SipCfg.szMapIPArray[pChObj->nIPId] != '\0' && (1 == Cfg.SipCfg.nAlwaysMapAddr || 0 == nIntranet))
		{
			strncpy(szLocalAddress, Cfg.SipCfg.szMapIPArray[pChObj->nIPId], MAX_SIPIP_ADDR_LENGTH);
		}
		else
		{
			strncpy(szLocalAddress, Cfg.SipCfg.szSipIPArray[pChObj->nIPId], MAX_SIPIP_ADDR_LENGTH);
		}
		pLocalSipUsedEthIp = Cfg.SipCfg.szSipIPArray[pChObj->nIPId];
	}		
	if (pChObj->nSipTransportProtocol == 2)
	{
		ulLocalSipUsedEthPort = Cfg.SipCfg.dwSipTlsPort;
	}
	else
	{
		ulLocalSipUsedEthPort = Cfg.SipCfg.dwSipPortArray[pChObj->nPortId];
	}

	CbSynSipCommonMutexLock(pCall->pMutexLock);

	if (strlen(szRTo) > 0)
	{
		// 1. Check and Update "from/to/router" Filed
		if(nCurRegId > 0) //更新TO部分
		{
			// Check the Dial is IP-Address?
			if(TRUE == TransportISIpV4(pTo) || TRUE == CbIsIPv6(pTo)) //Todo:移到SynSIP中处理
			{
				CbSynSipCommonUpdateUriScheme(szRTo, strTo);
			}
			else
			{
				CbSynSipCommonUpdateHostScheme(szRTo, szServerAddress, strTo);
			}
		}
		else
		{
			CbSynSipCommonUpdateUriScheme(szRTo, strTo);
		}
	}
	else
	{
		// 1. Check and Update "from/to/router" Filed
		if(nCurRegId > 0) //更新TO部分
		{
			// Check the Dial is IP-Address?
			if(TRUE == TransportISIpV4(pTo)  || TRUE == CbIsIPv6(pTo)) //Todo:移到SynSIP中处理
			{
				CbSynSipCommonUpdateUriScheme(pTo, strTo);
			}
			else
			{
				CbSynSipCommonUpdateHostScheme(pTo, szServerAddress, strTo);
			}
		}
		else
		{
			CbSynSipCommonUpdateUriScheme(pTo, strTo);
		}
	}


	CbSynSipCommonUpdateUriScheme(pFrom, strFrom); //更新FROM部分	

	// Check SIP URL format for all
	if(CbSynSipCommonCheckUrl(strFrom) != 0)
	{
		CbSynSipCommonMutexUnLock(pCall->pMutexLock);			
		CbSipLogEx(ERR, "Call: from is invalid in make call(call=0x%x)\n",hCall);
		return -1;
	}
	
	if(CbSynSipCommonCheckUrl(strTo) != 0)
	{
		CbSynSipCommonMutexUnLock(pCall->pMutexLock);	
		CbSipLogEx(ERR, "Call: to is invalid in make call(call=0x%x)\n",hCall);
		return -1;
	}
	CbSynSipCommonClrspace(pRouteAddr);
	

	// 2. Check Call's State, only IDLE and REDIRECTED is Allow
	switch(pCall->eState) 
	{
	case e_SIP_CALL_STATE_IDLE:
	case e_SIP_CALL_STATE_LOCK:
	case e_SIP_CALL_STATE_REDIRECTED:
		break;

	default:
		CbSynSipCommonMutexUnLock(pCall->pMutexLock);

		CbSipLogEx(ERR, "Call: state is error in make call(call=0x%x)\n",hCall);

		return -1;
	}

	//+++start+++ add by fangbo for DS-46898, 2016-06-23
	char toBuf[MAX_SIPIP_ADDR_LENGTH] = {0};
#if defined(SBC200) ||defined(SBC60) 
	if (1 == pCh->bInviteAddToContent)
	{
		//+++start+++ add by fangbo for DS-46898, 2016-06-23  To字段添加user=phone
		AddMatter(pCh->szSipInviteToContent, strTo, toBuf);
		//+++end+++ add by fangbo for DS-46898, 2016-06-23
		//////////////////////////
	}
#else
	if (1 == Cfg.SipCfg.nEnableInviteTo)
	{
		//+++start+++ add by fangbo for DS-46898, 2016-06-23  To字段添加user=phone
		AddMatter(Cfg.SipCfg.szAddInviteTobuf, strTo, toBuf);
		//+++end+++ add by fangbo for DS-46898, 2016-06-23
		//////////////////////////
	}
#endif
	else
		sprintf(toBuf, strTo);
	//+++end+++ add by fangbo for DS-46898, 2016-06-23
	
	// 3. Build a INVITE Message
	result = CbSynSipMsgBuildInitialInvite(nCh,nBid,toBuf, strFrom, pChObj->bIms?pChObj->szOutBoundIP:pRouteAddr, pNatAddr, dwNatPort,
				pLocalSipUsedEthIp, ulLocalSipUsedEthPort, pChObj->nSipTransportProtocol, pCh->bEnableSipSessionExpires, &pInviteMsg);
	if((0!=result) || (NULL==pInviteMsg))
	{
		CbSynSipCommonMutexUnLock(pCall->pMutexLock);			
		CbSipLogEx(ERR, "Call: build invite fail in make call(call=0x%x)\n",hCall);
		return result;
	}

	sprintf((char*)&szCallId[nCh],"%s@%s",pInviteMsg->call_id->number,pInviteMsg->call_id->host);
	
	CbSipLogEx(INFO1, "SipCallMake: chid=%04d, callid=%s\n", nCh, szCallId[nCh]);
	
	/* +++ start +++ add by jince problem:OS-1827 */
	extern char *hName;
    extern char *hValue;
	if (hName != NULL && hValue != NULL)
	{
		CbSynSipMsgSetHeader(pInviteMsg,hName,hValue);
		free(hName);
		free(hValue);
		hName = NULL;
		hValue =NULL;
	}
	/* +++ end +++  */
	if (strlen(szReferedby) > 0)
	{
		CbSynSipMsgSetHeader(pInviteMsg,"Referred-By",szReferedby);
	}
	
	if (strlen(szReplaces) > 0)
	{
		uri_unescape(szReplaces);
		CbSynSipMsgSetHeader(pInviteMsg,"Replaces",szReplaces);
	}

	if (strlen(szXsipXAuthidentity) > 0)
	{
		uri_unescape(szXsipXAuthidentity);
		CbSynSipMsgSetHeader(pInviteMsg,"X-sipX-Authidentity",szXsipXAuthidentity);
	}

	if (strlen(szREFERENCES) > 0)
	{
		uri_unescape(szREFERENCES);
		CbSynSipMsgSetHeader(pInviteMsg,"REFERENCES",szREFERENCES);
	}

#if defined(SBC200) ||defined(SBC60) 
	if (pCh->bEnableSipSessionExpires 
		&& (pCh->nSipSessionExpiresMin != 0)
		&& (pCh->nSipSessionExpires != 0))
	{
		char szSessExpire[512];
		memset(szSessExpire, 0, 512);
		sprintf(szSessExpire, "%d", pCh->nSipSessionExpires);
		CbSynSipMsgSetHeader(pInviteMsg, "Session-Expires", szSessExpire);

		memset(szSessExpire, 0, 512);
		sprintf(szSessExpire, "%d", pCh->nSipSessionExpiresMin);
		CbSynSipMsgSetHeader(pInviteMsg, "Min-SE", szSessExpire);

			//CbSynSipMsgSetHeader(pInviteMsg, "Supported", "timer");
	}
#else
	if(Cfg.SipCfg.bSipSessionExpiresEnable 
		&& (Cfg.SipCfg.nSipSessionExpiresMin != 0) 
		&& (Cfg.SipCfg.nSipSessionExpires != 0))
	{
		char szSessExpire[512];
		memset(szSessExpire,0,512);
		sprintf(szSessExpire,"%d",Cfg.SipCfg.nSipSessionExpires);
		CbSynSipMsgSetHeader(pInviteMsg,"Session-Expires",szSessExpire);

		memset(szSessExpire,0,512);
		sprintf(szSessExpire,"%d",Cfg.SipCfg.nSipSessionExpiresMin);
		CbSynSipMsgSetHeader(pInviteMsg,"Min-SE",szSessExpire);

		//CbSynSipMsgSetHeader(pInviteMsg,"Supported","timer");
	}
#endif
	/* 将整个invite消息寄存到PCall */
	CbSynSipMessageClone(pInviteMsg, &pCall->InComInviteMsg);
	if (pCall->InComInviteMsg == NULL)
	{
		CbSipLogEx(INFO1,"EC:Copy Invite Message Failed line %d.\n", __LINE__);
	}
	else
	{
		CbSipLogEx(INFO1,"EC:Copy Invite Message OK line %d.\n", __LINE__);
	}
	/* +++++ end ++++++ 2015.1.7 */
	// +++Start+++ modified by hunnad for support 100rel in INVITE(rfc3262)
	// 4. Add Supported Filed for INVITE Message
	// CbSynSipMsgSetSupported(pInviteMsg, g_pSupportedValue);
	// +++End+++ modified by hunnad for support 100rel in INVITE(rfc3262)


	// 6 Build a SDP Body for INVITE Message
	//changed by netwolf for sc-5993
	//dwRtpPort = g_pSipCardMgr->pRTPPortRangeFor32A->GetPort(nCh);
	dwRtpPort = g_pSipCardMgr->pRTPPortRangeFor2561B[nBid]->GetPort(GetBChId(nCh));
		
	/*
	 *	Todo: pServiceRoute设置的其流程如下:
	 *		0. 服务器在register的2XX响应中携带Service-Route通知用户取得服务的路由.
	 *		1. 检查: 设置了注册能力;注册已成功;注册中收到的2XX带有路由表.
	 *		2. 检查: 第1步都成功后,会将数据写入到全局.
	 *		3. 问题: 在第3步还应检查当前这个port是否被其他程序占用,
	 *				同时需要对端口的释放进行工作
	 */
	if (pCh->pSipName != NULL && pCh->pSipValue != NULL)
	{
		if (!strncmp(pCh->pSipName,"to->username",sizeof(pCh->pSipName)))
		{
			CbSynSipMsgSetHeader(pInviteMsg,"to->username",pCh->pSipValue);
			//strcpy(pInviteMsg->to->url->username, pCh->pSipValue);
		}
		free(pCh->pSipName);
		free(pCh->pSipValue);
		pCh->pSipName = NULL;
		pCh->pSipValue = NULL;
	}

	//+++start+++ added by ykf for DS-51027 客户使用SBO要实现两个功能 2017.01.03	
	if (Cfg.SipCfg.nDealMedia == 0)
	{//不处理媒体流，让2个终端直接通信
		SynSipCallHandle pBindhCall;
		SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nBindCh, &pBindhCall);
		SipCall *pBindCall = (SipCall*)pBindhCall;
		if (pBindCall != NULL && pBindCall->pRemoteSDPInfo != NULL)
		{
			result = CbSynSipMsgSetAudioSDP(pInviteMsg,pBindCall->pRemoteSDPInfo);
			CbSynSipSDPFreeResource(pBindCall->pRemoteSDPInfo);
			pBindCall->pRemoteSDPInfo = NULL;
		}
		else
		{
			result = -1;
			CbSipLogEx(ERR, "Call:SipCallMake pInIvtSdp not sdp in make call(call=0x%x)\n",hCall);
		}
	}
	//+++end+++ added by ykf for DS-51027
	else
	{
#ifdef SBO2000_MO
		result = CbSynSipMsgSetDefaultAudioSDPforSBO2000(nBid, pInviteMsg, szLocalAddress, pCh->szDstTrunkIp, dwRtpPort); 
#else
		result = CbSynSipMsgSetDefaultAudioSDP(nBid, pInviteMsg, szLocalAddress, dwRtpPort, pCall->bUseSrtpInOffer, pCall->nSrtpCryptoSize, pCall->srtpcrypto_generate, pLocalSipUsedEthIp, ulLocalSipUsedEthPort);
#endif	
		pCall->nLocalSdpAudioPort = dwRtpPort;
	}
	if(0 != result)
	{
		CbSynSipCommonMutexUnLock(pCall->pMutexLock);
		CbSipLogEx(ERR, "Call:SipCallMake add SDP fail in make call(call=0x%x)\n",hCall);
		CbSynSipMessageFree(pInviteMsg);
		pInviteMsg = NULL;
		return result;
	}
			
    /* +++ start +++ add by jince problem:OS-4474 */
    CbSynSipCommonMutexLock(pChObj->pChanLock);
	for (i = 0; i < pChObj->nInviteheadernum;i++)
	{
		CbSynSipMsgSetHeader(pInviteMsg,pChObj->stInviteheader[i].szInviteHeaderName,pChObj->stInviteheader[i].szInviteHeaderValue);
	}
	CbSynSipCommonMutexUnLock(pChObj->pChanLock);
	/* +++ end +++  */

#ifdef SBO2000_MO
	if (strlen(pCh->szDstTrunkIp) > 0)
	{
		CbSynSipMsgSetHeader(pInviteMsg, "sbo2000dsttrunkip", pCh->szDstTrunkIp);
	}
#endif

	// 7. Send the INVITE Message to Remote Address
	result = CbSynSipMsgSendInitialInvite(pInviteMsg, &dwCallID); 
	if((0 != result) || (1 > dwCallID))
	{
		CbSynSipCommonMutexUnLock(pCall->pMutexLock);
		CbSipLogEx(ERR, "Call: send invite fail in make call(call=0x%x)\n",hCall);
		return result;
	}
	
	// 8. Assign z for the Call Object
	pCall->nCallID = dwCallID;
	pCall->pAppBuf = pAppData;
	result = CbSynSipMsgSetCallAppHandle(pCall->nCallID, pAppData);
	if(0 != result)
	{
		CbSynSipCommonMutexUnLock(pCall->pMutexLock);
		CbSipLogEx(ERR, "CallObj:set apphandle fail in make call(call=0x%x)\n",hCall);
		return result;
	}
	//set ipid
	result = CbSynSipMsgSetCallParams(pCall->nCallID, pChObj->nIPId, pChObj->nPortId);
	if (0 != result)
	{
		CbSynSipCommonMutexUnLock(pCall->pMutexLock);
		CbSipLogEx(ERR, "CallObj:set ipid fail in make call(call=0x%x)\n", hCall);
		return result;
	}
//		CbSipLogEx(0,"ch[%d] send invite in A3, callid=[%d]\n",pCall->nAppCh,dwCallID);//for sipp test
	// 9. the "bPopStateEvent",if CallOut behind Event Process,not EventFilters
	if(bPopStateEvent)
	{
		pCall->eState = e_SIP_CALL_STATE_DIALING;
	}
	else
	{
		SipCallSetCurrState(hCall, e_SIP_CALL_STATE_DIALING, e_CALL_REASON_LOCAL_INVITING, FALSE);
	}

	CbSynSipCommonMutexUnLock(pCall->pMutexLock);

	CbSipLogEx(INFO3, "Call: make call ok(call=0x%x,%s=>%s)\n",hCall,pFrom,pTo);
	
	return 0;
}

//发送一个带外方式的DTMF消息包
int	SipCallSendOutboundDtmf(IN SynSipCallHandle hCall, IN int nDtChar)
{
	int		result = 0;
	SipCall*			pCall = (SipCall*)hCall;
	char				szDtmfBody[MAX_SIPIP_ADDR_LENGTH] = {'\0'};
	SynFormatMessage*	pInfoMsg = NULL;
	BOOL				bValidValue = FALSE;

	if(NULL==pCall || TRUE!=pCall->bInitialized)
	{
		CbSipLogEx(ERR, "Call: Call Not Find or Not Init\n");
		return -1;
	}

    // Check DTMF code 
    if(nDtChar < 0 || nDtChar > 128)
    {
		CbSipLogEx(ERR, "Call: invalid dtmf char(call=0x%x,dtmf=%c)\n",hCall,nDtChar);
        return -1;
    }
	
	CbSynSipCommonMutexLock(pCall->pMutexLock);
	{
		result = CbSynSipMsgBuildInfoInCall(pCall->nDialogID, &pInfoMsg);
		if(0 != result)
		{
			CbSynSipCommonMutexUnLock(pCall->pMutexLock);
			//CbSipLogEx(ERR, "Call: build info message fail(call=0x%x)\n",hCall);
			return result;
		}
		else
		{
			snprintf(szDtmfBody, MAX_SIPIP_ADDR_LENGTH-1, "Signal=%c\r\nDuration=80\r\n",nDtChar);
			
			CbSynSipMsgSetContentType(pInfoMsg,  "application/dtmf-relay");
			
			CbSynSipMsgSetMsgBody(pInfoMsg, szDtmfBody, strlen(szDtmfBody));
			
			result = CbSynSipMsgSendRequestInCall(pCall->nDialogID, pInfoMsg);
			if(0 != result)
			{
				CbSipLogEx(ERR, "Call: send info message fail(call=0x%x)\n",hCall);
			}
			
		}
	}
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);

	CbSipLogEx(INFO1, "Call: send outbound dtmf ok(call=0x%x,dtmf=%d)\n",hCall,nDtChar);
	return result;
}


//进行呼叫转移
int	SipCallTransfer(IN SynSipCallHandle hCall, IN LPCSTR pszReferTo)
{
	SipCall*			pCall = (SipCall*)hCall;
	SynFormatMessage*	pReferMsg = NULL;
	int		result = 0;
	char				strRefer[MAX_SIPIP_ADDR_LENGTH] = {'\0'};	
	int					nBid = -1;
	int					nCurRegId = 0;
	SipChannel*			pChObj = NULL;
	char				szServerAddress[MAX_SIPIP_ADDR_LENGTH];

	if(NULL==pCall || TRUE!=pCall->bInitialized)
		return -1;

	if(NULL == pszReferTo)
	{
		CbSipLogEx(ERR, "Call: paramer is null in SipCallTransfer\n");
        return -1;
	}

	if (!ValidateAppCh(pCall->nAppCh))
	{
		wErrorCode = C_ERROR_INVALID_APPCH;
		wsprintf(szSsmErrMsg, "Get the invalid appch!/n");		
		return -1;
	}
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}

	nBid = GetBoardId(pCall->nAppCh);
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCall->nAppCh, &pChObj);
	if(result!=0 || pChObj==NULL)
	{
		CbSipLogEx(ERR, "LC: channel(chid=%04d) is invalid in SipCallLegDialOut\n",pCall->nAppCh);
		return -1;
	}

	if (pChObj->SipChRegInfo.nChRegId > 0)
	{
		nCurRegId = pChObj->SipChRegInfo.nChRegId;
		strncpy(szServerAddress,pChObj->SipChRegInfo.szChServerAddress,MAX_SIPIP_ADDR_LENGTH);
	}
	//+++start+++ added by xudong for call redirect,2013.03.28
	else if (pChObj->SipChRegInfo.nChRegId == -2)
	{
		nCurRegId = 1;
		strncpy(szServerAddress,pChObj->SipChRegInfo.szChServerAddress,MAX_SIPIP_ADDR_LENGTH);
	}
	//+++ end +++ added by xudong for call redirect,2013.03.28
	else
	{ 
		nCurRegId = Cfg.SipCfg.IpCfg[nBid].nRegId;
		strncpy(szServerAddress,Cfg.SipCfg.IpCfg[nBid].szRegServerAddress,MAX_SIPIP_ADDR_LENGTH);
	
	}

	if(nCurRegId > 0) //检查Refer部分
	{
		//Check the Dial is IP-Address?
		if(TRUE == TransportISIpV4(pszReferTo) || TRUE == CbIsIPv6(pszReferTo)) // Todo:移到SynSIP中处理
			CbSynSipCommonUpdateUriScheme(pszReferTo, strRefer);
		else
		{
			CbSynSipCommonUpdateHostScheme(pszReferTo, szServerAddress, strRefer);
		}
	}
	else
	{
		CbSynSipCommonUpdateUriScheme(pszReferTo, strRefer);
	}
	
	result = CbSynSipCommonCheckUrl(strRefer);
	if(0 != result)
	{
		CbSipLogEx(ERR, "Call: param is invalid in SipCallTransfer(call=0x%x)\n",hCall);
		return -1;
	}

	CbSynSipCommonMutexLock(pCall->pMutexLock);
	{
		if(pCall->eState != e_SIP_CALL_STATE_CONNECTED)
		{
			CbSynSipCommonMutexUnLock(pCall->pMutexLock);
			
			CbSipLogEx(ERR, "Call: forbidden state(call=0x%x)\n",hCall);
			return -1;
		}

		result = CbSynSipMsgBuildReferInCall(pCall->nDialogID, strRefer, &pReferMsg);
		if(0 != result)
		{
			CbSynSipCommonMutexUnLock(pCall->pMutexLock);
			
			CbSipLogEx(ERR, "Call: build refer message fail(call=0x%x)\n",hCall);
			return -1;
		}
		else
		{
			result = CbSynSipMsgSendRequestInCall(pCall->nDialogID, pReferMsg);
			if(0 != result)
			{
				CbSynSipCommonMutexUnLock(pCall->pMutexLock);

				CbSipLogEx(ERR, "Call: send refer message fail(call=0x%x)\n",hCall);
				return -1;
			}
		}
	}
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);
	
	return 0;
}


/*add by qiweiguang for sc-2411*/
//发送一个OPTIONS消息
int	SipCallSendOptions(IN SynSipCallHandle hCall)
{
	SipCall*			pCall = (SipCall*)hCall;
	SynFormatMessage*	pReferMsg = NULL;
	int		result = 0;
	int					nBid = -1;
	SipChannel*			pChObj = NULL;
	ESipChState			eCurrentState;

	if(NULL==pCall || TRUE!=pCall->bInitialized)
		return -1;
	if (!ValidateAppCh(pCall->nAppCh))
	{
		wErrorCode = C_ERROR_INVALID_APPCH;
		wsprintf(szSsmErrMsg, "Get the invalid appch!/n");		
		return -1;
	}
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
//根据一个呼叫里的逻辑通道号，找到对应的通道信息
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCall->nAppCh, &pChObj);
	if(result!=0 || pChObj==NULL)
	{
		CbSipLogEx(ERR, "LC: channel(chid=%04d) is invalid in SipCallSendOptions\n",pCall->nAppCh);
		return -1;
	}
	eCurrentState = SipChGetCurrentState(pChObj, FALSE);
	switch(eCurrentState)
	{
	case e_SIP_CHANNEL_USED:
		break;
	default:
		CbSipLogEx(ERR, "LC: forbidden in SipCallSendOptions(chid=%04d,state=%d)\n",
			pCall->nAppCh,eCurrentState);			
		return -1;
	}

	CbSynSipCommonMutexLock(pCall->pMutexLock);
	{
		if(pCall->eState != e_SIP_CALL_STATE_CONNECTED)
		{
			CbSynSipCommonMutexUnLock(pCall->pMutexLock);
			
			CbSipLogEx(ERR, "Call: forbidden state(call=0x%x)\n",hCall);
			return -1;
		}

		result = CbSynSipMsgBuildOptionsInCall(pCall->nDialogID, &pReferMsg);
		if(0 != result)
		{
			CbSynSipCommonMutexUnLock(pCall->pMutexLock);
			
			CbSipLogEx(ERR, "Call: build options message fail(call=0x%x)\n",hCall);
			return -1;
		}
		else
		{
			result = CbSynSipMsgSendRequestInCall(pCall->nDialogID, pReferMsg);
			if(0 != result)
			{
				CbSynSipCommonMutexUnLock(pCall->pMutexLock);

				CbSipLogEx(ERR, "Call: send options message fail(call=0x%x)\n",hCall);
				return -1;
			}
		}
	}
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);
	
	return 0;
}
/*add end*/
//+++start+++ added by xudong for DS-3685
int SipCallCheckRtpTimeOut(IN SipCall *pCall, IN DWORD dwMaxInterval)
{
	int result = 0;
	int nBid = GetBoardId(pCall->nAppCh);
	PCH_INFO pCh;
#ifdef OCT_LINUX
	result = CbrtpDataCheckTimeOut(pCall->pRtpSession, pCall->nAppCh, dwMaxInterval);
#else
	pCh= &Board[pAppCh[pCall->nAppCh].nBId].pCh[pAppCh[pCall->nAppCh].nBCh];
	ESynCardType eCardType = UNKNOWN_CARD_TYPE;
	eCardType = SIPGetBoardType(nBid);
	switch(eCardType)
	{
	case SHN_32A_SIP:
		result = CbrtpDataCheckTimeOut(pCall->pRtpSession, pCall->nAppCh, dwMaxInterval);
		break;
	case SHN_240B_SIP:
		result = CbM537CheckRtpDataTimeOut(nBid, pCh->nBCh, dwMaxInterval);
	    break;
	default:
	    break;
	}
#endif
	return result;
}
//+++ end +++ added by xudong for DS-3685
//接受呼入请求
//1) 执行正确,返回正确并将状态迁移到Acceped状态.
//2) 执行失败,返回失败并将状态迁移到Terminated状态.
int	SipCallAccept(IN SynSipCallHandle hCall, IN char* pNatContactAddr, IN ULONG pNatContactPort, char *szCallerID)
{
	int								result = 0;
	SipCall*						pCall = (SipCall*)hCall;
	int								dwRtpPort = -1;
	SynFormatMessage*				p2XXResp = NULL;
	int								nBid = -1;
	struct _tagStunReturnAddr 		ss;
	StunAddress4 					g_stunServerAdd;
	NatType 						nreturn;
	bool 							preservePort = false;
	bool 							hairpin = false;
	StunAddress4 					stunServerAdd;
	SipChannel*						pChObj = NULL;
	char *							pIP = NULL;
	struct in_addr 					inaddr;
	int 							nIntranet = 1;
	unsigned long 					ulLocalSipUsedEthPort = -1;  //本地 SIP 端口号， 用于发送消息时找 socket
	LPCSTR							pLocalSipUsedEthIp = NULL;	//本地网卡IP，用于发送消息时找 socket
	char  							szLocalAddress[MAX_SIPIP_ADDR_LENGTH]; //本地地址 可以是MapIp(映射IP)  本地网卡IP (优先级递减)
	/* ++++ start +++++ add by jince 问题单号：DS-35175 */
	SynFormatStrHeader*				pstSessionExpires;
	/* +++++ end ++++++ 2015.1.7 */
	UCHAR							enc_flag = 0;
	UCHAR							enc11_value = 0;
	PCH_INFO 						pCh = &Board[pAppCh[pCall->nAppCh].nBId].pCh[pAppCh[pCall->nAppCh].nBCh];

	if(NULL==pCall || TRUE!=pCall->bInitialized)
		return -1;

	if (!ValidateAppCh(pCall->nAppCh))
	{
		wErrorCode = C_ERROR_INVALID_APPCH;
		wsprintf(szSsmErrMsg, "Get the invalid appch!/n");	
		CbSipLogEx(ERR, "Get the invalid appch\n");
		return -1;
	}
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCall->nAppCh, &pChObj);
	if(result!=0 || pChObj==NULL)
	{
		CbSipLogEx(ERR, "LC: channel(chid=%04d) is invalid in SipCallLegDialOut\n",pCall->nAppCh);
		return -1;
	}
	nBid = GetBoardId(pCall->nAppCh);
	
	CbSynSipCommonMutexLock(pCall->pMutexLock);
	if(pCall->nTransactionID < 0)
	{
		CbSipLogEx(ERR, "Call: tid is invalid in SipCallAccept\n");			
		goto ACCEPTCALLERR;
	}
	
	if(pCall->eDirection != e_SIP_DIRECTION_INCOMING)  
	{
		CbSipLogEx(ERR, "Call: forbidden in SipCallAccept(call=0x%x)\n", hCall);
		goto ACCEPTCALLERR;
	}
	
	if((pCall->eState != e_SIP_CALL_STATE_RINGING) && (pCall->eState != e_SIP_CALL_STATE_IDLE))
	{
		CbSipLogEx(ERR, "Call: forbidden state in SipCallAccept(call=0x%x)\n", hCall);
		goto ACCEPTCALLERR;
	}
	if(CbSynSipMsgBuildResp4Call(pCall->nTransactionID, 200, pNatContactAddr, pNatContactPort, &p2XXResp) != 0)
	{
		if(p2XXResp!=NULL) 
		{
			CbSynSipMsgFree(p2XXResp);
			p2XXResp = NULL;
		}
		CbSipLogEx(ERR,  "Call: build 200 fail in SipCallAccept(call=0x%x)\n", hCall);			
		goto ACCEPTCALLERR2;
	}

	// replace修改contact
	if (szCallerID != NULL)
	{
		result = CbSynSipMsgDeleteContact(p2XXResp);
		if (0 != result)
		{
			CbSipLogEx(ERR, "EC: send 200 delete contact fail\n");
		}
		else
		{
			char szNewContact[512] = "";
			sprintf(szNewContact, "<sip:%s@%s:%d>", szCallerID, pNatContactAddr, pNatContactPort);

			result = CbSynSipMsgSetContact(p2XXResp, szNewContact);
			if (0 != result)
			{
				CbSipLogEx(ERR, "EC: send 200 set contact fail\n");
			}
		}
	}

#if defined(SBC200) ||defined(SBC60) 
	/* ++++ start +++++ add by jince 问题单号：DS-35175 */
	if (pCh->bEnableSipSessionExpires 
		&& (pCall->InComInviteMsg != NULL)
		&&(CbSynSipMsgGetHeaderByName(pCall->InComInviteMsg,"Session-Expires",0,&pstSessionExpires) != -1)
		&&(pCh->nSipSessionExpiresMin != 0)
		&&(pCh->nSipSessionExpires != 0))
	{
		char szSessExpire[512];
		memset(szSessExpire,0,512);
		sprintf(szSessExpire, "%d;refresher=uas", atoi(pstSessionExpires->hvalue)); //我们来刷新会话。
		CbSynSipMsgSetHeader(p2XXResp,"Session-Expires",szSessExpire);
		CbSynSipMsgSetHeader(p2XXResp,"Require","timer");
		//CbSynSipMsgSetHeader(p2XXResp,"Supported","timer");
	}
	/* +++++ end ++++++ 2015.1.7 */	
#else
	/* ++++ start +++++ add by jince 问题单号：DS-35175 */
	if (Cfg.SipCfg.bSipSessionExpiresEnable 
		&& (pCall->InComInviteMsg != NULL)
		&&(CbSynSipMsgGetHeaderByName(pCall->InComInviteMsg,"Session-Expires",0,&pstSessionExpires) != -1)
		&&(Cfg.SipCfg.nSipSessionExpiresMin != 0)
		&&(Cfg.SipCfg.nSipSessionExpires != 0))
	{
		char szSessExpire[512];
		memset(szSessExpire,0,512);
		sprintf(szSessExpire, "%d;refresher=uas", atoi(pstSessionExpires->hvalue)); //我们来刷新会话。
		CbSynSipMsgSetHeader(p2XXResp,"Session-Expires",szSessExpire);
		CbSynSipMsgSetHeader(p2XXResp,"Require","timer");
		//CbSynSipMsgSetHeader(p2XXResp,"Supported","timer");
	}
	/* +++++ end ++++++ 2015.1.7 */	
#endif
	
	if (CbIsIPv6(pNatContactAddr))
	{
		strncpy(szLocalAddress, Cfg.SipCfg.szSipIPV6Array[pChObj->nIPId], MAX_SIPIP_ADDR_LENGTH);
		pLocalSipUsedEthIp = Cfg.SipCfg.szSipIPV6Array[pChObj->nIPId];
	}
	else
	{
		nIntranet = JudgeStunIntranet(pCall->szRemoteUri, Cfg.SipCfg.szSipIPArray[pChObj->nIPId], Cfg.SipCfg.szSubnetArray[pChObj->nIPId]);
		if(1 == Cfg.SipCfg.nEnableNatArray[pChObj->nIPId] && Cfg.SipCfg.szMapIPArray[pChObj->nIPId] != '\0' && (1 == Cfg.SipCfg.nAlwaysMapAddr || 0 == nIntranet))
		{
			strncpy(szLocalAddress, Cfg.SipCfg.szMapIPArray[pChObj->nIPId], MAX_SIPIP_ADDR_LENGTH);
		}
		else
		{
			strncpy(szLocalAddress, Cfg.SipCfg.szSipIPArray[pChObj->nIPId], MAX_SIPIP_ADDR_LENGTH);
		}
		pLocalSipUsedEthIp = Cfg.SipCfg.szSipIPArray[pChObj->nIPId];
	}
	if (pChObj->nSipTransportProtocol == 2)
	{
		ulLocalSipUsedEthPort = Cfg.SipCfg.dwSipTlsPort;
	}
	else
	{
		ulLocalSipUsedEthPort = Cfg.SipCfg.dwSipPortArray[pChObj->nPortId];
	}
	
	dwRtpPort = g_pSipCardMgr->pRTPPortRangeFor2561B[nBid]->GetPort(GetBChId(pCall->nAppCh));		//changed by netwolf for sc-5993
	pCall->nLocalSdpAudioPort = dwRtpPort;

	//+++start+++ added by ykf for DS-51027 客户使用SBO要实现两个功能 2017.01.03
	if (Cfg.SipCfg.nDealMedia == 0)
	{//不处理媒体流，让2个终端直接通信
		SynSipCallHandle pBindhCall;
		SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nBindCh, &pBindhCall);
		SipCall *pBindCall = (SipCall*)pBindhCall;
		if (pBindhCall != NULL && pBindCall->pRemoteSDPInfo != NULL)
		{
			result = CbSynSipMsgSetAudioSDP(p2XXResp,pBindCall->pRemoteSDPInfo);
			CbSynSipSDPFreeResource(pBindCall->pRemoteSDPInfo);
			pBindCall->pRemoteSDPInfo = NULL;
		}
		else
		{
			CbSipLogEx(INFO1, "Call: SipCallAccept not sdp to p2XXResp (call=0x%x)\n", hCall);
		}
	}
	//+++end+++ added by ykf for DS-51027
	else if( pCall->szRemoteSdpAaudioIp[0]!=0)
	{	// Add Feature: 当SHN作为被叫时，NEC PBX发送的INVITE包中不携带SDP数据 @2007.07.25
#if 0
		if(0 != Cfg.SipCfg.IpCfg[nBid].nRTPNatType && 0 == nIntranet)
		{
			result=CbSynSipSDPBuildCallResp(nBid,pCall->nDialogID, pChObj->szStunPublicAdd, pChObj->nStunPublicPort, p2XXResp, -1);
		}
		else
#endif
		{
#ifdef SBO2000_MO
			result = CbSynSipSDPBuildCallRespSBO2000(nBid, pCall->nDialogID, pCh->szSrcTrunkIp, szLocalAddress, dwRtpPort, p2XXResp, -1, pCall->nSrtpCryptoSize, pCall->srtpcrypto_generate);
#else
			result = CbSynSipSDPBuildCallResp(nBid, pCall->nDialogID, szLocalAddress, dwRtpPort, p2XXResp, -1, pCall->nSrtpCryptoSize, pCall->srtpcrypto_generate);
#endif	
		}
	}
	else
	{
#if 0
		if(0 != Cfg.SipCfg.IpCfg[nBid].nRTPNatType && 0 == nIntranet)
		{
			result = CbSynSipMsgSetDefaultAudioSDP(nBid, p2XXResp, pChObj->szStunPublicAdd, pChObj->nStunPublicPort, pCall->bUseSrtpInOffer, pCall->nSrtpCryptoSize, pCall->srtpcrypto_generate);
		}
		else
#endif
		{
			result = CbSynSipMsgSetDefaultAudioSDP(nBid, p2XXResp, szLocalAddress, dwRtpPort, pCall->bUseSrtpInOffer, pCall->nSrtpCryptoSize, pCall->srtpcrypto_generate, pLocalSipUsedEthIp, ulLocalSipUsedEthPort);
		}
	}
	if(0 != result)
	{	
		if(NULL != p2XXResp)
		{
			CbSynSipMsgFree(p2XXResp);
			p2XXResp = NULL;
		}
		CbSipLogEx(ERR, "Call: build sdp fail in SipCallAccept(call=0x%x)\n", hCall);
		goto ACCEPTCALLERR2;
	}
	
	if(CbSynSipMsgSendResp4Call(pCall->nTransactionID, 200, p2XXResp) != 0)
	{
		CbSipLogEx(ERR, "Call: send invite fail in SipCallAccept(call=0x%x)\n", hCall);
		goto ACCEPTCALLERR2;
	}
	
	SipCallSetCurrState(hCall, e_SIP_CALL_STATE_ACCEPTED, e_CALL_REASON_LOCAL_ACCEPTED, FALSE);

	if (Cfg.SipCfg.bRetransmitLost200OK)
	{
        ESipCallAudioFlag	nAudioStarted = e_SIP_CALL_AUDIO_CLOSED;
		PCH_INFO            pChInfo = NULL;

		result = SipCallGetAudioRunFlag(hCall, &nAudioStarted);	
		if(e_SIP_CALL_AUDIO_OPEN != nAudioStarted)  
		{
			pChInfo = &Board[pAppCh[pCall->nAppCh].nBId].pCh[pAppCh[pCall->nAppCh].nBCh];
			if(pChInfo->bEnableRtpEncrypt)
			{
				if (p2XXResp->call_id != NULL && p2XXResp->call_id->number != NULL)
				{
					enc_flag = 1;
					enc11_value = (UCHAR)p2XXResp->call_id->number[0];
				}
			}

			result = SipUtilsStartMediaStreams2(pCall->nDialogID, TRUE, 1, p2XXResp, hCall, NULL, NULL, enc_flag, enc11_value);
			if(0 != result)
			{
				SipCallClose(hCall, e_CALL_REASON_LOCAL_CLOSED, TRUE, -1, -1, FALSE);
				
				CbSipLogEx(ERR, "EC: start call audio stream fail in ProcessRecvAck(call=0x%x)\n", hCall);
				goto ACCEPTCALLERR2;
			}
		}
		
		
		pChInfo = &Board[pAppCh[pCall->nAppCh].nBId].pCh[pAppCh[pCall->nAppCh].nBCh];
		SetDetectBargeIn(pChInfo,TRUE);
		pChInfo->pCallOp->wCallStep = S_CALL_TALKING;

		pChInfo->SipDTMF.dwSendInteval = 0;
		pChInfo->SipDTMF.nDtmfSavePos = 0;
		pChInfo->SipDTMF.nDtmfSendPos = 0;
		memset(pChInfo->SipDTMF.szDtmfBuffer,'x',sizeof(pChInfo->SipDTMF.szDtmfBuffer));

	    SipCallSetCurrState(hCall,e_SIP_CALL_STATE_CONNECTED,e_CALL_REASON_LOCAL_CONFIG_NOACK,TRUE);

		//能进来，说明之前t38 reinvite没有发送成功，那么这个时候再尝试发一遍！
		if (SipMsg4Ch[pCall->nAppCh].bConnect)
		{
			if (
				(pChInfo->nFaxMode == DETECTED_1100 && SipMsg4Ch[pCall->nAppCh].nTdmDetectFaxTone == DETECTED_1100)
				|| (pChInfo->nFaxMode == DETECTED_2100 && SipMsg4Ch[pCall->nAppCh].nTdmDetectFaxTone == DETECTED_2100)
				|| (pChInfo->nFaxMode == DETECTED_1100or2100 && SipMsg4Ch[pCall->nAppCh].nTdmDetectFaxTone != 0)
				)
			{
#if defined(S905X_LINUX)
				SipFaxInvite(pChInfo);
#else
				SipFaxInvite(pCall->nAppCh);
#endif
			}
		}

	}
	
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);

	CbSipLogEx(INFO1, "Call: accept incoming ok(call=0x%x)\n",hCall);
	
	return 0;

	
ACCEPTCALLERR:
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);
	return -1;


ACCEPTCALLERR2:
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);	
	SipCallClose(hCall, e_CALL_REASON_LOCAL_REJECT, TRUE, -1, -1, FALSE);
	return -1;
ACCEPTCALLERR3:
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);
	/* 由于是呼入,不用设置呼出失败原因 */
	SipCallClose(hCall, e_CALL_REASON_EVENT_STUN_FAILED, TRUE, -1, -1, FALSE);
	return -2;
}



//接收一个RTP数据包
int	SipRtpRecvPackage(IN SynSipCallHandle hCall, IN unsigned char* pInBuffer,IN int	len)
{
	SipCall*	pCall = (SipCall*)hCall;
	int	bHaveMoreData = 0;
	int	nRealReadLength = 0;
	
	if(NULL==pCall || TRUE!=pCall->bInitialized || NULL==pCall->pRtpSession)
		return 0;

	nRealReadLength = CbrtpRecvWithTsForSession(pCall->pRtpSession, (char*)pInBuffer,len,pCall->dwRecvTimestamp,&bHaveMoreData);

	//////////////////////////////////////////////////////////////////////////
	// 2009-4-15, modified by Zhou Xin. If no data was received from RTP,
	// return this result. Fix issue: the connection is on hold by the remote client,
	// there is not any RTP data on the network. If we do not return zero length, some
	// invalid data will be filled in the FIFO queue.
	// In error mode, the function may return -1. In such condition, return 0 as length.
	//nRealReadLength = (nRealReadLength>0)?nRealReadLength:len;
	nRealReadLength = (nRealReadLength>0)?nRealReadLength:0;
	//////////////////////////////////////////////////////////////////////////
	// If bHaveMoreData is not zero, that means our buffer is not enough to store all
	// the return data. We should call the function again with the same timestamp
	// And the jitter buffer is controlled according timestamp, we should maintain the 
	// timestamp in the program for each session.
	// TODO: Now, we did not do this job in a right way, please pay more attention to
	//       this part!!
	if (bHaveMoreData != 1)
	{
		switch (pCall->nCurrPayload)
		{
		case 0:		// g711U
		case 8:		// g711a
			pCall->dwRecvTimestamp += ((nRealReadLength>0)?nRealReadLength:len);
			break;
		case 18:	// g729
			pCall->dwRecvTimestamp += ((nRealReadLength>0)?nRealReadLength:len)*8;
			break;
		default:
			// Unknown audio payload type
			pCall->dwRecvTimestamp =0;
			break;
		}
	}
	
	//////////////////////////////////////////////////////////////////////////
	/*if(!bHaveMoreData)
	{
		if(18 == pCall->nCurrPayload)
			pCall->dwRecvTimestamp += nRealReadLength*8;
		else
			pCall->dwRecvTimestamp += nRealReadLength;
	}*/
/*
	nRealReadLength = (nRealReadLength>0)?nRealReadLength:0;
	if(18 == pCall->nCurrPayload)
		pCall->dwRecvTimestamp += nRealReadLength*8;
	else
		pCall->dwRecvTimestamp += nRealReadLength;
*/	
	return nRealReadLength;

}


//发送RTP数据包
int	SipRtpSendPackage(IN SynSipCallHandle hCall, IN const char*	pszBuffer,IN int nBufferLen)
{
	int	nRealWriteLength = 0;
	SipCall*	pCall = (SipCall*)hCall;

	if(NULL==pCall || TRUE!=pCall->bInitialized || NULL==pCall->pRtpSession)
		return 0;

	CbSynSipCommonMutexLock(pCall->pTsMutexLock);
	{
		nRealWriteLength = CbrtpSendWithTsForSession(pCall->pRtpSession,pszBuffer,nBufferLen,pCall->dwSendTimestamp); //??可能的互锁		

		if(18 == pCall->nCurrPayload)
			pCall->dwSendTimestamp += nBufferLen*8;
		else
			pCall->dwSendTimestamp += nBufferLen;
	}
	CbSynSipCommonMutexUnLock(pCall->pTsMutexLock);

	return nRealWriteLength; // the number of bytes sent over the network(include RTP Header)
}
#ifdef S905X_LINUX
#include "hwdll.h"
#endif
//rfc2833 Send dtmf
int	SipRtpSendDtmfPackage(IN SynSipCallHandle hCall,IN const char dtmfChar)
{
#ifndef S905X_LINUX
	int		 ret = 0;
	SipCall* pCall = (SipCall*)hCall;
	
	if(NULL==pCall || TRUE!=pCall->bInitialized || NULL==pCall->pRtpSession)
		return -1;

	CbSynSipCommonMutexLock(pCall->pTsMutexLock);
	{
		ret = CbrtpSendDtmfForSession(pCall->pRtpSession, dtmfChar,pCall->dwSendTimestamp,160,pCall->nDynTvNumber); //Todo:
		
		if(0 == ret)
			//pCall->dwSendTimestamp += 240*3
			pCall->dwSendTimestamp += 160*6;  // modified by hunnad for a bug when use rfc2833 to send dtmf,2007.11.6
	}
	CbSynSipCommonMutexUnLock(pCall->pTsMutexLock);

	return ret;
#else
	SipCall* pCall = (SipCall*)hCall;
	HwSend2833DT(0,pCall->nAppCh,dtmfChar);

	return 0;
#endif
}

//rfc2833 Send dtmf
int	SipRtpSendDtmfPackageForMedia(IN SynSipRTPInfoHangdle	hRTPInfo,IN const char dtmfChar)
{
	int		 ret = 0;
	RTPInfo*	pRTPInfo = (RTPInfo*)hRTPInfo;
	
	if(NULL==pRTPInfo || NULL==pRTPInfo->pRtpSession)
	{
		CbSipLogEx(ERR,"[SipRtpSendDtmfPackageForMedia]\n");
		return 0;
	}
	
	CbSynSipCommonMutexLock(pRTPInfo->pTsMutexLock);
	{
		ret = CbrtpSendDtmfForSession(pRTPInfo->pRtpSession, dtmfChar,pRTPInfo->dwSendTimestamp,160,pRTPInfo->nDynTvNumber); //Todo:
		
		if(0 == ret)
			//pCall->dwSendTimestamp += 240*3
			pRTPInfo->dwSendTimestamp += 160*6;  // modified by hunnad for a bug when use rfc2833 to send dtmf,2007.11.6
	}
	CbSynSipCommonMutexUnLock(pRTPInfo->pTsMutexLock);
	
	return ret;
}


//===============########  Sip Call Manager  ########============================//
//构造Call Manager对象
//Construct a new call-leg manager. The call-leg manager is encharged of all the calls-legs. The manager holds a list of
//call-legs and is used to create new call-legs.
int	  SipCallMgrConstruct(OUT SynSipCallMgrHandle*	phCallMgr)
{
	SipCallMgr*	pCallMgr = NULL;
	*phCallMgr = NULL;

	pCallMgr = new SipCallMgr;
	if(NULL == pCallMgr)
	{
		CbSipLogEx(ERR,"Can not New SipCallMgr \n");
		return -1;
	}

	pCallMgr->pMgrMutex = CbSynSipCommonMutexInit();

	(*phCallMgr) = (SynSipCallMgrHandle)pCallMgr;

	return 0;
}

//Destructs the call-leg manager freeing all resources.
//对当前CallMgr维护的Map for Active Call和Map for Pending Call中所有元素都进行销毁，销毁Call时，不产生SIP消息和SIP Event.
void SipCallMgrDestruct(IN SynSipCallMgrHandle hCallMgr)
{
	SipCallMgr*	pCallMgr		= (SipCallMgr*)hCallMgr;
	SipCall*	pCall			= NULL;
	int			nPendingCount	= 0;
	int			nActiveCount	= 0;
	int			nRet			= -1;
	map<int, SynSipCallHandle>::iterator 	iterAcvCallMap;
	list<SynSipCallHandle>::iterator			iterCallList;
	
	// Check the Manager Object
	if(NULL == pCallMgr)
		return;

	// Statistic the Call Manager Object's Count  
	nActiveCount = pCallMgr->mapActiveCall.size();
	nPendingCount = pCallMgr->lstPendingCall.size();

	CbSipLogEx(INFO1, "CallMgr: prepare destruct callmgr(active=%d,pend=%d)\n",
		nActiveCount,nPendingCount);

	// 依次销毁Active Call中的数据
	for(iterAcvCallMap=pCallMgr->mapActiveCall.begin(); iterAcvCallMap!=pCallMgr->mapActiveCall.end(); iterAcvCallMap++)
	{
		if(NULL != iterAcvCallMap->second)
		{
			nRet = SipCallDestruct(iterAcvCallMap->second);
			if(0 == nRet)
			{
				pCall = (SipCall*)iterAcvCallMap->second;
				delete pCall;
				pCall = NULL;
			}
		}
	}
	pCallMgr->mapActiveCall.clear();

	// 依次销毁Pending Call中的数据
	for(iterCallList = pCallMgr->lstPendingCall.begin();
	iterCallList != pCallMgr->lstPendingCall.end();
	iterCallList ++ )
	{
		if(NULL != *iterCallList)
		{
			nRet = SipCallDestruct(*iterCallList);		
			if(0 == nRet)
			{
				pCall = (SipCall*)(*iterCallList);			
				delete pCall; 
				pCall = NULL;
			}
		}
	}
	pCallMgr->lstPendingCall.clear();

	// 销毁Mutex数据
	CbSynSipCommonMutexDestory(pCallMgr->pMgrMutex);
	pCallMgr->pMgrMutex=NULL;

	// 销毁Call Manager Object
	delete pCallMgr; 
	pCallMgr = NULL;

	CbSipLogEx(INFO1, "CallMgr: destruct callmgr object ok\n");
	
	return;
}

extern void InitActiveSessionCh(int nCh);
//创建Active Call对象
 //Creates a new Outgoing call-leg and replace handles with the application.  The new call-leg assumes the Idle state.
int SipCallMgrCreateActiveCall(IN int ch,IN   SynSipCallMgrHandle	hCallMgr, IN ESipCallDire eDirection,
							   IN ESipCallState eInitState,OUT SynSipCallHandle* phCall)
{
	int			 result = 0;
	SipCallMgr*	 pCallMgr = (SipCallMgr*)hCallMgr;
	SipCall*	 pCall = NULL;
	pair<map<int, SynSipCallHandle>::iterator, bool> pr;
	*phCall	= NULL;

	if(NULL == pCallMgr)
		return -1;

	pCall = new SipCall;
	if(NULL == pCall)
		return -1;
	//InitActiveSessionCh(ch);
	// memset(pCall, 0, sizeof(SipCall));
	*phCall = (SynSipCallHandle)pCall;

	pCall->pMgr = (SipCallMgr*) hCallMgr;
	pCall->bInitialized = TRUE;
	pCall->nCallID = -1;
	pCall->nDialogID = -1;
	pCall->nTransactionID = -1;
	pCall->nEnableAudio = e_SIP_CALL_AUDIO_CLOSED;
	pCall->nCurrPayload	= -1;
	//pCall->eState =	e_SIP_CALL_STATE_IDLE;
	pCall->eReason = e_CALL_REASON_UNDEFINED;
	pCall->eDirection = eDirection;
	pCall->pMutexLock = CbSynSipCommonMutexInit();
	pCall->pTsMutexLock = CbSynSipCommonMutexInit();
	pCall->nAppCh = ch;
	pCall->dwSendTimestamp = 0;
	pCall->dwRecvTimestamp = 0;
	pCall->nDynTvNumber = 0;
	pCall->bStateAutoTransfer = FALSE;
	pCall->eState = eInitState;
	pCall->pRtpSession = NULL;
	pCall->nLocalSendrecv = e_SYNSIP_MEDIATYPE_SENDRECV;
	pCall->nRemoteSdpAudioPort = 0;
	pCall->nRemoteSendrecv = e_SYNSIP_MEDIATYPE_SENDRECV;
	pCall->pAppBuf = 0;
	pCall->szCallerDisplayname[0] = '\0';
	pCall->szCallerUri[0] = '\0';
	pCall->szRemoteUri[0] = '\0';
	pCall->szLocalSipPort[0] = '\0';
	/*add by qiweiguang for aj-142 存放原始信息20090112*/
	pCall->szCallerDisplaynameEx[0] = '\0';
	pCall->szCallerUriEx[0] = '\0';
	/*add end qwg*/
	pCall->szCalleeDisplayname[0] = '\0';
	pCall->szCalleeUri[0] = '\0';
	pCall->szRemoteSdpAaudioIp[0] = '\0';
		/*add by qiweiguang sc-2325*/
	pCall->eReferState = e_SIP_REFER_STATE_IDLE;

	//+++start+++ added by dwf for DS-7229,2012.02.23
	pCall->szRemoteSDPMsg = NULL;
	pCall->nSDPLength = 0;
	//+++ end +++ added by dwf for DS-7229,2012.02.23

	/* +++ start +++ add by jince problem；DS-13429 */
	pCall->InComInviteMsg = NULL;
	/* +++ end +++ 2012.9.28*/
	//+++start+++ added by ykf for DS-51027 客户使用SBO要实现两个功能 2017.01.03
	pCall->pRemoteSDPInfo = NULL;
	pCall->bReIvt = false;
	//+++end+++ added by ykf for DS-51027
	pCall->szRegUserName[0] = 0;

	pCall->nInfoSeqSize = 0;

	/*add end*/
	pCall->dwAutoHangupTime = 0;

	pCall->nHangupReasonType = 0;

	CbSynSipCommonMutexLock(pCallMgr->pMgrMutex);
	pr = pCallMgr->mapActiveCall.insert(make_pair(ch, *phCall));
	CbSynSipCommonMutexUnLock(pCallMgr->pMgrMutex);
	if(pr.second != TRUE)
	{
		delete pCall; 
		pCall = NULL;
		result = -1;
		CbSipLogEx(ERR, "CallMgr: insert fail(chid=%04d)\n",ch);
	}
	else
		CbSipLogEx(INFO1, "CallMgr: create active call ok(call=0x%x,chid=%04d)\n",pCall,ch);
		
	return result;
}


//以Call指针为索引，删除Call对象
void SipCallMgrDeleteActiveCallByHandle(IN SynSipCallMgrHandle hCallMgr,IN SynSipCallHandle	hCall)
{
	SipCallMgr*	pCallMgr = (SipCallMgr*)hCallMgr;
	SipCall*	pCall	 = (SipCall*)hCall;
	int			channel	 = -1;
	int			nRet	 = -1;
	map<int, SynSipCallHandle>::iterator iter;

	if((NULL == pCallMgr) || (NULL == pCall))
		return;
	
	CbSynSipCommonMutexLock(pCallMgr->pMgrMutex);
	for(iter = pCallMgr->mapActiveCall.begin(); iter != pCallMgr->mapActiveCall.end(); iter++)
	{
		if((NULL!=iter->second) && (hCall==iter->second))
		{
			channel = iter->first;

			nRet = SipCallDestruct(iter->second);
			if(0 == nRet)
			{
				//+++start+++ added by dwf for DS-7229,2012.02.27
				if (pCall != NULL && pCall->szRemoteSDPMsg)
				{
					delete [] pCall->szRemoteSDPMsg;
					pCall->szRemoteSDPMsg = NULL;
				}
				//+++ end +++ added by dwf for DS-7229,2012.02.27
				//+++start+++ added by ykf for DS-51027 客户使用SBO要实现两个功能 2017.01.03
				if (Cfg.SipCfg.nDealMedia == 0 && pCall != NULL && pCall->pRemoteSDPInfo != NULL)
				{
					CbSynSipSDPFreeResource(pCall->pRemoteSDPInfo);
					pCall->pRemoteSDPInfo = NULL;
				}
				//+++end+++ added by ykf for DS-51027
				pCall = (SipCall*)iter->second;
				delete pCall;  
				pCall = NULL;
			}

			break;
		}
	}
	
	if(-1 != channel)
	{
		pCallMgr->mapActiveCall.erase(iter);
	}
	CbSynSipCommonMutexUnLock(pCallMgr->pMgrMutex);

	return;
}


//以通道为索引，删除Call对象
int SipCallMgrDeleteActiveCallByCh(IN SynSipCallMgrHandle hCallMgr,IN ULONG	ch)
{
	int	result = 0;
	SipCallMgr*		pCallMgr = (SipCallMgr*)hCallMgr;
	SipCall*		pCall = NULL;
	int		nRet = -1;
	map<int, SynSipCallHandle>::iterator 	iter;

	if((NULL == pCallMgr) || (0 > ch))
		return -1;


	CbSynSipCommonMutexLock(pCallMgr->pMgrMutex);
	iter = pCallMgr->mapActiveCall.find(ch);
	if(iter != pCallMgr->mapActiveCall.end())
	{
		nRet = SipCallDestruct(iter->second);
		if(0 == nRet)
		{
			//+++start+++ added by dwf for DS-7229,2012.02.27
			/* +++ start +++ add by jince problem:Q5320-64 修改原因：判断指针是否为空 */
			if (pCall != NULL && pCall->szRemoteSDPMsg)
			/* +++ end +++ Q5320-64 */
			{
				delete [] pCall->szRemoteSDPMsg;
				pCall->szRemoteSDPMsg = NULL;
			}
			//+++ end +++ added by dwf for DS-7229,2012.02.27
			//+++start+++ added by ykf for DS-51027 客户使用SBO要实现两个功能 2017.01.03
			if (Cfg.SipCfg.nDealMedia == 0 && pCall != NULL && pCall->pRemoteSDPInfo != NULL)
			{
				CbSynSipSDPFreeResource(pCall->pRemoteSDPInfo);
				pCall->pRemoteSDPInfo = NULL;
			}
			//+++end+++ added by ykf for DS-51027
			pCall = (SipCall*)iter->second;
			delete pCall; pCall=NULL;
			pCallMgr->mapActiveCall.erase(iter);
		}
	}
	else
	{
		result = -1;
	}
	CbSynSipCommonMutexUnLock(pCallMgr->pMgrMutex);

	return result;
}


//删除Pending Call对象
void SipCallMgrDeletePendingCall(IN SynSipCallMgrHandle	hCallMgr,IN SynSipCallHandle hCall)
{
	int		result = -1;
	SipCallMgr*			pCallMgr = (SipCallMgr*)hCallMgr;
	SipCall*			pCall	 = (SipCall*)hCall;
	int			nRet	 = -1;
	list<SynSipCallHandle>::iterator 	iter;

	if((NULL == pCallMgr) || (NULL == pCall))
		return;

	
	CbSynSipCommonMutexLock(pCallMgr->pMgrMutex);
	for(iter = pCallMgr->lstPendingCall.begin(); iter != pCallMgr->lstPendingCall.end(); iter++)
	{
		if(*iter == hCall)
		{
			if(SipCallDestruct(hCall) == 0)
			{	
				//+++start+++ added by dwf for DS-7229,2012.02.27
				if (pCall != NULL && pCall->szRemoteSDPMsg)
				{
					delete [] pCall->szRemoteSDPMsg;
					pCall->szRemoteSDPMsg = NULL;
				}
				//+++ end +++ added by dwf for DS-7229,2012.02.27
				//+++start+++ added by ykf for DS-51027 客户使用SBO要实现两个功能 2017.01.03
				if (Cfg.SipCfg.nDealMedia == 0 && pCall != NULL && pCall->pRemoteSDPInfo != NULL)
				{
					CbSynSipSDPFreeResource(pCall->pRemoteSDPInfo);
					pCall->pRemoteSDPInfo = NULL;
				}
				//+++end+++ added by ykf for DS-51027
				delete pCall; 
				pCall = NULL;
				pCallMgr->lstPendingCall.erase(iter++);
			}
			break;
		}
	}
	CbSynSipCommonMutexUnLock(pCallMgr->pMgrMutex);
	
	return;
}


//通过Call Key来定位一个Call对象
//bUseDidFlag指示是否使用参数pKey中的did值来定位，
int SipCallMgrFindActiveCallByKey(IN SynSipCallMgrHandle hCallMgr, IN SipCallKey* pKey, 
								  IN BOOL bUseDidFlag, //是否使用Did作为匹配的标志
								  OUT SynSipCallHandle*		phCall)
{
	int			result	= -1;
	SipCallMgr*	pCallMgr = (SipCallMgr*)hCallMgr;
	SipCall*	pCall	 = NULL;
	BOOL	bFound	 = FALSE;
	map<int, SynSipCallHandle>::iterator 	iter;

	if((NULL == pCallMgr) || (NULL == pKey))
		return -1;


	CbSynSipCommonMutexLock(pCallMgr->pMgrMutex);
	for(iter = pCallMgr->mapActiveCall.begin(); iter != pCallMgr->mapActiveCall.end(); iter++)
	{
		pCall = (SipCall*)(iter->second);
		if(NULL != pCall)
		{
			if(TRUE == bUseDidFlag)
			{
				if( (pCall->nCallID == pKey->nCID) &&
					(pCall->nDialogID == pKey->nDID))
				{
					bFound = TRUE;
					break;
				}
			}
			else
			{
				if(pCall->nCallID == pKey->nCID)
				{
					bFound = TRUE;
					break;
				}
			}
		}
	}
	if(bFound)
	{
		result = 0;
		*phCall = iter->second; 
	}
	CbSynSipCommonMutexUnLock(pCallMgr->pMgrMutex);
	
	return result;
}


//通过通道来定位一个Call对象
int SipCallMgrFindActiveCallByCh(IN SynSipCallMgrHandle	hCallMgr,IN	int ch, OUT SynSipCallHandle* phCall)
{
	int				result = 0;
	SipCallMgr*		pCallMgr = (SipCallMgr*)hCallMgr;
	SipCall*		pCall = NULL;
	map<int, SynSipCallHandle>::iterator 	iter;
	*phCall			= NULL;
	CbSynSipCommonMutexLock(pCallMgr->pMgrMutex);
	iter = pCallMgr->mapActiveCall.find(ch);
	if(iter != pCallMgr->mapActiveCall.end())
	{
		*phCall = iter->second;
	}
	else
	{
		*phCall = NULL;
		result = -1;
	}
	CbSynSipCommonMutexUnLock(pCallMgr->pMgrMutex);
	return result;
}

//+++start+++added by ym for DS-36066 客户希望我方中继网关能支持Sip replaces 2014/05/07
//通过Call-ID来定位一个Call对象
int  SipCallMgrFindActiveCallByCallID(IN SynSipCallMgrHandle hCallMgr, IN char * strCallID, OUT SynSipCallHandle* phCall)
{
	int			result = -1;
	SipCallMgr*	pCallMgr = (SipCallMgr*)hCallMgr;
	SipCall*	pCall = NULL;
	BOOL	bFound = FALSE;
	char        csCallID[128] = { 0 };
	int			nCallIDLen = 0;
	map<int, SynSipCallHandle>::iterator 	iter;

	if ((NULL == pCallMgr) || (NULL == strCallID))
		return -1;


	CbSynSipCommonMutexLock(pCallMgr->pMgrMutex);
	for (iter = pCallMgr->mapActiveCall.begin(); iter != pCallMgr->mapActiveCall.end(); iter++)
	{
		pCall = (SipCall*)(iter->second);
		nCallIDLen = 128;
		memset(csCallID, 0, 128);
		if (NULL != pCall && -1 != CbSynSipMessageToStrA(pCall->InComInviteMsg, "Call-ID", csCallID, &nCallIDLen))
		{
			if (nCallIDLen > 0)
			{
				if (strcmp(csCallID, strCallID) == 0)
				{
					bFound = TRUE;
					break;
				}
			}
		}
	}
	if (bFound)
	{
		result = 0;
		*phCall = iter->second;
	}
	else
	{
		result = -1;
	}
	CbSynSipCommonMutexUnLock(pCallMgr->pMgrMutex);

	return result;
}
//+++end+++added  by ym for DS-36066 客户希望我方中继网关能支持Sip replaces  2014/05/07

int  SipCallMgrFindActiveCallByCalledID(IN SynSipCallMgrHandle hCallMgr, IN char * strCalledID, OUT char *szCallerID, OUT SynSipCallHandle* phCall)
{
	int			result = -1;
	SipCallMgr*	pCallMgr = (SipCallMgr*)hCallMgr;
	SipCall*	pCall = NULL;
	BOOL	bFound = FALSE;
	char        csCallID[128] = { 0 };
	int			nCallIDLen = 0;
	char szPri[5]="sip:";
	char szPri1[6]="sips:";
	char szCalled[128]= "";
	char* pstr;
	char* pstr1;

	map<int, SynSipCallHandle>::iterator 	iter;

	if ((NULL == pCallMgr) || (NULL == strCalledID))
		return -1;

	CbSynSipCommonMutexLock(pCallMgr->pMgrMutex);
	for (iter = pCallMgr->mapActiveCall.begin(); iter != pCallMgr->mapActiveCall.end(); iter++)
	{
		pCall = (SipCall*)(iter->second);
		nCallIDLen = 128;
		memset(csCallID, 0, 128);
		if (pCall->szCalleeUri != NULL) //找到被叫号码一样的
		{
			memset(szCalled, 0, sizeof(szCalled));
			pstr = strstr(pCall->szCalleeUri,szPri);
			if (pstr != NULL)
			{
				pstr += strlen(szPri);
			}
			else
			{
				pstr = strstr(pCall->szCalleeUri,szPri1);
				if (pstr != NULL)
				{
					pstr += strlen(szPri1);
				}
				else
				{
					pstr = pCall->szCalleeUri + 1;
				}
			}

			pstr1 = strchr(pCall->szCalleeUri,'@');
			if (pstr1 != NULL)
			{		
				strncpy(szCalled,pstr,pstr1 - pstr);
			}

			if (strcmp(szCalled, strCalledID) == 0)
			{
				//获取主叫
				pstr = strstr(pCall->szCallerUri, szPri);
				if (pstr != NULL)
				{
					pstr += strlen(szPri);
				}
				else
				{
					pstr = strstr(pCall->szCallerUri,szPri1);
					if (pstr != NULL)
					{
						pstr += strlen(szPri1);
					}
					else
					{
						pstr = pCall->szCallerUri + 1;
					}
				}

				pstr1 = strchr(pCall->szCallerUri,'@');
				if (pstr1 != NULL)
				{		
					strncpy(szCallerID, pstr, pstr1 - pstr);
				}

				//找到退出
				bFound = TRUE;
				break;
			}		
		}
	}
	if (bFound)
	{
		result = 0;
		*phCall = iter->second;
	}
	else
	{
		result = -1;
	}
	CbSynSipCommonMutexUnLock(pCallMgr->pMgrMutex);

	return result;
}

//通过Call Object找到对应的通道号
int SipCallMgrFindCh(IN SynSipCallMgrHandle	hCallMgr,IN	SynSipCallHandle hCall,OUT int*	ch)
{
	int	result	 = -1;
	SipCallMgr*		pCallMgr = (SipCallMgr*)hCallMgr;
	SipCall*		pCall	 = (SipCall*)hCall;
	BOOL			bFound	 = FALSE;
	map<int, SynSipCallHandle>::iterator 	iter;
	*ch = -1;

	if((NULL == pCallMgr) || (NULL == pCall))
		return -1;


	CbSynSipCommonMutexLock(pCallMgr->pMgrMutex);
	for(iter = pCallMgr->mapActiveCall.begin(); iter != pCallMgr->mapActiveCall.end(); iter++)
	{
		if(iter->second == hCall)
		{
			bFound = TRUE;
			break;
		}
	}
	if(bFound)
	{
		result = 0;
		*ch = iter->first; 
	}
	CbSynSipCommonMutexUnLock(pCallMgr->pMgrMutex);
	
	return result;
}

//通过cid来定位一个Pending Call对象
int SipCallMgrFindPendingCall(IN SynSipCallMgrHandle hCallMgr,IN int dwCid, OUT SynSipCallHandle* phCall)
{
	int	result	 = -1;
	SipCallMgr*		pCallMgr = (SipCallMgr*)hCallMgr;
	SipCall*		pCall	 = NULL;
	BOOL			bFound	 = FALSE;
	list<SynSipCallHandle>::iterator 	iter;

	if((NULL == pCallMgr) || (0 > dwCid))
		return -1;


	CbSynSipCommonMutexLock(pCallMgr->pMgrMutex);
	for(iter = pCallMgr->lstPendingCall.begin(); iter != pCallMgr->lstPendingCall.end(); iter++)
	{
		pCall = (SipCall*)(*iter);
		if(NULL != pCall)
		{
			if(pCall->nCallID == dwCid)
			{
				bFound = TRUE;
				break;
			}
		}
	}
	if(bFound)
	{
		result = 0;
		*phCall = *iter; 
	}
	CbSynSipCommonMutexUnLock(pCallMgr->pMgrMutex);
	
	return result;
}


//以通道号码为索引，将Call对象从Active中迁移到Pending List中
int SipCallMgrDetachActiveCallByCh(IN SynSipCallMgrHandle hCallMgr,IN int ch,OUT SynSipCallHandle* phCall)
{
	int		result = 0;
	SipCallMgr*			pCallMgr = (SipCallMgr*)hCallMgr;
	SipCall*			pCall = NULL;
	map<int, SynSipCallHandle>::iterator 	iter;
	*phCall = NULL;

	if((NULL == pCallMgr) || (0 > ch))
		return -1;


	CbSynSipCommonMutexLock(pCallMgr->pMgrMutex);
	iter = pCallMgr->mapActiveCall.find(ch);
	if(iter != pCallMgr->mapActiveCall.end())
	{
		*phCall = iter->second;
		pCall = (SipCall*)(*phCall);

		// 不能移去通道号,后续的挂起状态迁移事件抛出仍然依赖通道
		//pCall->nAppCh = -1; 

		pCallMgr->mapActiveCall.erase(iter);
		pCallMgr->lstPendingCall.push_back(*phCall);
	}
	else
	{
		*phCall = NULL;
		result = -1;
	}	
	CbSynSipCommonMutexUnLock(pCallMgr->pMgrMutex);

	return result;
}

//以Call为索引，将Call对象从Active中迁移到Pending List中
int SipCallMgrDetachActiveCallByHandle(IN SynSipCallMgrHandle hCallMgr,IN  SynSipCallHandle	hCall,OUT int* ch)
{
	int		result = 0;
	SipCallMgr*			pCallMgr = (SipCallMgr*)hCallMgr;
	SipCall*			pCall	 = (SipCall*)hCall;
	int			channel	 = -1;
	map<int, SynSipCallHandle>::iterator 	iter;

	if((NULL == pCallMgr) || (NULL == pCall))
		return -1;


	CbSynSipCommonMutexLock(pCallMgr->pMgrMutex);
	for(iter = pCallMgr->mapActiveCall.begin(); 
		iter != pCallMgr->mapActiveCall.end(); 
		iter++)
	{
		if((NULL!=iter->second) && (hCall==iter->second))
		{
			channel = iter->first;
			break;
		}
	}
		
	if(-1 != channel)
	{
		*ch = pCall->nAppCh;
		pCall = (SipCall*)(iter->second);

		// 不能移去通道号,后续的挂起状态迁移事件抛出仍然依赖通道
		//pCall->nAppCh = -1; 

		pCallMgr->lstPendingCall.push_back(iter->second);
		pCallMgr->mapActiveCall.erase(iter);
	}
	else
	{
		result = -1;			
	}
	CbSynSipCommonMutexUnLock(pCallMgr->pMgrMutex);
	
	return result;
}


//===============########    Hw Channel Manager ########======================//
/*
	找了IDLE Channel，则Lock住它
	nBId = -1: 在所有SIP通道上搜索，包括32A和240B
		 = -2: 在32A卡上搜索
		 >= 0: 在指定的板卡上搜索
*/
int  SipChMgrSearchIdleCh(int nBId, IN SipChannelMgr* pChMgr,IN ESipChState eState,OUT SipChannel** ppCh)
{
	int			result = 0;
	BOOL		isBlock = FALSE;
	list<SipChannel*>::iterator iter;
	int			nCurrentBid = -1;
	int			i = 0;
	
	if(NULL == pChMgr)	return -1;

	if(!pChMgr->bInitialized)	return -1;

	CbSynSipCommonMutexLock(pChMgr->pChanMgrLock);

	for(iter = pChMgr->NextSearchIterPostion; iter != pChMgr->lstChannel.end(); iter++)
	{
		nCurrentBid = GetBoardId((*iter)->dwID);

		if (nBId >= 0)
		{
			if (nCurrentBid != nBId)
			{
				continue;
			}
		}

		if ((*iter)->nDirection == 1)
		{
			continue;
		}
		if(SipChGetCurrentState(*iter, FALSE) == e_SIP_CHANNEL_IDLE && (*iter)->bBindFlag == FALSE)
		{
			SipChSetCurrentState(*iter, eState, TRUE);
			break;
		}
	}

	if(iter == pChMgr->lstChannel.end())
	{
		for(iter = pChMgr->lstChannel.begin(); iter != pChMgr->NextSearchIterPostion; iter++)
		{
			nCurrentBid = GetBoardId((*iter)->dwID);

			if (nBId >= 0)
			{
				if (nCurrentBid != nBId)
				{
					continue;
				}
			}

			if ((*iter)->nDirection == 1)
			{
				continue;
			}
			if(SipChGetCurrentState(*iter, FALSE) == e_SIP_CHANNEL_IDLE && (*iter)->bBindFlag == FALSE)
			{
				SipChSetCurrentState(*iter, eState, TRUE);
				break;
			}
		}
		if(iter == pChMgr->NextSearchIterPostion)
		{
			result = -1;
		}
		else
		{
			*ppCh = *iter;
			iter ++;
			pChMgr->NextSearchIterPostion= iter;
		}
	}
	else
	{
		*ppCh = *iter;
		iter ++;
		pChMgr->NextSearchIterPostion= iter;
	}
	CbSynSipCommonMutexUnLock(pChMgr->pChanMgrLock);
	return result;
}
//added by netwolf
int  SipChMgrSearchIdleCh2(int nBId, IN SipChannelMgr* pChMgr,IN ESipChState eState,OUT SipChannel** ppCh)
{
	int			result = 0;
	BOOL		isBlock = FALSE;
	list<SipChannel*>::iterator iter;
	int			nCurrentBid = -1;
	int			i = 0;
	
	if(NULL == pChMgr)	return -1;
	if(!pChMgr->bInitialized)	return -1;


	CbSynSipCommonMutexLock(pChMgr->pChanMgrLock);

	for(iter = pChMgr->NextSearchIterPostion; iter != pChMgr->lstChannel.end(); iter++)
	{

		nCurrentBid = GetBoardId((*iter)->dwID);

	/* +++ start +++ modify jince problem:Q5320-95 修改原因：不能以板卡为单位跳过整张板卡，
		像前一张板卡只使用了部分通道的情况，查询通道异常 */
	/*	if (nBId >= 0)
		{
			if (nCurrentBid != nBId)
			{
				//wza_todo 跳过对应的整块板卡
				for (i=0; i< Board[nCurrentBid].nMaxBoardCh - 1; i++)
					iter++;
				continue;
			}
		}
        */
		if (nBId >= 0)
		{
			if (nCurrentBid != nBId)
			{
				continue;
			}
		}
		/* +++ end +++ 2012.9.29 */
		if ((*iter)->nDirection == 1)
		{
			continue;
		}
		if(SipChGetCurrentState(*iter, FALSE) == e_SIP_CHANNEL_IDLE 
			&& !((*iter)->SipChRegInfo.nChRegId >= 0 && (*iter)->SipChRegInfo.isUpdateRegister))
		{
			if((*iter)->bBindFlag == FALSE)
			{
				SipChSetCurrentState(*iter, eState, TRUE);
				break;
			}
		}
	}

	if(iter == pChMgr->lstChannel.end())
	{
		for(iter = pChMgr->lstChannel.begin(); iter != pChMgr->NextSearchIterPostion; iter++)
		{
			nCurrentBid = GetBoardId((*iter)->dwID);

			if (nBId >= 0)
			{
				if (nCurrentBid != nBId)
				{
					continue;
				}
			}
			/* +++ end +++ 2012.9.29 */
			if ((*iter)->nDirection == 1)
			{
				continue;
			}
			if(SipChGetCurrentState(*iter, FALSE) == e_SIP_CHANNEL_IDLE 
				&& !((*iter)->SipChRegInfo.nChRegId >= 0 && (*iter)->SipChRegInfo.isUpdateRegister))
			{
		#if (defined(SBC200) || defined(SBC60)) && defined(SH_SUPPORT)//保持原3016-sr500通道对应关系，sbc筛号修改指定前0-511为呼入，512-1024为呼出
			#if defined(SBC200)
					if((*iter)->bBindFlag == FALSE && (*iter)->dwID < 512)
			#else
					if((*iter)->bBindFlag == FALSE && (*iter)->dwID < 64)
			#endif
		#else
			if((*iter)->bBindFlag == FALSE)
		#endif
				{
					SipChSetCurrentState(*iter, eState, TRUE);
					break;
				}
			}
		}
		if(iter == pChMgr->NextSearchIterPostion)
		{
			result = -1;
		}
		else
		{
			*ppCh = *iter;
			iter ++;
			pChMgr->NextSearchIterPostion= iter;
		}
	}
	else
	{
		*ppCh = *iter;
		iter ++;
		pChMgr->NextSearchIterPostion= iter;
	}
	CbSynSipCommonMutexUnLock(pChMgr->pChanMgrLock);
	return result;
}
//added by netwolf end
//Set Channels State for All
//当网络等情况出现异常时，对相应通道状态进行统一设置
void  SipChMgrSetChannelsState(IN int nBId, IN ESipChState	eState)
{
	list<SipChannel*>::iterator iter;
	SipChannelMgr* pChMgr  = g_pSipCardMgr->hChMgr;
	if(pChMgr->lstChannel.size() <= 0)
		return;
	
	CbSynSipCommonMutexLock(pChMgr->pChanMgrLock);
	{
		iter = pChMgr->lstChannel.begin();
		while(iter != pChMgr->lstChannel.end())
		{
			if(GetBoardId((*iter)->dwID) == nBId)
			{
				//如果是改变板卡注册后的状态，则要考虑单通道是否原先有注册
				if(eState == e_SIP_CHANNEL_REGING || eState == e_SIP_CHANNEL_REGFAILED)
				{
					if((*iter)->SipChRegInfo.nChRegId >= 0 && (*iter)->SipChRegInfo.isUpdateRegister)
						;
					else
						SipChSetCurrentState(*iter, eState, TRUE);
				}
				else
					SipChSetCurrentState(*iter, eState, TRUE);
			}
			iter ++;
		}
	}
	CbSynSipCommonMutexUnLock(pChMgr->pChanMgrLock);

	return;
}

//给每个通道板卡注册失败的原因
void SipSetChFailedInfo(IN int nBId, IN char* pszFailedInfo)
{
	list<SipChannel*>::iterator iter;
	SipChannelMgr* pChMgr  = g_pSipCardMgr->hChMgr;
	if(pChMgr->lstChannel.size() <= 0)
		return;
	
	CbSynSipCommonMutexLock(pChMgr->pChanMgrLock);
	{
		iter = pChMgr->lstChannel.begin();
		while(iter != pChMgr->lstChannel.end())
		{
			if(GetBoardId((*iter)->dwID) == nBId)
			{
				SipChannel* pSipCh = (*iter);
				if(pSipCh->SipChRegInfo.nChRegId >= 0 && pSipCh->SipChRegInfo.isUpdateRegister)
					;
				else
					strcpy(pSipCh->SipChRegInfo.szChRegFaileInfo,pszFailedInfo);
			}
			iter ++;
		}
	}
	CbSynSipCommonMutexUnLock(pChMgr->pChanMgrLock);

	return;
}
//将对应的一组Active Call终止,将其移到Pending CallObj中,用于处理网络错误等事件.
void SipCallMgrTerminateCalls(IN int nBId, IN ESipCallStateChgRs eReason)
{
	SipCallMgr*				pCallMgr	= (SipCallMgr*)g_pSipCardMgr->hCallMgr;
	SipCall*				pCall		= NULL;
	SynSipCallHandle		hCurrCall	= NULL;
	int						dwChid		= 0;
	map<int, SynSipCallHandle>::iterator 	iter;
	map<int, SynSipCallHandle>::iterator 	iterTemp;	

	if(pCallMgr == NULL)
		return;

	CbSynSipCommonMutexLock(pCallMgr->pMgrMutex);
	{
		// 进行Active => Pending迁移
		iter = pCallMgr->mapActiveCall.begin();		
		while(iter != pCallMgr->mapActiveCall.end())
		{
			hCurrCall = iter->second;			
			pCall = (SipCall*)hCurrCall;

			if (!ValidateAppCh(pCall->nAppCh))
				continue;
			
			if(GetBoardId(pCall->nAppCh) == nBId)
			{
				SipCallTerminate(iter->second, eReason);
				iterTemp = iter;				
				pCall->nAppCh = -1;				
				++iter;				
				pCallMgr->mapActiveCall.erase(iterTemp);				
				pCallMgr->lstPendingCall.push_back(hCurrCall);		
			}
			else
			{
				++iter;
			}
		}
	}
	CbSynSipCommonMutexUnLock(pCallMgr->pMgrMutex);
	CbSipLogEx(INFO1, "CallMgr: remove active call ok\n");
	return;	
}


int SipChMgrConstruct(IN  ULONG count, OUT SipChannelMgr**	ppChMgr)
{
	SipChannelMgr*	pmgr = NULL;

	pmgr = new SipChannelMgr;
	if(NULL == pmgr)
		return -1;

	pmgr->pChanMgrLock = CbSynSipCommonMutexInit();
	pmgr->bInitialized = FALSE;
	(*ppChMgr) = pmgr;

	return 0;
}

void  SipChMgrDestruct(IN SipChannelMgr* pChMgr)
{
	if(NULL == pChMgr)
		return;

	if(0 < pChMgr->lstChannel.size())
	{
		list<SipChannel*>::iterator iter;
		iter = pChMgr->lstChannel.begin();
		while(iter != pChMgr->lstChannel.end())
		{
			if(NULL != *iter)
			{
				SipChDestruct(*iter);
				free(*iter);
				(*iter) = NULL;
			}
			iter ++;
		}
		pChMgr->lstChannel.clear();
	}

	CbSynSipCommonMutexDestory(pChMgr->pChanMgrLock);
	pChMgr->pChanMgrLock=NULL;

	delete(pChMgr); 
	pChMgr = NULL;

	return;
}

int SipChMgrCreateCh(IN  SipChannelMgr*	pChMgr, IN int nCh)
{
	SipChannel*	 pNewChannel = NULL;

	if(NULL==pChMgr ||nCh<0)	return -1;

	pNewChannel = new SipChannel;
	if(NULL == pNewChannel)		return -1;

	SipChInitialize(pNewChannel, nCh);

	CbSynSipCommonMutexLock(pChMgr->pChanMgrLock);
	pChMgr->lstChannel.push_back(pNewChannel);
	pChMgr->NextSearchIterPostion = pChMgr->lstChannel.begin();
	pChMgr->bInitialized=TRUE;
	CbSynSipCommonMutexUnLock(pChMgr->pChanMgrLock);

	return 0;
}


int SipChMgrFindCh(IN SipChannelMgr* pChMgr, IN int nCh,OUT SipChannel** ppCh)
{
	int		result = 0;
	BOOL	isFound = FALSE;
	
	if(NULL==pChMgr || nCh<0)
		return -1;

	CbSynSipCommonMutexLock(pChMgr->pChanMgrLock);
	
	list<SipChannel*>::iterator	iter;
	for(iter = pChMgr->lstChannel.begin(); iter != pChMgr->lstChannel.end(); iter++)
	{
		if((*iter)->dwID == nCh)
		{
			isFound = TRUE;
			break;
		}
	}

	if(isFound)
	{
		*ppCh = *iter;
	}
	else
	{
		result = FALSE;
	}

	CbSynSipCommonMutexUnLock(pChMgr->pChanMgrLock);

	return result;
}

int SipChMgrFindSipChByRegId(IN int nRegId, OUT SipChannel** ppCh)
{
	int		result = 0;
	BOOL	isFound = FALSE;

	SipChannelMgr* pChMgr = g_pSipCardMgr->hChMgr;

	CbSynSipCommonMutexLock(pChMgr->pChanMgrLock);
	
	list<SipChannel*>::iterator	iter;
	for(iter = pChMgr->lstChannel.begin(); iter != pChMgr->lstChannel.end(); iter++)
	{
		if((*iter)->SipChRegInfo.nChRegId == nRegId)
		{
			isFound = TRUE;
			break;
		}
	}

	if(isFound)
	{
		*ppCh = *iter;
	}
	else
	{
		for(iter = pChMgr->lstChannel.begin(); iter != pChMgr->lstChannel.end(); iter++)
		{
			if((*iter)->SipChRegInfo.nChOldRegId == nRegId)
			{
				isFound = TRUE;
				break;
			}
		}
		if(isFound)
		{
			*ppCh = *iter;
		}
		else
			result = -1;
	}

	CbSynSipCommonMutexUnLock(pChMgr->pChanMgrLock);
	return result;

}

int SipChMgrFindSipChByUsername(IN LPCSTR szUsername, IN LPCSTR szRegSrvAddr, OUT SipChannel** ppCh,char *szContact)
{
	int		result = 0;
	BOOL	isFound = FALSE;
	char	szSvrAddr[512];
	/* +++ start +++Add by jince problem: DS-8426 增加contact判断 */
    char    szContact_Svr[512];
	memset(szContact_Svr,0,512);
	/* +++ end +++*/

	if (szUsername == NULL)
		return -1;

	SipChannelMgr* pChMgr = g_pSipCardMgr->hChMgr;

	CbSynSipCommonMutexLock(pChMgr->pChanMgrLock);
	sprintf(szSvrAddr,"%s:5060",szRegSrvAddr);
	/* +++ start +++Add by jince problem: DS-8426 增加contact判断 */
	if( NULL == szContact )
	{
	    szContact = szContact_Svr;
	}
	else
	{
	    sprintf(szContact_Svr,"%s:5060",szContact);
	}
	/*+++ end +++*/
	list<SipChannel*>::iterator	iter;
	for(iter = pChMgr->lstChannel.begin(); iter != pChMgr->lstChannel.end(); iter++)
	{
		if(strcmp((*iter)->SipChRegInfo.szChUserName,szUsername)==0 
 			&& ( (strcmp((*iter)->SipChRegInfo.szChServerAddress,szRegSrvAddr)==0
 					|| strcmp((*iter)->SipChRegInfo.szChServerAddress,szSvrAddr)==0)
				  /* +++ start +++Add by jince problem: DS-8426 增加contact判断 */
					 || (strcmp((*iter)->SipChRegInfo.szChServerAddress,szContact)==0
 					 ||strcmp((*iter)->SipChRegInfo.szChServerAddress,szContact_Svr)==0))
				/* +++ end +++*/
			&& (*iter)->nDirection != 1)
			{			
				isFound = TRUE;
				break;
			}
		if (Cfg.SipCfg.nUseGroupByIp)
		{
			if ((strcmp((*iter)->SipChRegInfo.szChServerAddress,szRegSrvAddr)==0
 					|| strcmp((*iter)->SipChRegInfo.szChServerAddress,szSvrAddr)==0)
				&& (*iter)->nDirection != 1)
			{
				isFound = TRUE;
				break;
			}
		}
	}	
	if(isFound)
	{
		*ppCh = *iter;
	}
	else
	{
		//+++start+++ added by netwolf for OS-301,查找空闲通道忽略用户名
		if(Cfg.SipCfg.nIgnoreUserName == 1)
		{
			for(iter = pChMgr->lstChannel.begin(); iter != pChMgr->lstChannel.end(); iter++)
			{
				if( ( (strcmp((*iter)->SipChRegInfo.szChServerAddress,szRegSrvAddr)==0
 						|| strcmp((*iter)->SipChRegInfo.szChServerAddress,szSvrAddr)==0)
						/* +++ start +++Add by jince problem: DS-8426 增加contact判断 */
						|| (strcmp((*iter)->SipChRegInfo.szChServerAddress,szContact)==0
 						||strcmp((*iter)->SipChRegInfo.szChServerAddress,szContact_Svr)==0))
						/* +++ end +++*/
					&& (*iter)->nDirection != 1)
				{			
					isFound = TRUE;
					break;
				}

			}

			if(isFound)
			{
				*ppCh = *iter;
			}
			else
			{
				result = -1;
			}
			//+++ end +++ added by netwolf for OS-301,查找空闲通道忽略用户名
		}
		else
		{
			result = -1;
		}
		
	}

	CbSynSipCommonMutexUnLock(pChMgr->pChanMgrLock);
	return result;

}

ESipChState SetInitState(int nCh)
{
	int nBid = GetBoardId(nCh);
	if (Cfg.SipCfg.IpCfg[nBid].bRegister)
		return e_SIP_CHANNEL_UNUSABLE;
	return	e_SIP_CHANNEL_IDLE;

}

//===============########    Hw Channel  ########======================//
void SipChInitialize(IN SipChannel* pCh , IN int nCh)
{
	int i;
	if(NULL == pCh)
	{
		CbSipLogEx(ERR, "Ch: the paramer is invalid(ChObj=0x%x)\n",pCh);
		return;
	}

	pCh->dwID = nCh;
	pCh->eState = SetInitState(nCh);
	/* +++ start +++ add by jince problem:Q5321-90 */
	pCh->PreState = e_SIP_CHANNEL_UNINITIALIZE;
	/* +++ end +++ 2012.12.19 */
	pCh->pChanLock = CbSynSipCommonMutexInit();
	pCh->bEnCallerStr = FALSE;
	pCh->bEnUserNameStr = FALSE;
	pCh->bEnIpAddr = FALSE;
	pCh->bForward = FALSE;
	pCh->bStopTxDtmf = FALSE; //add by wza 2007.11.1

	memset(pCh->SipChRegInfo.szChDisplayName, 0 ,MAX_SIPIP_ADDR_LENGTH);
	memset(pCh->SipChRegInfo.szChServerAddress,0,MAX_SIPIP_ADDR_LENGTH);
	memset(pCh->SipChRegInfo.szChUserName,0,MAX_SIPIP_ADDR_LENGTH);
	memset(pCh->SipChRegInfo.szChPassword,0,MAX_SIPIP_ADDR_LENGTH);
	memset(pCh->SipChRegInfo.szChRealm,0,MAX_SIPIP_ADDR_LENGTH);
	memset(pCh->SipChRegInfo.szChLocalIdentity,0,MAX_SIPIP_ADDR_LENGTH);
	memset(pCh->SipChRegInfo.szChRegFaileInfo,0,MAX_SIPIP_ADDR_LENGTH);
	/* +++ start +++ add by jince problem:OS-3812 */
	memset(pCh->SipChRegInfo.szChOutBoundProxyAddr,0,MAX_SIPIP_ADDR_LENGTH);
	memset(pCh->SipChRegInfo.szChAuthUserName,0,MAX_SIPIP_ADDR_LENGTH);
	/* +++ end +++ 2013.11.7 */
	pCh->SipChRegInfo.nChRegId = -1;
	/* +++ start +++ add by jince problem:Q5315-32 问题35
	虽然nChOldRegId会在注册失败的时候赋值，但是还有很多函数会
	在赋值之前会使用这个参数 */
	pCh->SipChRegInfo.nChOldRegId = -1;
	pCh->SipChRegInfo.isUnResponseRegisterFailed = FALSE;
	/* +++ end +++ */
	pCh->SipChRegInfo.nChRegExpires = 0;
	pCh->SipChRegInfo.bChUnRegistering = FALSE;
	pCh->SipChRegInfo.nChRetryRegCount = 0;
	pCh->nDirection = 2;
	pCh->SipChRegInfo.nMultiChReg = 0;
	pCh->SipChRegInfo.nChBegin = -1;
	pCh->SipChRegInfo.nChEnd = -1;
	pCh->SipChRegInfo.isUpdateRegister = FALSE;
	pCh->nSipPendingReason = -1;
	pCh->nCurrPayload = -1;
	pCh->nIPSideSendTone = 0;
	pCh->nInviteheadernum = 0;
	pCh->bBindFlag = FALSE;
	for (i = 0; i < MAX_USER_INVITE_HEADER; i++)
    {
		memset(pCh->stInviteheader[i].szInviteHeaderName,0,512);
		memset(pCh->stInviteheader[i].szInviteHeaderValue,0,512);
    }
	memset(pCh->szCaller, 0, sizeof(char)*MAX_SIPIP_ADDR_LENGTH);
	memset(pCh->szForwardUri, 0, sizeof(char)*MAX_SIPIP_ADDR_LENGTH);
	memset(pCh->szUserName,0,sizeof(char)*MAX_SIPIP_ADDR_LENGTH);
	memset(pCh->szStunPublicAdd,0,sizeof(char)*MAX_SIPIP_ADDR_LENGTH);
	return;
}


void SipChDestruct(IN SipChannel* pCh)
{
	if(NULL == pCh)
	{
		CbSipLogEx(ERR, "Ch: the paramer is invalid(ChObj=0x%x)\n",pCh);
		return;
	}

	CbSynSipCommonMutexDestory(pCh->pChanLock);
	pCh->pChanLock=NULL;

	return;
}

ESipChState  SipChGetCurrentState(IN SipChannel* pCh, IN BOOL bNeedLock)
{
	ESipChState	eCurrentState;
	SmartLock smtLock(&csSipGlobalLock);
	if(NULL == pCh)
	{
		CbSipLogEx(ERR, "Ch: the paramer is invalid(ChObj=0x%x)\n",pCh);
		return e_SIP_CHANNEL_UNINITIALIZE;
	}
	if(bNeedLock)	
	{
		//EnterCriticalSection(&csSipGlobalLock);
		smtLock.SLock();
	}
	CbSynSipCommonMutexLock(pCh->pChanLock);
	eCurrentState = pCh->eState;
	CbSynSipCommonMutexUnLock(pCh->pChanLock);
	if(bNeedLock)
	{
		//LeaveCriticalSection(&csSipGlobalLock);
		smtLock.SUnLock();
	}
	return eCurrentState;
}

void SipChSetCurrentState(IN SipChannel* pCh, IN ESipChState eState,IN BOOL bClearTime)
{
	BOOL bIdleToLock = FALSE;
	BOOL bLockToIdle = FALSE;
	BOOL bUnusableToIdle = FALSE;
	BOOL bIdleToUnusable = FALSE;
	BOOL bTalkToLock = FALSE;	//added by netwolf for gw,呼叫转移时不能把通道状态变为idle
	PCH_INFO pChInfo = &Board[pAppCh[pCh->dwID].nBId].pCh[pAppCh[pCh->dwID].nBCh];
	if(NULL == pCh)
	{
		CbSipLogEx(ERR, "Ch: the paramer is invalid(ChObj=0x%x)\n",pCh);
		return;
	}
	CbSynSipCommonMutexLock(pCh->pChanLock);

	if((pCh->eState==e_SIP_CHANNEL_IDLE) && (e_SIP_CHANNEL_LOCK==eState))
	{
		bIdleToLock = TRUE;
		if(TRUE == bClearTime)
			SipCbClearStateTimeCount(pCh->dwID);
		else
			SipCbSkipStateTimeCount(pCh->dwID);
		CbSipLogEx(INFO1, "Call: state changed(IDLE->LOCK,chid=%04d)\n",pCh->dwID);
	}
	else if((pCh->eState==e_SIP_CHANNEL_LOCK) && (e_SIP_CHANNEL_IDLE==eState))
	{
		bLockToIdle = TRUE;		
		SipCbClearStateTimeCount(pCh->dwID);
		CbSipLogEx(INFO1, "Call: state changed(LOCK->IDLE,chid=%04d)\n",pCh->dwID);
	}
	else if((pCh->eState==e_SIP_CHANNEL_IDLE) 
		&& (e_SIP_CHANNEL_UNUSABLE==eState 
			|| e_SIP_CHANNEL_REGING==eState
			|| e_SIP_CHANNEL_REGFAILED==eState))
	{
		bIdleToUnusable = TRUE;		
		SipCbClearStateTimeCount(pCh->dwID);
		CbSipLogEx(INFO1, "Call: state changed(IDLE->UNUSABLE,chid=%04d)\n",pCh->dwID);
	}
	else if((e_SIP_CHANNEL_UNUSABLE==pCh->eState 
			|| e_SIP_CHANNEL_REGING==pCh->eState
			|| e_SIP_CHANNEL_REGFAILED==pCh->eState)
			&& (e_SIP_CHANNEL_IDLE==eState))
	{
		bUnusableToIdle = TRUE;		
		SipCbClearStateTimeCount(pCh->dwID);
		CbSipLogEx(INFO1, "Call: state changed(UNUSABLE->IDLE,chid=%04d)\n",pCh->dwID);
	}
	else if((pCh->eState==e_SIP_CHANNEL_USED) 
		&& (e_SIP_CHANNEL_UNUSABLE==eState 
			|| e_SIP_CHANNEL_REGING==eState
			|| e_SIP_CHANNEL_REGFAILED==eState))
	{
		bIdleToUnusable = TRUE;		
		SipIcHangup(pChInfo);
		SipCbClearStateTimeCount(pCh->dwID);
		CbSipLogEx(INFO1, "Call: state changed(UNUSABLE->IDLE,chid=%04d)\n",pCh->dwID);
	}
	//+++start+++ added by netwolf for gw,呼叫转移时不能把通道状态变为idle
	else if((pCh->eState == e_SIP_CHANNEL_USED) && (e_SIP_CHANNEL_LOCK==eState))
	{
		bTalkToLock = TRUE;
		CbSipLogEx(INFO1, "Call: state changed(USED->LOCK,chid=%04d)\n",pCh->dwID);
	}
	//+++ end +++ added by netwolf for gw,呼叫转移时不能把通道状态变为idle

	// 仅需要对通道Lock的事件做出判断即可，其他事件由Call对象负责
	if((-1<(int)pCh->dwID) && (NO_EVENT!=nEventWorkMode)) 
	{
		if(bIdleToLock)
		{
			DWORD dw = S_CALL_STANDBY;
			dw <<= 16;
			dw |= S_CALL_LOCKED;
			printf("set S_CALL_LOCKED line %d\n", __LINE__);
			EventFilter(E_CHG_ChState, pCh->dwID, dw);
			CbSipLogEx(INFO1, "SipCh: state changed(bIdleToLock,chid=%04d,event=0x%x)\n",pCh->dwID,dw);
		}
		else if(bLockToIdle)
		{
			DWORD dw = S_CALL_LOCKED;
			dw <<= 16;
			dw |= S_CALL_STANDBY;
			printf("set S_CALL_LOCKED line %d\n", __LINE__);
			EventFilter(E_CHG_ChState, pCh->dwID, dw);
			CbSipLogEx(INFO1, "SipCh: state changed(bLockToIdle,chid=%04d,event=0x%x)\n", pCh->dwID,dw);
		}
		else if(bIdleToUnusable) //非通话通道由Call触发
		{
			//DWORD dw = e_SIP_CHANNEL_IDLE;
			DWORD dw = SipUtilsEnum2Enum(pCh->eState, cvA3State2);
			dw <<= 16;
			//dw |= S_CALL_VOIP_CHANNEL_UNUSABLE;
			dw |= SipUtilsEnum2Enum(eState, cvA3State2);
			EventFilter(E_CHG_ChState, pCh->dwID, dw);
			CbSipLogEx(INFO1, "SipCh: state changed(bIdleToUnusable,chid=%04d,event=0x%x)\n", pCh->dwID,dw);
		}
		else if(bUnusableToIdle)
		{
			//DWORD dw = e_SIP_CHANNEL_IDLE;
			DWORD dw = SipUtilsEnum2Enum(pCh->eState, cvA3State2);
			dw <<= 16;
			//dw |= S_CALL_VOIP_CHANNEL_UNUSABLE;
			dw |= SipUtilsEnum2Enum(eState, cvA3State2);
			EventFilter(E_CHG_ChState, pCh->dwID, dw);
			CbSipLogEx(INFO1, "SipCh: state changed(bUnusableToIdle,chid=%04d,event=0x%x)\n", pCh->dwID,dw);
		}
		//+++start+++ added by netwolf for gw,呼叫转移时不能把通道状态变为idle
		else if(bTalkToLock)
		{
			//DWORD dw = e_SIP_CHANNEL_IDLE;
			DWORD dw = SipUtilsEnum2Enum(pCh->eState, cvA3State2);
			dw <<= 16;
			//dw |= S_CALL_VOIP_CHANNEL_UNUSABLE;
			dw |= S_CALL_LOCKED;
			printf("set S_CALL_LOCKED line %d\n", __LINE__);
			EventFilter(E_CHG_ChState, pCh->dwID, dw);
			CbSipLogEx(INFO1, "SipCh: state changed(bTalkToLock,chid=%04d,event=0x%x)\n", pCh->dwID,dw);
		}
		//+++ end +++ added by netwolf for gw,呼叫转移时不能把通道状态变为idle
	}
	pCh->eState = eState;

	CbSynSipCommonMutexUnLock(pCh->pChanLock);

	return;
}

int	SipChGetCallerId(IN SipChannel* pSipCh, IN BOOL* pbEnCallerStr,IN int nCallerStrLen,IN char* pszCallerStr) /*>=256*/
{
	int	nActualSize = -1;

	CbSynSipCommonMutexLock(pSipCh->pChanLock);

	if( pSipCh->eState == e_SIP_CHANNEL_UNUSABLE || pSipCh->eState == e_SIP_CHANNEL_UNINITIALIZE
		|| pSipCh->eState == e_SIP_CHANNEL_REGFAILED)
	{
		CbSynSipCommonMutexUnLock(pSipCh->pChanLock);		
		CbSipLogEx(ERR, "Ch: the channel is unusable(ChObj=0x%x)\n",pSipCh);
		return -1;
	}

	if(pSipCh->bEnCallerStr)
	{
		if(NULL == pszCallerStr)
		{
			CbSynSipCommonMutexUnLock(pSipCh->pChanLock);

			CbSipLogEx(ERR, "Ch: the caller string is null(chid=%04d)\n",pSipCh->dwID);

			return -1;
		}
		else
		{
			nActualSize = strlen(pSipCh->szCaller)+1;
			if(nCallerStrLen < nActualSize)
			{
				CbSynSipCommonMutexUnLock(pSipCh->pChanLock);
				CbSipLogEx(ERR, "Ch: the buffer is small(chid=%04d,len=%d)\n",pSipCh->dwID,nCallerStrLen);			
				return -1;
			}
			else
			{
				CbSynSipCommonStrncpy(pszCallerStr, pSipCh->szCaller, nActualSize-1);
			}
		}
	}
	*pbEnCallerStr = pSipCh->bEnCallerStr;
	CbSynSipCommonMutexUnLock(pSipCh->pChanLock);
	
	return 0;
}

//Get/Set Forwarding Uri String
int SipChGetForward(IN SipChannel* pCh, IN BOOL* pbForwardFlag, IN int nForwardStrLen,IN char* pszForwardUri) /*>=256*/
{
	int		nActualSize = -1;

	if(NULL==pCh || NULL==pbForwardFlag)
	{
		CbSipLogEx(ERR, "Ch: the paramer is invalid(ChObj=0x%x)\n",pCh);
		return -1;
	}


	CbSynSipCommonMutexLock(pCh->pChanLock);

	if( e_SIP_CHANNEL_UNUSABLE == pCh->eState || 
		e_SIP_CHANNEL_UNINITIALIZE == pCh->eState
		|| e_SIP_CHANNEL_REGFAILED == pCh->eState)
	{
		CbSynSipCommonMutexUnLock(pCh->pChanLock);

		CbSipLogEx(ERR, "Ch: the channel is unusable(ChObj=0x%x)\n",pCh);
		return -1;
	}

	if(pCh->bForward)
	{
		if(NULL == pszForwardUri)
		{
			CbSynSipCommonMutexUnLock(pCh->pChanLock);

			CbSipLogEx(ERR, "Ch: the forward string is null(chid=%04d)\n",pCh->dwID);
			return -1;
		}
		else
		{
			nActualSize = strlen(pCh->szForwardUri)+1;
			if(nForwardStrLen < nActualSize)
			{
				CbSynSipCommonMutexUnLock(pCh->pChanLock);

				CbSipLogEx(ERR, "Ch: the buffer is small(chid=%04d,len=%d)\n",pCh->dwID,nForwardStrLen);			
				return -1;
			}
			else
			{
				CbSynSipCommonStrncpy(pszForwardUri, pCh->szForwardUri, nActualSize-1);
			}
		}
	}

	*pbForwardFlag = pCh->bForward;

	CbSynSipCommonMutexUnLock(pCh->pChanLock);
	
	return 0;
}
int SipChGetForwardContact(IN SipChannel* pCh, IN LPCSTR pszForwardStr,char* pszRtnValue)
{
	int	 result = 0;
	char strUri[MAX_SIPIP_ADDR_LENGTH] = {'\0'};
	int	 nBid = -1;
	int  nCurRegId = 0;
	SipChannel*	pChObj = NULL;
	char szServerAddress[MAX_SIPIP_ADDR_LENGTH];


	if(NULL == pCh)
	{
		CbSipLogEx(ERR, "Ch: the paramer is invalid(ChObj=0x%x)\n",pCh);
		return -1;
	}

	nBid = GetBoardId(pCh->dwID);
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->dwID, &pChObj);
	if(result!=0 || pChObj==NULL)
	{
		CbSipLogEx(ERR, "LC: channel(chid=%04d) is invalid in SipCallLegDialOut\n",pCh->dwID);
		return -1;
	}

	if (pChObj->SipChRegInfo.nChRegId > 0)
	{
		nCurRegId = pChObj->SipChRegInfo.nChRegId;
		strncpy(szServerAddress,pChObj->SipChRegInfo.szChServerAddress,MAX_SIPIP_ADDR_LENGTH);
	}
	//+++start+++ added by xudong for call redirect,2013.03.28
	else if (pChObj->SipChRegInfo.nChRegId == -2)
	{
		nCurRegId = 1;
		strncpy(szServerAddress,pChObj->SipChRegInfo.szChServerAddress,MAX_SIPIP_ADDR_LENGTH);
	}
	//+++ end +++ added by xudong for call redirect,2013.03.28
	else
	{ 
	
		nCurRegId = Cfg.SipCfg.IpCfg[nBid].nRegId;
		strncpy(szServerAddress,Cfg.SipCfg.IpCfg[nBid].szRegServerAddress,MAX_SIPIP_ADDR_LENGTH);
	
	}

	CbSynSipCommonMutexLock(pCh->pChanLock);

	if( e_SIP_CHANNEL_UNUSABLE == pCh->eState || 
		e_SIP_CHANNEL_UNINITIALIZE == pCh->eState
		|| e_SIP_CHANNEL_REGFAILED == pCh->eState)
	{
		CbSynSipCommonMutexUnLock(pCh->pChanLock);
		
 		CbSipLogEx(ERR, "Ch: the channel is unusable(ChObj=0x%x)\n",pCh);		
		return -1;
	}


	if(NULL == pszForwardStr )
	{
		CbSynSipCommonMutexUnLock(pCh->pChanLock);

		CbSipLogEx(ERR, "Ch: the forward string is null(chid=%04d)\n",pCh->dwID);
		return -1;
	}
	else
	{
		if(nCurRegId > 0) //检查Forward部分
		{
			//Check the Dial is IP-Address?
			if(TRUE == TransportISIpV4(pszForwardStr) || TRUE == CbIsIPv6(pszForwardStr))
				CbSynSipCommonUpdateUriScheme(pszForwardStr, strUri);
			else
			{
				CbSynSipCommonUpdateHostScheme(pszForwardStr, szServerAddress, strUri);
			}
		}
		else
		{
			CbSynSipCommonUpdateUriScheme(pszForwardStr, strUri);
		}
			
		if(0 != CbSynSipCommonCheckUrl(strUri))
		{
			CbSynSipCommonMutexUnLock(pCh->pChanLock);

			CbSipLogEx(ERR, "Ch: the invalid forward uri\n");
			return -1;
		}

		CbSynSipCommonStrncpy(pszRtnValue, strUri, MAX_SIPIP_ADDR_LENGTH-1);
	}


	CbSynSipCommonMutexUnLock(pCh->pChanLock);

	return result;
}
int SipChSetForward(IN SipChannel* pCh, IN BOOL bForwardFlag, IN LPCSTR pszForwardStr) /*<256*/
{
	int	 result = 0;
	char strUri[MAX_SIPIP_ADDR_LENGTH] = {'\0'};
	int	 nBid = -1;
	int  nCurRegId = 0;
	SipChannel*	pChObj = NULL;
	char szServerAddress[MAX_SIPIP_ADDR_LENGTH];


	if(NULL == pCh)
	{
		CbSipLogEx(ERR, "Ch: the paramer is invalid(ChObj=0x%x)\n",pCh);
		return -1;
	}

	nBid = GetBoardId(pCh->dwID);
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->dwID, &pChObj);
	if(result!=0 || pChObj==NULL)
	{
		CbSipLogEx(ERR, "LC: channel(chid=%04d) is invalid in SipCallLegDialOut\n",pCh->dwID);
		return -1;
	}

	if (pChObj->SipChRegInfo.nChRegId > 0)
	{
		nCurRegId = pChObj->SipChRegInfo.nChRegId;
		strncpy(szServerAddress,pChObj->SipChRegInfo.szChServerAddress,MAX_SIPIP_ADDR_LENGTH);
	}
	else
	{ 
	
		nCurRegId = Cfg.SipCfg.IpCfg[nBid].nRegId;
		strncpy(szServerAddress,Cfg.SipCfg.IpCfg[nBid].szRegServerAddress,MAX_SIPIP_ADDR_LENGTH);
	
	}

	CbSynSipCommonMutexLock(pCh->pChanLock);

	if( e_SIP_CHANNEL_UNUSABLE == pCh->eState || 
		e_SIP_CHANNEL_UNINITIALIZE == pCh->eState
		|| e_SIP_CHANNEL_REGFAILED == pCh->eState)
	{
		CbSynSipCommonMutexUnLock(pCh->pChanLock);
		
 		CbSipLogEx(ERR, "Ch: the channel is unusable(ChObj=0x%x)\n",pCh);		
		return -1;
	}

	if(bForwardFlag)
	{
		if(NULL == pszForwardStr )
		{
			CbSynSipCommonMutexUnLock(pCh->pChanLock);

			CbSipLogEx(ERR, "Ch: the forward string is null(chid=%04d)\n",pCh->dwID);
			return -1;
		}
		else
		{
			if(nCurRegId > 0) //检查Forward部分
			{
				//Check the Dial is IP-Address?
				if(TRUE == TransportISIpV4(pszForwardStr) || TRUE == CbIsIPv6(pszForwardStr))
					CbSynSipCommonUpdateUriScheme(pszForwardStr, strUri);
				else
				{
					CbSynSipCommonUpdateHostScheme(pszForwardStr, szServerAddress, strUri);
				}
			}
			else
			{
				CbSynSipCommonUpdateUriScheme(pszForwardStr, strUri);
			}
			
			if(0 != CbSynSipCommonCheckUrl(strUri))
			{
				CbSynSipCommonMutexUnLock(pCh->pChanLock);

				CbSipLogEx(ERR, "Ch: the invalid forward uri\n");
				return -1;
			}

			CbSynSipCommonStrncpy(pCh->szForwardUri, strUri, MAX_SIPIP_ADDR_LENGTH-1);
		}
	}
	
	pCh->bForward = bForwardFlag;

	CbSynSipCommonMutexUnLock(pCh->pChanLock);

	return result;
}

// +++Start+++ added by hunnad for autodialresult,2007.12.11
/**********************************************************************************
* 设置呼叫原因并改变呼叫状态
* --------------------------------------------------------------------------------
* Note: 
*	 1) 
*
*
*********************************************************************************/
int	SipCallSetAutoDialResultAndState(IN  SynSipCallHandle		hCall,
												 IN  ESipCallState			eState,
												 IN  ESipCallStateChgRs		eReason,
												 IN  int					dwDialResult,
												 IN  int					dwFailReason)
{
	int	result = 0;
	SipCall* pCall = (SipCall*)hCall;
	
	if(NULL==pCall || TRUE!=pCall->bInitialized)
		return -1;
	
	CbSynSipCommonMutexLock(pCall->pMutexLock);
	SipCbSetAutoDialResult(pCall->nAppCh, dwDialResult, dwFailReason);
	SipCallSetCurrState(hCall, eState, eReason, FALSE);
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);
	
	return 0;
}
// +++End+++ added by hunnad for autodialresult,2007.12.11


int	SipChGetUserName(IN SipChannel* pSipCh, OUT BOOL* pbEnUserNameStr,IN int nUserNameStrLen,OUT char* pszUserName) /*>=256*/
{
	int	nActualSize = -1;

	CbSynSipCommonMutexLock(pSipCh->pChanLock);

	/*判断通道状态*/
	if( pSipCh->eState == e_SIP_CHANNEL_UNUSABLE || pSipCh->eState == e_SIP_CHANNEL_UNINITIALIZE
		|| pSipCh->eState == e_SIP_CHANNEL_REGFAILED)
	{
		CbSynSipCommonMutexUnLock(pSipCh->pChanLock);		
		CbSipLogEx(ERR, "Ch: the channel is unusable(ChObj=0x%x)\n",pSipCh);
		return -1;
	}
	/*如果UserName已经被指定*/
	if(pSipCh->bEnUserNameStr)
	{
		if(NULL == pszUserName)
		{
			CbSynSipCommonMutexUnLock(pSipCh->pChanLock);

			CbSipLogEx(ERR, "Ch: the username string is null(chid=%04d)\n",pSipCh->dwID);

			return -1;
		}
		else
		{
			nActualSize = strlen(pSipCh->szUserName)+1;
			if(nUserNameStrLen < nActualSize)
			{
				CbSynSipCommonMutexUnLock(pSipCh->pChanLock);
				CbSipLogEx(ERR, "Ch: the buffer is small(chid=%04d,len=%d)\n",pSipCh->dwID,nUserNameStrLen);			
				return -1;
			}
			else
			{
				CbSynSipCommonStrncpy(pszUserName, pSipCh->szUserName, nActualSize-1);
			}
		}
	}
	*pbEnUserNameStr = pSipCh->bEnUserNameStr;
	CbSynSipCommonMutexUnLock(pSipCh->pChanLock);
	
	return 0;
}




/*add by qiweiguang sc-2325*/
//获得和改变Call状态
int	SipCallGetReferState(IN  SynSipCallHandle hCall, OUT	ESipReferState* peReferState)
{
	SipCall* pCall = (SipCall*)hCall;

	if(NULL==pCall || TRUE!=pCall->bInitialized || NULL==peReferState)
	{
		return -1;
	}
	CbSynSipCommonMutexLock(pCall->pMutexLock);
	{
		*peReferState = pCall->eReferState;
	}
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);

	return 0;
}


ESynsipReturn	SipCallSetReferState(IN SynSipCallHandle	hCall,IN ESipReferState eReferState)
{
	int			result = 0;
	SipCall*	pCall = (SipCall*)hCall;
	BOOL		bErrTransfer = FALSE;
	DWORD		dw = 0;

	if(NULL == pCall || TRUE != pCall->bInitialized)
	{
		return e_SYNSIP_ERROR_BADPARAM;
	}

	if(pCall->eReferState == eReferState)
	{
		CbSipLogEx(INFO1, "Refer: Forbidden Change State(%s->%s,call=0x%x)\n",	\
			SipUtilsEnum2String(pCall->eReferState,cvReferState),	\
			SipUtilsEnum2String(eReferState,cvReferState), pCall);
	}
	else
	{
		if((NO_EVENT!=nEventWorkMode) && (-1<pCall->nAppCh))
		{
			dw = pCall->eReferState;
			dw <<= 16;
			dw |= eReferState;
			EventFilter(E_REFER_Status, pCall->nAppCh, dw);
		}
		SipCbClearStateTimeCount(pCall->nAppCh);
		
		CbSipLogEx(INFO1, "Refer: state changed(%s->%s,call=0x%x,chid=%04d,reason=%s)\n",	\
			SipUtilsEnum2String(pCall->eReferState,cvReferState), SipUtilsEnum2String(eReferState,cvReferState),	\
			pCall, pCall->nAppCh, "REFER");

	}
	pCall->eReferState = eReferState;
	return e_SYNSIP_OK;

}

ESipReferState SipGetReferStateByBody(IN const char* pstrBody)
{
	char strTemp[4] = {0};
	char *pstrTemp = NULL;
	int iCode = 0;
	pstrTemp = (char *)strstr(pstrBody,"SIP/2.0 ");
	if(NULL != pstrTemp)
	{
		pstrTemp = pstrTemp +strlen("SIP/2.0 ");
		strTemp[0] = *pstrTemp;
		strTemp[1] = *(pstrTemp+1);
		strTemp[2] = *(pstrTemp+2);
	}
	iCode = atoi(strTemp);
	if(100 <= iCode && iCode <200)
	{
		if(100 == iCode)
		{
			return e_SIP_REFER_STATE_TRYING;
		}
		if(180 == iCode)
		{
			return e_SIP_REFER_STATE_RINGBACK;
		}
	}
	if(200 == iCode)
	{
		return e_SIP_REFER_STATE_SUCCESSFUL;
	}
	if(300 <= iCode && iCode < 400)
	{
		return e_SIP_REFER_STATE_SUCCESSFUL;
	}
	if(400 <= iCode && iCode < 500)
	{
		return e_SIP_REFER_STATE_FAIL;
	}
	if(500 <= iCode && iCode < 600)
	{
		return e_SIP_REFER_STATE_FAIL;
	}
	if(600 <= iCode && iCode < 700)
	{
		return e_SIP_REFER_STATE_FAIL;
	}
	return e_SIP_REFER_STATE_UNUSABLE;
}

/*add end*/


int	SipChGetIPAddr(IN SipChannel* pSipCh, OUT BOOL* pbEnIPAddr,IN int nIPAddrLen,OUT char* pszIPAddr)
{
	int	nActualSize = -1;

	CbSynSipCommonMutexLock(pSipCh->pChanLock);

	/*判断通道状态*/
	if( pSipCh->eState == e_SIP_CHANNEL_UNUSABLE || pSipCh->eState == e_SIP_CHANNEL_UNINITIALIZE
		|| pSipCh->eState == e_SIP_CHANNEL_REGFAILED)
	{
		CbSynSipCommonMutexUnLock(pSipCh->pChanLock);		
		CbSipLogEx(ERR, "Ch: the channel is unusable(ChObj=0x%x)\n",pSipCh);
		return -1;
	}
	if(pSipCh->bEnIpAddr)
	{
		if(NULL == pszIPAddr)
		{
			CbSynSipCommonMutexUnLock(pSipCh->pChanLock);

			CbSipLogEx(ERR, "Ch: the IPAddr string is null(chid=%04d)\n",pSipCh->dwID);

			return -1;
		}
		else
		{
			nActualSize = strlen(pSipCh->szNewIPAddr)+1;
			if(nIPAddrLen < nActualSize)
			{
				CbSynSipCommonMutexUnLock(pSipCh->pChanLock);
				CbSipLogEx(ERR, "Ch: the buffer is small(chid=%04d,len=%d)\n",pSipCh->dwID,nIPAddrLen);			
				return -1;
			}
			else
			{
				CbSynSipCommonStrncpy(pszIPAddr, pSipCh->szNewIPAddr, nActualSize-1);
			}
		}
	}
	*pbEnIPAddr = pSipCh->bEnIpAddr;
	CbSynSipCommonMutexUnLock(pSipCh->pChanLock);
	
	return 0;
}

void	SipRTPSetRtpSessionHandle(IN	SynSipRTPInfoHangdle	hRTPInfo,
								  IN	RtpSession*			pSession)
{
	RTPInfo*	pRTPInfo = (RTPInfo*)hRTPInfo;
	
	if(NULL==pRTPInfo)
		return;
	
	pRTPInfo->pRtpSession = pSession;
	
	return;
}

ESynsipReturn	SipRTPGetRtpSessionHandle(IN	SynSipRTPInfoHangdle	hRTPInfo,
										  OUT	RtpSession**		ppSession)
{
	RTPInfo*		pRTPInfo = (RTPInfo*)hRTPInfo;
	
	if(NULL==pRTPInfo || NULL==ppSession)
	{
		return e_SYNSIP_ERROR_BADPARAM;
	}
	
	*ppSession = pRTPInfo->pRtpSession;
	
	return e_SYNSIP_OK;
}

NtInt32s	SipRtpSendPackageA(IN SynSipRTPInfoHangdle		hRTPInfo,
							   IN const NtChar*			pszBuffer,
							   IN NtInt32s				nBufferLen)
{
	NtInt32s	nRealWriteLength = 0;
	RTPInfo*	pRTPInfo = (RTPInfo*)hRTPInfo;
	
	if(NULL==pRTPInfo || NULL==pRTPInfo->pRtpSession)
	{
		CbSipLogEx(ERR,"[SipRtpSendPackageA]\n");
		return 0;
	}
	CbSynSipCommonMutexLock(pRTPInfo->pTsMutexLock);
	{
		nRealWriteLength = CbrtpSendWithTsForSession(pRTPInfo->pRtpSession,
			pszBuffer,
			nBufferLen,
			pRTPInfo->dwSendTimestamp); //??可能的互锁		
		
		if(18 == pRTPInfo->nCurrPayload)
			pRTPInfo->dwSendTimestamp += nBufferLen*8;
		else
			pRTPInfo->dwSendTimestamp += nBufferLen;
	}
	CbSynSipCommonMutexUnLock(pRTPInfo->pTsMutexLock);
	return nRealWriteLength; // the number of bytes sent over the network(include RTP Header)
}

NtInt32s	SipRtpRecvPackageA(IN SynSipRTPInfoHangdle	hRTPInfo,							  
							   IN unsigned char*		pInBuffer,
							   IN int				len)
{
	RTPInfo*	pRTPInfo = (RTPInfo*)hRTPInfo;
	NtInt32s	bHaveMoreData = 0;
	NtInt32s	nRealReadLength = 0;
	
	if(NULL==pRTPInfo || NULL==pRTPInfo->pRtpSession)
	{
		CbSipLogEx(ERR,"[SipRtpRecvPackageA]\n");
		return 0;
	}
	nRealReadLength = CbrtpRecvWithTsForSession(pRTPInfo->pRtpSession, 
		(char*)pInBuffer,
		len, 
		pRTPInfo->dwRecvTimestamp,
		&bHaveMoreData);
	
	nRealReadLength = (nRealReadLength>0)?nRealReadLength:len;
	if(!bHaveMoreData)
	{
		if(18 == pRTPInfo->nCurrPayload)
			pRTPInfo->dwRecvTimestamp += nRealReadLength*8;
		else
			pRTPInfo->dwRecvTimestamp += nRealReadLength;
	}
	
	return nRealReadLength;
}
extern BOOL CheckIPForm(const LPSTR lpIPaddr);
char * strrev( char * str )
{
    char *start = str;
	char *left = str;
    char ch;
    while (*str++); /* find end of  string */
    str -= 2;
    while (left < str)
    {
        ch = *left;
        *left++ = *str;
        *str-- = ch;
    }
    return start;
}

/********************************************************************\
 * 字符串的替换  将source中的s1替换成s2
 *-------------------------------------------------------------------
 * result: 替换成功之后的字符串
 * source: 源字符串
 * s1: 被替换的字符串
 * s2: 需要替换的目的字符串
 * 
 * 无返回值
\********************************************************************/
void strReplace(char *result, char *source, char* s1, char *s2)
{
	char *q = NULL;
	char stemp[MAX_SIPIP_ADDR_LENGTH] = {0};

	strncpy(stemp, source, MAX_SIPIP_ADDR_LENGTH);
	while((q = strstr(stemp, s1)) != NULL)
	{
		strncpy(result, stemp, q-stemp);
		result[q-stemp] = '\0';//very important, must attention!
		strcat(result, s2);
		strcat(result, q+strlen(s1));
		strcpy(stemp, result);
	}

	strcpy(result, stemp);    
}


/************************************************************\
 * 获取IP地址和端口号
 *-----------------------------------------------------------
 * src : 源字符串  (输入参数)
 * ipaddr: ip地址  (输出参数)
 * port: 端口      (输出参数)
 *
 * 无返回值
\************************************************************/
void getIPandPort(char *src, char *user, int nlenuser, char *ipaddr, int nlenip, int *port)
{
	char *pstr = NULL, *pstr1 = NULL, *pstr2 = NULL;
	char stempport[MAX_SIPIP_ADDR_LENGTH]  = {0};
	char szTmpaddr[MAX_SIPIP_ADDR_LENGTH]  = {0};

	memset(user, 0, nlenuser);
	memset(ipaddr, 0, nlenip);
	strcpy(szTmpaddr,(LPCSTR)strlwr(src));
	
	pstr = strrchr(szTmpaddr,'@');
	if (pstr == NULL)
	{
		pstr = strstr(szTmpaddr,"sip:");
		if (pstr != NULL)
		{
			pstr += strlen("sip:");
		}
		else
		{
			pstr = strstr(szTmpaddr,"sips:");
			if (pstr != NULL)
			{
				pstr += strlen("sips:");
			}
			else
			{
				pstr = szTmpaddr;
			}
		}
	}
	else
	{
		pstr1 = strstr(szTmpaddr,"sip:");
		if (pstr1 != NULL)
		{
			strncpy(user, pstr1+4, pstr-pstr1-4);
			user[pstr-pstr1-4] = 0;
		}
		else
		{
			pstr1 = strstr(szTmpaddr, "sips:");
			if (pstr1 != NULL)
			{
				strncpy(user, pstr1+5, pstr-pstr1-5);
				user[pstr-pstr1-5] = 0;
			}
			else
			{
				strncpy(user, szTmpaddr, pstr-szTmpaddr);
				user[pstr-szTmpaddr] = 0;
			}
		}
	
		pstr += 1;
	}

	pstr1 = strchr(pstr,':');
	if(pstr1 == NULL)
	{//没有:号 就不要处理端口号了
		pstr1 = strchr(pstr, ';');  //再查找有没有分号
		if (pstr1 == NULL)
		{
			char* pEndStr = strchr(pstr, '>');
			if (pEndStr)
			{
				strncpy(ipaddr, pstr, pEndStr - pstr);
				ipaddr[pEndStr - pstr] = 0;
			}
			else
				strcpy(ipaddr, pstr);

		}
		else  //有分号，再判断右尖括号
		{
			char* pEndStr = strchr(pstr, '>');
			if (pEndStr)
			{
				pstr1 = pstr1 < pEndStr ? pstr1 : pEndStr;
				strncpy(ipaddr, pstr, pstr1 - pstr);
				ipaddr[pstr1 - pstr] = 0;
			}
			else
			{
				strncpy(ipaddr, pstr, pstr1 - pstr);
				ipaddr[pstr1 - pstr] = 0;
			}
		}

	}
	else
	{//有:号  说明有端口号
		strncpy(ipaddr, pstr, pstr1 - pstr);
		ipaddr[pstr1 - pstr] = 0;

		pstr2 = strchr(pstr1, ';');
		if (pstr2 == NULL)
		{//没有分号
			char *pEndStr = strchr(pstr1, '>');
			if (pEndStr)
			{//有>号
				strncpy(stempport, pstr1+1, pEndStr-pstr1-1);  //pstr1+1表示要考虑:号,指针往后移一位
				stempport[pEndStr-pstr1-1] = 0;
			}
			else
			{
				strcpy(stempport, pstr1+1);
			}
		}
		else
		{//有分号
			char *pEndStr = strchr(pstr1, '>');
			if (pEndStr)
			{//有>号
				pstr2 = pstr2 < pEndStr ? pstr2 : pEndStr ;
				strncpy(stempport, pstr1+1, pstr2 - pstr1 - 1);
				stempport[pstr1 - pstr-1] = 0;
			}
			else
			{
				strncpy(stempport, pstr1+1, pstr2 - pstr1-1);
				stempport[pstr2 - pstr1-1] = 0;
			}
		}

		*port = atoi(stempport);
	}

}

int JudgeStunIntranet(char* pRemoteAddr,char *pLocalAddr, char *pLocalMask)
{
	int  port = 0;
	char toipaddr[MAX_SIPIP_ADDR_LENGTH]   = {0};
	char user[MAX_SIPIP_ADDR_LENGTH]   = {0};

	struct in_addr remote,local,mask;

	getIPandPort(pRemoteAddr, user, MAX_SIPIP_ADDR_LENGTH, toipaddr, MAX_SIPIP_ADDR_LENGTH, &port);  //mod by fangbo, 2018-07-08-03  获取IP地址和端口

	CbSipLogEx(INFO1, "JudgeStunIntranet: pstrAddr=%s,toipaddr=%s, port = %d\n",pRemoteAddr,toipaddr);

	if (!CheckIPForm(toipaddr))
	{
		return 0;
	}
	inet_pton(AF_INET, toipaddr, (void *)&remote);
	inet_pton(AF_INET, pLocalAddr, (void *)&local);
	inet_pton(AF_INET, pLocalMask, (void *)&mask);
	if ((local.s_addr&mask.s_addr) != (remote.s_addr&mask.s_addr))
	{
		return 0;
	}
	return 1;
}


/***************************************************************************
* SipSendHold
* ------------------------------------------------------------------------
* Note: 
*   1) 在通话过程中发送On Hold还是Off Hold
*	   
*         
*
***************************************************************************/
int	SipSendHold(IN SipCall* pCall, IN int bHold)
{
	int		result = e_SYNSIP_OK;
	NtChar				szLocalIdentity[MAX_SIPIP_ADDR_LENGTH];
	SynFormatMessage*	pInviteMsg = NULL;
	NtChar				strFrom[MAX_SIPIP_ADDR_LENGTH] = {'\0'};
	NtChar				strTo[MAX_SIPIP_ADDR_LENGTH] = {'\0'};
	NtInt32s			nCurRegId = 0;	
	SipChannel*			pChObj = NULL;
	char				szLocalAddress[MAX_SIPIP_ADDR_LENGTH];
	NtChar				szServerAddress[MAX_SIPIP_ADDR_LENGTH];
	SynSipCallHandle	hCall = NULL;
	char	buf[4096] = {'\0'};
	char *pIP = NULL;
	StunAddress4 g_stunServerAdd;
	NatType nreturn;
	bool preservePort = false;
	bool hairpin = false;
	StunAddress4 stunServerAdd;
	struct in_addr		inaddr;
	struct _tagStunReturnAddr ss; 
	SynSDPMessage* pLocalSDP = NULL;
	int dwRtpPort;
	int nBid;
	//int		nIntranet = 1;//是否在同一个网段
	if(NULL==pCall)
		return e_SYNSIP_ERROR_BADPARAM;

	result = SipGetLocalIdentity(pCall->nAppCh, szLocalIdentity);
	if(e_SYNSIP_OK != result)
	{
	
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg,"Re_invite Failure(ch=%d)",pCall->nAppCh);		
		return result;
	}
	
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCall->nAppCh, &pChObj);
	if(result!=0 || pChObj==NULL)
	{
		CbSipLogEx(ERR, "LC: channel(chid=%d) is invalid in SipCallMake\n", pCall->nAppCh);
		return e_SYNSIP_ERROR_NOTFOUND;
	}

	CbSynSipCommonMutexLock(pCall->pMutexLock);
	{
		result = CbSynSipMsgBuildReInviteInCall(pCall->nDialogID , &pInviteMsg);
		if(e_SYNSIP_OK != result)
		{
			CbSynSipCommonMutexUnLock(pCall->pMutexLock);
			CbSipLogEx(ERR, "EC: Build reInvite MSG fail in SipCallSendReInvite(T38CH)\n");
			return result;
		}

		pLocalSDP=CbSynSipSDPGetLocalInfoFromID(pCall->nDialogID,0);
		/* +++ start +++ add by jince problem:Q5327-17 */
		if ((pLocalSDP != NULL) && (bHold == 0))
		{
			nBid = GetBoardId(pCall->nAppCh);
			memset(szLocalAddress,0,MAX_SIPIP_ADDR_LENGTH);
			if(Cfg.SipCfg.IpCfg[nBid].szMapIP[0] != '\0')
				strncpy(szLocalAddress,Cfg.SipCfg.IpCfg[nBid].szMapIP,MAX_SIPIP_ADDR_LENGTH);
			else
				strncpy(szLocalAddress,Cfg.SipCfg.IpCfg[nBid].szBoardIP,MAX_SIPIP_ADDR_LENGTH);

			CbSynSipSDPSetConnect(pLocalSDP,szLocalAddress);
		}
		/* +++ end +++ 2014.6.3 */
		result=CbSynSipSDPBuildHold(pCall->nDialogID, bHold,pLocalSDP, pInviteMsg);
		//result=CbSynSipSDPBuildCallResp(nBid,pCall->nDialogID, pArraySdpMsg[pCh->nBindCh].videoaddr, dwRtpPort, pInviteMsg, -1);
		if(e_SYNSIP_OK != result)
		{
			CbSynSipCommonMutexUnLock(pCall->pMutexLock);
			
			CbSipLogEx(ERR, "Call: add SDP fail in SipSendHold(call=sipch)\n");
			
			return result;
		}
		
		// 4. Send the Re_INVITE Message to Remote Address
		result = CbSynSipMsgSendRequestInCall(pCall->nDialogID, pInviteMsg);
		if(e_SYNSIP_OK != result)
		{
			CbSynSipCommonMutexUnLock(pCall->pMutexLock);

			CbSipLogEx(ERR, "Call: send reInvite fail in SipSendHold(call=T38CH)\n");

			return result;
		}
		CbSipLogEx(INFO1, "Call: send ReInvite for SipSendHold Sucess!\n");
	}
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);
	return result;		
}

//通过SDP转发Video信令
int SipSendHoldInCall(IN PCH_INFO pCh,int bHold)
{
	int result;
	SynSipCallHandle	hCall = NULL;
	PCALL_OP			p = pCh->pCallOp;

	if(p->wCallStep != S_CALL_TALKING)
		return -1;
	CbSipLogEx(INFO1,"A3:Use SipSendHoldInCall!\n");
	result = SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nAppCh, &hCall);
	if(e_SYNSIP_OK!=result || NULL==hCall)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "SipTransVideoBySDP Operation Failure");
		printf("SipTransVideoBySDP Operation Failure\n");
		return FALSE;
	}

	//发送ReInvite,进入使对方hold或者非hold
	SipSendHold((SipCall*)hCall, bHold);

	return 1;
}
int  SipSendReInvite(IN SynSipCallHandle	hCall, unsigned char ucMedia)
{
	int					result = 0;
	SynFormatMessage*	pInviteMsg = NULL;
	SipCall*			pCall = (SipCall*)hCall;
	int					dwRtpPort = -1;
	char				strFrom[MAX_SIPIP_ADDR_LENGTH] = {'\0'};
	char				strTo[MAX_SIPIP_ADDR_LENGTH] = {'\0'};
	int					dwCallID = -1;
	int					nBid = -1;
	char				szLocalAddress[MAX_SIPIP_ADDR_LENGTH];
	char                      *pszLocalAddr = NULL;
	int					nCurRegId = 0;	
	SipChannel*			pChObj = NULL;
	char				szServerAddress[MAX_SIPIP_ADDR_LENGTH];
	unsigned long 		ulLocalSipUsedEthPort = -1;  //本地 SIP 端口号， 用于发送消息时找 socket
	LPCSTR				pLocalSipUsedEthIp = NULL;	//本地网卡IP，用于发送消息时找 socket
	StunAddress4 g_stunServerAdd;
	NatType nreturn;
	bool preservePort = false;
	bool hairpin = false;
	StunAddress4 stunServerAdd;
	char *pIP = NULL;
	struct in_addr inaddr;
	struct _tagStunReturnAddr ss;
	int		nIntranet = 1;//是否在同一个网段
	char *pTemp = NULL;
	if(NULL==pCall || TRUE!=pCall->bInitialized)
		return -1;
	nBid = GetBoardId(pCall->nAppCh);
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
	}
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCall->nAppCh, &pChObj);
	if(result!=0 || pChObj==NULL)
	{
		CbSipLogEx(ERR, "LC: channel(chid=%d) is invalid in SipCallLegDialOut\n",pCall->nAppCh);
		return -1;
	}
	if (pChObj->SipChRegInfo.nChRegId > 0)
	{
		nCurRegId = pChObj->SipChRegInfo.nChRegId;
		strncpy(szServerAddress,pChObj->SipChRegInfo.szChServerAddress,MAX_SIPIP_ADDR_LENGTH);
	}
	else
	{ 
		nCurRegId = Cfg.SipCfg.IpCfg[nBid].nRegId;
		strncpy(szServerAddress,Cfg.SipCfg.IpCfg[nBid].szRegServerAddress,MAX_SIPIP_ADDR_LENGTH);
	}	
	
	CbSynSipCommonMutexLock(pCall->pMutexLock);
	{
		result = CbSynSipMsgBuildReInviteInCall(pCall->nDialogID , &pInviteMsg);
		if(e_SYNSIP_OK != result)
		{
			CbSynSipCommonMutexUnLock(pCall->pMutexLock);
			CbSipLogEx(ERR, __FILE__, __LINE__,"EC: Build reInvite MSG fail in SipCallSendReInvite(T38CH)\n");
			return result;
		}

		// 2 Build a SDP Body for INVITE Message
		dwRtpPort = g_pSipCardMgr->pRTPPortRangeFor2561B[nBid]->GetPort(GetBChId(pCall->nAppCh));
		//+++start+++ modified by xudong for DS-9241,2012.08.20
		/* +++ start +++ modify by zhanghaihua for DS-28674 支持Rport和设置SDP字段，解决NAT环境呼叫问题 */
		// 当使用了mapip时，使用nat地址，否则在SDP传输时，直接在synsip中使用rport返回的IP
		if(Cfg.SipCfg.IpCfg[nBid].szMapIP[0] != '\0')
		{
			strncpy(szLocalAddress,Cfg.SipCfg.IpCfg[nBid].szMapIP,MAX_SIPIP_ADDR_LENGTH);
			pszLocalAddr = szLocalAddress;
		}
		#if 0
		else
			strncpy(szLocalAddress,Cfg.SipCfg.IpCfg[nBid].szBoardIP,sizeof(szLocalAddress));
		#endif
		/* +++ end +++ modify by zhanghaihua 2014.06.13 */
		//+++ end +++ modified by xudong for DS-9241,2012.08.20
		if(1 == Cfg.SipCfg.IpCfg[nBid].nEnableRTPStun && 0 == nIntranet)
		{
			Cfg.SipCfg.IpCfg[nBid].nRTPStunLocalPort = dwRtpPort;
			if((0 != Cfg.SipCfg.IpCfg[nBid].nRTPNatType ))
			{
				
				CbstunParseServerName(Cfg.SipCfg.IpCfg[nBid].szStunServerIP,&g_stunServerAdd);
				stunServerAdd.addr = inet_addr(Cfg.SipCfg.szSipIP);
				stunServerAdd.port = 0;
				nreturn = CbstunNatType(&g_stunServerAdd,false,&preservePort,&hairpin,dwRtpPort,&stunServerAdd,Cfg.SipCfg.IpCfg[nBid].nRTPNatType);
				pChObj->nStunPublicPort = stunServerAdd.port;		
				
				inaddr.s_addr=ntohl(stunServerAdd.addr);
				pIP = inet_ntoa(inaddr);
				//printf("****RtpNattype=%d,pChObj->szStunPublicAdd =%s,pChObj->nStunPublicPort =%d*****\n",nreturn,pIP,pChObj->nStunPublicPort);
				if(strcmp(pIP,Cfg.SipCfg.szSipIP) == 0)
				{
					CbSynSipCommonMutexUnLock(pCall->pMutexLock);
					CbSipLogEx(ERR, "Call: stun failed in make call(call=0x%x)\n",hCall);
					return -2;
				}
				memset(pChObj->szStunPublicAdd,0,MAX_SIPIP_ADDR_LENGTH);
				strncpy(pChObj->szStunPublicAdd,pIP,MAX_SIPIP_ADDR_LENGTH-1);
			}
			else
			{
				CbSynSipCommonMutexUnLock(pCall->pMutexLock);
				CbSipLogEx(ERR, "Call: sip(nattpye=%d) stun failed in make call(call=0x%x)\n",Cfg.SipCfg.IpCfg[nBid].nRTPNatType,hCall);
				return -2;
			}
		}
		if (pChObj->nSipTransportProtocol == 2)
		{
			ulLocalSipUsedEthPort = Cfg.SipCfg.dwSipTlsPort;
		}
		else
		{
			ulLocalSipUsedEthPort = Cfg.SipCfg.dwSipPortArray[pChObj->nPortId];
		}
		if (CbIsIPv6(szLocalAddress))
		{
			pLocalSipUsedEthIp = Cfg.SipCfg.szSipIPV6Array[pChObj->nIPId];
		}
		else
		{
			pLocalSipUsedEthIp = Cfg.SipCfg.szSipIPArray[pChObj->nIPId];
		}

		if((1 == Cfg.SipCfg.IpCfg[nBid].nEnableRTPStun) && (0 != Cfg.SipCfg.IpCfg[nBid].nRTPNatType) &&(0 == nIntranet))
		{
			CbSipLogEx(INFO1, "(nEnableRTPStun=%d,nRTPNatType=%d)\n",Cfg.SipCfg.IpCfg[nBid].nEnableRTPStun,Cfg.SipCfg.IpCfg[nBid].nRTPNatType);
			if (ucMedia == MEDIA_IMAGE)
				result = CbSynSipMsgSetDefaultImageSDP(nBid,pInviteMsg, pChObj->szStunPublicAdd, pChObj->nStunPublicPort); 
			else
				result = CbSynSipMsgSetDefaultAudioSDP(nBid,pInviteMsg, pChObj->szStunPublicAdd, pChObj->nStunPublicPort, pCall->bUseSrtpInOffer, pCall->nSrtpCryptoSize, pCall->srtpcrypto_generate, pLocalSipUsedEthIp, ulLocalSipUsedEthPort); 
		}
		else
		{
			// 3 Build T38 SDP for ReInvite
			/* +++ start +++ modify by zhanghaihua for DS-28674 支持Rport和设置SDP字段，解决NAT环境呼叫问题 */
			if (ucMedia == MEDIA_IMAGE)
				result = CbSynSipMsgSetDefaultImageSDP(nBid,pInviteMsg, pszLocalAddr, dwRtpPort); 
			else
				result = CbSynSipMsgSetDefaultAudioSDP(nBid,pInviteMsg, pszLocalAddr, dwRtpPort, pCall->bUseSrtpInOffer, pCall->nSrtpCryptoSize, pCall->srtpcrypto_generate, pLocalSipUsedEthIp, ulLocalSipUsedEthPort);
			// result = CbSynSipMsgSetDefaultImageSDP(nBid,pInviteMsg, szLocalAddress, dwRtpPort); 
			/* +++ end +++ modify by zhanghaihua 2014.06.10 */
		}
		
		/*
		 *	Todo: pServiceRoute设置的其流程如下:
		 *		0. 服务器在register的2XX响应中携带Service-Route通知用户取得服务的路由.
		 *		1. 检查: 设置了注册能力;注册已成功;注册中收到的2XX带有路由表.
		 *		2. 检查: 第1步都成功后,会将数据写入到全局.
		 *		3. 问题: 在第3步还应检查当前这个port是否被其他程序占用,
		 *				同时需要对端口的释放进行工作
		 */

		//4 Send ReInvite Message to Rmote
		result = CbSynSipMsgSendRequestInCall(pCall->nDialogID, pInviteMsg);
		if(e_SYNSIP_OK != result)
		{
			CbSynSipCommonMutexUnLock(pCall->pMutexLock);

			CbSipLogEx(ERR, __FILE__, __LINE__, "Call: send reInvite fail in make call(call=T38CH)\n");

			return result;
		}
	}
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);

	CbSipLogEx(INFO3, "ch %d Send T38 Invite ok\n",pCall->nAppCh);
	
	return 0;
}

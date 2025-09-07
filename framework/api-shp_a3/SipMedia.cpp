/*  SipMedia.cpp  */

#include "../../protocol/voip.sip-synsip/SynSdp.h"
#include "../../protocol/voip.sip-synsip/payloadtype.h"
#include "SipMedia.h"
#include "SipLogical.h"
#include "SipAudioCodec.h"
#include "SipExport.h"
#include "shssm.h"

//RTP栈的DTMF事件信号(收到RFC2833 Event)
#define		A3SB_RTP_SIGNAL_TELPH			"telephone-event"

//RTP栈的网络错误事件信号(收到socket操作的网络错误)
#define		A3SB_RTP_SIGNAL_NETERR			"network_error"

//RTP栈的时戳跳转事件信号(收到ts+4000跳变)
#define		A3SB_RTP_SIGNAL_TSJUMP			"timestamp_jump"

//RTP栈的远端负载类型改变
#define		A3SB_RTP_SIGNAL_PAYLOADCHANGED	"payload_type_changed"

//RTP一次操作数据长度(仅仅为RTP线程使用)
#define		A3SB_RTP_READ_LENGTH	160

//RTP发送操作的模式(A3早期设计了3种模式)
typedef enum __ESipRtpSendMode
{
	e_SYNSIP_RTP_NOT_PROCESS = 0,		//不发送-不接收RTP包
	e_SYNSIP_RTP_CALLBACK_MODE = 1,		//采用Callback方式处理RTP包
	e_SYNSIP_RTP_THREAD_MODE =2			//采用Thread方式处理RTP包
} ESipRtpSendMode;

//RTP栈识别的DTMF字符(RFC2833 使用)
static int	A3SB_DTMF_TAB[16] = {'0','1','2','3','4','5','6','7','8','9','*','#','A','B','C','D'};
extern BOOL g_bOctExist;
//收到rfc2833 DTMF
void sipRtpRecvTelephEvent(RtpSession* rtp_session, int type, unsigned long pCall)
{
	int			result = 0;
	int			chID = -1;
	SipChannel*	pSipCh = NULL;
	
	//Check char valid for DTMF
	if(type > 15)
	{
		CbSipLogEx(ERR, "AC: unsupported char(%c)\n",type);
		return;
	}
	CbSipLogEx(INFO1, "AC: recv dtmf=%c\n", A3SB_DTMF_TAB[type]);

	result = SipCallMgrFindCh(g_pSipCardMgr->hCallMgr,(SynSipCallHandle)pCall,&chID);
	if(0!=result || 0>chID)
	{
		CbSipLogEx(ERR, "AC: not found call(call=0x%x)\n",pCall);

		return;
	}

	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, chID, &pSipCh);
	if(0 != result)
	{
		CbSipLogEx(ERR, "AC: not found channel(call=0x%x,chid=%04d)\n",pCall,chID);
		return;
	}
	
	//Notify the DSP process recv dtmf event
	if(!onRcvOutBandDtmf(chID, A3SB_DTMF_TAB[type]))
	{
		CbSipLogEx(ERR, "AC: write the dtmf to sys fail(call=0x%x,chid=%04d)\n",pCall,chID);
		return;
	}
}

void sipRtpRecvTelephEventA(RtpSession* rtp_session, int type, unsigned long pCall)
{
	int			result = 0;
	int			chID = -1;
	chID = rtp_session->nChID;
	
	//Check char valid for DTMF
	if(type > 15)
	{
		CbSipLogEx(ERR, "AC: unsupported char(%c)\n",type);
		return;
	}
	CbSipLogEx(INFO1, "AC: recv dtmf=%c\n", A3SB_DTMF_TAB[type]);
	

	
	//Notify the DSP process recv dtmf event
	if(!onRcvOutBandDtmf(chID, A3SB_DTMF_TAB[type]))
	{
		CbSipLogEx(ERR, "AC: write the dtmf to sys fail(call=0x%x,chid=%04d)\n",pCall,chID);
		return;
	}
}

//Recv Timestamp Jump Event by RTP Stack
void sipRtpRecvTimesJumpEvent(RtpSession* pRtpSess,  ULONG*	ts, unsigned long user_data)
{
	if(NULL != pRtpSess)
		//CbrtpSessionReset(pRtpSess);//mask by zyq for SC-635 voice bad performance 2008.3.7
		CbrtpSessionRcvReset(pRtpSess);//add by zyq for SC-635 voice bad performance 2008.3.7
}

//RTP Network Error Event Process Handler.
//user_data是之前在注册信号callback时传入的,errcode是RTP栈socket操作失败时的返回码.
void sipRtpRecvNetErrEvent(RtpSession* rtp_session, const char* p_explain, LONG errcode, unsigned long user_data)
{
	int		result = 0;
	int			chID = -1;
	SipChannel*			pCh = NULL;
	SynSipCallHandle	hCall = NULL;
	SipCall*			pCallObj = NULL;

	if(NULL == rtp_session || 0 == user_data)
	{
		return;
	}

	// Below Error Code is ignore, beause it is bug for M$
	if( 10035 == errcode || 10036 == errcode || 
		10037 == errcode || 10040 == errcode)
	{
		return;
	}

	// Convert the application data to call object
	hCall = (SynSipCallHandle)user_data;
	pCallObj = (SipCall*)hCall;
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return;
		
	}
	result = SipCallMgrFindCh(g_pSipCardMgr->hCallMgr,hCall,&chID);
	if(0!=result || 0>chID)
	{
		CbSipLogEx(ERR, "AC: not found call in sipRtpRecvNetErrEvent(call=0x%x)\n",hCall);

		return;
	}

	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, chID, &pCh);
	if(0 != result)
	{
		CbSipLogEx(ERR, "AC: not found channel in sipRtpRecvNetErrEvent(call=0x%x,chid=%04d)\n",hCall,chID);
		
		return;
	}
	
	CbSipLogEx(WARN, "AC: will terminated the call beause network qa(call=0x%x)\n",hCall);

	// Hangup the session, 考虑可能对方RTP Socket是错误了,但是信令可能没有错误
	result = CbSynSipMsgTerminatedCall(pCallObj->nCallID, pCallObj->nDialogID);
	if(0 != result)
	{
		CbSipLogEx(ERR, "AC: terminated call fail in sipRtpRecvNetErrEvent(call=0x%x,chid=%04d)\n",hCall,chID);		
		return;
	}
}

int Sip240BrecvDtmf(int nBId, int nCh, int nType)
{
	//Notify 240B to  process recv dtmf event

	//CbSipLogEx(1, "Ch[%d] recv DTMF=[%c]\n",nCh,A3SB_DTMF_TAB[nType]);
	int nAppCh = Board[nBId].pCh[nCh].nAppCh;
	CbSipLogEx(INFO3, "AC: recv a  dtmf (boardid=%d, chid=%04d, dtmfType%d\n",nBId, nCh, nType);

	if(nType > 15)
	{
		CbSipLogEx(ERR, "AC: recv a wrong dtmf to (boardid=%d, chid=%04d, dtmfType%d\n",nBId, nCh, nType);
		return -1;
	}
	if(!onRcvOutBandDtmf(nAppCh, A3SB_DTMF_TAB[nType]))
	{
		CbSipLogEx(ERR, "AC: write the dtmf to sys fail (chid=%04d)\n",nCh);
		return -1;
	}

	return 0;
}

int sipSoundInit(BOOL bHas32A, BOOL bHas240B)
{
	if (bHas32A)
	{
		CbrtpInitStack();
		CbrtpInitScheduler();
		if(2 != Cfg.SipCfg.nProtocolType)
		{
 		regTxIPDataTxToRtp(FALSE, (LPVOID)sipSoundStartSendCB); 
 		regRxIPDataRxFromRtp(FALSE, (LPVOID)sipSoundStartRecvCB);
		}
	}

	//wza_todo（M537的函数定义是否变了？）
	if (bHas240B && !g_bOctExist)
	{
		CbM537SetRecvDtmfCallBack(A3SB_RTP_SIGNAL_TELPH,(RTPCallback)Sip240BrecvDtmf);
	}
	
	return 0;
}
int	sipSoundOpen(SipCall* pCall, char* pLocalIp, int port, int tvPl)
{
	SynSipCallHandle		hCall = (SynSipCallHandle)pCall;
	int						result = 0;
	ESipMediaControlType	audioDire;
	SynSipThread*			hAudioRecvThread = NULL;
	SynSipThread*			hAudioSendThread = NULL;
	RtpSession*				pRtpSess = NULL;
	SipChannel*				pCh = NULL;
	int						chID = -1;
	int						nUsingCodec = -1;
	BOOL					bDspInterface = FALSE;
	int						ret = -1;


	if(0 != result)
		return -1;

	audioDire = pCall->nLocalSendrecv;
	if(0 != result)
		return -1;	

	switch(pCall->nCurrPayload)
	{
	case 0:
		CbSipLogEx(INFO1, "AC: use g.711-mulaw codec(call=0x%x)\n",hCall);
		nUsingCodec = U_LAW;
		break;
	case 8:
		CbSipLogEx(INFO1, "AC: use g.711-alaw codec(call=0x%x)\n",hCall);
		nUsingCodec = A_LAW;
		break;
	case 18:
		CbSipLogEx(INFO1, "AC: use g.729 codec(call=0x%x)\n",hCall);		
		nUsingCodec = G729A;
		break;
	default:
		CbSipLogEx(ERR, "AC: not supported the codec type(call=0x%x, Payload=%d)\n",hCall,pCall->nCurrPayload);
		return -1;
		
	}	
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	result = SipCallMgrFindCh(g_pSipCardMgr->hCallMgr, hCall, &chID);
	if(0!=result || 0>chID)
	{
		CbSipLogEx(ERR, "AC: open audio fail,not found the call(call=0x%x)\n",hCall);
		return -1;
	}
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, chID, &pCh);
	if(0 != result)
	{
		CbSipLogEx(ERR, "AC: open audio fail,not found the channel(call=0x%x,chid=%04d)\n",hCall,chID);
		return -1;
	}

	// Create rtp Session 
	if(audioDire == e_SYNSIP_MEDIATYPE_SENDRECV)
	{
		pRtpSess = CbrtpNewSession(RTP_SESSION_SENDRECV);
		CbSipLogEx(INFO1, "AC: starting sendrecv session\n");
	} 
	else if(audioDire == e_SYNSIP_MEDIATYPE_SENDONLY)
	{
		pRtpSess = CbrtpNewSession(RTP_SESSION_SENDONLY);
		CbSipLogEx(INFO1, "AC: starting sendonly session\n");
	} 
	else
	{
		pRtpSess = CbrtpNewSession(RTP_SESSION_RECVONLY);
		CbSipLogEx(INFO1, "AC: starting recvonly session\n");
	}

	// Sets RTP Session Paramer for Call 
	CbrtpSetSchedulerModeForSession(pRtpSess, 1);
	CbrtpSetBlockModeForSession(pRtpSess, 0);
	CbrtpSetProfileForSession(pRtpSess, NULL); //Fixed for Dyncmic Load SIP Stack!!
	CbrtpSetJitterCompensationForSession(pRtpSess, 60);
	CbrtpEnableAdaptiveJitterForSession(pRtpSess, TRUE);

	ret = CbrtpSetLocalAddrForSession(pRtpSess, pLocalIp, port);
	if(0 > ret)
	{
		CbrtpDestorySession(pRtpSess);
		CbSipLogEx(ERR, "AC: open audio fail,set local address for rtpsession fail(call=0x%x)\n",hCall);
		return -1;
	}
	CbSipLogEx(INFO1, "AC: Set Local RTP Addr(%s), Local RTP Port(%d)(call=0x%x)\n",pLocalIp, port, hCall);

	CbrtpSetRemoteAddrForSession(pRtpSess, pCall->szRemoteSdpAaudioIp, pCall->nRemoteSdpAudioPort);
	if(0 > ret)
	{
		CbrtpDestorySession(pRtpSess);
		CbSipLogEx(ERR, "AC: open audio fail,set remote address for rtpsession fail(call=0x%x)\n",hCall);
		return -1;
	}
	CbSipLogEx(INFO1, "AC: Set Remote RTP Addr(%s), Remote RTP Port(%d)(call=0x%x)\n",pCall->szRemoteSdpAaudioIp, pCall->nRemoteSdpAudioPort, hCall);

	CbrtpSetPayloadForSession(pRtpSess, pCall->nCurrPayload);
	//modify by qwg SC-2807
//	if(tvPl > 0)
//	{
//		CbrtpSetTelEventPlNumber(NULL, tvPl);
//	}
	
	CbrtpSetSignalHandlerForSession(pRtpSess, A3SB_RTP_SIGNAL_TELPH, (RtpCallback)sipRtpRecvTelephEvent, (unsigned long)pCall);
	CbrtpSetSignalHandlerForSession(pRtpSess, A3SB_RTP_SIGNAL_NETERR, (RtpCallback)sipRtpRecvNetErrEvent, (unsigned long)pCall);
	CbrtpSetSignalHandlerForSession(pRtpSess, A3SB_RTP_SIGNAL_TSJUMP, (RtpCallback)sipRtpRecvTimesJumpEvent, (unsigned long)pCall);
	// +++Start+++ modified by hunnad for payload change
	CbrtpSetSignalHandlerForSession(pRtpSess, A3SB_RTP_SIGNAL_PAYLOADCHANGED, (RtpCallback)sipRtpPayloadChanged, (unsigned long)pCall);
	// +++End+++ modified by hunnad for payload change
	
	// Fix Bug: for re-Invite Operator 
	RtpSession*  pOldRtpSess = NULL;
	result = SipCallGetRtpSessionHandle(hCall, &pOldRtpSess);
	if(0==result && NULL!=pOldRtpSess)
	{
		CbrtpDestorySession(pOldRtpSess);
		pOldRtpSess = NULL;
	}
		
	// Set RTP Session Handle 
	SipCallSetRtpSessionHandle(hCall, pRtpSess);
	
	// Start the DSP rouiter Working
	{
		if(e_SYNSIP_MEDIATYPE_SENDRECV==audioDire || e_SYNSIP_MEDIATYPE_RECVONLY==audioDire)
		{
			if(!startRxIPDataFromRtp(chID, nUsingCodec, (PDWORD)hCall)) //for Recv
			{		
				SipCallSetRtpSessionHandle(hCall, NULL);
			
				closeIPChan(chID);

				CbrtpDisconnSignalHandlerForSession(pRtpSess,A3SB_RTP_SIGNAL_TELPH,(RtpCallback)sipRtpRecvTelephEvent);
				CbrtpDisconnSignalHandlerForSession(pRtpSess,A3SB_RTP_SIGNAL_NETERR,(RtpCallback)sipRtpRecvNetErrEvent);
				CbrtpDisconnSignalHandlerForSession(pRtpSess,A3SB_RTP_SIGNAL_TSJUMP,(RtpCallback)sipRtpRecvTimesJumpEvent);
				// +++Start+++ modified by hunnad for payload change
				CbrtpDisconnSignalHandlerForSession(pRtpSess,A3SB_RTP_SIGNAL_PAYLOADCHANGED,(RtpCallback)sipRtpPayloadChanged);
				// +++End+++ modified by hunnad for payload change
				
				
				CbrtpDestorySession(pRtpSess);

				CbSipLogEx(ERR,"AC: open dsp for decode fail(call=0x%x,chid=%04d)\n",hCall,chID);

				return -1;
			}
		}
		if(e_SYNSIP_MEDIATYPE_SENDRECV==audioDire || e_SYNSIP_MEDIATYPE_SENDONLY==audioDire)
		{
			//if(!startTxIPDataToRtp(chID, nUsingCodec, (DWORD)hCall)) //for Send
			if(!startTxIPDataToRtp(chID, nUsingCodec, (PDWORD)hCall)) //for Send
			{
				SipCallSetRtpSessionHandle(hCall, NULL);

				closeIPChan(chID);

				CbrtpDisconnSignalHandlerForSession(pRtpSess,A3SB_RTP_SIGNAL_TELPH,(RtpCallback)sipRtpRecvTelephEvent);
				CbrtpDisconnSignalHandlerForSession(pRtpSess,A3SB_RTP_SIGNAL_NETERR,(RtpCallback)sipRtpRecvNetErrEvent);
				CbrtpDisconnSignalHandlerForSession(pRtpSess,A3SB_RTP_SIGNAL_TSJUMP,(RtpCallback)sipRtpRecvTimesJumpEvent);
				// +++Start+++ modified by hunnad for payload change
				CbrtpDisconnSignalHandlerForSession(pRtpSess,A3SB_RTP_SIGNAL_PAYLOADCHANGED,(RtpCallback)sipRtpPayloadChanged);
				// +++End+++ modified by hunnad for payload change
				
				
				CbrtpDestorySession(pRtpSess);

				CbSipLogEx(ERR,"AC: open dsp for encode fail(call=0x%x,chid=%04d)\n",hCall,chID);

				return -1;
			}
		}
	}


	PCH_INFO pChInfo = &Board[pAppCh[pCall->nAppCh].nBId].pCh[pAppCh[pCall->nAppCh].nBCh];
	if (pChInfo->bEnOpTA)
    {
       ClearToneAnalyzeResult(pChInfo);
       StartToneAnalyze(pChInfo, NULL);
    }
	return 0;
}
extern void BreakBind(int octid,int nCh);
void sipSoundClose(SipCall* pCall)
{
	int					result = 0;
	SynSipCallHandle	hCall = (SynSipCallHandle)pCall;
	RtpSession*			pCallSession = NULL;
	SipChannel*			pCh = NULL;
	int					chID = -1;
	int					nBId = -1;
	int					nBCh = -1;

	if(NULL == hCall)
	{
		CbSipLogEx(ERR, "AC: invalid call handle in sipSoundClose\n");
		return;
	}
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return;
		
	}
	if(SipCallMgrFindCh(g_pSipCardMgr->hCallMgr, hCall, &chID) != 0)
	{
		CbSipLogEx(ERR,"EC: not found chid (call=0x%x)\n",hCall);
		return;
	}
	
	if (!ValidateAppCh(chID))
	{
		wErrorCode = C_ERROR_INVALID_APPCH;
		wsprintf(szSsmErrMsg, "Get the invalid appch!/n");		
		return ;
	}
	nBId = GetBoardId(chID);
	nBCh = GetBChId(chID);

	PCH_INFO pChInfo = &Board[pAppCh[pCall->nAppCh].nBId].pCh[pAppCh[pCall->nAppCh].nBCh];
	if (pChInfo->bEnOpTA)
    {
       ClearToneAnalyzeResult(pChInfo);
       CloseToneAnalyze(pChInfo, NULL);
    }

	if (SIPGetBoardType(nBId) == SHN_240B_SIP)
	{
		CbM537RTPDestroySession(nBId, nBCh);
		SipCallSetAudioRunFlag(hCall, e_SIP_CALL_AUDIO_CLOSED);
		CbSipLogEx(INFO1,"sipSoundClose:ch = %d\n",nBCh);
	#ifndef S905X_LINUX 
		BreakBind(pChInfo->octid,nBCh);
	#endif
		return;
	}

	result = SipCallGetRtpSessionHandle(hCall, &pCallSession);
	if(0 != result)
	{
		CbSipLogEx(ERR, "AC: invalid rtp handle in sipSoundClose(call=0x%x)\n",hCall);	
		return;
	}

	if(NULL != pCallSession)
	{
		closeIPChan(pCall->nAppCh);	//Todo: 这里不采用Channel来定位,加快释放的操作
		
		SipCallSetAudioRunFlag(hCall, e_SIP_CALL_AUDIO_CLOSED);
		CbrtpDisconnSignalHandlerForSession(pCallSession,A3SB_RTP_SIGNAL_TELPH,(RtpCallback)sipRtpRecvTelephEvent);
		CbrtpDisconnSignalHandlerForSession(pCallSession,A3SB_RTP_SIGNAL_NETERR,(RtpCallback)sipRtpRecvNetErrEvent);
		CbrtpDisconnSignalHandlerForSession(pCallSession,A3SB_RTP_SIGNAL_TSJUMP,(RtpCallback)sipRtpRecvTimesJumpEvent);
		// +++Start+++ modified by hunnad for payload change
		CbrtpDisconnSignalHandlerForSession(pCallSession,A3SB_RTP_SIGNAL_PAYLOADCHANGED,(RtpCallback)sipRtpPayloadChanged);
		// +++End+++ modified by hunnad for payload change
		CbrtpPrepareCloseSocket(pCallSession);
	}

	CbSipLogEx(INFO1, "AC: destory media session ok(call=0x%x)\n",hCall);
}

//Recv Audio Data from RTP, Assign to DSP Decoder
int WINAPI sipSoundStartRecvCB(PDWORD pdwUser, int nCoderType, BYTE* pInBuffer, int nInLength)
{
	int			result = 0;
	SynSipCallHandle		hCall = NULL;
	RtpSession*				pRTPSess = NULL;
	int				nRealReadLength = 0;
	ESipCallAudioFlag		eAudioFlag;

	hCall = (SynSipCallHandle)pdwUser;
	if(NULL == hCall)
		return 0;

	result = SipCallGetAudioRunFlag(hCall, &eAudioFlag);
	if(0!=result || e_SIP_CALL_AUDIO_OPEN!=eAudioFlag)
		return 0;

	result = SipCallGetRtpSessionHandle(hCall, &pRTPSess);
	if(0!=result || NULL==pRTPSess)
		return 0;
	
	nRealReadLength = SipRtpRecvPackage(hCall, pInBuffer, nInLength);

	return nRealReadLength;
}

//Get Audio Data from DSP, Send it by RTP.
int WINAPI sipSoundStartSendCB(PDWORD pdwUser, int nCoderType, BYTE* pInBuffer, int nInLength)
{
	int			result = 0;
	SynSipCallHandle		hCall = NULL;
	RtpSession*				pRTPSess = NULL;
	ESipCallAudioFlag		eAudioFlag;
	
	hCall = (SynSipCallHandle)pdwUser;
	if(NULL == hCall)
		return 0;

	result = SipCallGetAudioRunFlag(hCall, &eAudioFlag);
	if(0!=result || e_SIP_CALL_AUDIO_OPEN!=eAudioFlag)
		return 0;

	result = SipCallGetRtpSessionHandle(hCall, &pRTPSess);
	if(0!=result || NULL==pRTPSess)
		return 0;

	SipRtpSendPackage(hCall, (const char*)pInBuffer, nInLength);
	
	return nInLength;
}


// +++Start+++ modified by hunnad for payload changed
/***************************************************************************
* RTP Session payload change Process Handler.
* ------------------------------------------------------------------------
* Note: 
*   1) user_data是之前在注册信号callback时传入的,
*	   
*         
*
***************************************************************************/
void sipRtpPayloadChanged(RtpSession*		rtp_session,  
						  unsigned long				user_data)
{
	int		result = 0;
	int			chID = -1;
	SipChannel*			pCh = NULL;
	SynSipCallHandle	hCall = NULL;
	SipCall*			pCallObj = NULL;
	int			nUsingCodec;
	
	if(NULL == rtp_session || 0 == user_data)
	{
		return;
	}
	
	// Convert the application data to call object
	hCall = (SynSipCallHandle)user_data;
	pCallObj = (SipCall*)hCall;
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return;
		
	}
	result = SipCallMgrFindCh(g_pSipCardMgr->hCallMgr,hCall,&chID);
	if(e_SYNSIP_OK!=result || 0>chID)
	{
		CbSipLogEx(ERR,  "AC: not found call in sipRtpPayloadChanged(call=0x%x)\n",hCall);
		
		return;
	}
	
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, chID, &pCh);
	if(e_SYNSIP_OK != result)
	{
		CbSipLogEx(ERR,  "AC: not found channel in sipRtpPayloadChanged(call=0x%x,chid=%04d)\n",hCall,chID);
		
		return;
	}
	
	switch(rtp_session->recv_pt)
	{
	case 0:
		{
			CbSipLogEx(INFO1, "AC: change use g.711-mulaw codec(call=0x%x)\n",hCall);
			nUsingCodec = U_LAW;
			break;
		}
	case 8:
		{
			CbSipLogEx(INFO1,  "AC: change use g.711-alaw codec(call=0x%x)\n",hCall);
			nUsingCodec = A_LAW;
			break;
		}
	case 18:
		{
			CbSipLogEx(INFO1, "AC: change use g.729 codec(call=0x%x)\n",hCall);		
			nUsingCodec = G729A;
			break;
		}
	default:
		{
			// Hangup the session, Payload type not support
			result = CbSynSipMsgTerminatedCall(pCallObj->nCallID, pCallObj->nDialogID);
			if(e_SYNSIP_OK != result)
			{
				CbSipLogEx(ERR, "AC: terminated call fail in sipRtpPayloadChanged(call=0x%x,chid=%04d)\n",hCall,chID);		
				return;
			}
			
			CbSipLogEx(ERR,  "AC: not supported the codec type(call=0x%x, Payload=%d)\n", hCall, rtp_session->recv_pt);
			
			return;
		}	
	}
	
	closeIPChan(chID);
	if(!startTxIPDataToRtp(chID, nUsingCodec, (PDWORD)hCall))
	{
		// Hangup the session,
		result = CbSynSipMsgTerminatedCall(pCallObj->nCallID, pCallObj->nDialogID);
		if(e_SYNSIP_OK != result)
		{
			CbSipLogEx(ERR, "AC: terminated call fail in sipRtpPayloadChanged(call=0x%x,chid=%04d)\n",hCall,chID);		
			return;
		}
	}
}
// +++End+++ modified by hunnad for payload changed

int WINAPI sipSoundStartSendCBA(DWORD			dwUser,
								int				nCoderType, 
								BYTE*			pInBuffer,
								int				nInLength)
{
	ESynsipReturn			result = e_SYNSIP_OK;
	SynSipRTPInfoHangdle	hRTPInfo = NULL;
	RtpSession*				pRTPSess = NULL;
	ESipCallAudioFlag		eAudioFlag = e_SIP_CALL_AUDIO_CLOSED;
	RTPInfo *pRTPInfo = NULL;
	
	hRTPInfo = (SynSipRTPInfoHangdle)dwUser;
	pRTPInfo = (RTPInfo*)hRTPInfo;
	if(NULL == hRTPInfo)
		return 0;
	
	
	
	result = SipRTPGetRtpSessionHandle(hRTPInfo, &pRTPSess);
	if(e_SYNSIP_OK!=result || NULL==pRTPSess)
		return 0;
	
	SipRtpSendPackageA(hRTPInfo, (const char*)pInBuffer, nInLength);
	
	//SipRtpSendPackageByPt(hCall, (const char*)pInBuffer, nInLength, 13); //Testing
	
	return nInLength;
}

int WINAPI sipSoundStartRecvCBA(DWORD			dwUser, 
								int				nCoderType, 
								BYTE*			pInBuffer, 
								int				nInLength)
{
	ESynsipReturn			result = e_SYNSIP_OK;
	SynSipRTPInfoHangdle		hRTPInfo = NULL;
	RtpSession*				pRTPSess = NULL;
	NtInt32s				nRealReadLength = 0;
	
	hRTPInfo = (SynSipRTPInfoHangdle)dwUser;
	if(NULL == hRTPInfo)
		return 0;
	
	//	result = SipCallGetAudioRunFlag(hRTPInfo, &eAudioFlag);
	//if(e_SYNSIP_OK!=result || e_SIP_CALL_AUDIO_OPEN!=eAudioFlag)
	//	return 0;
	
	result = SipRTPGetRtpSessionHandle(hRTPInfo, &pRTPSess);
	if(e_SYNSIP_OK!=result || NULL==pRTPSess)
	{
		CbSipLogEx(ERR,"pRTP==NULL\n");
		return 0;
	}
	
	nRealReadLength = SipRtpRecvPackageA(hRTPInfo, pInBuffer, nInLength);
	
	return nRealReadLength;
}

int  SipFaxSendT38Invite(IN SynSipCallHandle	hCall)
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
	int					nCurRegId = 0;	
	SipChannel*			pChObj = NULL;
	char				szServerAddress[MAX_SIPIP_ADDR_LENGTH];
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
	char callidLen;
	if(NULL==pCall || TRUE!=pCall->bInitialized)
		return -1;

	nBid = GetBoardId(pCall->nAppCh);
	// 1. Check Channel Numbet, Hold the Channel Object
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
		
		// 1 Build a SDP Head for INVITE Message
                result = CbSynSipMsgBuildReInviteInCall(pCall->nDialogID , &pInviteMsg);
                if(e_SYNSIP_OK != result)
                {
                        CbSynSipCommonMutexUnLock(pCall->pMutexLock);
                        CbSipLogEx(ERR, "EC: Build reInvite MSG fail in SipCallSendReInvite(T38CH)\n");
                        return result;
                }

		// 2 Build a SDP Body for INVITE Message
		dwRtpPort = g_pSipCardMgr->pRTPPortRangeFor2561B[nBid]->GetPort(GetBChId(pCall->nAppCh));

		if (CbIsIPv6(pCall->szRemoteUri))
		{
			strncpy(szLocalAddress, Cfg.SipCfg.szSipIPV6Array[pChObj->nIPId], MAX_SIPIP_ADDR_LENGTH);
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
		}
#if 0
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
				printf("****RtpNattype=%d,pChObj->szStunPublicAdd =%s,pChObj->nStunPublicPort =%d*****\n",nreturn,pIP,pChObj->nStunPublicPort);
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

		if((1 == Cfg.SipCfg.IpCfg[nBid].nEnableRTPStun) && (0 != Cfg.SipCfg.IpCfg[nBid].nRTPNatType) &&(0 == nIntranet))
		{
			CbSipLogEx(INFO1, "(nEnableRTPStun=%d,nRTPNatType=%d)\n",Cfg.SipCfg.IpCfg[nBid].nEnableRTPStun,Cfg.SipCfg.IpCfg[nBid].nRTPNatType);

			result = CbSynSipMsgSetDefaultImageSDP(nBid,pInviteMsg, pChObj->szStunPublicAdd, pChObj->nStunPublicPort); 

		}
		else
#endif
		{
			//3 Build T38 SDP for ReInvite
			result = CbSynSipMsgSetDefaultImageSDP(nBid,pInviteMsg, szLocalAddress, dwRtpPort); 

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

                        CbSipLogEx(ERR, "Call: send reInvite fail in make call(call=T38CH)\n");

                        return result;
                }
		
	}
	CbSynSipCommonMutexUnLock(pCall->pMutexLock);

	CbSipLogEx(INFO3, "chid=%04d Send T38 Invite ok\n",pCall->nAppCh);
	
	return 0;
}

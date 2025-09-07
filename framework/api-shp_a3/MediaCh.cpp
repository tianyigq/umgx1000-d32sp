#include "SipLogical.h"
#include"SipExport.h"
#include"SipMedia.h"
#include "SipObjects.h"
#include "shssm.h"
#include "mediach.h"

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
SynSipRTPInfoHangdle g_hRTPInfo;

int LockMediaCh(PCH_INFO pCh)
{
	MediaParam mParam;
	int nReturn = 0;
	SipChannel*			pSipCh = NULL;
	ESipChState			eChState = e_SIP_CHANNEL_IDLE;
	memset((void*)&mParam, 0, sizeof(mParam));
	if(SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipCh) != 0)
	{
		CbSipLogEx(ERR, "LC: not found the channel in LockMediaCh(chid=%04d)\n",pCh->nAppCh);	
		return -1;
	}
	eChState = SipChGetCurrentState(pSipCh, FALSE);
	switch(eChState)
	{
	case e_SIP_CHANNEL_IDLE:
		SipChSetCurrentState(pSipCh, e_SIP_MEDIA_LOCK, TRUE);
		break;		
	
	default:
		CbSipLogEx(ERR, "A3: channel(chid=%04d) is using in LockMediaCh(chState=%d)\n",pCh->nAppCh,eChState);
		return -1;
	}

	if(SIPGetBoardType(pCh->nBId) == SHN_32A_SIP)
	{
		if(SHNMLockMediaChA(pCh->nBId, pCh->nAppCh, &mParam))
		{
			CbSipLogEx(ERR,"[LockMediaCh Failed][mode=%d,localIP=%s,LocalPort=%d,RemIP=%s,RemPort=%d,sendrecv=%d]\n",
				pCh->mediaChInfo.mode,
				pCh->mediaChInfo.localIP,
				pCh->mediaChInfo.localPort,
				pCh->mediaChInfo.remoteIP,
				pCh->mediaChInfo.remotePort,
				pCh->mediaChInfo.sendCodecType);
			return -1;
		}
		
	}
	else if(SIPGetBoardType(pCh->nBId) == SHN_240B_SIP)
	{
  		if(SHNMLockMediaChB(pCh->nBId, pCh->nAppCh, &mParam))
 		{
			CbSipLogEx(ERR,"[LockMediaCh Failed][mode=%d,localIP=%s,LocalPort=%d,RemIP=%s,RemPort=%d,sendrecv=%d]\n",
				pCh->mediaChInfo.mode,
				pCh->mediaChInfo.localIP,
				pCh->mediaChInfo.localPort,
				pCh->mediaChInfo.remoteIP,
				pCh->mediaChInfo.remotePort,
				pCh->mediaChInfo.sendCodecType);
 			return -1;
  		}

	}

	pCh->mediaChInfo.mode = mParam.mode;
	strncpy(pCh->mediaChInfo.localIP, mParam.localIP, strlen(mParam.localIP));
	pCh->mediaChInfo.localPort = mParam.localPort;
	strncpy(pCh->mediaChInfo.remoteIP, mParam.remoteIP, strlen(mParam.remoteIP));
	pCh->mediaChInfo.remotePort = mParam.remotePort;
	pCh->mediaChInfo.sendCodecType = mParam.sendCodecType;
 pCh->mediaChInfo.dtmfpayload = mParam.dtmfpayload;

	CbSipLogEx(INFO3,"[LockMediaCh OK][mode=%d,localIP=%s,LocalPort=%d,RemIP=%s,RemPort=%d,sendrecv=%d,payload=%d]\n",
				pCh->mediaChInfo.mode,
				pCh->mediaChInfo.localIP,
				pCh->mediaChInfo.localPort,
				pCh->mediaChInfo.remoteIP,
				pCh->mediaChInfo.remotePort,
				pCh->mediaChInfo.sendCodecType,
				pCh->mediaChInfo.dtmfpayload);
	return 0;
}

int  GetMediaChParam(int ch, MediaParam *mParam)
{
	SipChannel*			pSipCh = NULL;
	ESipChState			eChState = e_SIP_CHANNEL_IDLE;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	if(SipChMgrFindCh(g_pSipCardMgr->hChMgr, ch, &pSipCh) != 0)
	{
		CbSipLogEx(ERR, "LC: not found the channel in LockMediaCh(chid=%04d)\n",ch);	
		return -1;
	}

	eChState = SipChGetCurrentState(pSipCh, FALSE);
	if((e_SIP_MEDIA_LOCK != eChState) && (e_SIP_MEDIA_OPEN != eChState))
	{
		CbSipLogEx(ERR, "A3: channel(chid=%04d) is not locked(chState=%d)\n",ch,eChState);
		return -1;
	}

	mParam->mode = pCh->mediaChInfo.mode;
	strncpy(mParam->localIP, pCh->mediaChInfo.localIP, strlen(pCh->mediaChInfo.localIP));
	mParam->localPort = pCh->mediaChInfo.localPort;
	strncpy(mParam->remoteIP, pCh->mediaChInfo.remoteIP, strlen(pCh->mediaChInfo.remoteIP));
	mParam->remotePort = pCh->mediaChInfo.remotePort;
	mParam->sendCodecType = pCh->mediaChInfo.sendCodecType;
	mParam->dtmfpayload = pCh->mediaChInfo.dtmfpayload;
	CbSipLogEx(INFO3,"GetMediaChParam(ch=%d) OK(localip=%s,localport=%d,remoteip=%s,remoteport=%d,mode=%d,codetype=%d\n)",
					ch,
					mParam->localIP,
					mParam->localPort,
					mParam->remoteIP,
					mParam->remotePort,
					mParam->mode,
					mParam->sendCodecType);

	
	return 0;
}

int OpenMediaCh(PCH_INFO pCh, MediaParam *mParam)
{
	int nReturn = 0;
	SipChannel*			pSipCh = NULL;
	ESipChState			eChState = e_SIP_CHANNEL_IDLE;
	if(SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipCh) != 0)
	{
		CbSipLogEx(ERR, "LC: not found the channel in OpenMediaCh(chid=%04d)\n",pCh->nAppCh);	
		return -1;
	}
	
	eChState = SipChGetCurrentState(pSipCh, FALSE);
	if(e_SIP_MEDIA_LOCK != eChState)
	{
		CbSipLogEx(ERR, "A3: channel(chid=%04d) is not locked(chState=%d)\n",pCh->nAppCh,eChState);
		return -1;
	}
	if(SIPGetBoardType(pCh->nBId) == SHN_32A_SIP)
	{
		nReturn = SHNMOpenMediaChA(pCh->nBId, pCh->nAppCh, mParam);

	}
	else if(SIPGetBoardType(pCh->nBId) == SHN_240B_SIP)
	{
		nReturn = SHNMOpenMediaChB(pCh->nBId, pCh->nBCh, mParam);


	}
	if((0 == nReturn) && (eChState == e_SIP_MEDIA_LOCK))
	{
		SipChSetCurrentState(pSipCh, e_SIP_MEDIA_OPEN, TRUE);
		pCh->mediaChInfo.mode = mParam->mode;
		strncpy(pCh->mediaChInfo.localIP, mParam->localIP, strlen(mParam->localIP));
		pCh->mediaChInfo.localPort = mParam->localPort;
		strncpy(pCh->mediaChInfo.remoteIP, mParam->remoteIP, strlen(mParam->remoteIP));
		pCh->mediaChInfo.remotePort = mParam->remotePort;
		pCh->mediaChInfo.sendCodecType = mParam->sendCodecType;
		pCh->mediaChInfo.dtmfpayload = mParam->dtmfpayload;
	}
	CbSipLogEx(INFO2,"OpenMediaCh (ch=%d,localip=%s,localport=%d,remoteip=%s,remoteport=%d,code=%d)\n",
		pCh->nAppCh,
		mParam->localIP,
		mParam->localPort,
		mParam->remoteIP,
		mParam->remotePort,
		mParam->sendCodecType);

	return nReturn;
}

//取消通道锁定，并释放资源
int ReleaseMediaCh(PCH_INFO pCh)
{
	int					nReturn = 0;
	SipChannel*			pSipCh = NULL;
	ESipChState			eChState = e_SIP_CHANNEL_IDLE;
	if(SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipCh) != 0)
	{
		CbSipLogEx(ERR, "LC: not found the channel in ReleaseMediaCh(chid=%04d)\n",pCh->nAppCh);	
		return -1;
	}
	eChState = SipChGetCurrentState(pSipCh, FALSE);
	if(e_SIP_CHANNEL_IDLE == eChState)
	{
		CbSipLogEx(ERR, "A3: channel(chid=%04d) is not locked(chState=%d)\n",pCh->nAppCh,eChState);
		return -1;
	}
	if(SIPGetBoardType(pCh->nBId) == SHN_32A_SIP)
	{
		nReturn = SHNMReleaseMediaChA(pCh->nBId, pCh->nAppCh);

	}
	else if(SIPGetBoardType(pCh->nBId) == SHN_240B_SIP)
	{
		nReturn = SHNMReleaseMediaChB(pCh->nBId, pCh->nBCh);

	}
	if(0 == nReturn)
	{
		SipChSetCurrentState(pSipCh, e_SIP_CHANNEL_IDLE, TRUE);
		return 0;
	}
	else
	{
		return -1;
	}

}

//关闭通道资源 通道置成锁定
int CloseMediaCh(PCH_INFO pCh)
{
	int					nReturn = 0;
	SipChannel*			pSipCh = NULL;
	ESipChState			eChState = e_SIP_CHANNEL_IDLE;
	if(SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipCh) != 0)
	{
		CbSipLogEx(ERR, "LC: not found the channel in ReleaseMediaCh(chid=%04d)\n",pCh->nAppCh);	
		return -1;
	}
	eChState = SipChGetCurrentState(pSipCh, FALSE);
	if(e_SIP_MEDIA_OPEN != eChState)
	{
		CbSipLogEx(ERR, "A3: Media channel(chid=%04d) is not opened(chState=%d)\n",pCh->nAppCh,eChState);
		return -1;
	}
	if(SIPGetBoardType(pCh->nBId) == SHN_32A_SIP)
	{
		nReturn = SHNMReleaseMediaChA(pCh->nBId, pCh->nAppCh);

		
	}
	else if(SIPGetBoardType(pCh->nBId) == SHN_240B_SIP)
	{
		nReturn = SHNMReleaseMediaChB(pCh->nBId, pCh->nBCh);
		
	}
	if(0 == nReturn)
	{
		pCh->mediaChInfo.mode = 0;		
		strcpy(pCh->mediaChInfo.remoteIP, "");
		pCh->mediaChInfo.remotePort = 0;
		pCh->mediaChInfo.sendCodecType = 0;
		pCh->mediaChInfo.dtmfpayload = 101;
		SipChSetCurrentState(pSipCh, e_SIP_MEDIA_LOCK, TRUE);
		return 0;
	}
	else
	{
		return -1;
	}
}

//A型卡使用的媒体卡接口

int SHNMOpenMediaChA(int boardID, int boardCh, MediaParam *mParam)
{
	int						result = 0;
	SynSipThread*			hAudioRecvThread = NULL;
	SynSipThread*			hAudioSendThread = NULL;
	RtpSession*				pRtpSess = NULL;
	SipChannel*				pCh = NULL;
	int						nUsingCodec = -1;
	BOOL					bDspInterface = FALSE;
	int						ret = -1;

	CbSipLogEx(INFO2,"[SHNMOpenMediaChA-Begin][boardID=%d,boardCh=%d\n",boardID,boardCh);

	RTPInfo* pRTPInfo = NULL;
	pRTPInfo = new RTPInfo;
	g_hRTPInfo = (SynSipRTPInfoHangdle)pRTPInfo;
	pRTPInfo->nCurrPayload = mParam->sendCodecType;
	pRTPInfo->nAppCh = boardCh;
	pRTPInfo->dwSendTimestamp = 0;
	pRTPInfo->dwRecvTimestamp = 0;
	pRTPInfo->pTsMutexLock = CbSynSipCommonMutexInit();
	if(NULL == pRTPInfo)
	{
		CbSipLogEx(ERR,"AC: new memory ERROR for RTPInfo\n");
		return -1;
	}
	switch(mParam->sendCodecType)
	{
	case 0:
		CbSipLogEx(INFO1, "AC: use g.711-mulaw codec\n");
		nUsingCodec = U_LAW;
		break;
	case 8:
		CbSipLogEx(INFO1, "AC: use g.711-alaw codec\n");
		nUsingCodec = A_LAW;
		break;
	case 18:
		CbSipLogEx(INFO1, "AC: use g.729 codec\n");		
		nUsingCodec = G729A;
		break;
	default:
		CbSipLogEx(ERR, "AC: not supported the codec type(Payload=%d)\n",mParam->sendCodecType);
		return -1;
		
	}	


	if(mParam->mode == e_SYNSIP_MEDIATYPE_SENDRECV)
	{
		pRtpSess = CbrtpNewSession(RTP_SESSION_SENDRECV);
		CbSipLogEx(INFO1,"AC: starting sendrecv session\n");
	} 
	else if(mParam->mode == e_SYNSIP_MEDIATYPE_SENDONLY)
	{
		pRtpSess = CbrtpNewSession(RTP_SESSION_SENDONLY);
		CbSipLogEx(INFO1,"AC: starting sendonly session\n");
	} 
	else
	{
		pRtpSess = CbrtpNewSession(RTP_SESSION_RECVONLY);
		CbSipLogEx(INFO1,"AC: starting recvonly session\n");
	}

	CbrtpSetSchedulerModeForSession(pRtpSess, 1);
	CbrtpSetBlockModeForSession(pRtpSess, 0);
	CbrtpSetProfileForSession(pRtpSess, NULL); 
	CbrtpSetJitterCompensationForSession(pRtpSess, 60);
	CbrtpEnableAdaptiveJitterForSession(pRtpSess, TRUE);

	CbSipLogEx(INFO3, "AC: Set Local RTP Addr(%s), Local RTP Port(%d)\n",mParam->localIP, mParam->localPort);
	ret = CbrtpSetLocalAddrForSession(pRtpSess, mParam->localIP, mParam->localPort);
	if(0 > ret)
	{
		CbrtpDestorySession(pRtpSess);
		CbSipLogEx(ERR, "AC: open audio fail,set local address for rtpsession fail[localIP=%s,localPort=%d\n",
						mParam->localIP,
						mParam->localPort);
		return -1;
	}

	CbSipLogEx(INFO1, "AC: Set Remote RTP Addr(%s), Remote RTP Port(%d)\n",mParam->remoteIP, mParam->remotePort);
	CbrtpSetRemoteAddrForSession(pRtpSess, mParam->remoteIP, mParam->remotePort);
	if(0 > ret)
	{
		CbrtpDestorySession(pRtpSess);
		CbSipLogEx(ERR, "AC: open audio fail,set remote address for rtpsession fail\n");
		return -1;
	}

	CbrtpSetPayloadForSession(pRtpSess, mParam->sendCodecType);
//	if(tvPl > 0)
//	{
//		CbrtpSetTelEventPlNumber(NULL, tvPl);
//	}
	pRtpSess->nChID = boardCh;
 	pRtpSess->telephone_events_pt = mParam->dtmfpayload;
	CbrtpSetSignalHandlerForSession(pRtpSess, A3SB_RTP_SIGNAL_TELPH, (RtpCallback)sipRtpRecvTelephEventA, (unsigned long)pRTPInfo);
	CbrtpSetSignalHandlerForSession(pRtpSess, A3SB_RTP_SIGNAL_NETERR, (RtpCallback)sipRtpRecvNetErrEvent, (unsigned long)pRTPInfo);
	CbrtpSetSignalHandlerForSession(pRtpSess, A3SB_RTP_SIGNAL_TSJUMP, (RtpCallback)sipRtpRecvTimesJumpEvent, (unsigned long)pRTPInfo);
	CbrtpSetSignalHandlerForSession(pRtpSess, A3SB_RTP_SIGNAL_PAYLOADCHANGED, (RtpCallback)sipRtpPayloadChanged, (unsigned long)pRTPInfo);
	
	// Fix Bug: for re-Invite Operator 
//	RtpSession*  pOldRtpSess = NULL;
//	result = SipCallGetRtpSessionHandle(hCall, &pOldRtpSess);
//	if(0==result && NULL!=pOldRtpSess)
//	{
//		CbrtpDestorySession(pOldRtpSess);
//		pOldRtpSess = NULL;
//	}
		
	// Set RTP Session Handle 
	 SipRTPSetRtpSessionHandle(g_hRTPInfo, pRtpSess);
	

	// Start the DSP rouiter Working
	{
		if(e_SYNSIP_MEDIATYPE_SENDRECV == mParam->mode || e_SYNSIP_MEDIATYPE_RECVONLY == mParam->mode)
		{
			

			//if(!startRxIPDataFromRtp(boardCh, nUsingCodec, (DWORD)g_hRTPInfo)) //for Recv
			if(!startRxIPDataFromRtp(boardCh, nUsingCodec, (PDWORD)g_hRTPInfo)) //for Recv
			{		
				SipRTPSetRtpSessionHandle(g_hRTPInfo, NULL);
			
				closeIPChan(boardCh);

				CbrtpDisconnSignalHandlerForSession(pRtpSess,A3SB_RTP_SIGNAL_TELPH,(RtpCallback)sipRtpRecvTelephEventA);
				CbrtpDisconnSignalHandlerForSession(pRtpSess,A3SB_RTP_SIGNAL_NETERR,(RtpCallback)sipRtpRecvNetErrEvent);
				CbrtpDisconnSignalHandlerForSession(pRtpSess,A3SB_RTP_SIGNAL_TSJUMP,(RtpCallback)sipRtpRecvTimesJumpEvent);
				CbrtpDisconnSignalHandlerForSession(pRtpSess,A3SB_RTP_SIGNAL_PAYLOADCHANGED,(RtpCallback)sipRtpPayloadChanged);
				
				
				CbrtpDestorySession(pRtpSess);

				CbSipLogEx(ERR,"AC: open dsp for decode fail(chid=%04d)\n",boardCh);

				return -1;
			}
		}
		if(e_SYNSIP_MEDIATYPE_SENDRECV==mParam->mode || e_SYNSIP_MEDIATYPE_SENDONLY==mParam->mode)
		{
			//if(!startTxIPDataToRtp(boardCh, nUsingCodec, (DWORD)g_hRTPInfo)) //for Send
			if(!startTxIPDataToRtp(boardCh, nUsingCodec, (PDWORD)g_hRTPInfo)) //for Send
			{
				SipRTPSetRtpSessionHandle(g_hRTPInfo, NULL);

				closeIPChan(boardCh);

				CbrtpDisconnSignalHandlerForSession(pRtpSess,A3SB_RTP_SIGNAL_TELPH,(RtpCallback)sipRtpRecvTelephEventA);
				CbrtpDisconnSignalHandlerForSession(pRtpSess,A3SB_RTP_SIGNAL_NETERR,(RtpCallback)sipRtpRecvNetErrEvent);
				CbrtpDisconnSignalHandlerForSession(pRtpSess,A3SB_RTP_SIGNAL_TSJUMP,(RtpCallback)sipRtpRecvTimesJumpEvent);
				CbrtpDisconnSignalHandlerForSession(pRtpSess,A3SB_RTP_SIGNAL_PAYLOADCHANGED,(RtpCallback)sipRtpPayloadChanged);
				
				
				CbrtpDestorySession(pRtpSess);

				CbSipLogEx(ERR,"AC: open dsp for encode fail(chid=%04d)\n",boardCh);

				return -1;
			}
		}
	}

	return 0;
}

//B型卡
int SHNMOpenMediaChB(int boardID, int boardCh, MediaParam *mParam)
{
	RTPCodecSize sRtpCodecSize;
	sRtpCodecSize.nG711_a = Cfg.SipCfg.IpCfg[boardID].sRTPCodeSize.nG711_a;
	sRtpCodecSize.nG711_u = Cfg.SipCfg.IpCfg[boardID].sRTPCodeSize.nG711_u;
	sRtpCodecSize.nG729_a = Cfg.SipCfg.IpCfg[boardID].sRTPCodeSize.nG729_a;
	sRtpCodecSize.nGSM = Cfg.SipCfg.IpCfg[boardID].sRTPCodeSize.nGSM;
	sRtpCodecSize.nG723 = Cfg.SipCfg.IpCfg[boardID].sRTPCodeSize.nG723;
	sRtpCodecSize.nIlbc = Cfg.SipCfg.IpCfg[boardID].sRTPCodeSize.nIlbc;
	sRtpCodecSize.nG722 = Cfg.SipCfg.IpCfg[boardID].sRTPCodeSize.nG722;
	sRtpCodecSize.nAMR = Cfg.SipCfg.IpCfg[boardID].sRTPCodeSize.nAMR;
	sRtpCodecSize.nSilk = Cfg.SipCfg.IpCfg[boardID].sRTPCodeSize.nSilk;
	sRtpCodecSize.nOpus = Cfg.SipCfg.IpCfg[boardID].sRTPCodeSize.nOpus;
    sRtpCodecSize.nSilk_8K = Cfg.SipCfg.IpCfg[boardID].sRTPCodeSize.nSilk_8K;
	sRtpCodecSize.nOpus_8K = Cfg.SipCfg.IpCfg[boardID].sRTPCodeSize.nOpus_8K;
	CbSipLogEx(INFO3, "Media Open!packetsize(bid=%d,ch=%d,G711A=%d,G711U=%d,G729=%d)\n",boardID,boardCh,sRtpCodecSize.nG711_a, sRtpCodecSize.nG711_u,sRtpCodecSize.nG729_a);
	CbM537RTPSetPacketSize(boardID,boardCh,sRtpCodecSize);
 	CbM537RTPNewSession(boardID, boardCh, mParam->mode, mParam->localIP, 
 		mParam->localPort,mParam->remoteIP, mParam->remotePort , mParam->sendCodecType,mParam->sendCodecType,Cfg.SipCfg.nRTPAutoDir);	
	
	CbM537RTPSetDtmfPayload(boardID,Cfg.SipCfg.nProtocolType,boardCh,mParam->dtmfpayload);
	return 0;
}


int SHNMLockMediaChA(int boardID, int boardCh, MediaParam *mParam)
{	
	mParam->mode = 0;
	strcpy(mParam->localIP, Cfg.SipCfg.szSipIP);
	strcpy(mParam->remoteIP, "");
	mParam->localPort = g_pSipCardMgr->pRTPPortRangeFor32A->GetPort(boardID * 240 + boardCh);
	mParam->remotePort = 0;
	mParam->sendCodecType = 0;
	mParam->dtmfpayload = 101;

	return 0;
}

int SHNMLockMediaChB(int boardID, int boardCh, MediaParam *mParam)
{	
	mParam->mode = 0;
	strcpy(mParam->localIP, Cfg.SipCfg.IpCfg[boardID].szBoardIP);
	strcpy(mParam->remoteIP, "");
	mParam->localPort = g_pSipCardMgr->pRTPPortRangeFor2561B[boardID]->GetPort(boardCh);		//changed by netwolf for sc-5993
	mParam->remotePort = 0;
	mParam->sendCodecType = 0;
	mParam->dtmfpayload = 101;
	return 0;
}

int SHNMReleaseMediaChA(int boardID, int boardCh)
{
	int					nReturn = 0;
	RtpSession*			pRtpSession = NULL;
	SipChannel*			pCh = NULL;
	NtInt32s			chID = -1;



 	nReturn = SipRTPGetRtpSessionHandle(g_hRTPInfo, &pRtpSession);
	if(e_SYNSIP_OK != nReturn)
	{
		CbSipLogEx(ERR, "AC: invalid rtp handle in SHNMReleaseMediaChA\n");	
		return 0;
	}

	if(NULL != pRtpSession)
	{
		closeIPChan(boardCh);
		

		nReturn = CbrtpDisconnSignalHandlerForSession(pRtpSession,A3SB_RTP_SIGNAL_TELPH,(RtpCallback)sipRtpRecvTelephEventA);
		nReturn = CbrtpDisconnSignalHandlerForSession(pRtpSession,A3SB_RTP_SIGNAL_NETERR,(RtpCallback)sipRtpRecvNetErrEvent);
		nReturn = CbrtpDisconnSignalHandlerForSession(pRtpSession,A3SB_RTP_SIGNAL_TSJUMP,(RtpCallback)sipRtpRecvTimesJumpEvent);
		nReturn = CbrtpDisconnSignalHandlerForSession(pRtpSession,A3SB_RTP_SIGNAL_PAYLOADCHANGED,(RtpCallback)sipRtpPayloadChanged);

		CbrtpPrepareCloseSocket(pRtpSession);
	}
	return 0;

}

int SHNMReleaseMediaChB(int boardID, int boardCh)
{
	
	CbM537RTPDestroySession(boardID, boardCh);
	return 0;
	
}

int UpdateMediaCh(PCH_INFO pCh, MediaParam *mParam)
{
	int					nReturn = 0;
	SipChannel*			pSipCh = NULL;
	ESipChState			eChState = e_SIP_CHANNEL_IDLE;
	if(SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipCh) != 0)
	{
		CbSipLogEx(ERR, "LC: not found the channel in UpdateMediaCh(chid=%04d)\n",pCh->nAppCh);	
		return -1;
	}
	eChState = SipChGetCurrentState(pSipCh, FALSE);
	if(e_SIP_MEDIA_OPEN != eChState)
	{
		CbSipLogEx(ERR, "A3: channel(chid=%04d) is not opened(chState=%d)\n",pCh->nAppCh,eChState);
		return -1;
	}

	if(SIPGetBoardType(pCh->nBId) == SHN_32A_SIP)
	{
		nReturn = SHNMReleaseMediaChA(pCh->nBId, pCh->nAppCh);
		if(0 != nReturn)
		{
			return -1;
		}
		Sleep(10);
		nReturn = SHNMOpenMediaChA(pCh->nBId, pCh->nAppCh, mParam);
		if(0 != nReturn)
		{
			return -1;
		}
		return 0;
		
	}
	else if(SIPGetBoardType(pCh->nBId) == SHN_240B_SIP)
	{
		nReturn = SHNMReleaseMediaChB(pCh->nBId, pCh->nBCh);
		if(0 != nReturn)
		{
			return -1;
		}
		Sleep(10);
		nReturn = SHNMOpenMediaChB(pCh->nBId, pCh->nBCh, mParam);
		if(0 != nReturn)
		{
			return -1;
		}
		return 0;
	}
	
	return -1;
	
}

int MediaChSendDtmf(int ch,IN const char dtmfChar)
{
	int nReturn = 0;
	nReturn = SipRtpSendDtmfPackageForMedia(g_hRTPInfo,dtmfChar);
	return nReturn;

}

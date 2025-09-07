/*  SipMedia.h  */
#ifndef __SYNWAY_A3_SIPSOUND_H__
#define __SYNWAY_A3_SIPSOUND_H__

#include "../../protocol/voip.sip-synsip/SynStack.h"
#include "SipObjects.h"

#ifdef __cplusplus
extern "C"
{
#endif


int sipSoundInit(BOOL bHas32A, BOOL bHas240B);
int sipSoundOpen(IN SipCall* pCall, IN char* pLocalIp, IN int port, IN int tvPl);
void sipSoundClose(IN SipCall* _ca);
int WINAPI sipSoundStartRecvCB(IN PDWORD dwUser, IN int nCoderType,INOUT BYTE* pInBuffer, IN int nInLength);
int	WINAPI sipSoundStartSendCB(IN PDWORD dwUser, IN int nCoderType, INOUT BYTE* pInBuffer,IN int nInLength);

//Recv RFC2833 Telephone-Event Package by RTP Stack
void sipRtpRecvTelephEvent(IN RtpSession* tp_session, IN int type, IN unsigned long pCall);
void sipRtpRecvTelephEventA(RtpSession* rtp_session, int type, unsigned long pCall);
// Recv Network Error Event by RTP Stack
void sipRtpRecvNetErrEvent(IN RtpSession* rtp_session, IN const char* p_explain, IN LONG errcode, IN unsigned long user_data);

//ecv Timestamp Jump Event by RTP Stack
void sipRtpRecvTimesJumpEvent(IN RtpSession*	pRtpSess,IN ULONG* s, IN unsigned long ser_data);

void sipRtpPayloadChanged(IN	RtpSession*		rtp_session,  
								 IN	unsigned long			user_data);

int WINAPI sipSoundStartSendCBA(DWORD			dwUser,
								int				nCoderType, 
								BYTE*			pInBuffer,
								int				nInLength);
int WINAPI sipSoundStartRecvCBA(DWORD			dwUser, 
								int				nCoderType, 
								BYTE*			pInBuffer, 
								int				nInLength);
int  SipFaxSendT38Invite(IN SynSipCallHandle	hCall);
#ifdef __cplusplus
}
#endif

#endif /*__SYNWAY_A3_SIPSOUND_H__*/

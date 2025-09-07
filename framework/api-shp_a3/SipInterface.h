/*  SipInterface.h */
#ifndef __SYNWAY_A3_SIPINTERFACE_H__
#define __SYNWAY_A3_SIPINTERFACE_H__

typedef struct tagCH_INFO CH_INFO, *PCH_INFO;
typedef struct tagSYS_CONFIG SYS_CONFIG, *PSYS_CONFIG;
#define SIP_DTMF_BUFF_LEN 100
#include "../../protocol/voip.sip-synsip/SynStack.h"
#include "shpa3api.h"
struct SipSendSignalDTMF
{
	char	szDtmfBuffer[SIP_DTMF_BUFF_LEN];	//SIP信令方式发送的DTMF缓存
	int		nDtmfSendPos;
	int		nDtmfSavePos;
	DWORD	dwSendInteval;
};

int		SipIcInitLinuxBoard (int boardID, char *fileName);
void	SipIcUinitM537(void);
void	SipIcChCallProcInit(PCH_INFO pCh);
int		SipIcAutoDial(PCH_INFO pCh, LPCSTR szPhoNum);
int 	SipIcAutoDialByRegId(PCH_INFO pCh, LPCSTR szPhoNum, int nRegId);	//added by xudong for sip truck,2013.03.18
int		SipIcTransferTo(PCH_INFO pCh, LPCSTR szPhoNum);
int     SipIcSetMsgFieldParameter(PCH_INFO pCh,int nMsgType,DWORD dwParam, LPCSTR h_Name,LPCSTR h_Value);
BOOL	SipIcHangup(PCH_INFO pCh);
BOOL 	SipIcSetBindFlag(PCH_INFO pCh,BOOL bFlag);
BOOL	SipIcPickup(PCH_INFO pCh);
int		SipIcSearchIdleCalloutCh();
int     SipIcSearchIdleCalloutChB(u_short usFrom,u_short usTo);
void	SipIcCloseStack();
BOOL	SipIcPending(PCH_INFO pCh);//added by xudong for sc-6281, 2011.08.23
int		SipIcGetChCurrentState(PCH_INFO pCh, BOOL bNeedLock);
int		SipIcGetTxCallerId(PCH_INFO pCh, LPSTR pszPhoNum);
int		SipIcGetCallerIdEx(PCH_INFO pCh, LPSTR pszPhoNum);//qiweiguang aj-142
int		SipIcGetRemoteUri(PCH_INFO pCh, LPSTR pszRemoteUri);
int		SipIcGetLocalPortFromRequestURI(PCH_INFO pCh);
int		SipIcSetTxCallerId(PCH_INFO pCh, LPCSTR pszPhoNum);
int		SipIcGetRedirectionInfReason(PCH_INFO pCh);	
BOOL	SipIcSendDtmf(PCH_INFO pCh, LPCSTR pszDtmf, int nLen, int nSpecifyDtmfType);
BOOL	SipIcSendInfo(PCH_INFO pCh, int cor_enable);
BOOL 	SipIcSendDtmfForMedia(PCH_INFO pCh, LPCSTR pszDtmf, int nLen);
BOOL	SipIcStopSendDtmf(PCH_INFO pCh);//add by wza 2007.11.1
BOOL	TransportISIpV4(LPCSTR stringIp);
#ifndef MARVELL_LINUX
#define SIP_TIME_CIRCLE 25	//sip处理周期，每25个8ms
#else
#define SIP_TIME_CIRCLE 10	//sip处理周期，marvell不准确，一次需要20ms
#endif
void	SipIcOnTimer(PCH_INFO pCh,DWORD dwIntervalTime);
/* +++ start +++ add by jince problem:OS-1902 */
int     SipCheckNetOnTimer();
/* +++ end +++ */
int		SipIcGetUsingCodecType(PCH_INFO pCh);
BOOL	SipIcLoadConfigure(LPSTR lpFile);
BOOL	SipInitStack();
DWORD	WINAPI SipEventHandleThread(LPVOID lpParam);

#if defined(SMG3064_FR)|| defined(SBO2000_FR) || defined(SBC200)  ||defined(SBC60)

DWORD	WINAPI SipEventHandleThreadFR(LPVOID lpParam);
#endif
BOOL	SipIcCheckInitOk();
int		SipIcGetCallerId(PCH_INFO pCh, LPSTR pszPhoNum, int nGetPlace);
int	    SipIcGetUsertoUserInfo(PCH_INFO pCh, LPSTR pszUsertoUserInfo);
int		SipIcGetPhoNumStr(PCH_INFO pCh, LPSTR pszPhoNum);
int		SipIcGetPhoNumLen(PCH_INFO pCh);
int		SipIcSetChForwardNum(PCH_INFO pCh, LPCSTR pszForwardUri);
int		SipIcGetContactList(PCH_INFO pCh, LPSTR szContactList, int *pSize);
/* +++ start +++ add by jince problem:DS-13429 */
int     SipIcGetMessageToStrA(PCH_INFO pCh, LPSTR szType, LPSTR szBuffer,int *pSize);
/* +++ end +++ 2012.9.27 */
BOOL	SipCbSetAutoDialResult(int ch, WORD wDialResult, WORD wFailReason);
BOOL	SipIcLoadDllForSipStack(LPSTR errmsg);
void	SipIcFreeDllForSipStack();
/*add by qiweiguang 增加函数：只是卸载DLL 20090120*/
void 	SipIcOnlyFreeDllForSipStack();
/*add end*/
BOOL	SipCbStopRecAndPlayOnRemoteHangup(int ch);
void	SipCbClearStateTimeCount(int chid);
void	SipCbSkipStateTimeCount(int cid);
int		SipIcBoardRegister(int nBId, LPCSTR szRegSrvAddr, LPCSTR szUserName, LPCSTR szPasswd, LPCSTR szRealm, int nExpires);
int		SipIcRegisterIgnoreBId(BOOL bOnlyAddAuth, LPCSTR szRegSrvAddr, LPCSTR szOutBoundAddr, LPCSTR szUserName, LPCSTR szAuthUserName, LPCSTR szPasswd, LPCSTR szRealm, int nExpires, BOOL bImsNet, int nIPId, int nPortId, int nSipTransportProtocol, int siptrunkIndex);
int     SipIcSendAbrogateRegIgnoreBId(BOOL bOnlyAddAuth, LPCSTR szRegSrvAddr, LPCSTR szOutBoundAddr, LPCSTR szUserName, LPCSTR szCallID, LPCSTR szFromTag, LPCSTR szAuthUserName, LPCSTR szPasswd, LPCSTR szRealm, int nExpires, BOOL bImsNet, int nIPId, int nSipTransportProtocol, int siptrunkIndex);
int		SipIcChRegister(int nCh, LPCSTR szRegSrvAddr, LPCSTR szUserName, LPCSTR szPasswd, LPCSTR szRealm, int nExpires);
int		SipIcMultiChRegister(int nChFrom, int nChTo, LPCSTR szRegSrvAddr, LPCSTR szUserName, LPCSTR szPasswd, LPCSTR szRealm, int nExpires);
int		SipSetChCallDirection(int nCh, int nDirection);
int		SipSetKB(PCH_INFO pCh, BYTE btSigKB);	//added by xudong for SGW,201.01.24
int		SipGetKB(PCH_INFO pCh); //取得回铃状态下，对方发的是180还是183还是181，还是182
int		SipVirtualSetKB(PCH_INFO pCh, int* pnCurrPayload, int *pnRtpPayload, int * pnPtime, int *pnAmrAlign);
int		SipGetChCallDirection(int nCh,int* pnDirection);
int		SipIcSubScribe(PCH_INFO pCh, LPCSTR lpPhoNum);
int		SipSetMaxWaitAutoDialAnswerTime(PCH_INFO pCh, int nSeconds);//added by yy for SC-5215, 2010.08.25
WORD  	SipIcChkAutoDial(PCH_INFO pCh);
int     SipIcSetTxUserName(PCH_INFO pCh, LPCSTR pszUserName);
int		SipIcGetStunPublicIP(int nBid,unsigned short LocalPort,int nStunServerPort, char *pstrStunServer,StunAddress4 *stunServerAdd,int flag);
int		SipSendOutCallOptions();
//+++start+++ added by xudong for send option,2015.03.03

int 	SipIcSendOptions(char *pRemoteAddr, int nIPId, int nPortId, char *pName, char *pdata, int nSipTransportProtocol);

int 	SipIcGetRemoteStatusByOptions(char *pRemoteAddr);
int 	SipIcFreeOptionsInfo();
void     SipIcSetSipChUnusableFor905x();
//+++end+++ added by xudong for send option,2015.03.03
/*add by qiweiguang for sc-2325*/
 int SipIcGetReferState(PCH_INFO pCh);
/*add end*/
 int SipIcGetInfoDtmfBuffLen(PCH_INFO pCh);
int		SipIcSetIpAddr(PCH_INFO pCh,LPCSTR pszIPAddr);
int SipIcSetDscpCtrl(PVOID pDscpCtrl);
//+++START+++ added by netwolf for SC-3015
int	SipIcGetBoardRegStatus(int nBId,LPSTR pszRegFailInfo);
int	SipIcGetChRegStatus(int nChId,LPSTR pszRegFailInfo);
//+++ END +++ added by netwolf for SC-3015
//+++start+++ added by netwolf for ipcard 注册中
void SipChangeState();
//+++ end +++ added by netwolf for ipcard 注册中

int SipGetPendingReason(int ch);
int	GetSipDriverVersion(char *pSipDriverVersion);
extern  HANDLE	hSipEvtThread[5];

#if defined(SMG3064_FR)|| defined(SBO2000_FR) || defined(SBC200)  ||defined(SBC60)

extern  HANDLE	hSipEvtThreadFR;
#endif
int SipIcIpGetBoardMacAddr(int boardID, PUCHAR pucBoardMacAddr);//added by dwf for DS-5187 ,2011.12.12
int SipIcGetSDPMessage(PCH_INFO pCh, LPSTR szSDPMsg, int *pSize);//added by dwf for DS-7229,2012.02.23
void SetSipSyslogLevel(int nLevel);
int SipIcSetTrunkAudioCodec(int nIndex, unsigned int nCodecCount, int *nAudioCodec, int *nCodecTime, IN char* szIP, char *szRegister, char *szRealm, char *szOutBoundIP, int bSipEnableEncrypt, unsigned char *ucEncryptkey);
int SipGetIPbyDomainName(char* DomainName, char *IPAddress);
int SipTrunkGetInviteNum(char* szRemoteHost);
/* +++ start +++ add by jince problem:OS-4474 */
int     SipMsgSetHeader(int nCh,char* h_Name,char* h_Value);
/* +++ end +++ 2014.1.21 */
#endif /*__SYNWAY_A3_SIPINTERFACE_H__*/


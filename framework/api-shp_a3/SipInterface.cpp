/*  SipInterface.cpp  */

#include "platform/compat.h"

#ifdef OS_UNIX
#include <netdb.h>
#include <sys/socket.h>
#endif

#include "../../protocol/voip.sip-synsip/SynStack.h"
#include "SipLogical.h"
#include "SipObjects.h"
#include "SipMedia.h"
#include "SipInterface.h"
#include "SipExport.h"
#include "shssm.h"
#include "hwdll.h"
#include "mediach.h"
#ifdef OS_MSWIN
#include <iphlpapi.h>
#endif
#define	MAX_SIPEVT_THREAD 5
#include <cstring>
HANDLE	hSipEvtThread[5];

#if defined(SMG3064_FR)|| defined(SBO2000_FR) || defined(SBC200) ||defined(SBC60)

HANDLE	hSipEvtThreadFR;
#endif

extern unsigned short g_usVlanID[MAX_ETH];
extern unsigned short g_usConnectWay[MAX_ETH];
extern int	g_nEnableVlanEth1;
BOOL g_bExitSipEventThread = FALSE;
extern BOOL g_bOctExist;
extern void ChannelToNextStep(PCH_INFO pCh, int nNewStep);
extern int GetRtpCount(int octid, int nCh, int nIPId);
extern int HwDeActiveRtpSession(int nBId,int nBCh);
extern void InitActiveSessionCh(int nCh);
extern CRITICAL_SECTION csSipGlobalLock;  //added by netwolf for sc-5148,2010.08.18
//vector<PRegisterSipInfo> g_vRegisterSipInfo;
vector<PSendOptionInfo> g_vSendOptionInfo;
map<int,PRegisterSipInfo> g_mpRegisterSipInfo;
char g_szShaihaoText[25][200] =
					{
						"normal",
						"not exist",
						"power off",
						"suspended",
						"is talking",
						"no answer",
						"wrong number",
						"number expired",
						"can not be connected",
						"user busy",
						"out of service",
						"call waiting",
						"call reminder",
						"inconvenient answer",
						"do not disturb",
						"local number",
						"field number",
						"transfer unsuccessful",
						"line busy",
						" ",
						" ",
						" ",
						" ",
						" ", 
						" "
						};

int SipIcInitLinuxBoard (int boardID, char *fileName)
{
	return CbM537InitLinuxBoard(boardID, fileName);
}

void SipIcUinitM537(void)
{
	CbUinitM537();
}

BOOL SipIcLoadDllForSipStack(LPSTR errmsg)
{
	return LoadDllForSipStack(errmsg);
}

void SipIcFreeDllForSipStack()
{
	FreeDllForSipStack();
}

/*add by qiweiguang 增加函数：只是卸载DLL 20090120*/
void SipIcOnlyFreeDllForSipStack()
{
	OnlyFreeDllForSipStack();
}
/*add end*/

#if defined(SMG3064_FR)|| defined(SMG3064_MO) || defined(SBO2000_FR) || defined(SBO2000_MO)
extern int GetPosNum(const char *file);
#endif


BOOL SipIcLoadConfigure(LPSTR lpFile)
{
	LPCTSTR	lpSec;
	char  szKey[100];
	char  strRead[100];
	int   nMinPort, nMaxPort;	
	int	  nCount = 0;
	char* pSperToken = NULL;
	int	  nAudioLstCount = 0;
	int	  dwDataAppend[MAX_AUDIO_CODEC_COUNT] = {-1};
	char  szSipDisplayname[56]="";
	char  BoardId_x[20];
	map<string, int> ip_map;
	pair<map<string,int>::iterator, bool> ip_pair;
	int nAudioListNum = 0;
	ESynCardType eCardType = UNKNOWN_CARD_TYPE;
	int i = 0, j = 0;
	char *prefix = NULL; 
	char *pSafe = NULL;
	NatType nreturn = StunTypeUnknown;
	bool preservePort = false;
	bool hairpin = false;
	StunAddress4 g_stunServerAdd;
	StunAddress4 stunServerAdd;
	char szLocalPort[MAX_TEXTINFO_LENGTH] = {0};
	char *pIP = NULL;
	int nFaxMode = 0;
	struct in_addr inaddr;
	stunServerAdd.addr = 0;
	stunServerAdd.port = 0;
	g_stunServerAdd.addr = 0;
	g_stunServerAdd.port = 0;
	/************************************************************************/
	/* IP 卡 通用配置项                                                                     */
	/************************************************************************/
	for (int e=0; e<MAX_ETH; e++)
	{
		Cfg.SipCfg.nVlanId[e] = g_usVlanID[e];
		Cfg.SipCfg.nConnectWay[e] = g_usConnectWay[e];
	}
	Cfg.SipCfg.nEnableVlanEth1 = g_nEnableVlanEth1;

	lpSec = "SIP";
	//+++start+++ added by netwolf for SC-5154,2010.08.12
	Cfg.SipCfg.wMaxWaitAutoDialAnswerTime = GetPrivateProfileInt(lpSec, "MaxWaitAutoDialAnswerTime", 60, lpFile);
	Cfg.SipCfg.wMaxWaitAutoDialAnswerTime *= 1000;
	//+++ end +++ added by netwolf for SC-5154,2010.08.12
	Cfg.SipCfg.nRegExpiresoffset = GetPrivateProfileInt("SIP", "RegExpiresoffset", 100, lpFile);

	strcpy(Cfg.SipCfg.szSipIP, "0.0.0.0");

	for (int nEthNo=0; nEthNo<ETH_NUM; ++nEthNo)
	{
		sprintf(szKey, "NetMode%d", nEthNo+1);
		if (nEthNo < 2 && 2 == GetPrivateProfileInt("NetConfig", szKey, 1, "SMGConfig.ini"))
		{//只有前面2个网口支持 PPPoE
			sprintf(szKey, "ppp0_ipaddr%d", nEthNo+1);
			GetPrivateProfileString("NetConfig", szKey, "0.0.0.0", Cfg.SipCfg.szSipIPArray[nEthNo], 256, "SMGConfig.ini");
			sprintf(szKey, "ppp0_subnet%d", nEthNo+1);
			GetPrivateProfileString("NetConfig", szKey, "0.0.0.0", Cfg.SipCfg.szSubnetArray[nEthNo], 256, "SMGConfig.ini");
		}
		else
		{
			sprintf(szKey, "IpAddr%d", nEthNo+1);
			GetPrivateProfileString("NetConfig", szKey, "0.0.0.0", Cfg.SipCfg.szSipIPArray[nEthNo], 256, "SMGConfig.ini");
			sprintf(szKey, "Subnet%d", nEthNo+1);
			GetPrivateProfileString("NetConfig", szKey, "255.255.255.0", Cfg.SipCfg.szSubnetArray[nEthNo], 256, "SMGConfig.ini");
		}
		
		sprintf(szKey, "IpAddr%d_v6", nEthNo+1);
		GetPrivateProfileString("NetConfig", szKey, "::", Cfg.SipCfg.szSipIPV6Array[nEthNo], 256, "SMGConfig.ini");
		sprintf(szKey, "Subnet%d_v6", nEthNo+1);
		GetPrivateProfileString("NetConfig", szKey, "64", Cfg.SipCfg.szSubnetV6Array[nEthNo], 256, "SMGConfig.ini");
	}

	//szSipIP3 read from cpld
#if defined(SMG3064_FR)|| defined(SMG3064_MO) || defined(SBO2000_FR) || defined(SBO2000_MO)
	char IPAddr[50] = "";
	int nPosNum = GetPosNum("/dev/reset");
	switch (nPosNum)
	{
	case 0: //master
		strcpy(IPAddr, "169.254.1.100");
		break;
	case 1: //s1
		strcpy(IPAddr, "169.254.1.201");
		break;
	case 2://s2
		strcpy(IPAddr, "169.254.1.202");
		break;
	case 3://s3
		strcpy(IPAddr, "169.254.1.203");
		break;
	case 4://s4
		strcpy(IPAddr, "169.254.1.204");
		break;
	case 5://m1
		strcpy(IPAddr, "169.254.1.101");
		break;
	case 6://m2
		strcpy(IPAddr, "169.254.1.102");
		break;
	case 7://m3
		strcpy(IPAddr, "169.254.1.103");
		break;
	case 8://m4
		strcpy(IPAddr, "169.254.1.104");
		break;
	default:
		strcpy(IPAddr, "169.254.1.100"); //uniway-fr
		break;
	}
	strcpy(Cfg.SipCfg.szSipIPArray[INTERNEL_COMM_ETH_USE_NUMBER], IPAddr);
#endif

	GetPrivateProfileString(lpSec,"LocalSipPort", "5060", szLocalPort, MAX_TEXTINFO_LENGTH-1, lpFile);
	Cfg.SipCfg.nSipPortCnt = 0;
	prefix = strtok_r(szLocalPort, ",", &pSafe);  
    while(prefix != NULL && Cfg.SipCfg.nSipPortCnt < MAX_SIP_PORT_NUM-1)
	{  
		Cfg.SipCfg.dwSipPortArray[Cfg.SipCfg.nSipPortCnt++] = atoi(prefix);
        prefix = strtok_r(NULL, ",", &pSafe);  
    }
    Cfg.SipCfg.bTlsEnable = GetPrivateProfileInt(lpSec, "TlsEnable", 0, lpFile);
    if (Cfg.SipCfg.bTlsEnable)
    {
		Cfg.SipCfg.dwSipTlsPort = GetPrivateProfileInt(lpSec, "LocalSipTlsPort", 5061, lpFile);
		
		for (int nPortNo=0; nPortNo<Cfg.SipCfg.nSipPortCnt; ++nPortNo)
		{
			if (Cfg.SipCfg.dwSipTlsPort == Cfg.SipCfg.dwSipPortArray[nPortNo])
			{
				//增加保护，防止老版本升级到有TLS版本时，占用了TLS端口，导致sip协议栈初始化失败。
				Cfg.SipCfg.dwSipTlsPort = Cfg.SipCfg.dwSipTlsPort + 1;
			}
			
			if(Cfg.SipCfg.dwSipPortArray[nPortNo] > 0xffff || Cfg.SipCfg.dwSipPortArray[nPortNo] <= 0x400) 
			{
				wsprintf(szSsmErrMsg,"SIP Localport config error(1024 < Localport < 65536)!\n");
				return FALSE;	
			}
		}
	}
	/*+++ start +++ add by jince problem:Ds-9823*/
	GetPrivateProfileString(lpSec, "RemoteReferRgsSipIP", "0.0.0.0", Cfg.SipCfg.szRemoteReferRgsSipIP, 256, lpFile);
	Cfg.SipCfg.dwRemoteReferPort = GetPrivateProfileInt(lpSec, "RemoteReferPort", 5060, lpFile);
	/*+++ end +++*/
	
	/* +++ start +++ add by jince problem:DS-28595 */
	Cfg.SipCfg.bIms = GetPrivateProfileInt(lpSec, "SipIms", 0, lpFile);
	/* +++ end +++ 2014.4.29 */
	
	/* +++ start +++ add by jince problem:OS-1773 */
	Cfg.SipCfg.nDscpFlag  = GetPrivateProfileInt(lpSec, "DscpFlag", 0, lpFile);
    Cfg.SipCfg.nDscpValue = GetPrivateProfileInt(lpSec, "DscpValue",0, lpFile);
	/* +++ end +++ */

	/* +++ start +++ add by zhanghaihua for DS-28674 支持Rport字段 */
	// 增加从配置文件读取是否使用rport字段
	Cfg.SipCfg.nIsUsedRport = GetPrivateProfileInt(lpSec,"UseRport",0,lpFile);
	Cfg.SipCfg.nSipAutoDetectNat = GetPrivateProfileInt(lpSec, "AutoDetectNat", 0, lpFile);
	/* +++ end +++ add by zhanghaihua 2014.06.11 */

#if !defined(SMG3064_FR) && !defined(SMG3064_MO)
	//是否开启来源地址回复标识
	Cfg.SipCfg.nIsUseInviteSrcHost = GetPrivateProfileInt(lpSec,"UseIvtSrcHost",0,lpFile);
#endif

	Cfg.SipCfg.nEnablePolicy = GetPrivateProfileInt(lpSec, "EnablePolicy", 0, lpFile);

	Cfg.SipCfg.nAudioSelect = GetPrivateProfileInt(lpSec,"AudioSelect",0,lpFile); 

	GetPrivateProfileString(lpSec, "LogFile", "synsip.log", Cfg.SipCfg.pSipLogFile, 256, lpFile);
	
	//+++start+++ added by ykf for DS-51027 客户使用SBO要实现两个功能 2017.01.03
	Cfg.SipCfg.nDealMedia = GetPrivateProfileInt("SIP", "EnableDealMedia", 1, "ShConfig.ini");
	//+++end+++ added by ykf for DS-51027

	Cfg.SipCfg.nViaNotChange = GetPrivateProfileInt("SIP", "ViaNotChange", 0, "ShConfig.ini");
	
	Cfg.SipCfg.nUseDefaultPtime = GetPrivateProfileInt("SystemConfig", "EnableDefaultPtime", 1, "ShConfig.ini");

	Cfg.SipCfg.nAPPRegisterExpire = GetPrivateProfileInt(lpSec,"APPRegisterExpire",0,lpFile);

	int nSetSyslog = GetPrivateProfileInt("SysInfo","SetSyslog",0,"SMGConfig.ini");
	if (nSetSyslog)
	{
		Cfg.SipCfg.dwSipDebugLevel = GetPrivateProfileInt("SysInfo","SyslogLevel",0,"SMGConfig.ini");
	}
	else
	{
		Cfg.SipCfg.dwSipDebugLevel = 0;
	}
//	Cfg.SipCfg.dwSipDebugLevel = GetPrivateProfileInt(lpSec, "LogLevel", 1, lpFile);
	if(Cfg.SipCfg.dwSipDebugLevel<0 || Cfg.SipCfg.dwSipDebugLevel>7) 
	{
		Cfg.SipCfg.dwSipDebugLevel = 6;
	}

	switch(Cfg.SipCfg.dwSipDebugLevel)
	{
	case 3:
		Cfg.SipCfg.dwSipDebugLevel = 2;	
		break;
	case 4:
		Cfg.SipCfg.dwSipDebugLevel = 3;
		break;
	case 6:
		Cfg.SipCfg.dwSipDebugLevel = 7;
		break;
	default:
		Cfg.SipCfg.dwSipDebugLevel = 0;
	}
	//add by qwg for Version
	memset(Cfg.SipCfg.szSipDriverVersion,0,255);
	//+++start+++ modified by xudong for DS-6674
	GetPrivateProfileString(lpSec, "UserAgent", "", Cfg.SipCfg.szSipDriverVersion, 255, lpFile);
	if (Cfg.SipCfg.szSipDriverVersion[0] == '\0')
	{
		GetSipDriverVersion(Cfg.SipCfg.szSipDriverVersion);
	}
	//+++ end +++ modified by xudong for DS-6674

	//add end
	for(int nEthNo=0; nEthNo<ETH_NUM; ++nEthNo)
	{
		char szSecond[56] = "\0";
		sprintf(szSecond,"EnableNat%d", nEthNo+1);
		Cfg.SipCfg.nEnableNatArray[nEthNo] = GetPrivateProfileInt("NetConfig", szSecond, 0, "SMGConfig.ini");
		if(Cfg.SipCfg.nEnableNatArray[nEthNo])
		{
			sprintf(szSecond,"NatType%d",nEthNo+1);
			Cfg.SipCfg.nNatTypeArray[nEthNo] = GetPrivateProfileInt("NetConfig", szSecond, 0, "SMGConfig.ini");
			if(Cfg.SipCfg.nNatTypeArray[nEthNo] == 1)
			{
				//SIP NAT探测
				Cfg.SipCfg.nEnableSIPStun = GetPrivateProfileInt(lpSec, "EnableSIPStun", 0, lpFile);
				memset(Cfg.SipCfg.szSipStunPublicIP,0,MAX_SIPIP_ADDR_LENGTH);
				Cfg.SipCfg.nSipStunPublicPort = 0;
				memset(Cfg.SipCfg.szSIPStunServerAddr,0,MAX_SIPIP_ADDR_LENGTH);
				Cfg.SipCfg.nSIPNatType = StunTypeUnknown;
				Cfg.SipCfg.dwSIPStunServerAddr = 0;
				GetPrivateProfileString(lpSec, "SIPStunServerIP", "0.0.0.0", Cfg.SipCfg.szSIPStunServerAddr, MAX_SIPIP_ADDR_LENGTH, lpFile);

				//SIP Stun探测 
				if(1 == Cfg.SipCfg.nEnableSIPStun)
				{
					stunServerAdd.addr = inet_addr(Cfg.SipCfg.szSipIP);
					CbstunParseServerName(Cfg.SipCfg.szSIPStunServerAddr,&g_stunServerAdd);
					for (j=0; j<Cfg.SipCfg.nSipPortCnt; j++)
					{
						nreturn = CbstunNatType(&g_stunServerAdd,false,&preservePort,&hairpin,(WORD)Cfg.SipCfg.dwSipPortArray[j],&stunServerAdd,0);
						if((StunTypeUnknown != nreturn) && (StunTypeFailure != nreturn) /*&& (StunTypeOpen != nreturn)*/ &&(StunTypeBlocked != nreturn))
						{
							Cfg.SipCfg.nSIPNatType = nreturn;
							Cfg.SipCfg.nSipStunPublicPort = stunServerAdd.port;	
							inaddr.s_addr = ntohl(stunServerAdd.addr);
							pIP = inet_ntoa(inaddr);
							strncpy(Cfg.SipCfg.szSipStunPublicIP,pIP,strlen(pIP));
							Cfg.SipCfg.dwSIPStunServerAddr = g_stunServerAdd.addr;
						}
						//取消NAT
						else
						{
							Cfg.SipCfg.nEnableSIPStun = 0;
							Cfg.SipCfg.nSIPNatType = StunTypeUnknown;
						}
					}
				}
			}
			else
			{
				Cfg.SipCfg.nEnableSIPStun = 0;
				sprintf(szSecond, "MapIP%d", nEthNo+1);
				GetPrivateProfileString("NetConfig", szSecond, Cfg.SipCfg.szSipIPArray[nEthNo], Cfg.SipCfg.szMapIPArray[nEthNo], 256, "SMGConfig.ini");
			}
		}
		else
		{
			Cfg.SipCfg.nEnableSIPStun = 0;
		}
	}
	Cfg.SipCfg.nAlwaysMapAddr = GetPrivateProfileInt("NetConfig", "AlwaysMapAddr", 0, "SMGConfig.ini");
	Cfg.SipCfg.dwSipNetCheckTimer = GetPrivateProfileInt(lpSec, "NetworkCheckInterval", 60, lpFile);
	if(60 > Cfg.SipCfg.dwSipNetCheckTimer)
	{
		Cfg.SipCfg.dwSipNetCheckTimer = 60;
	}
	GetPrivateProfileString(lpSec, "StunMaskAddr", "255.255.255.255", Cfg.SipCfg.szSIPStunMaskAddr, MAX_SIPIP_ADDR_LENGTH, lpFile);
	
	Cfg.SipCfg.dwSipHeartInterval = GetPrivateProfileInt(lpSec, "HeartInterval", 0, lpFile);
	//+++start+++ added by netwolf for sc-4454 兼容5100以前的发布版本
	if(Cfg.SipCfg.dwSipHeartInterval == 0)
		Cfg.SipCfg.dwSipHeartInterval = GetPrivateProfileInt(lpSec, "UdpHeartTime", 0, lpFile);
	//+++ end +++ added by netwolf for sc-4454 兼容5100以前的发布版本
	if(0 >= Cfg.SipCfg.dwSipHeartInterval)
	{
		Cfg.SipCfg.dwSipHeartInterval = 0;
	}
	else
	{
		if(Cfg.SipCfg.dwSipHeartInterval < 400)
		{
			Cfg.SipCfg.dwSipHeartInterval = 400;
		}
		if(Cfg.SipCfg.dwSipHeartInterval >= 3600000)
		{
			Cfg.SipCfg.dwSipHeartInterval = 3600000;
		}
		
	}
	Cfg.SipCfg.nAutoHangupInterVal = GetPrivateProfileInt(lpSec, "AutoHangupInterVal", 0, lpFile);
	Cfg.SipCfg.dwSIPStunHeartInterVal = GetPrivateProfileInt(lpSec, "SIPStunHeartInterVal", 0, lpFile);
	if((0 >= Cfg.SipCfg.dwSIPStunHeartInterVal) || (0 == Cfg.SipCfg.nEnableSIPStun) ||(StunTypeUnknown ==Cfg.SipCfg.nSIPNatType))
	{
		Cfg.SipCfg.dwSIPStunHeartInterVal = 0;
	}
	else
	{
		if(Cfg.SipCfg.dwSIPStunHeartInterVal < 1000)
		{
			Cfg.SipCfg.dwSIPStunHeartInterVal = 1000;
		}
		if(Cfg.SipCfg.dwSIPStunHeartInterVal >= 3600000)
		{
			Cfg.SipCfg.dwSIPStunHeartInterVal = 3600000;
		}
		
	}
	/* ++++ start +++++ add by jince 问题单号：DS-35175 */
	Cfg.SipCfg.bSipSessionExpiresEnable = GetPrivateProfileInt(lpSec, "SipSessionExpiresEnable", 0, lpFile);
	if (Cfg.SipCfg.bSipSessionExpiresEnable)
	{
		Cfg.SipCfg.nSipSessionExpiresMin = GetPrivateProfileInt(lpSec, "SipSessionExpiresMin", 0, lpFile);
		if (Cfg.SipCfg.nSipSessionExpiresMin < 90)
			Cfg.SipCfg.nSipSessionExpiresMin = 90;

		Cfg.SipCfg.nSipSessionExpires = GetPrivateProfileInt(lpSec, "SipSessionExpires", 0, lpFile);
		if (Cfg.SipCfg.nSipSessionExpires < Cfg.SipCfg.nSipSessionExpiresMin)
			Cfg.SipCfg.nSipSessionExpires = Cfg.SipCfg.nSipSessionExpiresMin;
	}
	/* +++++ end ++++++ 2015.1.7 */
	Cfg.SipCfg.nSipTransportProtocolUnused = GetPrivateProfileInt(lpSec, "SipTransportProtocol", 0, lpFile);
	if (1 == Cfg.SipCfg.nSipTransportProtocolUnused)
	{
		Cfg.SipCfg.nSipTransportProtocolUnused = IPPROTO_TCP;
	}
	else
	{
		Cfg.SipCfg.nSipTransportProtocolUnused = IPPROTO_UDP;
	}
	
	/* +++ start +++ add by jince probelm:DS-19236 是否检查200OK的ACK回复 */
	Cfg.SipCfg.bRetransmitLost200OK = (BOOL)GetPrivateProfileInt(lpSec, "RetransmitLost200OK", 0, lpFile);
	/* +++ end +++ 2013.6.19 */

	Cfg.SipCfg.nSipEvtThreadPool = GetPrivateProfileInt(lpSec, "EventThreadNum", 1, lpFile);
	if(1 > Cfg.SipCfg.nSipEvtThreadPool) 
		Cfg.SipCfg.nSipEvtThreadPool = 1;
	else if(MAX_SIPEVT_THREAD < Cfg.SipCfg.nSipEvtThreadPool) 
		Cfg.SipCfg.nSipEvtThreadPool = MAX_SIPEVT_THREAD;
	
	Cfg.SipCfg.nUseSipKB = GetPrivateProfileInt(lpSec, "UseSipKB", 0, lpFile);
	
	GetPrivateProfileString(lpSec, "RTPRange", "6000,10000", strRead, 50, lpFile);
	sscanf(strRead, "%d,%d", &nMinPort, &nMaxPort);
	if(nMinPort<1024 || nMaxPort>65535)
	{
		nMinPort = 6000;
		nMaxPort = 10000;
	}
	Cfg.SipCfg.nSipMinRtpPort = nMinPort;
	Cfg.SipCfg.nSipMaxRtpPort = nMaxPort;
	
	/*add by qiweiguang for sc-2411*/
	Cfg.SipCfg.iSipCallCheckInterval = GetPrivateProfileInt(lpSec, "SipCallCheckInterval",0,lpFile);
	if(Cfg.SipCfg.iSipCallCheckInterval < 0)
	{
		Cfg.SipCfg.iSipCallCheckInterval = 0;
	}
	/*add end*/	
	Cfg.SipCfg.nSetUsername = GetPrivateProfileInt(lpSec, "SetUsername",0,lpFile);
	Cfg.SipCfg.nSetDisplayName = GetPrivateProfileInt(lpSec, "SetDisplayName",0,lpFile);
	//+++start+++ added by xudong for DS-3685
	Cfg.SipCfg.dwRemoteCrashCheckInterval = GetPrivateProfileInt(lpSec, "RemoteCrashCheckInterval", 0, lpFile);
	if (Cfg.SipCfg.dwRemoteCrashCheckInterval < 0)
	{
		Cfg.SipCfg.dwRemoteCrashCheckInterval = 0;
	}
	//+++ end +++ added by xudong for DS-3685
	//+++start+++ added by netwolf for OS-2029,远端RTP端口自动检测
	Cfg.SipCfg.nRTPAutoDir = GetPrivateProfileInt(lpSec, "AutoDetectRemoteRTPAddress", 0, lpFile);
	if (Cfg.SipCfg.nRTPAutoDir != 1)
	{
		Cfg.SipCfg.nRTPAutoDir = 0;
	}
	//+++ end +++ added by netwolf for OS-2029,远端RTP端口自动检测
	//+++ start +++ added by netwolf for os-301,查找空闲通道忽略用户名
	Cfg.SipCfg.nIgnoreUserName = GetPrivateProfileInt(lpSec, "IgnoreUserName", 0, lpFile);
	if (Cfg.SipCfg.nIgnoreUserName != 1)
	{
		Cfg.SipCfg.nIgnoreUserName = 0;
	}
	//+++  end +++ added by netwolf for os-301,查找空闲通道忽略用户名

	//+++start+++ added by ym for 网卡驱动发送RTP包是否计算udp校验和 2014/11/06
	Cfg.SipCfg.nIsCalUpdCheckSum = GetPrivateProfileInt(lpSec, "CalUdpCheckSum", 1, lpFile);
	if (Cfg.SipCfg.nIsCalUpdCheckSum != 1)
	{
		Cfg.SipCfg.nIsCalUpdCheckSum = 0;
	}
	//+++ end +++ added by ym for 网卡驱动发送RTP包是否计算udp校验和 2014/11/06
	
	//+++start+++ added by xudong for bond, 2014/12/23
	Cfg.SipCfg.nEnableBond = GetPrivateProfileInt(lpSec, "EnableBond", 0, lpFile);
	if (Cfg.SipCfg.nEnableBond != 1)
	{
		Cfg.SipCfg.nEnableBond = 0;
	}
	//+++ end +++ added by xudong for bond, 2014/12/23

	//+++ start +++ add by fangbo for DS-46898, 2016-06-23
	Cfg.SipCfg.nEnableInviteTo = GetPrivateProfileInt(lpSec, "EnableInvite", 0, lpFile);
	if (Cfg.SipCfg.nEnableInviteTo != 1)
	{
		Cfg.SipCfg.nEnableInviteTo = 0;
	}
	else 
	{
		GetPrivateProfileString(lpSec, "SipInviteToContent", "", Cfg.SipCfg.szAddInviteTobuf, MAX_SIPIP_ADDR_LENGTH, lpFile);
	}
	//+++ end +++ add by fangbo for DS-46898, 2016-06-23
	

	//+++start+++ added by netwolf for SC-5158,2010.08.12
	Cfg.SipCfg.nTotalMultiRegNum = GetPrivateProfileInt(lpSec, "SipTotalMultiRegNum",0,lpFile);
//	if(Cfg.SipCfg.nTotalMultiRegNum < MAX_BOARD && Cfg.SipCfg.nTotalMultiRegNum > 0) //changed by dwf for DS-5088 ,2011.11.22
	if(Cfg.SipCfg.nTotalMultiRegNum > 0)	//added by dwf for DS-5088 ,2011.11.22
	{
		//+++start+++ added by dwf for DS-5088 ,2011.11.22
		//allocate channel registration information memory dynamically
		Cfg.SipCfg.MultiChReg = (SynSipMultiChReg*)malloc(sizeof(SynSipMultiChReg) * Cfg.SipCfg.nTotalMultiRegNum);
		if (NULL == Cfg.SipCfg.MultiChReg)
		{
			wsprintf(szSsmErrMsg,"SIP MultiChReg malloc failure \n");
			return FALSE;
		}
		else
		{
			memset(Cfg.SipCfg.MultiChReg, 0, (sizeof(SynSipMultiChReg) * Cfg.SipCfg.nTotalMultiRegNum));
		}
		//+++ end +++ added by dwf for DS-5088 ,2011.11.22
		for(i = 0; i < Cfg.SipCfg.nTotalMultiRegNum; i++)
		{
			char szMultiTemp[MAX_SIPIP_ADDR_LENGTH];
			sprintf(szMultiTemp,"Username[%d]",i);
			GetPrivateProfileString(lpSec, szMultiTemp, "unknown", Cfg.SipCfg.MultiChReg[i].szRegUserName, 56, lpFile);
			if('\0' == Cfg.SipCfg.MultiChReg[i].szRegUserName[0])
			{
				sprintf(Cfg.SipCfg.MultiChReg[i].szRegUserName, "unknown");	
			}
			sprintf(szMultiTemp,"Domain[%d]",i);
			GetPrivateProfileString(lpSec, szMultiTemp, "localhost", Cfg.SipCfg.MultiChReg[i].szRegServerAddress, 56, lpFile);

			//+++start+++ added by dwf for DS-5088 ,2011.11.30
			//check server address
			if(strcmp(Cfg.SipCfg.MultiChReg[i].szRegServerAddress,"localhost") == 0)
			{
				wsprintf(szSsmErrMsg,"The configure option of \"Domain[%d]\" hasn't been read in configure file!\n", i);
				return FALSE;
			}
			char tempServeAdd[MAX_SIPIP_ADDR_LENGTH]={0};
			char seps[] = ".";
			char* token=NULL;
			short nNum = 0;
			int nNumValue = 0;
			char* pSafe=NULL;
			strcpy(tempServeAdd,Cfg.SipCfg.MultiChReg[i].szRegServerAddress);
			token=strtok_r(tempServeAdd,seps,&pSafe);
			while (token)
			{
				++nNum;
				char* pChNum = token;
				while (*pChNum != '\0')
				{
					if ((*pChNum >= '0' && *pChNum <= '9') || *pChNum == ':')
					{
						pChNum++;
					}
					else
					{
						wsprintf(szSsmErrMsg,"The server address of \"Domain[%d]\" is wrong in configure file!\n", i);
						return FALSE;
					}
				}
				nNumValue = atoi(token);
				if (nNumValue>255 || nNumValue<0)
				{
					wsprintf(szSsmErrMsg,"The server address of \"Domain[%d]\" is wrong in configure file!\n", i);
					return FALSE;
				}
				token=strtok_r(NULL,seps,&pSafe);
			}
			 if (nNum<4)
			 {
				wsprintf(szSsmErrMsg,"The server address of \"Domain[%d]\" is wrong in configure file!\n", i);
				return FALSE;
			 }
			//+++ end +++ added by dwf for DS-5088 ,2011.11.30			
			
			sprintf(szMultiTemp,"RegPassword[%d]",i);
			GetPrivateProfileString(lpSec, szMultiTemp, "", Cfg.SipCfg.MultiChReg[i].szRegPasswd, 256, lpFile);
			sprintf(szMultiTemp,"RegRealm[%d]",i);
			GetPrivateProfileString(lpSec, szMultiTemp, "", Cfg.SipCfg.MultiChReg[i].szRegReal, 256, lpFile);
			sprintf(szMultiTemp,"RegExpires[%d]",i);
			Cfg.SipCfg.MultiChReg[i].nRegExpires = GetPrivateProfileInt(lpSec, szMultiTemp, 3600, lpFile);
			/* +++ start +++ add by jince problem:OS-2218 修改原因：要求每30秒或者60秒刷新一次注册*/	
			if(Cfg.SipCfg.MultiChReg[i].nRegExpires < 10)
			{
				wsprintf(szSsmErrMsg,"SIP RegExpires config error : should not < 10\n");
				return FALSE;
			}
			/* +++ end +++ 2012.11.19 */
			sprintf(szMultiTemp,"RegStartCh[%d]",i);
			Cfg.SipCfg.MultiChReg[i].nStartCh = GetPrivateProfileInt(lpSec, szMultiTemp,i,lpFile);	//added by dwf for DS-5088 ,2011.11.29
		//	Cfg.SipCfg.MultiChReg[i].nStartCh = GetPrivateProfileInt(lpSec, szMultiTemp,0,lpFile);//
			sprintf(szMultiTemp,"RegEndCh[%d]",i);
			Cfg.SipCfg.MultiChReg[i].nEndCh = GetPrivateProfileInt(lpSec, szMultiTemp,i,lpFile);//added by dwf for DS-5088 ,2011.11.29
		//	Cfg.SipCfg.MultiChReg[i].nEndCh = GetPrivateProfileInt(lpSec, szMultiTemp,0,lpFile);		
		}
	}
	//+++ end +++ added by netwolf for SC-5158,2010.08.12
	
	
	Cfg.SipCfg.nSendOptionsOutCallInterval = GetPrivateProfileInt(lpSec, "SendOptionsOutCallInterval",0,lpFile);
	GetPrivateProfileString(lpSec, "SendOptionsOutCallIP", "0.0.0.0", Cfg.SipCfg.szOutCallOptionsIP, MAX_SIPIP_ADDR_LENGTH, lpFile);
	Cfg.SipCfg.dwSentOutCallOptionsTime = 0;
	Cfg.SipCfg.nSendOptionsBID = -1;
	if(Cfg.SipCfg.nSendOptionsOutCallInterval <= 0 && 1 == Cfg.SipCfg.nEnableSIPStun)	//如果开启stun,需要向公网地址发送option消息以保持连接
	{
		Cfg.SipCfg.nSendOptionsOutCallInterval = 5;	//默认发送间隔为5s
		memset(Cfg.SipCfg.szOutCallOptionsIP,0,sizeof(Cfg.SipCfg.szOutCallOptionsIP));
		sprintf(Cfg.SipCfg.szOutCallOptionsIP,"%s:%d",Cfg.SipCfg.szSipStunPublicIP,Cfg.SipCfg.nSipStunPublicPort);
	}
	//sip分组
	Cfg.SipCfg.nUseGroupByIp = GetPrivateProfileInt(lpSec, "UseGroupByIp", 0, lpFile);
	/********************************** SIP Configuration IP Card ******************************************/
	for(i=0; i<Cfg.nTotalBoards; i++)
	{
		if ((Board[i].nType != SSM_SHN_2ND_GENERATION ) && (Board[i].nType != SSM_SHN_1ST_GENERATION ))
			continue;
		Cfg.SipCfg.nSendOptionsBID = i;
		nCount = 0;
		pSperToken = NULL;
		nAudioLstCount = 0;
		memset(szSipDisplayname,0,sizeof(szSipDisplayname));	
		eCardType = SIPGetBoardType(i);
		
		Cfg.SipCfg.IpCfg[i].eCardType = eCardType;
		Cfg.SipCfg.IpCfg[i].eProtoType = IPPROTO_UDP;	/* 目前SIP只支持UDP */
		Cfg.SipCfg.IpCfg[i].nRTPNatType = 0;//nat类型0表示未知
		
		//BoardID一节
		wsprintf(BoardId_x,"BoardId=%d",i);
		lpSec = BoardId_x;
		if('\0' == Cfg.SipCfg.IpCfg[i].szRegServerAddress[0])
		{
			sprintf(Cfg.SipCfg.IpCfg[i].szRegServerAddress, "localhost");
		}
		Cfg.SipCfg.IpCfg[i].nProtocolType = GetPrivateProfileInt(lpSec, "ProtocolType", 1, lpFile);
		if(2 == Cfg.SipCfg.IpCfg[i].nProtocolType)
		{
			Cfg.SipCfg.nProtocolType = 2;
		}
		//displayname
		//+++start+++ masked for sc-5608
		GetPrivateProfileString(lpSec, "Displayname", "unknown", szSipDisplayname, 56, lpFile);

		//+++ end +++ masked for sc-5608
		strcpy(Cfg.SipCfg.IpCfg[i].szRegDisplayName,szSipDisplayname);

		//认证用户名
		GetPrivateProfileString(lpSec, "RegAuthUserName", "unknown", Cfg.SipCfg.IpCfg[i].szRegAuthUserName, MAX_SIPIP_ADDR_LENGTH, lpFile);
		//外邦地址
		GetPrivateProfileString(lpSec, "RegOutBoundProxyAddr", "127.0.0.1", Cfg.SipCfg.IpCfg[i].szRegOutBoundProxyAddr, MAX_SIPIP_ADDR_LENGTH, lpFile);

		//reg failed infomation
		memset(Cfg.SipCfg.IpCfg[i].szRegFailedInfo,0,MAX_SIPIP_ADDR_LENGTH);

		//username			
		GetPrivateProfileString(lpSec, "Username", "unknown", Cfg.SipCfg.IpCfg[i].szRegUserName, 56, lpFile);
		if('\0' == Cfg.SipCfg.IpCfg[i].szRegUserName[0])
		{
			sprintf(Cfg.SipCfg.IpCfg[i].szRegUserName, "unknown");	
		}
		
		//Register
		Cfg.SipCfg.IpCfg[i].bRegister = (BOOL)GetPrivateProfileInt(lpSec, "Register", 0, lpFile);	
		Cfg.SipCfg.IpCfg[i].nRetryRegCount = 0;
		//如果配置成注册
		if(TRUE == Cfg.SipCfg.IpCfg[i].bRegister)
		{
			GetPrivateProfileString(lpSec, "Domain", "localhost", Cfg.SipCfg.IpCfg[i].szRegServerAddress, 56, lpFile);
			GetPrivateProfileString(lpSec, "RegPassword", "", Cfg.SipCfg.IpCfg[i].szRegPasswd, 256, lpFile);
			GetPrivateProfileString(lpSec, "RegRealm", "", Cfg.SipCfg.IpCfg[i].szRegReal, 256, lpFile);
			Cfg.SipCfg.IpCfg[i].nRegExpires = GetPrivateProfileInt(lpSec, "RegExpires", 3600, lpFile);
			Cfg.SipCfg.IpCfg[i].bUnRegistering = FALSE;
			/* +++ start +++ add by jince problem:OS-2218 修改原因：要求每30秒或者60秒刷新一次注册*/
			if(Cfg.SipCfg.IpCfg[i].nRegExpires < 10)
			{
				wsprintf(szSsmErrMsg,"SIP RegExpires config error : should not < 10\n");
				return FALSE;
			}
			/* +++ end +++ 2012.11.19 */
			if('\0' != szSipDisplayname[0])
			{
				sprintf(Cfg.SipCfg.IpCfg[i].szLocalIdentity, "\"%s\"<sip:%s@%s>",	\
					szSipDisplayname, Cfg.SipCfg.IpCfg[i].szRegUserName, Cfg.SipCfg.IpCfg[i].szRegServerAddress);
			}
			else
			{
				sprintf(Cfg.SipCfg.IpCfg[i].szLocalIdentity, "sip:%s@%s", Cfg.SipCfg.IpCfg[i].szRegUserName, Cfg.SipCfg.IpCfg[i].szRegServerAddress);
			}
		} 
		else 
		{
			if('\0' != szSipDisplayname[0])
			{
				sprintf(Cfg.SipCfg.IpCfg[i].szLocalIdentity, "\"%s\"<sip:%s@%s>",	\
					szSipDisplayname, Cfg.SipCfg.IpCfg[i].szRegUserName, Cfg.SipCfg.szSipIP);
			}
			else
			{
				//+++start+++ masked for sc-5608
				sprintf(Cfg.SipCfg.IpCfg[i].szLocalIdentity, "sip:%s@%s", Cfg.SipCfg.IpCfg[i].szRegUserName, Cfg.SipCfg.szSipIP);
				//+++ end +++ masked for sc-5608
			}
			
		}
		
		//检查SIP URL的有效性
		if(Cfg.SipCfg.IpCfg[i].szLocalIdentity[0] != '\0')
		{
			char pstrFrom[MAX_SIPIP_ADDR_LENGTH] = {'\0'};
			if (CbSynSipCommonUpdateUriScheme(Cfg.SipCfg.IpCfg[i].szLocalIdentity, pstrFrom) < 0 )
			{	
				wsprintf(szSsmErrMsg,"SIP LocalIdentity Error)!!\n");
				return FALSE;
			}
			if (CbSynSipCommonCheckUrl(pstrFrom) != 0)
			{	
				wsprintf(szSsmErrMsg,"SIP LocalIdentity Error)!!\n");
				return FALSE;
			}
		}
		
		
		//SendDtmfType
		Cfg.SipCfg.IpCfg[i].nSendDTMFType = GetPrivateProfileInt(lpSec, "SendDtmfType", 0, lpFile);
		if(0!=Cfg.SipCfg.IpCfg[i].nSendDTMFType && 1!=Cfg.SipCfg.IpCfg[i].nSendDTMFType && 2!=Cfg.SipCfg.IpCfg[i].nSendDTMFType) 
		{
			Cfg.SipCfg.IpCfg[i].nSendDTMFType = 0;
		}
		//SendDtmfBySipinfo
		Cfg.SipCfg.IpCfg[i].nSendDTMFBySipinfo = GetPrivateProfileInt(lpSec, "SendDtmfBySipinfo", 0, lpFile);
		
		Cfg.SipCfg.IpCfg[i].nAutoDetectNat = GetPrivateProfileInt(lpSec, "AutoDetectNat", 0, lpFile);
		
		//读取RTP编解码格式的大小
		Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nG711_a = GetPrivateProfileInt(lpSec, "SizeG711A", 20, lpFile);
		Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nG711_u = GetPrivateProfileInt(lpSec, "SizeG711U", 20, lpFile);
		Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nG729_a = GetPrivateProfileInt(lpSec, "SizeG729", 20, lpFile);
		Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nGSM = 20;//预留GSM配置接口
		Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nG723 = GetPrivateProfileInt(lpSec, "SizeG723", 30, lpFile);
		Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nIlbc = GetPrivateProfileInt(lpSec, "SizeIlbc", 20, lpFile);
		Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nG722 = GetPrivateProfileInt(lpSec, "SizeG722", 20, lpFile);
		Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nAMR = GetPrivateProfileInt(lpSec, "SizeAMR", 20, lpFile);
		Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nSilk = GetPrivateProfileInt(lpSec, "SizeSilk", 20, lpFile);
		Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nOpus = GetPrivateProfileInt(lpSec, "SizeOpus", 20, lpFile);
		Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nSilk_8K = GetPrivateProfileInt(lpSec, "SizeSilk_8K", 20, lpFile);
		Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nOpus_8K = GetPrivateProfileInt(lpSec, "SizeOpus_8K", 20, lpFile);

		//RTP NAT穿透
		//是否启用RTP里stun穿透
		Cfg.SipCfg.IpCfg[i].nEnableRTPStun = GetPrivateProfileInt(lpSec, "EnableRTPStun", 0, lpFile);
		memset(Cfg.SipCfg.IpCfg[i].szRTPStunPublicIP,0,MAX_SIPIP_ADDR_LENGTH);
		memset(Cfg.SipCfg.IpCfg[i].szStunServerIP,0,MAX_SIPIP_ADDR_LENGTH);
		GetPrivateProfileString(lpSec, "StunServerIP", "", Cfg.SipCfg.IpCfg[i].szStunServerIP, MAX_SIPIP_ADDR_LENGTH, lpFile);
	
		if(SHN_32A_SIP == eCardType)
		{

			Cfg.SipCfg.IpCfg[i].nSendSipMsg = 0;//A型卡暂时不提供支持
			//AudioCodeList
			Cfg.SipCfg.IpCfg[i].dwCodecCount = 0;
			for(nCount=0; nCount<MAX_AUDIO_CODEC_COUNT; nCount++) 
			{
				dwDataAppend[nCount] = -1;
				Cfg.SipCfg.IpCfg[i].pCodecLst[nCount] = -1;
				Cfg.SipCfg.IpCfg[i].pCodecTime[nCount] = -1;
			}
			GetPrivateProfileString(lpSec, "AudioCodecList", "6,7,131", strRead, 50, lpFile);
			
			nCount = 0;
			char* pSafe=NULL;
			pSperToken = strtok_r(strRead, ",", &pSafe);
			while(NULL!=pSperToken && nCount<MAX_AUDIO_CODEC_COUNT)
			{
				dwDataAppend[nCount++] = atoi(pSperToken);
				if( 6 == dwDataAppend[nCount-1] || 7 == dwDataAppend[nCount-1] || 131 == dwDataAppend[nCount-1])
				{
					Cfg.SipCfg.IpCfg[i].pCodecLst[nAudioLstCount++] = dwDataAppend[nCount-1];
				}
				pSperToken = strtok_r(NULL, ",", &pSafe);
			}
			if(0 == nAudioLstCount) 
			{
				wsprintf(szSsmErrMsg,"SIP_32A AudioCodecList config error\n");
				return FALSE;
			}
			Cfg.SipCfg.IpCfg[i].dwCodecCount = nAudioLstCount;
			
			for(int nAudioListNum=0; nAudioListNum<Cfg.SipCfg.IpCfg[i].dwCodecCount; nAudioListNum++) 
			{
				if(6 == Cfg.SipCfg.IpCfg[i].pCodecLst[nAudioListNum])
				{
					Cfg.SipCfg.IpCfg[i].pCodecLst[nAudioListNum] = 8;
					Cfg.SipCfg.IpCfg[i].pCodecTime[nAudioListNum] = Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nG711_a;
				}
				else if(7 == Cfg.SipCfg.IpCfg[i].pCodecLst[nAudioListNum])
				{
					Cfg.SipCfg.IpCfg[i].pCodecLst[nAudioListNum] = 0;
					Cfg.SipCfg.IpCfg[i].pCodecTime[nAudioListNum] = Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nG711_u;
				}
				else if(131 == Cfg.SipCfg.IpCfg[i].pCodecLst[nAudioListNum])
				{
					Cfg.SipCfg.IpCfg[i].pCodecLst[nAudioListNum] = 18;
					Cfg.SipCfg.IpCfg[i].pCodecTime[nAudioListNum] = Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nG729_a;
				}
			}
		}	
		
			
		if(SHN_240B_SIP == eCardType)
		{
			
			GetPrivateProfileString(lpSec, "MapIP", "", Cfg.SipCfg.IpCfg[i].szMapIP, 256, lpFile);	//added by xudong for DS-9241,2012.08.20
			GetPrivateProfileString(lpSec, "BoardIP", "0.0.0.0", Cfg.SipCfg.IpCfg[i].szBoardIP, 256, lpFile);
			//+++start+++ added by netwolf for sc-4454
			if(strcmp(Cfg.SipCfg.IpCfg[i].szBoardIP,"0.0.0.0") == 0)
				GetPrivateProfileString(lpSec, "LocalIP", "0.0.0.0", Cfg.SipCfg.IpCfg[i].szBoardIP, 256, lpFile);
			//+++ end +++ added by netwolf for sc-4454

			if(!TransportISIpV4(Cfg.SipCfg.IpCfg[i].szBoardIP) || strcmp(Cfg.SipCfg.IpCfg[i].szBoardIP,"0.0.0.0") == 0 ) 
			{
				wsprintf(szSsmErrMsg,"Board[%d] BoardIP config error!!\n",i);
				return FALSE;
			}
			
			ip_pair = ip_map.insert(pair<string,int>(Cfg.SipCfg.IpCfg[i].szBoardIP,Cfg.SipCfg.IpCfg[i].nSipPort));
			if(TRUE != ip_pair.second)
			{
				wsprintf(szSsmErrMsg,"IP of Board[%d]  conflicts with others !\n",i);
				return FALSE;			
			}
			
			GetPrivateProfileString(lpSec, "Submask", "255.255.255.0", Cfg.SipCfg.IpCfg[i].szSubmask, 256, lpFile);
			if(!TransportISIpV4(Cfg.SipCfg.IpCfg[i].szSubmask)) 
			{
				wsprintf(szSsmErrMsg,"Board[%d] Submask config error!!\n",i);
				return FALSE;
			}
			
			GetPrivateProfileString(lpSec, "Gateway", "192.168.0.1", Cfg.SipCfg.IpCfg[i].szGateway, 256, lpFile);
			if(!TransportISIpV4(Cfg.SipCfg.IpCfg[i].szGateway)) 
			{
				wsprintf(szSsmErrMsg,"Board[%d] Gateway config error!!\n",i);
				return FALSE;
			}
			
			GetPrivateProfileString(lpSec, "DNS", "192.168.0.1", Cfg.SipCfg.IpCfg[i].szDNS, 256, lpFile);
			if(!TransportISIpV4(Cfg.SipCfg.IpCfg[i].szDNS)) 
			{
				wsprintf(szSsmErrMsg,"Board[%d] DNS config error!!\n",i);
				return FALSE;
			}
			
			
			GetPrivateProfileString(lpSec, "RTPRange", "6000,10000", strRead, 50, lpFile);
			sscanf(strRead, "%d,%d", &nMinPort, &nMaxPort);
			if(nMinPort<1024 || nMaxPort>65535) {
				nMinPort = 6000;
				nMaxPort = 10000;
			}
			Cfg.SipCfg.IpCfg[i].nMinRtpPort = nMinPort;
			Cfg.SipCfg.IpCfg[i].nMaxRtpPort = nMaxPort;
			
			
			Cfg.SipCfg.IpCfg[i].dwCodecCount = 0;
			for(nCount=0; nCount<MAX_AUDIO_CODEC_COUNT; nCount++) 
			{
				dwDataAppend[nCount] = -1;
				Cfg.SipCfg.IpCfg[i].pCodecLst[nCount] = -1;
				Cfg.SipCfg.IpCfg[i].pCodecTime[nCount] = -1;
			}

			Cfg.SipCfg.IpCfg[i].nSendSipMsg = GetPrivateProfileInt(lpSec, "SendSipMsg", 0, lpFile);
			if(Cfg.SipCfg.IpCfg[i].nSendSipMsg != 183) 
			{
				Cfg.SipCfg.IpCfg[i].nSendSipMsg = 0;	
			}

			Cfg.SipCfg.IpCfg[i].nSend100rel = GetPrivateProfileInt(lpSec, "Send100rel", 0, lpFile);
			Cfg.SipCfg.IpCfg[i].nPrackSendMode = GetPrivateProfileInt(lpSec, "PrackSendMode", 2, lpFile);
			GetPrivateProfileString(lpSec, "AudioCodecList", "6,7,131,49", strRead, 50, lpFile);
			
			nCount = 0;
			char* pSafe=NULL;
			pSperToken = strtok_r(strRead, ",", &pSafe);
			while(NULL!=pSperToken && nCount<MAX_AUDIO_CODEC_COUNT)
			{
				dwDataAppend[nCount++] = atoi(pSperToken);
				if( 6 == dwDataAppend[nCount-1] || 7 == dwDataAppend[nCount-1] 
					||131 == dwDataAppend[nCount-1] || 49 == dwDataAppend[nCount-1]
					|| 4 == dwDataAppend[nCount-1]|| 9 == dwDataAppend[nCount-1]
					|| 96 == dwDataAppend[nCount-1]|| 98 == dwDataAppend[nCount-1]
					|| 100 == dwDataAppend[nCount - 1] || 102 == dwDataAppend[nCount - 1]
					|| 103 == dwDataAppend[nCount - 1] || 104 == dwDataAppend[nCount - 1])

				{
					Cfg.SipCfg.IpCfg[i].pCodecLst[nAudioLstCount++] = dwDataAppend[nCount-1];
				}
				pSperToken = strtok_r(NULL, ",", &pSafe);
			}
			if(0 == nAudioLstCount) 
			{
				wsprintf(szSsmErrMsg,"Board[%d] AudioCodecList config error\n",i);
				return FALSE;
			}
			Cfg.SipCfg.IpCfg[i].dwCodecCount = nAudioLstCount;
			
			for(nAudioListNum=0; nAudioListNum<Cfg.SipCfg.IpCfg[i].dwCodecCount; nAudioListNum++) 
			{
				if(6 == Cfg.SipCfg.IpCfg[i].pCodecLst[nAudioListNum])
				{
					Cfg.SipCfg.IpCfg[i].pCodecLst[nAudioListNum] = 8;
					Cfg.SipCfg.IpCfg[i].pCodecTime[nAudioListNum] = Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nG711_a;
				}
				else if(7 == Cfg.SipCfg.IpCfg[i].pCodecLst[nAudioListNum])
				{
					Cfg.SipCfg.IpCfg[i].pCodecLst[nAudioListNum] = 0;
					Cfg.SipCfg.IpCfg[i].pCodecTime[nAudioListNum] = Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nG711_u;
				}
				else if(131 == Cfg.SipCfg.IpCfg[i].pCodecLst[nAudioListNum])
				{
					Cfg.SipCfg.IpCfg[i].pCodecLst[nAudioListNum] = 18;
					Cfg.SipCfg.IpCfg[i].pCodecTime[nAudioListNum] = Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nG729_a;
				}
				else if(49 == Cfg.SipCfg.IpCfg[i].pCodecLst[nAudioListNum])
				{
					Cfg.SipCfg.IpCfg[i].pCodecLst[nAudioListNum] = 3;
				}
				else if(9 == Cfg.SipCfg.IpCfg[i].pCodecLst[nAudioListNum])
				{
					Cfg.SipCfg.IpCfg[i].pCodecTime[nAudioListNum] = Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nG722;
				}
				else if(4 == Cfg.SipCfg.IpCfg[i].pCodecLst[nAudioListNum])
				{
					Cfg.SipCfg.IpCfg[i].pCodecTime[nAudioListNum] = Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nG723;
				}
				else if(98 == Cfg.SipCfg.IpCfg[i].pCodecLst[nAudioListNum])
				{
					Cfg.SipCfg.IpCfg[i].pCodecTime[nAudioListNum] = Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nIlbc;
				}
				else if(96 == Cfg.SipCfg.IpCfg[i].pCodecLst[nAudioListNum])
				{
					Cfg.SipCfg.IpCfg[i].pCodecTime[nAudioListNum] = Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nAMR;
				}
				else if(100 == Cfg.SipCfg.IpCfg[i].pCodecLst[nAudioListNum])
				{
					Cfg.SipCfg.IpCfg[i].pCodecTime[nAudioListNum] = Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nSilk;
				}
				else if(102 == Cfg.SipCfg.IpCfg[i].pCodecLst[nAudioListNum])
				{
					Cfg.SipCfg.IpCfg[i].pCodecTime[nAudioListNum] = Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nOpus;
				}
				else if(103 == Cfg.SipCfg.IpCfg[i].pCodecLst[nAudioListNum])
				{
					Cfg.SipCfg.IpCfg[i].pCodecTime[nAudioListNum] = Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nSilk_8K;
				}
				else if(104 == Cfg.SipCfg.IpCfg[i].pCodecLst[nAudioListNum])
				{
					Cfg.SipCfg.IpCfg[i].pCodecTime[nAudioListNum] = Cfg.SipCfg.IpCfg[i].sRTPCodeSize.nOpus_8K;
				}
			}
			
			//+++start+++ added by netwolf for sc-5137,2010.09.20
			Cfg.SipCfg.IpCfg[i].nSupportG729B = GetPrivateProfileInt(lpSec, "SupportG729B", 1, lpFile);
			//+++ end +++ added by netwolf for sc-5137,2010.09.20
		}
	}
	char szSection[20] = "BoardId=0";
	Cfg.SipCfg.nRtp2833Payload = GetPrivateProfileInt(szSection,"TelephoneEventsPt",101,lpFile);
	Cfg.SipCfg.nEnableCoderNameorderFlag = GetPrivateProfileInt(szSection, "EnableCoderNameorderFlag", 0, lpFile);

	LPCTSTR                         lpT38Sec = "Fax";
	GetPrivateProfileString(lpT38Sec, "T38FaxVersion", "0", Cfg.SipCfg.szT38FaxVersion, 256, lpFile);
	GetPrivateProfileString(lpT38Sec, "T38MaxBitRate", "14400", Cfg.SipCfg.szT38MaxBitRate, 256, lpFile); //先与普通的传真设置
	GetPrivateProfileString(lpT38Sec, "T38FaxRateManagement", "transferredTCF", Cfg.SipCfg.szT38FaxRateManagement, 256, lpFile);
	GetPrivateProfileString(lpT38Sec, "T38FaxUdpEC", "T38UDPRedundancy", Cfg.SipCfg.szT38FaxUdpEC, 256, lpFile);
	nFaxMode = GetPrivateProfileInt(lpT38Sec, "FaxMode", 0, lpFile);
	if(nFaxMode == 0)
		Cfg.SipCfg.nFaxSignalling = 0;
	else if(nFaxMode == 1)
		Cfg.SipCfg.nFaxSignalling = GetPrivateProfileInt(lpT38Sec, "FaxSignalling", 0, lpFile);
	//是否加密
	Cfg.SipCfg.nSipEnableEncrypt = GetPrivateProfileInt("SystemConfig","SipEnableEncrypt",0,lpFile);
	Cfg.SipCfg.nEncryptCriterion = GetPrivateProfileInt("SystemConfig","EncryptCriterion",0,lpFile);
	GetPrivateProfileString("SystemConfig","EncryptKey","1234",(char *)Cfg.SipCfg.ucEncryptKey,256,lpFile);
	Cfg.SipCfg.nRtpEnableEncrypt = GetPrivateProfileInt("SystemConfig","RtpEnableEncrypt",0,lpFile);
	//作为SIP服务器时最小注册间隔
	Cfg.SipCfg.nRegisterMinInterval = GetPrivateProfileInt("SIP","RegisterMinInterval",60,lpFile);
	Cfg.SipCfg.nRecvReferSetRelPara = GetPrivateProfileInt("SIP","RecvReferSetRelPara",0,lpFile);
	//GetPrivateProfileString(lpT38Sec, "T38FaxFillBitRemoval", "0", Cfg.SipCfg.szT38FaxFillBitRemoval, 256, lpFile);
	//GetPrivateProfileString(lpT38Sec, "T38FaxTranscodingMMR", "0", Cfg.SipCfg.szT38FaxTranscodingMMR, 256, lpFile);
	//GetPrivateProfileString(lpT38Sec, "T38FaxTranscodingJBIG", "0", Cfg.SipCfg.szT38FaxTranscodingJBIG, 256, lpFile);
	//GetPrivateProfileString(lpT38Sec, "T38FaxMaxBuffer", "200", Cfg.SipCfg.szT38FaxMaxBuffer, 256, lpFile);
	//GetPrivateProfileString(lpT38Sec, "T38FaxMaxDatagram", "180", Cfg.SipCfg.szT38FaxMaxDatagram, 256, lpFile);
	//Cfg.SipCfg.nT38TimeDelay = GetPrivateProfileInt(lpT38Sec, "T38TimeDelay", 6, lpFile);
	GetPrivateProfileString("WebCtrl", "FRAddress", "0.0.0.0", Cfg.SipCfg.szFRAddress, 256, "SMGConfig.ini");
	Cfg.SipCfg.dwFRSipPort = GetPrivateProfileInt("FRSIPPORT", "FRSipPort", 5060, "webport.ini");
	
	return TRUE;
}

extern BOOL g_bSipStackStart;

/* Load SIP Stack for SIP Card */
BOOL SipInitStack()
{
	BOOL	bHas32A = FALSE;
	BOOL	bHas240B = FALSE;
	BOOL	b32AReged = FALSE;
	int		nThreadCount = 0;
	DWORD	dwSipEvtThreadId = 0;
	int		i=0;
	int		nSipRet = 0;
	g_pSipCardMgr = new SipCardManager;
	if(NULL == g_pSipCardMgr)
		return FALSE;

	InitializeCriticalSection(&csSipGlobalLock);
	memset(g_pSipCardMgr, 0, sizeof(SipCardManager));
	
	g_pSipCardMgr->pRTPPortRangeFor32A = new SipUtilsPortRange;
	if(NULL == g_pSipCardMgr->pRTPPortRangeFor32A)
	{
		delete g_pSipCardMgr; 
		g_pSipCardMgr = NULL;
		wsprintf(szSsmErrMsg,"memory allocate error for SipUtilsPortRange.\n");
		DeleteCriticalSection(&csSipGlobalLock);
		return FALSE;
	}
	g_pSipCardMgr->pRTPPortRangeFor32A->LoadConfig(Cfg.SipCfg.nSipMinRtpPort, Cfg.SipCfg.nSipMaxRtpPort);
	//+++start+++ marsked by netwolf for sc-5993
//	g_pSipCardMgr->pRTPPortRangeFor2561B = new SipUtilsPortRange;
//	if(NULL == g_pSipCardMgr->pRTPPortRangeFor2561B)
//	{
//		delete g_pSipCardMgr; 
//		g_pSipCardMgr = NULL;
//		wsprintf(szSsmErrMsg,"memory allocate error for SipUtilsPortRange.\n");
//		DeleteCriticalSection(&csSipGlobalLock);
//		return FALSE;
//	}
//	g_pSipCardMgr->pRTPPortRangeFor2561B->LoadConfig(6000, 0xFFFF);//qwg 需要将设置的ip有效
	//+++ end +++ marsked by netwolf for sc-5993
	
	g_pSipCardMgr->bPauseSipThread = FALSE;
	g_pSipCardMgr->bStopSipThread = FALSE;
	CbSynSipStackReadCfg(i,&Cfg.SipCfg);

	//传递每块卡的配置到Stack中	
	for(i=0; i<Cfg.nTotalBoards; i++)
	{
		if (SIPGetBoardType(i) == SHN_32A_SIP)
		{

			bHas32A = TRUE;
		} 		
		else if (SIPGetBoardType(i) == SHN_240B_SIP)
		{

			bHas240B = TRUE;

			//+++start+++ added by netwolf for sc-5993
			g_pSipCardMgr->pRTPPortRangeFor2561B[i] = new SipUtilsPortRange;
			g_pSipCardMgr->pRTPPortRangeFor2561B[i]->LoadConfig(Cfg.SipCfg.IpCfg[i].nMinRtpPort, Cfg.SipCfg.IpCfg[i].nMaxRtpPort);
			//+++ end +++ added by netwolf for sc-5993
 		}
		
 	}

	// Initialize SIP Stack 
	if((nSipRet = CbSynSipStackInit(&Cfg.SipCfg)) != 0)
	{
		if(NULL != g_pSipCardMgr->pRTPPortRangeFor32A)
		{
			delete  g_pSipCardMgr->pRTPPortRangeFor32A;
			g_pSipCardMgr->pRTPPortRangeFor32A = NULL;
		}
	
		//+++start+++ change by netwolf for sc-5993
//		if(NULL != g_pSipCardMgr->pRTPPortRangeFor2561B)
//		{
//			delete  g_pSipCardMgr->pRTPPortRangeFor2561B;
//			g_pSipCardMgr->pRTPPortRangeFor2561B = NULL;
//		}

		for(i=0; i<Cfg.nTotalBoards; i++)
		{
			if (SIPGetBoardType(i) == SHN_240B_SIP && NULL != g_pSipCardMgr->pRTPPortRangeFor2561B[i])
			{
				delete g_pSipCardMgr->pRTPPortRangeFor2561B[i];
				g_pSipCardMgr->pRTPPortRangeFor2561B[i] = NULL;
			}
		}
		//+++ end +++ change by netwolf for sc-5993
		
		if(nSipRet == -1)
			wsprintf(szSsmErrMsg,"IP card Init error by other unknown reason!\n");
		else if(nSipRet == -9)
			wsprintf(szSsmErrMsg,"IP card Init error for local IP or local Port is unusable!\n");
		else
		{
			int nIPBoard = (-nSipRet)/10;
		//	int nIPError = (-nSipRet)%10;	//masked by xudong for DS-4316, 2011.11.02
			int nIPError = (nSipRet)%10;	//added by xudong fro DS-4316, 2011.11.02
			if(nIPError == -3)
				wsprintf(szSsmErrMsg,"IP card Init error for Set Board %d's Network Failed(Call failed)!\n",nIPBoard);
			else if(nIPError == -4)
				wsprintf(szSsmErrMsg,"IP card Init error for Set Board %d's Network Failed(IP conflict)!\n",nIPBoard);
			else if(nIPError == -5)
				wsprintf(szSsmErrMsg,"IP card Init error for Set Board %d's Network Failed(Set IP failed)!\n",nIPBoard);
			else if(nIPError == -6)
				wsprintf(szSsmErrMsg,"IP card Init error for Set Board %d's Network Failed(Set NetMask failed)!\n",nIPBoard);
			else if(nIPError == -7)
				wsprintf(szSsmErrMsg,"IP card Init error for Set Board %d's Network Failed(Set Gateway failed)!\n",nIPBoard);
			else if(nIPError == -8)
				wsprintf(szSsmErrMsg,"IP card Init error for Set Board %d's Network Failed(Set DNS failed)!\n",nIPBoard);
			else
				wsprintf(szSsmErrMsg,"IP card Init error for Set Board %d's Network Failed(Unknown reason)!\n",nIPBoard);
		}
		DeleteCriticalSection(&csSipGlobalLock);
		return FALSE;
	}

	// Construct Call Manager Data 
	if(SipCallMgrConstruct(&(g_pSipCardMgr->hCallMgr)) != 0)
	{
		SipDestorySipStack(*&g_pSipCardMgr);
		DeleteCriticalSection(&csSipGlobalLock);
		return FALSE;
	}
	
	// Construct Channel Manager Data
	if(SipChMgrConstruct(0, &g_pSipCardMgr->hChMgr) != 0)
	{
		SipDestorySipStack(*&g_pSipCardMgr);
		DeleteCriticalSection(&csSipGlobalLock);
		return FALSE;
	}
	
	
	// Initialize Sound and RTP Stack		
	if(sipSoundInit(bHas32A, bHas240B) != 0)
	{
		SipDestorySipStack(*&g_pSipCardMgr);
		DeleteCriticalSection(&csSipGlobalLock);
		return FALSE;
	}
	
	CbSipLogEx(INFO1, "LC: initialize sip stack ok\n");
#ifdef SIP_SINGLE_THREAD
	CbSynSipRegProcessLock(ProcessSipLock);
	CbSynSipRegProcessEvent(ProcessSipEvent2);
#else	//#else for SIP_SINGLE_THREAD
	if(Cfg.SipCfg.nSipEvtThreadPool > 0)
	{
		for(nThreadCount=0; nThreadCount<Cfg.SipCfg.nSipEvtThreadPool; nThreadCount++)
		{
#ifdef OS_MSWIN
			hSipEvtThread[nThreadCount] = CreateThread(NULL,0,SipEventHandleThread,NULL,0,&dwSipEvtThreadId);
#else
			hSipEvtThread[nThreadCount] = CreateThread(NULL,0,(void* (*)(void*))SipEventHandleThread,NULL,0,&dwSipEvtThreadId);
#endif
			if(NULL == hSipEvtThread[nThreadCount])
			{
				SipDestorySipStack(g_pSipCardMgr);
				DeleteCriticalSection(&csSipGlobalLock);
				return FALSE;
			}
		}
	}
#endif	//endif for SIP_SINGLE_THREAD


#if defined(SMG3064_FR)|| defined(SBO2000_FR) || defined(SBC200) ||defined(SBC60)

	if (Cfg.SipCfg.nSipWorkMode == 1) //代理模式需要启动代理线程，否则关闭！
	{
#ifdef OS_MSWIN
		hSipEvtThreadFR = CreateThread(NULL, 0, SipEventHandleThreadFR, NULL, 0, &dwSipEvtThreadId);
#else
		hSipEvtThreadFR = CreateThread(NULL, 0, (void* (*)(void*))SipEventHandleThreadFR, NULL, 0, &dwSipEvtThreadId);
#endif
		if (NULL == hSipEvtThreadFR)
		{
			SipDestorySipStack(g_pSipCardMgr);
			DeleteCriticalSection(&csSipGlobalLock);
			return FALSE;
		}
	}
#endif
	//+++start+++ masked by xudong for Board Register
//	//向Server注册
// 	for(i=0; i<Cfg.nTotalBoards; i++)
// 	{
// 		if(SIPGetBoardType(i) == UNKNOWN_CARD_TYPE)
// 		{
// 			continue;
// 		}
// 
// 		if(Cfg.SipCfg.IpCfg[i].bRegister)
// 		{
// 			Cfg.SipCfg.IpCfg[i].isUpdateRegister = FALSE;
// 			CbSipLogEx(ERR,"1.first come in here?\n");
// 			if(CbSynSipStackRegisterMake(i, Cfg.SipCfg.IpCfg[i].szRegUserName, Cfg.SipCfg.IpCfg[i].szRegPasswd, 
// 				Cfg.SipCfg.IpCfg[i].szRegReal,Cfg.SipCfg.IpCfg[i].szLocalIdentity,Cfg.SipCfg.IpCfg[i].szRegServerAddress, 
// 				NULL, NULL, Cfg.SipCfg.IpCfg[i].nRegExpires,&Cfg.SipCfg.IpCfg[i].nRegId) !=0)
// 			{
// 				CbSipLogEx(ERR, "LC: sip Register ERROR(BID=%d)\n",i);
// 				SipDestorySipStack(*&g_pSipCardMgr);
// 				DeleteCriticalSection(&csSipGlobalLock);
// 				return FALSE;
// 			}
// 		} 		
// 
// 		
// 	}
	//+++ end +++ masked by xudong for Board Register
	//add for IP资源卡 qwg
	if(2 == Cfg.SipCfg.nProtocolType)
	{
		
		regTxIPDataTxToRtp(FALSE, (LPVOID)sipSoundStartSendCBA); 
		regRxIPDataRxFromRtp(FALSE, (LPVOID)sipSoundStartRecvCBA);
	}
	g_bSipStackStart = TRUE;
	return TRUE;
}

//初始化板卡时进行注册
BOOL SipInitRegister()
{
	int i;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	//向Server注册
	for(i=0; i<Cfg.nTotalBoards; i++)
	{
		if(SIPGetBoardType(i) == UNKNOWN_CARD_TYPE)
		{
			continue;
		}
		
		if(Cfg.SipCfg.IpCfg[i].bRegister)
		{
			Cfg.SipCfg.IpCfg[i].isUpdateRegister = FALSE;
			int nRegAuthUserNameLen = strlen(Cfg.SipCfg.IpCfg[i].szRegAuthUserName);
			int nRegOutBoundProxyAddr = strlen(Cfg.SipCfg.IpCfg[i].szRegOutBoundProxyAddr);
			if(CbSynSipStackRegisterMake(i, Cfg.SipCfg.IpCfg[i].szRegUserName,
				(nRegAuthUserNameLen > 0) ? Cfg.SipCfg.IpCfg[i].szRegAuthUserName : NULL,
				Cfg.SipCfg.IpCfg[i].szRegPasswd, Cfg.SipCfg.IpCfg[i].szRegReal,
				Cfg.SipCfg.IpCfg[i].szLocalIdentity, Cfg.SipCfg.IpCfg[i].szRegServerAddress, NULL,
				(nRegOutBoundProxyAddr > 0) ? Cfg.SipCfg.IpCfg[i].szRegOutBoundProxyAddr : NULL,
				Cfg.SipCfg.IpCfg[i].nRegExpires,Cfg.SipCfg.nRegExpiresoffset,&Cfg.SipCfg.IpCfg[i].nRegId,0,
				Cfg.SipCfg.szSipIP, Cfg.SipCfg.dwSipPortArray[0]) !=0)
			{
				CbSipLogEx(ERR, "LC: sip Register ERROR(BID=%d)\n",i);
				SipDestorySipStack(*&g_pSipCardMgr);
				DeleteCriticalSection(&csSipGlobalLock);
				return FALSE;
			}
		} 		
	}
	return TRUE;
}
/* +++ start +++ modify by jince problem:Q5321-12 */
BOOL SipInitUnRegister()
{
	int i;
	int nRegExpires = 0;  
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	//向Server取消注册
	for(i=0; i<Cfg.nTotalBoards; i++)
	{
		if(SIPGetBoardType(i) == UNKNOWN_CARD_TYPE)
		{
			continue;
		}
		
		if(Cfg.SipCfg.IpCfg[i].bRegister)
		{
			if (Cfg.SipCfg.IpCfg[i].nRegId != -1)
			{
				nRegExpires = Cfg.SipCfg.IpCfg[i].nRegExpires;
	            Cfg.SipCfg.IpCfg[i].nRegExpires = 0;
				Cfg.SipCfg.IpCfg[i].isUpdateRegister = FALSE;
				int nRegAuthUserNameLen = strlen(Cfg.SipCfg.IpCfg[i].szRegAuthUserName);
				int nRegOutBoundProxyAddr = strlen(Cfg.SipCfg.IpCfg[i].szRegOutBoundProxyAddr);
				CbSynSipStackRegisterMake(i,Cfg.SipCfg.IpCfg[i].szRegUserName,
					(nRegAuthUserNameLen > 0) ? Cfg.SipCfg.IpCfg[i].szRegAuthUserName : NULL,
					Cfg.SipCfg.IpCfg[i].szRegPasswd, Cfg.SipCfg.IpCfg[i].szRegReal,
					Cfg.SipCfg.IpCfg[i].szLocalIdentity,Cfg.SipCfg.IpCfg[i].szRegServerAddress,NULL,
					(nRegOutBoundProxyAddr > 0) ? Cfg.SipCfg.IpCfg[i].szRegOutBoundProxyAddr: NULL,
					0, 0, &Cfg.SipCfg.IpCfg[i].nRegId,0,Cfg.SipCfg.szSipIP, Cfg.SipCfg.dwSipPortArray[0]);
				Sleep(1000);//等待注册取消
                Cfg.SipCfg.IpCfg[i].nRegExpires = nRegExpires;
			}
		} 		
	}
	return TRUE;
}
/* +++ end +++ 2012.12.10 */
// Loop Capture SIP Stack Event
DWORD WINAPI SipEventHandleThread(LPVOID lpParam)
{	
	printf("thread=%d function=%s\n", (int)gettid(), __FUNCTION__);
	for(;;)
	{
		if(g_bExitSipEventThread)
		{
			break;
		}
		if (g_pSipCardMgr->bPauseSipThread)
		{
			Sleep(1);
			continue;
		}
		
		if (g_pSipCardMgr->bStopSipThread)
			break;
		
		ProcessSipEvent();		//处理非invite类消息
	}
	
	return 1;
}


#if defined(SMG3064_FR)|| defined(SBO2000_FR) || defined(SBC200) ||defined(SBC60)  //3064前置路由模块，需要处理invite类消息！

DWORD WINAPI SipEventHandleThreadFR(LPVOID lpParam)
{
	//set cpu 
	cpu_set_t mask; 
	cpu_set_t get; 
	int k,j,g_maxCPU=4; 

	k = 0; //cpu0    
	//k = (*((int*)arg))%g_maxCPU; 
	CPU_ZERO(&mask); 
	CPU_SET(k, &mask); 
	if (pthread_setaffinity_np(pthread_self(), sizeof(mask), &mask) < 0) { 
	   printf("set thread affinity failed at line %d\n",__LINE__); 
	} 
	CPU_ZERO(&get); 
	if (pthread_getaffinity_np(pthread_self(), sizeof(get), &get) < 0) { 
	   printf("get thread affinity failed at line %d\n",__LINE__); 
	} 

	for (j = 0; j < g_maxCPU; j++) { 
	   if (CPU_ISSET(j, &get)) { 
		   printf("SipEventHandleThreadFR thread %d is running in processor %d\n", (int)pthread_self(), j); 
	   } 
	}

	for (;;)
	{
		if (g_bExitSipEventThread)
		{
			break;
		}
		if (g_pSipCardMgr->bPauseSipThread)
		{
			Sleep(1);
			continue;
		}

		if (g_pSipCardMgr->bStopSipThread)
			break;

		ProcessSipEventRoute();	//处理invite类消息
	}

	return 1;
}
#endif

/* +++ start +++ add by jince problem:Q5320-62 修改原因：发送添加Notify函数 */
int SipSendMsgNotify(ULONG NotifyDlogID,char *NotifyBody)
{

	SynFormatMessage *pNotify = NULL;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	CbSynSipMsgBuildNotifyInCall(NotifyDlogID,e_SIP_CALLIN_SUBCRSTATE_ACTIVE,&pNotify);
	if(NULL != pNotify)
	{
		CbSynSipMsgSetHeader(pNotify, "Event", "refer");
		CbSynSipMsgSetContentType(pNotify, "message/sipfrag");
		CbSynSipMsgSetMsgBody(pNotify, NotifyBody, strlen(NotifyBody));
		CbSynSipMsgSendRequestInCall(NotifyDlogID, pNotify);
	}
	else
		return -1;
     return 0;
}
/* +++ end +++ Q5320-62*/
//+++start+++ added by xudong for sc-6281, 2011.08.23
BOOL SipIcPending(PCH_INFO pCh)
{
	SynSipCallHandle	hCall	= NULL;
	SipChannel*			pSipCh	= NULL;
	ESipCallState		eCallState;
	ESipCallDire		eDirect;
	SipCall*			pCall = NULL;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	//EnterCriticalSection(&csSipGlobalLock); //added by fr for DS-4312
	// 1. Locate the Channel Object
	if(SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipCh) != 0)
	{
		CbSipLogEx(ERR, "LC: not found channel(chid=%04d) in Pending\n",pCh->nAppCh);
		//LeaveCriticalSection(&csSipGlobalLock);
		return FALSE;
	}
	
	// 2. Locate the Active Call Object
	if(SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nAppCh, &hCall) != 0)
	{
		if(SipChGetCurrentState(pSipCh, FALSE) == e_SIP_CHANNEL_LOCK) //在Lock下调用Hangup对通道进行释放
		{
			SipChSetCurrentState(pSipCh, e_SIP_CHANNEL_IDLE, TRUE);
			//LeaveCriticalSection(&csSipGlobalLock);
			return TRUE;
		}		 
		CbSipLogEx(ERR, "LC: not found call in Pending(chid=%04d)\n",pCh->nAppCh);
		//LeaveCriticalSection(&csSipGlobalLock);
		return FALSE;
	}
	pCall=(SipCall*)hCall;	 
	/* +++ start +++ add by jince problem:Q5320-62 修改原因：通道超时后，发送Notify*/
	if (pCall != NULL && pCall->pAppBuf != NULL)
	{
		ULONG NotifyDlogID = *(ULONG *)pCall->pAppBuf;
		SipSendMsgNotify(NotifyDlogID,"SIP/2.0 403 Not Acceptable Here");
	}
    /* +++ end ++++ */
	// 3. Get the "State/Direction" for Active Call
	if(SipCallGetCurrState(hCall, &eCallState, FALSE) != 0)
	{
		CbSipLogEx(ERR, "LC: get call state fail in Pending(call=0x%x,chid=%04d)\n", hCall,pCh->nAppCh);
		//LeaveCriticalSection(&csSipGlobalLock);
		return FALSE;
	}
	
	if(SipCallGetDirection(hCall, &eDirect) != 0)
	{
		CbSipLogEx(ERR, "LC: get direction fail in SipHangup(call=0x%x,chid=%04d)\n", hCall,pCh->nAppCh);
		//LeaveCriticalSection(&csSipGlobalLock);
		return FALSE;
	}
	

	// 4. Process the Pending Routier
	if(e_SIP_CALL_STATE_RINGBACK == eCallState)
	{
		if(e_SIP_DIRECTION_OUTGOING == eDirect)
		{	
			pCh->pCallOp->wCallStep = S_CALL_PENDING;
			pSipCh->nSipPendingReason = IP_DIAL_TIMEOUT;
			if(SipCallSetAutoDialResultAndState(hCall,
				e_SIP_CALL_STATE_PENDING,
				e_CALL_REASON_WAITUSER_TIMEOUT,
				DIAL_NOANSWER,
				ATDL_WaitRemotePickupTimeout) == 0)
				
			{
				CbSipLogEx(INFO1, "LC: pending ok(chid=%04d)\n",pCh->nAppCh);
			}
			else
			{
				CbSipLogEx(ERR, "LC: deatch fail in pending state(call=0x%x,chid=%04d)\n",hCall,pSipCh->dwID);
				//LeaveCriticalSection(&csSipGlobalLock);//added by fr for DS-4312
				return FALSE;
			}		
		}
		else
		{
			if(SipUtilsCallDetachWithChannel(pSipCh, 
				e_SIP_CALL_STATE_IDLE, 
				e_CALL_REASON_EVENT_RELEASE,
				-1,
				-1,
				FALSE) != 0)
			{
				CbSipLogEx(ERR, "LC: deatch fail in pending state(call=0x%x,chid=%04d)\n",hCall,pSipCh->dwID);
				//LeaveCriticalSection(&csSipGlobalLock);//added by fr for DS-4312
				return FALSE;
			}
		}
		
		CbSynSipEventReportHangup((void*)hCall);
		SipCallCloseNotProcessAC(hCall);
	}

	else //other
	{
		
		if(e_SIP_DIRECTION_OUTGOING == eDirect)
		{
			if(e_SIP_CALL_STATE_CONNECTED == eCallState)
			{
				if(SipUtilsCallDetachWithChannel(pSipCh, 
				e_SIP_CALL_STATE_IDLE, 
				e_CALL_REASON_LOCAL_CLOSED,
				DIAL_STANDBY,//修改挂机以后的状态SC-1187 qwg
				ATDL_NULL,
				TRUE) != 0)
				{
					CbSipLogEx(ERR, "LC: deatch fail in pending state(call=0x%x,chid=%04d)\n",hCall,pSipCh->dwID);
					//LeaveCriticalSection(&csSipGlobalLock);//added by fr for DS-4312
					return FALSE;
				}
			}
			else
			{
				if(SipUtilsCallDetachWithChannel(pSipCh, 
				e_SIP_CALL_STATE_IDLE, 
				e_CALL_REASON_LOCAL_CLOSED,
				DIAL_STANDBY,//修改挂起以后Hangup后的状态SC-1187 qwg
				ATDL_NULL,
				TRUE) != 0)
				{
					CbSipLogEx(ERR, "LC: deatch fail in pending state(call=0x%x,chid=%04d)\n",hCall,pSipCh->dwID);
					//LeaveCriticalSection(&csSipGlobalLock);//added by fr for DS-4312
					return FALSE;
				}
			}
		}
		else
		{
			if(SipUtilsCallDetachWithChannel(pSipCh, 
			e_SIP_CALL_STATE_IDLE, 
			e_CALL_REASON_LOCAL_CLOSED,
			-1,
			-1,
			FALSE) != 0)
			{
				CbSipLogEx(ERR, "LC: deatch fail in pending state(call=0x%x,chid=%04d)\n",hCall,pSipCh->dwID);
				//LeaveCriticalSection(&csSipGlobalLock);//added by fr for DS-4312
				return FALSE;
			}
		}
		
		SipCallCloseNotProcessAC(hCall);
		SipCallSetHangupFlag(hCall);
	}
	//LeaveCriticalSection(&csSipGlobalLock);//added by fr for DS-4312
	return TRUE;
}
//+++ end +++ added by xudong for sc-6281, 2011.08.23

// Check SIP Stack Initialize OK
BOOL SipIcCheckInitOk()
{
	return (g_bSipStackStart && Cfg.SipCfg.bAlive);
}
BOOL SipIcCheckSynSipDll()
{
	return Cfg.SipCfg.bAlive;
}
// Search IDLE Channel for Call Out
int SipIcSearchIdleCalloutCh()
{
	int			 result = 0;
	int			 nChID = -1;
	PCH_INFO	 pCh = NULL; 
	SipChannel*	 pSipCh = NULL;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	if(NULL == g_pSipCardMgr)	return -1;
	result = SipChMgrSearchIdleCh(-1,g_pSipCardMgr->hChMgr, e_SIP_CHANNEL_LOCK, &pSipCh);
	if(0 != result || NULL == pSipCh)
	{
		wErrorCode = C_ERROR_IdleChNotFound;
		wsprintf(szSsmErrMsg, "Can not find Idle Ch");
		return -1;
	}
	
	nChID = pSipCh->dwID;
	pCh = &Board[pAppCh[nChID].nBId].pCh[pAppCh[nChID].nBCh];
	if(NULL == pCh || SIP_CH != pCh->nHwChType)
	{
		wErrorCode = C_ERROR_IdleChNotFound;
		wsprintf(szSsmErrMsg, "Exceptional Channel Manager");
		return -1;
	}
	pSipCh->bBindFlag = TRUE;
	return nChID;
}

/* +++ start +++ add by jince problem:OS-2163 函数说明: 寻找指定区间中可以呼出的sip通道,并锁定*/
int     SipIcSearchIdleCalloutChB(u_short usFrom,u_short usTo)
{
	int nFrom = (int)usFrom;
	int nTo   = (int)usTo;
    int nResult = 0;

	PCH_INFO pCh = NULL;
    list<SipChannel*>::iterator iter;

	if (g_pSipCardMgr == NULL)
	{
		return -1;
	}
	CbSynSipCommonMutexLock(g_pSipCardMgr->hChMgr->pChanMgrLock);
	for (iter = g_pSipCardMgr->hChMgr->lstChannel.begin();iter != g_pSipCardMgr->hChMgr->lstChannel.end();iter++)
	{
		if ((*iter)->dwID < usFrom || (*iter)->nDirection == 1)
		{
              continue;
		}


		if ((*iter)->dwID > nTo)
		{
			break;
		}

		if ((*iter)->eState ==  e_SIP_CHANNEL_IDLE && (*iter)->bBindFlag == FALSE)
		{
			pCh = &Board[pAppCh[(*iter)->dwID].nBId].pCh[pAppCh[(*iter)->dwID].nBCh];
			if (pCh != NULL && pCh->nHwChType == SIP_CH)
			{
				SipChSetCurrentState(*iter,e_SIP_CHANNEL_LOCK,TRUE);
				break;
			}
		}
	}

	if (iter == g_pSipCardMgr->hChMgr->lstChannel.end() || (*iter)->dwID > nTo)
	{
		nResult = -1;
	}
	else
	{
         nResult = (*iter)->dwID;
		 (*iter)->bBindFlag = TRUE;
	} 
	CbSynSipCommonMutexUnLock(g_pSipCardMgr->hChMgr->pChanMgrLock);
	return nResult;
}

// Create Channel Object to ChannelMgr(SIP Initialize of Party)
void SipIcChCallProcInit(PCH_INFO pCh)
{
	/* Here, Some Operator is must? */
	PRINGCHK_OP		pRing = &pCh->RingChkOp;
	char			szErrMsgBuf[300] = {'\0'};
	// Enable Recv DTMF by Hardware
	EnableRxDtmf(pCh, TRUE);
	ClearRxDtmfBuf(pCh);
	
	/* Construct Channel Object */
	if(SipChMgrCreateCh(g_pSipCardMgr->hChMgr, pCh->nAppCh) != 0)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "Initialize Channel Failure(%d)", pCh->nAppCh);
	}
}

//+++start+++ added by xudong for sip truck,2013.03.18
int SipIcAutoDialByRegId(PCH_INFO pCh, LPCSTR szPhoNum, int nRegId)
{
	char 						szLocalIdentity[MAX_SIPIP_ADDR_LENGTH];
	char* 						pNatAddr = NULL;	//Net IP 可以是 NetIp(学习到的IP)  MapIp(映射IP)  本地网卡IP (优先级递减，也就是如果NetIp存在就是NetIp)
	DWORD 						dwNatPort = 0;	//Net Port 可以是 NetPort(学习到的SIP端口)  真实的本地绑定的SIP端口 (优先级递减)
	unsigned long 				ulLocalSipUsedEthPort = -1;  //本地 SIP 端口号， 用于发送消息时找 socket
	char*						pLocalSipUsedEthIp = NULL;	//本地网卡IP，用于发送消息时找 socket
	int 						nResult = 0,nIntranet = 1;
	SipChannel*		 			pChObj = NULL;
	
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	if(SipGetLocalIdentityByRegId(pCh->nAppCh, nRegId, szLocalIdentity) != 0)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg,"AutoDial Failure(ch=%d)",pCh->nAppCh);		
		return -1;
	}
	nResult = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pChObj);
	if (nResult != 0 || pChObj == NULL)
	{
		CbSipLogEx(ERR, "LC: channel(chid=%04d) is invalid at line=%d\n", pCh->nAppCh,__LINE__);
		return -1;
	}

	if (CbIsIPv6(szPhoNum))
	{
		pLocalSipUsedEthIp = pNatAddr = Cfg.SipCfg.szSipIPV6Array[pChObj->nIPId];
	}
	else
	{
		//不在同一个网络中需要映射地址
		nIntranet = JudgeStunIntranet((LPSTR)szPhoNum, Cfg.SipCfg.szSipIPArray[pChObj->nIPId], Cfg.SipCfg.szSubnetArray[pChObj->nIPId]); 

		if(1 == Cfg.SipCfg.nEnableNatArray[pChObj->nIPId] && Cfg.SipCfg.szMapIPArray[pChObj->nIPId] != '\0' && (1 == Cfg.SipCfg.nAlwaysMapAddr || 0 == nIntranet))
		{
			pNatAddr = Cfg.SipCfg.szMapIPArray[pChObj->nIPId];
		}
		else
		{
			pNatAddr = Cfg.SipCfg.szSipIPArray[pChObj->nIPId];
		}
		pLocalSipUsedEthIp = Cfg.SipCfg.szSipIPArray[pChObj->nIPId];
	}
	
	if (pChObj->nSipTransportProtocol == 2)
	{
		ulLocalSipUsedEthPort = dwNatPort = Cfg.SipCfg.dwSipTlsPort;
	}
	else
	{
		ulLocalSipUsedEthPort = dwNatPort = Cfg.SipCfg.dwSipPortArray[pChObj->nPortId];
	}
	
	/*+++start added by ym for DS-43236 2016/01/05*/
	if (Cfg.SipCfg.nIsUsedRport != 0 && CbSynSipLearnedAddrByRport(pLocalSipUsedEthIp, ulLocalSipUsedEthPort) != 0)
	{//rport 功能
		dwNatPort = CbSynSipGetLearnedPort(pLocalSipUsedEthIp, ulLocalSipUsedEthPort);
		CbSynSipGetLearnedAddr(pLocalSipUsedEthIp, ulLocalSipUsedEthPort, Cfg.SipCfg.szLearnedIp, MAX_SIPIP_ADDR_LENGTH);
		pNatAddr = Cfg.SipCfg.szLearnedIp;
	}
	/*+++end added by ym for DS-43236 2016/01/05*/

	//EnterCriticalSection(&csSipGlobalLock);
	if(SipCallLegDialOutByRegId(szLocalIdentity, szPhoNum, NULL, NULL, pNatAddr, dwNatPort, pCh->nAppCh, nRegId, FALSE) != 0)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg,"AutoDial Failure(ch=%d)",pCh->nAppCh);
		//LeaveCriticalSection(&csSipGlobalLock);
		return -1;
	}
	//LeaveCriticalSection(&csSipGlobalLock);
	return 0;
}
//+++ end +++ added by xudong for sip truck,2013.03.08

// SIP AutoDial Functions
int SipIcAutoDial(PCH_INFO pCh, LPCSTR szPhoNum)
{
	char 					szLocalIdentity[MAX_SIPIP_ADDR_LENGTH];
	char* 					pNatAddr = NULL;
	DWORD 					dwNatPort = 0;
	int 					nResult = 0,nIntranet = 1;
	SipChannel*		 		pChObj = NULL;
	char 					szPhoNumTemp[MAX_SIPIP_ADDR_LENGTH];
	unsigned long 			ulLocalSipUsedEthPort = -1;  //本地 SIP 端口号， 用于发送消息时找 socket
	char*					pLocalSipUsedEthIp = NULL;	//本地网卡IP，用于发送消息时找 socket
	
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	if(SipGetLocalIdentity(pCh->nAppCh, szLocalIdentity) != 0)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg,"AutoDial Failure(ch=%d)",pCh->nAppCh);
		CbSipLogEx(ERR,"AutoDial Failure(ch=%d)",pCh->nAppCh);
		return -1;
	}
	nResult = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pChObj);
	if (nResult != 0 || pChObj == NULL)
	{
		CbSipLogEx(ERR, "LC: channel(chid=%04d) is invalid at line=%d\n", pCh->nAppCh, __LINE__);
		return -1;
	}

	if (CbIsIPv6(szPhoNum))
	{
		pLocalSipUsedEthIp = pNatAddr = Cfg.SipCfg.szSipIPV6Array[pChObj->nIPId];
	}
	else
	{
		//不在同一个网络中需要映射地址
		nIntranet = JudgeStunIntranet((LPSTR)szPhoNum, Cfg.SipCfg.szSipIPArray[pChObj->nIPId], Cfg.SipCfg.szSubnetArray[pChObj->nIPId]); 
		if(1 == Cfg.SipCfg.nEnableNatArray[pChObj->nIPId] && Cfg.SipCfg.szMapIPArray[pChObj->nIPId] != '\0' && (1 == Cfg.SipCfg.nAlwaysMapAddr || 0 == nIntranet))
		{
			pNatAddr = Cfg.SipCfg.szMapIPArray[pChObj->nIPId];
		}
		else
		{
			pNatAddr = Cfg.SipCfg.szSipIPArray[pChObj->nIPId];
		}
		pLocalSipUsedEthIp = Cfg.SipCfg.szSipIPArray[pChObj->nIPId];
	}
	
	if (pChObj->nSipTransportProtocol == 2)
	{
		ulLocalSipUsedEthPort = dwNatPort = Cfg.SipCfg.dwSipTlsPort;
	}
	else
	{
		ulLocalSipUsedEthPort = dwNatPort = Cfg.SipCfg.dwSipPortArray[pChObj->nPortId];
	}
	
	/*+++start added by ym for DS-43236 2016/01/05*/
	if (Cfg.SipCfg.nIsUsedRport != 0 && CbSynSipLearnedAddrByRport(pLocalSipUsedEthIp, ulLocalSipUsedEthPort) != 0)
	{//rport 功能
		dwNatPort = CbSynSipGetLearnedPort(pLocalSipUsedEthIp, ulLocalSipUsedEthPort);
		CbSynSipGetLearnedAddr(pLocalSipUsedEthIp, ulLocalSipUsedEthPort, Cfg.SipCfg.szLearnedIp, MAX_SIPIP_ADDR_LENGTH);
		pNatAddr = Cfg.SipCfg.szLearnedIp;
	}
	/*+++end added by ym for DS-43236 2016/01/05*/

	//EnterCriticalSection(&csSipGlobalLock);
	// add by jince for ipv6  2015.12.9
	if (TRUE == CbIsIPv6(szPhoNum))
	{
		SipGetLocalIdentity_ipv6(pCh->nAppCh, szLocalIdentity);
	}

	if(SipCallLegDialOut(szLocalIdentity, szPhoNum, NULL, NULL, pNatAddr, dwNatPort, pCh->nAppCh, FALSE) != 0)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg,"AutoDial Failure(ch=%d)",pCh->nAppCh);
		CbSipLogEx(ERR,"AutoDial Failure(ch=%d)",pCh->nAppCh);
		return -1;
	}

	//LeaveCriticalSection(&csSipGlobalLock);
	
	return 0;
}


// SIP Channel Pickup  Functions
BOOL SipIcPickup(PCH_INFO pCh)
{
	int	 				result = 0;
	SynSipCallHandle	hCall = NULL;
	SipChannel*			pSipCh = NULL;
	ESipChState			eCurrentState;
	int					nIntranet = 1;//是否在同一个网段
	char *				pNatAddr = NULL;
	DWORD 				dwNatPort = 0;
	unsigned long 		ulLocalSipUsedEthPort = -1;  //本地 SIP 端口号， 用于发送消息时找 socket
	char *				pLocalSipUsedEthIp = NULL;	//本地网卡IP，用于发送消息时找 socket
	SipCall*			pCall = NULL;
	
	//EnterCriticalSection(&csSipGlobalLock);
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	if(SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipCh) != 0)
	{
		CbSipLogEx(ERR, "LC: not found the channel in SipPickup(chid=%04d)\n",pCh->nAppCh);	
		//LeaveCriticalSection(&csSipGlobalLock);
		return FALSE;
	}
	
	eCurrentState = SipChGetCurrentState(pSipCh, FALSE);
	switch(eCurrentState)
	{
	case e_SIP_CHANNEL_IDLE:
		SipChSetCurrentState(pSipCh, e_SIP_CHANNEL_LOCK, FALSE);
		break;
		
	case e_SIP_CHANNEL_USED:
		//+++start+++ added by netwolf for sc-4953
		if(SipIcGetChCurrentState(pCh, FALSE) != S_CALL_RINGING)
		{
			CbSipLogEx(ERR, "LC: forbidden in SipPickup(chid=%04d,state=%d)\n",pCh->nAppCh,eCurrentState);
			wsprintf(szSsmErrMsg, "channel is used(state=%d)!",eCurrentState);
			//LeaveCriticalSection(&csSipGlobalLock);
			return FALSE;
		}
		//+++ end +++ added by netwolf for sc-4953
		result = SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nAppCh, &hCall);
		if(0 != result)
		{
			CbSipLogEx(ERR, "LC: not found call in SipPickup(chid=%04d)\n",pCh->nAppCh);
			//LeaveCriticalSection(&csSipGlobalLock);
			return FALSE;
		}
		pCall = (SipCall*)hCall;

		if (CbIsIPv6(pCall->szRemoteUri))
		{
			pLocalSipUsedEthIp = pNatAddr = Cfg.SipCfg.szSipIPV6Array[pSipCh->nIPId];
		}
		else
		{
			nIntranet = JudgeStunIntranet(pCall->szRemoteUri, Cfg.SipCfg.szSipIPArray[pSipCh->nIPId], Cfg.SipCfg.szSubnetArray[pSipCh->nIPId]); 
			if(1 == Cfg.SipCfg.nEnableNatArray[pSipCh->nIPId] && Cfg.SipCfg.szMapIPArray[pSipCh->nIPId] != '\0' && (1 == Cfg.SipCfg.nAlwaysMapAddr || 0 == nIntranet))
			{
				pNatAddr = Cfg.SipCfg.szMapIPArray[pSipCh->nIPId];
			}
			else
			{
				pNatAddr = Cfg.SipCfg.szSipIPArray[pSipCh->nIPId];
			}
			pLocalSipUsedEthIp = Cfg.SipCfg.szSipIPArray[pSipCh->nIPId];
		}
		
		if (pSipCh->nSipTransportProtocol == 2)
		{
			ulLocalSipUsedEthPort = dwNatPort = Cfg.SipCfg.dwSipTlsPort;
		}
		else
		{
			ulLocalSipUsedEthPort = dwNatPort = Cfg.SipCfg.dwSipPortArray[pSipCh->nPortId];
		}
		
		/*+++start added by ym for DS-43236 2016/01/05*/
		if (Cfg.SipCfg.nIsUsedRport != 0 && CbSynSipLearnedAddrByRport(pLocalSipUsedEthIp, ulLocalSipUsedEthPort) != 0)
		{//rport 功能
			dwNatPort = CbSynSipGetLearnedPort(pLocalSipUsedEthIp, ulLocalSipUsedEthPort);
			CbSynSipGetLearnedAddr(pLocalSipUsedEthIp, ulLocalSipUsedEthPort, Cfg.SipCfg.szLearnedIp, MAX_SIPIP_ADDR_LENGTH);
			pNatAddr = Cfg.SipCfg.szLearnedIp;
		}
		/*+++end added by ym for DS-43236 2016/01/05*/

		result = SipCallAccept(hCall, pNatAddr, dwNatPort, NULL);
		if(0 != result)
		{
            SipCallMgrDeleteActiveCallByCh(g_pSipCardMgr->hCallMgr,pCh->nAppCh);
			CbSipLogEx(ERR, "LC: accept incoming fail(call=0x%x,chid=%04d)\n",hCall,pCh->nAppCh);
			if (result == -2)
			{
				pCh->pCallOp->wCallStep = S_CALL_PENDING;
				pSipCh->nSipPendingReason = IP_STUN_FAILED;
				SipChSetCurrentState(pSipCh,e_SIP_STUN_FAILED,TRUE);
			}
			//LeaveCriticalSection(&csSipGlobalLock);
			return FALSE;
		}
		break;
		
	case e_SIP_CHANNEL_LOCK:
		//LeaveCriticalSection(&csSipGlobalLock);
		return TRUE;
		
	default:
		CbSipLogEx(ERR, "LC: forbidden in SipPickup(chid=%04d,state=%d)\n",pCh->nAppCh,eCurrentState);			
		//LeaveCriticalSection(&csSipGlobalLock);
		return FALSE;
	}
	
	CbSipLogEx(INFO1, "LC: pickup ok(call=0x%x,chid=%04d)\n",hCall,pCh->nAppCh);
	//LeaveCriticalSection(&csSipGlobalLock);
	return TRUE;
}

BOOL SipIcSetBindFlag(PCH_INFO pCh,BOOL bFlag)
{
	int					result  = 0;
	SipChannel*			pSipCh	= NULL;
	int					nBid =-1;
	nBid = GetBoardId(pCh->nAppCh);
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	// 1. Locate the Channel Object
	if(SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipCh) != 0)
	{
		CbSipLogEx(ERR, "LC: not found channel(chid=%04d) in SipHangup\n",pCh->nAppCh);
		return FALSE;
	}
	pSipCh->bBindFlag = bFlag;
	return TRUE;
}


//1) 如果已通话,立刻释放通道,并由SIP Stack的Release Event进行Call Destory.
//2) 如果未通话,并且是被叫,发送4xx,并由SIP Stack的Closed Event进行Call Destory.
//3) 如果未通话,并且不是被叫,立刻释放通道,并交给Release Event进行Call Destory.
BOOL SipIcHangup(PCH_INFO pCh)
{
	int					result  = 0;
	SynFormatMessage*	pAnswer = NULL;
	SynSipCallHandle	hCall	= NULL;
	SipChannel*			pSipCh	= NULL;
	ESipCallState		eCallState;
	ESipCallDire		eDirect;
	ESipCallAudioFlag	eAudioStarted;
	SipCall*			pCall = NULL;
	int					nBid =-1;
	ESipChState         eChState = e_SIP_CHANNEL_UNINITIALIZE;
	char				szReason[MAX_SIPIP_ADDR_LENGTH];

	nBid = GetBoardId(pCh->nAppCh);
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	// 1. Locate the Channel Object
	if(SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipCh) != 0)
	{
		CbSipLogEx(ERR, "LC: not found channel(chid=%04d) in SipHangup\n",pCh->nAppCh);
		return FALSE;
	}
	pSipCh->nCurrPayload = -1;
	//pSipCh->bBindFlag = FALSE;
	if (pCh->octidused != 0)	//已经不再使用oct了，那么也就不需要操作oct了
	{
		HwDeActiveRtpSession(nBid, pCh->nAppCh);
		InitActiveSessionCh(pCh->nAppCh);
	}
	pCh->octidused = 0;
	// 2. Locate the Active Call Object
	if(SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nAppCh, &hCall) != 0)
	{
		eChState = SipChGetCurrentState(pSipCh, FALSE);
		
		if( eChState == e_SIP_CHANNEL_LOCK
			||eChState == e_SIP_STUN_FAILED)
		{
			SipChSetCurrentState(pSipCh, e_SIP_CHANNEL_IDLE, TRUE);
			return TRUE;
		}
		CbSipLogEx(ERR, "LC: not found call in SipHangup(chid=%04d)\n",pCh->nAppCh);
		wsprintf(szSsmErrMsg, "not found call in SipHangup!");
		//return FALSE;
		goto FORCETOIDLE;	//chanded by netwolf call 可能会在ProcessRelease时提前释放，导致hangup失败，最终这个通道永久占用
	}
	pCall=(SipCall*)hCall;	 
	/* +++ start +++ add by jince problem:Q5320-62 修改原因：挂机时，如果存在呼叫转移，发送Notify消息 */
	if (pCall != NULL && pCall->pAppBuf != NULL)
	{
		ULONG NotifyDlogID = *(ULONG *)pCall->pAppBuf;
		SipSendMsgNotify(NotifyDlogID,"SIP/2.0 403 Not Acceptable Here");
	}
	/* +++ end +++ */
	
	// 3. Get the "State/Direction/AudioFlag" for Active Call
	if(SipCallGetCurrState(hCall, &eCallState, FALSE) != 0)
	{
		CbSipLogEx(ERR, "LC: get call state fail in SipHangup(call=0x%x,chid=%04d)\n", hCall,pCh->nAppCh);
		//return FALSE;
		goto FORCETOIDLE;	//chanded by netwolf call 可能会在ProcessRelease时提前释放，导致hangup失败，最终这个通道永久占用
	}
	//EnterCriticalSection(&csSipGlobalLock); //added by fr for DS-4312	
	if(SipCallGetDirection(hCall, &eDirect) != 0)
	{
		CbSipLogEx(ERR, "LC: get direction fail in SipHangup(call=0x%x,chid=%04d)\n", hCall,pCh->nAppCh);
		//LeaveCriticalSection(&csSipGlobalLock);
		//return FALSE;
		goto FORCETOIDLE;	//chanded by netwolf call 可能会在ProcessRelease时提前释放，导致hangup失败，最终这个通道永久占用
	}
	
	if(SipCallGetAudioRunFlag(hCall, &eAudioStarted) != 0)
	{
		CbSipLogEx(ERR, "LC: get flag fail in SipHangup(call=0x%x,chid=%04d)\n", hCall,pCh->nAppCh);
		//LeaveCriticalSection(&csSipGlobalLock);
		//return FALSE;
		goto FORCETOIDLE;	//chanded by netwolf call 可能会在ProcessRelease时提前释放，导致hangup失败，最终这个通道永久占用
	}
	
	// 4. if Audio is Started, Close it
	if(e_SIP_CALL_AUDIO_OPEN == eAudioStarted) 
	{
		SipCallSetAudioRunFlag(hCall, e_SIP_CALL_AUDIO_CLOSED);
		CbSipLogEx(INFO1,"SipIcHangup:ch = %d\n",pCh->nAppCh);
		sipSoundClose((SipCall*)hCall);
		//printf("%s at line %d\n",__FUNCTION__,__LINE__);		
	}
	
	/*add by qiweiguang for sc-2325*/
	SipCallSetReferState(hCall,e_SIP_REFER_STATE_IDLE);
	/*add end*/
	// 5. Process the Hangup Routier
	/*modify by qiweiguang 修改挂起状态下，主叫Hangup时状态的修改SC-1187 20090105*/
	if(e_SIP_CALL_STATE_PENDING==eCallState &&  1!=((SipCall*)hCall)->nHangupReasonType) //pending
	{
		if(e_SIP_DIRECTION_OUTGOING == eDirect)
		{
			if(SipUtilsCallDetachWithChannel(pSipCh, 
				e_SIP_CALL_STATE_IDLE, 
				e_CALL_REASON_EVENT_RELEASE,
				DIAL_STANDBY,
				ATDL_NULL,
				TRUE) != 0)
			{
				CbSipLogEx(ERR, "LC: deatch fail in pending state(call=0x%x,chid=%04d)\n",hCall,pSipCh->dwID);
				//LeaveCriticalSection(&csSipGlobalLock);//added by fr for DS-4312
				//return FALSE;
				goto FORCETOIDLE;	//chanded by netwolf call 可能会在ProcessRelease时提前释放，导致hangup失败，最终这个通道永久占用
			}
		}
		else
		{
			if (pSipCh->nSipPendingReason == PEND_WaitBckStpMsg)
			{
				if(SipUtilsCallDetachWithChannel(pSipCh, 
					e_SIP_CALL_STATE_IDLE, 
					e_CALL_REASON_LOCAL_REJECT,
					-1,
					-1,
					FALSE) != 0)
				{
					CbSipLogEx(ERR, "LC: deatch fail in offering(call=0x%x,chid=%04d)\n",hCall,pSipCh->dwID);		 
					//LeaveCriticalSection(&csSipGlobalLock);//added by fr for DS-4312
					//return FALSE;
					goto FORCETOIDLE;	//chanded by netwolf call 可能会在ProcessRelease时提前释放，导致hangup失败，最终这个通道永久占用
				}
				
				/* +++ start +++ modify by jince problem:OS-2111 */
				if ( pCh->HangupReason != -1 )
				{
					if (pCh->nShaihaoResult == 0)
					{
						if (pCh->HangupReason == 503)
						{
							result = CbSynSipMsgBuildResp4Call(pCall->nTransactionID, 503, 0, 0, &pAnswer);
							if (0 != result)
							{
								CbSipLogEx(ERR, "EC: build response 503 fail in SipIcHangup 1(call=0x%x)\n", pCall);
							}
							else
							{
								//为503消息加上retry-after字段
								CbSynSipMsgSetHeader(pAnswer, "Retry-After", "5");
							}
						}
					}
					else //有筛号结果，发送筛号原因字段
					{
						result = CbSynSipMsgBuildResp4Call(pCall->nTransactionID, pCh->HangupReason, 0, 0, &pAnswer);
						if (0 != result)
						{
							CbSipLogEx(ERR, "EC: build response 503 fail in SipIcHangup 11(call=0x%x)\n", pCall);
						}
						else
						{
							//加上自定义Reason字段
							sprintf(szReason, "synway;cause=%d;text=\"%s\"", pCh->nShaihaoResult, g_szShaihaoText[pCh->nShaihaoResult]);
							CbSynSipMsgSetHeader(pAnswer, "Reason", szReason);
						}
					}

					CbSynSipMsgSendResp4Call(pCall->nTransactionID,pCh->HangupReason,pAnswer);
				}
				else
				{
					CbSynSipMsgSendResp4Call(pCall->nTransactionID, 403, NULL);
				}
				/* +++ end +++ 2012.10.23 */
				
 				SipCallSetHangupFlag(hCall);
			}
			else
			{		
				if(SipUtilsCallDetachWithChannel(pSipCh, 
					e_SIP_CALL_STATE_IDLE, 
					e_CALL_REASON_EVENT_RELEASE,
					-1,
					-1,
					FALSE) != 0)
				{
					CbSipLogEx(ERR, "LC: deatch fail in pending state(call=0x%x,chid=%04d)\n",hCall,pSipCh->dwID);
					//LeaveCriticalSection(&csSipGlobalLock);//added by fr for DS-4312
					//return FALSE;
					goto FORCETOIDLE;	//chanded by netwolf call 可能会在ProcessRelease时提前释放，导致hangup失败，最终这个通道永久占用
				}
			}
		}
		
		CbSynSipEventReportHangup((void*)hCall);
	}
	/*modify end 20090105*/
	else if(e_SIP_CALL_STATE_RINGING == eCallState) //offering
	{
		if(SipUtilsCallDetachWithChannel(pSipCh, 
			e_SIP_CALL_STATE_IDLE, 
			e_CALL_REASON_LOCAL_REJECT,
			-1,
			-1,
			FALSE) != 0)
		{
			CbSipLogEx(ERR, "LC: deatch fail in offering(call=0x%x,chid=%04d)\n",hCall,pSipCh->dwID);		 
			//LeaveCriticalSection(&csSipGlobalLock);//added by fr for DS-4312
			//return FALSE;
			goto FORCETOIDLE;	//chanded by netwolf call 可能会在ProcessRelease时提前释放，导致hangup失败，最终这个通道永久占用
		}
		
		/* +++ start +++ modify by jince problem:OS-2111 */
		if ( pCh->HangupReason != -1 )
		{
			if (pCh->nShaihaoResult == 0)
			{
				if (pCh->HangupReason == 503)
				{
					result = CbSynSipMsgBuildResp4Call(pCall->nTransactionID, 503, 0, 0, &pAnswer);
					if (0 != result)
					{
						CbSipLogEx(ERR, "EC: build response 503 fail in SipIcHangup 2(call=0x%x)\n", pCall);
					}
					else
					{
						//为503消息加上retry-after字段
						CbSynSipMsgSetHeader(pAnswer, "Retry-After", "5");
					}
				}
			}
			else
			{
				result = CbSynSipMsgBuildResp4Call(pCall->nTransactionID, pCh->HangupReason, 0, 0, &pAnswer);
				if (0 != result)
				{
					CbSipLogEx(ERR, "EC: build response 503 fail in SipIcHangup 22(call=0x%x)\n", pCall);
				}
				else
				{
					//加上自定义Reason字段
					sprintf(szReason, "synway;cause=%d;text=\"%s\"", pCh->nShaihaoResult, g_szShaihaoText[pCh->nShaihaoResult]);
					CbSynSipMsgSetHeader(pAnswer, "Reason", szReason);
				}
			}

			CbSynSipMsgSendResp4Call(pCall->nTransactionID,pCh->HangupReason,pAnswer);
		}
		else
		{
			CbSynSipMsgSendResp4Call(pCall->nTransactionID, 403, NULL);
		}
		/* +++ end +++ 2012.10.23 */

 		SipCallSetHangupFlag(hCall);
	}
	else //other
	{	
		// +++Start+++ modified by hunnad for autodialresult,2007.12.11
		if(e_SIP_DIRECTION_OUTGOING == eDirect)
		{
			if(e_SIP_CALL_STATE_CONNECTED == eCallState)
				SipUtilsCallDetachWithChannel(pSipCh, 
				e_SIP_CALL_STATE_IDLE, 
				e_CALL_REASON_LOCAL_CLOSED,
				DIAL_STANDBY,//修改挂机以后的状态SC-1187 qwg
				ATDL_NULL,
				TRUE);
			else
				SipUtilsCallDetachWithChannel(pSipCh, 
				e_SIP_CALL_STATE_IDLE, 
				e_CALL_REASON_LOCAL_CLOSED,
				DIAL_STANDBY,//修改挂起以后Hangup后的状态SC-1187 qwg
				ATDL_NULL,
				TRUE);
		}
		else
			SipUtilsCallDetachWithChannel(pSipCh, 
			e_SIP_CALL_STATE_IDLE, 
			e_CALL_REASON_LOCAL_CLOSED,
			-1,
			-1,
			FALSE);
		// +++End+++ modified by hunnad for autodialresult,2007.12.11
		
		
		SipCallCloseNotProcessAC(hCall);
		SipCallSetHangupFlag(hCall);
	}
	pCh->pCallOp->wCallStep = S_CALL_STANDBY;
	pSipCh->nSipPendingReason = -1;
	//LeaveCriticalSection(&csSipGlobalLock);//added by fr for DS-4312
	CbSipLogEx(INFO1, "LC: hangup ok(chid=%04d)\n",pCh->nAppCh);
	return TRUE;
FORCETOIDLE:	//强行进入空闲
	pCh->pCallOp->wCallStep = S_CALL_STANDBY;
	pSipCh->nSipPendingReason = -1;
	SipChSetCurrentState(pSipCh, e_SIP_CHANNEL_IDLE, TRUE);
	CbSipLogEx(INFO1, "LC: hangup force to idle(chid=%04d)\n",pCh->nAppCh);
	return TRUE;
}

// SIP Transfer Functions
int SipIcTransferTo(PCH_INFO pCh, LPCSTR szPhoNum)
{
	int	result = 0;	
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	//EnterCriticalSection(&csSipGlobalLock); 
	result = SipCallLegTransferTo(pCh->nAppCh, szPhoNum);
	if(0 != result)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg,"Transfer Call Failure(ch=%d)",pCh->nAppCh);
		//LeaveCriticalSection(&csSipGlobalLock);
		return -1;
	}
	//LeaveCriticalSection(&csSipGlobalLock);
	return 0;
}

int SipIcSetMsgFieldParameter(PCH_INFO pCh,int nMsgType,DWORD dwParam, LPCSTR h_Name,LPCSTR h_Value)
{
	int result;
	int nTotalSipMsgField;
	
	SipChannel*			pSipCh = NULL;
	
	if (pCh == NULL || h_Name == NULL || h_Value == NULL)
	{
		return -1;
	}
	
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipCh);
	if(0 != result)
	{
		CbSipLogEx(ERR, "LC: not found the channel in SipIcSetReferUri(chid=%d)\n",pCh->nAppCh);	
		return result;
	}

	nTotalSipMsgField = pSipCh->nTotalSipMsgField;
	if (nTotalSipMsgField == 10) 
	{
		pSipCh->nTotalSipMsgField = 0;
		nTotalSipMsgField = 0;
	}
    pSipCh->stSipMsgFiledPara[nTotalSipMsgField].nMsgType = nMsgType;
	pSipCh->stSipMsgFiledPara[nTotalSipMsgField].dwParam = dwParam;
	memset(pSipCh->stSipMsgFiledPara[nTotalSipMsgField].szSipMsgFieldName,0,sizeof(char) * 256);
	memset(pSipCh->stSipMsgFiledPara[nTotalSipMsgField].szSipMsgFieldValue,0,sizeof(char) * 512);
	strcpy(pSipCh->stSipMsgFiledPara[nTotalSipMsgField].szSipMsgFieldName,h_Name);
	strcpy(pSipCh->stSipMsgFiledPara[nTotalSipMsgField].szSipMsgFieldValue,h_Value);
	pSipCh->nTotalSipMsgField ++;
	
	return 0;
}


// Close SIP Stack, Free All Resource
void SipIcCloseStack()
{
	//hangup every non-idle channel
	PCH_INFO pCh=NULL;
	int ch=-1;
	//vector<PRegisterSipInfo>::iterator iter;
	map<int,PRegisterSipInfo>::iterator iter;
	SmartLock smtLock(&csSipGlobalLock);
	if(NULL == g_pSipCardMgr)
	{
		return;
	}
	smtLock.SLock();
	if(NULL != g_pSipCardMgr->hChMgr)
	{
		SipChannelMgr* pChMgr = g_pSipCardMgr->hChMgr;
		CbSynSipCommonMutexLock(pChMgr->pChanMgrLock);
		list<SipChannel*>::iterator	iter;
		for(iter = pChMgr->lstChannel.begin(); iter != pChMgr->lstChannel.end(); iter++)
		{
			if(((*iter)->eState != e_SIP_CHANNEL_IDLE) && ((*iter)->eState != e_SIP_CHANNEL_UNUSABLE)
				&& ((*iter)->eState != e_SIP_CHANNEL_REGFAILED))
			{
				ch = (*iter)->dwID;
				pCh= &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
				SipIcHangup(pCh);
			}
		}
		CbSynSipCommonMutexUnLock(pChMgr->pChanMgrLock);
	}

    /* +++ start +++ modify by zhanghaihua for GS1130-10 */
    /* 此处修改销毁sip协议栈和注册信息的顺序 */
    /* Destory SIP Stack */
    if (SipDestorySipStack(g_pSipCardMgr) != 0)
    {
        wErrorCode = C_ERROR_OP_FAILURE;
        wsprintf(szSsmErrMsg, "Destroy SIP Stack Failure");
    }

    //释放注册信息
    /* 当通过取消注册无法释放对应的节点时，则强行删除对应的节点信息 */
    for(iter = g_mpRegisterSipInfo.begin(); iter != g_mpRegisterSipInfo.end(); iter++)
    {
		PRegisterSipInfo pRegInfo = (PRegisterSipInfo)iter->second;
        /* 删除节点前，将对应的协议栈内存释放 */
        if (0 != CbSynSipStackReleaseRegObjByRID(pRegInfo->nRegisterID))
        {
            printf("SynSipStackReleaseRegObjByRID(%d) failed,regUsername=%s! at line %d\n", 
                pRegInfo->nRegisterID, pRegInfo->szRegUserName, __LINE__);
        }

        delete pRegInfo;
    }
    g_mpRegisterSipInfo.clear();
    /* +++ end +++ 2014.05.08 */
	SipIcFreeOptionsInfo();
}


// Get the State for Channel(Call Object's State)
int SipIcGetChCurrentState(PCH_INFO pCh, BOOL bNeedLock)
{
	int				 result = 0;
	SipChannel*		 pSipChObj = NULL;
	ESipCallState	 eCallState = e_SIP_CALL_STATE_IDLE;
	SynSipCallHandle hCall = NULL;
	ESipChState		 eSipChState;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	if(0 == pCh->nAppCh)
	{
		int a = 0;
	}
	/* Locate the Channel in ChMgr */
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipChObj);
	if(0 != result || NULL==pSipChObj)
		return S_CALL_VOIP_CHANNEL_UNUSABLE;
	
	/* Get the Channel State in Current */
	eSipChState = SipChGetCurrentState(pSipChObj, bNeedLock);
	switch(eSipChState) 
	{
	case e_SIP_CHANNEL_IDLE:
		return S_CALL_STANDBY;
	case e_SIP_CHANNEL_LOCK:
		printf("set S_CALL_LOCKED line %d\n", __LINE__);
		return S_CALL_LOCKED;
	case e_SIP_CHANNEL_UNUSABLE:
		return S_CALL_VOIP_CHANNEL_UNUSABLE;
	case e_SIP_CHANNEL_UNINITIALIZE:
		return S_CALL_VOIP_CHANNEL_UNUSABLE;
	case e_SIP_CHANNEL_HOLD:
		return S_CALL_STANDBY;
	case e_SIP_CHANNEL_REGING:
		return S_CALL_VOIP_REG_ING;
	case e_SIP_CHANNEL_REGFAILED:
		return S_CALL_VOIP_REG_FAILED;
	case e_SIP_STUN_FAILED:
		return S_CALL_PENDING;
	case e_SIP_MEDIA_LOCK:
		return S_IP_MEDIA_LOCK;
	case e_SIP_MEDIA_OPEN:
		return S_IP_MEDIA_OPEN;
	}
	
	/* Locate Active Call Object */
	result = SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nAppCh, &hCall);
	if(0 != result || NULL == hCall)
		return S_CALL_STANDBY;
	
	/* Get the CallObj State in Current */
	if(SipCallGetCurrState(hCall, &eCallState, bNeedLock) != 0)
		return S_CALL_STANDBY;
	
	/* Change State to A3 Call State */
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
		return S_CALL_VOIP_CALL_ON_HOLD;	//added by xudong for sc-5427, 2011.12.29
	default:
		return S_CALL_VOIP_CHANNEL_UNUSABLE;
	}
}

int SipIcSetTxCallerId(PCH_INFO pCh, LPCSTR pszPhoNum)
{
	int			result = 0;
	SipChannel*	pSipCh = NULL;
	int			nRxPhoNumPos = -1;
	BOOL		bEnChannelCaller = FALSE;
	char		strFrom[MAX_SIPIP_ADDR_LENGTH] = {'\0'};
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	/* If Second Param  is NULL, Mean User Clear the Tx Caller */
	//if(NULL == pszPhoNum)
	if(!strcmp(pszPhoNum,""))
	{
		nRxPhoNumPos = 0;
		bEnChannelCaller = FALSE;
	}
	else
	{
		nRxPhoNumPos = strlen(pszPhoNum);
		bEnChannelCaller = TRUE; 
	}
	
	/* Locate the Channel in ChMgr */
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipCh);
	if(0!=result || NULL==pSipCh)
	{
		//pszPhoNum[0] = '\0';
		wErrorCode = C_ERROR_INVALID_APPCH;
		wsprintf(szSsmErrMsg, "Not Found the Channel");	
		return -1;
	}
	
	CbSynSipCommonMutexLock(pSipCh->pChanLock);
	
	if( e_SIP_CHANNEL_UNUSABLE == pSipCh->eState || e_SIP_CHANNEL_UNINITIALIZE == pSipCh->eState
		|| e_SIP_CHANNEL_REGFAILED == pSipCh->eState)
	{
		CbSynSipCommonMutexUnLock(pSipCh->pChanLock);		
		CbSipLogEx(ERR, "Ch: the channel is unusable(ChObj=0x%x)\n",pSipCh);		
		return -1;
	}
	
	if(bEnChannelCaller)
	{
		//if(NULL == pszPhoNum)
		if(!strcmp(pszPhoNum,""))
		{
			CbSynSipCommonMutexUnLock(pSipCh->pChanLock);
			CbSipLogEx(ERR, "Ch: the caller string is null(chid=%04d)\n",pSipCh->dwID);
			return -1;
		}
		else
		{
			CbSynSipCommonStrncpy((pSipCh->szCaller), pszPhoNum, MAX_SIPIP_ADDR_LENGTH-1);
		}
	}
	
	pSipCh->bEnCallerStr = bEnChannelCaller;
	CbSynSipCommonMutexUnLock(pSipCh->pChanLock);
	return nRxPhoNumPos;
}


// Get the Tx Caller String before Configure
int SipIcGetTxCallerId(PCH_INFO pCh, LPSTR pszPhoNum)
{
	int			result = 0;
	SipChannel*	pSipChObj = NULL;
	char		szCallerNum[512] = {'\0'};
	int			nRxPhoNumPos = -1;
	BOOL	bEnChannelCaller = FALSE;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	/* Locate the Channel in ChMgr */
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipChObj);
	if(0!=result || NULL==pSipChObj)
	{
		pszPhoNum[0] = '\0';
		wErrorCode = C_ERROR_INVALID_APPCH;
		wsprintf(szSsmErrMsg, "Not Found the Channel");	
		return -1;
	}
	
	if(SipChGetCallerId(pSipChObj, &bEnChannelCaller, MAX_SIPIP_ADDR_LENGTH, szCallerNum) != 0)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "Get Caller Configure for Channel Failure");	
		return -1;
	}
	
	if(bEnChannelCaller)
	{
		strcpy(pszPhoNum, szCallerNum);
		nRxPhoNumPos = strlen(szCallerNum);
	}
	else
	{
		nRxPhoNumPos = 0;
		pszPhoNum[0] = '\0';
	}
	
	return nRxPhoNumPos;
}

// Add Get Redirection Reason(ONly in Calling)
int SipIcGetRedirectionInfReason(PCH_INFO pCh)
{
	int					result = 0;
	SipChannel*			pSipChObj = NULL;
	ESipChState			eSipChState;
	ESipCallState		eCallState = e_SIP_CALL_STATE_IDLE;
	SynSipCallHandle	hCall = NULL;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	/* Locate the Channel in ChMgr */
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipChObj);
	if(0!=result || NULL==pSipChObj)
	{
		wErrorCode = C_ERROR_INVALID_APPCH;
		wsprintf(szSsmErrMsg, "Not Found the Channel");
		return -1;
	}
	
	/* Get the Channel State in Current */
	eSipChState = SipChGetCurrentState(pSipChObj, FALSE);
	if( e_SIP_CHANNEL_USED != eSipChState &&
		e_SIP_CHANNEL_LOCK != eSipChState )
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "Operation not supported");
		return -1;
	}
	
	/* Locate Active Call Object */
	result = SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nAppCh, &hCall);
	if(0 != result || NULL == hCall)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "Not Found Call Object");
		return -1;
	}
	
	/* Get the CallObj State in Current */
	result = SipCallGetCurrState(hCall, &eCallState, FALSE);
	if(0 != result)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "Get the State for Call Failure");
		return -1;
	}
	
	/* Change State to A3 Call State */
	switch(eCallState)
	{
	case e_SIP_CALL_STATE_REDIRECTED:
		{
			return 3; 
		}
		
	default:
		{
			wErrorCode = C_ERROR_OP_FAILURE;
			wsprintf(szSsmErrMsg, "Forbidden Operator in State");
			return -1;
		}
	}
}


// Valid IPv4 Addres
BOOL  TransportISIpV4(LPCSTR stringIp)
{
    int ip1,ip2,ip3,ip4;
	
	if(!stringIp)
		return FALSE;
	
    if(sscanf(stringIp, "%d.%d.%d.%d", &ip1, &ip2, &ip3, &ip4) != 4)
        return FALSE;
	
    return TRUE;
}

BOOL SipIcSendInfo(PCH_INFO pCh, int cor_enable)
{
	int					result = 0;
	ESipCallState		eCallState = e_SIP_CALL_STATE_UNDEFINED;
	SipChannel*			pSipChObj = NULL;
	SynSipCallHandle	hCall = NULL;
	SipCall *			pSipCall=NULL;
	SynFormatMessage*	pInfoMsg = NULL;
	char				szDtmfBody[MAX_SIPIP_ADDR_LENGTH] = {'\0'};
	/* Locate Active Call Object */
	result = SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nAppCh, &hCall);
	if(0!=result || NULL==hCall)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "Operation Failure");
		return FALSE;
	}
	
	pSipCall = (SipCall *)hCall;
	if (!ValidateAppCh(pSipCall->nAppCh))
	{
		wErrorCode = C_ERROR_INVALID_APPCH;
		wsprintf(szSsmErrMsg, "Get the invalid appch!/n");		
		return FALSE;
	}
	// if(SipCallSendOutboundDtmf(hCall, pCh->SipDTMF.szDtmfBuffer[pCh->SipDTMF.nDtmfSendPos])!=0)
	// {
	// 	return ;
	// }
	CbSynSipCommonMutexLock(pSipCall->pMutexLock);
	{
		result = CbSynSipMsgBuildInfoInCall(pSipCall->nDialogID, &pInfoMsg);
		if(0 != result)
		{
			CbSynSipCommonMutexUnLock(pSipCall->pMutexLock);
			//CbSipLogEx(ERR, "Call: build info message fail(call=0x%x)\n",hCall);
			return result;
		}
		else
		{
			snprintf(szDtmfBody, MAX_SIPIP_ADDR_LENGTH-1, "cor_hendle=%d\r\n",cor_enable);
			
			CbSynSipMsgSetContentType(pInfoMsg,  "application/dtmf-relay");
			
			CbSynSipMsgSetMsgBody(pInfoMsg, szDtmfBody, strlen(szDtmfBody));
			
			result = CbSynSipMsgSendRequestInCall(pSipCall->nDialogID, pInfoMsg);
			if(0 != result)
			{
				CbSipLogEx(ERR, "Call: send info message fail(call=0x%x)\n",hCall);
			}
			
		}
	}
	CbSynSipCommonMutexUnLock(pSipCall->pMutexLock);

	CbSipLogEx(INFO1, "Call: send info ok(call=0x%x,cor_enable=%d)\n",hCall,cor_enable);
	return result;
}
// Send DTMF String
static const char VALID_DTMF_TAB[] = "0123456789*#ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz!";  //valid DTMF list 

BOOL SipIcSendDtmf(PCH_INFO pCh, LPCSTR pszDtmf, int nLen, int nSpecifyDtmfType)
{
	int					result = 0;
	ESipCallState		eCallState = e_SIP_CALL_STATE_UNDEFINED;
	SipChannel*			pSipChObj = NULL;
	SynSipCallHandle	hCall = NULL;
	int					ret = -1;
	int					nRetryCount = 0;
	int					nDtmfSendType = 0;
	int					nSendDTMFBySipinfo = 0;
	int					nBid = pCh->nBId;
	char *				theChar;
	int					i = 0;
	BOOL				bSend=FALSE;
	SipCall *			pSipCall=NULL;
	ESynCardType		eCardType = UNKNOWN_CARD_TYPE;
	int					nSipDtmfBuffLen = 0;//缓冲空余大小
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	/* Locate the Channel in ChMgr */
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipChObj);
	if(0!=result || NULL==pSipChObj)
	{
		wErrorCode = C_ERROR_INVALID_APPCH;
		wsprintf(szSsmErrMsg, "Not Found the Channel");	
		return FALSE;
	}
	
	/* Locate Active Call Object */
	result = SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nAppCh, &hCall);
	if(0!=result || NULL==hCall)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "Operation Failure");
		return FALSE;
	}
	
	pSipCall = (SipCall *)hCall;
	if (!ValidateAppCh(pSipCall->nAppCh))
	{
		wErrorCode = C_ERROR_INVALID_APPCH;
		wsprintf(szSsmErrMsg, "Get the invalid appch!/n");		
		return FALSE;
	}
	
	/* Get the CallObj State in Current */
	if(SipCallGetCurrState(hCall, &eCallState, FALSE) != 0)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "Get the State for Call Failure");
		return FALSE;
	}
	
	/* Supported only at Connected State */
	if(e_SIP_CALL_STATE_CONNECTED != eCallState)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "Forbidden Operator in State");
		return FALSE;
	}
	
	pSipChObj->bStopTxDtmf = FALSE;
	eCardType = SIPGetBoardType(nBid);
	/* Check DTMF Send Mode */
	if (eCardType == SHN_32A_SIP || eCardType == SHN_240B_SIP)
	{
		//nDtmfSendType = Cfg.SipCfg.IpCfg[nBid].nSendDTMFType ;
		nDtmfSendType = pCh->nSendDTMFType;
		nSendDTMFBySipinfo = Cfg.SipCfg.IpCfg[nBid].nSendDTMFBySipinfo;
	}
	//specify dtmf type
	if(nSpecifyDtmfType > -1)
	{
		nDtmfSendType = nSpecifyDtmfType;
		nSendDTMFBySipinfo = 0;
	}

	if(nSendDTMFBySipinfo == 3)
	{
		nSipDtmfBuffLen = SipIcGetInfoDtmfBuffLen(pCh);
		if(nLen > nSipDtmfBuffLen)
		{
			wsprintf(szSsmErrMsg, "Sip Dtmf Buff is full\n");
			return FALSE;
		}
		
		for(i=0; i<nLen; i++)
		{
			if (pSipChObj->bStopTxDtmf)		//add by wza 2007.11.1
				break;
			
			theChar = (char *)strchr(VALID_DTMF_TAB, pszDtmf[i]);
			if (theChar == NULL)
				continue;
			
				/* ++++ start +++ moved by jince problem:Q5315-60 
			修改原因：这句判断应该放到最后，否则会丢失字符，并且存在发送异常*/
				/*if (pCh->SipDTMF.nDtmfSavePos > SIP_DTMF_BUFF_LEN -1)
					pCh->SipDTMF.nDtmfSavePos=0;*/
			/* +++ end +++ */
			
			if (pCh->SipDTMF.szDtmfBuffer[pCh->SipDTMF.nDtmfSavePos] != '%')
			{	
				wsprintf(szSsmErrMsg, "DTMF is too many to send\n");
				return FALSE;
			}
			
			pCh->SipDTMF.szDtmfBuffer[pCh->SipDTMF.nDtmfSavePos++]=pszDtmf[i];
			pCh->SipDTMF.dwSendInteval = 0;
			/* +++ start +++ moved by jince problem:Q5315-60*/
			if (pCh->SipDTMF.nDtmfSavePos > SIP_DTMF_BUFF_LEN -1)
				pCh->SipDTMF.nDtmfSavePos=0;
			/* +++ end +++ */
		}
		//return TRUE;
	}
	
	switch (nDtmfSendType)
	{
	case 0:
		/* Send DTMF by RFC2833 Event */
#ifdef OCT_LINUX
		for(i=0; i<nLen; i++)
		{
			if (pSipChObj->bStopTxDtmf)
				break;
			
			do 
			{
				ret = SipRtpSendDtmfPackage(hCall, pszDtmf[i]);
				nRetryCount ++;
				if(nRetryCount > 4) 
					ret = 0;
			} while(0 != ret);
			
		}		
#else
		switch(SIPGetBoardType(nBid))
		{
		case SHN_32A_SIP:
			for(i=0; i<nLen; i++)
			{
				if (pSipChObj->bStopTxDtmf)
					break;
				
				do 
				{
					ret = SipRtpSendDtmfPackage(hCall, pszDtmf[i]);
					nRetryCount ++;
					if(nRetryCount > 4) 
						ret = 0;
				} while(0 != ret);
				
			}		
			break;
			
		case SHN_240B_SIP:
			CbM537RTPSendDtmf(nBid, GetBChId(pCh->nAppCh), (LPSTR)pszDtmf);
			//CbSipLogEx(1, "Ch[%d] send DTMF=[%s]\n",pCh->nAppCh,pszDtmf);
			
			break;
		default:
			break;
		}
#endif
		break;
		
		case 1:
			//缓存起来，一定间隔后再发
			nSipDtmfBuffLen = SipIcGetInfoDtmfBuffLen(pCh);
			if(nLen > nSipDtmfBuffLen)
			{
				wsprintf(szSsmErrMsg, "Sip Dtmf Buff is full\n");
				return FALSE;
			}
			
			for(i=0; i<nLen; i++)
			{
				if (pSipChObj->bStopTxDtmf)		//add by wza 2007.11.1
					break;
				
				theChar = (char *)strchr(VALID_DTMF_TAB, pszDtmf[i]);
				if (theChar == NULL)
					continue;
				
 				/* ++++ start +++ moved by jince problem:Q5315-60 
				修改原因：这句判断应该放到最后，否则会丢失字符，并且存在发送异常*/
 				/*if (pCh->SipDTMF.nDtmfSavePos > SIP_DTMF_BUFF_LEN -1)
 					pCh->SipDTMF.nDtmfSavePos=0;*/
				/* +++ end +++ */
				
				if (pCh->SipDTMF.szDtmfBuffer[pCh->SipDTMF.nDtmfSavePos] != '%')
				{	
					wsprintf(szSsmErrMsg, "DTMF is too many to send\n");
					return FALSE;
				}
				
				pCh->SipDTMF.szDtmfBuffer[pCh->SipDTMF.nDtmfSavePos++]=pszDtmf[i];
				pCh->SipDTMF.dwSendInteval = 0;
				/* +++ start +++ moved by jince problem:Q5315-60*/
				if (pCh->SipDTMF.nDtmfSavePos > SIP_DTMF_BUFF_LEN -1)
					pCh->SipDTMF.nDtmfSavePos=0;
				/* +++ end +++ */
			}
			break;
			
		case 2:
			/* Send DTMF String by inbound */
			if(!ValidateTxDtmfString(pCh, pszDtmf,nLen))
				return FALSE;
			WriteTxDtmfBuf(pCh, pszDtmf);
			break;
		default:
			wErrorCode = C_ERROR_INIT_FAILURE;
			wsprintf(szSsmErrMsg, "Unsupported Send Mode");
			return FALSE;
	}	
	return TRUE;
}

BOOL SipIcSendDtmfForMedia(PCH_INFO pCh, LPCSTR pszDtmf, int nLen)
{
	int					result = 0;
	ESipCallState		eCallState = e_SIP_CALL_STATE_UNDEFINED;
	SipChannel*			pSipChObj = NULL;
	int					ret = -1;
	int					nRetryCount = 0;
	int					nDtmfSendType = 0;
	int					nBid = pCh->nBId;
	char *				theChar;
	int					i = 0;
	BOOL				bSend=FALSE;
	ESynCardType		eCardType = UNKNOWN_CARD_TYPE;
	int					nSipDtmfBuffLen = 0;//缓冲空余大小
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();	
	/* Locate the Channel in ChMgr */
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipChObj);
	if(0!=result || NULL==pSipChObj)
	{
		wErrorCode = C_ERROR_INVALID_APPCH;
		wsprintf(szSsmErrMsg, "Not Found the Channel");	
		return FALSE;
	}


	
	pSipChObj->bStopTxDtmf = FALSE;
	eCardType = SIPGetBoardType(nBid);
	/* Check DTMF Send Mode */
	if (eCardType == SHN_32A_SIP || eCardType == SHN_240B_SIP)
	{
		nDtmfSendType = Cfg.SipCfg.IpCfg[nBid].nSendDTMFType ;
	}

	
	switch (nDtmfSendType)
	{
	case 0:
		/* Send DTMF by RFC2833 Event */
		
		switch(SIPGetBoardType(nBid))
		{
		case SHN_32A_SIP:
			for(i=0; i<nLen; i++)
			{
				if (pSipChObj->bStopTxDtmf)
					break;
				
				do 
				{
					ret = MediaChSendDtmf(pCh->nAppCh,pszDtmf[i]);
					nRetryCount ++;
					if(nRetryCount > 4) 
						ret = 0;
				} while(0 != ret);
				
			}		
			break;
			
		case SHN_240B_SIP:
			CbM537RTPSendDtmf(nBid, GetBChId(pCh->nAppCh), (LPSTR)pszDtmf);
			//CbSipLogEx(1, "Ch[%d] send DTMF=[%s]\n",pCh->nAppCh,pszDtmf);
			
			break;
		default:
			break;
		}
		break;
		
		case 1:
			//缓存起来，一定间隔后再发
			nSipDtmfBuffLen = SipIcGetInfoDtmfBuffLen(pCh);
			if(nLen > nSipDtmfBuffLen)
			{
				wsprintf(szSsmErrMsg, "Sip Dtmf Buff is full\n");
				return FALSE;
			}
			
			for(i=0; i<nLen; i++)
			{
				if (pSipChObj->bStopTxDtmf)		//add by wza 2007.11.1
					break;
				
				theChar = (char *)strchr(VALID_DTMF_TAB, pszDtmf[i]);
				if (theChar == NULL)
					continue;
				
				if (pCh->SipDTMF.nDtmfSavePos > SIP_DTMF_BUFF_LEN -1)
					pCh->SipDTMF.nDtmfSavePos=0;
				
				if (pCh->SipDTMF.szDtmfBuffer[pCh->SipDTMF.nDtmfSavePos] != '%')
				{	
					wsprintf(szSsmErrMsg, "DTMF is too many to send\n");
					return FALSE;
				}
				
				pCh->SipDTMF.szDtmfBuffer[pCh->SipDTMF.nDtmfSavePos++]=pszDtmf[i];
				pCh->SipDTMF.dwSendInteval = 0;
			}
			break;
			
		case 2:
			/* Send DTMF String by inbound */
			if(!ValidateTxDtmfString(pCh, pszDtmf,nLen))
				return FALSE;
			WriteTxDtmfBuf(pCh, pszDtmf);
			break;
		default:
			wErrorCode = C_ERROR_INIT_FAILURE;
			wsprintf(szSsmErrMsg, "Unsupported Send Mode");
			return FALSE;
	}	
	return TRUE;
}

//sip信令发送dtmf时，取得可用缓冲大小
int SipIcGetInfoDtmfBuffLen(PCH_INFO pCh)
{
	int nReturn = -1;
	if(pCh->SipDTMF.nDtmfSavePos == pCh->SipDTMF.nDtmfSendPos)
	{
		nReturn = SIP_DTMF_BUFF_LEN;
	}
	else if(pCh->SipDTMF.nDtmfSavePos > pCh->SipDTMF.nDtmfSendPos)
	{
		nReturn = SIP_DTMF_BUFF_LEN - pCh->SipDTMF.nDtmfSavePos + pCh->SipDTMF.nDtmfSendPos;
	}
	else if(pCh->SipDTMF.nDtmfSavePos < pCh->SipDTMF.nDtmfSendPos)
	{
		nReturn = pCh->SipDTMF.nDtmfSendPos - pCh->SipDTMF.nDtmfSavePos;
	}
	return nReturn;
}

BOOL SipIcStopSendDtmf(PCH_INFO pCh)
{
	int			result = 0;
	SipChannel*	pSipChObj = NULL;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();	
	/* Locate the Channel in ChMgr */
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipChObj);
	if(0!=result || NULL==pSipChObj)
	{
		wErrorCode = C_ERROR_INVALID_APPCH;
		wsprintf(szSsmErrMsg, "Not Found the Channel");	
		return FALSE;
	}
	
	pSipChObj->bStopTxDtmf = TRUE;
	
	return TRUE;
}

/* +++ start +++ add by jince problem:OS-1902 */
/*  函数说明：设置板卡通道状态 */
int SipSetBoardChannelState(int nBid ,ESipChState State)
{	
	int ch=0;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	for (ch=0; ch<Cfg.nMaxAppCh; ch++)
	{
		SipChannel*	pSipCh = NULL;
		if (pAppCh[ch].nBId == nBid)
		{
			SipChMgrFindCh(g_pSipCardMgr->hChMgr,ch, &pSipCh);
			/* +++ start +++ add by jince problem:Q5321-90 修改原因：由通道不可用迁到可用的时候，
			都迁回先前通道由其他状态迁到不可用状态时候的状态*/
			if (State != e_SIP_CHANNEL_UNUSABLE && pSipCh->PreState != e_SIP_CHANNEL_UNINITIALIZE)
			{
                SipChSetCurrentState(pSipCh,pSipCh->PreState,TRUE);
			}
			else
			{
				pSipCh->PreState = pSipCh->eState;
		        SipChSetCurrentState(pSipCh,State,TRUE);
			}
			/* +++ end +++ 2012.12.19 */
		}
	}
	
	return 0;
}


/* +++ start +++ add by jince problem:OS-1902 修改原因：增加网络检测 */
int SipCheckNetOnTimer()
{
	int                 BId = 0;
	int                 NetConnectFlag = 0;
	int                 NetConnectChenged = 1;

	if(g_bOctExist)
	{
		return 0;
	}
	for (BId=0; BId < Cfg.nTotalBoards; BId++)
	{
		NetConnectFlag = 0;
		if((SIP_PROTOC == getIPCardProtocType(BId) || MEDIA_PROTOC == getIPCardProtocType(BId))
			&& Board[BId].nType == SSM_SHN_2ND_GENERATION)
		{
			NetConnectChenged = CbSipCheckNetChanged(BId,&NetConnectFlag);
			/* +++ start +++ add by jince :problem:OS-1902 说明：网络状态改变 */
			if (!NetConnectChenged)
			{
				/* +++ start +++ add by jince :problem:OS-1902 说明：SHN537网络连接正常 */
				if (!NetConnectFlag)
				{
					SipSetBoardChannelState(BId,e_SIP_CHANNEL_IDLE);
				}
				/* +++ start +++ add by jince :problem:OS-1902 说明：SHN537网络断开 */
				else              
				{
					SipSetBoardChannelState(BId,e_SIP_CHANNEL_UNUSABLE);
				}
			}
		}
	}
	return 0;
/* +++ end +++ */
}
/* +++ end +++ */

int GetHangupReasonType(PCH_INFO pCh)
{
	SynSipCallHandle	hCall = NULL;
	SipCall*			pCall = NULL;
	SipChannel*			pSipCh	= NULL;

	if(SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nAppCh, &hCall) == -1)
	{
		return 0;
	}
 	pCall = (SipCall*)hCall;
 	return pCall->nHangupReasonType;
}


// Execute SIP Timer on 8ms INT.
void SipIcOnTimer(PCH_INFO pCh,DWORD dwIntervalTime)
{
	PCALL_OP			p = pCh->pCallOp;
	SynSipCallHandle	hCall = NULL;
	/*modify by qiweiguang for sc-2411*/
	SipCall*			pCall = NULL;
	SipChannel*			pSipCh	= NULL;
	int					result = 0;
	DWORD				dwLastRtpCount = 0;
	SmartLock smtLock(&csSipGlobalLock);


	if(Cfg.SipCfg.nSendOptionsOutCallInterval > 0 && pCh->nBCh == 2 &&pCh->nBId == Cfg.SipCfg.nSendOptionsBID)//需要保证所有IP卡只轮询一次
	{
		smtLock.SLock();
		Cfg.SipCfg.dwSentOutCallOptionsTime += dwIntervalTime;
		if(Cfg.SipCfg.dwSentOutCallOptionsTime >= ((ULONG)Cfg.SipCfg.nSendOptionsOutCallInterval*1000))
		{
			SipSendOutCallOptions();
			CbSipLogEx(INFO1, "Send Out call Options\n");
			Cfg.SipCfg.dwSentOutCallOptionsTime = 0;
		}
		smtLock.SUnLock();
	}
	if(p->wAutoDialResult == DIAL_DIALING)
	{
		smtLock.SLock();
		if(SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nAppCh, &hCall) == -1)
		{
			return;
		}
 		pCall = (SipCall*)hCall;
 		if(Cfg.SipCfg.nAutoHangupInterVal != 0)
		{
			pCall->dwAutoHangupTime += dwIntervalTime;
			if(pCall->dwAutoHangupTime >= ((ULONG)Cfg.SipCfg.nAutoHangupInterVal*1000))
			{
				if(SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipCh) != 0)
				{
					CbSipLogEx(ERR, "LC: not found channel(chid=%04d) in SipHangup\n",pCh->nAppCh);
					return;
				}
// 			//	SipCallClose(hCall, e_CALL_REASON_LOCAL_CLOSED, TRUE,DIAL_FAILURE, ATDL_NULL, TRUE);
//  				SipUtilsCallDetachWithChannel2(pSipCh, 
// 					e_SIP_CALL_STATE_PENDING, 
// 					e_CALL_REASON_LOCAL_CLOSED,
// 					DIAL_FAILURE,//修改挂机以后的状态SC-1187 qwg
// 					ATDL_NULL,
// 					TRUE);
// 				SipCallSetCurrState(hCall, e_SIP_CALL_STATE_PENDING, e_CALL_REASON_REMOTE_REJECT, TRUE);
// 			//	SipCallCloseNotProcessAC(hCall);
				SipCallSetAutoDialResultAndState(hCall, e_SIP_CALL_STATE_PENDING, e_CALL_REASON_REMOTE_REJECT, DIAL_FAILURE, ATDL_IPBeenRefused);
				pCall->dwAutoHangupTime = 0;
				pCall->nHangupReasonType = 1;
			}			
		}
	}

	//+++start+++ added by netwolf for SC-5154,2010.08.1
	if(p->wCallStep == S_CALL_WAIT_REMOTE_PICKUP || p->wCallStep == S_CALL_VOIP_SESSION_PROCEEDING)
	{
		p->dwTimeCnt += dwIntervalTime;
		//added by yy for SC-5215, 2010.08.25
		if (p->nMaxWaitAutoDialAnswerTime > 0)
		{
			if (p->dwTimeCnt >p->nMaxWaitAutoDialAnswerTime)
			{
				//SipIcHangup(pCh);
				SipIcPending(pCh);
			}
		} 
		else
		{
			if(p->dwTimeCnt > Cfg.SipCfg.wMaxWaitAutoDialAnswerTime)
			{
				//SipIcHangup(pCh);
				SipIcPending(pCh);
			}
		}
	}
	//+++ end +++ added by netwolf for SC-5154,2010.08.12
	else if (p->wCallStep == S_CALL_TALKING)
	{
		smtLock.SLock();
		if(SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nAppCh, &hCall) == -1)
			return;
		if(SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipCh) != 0)
			return;
		pCall = (SipCall*)hCall;
 		if(Cfg.SipCfg.dwRemoteCrashCheckInterval != 0 && Cfg.SipCfg.iSipCallCheckInterval == 0 && !pSipCh->Siprecvrtpinfo.bSameIpaddr)
 		{
			if(pCall->bFaxFlag)
				return;
			pCh->dwJustWaitCount ++;
			if(pCh->dwJustWaitCount >= 12500)
 			{
 				pCh->dwJustWaitCount = 0;
  			}
  			//if(pCh->dwJustWaitCount % 5 == 0)	//计时时间不准，修改使用dwIntervalTime控制超时
 			{
#ifdef OCT_LINUX
#ifndef S905X_LINUX
				dwLastRtpCount = GetRtpCount(pCh->octid, pCh->nAppCh, pSipCh->nIPId);
				if (dwLastRtpCount == pSipCh->Siprecvrtpinfo.dwRecvRtpCount)
				{
					pSipCh->Siprecvrtpinfo.dwWaitRtpTime  += dwIntervalTime;
				}
				else
				{
					pSipCh->Siprecvrtpinfo.dwWaitRtpTime = 0;
					pSipCh->Siprecvrtpinfo.dwRecvRtpCount = dwLastRtpCount;
				}
				if (pSipCh->Siprecvrtpinfo.dwWaitRtpTime >= Cfg.SipCfg.dwRemoteCrashCheckInterval*1000)
				{
					result = 1;
				}
#else
				result = HwCheckRTPTimeOut(0,pCall->nAppCh);
#endif
#else
				result = SipCallCheckRtpTimeOut(pCall, Cfg.SipCfg.dwRemoteCrashCheckInterval);
#endif
				if(result)
				{
					SipIcHangup(pCh);
					CbSipLogEx(ERR, "A3:There have been %d seconds didn't receive the data from the net!(chid=%04d)\n",Cfg.SipCfg.dwRemoteCrashCheckInterval, pCh->nAppCh);
  				}
			}	
 		}
		if(Cfg.SipCfg.iSipCallCheckInterval != 0)
		{
			pCall->dwSentOptionsTime += dwIntervalTime;	
			if(pCall->dwSentOptionsTime >= ((ULONG)Cfg.SipCfg.iSipCallCheckInterval*1000))
			{
				//发送一个options
				if(!pCall->IsSentOptions)
				{
					SipCallSendOptions(hCall);
					pCall->IsSentOptions = TRUE;				
		
		
					pCall->IsOPTIONSRevResp = FALSE;

				}
				else
				{
					if(pCall->IsOPTIONSRevResp)
					{
						pCall->IsOPTIONSRevResp = FALSE;
						pCall->IsSentOptions = FALSE;
					}
					else
					{
						OptionsHangup(pCh->nAppCh);
						pCall->IsOPTIONSRevResp = FALSE;
						pCall->IsSentOptions = FALSE;
					}
				}
				pCall->dwSentOptionsTime = 0;
			}	
		}
	/*modify end*/
		if (pCh->SipDTMF.szDtmfBuffer[pCh->SipDTMF.nDtmfSendPos] == '%'/* || ++pCh->SipDTMF.dwSendInteval < (30 / SIP_TIME_CIRCLE)*/) //modify by xudong,200ms执行一次,不需要这个限制了
			return;
		
		if (pCh->SipDTMF.szDtmfBuffer[pCh->SipDTMF.nDtmfSendPos] == 'x'/* || ++pCh->SipDTMF.dwSendInteval < (30 / SIP_TIME_CIRCLE)*/) //modify by xudong,200ms执行一次,不需要这个限制了
			return;

		if(SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nAppCh, &hCall) == -1)
			return;
		
		if(SipCallSendOutboundDtmf(hCall, pCh->SipDTMF.szDtmfBuffer[pCh->SipDTMF.nDtmfSendPos])!=0)
		{
			return ;
		}
		pCh->SipDTMF.dwSendInteval=0;
 		/* ++++ start +++ moved by jince problem:Q5315-60 
		   修改原因：这句判断应该放到最后，否则会丢失字符，并且存在发送异常*/
 		/*if(pCh->SipDTMF.nDtmfSendPos > SIP_DTMF_BUFF_LEN -1)
 		{
 			pCh->SipDTMF.nDtmfSendPos = 0;
  		}*/
		/* +++ end +++ */
		pCh->SipDTMF.szDtmfBuffer[pCh->SipDTMF.nDtmfSendPos++]='%';
		/* +++ start +++ moved by jince problem:Q5315-60 */
		if(pCh->SipDTMF.nDtmfSendPos > SIP_DTMF_BUFF_LEN -1)
		{
			pCh->SipDTMF.nDtmfSendPos = 0;
		}
		/* +++ end +++ */
	}
	else if (p->wCallStep == S_CALL_VOIP_CALL_ON_HOLD)
	{
		pCh->dwJustWaitCount = 1;
	}

	
}


int SipIcGetUsingCodecType(PCH_INFO pCh)
{
	int				 result = 0;
	SipChannel*		 pSipChObj = NULL;
	SynSipCallHandle hCall = NULL;
	SipCall*		 pSipCall = NULL;
	int				 nCodecType = -1;	
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();	
	/* Locate the Channel in ChMgr */
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipChObj);
	if(0!=result || NULL==pSipChObj)
	{
		wErrorCode = C_ERROR_INVALID_APPCH;
		wsprintf(szSsmErrMsg, "Not Found the Channel");	
		return -1;
	}
	
	/* Locate Active Call Object */
	result = SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nAppCh, &hCall);
	if(0!=result || NULL==hCall)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "Operation Failure");
		return -1;
	}
	pSipCall = (SipCall *)hCall;
	
	/* Get Using Codec Type(send some to recv) */
	nCodecType = pSipCall->nCurrPayload;
	if(-1 == nCodecType)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "Operation Failure");
		return -1;
	}
	
	/* Change the Payload Number to A3 Codec Type */
	if(8 == nCodecType) 		nCodecType=6;
	else if(0 == nCodecType)	nCodecType=7;
	else if(18 == nCodecType)	nCodecType=131;
	else if (3 == nCodecType)	nCodecType=49;
	else						nCodecType=-1;
	
	return nCodecType;
}

// +++Start+++ added by hunnad for get contact url from invite message, 2007.11.6
int SipIcGetContactList(PCH_INFO pCh, LPSTR szContactList, int *pSize)
{
	int					result = 0;
	SynSipCallHandle	hCall = NULL;
	SipChannel*			pSipChObj = NULL;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	/* Locate Active Call Object */
	result = SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nAppCh, &hCall);
	if(0!=result || NULL==hCall)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "Operation not supported");
		return -1;
	}
	
	/* Get Call Object's Contact List */
	if(SipCallGetContactList(hCall, szContactList, pSize) != 0)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "get contact list failure");
		return -1;
	}
	
	return 0;
}
// +++End+++ added by hunnad for get contact url from invite message, 2007.11.6

/* +++ start +++ add by jince problem:DS-13429 函数说明：获取sip消息中指定字段 */
int SipIcGetMessageToStrA(PCH_INFO pCh, LPSTR szType, LPSTR szBuffer,int *pSize)
{
	SynSipCallHandle hCall = NULL;
	SipCall         *pCall =NULL;
	int              result = 0;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();	
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	
	result = SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr,pCh->nAppCh,&hCall);
    if ( 0 != result || NULL == hCall)
    {
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "Operation not supported");
		return -1;
    }
	
	pCall = (SipCall *)hCall;
    
	if (pCall->InComInviteMsg == NULL)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "Operation not supported");
		return -1;
	}
	
	result =  CbSynSipMessageToStrA(pCall->InComInviteMsg,szType,szBuffer,pSize);
	
	return result;
}
/* +++ end +++ 2012.9.27 */

//if is callee: return remote SIP Uri; if is caller: return Local Identity
int	SipIcGetCallerId(PCH_INFO pCh, LPSTR pszPhoNum, int nGetPlace)
{
	SipChannel*			pSipChObj = NULL;
	SynSipCallHandle	hCall = NULL;
	int					result = 0;
	ESipCallDire		eDirect = e_SIP_DIRECTION_UNDEFINED;
	int					nCallerNameLen = 0;
	SipCall*			pCall = NULL;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();	
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	/* Locate the Channel in ChMgr */
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipChObj);
	if(0!=result || NULL==pSipChObj)
	{
		pszPhoNum[0] = '\0';
		wErrorCode = C_ERROR_INVALID_APPCH;
		//wsprintf(szSsmErrMsg, "Not Found the Channel");	
		return -1;
	}
	
	/* Locate Active Call Object */
	result = SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nAppCh, &hCall);
	if(0!=result || NULL==hCall)
	{
		pszPhoNum[0] = '\0';
		wErrorCode = C_ERROR_OP_FAILURE;
		//wsprintf(szSsmErrMsg, "Not Found the Call");
		return -1;
	}
	
	pCall = (SipCall*)hCall;
	
	/* Get Call Object's Direction */
	result = SipCallGetDirection(hCall, &eDirect);
	if(0!=result || e_SIP_DIRECTION_UNDEFINED==eDirect)
	{
		pszPhoNum[0] = '\0';
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "Get Direction for Call Failure");	
		return -1;
	}
	
	if(e_SIP_DIRECTION_INCOMING == eDirect)
	{
		if (nGetPlace == 2) //P-Preferred-Identity 获取主叫
		{
			SynFormatStrHeader* ppi = NULL;
			if ((pCall->InComInviteMsg != NULL)&&(CbSynSipMsgGetHeaderByName(pCall->InComInviteMsg,"P-Preferred-Identity",0,&ppi) != -1))
			{
				if(ppi != NULL && ppi->hvalue != NULL)
				{	
					wsprintf(pszPhoNum, "%s", ppi->hvalue);
					nCallerNameLen = strlen(pszPhoNum);
				}
			}
		}
		else if (nGetPlace == 3) //P-Asserted-Identity 获取主叫
		{
			SynFormatStrHeader* ppi = NULL;
			if ((pCall->InComInviteMsg != NULL)&&(CbSynSipMsgGetHeaderByName(pCall->InComInviteMsg,"P-Asserted-Identity",0,&ppi) != -1))
			{
				if(ppi != NULL && ppi->hvalue != NULL)
				{	
					wsprintf(pszPhoNum, "%s", ppi->hvalue);
					nCallerNameLen = strlen(pszPhoNum);
				}
			}
		}
		else
		{
			if('\0' != pCall->szCallerDisplayname[0])
				wsprintf(pszPhoNum, "%s <%s>", pCall->szCallerDisplayname, pCall->szCallerUri);
			else
				wsprintf(pszPhoNum, "%s", pCall->szCallerUri);

			nCallerNameLen = strlen(pszPhoNum) ;
		}	
	}
	
	return nCallerNameLen;
}

int	SipIcGetUsertoUserInfo(PCH_INFO pCh, LPSTR pszUsertoUserInfo)
{
	SipChannel*			pSipChObj = NULL;
	SynSipCallHandle	hCall = NULL;
	int					result = 0;
	ESipCallDire		eDirect = e_SIP_DIRECTION_UNDEFINED;
	int					nUTOULen = 0;
	SipCall*			pCall = NULL;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();	
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	/* Locate the Channel in ChMgr */
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipChObj);
	if(0!=result || NULL==pSipChObj)
	{
		pszUsertoUserInfo[0] = '\0';
		wErrorCode = C_ERROR_INVALID_APPCH;
		//wsprintf(szSsmErrMsg, "Not Found the Channel");	
		return -1;
	}
	
	/* Locate Active Call Object */
	result = SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nAppCh, &hCall);
	if(0!=result || NULL==hCall)
	{
		pszUsertoUserInfo[0] = '\0';
		wErrorCode = C_ERROR_OP_FAILURE;
		//wsprintf(szSsmErrMsg, "Not Found the Call");
		return -1;
	}
	
	pCall = (SipCall*)hCall;
	
	/* Get Call Object's Direction */
	result = SipCallGetDirection(hCall, &eDirect);
	if(0!=result || e_SIP_DIRECTION_UNDEFINED==eDirect)
	{
		pszUsertoUserInfo[0] = '\0';
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "Get Direction for Call Failure");	
		return -1;
	}
	
	if(e_SIP_DIRECTION_INCOMING == eDirect)
	{
		SynFormatStrHeader* ppi = NULL;
		if ((pCall->InComInviteMsg != NULL)&&(CbSynSipMsgGetHeaderByName(pCall->InComInviteMsg,"User-to-User",0,&ppi) != -1))
		{
			if(ppi != NULL && ppi->hvalue != NULL)
			{	
				wsprintf(pszUsertoUserInfo, "%s", ppi->hvalue);
				nUTOULen = strlen(pszUsertoUserInfo);
			}
		}
	
	}
	
	return nUTOULen;
}

/*add by qiweiguang for aj-142*/
int	SipIcGetCallerIdEx(PCH_INFO pCh, LPSTR pszPhoNum)
{
	SipChannel*			pSipChObj = NULL;
	SynSipCallHandle	hCall = NULL;
	int					result = 0;
	ESipCallDire		eDirect = e_SIP_DIRECTION_UNDEFINED;
	int					nCallerNameLen = 0;
	SipCall*			pCall = NULL;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();	
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	/* Locate the Channel in ChMgr */
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipChObj);
	if(0!=result || NULL==pSipChObj)
	{
		pszPhoNum[0] = '\0';
		wErrorCode = C_ERROR_INVALID_APPCH;
		//wsprintf(szSsmErrMsg, "Not Found the Channel");	
		return -1;
	}
	
	/* Locate Active Call Object */
	result = SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nAppCh, &hCall);
	if(0!=result || NULL==hCall)
	{
		pszPhoNum[0] = '\0';
		wErrorCode = C_ERROR_OP_FAILURE;
		//wsprintf(szSsmErrMsg, "Not Found the Call");
		return -1;
	}
	
	pCall = (SipCall*)hCall;
	
	/* Get Call Object's Direction */
	result = SipCallGetDirection(hCall, &eDirect);
	if(0!=result || e_SIP_DIRECTION_UNDEFINED==eDirect)
	{
		pszPhoNum[0] = '\0';
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "Get Direction for Call Failure");	
		return -1;
	}
	
	if(e_SIP_DIRECTION_INCOMING == eDirect)
	{
		if('\0' != pCall->szCallerDisplayname[0])
			wsprintf(pszPhoNum, "%s <%s>", pCall->szCallerDisplayname, pCall->szCallerUriEx);
		else
			wsprintf(pszPhoNum, "%s", pCall->szCallerUriEx);
		
		nCallerNameLen = strlen(pszPhoNum) ;
	}
	
	return nCallerNameLen;
}
/*add  end*/

/*add by xudong 2015.0102*/
int	SipIcGetRemoteUri(PCH_INFO pCh, LPSTR pszRemoteUri)
{
	SipChannel*			pSipChObj = NULL;
	SynSipCallHandle	hCall = NULL;
	int					result = 0;
	ESipCallDire		eDirect = e_SIP_DIRECTION_UNDEFINED;
	int					nRemoteUriLen = 0;
	SipCall*			pCall = NULL;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();	
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	/* Locate the Channel in ChMgr */
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipChObj);
	if(0!=result || NULL==pSipChObj)
	{
		pszRemoteUri[0] = '\0';
		wErrorCode = C_ERROR_INVALID_APPCH;
		//wsprintf(szSsmErrMsg, "Not Found the Channel");	
		return -1;
	}
	
	/* Locate Active Call Object */
	result = SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nAppCh, &hCall);
	if(0!=result || NULL==hCall)
	{
		pszRemoteUri[0] = '\0';
		wErrorCode = C_ERROR_OP_FAILURE;
		//wsprintf(szSsmErrMsg, "Not Found the Call");
		return -1;
	}
	
	pCall = (SipCall*)hCall;
	
	/* Get Call Object's Direction */
	result = SipCallGetDirection(hCall, &eDirect);
	if(0!=result || e_SIP_DIRECTION_UNDEFINED==eDirect)
	{
		pszRemoteUri[0] = '\0';
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "Get Direction for Call Failure");	
		return -1;
	}
	
	if(e_SIP_DIRECTION_INCOMING == eDirect)
	{
		wsprintf(pszRemoteUri, "%s", pCall->szRemoteUri);		
		nRemoteUriLen = strlen(pszRemoteUri) ;
	}
	
	return nRemoteUriLen;
}
/*add  end*/


/*add by ykf 2018.10.08*/
int	SipIcGetLocalPortFromRequestURI(PCH_INFO pCh)
{
	SipChannel*			pSipChObj = NULL;
	SynSipCallHandle	hCall = NULL;
	int					result = 0;
	ESipCallDire		eDirect = e_SIP_DIRECTION_UNDEFINED;
	int					nRemoteUriLen = 0;
	SipCall*			pCall = NULL;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();	
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "SipIcGetLocalPortFromRequestURI: Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	/* Locate the Channel in ChMgr */
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipChObj);
	if(0!=result || NULL==pSipChObj)
	{
		wErrorCode = C_ERROR_INVALID_APPCH;
		return -1;
	}
	
	/* Locate Active Call Object */
	result = SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nAppCh, &hCall);
	if(0!=result || NULL==hCall)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		return -1;
	}
	
	pCall = (SipCall*)hCall;
	
	return atoi(pCall->szLocalSipPort);
}
/*add  end*/



int GetCalleeInfo(PCH_INFO pCh, LPSTR pszPhoNum)
{
	SipChannel*			pSipChObj = NULL;
	SynSipCallHandle	hCall = NULL;
	int					result = 0;
	ESipCallDire		eDirect = e_SIP_DIRECTION_UNDEFINED;
	int					nPhoNumLen = 0;
	SipCall*			pCall = NULL;
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	/* Locate the Channel in ChMgr */
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipChObj);
	if(0!=result || NULL==pSipChObj)
	{
		pszPhoNum[0] = '\0';
		wErrorCode = C_ERROR_INVALID_APPCH;
		//wsprintf(szSsmErrMsg, "Not Found the Channel");	
		return -1;
	}
	
	/* Locate Active Call Object */
	result = SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nAppCh, &hCall);
	if(0!=result || NULL==hCall)
	{
		pszPhoNum[0] = '\0';
		wErrorCode = C_ERROR_OP_FAILURE;
		//wsprintf(szSsmErrMsg, "Not Found the Call");
		return -1;
	}
	pCall = (SipCall*)hCall;
	
	/* Get Call Object's Direction */
	result = SipCallGetDirection(hCall, &eDirect);
	if(0!=result || e_SIP_DIRECTION_UNDEFINED==eDirect)
	{
		pszPhoNum[0] = '\0';
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "Get Direction for Call Failure");	
		return -1;
	}
	
	if(e_SIP_DIRECTION_INCOMING == eDirect)
	{
		if('\0' != pCall->szCalleeDisplayname[0])
			wsprintf(pszPhoNum, "%s <%s>", pCall->szCalleeDisplayname, pCall->szCalleeUri);
		else
			wsprintf(pszPhoNum, "%s", pCall->szCalleeUri);
		
		nPhoNumLen= strlen(pszPhoNum);
	}
	
	return nPhoNumLen;
}

int	SipIcGetPhoNumStr(PCH_INFO pCh, LPSTR pszPhoNum)
{
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	return GetCalleeInfo(pCh, pszPhoNum);
}


int	SipIcGetPhoNumLen(PCH_INFO pCh)
{
	char szCalleeInfo[MAX_SIPIP_ADDR_LENGTH];
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	return GetCalleeInfo(pCh, szCalleeInfo);
}


// Set AutoDial State for ChkAutoDial Operator
BOOL SipCbSetAutoDialResult(int ch, WORD wDialResult, WORD wFailReason)
{
	PCH_INFO	pCh = NULL;
	PCALL_OP	pCallOp = NULL; 
	

	
	if(!ValidateAppCh(ch)) 
		return FALSE;
	
	pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];	
	
	switch(pCh->nHwChType)
	{
	case SIP_CH:
		SetAutoDialResult(pCh, wDialResult);
		if(DIAL_FAILURE == wDialResult || -1 != wFailReason)
		{
			pCallOp = pCh->pCallOp;
			pCallOp->wAutoDialFailReason = wFailReason;
		}
		else
		{
			pCallOp->wAutoDialFailReason = ATDL_NULL;
		}
		break;
		
	default:
		return FALSE;			
	}
	
	return TRUE;
}


// Stop Record Operator
BOOL SipCbStopRecAndPlayOnRemoteHangup(int ch)
{
	PCH_INFO pCh = NULL;
	

	
	if(!ValidateAppCh(ch)) 
		return FALSE;
	
	pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];	
	
	switch(pCh->nHwChType)
	{
	case SIP_CH:
		return StopRecAndPlayOnRemoteHangup(pCh);
		
	default:
		return FALSE;			
	}
	
	return TRUE;
}


// Set Forward Number for Channel @2007.07.14
int SipIcSetChForwardNum(PCH_INFO pCh, LPCSTR pszForwardUri)
{
	int			result = 0;
	SipChannel*	pSipChObj = NULL;
	BOOL	bForwardFlag = FALSE;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	/* Locate the Channel in ChMgr */
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipChObj);
	if(0!=result || NULL==pSipChObj)
	{
		wErrorCode = C_ERROR_INVALID_APPCH;
		wsprintf(szSsmErrMsg, "Not Found the Channel");	
		return -1;
	}
	if(NULL == pszForwardUri)
	{
		wErrorCode = C_ERROR_UNSUPPORTED_OP;
		wsprintf(szSsmErrMsg, "Forward Number is NULL!\n");	
		return -1;
	}
	if(pszForwardUri[0] != '\0')
		bForwardFlag = TRUE;
	else
	{
		bForwardFlag = FALSE;

	}
	
	
	/* Set Forward Number */
	result = SipChSetForward(pSipChObj, bForwardFlag, pszForwardUri);
	if(0 != result)
	{
		wErrorCode = C_ERROR_INVALID_APPCH;
		wsprintf(szSsmErrMsg, "Operator Failure");	
		return -1;
	}
	
	return 0;
}

void SipCbClearStateTimeCount(int chid)
{
	PCH_INFO pCh = NULL;
	
	if(chid < 0)
	{
		return;
	}
	
	pCh = &Board[pAppCh[chid].nBId].pCh[pAppCh[chid].nBCh];
	pCh->pCallOp->dwTimeCnt = 0L;
}

void SipCbSkipStateTimeCount(int chid)
{
	PCH_INFO pCh = NULL;
	
	if(chid < 0)
	{
		return;
	}
	
	pCh = &Board[pAppCh[chid].nBId].pCh[pAppCh[chid].nBCh];
	pCh->pCallOp->dwTimeCnt = 7501;
}


//查看对应板卡是否所有通道都UNUSABLE或IDLE
BOOL SipBoardIsIdle(int nBid)
{	
	int ch=0;

	for (ch=0; ch<Board[nBid].nMaxBoardCh; ch++)
	{
		SipChannel*	pSipCh = NULL;
		ESipChState eState = e_SIP_CHANNEL_IDLE;
		SipChMgrFindCh(g_pSipCardMgr->hChMgr, Board[nBid].pCh[ch].nAppCh, &pSipCh);
		eState = SipChGetCurrentState(pSipCh, FALSE);
		if (eState != e_SIP_CHANNEL_UNUSABLE && eState != e_SIP_CHANNEL_IDLE
			&& eState != e_SIP_CHANNEL_REGFAILED)
		{
			return FALSE;
		}
	}

	return TRUE;
}

BOOL UserNameBeUsed(LPCSTR szUserName,LPCSTR szRegSrvAddr)
{	
	SipChannel*	pSipCh = NULL; 
	ESynCardType eCarType = UNKNOWN_CARD_TYPE;
	for (int nbd=0; nbd<Cfg.nTotalBoards; nbd++)
	{
		eCarType = SIPGetBoardType(nbd);
		if (eCarType == SHN_240B_SIP || eCarType == SHN_32A_SIP)
		{
			if ((Cfg.SipCfg.IpCfg[nbd].nRegId > 0) 
				&& (strcmp(szUserName,Cfg.SipCfg.IpCfg[nbd].szRegUserName)==0) 
				&& Cfg.SipCfg.IpCfg[nbd].isUpdateRegister>= 0)
			{
				wsprintf(szSsmErrMsg,"UserName:[%s] has used by Board[%d]!\n",szUserName,nbd);
				return TRUE;
			}
		}

	}
	/* +++ start +++Add by jince problem: DS-8426 增加contact判断 */
	if (SipChMgrFindSipChByUsername(szUserName,szRegSrvAddr,&pSipCh,NULL)==0 
	/** end **/
		&& pSipCh->SipChRegInfo.nChRegId >= 0
		&& pSipCh->SipChRegInfo.isUpdateRegister)
	{
		wsprintf(szSsmErrMsg,"UserName:[%s] has used by chid=%04d!\n",szUserName,pSipCh->dwID);
		return TRUE;
	}
	
	return FALSE;
}

int SipSendOutCallOptions()
{
	SynFormatMessage*	pOptions = NULL;
	char				strFrom[MAX_SIPIP_ADDR_LENGTH] = {'\0'};
	char				strTo[MAX_SIPIP_ADDR_LENGTH] = {'\0'};
	int 				nReturn = 0;
	int 				i = 0;

	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();

	CbSynSipCommonUpdateUriScheme(Cfg.SipCfg.szSipIP, strFrom);
	CbSynSipCommonUpdateUriScheme(Cfg.SipCfg.szOutCallOptionsIP, strTo);

	nReturn = CbSynSipMsgBuildOptionsOutCall(strTo, strFrom, NULL, Cfg.SipCfg.szSipIP, Cfg.SipCfg.dwSipPortArray[0], NULL, NULL, 0, &pOptions); //option消息第一个SIP端口发就好了
	nReturn = CbSynSipMsgSendOptionsOutCall(pOptions);
	return 0;
}
//+++start+++ added by xudong for send option,2015.03.03

int SipIcSendOptions(char *pRemoteAddr, int nIPId, int nPortId, char *pName, char *pdata, int nSipTransportProtocol)
{
	SynFormatMessage*				pOptions = NULL;
	char							strFrom[MAX_SIPIP_ADDR_LENGTH] = {'\0'};
	char							strTo[MAX_SIPIP_ADDR_LENGTH] = {'\0'};
	char							szTmpFrom[MAX_SIPIP_ADDR_LENGTH] = {'\0'};
	char							szTmpTo[MAX_SIPIP_ADDR_LENGTH] = {'\0'};
	char							szLocalAddress[MAX_SIPIP_ADDR_LENGTH] = { '\0' };
	int 							nReturn = 0;
	PSendOptionInfo 				pSendOptionInfo = NULL;
	char*							pLocalSipUsedEthIp = NULL;
	unsigned long					ulLocalSipUsedEthPort = 0;				
									
	if (CbIsIPv6(pRemoteAddr))
	{
		strncpy(szLocalAddress, Cfg.SipCfg.szSipIPV6Array[nIPId], MAX_SIPIP_ADDR_LENGTH);
		pLocalSipUsedEthIp = Cfg.SipCfg.szSipIPV6Array[nIPId];
	}
	else
	{
		if(1 == Cfg.SipCfg.nEnableNatArray[nIPId] && Cfg.SipCfg.szMapIPArray[nIPId] != '\0')
		{
			strncpy(szLocalAddress, Cfg.SipCfg.szMapIPArray[nIPId], MAX_SIPIP_ADDR_LENGTH);
		}
		else
		{
			strncpy(szLocalAddress, Cfg.SipCfg.szSipIPArray[nIPId], MAX_SIPIP_ADDR_LENGTH);
		}
		pLocalSipUsedEthIp = Cfg.SipCfg.szSipIPArray[nIPId];
	}		
	if (nSipTransportProtocol == 2)
	{
		ulLocalSipUsedEthPort = Cfg.SipCfg.dwSipTlsPort;
	}
	else
	{
		ulLocalSipUsedEthPort = Cfg.SipCfg.dwSipPortArray[nPortId];
	}

	sprintf(szTmpFrom, "heartbeat@%s", szLocalAddress);
	sprintf(szTmpTo,"heartbeat@%s",pRemoteAddr);
	
	CbSynSipCommonUpdateUriScheme(szTmpFrom, strFrom);
	CbSynSipCommonUpdateUriScheme(szTmpTo, strTo);

	nReturn = CbSynSipMsgBuildOptionsOutCall(strTo, strFrom, szLocalAddress, pLocalSipUsedEthIp, ulLocalSipUsedEthPort, pName, pdata, nSipTransportProtocol, &pOptions);
	nReturn = CbSynSipMsgSendOptionsOutCall(pOptions);
	if(g_vSendOptionInfo.size())
	{
        vector<PSendOptionInfo>::iterator iter;
		for (iter = g_vSendOptionInfo.begin();iter != g_vSendOptionInfo.end(); iter++)
		{
			if (!strcmp((*iter)->szRemoteAddr, pRemoteAddr))
			{
				(*iter)->nFlag = 0;
				return 0;
			}
		}
		if(iter == g_vSendOptionInfo.end())
		{
			pSendOptionInfo = new SendOptionInfo;
			if (pSendOptionInfo == NULL)
			{
				wsprintf(szSsmErrMsg,"New space failed!\n");
				return -1;
			}
			strcpy(pSendOptionInfo->szRemoteAddr,pRemoteAddr);
			pSendOptionInfo->nRemoteStatus = 0;
			pSendOptionInfo->nFlag = 0;
			g_vSendOptionInfo.push_back(pSendOptionInfo);	
		}
	}
	else
	{
		pSendOptionInfo = new SendOptionInfo;
		if (pSendOptionInfo == NULL)
		{
			wsprintf(szSsmErrMsg,"New space failed!\n");
			return -1;
		}
		strcpy(pSendOptionInfo->szRemoteAddr,pRemoteAddr);
		pSendOptionInfo->nRemoteStatus = 0;
		pSendOptionInfo->nFlag = 0;
		g_vSendOptionInfo.push_back(pSendOptionInfo);	
	}
	return 0;

}
int SipIcGetRemoteStatusByOptions(char *pRemoteAddr)
{
	int nResult = -1;
	if(g_vSendOptionInfo.size())
	{
        vector<PSendOptionInfo>::iterator iter;
		for (iter = g_vSendOptionInfo.begin();iter != g_vSendOptionInfo.end(); iter++)
		{
			if (!strcmp((*iter)->szRemoteAddr, pRemoteAddr))
			{
				nResult = (*iter)->nRemoteStatus;
				if(nResult)
				{
					(*iter)->nFlag = 1;
					(*iter)->nRemoteStatus = 0;
				}
				return nResult;
			}
		}
	}
	return nResult;
}
int SipIcFreeOptionsInfo()
{
	PSendOptionInfo pReleaseOptionInfo = NULL;
	if(g_vSendOptionInfo.size())
	{
        vector<PSendOptionInfo>::iterator iter;
		for (iter = g_vSendOptionInfo.begin();iter != g_vSendOptionInfo.end(); iter++)
		{
			pReleaseOptionInfo = *iter;
			delete pReleaseOptionInfo;
		}
		g_vSendOptionInfo.clear();
	}
	return 0;
}

//+++ end +++ added by xudong for send option,2015.03.03

//+++start+++ added by xudong for sip truck,2013.03.13
int SipIcRegisterIgnoreBId(BOOL bOnlyAddAuth, LPCSTR szRegSrvAddr, LPCSTR szOutBoundAddr, LPCSTR szUserName, LPCSTR szAuthUserName, LPCSTR szPasswd, LPCSTR szRealm, int nExpires, BOOL bImsNet, int nIPId, int nPortId, int nSipTransportProtocol, int siptrunkIndex)
{
	int							nBId;
    int     					nRegId = -1;    //注册的id号
	char						szLocalIdentity[MAX_SIPIP_ADDR_LENGTH];
	char						szContact[MAX_SIPIP_ADDR_LENGTH];
	char* 						pNatAddr = NULL;
	DWORD 						dwNatPort = 0;
	int							nIntranet = 1;//是否在同一个网段
	unsigned long 				ulLocalSipUsedEthPort = -1;  //本地 SIP 端口号， 用于发送消息时找 socket
	char *						pLocalSipUsedEthIp = NULL;	//本地网卡IP，用于发送消息时找 socket
	PRegisterSipInfo 			pRegisterSipInfo = NULL;
	PRegisterSipInfo 			pRegisterSipInfotmp = NULL;
	PRegisterSipInfo 			pReleaseRegInfo = NULL;
	
	map<int,PRegisterSipInfo>::iterator iter;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	if (nExpires != 0 || (nExpires == 0 && Cfg.SipCfg.nSipWorkMode == 1))//状态代理模式支持代发取消注册消息，联正达
	{
		if (g_mpRegisterSipInfo.size() && nExpires == 0)
		{
			for (iter = g_mpRegisterSipInfo.begin();iter != g_mpRegisterSipInfo.end(); iter++)
			{
				pRegisterSipInfotmp = (PRegisterSipInfo)iter->second;
				if (!strcmp(pRegisterSipInfotmp->szRegUserName, szUserName))
				{
					pRegisterSipInfo = (PRegisterSipInfo)iter->second;
					// 删除协议栈中内存
                    if (CbSynSipStackReleaseRegObjByRID(pRegisterSipInfo->nRegisterID) != 0)
                    {
						//失败可能是被协议栈的资源管理线程给超时释放掉的SipRegReleaseTerminated
                        printf("SynSipStackReleaseRegObjByRID(%d) failed,regUsername=%s! line %d\n",pRegisterSipInfo->nRegisterID,pRegisterSipInfo->szRegUserName, __LINE__);
                    }
                    // 在协议栈成功删除后删除vector中节点及释放内存
                    //g_vRegisterSipInfo.erase(iter);
                    delete pRegisterSipInfo;
					pRegisterSipInfo = NULL;
					g_mpRegisterSipInfo.erase(iter);
					
					break;
				}
			}
		}

		if(pRegisterSipInfo == NULL)
		{
			pRegisterSipInfo = new RegisterSipInfo;
			if (pRegisterSipInfo == NULL)
			{
				wsprintf(szSsmErrMsg,"New space failed!\n");
				return -1;
			}
			memset(pRegisterSipInfo,0,sizeof(RegisterSipInfo));
		}
	}
	else
	{
        // 要取消注册，则需要原有的注册列表中存在
		if(g_mpRegisterSipInfo.size())
		{
            //vector<PRegisterSipInfo>::iterator iter;
            // 在这个循环中，找到对应的username和seraddr之后，
			for (iter = g_mpRegisterSipInfo.begin();iter != g_mpRegisterSipInfo.end(); /*iter++*/)
			{
				pRegisterSipInfotmp = (PRegisterSipInfo)iter->second;
                /* +++ start +++ modify by zhanghaihua for GS1130-10 */
                if (!strcmp(pRegisterSipInfotmp->szRegUserName, szUserName)
					&& (!bImsNet || (bImsNet && !strcmp(pRegisterSipInfotmp->szAuthName, szAuthUserName)))
					&& !strcmp(pRegisterSipInfotmp->szRegServerAddress,szRegSrvAddr))
                {
                    // 根据网关流程，在修改ip地址和修改账户的时候，会执行取消注册操作
                    // 同时，一个网关上有且只有一个有效的服务器ip存在
                    // 因此用户名也不会存在重复的情况
                    pReleaseRegInfo = (PRegisterSipInfo)iter->second;
                    //如果之前这个账号是注册失败的,而且已经收到取消注册的消息，说明这个账户不需要了，释放掉
                    if (!pReleaseRegInfo->isUpdateRegister && pReleaseRegInfo->nRegisterID > 0)
                    {
                        // 删除协议栈中内存
                        if (CbSynSipStackReleaseRegObjByRID(pReleaseRegInfo->nRegisterID) != 0)
                        {
                            printf("SynSipStackReleaseRegObjByRID(%d) failed,regUsername=%s! line %d\n",pReleaseRegInfo->nRegisterID,pReleaseRegInfo->szRegUserName, __LINE__);
							iter++;
                        }
                        else
                        {
                            // 在协议栈成功删除后删除vector中节点及释放内存
                            //g_vRegisterSipInfo.erase(iter);
                            //iter--;
                            delete pReleaseRegInfo;
							g_mpRegisterSipInfo.erase(iter++);
                        }
                    }
                    else
                    {
                        pRegisterSipInfo = (PRegisterSipInfo)iter->second;
						iter++;
                    }
                }
				else
				{
					iter++;
				}
                /* +++ end +++ 2014.05.08 */
            }
        }

        // 找到对应注册成功的节点，设置取消注册标志
		if (pRegisterSipInfo != NULL)
		{
			pRegisterSipInfo->bUnRegistering = TRUE;
		}
		else
		{
            // 还没有注册，不能进行取消注册的操作
            // 没有注册或者注册失败都会走入该流程
			wsprintf(szSsmErrMsg,"Sip has not registered and set Expires=0 !\n");
			return -1;
		}
	}
	//如果对应板卡上有通道处于非 IDLE 和 UNUSABLE 状态，则拒绝本操作
/*	for (nBId = 0; nBId < Cfg.nTotalBoards; nBId++)
	{
		if(SIPGetBoardType(nBId) != UNKNOWN_CARD_TYPE)
		{
			if (!SipBoardIsIdle(nBId))
			{
				wsprintf(szSsmErrMsg,"All Channel of This Board[%d] is using ,can't register or unregister !\n",nBId);
				return -1;
			}
		}
	}
*/	
	if(nExpires != 0 && nExpires != -1)
	{
		/* +++ start +++ modify by jince problem:Q5321-12 */
		if(nExpires < 10)
			nExpires = 10;
		/* +++ end +++ 2012.12.10 */
		else if(nExpires > 3600)
			nExpires = 3600;
	}
	/*
	for (nBId = 0; nBId < Cfg.nTotalBoards; nBId++)
	{
		if(SIPGetBoardType(nBId) != UNKNOWN_CARD_TYPE)
		{
			SipChMgrSetChannelsState(nBId, e_SIP_CHANNEL_REGING);
		}
	}	
	*/


	if (CbIsIPv6(szRegSrvAddr))
	{
		pLocalSipUsedEthIp = pNatAddr = Cfg.SipCfg.szSipIPV6Array[nIPId];
	}
	else
	{
		nIntranet = JudgeStunIntranet((LPSTR)szRegSrvAddr, Cfg.SipCfg.szSipIPArray[nIPId], Cfg.SipCfg.szSubnetArray[nIPId]); 
		if(1 == Cfg.SipCfg.nEnableNatArray[nIPId] && Cfg.SipCfg.szMapIPArray[nIPId] != '\0' && (1 == Cfg.SipCfg.nAlwaysMapAddr || 0 == nIntranet))
		{
			pNatAddr = Cfg.SipCfg.szMapIPArray[nIPId];
		}
		else
		{
			pNatAddr = Cfg.SipCfg.szSipIPArray[nIPId];
		}
		pLocalSipUsedEthIp = Cfg.SipCfg.szSipIPArray[nIPId];
	}
	
	if (nSipTransportProtocol == 2)
	{
		ulLocalSipUsedEthPort = dwNatPort = Cfg.SipCfg.dwSipTlsPort;
	}
	else
	{
		ulLocalSipUsedEthPort = dwNatPort = Cfg.SipCfg.dwSipPortArray[nPortId];
	}

	/*+++start added by ym for DS-43236 2016/01/05*/
	if (Cfg.SipCfg.nIsUsedRport != 0 && CbSynSipLearnedAddrByRport(pLocalSipUsedEthIp, ulLocalSipUsedEthPort) != 0)
	{//rport 功能
		dwNatPort = CbSynSipGetLearnedPort(pLocalSipUsedEthIp, ulLocalSipUsedEthPort);
		CbSynSipGetLearnedAddr(pLocalSipUsedEthIp, ulLocalSipUsedEthPort, Cfg.SipCfg.szLearnedIp, MAX_SIPIP_ADDR_LENGTH);
		pNatAddr = Cfg.SipCfg.szLearnedIp;
	}
	/*+++end added by ym for DS-43236 2016/01/05*/


	//szRegSrvAddr上层已经封装好了
	sprintf(szLocalIdentity, "\"%s\"<sip:%s@%s>",szUserName, szUserName, szRegSrvAddr);

	if (CbIsIPv6(pNatAddr))
	{
		if(nSipTransportProtocol == 0)
			sprintf(szContact, "<sip:%s@[%s]:%d>", szUserName, pNatAddr, dwNatPort);
		else if (nSipTransportProtocol == 1)
			sprintf(szContact, "<sip:%s@[%s]:%d;transport=TCP>", szUserName, pNatAddr, dwNatPort);
		else
			sprintf(szContact, "<sip:%s@[%s]:%d;transport=TLS>", szUserName, pNatAddr, dwNatPort);
	}
	else
	{
		if(nSipTransportProtocol == 0)
			sprintf(szContact, "<sip:%s@%s:%d>", szUserName, pNatAddr, dwNatPort);
		else if (nSipTransportProtocol == 1)
			sprintf(szContact, "<sip:%s@%s:%d;transport=TCP>", szUserName, pNatAddr, dwNatPort);
		else
			sprintf(szContact, "<sip:%s@%s:%d;transport=TLS>", szUserName, pNatAddr, dwNatPort);
	}

	Cfg.SipCfg.bIms = bImsNet;
	CbSynSipSetImsNetwork(bImsNet, siptrunkIndex);
    //只认证不注册
	if (bOnlyAddAuth)
	{
		/*
		if('\0' != szSipDisplayname[0])
		{
			sprintf(Cfg.SipCfg.IpCfg[i].szLocalIdentity, "\"%s\"<sip:%s@%s>",	\
				szSipDisplayname, Cfg.SipCfg.IpCfg[i].szRegUserName, Cfg.SipCfg.IpCfg[i].szRegServerAddress);
		}
		else
		{
			sprintf(Cfg.SipCfg.IpCfg[i].szLocalIdentity, "sip:%s@%s", Cfg.SipCfg.IpCfg[i].szRegUserName, Cfg.SipCfg.IpCfg[i].szRegServerAddress);
		}
		*/
		int i;
		for(i=0; i<Cfg.nTotalBoards; i++)
		{
			if(SIPGetBoardType(i) == UNKNOWN_CARD_TYPE)
			{
				continue;
			}
			strcpy(Cfg.SipCfg.IpCfg[i].szRegUserName, szUserName);
			strcpy(Cfg.SipCfg.IpCfg[i].szRegPasswd, szPasswd);
			strcpy(Cfg.SipCfg.IpCfg[i].szRegReal, szRealm);
			strcpy(Cfg.SipCfg.IpCfg[i].szRegServerAddress, szRegSrvAddr);
			if(szAuthUserName != NULL)
			{
				strcpy(Cfg.SipCfg.IpCfg[i].szRegAuthUserName, szAuthUserName);
			}
			if (bImsNet)
			{
				strcpy(Cfg.SipCfg.IpCfg[i].szRegOutBoundProxyAddr, szOutBoundAddr);
			}
			Cfg.SipCfg.IpCfg[i].nRegExpires = nExpires;

			if (CbSynSipStackAuthorizationMake(i, szUserName, szAuthUserName, szPasswd, szRegSrvAddr,szLocalIdentity, nExpires))
			{
				CbSipLogEx(ERR, "LC: sip AuthorizationMake ERROR\n");
                /* +++ start +++ modify by zhanghaihua for GS1130-10 */
                // 此处赋值为-1，后面整个循环结束之后又将此变量赋值为0，因此没有意义
                // nRegId =  -1;
                /* +++ end +++ 2014.05.08 */
				continue;
			}
		}
		
		nRegId = 0;

        /* +++ start +++ add by zhanghaihua for GS1130-10 */
        /* 该段代码中流程else之后直接return了，
        因此当nExpires非0时申请的内存没有加入vector，
        因此需要判断nExpires和对应pRegisterSipInfo是否为空，释放内存*/
        if ((nExpires != 0) && (NULL != pRegisterSipInfo))
        {
            delete pRegisterSipInfo;
        }
        /* +++ end +++ 2014.05.08 */
    }
	else
	{
        /* +++ start +++ modify by zhanghaihua for GS1130-10 */
        //vector<PRegisterSipInfo>::iterator iter;
        PRegisterSipInfo pRegInfo;

		int nOutBoundAddrLen = strlen(szOutBoundAddr);
		CbSynSipStackRegisterMake(-1, szUserName, szAuthUserName, szPasswd, szRealm, szLocalIdentity,
			szRegSrvAddr, szContact, (nOutBoundAddrLen > 0) ? szOutBoundAddr : NULL, nExpires, 
			Cfg.SipCfg.nRegExpiresoffset, &nRegId, nSipTransportProtocol, pLocalSipUsedEthIp, ulLocalSipUsedEthPort);

		pRegisterSipInfo->nRegExpires = nExpires;
		if (nExpires != 0 || (nExpires == 0 && Cfg.SipCfg.nSipWorkMode == 1))
		{
            // 当操作失败时，如果执行多次操作，会导致错误
            // 因此需要对返回的regid进行判断
            if (0 >= nRegId)
            {
                delete pRegisterSipInfo;
                return nRegId;
            }

            // 查找在当前vector中是否已经包含了相同username和地址的
            // 如果存在，则沿用之前的，将第一步申请的内存释放
             for(iter = g_mpRegisterSipInfo.begin(); iter != g_mpRegisterSipInfo.end(); iter++)
            {
            	pRegisterSipInfotmp = (PRegisterSipInfo)iter->second;
				if((lstrcmpi(pRegisterSipInfotmp->szRegUserName,szUserName) == 0)
					&& (lstrcmpi(pRegisterSipInfotmp->szRegServerAddress,szRegSrvAddr) == 0)
					&& (!bImsNet  || (bImsNet && (lstrcmpi(pRegisterSipInfotmp->szOutBoundAddr,szOutBoundAddr) == 0)))
					&& (!bImsNet  || (bImsNet && (lstrcmpi(pRegisterSipInfotmp->szAuthName,szAuthUserName) == 0)))
					)
                {
                    // 相同用户名和addr时，注册返回的regid一般为同一个
                    if (nRegId != pRegisterSipInfotmp->nRegisterID)
                    {
                        // 删除协议栈中内存
                        if (0 != CbSynSipStackReleaseRegObjByRID(pRegisterSipInfotmp->nRegisterID))
                        {
                            printf("SynSipStackReleaseRegObjByRID(%d) failed,regUsername=%s! at line %d\n", 
                                pRegisterSipInfotmp->nRegisterID, pRegisterSipInfotmp->szRegUserName, __LINE__);
                        }
                        pRegisterSipInfotmp->nRegisterID = nRegId;
                    }
					delete pRegisterSipInfotmp;
					g_mpRegisterSipInfo.erase(iter);
					break;
                    //return nRegId;
                }
            }

			pRegisterSipInfo->nRegisterID = nRegId;
			pRegisterSipInfo->nRetryRegCount = 0;
			pRegisterSipInfo->isUpdateRegister = FALSE;
			pRegisterSipInfo->bUnRegistering = FALSE;
			pRegisterSipInfo->pLocalSipUsedEthIp = pLocalSipUsedEthIp;
			pRegisterSipInfo->ulLocalSipUsedEthPort = ulLocalSipUsedEthPort;
			strcpy(pRegisterSipInfo->szRegUserName,szUserName);
			if(szAuthUserName != NULL)
			{
				strcpy(pRegisterSipInfo->szAuthName,szAuthUserName);
			}
			if (bImsNet)
			{
				strcpy(pRegisterSipInfo->szOutBoundAddr,szOutBoundAddr);
			}
			else
			{//没有初始化导致，出现 szOutBoundAddr 内有未知数据的情况
				memset(pRegisterSipInfo->szOutBoundAddr, 0, sizeof(pRegisterSipInfo->szOutBoundAddr));
			}
			strcpy(pRegisterSipInfo->szRegPasswd,szPasswd);
			strcpy(pRegisterSipInfo->szRegReal,szRealm);
			strcpy(pRegisterSipInfo->szRegServerAddress,szRegSrvAddr);
			strcpy(pRegisterSipInfo->szLocalIdentity,szLocalIdentity);
			strcpy(pRegisterSipInfo->szContact, szContact);
			pRegisterSipInfo->nSipTransportProtocol = nSipTransportProtocol;
			//g_vRegisterSipInfo.push_back(pRegisterSipInfo);
			g_mpRegisterSipInfo.insert(pair<int,PRegisterSipInfo>(nRegId,pRegisterSipInfo));
		}
        /* +++ end +++ 2014.05.08 */
	}

	return nRegId;
}
//+++ end +++ added by xudong for sip truck,2013.03.13

int SipIcSendAbrogateRegIgnoreBId(BOOL bOnlyAddAuth, LPCSTR szRegSrvAddr, LPCSTR szOutBoundAddr, LPCSTR szUserName, LPCSTR szCallID, LPCSTR szFromTag, LPCSTR szAuthUserName, LPCSTR szPasswd, LPCSTR szRealm, int nExpires, BOOL bImsNet, int nIPId, int nSipTransportProtocol,int siptrunkIndex)
{
	int							nBId;
    int     					nRegId = -1;    //注册的id号
	char						szLocalIdentity[MAX_SIPIP_ADDR_LENGTH];
	char						szContact[MAX_SIPIP_ADDR_LENGTH];
	char* 						pNatAddr = NULL;
	DWORD 						dwNatPort = 0;
	int							nIntranet = 1;//是否在同一个网段
	unsigned long 				ulLocalSipUsedEthPort = -1;  //本地 SIP 端口号， 用于发送消息时找 socket
	char *						pLocalSipUsedEthIp = NULL;	//本地网卡IP，用于发送消息时找 socket
	PRegisterSipInfo 			pRegisterSipInfo = NULL;
	PRegisterSipInfo 			pReleaseRegInfo = NULL;
	
	//vector<PRegisterSipInfo>::iterator iter;
	map<int,PRegisterSipInfo>::iterator iter;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	if (nExpires != 0 || (nExpires == 0 && Cfg.SipCfg.nSipWorkMode == 1))//状态代理模式支持代发取消注册消息，联正达
	{
		if (g_mpRegisterSipInfo.size() && nExpires == 0)
		{
			for (iter = g_mpRegisterSipInfo.begin();iter != g_mpRegisterSipInfo.end(); iter++)
			{
				if (!strcmp(iter->second->szRegUserName, szUserName))
				{
					pRegisterSipInfo = (PRegisterSipInfo)iter->second;
					// 删除协议栈中内存
                    if (CbSynSipStackReleaseRegObjByRID(pRegisterSipInfo->nRegisterID) != 0)
                    {
						//失败可能是被协议栈的资源管理线程给超时释放掉的SipRegReleaseTerminated
                        printf("SynSipStackReleaseRegObjByRID(%d) failed,regUsername=%s! line %d\n",pRegisterSipInfo->nRegisterID,pRegisterSipInfo->szRegUserName, __LINE__);
                    }
                    // 在协议栈成功删除后删除vector中节点及释放内存
                    //g_vRegisterSipInfo.erase(iter);
                    delete pRegisterSipInfo;
					g_mpRegisterSipInfo.erase(iter);
					pRegisterSipInfo = NULL;
					
					break;
				}
			}
		}

		if(pRegisterSipInfo == NULL)
		{
			pRegisterSipInfo = new RegisterSipInfo;
			if (pRegisterSipInfo == NULL)
			{
				wsprintf(szSsmErrMsg,"New space failed!\n");
				return -1;
			}
		}
	}
	else
	{
        // 要取消注册，则需要原有的注册列表中存在
		if(g_mpRegisterSipInfo.size())
		{
            //vector<PRegisterSipInfo>::iterator iter;
            // 在这个循环中，找到对应的username和seraddr之后，
			for (iter = g_mpRegisterSipInfo.begin();iter != g_mpRegisterSipInfo.end(); /*iter++*/)
			{
                /* +++ start +++ modify by zhanghaihua for GS1130-10 */
                if (!strcmp(iter->second->szRegUserName, szUserName)
					&& (!bImsNet || (bImsNet && !strcmp(iter->second->szAuthName, szAuthUserName)))
					&& !strcmp(iter->second->szRegServerAddress,szRegSrvAddr))
                {
                    // 根据网关流程，在修改ip地址和修改账户的时候，会执行取消注册操作
                    // 同时，一个网关上有且只有一个有效的服务器ip存在
                    // 因此用户名也不会存在重复的情况
                    pReleaseRegInfo = (PRegisterSipInfo)iter->second;
                    //如果之前这个账号是注册失败的,而且已经收到取消注册的消息，说明这个账户不需要了，释放掉
                    if (!pReleaseRegInfo->isUpdateRegister && pReleaseRegInfo->nRegisterID > 0)
                    {
                        // 删除协议栈中内存
                        if (CbSynSipStackReleaseRegObjByRID(pReleaseRegInfo->nRegisterID) != 0)
                        {
                            printf("SynSipStackReleaseRegObjByRID(%d) failed,regUsername=%s! line %d\n",pReleaseRegInfo->nRegisterID,pReleaseRegInfo->szRegUserName, __LINE__);
							iter++;
                        }
                        else
                        {
                            // 在协议栈成功删除后删除vector中节点及释放内存
                            //iter--;
                            delete pReleaseRegInfo;
							g_mpRegisterSipInfo.erase(iter++);
                        }
                    }
                    else
                    {
                        pRegisterSipInfo = (PRegisterSipInfo)iter->second;
						iter++;
                    }
                }
				else
				{
					iter++;
				}
                /* +++ end +++ 2014.05.08 */
            }
        }

        // 找到对应注册成功的节点，设置取消注册标志
		if (pRegisterSipInfo != NULL)
		{
			pRegisterSipInfo->bUnRegistering = TRUE;
		}
		else
		{
            // 还没有注册，不能进行取消注册的操作
            // 没有注册或者注册失败都会走入该流程
			wsprintf(szSsmErrMsg,"Sip has not registered and set Expires=0 !\n");
			return -1;
		}
	}
	//如果对应板卡上有通道处于非 IDLE 和 UNUSABLE 状态，则拒绝本操作
/*	for (nBId = 0; nBId < Cfg.nTotalBoards; nBId++)
	{
		if(SIPGetBoardType(nBId) != UNKNOWN_CARD_TYPE)
		{
			if (!SipBoardIsIdle(nBId))
			{
				wsprintf(szSsmErrMsg,"All Channel of This Board[%d] is using ,can't register or unregister !\n",nBId);
				return -1;
			}
		}
	}
*/	
	if(nExpires != 0 && nExpires != -1)
	{
		/* +++ start +++ modify by jince problem:Q5321-12 */
		if(nExpires < 10)
			nExpires = 10;
		/* +++ end +++ 2012.12.10 */
		else if(nExpires > 3600)
			nExpires = 3600;
	}
	/*
	for (nBId = 0; nBId < Cfg.nTotalBoards; nBId++)
	{
		if(SIPGetBoardType(nBId) != UNKNOWN_CARD_TYPE)
		{
			SipChMgrSetChannelsState(nBId, e_SIP_CHANNEL_REGING);
		}
	}	
	*/

	if (CbIsIPv6(szRegSrvAddr))
	{
		pLocalSipUsedEthIp = pNatAddr = Cfg.SipCfg.szSipIPV6Array[nIPId];
	}
	else
	{
		nIntranet = JudgeStunIntranet((LPSTR)szRegSrvAddr, Cfg.SipCfg.szSipIPArray[nIPId], Cfg.SipCfg.szSubnetArray[nIPId]); 
		if(1 == Cfg.SipCfg.nEnableNatArray[nIPId] && Cfg.SipCfg.szMapIPArray[nIPId] != '\0' && (1 == Cfg.SipCfg.nAlwaysMapAddr || 0 == nIntranet))
		{
			pNatAddr = Cfg.SipCfg.szMapIPArray[nIPId];
		}
		else
		{
			pNatAddr = Cfg.SipCfg.szSipIPArray[nIPId];
		}
		pLocalSipUsedEthIp = Cfg.SipCfg.szSipIPArray[nIPId];
	}
	
	if (nSipTransportProtocol == 2)
	{
		ulLocalSipUsedEthPort = dwNatPort = Cfg.SipCfg.dwSipTlsPort;
	}
	else
	{
		ulLocalSipUsedEthPort = dwNatPort = Cfg.SipCfg.dwSipPortArray[nIPId];
	}

	/*+++start added by ym for DS-43236 2016/01/05*/
	if (Cfg.SipCfg.nIsUsedRport != 0 && CbSynSipLearnedAddrByRport(pLocalSipUsedEthIp, ulLocalSipUsedEthPort) != 0)
	{//rport 功能
		dwNatPort = CbSynSipGetLearnedPort(pLocalSipUsedEthIp, ulLocalSipUsedEthPort);
		CbSynSipGetLearnedAddr(pLocalSipUsedEthIp, ulLocalSipUsedEthPort, Cfg.SipCfg.szLearnedIp, MAX_SIPIP_ADDR_LENGTH);
		pNatAddr = Cfg.SipCfg.szLearnedIp;
	}
	/*+++end added by ym for DS-43236 2016/01/05*/

	//szRegSrvAddr上层已经封装好了
	sprintf(szLocalIdentity, "\"%s\"<sip:%s@%s>",szUserName, szUserName, szRegSrvAddr);

	if (CbIsIPv6(pNatAddr))
	{
		if(nSipTransportProtocol == 0)
			sprintf(szContact, "<sip:%s@[%s]:%d>", szUserName, pNatAddr, dwNatPort);
		else if (nSipTransportProtocol == 1)
			sprintf(szContact, "<sip:%s@[%s]:%d;transport=TCP>", szUserName, pNatAddr, dwNatPort);
		else
			sprintf(szContact, "<sip:%s@[%s]:%d;transport=TLS>", szUserName, pNatAddr, dwNatPort);
	}
	else
	{
		if(nSipTransportProtocol == 0)
			sprintf(szContact, "<sip:%s@%s:%d>", szUserName, pNatAddr, dwNatPort);
		else if (nSipTransportProtocol == 1)
			sprintf(szContact, "<sip:%s@%s:%d;transport=TCP>", szUserName, pNatAddr, dwNatPort);
		else
			sprintf(szContact, "<sip:%s@%s:%d;transport=TLS>", szUserName, pNatAddr, dwNatPort);
	}

	Cfg.SipCfg.bIms = bImsNet;
	CbSynSipSetImsNetwork(bImsNet, siptrunkIndex);
    //只认证不注册
	if (bOnlyAddAuth)
	{
		/*
		if('\0' != szSipDisplayname[0])
		{
			sprintf(Cfg.SipCfg.IpCfg[i].szLocalIdentity, "\"%s\"<sip:%s@%s>",	\
				szSipDisplayname, Cfg.SipCfg.IpCfg[i].szRegUserName, Cfg.SipCfg.IpCfg[i].szRegServerAddress);
		}
		else
		{
			sprintf(Cfg.SipCfg.IpCfg[i].szLocalIdentity, "sip:%s@%s", Cfg.SipCfg.IpCfg[i].szRegUserName, Cfg.SipCfg.IpCfg[i].szRegServerAddress);
		}
		*/
		int i;
		for(i=0; i<Cfg.nTotalBoards; i++)
		{
			if(SIPGetBoardType(i) == UNKNOWN_CARD_TYPE)
			{
				continue;
			}
			strcpy(Cfg.SipCfg.IpCfg[i].szRegUserName, szUserName);
			strcpy(Cfg.SipCfg.IpCfg[i].szRegPasswd, szPasswd);
			strcpy(Cfg.SipCfg.IpCfg[i].szRegReal, szRealm);
			strcpy(Cfg.SipCfg.IpCfg[i].szRegServerAddress, szRegSrvAddr);
			if(szAuthUserName != NULL)
			{
				strcpy(Cfg.SipCfg.IpCfg[i].szRegAuthUserName, szAuthUserName);
			}
			if (bImsNet)
			{
				strcpy(Cfg.SipCfg.IpCfg[i].szRegOutBoundProxyAddr, szOutBoundAddr);
			}
			Cfg.SipCfg.IpCfg[i].nRegExpires = nExpires;

			if (CbSynSipStackAuthorizationMake(i, szUserName, szAuthUserName, szPasswd, szRegSrvAddr,szLocalIdentity, nExpires))
			{
				CbSipLogEx(ERR, "LC: sip AuthorizationMake ERROR\n");
                /* +++ start +++ modify by zhanghaihua for GS1130-10 */
                // 此处赋值为-1，后面整个循环结束之后又将此变量赋值为0，因此没有意义
                // nRegId =  -1;
                /* +++ end +++ 2014.05.08 */
				continue;
			}
		}
		
		nRegId = 0;

        /* +++ start +++ add by zhanghaihua for GS1130-10 */
        /* 该段代码中流程else之后直接return了，
        因此当nExpires非0时申请的内存没有加入vector，
        因此需要判断nExpires和对应pRegisterSipInfo是否为空，释放内存*/
        if ((nExpires != 0) && (NULL != pRegisterSipInfo))
        {
            delete pRegisterSipInfo;
        }
        /* +++ end +++ 2014.05.08 */
    }
	else
	{
        /* +++ start +++ modify by zhanghaihua for GS1130-10 */
        //vector<PRegisterSipInfo>::iterator iter;
        PRegisterSipInfo pRegInfo;

		CbSynSipStackSendAbrogateRegMake(-1, szUserName, szCallID, szFromTag, szAuthUserName, szPasswd, szRealm, szLocalIdentity,
			szRegSrvAddr, szContact, Cfg.SipCfg.bIms ? szOutBoundAddr : NULL, nExpires, Cfg.SipCfg.nRegExpiresoffset, &nRegId, nSipTransportProtocol, pLocalSipUsedEthIp, ulLocalSipUsedEthPort);

		pRegisterSipInfo->nRegExpires = nExpires;
		if (nExpires != 0 || (nExpires == 0 && Cfg.SipCfg.nSipWorkMode == 1))
		{
            // 当操作失败时，如果执行多次操作，会导致错误
            // 因此需要对返回的regid进行判断
            if (0 >= nRegId)
            {
                delete pRegisterSipInfo;
                return nRegId;
            }

            // 查找在当前vector中是否已经包含了相同username和地址的
            // 如果存在，则沿用之前的，将第一步申请的内存释放
            for(iter = g_mpRegisterSipInfo.begin(); iter != g_mpRegisterSipInfo.end(); iter++)
            {
				if((lstrcmpi(iter->second->szRegUserName,szUserName) == 0)
					&& (lstrcmpi(iter->second->szRegServerAddress,szRegSrvAddr) == 0)
					&& (!bImsNet  || (bImsNet && (lstrcmpi(iter->second->szOutBoundAddr,szOutBoundAddr) == 0)))
					&& (!bImsNet  || (bImsNet && (lstrcmpi(iter->second->szAuthName,szAuthUserName) == 0)))
					)
                {
                    delete pRegisterSipInfo;
                    pRegisterSipInfo = (PRegisterSipInfo)iter->second;
                    // 相同用户名和addr时，注册返回的regid一般为同一个
                    if (nRegId != pRegisterSipInfo->nRegisterID)
                    {
                        // 删除协议栈中内存
                        if (0 != CbSynSipStackReleaseRegObjByRID(pRegisterSipInfo->nRegisterID))
                        {
                            printf("SynSipStackReleaseRegObjByRID(%d) failed,regUsername=%s! at line %d\n", 
                                pRegisterSipInfo->nRegisterID, pRegisterSipInfo->szRegUserName, __LINE__);
                        }
                        pRegisterSipInfo->nRegisterID = nRegId;
                    }

                    pRegisterSipInfo->nRetryRegCount = 0;
                    pRegisterSipInfo->isUpdateRegister = FALSE;
                    pRegisterSipInfo->bUnRegistering = FALSE;
                    pRegisterSipInfo->nRegExpires = nExpires;
                    pRegisterSipInfo->pLocalSipUsedEthIp = pLocalSipUsedEthIp;
                    pRegisterSipInfo->ulLocalSipUsedEthPort = ulLocalSipUsedEthPort;
                    // 当同一个server和username，修改密码的情况下，需要将密码重置
                    strcpy(pRegisterSipInfo->szRegPasswd,szPasswd);
                    strcpy(pRegisterSipInfo->szRegReal,szRealm);
                    strcpy(pRegisterSipInfo->szLocalIdentity,szLocalIdentity);
					strcpy(pRegisterSipInfo->szContact, szContact);
					pRegisterSipInfo->nSipTransportProtocol = nSipTransportProtocol;
                    return nRegId;
                }
            }

			pRegisterSipInfo->nRegisterID = nRegId;
			pRegisterSipInfo->nRetryRegCount = 0;
			pRegisterSipInfo->isUpdateRegister = FALSE;
			pRegisterSipInfo->bUnRegistering = FALSE;
			pRegisterSipInfo->pLocalSipUsedEthIp = pLocalSipUsedEthIp;
			pRegisterSipInfo->ulLocalSipUsedEthPort = ulLocalSipUsedEthPort;
			strcpy(pRegisterSipInfo->szRegUserName,szUserName);
			if(szAuthUserName != NULL)
			{
				strcpy(pRegisterSipInfo->szAuthName,szAuthUserName);
			}
			if (bImsNet)
			{
				strcpy(pRegisterSipInfo->szOutBoundAddr,szOutBoundAddr);
			}
			else
			{//没有初始化导致，出现 szOutBoundAddr 内有未知数据的情况
				memset(pRegisterSipInfo->szAuthName, 0, sizeof(pRegisterSipInfo->szAuthName));
				memset(pRegisterSipInfo->szOutBoundAddr, 0, sizeof(pRegisterSipInfo->szOutBoundAddr));
			}
			strcpy(pRegisterSipInfo->szRegPasswd,szPasswd);
			strcpy(pRegisterSipInfo->szRegReal,szRealm);
			strcpy(pRegisterSipInfo->szRegServerAddress,szRegSrvAddr);
			strcpy(pRegisterSipInfo->szLocalIdentity,szLocalIdentity);
			strcpy(pRegisterSipInfo->szContact, szContact);
			pRegisterSipInfo->nSipTransportProtocol = nSipTransportProtocol;
			//g_vRegisterSipInfo.push_back(pRegisterSipInfo);
			g_mpRegisterSipInfo.insert(pair<int,PRegisterSipInfo>(nRegId, pRegisterSipInfo));
		}
        /* +++ end +++ 2014.05.08 */
	}

	return nRegId;
}

int SipIcBoardRegister(int nBId, LPCSTR szRegSrvAddr, LPCSTR szUserName, LPCSTR szPasswd, LPCSTR szRealm, int nExpires)
{
	/* +++ start +++ add by jince problem:Q5320-95 */
	int Ch;
	int BoardChAppNum;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
    /* +++ end +++ 2012.9.27 */
	if(SIPGetBoardType(nBId) == UNKNOWN_CARD_TYPE)
	{
		wsprintf(szSsmErrMsg,"Board[%d] is not a SIP Channel!!\n",nBId);
		CbSipLogEx(ERR, "A3: Board[%d] is not a SIP Channel!!\n",nBId);
		return -1;
	}
	if (Cfg.SipCfg.IpCfg[nBId].nRegId <= 0 && UserNameBeUsed(szUserName,szRegSrvAddr))
	{
		CbSipLogEx(ERR, "A3: This Board has  Registered(BId=%d,RegID=%d,username=%s\n",nBId,Cfg.SipCfg.IpCfg[nBId].nRegId,szUserName);
		return -1;
	}
		
	if (Cfg.SipCfg.IpCfg[nBId].nRegId > 0 && ((strcmp(szRegSrvAddr,Cfg.SipCfg.IpCfg[nBId].szRegServerAddress)!=0) 
		|| (strcmp(szUserName,Cfg.SipCfg.IpCfg[nBId].szRegUserName)!=0)))
	{
		//正在注册中，还没有返回应答消息
		//或已经注册，则不能再向其它Server注册，且UserName不能更改
		wsprintf(szSsmErrMsg,"Board[%d]  is registering or  has registered to [%s]and UserName=[%s]!\n",nBId,
			Cfg.SipCfg.IpCfg[nBId].szRegServerAddress, Cfg.SipCfg.IpCfg[nBId].szRegUserName);
		return -1;
	}
		
	if (Cfg.SipCfg.IpCfg[nBId].nRegId > 0 && Cfg.SipCfg.IpCfg[nBId].szRegPasswd[0] != '\0')
	{
		if (strcmp(szUserName,Cfg.SipCfg.IpCfg[nBId].szRegUserName)!=0 
			|| strcmp(szPasswd,Cfg.SipCfg.IpCfg[nBId].szRegPasswd)!=0
			|| strcmp(szRealm,Cfg.SipCfg.IpCfg[nBId].szRegReal)!=0)
		{
			//已经认证注册需要UserName和Password与已经注册的一样
			wsprintf(szSsmErrMsg,"Board[%d] register:UserName and Password and Realm are diffrent from registered !\n",nBId);				
			return -1;
		}
	}
		
	/* +++ start +++ add by jince problem:Q5320-95 修改原因：板卡使用通道数和板卡总的通道数目不相等的时候，应该使用多通道注册 */
    BoardChAppNum = 0;
	for (Ch = 0 ;Ch < Cfg.nMaxAppCh ;Ch ++)
    {
		if (pAppCh[Ch].nBId == nBId)
		{
			BoardChAppNum ++;
		}
    }
	if (BoardChAppNum < Board[nBId].nMaxBoardCh)
	{
		wsprintf(szSsmErrMsg,"Some Channel of This Board[%d] is not using ,can't register or unregister !\n",nBId);
		return -1;
	}
	/* +++ end +++ 2012.9.27 */
	//如果对应板卡上有通道处于非 IDLE 和 UNUSABLE 状态，则拒绝本操作
	if (!SipBoardIsIdle(nBId))
	{
		wsprintf(szSsmErrMsg,"All Channel of This Board[%d] is using ,can't register or unregister !\n",nBId);
		return -1;
	}
	
	if ((Cfg.SipCfg.IpCfg[nBId].nRegId <= 0) && (nExpires == 0))
	{
		//还没有注册，不能进行取消注册的操作
		wsprintf(szSsmErrMsg,"board[%d] has not registered and set Expires=0 !\n",nBId);
		return -1;
	} 
	else if ((Cfg.SipCfg.IpCfg[nBId].nRegId > 0) && (nExpires == 0))
	{
		//取消已有注册
		Cfg.SipCfg.IpCfg[nBId].bUnRegistering = TRUE;
	}
	if(nExpires != 0)
	{
		/* +++ start +++ modify by jince problem:Q5321-12 */
		if(nExpires < 10)
			nExpires = 10;
		/* +++ end +++ 2012.12.10 */
		else if(nExpires > 3600)
			nExpires = 3600;
	}
	SipChMgrSetChannelsState(nBId, e_SIP_CHANNEL_REGING);	
	
	strcpy(Cfg.SipCfg.IpCfg[nBId].szRegServerAddress,szRegSrvAddr);
	strcpy(Cfg.SipCfg.IpCfg[nBId].szRegUserName, szUserName);
	strcpy(Cfg.SipCfg.IpCfg[nBId].szRegPasswd , szPasswd);
	strcpy(Cfg.SipCfg.IpCfg[nBId].szRegReal , szRealm);
	//reg failed infomation
	memset(Cfg.SipCfg.IpCfg[nBId].szRegFailedInfo,0,MAX_SIPIP_ADDR_LENGTH);
	Cfg.SipCfg.IpCfg[nBId].nRegExpires = nExpires;
	sprintf(Cfg.SipCfg.IpCfg[nBId].szLocalIdentity, "sip:%s@%s", Cfg.SipCfg.IpCfg[nBId].szRegUserName, Cfg.SipCfg.IpCfg[nBId].szRegServerAddress);
	Cfg.SipCfg.IpCfg[nBId].nRetryRegCount = 0;
	Cfg.SipCfg.IpCfg[nBId].isUpdateRegister = FALSE;
	CbSynSipStackRegisterMake(nBId, szUserName, NULL, szPasswd, szRealm, Cfg.SipCfg.IpCfg[nBId].szLocalIdentity,
		szRegSrvAddr,NULL,NULL,nExpires,Cfg.SipCfg.nRegExpiresoffset,&Cfg.SipCfg.IpCfg[nBId].nRegId,0,Cfg.SipCfg.szSipIP, Cfg.SipCfg.dwSipPortArray[0]);
	
	return 0;
}

int SipIcMultiChRegister(int nChFrom, int nChTo, LPCSTR szRegSrvAddr, LPCSTR szUserName, LPCSTR szPasswd, LPCSTR szRealm, int nExpires)
{
	SipChannel*	pSipCh = NULL;
	ESipChState eState = e_SIP_CHANNEL_IDLE;
	int     		nBoardID = -1;
	int nChA = nChFrom;
	int nChB = nChTo;
	int nRegIDTemp = -1;
	int nRegNum = 0;
	char szChLocalIdentity[MAX_SIPIP_ADDR_LENGTH] = {0};
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	for(nChA; nChA <= nChB; nChA++)
	{
		SipChMgrFindCh(g_pSipCardMgr->hChMgr, nChA, &pSipCh);

		//如果中间有通道处于非 IDLE 和 UNUSABLE 状态，则拒绝本操作
		eState = SipChGetCurrentState(pSipCh, FALSE);
		if (eState != e_SIP_CHANNEL_UNUSABLE && eState != e_SIP_CHANNEL_IDLE
			&& eState != e_SIP_CHANNEL_REGFAILED)
		{
			wsprintf(szSsmErrMsg,"Ch[%d] is using ,can't register or unregister !\n",nChA);
			return -1;
			
		}
		if (!Cfg.SipCfg.nUseGroupByIp)
		{
			//取消注册的范围必须跟当初注册的范围一致
			if((nExpires == 0) && (pSipCh->SipChRegInfo.nChBegin != nChFrom || pSipCh->SipChRegInfo.nChEnd != nChTo))
			{
				wsprintf(szSsmErrMsg,"the unregister range[%d,%d] does not match the register range[%d,%d]",
					nChFrom,nChTo,pSipCh->SipChRegInfo.nChBegin,pSipCh->SipChRegInfo.nChEnd);
				return -1;
			}
			if((nExpires == 0) && pSipCh->SipChRegInfo.nMultiChReg != 1)
			{
				wsprintf(szSsmErrMsg,"Can not unregister the channel registered by functions other than SsmSipMultiChRegister");
				return -1;
			}
			//如果通道对应的板卡已经注册了，则返回失败
			nBoardID = GetBoardId(nChA);
			if(Cfg.SipCfg.IpCfg[nBoardID].nRegId > 0 && (nExpires > 0) && Cfg.SipCfg.IpCfg[nBoardID].isUpdateRegister)
			{
				wsprintf(szSsmErrMsg,"between ch(ch1=%d,ch2=%d),Board is Registered(BoardID=%d),\n" ,nChA,nChB,nBoardID);				
				CbSipLogEx(ERR, "between ch(ch1=%d,ch2=%d),Board is Registered(BoardID=%d),\n" ,nChA,nChB,nBoardID);
				return -1;
			}

			//正在注册中，还没有返回应答消息
			//或已经注册，则不能再向其它Server注册，且UserName不能更改
			if (pSipCh->SipChRegInfo.nChRegId > 0 && ((strcmp(szRegSrvAddr,pSipCh->SipChRegInfo.szChServerAddress)!=0) 
				|| (strcmp(szUserName,pSipCh->SipChRegInfo.szChUserName)!=0)))
			{		
				wsprintf(szSsmErrMsg,"ch[%d] is registering or  has registered to [%s] and UserName=[%s]!\n", nChA,
					pSipCh->SipChRegInfo.szChServerAddress, pSipCh->SipChRegInfo.szChUserName);
				return -1;
			}
			//已经认证注册需要UserName、Password,Realm与已经注册的一样
			if (pSipCh->SipChRegInfo.nChRegId > 0)
			{
				if(pSipCh->SipChRegInfo.nMultiChReg != 1)
				{
					wsprintf(szSsmErrMsg,"This UserName[%s] has been Registered!\n",szUserName);
					return -1;				
				}
				if (strcmp(szUserName,pSipCh->SipChRegInfo.szChUserName)!=0 
					|| strcmp(szPasswd,pSipCh->SipChRegInfo.szChPassword)!=0
					|| strcmp(szRealm,pSipCh->SipChRegInfo.szChRealm)!=0)
				{
					
					wsprintf(szSsmErrMsg,"ch[%d] register:UserName and Password and Realm are different from registered !\n" ,nChA);				
					return -1;
				}

				if(nChFrom != pSipCh->SipChRegInfo.nChBegin || nChTo != pSipCh->SipChRegInfo.nChEnd)
				{
					wsprintf(szSsmErrMsg,"register range is different from registered!\n");
					return -1;
				}
			}
			
			if (pSipCh->SipChRegInfo.nChRegId <= 0 && (UserNameBeUsed(szUserName,szRegSrvAddr)))
			{
				CbSipLogEx(ERR, "This UserName[%s] has been Registered!\n",szUserName);
				return -1;
			}		
				
			
			if ((pSipCh->SipChRegInfo.nChRegId <= 0) && (nExpires == 0))
			{
				//还没有注册，不能进行取消注册的操作
				wsprintf(szSsmErrMsg,"Multi Ch Register(%d,%d),ch[%d] has not registered and set Expires=0 !\n",nChFrom,nChTo,nChA);
				return -1;
			} 
			else if ((pSipCh->SipChRegInfo.nChRegId > 0) && (nExpires == 0))
			{
				//取消已有注册
				pSipCh->SipChRegInfo.bChUnRegistering = TRUE;
				pSipCh->SipChRegInfo.nChRegId = -1;
				pSipCh->SipChRegInfo.nMultiChReg = 0;
				
			}

			/* +++ start +++ add by jince problem:Q5315-32 问题35
			如果存在老的注册id并且注册不响应的情况，应该释放在
			sipstack中的注册obj 原因：sipstack不释放此类注册obj，
			在这里重新注册时，应该释放他们 */
			if(pSipCh->SipChRegInfo.isUnResponseRegisterFailed == TRUE && pSipCh->SipChRegInfo.nChOldRegId > 0)
			{
				 //释放sipstack中的注册obj
				CbSynSipStackReleaseRegObjByRID(pSipCh->SipChRegInfo.nChOldRegId);
			}
		}
	}
	if(nExpires != 0 && !Cfg.SipCfg.nUseGroupByIp)
	{
		/* +++ start +++ add by jince problem:OS-2218 修改原因：要求每30秒或者60秒刷新一次注册*/
		if(nExpires < 10)
			nExpires = 10;
		/* +++ end +++ 2012.11.19 */
		else if(nExpires > 3600)
			nExpires = 3600;
	}
	nChA = nChFrom;
	nChB = nChTo;
	for(nChA; nChA <= nChB; nChA++)
	{
		SipChMgrFindCh(g_pSipCardMgr->hChMgr, nChA, &pSipCh);
		if (!Cfg.SipCfg.nUseGroupByIp)
		{
			SipChSetCurrentState(pSipCh,e_SIP_CHANNEL_REGING,TRUE);
		}
		strcpy(pSipCh->SipChRegInfo.szChServerAddress , szRegSrvAddr);
		strcpy(pSipCh->SipChRegInfo.szChUserName , szUserName);
		strcpy(pSipCh->SipChRegInfo.szChPassword , szPasswd);
		pSipCh->SipChRegInfo.nChBegin = nChFrom;
		pSipCh->SipChRegInfo.nChEnd = nChTo;
		if (!Cfg.SipCfg.nUseGroupByIp)
		{		
			strcpy(pSipCh->SipChRegInfo.szChRealm, szRealm);
			pSipCh->SipChRegInfo.nChRegExpires = nExpires;
			pSipCh->SipChRegInfo.nMultiChReg = 1;
			pSipCh->SipChRegInfo.nChRetryRegCount = 0;
			sprintf(pSipCh->SipChRegInfo.szChLocalIdentity, "sip:%s@%s", pSipCh->SipChRegInfo.szChUserName, pSipCh->SipChRegInfo.szChServerAddress);
			pSipCh->SipChRegInfo.isUpdateRegister = FALSE;
		}
	
	}
	if (!Cfg.SipCfg.nUseGroupByIp)
	{
		sprintf(szChLocalIdentity,"sip:%s@%s", pSipCh->SipChRegInfo.szChUserName, pSipCh->SipChRegInfo.szChServerAddress);

		CbSynSipStackRegisterMake(GetBoardId(nChFrom), szUserName, NULL, szPasswd, szRealm, szChLocalIdentity,
			szRegSrvAddr, NULL, NULL, nExpires,Cfg.SipCfg.nRegExpiresoffset, &nRegIDTemp, 0, 
			szChLocalIdentity, Cfg.SipCfg.dwSipPortArray[pSipCh->nPortId]);
		for(nChA = nChFrom; nChA <= nChB; nChA++)
		{
			pSipCh->SipChRegInfo.nChRegId = nRegIDTemp;
		}
	}
	else
	{
		for(nChA = nChFrom; nChA <= nChB; nChA++)
		{
			int result = -1;
			result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, nChA, &pSipCh);
			if(result!=0 || pSipCh == NULL )
			{
				return -1;
			}
			pSipCh->SipChRegInfo.nChRegId = 1;
			pSipCh->SipChRegInfo.isUpdateRegister = TRUE;
		}
	}
	return 0;
}

int SipIcChRegister(int nCh, LPCSTR szRegSrvAddr, LPCSTR szUserName, LPCSTR szPasswd, LPCSTR szRealm, int nExpires)
{
	SipChannel*	pSipCh = NULL;
	ESipChState eState = e_SIP_CHANNEL_IDLE;
	int     		nBoardID = -1;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	SipChMgrFindCh(g_pSipCardMgr->hChMgr, nCh, &pSipCh);
	
	if (!Cfg.SipCfg.nUseGroupByIp)
	{
		if (pSipCh->SipChRegInfo.nChRegId <= 0 && UserNameBeUsed(szUserName,szRegSrvAddr))
			return -1;
		

		if(pSipCh->SipChRegInfo.nMultiChReg == 1)
		{
			wsprintf(szSsmErrMsg,"ch:[%d] has been registered by SsmSipMultiChRegister!",nCh);
			return -1;
		}

		//正在注册中，还没有返回应答消息
		//或已经注册，则不能再向其它Server注册，且UserName不能更改
		if (pSipCh->SipChRegInfo.nChRegId > 0 && ((strcmp(szRegSrvAddr,pSipCh->SipChRegInfo.szChServerAddress)!=0) 
			|| (strcmp(szUserName,pSipCh->SipChRegInfo.szChUserName)!=0)))
		{		
			wsprintf(szSsmErrMsg,"ch[%d] is registering or  has registered to [%s] and UserName=[%s]!\n", nCh,
				pSipCh->SipChRegInfo.szChServerAddress, pSipCh->SipChRegInfo.szChUserName);
			return -1;
		}
		
		//已经认证注册需要UserName和Password与已经注册的一样
		if (pSipCh->SipChRegInfo.nChRegId > 0 && pSipCh->SipChRegInfo.szChPassword[0] != '\0')
		{
			if (strcmp(szUserName,pSipCh->SipChRegInfo.szChUserName)!=0 
				|| strcmp(szPasswd,pSipCh->SipChRegInfo.szChPassword)!=0
				|| strcmp(szRealm,pSipCh->SipChRegInfo.szChRealm)!=0)
			{
				
				wsprintf(szSsmErrMsg,"ch[%d] register:UserName and Password and Realm are diffrent from registered !\n" ,nCh);				
				return -1;
			}
		}
		nBoardID = GetBoardId(nCh);
		if(Cfg.SipCfg.IpCfg[nBoardID].nRegId > 0 && (nExpires > 0) && Cfg.SipCfg.IpCfg[nBoardID].isUpdateRegister)
		{
			wsprintf(szSsmErrMsg,"About this CH(ch=%d),Board is Registered(BoardID=%d),\n" ,nCh,nBoardID);				
			return -1;
		}
	}
	//如果对应通道处于非 IDLE 和 UNUSABLE 状态，则拒绝本操作
	eState = SipChGetCurrentState(pSipCh, FALSE);
	if (eState != e_SIP_CHANNEL_UNUSABLE && eState != e_SIP_CHANNEL_IDLE
		&& eState != e_SIP_CHANNEL_REGFAILED)
	{
		wsprintf(szSsmErrMsg,"Ch[%d] is using ,can't register or unregister !\n",nCh);
		return -1;
	}
	if (!Cfg.SipCfg.nUseGroupByIp)
	{
		if ((pSipCh->SipChRegInfo.nChRegId <= 0) && (nExpires == 0))
		{
			//还没有注册，不能进行取消注册的操作
			wsprintf(szSsmErrMsg,"ch[%d] has not registered and set Expires=0 !\n",nCh);
			return -1;
		} 
		else if ((pSipCh->SipChRegInfo.nChRegId > 0) && (nExpires == 0))
		{
			if(pSipCh->SipChRegInfo.nMultiChReg == 1)
			{
				wsprintf(szSsmErrMsg,"Can not unregister the channel registered by functions other than SsmSipChRegister");
				return -1;
			}
			//取消已有注册
			pSipCh->SipChRegInfo.bChUnRegistering = TRUE;
			pSipCh->SipChRegInfo.nChRegId = -1;

		}
		if(nExpires != 0)
		{
			if(nExpires < 300)
				nExpires = 300;
			else if(nExpires > 3600)
				nExpires = 3600;
		}	
		/* +++ start +++ add by jince problem:Q5315-32 问题35
		如果存在老的注册id并且注册不响应的情况，应该释放在
		sipstack中的注册obj 原因：sipstack不释放此类注册obj，
		在这里重新注册时，应该释放他们 */
		if(pSipCh->SipChRegInfo.isUnResponseRegisterFailed == TRUE && pSipCh->SipChRegInfo.nChOldRegId > 0)
		{
			 //释放sipstack中的注册obj
			CbSynSipStackReleaseRegObjByRID(pSipCh->SipChRegInfo.nChOldRegId);
		}
		SipChSetCurrentState(pSipCh,e_SIP_CHANNEL_REGING,TRUE);
	}
	strcpy(pSipCh->SipChRegInfo.szChServerAddress , szRegSrvAddr);
	strcpy(pSipCh->SipChRegInfo.szChUserName , szUserName);
	strcpy(pSipCh->SipChRegInfo.szChPassword , szPasswd);
	strcpy(pSipCh->SipChRegInfo.szChRealm, szRealm);
	pSipCh->SipChRegInfo.nChBegin = nCh;
	pSipCh->SipChRegInfo.nChEnd = nCh;
	if (!Cfg.SipCfg.nUseGroupByIp)
	{
		memset(pSipCh->SipChRegInfo.szChRegFaileInfo,0,MAX_SIPIP_ADDR_LENGTH);
		pSipCh->SipChRegInfo.nChRegExpires = nExpires;
		sprintf(pSipCh->SipChRegInfo.szChLocalIdentity, "sip:%s@%s", pSipCh->SipChRegInfo.szChUserName, pSipCh->SipChRegInfo.szChServerAddress);
		pSipCh->SipChRegInfo.nChRetryRegCount = 0;
		pSipCh->SipChRegInfo.isUpdateRegister = FALSE;
		CbSynSipStackRegisterMake(GetBoardId(nCh), szUserName, NULL, szPasswd, szRealm, pSipCh->SipChRegInfo.szChLocalIdentity,
			szRegSrvAddr, NULL, NULL, nExpires,Cfg.SipCfg.nRegExpiresoffset, &pSipCh->SipChRegInfo.nChRegId, 0, 
			pSipCh->SipChRegInfo.szChLocalIdentity, Cfg.SipCfg.dwSipPortArray[pSipCh->nPortId]);
	}
	else
	{
		int result = -1;
		result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, nCh, &pSipCh);
		if(result!=0 || pSipCh == NULL )
		{
			return -1;
		}
		pSipCh->SipChRegInfo.nChRegId = 1;
		pSipCh->SipChRegInfo.isUpdateRegister = TRUE;
	}
	
	return 0;
}
/* +++ start +++ add by jince problem:OS-4474 */
int SipMsgSetHeader(int nCh,char* h_Name,char* h_Value)
{
	SipChannel *pstSipCh=NULL;
	int i;
	SipChMgrFindCh(g_pSipCardMgr->hChMgr, nCh, &pstSipCh);
	if (pstSipCh == NULL)
		return -1;
	CbSynSipCommonMutexLock(pstSipCh->pChanLock);
	if (!h_Name && !h_Value)
	{
		pstSipCh->nInviteheadernum = 0;
		for (i = 0; i < MAX_USER_INVITE_HEADER; i++)
		{
			memset(pstSipCh->stInviteheader[i].szInviteHeaderName,0,512);
			memset(pstSipCh->stInviteheader[i].szInviteHeaderValue,0,512);
		}
		CbSynSipCommonMutexUnLock(pstSipCh->pChanLock);
		return 0;
	}
	if (pstSipCh->nInviteheadernum >= MAX_USER_INVITE_HEADER)
    {
		CbSynSipCommonMutexUnLock(pstSipCh->pChanLock);
		return -1;
    }
	strncpy(pstSipCh->stInviteheader[pstSipCh->nInviteheadernum].szInviteHeaderName,h_Name,512);
    pstSipCh->stInviteheader[pstSipCh->nInviteheadernum].szInviteHeaderName[511] = '\0';
	
	strncpy(pstSipCh->stInviteheader[pstSipCh->nInviteheadernum].szInviteHeaderValue,h_Value,512);
	pstSipCh->stInviteheader[pstSipCh->nInviteheadernum].szInviteHeaderValue[511] = '\0';
	
	pstSipCh->nInviteheadernum ++;
	
	CbSynSipCommonMutexUnLock(pstSipCh->pChanLock);
    return 0;
}

/* +++ end +++ 2014.1.21 */
//added by yy for SC-5215, 2010.08.25
int SipSetMaxWaitAutoDialAnswerTime(PCH_INFO pCh, int nSeconds)
{
	PCALL_OP p = &pCh->CallOp;
	p->nMaxWaitAutoDialAnswerTime = nSeconds * 1000;
	return 0;
}
int SipSetChCallDirection(int nCh, int nDirection)
{
	SipChannel*	pSipCh = NULL;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	SipChMgrFindCh(g_pSipCardMgr->hChMgr, nCh, &pSipCh);
	if (pSipCh == NULL)
	{
		return -1;
	}
	pSipCh->nDirection = nDirection;
	return 0;
}

int SipGetKB(PCH_INFO pCh) //取得回铃状态下，对方发的是180还是183还是181，还是182
{
	int nResult = 0;
	SipChannel*			pChObj = NULL;

	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();

	nResult = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pChObj);
	if (nResult != 0 || pChObj == NULL)
	{
		CbSipLogEx(ERR, "LC: channel(chid=%04d) is invalid in SipGetKB\n", pCh->nAppCh);
		return -1;
	}

	return pChObj->n18xCode;
}



//+++start+++ added by xudong for SGW,2013.01.24
int SipSetKB(PCH_INFO pCh, BYTE btSigKB)
{
    int nResult = 0;
	SynSipCallHandle	hCall = NULL;
	SipCall*			pCall = NULL;
	SipChannel*			pChObj = NULL;
	SynSDPMessage*		pRemoteSDP = NULL;
	int					dwRtpPort = 0;
	int					nBid = -1;
	SynFormatMessage*	p183Resp = NULL;
	SynFormatMessage*	p180Resp = NULL;
	SynSDPMessage*		pLocalSDP = NULL;
	ESipCallAudioFlag	nAudioStarted = e_SIP_CALL_AUDIO_CLOSED;
	char *				pNatAddr = NULL;
	DWORD				dwNatPort = 0;
	unsigned long 		ulLocalSipUsedEthPort = -1;  //本地 SIP 端口号， 用于发送消息时找 socket
	char *				pLocalSipUsedEthIp = NULL;	//本地网卡IP，用于发送消息时找 socket
    char                szLocalAddress[MAX_SIPIP_ADDR_LENGTH] = {0};
	char				szServerAddress[MAX_SIPIP_ADDR_LENGTH];
	StunAddress4		g_stunServerAdd;
	NatType				nreturn;
	bool				preservePort = false;
	bool				hairpin = false;
	StunAddress4		stunServerAdd;
	char *				pIP = NULL;
	struct in_addr inaddr;
	struct _tagStunReturnAddr ss;
	int					nIntranet = 1;//是否在同一个网段
	UCHAR				enc_flag = 0;
	UCHAR				enc11_value = 0;
	char				szRseq[100]="";
	SynFormatStrHeader* Supported = NULL;

	char				szReason[MAX_SIPIP_ADDR_LENGTH];

	int					statuscode183 = 183;

	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();

    if (btSigKB < 1 || btSigKB > 8)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Parameter out of range! \"KB=%hu\"", btSigKB);
        return -1;
    }
	
//     EnterCriticalSection(&csThreadLock);
	
	nResult = SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nAppCh, &hCall);
	if(0 != nResult)
	{
		CbSipLogEx(ERR, "LC: not found call in SipSetKB(chid=%04d)\n",pCh->nAppCh);
		return nResult;
	}
	pCall = (SipCall*)hCall;
	nResult = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCall->nAppCh, &pChObj);
	if(nResult!=0 || pChObj==NULL)
	{
		CbSipLogEx(ERR, "LC: channel(chid=%04d) is invalid in SipSetKB\n",pCall->nAppCh);
		return -1;
	}
	CbSipLogEx(INFO1, "Call: SipSetKB pChObj->nIPId  %d\n", pChObj->nIPId);
	
#if defined(SBC200) ||defined(SBC60) 
	
	//按通道设置sip协议栈是否开启会话刷新
	CbSynSipSetSessionExpires(pCall->nCallID, pCh->bEnableSipSessionExpires);

	if (pCh->bEnableSipSessionExpires 
		&& (pCh->nRequestMsgSessionExpires != 0)
		&& (pCh->nSipSessionExpiresMin != 0)
		&& (pCh->nSipSessionExpires != 0))
	{
		SynFormatMessage*	 p422Resp = NULL;
		char szSessExpireMin[512];
		
		memset(szSessExpireMin,0,512);
		sprintf(szSessExpireMin,"%d",pCh->nSipSessionExpiresMin);

		if(pCh->nSipSessionExpiresMin > pCh->nRequestMsgSessionExpires)//在rfc-4028中规定最小值为90s
		{
			if(CbSynSipMsgBuildResp4Call(pCall->nTransactionID, 422, NULL, 0, &p422Resp) != 0)
			{
				CbSipLogEx(ERR, "EC: build 422 response fail\n");
			}
			CbSynSipMsgSetHeader(p422Resp,"Min-SE",szSessExpireMin);
			if(CbSynSipMsgSendResp4Call(pCall->nTransactionID, 422, p422Resp) != 0)
			{
				CbSipLogEx(ERR, "EC: send 422 response fail\n");
			}
			return -1;
		}
	}
#endif

	if (CbIsIPv6(pCall->szRemoteUri))
	{
		pLocalSipUsedEthIp = pNatAddr = Cfg.SipCfg.szSipIPV6Array[pChObj->nIPId];
		strncpy(szLocalAddress, Cfg.SipCfg.szSipIPV6Array[pChObj->nIPId], MAX_SIPIP_ADDR_LENGTH);
	}
	else
	{
		nIntranet = JudgeStunIntranet(pCall->szRemoteUri, Cfg.SipCfg.szSipIPArray[pChObj->nIPId], Cfg.SipCfg.szSubnetArray[pChObj->nIPId]); 
		if(1 == Cfg.SipCfg.nEnableNatArray[pChObj->nIPId] && Cfg.SipCfg.szMapIPArray[pChObj->nIPId] != '\0' && (1 == Cfg.SipCfg.nAlwaysMapAddr || 0 == nIntranet))
		{
			pNatAddr = Cfg.SipCfg.szMapIPArray[pChObj->nIPId];
			strncpy(szLocalAddress, Cfg.SipCfg.szMapIPArray[pChObj->nIPId], MAX_SIPIP_ADDR_LENGTH);
		}
		else
		{
			pNatAddr = Cfg.SipCfg.szSipIPArray[pChObj->nIPId];
			strncpy(szLocalAddress, Cfg.SipCfg.szSipIPArray[pChObj->nIPId], MAX_SIPIP_ADDR_LENGTH);
		}
		pLocalSipUsedEthIp = Cfg.SipCfg.szSipIPArray[pChObj->nIPId];
	}
	
	if (pChObj->nSipTransportProtocol == 2)
	{
		ulLocalSipUsedEthPort = dwNatPort = Cfg.SipCfg.dwSipTlsPort;
	}
	else
	{
		ulLocalSipUsedEthPort = dwNatPort = Cfg.SipCfg.dwSipPortArray[pChObj->nPortId];
	}

	/*+++start added by ym for DS-43236 2016/01/05*/
	if (Cfg.SipCfg.nIsUsedRport != 0 && CbSynSipLearnedAddrByRport(pLocalSipUsedEthIp, ulLocalSipUsedEthPort) != 0)
	{//rport 功能
		dwNatPort = CbSynSipGetLearnedPort(pLocalSipUsedEthIp, ulLocalSipUsedEthPort);
		CbSynSipGetLearnedAddr(pLocalSipUsedEthIp, ulLocalSipUsedEthPort, Cfg.SipCfg.szLearnedIp, MAX_SIPIP_ADDR_LENGTH);
		pNatAddr = Cfg.SipCfg.szLearnedIp;
	}
	/*+++end added by ym for DS-43236 2016/01/05*/
	
	switch (btSigKB)
	{
	case 1:
	case 3:
	case 6: //181
	case 7: //182
	case 8:

		if (btSigKB == 6)
		{
			statuscode183 = 181;
		}
		else if (btSigKB == 7)
		{
			statuscode183 = 182;
		}

		nBid = GetBoardId(pChObj->dwID);
		if (SIPGetBoardType(nBid) == SHN_240B_SIP)
		{
			if (Cfg.SipCfg.IpCfg[nBid].nSendSipMsg == 183 || btSigKB == 3 || btSigKB == 8 || btSigKB == 6 || btSigKB == 7)
			{
				dwRtpPort = g_pSipCardMgr->pRTPPortRangeFor2561B[nBid]->GetPort(GetBChId(pCall->nAppCh));		//changed by netwolf for sc-5993
				//strncpy(szBoardIP,Cfg.SipCfg.IpCfg[nBid].szBoardIP,sizeof(szBoardIP));
				if (CbSynSipMsgBuildResp4Call(pCall->nTransactionID, statuscode183, pNatAddr, dwNatPort, &p183Resp) != 0)
				{
					if(p183Resp != NULL) 
					{
						CbSynSipMsgFree(p183Resp);
						p183Resp = NULL;
					}
					CbSipLogEx(ERR,  "Call: build 183 fail in SipSetKB(call=0x%x)\n", hCall);			
					return -1;
				}
				

				//+++start+++ added by ykf for DS-51027 客户使用SBO要实现两个功能 2017.01.03
				if (Cfg.SipCfg.nDealMedia == 0)
				{//不处理媒体流，让2个终端直接通信
					SynSipCallHandle pBindhCall;
					SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nBindCh, &pBindhCall);
					SipCall *pBindCall = (SipCall*)pBindhCall;
					if (pBindhCall != NULL && pBindCall->pRemoteSDPInfo != NULL)
					{
						nResult = CbSynSipMsgSetAudioSDP(p183Resp,pBindCall->pRemoteSDPInfo);
						CbSynSipSDPFreeResource(pBindCall->pRemoteSDPInfo);
						pBindCall->pRemoteSDPInfo = NULL;
					}
					else
					{
						CbSipLogEx(INFO1, "Call: SipSetKB 183 not sdp in make call(call=0x%x)\n",hCall);
					}

					if(0 != nResult)
					{
						CbSipLogEx(ERR, "Call: 183 add SDP fail in SipSetKB(call=0x%x)\n",hCall);
						CbSynSipMsgFree(p183Resp);
						p183Resp = NULL;
						return nResult;
					}
				}
				//+++end+++ added by ykf for DS-51027
				else if( pCall->szRemoteSdpAaudioIp[0]!=0)
				{
					{

#ifdef SBO2000_MO
						nResult = CbSynSipSDPBuildCallRespSBO2000(nBid, pCall->nDialogID, pCh->szSrcTrunkIp, szLocalAddress, dwRtpPort, p183Resp, -1, pCall->nSrtpCryptoSize, pCall->srtpcrypto_generate);
#else
						nResult = CbSynSipSDPBuildCallResp(nBid, pCall->nDialogID, szLocalAddress, dwRtpPort, p183Resp, -1, pCall->nSrtpCryptoSize, pCall->srtpcrypto_generate);
#endif	
					}
					//CbSynSipSDPBuildCallResp(nBid,pCall->nDialogID, szBoardIP, dwRtpPort, p183Resp, -1);
					Cfg.SipCfg.IpCfg[nBid].nRtpPort = dwRtpPort;
					pCall->nLocalSdpAudioPort = dwRtpPort;
					if(0 != nResult)
					{
						CbSipLogEx(ERR, "Call: add SDP fail in SipSetKB(call=0x%x)\n",hCall);
						if(p183Resp != NULL) 
						{
							CbSynSipMsgFree(p183Resp);
							p183Resp = NULL;
						}
						return nResult;
					}
					if(NULL != p183Resp)
					{
						pLocalSDP = CbSynSipSDPGetInfoFromMsg(p183Resp);
					}
					pRemoteSDP = CbSynSipSDPGetRemoteInfoFromID(pCall->nDialogID);
					
					
					SipCallGetAudioRunFlag(hCall, &nAudioStarted);	
					if((e_SIP_CALL_AUDIO_OPEN==nAudioStarted) && (NULL!=pRemoteSDP))
					{
						SipCallSetAudioRunFlag(hCall, e_SIP_CALL_AUDIO_CLOSED);
						sipSoundClose((SipCall*)hCall);
						//Sleep(20);	
					}
					
					SipCallGetAudioRunFlag(hCall, &nAudioStarted);	
					if((e_SIP_CALL_AUDIO_OPEN != nAudioStarted) && NULL != pLocalSDP && NULL != pRemoteSDP)
					{
						if(pCh->bEnableRtpEncrypt)
						{
							if (p183Resp->call_id != NULL && p183Resp->call_id->number != NULL)
							{
								enc_flag = 1;
								enc11_value = (UCHAR)p183Resp->call_id->number[0];
							}
						}

						nResult = SipUtilsStartMediaStreams2(pCall->nDialogID, FALSE, 1, p183Resp, hCall, pLocalSDP, pRemoteSDP, enc_flag, enc11_value);
						if(0 != nResult)
						{
							CbSipLogEx(ERR, "EC: start media stream fail in SipSetKB(call=0x%x)\n", hCall);
							if(NULL != pRemoteSDP)
							{
								CbSynSipSDPFreeResource(pRemoteSDP);
								pRemoteSDP = NULL;
							}
							if(NULL != pLocalSDP)
							{
								CbSynSipSDPFreeResource(pLocalSDP);
								pLocalSDP = NULL;
							}
							return -1;
						}
					}
				}
				else
				{
					if((1 == Cfg.SipCfg.IpCfg[nBid].nEnableRTPStun) && (0 != Cfg.SipCfg.IpCfg[nBid].nRTPNatType) &&(0 == nIntranet))
					{
						CbSipLogEx(INFO1, "(nEnableRTPStun=%d,nRTPNatType=%d)\n",Cfg.SipCfg.IpCfg[nBid].nEnableRTPStun,Cfg.SipCfg.IpCfg[nBid].nRTPNatType);
						
						nResult = CbSynSipMsgSetDefaultAudioSDP(nBid, p183Resp, pChObj->szStunPublicAdd, pChObj->nStunPublicPort, pCall->bUseSrtpInOffer, pCall->nSrtpCryptoSize, pCall->srtpcrypto_generate, pLocalSipUsedEthIp, ulLocalSipUsedEthPort);
						
					}
					else
					{
						nResult = CbSynSipMsgSetDefaultAudioSDP(nBid, p183Resp, szLocalAddress, dwRtpPort, pCall->bUseSrtpInOffer, pCall->nSrtpCryptoSize, pCall->srtpcrypto_generate, pLocalSipUsedEthIp, ulLocalSipUsedEthPort);
						
					}
					Cfg.SipCfg.IpCfg[nBid].nRtpPort = dwRtpPort;
					pCall->nLocalSdpAudioPort = dwRtpPort;
					if(0 != nResult)
					{
						CbSipLogEx(ERR, "Call: add SDP fail in SipSetKB(call=0x%x)\n",hCall);
						CbSynSipMsgFree(p183Resp);
						p183Resp = NULL;
						return nResult;
					}
				}
#if defined(SBC200) ||defined(SBC60) 
				if(pCh->bEnableSipSessionExpires)
#else
				if(Cfg.SipCfg.bSipSessionExpiresEnable)
#endif
					CbSynSipMsgSetSupported(p183Resp, "100rel,early-session,timer");
				else
					CbSynSipMsgSetSupported(p183Resp, "100rel,early-session");
			
			pCh->nSend100Rel = 0; //初始化0
			
#if defined(SBC200) ||defined(SBC60) 
				if(pCh->bSendRel && pCall->InComInviteMsg != NULL)
#else
				if(Cfg.SipCfg.IpCfg[nBid].nSend100rel && pCall->InComInviteMsg != NULL)
#endif
				{	
					CbSynSipMsgGetHeaderByName(pCall->InComInviteMsg, "Supported", 0, &Supported);
					if(Supported != NULL && Supported->hvalue != NULL && strstr(Supported->hvalue,"100rel") != NULL)
					{
						pCh->nSend100Rel = 1;
						CbSynSipMsgSetHeader(p183Resp, "Require", "100rel");
						sprintf(szRseq, "%d", ++pCall->nRSeqNum);
						CbSynSipMsgSetHeader(p183Resp, "RSeq", szRseq);
					}
				}

				if (btSigKB == 8)
				{
					//加上自定义Reason字段
					sprintf(szReason, "synway;cause=%d;text=\"%s\"", 0, g_szShaihaoText[0]);
					CbSynSipMsgSetHeader(p183Resp, "Reason", szReason);
				}

				//++start++ add by fangbo for DS-59978, 2018-03-02, 数字子板2120
				if (btSigKB == 1 && Cfg.SipCfg.nIsupReasonLen > 0)
				{
					//加上自定义IsupReason字段
					sprintf(szReason, "%d", Cfg.SipCfg.nIsupReason);
					CbSynSipMsgSetHeader(p183Resp, "IsupReason", szReason);
				}
				//++end++ add by fangbo for DS-59978, 2018-03-02, 数字子板2120

				nResult = CbSynSipMsgSendResp4Call(pCall->nTransactionID, statuscode183, p183Resp);
				if(0 != nResult)
				{
					CbSipLogEx(ERR, "EC: send 183 fail in SipSetKB(call=0x%x)\n",hCall);
					if(NULL != pRemoteSDP)
					{
						CbSynSipSDPFreeResource(pRemoteSDP);
						pRemoteSDP = NULL;
					}
					if(NULL != pLocalSDP)
					{
						CbSynSipSDPFreeResource(pLocalSDP);
						pLocalSDP = NULL;
					}
					return -1;
				}

				if(NULL != pRemoteSDP)
				{
					CbSynSipSDPFreeResource(pRemoteSDP);
					pRemoteSDP = NULL;
				}
				if(NULL != pLocalSDP)
				{
					CbSynSipSDPFreeResource(pLocalSDP);
					pLocalSDP = NULL;
				}
			}
			else
			{
				if (CbSynSipMsgBuildResp4Call(pCall->nTransactionID, 180, pNatAddr, dwNatPort, &p180Resp) != 0)
				{
					if (p180Resp != NULL)
					{
						CbSynSipMsgFree(p180Resp);
						p180Resp = NULL;
					}
					CbSipLogEx(ERR, "Call: build 180 fail in SipSetKB(call=0x%x)\n", hCall);
					return -1;
				}
				//+++start+++ added by ykf for DS-51027 客户使用SBO要实现两个功能 2017.01.03
				SynSipCallHandle pBindhCall;
				SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nBindCh, &pBindhCall);
				SipCall *pBindCall = (SipCall*)pBindhCall;
				if (Cfg.SipCfg.nDealMedia == 0)
				{//不处理媒体流，让2个终端直接通信
					if (pBindhCall != NULL && pBindCall->pRemoteSDPInfo != NULL)
					{
						nResult = CbSynSipMsgSetAudioSDP(p180Resp,pBindCall->pRemoteSDPInfo);
						CbSynSipSDPFreeResource(pBindCall->pRemoteSDPInfo);
						pBindCall->pRemoteSDPInfo = NULL;
					}
					else
					{
						CbSipLogEx(INFO1, "Call: SipSetKB 180 not sdp in make call(call=0x%x)\n",hCall);
					}

					if(0 != nResult)
					{
						CbSipLogEx(ERR, "Call: 180 add SDP fail in SipSetKB(call=0x%x)\n",hCall);
						CbSynSipMsgFree(p180Resp);
						p180Resp = NULL;
						return nResult;
					}
				}
				//+++end+++ added by ykf for DS-51027
				pCh->nSend100Rel = 0; //初始化0
				
			#if defined(SBC200) ||defined(SBC60) 
				if(pCh->bEnableSipSessionExpires)
			#else
				if(Cfg.SipCfg.bSipSessionExpiresEnable)
			#endif
					CbSynSipMsgSetSupported(p180Resp, "100rel,early-session,timer");
				else
					CbSynSipMsgSetSupported(p180Resp, "100rel,early-session");
			#if defined(SBC200) ||defined(SBC60) 
				if(pCh->bSendRel && pCall->InComInviteMsg != NULL)
			#else
				if(Cfg.SipCfg.IpCfg[nBid].nSend100rel && pCall->InComInviteMsg != NULL)
			#endif
				{
					CbSynSipMsgGetHeaderByName(pCall->InComInviteMsg, "Supported", 0, &Supported);
					if(Supported != NULL && Supported->hvalue != NULL && strstr(Supported->hvalue,"100rel") != NULL)
					{
						pCh->nSend100Rel = 1;
						CbSynSipMsgSetHeader(p180Resp, "Require", "100rel");
						sprintf(szRseq, "%d", ++pCall->nRSeqNum);
						CbSynSipMsgSetHeader(p180Resp, "RSeq", szRseq);
					}
				}
				nResult = CbSynSipMsgSendResp4Call(pCall->nTransactionID, 180, p180Resp);
				if(0 != nResult)
				{
					CbSipLogEx(ERR, "EC: send 180 fail in SipSetKB(call=0x%x)\n",hCall);				
					return -1;		
				}
			}
		}		
		else
		{
			nResult = CbSynSipMsgSendResp4Call(pCall->nTransactionID, 180, NULL);
			if(0 != nResult)
			{
				CbSipLogEx(ERR, "EC: send 180 fail in SipSetKB(call=0x%x)\n",hCall);				
				return -1;		
			}
		}
		//nResult = CbSynSipMsgSendResp4Call(pCall->nTransactionID, 180, NULL);
		//SipChSetCurrentState(pChObj, e_SIP_CHANNEL_USED, TRUE);
		SipCallSetCurrState(hCall,e_SIP_CALL_STATE_RINGING,e_CALL_REASON_REMOTE_INVITING,TRUE);
		break;
	case 2:
		nResult = CbSynSipMsgSendResp4Call(pCall->nTransactionID, 503, NULL);
		//SipChSetCurrentState(pChObj, e_SIP_CHANNEL_USED, TRUE);
		SipCallSetCurrState(hCall,e_SIP_CALL_STATE_IDLE,e_CALL_REASON_LOCAL_REJECT,TRUE);
		break;
	case 4:
		nBid = GetBoardId(pChObj->dwID);
		SipCallSetCurrState(hCall,e_SIP_CALL_STATE_RINGING,e_CALL_REASON_REMOTE_INVITING,TRUE);
		//+++ start add by ym for DS-42648 客户想要实现收到acm 触发183 收到第一个cpg触发180 收到第二个cpg 触发183 后面的cpg 不触发消息 2015/12/07
		if (CbSynSipMsgBuildResp4Call(pCall->nTransactionID, 180, pNatAddr, dwNatPort, &p180Resp) != 0)
		{
			if (p180Resp != NULL)
			{
				CbSynSipMsgFree(p180Resp);
				p180Resp = NULL;
			}
			CbSipLogEx(ERR, "Call: build 180 fail in SipSetKB(call=0x%x)\n", hCall);
			return -1;
		}
		pCh->nSend100Rel = 0; //初始化0
				
	#if defined(SBC200) ||defined(SBC60) 
		if(pCh->bEnableSipSessionExpires)
	#else
		if(Cfg.SipCfg.bSipSessionExpiresEnable)
	#endif
			CbSynSipMsgSetSupported(p180Resp, "100rel,early-session,timer");
		else
			CbSynSipMsgSetSupported(p180Resp, "100rel,early-session");

		nBid = GetBoardId(pChObj->dwID);
		
	#if defined(SBC200) ||defined(SBC60) 
		if(pCh->bSendRel && pCall->InComInviteMsg != NULL)
	#else
		if(Cfg.SipCfg.IpCfg[nBid].nSend100rel && pCall->InComInviteMsg != NULL)
	#endif
		{
			CbSynSipMsgGetHeaderByName(pCall->InComInviteMsg, "Supported", 0, &Supported);
			if(Supported != NULL && Supported->hvalue != NULL && strstr(Supported->hvalue,"100rel") != NULL)
			{
				pCh->nSend100Rel = 1;
				CbSynSipMsgSetHeader(p180Resp, "Require", "100rel");
				sprintf(szRseq, "%d", ++pCall->nRSeqNum);
				CbSynSipMsgSetHeader(p180Resp, "RSeq", szRseq);
			}
		}
		nResult = CbSynSipMsgSendResp4Call(pCall->nTransactionID, 180, p180Resp);
		if (0 != nResult)
		{
			CbSipLogEx(ERR, "EC: send 180 fail in SipSetKB(call=0x%x)\n", hCall);
			return -1;
		}
		//+++ end  add by ym for DS-42648 客户想要实现收到acm 触发183 收到第一个cpg触发180 收到第二个cpg 触发183 后面的cpg 不触发消息 2015/12/07
		break;
	case 5:
		//什么事情都不干，迁移下状态就好了
		SipCallSetCurrState(hCall,e_SIP_CALL_STATE_RINGING,e_CALL_REASON_REMOTE_INVITING,TRUE);
		break;
	default:
		break;

	}
	
//    LeaveCriticalSection(&csThreadLock);
    return nResult;
}
//+++ end +++ added by xudong for SGW,2013.01.24

extern int Sdp_Attr_CompPayload(int nPayload, char * a_att_value);
extern char* strlwr(char* str);
//对收到过INVITE的通道进行183预判，得出最终需要开启的编码格式和打包时长！
int SipVirtualSetKB(PCH_INFO pCh, int* pnCurrPayload, int *pnRtpPayload, int * pnPtime, int *pnAmrAlign)
{
	int nResult = 0;
	SynSipCallHandle	hCall = NULL;
	SipCall*			pCall = NULL;
	SipChannel*			pChObj = NULL;
	SynSDPMessage*		pRemoteSDP = NULL;
	int					dwRtpPort = 0;
	int					nBid = -1;
	SynFormatMessage*	p183Resp = NULL;
	SynSDPMessage*		pLocalSDP = NULL;
	ESipCallAudioFlag	nAudioStarted = e_SIP_CALL_AUDIO_CLOSED;
	char *				pNatAddr = NULL;
	DWORD				dwNatPort = 0;
	unsigned long 		ulLocalSipUsedEthPort = -1;  //本地 SIP 端口号， 用于发送消息时找 socket
	char *				pLocalSipUsedEthIp = NULL;	//本地网卡IP，用于发送消息时找 socket
	char                szLocalAddress[MAX_SIPIP_ADDR_LENGTH] = { 0 };
	char				szServerAddress[MAX_SIPIP_ADDR_LENGTH];
	StunAddress4		g_stunServerAdd;
	NatType				nreturn;
	bool				preservePort = false;
	bool				hairpin = false;
	StunAddress4		stunServerAdd;
	char *				pIP = NULL;
	struct in_addr inaddr;
	struct _tagStunReturnAddr ss;
	int					nIntranet = 1;//是否在同一个网段
	UCHAR				enc_flag = 0;
	UCHAR				enc11_value = 0;
	char				szRseq[100] = "";

	SynSDPConnection*	pLocalConn = NULL;
	SynSDPConnection*	pConnection = NULL;
	SynSDPMedia*		pLocalMed = NULL;
	SynSDPMedia*		pRemoteMed = NULL;
	SynSDPAttribute*	pRemoteAttr = NULL;
	char*				pTmpPayload = NULL;
	int					nAudioPort = 0;
	ESipMediaControlType nLocalAudioDirection = e_SYNSIP_MEDIATYPE_SENDRECV;
	ESipMediaControlType nRemoteAudioDirection = e_SYNSIP_MEDIATYPE_SENDRECV;

	int					nTvPostion = 0;
	char*				pTvStrPos = NULL;
	char				pTvBufferPayl[8] = { '\0' };
	int					nTvRemoteNum = 0;
	BOOL				bTvSetRemotePl = FALSE;
	SipCall*			pSipCall = NULL;
	int					nBCh = -1;
	RTPCodecSize sRtpCodecSize;		//added by netwolf for sc-5993
	int					nTempPayload = -1;
	SynSDPAttribute*	pRemoteAttrPtime = NULL;
	int					nPtime = -1;


	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();


	nResult = SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nAppCh, &hCall);
	if (0 != nResult)
	{
		CbSipLogEx(ERR, "LC: not found call in SipVirtualSetKB(chid=%04d)\n", pCh->nAppCh);
		return nResult;
	}
	pCall = (SipCall*)hCall;
	nResult = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCall->nAppCh, &pChObj);
	if (nResult != 0 || pChObj == NULL)
	{
		CbSipLogEx(ERR, "LC: channel(chid=%04d) is invalid in SipVirtualSetKB\n", pCall->nAppCh);
		return -1;
	}

	nBid = GetBoardId(pChObj->dwID);


	if (CbIsIPv6(pCall->szRemoteUri))
	{
		pLocalSipUsedEthIp = pNatAddr = Cfg.SipCfg.szSipIPV6Array[pChObj->nIPId];
		strncpy(szLocalAddress, Cfg.SipCfg.szSipIPV6Array[pChObj->nIPId], MAX_SIPIP_ADDR_LENGTH);
	}
	else
	{
		nIntranet = JudgeStunIntranet(pCall->szRemoteUri, Cfg.SipCfg.szSipIPArray[pChObj->nIPId], Cfg.SipCfg.szSubnetArray[pChObj->nIPId]); 
		if(1 == Cfg.SipCfg.nEnableNatArray[pChObj->nIPId] && Cfg.SipCfg.szMapIPArray[pChObj->nIPId] != '\0' && (1 == Cfg.SipCfg.nAlwaysMapAddr || 0 == nIntranet))
		{
			pNatAddr = Cfg.SipCfg.szMapIPArray[pChObj->nIPId];
			strncpy(szLocalAddress, Cfg.SipCfg.szMapIPArray[pChObj->nIPId], MAX_SIPIP_ADDR_LENGTH);
		}
		else
		{
			pNatAddr = Cfg.SipCfg.szSipIPArray[pChObj->nIPId];
			strncpy(szLocalAddress, Cfg.SipCfg.szSipIPArray[pChObj->nIPId], MAX_SIPIP_ADDR_LENGTH);
		}
		pLocalSipUsedEthIp = Cfg.SipCfg.szSipIPArray[pChObj->nIPId];
	}
	
	if (pChObj->nSipTransportProtocol == 2)
	{
		ulLocalSipUsedEthPort = dwNatPort = Cfg.SipCfg.dwSipTlsPort;
	}
	else
	{
		ulLocalSipUsedEthPort = dwNatPort = Cfg.SipCfg.dwSipPortArray[pChObj->nPortId];
	}

	/*+++start added by ym for DS-43236 2016/01/05*/
	if (Cfg.SipCfg.nIsUsedRport != 0 && CbSynSipLearnedAddrByRport(pLocalSipUsedEthIp, ulLocalSipUsedEthPort) != 0)
	{//rport 功能
		dwNatPort = CbSynSipGetLearnedPort(pLocalSipUsedEthIp, ulLocalSipUsedEthPort);
		CbSynSipGetLearnedAddr(pLocalSipUsedEthIp, ulLocalSipUsedEthPort, Cfg.SipCfg.szLearnedIp, MAX_SIPIP_ADDR_LENGTH);
		pNatAddr = Cfg.SipCfg.szLearnedIp;
	}
	/*+++end added by ym for DS-43236 2016/01/05*/

	dwRtpPort = g_pSipCardMgr->pRTPPortRangeFor2561B[nBid]->GetPort(GetBChId(pCall->nAppCh));		//changed by netwolf for sc-5993
	if (CbSynSipMsgBuildResp4Call(pCall->nTransactionID, 183, pNatAddr, dwNatPort, &p183Resp) != 0)
	{
		if (p183Resp != NULL)
		{
			CbSynSipMsgFree(p183Resp);
			p183Resp = NULL;
		}
		CbSipLogEx(ERR, "Call: build 183 fail in SipVirtualSetKB(call=0x%x)\n", hCall);
		return -1;
	}
	
	if (pCall->szRemoteSdpAaudioIp[0] != 0)
	{
		nResult = CbSynSipSDPBuildCallResp(nBid, pCall->nDialogID, szLocalAddress, dwRtpPort, p183Resp, -1, pCall->nSrtpCryptoSize, pCall->srtpcrypto_generate);

		Cfg.SipCfg.IpCfg[nBid].nRtpPort = dwRtpPort;
		pCall->nLocalSdpAudioPort = dwRtpPort;
		if (0 != nResult)
		{
			CbSipLogEx(ERR, "Call: add SDP fail in SipSetKB(call=0x%x)\n", hCall);
			CbSynSipMsgFree(p183Resp);
			p183Resp = NULL;
			return nResult;
		}
		if (NULL != p183Resp)
		{
			pLocalSDP = CbSynSipSDPGetInfoFromMsg(p183Resp);
		}
		pRemoteSDP = CbSynSipSDPGetRemoteInfoFromID(pCall->nDialogID);


		if (NULL != pLocalSDP && NULL != pRemoteSDP)
		{
						
			/////////////////////////////////////////////////////////////////////////////////////////

			// 2. 获得远端SDP内容的M行信息
			pRemoteMed = CbSynSipSDPGetMediaInfo(pRemoteSDP);
			if (pRemoteMed == NULL || pRemoteMed->m_port == NULL)
			{
				CbSipLogEx(ERR, "EC: get media fail by remote in SipUtilsStartMediaStreams\n");
				nResult = -1;
				goto SDP_ERROR;
			}

			// 3. 获得远端SDP内容的C行信息
			pConnection = CbSipSDPGetConnection(pRemoteSDP);
			if (pConnection == NULL || pConnection->c_addr == NULL)
			{
				CbSipLogEx(ERR, "EC: get c line fail by remote in SipUtilsStartMediaStreams\n");
				nResult = -1;
				goto SDP_ERROR;
			}
#ifdef OCT_LINUX
			pLocalConn = CbSipSDPGetConnection(pLocalSDP);
			if (pLocalConn == NULL || pLocalConn->c_addr == NULL)
			{
				CbSipLogEx(ERR, "EC: get c line fail by local in SipUtilsStartMediaStreams\n");
				nResult = -1;
				goto SDP_ERROR;
			}
#endif


			// 5. 获得本端SDP的M行信息
			pLocalMed = CbSynSipSDPGetMediaInfo(pLocalSDP);
			if (pLocalMed != NULL && pLocalMed->m_port != NULL)
				nAudioPort = atoi(pLocalMed->m_port);


			// 6. 以被叫的Payload为搜索基础，创建语音流
			if ((NULL != pLocalMed) && (nAudioPort>0))
			{
				pTmpPayload = (char*)CbSynSipCommonListGetElement(&pLocalMed->m_payloads, 0);

				// 7. 对Call进行赋值,包括"Payload值、Media的方向"

				//设置当前会话使用的Audio格式，该值为标准RTP Payload值
				if (NULL != pTmpPayload)
				{
					nTempPayload = atoi(pTmpPayload);
					if (nTempPayload >= 0 && nTempPayload < 128)
					{//动态或静态编码payload
						int nPos2 = 0;
						do
						{
							pRemoteAttr = (SynSDPAttribute*)CbSynSipCommonListGetElement(&pRemoteMed->a_attributes, nPos2);
							if (NULL == pRemoteAttr)
							{//只有动态编码格式才进来。
								if (nTempPayload>95)
									nTempPayload = -1;
								break;
							}

							if (0 == CbSynSipCommonStrncasecmp(pRemoteAttr->a_att_field, "rtpmap", 6))
							{
								if (NULL != pRemoteAttr->a_att_value && Sdp_Attr_CompPayload(nTempPayload, pRemoteAttr->a_att_value) == 1)
								{
									strlwr(pRemoteAttr->a_att_value);
									if (strstr(pRemoteAttr->a_att_value, "amr") != NULL)
									{
										nTempPayload = 96;
									}
									else if (strstr(pRemoteAttr->a_att_value, "ilbc") != NULL)
									{
										nTempPayload = 98;
									}
									else if (strstr(pRemoteAttr->a_att_value, "silk") != NULL)
									{
										nTempPayload = 100;
										if (strstr(pRemoteAttr->a_att_value, "8000") != NULL)
											nTempPayload = 103;
									}
									else if (strstr(pRemoteAttr->a_att_value, "opus") != NULL)
									{
										nTempPayload = 102;
										if (strstr(pRemoteAttr->a_att_value, "8000") != NULL)
											nTempPayload = 104;
									}
									//+++ start add by ym for DS-40643 ptime自适应 2015/11/05
									pRemoteAttrPtime = (SynSDPAttribute*)CbSynSipCommonListGetElement(&pRemoteMed->a_attributes, nPos2 + 1);
									if (pRemoteAttrPtime != NULL && 0 == CbSynSipCommonStrncasecmp(pRemoteAttrPtime->a_att_field, "ptime", 5))
									{
										nPtime = atoi(pRemoteAttrPtime->a_att_value);
									}
									//+++ end add by ym for DS-40643 ptime自适应 2015/11/05	

									//根据协商得到的最终远端的amr payload值，得到远端amr的字节对齐属性，并传递给oct！
									if (nTempPayload == 96)
									{
										if (pRemoteAttrPtime != NULL && 0 == CbSynSipCommonStrncasecmp(pRemoteAttrPtime->a_att_field, "fmtp", 4))
										{
											if (strstr(pRemoteAttrPtime->a_att_value, "octet-align=1") == NULL) //不支持的amr对齐格式要跳过这种amr！
											{
												*pnAmrAlign = 0;
											}
											else
											{
												*pnAmrAlign = 1;
											}
										}
									}
									break;
								}
							}
							nPos2++;
						} while (pRemoteAttr != NULL);
					}
					*pnCurrPayload = nTempPayload;
					*pnRtpPayload = atoi(pTmpPayload);
					//+++ start add by ym for DS-40643 ptime自适应 2015/11/05
					*pnPtime = nPtime;
					//+++ end add by ym for DS-40643 ptime自适应 2015/11/05	
					CbSipLogEx(INFO1, "EC:SipVirtualSetKB get nCurrPayload=%d\n", *pnCurrPayload);
				}

				// 8. 获得远端SDP信息中telephone-event的payload号码
				do
				{
					pRemoteAttr = (SynSDPAttribute*)CbSynSipCommonListGetElement(&pRemoteMed->a_attributes, nTvPostion);
					if (NULL == pRemoteAttr)
					{
						nTvRemoteNum = 101; //如果没有，设置成默认值101
						break;
					}

					// 如果找到telephone-event信息，获得其使用的payload值
					if (0 == CbSynSipCommonStrncasecmp(pRemoteAttr->a_att_field, "rtpmap", 6))
					{
						if (NULL != pRemoteAttr->a_att_value)
						{
							pTvStrPos = strstr(pRemoteAttr->a_att_value, "telephone-event/8000");
							if (NULL != pTvStrPos)
							{
								nTvPostion = pTvStrPos - pRemoteAttr->a_att_value;
								strncpy(pTvBufferPayl, pRemoteAttr->a_att_value, nTvPostion);
								pTvBufferPayl[nTvPostion - 1] = '\0'; //Is breakspace
								nTvRemoteNum = atoi(pTvBufferPayl);
								break;
							}
						}
					}
					nTvPostion++;
				} while (pRemoteAttr != NULL);


				// 9. 检查获得的TV值是否符合RTP协议要求
				if (nTvRemoteNum>95 && nTvRemoteNum<128)
				{
					bTvSetRemotePl = TRUE;
				}
				if (!bTvSetRemotePl)
					nTvRemoteNum = 0;

				// 10. 启动语音流开始工作
				//HwActiveRtpSession(nBid, pChInfo->octid, nBCh, pSipCall->nCurrPayload, pSipCall->nRtpPayload, pSipCall->nPtime, nAmrAlign);
			}

		}

	////////////////////////////////////////////////////////////////////////////////////////////////////////
	}
SDP_ERROR:
	if (p183Resp != NULL)
	{
		CbSynSipMsgFree(p183Resp);
		p183Resp = NULL;
	}

	if (NULL != pRemoteSDP)
	{
		CbSynSipSDPFreeResource(pRemoteSDP);
		pRemoteSDP = NULL;
	}
	if (NULL != pLocalSDP)
	{
		CbSynSipSDPFreeResource(pLocalSDP);
		pLocalSDP = NULL;
	}

	return nResult;
}




int	SipGetChCallDirection(int nCh,int* pnDirection)
{
	SipChannel*	pSipCh = NULL;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	SipChMgrFindCh(g_pSipCardMgr->hChMgr, nCh, &pSipCh);
	if (pSipCh == NULL)
	{
		return -1;
	}
	*pnDirection = pSipCh->nDirection;
	if(*pnDirection < 0)
		*pnDirection = 2;
	return 0;
}
int SipIcSubScribe(PCH_INFO pCh, LPCSTR lpPhoNum)
{
	int 						nBid=-1;
	int 						result=0;
	char 						szLocalIdentity[MAX_SIPIP_ADDR_LENGTH];
	osip_message_t * 			pSubscribeMsg = NULL;
	char						strFrom[MAX_SIPIP_ADDR_LENGTH] = {'\0'};
	char						strTo[MAX_SIPIP_ADDR_LENGTH] = {'\0'};
	int							nCurRegId = 0;	
	SipChannel*					pChObj = NULL;
	char						szServerAddress[MAX_SIPIP_ADDR_LENGTH];
	ESynCardType				eCardType = UNKNOWN_CARD_TYPE;
	unsigned long 				ulLocalSipUsedEthPort = -1;  //本地 SIP 端口号， 用于发送消息时找 socket
	char *						pLocalSipUsedEthIp = NULL;	//本地网卡IP，用于发送消息时找 socket
	
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();	
	nBid = GetBoardId(pCh->nAppCh);
	eCardType = SIPGetBoardType(nBid);
	if(eCardType == UNKNOWN_CARD_TYPE)
	{
		CbSipLogEx(ERR, "LC:This Card Is not a IP Card(BoardID=%d)\n",nBid);
		return -1;
	}
	
	if(SipGetLocalIdentity(pCh->nAppCh, szLocalIdentity) != 0)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg,"SubScribe Failure(ch=%d)",pCh->nAppCh);		
		return -1;
	}
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pChObj);
	if(result!=0 || pChObj==NULL)
	{
		CbSipLogEx(ERR, "LC: channel(chid=%04d) is invalid in SipCallLegDialOut\n",pCh->nAppCh);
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
	
	
	if(nCurRegId > 0)
	{
		if(TRUE == TransportISIpV4(lpPhoNum)) 
		{
			CbSynSipCommonUpdateUriScheme(lpPhoNum, strTo);
		}
		else
		{
			CbSynSipCommonUpdateHostScheme(lpPhoNum, szServerAddress, strTo);
		}
	}
	else
	{
		CbSynSipCommonUpdateUriScheme(lpPhoNum, strTo);
	}
	
	CbSynSipCommonUpdateUriScheme(szLocalIdentity, strFrom); 
	
	
	if(CbSynSipCommonCheckUrl(strFrom) != 0)
	{
		return -1;
	}
	
	if(CbSynSipCommonCheckUrl(strTo) != 0)
	{				
		return -1;
	}

	if (CbIsIPv6(lpPhoNum))
	{
		pLocalSipUsedEthIp = Cfg.SipCfg.szSipIPV6Array[pChObj->nIPId];
	}
	else
	{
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
	
	
	CbSynSipSubscribeBuildInitialRequest(nBid,&pSubscribeMsg,strTo,strFrom,NULL,"dialog",100, pLocalSipUsedEthIp, ulLocalSipUsedEthPort);
	CbSynSipSubscribeSendInitialRequest(pSubscribeMsg);
	
	
	return 0;
}
/***********************************************************************
函数名:SipIcChkAutoDial
函数功能:获取呼叫状态
入参:pCh:通道信息
出参:
返回值:-1:出错,>=0 呼叫状态
修改人和日期:qiweiguang,20081229
备注:
*/
WORD SipIcChkAutoDial(PCH_INFO pCh)
{
	DWORD dwResult = -1;
	dwResult = ChkAutoDial(pCh);
	return dwResult;
}
/***********************************************************************
函数名:SipIcSetTxUserName
函数功能:设置SIP URI里的UserName字段
入参:ch:通道号,pszUserName:UserName字段
出参:
返回值:-1:出错,>=0 输入参数pszUserName的长度
修改人和日期:qiweiguang,20081225
备注:只能在非注册的情况下，在发起呼叫前使用 sc-2117
*/
int SipIcSetTxUserName(PCH_INFO pCh, LPCSTR pszUserName)
{
	int			result = 0;
	int 			iResult = -1;
	SipChannel*	pSipCh = NULL;
	BOOL		bEnChannelUserName = FALSE;/*UserName是否需要被指定*/
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();	
	
	/* If Second Param  is NULL, Mean User Clear the Tx Caller */
	if(NULL == pszUserName)
	{
		iResult = 0;
		bEnChannelUserName = FALSE;
	}
	else
	{
		iResult = strlen(pszUserName);
		bEnChannelUserName = TRUE; 
	}
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	/* Locate the Channel in ChMgr */
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipCh);
	if(0!=result || NULL==pSipCh)
	{
		//pszUserName[0] = '\0';
		wErrorCode = C_ERROR_INVALID_APPCH;
		wsprintf(szSsmErrMsg, "Not Found the Channel");	
		return -1;
	}
	
	/*Add by qiweiguang 当板卡或者通道注册的时，该函数无效20090105 SC-2117*/
	if(pSipCh->SipChRegInfo.nChRegId >0 && 1 != Cfg.SipCfg.nSetUsername)	//modified by xudong for sc-5333, 2011.12.29
	{
		//pszUserName[0] = '\0';
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "The Channel is Registered");
		return -1;
	}
	/*add end*/
	CbSynSipCommonMutexLock(pSipCh->pChanLock);
	
	if( e_SIP_CHANNEL_UNUSABLE == pSipCh->eState || e_SIP_CHANNEL_UNINITIALIZE == pSipCh->eState
		|| e_SIP_CHANNEL_REGFAILED == pSipCh->eState)
	{
		CbSynSipCommonMutexUnLock(pSipCh->pChanLock);		
		CbSipLogEx(ERR, "Ch: the channel is unusable(ChObj=0x%x)\n",pSipCh);		
		return -1;
	}
	
	if(bEnChannelUserName)
	{
		if(NULL == pszUserName)
		{
			CbSynSipCommonMutexUnLock(pSipCh->pChanLock);
			CbSipLogEx(ERR, "Ch: the username string is null(chid=%04d)\n",pSipCh->dwID);
			return -1;
		}
		else
		{
			CbSynSipCommonStrncpy((pSipCh->szUserName), pszUserName, MAX_SIPIP_ADDR_LENGTH-1);
		}
	}
	
	pSipCh->bEnUserNameStr = bEnChannelUserName;
	CbSynSipCommonMutexUnLock(pSipCh->pChanLock);
	return iResult;
}

/*by qiweiguang sc-2325*/
int SipIcGetReferState(PCH_INFO pCh)
{
	int				 result = 0;
	SipChannel*		 pSipChObj = NULL;
	ESipCallState	 eCallState = e_SIP_CALL_STATE_IDLE;
	ESipReferState   eSipReferState = e_SIP_REFER_STATE_IDLE;
	SynSipCallHandle hCall = NULL;
	ESipChState		 eSipChState;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	/* Locate the Channel in ChMgr */
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipChObj);
	if(0 != result || NULL==pSipChObj)
		return -1;
	
	/* Get the Channel State in Current */
	eSipChState = SipChGetCurrentState(pSipChObj, FALSE);
	switch(eSipChState) 
	{
	case e_SIP_CHANNEL_IDLE:
	case e_SIP_CHANNEL_LOCK:
	case e_SIP_CHANNEL_UNUSABLE:
	case e_SIP_CHANNEL_REGFAILED:
	case e_SIP_CHANNEL_UNINITIALIZE:
	case e_SIP_CHANNEL_HOLD:
		return e_SIP_REFER_STATE_UNUSABLE;
	}
	
	/* Locate Active Call Object */
	result = SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nAppCh, &hCall);
	if(0 != result || NULL == hCall)
		return -1;
	
	/* Get the CallObj State in Current */
	if(SipCallGetReferState(hCall, &eSipReferState) != 0)
	{
		return -1;
	}	
	/* Change State to A3 Call State */
	return eSipReferState;
	
}
/*add end*/

int SipIcSetIpAddr(PCH_INFO pCh,LPCSTR pszIPAddr)
{
	int nReturn = -1;
	int nLen;
	SipChannel*	pSipCh = NULL;
	BOOL		bEnChannelIPAddr = FALSE;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	if(NULL == pszIPAddr)
	{
		nLen = 0;
		bEnChannelIPAddr = FALSE;
	}
	else
	{
		nLen = strlen(pszIPAddr);
		bEnChannelIPAddr = TRUE; 
	}
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	/* Locate the Channel in ChMgr */
	nReturn = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipCh);
	if(0 != nReturn || NULL == pSipCh)
	{
		//pszIPAddr[0] = '\0';
		wErrorCode = C_ERROR_INVALID_APPCH;
		wsprintf(szSsmErrMsg, "Not Found the Channel");	
		return -1;
	}

	
	if(pSipCh->SipChRegInfo.nChRegId >0 || Cfg.SipCfg.IpCfg[pCh->nBId].nRegId > 0)
	{
		//pszIPAddr[0] = '\0';
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "The Channel or Board is Registered");
		CbSipLogEx(ERR, "[SetIpFlag]The Channel or Board is Registered\n");
		return -1;
	}
	CbSynSipCommonMutexLock(pSipCh->pChanLock);

	if( e_SIP_CHANNEL_UNUSABLE == pSipCh->eState || e_SIP_CHANNEL_UNINITIALIZE == pSipCh->eState
		|| e_SIP_CHANNEL_REGFAILED == pSipCh->eState)
	{
		CbSynSipCommonMutexUnLock(pSipCh->pChanLock);		
 		CbSipLogEx(ERR, "Ch: the channel is unusable(ChObj=0x%x)\n",pSipCh);		
		return -1;
	}

	if(bEnChannelIPAddr)
	{
		if(NULL == pszIPAddr)
		{
			CbSynSipCommonMutexUnLock(pSipCh->pChanLock);
			CbSipLogEx(ERR, "Ch: the username string is null(chid=%04d)\n",pSipCh->dwID);
			return -1;
		}
		else
		{
			CbSynSipCommonStrncpy((pSipCh->szNewIPAddr), pszIPAddr, MAX_SIPIP_ADDR_LENGTH-1);
		}
	}
	
	pSipCh->bEnIpAddr = bEnChannelIPAddr;
	CbSynSipCommonMutexUnLock(pSipCh->pChanLock);
	return nLen;

}

int SipIcSetDscpCtrl(PVOID pDscpCtrl)
{
#define VALID_DSCP_VALUE(x)											\
	if (x < 0 || x > 63 )											\
	{																\
		wsprintf(szSsmErrMsg, "Illegal value of dscp(%d)\n", x);	\
		return -1;													\
	}

	PDscpControl pDscp = (PDscpControl)pDscpCtrl;

	if (!pDscp)
	{
		wsprintf(szSsmErrMsg, "Argument pDscpCtrl can not be null\n");
		return -1;
	}

	VALID_DSCP_VALUE(pDscp->nNetCtrl);
	VALID_DSCP_VALUE(pDscp->nRtpCtrl);
	VALID_DSCP_VALUE(pDscp->nSipCtrl);

	if (pDscp->bEnableDscp == FALSE)
	{
		memset(&Cfg.SipCfg.DscpCtrl, 0x0, sizeof(DscpControl));
#ifdef S905X_LINUX
		HwSetDSCP(0);
#endif
	}
	else
	{
	memcpy(&Cfg.SipCfg.DscpCtrl, pDscp, sizeof(DscpControl));
#ifdef S905X_LINUX
		HwSetDSCP(pDscp->nRtpCtrl);
#endif
	}
	return CbSynSipSetDscpCtrl(pDscp);
}

//+++START+++ added by netwolf for SC-3015
int	SipIcGetBoardRegStatus(int nBId,LPSTR pszRegFailInfo)
{
	if (nBId < 0 || nBId >= Cfg.nTotalBoards)
	{
		wsprintf(szSsmErrMsg,"Board Id [%d] is not a Valid ID !!\n", nBId);
		return -1;
	}

	if (Board[nBId].pCh->nHwChType != SIP_CH)
	{
		wsprintf(szSsmErrMsg,"Board[%d] is not a SIP Board!!\n",nBId);
		return -1;
	}
	if(Cfg.SipCfg.IpCfg[nBId].isUpdateRegister && Cfg.SipCfg.IpCfg[nBId].nRegId > 0)
		return Cfg.SipCfg.IpCfg[nBId].nRegId;
	else
	{
		if(pszRegFailInfo != NULL)
			strcpy(pszRegFailInfo,Cfg.SipCfg.IpCfg[nBId].szRegFailedInfo);
		return -1;
	}
}
int	SipIcGetChRegStatus(int nChId,LPSTR pszRegFailInfo)
{
	SipChannel*	pSipCh = NULL;

	if(!ValidateAppCh(nChId)) return -1;
	PCH_INFO pCh = &Board[pAppCh[nChId].nBId].pCh[pAppCh[nChId].nBCh];
	
	if (pCh->nHwChType != SIP_CH)
	{
		wsprintf(szSsmErrMsg,"Channel[%d] is not a SIP Channel!!\n",nChId);
		return -1;
	}	
	SipChMgrFindCh(g_pSipCardMgr->hChMgr, nChId, &pSipCh);

	if(SipChGetCurrentState(pSipCh, FALSE) == e_SIP_CHANNEL_REGING
		|| SipChGetCurrentState(pSipCh, FALSE) == e_SIP_CHANNEL_REGFAILED)
	{
		if(pszRegFailInfo != NULL)
			strcpy(pszRegFailInfo,pSipCh->SipChRegInfo.szChRegFaileInfo);
		return -1;
	}
	return pSipCh->SipChRegInfo.nChRegId;
}
//+++ END +++ added by netwolf for SC-3015
//+++start+++ added by netwolf for ipcard 注册中
void SipChangeState()
{
	int i = 0;
	for (i = 0; i < Cfg.nTotalBoards; i++)
	{
		if(SIPGetBoardType(i) == UNKNOWN_CARD_TYPE)
		{
			continue;
		}
		if(Cfg.SipCfg.IpCfg[i].bRegister)
			SipChMgrSetChannelsState(i, e_SIP_CHANNEL_REGING);
	}

}
//+++ end +++ added by netwolf for ipcard 注册中

int SipIcGetStunPublicIP(int nBid,unsigned short nLocalPort,int nStunServerPort, char *pstrStunServer,StunAddress4 *stunServerAdd,int flag)
{
	NatType nreturn;
	ESynCardType eCardType = UNKNOWN_CARD_TYPE;
	bool preservePort = false;
	bool hairpin = false;
	StunAddress4 g_stunServerAdd;
	struct _tagStunReturnAddr ss;
	char *pIP = NULL;
	struct in_addr inaddr;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	stunServerAdd->addr = inet_addr(Cfg.SipCfg.szSipIP);;
	stunServerAdd->port = 0;
	nreturn = StunTypeUnknown;
	if(flag > StunTypeFailure)
	{
		flag = StunTypeFailure;
	}
	CbSipLogEx(INFO1, "GetStunPublicIP(%d,%d,%d,%s,%d)\n",nBid,nLocalPort,nStunServerPort,pstrStunServer,flag);
#ifdef OCT_LINUX
	CbstunParseServerName(pstrStunServer,&g_stunServerAdd);
	CbSipLogEx(INFO1, "GetStunPublicIP(%d)\n",g_stunServerAdd.port);
	nreturn = CbstunNatType(&g_stunServerAdd,false,&preservePort,&hairpin,nLocalPort,stunServerAdd,flag);
	if(0 != flag)
	{
		nreturn = (NatType)flag;
	}
#else
	eCardType = SIPGetBoardType(nBid);
	switch(eCardType)
	{
	case SHN_32A_SIP:
		CbstunParseServerName(pstrStunServer,&g_stunServerAdd);
		CbSipLogEx(INFO1, "GetStunPublicIP(%d)\n",g_stunServerAdd.port);
		nreturn = CbstunNatType(&g_stunServerAdd,false,&preservePort,&hairpin,nLocalPort,stunServerAdd,flag);
		if(0 != flag)
		{
			nreturn = (NatType)flag;
		}
		break;
	case SHN_240B_SIP:
		ss= CbM537STUNGetPublicIP(nBid,(DWORD)nLocalPort,nStunServerPort,pstrStunServer,flag);
		stunServerAdd->port = ss.stunport;
		stunServerAdd->addr = ss.stunAddr;
		nreturn = (NatType)ss.nattype;
		break;
	default:
		Cfg.SipCfg.IpCfg[nBid].nRTPNatType = 0;
		return 0;
	}
#endif
	if((StunTypeUnknown == nreturn) || (StunTypeFailure == nreturn) /*|| (StunTypeOpen == nreturn)*/ ||(StunTypeBlocked == nreturn))
	{
		Cfg.SipCfg.IpCfg[nBid].nRTPNatType = 0;
	}
	else
	{
		Cfg.SipCfg.IpCfg[nBid].nRTPNatType = nreturn;
	}
	inaddr.s_addr = ntohl(stunServerAdd->addr);
	pIP = inet_ntoa(inaddr);
	printf("*****stunip=%s*******\n",pIP);
	strncpy(Cfg.SipCfg.IpCfg[nBid].szRTPStunPublicIP,pIP,strlen(pIP));
	return nreturn;
}

int SipGetPendingReason(int ch)
{
	SipChannel*	pSipCh = NULL;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();	
	if(!ValidateAppCh(ch)) return -1;
	if(NULL == g_pSipCardMgr)
	{
		CbSipLogEx(ERR, "Sip Mgr is NULL \n");
		return -1;
	}
	if(NULL == g_pSipCardMgr->hChMgr)
	{
		CbSipLogEx(ERR, "Sip Ch Mgr is NULL \n");
		return -1;
	}
	SipChMgrFindCh(g_pSipCardMgr->hChMgr, ch, &pSipCh);
	
	return pSipCh->nSipPendingReason;
}

int	GetSipDriverVersion(char *pSipDriverVersion)
{
#ifdef OS_MSWIN
	HMODULE hModule;
    CHAR cSzFilePath[_MAX_PATH];
    DWORD dwVerInfoSize;
    DWORD dwDummyHandle; 
    LPSTR lpVersion;
    VS_FIXEDFILEINFO *pVersionInfo = NULL;
    UINT dwVersionInfoLen;
    LPVOID lpVi;
	
    hModule  = GetModuleHandle("shp_a3.dll");
	
    if (hModule == NULL)
    {
        wsprintf(szSsmErrMsg, "file named shp_a3 is not find, please check!");
        return -1;
    }
	
    dwVerInfoSize = GetModuleFileName(hModule, cSzFilePath, sizeof(cSzFilePath) / sizeof(cSzFilePath[0]));
	
    if (dwVerInfoSize <= 0)
    {
        return -1;
    }
	
    //get file version
    dwVerInfoSize = GetFileVersionInfoSize(cSzFilePath, &dwDummyHandle);
	
    if (dwVerInfoSize <= 0)
    {
        return -1;
    }
	
    lpVersion = (LPSTR) malloc(dwVerInfoSize);
	
    if (!GetFileVersionInfo(cSzFilePath, 0, dwVerInfoSize, lpVersion))
    {
		free(lpVersion); //add by liyue for sc-5766 2011-1-18
        return -1;
    }
	
    if (!VerQueryValue(lpVersion, "\\", &lpVi, &dwVersionInfoLen))
	{
		free(lpVersion); //add by liyue for sc-5766 2011-1-18
        return -1;
	}
    pVersionInfo = (VS_FIXEDFILEINFO*)lpVi;
	sprintf(pSipDriverVersion,"Synway/%d.%d.%d.%d",
			(UCHAR)HIWORD(pVersionInfo->dwFileVersionMS),
			(UCHAR)LOWORD(pVersionInfo->dwFileVersionMS),
			(USHORT)HIWORD(pVersionInfo->dwFileVersionLS),
			(USHORT)LOWORD(pVersionInfo->dwFileVersionLS));
	free(lpVersion); //add by liyue for sc-5766 2011-1-18	
#endif
#ifdef OS_LINUX
	sprintf(pSipDriverVersion,"Synway/%d.%d.%d.%d",
			DRIVER_VERSION_MAJOR,
			DRIVER_VERSION_MINOR,
			DRIVER_VERSION_REVISION,
			DRIVER_VERSION_BUILD);

#endif
    return 0;
}
//+++start+++ added by dwf for DS-5187 ,2011.12.12	
int SipIcIpGetBoardMacAddr(int boardID, PUCHAR pucBoardMacAddr)
{
	return CbIpGetBoardMacAddr(boardID, pucBoardMacAddr);
}
//+++ end +++ added by dwf for DS-5187 ,2011.12.12

//+++start+++ added by dwf for DS-7229,2012.02.23
int SipIcGetSDPMessage(PCH_INFO pCh, LPSTR szSDPMsg, int *pSize)
{
	int					result = 0;
	SynSipCallHandle	hCall = NULL;
	SipChannel*			pSipChObj = NULL;
	SipCall *			pCall = NULL;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	/* Locate Active Call Object */
	result = SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nAppCh, &hCall);
	if(0!=result || NULL==hCall)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "Operation not supported");
		return -1;
	}

	pCall = (SipCall*)hCall;
	if (NULL == pCall->szRemoteSDPMsg)
	{
		CbSipLogEx(ERR, "This Sip Channel don't support getting SDP message\n");
		return -1;
	}

	if (NULL == szSDPMsg || NULL == pSize)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "Parameter is NULL");
		return -1;
	}
	else
	{
		*pSize = pCall->nSDPLength;
		memcpy((LPSTR*)szSDPMsg, (LPSTR*)(pCall->szRemoteSDPMsg), pCall->nSDPLength +1);
	}

	return 0;
}
//+++ end +++ added by dwf for DS-7229,2012.02.23

void SetSipSyslogLevel(int nLevel)
{
	CFG_SIP	SipCfg;

	switch(nLevel)
	{
	case 3:
		SipCfg.dwSipDebugLevel = 2;
		break;
	case 4:
		SipCfg.dwSipDebugLevel = 3;
		break;
	case 6:
		SipCfg.dwSipDebugLevel = 7;
		break;
	default:
		SipCfg.dwSipDebugLevel = 0;
	}

	//add to rtp syslog by ym 2014/09/04
	Cfg.SipCfg.dwSipDebugLevel = SipCfg.dwSipDebugLevel;
	SipCfg.nRtp2833Payload = -1;//用于动态设置

	CbSynSipStackInit(&SipCfg);
}
//+++START+++added by gb for DS-41134 增加平均通话时长，invite速率
int SipTrunkGetInviteNum(char* szRemoteHost)
{
	int nResult = 0;
	nResult = CbSynSipGetTrunkInviteNum(szRemoteHost);
	return nResult;
}
//+++END+++added by gb for DS-41134 增加平均通话时长，invite速率
int SipIcSetTrunkAudioCodec(int nIndex, unsigned int nCodecCount, int *nAudioCodec, int *nCodecTime, char* szIP, char *szOutBoundIP, char *szRegister, char *szRealm, int bSipEnableEncrypt, unsigned char *ucEncryptkey)
{
	int nResult = -1;
	nResult = CbSynSipSetTrunkAudioCodec(nIndex, nCodecCount, nAudioCodec, nCodecTime, szIP, szOutBoundIP, szRegister, szRealm, bSipEnableEncrypt, ucEncryptkey);
	return nResult;
}

int SipGetIPbyDomainName(char *DomainName, char *IPAddress)
{
	int nResult = 0;
	nResult = CbSynSipGetIPbyDomainName(DomainName, IPAddress);
	return nResult;
}
void    SipIcSetSipChUnusableFor905x()
{
	SipChannelMgr* pChMgr = g_pSipCardMgr->hChMgr;
	SipChannel*	   pSipCh = NULL;
	list<SipChannel*>::iterator	iter;
	for(iter = pChMgr->lstChannel.begin(); iter != pChMgr->lstChannel.end(); iter++)
	{
		pSipCh = *iter;
		if (pSipCh->dwID >= 1024)//512路以及以后的通道全部设置成不可用状态
		{
			SipChSetCurrentState(pSipCh,e_SIP_CHANNEL_UNUSABLE,TRUE);
		}
	}
}
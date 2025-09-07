/* SipLogical.cpp */

#include "SipLogical.h"
#include "SipObjects.h"
#include "SipMedia.h"
#include "shssm.h"
#include "SipExport.h"
#include "../adapter-octvoc/octvoc_source/Common.h"
#include "../adapter.pci_usb-shdpci_shdusb/HwFax.h"

SipCardManager*	g_pSipCardMgr = NULL;
BOOL			g_bSipStackStart = FALSE;	//added by netwolf SIP协议栈是否启动成功判断不准确
DWORD			g_dwReferDid = 0;
CRITICAL_SECTION csSipGlobalLock;  //added by netwolf for sc-5148,2010.08.18

typedef int (CALLBACK  *LPFNSIPEVENTCALLBACKA)(osip_event_t* pEvent);
LPVOID   g_lpfnSipEventCallback=NULL;

typedef int (CALLBACK  *GETSIPTRUNKREGUSERINFOCALLBACKA)(char *szUserName, char *addr);
LPVOID	 g_getSipTrunkRegUserInfoCallback=NULL;

//===================########  Common Functions  ########===================//
extern bool BuildBind_Remote(int octid, int remoteoctid, int nCh, unsigned long ulRemoteIP, unsigned short usRemotePort, unsigned char enc_flag, unsigned char enc11_value, int nIPId);
extern bool BuildBind_Remote_v6(int octid,  int remoteoctid, int nCh, char * ulRemoteIP, unsigned short usRemotePort, unsigned char enc_flag, unsigned char enc11_value, int nIPId);
extern bool CheckTel2Tel(int octid, int nCh, unsigned long ulRemoteIP, int nIPId);
extern bool CheckTel2Tel_v6(int octid, int nCh, char * ulRemoteIP, int nIPId);
extern bool BuildBind_Local(int octid, int nCh, unsigned long ulForwardIP, unsigned short usForwardPort, unsigned char enc_flag, unsigned char enc11_value, int nIPId);
extern bool BuildBind_Local_v6(int octid, int nCh, unsigned long ulForwardIP, unsigned short usForwardPort, unsigned char enc_flag, unsigned char enc11_value, int nIPId);


extern int HwDeActiveRtpSession(int nBId, int nBCh);
extern void InitActiveSessionCh(int nCh);

extern int SetSrtpFlag(int ch, int suite, char *key_send, int key_send_len, unsigned int ssrc_send, char *key_recv, int key_recv_len, int srtp_flag);

extern char* strlwr( char* str );
_SipMsg4Ch SipMsg4Ch[SGW_IP_CH_NUM];
extern int fax_signalling;
extern BOOL g_bExitSipEventThread;
extern int HwConnectOctTerms(int ch1,int ch2);
extern int HwDisconnectTerms(int ch1,int ch2);
extern int HwDeActiveRtpSession(int nBId,int nBCh);
extern char szCallId[SGW_IP_CH_NUM + 1][500];

extern OctChInfo ActiveSessionCh[SGW_IP_CH_NUM];

extern "C"
{
	size_t b64_decode(char const *src, size_t srcLen, void *dest, size_t destSize);
	size_t b64_encode(void const *src, size_t srcSize, char *dest, size_t destLen);
}



extern size_t b64_encode(void const *src, size_t srcSize, char *dest, size_t destLen);

unsigned int belle_sip_random(void)
{
	int r1,r2,ret;
	static int incCount = 0;
	unsigned int ticks;
	
#ifdef __PALMOS__
#	if __PALMOS__ < 0x06000000
	SysRandom((Int32) TimGetTicks ());
#	else
	struct timeval tv;
	gettimeofday(&tv, NULL);
	srand (tv.tv_usec);
	ticks = tv.tv_sec + tv.tv_usec;
#	endif
#elif defined(WIN32)
	
	//modify by yy for SC-3970
	LARGE_INTEGER lCount;
	QueryPerformanceCounter(&lCount);
	ticks = lCount.LowPart + lCount.HighPart;
	
	/*//masked by yy for 64 bit
	//XUMING: Modified Random Struct
	volatile unsigned int lowtick=0,hightick=0;
	__asm
	{
		rdtsc 
			mov lowtick, eax
			mov hightick, edx
	}
	ticks = hightick;
	ticks <<= 32;
	ticks |= lowtick;
	*/
#elif defined(_WIN32_WCE)
	ticks = GetTickCount();
#elif defined(__PSOS__)
#elif defined(__VXWORKS_OS__)
	struct timespec tp;
	clock_gettime(CLOCK_REALTIME, &tp);
	ticks = tp.tv_sec + tp.tv_nsec;
#else
	struct	timeval tv;
	int 	fd;
	gettimeofday (&tv, NULL);
	ticks = tv.tv_sec*1000000 + tv.tv_usec; 
#if 0
	fd = open("/dev/urandom", O_RDONLY);
	if(fd > 0)
	{
		unsigned int r;
		int i;
		
		for(i = 0; i < 512; i++)
		{
			read (fd, &r, sizeof (r));
			ticks += r;
		}
		close(fd);
	}
#endif
#endif
	
	ticks += incCount;
#ifdef HAVE_LRAND48
	srand48(ticks);
#else
	srand(ticks);
#endif
	
#ifdef HAVE_LRAND48
	return lrand48();
#else
	//return rand();
	r1 = rand();
	r2 = rand();
	ret = (r1<<16) + r2 + incCount;
	return ret;
#endif
}

extern SipTrunkCodecInfo g_SipTrunkCodecInfo[MAX_SIP_TRUNKS];
extern RtpTrunkEncrypt g_RtpTrunkEncrypt[MAX_SIP_TRUNKS];
extern BOOL CheckIPForm(const LPSTR lpIPaddr);
#ifdef S905X_LINUX
extern int HwActiveRtpSession(int nBId, int nBCh, int nPayload, int nRtpPayload, int nPtime, int nDynTvNumber, int nSendDTMFType, int nFaxMode, PCHAR pIP, int nPort);
extern void HwSetEncrypt(int nBId,int nBCh, UCHAR enc_flag, UCHAR enc11_value);
extern void HwSetSRTP(int nBId,int nBCh, int suite, char *key_send, int key_send_len,
unsigned int ssrc_send,char *key_recv, int key_recv_len, int srtp_flag);
extern void HwModifyT38Attribute(int nBCh, PS905X_T38_ATTR pT38Attr);
extern void HwChangeFaxMode(int nBId, int nBCh, PS905X_FAX_ATTR pFaxAttr);
int SipFaxInvite(PCH_INFO pCh);
#else
extern int HwActiveRtpSession(int nBId, int octid, int nBCh, int nPayload, int nRtpPayload, int nPtime, int nAmrAlign, int nSendDTMFType, int nFaxMode);
extern void HwModifyT38Attribute(int nBCh, WORD *pBuf);
int SipFaxInvite(int ChID);
#endif

/**
* Write random bytes of supplied size.
**/
unsigned char * sal_get_random_bytes(unsigned char *ret, size_t size)
{
	unsigned int val = 0;
	unsigned int i;
	for (i = 0; i<size; ++i)
	{
		if (i % 4 == 0) val = belle_sip_random();
		ret[i] = val & 0xff;
		val = val >> 8;
	}
	return ret;
}

int generate_b64_crypto_key(size_t key_length, char* key_out, size_t key_out_size)
{
	size_t b64_size;
	uint8_t* tmp = (uint8_t*)malloc(key_length);
	if (sal_get_random_bytes(tmp, key_length) == NULL)
	{
		printf("Failed to generate random key");
		free(tmp);
		return FALSE;
	}

	b64_size = b64_encode((const char*)tmp, key_length, NULL, 0);
	if (b64_size == 0)
	{
		printf("Failed to get b64 result size");
		free(tmp);
		return FALSE;
	}
	if (b64_size >= key_out_size)
	{
		printf("Insufficient room for writing base64 SRTP key");
		free(tmp);
		return FALSE;
	}
	b64_size = b64_encode((const char*)tmp, key_length, key_out, key_out_size);
	if (b64_size == 0)
	{
		printf("Failed to b64 encode key");
		free(tmp);
		return FALSE;
	}
	key_out[b64_size] = '\0';
	free(tmp);
	return TRUE;
}

//return 0 fail,return >0 size of crypto
int GenerateSrtpMasterKeys(SalSrtpCryptoAlgo * srtpcrypto_generate)
{
	int i = 0;
	//产生加密key
	//产生本地的masterkey
	//添加srtp加密key
	for (i = 0; i < SAL_CRYPTO_ALGO_MAX; i++)
	{
		int keylen = 0;
		srtpcrypto_generate[i].tag = i + 1;
		srtpcrypto_generate[i].suite = i + 1;

		switch (srtpcrypto_generate[i].suite)
		{
		case MS_AES_128_SHA1_80:
		case MS_AES_128_SHA1_32:
			keylen = 30;
			break;
		case MS_AES_256_SHA1_80:
		case MS_AES_256_SHA1_32:
			keylen = 46;
			break;
		default:
			break;
		}

		if (keylen == 0 || !generate_b64_crypto_key(keylen, srtpcrypto_generate[i].master_key, SAL_SRTP_KEY_SIZE))
		{
			CbSipLogEx(ERR, "Could not generate SRTP key.suite=%d, keylen=%d\n", srtpcrypto_generate[i].suite, keylen);
			return 0;
		}
	}

	return SAL_CRYPTO_ALGO_MAX;
}



int WriteToFile1(char *filename,char* info,int flag)
{
	FILE* pFile = NULL;
	if(flag)
		pFile = fopen(filename,"a+");
	else
		pFile = fopen(filename,"w+");
	if(pFile == NULL)
	{
		CbSipLogEx(ERR,"WriteToFile1 %s failed to %s",info,filename);
		return -1;
	}
	DWORD dwLength = 0;
	fseek(pFile,0,SEEK_END);
	dwLength = ftell(pFile);
	if(dwLength > 2*1024*1204)	//如果数据大于2m，则文件数据清除，从头开始写
	{
		fclose(pFile);
		pFile = fopen(filename,"w+");
		if(pFile == NULL)
		{
			CbSipLogEx(ERR,"WriteToFile1 %s failed to %s",info,filename);
			return -1;
		}
		fseek(pFile,0,SEEK_SET);
	}
	char szWriteInfo[8192] = {0};
	
	SYSTEMTIME systime;
	GetLocalTime(&systime);
	sprintf(szWriteInfo,"%d-%.2d-%.2d %.2d:%.2d:%.2d\t",systime.wYear,systime.wMonth,systime.wDay,systime.wHour,systime.wMinute,systime.wSecond);
	strcat(szWriteInfo,info);
	strcat(szWriteInfo,"\r\n");
	fwrite(szWriteInfo,strlen(szWriteInfo),1,pFile);
	fclose(pFile);
	
	return 0;
}

int GetBoardId(int ch)	//wza
{
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	if (pCh)
		return pCh->nBId;
	else 
		return -1;
}

int GetBChId(int ch)	//wza
{
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	if (pCh)
		return pCh->nBCh;
	else 
		return -1;
}

BOOL ResetT38Attribute(PS905X_T38_ATTR pT38Attr)
{
	if (!pT38Attr)
	{
		return FALSE;
	}

	//初始化T38属性
	pT38Attr->uT38Version				= MAX_UINT8;
	pT38Attr->uT38FaxRateManagement		= MAX_UINT8;
	pT38Attr->uT38FaxUdpEC				= MAX_UINT8;
	pT38Attr->uFacConvOpt				= MAX_UINT8;
	pT38Attr->wUDPBufferSizeMax			= MAX_UINT16;
	pT38Attr->wUDPDatagramSizeMax		= MAX_UINT16;
	pT38Attr->dwT38MaxBitRate			= MAX_UINT32;
	pT38Attr->nAddedRemoteFaxPort		= MAX_INT32;
	pT38Attr->uRemoteFaxAddrVer			= MAX_UINT8;
	pT38Attr->dwRemoteFaxAddr.ip4.addr	= MAX_UINT32;
	pT38Attr->uFaxDirection             = MAX_UINT8;

	return TRUE;
}

//设置传真T38属性
BOOL SetT38Attribute(osip_body_t* pRemoteOrgSDP, 
					 union s905x_ip_addr	dwRemoteImageIP,
					 int nRemoteImageAddrVer, 
					 int nRemotePort, 
					 int nRemoteImagePort, 
					 PS905X_T38_ATTR pT38Attr)
{
#define SEPARATOR "\r\n"

	//T38属性
	char * att_field[] = 
	{	
		"T38FaxVersion:", 
		"T38MaxBitRate:", 
		"T38FaxRateManagement:", 
		"T38FaxUdpEC:", 
		"T38FaxMaxBuffer",
		"T38FaxMaxDatagram"
	};
	char *pStart = NULL, *pEnd = NULL;
	char szContent[MAX_PATH] = { 0 };
	int nContentLen = 0;
	//传真端口差值
	int nPortDiff = 0;

	if (!pRemoteOrgSDP 
		|| !pT38Attr
		)
	{
		return FALSE;
	}
	
	//初始化T38属性
	ResetT38Attribute(pT38Attr);

	//获取T38版本	
	pStart = strstr(pRemoteOrgSDP->body, att_field[T38_VERSION]);
	if (pStart)
	{
		pStart += strlen(att_field[T38_VERSION]);
		pEnd = strstr(pStart, SEPARATOR);
		nContentLen = pEnd - pStart;
		if (nContentLen)
		{
			if (nContentLen < MAX_PATH)
			{
				memcpy(szContent, pStart, nContentLen);
				szContent[nContentLen] = 0x0;
			}
			else
			{
				memcpy(szContent, pStart, MAX_PATH);
			}
			pT38Attr->uT38Version = atoi(szContent);
		}
	}
	//获取传真速度	
	pStart = strstr(pRemoteOrgSDP->body, att_field[T38_MAX_RATE]);
	if (pStart)
	{
		pStart += strlen(att_field[T38_MAX_RATE]);
		pEnd = strstr(pStart, SEPARATOR);
		nContentLen = pEnd - pStart;
		if (nContentLen)
		{
			if (nContentLen < MAX_PATH)
			{
				memcpy(szContent, pStart, nContentLen);
				szContent[nContentLen] = 0x0;
			}
			else
			{
				memcpy(szContent, pStart, MAX_PATH);
			}
			pT38Attr->dwT38MaxBitRate = atoi(szContent);
			//保障措施
			pT38Attr->dwT38MaxBitRate /= 2400;
			pT38Attr->dwT38MaxBitRate *= 2400;
		}
	}
	//获取训练方式	
	pStart = strstr(pRemoteOrgSDP->body, att_field[T38_RATE_MANAGEMENT]);
	if (pStart)
	{
		pStart += strlen(att_field[T38_RATE_MANAGEMENT]);
		pEnd = strstr(pStart, SEPARATOR);
		nContentLen = pEnd - pStart;
		if (nContentLen)
		{
			if (nContentLen < MAX_PATH)
			{
				memcpy(szContent, pStart, nContentLen);
				szContent[nContentLen] = 0x0;
			}
			else
			{
				memcpy(szContent, pStart, MAX_PATH);
			}
			if(!strcmp(szContent, "transferredTCF"))
			{
				pT38Attr->uT38FaxRateManagement = TRM_TransferTCF;
			}
			else if(!strcmp(szContent, "localTCF"))
			{
				pT38Attr->uT38FaxRateManagement = TRM_LocalTCF;
			}
		}
	}
	//获取纠错模式
	pStart = strstr(pRemoteOrgSDP->body, att_field[T38_UDP_EC]);
	if (pStart)
	{
		pStart += strlen(att_field[T38_UDP_EC]);
		pEnd = strstr(pStart, SEPARATOR);
		nContentLen = pEnd - pStart;
		if (nContentLen)
		{
			if (nContentLen < MAX_PATH)
			{
				memcpy(szContent, pStart, nContentLen);
				szContent[nContentLen] = 0x0;
			}
			else
			{
				memcpy(szContent, pStart, MAX_PATH);
			}
			if(!strcmp(szContent, "t38UDPRedundancy"))
			{
				pT38Attr->uT38FaxUdpEC = TEM_RED;
			}
			else if(!strcmp(szContent, "t38UDPFEC"))
			{
				pT38Attr->uT38FaxUdpEC = TEM_FEC;
			}
		}
	}
	//获取UDP缓存区	
	pStart = strstr(pRemoteOrgSDP->body, att_field[T38_UDP_MAX_BUFFER]);
	if (pStart)
	{
		pStart += strlen(att_field[T38_UDP_MAX_BUFFER]);
		pEnd = strstr(pStart, SEPARATOR);
		nContentLen = pEnd - pStart;
		if (nContentLen)
		{
			if (nContentLen < MAX_PATH)
			{
				memcpy(szContent, pStart, nContentLen);
				szContent[nContentLen] = 0x0;
			}
			else
			{
				memcpy(szContent, pStart, MAX_PATH);
			}
			pT38Attr->wUDPBufferSizeMax = atoi(szContent);
		}
	}
	//获取UDP报文大小	
	pStart = strstr(pRemoteOrgSDP->body, att_field[T38_UDP_MAX_DATAGRAM]);
	if (pStart)
	{
		pStart += strlen(att_field[T38_UDP_MAX_DATAGRAM]);
		pEnd = strstr(pStart, SEPARATOR);
		nContentLen = pEnd - pStart;
		if (nContentLen)
		{
			if (nContentLen < MAX_PATH)
			{
				memcpy(szContent, pStart, nContentLen);
				szContent[nContentLen] = 0x0;
			}
			else
			{
				memcpy(szContent, pStart, MAX_PATH);
			}
			pT38Attr->wUDPDatagramSizeMax = atoi(szContent);
		}
	}
	//获取传真端
	pT38Attr->nAddedRemoteFaxPort = nRemoteImagePort;

	//设置传真地址
	pT38Attr->dwRemoteFaxAddr = dwRemoteImageIP;
	pT38Attr->uRemoteFaxAddrVer = nRemoteImageAddrVer;

	return TRUE;
}

ESynCardType SIPGetBoardType(int nBId)
{
	if (Board[nBId].nType == SSM_SHN_1ST_GENERATION)
		return SHN_32A_SIP;

	if (Board[nBId].nType == SSM_SHN_2ND_GENERATION)
		return SHN_240B_SIP;

	return UNKNOWN_CARD_TYPE;
}

int SipUtilsPortRange::GetPort(int increment)
{		
	CbSynSipCommonMutexLock(pMutex);
	
//	if (port < minport || port > (maxport-increment+1))
//		port = minport;
//	
//	if (port == 0)
//		return 0;
//
//	if(increment % 2 == 0)
//	{
//		port = port & 0xfffe;
//	}
//	WORD p = port;
// 	port = (WORD)(port + increment);

	WORD p = minport + Board[IP_BOARD_ID].pCh[increment].octid*SGW_IP_CH_NUM*4 + increment * 4;

	CbSynSipCommonMutexUnLock(pMutex);
	
	return p;
}

int SipUtilsPortRange::GetNumPorts() const
{
	return maxport - minport + 1;
}

int SipUtilsPortRange::GetMaxPort()
{
	return maxport;
}

void SipUtilsPortRange::LoadConfig(int minValue,int maxValue)
{
	if(minValue & 0x1)
	{
		minValue++;
	}

	if (minValue < 1024)
		minValue = 1024;
	else if (minValue > 65500)
		minValue = 65500;
	
	if (maxValue <= minValue)
		maxValue = minValue + 35;
	if (maxValue > 65535)
		maxValue = 65535;
	
	
	CbSynSipCommonMutexLock(pMutex);
	port = minport = (WORD)minValue;
	maxport = (WORD)maxValue;
	CbSynSipCommonMutexUnLock(pMutex);
}

void ConverUrlToIpaddr(char *pSrc,char *pDst, int includeusername)
{
	if (pSrc == NULL || pDst == NULL)
	{
		return;
	}
	char szPri[5]="sip:";
	char szPri1[6]="sips:";
	char* pstr;
	char* pstr1;

	if (includeusername == 0)
	{
		pstr = strstr(pSrc,"@");
		if (pstr == NULL)
		{
			pstr = strstr(pSrc,szPri);
			if (pstr != NULL)
			{
				pstr += strlen(szPri);
			}
			else
			{
				pstr = strstr(pSrc,szPri1);
				if (pstr != NULL)
				{
					pstr += strlen(szPri1);
				}
				else
				{
					pstr = pSrc + 1;
				}
			}
		}
		else
		{
			pstr += 1;
		}	
	}
	else
	{
		pstr = strstr(pSrc,szPri);
		if (pstr != NULL)
		{
			pstr += strlen(szPri);
		}
		else
		{
			pstr = strstr(pSrc,szPri1);
			if (pstr != NULL)
			{
				pstr += strlen(szPri1);
			}
			else
			{
				pstr = pSrc + 1;
			}
		}
	}


	pstr1 = strchr(pSrc,';');
	if (pstr1 != NULL)
	{		
		strncpy(pDst,pstr,pstr1 - pstr);
	}
	else
	{
		pstr1 = strchr(pSrc,'>');
		if (pstr1 != NULL)
		{
			strncpy(pDst,pstr,pstr1 - pstr);
		}
		else
		{
			strcpy(pDst,pstr);
		}
	}

	return;
}

int Sdp_Attr_CompPayload(int nPayload, char * a_att_value)
{
	char szPayload[64] = { 0 };
	char * p = NULL;
	if (a_att_value == NULL || nPayload < 0)
		return 0;
	p = strstr(a_att_value, " ");
	if (p == NULL)
		return 0;
	if(p - a_att_value > 63)
		return 0;
	strncpy(szPayload, a_att_value, p - a_att_value);
	if (nPayload == atoi(szPayload))
		return 1;
	return 0;
}


extern int GetRtpCount(int octid, int nCh, int nIPId);

int SipGetRtpCount(int chID)
{
	int nBid = GetBoardId(chID);
	int nBCh = GetBChId(chID);
	SipChannel* pChObj = NULL;
	PCH_INFO pChInfo = &Board[nBid].pCh[nBCh];

	int result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, chID, &pChObj);
	if (0 != result)
	{
		CbSipLogEx(ERR, "EC: not found channel in RtpGetRtpCount(chid=%04d)\n", chID);
		return 0;
	}
	return GetRtpCount(pChInfo->octid, pChInfo->nAppCh, pChObj->nIPId);
}

//===================########  Sip Call Logical  ########==========================//
//对呼叫消息的SDP部分进行处理，启动语音流
int	SipUtilsStartMediaStreams(IN SipEvent* pEvent, IN BOOL isCallee,IN int bSDPinACK,
	IN SynFormatMessage* pAckMsg, IN SynSipCallHandle hCall, IN SynSDPMessage* pLocalSDP,
	IN SynSDPMessage* pRemoteSDP, UCHAR enc_flag, UCHAR enc11_value)
{
	int					result = 0;
	SynSDPMessage* 		pLocalSDPTemp = NULL;
	SynSDPMessage* 		pRemoteSDPTemp = NULL;
#ifdef OCT_LINUX
	SynSDPConnection*	pLocalConn = NULL;
	SipChannel*			pSipCh = NULL;
#endif
	SynSDPConnection*	pConnection = NULL;
	SynSDPMedia*		pLocalMed = NULL;
	SynSDPMedia*		pRemoteMed = NULL;
	SynSDPMedia*		pTempMed = NULL;     //临时变量
	SynSDPAttribute*	pLocalAttr = NULL;
	SynSDPAttribute*	pRemoteAttr = NULL;
	SynSDPAttribute*	pTempAttr = NULL;
	char*				pTmpPayload = NULL;
	int					nAmrAlign = 0;
	int					nAudioPort = 0;
	ESipMediaControlType nLocalAudioDirection = e_SYNSIP_MEDIATYPE_SENDRECV;
	ESipMediaControlType nRemoteAudioDirection = e_SYNSIP_MEDIATYPE_SENDRECV;

	int					nTvPostion = 0;
	char*				pTvStrPos = NULL;
	char				pTvBufferPayl[8] = {'\0'};	
	int					nTvRemoteNum = 0;
	BOOL				bTvSetRemotePl = FALSE;
	SipCall*			pSipCall = NULL;				
	int					nBid = -1;
	int					nBCh = -1;
	ESynCardType		nCardType = UNKNOWN_CARD_TYPE;
	RTPCodecSize sRtpCodecSize;
	int					nIntranet = 1;
	SynSDPMedia*		pLocalImageMed = NULL;
	SynSDPMedia*		pRemoteImageMed = NULL;
	int					nTempPayload = -1;
	SynSDPAttribute*	pRemoteAttrPtime = NULL;
	SynSDPAttribute*	pTempAttrPtime = NULL;
	int					nPtime = -1;
	int					nIndex = -1;
	int					nSendDTMFType = 0;
	int					nFaxMode = 0;

	int					nAttrFlag = 0;
	int					nPayloadPos = 0;
	char				szAttr[32];

	SalSrtpCryptoAlgo srtpcrypto_remote[SDP_CRYPTO_LINE_MAX];
	int srtpcrypto_remote_count = 0;
	SalSrtpCryptoAlgo srtpcrypto_local[SDP_CRYPTO_LINE_MAX];
	int srtpcrypto_local_count = 0;
	int i = 0;

	if(NULL==pEvent || NULL==hCall)
	{
		CbSipLogEx(ERR, "EC: param is invalid in SipUtilsStartMediaStreams\n");		
		return -1;
	}
	//+++start+++ added by ykf for DS-51027 客户使用SBO要实现两个功能 2017.01.03
	if (Cfg.SipCfg.nDealMedia == 0)
	{//不处理媒体流，让2个终端直接通信
		return 0;
	}
	//+++end+++ added by ykf for DS-51027
	pSipCall = (SipCall *)hCall;
	if (!ValidateAppCh(pSipCall->nAppCh))
	{
		wErrorCode = C_ERROR_INVALID_APPCH;
		wsprintf(szSsmErrMsg, "Get the invalid appch in SipUtilsStartMediaStreams!/n");		
		return -1;
	}
	nBid = GetBoardId(pSipCall->nAppCh);
	nBCh = GetBChId(pSipCall->nAppCh);

	PCH_INFO pChInfo = &Board[pAppCh[pSipCall->nAppCh].nBId].pCh[pAppCh[pSipCall->nAppCh].nBCh];
	if (pChInfo->bEnOpTA)
    {
       ClearToneAnalyzeResult(pChInfo);
       StartToneAnalyze(pChInfo, NULL);
    }
#ifdef OCT_LINUX
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pSipCall->nAppCh, &pSipCh);
	if(0 != result)
	{
		CbSipLogEx(ERR, "EC: not found channel in SipUtilsStartMediaStreams(call=0x%x,chid=%04d)\n",hCall,pSipCall->nAppCh);
		return -1 ;
	}
	pSipCh->Siprecvrtpinfo.dwRecvRtpCount = 0;
	pSipCh->Siprecvrtpinfo.dwWaitRtpTime = 0;
#endif

	memset(srtpcrypto_remote,0,sizeof(SalSrtpCryptoAlgo)*SDP_CRYPTO_LINE_MAX);
	memset(srtpcrypto_local,0,sizeof(SalSrtpCryptoAlgo)*SDP_CRYPTO_LINE_MAX);
	// 1. 检查本端和远端的SDP信息的完整性
	if(isCallee)
	{
		//pLocalSDP = CbSynSipSDPGetLocalInfoFromID(pEvent->nDialogID, 0);
		if(pLocalSDP == NULL)
			pLocalSDPTemp = pLocalSDP = CbSynSipSDPGetLocalInfoFromTransID(pEvent->nTransID, 0);
		if(pRemoteSDP == NULL)
		{
			if(bSDPinACK)
			{
				pRemoteSDPTemp = pRemoteSDP = CbSynSipSDPGetInfoFromMessage(pAckMsg);	//for NEC PBX
			}
			else
			{
				//pRemoteSDP = CbSynSipSDPGetRemoteInfoFromID(pEvent->nDialogID);
				pRemoteSDPTemp = pRemoteSDP = CbSynSipSDPGetRemoteInfoFromTransID(pEvent->nTransID);
			}
		}
	}
	else
	{
		if(pLocalSDP == NULL)
		{
			if(bSDPinACK)
			{
				pLocalSDPTemp = pLocalSDP = CbSynSipSDPGetInfoFromMessage(pAckMsg);
			}
			else
			{
				//pLocalSDP = CbSynSipSDPGetLocalInfoFromID(pEvent->nDialogID, bSDPinACK);
				pLocalSDPTemp = pLocalSDP = CbSynSipSDPGetLocalInfoFromTransID(pEvent->nTransID, bSDPinACK);
			}
		}
		//pRemoteSDP = CbSynSipSDPGetRemoteInfoFromID(pEvent->nDialogID);
		if(pRemoteSDP == NULL)
			pRemoteSDPTemp = pRemoteSDP = CbSynSipSDPGetRemoteInfoFromTransID(pEvent->nTransID);
	}
	if(NULL==pRemoteSDP || NULL==pLocalSDP)
	{
		CbSipLogEx(ERR, "EC: no sdp info in SipUtilsStartMediaStreams(local=%s,remote=%s) in SipUtilsStartMediaStreams\n",  \
			(pLocalSDP==NULL)?"NULL":"Not NULL", (pRemoteSDP==NULL)?"NULL":"Not NULL");
		
		goto STARTMEDIASTREAMERR;
	}
	
	// 2. 获得远端SDP内容的M行信息
	pRemoteMed = CbSynSipSDPGetMediaInfo(pRemoteSDP);
	pRemoteImageMed = CbSynSipSDPGetImageMediaInfo(pRemoteSDP);
	if((pRemoteMed==NULL || pRemoteMed->m_port==NULL) && (pRemoteImageMed==NULL || pRemoteImageMed->m_port==NULL))
	{
		CbSipLogEx(ERR, "EC: get media fail by remote in SipUtilsStartMediaStreams\n");
		goto STARTMEDIASTREAMERR;
	}
	
	// 3. 获得远端SDP内容的C行信息
	pConnection = CbSipSDPGetConnection(pRemoteSDP);
	if(pConnection==NULL || pConnection->c_addr==NULL)
	{
		CbSipLogEx(ERR, "EC: get c line fail by remote in SipUtilsStartMediaStreams\n");
		goto STARTMEDIASTREAMERR;
	}
#ifdef OCT_LINUX
	pLocalConn = CbSipSDPGetConnection(pLocalSDP);
	if(pLocalConn==NULL || pLocalConn->c_addr==NULL)
	{
		CbSipLogEx(ERR, "EC: get c line fail by local in SipUtilsStartMediaStreams\n");
		goto STARTMEDIASTREAMERR;
	}
	if (!strcmp(pLocalConn->c_addr,pConnection->c_addr))
	{
		pSipCh->Siprecvrtpinfo.bSameIpaddr = 1;
	}
	else
	{
		pSipCh->Siprecvrtpinfo.bSameIpaddr = 0;
	}
#endif
	// 4. 将远端的IP与Port暂时保存下来
	if(pRemoteMed != NULL && pRemoteMed->m_port != NULL)
		SipCallSetRemoteSDPInfo(hCall, atoi(pRemoteMed->m_port), (pConnection->c_addr));
	else if(pRemoteImageMed != NULL && pRemoteImageMed->m_port != NULL)
		SipCallSetRemoteSDPInfo(hCall, atoi(pRemoteImageMed->m_port), (pConnection->c_addr));
	

	// 5. 获得本端SDP的M行信息
	pLocalMed = CbSynSipSDPGetMediaInfo(pLocalSDP);
	pLocalImageMed = CbSynSipSDPGetImageMediaInfo(pLocalSDP);
	if(pLocalMed!=NULL && pLocalMed->m_port!=NULL)
		nAudioPort = atoi(pLocalMed->m_port);
	else if(pLocalImageMed!=NULL && pLocalImageMed->m_port!=NULL)
		nAudioPort = atoi(pLocalImageMed->m_port);
	

	// 6. 以被叫的Payload为搜索基础，创建语音流
	if((NULL!=pLocalMed) && (nAudioPort>0))
	{
		if(isCallee) //本端为被叫,使用本端参数(SHN在回应200OK时，会匹配主叫的Payload值次序)
		{
			if(bSDPinACK)
			{
				pTmpPayload = (char*)CbSynSipCommonListGetElement(&pRemoteMed->m_payloads, 0);
				pTempMed = pRemoteMed;
			}
			else
			{
				pTmpPayload = (char*)CbSynSipCommonListGetElement(&pLocalMed->m_payloads, 0);
				pTempMed = pLocalMed;
			}
		}
 	    else //本端为主叫,使用远端参数(被叫会在回应200OK时，匹配之前的INVITE的Payload值)
		{
			//找到非telephone-event的payload
			do
			{
				pTmpPayload = (char*)CbSynSipCommonListGetElement(&pRemoteMed->m_payloads, nPayloadPos);
				nTvPostion = 0;
				do 
				{
					pRemoteAttr = (SynSDPAttribute*)CbSynSipCommonListGetElement(&pRemoteMed->a_attributes, nTvPostion);
					if(NULL == pRemoteAttr)
					{//sdp中没有attr
						break;					
					}
					if(0 == CbSynSipCommonStrncasecmp(pRemoteAttr->a_att_field, "rtpmap", 6))
					{
						if(NULL != pRemoteAttr->a_att_value)
						{
							sprintf(szAttr,"%s telephone-event",pTmpPayload);
							if(!strncmp(pRemoteAttr->a_att_value, szAttr,strlen(szAttr)))
							{
								nAttrFlag = 1;
								break;
							}
						}
					}
					nTvPostion++;
				}while(pRemoteAttr != NULL);
				
				if(nAttrFlag == 0)
				{//找到正确的payload，直接break
					break;
				}
				else
				{//继续查找
					nPayloadPos++;
					nAttrFlag = 0;
				}
			}while(pTmpPayload != NULL);
			nTvPostion = 0;
			pTempMed = pRemoteMed;
		}
		
		
		// 7. 对Call进行赋值,包括"Payload值、Media的方向"

		//设置当前会话使用的Audio格式，该值为标准RTP Payload值
		if (NULL != pTmpPayload && NULL != pTempMed)
		{
			nTempPayload = atoi(pTmpPayload);
			if (nTempPayload >= 0 && nTempPayload < 128)
			{//动态或静态编码payload
				int nPos2 = 0;
				do
				{
					pTempAttr = (SynSDPAttribute*)CbSynSipCommonListGetElement(&pTempMed->a_attributes, nPos2);
					if (NULL == pTempAttr)
					{
						if (nTempPayload>95)
							nTempPayload = -1;
						break;
					}

					if (0 == CbSynSipCommonStrncasecmp(pTempAttr->a_att_field, "rtpmap", 6))
					{
						if (NULL != pTempAttr->a_att_value && Sdp_Attr_CompPayload(nTempPayload, pTempAttr->a_att_value) == 1)
						{
							strlwr(pTempAttr->a_att_value);
							if (strstr(pTempAttr->a_att_value, "amr") != NULL)
							{
								nTempPayload = 96;
							}
							else if (strstr(pTempAttr->a_att_value, "ilbc") != NULL)
							{
								nTempPayload = 98;
							}
							else if (strstr(pTempAttr->a_att_value, "silk") != NULL)
							{
								nTempPayload = 100;
								if (strstr(pTempAttr->a_att_value, "8000") != NULL)
									nTempPayload = 103;
							}
							else if (strstr(pTempAttr->a_att_value, "opus") != NULL)
							{
								nTempPayload = 102;
								if (strstr(pTempAttr->a_att_value, "8000") != NULL)
									nTempPayload = 104;
							}

							//根据协商得到的最终远端的amr payload值，得到远端amr的字节对齐属性，并传递给oct！
							if (nTempPayload == 96)
							{
								if (pTempAttrPtime != NULL && 0 == CbSynSipCommonStrncasecmp(pTempAttrPtime->a_att_field, "fmtp", 4))
								{
									if (strstr(pTempAttrPtime->a_att_value, "octet-align=1") == NULL) //不支持的amr对齐格式要跳过这种amr！
									{
										nAmrAlign = 0;
									}
									else
									{
										nAmrAlign = 1;
									}
								}
							}
							break;
						}
					}
					nPos2++;
				} while (pTempAttr != NULL);

				//++start++ add by fangbo for OS-12803, 2018-11-19 获取消息中第一次出现的ptime
				int nPosPtime = 0;
				SynSDPAttribute *pAttrPtime = NULL;
				do 
				{
					pAttrPtime = (SynSDPAttribute*)CbSynSipCommonListGetElement(&pTempMed->a_attributes, nPosPtime);
					if (pAttrPtime != NULL && 0 == CbSynSipCommonStrncasecmp(pAttrPtime->a_att_field, "ptime", 5))
					{
						if (pAttrPtime->a_att_value != NULL)
						{
							nPtime = atoi(pAttrPtime->a_att_value);
							break;   //只要获取到了ptime值就出来
						}
					}

					nPosPtime++;
				}while(pAttrPtime != NULL);

				if (-1 == nPtime)
				{
					if (g_SipTrunkCodecInfo[pChInfo->nSIPtrunkIndex].nCodecCount > 0)
					{
						memcpy(&Cfg.SipCfg.IpCfg[nBid].SipTrunkCodec[pChInfo->nSIPtrunkIndex],&g_SipTrunkCodecInfo[pChInfo->nSIPtrunkIndex],sizeof(g_SipTrunkCodecInfo[pChInfo->nSIPtrunkIndex]));
						memset(&g_SipTrunkCodecInfo[pChInfo->nSIPtrunkIndex],0,sizeof(g_SipTrunkCodecInfo[pChInfo->nSIPtrunkIndex]));
					}
					int nCodecLstNum = 0;
					for (nCodecLstNum = 0; nCodecLstNum < Cfg.SipCfg.IpCfg[nBid].SipTrunkCodec[pChInfo->nSIPtrunkIndex].nCodecCount; nCodecLstNum++)
					{
						if (nTempPayload == Cfg.SipCfg.IpCfg[nBid].SipTrunkCodec[pChInfo->nSIPtrunkIndex].nCodecLst[nCodecLstNum])
						{
							nPtime = Cfg.SipCfg.IpCfg[nBid].SipTrunkCodec[pChInfo->nSIPtrunkIndex].nCodecTime[nCodecLstNum];
						}
					}	
				}
				//++end++ add by fangbo for OS-12803, 2018-11-19 获取消息中第一次出现的ptime

			}
			pSipCall->nCurrPayload = nTempPayload;
			pSipCall->nRtpPayload = atoi(pTmpPayload);
			//+++ start add by ym for DS-40643 ptime自适应 2015/11/05
			pSipCall->nPtime = nPtime;
			//+++ end add by ym for DS-40643 ptime自适应 2015/11/05	
			//printf("%s at line %d currpayload=%d,nRtpPayload=%d,nPtime=%d\n", __FUNCTION__, __LINE__, pSipCall->nCurrPayload, pSipCall->nRtpPayload, nPtime);

		}
		
		nLocalAudioDirection = CbSynSipSDPAnalyseAttr(pLocalSDP, pLocalMed); 
		SipCallSetAudioDirection(hCall, TRUE, nLocalAudioDirection);		
		
		nRemoteAudioDirection = CbSynSipSDPAnalyseAttr(pRemoteSDP, pRemoteMed); 
		SipCallSetAudioDirection(hCall, FALSE, nRemoteAudioDirection);
		
		if(nLocalAudioDirection == e_SYNSIP_MEDIATYPE_SENDRECV) //重设本端语音方向为单向
		{
			if(nRemoteAudioDirection == e_SYNSIP_MEDIATYPE_SENDONLY)
				SipCallSetAudioDirection(hCall, TRUE, e_SYNSIP_MEDIATYPE_RECVONLY);
			else if(nRemoteAudioDirection == e_SYNSIP_MEDIATYPE_RECVONLY)
				SipCallSetAudioDirection(hCall, TRUE, e_SYNSIP_MEDIATYPE_SENDONLY);
		}
	
		
		// 8. 获得远端SDP信息中telephone-event的payload号码
		do 
		{
			pRemoteAttr = (SynSDPAttribute*)CbSynSipCommonListGetElement(&pRemoteMed->a_attributes, nTvPostion);
			if(NULL == pRemoteAttr)
			{
				nTvRemoteNum = 101; //如果没有，设置成默认值101
				break;					
			}
			
			// 如果找到telephone-event信息，获得其使用的payload值
			if(0 == CbSynSipCommonStrncasecmp(pRemoteAttr->a_att_field, "rtpmap", 6))
			{
				if(NULL != pRemoteAttr->a_att_value)
				{
					pTvStrPos = strstr(pRemoteAttr->a_att_value, "telephone-event/8000");
					if(NULL != pTvStrPos)
					{
						nTvPostion = pTvStrPos - pRemoteAttr->a_att_value;
						strncpy(pTvBufferPayl, pRemoteAttr->a_att_value, nTvPostion);
						pTvBufferPayl[nTvPostion-1] = '\0'; //Is breakspace
						nTvRemoteNum = atoi(pTvBufferPayl);
						break;
					}
				}
			}
			nTvPostion++;
		} while(pRemoteAttr != NULL);
		
		
		// 9. 检查获得的TV值是否符合RTP协议要求
		if(nTvRemoteNum>95 && nTvRemoteNum<128)
		{
			bTvSetRemotePl = TRUE;
			//设置远端的RFC2833 DTMF TV Payload值
			pSipCall->nDynTvNumber = nTvRemoteNum;
		}
		if(!bTvSetRemotePl)
			nTvRemoteNum = 0;


		//检查是否是要启动srtp语音流
		if (strcmp(pRemoteMed->m_proto, "RTP/SAVP") == 0
			&& strcmp(pLocalMed->m_proto, "RTP/SAVP") == 0) //两端使用srtp才开启srtp，否则不开启srtp！
		{
			//检查最终协商结果，从两个sdp的a属性里取出key，并传递到网卡驱动里！
			//当前函数本端是sdp answer，所以以local为准！
			//读取本端crypto列表
			srtpcrypto_local_count = 0;
			int nPos2 = 0;
			do
			{
				pLocalAttr = (SynSDPAttribute*)CbSynSipCommonListGetElement(&pLocalMed->a_attributes, nPos2);
				if (NULL == pLocalAttr)
				{
					break;
				}

				if (0 == CbSynSipCommonStrncasecmp(pLocalAttr->a_att_field, "crypto", 6))
				{
					int tag;
					int suite;
					char name[100] = "";
					char master_key[SAL_SRTP_KEY_SIZE] = "";
					char parameters[100] = "";

					memset(name,0,100);
					memset(master_key,0,SAL_SRTP_KEY_SIZE);
					memset(parameters,0,100);
					
					int nb = sscanf(pLocalAttr->a_att_value, "%d %256s inline:%256s %256s",
						&tag,
						name,
						master_key,
						parameters);

					CbSipLogEx(INFO1, "srtp nb=%d,local tag =%d ,name=%s,masterkey=%s,parameters=%s in SipUtilsStartMediaStreams\n",nb, tag, name, master_key, parameters);


					if (nb == 3 && srtpcrypto_local_count < SDP_CRYPTO_LINE_MAX) //必须3个参数，否则跳过！暂不支持带参数的情况.
					{
						if (keywordcmp("AES_CM_128_HMAC_SHA1_80", name) == 0)
						{
							srtpcrypto_local[srtpcrypto_local_count].tag = tag;
							srtpcrypto_local[srtpcrypto_local_count].suite = MS_AES_128_SHA1_80;
							strcpy(srtpcrypto_local[srtpcrypto_local_count].master_key, master_key);
							srtpcrypto_local_count++;
						}
						else if (keywordcmp("AES_CM_128_HMAC_SHA1_32", name) == 0)
						{
							srtpcrypto_local[srtpcrypto_local_count].tag = tag;
							srtpcrypto_local[srtpcrypto_local_count].suite = MS_AES_128_SHA1_32;
							strcpy(srtpcrypto_local[srtpcrypto_local_count].master_key, master_key);
							srtpcrypto_local_count++;
						}
						else if (keywordcmp("AES_256_CM_HMAC_SHA1_80", name) == 0)
						{
							srtpcrypto_local[srtpcrypto_local_count].tag = tag;
							srtpcrypto_local[srtpcrypto_local_count].suite = MS_AES_256_SHA1_80;
							strcpy(srtpcrypto_local[srtpcrypto_local_count].master_key, master_key);
							srtpcrypto_local_count++;
						}
						else if (keywordcmp("AES_256_CM_HMAC_SHA1_32", name) == 0)
						{
							srtpcrypto_local[srtpcrypto_local_count].tag = tag;
							srtpcrypto_local[srtpcrypto_local_count].suite = MS_AES_256_SHA1_32;
							strcpy(srtpcrypto_local[srtpcrypto_local_count].master_key, master_key);
							srtpcrypto_local_count++;
						}

					}
				}
				nPos2++;
			} while (pLocalAttr != NULL);


			//读取remote cryptp列表
			srtpcrypto_remote_count = 0;

			nPos2 = 0;
			do
			{
				pRemoteAttr = (SynSDPAttribute*)CbSynSipCommonListGetElement(&pRemoteMed->a_attributes, nPos2);
				if (NULL == pRemoteAttr)
				{
					break;
				}

				if (0 == CbSynSipCommonStrncasecmp(pRemoteAttr->a_att_field, "crypto", 6))
				{
					int tag;
					int suite;
					char name[100] = "";
					char master_key[SAL_SRTP_KEY_SIZE] = "";
					char parameters[100] = "";
					memset(name,0,100);
					memset(master_key,0,SAL_SRTP_KEY_SIZE);
					memset(parameters,0,100);

					int nb = sscanf(pRemoteAttr->a_att_value, "%d %256s inline:%256s %256s",
						&tag,
						name,
						master_key,
						parameters);

					CbSipLogEx(INFO1, "srtp nb=%d,remote tag =%d ,name=%s,masterkey=%s,parameters=%s in SipUtilsStartMediaStreams\n",nb, tag, name, master_key, parameters);


					if (nb == 3 && srtpcrypto_remote_count < SDP_CRYPTO_LINE_MAX) //必须3个参数，否则跳过！暂不支持带参数的情况.而且当前记录的masterkey没有大于4.
					{
						if (keywordcmp("AES_CM_128_HMAC_SHA1_80", name) == 0)
						{
							srtpcrypto_remote[srtpcrypto_remote_count].tag = tag;
							srtpcrypto_remote[srtpcrypto_remote_count].suite = MS_AES_128_SHA1_80;
							strcpy(srtpcrypto_remote[srtpcrypto_remote_count].master_key, master_key);
							srtpcrypto_remote_count++;
						}
						else if (keywordcmp("AES_CM_128_HMAC_SHA1_32", name) == 0)
						{
							srtpcrypto_remote[srtpcrypto_remote_count].tag = tag;
							srtpcrypto_remote[srtpcrypto_remote_count].suite = MS_AES_128_SHA1_32;
							strcpy(srtpcrypto_remote[srtpcrypto_remote_count].master_key, master_key);
							srtpcrypto_remote_count++;
						}
						else if (keywordcmp("AES_256_CM_HMAC_SHA1_80", name) == 0)
						{
							srtpcrypto_remote[srtpcrypto_remote_count].tag = tag;
							srtpcrypto_remote[srtpcrypto_remote_count].suite = MS_AES_256_SHA1_80;
							strcpy(srtpcrypto_remote[srtpcrypto_remote_count].master_key, master_key);
							srtpcrypto_remote_count++;
						}
						else if (keywordcmp("AES_256_CM_HMAC_SHA1_32", name) == 0)
						{
							srtpcrypto_remote[srtpcrypto_remote_count].tag = tag;
							srtpcrypto_remote[srtpcrypto_remote_count].suite = MS_AES_256_SHA1_32;
							strcpy(srtpcrypto_remote[srtpcrypto_remote_count].master_key, master_key);
							srtpcrypto_remote_count++;
						}

					}

				}
				nPos2++;
			} while (pRemoteAttr != NULL);

			//协商最终采用的加密算法,当前函数永远是被叫，所以以本端的第一条加密算法为准！
			if (srtpcrypto_remote_count > 0 && srtpcrypto_local_count > 0)
			{
				if (isCallee) //本端为被叫(实际上这个含义是本端是sdp answer！)，以本端的0号编码为准
				{
					for (i = 0; i < srtpcrypto_remote_count; i++)
					{
						if (srtpcrypto_remote[i].suite == srtpcrypto_local[0].suite) //find it,record recv key,send key etc ...
						{
							/* decode b64 key */
							size_t b64_key_length = strlen(srtpcrypto_local[0].master_key);
							size_t max_key_length = b64_decode(srtpcrypto_local[0].master_key, b64_key_length, 0, 0);
							size_t key_length;
							char *localkey = (char *)malloc(max_key_length + 1);
							memset(localkey,0x0,max_key_length+1);
							if ((key_length = b64_decode(srtpcrypto_local[0].master_key, b64_key_length, localkey, max_key_length)) == 0)
							{
								CbSipLogEx(ERR, "Error decoding b64 srtp recv key in SipUtilsStartMediaStreams");
								free(localkey);
								goto STARTMEDIASTREAMERR;
							}


							/* decode b64 key */
							size_t b64_key_length2 = strlen(srtpcrypto_remote[i].master_key);
							size_t max_key_length2 = b64_decode(srtpcrypto_remote[i].master_key, b64_key_length2, 0, 0);
							size_t key_length2;
							char *remotekey = (char *)malloc(max_key_length2 + 1);
							memset(remotekey,0x0,max_key_length2+1);
							if ((key_length2 = b64_decode(srtpcrypto_remote[i].master_key, b64_key_length2, remotekey, max_key_length2)) == 0)
							{
								CbSipLogEx(ERR, "Error decoding b64 srtp recv key in SipUtilsStartMediaStreams");
								free(remotekey);
								goto STARTMEDIASTREAMERR;
							}


							//need get real send ssrc! usually only need set secure for rtp!

							CbSipLogEx(INFO1,"SipUtilsStartMediaStreams ch=%d,suite=%d,localkey=%s, key_length=%d, ssrc=0x%x, remotekey=%s, key_length2=%d, srtp_flag=%d\n",
								nBCh, srtpcrypto_local[0].suite, srtpcrypto_local[0].master_key, key_length, 0x80808080, srtpcrypto_remote[i].master_key, key_length2, 1);
#if defined(S905X_LINUX)
							HwSetSRTP(nBid, nBCh, srtpcrypto_local[0].suite, localkey, key_length, 0x80808080, remotekey, key_length2, 1);
#else
							SetSrtpFlag(nBCh, srtpcrypto_local[0].suite, localkey, key_length, 0x80808080, remotekey, key_length2, 1);
#endif
							free(localkey);
							free(remotekey);

							break;
						}
					}
				}
				else //本端为主叫，则以对方的第一条算法为准
				{
					for (i = 0; i < srtpcrypto_local_count; i++)
					{
						if (srtpcrypto_remote[0].suite == srtpcrypto_local[i].suite) //find it,record recv key,send key etc ...
						{
							/* decode b64 key */
							size_t b64_key_length = strlen(srtpcrypto_local[i].master_key);
							size_t max_key_length = b64_decode(srtpcrypto_local[i].master_key, b64_key_length, 0, 0);
							size_t key_length;
							char *localkey = (char *)malloc(max_key_length + 1);
							memset(localkey,0x0,max_key_length+1);
							if ((key_length = b64_decode(srtpcrypto_local[i].master_key, b64_key_length, localkey, max_key_length)) == 0)
							{
								CbSipLogEx(ERR, "Error decoding b64 srtp recv key in SipUtilsStartMediaStreams");
								free(localkey);
								goto STARTMEDIASTREAMERR;
							}


							/* decode b64 key */
							size_t b64_key_length2 = strlen(srtpcrypto_remote[0].master_key);
							size_t max_key_length2 = b64_decode(srtpcrypto_remote[0].master_key, b64_key_length2, 0, 0);
							size_t key_length2;
							char *remotekey = (char *)malloc(max_key_length2 + 1);
							memset(remotekey,0x0,max_key_length2+1);
							if ((key_length2 = b64_decode(srtpcrypto_remote[0].master_key, b64_key_length2, remotekey, max_key_length2)) == 0)
							{
								CbSipLogEx(ERR, "Error decoding b64 srtp recv key in SipUtilsStartMediaStreams");
								free(remotekey);
								goto STARTMEDIASTREAMERR;
							}


							//need get real send ssrc! usually only need set secure for rtp!

							CbSipLogEx(INFO1, "SipUtilsStartMediaStreams ch=%d,suite=%d,localkey=%s, key_length=%d, ssrc=0x%x, remotekey=%s, key_length2=%d, srtp_flag=%d\n",
								nBCh, srtpcrypto_local[i].suite, srtpcrypto_local[i].master_key, key_length, 0x80808080, srtpcrypto_remote[0].master_key, key_length2, 1);
#if defined(S905X_LINUX)
							HwSetSRTP(nBid, nBCh, srtpcrypto_local[i].suite, localkey, key_length, 0x80808080, remotekey, key_length2, 1);
#else
							SetSrtpFlag(nBCh, srtpcrypto_local[i].suite, localkey, key_length, 0x80808080, remotekey, key_length2, 1);
#endif
							free(localkey);
							free(remotekey);

							break;
						}
					}
				}
			}
		}


		// 10. 启动语音流开始工作
		nCardType = SIPGetBoardType(nBid);
		sRtpCodecSize.nG711_a = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nG711_a;
		sRtpCodecSize.nG711_u = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nG711_u;
		sRtpCodecSize.nG729_a = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nG729_a;
		sRtpCodecSize.nGSM = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nGSM;
		sRtpCodecSize.nG723 = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nG723;
		sRtpCodecSize.nIlbc = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nIlbc;
		sRtpCodecSize.nG722 = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nG722;
		sRtpCodecSize.nAMR = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nAMR;
		sRtpCodecSize.nSilk = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nSilk;
		sRtpCodecSize.nOpus = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nOpus;
		sRtpCodecSize.nSilk_8K = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nSilk_8K;
		sRtpCodecSize.nOpus_8K = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nOpus_8K;

		{
			
			in_addr inRemote;
			in6_addr inRemote_v6;
			if (CbIsIPv6(pSipCall->szRemoteSdpAaudioIp))
				inet_pton(AF_INET6, pSipCall->szRemoteSdpAaudioIp, (void *)&inRemote_v6);
			else
				inet_aton(pSipCall->szRemoteSdpAaudioIp,&inRemote);
	
			unsigned short usPort = pSipCall->nRemoteSdpAudioPort;
			CbSipLogEx(INFO1, "EC: create new session(SipCallpayload=%d, SipChCurrPayload %d) in SipUtilsStartMediaStreams.\n",
				       pSipCall->nCurrPayload, pSipCh->nCurrPayload);
			if (pSipCall->nCurrPayload != pSipCh->nCurrPayload)	//同一通呼叫里只有payload发生变化才需要ActiveRtpSession
			{
				POctChInfo tempInfo = &ActiveSessionCh[nBCh];
#if !defined(S905X_LINUX)
				if (tempInfo->nChState > 0)	//已经ActiveRtpSession过,需要断开oct里的rtp流
				{
					if (pChInfo->nBindCh > 0)
					{
						HwDisconnectTerms(nBCh, pChInfo->nBindCh);
					}
					HwDeActiveRtpSession(nBid,nBCh);
				}
#endif
				tempInfo->octid = pChInfo->octid;
				tempInfo->nCurrPayload = pSipCall->nCurrPayload;
				tempInfo->nRtpPayload = pSipCall->nRtpPayload;
				tempInfo->nPtime = pSipCall->nPtime;
				tempInfo->nAmrAlign = nAmrAlign;

#if defined(S905X_LINUX)
				HwActiveRtpSession(nBid, nBCh, pSipCall->nCurrPayload, pSipCall->nRtpPayload, pSipCall->nPtime, Cfg.SipCfg.nRtp2833Payload, pChInfo->nSendDTMFType, pChInfo->nFaxMode,
					pSipCall->szRemoteSdpAaudioIp, pSipCall->nRemoteSdpAudioPort);
				HwSetEncrypt(nBid,nBCh,enc_flag,enc11_value);
#else
				HwActiveRtpSession(nBid, pChInfo->octid, nBCh, pSipCall->nCurrPayload, pSipCall->nRtpPayload, pSipCall->nPtime, nAmrAlign, pChInfo->nSendDTMFType,pChInfo->nFaxMode);
#endif
				pSipCh->nCurrPayload = pSipCall->nCurrPayload;
				CbSipLogEx(INFO1, "EC: create new session(call=0x%x, Bid=%d, chid=%04d, localnetport=%d, localPort=%d, remoteIP=%s, remotePort=%d, SipCallpayload=%d, rtpPayload=%d, ptime=%d) in SipUtilsStartMediaStreams.\n",
					hCall, nBid, nBCh, pSipCh->nIPId, nAudioPort,
					pSipCall->szRemoteSdpAaudioIp, pSipCall->nRemoteSdpAudioPort,
					pSipCall->nCurrPayload, pSipCall->nRtpPayload, pSipCall->nPtime);
			}
		#ifndef S905X_LINUX	
			if (CbIsIPv6(pSipCall->szRemoteSdpAaudioIp))
			{
				if (CheckTel2Tel_v6(pChInfo->octid, nBCh, (char *)&(inRemote_v6.s6_addr), pSipCh->nIPId))
				{
					BuildBind_Local_v6(pChInfo->octid, nBCh, 0, usPort, enc_flag, enc11_value, pSipCh->nIPId);
					int nRemoteOctid = 0;
					if(usPort >= Cfg.SipCfg.nSipMinRtpPort + SGW_IP_CH_NUM*4)
						nRemoteOctid = 1;
					BuildBind_Remote_v6(pChInfo->octid, nRemoteOctid, nBCh, 0, usPort, enc_flag, enc11_value, pSipCh->nIPId);
				}
				else
				{
					//这里就用eth1的地址吧
					BuildBind_Local_v6(pChInfo->octid, nBCh, 0, 0, enc_flag, enc11_value, pSipCh->nIPId);
					if(BuildBind_Remote_v6(pChInfo->octid, -1, nBCh, (char *)&(inRemote_v6.s6_addr), usPort, enc_flag, enc11_value, pSipCh->nIPId) == FALSE)
					{
						char szWarning[256] = {0};
						sprintf(szWarning,"WARNING:Bind_Remote(%s:%d) failed,the call maybe single-pass in SipUtilsStartMediaStreams!",pSipCall->szRemoteSdpAaudioIp,usPort);
						WriteToFile1("ErrorData",szWarning,0);
						WriteToFile1("warning.log",szWarning,1);
					}
				}
			}
			else
			{
				if (CheckTel2Tel(pChInfo->octid, nBCh, inRemote.s_addr, pSipCh->nIPId))
				{
					BuildBind_Local(pChInfo->octid, nBCh, 0, usPort, enc_flag, enc11_value, pSipCh->nIPId);
					
					int nRemoteOctid = 0;
					if(usPort >= Cfg.SipCfg.nSipMinRtpPort + SGW_IP_CH_NUM*4)
						nRemoteOctid = 1;
					BuildBind_Remote(pChInfo->octid, nRemoteOctid, nBCh, 0, usPort, enc_flag, enc11_value, pSipCh->nIPId);			
				}
				else
				{
					//这里就用eth1的地址吧
					BuildBind_Local(pChInfo->octid, nBCh, 0, 0, enc_flag, enc11_value, pSipCh->nIPId);
					if(BuildBind_Remote(pChInfo->octid, -1, nBCh, inRemote.s_addr, usPort, enc_flag, enc11_value, pSipCh->nIPId) == FALSE)
					{
						char szWarning[256] = {0};
						sprintf(szWarning,"WARNING:Bind_Remote(%s:%d) failed,the call maybe single-pass in SipUtilsStartMediaStreams!",pSipCall->szRemoteSdpAaudioIp,usPort);
						WriteToFile1("ErrorData",szWarning,0);
						WriteToFile1("warning.log",szWarning,1);
					}
				}
			}
		#endif
		}

		if(result == 0)
		{
			SipCallSetAudioRunFlag(hCall, e_SIP_CALL_AUDIO_OPEN);
		}
		else
		{
			CbSipLogEx(ERR, "EC: open sound error in SipUtilsStartMediaStreams(call=0x%x)\n",hCall); 
			goto STARTMEDIASTREAMERR;
		}
	}
	else if((NULL!=pLocalImageMed) && (nAudioPort>0) && pChInfo->nFaxMode)
	{
		// 7. 对Call进行赋值,包括"Payload值、Media的方向"

		//设置当前会话使用的Audio格式，该值为标准RTP Payload值
		pSipCall->nCurrPayload = 8;          //由于不进行Audio的格式协商，所以这里就写死A率
		
		nLocalAudioDirection = e_SYNSIP_MEDIATYPE_SENDRECV; 
		SipCallSetAudioDirection(hCall, TRUE, nLocalAudioDirection);		
		
		nRemoteAudioDirection = e_SYNSIP_MEDIATYPE_SENDRECV; 
		SipCallSetAudioDirection(hCall, FALSE, nRemoteAudioDirection);
		
		if(nLocalAudioDirection == e_SYNSIP_MEDIATYPE_SENDRECV) //重设本端语音方向为单向
		{
			if(nRemoteAudioDirection == e_SYNSIP_MEDIATYPE_SENDONLY)
				SipCallSetAudioDirection(hCall, TRUE, e_SYNSIP_MEDIATYPE_RECVONLY);
			else if(nRemoteAudioDirection == e_SYNSIP_MEDIATYPE_RECVONLY)
				SipCallSetAudioDirection(hCall, TRUE, e_SYNSIP_MEDIATYPE_SENDONLY);
		}
	
		// 10. 启动语音流开始工作
		nCardType = SIPGetBoardType(nBid);
		sRtpCodecSize.nG711_a = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nG711_a;
		sRtpCodecSize.nG711_u = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nG711_u;
		sRtpCodecSize.nG729_a = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nG729_a;
		sRtpCodecSize.nGSM = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nGSM;
		sRtpCodecSize.nG723 = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nG723;
		sRtpCodecSize.nIlbc = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nIlbc;
		sRtpCodecSize.nG722 = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nG722;
		sRtpCodecSize.nAMR = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nAMR;
		sRtpCodecSize.nSilk = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nSilk;
		sRtpCodecSize.nOpus = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nOpus;
		sRtpCodecSize.nSilk_8K = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nSilk_8K;
		sRtpCodecSize.nOpus_8K = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nOpus_8K;
		{
		
			in_addr inRemote;
			in6_addr inRemote_v6;
			if (CbIsIPv6(pSipCall->szRemoteSdpAaudioIp))
				inet_pton(AF_INET6, pSipCall->szRemoteSdpAaudioIp, (void *)&inRemote_v6);
			else
				inet_aton(pSipCall->szRemoteSdpAaudioIp,&inRemote);

			unsigned short usPort = pSipCall->nRemoteSdpAudioPort;

			if (0/*pSipCall->nCurrPayload != pSipCh->nCurrPayload*/)	//同一通呼叫里只有payload发生变化才需要ActiveRtpSession,传真通道不需要重新开关session，之前的session可以接着用！
			{
				POctChInfo tempInfo = &ActiveSessionCh[nBCh];
				if (tempInfo->nChState > 0)	//已经ActiveRtpSession过,需要断开oct里的rtp流
				{
					HwDeActiveRtpSession(nBid,nBCh);
				}

				tempInfo->octid = pChInfo->octid;
				tempInfo->nCurrPayload = pSipCall->nCurrPayload;
				tempInfo->nRtpPayload = pSipCall->nRtpPayload;
				tempInfo->nPtime = pSipCall->nPtime;
				tempInfo->nAmrAlign = nAmrAlign;

#if defined(S905X_LINUX)
				HwActiveRtpSession(nBid, nBCh, pSipCall->nCurrPayload, pSipCall->nRtpPayload, pSipCall->nPtime, Cfg.SipCfg.nRtp2833Payload, pChInfo->nSendDTMFType, pChInfo->nFaxMode,
								  pSipCall->szRemoteSdpAaudioIp, pSipCall->nRemoteSdpAudioPort);
				HwSetEncrypt(nBid,nBCh,enc_flag,enc11_value);
#else
				HwActiveRtpSession(nBid, pChInfo->octid, nBCh, pSipCall->nCurrPayload, pSipCall->nRtpPayload, pSipCall->nPtime, nAmrAlign,pChInfo->nSendDTMFType,pChInfo->nFaxMode);
#endif
				pSipCh->nCurrPayload = pSipCall->nCurrPayload;
				CbSipLogEx(INFO1, "EC: create new session(call=0x%x, Bid=%d, chid=%04d, localIP=%s, localPort=%d, remoteIP=%s, remotePort=%d, payload=%d,rtpPayload=%d,nPtime=%d) in SipUtilsStartMediaStreams\n",
					hCall, nBid, nBCh, Cfg.SipCfg.IpCfg[nBid].szBoardIP, nAudioPort,
					pSipCall->szRemoteSdpAaudioIp, pSipCall->nRemoteSdpAudioPort, pSipCall->nCurrPayload, pSipCall->nRtpPayload, pSipCall->nPtime);
			}

			if (CbIsIPv6(pSipCall->szRemoteSdpAaudioIp))
			{
				if (CheckTel2Tel_v6(pChInfo->octid, nBCh, (char *)&(inRemote_v6.s6_addr), pSipCh->nIPId))
				{
					BuildBind_Local_v6(pChInfo->octid, nBCh, 0, usPort, enc_flag, enc11_value, pSipCh->nIPId);
					int nRemoteOctid = 0;
					if(usPort >= Cfg.SipCfg.nSipMinRtpPort + SGW_IP_CH_NUM*4)
						nRemoteOctid = 1;
					BuildBind_Remote_v6(pChInfo->octid, nRemoteOctid, nBCh, 0, usPort, enc_flag, enc11_value, pSipCh->nIPId);
				}
				else
				{
					//这里就用eth1的地址吧
					BuildBind_Local_v6(pChInfo->octid, nBCh, 0, 0, enc_flag, enc11_value, pSipCh->nIPId);
					if(BuildBind_Remote_v6(pChInfo->octid, -1, nBCh, (char *)&(inRemote_v6.s6_addr), usPort, enc_flag, enc11_value, pSipCh->nIPId) == FALSE)
					{
						char szWarning[256] = {0};
						sprintf(szWarning,"WARNING:Bind_Remote(%s:%d) failed,the call maybe single-pass in SipUtilsStartMediaStreams!",pSipCall->szRemoteSdpAaudioIp,usPort);
						WriteToFile1("ErrorData",szWarning,0);
						WriteToFile1("warning.log",szWarning,1);
					}
				}
			}
			else
			{
				if (CheckTel2Tel(pChInfo->octid, nBCh, inRemote.s_addr, pSipCh->nIPId))
				{
					BuildBind_Local(pChInfo->octid, nBCh, 0, usPort, enc_flag, enc11_value, pSipCh->nIPId);
					int nRemoteOctid = 0;
					if(usPort >= Cfg.SipCfg.nSipMinRtpPort + SGW_IP_CH_NUM*4)
						nRemoteOctid = 1;
					BuildBind_Remote(pChInfo->octid, nRemoteOctid, nBCh, 0, usPort, enc_flag, enc11_value, pSipCh->nIPId);
				}
				else
				{
					//这里就用eth1的地址吧
					BuildBind_Local(pChInfo->octid, nBCh, 0, 0, enc_flag, enc11_value, pSipCh->nIPId);
					if(BuildBind_Remote(pChInfo->octid, -1, nBCh, inRemote.s_addr, usPort, enc_flag, enc11_value, pSipCh->nIPId) == FALSE)
					{
						char szWarning[256] = {0};
						sprintf(szWarning,"WARNING:Bind_Remote(%s:%d) failed,the call maybe single-pass in SipUtilsStartMediaStreams!",pSipCall->szRemoteSdpAaudioIp,usPort);
						WriteToFile1("ErrorData",szWarning,0);
						WriteToFile1("warning.log",szWarning,1);
					}
				}
			}
		}

		if(result == 0)
		{
			SipCallSetAudioRunFlag(hCall, e_SIP_CALL_AUDIO_OPEN);
		}
		else
		{
			CbSipLogEx(ERR, "EC: open sound error in SipUtilsStartMediaStreams(call=0x%x)\n",hCall); 
			goto STARTMEDIASTREAMERR;
		}
	}

	if(NULL != pRemoteSDPTemp)
	{
		CbSynSipSDPFreeResource(pRemoteSDPTemp);
		pRemoteSDPTemp = NULL;
	}
	if(NULL != pLocalSDPTemp)
	{
		CbSynSipSDPFreeResource(pLocalSDPTemp);	
		pLocalSDPTemp = NULL;
	}
	
	return 0;



STARTMEDIASTREAMERR:
	if(NULL != pRemoteSDPTemp)
	{
		CbSynSipSDPFreeResource(pRemoteSDPTemp);
		pRemoteSDPTemp = NULL;
	}
	if(NULL != pLocalSDPTemp)
	{
		CbSynSipSDPFreeResource(pLocalSDPTemp);		
		pLocalSDPTemp = NULL;
	}
	return -1;	
}


//对呼叫消息的SDP部分进行处理，启动语音流,ch为ip通道号（mgcp数字通道号-512=ip通道号）
int	SipUtilsStartMediaStreamsForOther(IN int nSiptrunkId, IN int chID, IN char * strremotesdp,OUT char* strlocalsdp, UCHAR enc_flag, UCHAR enc11_value, UCHAR sdp_flag)
{
	int					result = 0;
	SynSDPMessage* 		pLocalSDP = NULL;
	SynSDPMessage* 		pRemoteSDP = NULL;
#ifdef OCT_LINUX
	SynSDPConnection*	pLocalConn = NULL;
	SipChannel*			pChObj = NULL;
#endif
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
	int					nBid = -1;
	int					nBCh = -1;
	ESynCardType		nCardType = UNKNOWN_CARD_TYPE;
	RTPCodecSize sRtpCodecSize;
	int					nIntranet = 1;
	SynSDPMedia*		pLocalImageMed = NULL;
	SynSDPMedia*		pRemoteImageMed = NULL;
	int					nTempPayload = -1;
	SynSDPAttribute*	pRemoteAttrPtime = NULL;
	int					nPtime = -1;
	char 				szRemoteSdpAaudioIp[MAX_SIPIP_ADDR_LENGTH]; //远端的SDP中音频通道地址
	int					nRemoteSdpAudioPort;						//远端的SDP中音频通道端口
	int					nCurrPayload = -1;							//记录当前sdp协商最后的payload
	int					nRtpPayload = -1;							//记录当前sdp协商最后的rtp payload值
	DWORD				dwRtpPort = 0;								//本地sdp的端口
	char				szLocalAddress[MAX_SIPIP_ADDR_LENGTH];		//本地sdp的地址
	int                 nAmrAlign = 0;
	int					nSendDTMFType = 0;
	int					nFaxMode = 0;
	if (NULL == strremotesdp)
	{
		CbSipLogEx(ERR, "EC: param is invalid in SipUtilsStartMediaStreamsForOther\n");
		return -1;
	}

	nBid = GetBoardId(chID);
	nBCh = GetBChId(chID);

	PCH_INFO pChInfo = &Board[nBid].pCh[nBCh];

	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, chID, &pChObj);
	if (0 != result)
	{
		CbSipLogEx(ERR, "EC: not found channel in SipUtilsStartMediaStreamsForOther(chid=%04d)\n", chID);
		return -1;
	}

	 dwRtpPort = g_pSipCardMgr->pRTPPortRangeFor2561B[GetBoardId(chID)]->GetPort(GetBChId(chID));		//changed by netwolf for sc-5993

	if(1 == Cfg.SipCfg.nEnableNatArray[pChObj->nIPId] && Cfg.SipCfg.szMapIPArray[pChObj->nIPId] != '\0' && 1 == Cfg.SipCfg.nAlwaysMapAddr)
	{
		strncpy(szLocalAddress, Cfg.SipCfg.szMapIPArray[pChObj->nIPId], MAX_SIPIP_ADDR_LENGTH);
	}
	else
	{
		strncpy(szLocalAddress, Cfg.SipCfg.szSipIPArray[pChObj->nIPId], MAX_SIPIP_ADDR_LENGTH);
	}

	 result = CbSynSipSDPCompleteOther(nSiptrunkId, GetBoardId(chID), strremotesdp, &pRemoteSDP, &pLocalSDP, strlocalsdp, szLocalAddress, dwRtpPort);
	 if (result != 0)
	 {
		 CbSipLogEx(ERR, "EC: CbSynSipSDPCompleteOther fail in SipUtilsStartMediaStreamsForOther(chid=%04d siptrunkID %d)\n", chID, nSiptrunkId);
		 return -1;
	 }

	 if (sdp_flag == 0) //只要获取strlocalsdp就行了
	 {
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
		return 0;
	 }
	 
	if (NULL == pRemoteSDP || NULL == pLocalSDP)
	{
		CbSipLogEx(ERR, "EC: no sdp info in SipUtilsStartMediaStreamsForOther(local=%s,remote=%s)\n", \
			(pLocalSDP == NULL) ? "NULL" : "Not NULL", (pRemoteSDP == NULL) ? "NULL" : "Not NULL");

		goto STARTMEDIASTREAMERR;
	}

	// 2. 获得远端SDP内容的M行信息
	pRemoteMed = CbSynSipSDPGetMediaInfo(pRemoteSDP);
	pRemoteImageMed = CbSynSipSDPGetImageMediaInfo(pRemoteSDP);
	if ((pRemoteMed == NULL || pRemoteMed->m_port == NULL) && (pRemoteImageMed == NULL || pRemoteImageMed->m_port == NULL))
	{
		CbSipLogEx(ERR, "EC: get media fail by remote in SipUtilsStartMediaStreamsForOther\n");
		goto STARTMEDIASTREAMERR;
	}

	// 3. 获得远端SDP内容的C行信息
	pConnection = CbSipSDPGetConnection(pRemoteSDP);
	if (pConnection == NULL || pConnection->c_addr == NULL)
	{
		CbSipLogEx(ERR, "EC: get c line fail by remote in SipUtilsStartMediaStreamsForOther\n");
		goto STARTMEDIASTREAMERR;
	}
#ifdef OCT_LINUX
	pLocalConn = CbSipSDPGetConnection(pLocalSDP);
	if (pLocalConn == NULL || pLocalConn->c_addr == NULL)
	{
		CbSipLogEx(ERR, "EC: get c line fail by local in SipUtilsStartMediaStreamsForOther\n");
		goto STARTMEDIASTREAMERR;
	}
	if (!strcmp(pLocalConn->c_addr, pConnection->c_addr))
	{
		pChObj->Siprecvrtpinfo.bSameIpaddr = 1;
	}
	else
	{
		pChObj->Siprecvrtpinfo.bSameIpaddr = 0;
	}
#endif
	// 4. 将远端的IP与Port暂时保存下来
	if (pRemoteMed != NULL && pRemoteMed->m_port != NULL)
	{
		nRemoteSdpAudioPort = atoi(pRemoteMed->m_port);
		strcpy(szRemoteSdpAaudioIp, pConnection->c_addr);
	}
	else if (pRemoteImageMed != NULL && pRemoteImageMed->m_port != NULL)
	{
		nRemoteSdpAudioPort = atoi(pRemoteImageMed->m_port);
		strcpy(szRemoteSdpAaudioIp, pConnection->c_addr);
	}


	// 5. 获得本端SDP的M行信息
	pLocalMed = CbSynSipSDPGetMediaInfo(pLocalSDP);
	pLocalImageMed = CbSynSipSDPGetImageMediaInfo(pLocalSDP);
	if (pLocalMed != NULL && pLocalMed->m_port != NULL)
		nAudioPort = atoi(pLocalMed->m_port);
	else if (pLocalImageMed != NULL && pLocalImageMed->m_port != NULL)
		nAudioPort = atoi(pLocalImageMed->m_port);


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
					{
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
						
							if (nTempPayload == 96)
							{
								if (pRemoteAttrPtime != NULL && 0 == CbSynSipCommonStrncasecmp(pRemoteAttrPtime->a_att_field, "fmtp", 4))
								{
									if (strstr(pRemoteAttrPtime->a_att_value, "octet-align=1") == NULL) //不支持的amr对齐格式要跳过这种amr！
									{
										nAmrAlign = 0;
									}
									else
									{
										nAmrAlign = 1;
									}
								}
							}
							break;
						}
					}
					nPos2++;
				} while (pRemoteAttr != NULL);

				//++start++ add by fangbo for OS-12803, 2018-11-19 获取消息中第一次出现的ptime
				int nPosPtime = 0;
				SynSDPAttribute *pAttrPtime = NULL;
				do 
				{
					pAttrPtime = (SynSDPAttribute*)CbSynSipCommonListGetElement(&pRemoteMed->a_attributes, nPosPtime);
					if (pAttrPtime != NULL && 0 == CbSynSipCommonStrncasecmp(pAttrPtime->a_att_field, "ptime", 5))
					{
						if (pAttrPtime->a_att_value != NULL)
						{
							nPtime = atoi(pAttrPtime->a_att_value);
							break;   //只要获取到了ptime值就出来
						}
					}

					nPosPtime++;
				}while(pAttrPtime != NULL);

				if (-1 == nPtime)
				{
					if (g_SipTrunkCodecInfo[nSiptrunkId].nCodecCount > 0)
					{
						memcpy(&Cfg.SipCfg.IpCfg[nBid].SipTrunkCodec[nSiptrunkId],&g_SipTrunkCodecInfo[nSiptrunkId],sizeof(g_SipTrunkCodecInfo[nSiptrunkId]));
						memset(&g_SipTrunkCodecInfo[nSiptrunkId],0,sizeof(g_SipTrunkCodecInfo[nSiptrunkId]));
					}
					int nCodecLstNum = 0;
					for (nCodecLstNum = 0; nCodecLstNum < Cfg.SipCfg.IpCfg[nBid].SipTrunkCodec[nSiptrunkId].nCodecCount; nCodecLstNum++)
					{
						if (nTempPayload == Cfg.SipCfg.IpCfg[nBid].SipTrunkCodec[nSiptrunkId].nCodecLst[nCodecLstNum])
						{
							nPtime = Cfg.SipCfg.IpCfg[nBid].SipTrunkCodec[nSiptrunkId].nCodecTime[nCodecLstNum];
						}
					}	
				}
				//++end++ add by fangbo for OS-12803, 2018-11-19 获取消息中第一次出现的ptime
			}
			nCurrPayload = nTempPayload;
			nRtpPayload = atoi(pTmpPayload);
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
			//设置远端的RFC2833 DTMF TV Payload值
		}
		if (!bTvSetRemotePl)
			nTvRemoteNum = 0;

		// 10. 启动语音流开始工作
		nCardType = SIPGetBoardType(nBid);
		sRtpCodecSize.nG711_a = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nG711_a;
		sRtpCodecSize.nG711_u = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nG711_u;
		sRtpCodecSize.nG729_a = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nG729_a;
		sRtpCodecSize.nGSM = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nGSM;
		sRtpCodecSize.nG723 = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nG723;
		sRtpCodecSize.nIlbc = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nIlbc;
		sRtpCodecSize.nG722 = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nG722;
		sRtpCodecSize.nAMR = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nAMR;
		sRtpCodecSize.nSilk = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nSilk;
		sRtpCodecSize.nOpus = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nOpus;
		sRtpCodecSize.nSilk_8K = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nSilk_8K;
		sRtpCodecSize.nOpus_8K = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nOpus_8K;

		{
			//增加240B开始RTP
			in_addr inRemote;
			inet_aton(szRemoteSdpAaudioIp, &inRemote);

			unsigned short usPort = nRemoteSdpAudioPort;
			if (nCurrPayload != pChObj->nCurrPayload)	//同一通呼叫里只有payload发生变化才需要ActiveRtpSession
			{
				POctChInfo tempInfo = &ActiveSessionCh[nBCh];
#if !defined(S905X_LINUX)
				if (tempInfo->nChState > 0)	//已经ActiveRtpSession过,需要断开oct里的rtp流
				{
					if (pChInfo->nBindCh > 0)
					{
						HwDisconnectTerms(nBCh, pChInfo->nBindCh);
					}
					HwDeActiveRtpSession(nBid, nBCh);
				}
#endif
				//延迟打开TDM Term.如果绑定通道是TDM通道，那么在这个时候打开！
				if (pChInfo->nBindCh >= SGW_IP_CH_NUM)
				{
#if defined(S905X_LINUX)
					HwActiveRtpSession(nBid, pChInfo->nBindCh, 0, 0, 0, Cfg.SipCfg.nRtp2833Payload, pChInfo->nSendDTMFType, pChInfo->nFaxMode, 
						szRemoteSdpAaudioIp, nRemoteSdpAudioPort);
#else
					HwActiveRtpSession(nBid, 0, pChInfo->nBindCh, 0, 0, 0, 0, pChInfo->nSendDTMFType,pChInfo->nFaxMode);
#endif
				}


				tempInfo->octid = pChInfo->octid;
				tempInfo->nCurrPayload = nCurrPayload;
				tempInfo->nRtpPayload = nRtpPayload;
				tempInfo->nPtime = nPtime;
				tempInfo->nAmrAlign = nAmrAlign;

#if defined(S905X_LINUX)
				HwActiveRtpSession(nBid, nBCh, nCurrPayload, nRtpPayload, nPtime, Cfg.SipCfg.nRtp2833Payload, pChInfo->nSendDTMFType,pChInfo->nFaxMode,
								   szRemoteSdpAaudioIp, nRemoteSdpAudioPort);
				HwSetEncrypt(nBid,nBCh,enc_flag,enc11_value);
#else
				HwActiveRtpSession(nBid, pChInfo->octid, nBCh, nCurrPayload, nRtpPayload, nPtime, nAmrAlign, pChInfo->nSendDTMFType,pChInfo->nFaxMode);
#endif
				pChObj->nCurrPayload = nCurrPayload;
				CbSipLogEx(INFO1, "EC: create new session(Bid=%d, chid=%04d, localnetport=%d, localPort=%d, remoteIP=%s, remotePort=%d, payload=%d, rtpPayload=%d,ptime=%d)\n",
					 nBid, nBCh, pChObj->nIPId, nAudioPort,szRemoteSdpAaudioIp, nRemoteSdpAudioPort, nCurrPayload, nRtpPayload, nPtime);
#if !defined(S905X_LINUX)
				if (pChInfo->nBindCh > 0)
				{
					CbSipLogEx(INFO1, "EC: nBCh=%d,pChInfo->nBindCh=%d",nBCh,pChInfo->nBindCh);
					HwConnectOctTerms(nBCh, pChInfo->nBindCh);
				}
#endif
			}
#ifndef S905X_LINUX	
			if (CheckTel2Tel(pChInfo->octid, nBCh, inRemote.s_addr, pChObj->nIPId))
			{
				BuildBind_Local(pChInfo->octid, nBCh, 0, usPort, enc_flag, enc11_value, pChObj->nIPId);

				int nRemoteOctid = 0;
				if (usPort >= Cfg.SipCfg.nSipMinRtpPort + SGW_IP_CH_NUM * 4)
					nRemoteOctid = 1;
				BuildBind_Remote(pChInfo->octid, nRemoteOctid, nBCh, 0, usPort, enc_flag, enc11_value, pChObj->nIPId);
			}
			else
			{
				//这里就用eth1的地址吧
				BuildBind_Local(pChInfo->octid, nBCh, 0, 0, enc_flag, enc11_value, pChObj->nIPId);
				if (BuildBind_Remote(pChInfo->octid, -1, nBCh, inRemote.s_addr, usPort, enc_flag, enc11_value, pChObj->nIPId) == FALSE)
				{
					char szWarning[256] = { 0 };
					sprintf(szWarning, "WARNING:Bind_Remote(%s:%d) failed,the call maybe single-pass in SipUtilsStartMediaStreamsForOther.!", szRemoteSdpAaudioIp, usPort);
					WriteToFile1("ErrorData", szWarning, 0);
					WriteToFile1("warning.log", szWarning, 1);
				}
			}
			//			BuildBind_Remote(nBCh,inRemote.s_addr,usPort);
#endif
		}

		if (result == 0)
		{
		}
		else
		{
			CbSipLogEx(ERR, "EC: open sound error in SipUtilsStartMediaStreamsOther(chid=%04d)\n", chID);
			goto STARTMEDIASTREAMERR;
		}
	}
	else if ((NULL != pLocalImageMed) && (nAudioPort>0) && pChInfo->nFaxMode)
	{
		// 7. 对Call进行赋值,包括"Payload值、Media的方向"

		//设置当前会话使用的Audio格式，该值为标准RTP Payload值
		nCurrPayload = 8;          //由于不进行Audio的格式协商，所以这里就写死A率

		// 10. 启动语音流开始工作
		nCardType = SIPGetBoardType(nBid);
		sRtpCodecSize.nG711_a = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nG711_a;
		sRtpCodecSize.nG711_u = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nG711_u;
		sRtpCodecSize.nG729_a = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nG729_a;
		sRtpCodecSize.nGSM = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nGSM;
		sRtpCodecSize.nG723 = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nG723;
		sRtpCodecSize.nIlbc = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nIlbc;
		sRtpCodecSize.nG722 = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nG722;
		sRtpCodecSize.nAMR = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nAMR;
		sRtpCodecSize.nSilk = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nSilk;
		sRtpCodecSize.nOpus = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nOpus;
		sRtpCodecSize.nSilk_8K = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nSilk_8K;
		sRtpCodecSize.nOpus_8K = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nOpus_8K;

		{
			//增加240B开始RTP

			in_addr inRemote;
			inet_aton(szRemoteSdpAaudioIp, &inRemote);

			unsigned short usPort = nRemoteSdpAudioPort;

			if (nCurrPayload != pChObj->nCurrPayload)	//同一通呼叫里只有payload发生变化才需要ActiveRtpSession
			{
				POctChInfo tempInfo = &ActiveSessionCh[nBCh];
				if (tempInfo->nChState > 0)	//已经ActiveRtpSession过,需要断开oct里的rtp流
				{
					HwDeActiveRtpSession(nBid, nBCh);
				}


				//延迟打开TDM Term.如果绑定通道是TDM通道，那么在这个时候打开！
				if (pChInfo->nBindCh >= SGW_IP_CH_NUM)
				{
#if defined(S905X_LINUX)
					HwActiveRtpSession(nBid, pChInfo->nBindCh, 0, 0, 0, Cfg.SipCfg.nRtp2833Payload, pChInfo->nSendDTMFType,pChInfo->nFaxMode,
									   szRemoteSdpAaudioIp, nRemoteSdpAudioPort);
#else
					HwActiveRtpSession(nBid, 0, pChInfo->nBindCh, 0, 0, 0, 0, pChInfo->nSendDTMFType,pChInfo->nFaxMode);
#endif
				}


				tempInfo->octid = pChInfo->octid;
				tempInfo->nCurrPayload = nCurrPayload;
				tempInfo->nRtpPayload = nRtpPayload;
				tempInfo->nPtime = nPtime;
				tempInfo->nAmrAlign = nAmrAlign;

#if defined(S905X_LINUX)
				HwActiveRtpSession(nBid, nBCh,nCurrPayload, nRtpPayload, nPtime, Cfg.SipCfg.nRtp2833Payload, pChInfo->nSendDTMFType,pChInfo->nFaxMode, 
								   szRemoteSdpAaudioIp, nRemoteSdpAudioPort);
				HwSetEncrypt(nBid,nBCh,enc_flag,enc11_value);
#else
				HwActiveRtpSession(nBid, pChInfo->octid, nBCh,nCurrPayload, nRtpPayload, nPtime, nAmrAlign, pChInfo->nSendDTMFType,pChInfo->nFaxMode);
#endif
				pChObj->nCurrPayload = nCurrPayload;
				CbSipLogEx(INFO1, "EC: create new session(Bid=%d, chid=%04d, localIP=%s, localPort=%d, remoteIP=%s, remotePort=%d, payload=%d,rtpPayload=%d,nPtime=%d) in SipUtilsStartMediaStreamsForOther\n",
					nBid, nBCh, Cfg.SipCfg.IpCfg[nBid].szBoardIP, nAudioPort,
					szRemoteSdpAaudioIp, nRemoteSdpAudioPort, nCurrPayload, nRtpPayload, nPtime);

#if !defined(S905X_LINUX)
				if (pChInfo->nBindCh > 0)
				{
					CbSipLogEx(INFO1, "EC: nBCh=%d,pChInfo->nBindCh=%d",nBCh,pChInfo->nBindCh);
					HwConnectOctTerms(nBCh, pChInfo->nBindCh);
				}
#endif
			}
#ifndef S905X_LINUX	
			if (CheckTel2Tel(pChInfo->octid, nBCh, inRemote.s_addr, pChObj->nIPId))
			{
				BuildBind_Local(pChInfo->octid, nBCh, 0, usPort, enc_flag, enc11_value, pChObj->nIPId);
				int nRemoteOctid = 0;
				if (usPort >= Cfg.SipCfg.nSipMinRtpPort + SGW_IP_CH_NUM * 4)
					nRemoteOctid = 1;
				BuildBind_Remote(pChInfo->octid, nRemoteOctid, nBCh, 0, usPort, enc_flag, enc11_value, pChObj->nIPId);
			}
			else
			{
				//这里就用eth1的地址吧
				BuildBind_Local(pChInfo->octid, nBCh, 0, 0, enc_flag, enc11_value, pChObj->nIPId);
				if (BuildBind_Remote(pChInfo->octid, -1, nBCh, inRemote.s_addr, usPort, enc_flag, enc11_value, pChObj->nIPId) == FALSE)
				{
					char szWarning[256] = { 0 };
					sprintf(szWarning, "WARNING:Bind_Remote(%s:%d) failed,the call maybe single-pass in SipUtilsStartMediaStreamsForOther!", szRemoteSdpAaudioIp, usPort);
					WriteToFile1("ErrorData", szWarning, 0);
					WriteToFile1("warning.log", szWarning, 1);
				}
			}

			//			BuildBind_Remote(nBCh,inRemote.s_addr,usPort);
#endif
		}

		if (result == 0)
		{

		}
		else
		{
			CbSipLogEx(ERR, "EC: open sound error in SipUtilsStartMediaStreamsForOther(chid=%04d)\n", chID);
			goto STARTMEDIASTREAMERR;
		}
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

	return 0;



STARTMEDIASTREAMERR:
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

	return -1;
}

extern void BreakBind(int octid,int nCh);

//停止ip session,重建tdm term:ip ch和tdm的绑定关系在初始化的时候绑定好！绑定关系TDMCh-512=ipch
int	SipUtilsStopMediaStreamsForOther(IN int chID)
{
	SipChannel*			pSipCh = NULL;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();

	int nBid = GetBoardId(chID);
	int nBCh = GetBChId(chID);

	// 1. Locate the Channel Object
	if (SipChMgrFindCh(g_pSipCardMgr->hChMgr, chID, &pSipCh) != 0)
	{
		CbSipLogEx(ERR, "LC: not found channel(chid=%04d) in SipUtilsStopMediaStreamsForOther\n", chID);
		return FALSE;
	}
	pSipCh->nCurrPayload = -1;

	HwDeActiveRtpSession(nBid, nBCh);
	InitActiveSessionCh(chID);

#if defined(SBC200) ||defined(SBC60)
#else
	//重建tdm term
	HwDeActiveRtpSession(IP_BOARD_ID, chID + SGW_IP_CH_NUM);	//重建数字Term！
#endif

#ifndef S905X_LINUX 
	PCH_INFO pChInfo = &Board[nBid].pCh[nBCh];	
	BreakBind(pChInfo->octid,nBCh);
#endif
}

//将所有数字通道和ip通道建立好绑定关系。绑定关系:TDMCh-512=ipch
int SipUtilsBindIPAndTDMCh()
{
	int i = 0;

	for (i = 0; i < Cfg.nMaxAppCh - SGW_IP_CH_NUM; i++)
	{
		PCH_INFO pCh = &Board[pAppCh[i].nBId].pCh[pAppCh[i].nBCh];
		PCH_INFO pChDGT = &Board[pAppCh[i + SGW_IP_CH_NUM].nBId].pCh[pAppCh[i + SGW_IP_CH_NUM].nBCh];

		pCh->octid = pChDGT->octid;
		pCh->octidused = pCh->octid + 1;

		pCh->nBindCh = i + SGW_IP_CH_NUM;
		pChDGT->nBindCh = i;
	}
	
}




//本函数解析SDP(pszBuf)中的DTMF字符
static int SipUtilsParseInfoSdp4Dtmf(char* pszBuf,  int len, char* pszDtmf)
{
	char*	equal = NULL;
	char*	crlf = NULL;
	char	header[256] = {'\0'};

	if(len > 255)
		return -1;
	
	equal = pszBuf;
	while( (*equal != '=') && (*equal != '\0') )
		equal++;
	
	if(*equal == '\0')
		return -1;
	
	if(equal == pszBuf)
		return -1;
	
	if(NULL == CbSynSipCommonStrncpy((header), pszBuf, equal-pszBuf))
		return -1;
	
	if(0 != strcmp(header, "Signal"))
		return -1;
	
	crlf = equal + 1;
	while((*crlf != '\r') && (*crlf != '\n') && (*crlf != '\0'))
		crlf++;
	
	if(*crlf == '\0')
		return -1;
	
	if(crlf == equal + 1)
		return -1;  /*Signal=\r ??bad header*/
	
	if(NULL == CbSynSipCommonStrncpy(pszDtmf, equal+1, crlf-(equal+1)))
		return -1;
	
	return 0;
}

// +++Start+++ modified by hunnad for autodialresult,2007.12.11
//完成Call与Channel的分离，并将Call由Active改成pending
int SipUtilsCallDetachWithChannel(IN SipChannel* pChObj, IN	ESipCallState eCallState, IN ESipCallStateChgRs	eCallRs, 
								  IN int wDialResult, 
								  IN int wFailReason,
								  IN BOOL bDialOut)
{
	int					result = 0;
	SynSipCallHandle	hCall = NULL;
	PCH_INFO			pSsmCh = NULL;

	if(NULL==pChObj || pChObj->dwID<0)
	{
		CbSipLogEx(ERR, "LC: param is invalid in SipUtilsCallDetachWithChannel\n");
		return -1;
	}
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;

	}
	// 1. Detach Channel from Active Call
	result = SipCallMgrDetachActiveCallByCh(g_pSipCardMgr->hCallMgr, pChObj->dwID, &hCall);
	if(NULL==hCall || 0!=result)
	{
		CbSipLogEx(ERR, "LC: detach fail in SipUtilsCallDetachWithChannel(call=0x%x,chid=%04d)\n",
			hCall,pChObj->dwID);
		return -1;
	}

	// 3. Reset Channel State
	//+++start+++ changed by netwolf for gw,呼叫转移时不能把通道状态变为idle
	if(eCallState == e_SIP_CALL_STATE_LOCK)
		SipChSetCurrentState(pChObj, e_SIP_CHANNEL_LOCK, TRUE);
	else
		SipChSetCurrentState(pChObj, e_SIP_CHANNEL_IDLE, TRUE);
	//+++ end +++ changed by netwolf for gw,呼叫转移时不能把通道状态变为idle
	
	// 2. Set Call State and Change Reason
	if(TRUE == bDialOut)
		SipCallSetAutoDialResultAndState(hCall, eCallState, eCallRs, wDialResult, wFailReason);
	else
		SipCallSetCurrState(hCall, eCallState, eCallRs, TRUE);
	// 4. Clear Channel Number for Call
	SipCallSetAppChID(hCall, -1);

	// 5. Clear DTMF Buffer
	pSsmCh = &Board[pAppCh[pChObj->dwID].nBId].pCh[pAppCh[pChObj->dwID].nBCh];
	if(NULL != pSsmCh)
	{
		CancelWaitDtmf(pSsmCh);
		ClearRxDtmfBuf(pSsmCh);	
	}

// 	CbSipLogEx(INFO1, "LC: detach ok(call=0x%x,chid=%04d)\n",hCall,pChObj->dwID);
	return 0;
}

int SipUtilsCallDetachWithChannel2(IN SipChannel* pChObj, IN	ESipCallState eCallState, IN ESipCallStateChgRs	eCallRs, 
								  IN int wDialResult, 
								  IN int wFailReason,
								  IN BOOL bDialOut)
{
	int					result = 0;
	SynSipCallHandle	hCall = NULL;
	PCH_INFO			pSsmCh = NULL;
	
	if(NULL==pChObj || pChObj->dwID<0)
	{
		CbSipLogEx(ERR, "LC: param is invalid in SipUtilsCallDetachWithChannel\n");
		return -1;
	}
	
	// 1. Detach Channel from Active Call
	result = SipCallMgrDetachActiveCallByCh(g_pSipCardMgr->hCallMgr, pChObj->dwID, &hCall);
	if(NULL==hCall || 0!=result)
	{
		CbSipLogEx(ERR, "LC: detach fail in SipUtilsCallDetachWithChannel(call=0x%x,chid=%04d)\n",
			hCall,pChObj->dwID);
		return -1;
	}
	
	// 3. Reset Channel State
/*	SipChSetCurrentState(pChObj, e_SIP_CHANNEL_IDLE, TRUE);*/
	
	// 2. Set Call State and Change Reason
	if(TRUE == bDialOut)
		SipCallSetAutoDialResultAndState(hCall, eCallState, eCallRs, wDialResult, wFailReason);
	else
		SipCallSetCurrState(hCall, eCallState, eCallRs, TRUE);
	
	// 4. Clear Channel Number for Call
	SipCallSetAppChID(hCall, -1);
	
	// 5. Clear DTMF Buffer
	pSsmCh = &Board[pAppCh[pChObj->dwID].nBId].pCh[pAppCh[pChObj->dwID].nBCh];
	if(NULL != pSsmCh)
	{
		CancelWaitDtmf(pSsmCh);
		ClearRxDtmfBuf(pSsmCh);	
	}
//	SipChSetCurrentState(pChObj, e_SIP_CHANNEL_IDLE, TRUE);
	// 	CbSipLogEx(INFO1, "LC: detach ok(call=0x%x,chid=%04d)\n",hCall,pChObj->dwID);
	return 0;
}
// +++End+++ modified by hunnad for autodialresult,2007.12.11

int SipUtilsChannelDetachWithCall(IN SipChannel* pChObj, IN	ESipChState eChState)
{
	int		result = 0;
	SynSipCallHandle	hCall = NULL;
	PCH_INFO			pSsmCh = NULL;
	
	if(NULL==pChObj || pChObj->dwID<0)
	{
		CbSipLogEx(ERR, "LC: param is invalid in SipUtilsChannelDetachWithCall\n");
		return -1;
	}
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	// 1. Detach Channel from Active Call
	result = SipCallMgrDetachActiveCallByCh(g_pSipCardMgr->hCallMgr, pChObj->dwID, &hCall);
	if(0 != result)
	{
		CbSipLogEx(ERR, "LC: detach fail in SipUtilsChannelDetachWithCall(chid=%04d)\n",
			pChObj->dwID);
		return -1;
	}
	
	// 2. Reset Channel State
	SipChSetCurrentState(pChObj, eChState, TRUE);
	
	// 3. Clear Channel Number for Call
	SipCallSetAppChID(hCall, -1);
	
	// 4. Clear DTMF Buffer
	pSsmCh = &Board[pAppCh[pChObj->dwID].nBId].pCh[pAppCh[pChObj->dwID].nBCh];
	if(NULL != pSsmCh)
	{
		CancelWaitDtmf(pSsmCh);
		ClearRxDtmfBuf(pSsmCh);	
	}
	
	CbSipLogEx(INFO1, "LC: detach with call ok(chid=%04d)\n",pChObj->dwID);
	return 0;
}

int	SipDestorySipStack(IN SipCardManager*& pBuf)
{
	int	 i = 0;
	SmartLock smtLock(&csSipGlobalLock);
	if (pBuf == NULL)
		return -1;

	// Todo: exit the programming must wait the unregister response complete
	if (!Cfg.SipCfg.nUseGroupByIp)
	{
		//取消所有通道的注册
		SipChannelMgr* pChMgr = g_pSipCardMgr->hChMgr;
		if (pChMgr != NULL)
		{	
			smtLock.SLock();
			CbSynSipCommonMutexLock(pChMgr->pChanMgrLock);
			list<SipChannel*>::iterator	iter;
			for(iter = pChMgr->lstChannel.begin(); iter != pChMgr->lstChannel.end(); iter++)
			{
				if((*iter)->SipChRegInfo.nChRegId > 0)
				{	
					(*iter)->SipChRegInfo.isUpdateRegister = FALSE;
					CbSynSipStackRegisterMake(GetBoardId((*iter)->dwID),
						(*iter)->SipChRegInfo.szChUserName, 
						NULL, 
						(*iter)->SipChRegInfo.szChPassword,
						(*iter)->SipChRegInfo.szChRealm,
						(*iter)->SipChRegInfo.szChLocalIdentity, 
						(*iter)->SipChRegInfo.szChServerAddress,
						NULL, NULL, 0, 0, &(*iter)->SipChRegInfo.nChRegId,0,
						(*iter)->SipChRegInfo.szChLocalIdentity, Cfg.SipCfg.dwSipPortArray[(*iter)->nPortId]);
					
					(*iter)->SipChRegInfo.nChRegExpires = 0;
					(*iter)->SipChRegInfo.bChUnRegistering = TRUE;			
				}
			}
			CbSynSipCommonMutexUnLock(pChMgr->pChanMgrLock);
			smtLock.SUnLock();
		}
		
		for(i=0; i<Cfg.nTotalBoards; i++)
		{
			//取消所有板卡的注册
			if (Cfg.SipCfg.IpCfg[i].nRegId >0)
			{
				Cfg.SipCfg.IpCfg[i].isUpdateRegister = FALSE;
				CbSynSipStackRegisterMake(i,Cfg.SipCfg.IpCfg[i].szRegUserName, NULL, Cfg.SipCfg.IpCfg[i].szRegPasswd, Cfg.SipCfg.IpCfg[i].szRegReal,Cfg.SipCfg.IpCfg[i].szLocalIdentity,
										Cfg.SipCfg.IpCfg[i].szRegServerAddress,NULL, NULL, 0, 0, &Cfg.SipCfg.IpCfg[i].nRegId,0,Cfg.SipCfg.szSipIP, Cfg.SipCfg.dwSipPortArray[0]);
				Cfg.SipCfg.IpCfg[i].nRegExpires = 0;
				Cfg.SipCfg.IpCfg[i].bUnRegistering = TRUE;
			}
		}
		if(g_mpRegisterSipInfo.size())
		{
			//vector<PRegisterSipInfo>::iterator iter;
			map<int,PRegisterSipInfo>::iterator iter;
			for (iter = g_mpRegisterSipInfo.begin(); iter != g_mpRegisterSipInfo.end(); iter++)
			{
				if (iter->second->nRegisterID > 0)
				{
					iter->second->isUpdateRegister = FALSE;
                    /* +++ start +++ add by zhanghaihua for GS1130-10 */
                    /* 此处执行取消注册操作，因此设置对应标志位 */
                    iter->second->bUnRegistering = TRUE;
                    /* +++ end +++ 2014.05.08 */
					CbSynSipStackRegisterMake(-1, iter->second->szRegUserName, NULL, iter->second->szRegPasswd, iter->second->szRegReal, iter->second->szLocalIdentity, iter->second->szRegServerAddress, 
						iter->second->szContact, NULL, 0, 0, &iter->second->nRegisterID, iter->second->nSipTransportProtocol, iter->second->pLocalSipUsedEthIp, iter->second->ulLocalSipUsedEthPort);
					iter->second->nRegExpires = 0;
				}
			}
		}
		Sleep(500); //wait for Unregister complete
	}
	g_pSipCardMgr->bStopSipThread = TRUE;
	g_bExitSipEventThread = TRUE;

	Sleep (100); //wait for hSipEvtThread close
	for(i=0; i<Cfg.nSipEvtThreadPool; i++)
	{
		if(hSipEvtThread[i])
		{
			//WaitForSingleObject(hSipEvtThread[i], 300);
			CloseHandle(hSipEvtThread[i]);
			hSipEvtThread[i] = NULL;
		}
	}


#if defined(SMG3064_FR)|| defined(SBO2000_FR) || defined(SBC200) ||defined(SBC60)

	if (hSipEvtThreadFR)
	{
		CloseHandle(hSipEvtThreadFR);
		hSipEvtThreadFR = NULL;
	}
#endif

	smtLock.SLock();
	if(NULL != pBuf->hCallMgr)
	{
		SipCallMgrDestruct(pBuf->hCallMgr);
	}

	if(NULL != pBuf->hChMgr)
	{
		SipChMgrDestruct(pBuf->hChMgr);
	}
	smtLock.SUnLock();

	//240B 的RTP不用在这里进行销毁管理
	CbrtpDestoryStack();
	CbrtpDisplayGlobalStats();
	CbSynSipStackDestruct();

	if(NULL != pBuf->pRTPPortRangeFor32A)
	{
		delete  pBuf->pRTPPortRangeFor32A;
		pBuf->pRTPPortRangeFor32A = NULL;
	}
	
	//+++start+++ changed by netwolf for sc-5993
	for(i=0; i<Cfg.nTotalBoards; i++)
	{
		if (SIPGetBoardType(i) == SHN_240B_SIP && NULL != g_pSipCardMgr->pRTPPortRangeFor2561B[i])
		{
			delete g_pSipCardMgr->pRTPPortRangeFor2561B[i];
			g_pSipCardMgr->pRTPPortRangeFor2561B[i] = NULL;
		}
	}
	//+++ end +++ changed by netwolf for sc-5993

	delete pBuf; 
	pBuf = NULL;
	g_bSipStackStart = FALSE; //added by xxj for IP卡重启用板卡Test崩溃 2012.08.21
	DeleteCriticalSection(&csSipGlobalLock);

	return 0;
}

//+++start+++ added by xudong for sip truck,2013.03.18
int SipCallLegDialOutByRegId(IN char* pFromUrl, IN	LPCSTR pToUrl, IN char* pRouteAddr,IN void* pAppBuf, 
							 IN char* pNatAddr, IN	int dwNatPort,IN int ChID,IN int nRegId,IN BOOL bHoldChannel)
{
	int					result = 0;
	SynSipCallHandle	hCall = NULL;
	SipChannel*			pChObj = NULL;
	ESipChState			eChState = e_SIP_CHANNEL_IDLE;
	ESipCallState		eCallState = e_SIP_CALL_STATE_IDLE;
	PCH_INFO			pCh = NULL;

	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	// 1. Check Channel Numbet, Hold the Channel Object
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, ChID, &pChObj);
	if(result!=0 || pChObj==NULL)
	{
		CbSipLogEx(ERR, "LC: channel(chid=%04d) is invalid in SipCallLegDialOut\n",ChID);
		return -1;
	}
	
	if (pChObj->nDirection == 0)
	{
		CbSipLogEx(ERR, "LC: channel(chid=%04d) is unallowed CallOut\n",ChID);
		return -1;
	}
	eChState = SipChGetCurrentState(pChObj, FALSE);
	switch(eChState)
	{
	case e_SIP_CHANNEL_IDLE:
		SipChSetCurrentState(pChObj, e_SIP_CHANNEL_HOLD, TRUE);
		break;
		
	case e_SIP_CHANNEL_LOCK:
		SipChSetCurrentState(pChObj, e_SIP_CHANNEL_HOLD, TRUE);
		eCallState = e_SIP_CALL_STATE_LOCK; 
		break;
		
	case e_SIP_CHANNEL_HOLD:
		if(bHoldChannel)
		{
			break;
		}
		else
		{
			CbSipLogEx(ERR, "A3: channel(chid=%04d) is using in SipCallLegDialOut(chState=%d)\n",ChID,eChState);
			return -1;
		}
		
		
	default:
		CbSipLogEx(ERR, "LC: channel(chid=%04d) is using in SipCallLegDialOut\n",ChID);
		return -1;
	}
	
	// Note: 这里往下,发生错误时,应: 复位Channel的状态
	// 2. if Caller Flag is Set, Make Call will Using the Set Value
	// 3. Create new Active Call Object
	result = SipCallMgrCreateActiveCall(ChID, g_pSipCardMgr->hCallMgr, e_SIP_DIRECTION_OUTGOING,eCallState,&hCall);
	if(result!=0 || hCall==NULL)
	{
		SipChSetCurrentState(pChObj, eChState, TRUE);
		CbSipLogEx(ERR, "LC: create active call fail in SipCallLegDialOut\n");		
		return -1;
	}
	
	pCh = &Board[pAppCh[pChObj->dwID].nBId].pCh[pAppCh[pChObj->dwID].nBCh];
	
	SipCall *pCall = (SipCall*)hCall;


	//初始化call的srtp参数，用于后续sdp协商
	pCall->bUseSrtpInOffer = pChObj->bUseSrtpInOffer;
	pCall->nSrtpCryptoSize = GenerateSrtpMasterKeys(pCall->srtpcrypto_generate);

	pCall->bFaxFlag = FALSE;
	// 5. Call Out, Call's State change to "Dialing" only when Make Call OK
	result = SipCallMakeByRegId(ChID, nRegId, hCall, pFromUrl, pToUrl, pRouteAddr, pAppBuf, pNatAddr, dwNatPort, bHoldChannel);
	if(result != 0)
	{
		SipCallMgrDeleteActiveCallByCh(g_pSipCardMgr->hCallMgr, ChID);
	    CbSipLogEx(ERR, "LC: make call fail in SipCallLegDialOut(chid=%04d)\n",ChID);	
		//+++Start+++ added by xxj for make the call fail if fail to stun 2013.02.27
		if(result == -2)
		{
			/* 外呼失败原因 */
			SipCbSetAutoDialResult(ChID,DIAL_STUN_FAILED,ATDL_IPStunFail);
			pCh->pCallOp->wCallStep = S_CALL_PENDING;
			pChObj->nSipPendingReason = IP_STUN_FAILED;
			SipChSetCurrentState(pChObj,e_SIP_STUN_FAILED,TRUE);
			return result;
		}//+++End+++ added by xxj for make the call fail if fail to stun 2013.02.27
		else
		{
			SipChSetCurrentState(pChObj, eChState, TRUE);
		}	
		return -1;
	}
#if defined(S905X_LINUX)
	pCh->SipMsg4Ch.bConnect = false;
	pCh->SipMsg4Ch.bSendInviteComplete = false;
	pCh->SipMsg4Ch.bModifiedT38 = false;
	pCh->SipMsg4Ch.bFaxStat = false;
#else
	SipMsg4Ch[ChID].bSendInviteComplete = false; 
	SipMsg4Ch[ChID].bConnect = false;
	SipMsg4Ch[ChID].bModifiedT38 = false;
	SipMsg4Ch[ChID].nTdmDetectFaxTone = 0;
#endif

	// 4. Change State for Channel
	SipChSetCurrentState(pChObj, e_SIP_CHANNEL_USED, TRUE);
	
	// 6. Set Progress for Dial Out Result 
	SipCbSetAutoDialResult(ChID, DIAL_DIALING, -1);
	
	CbSipLogEx(INFO1, "LC: dial ok(call=0x%x,chid=%04d)\n",hCall,ChID); 	
	return 0;
}
//+++ end +++ added by xudong for sip truck,2013.03.18

int SipCallLegDialOut(IN char* pFromUrl, IN	LPCSTR pToUrl, IN char* pRouteAddr,IN void* pAppBuf, 
					  IN char* pNatAddr, IN	int dwNatPort,IN int ChID,IN BOOL bHoldChannel)
{
	int					result = 0;
	SynSipCallHandle	hCall = NULL;
	SipChannel*			pChObj = NULL;
	ESipChState			eChState = e_SIP_CHANNEL_IDLE;
	ESipCallState		eCallState = e_SIP_CALL_STATE_IDLE;
	PCH_INFO			pCh = NULL;

	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	// 1. Check Channel Numbet, Hold the Channel Object
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, ChID, &pChObj);
	if(result!=0 || pChObj==NULL)
	{
		CbSipLogEx(ERR, "LC: channel(chid=%04d) is invalid in SipCallLegDialOut\n",ChID);
		return -1;
	}
	
	if (pChObj->nDirection == 0)
	{
		CbSipLogEx(ERR, "LC: channel(chid=%04d) is unallowed CallOut\n",ChID);
		return -1;
	}
	eChState = SipChGetCurrentState(pChObj, FALSE);
	switch(eChState)
	{
	case e_SIP_CHANNEL_IDLE:
		SipChSetCurrentState(pChObj, e_SIP_CHANNEL_HOLD, TRUE);
		break;
		
	case e_SIP_CHANNEL_LOCK:
		SipChSetCurrentState(pChObj, e_SIP_CHANNEL_HOLD, TRUE);
		eCallState = e_SIP_CALL_STATE_LOCK; 
		break;
		
	case e_SIP_CHANNEL_HOLD:
		if(bHoldChannel)
		{
			break;
		}
		else
		{
			CbSipLogEx(ERR, "A3: channel(chid=%04d) is using in SipCallLegDialOut(chState=%d)\n",ChID,eChState);
			return -1;
		}
		
		
	default:
		CbSipLogEx(ERR, "LC: channel(chid=%04d) is using in SipCallLegDialOut\n",ChID);
		return -1;
	}
	
	// Note: 这里往下,发生错误时,应: 复位Channel的状态
	// 2. if Caller Flag is Set, Make Call will Using the Set Value
	// 3. Create new Active Call Object
	result = SipCallMgrCreateActiveCall(ChID, g_pSipCardMgr->hCallMgr, e_SIP_DIRECTION_OUTGOING,eCallState,&hCall);
	if(result!=0 || hCall==NULL)
	{
		SipChSetCurrentState(pChObj, eChState, TRUE);
		CbSipLogEx(ERR, "LC: create active call fail in SipCallLegDialOut\n");		
		return -1;
	}
	
	pCh = &Board[pAppCh[pChObj->dwID].nBId].pCh[pAppCh[pChObj->dwID].nBCh];

	SipCall *pCall = (SipCall*)hCall;


	//初始化call的srtp参数，用于后续sdp协商
	pCall->bUseSrtpInOffer = pChObj->bUseSrtpInOffer;
	pCall->nSrtpCryptoSize = GenerateSrtpMasterKeys(pCall->srtpcrypto_generate);

	pCall->bFaxFlag = FALSE;
	// 5. Call Out, Call's State change to "Dialing" only when Make Call OK
	result = SipCallMake(ChID, hCall, pFromUrl, pToUrl, pRouteAddr, pAppBuf, pNatAddr, dwNatPort, bHoldChannel);
	if(result != 0)
	{
		SipCallMgrDeleteActiveCallByCh(g_pSipCardMgr->hCallMgr, ChID);
		CbSipLogEx(ERR, "LC: make call fail in SipCallLegDialOut(chid=%04d)\n",ChID);	
		//+++Start+++ added by xxj for make the call fail if fail to stun 2013.02.27
		if(result == -2)
		{
			/* 外呼失败原因 */
			SipCbSetAutoDialResult(ChID,DIAL_STUN_FAILED,ATDL_IPStunFail);
			pCh->pCallOp->wCallStep = S_CALL_PENDING;
			pChObj->nSipPendingReason = IP_STUN_FAILED;
			SipChSetCurrentState(pChObj,e_SIP_STUN_FAILED,TRUE);
			return result;
		}//+++End+++ added by xxj for make the call fail if fail to stun 2013.02.27
		else
		{
			SipChSetCurrentState(pChObj, eChState, TRUE);
		}	
		return -1;
	}

#if defined(S905X_LINUX)
	pCh->SipMsg4Ch.bConnect = false;
	pCh->SipMsg4Ch.bSendInviteComplete = false;
	pCh->SipMsg4Ch.bModifiedT38 = false;
	pCh->SipMsg4Ch.bFaxStat = false;
#else
	SipMsg4Ch[ChID].bSendInviteComplete = false; 
	SipMsg4Ch[ChID].bConnect = false;
	SipMsg4Ch[ChID].bModifiedT38 = false;
	SipMsg4Ch[ChID].nTdmDetectFaxTone = 0;
#endif
	// 4. Change State for Channel
	SipChSetCurrentState(pChObj, e_SIP_CHANNEL_USED, TRUE);

	// 6. Set Progress for Dial Out Result 
	SipCbSetAutoDialResult(ChID, DIAL_DIALING, -1);

	CbSipLogEx(INFO1, "LC: dial ok(call=0x%x,chid=%04d)\n",hCall,ChID); 	
	return 0;
}

DWORD dwPreTickCount = 0;	//1秒钟产生一个空的回调事件，用于上层处理定时业务。
								  
int	ProcessSipEventRoute()
{
	int					result = 0;
	osip_event_t*		pEvent = NULL;
	DWORD				dwNowTick = 0;
	int					nCallbackResult = 0;


	//不管有没有消息发生，定时产生空回调事件。
		dwNowTick = GetTickCount();
		if (dwNowTick - dwPreTickCount >= 1000)
		{
			if (g_lpfnSipEventCallback != NULL)
			{
				nCallbackResult=((LPFNSIPEVENTCALLBACKA)g_lpfnSipEventCallback)(NULL);
			}
			dwPreTickCount = dwNowTick;
		}

	result = CbSynSipGetSipEvent(&pEvent);
	if (0 != result)
	{
		Sleep(8);
		return -1;
	}
	if (NULL == pEvent)
	{
		Sleep(8);
		return -1;
	}

	if (g_lpfnSipEventCallback != NULL)
	{
		nCallbackResult=((LPFNSIPEVENTCALLBACKA)g_lpfnSipEventCallback)(pEvent);
	}

	if (nCallbackResult == 0)	//正常处理掉的invite类消息，那么这个event可以销毁了！
	{
		CbSynSipFreeSipEvent(pEvent,0);
	}
	else
	{
		CbSynSipFreeSipEvent(pEvent,1); //其他消息，还是继续让协议栈处理了！
	}
	
	return 0;
}


								  
int	ProcessSipEvent()
{
	int					result = 0;
	SynSipEventHandle	hEvent = NULL;
	SipEvent*			pEvent = NULL;
	ULONG		dwRet  = 0; 	
	SmartLock smtLock(&csSipGlobalLock);
	result = CbSynSipEventGetEvent(0, 50, &hEvent);
	smtLock.SLock();
//	EnterCriticalSection(&csSipGlobalLock);
	if(0 != result)
	{
		if(NULL != hEvent)
			CbSynSipEventDestruct(hEvent, TRUE);
		//LeaveCriticalSection(&csSipGlobalLock);
		return -1;
	}
	if(NULL == hEvent)
	{
		CbSipLogEx(ERR, "LC: the event is null\n");
		//LeaveCriticalSection(&csSipGlobalLock);
		return -1;
	}

	pEvent = (SipEvent*)hEvent;
	switch(pEvent->eEventType)
	{
		/*
		 *	接收到BYE消息 / 接收到Cancel消息 / 发送Invite的3xx/4xx/5xx/6xx响应
		 */
	case e_SYNSIP_CALL_EVENT_CLOSED:
		{
			ProcessClosed(hEvent, FALSE);
		}
		break;

		
	//Call的最终状态(一些情况下Call到达该状态时已经处于Media关闭状态, 某些情况下则是直接进入该状态.)
	case e_SYNSIP_CALL_EVENT_RELEASED:
		{
			ProcessReleased(hEvent);
		}
		break;

		/*
		 *	等待200 OK超时 / 被叫在长时间不应答最终响应 / 
		 */
	case e_SYNSIP_CALL_EVENT_NOANSWER:
		{
			ProcessClosed(hEvent, TRUE);
		}
		break;

		/*
		 *	收到非180的1XX响应
		 */
	case e_SYNSIP_CALL_EVENT_RECV_PROCEED:
		{
			ProcessRecv1xx(hEvent);
		}
		break;

		/*
		 *	收到180响应
		 */
	case e_SYNSIP_CALL_EVENT_RECV_RINGBACK:
		{
			//Fixed: 这里无需启动播放震玲文件的处理,电信PBX负责产生;
			ProcessRecv180(hEvent);
		}
		break;
		/*
		 *	收到其他18x响应
		 */
	case e_SYNSIP_CALL_EVENT_RECV_OTHER_18X:
		{
			//Fixed: 其他的18X状态，处理接收SDP用
			ProcessRecvOther18x(hEvent);
		}
		break;
		/*
		 *	收到200响应 
		 */
	case e_SYNSIP_CALL_EVENT_RECV_CONNECT:
		{
			ProcessRecv200(hEvent);
		}
		break;

		/*
		 *	收到4xx / 5xx / 6xx 响应 
		 */
	case e_SYNSIP_CALL_EVENT_RECV_ERRRESP:
		{
			ProcessRecvErrResp(hEvent);
		}
		break;

		/*
		 *	收到3xx响应 
		 */
	case e_SYNSIP_CALL_EVENT_RECV_REDIRECT:
		{
			ProcessRecvRedirect(hEvent);			
		}
		break;

		/*
		 *	收到Initial类型的INVITE响应(新的call创建,下一步需要用户干预)
		 */	
	case e_SYNSIP_CALL_EVENT_RECV_NEWCALL:
		{
			//Fixed: 这里无需启动播放震玲文件的处理,电信PBX负责产生;
			ProcessRecvInvite(hEvent); 
		}
		break;

		/*
		 *	收到主叫ACK响应
		 */	
	case e_SYNSIP_CALL_EVENT_RECV_ACK:
		{
			ProcessRecvAck(hEvent);
		}
		break;

		/*
		 *	统一处理Call内消息,Bye的响应Stack已在此前回应,
		 *	所以CbSynSipMsgBuildResp4Call会报告错误.
		 */
	case e_SYNSIP_CALL_EVENT_MSG_NEW:
		{
			ProcessRecvNewMsgInCall(hEvent); 
		}
		break;

		/*
		 * 收到re-INVITE等Call参数修改消息	
		 */
	case e_SYNSIP_CALL_EVENT_RECV_REINVITE:
		{
			ProcessRecvReinvite(hEvent);
		}
		break;

		/*
		 * 收到网络断开消息	
		 */
	case e_SYNSIP_EVENT_NETWORK_DISCONN:
		{
			ProcessNetworkDisconn(hEvent);
		}
		break;
		
		/*
		 * 收到网络恢复消息	
		 */
	case e_SYNSIP_EVENT_NETWORK_RESUME:
		{
			ProcessNetworkResume(hEvent);
		}
		break;

		/*
		 * 收到注册消息	
		 */
	case e_SYNSIP_REG_EVENT_SUCCESSED:
		{
			ProcessRegisterSucced(hEvent);
		}
		break;

	case e_SYNSIP_REG_EVENT_FAILURE:
		{
			ProcessRegisterFailed(hEvent);;
		}
		break;

		/*
		 *	收到其他非呼叫事件
		 */		
	default:
		{
			ProcessUnknowMsg(hEvent);
		}
		break;
	}

	
	CbSynSipEventDestruct(hEvent, FALSE);

	//LeaveCriticalSection(&csSipGlobalLock);

	return 0;
}
#ifdef SIP_SINGLE_THREAD
void ProcessSipLock(BOOL bLock)
{
	if(bLock)
		EnterCriticalSection(&csSipGlobalLock);
	else
		LeaveCriticalSection(&csSipGlobalLock);
}
void ProcessSipEvent2(SynSipEventHandle	hEvent)
{
	int					result = 0;
	SipEvent*			pEvent = NULL;
	ULONG		dwRet  = 0; 	

	//EnterCriticalSection(&csSipGlobalLock);
	if(NULL == hEvent)
	{
		CbSipLogEx(ERR, "LC: the event is null\n");
		//LeaveCriticalSection(&csSipGlobalLock);
		return ;
	}

	pEvent = (SipEvent*)hEvent;
	switch(pEvent->eEventType)
	{
		/*
		 *	接收到BYE消息 / 接收到Cancel消息 / 发送Invite的3xx/4xx/5xx/6xx响应
		 */
	case e_SYNSIP_CALL_EVENT_CLOSED:
		{
			ProcessClosed(hEvent, FALSE);
		}
		break;

		
	//Call的最终状态(一些情况下Call到达该状态时已经处于Media关闭状态, 某些情况下则是直接进入该状态.)
	case e_SYNSIP_CALL_EVENT_RELEASED:
		{
			ProcessReleased(hEvent);
		}
		break;

		/*
		 *	等待200 OK超时 / 被叫在长时间不应答最终响应 / 
		 */
	case e_SYNSIP_CALL_EVENT_NOANSWER:
		{
			ProcessClosed(hEvent, TRUE);
		}
		break;

		/*
		 *	收到非180的1XX响应
		 */
	case e_SYNSIP_CALL_EVENT_RECV_PROCEED:
		{
			ProcessRecv1xx(hEvent);
		}
		break;

		/*
		 *	收到180响应
		 */
	case e_SYNSIP_CALL_EVENT_RECV_RINGBACK:
		{
			//Fixed: 这里无需启动播放震玲文件的处理,电信PBX负责产生;
			ProcessRecv180(hEvent);
		}
		break;
		/*
		 *	收到其他18x响应
		 */
	case e_SYNSIP_CALL_EVENT_RECV_OTHER_18X:
		{
			//Fixed: 其他的18X状态，处理接收SDP用
			ProcessRecvOther18x(hEvent);
		}
		break;
		/*
		 *	收到200响应 
		 */
	case e_SYNSIP_CALL_EVENT_RECV_CONNECT:
		{
			ProcessRecv200(hEvent);
		}
		break;

		/*
		 *	收到4xx / 5xx / 6xx 响应 
		 */
	case e_SYNSIP_CALL_EVENT_RECV_ERRRESP:
		{
			ProcessRecvErrResp(hEvent);
		}
		break;

		/*
		 *	收到3xx响应 
		 */
	case e_SYNSIP_CALL_EVENT_RECV_REDIRECT:
		{
			ProcessRecvRedirect(hEvent);			
		}
		break;

		/*
		 *	收到Initial类型的INVITE响应(新的call创建,下一步需要用户干预)
		 */	
	case e_SYNSIP_CALL_EVENT_RECV_NEWCALL:
		{
			//Fixed: 这里无需启动播放震玲文件的处理,电信PBX负责产生;
			ProcessRecvInvite(hEvent); 
		}
		break;

		/*
		 *	收到主叫ACK响应
		 */	
	case e_SYNSIP_CALL_EVENT_RECV_ACK:
		{
			ProcessRecvAck(hEvent);
		}
		break;

		/*
		 *	统一处理Call内消息,Bye的响应Stack已在此前回应,
		 *	所以CbSynSipMsgBuildResp4Call会报告错误.
		 */
	case e_SYNSIP_CALL_EVENT_MSG_NEW:
		{
			ProcessRecvNewMsgInCall(hEvent); 
		}
		break;

		/*
		 * 收到re-INVITE等Call参数修改消息	
		 */
	case e_SYNSIP_CALL_EVENT_RECV_REINVITE:
		{
			ProcessRecvReinvite(hEvent);
		}
		break;

		/*
		 * 收到网络断开消息	
		 */
	case e_SYNSIP_EVENT_NETWORK_DISCONN:
		{
			ProcessNetworkDisconn(hEvent);
		}
		break;
		
		/*
		 * 收到网络恢复消息	
		 */
	case e_SYNSIP_EVENT_NETWORK_RESUME:
		{
			ProcessNetworkResume(hEvent);
		}
		break;

		/*
		 * 收到注册消息	
		 */
	case e_SYNSIP_REG_EVENT_SUCCESSED:
		{
			ProcessRegisterSucced(hEvent);
		}
		break;

	case e_SYNSIP_REG_EVENT_FAILURE:
		{
			ProcessRegisterFailed(hEvent);;
		}
		break;

		/*
		 *	收到其他非呼叫事件
		 */		
	default:
		{
			ProcessUnknowMsg(hEvent);
		}
		break;
	}
	//LeaveCriticalSection(&csSipGlobalLock);

	return ;
}
#endif
extern int SipChGetForwardContact(IN SipChannel* pCh, IN LPCSTR pszForwardStr,char* pszRtnValue);
//+++start+++ added by netwolf for call redirect,2013.03.13
int		SipRedirect(SynSipCallHandle	hCall,char* szRedirectURL)
{
    int nResult = 0,nIntranet = 1;
	SipCall*			pCall = NULL;
	SipChannel*			pChObj = NULL;
	SynFormatMessage*	pRedirectAnswer = NULL;
	char szForwardUri[MAX_SIPIP_ADDR_LENGTH];
	char szContact[MAX_SIPIP_ADDR_LENGTH];
	char szIpaddr[MAX_SIPIP_ADDR_LENGTH];
	char* pNatAddr = NULL;
	DWORD dwNatPort = 0;
	pCall = (SipCall*)hCall;
	ESipCallAudioFlag	nAudioStarted = e_SIP_CALL_AUDIO_CLOSED;
	nResult = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCall->nAppCh, &pChObj);
	if(nResult!=0 || pChObj==NULL)
	{
		CbSipLogEx(ERR, "LC: channel(chid=%04d) is invalid in SipCallLegDialOut\n",pCall->nAppCh);
		return -1;
	}

	nResult = CbSynSipMsgBuildResp4Call(pCall->nTransactionID, 302, NULL, 0, &pRedirectAnswer);
	if(0 != nResult)
	{
		CbSipLogEx(ERR, "EC: build 302 response fail\n");
		return -1;
	}
	SipChGetForwardContact(pChObj,szRedirectURL,szForwardUri);


	nIntranet = JudgeStunIntranet(pCall->szRemoteUri, Cfg.SipCfg.szSipIPArray[pChObj->nIPId], Cfg.SipCfg.szSubnetArray[pChObj->nIPId]);
	if(1 == Cfg.SipCfg.nEnableNatArray[pChObj->nIPId]  && (1 == Cfg.SipCfg.nAlwaysMapAddr || 0 == nIntranet))
	{
		nIntranet = JudgeStunIntranet(szRedirectURL, Cfg.SipCfg.szSipIPArray[pChObj->nIPId], Cfg.SipCfg.szSubnetArray[pChObj->nIPId]);
		if (1 == nIntranet)
		{
			pNatAddr = Cfg.SipCfg.szMapIPArray[pChObj->nIPId];
			dwNatPort = Cfg.SipCfg.dwSipPortArray[pChObj->nPortId];
			sscanf(szForwardUri,"%[^@]@%*[^:]",szContact);
			if(CbIsIPv6(pNatAddr))
				sprintf(szIpaddr,"@[%s]:%d",pNatAddr,dwNatPort);
			else
				sprintf(szIpaddr,"@%s:%d",pNatAddr,dwNatPort);
			strcat(szContact,szIpaddr);
			printf("******szContact=%s*******\n",szContact);
			memcpy(szForwardUri, szContact, MAX_SIPIP_ADDR_LENGTH);
		}
	}
	
	nResult = CbSynSipMsgSetContact(pRedirectAnswer, szForwardUri);
	if(0 != nResult)
	{
		CbSipLogEx(ERR, "EC: send 302 response fail\n");
		return -1;
	}
	nResult = CbSynSipMsgSendResp4Call(pCall->nTransactionID, 302, pRedirectAnswer);
	if(0 != nResult)
	{
		CbSipLogEx(ERR, "EC: send 302 response fail\n");
		return -1;
	}
		
	//SipUtilsChannelDetachWithCall(pChObj, e_SIP_CHANNEL_IDLE);
	
	
	//  Check Audio Stream Started Flag
	SipCallGetAudioRunFlag(hCall, &nAudioStarted);	
	if(e_SIP_CALL_AUDIO_OPEN == nAudioStarted)
	{
		SipCallSetAudioRunFlag(hCall, e_SIP_CALL_AUDIO_CLOSED);
		sipSoundClose((SipCall*)hCall);				 
		//Sleep(20);
	}

	SipUtilsChannelDetachWithCall(pChObj, e_SIP_CHANNEL_LOCK);

	SipCallSetHangupFlag(hCall);
		
	return 0;
}
//+++ end +++ added by netwolf for call redirect,2013.03.13
int SipCallLegTransferTo(IN int ChID, IN LPCSTR pszReferTo)
{
	int					result = 0;
	SynSipCallHandle	hCall = NULL;
	SipChannel*			pCh = NULL;
	ESipChState			eCurrentState;
	ESipCallAudioFlag	nAudioStarted = e_SIP_CALL_AUDIO_CLOSED;
	ESipCallState		eState = e_SIP_CALL_STATE_UNDEFINED;	//added by netwolf for call redirect
	if(0 > ChID)
	{
		CbSipLogEx(ERR, "LC: channel is invalid in SipCallLegTransferTo(chid=%04d)\n",ChID);			
		return -1;
	}
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, ChID, &pCh);
	if(0 != result)
	{
		CbSipLogEx(ERR, "LC: not found the channel in SipCallLegTransferTo(chid=%04d)\n",ChID);	
		return result;
	}

	eCurrentState = SipChGetCurrentState(pCh, FALSE);
	switch(eCurrentState)
	{
	case e_SIP_CHANNEL_USED:
		result = SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, ChID, &hCall);
		if(0 != result)
		{
			CbSipLogEx(ERR, "LC: not found call in SipCallLegTransferTo(chid=%04d)\n",ChID);
			return result;
		}

		SipCallGetCurrState(hCall,&eState,FALSE);
		if(eState == e_SIP_CALL_STATE_CONNECTED)
			result = SipCallTransfer(hCall, pszReferTo);
		else 
			result = SipRedirect(hCall,(char*)pszReferTo);
		if(0 != result)
		{
			CbSipLogEx(ERR, "LC: transfer call fail(call=0x%x,chid=%04d)\n",hCall,ChID);
			return result;
		}
		break;


	default:
		CbSipLogEx(ERR, "LC: forbidden in SipCallLegTransferTo(chid=%04d,state=%d)\n",
			ChID,eCurrentState);			
		return -1;
	}

	// 3. Check Audio Stream Started Flag
	SipCallGetAudioRunFlag(hCall, &nAudioStarted);	
	if(e_SIP_CALL_AUDIO_OPEN == nAudioStarted)
	{
		SipCallSetAudioRunFlag(hCall, e_SIP_CALL_AUDIO_CLOSED);
		sipSoundClose((SipCall*)hCall);				 
		//Sleep(20);
	}
#if 0
	//wza：不应该在这里就直接进入空闲，要等带transfer 的结果
	result = SipUtilsCallDetachWithChannel(pCh, 
											e_SIP_CALL_STATE_IDLE, 
											e_CALL_REASON_LOCAL_CLOSED,
											-1,
											-1,
											FALSE);
	if(0 != result)
	{
		CbSipLogEx(ERR, "LC: deatch fail in offering(call=0x%x,chid=%04d)\n",
			hCall,pCh->dwID);
	}
	SipCallSetHangupFlag(hCall);
#endif
	CbSipLogEx(INFO1, "LC: transfer call ok(call=0x%x,chid=%04d)\n",hCall,ChID);
	return 0;
}

void uri_unescape (char *string)
{
	size_t alloc = strlen (string) + 1;
	unsigned char in;
	int index = 0;
	unsigned int hex;
	char *ptr;
	
	ptr = string;
	while (--alloc > 0)
    {
		in = *ptr;
		if ('%' == in)
        {
			/* encoded part */
			if (alloc > 2 && sscanf (ptr + 1, "%02X", &hex) == 1)
            {
				in = (unsigned char) hex;
				if (*(ptr + 2) &&
					((*(ptr + 2) >= '0' && *(ptr + 2) <= '9') ||
					(*(ptr + 2) >= 'a' && *(ptr + 2) <= 'f') ||
					(*(ptr + 2) >= 'A' && *(ptr + 2) <= 'F')))
                {
					alloc -= 2;
					ptr += 2;
				} else
                {
					alloc -= 1;
					ptr += 1;
                }
            }
			else
            {
				break;
            }
        }
		
		string[index++] = in;
		ptr++;
    }
	string[index] = 0;            /* terminate it */
}

//===================########  Sip Event Logical  ########======================//
int	ProcessRecvInvite(IN SynSipEventHandle  hEvent)
{
	int					ret = -1;
	int 				result = 0;
	SipEvent*			pEvent  = (SipEvent*)hEvent;  
	SipChannel*			pChObj = NULL;
	SynSipCallHandle	hCall = NULL;
	SynSDPMessage*		pRemoteSDP = NULL;
	char*				pDisplayname = NULL;
	char*				pSipUri = NULL;
	SynSDPConnection*	pConn = NULL;
	SynSDPMedia*		pRemoteMed = NULL;
	SynSDPAttribute*	pRemoteAttr = NULL;
	char*				psztmp = NULL;
	int					nRemotePort = -1;
	int					pos = 0;
	int					nUsingPayload = -1;

	BOOL				bForwardFlag = FALSE;
	char				szForwardUri[256] = {'\0'};
	SynFormatMessage*	pRedirectAnswer = NULL;
	SipCall*			pCall=NULL;
	int					nBId = -3;
	int					dwRtpPort = 0;
	int					nBidTemp = 0;
	char					szBoardIP [MAX_SIPIP_ADDR_LENGTH] = {0};
	SynFormatMessage*	p183Resp = NULL;
	SynSDPMessage*		pLocalSDP = NULL;
	ESipCallAudioFlag		nAudioStarted = e_SIP_CALL_AUDIO_CLOSED;
	int					nNeedSend183Msg = 0;
	int					nChBegin = -1, nChEnd = -1;
	char				szSvrUri[MAX_SIPIP_ADDR_LENGTH] = {0};
	osip_body_t*		pRemoteOrgSDP = NULL;//远端原始SDP消息added by dwf for DS-7229,2012.02.23
	/* +++ start +++Add by jince problem:DS-8426*/
	char                szContact[MAX_SIPIP_ADDR_LENGTH] = {0};
	osip_contact_t *    PTContactHead = NULL;
	/* +++ end +++ */
	PCH_INFO			pCh = NULL;	//added by xudong for SGW
	SynSDPMedia*		pRemoteImageMed = NULL;
	//osip_body *		pBodyTmp;
	int			nRemoteImagePort = -1;
	int 			nPortDiffValue = 2;
	UCHAR				enc_flag = 0;
	UCHAR				enc11_value = 0;

    //+++start+++added by ym for DS-36066 客户希望我方中继网关能支持Sip replaces 2014/05/07
	char				strReplacesInfo[128] = { 0 };
	char				strReplacesCallID[128] = { 0 };
	int					nReplacesInfoLen = 0;
	int					chID = -1;
	//+++end+++added  by ym for DS-36066 客户希望我方中继网关能支持Sip replaces  2014/05/07

	/* ++++ start +++++ add by jince 问题单号：DS-35175 */
	SynFormatStrHeader   *pstSessionExpires;
	SynFormatMessage*	 p422Resp = NULL;
	/* +++++ end ++++++ 2015.1.7 */
	SynFormatMessage* p404Resp = NULL;
	int					nIndex = -1;
	int					nFaxMode = 0;

	if (NULL == pEvent->pRequestMsg)    //请求消息为空 直接返回 modify by  fangbo for DS-48271, 2016-08-24
	{
		CbSipLogEx(ERR, "pRequestMsg is NULL, return!\n");
		return -1;
	}
	__node_t*			PTContactNode = pEvent->pRequestMsg->contacts.node ;

	// 2. Check the Event Invalid
	if(pEvent->nCallID<1 && pEvent->nDialogID<1)
	{
		CbSipLogEx(ERR, "EC: invalid event handle in ProcessRecvInvite\n");
		goto RECVINVITEGOTO1;
	}
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}

	//+++start+++added by ym for DS-36066 客户希望我方中继网关能支持Sip replaces 2014/05/07
	if (-1 != CbSynSipMessageToStrA(pEvent->pRequestMsg, "Replaces", strReplacesInfo, &nReplacesInfoLen))
	{
		//%3D--->;
		uri_unescape(strReplacesInfo);
		
		if (nReplacesInfoLen > 0 && strReplacesInfo != NULL)
		{
			char * p = strchr(strReplacesInfo, ';');
			if (p == NULL)
			{
				strcpy(strReplacesCallID, strReplacesInfo);
			}
			else
			{
				strncpy(strReplacesCallID, strReplacesInfo, p - strReplacesInfo);
			}

			result = SipCallMgrFindActiveCallByCallID(g_pSipCardMgr->hCallMgr, strReplacesCallID, &hCall);
			if (0 != result || NULL == hCall)
			{//查找call_id失败
				CbSipLogEx(ERR, "EC: not found call in ProcessRecvInvite have Replaces callId:%s\n", strReplacesCallID);
			}
			else
			{//查找成功
				//查找该call_ID关联的call和sipch
				if (0 == SipCallMgrFindCh(g_pSipCardMgr->hCallMgr, hCall, &chID))
				{
					result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, chID, &pChObj);
					if (0 == result && pChObj != NULL)
					{
						//获取主叫
						char szCallerID[128]= "";
						char* pstr;
						char* pstr1;
						pCall = (SipCall*)hCall;
						pstr = strstr(pCall->szCallerUri, "sip:");
						if (pstr != NULL)
						{
							pstr += strlen("sip:");
						}
						else
						{
							pstr = strstr(pCall->szCallerUri,"sips:");
							if (pstr != NULL)
							{
								pstr += strlen("sips:");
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

						//关闭call
						SipCallClose(hCall, e_CALL_REASON_LOCAL_CLOSED, FALSE, -1, -1, FALSE);
						//删除call对象
						SipCallMgrDeleteActiveCallByHandle(g_pSipCardMgr->hCallMgr, hCall);
						
						//处理replaces
						return ProcessRecvInviteWithReplaces(hEvent, pChObj, szCallerID);
					}
				}

			}
		}
		else
		{//查找失败
			CbSipLogEx(ERR, "EC: not found call in ProcessRecvInvite have Replaces\n");
		}
	}
	//+++end+++added  by ym for DS-36066 客户希望我方中继网关能支持Sip replaces  2014/05/07
	
	//*78 号码转接
	if (pEvent->pRequestMsg != NULL && pEvent->pRequestMsg->to != NULL && pEvent->pRequestMsg->to->url != NULL && pEvent->pRequestMsg->to->url->username != NULL)
	{
		char  szCalledName[128] = "";
		char  szCallerID[128] = "";
		char  *p = NULL;
		p = strstr(pEvent->pRequestMsg->to->url->username, "*78");
		if (p != NULL)
		{
			strcpy(szCalledName, p+3);
			result = SipCallMgrFindActiveCallByCalledID(g_pSipCardMgr->hCallMgr, szCalledName, szCallerID, &hCall);
			if (0 != result || NULL == hCall)
			{//查找call_id失败
				CbSipLogEx(ERR, "EC: not found call in ProcessRecvInvite have szCalledName: %s\n", szCalledName);
				if(CbSynSipMsgBuildResp4Call(pEvent->nTransID, 404, NULL, 0, &p404Resp) != 0)
				{
					CbSipLogEx(ERR, "EC: build 404 response fail\n");
				}
				if(CbSynSipMsgSendResp4Call(pEvent->nTransID, 404, p404Resp) != 0)
				{
					CbSipLogEx(ERR, "EC: send 404 response fail\n");
				}
			}
			else
			{//查找成功
				//查找该call_ID关联的call和sipch
				if (0 == SipCallMgrFindCh(g_pSipCardMgr->hCallMgr, hCall, &chID))
				{
					result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, chID, &pChObj);
					if (0 == result && pChObj != NULL)
					{
						//关闭call
						SipCallClose(hCall, e_CALL_REASON_LOCAL_CLOSED, FALSE, -1, -1, FALSE);
						//删除call对象
						SipCallMgrDeleteActiveCallByHandle(g_pSipCardMgr->hCallMgr, hCall);
						//处理replaces
						return ProcessRecvInviteWithReplaces(hEvent, pChObj, szCallerID);
					}
				}

			}
		}
	}

	// 3. 先看通道本身是否注册，然后才在相应板卡搜索空闲通道
	if(ValidSipMsgHeader(pEvent, SIP_FROM_HEADER))
	{
		if(pEvent->pRequestMsg->from->url->port != NULL && strcmp(pEvent->pRequestMsg->from->url->port, "5060") != 0) //modified by xudong for DS-6660,2012.08.20
			sprintf(szSvrUri,"%s:%s",pEvent->pRequestMsg->from->url->host,pEvent->pRequestMsg->from->url->port);
		else
			sprintf(szSvrUri,"%s",pEvent->pRequestMsg->from->url->host);    //modify by liyue for SC-5859 2011-02-15
	}
	/* +++ start +++Add by jince problem: DS-8426*/
	if (PTContactNode != NULL)
	{
		PTContactHead = (osip_contact_t*)PTContactNode->element;
		if(PTContactHead->url->host != NULL)
		{
			if(PTContactHead->url->port != NULL)
			{
				sprintf(szContact,"%s:%s",PTContactHead->url->host,PTContactHead->url->port);
			}
			else
			{
				sprintf(szContact,"%s",PTContactHead->url->host);
			}
		}
	}
	/*+++ end +++*/

#if 0
	/* +++ start +++Add by jince problem: DS-8426 增加contact字段判断*/
	if (SipChMgrFindSipChByUsername(pEvent->pRequestMsg->to->url->username,szSvrUri,&pChObj,szContact)==0)
	/*+++ end +++*/
	{
		//多通道注册
		if(1 == pChObj->SipChRegInfo.nMultiChReg || Cfg.SipCfg.nUseGroupByIp)
		{
			nChBegin = pChObj->dwID;
			nChEnd = pChObj->SipChRegInfo.nChEnd;
			for(nChBegin; nChBegin <= nChEnd; nChBegin++)
			{
				SipChMgrFindCh(g_pSipCardMgr->hChMgr, nChBegin,&pChObj);
				if (SipChGetCurrentState(pChObj, FALSE) == e_SIP_CHANNEL_IDLE)
				{
					SipChSetCurrentState(pChObj,e_SIP_CHANNEL_HOLD,TRUE);
					break;
				}
				if((nChBegin == nChEnd) && SipChGetCurrentState(pChObj, FALSE) != e_SIP_CHANNEL_IDLE)
				{
					if (Cfg.SipCfg.nUseGroupByIp)
					{
						nBId = GetRegisteredBoardID(pEvent->pRequestMsg->to->url->username);
						result = SipChMgrSearchIdleCh2(nBId,g_pSipCardMgr->hChMgr, e_SIP_CHANNEL_HOLD, &pChObj);
						if(0 != result)
						{
							CbSipLogEx(ERR, "EC: search idle channel fail in ProcessRecvInvite\n");
							goto RECVINVITEGOTOBUSY;
						}
					}
					else
						goto RECVINVITEGOTOBUSY;
				}
				
			}
	
		}
		else
		{

			if (SipChGetCurrentState(pChObj, FALSE) == e_SIP_CHANNEL_IDLE)
			{
				SipChSetCurrentState(pChObj,e_SIP_CHANNEL_HOLD,TRUE);
			}
			else
			{

				goto RECVINVITEGOTOBUSY;
			}
		}
	}
	else
#endif
	{		
#if 0
		nBId = GetRegisteredBoardID(pEvent->pRequestMsg->to->url->username);
		//+++start+++ added by netwolf for OS-301,查找空闲通道忽略用户名
		if(Cfg.SipCfg.nIgnoreUserName)
		{
			if(nBId == -1)
				nBId = GetRegisteredBoardIDByDomain(pEvent->pRequestMsg->to->url->host);	
		}
	
		//+++ end +++ added by netwolf for OS-301,查找空闲通道忽略用户名
#endif
		nBId = 0;
		result = SipChMgrSearchIdleCh2(nBId,g_pSipCardMgr->hChMgr, e_SIP_CHANNEL_HOLD, &pChObj);
		if(0 != result)
		{
			CbSipLogEx(ERR, "EC: search idle channel fail in ProcessRecvInvite\n");
			goto RECVINVITEGOTOBUSY;
		}
		//+++start+++ added by xudong for call redirect,2013.03.28
		pChObj->SipChRegInfo.nChRegId = -2;
		strcpy(pChObj->SipChRegInfo.szChServerAddress,szSvrUri);
		//+++ end +++ added by xudong for call redirect,2013.03.28
	}
	CbSipLogEx(INFO1, "A3: Receive a invite from sip stack(BoardID=%d,chid=%04d)\n",pEvent->nSE_BId,pChObj->dwID);	

	
	pCh = &Board[pAppCh[pChObj->dwID].nBId].pCh[pAppCh[pChObj->dwID].nBCh];

	/* ++++ start +++++ add by jince 问题单号：DS-35175 */
#if defined(SBC200) ||defined(SBC60) 
	pCh->nRequestMsgSessionExpires = 0;
	if(CbSynSipMsgGetHeaderByName(pEvent->pRequestMsg, "Session-Expires", 0, &pstSessionExpires) != -1)
	{
		pCh->nRequestMsgSessionExpires = atoi(pstSessionExpires->hvalue);
	}

#else
	if (Cfg.SipCfg.bSipSessionExpiresEnable 
		&& (CbSynSipMsgGetHeaderByName(pEvent->pRequestMsg, "Session-Expires", 0, &pstSessionExpires) != -1)
		&& (Cfg.SipCfg.nSipSessionExpiresMin != 0)
		&& (Cfg.SipCfg.nSipSessionExpires != 0))
	{
		char szSessExpireMin[512];
		memset(szSessExpireMin,0,512);
		sprintf(szSessExpireMin,"%d",Cfg.SipCfg.nSipSessionExpiresMin);

		if(Cfg.SipCfg.nSipSessionExpiresMin > atoi(pstSessionExpires->hvalue))//在rfc-4028中规定最小值为90s
		{
			if(CbSynSipMsgBuildResp4Call(pEvent->nTransID, 422, NULL, 0, &p422Resp) != 0)
			{
				CbSipLogEx(ERR, "EC: build 422 response fail\n");
			}
			CbSynSipMsgSetHeader(p422Resp,"Min-SE",szSessExpireMin);
			if(CbSynSipMsgSendResp4Call(pEvent->nTransID, 422, p422Resp) != 0)
			{
				CbSipLogEx(ERR, "EC: send 422 response fail\n");
			}
			return -1;
		}
	}
#endif
	// Add: Get Forward Flag for Call
	result = SipChGetForward(pChObj, &bForwardFlag, 256, szForwardUri);
	if(0 != result)
	{
		CbSipLogEx(ERR, "EC: get forward flag fail in ProcessRecvInvite\n");
		goto RECVINVITEGOTO1;
	}
	
	
	// 5. Create a new Active Call Object
	result = SipCallMgrCreateActiveCall(pChObj->dwID, g_pSipCardMgr->hCallMgr, e_SIP_DIRECTION_INCOMING, 
										e_SIP_CALL_STATE_IDLE, &hCall);
	if(0 != result)
	{
		CbSipLogEx(ERR, "EC: create active call fail in ProcessRecvInvite(%d)\n", result);
		goto RECVINVITEGOTO1;
	}	

	pCall = (SipCall*)hCall;

	//初始化call的srtp参数，用于后续sdp协商
	pCall->bUseSrtpInOffer = pChObj->bUseSrtpInOffer;
	pCall->nSrtpCryptoSize = GenerateSrtpMasterKeys(pCall->srtpcrypto_generate);

	//传真状态复位
	SipMsg4Ch[pCall->nAppCh].bSendInviteComplete = false;
	SipMsg4Ch[pCall->nAppCh].bConnect = false;
	SipMsg4Ch[pCall->nAppCh].bModifiedT38 = false;
	SipMsg4Ch[pCall->nAppCh].nTdmDetectFaxTone = 0;

	// Note: 从这里往下,如果出现错误,应: 分离通道,发送错误响应消息,设置自动删除标志
	// 6. Assigned Value for the Call Object
	pCall->nCallID =  pEvent->nCallID;
	pCall->bFaxFlag = FALSE;
	SipCallSetDialogID(hCall, pEvent->nDialogID);
	SipCallSetTransactionID(hCall, pEvent->nTransID);
	if(NULL != pEvent->pRequestMsg)
	{
		if(pEvent->pRequestMsg->from)
		{
			pDisplayname = pEvent->pRequestMsg->from->displayname;
			CbSynSipCommonConverSipURL(pEvent->pRequestMsg->from->url, &pSipUri);
			if(NULL != pSipUri)
			{
				SipCallSetCallerInfo(hCall, pDisplayname, pSipUri);
				CbSynSipCommonFreeResource(pSipUri);
			}
			/*add by qiweiguang for aj-142*/
			CbSynSipCommonConverSipURLEx(pEvent->pRequestMsg->from->url, &pSipUri);
			if(NULL != pSipUri)
			{
				SipCallSetCallerExInfo(hCall, pDisplayname, pSipUri);
				CbSynSipCommonFreeResource(pSipUri);
			}
		}
		if(pEvent->pRequestMsg->to)
		{
			pDisplayname = pEvent->pRequestMsg->to->displayname;
			CbSynSipCommonConverSipURL(pEvent->pRequestMsg->to->url, &pSipUri);
			if(NULL != pSipUri)
			{
				SipCallSetCalleeInfo(hCall, pDisplayname, pSipUri);
				CbSynSipCommonFreeResource(pSipUri);
			}
		}
		/* +++ start +++ add by jince problem:DS-13429 修改原因： 将整个invite消息寄存到PCall */
		CbSynSipMessageClone(pEvent->pRequestMsg,&pCall->InComInviteMsg);
		if (pCall->InComInviteMsg == NULL)
		{
			CbSipLogEx(INFO1,"EC:Copy Invite Message Failed.\n");
		}
		/* +++ end +++ 2012.9.27 */
		// added by hunnad for get contact url from invite message, 2007.11.6
		SipCallSetContactList(hCall, pEvent->pRequestMsg->contacts);

		pRemoteSDP = CbSynSipSDPGetInfoFromMsg(pEvent->pRequestMsg);
		
		//+++start+++ added by dwf for DS-7229,2012.02.23
		//远端原始SDP消息取得
		pRemoteOrgSDP = CbSynSipSDPGetOriginalInfoFromMsg(pEvent->pRequestMsg);
		
		if (pRemoteOrgSDP != NULL && pRemoteOrgSDP->body)
		{
			/* +++ start +++ add by jince problem:OS-4831 */
			if (pCall->szRemoteSDPMsg != NULL)
			{
				delete [] pCall->szRemoteSDPMsg;
				pCall->szRemoteSDPMsg = NULL;
			}

			pCall->szRemoteSDPMsg = new char[pRemoteOrgSDP->length + 1];

			if (pCall->szRemoteSDPMsg != NULL)
				memcpy((char*)(pCall->szRemoteSDPMsg), (char*)pRemoteOrgSDP->body, pRemoteOrgSDP->length);
			/* +++ end +++ 2014.4.11 */
		}
		/*+++ start +++ modify by jince problem:Q5315-32 修改原因：问题23*/
		if(pRemoteOrgSDP!=NULL)
		{
	    	pCall->nSDPLength = pRemoteOrgSDP->length;
		}
		/* +++ end +++ */
		//+++ end +++ added by dwf for DS-7229,2012.02.23
	}

	// 7. Parse the SDP Body for INVITE Message 
	if(NULL != pRemoteSDP)
	{
		// 7-1. Get Media Information from SDP
		pRemoteMed = CbSynSipSDPGetMediaInfo(pRemoteSDP); 
		pRemoteImageMed = CbSynSipSDPGetImageMediaInfo(pRemoteSDP); 
		if((NULL == pRemoteMed || NULL == pRemoteMed->m_port) && (NULL == pRemoteImageMed || NULL == pRemoteImageMed->m_port))
		{
			CbSipLogEx(ERR, "EC: get remote media info fail in ProcessRecvInvite(call=0x%x)\n",hCall);
			goto RECVINVITEGOTO2;
		}
		
		// 7-2. Get C Line from Media Information
		pConn = CbSipSDPGetConnection(pRemoteSDP); 
		if(NULL == pConn || NULL == pConn->c_addr)
		{
			CbSipLogEx(ERR, "EC: get remote connect info fail in ProcessRecvInvite(call=0x%x)\n",hCall);			
			goto RECVINVITEGOTO2;		
		}

		// 7-3. Get Port from C Line
		if(NULL != pRemoteMed)
			nRemotePort = atoi(pRemoteMed->m_port);
		if(NULL != pRemoteImageMed)
			nRemoteImagePort = atoi(pRemoteImageMed->m_port);
		if((0 > nRemotePort) && (0 > nRemoteImagePort))
		{
			CbSipLogEx(ERR, "EC: get remote port fail in ProcessRecvInvite(call=0x%x,port=%d)\n",
				hCall,nRemotePort);
			goto RECVINVITEGOTO2;
		}
	        if((nRemotePort > 0) && (nRemoteImagePort < 0))
		       pCall->nRemotePort = nRemotePort;
		else if ((nRemotePort > 0) && (nRemoteImagePort > 0))
			nPortDiffValue = nRemoteImagePort - nRemotePort;
		else 
		{
		       pCall->nRemotePort = nRemoteImagePort;
		       nRemotePort = nRemoteImagePort;
		       nPortDiffValue = 0;                //只有传真SDP，所以语音端口和传真端口为同一个
		}

		// 7-4. Assigned the Port to Call Object
		SipCallSetRemoteSDPInfo(hCall, nRemotePort, (pConn->c_addr));
	
		// 7-5. Check the Payload is Supported?
		
		if(strlen(pEvent->pRequestMsg->remote_addr_from_iplayer) > 0)
		{
			strcpy(pCh->remote_addr_from_iplayer,pEvent->pRequestMsg->remote_addr_from_iplayer);
			CbSipLogEx(INFO1,"pCh->remote_addr_from_iplayer = %s\n",pCh->remote_addr_from_iplayer);
			//printf("pCh->nBCh=%d, %s at line %d in file %s.\n",pCh->nBCh,pEvent->pRequestMsg->remote_addr_from_iplayer,__LINE__,__FILE__);
		}

		if (Cfg.SipCfg.nDealMedia == 0) //modify by ykf for DS-51027
		{
			//如果网关不处理媒体流，就不用检验了
		}
		else
		{
			char szRemoteHost[MAX_SIPIP_ADDR_LENGTH] = "";
#ifdef SBO2000_MO
		SynFormatStrHeader*		sbo2000srctrunkip = NULL;
		CbSynSipMsgGetHeaderByName(pEvent->pRequestMsg, "sbo2000srctrunkip", 0, &sbo2000srctrunkip);
		if (sbo2000srctrunkip != NULL && sbo2000srctrunkip->hvalue != NULL)
		{
			strcpy(pCh->szSrcTrunkIp, sbo2000srctrunkip->hvalue);
		}
		else
		{
			strcpy(pCh->szSrcTrunkIp, "");
		}

		strcpy(szRemoteHost, pCh->szSrcTrunkIp);

		SynFormatStrHeader*		sbo2000dsttrunkip = NULL;
		CbSynSipMsgGetHeaderByName(pEvent->pRequestMsg, "sbo2000dsttrunkip", 0, &sbo2000dsttrunkip);
		if (sbo2000dsttrunkip != NULL && sbo2000dsttrunkip->hvalue != NULL)
		{
			strcpy(pCh->szDstTrunkIp, sbo2000dsttrunkip->hvalue);
		}
		else
		{
			strcpy(pCh->szDstTrunkIp, "");
		}	

		SynFormatStrHeader*		sbo2000group = NULL;
		CbSynSipMsgGetHeaderByName(pEvent->pRequestMsg, "sbo2000srctrunkgroup", 0, &sbo2000group);
		if (sbo2000group != NULL && sbo2000group->hvalue != NULL)
		{
			pCh->sip_trunk_group_to_phone_change = atoi(sbo2000group->hvalue);
			CbSipLogEx(INFO1,"pCh->sip_trunk_group_to_phone_change=%d\n",pCh->sip_trunk_group_to_phone_change);
		}
		else
		{
			pCh->sip_trunk_group_to_phone_change = -1;
		}	
#else	
			
			if(ValidSipMsgHeader(pEvent, SIP_FROM_HEADER))
			{
				strcpy(szRemoteHost, pEvent->pRequestMsg->from->url->host);
			}
#endif
			
			while((pRemoteMed != NULL) && !CbSynSipCommonListIsEol(&pRemoteMed->m_payloads, pos))
			{
				psztmp = (char*)CbSynSipCommonListGetElement(&pRemoteMed->m_payloads, pos);
				if (NULL != psztmp)
				{
					int nPayload = atoi(psztmp);
					if (nPayload >= 0)
					{//动态payload和静态payload
						int nPos2 = 0;
						do
						{
							pRemoteAttr = (SynSDPAttribute*)CbSynSipCommonListGetElement(&pRemoteMed->a_attributes, nPos2);
							if (NULL == pRemoteAttr)
							{
								if (nPayload > 95 && nPayload < 128)//动态编码格式没有找到相对应的rtpmap，则认为不支持该编码格式
									nUsingPayload = -1;
								else//静态编码格式有很多软交换不会包含对应的rtpmap，导致也找不到。
									nUsingPayload = CbSynSipStackIsSupportPayload(GetBoardId(pChObj->dwID), psztmp, szRemoteHost);
								break;
							}
							
							if (0 == CbSynSipCommonStrncasecmp(pRemoteAttr->a_att_field, "rtpmap", 6))
							{
								if (NULL != pRemoteAttr->a_att_value && Sdp_Attr_CompPayload(nPayload,pRemoteAttr->a_att_value) == 1)
								{
									if (nPayload > 95 && nPayload < 128)
									{
										strlwr(pRemoteAttr->a_att_value);
										if (strstr(pRemoteAttr->a_att_value, "amr") != NULL)
										{
											if (strstr(pRemoteAttr->a_att_value, "/8000") != NULL)
												nUsingPayload = CbSynSipStackIsSupportPayload(GetBoardId(pChObj->dwID), "96", szRemoteHost);
											else
												nUsingPayload = -1;
										}
										else if (strstr(pRemoteAttr->a_att_value, "ilbc") != NULL)
										{
											if (strstr(pRemoteAttr->a_att_value, "/8000") != NULL)
												nUsingPayload = CbSynSipStackIsSupportPayload(GetBoardId(pChObj->dwID), "98", szRemoteHost);
											else
												nUsingPayload = -1;
										}
										else if (strstr(pRemoteAttr->a_att_value, "silk") != NULL)
										{
											if (strstr(pRemoteAttr->a_att_value, "/8000") != NULL)
												nUsingPayload = CbSynSipStackIsSupportPayload(GetBoardId(pChObj->dwID), "103", szRemoteHost);
											else if (strstr(pRemoteAttr->a_att_value, "/16000") != NULL)
												nUsingPayload = CbSynSipStackIsSupportPayload(GetBoardId(pChObj->dwID), "100", szRemoteHost);
											else
												nUsingPayload = -1;
										}
										else if (strstr(pRemoteAttr->a_att_value, "opus") != NULL)
										{
											if (strstr(pRemoteAttr->a_att_value, "/8000") != NULL)
												nUsingPayload = CbSynSipStackIsSupportPayload(GetBoardId(pChObj->dwID), "104", szRemoteHost);
											else if (strstr(pRemoteAttr->a_att_value, "/16000") != NULL)
												nUsingPayload = CbSynSipStackIsSupportPayload(GetBoardId(pChObj->dwID), "102", szRemoteHost);
											else
												nUsingPayload = -1;
										}
										else
										{
											nUsingPayload = -1;
										}
									}
									else
									{//静态编码格式
										//采样率匹配
										nUsingPayload = CbSynSipStackIsSupportPayload(GetBoardId(pChObj->dwID), psztmp, szRemoteHost);
										switch (nPayload)
										{
										case 0://PCMU
										case 3://GSM
										case 4://G723
										case 8://PCMA
										case 18://G729
											if (strstr(pRemoteAttr->a_att_value, "/8000") == NULL)
											{
												nUsingPayload = -1;
											}
											break;
										case 9://G722
											if (strstr(pRemoteAttr->a_att_value, "/16000") == NULL)
											{
												nUsingPayload = -1;
											}
											break;
										}
									}
									break;
								}
							}
							nPos2++;
						} while (pRemoteAttr != NULL);
					}
				}

				if(-1 != nUsingPayload)
					break;
				psztmp = NULL;			
				pos++;
			}
			if((NULL == psztmp) && (NULL == pRemoteImageMed))
			{
				CbSipLogEx(ERR, "EC: not found payload info in ProcessRecvInvite\n");
				goto RECVINVITEGOTO2;
			}
		}
		if(pRemoteImageMed != NULL && Board[pAppCh[pCall->nAppCh].nBId].pCh[pAppCh[pCall->nAppCh].nBCh].nFaxMode)
		{
			//数字网关暂时不支持第一个invite就是image sdp的情况！暂时也没遇到！
		}
	}

	// 8. Free SDP Context
	//+++start+++ added by ykf for DS-51027 客户使用SBO要实现两个功能 2017.01.03
	if(NULL != pRemoteSDP)
	{
		if (Cfg.SipCfg.nDealMedia == 0)
		{
			if (pCall->pRemoteSDPInfo != NULL)
			{
				CbSynSipSDPFreeResource(pCall->pRemoteSDPInfo);
				pCall->pRemoteSDPInfo = NULL;
			}
			pCall->pRemoteSDPInfo = pRemoteSDP;
			pRemoteSDP = NULL;
		}
		else
		{
			CbSynSipSDPFreeResource(pRemoteSDP);
			pRemoteSDP = NULL;
		}
	}
	//+++end+++ added by ykf for DS-51027

	if (pEvent->pRequestMsg->ulLocalSipUsedEthPort != 0)
	{
		snprintf(pCall->szLocalSipPort, MAX_SIP_PORT_LENGTH-1, "%d", pEvent->pRequestMsg->ulLocalSipUsedEthPort);
	}
	else
	{
		strcpy(pCall->szLocalSipPort, "5060");
	}
	
	//+++start+++ added by xudong for SGW,2013.01.24
	if (Cfg.SipCfg.nUseSipKB)
	{
		osip_via_t *via = NULL;
		//via = osip_list_get(&((*reg)->vias), 0);
		via = (osip_via_t *)CbSynSipCommonListGetElement(&pEvent->pRequestMsg->vias, 0);
		if(via != NULL)
		{
			if (CbIsIPv6(via->host))
			{
				sprintf(pCall->szRemoteUri,"[%s]:%s",via->host,via->port);
			}
			else
			{
				sprintf(pCall->szRemoteUri,"%s:%s",via->host,via->port);
			}
		}

		
		if(strlen(pEvent->pRequestMsg->remote_addr_from_iplayer) > 0 && pEvent->pRequestMsg->remote_port_from_iplayer!= 0)
		{
			if (CbIsIPv6(pEvent->pRequestMsg->remote_addr_from_iplayer))
			{
				sprintf(pCall->szRemoteUri,"[%s]:%d",pEvent->pRequestMsg->remote_addr_from_iplayer,pEvent->pRequestMsg->remote_port_from_iplayer);
			}
			else
			{
				sprintf(pCall->szRemoteUri,"%s:%d",pEvent->pRequestMsg->remote_addr_from_iplayer,pEvent->pRequestMsg->remote_port_from_iplayer);
			}
		}
		pCh= &Board[pAppCh[pChObj->dwID].nBId].pCh[pAppCh[pChObj->dwID].nBCh];

		SipChSetCurrentState(pChObj, e_SIP_CHANNEL_USED, TRUE);
		pCh->pCallOp->wCallStep = S_CALL_PENDING;
		pChObj->nSipPendingReason = PEND_WaitBckStpMsg;
		pChObj->bBindFlag = TRUE;

		SipCallSetCurrState(hCall, e_SIP_CALL_STATE_PENDING, e_CALL_REASON_REMOTE_INVITING, TRUE);

		sprintf((char*)&szCallId[pChObj->dwID], "%s@%s", pEvent->pRequestMsg->call_id->number, pEvent->pRequestMsg->call_id->host);
		CbSipLogEx(INFO1, "EC: SipKB in ProcessRecvInvite(call_id=%s@%s,chid=%04d)\n", pEvent->pRequestMsg->call_id->number, pEvent->pRequestMsg->call_id->host, pChObj == NULL ? -1 : pChObj->dwID);
		return 0;
	}	
	//+++ end +++ added by xudong for SGW,2013.01.24


	// 9. Based the Forwarding, Send the 302 Response Message
	if(bForwardFlag && ('\0'!=szForwardUri[0]))
	{
		result = CbSynSipMsgBuildResp4Call(pEvent->nTransID, 302, NULL, 0, &pRedirectAnswer);
		if(0 != result)
		{
			CbSipLogEx(ERR, "EC: build 302 response fail\n");
			goto RECVINVITEGOTO2;
		}
		result = CbSynSipMsgSetContact(pRedirectAnswer, szForwardUri);
		if(0 != result)
		{
			CbSipLogEx(ERR, "EC: send 302 response fail\n");
			goto RECVINVITEGOTO2;
		}
		result = CbSynSipMsgSendResp4Call(pEvent->nTransID, 302, pRedirectAnswer);
		if(0 != result)
		{
			CbSipLogEx(ERR, "EC: send 302 response fail\n");
			goto RECVINVITEGOTO2;
		}
		
		SipUtilsChannelDetachWithCall(pChObj, e_SIP_CHANNEL_IDLE);

		SipCallSetHangupFlag(hCall);

		CbSipLogEx(INFO1, "EC: 302 in ProcessRecvInvite(call_id=%s@%s,chid=%04d)\n", pEvent->pRequestMsg->call_id->number, pEvent->pRequestMsg->call_id->host, pChObj == NULL ? -1 : pChObj->dwID);

		return 0;
	}
	
	nBidTemp = GetBoardId(pChObj->dwID);
	if (SIPGetBoardType(nBidTemp) == SHN_240B_SIP)
	{
		if(Cfg.SipCfg.IpCfg[nBidTemp].nSendSipMsg == 183)
		{
			dwRtpPort = g_pSipCardMgr->pRTPPortRangeFor2561B[nBidTemp]->GetPort(GetBChId(pCall->nAppCh));		//changed by netwolf for sc-5993
			strncpy(szBoardIP,Cfg.SipCfg.IpCfg[nBidTemp].szBoardIP,sizeof(szBoardIP));
			if(Cfg.SipCfg.IpCfg[nBidTemp].nSendSipMsg == 183)
			{
				nNeedSend183Msg = 1;
			}
			if(CbSynSipMsgBuildResp4Call(pCall->nTransactionID, 183, NULL, 0, &p183Resp) != 0)
			{
				if(p183Resp != NULL) 
				{
					CbSynSipMsgFree(p183Resp);
					p183Resp = NULL;
				}
				CbSipLogEx(ERR,  "Call: build 183 fail in Receive Invite(call=0x%x)\n", hCall);		
				CbSipLogEx(ERR, "EC: build 183 fail in ProcessRecvInvite(call_id=%s@%s,chid=%04d)\n", pEvent->pRequestMsg->call_id->number, pEvent->pRequestMsg->call_id->host, pChObj == NULL ? -1 : pChObj->dwID);
				return -1;
			}
			
			//+++start+++ added by ykf for DS-51027 客户使用SBO要实现两个功能 2017.01.03			
			if (Cfg.SipCfg.nDealMedia == 0)
			{//不处理媒体流，让2个终端直接通信
				SynSipCallHandle pBindhCall;
				SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nBindCh, &pBindhCall);
				SipCall *pBindCall = (SipCall*)pBindhCall;
				CbSipLogEx(INFO1, "Call: ProcessRecvInvite 183 make call(call=0x%x)\n",hCall);
				if (pBindhCall != NULL && pBindCall->pRemoteSDPInfo != NULL)
				{
					CbSynSipMsgSetAudioSDP(p183Resp,pBindCall->pRemoteSDPInfo);
					CbSynSipSDPFreeResource(pBindCall->pRemoteSDPInfo);
					pBindCall->pRemoteSDPInfo = NULL;
				}
				else
				{
					CbSipLogEx(INFO1, "Call: ProcessRecvInvite not sdp in make call(call=0x%x)\n",hCall);
				}
			}
			//+++end+++ added by ykf for DS-51027
			else
			{
				CbSynSipSDPBuildCallResp(nBidTemp, pCall->nDialogID, szBoardIP, dwRtpPort, p183Resp, -1, pCall->nSrtpCryptoSize, pCall->srtpcrypto_generate);
				Cfg.SipCfg.IpCfg[nBidTemp].nRtpPort = dwRtpPort;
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
				pCh = &Board[pAppCh[pCall->nAppCh].nBId].pCh[pAppCh[pCall->nAppCh].nBCh];
				if(pCh->bEnableRtpEncrypt)
				{
					if (p183Resp->call_id != NULL && p183Resp->call_id->number != NULL)
					{
						enc_flag = 1;
						enc11_value = (UCHAR)p183Resp->call_id->number[0];
					}
				}
				result = SipUtilsStartMediaStreams2(pCall->nDialogID, FALSE, 1, p183Resp, hCall, NULL, NULL, enc_flag, enc11_value);
				if(0 != result)
				{
					CbSipLogEx(ERR, "EC: start media stream fail in SipCallSendMsg(call=0x%x)\n", hCall);
					goto  RECVINVITEGOTO1;
				}
			}
			
			result = CbSynSipMsgSendResp4Call(pCall->nTransactionID , 183, p183Resp);
			if(0 != result)
			{
				CbSipLogEx(ERR, "EC: send 183 fail in ProcessRecvInvite(call=0x%x)\n",hCall);
				goto RECVINVITEGOTO2;
			}
		}
		else
		{
			result = CbSynSipMsgSendResp4Call(pEvent->nTransID, 180, NULL);
			if(0 != result)
			{
				CbSipLogEx(ERR, "EC: send 180 fail in ProcessRecvInvite(call=0x%x)\n",hCall);				
				goto RECVINVITEGOTO2;		
			}
		}
	}

	else
	{
		result = CbSynSipMsgSendResp4Call(pEvent->nTransID, 180, NULL);
		if(0 != result)
		{
			CbSipLogEx(ERR, "EC: send 180 fail in ProcessRecvInvite(call=0x%x)\n",hCall);				
			goto RECVINVITEGOTO2;		
		}
	}
	
	SipChSetCurrentState(pChObj, e_SIP_CHANNEL_USED, TRUE);
	SipCallSetCurrState(hCall,e_SIP_CALL_STATE_RINGING,e_CALL_REASON_REMOTE_INVITING,TRUE);

	sprintf((char*)&szCallId[pChObj->dwID], "%s@%s", pEvent->pRequestMsg->call_id->number, pEvent->pRequestMsg->call_id->host);

	CbSipLogEx(INFO1, "EC: Ringing in ProcessRecvInvite(call_id=%s@%s,chid=%04d)\n", pEvent->pRequestMsg->call_id->number, pEvent->pRequestMsg->call_id->host, pChObj == NULL ? -1 : pChObj->dwID);

	return 0;
	


RECVINVITEGOTO1:

	CbSipLogEx(ERR, "EC: fail1 in ProcessRecvInvite(call_id=%s@%s,chid=%04d)\n", pEvent->pRequestMsg->call_id->number, pEvent->pRequestMsg->call_id->host, pChObj==NULL?-1:pChObj->dwID);
	
	CbSynSipMsgSendResp4Call(pEvent->nTransID, 403, NULL);
	
	if(NULL != pChObj)
		SipChSetCurrentState(pChObj, e_SIP_CHANNEL_IDLE, TRUE);

	return -1;



RECVINVITEGOTO2:
	CbSipLogEx(ERR, "EC: fail2 in ProcessRecvInvite(call_id=%s@%s,chid=%04d)\n", pEvent->pRequestMsg->call_id->number, pEvent->pRequestMsg->call_id->host, pChObj == NULL ? -1 : pChObj->dwID);
	if(NULL != pRemoteSDP)
	{
		CbSynSipSDPFreeResource(pRemoteSDP);
		pRemoteSDP = NULL;
	}

	result = SipUtilsChannelDetachWithCall(pChObj, e_SIP_CHANNEL_IDLE);
    if(0 != result)
	{
		CbSipLogEx(ERR, "EC: deatch fail in ProcessRecvInvite(call=0x%x,chid=%04d)\n", hCall,pChObj->dwID);
	}
	else
	{
		CbSynSipMsgSendResp4Call(pEvent->nTransID, 415, NULL); 
		SipCallSetHangupFlag(hCall);
	}

	return -1;

//忙
RECVINVITEGOTOBUSY:
	CbSipLogEx(ERR, "EC: fail3 in ProcessRecvInvite(call_id=%s@%s,chid=%04d)\n", pEvent->pRequestMsg->call_id->number, pEvent->pRequestMsg->call_id->host, pChObj == NULL ? -1 : pChObj->dwID);
	EventFilter(E_CHG_BUSY,0,0);
	SynFormatMessage* pAnswer = NULL;
	result = CbSynSipMsgBuildResp4Call(pEvent->nTransID, 503, NULL, 0, &pAnswer);
	if(0 != result)
	{
		CbSipLogEx(ERR, "EC: build response 503 fail in ProcessRecvReinvite(call=0x%x)\n",hCall);
	}
	else
	{
		//为503消息加上retry-after字段
		CbSynSipMsgSetHeader(pAnswer,"Retry-After","5");
	}

	CbSynSipMsgSendResp4Call(pEvent->nTransID, 503, pAnswer);

	return -1;
}

//+++start+++added by ym for DS-36066 客户希望我方中继网关能支持Sip replaces 2014/05/07
int	ProcessRecvInviteWithReplaces(IN SynSipEventHandle  hEvent, IN SipChannel * pSipCh, char *szCallerID)
{
	int					ret = -1;
	int 				result = 0;
	SipEvent*			pEvent = (SipEvent*)hEvent;
	SipChannel*			pChObj = NULL;
	SynSipCallHandle	hCall = NULL;
	SynSDPMessage*		pRemoteSDP = NULL;
	char*				pDisplayname = NULL;
	char*				pSipUri = NULL;
	SynSDPConnection*	pConn = NULL;
	SynSDPMedia*		pRemoteMed = NULL;
	char*				psztmp = NULL;
	int					nRemotePort = -1;
	int					pos = 0;
	int					nUsingPayload = -1;

	BOOL				bForwardFlag = FALSE;
	char				szForwardUri[256] = { '\0' };
	SynFormatMessage*	pRedirectAnswer = NULL;
	SipCall*			pCall = NULL;
	int					nIntranet = 1;//是否在同一个网段
	int					nBId = -3;
	int					dwRtpPort = 0;
	int					nBidTemp = 0;
	char					szBoardIP[MAX_SIPIP_ADDR_LENGTH] = { 0 };
	SynFormatMessage*	p183Resp = NULL;
	SynSDPMessage*		pLocalSDP = NULL;
	ESipCallAudioFlag		nAudioStarted = e_SIP_CALL_AUDIO_CLOSED;
	int					nNeedSend183Msg = 0;
	int					nChBegin = -1, nChEnd = -1;
	char				szSvrUri[MAX_SIPIP_ADDR_LENGTH] = { 0 };
	osip_body_t*		pRemoteOrgSDP = NULL;//远端原始SDP消息added by dwf for DS-7229,2012.02.23
	/* +++ start +++Add by jince problem:DS-8426*/
	char                szContact[MAX_SIPIP_ADDR_LENGTH] = { 0 };
	__node_t*           PTContactNode = pEvent->pRequestMsg->contacts.node;
	osip_contact_t *    PTContactHead = NULL;
	/* +++ end +++ */
	PCH_INFO			pCh = NULL;	//added by xudong for SGW
	SynSDPMedia*		pRemoteImageMed = NULL;
	//osip_body *		pBodyTmp;
	int					nRemoteImagePort = -1;
	int 				nPortDiffValue = 2;
	UCHAR				enc_flag = 0;
	UCHAR				enc11_value = 0;
	char				*pNatAddr = NULL;
	DWORD				dwNatPort = 0;
	int					nIndex = -1;
	int					nFaxMode = 0;

	// 3. 先看通道本身是否注册，然后才在相应板卡搜索空闲通道
	if(ValidSipMsgHeader(pEvent, SIP_FROM_HEADER))
	{
		if(pEvent->pRequestMsg->from->url->port != NULL && strcmp(pEvent->pRequestMsg->from->url->port, "5060") != 0) //modified by xudong for DS-6660,2012.08.20
			sprintf(szSvrUri,"%s:%s",pEvent->pRequestMsg->from->url->host,pEvent->pRequestMsg->from->url->port);
		else
			sprintf(szSvrUri,"%s",pEvent->pRequestMsg->from->url->host);    //modify by liyue for SC-5859 2011-02-15
	}
	/* +++ start +++Add by jince problem: DS-8426*/
	if (PTContactNode != NULL)
	{
		PTContactHead = (osip_contact_t*)PTContactNode->element;
		if (PTContactHead->url->port != NULL)
		{
			sprintf(szContact, "%s:%s", PTContactHead->url->host, PTContactHead->url->port);
		}
		else
		{
			sprintf(szContact, "%s", PTContactHead->url->host);
		}
	}
	/*+++ end +++*/

	pChObj = pSipCh;
	//+++start+++ added by xudong for call redirect,2013.03.28
	pChObj->SipChRegInfo.nChRegId = -2;
	strcpy(pChObj->SipChRegInfo.szChServerAddress, szSvrUri);
	CbSipLogEx(INFO1, "A3: Receive a invite with replace from sip stack(BoardID=%d,chid=%04d)\n", pEvent->nSE_BId, pChObj->dwID);


	// Add: Get Forward Flag for Call
	result = SipChGetForward(pChObj, &bForwardFlag, 256, szForwardUri);
	if (0 != result)
	{
		CbSipLogEx(ERR, "EC: get forward flag fail in ProcessRecvInviteWithReplaces\n");
		goto RECVINVITEGOTO1;
	}

	pCh = &Board[pAppCh[pChObj->dwID].nBId].pCh[pAppCh[pChObj->dwID].nBCh];
	// 5. Create a new Active Call Object
	result = SipCallMgrCreateActiveCall(pChObj->dwID, g_pSipCardMgr->hCallMgr, e_SIP_DIRECTION_INCOMING,
		e_SIP_CALL_STATE_IDLE, &hCall);
	if (0 != result)
	{
		CbSipLogEx(ERR, "EC: create active call fail in ProcessRecvInviteWithReplaces(%d)\n", result);
		goto RECVINVITEGOTO1;
	}

	pCall = (SipCall*)hCall;

	//初始化call的srtp参数，用于后续sdp协商
	pCall->bUseSrtpInOffer = pChObj->bUseSrtpInOffer;
	pCall->nSrtpCryptoSize = GenerateSrtpMasterKeys(pCall->srtpcrypto_generate);

#if defined(S905X_LINUX)
	pCh->SipMsg4Ch.bConnect = false;
	pCh->SipMsg4Ch.bSendInviteComplete = false;
	pCh->SipMsg4Ch.bModifiedT38 = false;
	pCh->SipMsg4Ch.bFaxStat = false;
#else
	//传真状态复位
	SipMsg4Ch[pCall->nAppCh].bSendInviteComplete = false;
	SipMsg4Ch[pCall->nAppCh].bConnect = false;
	SipMsg4Ch[pCall->nAppCh].bModifiedT38 = false;
	SipMsg4Ch[pCall->nAppCh].nTdmDetectFaxTone = 0;
#endif

	// Note: 从这里往下,如果出现错误,应: 分离通道,发送错误响应消息,设置自动删除标志
	// 6. Assigned Value for the Call Object
	pCall->nCallID = pEvent->nCallID;
	pCall->bFaxFlag = FALSE;
	SipCallSetDialogID(hCall, pEvent->nDialogID);
	SipCallSetTransactionID(hCall, pEvent->nTransID);
	if (NULL != pEvent->pRequestMsg)
	{
		if(pEvent->pRequestMsg->from)
		{
			pDisplayname = pEvent->pRequestMsg->from->displayname;
			CbSynSipCommonConverSipURL(pEvent->pRequestMsg->from->url, &pSipUri);
			if (NULL != pSipUri)
			{
				SipCallSetCallerInfo(hCall, pDisplayname, pSipUri);
				CbSynSipCommonFreeResource(pSipUri);
			}
			/*add by qiweiguang for aj-142*/
			CbSynSipCommonConverSipURLEx(pEvent->pRequestMsg->from->url, &pSipUri);
			if (NULL != pSipUri)
			{
				SipCallSetCallerExInfo(hCall, pDisplayname, pSipUri);
				CbSynSipCommonFreeResource(pSipUri);
			}
		}
		if(pEvent->pRequestMsg->to)
		{
			pDisplayname = pEvent->pRequestMsg->to->displayname;
			CbSynSipCommonConverSipURL(pEvent->pRequestMsg->to->url, &pSipUri);
			if (NULL != pSipUri)
			{
				SipCallSetCalleeInfo(hCall, pDisplayname, pSipUri);
				CbSynSipCommonFreeResource(pSipUri);
			}
		}
		/* +++ start +++ add by jince problem:DS-13429 修改原因： 将整个invite消息寄存到PCall */
		if (pCall->InComInviteMsg != NULL)
		{
			CbSynSipMessageFree(pCall->InComInviteMsg);
			pCall->InComInviteMsg = NULL;
		}
		CbSynSipMessageClone(pEvent->pRequestMsg, &pCall->InComInviteMsg);
		if (pCall->InComInviteMsg == NULL)
		{
			CbSipLogEx(INFO1, "EC:Copy Invite Message Failed.\n");
		}
		/* +++ end +++ 2012.9.27 */
		// added by hunnad for get contact url from invite message, 2007.11.6
		SipCallSetContactList(hCall, pEvent->pRequestMsg->contacts);

		pRemoteSDP = CbSynSipSDPGetInfoFromMsg(pEvent->pRequestMsg);

		//+++start+++ added by dwf for DS-7229,2012.02.23
		//远端原始SDP消息取得
		pRemoteOrgSDP = CbSynSipSDPGetOriginalInfoFromMsg(pEvent->pRequestMsg);

		if (pRemoteOrgSDP != NULL && pRemoteOrgSDP->body)
		{
			/* +++ start +++ add by jince problem:OS-4831 */
			if (pCall->szRemoteSDPMsg != NULL)
			{
				delete[] pCall->szRemoteSDPMsg;
				pCall->szRemoteSDPMsg = NULL;
			}

			pCall->szRemoteSDPMsg = new char[pRemoteOrgSDP->length + 1];

			if (pCall->szRemoteSDPMsg != NULL)
				memcpy((char*)(pCall->szRemoteSDPMsg), (char*)pRemoteOrgSDP->body, pRemoteOrgSDP->length);
			/* +++ end +++ 2014.4.11 */
		}
		/*+++ start +++ modify by jince problem:Q5315-32 修改原因：问题23*/
		if (pRemoteOrgSDP != NULL)
		{
			pCall->nSDPLength = pRemoteOrgSDP->length;
		}
		/* +++ end +++ */
		//+++ end +++ added by dwf for DS-7229,2012.02.23
	}

	// 7. Parse the SDP Body for INVITE Message 
	if (NULL != pRemoteSDP)
	{
		// 7-1. Get Media Information from SDP
		pRemoteMed = CbSynSipSDPGetMediaInfo(pRemoteSDP);
		pRemoteImageMed = CbSynSipSDPGetImageMediaInfo(pRemoteSDP);
		if ((NULL == pRemoteMed || NULL == pRemoteMed->m_port) && (NULL == pRemoteImageMed || NULL == pRemoteImageMed->m_port))
		{
			CbSipLogEx(ERR, "EC: get remote media info fail in ProcessRecvInviteWithReplaces(call=0x%x)\n", hCall);
			goto RECVINVITEGOTO2;
		}

		// 7-2. Get C Line from Media Information
		pConn = CbSipSDPGetConnection(pRemoteSDP);
		if (NULL == pConn || NULL == pConn->c_addr)
		{
			CbSipLogEx(ERR, "EC: get remote connect info fail in ProcessRecvInviteWithReplaces(call=0x%x)\n", hCall);
			goto RECVINVITEGOTO2;
		}

		// 7-3. Get Port from C Line
		if (NULL != pRemoteMed)
			nRemotePort = atoi(pRemoteMed->m_port);
		if (NULL != pRemoteImageMed)
			nRemoteImagePort = atoi(pRemoteImageMed->m_port);
		if ((0 > nRemotePort) && (0 > nRemoteImagePort))
		{
			CbSipLogEx(ERR, "EC: get remote port fail in ProcessRecvInviteWithReplaces(call=0x%x,port=%d)\n",
				hCall, nRemotePort);
			goto RECVINVITEGOTO2;
		}
		if ((nRemotePort > 0) && (nRemoteImagePort < 0))
			pCall->nRemotePort = nRemotePort;
		else if ((nRemotePort > 0) && (nRemoteImagePort > 0))
			nPortDiffValue = nRemoteImagePort - nRemotePort;
		else
		{
			pCall->nRemotePort = nRemoteImagePort;
			nRemotePort = nRemoteImagePort;
			nPortDiffValue = 0;                //只有传真SDP，所以语音端口和传真端口为同一个
		}

		// 7-4. Assigned the Port to Call Object
		SipCallSetRemoteSDPInfo(hCall, nRemotePort, (pConn->c_addr));

		// 7-5. Check the Payload is Supported?
		char szRemoteHost[MAX_SIPIP_ADDR_LENGTH] = "";
		if(ValidSipMsgHeader(pEvent, SIP_FROM_HEADER))
		{
			strcpy(szRemoteHost, pEvent->pRequestMsg->from->url->host);
		}
		while ((pRemoteMed != NULL) && !CbSynSipCommonListIsEol(&pRemoteMed->m_payloads, pos))
		{
			psztmp = (char*)CbSynSipCommonListGetElement(&pRemoteMed->m_payloads, pos);
			nUsingPayload = CbSynSipStackIsSupportPayload(GetBoardId(pChObj->dwID), psztmp, szRemoteHost);
			if (-1 != nUsingPayload)
				break;
			psztmp = NULL;
			pos++;
		}
		if ((NULL == psztmp) && (NULL == pRemoteImageMed))
		{
			CbSipLogEx(ERR, "EC: not found payload info in ProcessRecvInviteWithReplaces\n");
			goto RECVINVITEGOTO2;
		}

		if (pRemoteImageMed != NULL && Board[pAppCh[pCall->nAppCh].nBId].pCh[pAppCh[pCall->nAppCh].nBCh].nFaxMode)
		{
			//数字网关暂时不支持第一个invite就是image sdp的情况！暂时也没遇到！
		}
		
		#if defined(S905X_LINUX)
		if(pRemoteImageMed != NULL && Cfg.fax_signalling != FAX_NO_SIGNAL)
		{
			if (pCh->SipMsg4Ch.bModifiedT38 == false)
			{				
				S905X_T38_ATTR t38Attr;
				union s905x_ip_addr inRemoteImageAddr;
				int nRemoteImageAddrVer = IP_VERSION_V4;
// 				if (Cfg.SipCfg.nEnableIPv6 > 0)
// 				{
// 					inet_pton(AF_INET6, pConn->c_addr, &inRemoteImageAddr.ip6);
// 					nRemoteImageAddrVer = IP_VERSION_V6;
// 				}
// 				else
				{
					in_addr				TempRemoteImageAddr;
					inet_pton(AF_INET, pConn->c_addr, &TempRemoteImageAddr);
					inRemoteImageAddr.ip4.addr = TempRemoteImageAddr.s_addr;
				}
				
				SetT38Attribute(pRemoteOrgSDP, inRemoteImageAddr, nRemoteImageAddrVer, nRemotePort, nRemoteImagePort, &t38Attr);
				t38Attr.uFaxDirection = pCh->uFaxDirection;
				HwModifyT38Attribute(pCall->nAppCh, &t38Attr);
				pCh->SipMsg4Ch.bModifiedT38 = true;
			}
		}
		#endif
	}

	// 8. Free SDP Context
	if (NULL != pRemoteSDP)
	{
		CbSynSipSDPFreeResource(pRemoteSDP);
		pRemoteSDP = NULL;
	}

	//+++start+++ added by xudong for SGW,2013.01.24
	if (Cfg.SipCfg.nUseSipKB)
	{
		if (CbIsIPv6(pCall->szRemoteUri))
		{
			pNatAddr = Cfg.SipCfg.szSipIPV6Array[pChObj->nIPId];
		}
		else
		{
			nIntranet = JudgeStunIntranet(pCall->szRemoteUri, Cfg.SipCfg.szSipIPArray[pChObj->nIPId], Cfg.SipCfg.szSubnetArray[pChObj->nIPId]); 
			if(1 == Cfg.SipCfg.nEnableNatArray[pChObj->nIPId] && Cfg.SipCfg.szMapIPArray[pChObj->nIPId] != '\0' && (1 == Cfg.SipCfg.nAlwaysMapAddr || 0 == nIntranet))
			{
				pNatAddr = Cfg.SipCfg.szMapIPArray[pChObj->nIPId];
			}
			else
			{
				pNatAddr = Cfg.SipCfg.szSipIPArray[pChObj->nIPId];
			}
		}
		if (pChObj->nSipTransportProtocol == 2)
		{
			dwNatPort = Cfg.SipCfg.dwSipTlsPort;
		}
		else
		{
			dwNatPort = Cfg.SipCfg.dwSipPortArray[pChObj->nPortId];
		}

		result = SipCallAccept(hCall, pNatAddr, dwNatPort, szCallerID);
		if (0 != result)
		{
			SipCallMgrDeleteActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nAppCh);
			CbSipLogEx(ERR, "LC: accept incoming fail(call=0x%x,chid=%04d)\n", hCall, pCh->nAppCh);
			if (result == -2)
			{
				pCh->pCallOp->wCallStep = S_CALL_PENDING;
				pSipCh->nSipPendingReason = IP_STUN_FAILED;
				SipChSetCurrentState(pSipCh, e_SIP_STUN_FAILED, TRUE);
			}
			//LeaveCriticalSection(&csSipGlobalLock);
			return result;
		}
		return 0;
	}
	//+++ end +++ added by xudong for SGW,2013.01.24


	// 9. Based the Forwarding, Send the 302 Response Message
	if (bForwardFlag && ('\0' != szForwardUri[0]))
	{
		result = CbSynSipMsgBuildResp4Call(pEvent->nTransID, 302, NULL, 0, &pRedirectAnswer);
		if (0 != result)
		{
			CbSipLogEx(ERR, "EC: build 302 response fail\n");
			goto RECVINVITEGOTO2;
		}
		result = CbSynSipMsgSetContact(pRedirectAnswer, szForwardUri);
		if (0 != result)
		{
			CbSipLogEx(ERR, "EC: send 302 response fail\n");
			goto RECVINVITEGOTO2;
		}
		result = CbSynSipMsgSendResp4Call(pEvent->nTransID, 302, pRedirectAnswer);
		if (0 != result)
		{
			CbSipLogEx(ERR, "EC: send 302 response fail\n");
			goto RECVINVITEGOTO2;
		}

		SipUtilsChannelDetachWithCall(pChObj, e_SIP_CHANNEL_IDLE);

		SipCallSetHangupFlag(hCall);

		CbSipLogEx(INFO1, "EC: 302 in ProcessRecvInviteWithReplaces(call_id=%s@%s,chid=%04d)\n", pEvent->pRequestMsg->call_id->number, pEvent->pRequestMsg->call_id->host, pChObj == NULL ? -1 : pChObj->dwID);

		return 0;
	}

	nBidTemp = GetBoardId(pChObj->dwID);


	//SipChSetCurrentState(pChObj, e_SIP_CHANNEL_USED, TRUE);
	//SipCallSetCurrState(hCall, e_SIP_CALL_STATE_RINGING, e_CALL_REASON_REMOTE_INVITING, TRUE);

	sprintf((char*)&szCallId[pChObj->dwID], "%s@%s", pEvent->pRequestMsg->call_id->number, pEvent->pRequestMsg->call_id->host);

	CbSipLogEx(INFO1, "EC: Ringing in ProcessRecvInviteWithReplaces(call_id=%s@%s,chid=%04d)\n", pEvent->pRequestMsg->call_id->number, pEvent->pRequestMsg->call_id->host, pChObj == NULL ? -1 : pChObj->dwID);

	return 0;



RECVINVITEGOTO1:

	CbSipLogEx(ERR, "EC: fail1 in ProcessRecvInviteWithReplaces(call_id=%s@%s,chid=%04d)\n", pEvent->pRequestMsg->call_id->number, pEvent->pRequestMsg->call_id->host, pChObj == NULL ? -1 : pChObj->dwID);

	CbSynSipMsgSendResp4Call(pEvent->nTransID, 403, NULL);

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
	if (NULL != pChObj)
		SipChSetCurrentState(pChObj, e_SIP_CHANNEL_IDLE, TRUE);

	return -1;



RECVINVITEGOTO2:
	CbSipLogEx(ERR, "EC: fail2 in ProcessRecvInviteWithReplaces(call_id=%s@%s,chid=%04d)\n", pEvent->pRequestMsg->call_id->number, pEvent->pRequestMsg->call_id->host, pChObj == NULL ? -1 : pChObj->dwID);
	if (NULL != pRemoteSDP)
	{
		CbSynSipSDPFreeResource(pRemoteSDP);
		pRemoteSDP = NULL;
	}
	if(NULL != pLocalSDP)
	{
		CbSynSipSDPFreeResource(pLocalSDP);
		pLocalSDP = NULL;
	}
	result = SipUtilsChannelDetachWithCall(pChObj, e_SIP_CHANNEL_IDLE);
	if (0 != result)
	{
		CbSipLogEx(ERR, "EC: deatch fail in ProcessRecvInviteWithReplaces(call=0x%x,chid=%04d)\n", hCall, pChObj->dwID);
	}
	else
	{
		CbSynSipMsgSendResp4Call(pEvent->nTransID, 415, NULL);
		SipCallSetHangupFlag(hCall);
	}

	return -1;

	//忙
RECVINVITEGOTOBUSY:
	CbSipLogEx(ERR, "EC: fail3 in ProcessRecvInviteWithReplaces(call_id=%s@%s,chid=%04d)\n", pEvent->pRequestMsg->call_id->number, pEvent->pRequestMsg->call_id->host, pChObj == NULL ? -1 : pChObj->dwID);
	EventFilter(E_CHG_BUSY, 0, 0);
	SynFormatMessage* pAnswer = NULL;
	result = CbSynSipMsgBuildResp4Call(pEvent->nTransID, 503, NULL, 0, &pAnswer);
	if (0 != result)
	{
		CbSipLogEx(ERR, "EC: build response 503 fail in ProcessRecvInviteWithReplaces(call=0x%x)\n", hCall);
	}
	else
	{
		//为503消息加上retry-after字段
		CbSynSipMsgSetHeader(pAnswer, "Retry-After", "5");
	}

	CbSynSipMsgSendResp4Call(pEvent->nTransID, 503, pAnswer);

	return -1;
}
//+++end+++added  by ym for DS-36066 客户希望我方中继网关能支持Sip replaces  2014/05/07

int GetRegisteredBoardID(IN char* szUsername)
{
	int nBid = -1;
	int i = 0;
	/* +++ start +++ add by jince problem:DS-14069 */
	if ( NULL == szUsername )
	{
		return nBid;
	}
	/* +++ end +++ 2012.11.1*/
	for(i = 0; i < Cfg.nTotalBoards; i++)
	{
		if(Cfg.SipCfg.IpCfg[i].nRegId <= 0)
		{
			continue;
		}
		else
		{
			if(strcmp(Cfg.SipCfg.IpCfg[i].szRegUserName, szUsername) == 0)
			{
				nBid = i;
			}
		}
	}
	return nBid;
}
//+++start+++ added by netwolf for OS-301,查找空闲通道忽略用户名
int GetRegisteredBoardIDByDomain(IN char* szDomain)
{
	int nBid = -1;
	int i = 0;
	for(i = 0; i < Cfg.nTotalBoards; i++)
	{
		if(Cfg.SipCfg.IpCfg[i].nRegId <= 0)
		{
			continue;
		}
		else
		{
			char szDomainEx[256];
			char szRegServerEx[256];
			sprintf(szDomainEx,"%s:5060",szDomain);
			sprintf(szRegServerEx,"%s:5060",Cfg.SipCfg.IpCfg[i].szRegServerAddress);
			if(strcmp(Cfg.SipCfg.IpCfg[i].szRegServerAddress, szDomain) == 0
				|| strcmp(Cfg.SipCfg.IpCfg[i].szRegServerAddress, szDomainEx) == 0
				|| strcmp(szRegServerEx, szDomain) == 0
				)
			{
				nBid = i;
			}
		}
	}
	return nBid;
}
//+++ end +++ added by netwolf for OS-301,查找空闲通道忽略用户名
int	ProcessRecvAck(IN SynSipEventHandle  hEvent)
{
	int 				result = 0;
	SynSipCallHandle	hCall = NULL;
	SynSDPMessage*		pRemoteSDP = NULL;
	SipEvent*			pEvent  = (SipEvent*)hEvent; 
	ESipCallAudioFlag	nAudioStarted = e_SIP_CALL_AUDIO_CLOSED;
	SipCallKey			objCallKey;
	SipCall*			pCall; //added by xudong for sc-5427, 2011.12.29
	SynSDPConnection*	pConn = NULL;
	SynSDPMedia*		pRemoteMed = NULL;
	char*				pszPayloadType = NULL;
	int					nRemotePort = -1;
	int					pos = 0;
	int					nUsingPayload = -1;
	int					bSDPinACK = 0;
	int					chID=-1;
	PCH_INFO			pCh=NULL; //add by wza for bargein
	UCHAR				enc_flag = 0;
	UCHAR				enc11_value = 0;
	if(pEvent->nCallID<1 && pEvent->nDialogID<1)
	{
		CbSipLogEx(ERR, "EC: invalid event handle in ProcessRecvAck\n");
		return -1;
	}

	// 1. Locate the Call Object
	objCallKey.nCID = pEvent->nCallID;
	objCallKey.nDID = pEvent->nDialogID;
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	result = SipCallMgrFindActiveCallByKey(g_pSipCardMgr->hCallMgr, &objCallKey, FALSE, &hCall);
	if(0 != result || NULL == hCall)
	{
		CbSynSipMsgTerminatedCall(objCallKey.nCID, objCallKey.nDID);
		CbSipLogEx(ERR, "EC: locate call fail in ProcessRecvAck\n");
		return -1;
	}

	SipCallMgrFindCh(g_pSipCardMgr->hCallMgr, hCall, &chID);
	if (!ValidateAppCh(chID))
	{
		wErrorCode = C_ERROR_INVALID_APPCH;
		wsprintf(szSsmErrMsg, "Get the invalid appch!/n");		
		return -1;
	}


	// Add Feature: 当SHN作为被叫时，NEC PBX发送的INVITE包中不携带SDP数据 @2007.07.25
	if(NULL != pEvent->pAckMsg)
	{
		pRemoteSDP = CbSynSipSDPGetInfoFromMsg(pEvent->pAckMsg);
		if(NULL != pRemoteSDP)
		{
			CbSipLogEx(INFO1, "EC: sdp detected in ProcessRecvAck\n");
			bSDPinACK = 1;

			///++++++++++++++++++++++++++++++++++++++
			// Get Media Information from SDP
			pRemoteMed = CbSynSipSDPGetMediaInfo(pRemoteSDP); 
			if(NULL==pRemoteMed || NULL==pRemoteMed->m_port)
			{
				CbSipLogEx(ERR, "EC: get remote media info fail in ProcessRecvAck(call=0x%x)\n", hCall);
				goto	PROCESSSDPINACK;
			}
			
			// Get C Line from Media Information
			pConn = CbSipSDPGetConnection(pRemoteSDP); 
			if(NULL==pConn || NULL==pConn->c_addr)
			{
				CbSipLogEx(ERR, "EC: get remote connect info fail in ProcessRecvAck(call=0x%x)\n", hCall);			
				goto	PROCESSSDPINACK;		
			}
			
			// Get Port from C Line
			nRemotePort = atoi(pRemoteMed->m_port);
			if(0 > nRemotePort)
			{
				CbSipLogEx(ERR, "EC: get remote port fail in ProcessRecvAck(call=0x%x,port=%d)\n", hCall, nRemotePort);
				goto	PROCESSSDPINACK;
			}
			
			// Check the Payload is Supported
			char szRemoteHost[MAX_SIPIP_ADDR_LENGTH] = "";
			if(ValidSipMsgHeader(pEvent, SIP_FROM_HEADER))
			{
				strcpy(szRemoteHost, pEvent->pAckMsg->from->url->host);
			}
			while( !CbSynSipCommonListIsEol(&pRemoteMed->m_payloads, pos) )
			{
				pszPayloadType = (char*)CbSynSipCommonListGetElement(&pRemoteMed->m_payloads, pos);

				nUsingPayload = CbSynSipStackIsSupportPayload(GetBoardId(chID), pszPayloadType, szRemoteHost);
				
				if(-1 != nUsingPayload)
					break;
				
				pszPayloadType = NULL;			
				
				pos++;
			}

			if(NULL == pszPayloadType)
			{
				CbSipLogEx(ERR, "EC: not found payload info in ProcessRecvAck\n");
				goto	PROCESSSDPINACK;
			}
			///+++++++++++++++++++++++++++++++++++++++

			// Assigned the Port to Call Object
			SipCallSetRemoteSDPInfo(hCall, nRemotePort, (pConn->c_addr));

		}
	}

PROCESSSDPINACK:
	// 2. Locate the Call Object
	objCallKey.nCID = pEvent->nCallID;
	objCallKey.nDID = pEvent->nDialogID;
	result = SipCallMgrFindActiveCallByKey(g_pSipCardMgr->hCallMgr, &objCallKey, TRUE, &hCall);
	if(0!=result || NULL==hCall)
	{
		CbSynSipMsgTerminatedCall(objCallKey.nCID, objCallKey.nDID);
		
		if(pRemoteSDP != NULL)
		{
			CbSynSipSDPFreeResource(pRemoteSDP);
			pRemoteSDP = NULL;
		}
		CbSipLogEx(ERR, "EC: not found call in ProcessRecvAck\n");

		return -1;
	}

	
	// 3. Get the Audio Stream Started Flag
	SipCallGetAudioRunFlag(hCall, &nAudioStarted);	
	if((e_SIP_CALL_AUDIO_OPEN==nAudioStarted) && (NULL!=pRemoteSDP))
	{
		SipCallSetAudioRunFlag(hCall, e_SIP_CALL_AUDIO_CLOSED);
		sipSoundClose((SipCall*)hCall);
		//Sleep(20);	
	}	
	pCall = (SipCall*)hCall;
	result = SipCallGetAudioRunFlag(hCall, &nAudioStarted);	
	if(e_SIP_CALL_AUDIO_OPEN != nAudioStarted)  
	{
		pCh = &Board[pAppCh[pCall->nAppCh].nBId].pCh[pAppCh[pCall->nAppCh].nBCh];
		if(pCh->bEnableRtpEncrypt)
		{
			if (pEvent->pAckMsg->call_id != NULL && pEvent->pAckMsg->call_id->number != NULL)
			{
				enc_flag = 1;
				enc11_value = (UCHAR)pEvent->pAckMsg->call_id->number[0];
			}
		}
		//if(pCall->eState != e_SIP_CALL_STATE_ON_HOLD)
		{
			result = SipUtilsStartMediaStreams(pEvent, TRUE, bSDPinACK, pEvent->pAckMsg, hCall, NULL, pRemoteSDP, enc_flag, enc11_value);	
			if(0 != result
				&& pCall->eState != e_SIP_CALL_STATE_ON_HOLD 
				&& pCall->eState != e_SIP_CALL_STATE_CONNECTED	//added by netwolf 换个思路解决，如果已经是HOLD或呼通状态，就不要挂机了
				)
			{
				SipCallClose(hCall, e_CALL_REASON_LOCAL_CLOSED, TRUE, -1, -1, FALSE);

				if(pRemoteSDP != NULL)
				{
					CbSynSipSDPFreeResource(pRemoteSDP);
					pRemoteSDP = NULL;
				}
				CbSipLogEx(ERR, "EC: start call audio stream fail in ProcessRecvAck(call=0x%x)\n", hCall);
				
				return -1;
			}
		}
	}
	if(pRemoteSDP != NULL)
	{
		CbSynSipSDPFreeResource(pRemoteSDP);
		pRemoteSDP = NULL;
	}
	pCh= &Board[pAppCh[chID].nBId].pCh[pAppCh[chID].nBCh]; 
	SetDetectBargeIn(pCh, TRUE);	//add by wza for bargein
	//pCh->pCallOp->wCallStep = S_CALL_TALKING;	//masked by xudong for DS-10408,2012.08.20

	//init SIP info DTMF buffer
	pCh->SipDTMF.dwSendInteval=0;
	pCh->SipDTMF.nDtmfSavePos=0;
	pCh->SipDTMF.nDtmfSendPos=0;
	memset(pCh->SipDTMF.szDtmfBuffer,'%',sizeof(pCh->SipDTMF.szDtmfBuffer));

	// 4. Transfer the State for Call Object
	//SipCallSetCurrState(hCall,e_SIP_CALL_STATE_CONNECTED,e_CALL_REASON_LOCAL_RECVACK,TRUE);	//masked by xudong for sc-5427, 2011.12.29
	//+++start+++ added by xudong for sc-5427, 2011.12.29
	if (pCall->eState != e_SIP_CALL_STATE_ON_HOLD && pCall->eState != e_SIP_CALL_STATE_CONNECTED)	//modified by xudong for DS-10408,2012.08.20
	{
		SipCallSetCurrState(hCall,e_SIP_CALL_STATE_CONNECTED,e_CALL_REASON_LOCAL_RECVACK,TRUE);

		//能进来，说明之前t38 reinvite没有发送成功，那么这个时候再尝试发一遍！
		if (SipMsg4Ch[chID].bConnect)
		{
			if (
				(pCh->nFaxMode == DETECTED_1100 && SipMsg4Ch[chID].nTdmDetectFaxTone == DETECTED_1100)
				|| (pCh->nFaxMode == DETECTED_2100 && SipMsg4Ch[chID].nTdmDetectFaxTone == DETECTED_2100)
				|| (pCh->nFaxMode == DETECTED_1100or2100 && SipMsg4Ch[chID].nTdmDetectFaxTone != 0)
				)
			{
#if defined(S905X_LINUX)
				SipFaxInvite(pCh);
#else
				SipFaxInvite(chID);
#endif
			}
		}

	}
	//+++ end +++ added by xudong for sc-5427, 2011.12.29
	
	return 0;
}


int ProcessRecv1xx(IN SynSipEventHandle  hEvent)
{
	int 		result = 0;
	SynSipCallHandle	hCall = NULL;
	SipEvent*			pEvent  = (SipEvent*)hEvent; 
	SipCallKey			objCallKey;

	SipChannel *		pSipCh = NULL;
	int					chID = -1;

	if(100 == pEvent->pResponseMsg->status_code)
		return 0;

	if(pEvent->nCallID<1 || pEvent->nDialogID<1)
	{
		CbSipLogEx(ERR, "EC: invalid event handle in ProcessRecv1xx\n");
		return -1;
	}
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	// 1. Locate the Call Object
	objCallKey.nCID = pEvent->nCallID;
	objCallKey.nDID = pEvent->nDialogID;
	result = SipCallMgrFindActiveCallByKey(g_pSipCardMgr->hCallMgr, &objCallKey, FALSE, &hCall);
	if(0 != result || NULL == hCall)
	{
		CbSynSipMsgTerminatedCall(objCallKey.nCID, objCallKey.nDID);		
		
		CbSipLogEx(ERR, "EC: locate call fail in ProcessRecv1xx\n");
		return -1;
	}

	// 2. Assigned value to Call Object
	SipCallSetDialogID(hCall, pEvent->nDialogID);
	

	//+++START+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21
	//清空300标记
	if (0 == SipCallMgrFindCh(g_pSipCardMgr->hCallMgr, hCall, &chID))
	{
		result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, chID, &pSipCh);
		if (0 == result)
		{
			if (pSipCh->nMultipleChoicesTag == 1)
			{
				pSipCh->nMultipleChoicesTag = 0;
			}
		}
	}
	//+++END+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21

	return 0;
}


int ProcessRecv180(IN SynSipEventHandle hEvent)
{
	int 				result = 0;
	SynSipCallHandle	hCall = NULL;
	SipEvent*			pEvent  = (SipEvent*)hEvent; 
	int					chID = -1;
	SipCallKey			objCallKey;	
	char*				pDisplayname = NULL;
	char*				pSipUri = NULL;
	ULONG*		pdwNotifyDid = 0;
	SynFormatMessage*	pNotify = NULL;
	SynFormatStrHeader*	rseq = NULL;
	int					i = 0;
	SynFormatMessage*	prack = NULL;
	SynSDPMessage*		pLocalSDP = NULL;
	SynSDPMessage*		pRemoteSDP = NULL;
	BOOL			bFastStartMedia = FALSE;
	ESipCallAudioFlag	nAudioStarted = e_SIP_CALL_AUDIO_CLOSED;
	// +++Start+++ added by hunnad for PRACK,2007.12.15
	SynFormatStrHeader*		req = NULL;
	// +++End+++ added by hunnad for PRACK,2007.12.15
	UCHAR				enc_flag = 0;
	UCHAR				enc11_value = 0;
	SipChannel *		pSipCh = NULL;
	
	if(pEvent->nCallID<1 || pEvent->nDialogID<1)
	{
		CbSipLogEx(ERR, "EC: invalid event handle in ProcessRecv180\n");
		return -1;
	}

	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	// 1. Locate the Call Object
	objCallKey.nCID = pEvent->nCallID;
	objCallKey.nDID = pEvent->nDialogID;
	result = SipCallMgrFindActiveCallByKey(g_pSipCardMgr->hCallMgr, &objCallKey, FALSE, &hCall);
	if(0 != result || NULL == hCall)
	{
		CbSynSipMsgTerminatedCall(objCallKey.nCID, objCallKey.nDID);
		CbSipLogEx(ERR, "EC: locate call fail in ProcessRecv180\n");
		return -1;
	}


	// Note: 注意从这里往下,如果发生错误,应: 设置CALL自动拨号失败进度,关闭CALL对象

	// 2. Locate the Channel Number
	result = SipCallMgrFindCh(g_pSipCardMgr->hCallMgr, hCall, &chID);
	if(0 != result)
	{
		CbSipLogEx(ERR, "EC: not found call key in ProcessRecv180(call=0x%x)\n",hCall);
		goto RECVRINGINGERR;
	}
	
	//+++START+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21
	//清空300标记
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, chID, &pSipCh);
	if (0 == result)
	{
		if (pSipCh->nMultipleChoicesTag == 1)
		{
			pSipCh->nMultipleChoicesTag = 0;
		}

		pSipCh->n18xCode = 180;
	}
	//+++END+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21

	// 3. Check the Refer Notify Progress
	if(pEvent->hAppBuffer != NULL) //本次呼叫需要Refer进程的通知消息
	{
		pdwNotifyDid = (ULONG*)(pEvent->hAppBuffer);
		CbSynSipMsgBuildNotifyInCall(*pdwNotifyDid,e_SIP_CALLIN_SUBCRSTATE_ACTIVE,&pNotify);
		if(NULL != pNotify)
		{
			CbSynSipMsgSetHeader(pNotify, "Event", "refer");
			CbSynSipMsgSetContentType(pNotify, "message/sipfrag");
			CbSynSipMsgSetMsgBody(pNotify, "SIP/2.0 180 Ringing", strlen("SIP/2.0 180 Ringing"));
			CbSynSipMsgSendRequestInCall(pEvent->nDialogID, pNotify);
		}
	}

	// 4. Assigned value for the Call Object
	SipCallSetDialogID(hCall, pEvent->nDialogID);
	if(NULL != pEvent->pRequestMsg)
	{
		if(pEvent->pRequestMsg->from)
		{
			pDisplayname = pEvent->pRequestMsg->from->displayname;
			CbSynSipCommonConverSipURL(pEvent->pRequestMsg->from->url, &pSipUri);		
			if(NULL != pSipUri)
			{
				SipCallSetCallerInfo(hCall, pDisplayname, pSipUri);
				CbSynSipCommonFreeResource(pSipUri);
			}

					/*add by qiweiguang for aj-142*/
			CbSynSipCommonConverSipURLEx(pEvent->pRequestMsg->from->url, &pSipUri);
			if(NULL != pSipUri)
			{
				SipCallSetCallerExInfo(hCall, pDisplayname, pSipUri);
				CbSynSipCommonFreeResource(pSipUri);
			}
		}
		if(pEvent->pRequestMsg->to)
		{
			pDisplayname = pEvent->pRequestMsg->to->displayname;
			CbSynSipCommonConverSipURL(pEvent->pRequestMsg->to->url, &pSipUri);		
			if(NULL != pSipUri)
			{
				SipCallSetCalleeInfo(hCall, pDisplayname, pSipUri);
				CbSynSipCommonFreeResource(pSipUri);
			}
		}
	}
	
	pSipCh->nIPSideSendTone = 0;
	// +++Start+++ modified by hunnad for 100rel
	// 5. if PARCK Required?Cancel
	if(NULL != pEvent->pResponseMsg) //ToDo:PARCK消息的支持
	{	

		int nBid = GetBoardId(pSipCh->dwID);
		if (Cfg.SipCfg.IpCfg[nBid].nPrackSendMode == 1)//Support
		{
			CbSynSipMsgGetHeaderByName(pEvent->pResponseMsg, "Supported", 0, &req);
		} 
		else if(Cfg.SipCfg.IpCfg[nBid].nPrackSendMode == 2)//Require
		{
			CbSynSipMsgGetHeaderByName(pEvent->pResponseMsg, "Require", 0, &req);
		}
		
		if(req != NULL && req->hvalue != NULL && strstr(req->hvalue,"100rel") != NULL)
		{
			CbSynSipMsgGetHeaderByName(pEvent->pResponseMsg, "RSeq", 0, &rseq);
			if(rseq != NULL && rseq->hvalue != NULL)
			{
				//CbSipLogEx(ERR,  "EC: not supported 100rel in ProcessRecvRinging(call=0x%x)\n",hCall);
				//goto RECVRINGINGERR;
				CbSynSipMsgBuildPrackInCall(pEvent->nTransID, &prack);
				if(NULL != prack)
				{
					CbSynSipMsgSendPrackInCall(pEvent->nTransID, prack);
				}		
			}
		}
		// +++Start+++ modified by ykf for DS-57785 收到180或者183的情况，决定是否发生回铃音。 
		CbSynSipMsgGetHeaderByName(pEvent->pResponseMsg, "P-Early-Media", 0, &req);
		if (req == NULL)
		{
			pSipCh->nIPSideSendTone = 1;
		}
		else if (req->hvalue != NULL && strstr(req->hvalue,"inactive") != NULL)
		{
			pSipCh->nIPSideSendTone = 1;
		}
		CbSipLogEx(INFO1, "EC: nIPSideSendTone=%d in ProcessRecv180(call=0x%x)\n",pSipCh->nIPSideSendTone, hCall);
		//++end+++ modified by ykf for DS-57785
	}
	// +++End+++ modified by hunnad for 100rel

	// 6. Check the SDP Existed, some EP take SDP in 180 Message(etc: Asterisk)
	if(pEvent->pRequestMsg != NULL && pEvent->pResponseMsg != NULL)
	{
		pLocalSDP = CbSynSipSDPGetInfoFromMsg(pEvent->pRequestMsg);
		pRemoteSDP = CbSynSipSDPGetInfoFromMsg(pEvent->pResponseMsg);
	}
	if(NULL!=pLocalSDP && NULL!=pRemoteSDP)
	{
		bFastStartMedia = TRUE;
	}

	if (Cfg.SipCfg.nDealMedia != 0)
	{//在网关不处理媒体流时候，SDP 媒体处理就不用执行了
		// +++Start+++ modified by hunnad,2007.12.13
		// 7. Check Audio Stream Started?
		SipCallGetAudioRunFlag(hCall, &nAudioStarted);	
		if(e_SIP_CALL_AUDIO_OPEN == nAudioStarted && 1 == bFastStartMedia)
		{
			SipCallSetAudioRunFlag(hCall, e_SIP_CALL_AUDIO_CLOSED);
			sipSoundClose((SipCall*)hCall);
		}
		result = SipCallGetAudioRunFlag(hCall, &nAudioStarted);	
		if(e_SIP_CALL_AUDIO_OPEN != nAudioStarted && 1 == bFastStartMedia)  
		{
			PCH_INFO pCh = NULL;
			pCh = &Board[pAppCh[chID].nBId].pCh[pAppCh[chID].nBCh];
			if(pCh->bEnableRtpEncrypt)
			{
				if (pEvent->pRequestMsg->call_id != NULL && pEvent->pRequestMsg->call_id->number != NULL)
				{
					enc_flag = 1;
					enc11_value = (UCHAR)pEvent->pRequestMsg->call_id->number[0];
				}
			}
			result = SipUtilsStartMediaStreams(pEvent, 0, 0, NULL, hCall, pLocalSDP, pRemoteSDP,enc_flag, enc11_value);
			if(e_SYNSIP_OK != result)
			{
				CbSipLogEx(ERR,  "EC: start media fail in ProcessRecv180(call=0x%x,chid=%04d)\n",hCall,chID);
				goto RECVRINGINGERR;
			}
			
			// 8. Transfer State for Call Object(Note: RINGBACK State!But Have Voice!)
			//SipCallSetAutoDialResultAndState(hCall, e_SIP_CALL_STATE_RINGBACK, e_CALL_REASON_LOCAL_RECVPROVRESP, DIAL_ECHOTONE, -1);
			SipCallSetAutoDialResultAndState(hCall, e_SIP_CALL_STATE_SESSION_PROCEEDING, e_CALL_REASON_EVENT_SESSION_PROCEEDING, DIAL_SESSION_PROCEEDING, -1);
		//	SipCbSetAutoDialResult(chID, DIAL_ECHOTONE, -1);		
		//	SipCallSetCurrState(hCall,e_SIP_CALL_STATE_CONNECTED,e_CALL_REASON_LOCAL_RECVPROVRESP,ntTrue);
			if(pLocalSDP != NULL)
			{
				CbSynSipSDPFreeResource(pLocalSDP);
				pLocalSDP = NULL;
			}
			if(pRemoteSDP != NULL)
			{
				CbSynSipSDPFreeResource(pRemoteSDP);
				pRemoteSDP = NULL;
			}
			return e_SYNSIP_OK;
		}
	}
	if(pLocalSDP != NULL)
	{
		CbSynSipSDPFreeResource(pLocalSDP);
		pLocalSDP = NULL;
	}
	//+++start+++ added by ykf for DS-51027 客户使用SBO要实现两个功能 2017.01.03	
	if(pRemoteSDP != NULL)
	{
		SipCall *pCall = (SipCall*)hCall;
		if (Cfg.SipCfg.nDealMedia == 0)
		{
			if (pCall->pRemoteSDPInfo != NULL)
			{
				CbSynSipSDPFreeResource(pCall->pRemoteSDPInfo);
				pCall->pRemoteSDPInfo = NULL;
			}
			pCall->pRemoteSDPInfo = pRemoteSDP;
			pRemoteSDP = NULL;
		}
		else
		{
			CbSynSipSDPFreeResource(pRemoteSDP);
			pRemoteSDP = NULL;
		}
	}
	//+++end+++ added by ykf for DS-51027
	// +++End+++ modified by hunnad,2007.12.13
	// 8. Transfer State for Call Object
	// +++Start+++ modified by hunnad for autodialresult,2007.12.11
		SipCallSetAutoDialResultAndState(hCall,e_SIP_CALL_STATE_RINGBACK,e_CALL_REASON_LOCAL_RECVPROVRESP, DIAL_ECHOTONE, -1);
	//SipCbSetAutoDialResult(chID, DIAL_ECHOTONE, -1);
	//SipCallSetCurrState(hCall,e_SIP_CALL_STATE_RINGBACK,e_CALL_REASON_LOCAL_RECVPROVRESP,ntTrue);	
	// +++End+++ modified by hunnad for autodialresult,2007.12.11
	return 0;


RECVRINGINGERR:
	// +++Start+++ modified by hunnad for autodialresult,2007.12.11
	if(-1 < chID)
	{
		SipCallClose(hCall, e_CALL_REASON_LOCAL_CANCEL, TRUE, DIAL_FAILURE, ATDL_IPOutOfResources, TRUE);
		//	SipCbSetAutoDialResult(chID, DIAL_FAILURE, ATDL_IPOutOfResources);
	}
	else
		SipCallClose(hCall, e_CALL_REASON_LOCAL_CANCEL, TRUE, -1, -1, FALSE);
	//	SipCallClose(hCall, e_CALL_REASON_LOCAL_CANCEL, ntTrue);
	// +++End+++ modified by hunnad for autodialresult,2007.12.11
	if(pLocalSDP != NULL)
	{
		CbSynSipSDPFreeResource(pLocalSDP);
		pLocalSDP = NULL;
	}
	if(pRemoteSDP != NULL)
	{
		CbSynSipSDPFreeResource(pRemoteSDP);
		pRemoteSDP = NULL;
	}
	return -1;	
}


int ProcessRecvOther18x(IN SynSipEventHandle hEvent)
{
	int 				result = 0;
	SynSipCallHandle	hCall = NULL;
	SipEvent*			pEvent  = (SipEvent*)hEvent; 
	int					chID = -1;
	SipCallKey			objCallKey;	
	char*				pDisplayname = NULL;
	char*				pSipUri = NULL;
	ULONG*		pdwNotifyDid = 0;
	SynFormatMessage*	pNotify = NULL;
	SynFormatStrHeader*	rseq = NULL;
	int					i = 0;
	SynFormatMessage*	prack = NULL;
	SynSDPMessage*		pLocalSDP = NULL;
	SynSDPMessage*		pRemoteSDP = NULL;
	BOOL			bFastStartMedia = FALSE;
	ESipCallAudioFlag	nAudioStarted = e_SIP_CALL_AUDIO_CLOSED;
	// +++Start+++ added by hunnad for PRACK,2007.12.15
	SynFormatStrHeader*		req = NULL;
	// +++End+++ added by hunnad for PRACK,2007.12.15
	UCHAR				enc_flag = 0;
	UCHAR				enc11_value = 0;
	SipChannel *		pSipCh = NULL;
	if(pEvent->nCallID<1 || pEvent->nDialogID<1)
	{
		CbSipLogEx(ERR, "EC: invalid event handle in ProcessRecvOther18x\n");
		return -1;
	}

	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	// 1. Locate the Call Object
	objCallKey.nCID = pEvent->nCallID;
	objCallKey.nDID = pEvent->nDialogID;
	result = SipCallMgrFindActiveCallByKey(g_pSipCardMgr->hCallMgr, &objCallKey, FALSE, &hCall);
	if(0 != result || NULL == hCall)
	{
		CbSynSipMsgTerminatedCall(objCallKey.nCID, objCallKey.nDID);
		CbSipLogEx(ERR, "EC: locate call fail in ProcessRecvOther18x\n");
		return -1;
	}


	// Note: 注意从这里往下,如果发生错误,应: 设置CALL自动拨号失败进度,关闭CALL对象


	// 2. Locate the Channel Number
	result = SipCallMgrFindCh(g_pSipCardMgr->hCallMgr, hCall, &chID);
	if(0 != result)
	{
		CbSipLogEx(ERR, "EC: not found call key in ProcessRecvOther18x(call=0x%x)\n",hCall);
		goto RECVRINGINGERR;
	}

	//+++START+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21
	//清空300标记
	if (0 == SipChMgrFindCh(g_pSipCardMgr->hChMgr, chID, &pSipCh))
	{
		if (pSipCh->nMultipleChoicesTag == 1)
		{
			pSipCh->nMultipleChoicesTag = 0;
		}
		if (NULL != pEvent->pResponseMsg)
		{
			pSipCh->n18xCode = pEvent->pResponseMsg->status_code;
		}
	}
	//+++END+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21

	// 3. Check the Refer Notify Progress
	if(pEvent->hAppBuffer != NULL) //本次呼叫需要Refer进程的通知消息
	{
		pdwNotifyDid = (ULONG*)(pEvent->hAppBuffer);
		CbSynSipMsgBuildNotifyInCall(*pdwNotifyDid,e_SIP_CALLIN_SUBCRSTATE_ACTIVE,&pNotify);
		if(NULL != pNotify)
		{
			CbSynSipMsgSetHeader(pNotify, "Event", "refer");
			CbSynSipMsgSetContentType(pNotify, "message/sipfrag");
			CbSynSipMsgSetMsgBody(pNotify, "SIP/2.0 other 18X", strlen("SIP/2.0 other 18X"));
			CbSynSipMsgSendRequestInCall(pEvent->nDialogID, pNotify);
		}
	}

	// 4. Assigned value for the Call Object
	SipCallSetDialogID(hCall, pEvent->nDialogID);
	if(NULL != pEvent->pRequestMsg)
	{
		if(pEvent->pRequestMsg->from)
		{
			pDisplayname = pEvent->pRequestMsg->from->displayname;
			CbSynSipCommonConverSipURL(pEvent->pRequestMsg->from->url, &pSipUri);		
			if(NULL != pSipUri)
			{
				SipCallSetCallerInfo(hCall, pDisplayname, pSipUri);
				CbSynSipCommonFreeResource(pSipUri);
			}

			/*add by qiweiguang for aj-142*/
			CbSynSipCommonConverSipURLEx(pEvent->pRequestMsg->from->url, &pSipUri);
			if(NULL != pSipUri)
			{
				SipCallSetCallerExInfo(hCall, pDisplayname, pSipUri);
				CbSynSipCommonFreeResource(pSipUri);
			}
		}
		if(pEvent->pRequestMsg->to)
		{
			pDisplayname = pEvent->pRequestMsg->to->displayname;
			CbSynSipCommonConverSipURL(pEvent->pRequestMsg->to->url, &pSipUri);		
			if(NULL != pSipUri)
			{
				SipCallSetCalleeInfo(hCall, pDisplayname, pSipUri);
				CbSynSipCommonFreeResource(pSipUri);
			}
		}
	}

	pSipCh->nIPSideSendTone = 0;
	CbSipLogEx(INFO1, "EC: nIPSideSendTone=%d in ProcessRecvOther18x(call=0x%x)\n",pSipCh->nIPSideSendTone, hCall);
	// +++Start+++ modified by hunnad for 100rel
	// 5. if PARCK Required?Cancel
	if(NULL != pEvent->pResponseMsg) //ToDo:PARCK消息的支持
	{			
		int nBid = GetBoardId(pSipCh->dwID);
		if (Cfg.SipCfg.IpCfg[nBid].nPrackSendMode == 1)//Support
		{
			CbSynSipMsgGetHeaderByName(pEvent->pResponseMsg, "Supported", 0, &req);
		} 
		else if(Cfg.SipCfg.IpCfg[nBid].nPrackSendMode == 2)//Require
		{
			CbSynSipMsgGetHeaderByName(pEvent->pResponseMsg, "Require", 0, &req);
		}

		if(req != NULL && req->hvalue != NULL && strstr(req->hvalue,"100rel") != NULL)
		{
			CbSynSipMsgGetHeaderByName(pEvent->pResponseMsg, "RSeq", 0, &rseq);
			if(rseq != NULL && rseq->hvalue != NULL)
			{
				//CbSipLogEx(ERR,  "EC: not supported 100rel in ProcessRecvRinging(call=0x%x)\n",hCall);
				//goto RECVRINGINGERR;
				CbSynSipMsgBuildPrackInCall(pEvent->nTransID, &prack);
				if(NULL != prack)
				{
					CbSynSipMsgSendPrackInCall(pEvent->nTransID, prack);
				}		
			}
		}
	}
	// +++End+++ modified by hunnad for 100rel

	// 6. Check the SDP Existed, some EP take SDP in 180 Message(etc: Asterisk)
	if(pEvent->pRequestMsg != NULL && pEvent->pResponseMsg != NULL)
	{
		pLocalSDP = CbSynSipSDPGetInfoFromMsg(pEvent->pRequestMsg);
		pRemoteSDP = CbSynSipSDPGetInfoFromMsg(pEvent->pResponseMsg);
	}
	if(NULL!=pLocalSDP && NULL!=pRemoteSDP)
	{
		bFastStartMedia = TRUE;
	}

	if (Cfg.SipCfg.nDealMedia != 0)
	{//网关处理媒体流
		// +++Start+++ modified by hunnad,2007.12.13
		// 7. Check Audio Stream Started?
		SipCallGetAudioRunFlag(hCall, &nAudioStarted);	
		if(e_SIP_CALL_AUDIO_OPEN == nAudioStarted && 1 == bFastStartMedia)
		{
			SipCallSetAudioRunFlag(hCall, e_SIP_CALL_AUDIO_CLOSED);
			sipSoundClose((SipCall*)hCall);
		}
		result = SipCallGetAudioRunFlag(hCall, &nAudioStarted);	
		if(e_SIP_CALL_AUDIO_OPEN != nAudioStarted && 1 == bFastStartMedia)  
		{
			PCH_INFO pCh = NULL;
			pCh = &Board[pAppCh[chID].nBId].pCh[pAppCh[chID].nBCh];
			if(pCh->bEnableRtpEncrypt)
			{
				if (pEvent->pRequestMsg->call_id != NULL && pEvent->pRequestMsg->call_id->number != NULL)
				{
					enc_flag = 1;
					enc11_value = (UCHAR)pEvent->pRequestMsg->call_id->number[0];
				}
			}

			result = SipUtilsStartMediaStreams(pEvent, 0, 0, NULL, hCall, pLocalSDP, pRemoteSDP, enc_flag, enc11_value);
			if(e_SYNSIP_OK != result)
			{
				CbSipLogEx(ERR,"EC: start media fail in ProcessRecvOther18x(call=0x%x,chid=%04d)\n",hCall,chID);
				goto RECVRINGINGERR;
			}
		
			// 8. Transfer State for Call Object(Note: RINGBACK State!But Have Voice!)
			SipCallSetAutoDialResultAndState(hCall, e_SIP_CALL_STATE_SESSION_PROCEEDING, e_CALL_REASON_EVENT_SESSION_PROCEEDING, DIAL_SESSION_PROCEEDING, -1);
		//	SipCbSetAutoDialResult(chID, DIAL_ECHOTONE, -1);		
		//	SipCallSetCurrState(hCall,e_SIP_CALL_STATE_CONNECTED,e_CALL_REASON_LOCAL_RECVPROVRESP,ntTrue);
			if(pLocalSDP != NULL)
			{
				CbSynSipSDPFreeResource(pLocalSDP);
				pLocalSDP = NULL;
			}
			if(pRemoteSDP != NULL)
			{
				CbSynSipSDPFreeResource(pRemoteSDP);
				pRemoteSDP = NULL;
			}
			return e_SYNSIP_OK;
		}
	}
	
	if(pLocalSDP != NULL)
	{
		CbSynSipSDPFreeResource(pLocalSDP);
		pLocalSDP = NULL;
	}
	//+++start+++ added by ykf for DS-51027 客户使用SBO要实现两个功能 2017.01.03	
	if(pRemoteSDP != NULL)
	{
		SipCall *pCall = (SipCall*)hCall;
		if (Cfg.SipCfg.nDealMedia == 0)
		{
			if (pCall->pRemoteSDPInfo != NULL)
			{
				CbSynSipSDPFreeResource(pCall->pRemoteSDPInfo);
				pCall->pRemoteSDPInfo = NULL;
			}
			pCall->pRemoteSDPInfo = pRemoteSDP;
			pRemoteSDP = NULL;
		}
		else
		{
			CbSynSipSDPFreeResource(pRemoteSDP);
			pRemoteSDP = NULL;
		}
	}
	//+++end+++ added by ykf for DS-51027
	// +++End+++ modified by hunnad,2007.12.13

	// 8. Transfer State for Call Object
	// +++Start+++ modified by hunnad for autodialresult,2007.12.11
		SipCallSetAutoDialResultAndState(hCall,e_SIP_CALL_STATE_SESSION_PROCEEDING,e_CALL_REASON_EVENT_SESSION_PROCEEDING, DIAL_SESSION_PROCEEDING, -1);
	//SipCbSetAutoDialResult(chID, DIAL_ECHOTONE, -1);
	//SipCallSetCurrState(hCall,e_SIP_CALL_STATE_RINGBACK,e_CALL_REASON_LOCAL_RECVPROVRESP,ntTrue);	
	// +++End+++ modified by hunnad for autodialresult,2007.12.11
	return 0;


RECVRINGINGERR:
	// +++Start+++ modified by hunnad for autodialresult,2007.12.11
	if(-1 < chID)
	{
		SipCallClose(hCall, e_CALL_REASON_LOCAL_CANCEL, TRUE, DIAL_FAILURE, ATDL_IPOutOfResources, TRUE);
		//	SipCbSetAutoDialResult(chID, DIAL_FAILURE, ATDL_IPOutOfResources);
	}
	else
		SipCallClose(hCall, e_CALL_REASON_LOCAL_CANCEL, TRUE, -1, -1, FALSE);
	//	SipCallClose(hCall, e_CALL_REASON_LOCAL_CANCEL, ntTrue);
	// +++End+++ modified by hunnad for autodialresult,2007.12.11
	if(pLocalSDP != NULL)
	{
		CbSynSipSDPFreeResource(pLocalSDP);
		pLocalSDP = NULL;
	}
	if(pRemoteSDP != NULL)
	{
		CbSynSipSDPFreeResource(pRemoteSDP);
		pRemoteSDP = NULL;
	}
	return -1;	
}

int	ProcessRecv200(IN SynSipEventHandle hEvent)
{
	int 				result = 0;
	SynSipCallHandle	hCall = NULL;
	SipEvent*			pEvent  = (SipEvent*)hEvent;
	int					chID = -1;
	SipCallKey			objCallKey;	
	SynFormatMessage*	pAckResp = NULL;
	SynSDPMessage*		pLocalSDP = NULL;
	SynSDPMessage*		pRemoteSDP = NULL;
	char*				pDisplayname = NULL;
	char*				pSipUri = NULL;
	SipChannel*			pChObj = NULL;
	int					nIntranet = 1;//是否在同一个网段
	char*				pNatAddr = NULL;
	DWORD 				dwNatPort = 0;
	ESipCallAudioFlag	nAudioStarted = e_SIP_CALL_AUDIO_CLOSED;
	ULONG*				pdwNotifyDid = 0;	
	SynFormatMessage*	pNotify = NULL;
	ULONG				dwRtpPort = 0;
	int					bSDPinACK = 0;
	SipCall*			pCall = NULL;
	PCH_INFO			pCh=NULL; //add by wza for bargein
	osip_body_t*		pRemoteOrgSDP = NULL;//远端原始SDP消息added by dwf for DS-7229,2012.02.23
	SynSDPMedia*		pRemoteMed = NULL;
	SynSDPMedia*		pRemoteImageMed = NULL;
	SynSDPConnection*	pConn = NULL;
    char* 				att_field[T38_NULL] = {"T38FaxVersion:","T38MaxBitRate:","T38FaxRateManagement:","T38FaxUdpEC:"};
	char 				szAttValue[T38_NULL][20]={'\0'};
	WORD  				wAttValue[T38_NULL] = {0xff,0xff,0xff,0xff};
	char*				szTmp1; 
	char*				szTmp2;
	int 				nRemotePort;
	int 				nRemoteImagePort;
	int 				nPortDiffValue;
	int 				i;
	UCHAR				enc_flag = 0;
	UCHAR				enc11_value = 0;
	int 				nResult = 0;
	int					nIndex = -1;
	int					nFaxMode = 0;

	if(-1 == pEvent->nCallID && -1 == pEvent->nDialogID)
	{
		if (MSG_IS_RESPONSE_FOR (pEvent->pResponseMsg, "OPTIONS"))
		{
			if(ValidSipMsgHeader(pEvent, SIP_TO_HEADER))
			{
				CbSipLogEx(ERR, "EC: This is response Msg for OPTIONS[%s]\n",pEvent->pResponseMsg->to->url->host);
				if(g_vSendOptionInfo.size())
				{
			        vector<PSendOptionInfo>::iterator iter;
					char strTo[MAX_SIPIP_ADDR_LENGTH] = {'\0'};
					if(pEvent->pResponseMsg->to->url->port != NULL)
					{
						if (CbIsIPv6(pEvent->pResponseMsg->to->url->host))
						{
							if(atoi(pEvent->pResponseMsg->to->url->port) == 5060)
							{
								sprintf(strTo,"[%s]",pEvent->pResponseMsg->to->url->host);
							}
							else
							{
								sprintf(strTo,"[%s]:%d",pEvent->pResponseMsg->to->url->host,atoi(pEvent->pResponseMsg->to->url->port));
							}
						}
						else
						{
							if(atoi(pEvent->pResponseMsg->to->url->port) == 5060)
							{
								sprintf(strTo,"%s",pEvent->pResponseMsg->to->url->host);
							}
							else
							{
								sprintf(strTo,"%s:%d",pEvent->pResponseMsg->to->url->host,atoi(pEvent->pResponseMsg->to->url->port));
							}
						}
						
					}
					else
					{
						sprintf(strTo,"%s",pEvent->pResponseMsg->to->url->host);
					}
					for (iter = g_vSendOptionInfo.begin();iter != g_vSendOptionInfo.end(); iter++)
					{
						if (!strcmp((*iter)->szRemoteAddr, strTo))
						{
							if((*iter)->nFlag == 0)
								(*iter)->nRemoteStatus = 1;
							return 0;
						}
					}
				}

			}
			return 0;
		}
	}
	if(pEvent->nCallID<1 || pEvent->nDialogID<1)
	{
		CbSipLogEx(ERR, "EC: event is invalid in ProcessRecv200(cid=%d,did=%d)\n", pEvent->nCallID, pEvent->nDialogID);		
		return -1;
	}
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	// 1. Locate the Call Object
	objCallKey.nCID = pEvent->nCallID;
	objCallKey.nDID = pEvent->nDialogID;
	result = SipCallMgrFindActiveCallByKey(g_pSipCardMgr->hCallMgr, &objCallKey, FALSE, &hCall);
	if(0!=result || NULL==hCall)
	{
		CbSynSipMsgTerminatedCall(objCallKey.nCID, objCallKey.nDID);

		CbSipLogEx(ERR, "EC: locate call fail in ProcessRecv200\n");
		
		return -1;
	}
	pCall = (SipCall*)hCall;
	
	// 2. Locate the Channel Number
	result = SipCallMgrFindCh(g_pSipCardMgr->hCallMgr, hCall, &chID);
	if(0 != result)
	{
		CbSipLogEx(ERR, "EC: locate chid fail in ProcessRecv200(call=0x%x,chid=%04d)\n",hCall,chID);
		goto	RECV200ERR;
	}

	if (!ValidateAppCh(chID))
	{
		wErrorCode = C_ERROR_INVALID_APPCH;
		wsprintf(szSsmErrMsg, "Get the invalid appch!/n");		
		return -1;
	}

	
	nResult = SipChMgrFindCh(g_pSipCardMgr->hChMgr, chID, &pChObj);
	if (nResult != 0 || pChObj == NULL)
	{
		CbSipLogEx(ERR, "LC: channel(chid=%04d) is invalid in ProcessRecv200\n", chID);
		return -1;
	}

	//+++START+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21
	//清空300标记
	if (pChObj->nMultipleChoicesTag == 1)
	{
		pChObj->nMultipleChoicesTag = 0;
	}
	//+++END+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21


	// 3. Check the Refer Notify Progress
	if(pEvent->hAppBuffer != NULL) //本次呼叫需要Refer进程的通知消息
	{
		pdwNotifyDid = (ULONG*)(pEvent->hAppBuffer);
		
		result = CbSynSipMsgBuildNotifyInCall(*pdwNotifyDid,e_SIP_CALLIN_SUBCRSTATE_ACTIVE,&pNotify);
		if(NULL != pNotify)
		{
			CbSynSipMsgSetHeader(pNotify, "Event", "refer");
			CbSynSipMsgSetContentType(pNotify, "message/sipfrag");
			CbSynSipMsgSetMsgBody(pNotify, "SIP/2.0 200 OK", strlen("SIP/2.0 200 OK"));
			/* +++ start +++ modify by jince problem:Q5320-21 
			修改原因：bug26 呼叫转移以后notify消息一直存在，导致再次转移的时候失败这里应该向转移时候的dialog发送消息*/
			CbSynSipMsgSendRequestInCall(/*pEvent->nDialogID*/*pdwNotifyDid, pNotify);
			/* +++ end +++ 2012.10.15 */
		}
	}

	/*add by qiweiguang for sc-2411*/

	if (MSG_IS_RESPONSE_FOR (pEvent->pResponseMsg, "OPTIONS"))
	{
		CbSipLogEx(ERR, "EC: This 200 Ok is for OPTIONS[%s]\n",pEvent->pRequestMsg->cseq->method);
		pCall->IsOPTIONSRevResp = TRUE;
		pCall->IsSentOptions = FALSE;
		return 0;
	}
	/*add end*/
	
	// 4. Assigned "DID/Remote Name" to Call Object
	SipCallSetDialogID(hCall, pEvent->nDialogID);
	if(NULL != pEvent->pRequestMsg)
	{
		if(pEvent->pRequestMsg->from)
		{
			pDisplayname = pEvent->pRequestMsg->from->displayname;
			CbSynSipCommonConverSipURL(pEvent->pRequestMsg->from->url, &pSipUri);
			if(NULL != pSipUri)
			{
				SipCallSetCallerInfo(hCall, pDisplayname, pSipUri);
				CbSynSipCommonFreeResource(pSipUri);
			}

			/*add by qiweiguang for aj-142*/
			CbSynSipCommonConverSipURLEx(pEvent->pRequestMsg->from->url, &pSipUri);
			if(NULL != pSipUri)
			{
				SipCallSetCallerExInfo(hCall, pDisplayname, pSipUri);
				CbSynSipCommonFreeResource(pSipUri);
			}
		}
		if(pEvent->pRequestMsg->to)
		{
			pDisplayname = pEvent->pRequestMsg->to->displayname;
			CbSynSipCommonConverSipURL(pEvent->pRequestMsg->to->url, &pSipUri);
			if(NULL != pSipUri)
			{
				SipCallSetCalleeInfo(hCall, pDisplayname, pSipUri);
				CbSynSipCommonFreeResource(pSipUri);
			}
		}
	}


	// 5. Check SDP Context, Build ACK Message to Remote
	result = CbSynSipMsgBuildAckInCall(pEvent->nDialogID, &pAckResp);
	if(0 != result)
	{
		CbSipLogEx(ERR, "EC: cannot build ack in ProcessRecv200(callid=%s@%s)\n",pEvent->pResponseMsg->call_id->number,pEvent->pResponseMsg->call_id->host);
		goto	RECV200ERR;
	}

	if(pEvent->pRequestMsg != NULL)
	{
		pLocalSDP = CbSynSipSDPGetInfoFromMsg(pEvent->pRequestMsg);
	}
	if(pEvent->pResponseMsg != NULL)
	{
		pRemoteSDP = CbSynSipSDPGetInfoFromMsg(pEvent->pResponseMsg);
		if (pRemoteSDP != NULL)
		{
			pRemoteMed = CbSynSipSDPGetMediaInfo(pRemoteSDP);
			if(pRemoteMed != NULL)
				nRemotePort = atoi(pRemoteMed->m_port);
			
			pRemoteImageMed = CbSynSipSDPGetImageMediaInfo(pRemoteSDP);
			if(pRemoteImageMed != NULL)
				nRemoteImagePort = atoi(pRemoteImageMed->m_port);
		}
		//+++start+++ added by dwf for DS-7229,2012.02.27
		//远端原始SDP消息取得
		pRemoteOrgSDP = CbSynSipSDPGetOriginalInfoFromMsg(pEvent->pResponseMsg);
		if ((pRemoteOrgSDP != NULL) && pRemoteOrgSDP->body && (SipMsg4Ch[chID].bSendInviteComplete == false))  //如果是传真的话不需要进来
		{

			/* +++ start +++ add by jince problem:OS-4831 */
			if (pCall->szRemoteSDPMsg != NULL)
			{
				delete [] pCall->szRemoteSDPMsg;
				pCall->szRemoteSDPMsg = NULL;
			}
			pCall->szRemoteSDPMsg = new char[pRemoteOrgSDP->length + 1];
			
			if (pCall->szRemoteSDPMsg)
				memcpy((char*)(pCall->szRemoteSDPMsg), (char*)pRemoteOrgSDP->body, pRemoteOrgSDP->length);
			pCall->nRemotePort = nRemotePort;

			/* +++ end +++ 2014.4.11 */
		}
		/*+++ start +++ modify by jince problem:Q5315-32 修改原因：问题23*/
		if(pRemoteOrgSDP!=NULL)
		{
			pCall->nSDPLength = pRemoteOrgSDP->length;
		}
		/* +++ end +++ */
		//+++ end +++ added by dwf for DS-7229,2012.02.27
			
		if ((pRemoteOrgSDP != NULL) && pRemoteOrgSDP->body && SipMsg4Ch[chID].bSendInviteComplete == true && Board[pAppCh[pCall->nAppCh].nBId].pCh[pAppCh[pCall->nAppCh].nBCh].nFaxMode)
		{
			for(i=0; i<T38_NULL; i++)
			{
				if(!(szTmp1 = strstr(pRemoteOrgSDP->body,att_field[i])))
					continue;
				
				if(!(szTmp2 = strstr(szTmp1,"\r\n")))
					continue;
				
				if ((szTmp2 - szTmp1 - strlen(att_field[i])) < 20)
				{
					strncpy(szAttValue[i],szTmp1+strlen(att_field[i]), szTmp2-szTmp1-strlen(att_field[i]));
				}
			}
			CbSipLogEx(INFO1,"chid=%04d T38 attribute %s %s",pCall->nAppCh,att_field[0],&szAttValue[0][0]);
			CbSipLogEx(INFO1,"chid=%04d T38 attribute %s %s",pCall->nAppCh,att_field[1],&szAttValue[1][0]);
			CbSipLogEx(INFO1,"chid=%04d T38 attribute %s %s",pCall->nAppCh,att_field[2],&szAttValue[2][0]);
			CbSipLogEx(INFO1,"chid=%04d T38 attribute %s %s",pCall->nAppCh,att_field[3],&szAttValue[3][0]);
			
		#if defined(S905X_LINUX)
			if (pCh->SipMsg4Ch.bModifiedT38 == false)
			{
				S905X_T38_ATTR t38Attr;
				union s905x_ip_addr  inRemoteImageAddr;
				int nRemoteImageAddrVer = IP_VERSION_V4;
				
				if (pConn != NULL)
				{
// 					if (Cfg.SipCfg.nEnableIPv6 > 0)
// 					{
// 						inet_pton(AF_INET6, pConn->c_addr, &inRemoteImageAddr.ip6);
// 						nRemoteImageAddrVer = IP_VERSION_V6;
// 					}
// 					else
					{
						in_addr				TempRemoteImageAddr;
						inet_pton(AF_INET, pConn->c_addr, &TempRemoteImageAddr);
						inRemoteImageAddr.ip4.addr = TempRemoteImageAddr.s_addr;
					}
				}
				else
				{
					inRemoteImageAddr.ip4.addr = MAX_UINT32;
				}
				SetT38Attribute(pRemoteOrgSDP, inRemoteImageAddr, nRemoteImageAddrVer, pCall->nRemotePort, nRemoteImagePort, &t38Attr);
				t38Attr.uFaxDirection = pCh->uFaxDirection;
				HwModifyT38Attribute(pCall->nAppCh, &t38Attr);
				pCh->SipMsg4Ch.bModifiedT38 = true;
			}
		#else
			AttributeChange(szAttValue, wAttValue);

			//这里只需要把协商好的传真属性传递下去，本地传真端口号是不会变的，本地语音流端口号也不会变。

			HwModifyT38Attribute(pCall->nAppCh, wAttValue);
		#endif

		}
	}

	if(pLocalSDP==NULL && pRemoteSDP!=NULL) //Take SDP Body in ACK Message!
	{
		bSDPinACK = 1;

		if (SIPGetBoardType(GetBoardId(chID)) == SHN_32A_SIP)
		{	
			dwRtpPort = g_pSipCardMgr->pRTPPortRangeFor32A->GetPort(chID);			
			if(dwRtpPort > g_pSipCardMgr->pRTPPortRangeFor32A->GetMaxPort())
			{
				CbSipLogEx(ERR, "EC: usable port in ProcessRecv200(call=0x%x,port=%d)\n", hCall, dwRtpPort);
				goto	RECV200ERR;
			}
			pNatAddr = Cfg.SipCfg.szSipIP;
		} 
		else if (SIPGetBoardType(GetBoardId(chID)) == SHN_240B_SIP)
		{
			//dwRtpPort= CbSIP240GetRTPPort(GetBoardId(chID));  //wza tmp for looptest 
			dwRtpPort = g_pSipCardMgr->pRTPPortRangeFor2561B[GetBoardId(chID)]->GetPort(GetBChId(chID));		//changed by netwolf for sc-5993
			
			if (CbIsIPv6(pCall->szRemoteUri))
			{
				pNatAddr = Cfg.SipCfg.szSipIPV6Array[pChObj->nIPId];
			}
			else
			{
				nIntranet = JudgeStunIntranet(pEvent->pResponseMsg->to->url->host, Cfg.SipCfg.szSipIPArray[pChObj->nIPId], Cfg.SipCfg.szSubnetArray[pChObj->nIPId]); 
				if(1 == Cfg.SipCfg.nEnableNatArray[pChObj->nIPId] && Cfg.SipCfg.szMapIPArray[pChObj->nIPId] != '\0' && ValidSipMsgHeader(pEvent, SIP_TO_HEADER)  && (1 == Cfg.SipCfg.nAlwaysMapAddr || 0 == nIntranet))
				{
					pNatAddr = Cfg.SipCfg.szMapIPArray[pChObj->nIPId];
				}
				else
				{
					pNatAddr = Cfg.SipCfg.szSipIPArray[pChObj->nIPId];
				}
			}
		}

		//+++start+++ added by ykf for DS-51027 客户使用SBO要实现两个功能 2017.01.03
		if (Cfg.SipCfg.nDealMedia == 0)
		{//不处理媒体流，让2个终端直接通信
			result = CbSynSipMsgSetAudioSDP(pAckResp, pRemoteSDP);
		}
		//+++end+++ added by ykf for DS-51027
		else
		{
			result = CbSynSipSDPCompleteSdp(GetBoardId(chID), pEvent->nDialogID, pRemoteSDP, pNatAddr, dwRtpPort, pAckResp, pCall->nSrtpCryptoSize, pCall->srtpcrypto_generate);	
			pCall->nLocalSdpAudioPort = dwRtpPort;
		}

		if(0 != result)
		{
			CbSipLogEx(ERR, "EC: not complete ack in ProcessRecv200(call=0x%x)\n",hCall);
			goto	RECV200ERR;
		}

	}

	// 6. Get Audio Stream Started Flag, Closed it if Open
	SipCallGetAudioRunFlag(hCall, &nAudioStarted);	
	if((e_SIP_CALL_AUDIO_OPEN==nAudioStarted) && (NULL!=pRemoteSDP) /*&& (SipMsg4Ch[chID].bSendInviteComplete == false)*/)  //如果时传真的话就不用进来，错了如果是传真也需要重新绑定端口，只是session不要重建而已！
	{
		SipCallSetAudioRunFlag(hCall, e_SIP_CALL_AUDIO_CLOSED);
		sipSoundClose((SipCall*)hCall);
		//Sleep(20);		//Let's CPU Scheduler,来保证DSP的操作关闭
	}
	
	// 7. Get Audio Stream Started Flag, Open it if Closed
	SipCallGetAudioRunFlag(hCall, &nAudioStarted);	
	if(e_SIP_CALL_AUDIO_OPEN != nAudioStarted)
	{
		pCh = &Board[pAppCh[pCall->nAppCh].nBId].pCh[pAppCh[pCall->nAppCh].nBCh];
		if(pCh->bEnableRtpEncrypt)
		{
			if (pAckResp->call_id != NULL && pAckResp->call_id->number != NULL)
			{
				enc_flag = 1;
				enc11_value = (UCHAR)pAckResp->call_id->number[0];
			}
		}
		result = SipUtilsStartMediaStreams(pEvent, FALSE, bSDPinACK, pAckResp, hCall, pLocalSDP, pRemoteSDP, enc_flag, enc11_value);
//		result =0; //wza for sipp test
		if(0 != result)
		{
			CbSipLogEx(ERR, "EC: start media stream fail in ProcessRecv200(call=0x%x)\n", hCall);
			goto  RECV200ERR;
		}
	}

	// 8. 发送ACK消息，将这个操作放置在后面，可以保证re-INVITE操作的正确性
	
//	CbSipLogEx(0,"ch[%d] recv 200 OK for invite in A3 and send ack,callid=[%d].\n",pCall->nAppCh,pEvent->nCallID);// for sipp test

	result = CbSynSipMsgSendAckInCall(pEvent->nDialogID, pAckResp);
	if(0 != result)
	{
		CbSipLogEx(ERR, "EC: send ack fail in ProcessRecv200(call=0x%x)\n",hCall);
		goto	RECV200ERR_DOTFREESIPMESSAGE;
	}

	// 9. Transfer State for Call Object
	if(NULL != pLocalSDP)
	{
		CbSynSipSDPFreeResource(pLocalSDP);
		pLocalSDP = NULL;
	}

	pCh= &Board[pAppCh[chID].nBId].pCh[pAppCh[chID].nBCh]; 
	
	//+++start+++ added by ykf for DS-51027 客户使用SBO要实现两个功能 2017.01.03
	if(NULL != pRemoteSDP)
	{
		if (Cfg.SipCfg.nDealMedia == 0)
		{
			if (pCall->pRemoteSDPInfo != NULL)
			{
				CbSynSipSDPFreeResource(pCall->pRemoteSDPInfo);
				pCall->pRemoteSDPInfo = NULL;
			}
			pCall->pRemoteSDPInfo = pRemoteSDP;
			pRemoteSDP = NULL;
		}
		else
		{
			CbSynSipSDPFreeResource(pRemoteSDP);
			pRemoteSDP = NULL;
		}
	}
	if (pCall->bReIvt)
	{
		pCall->bReIvt = false;
		CbSipLogEx(INFO1,"%s ReIvt send 200OK\n",__FUNCTION__);
		SipChannel*			pSipCh = NULL;
		SynFormatMessage*	p2XXResp = NULL;

		SynSipCallHandle hBindhCall;
		SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nBindCh, &hBindhCall);
		if(e_SYNSIP_OK!=result || NULL==hBindhCall)
        {
         	CbSipLogEx(INFO1,"%s Operation Failure\n",__FUNCTION__);
			goto	RECV200ERR_DOTFREESIPMESSAGE;
			
        }
		SipCall *pBindCall = (SipCall*)hBindhCall;
		
		SmartLock smtLock(&csSipGlobalLock);
		smtLock.SLock();
		if(SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCh->nAppCh, &pSipCh) != 0)
		{
			CbSipLogEx(ERR, "LC: not found the channel in Recv 200OK(chid=%04d)\n",pCh->nAppCh);	
			//LeaveCriticalSection(&csSipGlobalLock);
			goto	RECV200ERR_DOTFREESIPMESSAGE;
		}

		if (CbIsIPv6(pCall->szRemoteUri))
		{
			pNatAddr = Cfg.SipCfg.szSipIPV6Array[pChObj->nIPId];
		}
		else
		{
			nIntranet = JudgeStunIntranet(pCall->szRemoteUri, Cfg.SipCfg.szSipIPArray[pChObj->nIPId], Cfg.SipCfg.szSubnetArray[pChObj->nIPId]); 
			if(1 == Cfg.SipCfg.nEnableNatArray[pChObj->nIPId] && Cfg.SipCfg.szMapIPArray[pChObj->nIPId] != '\0' && (1 == Cfg.SipCfg.nAlwaysMapAddr || 0 == nIntranet))
			{
				pNatAddr = Cfg.SipCfg.szMapIPArray[pChObj->nIPId];
			}
			else
			{
				pNatAddr = Cfg.SipCfg.szSipIPArray[pChObj->nIPId];
			}
		}
		if (pChObj->nSipTransportProtocol == 2)
		{
			dwNatPort = Cfg.SipCfg.dwSipTlsPort;
		}
		else
		{
			dwNatPort = Cfg.SipCfg.dwSipPortArray[pChObj->nPortId];
		}

		//reinvite 接收到200OK，转发一个200OK
		if(CbSynSipMsgBuildResp4Call(pBindCall->nTransactionID, 200, pNatAddr, dwNatPort, &p2XXResp) != 0)
		{
			if(p2XXResp!=NULL) 
			{
				CbSynSipMsgFree(p2XXResp);
				p2XXResp = NULL;
			}
			CbSipLogEx(ERR,  "Call: build 200 fail in ProcessRecv200(call=0x%x)\n", pBindCall);			
			goto	RECV200ERR_DOTFREESIPMESSAGE;
		}
		if (pCall->pRemoteSDPInfo != NULL)
		{
			result = CbSynSipMsgSetAudioSDP(p2XXResp, pCall->pRemoteSDPInfo);
			CbSynSipSDPFreeResource(pCall->pRemoteSDPInfo);
			pCall->pRemoteSDPInfo = NULL;
			if(0 != result)
			{
				if(p2XXResp!=NULL) 
				{
					CbSynSipMsgFree(p2XXResp);
					p2XXResp = NULL;
				}
				CbSipLogEx(ERR, "Call:ProcessRecv200 add SDP fail in make call(call=0x%x)\n",pBindCall);
				goto	RECV200ERR_DOTFREESIPMESSAGE;
			}
		}
		if(CbSynSipMsgSendResp4Call(pBindCall->nTransactionID, 200, p2XXResp) != 0)
		{
			if(p2XXResp!=NULL) 
			{
				CbSynSipMsgFree(p2XXResp);
				p2XXResp = NULL;
			}
			CbSipLogEx(ERR, "Call: send invite fail in ProcessRecv200(call=0x%x)\n", pBindCall);
			goto	RECV200ERR_DOTFREESIPMESSAGE;
		}
	}
	//+++end+++ added by ykf for DS-51027
	SetDetectBargeIn(pCh, TRUE);	//add by wza for bargein
	pCh->pCallOp->wCallStep = S_CALL_TALKING;

	//init SIP info DTMF buffer
	pCh->SipDTMF.dwSendInteval=0;
	pCh->SipDTMF.nDtmfSavePos=0;
	pCh->SipDTMF.nDtmfSendPos=0;
	memset(pCh->SipDTMF.szDtmfBuffer,'%',sizeof(pCh->SipDTMF.szDtmfBuffer));


	// +++Start+++ modified by hunnad for autodialresult,2007.12.11
		SipCallSetAutoDialResultAndState(hCall, e_SIP_CALL_STATE_CONNECTED, e_CALL_REASON_REMOTE_ACCEPTED,  DIAL_VOICE, -1);
	//	SipCbSetAutoDialResult(chID, DIAL_VOICE, -1);
	
	//	SipCallSetCurrState(hCall,e_SIP_CALL_STATE_CONNECTED,e_CALL_REASON_REMOTE_ACCEPTED,ntTrue);
	// +++End+++ modified by hunnad for autodialresult,2007.12.11

		//能进来，说明之前t38 reinvite没有发送成功，那么这个时候再尝试发一遍！
		if (SipMsg4Ch[chID].bConnect)
		{
			if (
				(pCh->nFaxMode == DETECTED_1100 && SipMsg4Ch[chID].nTdmDetectFaxTone == DETECTED_1100)
				|| (pCh->nFaxMode == DETECTED_2100 && SipMsg4Ch[chID].nTdmDetectFaxTone == DETECTED_2100)
				|| (pCh->nFaxMode == DETECTED_1100or2100 && SipMsg4Ch[chID].nTdmDetectFaxTone != 0)
				)
			{
#if defined(S905X_LINUX)
				SipFaxInvite(pCh);
#else
				SipFaxInvite(chID);
#endif
			}
		}

	
	return 0;


RECV200ERR:
	CbSynSipMessageFree(pAckResp);	//added by netwolf,此时需要释放SIP消息
	pAckResp = NULL;
RECV200ERR_DOTFREESIPMESSAGE:	//added by netwolf,此时不需要重复释放SIP消息
	if(NULL != pLocalSDP)
	{
		CbSynSipSDPFreeResource(pLocalSDP);
		pLocalSDP = NULL;
	}
	if(NULL != pRemoteSDP)
	{
		CbSynSipSDPFreeResource(pRemoteSDP);
		pRemoteSDP = NULL;
	}
	// +++Start+++ modified by hunnad for autodialresult,2007.12.11
	if(-1 < chID)
	{
		SipCallClose(hCall, e_CALL_REASON_LOCAL_CANCEL, TRUE, DIAL_FAILURE, ATDL_IPOutOfResources, TRUE);
		//SipCbSetAutoDialResult(chID, DIAL_FAILURE, ATDL_IPOutOfResources);
	}
	else
		SipCallClose(hCall, e_CALL_REASON_LOCAL_CANCEL, TRUE, -1, -1, FALSE);
	// +++End+++ modified by hunnad for autodialresult,2007.12.11
	
	return -1;
}


int	ProcessRecvErrResp(IN SynSipEventHandle  hEvent)
{
	int 				result = 0;
	SynSipCallHandle	hCall = NULL;
	SipCall*			pCall = NULL;
	SipEvent*			pEvent  = (SipEvent*)hEvent;
	int					chID = -1;
	BOOL			bIsFirstRecvResp = FALSE;
	ESipCallAudioFlag	nAudioStarted = e_SIP_CALL_AUDIO_CLOSED;
	SipCallKey			objCallKey;
	ULONG*		pdwNotifyDid = 0;	
	SynFormatMessage*	pNotify = NULL;
	SipChannel*			pSipCh = NULL;
	PCH_INFO			pCh=NULL; 
	BOOL				bRefer = FALSE;	//added by xudong for sc-6290, 2011.06.28
	char*				pNatAddr = NULL;
	DWORD				dwNatPort = 0;
	CbSipLogEx(INFO1, "A3:RecvErrResp\n");

	//+++start+++ modified by xudong for sc-6290, 2011.06.28
// 	if(pEvent->nCallID<1 || pEvent->nDialogID<1)
// 	{
// 		CbSipLogEx(ERR, "EC: event is invalid in ProcessRecvErrResp(cid=%d,did=%d)\n", pEvent->nCallID, pEvent->nDialogID);		
// 		return -1;
// 	}
// 	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
// 	{
// 		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
// 		return -1;
// 		
// 	}
	//+++ end +++ moidfied by xudong for sc-6290, 2011.06.28

	if(-1 == pEvent->nCallID && -1 == pEvent->nDialogID)
	{
		if (MSG_IS_RESPONSE_FOR (pEvent->pResponseMsg, "OPTIONS"))
		{
			if(ValidSipMsgHeader(pEvent, SIP_TO_HEADER))
			{
				CbSipLogEx(ERR, "EC: This is response Msg for OPTIONS[%s]\n",pEvent->pResponseMsg->to->url->host);
				if(g_vSendOptionInfo.size())
				{
			        vector<PSendOptionInfo>::iterator iter;
					char strTo[MAX_SIPIP_ADDR_LENGTH] = {'\0'};
					if(pEvent->pResponseMsg->to->url->port != NULL)
					{
						if (CbIsIPv6(pEvent->pResponseMsg->to->url->host))
						{
							if(atoi(pEvent->pResponseMsg->to->url->port) == 5060)
							{
								sprintf(strTo,"[%s]",pEvent->pResponseMsg->to->url->host);
							}
							else
							{
								sprintf(strTo,"[%s]:%d",pEvent->pResponseMsg->to->url->host,atoi(pEvent->pResponseMsg->to->url->port));
							}
						} 
						else
						{
							if(atoi(pEvent->pResponseMsg->to->url->port) == 5060)
							{
								sprintf(strTo,"%s",pEvent->pResponseMsg->to->url->host);
							}
							else
							{
								sprintf(strTo,"%s:%d",pEvent->pResponseMsg->to->url->host,atoi(pEvent->pResponseMsg->to->url->port));
							}
						}
					}
					else
					{
						sprintf(strTo,"%s",pEvent->pResponseMsg->to->url->host);
					}
					for (iter = g_vSendOptionInfo.begin();iter != g_vSendOptionInfo.end(); iter++)
					{
						if (!strcmp((*iter)->szRemoteAddr, strTo))
						{
							if((*iter)->nFlag == 0)
								(*iter)->nRemoteStatus = 1;
							return 0;
						}
					}
				}
			}
			return 0;
		}
	}
	//+++START+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21
	//先得到sipchannel 和 hCall 判断是否要进行300处理
	objCallKey.nCID = pEvent->nCallID;
	objCallKey.nDID = pEvent->nDialogID;
	result = SipCallMgrFindActiveCallByKey(g_pSipCardMgr->hCallMgr, &objCallKey, bIsFirstRecvResp, &hCall);
	if (0 == result && NULL != hCall)
	{
		if (0 == SipCallMgrFindCh(g_pSipCardMgr->hCallMgr, hCall, &chID))
		{
			if (chID >= 0)
			{
				if (0 == SipChMgrFindCh(g_pSipCardMgr->hChMgr, chID, &pSipCh))
				{
					if (pSipCh->nMultipleChoicesTag == 1)
					{
						if (ProcessMultipleChoices(pSipCh, hCall) == 0)
						{
							return 0;
						}
					}

				}
			}
		}
	}

	//+++END+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21



	// 1. 特殊4xx响应处理，包括487、401、407.
	if(NULL != pEvent->pResponseMsg)
	{
		CbSipLogEx(INFO3, "A3: RecvErrResp code=%d,callid=%s@%s\n",pEvent->pResponseMsg->status_code,pEvent->pResponseMsg->call_id->number,pEvent->pResponseMsg->call_id->host);
		switch(pEvent->pResponseMsg->status_code) 
		{
		case 401:	//INVITE需要认证
		case 407:
			objCallKey.nCID = pEvent->nCallID;
			objCallKey.nDID = pEvent->nDialogID;
			result = SipCallMgrFindActiveCallByKey(g_pSipCardMgr->hCallMgr, &objCallKey, bIsFirstRecvResp, &hCall);
			if(0!=result || NULL==hCall)
			{
				CbSynSipMsgTerminatedCall(objCallKey.nCID, objCallKey.nDID);
				CbSipLogEx(ERR, "EC: not found call in ProcessRecvErrResp at line %d\n",__LINE__);
				return -1;
			}
			pCall = (SipCall*)hCall;
			if(pCall && strlen(pCall->szRegUserName) > 0)
			{
				result = CbSynSipStackProcessRetryActionEx(hEvent,pCall->szRegUserName); //再次发送带认证信息的INVITE消息
				if(0 != result)
				{
					CbSynSipMsgTerminatedCall(pEvent->nCallID, pEvent->nDialogID);
					CbSipLogEx(ERR, "EC: process call authenoration(username %s) fail in ProcessRecvErrResp\n",pCall->szRegUserName);				
					return -1;
				}
				else
				{
					CbSipLogEx(INFO1, "EC: process call authenoration(username %s) ok in ProcessRecvErrResp\n",pCall->szRegUserName);
					return 0;
				}
			}
			else
			{
				result = CbSynSipStackProcessRetryAction(hEvent); //再次发送带认证信息的INVITE消息
				if(0 != result)
				{
					CbSynSipMsgTerminatedCall(pEvent->nCallID, pEvent->nDialogID);
					CbSipLogEx(ERR, "EC: process call authenoration fail in ProcessRecvErrResp\n");				
					return -1;
				}
				else
				{
					CbSipLogEx(INFO1, "EC: process call authenoration ok in ProcessRecvErrResp\n");
					return 0;
				}
			}
		//+++start+++ added by xudong for sc-6290, 2011.06.28
		case 415:
		case 486:
		case 488:
	    /* +++ start +++ add by jince problem:Q5315-32 问题7 如果是呼叫转移，收到4xx\5xx\6xx以后，需要向转移方发送notify消息*/
		case 480:
		case 403:
		/* +++ end ++++ */
		case 487:
			if(pEvent->hAppBuffer != NULL) //本次呼叫需要Refer进程的通知消息
			{
				CbSynSipMsgLock();
				pdwNotifyDid = (ULONG*)(pEvent->hAppBuffer);
				result = CbSynSipMsgBuildNotifyInCall(*pdwNotifyDid,e_SIP_CALLIN_SUBCRSTATE_ACTIVE,&pNotify);
				if(NULL != pNotify)
				{
					CbSynSipMsgSetHeader(pNotify, "Event", "refer");
					CbSynSipMsgSetContentType(pNotify, "message/sipfrag");
					/* +++ start +++ modify by jince problem:Q5315-32 问题7 如果是呼叫转移，收到4xx\5xx\6xx以后，需要向转移方发送notify消息*/
					//CbSynSipMsgSetMsgBody(pNotify, "SIP/2.0 488 Not Acceptable Here", strlen("SIP/2.0 488 Not Acceptable Here"));
					//CbSynSipMsgSetMsgBody(pNotify, "SIP/2.0 4xx", strlen("SIP/2.0 4xx"));
					char NtyHend[100];
					sprintf(NtyHend,"SIP/2.0 %d Not Acceptable Here",pEvent->pResponseMsg->status_code);
					CbSynSipMsgSetMsgBody(pNotify,NtyHend,strlen(NtyHend));
					/* +++ end +++ */
					result = CbSynSipMsgSendRequestInCall(pEvent->nDialogID, pNotify);
					if(0 != result)							
						CbSipLogEx(ERR, "EC: process refer fail,send notify fail\n");	
				}
				CbSynSipMsgUnLock();
				
				bRefer = TRUE;
			}
		//+++ end +++ added by xudong for sc-6290, 2011.06.28
		}
	}
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	// 2. Locate Active Call Object 
	objCallKey.nCID = pEvent->nCallID;
	objCallKey.nDID = pEvent->nDialogID;
	//bIsFirstRecvResp = (objCallKey.nDID>0) ? TRUE : FALSE; //某些UAS会不发送1xx直接发送错误响应	//masked by xudong for sc-6290, 2011.07.13
	//+++start+++ added by xudong for sc-6290, 2011.07.13
	/* +++ start +++ add by jince problem:DS-13417 修改原因：收到4xx和5xx等错误消息，按照callid查询 */
/*
	if (!bRefer)	//如果不是REFER，则按正常情况查询，否则，只按照REFER的CALL-ID来查询
	{
		bIsFirstRecvResp = (objCallKey.nDID>0) ? TRUE : FALSE; //某些UAS会不发送1xx直接发送错误响应
	}*/
	/* +++ end +++ */
	//+++ end +++ added by xudong for sc-6290, 2011.07.13
	result = SipCallMgrFindActiveCallByKey(g_pSipCardMgr->hCallMgr, &objCallKey, bIsFirstRecvResp, &hCall);
	if(0!=result || NULL==hCall)
	{
		CbSynSipMsgTerminatedCall(objCallKey.nCID, objCallKey.nDID);
		CbSipLogEx(ERR, "EC: not found call in ProcessRecvErrResp\n");
		return -1;
	}	
	//+++start+++ added by xudong for sc-6290, 2011.07.13
	//判断4xx是否是针对REFER的回复
	//是则在此改变hCall的ReferState 并且 return 0
	//否则直接往下执行
	if (MSG_IS_RESPONSE_FOR (pEvent->pResponseMsg, "REFER"))
	{
		CbSipLogEx(INFO3,"A3: come in MSG_IS_RESPONSE_FOR refer\n");
		CbSipLogEx(ERR, "EC: This ErrResp is for REFER[%s]\n",pEvent->pRequestMsg->cseq->method);
		result = SipCallSetReferState(hCall,e_SIP_REFER_STATE_FAIL);
		if(0 != result)
		{
			CbSipLogEx(ERR,"SipCallSetReferState failure,%d\n",e_SIP_REFER_STATE_FAIL);				
			return -1;	
		}
		else
			CbSipLogEx(INFO3,"SipCallSetReferState succesful,%d\n",e_SIP_REFER_STATE_FAIL);
		return 0;
	}
	//+++ end +++ added by xudong for sc-6290, 2011.07.13

	// 3. Locate Channel Number from Call Object
	result = SipCallMgrFindCh(g_pSipCardMgr->hCallMgr, hCall, &chID);
	if(0!=result || 0>chID)
	{
		// +++Start+++ modified by hunnad for autodialresult,2007,12,11
		SipCallClose(hCall, e_CALL_REASON_REMOTE_REJECT, TRUE, -1, -1, FALSE);
		// +++End+++ modified by hunnad for autodialresult,2007,12,11
		CbSipLogEx(ERR, "EC: not found chid in ProcessRecvErrResp(call=0x%x)\n", hCall);
		return -1;
	}

	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, chID, &pSipCh);
	if(0 != result)
	{
		CbSipLogEx(ERR, "EC: not found channel in ProcessRecvErrResp(call=0x%x,chid=%04d)\n",hCall,chID);
		return -1;
	}

	// 4. Get Call's Audio Stream Started Flag
	SipCallGetAudioRunFlag(hCall, &nAudioStarted);	
	if(e_SIP_CALL_AUDIO_OPEN == nAudioStarted)
	{
		SipCallSetAudioRunFlag(hCall, e_SIP_CALL_AUDIO_CLOSED);
		sipSoundClose((SipCall*)hCall);
		//Sleep(20);
	}

	// +++Start+++ modified by hunnad for autodialresult,2007.12.11
	// 5. Transfer State
	pCh= &Board[pAppCh[chID].nBId].pCh[pAppCh[chID].nBCh]; 
	pCh->pCallOp->wCallStep = S_CALL_PENDING;
	pSipCh->nSipPendingReason = IP_REMOTE_REJECT;
	// gb add for get reject reson
	if(NULL != pEvent->pResponseMsg) 
         SipCallSetAutoDialResultAndState(hCall, e_SIP_CALL_STATE_PENDING, e_CALL_REASON_REMOTE_REJECT, DIAL_FAILURE, pEvent->pResponseMsg->status_code); 
      else 
      	  SipCallSetAutoDialResultAndState(hCall, e_SIP_CALL_STATE_PENDING, e_CALL_REASON_REMOTE_REJECT, DIAL_FAILURE, ATDL_IPBeenRefused);
	//SipCallSetAutoDialResultAndState(hCall, e_SIP_CALL_STATE_PENDING, e_CALL_REASON_REMOTE_REJECT, DIAL_FAILURE, ATDL_IPBeenRefused);
	//SipCbSetAutoDialResult(chID, DIAL_FAILURE, ATDL_IPBeenRefused);
	//SipCallSetCurrState(hCall,e_SIP_CALL_STATE_PENDING,e_CALL_REASON_REMOTE_REJECT,ntTrue);
	// +++End+++ modified by hunnad for autodialresult,2007.12.11
	
	return 0;
}


//关闭Call的语音通道，状态迁移到挂起
int	ProcessClosed(IN SynSipEventHandle hEvent,IN BOOL isTimeout)
{
	int 				result = 0;
	SynSipCallHandle	hCall = NULL;
	SipEvent*			pEvent  = (SipEvent*)hEvent;
	SipCallKey			objCallKey;
	SipChannel*			pSipCh = NULL;
	int					chID = -1;	
	ESipCallState		eState = e_SIP_CALL_STATE_UNDEFINED;
	ESipCallDire		eDirect = e_SIP_DIRECTION_UNDEFINED;
	ESipCallAudioFlag	nAudioStarted = e_SIP_CALL_AUDIO_CLOSED;	
	ESipCallStateChgRs	eStateChgRs = e_CALL_REASON_UNDEFINED;
	PCH_INFO			pCh=NULL;
	if(pEvent->nCallID < 1)
	{
		CbSipLogEx(ERR, "EC: event is invalid in ProcessClosed(cid=%d)\n",pEvent->nCallID);
		return -1;
	}
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	// 1. Locate Call Object
	objCallKey.nCID = pEvent->nCallID;
	objCallKey.nDID = pEvent->nDialogID;
	result = SipCallMgrFindActiveCallByKey(g_pSipCardMgr->hCallMgr, &objCallKey, FALSE, &hCall);
	if(0!=result || NULL==hCall)
	{
		CbSipLogEx(ERR, "EC: locate active call fail in ProcessClosed\n");
		return -1;
	}


	// 2. Found Channel Number from Call Object
	result = SipCallMgrFindCh(g_pSipCardMgr->hCallMgr, hCall, &chID);
	if(0!=result || 0>chID)
	{
		CbSipLogEx(ERR, "EC: not found chid in ProcessClosed(call=0x%x)\n",hCall);
		return -1;
	}

	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, chID, &pSipCh);
	if(0 != result)
	{
		CbSipLogEx(ERR, "EC: not found channel in ProcessClosed(call=0x%x,chid=%04d)\n",hCall,chID);
		return -1;
	}

	pCh= &Board[pAppCh[chID].nBId].pCh[pAppCh[chID].nBCh]; 


	//+++START+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21
	//清空300标记
	if (pSipCh->nMultipleChoicesTag == 1)
	{
		pSipCh->nMultipleChoicesTag = 0;
	}
	//+++END+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21

	//3.stop record and play if remote hangup
	SipCbStopRecAndPlayOnRemoteHangup(chID);


	// 4. Check Audio Stream Started Flag
	SipCallGetAudioRunFlag(hCall, &nAudioStarted);	
	if(e_SIP_CALL_AUDIO_OPEN == nAudioStarted)
	{
		SipCallSetAudioRunFlag(hCall, e_SIP_CALL_AUDIO_CLOSED);
		//HwDeActiveRtpSession(pCh->nBId,pCh->nAppCh);
		sipSoundClose((SipCall*)hCall);
		//Sleep(20);
	}


	// 5. Get the "State/Direction" from Call Object
	SipCallGetCurrState(hCall, &eState, FALSE);
	SipCallGetDirection(hCall, &eDirect);

		/*add by qiweiguang for sc-2325*/
	SipCallSetReferState(hCall,e_SIP_REFER_STATE_IDLE);
	/*add end*/
	// 6. Check the Event Timeout Paramer
	if(TRUE == isTimeout) //超时是因为用户摘机引起的
	{		
		if(e_SIP_DIRECTION_OUTGOING == eDirect)
		{
			// +++Start+++ modified by hunnad for autodialresult,2007.12.11
			eStateChgRs = e_CALL_REASON_WAIT200_TIMEOUT;
			pSipCh->nSipPendingReason = IP_DIAL_TIMEOUT;
			pCh->pCallOp->wCallStep = S_CALL_PENDING;
			SipCallSetAutoDialResultAndState(hCall,
				e_SIP_CALL_STATE_PENDING, 
				e_CALL_REASON_WAIT200_TIMEOUT,
				DIAL_FAILURE,
				ATDL_WaitRemotePickupTimeout);
			return 0;
			// +++End+++ modified by hunnad for autodialresult,2007.12.11
		}
		else
		{
			eStateChgRs = e_CALL_REASON_WAITUSER_TIMEOUT;

			// 被叫端等待用户摘机失败，不回到挂起直接复位 @2007.6.29
			result = SipUtilsCallDetachWithChannel(pSipCh, e_SIP_CALL_STATE_IDLE, eStateChgRs, -1, -1, FALSE);
			if(0 != result)
			{
				CbSipLogEx(ERR, "EC: deatch fail in timeout(call=0x%x,chid=%04d)\n",hCall,pSipCh->dwID);
				return -1;
			}
			else
			{
				CbSynSipEventReportHangup((void*)hCall);
				return 0;
			}
			// Add it End @2007.6.29
		}
	}
	else
	{
		eStateChgRs = e_CALL_REASON_REMOTE_CLOSED;
	
		// 设置自动拨号失败原因
		if( e_SIP_CALL_STATE_CONNECTED == eState && e_SIP_DIRECTION_OUTGOING == eDirect )
		{
			// +++Start+++ modified by hunnad for autodialresult,2007.12.11
			pCh->pCallOp->wCallStep = S_CALL_PENDING;
			pSipCh->nSipPendingReason = IP_REMOTE_CLOSE;
			SipCallSetAutoDialResultAndState(hCall,
											e_SIP_CALL_STATE_PENDING, 
											eStateChgRs,
											DIAL_STANDBY,
											-1);
			
			return 0;
			// +++End+++ modified by hunnad for autodialresult,2007.12.11
		}

		// 被叫端收到主叫CANCEL，不回到挂起直接复位 @2007.6.29
		if(e_SIP_CALL_STATE_RINGING == eState)
		{
			result = SipUtilsCallDetachWithChannel(pSipCh, e_SIP_CALL_STATE_IDLE, eStateChgRs, -1, -1, FALSE);
			if(0 != result)
			{
				CbSipLogEx(ERR, "EC: deatch fail in ProcessClosed(call=0x%x,chid=%04d)\n",hCall,pSipCh->dwID);
				return  -1;
			}
			else
			{
				CbSynSipEventReportHangup((void*)hCall);
				return 0;
			}
		}
		// Add it End @2007.6.29
	}

	// 7. Transfer State for Call Object
	// +++Start+++ modified by hunnad for autodialresult,2007.12.17
	pCh->pCallOp->wCallStep = S_CALL_PENDING;
	if(TRUE == isTimeout)
	{
		pSipCh->nSipPendingReason = IP_DIAL_TIMEOUT;

	}
	else
	{
		pSipCh->nSipPendingReason = IP_REMOTE_CLOSE;
	}
	SipCallSetCurrState(hCall, e_SIP_CALL_STATE_PENDING, eStateChgRs, TRUE);
	//CbSipLogEx(0,"ch[%d] hangup!!\n",pSipCh->dwID); //for sipp test

	// +++End+++ modified by hunnad for autodialresult,2007.12.17
	pCh->SipMsg4Ch.bSendInviteComplete = false;
	pCh->SipMsg4Ch.bConnect = false;
	pCh->SipMsg4Ch.bModifiedT38 = false;
	pCh->SipMsg4Ch.bFaxStat = false;

	return 0;
}

/*add by qiweiguang for sc-2411*/
//由于与对方失去联系，挂起
int	OptionsHangup(int  iAppCh)
{
	int 				result = 0;
	SynSipCallHandle	hCall = NULL;
	int					chID = -1;	
	ESipCallState		eState = e_SIP_CALL_STATE_UNDEFINED;
	ESipCallAudioFlag	nAudioStarted = e_SIP_CALL_AUDIO_CLOSED;	
	ESipCallStateChgRs	eStateChgRs = e_CALL_REASON_UNDEFINED;
	SipChannel*			pSipCh = NULL;
	PCH_INFO			pCh=NULL;
	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	// 1. Locate Call Object

	result = SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr,iAppCh,&hCall);
	if(0 != result || NULL == hCall)
	{
		CbSipLogEx(ERR, "EC: locate active call fail in OptionsHangup\n");
		return -1;
	}


	// 2. Found Channel Number from Call Object
	result = SipCallMgrFindCh(g_pSipCardMgr->hCallMgr, hCall, &chID);
	if( 0!= result || 0 > chID)
	{
		CbSipLogEx(ERR, "EC: not found chid in OptionsHangup(call=0x%x)\n",hCall);
		return -1;
	}

	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, chID, &pSipCh);
	if(0 != result)
	{
		CbSipLogEx(ERR, "EC: not found channel in OptionsHangup(call=0x%x,chid=%04d)\n",hCall,chID);
		return -1 ;
	}

	//3.stop record and play if remote hangup
	SipCbStopRecAndPlayOnRemoteHangup(chID);


	// 4. Check Audio Stream Started Flag
	SipCallGetAudioRunFlag(hCall, &nAudioStarted);	
	if(e_SIP_CALL_AUDIO_OPEN == nAudioStarted)
	{
		SipCallSetAudioRunFlag(hCall, e_SIP_CALL_AUDIO_CLOSED);
		sipSoundClose((SipCall*)hCall);
		//Sleep(20);
	}


	// 5. Get the "State" from Call Object
	SipCallGetCurrState(hCall, &eState, FALSE);

	eStateChgRs = e_CALL_REASON_REMOTE_CLOSED;

	pCh= &Board[pAppCh[chID].nBId].pCh[pAppCh[chID].nBCh]; 
	pCh->pCallOp->wCallStep = S_CALL_PENDING;
	pSipCh->nSipPendingReason = IP_REMOTE_CRASH;	
	if( e_SIP_CALL_STATE_CONNECTED == eState)
	{
		SipCallSetAutoDialResultAndState(hCall,
										e_SIP_CALL_STATE_PENDING, 
										eStateChgRs,
										DIAL_STANDBY,
										-1);

	}

	return 0;
}
/*add end*/

int	ProcessReleased(IN SynSipEventHandle  hEvent)
{
	int 				result = 0;
	SipCallKey			objCallKey;
	SynSipCallHandle	hCall = NULL;
	SipEvent*			pEvent  = (SipEvent*)hEvent; 
	SipChannel*			pSipCh = NULL;
	int					chID = -1;
	BOOL				isActiveObj	= TRUE;
	BOOL				bAutoToIdle = TRUE;
	ESipCallAudioFlag	nAudioStarted = e_SIP_CALL_AUDIO_CLOSED;
	ESipCallState		eState = e_SIP_CALL_STATE_UNDEFINED;
	PCH_INFO			pCh=NULL;

	// 1. The Event is Spring by SsmHangup
	if(pEvent->nCallID < 1)
	{
		if(NULL != pEvent->hAppBuffer)
		{
			hCall = (SynSipCallHandle)pEvent->hAppBuffer;
			SipCallMgrDeletePendingCall(g_pSipCardMgr->hCallMgr, hCall);			
			CbSipLogEx(INFO1, "EC: del pending call ok in ProcessReleased\n");
			return 0;
		}
		else
		{
			CbSipLogEx(ERR, "EC: invalid event in ProcessReleased\n");
			return -1;
		}
	}	
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	// 2. Locate Call Object from Call Manager
	objCallKey.nCID = pEvent->nCallID;
	objCallKey.nDID = pEvent->nDialogID;
	result = SipCallMgrFindActiveCallByKey(g_pSipCardMgr->hCallMgr, &objCallKey, TRUE, &hCall);
	if(-1 == result)
	{
		result = SipCallMgrFindActiveCallByKey(g_pSipCardMgr->hCallMgr, &objCallKey, FALSE, &hCall);
		if(0 != result || NULL == hCall)
			isActiveObj = FALSE; 
	}
	

	if(isActiveObj)
	{
		result = SipCallGetHangupFlag(hCall, &bAutoToIdle);
		if(0 != result)
		{
			CbSipLogEx(ERR, "EC: get flag fail in ProcessReleased(call=0x%x)\n",hCall);
			return -1;
		}
		
		result = SipCallMgrFindCh(g_pSipCardMgr->hCallMgr, hCall, &chID);
		if(0!=result || 0>chID)
		{
			CbSipLogEx(ERR, "EC: not found chid in ProcessReleased(call=0x%x)\n",hCall);			
			return -1;
		}

		

		result = SipCallGetAudioRunFlag(hCall, &nAudioStarted);	
		if(e_SIP_CALL_AUDIO_OPEN == nAudioStarted) // Note: bug? The Audio must is Closed
		{
			SipCallSetAudioRunFlag(hCall, e_SIP_CALL_AUDIO_CLOSED);
			sipSoundClose((SipCall*)hCall);
			//Sleep(20);
		}
		
		result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, chID, &pSipCh);
		if(0 != result)
		{
			CbSipLogEx(ERR, "EC: not found channel in ProcessReleased(call=0x%x,chid=%04d)\n",hCall,chID);
			return -1 ;
		}
		//+++START+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21
		//清空300标记
		if (pSipCh->nMultipleChoicesTag == 1)
		{
			pSipCh->nMultipleChoicesTag = 0;
		}
		//+++END+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21
		
		// +++Start+++ modified by hunnad for autodialresult,2007.12.11
		result = SipCallGetCurrState(hCall, &eState, FALSE);
		if(FALSE == bAutoToIdle)
		{
			if(-1 == pSipCh->nSipPendingReason)
			{
				pCh= &Board[pAppCh[chID].nBId].pCh[pAppCh[chID].nBCh]; 
				pCh->pCallOp->wCallStep = S_CALL_PENDING;
				if(e_SIP_CALL_STATE_DIALING == eState)
					pSipCh->nSipPendingReason = IP_INVITE_NORESPONSE;
				else
					pSipCh->nSipPendingReason = IP_DIAL_TIMEOUT;
			}
			if(e_SIP_CALL_STATE_DIALING == eState)
			{
				SipCallSetAutoDialResultAndState(hCall,e_SIP_CALL_STATE_PENDING,e_CALL_REASON_LOCAL_CLOSED, DIAL_FAILURE, ATDL_IPInvalidPhonum);

			}
			else
			{
				//+++start+++ added by netwolf 振铃状态无法直接切换到pengding，这会导致上层一直无法获取状态改变事件
				if(e_SIP_CALL_STATE_RINGING == eState
					|| pSipCh->nSipPendingReason == PEND_WaitBckStpMsg && e_SIP_CALL_STATE_PENDING == eState
					)
					SipCallSetCurrState(hCall,e_SIP_CALL_STATE_IDLE,e_CALL_REASON_LOCAL_CLOSED, TRUE);
				else
				//+++ end +++ added by netwolf 振铃状态无法直接切换到pengding，这会导致上层一直无法获取状态改变事件
					SipCallSetCurrState(hCall,e_SIP_CALL_STATE_PENDING,e_CALL_REASON_LOCAL_CLOSED, TRUE);
			}
			CbSipLogEx(INFO1, "EC: wait user hangup in ACTIVE(call=0x%x)\n", hCall);
			return e_SYNSIP_OK;
			
			//SipCbSetAutoDialResult(chID, DIAL_FAILURE, ATDL_IPInvalidPhonum);
		}
		
		if(e_SIP_CALL_STATE_DIALING == eState)
		{
			SipCbSetAutoDialResult(chID, DIAL_FAILURE, ATDL_IPInvalidPhonum);
		}
		
		//			if(ntFalse == bAutoToIdle)
		//			{
		//				SipCallSetCurrState(hCall,e_SIP_CALL_STATE_PENDING,e_CALL_REASON_LOCAL_CLOSED,ntTrue);
		//				CbSipLogEx(INFO1, "EC: wait user hangup in ACTIVE(call=0x%x)\n", hCall);
		//				return e_SYNSIP_OK;
		//			}
		// +++End+++ modified by hunnad for autodialresult,2007.12.11
		
		SipChSetCurrentState(pSipCh, e_SIP_CHANNEL_IDLE, TRUE);
		
		SipCallMgrDeleteActiveCallByHandle(g_pSipCardMgr->hCallMgr, hCall);
		
		CbSipLogEx(INFO1, "EC: del a-call ok in ProcessReleased(chid=%04d)\n",chID);
	}
	else
	{
		result = SipCallMgrFindPendingCall(g_pSipCardMgr->hCallMgr, objCallKey.nCID, &hCall);
		if(0!=result || NULL==hCall)
		{
			CbSipLogEx(ERR, "EC: not found p-call in ProcessReleased\n");
			return -1;
		}

		//+++START+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21
		if (SipCallMgrFindCh(g_pSipCardMgr->hCallMgr, hCall, &chID) == 0)
		{
			//清空300标记
			if (0 == SipChMgrFindCh(g_pSipCardMgr->hChMgr, chID, &pSipCh))
			{
				if (pSipCh->nMultipleChoicesTag == 1)
				{
					pSipCh->nMultipleChoicesTag = 0;
				}
			}

		}
		//+++END+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21

		SipCallMgrDeletePendingCall(g_pSipCardMgr->hCallMgr, hCall);
		CbSipLogEx(INFO1, "EC: del p-call ok in ProcessReleased\n");
	}
	
	return 0; 
}


int ProcessRecvNewMsgInCall(IN SynSipEventHandle hEvent)
{
	int 				result = 0,nIntranet = 1;
	SipEvent*			pEvent  = (SipEvent*)hEvent;
	SynSipCallHandle	hCall = NULL;
	SipCallKey			objCallKey;
	char				szLocalIdentity[MAX_SIPIP_ADDR_LENGTH];
	char*				pNatAddr = NULL;
	DWORD				dwNatPort = 0;
	SipCall*			pCall = NULL;
	SipChannel*			pChObj = NULL;
	SynSDPMessage*		pRemoteSDP = NULL;
	SynSDPMessage*      pLocalSDP = NULL; 
	int 				dwRtpPort = 0;
	int					i= 0;


	if(NULL == pEvent->pRequestMsg)
	{
		CbSipLogEx(ERR, "EC: invalid event handle in ProcessRecvNewMsgInCall\n");		
		return -1;
	}

	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	objCallKey.nCID = pEvent->nCallID;
	result = SipCallMgrFindActiveCallByKey(g_pSipCardMgr->hCallMgr, &objCallKey, FALSE, &hCall);
	if(0 != result || NULL == hCall)
	{
		CbSipLogEx(WARN, "EC: not found active call in ProcessRecvNewMsgInCall\n");
		//add by wza for send 200 OK to notify
		result = SipCallMgrFindPendingCall(g_pSipCardMgr->hCallMgr, objCallKey.nCID, &hCall);
		if(0 != result || NULL == hCall)
		{
			CbSipLogEx(ERR, "EC: not found pending call in ProcessRecvNewMsgInCall\n");
			return -1;
		}
	}	
	pCall = (SipCall*)hCall;
	result= SipChMgrFindCh(g_pSipCardMgr->hChMgr, pCall->nAppCh, &pChObj);
	if(result!=0 || pChObj==NULL)
	{
		CbSipLogEx(ERR, "LC: channel(chid=%04d) is invalid in ProcessRecvNewMsgInCall\n",pCall->nAppCh);
		return -1;
	}
	
	//这段代码所有请求都需要，否则在回复200ok时会出现0.0.0.0地址！
	osip_via_t *via = NULL;
	via = (osip_via_t *)CbSynSipCommonListGetElement(&pEvent->pRequestMsg->vias, 0);
	if (via != NULL)
	{
		if (CbIsIPv6(via->host))
		{
			pNatAddr = Cfg.SipCfg.szSipIPV6Array[pChObj->nIPId];
		}
		else
		{
			nIntranet = JudgeStunIntranet(via->host, Cfg.SipCfg.szSipIPArray[pChObj->nIPId], Cfg.SipCfg.szSubnetArray[pChObj->nIPId]);
			if(1 == Cfg.SipCfg.nEnableNatArray[pChObj->nIPId] && Cfg.SipCfg.szMapIPArray[pChObj->nIPId] != '\0' && (1 == Cfg.SipCfg.nAlwaysMapAddr || 0 == nIntranet))
			{
				pNatAddr = Cfg.SipCfg.szMapIPArray[pChObj->nIPId];
			}
			else
			{
				pNatAddr = Cfg.SipCfg.szSipIPArray[pChObj->nIPId];
			}
		}
	}
	else
	{
		if(1 == Cfg.SipCfg.nEnableNatArray[pChObj->nIPId] && Cfg.SipCfg.szMapIPArray[pChObj->nIPId] != '\0' && 1 == Cfg.SipCfg.nAlwaysMapAddr)
		{
			pNatAddr = Cfg.SipCfg.szMapIPArray[pChObj->nIPId];
		}
		else
		{
			pNatAddr = Cfg.SipCfg.szSipIPArray[pChObj->nIPId];
		}
	}

	if (pChObj->nSipTransportProtocol == 2)
	{
		dwNatPort = Cfg.SipCfg.dwSipTlsPort;
	}
	else
	{
		dwNatPort = Cfg.SipCfg.dwSipPortArray[pChObj->nPortId];
	}

	if(MSG_IS_REFER(pEvent->pRequestMsg)) //呼叫转移REFER
	{	
		if( (pEvent->nCallID>0) && (pEvent->nDialogID>0) )
		{
			SynFormatMessage*		pAnswer = NULL;
			SynFormatMessage*		pNotify = NULL;
			SynFormatStrHeader*		pRetryTo = NULL;
			SynFormatStrHeader*     pRetredBy = NULL;
			int				chID = -1;
			SipChannel*				pCh = NULL;
			SynSipCallHandle		hCall = NULL;
			PCH_INFO				pChInfo = NULL;
			ESipCallAudioFlag		nAudioStarted = e_SIP_CALL_AUDIO_CLOSED;
			
			
			CbSynSipMsgLock();
			result = CbSynSipMsgBuildResp4Call(pEvent->nTransID, 202, pNatAddr, dwNatPort, &pAnswer);
			if(0 != result)
			{
				CbSynSipMsgUnLock();
				CbSipLogEx(ERR, "EC: process refer fail,build response fail\n");
				return result;	
			}
			result = CbSynSipMsgSendResp4Call(pEvent->nTransID, 202, pAnswer);
			if(0 != result)
			{
				CbSynSipMsgUnLock();
				CbSipLogEx(ERR, "EC: process refer fail,send response fail\n");
				return result;	
			}
			CbSynSipMsgUnLock();


			CbSynSipMsgLock();				
			result = CbSynSipMsgBuildNotifyInCall(pEvent->nDialogID,e_SIP_CALLIN_SUBCRSTATE_ACTIVE,&pNotify);
			if(0 != result)
			{
				CbSynSipMsgUnLock();
				CbSipLogEx(ERR, "EC: process refer fail,build notify fail\n");
				return result;	
			}

			CbSynSipMsgSetHeader(pNotify, "Event", "refer");
			CbSynSipMsgSetContentType(pNotify, "message/sipfrag");
			CbSynSipMsgSetMsgBody(pNotify, "SIP/2.0 100 Trying", strlen("SIP/2.0 100 Trying"));
			result = CbSynSipMsgSendRequestInCall(pEvent->nDialogID, pNotify);
			if(0 != result)
			{
				CbSynSipMsgUnLock();
				CbSipLogEx(ERR, "EC: process refer fail,send notify fail\n");
				return result;	
			}
			CbSynSipMsgUnLock();

			//抛一个事件给上层
			EventFilter(E_CHG_ChState, pCall->nAppCh, S_CALL_REFER);

			objCallKey.nCID = pEvent->nCallID;
			objCallKey.nDID = pEvent->nDialogID;
			result = SipCallMgrFindActiveCallByKey(g_pSipCardMgr->hCallMgr, &objCallKey, TRUE, &hCall);
			if(0 != result || NULL == hCall)
			{
				CbSipLogEx(ERR, "EC: process refer fail,not found active call\n");
				return -1;
			}

			result = SipCallMgrFindCh(g_pSipCardMgr->hCallMgr, hCall, &chID);
			if(0!=result || 0>chID)
			{
				CbSipLogEx(ERR,"EC: process refer fail,not found chid(call=0x%x)\n",hCall);
				return -1;
			}


			result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, chID, &pCh);
			if(0 != result)
			{
				CbSipLogEx(ERR,"EC: process refer fail,not found channel(call=0x%x,chid=%04d)\n",hCall,chID);
				return -1;
			}


			result = SipCallGetAudioRunFlag(hCall, &nAudioStarted);	
			if(e_SIP_CALL_AUDIO_OPEN == nAudioStarted)
			{
				SipCallSetAudioRunFlag(hCall, e_SIP_CALL_AUDIO_CLOSED);		
				sipSoundClose((SipCall*)hCall);
				//Sleep(20);
			}

			pChInfo = &Board[pAppCh[chID].nBId].pCh[pAppCh[chID].nBCh];

			if(Cfg.SipCfg.nRecvReferSetRelPara)
			{
				CbSynSipMsgGetHeaderByName(pEvent->pRequestMsg, "Refer-To", 0, &pRetryTo); //Refer-To: <sip:9717020197@10.0.3.111>
				if(pRetryTo == NULL || pRetryTo->hvalue == NULL)
				{
					SipCallClose(hCall, e_CALL_REASON_LOCAL_CLOSED, TRUE, -1, -1, FALSE);
					CbSipLogEx(ERR, "EC: process refer fail,get refer-to fail\n");
					return -1;	
				}

				char szReferNum[20];
				char *pL = strstr(pRetryTo->hvalue, "sip:");
				char *pR = strstr(pRetryTo->hvalue, "@");
				if (pL != NULL && pR != NULL && (pR - pL > 0) && (pR - pL - 1 < 20))
				{
					//isup REL
					ISUP_RIRELEX st_RIREL;
					char *p;
					int i, nRet;
					memset(&st_RIREL, 0, sizeof(ISUP_RIREL));
					for (p = pL+4, i = 0; p < pR; p++, i++)
					{
						st_RIREL.ucRIPhoNum[i] = (UCHAR)(*p);
					}
					st_RIREL.ucCauseInd = 0;
					st_RIREL.wPhoNumLen = i;
					st_RIREL.wRIMsg = 0x01;
					st_RIREL.wRIPhoNumPara = 0x01;
					nRet = SsmSetIsupFlag(pChInfo->nBindCh, ISUP_PhoNumRELEx, -1, &st_RIREL);
					CbSipLogEx(INFO3, "EC: process refer SetIsupFlag return %d, detach fail(call=0x%x,chid=%04d) BindCh %d st_RIREL.wPhoNumLen %d\n",
						       nRet, hCall, chID, pChInfo->nBindCh, st_RIREL.wPhoNumLen);

					//isdn REL
					//一次性发送包含多个信息单元的非SETUP消息：08 02 80 01 7d   08 03   82 e4 6c    14 01    01 
					/*
					解析： 
					08 //协议鉴别语：isdn消息 
					02 80 01 //02呼叫参考长度，80 01呼叫参考内容 
					7d //消息类型：状态 
					08 03 82 e4 6c //08第一个信息单元：原因，03长度，82 e4 6c内容 
					14 01 01 //14第二个信息单元：呼叫状态，01长度，01内容 

					char msu [100]=””; 
					msu [0]=0x82 ;//第一个信息单元内容
					msu [1]=0xe4 ;
					msu [2]=0x6c ;
					msu [3]=0x01 ;//第二个信息单元内容

					char ParamType[50]=””;//信息单元类型编码
					ParamType[0]=0x08;// 第一个信息单元
					ParamType[1]=0x14;// 第二个信息单元

					char NumberOfBytesToWrite [50]=””;//信息单元实际长度
					NumberOfBytesToWrite [0]=0x03;// 第一个信息单元长度
					NumberOfBytesToWrite [1]=0x01;// 第二个信息单元长度

					SsmSetIsdnParameterA (0, 0x7d, ParamType, msu, NumberOfBytesToWrite，2);
					*/
					UCHAR msu[100]=""; 
					msu[0]=0x80; //第一个信息单元内容
					msu[1]=0x81;
					msu[2]=0x01; //第二个信息单元内容
					msu[3]=0x90;
					for (p = pL+4, i = 0; p < pR; p++, i++)
					{
						msu[3+1+i] = (UCHAR)(*p);
					}

					UCHAR ParamType[50]="";//信息单元类型编码
					ParamType[0]=0x08;    // 第一个信息单元
					ParamType[1]=0x76;    // 第二个信息单元

					UCHAR NumberOfBytesToWrite[50]=""; //信息单元实际长度
					NumberOfBytesToWrite[0]=0x02;     // 第一个信息单元长度
					NumberOfBytesToWrite[1]=0x02 + i; // 第二个信息单元长度

					nRet = SsmSetIsdnParameterA(pChInfo->nBindCh, 0x45, ParamType, msu, NumberOfBytesToWrite, 2);
					CbSipLogEx(INFO3, "EC: process refer SsmSetIsdnParameterA return %d, detach fail(call=0x%x,chid=%04d) BindCh %d\n",
						       nRet, hCall, chID, pChInfo->nBindCh);

				}
				else
				{
					CbSipLogEx(ERR, "EC: process refer fail,detach fail(pL=0x%x,pR=0x%x, pRetryTo->hvalue:%s)\n",pL, pR, pRetryTo->hvalue);
				}

			}

			//+++start+++ changed by netwolf for gw,呼叫转移时不能把通道状态变为idle
			result = SipUtilsCallDetachWithChannel(pCh, e_SIP_CALL_STATE_LOCK, e_CALL_REASON_LOCAL_CLOSED, -1, -1, FALSE);
			if(0 != result)
			{
				SipCallClose(hCall, e_CALL_REASON_LOCAL_CLOSED, TRUE, -1, -1, FALSE);

				CbSipLogEx(ERR, "EC: process refer fail,detach fail(call=0x%x,chid=%04d)\n",hCall,chID);
				return -1;
			}
			//SipChSetCurrentState(pCh, e_SIP_CHANNEL_LOCK, TRUE);
			//+++ end +++ changed by netwolf for gw,呼叫转移时不能把通道状态变为idle
			SipCallSetHangupFlag(hCall);

			char szRefertoandby[1024] = "\0";
			CbSynSipMsgGetHeaderByName(pEvent->pRequestMsg, "Refer-To", 0, &pRetryTo);
			if(pRetryTo == NULL || pRetryTo->hvalue == NULL)
			{
				SipCallClose(hCall, e_CALL_REASON_LOCAL_CLOSED, TRUE, -1, -1, FALSE);
				CbSipLogEx(ERR, "EC: process refer fail,get refer-to fail\n");
				return -1;	
			}
			
			CbSynSipMsgGetHeaderByName(pEvent->pRequestMsg, "Referred-By", 0, &pRetredBy);
			if(pRetredBy == NULL || pRetredBy->hvalue == NULL)
			{
				SipCallClose(hCall, e_CALL_REASON_LOCAL_CLOSED, TRUE, -1, -1, FALSE);
				CbSipLogEx(ERR, "EC: process refer fail,get Referred-By fail\n");
				return -1;	
			}

			/*++start++ add by fangbo for OS-12553 */
			int port = 0;
			char sIPAddr[MAX_SIPIP_ADDR_LENGTH]   = {0};
			char sUser[MAX_SIPIP_ADDR_LENGTH]   = {0};

			char *psipip = Cfg.SipCfg.szSipIPArray[pChObj->nIPId];

			//开始检测Refer-to字段中的IP地址
			//1. 这一步getIPandPort是获取pRetryTo->hvalue中的用户名和地址, 主要是用户下面地址判断是否是本地地址, 
			//用户名是下面回调方法获取注册的远端地址和端口
			getIPandPort(pRetryTo->hvalue, sUser, MAX_SIPIP_ADDR_LENGTH, sIPAddr, MAX_SIPIP_ADDR_LENGTH, &port);
			if (!strcmp(psipip, sIPAddr))  //如果是本地地址, 则要替换为注册的远端地址
			{
				//2.这一步是回调方法获取远端地址和端口
				char szAddr[128] = {0};
				if (g_getSipTrunkRegUserInfoCallback != NULL)
				{
					((GETSIPTRUNKREGUSERINFOCALLBACKA)g_getSipTrunkRegUserInfoCallback)(sUser, szAddr);
				}
				
				//3.这一步是将原来pRetryTo->hvalue中的IP地址和端口替换未远端注册的IP地址和端口
				//替换成功之后的szRefertoValue可能会是这样的 <sip:用户名@远端地址:端口>
				char szoldIPandPort[MAX_SIPIP_ADDR_LENGTH] = {0};
				if (port == 0)
					sprintf(szoldIPandPort, "%s", sIPAddr);
				else
					sprintf(szoldIPandPort, "%s:%d", sIPAddr, port);
				
				char szRefertoValue[256]= {0};
				strReplace(szRefertoValue, pRetryTo->hvalue, szoldIPandPort, szAddr);
		
				//4.
				if (strstr(pRetryTo->hvalue, "Replaces=") != NULL)
				{
					sprintf(szRefertoandby, "%sReferred-By=%s", pRetryTo->hvalue, pRetredBy->hvalue);
				}
				else
				{
					sprintf(szRefertoandby, "%s", szRefertoValue);
				}
			}
			else
			{//非本地地址 不用做其他处理 还是之前的代码逻辑
				if (strstr(pRetryTo->hvalue, "Replaces=") != NULL)
				{
					sprintf(szRefertoandby, "%sReferred-By=%s", pRetryTo->hvalue, pRetredBy->hvalue);
				}
				else
				{
					sprintf(szRefertoandby, "%s", pRetryTo->hvalue);
				}
			}
			/*++end++ add by fangbo for OS-12553 */
			

			// ToDo: 下面的参数有待考虑
			g_dwReferDid = pEvent->nDialogID;
#ifdef OCT_LINUX
			//判断是否为注册下的呼转
			char szReferTo[512] = "\0";
			char szSvrAddr[512] = "\0";
			ConverUrlToIpaddr(pRetryTo->hvalue,szReferTo, 0);
			sprintf(szSvrAddr,"%s:5060",szReferTo);
			
			CbSipLogEx(INFO3,"In ProcessRecvNewMsgInCall:chid=%04d szReferTo=%s,pChInfo->szRegSrvAddr=%s\n",pChInfo->nAppCh,szReferTo,pChInfo->szRegSrvAddr);
			if (strlen(pChInfo->szRegSrvAddr) > 0)
			{
				if (!strcmp(szReferTo,pChInfo->szRegSrvAddr) || !strcmp(szSvrAddr,pChInfo->szRegSrvAddr))
				{
					result = SipGetLocalIdentityByRegId (chID, pChInfo->nRegId, szLocalIdentity);
				}
				else
				{
					result = SipGetLocalIdentity (chID, szLocalIdentity);
				}
			}
			else
				result = SipGetLocalIdentity (chID, szLocalIdentity);
#else
			result = SipGetLocalIdentity (chID, szLocalIdentity);
#endif
			if(0 != result)
			{
				SipCallClose(hCall, e_CALL_REASON_LOCAL_CLOSED, TRUE, -1, -1, FALSE);
				CbSipLogEx(ERR, "EC: get local identity\n");
				return -1;
			}

			if(!Cfg.SipCfg.nRecvReferSetRelPara)
			{
				char szTo[512] = "";
				if (pEvent->pRequestMsg->to != NULL && pEvent->pRequestMsg->to->url != NULL &&
					pEvent->pRequestMsg->to->url->username != NULL && pEvent->pRequestMsg->to->url->host)
				{
	// 				char* pstr = strchr(szLocalIdentity, '@');
	// 				char* pstr1 = strchr(szLocalIdentity, '>');
	// 				if (pstr != NULL && pstr1 != NULL)
	// 				{
	// 					strncpy(szTo, pstr+1, pstr1-(pstr+1));
	// 					memset(szLocalIdentity, 0, sizeof(szLocalIdentity));
	// 					wsprintf(szLocalIdentity, "<sip:%s@%s>", pEvent->pRequestMsg->to->url->username, szTo);
	// 				}
					memset(szLocalIdentity, 0, sizeof(szLocalIdentity));
					if(pEvent->pRequestMsg->to->url->port != NULL)
					{
						if(atoi(pEvent->pRequestMsg->to->url->port) == 5060)
						{
							wsprintf(szLocalIdentity, "<sip:%s@%s>", pEvent->pRequestMsg->to->url->username, pEvent->pRequestMsg->to->url->host);
						}
						else
						{
							wsprintf(szLocalIdentity, "<sip:%s@%s:%s>", pEvent->pRequestMsg->to->url->username, pEvent->pRequestMsg->to->url->host, pEvent->pRequestMsg->to->url->port);
						}
					}
					else
					{
						sprintf(szLocalIdentity, "<sip:%s@%s>", pEvent->pRequestMsg->to->url->username, pEvent->pRequestMsg->to->url->host);
					}
				}	
				CbSipLogEx(INFO3,"SipCallLegDialOut %s %s\n", szLocalIdentity, szRefertoandby);
				result = SipCallLegDialOut(szLocalIdentity, //Todo: 本地From!!!
										   szRefertoandby,//szReferToWithUserName, 
										   NULL, 
										   &g_dwReferDid,	// transfer标志，由此决定是否发notify消息
										   pNatAddr, 
										   dwNatPort,
										   chID,
										   TRUE);
				if(0 != result)
				{
					SipCallClose(hCall, e_CALL_REASON_LOCAL_CLOSED, TRUE, -1, -1, FALSE);
					
					CbSipLogEx(ERR, "EC: process refer fail,make new call fail(call=0x%x,chid=%04d)\n",hCall,chID);

					return -1;
				}
			}
			CbSipLogEx(ERR, "[qwg][chid=%04d]\n",chID);
			// 之前的Call不能被结束，这样将无法导致NOTIFY的后续通知
		}		
		else if(pEvent->nTransID > 0)  // 拒绝Refer请求
		{
			SynFormatMessage*	pAnswer = NULL;
			
			CbSynSipMsgLock();
			result = CbSynSipMsgBuildResp4Call(pEvent->nTransID, 400, NULL, 0, &pAnswer);
			if(0 != result)
			{
				CbSynSipMsgUnLock();
				CbSipLogEx(ERR, "EC: process refer fail,build response failure\n");
				return result;	
			}
			result = CbSynSipMsgSendResp4Call(pEvent->nTransID, 400, pAnswer);
			if(0 != result)
			{
				CbSynSipMsgUnLock();
				CbSipLogEx(ERR, "EC: process refer fail,send response failure\n");				
				return result;	
			}
			CbSynSipMsgUnLock();
		}		
	}
	else if(MSG_IS_UPDATE(pEvent->pRequestMsg)) //更新信息UPDATE
	{
		if( (pEvent->nCallID>0) && (pEvent->nDialogID>0) )
		{
			SynFormatMessage*	pAnswer = NULL;
			ESipCallAudioFlag	nAudioStarted = e_SIP_CALL_AUDIO_CLOSED;
			BOOL                bFastStartMedia = FALSE;
			UCHAR               enc_flag    = 0;
			UCHAR               enc11_value = 0;
			int                 chID = -1;
			
			CbSynSipMsgLock();

#ifdef SBO2000_MO
			SynFormatStrHeader*		sbo2000srctrunkip = NULL;
			CbSynSipMsgGetHeaderByName(pEvent->pRequestMsg, "sbo2000srctrunkip", 0, &sbo2000srctrunkip);
			if (sbo2000srctrunkip != NULL && sbo2000srctrunkip->hvalue != NULL)
			{
				//nRemoteIp = inet_addr(sbo2000srctrunkip->hvalue);
			}
			else
			{
				CbSipLogEx(ERR, "get sbo2000srctrunkip failure\n");
				return -1;	
			}
#endif

			result = CbSynSipMsgBuildResp4Call(pEvent->nTransID, 200, pNatAddr, dwNatPort, &pAnswer);
			if(0 != result)
			{
				CbSynSipMsgUnLock();
				CbSipLogEx(ERR, "EC: new msg fail,build response failure\n");
				return result;	
			}
			dwRtpPort = pCall->nLocalSdpAudioPort;
			if(NULL != pEvent->pRequestMsg)
			{
				pRemoteSDP = CbSynSipSDPGetInfoFromMsg(pEvent->pRequestMsg);
			}
			
			if(NULL != pRemoteSDP)
			{
				//+++start+++ added by ykf for DS-51027 客户使用SBO要实现两个功能 2017.01.03
				if (Cfg.SipCfg.nDealMedia == 0)
				{//不处理媒体流，让2个终端直接通信

					result = CbSynSipMsgSetAudioSDP(pAnswer, pRemoteSDP);
				}
				else
				{
#ifdef SBO2000_MO			
					result = CbSynSipSDPCompleteSdp_sbo2000update(GetBoardId(pChObj->dwID), pEvent->nDialogID, pRemoteSDP, pNatAddr, sbo2000srctrunkip->hvalue, dwRtpPort, pAnswer);
#else
					result = CbSynSipSDPCompleteSdp(GetBoardId(pChObj->dwID), pEvent->nDialogID, pRemoteSDP, pNatAddr, dwRtpPort, pAnswer, pCall->nSrtpCryptoSize, pCall->srtpcrypto_generate);
#endif
				}
				if (result != 0)
				{
					if(pRemoteSDP != NULL)
					{
						CbSynSipSDPFreeResource(pRemoteSDP);
						pRemoteSDP = NULL;
					}
					SynFormatMessage*	pAnswer = NULL;
					result = CbSynSipMsgBuildResp4Call(pEvent->nTransID, 488, NULL, 0, &pAnswer);
					if(0 == result && NULL != pAnswer)
					{
						result = CbSynSipMsgSendResp4Call(pEvent->nTransID, 488, pAnswer);
					}

					CbSynSipMsgUnLock();

					return -1;
				}
				//+++start+++added by lqf for DS-46898  更新远端SDP 重新建立rtp会话
				// 6. Check the SDP Existed, some EP take SDP in 180 Message(etc: Asterisk)
				if(pAnswer != NULL)
				{
					pLocalSDP = CbSynSipSDPGetInfoFromMsg(pAnswer);
				}
				if(NULL!=pLocalSDP)
				{
					bFastStartMedia = TRUE;
				}

				// 7. Check Audio Stream Started?
				SipCallGetAudioRunFlag(hCall, &nAudioStarted);	
				if(e_SIP_CALL_AUDIO_OPEN == nAudioStarted && 1 == bFastStartMedia)
				{
					SipCallSetAudioRunFlag(hCall, e_SIP_CALL_AUDIO_CLOSED);
					sipSoundClose((SipCall*)hCall);
				}
				result = SipCallGetAudioRunFlag(hCall, &nAudioStarted);	
				if(e_SIP_CALL_AUDIO_OPEN != nAudioStarted && 1 == bFastStartMedia)  
				{
					PCH_INFO pCh = &Board[pAppCh[pCall->nAppCh].nBId].pCh[pAppCh[pCall->nAppCh].nBCh];
					if(pCh->bEnableRtpEncrypt)
					{
						if (pEvent->pRequestMsg->call_id != NULL && pEvent->pRequestMsg->call_id->number != NULL)
						{
							enc_flag = 1;
							enc11_value = (UCHAR)pEvent->pRequestMsg->call_id->number[0];
						}
					}
					result = SipCallMgrFindCh(g_pSipCardMgr->hCallMgr, hCall, &chID);                                                                                                                                                                         
  					if(0 != result || 0 > chID)                                                             
  					{                                                                                   
  						CbSipLogEx(ERR, "EC: not found chid in ProcessRecvNewMsgInCall(call=0x%x)\n",hCall);			                                                                      
  					}   
					
					result = SipUtilsStartMediaStreams(pEvent, 1, 0, NULL, hCall, pLocalSDP, pRemoteSDP, enc_flag, enc11_value);
					if(e_SYNSIP_OK != result)
					{
						CbSipLogEx(ERR,"EC: start media fail in ProcessRecvNewMsgInCall(call=0x%x,chid=%04d)\n",hCall,chID);
						if(-1 < chID)
							SipCallClose(hCall, e_CALL_REASON_LOCAL_CANCEL, TRUE, DIAL_FAILURE, ATDL_IPOutOfResources, TRUE);
						else
							SipCallClose(hCall, e_CALL_REASON_LOCAL_CANCEL, TRUE, -1, -1, FALSE);
					}
				}
				//+++end+++added by lqf for DS-46898  更新远端rtp端口，重新绑定
			}

			if(pLocalSDP != NULL)
			{
				CbSynSipSDPFreeResource(pLocalSDP);
				pLocalSDP = NULL;
			}
			if(pRemoteSDP != NULL)
			{
				CbSynSipSDPFreeResource(pRemoteSDP);
				pRemoteSDP = NULL;
			}
			result = CbSynSipMsgSendResp4Call(pEvent->nTransID, 200, pAnswer);
			if(0 != result)
			{
				CbSynSipMsgUnLock();
				CbSipLogEx(ERR, "EC: new msg fail,send response failure\n");
				return result;	
			}
			CbSynSipMsgUnLock();
		}
		else if(pEvent->nTransID > 0) 
		{
			SynFormatMessage*	pAnswer = NULL;
			
			CbSynSipMsgLock();
			result = CbSynSipMsgBuildResp4Call(pEvent->nTransID, 400, NULL, 0, &pAnswer);
			if(0 != result)
			{
				CbSynSipMsgUnLock();
				CbSipLogEx(ERR, "EC: new msg fail,build response failure\n");
				return result;	
			}

			result = CbSynSipMsgSendResp4Call(pEvent->nTransID, 400, pAnswer);
			if(0 != result)
			{
				CbSynSipMsgUnLock();
				CbSipLogEx(ERR, "EC: new msg fail,send response failure\n");
				return result;	
			}
			CbSynSipMsgUnLock();
		}			
	}
	else if(MSG_IS_NOTIFY(pEvent->pRequestMsg)) //通知消息NOTIFY
	{
		if( (pEvent->nCallID>0) && (pEvent->nDialogID>0) )
		{
			SynFormatMessage*	pAnswer = NULL;
				/*add by qiweiguang*/
			SynFormatStrBody*	pMsgBody = NULL;
			SynFormatStrHeader*	pMsgSubState = NULL;
			ESipReferState		eSipReferState;
			/*** start add by jince probelm:DS-8908 如果收到通道转移成功的消息，释放呼叫***/
			SipCall            *pCall = NULL;
			int                 chID = -1;
	        SipChannel*			pSipCh = NULL;
			/*** end ***/
			CbSynSipMsgGetHeaderByName(pEvent->pRequestMsg,"Subscription-State",0,&pMsgSubState);
			CbSynSipMsgGetBodyByName(pEvent->pRequestMsg,"sipfrag",0,&pMsgBody);

			if(NULL !=pMsgBody)
			{
				eSipReferState = SipGetReferStateByBody(pMsgBody->body);
				result = SipCallSetReferState(hCall,eSipReferState);
				if(0 != result)
				{
					CbSipLogEx(ERR,"SipCallSetReferState failure,%d\n",eSipReferState);				
					return result;	
				}
				CbSipLogEx(INFO3,"SipCallSetReferState succesful,%d\n",eSipReferState);
				//根据相应值设置Refer状态
			}
			/*** start add by jince probelm:DS-8908 如果收到通道转移成功的消息，释放呼叫***/
			pCall = (SipCall *)hCall;
            if ( e_SIP_REFER_STATE_SUCCESSFUL == pCall->eReferState )
			{
				result = SipCallMgrFindCh(g_pSipCardMgr->hCallMgr, hCall, &chID);
				if(0!=result || 0>chID)
				{
					CbSipLogEx(ERR, "EC: not found chid in ProcessRecvNewMsgInCall(call=0x%x)\n",hCall);			
					return -1;
				}
				
				result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, chID, &pSipCh);
				if(0 != result)
				{
					CbSipLogEx(ERR, "EC: not found channel in ProcessRecvNewMsgInCall(call=0x%x,chid=%04d)\n",hCall,chID);
					return -1 ;
				}

				pSipCh->nSipPendingReason = IP_REFER_SUCCEED;

				SipCallClose(hCall,e_CALL_REASON_EVRNT_REFER_ACCEPT,TRUE,DIAL_REFER_ACCEPT,ATDL_REFERACCEPT,TRUE);
			}
			/* +++ start +++ modify by jince problem:Q5320-62 修改原因：现将通道转移失败时也挂起，日后可以扩展*/
			else if ( e_SIP_REFER_STATE_FAIL == pCall->eReferState )
			{
				result = SipCallMgrFindCh(g_pSipCardMgr->hCallMgr, hCall, &chID);
				if(0!=result || 0>chID)
				{
					CbSipLogEx(ERR, "EC: not found chid in ProcessRecvNewMsgInCall(call=0x%x)\n",hCall);			
					return -1;
				}
				
				result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, chID, &pSipCh);
				if(0 != result)
				{
					CbSipLogEx(ERR, "EC: not found channel in ProcessRecvNewMsgInCall(call=0x%x,chid=%04d)\n",hCall,chID);
					return -1 ;
				}
				
				pSipCh->nSipPendingReason = IP_REFER_REFUSE;
				
				SipCallClose(hCall,e_CALL_REASON_EVRNT_REFER_REFUSE,TRUE,DIAL_REFER_REFUSE,ATDL_REFERREFUSE,TRUE);
			}
			/* +++ end +++ Q5320-62 */
			else
			{
			/**** end *****/
				/*add end*/
				
				CbSynSipMsgLock();
				result = CbSynSipMsgBuildResp4Call(pEvent->nTransID, 200, pNatAddr, dwNatPort, &pAnswer);
				if(0 != result)
				{
					CbSynSipMsgUnLock();
					CbSipLogEx(ERR, "EC: new msg fail,build response failure\n");				
					return result;	
				}
				result = CbSynSipMsgSendResp4Call(pEvent->nTransID, 200, pAnswer);
				if(0 != result)
				{
					CbSynSipMsgUnLock();				
					CbSipLogEx(ERR, "EC: new msg fail,send response failure\n");
					return result;	
				}
				CbSynSipMsgUnLock();
			}
		}		
	}
	else if(MSG_IS_OPTIONS(pEvent->pRequestMsg)) //查询信息OPTIONS
	{
		if(pEvent->nCallID != 0)
		{
			SynFormatMessage*	pAnswer = NULL;			

			CbSynSipMsgLock();
			result = CbSynSipMsgBuildResp4Call(pEvent->nTransID, 200, pNatAddr, dwNatPort, &pAnswer);
			if(0 != result)
			{
				CbSynSipMsgUnLock();
				CbSipLogEx(ERR, "EC: new msg fail,build response failure\n");
				return result;	
			}

			result = CbSynSipMsgSendResp4Call(pEvent->nTransID, 200, pAnswer);
			if(0 != result)
			{
				CbSynSipMsgUnLock();
				CbSipLogEx(ERR, "EC: new msg fail,send response failure\n");
				return result;	
			}
			CbSynSipMsgUnLock();
		} 
		else
		{
			CbSynSipMsgLock();
			result = CbSynSipMsgSendOptionsAnswerInCall(pEvent->nTransID, 400, NULL);
			if(0 != result)
			{
				CbSynSipMsgUnLock();
 				CbSipLogEx(ERR, "EC: new msg fail,send options response failure\n");
				return result;	
			}
			CbSynSipMsgUnLock();
		}
	}
	else if(MSG_IS_INFO(pEvent->pRequestMsg)) //DTMF消息INFO
	{
		SynFormatMessage*	pAnswer = NULL;	
		if(pEvent->nCallID > 0)
		{
			SipCall	*			pSipCall=NULL;
			SynFormatStrBody*	pBodies = NULL;
			int					nPos = 0;
			int					nRetforInfo = -1;
			char				szDtmf[256] = {'\0'};

			pSipCall = (SipCall *)hCall;

			if(!ValidateAppCh(pSipCall->nAppCh))
			{
				CbSynSipMsgLock();		
				result = CbSynSipMsgBuildResp4Call(pEvent->nTransID, 200, NULL, 0, &pAnswer);
				if(0 != result)
				{
					CbSynSipMsgUnLock();
					CbSipLogEx(ERR, "EC: new msg fail,build response failure\n");
					return result;	
				}
				result = CbSynSipMsgSendResp4Call(pEvent->nTransID, 200, pAnswer);
				CbSynSipMsgUnLock();
				return -1;
			}
			if (pEvent->pRequestMsg->content_type == NULL)
			{
				CbSynSipMsgLock();
				result = CbSynSipMsgBuildResp4Call(pEvent->nTransID, 200, NULL, 0, &pAnswer);
				if(0 != result)
				{
					CbSynSipMsgUnLock();
					CbSipLogEx(ERR, "EC: new msg fail,build response failure\n");
					return result;	
				}
				result = CbSynSipMsgSendResp4Call(pEvent->nTransID, 200, pAnswer);
				CbSynSipMsgUnLock();
				return -1;
			}
			nRetforInfo = CbSynSipCommonStrcasecmp(pEvent->pRequestMsg->content_type->type, "application");
			if(0 != nRetforInfo)
			{
				CbSynSipMsgLock();
				result = CbSynSipMsgBuildResp4Call(pEvent->nTransID, 200, NULL, 0, &pAnswer);
				if(0 != result)
				{
					CbSynSipMsgUnLock();
					CbSipLogEx(ERR, "EC: new msg fail,build response failure\n");
					return result;	
				}
				result = CbSynSipMsgSendResp4Call(pEvent->nTransID, 200, pAnswer);
				CbSynSipMsgUnLock();
				return -1;
			}

			nRetforInfo = CbSynSipCommonStrcasecmp(pEvent->pRequestMsg->content_type->subtype, "dtmf-relay");
			if(0 != nRetforInfo)
			{
				CbSynSipMsgLock();
				result = CbSynSipMsgBuildResp4Call(pEvent->nTransID, 200, NULL, 0, &pAnswer);
				if(0 != result)
				{
					CbSynSipMsgUnLock();
					CbSipLogEx(ERR, "EC: new msg fail,build response failure\n");
					return result;	
				}
				result = CbSynSipMsgSendResp4Call(pEvent->nTransID, 200, pAnswer);
				CbSynSipMsgUnLock();
				return -1;
			}


			int seqvalue = 0;
			BOOL bFoundSeq = FALSE;
			//取得info消息里的序号，在同一个call里重复的序号要剔除掉

			if (pEvent->pRequestMsg->cseq != NULL && pEvent->pRequestMsg->cseq->number != NULL)
			{
				seqvalue = atoi(pEvent->pRequestMsg->cseq->number);

				for (i = 0; i < pSipCall->nInfoSeqSize; i++)
				{
					if (seqvalue == pSipCall->nInfoSeqList[i])
					{
						//this seq has been received!
						bFoundSeq = TRUE;
					}
				}

				if (!bFoundSeq)
				{
					// 依次获得INFO消息中BODY的DTMF字符，并通知驱动
					while (!CbSynSipCommonListIsEol(&pEvent->pRequestMsg->bodies, nPos))
					{
						pBodies = (SynFormatStrBody*)CbSynSipCommonListGetElement(&pEvent->pRequestMsg->bodies, nPos);
						if (NULL != pBodies->body)
						{
							nRetforInfo = SipUtilsParseInfoSdp4Dtmf(pBodies->body, strlen(pBodies->body), szDtmf);
							if (0 == nRetforInfo)
							{
								for (int k = 0; k<strlen(szDtmf); k++)
								{
									onRcvOutBandDtmf(pSipCall->nAppCh, szDtmf[k]);
								}
							}
						}
						nPos++;
					}

					//记录当前seq到列表里
					pSipCall->nInfoSeqList[pSipCall->nInfoSeqSize] = seqvalue;
					pSipCall->nInfoSeqSize++;
					pSipCall->nInfoSeqSize = pSipCall->nInfoSeqSize%MAX_SIPIP_ADDR_LENGTH;
				}
			}
			else //没有cseq字段？报错
			{
				CbSynSipMsgLock();
				result = CbSynSipMsgBuildResp4Call(pEvent->nTransID, 200, NULL, 0, &pAnswer);
				if(0 != result)
				{
					CbSynSipMsgUnLock();
					CbSipLogEx(ERR, "EC: new msg fail,build response failure\n");
					return result;	
				}
				result = CbSynSipMsgSendResp4Call(pEvent->nTransID, 200, pAnswer);
				CbSynSipMsgUnLock();
				return -1;
			}


	
			// 编译并发送200响应到远端
			CbSynSipMsgLock();
			result = CbSynSipMsgBuildResp4Call(pEvent->nTransID, 200, pNatAddr, dwNatPort, &pAnswer);
			if(0 != result)
			{
				CbSynSipMsgUnLock();				
				CbSipLogEx(ERR, "EC: new msg fail,build response failure\n");
				return result;	
			}
			result = CbSynSipMsgSendResp4Call(pEvent->nTransID, 200, pAnswer);
			if(0 != result)
			{
				CbSynSipMsgUnLock();				
				CbSipLogEx(ERR, "EC: new msg fail,send response failure\n");
				return result;	
			}
			CbSynSipMsgUnLock();
		}
		else if(pEvent->nTransID > 0)
		{
			CbSynSipMsgLock();

			result = CbSynSipMsgBuildResp4Call(pEvent->nTransID, 400, NULL, 0, &pAnswer);
			if(0 != result)
			{
				CbSynSipMsgUnLock();
				CbSipLogEx(ERR, "EC: new msg fail,build response failure\n");
				return result;	
			}
			result = CbSynSipMsgSendResp4Call(pEvent->nTransID, 400, pAnswer);

			CbSynSipMsgUnLock();

			return result;
		}		
	}
	else if(MSG_IS_MESSAGE(pEvent->pRequestMsg)) //MESSAGE消息
	{
		SynFormatMessage*	pAnswer = NULL;

		if(pEvent->nCallID>0)
		{					
			CbSynSipMsgLock();
			result = CbSynSipMsgBuildResp4Call(pEvent->nTransID, 200, pNatAddr, dwNatPort, &pAnswer);
			if(0 != result)
			{
				CbSynSipMsgUnLock();
				CbSipLogEx(ERR, "EC: new msg fail,build response failure\n");
				return result;	
			}
			result = CbSynSipMsgSendResp4Call(pEvent->nTransID, 200, pAnswer);
			if(0 != result)
			{
				CbSynSipMsgUnLock();
				CbSipLogEx(ERR, "EC: new msg fail,send response failure\n");
				return result;	
			}
			CbSynSipMsgUnLock();
		}
		else if(pEvent->nTransID > 0) 
		{
			CbSynSipMsgLock();

			result = CbSynSipMsgBuildResp4Call(pEvent->nTransID, 400, pNatAddr, dwNatPort, &pAnswer);
			if(0 != result)
			{
				CbSynSipMsgUnLock();
				CbSipLogEx(ERR, "EC: new msg fail,build response failure\n");
				return result;	
			}

			result = CbSynSipMsgSendResp4Call(pEvent->nTransID, 400, NULL);
			if(0 != result)
			{
				CbSynSipMsgUnLock();				
				CbSipLogEx(ERR, "EC: new msg fail,send response failure\n");
				return result;	
			}
			CbSynSipMsgUnLock();
		}		
	}
	else if(MSG_IS_PRACK(pEvent->pRequestMsg)) //PRACK 消息
	{
		CbSipLogEx(INFO3, "ProcessRecvNewMsgInCall message is PRACK \n");	
		if(pEvent->nCallID > 0)
		{
			if(ValidateAppCh(pCall->nAppCh))
			{
				EventFilter(E_RCV_PRACK, pCall->nAppCh, 0);
			}
		}
	}
	else //其他消息
	{
		if(0 != pEvent->nCallID)
		{
			SynFormatMessage*	pAnswer = NULL;
			
			CbSynSipMsgLock();
			result = CbSynSipMsgBuildResp4Call(pEvent->nTransID, 405, NULL, 0, &pAnswer);
			if(0 == result && NULL != pAnswer)
			{
				result = CbSynSipMsgSendResp4Call(pEvent->nTransID, 405, pAnswer);
			}
			CbSynSipMsgUnLock();
		} 
		else /* bug? */
		{
			SynFormatMessage*	pAnswer = NULL;
			
			CbSynSipMsgLock ();
			result = CbSynSipMsgBuildResp4Call(pEvent->nTransID, 405, NULL, 0, &pAnswer);
			if(0 == result && NULL != pAnswer)
			{
				result = CbSynSipMsgSendResp4Call(pEvent->nTransID, 405, pAnswer);
			}
			CbSynSipMsgUnLock ();
		}

		
		if(-1 == result)
		{
			CbSipLogEx(ERR, "EC: build & send invite's resp failure\n");
		}
	}

	return result;
}


int ProcessRecvRedirect(IN SynSipEventHandle hEvent)
{
	int 						result = 0,nIntranet = 1;
	int							chID = -1;
	char*						pstrTo = NULL;
	SynFormatFTHeader*			pCont = NULL;
	SipChannel*					pCh = NULL;
	SipEvent*					pEvent  = (SipEvent*)hEvent;
	SipCallKey					objCallKey;
	SynSipCallHandle			hCall = NULL;
	ESipCallAudioFlag			nAudioStarted = e_SIP_CALL_AUDIO_CLOSED;
	char						szLocalIdentity[MAX_SIPIP_ADDR_LENGTH];
	PCH_INFO					pChInfo = NULL;
	//+++START+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21
	int							pos = 0;
	int							nIndex = 0;
	SynFormatFTHeader*			p300Cont = NULL;
	char*						p300strTo = NULL;
	//+++END+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21
	char* 						pNatAddr = NULL;
	DWORD 						dwNatPort = 0;
#ifdef OCT_LINUX
	//判断是否为注册下的呼转
	char szReferTo[512] = "\0";
	char szSvrAddr[512] = "\0";
#endif
	if(pEvent->nCallID < 1)
	{
		CbSipLogEx(ERR, "EC: invalid event in ProcessRecvRedirect\n");
		return -1;
	}
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	// 1. Locate the Call Object
	objCallKey.nCID = pEvent->nCallID;
	objCallKey.nDID = pEvent->nDialogID;
	result = SipCallMgrFindActiveCallByKey(g_pSipCardMgr->hCallMgr, &objCallKey, FALSE, &hCall);
	if(0 != result || NULL == hCall)
	{
		CbSynSipMsgTerminatedCall(objCallKey.nCID, objCallKey.nDID);
		CbSipLogEx(ERR, "EC: not found active call in ProcessRecvRedirect\n");
		return -1;
	}


	// Note: 注意从这里往下,如果发生错误,应: 设置CALL自动拨号失败进度,关闭CALL对象


	// 2. Locate the Channel NUmber for Call	
	result = SipCallMgrFindCh(g_pSipCardMgr->hCallMgr, hCall, &chID);
	if(0 != result)
	{
		CbSipLogEx(ERR,"EC: not found chid in ProcessRecvRedirect(call=0x%x)\n",hCall);
		goto RECVREDIRECTERR;
	}


	// 3. Locate the Channel Object
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, chID, &pCh);
	if(0 != result)
	{
		CbSipLogEx(ERR,"EC: not found channel in ProcessRecvRedirect(call=0x%x,chid=%04d)\n",hCall,chID);
		goto RECVREDIRECTERR;
	}


	// 4. Get Audio Stream Started Falg
	result = SipCallGetAudioRunFlag(hCall, &nAudioStarted);	
	if(e_SIP_CALL_AUDIO_OPEN == nAudioStarted)
	{
		SipCallSetAudioRunFlag(hCall, e_SIP_CALL_AUDIO_CLOSED);		
		sipSoundClose((SipCall*)hCall);
		//Sleep(20);
	}

	// 5. Check the 3xx Response Message
	if (NULL == pEvent->pResponseMsg || (pEvent->pResponseMsg->status_code != 302 && pEvent->pResponseMsg->status_code != 300))
	{
		CbSipLogEx(ERR, "EC: unknown code in ProcessRecvRedirect(call=0x%x,chid=%d)\n", hCall, chID);
		goto RECVREDIRECTERR;
	}

	result = SipUtilsChannelDetachWithCall(pCh, e_SIP_CHANNEL_HOLD);
	if(0 != result)
	{
		CbSipLogEx(ERR, "EC: detach fail in ProcessRecvRedirect(call=0x%x,chid=%04d)\n",hCall,chID);
		goto RECVREDIRECTERR;
	}
	SipCallSetHangupFlag(hCall);
	

	// 9. Get the 3xx Message's Contact Header
	pCont = (SynFormatFTHeader*)CbSynSipCommonListGetElement(&pEvent->pResponseMsg->contacts, 0);
	if(pCont==NULL || pCont->url==NULL)
	{
		CbSipLogEx(ERR, "EC: get new contact fail in ProcessRecvRedirect(call=0x%x,chid=%04d)\n",hCall,chID);
		goto RECVREDIRECTERR;
	}


	//+++START+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21
	//将content里面的IP地址信心存储到sipcall中
	if (pEvent->pResponseMsg->status_code == 300)
	{
		pCh->nNextSelPosIndex = 1;
		pCh->nMultipleChoicesAddrNum = 0;
		ZeroMemory(pCh->stMCAddr, sizeof(stMultipleChoicesAddr)* 10);

		while (!CbSynSipCommonListIsEol(&pEvent->pResponseMsg->contacts, pos))
		{
			p300Cont = (SynFormatFTHeader*)CbSynSipCommonListGetElement(&pEvent->pResponseMsg->contacts, pos++);
			if (p300Cont == NULL || p300Cont->url == NULL)
			{
				continue;
			}

			result = CbSynSipCommonConverUrl(p300Cont, &p300strTo);
			if (NULL == p300strTo || 0 != result)
			{
				if (NULL != p300strTo)
					CbSynSipCommonFreeResource(p300strTo);
				continue;
			}
			//printf(p300strTo);
			//printf("\n");
			if (nIndex < 10)
			{
				strcpy(pCh->stMCAddr[nIndex++].szUrl, p300strTo);
				pCh->nMultipleChoicesAddrNum++;
			}
		}
		if (pCh->nMultipleChoicesAddrNum > 1)
		{
			pCh->nMultipleChoicesTag = 1;
		}
	}
	//+++END+++added by ym for OS-5939 客户询问是否支持300呼转 302呼转 2015/01/21


	// 10. Format the CONTACT header's String
	result = CbSynSipCommonConverUrl(pCont, &pstrTo);
	if(NULL == pstrTo || 0 != result)
	{
		if(NULL != pstrTo) 
			CbSynSipCommonFreeResource(pstrTo);	

		CbSipLogEx(ERR, "EC: convert fail in ProcessRecvRedirect(call=0x%x,chid=%04d)\n",hCall,chID);
		goto RECVREDIRECTERR;
	}
	
	// 11. Make a new Call Out
#ifdef OCT_LINUX
	//判断是否为注册下的呼转
	ConverUrlToIpaddr(pstrTo,szReferTo,0);
	//printf("------In ProcessRecvRedirect,pstrTo=%s,szReferTo=%s--------\n",pstrTo,szReferTo);
	sprintf(szSvrAddr,"%s:5060",szReferTo);
	pChInfo = &Board[pAppCh[chID].nBId].pCh[pAppCh[chID].nBCh];
	if (strlen(pChInfo->szRegSrvAddr) > 0)
	{
		if (!strcmp(szReferTo,pChInfo->szRegSrvAddr) || !strcmp(szSvrAddr,pChInfo->szRegSrvAddr))
		{
			result = SipGetLocalIdentityByRegId (chID, pChInfo->nRegId, szLocalIdentity);
		}
		else
		{
			result = SipGetLocalIdentity (chID, szLocalIdentity);
		}
	}
	else
		result = SipGetLocalIdentity (chID, szLocalIdentity);
#else
	result = SipGetLocalIdentity (chID, szLocalIdentity);
#endif
	//result = SipGetLocalIdentity (chID, szLocalIdentity);
	if(0 != result)
	{
		CbSipLogEx(ERR, "EC: get local identity failed in ProcessRecvRedirect(call=0x%x,chid=%04d)\n",hCall,chID);
		goto RECVREDIRECTERR;
	}

	if (CbIsIPv6(pstrTo))
	{
		pNatAddr = Cfg.SipCfg.szSipIPV6Array[pCh->nIPId];
	}
	else
	{
		nIntranet = JudgeStunIntranet(pstrTo, Cfg.SipCfg.szSipIPArray[pCh->nIPId], Cfg.SipCfg.szSubnetArray[pCh->nIPId]);
		if(1 == Cfg.SipCfg.nEnableNatArray[pCh->nIPId] && Cfg.SipCfg.szMapIPArray[pCh->nIPId] != '\0' && (1 == Cfg.SipCfg.nAlwaysMapAddr || 0 == nIntranet))
		{
			pNatAddr = Cfg.SipCfg.szMapIPArray[pCh->nIPId];
		}
		else
		{
			pNatAddr = Cfg.SipCfg.szSipIPArray[pCh->nIPId];
		}
	}
	if (pCh->nSipTransportProtocol == 2)
	{
		dwNatPort = Cfg.SipCfg.dwSipTlsPort;
	}
	else
	{
		dwNatPort = Cfg.SipCfg.dwSipPortArray[pCh->nPortId];
	}

	result = SipCallLegDialOut(szLocalIdentity, pstrTo, NULL, NULL, pNatAddr, dwNatPort, chID, TRUE);
	if(0 != result)
	{
		if(NULL != pstrTo) 
			CbSynSipCommonFreeResource(pstrTo);	
		
		CbSipLogEx(ERR, "EC: make new call fail in ProcessRecvRedirect(call=0x%x,chid=%04d)\n",hCall,chID);
		goto RECVREDIRECTERR;
	}
	EventFilter(E_CHG_REDIRECT, chID, 0);
	// 12. Close the Old Call Object, and Not Change State
	SipCallClose(hCall, e_CALL_REASON_REMOTE_REDIRECTED, FALSE, -1, -1, FALSE); //将老的Call结束掉
	
	if(NULL != pstrTo)
		CbSynSipCommonFreeResource(pstrTo);

	return 0;


RECVREDIRECTERR:
	// +++Start+++ modified by hunnad for autodialresult,2007.12.11
	if(-1 < chID)
		SipCallClose(hCall, e_CALL_REASON_REMOTE_REDIRECTED, TRUE, DIAL_FAILURE, ATDL_IPBeenRefused, TRUE);
	else
		SipCallClose(hCall, e_CALL_REASON_REMOTE_REDIRECTED, TRUE, -1, -1, FALSE);
	
	//	if(-1 < chID)
	//	{
	//		SipCbSetAutoDialResult(chID, DIAL_FAILURE, ATDL_IPBeenRefused);		
	//	}
	//	SipCallClose(hCall, e_CALL_REASON_REMOTE_REDIRECTED, ntTrue);
	
	// +++End+++ modified by hunnad for autodialresult,2007.12.11
	
	return -1;
}

int ProcessMultipleChoices(SipChannel* pCh, SynSipCallHandle hCall)
{
	int 						result = 0,nIntranet = 1;
	int							chID = -1;
	//char*						pstrTo = NULL;
	SynFormatFTHeader*			pCont = NULL;
	//SipChannel*					pCh = NULL;
	//SipEvent*					pEvent  = (SipEvent*)hEvent;
	//SipCallKey					objCallKey;
	//SynSipCallHandle			hCall = NULL;
	ESipCallAudioFlag			nAudioStarted = e_SIP_CALL_AUDIO_CLOSED;
	char						szLocalIdentity[MAX_SIPIP_ADDR_LENGTH];
	PCH_INFO					pChInfo = NULL;
	char* 						pNatAddr = NULL;
	DWORD 						dwNatPort = 0;
	//判断是否为注册下的呼转
	char szReferTo[512] = "\0";
	char szSvrAddr[512] = "\0";
	char pstrTo[512] = "\0";


	//1. check 300 ip addr is exist
	if (pCh->nNextSelPosIndex == -1 || pCh->nNextSelPosIndex >= pCh->nMultipleChoicesAddrNum)
	{
		return -1;
	}

	// 2. Locate the Channel NUmber for Call	
	result = SipCallMgrFindCh(g_pSipCardMgr->hCallMgr, hCall, &chID);
	if (0 != result)
	{
		CbSipLogEx(ERR, "EC: not found chid in ProcessMultipleChoices(call=0x%x)\n", hCall);
		return -1;
	}

	// 3. Get Audio Stream Started Falg
	result = SipCallGetAudioRunFlag(hCall, &nAudioStarted);
	if (e_SIP_CALL_AUDIO_OPEN == nAudioStarted)
	{
		SipCallSetAudioRunFlag(hCall, e_SIP_CALL_AUDIO_CLOSED);
		sipSoundClose((SipCall*)hCall);
		//Sleep(20);
	}
	result = SipUtilsChannelDetachWithCall(pCh, e_SIP_CHANNEL_HOLD);
	if (0 != result)
	{
		return -1;
	}
	SipCallSetHangupFlag(hCall);



	//4.format url to string
	strcpy(pstrTo, pCh->stMCAddr[pCh->nNextSelPosIndex].szUrl);
	ConverUrlToIpaddr(pstrTo, szReferTo,0);

	//printf("------In XXXXX,pstrTo=%s,szReferTo=%s--------\n",pstrTo,szReferTo);
	sprintf(szSvrAddr, "%s:5060", szReferTo);

	//5.make a call out
	pChInfo = &Board[pAppCh[pCh->dwID].nBId].pCh[pAppCh[pCh->dwID].nBCh];
	if (strlen(pChInfo->szRegSrvAddr) > 0)
	{
		if (!strcmp(szReferTo, pChInfo->szRegSrvAddr) || !strcmp(szSvrAddr, pChInfo->szRegSrvAddr))
		{
			result = SipGetLocalIdentityByRegId(chID, pChInfo->nRegId, szLocalIdentity);
		}
		else
		{
			result = SipGetLocalIdentity(chID, szLocalIdentity);
		}
	}
	else
		result = SipGetLocalIdentity(chID, szLocalIdentity);


	if (0 != result)
	{
		CbSipLogEx(ERR, "EC: get local identity failed in ProcessMultipleChoices(call=0x%x,chid=%d)\n", hCall, chID);
		return -1;
	}

	if (CbIsIPv6(pstrTo))
	{
		pNatAddr = Cfg.SipCfg.szSipIPV6Array[pCh->nIPId];
	}
	else
	{
		nIntranet = JudgeStunIntranet(pstrTo, Cfg.SipCfg.szSipIPArray[pCh->nIPId], Cfg.SipCfg.szSubnetArray[pCh->nIPId]);
		if(1 == Cfg.SipCfg.nEnableNatArray[pCh->nIPId] && Cfg.SipCfg.szMapIPArray[pCh->nIPId] != '\0' && (1 == Cfg.SipCfg.nAlwaysMapAddr || 0 == nIntranet))
		{
			pNatAddr = Cfg.SipCfg.szMapIPArray[pCh->nIPId];
		}
		else
		{
			pNatAddr = Cfg.SipCfg.szSipIPArray[pCh->nIPId];
		}
	}
	if (pCh->nSipTransportProtocol == 2)
	{
		dwNatPort = Cfg.SipCfg.dwSipTlsPort;
	}
	else
	{
		dwNatPort = Cfg.SipCfg.dwSipPortArray[pCh->nPortId];
	}

	result = SipCallLegDialOut(szLocalIdentity, pstrTo, NULL, NULL, pNatAddr, dwNatPort, chID, TRUE);
	if (0 != result)
	{
		CbSipLogEx(ERR, "EC: make new call fail in ProcessMultipleChoices(call=0x%x,chid=%d)\n", hCall, chID);
		return -1;
	}
	//6.set 300 next ippos
	pCh->nNextSelPosIndex++;
	if (pCh->nNextSelPosIndex >= pCh->nMultipleChoicesAddrNum)
	{
		pCh->nNextSelPosIndex = -1;
	}

	//EventFilter(E_CHG_REDIRECT, chID, 0);
	// 7. Close the Old Call Object, and Not Change State
	SipCallClose(hCall, e_CALL_REASON_REMOTE_REDIRECTED, FALSE, -1, -1, FALSE); //将老的Call结束掉

	return 0;
}

int ProcessUnknowMsg(IN SynSipEventHandle  hEvent)
{
	SipEvent*	pEvent  = (SipEvent*)hEvent;
	CbSipLogEx(ERR, "EC: not found event handler in ProcessUnknowMsg\n");
	return 0;
}


int	ProcessRecvReinvite(IN SynSipEventHandle  hEvent)
{
	int 				result = 0;
	SipEvent*			pEvent  = (SipEvent*)hEvent;
	SynSipCallHandle	hCall = NULL;
	SipChannel*			pChObj = NULL;
	SynFormatMessage*	pAnswer = NULL;
	SynSDPMessage*		pRemoteSDP = NULL;
	SynSDPAttribute*	pRemoteAttr = NULL;
	SipCallKey			objCallKey;
	ESipCallAudioFlag	nAudioStarted = e_SIP_CALL_AUDIO_CLOSED;
	int					chID = -1;
	ESipCallState		eCurrentState;
	char*				pDisplayname = NULL;
	char*				pSipUri = NULL;
	int					dwRtpPort = 0; 
	SipCall *			pCall = NULL;
	//+++start+++ added by xudong for DS-10942,2012.08.20
	SynSDPConnection*	pConn = NULL;
	int					pos=0;
	int					nPos2 = 0;
	SynSDPMedia*		pRemoteMed = NULL;
	BOOL				bHoldflag = FALSE;
	//+++ end +++ added by xudong for DS-10942,2012.08.20
	char*				pNatAddr = NULL;
	DWORD				dwNatPort = 0;
	unsigned long 		ulLocalSipUsedEthPort = -1;  //本地 SIP 端口号， 用于发送消息时找 socket
	char *				pLocalSipUsedEthIp = NULL;	//本地网卡IP，用于发送消息时找 socket
	int					nIntranet = 1;
	int					i;
	osip_body *			pBodyTmp;
    int   				nRemotePort = -1;
	int   				nPortDiffValue;
	char  				szRemoteMeida[10];
	char				szLocalAddress[MAX_SIPIP_ADDR_LENGTH];
	osip_via_t *		via = NULL;
	int					nIndex = -1;
	int					nFaxMode = 0;
	if(pEvent->nCallID<1 || pEvent->nDialogID<1)
	{
		CbSipLogEx(ERR, "EC: invalid event handle in ProcessRecvReinvite\n");
		return -1;
	}
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	// 1. Locate the Call Obejct
	objCallKey.nCID = pEvent->nCallID;
	objCallKey.nDID = pEvent->nDialogID;
	result = SipCallMgrFindActiveCallByKey(g_pSipCardMgr->hCallMgr, &objCallKey, TRUE, &hCall);
	if(0 != result || NULL == hCall)
	{

		result = SipCallMgrFindPendingCall(g_pSipCardMgr->hCallMgr, objCallKey.nCID, &hCall);
		if (0 != result || NULL == hCall)
		{
			CbSynSipMsgSendResp4Call(pEvent->nTransID, 403, NULL);
			CbSipLogEx(ERR, "EC: not found p-call in ProcessRecvReinvite\n");
			return -1;
		}
		
		CbSipLogEx(ERR, "EC: not found active call in ProcessRecvReinvite will report release event for this call!\n");

		CbSynSipEventReportHangup((void*)hCall);

		return -1;
	}
	pCall = (SipCall *)hCall;

	result = SipCallMgrFindCh(g_pSipCardMgr->hCallMgr, hCall, &chID);
	if(0 != result)
	{
		CbSipLogEx(ERR,"EC: not found chid in ProcessRecvReinvite(call=0x%x)\n",hCall);
		goto RECVREINVITEERR;
	}

	if (!ValidateAppCh(chID))
	{
		wErrorCode = C_ERROR_INVALID_APPCH;
		wsprintf(szSsmErrMsg, "Get the invalid appch in ProcessRecvReinvite(call=0x%x)!\n",hCall);		
		return -1;
	}
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, chID, &pChObj);
	if(result!=0 || pChObj==NULL)
	{
		CbSipLogEx(ERR, "LC: channel(chid=%04d) is invalid in ProcessRecvReinvite\n",chID);
		return -1;
	}
	// 2. Get the State @2007-04-10 Fix Bug: 我们仅支持对已建立的通话进行会话修改动作
	result = SipCallGetCurrState(hCall, &eCurrentState, FALSE);
	if(0 != result)
	{
		CbSipLogEx(ERR, "EC: get state fail in ProcessRecvReinvite(call=0x%x)\n",hCall);
		goto RECVREINVITEERR;
	}
	/* modify by qwg SC-5012 取掉该段
	if(e_SIP_CALL_STATE_CONNECTED != eCurrentState)
	{
		CbSipLogEx(ERR, "EC: not support in ProcessRecvReinvite(call=0x%x)\n",hCall);		
		goto RECVREINVITEERR;
	}
*/
	
	// 3. 设置新的TID/Displayname/URL给Call对象
	SipCallSetTransactionID(hCall, pEvent->nTransID);
	if(0 != result)
	{
		CbSipLogEx(ERR, "EC: set tid fail in ProcessRecvReinvite(call=0x%x)\n",hCall);
		goto RECVREINVITEERR;
	}

	if(NULL != pEvent->pRequestMsg)
	{
		if(pEvent->pRequestMsg->from)
		{
			pDisplayname = pEvent->pRequestMsg->from->displayname;
			CbSynSipCommonConverSipURL(pEvent->pRequestMsg->from->url, &pSipUri);
			if(NULL != pSipUri)
			{
				SipCallSetCallerInfo(hCall, pDisplayname, pSipUri);
				CbSynSipCommonFreeResource(pSipUri);
			}

			/*add by qiweiguang for aj-142*/
			CbSynSipCommonConverSipURLEx(pEvent->pRequestMsg->from->url, &pSipUri);
			if(NULL != pSipUri)
			{
				SipCallSetCallerExInfo(hCall, pDisplayname, pSipUri);
				CbSynSipCommonFreeResource(pSipUri);
			}
		}
		if(pEvent->pRequestMsg->to)
		{
			pDisplayname = pEvent->pRequestMsg->to->displayname;
			CbSynSipCommonConverSipURL(pEvent->pRequestMsg->to->url, &pSipUri);
			if(NULL != pSipUri)
			{
				SipCallSetCalleeInfo(hCall, pDisplayname, pSipUri);
				CbSynSipCommonFreeResource(pSipUri);
			}
		}

		// added by hunnad for get contact url from invite message, 2007.11.6
		SipCallSetContactList(hCall, pEvent->pRequestMsg->contacts);
		/* +++ start +++ add by jince problem:DS-13429 修改原因： 将整个invite消息寄存到PCall */
		if(pCall->InComInviteMsg != NULL)
		{
			CbSynSipMessageFree(pCall->InComInviteMsg);
			pCall->InComInviteMsg = NULL;
		}
		CbSynSipMessageClone(pEvent->pRequestMsg,&pCall->InComInviteMsg);
		if (pCall->InComInviteMsg == NULL)
		{
			CbSipLogEx(ERR,"EC:Copy Invite Message Failed.\n");
		}
		/* +++ end +++ 2012.9.27 */
	}
	
	pLocalSipUsedEthIp = Cfg.SipCfg.szSipIPArray[pChObj->nIPId];
	
	via = (osip_via_t *)CbSynSipCommonListGetElement(&pEvent->pRequestMsg->vias, 0);
	if(via != NULL)
	{
		if (CbIsIPv6(via->host))
		{
			pLocalSipUsedEthIp = pNatAddr = Cfg.SipCfg.szSipIPV6Array[pChObj->nIPId];
		}
		else
		{
			nIntranet = JudgeStunIntranet(via->host, Cfg.SipCfg.szSipIPArray[pChObj->nIPId], Cfg.SipCfg.szSubnetArray[pChObj->nIPId]);
			if(1 == Cfg.SipCfg.nEnableNatArray[pChObj->nIPId] && Cfg.SipCfg.szMapIPArray[pChObj->nIPId] != '\0' && (1 == Cfg.SipCfg.nAlwaysMapAddr || 0 == nIntranet))
			{
				pNatAddr = Cfg.SipCfg.szMapIPArray[pChObj->nIPId];
			}
			else
			{
				pNatAddr = Cfg.SipCfg.szSipIPArray[pChObj->nIPId];
			}
		}
	}
	else
	{
		if(1 == Cfg.SipCfg.nEnableNatArray[pChObj->nIPId] && Cfg.SipCfg.szMapIPArray[pChObj->nIPId] != '\0' && 1 == Cfg.SipCfg.nAlwaysMapAddr)
		{
			pNatAddr = Cfg.SipCfg.szMapIPArray[pChObj->nIPId];
		}
		else
		{
			pNatAddr = Cfg.SipCfg.szSipIPArray[pChObj->nIPId];
		}
	}
	if (pChObj->nSipTransportProtocol == 2)
	{
		ulLocalSipUsedEthPort = dwNatPort = Cfg.SipCfg.dwSipTlsPort;
	}
	else
	{
		ulLocalSipUsedEthPort = dwNatPort = Cfg.SipCfg.dwSipPortArray[pChObj->nPortId];
	}
	
	// 4. 编译一个200 OK响应给reInvite请求
	//+++start+++ added by ykf for DS-51027 客户使用SBO要实现两个功能 2017.01.03
	if (Cfg.SipCfg.nDealMedia != 0)
	{//不处理媒体流时候，要先转发下 reinvite 给绑定通道，收到绑定通道的200OK，在回200OK给它
		result = CbSynSipMsgBuildResp4Call(pEvent->nTransID, 200, pNatAddr, dwNatPort, &pAnswer);
		if(0 != result)
		{
			CbSipLogEx(ERR, "EC: build response fail in ProcessRecvReinvite(call=0x%x)\n",hCall);
			goto RECVREINVITEERR;
		}
	}

	// 5. 检查当前是否应开启Audio流工作
	if(NULL != pEvent->pRequestMsg)
	{
		pRemoteSDP = CbSynSipSDPGetInfoFromMsg(pEvent->pRequestMsg);
	}

	if (Cfg.SipCfg.nDealMedia == 0)
	{//构建一个 reinvite 发送出去	
		int	dwCallID = -1;
		SynFormatMessage* pReInviteMsg = NULL;
		SynSipCallHandle	hBindCall = NULL;

		CbSipLogEx(INFO1,"%s Build and Send ReInvite\n",__FUNCTION__);
		int nBid = GetBoardId(pCall->nAppCh);
		PCH_INFO pCh = &Board[pAppCh[pCall->nAppCh].nBId].pCh[pAppCh[pCall->nAppCh].nBCh];
		result = SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nBindCh, &hBindCall);
        if(e_SYNSIP_OK!=result || NULL==hBindCall)
        {
         	CbSipLogEx(INFO1,"%s Operation Failure\n",__FUNCTION__);
			goto RECVREINVITEERR;
        }
       	SipCall *pBindCall = (SipCall *)hBindCall;
        pBindCall->bReIvt = true;
		//构建 reinvite 的头
		result = CbSynSipMsgBuildReInviteInCall(pBindCall->nDialogID, &pReInviteMsg);
		if(e_SYNSIP_OK != result)
        {
        	if (pReInviteMsg != NULL)
			{
				CbSynSipMsgFree(pReInviteMsg);
				pReInviteMsg = NULL;
			}
         	CbSipLogEx(ERR, "EC: Build reInvite, head\n");
			goto RECVREINVITEERR;
        }

        //设置SDP
        if(NULL != pRemoteSDP)
			CbSynSipMsgSetAudioSDP(pReInviteMsg, pRemoteSDP);

		//发送 reinivte
		CbSynSipMsgSendRequestInCall(pBindCall->nDialogID, pReInviteMsg);

		if(NULL != pRemoteSDP)
		{
			CbSynSipSDPFreeResource(pRemoteSDP);
			pRemoteSDP = NULL;
		}
		if(NULL != pAnswer)
		{
			CbSynSipMsgFree(pAnswer);
			pAnswer = NULL;
		}
		return 0;
	}
	
	if(NULL == pRemoteSDP)
	{	
		CbSynSipMsgSetDefaultAudioSDP(GetBoardId(chID), pAnswer, pNatAddr, pCall->nLocalSdpAudioPort, pCall->bUseSrtpInOffer, pCall->nSrtpCryptoSize, pCall->srtpcrypto_generate, pLocalSipUsedEthIp, ulLocalSipUsedEthPort);
		CbSynSipMsgSendResp4Call(pEvent->nTransID, 200, pAnswer);//发送200响应,因为SDP可能在后继的ACK中
		CbSipLogEx(WARN, "EC: not found remote sdp in ProcessRecvReinvite(call=0x%x)\n",hCall); 
	}
	else
	{
		// BUG: 某些PBX,如Asterisk PBX会检查当前Port是否改变,如果不是原来的Port,
		//		将导致无限的re-INVITE消息被触发,永远没有办法结束re-INVITE过程,
		//		因此这里不再允许分配新的Port,直接使用上一次Socket.
		dwRtpPort = pCall->nLocalSdpAudioPort;
		//+++start+++ added by xudong for DS-10942 CALL_ON_HOLD,2012.08.20
		pConn = CbSipSDPGetConnection(pRemoteSDP);
		if (NULL == pConn)
		{
			CbSipLogEx(WARN, "EC: not found connection of remote sdp in ProcessRecvReinvite(call=0x%x)\n",hCall);
			goto RECVREINVITEERR;
		}
		pRemoteMed = CbSynSipSDPGetMediaInfo(pRemoteSDP);
		//+++start+++ added by xudong for DS-11173,2012.08.20
		if(NULL == pRemoteMed || NULL == pRemoteMed->m_port)
		{
			pRemoteMed = CbSynSipSDPGetImageMediaInfo(pRemoteSDP);
			if(NULL == pRemoteMed || NULL == pRemoteMed->m_port)
			{
			CbSipLogEx(ERR, "EC: get remote media info fail in ProcessRecvReInvite(call=0x%x)\n",hCall);
			goto UNSUPPORTEDMEDIATYPE;
			}
		}
		//+++ end +++ added by xudong for DS-11173,2012.08.20
		else
		{
			sdp_attribute_t * attribute = NULL;
			while(!CbSynSipCommonListIsEol(&pRemoteMed->a_attributes, pos))
			{
				attribute = (sdp_attribute_t*)CbSynSipCommonListGetElement(&pRemoteMed->a_attributes, pos++);
				if(!strcmp(attribute->a_att_field, "sendonly"))
				{
					bHoldflag = TRUE;
					break;
				}
			}
		}
		int nBid = GetBoardId(chID);

		nRemotePort = atoi(pRemoteMed->m_port);
		nPortDiffValue = nRemotePort - pCall->nRemotePort;
		if(strcmp(strlwr(pRemoteMed->m_media), "image") == 0)
		{
			pCall->bFaxFlag = TRUE;
		}
		CbSipLogEx(INFO1,"chid=%04d reinvite message: media is %s port is %d line %d \n",pCall->nAppCh,pRemoteMed->m_media,nRemotePort,__LINE__);
		//+++ end +++ added by xudong for DS-10942 CALL_ON_HOLD,2012.08.20
		
		// 6. 编译一个带本端信息的SDP到远端
		//+++start+++ added by xudong for sc-5427, 2011.12.29		
		if (!strcasecmp(pConn->c_addr, "0.0.0.0"))// || bHoldflag)	//modified by xudong for DS-10942,2012.08.20
		{
			result = CbSynSipSDPCompleteSdp(GetBoardId(chID),pEvent->nDialogID,	pRemoteSDP,	
				"0.0.0.0", dwRtpPort, pAnswer, pCall->nSrtpCryptoSize, pCall->srtpcrypto_generate);
		}
		else
		{
			if((1 == Cfg.SipCfg.IpCfg[nBid].nEnableRTPStun) && (0 != Cfg.SipCfg.IpCfg[nBid].nRTPNatType) &&(0 == nIntranet))
			{
				result = CbSynSipSDPCompleteSdp(GetBoardId(chID),pEvent->nDialogID,	pRemoteSDP,	
					pChObj->szStunPublicAdd, pChObj->nStunPublicPort, pAnswer, pCall->nSrtpCryptoSize, pCall->srtpcrypto_generate);
			}
			else
			{
				result = CbSynSipSDPCompleteSdp(GetBoardId(chID), pEvent->nDialogID, pRemoteSDP, pNatAddr, dwRtpPort, pAnswer, pCall->nSrtpCryptoSize, pCall->srtpcrypto_generate);
			}
		}
		//+++ end +++ added by xudong for sc-5427, 2011.12.29

		if(0 != result)
		{
			CbSipLogEx(ERR, "EC: can not complete 200ok in ProcessRecvReinvite(call=0x%x)\n", hCall); 
			goto RECVREINVITEERR;
		}

		pBodyTmp = (osip_body *)pAnswer->bodies.node->element;
		PCH_INFO pCh = &Board[pAppCh[pCall->nAppCh].nBId].pCh[pAppCh[pCall->nAppCh].nBCh];
		/*语音流转发重构，应该在ack里做，但是ack里没有sdp，所以就在这里做了*/	
		if((pRemoteMed->m_media != NULL) && (!strcmp(pRemoteMed->m_media,"image")) && Board[pAppCh[pCall->nAppCh].nBId].pCh[pAppCh[pCall->nAppCh].nBCh].nFaxMode)
		{
	#if defined(S905X_LINUX)
			if (pCh->SipMsg4Ch.bModifiedT38 == false)
			{
				S905X_T38_ATTR t38Attr;
				union s905x_ip_addr inRemoteImageAddr;
				int nRemoteImageAddrVer = IP_VERSION_V4;
// 				if (Cfg.SipCfg.nEnableIPv6 > 0)
// 				{
// 					inet_pton(AF_INET6, pConn->c_addr, &inRemoteImageAddr.ip6);
// 					nRemoteImageAddrVer = IP_VERSION_V6;
// 				}
// 				else
				{
					in_addr				TempRemoteImageAddr;
					inet_pton(AF_INET, pConn->c_addr, &TempRemoteImageAddr);
					inRemoteImageAddr.ip4.addr = TempRemoteImageAddr.s_addr;
				}
				
				SetT38Attribute(pBodyTmp, inRemoteImageAddr, nRemoteImageAddrVer, pCall->nRemotePort, nRemotePort, &t38Attr);
				t38Attr.uFaxDirection = pCh->uFaxDirection;
				HwModifyT38Attribute(pCall->nAppCh, &t38Attr);
				pCh->SipMsg4Ch.bModifiedT38 = true;
			}
			pCh->SipMsg4Ch.bFaxStat = true;
	#endif
			//这里只需要更新t38属性，不需要更改转发关系，转发关系在收到ack更新。
		}

		CbSynSipMsgSendResp4Call(pEvent->nTransID, 200, pAnswer);
		
		// 增加呼叫保持的状态
		//+++start+++ added by xudong for sc-5427, 2011.12.29
		if (!strcasecmp(pConn->c_addr, "0.0.0.0") || bHoldflag)	//modified by xudong for DS-10942,2012.08.20
		{
			SipCallSetCurrState(hCall,e_SIP_CALL_STATE_ON_HOLD,e_CALL_REASON_EVENT_ON_HOLD,TRUE);
		} 
		else
		{
			SipCallSetCurrState(hCall,e_SIP_CALL_STATE_CONNECTED,e_CALL_REASON_REMOTE_INVITING,TRUE);
		}
		//+++ end +++ added by xudong for sc-5427, 2011.12.29

		if(NULL != pRemoteSDP)
		{
			strcpy(szRemoteMeida,pRemoteMed->m_media);
			CbSynSipSDPFreeResource(pRemoteSDP);
			pRemoteSDP = NULL;
		}
	}

	
	// 7. 获得当前Audio是否启动的标志，如果开启则关闭它
	if (
		(szRemoteMeida != NULL) 
		&& ( strcmp(szRemoteMeida, "audio") == 0 || strcmp(szRemoteMeida, "image") == 0 )
		)  //传真也需要重新关闭媒体流再打开,其实这里并没有真正关闭。（做传真不能重建session，因为该通道需要一直保存，当前已经ModifyOctT38Attr change到fax relay模式了！所以需要再收到ack开启媒体流的时候，注意不要关闭term了！）
	{
		result = SipCallGetAudioRunFlag(hCall, &nAudioStarted);	
		if(e_SIP_CALL_AUDIO_OPEN == nAudioStarted)
		{
			SipCallSetAudioRunFlag(hCall, e_SIP_CALL_AUDIO_CLOSED);
			sipSoundClose((SipCall*)hCall);
			//Sleep(20);
		}
	}


	// Todo: 应增加呼叫保持的状态


	return 0;
	

RECVREINVITEERR:
	if(NULL != pRemoteSDP)
	{
		CbSynSipSDPFreeResource(pRemoteSDP);
		pRemoteSDP = NULL;
	}
	if(NULL != pAnswer)
	{
		CbSynSipMsgFree(pAnswer);
		pAnswer = NULL;
	}
	SipCallClose(hCall, e_CALL_REASON_LOCAL_REJECT, TRUE, -1, -1, FALSE);

	return -1;
	//+++start+++ added by xudong for DS-11173,201.08.20
UNSUPPORTEDMEDIATYPE:
	
	if(NULL != pRemoteSDP)
	{
		CbSynSipSDPFreeResource(pRemoteSDP);
		pRemoteSDP = NULL;
	}
	if(NULL != pAnswer)
	{
		CbSynSipMsgFree(pAnswer);
		pAnswer = NULL;
	}
	CbSynSipMsgSendResp4Call(pEvent->nTransID, 415, NULL);
	
	return -1;
	//+++ end +++ added by xudong for DS-11173,2012.08.20
}




//处理网络断开的事件
int ProcessNetworkDisconn(IN SynSipEventHandle hEvent)
{
	SipEvent* pEvent = (SipEvent*)hEvent; 
	int		  nbd	 = 0;

	// 停止事件扑获线程的工作
	g_pSipCardMgr->bPauseSipThread = TRUE;
	
	for (nbd=0; nbd<Cfg.nTotalBoards; nbd++)
	{
		if (SIPGetBoardType(nbd) != UNKNOWN_CARD_TYPE)
		{
			// 将所有的通道对象设置成不可用状态
			SipChMgrSetChannelsState(nbd, e_SIP_CHANNEL_UNUSABLE);	
			// 终止当前所有的Call对象，将对当前所有Call都抛出Release事件
			SipCallMgrTerminateCalls(nbd, e_CALL_REASON_NETWORK_ERROR);
		}
	}
		
	
	// 重新触发事件扑获线程
	g_pSipCardMgr->bPauseSipThread = FALSE;
	return 0;
}

//处理网络连接的事件
int	ProcessNetworkResume(IN SynSipEventHandle  hEvent)
{
	SipEvent* pEvent  = (SipEvent*)hEvent; 
	int		  nbd	 = 0;

	// 停止事件扑获线程的工作
	g_pSipCardMgr->bPauseSipThread = TRUE;

	for (nbd=0; nbd<Cfg.nTotalBoards; nbd++)
	{
		if (SIPGetBoardType(nbd) != UNKNOWN_CARD_TYPE)
		{	
			//向Server注册
			
			if(Cfg.SipCfg.IpCfg[nbd].bRegister && (Cfg.SipCfg.IpCfg[nbd].nRegId > 0 || Cfg.SipCfg.IpCfg[nbd].nOldRegId > 0))
			{
				int nUserNameLen = strlen(Cfg.SipCfg.IpCfg[nbd].szRegAuthUserName);
				int nOutBoundLen = strlen(Cfg.SipCfg.IpCfg[nbd].szRegOutBoundProxyAddr);
				Cfg.SipCfg.IpCfg[nbd].isUpdateRegister = FALSE;
				if(CbSynSipStackRegisterMake(nbd, Cfg.SipCfg.IpCfg[nbd].szRegUserName, 
					(nUserNameLen > 0) ? Cfg.SipCfg.IpCfg[nbd].szRegAuthUserName : NULL, 
					Cfg.SipCfg.IpCfg[nbd].szRegPasswd, Cfg.SipCfg.IpCfg[nbd].szRegReal,
					Cfg.SipCfg.IpCfg[nbd].szLocalIdentity, Cfg.SipCfg.IpCfg[nbd].szRegServerAddress, NULL, 
					(nOutBoundLen > 0) ? Cfg.SipCfg.IpCfg[nbd].szRegOutBoundProxyAddr : NULL, 
					Cfg.SipCfg.IpCfg[nbd].nRegExpires,Cfg.SipCfg.nRegExpiresoffset,&Cfg.SipCfg.IpCfg[nbd].nRegId,0,
					Cfg.SipCfg.szSipIP, Cfg.SipCfg.dwSipPortArray[0]) !=0)
				{
					/* +++ start +++ add by jince problem:OS-3335 */
					CbSipLogEx(INFO1, "A3:Net Resume, But Register Failed.\n");
				//	SipDestorySipStack(*&g_pSipCardMgr);
					/* +++ end +++ 2013.7.26 */
					return FALSE;
				}
			}
			SipChMgrSetChannelsState(nbd, e_SIP_CHANNEL_IDLE);
		}
	}
	
	
	// 重新触发事件扑获线程
	g_pSipCardMgr->bPauseSipThread = FALSE;

	return 0;
}

inline BOOL CompareRegister(PRegisterSipInfo pRegisterSipInfo,SipEvent* pEvent)
{
	char				szSvrUri[MAX_SIPIP_ADDR_LENGTH] = {0};
	char                szContact[MAX_SIPIP_ADDR_LENGTH] = {0};
    __node_t*           PTContactNode = pEvent->pRequestMsg->contacts.node ;
	if (PTContactNode == NULL)
	{
		return FALSE;
	}
	osip_contact_t *    PTContactHead = (osip_contact_t*)PTContactNode->element;
	if (PTContactHead == NULL)
	{
		return FALSE;
	}
	char	szSvrAddr[512] = {0};
    char    szContact_Svr[512] = {0};

	//直接通过注册ID判断
	if(pRegisterSipInfo->nRegisterID == pEvent->nRegID) return TRUE;

	//不行的话需要通过用户名跟注册服务器名去判断
	// 3. 先看通道本身是否注册，然后才在相应板卡搜索空闲通道
	if(ValidSipMsgHeader(pEvent, SIP_FROM_HEADER))
	{
		if(pEvent->pRequestMsg->from->url->port != NULL && strcmp(pEvent->pRequestMsg->from->url->port, "5060") != 0) //modified by xudong for DS-6660,2012.08.20
			sprintf(szSvrUri,"%s:%s",pEvent->pRequestMsg->from->url->host,pEvent->pRequestMsg->from->url->port);
		else
			sprintf(szSvrUri,"%s",pEvent->pRequestMsg->from->url->host);    //modify by liyue for SC-5859 2011-02-15
	}
	if(ValidSipMsgHeader(pEvent,SIP_CONTACT_HEADER))
	{
		if(PTContactHead->url->port != NULL)
		{
			sprintf(szContact,"%s:%s",PTContactHead->url->host,PTContactHead->url->port);
		}
		else
		{
			sprintf(szContact,"%s",PTContactHead->url->host);
		}
	}
	
	sprintf(szSvrAddr,"%s:5060",szSvrUri);
	sprintf(szContact_Svr,"%s:5060",szContact);

	if(ValidSipMsgHeader(pEvent,SIP_FROM_HEADER)&&strcmp(pRegisterSipInfo->szRegUserName,pEvent->pRequestMsg->from->url->username) == 0)
	{
		if(strcmp(pRegisterSipInfo->szRegServerAddress,szSvrAddr) == 0
			|| strcmp(pRegisterSipInfo->szRegServerAddress,szSvrUri) == 0
			|| strcmp(pRegisterSipInfo->szRegServerAddress,szContact) == 0
			|| strcmp(pRegisterSipInfo->szRegServerAddress,szContact_Svr) == 0
			)
		{
			return TRUE;
		}
	}

	return FALSE;
}
//处理注册成功的事件
int	ProcessRegisterSucced(IN SynSipEventHandle  hEvent)
{
	SipEvent* pEvent = (SipEvent*)hEvent;
	//int		  nBid = pEvent->nSE_BId;
	// +++Start+++ Added by hunnad for Nat register(SC-1911), 2008.11.7
	int		  nExpires = 3600;
	int		  nCurRegId = 0;
	int		  nProtoType = -1;
	SipChannel* pSipCh = NULL;
	// 检查NAT地址与Contact字段里的地址是否一致
	__node_t*	node;
	int			nIndex = 0;
	BOOL		bFind = FALSE;
	int			nChFrom = -1;
	int			nChTo = -1;
	int			result = 0;
	//vector<PRegisterSipInfo>::iterator iter;
	map<int,PRegisterSipInfo>::iterator iter;
	PRegisterSipInfo pRegisterSipInfo = NULL;
	CbSipLogEx(INFO3,"ProcessRegisterSucced !\n");
	if(g_mpRegisterSipInfo.size())
	{
		for (iter = g_mpRegisterSipInfo.begin();iter != g_mpRegisterSipInfo.end(); iter++)
		{
			if (iter->second != NULL && CompareRegister(iter->second,pEvent))
			{//note: 有时候注册ID会变过
				pRegisterSipInfo = (PRegisterSipInfo)iter->second;
				if (0 != Cfg.SipCfg.nEnablePolicy && Cfg.SipCfg.nSipWorkMode == 1 && pRegisterSipInfo->nRegisterID > 0)//状态代理模式下，只有代发取消注册消息会到这里释放内存
                {
                    // 删除协议栈中内存
                    if (CbSynSipStackReleaseRegObjByRID(pRegisterSipInfo->nRegisterID) != 0)
                    {
						//失败可能是被协议栈的资源管理线程给超时释放掉的SipRegReleaseTerminated
                        printf("SynSipStackReleaseRegObjByRID(%d) failed,regUsername=%s! line %d\n",pRegisterSipInfo->nRegisterID,pRegisterSipInfo->szRegUserName,__LINE__);
                    }
                    // 在协议栈成功删除后删除vector中节点及释放内存
                    delete pRegisterSipInfo;
					g_mpRegisterSipInfo.erase(iter);
					pRegisterSipInfo = NULL;
                }  
				
				break; 
			}
		}
	}
	if (pRegisterSipInfo == NULL)
	{
		CbSipLogEx(INFO3,"ProcessRegisterSucced pRegisterSipInfo NULL\n");
	}
	else
	{
		CbSipLogEx(INFO3,"ProcessRegisterSucced pRegisterSipInfo nRegisterID %d szRegUserName %s bUnRegistering %d isUpdateRegister %d\n",
			pRegisterSipInfo->nRegisterID, pRegisterSipInfo->szRegUserName, pRegisterSipInfo->bUnRegistering, pRegisterSipInfo->isUpdateRegister);
	}

	if (pEvent != NULL&& pEvent->pRequestMsg!=NULL&&pEvent->pRequestMsg->from!= NULL&&pEvent->pRequestMsg->from->url!=NULL)
	{
		CbSipLogEx(INFO3,"ProcessRegisterSucced pEvent->nRegID %d username %s\n", pEvent->nRegID, pEvent->pRequestMsg->from->url->username);
	}
    
	if (pRegisterSipInfo != NULL)
	{
		if (!pRegisterSipInfo->isUpdateRegister)
		{
			//pRegisterSipInfo->nRegisterID = pEvent->nRegID;	//不要去更新注册ID，否则会找不到了
			pRegisterSipInfo->isUpdateRegister = TRUE;
			CbSipLogEx(INFO1,"sip %s register succeed to [%s]!\n",pRegisterSipInfo->szRegUserName,pRegisterSipInfo->szRegServerAddress);
		}
		if (pRegisterSipInfo->bUnRegistering)
		{
			//pRegisterSipInfo->nRegisterID = -1;	//不要去更新注册ID，否则会找不到了
			pRegisterSipInfo->nRetryRegCount = 0;
			pRegisterSipInfo->bUnRegistering = FALSE;
			pRegisterSipInfo->isUpdateRegister = FALSE;
			//strcpy(Cfg.SipCfg.IpCfg[nBid].szRegUserName,"");
			//sprintf(Cfg.SipCfg.IpCfg[nBid].szLocalIdentity, "sip:%s@%s", 
			//	Cfg.SipCfg.IpCfg[nBid].szRegUserName, Cfg.SipCfg.szSipIP);
			CbSipLogEx(INFO1,"sip %s unregister succeed to [%s]!\n",pRegisterSipInfo->szRegUserName,pRegisterSipInfo->szRegServerAddress);
		}
		pRegisterSipInfo->nRetryRegCount = 0;
	}

	return 0;
}

// 处理注册失败的事件
int	ProcessRegisterFailed(IN SynSipEventHandle hEvent)
{
	SipEvent* 	pEvent  = (SipEvent*)hEvent; 
	int		  	nExpires = 3600;
	//int		  nBid = pEvent->nSE_BId;
	int		  	nCurRegId = 0;
	int*	  	pnRetryTime = NULL;
	int		  	nProtoType = -1;
	SipChannel* pSipCh = NULL;
	int			nChFrom = -1;
	int			nChTo = -1;
	int			result = 0;

	//vector<PRegisterSipInfo>::iterator iter;
	map<int,PRegisterSipInfo>::iterator iter;
	PRegisterSipInfo pRegisterSipInfo = NULL;
	if(g_mpRegisterSipInfo.size())
	{
		for (iter = g_mpRegisterSipInfo.begin();iter != g_mpRegisterSipInfo.end(); iter++)
		{
			if (iter->second != NULL && CompareRegister(iter->second,pEvent))
			{//note: 有时候注册ID会变过
				pRegisterSipInfo = (PRegisterSipInfo)iter->second;
				break;
			}
		}
	}
	if (pRegisterSipInfo != NULL)
	{
		nCurRegId = pRegisterSipInfo->nRegisterID;
		pnRetryTime = &pRegisterSipInfo->nRetryRegCount;
		nProtoType = pRegisterSipInfo->nSipTransportProtocol;
		nExpires = pRegisterSipInfo->nRegExpires;
	}

	/* +++ start +++ add by jince problem:DS-46956  收到423消息之后立刻发起注册 */
	if ((nCurRegId > 0) && (NULL != pEvent->pResponseMsg) && (423 == pEvent->pResponseMsg->status_code)) 
	{
        CbSynSipStackRegSendRegister(nCurRegId);
        CbSipLogEx(INFO3, "EC: Rcv 423 Msg\n");
        return 0;
	}
	/* +++ end +++ 2016.6.24 */

	if(nCurRegId > 0 && *pnRetryTime < 3)
	{
		if(NULL != pEvent->pResponseMsg)
		{
			if( (401 == pEvent->pResponseMsg->status_code) || ( 407 == pEvent->pResponseMsg->status_code) )
			{
				(*pnRetryTime)++; 
				CbSynSipStackRegisterUpdate(nProtoType, nExpires, Cfg.SipCfg.nRegExpiresoffset, pEvent->nRegID);
				CbSipLogEx(INFO1, "EC: send authentication register to server ok\n");
				return 0;
			}
		}
	}

	pnRetryTime = 0;
	if (pRegisterSipInfo != NULL)
	{
		//pRegisterSipInfo->nRegisterID = -1;
		pRegisterSipInfo->isUpdateRegister = FALSE;
		/*
		int nBId;
		for (nBId = 0; nBId < Cfg.nTotalBoards; nBId++)
		{
			if(SIPGetBoardType(nBId) != UNKNOWN_CARD_TYPE)
			{
				SipChMgrSetChannelsState(nBId, e_SIP_CHANNEL_REGFAILED);
			}
		}
		*/
		CbSipLogEx(ERR,"sip %s register failed to [%s]!\n",pRegisterSipInfo->szRegUserName,pRegisterSipInfo->szRegServerAddress);
	}

	if(pEvent->pResponseMsg != NULL && pEvent->pResponseMsg->reason_phrase != NULL
		&& pRegisterSipInfo != NULL
		&& pEvent->pResponseMsg->status_code >= 400 
		&& pEvent->pResponseMsg->status_code != 401 
		&& pEvent->pResponseMsg->status_code != 407)
	{
		//将sip注册失败原因写入告警文件，zhahaobing for DS-57540
		char tmp1[4096];
		snprintf(tmp1,sizeof(tmp1),"sip %s(password:%s) register failed to [%s]:%d %s",
			pRegisterSipInfo->szRegUserName,pRegisterSipInfo->szRegPasswd,
			pRegisterSipInfo->szRegServerAddress,pEvent->pResponseMsg->status_code,
			pEvent->pResponseMsg->reason_phrase);
		WriteToFile1("warning.log",tmp1,1);
	}
	return 0;
}

//+++start+++ added by xudong for sip truck,2013.03.15
int	SipGetLocalIdentityByRegId(IN int ChID, IN int nRegId, OUT char*	szLocalIdentity)
{
	int			result = 0;
	SipChannel*	pSipCh = NULL;	
	int			bEnCallerStr = FALSE;
	char		szCallerStr[MAX_SIPIP_ADDR_LENGTH];
	int			nBid = GetBoardId(ChID);
	BOOL		bEnUserName = FALSE;/*UserName是否被指定*/
	char 		szUserNameStr[MAX_SIPIP_ADDR_LENGTH] = {0};
	char 		szDisplayNameStr[MAX_SIPIP_ADDR_LENGTH] = {0};
	BOOL		bEnIPAddr = FALSE;
	char		szIPAddr[MAX_SIPIP_ADDR_LENGTH] = {0};

	ESynCardType eCardType = UNKNOWN_CARD_TYPE;
	//vector<PRegisterSipInfo>::iterator iter;
	map<int,PRegisterSipInfo>::iterator iter;
	PRegisterSipInfo pRegisterSipInfo = NULL;
	eCardType = SIPGetBoardType(nBid);
	if(eCardType == UNKNOWN_CARD_TYPE)
	{
		CbSipLogEx(ERR, "EC: This card is not a IP card(BoardID=%d)\n",nBid);
		return -1;
	}
	
	/*for (iter = g_mpRegisterSipInfo.begin(); iter != g_mpRegisterSipInfo.end(); iter++)
	{
		if (iter->second->nRegisterID == nRegId)
		{
			pRegisterSipInfo = (PRegisterSipInfo)iter->second;
		}
	}
	if (pRegisterSipInfo == NULL)
	{
		return -1;
	}*/
	iter = g_mpRegisterSipInfo.find(nRegId);
	if(iter == g_mpRegisterSipInfo.end())
	{
		return -1;
	}
	else
	{
		pRegisterSipInfo = (PRegisterSipInfo)iter->second;
	}

	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	/* Locate the Channel in ChMgr */
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, ChID, &pSipCh);
	if(result!=0 || pSipCh==NULL )
		return -1;

	if(1 == Cfg.SipCfg.nEnableNatArray[pSipCh->nIPId] && Cfg.SipCfg.szMapIPArray[pSipCh->nIPId] != '\0')
	{
		strcpy(szIPAddr, Cfg.SipCfg.szMapIPArray[pSipCh->nIPId]);
	}
	else
	{
		strcpy(szIPAddr, Cfg.SipCfg.szSipIPArray[pSipCh->nIPId]);
	}

	if(SipChGetIPAddr(pSipCh,&bEnIPAddr,MAX_SIPIP_ADDR_LENGTH,szIPAddr) != 0)
	{
		return -1;
	}

	if(SipChGetCallerId(pSipCh, &bEnCallerStr, MAX_SIPIP_ADDR_LENGTH, szCallerStr) != 0)
	{
		return -1;
	}

	if (0 == Cfg.SipCfg.nSetDisplayName)
	{//设置DisplayName 默认不显示
		szDisplayNameStr[0] = '\0';
	}
	else
	{//设置DisplayName 显示真实主叫号码
		snprintf(szDisplayNameStr, MAX_SIPIP_ADDR_LENGTH, "\"%s\"", szCallerStr);
	}

	if (0 == Cfg.SipCfg.nSetUsername)
	{//设置UserName 默认显示变换后的号码
		if(SipChGetUserName(pSipCh,&bEnUserName,MAX_SIPIP_ADDR_LENGTH,szUserNameStr) != 0)
		{
			return -1;
		}
	}
	else
	{//设置UserName 显示真实主叫号码
		strcpy(szUserNameStr, szCallerStr);
	}
	

	if (pRegisterSipInfo->nRegisterID > 0 && pRegisterSipInfo->isUpdateRegister)
	{
		wsprintf(szLocalIdentity, "%s <sip:%s@%s>", szDisplayNameStr, szUserNameStr, pRegisterSipInfo->szRegServerAddress);
	}
	else 
	{
		wsprintf(szLocalIdentity, "%s <sip:%s@%s>", szDisplayNameStr, szUserNameStr, szIPAddr);
	}

	CbSipLogEx(ERR, "EC: in SipGetLocalIdentityByRegId: szLocalIdentity=%s\n",szLocalIdentity);
	return 0;
}
//+++ end +++ added by xudong for sip truck,2013.03.15

int	SipSetChIPId(IN int ChID, IN int nIPId, int nPortId, int nSipTransportProtocol, BOOL bUseSrtpInOffer, BOOL bIms, char *szOutBoundIP, int nOutBoundPort)
{
	int							result = 0;
	SipChannel*					pSipCh = NULL;
	SynSipCallHandle			hCall = NULL;
	SipCall*					pCall = NULL;
	int							nBid = GetBoardId(ChID);

	SmartLock smtLock(&csSipGlobalLock);
	smtLock.SLock();
	ESynCardType eCardType = UNKNOWN_CARD_TYPE;
	eCardType = SIPGetBoardType(nBid);
	if (eCardType == UNKNOWN_CARD_TYPE)
	{
		CbSipLogEx(ERR, "EC: This card is not a IP card(BoardID=%d)\n", nBid);
		return -1;
	}

	if (0 != CheckSipCardMgr(g_pSipCardMgr, 0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;

	}
	/* Locate the Channel in ChMgr */
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, ChID, &pSipCh);
	if (result != 0 || pSipCh == NULL)
		return -1;

	pSipCh->nIPId = nIPId<ETH_NUM?nIPId:0;
	pSipCh->nPortId = nPortId<MAX_SIP_PORT_NUM?nPortId:0;
	pSipCh->nSipTransportProtocol = nSipTransportProtocol;
	pSipCh->bUseSrtpInOffer = bUseSrtpInOffer;
	pSipCh->bIms = bIms;
	if(szOutBoundIP != NULL)
		sprintf(pSipCh->szOutBoundIP, "%s:%d", szOutBoundIP, nOutBoundPort);
	pSipCh->nOutBoundPort = nOutBoundPort;
	//查找当前通道是否存在call，（有call说明有呼入了！需要设置一下IPId）
	// 2. Locate the Active Call Object
	if (SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, ChID, &hCall) != 0)
	{
		//没有call，说明还没开始外呼，此处无需设置。
		return 0;
	}
	pCall = (SipCall*)hCall;

	pCall->bUseSrtpInOffer = bUseSrtpInOffer;	//有呼入了也设置一下，呼入的呼叫也有可能遇到需要发起sdp offer的时候！

	result = CbSynSipMsgSetCallParams(pCall->nCallID, pSipCh->nIPId, pSipCh->nPortId);
	if (0 != result)
	{
		CbSipLogEx(ERR, "CallObj:set ipid fail in set chid(call=0x%x)\n", hCall);
		return 0;
	}
	return 0;
}



int	SipGetLocalIdentity(IN int ChID, OUT char*	szLocalIdentity)
{
	int			result = 0;
	SipChannel*	pSipCh = NULL;	
	int			bEnCallerStr = FALSE;
	char		szCallerStr[MAX_SIPIP_ADDR_LENGTH];
	int			nBid = GetBoardId(ChID);
	BOOL		bEnUserName = FALSE;/*UserName是否被指定*/
	char 		szUserNameStr[MAX_SIPIP_ADDR_LENGTH] = {0};
	char 		szDisplayNameStr[MAX_SIPIP_ADDR_LENGTH] = {0};
	BOOL		bEnIPAddr = FALSE;
	char		szIPAddr[MAX_SIPIP_ADDR_LENGTH] = {0};

	ESynCardType eCardType = UNKNOWN_CARD_TYPE;
	eCardType = SIPGetBoardType(nBid);
	if(eCardType == UNKNOWN_CARD_TYPE)
	{
		CbSipLogEx(ERR, "EC: This card is not a IP card(BoardID=%d)\n",nBid);
		return -1;
	}
	
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	/* Locate the Channel in ChMgr */
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, ChID, &pSipCh);
	if(result!=0 || pSipCh==NULL )
		return -1;

	if(1 == Cfg.SipCfg.nEnableNatArray[pSipCh->nIPId] && Cfg.SipCfg.szMapIPArray[pSipCh->nIPId] != '\0')
	{
		strcpy(szIPAddr, Cfg.SipCfg.szMapIPArray[pSipCh->nIPId]);
	}
	else
	{
		strcpy(szIPAddr, Cfg.SipCfg.szSipIPArray[pSipCh->nIPId]);
	}

	if(SipChGetIPAddr(pSipCh,&bEnIPAddr,MAX_SIPIP_ADDR_LENGTH,szIPAddr) != 0)
	{
		return -1;
	}

	if(SipChGetCallerId(pSipCh, &bEnCallerStr, MAX_SIPIP_ADDR_LENGTH, szCallerStr) != 0)
	{
		return -1;
	} 

	if (0 == Cfg.SipCfg.nSetDisplayName)
	{//设置DisplayName 默认不显示
		szDisplayNameStr[0] = '\0';
	}
	else
	{//设置DisplayName 显示真实主叫号码
		snprintf(szDisplayNameStr, MAX_SIPIP_ADDR_LENGTH, "\"%s\"", szCallerStr);/*pSipCh->SipChRegInfo.szChDisplayName*/
	}

	if (0 == Cfg.SipCfg.nSetUsername)
	{//设置UserName 默认显示变换后的号码
		if(SipChGetUserName(pSipCh,&bEnUserName,MAX_SIPIP_ADDR_LENGTH,szUserNameStr) != 0)
		{
			return -1;
		}
	}
	else
	{//设置UserName 显示真实主叫号码
		strcpy(szUserNameStr, szCallerStr);
	} 
	
	if(Cfg.SipCfg.IpCfg[nBid].nRegId > 0)
	{
		wsprintf(szLocalIdentity, "%s <sip:%s@%s>",szDisplayNameStr, szUserNameStr, Cfg.SipCfg.IpCfg[nBid].szRegServerAddress);
	}
	else 
	{
		wsprintf(szLocalIdentity, "%s <sip:%s@%s>", szDisplayNameStr, szUserNameStr, szIPAddr);
	}
		
	return 0;
}

int	SipGetLocalIdentity_ipv6(IN int ChID, OUT char*	szLocalIdentity)
{
	int			result = 0;
	SipChannel*	pSipCh = NULL;	
	int			bEnCallerStr = FALSE;
	char		szCallerStr[MAX_SIPIP_ADDR_LENGTH];
	int			nBid = GetBoardId(ChID);
	BOOL		bEnUserName = FALSE;/*UserName是否被指定*/
	char 		szUserNameStr[MAX_SIPIP_ADDR_LENGTH] = {0};
	BOOL		bEnIPAddr = FALSE;
	char		szIPAddr[MAX_SIPIP_ADDR_LENGTH] = {0};
	char		szIPAddr_v6[MAX_SIPIP_ADDR_LENGTH] = {0};
	ESynCardType eCardType = UNKNOWN_CARD_TYPE;
	eCardType = SIPGetBoardType(nBid);
	if(eCardType == UNKNOWN_CARD_TYPE)
	{
		CbSipLogEx(ERR, "EC: This card is not a IP card(BoardID=%d)\n",nBid);
		return -1;
	}

	strcpy(szUserNameStr, Cfg.SipCfg.IpCfg[nBid].szRegUserName);
	strcpy(szCallerStr,Cfg.SipCfg.IpCfg[nBid].szRegDisplayName);
	if(0 != CheckSipCardMgr(g_pSipCardMgr,0))
	{
		CbSipLogEx(ERR, "Sip Card Mgr is Not Ready\n");
		return -1;
		
	}
	/* Locate the Channel in ChMgr */
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, ChID, &pSipCh);
	if(result!=0 || pSipCh==NULL )
		return -1;

	strcpy(szIPAddr_v6, Cfg.SipCfg.szSipIPV6Array[pSipCh->nIPId]);
	strcpy(szIPAddr, Cfg.SipCfg.szSipIPArray[pSipCh->nIPId]);


	if(SipChGetIPAddr(pSipCh,&bEnIPAddr,MAX_SIPIP_ADDR_LENGTH,szIPAddr) != 0)
	{
		return -1;
	}

	if(SipChGetCallerId(pSipCh, &bEnCallerStr, MAX_SIPIP_ADDR_LENGTH, szCallerStr) != 0)
	{
		return -1;
	}
	if(SipChGetUserName(pSipCh,&bEnUserName,MAX_SIPIP_ADDR_LENGTH,szUserNameStr) != 0)
	{
		return -1;
	}
	szCallerStr[0] = '\0'; 

	//通道注册了
	if (pSipCh->SipChRegInfo.nChRegId > 0)
	{
		strcpy(pSipCh->SipChRegInfo.szChDisplayName,Cfg.SipCfg.IpCfg[nBid].szRegDisplayName);
		if(TRUE == bEnCallerStr)
		{
		//	wsprintf(szLocalIdentity, "\"%s\" <sip:%s@%s>", szCallerStr, pSipCh->SipChRegInfo.szChUserName,pSipCh->SipChRegInfo.szChServerAddress);	//masked by xudong for sc-5333, 2011.12.29
			//+++start+++ added by xudong for sc-5333, 2011.12.29
			if (1 == Cfg.SipCfg.nSetUsername)
			{
				wsprintf(szLocalIdentity, "\"%s\" <sip:%s@%s>", szCallerStr, szUserNameStr,pSipCh->SipChRegInfo.szChServerAddress);
			}
			else
			{
				wsprintf(szLocalIdentity, "\"%s\" <sip:%s@%s>", szCallerStr, pSipCh->SipChRegInfo.szChUserName,pSipCh->SipChRegInfo.szChServerAddress);
			}
			//+++ end +++ added by xudong for sc-5333, 2011.12.29
		}
		else 
		{
			//wsprintf(szLocalIdentity, "\"%s\" <sip:%s@%s>", pSipCh->SipChRegInfo.szChDisplayName, pSipCh->SipChRegInfo.szChUserName,pSipCh->SipChRegInfo.szChServerAddress);	//masked by xudong for sc-5333, 2011.12.29
			//+++start+++ added by xudong for sc-5333, 2011.12.29
			if(1 == Cfg.SipCfg.nSetUsername)
			{
				wsprintf(szLocalIdentity, "\"%s\" <sip:%s@%s>", pSipCh->SipChRegInfo.szChDisplayName,szUserNameStr,pSipCh->SipChRegInfo.szChServerAddress);
				
			}
			else
			{
				wsprintf(szLocalIdentity, "\"%s\" <sip:%s@%s>", pSipCh->SipChRegInfo.szChDisplayName, pSipCh->SipChRegInfo.szChUserName,pSipCh->SipChRegInfo.szChServerAddress);
				
			}
			//+++ end +++ added by xudong for sc-5333, 2011.12.29
		}

		return 0;
	}
	
	if(TRUE == bEnCallerStr)
	{
	
		if(Cfg.SipCfg.IpCfg[nBid].nRegId > 0)
		{
			//wsprintf(szLocalIdentity, "\"%s\" <sip:%s@%s>", szCallerStr,Cfg.SipCfg.IpCfg[nBid].szRegUserName, Cfg.SipCfg.IpCfg[nBid].szRegServerAddress);	//masked by xudong for sc-5333, 2011.12.29
			//+++start+++ added by xudong for sc-5333, 2011.12.29
			if(1 == Cfg.SipCfg.nSetUsername)
			{
				wsprintf(szLocalIdentity, "\"%s\" <sip:%s@%s>", szCallerStr,szUserNameStr, Cfg.SipCfg.IpCfg[nBid].szRegServerAddress);
				
			}
			else
			{
				wsprintf(szLocalIdentity, "\"%s\" <sip:%s@%s>", szCallerStr,Cfg.SipCfg.IpCfg[nBid].szRegUserName, Cfg.SipCfg.IpCfg[nBid].szRegServerAddress);
				
			}
			//+++ end +++ added by xudong for sc-5333, 2011.12.29
		}
		else 
		{
			wsprintf(szLocalIdentity, "<sip:%s@[%s]>", szUserNameStr, szIPAddr_v6);
		}
		
	}
	else
	{

		if(Cfg.SipCfg.IpCfg[nBid].nRegId > 0)
		{
			//wsprintf(szLocalIdentity, "\"%s\" <sip:%s@%s>", Cfg.SipCfg.IpCfg[nBid].szRegDisplayName,Cfg.SipCfg.IpCfg[nBid].szRegUserName, Cfg.SipCfg.IpCfg[nBid].szRegServerAddress);	//masked by xudong for sc-5333, 2011.12.29
			//+++start+++ added by xudong for sc-5333, 2011.12.29
			if(1 == Cfg.SipCfg.nSetUsername)
			{
				wsprintf(szLocalIdentity, "\"%s\" <sip:%s@%s>", Cfg.SipCfg.IpCfg[nBid].szRegDisplayName,szUserNameStr, Cfg.SipCfg.IpCfg[nBid].szRegServerAddress);
				
			}
			else
			{
				wsprintf(szLocalIdentity, "\"%s\" <sip:%s@%s>", Cfg.SipCfg.IpCfg[nBid].szRegDisplayName,Cfg.SipCfg.IpCfg[nBid].szRegUserName, Cfg.SipCfg.IpCfg[nBid].szRegServerAddress);
				
			}
			//+++ end +++ added by xudong for sc-5333, 2011.12.29
		}
		else 
		{
			wsprintf(szLocalIdentity, "<sip:%s@[%s]>", szUserNameStr, szIPAddr_v6);
		}
	}
	
	return 0;
}
//对呼叫消息的SDP部分进行处理，启动语音流，主动启动语音
int	SipUtilsStartMediaStreams2(IN int Did, IN BOOL isCallee,IN int bSDPinRsp,
	IN SynFormatMessage* pRspMsg, IN SynSipCallHandle hCall,  IN SynSDPMessage* pLocalSDP,
	IN SynSDPMessage* pRemoteSDP,UCHAR enc_flag, UCHAR enc11_value)
{
	int					result = 0;
	SynSDPMessage* 		pLocalSDPTemp = NULL;
	SynSDPMessage* 		pRemoteSDPTemp = NULL;
#ifdef OCT_LINUX
	SynSDPConnection*	pLocalConn = NULL;
	SipChannel*			pSipCh = NULL;
#endif
	SynSDPConnection*	pConnection = NULL;
	SynSDPMedia*		pLocalMed = NULL;
	SynSDPMedia*		pRemoteMed = NULL;
	SynSDPAttribute*	pLocalAttr = NULL;
	SynSDPAttribute*	pRemoteAttr = NULL;
	char*				pTmpPayload = NULL;
	int					nAmrAlign=0;									//协商后的amr编码是否字节对齐
	int					nAudioPort = 0;
	ESipMediaControlType nLocalAudioDirection = e_SYNSIP_MEDIATYPE_SENDRECV;
	ESipMediaControlType nRemoteAudioDirection = e_SYNSIP_MEDIATYPE_SENDRECV;

	int					nTvPostion = 0;
	char*				pTvStrPos = NULL;
	char				pTvBufferPayl[8] = {'\0'};	
	int					nTvRemoteNum = 0;
	BOOL				bTvSetRemotePl = FALSE;
	SipCall*			pSipCall = NULL;				
	int					nBid = -1;
	int					nBCh = -1;
	RTPCodecSize sRtpCodecSize;		//added by netwolf for sc-5993
	int					nTempPayload = -1;
	SynSDPAttribute*	pRemoteAttrPtime = NULL;
	int					nPtime = -1;


	SalSrtpCryptoAlgo srtpcrypto_remote[SDP_CRYPTO_LINE_MAX];
	int srtpcrypto_remote_count = 0;
	SalSrtpCryptoAlgo srtpcrypto_local[SDP_CRYPTO_LINE_MAX];
	int srtpcrypto_local_count = 0;
	int i = 0;
	int					nIndex = -1;
	int					nSendDTMFType = 0;
	int					nFaxMode = 0;








	if( NULL==hCall)
	{
		CbSipLogEx(ERR, "EC: param is invalid in SipUtilsStartMediaStreams2()\n");		
		return -1;
	}
	//+++start+++ added by ykf for DS-51027 客户使用SBO要实现两个功能 2017.01.03
	if (Cfg.SipCfg.nDealMedia == 0)
	{//不处理媒体流，让2个终端直接通信
		return 0;
	}
	//+++end+++ added by ykf for DS-51027
	pSipCall = (SipCall *)hCall;
	if (!ValidateAppCh(pSipCall->nAppCh))
	{
		wErrorCode = C_ERROR_INVALID_APPCH;
		wsprintf(szSsmErrMsg, "Get the invalid appch in SipUtilsStartMediaStreams2()!/n");		
		return -1;
	}
	nBid = GetBoardId(pSipCall->nAppCh);
	nBCh = GetBChId(pSipCall->nAppCh);

	PCH_INFO pChInfo = &Board[pAppCh[pSipCall->nAppCh].nBId].pCh[pAppCh[pSipCall->nAppCh].nBCh];
	if (pChInfo->bEnOpTA)
    {
       ClearToneAnalyzeResult(pChInfo);
       StartToneAnalyze(pChInfo, NULL);
    }
#ifdef OCT_LINUX
	result = SipChMgrFindCh(g_pSipCardMgr->hChMgr, pSipCall->nAppCh, &pSipCh);
	if(0 != result)
	{
		CbSipLogEx(ERR, "EC: not found channel in SipUtilsStartMediaStreams2(call=0x%x,chid=%04d)\n",hCall,pSipCall->nAppCh);
		return -1 ;
	}
	pSipCh->Siprecvrtpinfo.dwRecvRtpCount = 0;
	pSipCh->Siprecvrtpinfo.dwWaitRtpTime = 0;
#endif
	// 1. 检查本端和远端的SDP信息的完整性
	if(pLocalSDP == NULL)
		pLocalSDPTemp = pLocalSDP = CbSynSipSDPGetInfoFromMessage(pRspMsg);
	if(pRemoteSDP == NULL)
		pRemoteSDPTemp = pRemoteSDP = CbSynSipSDPGetRemoteInfoFromID(Did);
	if(NULL==pRemoteSDP || NULL==pLocalSDP)
	{
		CbSipLogEx(ERR, "EC: no sdp info in SipUtilsStartMediaStreams2(local=%s,remote=%s)\n",  \
			(pLocalSDP==NULL)?"NULL":"Not NULL", (pRemoteSDP==NULL)?"NULL":"Not NULL");
		
		goto STARTMEDIASTREAMERR2;
	}
	
	// 2. 获得远端SDP内容的M行信息
	pRemoteMed = CbSynSipSDPGetMediaInfo(pRemoteSDP);
	if(pRemoteMed==NULL || pRemoteMed->m_port==NULL)
	{
		CbSipLogEx(ERR, "EC: get media fail by remote in SipUtilsStartMediaStreams2\n");
		goto STARTMEDIASTREAMERR2;
	}
	
	// 3. 获得远端SDP内容的C行信息
	pConnection = CbSipSDPGetConnection(pRemoteSDP);
	if(pConnection==NULL || pConnection->c_addr==NULL)
	{
		CbSipLogEx(ERR, "EC: get c line fail by remote in SipUtilsStartMediaStreams2\n");
		goto STARTMEDIASTREAMERR2;
	}
#ifdef OCT_LINUX
	pLocalConn = CbSipSDPGetConnection(pLocalSDP);
	if(pLocalConn==NULL || pLocalConn->c_addr==NULL)
	{
		CbSipLogEx(ERR, "EC: get c line fail by local in SipUtilsStartMediaStreams2\n");
		goto STARTMEDIASTREAMERR2;
	}
	if (!strcmp(pLocalConn->c_addr,pConnection->c_addr))
	{
		pSipCh->Siprecvrtpinfo.bSameIpaddr = 1;
	}
	else
	{
		pSipCh->Siprecvrtpinfo.bSameIpaddr = 0;
	}
#endif
	// 4. 将远端的IP与Port暂时保存下来
	SipCallSetRemoteSDPInfo(hCall, atoi(pRemoteMed->m_port), (pConnection->c_addr));
	

	// 5. 获得本端SDP的M行信息
	pLocalMed = CbSynSipSDPGetMediaInfo(pLocalSDP);
	if(pLocalMed!=NULL && pLocalMed->m_port!=NULL)
		nAudioPort = atoi(pLocalMed->m_port);
	

	// 6. 以被叫的Payload为搜索基础，创建语音流
	if((NULL!=pLocalMed) && (nAudioPort>0))
	{

		pTmpPayload = (char*)CbSynSipCommonListGetElement(&pLocalMed->m_payloads, 0);

			
		// 7. 对Call进行赋值,包括"Payload值、Media的方向"

		//设置当前会话使用的Audio格式，该值为标准RTP Payload值
		if(NULL != pTmpPayload)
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
						if(nTempPayload>95)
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

							//根据协商得到的最终远端的amr payload值，得到远端amr的字节对齐属性，并传递给oct！
							if (nTempPayload == 96)
							{
								if (pRemoteAttrPtime != NULL && 0 == CbSynSipCommonStrncasecmp(pRemoteAttrPtime->a_att_field, "fmtp", 4))
								{
									if (strstr(pRemoteAttrPtime->a_att_value, "octet-align=1") == NULL) //不支持的amr对齐格式要跳过这种amr！
									{
										nAmrAlign = 0;
									}
									else
									{
										nAmrAlign = 1;
									}
								}
							}
							break;
						}
					}
					nPos2++;
				} while (pRemoteAttr != NULL);

				//++start++ add by fangbo for OS-12803, 2018-11-19 获取消息中第一次出现的ptime
				int nPosPtime = 0;
				SynSDPAttribute *pAttrPtime = NULL;
				do 
				{
					pAttrPtime = (SynSDPAttribute*)CbSynSipCommonListGetElement(&pRemoteMed->a_attributes, nPosPtime);
					if (pAttrPtime != NULL && 0 == CbSynSipCommonStrncasecmp(pAttrPtime->a_att_field, "ptime", 5))
					{
						if (pAttrPtime->a_att_value != NULL)
						{
							nPtime = atoi(pAttrPtime->a_att_value);
							break;	 //只要获取到了ptime值就出来
						}
					}

					nPosPtime++;
				}while(pAttrPtime != NULL);

				if (-1 == nPtime)
				{
					if (g_SipTrunkCodecInfo[pChInfo->nSIPtrunkIndex].nCodecCount > 0)
					{
						memcpy(&Cfg.SipCfg.IpCfg[nBid].SipTrunkCodec[pChInfo->nSIPtrunkIndex],&g_SipTrunkCodecInfo[pChInfo->nSIPtrunkIndex],sizeof(g_SipTrunkCodecInfo[pChInfo->nSIPtrunkIndex]));
						memset(&g_SipTrunkCodecInfo[pChInfo->nSIPtrunkIndex],0,sizeof(g_SipTrunkCodecInfo[pChInfo->nSIPtrunkIndex]));
					}
					int nCodecLstNum = 0;
					for (nCodecLstNum = 0; nCodecLstNum < Cfg.SipCfg.IpCfg[nBid].SipTrunkCodec[pChInfo->nSIPtrunkIndex].nCodecCount; nCodecLstNum++)
					{
						if (nTempPayload == Cfg.SipCfg.IpCfg[nBid].SipTrunkCodec[pChInfo->nSIPtrunkIndex].nCodecLst[nCodecLstNum])
						{
							nPtime = Cfg.SipCfg.IpCfg[nBid].SipTrunkCodec[pChInfo->nSIPtrunkIndex].nCodecTime[nCodecLstNum];
						}
					}	
				}
				//++end++ add by fangbo for OS-12803, 2018-11-19 获取消息中第一次出现的ptime
			}
			pSipCall->nCurrPayload = nTempPayload;
			pSipCall->nRtpPayload = atoi(pTmpPayload);
			//+++ start add by ym for DS-40643 ptime自适应 2015/11/05
			pSipCall->nPtime = nPtime;
			//+++ end add by ym for DS-40643 ptime自适应 2015/11/05	
			//printf("%s at line %d currpayload=%d,nRtpPayload=%d,nPtime=%d\n", __FUNCTION__, __LINE__, pSipCall->nCurrPayload, pSipCall->nRtpPayload, nPtime);
			CbSipLogEx(INFO1, "EC: get nCurrPayload=%d in SipUtilsStartMediaStreams2\n",pSipCall->nCurrPayload);
		}
		
		nLocalAudioDirection = CbSynSipSDPAnalyseAttr(pLocalSDP, pLocalMed); 
		SipCallSetAudioDirection(hCall, TRUE, nLocalAudioDirection);		
		
		nRemoteAudioDirection = CbSynSipSDPAnalyseAttr(pRemoteSDP, pRemoteMed); 
		SipCallSetAudioDirection(hCall, FALSE, nRemoteAudioDirection);
		
		if(nLocalAudioDirection == e_SYNSIP_MEDIATYPE_SENDRECV) //重设本端语音方向为单向
		{
			if(nRemoteAudioDirection == e_SYNSIP_MEDIATYPE_SENDONLY)
				SipCallSetAudioDirection(hCall, TRUE, e_SYNSIP_MEDIATYPE_RECVONLY);
			else if(nRemoteAudioDirection == e_SYNSIP_MEDIATYPE_RECVONLY)
				SipCallSetAudioDirection(hCall, TRUE, e_SYNSIP_MEDIATYPE_SENDONLY);
		}
	
		
		// 8. 获得远端SDP信息中telephone-event的payload号码
		do 
		{
			pRemoteAttr = (SynSDPAttribute*)CbSynSipCommonListGetElement(&pRemoteMed->a_attributes, nTvPostion);
			if(NULL == pRemoteAttr)
			{
				nTvRemoteNum = 101; //如果没有，设置成默认值101
				break;					
			}
			
			// 如果找到telephone-event信息，获得其使用的payload值
			if(0 == CbSynSipCommonStrncasecmp(pRemoteAttr->a_att_field, "rtpmap", 6))
			{
				if(NULL != pRemoteAttr->a_att_value)
				{
					pTvStrPos = strstr(pRemoteAttr->a_att_value, "telephone-event/8000");
					if(NULL != pTvStrPos)
					{
						nTvPostion = pTvStrPos - pRemoteAttr->a_att_value;
						strncpy(pTvBufferPayl, pRemoteAttr->a_att_value, nTvPostion);
						pTvBufferPayl[nTvPostion-1] = '\0'; //Is breakspace
						nTvRemoteNum = atoi(pTvBufferPayl);
						break;
					}
				}
			}
			nTvPostion++;
		} while(pRemoteAttr != NULL);
		
		
		// 9. 检查获得的TV值是否符合RTP协议要求
		if(nTvRemoteNum>95 && nTvRemoteNum<128)
		{
			bTvSetRemotePl = TRUE;
			//设置远端的RFC2833 DTMF TV Payload值
			pSipCall->nDynTvNumber = nTvRemoteNum;
		}
		if(!bTvSetRemotePl)
			nTvRemoteNum = 0;	


		//检查是否是要启动srtp语音流
		if (strcmp(pRemoteMed->m_proto, "RTP/SAVP") == 0
			&& strcmp(pLocalMed->m_proto, "RTP/SAVP") == 0) //两端使用srtp才开启srtp，否则不开启srtp！
		{
			//检查最终协商结果，从两个sdp的a属性里取出key，并传递到网卡驱动里！
			//当前函数本端是sdp answer，所以以local为准！
			//读取本端crypto列表
			srtpcrypto_local_count = 0;	
			int nPos2 = 0;
			do
			{
				pLocalAttr = (SynSDPAttribute*)CbSynSipCommonListGetElement(&pLocalMed->a_attributes, nPos2);
				if (NULL == pLocalAttr)
				{
					break;
				}

				if (0 == CbSynSipCommonStrncasecmp(pLocalAttr->a_att_field, "crypto", 6))
				{
					int tag;
					int suite;
					char name[100] = "";
					char master_key[SAL_SRTP_KEY_SIZE] = "";
					char parameters[100] = "";
					int nb = sscanf(pLocalAttr->a_att_value, "%d %256s inline:%256s %256s",
						&tag,
						name,
						master_key,
						parameters);

					CbSipLogEx(INFO1, "srtp 2nb=%d,local tag =%d ,name=%s,masterkey=%s,parameters=%s\n", nb, tag, name, master_key, parameters);


					if (nb == 3 && srtpcrypto_local_count < SDP_CRYPTO_LINE_MAX) //必须3个参数，否则跳过！暂不支持带参数的情况.
					{
						if (keywordcmp("AES_CM_128_HMAC_SHA1_80", name) == 0)
						{
							srtpcrypto_local[srtpcrypto_local_count].tag = tag;
							srtpcrypto_local[srtpcrypto_local_count].suite = MS_AES_128_SHA1_80;
							strcpy(srtpcrypto_local[srtpcrypto_local_count].master_key, master_key);
							srtpcrypto_local_count++;
						}
						else if (keywordcmp("AES_CM_128_HMAC_SHA1_32", name) == 0)
						{
							srtpcrypto_local[srtpcrypto_local_count].tag = tag;
							srtpcrypto_local[srtpcrypto_local_count].suite = MS_AES_128_SHA1_32;
							strcpy(srtpcrypto_local[srtpcrypto_local_count].master_key, master_key);
							srtpcrypto_local_count++;
						}
						else if (keywordcmp("AES_256_CM_HMAC_SHA1_80", name) == 0)
						{
							srtpcrypto_local[srtpcrypto_local_count].tag = tag;
							srtpcrypto_local[srtpcrypto_local_count].suite = MS_AES_256_SHA1_80;
							strcpy(srtpcrypto_local[srtpcrypto_local_count].master_key, master_key);
							srtpcrypto_local_count++;
						}
						else if (keywordcmp("AES_256_CM_HMAC_SHA1_32", name) == 0)
						{
							srtpcrypto_local[srtpcrypto_local_count].tag = tag;
							srtpcrypto_local[srtpcrypto_local_count].suite = MS_AES_256_SHA1_32;
							strcpy(srtpcrypto_local[srtpcrypto_local_count].master_key, master_key);
							srtpcrypto_local_count++;
						}

					}
				}
				nPos2++;
			} while (pLocalAttr != NULL);


			//读取remote cryptp列表
			srtpcrypto_remote_count = 0;
			nPos2 = 0;
			do
			{
				pRemoteAttr = (SynSDPAttribute*)CbSynSipCommonListGetElement(&pRemoteMed->a_attributes, nPos2);
				if (NULL == pRemoteAttr)
				{
					break;
				}

				if (0 == CbSynSipCommonStrncasecmp(pRemoteAttr->a_att_field, "crypto", 6))
				{
					int tag;
					int suite;
					char name[100] = "";
					char master_key[SAL_SRTP_KEY_SIZE] = "";
					char parameters[100] = "";
					int nb = sscanf(pRemoteAttr->a_att_value, "%d %256s inline:%256s %256s",
						&tag,
						name,
						master_key,
						parameters);

					CbSipLogEx(INFO1, "srtp 2nb = %d ,remote tag =%d ,name=%s,masterkey=%s,parameters=%s\n",nb, tag, name, master_key, parameters);


					if (nb == 3 && srtpcrypto_remote_count < SDP_CRYPTO_LINE_MAX) //必须3个参数，否则跳过！暂不支持带参数的情况.而且当前记录的masterkey没有大于4.
					{
						if (keywordcmp("AES_CM_128_HMAC_SHA1_80", name) == 0)
						{
							srtpcrypto_remote[srtpcrypto_remote_count].tag = tag;
							srtpcrypto_remote[srtpcrypto_remote_count].suite = MS_AES_128_SHA1_80;
							strcpy(srtpcrypto_remote[srtpcrypto_remote_count].master_key, master_key);
							srtpcrypto_remote_count++;
						}
						else if (keywordcmp("AES_CM_128_HMAC_SHA1_32", name) == 0)
						{
							srtpcrypto_remote[srtpcrypto_remote_count].tag = tag;
							srtpcrypto_remote[srtpcrypto_remote_count].suite = MS_AES_128_SHA1_32;
							strcpy(srtpcrypto_remote[srtpcrypto_remote_count].master_key, master_key);
							srtpcrypto_remote_count++;
						}
						else if (keywordcmp("AES_256_CM_HMAC_SHA1_80", name) == 0)
						{
							srtpcrypto_remote[srtpcrypto_remote_count].tag = tag;
							srtpcrypto_remote[srtpcrypto_remote_count].suite = MS_AES_256_SHA1_80;
							strcpy(srtpcrypto_remote[srtpcrypto_remote_count].master_key, master_key);
							srtpcrypto_remote_count++;
						}
						else if (keywordcmp("AES_256_CM_HMAC_SHA1_32", name) == 0)
						{
							srtpcrypto_remote[srtpcrypto_remote_count].tag = tag;
							srtpcrypto_remote[srtpcrypto_remote_count].suite = MS_AES_256_SHA1_32;
							strcpy(srtpcrypto_remote[srtpcrypto_remote_count].master_key, master_key);
							srtpcrypto_remote_count++;
						}
					}
				}
				nPos2++;
			} while (pRemoteAttr != NULL);

			//协商最终采用的加密算法,当前函数永远是被叫，所以以本端的第一条加密算法为准！
			if (srtpcrypto_remote_count > 0 && srtpcrypto_local_count > 0)
			{
				for (i = 0; i < srtpcrypto_remote_count; i++)
				{
					if (srtpcrypto_remote[i].suite == srtpcrypto_local[0].suite) //find it,record recv key,send key etc ...
					{ 
						/* decode b64 key */
						size_t b64_key_length = strlen(srtpcrypto_local[0].master_key);
						size_t max_key_length = b64_decode(srtpcrypto_local[0].master_key, b64_key_length, 0, 0);
						size_t key_length;
						char *localkey = (char *)malloc(max_key_length + 1);
						memset(localkey,0x0,max_key_length+1);
						if ((key_length = b64_decode(srtpcrypto_local[0].master_key, b64_key_length, localkey, max_key_length)) == 0)
						{
							CbSipLogEx(ERR, "Error decoding b64 srtp recv key in SipUtilsStartMediaStreams2");
							free(localkey);
							goto STARTMEDIASTREAMERR2;
						}


						/* decode b64 key */
						size_t b64_key_length2 = strlen(srtpcrypto_remote[i].master_key);
						size_t max_key_length2 = b64_decode(srtpcrypto_remote[i].master_key, b64_key_length2, 0, 0);
						size_t key_length2;
						char *remotekey = (char *)malloc(max_key_length2 + 1);
						memset(remotekey,0x0,max_key_length2+1);
						if ((key_length2 = b64_decode(srtpcrypto_remote[i].master_key, b64_key_length2, remotekey, max_key_length2)) == 0)
						{
							CbSipLogEx(ERR, "Error decoding b64 srtp recv key in SipUtilsStartMediaStreams2");
							free(remotekey);
							goto STARTMEDIASTREAMERR2;
						}

						
						//need get real send ssrc! usually only need set secure for rtp!

						CbSipLogEx(INFO1, "SipUtilsStartMediaStreams2 ch=%d,suite=%d,localkey=%s, key_length=%d, ssrc=0x%x, remotekey=%s, key_length2=%d, srtp_flag=%d\n",
							nBCh, srtpcrypto_local[0].suite, srtpcrypto_local[0].master_key, key_length, 0x80808080, srtpcrypto_remote[i].master_key, key_length2, 1);

#if defined(S905X_LINUX)
						HwSetSRTP(nBid, nBCh, srtpcrypto_local[0].suite, localkey, key_length, 0x80808080, remotekey, key_length2, 1);
#else
						SetSrtpFlag(nBCh, srtpcrypto_local[0].suite, localkey, key_length, 0x80808080, remotekey, key_length2, 1);
#endif

						free(localkey);
						free(remotekey);

						break;
					}
				}
			}
		}


		
		// 10. 启动语音流开始工作
		//+++start+++ added by netwolf for sc-5993
		sRtpCodecSize.nG711_a = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nG711_a;
		sRtpCodecSize.nG711_u = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nG711_u;
		sRtpCodecSize.nG729_a = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nG729_a;
		sRtpCodecSize.nGSM = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nGSM;
		sRtpCodecSize.nG723 = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nG723;
		sRtpCodecSize.nIlbc = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nIlbc;
		sRtpCodecSize.nG722 = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nG722;
		sRtpCodecSize.nAMR = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nAMR;
		sRtpCodecSize.nSilk = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nSilk;
		sRtpCodecSize.nOpus = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nOpus;
		sRtpCodecSize.nSilk_8K = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nSilk_8K;
		sRtpCodecSize.nOpus_8K = Cfg.SipCfg.IpCfg[nBid].sRTPCodeSize.nOpus_8K;

		//+++ end +++ added by netwolf for sc-5993
		if (SIPGetBoardType(nBid) == SHN_32A_SIP)
		{
			result = sipSoundOpen((SipCall*)hCall, Cfg.SipCfg.szSipIP, nAudioPort, nTvRemoteNum);
		} 		
		else if (SIPGetBoardType(nBid) == SHN_240B_SIP)
		{
			//增加240B开始RTP
			//CbM537RTPSetPacketSize(nBid,nBCh,sRtpCodecSize);		//added by netwolf for sc-5993
			//CbM537RTPNewSession(nBid, nBCh, RTP_SESSION_SENDRECV, Cfg.SipCfg.IpCfg[nBid].szBoardIP, 
			//	nAudioPort,	pSipCall->szRemoteSdpAaudioIp, pSipCall->nRemoteSdpAudioPort , pSipCall->nCurrPayload,pSipCall->nCurrPayload,Cfg.SipCfg.nRTPAutoDir);	
			//CbM537RTPSetDtmfPayload(nBid,1,nBCh,101);
			in_addr inRemote;
			in6_addr inRemote_v6;
			if (CbIsIPv6(pSipCall->szRemoteSdpAaudioIp))
				inet_pton(AF_INET6, pSipCall->szRemoteSdpAaudioIp, (void *)&inRemote_v6);
			else
				inet_aton(pSipCall->szRemoteSdpAaudioIp,&inRemote);
			
			unsigned short usPort = pSipCall->nRemoteSdpAudioPort;
			
			if (pSipCall->nCurrPayload != pSipCh->nCurrPayload)	//同一通呼叫里只有payload发生变化才需要ActiveRtpSession
			{
				POctChInfo tempInfo = &ActiveSessionCh[nBCh];
#if !defined(S905X_LINUX)
				if (tempInfo->nChState > 0)	//已经ActiveRtpSession过,需要断开oct里的rtp流
				{
					if (pChInfo->nBindCh > 0)
					{
						HwDisconnectTerms(nBCh,pChInfo->nBindCh);
					}
					HwDeActiveRtpSession(nBid,nBCh);
				}
#endif
				tempInfo->octid = pChInfo->octid;
				tempInfo->nCurrPayload = pSipCall->nCurrPayload;
				tempInfo->nRtpPayload = pSipCall->nRtpPayload;
				tempInfo->nPtime = pSipCall->nPtime;
				tempInfo->nAmrAlign = nAmrAlign;

#if defined(S905X_LINUX)
				HwActiveRtpSession(nBid, nBCh, pSipCall->nCurrPayload, pSipCall->nRtpPayload, pSipCall->nPtime, Cfg.SipCfg.nRtp2833Payload, pChInfo->nSendDTMFType, pChInfo->nFaxMode,
								   pSipCall->szRemoteSdpAaudioIp, pSipCall->nRemoteSdpAudioPort);
				HwSetEncrypt(nBid,nBCh,enc_flag,enc11_value);
#else
				HwActiveRtpSession(nBid, pChInfo->octid, nBCh, pSipCall->nCurrPayload, pSipCall->nRtpPayload, pSipCall->nPtime, nAmrAlign, pChInfo->nSendDTMFType,pChInfo->nFaxMode);
#endif
				pSipCh->nCurrPayload = pSipCall->nCurrPayload;
				CbSipLogEx(INFO1, "EC: create new session(call=0x%x, Bid=%d, chid=%04d, localIP=%s, localPort=%d, remoteIP=%s, remotePort=%d, payload=%d, rtpPayload=%d,nPtime=%d) in SipUtilsStartMediaStreams2.\n",
					hCall, nBid, nBCh, Cfg.SipCfg.IpCfg[nBid].szBoardIP, nAudioPort,
					pSipCall->szRemoteSdpAaudioIp, pSipCall->nRemoteSdpAudioPort, pSipCall->nCurrPayload, pSipCall->nRtpPayload, pSipCall->nPtime);
			}
	#ifndef S905X_LINUX		
			if (CbIsIPv6(pSipCall->szRemoteSdpAaudioIp))
			{
				if (CheckTel2Tel_v6(pChInfo->octid, nBCh, (char *)&(inRemote_v6.s6_addr), pSipCh->nIPId))
				{
					BuildBind_Local_v6(pChInfo->octid, nBCh, 0, usPort, enc_flag, enc11_value, pSipCh->nIPId);
					int nRemoteOctid = 0;
					if(usPort >= Cfg.SipCfg.nSipMinRtpPort + SGW_IP_CH_NUM*4)
						nRemoteOctid = 1;
					BuildBind_Remote_v6(pChInfo->octid, nRemoteOctid, nBCh, 0, usPort, enc_flag, enc11_value, pSipCh->nIPId);
				}
				else
				{
					//这里就用eth1的地址吧
					BuildBind_Local_v6(pChInfo->octid, nBCh, 0, 0, enc_flag, enc11_value, pSipCh->nIPId);
					if(BuildBind_Remote_v6(pChInfo->octid, -1, nBCh, (char *)&(inRemote_v6.s6_addr), usPort, enc_flag, enc11_value, pSipCh->nIPId) == FALSE)
					{
						char szWarning[256] = {0};
						sprintf(szWarning,"WARNING:Bind_Remote(%s:%d) failed,the call maybe single-pass in SipUtilsStartMediaStreams2!",pSipCall->szRemoteSdpAaudioIp,usPort);
						WriteToFile1("ErrorData",szWarning,0);
						WriteToFile1("warning.log",szWarning,1);
					}
				}
			}
			else
			{
				if (CheckTel2Tel(pChInfo->octid, nBCh, inRemote.s_addr, pSipCh->nIPId))
				{
					BuildBind_Local(pChInfo->octid, nBCh, 0, usPort, enc_flag, enc11_value, pSipCh->nIPId);
					int nRemoteOctid = 0;
					if(usPort >= Cfg.SipCfg.nSipMinRtpPort + SGW_IP_CH_NUM*4)
						nRemoteOctid = 1;
					BuildBind_Remote(pChInfo->octid, nRemoteOctid, nBCh, 0, usPort, enc_flag, enc11_value, pSipCh->nIPId);
				}
				else
				{
					//这里就用eth1的地址吧
					BuildBind_Local(pChInfo->octid, nBCh, 0, 0, enc_flag, enc11_value, pSipCh->nIPId);
					if(BuildBind_Remote(pChInfo->octid, -1, nBCh, inRemote.s_addr, usPort, enc_flag, enc11_value, pSipCh->nIPId) == FALSE)
					{
						char szWarning[256] = {0};
						sprintf(szWarning,"WARNING:Bind_Remote(%s:%d) failed,the call maybe single-pass in SipUtilsStartMediaStreams2!",pSipCall->szRemoteSdpAaudioIp,usPort);
						WriteToFile1("ErrorData",szWarning,0);
						WriteToFile1("warning.log",szWarning,1);
					}
				}
			}
	#endif	

			pSipCall->nLocalSdpAudioPort = nAudioPort;		//added by netwolf for sc-5993
		}

		if(result == 0)
		{
			SipCallSetAudioRunFlag(hCall, e_SIP_CALL_AUDIO_OPEN);
		}
		else
		{
			CbSipLogEx(ERR, "EC: open sound error in SipUtilsStartMediaStreams2(call=0x%x)\n",hCall); 
			goto STARTMEDIASTREAMERR2;
		}
	}

	if(NULL != pRemoteSDPTemp)
	{
		CbSynSipSDPFreeResource(pRemoteSDPTemp);
		pRemoteSDPTemp = NULL;
	}
	if(NULL != pLocalSDPTemp)
	{
		CbSynSipSDPFreeResource(pLocalSDPTemp);	
		pLocalSDPTemp = NULL;
	}
	return 0;



STARTMEDIASTREAMERR2:
	if(NULL != pRemoteSDPTemp)
	{
		CbSynSipSDPFreeResource(pRemoteSDPTemp);
		pRemoteSDPTemp = NULL;
	}
	if(NULL != pLocalSDPTemp)
	{
		CbSynSipSDPFreeResource(pLocalSDPTemp);
		pLocalSDPTemp = NULL;
	}
	return -1;	
}

//检查g_pSipCardMgr
int CheckSipCardMgr(SipCardManager* pSipCardMgr,int nFlag)
{
	if(NULL == pSipCardMgr)
	{
		return -1;
	}
	if(NULL == pSipCardMgr->hCallMgr)
	{
		return -1;
	}
	if(NULL == pSipCardMgr->hChMgr)
	{
		return -1;
	}
	return 0;
}

#if defined(S905X_LINUX)
// add by jince for OS-12487 D型FAX 2018.8.25 
//只做发送Re-invite的工作, 不切换传真, 
//传真必须在收到image-sdp后才可以切换, 否则端口可能异常
int SipFaxInvite(PCH_INFO pCh)
{
	int result;
	SynSipCallHandle        hCall = NULL;

	if (!pCh
		|| pCh->nHwChType != SIP_CH) 
	{
		return -1;
	}
	if(FAX_NO_SIGNAL == Cfg.fax_signalling)
	{
		CbSipLogEx(LOG_INFO, "ch %d fax do not support t38 sip signalling\n", pCh->nBCh);
		return -1;
	}
	
	if(pCh->SipMsg4Ch.bSendInviteComplete)   /*如果通道已经发送成功，就不再发送了，直到下一通通话建立，该标志才复位*/
	{
		CbSipLogEx(LOG_INFO, "ch %d has send invite message complete\n", pCh->nBCh);
		return -1;
	}
	if(pCh->SipMsg4Ch.bConnect == false)   /*A3层收到1100信号，想要发送invite，但是这是ip通道还没有Connect，所以不能发送*/
	{
		CbSipLogEx(LOG_INFO, "ch %d want send fax invite, but not be connect, so wait!\n", pCh->nBCh);
		return -1;
 	}

	result = SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, pCh->nBCh, &hCall);
	if(e_SYNSIP_OK!=result || NULL==hCall)
	{
		CbSipLogEx(LOG_INFO, "%s Operation Failure\n",__FUNCTION__);
		return FALSE;
	}
	result = SipSendReInvite(hCall, MEDIA_IMAGE);
	if(result != 0)
	{	
		CbSipLogEx(LOG_INFO, "fail in %s(chid=%d)\n",__FUNCTION__, pCh->nBCh);
		return -1;
	}
	CbSipLogEx(LOG_INFO, "Ch %d send T38 reinvite message\n", pCh->nBCh);
	pCh->SipMsg4Ch.bConnect = false;
	pCh->SipMsg4Ch.bSendInviteComplete = true;
	pCh->SipMsg4Ch.bFaxStat = true;
 	
	return 0;
}
#else
int SipFaxInvite(int ChID)
{
	int result;
        SynSipCallHandle        hCall = NULL;
		SmartLock smtLock(&csSipGlobalLock);
		smtLock.SLock();
	/*if(0 == fax_signalling)
	{
		CbSipLogEx(INFO1,"chid=%04d fax do not support t38 sip signalling\n",ChID);
		return -1;
	}*/

	if(SipMsg4Ch[ChID].bSendInviteComplete)   /*如果通道已经发送成功，就不再发送了，直到下一通通话建立，该标志才复位*/
	{
		CbSipLogEx(INFO1,"chid=%04d has send invite message complete\n",ChID);
		return -1;
	}
	if(SipMsg4Ch[ChID].bConnect == false)   /*A3层收到1100信号，想要发送invite，但是这是ip通道还没有Connect，所以不能发送*/
	{
		CbSipLogEx(INFO1,"chid=%04d want send fax invite, but not be connect, so wait!\n",ChID);
		return -1;
	}
	if(SipMsg4Ch[ChID].bModifiedT38 == true)
	{
		CbSipLogEx(INFO1,"chid=%04d has Modified T38 Attribute!\n",ChID);
		return -1;
	}
        result = SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, ChID, &hCall);
        if(e_SYNSIP_OK!=result || NULL==hCall)
        {
                CbSipLogEx(INFO1,"%s Operation Failure\n",__FUNCTION__);
                return FALSE;
        }
	result = SipFaxSendT38Invite(hCall);
	if(result != 0)
	{
		CbSipLogEx(INFO1,"LC: fail in %s(chid=%04d)\n",__FUNCTION__,ChID);	
		return -1;
	}
	CbSipLogEx(INFO1,"chid=%04d send T38 reinvite message\n",ChID);
	SipMsg4Ch[ChID].bConnect = false;
	SipMsg4Ch[ChID].bSendInviteComplete = true;
	SipMsg4Ch[ChID].nTdmDetectFaxTone = 0;
	return 0;
}
#endif
void ModifyOctT38Attr(int ChID, osip_body *pBodyTmp)
{
#if !defined(S905X_LINUX)
	char *			szTmp1; 
	char *			szTmp2;
	char szAttField[20]="T38MaxBitRate:";
	char szAttValue[20]={'\0'};
	int nStrLen;
	int nMaxRate, nConfRate;
	WORD  wAttValue[T38_NULL] = {0xff,0xff,0xff,0xff};

	if (pBodyTmp == NULL || pBodyTmp->body == NULL)
		return;
	szTmp1 = strstr(pBodyTmp->body,szAttField);
	if (szTmp1 == NULL)
		return;
	szTmp2 = strstr(szTmp1,"\r\n");
	if (szTmp2 == NULL)
		return;
	nStrLen = strlen(szAttField);
	strncpy(szAttValue,szTmp1+nStrLen, szTmp2-szTmp1-nStrLen);
	nMaxRate = atoi(szAttValue);
	nConfRate = atoi(Cfg.SipCfg.szT38MaxBitRate); 
	//printf("%s %d nMaxRate is %d\n",__FUNCTION__,__LINE__,nMaxRate);
	//printf("%s %d nConfRate is %d\n",__FUNCTION__,__LINE__,nConfRate);

	if(nMaxRate < nConfRate)              //主叫发来的传真速率小于我们的配置值，那么修改OCT传真速率
	{
		if(nMaxRate == 12000)
			wAttValue[T38_MAX_RATE] = 5;
		else if((nMaxRate == 9600) || (nMaxRate == 7200))
			wAttValue[T38_MAX_RATE] = 3;
		else 
			wAttValue[T38_MAX_RATE] = 1;
			
	}
#if 0	
	if(wAttValue[T38_MAX_RATE] !=0xff)   //传真速率需修改，或传真端口并未语音端口+2，则下发修改命令
	{
		HwModifyT38Attribute(ChID, wAttValue);
	}
#endif
	/*
	 * 收到带T38的reinvite消息，就下发这个命令
	 * 假如没有检测到传真音，也可借用这个命令让
	 * 通道进入传真模式
	 */
	HwModifyT38Attribute(ChID, (unsigned long)wAttValue);
	SipMsg4Ch[ChID].bModifiedT38 = true;
#endif
}
int ValidSipMsgHeader(IN SipEvent* pEvent,int nHeaderType)
{
	 __node_t*           PTContactNode = NULL ;
	 osip_contact_t *    PTContactHead = NULL;
	if(!pEvent ||nHeaderType<0||nHeaderType>=SIP_MAX_HEADER)
	{
		return 0;
	}
	switch(nHeaderType)
	{
	case SIP_VIA_HEADER:
		break;
	case SIP_FROM_HEADER://A3层现在只能处理SIPS或者sip的形式的uri
		if(pEvent->pRequestMsg->from && pEvent->pRequestMsg->from->url && !pEvent->pRequestMsg->from->url->string)
			return 1;
		break;
	case SIP_TO_HEADER:
		if(pEvent->pRequestMsg->to && pEvent->pRequestMsg->to->url && !pEvent->pRequestMsg->to->url->string)
			return 1;
		break;
	case SIP_CONTACT_HEADER:
		if(!pEvent->pRequestMsg->contacts.node) break;
		else 
		{
			PTContactNode = pEvent->pRequestMsg->contacts.node ;
			PTContactHead = (osip_contact_t*)PTContactNode->element;
			if(PTContactHead->url&&!PTContactHead->url->string)
				return 1;
		}
		break;
	case SIP_CALLID_HEADER:
		break;
	case SIP_CONTERT_TYPE_HEADER:
		break;
	}
	return 0;
	
}


int WINAPI SsmGetRTPPayload(int ch,PDWORD pdwCodec,PDWORD pdwPayloadValue)
{
	int result = -1;
	SynSipCallHandle	hCall = NULL;
	SipCall* pCall = NULL;
	if ((ch >= 0) && (ch < SGW_IP_CH_NUM))
	{
		result = SipCallMgrFindActiveCallByCh(g_pSipCardMgr->hCallMgr, ch, &hCall);
		if (0 != result)
		{
			CbSipLogEx(ERR, "LC: not found call in SsmGetRTPPayload(chid=%04d)\n", ch);
			return -1;
		}
		pCall = (SipCall*)hCall;
		*pdwCodec = pCall->nCurrPayload;
		*pdwPayloadValue = pCall->nRtpPayload;
		return 0;
	}
	else
	{
		return -1;
	}
}

extern void BreakBind(int octid, int nCh);
//将某IP通道activesession，并且建立转发关系。如果szRemoteIP为空表示不需要建立转发关系！
int WINAPI SsmSipSessionAndBind(int ch, int nCurrPayload, int nRtpPayload, int nPtime, int nAmrAlign, int nLocalEth, char * szRemoteIP, int nRemotePort, int nActiveFlag)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSipSessionAndBind(%d): ", ch);

#endif
	if (!SsmApiIsOpen()) return -1;

	if (!ValidateAppCh(ch)) return -1;

	int   nResult;

	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

	int nBid = pAppCh[ch].nBId;
	int nBCh = pAppCh[ch].nBCh;


	switch (pCh->nHwChType)
	{
	case SIP_CH:
		{
				if (nActiveFlag == 1)
				{
#if defined(S905X_LINUX)
					HwActiveRtpSession(nBid, nBCh, nCurrPayload, nRtpPayload, nPtime, Cfg.SipCfg.nRtp2833Payload, pCh->nSendDTMFType, pCh->nFaxMode,
									   szRemoteIP, nRemotePort);
#else	
					HwActiveRtpSession(nBid, pCh->octid, nBCh, nCurrPayload, nRtpPayload, nPtime, nAmrAlign, pCh->nSendDTMFType, pCh->nFaxMode);
					if (szRemoteIP != NULL)
					{
						in_addr inRemote;
						inet_aton(szRemoteIP, &inRemote);

						BuildBind_Local(pCh->octid, nBCh, 0, 0, 0, 0, nLocalEth); //建立OCT发出的RTP向外转发的关系
						BuildBind_Remote(pCh->octid, -1, nBCh, inRemote.s_addr, nRemotePort, 0, 0, nLocalEth); //建立外部RTP向OCT转发的关系
						//两个关系互补的，不可以只调用一个函数！
					}
#endif
				}
				else
				{
					HwDeActiveRtpSession(nBid, nBCh);
	#ifndef S905X_LINUX	
					BreakBind(pCh->octid, nBCh);
	#endif
				}

		}
		break;
		//+++ end +++ added by xudong for SGW,2013.01.24

	default:
		wErrorCode = C_ERROR_UNSUPPORTED_OP;

		wsprintf(szSsmErrMsg, "Operation not supported!");

		nResult = -1;

		break;
	}

#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg)
	{
		if (nResult == -1) DVApiShowError(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
		else              DVApiShowOK(ch);//add param "ch" //added by xxh for write api to log, 2006.12.19
	}

#endif
	return nResult;
}



//定义数据结构，临时保存这些数据。之所以要定义新的数据结构保存，是为了方便获取关键信息，之前的信息分布在不同的数据结构里，不方便统一管理。






extern CRtpFwd g_RtpFwdArr[MAX_OCT_NUM][SGW_IP_CH_NUM];

//将呼叫数据保存到calldata文件
int WINAPI SsmGetCallData(char * strPath)
{
	int result = -1;

	CALLDATA calldata; //呼叫数据变量，记录sbc呼叫相关信息，从当前通道变量里去取！

	SynSipCallHandle	hCall = NULL;
	SipCall* pCall = NULL;
	int ch;
	char szSection[256];
	char szKeyValue[256];

	//清空呼叫数据
	memset(&calldata, 0, sizeof(calldata));

	FILE * fcalldata = fopen(strPath, "w");
	if (fcalldata == NULL)
	{
		CbSipLogEx(ERR, "SsmGetCallData: can not create file %s for write!\n", strPath);
		return -1;
	}

	//printf("in SsmGetCallData\n");
	//驱动里WritePrivateProfileString未实现，所以直接用fwrite来写ini文件。
	sprintf(szSection, "[CALLDATA]\r\n");
	fwrite(szSection, 1, strlen(szSection), fcalldata);

	//遍历所有ip通道0-SGW_IP_CH_NUM
	for (ch = 0; ch < SGW_IP_CH_NUM; ch++)
	{
		//这个通道必须有一个active call，否则这个通道的呼叫oct信息，网卡转发信息应该不需要去获取
		POctChInfo tempInfo = &ActiveSessionCh[ch];

		if (tempInfo->nChState > 0)
		{
			calldata.OctSessionInfo[ch].octid = tempInfo->octid;
			calldata.OctSessionInfo[ch].nPayload = tempInfo->nCurrPayload;
			calldata.OctSessionInfo[ch].nRtpPayload = tempInfo->nRtpPayload;
			calldata.OctSessionInfo[ch].nPtime = tempInfo->nPtime;
			calldata.OctSessionInfo[ch].nAmrAlign = tempInfo->nAmrAlign;

			sprintf(szKeyValue, "octid%d=%d\r\n", ch, calldata.OctSessionInfo[ch].octid);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);

			sprintf(szKeyValue, "nPayload%d=%d\r\n", ch, calldata.OctSessionInfo[ch].nPayload);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);

			sprintf(szKeyValue, "nRtpPayload%d=%d\r\n", ch, calldata.OctSessionInfo[ch].nRtpPayload);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);

			sprintf(szKeyValue, "nPtime%d=%d\r\n", ch, calldata.OctSessionInfo[ch].nPtime);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);

			sprintf(szKeyValue, "nAmrAlign%d=%d\r\n", ch, calldata.OctSessionInfo[ch].nAmrAlign);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
		}




		//查找oct通道绑定信息，也就是通道bindch信息
		PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
		if (pCh->nBindCh != -1)	//存在绑定通道
		{
			calldata.OctConnectInfo[ch].nConnectCh = pCh->nBindCh;
			sprintf(szKeyValue, "nConnectCh%d=%d\r\n", ch, calldata.OctConnectInfo[ch].nConnectCh);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
		}


		//查找网卡转发信息，只查找存在oct session的通道！
		if (tempInfo->nChState > 0)
		{
			PCRtpFwd pRtpFwd = &g_RtpFwdArr[tempInfo->octid][ch];

			calldata.NetForwardInfo[ch].info_local = pRtpFwd->info_local;

			calldata.NetForwardInfo[ch].info_remote = pRtpFwd->info_remote;

			calldata.NetForwardInfo[ch].info_rtcp_local = pRtpFwd->info_rtcp_local;

			calldata.NetForwardInfo[ch].info_rtcp_remote = pRtpFwd->info_rtcp_remote;


			sprintf(szKeyValue, "info_local.remote_port%d=%d\r\n", ch, calldata.NetForwardInfo[ch].info_local.remote_port);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_local.local_port%d=%d\r\n", ch, calldata.NetForwardInfo[ch].info_local.local_port);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_local.fwd_port%d=%d\r\n", ch, calldata.NetForwardInfo[ch].info_local.fwd_port);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_local.fwd_ip%d=%u\r\n", ch, calldata.NetForwardInfo[ch].info_local.fwd_ip);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_local.fwd_num%d=%u\r\n", ch, calldata.NetForwardInfo[ch].info_local.fwd_num);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_local.local_ip%d=%u\r\n", ch, calldata.NetForwardInfo[ch].info_local.local_ip);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_local.local_num%d=%u\r\n", ch, calldata.NetForwardInfo[ch].info_local.local_num);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_local.remote_ip%d=%u\r\n", ch, calldata.NetForwardInfo[ch].info_local.remote_ip);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);

			sprintf(szKeyValue, "info_remote.remote_port%d=%d\r\n", ch, calldata.NetForwardInfo[ch].info_remote.remote_port);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_remote.local_port%d=%d\r\n", ch, calldata.NetForwardInfo[ch].info_remote.local_port);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_remote.fwd_port%d=%d\r\n", ch, calldata.NetForwardInfo[ch].info_remote.fwd_port);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_remote.fwd_ip%d=%u\r\n", ch, calldata.NetForwardInfo[ch].info_remote.fwd_ip);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_remote.fwd_num%d=%u\r\n", ch, calldata.NetForwardInfo[ch].info_remote.fwd_num);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_remote.local_ip%d=%u\r\n", ch, calldata.NetForwardInfo[ch].info_remote.local_ip);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_remote.local_num%d=%u\r\n", ch, calldata.NetForwardInfo[ch].info_remote.local_num);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_remote.remote_ip%d=%u\r\n", ch, calldata.NetForwardInfo[ch].info_remote.remote_ip);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);

			sprintf(szKeyValue, "info_rtcp_local.remote_port%d=%d\r\n", ch, calldata.NetForwardInfo[ch].info_rtcp_local.remote_port);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_rtcp_local.local_port%d=%d\r\n", ch, calldata.NetForwardInfo[ch].info_rtcp_local.local_port);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_rtcp_local.fwd_port%d=%d\r\n", ch, calldata.NetForwardInfo[ch].info_rtcp_local.fwd_port);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_rtcp_local.fwd_ip%d=%u\r\n", ch, calldata.NetForwardInfo[ch].info_rtcp_local.fwd_ip);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_rtcp_local.fwd_num%d=%u\r\n", ch, calldata.NetForwardInfo[ch].info_rtcp_local.fwd_num);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_rtcp_local.local_ip%d=%u\r\n", ch, calldata.NetForwardInfo[ch].info_rtcp_local.local_ip);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_rtcp_local.local_num%d=%u\r\n", ch, calldata.NetForwardInfo[ch].info_rtcp_local.local_num);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_rtcp_local.remote_ip%d=%u\r\n", ch, calldata.NetForwardInfo[ch].info_rtcp_local.remote_ip);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);

			sprintf(szKeyValue, "info_rtcp_remote.remote_port%d=%d\r\n", ch, calldata.NetForwardInfo[ch].info_rtcp_remote.remote_port);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_rtcp_remote.local_port%d=%d\r\n", ch, calldata.NetForwardInfo[ch].info_rtcp_remote.local_port);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_rtcp_remote.fwd_port%d=%d\r\n", ch, calldata.NetForwardInfo[ch].info_rtcp_remote.fwd_port);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_rtcp_remote.fwd_ip%d=%u\r\n", ch, calldata.NetForwardInfo[ch].info_rtcp_remote.fwd_ip);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_rtcp_remote.fwd_num%d=%u\r\n", ch, calldata.NetForwardInfo[ch].info_rtcp_remote.fwd_num);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_rtcp_remote.local_ip%d=%u\r\n", ch, calldata.NetForwardInfo[ch].info_rtcp_remote.local_ip);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_rtcp_remote.local_num%d=%u\r\n", ch, calldata.NetForwardInfo[ch].info_rtcp_remote.local_num);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
			sprintf(szKeyValue, "info_rtcp_remote.remote_ip%d=%u\r\n", ch, calldata.NetForwardInfo[ch].info_rtcp_remote.remote_ip);
			fwrite(szKeyValue, 1, strlen(szKeyValue), fcalldata);
		}
		


	}

	fclose(fcalldata);

	return 0;
}




int WINAPI SsmSetCallData(char * strPath)
{
	int result = -1;
	int ch;

	printf("in SsmSetCallData\n");
	//读取配置文件到结构体，并立即应用。
	CALLDATA calldata;
	memset(&calldata, 0, sizeof(calldata));

	char szSection[256];
	char szKey[256];

	sprintf(szSection, "CALLDATA");

	for (ch = 0; ch < SGW_IP_CH_NUM; ch++)
	{
		///////////////////////////////////////////////////////////////////
		sprintf(szKey, "octid%d", ch);
		calldata.OctSessionInfo[ch].octid = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "nPayload%d", ch);
		calldata.OctSessionInfo[ch].nPayload = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "nRtpPayload%d", ch);
		calldata.OctSessionInfo[ch].nRtpPayload = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "nPtime%d", ch);
		calldata.OctSessionInfo[ch].nPtime = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "nAmrAlign%d", ch);
		calldata.OctSessionInfo[ch].nAmrAlign = GetPrivateProfileInt(szSection, szKey, -1, strPath);

		////////////////////////////////////////////////////////////////
		sprintf(szKey, "nConnectCh%d", ch);
		calldata.OctConnectInfo[ch].nConnectCh = GetPrivateProfileInt(szSection, szKey, -1, strPath);

		/////////////////////////////////////////////////////////////////
		sprintf(szKey, "info_local.remote_port%d", ch);
		calldata.NetForwardInfo[ch].info_local.remote_port = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_local.local_port%d", ch);
		calldata.NetForwardInfo[ch].info_local.local_port = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_local.fwd_port%d", ch);
		calldata.NetForwardInfo[ch].info_local.fwd_port = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_local.fwd_ip%d", ch);
		calldata.NetForwardInfo[ch].info_local.fwd_ip = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_local.fwd_num%d", ch);
		calldata.NetForwardInfo[ch].info_local.fwd_num = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_local.local_ip%d", ch);
		calldata.NetForwardInfo[ch].info_local.local_ip = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_local.local_num%d", ch);
		calldata.NetForwardInfo[ch].info_local.local_num = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_local.remote_ip%d", ch);
		calldata.NetForwardInfo[ch].info_local.remote_ip = GetPrivateProfileInt(szSection, szKey, -1, strPath);


		sprintf(szKey, "info_remote.remote_port%d", ch);
		calldata.NetForwardInfo[ch].info_remote.remote_port = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_remote.local_port%d", ch);
		calldata.NetForwardInfo[ch].info_remote.local_port = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_remote.fwd_port%d", ch);
		calldata.NetForwardInfo[ch].info_remote.fwd_port = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_remote.fwd_ip%d", ch);
		calldata.NetForwardInfo[ch].info_remote.fwd_ip = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_remote.fwd_num%d", ch);
		calldata.NetForwardInfo[ch].info_remote.fwd_num = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_remote.local_ip%d", ch);
		calldata.NetForwardInfo[ch].info_remote.local_ip = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_remote.local_num%d", ch);
		calldata.NetForwardInfo[ch].info_remote.local_num = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_remote.remote_ip%d", ch);
		calldata.NetForwardInfo[ch].info_remote.remote_ip = GetPrivateProfileInt(szSection, szKey, -1, strPath);


		sprintf(szKey, "info_rtcp_local.remote_port%d", ch);
		calldata.NetForwardInfo[ch].info_rtcp_local.remote_port = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_rtcp_local.local_port%d", ch);
		calldata.NetForwardInfo[ch].info_rtcp_local.local_port = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_rtcp_local.fwd_port%d", ch);
		calldata.NetForwardInfo[ch].info_rtcp_local.fwd_port = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_rtcp_local.fwd_ip%d", ch);
		calldata.NetForwardInfo[ch].info_rtcp_local.fwd_ip = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_rtcp_local.fwd_num%d", ch);
		calldata.NetForwardInfo[ch].info_rtcp_local.fwd_num = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_rtcp_local.local_ip%d", ch);
		calldata.NetForwardInfo[ch].info_rtcp_local.local_ip = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_rtcp_local.local_num%d", ch);
		calldata.NetForwardInfo[ch].info_rtcp_local.local_num = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_rtcp_local.remote_ip%d", ch);
		calldata.NetForwardInfo[ch].info_rtcp_local.remote_ip = GetPrivateProfileInt(szSection, szKey, -1, strPath);

		sprintf(szKey, "info_rtcp_remote.remote_port%d", ch);
		calldata.NetForwardInfo[ch].info_rtcp_remote.remote_port = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_rtcp_remote.local_port%d", ch);
		calldata.NetForwardInfo[ch].info_rtcp_remote.local_port = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_rtcp_remote.fwd_port%d", ch);
		calldata.NetForwardInfo[ch].info_rtcp_remote.fwd_port = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_rtcp_remote.fwd_ip%d", ch);
		calldata.NetForwardInfo[ch].info_rtcp_remote.fwd_ip = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_rtcp_remote.fwd_num%d", ch);
		calldata.NetForwardInfo[ch].info_rtcp_remote.fwd_num = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_rtcp_remote.local_ip%d", ch);
		calldata.NetForwardInfo[ch].info_rtcp_remote.local_ip = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_rtcp_remote.local_num%d", ch);
		calldata.NetForwardInfo[ch].info_rtcp_remote.local_num = GetPrivateProfileInt(szSection, szKey, -1, strPath);
		sprintf(szKey, "info_rtcp_remote.remote_ip%d", ch);
		calldata.NetForwardInfo[ch].info_rtcp_remote.remote_ip = GetPrivateProfileInt(szSection, szKey, -1, strPath);
	}


	//先绑定通道，再建立session，再绑定网卡驱动
	for (ch = 0; ch < SGW_IP_CH_NUM; ch++)
	{
		PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
		if(calldata.OctConnectInfo[ch].nConnectCh != -1)
		{
			pCh->nBindCh = calldata.OctConnectInfo[ch].nConnectCh;
		}
	}


	for (ch = 0; ch < SGW_IP_CH_NUM; ch++)
	{
		
		if (calldata.OctSessionInfo[ch].octid != -1)
		{
			//建立session
			int nBid = 0;
#if !defined(S905X_LINUX)
			HwActiveRtpSession(nBid, calldata.OctSessionInfo[ch].octid, ch, calldata.OctSessionInfo[ch].nPayload, calldata.OctSessionInfo[ch].nRtpPayload, calldata.OctSessionInfo[ch].nPtime, calldata.OctSessionInfo[ch].nAmrAlign, Cfg.SipCfg.IpCfg[nBid].nSendDTMFType, fax_signalling);
#endif
		}
	}

	//应该会自动connectterm

	//建立绑定关系
	for (ch = 0; ch < SGW_IP_CH_NUM; ch++)
	{

		if (calldata.NetForwardInfo[ch].info_local.remote_port != -1)
		{
			int enc_flag = 0;
			int enc11_value = 0;
			int sock2 = bind_addr_port(&calldata.NetForwardInfo[ch].info_local, enc_flag, enc11_value);
			if (sock2 != -1)
			{
				closesocket(sock2);
			}
		}

		if (calldata.NetForwardInfo[ch].info_remote.remote_port != -1)
		{
			int enc_flag = 0;
			int enc11_value = 0;
			int sock2 = bind_addr_port(&calldata.NetForwardInfo[ch].info_remote, enc_flag, enc11_value);
			if (sock2 != -1)
			{
				closesocket(sock2);
			}
		}

		if (calldata.NetForwardInfo[ch].info_rtcp_local.remote_port != -1)
		{
			int enc_flag = 0;
			int enc11_value = 0;
			int sock2 = bind_addr_port(&calldata.NetForwardInfo[ch].info_rtcp_local, enc_flag, enc11_value);
			if (sock2 != -1)
			{
				closesocket(sock2);
			}
		}

		if (calldata.NetForwardInfo[ch].info_rtcp_remote.remote_port != -1)
		{
			int enc_flag = 0;
			int enc11_value = 0;
			int sock2 = bind_addr_port(&calldata.NetForwardInfo[ch].info_rtcp_remote, enc_flag, enc11_value);
			if (sock2 != -1)
			{
				closesocket(sock2);
			}
		}

	}
	return result;
}



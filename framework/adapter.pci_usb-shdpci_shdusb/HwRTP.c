#include "HwRTP.h"
#include "mcmmn/mCONST.h"
#include "mcmmn/mFIFO.h"
#include "mcmmn/mSTCT.h"
#include "mcmmn/mDST.h" 
#include "HwDLL.h"
#include "srtp/syn_srtp.h"

FILE *vosfsnd = NULL;
//全局变量
extern HWDLL_BRDINFO    BoardInfo[MAX_REAL_CARD_NUM];
struct _tagBoardInfo    boardInfo;

enum
{
	HWRTPNEWSESSION,
	HWRTPDESTROYSESSION,
	HWRTPSEND2833DT,
	HWRTPSETENCRYPT,
	HWRTPSTARTFAX,
	HWRTPCLOSEFAX,
	HWRTPFAXDATA,
	HWRTPSETSRTP,
};

//+++start+++ added by xjw for SMG4032BLC-12
typedef enum _Logic_TX2833_Step
{
	Tx_Idle,			//空闲阶段
	Tx_M1,				//发送DT的第一个包
	Tx_M2,				//发送DT的第二个包
	Tx_M3,				//发送DT的第二个包
	Tx_M4,				//发送DT的第二个包
	Tx_M5,				//发送DT的第二个包
		
}Logic_TX2833_Step;
//软中断周期
#define SGW_SOFT_INTERRUPT 8
//单位2833事件保持时间, 该宏必须大于等于10,见手册P444
#define RFC2833_EVENT_DURATION 10
BOOL g_Tx2833 = FALSE;
//+++end+++ added by xjw

typedef struct stPciToRtpNewSession{
	int nBid;
	int nBch;
	int nPayload;
	int nRtpPayload;
	int nPtime;
	CHAR szRemoteIP[128];
	int nPort;
	CHAR szLocalIP[128];
	int nDynTvNumber;
}stPciToRtpNewSession;

/**************************************************/
//socket 操作相关的全局变量
volatile fd_set	     g_readFds;              
volatile BOOL        g_haveSocket = FALSE;
volatile INT32       g_maxFd = 0;

/**************************************************/
pthread_t            nRTPThreadID = 0;     //rtp线程id
int                  nRTPExit = 0;         //是否需要退出rtp线程

/**************************************************/
//函数
BOOL    RecvRTPDataFromNet();
BOOL    SendRTPDataToNet();
void    WriteChannel(UINT32 channel);
INT32   ProcessRTPData();
void    InitJitter(rtpjitter* jitter,unsigned minJitterDelay,unsigned maxJitterDelay);
INT32   RTPNewSession(int nBId,int nBCh,int nPayload,int nRtpPayload,int nPtime,PCHAR pRemoteIP,int nPort,PCHAR pLocalIP,int nDynTvNumber);
INT32	RTPNewSessionHandle(int nBId,int nBCh,int nPayload,int nRtpPayload,int nPtime,PCHAR pRemoteIP,int nPort,PCHAR pLocalIP,int nDynTvNumber);
void    RTPDestroySession(int nBId, int nBCh);
void    RTPDestroySessionHandle(int nBId, int nBCh);
void    RtpRecvTelephEvent(RtpSession* session, LONG arg1, LONG userData);
void	HwSend2833DTHandle(int nBId, int nBCh, char ndt);
void	HwSetEncryptHandle(int nBCh, UCHAR enc_flag, UCHAR enc11_value);
void    HwSetSRTPHandle(int nBCh, Session_set_srtp_t srtp);
void    RTPSetIPv6FlagHandle(int nRTPUseIPv6);
int     CreateAndBind(const char *addr, INT32 port, INT32 *sock_family);
/**************************************************/
//新增函数
int     HwRTPThread();
int     HwCreateRTPThread();
int     HwInitBoardInfo();
int     HwInitRTP();
int     HwUnInitRTP();
void    HwSend2833DT(int nBId, int nBCh, char ndt);
int     HwCheckRTPTimeOut(int nBid,int nBCh);
int     HwResetRTPTime(int nBid,int nBCh);
int		HwSetDSCP(int nDSCP);
void    HwSetEncrypt(int nBId,int nBCh, UCHAR enc_flag, UCHAR enc11_value);
void    HwSetSRTP(int nBId, int nBCh, int suite, char *key_send, int key_send_len,
			unsigned int ssrc_send, char *key_recv, int key_recv_len, int srtp_flag);

inline void WriteLog(UCHAR ucLogLevel,char* chr,...);
/* +++ start +++ add by jince problem: 	OS-12487 D型FAX 新增函数*/
BOOL	HwFAXStart(int nBCh, S905X_T38_ATTR stT38Attr);							     //启动传真//cejin
BOOL	HwFAXClose(int nBCh);                                                        //关闭传真
int     HwGetFaxFlag(int nBCh);                                                      //获取传真开关
BOOL    HwFaxDispatchSysCmd(int nBCh,int nDataLen);                                  //传真数据处理函数
INT32   HwFaxSetRemoteAddr(int ch, const char *addr, INT32 port);					 //设置传真远端地址
int	    HwFaxSocketCreate(const char *addr, INT32 port, INT32 *sock_family);		 //创建传真socoket函数
int	    g711a_decode(short amp[], const unsigned char g711_data[], int g711_bytes);  //Alaw转pcm16
int	    g711a_encode(unsigned char g711_data[], const short amp[], int pcm_len);     //pcm16转Alaw
/* +++ end +++ 2018.8.27 */
/**************************************************/

//从网络接收rtp数据
BOOL    RecvRTPDataFromNet()
{
	UINT32 channel;
	fd_set readfds;	
	struct timeval  tv;
	tv.tv_sec = 0;
	tv.tv_usec = 50;
	char szlog[1024];
	int  nloglen;
	
	if(g_haveSocket)
	{
		INT32 i;

		memcpy((PCHAR)&readfds, (PCHAR)&g_readFds, sizeof(readfds));
		
		i = select(g_maxFd + 1, &readfds, NULL, NULL, &tv);
		if(unlikely(i < 0))
		{
			// Something error
			LogError(__FILE__, __LINE__, SHN537_MODULE, "select error in RecvRTPDataFromNet(i:%d errno:%d)", i, errno);
		}
		else if(unlikely(i == 0))
		{
			// timeout
		}
		else 
		{	
			for(channel = 0; channel < MAX_CHANNEL && i > 0; channel++)
			{
				RtpSession *session;

				session = boardInfo.chInfo[channel].session;
				
				if(session != NULL && boardInfo.chInfo[channel].nRun/*&& IsSessionReadable(session)*/
					&& session->nLocalCh == -1
					)
				{
					SynsSocket sockfd = session->rtp.socket;
					if(likely(sockfd >= 0))
					{
						if(FD_ISSET(sockfd, &readfds))
						{
							RTPJitterInput(session);
							i--;
						}
					}
				}
				/* +++ start +++ add by jince problem: 	OS-12487 D型FAX */
				else if(boardInfo.chInfo[channel].stFaxInfo.bFax)
				{
					char	    szBuf[FAXRECBUFSZ] ={0};
					INT32	    error = 0;
					struct      sockaddr_storage remaddr;
					socklen_t	addrlen	= sizeof (remaddr);
					SynsSocket  sockfd = boardInfo.chInfo[channel].stFaxInfo.socket;

					if (likely(sockfd >= 0)
						&& FD_ISSET(sockfd, &readfds))
					{
						while (1)
						{
							error = recvfrom(sockfd, 
								(char *)szBuf,
								FAXRECBUFSZ, 
								0,
								(struct sockaddr *) &remaddr,
								&addrlen);
							if (error > 0)
							{
								//sfax_t38_in(channel,NULL,szBuf,error);
							}
							else
							{
								break;
							}
						}
					}
				}
				/* +++ end +++ 2018.8.25 */
			}
		}
	}
	return TRUE;
}

//将jitter数据写到管道
void    WriteChannel(UINT32 channel)
{
	if (channel < 0 || channel >= MAX_CHANNEL )
	{
		return;
	}
	struct _tagChannelInfo *pChInfo;
	RtpSession *session;
	CHAR buffer[1024];
	UINT64 currentTime;
	struct timespec now;
	INT64 diff;
	
	pChInfo = &boardInfo.chInfo[channel];
	session = pChInfo->session;
	
	clock_gettime(CLOCK_MONOTONIC, &now);
	currentTime = (UINT64)((UINT64)now.tv_sec * (UINT64)1000000) + (UINT64)((UINT64)now.tv_nsec/(UINT64)1000);

	if(unlikely(pChInfo->startRecvTime == 0))
	{
		// 第一次取得时间
		pChInfo->startRecvTime = currentTime;
		pChInfo->numOfPeriod = 1; 
		return;
	}
	
	diff = currentTime - (pChInfo->startRecvTime + (pChInfo->numOfPeriod * pChInfo->periodRecvTime));
	
	if(unlikely(diff >= 0))					// 如果剩余时间已经小于等于0,则读去数据到缓冲区中
	{
		PayloadType *payload;
		INT32 rlen;
		INT32 wlen;
		INT32 numOfPeriod;
		
		numOfPeriod = pChInfo->numOfPeriod;

		pChInfo->numOfPeriod += ((diff / pChInfo->periodRecvTime) + 1);
		
		/* +++ start +++ add by jince problem: 	OS-12487 D型FAX */
		if (boardInfo.chInfo[channel].stFaxInfo.bFax)
		{
			payload = RTPProfileGetPayload(pChInfo->stFaxInfo.profile, pChInfo->stFaxInfo.pt);
			//printf("pt %d.\n",pChInfo->stFaxInfo.pt);
		}
		else
			payload = RTPProfileGetPayload(session->rcv.profile, session->rcv.pt);
		/* +++ end +++ 2018.9.6 */
		if(payload == NULL)
			return;

		rlen = (INT32)(((pChInfo->periodRecvTime * payload->normal_bitrate) / 1000000) / 8);
		if(unlikely(rlen >= 1024 || rlen < 0))
		{
			LogError(__FILE__, __LINE__, SHN537_MODULE, "ch %d The need data length is exceed 1024 or is smaller than 0(%d)",channel, rlen);	
			return;
		}
		else 
		{
			{
				int i,nPcapCount=1;
				if (pChInfo->brtpfirst)//第一次送三包数据下去
				{
					nPcapCount = 3;
					pChInfo->brtpfirst = 0;
				}
				else if (pChInfo->numOfPeriod - numOfPeriod > 1)//补包
				{
					nPcapCount = pChInfo->numOfPeriod - numOfPeriod;
					LogError(__FILE__, __LINE__, SHN537_MODULE, "ch %d pcapcount %d",channel, nPcapCount);
				}

				for (i = 0 ; i < nPcapCount; i++)
				{
					wlen = RTPSessionRecv(session, buffer, rlen);
					
					if(wlen <= 0)
					{
						LogError(__FILE__, __LINE__, SHN537_MODULE, "ch %d RTPSessionRecv error in WriteChannel(code:%d)",channel, wlen);
					}
					else
					{	
						//for debug
						if (session->vosfrcv && session->bdbg)
							fwrite(buffer,1,wlen,session->vosfrcv);
						
						WriteRTPData(channel, session->rcv.pt, buffer, (UINT16)wlen);
					}
				}
			}
		}
	}
	else
	{
		// 如果diff出现翻转,则重置
		if(unlikely(diff + (pChInfo->periodRecvTime) < 0))
			pChInfo->startRecvTime = 0;
	}
	
}

//发送rtp数据包
BOOL    SendRTPDataToNet()
{
	CHAR 		buffer[MAX_VOICE_LENGTH];
	INT32 		result;
	UINT32 		channel;
	RtpSession 	*session;
	PayloadType *payload;
	INT32		len;
	PFIFOQUEUE 	codecOutBuffer;
	struct _tagChannelInfo *pChInfo;
	UINT64 dbg;

	UINT64 currentTime;
	struct timespec now;
	BOOL   bRet = TRUE;
	clock_gettime(CLOCK_MONOTONIC, &now);
	currentTime = (UINT64)((UINT64)now.tv_sec * (UINT64)1000000000) + (UINT64)((UINT64)now.tv_nsec);

	int i=0;
	codecOutBuffer = boardInfo.bufferInfo.codecOutBuffer;
 	result = GetAudioData(codecOutBuffer, &channel, buffer, MAX_VOICE_LENGTH,&dbg);
	while (result > 0)
	{
 		/*printf("lqf GetAudioData channel %d\n", channel);
 		for (i = 10; i < 20; i++)
 		{
 			printf("%x ", buffer[i]);
 		}
 		printf("\n");*/
	
		if(unlikely(channel >= MAX_CHANNEL))
		{
			LogMessage(__FILE__, __LINE__, SHN537_MODULE, "Get error channel number(%d) by GetAudioDAta", channel);
			goto NEXT;
		}
		
		pChInfo = &boardInfo.chInfo[channel];
		session = pChInfo->session;
		if (dbg == 0xaa55)
		{
			pChInfo->stFaxInfo.nDataLen += result/2;
			bRet = FALSE;
		}
		else if(session != NULL && pChInfo->nRun)
		{			
			payload = RTPProfileGetPayload(session->rcv.profile, session->rcv.pt);
			if(payload == NULL || ((3 == session->rcv.pt) &&(80 == result)))
			{
				pChInfo->currLen = 0;
				goto NEXT;
			}
			len = (INT32)(((pChInfo->periodSendTime * payload->normal_bitrate) / 1000000) / 8);
			
			if(result > (MAX_SEND_BUFFER - pChInfo->currLen))
			{
				// 队列错误，清空
				LogError(__FILE__, __LINE__, SHN537_MODULE, "ch %d Cann't put rtp data into sendbuffer! result(%d), pChInfo->currLen(%d)",
					channel, result, pChInfo->currLen);
				pChInfo->currLen = 0;
				goto NEXT;
			}
			
			memcpy(pChInfo->sendBuffer + pChInfo->currLen, buffer, result);
			pChInfo->currLen += result;
			
			if(pChInfo->currLen >= len)
			{
				if(session->nLocalCh == -1)
				{
					RTPSessionSend(session, pChInfo->sendBuffer, pChInfo->currLen);
				}
				else	//本地自环
				{
					WriteRTPData(session->nLocalCh, session->snd.pt, pChInfo->sendBuffer, (UINT16)pChInfo->currLen);
				}
				

// 				pChInfo->untsendTimenew = dbg;
 				pChInfo->nCount++;
// 				if (pChInfo->untsendTimeold == 0)
// 				{
// 					pChInfo->untsendTimeold = dbg;
// 				}
// 
// 				if (channel == 0 && (pChInfo->untsendTimenew - pChInfo->untsendTimeold) !=  20000)
// 				{
// 					printf("ch %d Count %d,time %d\n",channel,pChInfo->nCount,(pChInfo->untsendTimenew - pChInfo->untsendTimeold));
// 				}
// 
// 				pChInfo->untsendTimeold = pChInfo->untsendTimenew;
				
				
			//	if (channel == 0)
				{
					UINT64 systime,thdtime;

					if(pChInfo->untsysfirstsendtime == 0)
					{
						pChInfo->untsysfirstsendtime = dbg;
					}
					else
					{
						systime = dbg - pChInfo->untsysfirstsendtime;
					}

					if (pChInfo->untthdfirstsendtime == 0)
					{
						pChInfo->untthdfirstsendtime = currentTime;
					}
					else
					{
						thdtime = (currentTime - pChInfo->untthdfirstsendtime)/1000;
					}
					
					if (pChInfo->nCount != 1)
					{
						if ((currentTime - pChInfo->untthdfirstsendtime)/1000/pChInfo->periodSendTime >= pChInfo->nCount + pChInfo->nCompensatoryCount)
						{
							RTPSessionSend(session, pChInfo->sendBuffer, pChInfo->currLen);
// 							if (channel == 0)
// 							{
// 								printf("ch %d count0:%d count1:%d CompensatoryCount:%d countdiff:%d.\n",
// 									channel,
// 									(currentTime - pChInfo->untthdfirstsendtime)/1000/pChInfo->periodSendTime,
// 									pChInfo->nCount,
// 									pChInfo->nCompensatoryCount,
// 									(currentTime - pChInfo->untthdfirstsendtime)/1000/pChInfo->periodSendTime - pChInfo->nCount - pChInfo->nCompensatoryCount
// 									);
// 							}
							
							pChInfo->nCompensatoryCount ++;
						}
					}
				}

				//for debug
				if (session->vosfsnd && session->bdbg)
					fwrite(pChInfo->sendBuffer,1,pChInfo->currLen,session->vosfsnd);
				pChInfo->currLen = 0;
			}
		}
		/* +++ start +++ add by jince problem: 	OS-12487 D型FAX */
		else if (pChInfo->stFaxInfo.bFax)
		{
			short   szBuf[FAXRECBUFSZ] ={0};
// 			if (!vosfsnd)
// 			{		
// 				vosfsnd = fopen("1.pcm","wb+");
// 			}
// 			fwrite(buffer,1,result,vosfsnd);
			g711a_decode(szBuf, buffer, result*2);//转pcm16
			//sfax_pcm_in(channel,szBuf,result);
			bRet = FALSE;

		}
		/* +++ end +++ 2018.8.27 */
		
NEXT:
		result = GetAudioData(codecOutBuffer, &channel, buffer, MAX_VOICE_LENGTH,&dbg);
	}

	return bRet;
}

//收发rtp数据处理线程
INT32 ProcessRTPData()
{
	UINT32 channel;
	BOOL bNeedSleep = TRUE;

	// 从socket上接收所有通道的数据,并放入JitterBuffer
  	RecvRTPDataFromNet();
 	
	for(channel = 0; channel < MAX_CHANNEL; channel++)
	{
		RtpSession *session;
		UINT32 dwCurTime = GetTickCount();

		session = boardInfo.chInfo[channel].session;
		if(session != NULL && boardInfo.chInfo[channel].nRun
			&& session->nLocalCh == -1
			)
		{
			if(session->dwLastRcvDataTime == 0)
				session->dwLastRcvDataTime = GetTickCount();
			
			if(session->dwMaxInterval != 0 && !boardInfo.chInfo[channel].stFaxInfo.bFax)//add by jince for OS-12487 传真时关闭超时检查  2018.9.6
			{
				if(session->dwLastRcvDataTime != 0 && dwCurTime > session->dwMaxInterval*1000 + session->dwLastRcvDataTime)
				{
					LogMessage(__FILE__,__LINE__,SHN537_MODULE,"There have been %ds not recvive data from net in %d channel!\n",session->dwMaxInterval,channel);
					session->dwLastRcvDataTime = 0;
					boardInfo.chInfo[channel].bRtpTimeOut = TRUE;
				}
			}

			WriteChannel(channel);	// 读取该通道上的RTP数据到CodecInBuffer中
			bNeedSleep = FALSE;
		}

		//开启了传真
		if (boardInfo.chInfo[channel].stFaxInfo.bFax && boardInfo.chInfo[channel].stFaxInfo.nDataLen !=0)
		{
			static DWORD dwtime = 0;
			DWORD dwtime0;

			int nlen = 160;
			while (boardInfo.chInfo[channel].stFaxInfo.nDataLen >= nlen)
			{
				if (!dwtime)
				{
					dwtime = GetTickCount();
				}
				else
				{
					dwtime0 = GetTickCount() - dwtime;
					dwtime = GetTickCount();
				}
				boardInfo.chInfo[channel].stFaxInfo.nDataLen -= nlen;
				//sfax_timing_update(channel,nlen,1);
			//	printf("nDataLen %d difftime %d.\n",boardInfo.chInfo[channel].stFaxInfo.nDataLen,dwtime0);

			}
// 			else
// 			{
// 				boardInfo.chInfo[channel].stFaxInfo.nDataLen = 0;
// 			}
		}
	}
	
	// 将CodecOutBuffer中的所有数据到socket上	
	bNeedSleep = SendRTPDataToNet();
	
 	if (bNeedSleep)
 		usleep(2000);

	return 0;
}

//写日志函数
inline void WriteLog(UCHAR ucLogLevel,char* chr,...)
{
	/*+++ start +++ add by jince problem:BIP-46*/
	char szBaseInfo[1024]= {0};
	va_list		ap;
    /* +++ end +++ */

	va_start(ap, chr);
	vsprintf(szBaseInfo, chr, ap);
	va_end(ap);

	printf("%s\n",szBaseInfo);

	return 0;
}

inline BOOL ValidLogLevel(UCHAR ucLogLevel)
{
	//if(ucLogLevel > boardInfo.ucLogLevel) return FALSE;
	
	return TRUE;
}

INT32 RTPNewSession(int nBId,int nBCh,int nPayload,int nRtpPayload,int nPtime,PCHAR pRemoteIP,int nPort,PCHAR pLocalIP,int nDynTvNumber)
{
	FIFOMSGITEM item;
	stPciToRtpNewSession stPciToRtpNS;
	BOOL bret;
	
	//printf("RTPNewSession nBId %d, nBCh %d, nPayload %d, nRtpPayload %d, pRemoteIP %s, nPort %d, pLocalIP %s\n",
	//	nBId, nBCh, nPayload, nRtpPayload, pRemoteIP, nPort, pLocalIP);

	stPciToRtpNS.nBid = nBId;
	stPciToRtpNS.nBch = nBCh;
	stPciToRtpNS.nPayload = nPayload;
	stPciToRtpNS.nRtpPayload = nRtpPayload;
	stPciToRtpNS.nPtime = nPtime;
	strcpy(stPciToRtpNS.szRemoteIP,pRemoteIP);
	stPciToRtpNS.nPort = nPort;
	stPciToRtpNS.nDynTvNumber = nDynTvNumber;
	strcpy(stPciToRtpNS.szLocalIP,pLocalIP);

	item.Head.ucCommand = HWRTPNEWSESSION;
	item.Head.wDataLen = sizeof(stPciToRtpNS);

	memcpy(item.Msg.ucN,&stPciToRtpNS,sizeof(stPciToRtpNS));

	bret = FIFO_LockedAppendMsg(&BoardInfo[0].csQ_DllToSys,boardInfo.pQ_PCIToRTP,sizeof(FIFOMSGHEAD) + item.Head.wDataLen,(PUCHAR)&item);

	if (!bret)
	{
		LogMessage(__FILE__, __LINE__, SHN537_MODULE,"RTPNewSession FIFO_AppendMsg Failed ch %d, pt %d, ptime %d, remoteip %s, remoteport %d localIP %s",
			nBCh,nPayload,nPtime,pRemoteIP,nPort,pLocalIP);
		printf("RTPNewSession Failed!!!!! nBId %d, nBCh %d, nPayload %d, nRtpPayload %d, ptime %d, pRemoteIP %s, nPort %d, pLocalIP %s\n",
			nBId, nBCh, nPayload, nRtpPayload, nPtime, pRemoteIP, nPort, pLocalIP);
	}

	return 0;
}

//启动session
INT32 RTPNewSessionHandle(int nBId,int nBCh,int nPayload,int nRtpPayload,int nPtime,PCHAR pRemoteIP,int nPort,PCHAR pLocalIP,int nDynTvNumber)
{
	if (nBCh < 0 || nBCh >= MAX_CHANNEL)
	{
		return -1;
	}

	static INT32 result;
	struct _tagChannelInfo *pChInfo = (struct _tagChannelInfo *)&boardInfo.chInfo[nBCh];
	RtpSession *session;
	session = pChInfo->session;
	char filePath[MAX_PATH] = {0};
	char szLocalIP[512] = {0};

	//LogMessage(__FILE__, __LINE__, SHN537_MODULE,"RTPNewSession ch %d,pt %d remoteip %s, remoteport %d localIP %s",nBCh,nPayload,pRemoteIP,nPort,pLocalIP);
	
	session->recv_ts = 0;
	session->rcv.ssrc = 0;
	session->lastpacktick = 0;
	session->jitter->nChID = nBCh;
	session->nChID = nBCh;
	session->dwLastRcvDataTime = 0;
	session->unFwdIp = 0;
	session->rcv.telephone_events_pt = 101;
	session->snd.telephone_events_pt = nDynTvNumber;
	session->dwMaxInterval = BoardInfo[0].nRTPTimeOut;
	session->nAutoReDir = BoardInfo[0].nRTPAutoDir;
	session->ncnt = 0;

	RTPSessionSetDscp(session,BoardInfo[0].nDSCP);

	if (session->bdbg)
	{
		// for debug
		if (session->vosfrcv != NULL)
		{
			fclose(session->vosfrcv);
			session->vosfrcv = NULL;
		}
		sprintf(filePath,"vosrcv%d.pcm",nBCh);
		session->vosfrcv = fopen(filePath,"wb+");
		
		
		if (session->vosfsnd != NULL)
		{
			fclose(session->vosfsnd);
			session->vosfsnd = NULL;
		}
		sprintf(filePath,"vossnd%d.pcm",nBCh);
		session->vosfsnd = fopen(filePath,"wb+");
	}
	if (pLocalIP == NULL)
		strcpy(szLocalIP,"0.0.0.0");
	else
		strcpy(szLocalIP,pLocalIP);
	RTPSessionSetLocalAddr(session, szLocalIP, BoardInfo[0].nMinPort + 4 * nBCh);
	RTPSessionSetRemoteAddr(session, pRemoteIP, nPort);
	
	if(strcmp(szLocalIP,pRemoteIP) == 0)
		session->nLocalCh = GetPortOffset(pRemoteIP);
	else
		session->nLocalCh = -1;
	//+++start+++ 将socket原先的数据给清理掉
	{
		struct sockaddr     remaddr;
		socklen_t			addrlen = sizeof (remaddr);
		int                 nRcvLen;
		INT32	            bufsz = 4096;
		SynsSocket          sockfd = session->rtp.socket;
		
		if(sockfd > 0)
		{
			char szRcvBuf[4096];
			do
			{
				nRcvLen = recvfrom(sockfd, 
							szRcvBuf,
							bufsz, 
							0,
							(struct sockaddr *) &remaddr,
							&addrlen);
			}while(nRcvLen > 0);
		}
	}
	//+++ end +++ 将socket原先的数据给清理掉
	
	RTPSessionSetSendPayloadType(session, nPayload);
	RTPSessionSetRecvPayloadType(session, nPayload);
	switch(nPayload)
	{
		case TYPE_PAYLOAD_PCMA:
		case TYPE_PAYLOAD_PCMU:
		case TYPE_PAYLOAD_G729:
			{
				pChInfo->periodSendTime = (UINT64)(1000 * nPtime);		// us
				pChInfo->periodRecvTime = (UINT64)(1000 * nPtime);		// us	
				break;
			}
		case TYPE_PAYLOAD_GSM:
			{
				pChInfo->periodSendTime = (UINT64)(1000 * boardInfo.nGSM);		// us
				pChInfo->periodRecvTime = (UINT64)(1000 * boardInfo.nGSM);		// us
				break;
			}
		default:
			break;
	
	}

	pChInfo->startRecvTime = 0;
	pChInfo->numOfPeriod = 0;
	pChInfo->currLen = 0;

	pChInfo->nRun = TRUE;
	
	pChInfo->brtpfirst = TRUE;
	ResetFdset();
	result = 0;

	pChInfo->nTxDtStep = Tx_Idle;
	pChInfo->nPosIN = 0;
	pChInfo->nPosOut = 0;
	memset(pChInfo->szdt,0,HWDTMFCOUNT);
	//dbg
	pChInfo->untsysfirstsendtime = 0;
	pChInfo->untthdfirstsendtime = 0;
	pChInfo->nCount = 0;
	pChInfo->nCompensatoryCount = 0;
	pChInfo->bRtpTimeOut = FALSE;

	return result;
}

void    RTPDestroySession(int nBId, int nBCh)
{
	FIFOMSGITEM item;
	BOOL bret;

	item.Head.ucCommand = HWRTPDESTROYSESSION;
	item.Head.wDataLen = 0;
	item.Head.wPara = nBCh;
	
	bret = FIFO_LockedAppendMsg(&BoardInfo[0].csQ_DllToSys,boardInfo.pQ_PCIToRTP,sizeof(FIFOMSGHEAD) + item.Head.wDataLen,(PUCHAR)&item);
	
	if (!bret)
	{
		LogMessage(__FILE__, __LINE__, SHN537_MODULE,"RTPDestroySession FIFO_AppendMsg Failed ch %d",nBCh);
	}

	return ;
}
//关闭session
void    RTPDestroySessionHandle(int nBId, int nBCh)
{
	if (nBCh < 0 || nBCh >= MAX_CHANNEL)
	{
		return;
	}
	static BOOL result;
	mblk_t		*mp = NULL;
	UINT32  channel = nBCh;
	struct _tagChannelInfo *pChInfo = (struct _tagChannelInfo *)&boardInfo.chInfo[channel];
	
	if(pChInfo->session == NULL)
		return NULL;

	
	boardInfo.chInfo[channel].nRun = FALSE;

	//for debug
	if (pChInfo->session->bdbg)
	{
		if (pChInfo->session->vosfrcv != NULL)
		{
			fclose(pChInfo->session->vosfrcv);
			pChInfo->session->vosfrcv = NULL;
		}
		if (pChInfo->session->vosfsnd != NULL)
		{
			fclose(pChInfo->session->vosfsnd);
			pChInfo->session->vosfsnd = NULL;
		}
	}

	//释放jitter
	RTPJitterDestroy(pChInfo->session);

	//重置session参数
	RTPSessionUninit(pChInfo->session);

	//重建jitter
	pChInfo->session->jitter = RTPJitterNew(pChInfo->session, 1280, 3200);

	//配置session参数
	RTPSessionInit2(pChInfo->session,RTP_SESSION_SENDRECV);

	//重置g_readFds
	ResetFdset();

	RTPSignalTableInit(&pChInfo->session->on_telephone_event, pChInfo->session, "telephone-event");

	RTPSessionSignalConnect(pChInfo->session, RTP_SIGNAL_TELPH,  (RtpCallback)RtpRecvTelephEvent, channel);

	//LogMessage(__FILE__, __LINE__, SHN537_MODULE,"RTPDestroySession ch %d",nBCh);

	return NULL;
}


//重置g_readFds
void    ResetFdset()
{
	UINT32 channel;
	
	g_haveSocket = FALSE;
	g_maxFd = 0;
	FD_ZERO(&g_readFds);
	
	for(channel = 0; channel < MAX_CHANNEL; channel++)
	{
		RtpSession *session;
		
		session = boardInfo.chInfo[channel].session;
		
		if(session != NULL /*&& IsSessionReadable(session)*/)
		{
			SynsSocket sockfd = session->rtp.socket;
			if(likely(sockfd >= 0) && boardInfo.chInfo[channel].nRun)
			{
				FD_SET(sockfd , &g_readFds);
				
				if(sockfd > g_maxFd)
					g_maxFd = sockfd;
				g_haveSocket = TRUE;
			}
		}
		/* +++ start +++ add by jince problem: 	OS-12487 D型FAX */
		{
			SynsSocket sockfd = boardInfo.chInfo[channel].stFaxInfo.socket;
			if (likely(sockfd >= 0) && boardInfo.chInfo[channel].stFaxInfo.bFax)
			{
				FD_SET(sockfd , &g_readFds);
				
				if(sockfd > g_maxFd)
					g_maxFd = sockfd;
				g_haveSocket = TRUE;
			}
		}
		/* +++ end +++ 2018.8.25 */
	}
}

int HandlePCIToRTPMsg()
{
	PFIFOMSGITEM pItem = NULL;
	while ((pItem = FIFO_TryPopMsg(boardInfo.pQ_PCIToRTP)) != NULL)
	{
		if (HWRTPNEWSESSION == pItem->Head.ucCommand)
		{
			stPciToRtpNewSession stPciToRtpNS;
			memcpy(&stPciToRtpNS,pItem->Msg.ucN,pItem->Head.wDataLen);

			RTPNewSessionHandle(stPciToRtpNS.nBch,stPciToRtpNS.nBch,stPciToRtpNS.nPayload,stPciToRtpNS.nRtpPayload,stPciToRtpNS.nPtime,stPciToRtpNS.szRemoteIP,stPciToRtpNS.nPort,stPciToRtpNS.szLocalIP,stPciToRtpNS.nDynTvNumber);
		}
		else if(HWRTPDESTROYSESSION == pItem->Head.ucCommand)
		{
			RTPDestroySessionHandle(0,pItem->Head.wPara);
		}
		else if (HWRTPSEND2833DT == pItem->Head.ucCommand)
		{
			HwSend2833DTHandle(0,pItem->Head.wPara,pItem->Msg.ucN[0]);
		}
		else if (HWRTPSETENCRYPT == pItem->Head.ucCommand)
		{
			HwSetEncryptHandle(pItem->Head.wPara,pItem->Msg.ucN[0],pItem->Msg.ucN[1]);
		}
		else if (HWRTPSETSRTP == pItem->Head.ucCommand)
		{
			Session_set_srtp_t srtp = {0};
			memset(&srtp,0,sizeof(Session_set_srtp_t));
			memcpy(&srtp,pItem->Msg.ucN,pItem->Head.wDataLen);
			HwSetSRTPHandle(pItem->Head.wPara,srtp);
		}
		else if (HWRTPSTARTFAX == pItem->Head.ucCommand)// add by jince for OS-12487 D型FAX 2018.8.25 
		{
			S905X_T38_ATTR s905x_t38_attr;
			memcpy(&s905x_t38_attr,pItem->Msg.ucN,pItem->Head.wDataLen);
			HwFAXStartHandle(pItem->Head.wPara,s905x_t38_attr);
		}
		else if (HWRTPCLOSEFAX == pItem->Head.ucCommand)
		{
			HwFAXCloseHandle(pItem->Head.wPara);
		}
		else if (HWRTPFAXDATA == pItem->Head.ucCommand)
		{
			HwFaxDispatchSysCmdHeadle(pItem->Head.wPara,pItem->Msg.dwN[0]);
		}
		FIFO_RmvCurMsg(boardInfo.pQ_PCIToRTP);
		pItem = NULL;
	}
}

// ULONG GetTickCount()
// {
//     struct timeval tv;
//     gettimeofday(&tv, NULL);
// 	return ((tv.tv_sec * 1000) + (tv.tv_usec / 1000));
// }

//+++start+++ added by xjw for SMG4032BLC-12
int TxDtmf2833Handle(int nBId,int nStep,int nCh)
{
	if (nCh < 0 || nCh >= MAX_CHANNEL)
	{
		return -1;
	}
	PHWDLL_BRDINFO	pB	= &BoardInfo[nBId];
	struct _tagChannelInfo *pChInfo = (struct _tagChannelInfo *)&boardInfo.chInfo[nCh];
	DWORD dwWaitingTime = 0;
	DWORD dwWaitingDurationTime = 0;
	UCHAR duration = 8;

    switch(pChInfo->nTxDtStep)
	{
    case Tx_Idle:
		if (pChInfo->nPosIN != pChInfo->nPosOut)
		{
			pChInfo->nTxDtStep = Tx_M1;
		}
		break;
	case Tx_M1:
		pChInfo->session->send_ts +=480;
        pChInfo->n2833Send_ts = pChInfo->session->send_ts;
		RTPSessionSendDtmf(pChInfo->session,pChInfo->szdt[pChInfo->nPosOut],pChInfo->nTxDtStep,pChInfo->n2833Send_ts);
		pChInfo->nTxDtStep = Tx_M2;
		pChInfo->dwStepStartTime1 = GetTickCount();
		break;
	case Tx_M2:
		pChInfo->dwStepStartTime2 = GetTickCount();
		dwWaitingTime = pChInfo->dwStepStartTime2 - pChInfo->dwStepStartTime1;
		dwWaitingDurationTime = 20;
		//等待发送完成
		if (dwWaitingTime >= dwWaitingDurationTime)
		{
			RTPSessionSendDtmf(pChInfo->session,pChInfo->szdt[pChInfo->nPosOut],pChInfo->nTxDtStep,pChInfo->n2833Send_ts);
			pChInfo->nTxDtStep = Tx_M3;
			pChInfo->dwStepStartTime1 = pChInfo->dwStepStartTime2;
		}
		break;
	case Tx_M3:
		pChInfo->dwStepStartTime2 = GetTickCount();
		dwWaitingTime = pChInfo->dwStepStartTime2 - pChInfo->dwStepStartTime1;
		dwWaitingDurationTime = 20;
		//等待发送完成
		if (dwWaitingTime >= dwWaitingDurationTime)
		{
			RTPSessionSendDtmf(pChInfo->session,pChInfo->szdt[pChInfo->nPosOut],pChInfo->nTxDtStep,pChInfo->n2833Send_ts);
			pChInfo->nTxDtStep = Tx_M4;
			pChInfo->dwStepStartTime1 = pChInfo->dwStepStartTime2;
		}
		break;
	case Tx_M4:
		pChInfo->dwStepStartTime2 = GetTickCount();
		dwWaitingTime = pChInfo->dwStepStartTime2 - pChInfo->dwStepStartTime1;
		dwWaitingDurationTime = 20;
		//等待发送完成
		if (dwWaitingTime >= dwWaitingDurationTime)
		{
			RTPSessionSendDtmf(pChInfo->session,pChInfo->szdt[pChInfo->nPosOut],pChInfo->nTxDtStep,pChInfo->n2833Send_ts);
			pChInfo->nTxDtStep = Tx_M5;
			pChInfo->dwStepStartTime1 = pChInfo->dwStepStartTime2;
		}
		break;
	case Tx_M5:
		pChInfo->dwStepStartTime2 = GetTickCount();
		dwWaitingTime = pChInfo->dwStepStartTime2 - pChInfo->dwStepStartTime1;
		dwWaitingDurationTime = 20;
		//等待发送完成
		if (dwWaitingTime >= dwWaitingDurationTime)
		{
			RTPSessionSendDtmf(pChInfo->session,pChInfo->szdt[pChInfo->nPosOut],pChInfo->nTxDtStep,pChInfo->n2833Send_ts);
			pChInfo->nTxDtStep = Tx_Idle; //DT发送结束之后需要将发送状态给清零
			pChInfo->dwStepStartTime1 = 0;
			pChInfo->session->ucTx_2833 = 0;
			pChInfo->nPosOut ++;
			if (pChInfo->nPosOut >= HWDTMFCOUNT)
			{
				pChInfo->nPosOut = 0;
			}
		}
		break;
	default:
		break;
	}

	return 0;
}

void HandleTx2833RTPMsg()
{
	UINT32 i;
	for (i = 0; i < MAX_CHANNEL; i++)
	{
		TxDtmf2833Handle(0,boardInfo.chInfo[i].nTxDtStep,i);
	}
}
//+++end+++ added by xjw

//RTP数据收发线程
int    HwRTPThread()
{
	int nret;
	while (1)
	{
		if (nRTPExit)
		{
 			printf("rtp thread exit...\n");
 			return 0;
 		}

		HandlePCIToRTPMsg();
        HandleTx2833RTPMsg();
		ProcessRTPData();
	//	pthread_yield();

	}
	return 0;
}

//创建RTP收发线程
int    HwCreateRTPThread()
{
	pthread_t  ntid;
	int ret = 0;
	int s;
	pthread_attr_t attr;
	struct sched_param param;

	pthread_attr_init(&attr);
	s = pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    s = pthread_attr_setschedpolicy(&attr, SCHED_RR);//设置调度模式
    s = sched_get_priority_max(SCHED_RR);            //获取RR调度模式下的最大线程优先级
    param.sched_priority = s;                        //设置线程优先级
    s = pthread_attr_setschedparam(&attr, &param);

	//创建rtp收发线程
	ret = pthread_create(&ntid,&attr,HwRTPThread,NULL);
	if(ret)
	{
		pthread_attr_destroy(&attr);
		return ret;
	}
	pthread_attr_destroy(&attr);

	nRTPThreadID = ntid;

	return 0;
}

//初始化boardinfo
int    HwInitBoardInfo()
{
	UINT32 i;
	char err[300]={0};
	struct timespec now;

	//管道初始化
	memset((PCHAR)&boardInfo,0,sizeof(struct _tagBoardInfo));

	//通道初始化
	for (i = 0; i < MAX_CHANNEL; i++)
	{
		memset((PCHAR)&boardInfo.chInfo[i], 0, sizeof(struct _tagChannelInfo));
		boardInfo.chInfo[i].stFaxInfo.socket = -1;
	}

	boardInfo.nG711A = BoardInfo[0].nG711A;
	boardInfo.nG711U = BoardInfo[0].nG711U;
	boardInfo.nG729A = BoardInfo[0].nG729A;
	boardInfo.nGSM = 20;
	boardInfo.bufferInfo.codecOutBuffer = &BoardInfo[0].kernel_output.Shn_SysToDll->ioVocQueue;
	boardInfo.bufferInfo.codecInBuffer1 = &BoardInfo[0].kernel_output.Shn_DllToSys->ioVocQueue;
	boardInfo.ucLogLevel = 8;
	boardInfo.nOmitABCD = BoardInfo[0].nOmitABCD;
	//初始化pci到rtp线程间管道

	boardInfo.pQ_PCIToRTP = FIFO_AllocMem("PCITORTP",4096,err);
	BoardInfo[0].nDSCP = 0;

	//初始化信号量
//	SynsInitMutex(&boardInfo.FaxRTPmutex, NULL);

	LogMessage(__FILE__, __LINE__, SHN537_MODULE,"name:%s.addr:0x%x",boardInfo.bufferInfo.codecOutBuffer->szName,boardInfo.bufferInfo.codecOutBuffer->pucBuf);

	
	LogMessage(__FILE__, __LINE__, SHN537_MODULE,"init rtp board ok!");
	return 0;
}

extern PFNONSYSTODLLMSG pfnOnSysToDllMsg;
//2833DT回调函数
void RtpRecvTelephEvent(RtpSession* session, LONG arg1, LONG userData)
{
//	printf("ch %d rec %d dt cnt %d.\n",userData,arg1,session->ncnt);

    PHWDLL_BRDINFO     pB = &BoardInfo[0];
	FIFOMSGITEM        stItem;
	PFNONSYSTODLLMSG   p;
	int                ch = userData;
	UCHAR              cDTMF;

	if(0<=arg1 && 9>= arg1)
	{
		cDTMF = arg1+48;                                 //0123456789
	}
	else if(12<=arg1 && 15>= arg1)
	{
		if (!boardInfo.nOmitABCD)
		{
			return;
		}
		cDTMF = arg1+53;                                 //ABCD
	}
	else if(10==arg1)
	{
		cDTMF = arg1+32;                                 //*
	}
	else if(11==arg1)
	{
		cDTMF = arg1+24;                                 //#
	}
	
	//1、抛出DTMFDISPLAY
	stItem.Head.ucCommand = SYS_RCVDTMF_CHAR_DISPLAY;
	
    stItem.Head.wPara   = ch;
	
    stItem.Head.wDataLen  = 1;
	
    memcpy(stItem.Msg.ucN, &cDTMF, 1);
	
	if (pfnOnSysToDllMsg)
	{
		pfnOnSysToDllMsg(0,&stItem);
	}

	//2、抛出DTMF
    stItem.Head.ucCommand = SYS_RCVDTMF_CHAR;
	
    stItem.Head.wPara   = ch;
	
    stItem.Head.wDataLen  = 1;
	
    memcpy(stItem.Msg.ucN, &cDTMF, 1);

	if (pfnOnSysToDllMsg)
	{
		pfnOnSysToDllMsg(0,&stItem);
	}

	return;
}

//HWRTP初始化
int    HwInitRTP()
{
	INT32    result = -1;
	UINT32   channel;
	PHWDLL_BRDINFO     pB = &BoardInfo[0];

	nRTPExit = 0;
	//初始化boardinfo
	HwInitBoardInfo();

	//synrtp初始化
	RTPInit();

	//srtp初始化
	//if(pB->nTransportProtocol == 2)
	{
		result = syn_srtp_init();
		if(result != 0)
			printf("ERROR:srtp init errorcode(%d)!\n", result);
		else
			printf("srtp init ok!\n");
	}

	LogMessage(__FILE__, __LINE__, SHN537_MODULE,"HwInitRTP IPv6 %d.",BoardInfo[0].nUseIPv6);
	
	RTPSetIPv6Flag(BoardInfo[0].nUseIPv6);

	//创建session
	for (channel = 0; channel < MAX_CHANNEL; channel ++)
	{
		struct _tagChannelInfo *pChInfo = (struct _tagChannelInfo *)&boardInfo.chInfo[channel];
		RtpSession * session;
		session = RTPSessionNew(RTP_SESSION_SENDRECV);
		session->nChID = channel;
		if (session == NULL)
		{
			LogError(__FILE__, __LINE__, SHN537_MODULE, "ch %d Create RTP session failed!",channel);
			return -1;
		}

		pChInfo->nRun = FALSE;
		pChInfo->bRtpTimeOut = FALSE;
		if(pChInfo->session != NULL)
		{
			LogWarning(__FILE__, __LINE__, SHN537_MODULE, "ch %d session is not destroyed before create a new!", channel);
			RTPSessionDestroy(pChInfo->session);
			pChInfo->session = NULL;
		}
		RTPSessionSetProfile(session, &gSynwaydVoipProfile);
 		RTPSessionSignalConnect(session, RTP_SIGNAL_TELPH,  (RtpCallback)RtpRecvTelephEvent, channel);
// 		RTPSessionSignalConnect(session, RTP_SIGNAL_NETERR, (RtpCallback)RtpRecvNetErrEvent, channel);
// 		RTPSessionSignalConnect(session, RTP_SIGNAL_TSJUMP, (RtpCallback)RtpRecvTimesJumpEvent, channel);
//		RTPSessionSetDscp(session,DscpArgument);
		pChInfo->session = session;
		
		pChInfo->session->unFwdIp = 0;
		pChInfo->session->rcv.telephone_events_pt = 101;
		pChInfo->session->snd.telephone_events_pt = 101;
		pChInfo->session->dwMaxInterval = pB->nRTPTimeOut;


		pChInfo->session->nAutoReDir = 1;
		pChInfo->session->use_connect = 0;
		pChInfo->session->bdbg = 0;
		pChInfo->session->vosfsnd = NULL;
		pChInfo->session->vosfrcv = NULL;
		memset(&pChInfo->session->srtp,0,sizeof(Session_srtp_t));
		/* +++ start +++ add by jince problem: 	OS-12487 D型FAX 初始化 */
		pChInfo->stFaxInfo.bFax = FALSE;
		pChInfo->stFaxInfo.nT38EcmEnable = pB->nT38EcmEnable;
		pChInfo->stFaxInfo.nDataLen = 0;
		memset(&pChInfo->stFaxInfo.stT38Attr,0,sizeof(S905X_T38_ATTR));
		/* +++ end +++ 2018.8.25 */
		pChInfo->session->ucTx_2833 = 0; //added by xjw for SMG4032BLC-12
	}
	
	//创建定时器收发rtp数据
	HwCreateRTPThread();

	LogMessage(__FILE__, __LINE__, SHN537_MODULE,"HwInitRTP Success!!");
	return 0;
}

//HWRTP退出
int    HwUnInitRTP()
{
	UINT32   channel;

	//等待rtp线程退出
	nRTPExit = 1;
	pthread_join(nRTPThreadID,NULL);


	//释放rtpsession
	for (channel = 0; channel < MAX_CHANNEL; channel ++)
	{
		struct _tagChannelInfo *pChInfo = (struct _tagChannelInfo *)&boardInfo.chInfo[channel];
		if(pChInfo->session != NULL)
		{
			//关闭开着的rtp流
			if (pChInfo->session->nLocalCh == -1 && boardInfo.chInfo[channel].nRun)
			    RTPDestroySession(0,channel);

			//释放jitter
			RTPJitterDestroy(pChInfo->session);

			//释放session
			RTPSessionUninit(pChInfo->session);

			SynsFree (pChInfo->session);
			pChInfo->session = NULL;
		}
	}

	//退出rtp协议栈
 	RTPExit();

	FIFO_FreeMem(boardInfo.pQ_PCIToRTP);

	//释放信号量
//	SynsDestroyMutex(&boardInfo.FaxRTPmutex);

	LogMessage(__FILE__, __LINE__, SHN537_MODULE,"HwUnInitRTP Success!!");
	return 0;
}


void HwSend2833DT(int nBId, int nBCh, char ndt)
{
	FIFOMSGITEM item;
	BOOL bret;

	if (nBCh < 0)    return ;

	item.Head.ucCommand = HWRTPSEND2833DT;
	item.Head.wDataLen = 1;
	item.Head.wPara = nBCh;
	item.Msg.ucN[0] = ndt;
	
	bret = FIFO_LockedAppendMsg(&BoardInfo[0].csQ_DllToSys,boardInfo.pQ_PCIToRTP,sizeof(FIFOMSGHEAD) + item.Head.wDataLen,(PUCHAR)&item);
	
	if (!bret)
	{
		LogMessage(__FILE__, __LINE__, SHN537_MODULE,"HwSend2833DT FIFO_AppendMsg Failed ch %d",nBCh);
	}
}

void HwSend2833DTHandle(int nBId, int nBCh, char ndt)
{
	int nret;
	if (nBCh < 0)    return ;
	struct _tagChannelInfo *pChInfo = (struct _tagChannelInfo *)&boardInfo.chInfo[nBCh];
	
//	LogMessage(__FILE__, __LINE__, SHN537_MODULE,"ch %d send dt %c.\n",nBCh,ndt);

    pChInfo->szdt[pChInfo->nPosIN] = ndt;
	pChInfo->nPosIN ++;

	if (pChInfo->nPosIN >= HWDTMFCOUNT)
		pChInfo->nPosIN = 0;

}

int HwCheckRTPTimeOut(int nBid,int nBCh)
{
//	LogMessage(__FILE__, __LINE__, SHN537_MODULE,"RtpTimeOut :%d.\n",boardInfo.chInfo[nBCh].bRtpTimeOut);
	return boardInfo.chInfo[nBCh].bRtpTimeOut;
}

int HwSetRTPTimeout(int nTimeout)
{
	BoardInfo[0].nRTPTimeOut = nTimeout;
}

int    HwResetRTPTime(int nBid,int nBCh)
{
	if (nBCh < 0 || nBCh >= MAX_CHANNEL)
	{
		return -1;
	}
	RtpSession *session;
	UINT32 dwCurTime = GetTickCount();
	session = boardInfo.chInfo[nBCh].session;
	if(session != NULL && boardInfo.chInfo[nBCh].nRun
		&& session->nLocalCh == -1
		)
	{
		session->dwLastRcvDataTime = 0;
		boardInfo.chInfo[nBCh].bRtpTimeOut = FALSE;
	}
	return 0;
}

int HwSetDSCP(int nDSCP)
{
	BoardInfo[0].nDSCP = nDSCP;
}

void HwSetEncrypt(int nBId,int nBCh, UCHAR enc_flag, UCHAR enc11_value)
{
	FIFOMSGITEM item;
	BOOL bret;
	
	if (nBCh < 0)    return ;
	
	item.Head.ucCommand = HWRTPSETENCRYPT;
	item.Head.wDataLen = 2;
	item.Head.wPara = nBCh;
	item.Msg.ucN[0] = enc_flag;
	item.Msg.ucN[1] = enc11_value;
	
	bret = FIFO_LockedAppendMsg(&BoardInfo[0].csQ_DllToSys,boardInfo.pQ_PCIToRTP,sizeof(FIFOMSGHEAD) + item.Head.wDataLen,(PUCHAR)&item);
	
	if (!bret)
	{
		LogMessage(__FILE__, __LINE__, SHN537_MODULE,"HwSetEncrypt FIFO_AppendMsg Failed ch %d",nBCh);
	}
}

void HwSetSRTP(int nBId, int nBCh, int suite, char *key_send, int key_send_len, unsigned int ssrc_send, char *key_recv, int key_recv_len, int srtp_flag)
{
	FIFOMSGITEM item;
	BOOL bret;
	Session_set_srtp_t set_srtp = {0};

	if (nBCh < 0)    return ;
	
	item.Head.ucCommand = HWRTPSETSRTP;
	item.Head.wDataLen = sizeof(Session_set_srtp_t);
	item.Head.wPara = nBCh;

	memset(&set_srtp, 0x0, sizeof(Session_set_srtp_t));
	set_srtp.index = 0;
	set_srtp.suite = suite;
	memcpy(set_srtp.key_send, key_send, key_send_len);
	set_srtp.key_send_len = key_send_len;
	set_srtp.ssrc_send = ssrc_send;
	memcpy(set_srtp.key_recv, key_recv, key_recv_len);
	set_srtp.key_recv_len = key_recv_len;
	set_srtp.srtp_flag = srtp_flag;

	memcpy(item.Msg.ucN,&set_srtp,sizeof(Session_set_srtp_t));

	bret = FIFO_LockedAppendMsg(&BoardInfo[0].csQ_DllToSys,boardInfo.pQ_PCIToRTP,sizeof(FIFOMSGHEAD) + item.Head.wDataLen,(PUCHAR)&item);
	
	if (!bret)
	{
		LogMessage(__FILE__, __LINE__, SHN537_MODULE,"HwSetSRTP FIFO_AppendMsg Failed ch %d",nBCh);
	}
}

void HwSetEncryptHandle(int nBCh, UCHAR enc_flag, UCHAR enc11_value)
{
	if (nBCh < 0)    return ;
	
	LogMessage(__FILE__, __LINE__, SHN537_MODULE,"ch %d Encrypt %d %c.\n",nBCh,enc_flag,enc11_value);
	
    RTPSessionSetEncrypt(boardInfo.chInfo[nBCh].session,enc_flag,enc11_value);
}

void HwSetSRTPHandle(int nBCh, Session_set_srtp_t srtp)
{
	if (nBCh < 0)    return ;

	LogMessage(__FILE__, __LINE__, SHN537_MODULE,"ch %d SRTP config error\n",nBCh);
	
    RTPSessionSetSRTP(boardInfo.chInfo[nBCh].session,srtp);
}


/* +++ start +++ add by jince problem: 	OS-12487 D型FAX */
int   HwFaxSocketCreate(const char *addr, INT32 port, INT32 *sock_family)
{
	INT32		err;
	INT32		optval = 1;
	SynsSocket  sock = -1;
	int			nRecvBufSize = 64 *  1024;

	if (BoardInfo[0].nUseIPv6)
	{
		char num[8];
		struct addrinfo hints, *res0, *res;
		memset(&hints, 0, sizeof(hints));
		hints.ai_family = PF_UNSPEC;
		hints.ai_socktype = SOCK_DGRAM;
		snprintf(num, sizeof(num), "%d",port);
		err = getaddrinfo(addr,num, &hints, &res0);
		if(err != 0) 
		{
			LogWarning (__FILE__, __LINE__, RTP_MODULE, "Error in getaddrinfo on (addr=%s port=%i): %s", addr, port, gai_strerror(err));
			return -1;
		}
		
		for(res = res0; res; res = res->ai_next)
		{
			sock = socket(res->ai_family, res->ai_socktype, 0);
			if (sock < 0)
			  continue;
                
			err = setsockopt (sock, SOL_SOCKET, SO_REUSEADDR, (SOCKET_OPTION_VALUE)&optval, sizeof (optval));
			if(err < 0)
			{
				LogWarning(__FILE__, __LINE__, RTP_MODULE, "Fail to set rtp address reusable: %s.", GetSocketError());
			}

			err = setsockopt(sock,SOL_SOCKET,SO_RCVBUF,(const char*)&nRecvBufSize,sizeof(int));
			*sock_family = res->ai_family;
			err = bind(sock, res->ai_addr, res->ai_addrlen);
			if(err != 0)
			{
				LogWarning("Fail to bind rtp socket to (addr=%s port=%i) : %s.", addr,port, GetSocketError());
				CloseSocket(sock);
				sock = -1;
				continue;
			}
	#ifndef __hpux
			switch (res->ai_family)
			{
				case AF_INET6:
					{
						if (IN6_IS_ADDR_MULTICAST(&(((struct sockaddr_in6 *)res->ai_addr)->sin6_addr)))
						{
							struct ipv6_mreq mreq;
							mreq.ipv6mr_multiaddr = ((struct sockaddr_in6 *)res->ai_addr)->sin6_addr;
							mreq.ipv6mr_interface = 0;
							err = setsockopt(sock, IPPROTO_IPV6, IPV6_JOIN_GROUP, (SOCKET_OPTION_VALUE)&mreq, sizeof(mreq));
							if (err < 0)
							{
								LogWarning(__FILE__, __LINE__, RTP_MODULE, "Fail to join address group: %s.", GetSocketError());
								CloseSocket(sock);
								sock = -1;
								continue;
							}
							
							err = setsockopt(sock,SOL_SOCKET,SO_RCVBUF,(const char*)&nRecvBufSize,sizeof(int));
						}
						break;
					}
			  }
	#endif
			break;
		}
		freeaddrinfo(res0);
	}
	else
	{
		struct sockaddr_in saddr;

		saddr.sin_family = AF_INET;
		*sock_family = AF_INET;

		err = inet_aton(addr, &saddr.sin_addr);
		if (err < 0)
		{
			LogWarning(__FILE__, __LINE__, RTP_MODULE, "Error in socket address:%s.", GetSocketError());
			return err;
		}
		saddr.sin_port = htons((USHORT)port);

		sock = socket(PF_INET, SOCK_DGRAM, 0);
		
		if (sock < 0)
			return -1;
		

		err = setsockopt(sock,SOL_SOCKET,SO_RCVBUF,(const char*)&nRecvBufSize,sizeof(int));

		err = bind(sock, (struct sockaddr *) &saddr, sizeof(saddr));
		if (err != 0)
		{
			LogWarning(__FILE__, __LINE__, RTP_MODULE, "Fail to bind rtp socket to port %i: %s.", port, GetSocketError());
			CloseSocket(sock);
			return -1;
		}
	}
	if(sock >= 0)
	{

		SetNonBlockingSocket(sock);
	}
	return sock;
}

INT32 HwFaxSetRemoteAddr(int ch, const char *addr, INT32 port)
{
	if (ch < 0 || ch >= MAX_CHANNEL)
	{
		return -1;
	}

	INT32 err;
	struct addrinfo hints, *res0, *res;
	char num[8];
	struct _tagChannelInfo *pChInfo = (struct _tagChannelInfo *)&boardInfo.chInfo[ch];

	if (BoardInfo[0].nUseIPv6)
	{
		memset(&hints, 0, sizeof(hints));
		hints.ai_family		= PF_UNSPEC;
		hints.ai_socktype	= SOCK_DGRAM;
		snprintf(num, sizeof(num), "%d", port);
		err = getaddrinfo(addr, num, &hints, &res0);
		if(err)
		{
			LogWarning(__FILE__, __LINE__, RTP_MODULE, "Error in socket address: %s", gai_strerror(err));
			return -1;
		}
		err = 1;
		for(res = res0; res; res = res->ai_next)
		{
			/* set a destination address that has the same type as the local address */
			if(res->ai_family==pChInfo->stFaxInfo.sock_family )
			{
				memcpy(&pChInfo->stFaxInfo.rem_addr, res->ai_addr, res->ai_addrlen);
				pChInfo->stFaxInfo.rem_addrlen = res->ai_addrlen;
		  		err = 0;
		  		break;
			}
		}
		freeaddrinfo(res0);
		if(err)
		{
			LogWarning(__FILE__, __LINE__, RTP_MODULE, "Could not set destination for RTP socket to %s:%i.",addr,port);
			return -1;
		}
		
		if(err)
		{
			LogWarning(__FILE__, __LINE__, RTP_MODULE, "Could not set destination for RCTP socket to %s:%i.", addr, port + 1);
			return -1;
		}
	}
	else
	{
		struct sockaddr_in *prtprem_addr,*prtcprem_addr;
		prtprem_addr = &pChInfo->stFaxInfo.rem_addr;

		pChInfo->stFaxInfo.rem_addrlen = sizeof(struct sockaddr_in);
		prtprem_addr->sin_family = AF_INET;
		
		err = inet_aton(addr, &prtprem_addr->sin_addr);
		if (err < 0)
		{
			LogWarning(__FILE__, __LINE__, RTP_MODULE, "Error in socket address:%s.", GetSocketError());
			return err;
		}
		
		prtprem_addr->sin_port = htons((USHORT)port);
	}
	return 0;
}

BOOL   HwFAXStart(int nBCh, S905X_T38_ATTR stT38Attr)
{
	FIFOMSGITEM Item,item={0};
	BOOL bret;
	PHWDLL_BRDINFO pB = NULL;

	if (nBCh < 0) return FALSE;

	if (HwGetFaxFlag(nBCh))
	{
		LogMessage(__FILE__, __LINE__, SHN537_MODULE,"Ch %d Fax already Open.",nBCh);
		return -1;
	}
	
	//1、通知SYS启动传真
	pB = &BoardInfo[0];
	Item.Head.ucCommand = DLLCMD_S905X_FAXStart;
	Item.Head.wPara = nBCh;
	Item.Head.wDataLen = 0;
	bret = FIFO_LockedAppendMsg(&pB->csQ_DllToSys,
		pB->kernel_output.pQ_DllToSys,
		sizeof(FIFOMSGHEAD) + Item.Head.wDataLen,
		(unsigned char *)&Item);

	if (!bret)
	{
		LogMessage(__FILE__, __LINE__, SHN537_MODULE,"HwFAXStart FIFO_AppendMsg to SYS Failed ch %d ",nBCh);
		return FALSE;
	}

	//2、启动传真
	item.Head.ucCommand = HWRTPSTARTFAX;
	item.Head.wDataLen = sizeof(S905X_T38_ATTR);
	item.Head.wPara = nBCh;

	memcpy(item.Msg.ucN,&stT38Attr,sizeof(S905X_T38_ATTR));

	bret = FIFO_LockedAppendMsg(&BoardInfo[0].csQ_DllToSys,boardInfo.pQ_PCIToRTP,sizeof(FIFOMSGHEAD) + item.Head.wDataLen,(PUCHAR)&item);
	
	if (!bret)
	{
		LogMessage(__FILE__, __LINE__, SHN537_MODULE,"HwFAXStart FIFO_AppendMsg Failed to RTP ch %d",nBCh);
		return FALSE;
	}
	
	return TRUE;
}

BOOL HwFaxDispatchSysCmd(int nBCh,int nDataLen)
{
	FIFOMSGITEM Item,item = {0};
	BOOL bret;
	PHWDLL_BRDINFO pB = NULL;
	
	if (nBCh < 0) return FALSE;
	
	if (!HwGetFaxFlag(nBCh))
	{
		LogMessage(__FILE__, __LINE__, SHN537_MODULE,"Ch %d Fax Not Open in HwFaxDispatchSysCmd.",nBCh);
		return -1;
	}
	
	item.Head.ucCommand = HWRTPFAXDATA;
	item.Head.wDataLen = sizeof(int);
	item.Head.wPara = nBCh;

	item.Msg.dwN[0] =  nDataLen;
	bret = FIFO_LockedAppendMsg(&BoardInfo[0].csQ_DllToSys,boardInfo.pQ_PCIToRTP,sizeof(FIFOMSGHEAD) + item.Head.wDataLen,(PUCHAR)&item);
	
	if (!bret)
	{
		LogMessage(__FILE__, __LINE__, SHN537_MODULE,"HwFaxDispatchSysCmd FIFO_AppendMsg Failed ch %d",nBCh);
		return FALSE;
	}
	return TRUE;
}

BOOL HwFaxDispatchSysCmdHeadle(int nBCh,int nDataLen)//cejin
{
	if (nBCh < 0 || nBCh >= MAX_CHANNEL)
	{
		return FALSE;
	}

	static BOOL result;
	UINT32		channel = nBCh;
	
	struct _tagChannelInfo *pChInfo = (struct _tagChannelInfo *)&boardInfo.chInfo[channel];
	//	printf("ch %d HwFaxDispatchSysCmdHeadle %d.\n",nBCh,nDataLen);
	
	if (!pChInfo->stFaxInfo.bFax)
		return FALSE;
	
	pChInfo->stFaxInfo.nDataLen = nDataLen/2;
	//printf("HwFaxDispatchSysCmdHeadle %d.\n",pChInfo->stFaxInfo.nDataLen);
	return TRUE;
}

BOOL   HwFAXClose(int nBCh)
{
	FIFOMSGITEM Item,item = {0};
	BOOL bret;
	PHWDLL_BRDINFO pB = NULL;

	if (nBCh < 0) return FALSE;
	
	if (!HwGetFaxFlag(nBCh))
	{
		LogMessage(__FILE__, __LINE__, SHN537_MODULE,"Ch %d Fax Not Open.",nBCh);
		return -1;
	}
	//1、关闭传真
	item.Head.ucCommand = HWRTPCLOSEFAX;
	item.Head.wDataLen = 0;
	item.Head.wPara = nBCh;
	bret = FIFO_LockedAppendMsg(&BoardInfo[0].csQ_DllToSys,boardInfo.pQ_PCIToRTP,sizeof(FIFOMSGHEAD) + item.Head.wDataLen,(PUCHAR)&item);
	
	if (!bret)
	{
		LogMessage(__FILE__, __LINE__, SHN537_MODULE,"HwFAXClose FIFO_AppendMsg Failed ch %d",nBCh);
		return FALSE;
	}

	//2、通知sys关闭传真
	pB = &BoardInfo[0];
	Item.Head.ucCommand = DLLCMD_S905X_FaxClose;
	Item.Head.wPara = nBCh;
	Item.Head.wDataLen = 0;
	bret = FIFO_LockedAppendMsg(&pB->csQ_DllToSys,
		pB->kernel_output.pQ_DllToSys,
		sizeof(FIFOMSGHEAD) + Item.Head.wDataLen,
		(unsigned char *)&Item);

	if (!bret)
	{
		LogMessage(__FILE__, __LINE__, SHN537_MODULE,"HwFAXStart FIFO_AppendMsg to SYS Failed ch %d ",nBCh);
		return FALSE;
	}

	return TRUE;
}
static char chexidx[16] = {'0','1','2','3','4','5','6','7','8','9','A','B','C','D','E','F'};

void dmpa(const char* hdr, int nsize, const void* data)
{
    char szbuf[1024] = {0};
    int i = 0;
    int nidx = 0;
    char c;
    char* p = (char*)data;
    for (i = 0; i < nsize; i ++)
    {
        c = *p ++;
        szbuf[nidx ++] = chexidx[(c&0xf0) >> 4];
        szbuf[nidx ++] = chexidx[(c&0xf)];
    }
    
	LogMessage(__FILE__, __LINE__, SHN537_MODULE,"<%s> dmp size=%d, data={%s}", hdr,  nsize, szbuf);
}

void fax_report_func(int ch, int param, int valuelen, const void* value)
{
	static UINT32 dwTime = 0;
	static UINT32 dwdatalen=0; 
	struct _tagChannelInfo *pChInfo=NULL;
	UINT32 dwCurTime;

	if ((ch < 0 || ch >= MAX_CHANNEL) 
		|| value == NULL)
	{
		LogMessage(__FILE__, __LINE__, SHN537_MODULE,"fax_report_func param error.");
		return 0;
	}
	pChInfo = (struct _tagChannelInfo *)&boardInfo.chInfo[ch];

    if (param == rpPcmData)//pcm数据
    {
		
		if (pChInfo->stFaxInfo.bFax == FALSE)
		{
			LogMessage(__FILE__, __LINE__, SHN537_MODULE,"rpPcmData ch %d fax not open in fax_report_func.",ch);
			return;
		}
		
		WriteRTPData(ch, TYPE_PAYLOAD_PCMA, value, valuelen);
    }

    if (param == rpT38Data)//网络数据
    {
		socklen_t	 addrlen = sizeof (pChInfo->stFaxInfo.rem_addr);

		if (pChInfo->stFaxInfo.bFax == FALSE)
		{
			LogMessage(__FILE__, __LINE__, SHN537_MODULE,"rpT38Data ch %d fax not open in fax_report_func.",ch);
			return;
		}

		if (BoardInfo[0].nUseIPv6)
		{
			struct sockaddr_in6 *paddr_v6 = (struct sockaddr_in6 *)&pChInfo->stFaxInfo.rem_addr;
			sendto(pChInfo->stFaxInfo.socket, value, valuelen, 0,  (struct sockaddr*)paddr_v6, addrlen);
		}
		else
		{
			struct sockaddr_in *paddr_v4 = (struct sockaddr_in *)&pChInfo->stFaxInfo.rem_addr;
			sendto(pChInfo->stFaxInfo.socket, value, valuelen, 0,  (struct sockaddr*)paddr_v4, addrlen);
		}
    }
}

BOOL   HwFAXStartHandle(int nBCh, S905X_T38_ATTR stT38Attr)
{
	if (nBCh < 0 || nBCh >= MAX_CHANNEL)
	{
		return FALSE;
	}

	static BOOL result;
	UINT32		channel = nBCh;
	SynsSocket	sock;
	char        szRemoteIP[256];

	struct _tagChannelInfo *pChInfo = (struct _tagChannelInfo *)&boardInfo.chInfo[channel];

	if (pChInfo->stFaxInfo.bFax)
		return FALSE;

	if (pChInfo->nRun)
	{
		pChInfo->stFaxInfo.profile = RTPProfileClone(pChInfo->session->rcv.profile);
		pChInfo->stFaxInfo.pt = pChInfo->session->rcv.pt;
		RTPDestroySessionHandle(0,nBCh);

		if (pChInfo->stFaxInfo.pt != 8)//切换音频格式
		{
			FIFOMSGITEM fifoItem;
			PHWDLL_BRDINFO pB;
			pB = &BoardInfo[0];

			fifoItem.Head.ucCommand = DLLCMD_Deactive_RTP_Session;
			fifoItem.Head.wPara = nBCh;
			fifoItem.Head.wDataLen = 0;
			if (FIFO_LockedAppendMsg(&pB->csQ_DllToSys,
				pB->kernel_output.pQ_DllToSys,
				sizeof(FIFOMSGHEAD) + fifoItem.Head.wDataLen,
				(unsigned char *)&fifoItem))
			{
				
			}

			fifoItem.Head.ucCommand = DLLCMD_ACTIVE_RTP_SESSION;
			fifoItem.Head.wPara     = nBCh;
			fifoItem.Msg.dwN[0]     = 8;
			fifoItem.Msg.dwN[1] = 8;

			fifoItem.Msg.dwN[2] = 6000;
			fifoItem.Head.wDataLen  = sizeof(DWORD)*3 + 12;

			
			if (FIFO_LockedAppendMsg(&pB->csQ_DllToSys,
				pB->kernel_output.pQ_DllToSys,
				sizeof(FIFOMSGHEAD) + fifoItem.Head.wDataLen,
				(unsigned char *)&fifoItem))
			{
				
			}
			Sleep(50);
		}
	}
	
	memcpy(&pChInfo->stFaxInfo.stT38Attr,&stT38Attr,sizeof(S905X_T38_ATTR));

	//1、初始化传真模块
	//sfax_setparam(nBCh,spVersion,0,(void *)stT38Attr.uT38Version);
	//sfax_setparam(nBCh,spSpeed,0,(void *)stT38Attr.dwT38MaxBitRate);
	//sfax_setparam(nBCh,spTCF,0,(void *)stT38Attr.uT38FaxRateManagement);
	//sfax_setparam(nBCh,spUDPEC,0,(void *)stT38Attr.uT38FaxUdpEC);
	//sfax_setparam(nBCh,spECM,0,(void *)pChInfo->stFaxInfo.nT38EcmEnable);
	//sfax_init(nBCh,stT38Attr.uFaxDirection,fax_report_func);             //0:传真接收(2100) 1：传真发送(1100)

	//2、创建socket
	pChInfo->stFaxInfo.socket = HwFaxSocketCreate(BoardInfo[0].szlocalip,6002+nBCh*4,&pChInfo->stFaxInfo.sock_family);
	if (BoardInfo[0].nUseIPv6)
		inet_ntop(AF_INET6, &pChInfo->stFaxInfo.stT38Attr.dwRemoteFaxAddr.ip6,szRemoteIP,256);
	else
		inet_ntop(AF_INET, &pChInfo->stFaxInfo.stT38Attr.dwRemoteFaxAddr.ip4.addr,szRemoteIP,256);


	HwFaxSetRemoteAddr(nBCh,szRemoteIP,pChInfo->stFaxInfo.stT38Attr.nAddedRemoteFaxPort);

	LogMessage(__FILE__, __LINE__, SHN537_MODULE,"ch %d uFaxDirection:%d version:%d speed:%d tcf:%d udpec:%d ecm:%d faxremote：%s:%d",
		nBCh,
		stT38Attr.uFaxDirection,
		stT38Attr.uT38Version,
		stT38Attr.dwT38MaxBitRate,
		stT38Attr.uT38FaxRateManagement,
		stT38Attr.uT38FaxUdpEC,
		pChInfo->stFaxInfo.nT38EcmEnable,
		szRemoteIP,
		pChInfo->stFaxInfo.stT38Attr.nAddedRemoteFaxPort);

	//3、打开传真开关
	pChInfo->stFaxInfo.bFax = TRUE;
	pChInfo->stFaxInfo.nDataLen = 640;

	ResetFdset();

	LogMessage(__FILE__, __LINE__, SHN537_MODULE,"ch %d start fax.",channel);
	
	return TRUE;
}

BOOL   HwFAXCloseHandle(int nBCh)
{
	if (nBCh < 0 || nBCh >= MAX_CHANNEL)
	{
		return FALSE;
	}
	UINT32		channel = nBCh;
	struct _tagChannelInfo *pChInfo = (struct _tagChannelInfo *)&boardInfo.chInfo[channel];
	if (!pChInfo->stFaxInfo.bFax)
	{
		LogMessage(__FILE__, __LINE__, SHN537_MODULE,"HwFax not Open in HwFAXCloseHandle.\n");
		return FALSE;
	}

	//1、关闭传真开关
	pChInfo->stFaxInfo.bFax = FALSE;
	
	//2、关闭socket
	CloseSocket(pChInfo->stFaxInfo.socket);
	pChInfo->stFaxInfo.socket = -1;
	
	//3、释放传真模块
	//sfax_free(channel);

	ResetFdset();

	LogMessage(__FILE__, __LINE__, SHN537_MODULE,"ch %d fax close.\n",channel);

// 	fclose(vosfsnd);
// 	vosfsnd = NULL;
	return TRUE;
}

static short alaw_to_linear(unsigned char alaw)
{
    int i;
    int seg;
#define G711_ALAW_AMI_MASK          0x55
	
    alaw ^= G711_ALAW_AMI_MASK;
    i = ((alaw & 0x0F) << 4);
    seg = (((int) alaw & 0x70) >> 4);
    if (seg)
        i = (i + 0x108) << (seg - 1);
    else
        i += 8;
    return (short) ((alaw & 0x80)  ?  i  :  -i);
}

int g711a_decode(short amp[], const unsigned char g711_data[], int g711_bytes)
{
    int i;
    for (i = 0;  i < g711_bytes;  i++)
        amp[i] = alaw_to_linear(g711_data[i]);
    return g711_bytes;
}

#define ALAW_AMI_MASK       0x55
static int top_bit(unsigned int bits)
{
    int i;
    
    if (bits == 0)
        return -1;
    i = 0;
    if (bits & 0xFFFF0000)
    {
        bits &= 0xFFFF0000;
        i += 16;
    }
    if (bits & 0xFF00FF00)
    {
        bits &= 0xFF00FF00;
        i += 8;
    }
    if (bits & 0xF0F0F0F0)
    {
        bits &= 0xF0F0F0F0;
        i += 4;
    }
    if (bits & 0xCCCCCCCC)
    {
        bits &= 0xCCCCCCCC;
        i += 2;
    }
    if (bits & 0xAAAAAAAA)
    {
        bits &= 0xAAAAAAAA;
        i += 1;
    }
    return i;
}
uint8_t linear_to_alaw(int linear)
{
    int mask;
    int seg;
    
    if (linear >= 0)
    {
        /* Sign (bit 7) bit = 1 */
        mask = ALAW_AMI_MASK | 0x80;
    }
    else
    {
        /* Sign (bit 7) bit = 0 */
        mask = ALAW_AMI_MASK;
        linear = -linear - 1;
    }
	
    /* Convert the scaled magnitude to segment number. */
    seg = top_bit(linear | 0xFF) - 7;
    if (seg >= 8)
    {
        if (linear >= 0)
        {
            /* Out of range. Return maximum value. */
            return (uint8_t) (0x7F ^ mask);
        }
    }
    /* Combine the sign, segment, and quantization bits. */
    return (uint8_t) (((seg << 4) | ((linear >> ((seg)  ?  (seg + 3)  :  4)) & 0x0F)) ^ mask);
}

int g711a_encode(unsigned char g711_data[], const short amp[], int pcm_len)
{
    int i;
    for (i = 0;  i < pcm_len;  i++)
        g711_data[i] = linear_to_alaw(amp[i]);
    return pcm_len;
}

int HwGetFaxFlag(int nBCh)
{
	if (nBCh < 0 || nBCh >= MAX_CHANNEL)
	{
		return -1;
	}
	UINT32		channel = nBCh;
	struct _tagChannelInfo *pChInfo = (struct _tagChannelInfo *)&boardInfo.chInfo[channel];
	return pChInfo->stFaxInfo.bFax;
	return 0;
}
/* +++ end +++ 2018.8.25 */

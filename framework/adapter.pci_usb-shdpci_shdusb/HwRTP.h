#if !defined(HWRTP_H__A0AE2190_1232_11d7_A074_00E04C68629B__INCLUDED_)
#define HWRTP_H__A0AE2190_1232_11d7_A074_00E04C68629B__INCLUDED_

#include "platform/compat.h"
#include "mcmmn/mFIFO.h"
#include <errno.h>
#include <sys/types.h>
#include <pthread.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>
#include "synrtp.h"
#include "rtpsession.h"
#include "device.h"


#include<semaphore.h>
//#include <wchar.h>

#ifdef __linux
#include <stdint.h>
#endif

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#if defined(_XOPEN_SOURCE_EXTENDED) || !defined(__hpux)
#include <arpa/inet.h>
#endif

#include <sys/time.h>
#include <netdb.h>

#define TRUE    1
#define FALSE   0


#define MAX_CHANNEL             128		//ip线路状态暂定 128路可用，与ko一致
#define MAX_SEND_BUFFER			800			// 通道发送数据缓冲区.最大值为 30ms G711数据
#define MSGSIZE				    5120

typedef __int64_t			    INT64;

#define SHN537_MODULE "HwRtp"
#define MAX_VOICE_LENGTH	96
#define	RTP_SIGNAL_TELPH	"telephone-event"
#define	RTP_SIGNAL_NETERR	"network_error"
#define	RTP_SIGNAL_TSJUMP	"timestamp_jump"

#define TYPE_PAYLOAD_PCMA	8
#define TYPE_PAYLOAD_PCMU	0
#define TYPE_PAYLOAD_G729	18
#define TYPE_PAYLOAD_GSM	3
#define TYPE_PAYLOAD_ILBC	33		
#define HWDTMFCOUNT 1024

/* +++ start +++ add by jince problem: 	OS-12487 D型FAX */
#include "HwFax.h"
typedef struct _tagstFaxInfo
{
	BOOL                bFax;
	int                 socket;
	INT32               sock_family;
	INT32				rem_addrlen;
	int                 nT38EcmEnable;
    struct sockaddr_storage rem_addr;
	S905X_T38_ATTR      stT38Attr;
	RtpProfile	        *profile;
	UINT32				pt;
	int                 nDataLen;
}_tagstFaxInfo;
/* +++ end +++ 2018.8.25 */

// ChanncelInfo结构
typedef struct _tagChannelInfo 
{
	RtpSession *session;
	int         nattype;
	
	UINT64 	startRecvTime;
	UINT64 	periodRecvTime;
	UINT64	numOfPeriod;
	INT32	currLen;
	UINT64	periodSendTime;
	CHAR	sendBuffer[MAX_SEND_BUFFER];			// TODO:use one buffer /240 channel
	INT32	nRun;		//判断session是否跑起来 added by xudong for BIP-24
	_tagstFaxInfo stFaxInfo;// add by jince for OS-12487 D型FAX 2018.8.25 
	BOOL	bRtpTimeOut;
	UINT64  untsendTimenew;
	UINT64  untsendTimeold;
	UINT64  untsysfirstsendtime;
	UINT64  untthdfirstsendtime;
	int     nCount;            //统计的数据包个数
	int     nCompensatoryCount;//补偿的数据包个数
	CHAR    szdt[HWDTMFCOUNT];
	int     nPosIN;
	int     nPosOut;
	int     nTxDtStep;
	ULONG  dwStepStartTime1;
	ULONG  dwStepStartTime2;
    INT32	n2833Send_ts;
	int     brtpfirst;
}ChannelInfo;

struct _tagBufferInfo
{
	struct _FIFOQUEUE *codecOutBuffer;		// 0 - 119通道接收缓冲区 (Codec-->SHN537)
	struct _FIFOQUEUE *codecInBuffer1;		// 0 -59通道发送缓冲区 (SHN537-->Codec)
}BufferInfo;

struct _tagSIPConfig
{
	SynsSocket	sipListenSocket;			// SIP侦听端口
	UINT16		rtpMiniPort;				// RTP最小端口
	UINT16		rtpMaxPort;					// RTP最大端口
	UINT16		rtpCurrPort;				// RTP当前使用端口
}SIPConfig;

struct _tagBoardInfo
{
	struct _tagBufferInfo	bufferInfo;
	PFIFOQUEUE				recvBuffer;		// 用来存放从消息DSP中获取消息包时的临时接收缓冲区
	// 接收缓冲区的数据格式为:|4字节消息长度|MSGSIZE长度的数据|
	struct _tagChannelInfo	chInfo[MAX_CHANNEL];
	INT32					nG711A;
	INT32					nG711U;
	INT32					nG729A;
	INT32					nGSM;
	UCHAR					ucLogLevel;		//0不输出 1错误 2警告 3普通信息 4调试信息
	UCHAR					ucLogType;		//MASK 0x01 printf 0x02传回M537写日志 0x04传到调试工具写日志                
	PFIFOQUEUE              pQ_PCIToRTP;
	INT32					nOmitABCD;
//	SynsMutex				FaxRTPmutex;    //传真回调和RTP线程管道使用互斥量
};

struct _tagBoardInfo boardInfo;	

inline void WriteLog(UCHAR ucLogLevel,char* chr,...);

int    HwInitRTP();

int    HwUnInitRTP();

void   HwSend2833DT(int nBId, int nBCh, char ndt);

int    HwCheckRTPTimeOut(int nBid,int nBCh);

int HwSetRTPTimeout(int nTimeout);

int    HwResetRTPTime(int nBid,int nBCh);

int	   HwSetDSCP(int nDSCP);

void   HwSetEncrypt(int nBId,int nBCh, UCHAR enc_flag, UCHAR enc11_value);

void   HwSetSRTP(int nBId, int nBCh, int suite, char *key_send, int key_send_len,
		unsigned int ssrc_send, char *key_recv, int key_recv_len, int srtp_flag);

#endif
#pragma once
#include "platform/compat.h"

#include <netinet/in.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <sys/stat.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <error.h>
#include <arpa/inet.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <syslog.h>
#include "../adapter-octvoc/octvoc_source/Common.h"

#define MAX_ETH  7

#define IOC_SET_START_PORT 0x89E1
#define IOC_GET_START_PORT 0x89E2
#define IOC_SET_PORTS 0x89E3
#define IOC_Get_PORTS 0x89E4
#define IOC_SET_ENABLE 0x89E5
#define IOC_SET_FWD_ENV 0x89E6
#define IOC_GET_FWD_ENV 0x89E7
#define IOC_LOCAL_CATCH 0x89E8
#define IOC_SET_RTP_AUTO_DETECT_ADDR 0x89E9
#define IOC_SET_UDPCHECKSUM 0x89EA

#define IOC_SET_RTP_CATCH_PORT 0X89ED//设置一个能够抓取到RTP包的端口号，没有设置默认抓取全部端口
#define IOC_SET_FORWARD 0x89EF //设置某个通道的向外转发功能
#define IOC_SET_SRTP 0x89F0 //设置某个通道的srtp功能

#define IOC_SET_SIPLOCALPORT 0x89F1

#if !defined(MARVELL_LINUX) || defined(MARVELL_A9_LINUX)
#define MAX_PORTS (SGW_IP_CH_NUM*4)
#else
#define MAX_PORTS (SGW_IP_CH_NUM*2*4)
#endif

struct addr_port{	
	unsigned short port1;	
	unsigned short port2;	
	unsigned short portR;
	unsigned int ip_addrR;	
	unsigned int ip_addr;
	unsigned int num;
};


//inet_addr("ip");
struct local_remote_info{
	unsigned short remote_port;	
	unsigned short local_port;
	unsigned short fwd_port;
	
	unsigned int fwd_ip;  //要通过谁来转发？那转发的目的地呢？这里没有明说，是查询对端相应结构得到的！
	unsigned int fwd_num;	//转发的网卡
	unsigned int local_ip; //rtp包的目的地址
	unsigned int local_num;	//rtp包目的网卡
	unsigned int remote_ip; //rtp包的源地址

	unsigned char fwd_ip_v6[16];
	unsigned char local_ip_v6[16]; 
	unsigned char remote_ip_v6[16]; 

	bool  bIsIPV6;
	
	unsigned int nDscp;	//RTP QOS设置的值
};


struct local_start_port{
	unsigned short port;
	unsigned short num;
	unsigned int ip;
	unsigned int enable;
};

struct ioc_set_env{
	uint8_t fill_in[3];
	uint16_t send_port;
};


struct ioc_set_ports{
	uint8_t work_flag;	
	uint16_t index;
	uint16_t self_port;
	uint16_t remote_port;
	uint16_t fwd_port;
	uint16_t ucc_num;
	uint16_t fwd_ucc_num;
	uint32_t fwd_ip;
	uint32_t self_ip;
	uint32_t remote_ip;
	uint32_t count;
	uint8_t  enc_flag;	//0:不加密 1:vos1.1 rtp加密 2:vos1.1 解密 3：表示3064
	uint8_t  enc11_value; //for vos1.1 rtp加密
	uint8_t fwd_ip_v6[16];
	uint8_t self_ip_v6[16];
	uint8_t remote_ip_v6[16]; 
	uint8_t bIsIPV6;
	uint8_t nFwdMode;	//RTP转发模式：0：双网口之间转发 1：单网口双远端转发A侧 2：单网口双远端转发B侧
	uint16_t nDscp;	//RTP QOS设置的值
	struct rtp_tx_buf_t *tx_buf;
};



struct ioc_start_port{
	int ucc_num;
	unsigned short port;
	uint16_t nVlanID;
};

struct ioc_set_forward{
	uint16_t index;
	uint8_t RemoteMac[6];
	uint8_t	LocalEth;
	uint32_t RemoteIP;
	uint16_t RemotePortIn;
	uint16_t RemotePortOut;
	uint32_t LocalIP;
	uint16_t LocalPortIn;
	uint16_t LocalPortOut;
	uint8_t ForwardFlag;
};


#define SAL_SRTP_KEY_SIZE 128

#define	MS_AES_128_SHA1_80 1
#define MS_AES_128_SHA1_32 2
#define MS_AES_256_SHA1_80 3
#define MS_AES_256_SHA1_32 4

struct ioc_set_srtp{
	uint16_t index;						//对应的index，即端口对象
	uint16_t suite;                    //编解码算法
	char key_send[SAL_SRTP_KEY_SIZE]; //base64解码后的key send
	uint16_t key_send_len;
	uint32_t ssrc_send;				//发送srtp流的ssr，可以从上层获取吧？
	char key_recv[SAL_SRTP_KEY_SIZE];//base64解码后的key recv
	uint16_t key_recv_len;
	uint8_t srtp_flag;              //0：关闭srtp加密，释放资源 1：开启srtp加密，申请资源
};


struct s_eth_IP_map{
				unsigned short num;
				unsigned int ip;
				unsigned char ip_v6[16];
}; 


extern unsigned long ulOctIP[MAX_OCT_NUM];     //oct ip

typedef struct _CRtpFwd
{
	int nCh;   
	
	unsigned long ulRemoteIP; //远端的ip
	unsigned char ulRemoteIP_v6[16]; //远端的ip
	unsigned short usPort;  //oct port eth0 1 2 port都是一样的
	unsigned short usRemotePort;//远端的端口

	int sock2;      //eth2 的sock
	int sock1;      //eth0 或 1的sock

	struct local_remote_info info_local;
	struct local_remote_info info_remote;
	struct local_remote_info info_fax_local;
	struct local_remote_info info_fax_remote;
	struct local_remote_info info_rtcp_local;
	struct local_remote_info info_rtcp_remote;
}CRtpFwd,*PCRtpFwd;


int init_sock(unsigned int ip, unsigned short port);
int init_sock_v6(unsigned char * ipv6, unsigned short port);
int init_eth();

int set_start_port(unsigned short start_port, char *ip_str);

unsigned short get_start_port(unsigned int ip);

int bind_addr_port(struct local_remote_info *info, uint8_t enc_flag, uint8_t enc11_value);

void cancel_bind(char *ip_str);

bool CheckTel2Tel(int octid, int nCh, unsigned long ulRemoteIP, int nIPId);

bool CheckTel2Tel_v6(int octid, int nCh, char * ulRemoteIP, int nIPId);

bool BuildBind_Remote(int octid, int remoteoctid, int nCh, unsigned long ulRemoteIP, unsigned short usRemotePort, unsigned char enc_flag, unsigned char enc11_value, int nIPId);

bool BuildBind_Remote_v6(int octid,  int remoteoctid, int nCh, char * ulRemoteIP, unsigned short usRemotePort, unsigned char enc_flag, unsigned char enc11_value, int nIPId);

bool BuildBind_Local(int octid, int nCh, unsigned long ulForwardIP, unsigned short usForwardPort, unsigned char enc_flag, unsigned char enc11_value, int nIPId);

bool BuildBind_Local_v6(int octid, int nCh, unsigned long ulForwardIP, unsigned short usForwardPort, unsigned char enc_flag, unsigned char enc11_value, int nIPId);
//建立监听绑定关系
bool BuildBind_Recorder(int octid, unsigned long ulRemoteIP, unsigned short usRemotePort, int nIPId);
void BreakBind_Recorder();

bool InitFwdArr(int nBId,char* strConfigFile);

bool SetConfigBoardIP(char* strConfigFile);

bool Init_RTP_Auto_Detect_Addr();
bool Init_RTP_Cal_UdpCheckSum();
bool Init_SIP_SetLocalPort();
//for config
#define MAX_LINE_LENGTH 500
#define SECTION_START_FLAG          0x5B
#define SECTION_END_FLAG          0x5D
#define COMMENT_FLAG                  0x3b
#define KEY_FLAG                 0x3D

struct cfgline
{
    int  nType;
    char *pcName;
    char *pcValue;
    char *pcComment;
	
    struct cfgline *next;
};

typedef struct cfgline linenode;
typedef linenode *linelink;

int modifyKey(const char *secName, const char *keyName, const char *newValue, const linelink head);

linelink locateKey(const linelink head, const char *secName, const char *keyName);

linelink locateSection(const linelink head, const char *secName);

linelink fInitCfg(char *pcFileName);

int strAnalyse(char *pcName, char *pcValue, char *pcComment, const char *pcSource, int maxlength);

int  fReadLine(FILE *fp, char *buffer);

int strSplitComment(char *pcNComment, char *pcComment, const char *pcSource, int maxlength);

int addKey(const char *secName, const char *keyName, const char *keyValue, const linelink head);

linelink addSection(const linelink head, const char *secName);

int  strTrimSpace(char *pcResult, const char *pcSource, int maxlength);

int strGetSection(char *pcResult, const char *pcSource, int maxlength);

int strGetKeyAndValue(char *pcKey, char *pcValue, const char *pcSource, int maxlength);

void fCloseCfg(linelink head);

bool WritePrivateProfileString(char *lpAppName,    // pointer to section name
                               char *lpKeyName,  // pointer to key name
                               char *lpString,   // pointer to string to add
                               linelink lpFileName  // pointer to initialization filename
                              );

void fWriteCfg(char *filename, linelink head);

void BreakBind(int octid, int nCh);

int GetRtpCount(int octid, int nCh,int nIPId);

int SetSrtpFlag(int ch, int suite, char *key_send, int key_send_len, unsigned int ssrc_send, char *key_recv, int key_recv_len, int srtp_flag);

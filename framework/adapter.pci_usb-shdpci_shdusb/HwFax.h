#if !defined(HWDLL_H__FAX_A0AE2190_1232_11d7_A074_00E04C68629B__INCLUDED_)
#define HWDLL_H__FAX_A0AE2190_1232_11d7_A074_00E04C68629B__INCLUDED_
#ifdef S905X_LINUX
#include "synfax.h"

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



#pragma pack(1)
union s905x_ip_addr {
	struct in6_addr ip6;
	struct {
		unsigned int pad[3];
		unsigned int addr;
	} ip4;
};
//T38属性配置

typedef struct _S905X_T38_ATTRIBUTE
{
	unsigned char		uT38FaxRateManagement;	//训练方式
	unsigned char		uT38FaxUdpEC;			//纠错模式
	unsigned int		dwT38MaxBitRate;        //传真速率
	unsigned char		uT38Version;			//T38版本
	unsigned int		wUDPBufferSizeMax;   	//UDP缓存区最大值	
	unsigned int		wUDPDatagramSizeMax;    //UDP数据报文最大值
	unsigned char		uFacConvOpt;			//译码模式
	signed   int		nAddedRemoteFaxPort;	//远端增加的传真端口
	unsigned char		uRemoteFaxAddrVer;		// 会话远端Fax地址版本
	union s905x_ip_addr	dwRemoteFaxAddr;	    //会话远端Fax地址   /// // 为兼容IPv6修改为union结构进行地址传递
	unsigned char       uFaxDirection;                //0:传真接收方 1：传真发送方
}S905X_T38_ATTR, *PS905X_T38_ATTR;

//传真属性配置
typedef struct _LOGIC_FAX_ATTRIBUTE
{
	unsigned char 		uFaxMode;			//传真模式
}S905X_FAX_ATTR, *PS905X_FAX_ATTR;

#define FAXRECBUFSZ 4096


extern BOOL   HwFAXStart(int nBCh, S905X_T38_ATTR pT38Attr);
extern BOOL   HwFAXClose(int nBCh);
extern BOOL HwFaxDispatchSysCmd(int nBCh,int nDataLen);
#pragma pack()
#endif

#endif
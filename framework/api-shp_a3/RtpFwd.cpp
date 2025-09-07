#include "shssm.h"
#include "RtpFwd.h"
#include "SipExport.h"

extern void WINAPI SsmGetHardwareMessage(unsigned short *message);
CRtpFwd g_RtpFwdArr[MAX_OCT_NUM][SGW_IP_CH_NUM];
unsigned short g_usVlanID[MAX_ETH] = {0}; //1-4094
unsigned short g_usConnectWay[MAX_ETH] = {1,1,1,1,1,1,1}; //接口类型 0:DHCP 1:静态 2:pppoe
int	g_nEnableVlanEth1 = 0;

char g_szPPPIp1[50];
char g_szPPPIp2[50];

unsigned long ulOctIP[MAX_OCT_NUM];  //oct的ip
static struct s_eth_IP_map eth_IP_map[MAX_ETH];

struct local_remote_info info_recorder_local;
struct local_remote_info info_recorder_remote;

void write_syslog(int logleve, char *str)
{
	printf("A3 write_syslog %s\n", str);
	syslog(0xE, str); //LOG_INFO|LOG_USER
	if(logleve <= Cfg.SipCfg.dwSipDebugLevel)
		syslog(logleve,str);
}

#define IOC_GET_POSNUM 1004
int GetPosNum(const char *file)
{
	int fd;
	unsigned short rtn;
	rtn = 0;
	if ((fd = open(file, O_RDONLY)) < 0)
		return -1;
	ioctl(fd, IOC_GET_POSNUM, &rtn);
	close(fd);

	return rtn;
}

int init_sock(unsigned int ip, unsigned short port)
{
	sockaddr_in sockAddr;
	int optval,x;
	int sock;
	sockAddr.sin_family = AF_INET;
	sockAddr.sin_addr.s_addr  = ip;
#ifndef MARVELL_LINUX
	sockAddr.sin_port = port;
#else
	sockAddr.sin_port = htons(port);
#endif
	sock = socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
	bind(sock,(struct sockaddr*)&sockAddr,sizeof(sockAddr));
	
	x = fcntl(sock,F_GETFL,0);  
	fcntl(sock,F_SETFL,x | O_NONBLOCK);
	
	optval = 1;
	setsockopt(sock,SOL_SOCKET, SO_NO_CHECK, &optval,sizeof(optval));
	
	return sock;
	
}

int init_sock_v6(unsigned char * ipv6, unsigned short port)
{
	sockaddr_in6 sockAddr;
	int optval,x;
	int sock;
	sockAddr.sin6_family = AF_INET6;
	memcpy(&(sockAddr.sin6_addr.s6_addr), ipv6, 16);
	char *p = (char *)&(sockAddr.sin6_addr.s6_addr);
	//printf("init_sock_v6 %.2x %.2x %.2x %.2x\n", *(p+12),*(p+13),*(p+14),*(p+15));
#ifndef MARVELL_LINUX
	sockAddr.sin6_port = port;
#else
	sockAddr.sin6_port = htons(port);
#endif
	sock = socket(AF_INET6,SOCK_DGRAM,IPPROTO_UDP);

	int on = 1;

	if (setsockopt(sock, IPPROTO_IPV6, IPV6_V6ONLY, &on, sizeof(on)) < 0)
	{
		printf("SipStack: setsockopt error socket IPV6_V6ONLY %d\n", errno);
	}

	if (bind(sock,(struct sockaddr*)&sockAddr,sizeof(sockAddr)) < 0)
	{
		printf("SipStack: setsockopt error socket bind %d\n", errno);
	}

	x = fcntl(sock,F_GETFL,0);  
	fcntl(sock,F_SETFL,x | O_NONBLOCK);
	
	optval = 1;
	setsockopt(sock,SOL_SOCKET, SO_NO_CHECK, &optval,sizeof(optval));
	
	return sock;
	
}

int init_eth()
{
/*
	int sock;
	int i;
	struct sockaddr_in *sock_addr;
	struct ifreq ifr;	
	char name[8];
	
	sock = socket(AF_INET,SOCK_DGRAM,0);
	if(sock == -1){
		printf("socket error!\n");
		return -1;	
	}
	
	for(i=0;i<3;i++){
			sprintf(name,"eth%d",i);
			strcpy(ifr.ifr_name,name);
			ioctl(sock,SIOCGIFADDR,&ifr);
			usleep(2000);
			sock_addr = (struct sockaddr_in *)&(ifr.ifr_addr);
			
			eth_IP_map[i].num = i;
			eth_IP_map[i].ip = sock_addr->sin_addr.s_addr;
			
			usleep(2000);	
	}
	close(sock);
*/
	int i;
	char szEthIP[50] = {0};
	char IPAddr[50] = "";
	unsigned long ulEthIP[MAX_ETH];
	unsigned char ulEthIP_v6[MAX_ETH][16];
	struct in6_addr ipaddr_v6; // IPv6地址结构体

	int nConnectWay = GetPrivateProfileInt("NetConfig", "NetMode1", 1, "SMGConfig.ini");
	if (nConnectWay == 2)   //PPPoE
		GetPrivateProfileString("NetConfig","ppp0_ipaddr1","192.168.1.101",szEthIP,50 - 1,"SMGConfig.ini");
	else
		GetPrivateProfileString("NetConfig","IpAddr1","192.168.1.101",szEthIP,50 - 1,"SMGConfig.ini");
	ulEthIP[0] = inet_addr(szEthIP);
	g_usConnectWay[0] = nConnectWay;
	
	nConnectWay = GetPrivateProfileInt("NetConfig", "NetMode2", 1, "SMGConfig.ini");
	if (nConnectWay == 2)   //PPPoE
		GetPrivateProfileString("NetConfig","ppp0_ipaddr2","192.168.0.101",szEthIP,50 - 1,"SMGConfig.ini");
	else
		GetPrivateProfileString("NetConfig","IpAddr2","192.168.0.101",szEthIP,50 - 1,"SMGConfig.ini");
	ulEthIP[1] = inet_addr(szEthIP);
	g_usConnectWay[1] = nConnectWay;

	GetPrivateProfileString("NetConfig","IpAddr4","192.168.3.101",szEthIP,50 - 1,"SMGConfig.ini");
	ulEthIP[3] = inet_addr(szEthIP);
	GetPrivateProfileString("NetConfig","IpAddr5","192.168.4.101",szEthIP,50 - 1,"SMGConfig.ini");
	ulEthIP[4] = inet_addr(szEthIP);
	GetPrivateProfileString("NetConfig","IpAddr6","192.168.5.101",szEthIP,50 - 1,"SMGConfig.ini");
	ulEthIP[5] = inet_addr(szEthIP);
	GetPrivateProfileString("NetConfig","IpAddr7","192.168.6.101",szEthIP,50 - 1,"SMGConfig.ini");
	ulEthIP[6] = inet_addr(szEthIP);
	
	unsigned short message[4];
	SsmGetHardwareMessage(message);
	if (message[0] == 0xff41)
	{
		g_usVlanID[3] = 400;
		g_usVlanID[4] = 300;
		g_usVlanID[5] = 200;
		g_usVlanID[6] = 100;
		g_nEnableVlanEth1 = 1;
	}
	else
	{
		g_usVlanID[3] = GetPrivateProfileInt("NetConfig", "VlanID1", 0, "SMGConfig.ini");
		g_usVlanID[4] = GetPrivateProfileInt("NetConfig", "VlanID2", 0, "SMGConfig.ini");
		g_usVlanID[5] = GetPrivateProfileInt("NetConfig", "VlanID3", 0, "SMGConfig.ini");
		g_usVlanID[6] = GetPrivateProfileInt("NetConfig", "VlanID4", 0, "SMGConfig.ini");
		g_nEnableVlanEth1 = GetPrivateProfileInt("NetConfig", "EnableVlanEth1", 0, "SMGConfig.ini");
	}

	//将ipv6 字符串地址转换成 unsigned char 数组保存
	GetPrivateProfileString("NetConfig", "IpAddr1_v6", "::", szEthIP, 256, "SMGConfig.ini");
	inet_pton(AF_INET6, szEthIP, (void *)&ipaddr_v6);
	memcpy(ulEthIP_v6[0], (unsigned char *)&(ipaddr_v6.s6_addr), 16);

	GetPrivateProfileString("NetConfig", "IpAddr2_v6", "::", szEthIP, 256, "SMGConfig.ini");
	inet_pton(AF_INET6, szEthIP, (void *)&ipaddr_v6);
	memcpy(ulEthIP_v6[1], (unsigned char *)&(ipaddr_v6.s6_addr), 16);

#if defined(SMG3064_MO) || defined(SBO2000_MO)
#if defined(SMG3064_FR)|| defined(SMG3064_MO) || defined(SBO2000_FR) || defined(SBO2000_MO)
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
		break;
	}
	strcpy(szEthIP, IPAddr);
#endif	
	ulEthIP[2] = inet_addr(szEthIP);
#else
	ulEthIP[2] = inet_addr("169.254.0.2");
	inet_pton(AF_INET6, "1234:5678:90ab::ffff", (void *)&ipaddr_v6);
	memcpy(ulEthIP_v6[2], (unsigned char *)&(ipaddr_v6.s6_addr), 16);
#endif // SMG3064_MO

	for(i = 0;i < MAX_ETH;i ++)
	{
		eth_IP_map[i].num = i;
		eth_IP_map[i].ip = ulEthIP[i];
		memcpy(eth_IP_map[i].ip_v6, ulEthIP_v6[i], 16);
	}

	//vlan下PPPOE的要怎么支持后面再处理
	/*
	printf(">>>>>>>>>>>>>>>>>>>>>>g_szPPPIp1 = %s \t,g_szPPPIp2=%s\n",g_szPPPIp1,g_szPPPIp2);
	if(strlen(g_szPPPIp1) > 0)
	{
		eth_IP_map[i].num = 0;
		eth_IP_map[i].ip = inet_addr(g_szPPPIp1);
		i++;
	}
	if(strlen(g_szPPPIp2) > 0)
	{
		eth_IP_map[i].num = 1;
		eth_IP_map[i].ip = inet_addr(g_szPPPIp2);
		i++;
	}
	*/
	return 0;
}


int set_start_port(unsigned short start_port, unsigned int ip)
{
	int i,ucc_num;

	for(i=0;i<MAX_ETH;i++){
		if(ip == eth_IP_map[i].ip){
			ucc_num = eth_IP_map[i].num;
			break;
		}
	}
	if(i == MAX_ETH)
		return -1;

	int fd = open("/dev/net_dev",O_RDONLY);		
	if(fd < 0){
		printf("open dev errro: %d, line %d\n", errno, __LINE__);	
		return -1;
	}
	struct ioc_start_port s_start_port;
	s_start_port.ucc_num = ucc_num;
	s_start_port.port = start_port;
	s_start_port.nVlanID = g_usVlanID[ucc_num];
	ioctl(fd,IOC_SET_START_PORT,&s_start_port);
	close(fd);
	return 0;
}


unsigned short get_start_port(unsigned int ip)
{
	int i,ucc_num;

	for(i=0;i<MAX_ETH;i++){
		if(ip == eth_IP_map[i].ip){
			ucc_num = eth_IP_map[i].num;
			break;
		}
	}
	if(i == MAX_ETH)
		return 0;

	int fd = open("/dev/net_dev",O_RDONLY);		
	if(fd < 0){
		printf("open dev errro: %d, line %d\n", errno, __LINE__);	
		return 0;
	}
	struct ioc_start_port s_start_port;
	s_start_port.ucc_num = ucc_num;
	s_start_port.port = 0;
	ioctl(fd,IOC_GET_START_PORT,&s_start_port);
	close(fd);
	return s_start_port.port;
}



int get_eth_from_IP(unsigned int ip)
{
	int i,ucc_num;

	for(i=0;i<MAX_ETH;i++){
		if(ip == eth_IP_map[i].ip){
				ucc_num = eth_IP_map[i].num;
				break;
		}
	}
	if(i == MAX_ETH)
		return -1;
	else
		return ucc_num;
		
}



int break_bind_addr_port(struct local_remote_info *info)
{
	
	unsigned short start_port = get_start_port(info->local_ip);
	if(info->local_num < 0)
		info->local_num = get_eth_from_IP(info->local_ip);
	struct ioc_set_ports s_set_ports;
	if(info->local_num == -1)
		return -1;
		
	s_set_ports.index = (info->local_port - start_port);
	s_set_ports.ucc_num = info->local_num;
	s_set_ports.work_flag =0;
	s_set_ports.count = 0;
	
	int fd = open("/dev/net_dev",O_RDONLY);		
	if(fd < 0){
		printf("open dev errro: %d, line %d\n", errno, __LINE__);	
		return -1;
	}
	ioctl(fd,IOC_SET_ENABLE,&s_set_ports);
	close(fd);
	return 0;
}


int check_bind(struct local_remote_info *info)
{
	unsigned short start_port = get_start_port(info->local_ip);
	if(info->local_num < 0)
		info->local_num = get_eth_from_IP(info->local_ip);
	struct ioc_set_ports s_get_ports;
	if(info->local_num == -1)
		return -1;
		
	s_get_ports.index = (info->local_port - start_port);
	s_get_ports.ucc_num = info->local_num;
	s_get_ports.work_flag = 2;
	
	int fd = open("/dev/net_dev",O_RDONLY); 	
	if(fd < 0){
		printf("open dev errro: %d, line %d\n", errno, __LINE__);	
		return -1;
	}
	ioctl(fd,IOC_Get_PORTS,&s_get_ports);
	close(fd);
	//printf("########## A3 ########### s_get_ports.ucc_num %d, s_get_ports.work_flag %d\n", s_get_ports.ucc_num, s_get_ports.work_flag);
	return s_get_ports.work_flag;
	
}

unsigned int get_rtp_count(struct local_remote_info *info)
{
	unsigned short start_port = get_start_port(info->local_ip);
	if(info->local_num < 0)
		info->local_num = get_eth_from_IP(info->local_ip);
	struct ioc_set_ports s_get_ports;
	if(info->local_num == -1)
		return 0;
		
	s_get_ports.index = (info->local_port - start_port);
	s_get_ports.ucc_num = info->local_num;
	s_get_ports.count = 0;
	
	int fd = open("/dev/net_dev",O_RDONLY); 	
	if(fd < 0){
		printf("open dev errro: %d, line %d\n", errno, __LINE__);	
		return 0;
	}
	ioctl(fd,IOC_Get_PORTS,&s_get_ports);
	close(fd);
	
	return s_get_ports.count;
	
}


void BreakBind(int octid,int nCh)
{
	OCT_ASSERT( (nCh >= 0) && (nCh < SGW_IP_CH_NUM) );
	PCRtpFwd pRtpFwd = &g_RtpFwdArr[octid][nCh];
	char szSyslog[256];
	
	break_bind_addr_port(&pRtpFwd->info_local);

	break_bind_addr_port(&pRtpFwd->info_remote);

	if(check_bind(&pRtpFwd->info_local) == 1){
		break_bind_addr_port(&pRtpFwd->info_local);
		CbSipLogEx(ERR, "chid=%04d BreakBind local flag is 1,try again\n",nCh);	
		//printf("ch %d BreakBind local flag is 1,try again\n",nCh);
	}
	if(check_bind(&pRtpFwd->info_remote) == 1){
		break_bind_addr_port(&pRtpFwd->info_remote);
		CbSipLogEx(ERR, "chid=%04d BreakBind remote flag is 1,try again\n",nCh);	
		//printf("ch %d BreakBind remote flag is 1,try again\n",nCh);
	}
	CbSipLogEx(INFO1,"chid=%04d BreakBind success! \n",nCh);
	//printf("ch %d BreakBind success! \n",nCh);

#if 0
	break_bind_addr_port(&pRtpFwd->info_fax_local);

	break_bind_addr_port(&pRtpFwd->info_fax_remote);

	if(check_bind(&pRtpFwd->info_fax_local) == 1){
		break_bind_addr_port(&pRtpFwd->info_fax_local);
		sprintf(szSyslog,"ch %d BreakBind fax local flag is 1,try again\n",nCh);
		write_syslog(6,szSyslog);
		//printf("ch %d BreakBind fax local flag is 1,try again\n",nCh);
	}
	if(check_bind(&pRtpFwd->info_fax_remote) == 1){
		break_bind_addr_port(&pRtpFwd->info_fax_remote);
		sprintf(szSyslog,"ch %d BreakBind fax remote flag is 1,try again\n",nCh);
		write_syslog(6,szSyslog);
		//printf("ch %d BreakBind fax remote flag is 1,try again\n",nCh);
	}
	sprintf(szSyslog,"ch %d BreakFaxBind success! \n",nCh);
	write_syslog(6,szSyslog);
	//printf("ch %d BreakFaxBind success! \n",nCh);
#endif

#if 1	//for rtcp
	break_bind_addr_port(&pRtpFwd->info_rtcp_local);

	break_bind_addr_port(&pRtpFwd->info_rtcp_remote);

	if(check_bind(&pRtpFwd->info_rtcp_local) == 1){
		break_bind_addr_port(&pRtpFwd->info_rtcp_local);
		CbSipLogEx(ERR,"chid=%04d BreakBind rtcp local flag is 1,try again\n",nCh);
		//printf("ch %d BreakBind fax local flag is 1,try again\n",nCh);
	}
	if(check_bind(&pRtpFwd->info_rtcp_remote) == 1){
		break_bind_addr_port(&pRtpFwd->info_rtcp_remote);
		CbSipLogEx(ERR,"chid=%04d BreakBind rtcp remote flag is 1,try again\n",nCh);
		//printf("ch %d BreakBind fax remote flag is 1,try again\n",nCh);
	}
	CbSipLogEx(INFO1,"chid=%04d BreakrtcpBind success! \n",nCh);
	//printf("ch %d BreakFaxBind success! \n",nCh);
#endif


}

void BreakBind_Recorder()
{
	break_bind_addr_port(&info_recorder_local);
	break_bind_addr_port(&info_recorder_remote);
	CbSipLogEx(INFO1, "BreakBind_Recorder success!\n");
}

/***************************************************************************
* SetSocketDscp
* ------------------------------------------------------------------------
* General: 
*
*   
***************************************************************************/
int SetSocketDscp(int socket, int sockfamily, int dscp)
{
#ifdef WIN32
#define SOCKET_OPTION_VALUE char *
#else
#define SOCKET_OPTION_VALUE void *
#endif
	
	int retval = 0;
	int tos = 0;
	
	if (dscp < 0 || dscp > 63) 
	{
		write_syslog(3,"invalid dscp value.\n");
		return 0;
	}
	
	// Don't do anything if socket hasn't been created yet
	if (socket < 0) 
	{
		write_syslog(3,"socket hasn't been created yet.\n");
		return 0;
	}
	
	// DSCP value is in the upper six bits of the TOS field
	tos = (dscp << 2) & 0xFC;
	switch (sockfamily) 
	{
	case AF_INET:
		retval = setsockopt(socket, 
			IPPROTO_IP,
			IP_TOS,
			(SOCKET_OPTION_VALUE)&tos, 
			sizeof(tos));
		break;
		
//#ifdef ORTP_INET6
	case AF_INET6:
#ifdef IPV6_TCLASS /*seems not defined by my libc*/
		retval = setsockopt(socket,
			IPPROTO_IPV6,
			IPV6_TCLASS,
			(SOCKET_OPTION_VALUE)&tos, 
			sizeof(tos));
#else
		/*in case that works:*/
		retval = setsockopt(socket,
			IPPROTO_IPV6,
			IP_TOS,
			(SOCKET_OPTION_VALUE)&tos, 
			sizeof(tos));
#endif
		break;
//#endif
		
	default:
		retval=-1;
	}
	
	if (retval<0)
	{
		write_syslog(3,"Failed to set DSCP value on socket.\n");
	}
	
	return retval;
}

struct ethtool_value {
        __uint32_t cmd;
        __uint32_t data;
};

int eth_link_detected(char *eth)
{
	struct ethtool_value edata;
	int fd = -1, err = 0;
	struct ifreq ifr;

	memset(&ifr, 0, sizeof(ifr));
	strcpy(ifr.ifr_name, eth);
	fd = socket(AF_INET, SOCK_DGRAM, 0);
	if (fd < 0) 
	{
		perror("Cannot get control socket");
		return 0;
	}

	edata.cmd = 0x0000000a;
	ifr.ifr_data = (caddr_t)&edata;
	err = ioctl(fd, 0x8946, &ifr);
	if (err == 0) 
	{
		//fprintf(stdout, "%s Link detected: %s\n",
		//			eth,edata.data ? "yes":"no");
		close(fd);
		return edata.data;
	} 
	else if (errno != EOPNOTSUPP)
	{
		perror("Cannot get link status");
		close(fd);
		return 0;
	}
	close(fd);
	return 0;
}

void exchange_eth()
{
	unsigned int temip;
	temip = eth_IP_map[0].ip;
	eth_IP_map[0].ip = eth_IP_map[1].ip;
	eth_IP_map[1].ip = temip;
	return;
}

int bind_addr_port(struct local_remote_info *info, uint8_t enc_flag, uint8_t enc11_value)
{
	int nBindCnt = 0;
	char szSyslog[256];
	char szIPLocal[256];
	char szIPRemote[256];
	char szIPFwd[256];
	if(!info)
	{
		printf("error %d\n",__LINE__);
		return -1;
	}	
	int ucc_num,fwd_ucc_num;
	int eth_link_state[2] = {0};
	unsigned short start_port = get_start_port(info->local_ip);
	
	struct in_addr inaddrlocal;
	struct in_addr inaddrremote;
	struct in_addr inaddrfwd;
	inaddrlocal.s_addr = info->local_ip;
	strcpy(szIPLocal, inet_ntoa(inaddrlocal));
	inaddrremote.s_addr = info->remote_ip;
	strcpy(szIPRemote, inet_ntoa(inaddrremote));
	inaddrfwd.s_addr = info->fwd_ip;
	strcpy(szIPFwd, inet_ntoa(inaddrfwd));

	if(start_port < 1024)
	{
		sprintf(szSyslog,"Bind(local %s:%d, remote %s:%d, forward %s:%d ) start_port fail! \n",
			szIPLocal, info->local_port,
			szIPRemote, info->remote_port,
			szIPFwd, info->fwd_port
			);
		write_syslog(1,szSyslog);
		return -1;
	}
	if(info->local_port < start_port || info->local_port >= start_port + MAX_PORTS+1)
	{
		sprintf(szSyslog,"Bind(local %s:%d, remote %s:%d, forward %s:%d ) local_port fail! \n",
			szIPLocal, info->local_port,
			szIPRemote, info->remote_port,
			szIPFwd, info->fwd_port
			);
		write_syslog(1,szSyslog);
		return -1;
	}

	int sock;
	sockaddr_in RmtsockAddr;
	sockaddr_in6 RmtsockAddr_v6;
	char szDataBuf[1]; 

	if (info->bIsIPV6 == TRUE && eth_IP_map[2].ip == info->fwd_ip)//ipv6的BuildBind_Remote_v6走这里
	{
		sock = init_sock_v6(info->local_ip_v6, info->local_port);
	} 
	else
	{
		sock = init_sock(info->local_ip, info->local_port);
	}
	
	if(sock == -1)
	{
		CbSipLogEx(ERR,"init socket failed in %s at line %d\n",__FUNCTION__,__LINE__);
		return -1;
	}

	ucc_num = get_eth_from_IP(info->local_ip);
	fwd_ucc_num = get_eth_from_IP(info->fwd_ip);
	if (!Cfg.SipCfg.nEnableBond)
	{
		//将socket与网口绑定，绑定成功后该socket只接受和发送该网口的包
		struct ifreq ifstruct;
		switch(ucc_num)
		{
		case 0:
			if (g_usConnectWay[0] == 2)
				strcpy(ifstruct.ifr_name, "ppp0");
			else
				#ifdef B60L
					strcpy(ifstruct.ifr_name, "eth0.100");
				#else
					strcpy(ifstruct.ifr_name, "eth0");
				#endif
			break;
		case 1:
			if (g_usConnectWay[1] == 2)
				strcpy(ifstruct.ifr_name, "ppp0");
			else
				#ifdef B60L
					strcpy(ifstruct.ifr_name, "eth0.200");
				#else
					strcpy(ifstruct.ifr_name, "eth1");
				#endif
			break;
		case 2:
			#ifdef B60L
				strcpy(ifstruct.ifr_name, "eth0.400");
			#else
				strcpy(ifstruct.ifr_name, "eth2");
			#endif
			break;
		case 3:
			sprintf(ifstruct.ifr_name, "eth1.%d", g_usVlanID[3]);
			break;
		case 4:
			sprintf(ifstruct.ifr_name, "eth1.%d", g_usVlanID[4]);
			break;
		case 5:
			sprintf(ifstruct.ifr_name, "eth1.%d", g_usVlanID[5]);
			break;
		default:
			strcpy(ifstruct.ifr_name, "eth0");
			break;
		}
	
		if (setsockopt(sock, SOL_SOCKET, SO_BINDTODEVICE, (char *)&ifstruct, sizeof(ifstruct)) < 0) 
		{
			CbSipLogEx(ERR,"init socket failed in %s, ifstruct.ifr_name %s, at line %d\n",__FUNCTION__, ifstruct.ifr_name, __LINE__);
			printf("init socket failed in %s, ifstruct.ifr_name %s, at line %d\n",__FUNCTION__, ifstruct.ifr_name, __LINE__);
			close (sock);
			sock = -1;
			return -1;
		}
	}
#if defined(SMG3064_MO) || defined(SBO2000_MO)
	if (enc_flag == 3)
	{
		ucc_num = 0;
	}
#endif

	if (Cfg.SipCfg.nEnableBond)
	{
		
		FILE *stream;
		char result[128]={0};
		int nActiveEth = 0;
		stream = fopen("/sys/class/net/bond0/bonding/active_slave", "r");
		if (stream == NULL)
		{
			CbSipLogEx(ERR,"fopen file failed!\n");
		}
		else
		{
	        fread(result, 127, 1, stream);
			if(strncmp(result,"eth0",4) == 0)
				nActiveEth = 0;
			else if(strncmp(result,"eth1",4) == 0)
				nActiveEth = 1;
			fclose(stream);
			if ((ucc_num == 0 || ucc_num == 1) && fwd_ucc_num == 2)
			{
#if 0
				if (ucc_num == 0)
				{
					eth_link_state[0] = eth_link_detected("eth0");
					if (!eth_link_state[0])
					{
						eth_link_state[1] = eth_link_detected("eth1");
						if (eth_link_state[1])
						{
							exchange_eth();
							ucc_num = 1;
						}
						else
						{
							closesocket(sock);
							return -1;
						}
					}
				}
				else if (ucc_num == 1)
				{
					eth_link_state[1] = eth_link_detected("eth1");
					if (!eth_link_state[1])
					{
						eth_link_state[0] = eth_link_detected("eth0");
						if (eth_link_state[0])
						{
							exchange_eth();
							ucc_num = 0;
						}
						else
						{
							closesocket(sock);
							return -1;
						}
					}
				}
#endif
				ucc_num = nActiveEth;
			}
			else if ((fwd_ucc_num == 0 || fwd_ucc_num == 1) && ucc_num == 2)
			{
#if 0
				if (fwd_ucc_num == 0)
				{
					eth_link_state[0] = eth_link_detected("eth0");
					if (!eth_link_state[0])
					{
						eth_link_state[1] = eth_link_detected("eth1");
						if (eth_link_state[1])
						{
							fwd_ucc_num = 1;
						}
						else
						{
							closesocket(sock);
							return -1;
						}
					}
				}
				else if (fwd_ucc_num == 1)
				{
					eth_link_state[1] = eth_link_detected("eth1");
					if (!eth_link_state[1])
					{
						eth_link_state[0] = eth_link_detected("eth0");
						if (eth_link_state[0])
						{
							fwd_ucc_num = 0;
						}
						else
						{
							closesocket(sock);
							return -1;
						}
					}
				}
#endif
				fwd_ucc_num = nActiveEth;
			}
		}
	}
	
	struct ioc_set_ports s_set_ports;
	if(ucc_num == -1 || fwd_ucc_num == -1)
	{
		sprintf(szSyslog,"Bind(local %s:%d, remote %s:%d, forward %s:%d ) ucc_num fail! \n",
			szIPLocal, info->local_port,
			szIPRemote, info->remote_port,
			szIPFwd, info->fwd_port
			);
		write_syslog(1,szSyslog);
		closesocket(sock);
		return -1;
	}
	info->local_num = ucc_num;
	info->fwd_num = fwd_ucc_num;
		
	s_set_ports.index = (info->local_port - start_port);
	s_set_ports.self_port = info->local_port;
	s_set_ports.fwd_port = info->fwd_port;
	s_set_ports.remote_port = info->remote_port;
	s_set_ports.remote_ip = info->remote_ip;
	s_set_ports.fwd_ip = info->fwd_ip;
	s_set_ports.fwd_ucc_num = fwd_ucc_num;
	s_set_ports.ucc_num = ucc_num;
	s_set_ports.self_ip = info->local_ip;
	s_set_ports.count = 0;
	s_set_ports.enc_flag = enc_flag;
	s_set_ports.enc11_value = enc11_value;
	s_set_ports.bIsIPV6 = info->bIsIPV6;
	s_set_ports.nFwdMode = 0;	//默认转发模式
	s_set_ports.nDscp = info->nDscp;
	memcpy(s_set_ports.remote_ip_v6, info->remote_ip_v6, 16);
	memcpy(s_set_ports.fwd_ip_v6, info->fwd_ip_v6, 16);
	memcpy(s_set_ports.self_ip_v6, info->local_ip_v6, 16);

	int fd = open("/dev/net_dev",O_RDONLY);		
	if(fd < 0){
		printf("open dev errro: %d, line %d\n", errno, __LINE__);
		sprintf(szSyslog,"Bind(local %s:%d, remote %s:%d, forward %s:%d ) open dev fail! \n",
			szIPLocal, info->local_port,
			szIPRemote, info->remote_port,
			szIPFwd, info->fwd_port
			);
		write_syslog(1,szSyslog);
		closesocket(sock);
		return -1;
	}
	ioctl(fd,IOC_SET_PORTS,&s_set_ports);
	close(fd);

	if (info->bIsIPV6 == TRUE && eth_IP_map[2].ip == info->fwd_ip)//ipv6的BuildBind_Remote_v6走这里
	{
		RmtsockAddr_v6.sin6_family = AF_INET6;
		memcpy(&(RmtsockAddr_v6.sin6_addr.s6_addr), info->remote_ip_v6, 16);

		char *p = (char *)&(RmtsockAddr_v6.sin6_addr.s6_addr);
		//printf("RmtsockAddr_v6 %.2x %.2x %.2x %.2x   RmtsockAddr_v6.sin6_port %d \n", *(p+12),*(p+13),*(p+14),*(p+15), 20000 + (info->local_port - start_port));

	#ifndef MARVELL_LINUX
		RmtsockAddr_v6.sin6_port = 20000 + (info->local_port - start_port);
	#else
		RmtsockAddr_v6.sin6_port = htons(20000 + (info->local_port - start_port));
	#endif

		SetSocketDscp(sock, AF_INET6, info->nDscp);

		int senderr;
		senderr = sendto(sock,szDataBuf,0,0,(sockaddr*)&RmtsockAddr_v6,sizeof(sockaddr_in6));
		while(check_bind(info) != 1 && nBindCnt++ < 5)
		{
			sendto(sock,szDataBuf,0,0,(sockaddr*)&RmtsockAddr_v6,sizeof(sockaddr_in6));
			usleep(2000);	
		}
	} 
	else
	{
		RmtsockAddr.sin_family = AF_INET;
		RmtsockAddr.sin_addr.s_addr  = info->remote_ip;
	#ifndef MARVELL_LINUX
		RmtsockAddr.sin_port = 20000 + (info->local_port - start_port);
	#else
		RmtsockAddr.sin_port = htons(20000 + (info->local_port - start_port));
	#endif

		SetSocketDscp(sock, AF_INET, info->nDscp);
		
		int senderr;
		senderr = sendto(sock,szDataBuf,0,0,(sockaddr*)&RmtsockAddr,sizeof(sockaddr_in));
		//usleep(2000);
		//sendto(sock,szDataBuf,0,0,(sockaddr*)&RmtsockAddr,sizeof(sockaddr_in));
		//如果绑定不成功，则重新发送绑定数据并等2ms再次检查绑定结果
		//如果超过5次还不成功，则绑定失败直接返回
		while(check_bind(info) != 1 && nBindCnt++ < 5)
		{
			sendto(sock,szDataBuf,0,0,(sockaddr*)&RmtsockAddr,sizeof(sockaddr_in));
			usleep(2000);	
		}
	}
	{//写日志，明确是否绑定成功
		if(nBindCnt < 5)
		{
			sprintf(szSyslog,"Bind(local %s:%d, remote %s:%d, forward %s:%d ) success! \n",
				szIPLocal, info->local_port,
				szIPRemote, info->remote_port,
				szIPFwd, info->fwd_port
						);
			write_syslog(6,szSyslog);
		}
		else
		{
			sprintf(szSyslog,"Bind(local %s:%d, remote %s:%d, forward %s:%d ) fail! \n",
				szIPLocal, info->local_port,
				szIPRemote, info->remote_port,
				szIPFwd, info->fwd_port
						);
			write_syslog(1,szSyslog);
			closesocket(sock);
			return -1;
		}
	}

	return sock;
}

int GetRtpCount(int octid, int nCh, int nIPId)
{
	OCT_ASSERT( (nCh >= 0) && (nCh < SGW_IP_CH_NUM) );
	PCRtpFwd pRtpFwd = &g_RtpFwdArr[octid][nCh];
	
	struct local_remote_info info;
	info.fwd_ip	= eth_IP_map[nIPId].ip;
	info.fwd_port    = pRtpFwd->usPort;
	info.local_ip = eth_IP_map[nIPId].ip;
	info.local_port  = pRtpFwd->usPort;
	info.remote_ip   = ulOctIP[octid];
	info.remote_port = pRtpFwd->usPort;
	info.local_num = pRtpFwd->info_remote.local_num;
	info.fwd_num = pRtpFwd->info_remote.fwd_num;
	return get_rtp_count(&info);
}

void cancel_bind(char *ip_str)
{/*
	unsigned int ip = inet_addr(ip_str);
	int i;
	struct local_start_port start_info,cancel_info;
	int sock = init_sock(ip,20000);
	cancel_info.port = 0;
	cancel_info.ip = 0;
	cancel_info.enable = 0;
	
	for(i=0;i<3;i++){
		start_info.num = i;	
		ioctl(sock,SIOCSIFPFLAGS_GET_START_PORT,&start_info);
		if(start_info.enable && start_info.ip == ip){
					start_info.num = i;
					start_info.enable = 0;
					ioctl(sock,SIOCSIFPFLAGS_SET_START_PORT,&start_info);
		}
	}
	close(sock);
	*/
}


bool InitFwdArr(int nBId,char* strConfigFile)
{
	char Section[20],szBoardIp[50],szPortRange[50];
	int nPortLow,nPortHigh;
	char szEthIP[50] = { 0 };
	char IPAddr[50] = "";
	int sock_fd;
	struct  sockaddr_in my_addr;
	struct ifreq ifr;

	memset(&g_RtpFwdArr,0,sizeof(CRtpFwd) * SGW_IP_CH_NUM * MAX_OCT_NUM);

#if defined(SMG3064_MO) || defined(SBO2000_MO)
	//根据eth2的ip，确认oct使用何种ip，
#if defined(SMG3064_FR)|| defined(SMG3064_MO) || defined(SBO2000_FR) || defined(SBO2000_MO)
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
		break;
	}
	strcpy(szEthIP, IPAddr);
#endif
	if (strcmp(szEthIP,"169.254.1.101") == 0)
	{
		ulOctIP[0] = inet_addr("169.254.1.11");
		ulOctIP[1] = inet_addr("169.254.1.12");
	}
	else if (strcmp(szEthIP, "169.254.1.102") == 0)
	{
		ulOctIP[0] = inet_addr("169.254.1.21");
		ulOctIP[1] = inet_addr("169.254.1.22");
	}
	else if (strcmp(szEthIP, "169.254.1.103") == 0)
	{
		ulOctIP[0] = inet_addr("169.254.1.31");
		ulOctIP[1] = inet_addr("169.254.1.32");
	}
	else if (strcmp(szEthIP, "169.254.1.104") == 0)
	{
		ulOctIP[0] = inet_addr("169.254.1.41");
		ulOctIP[1] = inet_addr("169.254.1.42");
	}
	else
	{
		printf("config error at line %d IpAddr3 is wrong!\n",__LINE__);
		return false;
	}
#else
	ulOctIP[0] = inet_addr("169.254.0.3");
	ulOctIP[1] = inet_addr("169.254.0.4");
#endif

	GetPrivateProfileString("NetConfig","ppp0_ipaddr1","192.168.0.101",g_szPPPIp1,50 - 1,"/usr/local/apache/htdocs/Config/SMGConfig.ini");
	GetPrivateProfileString("NetConfig","ppp0_ipaddr2","192.168.0.101",g_szPPPIp2,50 - 1,"/usr/local/apache/htdocs/Config/SMGConfig.ini");
	printf("+++InitFwdArr+++   get ppp0 ipaddr1 %s, ipaddr2 %s\n", g_szPPPIp1, g_szPPPIp2);
	
	sprintf(Section, "BoardId=%d", nBId);
	GetPrivateProfileString(Section,"RTPRange","0,0",szPortRange,50 - 1,strConfigFile);
	if(!strcmp(szPortRange,"0,0"))
	{
		printf("config error at line %d\n",__LINE__);
		return false;
	}
	sscanf(szPortRange,"%d,%d",&nPortLow,&nPortHigh);
	if (
		(nPortHigh < 0)
		|| (nPortLow >= nPortHigh)
		)
	{
		printf("config error at line %d\n",__LINE__);
		return false;
	}

	if(nPortLow < 0)
	{
		nPortLow = 0;
	}

	if(nPortHigh < nPortLow + 4 * SGW_IP_CH_NUM)
	{
		printf("config error at line %d\n",__LINE__);
		return false;
	}

	for (int i = 0;i < SGW_IP_CH_NUM;++i)
	{
		g_RtpFwdArr[0][i].nCh = i;
		g_RtpFwdArr[0][i].usPort = nPortLow + 4 * i;
		g_RtpFwdArr[1][i].nCh = i;
		g_RtpFwdArr[1][i].usPort = nPortLow + 4 * (i + SGW_IP_CH_NUM);
	}

#ifndef S905X_LINUX
	init_eth();
	set_start_port(nPortLow, eth_IP_map[0].ip);
	set_start_port(nPortLow, eth_IP_map[1].ip);
	set_start_port(nPortLow, eth_IP_map[2].ip);
	set_start_port(nPortLow, eth_IP_map[3].ip);
	set_start_port(nPortLow, eth_IP_map[4].ip);
	set_start_port(nPortLow, eth_IP_map[5].ip);
	set_start_port(nPortLow, eth_IP_map[6].ip);
#endif

	return true;
}

bool CheckTel2Tel(int octid, int nCh, unsigned long ulRemoteIP, int nIPId)
{
	OCT_ASSERT( (nCh >= 0) && (nCh < SGW_IP_CH_NUM) );
	PCRtpFwd pRtpFwd = &g_RtpFwdArr[octid][nCh];

	if (ulRemoteIP == eth_IP_map[nIPId].ip)//检查是不是eth1
	{
		return true;
	}
	return false;
}

bool CheckTel2Tel_v6(int octid, int nCh, char * ulRemoteIP, int nIPId)
{
// 	OCT_ASSERT( (nCh >= 0) && (nCh < SGW_IP_CH_NUM) );
// 	PCRtpFwd pRtpFwd = &g_RtpFwdArr[octid][nCh];
// 
// 	if (memcmp(ulRemoteIP, eth_IP_map[nIPId].ip_v6, 16))//检查是不是eth1
// 	{
// 		return true;
// 	}

	return false;
}

int set_rtp_auto_detect_addr(int nRTPAutoDir)
{	
	int fd = open("/dev/net_dev",O_RDONLY);		
	if(fd < 0){
		printf("open dev errro: %d, line %d\n", errno, __LINE__);	
		return -1;
	}
	ioctl(fd,IOC_SET_RTP_AUTO_DETECT_ADDR,nRTPAutoDir);
	close(fd);
	
	return 0;
}

bool Init_RTP_Auto_Detect_Addr()
{	
	return set_rtp_auto_detect_addr(Cfg.SipCfg.nRTPAutoDir) == 0;
}

int set_rtp_cal_udpchecksum(int nIsCal)
{
	int fd = open("/dev/net_dev",O_RDONLY);		
	if(fd < 0){
		printf("open dev errro: %d, line %d\n", errno, __LINE__);	
		return -1;
	}
	ioctl(fd,IOC_SET_UDPCHECKSUM,nIsCal);
	close(fd);
	
	return 0;
}

bool Init_RTP_Cal_UdpCheckSum()
{
	return set_rtp_cal_udpchecksum(Cfg.SipCfg.nIsCalUpdCheckSum) == 0;
}

int set_sip_localport(uint32_t* portArray)
{
	int fd = open("/dev/net_dev", O_RDONLY);		
	if(fd < 0){
		printf("open dev errro: %d, line %d\n", errno, __LINE__);
		return -1;
	}
	ioctl(fd, IOC_SET_SIPLOCALPORT, portArray);
	close(fd);
	
	return 0;
}

bool Init_SIP_SetLocalPort()
{
	if (0 != set_sip_localport(Cfg.SipCfg.dwSipPortArray))
	{
		return false;
	}
	return true;
}

int WINAPI SsmSetRTPCatchPort(int ch)
{
	if ((ch >= 0) && (ch < SGW_IP_CH_NUM))
	{
		PCH_INFO pChInfo = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
		PCRtpFwd pRtpFwd = &g_RtpFwdArr[pChInfo->octid][ch];
		int fd = open("/dev/net_dev", O_RDONLY);
		if (fd < 0){
			printf("open dev errro: %d, line %d\n", errno, __LINE__);
			return -1;
		}
		ioctl(fd, IOC_SET_RTP_CATCH_PORT, pRtpFwd->usPort);
		close(fd);
		return 0;
	}
	else
	{
		int fd = open("/dev/net_dev", O_RDONLY);
		if (fd < 0){
			printf("open dev errro: %d, line %d\n", errno, __LINE__);
			return -1;
		}
		
		if(ch == -2)
		{
			ioctl(fd, IOC_SET_RTP_CATCH_PORT, 2);	//catch no ch
		}
		else
		{
			ioctl(fd, IOC_SET_RTP_CATCH_PORT, 0);	//catch all ch
		}
		
		close(fd);
		return 0;
	}
}


bool BuildBind_Local(int octid, int nCh, unsigned long ulForwardIP, unsigned short usForwardPort, unsigned char enc_flag, unsigned char enc11_value, int nIPId)
{
	OCT_ASSERT( (nCh >= 0) && (nCh < SGW_IP_CH_NUM) );
	PCRtpFwd pRtpFwd = &g_RtpFwdArr[octid][nCh];
	char szSyslog[256];

	struct local_remote_info info;
	memset(&info, 0, sizeof(struct local_remote_info));

	info.bIsIPV6 = FALSE;

	if((0 == ulForwardIP) && (0 == usForwardPort))
	{
		info.fwd_ip = eth_IP_map[nIPId].ip;
		info.fwd_port    = pRtpFwd->usPort;
	}
	else
	{
		info.fwd_ip      = eth_IP_map[2].ip;
		info.fwd_port    = usForwardPort;
	}
	info.fwd_num = -1;
	info.local_ip    = eth_IP_map[2].ip;
	info.local_port  = pRtpFwd->usPort;
	info.local_num = -1;

	info.remote_ip =   ulOctIP[octid];
	info.remote_port = pRtpFwd->usPort;
	info.nDscp = Cfg.SipCfg.DscpCtrl.bEnableDscp==0?0:Cfg.SipCfg.DscpCtrl.nRtpCtrl;
	
	if(-1 == pRtpFwd->sock2)
	{
		closesocket(pRtpFwd->sock2);
		pRtpFwd->sock2 = -1;
	}

	pRtpFwd->sock2 = bind_addr_port(&info, enc_flag, enc11_value);

	if(-1 == pRtpFwd->sock2)
	{
		printf("BuildBind_Local bind_addr_port err!\n");
		return false;
	}
	closesocket(pRtpFwd->sock2);
	pRtpFwd->info_local = info;
	pRtpFwd->sock2 = -1;


#if 1 //for rtcp
	/**Bind rtcp Port Start**/
	if((0 == ulForwardIP) && (0 == usForwardPort))
	{
		info.fwd_ip = eth_IP_map[nIPId].ip;
		info.fwd_port    = pRtpFwd->usPort + 1;
	}
	else
	{
		info.fwd_ip      = eth_IP_map[2].ip;
		info.fwd_port    = usForwardPort + 1;
	}

	info.local_ip    = eth_IP_map[2].ip;
	info.local_port  = pRtpFwd->usPort + 1;

	info.remote_ip =   ulOctIP[octid];
	info.remote_port = pRtpFwd->usPort + 1;
	info.nDscp = Cfg.SipCfg.DscpCtrl.bEnableDscp==0?0:Cfg.SipCfg.DscpCtrl.nRtpCtrl;
	
	if(-1 == pRtpFwd->sock2)
	{
		closesocket(pRtpFwd->sock2);
		pRtpFwd->sock2 = -1;
	}

	pRtpFwd->sock2 = bind_addr_port(&info, 0, 0);

	if(-1 == pRtpFwd->sock2)
	{
		return false;
	}
	closesocket(pRtpFwd->sock2);
	pRtpFwd->info_rtcp_local = info;
	pRtpFwd->sock2 = -1;
	CbSipLogEx(INFO1,"chid=%04d BuildBind_Local success! local=%d remote=%d\n",nCh,info.local_port,info.remote_port);
	/**Bind Fax Port End**/
#endif

	return true;
}

bool BuildBind_Local_v6(int octid, int nCh, unsigned long ulForwardIP, unsigned short usForwardPort, unsigned char enc_flag, unsigned char enc11_value, int nIPId)
{
	OCT_ASSERT( (nCh >= 0) && (nCh < SGW_IP_CH_NUM) );
	PCRtpFwd pRtpFwd = &g_RtpFwdArr[octid][nCh];
	char szSyslog[256];

	struct local_remote_info info;
	memset(&info, 0, sizeof(struct local_remote_info));

	info.bIsIPV6 = TRUE;

	info.fwd_ip = eth_IP_map[nIPId].ip;
	memcpy(info.fwd_ip_v6, eth_IP_map[nIPId].ip_v6, 16);
	info.fwd_port    = pRtpFwd->usPort;

	info.fwd_num = -1;
	info.local_ip    = eth_IP_map[2].ip;
	info.local_port  = pRtpFwd->usPort;
	info.local_num = -1;

	info.remote_ip =   ulOctIP[octid];
	info.remote_port = pRtpFwd->usPort;
	info.nDscp = Cfg.SipCfg.DscpCtrl.bEnableDscp==0?0:Cfg.SipCfg.DscpCtrl.nRtpCtrl;
	
	if(-1 == pRtpFwd->sock2)
	{
		closesocket(pRtpFwd->sock2);
		pRtpFwd->sock2 = -1;
	}

	pRtpFwd->sock2 = bind_addr_port(&info, enc_flag, enc11_value);

	if(-1 == pRtpFwd->sock2)
	{
		printf("BuildBind_Local bind_addr_port err! Line %d\n", __LINE__);
		return false;
	}
	closesocket(pRtpFwd->sock2);
	pRtpFwd->info_local = info;
	pRtpFwd->sock2 = -1;

#if 1 //for rtcp
	/**Bind rtcp Port Start**/
	if((0 == ulForwardIP) && (0 == usForwardPort))
	{
		info.fwd_ip = eth_IP_map[nIPId].ip;
		memcpy(info.fwd_ip_v6, eth_IP_map[nIPId].ip_v6, 16);
		info.fwd_port    = pRtpFwd->usPort + 1;
	}
	else
	{
		info.fwd_ip      = eth_IP_map[2].ip;
		info.fwd_port    = usForwardPort + 1;
	}

	info.local_ip    = eth_IP_map[2].ip;
	info.local_port  = pRtpFwd->usPort + 1;

	info.remote_ip =   ulOctIP[octid];
	info.remote_port = pRtpFwd->usPort + 1;
	info.nDscp = Cfg.SipCfg.DscpCtrl.bEnableDscp==0?0:Cfg.SipCfg.DscpCtrl.nRtpCtrl;
	
	if(-1 == pRtpFwd->sock2)
	{
		closesocket(pRtpFwd->sock2);
		pRtpFwd->sock2 = -1;
	}

	pRtpFwd->sock2 = bind_addr_port(&info, 0, 0);

	if(-1 == pRtpFwd->sock2)
	{
		printf("BuildBind_Local bind_addr_port err! Line %d\n", __LINE__);
		return false;
	}
	closesocket(pRtpFwd->sock2);
	pRtpFwd->info_rtcp_local = info;
	pRtpFwd->sock2 = -1;
	CbSipLogEx(INFO1,"chid=%04d BuildBind_Local success! local=%d remote=%d\n",nCh,info.local_port,info.remote_port);
	/**Bind Fax Port End**/
#endif

	return true;
}

bool BuildBind_Remote(int octid,  int remoteoctid, int nCh, unsigned long ulRemoteIP, unsigned short usRemotePort, unsigned char enc_flag, unsigned char enc11_value, int nIPId)
{
	OCT_ASSERT( (nCh >= 0) && (nCh < SGW_IP_CH_NUM) );
	PCRtpFwd pRtpFwd = &g_RtpFwdArr[octid][nCh];
	char szSyslog[256];

	struct local_remote_info info;
	memset(&info, 0, sizeof(struct local_remote_info));

	info.bIsIPV6 = FALSE;

	if(0 == ulRemoteIP)
	{
		//tel to tel
		info.fwd_ip      = eth_IP_map[2].ip;
		info.fwd_port    = pRtpFwd->usPort;
		info.local_ip    = eth_IP_map[2].ip;
		info.local_port  = usRemotePort;
		info.remote_ip   = ulOctIP[remoteoctid];
		info.remote_port = usRemotePort;

		pRtpFwd->usRemotePort = usRemotePort;
		info.fwd_num	 = -1;
		info.local_num 	 = -1;
	}
	else
	{
		pRtpFwd->ulRemoteIP = ulRemoteIP;
		pRtpFwd->usRemotePort = usRemotePort;

		
		info.fwd_ip      = eth_IP_map[2].ip;
		info.fwd_port    = pRtpFwd->usPort;
		info.local_ip = eth_IP_map[nIPId].ip;
		info.local_port  = pRtpFwd->usPort;
		info.remote_ip   = ulRemoteIP;
		info.remote_port = usRemotePort;
		info.fwd_num	 = -1;
		info.local_num 	 = -1;
	}
	info.nDscp = Cfg.SipCfg.DscpCtrl.bEnableDscp==0?0:Cfg.SipCfg.DscpCtrl.nRtpCtrl;
	if(pRtpFwd->sock1 > 0){
		close(pRtpFwd->sock1);
		pRtpFwd->sock1 = 0;
	}
#if defined(SMG3064_MO) || defined(SBO2000_MO)
	if ((pRtpFwd->sock1 = bind_addr_port(&info, 3, enc11_value)) == -1)	//解密
	{
		return false;
	}
#else
	if ((pRtpFwd->sock1 = bind_addr_port(&info, (enc_flag==0)?0:(enc_flag+1), enc11_value)) == -1)	//解密
	{
		return false;
	}
#endif
	close(pRtpFwd->sock1);
	pRtpFwd->info_remote = info;
	pRtpFwd->sock1 = -1;
	

#if 1	//for rtcp
	/**Bind rtcp Port Start**/
	if(0 == ulRemoteIP)
	{
		//tel to tel
		info.fwd_ip      = eth_IP_map[2].ip;
		info.fwd_port    = pRtpFwd->usPort + 1;
		info.local_ip    = eth_IP_map[2].ip;
		info.local_port  = usRemotePort + 1;
		info.remote_ip   = ulOctIP[remoteoctid];
		info.remote_port = usRemotePort + 1;

	}
	else
	{
		info.fwd_ip      = eth_IP_map[2].ip;
		info.fwd_port    = pRtpFwd->usPort + 1;
		info.local_ip = eth_IP_map[nIPId].ip;
		info.local_port  = pRtpFwd->usPort + 1;
		info.remote_ip   = ulRemoteIP;
		info.remote_port = usRemotePort + 1;
	}
	info.nDscp = Cfg.SipCfg.DscpCtrl.bEnableDscp==0?0:Cfg.SipCfg.DscpCtrl.nRtpCtrl;
//	break_bind_addr_port(&info);
	if(pRtpFwd->sock1 > 0){
		close(pRtpFwd->sock1);
		pRtpFwd->sock1 = 0;
	}
#if defined(SMG3064_MO) || defined(SBO2000_MO)
	if ((pRtpFwd->sock1 = bind_addr_port(&info, 3, 0)) == -1)
	{
		return false;
	}
#else
	if ((pRtpFwd->sock1 = bind_addr_port(&info, 0, 0)) == -1)
	{
		return false;
	}
#endif
	close(pRtpFwd->sock1);
	pRtpFwd->info_rtcp_remote = info;
	pRtpFwd->sock1 = -1;
	
	CbSipLogEx(INFO1,"chid=%04d BuildBind_Remote success! local=%d remote=%d,fwd=%d\n",nCh,info.local_port,info.remote_port,info.fwd_port);

	/**Bind Fax Port End**/
#endif

	return true; 
}

bool BuildBind_Remote_v6(int octid,  int remoteoctid, int nCh, char * ulRemoteIP, unsigned short usRemotePort, unsigned char enc_flag, unsigned char enc11_value, int nIPId)
{
	OCT_ASSERT( (nCh >= 0) && (nCh < SGW_IP_CH_NUM) );
	PCRtpFwd pRtpFwd = &g_RtpFwdArr[octid][nCh];
	char szSyslog[256];

	struct local_remote_info info;
	memset(&info, 0, sizeof(struct local_remote_info));

	info.bIsIPV6 = TRUE;

	pRtpFwd->ulRemoteIP = 0;
	memcpy(pRtpFwd->ulRemoteIP_v6, ulRemoteIP, 16);
	pRtpFwd->usRemotePort = usRemotePort;
	
	info.fwd_ip      = eth_IP_map[2].ip;
	info.fwd_port    = pRtpFwd->usPort;
	info.local_ip    = eth_IP_map[nIPId].ip;
	memcpy(info.local_ip_v6, eth_IP_map[nIPId].ip_v6, 16);
	info.local_port  = pRtpFwd->usPort;
	info.remote_ip   = 0;
	memcpy(info.remote_ip_v6, ulRemoteIP, 16);
	info.remote_port = usRemotePort;
	info.fwd_num	 = -1;
	info.local_num 	 = -1;
	info.nDscp = Cfg.SipCfg.DscpCtrl.bEnableDscp==0?0:Cfg.SipCfg.DscpCtrl.nRtpCtrl;
	
	if(pRtpFwd->sock1 > 0){
		close(pRtpFwd->sock1);
		pRtpFwd->sock1 = 0;
	}
#ifdef SMG3064_MO
	if ((pRtpFwd->sock1 = bind_addr_port(&info, 3, enc11_value)) == -1)	//解密
	{
		return false;
	}
#else
	if ((pRtpFwd->sock1 = bind_addr_port(&info, (enc_flag==0)?0:(enc_flag+1), enc11_value)) == -1)	//解密
	{
		printf("BuildBind_Remote_v6 bind_addr_port err!Line %d\n", __LINE__);
		return false;
	}
#endif
	close(pRtpFwd->sock1);
	pRtpFwd->info_remote = info;
	pRtpFwd->sock1 = -1;


#if 1	//for rtcp
	/**Bind rtcp Port Start**/
	if(NULL == ulRemoteIP)
	{
		//tel to tel
		info.fwd_ip      = eth_IP_map[2].ip;
		info.fwd_port    = pRtpFwd->usPort + 1;
		info.local_ip    = eth_IP_map[2].ip;
		info.local_port  = usRemotePort + 1;
		info.remote_ip   = ulOctIP[remoteoctid];
		info.remote_port = usRemotePort + 1;

	}
	else
	{
		info.fwd_ip      = eth_IP_map[2].ip;
		info.fwd_port    = pRtpFwd->usPort + 1;
		info.local_ip = eth_IP_map[nIPId].ip;
		memcpy(info.local_ip_v6, eth_IP_map[nIPId].ip_v6, 16);
		info.local_port  = pRtpFwd->usPort + 1;
		info.remote_ip   = 0;
		memcpy(info.remote_ip_v6, ulRemoteIP, 16);
		info.remote_port = usRemotePort + 1;
	}
	info.nDscp = Cfg.SipCfg.DscpCtrl.bEnableDscp==0?0:Cfg.SipCfg.DscpCtrl.nRtpCtrl;
//	break_bind_addr_port(&info);
	if(pRtpFwd->sock1 > 0){
		close(pRtpFwd->sock1);
		pRtpFwd->sock1 = 0;
	}
#ifdef SMG3064_MO
	if ((pRtpFwd->sock1 = bind_addr_port(&info, 3, 0)) == -1)
	{
		return false;
	}
#else
	if ((pRtpFwd->sock1 = bind_addr_port(&info, 0, 0)) == -1)
	{
		printf("BuildBind_Remote_v6 bind_addr_port err!Line %d\n", __LINE__);
		return false;
	}
#endif
	close(pRtpFwd->sock1);
	pRtpFwd->info_rtcp_remote = info;
	pRtpFwd->sock1 = -1;
	
	CbSipLogEx(INFO1,"chid=%04d BuildBind_Remote success! local=%d remote=%d,fwd=%d\n",nCh,info.local_port,info.remote_port,info.fwd_port);

	/**Bind Fax Port End**/
#endif

	return true; 
}

bool BuildBind_Recorder(int octid, unsigned long ulRemoteIP, unsigned short usRemotePort, int nIPId)
{
	char szSyslog[256];
	int sock1;
	int sock2;

	//bind local要和bind remote配合使用！这个设计不够好！ 内部oct过来的包，送到外面！
	info_recorder_local.fwd_ip = eth_IP_map[nIPId].ip;
	info_recorder_local.fwd_port = g_RtpFwdArr[REAL_OCT_NUM - 1][SGW_IP_CH_NUM - 1].usPort + 4;
	info_recorder_local.local_ip = eth_IP_map[2].ip;
	info_recorder_local.local_port = g_RtpFwdArr[REAL_OCT_NUM - 1][SGW_IP_CH_NUM - 1].usPort + 4;
	info_recorder_local.remote_ip = ulOctIP[octid];
	info_recorder_local.remote_port = g_RtpFwdArr[REAL_OCT_NUM - 1][SGW_IP_CH_NUM - 1].usPort + 4;
	info_recorder_local.nDscp = Cfg.SipCfg.DscpCtrl.bEnableDscp==0?0:Cfg.SipCfg.DscpCtrl.nRtpCtrl;
	sock2 = bind_addr_port(&info_recorder_local, 0, 0);
	if (-1 == sock2)
	{
		return false;
	}
	close(sock2);

	//bind remote，外面进来的包，送到oct

	info_recorder_remote.fwd_ip = eth_IP_map[2].ip;
	info_recorder_remote.fwd_port = g_RtpFwdArr[REAL_OCT_NUM - 1][SGW_IP_CH_NUM - 1].usPort + 4;
	info_recorder_remote.local_ip = eth_IP_map[nIPId].ip;
	info_recorder_remote.local_port = g_RtpFwdArr[REAL_OCT_NUM - 1][SGW_IP_CH_NUM - 1].usPort + 4;
	info_recorder_remote.remote_ip = ulRemoteIP;
	info_recorder_remote.remote_port = usRemotePort;
	info_recorder_remote.nDscp = Cfg.SipCfg.DscpCtrl.bEnableDscp==0?0:Cfg.SipCfg.DscpCtrl.nRtpCtrl;
#if defined(SMG3064_MO) || defined(SBO2000_MO)
	if ((sock1 = bind_addr_port(&info_recorder_remote, 3, 0)) == -1)	//解密
	{
		CbSipLogEx(INFO1, "BuildBind_Recorder fail! local=%d remote=%d,fwd=%d\n", info_recorder_remote.local_port, info_recorder_remote.remote_port, info_recorder_remote.fwd_port);
		return false;
	}
#else
	if ((sock1 = bind_addr_port(&info_recorder_remote, 0, 0)) == -1)	//解密
	{
		CbSipLogEx(INFO1, "BuildBind_Recorder fail! local=%d remote=%d,fwd=%d\n", info_recorder_remote.local_port, info_recorder_remote.remote_port, info_recorder_remote.fwd_port);
		return false;
	}
#endif
	close(sock1);
	sock1 = -1;

	CbSipLogEx(INFO1, "BuildBind_Recorder success! local=%d remote=%d,fwd=%d\n", info_recorder_remote.local_port, info_recorder_remote.remote_port, info_recorder_remote.fwd_port);
	return true;
}



bool SetConfigBoardIP(char* strConfigFile)
{
	int sock_fd;
	struct  sockaddr_in my_addr;
	struct ifreq ifr;
	char 
		strBoardIP[50],  //rtp 在 8309 上的进出口 ip 应该是与localsipip一致的
		strOctIP[50],    //oct 用来接收 rtp 的ip 是eth2的ip + 1
		Section[50];

	sprintf(Section,"BoardId=%d",IP_BOARD_ID);
	memset(strBoardIP,0,50);
	memset(strOctIP,0,50);


//eth2 是唯一可以与oct交互的网口 oct的ip = eth2的ip + 1
	if ((sock_fd = socket(PF_INET, SOCK_DGRAM, 0)) == -1)
	{
		printf("SetConfigBoardIP at line %d\n",__LINE__);
		printf("socket");
		return false;
	}
		
	strcpy(ifr.ifr_name, "eth2");
	if (ioctl(sock_fd, SIOCGIFADDR, &ifr) < 0)
	{
		printf(":No Such Device eth2/n");
		return false;
	}
	memcpy(&my_addr, &ifr.ifr_addr, sizeof(my_addr));
	close(sock_fd);
	++my_addr.sin_addr.s_addr;

	strcpy(strOctIP,inet_ntoa(my_addr.sin_addr));
	

//对远端来说 localsipip 是与其交互信令和rtp的网口
	//GetPrivateProfileString("SIP","LocalSipIp","0.0.0.0",strBoardIP,49,strConfigFile); 
#if 0
	linelink CfgLink = fInitCfg(strConfigFile);
	WritePrivateProfileString(Section,"BoardIP",strBoardIP,CfgLink);

	*(strrchr(strBoardIP,'.') + 1) = '\0';
	strcat(strBoardIP,"254");
	
	WritePrivateProfileString(Section,"Gateway",strBoardIP,CfgLink);
	
	WritePrivateProfileString(Section,"OCTIP",strOctIP,CfgLink);

	fWriteCfg(strConfigFile,CfgLink);
	fCloseCfg(CfgLink);
#endif
	return true;
}

bool WritePrivateProfileString(char *lpAppName,    // pointer to section name
                               char *lpKeyName,  // pointer to key name
                               char *lpString,   // pointer to string to add
                               linelink lpFileName  // pointer to initialization filename
                              )
{
    int nResult;

    nResult = modifyKey(lpAppName, lpKeyName, lpString, lpFileName);

    if (0 != nResult)
    {
        addKey(lpAppName, lpKeyName, lpString, lpFileName);
    }

// fWriteCfg(cfgfilename, lpFileName);
}

int modifyKey(const char *secName, const char *keyName, const char *newValue, const linelink head)
{
    assert(((head != NULL) && (secName != NULL)) && ((keyName != NULL) && (newValue != NULL)));
	
    linelink ptr = locateKey(head, secName, keyName);
	
    if (ptr == NULL)
        return -1;
    else
    {
        free(ptr->pcValue);
        ptr->pcValue = (char *)malloc(sizeof(char) * (strlen(newValue) + 1));
        memset(ptr->pcValue, 0x00, sizeof(char)*(strlen(newValue) + 1));
        strcpy(ptr->pcValue, newValue);
		
        return 0;
    }
}

linelink locateKey(const linelink head, const char *secName, const char *keyName)
{
    assert(((head != NULL) && (secName != NULL)) && (keyName != NULL));
	
    linelink ptr = locateSection(head, secName);
	
    if (ptr == NULL)
        return NULL;
	
    ptr = ptr->next;
	
    while ((ptr != NULL) && (ptr->nType != 1))
    {
        if ((ptr->nType == 2) && (strcmp(ptr->pcName, keyName) == 0))
            return ptr;
		
        ptr = ptr->next;
    }
	
    return NULL;
}

/* ------------------------------------------------------------------------- */
linelink locateSection(const linelink head, const char *secName)
{
    assert((head != NULL) && (secName != NULL));
	
    linelink ptr = head;
	
    while (ptr != NULL)
    {
		
		//   printf("ptr->pcName is %s\n", ptr->pcName);
		//   printf("secname is %s \n", secName);
        if ((ptr->nType == 1) && (strcmp(ptr->pcName, secName) == 0))
            return ptr;
		
        ptr = ptr->next;
    }
	
    return NULL;
}

linelink fInitCfg(char *pcFileName)
{
    FILE *fp;
    linelink head, ptr;

    head = ptr = NULL;

    assert(pcFileName != NULL);

    fp = fopen(pcFileName, "r");
// printf("file name is %s \n", pcFileName);

    if (fp == NULL)
        printf("open file failed");

    assert(fp != NULL);

    char buffer[MAX_LINE_LENGTH+1];

    memset(buffer, 0x00, MAX_LINE_LENGTH + 1);

    int i = 0;

    //while ((fReadLine(fp, buffer) >= 0) && (!feof(fp)))//masked by yy for SC-4444
	do 
    {
        char bufName[MAX_LINE_LENGTH+1];
        char bufValue[MAX_LINE_LENGTH+1];
        char bufComment[MAX_LINE_LENGTH+1];

        i++;
        //printf("i is %d \n",i);
        //printf("buffer is %s \n", buffer);
        memset(bufName, 0x00, MAX_LINE_LENGTH + 1);
        memset(bufValue, 0x00, MAX_LINE_LENGTH + 1);
        memset(bufComment, 0x00, MAX_LINE_LENGTH + 1);
        int nType;
        nType = strAnalyse(bufName, bufValue, bufComment, buffer, MAX_LINE_LENGTH);
	//printf("nType=%u  buffer=%s\n",nType,buffer);
        //printf("nType is %d \n", nType);

        if (nType > 0)
        {
            char *pcName = NULL;
            char *pcValue = NULL;
            char *pcComment = NULL;

            linelink t = (linelink)malloc(sizeof(linenode));
            assert(t != NULL);

            t->nType = nType;
            t->pcName = NULL;
            t->pcValue = NULL;
            t->pcComment = NULL;
            t->next = NULL;

            if (nType == 1)
                nType = 1;

            if (((nType == 1) || (nType == 2)) && (bufName[0] != '\0'))
            {
                pcName = (char *)malloc(sizeof(char) * (200));
                assert(pcName != NULL);

                strcpy(pcName, bufName);
                pcName[strlen(bufName)] = '\0';

                t->pcName = pcName;
            }

            if (nType == 2) //&& (bufValue[0] != '\0'))
            {
	        if(bufValue[0] != '\0')
		{
                    //pcValue=(char *)malloc(sizeof(char)*(200));
                    pcValue = (char *)malloc(sizeof(char) * (strlen(bufValue) + 1));
                    assert(pcValue != NULL);

                    strcpy(pcValue, bufValue);

                    pcValue[strlen(bufValue)] = '\0';

                    t->pcValue = pcValue;
		}
		else
		{
		    pcValue = (char *)malloc(sizeof(char) * (strlen(bufValue) + 1));
                    assert(pcValue != NULL);

                    strcpy(pcValue, bufValue);
		    
                    t->pcValue = pcValue;

		
		}
            }

            if (bufComment[0] != '\0')
            {
                //pcComment=(char *)malloc(sizeof(char)*(500));
                pcComment = (char *)malloc(sizeof(char) * (strlen(bufComment) + 1));
                assert(pcComment != NULL);

                strcpy(pcComment, bufComment);
                pcComment[strlen(bufComment)] = '\0';

                t->pcComment = pcComment;
            }

            if (head == NULL)
            {
                head = t;
                ptr = t;
            }
            else
            {


                ptr->next = t;
                ptr = t;

            }
        }
    }while ((fReadLine(fp, buffer) >= 0) && (!feof(fp)));//added by yy for SC-4444

    fclose(fp);

    return head;
}

int strAnalyse(char *pcName, char *pcValue, char *pcComment, const char *pcSource, int maxlength)
{
    assert(((pcName != NULL) && (pcValue != NULL)) && (pcComment != NULL));
    assert((pcSource != NULL) && (strlen(pcSource) <= maxlength));
	
    char temp[maxlength+1];
    memset(temp, 0x00, maxlength + 1);
	
    if (pcSource[0] == ';')
    {
        strcpy(pcComment, pcSource + 1);
        return 3;
    }
	
    /* COMMENT is prior to SECTION,KEY*/
	
    strSplitComment(temp, pcComment, pcSource, maxlength);
	
    if (temp[0] == '\0')
    {
		//  if(pcComment[0]!='\0')
        return 3;
		//  else
		//   return -1;
    }
	
    /*SECTION is prior to KEY*/
    else if (strGetSection(pcName, temp, maxlength) == 0)
        return 1;
	
    /*KEY is prior to others*/
    else if ((strGetKeyAndValue(pcName, pcValue, temp, maxlength)) == 0)
        return 2;
	
    return -1;
}

int strSplitComment(char *pcNComment, char *pcComment, const char *pcSource, int maxlength)
{
    char source[20];
    //strcpy(source, pcSource);
    assert((pcNComment != NULL) && (pcComment != NULL));
    assert((pcSource != NULL) && (strlen(source) <= maxlength));
	
    /*locate the index of COMMENT_FLAG*/
    int i = 0;
	
    while ((pcSource[i] != COMMENT_FLAG) && (i < strlen(pcSource)))
        i++;
	
    /*save result*/
    int j = 0;
	
    for (j = 0;j < i;j++)
        pcNComment[j] = pcSource[j];
	
    pcNComment[j] = '\0';
	
	
    for (j = i + 1;j < strlen(pcSource);j++)
        pcComment[j-i-1] = pcSource[j];
	
    pcComment[j-i-1] = '\0';
	
	
    char temp[maxlength+1];
	
    memset(temp, 0x00, maxlength + 1);
	
    strcpy(temp, pcNComment);
	
    strTrimSpace(pcNComment, temp, maxlength);
	
    strcpy(temp, pcComment);
	
    strTrimSpace(pcComment, temp, maxlength);
	
    return 0;
}

int  strTrimSpace(char *pcResult, const char *pcSource, int maxlength)
{
    assert(pcResult != NULL);
    assert((pcSource != NULL) && (strlen(pcSource) <= maxlength));
	
    /*delete the head space&TAB */
    int i = 0;
    //char source[20];
    //strcpy(source, pcSource);
	
    while (((32 == (pcSource[i])) || (9 == (pcSource[i]))) && (i < strlen(pcSource)))
        i++;
	
    /*delete the tail space&TAB&'\r' */
    int j = strlen(pcSource) - 1;
	
    while (((32 == pcSource[j]) || (9 == pcSource[j]) || ('\r' == pcSource[j])) && (j >= 0))
        j--;
	
    /*save result*/
    int k = 0;
	
    for (k = 0;k <= j - i;k++)
        pcResult[k] = pcSource[i+k];
	
    pcResult[k] = '\0';
	
    return 0;
}

int strGetSection(char *pcResult, const char *pcSource, int maxlength)
{
    int i;
    int len;
	
	
    assert(pcResult != NULL);        assert((pcSource != NULL) && (strlen(pcSource) <= maxlength));
	
    if (strlen(pcSource) > 2)
    {
        int l = strlen(pcSource);
        int len = l - 1;
		
        if ((pcSource[0] == SECTION_START_FLAG) && (pcSource[len] == SECTION_END_FLAG))
        {
            for (i = 0;i < len - 1;i++)
                pcResult[i] = pcSource[i+1];
			
            pcResult[i] = '\0';
			
            //printf("result is %s\n", pcResult);
            char temp[maxlength+1];
			
            memset(temp, 0x00, maxlength + 1);
			
            strcpy(temp, pcResult);
			
            strTrimSpace(pcResult, temp, maxlength);
			
            len = strlen(pcSource);
			
            //printf("sec len is %d \n", len);
            if (pcResult[0] != '\0')
                return 0;
        }
    }
	
    return -1;
}

int addKey(const char *secName, const char *keyName, const char *keyValue, const linelink head)
{
    assert(((head != NULL) && (secName != NULL)) && ((keyName != NULL) && (keyValue != NULL)));
	
    linelink ptr = locateSection(head, secName);
	
    if (ptr == NULL)
        ptr = addSection(head, secName);
	
    if (ptr == NULL)
        return -1;
    else
    {
        linelink t = (linelink)malloc(sizeof(linenode));
        assert(t != NULL);
		
        t->nType = 2;
		
        t->pcName = (char *)malloc(sizeof(char) * (strlen(keyName) + 1));
        memset(t->pcName, 0x00, sizeof(char)*(strlen(keyName) + 1));
        strcpy(t->pcName, keyName);
		
        t->pcValue = (char *)malloc(sizeof(char) * (strlen(keyValue) + 1));
        memset(t->pcValue, 0x00, sizeof(char)*(strlen(keyValue) + 1));
        strcpy(t->pcValue, keyValue);
		
        t->pcComment = NULL;
		
        t->next = ptr->next;
        ptr->next = t;
		
        return 0;
    }
}

int  fReadLine(FILE *fp, char *buffer)
{
    int  i = 0;
	
    if (fgets(buffer, MAX_LINE_LENGTH, fp) == NULL)
    {
        i = strlen(buffer);
		
        if (feof(fp) != 0)
        {
            if (i == 0) return -1;          /* EOF */
        }
        else return -2;                         /* error */
    }
	
    i = strlen(buffer);
	
    if (i > 0 && (buffer[i-1] == '\n'))
        buffer[--i] = '\0';
	
    return i;
}

linelink addSection(const linelink head, const char *secName)
{
    assert((head != NULL) && (secName != NULL));
	
    int nType = 1;
    linelink t = (linelink)malloc(sizeof(linenode));
    assert(t != NULL);
    t->nType = nType;
    t->pcName = NULL;
    t->pcValue = NULL;
    t->pcComment = NULL;
    t->next = NULL;
	
    linelink ptr = head;
	
    while (ptr ->next != NULL)
        ptr = ptr -> next;
	
    t->pcName = (char *)malloc(sizeof(char) * (strlen(secName) + 1));
	
    memset(t->pcName, 0x00, sizeof(char)*(strlen(secName) + 1));
	
    strcpy(t->pcName, secName);
	
    t->nType = nType;
	
    ptr->next = t;
	
    ptr = t;
	
    return ptr;
	
}

int strGetKeyAndValue(char *pcKey, char *pcValue, const char *pcSource, int maxlength)
{
    assert(pcValue != NULL);
    assert(pcKey != NULL);
    assert((pcSource != NULL) && (strlen(pcSource) <= maxlength));
	
    char temp[maxlength+1];
    memset(temp, 0x00, maxlength + 1);
	
    char keyTemp[maxlength+1];
    char valueTemp[maxlength+1];
	
    memset(keyTemp, 0x00, maxlength + 1);
    memset(valueTemp, 0x00, maxlength + 1);
    /*locate the index of KEY_FLAG*/
    int i = 0;
	
    while ((KEY_FLAG != pcSource[i]) && (i < strlen(pcSource)))
        i++;
	
    /*get key name*/
    int j = 0;
	
    for (j = 0;j < i;j++)
        keyTemp[j] = pcSource[j];
	
    keyTemp[j] = '\0';
	
    strcpy(temp, keyTemp);
	
    //printf("key is %s\n", temp);
    strTrimSpace(keyTemp, temp, maxlength);
	
    if (keyTemp[0] == '\0')
        return -1;
	
    /*get key value*/
    for (j = i + 1;j < strlen(pcSource);j++)
        valueTemp[j-i-1] = pcSource[j];
	
    valueTemp[j-i-1] = '\0';
	
    strcpy(temp, valueTemp);
	
    //printf("key is %s\n", temp);
    strTrimSpace(valueTemp, temp, maxlength);
	
#if 0
    if (valueTemp[0] == '\0')
    {
		bLn = true;  
        //return -1;  //masked by byl becase of string
    }
#endif    
	
    /*save result*/
    strcpy(pcKey, keyTemp);
	
    strcpy(pcValue, valueTemp);
	
    return 0;
}

void fCloseCfg(linelink head)
{
    linelink ptr = head;
	
    while (ptr != NULL)
    {
        linelink temp = ptr;
        ptr = ptr->next;
		
        if (temp->pcName != NULL) free(temp->pcName);
		
        if (temp->pcValue != NULL) free(temp->pcValue);
		
        if (temp->pcComment != NULL) free(temp->pcComment);
		
        free(temp);
    }
	
    head = NULL;
}

void fWriteCfg(char *filename, linelink head)
{
    assert(head != NULL);
	
    FILE *fp;
    linelink ptr = head;
	
    fp = fopen(filename, "w");
    assert(fp != NULL);
	
    while (ptr != NULL)
    {
        char buf[MAX_LINE_LENGTH+1];
        memset(buf, 0x00, MAX_LINE_LENGTH + 1);
		
        int i = 0;
        int j = 0;
		
        if (ptr->nType == 1)
        {
            buf[i++] = SECTION_START_FLAG;
			
            for (j = 0;j < strlen(ptr->pcName);j++)
                buf[i++] = ptr->pcName[j];
			
            buf[i++] = SECTION_END_FLAG;
			
            if (ptr->pcComment != NULL)
            {
                buf[i++] = '\t';
                buf[i++] = COMMENT_FLAG;
				
                for (j = 0;j < strlen(ptr->pcComment);j++)
                    buf[i++] = ptr->pcComment[j];
            }
			
            buf[i] = '\0';
        }
        else if (ptr->nType == 2)
        {
			//                        buf[i++]='\t';
			
            for (j = 0;j < strlen(ptr->pcName);j++)
                buf[i++] = ptr->pcName[j];
			
			//                        buf[i++]=' ';
            buf[i++] = KEY_FLAG;
			
			//                        buf[i++]=' ';
			
            if (NULL != ptr->pcValue)
            {
                for (j = 0;j < strlen(ptr->pcValue);j++)
                    buf[i++] = ptr->pcValue[j];
            }
			
            if (ptr->pcComment != NULL)
            {
                buf[i++] = '\t';
                buf[i++] = COMMENT_FLAG;
				
                for (j = 0;j < strlen(ptr->pcComment);j++)
                    buf[i++] = ptr->pcComment[j];
            }
			
            buf[i] = '\0';
        }
        else
        {
            if (NULL != ptr->pcComment)
            {
                buf[i++] = COMMENT_FLAG;
				
                for (j = 0;j < strlen(ptr->pcComment);j++)
                    buf[i++] = ptr->pcComment[j];
            }
			
            buf[i] = '\0';
        }
		
        if(i != 0){
        	fputs(buf, fp);

        	if (i < 1 || '\n' != buf[i-1])
        		fputs("\n", fp);
        }
        ptr = ptr->next;
		
		//                if((ptr!=NULL)&&(ptr->nType==1))
		//                      fputs("\n", fp);
    }
	
    fclose(fp);
}


int WINAPI SsmGetRTPCatchPort(int ch)
{
	if ((ch >= 0) && (ch < SGW_IP_CH_NUM))
	{
		PCH_INFO pChInfo = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
		PCRtpFwd pRtpFwd = &g_RtpFwdArr[pChInfo->octid][ch];
		return pRtpFwd->usRemotePort; //需要返回master所用的rtp端口号
	}
	else
	{
		return -1;
	}
}

//设置网卡驱动向外部转发功能，参数：转发IP通道号，远端mac地址，本端转发网口，远端ip地址，来话远端端口，去话远端端口，本端地址，来话本端端口，去话本端端口，转发标记（0：不转发 1：转发来话 2：转发去话 3：转发来去话）
int WINAPI SsmSetForwardFlag(int ch,PUCHAR pRemoteMac,int nLocalEth,char* szRemoteIP,int nRemotePortIn,int nRemotePortOut,char* szLocalIP,int nLocalPortIn,int nLocalPortOut,int nForwardFlag)
{
	char szSyslog[256];

	if ((ch >= 0) && (ch < SGW_IP_CH_NUM))
	{
		PCH_INFO pChInfo = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
		PCRtpFwd pRtpFwd = &g_RtpFwdArr[pChInfo->octid][ch]; //找到当前通道所用的转发结构体，该操作必须在绑定好oct之后。

		//pRtpFwd->usPort //这个就是IP通道-OCT通道将要使用的RTP本地端口号，减去startport就是index！rtcp暂时不考虑转发！
		unsigned short start_port = get_start_port(eth_IP_map[0].ip); //都一样，就用eth0的吧
		int nIndex = pRtpFwd->usPort - start_port;
		struct ioc_set_forward set_forward;
		set_forward.index = nIndex;
		memcpy(set_forward.RemoteMac, pRemoteMac,6);
		set_forward.LocalEth = nLocalEth;
		set_forward.RemoteIP = inet_addr(szRemoteIP);
		set_forward.RemotePortIn = nRemotePortIn;
		set_forward.RemotePortOut = nRemotePortOut;
		set_forward.LocalIP = inet_addr(szLocalIP);
		set_forward.LocalPortIn = nLocalPortIn;
		set_forward.LocalPortOut = nLocalPortOut;
		set_forward.ForwardFlag = nForwardFlag;

		int fd = open("/dev/net_dev", O_RDONLY);
		if (fd < 0){
			printf("open dev errro: %d, line %d\n", errno, __LINE__);
			sprintf(szSyslog, "open dev fail! \n");
			write_syslog(1, szSyslog);
			return -1;
		}
		ioctl(fd, IOC_SET_FORWARD, &set_forward);
		close(fd);

		return 1;
	}
	else
	{
		return -1;
	}
}


//设置网卡驱动Srtp加密功能 
//base64解码后的key send
//发送srtp流的ssr，可以从上层获取吧？
//base64解码后的key recv
//0：关闭srtp加密，释放资源 1：开启srtp加密，申请资源)
int SetSrtpFlag(int ch, int suite, char *key_send, int key_send_len, unsigned int ssrc_send, char *key_recv, int key_recv_len, int srtp_flag)           
{
	char szSyslog[256];

	if ((ch >= 0) && (ch < SGW_IP_CH_NUM))
	{
		PCH_INFO pChInfo = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
		PCRtpFwd pRtpFwd = &g_RtpFwdArr[pChInfo->octid][ch]; //找到当前通道所用的转发结构体，该操作必须在绑定好oct之后。

		//pRtpFwd->usPort //这个就是IP通道-OCT通道将要使用的RTP本地端口号，减去startport就是index！rtcp暂时不考虑转发！
		unsigned short start_port = get_start_port(eth_IP_map[0].ip); //都一样，就用eth0的吧
		int nIndex = pRtpFwd->usPort - start_port;
		struct ioc_set_srtp set_srtp;
		set_srtp.index = nIndex;
		set_srtp.suite = suite;
		memcpy(set_srtp.key_send, key_send, key_send_len);
		set_srtp.key_send_len = key_send_len;
		set_srtp.ssrc_send = ssrc_send;
		memcpy(set_srtp.key_recv, key_recv, key_recv_len);
		set_srtp.key_recv_len = key_recv_len;
		set_srtp.srtp_flag = srtp_flag;


		int fd = open("/dev/net_dev", O_RDONLY);
		if (fd < 0){
			printf("open dev errro: %d, line %d\n", errno, __LINE__);
			sprintf(szSyslog, "open dev fail! \n");
			write_syslog(1, szSyslog);
			return -1;
		}
		ioctl(fd, IOC_SET_SRTP, &set_srtp);
		close(fd);

		return 1;
	}
	else
	{
		return -1;
	}
}
//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：TcpIp.h
//摘    要：
//


//*******************************************************************************
//修改记录：
// 1、增加客户端向服务器消息：CLIENT_SsmReset复位请求
//  标记：by xxb,for SS7 客户端非法退出,通道不可用,2003.04.16
//
//  2.  标记：wangjiang for cPCI 2003.4.23
//  增加对SHD-30/60/120A-CT/CPCI SHT-16B-CT/CPCI卡以及热插拔的支持。
//*******************************************************************************

// appended by cxg for multi-DPC,2002.04.02  ++++START++++
#define MAX_LINKperSET 16        // MTP3支持的每个链路组内最大链路数

#define MAX_LINKSET  48
#define MAX_SS7LINK  MAX_LINKperSET*MAX_LINKSET  // MTP3支持的每个链路组内最大链路数


//#define MAX_DPC   16        //modified by mengjin for 16DPC,2005.10.9
#define MAX_DPC   48
// appended by cxg for multi-DPC,2002.04.02  ++++END++++

#define MAX_SS7_CLIENT 20

#define L2SENDMSUBUF 48
#define L2RCVMSUBUF  12

#define MTP3_L23R_LIMIT 512

#define MTP3_L23R_BUF  32768
//#define MTP3_L23R_DISABLE MTP3_L23R_BUF-MTP3_L23R_LIMIT
//#define MTP3_L23R_ENABLE MTP3_L23R_BUF-MTP3_L23R_LIMIT/2
#define MTP3_L23R_DISABLE MTP3_L23R_LIMIT*3 //added by xxb, for 流控频繁, 2005.02.02
#define MTP3_L23R_ENABLE MTP3_L23R_LIMIT*5 //added by xxb, for 流控频繁, 2005.02.02

#define MTP3_L23C_BUF 65535
#define MTP3_L32_BUF 512
#define MTP3_L34_BUF 512


#define MTP3_L43_BUF  32768
//#define MTP3_L43_DISABLE MTP3_L43_BUF-1024
//#define MTP3_L43_ENABLE  MTP3_L43_BUF-256
#define MTP3_L43_DISABLE MTP3_L23R_LIMIT*3 //added by xxb, for 流控频繁, 2005.02.02
#define MTP3_L43_ENABLE  MTP3_L23R_LIMIT*5 //added by xxb, for 流控频繁, 2005.02.02

#define SSM_C2T_BUF   32768
//#define SSM_C2T_DISABLE  SSM_C2T_BUF-1024
//#define SSM_C2T_ENBLE  SSM_C2T_BUF-512
#define SSM_C2T_DISABLE  MTP3_L23R_LIMIT*3 //added by xxb, for 流控频繁, 2005.02.02
#define SSM_C2T_ENBLE  MTP3_L23R_LIMIT*5 //added by xxb, for 流控频繁, 2005.02.02

#define MAX_L2MsuCnt 8
#define MAX_L2ByteCnt 80
#define MAX_L4MSUITEM 20

#define MASTER_IPID 0
#define SLAVE_IPID 1
#define SERVER_IPID 0X7F

#define LINK_IPID 100

typedef BOOL (*TCPIPMSGHANDLER)(UCHAR , WORD , WORD, PVOID);

#define MAX_SS7_EVENT 11
enum
{
    SOCKET_CONNECTED        , // SOCKET事件：与GW2的SOCKET连接成功
    SOCKET_DISCONNECTED     , // SOCKET事件：与GW2的SOCKET连接断开
    SOCKET_RCVMSG           , // SOCKET事件：收到消息
    E_TIMER                 , // 定时器事件：每8毫秒一次
    E_APP_SwitchCmd         , // 用户命令：网关切换
    E_APP_ServerClose  , // 用户命令：关闭服务器

    E_GW_PauseL4SendMsu     , // 网关命令：PauseL4SendMsu
    E_GW_TestClntRxPathEmpty, // 网关命令：TestClntRxPathEmpty
    E_GW_PauseSs7Link       , // 网关命令：PauseSs7Link
    E_GW_Switch             , // 网关命令：Switch 消息
    E_GW_EmrgSwitch         , // 网关命令：GW_EmgSwitch消息

    E_APP_CloseClient  , // SSM层命令：准备关闭客户端

    E_APP_StopBoard   , //add by wangjiang for cPCI 2003.4.23
    E_APP_StartBoard  , //add by wangjiang for cPCI 2003.4.23
    E_LINKSTATE_CHANGED,  // 信令链路同步状改变事件, append by xxb,2003.06.11.
};

enum
{
    MTP3_CmdFromL3ToL2,
    MTP3_MsuFromL3ToL2,
    MTP3_L3ToL4Msu,

    CLIENT_SsmReady,
    CLIENT_SsmExit,
    CLIENT_MsuFromL4ToL3,

    SS7LNK_LinkReady,
    SS7LNK_LinkExit,
    SS7LNK_Ss7LinkSync,
    SS7LNK_EnableMtp3SendL2Msu,//...........10

    SS7LNK_DisableMtp3SendL2Msu,
    SS7LNK_L2ToL3ChoMSU,
    SS7LNK_L2ToL3RcvMSU,
    SS7LNK_L2StatusToL3,
    SS7LNK_L2ErrCodeToL3,

    SYSCMD_FILLMSU,
    ERROR_RcvInvalidTupCic,
    ERROR_UndefinedClientCic,

//+++START+++ appended by cxg for double-gateway
    GW_ServerState,    // 来自GW2消息
    GW_QuerySwitch,    // 来自GW2“启动网关切换”消息...20
    GW_Switch,     // 来自GW2“网关切换”消息
    GW_EmrgSwitch,    // 来自GW2“网关紧急切换”消息

    //added by ouyang 2002.9.13
    GW_MTP3Info,                // 来自GW2“MTP3信息”消息
    GW_MTP3InfoAck,                // 来自GW2“MTP3信息”消息

    GW_SwitchSuccess,           // 来自GW2“切换成功”消息
    GW_Master,                  // 来自GW2“是主服务器”消息
    GW_Slave,                   // 来自GW2“是从服务器”消息
//    GW_QueryBufferEmpty,        // 来自GW2“询问客户端缓冲是否为空”
//   GW_QueryBufferEmptyAck,     // 来自GW2“询问客户端缓冲为空证实”

    GW_SwitchAck,    // 来自GW2“网关切换证实”消息
    GW_QuerySwitchAck,   // 来自GW2“启动网关切换”消息
    GW_NULL,     // 客户端没有消息需要发送.........30
    GW_PauseSs7Link,   // 网关 -> 客户端：“暂停信令链路”消息
    GW_PauseL4SendMsu,   // 网关 -> 客户端：“暂停客户端L4发送”消息
    GW_PauseL4SendMsuAck,  // 网关 -> 客户端：“暂停客户端L4发送证实”消息
    GW_TestClntRxPathEmpty,  // 网关 -> 客户端：“客户端L4接收通路测试”消息
    GW_TestClntRxPathEmptyAck, // 网关 -> 客户端：“客户端L4接收通路测试证实”消息
//+++END+++ appended by cxg for double-gateway

    SERVER_SsmReadyAck,
    SERVER_SsmExitAck,
    SERVER_DpcOpc,
    SERVER_TUPCicPcmNo,
    SERVER_DisableClientTcpipSend,//......................40
    SERVER_EnableClientTcpipSend,
    SERVER_DisableL4SendMsu,
    SERVER_EnableL4SendMsu,
    SERVER_MTP3OK,
    SERVER_MTP3Unusuable,

    SERVER_DisableL2SendMsu,
    SERVER_EnableL2SendMsu,
    SERVER_LinkReadyAck,

    SERVER_Close,
    SERVER_CloseAck,

    MNTR_LinkStatusChange,//.....................50
    MNTR_RcvMsgOnUndefinedLink,

    SERVER_LinkLogoutAck,

    CLIENT_TUPCicPcmNoAckError,//.....................54

    //added by ouyang for  double-gateway 2002.10.15
    GW_Sync,
    GW_SetMasterError,
    GW_SetSlave,
    GW_SetSlaveAck,
    GW_SetSlaveFail,
    GW_SetSlaveOK,//.....................60

    CLIENT_SsmReset,//Added by xxb,for SS7 客户端非法退出,通道不可用,2003.04.22
    CONNECT_Sync,
    CONNECT_SyncAck,

    SERVER_ISUPCicPcmNo,
    CLIENT_ISUPCicPcmNoAckError,//.....................54

    SERVER_SpCodeLen,//added by ouyang for Ss7支持14点码,2003.10.21

    SLTM_NOACK_ERR, // Added by xxb, for SS7支持发送SLTM,2004.02.06
    SERVER_MTP2LinkStatus,
    SERVER_MaxLink,
    GW_SyncAck,
    CLIENTID_COOKIE,
    CLIENTID_COOKIE_ACK,

	SYSLOG_LEVEL_CHANGE,//修改syslog日志等级
	MSU_RECORD_CONTROL,

	WEB_DisplayL32Msu,//web界面显示msu消息的命令
	WEB_DisplayL23Msu,
	WEB_ShowDPCOPC,
	WEB_ShowSNT,
	WEB_ShowSNM,
	WEB_AutoTranslate,
};

//added by ouyang for gw2 switch 2002.9.13
enum
{
    NoSwitch,      //没有切换操作
    SwitchReady,   //准备切换
    SwitchStart,   //开始切换
    SwitchWaitClient,//等待客户端切换成功，对主服务器
    SwitchClientOK,//客户端切换成功，对主服务器

    SwitchWaitMTP3,
    SwitchMTP3OK,
    SwitchSuccess, //切换成功

//下面是处理冲突的几个状态
    Collision,
    CollisionFail,
};


#pragma pack(1)

typedef union tagIP
{

    struct
    {
DWORD dwA: 8;
DWORD dwB: 8;
DWORD dwC: 8;
DWORD dwD: 8;
DWORD dwE: 8;
    }field;

    DWORD dwIp;
}IP, *PIP;


typedef struct  tagIPPORT
{
    IP Ip;
    DWORD Port;
}IPPORT, *PIPPORT; //by wy for multiport

typedef struct tagTCP_MSG_HEAD
{
    UCHAR  ucType;
    UCHAR  ucPara;
}TCP_MSG_HEAD, *PTCP_MSG_HEAD;

#define TCPHEAD    sizeof(TCP_MSG_HEAD)
#ifndef MAX_SS7MSUBYTES
#define MAX_SS7MSUBYTES 274
#endif
#define TCPIPMSGLEN   MAX_SS7MSUBYTES+TCPHEAD+2 + 200 //added +2 by xxb,for MSU>=274 stack overrun,2004.04.30

typedef struct tagTCP_MSG
{
    UCHAR  ucType;
    UCHAR  ucPara;
    UCHAR  ucMsu[MAX_SS7MSUBYTES + 2 + 200];//added +2 by xxb,for MSU>=274 stack overrun,2004.04.29
}TCP_MSG, *PTCP_MSG;

#define MAX_TCPIP_SEND_QUEUE 600

typedef struct tagSEND_MSGBUFER
{
    WORD   wOutPos;
    WORD   wInPos;
    WORD   wMsgLen[MAX_TCPIP_SEND_QUEUE];
    UCHAR   ucMsg[MAX_TCPIP_SEND_QUEUE][TCPIPMSGLEN];
}SEND_MSGBUFER, *PSEND_MSGBUFER;

#define MAX_TCPIP_RCV_QUEUE 600

typedef struct tagMSGBUFER
{
    WORD   wOutPos;
    WORD   wInPos;
    WORD   wMsgLen[MAX_TCPIP_RCV_QUEUE];
    UCHAR   ucMsg[MAX_TCPIP_RCV_QUEUE][TCPIPMSGLEN];
}RCV_MSGBUFER, *PRCV_MSGBUFER;


typedef struct tagSYSCMDQUEUE
{
    UCHAR  ucCmdType;
    UCHAR  ucLocalPcmNo;
    UCHAR  ucTs;
    UCHAR  ucData;
}SYSCMDQUEUE, *PSYSCMDQUEUE;

#pragma pack()




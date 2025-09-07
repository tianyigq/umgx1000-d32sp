//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：Ss7Server.h
//摘    要：7号信令服务器端变量声明
//

//*******************************************************************************
//修改记录:
// 1.   标记：wangjiang for cPCI 2003.4.23
//  增加对SHD-30/60/120A-CT/CPCI SHT-16B-CT/CPCI卡以及热插拔的支持。
//*******************************************************************************

#define MAX_TUP_PCM  128

//+++START+++ appended by cxg for double-gateway
#define C_TIMER_1s 1000/8
#define C_TIMER_3s 3000/8


#define MIN_FREE_TCP_ITEM 10

enum
{
    FLAG_SET,
    FLAG_WAIT_ACK,
    FLAG_DONE,
};

//服务器状态：
#define MAX_SS_STATE 10
enum
{
    SS_DetectGW,
    SS_SLAVE,
    SS_MASTER,
    SS_WAITACK_QuerySwitch,  //等待GW2应答“启动网关切换证实”消息
    SS_WAIT_PauseL4SendMsu,  //等待所有客户端停发L4消息
    SS_WAIT_Mtp3TxBufEmpty,  //等待MTP3的发送缓冲区L43、L32 为空
    SS_WAIT_PauseLink,   //所有信令链路暂停
    SS_WAIT_Mtp3RxBufEmpty,  //等待本机MTP3的L23、L34发送缓冲区为空
    SS_WAIT_ClntRxPathEmpty, //等待L34→TCPIP→C4R通路上的所有缓冲区为空
    SS_WAIT_CloseServerAck,  //等待客户端应答“服务器关闭证实”消息
};


//客户端状态：
#define MAX_SC_STATE 7
enum
{
    SC_DISCONNECTED,
    SC_CONNECTED,
    SC_ACTIVE,
    SC_WAIT_PauseL4SendMsuAck,
    SC_WAIT_TestClntRxPathEmptyAck,
    SC_WAIT_PauseSs7LinkAck,
    SC_WAIT_SwitchAck,
};




//+++END+++ appended by cxg for double-gateway

//#pragma pack(1)
#pragma pack(0)

typedef struct tagTUP_ROUTER
{
    UCHAR ucIpId;
    UCHAR ucLocalPcmNo;
    WORD cic_start;
    WORD cic_end;
}TUP_ROUTER, *PTUP_ROUTER;


typedef struct tagSS7LINK
{

    // 信令链路物理位置
    UCHAR  ucIpId;   // 信令链路所在客户端的IP地址编号
    UCHAR  ucLocalPcmNo; // 信令链路所在客户端的本地PCM链路编号

    // 信令链路在链路组中的位置
    int   nLinkSetNo;  // 信令链路所在链路组编号
    int   nIndexInSet; // 信令链路在链路组中的序号

    // 信令链路状态
    BOOL  bActive;
    int   nStep;
    BOOL  bMtp3OK;   // appended by cxg for multi-DPC,2002.04.02
    BOOL  bEnTxL2Msu;
    BOOL  bEnL2SendMsu;
    WORD  wTxL2MsuFreeSpace;

    WORD  wCurFSN;
    MTP2_STATUS OldMtp2Status;
    FIFO_QUEUE Q_L2Status;
    BOOL  bQ_L2StatusOK;

    L3CMD  OldL3Cmd; // appended by cxg for multi-DPC,2002.04.02

// WORD  wFreeBytesC2T; // masked by cxg for multi-DPC,2002.04.02
    UCHAR  ucLinkSync;
    DWORD  dwSendMsuCnt;
    DWORD  dwRcvMsuCnt;
    DWORD  dwRcvChoMsuCnt;

    BOOL  bChangingOver; //是否正在倒换，用于热插拔控制。add by wangjiang for cPCI 2003.4.23
    DWORD  dwSLTMCount; //Added by xxb, for SS7支持发送SLTM,2004.02.06
    UCHAR  ucSLTM_NoAckErr; //Added by xxb, for SS7支持发送SLTM,2004.02.06
	BOOL  bOpcDpcGot;	//是否已获取dpc opc
	int			nSpCodeLen;	//SC-5048,ss7 link with different sp code len
}SS7LINK, *PSS7LINK;

typedef struct tagLINKSET
{
    BOOL  bMtp3OK;
    int   nMaxLink;
    int   nOkLinkCnt;   // appended by cxg for multi-DPC,2002.04.02
    int   nArSs7LinkIndex[MAX_LINKperSET];

    int   nDpcIndex;
    SPC   Opc;
    DWORD  dwOpc;
}LINKSET, *PLINKSET;

typedef struct tagDPC
{
    SPC   Dpc;
    DWORD  dwDpc;

    int   nMaxRouter;
    int   nLinkSetNo[MAX_LINKSET];

    int   nLinkSet1Backup[MAX_LINKSET];
    int   nSTPDpc[2];
    int   nLinkSetNo1[MAX_LINKSET];

    BOOL  bEnL4SendMsu;
    BOOL  bMtp3OK;
    BOOL  bMtp3StateChanged;

    TUP_ROUTER TupRtr[MAX_TUP_PCM]; // appended by cxg for multi-DPC,2002.04.02

    int   nMaxIsupRtr;
    TUP_ROUTER IsupRtr[MAX_TUP_PCM]; // added by ouyang for isup,2003.9.20

}DPC, *PDPC;



typedef struct tagSS7CLIENT
{
    BOOL bUseMMF;
    IP Ip;
    DWORD   Port;

    BOOL bActive;
    BOOL bEnTcpipClientSend;

    WORD wTcpFreeItem;

// WORD wTcpRBuf;     // masked by cxg for multi-DPC,2002.04.02
// WORD wTcpTBuf;     // masked by cxg for multi-DPC,2002.04.02

    UCHAR ucIpId;      //append for double-gateway
    UCHAR ucState;     //append for double-gateway
    UCHAR ucSendMsgType;    //append for double-gateway

    UCHAR ucSendServerCloseFlag;


// FIFO_QUEUE Q_S4T;   // masked by cxg for multi-DPC,2002.04.02
// BOOL  bQ_S4OK;  // masked by cxg for multi-DPC,2002.04.02
// WORD wS4TFreeBytes;  // masked by cxg for multi-DPC,2002.04.02
    FIFO_QUEUE Q_S4T[MAX_DPC];   // appended by cxg for multi-DPC,2002.04.02
    BOOL  bQ_S4OK[MAX_DPC];  // appended by cxg for multi-DPC,2002.04.02

    FIFO_QUEUE Q_S4SysCmd;
    BOOL  bSysCmdQueueOK;
    UCHAR ucGWState;
}SS7CLIENT, *PSS7CLIENT;


typedef struct tagSERVER_INFO
{
// SPC   Dpc;  // masked by cxg for multi-DPC,2002.04.02
    DWORD  dwDpc;

    SPC   Opc;
    DWORD  dwOpc;

    IP   Ip;

    IP   SlaveIp;    //append for double-gateway
    BOOL  bMaster;    //append for double-gateway
    DWORD  dwMaxWatchdog;   //append for double-gateway
    BOOL  bGw2Connected;   //append for double-gateway
    BOOL  bDblGtwy;    //append for double-gateway
    UCHAR  ucState;    //append for double-gateway
    DWORD  dwTimeCnt;    //append for double-gateway
    int   nGwSwitchResult;  //append for double-gateway

    int  nMaxSs7Link;   // appended by cxg for multi-DPC,2002.04.02
    UCHAR  ucMaxSs7LinkOkCnt;  // appended by cxg for multi-DPC,2002.04.02
    UCHAR  ucMaxClient;
    UCHAR  ucMaxLinkSet;
    UCHAR  ucMaxDpc;

    UCHAR  ucMaxUP_Dpc; //Appended by xxb,for beijing stp,2003.9.12

    UCHAR  ucTUPRouterIpId;
    UCHAR  ucISUPRouterIpId;
    UCHAR  ucSCCPRouterIpId;
    UCHAR  ucDUP1RouterIpId;
    UCHAR  ucDUP2RouterIpId;
    BOOL  bEnDisplayL23Msu;
    BOOL  bEnDisplayL32Msu;

    int   nSpCodeLen;

// WORD  wL43;     // masked by cxg for multi-DPC,2002.04.02
// WORD  wL34;     // masked by cxg for multi-DPC,2002.04.02
    BOOL  bConfigSTP;
    UCHAR  ucSubService; // added by xxb, for Ss7子业务字段可配置,2005.02.28
	BOOL	bAutoGetDPCOPC;	//add by pgy for auto get dpc opc

	//////////////////////////////////////add for 3064
	BOOL bEnableLink; // add for 3064
	BOOL bPeerMTP3OK;
	IP   IpSelf;		//add for 3064
	IP   IpRemote[20];	//add for 3064
	int  nMaxRemote;	//add for 3064
	WORD wCicPcmStart[20];
	WORD wCicPcmEnd[20];


}SERVER_INFO, *PSERVER_INFO;

#pragma pack()

//服务器流量控制数据结构定义
#define MAX_S4_MSU  2000


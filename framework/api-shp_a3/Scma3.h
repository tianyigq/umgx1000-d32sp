//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：SCMa3.h
//摘    要：Ssm与ShCtiConfig.exe配置程序进行通信的消息定义
//


//*******************************************************************************
//修改记录:
// 1.   标记：wangjiang for cPCI 2003.4.23
//  增加对SHD-30/60/120A-CT/CPCI SHT-16B-CT/CPCI卡以及热插拔的支持。
//*******************************************************************************


enum
{
    SCM_STARTDEVICE = 0, //ShCtiConfig send to shp_a3, to start device
    SCM_STOPDEVICE = 1,  //ShCtiConfig send to shp_a3, to stop device
    SCM_STARTEDOK = 2,  //shp_a3 send to ShCtiConfig, start device ok
    SCM_STOPPEDOK = 3,  //shp_a3 send to ShCtiConfig, stop device ok
    SCM_A3STOPPING = 4,  //shp_a3 send to ShCtiConfig, A3准备关闭
    SCM_CLIENTRUN = 5,  //ShCtiConfig send to shp_a3, SHCTICONFIG已经开启，A3可以发板卡的初始消息.
};
#ifdef OS_UNIX
#define HS_CSR_INS   0x0080
#define HS_CSR_EXT   0x0040
#define CPCI_IOC_MAGIC  'P'
#define CPCI_EXT_LOO    _IO(CPCI_IOC_MAGIC,  0)
#define CPCI_USR_MONITOR_THREAD_WAKEUP _IO(CPCI_IOC_MAGIC, 1)
#define CPCI_IOC_MAXNR 2

typedef struct  CPCI_MSG_ITEM
{
    unsigned char  busnr;
    unsigned char  slotnr;
    unsigned short status;
    unsigned int   serialnum;
    unsigned char  AppBId;
    ULONG         jeffies;
    int  wp;
}CPCI_MSG_ITEM_T, *PCPCI_MSG_ITEM_T;

#endif



#pragma pack(1)

typedef struct tagSCM_MSG
{
    UCHAR  ucCom;
    UCHAR  ucBoardId;
    UCHAR  ucBoardModel;
    DWORD  dwSerialNo;
    UCHAR  ucBus;  //板卡所在总线号 //add by wangjiang for cPCI 2003.4.23
    UCHAR  ucDevice; //板卡所在槽号  //add by wangjiang for cPCI 2003.4.23
}SCM_MSG, *PSCM_MSG;


#define SCMMSGLEN   sizeof(SCM_MSG)

#define MAX_SCM_RCV_QUEUE 100

typedef struct tagSCMMSGBUFER
{
    WORD   wOutPos;
    WORD   wInPos;
    WORD   wMsgLen[MAX_SCM_RCV_QUEUE];
    UCHAR   ucMsg[MAX_SCM_RCV_QUEUE][SCMMSGLEN];
}SCM_MSGBUFER, *PSCM_MSGBUFER;


//add by wangjiang for cPCI 2003.4.23---begin
enum
{
    S_HS_A3_INIT,    //初始状态
    S_HS_WAIT_FOR_STOP_DEVICE, //等待停止板卡消息
    S_HS_STOP_BOARD,   //正在停止板卡
    S_HS_WAIT_FOR_START_DEVICE, //等待启动板卡消息
    S_HS_WAIT_FOR_CLOSE_SS7, //等待关闭SS7
    S_HS_PREPARE_TO_START_BOARD,//准备启动板卡
    S_HS_WAIT_FOR_STARTED_OK, //等待启动板卡结束
};

#ifdef _SCMA3_CPP
#define SCMA3_CPP
#else
#define SCMA3_CPP extern
#endif


SCMA3_CPP void SetHotSwapStep(int nBId, UCHAR ucStep);
//add by wangjiang for cPCI 2003.4.23---end

#pragma pack()

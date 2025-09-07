
/******************************************************************************\
 Copyright  2003  Hangzhou Synway Digital Information Technology Co.,Ltd.
       All Rights Reserved.;

 文件名称:

  DL_CtrlConstDef.h (DataLinkControlConstantDefinition.h)


 摘要信息:

  以下的代码声明(Declaration)和定义(Definition)一些必要的常量。这些常量将用以
 标示应用程序(ISDN L2 Data Link Trace Application)执行中必要的判断(Judgement)、
 错误(Error)、结果(Result)、区域(Area)。

  包括10个声明部分。


 修订纪录:
  初版发行:    J.K. Shi   Jul-15-2003

\******************************************************************************/


/* 1.初始化常量定义 (Initialize Constant Definition) */

//错误代码初始化 (Error Code Initialize)
const BYTE INIT_DL_ERRORCODE    =  0x0f;

//DLPI初始化 (DLPI Initialize)
const BYTE INIT_DLPI_NON_USED    =  0x00;
const BYTE INIT_DLPI_USERSIDE    =  0x00;
const BYTE INIT_DLPI_SAPI     =  0x00;
const BYTE INIT_DLPI_TEI     =  0x00;
const BYTE INIT_DLPI_CMD_RESP    =  0x00;

//数据链路状态初始化 (Data Link Status Initialize)
const BYTE INIT_DL_STATUS     =  0x00;
const WORD INIT_DL_TIMER     =  0x0000;

//接收/发送序号初始化
const BYTE INIT_DL_SEND_NO     =  0x00;
const BYTE INIT_DL_RECEIVE_NO    =  0x00;

//数据链路使用标识
const BYTE INIT_DL_NON_USED     =  0x00;

//Frame类型初始化定义
const BYTE INIT_DL_FRAME     =  0xe7;

//L2字段的长度
const BYTE INIT_DL_LENGTH     =  0x00;
const BYTE INIT_DL_CONFIRM     =  0x00;

//输出ErrorCode初始化
const BYTE INIT_OUT_ERRORCODE    =  0x30;


/* 2. 使用状态定义 (DL or DLPI Used Falg) */

const BYTE DLPI_NON_USED     =  0x00;
const BYTE DLPI_USING      =  0x01;
const BYTE DL_NON_USED      =  0x00;
const BYTE DL_USING       =  0x01;

const BYTE DL_CONFIRM      =  0x01;
const BYTE DL_NON_CONFIRM     =  0x00;

/* 3. 定时器值定义 (Timer Value Define) */

const WORD T_DL_T200      =  0x007f;  //1s
const WORD T_DL_T203      =  0x04ff;  //10s


/* 4. 数据链路状态定义 (Data Link Status Define) */

const BYTE S_DL_TEI_UNASSIGN    =  0x01;
const BYTE S_DL_TEI_ASSIGNED    =  0x04;
const BYTE S_DL_MUTIFRAME     =  0x07;
const BYTE S_DL_DISCONNECT     =  0x0f;

const BYTE S_T1_READY      =  0x80;
const BYTE S_T1_NOT_READY     =  0x81;
const BYTE S_T1_DISC      =  0x87;

/* 5. 错误代码定义细节(Error Code Definition Detail) */

//消息错误(1-------,其中1111----保留)
const BYTE INVALID_PROTOCOL     =  0xaf;  //无效的协议鉴别语
const BYTE LESS_LEN       =  0xae;  //数据序列长度太短
const BYTE INVALID_ADDR_EXT     =  0xad;  //无效的地址扩展位(0)

//处理过程错误(0111---- ~ 1001----)

const BYTE T1_DISCONNECT     =  0x8f;  //T1断线
const BYTE INVALID_FRAME     =  0x75;  //无效的Frame
const BYTE INVALID_SAPI      =  0x74;  //无效的SAPI
const BYTE RESERVED_SAPI     =  0x73;  //保留的SAPI
const BYTE UNEXPECT_SAPI     =  0x72;  //不期望的SAPI值
const BYTE NO_FOUND_TEI      =  0x71;  //没有发现TEI
const BYTE FOUNDED_TEI      =  0x70;  //发现TEI

const BYTE NON_I_FRAME      =  0x0a;  //非I Frame

//成功完成
const BYTE SUCCEED       =  0x00;  //成功


/* 9. 发送方向设定 (Send Direct Setting) */
const BYTE S_USERSIDE      =  0x00;
const BYTE S_NETSIDE      =  0x01;


/* 18.控制应用常量定义 (Control Constant Definition) */

//Call Number Max Length
const BYTE MAX_DL_NUM      =  0x80;

//const BYTE MAX_DL_GROUP      =  0x10;
//const BYTE MAX_DL_GROUP						=  0x20;   //modified by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
const BYTE MAX_DL_GROUP						=  0x40;	//modified by jyp for sc-2063, 2008.12.09


/* 19.DWORD类型长度定义 (DWORD type Length Define) */
const int DWSIZE       =  0x04;

//T1状态全局变量定义

typedef struct tagT1Status
{
    BYTE  ucT1Status;
    BYTE        ucOldT1Status;
    WORD  wT1Timer;
} T1STATUS, *PT1STATUS;

T1STATUS T1Status[MAX_DL_GROUP];




/* 20. T1 系统参数控制 () */
const WORD MAX_RETRY      =  0x0a00;
const WORD MAX_RESEND      =  0x07ff;
const WORD T_T1_RETRY      =  0x0a00;  //8ms * 125 * 20 =20s
const WORD T_T1_RESEND      =  0x07ff;  //8ms * 125 * 15 =15s
const WORD T_T1_NORMAL      =  0x0000;

/* 29.数据链路的结构定义 (Data Link Structure Definition) */

//数据链路标示结构定义

typedef struct tagDLPI
{
    BYTE  ucDLPI_Used;
    BYTE  ucUserSide;
    BYTE  ucSAPI;
    BYTE  ucTEI;
    BYTE  ucCmd_Resp;
} DLPI, *PDLPI;

//数据链路状态及定时器定义

typedef struct tagDLStatus
{
    BYTE  ucStatus;
    WORD  wTimer;
} DLSTATUS, *PDLSTATUS;

//数据链路控制结构定义
//typedef struct tagDLControl
//{
// BYTE
//}

//数据链路结构定义

typedef struct tagDataLink
{
    BYTE  ucDL_Used;
    BYTE  ucDL_Frame;
    WORD  wL2_Len;
    BYTE  ucConfirmed;
    DLPI  dlpi;
    DLSTATUS DLStatus;
    BYTE  ucSend_No;
    BYTE  ucReceive_No;
	
	//以消息序号处理iframe.
	BYTE		ucSendLast_No;
	BYTE		ucReceiveNo; //临时变量.
} DATALINK, *PDATALINK;

PDATALINK pDataLinker[MAX_DL_GROUP][MAX_DL_NUM];

//DATALINK DataLinker[MAX_DL_GROUP][MAX_DL_NUM];




/******************************************************************************\
 Copyright  2003  Hangzhou Synway Digital Information Technology Co.,Ltd.
       All Rights Reserved.;

 文件名称:

  CtrlConstDef.h (ControlConstantDefinition.h)


 摘要信息:

  以下的代码声明(Declaration)和定义(Definition)一些必要的常量。这些常量将用以
 标示应用程序执行中必要的判断(Judgement)、错误(Error)、结果(Result)、区域(Area)。

  包括10个声明部分。


 修订纪录:
  初版发行:    J.K. Shi   Jun-04-2003
  2nd发行:    J.K. Shi   Jun-25-2003
   1. 增加初始化定义常量


\******************************************************************************/


/* 1.初始化常量定义 (Initialize Constant Definition) */

//链路使用状态标志
const BYTE INIT_LINKER_NON_USED    =  0x00;

//(未定义的)消息类型
const BYTE INIT_RESVERD_MSG     =  0xae;

//呼叫号码初始化
const BYTE INIT_CN_NON_USED     =  0x00;
const BYTE INIT_CN_NUM      =  0x00;
const BYTE INIT_CN_NUM_LEN     =  0x00;
const BYTE INIT_CN_SUBADDR     =  0x00;
const BYTE INIT_CN_SUBADDR_LEN    =  0x00;
const BYTE INIT_CN_NON_COMPLETE    =  0x00;

//呼叫参考初始化
const BYTE INIT_CR_NON_USED     =  0x00;
const BYTE INIT_CR_FLAG      =  0xff;
const BYTE INIT_CR_LEN      =  0xff;
//const BYTE INIT_CR_VALUE     =  0xff;   //modify by JKS for 巴西监控fixbug
const WORD INIT_CR_VALUE     =  0xffff;   //add by JKS for 巴西监控fixbug
const BYTE INIT_CR_CIRCUIT     =  0xff;

//呼叫状态初始化
const BYTE INIT_CS_NON_USED     =  0x00;
const BYTE INIT_CS_NULL      =  0x00;
const DWORD INIT_CS_TIMER_NULL    =  0x00;

//通路选择初始化
const BYTE INIT_CH_NON_USED     =  0x00;
const BYTE INIT_CH_SELE      =  0xff;
const BYTE INIT_CH_EXCL      =  0xff;
const BYTE INIT_CH_NUM      =  0x00;
const BYTE INIT_CH_FLAG      =  0xff;
const BYTE INIT_CH_LEN      =  0x00;

//原因(结果)初始化
const BYTE INIT_CC_NON_USED     =  0x00;
const BYTE INIT_CC_NULL      =  0x0f;

//错误(结果)初始化
const BYTE INIT_EC_NON_USED     =  0x00;
const BYTE INIT_EC_NULL      =  0x0f;

//偏移量初始化
const BYTE INIT_OFFSET      =  0xff;

//链路号码初始化
const BYTE INIT_LINKER_NO     =  0xef;



/* 5. 错误代码定义细节(Error Code Definition Detail) */

//消息错误(1-------,其中1111----保留)
const BYTE INVALID_PROTOCOL     =  0xef;  //无效的协议鉴别语
const BYTE LESS_LEN       =  0xee;  //消息长度太短
const BYTE INVALID_CFSPARE     =  0xed;  //无效的消息空白段(0000)
const BYTE INVALID_CFLEN     =  0xec;  //无效的呼叫参考长度
const BYTE INVALID_CALLREF     =  0xeb;  //无效的呼叫参考
const BYTE INVALID_SEQU      =  0xe9;  //无效的消息序列
const BYTE OVERLAP_ELEMENT     =  0xe7;  //重复的信息单元
const BYTE MISSING_MUST      =  0xe6;  //必选单元丢失
const BYTE INVALID_MUST      =  0xe5;  //无效的必选单元
const BYTE UNRECOG_ELEMENT     =  0xe4;  //不识别的信息单元
const BYTE INVALID_OPT      =  0xe3;  //无效的可选单元
const BYTE UNEXPECT_MSG      =  0xe2;  //不期望的消息
const BYTE TEMP_FAILURE      =  0xe1;  //临时故障
const BYTE UNRECOG_MSG      =  0xe0;  //不识别的消息编码

//处理消息错误(0011---- ~ 0111----)
const BYTE NO_INSERT_CRV     =  0x34;  //不能增加CRV
const BYTE MAXLINKER_OVER     =  0x33;  //最大链路数溢出
const BYTE DUMMY_CALL      =  0x32;  //虚呼叫
const BYTE FOUNDED_CRV      =  0x31;  //发现CRV
const BYTE NO_FOUND_CRV      =  0x30;  //没有发现CR

//可忽略的错误
const BYTE UNKNOW_PROC      =  0x10;  //未知的处理,eg未处理的消息

//成功完成
const BYTE SUCCEED       =  0x00;  //成功


/* 7.(处理)链路使用标志定义 (Linker Used Flag Definition) */
const BYTE LINKER_NONUSE     =  0x00;
const BYTE LINKER_USING      =  0x01;
const BYTE CALLNUM_NONUSE     =  0x00;
const BYTE CALLNUM_USING     =  0x01;
const BYTE CALLREF_NONUSE     =  0x00;
const BYTE CALLREF_USING     =  0x01;
const BYTE CHANNEL_NONUSE     =  0x00;
const BYTE CHANNEL_USING     =  0x01;
const BYTE CALLSTATUS_NONUSE    =  0x00;
const BYTE CALLSTATUS_USING     =  0x01;
const BYTE CAUSECODE_NONUSE     =  0x00;
const BYTE CAUSECODE_USING     =  0x01;
const BYTE ERRORCODE_NONUSE     =  0x00;
const BYTE ERRORCODE_USING     =  0x01;


/* 8.呼叫参考标记定义 (Call Reference Flag Definition) */
const BYTE MSGFLAG_SRC      =  0x00;
const BYTE MSGFLAG_DEST      =  0x80;


/* 9.消息传递方向定义 (Call Reference Flag Definition) */
const BYTE MSG_DIRECT_UP     =  0x00;
const BYTE MSG_DIRECT_DOWN     =  0x01;


/* 10.呼叫状态常量定义 (Call Status Definition) */
const BYTE S_CALL_NULL      =  0x80;   //空闲
const BYTE S_CALL_INITIATED     =  0x81;   //起始
const BYTE S_CALL_ALERTING     =  0x87;   //振铃
const BYTE S_CALL_ACTIVE     =  0x8a;   //通话
const BYTE S_CALL_HANGUP     =  0x9e;   //挂机

// add for fixed Spy-System by JK Shi, 2005.04.28"
const BYTE S_CALL_UNSURECALL    =  0x9f;
// add for fixed Spy-System by JK Shi, 2005.04.28"

/* 11.呼叫状态定时器 (Call Status Timer) */
const WORD TIMER_INITIATED     =  0x03ff;   //8s(4s)
const WORD TIMER_ALERTING     =  0x7000;   //220s(180s)
const WORD TIMER_HANGUP      =  0x0fff;   //33s(30s)
const WORD TIMER_NULL      =  0x00000000;


/* 18.控制应用常量定义 (Control Constant Definition) */

//Call Number Max Length
const BYTE MAX_NUM_LENGTH     =  0x30;  //最大长度21
const BYTE MAX_SUBADDR_LENGTH    =  0x15;

const BYTE MAX_LINKER_NUM     =  0x80;
const BYTE MAX_NUM_MAP      =  0x05;

//const BYTE MAX_LINKER_GROUP     =  0x10;
//const BYTE MAX_LINKER_GROUP					=  0x20;     //modified by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
const BYTE MAX_LINKER_GROUP					=  0x40;	//modified by jyp for sc-2063, 2008.12.09

/* 19.消息的结构定义 (Message Structure Definition) */

//呼叫参考结构定义

typedef struct tagCallRefInfo
{
    BYTE  ucCallRef_Used;
    WORD  ucCallRef_Value;
    BYTE  ucCallRef_Len;
    BYTE  ucCallRef_Flag;
    BYTE  ucCircuit_No;
} CALLREFINFO, *PCALLREFINFO;

//呼叫号码结构定义

typedef struct tagCallNumInfo
{
    BYTE  ucCallNum_Used;
	BYTE  ucCalling_Num_Type;
    BYTE  ucCalling_Num_Len;
    BYTE  ucCalling_Num[MAX_NUM_LENGTH];
    BYTE  ucCalling_SubAddr_Len;
    BYTE  ucCalling_SubAddr[MAX_SUBADDR_LENGTH];
    BYTE  ucSend_Complete;
	BYTE  ucCalled_Num_Type;
    BYTE  ucCalled_Num_Len;
    BYTE  ucCalled_Num[MAX_NUM_LENGTH];
    BYTE  ucCalled_SubAddr_Len;
    BYTE  ucCalled_SubAddr[MAX_SUBADDR_LENGTH];


	BYTE		ucConnect_Len;
	BYTE		ucConnect_Num[MAX_NUM_LENGTH];
} CALLNUMINFO, *PCALLNUMINFO;

//通路信息结构定义

typedef struct tagChannelInfo
{
    BYTE  ucChannel_Used;
    BYTE  ucExclusive;
    BYTE  ucChannel_Sele;
    BYTE  ucNum_Map_Flag;
    BYTE  ucNum_Map_Len;
    BYTE  ucNum_Map[MAX_NUM_MAP];

    // add for fixed Spy-System by JK Shi, 2005.04.28
    BYTE  ucSpyPend_Ch;
    // add for fixed Spy-System by JK Shi, 2005.04.28
} CHANNELINFO, *PCHANNELINFO;

//呼叫状态结构定义

typedef struct tagCallStatus
{
    BYTE  ucCallStatus_Used;
    BYTE  ucCall_Status;
    WORD  wCall_Timer;
} CALLSTATUS, *PCALLSTATUS;

//(呼叫过程)错误代码定义

typedef struct tagErrorCode
{
    BYTE  ucErrorCode_Used;
    BYTE  ucError_Code;
} ERRORCODE, *PERRORCODE;

//(呼叫过程)原因代码定义

typedef struct tagCauseCode
{
    BYTE  ucCauseCode_Used;
    BYTE  ucCause_Code;
} CAUSECODE, *PCAUSECODE;

// add for fixed Spy-System by JK Shi, 2005.04.28"

typedef struct tagCallRefInfoBAK
{
    BYTE  ucCallRef_Used;
    WORD  ucCallRef_Value;
    BYTE  ucCallRef_Len;
    BYTE  ucCallRef_Flag;
    BYTE  ucCircuit_No;
    BYTE  ucUsed;
} CRIBAK, *PCRIBAK;

typedef struct tagCallNumInfoBAK
{
    BYTE  ucCallNum_Used;
    BYTE  ucCalling_Num_Len;
    BYTE  ucCalling_Num[MAX_NUM_LENGTH];
    BYTE  ucCalling_SubAddr_Len;
    BYTE  ucCalling_SubAddr[MAX_SUBADDR_LENGTH];
    BYTE  ucSend_Complete;
    BYTE  ucCalled_Num_Len;
    BYTE  ucCalled_Num[MAX_NUM_LENGTH];
    BYTE  ucCalled_SubAddr_Len;
    BYTE  ucCalled_SubAddr[MAX_SUBADDR_LENGTH];
} CNIBAK, *PCNIBAK;

// add for fixed Spy-System by JK Shi, 2005.04.28"

//链路结构定义

typedef struct tagLinker
{
    BYTE    ucLinker_Used;
	BYTE				ucMsg_Direct;
    BYTE    ucMsg_Type;
    CALLREFINFO   CallRefInfo;
    CALLNUMINFO   CallNumInfo;
    CHANNELINFO   ChannelInfo;
    CALLSTATUS   CallStatus;
    CAUSECODE   CauseCode;
    ERRORCODE   ErrorCode;

    // add for fixed Spy-System by JK Shi, 2005.04.28"
    CRIBAK    CRIBak;
    CNIBAK    CNIBak;
    // add for fixed Spy-System by JK Shi, 2005.04.28"

    int     bUseT1;  //added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14

} LINKER, *PLINKER;

#ifdef _SPYISDN_CPP
#define SPYISDN_CPP
#else
#define SPYISDN_CPP extern
#endif

SPYISDN_CPP PLINKER pLinker[MAX_LINKER_GROUP][MAX_LINKER_NUM];

//SPYISDN_CPP LINKER Linker[MAX_LINKER_GROUP][MAX_LINKER_NUM];

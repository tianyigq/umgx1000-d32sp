
/******************************************************************************\
 Copyright  2003  Hangzhou Synway Digital Information Technology Co.,Ltd.
       All Rights Reserved.;

 文件名称:

  ISDNConstDef.h (ConstantDefinition.h)


 摘要信息:

  以下的代码声明(Declaration)和定义(Definition)一些必要的常量或结构。这些
 类型将用以标示 "ISDN 用户-网络" 接口中 "第三层呼叫控制技术规范(Q.931)" 描述
 的状态(State)、消息(Message)、信息单元(Information Element,IE)以及信息单元的
 在消息体的排列顺序。

  包括5个声明部分。


 修订纪录:
  初版发行:    J.K. Shi   May-28-2003
  2nd发行:    J.K. Shi   Jun-13-2003
   1. 补充定义信息单元的编码(参考欧标ETS1923,日标JT-Q.931,德标)


\******************************************************************************/


/* 1. 状态描述 (State Declarate)*/

//用户侧呼叫状态
//用于呼出呼叫
const BYTE U0      =  0x00; //Null
const BYTE U1      =  0x01; //Call Initiated
const BYTE U2      =  0x02; //Overlap Send
const BYTE U3      =  0x03; //Overlap Call Proceed
const BYTE U4      =  0x04; //Call Delivered

//用于呼入呼叫
const BYTE U6      =  0x06; //Call Present
const BYTE U7      =  0x07; //Call Received
const BYTE U8      =  0x08; //Connect Request
const BYTE U9      =  0x09; //Incoming Call Proceed
const BYTE U25      =  0x19; //Overlap Received

//用于呼入呼出
const BYTE U10      =  0x0a; //Active
const BYTE U11      =  0x0b; //Disconnect Request
const BYTE U12      =  0x0c; //Disconnect Indi
const BYTE U15      =  0x0f; //Suspend Request
const BYTE U17      =  0x11; //Resume Request
const BYTE U19      =  0x13; //Release Request


/* 5. 消息的协议鉴别语 (Protocol Discriminator)*/
const BYTE PROTOCOL_INDI   =  0x08;


/* 8. 消息类型 (Message Type)*/

//呼叫建立消息(Call Establishment Messages) Code Format: 000-----
const BYTE ALERTING     =  0x01;
const BYTE CALL_PROC    =  0x02;
const BYTE PROGRESS     =  0x03;
const BYTE SETUP     =  0x05;
const BYTE CONNECT     =  0x07; //Only Called User Send
const BYTE SETUP_ACK    =  0x0d;
const BYTE CONNECT_ACK    =  0x0f; //Network Send

//用于信息信息阶段(Call Information Phase Messages) Code Format: 001-----
const BYTE USER_INFO    =  0x20; //User Information; Not Offered
const BYTE SUSPEND_REJ    =  0x21;
const BYTE RESUME_REJ    =  0x22;
const BYTE HOLD      =  0x24; //Not Offered
const BYTE SUSPEND     =  0x25;
const BYTE RESUME     =  0x26;
const BYTE HOLD_ACK     =  0x28; //Not Offered
const BYTE SUSPEND_ACK    =  0x2d;
const BYTE RESUME_ACK    =  0x2e;
const BYTE HOLD_REJ     =  0x30; //Not Offered
const BYTE RETRIEVE     =  0x31; //Not Offered
const BYTE RETRIEVE_ACK    =  0x33; //Not Offered
const BYTE RETRIEVE_REJ    =  0x37; //Not Offered

//用于呼叫清除(Call Clearing Messages) Code Format: 010-----
const BYTE DISCONNECT    =  0x45;
const BYTE RELEASE     =  0x4d;
const BYTE RELEASE_COM    =  0x5a;
const BYTE RESTART     =  0x46; //Global Call;
const BYTE RESTART_ACK    =  0x4e; //Global Call;

//其他消息(Miscellaneous Messages) Code Format: 011-----
const BYTE SEGMENT     =  0x60; //Segment; Not Offered
const BYTE FACILITY     =  0x62; //Facility; Not Offered
const BYTE REGISTER     =  0x64; //Register; Not Offered
const BYTE NOTIFY            =  0x6e;
const BYTE STATUS_ENQ     =  0x75;
const BYTE CONGEST_CTRL    =  0x79; //Congestion Control; Not Offered
const BYTE INFORMATION       =  0x7b;
const BYTE STATUS     =  0x7d;

const BYTE NON_MSG_TYPE    =  0xa5; //Resverd

/* 9.消息的信息单元 (Information Element;IE) */

//单字节IE编码(Single Octet Information Elements)  Code Format:1-------
const BYTE SEND_COMP    =  0xa1;
const BYTE MORE_DATA    =  0xa0;
const BYTE SHIFT     =  0x90; //Range: 1001----
const BYTE RESERVED     =  0x80; //Range: 1000----
const BYTE CONGEST_LVL    =  0xb0; //Range: 1011----
const BYTE REPEAT_INDI    =  0xd0; //Range: 1101----

//可变长度IE编码(Variable Length Information Element)  Code Format:0-------
const BYTE SEGMENTE     =  0x00;
const BYTE BEARER     =  0x04; //2x12
const BYTE CAUSE     =  0x08; //4x32
const BYTE CALL_ID     =  0x10; //1x10
const BYTE CALL_STATE    =  0x14; //1x3
const BYTE CHANNEL_INDI    =  0x18; //4x34
const BYTE FACILITY_INDI   =  0x1c; //-x--
const BYTE PROGRESS_INDI   =  0x1e; //2x4

const BYTE NETWORK_SPEC    =  0x20; //???x4
const BYTE NOTIFY_INDI    =  0x27; //1x3
const BYTE DISPLAY     =  0x28; //1x82

const BYTE DATE_TIME    =  0x29; //1x8
const BYTE KEYPAD     =  0x2c; //1x34
const BYTE SIGNAL     =  0x34; //???x3, SIGNAL=0x34
const BYTE SWITCHHOOK    =  0x36; //-x--
const BYTE FEATURE_ACT    =  0x38; //-x--
const BYTE FEATURE_INDI    =  0x39; //-x--
const BYTE INFO_RATE    =  0x40; //-x--
const BYTE TRANSIT_DELY    =  0x42; //-x--
const BYTE DELAY_INDI    =  0x43; //-x--
const BYTE PACKET_BIN_PARA   =  0x44; //-x--
const BYTE PACKET_WIN_SIZE   =  0x45; //-x--
const BYTE PACKET_SIZE    =  0x46; //-x--
const BYTE CALLING_NUM    =  0x6c; //1x24
const BYTE CALLING_SUBADDR   =  0x6d; //1x23
const BYTE CALLED_NUM    =  0x70; //1x23
const BYTE CALLED_SUBADDR   =  0x71; //1x23
const BYTE REDIRECT_NUM    =  0x74; //-x--
const BYTE NETWORK_SEL    =  0x78; //???; Max Length Is Network Dependent
const BYTE RESTART_INDI    =  0x79; //1x3
const BYTE LOW_COMPATIBE   =  0x7c; //4x18
const BYTE HIGH_COMPATIBE   =  0x7d; //2x5
const BYTE USER_USER    =  0x7e; //1x131
const BYTE ESCAPE_EXT    =  0x7f; //???

/* 23. 信息单元名词编码定义(IE Coding Field Definition) */

//通路信息单元名词定义(Channel Information Element)
const BYTE INTERFACE_IMPLIC   =  0x00;
const BYTE BASE_INTERFACE   =  0x00;
const BYTE CH_EXCLUSIVE    =  0x08;
const BYTE CH_B1     =  0x01;
const BYTE CH_B2     =  0x02;
const BYTE CH_MAP     =  0x10;
const BYTE ONLY_BASE    =  0x80;

//(号码)发送完全信息单元名词定义(Send Complete Information Element)
const BYTE NUM_SEND_COMP   =  0x01;
const BYTE NUM_SEND_NON_COMP  =  0x00; //Addition

/******************************************************************************\
 Copyright  2003  Hangzhou Synway Digital Information Technology Co.,Ltd.
       All Rights Reserved.;

 文件名称:

  DL_ISDNConstDef.h (DataLinkConstantDefinition.h)


 摘要信息:

  以下的代码声明(Declaration)和定义(Definition)一些必要的常量或结构。这些
 类型将用以标示 "ISDN 用户-网络" 接口中 "第二层数据链路技术规范(Q.921)" 描述
 的状态(State)、原语(Atomic)、数据链路标识(Data Link Physical Identify,DLPI)
 以及原语的顺序。

  包括5个声明部分。


 修订纪录:
  初版发行:    J.K. Shi   Jul-15-2003

\******************************************************************************/


/* 1. 状态描述 (State Declarate)*/

/* 2. SAPI指示类型 (SAPI Indication Type) */
const BYTE Q931        =  0x00;
const BYTE X25        =  0x10;
const BYTE SAPI_ASSIGN      =  0x3f;


/* 3. Frame 格式类型 (Frame Format Type) */
//I Format
const BYTE I_FRAME       =  0x00;  //---- ---0

//S Format
const BYTE RR_FRAME       =  0x01;  //---- 00 01
const BYTE RNR_FRAME      =  0x05;  //---- 01 01
const BYTE REJ_FRAME      =  0x09;  //---- 10 01
const BYTE SREJ_FRAME      =  0x0d;  //---- 11 01

//U Format
const BYTE UI_FRAME       =  0x03;  //000- 00 11
const BYTE DISC_FRAME      =  0x43;  //010- 00 11
const BYTE UA_FRAME       =  0x63;  //011- 00 11
const BYTE FRMR_FRAME      =  0x87;  //100- 01 11
const BYTE DM_FRAME       =  0x0f;  //000- 11 11
const BYTE SABME_FRAME      =  0x6f;  //011- 11 11

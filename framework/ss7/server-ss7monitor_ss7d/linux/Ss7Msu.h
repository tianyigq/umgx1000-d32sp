//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：SS7Msu.h
//摘    要：7号信令MSU等变量有关声明
//

#ifndef  SS7MSU_H
#define  SS7MSU_H

#ifndef MAX_SS7MSUBYTES
#define MAX_SS7MSUBYTES 274
#endif

#define MSU_HEAD_LEN 7

#define MTP2CHOMSU  0
#define MTP2RCVMSU  1

#define UNDEFINED_CICPCM 0xffff
#define UNDEFINED_SS7LINKID 0xff

//--------------------------------------------
//------------ SS7: SIO definition ------------
//--------------------------------------------
// +++begin+++ modify by xxb, for Ss7子业务字段可配置,2005.02.28
#define SIO_SNM  0X00
#define SIO_SNT  0X01
#define SIO_SCCP 0X03
#define SIO_TUP  0X04
#define SIO_ISUP 0X05
#define SIO_DUP1 0X06
#define SIO_DUP2 0X07
// +++end+++ modify by xxb, for Ss7子业务字段可配置,2005.02.28
//--------------------------------------------
//------------ SNT: H1H0 definition ----------
//--------------------------------------------
#define SNT_SLTM 0X11
#define SNT_SLTA 0X21

//--------------------------------------------
//------------ TUP: H1H0 definition ----------
//--------------------------------------------

#define C_TUP_IAM  0x11 // Initial address message
#define C_TUP_IAI  0x21 // Initial address message with additional information
#define C_TUP_SAM  0x31 // Subsequent address message
#define C_TUP_SAO  0x41 // Subsequent address message with one signal

#define C_TUP_GSM  0x12 // General forward set-up information message
#define C_TUP_COT  0x32 // Continuity signal
#define C_TUP_CCF  0x42 // continuity-failure signal

#define C_TUP_GRQ  0x13 // General request message

#define C_TUP_ACM  0x14 // Address complete message
#define C_TUP_CHG  0x24 // Charging message

#define C_TUP_SEC  0x15 // Switching-equipment-congestion signal
#define C_TUP_CGC  0x25 // Circuit-group-congestion signal
#define C_TUP_NNC  0x35 // National-network-congestion signal
#define C_TUP_ADI  0x45 // Address incomplete signal
#define C_TUP_CFL  0x55 // Call-failure  signal
#define C_TUP_SSB  0x65    // Srbscriber-brsy  signal(electical)
#define C_TUP_UNN  0x75    // Unblocking-acknowledgement signal
#define C_TUP_LOS  0x85    // Line-out-of-service signal
#define C_TUP_SST  0x95    // Send-special-information tone signal
#define C_TUP_ACB  0xA5    // Access barred signal
#define C_TUP_DPN  0xB5    // Digital path notwork management message group
#define C_TUP_EUM  0xF5    // Extended unsuccessful backward setup information message

#define C_TUP_ANU  0x06    // Answer signal unqualified
#define C_TUP_ANC  0x16    // Answer signal charge
#define C_TUP_ANN  0x26    // Answer signal no charge
#define C_TUP_CBK  0x36    // Clear-back signal
#define C_TUP_CLF  0x46    // Clear-forward signal
#define C_TUP_RAN  0x56    // Reanswer signal
#define C_TUP_FOT  0x66    // Forward address mdssage
#define C_TUP_CCL  0x76    // Calling party clear signal

#define C_TUP_RLG  0x17    // Release-guard signal
#define C_TUP_BLO  0x27    // Blocking signal
#define C_TUP_BLA  0x37    // Blocking-acknowledgement signal
#define C_TUP_UBL  0x47    // 
#define C_TUP_UBA  0x57    // Unblocking-acknowledgement signal
#define C_TUP_CCR  0x67    // Continuity-failure signal
#define C_TUP_RSC  0x77    // Reset-circuit signal

#define C_TUP_MGB  0x18    // Maintenance oriented group blocking message
#define C_TUP_MBA  0x28    // Maintenance oriented group blockingacknowledgement message
#define C_TUP_MGU  0x38    // Maintenance oriented group unblocking message
#define C_TUP_MUA  0x48    // Maintenance oriented group unblocking message
#define C_TUP_HGB  0x58    // Hardware failure oriented group blocking message
#define C_TUP_HBA  0x68    // Hardware failure oriented group blocking-acknowlgement message
#define C_TUP_HGU  0x78    // Hardware failure oriented group blocking message
#define C_TUP_HUA  0x88    // Hardware failure oriented group unblocking-acknowledgement message
#define C_TUP_GRS  0x98    // GCircuit group reset message 
#define C_TUP_GRA  0xA8    // Circuit group reset-acknowledgement message
#define C_TUP_SGB  0xB8    // Software generated group blocking message
#define C_TUP_SBA  0xC8    // Software generated group blockingacknow 
#define C_TUP_SGU  0xD8    // Software generated group unblocking message
#define C_TUP_SUA  0xE8    // Sortware generated group unblocking-acknowledgement message

#define C_TUP_ACC  0x1A    // Automatic congestion control information message

#define C_TUP_MPM  0x2C    // Meter Pulse Message

#define C_TUP_OPR  0x1D    // Operator signal

#define C_TUP_SLB  0x1E    // Subscriber Local busy signal
#define C_TUP_STB  0x2E    // Subscriber toll busy signal

#define C_TUP_MAL  0x1F    // Malicious call identification signal


#pragma pack(1)

typedef struct tagMSU
{
    WORD wLength;
    UCHAR ucMsgBuf[MAX_SS7MSUBYTES];  // SIO=ucMsgBuf[0]，SIF=ucMsgBuf[1]…
}MSU, *PMSU;

typedef struct tagMTP2_STATUS
{
    WORD Link_Status;  //1: 业务中断 2: 初始定位 3: 已定位/准备好 4:已定位/未准备好 5: 开通业务
    WORD L2_Obstacle;  // 0:正常,1:非法BSNR,2:非法FIBR,4:T7超时
    WORD Poc_Obstacle;   // 0:正常 1:本机故障 2:远机故障 3:两机故障
    WORD LSC_Link_Error;  // 0:业务未开通  1:业务开通
    WORD CFSN;    // 对端发来的并被本端证实的最后消息的FSN
    WORD Error_Type;   // MTP2故障类型,0x0000:正常  0xff00:T6超时(远端拥塞超时)0xff01:L3发来停止命令  0xff02:T1超时(定位准备好,T1定时内未收到FISU)  0xff03:RC发来链路故障   0xff04:信号单元差错率过高  Oxff05:T7超时(消息证实延时超时)
    WORD Change_Move_Completed; //
}MTP2_STATUS, *PMTP2_STATUS;

typedef struct tagMTP3_STATUS
{
    WORD Link_interdicted; // 0:正常；1=阻断
    WORD processor;   // 0:正常 1:本机故障 2:远机故障 3:两机故障
}MTP3_STATUS, *PMTP3_STATUS;

typedef struct tagL3CMD
{
    WORD L3_L2_Indi;   // 低八位=1:启动MTP2  2:停止MTP2
    WORD L3_L2_Emergy;   // 低八位=0:取消紧急  1:标志紧急
    WORD L3_L2_Obstacle;  // 低八位=0:取消处理机故障  1:标志处理机故障
    WORD ChangeOver;   // =1：正常倒换开始； =0：倒换结束
    WORD EmergencyChangeOver; // =1：紧急倒换开始； =0：倒换结束
    WORD AFSN;     // 通知MTP2倒换开始的FSN编号
    WORD WATCHDOG;    //
}L3CMD, *PL3CMD;

typedef struct tagMTP2_ERRCODE
{
    WORD wLength;
    WORD wErrCode[64];
}MTP2_ERRCODE, *PMTP2_ERRCODE;


typedef struct tagSPC
{
    UCHAR  ucSp;
    UCHAR  ucSsa;
    UCHAR  ucMsa;
}SPC, *PSPC;

typedef struct tagMSU_HEAD
{
    UCHAR  ucSIO; // SIO field of SS7-MSU

    SPC   Dpc; // DPC: 24 bits
    SPC   Opc; // OPC: 24 bits
}MSU_HEAD, *PMSU_HEAD;

typedef struct tagTUP_HEAD
{
    UCHAR  ucSIO; // SIO field of SS7-MSU

    SPC   Dpc; // DPC: 24 bits
    SPC   Opc; // OPC: 24 bits
    WORD  wCic; // CIC: 16 bits(4:12)

    UCHAR  ucH1H0;  // H1:H0
}TUP_HEAD, *PTUP_HEAD;

typedef struct tagSNT_HEAD
{
    UCHAR  ucSIO; // SIO field of SS7-MSU

    SPC   Dpc; // DPC: 24 bits
    SPC   Opc; // OPC: 24 bits
    UCHAR  ucSlc;

    UCHAR  ucH1H0;  // H1:H0
    UCHAR  ucLength; // length pointer
    UCHAR  ucCode[15];
}SNT_HEAD, *PSNT_HEAD;

typedef struct tagSNT_HEADER
{
    UCHAR  ucSIO; // SIO field of SS7-MSU

    SPC   Dpc; // DPC: 24 bits
    SPC   Opc; // OPC: 24 bits
    UCHAR  ucSlc;

    UCHAR  ucH1H0;  // H1:H0
    UCHAR  ucLength; // length pointer
}SNT_HEADER, *PSNT_HEADER;

#pragma pack()
#endif //add by wy for linux transplant Wed May  5 13:14:37 CST 2004

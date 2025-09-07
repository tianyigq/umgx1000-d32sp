///////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////// SS1 DEFINITION //////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////

#define R2_MODE_BACKWARD 0
#define R2_MODE_FORWARD  1

#define SS1_AUTOCALL_DISABLE 0
#define SS1_AUTOCALL_IN   1
#define SS1_AUTOCALL_OUT  2

#define CAS_FWD_OCCUPY  0 //00
#define CAS_FWD_HANGUP  2 //10

#define CAS_BWD_IDLE  2 //10
#define CAS_BWD_ACK   3 //11
#define CAS_BWD_HANGUP  3 //11
#define CAS_BWD_PICKUP  1 //01

#define MFC_BKWD_A1   1 // 后向A1信号
#define MFC_BKWD_A2   2 // 后向A2信号
#define MFC_BKWD_A3   3 // 后向A3信号
#define MFC_BKWD_A4   4 // 后向A4信号
#define MFC_BKWD_A5   5 // 后向A5信号
#define MFC_BKWD_A6   6 // 后向A6信号

#define MFC_BKWD_KB1  1 //KD=1/2/6: 被叫用户空闲;         KD=3/4: 被叫用户空闲互不控制复原;
#define MFC_BKWD_KB2  2 //KD=1/2/6: 被叫用户市忙;         KD=3/4: 备用;
#define MFC_BKWD_KB3  3 //KD=1/2/6: 被叫用户长忙;         KD=3/4: 备用;
#define MFC_BKWD_KB4  4 //KD=1/2/6: 被叫用户忙或机键拥塞; KD=3/4: 机键拥塞;
#define MFC_BKWD_KB5  5 //KD=1/2/6: 被叫用户为空号;       KD=3/4: 被叫用户为空号;
#define MFC_BKWD_KB6  6 //KD=1/2/6: 备用;                 KD=3/4: 被叫用户空闲主叫控制复原;

#define MFC_FWD_ENDCALLERID 15 // 前向信号,表示结束主叫发送

#define MFC_TIMEOUT1  20
#define MFC_TIMEOUT2  21
#define MFC_WORKING   22

//add by JK Shi for LineSide-Protocol, 2004.12.14, begin
#define LS_CAS_NULL   0
#define LS_CAS_IDLE   1
#define LS_CAS_HANGUP  1
//modify by lgr for baxi lineside support flash
//#define LS_CAS_PICKUP  3
#define LS_CAS_PICKUP  2
//add by JK Shi for LineSide-Protocol, 2004.12.14, end
#define LS_CAS_PICKUPEx 3 //added by gaoliang for sc-3208 客户提供的协议需要我方在摘机的时候发cas的AB 11


//add by JK for 支持ASB, begin
#define ASB_CAS_NULL  0
#define ASB_CAS_IDLE  1
#define ASB_CAS_HANGUP  1
#define ASB_CAS_PICKUP  2
//add by JK for 支持ASB, end


//add by JK for sc-3686 支持vps
#define VPS_CAS_NULL		0
#define VPS_CAS_IDLE		1
#define VPS_CAS_HANGUP		1
#define VPS_CAS_PICKUP		3

//add by fangbo for OS-9275, 2016-12-19
#define HOTLINE_PROTOCOLTYPE  5



//+++begin+++ added by xxb, for 050513-new-销售部-支持巴西SS1,2005.10.10
/* R2 group I forward signals */
/* The meaning of these signals depends whether they are the first signal on
   an international circuit or not. */
#define R2_SIGI_1   0x1     /* First: Language digit - French */
/* Other: Digit 1 */
#define R2_SIGI_2   0x2     /* First: Language digit - English */
/* Other: Digit 2 */
#define R2_SIGI_3   0x3     /* First: Language digit - German */
/* Other: Digit 3 */
#define R2_SIGI_4   0x4     /* First: Language digit - Russian */
/* Other: Digit 4 */
#define R2_SIGI_5   0x5     /* First: Language digit - Spanish */
/* Other: Digit 5 */
#define R2_SIGI_6   0x6     /* First: Spare (language digit) */
/* Other: Digit 6 */
#define R2_SIGI_7   0x7     /* First: Spare (language digit) */
/* Other: Digit 7 */
#define R2_SIGI_8   0x8     /* First: Spare (language digit) */
/* Other: Digit 8 */
#define R2_SIGI_9   0x9     /* First: Spare (discriminating digit) */
/* Other: Digit 9 */
#define R2_SIGI_10  0xa     /* First: Discriminating digit */
/* Other: Digit 0 */
#define R2_SIGI_11  0xb     /* First: Outgoing half echo suppressor required */
/* Other: Operator code 11 */
#define R2_SIGI_12  0xc     /* First: No echo suppressor required */
/* Other: Operator code 12/request not accepted */
#define R2_SIGI_13  0xd     /* First: Test call indicator (call by ATE) */
/* Other: Code 13 (call to ATE) */
#define R2_SIGI_14  0xe     /* First: Incoming half echo suppressor required */
/* Other: Incoming half echo suppressor required */
#define R2_SIGI_15  0xf     /* First: Signal not used */
/* Other: End of pulsing (code 15) */

/* R2 group II forward signals */
#define R2_SIGII_1  0x1     /* National use - subscriber initiated call */
#define R2_SIGII_2  0x2     /* National use - priority call */
#define R2_SIGII_3  0x3     /* National use - maintenance equipment call */
#define R2_SIGII_4  0x4     /* National use - spare */
#define R2_SIGII_5  0x5     /* National use - operator initiated call */
#define R2_SIGII_6  0x6     /* National use - data transmission call */
#define R2_SIGII_7  0x7     /* Subscriber (or operator without forward
transfer facility) */
#define R2_SIGII_8  0x8     /* Data transmission call */
#define R2_SIGII_9  0x9     /* Subscriber with priority */
#define R2_SIGII_10 0xa     /* Operator with forward transfer facility */
#define R2_SIGII_11 0xb     /* Spare for national use */
#define R2_SIGII_12 0xc     /* Spare for national use */
#define R2_SIGII_13 0xd     /* Spare for national use */
#define R2_SIGII_14 0xe     /* Spare for national use */
#define R2_SIGII_15 0xf     /* Spare for national use */

/* R2 group A backward signals */
#define R2_SIGA_1   0x1     /* Send next digit (DNIS) (n+1) */
#define R2_SIGA_2   0x2     /* Send last but one digit (DNIS) (n-1) */
#define R2_SIGA_3   0x3     /* Address complete. Change to group B signals */
#define R2_SIGA_4   0x4     /* Congestion in national network */
#define R2_SIGA_5   0x5     /* Send calling party's category (+ ANI) */
#define R2_SIGA_6   0x6     /* Address complete. Charge. Set-up speech conditions */
#define R2_SIGA_7   0x7     /* Send last but two digits (DNIS) (n-2) */
#define R2_SIGA_8   0x8     /* Send last but three digits (DNIS) (n-3) */
#define R2_SIGA_9   0x9     /* Spare for national use */
#define R2_SIGA_10  0xa     /* Spare for national use */
#define R2_SIGA_11  0xb     /* Send country code indicator */
#define R2_SIGA_12  0xc     /* Send language or discriminating digit */
#define R2_SIGA_13  0xd     /* Send location of outgoing R2 international register */
#define R2_SIGA_14  0xe     /* Is an incoming half echo suppressor required? */
#define R2_SIGA_15  0xf     /* International exchange congestion */

/* R2 group B backward signals */
#define R2_SIGB_1   0x1     /* Spare for national use */
#define R2_SIGB_2   0x2     /* Subscriber transferred */
#define R2_SIGB_3   0x3     /* Subscriber line busy */
#define R2_SIGB_4   0x4     /* Congestion (encountered after change from
group A to group B). */
#define R2_SIGB_5   0x5     /* Vacant national number */
#define R2_SIGB_6   0x6     /* Subscriber line free - charge */
#define R2_SIGB_7   0x7     /* Subscriber line free - no charge */
#define R2_SIGB_8   0x8     /* Subscriber line out of order */
#define R2_SIGB_9   0x9     /* Spare for national use */
#define R2_SIGB_10  0xa     /* Spare for national use */
#define R2_SIGB_11  0xb     /* Spare for international use */
#define R2_SIGB_12  0xc     /* Spare for international use */
#define R2_SIGB_13  0xd     /* Spare for international use */
#define R2_SIGB_14  0xe     /* Spare for international use */
#define R2_SIGB_15  0xf     /* Spare for international use */

enum
{
    MFCR2_PROT_ALGERIA = 1,
    MFCR2_PROT_ARGENTINA,
    MFCR2_PROT_BAHRAIN,
    MFCR2_PROT_BOLIVIA,
    MFCR2_PROT_BRAZIL,
    MFCR2_PROT_CHILE,
    MFCR2_PROT_CHINA,
    MFCR2_PROT_COLOMBIA_LAND,
    MFCR2_PROT_COLOMBIA_CELL,
    MFCR2_PROT_CZECH,
    MFCR2_PROT_DEMO_CONGO,
    MFCR2_PROT_EGYPT,
    MFCR2_PROT_GHANA,
    MFCR2_PROT_HONDURAS,
    MFCR2_PROT_INDIA,
    MFCR2_PROT_INDONESIA,
    MFCR2_PROT_IRAQ,
    MFCR2_PROT_ITU,
    MFCR2_PROT_KOREA,
    MFCR2_PROT_KUWAIT,
    MFCR2_PROT_MALAYSIA,
    MFCR2_PROT_MEXICO,
    MFCR2_PROT_NIGERIA,
    MFCR2_PROT_PANAMA,
    MFCR2_PROT_PHILIPINNES,
    MFCR2_PROT_ROMANIA,
    MFCR2_PROT_SAUDI_ARABIA,
    MFCR2_PROT_SINGAPORE,
    MFCR2_PROT_THAILAND,
    MFCR2_PROT_VENEZUELA
};//+++end+++ added by xxb, for 050513-new-销售部-支持巴西SS1,2005.10.10

enum
{
    S_SENDMFC_IDLE,
    S_SENDMFC_WAIT_BWD_A,
    S_SENDMFC_WAIT_BWD_A_STOP
};


#pragma pack(1)

typedef struct tagSS1_OP
{
    BOOL  bEnHwOpSS1;
int   nNextMFCStat;
BOOL  bResetOnPendingKB5;

BOOL  bEnRxR2;
int   nRxR2Mode;
BYTE  btRxR2;

int   nTxR2Mode;
BYTE  btTxR2;

BYTE  btRxCAS;
BYTE  btTxCAS;

int   nSendMfcStep;
BOOL  bIsSendingKD;
BYTE  btSendMfcResult;

DWORD  dwTmtCnt;
}SS1_OP, *PSS1_OP;

//++START++ Added bu yxh for Ss1RcvCtrl, 2003.07.10
#define PREFIX_NOT_FOUND 65534
#define PREFIX_NOT_EXIST 65535
#define PREFIX_NOT_RULE  -1
#define SS1_MAX_PREFIX 16
#define MAX_PCM					256

typedef struct tagSS1_RULE
{
    UCHAR ucMaxPhoNum;
UCHAR ucPrefixLen;
UCHAR szPrefix[SS1_MAX_PREFIX];
BOOL bNeedCallerId;
}SS1_RULE, *PSS1_RULE;

//++END++ Added bu yxh for Ss1RcvCtrl, 2003.07.10

typedef struct tagSS1_CFG
{
    BYTE btCasCD;
DWORD dwMaxWaitMfcTime;
BOOL bMfcR2ToRxCallerIdBuf;

BYTE btSigKD;
BYTE btSigKA;
DWORD dwMaxWaitOccupyAckTime;
DWORD wSS1MaxWaitAutoDialAnswerTime; //for SS1_Ch only
DWORD dwMaxWaitKBTime;
char szTxCallerId[TxCallerIdBUFSIZE];
char szTxCallerIdPcm[MAX_PCM][TxCallerIdBUFSIZE];
BOOL bRepeatPhoNumOn1stR2bwdIsA5;

WORD wPcmSyncMask;  //appended by cxg for Ss1PcmSync->StateTrans, 2002.08.15
BOOL bAutoSendKB;
BYTE btSigKB;
DWORD dwMaxWaitSetKBTime;
DWORD dwMaxWaitKDTime;
int  nMfcLenCtrlPos;
int  nMfcLengthTable[10];
int  nCallerIdEnTable[10];

//++START++ Added by yxh for Ss1RcvCtrl, 2003.07.10
UCHAR  ucDefaultRcvPhoNumLen;  //缺省收号长度
BOOL    bNeedCallerId;    //定长收号时是否接收主叫
UCHAR  ucMaxPrefixLen;    //最长字冠长度
WORD  wMaxRule;     //接收规则总数
PSS1_RULE  pRule;      //接收规则指针
//++END++ Added by yxh for Ss1RcvCtrl, 2003.07.10

//Masked by xxb for 号码多位拦截 ,2003.2.26
//BOOL bEnPhoNumHoldup; // appended by cxg for 号码拦截(北京永锋),2002.04.30
//Added by xxb for 号码多位拦截 ,2003.2.26
unsigned char ucEnPhoNumHoldup; //取值范围: 0,1,2

int  nA1ToA3pWaitTime; // appended by cxg for 号码拦截(北京永锋),2002.04.30
int  nA3pTime;   // appended by cxg for 号码拦截(北京永锋),2002.04.30
BOOL bIsBlockSS1In;  //add by wangjiang for 大唐交换机无法解闭入中继外部闭塞命令（上海精伦） 2002.7.22

int     nToRingingDelayTime;//added by ouyang for ToRinging,2004.05.09

int  nSs1ProtocolType; //add by JK Shi for LineSide-Protocol, 2004.12.14
int  nLS_WaitPickup;  //add by JK Shi for LineSide-Protocol, 2004.12.14
int  nSendIdleState;  //add by JK Shi for LineSide-Protocol, 2004.12.14

//+++begin+++ added by xxb, for 050513-new-销售部-支持巴西SS1,2005.10.10
BYTE fwd_abcd_idle;
BYTE fwd_abcd_seize;
BYTE fwd_abcd_clear_fwd;

BYTE back_abcd_idle;
BYTE back_abcd_seize_ack;
BYTE back_abcd_answer;
BYTE back_abcd_clear_back;
BYTE back_abcd_blocking;

/* Group I signals. */
/*! \brief This is 0 (not supported) in some countries. */
BYTE group_i_end_of_DNIS;
BYTE group_i_end_of_ANI;
/*! \brief This is 0 (not supported) in some countries. */
BYTE group_i_end_of_ANI_restricted;

/* Group II signals. */
BYTE group_ii_xxx;

/* Group A signals. */
/*! \brief Request the next digit of the DNIS

    If no more DNIS is available the outgoing side may
    send an end of DNIS signal, or remain quiet until a
    timeout. This depends on the variant of MFC/R2 in use.
*/
BYTE group_a_send_next_DNIS_digit;
/*! \brief Request the last digit of the DNIS be repeated. */
BYTE group_a_send_previous_DNIS_digit;
/*! \brief This is the end of the transfer of numeric information. */
BYTE group_a_switch_to_group_ii;
BYTE group_a_network_congestion;
BYTE group_a_send_calling_party_category;
BYTE group_a_immediate_connect;
/*! \brief Request the DNIS digit 2 digits back be repeated.

    This is an ITU specified feature, but a number of variants
    do not support it.
*/
BYTE group_a_send_DNIS_digit_n_minus_2;
/*! \brief Request the DNIS digit 3 digits back be repeated.

    This is an ITU specified feature, but a number of variants
    do not support it.
*/
BYTE group_a_send_DNIS_digit_n_minus_3;
/*! \brief Restart sending DNIS from the first digit.

    This is not an ITU specified feature, but a number of
    countries use it.
*/
BYTE group_a_repeat_all_DNIS_digits;
/*! \brief The group A signal to request the next ANI digit. */
BYTE group_a_send_next_ANI_digit;
BYTE group_a_unassigned_number;

/* Group B signals. */
BYTE group_b_send_special_information_tone;
/*! \brief The group B signal to indicate the called line is busy. */
BYTE group_b_line_busy;
/*! \brief The group B signal to indicate the called line cannot be reached, due to
           network congestion. */
BYTE group_b_network_congestion;
/*! \brief The group B signal to indicate the called number is an unassigned number. */
BYTE group_b_unassigned_number;
/*! \brief The group B signal to indicate the called line is free, and a charged call
           will occur if the called party answers. */
BYTE group_b_line_free_charge;
/*! \brief The group B signal to indicate the called line is free, and a free call
           will occur if the called party answers. */
BYTE group_b_line_free_no_charge;
/*! \brief The group B signal to indicate the called line is out of order. */
BYTE group_b_line_out_of_order;

int  mfcr2_Protocol;
//+++end+++ added by xxb, for 050513-new-销售部-支持巴西SS1,2005.10.10

int  nRBSType;		//added by fw for SC-4588, 2010.4.21 
					//0:SS1 1:loop-start signaling 2:group-start signaling 3:loop-reverse-battery signaling

//added by lgr for sc-533 support lineside flash
int nFlashTime;
int  nLS_RingTimeout;//add by xxh for SC-5127. 2010.9.19
BOOL bSpySs1NoR2;	//add by pgy for OS-826. 支持特殊的SS1监控,没有R2,主叫以DTMF方式传递!

BYTE ucLSIdle;
BYTE ucLSPickup;
BYTE ucLSFlashStart;
BYTE ucLSFlashEnd;

int nSs1HotLine;     //add by fangbo for OS-9275, 2016-12-19    HotLine

}SS1_CFG, *PSS1_CFG;

#pragma pack()

#ifdef _SS1_CPP
SS1_CFG SS1Cfg;
#else
extern SS1_CFG SS1Cfg;
#endif

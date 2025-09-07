
#include "platform/compat.h"
extern "C"
{
#include "mcmmn/mFIFO.h"
}

#include "mcmmn/mISDN.h"
#include "event.h" // added by xxb,for 事件驱动,2004.05.14

#define MAX_PCM					256

#define UNDEFINED_LOCALPCMNO 0xff

//add by JK Shi for Isdn消息输出,begin
#define ISDN_MSG_BUF_SIZE  1024
#define ISDN_MSG_IDX_SIZE  64
#define ISDN_MSG_MAX_ITEM  31
//add by JK Shi for Isdn消息输出,end

enum
{
    PCM_INIT_ERROR,
    PCM_USABLE
};


#pragma pack(1)
#ifdef OS_UNIX

typedef struct _PCM_ALARM
{
    unsigned  int  PRBSC; //[04H:10H]
    unsigned  int  LEC; //LEC9-LEC0  E Bit Counter
    unsigned  int  LEFASC;//LEFAS7-LEFAS0
    unsigned  int  LBPVC; //LBPB15-LBPV0
    unsigned  int  LCC; //LCC9-LCC0
    unsigned  int  BERC; //Bit Erorr Rate Counter
    unsigned  int  LOFSC; //Loss of Sync
    unsigned  int  JAFC; //Loss of Sync
    unsigned  int   SLIP; //slip times
}__attribute__((packed))PCM_ALARM, *PPCM_ALARM;

#endif

typedef struct tagPCM_INFO
{
    int  nBId;
    int  nBPcm;
    int  nBCh[32];
    int  nState;

    WORD wCicPcm;
    WORD cic_start;
    WORD cic_end;
    int  nDpcIndex;

    DWORD dwEnableAutoCall;
    DWORD dwAutoCallDirection;
    DWORD dwRcvrMode;
    BOOL bTS16AsCircuit;
    int  nSSx;
    int  nSs7SignalingTS;
	int  nSs7MyCtrl;
    WORD wPcmLinkStatus;
    WORD wOldSs1SyncMask;

    DWORD dwSsmQueryLocalPCMBlockState; //仅用于DEBUGVIEW
    int  nSsmGetRemotePCMBlockStatus; //仅用于DEBUGVIEW
    int  wSsmGetPcmLinkStatus;   //仅用于DEBUGVIEW

    //ISDN专用变量区
    int   nDSS1LinkId;    //本PCM在 DSS1-NET/USER 模块中的编号。-1表示未设置
    UCHAR  ucSysSendIFrmBufFreeItem; //SYS侧存放来自DLL的发送消息队列的空余消息条数
    PFIFOQUEUE pQ_LapdToDss1Status;  //DLL侧存放从SYS(DSP)中收到的LAPD状态
    PFIFOQUEUE pQ_LapdToDss1RcvIFrm;  //DLL侧存放从SYS(LAPD)中收到的I-FRAME消息
    LAPDCMD  Dss1ToLapdCmd;    //用于ISDN消息监视
    LAPD_STATUS LapdToDss1Status;   //用于ISDN消息监视

    int   nSs7LinkInedx;

    WORD        wSpyPcmId;                 //added by ouyang for spy,2003.6.18
    UCHAR       ucFlag;     //added by ouyang for spy,2003.6.18

    int         nSs7_XUP;       //for isup;   0:tup; 1:isup //added by ouyang for isuo,2003.9.20

    EVENT_INFO PcmLinkStatusEvt; // added by xxb,for 事件驱动,2004.05.14
    EVENT_INFO LapdToDss1StatusEvt; // added by xxb,for 事件驱动,2004.05.14
    EVENT_INFO  RemotePCMBlockEvt; // added by xxb,for 事件驱动,2004.05.14
	EVENT_INFO  PCMBlockEvt; 

    UCHAR  ucDllRcvIFrmCount;
    //+++start+++ added by xxb,for 060628-bug-北京敏讯通-使用Isup协议，发现呼损率大,2006.9.15
    DWORD  dwSTUsed;
    WORD  wBeginRangeCnt;
    WORD  wStBeginRange[16];
    //+++end+++ added by xxb,for 060628-bug-北京敏讯通-使用Isup协议，发现呼损率大,2006.9.15


	WORD wMaxChOnPcm; //Add by pgy SC-3438 60b fj spy 31 voc,2009/08/26

#ifdef OS_UNIX

    PCM_ALARM alarm;
#endif

	WORD  wTimeCnt;		//add by JK, for sc-4107
	int nStartAppCh;	//added by netwolf for 数字网关分组方便
	int nEndAppCh;
}PCM_INFO, *PPCM_INFO;


//add by JK Shi for Isdn消息输出,begin

typedef struct
{
    BYTE bMsgIn[ISDN_MSG_BUF_SIZE];
    int  nMsgInWrite;
    int  nMsgIndexIn[ISDN_MSG_IDX_SIZE];
    int  nMsgIndexInRead;
    int  nMsgIndexInWrite;
    BYTE bMsgOut[ISDN_MSG_BUF_SIZE];
    int  nMsgOutWrite;
    int  nMsgIndexOut[ISDN_MSG_IDX_SIZE];
    int  nMsgIndexOutRead;
    int  nMsgIndexOutWrite;
}ISDN_MSG_BUFFER, *PISDN_MSG_BUFFER;

//add by JK Shi for Isdn消息输出,end

#pragma pack()

#ifdef _PCM_CPP
#define PCM_CPP
#else
#define PCM_CPP extern
#endif


PCM_CPP int   nMaxPcm;
PCM_CPP PCM_INFO PcmInfo[MAX_PCM];
#ifdef TcNo7_EXPORTS
PCM_CPP WORD        wDefaultPcmLinkStatus;
#endif

PCM_CPP BOOL InitPcmLinkOp(LPSTR fnShConfig);
PCM_CPP BOOL ValidatePcmNo(int nPcmNo);
PCM_CPP BOOL GetHwOpPcmLinkProcAddr(int totboard, LPSTR errmsg);
PCM_CPP void PCM_OnLinkStatusChange(UCHAR ucLocalPcmNo, WORD wPcmLinkStatus);
PCM_CPP BOOL ValidateCBNo(int nPcmNo);



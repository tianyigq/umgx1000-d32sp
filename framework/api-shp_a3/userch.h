#include "platform/compat.h"
#define HOOK_PICKUP  TRUE
#define HOOK_HANGUP  FALSE


#pragma pack(1)

typedef struct tagINTER_OP
{
    BOOL  bEnOpRing;

    BOOL  bEnAutoSendDialTone;

    BOOL  bStopDialToneOnDtmf; //appended by cxg,2001.09.21
    BOOL  bIsSendingRing;   //appended by cxg,2001.09.21

    WORD  wFilterStep;
    WORD  wFilterOnCnt;
    WORD  wFilterOffCnt;
    BOOL  bHookPickup;

    int   nStep;
    WORD  wHookCount;
    WORD  wFlashCount;

    WORD  wLocalHookOnTime; //add by wangjiang for 增加坐席摘机设置 2003.3.3
    BOOL  bEnableSendFSK;//appended by xxb, for 坐席振铃时发送FSK主叫,2003.6.26
    int   n1stRingOffDelay;//appended by xxb, for 坐席振铃时发送FSK主叫,2003.6.26
    int   nAppSetDelay;
}INTER_OP, *PINTER_OP;


typedef struct tagUSERCH_CFG
{
    WORD  wMaxLocalFlashTime;
    WORD  wLocalHookFilterTime;
}USERCH_CFG, *PUSERCH_CFG;


#pragma pack()

#ifdef _USERCH_CPP
#define USERCH_CPP
#else
#define USERCH_CPP extern
#endif

USERCH_CPP USERCH_CFG UserChCfg;

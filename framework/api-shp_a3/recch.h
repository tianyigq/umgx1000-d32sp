//*****************************************************
//修改记录:
// 1. 标记: add by wangjiang for 增加录音通道清振铃计数延时配置 2003.4.16
//
//*****************************************************

enum
{
    S_RECCH_OFFLINE,
    S_RECCH_HANGUP,
    S_RECCH_PICKUP,
    S_RECCH_PICKUP_CntPulseLow,
    S_RECCH_PICKUP_CntPulseHigh
};


#pragma pack(1)

typedef struct tagRECMDL_OP
{
    BOOL  bEnPulseDetect;
    WORD  wChState;

    WORD  wOldVabs;   //filted and pole-eliminated voltage last time
    WORD  wCurVabs;   //current filted and pole-eliminated voltage
    UCHAR  ucOldPolarState; //added by cxq for 振铃计数, 2006.05.10

    BOOL  bRingLevel;

    WORD  wPulseCnt;   //counter of pulse

    WORD  wLineOnCnt;
    WORD  wLineOffCnt;
    BOOL  bIsOffLine;

    BOOL  bIgnoreRecChVoltage; //=TRUE: don't detect voltage on line and channel is always in pickup state
    WORD  wIsHangupDtrmVoltage; //wCurVabs>wIsHangupDtrmVoltage: hangup found
    WORD  wPickupCnt;   //counter of PICKUP level
    WORD  wHangupCnt;   //counter of HANGUP level

    BOOL  bEnOpMicGain;
    int   nMicGain;

    //variables to control pre-record operation on REC_CH channel
    BOOL  bEnSsmOpPrerecord;
    BOOL  bEnPrerecordProc;
    BOOL  bIsPrerecording;

    int   nPrerecordCodec;
    int   nPrerecordMode; //=0: start pre-record on sound; =1: always start pre-record
    WORD  wInsertTime; //time to insert pre-recorded data to file.
    DWORD  dwInsertData; //data length to insert pre-recorded data to file.
    DWORD  dwInsertPos; //data length to insert pre-recorded data to file.

    WORD  wClearRingDelayCnt; //add by wangjiang for 增加录音通道清振铃计数延时配置 2003.4.16
    WORD  wFlashCount;//added by gaoliang for SC-1621客户用模拟卡录音模块，想在录音通道上检测到话机的闪断.2008/09/16
}RECMDL_OP, *PRECMDL_OP;


typedef struct tagRECMDL_CFG
{
    BOOL  bEnPulseDetect;  //flat identifying whether detecting pulse-key or not

    BOOL  bEnSsmOpPrerecord;  //flag identifying auto pre-recording when voice is detected on REC_CH channel
    int   nPrerecordMode; //=0: start pre-record on sound; =1: always start pre-record
    WORD  wInsertTime; //time to insert pre-recorded data to file.

    // appended by xxb for support GSM,2002.4.8
    int   nPrerecordCodec; // =6:aLaw; =7:uLaw; =17:ADPCM; =49:GSM; =85:MPEG Layer-3

    WORD  wOffLineSet; //add by wangjiang 2002.8.16
    WORD  wMaxOffLineCnt; //add by wangjiang 2002.12.11 用于设置判断录音通道断线状态时的延时时间。
    WORD  wClearRingDelay; //add by wangjiang for 增加录音通道清振铃计数延时配置 2003.4.16

    WORD        wMaxFlashFilterTime; //added by ouyang for 检测闪断有错,2004.4.7
    int   nLineOnCnt;//added by sh for 录音模块上的模拟线被拔掉后会误判到摘机, 2006.08.11

	UCHAR		ucJudgeLineVoltage;	//SC-2489 录音通道振铃检测也可以调节检测电压
	WORD	wMp3IsOnlyRead;	//added by xxh for SC-2129
}RECMDL_CFG, *PRECMDL_CFG;

#pragma pack()


#ifdef _RECCH_CPP
#define RECCH_CPP
#else
#define RECCH_CPP extern
#endif


RECCH_CPP RECMDL_CFG RecChCfg;

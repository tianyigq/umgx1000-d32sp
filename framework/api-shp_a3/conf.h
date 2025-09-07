//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：conf.h
//摘    要：有关会议声明
//
#include "platform/compat.h"

//masked by xxb,for 通道混音器10 to 6,2004.04.19
//#define  MAX_SPEAKING 10
//added by xxb,for 通道混音器10 to 6,2004.04.19
#define  MAX_SPEAKING 6

//add by wangjiang for 电话会议调度策略2 2003.5.6---begin
enum
{
    A_INIT = 0,    //初始值
    A_WAIT_FOR_SPEAK = 1, //等待发言
    A_ALREADY_SPEAK  = 2, //已经在发言
    A_HOLD_SPEAK  = 3, //保留发言
    A_HAS_VOICE   = 4, //通道有声,需要抢占式动态发言
    A_IS_MAX   = 5, //刚通道是最大发言中的一个
};
//add by wangjiang for 电话会议调度策略2 2003.5.6---end

typedef struct tagCNF_MMBR
{
    PCH_INFO pCh;

    WORD  wJoinMode;  // SPEAKER_ALWAYS or SPEAKER or LISTENER
    BOOL  bIsSpeaking; //=TRUE: is speaking now
    DWORD  dwSilenceTime; //time since this member keeps silence
    UCHAR  ucAttrib;  //add by wangjiang for 电话会议调度策略2 2003.5.6
}CNF_MMBR, *PCNF_MMBR;


//add by wangjiang for 电话会议调度策略2 2003.5.6---begin

typedef struct tagSPEAKINGCH
{
    PCNF_MMBR pMmbr;
    WORD  wAttrib;
}SPEAKINGCH, *PSPEAKINGCH;

//add by wangjiang for 电话会议调度策略2 2003.5.6---end

typedef struct tagCNF_LTM
{
    int nBoardId;
    int nBLtm;
}CNF_LTM, *PCNF_LTM;

//masked by xxh for 动态只发言, 2007.10.19
//#define BG_VOICE_PRIORITY 4 //Added by xxb,for 播放背景音优先级可配置,2003.02,09
#define BG_VOICE_PRIORITY 5 //added by xxh for 动态只发言, 2007.10.19 

typedef struct tagCNF_GRP
{
    WORD  wMaxMember;
    WORD  wMaxSpeaker;
    WORD  wMaxSpeaking;
// WORD  wMaxSilenceTime; //masked by wangjiang 2003.1.15
    DWORD  dwMaxSilenceTime; //add by wangjiang 2003.1.15


    WORD  wTotalMember;
    WORD  wTotalSpeaker;
    WORD  wTotalSpeaking;

    BOOL  bEnConfGrpScheduler;
    PCNF_MMBR pCnfMmbr;
    int*  pnMmbrId;

    WORD  wTotalSpeakAlways; //add by wangjiang for 电话会议调度策略2 2003.5.6
    WORD  wTotalSpeakDynamic; //add by wangjiang for 电话会议调度策略2 2003.5.6
    SPEAKINGCH OldSpeaking[MAX_SPEAKING]; //add by wangjiang for 电话会议调度策略2 2003.5.6
    WORD  wOldSpeakDynamicNo;   //add by wangjiang for 电话会议调度策略2 2003.5.6

    //Maskeed by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    //CRITICAL_SECTION csGrpLock; // critical section of conference
    PCNF_LTM pCnfLTM;
    int   nTotalLtm;
    int   nBGVoicePriorityTable[BG_VOICE_PRIORITY];//Added by xxb,for 播放背景音优先级可配置,2003.02,09
}CNF_GRP, *PCNF_GRP;

typedef struct tagCONF
{
    int*  pnGrpId;
    PCNF_GRP pGrp;

    WORD  wTotalConfGroup;
    BOOL  bEnConfScheduler;

    WORD  wMaxListener; //added by xxh for 电话会议最大listener, 2003.6.24

    WORD  wMaxConfGroup;
    WORD  wMaxMember;
    WORD  wMaxSpeaker;
    WORD  wMaxSpeaking;
// WORD  wMaxSilenceTime; //masked by wangjiang 2003.1.15
    DWORD  dwMaxSilenceTime; //add by wangjiang for 深圳天资 2003.1.15
	BOOL  bWhetherHavePowerWhenQuiet;//added by gaoliang for SC-4291
    //BOOL  bIfJoinedbyEnergy; //add by wangjiang 2002.12.25 //masked by wangjiang for 电话会议调度策略2 2003.5.6
    WORD  wScheduleMode;   //0: 关闭抢占式发言. 1: 能量大的人马上发言. 2:扫描所有通道中能量最大的N个,使其发言. add by wangjiang for 电话会议调度策略2 2003.5.6

    CRITICAL_SECTION csConfLock; // critical section of conference

    int   nBackgroundVoicePriority; //Added by xxb,for 播放背景音优先级可配置,2003.02,09
}CONF, *PCONF;

#ifdef _CONF_CPP
#define CONF_CPP
#else
#define CONF_CPP extern
#endif

CONF_CPP CONF Conf;


CONF_CPP BOOL ReadConfConfig(LPSTR lpFile);
CONF_CPP void ConfScheduler();
CONF_CPP BOOL QueryOpConf(PCH_INFO pCh);
CONF_CPP void InitOpConf(int nBId);
CONF_CPP BOOL InitConf(void);
CONF_CPP void CloseConf(void);
CONF_CPP int ValidateGrpId(int nGrpId);
CONF_CPP int CreateConfGroup(int nGroupId, int nMaxMember, int nMaxSpeaker, int nMaxSpeaking, int nMaxSilenceTime);
CONF_CPP void FreeConfGroup(int nGrpId);
CONF_CPP BOOL JoinConfGroup(int nGrpId, PCH_INFO pCh, WORD wJoinMode, int nVolume, BOOL bCreateIfNotExist, BOOL bExitGrpAlways);
CONF_CPP BOOL ExitConfGroup(PCH_INFO pCh, BOOL bFreeGrpOnLastMember);

CONF_CPP WORD GetConfCfgInfo(PWORD pwMaxMember, PWORD pwMaxSpeaker, PWORD pwMaxSpeaking, PWORD pwMaxSilenceTime);
CONF_CPP void GetConfGrpId(int* pnGrpId);
CONF_CPP BOOL GetConfGrpCfgInfo(int nGrpId, PWORD pwMaxMember, PWORD pwMaxSpeaker, PWORD pwMaxSpeaking, PWORD pwMaxSilenceTime);
CONF_CPP BOOL GetConfGrpInfo(int nGrpId, PWORD pwTotalMember, PWORD pwTotalSpeaker, PWORD pwTotalSpeaking);
CONF_CPP BOOL GetConfGrpMmbrId(int nGrpId, int* pnMmbrId);
CONF_CPP int GetConfGrpMmbrInfo(int nGrpId, int nMmbrId, int* pnAppCh, PWORD pwJoinMode, PWORD pwIsSpeaking, PDWORD pdwSilenceTime);

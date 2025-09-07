#include "platform/compat.h"
#include <sys/syscall.h>
#if defined(OS_MSWIN)
#include <windows.h>
#include <stdio.h>
#endif

#define _EVENT_CPP

#include "shssm.h"
#include "hwdll.h"      //appended by xxb for 恒生,01.09,2002
#include "index.h"
#include "ss1func.h"
#include "stbusfunc.h"
#include "conf.h"
#include "pcm.h"

#include "Spy.h"      //added by ouyang for spy,2003.7.28

//#include "DigitalTelRecFunc.h" //added by yxh for 2B+D, 2004.12.23 //masked by yxh for DST, 2006.6.15

#include "Isup.h"      //added by ouyang for isup,2003.9.20
#include "userchfunc.h"
#include "recchfunc.h"



#ifdef OS_UNIX
#define _snprintf snprintf
#endif
#include "Ss7Clnt.h"

extern int  nMaxDpc;
extern DPCLIST DpcList[MAX_DPC];
extern BOOL ValidateDpcNo(int nDpcNo);
extern EVENT_INFO Q_C4RWriteEvent;
extern EVENT_INFO Ss7SpyMsuEvent;

extern int   nMaxSs7Link;
EVENT_INFO RcvMtp2MsuEvt[MAX_SS7LINK];



PFIFOQUEUE pEventqueue = NULL;
PFIFOQUEUE pUserEventqueue = NULL;
CRITICAL_SECTION csUserEventqueue;
CRITICAL_SECTION csMainEventqueue;	//main event queue
BOOL	g_bcsMainEventqueueInit=FALSE;
HANDLE  hEventThread = NULL;
HANDLE  hEventqueueWrite = NULL;

int nDefaultEvent[MAX_EVENT_SIZE] =
{
    //语音识别
#ifdef OS_UNIX
    0, //E_PROC_Recognize, //0x0000 //语音识别结束事件
#else
    1, //E_PROC_Recognize, //0x0000 //语音识别结束事件
#endif

    //ISDN呼叫
    0, //E_CHG_ISDNStatus, //0x0001 //ISDN底层状态改变事件

    //ss7
    0, //E_RCV_Ss7Msu,  //0x0002 //SS7 MSU接收通知事件
    0, //E_CHG_Mtp3State, //0x0003 //Mtp3状态改变事件

    //传真
    1, //E_CHG_FaxChState, //0x0004 //传真通道传真状态改变事件
    1, //E_CHG_FaxPages, //0x0005 //传真接收/发送页结束事件
    1, //E_PROC_FaxEnd,  //0x0006 //传真结束事件

    //PCM线路同步状态
    1, //E_CHG_PcmLinkStatus,//0x0007 //PCM线路同步状态改变事件


    //录音通道
    0, //E_CHG_LineVoltage, //0x0008 //录音通道线路电压变化事件


    //ss1
    0, //E_RCV_CAS,  //0x0009 //接收到的CAS值有变化
    0, //E_RCV_R2,  //0x000A //收到新的R2 值


    //DTMF接收
    1, //E_PROC_WaitDTMF, //0x000B //WaitDTMF任务结束事件
    1, //E_CHG_RcvDTMF,  //0x000C

    //DTMF发送
    1, //E_PROC_SendDTMF, //0x000D //发送DTMF任务结束事件


    //发送闪断
    1, //E_PROC_SendFlash, //0x000E //发送闪断任务结束事件


    //放音
    1, //E_PROC_PlayEnd,  //0x000F //放音任务结束
    0, //E_PROC_PlayFile, //0x0010 //文件放音进程指示
    0, //E_PROC_PlayFileList,//0x0011 //文件列表放音进程指示


    0, //E_PROC_PlayMem,  //0x0012 //内存放音进程指示

    //录音
    1, //E_PROC_RecordEnd, //0x0013 //录音任务结束
    0, //E_PROC_RecordFile, //0x0014 //文件录音任务进展指示
    0, //E_PROC_RecordMem, //0x0015 //内存录音任务进展指示


    //FSK发送
    1, //E_PROC_SendFSK,  //0x0016 //发送FSK任务结束事件

    //FSK接收
    1, //E_PROC_RcvFSK,  //0x0017 //RcvFSK任务结束


    //呼叫控制
    1, //E_CHG_ChState,  //0x0018 //通道状态发生变化
    1, //E_PROC_AutoDial, //0x0019 //AutoDial任务有进展
    0, //E_CHG_RemoteChBlock,//0x001A
    0, //E_CHG_RemotePCMBlock,//0x001B
    0, //E_SYS_ActualPickup, //0x001C //外线通道实际摘机
    0, //E_CHG_RingFlag,  //0x001D //铃流电平变化
    1,//E_CHG_RingCount, //0x001E //振铃计数变化
    1, //E_CHG_CIDExBuf,  //0x001F //CID扩展接收缓冲区变化
    1, //E_CHG_RxPhoNumBuf, //0x0020 //被叫号码接收缓冲区变化
    0, //E_CHG_PolarRvrsCount,//0x0021 //外线通道极性反转
    0, //E_SYS_RemotePickup, //0x0022 //模拟电话线相对能量算法检测被叫摘机

    //座席
    1, //E_CHG_FlashCount, //0x0023 //flash计数发生变化
    1, //E_CHG_HookState, //0x0024 //Hook状态发生变化

    //信号音检测
    1, //E_CHG_ToneAnalyze, //0x0025 //信号音分析结果变化事件
    0, //E_OverallEnergy, //0x0026
    1, //E_CHG_OvrlEnrgLevel,//0x0027 //全频能量标识输出事件
    1, //E_CHG_BusyTone,  //0x0028 //忙音计数变化事件
    0, //E_CHG_BusyToneEx, //0x0029 //松散忙音变化
    1, //E_CHG_VocFxFlag, //0x002A //单音频信号音电平变化
    0, //E_CHG_ToneValue, //0x002B //信号音电平变化
    0, //E_CHG_RingEchoToneTime, //0x002C
    0, //E_CHG_PeakFrq,  //0x002D //PeakFrq有变化
    1, //E_SYS_BargeIn,  //0x002E //检测到BargeIn
    1, //E_SYS_NoSound,  //0x002F //检测到NoSound

    //定时器
    1, //E_SYS_TIMEOUT,  //0x0030 //定时器事件

    //信令监控
    1, //E_CHG_SpyState,  //0x0031 //被监控电路的接续状态通知事件	//SC-3097 E_CHG_SpyState 定义为常用事件 by pgy 2009-6-17
    0, //E_CHG_SpyLinkStatus,//0x0032 //被监控的PCM链路状态通知事件

    //+++START+++  added by yxh for 2B+D, 2004.12.23
    //数字电话录音卡
    1, //E_RCV_DTR_AUDIO,  //0x0034 //语音通道开关事件
    1, //E_RCV_DTR_HOOK,  //0x0035 //摘挂机事件
    1, //E_RCV_DTR_LAMP,  //0x0036 //灯状态变化事件
    1, //E_RCV_DTR_FKEY,  //0x0037 //Function Key 事件
    1, //E_RCV_DTR_DKEY,  //0x0038 //Dial Key 事件
    1, //E_RCV_DTR_VOX,  //0x0039 //VOX开关事件
    1, //E_RCV_DTR_DISPLAY, //0x003a //显示事件
    1, //E_RCV_DTR_DIRECTION, //0x003b //呼叫方向事件
    1, //E_RCV_DTR_RING,  //0x003c //振铃事件 //added by yxh for Siemens, 2005.03.07
    //+++ END +++  added by yxh for 2B+D, 2004.12.23
    //+++begin+++ added by xxb, for new no voice res circuit,2005.07.28
    0, //E_CHG_CICRxPhoNumBuf,
    0, //E_CHG_CICState,
    0,  //E_PROC_CICAutoDial
    //+++START+++ added by yushu for 061027-NEW-上海欣国-增加ISUP信令中的消息类型C_ISUP_PARAM_UTUINF（用户到用户信息）, 2006-11-7
    1,  // E_RCV_Ss7IsupUtuinf
    //+++ END +++ added by yushu for 061027-NEW-上海欣国-增加ISUP信令中的消息类型C_ISUP_PARAM_UTUINF（用户到用户信息）, 2006-11-7
    1, //E_CHG_Mtp2Status //added by xxh for Get Event of SsmGetMtp2Status, 2006.12.18
    //+++START+++ added by yxh for DST EVENT, 2006.6.27
    1, //E_RCV_DSTDChannel
    //+++ END +++ added by yxh for DST EVENT, 2006.6.27

    //+++end+++ added by xxb, for new no voice res circuit,2005.07.28
    //+++start+++ added by wangfeng for get event of SsmGetSs7SpyMsu, 2008.04.29
    0, //E_RCV_Ss7SpyMsu
    //+++end+++  added by wangfeng for get event of SsmGetSs7SpyMsu, 2008.04.29
    //+++start+++ added by sh for New Tone Detector, 2008-05-13.
    1, //E_CHG_ToneDetector,
    1, //E_CHG_ToneDetectorItem,
    //+++ end +++ added by sh for New Tone Detector, 2008-05-13.

    //+++end+++ added by xxb, for new no voice res circuit,2005.07.28
    1, //E_RCV_CALLERID,已撤销，但是不能删除!
    1, //E_PROC_FaxDcnTag //added by xxh for SC-847, 2008.5.6
    1, //E_CHG_AMD //added by schuhwy
    1,  //E_RCV_Ss7IsupCpg //added by gaoliang for SC-1300 客户希望我方驱动提供一个驱动收到cpg消息的事件2008/07/11
    1, //E_CHG_CbChStatus
	1,	//E_RCV_SS7Mtp2Msu
	1,//Reserved 0x4b //E_RCV_PRACK                             = 0x004b,
	0,//Reserved 0x4c
	0,//Reserved 0x4d
	0,//Reserved 0x4e
	0,//Reserved 0x4f
	1,	//E_REFER_Status
	1,	//E_CHG_SpyHangupInfo
	1, //E_CHG_CallBackRingCount 0x52 回呼振铃计数变化
	1,//add by cy for sc-5976 at 2011-3-15
	1,	//E_CHG_Pcm32LineState
	0,	//E_RCV_SPY_CAS	//added by fw for SC-4588, 2010.4.21
	1,	//E_CHG_RingEchoToneCnt
	1,  // E_Ss7_L2ToL3_IND.
	0,	//Reserved 0x58
	0,	//Reserved 0x59
	0,	//Reserved 0x5a
	0,	//Reserved 0x5b
	0,	//Reserved 0x5c
	0,	//Reserved 0x5d
	0,	//Reserved 0x5e
	0,	//Reserved 0x5f
	//+++start+++	added by wangfeng for synIPR, 2011.07.12
	1,	//E_RCV_IPRDChannel						=	0x0060
	1,	//E_RCV_IPR_DONGLE_ADDED				=	0x0061
	1,	//E_RCV_IPR_DONGLE_REMOVED				=	0x0062
	1,	//E_RCV_IPR_NIC_LINKED					=	0x0063
	1,	//E_RCV_IPR_NIC_UNLINKED				=	0x0064
	1,	//E_RCV_IPR_AUTH_OVERFLOW				=	0x0065
	1,	//E_RCV_IPR_MEDIA_SESSION_STARTED		=	0x0066
	1,	//E_RCV_IPR_MEDIA_SESSION_STOPED		=	0x0067
	1,	//E_RCV_IPR_MEDIA_SESSION_STARTED_TOO	=	0x0068
	1,	//E_RCV_IPR_MEDIA_SESSION_FOWARDING		=	0x0069
	1,	//E_RCV_IPR_MEDIA_SESSION_FOWARD_STOPED	=	0x006a
	1,	//E_RCV_IPR_STATION_ADDED				=	0x006b
	1,	//E_RCV_IPR_STATION_REMOVED				=	0x006c
	//+++ end +++ added by wangfeng for synIPR, 2011.07.12
	//+++start+++ added by netwolf for SynIPR,2011.07.22
	1,	//E_IPR_LINK_REC_SLAVER_CONNECTED		=	0x006d
	1,	//E_IPR_LINK_REC_SLAVER_DISCONNECTED	=	0x006e
	1,	//E_IPR_SLAVER_INIT_CB					=	0x006f
	1,	//E_IPR_ACTIVE_SESSION_CB				=	0x0070
	1,	//E_IPR_DEACTIVE_SESSION_CB				=	0x0071
	1,	//E_IPR_START_REC_CB					=	0x0072
	1,	//E_IPR_STOP_REC_CB						=	0x0073
	1,	//E_IPR_PAUSE_REC_CB					=	0x0074
	1,	//E_IPR_RESTART_REC_CB					=	0x0075
	1,	//E_IPR_START_SLAVER_CB					=	0x0076
	1,	//E_IPR_CLOSE_SLAVER_CB					=	0x0077
	1,	//E_IPR_RCV_DTMF						=	0x0078,
	1,	//ID_MS_CONNECT_SS_AND_REC				=	0x0079,
	1,	//E_IPR_DEACTIVE_AND_STOPREC_CB			=	0x007a,
	1,	//E_RCV_IPA_DONGLE_ADDED				=   0x007b,
	1,	//E_RCV_IPA_DONGLE_REMOVED				=   0x007c, 
	//+++ end +++ added by netwolf for SynIPR,2011.07.22
	1,	//E_CHG_REDIRECT						= 0x007d
	1,	//E_CHG_BUSY							= 0x007e,
	1,  //E_CHG_ISUPCHBLOCK                       = 0x007f,  
	1,  //E_CHG_ISUPPCMBLOCK                      = 0x0080,
	1,  //E_CHG_COR                      		= 0x0081,
};


//+++start+++ added by sh for 新增获取编程模式的函数, 2007.6.12
int GetSsmEventMode(WORD wEvent, int nReference, PWORD pwEnable, PEVENT_SET_INFO pEventSet)
{
    PEVENT_INFO  pEventInfo;
    PISUPCIC_INFO pCic;
    int    pcm, ts;
    PCH_INFO  pCh;

    switch (wEvent)
    {

    case E_CHG_ISDNStatus://ISDN底层状态改变事件

        if (!ValidatePcmNo(nReference)) return -1;

        pEventInfo = &PcmInfo[nReference].LapdToDss1StatusEvt;

        break;

    case E_CHG_PcmLinkStatus:
        if (!ValidatePcmNo(nReference)) return -1;

        pEventInfo = &PcmInfo[nReference].PcmLinkStatusEvt;

        break;

    case E_RCV_Ss7Msu: //SS7 MSU接收通知事件
        pEventInfo = &Q_C4RWriteEvent;

        break;

    case E_CHG_Mtp3State: //Mtp3状态改变事件
        if (!ValidateDpcNo(nReference)) return -1;

        pEventInfo = &DpcList[nReference].Mtp3StateEvent;

        break;

    case E_CHG_RemotePCMBlock:
        if (!ValidatePcmNo(nReference)) return -1;

        pEventInfo = &PcmInfo[nReference].RemotePCMBlockEvt;

        break;
    case E_CHG_ISUPPCMBLOCK:
        if (!ValidatePcmNo(nReference)) return -1;

        pEventInfo = &PcmInfo[nReference].PCMBlockEvt;

        break;
    case E_SYS_TIMEOUT:
        if (nReference > MAX_SSM_TIMER) return -1;

        pEventInfo = &SsmTimer[nReference].TimeEventInfo;

        break;

    case E_CHG_CICRxPhoNumBuf:
        pcm = nReference / 32;

        ts = nReference % 32;

        if (pcm < 0 || pcm >= nMaxPcm) return -1;

        if (IsupCfg.wCicToCicIdx[pcm][ts] == INVALID_ISUPCIC_INDEX) return -1;

        pCic = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[pcm][ts];

        pEventInfo = &pCic->evtCICRxPhoNumBuf;

        break;

    case E_CHG_CICState:
        pcm = nReference / 32;

        ts = nReference % 32;

        if (pcm < 0 || pcm >= nMaxPcm) return -1;

        if (IsupCfg.wCicToCicIdx[pcm][ts] == INVALID_ISUPCIC_INDEX) return -1;

        pCic = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[pcm][ts];

        pEventInfo = &pCic->evtCICState;

        break;

    case E_PROC_CICAutoDial:
        pcm = nReference / 32;

        ts = nReference % 32;

        if (pcm < 0 || pcm >= nMaxPcm) return -1;

        if (IsupCfg.wCicToCicIdx[pcm][ts] == INVALID_ISUPCIC_INDEX) return -1;

        pCic = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[pcm][ts];

        pEventInfo = &pCic->evtCICAutoDial;

        break;

    case E_RCV_Ss7IsupUtuinf:
        pcm = nReference / 32;

        ts = nReference % 32;

        if (pcm < 0 || pcm >= nMaxPcm) return -1;

        if (IsupCfg.wCicToCicIdx[pcm][ts] == INVALID_ISUPCIC_INDEX) return -1;

        pCic = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[pcm][ts];

        pEventInfo = &pCic->evtSs7IsupUtuinf;

        break;

        //+++START+++added by gaoliang for SC-1300 客户希望我方驱动提供一个驱动收到cpg消息的事件2008/07/10
    case E_RCV_Ss7IsupCpg:
        pcm = nReference / 32;

        ts = nReference % 32;

        if (pcm < 0 || pcm >= nMaxPcm) return -1;

        if (IsupCfg.wCicToCicIdx[pcm][ts] == INVALID_ISUPCIC_INDEX) return -1;

        pCic = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[pcm][ts];

        pEventInfo = &pCic->evtSs7IsupCpg;

        break;

        //+++END+++added by gaoliang for SC-1300 客户希望我方驱动提供一个驱动收到cpg消息的事件2008/07/10
    case E_CHG_Mtp2Status:
        if (nReference > nMaxSs7LinkStatus) return -1;

        pEventInfo = &LinkMtp2StatusEvt[nReference];

        break;

    case E_RCV_SS7Mtp2Msu:
        if (nReference > nMaxSs7Link) return -1;

        pEventInfo = &RcvMtp2MsuEvt[nReference];

        break;

	case E_Ss7_L2ToL3_IND:
		if (nReference > nMaxSs7Link) return -1;

        pEventInfo = &Ss7Link[nReference].evt_ss7_l2tol3_ind;

        break;
        //以通道为单位
    default:
        if (!ValidateAppCh(nReference)) return -1;

        pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

        pEventInfo = &pCh->EventInfo[wEvent];

        break;
    }

    *pwEnable = pEventInfo->bEnable;

    *pEventSet = pEventInfo->EventSetInfo;

    return 0;
}

//+++ end +++ added by sh for 新增获取编程模式的函数, 2007.6.12


//int SetEventFilter(WORD wEvent, int nReference,BOOL bEnable, PEVENT_SET_INFO pEventSet) //masked by lgj for 24DST Release, 2007.01.15
int SetSsmEvent(WORD wEvent, int nReference, BOOL bEnable, PEVENT_SET_INFO pEventSet) //added by lgj for 24DST Release, 2007.01.15
{
    PCH_INFO pCh;
    PEVENT_INFO pEventInfo;
    int   ch, nRef;
    PISUPCIC_INFO pCic; //added by xxb, for new no voice res circuit,2005.07.28
    int   pcm, ts; //added by xxb, for new no voice res circuit,2005.07.28

    switch (wEvent)
    {
        //语音识别
    case E_PROC_Recognize: //语音识别结束事件

        if (Cfg.bLoadRecognize)
        {
            if (nReference == -1)
            {
                for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
                {
                    if (pAppCh[ch].nState != APPCH_USABLE) continue;

                    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

                    pEventInfo = &pCh->EventInfo[E_PROC_Recognize];

                    pEventInfo->bEnable = bEnable;

                    if (pEventSet)
                        pEventInfo->EventSetInfo = *pEventSet;
                }
            }
            else
            {
                if (!ValidateAppCh(nReference)) return -1;

                pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

                pEventInfo = &pCh->EventInfo[E_PROC_Recognize];

                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
//            wsprintf(szSsmErrMsg, "Operation error: ViaVoice recognize function is not opened !!");
            return -1;
        }

        break;

        //ISDN呼叫
    case E_CHG_ISDNStatus: //ISDN底层状态改变事件

        if (nReference == -1)
        {
            for (nRef = 0; nRef < nMaxPcm; nRef++)
            {
                pEventInfo = &PcmInfo[nRef].LapdToDss1StatusEvt;
                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidatePcmNo(nReference)) return -1;

            pEventInfo = &PcmInfo[nReference].LapdToDss1StatusEvt;

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

        //PCM线路同步状态
    case E_CHG_PcmLinkStatus: //PCM线路同步状态改变事件

        if (nReference == -1)
        {
            for (nRef = 0; nRef < nMaxPcm; nRef++)
            {
                pEventInfo = &PcmInfo[nRef].PcmLinkStatusEvt;
                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidatePcmNo(nReference)) return -1;

            pEventInfo = &PcmInfo[nReference].PcmLinkStatusEvt;

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

        //ss7
    case E_RCV_Ss7Msu: //SS7 MSU接收通知事件
        pEventInfo = &Q_C4RWriteEvent;
        pEventInfo->bEnable = bEnable;

        if (pEventSet)
            pEventInfo->EventSetInfo = *pEventSet;

        break;

    case E_CHG_Mtp3State: //Mtp3状态改变事件
        if (nReference == -1)
        {
            for (nRef = 0; nRef < nMaxDpc; nRef++)
            {
                pEventInfo = &DpcList[nRef].Mtp3StateEvent;
                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidateDpcNo(nReference)) return -1;

            pEventInfo = &DpcList[nReference].Mtp3StateEvent;

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

        //传真
    case E_CHG_FaxChState: //传真通道传真状态改变事件
    case E_CHG_FaxPages: //传真接收/发送页结束事件
    case E_PROC_FaxEnd: //传真结束事件
    case E_PROC_FaxDcnTag: //added by xxh for SC-847, 2008.5.6

        if (nReference == -1)
        {
            for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
            {
                if (pAppCh[ch].nState != APPCH_USABLE) continue;

                pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

                if (!pCh->bEnOpFax) continue;

                pEventInfo = &pCh->EventInfo[wEvent];

                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidateAppCh(nReference)) return -1;

            pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

            if (!pCh->bEnOpFax) return -1;

            pEventInfo = &pCh->EventInfo[wEvent];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

        //录音通道
    case E_CHG_LineVoltage: //录音通道线路电压变化事件

        if (nReference == -1)
        {
            for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
            {
                if (pAppCh[ch].nState != APPCH_USABLE) continue;

                pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

                if (!QueryOpADC(pCh, FALSE)) continue;

                pEventInfo = &pCh->EventInfo[wEvent];

                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidateAppCh(nReference)) return -1;

            pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

            if (!QueryOpADC(pCh, TRUE)) return -1;

            pEventInfo = &pCh->EventInfo[wEvent];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

        //ss1
    case E_RCV_CAS: //接收到的CAS值有变化
    case E_RCV_R2: //收到新的R2 值

        if (nReference == -1)
        {
            for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
            {
                if (pAppCh[ch].nState != APPCH_USABLE) continue;

                pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

                if (!QueryOpSS1(pCh, FALSE)) continue;

                pEventInfo = &pCh->EventInfo[wEvent];

                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidateAppCh(nReference)) return -1;

            pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

            if (!QueryOpSS1(pCh, TRUE)) return -1;

            pEventInfo = &pCh->EventInfo[wEvent];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

        //+++START+++ Add by pgy for SC-1585 Channel bank link disconnect,2008/08/27
    case E_CHG_CbChStatus: //Add by pgy for SC-1585 Channel bank link disconnect,2008/08/27
	case E_CHG_Pcm32LineState:
        if (nReference == -1)
        {
            for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
            {
                if (pAppCh[ch].nState != APPCH_USABLE) continue;

                pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

                pEventInfo = &pCh->EventInfo[wEvent];

                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidateAppCh(nReference)) return -1;

            pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

            pEventInfo = &pCh->EventInfo[wEvent];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

        //+++END+++ Add by pgy for SC-1585 Channel bank link disconnect,2008/08/27


        //DTMF接收
    case E_PROC_WaitDTMF: //WaitDTMF任务结束事件
    case E_CHG_RcvDTMF:
	case E_CHG_RcvMF:

        if (nReference == -1)
        {
            for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
            {
                if (pAppCh[ch].nState != APPCH_USABLE) continue;

                pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

                if (!pCh->RxDtmfOp.bEnHwOpRxDtmf) continue;

                pEventInfo = &pCh->EventInfo[wEvent];

                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidateAppCh(nReference)) return -1;

            pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

            if (!QueryOpRxDtmf(pCh)) return -1;

            pEventInfo = &pCh->EventInfo[wEvent];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

        //DTMF发送
    case E_PROC_SendDTMF: //发送DTMF任务结束事件

        if (nReference == -1)
        {
            for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
            {
                if (pAppCh[ch].nState != APPCH_USABLE) continue;

                pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

                if (!pCh->bEnHwOpTxDtmf) continue;

                pEventInfo = &pCh->EventInfo[wEvent];

                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidateAppCh(nReference)) return -1;

            pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

            if (!QueryOpTxDtmf(pCh)) return -1;

            pEventInfo = &pCh->EventInfo[wEvent];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

        //发送闪断
    case E_PROC_SendFlash: //发送闪断任务结束事件

        if (nReference == -1)
        {
            for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
            {
                if (pAppCh[ch].nState != APPCH_USABLE) continue;

                pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

                if (!pCh->TxDtmfOp.bEnHwOpTxFlash) continue;

                pEventInfo = &pCh->EventInfo[wEvent];

                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidateAppCh(nReference)) return -1;

            pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

            if (!QueryOpTxFlash(pCh)) return -1;

            pEventInfo = &pCh->EventInfo[wEvent];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

    case E_PROC_PlayFile: //文件放音进程指示

        if (nReference == -1)
        {
            for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
            {
                if (pAppCh[ch].nState != APPCH_USABLE) continue;

                pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

                if (!pCh->PlayOp.bEnOpPlay) continue;

                pEventInfo = &pCh->EventInfo[wEvent];

                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidateAppCh(nReference)) return -1;

            pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

            if (!QueryOpPlay(pCh)) return -1;

            pEventInfo = &pCh->EventInfo[wEvent];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

    case E_PROC_PlayMem: //内存放音进程指示

        if (nReference == -1)
        {
            for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
            {
                if (pAppCh[ch].nState != APPCH_USABLE) continue;

                pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

                if (!pCh->PlayOp.bEnOpPlay) continue;

                pEventInfo = &pCh->EventInfo[wEvent];

                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidateAppCh(nReference)) return -1;

            pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

            if (!QueryOpPlay(pCh)) return -1;

            pEventInfo = &pCh->EventInfo[wEvent];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

        //放音
    case E_PROC_PlayEnd:   //放音任务结束
    case E_PROC_PlayFileList:  //文件列表放音进程指示
        //FSK发送
    case E_PROC_SendFSK:   //发送FSK任务结束事件

		//printf("event is %x,nReference=%d\n",wEvent,nReference);
        if (nReference == -1)
        {
            for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
            {
                if (pAppCh[ch].nState != APPCH_USABLE) continue;

                pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

                if (!pCh->PlayOp.bEnOpPlay) continue;

                pEventInfo = &pCh->EventInfo[wEvent];

                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidateAppCh(nReference)) return -1;

            pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

            if (!QueryOpPlay(pCh)) return -1;

            pEventInfo = &pCh->EventInfo[wEvent];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

        //录音
    case E_PROC_RecordEnd:   //录音任务结束

        if (nReference == -1)
        {
            for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
            {
                if (pAppCh[ch].nState != APPCH_USABLE) continue;

                pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

                if (!pCh->RecOp.bEnOpRec) continue;

                pEventInfo = &pCh->EventInfo[wEvent];

                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidateAppCh(nReference)) return -1;

            pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

            if (!QueryOpRec(pCh)) return -1;

            pEventInfo = &pCh->EventInfo[wEvent];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

    case E_PROC_RecordFile:   //文件录音任务进展指示

        if (nReference == -1)
        {
            for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
            {
                if (pAppCh[ch].nState != APPCH_USABLE) continue;

                pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

                if (!pCh->RecOp.bEnOpRec) continue;

                pEventInfo = &pCh->EventInfo[wEvent];

                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                {
                    pEventInfo->EventSetInfo = *pEventSet;

                    if (pEventInfo->EventSetInfo.dwOutParamVal != RECORD_TIME &&
                            pEventInfo->EventSetInfo.dwOutParamVal != RECORD_BYTES)
                    {
                        pEventInfo->EventSetInfo.dwOutParamVal = RECORD_TIME;
                    }
                }
            }
        }
        else
        {
            if (!ValidateAppCh(nReference)) return -1;

            pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

            if (!QueryOpRec(pCh)) return -1;

            pEventInfo = &pCh->EventInfo[wEvent];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
            {
                pEventInfo->EventSetInfo = *pEventSet;

                if (pEventInfo->EventSetInfo.dwOutParamVal != RECORD_TIME &&
                        pEventInfo->EventSetInfo.dwOutParamVal != RECORD_BYTES)
                {
                    pEventInfo->EventSetInfo.dwOutParamVal = RECORD_TIME;
                }
            }
        }

        break;

    case E_PROC_RecordMem: //内存录音任务进展指示

        if (nReference == -1)
        {
            for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
            {
                if (pAppCh[ch].nState != APPCH_USABLE) continue;

                pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

                if (!pCh->RecOp.bEnOpRec) continue;

                pEventInfo = &pCh->EventInfo[wEvent];

                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                {
                    pEventInfo->EventSetInfo = *pEventSet;
                    //+++start+++ added by cxq for 录音指针越过N字节输出,2005.09.28
//     if (pEventInfo->EventSetInfo.dwOutParamVal!=RECORD_TIME &&
//      pEventInfo->EventSetInfo.dwOutParamVal!=RECORD_BYTES) {
//      pEventInfo->EventSetInfo.dwOutParamVal = RECORD_TIME;
//     }

                    if (pEventInfo->EventSetInfo.dwOutParamVal != END_HALF_BUFFER &&
                            pEventInfo->EventSetInfo.dwOutParamVal != END_BUFFER &&
                            pEventInfo->EventSetInfo.dwOutParamVal != MEM_OFFSET &&
                            pEventInfo->EventSetInfo.dwOutParamVal != MEM_BYTES)
                    {
                        pEventInfo->EventSetInfo.dwOutParamVal = MEM_OFFSET;
                    }

                    //+++ end +++ added by cxq for 录音指针越过N字节输出,2005.09.28
                }
            }
        }
        else
        {
            if (!ValidateAppCh(nReference)) return -1;

            pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

            if (!QueryOpRec(pCh)) return -1;

            pEventInfo = &pCh->EventInfo[wEvent];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
            {
                pEventInfo->EventSetInfo = *pEventSet;
                //+++start+++ added by cxq for 录音指针越过N字节输出,2005.09.28
//    if (pEventInfo->EventSetInfo.dwOutParamVal!=RECORD_TIME &&
//     pEventInfo->EventSetInfo.dwOutParamVal!=RECORD_BYTES) {
//     pEventInfo->EventSetInfo.dwOutParamVal = RECORD_TIME;
//    }

                if (pEventInfo->EventSetInfo.dwOutParamVal != END_HALF_BUFFER &&
                        pEventInfo->EventSetInfo.dwOutParamVal != END_BUFFER &&
                        pEventInfo->EventSetInfo.dwOutParamVal != MEM_OFFSET &&
                        pEventInfo->EventSetInfo.dwOutParamVal != MEM_BYTES)
                {
                    pEventInfo->EventSetInfo.dwOutParamVal = MEM_OFFSET;
                }

                //+++ end +++ added by cxq for 录音指针越过N字节输出,2005.09.28
            }
        }

        break;

        //FSK接收
    case E_PROC_RcvFSK: //RcvFSK任务结束

        if (nReference == -1)
        {
            for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
            {
                if (pAppCh[ch].nState != APPCH_USABLE) continue;

                pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

                if (!pCh->bEnRcvFskOp) continue;

                pEventInfo = &pCh->EventInfo[wEvent];

                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidateAppCh(nReference)) return -1;

            pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

            if (!pCh->bEnRcvFskOp) return -1;

            pEventInfo = &pCh->EventInfo[wEvent];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

    case E_CHG_RemotePCMBlock:

        if (nReference == -1)
        {
            for (nRef = 0; nRef < nMaxPcm; nRef++)
            {
                pEventInfo = &PcmInfo[nRef].RemotePCMBlockEvt;
                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidatePcmNo(nReference)) return -1;

            pEventInfo = &PcmInfo[nReference].RemotePCMBlockEvt;

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;
	case E_CHG_ISUPPCMBLOCK:
        if (nReference == -1)
        {
            for (nRef = 0; nRef < nMaxPcm; nRef++)
            {
                pEventInfo = &PcmInfo[nRef].PCMBlockEvt;
                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidatePcmNo(nReference)) return -1;

            pEventInfo = &PcmInfo[nReference].PCMBlockEvt;

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;
        //呼叫控制
    case E_CHG_ChState:     //通道状态发生变化
    case E_PROC_AutoDial:    //AutoDial任务有进展
    case E_CHG_RemoteChBlock:
	case E_CHG_ISUPCHBLOCK:
    case E_SYS_ActualPickup:   //外线通道实际摘机
    case E_CHG_RingFlag:    //铃流电平变化
    case E_CHG_RingCount:    //振铃计数变化
	case E_CHG_CallBackRingCount://回呼振铃计数变化
    case E_CHG_CIDExBuf:    //CID扩展接收缓冲区变化
    case E_CHG_RxPhoNumBuf:    //被叫号码接收缓冲区变化
    case E_CHG_PolarRvrsCount:   //外线通道极性反转
    case E_SYS_RemotePickup:   //模拟电话线相对能量算法检测被叫摘机
    case E_CHG_COR:

        if (nReference == -1)
        {
            for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
            {
                if (pAppCh[ch].nState != APPCH_USABLE) continue;

                pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

                pEventInfo = &pCh->EventInfo[wEvent];

                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidateAppCh(nReference)) return -1;

            pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

            pEventInfo = &pCh->EventInfo[wEvent];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

        //座席
    case E_CHG_FlashCount:   //flash计数发生变化
        //+++START+++added by gaoliang for SC-1621客户用模拟卡录音模块，想在录音通道上检测到话机的闪断.2008/09/16

        if (nReference == -1)
        {
            for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
            {
                if (pAppCh[ch].nState != APPCH_USABLE) continue;

                pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

                if (!pCh->bEnOpInter && !pCh->RecOp.bEnOpRec) continue;

                pEventInfo = &pCh->EventInfo[wEvent];

                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidateAppCh(nReference)) return -1;

            pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

            if (!ChkInterOp(pCh) && !QueryOpRec(pCh)) return -1;

            pEventInfo = &pCh->EventInfo[wEvent];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

        //+++END+++added by gaoliang for SC-1621客户用模拟卡录音模块，想在录音通道上检测到话机的闪断.2008/09/16

    case E_CHG_HookState:   //Hook状态发生变化

        if (nReference == -1)
        {
            for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
            {
                if (pAppCh[ch].nState != APPCH_USABLE) continue;

                pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
				
				//++start++ update by fr for em analog at 20110920
				//if (!pCh->bEnOpInter) continue;
                if (!pCh->bEnOpInter && pCh->nHwChType != EMC_CH) continue;
				//++end ++ update by fr for em analog at 20110920

                pEventInfo = &pCh->EventInfo[wEvent];

                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidateAppCh(nReference)) return -1;

            pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

            if (!ChkInterOp(pCh)) return -1;

            pEventInfo = &pCh->EventInfo[wEvent];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

    case E_OverallEnergy:

        if (nReference == -1)
        {
            for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
            {
                if (pAppCh[ch].nState != APPCH_USABLE) continue;

                pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

                if (!pCh->bEnOpTA) continue;

                pEventInfo = &pCh->EventInfo[wEvent];

                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidateAppCh(nReference)) return -1;

            pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

            if (!QueryOpToneAnalyze(pCh)) return -1;

            pEventInfo = &pCh->EventInfo[wEvent];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

    case E_CHG_PeakFrq:    //PeakFrq有变化

        if (nReference == -1)
        {
            for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
            {
                if (pAppCh[ch].nState != APPCH_USABLE) continue;

                pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

                if (!pCh->bEnOpTA) continue;

                pEventInfo = &pCh->EventInfo[wEvent];

                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidateAppCh(nReference)) return -1;

            pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

            if (!QueryOpToneAnalyze(pCh)) return -1;

            pEventInfo = &pCh->EventInfo[wEvent];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

        //信号音检测
    case E_CHG_ToneAnalyze:    //信号音分析结果变化事件
// case E_OverallEnergy:
    case E_CHG_OvrlEnrgLevel:   //全频能量标识输出事件
    case E_CHG_BusyTone:    //忙音计数变化事件
    case E_CHG_BusyToneEx:    //松散忙音变化
    case E_CHG_VocFxFlag:    //单音频信号音电平变化
    case E_CHG_ToneValue:    //信号音电平变化
    case E_CHG_RingEchoToneTime:
    case E_CHG_RingEchoToneCnt:
    case E_CHG_AMD://added by schuhwy
// case E_CHG_PeakFrq:     //PeakFrq有变化
        //+++START+++ added by sh for New Tone Detector, 2008-05-13.
    case E_CHG_ToneDetector:
    case E_CHG_ToneDetectorItem:
        //+++ END +++ added by sh for New Tone Detector, 2008-05-13.

        if (nReference == -1)
        {
            for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
            {
                if (pAppCh[ch].nState != APPCH_USABLE) continue;

                pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
#ifdef OCT_LINUX
#else
                if (!pCh->bEnOpTA) continue;
#endif

                pEventInfo = &pCh->EventInfo[wEvent];

                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidateAppCh(nReference)) return -1;

            pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
#ifdef OCT_LINUX
#else
            if (!QueryOpToneAnalyze(pCh)) return -1;
#endif

            pEventInfo = &pCh->EventInfo[wEvent];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

    case E_SYS_BargeIn:    //检测到BargeIn
    case E_SYS_NoSound:    //检测到NoSound

        if (nReference == -1)
        {
            for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
            {
                if (pAppCh[ch].nState != APPCH_USABLE) continue;

                pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

                if (!QueryOpBargeIn(pCh, FALSE)) continue;

                pEventInfo = &pCh->EventInfo[wEvent];

                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidateAppCh(nReference)) return -1;

            pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

            if (!QueryOpBargeIn(pCh, TRUE)) return -1;

            pEventInfo = &pCh->EventInfo[wEvent];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

        //定时器
    case E_SYS_TIMEOUT:    //定时器事件

        if (nReference == -1)
        {
            for (ch = 0; ch < MAX_SSM_TIMER; ch++)
            {
                SsmTimer[ch].bState = 0;
                pEventInfo = &SsmTimer[ch].TimeEventInfo;
                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            pEventInfo = &SsmTimer[nReference].TimeEventInfo;
            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

        //信令监控
    case E_CHG_SpyState:    //被监控电路的接续状态通知事件
    case E_CHG_SpyLinkStatus:   //被监控的PCM链路状态通知事件
        //+++start+++ added by cxq for E_CHG_SpyState事件, 2005.11.15
	case E_CHG_SpyHangupInfo:			//被监控电路谁先挂机通知事件
        if (nReference == -1)
        {
            for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
            {
                if (pAppCh[ch].nState != APPCH_USABLE) continue;

                pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

                pEventInfo = &pCh->EventInfo[wEvent];

                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidateAppCh(nReference)) return -1;

            pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

            pEventInfo = &pCh->EventInfo[wEvent];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        //+++ end +++ added by cxq for E_CHG_SpyState事件, 2005.11.15
        break;

        //+++START+++  added by yxh for 2B+D, 2004.12.23
        //数字电话录音卡
    case E_RCV_DTR_AUDIO:  //0x0034 //语音通道开关事件
    case E_RCV_DTR_HOOK:  //0x0035 //摘挂机事件
    case E_RCV_DTR_LAMP:  //0x0036 //灯状态变化事件
    case E_RCV_DTR_FKEY:  //0x0037 //Function Key 事件
    case E_RCV_DTR_DKEY:  //0x0038 //Dial Key 事件
    case E_RCV_DTR_VOX:   //0x0039 //VOX开关事件
    case E_RCV_DTR_DISPLAY:  //0x003a //显示事件
    case E_RCV_DTR_DIRECTION: //0x003b //呼叫方向事件
    case E_RCV_DTR_RING:  //0x003c //振铃事件 //added by yxh for Siemens, 2005.03.07
        if (nReference == -1)
        {
            for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
            {
                if (pAppCh[ch].nState != APPCH_USABLE) continue;

                pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

                if (!QueryOpDTRC(pCh, FALSE)) continue;

                pEventInfo = &pCh->EventInfo[wEvent];

                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (!ValidateAppCh(nReference)) return -1;

            pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

            if (!QueryOpDTRC(pCh, TRUE)) return -1;

            pEventInfo = &pCh->EventInfo[wEvent];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

        //+++ END +++  added by yxh for 2B+D, 2004.12.23

        //+++begin+++ added by xxb, for new no voice res circuit,2005.07.28
    case E_CHG_CICRxPhoNumBuf:

        if (nReference == -1)
        {
            for (pCic = IsupCfg.pCicInfo; pCic < IsupCfg.pCicInfo + IsupCfg.wMaxCic; pCic++)
            {
                pEventInfo = &pCic->evtCICRxPhoNumBuf;
                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            pcm = nReference / 32;
            ts = nReference % 32;

            if (pcm < 0 || pcm >= nMaxPcm) break;

            if (IsupCfg.wCicToCicIdx[pcm][ts] == INVALID_ISUPCIC_INDEX) break;

            pCic = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[pcm][ts];

            pEventInfo = &pCic->evtCICRxPhoNumBuf;

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

    case E_CHG_CICState:

        if (nReference == -1)
        {
            for (pCic = IsupCfg.pCicInfo; pCic < IsupCfg.pCicInfo + IsupCfg.wMaxCic; pCic++)
            {
                pEventInfo = &pCic->evtCICState;
                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            pcm = nReference / 32;
            ts = nReference % 32;

            if (pcm < 0 || pcm >= nMaxPcm) break;

            if (IsupCfg.wCicToCicIdx[pcm][ts] == INVALID_ISUPCIC_INDEX) break;

            pCic = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[pcm][ts];

            pEventInfo = &pCic->evtCICState;

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

    case E_PROC_CICAutoDial:

        if (nReference == -1)
        {
            for (pCic = IsupCfg.pCicInfo; pCic < IsupCfg.pCicInfo + IsupCfg.wMaxCic; pCic++)
            {
                pEventInfo = &pCic->evtCICAutoDial;
                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            pcm = nReference / 32;
            ts = nReference % 32;

            if (pcm < 0 || pcm >= nMaxPcm) break;

            if (IsupCfg.wCicToCicIdx[pcm][ts] == INVALID_ISUPCIC_INDEX) break;

            pCic = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[pcm][ts];

            pEventInfo = &pCic->evtCICAutoDial;

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

        //+++end+++ added by xxb, for new no voice res circuit,2005.07.28

//+++START+++ added by yushu for 061027-NEW-上海欣国-增加ISUP信令中的消息类型C_ISUP_PARAM_UTUINF（用户到用户信息）, 2006-11-7
    case E_RCV_Ss7IsupUtuinf:

        if (nReference == -1)
        {
            for (pCic = IsupCfg.pCicInfo; pCic < IsupCfg.pCicInfo + IsupCfg.wMaxCic; pCic++)
            {
                pEventInfo = &pCic->evtSs7IsupUtuinf;
                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                {
                    pEventInfo->EventSetInfo = *pEventSet;
                }
            }
        }
        else
        {
            pcm = nReference / 32;
            ts = nReference % 32;

            if (pcm < 0 || pcm >= nMaxPcm) break;

            if (IsupCfg.wCicToCicIdx[pcm][ts] == INVALID_ISUPCIC_INDEX) break;

            pCic = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[pcm][ts];

            pEventInfo = &pCic->evtSs7IsupUtuinf;

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
            {
                pEventInfo->EventSetInfo = *pEventSet;
            }
        }

        break;

//+++ END +++ added by yushu for 061027-NEW-上海欣国-增加ISUP信令中的消息类型C_ISUP_PARAM_UTUINF（用户到用户信息）, 2006-11-7
        //+++START+++added by gaoliang for SC-1300 客户希望我方驱动提供一个驱动收到cpg消息的事件2008/07/10
    case E_RCV_Ss7IsupCpg:

        if (nReference == -1)
        {
            for (pCic = IsupCfg.pCicInfo; pCic < IsupCfg.pCicInfo + IsupCfg.wMaxCic; pCic++)
            {
                pEventInfo = &pCic->evtSs7IsupCpg;
                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                {
                    pEventInfo->EventSetInfo = *pEventSet;
                }
            }
        }
        else
        {
            pcm = nReference / 32;
            ts = nReference % 32;

            if (pcm < 0 || pcm >= nMaxPcm) break;

            if (IsupCfg.wCicToCicIdx[pcm][ts] == INVALID_ISUPCIC_INDEX) break;

            pCic = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[pcm][ts];

            pEventInfo = &pCic->evtSs7IsupCpg;

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
            {
                pEventInfo->EventSetInfo = *pEventSet;
            }
        }

        break;

        //+++END+++added by gaoliang for SC-1300 客户希望我方驱动提供一个驱动收到cpg消息的事件2008/07/10
        //+++start+++ added by xxh for Get Event of SsmGetMtp2Status, 2006.12.18
    case E_CHG_Mtp2Status:

        if (nReference == -1)
        {
            for (ch = 0; ch < MAX_SS7LINK; ch++)	//结构体全部初始化，但不代表会抛出事件，而不初始化会有问题！
            {
                pEventInfo = &LinkMtp2StatusEvt[ch];
                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (nReference > MAX_SS7LINK) return -1;

            pEventInfo = &LinkMtp2StatusEvt[nReference];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

    case E_RCV_SS7Mtp2Msu:

        if (nReference == -1)
        {
            for (ch = 0; ch < nMaxSs7Link; ch++)
            {
                pEventInfo = &RcvMtp2MsuEvt[ch];
                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (nReference > nMaxSs7Link) return -1;

            pEventInfo = &RcvMtp2MsuEvt[nReference];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

	case E_Ss7_L2ToL3_IND:
		if (nReference == -1)
        {
            for (ch = 0; ch < nMaxSs7Link; ch++)
            {
                pEventInfo = &Ss7Link[ch].evt_ss7_l2tol3_ind;
                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                    pEventInfo->EventSetInfo = *pEventSet;
            }
        }
        else
        {
            if (nReference > nMaxSs7Link) return -1;

            pEventInfo = &Ss7Link[nReference].evt_ss7_l2tol3_ind;

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
                pEventInfo->EventSetInfo = *pEventSet;
        }

        break;

        //+++end+++  added by xxh for Get Event of SsmGetMtp2Status, 2006.12.18
        //+++START+++ added by yxh for DST EVENT, 2006.6.27
    case E_RCV_DSTDChannel:
    {
        if (nReference == -1)
        {
            for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
            {
                if (pAppCh[ch].nState != APPCH_USABLE) continue;

                pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

                if (!QueryOpDTRC(pCh, FALSE)) continue;

                pEventInfo = &pCh->EventInfo[wEvent];

                pEventInfo->bEnable = bEnable;

                if (pEventSet)
                {
                    pEventInfo->EventSetInfo = *pEventSet;
                }
            }
        }
        else
        {
            if (!ValidateAppCh(nReference)) return -1;

            pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

            if (!QueryOpDTRC(pCh, TRUE)) return -1;

            pEventInfo = &pCh->EventInfo[wEvent];

            pEventInfo->bEnable = bEnable;

            if (pEventSet)
            {
                pEventInfo->EventSetInfo = *pEventSet;
            }
        }
    }

    break;
    //+++ END +++ added by yxh for DST EVENT, 2006.6.27
    //+++start+++ added by wangfeng for get event of SsmGetSs7SpyMsu, 2008.04.29
    case E_RCV_Ss7SpyMsu: //SS7 SPYMSU 接收事件通知
        pEventInfo = &Ss7SpyMsuEvent;
        pEventInfo->bEnable = bEnable;

        if (pEventSet)
            pEventInfo->EventSetInfo = *pEventSet;

        break;
	//+++end+++		added by wangfeng for get event of SsmGetSs7SpyMsu, 2008.04.29
/*add by qiweiguang for sc-2325*/
	case E_REFER_Status:
		if(nReference == -1)
		{
			for(ch=0; ch<Cfg.nMaxAppCh; ch++)
			{
				if(pAppCh[ch].nState != APPCH_USABLE) continue;
				pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
				
				pEventInfo = &pCh->EventInfo[wEvent];
				pEventInfo->bEnable = bEnable;
				if (pEventSet)
					pEventInfo->EventSetInfo = *pEventSet;
			}
		}
		else
		{
			if (!ValidateAppCh(nReference)) return -1;				
			pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
			
			pEventInfo = &pCh->EventInfo[wEvent];
			pEventInfo->bEnable = bEnable;
			if (pEventSet)
				pEventInfo->EventSetInfo = *pEventSet;
		}
		break;
		/*add end*/
		//+++start+++	added by wangfeng for synIPR, 2011.07.12
	case E_RCV_IPR_DChannel:
		pEventInfo = &IPRDChEvtInfo;
		pEventInfo->bEnable = bEnable;
		if(pEventSet)
			pEventInfo->EventSetInfo = *pEventSet;
		break;
	case E_RCV_IPR_DONGLE_ADDED:
		pEventInfo = &IPRDongleAddedEvtInfo;
		pEventInfo->bEnable = bEnable;
		if(pEventSet)
			pEventInfo->EventSetInfo = *pEventSet;
		break;
	case E_RCV_IPR_DONGLE_REMOVED:
		pEventInfo = &IPRDongleRemovedEvtInfo;
		pEventInfo->bEnable = bEnable;
		if(pEventSet)
			pEventInfo->EventSetInfo = *pEventSet;
		break;
	case E_RCV_IPA_DONGLE_ADDED:
		pEventInfo = &IPADongleAddedEvtInfo;
		pEventInfo->bEnable = bEnable;
		if(pEventSet)
			pEventInfo->EventSetInfo = *pEventSet;
		break;
	case E_RCV_IPA_DONGLE_REMOVED:
		pEventInfo = &IPADongleRemovedEvtInfo;
		pEventInfo->bEnable = bEnable;
		if(pEventSet)
			pEventInfo->EventSetInfo = *pEventSet;
		break;
	case E_RCV_IPR_NIC_LINKED:
		pEventInfo = &IPRNICLinkedEvtInfo;
		pEventInfo->bEnable = bEnable;
		if(pEventSet)
			pEventInfo->EventSetInfo = *pEventSet;
		break;
	case E_RCV_IPR_NIC_UNLINKED:
		pEventInfo = &IPRNICUnlinkedEvtInfo;
		pEventInfo->bEnable = bEnable;
		if(pEventSet)
			pEventInfo->EventSetInfo = *pEventSet;
		break;
	case E_RCV_IPR_AUTH_OVERFLOW:
		pEventInfo = &IPRAuthOverflowEvtInfo;
		pEventInfo->bEnable = bEnable;
		if(pEventSet)
			pEventInfo->EventSetInfo = *pEventSet;
		break;
	case E_RCV_IPR_MEDIA_SESSION_STARTED:
		pEventInfo = &IPRMediaSessionStartedEvtInfo;
		pEventInfo->bEnable = bEnable;
		if(pEventSet)
			pEventInfo->EventSetInfo = *pEventSet;
		break;
	case E_RCV_IPR_MEDIA_SESSION_STOPED:
		pEventInfo = &IPRMediaSessionStopedEvtInfo;
		pEventInfo->bEnable = bEnable;
		if(pEventSet)
			pEventInfo->EventSetInfo = *pEventSet;
		break;
	case E_RCV_IPR_MEDIA_SESSION_STARTED_TOO:
		pEventInfo = &IPRMediaSessionStartedTooEvtInfo;
		pEventInfo->bEnable = bEnable;
		if(pEventSet)
			pEventInfo->EventSetInfo = *pEventSet;
		break;
	case E_RCV_IPR_MEDIA_SESSION_FOWARDING:
		pEventInfo = &IPRMediaSessionFowardingEvtInfo;
		pEventInfo->bEnable = bEnable;
		if(pEventSet)
			pEventInfo->EventSetInfo = *pEventSet;
		break;
	case E_RCV_IPR_MEDIA_SESSION_FOWARD_STOPED:
		pEventInfo = &IPRMediaSessionFowardStopedEvtInfo;
		pEventInfo->bEnable = bEnable;
		if(pEventSet)
			pEventInfo->EventSetInfo = *pEventSet;
		break;
	case E_RCV_IPR_STATION_ADDED:
		pEventInfo = &IPRStationAddedEvtInfo;
		pEventInfo->bEnable = bEnable;
		if(pEventSet)
			pEventInfo->EventSetInfo = *pEventSet;
		break;
	case E_RCV_IPR_STATION_REMOVED:
		pEventInfo = &IPRStationRemovedEvtInfo;
		pEventInfo->bEnable = bEnable;
		if(pEventSet)
			pEventInfo->EventSetInfo = *pEventSet;
		break;
		//+++ end +++	added by wangfeng for synIPR, 2011.07.12
		//+++start+++ added by netwolf for SynIPR,2011.07.22
	case E_IPR_LINK_REC_SLAVER_CONNECTED:
		pEventInfo = &IPRRecSlaverConnectEvtInfo;
		pEventInfo->bEnable = bEnable;
		if(pEventSet)
			pEventInfo->EventSetInfo = *pEventSet;
		break;
	case E_IPR_LINK_REC_SLAVER_DISCONNECTED:
		pEventInfo = &IPRRecSlaverDisConnectEvtInfo;
		pEventInfo->bEnable = bEnable;
		if(pEventSet)
			pEventInfo->EventSetInfo = *pEventSet;
		break;
	case E_IPR_SLAVER_INIT_CB:
		pEventInfo = &IPRRecSlaverInit;
		pEventInfo->bEnable = bEnable;
		if(pEventSet)
			pEventInfo->EventSetInfo = *pEventSet;
		break;
	case E_IPR_ACTIVE_SESSION_CB:
	case E_IPR_DEACTIVE_SESSION_CB:
	case E_IPR_ACTIVE_AND_REC_CB:
	case E_IPR_DEACTIVE_AND_STOPREC_CB:
	case E_IPR_START_REC_CB:
	case E_IPR_STOP_REC_CB:
	case E_IPR_PAUSE_REC_CB:
	case E_IPR_RESTART_REC_CB:
	case E_IPR_RCV_DTMF:
	//+++start+++ added by fw for SC-4588, 2010.4.21
	case E_RCV_SPY_CAS:
	case E_RCV_PRACK:
		if(-1 == nReference)
		{
			for(ch = 0; ch < Cfg.nMaxAppCh; ch++)
			{
				if(pAppCh[ch].nState != APPCH_USABLE)
				{
					continue;
				}
				pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
				
				pEventInfo = &pCh->EventInfo[wEvent];
				pEventInfo->bEnable = bEnable;
				if (pEventSet)
				{
					pEventInfo->EventSetInfo = *pEventSet;
				}
			}
		}
		else
		{
			if (!ValidateAppCh(nReference)) 
			{
				return -1;				
			}
			pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
			
			pEventInfo = &pCh->EventInfo[wEvent];
			pEventInfo->bEnable = bEnable;
			if (pEventSet)
			{
				pEventInfo->EventSetInfo = *pEventSet;
			}
		}
		break;
	case E_IPR_START_SLAVER_CB:
		pEventInfo = &IPRRecSlaverStartEvtInfo;
		pEventInfo->bEnable = bEnable;
		if(pEventSet)
			pEventInfo->EventSetInfo = *pEventSet;
		break;
	case E_IPR_CLOSE_SLAVER_CB:
		pEventInfo = &IPRRecSlaverCloseEvtInfo;
		pEventInfo->bEnable = bEnable;
		if(pEventSet)
			pEventInfo->EventSetInfo = *pEventSet;
		break;
	//+++end+++ added by fw for SC-4588, 2010.4.21
/*add end*/
	case E_CHG_BUSY:
		pEventInfo = &IPHaveNoIdleCh;
		pEventInfo->bEnable = bEnable;
		if(pEventSet)
			pEventInfo->EventSetInfo = *pEventSet;
		break;
    default:
        break;
    }

    return 0;
}

//+++START+++ masked by yxh for DST, 2006.6.15
/*
void EventFilter(WORD wEvent, int nReference, DWORD dwParam)
{
 PCH_INFO pCh;
 DWORD  dw;
 PEVENT_INFO pEventInfo = NULL;
 PISUPCIC_INFO pCic;//added by xxb, for new no voice res circuit,2005.07.28
 int   pcm, ts;//added by xxb, for new no voice res circuit,2005.07.28

 //+++start+++ added by cxq for 杭州东创-采用8B卡与交换机对接，做呼出测试报错, 2006.10.24
 if(nReference == -1)
  return;
 //+++ end +++ added by cxq for 杭州东创-采用8B卡与交换机对接，做呼出测试报错, 2006.10.24

 switch(wEvent)
 {
 //语音识别
 case E_PROC_Recognize: //语音识别结束事件
  pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
  pEventInfo = &pCh->EventInfo[wEvent];
  break;
 //ISDN呼叫
 case E_CHG_ISDNStatus: //ISDN底层状态改变事件
  pEventInfo = &PcmInfo[nReference].LapdToDss1StatusEvt;
  break;
 //PCM线路同步状态
 case E_CHG_PcmLinkStatus: //PCM线路同步状态改变事件
  pEventInfo = &PcmInfo[nReference].PcmLinkStatusEvt;
  break;

 //ss7
 case E_RCV_Ss7Msu: //SS7 MSU接收通知事件
  pEventInfo = &Q_C4RWriteEvent;
  break;

 case E_CHG_Mtp3State: //Mtp3状态改变事件
  pEventInfo = &DpcList[nReference].Mtp3StateEvent;
  break;

 //传真
 case E_CHG_FaxChState: //传真通道传真状态改变事件
 case E_CHG_FaxPages: //传真接收/发送页结束事件
 case E_PROC_FaxEnd: //传真结束事件
  pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
  pEventInfo = &pCh->EventInfo[wEvent];
  break;

 //录音通道
 case E_CHG_LineVoltage: //录音通道线路电压变化事件
  pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
  pEventInfo = &pCh->EventInfo[wEvent];
  if(pCh->wOutCurVabs >= dwParam)
   dw = pCh->wOutCurVabs - dwParam;
  else
   dw = dwParam - pCh->wOutCurVabs;
  if(dw < pEventInfo->EventSetInfo.dwOutCondition) return;
  else pCh->wOutCurVabs = (WORD)dwParam;
  break;

 //ss1
 case E_RCV_CAS: //接收到的CAS值有变化
 case E_RCV_R2: //收到新的R2 值
  pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
  pEventInfo = &pCh->EventInfo[wEvent];
  break;


 //DTMF接收
 case E_PROC_WaitDTMF: //WaitDTMF任务结束事件
 case E_CHG_RcvDTMF:
  pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
  pEventInfo = &pCh->EventInfo[wEvent];
  break;

 //DTMF发送
 case E_PROC_SendDTMF: //发送DTMF任务结束事件
  pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
  pEventInfo = &pCh->EventInfo[wEvent];
  break;

 //发送闪断
 case E_PROC_SendFlash: //发送闪断任务结束事件
  pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
  pEventInfo = &pCh->EventInfo[wEvent];
  break;


 //放音
 case E_PROC_PlayEnd: //放音任务结束
 case E_PROC_PlayFile: //文件放音进程指示
 case E_PROC_PlayFileList: //文件列表放音进程指示
 case E_PROC_PlayMem: //内存放音进程指示
 //FSK发送
 case E_PROC_SendFSK: //发送FSK任务结束事件
  pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
  pEventInfo = &pCh->EventInfo[wEvent];
  break;

 //录音
 case E_PROC_RecordEnd: //录音任务结束
 case E_PROC_RecordFile: //文件录音任务进展指示
 case E_PROC_RecordMem: //内存录音任务进展指示
  pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
  pEventInfo = &pCh->EventInfo[wEvent];
  break;

 //FSK接收
 case E_PROC_RcvFSK: //RcvFSK任务结束
  pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
  pEventInfo = &pCh->EventInfo[wEvent];
  break;

 case E_CHG_RemotePCMBlock:
  pEventInfo = &PcmInfo[nReference].RemotePCMBlockEvt;
  break;

 //呼叫控制
 case E_CHG_ChState: //通道状态发生变化
 case E_PROC_AutoDial: //AutoDial任务有进展
 case E_CHG_RemoteChBlock:
 case E_SYS_ActualPickup: //外线通道实际摘机
 case E_CHG_RingFlag: //铃流电平变化
 case E_CHG_RingCount: //振铃计数变化
 case E_CHG_CIDExBuf: //CID扩展接收缓冲区变化
 case E_CHG_RxPhoNumBuf: //被叫号码接收缓冲区变化
 case E_CHG_PolarRvrsCount: //外线通道极性反转
 case E_SYS_RemotePickup: //模拟电话线相对能量算法检测被叫摘机
  pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
  pEventInfo = &pCh->EventInfo[wEvent];
  break;

 //座席
 case E_CHG_FlashCount: //flash计数发生变化
 case E_CHG_HookState: //Hook状态发生变化
  pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
  pEventInfo = &pCh->EventInfo[wEvent];
  break;

 case E_OverallEnergy:
  pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
  pEventInfo = &pCh->EventInfo[wEvent];
  if(pCh->dwOutOverallEnergy >= dwParam)
   dw = pCh->dwOutOverallEnergy - dwParam;
  else
   dw = dwParam - pCh->dwOutOverallEnergy;
  if(dw < pEventInfo->EventSetInfo.dwOutCondition) return;
  else pCh->dwOutOverallEnergy = dwParam;
  break;

 case E_CHG_PeakFrq: //PeakFrq有变化
  pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
  pEventInfo = &pCh->EventInfo[wEvent];
  if(pCh->dwOutPeakFreq >= dwParam)
   dw = pCh->dwOutPeakFreq - dwParam;
  else
   dw = dwParam - pCh->dwOutPeakFreq;
  if(dw < pEventInfo->EventSetInfo.dwOutCondition) return;
  else pCh->dwOutPeakFreq = dwParam;
  break;

 //信号音检测
 case E_CHG_ToneAnalyze: //信号音分析结果变化事件
 case E_CHG_OvrlEnrgLevel: //全频能量标识输出事件
 case E_CHG_BusyTone: //忙音计数变化事件
 case E_CHG_BusyToneEx: //松散忙音变化
 case E_CHG_VocFxFlag: //单音频信号音电平变化
 case E_CHG_ToneValue: //信号音电平变化
 case E_CHG_RingEchoToneTime:
  pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
  pEventInfo = &pCh->EventInfo[wEvent];
  break;

 case E_SYS_BargeIn: //检测到BargeIn
 case E_SYS_NoSound: //检测到NoSound
  pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
  pEventInfo = &pCh->EventInfo[wEvent];
  break;

 //定时器
 case E_SYS_TIMEOUT: //定时器事件
  pEventInfo = &SsmTimer[nReference].TimeEventInfo;
  break;

 //信令监控
 case E_CHG_SpyState: //被监控电路的接续状态通知事件
 case E_CHG_SpyLinkStatus: //被监控的PCM链路状态通知事件
  //+++start+++ added by cxq for E_CHG_SpyState事件, 2005.11.15
  pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
  pEventInfo = &pCh->EventInfo[wEvent];
  //+++ end +++ added by cxq for E_CHG_SpyState事件, 2005.11.15
  break;

 //+++START+++  added by yxh for 2B+D, 2004.12.23
 //数字电话录音卡
 case E_RCV_DTR_AUDIO: //0x0034 //语音通道开关事件
 case E_RCV_DTR_HOOK: //0x0035 //摘挂机事件
 case E_RCV_DTR_LAMP: //0x0036 //灯状态变化事件
 case E_RCV_DTR_FKEY: //0x0037 //Function Key 事件
 case E_RCV_DTR_DKEY: //0x0038 //Dial Key 事件
 case E_RCV_DTR_VOX:  //0x0039 //VOX开关事件
 case E_RCV_DTR_DISPLAY: //0x003a //显示事件
 case E_RCV_DTR_DIRECTION: //0x003b //呼叫方向事件
 case E_RCV_DTR_RING: //0x003c //振铃事件 //added by yxh for Siemens, 2005.03.07
  pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
  pEventInfo = &pCh->EventInfo[wEvent];
  //+++start+++ added by lgj for NorStar,2006.11.06
  if(pCh->wPBXType == ISDN || pCh->wPBXType == SAMSUNG || pCh->wPBXType == NORSTAR)
  {
   return;
  }
  //+++ end +++ added by lgj for NorStar,2006.11.06
  break;
 //+++ END +++  added by yxh for 2B+D, 2004.12.23
 //+++begin+++ added by xxb, for new no voice res circuit,2005.07.28
 case E_CHG_CICRxPhoNumBuf:
  pcm = nReference/32;
  ts = nReference%32;
  pCic = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[pcm][ts];
  pEventInfo = &pCic->evtCICRxPhoNumBuf;
  break;

 case E_CHG_CICState:
  pcm = nReference/32;
  ts = nReference%32;
  pCic = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[pcm][ts];
  pEventInfo = &pCic->evtCICState;
  break;

 case E_PROC_CICAutoDial:
  pcm = nReference/32;
  ts = nReference%32;
  pCic = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[pcm][ts];
  pEventInfo = &pCic->evtCICAutoDial;
  break;
 //+++end+++ added by xxb, for new no voice res circuit,2005.07.28

//+++START+++ added by yushu for 061027-NEW-上海欣国-增加ISUP信令中的消息类型C_ISUP_PARAM_UTUINF（用户到用户信息）, 2006-11-7
 case E_RCV_Ss7IsupUtuinf:
  pCic = IsupCfg.pCicInfo + Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh].wCicIndex;
  pEventInfo = &pCic->evtSs7IsupUtuinf;
  break;
//+++ END +++ added by yushu for 061027-NEW-上海欣国-增加ISUP信令中的消息类型C_ISUP_PARAM_UTUINF（用户到用户信息）, 2006-11-7
 //+++start+++ added by xxh for Get Event of SsmGetMtp2Status, 2006.12.18
 case E_CHG_Mtp2Status:
  pEventInfo = &LinkMtp2StatusEvt[nReference];
  break;
 //+++end+++  added by xxh for Get Event of SsmGetMtp2Status, 2006.12.18
 default:
  break;
 }

 if (pEventInfo)
 {
  if(pEventInfo->bEnable)
  {
   //+++start+++ added by xxh for write api to log, 2006.12.11
   //对指定的事件也进行写日志操作
   if((Cfg.bApiDbg == OUTPUT_MSG_TO_LOG || Cfg.bApiDbg == OUTPUT_MSG_API_TO_LOG)
   && ((Cfg.nEventStart == -1 || wEvent >= (WORD)Cfg.nEventStart) && (Cfg.nEventEnd == -1 || wEvent <= (WORD)Cfg.nEventEnd))
   && ((Cfg.nChStart == -1 || nReference >= (WORD)Cfg.nChStart) && (Cfg.nChEnd == -1 || nReference <= (WORD)Cfg.nChEnd))
     )//范围内事件输出
    WriteEventToLog(wEvent, nReference, dwParam);
   //+++end+++  added by xxh for write api to log, 2006.12.11
   if(pEventInfo->EventSetInfo.dwWorkMode == EVENT_MESSAGE)
   {
    PostMessage((HWND)pEventInfo->EventSetInfo.lpHandlerParam,
     wEvent + WM_USER,
     nReference,
     dwParam);
   }
   else if (pEventInfo->EventSetInfo.dwWorkMode == EVENT_POLLING)
   {
    PMESSAGE_INFO pMsg;
    if(pMsg = (PMESSAGE_INFO)FIFO_TryAppendMsg(pEventqueue, sizeof(MESSAGE_INFO)))
    {
     pMsg->wEventCode = wEvent;
     pMsg->nReference = nReference;
     pMsg->dwParam = dwParam;
     FIFO_UpdateAppendMsg(pEventqueue, sizeof(MESSAGE_INFO));
     SetEvent(hEventqueueWrite);
    }
    else
    {
     DbgPrint("Warning: queue %s full!!!", pEventqueue->szName);
    }
   }
   else if (pEventInfo->EventSetInfo.dwWorkMode == EVENT_CALLBACK)
   {
    PCALLBACK_MSG_INFO pCallBackMsg;
    if(pCallBackMsg = (PCALLBACK_MSG_INFO)FIFO_TryAppendMsg(pEventqueue, sizeof(CALLBACK_MSG_INFO)))
    {
     pCallBackMsg->lpfnCallback = pEventInfo->EventSetInfo.lpHandlerParam;
     pCallBackMsg->wEventCode = wEvent;
     pCallBackMsg->nReference = nReference;
     pCallBackMsg->dwParam = dwParam;
     pCallBackMsg->dwUser = pEventInfo->EventSetInfo.dwUser;
     FIFO_UpdateAppendMsg(pEventqueue, sizeof(CALLBACK_MSG_INFO));
     SetEvent(hEventqueueWrite);
    }
    else
    {
     DbgPrint("Warning: queue %s full!!!", pEventqueue->szName);
    }
   }
  }
 }
}
*/
//+++ END +++ masked by yxh for DST, 2006.6.15

//+++START+++ added by yxh for DST EVENT, 2006.6.29
int EventFilter(WORD wEvent, int nReference, DWORD dwParam)
{
	int	ret;
    SSM_SIMPLEEVENT SimpleEvent;

	if(nReference == -1)	return -1;	//added by sh for 070612-bug-个人用户-事件回调Demo程序在调试模式下，会报内存错误, 2007-10-29

    memset(&SimpleEvent, 0, sizeof(SSM_SIMPLEEVENT));

    SimpleEvent.wEventCode = wEvent;

    SimpleEvent.nReference = nReference;

    SimpleEvent.dwParam = dwParam;

    // +++Start+++ modified by hunnad for eventlock,2007.12.18
    EnterCriticalSection(&csEventFilterLock);
	ret = EventFilterA(&SimpleEvent, NULL);

    LeaveCriticalSection(&csEventFilterLock);

    // +++End+++ modified by hunnad for eventlock,2007.12.18

	return ret;
}

int EventFilterA(PSSM_SIMPLEEVENT pSimpleEvent, PUCHAR pucBuffer)
{
    const WORD wEvent = pSimpleEvent->wEventCode;
    const int nReference = pSimpleEvent->nReference;
    const DWORD dwParam = pSimpleEvent->dwParam;
    const DWORD dwDataLength = pSimpleEvent->dwDataLength;
    DWORD dwLcdLength = pSimpleEvent->dwDataLength;

	DWORD dwSubReason,dwXtraInfo,dwEventFlag;
	PSSM_SIMPLEEVENT pSimpleEventForLog;

    PCH_INFO pCh;
    DWORD  dw;
    PEVENT_INFO pEventInfo = NULL;
    PISUPCIC_INFO pCic;
    int   pcm, ts;

    DWORD dwBytes;
    PFIFOMSGITEM pMsgItem;
    PUCHAR puc;

	if(nReference == -1)	return -1;

    switch (wEvent)
    {
        //语音识别
    case E_PROC_Recognize: //语音识别结束事件
        pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
        pEventInfo = &pCh->EventInfo[wEvent];
        break;
        //ISDN呼叫
    case E_CHG_ISDNStatus: //ISDN底层状态改变事件
        pEventInfo = &PcmInfo[nReference].LapdToDss1StatusEvt;
        break;
        //PCM线路同步状态
    case E_CHG_PcmLinkStatus: //PCM线路同步状态改变事件
        pEventInfo = &PcmInfo[nReference].PcmLinkStatusEvt;
        break;

        //ss7
    case E_RCV_Ss7Msu: //SS7 MSU接收通知事件
        pEventInfo = &Q_C4RWriteEvent;
        break;

    case E_CHG_Mtp3State: //Mtp3状态改变事件
        pEventInfo = &DpcList[nReference].Mtp3StateEvent;
        break;

        //传真
    case E_CHG_FaxChState: //传真通道传真状态改变事件
    case E_CHG_FaxPages: //传真接收/发送页结束事件
    case E_PROC_FaxEnd:  //传真结束事件
    case E_PROC_FaxDcnTag: //传真完整结束事件 //added by xxh for SC-847, 2008.5.6
        pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
        pEventInfo = &pCh->EventInfo[wEvent];
        break;

        //录音通道
    case E_CHG_LineVoltage: //录音通道线路电压变化事件
        pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
        pEventInfo = &pCh->EventInfo[wEvent];

        if (pCh->wOutCurVabs >= dwParam)
            dw = pCh->wOutCurVabs - dwParam;
        else
            dw = dwParam - pCh->wOutCurVabs;
		if(dw < pEventInfo->EventSetInfo.dwOutCondition) return -1;
        else pCh->wOutCurVabs = (WORD)dwParam;

        break;

        //ss1
    case E_RCV_CAS: //接收到的CAS值有变化
    case E_RCV_R2: //收到新的R2 值
    case E_CHG_CbChStatus: //channel bank link 变化 //Add by pgy for SC-1585 Channel bank link disconnect,2008/08/27
	case E_CHG_Pcm32LineState:
        pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

        pEventInfo = &pCh->EventInfo[wEvent];

        break;


        //DTMF接收
    case E_PROC_WaitDTMF: //WaitDTMF任务结束事件
    case E_CHG_RcvDTMF:
	case E_CHG_RcvMF:
        pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

        pEventInfo = &pCh->EventInfo[wEvent];

        break;

        //DTMF发送
    case E_PROC_SendDTMF: //发送DTMF任务结束事件
        pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

        pEventInfo = &pCh->EventInfo[wEvent];

        break;

        //发送闪断
    case E_PROC_SendFlash: //发送闪断任务结束事件
        pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

        pEventInfo = &pCh->EventInfo[wEvent];

        break;


        //放音
    case E_PROC_PlayEnd: //放音任务结束
    case E_PROC_PlayFile: //文件放音进程指示
    case E_PROC_PlayFileList: //文件列表放音进程指示
    case E_PROC_PlayMem: //内存放音进程指示
        //FSK发送
    case E_PROC_SendFSK: //发送FSK任务结束事件
        pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

        pEventInfo = &pCh->EventInfo[wEvent];

        break;

        //录音
    case E_PROC_RecordEnd: //录音任务结束
    case E_PROC_RecordFile: //文件录音任务进展指示
    case E_PROC_RecordMem: //内存录音任务进展指示
        pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

        pEventInfo = &pCh->EventInfo[wEvent];

        break;

        //FSK接收
    case E_PROC_RcvFSK: //RcvFSK任务结束
        pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

        pEventInfo = &pCh->EventInfo[wEvent];

        break;

    case E_CHG_RemotePCMBlock:
        pEventInfo = &PcmInfo[nReference].RemotePCMBlockEvt;

        break;
	case E_CHG_ISUPPCMBLOCK:
        pEventInfo = &PcmInfo[nReference].PCMBlockEvt;

        break;
        //呼叫控制
    case E_CHG_ChState: //通道状态发生变化
    case E_PROC_AutoDial: //AutoDial任务有进展
    case E_CHG_RemoteChBlock:
	case E_CHG_ISUPCHBLOCK:
    case E_SYS_ActualPickup: //外线通道实际摘机
    case E_CHG_RingFlag: //铃流电平变化
    case E_CHG_RingCount: //振铃计数变化
	case E_CHG_CallBackRingCount://回呼振铃计数变化
    case E_CHG_CIDExBuf: //CID扩展接收缓冲区变化
    case E_CHG_RxPhoNumBuf: //被叫号码接收缓冲区变化
    case E_CHG_PolarRvrsCount: //外线通道极性反转
    case E_SYS_RemotePickup: //模拟电话线相对能量算法检测被叫摘机
    case E_CHG_COR:
        pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

        pEventInfo = &pCh->EventInfo[wEvent];

        break;

        //座席
    case E_CHG_FlashCount: //flash计数发生变化
    case E_CHG_HookState: //Hook状态发生变化
        pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

        pEventInfo = &pCh->EventInfo[wEvent];

        break;

    case E_OverallEnergy:
        pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

        pEventInfo = &pCh->EventInfo[wEvent];

        if (pCh->dwOutOverallEnergy >= dwParam)
            dw = pCh->dwOutOverallEnergy - dwParam;
        else
            dw = dwParam - pCh->dwOutOverallEnergy;
		if(dw < pEventInfo->EventSetInfo.dwOutCondition) return -1;
        else pCh->dwOutOverallEnergy = dwParam;

        break;

    case E_CHG_PeakFrq: //PeakFrq有变化
        pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

        pEventInfo = &pCh->EventInfo[wEvent];

        if (pCh->dwOutPeakFreq >= dwParam)
            dw = pCh->dwOutPeakFreq - dwParam;
        else
            dw = dwParam - pCh->dwOutPeakFreq;
		if(dw < pEventInfo->EventSetInfo.dwOutCondition) return -1;
        else pCh->dwOutPeakFreq = dwParam;

        break;

        //信号音检测
    case E_CHG_ToneAnalyze: //信号音分析结果变化事件
    case E_CHG_OvrlEnrgLevel: //全频能量标识输出事件
    case E_CHG_BusyTone: //忙音计数变化事件
    case E_CHG_BusyToneEx: //松散忙音变化
    case E_CHG_VocFxFlag: //单音频信号音电平变化
    case E_CHG_ToneValue: //信号音电平变化
    case E_CHG_RingEchoToneTime:
    case E_CHG_RingEchoToneCnt:
    case E_CHG_AMD://added by schuhwy
        //+++START+++ added by sh for New Tone Detector, 2008-05-13.
    case E_CHG_ToneDetector:
    case E_CHG_ToneDetectorItem:
        //+++ END +++ added by sh for New Tone Detector, 2008-05-13.
        pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

        pEventInfo = &pCh->EventInfo[wEvent];

        break;

    case E_SYS_BargeIn: //检测到BargeIn
    case E_SYS_NoSound: //检测到NoSound
        pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

        pEventInfo = &pCh->EventInfo[wEvent];

        break;

        //定时器
    case E_SYS_TIMEOUT: //定时器事件
        pEventInfo = &SsmTimer[nReference].TimeEventInfo;

        break;

        //信令监控
    case E_CHG_SpyState: //被监控电路的接续状态通知事件
    case E_CHG_SpyLinkStatus: //被监控的PCM链路状态通知事件
	case E_CHG_SpyHangupInfo:	//提供哪一方先拆线的消息
        pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

        pEventInfo = &pCh->EventInfo[wEvent];

        break;

        //数字电话录音卡
    case E_RCV_DTR_AUDIO: //0x0034 //语音通道开关事件
    case E_RCV_DTR_HOOK: //0x0035 //摘挂机事件
    case E_RCV_DTR_LAMP: //0x0036 //灯状态变化事件
    case E_RCV_DTR_FKEY: //0x0037 //Function Key 事件
    case E_RCV_DTR_DKEY: //0x0038 //Dial Key 事件
    case E_RCV_DTR_VOX:  //0x0039 //VOX开关事件
    case E_RCV_DTR_DISPLAY: //0x003a //显示事件
    case E_RCV_DTR_DIRECTION: //0x003b //呼叫方向事件
    case E_RCV_DTR_RING: //0x003c //振铃事件
        pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];

        pEventInfo = &pCh->EventInfo[wEvent];

        //+++start+++ added by lgj for NorStar,2006.11.06
//  if(pCh->wPBXType == ISDN || pCh->wPBXType == SAMSUNG || pCh->wPBXType == NORSTAR)
//  {
//   return;
//  }
        //+++ end +++ added by lgj for NorStar,2006.11.06
        break;

    case E_CHG_CICRxPhoNumBuf:
        pcm = nReference / 32;

        ts = nReference % 32;

        pCic = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[pcm][ts];

        pEventInfo = &pCic->evtCICRxPhoNumBuf;

        break;

    case E_CHG_CICState:
        pcm = nReference / 32;

        ts = nReference % 32;

        pCic = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[pcm][ts];

        pEventInfo = &pCic->evtCICState;

        break;

    case E_PROC_CICAutoDial:
        pcm = nReference / 32;

        ts = nReference % 32;

        pCic = IsupCfg.pCicInfo + IsupCfg.wCicToCicIdx[pcm][ts];

        pEventInfo = &pCic->evtCICAutoDial;

        break;

    case E_RCV_DSTDChannel:
    {
        pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
        pEventInfo = &pCh->EventInfo[wEvent];
    }

    break;

    //+++START+++ added by yushu for 061027-NEW-上海欣国-增加ISUP信令中的消息类型C_ISUP_PARAM_UTUINF（用户到用户信息）, 2006-11-7
    case E_RCV_Ss7IsupUtuinf:
        pCic = IsupCfg.pCicInfo + Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh].wCicIndex;
        pEventInfo = &pCic->evtSs7IsupUtuinf;
        break;
        //+++ END +++ added by yushu for 061027-NEW-上海欣国-增加ISUP信令中的消息类型C_ISUP_PARAM_UTUINF（用户到用户信息）, 2006-11-7
        //+++START+++added by gaoliang for SC-1300 客户希望我方驱动提供一个驱动收到cpg消息的事件2008/07/10
    case E_RCV_Ss7IsupCpg:
        pCic = IsupCfg.pCicInfo + Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh].wCicIndex;
        pEventInfo = &pCic->evtSs7IsupCpg;
        break;
        //+++END+++added by gaoliang for SC-1300 客户希望我方驱动提供一个驱动收到cpg消息的事件2008/07/10
        //+++start+++ added by xxh for Get Event of SsmGetMtp2Status, 2006.12.18
    case E_CHG_Mtp2Status:
        pEventInfo = &LinkMtp2StatusEvt[nReference];
        break;

    case E_RCV_SS7Mtp2Msu:
        pEventInfo = &RcvMtp2MsuEvt[nReference];
        break;
	
	case E_Ss7_L2ToL3_IND:
		pEventInfo = &Ss7Link[nReference].evt_ss7_l2tol3_ind;
        break;
        //+++end+++  added by xxh for Get Event of SsmGetMtp2Status, 2006.12.18
        //+++start+++ added by wangfeng for get event of SsmGetSs7SpyMsu, 2008.04.29
    case E_RCV_Ss7SpyMsu: //SS7 SPYMSU 接收事件通知
        pEventInfo = &Ss7SpyMsuEvent;
        break;
        //+++end+++  added by wangfeng for get event of SsmGetSs7SpyMsu, 2008.04.29
/*add by qiweiguang for sc-2325*/
	case E_REFER_Status:
		pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
		pEventInfo = &pCh->EventInfo[wEvent];
		pEventInfo->bEnable = TRUE;
		break;
/*add end*/
		//+++start+++	added by wangfeng for synIPR, 2011.07.12
	case E_RCV_IPR_DChannel:
		pEventInfo = &IPRDChEvtInfo;
		break;
	case E_RCV_IPR_DONGLE_ADDED:
		pEventInfo = &IPRDongleAddedEvtInfo;
		break;
	case E_RCV_IPR_DONGLE_REMOVED:
		pEventInfo = &IPRDongleRemovedEvtInfo;
		break;
	case E_RCV_IPA_DONGLE_ADDED:
		pEventInfo = &IPADongleAddedEvtInfo;
		break;
	case E_RCV_IPA_DONGLE_REMOVED:
		pEventInfo = &IPADongleRemovedEvtInfo;
		break;
	case E_RCV_IPR_NIC_LINKED:
		pEventInfo = &IPRNICLinkedEvtInfo;
		break;
	case E_RCV_IPR_NIC_UNLINKED:
		pEventInfo = &IPRNICUnlinkedEvtInfo;
		break;
	case E_RCV_IPR_AUTH_OVERFLOW:
		pEventInfo = &IPRAuthOverflowEvtInfo;
		break;
	case E_RCV_IPR_MEDIA_SESSION_STARTED:
		pEventInfo = &IPRMediaSessionStartedEvtInfo;
		break;
	case E_RCV_IPR_MEDIA_SESSION_STOPED:
		pEventInfo = &IPRMediaSessionStopedEvtInfo;
		break;
	case E_RCV_IPR_MEDIA_SESSION_STARTED_TOO:
		pEventInfo = &IPRMediaSessionStartedTooEvtInfo;
		break;
	case E_RCV_IPR_MEDIA_SESSION_FOWARDING:
		pEventInfo = &IPRMediaSessionFowardingEvtInfo;
		break;
	case E_RCV_IPR_MEDIA_SESSION_FOWARD_STOPED:
		pEventInfo = &IPRMediaSessionFowardStopedEvtInfo;
		break;
	case E_RCV_IPR_STATION_ADDED:
		pEventInfo = &IPRStationAddedEvtInfo;
		break;
	case E_RCV_IPR_STATION_REMOVED:
		pEventInfo = &IPRStationRemovedEvtInfo;
		break;
		//+++ end +++	added by wangfeng for synIPR, 2011.07.12
		//+++start+++ added by netwolf for SynIPR,2011.07.22
	case E_IPR_LINK_REC_SLAVER_CONNECTED:
		pEventInfo = &IPRRecSlaverConnectEvtInfo;
		break;
	case E_IPR_LINK_REC_SLAVER_DISCONNECTED:
		pEventInfo = &IPRRecSlaverDisConnectEvtInfo;
		break;
	case E_IPR_SLAVER_INIT_CB:
		pEventInfo = &IPRRecSlaverInit;
		break;
	case E_IPR_ACTIVE_SESSION_CB:
	case E_IPR_DEACTIVE_SESSION_CB:
	case E_IPR_ACTIVE_AND_REC_CB:
	case E_IPR_DEACTIVE_AND_STOPREC_CB:
	case E_IPR_START_REC_CB:
	case E_IPR_STOP_REC_CB:
	case E_IPR_PAUSE_REC_CB:
	case E_IPR_RESTART_REC_CB:
	case E_IPR_RCV_DTMF:
	//+++start+++ added by fw for SC-4588, 2010.4.21
	case E_RCV_SPY_CAS:
	case E_RCV_PRACK:
		pCh = &Board[pAppCh[nReference].nBId].pCh[pAppCh[nReference].nBCh];
		pEventInfo = &pCh->EventInfo[wEvent];
		break;
	//+++end+++ added by fw for SC-4588, 2010.4.21
		case E_IPR_START_SLAVER_CB:
		pEventInfo = &IPRRecSlaverStartEvtInfo;
		break;
	case E_IPR_CLOSE_SLAVER_CB:
		pEventInfo = &IPRRecSlaverCloseEvtInfo;
		break;
		//+++ end +++ added by netwolf for SynIPR,2011.07.22
/*add end*/
	case E_CHG_BUSY:
		pEventInfo = &IPHaveNoIdleCh;
		break;
    default:
        break;
    }

    if (pEventInfo)
    {

        if (pEventInfo->bEnable)
        {
            //added by xxh for DST 驱动退出后消息还会出来,导致非法
			if((pEventInfo->EventSetInfo.dwWorkMode != EVENT_MESSAGE) && (pEventqueue == NULL))	return -1;

            //+++start+++ added by xxh for write api to log, 2006.12.11
            //对指定的事件也进行写日志操作
//             if ((Cfg.bApiDbg == OUTPUT_MSG_TO_LOG || Cfg.bApiDbg == OUTPUT_MSG_API_TO_LOG)
//                     && ((Cfg.nEventStart == -1 || wEvent >= (WORD)Cfg.nEventStart) && (Cfg.nEventEnd == -1 || wEvent <= (WORD)Cfg.nEventEnd))
//                     //&& ((Cfg.nChStart == -1 || nReference >= (WORD)Cfg.nChStart) && (Cfg.nChEnd == -1 || nReference <= (WORD)Cfg.nChEnd))//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
//                )//范围内事件输出
//                WriteEventToLog(wEvent, nReference, dwParam);

            //+++end+++  added by xxh for write api to log, 2006.12.11
			if ((Cfg.bApiDbg == OUTPUT_MSG_API_TO_DEBUGVIEW)
				&& ((Cfg.nEventStart == -1 || wEvent >= (WORD)Cfg.nEventStart) && (Cfg.nEventEnd == -1 || wEvent <= (WORD)Cfg.nEventEnd))
				//&& ((Cfg.nChStart == -1 || nReference >= (WORD)Cfg.nChStart) && (Cfg.nChEnd == -1 || nReference <= (WORD)Cfg.nChEnd))//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
				)//范围内事件输出
                 OutputEventToDbgView(wEvent, nReference, dwParam);
#ifdef OS_MSWIN
            if (pEventInfo->EventSetInfo.dwWorkMode == EVENT_MESSAGE)
            {
                PostMessage((HWND)pEventInfo->EventSetInfo.lpHandlerParam,
                            wEvent + WM_USER,
                            nReference,
                            dwParam);
				//add by cy 2010-11-25 for sc-5602 begin
				if ((Cfg.bApiDbg == OUTPUT_MSG_TO_LOG || Cfg.bApiDbg == OUTPUT_MSG_API_TO_LOG)
				 && ((Cfg.nEventStart == -1 || wEvent >= (WORD)Cfg.nEventStart) && (Cfg.nEventEnd == -1 || wEvent <= (WORD)Cfg.nEventEnd))
				)//范围内事件输出
				{
					 WriteEventToLog(wEvent, nReference, dwParam);
				}
				//add by cy 2010-11-25 for sc-5602 end
            }
            else
#endif
                if (pEventInfo->EventSetInfo.dwWorkMode == EVENT_POLLING)
                {
                    //+++START+++   added by yjl for SC-115 SC-107 SC-110, 2008.01.21
                    /* 调用queue相关操作函数前，检查queue是否已经被销毁  */
                    if (pEventqueue == NULL)
                    {
#ifdef _DEBUG
                        DbgPrint("Warning: queue %s destroy!!!", pEventqueue->szName);
#endif
						return -1;
                    }

                    //+++ END +++   added by yjl for SC-115 SC-107 SC-110, 2008.01.21

                    if (nEventInterfaceType == EVENTINTERFACETYPE_SIMPLE)
                    {
                        PMESSAGE_INFO pMsg;

                        if (pMsg = (PMESSAGE_INFO)FIFO_TryAppendMsg(pEventqueue, sizeof(MESSAGE_INFO)))
                        {
                            pMsg->wEventCode = wEvent;
                            pMsg->nReference = nReference;
                            pMsg->dwParam = dwParam;
                            FIFO_UpdateAppendMsg(pEventqueue, sizeof(MESSAGE_INFO));
                            SetEvent(hEventqueueWrite);

							//add by cy 2010-11-25 for sc-5602 begin
							if ((Cfg.bApiDbg == OUTPUT_MSG_TO_LOG || Cfg.bApiDbg == OUTPUT_MSG_API_TO_LOG)
							 && ((Cfg.nEventStart == -1 || wEvent >= (WORD)Cfg.nEventStart) && (Cfg.nEventEnd == -1 || wEvent <= (WORD)Cfg.nEventEnd))
							)//范围内事件输出
							{
								 WriteEventToLog(wEvent, nReference, dwParam);
							}
							//add by cy 2010-11-25 for sc-5602 end
                        }
                        else
                        {
#ifdef _DEBUG
                            DbgPrint("Warning: queue %s full!!!", pEventqueue->szName);
#endif
							return -1;
                        }
                    }
                    else if (nEventInterfaceType == EVENTINTERFACETYPE_A)
                    {
                        //+++start+++ added by lgj for 24DST Release, 2007.01.15
                        if (dwDataLength > MAX_LCD_LEN)
                        {
                            dwLcdLength = MAX_LCD_LEN;
                        }
                        else
                        {
                            dwLcdLength = dwDataLength;
                        }

                        dwBytes = sizeof(FIFOMSGHEAD) + sizeof(SSM_SIMPLEEVENT) + dwLcdLength;

                        if ((pMsgItem = FIFO_TryAppendMsg(pEventqueue, dwBytes)) != NULL)
                        {
                            //+++start+++ added by lgj for 24DST Release, 2007.01.15
                            pMsgItem->Head.ucCommand = 0;
                            pMsgItem->Head.wPara = 0;
                            //+++ end +++ added by lgj for 24DST Release, 2007.01.15
                            pMsgItem->Head.wDataLen = sizeof(SSM_SIMPLEEVENT) + dwLcdLength;
                            puc = pMsgItem->Msg.ucN;
                            memcpy(puc, pSimpleEvent, sizeof(SSM_SIMPLEEVENT));

                            if (dwLcdLength > 0)
                            {
                                memcpy(puc + sizeof(SSM_SIMPLEEVENT), pucBuffer, dwLcdLength);
                            }

                            FIFO_UpdateAppendMsg(pEventqueue, dwBytes);

                            SetEvent(hEventqueueWrite);

							//add by cy 2010-11-25 for sc-5602 begin
							pSimpleEventForLog = (PSSM_SIMPLEEVENT)puc;
							dwSubReason = pSimpleEventForLog->dwSubReason;
							dwXtraInfo = pSimpleEventForLog->dwXtraInfo;
							dwEventFlag = pSimpleEventForLog->dwEventFlag;
							if ((Cfg.bApiDbg == OUTPUT_MSG_TO_LOG || Cfg.bApiDbg == OUTPUT_MSG_API_TO_LOG)
								 && ((Cfg.nEventStart == -1 || wEvent >= (WORD)Cfg.nEventStart) && (Cfg.nEventEnd == -1 || wEvent <= (WORD)Cfg.nEventEnd))
							 )//范围内事件输出
							{
								 WriteEventToLog(wEvent, nReference, dwParam,dwSubReason,dwXtraInfo,dwEventFlag,pucBuffer);
							}
							//add by cy 2010-11-25 for sc-5602 end
                        }
                        else
                        {
#ifdef _DEBUG
                            DbgPrint("Warning: queue %s full!!!", pEventqueue->szName);
#endif
							return -1;
                        }

                        //+++ end +++ added by lgj for 24DST Release, 2007.01.15
                        //+++start+++ masked by lgj for 24DST Release, 2007.01.15
                        /*
                        dwBytes = sizeof(FIFOMSGHEAD) + sizeof(SSM_SIMPLEEVENT) + dwDataLength;
                        if((pMsgItem = FIFO_TryAppendMsg(pEventqueue, dwBytes)) != NULL)
                        {
                         pMsgItem->Head.wDataLen = sizeof(SSM_SIMPLEEVENT) + dwDataLength;
                         puc = pMsgItem->Msg.ucN;
                         memcpy(puc, pSimpleEvent, sizeof(SSM_SIMPLEEVENT));
                         if(dwDataLength > 0)
                         {
                          memcpy(puc+sizeof(SSM_SIMPLEEVENT), pucBuffer, dwDataLength);
                         }
                         FIFO_UpdateAppendMsg(pEventqueue, dwBytes);
                         SetEvent(hEventqueueWrite);
                        }
                        else
                        {
                         DbgPrint("Warning: queue %s full!!!", pEventqueue->szName);
                        }
                        */
                        //+++ end+++ masked by lgj for 24DST Release, 2007.01.15
                    }
                }
                else if (pEventInfo->EventSetInfo.dwWorkMode == EVENT_CALLBACK)
                {
                    //+++START+++   added by yjl for SC-115 SC-107 SC-110, 2008.01.21
                    /* 调用queue相关操作函数前，检查queue是否已经被销毁  */
                    if (pEventqueue == NULL)
                    {
#ifdef _DEBUG
                        DbgPrint("Warning: queue %s destroy!!!", pEventqueue->szName);
#endif
						return -1;
                    }

                    //+++ END +++   added by yjl for SC-115 SC-107 SC-110, 2008.01.21

                    if (nEventInterfaceType == EVENTINTERFACETYPE_SIMPLE)
                    {
                        PCALLBACK_MSG_INFO pCallBackMsg;

                        if (pCallBackMsg = (PCALLBACK_MSG_INFO)FIFO_TryAppendMsg(pEventqueue, sizeof(CALLBACK_MSG_INFO)))
                        {
                            pCallBackMsg->lpfnCallback = pEventInfo->EventSetInfo.lpHandlerParam;
                            pCallBackMsg->wEventCode = wEvent;
                            pCallBackMsg->nReference = nReference;
                            pCallBackMsg->dwParam = dwParam;
                            pCallBackMsg->dwUser = pEventInfo->EventSetInfo.dwUser;
                            FIFO_UpdateAppendMsg(pEventqueue, sizeof(CALLBACK_MSG_INFO));
                            SetEvent(hEventqueueWrite);

							//add by cy 2010-11-25 for sc-5602 begin
							if ((Cfg.bApiDbg == OUTPUT_MSG_TO_LOG || Cfg.bApiDbg == OUTPUT_MSG_API_TO_LOG)
							 && ((Cfg.nEventStart == -1 || wEvent >= (WORD)Cfg.nEventStart) && (Cfg.nEventEnd == -1 || wEvent <= (WORD)Cfg.nEventEnd))
							)//范围内事件输出
							{
								 WriteEventToLog(wEvent, nReference, dwParam);
							}
							//add by cy 2010-11-25 for sc-5602 end
                        }
                        else
                        {
#ifdef _DEBUG
                            DbgPrint("Warning: queue %s full!!!", pEventqueue->szName);
#endif
							return -1;
                        }
                    }
                    else if (nEventInterfaceType == EVENTINTERFACETYPE_A)
                    {
                        //+++start+++ masked by lgj for 24DST Release, 2007.01.15
                        /*
                        pSimpleEvent->dwUser = pEventInfo->EventSetInfo.dwUser;
                        pSimpleEvent->lpfnCallback = pEventInfo->EventSetInfo.lpHandlerParam;

                        dwBytes = sizeof(FIFOMSGHEAD) + sizeof(SSM_SIMPLEEVENT) + dwDataLength;
                        if((pMsgItem = FIFO_TryAppendMsg(pEventqueue, dwBytes)) != NULL)
                        {
                         pMsgItem->Head.wDataLen = sizeof(SSM_SIMPLEEVENT) + dwDataLength;
                         puc = pMsgItem->Msg.ucN;
                         memcpy(puc, pSimpleEvent, sizeof(SSM_SIMPLEEVENT));
                         if(dwDataLength > 0)
                         {
                          memcpy(puc+sizeof(SSM_SIMPLEEVENT), pucBuffer, dwDataLength);
                         }
                         FIFO_UpdateAppendMsg(pEventqueue, dwBytes);
                         SetEvent(hEventqueueWrite);
                        }
                        else
                        {
                         DbgPrint("Warning: queue %s full!!!", pEventqueue->szName);
                        }
                        */
                        //+++ end +++ masked by lgj for 24DST Release, 2007.01.15
                        //+++start+++ added by lgj for 24DST Release, 2007.01.15
                        pSimpleEvent->dwUser = pEventInfo->EventSetInfo.dwUser;
                        pSimpleEvent->lpfnCallback = pEventInfo->EventSetInfo.lpHandlerParam;

                        if (dwDataLength > MAX_LCD_LEN)
                        {
                            dwLcdLength = MAX_LCD_LEN;
                        }
                        else
                        {
                            dwLcdLength = dwDataLength;
                        }

                        dwBytes = sizeof(FIFOMSGHEAD) + sizeof(SSM_SIMPLEEVENT) + dwLcdLength;

                        if ((pMsgItem = FIFO_TryAppendMsg(pEventqueue, dwBytes)) != NULL)
                        {
                            //+++start+++ added by lgj for 24DST Release, 2007.01.15
                            pMsgItem->Head.ucCommand = 0;
                            pMsgItem->Head.wPara = 0;
                            //+++ end +++ added by lgj for 24DST Release, 2007.01.15
                            pMsgItem->Head.wDataLen = sizeof(SSM_SIMPLEEVENT) + dwLcdLength;

                            puc = pMsgItem->Msg.ucN;
                            memcpy(puc, pSimpleEvent, sizeof(SSM_SIMPLEEVENT));

                            if (dwLcdLength > 0)
                            {
                                memcpy(puc + sizeof(SSM_SIMPLEEVENT), pucBuffer, dwLcdLength);
                            }

                            FIFO_UpdateAppendMsg(pEventqueue, dwBytes);

                            SetEvent(hEventqueueWrite);
							//add by cy 2010-11-25 for sc-5602 begin
							pSimpleEventForLog = (PSSM_SIMPLEEVENT)puc;
							dwSubReason = pSimpleEventForLog->dwSubReason;
							dwXtraInfo = pSimpleEventForLog->dwXtraInfo;
							dwEventFlag = pSimpleEventForLog->dwEventFlag;
							if ((Cfg.bApiDbg == OUTPUT_MSG_TO_LOG || Cfg.bApiDbg == OUTPUT_MSG_API_TO_LOG)
								 && ((Cfg.nEventStart == -1 || wEvent >= (WORD)Cfg.nEventStart) && (Cfg.nEventEnd == -1 || wEvent <= (WORD)Cfg.nEventEnd))
							 )//范围内事件输出
							{
								 WriteEventToLog(wEvent, nReference, dwParam,dwSubReason,dwXtraInfo,dwEventFlag,pucBuffer);
							}
							//add by cy 2010-11-25 for sc-5602 end
                        }
                        else
                        {
#ifdef _DEBUG
                            DbgPrint("Warning: queue %s full!!!", pEventqueue->szName);
#endif
							return -1;
                        }

                        //+++ end +++ added by lgj for 24DST Release, 2007.01.15
                    }
                }
				//+++Start++ added by xiaxinjun for OS-1456 2012.05.18
				else if (pEventInfo->EventSetInfo.dwWorkMode == EVENT_POLLINGA)
                {
                    //+++START+++   added by yjl for SC-115 SC-107 SC-110, 2008.01.21
                    /* 调用queue相关操作函数前，检查queue是否已经被销毁  */
                    if (pEventqueue == NULL)
                    {
#ifdef _DEBUG
                        DbgPrint("Warning: queue %s destroy!!!", pEventqueue->szName);
#endif
						return -1;
                    }
					//+++ END +++   added by yjl for SC-115 SC-107 SC-110, 2008.01.21

                    //+++start+++ added by lgj for 24DST Release, 2007.01.15
                    if (dwDataLength > MAX_LCD_LEN)
                    {
                        dwLcdLength = MAX_LCD_LEN;
                    }
                    else
                    {
                        dwLcdLength = dwDataLength;
                    }

                    dwBytes = sizeof(FIFOMSGHEAD) + sizeof(SSM_SIMPLEEVENT) + dwLcdLength;

                    if ((pMsgItem = FIFO_TryAppendMsg(pEventqueue, dwBytes)) != NULL)
                    {
                        //+++start+++ added by lgj for 24DST Release, 2007.01.15
                        pMsgItem->Head.ucCommand = 0;
                        pMsgItem->Head.wPara = 0;
                        //+++ end +++ added by lgj for 24DST Release, 2007.01.15
                        pMsgItem->Head.wDataLen = sizeof(SSM_SIMPLEEVENT) + dwLcdLength;
                        puc = pMsgItem->Msg.ucN;
                        memcpy(puc, pSimpleEvent, sizeof(SSM_SIMPLEEVENT));

                        if (dwLcdLength > 0)
                        {
                            memcpy(puc + sizeof(SSM_SIMPLEEVENT), pucBuffer, dwLcdLength);
                        }

                        FIFO_UpdateAppendMsg(pEventqueue, dwBytes);

                        SetEvent(hEventqueueWrite);

						//add by cy 2010-11-25 for sc-5602 begin
						pSimpleEventForLog = (PSSM_SIMPLEEVENT)puc;
						dwSubReason = pSimpleEventForLog->dwSubReason;
						dwXtraInfo = pSimpleEventForLog->dwXtraInfo;
						dwEventFlag = pSimpleEventForLog->dwEventFlag;
						if ((Cfg.bApiDbg == OUTPUT_MSG_TO_LOG || Cfg.bApiDbg == OUTPUT_MSG_API_TO_LOG)
							 && ((Cfg.nEventStart == -1 || wEvent >= (WORD)Cfg.nEventStart) && (Cfg.nEventEnd == -1 || wEvent <= (WORD)Cfg.nEventEnd))
						 )//范围内事件输出
						{
							 WriteEventToLog(wEvent, nReference, dwParam,dwSubReason,dwXtraInfo,dwEventFlag,pucBuffer);
						}
						//add by cy 2010-11-25 for sc-5602 end
                    }
                    else
                    {
#ifdef _DEBUG
                        DbgPrint("Warning: queue %s full!!!", pEventqueue->szName);
#endif
						return -1;
                    }
					
                    //+++ end +++ added by lgj for 24DST Release, 2007.01.15
                }
                else if (pEventInfo->EventSetInfo.dwWorkMode == EVENT_CALLBACKA)
                {
                    //+++START+++   added by yjl for SC-115 SC-107 SC-110, 2008.01.21
                    /* 调用queue相关操作函数前，检查queue是否已经被销毁  */
                    if (pEventqueue == NULL)
                    {
#ifdef _DEBUG
                        DbgPrint("Warning: queue %s destroy!!!", pEventqueue->szName);
#endif
						return -1;
                    }

                    //+++ END +++   added by yjl for SC-115 SC-107 SC-110, 2008.01.21

                     
                    pSimpleEvent->dwUser = pEventInfo->EventSetInfo.dwUser;
                    pSimpleEvent->lpfnCallback = pEventInfo->EventSetInfo.lpHandlerParam;

                    if (dwDataLength > MAX_LCD_LEN)
                    {
                        dwLcdLength = MAX_LCD_LEN;
                    }
                    else
                    {
                        dwLcdLength = dwDataLength;
                    }

                    dwBytes = sizeof(FIFOMSGHEAD) + sizeof(SSM_SIMPLEEVENT) + dwLcdLength;

                    if ((pMsgItem = FIFO_TryAppendMsg(pEventqueue, dwBytes)) != NULL)
                    {
                        //+++start+++ added by lgj for 24DST Release, 2007.01.15
                        pMsgItem->Head.ucCommand = 0;
                        pMsgItem->Head.wPara = 0;
                        //+++ end +++ added by lgj for 24DST Release, 2007.01.15
                        pMsgItem->Head.wDataLen = sizeof(SSM_SIMPLEEVENT) + dwLcdLength;

                        puc = pMsgItem->Msg.ucN;
                        memcpy(puc, pSimpleEvent, sizeof(SSM_SIMPLEEVENT));

                        if (dwLcdLength > 0)
                        {
                            memcpy(puc + sizeof(SSM_SIMPLEEVENT), pucBuffer, dwLcdLength);
                        }

                        FIFO_UpdateAppendMsg(pEventqueue, dwBytes);

                        SetEvent(hEventqueueWrite);
						//add by cy 2010-11-25 for sc-5602 begin
						pSimpleEventForLog = (PSSM_SIMPLEEVENT)puc;
						dwSubReason = pSimpleEventForLog->dwSubReason;
						dwXtraInfo = pSimpleEventForLog->dwXtraInfo;
						dwEventFlag = pSimpleEventForLog->dwEventFlag;
						if ((Cfg.bApiDbg == OUTPUT_MSG_TO_LOG || Cfg.bApiDbg == OUTPUT_MSG_API_TO_LOG)
							 && ((Cfg.nEventStart == -1 || wEvent >= (WORD)Cfg.nEventStart) && (Cfg.nEventEnd == -1 || wEvent <= (WORD)Cfg.nEventEnd))
						 )//范围内事件输出
						{
							 WriteEventToLog(wEvent, nReference, dwParam,dwSubReason,dwXtraInfo,dwEventFlag,pucBuffer);
						}
						//add by cy 2010-11-25 for sc-5602 end
                    }
                    else
                    {
#ifdef _DEBUG
                        DbgPrint("Warning: queue %s full!!!", pEventqueue->szName);
#endif
						return -1;
                    }
                }
				//+++End++ added by xiaxinjun for OS-1456 2012.05.18

			return 0;
        }
    }

	return -1;
}

//+++ END +++ added by yxh for DST EVENT, 2006.6.29

//事件回调处理线程
DWORD WINAPI EventCallbackProc(LPVOID lpParameter)   // thread data
{
    DWORD dwRet;
    HANDLE hProcess;
    CALLBACK_MSG_INFO Msg;

	printf("thread=%d function=%s\n", (int)gettid(), __FUNCTION__);

    for (;;)
    {
#ifdef OS_MSWIN
        hProcess = GetCurrentProcess();
        dwRet = WaitForSingleObject(hProcess, 0);

        if (dwRet == WAIT_OBJECT_0)
        {
            break;
        }

        dwRet = WaitForSingleObject(hEventStop, 0);

        if (dwRet == WAIT_OBJECT_0)
        {
            break;
        }

#elif defined(OS_UNIX)
        if (hEventStop)
            break;

#endif

        if (nEventWorkMode == NO_EVENT)
        {
            break;
        }
		
		EnterCriticalSection(&csMainEventqueue);

		if (NULL != pEventqueue)
		{
			if (FIFO_PopByLen(pEventqueue, (PUCHAR)&Msg, sizeof(CALLBACK_MSG_INFO)) == sizeof(CALLBACK_MSG_INFO))
			{
				if (((LPFNEVENTCALLBACK)Msg.lpfnCallback)(Msg.wEventCode, Msg.nReference, Msg.dwParam, Msg.dwUser) == -1)
				{
					nEventWorkMode = NO_EVENT;
				}
			}
			else // queue empty.
			{
				LeaveCriticalSection(&csMainEventqueue);	//leave critical before wait infinite!
				dwRet = WaitForSingleObject(hEventqueueWrite, INFINITE);
				EnterCriticalSection(&csMainEventqueue);
			}
		}

		if (NULL != pEventqueue)
		{
			if(!FIFO_QueryBytes(pEventqueue))	ResetEvent(hEventqueueWrite);
		}

		LeaveCriticalSection(&csMainEventqueue);
    }

    //CloseHandle(hEventThread);

#ifdef OS_MSWIN
    return 1;
#elif defined(OS_UNIX)
    return NULL;
#endif
}

//+++START+++ added by yxh for DST EVENT, 2006.6.29
//事件回调处理线程，支持事件结构体SSM_EVENT
DWORD WINAPI EventCallbackProcA(LPVOID lpParameter)   // thread data
{
    DWORD dwRet;
    HANDLE hProcess;
    PFIFOMSGITEM pMsgItem;
    PSSM_SIMPLEEVENT pSimpleEvent;
    PUCHAR puc;
    SSM_EVENT SsmEvent;
    UCHAR pucBuffer[MAX_MSGBYTES];

	printf("thread=%d function=%s\n", (int)gettid(), __FUNCTION__);


	if (nEventWorkMode != EVENT_CALLBACKA && !(nEventWorkMode == EVENT_CALLBACK && nEventInterfaceType == EVENTINTERFACETYPE_A)) //added by xiaxinjun for OS-1456 2012.05.18
	{
		return 0;
    }

    for (;;)
    {
#ifdef OS_MSWIN
        hProcess = GetCurrentProcess();
        dwRet = WaitForSingleObject(hProcess, 0);

        if (dwRet == WAIT_OBJECT_0)
        {
            break;
        }

        dwRet = WaitForSingleObject(hEventStop, 0);

        if (dwRet == WAIT_OBJECT_0)
        {
            break;
        }

#elif defined(OS_UNIX)
        if (hEventStop)
            break;

#endif

        //if (!(nEventWorkMode == EVENT_CALLBACK && nEventInterfaceType == EVENTINTERFACETYPE_A)) //masked by xiaxinjun for OS-1456 2012.05.18

//		EnterCriticalSection(&csMainEventqueue);
		
		if (NULL != pEventqueue)
		{
			if ((pMsgItem = FIFO_TryPopMsg(pEventqueue)) != NULL)
			{
				memset(&SsmEvent, 0, sizeof(SSM_EVENT));
				pSimpleEvent = (PSSM_SIMPLEEVENT)pMsgItem->Msg.ucN;
				
				SsmEvent.wEventCode = pSimpleEvent->wEventCode;
				SsmEvent.nReference = pSimpleEvent->nReference;
				SsmEvent.dwParam = pSimpleEvent->dwParam;
				SsmEvent.dwUser = pSimpleEvent->dwUser;
				SsmEvent.dwSubReason = pSimpleEvent->dwSubReason;
				SsmEvent.dwXtraInfo = pSimpleEvent->dwXtraInfo;
				SsmEvent.dwEventFlag = pSimpleEvent->dwEventFlag;
				
				if (pSimpleEvent->dwDataLength > 0)
				{
					puc = pMsgItem->Msg.ucN + sizeof(SSM_SIMPLEEVENT);
					memset(pucBuffer, 0, MAX_MSGBYTES*sizeof(UCHAR));
					memcpy(pucBuffer, puc, pSimpleEvent->dwDataLength*sizeof(UCHAR));
					
					SsmEvent.pvBuffer = (PVOID)pucBuffer;
					SsmEvent.dwBufferLength = MAX_MSGBYTES;
					SsmEvent.dwDataLength = pSimpleEvent->dwDataLength;
				}
				
				FIFO_RmvCurMsg(pEventqueue);
				
				if (((LPFNEVENTCALLBACKA)pSimpleEvent->lpfnCallback)(&SsmEvent) == -1)
				{
					nEventWorkMode = NO_EVENT;
				}
			}
			else // queue empty.
			{
//				LeaveCriticalSection(&csMainEventqueue);	//leave critical before wait infinite!
				dwRet = WaitForSingleObject(hEventqueueWrite, INFINITE);
//				EnterCriticalSection(&csMainEventqueue);
			}
		}


		if (NULL != pEventqueue)
		{
			if(!FIFO_QueryBytes(pEventqueue))	ResetEvent(hEventqueueWrite);
		}
		
//		LeaveCriticalSection(&csMainEventqueue);
    }

    //CloseHandle(hEventThread);

#ifdef OS_MSWIN
    return 1;
#elif defined(OS_UNIX)
    return NULL;
#endif
}

//+++ END +++ added by yxh for DST EVENT, 2006.6.29


//+++start+++ added by sh for 新增获取编程模式的函数, 2007.6.12
int WINAPI SsmGetEventMode(WORD wEvent, int nReference, PWORD pwEnable, PEVENT_SET_INFO pEventSet)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetEventMode(%04x, %d, 0x%08lx, 0x%08lx): ", wEvent, nReference, pwEnable, pEventSet);

#endif
    if (!pwEnable || !pEventSet)  return -1;

    if ((wEvent >= MAX_EVENT_SIZE) || (wEvent < 0)) return -1;

    if (GetSsmEventMode(wEvent, nReference, pwEnable, pEventSet) == -1)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowINT(-1);

#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowOK();

#endif
    return 0;
}

//+++ end +++ added by sh for 新增获取编程模式的函数, 2007.6.12

//+++start+++ //added by yy for DS-11422 ,2012.07.12
int SetEventWorkMode(BOOL bEnable, PEVENT_SET_INFO pEventSet)
{
#ifdef OS_UNIX
    pthread_attr_t thread_attr;
#endif

    WORD  w;
    int   i;
    DWORD dwThreadId;
	
	if (Cfg.nDefaultEvtOut == 0)   // added by xxb,for 缺省输出常用事件/输出所有事件/不输出事件可配置,2005.05.27
	{
		for (i = 0;i < MAX_EVENT_SIZE;i++)
			nDefaultEvent[i] = 0;
	}
	else if (Cfg.nDefaultEvtOut == 2)
	{
		for (i = 0;i < MAX_EVENT_SIZE;i++)
			nDefaultEvent[i] = 1;
	}
	
	//+++start+++ added by cxq for 全局事件输出设置, 2006.06.13
	if (!bEnable)
	{
		for (i = 0;i < MAX_EVENT_SIZE;i++)
			nDefaultEvent[i] = 0;
	}
	
	//+++ end +++ added by cxq for 全局事件输出设置, 2006.06.13

	if (nEventWorkMode != NO_EVENT)
	{
		if (!bEnable)
		{
			return 0;
		}
		else
		{
			return -2;
		}
	}
	
	if (pEventSet)
	{
		//   nEventWorkMode = (int)pEventSet->dwWorkMode;  //masked by cxq for 宁波中北用户消息bug, 2006.08.18
		switch (pEventSet->dwWorkMode)
		{
		case NO_EVENT://added by tlg for Q5314-32
					nEventWorkMode = (int)pEventSet->dwWorkMode;
			return 0;
		case EVENT_POLLING:
			//+++START+++ added by yxh for DST EVENT, 2006.6.29
			
			if (nEventInterfaceType == EVENTINTERFACETYPE_SIMPLE)
				//+++ END +++ added by yxh for DST EVENT, 2006.6.29
			{
				pEventqueue = FIFO_AllocMem("Event Polling Queue",
					Cfg.nMaxAppCh * Cfg.nMaxEventPerChannel * sizeof(MESSAGE_INFO),
					szSsmErrMsg);
				
				if (pEventqueue == NULL) 
				{
					return -1;
				}
				hEventqueueWrite = CreateEvent(NULL, TRUE, FALSE, NULL);
				if (!g_bcsMainEventqueueInit)
				{
					InitializeCriticalSection(&csMainEventqueue);
					g_bcsMainEventqueueInit=TRUE;
				}
				//    ResumeThread(hEventThread);
				if (Cfg.nMaxUserEventSize)
				{
					pUserEventqueue = FIFO_AllocMem("UserEvent Polling Queue",
						Cfg.nMaxUserEventSize * sizeof(MESSAGE_INFO),
						szSsmErrMsg);
					
					if (pUserEventqueue == NULL)
					{
						FIFO_FreeMem(pEventqueue);
						pEventqueue = NULL;
						CloseHandle(hEventqueueWrite);
						
						return -1;
					}
					
					InitializeCriticalSection(&csUserEventqueue);
				}
				
				nEventWorkMode = (int)pEventSet->dwWorkMode; //added by xxh for Event callback, 2006.10.19
			}
			
			//+++START+++ added by yxh for DST EVENT, 2006.6.29
			else if (nEventInterfaceType == EVENTINTERFACETYPE_A)
			{
				pEventqueue = FIFO_AllocMem("Event Polling A Queue",
					Cfg.nMaxAppCh * Cfg.nMaxEventPerChannel * sizeof(FIFOMSGITEM),
					szSsmErrMsg);
				
				if (pEventqueue == NULL)
				{
					
					return -1;
				}
				hEventqueueWrite = CreateEvent(NULL, TRUE, FALSE, NULL);
				if (!g_bcsMainEventqueueInit)
				{
					InitializeCriticalSection(&csMainEventqueue);
					g_bcsMainEventqueueInit=TRUE;
				}
				if (Cfg.nMaxUserEventSize)
				{
					pUserEventqueue = FIFO_AllocMem("UserEvent Polling A Queue",
						Cfg.nMaxUserEventSize * sizeof(FIFOMSGITEM),
						szSsmErrMsg);
					
					if (pUserEventqueue == NULL)
					{
						FIFO_FreeMem(pEventqueue);
						pEventqueue = NULL;
						CloseHandle(hEventqueueWrite);
						
						return -1;
					}
					
					InitializeCriticalSection(&csUserEventqueue);
				}
				
				nEventWorkMode = (int)pEventSet->dwWorkMode;  //added by lgj for 24DST Release, 2007.01.15
			}
			
			//+++ END +++ added by yxh for DST EVENT, 2006.6.29
			
			break;
			
		case EVENT_CALLBACK:
			//+++START+++ added by yxh for DST EVENT, 2006.6.29
			if (nEventInterfaceType == EVENTINTERFACETYPE_SIMPLE)
				//+++ END +++ added by yxh for DST EVENT, 2006.6.29
			{
				pEventqueue = FIFO_AllocMem("Event Callback Queue",
					Cfg.nMaxAppCh * Cfg.nMaxEventPerChannel * sizeof(CALLBACK_MSG_INFO),
					szSsmErrMsg);
				
				if (pEventqueue == NULL)
				{
					
					return -1;
				}
				
				if (!g_bcsMainEventqueueInit)
				{
					InitializeCriticalSection(&csMainEventqueue);
					g_bcsMainEventqueueInit=TRUE;
				}
#ifdef OS_MSWIN
				hEventThread = CreateThread(NULL, 0, EventCallbackProc, NULL, CREATE_SUSPENDED, &dwThreadId);
				
#elif defined(OS_UNIX)
				nEventWorkMode = (int)pEventSet->dwWorkMode; //added by liny for Event callback, 2007.11.30
				
				hEventqueueWrite = CreateEvent(NULL, TRUE, FALSE, NULL);
				
				pthread_attr_init(&thread_attr);
				
				pthread_attr_setschedpolicy(&thread_attr, SCHED_RR);
				
				hEventThread = CreateThread(&thread_attr, 0, (void * (*)(void*))EventCallbackProc, NULL, 0, &dwThreadId);
				
#endif
				if (NULL == hEventThread)
				{
					FIFO_FreeMem(pEventqueue);
					return -1;
				}
				
#ifdef OS_MSWIN
				nEventWorkMode = (int)pEventSet->dwWorkMode; //added by xxh for Event callback, 2006.10.19
				
				SetThreadPriority(hEventThread, THREAD_PRIORITY_TIME_CRITICAL);
				hEventqueueWrite = CreateEvent(NULL, TRUE, FALSE, NULL);
				
				ResumeThread(hEventThread);
				
#endif
			}
			
			//+++START+++ added by yxh for DST EVENT, 2006.6.29
			else if (nEventInterfaceType == EVENTINTERFACETYPE_A)
			{
				pEventqueue = FIFO_AllocMem("Event Callback A Queue",
					Cfg.nMaxAppCh * Cfg.nMaxEventPerChannel * sizeof(FIFOMSGITEM),
					szSsmErrMsg);
				
				if (pEventqueue == NULL)
				{
					
					return -1;
				}
				
				if (!g_bcsMainEventqueueInit)
				{
					InitializeCriticalSection(&csMainEventqueue);
					g_bcsMainEventqueueInit=TRUE;
				}
				
				nEventWorkMode = (int)pEventSet->dwWorkMode; //added by lgj for CallBack Bug, 2007.05.30
				
#ifdef OS_MSWIN
				hEventThread = CreateThread(NULL, 0, EventCallbackProcA, NULL, CREATE_SUSPENDED, &dwThreadId);
#elif defined(OS_UNIX)
				hEventqueueWrite = CreateEvent(NULL, TRUE, FALSE, NULL);
				pthread_attr_init(&thread_attr);
				pthread_attr_setschedpolicy(&thread_attr, SCHED_RR);
				hEventThread = CreateThread(&thread_attr, 0, (void * (*)(void*))EventCallbackProcA, NULL, 0, &dwThreadId);
#endif
				
				if (hEventThread == NULL)
				{
					FIFO_FreeMem(pEventqueue);
					
					return -1;
				}
				
#ifdef OS_MSWIN
				SetThreadPriority(hEventThread, THREAD_PRIORITY_TIME_CRITICAL);
				hEventqueueWrite = CreateEvent(NULL, TRUE, FALSE, NULL);
				
				ResumeThread(hEventThread);
				
#endif
			}
			break;
        case EVENT_MESSAGE:
			nEventWorkMode = (int)pEventSet->dwWorkMode; //added by xxh for Event callback, 2006.10.19
			
			break;
			
					//+++Start+++ added by xiaxinjun for OS-1456 2012.05.18
		case EVENT_POLLINGA:
			pEventqueue = FIFO_AllocMem("Event Polling A Queue",
                                        Cfg.nMaxAppCh * Cfg.nMaxEventPerChannel * sizeof(FIFOMSGITEM),
                                        szSsmErrMsg);

			if (pEventqueue == NULL)
			{
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
				if (Cfg.bApiDbg) DVApiShowINT(-1);
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
				return -1;
			}
			hEventqueueWrite = CreateEvent(NULL, TRUE, FALSE, NULL);
			if (!g_bcsMainEventqueueInit)
			{
				InitializeCriticalSection(&csMainEventqueue);
				g_bcsMainEventqueueInit=TRUE;
			}
			if (Cfg.nMaxUserEventSize)
			{
				pUserEventqueue = FIFO_AllocMem("UserEvent Polling A Queue",
                                                Cfg.nMaxUserEventSize * sizeof(FIFOMSGITEM),
                                                szSsmErrMsg);

				if (pUserEventqueue == NULL)
				{
					FIFO_FreeMem(pEventqueue);
					pEventqueue = NULL;
					CloseHandle(hEventqueueWrite);
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
					if (Cfg.bApiDbg) DVApiShowINT(-1);
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
					return -1;
				}

				InitializeCriticalSection(&csUserEventqueue);
			}

			nEventWorkMode = (int)pEventSet->dwWorkMode;  //added by lgj for 24DST Release, 2007.01.15
			break;
		case EVENT_CALLBACKA:
			pEventqueue = FIFO_AllocMem("Event Callback A Queue",
                                        Cfg.nMaxAppCh * Cfg.nMaxEventPerChannel * sizeof(FIFOMSGITEM),
                                        szSsmErrMsg);

			if (pEventqueue == NULL)
			{
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
				if (Cfg.bApiDbg) DVApiShowINT(-1);
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

				return -1;
			}

			if (!g_bcsMainEventqueueInit)
			{
				InitializeCriticalSection(&csMainEventqueue);
				g_bcsMainEventqueueInit=TRUE;
			}

			nEventWorkMode = (int)pEventSet->dwWorkMode; //added by lgj for CallBack Bug, 2007.05.30

#ifdef OS_MSWIN
			hEventThread = CreateThread(NULL, 0, EventCallbackProcA, NULL, CREATE_SUSPENDED, &dwThreadId);
#elif defined(OS_UNIX)
			hEventqueueWrite = CreateEvent(NULL, TRUE, FALSE, NULL);
			pthread_attr_init(&thread_attr);
			pthread_attr_setschedpolicy(&thread_attr, SCHED_RR);
			hEventThread = CreateThread(&thread_attr, 0, (void * (*)(void*))EventCallbackProcA, NULL, 0, &dwThreadId);
#endif

			if (hEventThread == NULL)
			{
				FIFO_FreeMem(pEventqueue);
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
				if (Cfg.bApiDbg) DVApiShowINT(-1);
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

				return -1;
			}

#ifdef OS_MSWIN
			SetThreadPriority(hEventThread, THREAD_PRIORITY_TIME_CRITICAL);
			hEventqueueWrite = CreateEvent(NULL, TRUE, FALSE, NULL);

			ResumeThread(hEventThread);

#endif
			break;
			//+++End+++ added by xiaxinjun for OS-1456 2012.05.18	
        default:	
			return -1;
       }
	   
	   for (w = 0;w < MAX_EVENT_SIZE;w++)
	   {
		   // 设置事件缺省输出条件.
		   switch (w)
		   {
		   case E_CHG_LineVoltage: //录音通道线路电压变化事件
			   pEventSet->dwOutCondition = 5;
			   break;
			   
		   case E_PROC_PlayFile: //文件放音进程指示
			   pEventSet->dwOutCondition = 1000;
			   pEventSet->dwOutParamVal = PLAYTIME;
			   break;
			   
		   case E_PROC_PlayMem: //内存放音进程指示
			   pEventSet->dwOutCondition = 64;
			   pEventSet->dwOutParamVal = MEM_OFFSET;
			   break;
			   
		   case E_PROC_RecordFile: //文件录音任务进展指示
			   pEventSet->dwOutCondition = 1000;
			   pEventSet->dwOutParamVal = RECORD_TIME;
			   break;
			   
		   case E_PROC_RecordMem: //内存录音任务进展指示
			   pEventSet->dwOutCondition = 64;
			   pEventSet->dwOutParamVal = MEM_OFFSET;
			   break;
			   
		   case E_OverallEnergy:
			   pEventSet->dwOutCondition = 1000;
			   break;
			   
		   case E_CHG_PeakFrq: //PeakFrq有变化
			   pEventSet->dwOutCondition = 100;
			   break;
		   }
		   
		   SetSsmEvent(w, -1, nDefaultEvent[w], pEventSet); //added by lgj for 24DST Release, 2007.01.15
	   }
	   
	   return 0;
     }
	 else
	 { 
		 return -1;
	 }
}


int WINAPI SsmSetEvent(WORD wEvent, int nReference, BOOL bEnable, PEVENT_SET_INFO pEventSet)
{
	int nResult;


#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetEvent(%04x, %d, %d, %p): ", wEvent, nReference, bEnable, pEventSet);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (0xFFFF == wEvent &&  -1 == nReference) // 对整个驱动程序的事件模式进行设置
    {
        nResult = SetEventWorkMode(bEnable, pEventSet);
		if (nResult == 0)
		{
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowOK();
#endif	
			return 0;
		}
		else if (nResult == -1)
		{
			wsprintf(szSsmErrMsg, "Operation is not supported!"); 
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowINT(-1);
#endif
			return -1;
		}
		else if(nResult == -2)
		{
			_snprintf(szSsmErrMsg, sizeof(szSsmErrMsg) - 1, "Error: event global setting is already setted!!");
#ifdef SHP_A3_TRACE
			
			if (Cfg.bApiDbg) DVApiShowError();
#endif
			return -1;
		}
    }
    else
    {
        //+++start+++ added by sh for SsmSetEvent bug, 2007.6.12
        if (0xFFFF == wEvent)
		{
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
			wsprintf(szSsmErrMsg, "Operation is not supported!");
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowINT(-1);
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
            return -1;
		}
        //+++ end +++ added by sh for SsmSetEvent bug, 2007.6.12


        //return SetEventFilter(wEvent, nReference,bEnable, pEventSet); //masked by lgj for 24DST Release, 2007.01.15
        nResult = SetSsmEvent(wEvent, nReference, bEnable, pEventSet); 

		if (nResult == 0)
		{
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowOK();//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
			
			
#endif
		}
		else
		{
#ifdef SHP_A3_TRACE
			if (Cfg.bApiDbg) DVApiShowINT(-1);
#endif
		}
		return nResult;
		
    }

#ifdef SHP_A3_TRACE
    //if (Cfg.bApiDbg) DVApiShowOK();//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	if (Cfg.bApiDbg) DVApiShowOK();//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#endif
    return 0;
}

int WINAPI SsmWaitForEvent(DWORD dwTimeOut, PMESSAGE_INFO pEvent)
{
    DWORD dwRet;
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmWaitForEvent(%d, %p): ", dwTimeOut, pEvent);//added by gaoliang for SC-912,2008/05/07

#endif
    if (!SsmApiIsOpen()) return -2;

    if (!(nEventWorkMode == EVENT_POLLING && nEventInterfaceType == EVENTINTERFACETYPE_SIMPLE))
    {
        wsprintf(szSsmErrMsg, "Operation is not supported! Because EventWorkMode is not %u, or EventInterfaceType is not %u", EVENT_POLLING, EVENTINTERFACETYPE_SIMPLE);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg)
        {
            wsprintf(szDbgApi, "<API> SsmWaitForEvent(%u, %p): return -2 : EventWorkMode is not supported! ", dwTimeOut, pEvent);
            OutputDbgviewMsg(szDbgApi);
        }
#endif
        return -2;
    }

	if (pEvent == NULL)
    {
		wsprintf(szSsmErrMsg, "<API> SsmWaitForEvent(%u, %p): return -2 : pEvent is NULL! ", dwTimeOut, pEvent);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg)
        {
            wsprintf(szDbgApi, "<API> SsmWaitForEvent(%u, %p): return -2 : pEvent is NULL! ", dwTimeOut, pEvent);
            OutputDbgviewMsg(szDbgApi);
        }
#endif
        return -2;
    }
	
	EnterCriticalSection(&csMainEventqueue);
    if (!pEventqueue)
    {
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            wsprintf(szDbgApi, "<API> SsmWaitForEvent(%u, %p): return -2 : Memory message queue Unallocated!", dwTimeOut, pEvent);
            OutputDbgviewMsg(szDbgApi);
        }

#endif
		LeaveCriticalSection(&csMainEventqueue);
        return -2;
    }

    if (FIFO_PopByLen(pEventqueue, (PUCHAR)pEvent, sizeof(MESSAGE_INFO)) != sizeof(MESSAGE_INFO))
    {
		LeaveCriticalSection(&csMainEventqueue);	//leave critical before wait infinite!
        dwRet = WaitForSingleObject(hEventqueueWrite, dwTimeOut);
		EnterCriticalSection(&csMainEventqueue);

        if (dwRet == WAIT_TIMEOUT)
        {
#ifdef SHP_A3_TRACE
            if (Cfg.bApiDbg)
            {
                wsprintf(szDbgApi, "<API> SsmWaitForEvent(%u, %p):  return = -1 : Time out! ", dwTimeOut, pEvent);
                OutputDbgviewMsg(szDbgApi);
            }

#endif
			LeaveCriticalSection(&csMainEventqueue);
            return -1;
        }
        else
        {
            if (!pEventqueue)
            {
#ifdef SHP_A3_TRACE
                if (Cfg.bApiDbg)
                {
                    wsprintf(szDbgApi, "<API> SsmWaitForEvent(%u, %p): return -2 : Memory message queue Unallocated!", dwTimeOut, pEvent);
                    OutputDbgviewMsg(szDbgApi);
                }

#endif
				LeaveCriticalSection(&csMainEventqueue);
                return -2;//added by cxq for 马来西亚关卡出错bug, 2006.09.01
            }

            if (FIFO_PopByLen(pEventqueue, (PUCHAR)pEvent, sizeof(MESSAGE_INFO)) != sizeof(MESSAGE_INFO))
            {
#ifdef SHP_A3_TRACE
                if (Cfg.bApiDbg)
                {
                    wsprintf(szDbgApi, "<API> SsmWaitForEvent(%u, %p): return = -1 : Time out! ", dwTimeOut, pEvent);
                    OutputDbgviewMsg(szDbgApi);
                }

#endif
				LeaveCriticalSection(&csMainEventqueue);
                return -1;
            }
        }
    }

    if (!FIFO_QueryBytes(pEventqueue)) ResetEvent(hEventqueueWrite); //added by xxh for SsmWaitForEvent不会等待, 2007.12.8
	LeaveCriticalSection(&csMainEventqueue);
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmWaitForEvent(%u, %p):return = 0 : wEvent=0x%x,nReference=%d,dwParam=0x%x ",
                 dwTimeOut, pEvent, pEvent->wEventCode, pEvent->nReference, pEvent->dwParam);
        OutputDbgviewMsg(szDbgApi);
    }

#endif
    return 0;
}

int WINAPI SsmGetEvent(PMESSAGE_INFO pEvent)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetEvent(%p): ", pEvent);

#endif
    if (!SsmApiIsOpen()) return -1;

    //+++START+++ added by yxh for DST EVENT, 2006.6.30
    if (!(nEventWorkMode == EVENT_POLLING && nEventInterfaceType == EVENTINTERFACETYPE_SIMPLE))
    {
        wsprintf(szSsmErrMsg, "Operation is not supported! Because EventWorkMode is not %u, or EventInterfaceType is not %u", EVENT_POLLING, EVENTINTERFACETYPE_SIMPLE);
#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) DVApiShowINT(-1);
#endif
        return -1;
    }

	if (pEvent == NULL)
    {
		wsprintf(szSsmErrMsg, "<API> SsmGetEvent(%p): return -2 : pEvent is NULL!", pEvent);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg)
        {
            wsprintf(szDbgApi, "<API> SsmGetEvent(%p): return -2 : pEvent is NULL! ", pEvent);
            OutputDbgviewMsg(szDbgApi);
        }
#endif
        return -2;
    }

    //+++ END +++ added by yxh for DST EVENT, 2006.6.30
	EnterCriticalSection(&csMainEventqueue);
    if (!pEventqueue)
	{
		LeaveCriticalSection(&csMainEventqueue);
		return -1;
	}

    if (FIFO_PopByLen(pEventqueue, (PUCHAR)pEvent, sizeof(MESSAGE_INFO)) != sizeof(MESSAGE_INFO))
    {
        _snprintf(szSsmErrMsg, sizeof(szSsmErrMsg) - 1, "Event queue now is empty !!");
#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) DVApiShowINT(-1);
#endif
		LeaveCriticalSection(&csMainEventqueue);
        return -1;
    }
	LeaveCriticalSection(&csMainEventqueue);

#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) DVApiShowINT(0);
#endif
   return 0;
}

//+++START+++ added by yxh for DST EVENT, 2006.6.30
int WINAPI SsmWaitForEventA(DWORD dwTimeOut, PSSM_EVENT pEvent)
{
    DWORD dwRet;
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmWaitForEventA(%u, 0x%08x): ", dwTimeOut, (unsigned long)pEvent);

#endif
    if (!SsmApiIsOpen()) return -2;

    
    //if (!(nEventWorkMode == EVENT_POLLING && nEventInterfaceType == EVENTINTERFACETYPE_A)) //masked by xiaxinjun for OS-1456 2012.05.18
	if (nEventWorkMode != EVENT_POLLINGA && !(nEventWorkMode == EVENT_POLLING && nEventInterfaceType == EVENTINTERFACETYPE_A)) //added by xiaxinjun for OS-1456 2012.05.18
   {
        wsprintf(szSsmErrMsg, "Operation is not supported! Because EventWorkMode is not %u, or EventInterfaceType is not %u", EVENT_POLLING, EVENTINTERFACETYPE_A);
 #ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) DVApiShowINT(-2);
#endif
       return -2;
    }

	if (pEvent == NULL)
    {
		wsprintf(szSsmErrMsg, "<API> SsmWaitForEventA(%u, 0x%08x): return -2 : pEvent is NULL! ", dwTimeOut, (unsigned long)pEvent);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg)
        {
            wsprintf(szDbgApi, "<API> SsmWaitForEventA(%u, 0x%08x): return -2 : pEvent is NULL! ", dwTimeOut, (unsigned long)pEvent);
            OutputDbgviewMsg(szDbgApi);
        }
#endif
        return -2;
    }

	EnterCriticalSection(&csMainEventqueue);
    if (!pEventqueue)
	{
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            wsprintf(szDbgApi, "<API> SsmWaitForEventA(%u, %p): return -2 : Memory message queue Unallocated!", dwTimeOut, pEvent);
            OutputDbgviewMsg(szDbgApi);
        }

#endif
		LeaveCriticalSection(&csMainEventqueue);
		return -2;
	}
    PFIFOMSGITEM pMsgItem;

    if ((pMsgItem = FIFO_TryPopMsg(pEventqueue)) == NULL)
    {
		LeaveCriticalSection(&csMainEventqueue);	//leave critical before wait infinite!
        dwRet = WaitForSingleObject(hEventqueueWrite, dwTimeOut);
		EnterCriticalSection(&csMainEventqueue);

        if (dwRet == WAIT_TIMEOUT)
        {
#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) DVApiShowINT(-1);
#endif
			LeaveCriticalSection(&csMainEventqueue);
            return -1;
        }

        if (pEventqueue == NULL)
        {
#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) DVApiShowINT(-1);
#endif
			LeaveCriticalSection(&csMainEventqueue);
            return -1;
        }

        if ((pMsgItem = FIFO_TryPopMsg(pEventqueue)) == NULL)
        {
#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) DVApiShowINT(-1);
#endif
			LeaveCriticalSection(&csMainEventqueue);
            return -1;
        }
    }

    PSSM_SIMPLEEVENT pSimpleEvent = (PSSM_SIMPLEEVENT)pMsgItem->Msg.ucN;

    PUCHAR puc = pMsgItem->Msg.ucN + sizeof(SSM_SIMPLEEVENT);

    pEvent->wEventCode = pSimpleEvent->wEventCode;
    pEvent->nReference = pSimpleEvent->nReference;
    pEvent->dwParam = pSimpleEvent->dwParam;
    pEvent->dwUser = pSimpleEvent->dwUser;
    pEvent->llReserved2 = 0;
    pEvent->dwSubReason = pSimpleEvent->dwSubReason;
    pEvent->dwXtraInfo = pSimpleEvent->dwXtraInfo;
    pEvent->dwReserved1 = 0;

    if (pSimpleEvent->dwDataLength == 0)
    {
        pEvent->dwDataLength = 0;
        pEvent->dwEventFlag = pSimpleEvent->dwEventFlag;
    }
    else
    {
        DWORD dwCpyBytes;

        if (pEvent->dwBufferLength < pSimpleEvent->dwDataLength)
        {
            dwCpyBytes = pEvent->dwBufferLength;
            pEvent->dwEventFlag |= 0x4;
        }
        else
        {
            dwCpyBytes = pSimpleEvent->dwDataLength;
        }

        if (dwCpyBytes > 0)
        {
			if (pEvent->pvBuffer == NULL)
			{
				wsprintf(szSsmErrMsg, "<API> SsmWaitForEventA(%u, 0x%08x): return -2 : pEvent->pvBuffer is NULL! ", dwTimeOut, (unsigned long)pEvent);
				#ifdef SHP_A3_TRACE

					if (Cfg.bApiDbg)
					{
						wsprintf(szDbgApi, "<API> SsmWaitForEventA(%u, 0x%08x): return -2 : pEvent->pvBuffer is NULL! ", dwTimeOut, (unsigned long)pEvent);
						OutputDbgviewMsg(szDbgApi);
					}
				#endif
				LeaveCriticalSection(&csMainEventqueue);
				return -2;
			}
            memcpy((PUCHAR)pEvent->pvBuffer, puc, dwCpyBytes);
        }

        pEvent->dwDataLength = dwCpyBytes;
    }

    FIFO_RmvCurMsg(pEventqueue);
	if(!FIFO_QueryBytes(pEventqueue))	ResetEvent(hEventqueueWrite);
	LeaveCriticalSection(&csMainEventqueue);

#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg)
	{
		wsprintf(szDbgApi0,"return=%d,EventCode=0x%X,nReference=%d,dwParam=0x%X,",0,pEvent->wEventCode,pEvent->nReference,pEvent->dwParam);
		strcat(szDbgApi, szDbgApi0);
		OutputDbgviewMsg(szDbgApi);		//added by xxh for write api to log, 2006.9.21
	}
#endif
    return 0;
}

int WINAPI SsmGetEventA(PSSM_EVENT pEvent)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetEventA(0x%08x): ", (unsigned long)pEvent);

#endif
    if (!SsmApiIsOpen()) return -1;

    //if (!(nEventWorkMode == EVENT_POLLING && nEventInterfaceType == EVENTINTERFACETYPE_A)) //masked by xiaxinjun for OS-1456 2012.05.18
	if (nEventWorkMode != EVENT_POLLINGA && !(nEventWorkMode == EVENT_POLLING && nEventInterfaceType == EVENTINTERFACETYPE_A)) //added by xiaxinjun for OS-1456 2012.05.18
   {
        wsprintf(szSsmErrMsg, "Operation is not supported! Because EventWorkMode is not %u, or EventInterfaceType is not %u", EVENT_POLLING, EVENTINTERFACETYPE_A);
 #ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) DVApiShowINT(-1);
#endif
       return -1;
    }

	if (pEvent == NULL)
    {
		wsprintf(szSsmErrMsg, "<API> SsmGetEventA(0x%08x): return -2 : pEvent is NULL! ", pEvent);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg)
        {
            wsprintf(szDbgApi, "<API> SsmGetEventA(0x%08x): return -2 : pEvent is NULL! ", pEvent);
            OutputDbgviewMsg(szDbgApi);
        }
#endif
        return -2;
    }

	EnterCriticalSection(&csMainEventqueue);
    if (!pEventqueue)
	{
		LeaveCriticalSection(&csMainEventqueue);
		return -1;
	}

    PFIFOMSGITEM pMsgItem;

    if ((pMsgItem = FIFO_TryPopMsg(pEventqueue)) == NULL)
    {
        _snprintf(szSsmErrMsg, sizeof(szSsmErrMsg) - 1, "Event queue now is empty!");
 #ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) DVApiShowINT(-1);
#endif
		LeaveCriticalSection(&csMainEventqueue);
       return -1;
    }

    PSSM_SIMPLEEVENT pSimpleEvent = (PSSM_SIMPLEEVENT)pMsgItem->Msg.ucN;

    PUCHAR puc = pMsgItem->Msg.ucN + sizeof(SSM_SIMPLEEVENT);

    pEvent->wEventCode = pSimpleEvent->wEventCode;
    pEvent->nReference = pSimpleEvent->nReference;
    pEvent->dwParam = pSimpleEvent->dwParam;
    pEvent->dwUser = pSimpleEvent->dwUser;
    pEvent->dwSubReason = pSimpleEvent->dwSubReason;
    pEvent->dwXtraInfo = pSimpleEvent->dwXtraInfo;
    pEvent->dwReserved1 = 0;
    pEvent->llReserved2 = 0;

    if (pSimpleEvent->dwDataLength == 0)
    {
        pEvent->dwDataLength = 0;
        pEvent->dwEventFlag = pSimpleEvent->dwEventFlag;
    }
    else
    {
        DWORD dwCpyBytes;

        if (pEvent->dwBufferLength < pSimpleEvent->dwDataLength)
        {
            dwCpyBytes = pEvent->dwBufferLength;
            pEvent->dwEventFlag |= 0x4;
        }
        else
        {
            dwCpyBytes = pSimpleEvent->dwDataLength;
        }

        if (dwCpyBytes > 0)
        {
			if (pEvent->pvBuffer == NULL)
			{
				wsprintf(szSsmErrMsg, "<API> SsmGetEventA(0x%08x): return -2 : pEvent->pvBuffer is NULL! ", pEvent);
		#ifdef SHP_A3_TRACE

				if (Cfg.bApiDbg)
				{
					wsprintf(szDbgApi, "<API> SsmGetEventA(0x%08x): return -2 : pEvent->pvBuffer is NULL! ", pEvent);
					OutputDbgviewMsg(szDbgApi);
				}
		#endif
				LeaveCriticalSection(&csMainEventqueue);
				return -2;
			}
            memcpy((PUCHAR)pEvent->pvBuffer, puc, dwCpyBytes);
        }

        pEvent->dwDataLength = dwCpyBytes;
    }

    FIFO_RmvCurMsg(pEventqueue);
	if(!FIFO_QueryBytes(pEventqueue))	ResetEvent(hEventqueueWrite);

	LeaveCriticalSection(&csMainEventqueue);

#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg)
	{
		wsprintf(szDbgApi0,"return=%d,EventCode=0x%X,nReference=%d,dwParam=0x%X,",0,pEvent->wEventCode,pEvent->nReference,pEvent->dwParam);
		strcat(szDbgApi, szDbgApi0);
		OutputDbgviewMsg(szDbgApi);		//added by xxh for write api to log, 2006.9.21
	}
#endif
    return 0;
}

//+++ END +++ added by yxh for DST EVENT, 2006.6.30

int WINAPI SsmStartTimer(WORD wDelay, WORD fuEvent)
{
    int nTimer = -1;
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStartTimer(%u, %u): ", wDelay, fuEvent);

#endif
    if (!SsmApiIsOpen()) return -1;

	if (wDelay < 8) 
    { 
        _snprintf(szSsmErrMsg, sizeof(szSsmErrMsg) - 1, "Invalid parameter wDelay=%d!, wDelay must be greater than or equal to 8", wDelay); 
        return -1; 
    }

    for (int i = 0; i < MAX_SSM_TIMER; i++)
    {
        if (!SsmTimer[i].bState)
        {
            nTimer = i;
            break;
        }
    }

    if (-1 != nTimer)
    {
        SsmTimer[nTimer].wDelay = wDelay / 8;
        SsmTimer[nTimer].fuEvent = fuEvent;
        SsmTimer[nTimer].dwLastCount = 0;
        SsmTimer[nTimer].bState = 1;
    }
    else _snprintf(szSsmErrMsg, sizeof(szSsmErrMsg) - 1, "Not enough SHP_A3 nTimer resource !", nTimer);

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) DVApiShowINT(nTimer);

#endif
    return nTimer;
}

int WINAPI SsmStopTimer(int nTimer)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStopTimer(%ld): ", nTimer);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (nTimer >= MAX_SSM_TIMER)
    {
        _snprintf(szSsmErrMsg, sizeof(szSsmErrMsg) - 1, "Invalid parameter nTimer=%d!", nTimer);
		if (Cfg.bApiDbg) DVApiShowINT(-1);//added by tlg for DS-4840
        return -1;
    }

    if (!SsmTimer[nTimer].bState) //未启用
    {
        _snprintf(szSsmErrMsg, sizeof(szSsmErrMsg) - 1, "SHP_A3 nTimer=%d not started!", nTimer);
		if (Cfg.bApiDbg) DVApiShowINT(-1);//added by tlg for DS-4840
        return -1;
    }

    SsmTimer[nTimer].bState = 0;

#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg) DVApiShowINT(0);

#endif
    return 0;
}

void FreeEventRes()
{
    for (int i = 0; i < MAX_SSM_TIMER; i++) SsmTimer[i].bState = 0;

//    nEventWorkMode = NO_EVENT;

//    if (hEventqueueWrite) SetEvent(hEventqueueWrite);

    if (pEventqueue)
    {
		EnterCriticalSection(&csMainEventqueue);
		FIFO_FreeMem(pEventqueue);
        pEventqueue = NULL;
		LeaveCriticalSection(&csMainEventqueue);
	}


    if (hEventqueueWrite)
    {
        CloseHandle(hEventqueueWrite);
        hEventqueueWrite = NULL;
    }

    if (pUserEventqueue)
    {
        FIFO_FreeMem(pUserEventqueue);
        pUserEventqueue = NULL;
        DeleteCriticalSection(&csUserEventqueue);
    }

	if (g_bcsMainEventqueueInit)
	{
		DeleteCriticalSection(&csMainEventqueue);
		g_bcsMainEventqueueInit = FALSE;
	}
}

int WINAPI SsmPutUserEvent(WORD wEventCode,
                           int  nReference,
                           DWORD dwParam //输出参数
                          )
{

    //+++START+++ added by yxh for DST EVENT, 2006.6.30
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=nReference;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmPutUserEvent(%04x, %d, %d): ", wEventCode, nReference, dwParam);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!(nEventWorkMode == EVENT_POLLING && nEventInterfaceType == EVENTINTERFACETYPE_SIMPLE))
    {
        wsprintf(szSsmErrMsg, "Operation is not supported! Because EventWorkMode is not %u, or EventInterfaceType is not %u", EVENT_POLLING, EVENTINTERFACETYPE_SIMPLE);
		APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }

    //+++ END +++ added by yxh for DST EVENT, 2006.6.30

    PMESSAGE_INFO pMsg;

    if (Cfg.nMaxUserEventSize && EVENT_POLLING == nEventWorkMode)
    {
        EnterCriticalSection(&csUserEventqueue);

        if (pMsg = (PMESSAGE_INFO)FIFO_TryAppendMsg(pUserEventqueue, sizeof(MESSAGE_INFO)))
        {
            pMsg->wEventCode = wEventCode;
            pMsg->nReference = nReference;
            pMsg->dwParam = dwParam;
            FIFO_UpdateAppendMsg(pUserEventqueue, sizeof(MESSAGE_INFO));

            LeaveCriticalSection(&csUserEventqueue);
			APIDEBUG_RETURN_OK //added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
            return 0;
        }
        else
        {
            LeaveCriticalSection(&csUserEventqueue);

            _snprintf(szSsmErrMsg, sizeof(szSsmErrMsg) - 1, "Event queue:\"%s\" is full!!", pUserEventqueue->szName);
			APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
            return -1;
        }
    }

    _snprintf(szSsmErrMsg, sizeof(szSsmErrMsg) - 1, "Operation is not supported!!");
	APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    return -1;
}

void PutUserEventToSystemQueue(void)
{
    PMESSAGE_INFO pMsg1;
    MESSAGE_INFO  Msg;
    int nCntMoved = 0;

    while (pMsg1 = (PMESSAGE_INFO)FIFO_TryAppendMsg(pEventqueue, sizeof(MESSAGE_INFO)))
    {
        if (FIFO_PopByLen(pUserEventqueue, (PUCHAR)&Msg, sizeof(MESSAGE_INFO)) != sizeof(MESSAGE_INFO))
        {
            break;
        }
        else
        {
            pMsg1->wEventCode = Msg.wEventCode;
            pMsg1->nReference = Msg.nReference;
            pMsg1->dwParam   = Msg.dwParam;
            FIFO_UpdateAppendMsg(pEventqueue, sizeof(MESSAGE_INFO));
            nCntMoved++;
        }
    }

    if (nCntMoved) SetEvent(hEventqueueWrite);
}


//+++START+++ added by yxh for DST EVENT, 2006.6.30
int WINAPI SsmPutUserEventA(PSSM_EVENT pEvent)
{
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
	*DbgApiCh=-1;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmPutUserEventA(0x%08x): ", (unsigned long)pEvent);
#endif
    if (!SsmApiIsOpen()) return -1;

    //if (!(nEventWorkMode == EVENT_POLLING && nEventInterfaceType == EVENTINTERFACETYPE_A)) //masked by xiaxinjun for OS-1456 2012.05.18
	if (nEventWorkMode != EVENT_POLLINGA && !(nEventWorkMode == EVENT_POLLING && nEventInterfaceType == EVENTINTERFACETYPE_A)) //added by xiaxinjun for OS-1456 2012.05.18
    {
        wsprintf(szSsmErrMsg, "Operation is not supported! Because EventWorkMode is not %u, or EventInterfaceType is not %u", EVENT_POLLING, EVENTINTERFACETYPE_A);
 		APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		return -1;
    }

    if (Cfg.nMaxUserEventSize)
    {
        PFIFOMSGITEM pMsgItem;
        SSM_SIMPLEEVENT SimpleEvent;
        DWORD dwBytes;
        PUCHAR puc;

        memset(&SimpleEvent, 0, sizeof(SSM_SIMPLEEVENT));
        SimpleEvent.wEventCode = pEvent->wEventCode;
        SimpleEvent.nReference = pEvent->nReference;
        SimpleEvent.dwParam = pEvent->dwParam;
        SimpleEvent.dwUser = pEvent->dwUser;
        SimpleEvent.dwSubReason = pEvent->dwSubReason;
        SimpleEvent.dwXtraInfo = pEvent->dwXtraInfo;
        SimpleEvent.dwEventFlag |= 0x1;

        if (pEvent->dwDataLength > DSTEVENT_BUFFER_MAXLEN)
        {
            SimpleEvent.dwDataLength = DSTEVENT_BUFFER_MAXLEN;
            SimpleEvent.dwEventFlag |= 0x4;
        }
        else
        {
            SimpleEvent.dwDataLength = pEvent->dwDataLength;
        }

        dwBytes = sizeof(FIFOMSGHEAD) + sizeof(SSM_SIMPLEEVENT) + SimpleEvent.dwDataLength;

        EnterCriticalSection(&csUserEventqueue);

        if ((pMsgItem = FIFO_TryAppendMsg(pUserEventqueue, dwBytes)) != NULL)
        {
            pMsgItem->Head.wDataLen = sizeof(SSM_SIMPLEEVENT) + SimpleEvent.dwDataLength;
            puc = pMsgItem->Msg.ucN;
            memcpy(puc, &SimpleEvent, sizeof(SSM_SIMPLEEVENT));

            if (SimpleEvent.dwDataLength > 0)
            {
                memcpy(puc + sizeof(SSM_SIMPLEEVENT), pEvent->pvBuffer, SimpleEvent.dwDataLength);
            }

            FIFO_UpdateAppendMsg(pUserEventqueue, dwBytes);

            LeaveCriticalSection(&csUserEventqueue);
			APIDEBUG_RETURN_OK //added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
            return 0;
        }
        else
        {
            LeaveCriticalSection(&csUserEventqueue);
            _snprintf(szSsmErrMsg, sizeof(szSsmErrMsg) - 1, "Event queue:\"%s\" is full!!", pUserEventqueue->szName);
			APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
            return -1;
        }
    }

    _snprintf(szSsmErrMsg, sizeof(szSsmErrMsg) - 1, "Operation is not supported!");
	APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    return -1;
}

void PutUserEventToSystemQueueA(void)
{
    PFIFOMSGITEM pMsgItemFrom;
    PFIFOMSGITEM pMsgItemTo;
    int nCntMoved = 0;

    while ((pMsgItemFrom = FIFO_TryPopMsg(pUserEventqueue)) != NULL)
    {
        if ((pMsgItemTo = FIFO_TryAppendMsg(pEventqueue, sizeof(FIFOMSGHEAD) + pMsgItemFrom->Head.wDataLen)) != NULL)
        {
            memcpy(pMsgItemTo, pMsgItemFrom, sizeof(FIFOMSGHEAD) + pMsgItemFrom->Head.wDataLen);
            FIFO_UpdateAppendMsg(pEventqueue, sizeof(FIFOMSGHEAD) + pMsgItemFrom->Head.wDataLen);
            FIFO_RmvCurMsg(pUserEventqueue);
            nCntMoved++;
        }
        else
        {
            break;
        }
    }

    if (nCntMoved)
    {
        SetEvent(hEventqueueWrite);
    }
}

//+++ END +++ added by yxh for DST EVENT, 2006.6.30

//
//Copyright @2006, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：DSTAnalyse.cpp
//摘    要：数字电话录音卡D信道信令分析模块接口定义，提供的模块初始化、关闭、信令接收、各种信息获取等接口由“数字电话录音卡D信道信令分发模块（定义在DSTRouter.cpp）”函数所调用。
//

//备注：需要在代码里添加加一种交换机支持时需要加代码的标注

#include "platform/compat.h"

#if defined(OS_MSWIN)
#include <windows.h>
#include <stdio.h>
#endif

#define _DSTANALYSE_CPP

#include "shssm.h"
#include "hwdll.h"
#include "DSTRouter.h"
#include "DSTAnalyseFunc.h"

//extern LPFDSTDecode_B_WUCWPUC DSTDecodeDLLDSTDecode;	//masked by wangfeng for sc-5880 and new lcd output methord, 2011.03.07
extern LPFDSTDecode_B_WUCWPUCDW DSTDecodeDLLDSTDecode;	//added by wangfeng for sc-5880 and new lcd output methord, 2011.03.07

enum
{
    DSTNUMTYPE_NONE = 0,  //不接受号码
    DSTNUMTYPE_CALLINGID,  //接受主叫号码
    DSTNUMTYPE_CALLEDID,  //接受被叫号码
};

BOOL DSTAnalyseInit(int nBId)
{
    int ch;
    UCHAR uc;
    PCH_INFO pCh;
    PDSTANALYSE_INFO pDSTAnalyseInfo;
    //PDST_EVENT pDEventUpdates_DSTEvent; //added by yjl for SC-702 D信道事件刷新开关, 2008.06.04
	PDSTEVENTREPEAT_FILTER_INFO pDSTEventRepeatFilter;	//重复事件过滤
//	PDSTEVENTREPEAT_FILTER_INFO pDSTEventRepeatFilter;	//重复事件过滤

    for (ch = 0; ch < Board[nBId].nMaxBoardCh; ch++)
    {
        pCh = &Board[nBId].pCh[ch];

		//重复事件过滤
		pDSTEventRepeatFilter = &pCh->DSTEventRepeatFilter;
		for(int i=0; i<MAX_LIGHT_EVENT_NUM; i++)
		{
			pDSTEventRepeatFilter->DSTEventRepeatLightInfo[i].ucLightNo = i;
			pDSTEventRepeatFilter->DSTEventRepeatLightInfo[i].wEventCode = 0;
			pDSTEventRepeatFilter->DSTEventRepeatLightInfo[i].ucLightKind = 0;
			pDSTEventRepeatFilter->DSTEventRepeatLineLightInfo[i].ucLightNo = i;
			pDSTEventRepeatFilter->DSTEventRepeatLineLightInfo[i].wEventCode = 0;
			pDSTEventRepeatFilter->DSTEventRepeatLineLightInfo[i].ucLightKind = 0;
		}
		pDSTEventRepeatFilter->DSTEventRepeatHookInfo.wEventCode = 0;
		pDSTEventRepeatFilter->DSTEventRepeatAudioInfo.wSubReason = 0;
		pDSTEventRepeatFilter->DSTEventRepeatMsgLightInfo.wEventCode = 0;
		pDSTEventRepeatFilter->DSTEventRepeatSpeakerLightInfo.wEventCode = 0;
		pDSTEventRepeatFilter->DSTEventRepeatIntercomLightInfo.wEventCode = 0;
		pDSTEventRepeatFilter->DSTEventRepeatSpeeddialLightInfo.wEventCode = 0;
		pDSTEventRepeatFilter->DSTEventRepeatDNDLightInfo.wEventCode = 0;
		pDSTEventRepeatFilter->DSTEventRepeatMuteLightInfo.wEventCode = 0;
		pDSTEventRepeatFilter->DSTEventRepeatConferenceLightInfo.wEventCode = 0;
		pDSTEventRepeatFilter->DSTEventRepeatFeatureLightInfo.wEventCode = 0;
		pDSTEventRepeatFilter->DSTEventRepeatMicLightInfo.wEventCode = 0;
		pDSTEventRepeatFilter->DSTEventRepeatAnswerLightInfo.wEventCode = 0;
		pDSTEventRepeatFilter->DSTEventRepeatFlashBtnInfo.wEventCode = 0;
		pDSTEventRepeatFilter->DSTEventRepeatRingoffInfo.bOutput = TRUE;
		pDSTEventRepeatFilter->DSTEventRepeatLCDInfo.bOutput = TRUE;
		memset(pDSTEventRepeatFilter->DSTEventRepeatLCDInfo.pucBuffer,0,DSTEVENT_BUFFER_MAXLEN);
		//重复事件过滤

        if ((pCh->ucDSTRouterFlag&S_AL) != S_AL)
        {
            continue;
        }

        pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;

        memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN); //清空显示信息缓冲
        pDSTAnalyseInfo->ucCurLCDEndPos = 0;

        memset(pDSTAnalyseInfo->szDKeyInfo, 0, sizeof(char) * MAX_DKEY_LEN); //清空拨号键缓冲
        pDSTAnalyseInfo->ucCurDKeyEndPos = 0;
        pDSTAnalyseInfo->ucDstNumType = DSTNUMTYPE_NONE;
        pDSTAnalyseInfo->dwLampNum = 0xffffffff; //added by lgj for 上海涵易2616振铃出错, 2007.04.19
        pCh->wCnt = 0;   //added by zyq for DST_Ericsson_ELU25,2006.9.18
        //+++start+++ added by lgj for ChannelState prove, 2007.07.19
        pDSTAnalyseInfo->bHandSet = FALSE;
        pDSTAnalyseInfo->bSpeakerLamp = FALSE;

        for (uc = 0; uc < MAX_LIGHT_NUM; uc++)
        {
            pDSTAnalyseInfo->Light[uc].dwLightState = EVT_LIGHT_OFF;
            pDSTAnalyseInfo->Light[uc].dwLightInfo = 0;
        }

        //+++ end +++ added by lgj for ChannelState prove, 2007.07.19

		/*
        //+++start+++ added by yjl for SC-702 D信道事件刷新开关, 2008.06.04
        pDEventUpdates_DSTEvent = &pCh->DEventUpdates_DSTEvent;

        pDEventUpdates_DSTEvent->dwEventCode = 0;

        pDEventUpdates_DSTEvent->dwSubReason = 0;

        pDEventUpdates_DSTEvent->dwXtraInfo = 0;

        memset(pDEventUpdates_DSTEvent->pucBuffer, 0, sizeof(UCHAR) * DSTEVENT_BUFFER_MAXLEN);

        pDEventUpdates_DSTEvent->dwDataLength = 0;

        //+++ end +++ added by yjl for SC-702 D信道事件刷新开关, 2008.06.04
		*/

        pDSTAnalyseInfo->panasonic_ring = FALSE; //added by yjl for PANASONIC KX, 2007.01.31

        pDSTAnalyseInfo->panasonic_outside_ring = FALSE; //added by yjl for PANASONIC KX, 2007.01.31

        pDSTAnalyseInfo->panasonic_outside_or_inside = 1; //added by yjl for PANASONIC KX, 2007.01.31

        pDSTAnalyseInfo->panasonic_status = 0;

		pDSTAnalyseInfo->bStateRing = FALSE;	//added by wangfeng for sc-3022, 2009.06.03

		pDSTAnalyseInfo->bAvayaRing = FALSE;	//added by wangfeng for sc-3850
    }

    return TRUE;
}

void DSTAnalyseClose()
{
    return;
}

enum
{
    DSTCALLPROCEVT_ONLINE = 0,   //连接
    DSTCALLPROCEVT_OFFLINE,      //断开
    DSTCALLPROCEVT_ONRING,      //开始响铃
    DSTCALLPROCEVT_OFFRING,      //结束响铃
    DSTCALLPROCEVT_ONACTIVE,     //开始通话
    DSTCALLPROCEVT_OFFACTIVE,     //结束通话
    DSTCALLPROCEVT_GETCALLINGID,    //获取主叫号码
    DSTCALLPROCEVT_GETCALLEDID,     //获取被叫号码
	DSTCALLPROCEVT_SIGNALERROR,		//帧同步正常但信号不完整
	DSTCALLPROCEVT_FRAMEERROR,		//帧同步不正常但信号完整
};

void DSTAnalyse_ToNextStep(PCH_INFO pCh, WORD wNewStep)
{
    PCALL_OP p = pCh->pCallOp;
    DWORD dw = p->wCallStep;
    //+++START+++added by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008.7.3

    if (p->wCallStep != wNewStep)
    {
        dw <<= 16;
        p->dwTimeCnt = 0L;
        p->wCallStep = wNewStep;

        dw |= p->wCallStep;

        if (NO_EVENT != nEventWorkMode)
        {
            EventFilter(E_CHG_ChState, pCh->nAppCh, dw);
        }
    }

    //+++END+++added by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008.7.3
    //+++START+++masked by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008/07/04
    /*
    dw<<=16;
    p->dwTimeCnt = 0L;
    p->wCallStep = wNewStep;

    dw |= p->wCallStep;
    if (NO_EVENT != nEventWorkMode) {
     EventFilter(E_CHG_ChState, pCh->nAppCh, dw);
    }
    */
    //+++END+++masked by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008/07/04
}

//清除主叫号码信息
void DSTAnalyse_ClearCallingID(PCH_INFO pCh)
{
    PCALL_OP p = pCh->pCallOp;

    p->nRxCallerIdPos = 0;
    p->nRxCallerIdLen = 0;
    memset(p->szRxCallerIdBuf, 0, sizeof(char) * RxCallerIdBUFSIZE);

    return;
}

//清除被叫号码信息
void DSTAnalyse_ClearCalledID(PCH_INFO pCh)
{
    PCALL_OP p = pCh->pCallOp;

    p->nRxPhoNumPos = 0;
    p->nRx1stPhoNumPos = 0;
    memset(p->pcRxPhoNumBuf, 0, sizeof(char) * RxPhoNumBUFSIZE);

    return;
}

//取出主叫号码
void DSTAnalyse_GetCallingID(PCH_INFO pCh)
{
    strncpy(pCh->CallOp.szRxCallerIdBuf, pCh->DSTAnalyseInfo.szLCDInfo, RxCallerIdBUFSIZE);
    pCh->CallOp.nRxCallerIdLen = strlen(pCh->CallOp.szRxCallerIdBuf);

    return;
}

//取出被叫号码
void DSTAnalyse_GetCalledID(PCH_INFO pCh)
{
    strncpy(pCh->CallOp.pcRxPhoNumBuf, pCh->DSTAnalyseInfo.szLCDInfo, RxPhoNumBUFSIZE);
    pCh->CallOp.nRxPhoNumPos = strlen(pCh->CallOp.pcRxPhoNumBuf);

    return;
}

void DSTAnalyse_CallProc(PCH_INFO pCh, int nEvent)
{
    PCALL_OP pCallOp = pCh->pCallOp;
    WORD wCallStep = pCallOp->wCallStep;
    PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;

    switch (nEvent)
    {
    case DSTCALLPROCEVT_ONLINE:
    {
        switch (wCallStep)
        {
        case S_CALL_STANDBY:
            break;
        case S_CALL_OFFLINE:
		case S_CALL_SIGNAL_ERROR:
		case S_CALL_FRAME_ERROR:
        {
            DSTAnalyse_ClearCallingID(pCh);
            DSTAnalyse_ClearCalledID(pCh);
            //+++start+++ added by lgj for 24DST Release, 2007.01.15
            DSTAnalyseClearDKeyStr(pCh);
            DSTAnalyseClearLCDStr(pCh);
            //+++ end +++ added by lgj for 24DST Release, 2007.01.15
            pDSTAnalyseInfo->ucDstNumType = DSTNUMTYPE_NONE;
            DSTAnalyse_ToNextStep(pCh, S_CALL_STANDBY);
        }

        break;
        case S_CALL_RINGING:
            break;
        case S_DTRC_ACTIVE:
            break;
        default:
            break;
        }
    }

    break;

    case DSTCALLPROCEVT_OFFLINE:
    {
        switch (wCallStep)
        {
        case S_CALL_STANDBY:
        {
            DSTAnalyse_ToNextStep(pCh, S_CALL_OFFLINE);
        }

        break;
        case S_CALL_OFFLINE:
            break;
        case S_CALL_RINGING:
        {
            DSTAnalyse_ToNextStep(pCh, S_CALL_OFFLINE);
        }

        break;
        case S_DTRC_ACTIVE:
        {
            DSTAnalyse_ToNextStep(pCh, S_CALL_OFFLINE);
        }

        break;
        default:
		{
			DSTAnalyse_ToNextStep(pCh, S_CALL_OFFLINE);
		}
            break;
        }
    }

    break;

	//+++start+++	added by wangfeng for DST-24B Release, 2009.06.12
	case DSTCALLPROCEVT_SIGNALERROR:
	{
		switch (wCallStep)
		{
		case S_CALL_SIGNAL_ERROR:	
			break;
		default:
			DSTAnalyse_ToNextStep(pCh, S_CALL_SIGNAL_ERROR);
			break;
		}
	}
	break;

	case DSTCALLPROCEVT_FRAMEERROR:
	{
		switch (wCallStep)
		{
		case S_CALL_FRAME_ERROR:	
			break;
		default:
			DSTAnalyse_ToNextStep(pCh, S_CALL_FRAME_ERROR);
			break;
		}
	}
	break;
	//+++ end +++	added by wangfeng for DST-24B Release, 2009.06.12

    case DSTCALLPROCEVT_ONRING:
    {
        switch (wCallStep)
        {
        case S_CALL_STANDBY:
        {
			DSTAnalyseClearDKeyStr(pCh);	//added by wangfeng for sc-3022, 2009.06.04
            DSTAnalyse_ClearCallingID(pCh);
            DSTAnalyse_ClearCalledID(pCh);
            pDSTAnalyseInfo->ucDstNumType = DSTNUMTYPE_CALLINGID;
            DSTAnalyse_ToNextStep(pCh, S_CALL_RINGING);
        }

        break;
        case S_CALL_OFFLINE:
            break;
        case S_CALL_RINGING:
            break;
        case S_DTRC_ACTIVE:
            break;
        default:
            break;
        }
    }

    break;

    case DSTCALLPROCEVT_OFFRING:
    {
        switch (wCallStep)
        {
        case S_CALL_STANDBY:
            break;
        case S_CALL_OFFLINE:
            break;
        case S_CALL_RINGING:
        {
            pDSTAnalyseInfo->ucDstNumType = DSTNUMTYPE_NONE;
            DSTAnalyse_ToNextStep(pCh, S_CALL_STANDBY);
        }

        break;
        case S_DTRC_ACTIVE:
            break;
        default:
            break;
        }
    }

    break;

    case DSTCALLPROCEVT_ONACTIVE:
    {
        switch (wCallStep)
        {
        case S_CALL_STANDBY:
        {
            DSTAnalyse_ClearCallingID(pCh);
            DSTAnalyse_ClearCalledID(pCh);
            DSTAnalyseClearDKeyStr(pCh);  //added by lgj for 24DST Release, 2007.01.15
            pDSTAnalyseInfo->ucDstNumType = DSTNUMTYPE_CALLEDID;
            DSTAnalyse_ToNextStep(pCh, S_DTRC_ACTIVE);
        }

        break;
        case S_CALL_OFFLINE:
            break;
        case S_CALL_RINGING:
        {
            DSTAnalyse_ToNextStep(pCh, S_DTRC_ACTIVE);
        }

        break;
        case S_DTRC_ACTIVE:
            break;
        default:
            break;
        }
    }

    break;

    case DSTCALLPROCEVT_OFFACTIVE:
    {
        switch (wCallStep)
        {
        case S_CALL_STANDBY:
            break;
        case S_CALL_OFFLINE:
            break;
        case S_CALL_RINGING:
            break;
        case S_DTRC_ACTIVE:
        {
            pDSTAnalyseInfo->ucDstNumType = DSTNUMTYPE_NONE;
            DSTAnalyse_ToNextStep(pCh, S_CALL_STANDBY);
        }

        break;
        default:
            break;
        }
    }

    break;

    case DSTCALLPROCEVT_GETCALLINGID:
    {
        if (pDSTAnalyseInfo->ucDstNumType == DSTNUMTYPE_CALLINGID)
        {
            DSTAnalyse_GetCallingID(pCh);
            pDSTAnalyseInfo->ucDstNumType = DSTNUMTYPE_NONE;
        }
    }

    break;

    case DSTCALLPROCEVT_GETCALLEDID:
    {
        if (pDSTAnalyseInfo->ucDstNumType == DSTNUMTYPE_CALLEDID)
        {
            DSTAnalyse_GetCalledID(pCh);
            pDSTAnalyseInfo->ucDstNumType = DSTNUMTYPE_NONE;
        }
    }

    break;

    default:
        break;
    }
}

//***************************************************************************************************************************************
//START: Siemens Hicom/Hipath 消息解释
//***************************************************************************************************************************************
void DSTAnalyse_SiemensHicomHipathMsgAnalyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
    PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;

    switch (pDSTEvent->dwEventCode)
    {
    case EVT_DIGIT_PRESSED:
    {
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
        pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos + 1) % MAX_DKEY_LEN;
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
    }

    break;
    //+++start+++ added by yjl for DST用于Siemens Hapath3500交换机Opipoint 500 Standard话机时，状态迁移有问题,2007.11.15
    case EVT_OFFHOOK:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
    }

    break;
    //+++ end +++ added by yjl for DST用于Siemens Hapath3500交换机Opipoint 500 Standard话机时，状态迁移有问题,2006.11.15

    case EVT_AUDIO_CHANGE:
    {
        if (pDSTEvent->dwSubReason == 0)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
        }
        else
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
        }
    }

    break;
    case EVT_RING_ON:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
    }

    break;
    case EVT_RING_OFF:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
    }

    break;
    case EVT_DISPLAY_CLEAR:
    {
        memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN); //清空显示信息缓冲
        pDSTAnalyseInfo->ucCurLCDEndPos = 0;
    }

    break;
    case EVT_MESSAGE_CHANGE:
    {
        strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
    }

    break;
    default:
        break;
    }

    return;
}

//***************************************************************************************************************************************
//END:  Siemens Hicom/Hipath 消息解释
//***************************************************************************************************************************************

//+++start+++ added by lgj for NEC DST,2006.09.27
//***************************************************************************************************************************************
//START: NEC 消息解释
//***************************************************************************************************************************************
void DSTAnalyse_NECMsgAnalyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
    PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;

    switch (pDSTEvent->dwEventCode)
    {
    case EVT_DIGIT_PRESSED:
    {
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
        pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos + 1) % MAX_DKEY_LEN;
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
    }

    break;
    case EVT_AUDIO_CHANGE:
    {
        if (pDSTEvent->dwSubReason == 0)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
        }
        else
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
        }
    }

    break;
    case EVT_RING_ON:
    case EVT_RING_LIGHT_FLASHING:
    case EVT_RING_LIGHT_FASTFLASHING:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
    }

    break;
    case EVT_RING_OFF:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
    }

    break;
    case EVT_DISPLAY_CLEAR:
    {
        memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN); //清空显示信息缓冲
        pDSTAnalyseInfo->ucCurLCDEndPos = 0;
    }

    break;
    case EVT_MESSAGE_CHANGE:
    {
        strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
    }

    break;
    default:
        break;
    }

    return;
}

//***************************************************************************************************************************************
//END:  NEC 消息解释
//***************************************************************************************************************************************
//+++ end +++ added by lgj for NEC DST,2006.09.27

//+++START+++ added by hpf for Avaya 2W DST, 2006.10.14
//***************************************************************************************************************************************
//START: Avaya 2W 消息解释
//***************************************************************************************************************************************
void DSTAnalyse_Avaya_2_MsgAnalyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
    PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;

    switch (pDSTEvent->dwEventCode)
    {
    case EVT_DIGIT_PRESSED:
    {
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
        pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos + 1) % MAX_DKEY_LEN;
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
    }

    break;
    case EVT_OFFHOOK:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
    }

    break;
    case EVT_ONHOOK:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
    }

    break;
    case EVT_RING_ON:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
    }

    break;
    case EVT_RING_OFF:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
    }

    break;
    case EVT_DISPLAY_CLEAR:
    {
        memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = 0;
    }

    break;
    case EVT_MESSAGE_CHANGE:
    {
        strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
    }

    break;
    default:
        break;
    }

    return;
}

//***************************************************************************************************************************************
//END:  Avaya 2W 消息解释
//***************************************************************************************************************************************
//+++ END +++ added by hpf for Avaya 2W DST, 2006.10.14

//+++START+++ added by zyq for DST_alcatel4200/4400, 2006.08.18
//***************************************************************************************************************************************
//START: Alcatel 4200/4400 消息解释
//***************************************************************************************************************************************
void DSTAnalyse_Alcatel4200_4400MsgAnalyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
    PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;

    switch (pDSTEvent->dwEventCode)
    {
    case EVT_DIGIT_PRESSED://1006
    {
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
        pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos + 1) % MAX_DKEY_LEN;
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
    }

    break;
    case EVT_AUDIO_CHANGE:
    {
        if (pDSTEvent->dwSubReason == 0)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
        }
        else
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
        }
    }

    break;
    case EVT_RING_ON://101f
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
    }

    break;

    case EVT_RING_OFF:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
    }

    break;

    case EVT_DISPLAY_CLEAR://102a
    {
        memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = 0;
    }

    break;
    case EVT_MESSAGE_CHANGE://1008
    {
        strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
    }

    break;
    default:
        break;
    }

    return;
}

//***************************************************************************************************************************************
//END:  Alcatel 4200/4400 消息解释
//***************************************************************************************************************************************
//+++ END +++ added by zyq for DST_alcatel4200/4400, 2006.08.18

//+++START+++ added by yjl for Nortel Meridian1 DST, 2006.10.20
//***************************************************************************************************************************************
//START: Nortel Meridian1 消息解释
//***************************************************************************************************************************************
void DSTAnalyse_TakeCountOf8ms(PCH_INFO pCh)
{
    switch (pCh->wPBXType)
    {
    case MERIDIAN:
    {
        if (pCh->Total8ms > 65)
        {
            if (DSTAnalyse_CallProc != NULL)
            {
                DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
                DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
            }

            pCh->Total8ms = -1;
        }
        else
        {
            pCh->Total8ms++;
        }
    }

    break;

    case NORSTAR:
    {
        if (pCh->Total8ms > 650)
        {
            if (DSTAnalyse_CallProc != NULL)
            {
                DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
            }

            pCh->Total8ms = -1;
        }
        else
        {
            pCh->Total8ms++;
        }
    }

    break;

    default:
        break;
    }

}

//+++START+++   added by yjl for SC-110, 2008.01.21
void DSTAnalyse_NortelMerdian1MsgAnalyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
    PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;

    int num = 0;
    bool allislightoff = TRUE;

    switch (pDSTEvent->dwEventCode)
    {
    case EVT_RING_ON:
    case EVT_RING_LIGHT_FLASHING:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
        pDSTAnalyseInfo->state = 2; ///RING
    }

    break;

    case EVT_DIGIT_PRESSED:
    {
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
        pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos + 1) % MAX_DKEY_LEN;
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
    }

    break;

    case DST_LT_ON:
    {
        if ((pDSTEvent->dwSubReason & 0xff) > MAX_LIGHT_NUM - 1)
        {
            break;
        }

        pDSTAnalyseInfo->Light[pDSTEvent->dwSubReason & 0xff].dwLightState =  DST_LT_ON;

        if (pDSTAnalyseInfo->state == 2)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
        }

        if (pDSTAnalyseInfo->state == 0)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
        }

        pDSTAnalyseInfo->state = 1;

    }

    break;

    case DST_LT_OFF:
    {
        if ((pDSTEvent->dwSubReason & 0xff) > MAX_LIGHT_NUM - 1)
        {
            break;
        }

        pDSTAnalyseInfo->Light[pDSTEvent->dwSubReason & 0xff].dwLightState =  DST_LT_OFF;

        for (num = 0; num < MAX_LIGHT_NUM; ++num)
        {
            if (pDSTAnalyseInfo->Light[num].dwLightState != DST_LT_OFF)
            {
                allislightoff = FALSE;
            }
        }

        if (allislightoff == TRUE)
        {
            switch (pDSTAnalyseInfo->state)
            {
            case 0:
                break;

            case 1:
            {
                DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
                DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
                pDSTAnalyseInfo->state = 0;
            }

            break;

            case 2:
            {
                DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
                DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
                pDSTAnalyseInfo->state = 0;
            }

            break;

            default:
                break;
            }
        }

    }

    break;

    case DST_LT_FLASHING:
	case DST_LT_FASTFLASHING:	//added by wangfeng for sc-3738, 2009.10.28
    {
        if ((pDSTEvent->dwSubReason & 0xff) > MAX_LIGHT_NUM - 1)
        {
            break;
        }

        if (pDSTAnalyseInfo->state == 0)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
            pDSTAnalyseInfo->state = 2; ///RING
        }

        pDSTAnalyseInfo->Light[pDSTEvent->dwSubReason & 0xff].dwLightState = DST_LT_FLASHING;
    }

    break;

    case EVT_DISPLAY_CLEAR:
    {
        memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN); //清空显示信息缓冲
        pDSTAnalyseInfo->ucCurLCDEndPos = 0;
    }

    break;

    case EVT_MESSAGE_CHANGE:
    {
        strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
    }

    break;

    default:
        break;
    }
}

//+++ END +++   added by yjl for SC-110, 2008.01.21
//***************************************************************************************************************************************
//END:  Nortel Meridian1 消息解释
//***************************************************************************************************************************************
//+++ END +++ added by yjl for Nortel Meridian1 DST, 2006.10.20

//+++start+++	added by wangfeng for sc-2950上海PCS, 2009.07.23
void DSTAnalyse_NortelMerdian1Analyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
    PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;

    int num = 0;
    bool allislightoff = TRUE;

    switch (pDSTEvent->dwEventCode)
    {
    case EVT_RING_ON:
    case EVT_RING_LIGHT_FLASHING:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
        pDSTAnalyseInfo->state = 2; ///RING
    }

    break;

    case EVT_DIGIT_PRESSED:
    {
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
        pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos + 1) % MAX_DKEY_LEN;
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
    }

    break;

    case DST_LT_ON:
    {
        if(((pDSTEvent->dwSubReason & 0xff) == 0x0) || ((pDSTEvent->dwSubReason & 0xff) == 0x3))
		{
			pDSTAnalyseInfo->Light[pDSTEvent->dwSubReason & 0xff].dwLightState = DST_LT_ON;
			if(pDSTAnalyseInfo->state == 2)
			{
				DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
				DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
			}
			else if(pDSTAnalyseInfo->state == 0)
			{
				DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
				DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
			}
			pDSTAnalyseInfo->state = 1;
		}
		else
		{
			break;
		}
    }

    break;

    case DST_LT_OFF:
    {
        if ((pDSTEvent->dwSubReason & 0xff) > MAX_LIGHT_NUM - 1)
        {
            break;
        }

        pDSTAnalyseInfo->Light[pDSTEvent->dwSubReason & 0xff].dwLightState =  DST_LT_OFF;

        for (num = 0; num < MAX_LIGHT_NUM; ++num)
        {
            if (pDSTAnalyseInfo->Light[num].dwLightState != DST_LT_OFF)
            {
                allislightoff = FALSE;
            }
        }

        if (allislightoff == TRUE)
        {
            switch (pDSTAnalyseInfo->state)
            {
            case 0:
                break;

            case 1:
            {
                DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
                DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
                pDSTAnalyseInfo->state = 0;
            }

            break;

            case 2:
            {
                DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
                DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
                pDSTAnalyseInfo->state = 0;
            }

            break;

            default:
                break;
            }
        }

    }

    break;

    case DST_LT_FLASHING:
    {
        if ((pDSTEvent->dwSubReason & 0xff) > MAX_LIGHT_NUM - 1)
        {
            break;
        }

        if (pDSTAnalyseInfo->state == 0)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
            pDSTAnalyseInfo->state = 2; ///RING
        }

        pDSTAnalyseInfo->Light[pDSTEvent->dwSubReason & 0xff].dwLightState = DST_LT_FLASHING;
    }

    break;

    case EVT_DISPLAY_CLEAR:
    {
        memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN); //清空显示信息缓冲
        pDSTAnalyseInfo->ucCurLCDEndPos = 0;
    }

    break;

    case EVT_MESSAGE_CHANGE:
    {
        strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
    }

    break;

    default:
        break;
    }
}
//+++ end +++	added by wangfeng for sc-2950上海PCS, 2009.07.23

//+++SATRT+++   added by yjl for NortelNorstar, 2007.01.22
//***************************************************************************************************************************************
//START: Nortel Norstar 消息解释
//***************************************************************************************************************************************
void DSTAnalyse_NortelNorstarMsgAnalyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
    PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;

    switch (pDSTEvent->dwEventCode)
    {
        //+++start+++ added by lgj for 中东 2007.06.12
    case EVT_RELEASE_BUTTON_PRESSED:
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
        break;
        //+++ end +++ added by lgj for 中东 2007.06.12

    case EVT_DIGIT_PRESSED:
    {
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
        pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos + 1) % MAX_DKEY_LEN;
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
    }

    break;

    case EVT_AUDIO_CHANGE:
    {
        if (pDSTEvent->dwSubReason == 0)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
        }
        else
        {
            if (pDSTEvent->dwSubReason != 0xc) //added by lgj for 中东 2007.06.12
            {
                DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
                DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
            }
        }
    }

    break;

    case EVT_RING_ON:
    {
        //+++START+++ added by yjl for DST, 2007.01.22
        if (pCh->Total8ms == -1)
        {
            if (DSTAnalyse_CallProc != NULL)
            {
                DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
            }
        }

        pCh->Total8ms = 0;

        //+++ END +++ added by yjl for DST, 2007.01.22
    }

    break;

    case EVT_RING_OFF:
    {
    }

    break;

    case EVT_DISPLAY_CLEAR:
    {
        memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN); //清空显示信息缓冲
        pDSTAnalyseInfo->ucCurLCDEndPos = 0;
    }

    break;

    case EVT_MESSAGE_CHANGE:
    {
        strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
    }

    break;

    default:
        break;
    }
}

//***************************************************************************************************************************************
//END:  Nortel Norstar 消息解释
//***************************************************************************************************************************************
//+++ END +++   added by yjl for NortelNorstar, 2007.01.22

//+++start+++	added by wangfeng for sc-2564, 2009.03.18
void DSTAnalyse_NortelNorstarAnalyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
    PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;
	
    switch (pDSTEvent->dwEventCode)
    {
    case EVT_RELEASE_BUTTON_PRESSED:
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
        break;
		
    case EVT_DIGIT_PRESSED:
		{
			pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
			pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos + 1) % MAX_DKEY_LEN;
			pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
		}
		
		break;
		
    case EVT_AUDIO_CHANGE:
		{
			if (pDSTEvent->dwSubReason == 0)
			{
				DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
				DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
			}
			else
			{
				DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
				DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
			}
		}
		
		break;
		
    case EVT_RING_ON:
		{
			if (pCh->Total8ms == -1)
			{
				if (DSTAnalyse_CallProc != NULL)
				{
					DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
				}
			}
			
			pCh->Total8ms = 0;
		}
		
		break;
		
    case EVT_DISPLAY_CLEAR:
		{
			memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);
			pDSTAnalyseInfo->ucCurLCDEndPos = 0;
		}
		
		break;
		
    case EVT_MESSAGE_CHANGE:
		{
			strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
			pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
		}
		
		break;
		
    default:
        break;
    }
}
//+++ end +++	added by wangfeng for sc-2564, 2009.03.18

//+++START+++   added by yjl for PANASONIC KX, 2007.01.31
//***************************************************************************************************************************************
//START: Panasonic KX 消息解释
//***************************************************************************************************************************************
void DSTAnalyse_PANASONIC_KX_MsgAnalyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
    /**********************************************************************
    * 说明：由于状态机比较复杂，分为2个状态机来实现
    * panasonic_outside_or_inside   1。初始状态 2。内线状态 3。外线状态
    * panasonic_outside_ring        FALSE.初始状态 TRUE.外线振铃
    * panasonic_ring                FALSE.初始状态 TRUE.内线振铃
    * 内线状态机     不涉及外线
    * 外线状态机     涉及外线
    **********************************************************************/
    PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;

    switch (pDSTEvent->dwEventCode)
    {
    case EVT_DIGIT_PRESSED:
    {
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
        pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos + 1) % MAX_DKEY_LEN;
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
    }

    break;

    //***********************外线状态机部分*********************
    case EVT_LINE_LIGHT_FASTFLASHING:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
        pDSTAnalyseInfo->panasonic_outside_ring = TRUE;
        pDSTAnalyseInfo->panasonic_outside_or_inside = 3;
    }

    break;

    case EVT_LINE_LIGHT_ON: ///add
    {
        if ((pDSTEvent->dwSubReason & 0x300) == 0x100)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
            pDSTAnalyseInfo->panasonic_outside_or_inside = 3;
        }

        if ((pDSTEvent->dwSubReason & 0x300) == 0x200)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
            pDSTAnalyseInfo->panasonic_outside_or_inside = 1;
        }
    }

    break;

    case EVT_RING_OFF:
    {
        if (pDSTAnalyseInfo->panasonic_outside_ring == TRUE && pDSTAnalyseInfo->panasonic_outside_or_inside == 3)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
            pDSTAnalyseInfo->panasonic_outside_or_inside = 1;
            pDSTAnalyseInfo->panasonic_outside_ring = FALSE;
        }
    }

    break;
    //***********************外线状态机部分*********************

    //***********************内线状态机部分*********************
    case EVT_INTERCOM_LIGHT_ON:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
        pDSTAnalyseInfo->panasonic_outside_or_inside = 2;
    }

    break;

    case EVT_INTERCOM_LIGHT_OFF:
    {
        if (pDSTAnalyseInfo->panasonic_ring == TRUE)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
            pDSTAnalyseInfo->panasonic_ring = FALSE;
        }
        else
        {
            if (pDSTAnalyseInfo->panasonic_outside_or_inside == 2)
            {
                DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
                DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
                pDSTAnalyseInfo->panasonic_ring = FALSE;
                pDSTAnalyseInfo->panasonic_outside_or_inside = 1;
            }
        }
    }

    break;

    case EVT_INTERCOM_LIGHT_FASTFLASHING:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
        pDSTAnalyseInfo->panasonic_ring = TRUE;
        pDSTAnalyseInfo->panasonic_outside_or_inside = 2;
    }

    break;
    //***********************内线状态机部分*********************

    case EVT_DISPLAY_CLEAR:
    {
        memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN); //清空显示信息缓冲
        pDSTAnalyseInfo->ucCurLCDEndPos = 0;
    }

    break;

    case EVT_MESSAGE_CHANGE:
    {
        strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
    }

    break;

    default:
        break;
    }
}

//***************************************************************************************************************************************
//END:  Panasonic KX 消息解释
//***************************************************************************************************************************************
//+++ END +++   added by yjl for PANASONIC KX, 2007.01.31

//SC-111
void DSTAnalyse_PANASONIC_KX_FunMsgAnalyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
    //pCh->panasonic_status 初始化0 手柄摘机1 免提2 振铃4
    PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;

    switch (pDSTEvent->dwEventCode)
    {
    case EVT_DIGIT_PRESSED:
    {
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
        pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos + 1) % MAX_DKEY_LEN;
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
    }

    break;

    case EVT_OFFHOOK:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
        pDSTAnalyseInfo->panasonic_status = pDSTAnalyseInfo->panasonic_status | 1;
    }

    break;

    case EVT_SPEAKER_LIGHT_ON:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
        pDSTAnalyseInfo->panasonic_status = pDSTAnalyseInfo->panasonic_status | 2;
    }

    break;

    case EVT_ONHOOK:
    {
        if ((pDSTAnalyseInfo->panasonic_status & 1) == 1)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
            pDSTAnalyseInfo->panasonic_status = pDSTAnalyseInfo->panasonic_status & ~1;
        }
    }

    break;

    case EVT_SPEAKER_LIGHT_OFF:
    {
        //if((pDSTAnalyseInfo->panasonic_status & 2) == 2) //masked by wangfeng for sc-1812, 2008.10.28
        //+++start+++ added by wangfeng for sc-1812, 2008.10.28
        if ((pDSTAnalyseInfo->panasonic_status & 2) == 2
                && (pDSTAnalyseInfo->panasonic_status & 1) == 0)
            //+++ end +++ added by wangfeng for sc-1812, 2008.10.28
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
            pDSTAnalyseInfo->panasonic_status = pDSTAnalyseInfo->panasonic_status & ~2;
        }
    }

    break;

    case EVT_RING_ON:
    case EVT_RING_LIGHT_FASTFLASHING: //added by wangfeng for SC-1812, 2008.11.03
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
        pDSTAnalyseInfo->panasonic_status = pDSTAnalyseInfo->panasonic_status | 4;
    }

    break;

    case EVT_AUDIO_CHANGE:
    {
        if (((pDSTAnalyseInfo->panasonic_status & 4) == 4) && pDSTEvent->dwSubReason != 0)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
            pDSTAnalyseInfo->panasonic_status = pDSTAnalyseInfo->panasonic_status & ~4;
        }
    }

    case EVT_RING_LIGHT_OFF:
    {
        if ((pDSTAnalyseInfo->panasonic_status & 4) == 4)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
            pDSTAnalyseInfo->panasonic_status = pDSTAnalyseInfo->panasonic_status & ~4;
        }
    }

    break;

//  case EVT_RING_OFF:
//   {
//    if(pCh->panasonic_status == 3)
//    {
//     DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
//     DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
//     pCh->panasonic_status = -1;
//    }
//   }
//   break;

    case EVT_DISPLAY_CLEAR:
    {
        memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN); //清空显示信息缓冲
        pDSTAnalyseInfo->ucCurLCDEndPos = 0;
    }

    break;

    case EVT_MESSAGE_CHANGE:
    {
        strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
    }

    break;

    default:
        break;
    }
}

//SC-111


//+++START+++ added by hpf for Samsung DCS-828 DST, 2006.11.27
//***************************************************************************************************************************************
//START: SAMSUNG DCS-828 消息解释
//***************************************************************************************************************************************
//+++START+++ masked by zyq for DST_sumsung,2007.1.30
/*void DSTAnalyse_SAMSUNG_DCS_828_MsgAnalyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
 PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;
 PCALL_OP pCallOp = pCh->pCallOp;

 switch(pDSTEvent->dwEventCode)
 {
 case EVT_DIGIT_PRESSED:
  {
   pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
   pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos+1)%MAX_DKEY_LEN;
   pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
  }
  break;
 case EVT_ONHOOK:
  {
   DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
   DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
  }
  break;
 case EVT_OFFHOOK:
  {
   DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
   DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
  }
  break;
 case EVT_RING_ON:
  {
   DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
  }
 case DST_FUNC_LT_VERY_FASTFLASHING:
  {
   if((pDSTEvent->dwSubReason & 0x00000100) == 0x100)
   {
    DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
   }
  }
  break;
 case EVT_RING_OFF:
  {
   DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
   DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
  }
  break;
 case EVT_DISPLAY_CLEAR:
  {
   memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);
   pDSTAnalyseInfo->ucCurLCDEndPos = 0;
  }
  break;
 case EVT_MESSAGE_CHANGE:
  {
   strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
   pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
  }
  break;
 case EVT_LIGHT_ON:
  {
   if((pDSTEvent->dwSubReason & 0x00000100) == 0x100)
   {
    DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
    DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
   }
  }
 case EVT_LIGHT_OFF:
  {
   if((pDSTEvent->dwSubReason & 0x00000200) == 0x200)
   {
    if(pCallOp->wCallStep == S_DTRC_ACTIVE)
    {
     DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
     DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
    }
    else if(pCallOp->wCallStep == S_CALL_RINGING)
    {
     DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
     DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
    }

   }
  }
 default:
  break;
 }
 return;
}*/
//+++ END +++ masked by zyq for DST_sumsung,2007.1.30
//+++START+++ modified by zyq for DST_sumsung,2007.1.30
void DSTAnalyse_SAMSUNG_DCS_828_MsgAnalyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
    PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;
    PCALL_OP pCallOp = pCh->pCallOp;
    DWORD dwLampNum;
    dwLampNum = 0;

    switch (pDSTEvent->dwEventCode)
    {
    case EVT_DIGIT_PRESSED:
    {
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
        pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos + 1) % MAX_DKEY_LEN;
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
    }

    break;
    case EVT_ONHOOK:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
    }

    break;
    case EVT_OFFHOOK:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
    }

    break;
    case EVT_RING_ON:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
    }

    case DST_FUNC_LT_VERY_FASTFLASHING:
    {
        if ((pDSTEvent->dwSubReason & 0x00000100) == 0x100)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
        }
    }

    break;
    case EVT_RING_OFF:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
    }

    break;
    case EVT_DISPLAY_CLEAR:
    {
        memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = 0;
    }

    break;
    case EVT_MESSAGE_CHANGE:
    {
        strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
    }

    break;
    case EVT_LIGHT_ON:
    {
        if ((pDSTEvent->dwSubReason & 0x00000100) == 0x100)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
        }
        else if ((pDSTEvent->dwSubReason & 0x00000200) == 0x200)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
        }
    }

    break;
    case EVT_LIGHT_OFF:
    {
        if ((pDSTEvent->dwSubReason & 0x00000300) == 0x200)
        {
            dwLampNum = pDSTEvent->dwSubReason & 0xff;

            if (dwLampNum >= 0 && dwLampNum <= 0xa)
            {
                if (pCallOp->wCallStep == S_DTRC_ACTIVE)
                {
                    DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
                    DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
                }
                else if (pCallOp->wCallStep == S_CALL_RINGING)
                {
                    DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
                    DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
                }
            }
        }
    }

    default:
        break;
    }

    return;
}

//+++ END +++ modified by zyq for DST_sumsung,2007.1.30
//***************************************************************************************************************************************
//END:  SAMSUNG DCS-828 消息解释
//***************************************************************************************************************************************
//+++ END +++ added by hpf for Samsung DCS-828 DST, 2006.11.27

//+++START+++ added by zyq for DST_Ericsson_ELU25,2006.9.18
//***************************************************************************************************************************************
//START:  Ericsson_ELU25 消息解释
//***************************************************************************************************************************************
void DSTAnalyse_Ericsson_ELU25MsgAnalyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
    PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;

    switch (pDSTEvent->dwEventCode)
    {
    case EVT_DIGIT_PRESSED:
    {
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
        pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos + 1) % MAX_DKEY_LEN;
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
    }

    break;
    case EVT_AUDIO_CHANGE:
    {
        /*
        if(pCh->wCnt == 0)
        {
         pCh->wCnt++;
        }
        else
        {
         pCh->wCnt = 0;
         if(pDSTEvent->dwSubReason == 0)
         {
          DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
         }
         else if(pDSTEvent->dwSubReason != 0)
         {
          DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
          DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
         }
        }
        */
        if (pDSTEvent->dwSubReason == 0)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
        }
        else if (pDSTEvent->dwSubReason != 0)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
        }
    }

    break;
    //+++start+++ added by lgj for GETC,2007.09.12
    case EVT_OFFHOOK:
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
        break;
        //+++start+++ added by lgj for GETC,2007.09.12

    case EVT_RING_ON:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
    }

    break;

    case EVT_RING_OFF:
    {
        /*
         if (pDSTAnalyseInfo->ucDstNumType == DSTNUMTYPE_CALLINGID)
         {
          DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
          DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
          DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
         }
        */
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
    }

    break;

    case EVT_DISPLAY_CLEAR:
    {
        memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN); //清空显示信息缓冲
        pDSTAnalyseInfo->ucCurLCDEndPos = 0;
    }

    break;
    case EVT_MESSAGE_CHANGE:
    {
        strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
    }

    break;
    default:
        break;
    }

    return;
}

//***************************************************************************************************************************************
//END:  Ericsson_ELU25 消息解释
//***************************************************************************************************************************************
//+++ END +++ added by zyq for DST_Ericsson_ELU25,2006.9.18

//+++start+++ added by lgj for telkom, 2007.05.11
void DSTAnalyse_TelKomMsgAnalyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
    PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;

    switch (pDSTEvent->dwEventCode)
    {
	case EVT_SPEAKER_BUTTON_PRESSED:
		pDSTAnalyseInfo->bSpeakerBtnPressed = TRUE;
		break;
    case EVT_OFFHOOK:
    case EVT_SPEAKER_LIGHT_ON:
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
        break;
	case EVT_ONHOOK:
		DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
		DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
		break;	
	case EVT_SPEAKER_LIGHT_OFF:
		if(pDSTAnalyseInfo->bSpeakerBtnPressed)
		{
			pDSTAnalyseInfo->bSpeakerBtnPressed = FALSE;
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
		}
		break;
    case EVT_AUDIO_CHANGE:
    {
        if (pDSTEvent->dwSubReason == 0)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
        }
    }

    break;
    case EVT_DIGIT_PRESSED:
    {
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
        pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos + 1) % MAX_DKEY_LEN;
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
    }

    break;
    case EVT_RING_ON:
    case EVT_RING_LIGHT_FLASHING:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
    }

    break;
    case EVT_RING_OFF:
    case EVT_RING_LIGHT_OFF:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
    }

    break;
    case EVT_DISPLAY_CLEAR:
    {
        memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = 0;
    }

    break;
    case EVT_MESSAGE_CHANGE:
    {
        strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
    }

    break;
    default:
        break;
    }

    return;
}

//+++ end +++ added by lgj for telkom, 2007.05.11

//+++start+++ added by lgj for Mitel, 2007.07.10
void DSTAnalyse_MITELMsgAnalyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
    PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;

    switch (pDSTEvent->dwEventCode)
    {
    case EVT_DIGIT_PRESSED:
    {
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
        pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos + 1) % MAX_DKEY_LEN;
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
    }

    break;
    case EVT_AUDIO_CHANGE:
    {
        if (pDSTEvent->dwSubReason == 0)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
        }
        else
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
        }
    }

    break;
    case EVT_RING_ON:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
    }

    break;
    case EVT_RING_OFF:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
    }

    break;
    case EVT_DISPLAY_CLEAR:
    {
        memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN); //清空显示信息缓冲
        pDSTAnalyseInfo->ucCurLCDEndPos = 0;
    }

    break;
    case EVT_MESSAGE_CHANGE:
    {
        strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
    }

    break;
    default:
        break;
    }

    return;
}

void DSTAnalyse_AC_MITELMsgAnalyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
    PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;

    switch (pDSTEvent->dwEventCode)
    {
    case EVT_LIGHT_ON:

        if (pDSTEvent->dwSubReason == 6)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
        }

        break;

    case EVT_LIGHT_FASTFLASHING:

        if (pDSTEvent->dwSubReason == 6)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
        }

        break;

    case EVT_LIGHT_OFF:

        if (pDSTEvent->dwSubReason == 6)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
        }

        break;

    case EVT_DIGIT_PRESSED:
    {
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
        pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos + 1) % MAX_DKEY_LEN;
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
    }

    break;
    case EVT_AUDIO_CHANGE:
    {
        if (pDSTEvent->dwSubReason == 0)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
        }
        else
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
        }
    }

    break;
    case EVT_RING_ON:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
    }

    break;
    case EVT_RING_OFF:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
    }

    break;
    case EVT_DISPLAY_CLEAR:
    {
        memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN); //清空显示信息缓冲
        pDSTAnalyseInfo->ucCurLCDEndPos = 0;
    }

    break;
    case EVT_MESSAGE_CHANGE:
    {
        strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
    }

    break;
    default:
        break;
    }

    return;
}

//+++ end +++ added by lgj for Mitel, 2007.07.10

//+++ start +++ added by yjl for SC-1123,2008.06.12
void DSTAnalyse_AlcatelMsgAnalyse_4019(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
    PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;

    switch (pDSTEvent->dwEventCode)
    {
    case EVT_DIGIT_PRESSED:
    {
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
        pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos + 1) % MAX_DKEY_LEN;
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
    }

    break;

    case DST_OFFHOOK:
    case DST_FEATURE_BTN_PRS:
    case DST_SPEAKER_LT_ON:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
    }

    break;

    case DST_ONHOOK:
    case DST_SPEAKER_LT_OFF:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
    }

    break;

    case EVT_RING_ON:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
    }

    break;

    case EVT_RING_OFF:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
    }

    break;

    case EVT_DISPLAY_CLEAR:
    {
        memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = 0;
    }

    break;

    case EVT_MESSAGE_CHANGE:
    {
        strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
    }

    break;

    default:
        break;
    }

    return;
}

//+++ end +++ added by yjl for SC-1123,2008.06.12


//+++start+++ added by lgj for ChannelState prove, 2007.07.19
void DSTAnalyse_MsgAnalyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
    PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;

    switch (pDSTEvent->dwEventCode)
    {
    case EVT_DIGIT_PRESSED:
    {
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
        pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos + 1) % MAX_DKEY_LEN;
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
    }

    break;
	//sc-5992
	case  DST_FUNC_BTN_PRS:
		if(pDSTEvent->dwSubReason == 0x1b)
		{
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
		}
		break;
	//sc-5992
    case DST_OFFHOOK:
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
        break;
	case DST_ONHOOK:
		DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
		DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
		break;
    case EVT_AUDIO_CHANGE:
    {
        if (pDSTEvent->dwSubReason == 0)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
        }
        else if (pDSTEvent->dwSubReason != 0)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
        }
    }

    break;
    //+++start+++ added by wangfeng for sc-1924, 2008.11.19
    case EVT_ANSWER_BUTTON_PRESSED:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
    }

    break;
    //+++ end +++ added by wangfeng for sc-1924, 2008.11.19
    case EVT_RING_ON:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
    }

    break;
    case EVT_RING_OFF:
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
    }

    break;
    case EVT_DISPLAY_CLEAR:
    {
        memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = 0;
    }

    break;
    case EVT_MESSAGE_CHANGE:
    {
        strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
    }

    break;
    default:
        break;
    }

    return;
}

void DSTAnalyse_LampMsgAnalyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
    PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;

    switch (pDSTEvent->dwEventCode)
    {
    case EVT_DIGIT_PRESSED:
    {
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
        pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos + 1) % MAX_DKEY_LEN;
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
    }

    break;
    case EVT_DISPLAY_CLEAR:
    {
        memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN); //清空显示信息缓冲
        pDSTAnalyseInfo->ucCurLCDEndPos = 0;
    }

    break;
    case EVT_MESSAGE_CHANGE:
    {
        strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
    }

    break;
    case EVT_RING_LIGHT_FLASHING:
    case EVT_RING_LIGHT_FASTFLASHING:
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
        break;
    case EVT_RING_LIGHT_OFF:
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
        break;
    case EVT_SPEAKER_LIGHT_ON:
        pDSTAnalyseInfo->bSpeakerLamp = TRUE;
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
        break;
    case EVT_SPEAKER_LIGHT_OFF:

        if (!pDSTAnalyseInfo->bHandSet && pDSTAnalyseInfo->bSpeakerLamp) //手柄挂机
        {
            pDSTAnalyseInfo->bSpeakerLamp = FALSE;
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
        }

        break;

    case EVT_OFFHOOK:
        pDSTAnalyseInfo->bHandSet = TRUE;
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
        break;
    case EVT_ONHOOK:

        if (pCh->pCallOp->wCallStep == S_DTRC_ACTIVE && pDSTAnalyseInfo->bHandSet)
        {
            pDSTAnalyseInfo->bHandSet = FALSE;

            if (!pDSTAnalyseInfo->bSpeakerLamp) //免提灯灭
            {
                DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
                DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
            }
        }

        break;

    default:
        break;
    }
}

void DSTAnalyse_FunMsgAnalyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
    DWORD dwLampNum;
    UCHAR uc;
    UCHAR ucLightOn, ucLightOff, ucLightOther;
    PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;

    uc = 0;
    dwLampNum = 0;
    ucLightOn = 0;
    ucLightOff = 0;
    ucLightOther = 0;

    switch (pDSTEvent->dwEventCode)
    {
    case EVT_DIGIT_PRESSED:
    {
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
        pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos + 1) % MAX_DKEY_LEN;
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
    }

    break;
    case EVT_DISPLAY_CLEAR:
    {
        memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN); //清空显示信息缓冲
        pDSTAnalyseInfo->ucCurLCDEndPos = 0;
    }

    break;
    case EVT_MESSAGE_CHANGE:
    {
        strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
    }

    break;
    case EVT_LIGHT_ON:
    case EVT_LIGHT_FLASHING:
    case EVT_LIGHT_FASTFLASHING:
    case EVT_LIGHT_QUICKFLASH:
    case EVT_LIGHT_VERY_FASTFLASHING:
    case EVT_LIGHT_OFF:
    {
        dwLampNum = pDSTEvent->dwSubReason & 0xff;

        if (dwLampNum < MAX_LIGHT_NUM)
        {
            pDSTAnalyseInfo->Light[dwLampNum].dwLightState = pDSTEvent->dwEventCode;
            pDSTAnalyseInfo->Light[dwLampNum].dwLightInfo = pDSTEvent->dwSubReason;
        }
    }

    break;
    case EVT_FUNCTION_BUTTON_PRESSED:

        if (pDSTEvent->dwSubReason == 0x1b) //解决AVAYA号码问题
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);

            for (uc = 0; uc < MAX_LIGHT_NUM; uc++)
            {
                pDSTAnalyseInfo->Light[uc].dwLightState = EVT_LIGHT_OFF;
                pDSTAnalyseInfo->Light[uc].dwLightInfo = 0;
            }
        }

        break;

    default:
        break;
    }

    for (uc = 0; uc < MAX_LIGHT_NUM; uc++)
    {
        if (pDSTAnalyseInfo->Light[uc].dwLightState == EVT_LIGHT_ON)
        {
            ucLightOn++;
        }
        else if (pDSTAnalyseInfo->Light[uc].dwLightState == EVT_LIGHT_OFF)
        {
            ucLightOff++;
        }
        else
        {
            ucLightOther++;
        }
    }

    if (ucLightOff == MAX_LIGHT_NUM)
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
    }

    if (ucLightOn > 0)
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
    }

    if (ucLightOther > 0)
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
    }
}

//+++ end +++ added by lgj for ChannelState prove, 2007.07.19

//start for sc-3850 越南AVAYA状态机
void DSTAnalyse_Avaya2420_Analyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
    DWORD dwLampNum;
	DWORD dwLampColor;
    UCHAR uc;
    UCHAR ucLightOn, ucLightOff, ucLightOther;
    PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;

    uc = 0;
    dwLampNum = 0;
    ucLightOn = 0;
    ucLightOff = 0;
    ucLightOther = 0;

    switch (pDSTEvent->dwEventCode)
    {
    case EVT_DIGIT_PRESSED:
    {
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
        pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos + 1) % MAX_DKEY_LEN;
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
    }

    break;
    case EVT_DISPLAY_CLEAR:
    {
        memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN); //清空显示信息缓冲
        pDSTAnalyseInfo->ucCurLCDEndPos = 0;
    }

    break;
    case EVT_MESSAGE_CHANGE:
    {
        strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
    }

    break;
    case EVT_LIGHT_ON:
    case EVT_LIGHT_FLASHING:
    case EVT_LIGHT_OFF:
    {
		dwLampColor = pDSTEvent->dwSubReason & 0x300;
		if((dwLampColor & 0x100) == 0)//只看绿灯
			break;
        dwLampNum = pDSTEvent->dwSubReason & 0xff;

        if (dwLampNum < MAX_LIGHT_NUM)
        {
            pDSTAnalyseInfo->Light[dwLampNum].dwLightState = pDSTEvent->dwEventCode;
            pDSTAnalyseInfo->Light[dwLampNum].dwLightInfo = pDSTEvent->dwSubReason;
        }
    }

    break;

	case EVT_OFFHOOK:
	{
		DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
	}
	break;

	case EVT_FUNCTION_BUTTON_PRESSED:
	{
		if(pDSTEvent->dwSubReason == 0)
		{
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
		}
	}
	break;

	case EVT_RING_ON:
	{
		pDSTAnalyseInfo->bAvayaRing = TRUE;
		DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
	}	
	break;

	case EVT_RING_OFF:
		pDSTAnalyseInfo->bAvayaRing = FALSE;
	break;

	case EVT_ONHOOK:
	case EVT_ABANDONED:
	{
		DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
		DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
	}	
	break;

    default:
        break;
    }

    for (uc = 0; uc < MAX_LIGHT_NUM; uc++)
    {
        if (pDSTAnalyseInfo->Light[uc].dwLightState == EVT_LIGHT_ON)
        {
            ucLightOn++;
        }
        else if (pDSTAnalyseInfo->Light[uc].dwLightState == EVT_LIGHT_OFF)
        {
            ucLightOff++;
        }
        else
        {
            ucLightOther++;
        }
    }

    if (ucLightOff == MAX_LIGHT_NUM)
    {
		if(!pDSTAnalyseInfo->bAvayaRing)
		{
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
		}
    }

    if (ucLightOther > 0)
    {
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
    }
}
//end for sc-3850 越南AVAYA状态机

//+++start+++ added by lgj for ToShiBa,2007.12.04
void DSTAnalyse_ToShiBaMsgAnalyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
    PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;

    switch (pDSTEvent->dwEventCode)
    {
    case EVT_DIGIT_PRESSED:
    {
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
        pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos + 1) % MAX_DKEY_LEN;
        pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
    }

    break;
    case EVT_AUDIO_CHANGE:
    {
        if (pDSTEvent->dwSubReason == 0)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
        }
        else if (pDSTEvent->dwSubReason == 8)
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
        }
        else
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
        }
    }

    break;
    case EVT_OFFHOOK:
    case EVT_SPEAKER_BUTTON_PRESSED:
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
        break;
    case EVT_DISPLAY_CLEAR:
    {
        memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN); //清空显示信息缓冲
        pDSTAnalyseInfo->ucCurLCDEndPos = 0;
    }

    break;
    case EVT_MESSAGE_CHANGE:
    {
        strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
        pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
    }

    break;
    default:
        break;
    }

    return;
}

//+++ end +++ added by lgj for ToShiBa,2007.12.04

void DSTAnalyse_PhilipsMsgAnalyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
	PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;
	if(pDSTEvent->dwEventCode != 0)
	{
		strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
		pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);

		switch(pDSTEvent->dwEventCode)
		{
		case DST_CALL_ALERTING:
			if(pDSTEvent->dwSubReason == 1)
			{
				DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
			}			
			break;
		case DST_CALL_CONNECTED:
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
			break;
		case DST_CALL_RELEASED:
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
			break;
		default:
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
			break;
		}
	}
	return;
}

//+++start+++	added by wangfeng for sc-2513, 2009.03.11
void DSTAnalyse_HarrisMsgAnalyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
	PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;
	
	switch(pDSTEvent->dwEventCode)
	{
	case EVT_DIGIT_PRESSED:
		{
			pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
			pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos+1)%MAX_DKEY_LEN;
			pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
		}
		break;
	case EVT_AUDIO_CHANGE:
		{
			if(pDSTEvent->dwSubReason == 0)
			{
				DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
				DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
			}
			else
			{
				DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
				DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
			}
		}
		break;
	case EVT_RING_ON:
		{
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
		}
		break;
    case EVT_RING_OFF:
		{
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
		}
		break;
	case EVT_DISPLAY_CLEAR:
		{
			memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);
			pDSTAnalyseInfo->ucCurLCDEndPos = 0;
		}
		break;
	case EVT_MESSAGE_CHANGE:
		{
			strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
			pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
		}
		break;
	default:
		break;
	}
	
	return;
}
//+++ end +++	added by wangfeng for sc-2513, 2009.03.11

//sc-5876
void DSTAnalyse_HarrisConsoleMsgAnalyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
	PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;
	
	switch(pDSTEvent->dwEventCode)
	{
	case EVT_FUNCTION_BUTTON_PRESSED:
		{
			if(pDSTEvent->dwSubReason == 0x80)
			{
				DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
				DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
			}
		}
		break;
	case EVT_CANCEL_BUTTON_PRESSED:
		{
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
		}
		break;
	case EVT_DIGIT_PRESSED:
		{
			pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
			pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos+1)%MAX_DKEY_LEN;
			pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
		}
		break;
	case EVT_AUDIO_CHANGE:
		{
			if(pDSTEvent->dwSubReason == 0)
			{
				DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
				DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
			}
		}
		break;
	case EVT_RING_ON:
		{
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
		}
		break;
    case EVT_RING_OFF:
		{
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
		}
		break;
	case EVT_MESSAGE_CHANGE:
		{
			strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
			pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
		}
		break;
	default:
		break;
	}
	
	return;
}
//sc-5876

//+++start+++	added by wangfeng for sc-3022, 2009.06.02
void DSTAnalyse_Avaya302_Analyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
	PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;
	switch(pDSTEvent->dwEventCode)
	{
	case EVT_FUNCTION_BUTTON_PRESSED:
		if(pDSTEvent->dwSubReason >= 1 && pDSTEvent->dwSubReason <= 6)
		{
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
			pDSTAnalyseInfo->bStateRing = FALSE;
		}
		break;
	case EVT_DIGIT_PRESSED:
		{
			pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
			pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos+1)%MAX_DKEY_LEN;
			pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
		}
		break;
	case EVT_RING_ON:
		{
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
			pDSTAnalyseInfo->bStateRing = TRUE;
		}
		break;
	case EVT_RING_OFF:
		{
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);	
			pDSTAnalyseInfo->bStateRing = FALSE;
		}
		break;
	case EVT_DISPLAY_CLEAR:
		{
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
			memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);
			pDSTAnalyseInfo->ucCurLCDEndPos = 0;
		}
		break;
	case EVT_MESSAGE_CHANGE:
		{
			strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
			pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
			if(!pDSTAnalyseInfo->bStateRing)
			{
				if(pDSTAnalyseInfo->szLCDInfo[0] == 'a' && pDSTAnalyseInfo->szLCDInfo[1] == '=')
				{
					DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
				}
			}
		}
		break;
	default:
		break;
	}
	return;
}
//+++ end +++	added by wangfeng for sc-3022, 2009.06.02

//sc-3869
void DSTAnalyse_AastraMsgAnalyse(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
	PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;
	
    switch (pDSTEvent->dwEventCode)
    {
    case EVT_DIGIT_PRESSED:
		{
			pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = (char)pDSTEvent->dwSubReason;
			pDSTAnalyseInfo->ucCurDKeyEndPos = (pDSTAnalyseInfo->ucCurDKeyEndPos + 1) % MAX_DKEY_LEN;
			pDSTAnalyseInfo->szDKeyInfo[pDSTAnalyseInfo->ucCurDKeyEndPos] = '\0';
		}
		
		break;
    case DST_OFFHOOK:
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONACTIVE);
        break;
		
	case DST_ONHOOK:
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLEDID);
        DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFACTIVE);
        break;
		
    case EVT_RING_LIGHT_ON:
		{
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONRING);
		}
		
		break;
    case EVT_RING_LIGHT_OFF:
		{
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_GETCALLINGID);
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFRING);			
		}
		
		break;
    case EVT_DISPLAY_CLEAR:
		{
			memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);
			pDSTAnalyseInfo->ucCurLCDEndPos = 0;
		}
		
		break;
    case EVT_MESSAGE_CHANGE:
		{
			strncpy(pDSTAnalyseInfo->szLCDInfo, (char*)pDSTEvent->pucBuffer, MAX_LCD_LEN);
			pDSTAnalyseInfo->ucCurLCDEndPos = strlen(pDSTAnalyseInfo->szLCDInfo);
		}
		
		break;
    default:
        break;
    }
	
    return;
}
//sc-3869

void DSTAnalyse_CreateEvent(PCH_INFO pCh, PDST_EVENT pDSTEvent)
{
    SSM_SIMPLEEVENT SimpleEvent;

    memset(&SimpleEvent, 0, sizeof(SSM_SIMPLEEVENT));
    SimpleEvent.wEventCode = E_RCV_DSTDChannel;
    SimpleEvent.nReference = pCh->nAppCh;
    SimpleEvent.dwParam = pDSTEvent->dwEventCode;
    SimpleEvent.dwSubReason = pDSTEvent->dwSubReason;
    SimpleEvent.dwXtraInfo = pDSTEvent->dwXtraInfo;
    SimpleEvent.dwDataLength = pDSTEvent->dwDataLength;

    EnterCriticalSection(&csEventFilterLock);
    EventFilterA(&SimpleEvent, pDSTEvent->pucBuffer);
    LeaveCriticalSection(&csEventFilterLock);

    return;
}

//void DSTAnalyseDecode(PBOARD_INFO pB, PFIFOMSGITEM pItem)	//masked by wangfeng for os-545, 2011.12.07
void DSTAnalyseDecode(PBOARD_INFO pB, PFIFOMSGITEM pItem, BOOL bCasLogDebug)	//added by wangfeng for os-545, 2011.12.07
{
    PCH_INFO pCh;
    UCHAR ucCmd;
    WORD wLen;
    PUCHAR pucData;

    pCh = &pB->pCh[pItem->Head.wPara];
    ucCmd = pItem->Head.ucCommand;
    wLen = pItem->Head.wDataLen;
    //pucData = pItem->Msg.ucN;		//masked by wangfeng for os-545, 2011.12.07
	//+++start+++	added by wangfeng for os-545, 2011.12.07
	if(bCasLogDebug)
	{
		pucData = pItem->Msg.DW1STR1UCN.ucN;
	}
	else
	{
		pucData = pItem->Msg.ucN;
	}
	//+++ end +++	added by wangfeng for os-545, 2011.12.07

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化
    {
        if (wLen < 1)
        {
            return;
        }

        UCHAR ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_ONLINE);
        }

        break;
     //   case 1:     //板卡与电话机的连接断开	//masked by wangfeng for DST-24B Release, 2009.06.12
		//+++start+++	added by wangfeng for DST-24B Release, 2009.06.12
		case 1:
		{
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_SIGNALERROR);
		}
		break;
		case 2:
		{
			DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_FRAMEERROR);
		}
		break;
		//+++ end +++	added by wangfeng for DST-24B Release, 2009.06.12
        case 3:     //板卡与交换机的连接断开
        {
            DSTAnalyse_CallProc(pCh, DSTCALLPROCEVT_OFFLINE);
        }

        break;
        default:
            break;
        }
		if(pCh->wPBXType == ISDN_BRI || pCh->wPBXType == ROCKWELL)	//modified by wangfeng for sc-5992, 2011.03.15
		{
			//DSTDecodeDLLDSTDecode(pCh->wDSTChNum, ucCmd, wLen, pucData);//masked by wangfeng for sc-5880 and new lcd output methord, 2011.03.07
			DSTDecodeDLLDSTDecode(pCh->wDSTChNum, ucCmd, wLen, pucData, *(pCh->pdwHwIntCnt));//added by wangfeng for sc-5880 and new lcd output methord, 2011.03.07
		}
    }

    break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息
    case SYS_DTRC_CH_DOWN_CAS:   //下行消息
    {
        //DSTDecodeDLLDSTDecode(pCh->wDSTChNum, ucCmd, wLen, pucData);//masked by wangfeng for sc-5880 and new lcd output methord, 2011.03.07
		DSTDecodeDLLDSTDecode(pCh->wDSTChNum, ucCmd, wLen, pucData, *(pCh->pdwHwIntCnt));//added by wangfeng for sc-5880 and new lcd output methord, 2011.03.07
    }

    break;

    case SYS_DTRC_CH_VOX:    //VOX消息
        //该消息不做处理
        break;

    default:
        break;
    }

    return;
}

void DSTAnalyseReturnDSTEvent(PVOID pvA3ChInfo, PDST_EVENT pDSTEvent)
{
    PCH_INFO pCh = (PCH_INFO)pvA3ChInfo;

    DSTAnalyse_CreateEvent(pCh, pDSTEvent);

    //if (((pCh->ucDSTRouterFlag&S_AL) != S_AL))	//masked by xudong for sc-6076, 2011.06.07
    if (((pCh->ucDSTRouterFlag&S_AL) != S_AL)||(!Board[pCh->nBId].bDSTChState))//added by xudong for sc-6076设置状态机开关（默认为关）2011.06.07
	{
        return;
    }

    switch (pCh->wPBXType)
    {
    case SiemensHicomHipath:
    {
        switch (pCh->ucPhoneType)
        {
        case 0:
        {
            DSTAnalyse_SiemensHicomHipathMsgAnalyse(pCh, pDSTEvent);
        }

        break;
        default:
            break;
        }
    }

    break;
    //+++start+++ added by lgj for NEC DST,2006.09.27
    case NEC:
    {
        switch (pCh->ucPhoneType)
        {
        case 0:
        case 1:
		case 3://sc-3300
        {
            DSTAnalyse_NECMsgAnalyse(pCh, pDSTEvent);
        }

        break;
        default:
            break;
        }
    }

    break;
    //+++ end +++ added by lgj for NEC DST,2006.09.27
    //+++START+++ added by hpf for Avaya 2W DST, 2006.10.14
    case AVAYA_2:
    case AVAYA_4: //added by hpf for Avaya 4W DST, 2006.10.20
    {
        switch (pCh->ucPhoneType)
        {
			//+++start+++	added by wangfeng for sc-3022, 2009.06.02
		case 1:
			DSTAnalyse_Avaya302_Analyse(pCh, pDSTEvent);
			break;
			//+++ end +++	added by wangfeng for sc-3022, 2009.06.02
		case 2:
			DSTAnalyse_Avaya2420_Analyse(pCh, pDSTEvent);
			break;
        case 7:
            DSTAnalyse_MsgAnalyse(pCh, pDSTEvent);
            break;
        case 8:
            DSTAnalyse_LampMsgAnalyse(pCh, pDSTEvent);
            break;
        case 9:
            DSTAnalyse_FunMsgAnalyse(pCh, pDSTEvent);
            break;
        default:
            DSTAnalyse_Avaya_2_MsgAnalyse(pCh, pDSTEvent);
            break;
        }

        //DSTAnalyse_Avaya_2_MsgAnalyse(pCh, pDSTEvent);
    }

    break;
    //+++ END +++ added by hpf for Avaya 2W DST, 2006.10.14
    //+++START+++ added by zyq for DST_alcatel4200/4400, 2006.08.18
    //+++START+++   added by yjl for SC-107, 2008.01.21
    case ALCATEL:
    {
        switch (pCh->ucPhoneType)
        {
        case 0:
        case 2:
        {
            DSTAnalyse_MsgAnalyse(pCh, pDSTEvent);
        }

        break;
        //+++start+++ added by yjl for SC-1123,2008.06.12
        case 5:
        {
            DSTAnalyse_AlcatelMsgAnalyse_4019(pCh, pDSTEvent);
        }

        break;
        //+++ end +++ added by yjl for SC-1123,2008.06.12
        case 7:
        {
            DSTAnalyse_LampMsgAnalyse(pCh, pDSTEvent);
        }

        break;

        case 8:
        {
            DSTAnalyse_FunMsgAnalyse(pCh, pDSTEvent);
        }

        break;
        default:
            break;
        }
    }

    break;
    //+++ END +++   added by yjl for SC-107, 2008.01.21
    //+++ END +++ added by zyq for DST_alcatel4200/4400, 2006.08.18
    //+++START+++ added by yjl for Nortel Meridian1 DST, 2006.10.20
    case MERIDIAN:
    {
        switch (pCh->ucPhoneType)
        {
        case 0:
        case 2:
        {
            DSTAnalyse_NortelMerdian1MsgAnalyse(pCh, pDSTEvent);
        }
	        break;
		case 3:
			DSTAnalyse_NortelMerdian1Analyse(pCh, pDSTEvent);
			break;
        case 9:
            DSTAnalyse_FunMsgAnalyse(pCh, pDSTEvent);
            break;
        default:
            break;
        }
    }

    break;
    //+++ END +++ added by yjl for Nortel Meridian1 DST, 2006.10.20
    //+++START+++ added by yjl for NortelNorstar, 2007.01.22
    case NORSTAR:
    {
        switch (pCh->ucPhoneType)
        {
        case 0:
		{
			DSTAnalyse_NortelNorstarMsgAnalyse(pCh, pDSTEvent);
		}
		break;
        case 1:
        {
            DSTAnalyse_NortelNorstarAnalyse(pCh, pDSTEvent);
        }

        break;
        default:
            break;
        }
    }

    break;
    //+++ END +++ added by yjl for NortelNorstar, 2007.01.22
    //+++START+++   added by yjl for SC-115, 2008.01.21
    case PANASONIC:
    {
        switch (pCh->ucPhoneType)
        {
        case 0:
        {
            DSTAnalyse_PANASONIC_KX_MsgAnalyse(pCh, pDSTEvent);
        }

        break;
        case 8:
        {
            DSTAnalyse_PANASONIC_KX_FunMsgAnalyse(pCh, pDSTEvent);
        }

        break;
        default:
            break;
        }
    }

    break;
    //+++ END +++   added by yjl for SC-115, 2008.01.21
    //+++START+++ added by hpf for Samsung DCS-828 DST, 2006.11.27
    case SAMSUNG_DCS_828:
    {
        DSTAnalyse_SAMSUNG_DCS_828_MsgAnalyse(pCh, pDSTEvent);
    }

    break;
    //+++ END +++ added by hpf for Samsung DCS-828 DST, 2006.11.27
    //+++START+++ added by zyq for DST_Ericsson_ELU25,2006.9.18
    case ERICSSON:
    {
        switch (pCh->ucPhoneType)
        {
        case 0:
        case 1:   //4222  //modified by zyq for DST_Ericsson_ELU25,2007.1.31
        {
            DSTAnalyse_Ericsson_ELU25MsgAnalyse(pCh, pDSTEvent);
        }

        break;
        default:
            break;
        }
    }

    break;
    //+++ END +++ added by zyq for DST_Ericsson_ELU25,2006.9.18
    //+++start+++ added by lgj for telkom, 2007.05.11
    case TELKOM:
        DSTAnalyse_TelKomMsgAnalyse(pCh, pDSTEvent);
        break;
        //+++ end +++ added by lgj for telkom, 2007.05.11
        //+++start+++ added by lgj for Mitel, 2007.07.10
    case MITEL:

        if (pCh->ucPhoneType == 1)
        {
            DSTAnalyse_AC_MITELMsgAnalyse(pCh, pDSTEvent);
        }
        else
        {
            DSTAnalyse_MITELMsgAnalyse(pCh, pDSTEvent);
        }

        break;

        //+++ end +++ added by lgj for Mitel, 2007.07.10
        //+++start+++ added by lgj for ToShiBa,2007.12.04
    case TOSHIBACTX:
        DSTAnalyse_ToShiBaMsgAnalyse(pCh, pDSTEvent);
        break;
        //+++ end +++ added by lgj for ToShiBa,2007.12.04
	case PHILIPS_2:
	case PHILIPS_4:
	case ISDN_BRI:	//sc-4128
		DSTAnalyse_PhilipsMsgAnalyse(pCh, pDSTEvent);
		break;
	//+++start+++	added by wangfeng for sc-2513, 2009.03.11
	case HARRIS:
	case HARRIS2B:	//added by wangfeng for sc-4763,
		DSTAnalyse_HarrisMsgAnalyse(pCh, pDSTEvent);
		break;
	//+++ end +++	added by wangfeng for sc-2513, 2009.03.11
		//SC-5876
	case HARRIS_CONSOLE:
		DSTAnalyse_HarrisConsoleMsgAnalyse(pCh, pDSTEvent);
		break;
		//SC-5876
		//+++start+++	added by wangfeng for sc-3752, 2009.10.30
	case TADICOM:
		DSTAnalyse_MsgAnalyse(pCh, pDSTEvent);
		break;
		//+++ end +++	added by wangfeng for sc-3752, 2009.10.30
		//sc-3869
	case AASTRA:
		DSTAnalyse_AastraMsgAnalyse(pCh, pDSTEvent);
		break;
		//sc-3869
	case IAP:
	case STAREX:
		DSTAnalyse_MsgAnalyse(pCh, pDSTEvent);
		break;
		//+++start+++	added by wangfeng for sc-5992, 2011.03.15
	case ROCKWELL:
		DSTAnalyse_MsgAnalyse(pCh, pDSTEvent);
		break;
		//+++ end +++	added by wangfeng for sc-5992, 2011.03.15
    default:
        break;
    }

    return;
}

int DSTAnalyseGetLCDStr(PCH_INFO pCh, LPSTR pszLCDStr)
{
    strcpy(pszLCDStr, pCh->DSTAnalyseInfo.szLCDInfo);

    return pCh->DSTAnalyseInfo.ucCurLCDEndPos;
}

char* DSTAnalyseGetLCDStrA(PCH_INFO pCh)
{
    return pCh->DSTAnalyseInfo.szLCDInfo;
}

int DSTAnalyseGetDKeyStr(PCH_INFO pCh, LPSTR pszDKeyStr)
{
    strcpy(pszDKeyStr, pCh->DSTAnalyseInfo.szDKeyInfo);

    return pCh->DSTAnalyseInfo.ucCurDKeyEndPos;
}

void DSTAnalyseClearDKeyStr(PCH_INFO pCh)
{
    PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;

    memset(pDSTAnalyseInfo->szDKeyInfo, 0, sizeof(char) * MAX_DKEY_LEN); //清空拨号键缓冲
    pDSTAnalyseInfo->ucCurDKeyEndPos = 0;

    return;
}

//+++start+++ added by lgj for 24DST Release, 2007.01.15
void DSTAnalyseClearLCDStr(PCH_INFO pCh)
{
    PDSTANALYSE_INFO pDSTAnalyseInfo = &pCh->DSTAnalyseInfo;

    memset(pDSTAnalyseInfo->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);
    pDSTAnalyseInfo->ucCurLCDEndPos = 0;

    return;
}

//+++ end +++ added by lgj for 24DST Release, 2007.01.15

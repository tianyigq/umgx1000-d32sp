//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：Conf.cpp
//摘    要：会议功能实现
//


#include "platform/compat.h"

#if defined(OS_MSWIN)
#include <windows.h>
// #define dprintf(fmt, arg...)
#endif

#define _CONF_CPP

#include "shssm.h"
#include "hwdll.h"
#include "conf.h"
#include "stbusfunc.h"


PCNF_MMBR ConfFindMinEnergyCh(PCNF_GRP pGrp, PCNF_MMBR pMmbr);
void ConfSilenceDynamicCh(PCNF_GRP pGrp, PCNF_MMBR pMmbr);
BOOL ConfActiveDynamicCh(PCNF_GRP pGrp, PCNF_MMBR pMmbr);


void ShowDebug(LPSTR lpStr);


//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@ CONFERENCE OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@


BOOL ReadConfConfig(LPSTR lpFile)
{
    char szErrReason[100];

    LPCTSTR lpSec = "SystemConfig";

#ifdef OS_MSWIN
    wsprintf(szSsmErrMsg, "Initialization failed: errors found in the configuration file: \n\n%s\n[%s]\n", lpFile, lpSec);
#elif defined(OS_UNIX)
    wsprintf(szSsmErrMsg, "ShCti driver's startup failed: "
             "Config-file error:\n\n%s\n[%s]\n", lpFile, lpSec);
#endif

    Conf.wMaxConfGroup   = (WORD) GetPrivateProfileInt(lpSec, "ConfMaxGroup", 64, lpFile);
    Conf.wMaxMember      = (WORD) GetPrivateProfileInt(lpSec, "ConfDefaultMaxGroupMember", 64, lpFile);

	Conf.bWhetherHavePowerWhenQuiet =(BOOL)GetPrivateProfileInt(lpSec, "QuitDynKeepingInConf", 0, lpFile);

    //added by xxh for 电话会议最大listener, 2003.6.24
    Conf.wMaxListener = (WORD)GetPrivateProfileInt(lpSec, "ConfMaxListener", 480, lpFile);

    Conf.wMaxSpeaker     = (WORD) GetPrivateProfileInt(lpSec, "ConfDefaultMaxGroupSpeaker", 64, lpFile);

    if (Conf.wMaxSpeaker > MAX_CONF_SPEAKER)
    {
        wErrorCode = C_ERROR_INIT_FAILURE;

        wsprintf(szErrReason,
                 "\"ConfDefaultMaxGroupSpeaker=%d\"  "
                 "parameter is out of range! valid range: 1-%d",
                 Conf.wMaxSpeaker,
                 MAX_CONF_SPEAKER);
        strcat(szSsmErrMsg, szErrReason);
        return FALSE;
    }

    Conf.wMaxSpeaking    = (WORD) GetPrivateProfileInt(lpSec, "ConfDefaultMaxGroupSpeaking", 3, lpFile);

    if (Conf.wMaxSpeaking > MAX_SPEAKING)
    {
        Conf.wMaxSpeaking = MAX_SPEAKING;
    }

    Conf.dwMaxSilenceTime = (WORD) GetPrivateProfileInt(lpSec, "ConfDefaultMaxSilenceTime", 5, lpFile);

    Conf.dwMaxSilenceTime = Conf.dwMaxSilenceTime * (1000 / (WORD)Cfg.nSysIntTime);

    Conf.wScheduleMode = (BOOL) GetPrivateProfileInt(lpSec, "ConfJoinedbyEnergy", 2, lpFile);

    // Added by xxb,for 播放背景音优先级可配置,2003.02,09
    Conf.nBackgroundVoicePriority = GetPrivateProfileInt(lpSec, "BackgroundVoicePriority", 2, lpFile);

    if (Conf.nBackgroundVoicePriority > 4 || Conf.nBackgroundVoicePriority < 1)
    {
        Conf.nBackgroundVoicePriority = 2;
    }

    szSsmErrMsg[0] = '\0';

    return TRUE;
}

#define NEW_CONF (0)
//NOTE:
// 1. This function must be executed every Cfg.nSysIntTime ms
#if NEW_CONF
void ConfScheduler()
{
    PCNF_MMBR pCurMmbr, pMinMmbr;
    WORD i, j, k;
    PCNF_GRP pGrp;

    if (!Conf.bEnConfScheduler) return;

    if (Conf.wScheduleMode != 2)
    {
        EnterCriticalSection(&Conf.csConfLock);

        for (i = 0; i < Conf.wTotalConfGroup; i++)
        {
            pGrp = &Conf.pGrp[Conf.pnGrpId[i]];

            if (!pGrp->bEnConfGrpScheduler) continue;

            for (j = 0; j < pGrp->wTotalMember; j++)
            {
                pCurMmbr = &pGrp->pCnfMmbr[pGrp->pnMmbrId[j]];

                if (pCurMmbr->wJoinMode != SPEAKER_DYNAMIC) continue;

                //count speaking channel's silence-time
                if (pCurMmbr->pCh->BargeInOp.bFiltedBargeIn) pCurMmbr->dwSilenceTime = 0L;
                else                                        pCurMmbr->dwSilenceTime ++;

                //Silence a channel when it's no longer speaking for some time
                if (pCurMmbr->bIsSpeaking && pCurMmbr->dwSilenceTime > pGrp->dwMaxSilenceTime)
                {
                    ConfSilenceDynamicCh(pGrp, pCurMmbr);
                }

                if (!pCurMmbr->bIsSpeaking && pCurMmbr->pCh->BargeInOp.bFiltedBargeIn)
                {
                    if (pGrp->wTotalSpeaking < pGrp->wMaxSpeaking)
                    {
                        ConfActiveDynamicCh(pGrp, pCurMmbr);
                    }
                    else
                    {
                        if (Conf.wScheduleMode == 1)
                        {
                            pMinMmbr = ConfFindMinEnergyCh(pGrp, pCurMmbr);

                            ConfSilenceDynamicCh(pGrp, pMinMmbr);
                            ConfActiveDynamicCh(pGrp, pCurMmbr);
                        }
                    }
                }
            }//end of for(j=0; j<pGrp->wTotalMember; j++)
        }//end of for(i=0; i<Conf.wTotalConfGroup; i++)

        LeaveCriticalSection(&Conf.csConfLock);
    }
    else
    {
        EnterCriticalSection(&Conf.csConfLock);

        for (i = 0; i < Conf.wTotalConfGroup; i++)
        {
            pGrp = &Conf.pGrp[Conf.pnGrpId[i]];

            int t;
            int  nSpeakDynamicNo = pGrp->wMaxSpeaking - pGrp->wTotalSpeakAlways;

            if ((!pGrp->bEnConfGrpScheduler)
                    || (pGrp->wTotalSpeakDynamic <= 0)
                    || (nSpeakDynamicNo <= 0))
                continue;

            DWORD dwMaxEnergy[MAX_SPEAKING] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

            DWORD dwTempEnergy ;

            int  nActualSpeak = 0;

            int  nNewSpeakerNo = 0;

            SPEAKINGCH NewSpeaking[MAX_SPEAKING];

            for (k = 0; k < MAX_SPEAKING ; k++) //初始化
            {
                NewSpeaking[k].pMmbr = NULL;
                NewSpeaking[k].wAttrib = A_INIT;
            }

            for (k = 0, nActualSpeak = 0; k < pGrp->wTotalMember; k++) //找出需要发言的通道数
            {
                pCurMmbr = &pGrp->pCnfMmbr[pGrp->pnMmbrId[k]];
                pCurMmbr->ucAttrib = A_INIT;

                if ((pCurMmbr->wJoinMode == SPEAKER_DYNAMIC)
                        && (pCurMmbr->pCh->BargeInOp.bFiltedBargeIn))
                {
                    pCurMmbr->ucAttrib = A_HAS_VOICE;
                    nActualSpeak++;

                    dwTempEnergy = pCurMmbr->pCh->BargeInOp.dwCurrentEngy;

                    for (j = 0; j < nSpeakDynamicNo; j++) //找出能量最大的的前nActualSpeak个通道
                    {
                        if (dwTempEnergy >= dwMaxEnergy[j])
                        {
                            for (t = nSpeakDynamicNo - 1; t > j; t--)
                            {
                                dwMaxEnergy[t] = dwMaxEnergy[t-1];
                                NewSpeaking[t].pMmbr =  NewSpeaking[t-1].pMmbr;
                            }

                            dwMaxEnergy[j] = dwTempEnergy;

                            NewSpeaking[j].pMmbr = pCurMmbr;
                            break;
                        }
                    }
                }
            }// end for.

            if (nActualSpeak > nSpeakDynamicNo)
                nActualSpeak = nSpeakDynamicNo;

#ifdef DebugConf
            OutputDebugString("======Begin Confscheduler=====\n");

            char sz[300];

            for (k = 0; k < nSpeakDynamicNo; k++)
            {
                wsprintf(sz, "ConfScheduler: Max Energy, NewSpeaking[%d].pMmbrk=0x%x \n",
                         k, NewSpeaking[k].pMmbr);
                //, NewSpeaking[k].pMmbr->pCh->nAppCh);
                OutputDebugString(sz);
            }

            wsprintf(sz, "ConfScheduler : nActual %d, nSpeakDynamicNo %d = pGrp->wMaxSpeaking %d - pGrp->wTotalSpeakAlways %d ;pGrp->wOldSpeakDynamicNo %d",

                     nActualSpeak, nSpeakDynamicNo, pGrp->wMaxSpeaking , pGrp->wTotalSpeakAlways, pGrp->wOldSpeakDynamicNo);
            OutputDebugString(sz);
#endif

            for (k = 0; k < pGrp->wOldSpeakDynamicNo; k++)
                pGrp->OldSpeaking[k].wAttrib = A_INIT;

            for (k = 0; k < nActualSpeak; k++) //该循环用于找出本次需要发言的通道,以及需要保留发言的通道
            {
                PCNF_MMBR pWantToSpeakCh;
                pWantToSpeakCh = NewSpeaking[k].pMmbr;

                for (j = 0; j < pGrp->wOldSpeakDynamicNo; j++)
                {
                    if (pGrp->OldSpeaking[j].pMmbr == pWantToSpeakCh)
                    {
                        pGrp->OldSpeaking[j].wAttrib = A_HOLD_SPEAK;
                        break;
                    }
                }

                if (j == pGrp->wOldSpeakDynamicNo) //没找到
                {
                    NewSpeaking[k].wAttrib = A_WAIT_FOR_SPEAK;
                    nNewSpeakerNo++;
                }
            }

#ifdef DebugConf
            for (k = 0; k < nSpeakDynamicNo; k++)
            {
                wsprintf(sz, "ConfScheduler: After compare, NewSpeaking[%d].pMmbrk=0x%x, attrib %d\n",
                         k, NewSpeaking[k].pMmbr, NewSpeaking[k].wAttrib);
                //, NewSpeaking[k].pMmbr->pCh->nAppCh);
                OutputDebugString(sz);
            }

            for (k = 0; k < pGrp->wOldSpeakDynamicNo; k++)
            {
                wsprintf(sz, "ConfScheduler: After cmp, pGrp->OldSpeaking[%d].pMmbrk=0x%x, attrib %d \n",
                         k, pGrp->OldSpeaking[k].pMmbr, pGrp->OldSpeaking[k].wAttrib);
                //, pGrp->OldSpeaking[k].pMmbr->pCh->nAppCh);
                OutputDebugString(sz);
            }

#endif

            int nKickOffNo = nNewSpeakerNo - (nSpeakDynamicNo - pGrp->wOldSpeakDynamicNo);

            if (nKickOffNo > 0)
            {
                for (k = 0; k < pGrp->wOldSpeakDynamicNo; k++) //将要踢的人踢掉
                {
                    if (pGrp->OldSpeaking[k].wAttrib != A_HOLD_SPEAK)
                    {
                        if ((pGrp->OldSpeaking[k].pMmbr != NULL) //第一次不用踢
                                && (pGrp->OldSpeaking[k].pMmbr->pCh != NULL))  //已退出不的踢
                        {
#ifdef DebugConf
                            char sz[300];
                            wsprintf(sz, "ConfSheduler: ConfSilenceDynamicCh pGrp->OldSpeaking[%d].pMmbr 0x%x, ch %d\n",
                                     k, pGrp->OldSpeaking[k].pMmbr, pGrp->OldSpeaking[k].pMmbr->pCh->nAppCh);
                            OutputDebugString(sz);
#endif
                            ConfSilenceDynamicCh(pGrp, pGrp->OldSpeaking[k].pMmbr);

                            nKickOffNo--;

                            pGrp->OldSpeaking[k].pMmbr = NULL;

                            if (nKickOffNo <= 0)
                                break;
                        }
                    }
                }
            }

            for (k = 0; k < nActualSpeak; k++) //找一个要发言的加入混音器
            {
                if (NewSpeaking[k].wAttrib == A_WAIT_FOR_SPEAK)
                {
                    PCNF_MMBR pWantToSpeak = NewSpeaking[k].pMmbr;
#ifdef DebugConf
                    char sz[300];
                    wsprintf(sz, "ConfSheduler: ConfActiveDynamicCh pGrp->OldSpeaking[%d].pMmbr = 0x%x , nAppch %d \n",
                             j, pWantToSpeak, pWantToSpeak->pCh->nAppCh);
                    OutputDebugString(sz);
#endif

                    if (!ConfActiveDynamicCh(pGrp, pWantToSpeak))
                        NewSpeaking[k].wAttrib = A_INIT;


                }
            }


            //更新记录信息
            SPEAKINGCH TempSpeaking[MAX_SPEAKING];

            int   index = 0;

            for (k = 0; k < pGrp->wOldSpeakDynamicNo; k++)
            {
                if (pGrp->OldSpeaking[k].pMmbr != NULL)
                    TempSpeaking[index++].pMmbr = pGrp->OldSpeaking[k].pMmbr;
            }

            for (k = 0; k < MAX_SPEAKING; k++)
            {
                if (index >= MAX_SPEAKING)  break;

                if (NewSpeaking[k].wAttrib == A_WAIT_FOR_SPEAK)
                    TempSpeaking[index++].pMmbr = NewSpeaking[k].pMmbr;
            }

            for (k = 0; k < index; k++)
                pGrp->OldSpeaking[k].pMmbr = TempSpeaking[k].pMmbr ;

            for (k = index; k < MAX_SPEAKING; k++)
            {
                pGrp->OldSpeaking[k].pMmbr = NULL;
                pGrp->OldSpeaking[k].wAttrib = A_INIT;
            }

            pGrp->wOldSpeakDynamicNo = index;

#ifdef DebugConf
            char sz[300];
            wsprintf(sz, "ConfShceduler: pGrp->wOldSpeakDynamicNo %d\n", pGrp->wOldSpeakDynamicNo);
            OutputDebugString("------end confscheduler-------\n");
#endif
        }//end of for(i=0; i<Conf.wTotalConfGroup; i++)

        LeaveCriticalSection(&Conf.csConfLock);
    }
}

#else
void ConfScheduler()
{
    PCNF_MMBR pCurMmbr;
    WORD i, j, k;
    int t;
    PCNF_GRP pGrp ;

    LTM_LINKINFO qS_Q[MAX_SPEAKING];
    LTM_LINKINFO qS_QRet[MAX_SPEAKING];
    int  nK_Q, nK_Q0;

    int nPriorityIndex;

    DWORD dwMaxEnergy[MAX_SPEAKING];
    DWORD dwTempEnergy;
    int  nActualSpeak;
    int  nNewSpeakerNo;
    SPEAKINGCH NewSpeaking[MAX_SPEAKING];
    int nSpeakDynamicNo;

    if (!Conf.bEnConfScheduler) return;

    EnterCriticalSection(&Conf.csConfLock);

    for (i = 0; i < Conf.wTotalConfGroup; i++)
    {
        nK_Q = 0;
        pGrp = &Conf.pGrp[Conf.pnGrpId[i]];

        if (!pGrp->bEnConfGrpScheduler) continue;

        pGrp->wTotalSpeaking = 0;

        for (j = 0; j < pGrp->wTotalMember; j++)
        {
            pCurMmbr = &pGrp->pCnfMmbr[pGrp->pnMmbrId[j]];

            //count speaking channel's silence-time

            if (pCurMmbr->pCh->BargeInOp.bFiltedBargeIn) pCurMmbr->dwSilenceTime = 0L;
            else                                        pCurMmbr->dwSilenceTime++;

            if (pCurMmbr->bIsSpeaking) pCurMmbr->bIsSpeaking = FALSE;
        }

        for (nPriorityIndex = 0; nPriorityIndex < BG_VOICE_PRIORITY; nPriorityIndex++)
        {
            //if (SPEAKER_DYNAMIC == pGrp->nBGVoicePriorityTable[nPriorityIndex]) //masked by xxh for 动态只发言, 2007.10.19
            if ((SPEAKER_DYNAMIC == pGrp->nBGVoicePriorityTable[nPriorityIndex])
                    || (SPEAKER_DYNAMIC_NO_LISTEN  == pGrp->nBGVoicePriorityTable[nPriorityIndex])) //added by xxh for 动态只发言, 2007.10.19
            {
                nActualSpeak = 0;
                nNewSpeakerNo = 0;
                nSpeakDynamicNo = pGrp->wMaxSpeaking - nK_Q;

                for (k = 0; k < MAX_SPEAKING ; k++) //初始化
                {
                    dwMaxEnergy[k] = 0;
                    NewSpeaking[k].pMmbr = NULL;
                    NewSpeaking[k].wAttrib = A_INIT;
                }

                for (k = 0; k < pGrp->wTotalMember; k++) //找出需要发言的通道数
                {
                    pCurMmbr = &pGrp->pCnfMmbr[pGrp->pnMmbrId[k]];
                    pCurMmbr->ucAttrib = A_INIT;

                    //+++start+++ masked by xxh for 动态只发言, 2007.10.19
                    //if((pCurMmbr->wJoinMode == SPEAKER_DYNAMIC)
                    // && (pCurMmbr->pCh->BargeInOp.bFiltedBargeIn))
                    //+++end+++  masked by xxh for 动态只发言, 2007.10.19
                    //+++start+++ added by xxh for 动态只发言, 2007.10.19

                    if (((pCurMmbr->wJoinMode == SPEAKER_DYNAMIC && SPEAKER_DYNAMIC == pGrp->nBGVoicePriorityTable[nPriorityIndex])
                            || (pCurMmbr->wJoinMode == SPEAKER_DYNAMIC_NO_LISTEN && SPEAKER_DYNAMIC_NO_LISTEN  == pGrp->nBGVoicePriorityTable[nPriorityIndex]))
                            && (pCurMmbr->pCh->BargeInOp.bFiltedBargeIn))
                        //+++end+++  added by xxh for 动态只发言, 2007.10.19
                    {
                        pCurMmbr->ucAttrib = A_HAS_VOICE;
                        nActualSpeak++;

                        dwTempEnergy = pCurMmbr->pCh->BargeInOp.dwCurrentEngy;

                        for (j = 0; j < nSpeakDynamicNo; j++) //找出能量最大的的前nActualSpeak个通道
                        {
                            if (dwTempEnergy >= dwMaxEnergy[j])
                            {
                                for (t = nSpeakDynamicNo - 1; t > j; t--)
                                {
                                    dwMaxEnergy[t] = dwMaxEnergy[t-1];
                                    NewSpeaking[t].pMmbr =  NewSpeaking[t-1].pMmbr;
                                }

                                dwMaxEnergy[j] = dwTempEnergy;

                                NewSpeaking[j].pMmbr = pCurMmbr;
                                break;
                            }
                        }
                    }
                }

                if (nSpeakDynamicNo > nActualSpeak) nSpeakDynamicNo = nActualSpeak;

                for (j = 0; j < nSpeakDynamicNo; j++)
                {
                    pCurMmbr = NewSpeaking[j].pMmbr;

                    if (pCurMmbr->pCh->nBoardModel == SSM_SHT_8A_PCI
                            || pCurMmbr->pCh->nBoardModel == SSM_SHT_8B_PCI
							|| pCurMmbr->pCh->nBoardModel == SSM_SHF_4D_PCI)
                        qS_Q[nK_Q].nPubTs = pCurMmbr->pCh->nBCh;
                    else qS_Q[nK_Q].nPubTs = pCurMmbr->pCh->BusOp.nToBusCh;

                    qS_Q[nK_Q].nMixerVol = pCurMmbr->pCh->BusOp.nSpeakerVlm;

                    if (qS_Q[nK_Q].nMixerVol < -7 || qS_Q[nK_Q].nMixerVol > 6)
                    {
#ifdef _DEBUG
                        DbgPrint("fatal error@ConfScheduler() qS_Q[nK_Q].nMixerVol=%d", qS_Q[nK_Q].nMixerVol);
#endif
                    }

                    nK_Q++;
                }
            }

            //+++BEGIN+++ added by xxb,for 会议加入模式4修改,2004.11.04
            else if (SPEAKER_ALWAYS_DYNAMIC == pGrp->nBGVoicePriorityTable[nPriorityIndex])
            {
                nActualSpeak = 0;
                nNewSpeakerNo = 0;
                nSpeakDynamicNo = pGrp->wMaxSpeaking - nK_Q;

                for (k = 0; k < MAX_SPEAKING ; k++) //初始化
                {
                    dwMaxEnergy[k] = 0;
                    NewSpeaking[k].pMmbr = NULL;
                    NewSpeaking[k].wAttrib = A_INIT;
                }

                for (k = 0; k < pGrp->wTotalMember; k++) //找出需要发言的通道数
                {
                    pCurMmbr = &pGrp->pCnfMmbr[pGrp->pnMmbrId[k]];
                    pCurMmbr->ucAttrib = A_INIT;

                    if ((pCurMmbr->wJoinMode == SPEAKER_ALWAYS_DYNAMIC))
                    {
                        pCurMmbr->ucAttrib = A_HAS_VOICE;
                        nActualSpeak++;

                        dwTempEnergy = pCurMmbr->pCh->BargeInOp.dwCurrentEngy;

                        for (j = 0; j < nSpeakDynamicNo; j++) //找出能量最大的的前nActualSpeak个通道
                        {
                            if (dwTempEnergy >= dwMaxEnergy[j])
                            {
                                for (t = nSpeakDynamicNo - 1; t > j; t--)
                                {
                                    dwMaxEnergy[t] = dwMaxEnergy[t-1];
                                    NewSpeaking[t].pMmbr =  NewSpeaking[t-1].pMmbr;
                                }

                                dwMaxEnergy[j] = dwTempEnergy;

                                NewSpeaking[j].pMmbr = pCurMmbr;
                                break;
                            }
                        }
                    }
                }

                if (nSpeakDynamicNo > nActualSpeak) nSpeakDynamicNo = nActualSpeak;

                for (j = 0; j < nSpeakDynamicNo; j++)
                {
                    pCurMmbr = NewSpeaking[j].pMmbr;

                    if (pCurMmbr->pCh->nBoardModel == SSM_SHT_8A_PCI
                            || pCurMmbr->pCh->nBoardModel == SSM_SHT_8B_PCI
							|| pCurMmbr->pCh->nBoardModel == SSM_SHF_4D_PCI)
                        qS_Q[nK_Q].nPubTs = pCurMmbr->pCh->nBCh;
                    else qS_Q[nK_Q].nPubTs = pCurMmbr->pCh->BusOp.nToBusCh;

                    qS_Q[nK_Q].nMixerVol = pCurMmbr->pCh->BusOp.nSpeakerVlm;

                    if (qS_Q[nK_Q].nMixerVol < -7 || qS_Q[nK_Q].nMixerVol > 6)
                    {
#ifdef _DEBUG
                        DbgPrint("fatal error@ConfScheduler() qS_Q[nK_Q].nMixerVol=%d", qS_Q[nK_Q].nMixerVol);
#endif
                    }

                    nK_Q++;
                }
            }//+++END+++ added by xxb,for 会议加入模式4修改,2004.11.04
            else
            {
                for (j = 0; j < pGrp->wTotalMember; j++)
                {
                    pCurMmbr = &pGrp->pCnfMmbr[pGrp->pnMmbrId[j]];

                    if (pCurMmbr->wJoinMode != pGrp->nBGVoicePriorityTable[nPriorityIndex]) continue;

                    if (pCurMmbr->pCh->nBoardModel == SSM_SHT_8A_PCI
                            || pCurMmbr->pCh->nBoardModel == SSM_SHT_8B_PCI
							|| pCurMmbr->pCh->nBoardModel == SSM_SHF_4D_PCI)
                        qS_Q[nK_Q].nPubTs = pCurMmbr->pCh->nBCh;
                    else qS_Q[nK_Q].nPubTs = pCurMmbr->pCh->BusOp.nToBusCh;

                    qS_Q[nK_Q].nMixerVol = pCurMmbr->pCh->BusOp.nSpeakerVlm;

                    if (qS_Q[nK_Q].nMixerVol < -7 || qS_Q[nK_Q].nMixerVol > 6)
                    {
#ifdef _DEBUG
                        DbgPrint("fatal error@ConfScheduler() qS_Q[nK_Q].nMixerVol=%d", qS_Q[nK_Q].nMixerVol);
#endif
                    }

                    if (++nK_Q >= pGrp->wMaxSpeaking) break;
                }
            }

            if (nK_Q >= pGrp->wMaxSpeaking) break;
        }

        if (nK_Q)
        {
            for (j = 0; j < pGrp->nTotalLtm; j++)
            {
                if ((nK_Q0 = LTM_Connect(pGrp->pCnfLTM[j].nBoardId, pGrp->pCnfLTM[j].nBLtm,
                                         Conf.pnGrpId[i], nK_Q, qS_Q, qS_QRet,FALSE,Conf.bWhetherHavePowerWhenQuiet)) > 0)
                {
                    for (t = 0; t < pGrp->wTotalMember; t++)
                    {
                        pCurMmbr = &pGrp->pCnfMmbr[pGrp->pnMmbrId[t]];

                        if (pCurMmbr->wJoinMode == LISTENER) continue;

                        for (k = 0; k < nK_Q0; k++)
                        {
                            if (pCurMmbr->pCh->nBoardModel == SSM_SHT_8A_PCI
                                    || pCurMmbr->pCh->nBoardModel == SSM_SHT_8B_PCI
									|| pCurMmbr->pCh->nBoardModel == SSM_SHF_4D_PCI)
                            {
                                if (pCurMmbr->pCh->nBCh == qS_Q[k].nPubTs) //added by sh for SsmGetConfChInfo bug, 2007.6.12
                                    // if(pCurMmbr->pCh->nBCh == qS_QRet[k].nPubTs) //masked by sh for SsmGetConfChInfo bug, 2007.6.12
                                {
                                    pCurMmbr->bIsSpeaking = TRUE;
                                }
                            }
                            else
                            {
                                if (pCurMmbr->pCh->BusOp.nToBusCh == qS_Q[k].nPubTs)  //added by sh for SsmGetConfChInfo bug, 2007.6.12
                                    // if(pCurMmbr->pCh->BusOp.nToBusCh == qS_QRet[k].nPubTs)  //masked by sh for SsmGetConfChInfo bug, 2007.6.12
                                {
                                    pCurMmbr->bIsSpeaking = TRUE;
                                }
                            }
                        }
                    }
                }//end if(nK_Q0 > 0)
            }//end for
        }
		//+++START+++added by gaoliang for SC-4291 需要修改会议中动态发言模式的工作状态2010/03/0
		else if(Conf.bWhetherHavePowerWhenQuiet==1)
		{
            for (j = 0; j < pGrp->nTotalLtm; j++)
            {
               LTM_Connect(pGrp->pCnfLTM[j].nBoardId, pGrp->pCnfLTM[j].nBLtm,
                                         Conf.pnGrpId[i], nK_Q, qS_Q, qS_QRet,TRUE,1);
			}

		}
		//+++END+++added by gaoliang for SC-4291 需要修改会议中动态发言模式的工作状态2010/03/01

        for (t = 0; t < pGrp->wTotalMember; t++)
        {
            pCurMmbr = &pGrp->pCnfMmbr[pGrp->pnMmbrId[t]];

            if (pCurMmbr->bIsSpeaking) pGrp->wTotalSpeaking++;
        }
    }

    LeaveCriticalSection(&Conf.csConfLock);
}

#endif

BOOL QueryOpConf(PCH_INFO pCh)
{
    if (!pCh->ConfOp.bEnOpConf)
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported on specified channel!");
        return FALSE;
    }

    return TRUE;
}

void InitOpConf(int nBId)
{
    PCONF_OP p;

    for (int ch = 0; ch < Board[nBId].nMaxBoardCh; ch++)
    {
        p = &Board[nBId].pCh[ch].ConfOp;

        p->bEnOpConf = HwQueryOp(nBId, ch, HW_QUERY_OpConf);
        p->nGrpId = -1;
        p->nMemberId = -1;
    }
}

BOOL InitConf(void)
{
    Conf.pGrp = (PCNF_GRP) GlobalAlloc(GMEM_FIXED | GMEM_ZEROINIT, sizeof(CNF_GRP) * Conf.wMaxConfGroup);

    if (Conf.pGrp == NULL)
    {
        wErrorCode = C_ERROR_MEMORY_FAILURE;
        wsprintf(szSsmErrMsg, "Allocating memory for conference group failed! MaxConfGroup=%u", Conf.wMaxConfGroup);
        return FALSE;
    }

    Conf.pnGrpId = (int*) GlobalAlloc(GMEM_FIXED, sizeof(int) * Conf.wMaxConfGroup);

    if (Conf.pnGrpId == NULL)
    {
        Conf.pGrp = (PCNF_GRP) GlobalFree((HGLOBAL) Conf.pGrp);
        wErrorCode = C_ERROR_MEMORY_FAILURE;
        wsprintf(szSsmErrMsg, "Allocating memory for conference group ID failed! MaxConfGroup=%u", Conf.wMaxConfGroup);
        return FALSE;
    }

    for (WORD i = 0; i < Conf.wMaxConfGroup; i++)
    {
        Conf.pGrp[i].pCnfMmbr = NULL;
        Conf.pGrp[i].pnMmbrId = NULL;
        Conf.pGrp[i].bEnConfGrpScheduler = FALSE;
        //Maskeed by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
        //InitializeCriticalSection(&Conf.pGrp[i].csGrpLock); //masked by wangjiang for 电话会议调度策略2 2003.5.6
        Conf.pnGrpId[i] = -1;
    }

    Conf.wTotalConfGroup = 0;

    InitializeCriticalSection(&Conf.csConfLock);

    Conf.bEnConfScheduler = TRUE;

    //InitializeCriticalSection(&Conf.csConfLock);

    return TRUE;
}


void CloseConf(void)
{
    WORD i;

    for (i = 0; i < Conf.wTotalConfGroup; i++)
    {
        //DeleteCriticalSection(&Conf.pGrp[i].csGrpLock); //add by wangjiang for 电话会议调度策略2 2003.5.6
        FreeConfGroup(Conf.pnGrpId[i]);
    }

    Conf.wTotalConfGroup = 0; //add by wangjiang 2002.1.4

    //for(i=0; i<Conf.wMaxConfGroup; i++)   //masked by wangjiang for 电话会议调度策略2 2003.5.6
    // DeleteCriticalSection(&Conf.pGrp[i].csGrpLock);


    DeleteCriticalSection(&Conf.csConfLock);

    if (Conf.pGrp != NULL) GlobalFree((HGLOBAL) Conf.pGrp);

    if (Conf.pnGrpId != NULL) GlobalFree((HGLOBAL) Conf.pnGrpId);
}

//PARAMETERS:
// nGroupId: =-1: create a new group with an idle group ID
//    >=0: create a new group with ID specified by this parameter. NOTE: caller must
//      ensure that nGroupId doesn't exceeds the maximum range of conference group
//RETURN:
// -1:  failed to create a new group
// -2:  group specified by "nGroupId" already exists( only when nGroupId != -1)
// >=0: new group ID created successfully
int CreateConfGroup(int nGroupId, int nMaxMember, int nMaxSpeaker, int nMaxSpeaking, int nMaxSilenceTime)
{
    WORD wMaxMember, wMaxSpeaker, wMaxSpeaking;
    DWORD dwMaxSilenceTime; //add by wangjiang 2003.1.15
    WORD i;    //add by wangjiang for 电话会议调度策略2 2003.5.6

    if (nMaxMember == -1) wMaxMember = Conf.wMaxMember;

    //else if(nMaxMember > 0) wMaxMember = (WORD) nMaxMember;//masked by xxh for 电话会议最大listener, 2003.6.24
    //added by xxh for 电话会议最大listener, 2003.6.24
    else if ((nMaxMember <= Conf.wMaxListener) && (nMaxMember > 0)) wMaxMember = (WORD) nMaxMember;
    else
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Invalid parameter: MaxMember=%d", nMaxMember);
        return -1;
    }

    if (nMaxSpeaker == -1) wMaxSpeaker = Conf.wMaxSpeaker;

    //else if(nMaxSpeaker>0 && nMaxSpeaker<=24) wMaxSpeaker = (WORD) nMaxSpeaker;
    else if (nMaxSpeaker > 0 && nMaxSpeaker <= MAX_CONF_SPEAKER) wMaxSpeaker = (WORD) nMaxSpeaker;
    else
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Invalid parameter: MaxSpeaker=%d", nMaxSpeaker);
        return -1;
    }

    if (nMaxSpeaking == -1) wMaxSpeaking = Conf.wMaxSpeaking;

    //else if(nMaxSpeaking>0 && nMaxSpeaking<=10) wMaxSpeaking = (WORD) nMaxSpeaking; //masked by wangjiang for 电话会议调度策略2 2003.5.6
    else if (nMaxSpeaking > 0 && nMaxSpeaking <= MAX_SPEAKING) wMaxSpeaking = (WORD) nMaxSpeaking; //add by wangjiang for 电话会议调度策略2 2003.5.6
    else
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Invalid parameter: MaxSpeaking=%d", nMaxSpeaking);
        return -1;
    }

    //masked by wangjiang 2003.1.15
    //if(nMaxSilenceTime == -1) wMaxSilenceTime = Conf.wMaxSilenceTime;
    //else if(nMaxSilenceTime > 0 ) wMaxSilenceTime = (WORD)(nMaxSilenceTime*1000/Cfg.nSysIntTime);

    if (nMaxSilenceTime == -1) dwMaxSilenceTime = Conf.dwMaxSilenceTime; //add by wangjiang 2003.1.15
    else if (nMaxSilenceTime > 0) dwMaxSilenceTime = (WORD)(nMaxSilenceTime * (1000 / Cfg.nSysIntTime)); //add by wangjiang 2003.1.15
    else
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Invalid parameter: MaxSilenceTime=%d", nMaxSilenceTime);
        return -1;
    }

    //Maskeed by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    //EnterCriticalSection(&Conf.csConfLock); //multi-thread protection
    Conf.bEnConfScheduler = FALSE;

    int nGrpId;

    if (nGroupId == -1) //create a new group with an idle group ID
    {
        if (Conf.wTotalConfGroup == Conf.wMaxConfGroup)
        {
            wErrorCode = C_ERROR_OP_UNOPENED;
            wsprintf(szSsmErrMsg, "Maximum conference group reached! MaxConfGroup=%u", Conf.wMaxConfGroup);
            Conf.bEnConfScheduler = TRUE;
            //Maskeed by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
            //LeaveCriticalSection(&Conf.csConfLock);
            return -1;
        }

        for (nGrpId = 0; nGrpId < Conf.wMaxConfGroup; nGrpId++) //search for an idle group number
            if (Conf.pGrp[nGrpId].pCnfMmbr == NULL) break; //found an idle conference group ID
    }
    else if (Conf.pGrp[nGroupId].pCnfMmbr != NULL) //specified groupID has already been registered
    {
        Conf.bEnConfScheduler = TRUE;
        //Maskeed by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
        //LeaveCriticalSection(&Conf.csConfLock);
        return -2;
    }
    else nGrpId = nGroupId;

    PCNF_GRP pGrp = &Conf.pGrp[nGrpId];

    pGrp->pCnfMmbr = (PCNF_MMBR) GlobalAlloc(GMEM_FIXED | GMEM_ZEROINIT, sizeof(CNF_MMBR) * wMaxMember);

    if (pGrp->pCnfMmbr == NULL)
    {
        wErrorCode = C_ERROR_MEMORY_FAILURE;
        wsprintf(szSsmErrMsg, "Allocating memory for conference group member failed!");
        Conf.bEnConfScheduler = TRUE;
        //Maskeed by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
        //LeaveCriticalSection(&Conf.csConfLock);
        return -1;
    }

    pGrp->pnMmbrId = (int*) GlobalAlloc(GMEM_FIXED, sizeof(int) * wMaxMember);

    if (pGrp->pnMmbrId == NULL)
    {
        wErrorCode = C_ERROR_MEMORY_FAILURE;
        wsprintf(szSsmErrMsg, "Allocating memory for conference group member ID failed!");

        pGrp->pCnfMmbr = (PCNF_MMBR) GlobalFree((HGLOBAL) pGrp->pCnfMmbr);
        Conf.bEnConfScheduler = TRUE;
        //Maskeed by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
        //LeaveCriticalSection(&Conf.csConfLock);
        return -1;
    }

    //+++BEGIN+++ Appended by xxb,for 电话会议新算法,2003.11.27
    pGrp->pCnfLTM = (PCNF_LTM) GlobalAlloc(GMEM_FIXED | GMEM_ZEROINIT, sizeof(CNF_LTM) * wMaxMember);

    if (pGrp->pCnfLTM == NULL)
    {
        wErrorCode = C_ERROR_MEMORY_FAILURE;
        wsprintf(szSsmErrMsg, "Allocating memory for conference group member failed!");
        pGrp->pCnfMmbr = (PCNF_MMBR) GlobalFree((HGLOBAL)pGrp->pCnfMmbr);
        pGrp->pnMmbrId = (int *) GlobalFree((HGLOBAL)pGrp->pnMmbrId);
        Conf.bEnConfScheduler = TRUE;
        //LeaveCriticalSection(&Conf.csConfLock);	//masked by fw for SC-4453, 2010.3.19
        return -1;
    }

    pGrp->nTotalLtm = 0;

    //+++END+++ Appended by xxb,for 电话会议新算法,2003.11.27

    pGrp->wMaxMember = wMaxMember;
    pGrp->wMaxSpeaker = wMaxSpeaker;
    pGrp->wMaxSpeaking = wMaxSpeaking;
    pGrp->dwMaxSilenceTime = dwMaxSilenceTime;

    pGrp->wTotalMember = 0;
    pGrp->wTotalSpeaker = 0;
    pGrp->wTotalSpeaking = 0;

    //add by wangjiang for 电话会议调度策略2 2003.5.6---begin
    pGrp->wTotalSpeakAlways = 0;
    pGrp->wTotalSpeakDynamic = 0;
    pGrp->wOldSpeakDynamicNo = MAX_SPEAKING;

    for (i = 0; i < MAX_SPEAKING; i++)
    {
        pGrp->OldSpeaking[i].pMmbr = NULL;
        pGrp->OldSpeaking[i].wAttrib = A_INIT;
    }

    //add by wangjiang for 电话会议调度策略2 2003.5.6---end

    //for(WORD i=0; i<wMaxMember; i++) //masked by wangjiang for 电话会议调度策略2 2003.5.6
    for (i = 0; i < wMaxMember; i++) //add by wangjiang for 电话会议调度策略2 2003.5.6
    {
        pGrp->pnMmbrId[i] = -1;
        pGrp->pCnfMmbr[i].pCh = NULL;
    }

    Conf.pnGrpId[Conf.wTotalConfGroup] = nGrpId;

    Conf.wTotalConfGroup++;

    //+++BEGIN+++ Added by xxb,for 播放背景音优先级可配置,2003.02,09

    switch (Conf.nBackgroundVoicePriority)
    {
    case 1:
        pGrp->nBGVoicePriorityTable[0] = PLAY_VOICE;
        pGrp->nBGVoicePriorityTable[1] = SPEAKER_ALWAYS;
        pGrp->nBGVoicePriorityTable[2] = SPEAKER_ALWAYS_DYNAMIC;
        pGrp->nBGVoicePriorityTable[3] = SPEAKER_DYNAMIC;
        pGrp->nBGVoicePriorityTable[4] = SPEAKER_DYNAMIC_NO_LISTEN; //added by xxh for 动态只发言, 2007.10.19
        break;
    case 2:
        pGrp->nBGVoicePriorityTable[0] = SPEAKER_ALWAYS;
        pGrp->nBGVoicePriorityTable[1] = PLAY_VOICE;
        pGrp->nBGVoicePriorityTable[2] = SPEAKER_ALWAYS_DYNAMIC;
        pGrp->nBGVoicePriorityTable[3] = SPEAKER_DYNAMIC;
        pGrp->nBGVoicePriorityTable[4] = SPEAKER_DYNAMIC_NO_LISTEN; //added by xxh for 动态只发言, 2007.10.19
        break;
    case 3:
        pGrp->nBGVoicePriorityTable[0] = SPEAKER_ALWAYS;
        pGrp->nBGVoicePriorityTable[1] = SPEAKER_ALWAYS_DYNAMIC;
        pGrp->nBGVoicePriorityTable[2] = PLAY_VOICE;
        pGrp->nBGVoicePriorityTable[3] = SPEAKER_DYNAMIC;
        pGrp->nBGVoicePriorityTable[4] = SPEAKER_DYNAMIC_NO_LISTEN; //added by xxh for 动态只发言, 2007.10.19
        break;
    case 4:
        pGrp->nBGVoicePriorityTable[0] = SPEAKER_ALWAYS;
        pGrp->nBGVoicePriorityTable[1] = SPEAKER_ALWAYS_DYNAMIC;
        pGrp->nBGVoicePriorityTable[2] = SPEAKER_DYNAMIC;
        pGrp->nBGVoicePriorityTable[3] = PLAY_VOICE;
        pGrp->nBGVoicePriorityTable[4] = SPEAKER_DYNAMIC_NO_LISTEN; //added by xxh for 动态只发言, 2007.10.19
        break;
    default:
        pGrp->nBGVoicePriorityTable[0] = SPEAKER_ALWAYS;
        pGrp->nBGVoicePriorityTable[1] = PLAY_VOICE;
        pGrp->nBGVoicePriorityTable[2] = SPEAKER_ALWAYS_DYNAMIC;
        pGrp->nBGVoicePriorityTable[3] = SPEAKER_DYNAMIC;
        pGrp->nBGVoicePriorityTable[4] = SPEAKER_DYNAMIC_NO_LISTEN; //added by xxh for 动态只发言, 2007.10.19
    }

    //+++END+++ Added by xxb,for 播放背景音优先级可配置,2003.02,09

    //open conference group scheduler in Isr.
    pGrp->bEnConfGrpScheduler = TRUE;

    Conf.bEnConfScheduler = TRUE;

    //InitializeCriticalSection(&pGrp->csGrpLock); //masked by wangjiang for 电话会议调度策略2 2003.5.6

    //Maskeed by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    //LeaveCriticalSection(&Conf.csConfLock);
    return nGrpId;
}


void FreeConfGroup(int nGrpId)
{
    PCNF_GRP pGrp = &Conf.pGrp[nGrpId];

    //close scheduler of conference in Isr.
    pGrp->bEnConfGrpScheduler = FALSE; //add by wangjiang for 电话会议调度策略2 2003.5.6

    //DeleteCriticalSection(&pGrp->csGrpLock); //add by wangjiang for 电话会议调度策略2 2003.5.6

    //Maskeed by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    //EnterCriticalSection(&Conf.csConfLock);
    Conf.bEnConfScheduler = FALSE;

    //exit all members from current group

    while (pGrp->wTotalMember) ExitConfGroup(pGrp->pCnfMmbr[pGrp->pnMmbrId[pGrp->wTotalMember-1]].pCh, FALSE);

    //Appended by xxb,for 电话会议新算法,2003.11.27
    pGrp->pCnfLTM = (PCNF_LTM) GlobalFree((HGLOBAL)pGrp->pCnfLTM);

    //free memory of current group
    pGrp->pCnfMmbr = (PCNF_MMBR) GlobalFree((HGLOBAL) pGrp->pCnfMmbr);

    pGrp->pnMmbrId = (int*) GlobalFree((HGLOBAL) pGrp->pnMmbrId);

    WORD k;

    for (k = 0; k < Conf.wTotalConfGroup; k++)
        if (Conf.pnGrpId[k] == nGrpId) break;

    if (k == Conf.wMaxConfGroup - 1) //group to free is the last one
        Conf.pnGrpId[k] = -1;
    else
        for (int i = k; i < Conf.wTotalConfGroup; i++)
            Conf.pnGrpId[i] = Conf.pnGrpId[i+1];

    Conf.wTotalConfGroup--;

    //re-open scheduler of conference in Isr.
// pGrp->bEnConfGrpScheduler = FALSE; //masked by wangjiang for 电话会议调度策略2 2003.5.6
    Conf.bEnConfScheduler = TRUE;

    //Maskeed by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    //LeaveCriticalSection(&Conf.csConfLock);
}



//RETURN:
// -1: nGrpId out of range
// 0: nGrpId is a valid registered group ID
// 1: nGrpId is a valid group ID but not registered
int ValidateGrpId(int nGrpId)
{
    if (nGrpId < 0 || nGrpId >= Conf.wMaxConfGroup)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Parameter out of range! GroupId=%d", nGrpId);
        return -1;
    }

    //Maskeed by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    //EnterCriticalSection(&Conf.csConfLock);

    for (WORD i = 0; i < Conf.wTotalConfGroup; i++)
    {
        if (nGrpId == Conf.pnGrpId[i])
        {
            //Maskeed by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
            //LeaveCriticalSection(&Conf.csConfLock);
            return 0;
        }
    }

    wErrorCode = C_ERROR_INVALID_PARAMETER;

    wsprintf(szSsmErrMsg, "Invalid parameter: conference group ID not registered! GroupId=%d", nGrpId);
    //Maskeed by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    //LeaveCriticalSection(&Conf.csConfLock);
    return 1;
}

//+++start+++ added by xxh for SsmValidateGrpId, 2004.12.28
int ValidateGrpIdEx(int nGrpId)
{
    for (WORD i = 0; i < Conf.wTotalConfGroup; i++)
    {
        if (nGrpId == Conf.pnGrpId[i])
        {
            return 1;
        }
    }

    return 0;
}

//+++end+++  added by xxh for SsmValidateGrpId, 2004.12.28


//PARAMETERS:
// wJoinMode: mode to join a conference
//  0=SPEAKER_ALWAYS: always speaking without dynamically scheduling
//  1=SPEAKER_DYNAMIC: join talking only when it is speaking
//  2=LISTENER:   listening to the conference without speaking
//  3=PLAY_VOICE:  只是对会议进行放音，而不听其他通道的声音 //add by wangjiang 2002.11.30
// nMixerVolume: mixer volume when it is speaking. scale=-6~+6, default is 0.
// bCreateAlways: specifies whether a new conference group should be created when nGroupId already exists.
//  =TRUE: create a new conference group with GroupID=nGroupId.
//  =FALSE: do not create a new conference group.
// bExitGrpAlways: specifies whether exit a group when specified channel was already in a conference group.
//  =TRUE: exit the associated group always.
//  =FALSE: do not exit the associated group that the specified channel was in.
BOOL JoinConfGroup(int nGroupId, PCH_INFO pCh, WORD wJoinMode, int nMixerVolume, BOOL bCreateAlways, BOOL bExitGrpAlways)
{
    WORD k;
    int nResult;
    BOOL bCreateNewGrp = FALSE;

    switch (wJoinMode)
    {
    case SPEAKER_ALWAYS:
    case SPEAKER_DYNAMIC:
    case LISTENER:
    case PLAY_VOICE:
    case SPEAKER_ALWAYS_DYNAMIC:
    case SPEAKER_DYNAMIC_NO_LISTEN: //added by xxh for 动态只发言, 2007.10.19
        break;

    default:
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Parameter out of range! JoinMode=%u", wJoinMode);
        return FALSE;
    }

    if (nMixerVolume < -6 || nMixerVolume > 6)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Parameter out of range! MixerVolume=%d", nMixerVolume);
        return FALSE;
    }

    if (pCh->ConfOp.nGrpId != -1) //specified channel is already in a conference group
    {
        if (!bExitGrpAlways)
        {
            wErrorCode = C_ERROR_OP_UNOPENED;
            wsprintf(szSsmErrMsg, "Ch=%d has joined another conference group(nGrpId=%d), exit first!", pCh->nAppCh, pCh->ConfOp.nGrpId);
            return FALSE;
        }

        ExitConfGroup(pCh, FALSE);
    }
    else if (pCh->BusOp.nTotChS > 0) //specified channel is listening to some channel
    {
		wErrorCode = C_ERROR_OP_UNOPENED;
		wsprintf(szSsmErrMsg,"Ch=%d already listening to Ch=%d!", pCh->nAppCh, pCh->BusOp.pnChS[0]);	//added by yjl for SC-1678, 2008.10.7
		return FALSE;
	}

    //validation of input parameters
    if ((nResult = ValidateGrpId(nGroupId)) == -1) return FALSE;
    else if (nResult == 1) //GrpId not registered
    {
        if (!bCreateAlways) return FALSE;

        nResult = CreateConfGroup(nGroupId, -1, -1, -1, -1); //create a new conference group using default parameters

        if (nResult == -1) return FALSE;        //error creating a new conference group using default parameters
        else if (nResult == -2) bCreateNewGrp = TRUE; //new group created successfully
    }

    PCNF_GRP pGrp = &Conf.pGrp[nGroupId];

    pGrp->bEnConfGrpScheduler = FALSE;   //close conference scheduler routine in Isr.

    if (pGrp->wTotalMember >= pGrp->wMaxMember)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Maximum member reached! GroupID=%d, TotalMember=%u", nGroupId, pGrp->wTotalMember);

        if (bCreateNewGrp) FreeConfGroup(nGroupId);

        pGrp->bEnConfGrpScheduler = TRUE;

        return FALSE;
    }

    if ((wJoinMode == SPEAKER_DYNAMIC
            || wJoinMode == SPEAKER_ALWAYS
            || wJoinMode == PLAY_VOICE
            || wJoinMode == SPEAKER_DYNAMIC_NO_LISTEN //added by xxh for 动态只发言, 2007.10.19
            || wJoinMode == SPEAKER_ALWAYS_DYNAMIC)
            && pGrp->wTotalSpeaker >= pGrp->wMaxSpeaker)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Maximum speaker reached! GroupID=%d, TotalSpeaker=%u", nGroupId, pGrp->wMaxSpeaker);

        if (bCreateNewGrp) FreeConfGroup(nGroupId);

        pGrp->bEnConfGrpScheduler = TRUE;

        return FALSE;
    }

    else if ((wJoinMode == SPEAKER_ALWAYS
              || wJoinMode == PLAY_VOICE)
//  || wJoinMode == SPEAKER_ALWAYS_DYNAMIC) //masked by xxb,for 会议加入模式4修改,2004.11.04
             && pGrp->wTotalSpeakAlways >= pGrp->wMaxSpeaking)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Maximum speaking member reached! GroupID=%d, TotalSpeaking=%u", nGroupId, pGrp->wMaxSpeaking);

        if (bCreateNewGrp) FreeConfGroup(nGroupId);

        pGrp->bEnConfGrpScheduler = TRUE;

        return FALSE;
    }

    //--START-- appended by cxg for SHT-8A/PCI, 09.29,2001
    if (pCh->nBoardModel == SSM_SHT_8A_PCI
            && pGrp->wTotalMember > 0
            && (pGrp->pCnfMmbr[pGrp->pnMmbrId[0]].pCh)->nBoardModel != SSM_SHT_8A_PCI)
    {

        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Channel on another board can not join this conference group! GroupID=%d, JoinerCh=%u", nGroupId, pCh->nAppCh);

        if (bCreateNewGrp) FreeConfGroup(nGroupId);

        pGrp->bEnConfGrpScheduler = TRUE;

        return FALSE;
    }

    //--END-- appended by cxg for SHT-8A/PCI, 09.29,2001

    //link to bus if necessary
    //+++start+++ masked by xxb,for060818-bug-北京华期-麦克风模块以只说方式加入会议，其音量调整不启作用,2006.9.11
    //if (wJoinMode == SPEAKER_ALWAYS
    // || wJoinMode == SPEAKER_DYNAMIC
    // || wJoinMode == SPEAKER_ALWAYS_DYNAMIC)
    //+++end+++ masked by xxb,for060818-bug-北京华期-麦克风模块以只说方式加入会议，其音量调整不启作用,2006.9.11
    if (wJoinMode != LISTENER) //added by xxb,for060818-bug-北京华期-麦克风模块以只说方式加入会议，其音量调整不启作用,2006.9.11
    {
        SetSpeakerVolume(pCh, nMixerVolume);
    }

    if (wJoinMode == SPEAKER_ALWAYS
//  || wJoinMode == SPEAKER_ALWAYS_DYNAMIC //masked by xxb,for 会议加入模式4修改,2004.11.04
            || wJoinMode == PLAY_VOICE) //add by wangjiang 2002.11.30
    {
        pGrp->wTotalSpeakAlways++;
    }

    //+++begin+++ modify by xxb, for BUG会议模式4可能不被调度,2005.07.19
    if ((wJoinMode == SPEAKER_DYNAMIC || wJoinMode == SPEAKER_ALWAYS_DYNAMIC
            || wJoinMode == SPEAKER_DYNAMIC_NO_LISTEN //added by xxh for 动态只发言, 2007.10.19
        ) && !pCh->ucAlwaysDetectBI)
    {
        SetDetectBargeIn(pCh, TRUE);
    }

    //+++end+++ modify by xxb, for BUG会议模式4可能不被调度,2005.07.19

    //seaching for an idle storage space for the newly joined member
    for (k = 0; k < pGrp->wMaxMember; k++)
        if (pGrp->pCnfMmbr[k].pCh == NULL) break;

    pGrp->pCnfMmbr[k].bIsSpeaking = FALSE;

    pGrp->pCnfMmbr[k].dwSilenceTime = 0L;

    pGrp->pCnfMmbr[k].pCh = pCh;

    pGrp->pCnfMmbr[k].wJoinMode = wJoinMode;

    if (wJoinMode == SPEAKER_DYNAMIC
            || wJoinMode == SPEAKER_DYNAMIC_NO_LISTEN //added by xxh for 动态只发言, 2007.10.19
            || wJoinMode == SPEAKER_ALWAYS_DYNAMIC) //added by xxb,for 会议加入模式4修改,2004.11.04
        pGrp->wTotalSpeakDynamic++;

    pGrp->pnMmbrId[pGrp->wTotalMember] = k;

    if (wJoinMode == SPEAKER_ALWAYS
            || wJoinMode == SPEAKER_DYNAMIC
            || wJoinMode == PLAY_VOICE
            || wJoinMode == SPEAKER_ALWAYS_DYNAMIC
            || wJoinMode == SPEAKER_DYNAMIC_NO_LISTEN) //added by xxh for 动态只发言, 2007.10.19
    {
        pGrp->wTotalSpeaker++;
    }

    pGrp->wTotalMember++;

    pCh->ConfOp.nGrpId = nGroupId;
    pCh->ConfOp.nMemberId = k;

    // masked  by xxb, for 会议放背景音成员可听可不听,2004.12.08
    //nResult = LTM_Join(nGroupId, pGrp->wMaxSpeaking, pCh->nBId, pCh->nBCh);
    // added  by xxb, for 会议放背景音成员可听可不听,2004.12.08
    nResult = LTM_Join(nGroupId, pGrp->wMaxSpeaking, wJoinMode, pCh->nBId, pCh->nBCh);

    if (nResult != -1)
    {
        for (k = 0; k < pGrp->nTotalLtm; k++)
            if (pGrp->pCnfLTM[k].nBoardId == pCh->nBId && pGrp->pCnfLTM[k].nBLtm == nResult) break;

        if (k == pGrp->nTotalLtm)
        {
            pGrp->pCnfLTM[k].nBoardId = pCh->nBId;
            pGrp->pCnfLTM[k].nBLtm = nResult;
            pGrp->nTotalLtm++;
        }
    }

    //re-open conference scheduler routine in Isr.
    pGrp->bEnConfGrpScheduler = TRUE;

    return TRUE;
}


//+++start+++ added by xxh for setcontact in conf, 2007.11.22
int SetContactInConf(int GrpId, int chFrom, int chTo, BOOL bFlag)
{
    PCH_INFO pChFrom = &Board[pAppCh[chFrom].nBId].pCh[pAppCh[chFrom].nBCh];
    PCH_INFO pChTo  = &Board[pAppCh[chTo].nBId].pCh[pAppCh[chTo].nBCh];
    int nBId = pAppCh[chTo].nBId;
    int nBCh = pAppCh[chTo].nBCh;
    int nRet;

    if ((!pChFrom->ConfOp.bEnOpConf) || (!pChTo->ConfOp.bEnOpConf))
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported on specified channel!");
        return -1;
    }

    if (ValidateGrpId(GrpId) == -1)
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported on specified Conf!");
        return -1;
    }

    int nPutTS = pChFrom->BusOp.nToBusCh;

    if (bFlag) nRet = HwDll[nBId].HwSetFlag(nBId, nBCh, 201, nPutTS, GrpId);
    else  nRet = HwDll[nBId].HwSetFlag(nBId, nBCh, 202, nPutTS, GrpId);

    return nRet;
}

//+++end+++  added by xxh for setcontact in conf, 2007.11.22

//PARAMETERS:
// bFreeGrpAlways: specifies whether the conference group should be freed or not if the
//     channel to exit is the last one in the group
BOOL ExitConfGroup(PCH_INFO pCh, BOOL bFreeGrpAlways)
{
    int nMemberId = pCh->ConfOp.nMemberId;
    int nGrpId = pCh->ConfOp.nGrpId;
    int nRet;

    if (nGrpId == -1) //specified channel is not in a conference group
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Ch=%d is not in a conference group!", pCh->nAppCh);
        return FALSE;
    }

    PCNF_GRP pGrp  = &Conf.pGrp[nGrpId];

    PCNF_MMBR pMmbr = &pGrp->pCnfMmbr[nMemberId];

    //close conference scheduler routine in Isr.
    //Maskeed by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    //EnterCriticalSection(&pGrp->csGrpLock);
    pGrp->bEnConfGrpScheduler = FALSE;

    /*
    //unlink to bus if necessary
    if(pMmbr->wJoinMode != LISTENER)
    {
     //clear all other member's mixer in the group if this channel is speaking
     if(pMmbr->bIsSpeaking)
     {
      for(WORD i=0; i<pGrp->wTotalMember; i++)
      {
    //    if(pGrp->pnMmbrId[i] != nMemberId)
       //add by wangjiang 2002.11.30
       if(pGrp->pnMmbrId[i] != nMemberId && pGrp->pCnfMmbr[pGrp->pnMmbrId[i]].wJoinMode!=PLAY_VOICE)
        InterLockedHwUnLinkFrom(pCh, pGrp->pCnfMmbr[pGrp->pnMmbrId[i]].pCh);
      }
     }
    }
    */

    //add by wangjiang for 电话会议调度策略2 2003.5.6---begin
    WORD i, k;

    if (pMmbr->wJoinMode == SPEAKER_ALWAYS || pMmbr->wJoinMode == PLAY_VOICE)// || pMmbr->wJoinMode == SPEAKER_ALWAYS_DYNAMIC) //masked by xxb,for 会议加入模式4修改,2004.11.04
    {
        pGrp->wTotalSpeakAlways--;
    }
    else if (pMmbr->wJoinMode == SPEAKER_DYNAMIC
             || pMmbr->wJoinMode == SPEAKER_DYNAMIC_NO_LISTEN //added by xxh for 动态只发言, 2007.10.19
             || pMmbr->wJoinMode == SPEAKER_ALWAYS_DYNAMIC) //added by xxb,for 会议加入模式4修改,2004.11.04
    {
        /*
        for(k=0; k<MAX_SPEAKING; k++)
        {
         if(pGrp->OldSpeaking[k].pMmbr == pMmbr)
         {
          pGrp->OldSpeaking[k].pMmbr = NULL;
          pGrp->wOldSpeakDynamicNo--;
          for(i=k; i<MAX_SPEAKING-1; i++)
          {
           pGrp->OldSpeaking[i].pMmbr = pGrp->OldSpeaking[i+1].pMmbr;
          }
          pGrp->OldSpeaking[i].pMmbr = NULL;

          break;
         }
        }
        */
        if (!pCh->ucAlwaysDetectBI) SetDetectBargeIn(pCh, FALSE);

        pGrp->wTotalSpeakDynamic--;
    }

    //add by wangjiang for 电话会议调度策略2 2003.5.6---end

    /*
    //clear all mixer on this channel
    for(i=0; i<pGrp->wTotalMember; i++)
    {
     if(pGrp->pnMmbrId[i] != nMemberId)
     {
      PCNF_MMBR p = &pGrp->pCnfMmbr[pGrp->pnMmbrId[i]];
      //if(p->bIsSpeaking) InterLockedHwUnLinkFrom(p->pCh, pCh);
      if(p->bIsSpeaking && pMmbr->wJoinMode!=PLAY_VOICE) //add by wangjiang 2002.11.30
       InterLockedHwUnLinkFrom(p->pCh, pCh);
     }
    }
    */
    for (k = 0; k < pGrp->nTotalLtm; k++)
    {
        if (pMmbr->pCh->nBoardModel == SSM_SHT_8A_PCI
                || pMmbr->pCh->nBoardModel == SSM_SHT_8B_PCI
				|| pMmbr->pCh->nBoardModel == SSM_SHF_4D_PCI)
        {
            LTM_CheckOut(pGrp->pCnfLTM[k].nBoardId, pGrp->pCnfLTM[k].nBLtm, nGrpId, pCh->nBCh);
        }
        else LTM_CheckOut(pGrp->pCnfLTM[k].nBoardId, pGrp->pCnfLTM[k].nBLtm, nGrpId, pCh->BusOp.nToBusCh);
    }

    //update member's storage information located after the current member
    for (k = 0; k < pGrp->wTotalMember; k++)
        if (pGrp->pnMmbrId[k] == nMemberId) break;

    if (k == pGrp->wMaxMember - 1) //the channel is the last one
        pGrp->pnMmbrId[k] = -1;
    else
        for (i = k + 1; i < pGrp->wTotalMember; i++)
            pGrp->pnMmbrId[i-1] = pGrp->pnMmbrId[i];

    pGrp->wTotalMember--;

    if (pMmbr->wJoinMode != LISTENER) pGrp->wTotalSpeaker--;

    //if(pMmbr->bIsSpeaking) pGrp->wTotalSpeaking--;

    pCh->ConfOp.nGrpId = -1;

    pCh->ConfOp.nMemberId = -1;

    pMmbr->pCh = NULL;



    nRet = LTM_Exit(nGrpId, pGrp->wMaxSpeaking, pCh->nBId, pCh->nBCh);

    if (nRet != -1)
    {
        for (k = 0; k < pGrp->nTotalLtm; k++)
            if (pGrp->pCnfLTM[k].nBoardId == pCh->nBId && pGrp->pCnfLTM[k].nBLtm == nRet) break;

        if (k < pGrp->nTotalLtm)
        {
            for (i = k + 1; i < pGrp->nTotalLtm; i++)
            {
                pGrp->pCnfLTM[i-1].nBoardId = pGrp->pCnfLTM[i].nBoardId;
                pGrp->pCnfLTM[i-1].nBLtm = pGrp->pCnfLTM[i].nBLtm;
            }

            pGrp->nTotalLtm--;
        }
    }

    //re-open conference scheduler routine in Isr.
    pGrp->bEnConfGrpScheduler = TRUE;

    //Maskeed by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    //LeaveCriticalSection(&pGrp->csGrpLock);

    if (pGrp->wTotalMember == 0 && bFreeGrpAlways)
        FreeConfGroup(nGrpId);

    return TRUE;
}

WORD GetConfCfgInfo(PWORD pwMaxMember, PWORD pwMaxSpeaker, PWORD pwMaxSpeaking, PWORD pwMaxSilenceTime)
{
    *pwMaxMember = Conf.wMaxMember;
    *pwMaxSpeaker = Conf.wMaxSpeaker;
    *pwMaxSpeaking = Conf.wMaxSpeaking;
    //*pwMaxSilenceTime = Conf.wMaxSilenceTime*Cfg.nSysIntTime/1000; //masked by wangjiang 2003.1.15
    *pwMaxSilenceTime = (WORD)(Conf.dwMaxSilenceTime * Cfg.nSysIntTime / 1000); //add by wangjiang 2003.1.15

    return Conf.wMaxConfGroup;
}

void GetConfGrpId(int* pnGrpId)
{
    for (WORD i = 0; i < Conf.wTotalConfGroup; i++)
        pnGrpId[i] = Conf.pnGrpId[i];
}

BOOL GetConfGrpCfgInfo(int nGrpId, PWORD pwMaxMember, PWORD pwMaxSpeaker, PWORD pwMaxSpeaking, PWORD pwMaxSilenceTime)
{
    if (ValidateGrpId(nGrpId) != 0) return FALSE;

    PCNF_GRP pGrp = &Conf.pGrp[nGrpId];

    *pwMaxMember = pGrp->wMaxMember;

    *pwMaxSpeaker = pGrp->wMaxSpeaker;

    *pwMaxSpeaking = pGrp->wMaxSpeaking;

    //*pwMaxSilenceTime = pGrp->wMaxSilenceTime; //masked by wangjiang 2003.1.15
    *pwMaxSilenceTime = (WORD) pGrp->dwMaxSilenceTime; //add by wangjiang 2003.1.15

    return TRUE;
}

BOOL GetConfGrpInfo(int nGrpId, PWORD pwTotalMember, PWORD pwTotalSpeaker, PWORD pwTotalSpeaking)
{
    if (ValidateGrpId(nGrpId) != 0) return FALSE;

    PCNF_GRP pGrp = &Conf.pGrp[nGrpId];

    *pwTotalMember = pGrp->wTotalMember;

    *pwTotalSpeaker = pGrp->wTotalSpeaker;

    *pwTotalSpeaking = pGrp->wTotalSpeaking;

    return TRUE;
}

BOOL GetConfGrpMmbrId(int nGrpId, int* pnMmbrId)
{
    if (ValidateGrpId(nGrpId) != 0) return FALSE;

    PCNF_GRP pGrp = &Conf.pGrp[nGrpId];

    memcpy(pnMmbrId, pGrp->pnMmbrId, sizeof(int)*pGrp->wTotalMember);

    return TRUE;
}

int GetConfGrpMmbrInfo(int nGrpId, int nMmbrId, int* pnAppCh, PWORD pwJoinMode, PWORD pwIsSpeaking, PDWORD pdwSilenceTime)
{
    if (ValidateGrpId(nGrpId) != 0) return FALSE;

    PCNF_GRP pGrp = &Conf.pGrp[nGrpId];

    BOOL bMmbrIdFound = FALSE;

    for (WORD i = 0; i < pGrp->wTotalMember; i++)
    {
        if (pGrp->pnMmbrId[i] == nMmbrId)
        {
            bMmbrIdFound = TRUE;
            break;
        }
    }

    if (!bMmbrIdFound)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Parameter out of range! MemberId=%d", nMmbrId);
        return FALSE;
    }

    PCNF_MMBR pMmbr = &pGrp->pCnfMmbr[nMmbrId];

    *pnAppCh = pMmbr->pCh->nAppCh;
    *pwJoinMode = pMmbr->wJoinMode;
    *pwIsSpeaking = (WORD) pMmbr->bIsSpeaking;
    *pdwSilenceTime = pMmbr->dwSilenceTime * Cfg.nSysIntTime / 1000;

    return TRUE;
}

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@ API FUNCTION @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@


//RETURN:
// -1:  error occured
// >=0: ID of the newly created conference group
int WINAPI SsmCreateConfGroup(int nMaxMember, int nMaxSpeaker, int nMaxSpeaking, int nMaxSilenceTime)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmCreateConfGroup(%d,%d,%d,%d): ", nMaxMember, nMaxSpeaker, nMaxSpeaking, nMaxSilenceTime);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

// return CreateConfGroup(-1, nMaxMember, nMaxSpeaker, nMaxSpeaking, nMaxSilenceTime); // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ replaced by cxg,02.20,2002 for API-DEBUG
	
    //Masked by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    //int nResult = CreateConfGroup(-1, nMaxMember, nMaxSpeaker, nMaxSpeaking, nMaxSilenceTime);

    //+++BEGIN+++ Appended by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    int nResult;

    EnterCriticalSection(&Conf.csConfLock);
#ifdef OS_MSWIN
    __try
#endif		
    {
        nResult = nResult = CreateConfGroup(-1, nMaxMember, nMaxSpeaker, nMaxSpeaking, nMaxSilenceTime);
    }
	
#ifdef OS_MSWIN
    __finally

#endif		
    {
        LeaveCriticalSection(&Conf.csConfLock);
    }
    //+++END+++ Appended by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27

    if (nResult == -1)
    {
        APIDEBUG_APPEND_ERRMSG
    }
    else
    {
        APIDEBUG_RETURN_INT(nResult)
    }

    return nResult;

    //++++END++++ replaced by cxg,02.20,2002 for API-DEBUG
}


//RETURN:
// -1: error occured
// 0: operation succeeds
int WINAPI SsmFreeConfGroup(int nGrpId)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmFreeConfGroup(%d): ", nGrpId);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

// if(ValidateGrpId(nGrpId) != 0) return -1;       // masked by cxg,02.20,2002 for API-DEBUG
    if (ValidateGrpId(nGrpId) != 0)
    {
        APIDEBUG_APPEND_ERRMSG; return -1;
    } // replaced by cxg,02.20,2002 for API-DEBUG

    //FreeConfGroup(nGrpId); //Masked by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    //+++BEGIN+++ Appended by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    EnterCriticalSection(&Conf.csConfLock);

#ifdef OS_MSWIN
    __try
#endif
    {
        FreeConfGroup(nGrpId);
    }
#ifdef OS_MSWIN
    __finally
#endif
    {
        LeaveCriticalSection(&Conf.csConfLock);
    }
    //+++END+++ Appended by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    APIDEBUG_RETURN_OK  // appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}



//*******************************************************************************
//PARAMETERS:
// wJoinMode: mode to join a conference
//  0=SPEAKER_ALWAYS: always speaking without dynamically scheduling
//  1=SPEAKER_DYNAMIC: join talking only when it is speaking
//  2=LISTENER:   listening to the conference without speaking
// nMixerVolume: mixer volume when it is speaking. scale=-6~+6, default is 0.
// bCreateAlways: specifies whether a new conference group should be created when nGroupId already exists.
//  =TRUE: create a new conference group with GroupID=nGroupId.
//  =FALSE: do not create a new conference group.
// bExitGrpAlways: specifies whether exit a group when specified channel was already in a conference group.
//  =TRUE: exit the associated group always.
//  =FALSE: do not exit the associated group that the specified channel was in.
//RETURN:
// -1:  error occured
// 0:  operation succeed
//*******************************************************************************
int WINAPI SsmJoinConfGroup(int nGrpId, int ch, WORD wJoinMode, int nMixerVolume, BOOL bCreateAlways, BOOL bExitGrpAlways)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmJoinConfGroup(%d,%d,%d,%d,%d,%d): ", nGrpId, ch, wJoinMode, nMixerVolume, (int)bCreateAlways, (int)bExitGrpAlways);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpConf(pCh))
    {
        APIDEBUG_APPEND_ERRMSG // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    //Masked by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    //if(!JoinConfGroup(nGrpId, pCh, wJoinMode, nMixerVolume, bCreateAlways, bExitGrpAlways))

    //+++BEGIN+++ Appended by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    BOOL bRet = FALSE;

    EnterCriticalSection(&Conf.csConfLock);

#ifdef OS_MSWIN
    __try
#endif
    {
        bRet = JoinConfGroup(nGrpId, pCh, wJoinMode, nMixerVolume, bCreateAlways, bExitGrpAlways);
    }
#ifdef OS_MSWIN
    __finally
#endif
    {
        LeaveCriticalSection(&Conf.csConfLock);
    }

    if (!bRet)//+++END+++ Appended by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    {
        APIDEBUG_APPEND_ERRMSG // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    APIDEBUG_RETURN_OK  // appended by cxg,02.20,2002 for API-DEBUG

    return 0;
}

//+++start+++ added by xxh for setcontact in conf, 2007.11.25
//PARAMETERS:
//int nGrpId : conf group id
//int chFrom : speaker
//int hcTo:  lister
//BOOL bFlag: TRUE--listen FALSE--NO listen
int WINAPI SsmSetContactInConf(int nGrpID, int chFrom, int chTo, BOOL bFlag)
{
#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = chTo; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmSetContactInConf(%d,%d,%d,%d): ", nGrpID, chFrom, chTo, bFlag);
    }
#endif

    if (!SsmApiIsOpen())   return -1;

    if (!ValidateAppCh(chFrom)) return -1;

    if (!ValidateAppCh(chTo)) return -1;

    int nRet = 0;

    EnterCriticalSection(&Conf.csConfLock);

#ifdef OS_MSWIN
    __try
#endif
    {
        nRet = SetContactInConf(nGrpID, chFrom, chTo, bFlag);
    }
#ifdef OS_MSWIN
    __finally
#endif
    {
        LeaveCriticalSection(&Conf.csConfLock);
    }

    if (nRet == -1)
    {
#ifdef SHP_A3_TRACE
        APIDEBUG_APPEND_ERRMSG
#endif
        return -1;
    }

#ifdef SHP_A3_TRACE
    APIDEBUG_RETURN_OK
#endif

    return nRet;
}

//+++end+++  added by xxh for setcontact in conf, 2007.11.25


//*******************************************************************************
//PARAMETERS:
// bFreeGrpAlways: specifies whether the conference group should be freed or not if the
//     channel to exit is the last one in the group
//RETURN:
// -1:  error occured
// 0:  operation succeed
//*******************************************************************************
int WINAPI SsmExitConfGroup(int ch, BOOL bFreeGrpAlways)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmExitConfGroup(%d,%d): ", ch, (int)bFreeGrpAlways);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpConf(pCh))
    {
        APIDEBUG_APPEND_ERRMSG // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    //Masked by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    //if(!ExitConfGroup(pCh, bFreeGrpAlways))
    //++start+++ added by xxh for setcontact in conf, 2008.1.31
    HwDll[pCh->nBId].HwSetFlag(pCh->nBId, pCh->nBCh, 201, -1, 0);

    //+++end+++  added by xxh for setcontact in conf,2008.1.31
    //+++BEGIN+++ Appended by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    BOOL bRet = FALSE;

    EnterCriticalSection(&Conf.csConfLock);

#ifdef OS_MSWIN
    __try
#endif
    {
        bRet = ExitConfGroup(pCh, bFreeGrpAlways);
    }
#ifdef OS_MSWIN
    __finally
#endif
    {
        LeaveCriticalSection(&Conf.csConfLock);
    }

    if (!bRet)//+++END+++ Appended by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    {
        APIDEBUG_APPEND_ERRMSG // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    APIDEBUG_RETURN_OK  // appended by cxg,02.20,2002 for API-DEBUG

    return 0;
}

//RETURN:
// -1:  error occured
// >=0: maximum conference group
int WINAPI SsmGetConfCfgInfo(PWORD pwMaxMember, PWORD pwMaxSpeaker, PWORD pwMaxSpeaking, PWORD pwMaxSilenceTime)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmGetConfCfgInfo(0x%08lx,0x%08lx,0x%08lx,0x%08lx): ", (unsigned long)pwMaxMember, (unsigned long)pwMaxSpeaker, (unsigned long)pwMaxSpeaking, (unsigned long)pwMaxSilenceTime);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

// return (int) GetConfCfgInfo(pwMaxMember, pwMaxSpeaker, pwMaxSpeaking, pwMaxSilenceTime); // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ replaced by cxg,02.20,2002 for API-DEBUG

    //Masked by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    //int nResult = (int) GetConfCfgInfo(pwMaxMember, pwMaxSpeaker, pwMaxSpeaking, pwMaxSilenceTime);

    //+++BEGIN+++ Appended by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    int nResult;

    EnterCriticalSection(&Conf.csConfLock);

#ifdef OS_MSWIN
    __try
#endif
    {
        nResult = (int) GetConfCfgInfo(pwMaxMember, pwMaxSpeaker, pwMaxSpeaking, pwMaxSilenceTime);
    }
#ifdef OS_MSWIN
    __finally
#endif
    {
        LeaveCriticalSection(&Conf.csConfLock);
    }
    //+++END+++ Appended by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27

    APIDEBUG_RETURN_INT(nResult)
    return nResult;
    //++++END++++ replaced by cxg,02.20,2002 for API-DEBUG
}

//RETURN:
// -1:  error occured
// >=0: total conference group already registered
int WINAPI SsmGetTotalConfGroup()
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmGetTotalConfGroup(): ");
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    APIDEBUG_RETURN_INT(Conf.wTotalConfGroup) // appended by cxg,02.20,2002 for API-DEBUG
    return (int) Conf.wTotalConfGroup;
}

//RETURN:
// -1:  error occured
//  0:  operation succeeds
int WINAPI SsmGetConfGrpId(int* pnGrpId)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmGetConfGrpId(0x%08lx): ", (unsigned long)pnGrpId);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    //GetConfGrpId(pnGrpId);//Masked by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27

    //+++BEGIN+++ Appended by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    EnterCriticalSection(&Conf.csConfLock);

#ifdef OS_MSWIN
    __try
#endif
    {
        GetConfGrpId(pnGrpId);
    }
#ifdef OS_MSWIN
    __finally
#endif
    {
        LeaveCriticalSection(&Conf.csConfLock);
    }
    //+++END+++ Appended by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27

    APIDEBUG_RETURN_OK  // appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}


//+++start+++ added by xxh for SsmValidateGrpId, 2004.12.28
int WINAPI SsmValidateGrpId(int nGrpId)
{
    int n;
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmValidateGrpId(%d): ", nGrpId);

#endif
    if (!SsmApiIsOpen()) return -1;

    EnterCriticalSection(&Conf.csConfLock);

#ifdef OS_MSWIN
    __try
#endif
    {
        n = ValidateGrpIdEx(nGrpId);
    }
#ifdef OS_MSWIN
    __finally
#endif
    {
        LeaveCriticalSection(&Conf.csConfLock);
    }
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg) DVApiShowINT(n);//Modify by tlg for DS-7500 2012
	#endif
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	
    return n;
}

//+++end+++  added by xxh for SsmValidateGrpId, 2004.12.28

//+++start+++ added by xxh for SetListenVlm, 2005.11.16
int WINAPI SsmSetListenVlmInConf(int ch, int nVlm)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetListenVlmInConf(%d, %d): ", ch, nVlm);

#endif
    if (!SsmApiIsOpen())   return -1;

    if (!ValidateAppCh(ch))  return -1;

    int nBId, nBCh;

    if (nVlm > 6 || nVlm < -7) return -1;

    nBId = pAppCh[ch].nBId;

    nBCh = pAppCh[ch].nBCh;

    //HwDll[nBId].HwSetFlag(nBId, nBCh, 200, nVlm);  //masked by xxh for setcontact in conf, 2008.1.31
    HwDll[nBId].HwSetFlag(nBId, nBCh, 200, nVlm, 0); //added by xxh for setcontact in conf, 2008.1.31
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg)DVApiShowOK(ch);
	#endif
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

    return 0;
}

//+++end+++ added by xxh for SetListenVlm, 2005.11.16


//RETURN:
// -1:  error occured
//  0:  operation succeeds
int WINAPI SsmGetConfGrpCfgInfo(int nGrpId, PWORD pwMaxMember, PWORD pwMaxSpeaker, PWORD pwMaxSpeaking, PWORD pwMaxSilenceTime)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmGetConfGrpCfgInfo(%d,0x%08lx,0x%08lx,0x%08lx,0x%08lx): ", nGrpId, (unsigned long)pwMaxMember, (unsigned long)pwMaxSpeaker, (unsigned long)pwMaxSpeaking, (unsigned long)pwMaxSilenceTime);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    //Masked by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    //if(!GetConfGrpCfgInfo(nGrpId, pwMaxMember, pwMaxSpeaker, pwMaxSpeaking, pwMaxSilenceTime))

    //+++BEGIN+++ Appended by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    BOOL bRet = FALSE;

    EnterCriticalSection(&Conf.csConfLock);

#ifdef OS_MSWIN
    __try
#endif
    {
        bRet = GetConfGrpCfgInfo(nGrpId, pwMaxMember, pwMaxSpeaker, pwMaxSpeaking, pwMaxSilenceTime);
    }
#ifdef OS_MSWIN
    __finally
#endif
    {
        LeaveCriticalSection(&Conf.csConfLock);
    }

    if (!bRet) //+++END+++ Appended by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    {
        APIDEBUG_APPEND_ERRMSG // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    APIDEBUG_RETURN_OK  // appended by cxg,02.20,2002 for API-DEBUG

    return 0;
}

//RETURN:
// -1:  error occured
//  0:  operation succeeds
int WINAPI SsmGetConfGrpInfo(int nGrpId, PWORD pwTotalMember, PWORD pwTotalSpeaker, PWORD pwTotalSpeaking)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmGetConfGrpInfo(%d,0x%08lx,0x%08lx,0x%08lx): ", nGrpId, (unsigned long)pwTotalMember, (unsigned long)pwTotalSpeaker, (unsigned long)pwTotalSpeaking);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    BOOL bRet = FALSE;

    EnterCriticalSection(&Conf.csConfLock);

#ifdef OS_MSWIN
    __try
#endif
    {
        bRet = GetConfGrpInfo(nGrpId, pwTotalMember, pwTotalSpeaker, pwTotalSpeaking);
    }
#ifdef OS_MSWIN
    __finally
#endif
    {
        LeaveCriticalSection(&Conf.csConfLock);
    }

    if (!bRet)
    {
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }

    APIDEBUG_RETURN_OK

    return 0;
}

int WINAPI SsmGetConfGrpMmbrId(int nGrpId, int* pnMmbrId)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmGetConfGrpMmbrId(%d,0x%08lx): ", nGrpId, (unsigned long)pnMmbrId);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    BOOL bRet = FALSE;

    EnterCriticalSection(&Conf.csConfLock);

#ifdef OS_MSWIN
    __try
#endif
    {
        bRet = GetConfGrpMmbrId(nGrpId, pnMmbrId);
    }
#ifdef OS_MSWIN
    __finally
#endif
    {
        LeaveCriticalSection(&Conf.csConfLock);
    }

    if (!bRet)
    {
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }

    APIDEBUG_RETURN_OK

    return 0;
}

int WINAPI SsmGetConfGrpMmbrInfo(int nGrpId, int nMmbrId, int* pnAppCh, PWORD pwJoinMode, PWORD pwIsSpeaking, PDWORD pdwSilenceTime)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmGetConfGrpMmbrInfo(%d,%d,0x%08lx,0x%08lx,0x%08lx,0x%08lx): ", nGrpId, nMmbrId, (unsigned long)pnAppCh, (unsigned long)pwJoinMode, (unsigned long)pwIsSpeaking, (unsigned long)pdwSilenceTime);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    BOOL bRet = FALSE;

    EnterCriticalSection(&Conf.csConfLock);

#ifdef OS_MSWIN
    __try
#endif
    {
        bRet = GetConfGrpMmbrInfo(nGrpId, nMmbrId, pnAppCh, pwJoinMode, pwIsSpeaking, pdwSilenceTime);
    }
#ifdef OS_MSWIN
    __finally
#endif
    {
        LeaveCriticalSection(&Conf.csConfLock);
    }

    if (!bRet)
    {
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }

    APIDEBUG_RETURN_OK

    return 0;
}


//激活动态发言的通道,使其他通道可以听到
BOOL ConfActiveDynamicCh(PCNF_GRP pGrp, PCNF_MMBR pCurMmbr) //add by wangjiang 2003.6.26 for 北邮国轮会议.
{
    int k, n;

    for (k = 0; k < pGrp->wTotalMember; k++)
    {
        PCNF_MMBR p;
        p = &pGrp->pCnfMmbr[pGrp->pnMmbrId[k]];

        if (p->wJoinMode != PLAY_VOICE)
        {
            if (pCurMmbr->pCh == p->pCh) //Add by wangjiang for 修改会议中自己连自己的BUG。2003.3.11
                continue;

            if (!InterLockedLinkFrom(pCurMmbr->pCh, p->pCh)) //如果连接失败, 则断开原来的连接
            {
                for (n = 0; n < k; n++)
                {
                    PCNF_MMBR pn;
                    pn = &pGrp->pCnfMmbr[pGrp->pnMmbrId[n]];

                    if ((pn->wJoinMode != PLAY_VOICE) && (pCurMmbr->pCh != pn->pCh)) //add by wangjiang 2003.6.26 for 北邮国轮会议.
                        InterLockedHwUnLinkFrom(pCurMmbr->pCh, pn->pCh);
                }

                return FALSE;
            }
        }
    }

    pCurMmbr->bIsSpeaking = TRUE;

    pGrp->wTotalSpeaking++;

    //add by wangjiang 2003.6.26 for 北邮国轮会议

    if (pGrp->wTotalSpeaking > MAX_SPEAKING)
        OutputDbgviewMsg("fatal error! Ssm@ConfActiveDynamicCh wTotalSpeaking invalid\n"); //added by xxh for write api to log, 2006.12.14

    //OutputDebugString //masked by xxh for write api to log, 2006.12.14

    return TRUE;
}

//将动态发言的通道退出发言, 其他通道不再听此通道.
void ConfSilenceDynamicCh(PCNF_GRP pGrp, PCNF_MMBR pCurMmbr)
{
    int k;

    for (k = 0; k < pGrp->wTotalMember; k++)
    {
        PCNF_MMBR p;
        p = &pGrp->pCnfMmbr[pGrp->pnMmbrId[k]];

        if (pCurMmbr->pCh == p->pCh) //Add by wangjiang for 修改会议中自己连自己的BUG。2003.3.11
            continue;    //Add by wangjiang for 修改会议中自己连自己的BUG。2003.3.11

        if (p->wJoinMode != PLAY_VOICE)
        {
            InterLockedHwUnLinkFrom(pCurMmbr->pCh, p->pCh);
        }
    }

    pCurMmbr->bIsSpeaking = FALSE;

    pGrp->wTotalSpeaking--;
}

//找出所有10个发言人中能量最小的一个通道, 并返回
PCNF_MMBR ConfFindMinEnergyCh(PCNF_GRP pGrp, PCNF_MMBR pMmbr)
{
    int m;
    PCNF_MMBR pMinMmbr = NULL, pTempMmbr; //added by wangjiang for fix bug 2003.4.28
    DWORD dwMinEnergy = 0xffffffff, dwTempEnergy;

    for (m = 0; m < pGrp->wTotalSpeaker; m++)
    {
        pTempMmbr = &pGrp->pCnfMmbr[pGrp->pnMmbrId[m]];

        if ((!pTempMmbr->bIsSpeaking) || (pTempMmbr->wJoinMode != SPEAKER_DYNAMIC))
            continue;

        dwTempEnergy = pTempMmbr->pCh->BargeInOp.dwCurrentEngy;

        if (dwTempEnergy <= dwMinEnergy)
        {
            dwMinEnergy = dwTempEnergy;
            pMinMmbr = pTempMmbr;
        }
    }

    return pMinMmbr;
}

void ShowDebug(LPSTR lpStr)
{
#if _DEBUG
    OutputDebugString(lpStr);
#endif
}

//add by wangjiang 2002.12.25------end


//add by wangjiang 2003.7.3----begin
BOOL GetConfChInfo(int ch, int * pnGrpId, int * pnMmbrId, PWORD pwJoinMode, PWORD pwIsSpeaking, PDWORD pdwSilenceTime)
{
    //int i, k;
    PCNF_GRP pGrp;
    PCNF_MMBR pCurMmbr;

    //+++BEGIN+++ masked by xxb,for SsmGetConfChInfo pnGrpId error,2004.03.25
    /*
    for(i=0; i<Conf.wTotalConfGroup; i++ )
    {
     pGrp = &Conf.pGrp[Conf.pnGrpId[i]];
     for(k=0; k<pGrp->wTotalMember; k++)
     {
      pCurMmbr = &pGrp->pCnfMmbr[pGrp->pnMmbrId[k]];
      if(pCurMmbr->pCh->nAppCh == ch) //找到通道所对应的会议成员
      {
       if(pnGrpId != NULL)
        *pnGrpId = i;
       if(pnMmbrId != NULL)
        *pnMmbrId = k;
       if(pwJoinMode != NULL)
        *pwJoinMode = pCurMmbr->wJoinMode;
       if(pwIsSpeaking != NULL)
        *pwIsSpeaking = pCurMmbr->bIsSpeaking;
       if(pdwSilenceTime != NULL)
        *pdwSilenceTime = pCurMmbr->dwSilenceTime;
       return TRUE;
      }
     }
    }

    wErrorCode = C_ERROR_INVALID_APPCH;
    wsprintf(szSsmErrMsg,"ch %d is not in the Conference! ", ch);
    return FALSE;
    */
    //+++END+++ masked by xxb,for SsmGetConfChInfo pnGrpId error,2004.03.25

    //+++BEGIN+++ added by xxb,for SsmGetConfChInfo pnGrpId error,2004.03.25
    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!pCh->ConfOp.bEnOpConf
            || pCh->ConfOp.nGrpId == -1
            || pCh->ConfOp.nMemberId == -1)
    {
        wErrorCode = C_ERROR_INVALID_APPCH;
        wsprintf(szSsmErrMsg, "ch %d is not in the Conference! ", ch);
        return FALSE;
    }
    else
    {
        pGrp = &Conf.pGrp[pCh->ConfOp.nGrpId];
        pCurMmbr = &pGrp->pCnfMmbr[pCh->ConfOp.nMemberId];

        if (pnGrpId != NULL)
            *pnGrpId = pCh->ConfOp.nGrpId;

        if (pnMmbrId != NULL)
            *pnMmbrId = pCh->ConfOp.nMemberId;

        if (pwJoinMode != NULL)
            *pwJoinMode = pCurMmbr->wJoinMode;

        if (pwIsSpeaking != NULL)
            *pwIsSpeaking = pCurMmbr->bIsSpeaking;

        if (pdwSilenceTime != NULL)
            *pdwSilenceTime = pCurMmbr->dwSilenceTime / 125; //s

        return TRUE;
    }

    //+++END+++ added by xxb,for SsmGetConfChInfo pnGrpId error,2004.03.25
}

int WINAPI SsmGetConfChInfo(int ch, int * pnGrpId, int * pnMmbrId, PWORD pwJoinMode, PWORD pwIsSpeaking, PDWORD pdwSilenceTime)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmGetConfChInfo(%d,0x%08lx,0x%08lx,0x%08lx,0x%08lx,0x%08lx): ", ch, pnGrpId, pnMmbrId, (unsigned long)pwJoinMode, (unsigned long)pwIsSpeaking, (unsigned long)pdwSilenceTime);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    //Masked by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    //if(!GetConfChInfo(ch, pnGrpId, pnMmbrId, pwJoinMode, pwIsSpeaking, pdwSilenceTime))

    //+++BEGIN+++ Appended by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    BOOL bRet = FALSE;

    EnterCriticalSection(&Conf.csConfLock);

#ifdef OS_MSWIN
    __try
#endif
    {
        bRet = GetConfChInfo(ch, pnGrpId, pnMmbrId, pwJoinMode, pwIsSpeaking, pdwSilenceTime);
    }
#ifdef OS_MSWIN
    __finally
#endif
    {
        LeaveCriticalSection(&Conf.csConfLock);
    }

    if (!bRet) //+++END+++ Appended by xxb,for 电话会议临界区访问产生死锁BUG,2003.11.27
    {
        APIDEBUG_APPEND_ERRMSG // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    APIDEBUG_RETURN_OK  // appended by cxg,02.20,2002 for API-DEBUG

    return 0;
}

//add by wangjiang 2003.7.3----end


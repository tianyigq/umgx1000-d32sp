

//修改记录：
//1、增加连总线失败时从硬件层取错误信息等，标记 //add by wangjiang for fix bug 2003.4.15
//2. by wangjianf 2003.4.26 for 增强总线连接的可靠性
//3、标记added by xxh for open bus, 2003.6.24
//  开放总线，提供与其他卡相连的函数
//4、标记 added by xxh for 混合放音, 2003.6.24
//  支持16路B卡文件混合放音录音的功能

//5、标记by xxh for 传真音量, 2003.8.4
//  传真通道在连接总线时候不支持音量参数
//6、标记：by cqb for 031223 : 修复8B卡无总线跨卡监听时循环放音BUG 2003.12.26
#include "platform/compat.h"

#if defined(OS_MSWIN)
#include <windows.h>
// #define dprintf(fmt, arg...)
#endif

#define _STBUS_CPP

#include "shssm.h"
#include "hwdll.h"
#include "stbusfunc.h"
#include "conf.h"
#define TRACE() \
	do{\
		fprintf(stderr,"%s:%d\n",__FILE__,__LINE__);\
	}while(0);

#ifdef _STBUS_CPP
	CRITICAL_SECTION	csSTBus;	// critical section of ST-bus
#else
	extern CRITICAL_SECTION	csSTBus;	// critical section of ST-bus
#endif
extern BOOL g_bOctExist;
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@ HARDWARE FUNCTION @@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
BOOL GetHwOpBusProcAddr(int totboard, LPSTR errmsg)
{
    int i, ch, tot, tot2, tot3;

    for (i = 0; i < totboard; i++)
    {
        //+++START+++ added by yxh for 16E1 Init, 2004.05.31
        //信令时隙上总线是专对16E1卡的操作，在HwDll里已经有保护
		
        HwDll[i].HwLinkResDsp = (LPFHw_I_II) GetProcAddress(HwDll[i].hDll, "HwLinkResDsp");
		
        if (HwDll[i].HwLinkResDsp == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwLinkResDsp()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        //+++ END +++ added by yxh for 16E1 Init, 2004.05.31
        for (ch = 0, tot = 0, tot2 = 0, tot3 = 0; ch < HwGetMaxCh(i); ch++)// modied by xxb,2001.11.07
        {
            if (HwQueryOp(i, ch, HW_QUERY_OpBus)) tot++;

            if (HwQueryOp(i, ch, HW_QUERY_OpSetLinkFromBusVolume)) tot2++;

            if (HwQueryOp(i, ch, HW_QUERY_OpCTBus)) tot3++; // added by xxb,2001.11.07
        }

        if (tot)
        {
            //+++start+++added by xxh for 混合放音, 2003.6.24
            HwDll[i].HwLinkPlayToBus = (LPFHw_V_IIII) GetProcAddress(HwDll[i].hDll, "HwLinkPlayToBus");

            if (HwDll[i].HwLinkPlayToBus == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwListenToPlay()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            //+++end+++added by xxh for 混合放音, 2003.6.24

            //+++start+++ added by xxh for support shv, 2006.8.30
            HwDll[i].HwSetLinkToBus = (LPFHw_V_IIII) GetProcAddress(HwDll[i].hDll, "HwSetLinkToBus");

            if (HwDll[i].HwSetLinkToBus == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwSetLinkToBus()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            //+++end+++  added by xxh for support shv, 2006.8.30

            HwDll[i].HwLinkToBus = (LPFHw_V_IIII) GetProcAddress(HwDll[i].hDll, "HwLinkToBus");

            if (HwDll[i].HwLinkToBus == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwLinkToBus()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwLinkBusToG729 = (LPFHw_V_II) GetProcAddress(HwDll[i].hDll, "HwLinkBusToG729");

            if (HwDll[i].HwLinkBusToG729 == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwLinkBusToG729()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwUnLinkToBus = (LPFHw_V_IIII) GetProcAddress(HwDll[i].hDll, "HwUnLinkToBus");

            if (HwDll[i].HwUnLinkToBus == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwUnLinkToBus()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

//   HwDll[i].HwLinkFromBus = (LPFHw_V_IIII) GetProcAddress(HwDll[i].hDll, "HwLinkFromBus"); // masked by cxg,02.20,2002 for API-DEBUG
            HwDll[i].HwLinkFromBus = (LPFHw_B_IIII) GetProcAddress(HwDll[i].hDll, "HwLinkFromBus"); // appended by cxg,02.20,2002 for API-DEBUG

            if (HwDll[i].HwLinkFromBus == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwLinkFromBus()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

//   HwDll[i].HwUnLinkFromBus = (LPFHw_V_IIII) GetProcAddress(HwDll[i].hDll, "HwUnLinkFromBus"); // masked by cxg,02.20,2002 for API-DEBUG
            HwDll[i].HwUnLinkFromBus = (LPFHw_B_IIII) GetProcAddress(HwDll[i].hDll, "HwUnLinkFromBus"); // appended by cxg,02.20,2002 for API-DEBUG

            if (HwDll[i].HwUnLinkFromBus == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwUnLinkFromBus()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            /*LPFLTM_I_IIII  LTM_Join;
            LPFLTM_I_IIII  LTM_Exit;
            LPFLTM_V_IIIIpV  LTM_Connect;
            LPFLTM_V_IIII  LTM_CheckOut;
            */
            // modifyed by xxb, for 会议放背景音成员可听可不听,2004.12.08
            HwDll[i].LTM_Join = (LPFLTM_I_IIWII) GetProcAddress(HwDll[i].hDll, "LTM_Join"); // appended by cxg,02.20,2002 for API-DEBUG

            if (HwDll[i].LTM_Join == NULL)
            {
                wsprintf(errmsg, "Init error: \"LTM_Join()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].LTM_Exit = (LPFLTM_I_IIII) GetProcAddress(HwDll[i].hDll, "LTM_Exit"); // appended by cxg,02.20,2002 for API-DEBUG

            if (HwDll[i].LTM_Exit == NULL)
            {
                wsprintf(errmsg, "Init error: \"LTM_Exit()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
			
            HwDll[i].LTM_Connect = (LPFLTM_I_IIIIpVpVBB) GetProcAddress(HwDll[i].hDll, "LTM_Connect"); // appended by cxg,02.20,2002 for API-DEBUG

            if (HwDll[i].LTM_Connect == NULL)
            {
                wsprintf(errmsg, "Init error: \"LTM_Connect()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].LTM_CheckOut = (LPFLTM_V_IIII) GetProcAddress(HwDll[i].hDll, "LTM_CheckOut"); // appended by cxg,02.20,2002 for API-DEBUG

            if (HwDll[i].LTM_CheckOut == NULL)
            {
                wsprintf(errmsg, "Init error: \"LTM_CheckOut()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }

        if (tot2)
        {
            HwDll[i].HwSetLinkFromBusVolume = (LPFHw_B_IIIII) GetProcAddress(HwDll[i].hDll, "HwSetLinkFromBusVolume");

            if (HwDll[i].HwSetLinkFromBusVolume == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwSetLinkFromBusVolume()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

        }

////////////////////////////////////////////////////////////////////////////////////////////
        // added by xxb,2001.11.07
        if (tot3)
        {
            HwDll[i].HwGetSlotNum = (LPFHw_dW_I) GetProcAddress(HwDll[i].hDll, "HwGetSlotNum");

            if (HwDll[i].HwGetSlotNum == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetSlotNum()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwCont812Resistor = (LPFHw_dW_I) GetProcAddress(HwDll[i].hDll, "HwCont812Resistor");

            if (HwDll[i].HwCont812Resistor == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwCont812Resistor()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }
        else
        {
            HwDll[i].HwGetSlotNum = NULL;
            HwDll[i].HwCont812Resistor = NULL;
        }

        // added by xxb,2001.11.07
////////////////////////////////////////////////////////////////////////////////////////////
    }

    return TRUE;
}



//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@ BUS SCHEDULER @@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

BOOL InitBusChRes(void)
{
    int tot = 0, k;
    PBUS_OP p;
    PCH_INFO pCh;
    int i;

    for (i = 0; i < Cfg.nTotalBoards; i++)
    {
        if (Board[i].nState != BS_USABLE) continue;

        for (int ch = 0; ch < Board[i].nMaxBoardCh; ch++)
        {
            pCh = &Board[i].pCh[ch];
            p = &pCh->BusOp;

            p->bEnHwOpBus = HwQueryOp(i, ch, HW_QUERY_OpBus);
            p->bEnHwOpSetLinkFromVlm = HwQueryOp(i, ch, HW_QUERY_OpSetLinkFromBusVolume);

            p->nFromSpeaker = -1;

            p->nSpeakerVlm = 0;

            //+++start+++added by xxh for 传真音量, 2003.8.4

            if (pCh->nHwChType != SOFTFAX_CH)
                p->nDefaultSpeakerVlm = HwDll[i].HwGetSpeakVolume(i, ch);//add by wangjiang for 10楼设置总线连接音量 2003.7.23
            else
                p->nDefaultSpeakerVlm = 0;

            //+++start+++added by xxh for 传真音量, 2003.8.4

            p->nTotListener = 0;

            //for(int k=0; k<MAX_LISTENER; k++) p->nListenerCh[k] = -1;//masked by xxh for 电话会议最大listener, 2003.6.24
            //+++start+++added by xxh for 电话会议最大listener, 2003.6.24
            p->pnListenerCh = (int *)GlobalAlloc(GMEM_FIXED | GMEM_ZEROINIT, sizeof(int) * Conf.wMaxListener);

            if (p->pnListenerCh == NULL)
            {
                wsprintf(szSsmErrMsg, "Alloc space fail!");
#ifdef SHP_A3_TRACE
                APIDEBUG_PROLOG();
				*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
                APIDEBUG_APPEND_ERRMSG
#endif
				return FALSE;
            }

            for (k = 0; k < Conf.wMaxListener; k++) p->pnListenerCh[k] = -1;

            //+++end+++added by xxh for 电话会议最大listener, 2003.6.24

            //+++begin+++ added by xxb, for SsmClearChBusLink, 2005.02.02
            p->nTotChS = 0;

            p->pnChS = (int *)GlobalAlloc(GMEM_FIXED | GMEM_ZEROINIT, sizeof(int) * Conf.wMaxListener);

            if (p->pnChS == NULL)
            {
                GlobalFree(p->pnListenerCh);
                wsprintf(szSsmErrMsg, "Alloc space fail!");
#ifdef SHP_A3_TRACE
                APIDEBUG_PROLOG();
				*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
                APIDEBUG_APPEND_ERRMSG
#endif
				return FALSE;
            }

            for (k = 0; k < Conf.wMaxListener; k++) p->pnChS[k] = -1;

            //+++end+++ added by xxb, for SsmClearChBusLink, 2005.02.02

            if (p->bEnHwOpBus)
            {
                p->nToBusCh = tot++;
                p->nST = p->nToBusCh / 32;
                p->nTs = p->nToBusCh % 32;
                HwDll[i].HwLinkToBus(i, ch, p->nST, p->nTs);

                //+++start+++added by xxh for 混合放音, 2003.6.24

                if (pCh->nHwChType == REC_CH)
                {
                    p->nPlayToBusCh = p->nToBusCh + Cfg.nMaxAppCh;
                    p->nPlayST = p->nPlayToBusCh / 32;
                    p->nPlayTs = p->nPlayToBusCh % 32;
                    HwDll[i].HwLinkPlayToBus(i, ch, p->nPlayST, p->nPlayTs);
                }

                //+++end+++added by xxh for 混合放音, 2003.6.24
                p->nBindCh   = -1; //added by xxh for support shv, 2006.8.30

                p->nToBusChForVox = -1; //added by xxh for support shv, 2006.8.30
            }
        }

        if (HwDll[i].HwLinkBusToG729) //保护HwLinkBusToG729指针
            HwDll[i].HwLinkBusToG729(i, tot);

    }
#ifndef S905X_LINUX
    //+++START+++ added by yxh for 16E1 Init, 2004.05.28
    //信令时隙上下总线
    for (i = 0; i < Cfg.nTotalBoards; i++)  //用于DST卡
    {
        if (Board[i].nState != BS_USABLE) continue;

        tot += HwDll[i].HwLinkResDsp(i, tot);
    }

    //+++ END +++ added by yxh for 16E1 Init, 2004.05.28
#endif
    InitializeCriticalSection(&csSTBus);

	return TRUE;
}

void CloseBusChRes(void)
{
    DeleteCriticalSection(&csSTBus);
}


//+++start+++added by xxh for 混合放音, 2003.6.24
BOOL ValidateRecCh(PCH_INFO pCh)
{
    if (pCh->nHwChType != REC_CH)
    {
        wsprintf(szSsmErrMsg, "Channel %d is not REC_CH", pCh->nAppCh);
#ifdef SHP_A3_TRACE 
		APIDEBUG_PROLOG();
        *DbgApiCh = pCh->nAppCh; //added by xxh for write api to log, 2006.12.19
        APIDEBUG_APPEND_ERRMSG
#endif
        return FALSE;
    }
    else
        return TRUE;
}

//+++start+++added by xxh for 混合放音, 2003.6.24

BOOL QueryOpBus(PCH_INFO pCh)
{
    PBUS_OP p = &pCh->BusOp;

    if (!p->bEnHwOpBus)
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Bus operation not supported!");
#ifdef SHP_A3_TRACE 
		APIDEBUG_PROLOG();
        *DbgApiCh = pCh->nAppCh; //added by xxh for write api to log, 2006.12.19
        APIDEBUG_APPEND_ERRMSG
#endif
    }

    return p->bEnHwOpBus;
}

BOOL ValidateLinkToVlm(int nVolume)
{
    if (nVolume < -7 || nVolume > 6)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Invalid parameter: link-to-bus Volume=%d out of range!", nVolume);
#ifdef SHP_A3_TRACE 
		APIDEBUG_PROLOG();
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        APIDEBUG_APPEND_ERRMSG
#endif
        return FALSE;
    }

    return TRUE;
}

BOOL SetSpeakerVolume(PCH_INFO pCh, int nMixerVolume)
{
    pCh->BusOp.nSpeakerVlm = nMixerVolume;
    return TRUE;
}



BOOL InterLockedLinkFrom(PCH_INFO pChS, PCH_INFO pChL)
{
    PBUS_OP pS = &pChS->BusOp;
    PBUS_OP pL = &pChL->BusOp;

    char szErr[100];  //add by wangjiang for fix bug 2003.4.15

    EnterCriticalSection(&csSTBus);

    if (pChL->nBoardModel == SSM_SHT_8A_PCI
            || pChS->nBoardModel == SSM_SHT_8A_PCI
            || pChL->nBoardModel == SSM_SHT_8B_PCI
            || pChS->nBoardModel == SSM_SHT_8B_PCI
            //+++START+++added by gaoliang for SC-1506 5010驱动,在4b/USB板卡上将外线模块作模拟录音模块用，0通道监听0通道有很大噪音2008/08/12
            || pChL->nBoardModel == SSM_SHT_XA_USB
            || pChS->nBoardModel == SSM_SHT_XA_USB
            //+++END+++added by gaoliang for SC-1506  5010驱动,在4b/USB板卡上将外线模块作模拟录音模块用，0通道监听0通道有很大噪音2008/08/12
			//+++start+++ added by netwolf for SHF,2010.12.03
			|| pChL->nBoardModel == SSM_SHF_4D_PCI
			|| pChS->nBoardModel == SSM_SHF_4D_PCI
			//+++ end +++ added by netwolf for SHF,2010.12.03
       )
    {
        if (pChL->nBId == pChS->nBId)
        {
            
			if(!HwDll[pChL->nBId].HwLinkFromBus(pChL->nBId, pChL->nBCh, pChS->nBId, pChS->nBCh))//appended by wangjiang 2002.1.22
			{
				LeaveCriticalSection(&csSTBus);
				return FALSE;
			}
			
            if (pL->bEnHwOpSetLinkFromVlm)
                HwDll[pChL->nBId].HwSetLinkFromBusVolume(pChL->nBId, pChL->nBCh, pChS->nBId, pChS->nBCh, pS->nSpeakerVlm);
			if(	pChL->nBoardModel == SSM_SHF_4D_PCI
				|| pChS->nBoardModel == SSM_SHF_4D_PCI)
			{
				if(pChL->nHwChType == SOFTFAX_CH || pChS->nHwChType == SOFTFAX_CH)
					pL->nBindCh = pChS->nBCh;

				Sleep(16);	//4D卡有三选一开关，linkfrom操作会导致放音停止事件抛出，为避免后续启动的放音被莫名停止，这里需要延时！DS-8752
			}
        }

    }//+++END+++ Added by xxb,for 跨卡监听时听到本卡通道的声音,2003.3.27
    else if
	//+++start+++ added by fw for SC-1654, 修正linktwoch的逻辑,2010.3.23
	(pChL->nBoardModel != SSM_ATP_24A_PCI
	&& pChS->nBoardModel != SSM_ATP_24A_PCI
	&& pChL->nBoardModel != SSM_DST_24B_PCI
	&& pChS->nBoardModel != SSM_DST_24B_PCI)
	//+++end+++ added by fw for SC-1654, 修正linktwoch的逻辑,2010.3.23
    {
        //appended by cqb for 跨卡监听,不接总线时(BusPlayListen = 0),有嘀嘀噪音 , 2003.11.17
        if (!(pChL->nBId != pChS->nBId && !Cfg.nBusPlayListen))
        {
            if (!HwDll[pChL->nBId].HwLinkFromBus(pChL->nBId, pChL->nBCh, pS->nST, pS->nTs)) //这里代码有疑问，很危险
            {
                wErrorCode = C_ERROR_RESOURCE_USEUP;
                wsprintf(szSsmErrMsg, "HwLinkFromBus() on Ch=%d failed!", pChL->nAppCh);
                HwGetErrMsg(pChL->nBId, szErr);
                strcat(szSsmErrMsg, szErr);
#ifdef SHP_A3_TRACE
                APIDEBUG_PROLOG();
				//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
				//*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
                //APIDEBUG_APPEND_ERRMSG
				//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
				//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
				*DbgApiCh = pChL->nAppCh; 
                APIDEBUG_APPEND_ERRMSG_EX(pChS->nAppCh);
				//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#endif
                LeaveCriticalSection(&csSTBus);
                return FALSE;
            }

            if (pL->bEnHwOpSetLinkFromVlm)
            {
                if (!HwDll[pChL->nBId].HwSetLinkFromBusVolume(pChL->nBId, pChL->nBCh, pS->nST, pS->nTs, pS->nSpeakerVlm))
                {
                    HwDll[pChL->nBId].HwUnLinkFromBus(pChL->nBId, pChL->nBCh, pS->nST, pS->nTs);

                    wErrorCode = C_ERROR_INVALID_PARAMETER;
                    wsprintf(szSsmErrMsg, "HwSetLinkFromBusVolume() on Ch=%d failed!", pChL->nAppCh);

                    HwGetErrMsg(pChL->nBId, szErr);
                    strcat(szSsmErrMsg, szErr);
#ifdef SHP_A3_TRACE
                    APIDEBUG_PROLOG();
					//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
					//*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
                    //APIDEBUG_APPEND_ERRMSG
					//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
					//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
					*DbgApiCh = pChL->nAppCh; 
					APIDEBUG_APPEND_ERRMSG_EX(pChS->nAppCh);
					//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#endif
                    LeaveCriticalSection(&csSTBus);
                    return FALSE;
                }
            }

			Sleep(16); //大部分老的数字卡有三选一开关，linkfrom操作会导致放音停止事件抛出，为避免后续启动的放音被莫名停止，这里需要延时！DS-8752

        } // appended by cqb for 031114 : 跨卡监听,不接总线时(BusPlayListen = 0),有嘀嘀噪音 , 2003.11.17
    }

// LeaveCriticalSection(&csSTBus);
    //--END-- appended by cxg for SHT-8A/PCI, 09.29,2001

    //masked by xxh for 电话会议最大listener, 2003.6.24
    //if(pS->nTotListener < MAX_LISTENER-1) pS->nListenerCh[pS->nTotListener++] = pChL->nAppCh;
    //added by xxh for 电话会议最大listener, 2003.6.24
    if (pS->nTotListener < Conf.wMaxListener - 1) pS->pnListenerCh[pS->nTotListener++] = pChL->nAppCh;

    //+++begin+++ added by xxb, for SsmClearChBusLink, 2005.02.02
    if (pL->nTotChS < Conf.wMaxListener - 1) pL->pnChS[pL->nTotChS++] = pChS->nAppCh;

	pL->nFromSpeaker = pChS->nAppCh;
	
    LeaveCriticalSection(&csSTBus);

    //+++end+++ added by xxb, for SsmClearChBusLink, 2005.02.02

    return TRUE;
}

BOOL InterLockedHwUnLinkFrom(PCH_INFO pChS, PCH_INFO pChL)
{
    PBUS_OP pS = &pChS->BusOp;
    PBUS_OP pL = &pChL->BusOp;
	char szErr[100];

    EnterCriticalSection(&csSTBus);	//SC-4546 总线操作保护,也要保护变量更新和InterLockedLinkFrom保持一致！！。


    if (pChL->nBoardModel == SSM_SHT_8A_PCI
            || pChS->nBoardModel == SSM_SHT_8A_PCI
            || pChL->nBoardModel == SSM_SHT_8B_PCI
            || pChS->nBoardModel == SSM_SHT_8B_PCI
            //+++START+++added by gaoliang for SC-1506 5010驱动,在4b/USB板卡上将外线模块作模拟录音模块用，0通道监听0通道有很大噪音2008/08/12
            || pChL->nBoardModel == SSM_SHT_XA_USB
            || pChS->nBoardModel == SSM_SHT_XA_USB
            //+++END+++added by gaoliang for SC-1506 5010驱动,在4b/USB板卡上将外线模块作模拟录音模块用，0通道监听0通道有很大噪音2008/08/12
			//+++start+++ added by netwolf for SHF,2010.12.03
            || pChL->nBoardModel == SSM_SHF_4D_PCI
            || pChS->nBoardModel == SSM_SHF_4D_PCI
			//+++ end +++ added by netwolf for SHF,2010.12.03
       )
    {
        if (pChL->nBId == pChS->nBId)
		{
            if(!HwDll[pChL->nBId].HwUnLinkFromBus(pChL->nBId, pChL->nBCh, pChS->nBId, pChS->nBCh))
			{
				wErrorCode = C_ERROR_RESOURCE_USEUP;
                wsprintf(szSsmErrMsg, "HwUnLinkFromBus() on Ch=%d failed!", pChL->nAppCh);
                HwGetErrMsg(pChL->nBId, szErr);
                strcat(szSsmErrMsg, szErr);
#ifdef SHP_A3_TRACE
                APIDEBUG_PROLOG();
				*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
                APIDEBUG_APPEND_ERRMSG
#endif
				LeaveCriticalSection(&csSTBus);
                return FALSE;
			}
			if(pChL->nBoardModel == SSM_SHF_4D_PCI || pChS->nBoardModel == SSM_SHF_4D_PCI)
			{
				pL->nBindCh = -1;
			}
		}
    }
    else if(pChL->nBoardModel != SSM_ATP_24A_PCI
	&& pChS->nBoardModel != SSM_ATP_24A_PCI
	&& pChL->nBoardModel != SSM_DST_24B_PCI
	&& pChS->nBoardModel != SSM_DST_24B_PCI)
    {
        if (!(pChL->nBId != pChS->nBId && !Cfg.nBusPlayListen)) // appended by cqb for 16路模拟卡跨卡监听BUG , 2004.07.30
        {
            if(!HwDll[pChL->nBId].HwUnLinkFromBus(pChL->nBId, pChL->nBCh, pS->nST, pS->nTs))
			{
				wErrorCode = C_ERROR_RESOURCE_USEUP;
                wsprintf(szSsmErrMsg, "HwUnLinkFromBus() on Ch=%d failed!", pChL->nAppCh);
                HwGetErrMsg(pChL->nBId, szErr);
                strcat(szSsmErrMsg, szErr);
#ifdef SHP_A3_TRACE
                APIDEBUG_PROLOG();
				*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
                APIDEBUG_APPEND_ERRMSG
#endif
				LeaveCriticalSection(&csSTBus);
                return FALSE;
			}
        }
    }


	//+++start+++	added by xxh for SC-2198, 2009.8.3
    int i, k;
    for (k = 0; k < pS->nTotListener; k++) if (pS->pnListenerCh[k] == pChL->nAppCh) break;
    for (i = k; i < pS->nTotListener; i++) pS->pnListenerCh[i] = pS->pnListenerCh[i+1];

    pS->nTotListener--;

    pS->pnListenerCh[pS->nTotListener] = -1;

    for (k = 0; k < pL->nTotChS; k++) if (pL->pnChS[k] == pChS->nAppCh) break;

    for (i = k; i < pL->nTotChS; i++) pL->pnChS[i] = pL->pnChS[i+1];

    pL->nTotChS--;
	if (pL->nTotChS > 0)
	pL->nFromSpeaker = pL->pnChS[0];
	else 
		pL->nFromSpeaker = -1;
	//+++end+++		added by xxh for SC-2198, 2009.8.3


    LeaveCriticalSection(&csSTBus);

	return TRUE;
}


//++++START++++ appended by cxg,02.20,2002 for API-DEBUG
//PARAMETERS:
// pChL: listener channel
BOOL ValidateLinkFrom(PCH_INFO pChL)
{
    if (pChL->BusOp.nTotChS > 0) // pChL is listening to someone channel
    {
		wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Ch=%d already listening to Ch=%d!", pChL->nAppCh, pChL->BusOp.pnChS[0]);
#ifdef SHP_A3_TRACE 
		APIDEBUG_PROLOG();
		*DbgApiCh = pChL->nAppCh; //added by xxh for write api to log, 2006.12.19
		APIDEBUG_APPEND_ERRMSG
#endif
		return FALSE;
	}
    else if (pChL->ConfOp.nGrpId != -1) // pChL is already in a conference group
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Ch2=%d already in ConfGrp_%d!", pChL->nAppCh, pChL->ConfOp.nGrpId);
#ifdef SHP_A3_TRACE 
		APIDEBUG_PROLOG();
        *DbgApiCh = pChL->nAppCh; //added by xxh for write api to log, 2006.12.19
        APIDEBUG_APPEND_ERRMSG
#endif
		return FALSE;
    }
	
    return TRUE;
}

//++++END++++ appended by cxg,02.20,2002 for API-DEBUG

//+++start+++ added by xxh for 10f fax
void SetFaxOp(PCH_INFO pCh1, PCH_INFO pCh2)
{
    PCH_INFO pCh;
	PCH_INFO pChF;
    int nBId, nBCh;
    LONG lFlag;
    UCHAR uc;

    if (pCh1->nHwChType == SOFTFAX_CH && pCh2->nHwChType == SOFTFAX_CH) return; //added by xxh for fax to fax, 2008.3.24

    if (pCh1->nHwChType == SOFTFAX_CH) 
	{
		pCh		= pCh2;
		pChF	= pCh1;
	}
	else if (pCh2->nHwChType == SOFTFAX_CH) 
	{
		pCh		= pCh1;
		pChF	= pCh2;
	}
    else return;

    nBId = pCh->nBId;

    nBCh = pCh->nBCh;

    if (pChF->FaxOp.bOpShutEcho) //目前16B卡存在DTMF切音问题，传真过程中需开启回波，16C卡已经改进
    {
        if (!pCh->AdpFltrOp.bCurAdaptiveFilterState) HwSwitchAdaptiveFilter(nBId, nBCh, TRUE); //开启回波
    }
    else	//16C XXE/Fax 其他传真卡需要关闭回拨尤其是E系列
    {
        if (pCh->AdpFltrOp.bCurAdaptiveFilterState)
		{
			HwSwitchAdaptiveFilter(nBId, nBCh, FALSE); //关闭回波和去直流
			pChF->FaxOp.nEchoFlag = 1;
			pCh->AdpFltrOp.bCurAdaptiveFilterState = FALSE;
		}
		pCh->AdpFltrOp.bTalkWithFax = TRUE;	//该通道已经和传真通道talk，For E Card.
    }

    HwDll[nBId].HwGetFlag(nBId, nBCh, F_ClearInVoiceOnRcvDtmf, &lFlag);

    if (lFlag)
    {
        pCh->FaxOp.nClearInVoiceOnRxDT = lFlag;
        uc = 0;
        HwSendMsgToSys(DLLCMD_SetClearInVoiceOnRcvDtmf,
                       pCh->nBId,
                       (UCHAR)pCh->nBCh,
                       sizeof(UCHAR),
                       (PUCHAR)&uc,
                       NULL);
    }
}

void ResetFaxOp(PCH_INFO pCh1, PCH_INFO pCh2)
{
    PCH_INFO pCh;
	PCH_INFO pChF;
    int nBId, nBCh;
    UCHAR uc;

    if (pCh1->nHwChType == SOFTFAX_CH && pCh2->nHwChType == SOFTFAX_CH) return; //added by xxh for fax to fax, 2008.3.24

    if (pCh1->nHwChType == SOFTFAX_CH)  
	{
		pCh		= pCh2;
		pChF	= pCh1; 
	}
    else if (pCh2->nHwChType == SOFTFAX_CH) 
	{
		pCh		= pCh1;
		pChF	= pCh2;	
	}
    else return;

    nBId = pCh->nBId;
    nBCh = pCh->nBCh;
	if(pChF->FaxOp.nEchoFlag == 1)
	{
		pCh->AdpFltrOp.bCurAdaptiveFilterState = TRUE;
		HwSwitchAdaptiveFilter(nBId, nBCh, pCh->AdpFltrOp.bCurAdaptiveFilterState);
		pChF->FaxOp.nEchoFlag = -1;
	}
	pCh->AdpFltrOp.bTalkWithFax = FALSE;	//该通道和传真通道断开，For E Card.

    if (pCh->FaxOp.nClearInVoiceOnRxDT != 100)
    {
        uc = (UCHAR)pCh->FaxOp.nClearInVoiceOnRxDT;
        HwSendMsgToSys(DLLCMD_SetClearInVoiceOnRcvDtmf,
                       pCh->nBId,
                       (UCHAR)pCh->nBCh,
                       sizeof(UCHAR),
                       (PUCHAR)&uc,
                       NULL);
    }

    pCh->FaxOp.nClearInVoiceOnRxDT = 100;
}

//+++end+++  added by xxh for 10f fax



//++++START++++ appended by wangjianf 2003.4.26 for 增强总线连接的可靠性
//PARAMETERS:
// pChS: Speaker channel
// pChL: listener channel
BOOL ValidateLinkFromEx(PCH_INFO pChS, PCH_INFO pChL)
{
    int i;
	
    if (pChS->BusOp.nTotListener > 0)
	{
        for (i = 0; i < pChS->BusOp.nTotListener; i++)
		{
            //if(pChS->BusOp.nListenerCh[i] == pChL->nAppCh)//masked by xxh for 电话会议最大listener, 2003.6.24
            if (pChS->BusOp.pnListenerCh[i] == pChL->nAppCh)//added by xxh for 电话会议最大listener, 2003.6.24
			{
				wErrorCode = C_ERROR_OP_UNOPENED;
				wsprintf(szSsmErrMsg, "Ch=%d already listening to Ch=%d!", pChL->nAppCh, pChS->nAppCh);
#ifdef SHP_A3_TRACE 
				APIDEBUG_PROLOG();
				*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
				APIDEBUG_APPEND_ERRMSG
#endif
					return FALSE;
			}
		}
	}
	
    return TRUE;
}


BOOL ValidateUnLinkFromEx(PCH_INFO pChS, PCH_INFO pChL)
{
    int i;
	
    if (pChS->BusOp.nTotListener > 0)
    {
        for (i = 0; i < pChS->BusOp.nTotListener; i++)
        {
            //if(pChS->BusOp.nListenerCh[i] == pChL->nAppCh)//masked by xxh for 电话会议最大listener, 2003.6.24
            if (pChS->BusOp.pnListenerCh[i] == pChL->nAppCh)//added by xxh for 电话会议最大listener, 2003.6.24
            {
                return TRUE;
            }
        }
    }
	
    wErrorCode = C_ERROR_OP_UNOPENED;
	
    wsprintf(szSsmErrMsg, "Ch=%d is not listening to Ch=%d!", pChL->nAppCh, pChS->nAppCh);
#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
	//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    //*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
    //APIDEBUG_APPEND_ERRMSG
	//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	*DbgApiCh = pChL->nAppCh; 
    APIDEBUG_APPEND_ERRMSG_EX(pChS->nAppCh);
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#endif
    return FALSE;
}

//++++END++++ appended by wangjianf 2003.4.26 for 增强总线连接的可靠性

void record_listen(int nBId, int nBCh, LPBYTE pBuf, DWORD dwSize);
//PARAMETERS:
// pChS: speaker channel
// pChL: listener channel
//RETURN:
// FALSE: error occured.
// TRUE: operation succeeds
BOOL LinkTwoCh(PCH_INFO pChS, int nVolume1, PCH_INFO pChL)
{
    PBUS_OP pS = &pChS->BusOp;
    PBUS_OP pL = &pChL->BusOp;

    if (((pChL->nBoardModel == SSM_SHT_8A_PCI
            || pChS->nBoardModel == SSM_SHT_8A_PCI
            || pChL->nBoardModel == SSM_SHT_8B_PCI
            || pChS->nBoardModel == SSM_SHT_8B_PCI
            || pChL->nBoardModel == SSM_SHT_XA_USB //added by mengjin for USB混音,2005.6.10
            || pChS->nBoardModel == SSM_SHT_XA_USB //added by mengjin for USB混音,2005.6.10
			//+++start+++ added by netwolf for SHF,2010.12.03
            || pChL->nBoardModel == SSM_SHF_4D_PCI
            || pChS->nBoardModel == SSM_SHF_4D_PCI
			//+++ end +++ added by netwolf for SHF,2010.12.03
            || !Cfg.nBusPlayListen) && pChL->nBId != pChS->nBId)  // appended by cxg,02.20,2002 for API-DEBUG
            || pChL->nBoardModel == SSM_ATP_24A_PCI
            || pChS->nBoardModel == SSM_ATP_24A_PCI
			|| pChL->nBoardModel == SSM_DST_24B_PCI	//added by wangfeng for DST-24B Release, 2009.06.09
			|| pChS->nBoardModel == SSM_DST_24B_PCI	//added by wangfeng for DST-24B Release, 2009.06.09
			)
    {
		//+++start+++ added by netwolf for SHF Fax通道不能与其他卡相连
		if((pChL->nBoardModel == SSM_SHF_4D_PCI && pChL->nHwChType == SOFTFAX_CH 
            || pChS->nBoardModel == SSM_SHF_4D_PCI && pChS->nHwChType == SOFTFAX_CH)
			&& pChL->nBId != pChS->nBId
			)
		{
            wErrorCode = C_ERROR_UNSUPPORTED_OP;
            wsprintf(szSsmErrMsg, "Operation not supported! SHF's Fax channel can't link with other card's channel");
#ifdef SHP_A3_TRACE
			APIDEBUG_PROLOG();
			//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
            //*DbgApiCh = -1;
            //APIDEBUG_APPEND_ERRMSG
			//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
			//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
			*DbgApiCh = pChL->nAppCh; 
            APIDEBUG_APPEND_ERRMSG_EX(pChS->nAppCh);
			//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

#endif
            return FALSE;
		}  //疑问;这里条件写的很混乱
		//+++ end +++ added by netwolf for SHF Fax通道不能与其他卡相连
		
#define HW_BUF_SIZE 768
        PREC_OP pRec = &pChS->RecOp;
        PPLAY_OP pPlay = &pChL->PlayOp;

        if (pPlay->nType != PLAY_NULL)
        {
            wErrorCode = C_ERROR_UNSUPPORTED_OP;
            wsprintf(szSsmErrMsg, "Operation not supported! ListenerCh=%d is playing.", pChL->nAppCh);
#ifdef SHP_A3_TRACE
			APIDEBUG_PROLOG();
			//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
            //*DbgApiCh = -1;
            //APIDEBUG_APPEND_ERRMSG
			//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
			//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
			*DbgApiCh = pChL->nAppCh; 
            APIDEBUG_APPEND_ERRMSG_EX(pChS->nAppCh);
			//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

#endif
            return FALSE;
        }

        //无总线通道监听
        DWORD dwPlayStartOffset;

        int nCodec;
		//+++start+++added by yy for SC-5825, 2011.01.26
		DWORD dwDataLen;
		
		if (pRec->bSaveToFileOnBargin)
		{
			if (!pRec->bBarginDetected) dwDataLen = 0;
			else dwDataLen = pRec->dwRecordedDataLen + HwGetRecordedLen(pChS->nBId, pChS->nBCh) - pRec->dwRecordDataNoUsed;
		}
		else
			dwDataLen = pRec->dwRecordedDataLen + HwGetRecordedLen(pChS->nBId, pChS->nBCh);
		
		pRec->dwRecTime=CalculateDataTime(pRec->nCodec, dwDataLen, &pChS->PlayOp);
		//+++end+++added by yy for SC-5825, 2011.01.26
			
        if (pRec->nRecType == REC_NULL && !pChS->RecMdlOp.bIsPrerecording)
        {
            PRECMDL_OP pRecCh = &pChS->RecMdlOp;

            if (pRecCh->bEnSsmOpPrerecord && pRecCh->bEnPrerecordProc)
            {
                pRec->dwRecordedDataLen = 0L;
                pRec->nCodec = pRecCh->nPrerecordCodec;
                //pRec->nTrans = TRANS_OFF; masked by jyp for SC-4865, 在HwDll中进行内部格式转换

				/*
                if ((GSM == pRec->nCodec) || ((MP3 == pRec->nCodec) && !pRec->bEnMp3Rec))
                    pRec->dwSysRecBufSize = (Cfg.dwRecBufSize / 16000) * 16000;
                else
                    pRec->dwSysRecBufSize = Cfg.dwRecBufSize;
				*/
				Set_RecOp_dwSysRecBufSize(pRec);

                if (pRec->nCodec == A_LAW)
                {
                    memset(pRec->puRecBuf, 0xdd, pRec->dwSysRecBufSize);
                    memset(pPlay->puListenBuf, 0xdd, pRec->dwSysRecBufSize);
                }
                else if (pRec->nCodec == U_LAW ||
                         pRec->nCodec == GSM   ||
                         (pRec->nCodec == MP3 && !pRec->bEnMp3Rec))
                {
                    memset(pRec->puRecBuf, 0xff, pRec->dwSysRecBufSize);
                    memset(pPlay->puListenBuf, 0xff, pRec->dwSysRecBufSize);
                }
                else if (pRec->nCodec == ADPCM)
                {
                    memset(pRec->puRecBuf, 0x0, pRec->dwSysRecBufSize);
                    memset(pPlay->puListenBuf, 0x0, pRec->dwSysRecBufSize);
                }

                if ((pRec->nCodec == GSM) &&
                        !pRec->bEnGsmRec &&
                        (Cfg.nGsmCodecEnable & 0x1))
                {
                    HwStartRecord(pChS->nBId, pChS->nBCh, pRec->puRecBuf, pRec->dwSysRecBufSize, 0L, 7);
                }
                else if (pRec->nCodec == MP3)
                {
                    if (pRec->bEnMp3Rec)
                    {
                        HwStartRecord(pChS->nBId, pChS->nBCh, pRec->puRecBuf, pRec->dwSysRecBufSize, 0L, MP3);
                    }
                    else
                    {
                        HwStartRecord(pChS->nBId, pChS->nBCh, pRec->puRecBuf, pRec->dwSysRecBufSize, 0L, 7);
                    }
                }
                else
                {
                    HwStartRecord(pChS->nBId, pChS->nBCh, pRec->puRecBuf, pRec->dwSysRecBufSize, 0L, pRec->nCodec);
                }

                dwPlayStartOffset = HwGetRecOffset(pChS->nBId, pChS->nBCh);

                if (pRec->nCodec == ADPCM)
                    dwPlayStartOffset = (dwPlayStartOffset / ADPCM_LEN) * ADPCM_LEN;

                if (dwPlayStartOffset >= 2*HW_BUF_SIZE)
                    dwPlayStartOffset -= 2 * HW_BUF_SIZE;
                else
                    dwPlayStartOffset += pRec->dwSysRecBufSize - 2 * HW_BUF_SIZE;
            }
            else //pChS不在录音 & 预录音关闭
            {
                memset(pPlay->puListenBuf, 0xFF, pPlay->dwMaxBufLen);
                pPlay->dwOffsetRec = 0L;
                pPlay->dwBufLen = pPlay->dwMaxBufLen;
#ifdef OS_MSWIN
                HwDll[pChS->nBId].HwSetRecListen(pChS->nBId, pChS->nBCh, record_listen);
				pChS->bRecListen = TRUE;
#elif defined(OS_LINUX)
                HwDll[pChS->nBId].HwSetRecListen(pChS->nBId, pChS->nBCh, (PVOID)record_listen);
				pChS->bRecListen = TRUE;
#endif

                pRec->nCodec = U_LAW;
                pRec->dwSysRecBufSize = Cfg.dwRecBufSize;
                HwStartRecord(pChS->nBId, pChS->nBCh, pRec->puRecBuf, pRec->dwSysRecBufSize, 0L, pRec->nCodec);

                dwPlayStartOffset = pRec->dwSysRecBufSize - 2400;
            }
        }
        else //pChS录音中.
        {
            if ((pRec->nCodec == GSM
                    && pRec->bEnGsmRec))
            {
				if (!(Cfg.nGsmCodecEnable & 0x4))
				{
					wErrorCode = C_ERROR_UNSUPPORTED_OP;
					wsprintf(szSsmErrMsg, "Operation not support Play GSM.", pChL->nAppCh);
#ifdef SHP_A3_TRACE
					APIDEBUG_PROLOG();
					*DbgApiCh = pChL->nAppCh; 
					APIDEBUG_APPEND_ERRMSG_EX(pChS->nAppCh);
#endif
					return FALSE;
				}
                memset(pPlay->puPlayBuf, 0xFF, Cfg.dwPlayBufSize);
                pPlay->dwBufLen = 1040; //4*260
            }
            else if ((pRec->nCodec == G729A
                      && pRec->bEnG729ARec))
            {
				if (!(Cfg.nGsmCodecEnable & 0x10))
				{
					wErrorCode = C_ERROR_UNSUPPORTED_OP;
					wsprintf(szSsmErrMsg, "Operation not support Play G729A.", pChL->nAppCh);
#ifdef SHP_A3_TRACE
					APIDEBUG_PROLOG();
					*DbgApiCh = pChL->nAppCh; 
					APIDEBUG_APPEND_ERRMSG_EX(pChS->nAppCh);
#endif
					return FALSE;
				}
                memset(pPlay->puPlayBuf, 0xFF, Cfg.dwPlayBufSize);
                pPlay->dwBufLen = 640; //4*160
            }

            // ???? to do..
            else if (pRec->nCodec == MP3 && pRec->bEnMp3Rec == 1 && !pChS->RecMdlOp.bIsPrerecording)
            {
                memset(pChL->PlayOp.puPlayBuf, 0xFF, Cfg.dwPlayBufSize);
                HwDll[pChS->nBId].HwStartRecord(pChS->nBId,
                                                pChS->nBCh, pChL->PlayOp.puPlayBuf, Cfg.dwPlayBufSize, 0L, U_LAW);
                dwPlayStartOffset = Cfg.dwPlayBufSize - 2 * HW_BUF_SIZE;
            }
            else if (pRec->nCodec == MP3 && pRec->bEnMp3Rec == 3)
            {
				//add by cy at 11.6.14 for sc-6333 begin
                // TO DOING.
                 wErrorCode = C_ERROR_UNSUPPORTED_OP;
                 wsprintf(szSsmErrMsg, "Operation not supported! ListenerCh=%d is recording mp3_16K.", pChL->nAppCh);
 #ifdef SHP_A3_TRACE
 				APIDEBUG_PROLOG();
 				//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
                 //*DbgApiCh = -1;
                 //APIDEBUG_APPEND_ERRMSG
 				//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
 				//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
 				*DbgApiCh = pChL->nAppCh; 
                 APIDEBUG_APPEND_ERRMSG_EX(pChS->nAppCh);
 				//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
 #endif
                return FALSE;
				
				//add by cy at 11.6.14 for sc-6333 end
            }
			else if(pRec->nCodec == MP3 && pRec->bEnMp3Rec == 2)
			{
				if (Cfg.nGsmCodecEnable & 0x8)
				{
					memset(pChL->PlayOp.puPlayBuf, 0xFF, Cfg.dwPlayBufSize);
				    pPlay->dwBufLen = 576; 
				}
				else
				{
					wErrorCode = C_ERROR_UNSUPPORTED_OP;
					wsprintf(szSsmErrMsg, "Operation not support Play Mp3.", pChL->nAppCh);
#ifdef SHP_A3_TRACE
					APIDEBUG_PROLOG();
					*DbgApiCh = pChL->nAppCh; 
					APIDEBUG_APPEND_ERRMSG_EX(pChS->nAppCh);
#endif
					return FALSE;
				}
				
			}
            else
            {
                if (pRec->nCodec == A_LAW
					||pRec->nCodec == PCM_8// added by yy for SC-4340(增加pcm8和pcm16监听放音格式), 2010.03.08
					||pRec->nCodec == PCM_16)
                {
                    pPlay->dwBufLen = pPlay->dwMaxBufLen;
                    memset(pPlay->puListenBuf, 0xdd, pPlay->dwMaxBufLen);
                    dwPlayStartOffset = pPlay->dwBufLen - 2400;
                }
                else if (pRec->nCodec == U_LAW ||
                         (pRec->nCodec == GSM && !pRec->bEnGsmRec && (Cfg.nGsmCodecEnable & 0x1)) ||
                         (pRec->nCodec == MP3 && !pRec->bEnMp3Rec))
                {
                    pPlay->dwBufLen = pPlay->dwMaxBufLen;
                    memset(pPlay->puListenBuf, 0xff, pPlay->dwMaxBufLen);
                    dwPlayStartOffset = pPlay->dwBufLen - 2400;
                }
                else if (pRec->nCodec == ADPCM)
                {
                    pPlay->dwBufLen = (pPlay->dwMaxBufLen / 256) * 256;
                    memset(pPlay->puListenBuf, 0x00, pPlay->dwMaxBufLen);
                    dwPlayStartOffset = pPlay->dwBufLen - 2048;
                }
            }

            pPlay->dwOffsetRec = 0L;

#ifdef OS_MSWIN
            HwDll[pChS->nBId].HwSetRecListen(pChS->nBId, pChS->nBCh, record_listen);
			pChS->bRecListen = TRUE;
#elif defined (OS_LINUX)
            HwDll[pChS->nBId].HwSetRecListen(pChS->nBId, pChS->nBCh, (PVOID)record_listen);
			pChS->bRecListen = TRUE;
#endif
        }

        pRec->nChListenedRec = pChL->nAppCh;

        if ((pRec->nCodec == GSM && !pRec->bEnGsmRec && (Cfg.nGsmCodecEnable & 0x1)) ||
                (pRec->nCodec == MP3 && !pRec->bEnMp3Rec))
        {
            nCodec = U_LAW;
        }
		//+++Start+++// added by yy for SC-4340(增加pcm8和pcm16监听放音格式), 2010.03.08
		else if (pRec->nCodec == PCM_8
				||pRec->nCodec == PCM_16)
		{
			nCodec = A_LAW;
		}
		//+++End+++// added by yy for SC-4340(增加pcm8和pcm16监听放音格式), 2010.03.08
        else
        {
            nCodec = pRec->nCodec;
        }

        //appended by cqb for 修复8B卡无总线跨卡监听时循环放音BUG , 2003.12.26
        if (pChS->RecMdlOp.bIsPrerecording)
        {
            nCodec = pChS->RecMdlOp.nPrerecordCodec;

            if ((nCodec == GSM && !pRec->bEnGsmRec && (Cfg.nGsmCodecEnable & 0x1))
                    || (nCodec == MP3 && !pRec->bEnMp3Rec))
            {
                nCodec = U_LAW;
            }
        }

        //?????
        if (pRec->nCodec == MP3 && pRec->bEnMp3Rec==1 && pRec->nRecType != REC_NULL)
        {
            HwSetStopPlayOffset(pChL->nBId, pChL->nBCh, 0xFFFFFFFF);
            HwStartPlay(pChL->nBId, pChL->nBCh, pChL->PlayOp.puPlayBuf, Cfg.dwPlayBufSize, dwPlayStartOffset, U_LAW);
        }
		
		//add by cy at 11.6.14 for sc-6333 begin
		else if (pRec->nCodec == MP3 && (pRec->bEnMp3Rec == 2)&& pRec->nRecType != REC_NULL)
        {
            HwSetStopPlayOffset(pChL->nBId, pChL->nBCh, 0xFFFFFFFF);
            HwStartPlay(pChL->nBId, pChL->nBCh, pChL->PlayOp.puPlayBuf, pChL->PlayOp.dwBufLen / 72*576, 0, U_LAW);
        }
		//add by cy at 11.6.14 for sc-6333 end
        else if (pRec->nCodec == GSM && pRec->bEnGsmRec && pRec->nRecType != REC_NULL)
        {
            HwSetStopPlayOffset(pChL->nBId, pChL->nBCh, 0xFFFFFFFF);
            HwStartPlay(pChL->nBId, pChL->nBCh,
                        pChL->PlayOp.puPlayBuf,
                        pChL->PlayOp.dwBufLen / 65*320, 0, U_LAW);
        }
        else if (pRec->nCodec == G729A && pRec->bEnG729ARec && pRec->nRecType != REC_NULL)
        {
            HwSetStopPlayOffset(pChL->nBId, pChL->nBCh, 0xFFFFFFFF);
            HwStartPlay(pChL->nBId, pChL->nBCh,
                        pChL->PlayOp.puPlayBuf,
                        pChL->PlayOp.dwBufLen / 10*80, 0, U_LAW);
        }
		//add by cy at 11.6.14 for sc-6333 begin
		else if(pRec->nCodec == PCM_16||pRec->nCodec == PCM_8)
		{
			HwSetStopPlayOffset(pChL->nBId, pChL->nBCh, 0xFFFFFFFF);
            HwStartPlay(pChL->nBId, pChL->nBCh,
                        pPlay->puListenBuf, pPlay->dwBufLen, dwPlayStartOffset, A_LAW);
		}
		//add by cy at 11.6.14 for sc-6333 end
        else
        {
            HwSetStopPlayOffset(pChL->nBId, pChL->nBCh, 0xFFFFFFFF);
            HwStartPlay(pChL->nBId, pChL->nBCh,
                        pPlay->puListenBuf, pPlay->dwBufLen, dwPlayStartOffset, nCodec);
        }

        pPlay->nType = PLAY_MONITOR;
    }

    pS->nSpeakerVlm = nVolume1;

    if (!InterLockedLinkFrom(pChS, pChL)) return FALSE;

    return TRUE;
}

BOOL ValidateUnLinkFrom(PCH_INFO pChS, PCH_INFO pChL)
{
    int i;
	
	if (pChL->BusOp.nTotChS > 0)
	{
		for(i=0; i<pChL->BusOp.nTotChS; i++)
			if (pChL->BusOp.pnChS[i] == pChS->nAppCh)
				return TRUE;
	}
	
	wErrorCode = C_ERROR_OP_UNOPENED;
	wsprintf(szSsmErrMsg,"Ch=%d is not listening to Ch=%d!",pChL->nAppCh, pChS->nAppCh);
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh = pChL->nAppCh; 
	APIDEBUG_APPEND_ERRMSG_EX(pChS->nAppCh);
#endif
	return FALSE;
}


//RETURN:
// FALSE: error occured.
// TRUE: operation succeeds
BOOL UnLinkTwoCh(PCH_INFO pChS, PCH_INFO pChL)
{
    PBUS_OP pS = &pChS->BusOp;
    PBUS_OP pL = &pChL->BusOp;

    if (((pChL->nBoardModel == SSM_SHT_8A_PCI || pChS->nBoardModel == SSM_SHT_8A_PCI
            || pChL->nBoardModel == SSM_SHT_8B_PCI || pChS->nBoardModel == SSM_SHT_8B_PCI
            || pChL->nBoardModel == SSM_SHT_XA_USB || pChS->nBoardModel == SSM_SHT_XA_USB//added by mengjin for USB混音,2005.6.10
			|| pChL->nBoardModel == SSM_SHF_4D_PCI || pChS->nBoardModel == SSM_SHF_4D_PCI//added by netwolf for SHF,2010.12.03
            || !Cfg.nBusPlayListen)
            && pChL->nBId != pChS->nBId) // appended by cxg,02.20,2002 for API-DEBUG
            || pChL->nBoardModel == SSM_ATP_24A_PCI
            || pChS->nBoardModel == SSM_ATP_24A_PCI
			|| pChL->nBoardModel == SSM_DST_24B_PCI		//added by wangfeng for sc-3368, 2009.08.10
			|| pChS->nBoardModel == SSM_DST_24B_PCI		//added by wangfeng for sc-3368, 2009.08.10
			)
    {
		//+++start+++ added by netwolf for SHF Fax通道不能与其他卡相连
		if(	(pChL->nBoardModel == SSM_SHF_4D_PCI && pChL->nHwChType == SOFTFAX_CH 
            || pChS->nBoardModel == SSM_SHF_4D_PCI && pChS->nHwChType == SOFTFAX_CH) 
			&& pChL->nBId != pChS->nBId
			)
		{
            wErrorCode = C_ERROR_UNSUPPORTED_OP;
            wsprintf(szSsmErrMsg, "Operation not supported! SHF's Fax channel can't stop link with other card's channel");
#ifdef SHP_A3_TRACE
			APIDEBUG_PROLOG();
			//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
            //*DbgApiCh = -1;
            //APIDEBUG_APPEND_ERRMSG
			//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
			//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
			*DbgApiCh = pChL->nAppCh; 
            APIDEBUG_APPEND_ERRMSG_EX(pChS->nAppCh);
			//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

#endif
            return FALSE;
		}
		//+++ end +++ added by netwolf for SHF Fax通道不能与其他卡相连

        PREC_OP pRec = &pChS->RecOp;

        PPLAY_OP pPlay = &pChL->PlayOp;

        HwStopPlay(pChL->nBId, pChL->nBCh);
        pPlay->nType = PLAY_NULL;

        if (!pChS->RecMdlOp.bIsPrerecording)  // appended by cqb for 修复8B卡无总线跨卡监听时循环放音BUG , 2003.12.26
        {
            if (pRec->nRecType == REC_NULL)
                HwDll[pChS->nBId].HwStopRecord(pChS->nBId, pChS->nBCh);
			//delete by cy at 11.6.14 for sc-6333 begin
//            else if (pRec->nCodec == MP3 && pRec->bEnMp3Rec) // Appended by xxb,2002.10.26
//                HwDll[pChS->nBId].HwStopRecord(pChS->nBId, pChS->nBCh);
			//delete by cy at 11.6.14 for sc-6333 end

            pChS->bRecListen = FALSE;
        }

        pRec->nChListenedRec = -1;
    }

    return InterLockedHwUnLinkFrom(pChS, pChL);
}


//added by xxh for open bus ,2003.6.24
//功能：验证公共时隙是否被驱动占用
//返回值： TRUE： 被占用
//   FALSE： 未被占用
BOOL IfBusTsBeOcupied(int ts)
{
    if ((ts < 2 * Cfg.nMaxAppCh)
            && (ts >= 0))
        return TRUE;
    else
        return FALSE;
}

//added by xxh for open bus ,2003.6.24
//功能：验证时隙是否有效
//返回值： TRUE 有效
//   FALSE 无效
BOOL ValidateBusTimeSlot(int ts)
{
    if ((ts < 0) || (ts >= 4096))
        return FALSE;
    else
        return TRUE;
}

//added by xxh for open bus ,2003.6.24
//功能：验证公共时隙是否允许被应用程序使用
//返回值： TRUE： 允许
//   FALSE： 不允许
BOOL ValidateBusTs(int ts)
{
	//modify by yy for SC-4116
	if (!Cfg.bEnOpenComTs)
	{
		if (IfBusTsBeOcupied(ts)
            || !ValidateBusTimeSlot(ts))
			return FALSE;
		else
			return TRUE;
	}
	//开放语音卡h.100总线所有时隙
	else
	{
		if (!ValidateBusTimeSlot(ts))
			return FALSE;
		else
			return TRUE;
	}
}


//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@ BUS API FUCNTION @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//返回 -2 函数不支持，-1 通道没有连接总线 >=0 通道连接的通道
int WINAPI SsmGetChBusInfo(int ch, PBUS_OP* p)
{
    //Appended by xxb,for BUG, 2003.12.09

#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmGetChBusInfo(%d,%08x): ", ch, p);
    }

#endif
    if (SsmApiIsOpen() == FALSE) //return -1 //masked by xxh for get bus info, 2004.6.29
        return -2; //added by xxh for get bus info , 2004.6.29

    if (!ValidateAppCh(ch))  //return -1 //masked by xxh for get bus info, 2004.6.29
        return -2; //added by xxh for get bus info , 2004.6.29

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpBus(pCh))  //return -1 //masked by xxh for get bus info, 2004.6.29
        return -2; //added by xxh for get bus info , 2004.6.29

    int nResult;

    //*p = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh].BusOp; //masked by xxh for get get info, 2004.6.29
    if (p != NULL) *p = &pCh->BusOp;

	if(pCh->BusOp.nTotChS > 0)
	{
		nResult = pCh->BusOp.nFromSpeaker;
	} 
	else
	{
		nResult = -1;
	}

    /**********start ***added by *tlg for*OS-725********/ 
	 if(Cfg.bApiDbg)
     {
        wsprintf(szDbgApi0,"return=%d",nResult);
		strcat(szDbgApi, szDbgApi0);
        if(*DbgApiCh == -1)OutputDbgviewMsg(szDbgApi); 
        else     OutputDbgviewMsg(*DbgApiCh, szDbgApi);
      }
	/**********end***added by *tlg for*OS-725********/ 	
    //APIDEBUG_RETURN_OK // appended by cxg,02.20,2002 for API-DEBUG
    return nResult;
}


//*******************************************************************************
//PARAMETERS:
// ch1: speaker channel
// ch2: listener channel
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*******************************************************************************
int WINAPI SsmListenTo(int ch1, int ch2)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        //*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        wsprintf(szDbgApi, "<API> SsmListenTo(%d,%d): ", ch1, ch2); // appended by cxg,02.20,2002 for API-DEBUG
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch1) || !ValidateAppCh(ch2)) return -1;

    PCH_INFO pCh1 = &Board[pAppCh[ch1].nBId].pCh[pAppCh[ch1].nBCh];

    PCH_INFO pCh2 = &Board[pAppCh[ch2].nBId].pCh[pAppCh[ch2].nBCh];

    if (!QueryOpBus(pCh1) || !QueryOpBus(pCh2)) return -1;

    if (!ValidateLinkFrom(pCh2)) return -1;

    if (!LinkTwoCh(pCh1, 0, pCh2)) return -1;

    //APIDEBUG_RETURN_OK//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg)	//SC-4055
	{
		strcat(szDbgApi, "return=OK");
		OutputDbgviewMsg(ch1,ch2,szDbgApi);
	}
#endif
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    return 0;
}

//RETURN
// 0: operation failed
// 1: operation succeed
int WINAPI ListenFromCh(int ch1, int ch2)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        //*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        wsprintf(szDbgApi, "<API> ListenFromCh(%d,%d): ", ch1, ch2); // appended by cxg,02.20,2002 for API-DEBUG
    }

#endif
    if (!SsmApiIsOpen()) return 0;

    if (!ValidateAppCh(ch1) || !ValidateAppCh(ch2)) return 0;

    PCH_INFO pCh1 = &Board[pAppCh[ch1].nBId].pCh[pAppCh[ch1].nBCh];

    PCH_INFO pCh2 = &Board[pAppCh[ch2].nBId].pCh[pAppCh[ch2].nBCh];

    if (!QueryOpBus(pCh1) || !QueryOpBus(pCh2)) return 0;

    if (!ValidateLinkFrom(pCh2)) return 0;

    if (!LinkTwoCh(pCh1, 0, pCh2)) return 0;

    //APIDEBUG_RETURN_OK//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg)	//SC-4055
	{
		strcat(szDbgApi, "return=OK");
		OutputDbgviewMsg(ch1,ch2,szDbgApi);
	}
#endif
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    return 1;
}

//*******************************************************************************
//PARAMETERS:
// ch1:  speaker channel
// nVolume1: speaker volume( link-to-bus volume)
// ch2:  listener channel
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*******************************************************************************
int WINAPI SsmListenToEx(int ch1, int nVolume1, int ch2)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        //*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmListenToEx(%d,%d,%d): ", ch1, nVolume1, ch2); // appended by cxg,02.20,2002 for API-DEBUG
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch1) || !ValidateAppCh(ch2)) return -1;

    if (!ValidateLinkToVlm(nVolume1)) return -1;

    PCH_INFO pCh1 = &Board[pAppCh[ch1].nBId].pCh[pAppCh[ch1].nBCh];

    PCH_INFO pCh2 = &Board[pAppCh[ch2].nBId].pCh[pAppCh[ch2].nBCh];

    if (!QueryOpBus(pCh1) || !QueryOpBus(pCh2)) return -1;

    if (!ValidateLinkFrom(pCh2)) return -1;

    //if(!LinkTwoCh(pCh1, nVolume1, pCh2)) return 0; // masked by wj, for error return 2003.2.17
    if (!LinkTwoCh(pCh1, nVolume1, pCh2)) return -1; // appended by wj, for error return 2003.2.17

    //APIDEBUG_RETURN_OK
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg)	//SC-4055
	{
		strcat(szDbgApi, "return=OK");
		OutputDbgviewMsg(ch1,ch2,szDbgApi);
	}
#endif
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    //return 1;  // masked by wj, for error return 2003.2.17
    return 0;  // appended by wj, for error return 2003.2.17
}

//*******************************************************************************
//PARAMETERS:
// ch1: speaker channel
// ch2: listener channel
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*******************************************************************************
int WINAPI SsmStopListenTo(int ch1, int ch2)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        //*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmStopListenTo(%d,%d): ", ch1, ch2); // appended by cxg,02.20,2002 for API-DEBUG
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch1) || !ValidateAppCh(ch2)) return -1;

    PCH_INFO pCh1 = &Board[pAppCh[ch1].nBId].pCh[pAppCh[ch1].nBCh];

    PCH_INFO pCh2 = &Board[pAppCh[ch2].nBId].pCh[pAppCh[ch2].nBCh];

    if (!QueryOpBus(pCh1) || !QueryOpBus(pCh2)) return -1;

    if (!ValidateUnLinkFrom(pCh1, pCh2)) return -1;

    if (!UnLinkTwoCh(pCh1, pCh2)) return -1;

    //APIDEBUG_RETURN_OK//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg)	//SC-4055
	{
		strcat(szDbgApi, "return=OK");
		OutputDbgviewMsg(ch1,ch2,szDbgApi);
	}
#endif
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

    return 0;
}

void WINAPI StopListenFromCh(int ch1, int ch2)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        //*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        wsprintf(szDbgApi, "<API> StopListenFromCh(%d,%d): ", ch1, ch2); // appended by cxg,02.20,2002 for API-DEBUG
    }

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh(ch1) || !ValidateAppCh(ch2)) return;

    PCH_INFO pCh1 = &Board[pAppCh[ch1].nBId].pCh[pAppCh[ch1].nBCh];

    PCH_INFO pCh2 = &Board[pAppCh[ch2].nBId].pCh[pAppCh[ch2].nBCh];

    if (!QueryOpBus(pCh1) || !QueryOpBus(pCh2)) return;

    if (!ValidateUnLinkFrom(pCh1, pCh2)) return;

    if (!UnLinkTwoCh(pCh1, pCh2)) return;

    //APIDEBUG_RETURN_OK//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg)	//SC-4055
	{
		strcat(szDbgApi, "return=OK");
		OutputDbgviewMsg(ch1,ch2,szDbgApi);
	}
#endif
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

    return;
}


//*******************************************************************************
//PARAMETERS:
// ch1: speaker/listener channel
// ch2: listener/speaker channel
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*******************************************************************************
int WINAPI SsmTalkWith(int ch1, int ch2)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        //*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        wsprintf(szDbgApi, "<API> SsmTalkWith(%d,%d): ", ch1, ch2); // appended by cxg,02.20,2002 for API-DEBUG
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    //if (!ValidateAppCh(ch1) || !ValidateAppCh(ch2)) return -1;

#ifdef S905X_LINUX

	if(HwConnectOctTerms(ch1,ch2) != TRUE)
	{
		return -1;
	}
	
	return 0;
#else
	if (!ValidateAppCh(ch1) || !ValidateAppCh(ch2)) return -1;
#endif

    PCH_INFO pCh1 = &Board[pAppCh[ch1].nBId].pCh[pAppCh[ch1].nBCh];

    PCH_INFO pCh2 = &Board[pAppCh[ch2].nBId].pCh[pAppCh[ch2].nBCh];
	
	if(g_bOctExist)
	{
		if(HwConnectOctTerms(ch1,ch2) != TRUE)
		{
			return -1;
		}
		//HwStartCapture(pAppCh[ch1].nBId,pAppCh[ch1].nBCh,300);
		//HwStartCapture(pAppCh[ch2].nBId,pAppCh[ch2].nBCh,300);
	}
	else
	{
		if (!QueryOpBus(pCh1) || !QueryOpBus(pCh2)) return -1;

		if (!ValidateLinkFrom(pCh1)) return -1;

		if (!ValidateLinkFrom(pCh2)) return -1;

		int nVlm1 = pCh1->BusOp.nDefaultSpeakerVlm;  //add by wangjiang for 10楼设置总线连接音量 2003.7.23

		int nVlm2 = pCh2->BusOp.nDefaultSpeakerVlm;  //add by wangjiang for 10楼设置总线连接音量 2003.7.23

		//added by xxh for 传真音量, 2003.8.4
		if (pCh1->nHwChType == SOFTFAX_CH || pCh2->nHwChType == SOFTFAX_CH)
		{
			nVlm1 = 0;
			nVlm2 = 0;
		}

		//if(!LinkTwoCh(pCh1,0,pCh2)) return -1; //maskd by wangjiang for 10楼设置总线连接音量 2003.7.23
		//if(!LinkTwoCh(pCh2,0,pCh1))    //maskd by wangjiang for 10楼设置总线连接音量 2003.7.23

		if (!LinkTwoCh(pCh1, nVlm1, pCh2)) return -1; //add by wangjiang for 10楼设置总线连接音量 2003.7.23

		if (!LinkTwoCh(pCh2, nVlm2, pCh1)) //add by wangjiang for 10楼设置总线连接音量 2003.7.23
		{
			UnLinkTwoCh(pCh1, pCh2);
			return -1;
		}
		
	//	DbgPrint("SsmTalkwith %d %d ", ch1, ch2);
		SetFaxOp(pCh1, pCh2); //added by xxh for 10f fax
	}
    //APIDEBUG_RETURN_OK//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg)
	{
		strcat(szDbgApi, "return=OK");
		OutputDbgviewMsg(ch1,ch2,szDbgApi);
	}
#endif
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    return 0;
}

//RETURN
// 0: operation failed
// 1: operation succeed
int WINAPI Link2Ch(int ch1, int ch2)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        //*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        wsprintf(szDbgApi, "<API> Link2Ch(%d,%d): ", ch1, ch2);
    }

#endif
    if (!SsmApiIsOpen()) return 0;

    if (!ValidateAppCh(ch1) || !ValidateAppCh(ch2)) return 0;

    PCH_INFO pCh1 = &Board[pAppCh[ch1].nBId].pCh[pAppCh[ch1].nBCh];

    PCH_INFO pCh2 = &Board[pAppCh[ch2].nBId].pCh[pAppCh[ch2].nBCh];

    if (!QueryOpBus(pCh1) || !QueryOpBus(pCh2)) return 0;

    if (!ValidateLinkFrom(pCh1)) return -1;

    if (!ValidateLinkFrom(pCh2)) return -1;
	
    if (!LinkTwoCh(pCh1, 0, pCh2)) return 0;

    if (!LinkTwoCh(pCh2, 0, pCh1))
    {
        UnLinkTwoCh(pCh1, pCh2);
        return 0;
    }

    SetFaxOp(pCh1, pCh2); //added by xxh for 10f fax

    //APIDEBUG_RETURN_OK//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg)	//SC-4055
	{
		strcat(szDbgApi, "return=OK");
		OutputDbgviewMsg(ch1,ch2,szDbgApi);
	}
#endif
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    return 1;
}

//*******************************************************************************
//PARAMETERS:
// ch1: speaker/listener channel
// nVlm1: speaker volume( link-to-bus volume) of ch1
// ch2: listener/speaker channel
// nVlm2: speaker volume( link-to-bus volume) of ch2
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*******************************************************************************
int WINAPI SsmTalkWithEx(int ch1, int nVlm1, int ch2, int nVlm2)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        //*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        wsprintf(szDbgApi, "<API> SsmTalkWithEx(%d,%d,%d,%d): ", ch1, nVlm1, ch2, nVlm2);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch1) || !ValidateAppCh(ch2)) return -1;

    if (!ValidateLinkToVlm(nVlm1) || !ValidateLinkToVlm(nVlm2)) return -1;

    PCH_INFO pCh1 = &Board[pAppCh[ch1].nBId].pCh[pAppCh[ch1].nBCh];

    PCH_INFO pCh2 = &Board[pAppCh[ch2].nBId].pCh[pAppCh[ch2].nBCh];

#ifndef S905X_LINUX
	if(g_bOctExist)
	{
		if(HwConnectOctTerms(ch1,ch2) != TRUE)
		{
			return -1;
		}
	}
	else
#endif
	{
    if (!QueryOpBus(pCh1) || !QueryOpBus(pCh2)) return -1;

    if (!ValidateLinkFrom(pCh1)) return -1;

    if (!ValidateLinkFrom(pCh2)) return -1;

    // added by xxh for 传真音量, 2003.8.4
    if (pCh1->nHwChType == SOFTFAX_CH || pCh2->nHwChType == SOFTFAX_CH)
    {
        nVlm1 = 0;
        nVlm2 = 0;
    }

    if (!LinkTwoCh(pCh1, nVlm1, pCh2)) return -1;

    if (!LinkTwoCh(pCh2, nVlm2, pCh1))
    {
        UnLinkTwoCh(pCh1, pCh2);
        return -1;
    }

    SetFaxOp(pCh1, pCh2); //added by xxh for 10f fax
	}
    //APIDEBUG_RETURN_OK//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg)	//SC-4055
	{
		strcat(szDbgApi, "return=OK");
		OutputDbgviewMsg(ch1,ch2,szDbgApi);
	}
#endif
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    return 0;
}


//*******************************************************************************
//PARAMETERS:
// ch1: speaker/listener channel
// ch2: listener/speaker channel
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*******************************************************************************
int WINAPI SsmStopTalkWith(int ch1, int ch2)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        //*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        wsprintf(szDbgApi, "<API> SsmStopTalkWith(%d,%d): ", ch1, ch2);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    //if (!ValidateAppCh(ch1) || !ValidateAppCh(ch2)) return -1;

#ifdef S905X_LINUX
	
	if(HwDisconnectTerms(ch1,ch2) != TRUE)
	{
		return -1;
	}

	return 0;
#else
	if (!ValidateAppCh(ch1) || !ValidateAppCh(ch2)) return -1;
#endif

    PCH_INFO pCh1 = &Board[pAppCh[ch1].nBId].pCh[pAppCh[ch1].nBCh];

    PCH_INFO pCh2 = &Board[pAppCh[ch2].nBId].pCh[pAppCh[ch2].nBCh];

	pCh1->nBindCh = -1;
	pCh2->nBindCh = -1;
	
	if(g_bOctExist)
	{
		//HwStopCapture(pAppCh[ch1].nBId,pAppCh[ch1].nBCh);
		//HwStopCapture(pAppCh[ch2].nBId,pAppCh[ch2].nBCh);
		if(HwDisconnectTerms(ch1,ch2) != TRUE)
		{
			return -1;
		}
	}
	else
	{
		if (!QueryOpBus(pCh1) || !QueryOpBus(pCh2)) return -1;

		if (!ValidateUnLinkFrom(pCh1, pCh2)) return -1;

		if (!ValidateUnLinkFrom(pCh2, pCh1)) return -1;

		UnLinkTwoCh(pCh1, pCh2);

		UnLinkTwoCh(pCh2, pCh1);
	//	DbgPrint("SsmStopTalkwith %d %d ", ch1, ch2);
		ResetFaxOp(pCh1, pCh2); //added by xxh for 10f fax
	}
    //APIDEBUG_RETURN_OK//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg)
	{
		strcat(szDbgApi, "return=OK");
		OutputDbgviewMsg(ch1,ch2,szDbgApi);
	}
#endif
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    return 0;
}

void WINAPI UnLink2Ch(int ch1, int ch2)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        //*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        wsprintf(szDbgApi, "<API> UnLink2Ch(%d,%d): ", ch1, ch2); // appended by cxg,02.20,2002 for API-DEBUG
    }

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh(ch1) || !ValidateAppCh(ch2)) return;

    PCH_INFO pCh1 = &Board[pAppCh[ch1].nBId].pCh[pAppCh[ch1].nBCh];

    PCH_INFO pCh2 = &Board[pAppCh[ch2].nBId].pCh[pAppCh[ch2].nBCh];

    if (!QueryOpBus(pCh1) || !QueryOpBus(pCh2)) return;

    if (!ValidateUnLinkFrom(pCh1, pCh2)) return;

    if (!ValidateUnLinkFrom(pCh2, pCh1)) return;

    UnLinkTwoCh(pCh1, pCh2);

    UnLinkTwoCh(pCh2, pCh1);

    ResetFaxOp(pCh1, pCh2); //added by xxh for 10f fax

    //APIDEBUG_RETURN_OK//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg)	//SC-4055
	{
		strcat(szDbgApi, "return=OK");
		OutputDbgviewMsg(ch1,ch2,szDbgApi);
	}
#endif
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
}


//RETURN
// 0: operation failed
// 1: operation succeed
int WINAPI Link3Ch(int ch1, int ch2, int ch3)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        //*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        wsprintf(szDbgApi, "<API> Link3Ch(%d,%d,%d): ", ch1, ch2, ch3);
    }

#endif
    if (!SsmApiIsOpen()) return 0;

    if (!ValidateAppCh(ch1) || !ValidateAppCh(ch2) || !ValidateAppCh(ch3)) return 0;

    PCH_INFO pCh1 = &Board[pAppCh[ch1].nBId].pCh[pAppCh[ch1].nBCh];

    PCH_INFO pCh2 = &Board[pAppCh[ch2].nBId].pCh[pAppCh[ch2].nBCh];

    PCH_INFO pCh3 = &Board[pAppCh[ch3].nBId].pCh[pAppCh[ch3].nBCh];

    if (!QueryOpBus(pCh1) || !QueryOpBus(pCh2) || !QueryOpBus(pCh3)) return 0;

    if (!ValidateLinkFrom(pCh1) || !ValidateLinkFrom(pCh2) || !ValidateLinkFrom(pCh3)) return 0;

    if (!LinkTwoCh(pCh1, 0, pCh2)) return 0;

    if (!LinkTwoCh(pCh2, 0, pCh3))
    {
        UnLinkTwoCh(pCh1, pCh2);
        return 0;
    }

    if (!LinkTwoCh(pCh3, 0, pCh1))
    {
        UnLinkTwoCh(pCh2, pCh3);
        UnLinkTwoCh(pCh1, pCh2);
        return 0;
    }

    //APIDEBUG_RETURN_OK//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg)	//SC-4055
	{
		strcat(szDbgApi, "return=OK");
		OutputDbgviewMsg(ch1,ch2,ch3,szDbgApi);
	}
#endif
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    return 1;
}

void WINAPI UnLink3Ch(int ch1, int ch2, int ch3)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        //*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        wsprintf(szDbgApi, "<API> UnLink3Ch(%d,%d,%d): ", ch1, ch2, ch3);
    }

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh(ch1) || !ValidateAppCh(ch2) || !ValidateAppCh(ch3)) return;

    PCH_INFO pCh1 = &Board[pAppCh[ch1].nBId].pCh[pAppCh[ch1].nBCh];

    PCH_INFO pCh2 = &Board[pAppCh[ch2].nBId].pCh[pAppCh[ch2].nBCh];

    PCH_INFO pCh3 = &Board[pAppCh[ch3].nBId].pCh[pAppCh[ch3].nBCh];

    if (!QueryOpBus(pCh1) || !QueryOpBus(pCh2) || !QueryOpBus(pCh3)) return;

    if (!ValidateUnLinkFrom(pCh1, pCh2) || ValidateUnLinkFrom(pCh1, pCh2) || ValidateUnLinkFrom(pCh1, pCh2)) return;

    UnLinkTwoCh(pCh1, pCh2);

    UnLinkTwoCh(pCh2, pCh3);

    UnLinkTwoCh(pCh3, pCh1);

    //APIDEBUG_RETURN_OK//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg)	//SC-4055
	{
		strcat(szDbgApi, "return=OK");
		OutputDbgviewMsg(ch1,ch2,ch3,szDbgApi);
	}
#endif
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
}

//add by wangjiang 2002.12.28 for open conference----begin

//功能：用于实现在会议中的一个通道监听多个通道。
//RETURN
// -1: operation failed
// 0: operation succeed
int WINAPI SsmLinkFrom(int ch1, int ch2)
{
//+++START+++ masked by zyq for 20061019-bug-跟踪不到总线操作函数的调用, 2006.10.19
    /*#ifdef SHP_A3_TRACE
     if(Cfg.bApiDbg) wsprintf(szDbgApi,"<API> SsmListenFrom(%d,%d): ",ch1,ch2); // appended by cxg,02.20,2002 for API-DEBUG
    #endif*/
//+++ END +++ masked by zyq for 20061019-bug-跟踪不到总线操作函数的调用, 2006.10.19
//+++START+++ added by zyq for 20061019-bug-跟踪不到总线操作函数的调用, 2006.10.19
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        //*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        wsprintf(szDbgApi, "<API> SsmLinkFrom(%d,%d): ", ch1, ch2);
    }

#endif
//+++ END +++ added by zyq for 20061019-bug-跟踪不到总线操作函数的调用, 2006.10.19

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch1) || !ValidateAppCh(ch2)) return -1;

    PCH_INFO pCh1 = &Board[pAppCh[ch1].nBId].pCh[pAppCh[ch1].nBCh];

    PCH_INFO pCh2 = &Board[pAppCh[ch2].nBId].pCh[pAppCh[ch2].nBCh];

    if (!QueryOpBus(pCh1) || !QueryOpBus(pCh2)) return -1;

    if (!ValidateLinkFromEx(pCh1, pCh2)) return -1; //add by wangjiang 2003.4.26 for 增强总线连接的可靠性

    if (!LinkTwoCh(pCh1, 0, pCh2)) return -1;

    //APIDEBUG_RETURN_OK//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg)	//SC-4055
	{
		strcat(szDbgApi, "return=OK");
		OutputDbgviewMsg(ch1,ch2,szDbgApi);
	}
#endif
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    return 0;
}

//RETURN
// -1: operation failed
// 0: operation succeed
int WINAPI SsmStopLinkFrom(int ch1, int ch2)
{

#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        //*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        wsprintf(szDbgApi, "<API> SsmStopLinkFrom(%d,%d): ", ch1, ch2);
    }

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch1) || !ValidateAppCh(ch2)) return -1;

    PCH_INFO pCh1 = &Board[pAppCh[ch1].nBId].pCh[pAppCh[ch1].nBCh];

    PCH_INFO pCh2 = &Board[pAppCh[ch2].nBId].pCh[pAppCh[ch2].nBCh];

    if (!QueryOpBus(pCh1) || !QueryOpBus(pCh2)) return -1;

    if (!ValidateUnLinkFromEx(pCh1, pCh2)) return -1; //add by wangjiang 2003.4.26 for 增强总线连接的可靠性

    if (!UnLinkTwoCh(pCh1, pCh2)) return -1;

    //APIDEBUG_RETURN_OK//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg)	//SC-4055
	{
		strcat(szDbgApi, "return=OK");
		OutputDbgviewMsg(ch1,ch2,szDbgApi);
	}
#endif
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    return 0;
}


//*******************************************************************************
//PARAMETERS:
// ch1:  speaker channel
// nVolume1: speaker volume( link-to-bus volume)
// ch2:  listener channel
//RETURN:
// -1:  error occured
// 0:  operation succeeds
//*******************************************************************************
int WINAPI SsmLinkFromEx(int ch1, int nVolume1, int ch2)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        //*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        wsprintf(szDbgApi, "<API> SsmLinkFromEx(%d,%d,%d): ", ch1, nVolume1, ch2);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch1) || !ValidateAppCh(ch2)) return -1;

    if (!ValidateLinkToVlm(nVolume1)) return -1;

    PCH_INFO pCh1 = &Board[pAppCh[ch1].nBId].pCh[pAppCh[ch1].nBCh];

    PCH_INFO pCh2 = &Board[pAppCh[ch2].nBId].pCh[pAppCh[ch2].nBCh];

    if (!QueryOpBus(pCh1) || !QueryOpBus(pCh2)) return -1;

	if (!ValidateLinkFromEx(pCh1, pCh2)) return -1;

    if (!LinkTwoCh(pCh1, nVolume1, pCh2)) return -1;

    //APIDEBUG_RETURN_OK//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg)	//SC-4055
	{
		strcat(szDbgApi, "return=OK");
		OutputDbgviewMsg(ch1,ch2,szDbgApi);
	}
#endif
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    return 0;
}


int WINAPI  SsmLinkFromAllCh(int ch, int nVolume, int*nListenerTable, int nListenerNum)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmLinkFromAllCh(%d,%d,%x,%d): ", ch, nVolume, nListenerTable, nListenerNum);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    if (!ValidateLinkToVlm(nVolume)) return -1;

	if (nListenerTable==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : nListenerTable is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
    PCH_INFO pCh1 = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCH_INFO pCh2;

    if (!QueryOpBus(pCh1)) return -1;

    int * p = nListenerTable;

#ifdef OS_MSWIN
    __try
#endif
    {
		int k = 0;
		//原操作,任意一个监听通道跟被监听存在监听联系,直接退出
		for (k = 0; k < nListenerNum; k++)
        {
				pCh2 = &Board[pAppCh[*p].nBId].pCh[pAppCh[*p].nBCh];
				if (!ValidateLinkFromEx(pCh1, pCh2)) return -1;
				p++;
		}

		p = nListenerTable;
        for (k = 0; k < nListenerNum; k++)
        {
            pCh2 = &Board[pAppCh[*p].nBId].pCh[pAppCh[*p].nBCh];
            if (!LinkTwoCh(pCh1, nVolume, pCh2)) return -1;

            p++;
        }
    }
#ifdef OS_MSWIN
    __except(EXCEPTION_EXECUTE_HANDLER)

    {
        wsprintf(szSsmErrMsg, "Invalid Parameter!");
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }
#endif
    APIDEBUG_RETURN_OK
    return 0;
}


int WINAPI  SsmUnLinkFromAllCh(int ch, int*nListenerTable, int nListenerNum)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmUnLinkFromAllCh(%d,%x,%d): ", ch, nListenerTable, nListenerNum);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

	if (nListenerTable==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : nListenerTable is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}
    PCH_INFO pCh1 = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCH_INFO pCh2;

    if (!QueryOpBus(pCh1)) return -1;

    int * p = nListenerTable;

#ifdef OS_MSWIN
    __try
#endif
    {
		int k = 0;
		//原操作,任意一个监听通道跟被监听不存在监听联系,直接退出
		for (k = 0; k < nListenerNum; k++)
        {
			pCh2 = &Board[pAppCh[*p].nBId].pCh[pAppCh[*p].nBCh];
			if (!ValidateUnLinkFrom(pCh1, pCh2)) return -1;
			p++;
		}
		
		p = nListenerTable;
        for (k = 0; k < nListenerNum; k++)
        {
            pCh2 = &Board[pAppCh[*p].nBId].pCh[pAppCh[*p].nBCh];
            if (!UnLinkTwoCh(pCh1, pCh2)) return -1;

            p++;
        }
    }
#ifdef OS_MSWIN
    __except(EXCEPTION_EXECUTE_HANDLER)
    {
        wsprintf(szSsmErrMsg, "Invalid Parameter!");
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }
#endif

    APIDEBUG_RETURN_OK
    return 0;
}

//add by wangjiang 2002.12.28 for open conference----end

//+++START+++ added by xxh for open bus, 2003.6.24
//功能：直接对未被驱动占用的时隙进行上总线操作，用于开放总线
// 参数： ch: 通道
//   ts: 时隙
// 返回 -1: 失败
//   0: 成功
int WINAPI SsmLinkToBus(int ch, int ts)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();

    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmLinkToBus(%d,%d): ", ch, ts);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpBus(pCh)) return -1;

    if (!ValidateBusTs(ts)) return -1;

    HwDll[pCh->nBId].HwLinkToBus(pCh->nBId, pCh->nBCh, int(ts / 32), int(ts % 32));

    APIDEBUG_RETURN_OK
    return 0;

}

//功能：将通道ch至时隙ts的上总线操作断开。
// 返回 -1: 失败
//   0: 成功
int WINAPI  SsmUnLinkToBus(int ch, int ts)
{

#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmUnLinkToBus(%d,%d): ", ch, ts);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpBus(pCh)) return -1;

    if (!ValidateBusTs(ts)) return -1;

    HwDll[pCh->nBId].HwUnLinkToBus(pCh->nBId, pCh->nBCh, int(ts / 32), int(ts % 32));

    //added by xxb, for 解决SsmUnLinkToBus后三汇卡卡间互连无声,2005.06.27.
    HwDll[pCh->nBId].HwLinkToBus(pCh->nBId, pCh->nBCh, int(pCh->BusOp.nToBusCh / 32), int(pCh->BusOp.nToBusCh % 32));

    APIDEBUG_RETURN_OK
    return 0;
}


//功能：时隙到通道的下总线操作。
//  返回 -1: 失败
//   0: 成功
int WINAPI SsmLinkFromBus(int ts, int ch)
{

#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmLinkFromBus(%d,%d): ", ts, ch);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpBus(pCh)) return -1;

    if (!ValidateBusTimeSlot(ts)) return -1;

    HwDll[pCh->nBId].HwLinkFromBus(pCh->nBId, pCh->nBCh, int(ts / 32), int(ts % 32));

    APIDEBUG_RETURN_OK
    return 0;
}

//+++start+++ added by xxh for Linkfrom_vol, 2003.11.21
//功能：时隙到通道的下总线操作，并且可以调节音量
//return: -1-->fail      0-->ok
int WINAPI SsmLinkFromBusEx(int ts, int ch, int nVol)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmLinkFromBus(%d,%d): ", ts, ch);
    }

#endif
    if (!SsmApiIsOpen())     return -1;

    if (!ValidateAppCh(ch))    return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpBus(pCh))    return -1;

    if (!ValidateBusTimeSlot(ts))  return -1;

    if (!ValidateLinkToVlm(nVol))  return -1;

    //+++START+++ Add by pgy for APE-1 Support ATP-24A/PCIe & ATP-24A/PCIe+,2008/08/21
    //if (pCh->nBoardModel == SSM_ATP_24A_PCI)//sc-3874
	if((pCh->nBoardModel == SSM_ATP_24A_PCI) || (pCh->nBoardModel == SSM_DST_24B_PCI))//sc-3874
    {
        return -1;
    }

    //+++END+++ Add by pgy for APE-1 Support ATP-24A/PCIe & ATP-24A/PCIe+,2008/08/21

    HwDll[pCh->nBId].HwLinkFromBus(pCh->nBId, pCh->nBCh, int(ts / 32), int(ts % 32));

    HwDll[pCh->nBId].HwSetLinkFromBusVolume(pCh->nBId, pCh->nBCh, int(ts / 32), int(ts % 32), nVol);

    APIDEBUG_RETURN_OK
    return 0;
}

//+++end+++   added by xxh for LinkFrom_vol, 2003.11.21

//功能：将时隙至通道的下总线操作断开。
//  返回 -1: 失败
//   0: 成功
int WINAPI SsmUnLinkFromBus(int ts, int ch)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmUnLinkFromBus(%d,%d): ", ts, ch);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!QueryOpBus(pCh)) return -1;

    if (!ValidateBusTimeSlot(ts)) return -1;

    HwDll[pCh->nBId].HwUnLinkFromBus(pCh->nBId, pCh->nBCh, int(ts / 32), int(ts % 32));

    APIDEBUG_RETURN_OK
    return 0;
}

//+++END+++ added by xxh for open bus, 2003.6.24


//+++start+++added by xxh for 混合放音, 2003.6.24
//功能：放音下总线，用于将ch2通道的文件放音数据下到ch1的混音器中。
//return:   -1: fail
//    0: success
int WINAPI SsmListenToPlay(int ch1, int vlm1, int ch2)
{
    int ts, st;
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();

    if (Cfg.bApiDbg)
    {
        //*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        wsprintf(szDbgApi, "<API> SsmListenToPlay(%d,%d,%d): ", ch1, vlm1, ch2);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch1) || !ValidateAppCh(ch2)) return -1;

    PCH_INFO pCh1 = &Board[pAppCh[ch1].nBId].pCh[pAppCh[ch1].nBCh];

    PCH_INFO pCh2 = &Board[pAppCh[ch2].nBId].pCh[pAppCh[ch2].nBCh];

    if (!ValidateRecCh(pCh2)) return -1;

    if (!QueryOpBus(pCh2)) return -1;

    //if(!ValidateBusTs(ts)) return -1;

	//added by yy for MN-366
	if (!QueryOpPlay(pCh2)) return -1;

    if (!SetChPlayVolume(pCh2, vlm1))
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch1,ch2);

#endif
        return -1;
    }

	//masked by yy for MN-366
    //if (SsmSetPlayVolume(ch2, vlm1) == -1)
    //    return -1;

    ts = pCh2->BusOp.nPlayTs;

    st = pCh2->BusOp.nPlayST;

    HwDll[pCh1->nBId].HwLinkFromBus(pCh1->nBId, pCh1->nBCh, st, ts);

    //APIDEBUG_RETURN_OK//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg)	//SC-4055
	{
		strcat(szDbgApi, "return=OK");
		OutputDbgviewMsg(ch1,ch2,szDbgApi);
	}
#endif
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    return 0;
}

//功能：停止放音下总线
//return: -1: failure
//   0:success
int WINAPI SsmUnListenToPlay(int ch1, int ch2)
{
    int ts, st;
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        //*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        wsprintf(szDbgApi, "<API> SsmUnListenToPlay(%d,%d): ", ch1, ch2);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch1) || !ValidateAppCh(ch2)) return -1;

    PCH_INFO pCh1 = &Board[pAppCh[ch1].nBId].pCh[pAppCh[ch1].nBCh];

    PCH_INFO pCh2 = &Board[pAppCh[ch2].nBId].pCh[pAppCh[ch2].nBCh];

    if (!ValidateRecCh(pCh2))return -1;

    if (!QueryOpBus(pCh2)) return -1;

    ts = pCh2->BusOp.nPlayTs;

    st = pCh2->BusOp.nPlayST;

    HwDll[pCh1->nBId].HwUnLinkFromBus(pCh1->nBId, pCh1->nBCh, st, ts);

    //APIDEBUG_RETURN_OK//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
	if (Cfg.bApiDbg)	//SC-4055
	{
		strcat(szDbgApi, "return=OK");
		OutputDbgviewMsg(ch1,ch2,szDbgApi);
	}
#endif
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    return 0;
}

//+++end+++added by xxh for 混合放音, 2003.6.24

//+++begin+++ added by xxb, for SsmClearChBusLink, 2005.02.02
int WINAPI SsmClearChBusLink(int nCh)
{
    BOOL bRet = TRUE;
//+++START+++ added by zyq for 20061019-bug-跟踪不到总线操作函数的调用, 2006.10.19
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = nCh; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmClearChBusLink(%d): ", nCh);
    }

#endif
//+++ END +++ added by zyq for 20061019-bug-跟踪不到总线操作函数的调用, 2006.10.19
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(nCh)) return -1;

    PCH_INFO pCh = &Board[pAppCh[nCh].nBId].pCh[pAppCh[nCh].nBCh];

    if (!QueryOpBus(pCh)) return -1;

    if (pCh->ConfOp.bEnOpConf
            && pCh->ConfOp.nGrpId != -1
            && pCh->ConfOp.nMemberId != -1)
    {
        EnterCriticalSection(&Conf.csConfLock);
#ifdef OS_MSWIN
        __try
#endif
        {
            bRet = ExitConfGroup(pCh, FALSE);
        }
#ifdef OS_MSWIN
        __finally
#endif
        {
            LeaveCriticalSection(&Conf.csConfLock);
        }
    }

    int ch;

    PCH_INFO pChLink;

    while (pCh->BusOp.nTotListener > 0)
    {
        ch = pCh->BusOp.pnListenerCh[pCh->BusOp.nTotListener-1];

        if (!ValidateAppCh(ch))
		{
			pCh->BusOp.nTotListener--;
			continue;					//added by xxh for SC-2198, 2009.8.3
		}
        pChLink = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

        UnLinkTwoCh(pCh, pChLink);
    }

    while (pCh->BusOp.nTotChS > 0)
    {
        ch = pCh->BusOp.pnChS[pCh->BusOp.nTotChS-1];

        if (!ValidateAppCh(ch)) 
		{
			pCh->BusOp.nTotChS--;
			continue;					//added by xxh for SC-2198, 2009.8.3
		}
        pChLink = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

        UnLinkTwoCh(pChLink, pCh);
    }

    if (!bRet) return -1;

    APIDEBUG_RETURN_OK //added by zyq for 20061019-bug-跟踪不到总线操作函数的调用, 2006.10.19
    return 0;
}//+++end+++ added by xxb, for SsmClearChBusLink, 2005.02.02

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@shv-240a-ct/pci Fuction@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

//+++start+++ added by xxh for support shv, 2006.8.30

int GetMaxFreeVCh()
{
    int nSize1 = 0;
    int nSize2 = 0;

    if (!Cfg.wVChQueueLen) return 0;

    if (Cfg.wVChQueueOut < Cfg.wVChQueueIn)
    {
        nSize1 = Cfg.wVChQueueIn - Cfg.wVChQueueOut;
        nSize2 = 0;
    }
    else if (Cfg.wVChQueueOut > Cfg.wVChQueueIn)
    {
        nSize1 = Cfg.wVChQueueLen - Cfg.wVChQueueOut;
        nSize2 = Cfg.wVChQueueIn;
    }

    return (nSize1 + nSize2);
}

//Validate ch NO
BOOL ValidateVCh(PCH_INFO pCh)
{
    if (pCh->nHwChType != SHV_CH)
    {
        wsprintf(szSsmErrMsg, "Error ch Type!");
        wErrorCode = C_ERROR_INVALID_APPCH;
#ifdef SHP_A3_TRACE
		APIDEBUG_PROLOG();
        if (Cfg.bApiDbg)
        {
            wsprintf(szDbgApi0, "return=ERROR: %s", szSsmErrMsg);
            strcat(szDbgApi, szDbgApi0);
            OutputDbgviewMsg(pCh->nAppCh, szDbgApi);
        }

#endif
        return FALSE;
    }
    else
        return TRUE;
}

BOOL ValidateBindVCh(PCH_INFO pVCh)
{
    if (pVCh->BusOp.nBindCh < 0)
    {
        return TRUE;
    }
    else
    {
        wsprintf(szSsmErrMsg, "already has bound VCh!");
        wErrorCode = C_ERROR_OP_FAILURE;
#ifdef SHP_A3_TRACE
		APIDEBUG_PROLOG();
        if (Cfg.bApiDbg)
        {
            wsprintf(szDbgApi0, "return=ERROR: %s", szSsmErrMsg);
            strcat(szDbgApi, szDbgApi0);
            OutputDbgviewMsg(pVCh->nAppCh, szDbgApi);
        }

#endif
        return FALSE;
    }
}

BOOL ValidateChType(PCH_INFO pCh)
{
    if (pCh->nHwChType == SHV_CH || pCh->nHwChType == SOFTFAX_CH)
    {
        wsprintf(szSsmErrMsg, "ch type not support!");
        wErrorCode = C_ERROR_OP_FAILURE;
#ifdef SHP_A3_TRACE
		APIDEBUG_PROLOG();
        if (Cfg.bApiDbg)
        {
            wsprintf(szDbgApi0, "return=ERROR: %s", szSsmErrMsg);
            strcat(szDbgApi, szDbgApi0);
            OutputDbgviewMsg(pCh->nAppCh, szDbgApi);
        }

#endif
        return FALSE;
    }

    return TRUE;
}

BOOL ValidateSetEffect(PCH_INFO pCh)
{
    if (pCh->BusOp.nBindCh == -1)
    {
        wsprintf(szSsmErrMsg, "NO VCh Bound!");
        wErrorCode = C_ERROR_OP_FAILURE;
        return FALSE;
    }
    else
    {
        return TRUE;
    }
}

BOOL ValidateUnBindVCh(PCH_INFO pVCh)
{
    if (pVCh->BusOp.nBindCh >= 0)
        return TRUE;
    else
    {
        wsprintf(szSsmErrMsg, "%d has not Bound VCh!",pVCh->nAppCh);
        wErrorCode = C_ERROR_OP_FAILURE;
#ifdef SHP_A3_TRACE
		APIDEBUG_PROLOG();
        if (Cfg.bApiDbg)
        {
            wsprintf(szDbgApi0, "return=ERROR: %s", szSsmErrMsg);
            strcat(szDbgApi, szDbgApi0);
            OutputDbgviewMsg(pVCh->nAppCh, szDbgApi);
        }

#endif
        return FALSE;
    }
}

BOOL ValidateVScale(int iValue)
{
    if (iValue > 220 || iValue < 70)
    {
        wsprintf(szSsmErrMsg, "Parameter out of range! \"iValue=%d\" must be 70~~220!", iValue);
        wErrorCode = C_ERROR_VCH_INVALID_SCALE;
        return FALSE;
    }
    else return TRUE;

}

int PopIdleVCh()
{
    if (Cfg.wVChQueueIn == Cfg.wVChQueueOut ||
            Cfg.pwVChQueue == NULL
       )
        return -3;

    EnterCriticalSection(&csVChQueueLock);

    WORD wRet = Cfg.pwVChQueue[Cfg.wVChQueueOut++];

    if (Cfg.wVChQueueOut == Cfg.wVChQueueLen)
        Cfg.wVChQueueOut = 0;

    LeaveCriticalSection(&csVChQueueLock);

    return (int)wRet;
}

int PushVCh(int iVCh)
{
    if (Cfg.pwVChQueue == NULL || Cfg.wVChQueueLen == 0)
        return -3;

    EnterCriticalSection(&csVChQueueLock);

    Cfg.pwVChQueue[Cfg.wVChQueueIn++] = iVCh;

    if (Cfg.wVChQueueIn == Cfg.wVChQueueLen)
        Cfg.wVChQueueIn = 0;

    LeaveCriticalSection(&csVChQueueLock);

    return 0;
}

int WINAPI ShvGetLinkToBus(int iVCh)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	*DbgApiCh=iVCh;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShvGetLinkToBus(%d): ", iVCh);

#endif
    if (!SsmApiIsOpen())  return -3;

    if (!ValidateAppCh(iVCh)) return -1;

    PCH_INFO pCh = &Board[pAppCh[iVCh].nBId].pCh[pAppCh[iVCh].nBCh];

    if (!ValidateVCh(pCh)) return -2;

    if (!QueryOpBus(pCh)) return -2;
	APIDEBUG_RETURN_INT(pCh->BusOp.nToBusCh);
    return pCh->BusOp.nToBusCh;
}

int WINAPI ShvLinkToBus(int iVCh, int iTs)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = iVCh; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> ShvLinkToBus(%d, %d): ", iVCh, iTs);
    }

#endif
    if (!SsmApiIsOpen())  return -4;

    if (!ValidateAppCh(iVCh)) return -1;

    PCH_INFO pCh = &Board[pAppCh[iVCh].nBId].pCh[pAppCh[iVCh].nBCh];

    if (!ValidateVCh(pCh)) return -2;

    if (!QueryOpBus(pCh)) return -2;

    if (!ValidateBusTs(iTs)) return -3;

    HwDll[pCh->nBId].HwLinkToBus(pCh->nBId, pCh->nBCh, int(iTs / 32), int(iTs % 32));

    pCh->BusOp.nToBusChForVox = pCh->BusOp.nToBusCh;

    pCh->BusOp.nToBusCh = iTs;

    APIDEBUG_RETURN_OK
    return 0;
}

int WINAPI ShvUnLinkToBus(int iVCh, int iTs)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = iVCh; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> ShvUnLinkToBus(%d, %d): ", iVCh, iTs);
    }

#endif
    if (!SsmApiIsOpen())  return -4;

    if (!ValidateAppCh(iVCh)) return -1;

    PCH_INFO pCh = &Board[pAppCh[iVCh].nBId].pCh[pAppCh[iVCh].nBCh];

    if (!ValidateVCh(pCh)) return -2;

    if (!QueryOpBus(pCh)) return -2;

    if (!ValidateBusTs(iTs)) return -3;

    HwDll[pCh->nBId].HwUnLinkToBus(pCh->nBId, pCh->nBCh, int(iTs / 32), int(iTs % 32));

    if (pCh->BusOp.nToBusChForVox != -1)
    {
        pCh->BusOp.nToBusCh = pCh->BusOp.nToBusChForVox;
        pCh->BusOp.nToBusChForVox = -1;
    }

    HwDll[pCh->nBId].HwLinkToBus(pCh->nBId, pCh->nBCh, int(pCh->BusOp.nToBusCh / 32), int(pCh->BusOp.nToBusCh % 32));

    APIDEBUG_RETURN_OK
    return 0;
}

int WINAPI ShvLinkFromBus(int iVCh, int iTs)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	*DbgApiCh=iVCh;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShvLinkFromBus(%d, %d): ", iVCh, iTs);

#endif
    if (!SsmApiIsOpen())   return -4;

    if (!ValidateAppCh(iVCh)) return -1;

    PCH_INFO pCh = &Board[pAppCh[iVCh].nBId].pCh[pAppCh[iVCh].nBCh];

    if (!ValidateVCh(pCh))  return -2;

    if (!QueryOpBus(pCh))  return -2;

    if (!ValidateBusTimeSlot(iTs))  return -3;

    HwDll[pCh->nBId].HwLinkFromBus(pCh->nBId, pCh->nBCh, int(iTs / 32), int(iTs % 32));
	APIDEBUG_RETURN_OK
    return 0;
}

int WINAPI ShvUnLinkFromBus(int iVCh, int iTs)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	*DbgApiCh=iVCh;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShvUnLinkFromBus(%d, %d): ", iVCh, iTs);

#endif
    if (!SsmApiIsOpen())   return -4;

    if (!ValidateAppCh(iVCh)) return -1;

    PCH_INFO pCh = &Board[pAppCh[iVCh].nBId].pCh[pAppCh[iVCh].nBCh];

    if (!ValidateVCh(pCh))  return -2;

    if (!QueryOpBus(pCh))  return -2;

    if (!ValidateBusTimeSlot(iTs))  return -3;

    HwDll[pCh->nBId].HwUnLinkFromBus(pCh->nBId, pCh->nBCh, int(iTs / 32), int(iTs % 32));
	APIDEBUG_RETURN_OK
    return 0;
}

int WINAPI ShvSetVoiceEffect(int iVCh, int iValue)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	*DbgApiCh=iVCh;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShvSetVoiceEffect(%d, %d): ", iVCh, iValue);

#endif
    if (!SsmApiIsOpen())   return -4;

    if (!ValidateAppCh(iVCh)) return -1;

    PCH_INFO pCh = &Board[pAppCh[iVCh].nBId].pCh[pAppCh[iVCh].nBCh];

    if (!ValidateVCh(pCh))  return -2;

    if (!ValidateVScale(iValue)) return -3;

    WORD w = (WORD)iValue;

    HwSendMsgToSys(DLLCMD_SetShvFreq,
                   pCh->nBId,
                   (WORD)pCh->nBCh,
                   sizeof(WORD),
                   (PUCHAR)&w,
                   NULL);
	APIDEBUG_RETURN_OK
    return 0;
}

int WINAPI ShvGetVoiceEffect(int iVCh)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	*DbgApiCh=iVCh;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShvGetVoiceEffect(%d): ", iVCh);

#endif
    if (!SsmApiIsOpen())   return -3;

    if (!ValidateAppCh(iVCh)) return -1;

    int nBId, nBCh;

    nBId = pAppCh[iVCh].nBId;

    nBCh = pAppCh[iVCh].nBCh;

    PCH_INFO pCh = &Board[nBId].pCh[nBCh];

    if (!ValidateVCh(pCh))  return -2;

    LONG lResult;

    HwDll[nBId].HwGetFlag(nBId, nBCh, 129, &lResult);
	APIDEBUG_RETURN_INT(lResult);
    return lResult;
}

int WINAPI SsmBindVCh(int iCh)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	*DbgApiCh=iCh;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmBindVCh(%d): ", iCh);

#endif
    if (!SsmApiIsOpen())   return -5;

    if (!ValidateAppCh(iCh))  return -1;

    int n;

    PCH_INFO pCh = &Board[pAppCh[iCh].nBId].pCh[pAppCh[iCh].nBCh];

    if (!QueryOpBus(pCh))  return -2;

    if (!ValidateChType(pCh)) return -1;

    if (!ValidateBindVCh(pCh)) return -4;

    if ((n = PopIdleVCh()) < 0)
	{
		APIDEBUG_RETURN_INT(n)
		return n;
	}


    if (!ValidateAppCh(n))  return -3;

    int nChBus, nVChBus;

    PCH_INFO pVCh = &Board[pAppCh[n].nBId].pCh[pAppCh[n].nBCh];

    if (!ValidateVCh(pVCh))  return -2;

    nChBus = pCh->BusOp.nToBusCh;

    nVChBus = pVCh->BusOp.nToBusCh;

    HwDll[pCh->nBId].HwUnLinkToBus(pCh->nBId, pCh->nBCh, int(nChBus / 32), int(nChBus % 32));

    HwDll[pVCh->nBId].HwUnLinkToBus(pVCh->nBId, pVCh->nBCh, int(nVChBus / 32), int(nVChBus % 32));

    //HwDll[pCh->nBId].HwLinkToBus(pCh->nBId, pCh->nBCh, int(nVChBus / 32), int(nVChBus % 32));

    HwDll[pCh->nBId].HwSetLinkToBus(pCh->nBId, pCh->nBCh, int(nVChBus / 32), int(nVChBus % 32));

    HwDll[pVCh->nBId].HwLinkToBus(pVCh->nBId, pVCh->nBCh, int(nChBus / 32), int(nChBus % 32));

    HwDll[pVCh->nBId].HwLinkFromBus(pVCh->nBId, pVCh->nBCh, int(nVChBus / 32), int(nVChBus % 32));

    pCh->BusOp.nBindCh = n;

    pVCh->BusOp.nBindCh = iCh;
	APIDEBUG_RETURN_OK//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    return 0;
}

int WINAPI SsmUnBindVCh(int iCh)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	*DbgApiCh=iCh;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmUnBindVCh(%d): ", iCh);

#endif
    if (!SsmApiIsOpen())   return -4;

    if (!ValidateAppCh(iCh))  return -1;

    PCH_INFO pCh = &Board[pAppCh[iCh].nBId].pCh[pAppCh[iCh].nBCh];

    int nVCh = pCh->BusOp.nBindCh;

    if (!QueryOpBus(pCh))  return -2;

    if (!ValidateUnBindVCh(pCh)) return -3;

    if (!ValidateAppCh(nVCh)) return -3;

    PCH_INFO pVCh = &Board[pAppCh[nVCh].nBId].pCh[pAppCh[nVCh].nBCh];

    if (!ValidateVCh(pVCh))  return -2;

    int nChBus = pCh->BusOp.nToBusCh;

    int nVChBus = pVCh->BusOp.nToBusCh;

    HwDll[pVCh->nBId].HwUnLinkToBus(pVCh->nBId, pVCh->nBCh, int(nChBus / 32), int(nChBus % 32));

    HwDll[pVCh->nBId].HwUnLinkFromBus(pVCh->nBId, pVCh->nBCh, int(nVChBus / 32), int(nVChBus % 32));

    HwDll[pCh->nBId].HwUnLinkToBus(pCh->nBId, pCh->nBCh, int(nVChBus / 32), int(nVChBus % 32));

    HwDll[pVCh->nBId].HwLinkToBus(pVCh->nBId, pVCh->nBCh, int(nVChBus / 32), int(nVChBus % 32));

    HwDll[pCh->nBId].HwLinkToBus(pCh->nBId, pCh->nBCh, int(nChBus / 32), int(nChBus % 32));

    pCh->BusOp.nBindCh = -1;

    pVCh->BusOp.nBindCh = -1;

    //return PushVCh(nVCh);//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	int nResult=PushVCh(nVCh);
	APIDEBUG_RETURN_INT(nVCh);
	return nResult;
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
}

int WINAPI SsmSetVoiceEffect(int iCh, int iValue)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	*DbgApiCh=iCh;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetVoiceEffect(%d, %d): ", iCh, iValue);

#endif
    if (!SsmApiIsOpen())   return -4;

    if (!ValidateAppCh(iCh))  return -1;

    PCH_INFO pCh = &Board[pAppCh[iCh].nBId].pCh[pAppCh[iCh].nBCh];

    int nVCh = pCh->BusOp.nBindCh;

    if (!ValidateChType(pCh)) return -1;

    if (!ValidateSetEffect(pCh)) return -2;

    if (!ValidateVScale(iValue)) return -3;

    if (!ValidateAppCh(nVCh)) return -3;

    PCH_INFO pVCh = &Board[pAppCh[nVCh].nBId].pCh[pAppCh[nVCh].nBCh];

    if (!ValidateVCh(pVCh))  return -2;

    WORD w = (WORD)iValue;

    HwSendMsgToSys(DLLCMD_SetShvFreq,
                   pVCh->nBId,
                   (WORD)pVCh->nBCh,
                   sizeof(WORD),
                   (PUCHAR)&w,
                   NULL);
	APIDEBUG_RETURN_OK//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    return 0;

}

int WINAPI SsmGetVoiceEffect(int iCh)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	*DbgApiCh=iCh;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetVoiceEffect(%d): ", iCh);

#endif
    if (!SsmApiIsOpen())   return -3;

    if (!ValidateAppCh(iCh))  return -1;

    PCH_INFO pCh = &Board[pAppCh[iCh].nBId].pCh[pAppCh[iCh].nBCh];

    int nVCh = pCh->BusOp.nBindCh;

    if (!ValidateSetEffect(pCh)) return -2;

    if (!ValidateAppCh(nVCh)) return -2;

    PCH_INFO pVCh = &Board[pAppCh[nVCh].nBId].pCh[pAppCh[nVCh].nBCh];

    if (!ValidateVCh(pVCh))  return -2;

    LONG lResult;

    HwDll[pVCh->nBId].HwGetFlag(pVCh->nBId, pVCh->nBCh, 129, &lResult);
	APIDEBUG_RETURN_LONG(lResult);
    return lResult;
}

int WINAPI SsmGetMaxVCh()
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
	*DbgApiCh=-1;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetMaxVCh(): ");

#endif
    if (!SsmApiIsOpen())   return -1;
	APIDEBUG_RETURN_INT(Cfg.wVChQueueLen - 1)
    return (Cfg.wVChQueueLen - 1);
}

int WINAPI SsmGetMaxFreeVCh()
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetMaxVCh(): ");

#endif
    if (!SsmApiIsOpen())   return -1;

    //return GetMaxFreeVCh();//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	int nResult=GetMaxFreeVCh();
	APIDEBUG_RETURN_INT(nResult);
	return nResult;
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
}

//+++end++ added by xxh for support shv, 2006.8.30

#include "platform/compat.h"
#if defined(OS_MSWIN)
#include <windows.h>
#include <conio.h>
#include <stdio.h>
// #define dprintf(fmt, arg...)
#endif

#define _PCM_CPP

#include "shssm.h"
#include "hwdll.h"
#include "pcm.h"
#include "ss1func.h"
#include "SS1SpyFunc.h"//added by yxh for SS1Spy,2003.06.17
#include "Spy.h"       //added by ouyang for Spy,2003.06.17
#include "tup.h"
#include "Isup.h" //added by xxb, for new no voice res circuit,2005.07.28 

extern BOOL bDblGtwy;
extern DEBUG_OP DbgLog;
extern BOOL Ss7EvtHandler(WORD wEvent, UCHAR ucIpId, WORD wLen, PUCHAR pucData, int nPara);
extern void Spy_Reset_SingleDirect_Linker(BYTE ucDirect); //Add by pgy DPC-1 support DTP-120C serial cards,2008/12/26

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@ HARDWARE FUNCTION @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
// WORD HwGetPcmNumber(int nBId)
// DWORD HwGetPcmRcvrMode(int nBId, int nPcmNo)
// int HwGetPcmSSxMode(int nBId, int nPcmNo)
// int HwGetPcmTS16UseMode(int nBId, int nPcmNo)
// int  HwGetPcmChCallType(int nBId, int nBCh)
// void HwGetPcmAutoCallConfig(int nBId, int nPcmNo, PDWORD pdwEnAutoCall, PDWORD pdwAutoCallDirection)
// int HwPcmTsToBCh(int nBId, UCHAR ucBPcm, UCHAR ucTs);
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//函数名称：WORD HwGetPcmNumber(int nBId)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//函数返回：
// 本卡上PCM链路总数
//功能描述：
// 取得板卡上的PCM总数

//函数名称：DWORD HwGetPcmRcvrMode(int nBId, int nPcmNo)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//输入参数：
// nPcmNo： 板卡上的PCM编号，从0开始编号。
//函数返回：
// 本卡上第nPcmNo个PCM收发器的工作方式，是一个32位数，具体含义参见配置文件中说明。
//功能描述：
// 取得指定PCM链路的时钟模式。

//函数名称：int HwGetPcmSSxMode(int nBId, int nPcmNo)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//输入参数：
// nPcmNo： 板卡上的PCM编号，从0开始编号。
//函数返回：
// 本卡上第nPcmNo个PCM的信令方式，
//  =0：本PCM链路使用ISDN信令（简称ISDN）
//  =1：本PCM链路使用中国1号信令（简称SS1）
//  =7：本PCM链路使用中国7号信令（简称SS7）
//功能描述：
// 取得指定PCM链路的信令模式。

//函数名称：int HwGetPcmTS16UseMode (int nBId, int nPcmNo)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//输入参数：
// nPcmNo： 板卡上的PCM编号，从0开始编号。
//函数返回：
// 本卡上第nPcmNo个PCM的第16时隙使用方式。信令方式，
//  =0：第16时隙作为信令时隙使用。
//  =1：第16时隙作为话路时隙使用。
//功能描述：
// 取得指定PCM链路第16时隙是否作为话路使用。

//函数名称：void HwGetPcmAutoCallConfig(int nBId, int nPcmNo, PDWORD pdwEnAutoCall, PDWORD pdwAutoCallDirection)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//输入参数：
// nPcmNo： 板卡上的PCM编号，从0开始编号。
// PdwEnAutoCall： 返回系统配置文件[BoardId=x]段中EnableAutoCall[i]配置项中的配置信息。
// PdwAutoCallDirection： 返回系统配置文件[BoardId=x]段中AutoCallDirection[i]配置项中的配置信息。
//函数返回：无。
//功能描述：取得板卡上PCM通道的呼叫接续方式

//函数名称：int WINAPI HwPcmTsToBCh(int nBId, UCHAR ucBPcmNo, UCHAR ucTs)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//输入参数：
//nBId：  板卡ID号。
//ucBPcmNo： 卡上PCM序号。
//ucTs：  时隙编号。
//pnBCh：  返回的卡上通道号。
//函数返回： -1： 指定时隙没有配置为一个话路通道。
//>=0：指定时隙在卡上的话路通道编号。
//功能描述：取得板卡上指定时隙对应的话路通道编号。
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@








BOOL GetHwOpPcmLinkProcAddr(int totboard, LPSTR errmsg)
{
    for (int i = 0; i < totboard; i++)
    {
        if (HwQueryOp(i, -1, HW_QUERY_OpPcmLineStatus))
        {
            HwDll[i].HwGetPcmNumber = (LPFHw_W_I) GetProcAddress(HwDll[i].hDll, "HwGetPcmNumber");

            if (HwDll[i].HwGetPcmNumber == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetPcmNumber()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetPcmRcvrMode = (LPFHw_dW_II) GetProcAddress(HwDll[i].hDll, "HwGetPcmRcvrMode");

            if (HwDll[i].HwGetPcmRcvrMode == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetPcmRcvrMode()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetPcmSSxMode = (LPFHw_I_II) GetProcAddress(HwDll[i].hDll, "HwGetPcmSSxMode");

            if (HwDll[i].HwGetPcmSSxMode == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetPcmSSxMode()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetPcmSs7CircuitMap = (LPFHw_I_II) GetProcAddress(HwDll[i].hDll, "HwGetPcmSs7CircuitMap");

            if (HwDll[i].HwGetPcmSs7CircuitMap == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetPcmSs7CircuitMap()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetPcmSs7SignalingTS = (LPFHw_I_II) GetProcAddress(HwDll[i].hDll, "HwGetPcmSs7SignalingTS");

            if (HwDll[i].HwGetPcmSs7SignalingTS == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetPcmSs7SignalingTS()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

			HwDll[i].HwGetPcmSs7MyCtrl = (LPFHw_I_II) GetProcAddress(HwDll[i].hDll, "HwGetPcmSs7MyCtrl");

            if (HwDll[i].HwGetPcmSs7MyCtrl == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetPcmSs7MyCtrl()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetPcmTS16UseMode = (LPFHw_I_II) GetProcAddress(HwDll[i].hDll, "HwGetPcmTS16UseMode");

            if (HwDll[i].HwGetPcmTS16UseMode == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetPcmTS16UseMode()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetPcmChCallType = (LPFHw_I_II) GetProcAddress(HwDll[i].hDll, "HwGetPcmChCallType");

            if (HwDll[i].HwGetPcmChCallType == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetPcmChCallType()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetPcmAutoCallConfig = (LPFHw_V_IIpdWpdW) GetProcAddress(HwDll[i].hDll, "HwGetPcmAutoCallConfig");

            if (HwDll[i].HwGetPcmAutoCallConfig == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetPcmAutoCallConfig()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwPcmTsToBCh = (LPFHw_I_IuCuC) GetProcAddress(HwDll[i].hDll, "HwPcmTsToBCh");

            if (HwDll[i].HwPcmTsToBCh == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwPcmTsToBCh()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
			 //Add by pgy SC-3438 60b fj spy 31 voc,2009/08/26
            HwDll[i].HwGetPcmMaxCh = (LPFHw_I_II) GetProcAddress(HwDll[i].hDll, "HwGetPcmMaxCh");

            if (HwDll[i].HwGetPcmMaxCh == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetPcmMaxCh()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }
    }

    return TRUE;
}


//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@ PCM ROUTINEAPI @@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@


//return:
// FALSE: loading PCM link list failed
// TRUE: loading PCM link list succeed
BOOL InitPcmLinkOp(LPSTR fnShConfig)
{
    int i, k;
    LPCTSTR lpSec;
    char strRead[51], lpKey[50];
	int	pcm, ts;//added by xxb, for new no voice res circuit,2005.07.28 

    nMaxPcm = 0;

    for (i = 0; i < Cfg.nTotalBoards; i++)
    {
        if (Board[i].nState != BS_USABLE) continue;

        if (!HwQueryOp(i, -1, HW_QUERY_OpPcmLineStatus)) continue;

        nMaxPcm += HwDll[i].HwGetPcmNumber(i);

        for (k = 0; k < HwDll[i].HwGetPcmNumber(i); k++)
            Board[i].ucLocalPcmNo[k] = UNDEFINED_LOCALPCMNO;
    }

// if(nMaxPcm == 0) return TRUE;//masked by xxb, for new no voice res circuit,2005.07.28

    lpSec = "PcmInfo";

    //read PCM list information from the config-file
    nMaxPcm = (int) GetPrivateProfileInt(lpSec, "TotalPcm", 0, fnShConfig);
	if(nMaxPcm > MAX_PCM)
	{
		wErrorCode = C_ERROR_INIT_FAILURE;
		wsprintf(szSsmErrMsg,"Init error(Config-file): \"TotalPcm=%d\" out of range! FileName=%s",nMaxPcm,fnShConfig);
		return FALSE;
	}

    for (k = 0; k < nMaxPcm; k++)
    {
        wsprintf(lpKey, "Pcm[%d]", k);
        GetPrivateProfileString(lpSec, lpKey, "-1,-1", strRead, 30, fnShConfig);
        sscanf(strRead, "%d,%d", &PcmInfo[k].nBId, &PcmInfo[k].nBPcm);
    }

    //Validate mapping of PcmList to BoardId:BoardPcm
    int bid, bpcm;

    for (k = 0; k < nMaxPcm; k++)
    {
        PcmInfo[k].nState = PCM_INIT_ERROR;//added by xxb, for new no voice res circuit,2005.07.28
        bid  = PcmInfo[k].nBId;
        bpcm = PcmInfo[k].nBPcm;
        //+++START+++ 数字卡通过配置可使用CAS方式的ChannelBank, 2006.03.08
        UCHAR ucUsageMode;
        char  Section[20];
        wsprintf(Section, "BoardId=%d", bid);
        ucUsageMode = GetPrivateProfileInt(Section, "UsageMode", 0, (LPCTSTR)fnShConfig);

        if (ucUsageMode == 1)continue;

        //+++ END +++ 数字卡通过配置可使用CAS方式的ChannelBank, 2006.03.08
        //+++begin+++ masked by xxb, for new no voice res circuit,2005.07.28
        // if(bid==-1 && bpcm==-1)
        // {
        //  wErrorCode = C_ERROR_INIT_FAILURE;
        //  wsprintf(szSsmErrMsg,"Init error(Config-file): \"Pcm[%d]=\" not defined!",k);
        //  return FALSE;
        // }
        //
        // if(bid<0 || bid>=Cfg.nTotalBoards)
        // {
        //  wErrorCode = C_ERROR_INIT_FAILURE;
        //  wsprintf(szSsmErrMsg,"Init error(Config-file): \"Pcm[%d]=%d,%d\" out of range!",k,bid,bpcm);
        //  return FALSE;
        // }
        //+++end+++ masked by xxb, for new no voice res circuit,2005.07.28

        //+++begin+++ added by xxb, for new no voice res circuit,2005.07.28
        if (-1 == bpcm)
        {
            wErrorCode = C_ERROR_INIT_FAILURE;
            wsprintf(szSsmErrMsg, "Init error(Config-file): \"Pcm[%d]=\" not defined!", k);
            return FALSE;
        }

        if (bid >= Cfg.nTotalBoards)
        {
            wErrorCode = C_ERROR_INIT_FAILURE;
            wsprintf(szSsmErrMsg, "Init error(Config-file): \"Pcm[%d]=%d,%d\" out of range!", k, bid, bpcm);
            return FALSE;
        }

        //+++end+++ added by xxb, for new no voice res circuit,2005.07.28

        if (-1 != bid)   //added by xxb, for new no voice res circuit,2005.07.28
        {
            if (Board[bid].nState != BS_USABLE)
            {
                PcmInfo[k].nState = PCM_INIT_ERROR;
                continue;
            }
            else if (!HwQueryOp(bid, -1, HW_QUERY_OpPcmLineStatus))
            {
                wErrorCode = C_ERROR_INIT_FAILURE;
                wsprintf(szSsmErrMsg, "Init error(Config-file): board specified by \"Pcm[%d]=%d,%d\" not contain PCM link!", k, bid, bpcm);
                return FALSE;
            }

            if (bpcm < 0 || bpcm >= HwDll[bid].HwGetPcmNumber(bid))
            {
                wErrorCode = C_ERROR_INIT_FAILURE;
                wsprintf(szSsmErrMsg, "Init error(Config-file): \"Pcm[%d]=%d,%d\" out of range!", k, bid, bpcm);
                return FALSE;
            }

            Board[bid].ucLocalPcmNo[bpcm] = (UCHAR)k;
        }

        PcmInfo[k].nState = PCM_USABLE;
    }

    //check if repeated BoardId:BoardPcm exists
    for (i = 0; i < nMaxPcm; i++)
    {
        for (k = 0; k < nMaxPcm; k++)
        {
            if (k == i) continue;

            if (PcmInfo[k].nBId == PcmInfo[i].nBId && PcmInfo[k].nBPcm == PcmInfo[i].nBPcm)
            {
                wErrorCode = C_ERROR_INIT_FAILURE;
                wsprintf(szSsmErrMsg, "Init error(Config-file): duplicated definition! \"Pcm[%d]=%d,%d\" and \"Pcm[%d]=%d,%d\"",
                         i, PcmInfo[i].nBId, PcmInfo[i].nBPcm, k, PcmInfo[k].nBId, PcmInfo[k].nBPcm);
                return FALSE;
            }
        }
    }

    //Initializing the PCM link information struct
    for (k = 0; k < nMaxPcm; k++)
    {
        if (PcmInfo[k].nState != PCM_USABLE) continue;

        PPCM_INFO p = &PcmInfo[k];

        if (-1 != p->nBId)   //added by xxb, for new no voice res circuit,2005.07.28
        {
            PHW_DLL fpHw = &HwDll[p->nBId];

            fpHw->HwGetPcmAutoCallConfig(p->nBId, p->nBPcm, &p->dwEnableAutoCall, &p->dwAutoCallDirection);
            p->dwRcvrMode     = fpHw->HwGetPcmRcvrMode(p->nBId, p->nBPcm);
            p->nSSx           = fpHw->HwGetPcmSSxMode(p->nBId, p->nBPcm);
            p->wPcmLinkStatus = 0xffff;

            if (p->nSSx == 7)
            {
                p->nSs7SignalingTS = fpHw->HwGetPcmSs7SignalingTS(p->nBId, p->nBPcm);
				p->nSs7MyCtrl = fpHw->HwGetPcmSs7MyCtrl(p->nBId, p->nBPcm);
            }

            p->bTS16AsCircuit = fpHw->HwGetPcmTS16UseMode(p->nBId, p->nBPcm);

            //make information for transfers from PcmTs to application channel
            //p->dwSTUsed = 0x0;//0

			p->wMaxChOnPcm = fpHw->HwGetPcmMaxCh(p->nBId, p->nBPcm); //Add by pgy SC-3438 60b fj spy 31 voc,2009/08/26
			p->nStartAppCh = -1;
			p->nEndAppCh = -1;
            for (UCHAR ts = 0; ts < 32; ts++)
            {
                p->nBCh[ts] = fpHw->HwPcmTsToBCh(p->nBId, (UCHAR)(p->nBPcm), (UCHAR)ts);

                if (p->nBCh[ts] >= 0)
                {
                    PCH_INFO pCh = &(Board[p->nBId].pCh[p->nBCh[ts]]);

                    if (pCh->nAppCh != -1)
                    {
						pCh->octid = p->nBPcm / 8;	//数字通道这里赋值，octid。
                        pAppCh[pCh->nAppCh].nLogicPcm = k;
                        pAppCh[pCh->nAppCh].nBPcm     = p->nBPcm;
                        pAppCh[pCh->nAppCh].nTs       = ts;
                        // p->dwSTUsed |= 1<<ts;
						//+++start+++ added by netwolf for 数字网关获取分组方便
						if(p->nStartAppCh == -1 || p->nStartAppCh >= pCh->nAppCh)
							p->nStartAppCh = pCh->nAppCh;
						if(p->nEndAppCh == -1 || p->nEndAppCh <= pCh->nAppCh)
							p->nEndAppCh = pCh->nAppCh;
						//+++ end +++ added by netwolf for 数字网关获取分组方便
                    }
                }
            }

			printf("pcm=%d startappch=%d endappch=%d\n", k, p->nStartAppCh, p->nEndAppCh);

            if (p->nSSx == 7)
            {
                p->wBeginRangeCnt = 0;
                p->dwSTUsed = fpHw->HwGetPcmSs7CircuitMap(p->nBId, p->nBPcm);
                {
                    int  begin = -1;
                    int end = -1;
                    int b = 0;
                    WORD *pw;

                    while (b < 32)
                    {
                        if (p->dwSTUsed & (1 << b))
                        {
                            if (begin == -1)
                            {
                                begin = b;
                                end = b;
                            }
                            else end = b;
                        }
                        else
                        {
                            if (begin >= 0)
                            {
                                p->wStBeginRange[p->wBeginRangeCnt] = begin;
                                p->wStBeginRange[p->wBeginRangeCnt] <<= 8;
                                p->wStBeginRange[p->wBeginRangeCnt] |= end - begin;
                                begin = -1;
                                end = -1;
                                p->wBeginRangeCnt++;
                            }
                        }

                        b++;
                    }

                    if (begin >= 0)
                    {
                        pw = &p->wStBeginRange[p->wBeginRangeCnt];

                        *pw = begin;

                        *pw <<= 8;

                        *pw |= end - begin;

                        p->wBeginRangeCnt++;
                    }
                }
            }
        }

        //+++begin+++ added by xxb, for new no voice res circuit,2005.07.28
        else
        {
            p->nSSx = 7;
            p->nSs7SignalingTS = 16;
            p->bTS16AsCircuit = 1;

            for (ts = 0; ts < 32; ts++)
            {
                p->nBCh[ts] = -1;
            }

            p->wPcmLinkStatus = 0x0000;
        }//+++end+++ added by xxb, for new no voice res circuit,2005.07.28

        p->wOldSs1SyncMask = 0xffff & SS1Cfg.wPcmSyncMask; //appended by cxg for Ss1PcmSync->StateTrans, 2002.08.15

        p->dwSsmQueryLocalPCMBlockState = 0XFFFFFFFF;

        p->nSsmGetRemotePCMBlockStatus = -100;

        p->wSsmGetPcmLinkStatus = 0xffff;

        p->wCicPcm = 0xffff;  // appended by cxg for Ver.3.3.1, 03.12,2002

        p->nDpcIndex = 0;  // appended by cxg for multi-DPC,2002.04.02

        p->wSpyPcmId = 0xFFFF; //added by ouyang for spy,2003.7.31


        p->nSs7_XUP = 0;// 缺省为TUP for isup//added by ouyang for isup,2003.9.20
    }

    //+++begin+++ added by xxb, for new no voice res circuit,2005.07.28
    for (pcm = 0; pcm < MAX_ISUP_LINK; pcm++)
    {
        for (ts = 0; ts < 32; ts++)
        {
            IsupCfg.wCicToCicIdx[pcm][ts] = INVALID_ISUPCIC_INDEX;
        }
    }

    for (pcm = 0; pcm < MAX_TUP_LINK; pcm++)
    {
        for (ts = 0; ts < 32; ts++)
        {
            TupCfg.wCicToCicIdx[pcm][ts] = INVALID_CIC_INDEX;
        }
    }

    //+++end+++ added by xxb, for new no voice res circuit,2005.07.28

    return TRUE;
}

extern int WriteToFile1(char *filename, char* info, int flag);

//入口参数：
// wPcmLinkStatus：PCM链路工作状态，各比特为1时含义如下所述：
//  bit0 = 1:  数字中继卡接收端基本祯同步丢失
//  bit1 = 1:  数字中继卡接收端基本祯同步丢失时间大于100ms
//  bit2 = 1:  数字中继卡接收端复祯同步丢失
//  bit3 = 1:  数字中继卡接收端CRC复祯同步丢失
//  bit4 = 1:  数字中继卡收到对端奇祯失步对告信号
//  bit5 = 1:  数字中继卡收到对端全1告警信息
//  bit6 = 1:  数字中继卡收到对端16时隙全1告警信息
//  bit7 = 1:  数字中继卡接收端PCM信号丢失
//  bit8 = 1:  数字中继卡收到对端辅助告警(AUXiliary alarm Pattern)
//  bit9 = 1:  数字中继卡收到对端复祯失步对告
void PCM_OnLinkStatusChange(UCHAR ucLocalPcmNo, WORD wPcmLinkStatus)
{
    WORD  w;
    UCHAR  ucTs;
    int   nEvent;
    char  s[50];
    PPCM_INFO p;

    if (ucLocalPcmNo == UNDEFINED_LOCALPCMNO ||
            PcmInfo[ucLocalPcmNo].nState != PCM_USABLE)
        return;

    p = &PcmInfo[ucLocalPcmNo];

	//add for sc4323, 2010-7-20
	int new_st, old_st ;
	new_st = wPcmLinkStatus & 0x0002 ;
	old_st = p->wPcmLinkStatus & 0x0002 ;
	if ( new_st !=  old_st  )
		p->wTimeCnt =0 ;
	//add for sc4323, 2010-7-20

	if (p->wPcmLinkStatus == 0) //只有从同步变成不同步才报警！
	{
		char szWarning[256] = { 0 };
		sprintf(szWarning, "WARNING:State of E1's link %2d changes to 0x%04x, Please Check!", ucLocalPcmNo, wPcmLinkStatus);
		WriteToFile1("ErrorData", szWarning, 0);
		WriteToFile1("warning.log", szWarning, 1);
	}

    p->wPcmLinkStatus = wPcmLinkStatus;

    if (NO_EVENT != nEventWorkMode)//added by xxb,for 事件驱动,2004.09.08
    {
        EventFilter(E_CHG_PcmLinkStatus, ucLocalPcmNo, p->wPcmLinkStatus);
    }

	if(DbgLog.nSystemInfoLogEnable==OUTPUT_TO_LOG||DbgLog.nSystemInfoLogEnable==OUTPUT_TO_DEBUGVIEW)
	{
		char buf[100];
		/***start added by tlg for DS-11449 2012.07.11*****/
		if( (Cfg.nWhoSupplySysClock == p->nBId) && ((PcmInfo[ucLocalPcmNo].dwRcvrMode&0x03)==0 ||(PcmInfo[ucLocalPcmNo].dwRcvrMode&0x03)==1))
		{
			wsprintf(buf, "Pcm %d Link Status Change and the New PcmLinkStatus=0x%x,Pcm %d supply the Master clock!!! ",ucLocalPcmNo,wPcmLinkStatus,ucLocalPcmNo);
		}	
		else
		{
			wsprintf(buf, "Pcm %d Link Status Change and the New PcmLinkStatus=0x%x",ucLocalPcmNo,wPcmLinkStatus);
		}
		/***end added by tlg for DS-11449 2012.07.11*****/
		PrintSystemInfo(buf,FALSE);
	}
	
	/* mask by JK, for sc-4107, begin
	//链路断开持续一段时间后>600ms 才确认链路断开
	//+++START+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/26
	if ((p->nSSx == SSX_ISDN || p->nSSx == SSX_ISDN_NET) && Board[p->nBId].bRunAsSpy)	//only modify for spy cards
	{
		
		if (p->wPcmLinkStatus & 0x0002)
		{
			PSPYISDN pSpyIsdn = &SpyInfo.SpyIsdn;
			for (int i=0; i<pSpyIsdn->nMaxSpyPcm; i++) 
			{
				//ISDN监控排序调度
				PSPYPCMINFO pS = pSpyIsdn->pSpyPCMInfo[i];
				PSINGLESPYPCMINFO pSS;
				
				pSS = &pS->SingleSpyPcmInfo[0];
				if (pSS->ucLocalPcmNo == ucLocalPcmNo)	//判断断线的是否为ISDN监控PCM
				{
					Spy_Reset_SingleDirect_Linker(i*2);
				}
				pSS = &pS->SingleSpyPcmInfo[1];
				if (pSS->ucLocalPcmNo == ucLocalPcmNo)	//判断断线的是否为ISDN监控PCM
				{
					Spy_Reset_SingleDirect_Linker(i*2+1);
				}
			}
		}
	}
	//+++END+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/26
    //mask by JK, for sc-4107, end
	*/
	/******************start****added by *tlg*for SC-6424**********/
	if (Board[p->nBId].bRunAsSpy)	//only modify for spy cards
	{
		if (p->wPcmLinkStatus & 0x0002)
		{
			for (int i=0; i<SpyInfo.nMaxSpyPCM; i++) 
			{
				//ISDN监控排序调度
				PSPYPCMINFO pS = &pSpyPCMInfo[i];
				PSINGLESPYPCMINFO pSS;
				pSS = &pS->SingleSpyPcmInfo[0];
				if (pSS->ucLocalPcmNo == ucLocalPcmNo)
				{
					pS->SingleSpyPcmInfo[0].ucLinkState = 0;
				}
				pSS = &pS->SingleSpyPcmInfo[1];
				if (pSS->ucLocalPcmNo == ucLocalPcmNo)
				{
					pS->SingleSpyPcmInfo[1].ucLinkState = 0;
				}
			}
		}
		else
		{
			for (int i=0; i<SpyInfo.nMaxSpyPCM; i++) 
			{
				//ISDN监控排序调度
				PSPYPCMINFO pS = &pSpyPCMInfo[i];
				PSINGLESPYPCMINFO pSS;
				pSS = &pS->SingleSpyPcmInfo[0];
				if (pSS->ucLocalPcmNo == ucLocalPcmNo)
				{
					pS->SingleSpyPcmInfo[0].ucLinkState = 1;
				}
				pSS = &pS->SingleSpyPcmInfo[1];
				if (pSS->ucLocalPcmNo == ucLocalPcmNo)
				{
					pS->SingleSpyPcmInfo[1].ucLinkState = 1;
				}
			}
		}
	}
	/******************end****added by *tlg*for SC-6424**********/	
	if (p->nSSx == SSX_SS7 && !p->bTS16AsCircuit)
    {
        Ss7EvtHandler(E_LINKSTATE_CHANGED, MASTER_IPID, 0, NULL, p->nSs7LinkInedx);

        if (bDblGtwy)
            Ss7EvtHandler(E_LINKSTATE_CHANGED, SLAVE_IPID, 0, NULL, p->nSs7LinkInedx);
    }

    if (p->nSSx == SSX_SS1)
    {
		//add for sc4323, 2010-7-20
//		if (new_st)
//			p->wTimeCnt = 999 ;
		//add for sc4323, 2010-7-20

        w = p->wPcmLinkStatus & SS1Cfg.wPcmSyncMask;

        if (p->wOldSs1SyncMask != w && (p->wOldSs1SyncMask == 0 || w == 0)) //指定的同步信号发生变化
        {
            if (w == 0)
            {
                wsprintf(s, "%d# PCM link sync. found", ucLocalPcmNo);
                nEvent = E_PCM_SYNCOK;
            }
            else
            {
                wsprintf(s, "%d# PCM link sync. loss", ucLocalPcmNo);
                nEvent = E_PCM_SYNCLOS;
            }

            //OutputDebugString(s); //masked by xxh for write api to log, 2006.12.14
            OutputDbgviewMsg(s); //added by xxh for writea api to log, 2006.12.14

            for (ucTs = 0; ucTs < 32; ucTs++)
            {
                //if(p->nBCh[ucTs] >= 0) //masked by yxh for SS1Spy, 2003.06.24
                // SS1CallProc(&(Board[p->nBId].pCh[p->nBCh[ucTs]]), nEvent);
                //++START++ added by yxh for SS1Spy, 2003.06.30
                if ((p->nBCh[ucTs] >= 0))
                {
                    if (!Board[p->nBId].bRunAsSpy) //接续过程
                    {
                        SS1CallProc(&(Board[p->nBId].pCh[p->nBCh[ucTs]]), nEvent);
                    }
                    else       //监控过程
                    {
                        if (nEvent == E_PCM_SYNCOK)
                        {
                            Spy_SS1OnRcvMsg(E_SPY_CICPCMSYN_OK, &(Board[p->nBId].pCh[p->nBCh[ucTs]]), NULL, 0);
                        }
                        else
                        {
                            Spy_SS1OnRcvMsg(E_SPY_CICPCMSYN_LOS, &(Board[p->nBId].pCh[p->nBCh[ucTs]]), NULL, 0);
                        }
                    }
                }

                //++END++   added by yxh for SS1Spy, 2003.06.30

            }

            p->wOldSs1SyncMask = w;
        }
    }
}

BOOL ValidatePcmNo(int nPcmNo)
{
    if (nMaxPcm < 0)
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported because no PCM link is defined!");
#ifdef SHP_A3_TRACE 
		APIDEBUG_PROLOG();
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        APIDEBUG_APPEND_ERRMSG // appended by cxg,02.20,2002 for API-DEBUG
#endif
        return FALSE;
    }

    if (nPcmNo < 0 || nPcmNo >= nMaxPcm)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Parameter out of range! \"PcmNumber=%d\"", nPcmNo);
#ifdef SHP_A3_TRACE 
		APIDEBUG_PROLOG();
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        APIDEBUG_APPEND_ERRMSG // appended by cxg,02.20,2002 for API-DEBUG
#endif
        return FALSE;
    }

    if (PcmInfo[nPcmNo].nState != PCM_USABLE)
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Unsupported operation because PCM not initialized! \"PcmNumber=%d\"", nPcmNo);
#ifdef SHP_A3_TRACE 
		APIDEBUG_PROLOG();
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        APIDEBUG_APPEND_ERRMSG // appended by cxg,02.20,2002 for API-DEBUG
#endif
        return FALSE;
    }

	return TRUE;
}

BOOL ValidateCBNo(int nPcmNo)
{
    if (nMaxPcm < 0)
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported because no PCM link is defined!");
#ifdef SHP_A3_TRACE 
		APIDEBUG_PROLOG();
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        APIDEBUG_APPEND_ERRMSG // appended by cxg,02.20,2002 for API-DEBUG
#endif
        return FALSE;
    }

    if (nPcmNo < 0 || nPcmNo >= nMaxPcm)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Parameter out of range! \"PcmNumber=%d\"", nPcmNo);
#ifdef SHP_A3_TRACE 
		APIDEBUG_PROLOG();
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        APIDEBUG_APPEND_ERRMSG // appended by cxg,02.20,2002 for API-DEBUG
#endif
       return FALSE;
    }

    return TRUE;
}

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@ API FUNCTION @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@


//****************************************************************************
//RETURN：
// -1:  error occured
// >=0: total PCM links in system
//****************************************************************************
int nSsmGetMaxPcm = -100;
int WINAPI SsmGetMaxPcm()
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmGetMaxPcm(): ");
    }

#endif
    if (!SsmApiIsOpen()) return -1;

#ifdef SHP_A3_TRACE
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
	if(Cfg.bApiDbg ) //&& nSsmGetMaxPcm!=nMaxPcm) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        nSsmGetMaxPcm = nMaxPcm;
        APIDEBUG_RETURN_INT(nMaxPcm);
    }

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
    return nMaxPcm;
}

//****************************************************************************
//输入参数：
// nPcmNo：  PCM编号，从0开始编号.
// pnBoardId：  本PCM链路在所在硬件板卡的ID编号
// pnBoardPcmNo： 本PCM链路在硬件板卡上的编号
// pnSSxMode:  返回本PCM链路使用的信令
//  =0：  本PCM链路使用ISDN信令（简称ISDN）
//  =1：  本PCM链路使用中国1号信令（简称SS1）
//  =7：  本PCM链路使用中国7号信令（简称SS7）
// pdwRcvrMode: 返回本PCM链路接收器的工作模式，包含32比特，各比特定义如下：
//  Bit1,Bit0: 本PCM的时钟方式
//   =00： 线路同步方式主时钟
//   =01： 自振荡方式主时钟
//   =10： 从时钟
//   =11： 保留
//  Bit2:  PCM物理链路方式
//   =0： PCM链路采用120欧姆双绞线
//   =1： PCM链路采用75欧姆同轴电缆
//  Bit3:  PCM接收器是否对收到的信令（16时隙）进行消抖处理
//   =0： 不进行消抖处理（缺省值）
//   =1： 进行14ms的消抖处理
//  Bit4:  话路数据隔位反转功能（ADI）
//   =0： 取消话路数据隔位反转(ADI)功能（缺省值）
//   =1： 允许话路数据隔位反转(ADI)功能
//  Bit6,Bit5: 本PCM接收均衡器的增益
//   =00： PCM链路接收均衡器增益由硬件自动控制(缺省值)
//   =01： PCM链路接收均衡器无增益
//   =10： PCM链路接收均衡器有12db增益
//   =11： PCM链路接收均衡器有6db增益
//   Bit7: 保留，可设置为0。
//  Bit15~Bit8:  本PCM链路消除抖动的控制字
//  Bit31~Bit16: 保留, 可设置为0
// pdwEnableAutoCall： 本PCM链路32个时隙自动接续允许控制字（32比特），最高位比特（bit31）
//      对应时隙0，最低位比特（bit0）对应于时隙31。相应比特为1表示允许自动
//      接续，为0表示禁止自动接续。0时隙的控制位将被驱动程序自动忽略。
// pdwAutoCallDirection： 本PCM链路32个时隙自动接续的方向控制字（32比特），最高位比特（bit31）
//       对应时隙0，最低位比特（bit0）对应于时隙31。为0表示该时隙作为入
//       中继通道（只允许自动呼入）使用。0时隙的控制位将被驱动程序自动忽略。
//RETURN：
// -1:  error occured
// >=0: total PCM links in system
//****************************************************************************
int WINAPI SsmGetPcmInfo(int nPcmNo, int* pnSSxMode, int* pnBoardId, int* pnBoardPcmNo, int* pnUsePcmTS16,
                         PDWORD pdwRcvrMode, PDWORD pdwEnableAutoCall, PDWORD pdwAutoCallDirection)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmGetPcmInfo(%d,0x%08x,0x%08x,0x%08x,0x%08x,0x%08x,0x%08x,0x%08x): ",
                 nPcmNo, pnSSxMode, pnBoardId, pnBoardPcmNo, pnUsePcmTS16,
                 pdwRcvrMode, pdwEnableAutoCall, pdwAutoCallDirection);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nPcmNo)) return -1;

    *pnSSxMode = PcmInfo[nPcmNo].nSSx;

    *pnBoardId = PcmInfo[nPcmNo].nBId;

    *pnBoardPcmNo = PcmInfo[nPcmNo].nBPcm;

    *pnUsePcmTS16 = (int) PcmInfo[nPcmNo].bTS16AsCircuit;

    *pdwRcvrMode = PcmInfo[nPcmNo].dwRcvrMode;

    *pdwEnableAutoCall = PcmInfo[nPcmNo].dwEnableAutoCall;

    *pdwAutoCallDirection = PcmInfo[nPcmNo].dwAutoCallDirection;

    APIDEBUG_RETURN_OK  // appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}
//+++start+++ added by netwolf for 数字网关分组方便，2013.05.17
int WINAPI SsmGetPcmInfoEx(int nPcmNo, int* pnSSxMode,  int* pnUsePcmTS16,int *pnStartAppCh,int *pnEndAppCh)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmGetPcmInfoEx(%d,0x%08x,0x%08x,0x%08x,0x%08x): ",
			nPcmNo, pnSSxMode, pnUsePcmTS16,pnStartAppCh,pnEndAppCh);
    }
	
#endif
    if (!SsmApiIsOpen()) return -1;
	
    if (!ValidatePcmNo(nPcmNo)) return -1;
	
    *pnSSxMode = PcmInfo[nPcmNo].nSSx;
	
    *pnUsePcmTS16 = (int) PcmInfo[nPcmNo].bTS16AsCircuit;
	
	*pnStartAppCh = PcmInfo[nPcmNo].nStartAppCh;

	*pnEndAppCh = PcmInfo[nPcmNo].nEndAppCh;

    APIDEBUG_RETURN_OK  // appended by cxg,02.20,2002 for API-DEBUG
		return 0;
}
//+++ end +++ added by netwolf for 数字网关分组方便，2013.05.17

//+++START+++ added by yxh for SetPcmClockMode, 2005.06.28
//****************************************************************************
//输入参数：
// nPcmNo：  PCM编号，从0开始编号.
// nClockMode:  时钟模式
//     =0, 线路同步方式主时钟
//     =1, 自振荡方式主时钟
//     =2, 从时钟
//函数返回：
// -1:  error occured
//  0:  operation succeeds
int WINAPI SsmSetPcmClockMode(int nPcmNo, int nClockMode)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetPcmClockMode(%d,%d): ", nPcmNo, nClockMode);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nPcmNo)) return -1;

    int nBId = PcmInfo[nPcmNo].nBId;

    if (!Board[nBId].bOpenClock)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Board of this pcm not open clock!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return -1;
    }

    if (nClockMode != 0)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Parameter out of range! nClockMode=%d", nClockMode);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return -1;
    }

    UCHAR uc = (UCHAR)nClockMode;

    if (!HwSendMsgToSys(DLLCMD_SetPcmClockMode,
                        nBId,
                        PcmInfo[nPcmNo].nBPcm,
                        sizeof(UCHAR),
                        &uc,
                        NULL))
    {
        wErrorCode = C_ERROR_OP_FAILURE;
        wsprintf(szSsmErrMsg, "HwSendMsgToSys Failure!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return -1;
    }

    for (int i = 0; i < nMaxPcm; i++)
    {
        if (PcmInfo[i].nBId == nBId)
        {
            PcmInfo[i].dwRcvrMode &= 0xfffffffc;
            PcmInfo[i].dwRcvrMode |= 0x2;
        }
    }

    PcmInfo[nPcmNo].dwRcvrMode &= 0xfffffffc;

    DWORD dw = (DWORD)nClockMode;
    dw &= 0x3;
    PcmInfo[nPcmNo].dwRcvrMode |= dw;
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg)DVApiShowOK();
	#endif
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

    return 0;
}


//add by pgy for SC-4193  ntype = 1 is E1 power up/down, nType = 0 is E1 backup;
int WINAPI SsmSetPcmPowerDown(int nPcmNo, int nPowerMode, int nType)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmSetPcmPowerDown(%d,%d): ", nPcmNo, nPowerMode);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nPcmNo)) return -1;

    int nBId = PcmInfo[nPcmNo].nBId;


    UCHAR uc[2];
    uc[0] = (UCHAR)nPowerMode;
    uc[1] = (UCHAR)nType;

    if (!HwSendMsgToSys(DLLCMD_SetPcmPowerDown,
                        nBId,
                        PcmInfo[nPcmNo].nBPcm,
                        sizeof(UCHAR)*2,
                        (UCHAR *)uc,
                        NULL))
    {
        wErrorCode = C_ERROR_OP_FAILURE;
        wsprintf(szSsmErrMsg, "HwSendMsgToSys SetPcmPowerDown Failure!");
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError();

#endif
        return -1;
    }

    return 0;
}
//end add by pgy for SC-4193

//+++ END +++ added by yxh for SetPcmClockMode, 2005.06.28

//****************************************************************************
//输入参数：
// nPcmNo：   PCM编号，从0开始编号。
// pwPcmLinkStatus: 返回的PCM链路状态(bit15...bit0，其中bit0为最低有效位)，
//      bit15~bit0全为0时表示PCM链路工作状态正常。返回值各比特
//      为1时含义如下所述：
//      bit0 = 1:  PCM链路接收端基本祯同步丢失
//      bit1 = 1:  PCM链路接收端基本祯同步丢失时间大于100ms
//      bit2 = 1:  PCM链路接收端复祯同步丢失
//      bit3 = 1:  PCM链路接收端CRC复祯同步丢失
//      bit4 = 1:  PCM链路收到对端奇祯失步对告信号
//      bit5 = 1:  PCM链路收到对端全1告警信息
//      bit6 = 1:  PCM链路收到对端16时隙全1告警信息
//      bit7 = 1:  PCM链路接收端PCM信号丢失
//      bit8 = 1:  PCM链路收到对端辅助告警(AUXiliary alarm Pattern)
//      bit9 = 1:  PCM链路收到对端复祯失步对告
//      bit10 =1: 8E1/16E1
//      其余比特： 保留，全部为0。
//函数返回：
// -1:  error occured
//  0:  operation succeeds
//****************************************************************************
int WINAPI SsmGetPcmLinkStatus(int nPcmNo, PWORD pwPcmLinkStatus)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetPcmLinkStatus(%d,0x%08x): ", nPcmNo, pwPcmLinkStatus);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nPcmNo)) return -1;

    *pwPcmLinkStatus = PcmInfo[nPcmNo].wPcmLinkStatus;

#ifdef SHP_A3_TRACE
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
	if(Cfg.bApiDbg ) //&& PcmInfo[nPcmNo].wSsmGetPcmLinkStatus!=(*pwPcmLinkStatus)) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        PcmInfo[nPcmNo].wSsmGetPcmLinkStatus = (*pwPcmLinkStatus);
        wsprintf(szDbgApi0, "return=OK:  PcmLinkStatus=0x%04x", *pwPcmLinkStatus);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
#endif
    return 0;
}

int WINAPI SsmGetIPbyDomainName(char* DomainName, char *IPAddress)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetIPbyDomainName(DomainName%s): ", DomainName);

#endif
    if (!SsmApiIsOpen()) return -1;

	SipGetIPbyDomainName(DomainName, IPAddress);

	return 0;

}
int WINAPI SsmPcmTsToCh(int nLocalPcmNo, int nTs)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmPcmTsToCh(%d,%d): ", nLocalPcmNo, nTs);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nLocalPcmNo)) return -1;

    if (nTs < 0 || nTs > 31)
    {
        wsprintf(szSsmErrMsg, "Ts=%d out of range", nTs); // appended by cxg,02.20,2002 for API-DEBUG
        APIDEBUG_APPEND_ERRMSG        // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    PPCM_INFO p = &PcmInfo[nLocalPcmNo];

    if (p->nBCh[nTs] == -1)
    {
        wsprintf(szSsmErrMsg, "No channel is linked with Ts=%d", nTs); // appended by cxg,02.20,2002 for API-DEBUG
        APIDEBUG_APPEND_ERRMSG        // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }
    else
    {
        APIDEBUG_RETURN_INT(Board[p->nBId].pCh[p->nBCh[nTs]].nAppCh);  // appended by cxg,02.20,2002 for API-DEBUG
        return Board[p->nBId].pCh[p->nBCh[nTs]].nAppCh;
    }
}

//RETURN:
//-1: specified channel is not a PCM channel
//>=0: specified channel is a PCM channel
int WINAPI SsmChToPcmTs(int ch, int* pnLocalPcmNo, int* pnTs)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmChToPcmTs(%d,0x%08x,0x%08x): ", ch, pnLocalPcmNo, pnTs);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    *pnLocalPcmNo = pAppCh[ch].nLogicPcm;

    *pnTs         = pAppCh[ch].nTs;

#ifdef SHP_A3_TRACE
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return=%d:  LocalPcmNo=%d, Ts=%d", pAppCh[ch].nLogicPcm, *pnLocalPcmNo, *pnTs);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
#endif
    return pAppCh[ch].nLogicPcm;
}


//+++START+++ Add by pgy for SC-1585 Channel bank link disconnect,2008/08/27
int WINAPI SsmGetCbChStatus(int ch, PWORD pwCBChStatus)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetCbChStatus(%d,0x%08x): ", ch, pwCBChStatus);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    *pwCBChStatus = pCh->wCbChStatus;

#ifdef SHP_A3_TRACE
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
	if(Cfg.bApiDbg ) //&& pCh->wSsmGetCbChStatus!= (*pwCBChStatus) ) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->wSsmGetCbChStatus = (*pwCBChStatus);
        wsprintf(szDbgApi0, "return=OK:  CbChStatus=0x%04x", (*pwCBChStatus));
        strcat(szDbgApi, szDbgApi0);
        //OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		OutputDbgviewMsg(ch,szDbgApi);		//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    }

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
#endif
    return 0;
}

//+++END+++ Add by pgy for SC-1585 Channel bank link disconnect,2008/08/27


#include "platform/compat.h"
#if defined(OS_MSWIN)
#include <windows.h>
#include <conio.h>
#include <stdio.h>
// #define dprintf(fmt, arg...)
#endif

#define _PCM_CPP

#include "shssm.h"
#include "pcm.h"


#include "../ss7/server.impl-ss7server/TcpIp.h"

extern BOOL bDblGtwy;
extern BOOL Ss7EvtHandler(WORD wEvent, UCHAR ucIpId, WORD wLen, PUCHAR pucData, int nPara);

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










//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@ PCM ROUTINEAPI @@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@


//return:
// FALSE: loading PCM link list failed
// TRUE: loading PCM link list succeed
BOOL InitPcmLinkOp(LPSTR fnShConfig)
{
    int k;
    //Initializing the PCM link information struct

    for (k = 0; k < nMaxPcm; k++)
    {
        PPCM_INFO p = &PcmInfo[k];

        p->wPcmLinkStatus = wDefaultPcmLinkStatus;

        p->dwSsmQueryLocalPCMBlockState = 0XFFFFFFFF;
        p->nSsmGetRemotePCMBlockStatus = -100;
        p->wSsmGetPcmLinkStatus = 0xffff;

        p->wCicPcm = 0xffff;  // appended by cxg for Ver.3.3.1, 03.12,2002
        p->nDpcIndex = 0;  // appended by cxg for multi-DPC,2002.04.02

        p->nBPcm = k;
        p->nSSx = 7;
        p->nBId = 0;
        p->bTS16AsCircuit = 1;
        p->nState = PCM_USABLE;
        p->nSs7SignalingTS = -1; //added by xxb for 060213-Bug-北京敏讯通,2006.2.14

        //make information for transfers from PcmTs to application channel

        for (UCHAR ts = 0; ts < 32; ts++)
        {
            p->nBCh[ts] = 32 * k + ts;

            if (p->nBCh[ts] >= 0)
            {
                PCH_INFO pCh = &(Board[p->nBId].pCh[p->nBCh[ts]]);

                if (pCh->nAppCh != -1)
                {
                    pAppCh[pCh->nAppCh].nLogicPcm = k;
                    pAppCh[pCh->nAppCh].nBPcm     = p->nBPcm;
                    pAppCh[pCh->nAppCh].nTs       = ts;
                }
            }
        }

        p->nSs7_XUP = 0;// 缺省为TUP for isup//added by ouyang for isup,2003.9.20

        //+++start+++ added by xxb,for 060628-bug-北京敏讯通-使用Isup协议，发现呼损率大,2006.9.15
        p->dwSTUsed = 0;
        p->wBeginRangeCnt = 0;

        for (int i = 0; i < 16; i++)
        {
            p->wStBeginRange[i] = 0;
        }//+++end+++ added by xxb,for 060628-bug-北京敏讯通-使用Isup协议，发现呼损率大,2006.9.15
    }

    return TRUE;
}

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
    PPCM_INFO p;


    p = &PcmInfo[ucLocalPcmNo];
    p->wPcmLinkStatus = wPcmLinkStatus;

    if (p->nSSx == SSX_SS7 && !p->bTS16AsCircuit)
    {
        Ss7EvtHandler(E_LINKSTATE_CHANGED, MASTER_IPID, 0, NULL, p->nSs7LinkInedx);

        if (bDblGtwy)
            Ss7EvtHandler(E_LINKSTATE_CHANGED, SLAVE_IPID, 0, NULL, p->nSs7LinkInedx);
    }

}


BOOL ValidatePcmNo(int nPcmNo)
{
    APIDEBUG_PROLOG();
	if (nMaxPcm < 0)
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported because no PCM link is defined!");
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        APIDEBUG_APPEND_ERRMSG // appended by cxg,02.20,2002 for API-DEBUG
        return FALSE;
    }

    if (nPcmNo < 0 || nPcmNo >= nMaxPcm)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Parameter out of range! \"PcmNumber=%d\"", nPcmNo);
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        APIDEBUG_APPEND_ERRMSG // appended by cxg,02.20,2002 for API-DEBUG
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
int WINAPI ShgGetMaxPcm()
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> ShgGetMaxPcm(): ");
    }

    if (!SsmApiIsOpen()) return -1;

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg && nSsmGetMaxPcm != nMaxPcm)
    {
        nSsmGetMaxPcm = nMaxPcm;
        APIDEBUG_RETURN_INT(nMaxPcm);
    }

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
    return nMaxPcm;
}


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
//      其余比特： 保留，全部为0。
//函数返回：
// -1:  error occured
//  0:  operation succeeds
//****************************************************************************
int WINAPI ShgGetPcmLinkStatus(int nPcmNo, PWORD pwPcmLinkStatus)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgGetPcmLinkStatus(%d,0x%08x): ", nPcmNo, pwPcmLinkStatus);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nPcmNo)) return -1;

    *pwPcmLinkStatus = PcmInfo[nPcmNo].wPcmLinkStatus;

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg && PcmInfo[nPcmNo].wSsmGetPcmLinkStatus != (*pwPcmLinkStatus))
    {
        PcmInfo[nPcmNo].wSsmGetPcmLinkStatus = (*pwPcmLinkStatus);
        wsprintf(szDbgApi0, "return=OK:  PcmLinkStatus=0x%04x", *pwPcmLinkStatus);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.121.4
    }

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}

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
//      其余比特： 保留，全部为0。
//函数返回：
// -1:  error occured
//  0:  operation succeeds
//****************************************************************************
int WINAPI ShgSetPcmLinkStatus(int nPcmNo, WORD wPcmLinkStatus)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgSetPcmLinkStatus(%d,%d): ", nPcmNo, wPcmLinkStatus);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidatePcmNo(nPcmNo)) return -1;

    PcmInfo[nPcmNo].wPcmLinkStatus = wPcmLinkStatus;

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return=OK:  PcmLinkStatus=%d", wPcmLinkStatus);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}


int WINAPI ShgPcmTsToCh(int nLocalPcmNo, int nTs)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> ShgPcmTsToCh(%d,%d): ", nLocalPcmNo, nTs);
    }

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
int WINAPI ShgChToPcmTs(int ch, int* pnLocalPcmNo, int* pnTs)
{
    APIDEBUG_PROLOG();
	// appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> ShgChToPcmTs(%d,0x%08x,0x%08x): ", ch, pnLocalPcmNo, pnTs);

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    *pnLocalPcmNo = pAppCh[ch].nLogicPcm;

    *pnTs         = pAppCh[ch].nTs;

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi0, "return=%d:  LocalPcmNo=%d, Ts=%d", pAppCh[ch].nLogicPcm, *pnLocalPcmNo, *pnTs);
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
    return pAppCh[ch].nLogicPcm;
}

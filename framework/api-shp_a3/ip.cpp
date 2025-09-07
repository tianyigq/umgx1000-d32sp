//#ifndef OS_LINUX
// #define OS_MSWIN
//#endif

#ifdef OS_LINUX
extern "C"
{
#include "compat.h"
#elif defined(OS_MSWIN)
#include <windows.h>
#include <stdio.h>
#include <crtdbg.h>
#endif

#include "hwdll.h"
#include "shssm.h"

    SHSSM_CPP void regTxIPDataTxToRtp(BOOL bH323, LPVOID lpTxIPDataToRtp)
    {
        HwRegTxIPDataToRtp(bH323, lpTxIPDataToRtp);

        return;
    }

    SHSSM_CPP void regRxIPDataRxFromRtp(BOOL bH323, LPVOID lpRxIPDataFromRtp)
    {
        HwRegRxIPDataFromRtp(bH323, lpRxIPDataFromRtp);

        return;
    }

    SHSSM_CPP BOOL startRxIPDataFromRtp(int ch, int nCodec, PDWORD pdwRxUser)
    {
        int nBId = pAppCh[ch].nBId;
        int nBCh = pAppCh[ch].nBCh;

        return HwStartRxIPDataFromRtp(nBId, nBCh, nCodec, pdwRxUser);

    }

    SHSSM_CPP BOOL onRcvOutBandDtmf(int ch, CHAR cDtmf)
    {
        int nBId = pAppCh[ch].nBId;
        int nBCh = pAppCh[ch].nBCh;
        BOOL ret = 0;

        ret = HwOnRcvOutBandDtmf(nBId, nBCh, cDtmf);

        return(ret);
    }

    SHSSM_CPP BOOL startTxIPDataToRtp(int ch,  int nCodec, PDWORD pdwUser)
    {
        int    nBId = pAppCh[ch].nBId;
        int    nBCh = pAppCh[ch].nBCh;
        PCH_INFO  pCh = &Board[nBId].pCh[nBCh];
        BOOL   ret = 0;

#ifdef IP_DEBUG
        DbgPrint("startTxIPDataToRtp(0X%X)", ch);
#endif

        // set Codec
        pCh->ipChInfo.upStrmInfo.status  = ST_IP_TXING;
        pCh->ipChInfo.dwnStrmInfo.status = ST_IP_TXING;
        pCh->ipChInfo.dwnStrmInfo.nCodec = nCodec;
        pCh->ipChInfo.upStrmInfo.nCodec = nCodec;
        pCh->ipChInfo.pdwUser = pdwUser;

        ret = HwStartTxIPDataToRtp(nBId, nBCh, nCodec, pdwUser);

        return ret;

    }

    SHSSM_CPP BOOL closeIPChan(int ch)
    {
        //+++++Add by SniffXu: for check exception
        if (0 > ch)
        {
            return FALSE;
        }

        //-----Add by SniffXu: for check exception

        int nBId = pAppCh[ch].nBId;

        int nBCh = pAppCh[ch].nBCh;

        PCH_INFO pCh = &Board[nBId].pCh[nBCh];

        BOOL ret = TRUE;

        pCh->ipChInfo.upStrmInfo.status  = ST_IP_IDLE;

        pCh->ipChInfo.dwnStrmInfo.status = ST_IP_IDLE;

        ret = HwCloseIPChan(nBId, nBCh);

        //DbgPrint("closeIPChan(%d): %d", ch, ret);

        return ret;
    }

    /*
     * 获取IP卡协议类型
     */
    SHSSM_CPP int getIPCardProtocType(int nBId)
    {
        return Cfg.IPCfg.nBoardChType[nBId];
    }

//SHSSM_CPP BOOL chkIPCardProtocType(BOOL bH323)
    SHSSM_CPP BOOL CheckSIPSupport()
    {
        int nBId;

        for (nBId = 0; nBId < Cfg.nTotalBoards; nBId++)
        {
			if (Board[nBId].nState != BS_USABLE) continue;

            if (SIP_PROTOC == getIPCardProtocType(nBId))
            {
                return TRUE;
            }
			if(MEDIA_PROTOC == getIPCardProtocType(nBId))
			{
				return TRUE;
			}
        }

        return FALSE;
    }

    SHSSM_CPP BOOL CheckH323Support()
    {
        int nBId;

        for (nBId = 0; nBId < Cfg.nTotalBoards; nBId++)
        {
			if (Board[nBId].nState != BS_USABLE) continue;

            if (H323_PROTOC == getIPCardProtocType(nBId))
            {
                return TRUE;
            }
        }

        return FALSE;
    }


//+++START+++ added by helei for voip-group,2006.12.28
    SHSSM_CPP void regCloseIPChanAck(BOOL bH323, LPVOID lpCloseIPChanAck)
    {
        HwRegCloseIPChanAck(bH323, lpCloseIPChanAck);
        return;
    }

//+++ END +++ added by helei for voip-group,2006.12.28


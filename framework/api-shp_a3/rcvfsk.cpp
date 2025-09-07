#include "platform/compat.h"
#if defined(OS_MSWIN)
#include <windows.h>
// #define dprintf(fmt, arg...)
#endif

#define _RCV_FSK_CPP

#include "shssm.h"
#include "hwdll.h"

int HwStartRcvFSK(int nBId, int nBCh, PUCHAR pucBuf, WORD wSize);
int HwCloseRcvFSK(int nBId, int nBCh, int nReason);
int HwAdjustBuffer(int nBId, int nBCh, PUCHAR pucBuf, WORD wSize);

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@ RECEIVE FSK OPERATION @@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
// int HwStartRcvFSK(int nBId, int nBCh);
// int HwCloseRcvFSK(int nBId, int nBCh, int nReason);
// int HwAdjustBuffer(PUCHAR pucBuf, WORD wSize);
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

int HwStartRcvFSK(int nBId, int nBCh, PUCHAR pucBuf, WORD wSize)
{
    PCH_INFO pCh = &Board[nBId].pCh[nBCh];
    PRCVFSK_OP pRcvFsk = &pCh->RcvFskOp;
    FIFOMSGITEM  Item;

    FIFO_Map(&pRcvFsk->RxFskQ, "RcvFsk", pucBuf, wSize, 0, 0);

    pRcvFsk->dwTotalBytes = 0;
    pRcvFsk->bSys100msTimeout = FALSE;

    Item.Head.ucCommand = DLLCMD_START_RCVFSK;
    Item.Head.wPara = nBCh;
    Item.Head.wDataLen = 0;

    return (int)HwSendMsgToSys(Item.Head.ucCommand,
                               nBId,
                               Item.Head.wPara,
                               Item.Head.wDataLen,
                               (unsigned char *)Item.Msg.ucN,
                               NULL);
}

int HwAdjustBuffer(int nBId, int nBCh, PUCHAR pucBuf, WORD wSize)
{
    PCH_INFO pCh = &Board[nBId].pCh[nBCh];
    PRCVFSK_OP pRcvFsk = &pCh->RcvFskOp;

    FIFO_AddSize(&pRcvFsk->RxFskQ, wSize);
    return 0;
}

int HwCloseRcvFSK(int nBId, int nBCh, int nReason)
{
    PCH_INFO pCh = &Board[nBId].pCh[nBCh];
    PRCVFSK_OP pRcvFsk = &pCh->RcvFskOp;
    FIFOMSGITEM Item;

    Item.Head.ucCommand = DLLCMD_STOP_RCVFSK;
    Item.Head.wPara = nBCh;
    Item.Head.wDataLen = 0;

    return (int)HwSendMsgToSys(Item.Head.ucCommand,
                               nBId,
                               Item.Head.wPara,
                               Item.Head.wDataLen,
                               (unsigned char *)Item.Msg.ucN,
                               NULL);
}


//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@ SSM-LAYER FUNCTION @@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
void DumpMemory(UCHAR ch, PUCHAR lpbMem, USHORT uiTotalBytes)
{
    // Local variables
    USHORT  uiIdx;
    static CHAR szText[1000];
    CHAR szTemp[10];
    PUCHAR p = lpbMem;

    // Initialize variables
    szText[0] = 0;

    for (uiIdx = 0; uiIdx < uiTotalBytes; uiIdx++)
    {
        if ((uiIdx % 16) == 0)
            strcat(szText, "\r\n");

        wsprintf(szTemp, "%02x ", *p++);

        strcat(szText, szTemp);
    }

    DbgPrint("# %u DumpMemory %08x %u Bytes: \r\n %s", ch, lpbMem, uiTotalBytes, szText);
} // End of function DumpMemory

//***********************************************************
//**********************在8MS定时器中处理********************
//***********************************************************
int FSK_RcvHandler(PCH_INFO pCh, int nEvent, PUCHAR pucData)
{
    DWORD dwDeltaTime;
    WORD wCnt;
    WORD wTmp; //added by xxh for rcv 512 fsk, 2006.10.26
    int  i, j;
    PRCVFSK_OP pRcvFsk = &pCh->RcvFskOp;
    unsigned char *puc;

    switch (nEvent)
    {
    case E_TIMER_8MS:

        if (pCh->nRcvFskStep == S_RCVFSK_IDLE) break;

        //总超时判断
        dwDeltaTime = *pCh->pdwHwIntCnt - pRcvFsk->dwTime0;

        dwDeltaTime *= 8;

        if (dwDeltaTime > pRcvFsk->dwCnt)
        {
            pRcvFsk->wValidRcvLen = pRcvFsk->wReceivedLen - pRcvFsk->ucMarkOffset;
            pRcvFsk->ucRcvStat = CHKFSK_TIMEUP_END;

            pCh->nRcvFskStep = S_RCVFSK_IDLE;

            HwCloseRcvFSK(pCh->nBId, pCh->nBCh, pRcvFsk->ucRcvStat);

            if (NO_EVENT != nEventWorkMode)  // added by xxb,for 事件驱动,2004.05.14
            {
                EventFilter(E_PROC_RcvFSK, pCh->nAppCh, pRcvFsk->ucRcvStat);
            }

            return 0;
        }

        break;

    case E_RCVFSK_DATA:    // FSK接收到数据

        if (pCh->nRcvFskStep == S_RCVFSK_IDLE) break;

        pRcvFsk->wReceivedLen = (WORD)pRcvFsk->dwTotalBytes;

        switch (pCh->nRcvFskStep)
        {
        case S_RCVFSK_WaitEndCode: //结束符

            for (wCnt = 0, i = 0; i < pRcvFsk->wReceivedLen; i++)
            {
                if (pRcvFsk->pucBuf[i] == pRcvFsk->ucEndCode)
                {

                    if (++wCnt == pRcvFsk->wEndCodeCnt)
                    {
                        pRcvFsk->wValidRcvLen = i + 1;
                        pRcvFsk->wValidRcvLen -= pRcvFsk->wEndCodeCnt;

                        pRcvFsk->ucRcvStat = CHKFSK_ENDCODE_END;
                        pCh->nRcvFskStep = S_RCVFSK_IDLE;

                        HwCloseRcvFSK(pCh->nBId, pCh->nBCh, pRcvFsk->ucRcvStat);

                        if (NO_EVENT != nEventWorkMode)  // added by xxb,for 事件驱动,2004.05.14
                        {
                            EventFilter(E_PROC_RcvFSK, pCh->nAppCh, pRcvFsk->ucRcvStat);
                        }

                        return 0;
                    }
                }
                else wCnt = 0;
            }

            break;

        case S_RCVFSK_WaitMark: //在前10个字节中寻找起始码字
            //+++BEGIN+++ Added by pgy for SC-952 4b/usb SsmStartRcvFSK_II函数收fsk，数据不完整,2008/05/12

            if (pRcvFsk->wReceivedLen < 3) //(II函数至少需要2个字节，III函数至少需要3个字节，故设置为3)数据量不足，不能够找到fsk数据的真实长度,故等待下一个接收事件。
            {
                pCh->nRcvFskStep =  S_RCVFSK_WaitMark;
                return 0;
            }

            //+++END+++ Added by pgy for SC-952 4b/usb SsmStartRcvFSK_II函数收fsk，数据不完整,2008/05/12
            for (i = 0; i < pRcvFsk->wReceivedLen; i++)
            {
                //DbgPrint("pucBug[%d] %d", i, pRcvFsk->pucBuf[i]);
                // masked by xxb,for fix pucMarkCodeBuf local bug,2005.02.28
                //puc = pRcvFsk->pucMarkPtr;
                // added by xxb,for fix pucMarkCodeBuf local bug,2005.02.28
                puc = pRcvFsk->ucMarkPtr;
                j = pRcvFsk->ucMarkCnt;

                while (j--)
                {
                    if (pRcvFsk->pucBuf[i] == *puc++)
                    {
                        //DbgPrint("Get Flag 0x%x receivelen %d   Lenflag %d",
                        // pRcvFsk->pucBuf[i],pRcvFsk->wReceivedLen, pRcvFsk->ucLenFlag);
                        pRcvFsk->ucMarkOffset = i;

                        if (pRcvFsk->ucMarkOffset < pRcvFsk->wReceivedLen)
                        {
                            // get FSK message length.
                            //masked by xxh for rcv 512 fsk, 2006.10.26
                            //pRcvFsk->wMaxLen = pRcvFsk->pucBuf[pRcvFsk->ucMarkOffset + 1] + 3 + pRcvFsk->ucMarkOffset;
                            //+++start+++ added by xxh for rcv 512 Fsk, 2006.10.26
                            if (!pRcvFsk->ucLenFlag)
                                pRcvFsk->wMaxLen = pRcvFsk->pucBuf[pRcvFsk->ucMarkOffset + 1] + 3 + pRcvFsk->ucMarkOffset;
                            else
                            {
                                memcpy(&wTmp, pRcvFsk->pucBuf + pRcvFsk->ucMarkOffset + 1, 2);
                                wTmp = ((wTmp >> 8) & 0xFF) + ((wTmp << 8) & 0xFF00);
                                //DbgPrint("Fsk Len %d", wTmp);
                                pRcvFsk->wMaxLen = wTmp + 4 + pRcvFsk->ucMarkOffset;
                            }

                            //+++end+++  added by xxh for rcv 512 Fsk, 2006.10.26
                            pCh->nRcvFskStep =  S_RCVFSK_WaitMsgEnd;
                        }
                        else
                        {
                            pCh->nRcvFskStep = S_RCVFSK_WaitMsgSize;
                        }

                        return 0;
                    }
                }

                if (i >= 10) break;
            }

            if (pRcvFsk->wReceivedLen >= 10) //can't found begin code.
            {
                pCh->nRcvFskStep = S_RCVFSK_WaitLen;
            }

            break;

        case S_RCVFSK_WaitMsgSize:

            if (pRcvFsk->wReceivedLen > pRcvFsk->ucMarkOffset)
            {
                //masked by xxh for rcv 512 fsk, 2006.10.26
                //pRcvFsk->wMaxLen = pRcvFsk->pucBuf[pRcvFsk->ucMarkOffset+1] + 3 + pRcvFsk->ucMarkOffset;
                //+++start+++ added by xxh for rcv 512 fsk, 2006.10.26
                if (!pRcvFsk->ucLenFlag)
                    pRcvFsk->wMaxLen = pRcvFsk->pucBuf[pRcvFsk->ucMarkOffset+1] + 3 + pRcvFsk->ucMarkOffset;
                else
                {
                    memcpy(&wTmp, pRcvFsk->pucBuf + pRcvFsk->ucMarkOffset + 1, 2);
                    wTmp = ((wTmp >> 8) & 0xFF) + ((wTmp << 8) & 0xFF00);
                    pRcvFsk->wMaxLen = wTmp + 4 + pRcvFsk->ucMarkOffset;
                    //DbgPrint("Fsk Len222 %d", wTmp);
                }

                //+++end+++  added by xxh for rcv 512 fsk, 2006.10.26
                HwAdjustBuffer(pCh->nBId, pCh->nBCh, pRcvFsk->pucBuf, pRcvFsk->wMaxLen); //通知HWDLL改变队列尺寸

                pCh->nRcvFskStep = S_RCVFSK_WaitMsgEnd;
            }

            break;

        case S_RCVFSK_WaitMsgEnd:
        case S_RCVFSK_WaitLen:

            if (pRcvFsk->wReceivedLen >= pRcvFsk->wMaxLen)
            {
                if (pCh->nRcvFskStep == S_RCVFSK_WaitMsgEnd)
                    pRcvFsk->ucRcvStat = CHKFSK_FORMAT_END;
                else if (pCh->nRcvFskStep == S_RCVFSK_WaitLen)
                    pRcvFsk->ucRcvStat = CHKFSK_LENGTH_END;

                pRcvFsk->wValidRcvLen = pRcvFsk->wMaxLen - pRcvFsk->ucMarkOffset;

                pCh->nRcvFskStep = S_RCVFSK_IDLE;

				HwCloseRcvFSK(pCh->nBId, pCh->nBCh, pRcvFsk->ucRcvStat);	//SC-3801 收完一次fsk要关闭fsk！
                if (NO_EVENT != nEventWorkMode)
                    EventFilter(E_PROC_RcvFSK, pCh->nAppCh, pRcvFsk->ucRcvStat);

                return 0;
            }

            break;
        }

        //长度满足
        if (pRcvFsk->wReceivedLen >= pRcvFsk->wMaxLen
                && pCh->nRcvFskStep != S_RCVFSK_WaitMark
                && pCh->nRcvFskStep != S_RCVFSK_WaitMsgSize)
        {
            pRcvFsk->wValidRcvLen = pRcvFsk->wMaxLen - pRcvFsk->ucMarkOffset;

            if (pCh->nRcvFskStep == S_RCVFSK_WaitMsgEnd)
                pRcvFsk->ucRcvStat = CHKFSK_FORMAT_END;
            else
                pRcvFsk->ucRcvStat  = CHKFSK_LENGTH_END;

            pCh->nRcvFskStep = S_RCVFSK_IDLE;

            //return HwCloseRcvFSK(pCh->nBId, pCh->nBCh, pRcvFsk->ucRcvStat);
            HwCloseRcvFSK(pCh->nBId, pCh->nBCh, pRcvFsk->ucRcvStat);

            if (NO_EVENT != nEventWorkMode)
                EventFilter(E_PROC_RcvFSK, pCh->nAppCh, pRcvFsk->ucRcvStat);

            return 0;
        }

        break;

    case E_RCVFSK_100MS_TIMEOUT: // FSK接收100ms超时

        if (pCh->nRcvFskStep == S_RCVFSK_IDLE) break;

        //100ms超时判断, sys自动停收
        pRcvFsk->ucRcvStat = CHKFSK_100MS_TIMEOUT;

        //如果收指定格式的FSK数据，判断是否满足长度
        if ((pCh->nRcvFskStep == S_RCVFSK_WaitEndCode
                || pCh->nRcvFskStep == S_RCVFSK_WaitMsgSize
                || pCh->nRcvFskStep == S_RCVFSK_WaitMsgEnd
                || pCh->nRcvFskStep == S_RCVFSK_WaitLen)
                && (pRcvFsk->wReceivedLen >= pRcvFsk->wMaxLen))
        {
            if (pCh->nRcvFskStep == S_RCVFSK_WaitMsgEnd)
                pRcvFsk->ucRcvStat = CHKFSK_FORMAT_END;
            else pRcvFsk->ucRcvStat = CHKFSK_LENGTH_END;
        }

        pRcvFsk->wValidRcvLen = pRcvFsk->wReceivedLen - pRcvFsk->ucMarkOffset;

        pCh->nRcvFskStep = S_RCVFSK_IDLE;

        // added by xxb,for 事件驱动,2004.05.14
		HwCloseRcvFSK(pCh->nBId, pCh->nBCh, pRcvFsk->ucRcvStat);	//SC-3801 收完一次fsk要关闭fsk！
        if (NO_EVENT != nEventWorkMode) EventFilter(E_PROC_RcvFSK, pCh->nAppCh, pRcvFsk->ucRcvStat);

        return 1;

    case E_APP_STARTRCVFSK_II:
        if (pCh->nRcvFskStep != S_RCVFSK_IDLE)
        {
            wsprintf(szSsmErrMsg, "HwStartRcvFSK_II() failed! Operation unopened");
            return 0;
        }

        //为接收数据分配缓冲区
        if (pRcvFsk->pucBuf)
        {
            free(pRcvFsk->pucBuf);
            pRcvFsk->pucBuf = NULL;
        }

        pRcvFsk->pucBuf = (PUCHAR)malloc(pRcvFsk->wMaxLen + 50); //+50 防止缓冲区过小，掉数据

        if (pRcvFsk->pucBuf == NULL)
        {
            wsprintf(szSsmErrMsg, "malloc memory failed!");
            return 0;
        }

        pRcvFsk->dwTime0  = *pCh->pdwHwIntCnt;

        pRcvFsk->ucRcvStat  = CHKFSK_RECEIVING;
        pRcvFsk->wValidRcvLen = 0;
        pRcvFsk->ucMarkOffset = 0;
        pRcvFsk->wReceivedLen = 0; //Added by xxb, for FIXED FSK接收超时,SsmGetRcvFSK可能取得上一次FSK接收结果,2004.07.14
        pCh->nRcvFskStep = pRcvFsk->ucMarkCnt ? S_RCVFSK_WaitMark : S_RCVFSK_WaitLen;

        return HwStartRcvFSK(pCh->nBId, pCh->nBCh, pRcvFsk->pucBuf, pRcvFsk->wMaxLen + 50);

    case E_APP_STARTRCVFSK:

        if (pCh->nRcvFskStep != S_RCVFSK_IDLE)
        {
            wsprintf(szSsmErrMsg, "HwStartRcvFSK() failed! Operation unopened");
            return 0;
        }

        if (pRcvFsk->pucBuf)
        {
            free(pRcvFsk->pucBuf);
            pRcvFsk->pucBuf = NULL;
        }

        pRcvFsk->pucBuf = (PUCHAR)malloc(pRcvFsk->wMaxLen);

        if (pRcvFsk->pucBuf == NULL)
        {
            wsprintf(szSsmErrMsg, "malloc memory failed!");
            return 0;
        }

        pRcvFsk->dwTime0 = *pCh->pdwHwIntCnt;

        pRcvFsk->ucRcvStat = CHKFSK_RECEIVING;
        pCh->nRcvFskStep = S_RCVFSK_WaitEndCode;
        pRcvFsk->wValidRcvLen = 0;
        pRcvFsk->ucMarkOffset = 0;
        pRcvFsk->wReceivedLen = 0; //Added by xxb, for FIXED FSK接收超时,SsmGetRcvFSK可能取得上一次FSK接收结果,2004.07.14
        return HwStartRcvFSK(pCh->nBId, pCh->nBCh, pRcvFsk->pucBuf, pRcvFsk->wMaxLen);

    case E_APP_STOPRCVFSK:
        pRcvFsk->ucRcvStat = CHKFSK_USER_END;
        pCh->nRcvFskStep = S_RCVFSK_IDLE;
        // added by xxb,for 事件驱动,2004.05.14

        if (NO_EVENT != nEventWorkMode) EventFilter(E_PROC_RcvFSK, pCh->nAppCh, pRcvFsk->ucRcvStat);

        return HwCloseRcvFSK(pCh->nBId, pCh->nBCh, pRcvFsk->ucRcvStat);

    case E_APP_RCVFSKDATA:
		if (NULL != pRcvFsk->pucBuf)
		{
			memcpy(pucData, pRcvFsk->pucBuf + pRcvFsk->ucMarkOffset, pRcvFsk->wValidRcvLen);
			return pRcvFsk->wValidRcvLen;
		}
		else
		{
			return 0;
		}

    case E_APP_CLEARFSKBUF:
        if (pCh->nRcvFskStep == S_RCVFSK_IDLE)
        {
            pRcvFsk->wReceivedLen = 0;
            pRcvFsk->ucMarkOffset = 0;
			pRcvFsk->wValidRcvLen = 0;	//Add SC-3801
			pRcvFsk->dwTotalBytes = 0;	//Add SC-3801

            if (pRcvFsk->pucBuf)
            {
                free(pRcvFsk->pucBuf);
                pRcvFsk->pucBuf = NULL;
            }

            return 1;
        }
        else
        {
            wsprintf(szSsmErrMsg, "HwClearRcvFSKBuf failed, Operation unopened!");
            return 0;
        }

        break;

    case E_APP_CHKFSKRCV:
        return pRcvFsk->ucRcvStat;
    }

    return 0;
}

int InitRcvFskOp(PCH_INFO pCh)
{
    pCh->nRcvFskStep  = S_RCVFSK_IDLE;
    pCh->RcvFskOp.pucBuf = NULL;
    pCh->RcvFskOp.ucRcvStat = CHKFSK_USER_END;
    return 1;
}

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@ API-LAYER FUNCTION @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//int WINAPI SsmStartRcvFSK(int ch, WORD wTimeOut, WORD wMaxLen, UCHAR ucEndCode, WORD wEndCodeCount)
//int WINAPI SsmStartRcvFSK_II(int ch, WORD wTimeOut, WORD wMaxLen, PUCHAR pucMarkCodeBuf, UCHAR ucMarkCodeCount)
//int WINAPI SsmCheckRcvFSK(int ch)
//int WINAPI SsmGetRcvFSK(int ch, PUCHAR pucBuf)
//int WINAPI SsmStopRcvFSK(int ch)
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//入口参数：
// wTimeOut： 超时等待时间，单位为毫秒。
// wMaxLen： 接收FSK数据的最大长度（字节数），取值范围：0~255。当驱动程序收到的数据长度大于或等于本参数时，
//    本次FSK接收任务结束。
// ucEndCode：  指示本次FSK数据包结束的特征字节
// wEndCodeCount： 结束特征字节连续出现的个数
//函数返回：
// -1： 调用失败
// 0：  启动FSK接收器成功
//功能描述：
// 启动指定通道上的FSK数据接收器。
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int WINAPI SsmStartRcvFSK(int ch, WORD wTimeOut, WORD wMaxLen, UCHAR ucEndCode, WORD wEndCodeCount)
{
    int nResult;
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStartRcvFSK(%d, %d, %d, %d, %d): ",
                                  ch, wTimeOut, wMaxLen, ucEndCode, wEndCodeCount);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

// if (pCh->bEnRcvFskOp)
    if (!pCh->bEnRcvFskOp) //add by wangjiang 2003.7.24 for fix bug
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Fata Error: Operation not supported! ch=%d", pCh->nAppCh);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }

// if(wMaxLen > 255)
    //masked by xxh for rcv 512 Fsk, 2006.10.26
    //if(wMaxLen > 260)//modified by cxq for Fsk 接收长度从0～255调整为0～260, 2006.09.07
    if (wMaxLen > 1024) //added by xxh for rcv 512 fsk, 2006.10.26
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Parameter \"wMaxLen=%d\" out of range!", wMaxLen);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }

    if (wEndCodeCount > 10) //modify by xxb 3-->10, 2004.07.03
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Parameter \"wEndCodeCount=%d\" out of range!", wEndCodeCount);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }

	Sleep(16);	//SC-3801 防止在同一个中断里执行关闭fsk然后马上启动fsk导致bin文件fsk复位不成功的bug（导致错误数据上传）。
    EnterCriticalSection(&csThreadLock);

    pCh->RcvFskOp.dwCnt   = wTimeOut;
    pCh->RcvFskOp.wMaxLen  = wMaxLen;
    pCh->RcvFskOp.ucEndCode  = ucEndCode;
    pCh->RcvFskOp.wEndCodeCnt = wEndCodeCount;
    nResult = FSK_RcvHandler(pCh, E_APP_STARTRCVFSK, NULL);
    LeaveCriticalSection(&csThreadLock);

    if (!nResult)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }
    else
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
        return 0;
    }
}


//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//  入口参数：
// wTimeOut： 超时等待时间，单位为毫秒。
// wMaxLen： 接收FSK数据的最大长度（字节数），取值范围：0~255。当驱动程序收到的数据长度大于或等于本参数时，
//    本次FSK接收任务结束。
// pucMarkCodeBuf： 数据信息起始标志码字缓冲区
// ucMarkCodeCount： 数据信息起始标志码字的总数
//函数返回：
// -1： 调用失败
// 0：  启动FSK接收器成功
//功能描述：
// 启动指定通道上的FSK数据接收器。
//修改记录：
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int WINAPI SsmStartRcvFSK_II(int ch, WORD wTimeOut, WORD wMaxLen, PUCHAR pucMarkCodeBuf, UCHAR ucMarkCodeCount)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStartRcvFSK_II(%d, %d, %d, 0x%08lx, %hd): ", ch, wTimeOut, wMaxLen, (unsigned long)pucMarkCodeBuf, ucMarkCodeCount);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!pCh->bEnRcvFskOp)
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Fata Error: Operation not supported! ch=%d", pCh->nAppCh);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }

// if(wMaxLen > 255)
    if (wMaxLen > 260)//modified by cxq for Fsk 接收长度从0～255调整为0～260, 2006.09.07
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Parameter \"wMaxLen=%d\" out of range!", wMaxLen);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }

    if (ucMarkCodeCount > 10)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Parameter \"ucMarkCodeCount=%d\" out of range!", ucMarkCodeCount);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }
	Sleep(16);	//SC-3801 防止在同一个中断里执行关闭fsk然后马上启动fsk导致bin文件fsk复位不成功的bug（导致错误数据上传）。

    EnterCriticalSection(&csThreadLock);

    pCh->RcvFskOp.dwCnt   = wTimeOut;
    pCh->RcvFskOp.wMaxLen  = wMaxLen;
    //pCh->RcvFskOp.pucMarkPtr = pucMarkCodeBuf;//masked by xxb,for fix pucMarkCodeBuf local bug,2005.02.28
    //added by xxb,for fix pucMarkCodeBuf local bug,2005.02.28
    //memcpy(pCh->RcvFskOp.ucMarkPtr, pucMarkCodeBuf, wMaxLen);   //masked by xxh for rcv 512 fsk, 2006.10.25
    memcpy(pCh->RcvFskOp.ucMarkPtr, pucMarkCodeBuf, ucMarkCodeCount); //added by xxh for rcv 512 fsk, 2006.10.25
    pCh->RcvFskOp.ucMarkCnt  = ucMarkCodeCount;
    pCh->RcvFskOp.ucLenFlag  = 0; //added by xxh for rcv 512 fsk, 2006.10.26
    int nResult = FSK_RcvHandler(pCh, E_APP_STARTRCVFSK_II, NULL);
    LeaveCriticalSection(&csThreadLock);

    if (!nResult)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }
    else
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
        return 0;
    }
}


//+++start+++ added by xxh for rcv 512 fsk, 2006.10.25
int WINAPI SsmStartRcvFSK_III(int ch, WORD wTimeOut, WORD wMaxLen, PUCHAR pucMarkCodeBuf, UCHAR ucMarkCodeCount)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStartRcvFSK_III(%d, %d, %d, 0x%08lx, %hd): ", ch, wTimeOut, wMaxLen, (unsigned long)pucMarkCodeBuf, ucMarkCodeCount);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!pCh->bEnRcvFskOp)
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Fata Error: Operation not supported! ch=%d", pCh->nAppCh);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }

    if (wMaxLen > 1024)//调整为0~1023
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Parameter \"wMaxLen=%d\" out of range!", wMaxLen);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }

    if (ucMarkCodeCount > 10)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Parameter \"ucMarkCodeCount=%d\" out of range!", ucMarkCodeCount);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }
	
	Sleep(16);	//SC-3801 防止在同一个中断里执行关闭fsk然后马上启动fsk导致bin文件fsk复位不成功的bug（导致错误数据上传）。

    EnterCriticalSection(&csThreadLock);

    pCh->RcvFskOp.dwCnt   = wTimeOut;
    pCh->RcvFskOp.wMaxLen  = wMaxLen;
    memcpy(pCh->RcvFskOp.ucMarkPtr, pucMarkCodeBuf, ucMarkCodeCount);
    pCh->RcvFskOp.ucMarkCnt  = ucMarkCodeCount;
    pCh->RcvFskOp.ucLenFlag  = 1;
    int nResult = FSK_RcvHandler(pCh, E_APP_STARTRCVFSK_II, NULL);
    LeaveCriticalSection(&csThreadLock);

    if (!nResult)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }
    else
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
        return 0;
    }
}

//+++end+++  added by xxh for rcv 512 fsk, 2006.10.25



//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//  入口参数：
// 函数返回：
// -1： 调用失败
// 0：  清接收FSK缓冲区成功
//功能描述：
// 清接收FSK缓冲区,复位接收FSK的状态。
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int WINAPI SsmClearRcvFSKBuf(int ch)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmClearRcvFSKBuf(%d): ", ch);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

// if (pCh->bEnRcvFskOp)
    if (!pCh->bEnRcvFskOp) //add by wangjiang 2003.7.24 for fix bug
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Fata Error: Operation not supported! ch=%d", pCh->nAppCh);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }

    EnterCriticalSection(&csThreadLock);//added by cxq for 调用mClearRevFskBuf错误,2006.01.09

    int nResult = FSK_RcvHandler(pCh, E_APP_CLEARFSKBUF, NULL);
    LeaveCriticalSection(&csThreadLock);//added by cxq for 调用mClearRevFskBuf错误,2006.01.09

    if (!nResult)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }
    else
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
        return 0;
    }
}


//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//函数返回：
// -1： 调用失败
// 0：  正在接收FSK数据
// 1：  接收FSK数据任务由于超时而失败
// 2：  接收FSK数据任务由于收到指定的结束特征字节而结束
// 3：  接收FSK数据任务由于收到指定长度FSk数据而结束
//  4:  接收FSK数据任务由于收到指定格式的数据而结束
// 5:  接收FSK数据任务被用户中断
//功能描述：
// 查询指定通道上FSK数据接收器的任务执行情况。
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int WINAPI SsmCheckRcvFSK(int ch)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = ch; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmCheckRcvFSK(%d): ", ch);
    }

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

// if (pCh->bEnRcvFskOp)
    if (!pCh->bEnRcvFskOp) //add by wangjiang 2003.7.24 for fix bug
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Fata Error: Operation not supported! ch=%d", pCh->nAppCh);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }

    int nResult = FSK_RcvHandler(pCh, E_APP_CHKFSKRCV, NULL);

#ifdef SHP_A3_TRACE

	if(Cfg.bApiDbg ) //&& pCh->nSsmCheckRcvFSK!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmCheckRcvFSK = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

#endif
    return nResult;
}

//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//入口参数：
// pucBuf: 存放收到的FSK数据的缓冲区指针，由应用程序分配存储空间，最大为255字节。
//函数返回：
// =-1: 调用失败
// >=0: 收到的FSK数据的字节长度（不包括结束符）。
//功能描述：
// 取出指定通道上FSK数据接收器收到的数据内容和长度。
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int WINAPI SsmGetRcvFSK(int ch, PUCHAR pucBuf)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetRcvFSK(%d, 0x%08lx): ", ch, (unsigned long)pucBuf);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

// if (pCh->bEnRcvFskOp)
    if (!pCh->bEnRcvFskOp) //add by wangjiang 2003.7.24 for fix bug
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Fata Error: Operation not supported! ch=%d", pCh->nAppCh);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }

	if (pucBuf==NULL)
	{
		wsprintf(szSsmErrMsg, "return -1 : pucBuf is NULL! ");
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg)
        {
            DVApiShowError();
        }
#endif
		return -1;
	}

    int nResult = FSK_RcvHandler(pCh, E_APP_RCVFSKDATA, pucBuf);

#ifdef SHP_A3_TRACE

	if(Cfg.bApiDbg ) //&& pCh->nSsmGetRcvFSK!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetRcvFSK = nResult;
        wsprintf(szDbgApi0, "return=%d", nResult);

        if (nResult > 0) strcat(szDbgApi0, ": ");

        strcat(szDbgApi, szDbgApi0);

        int i, n;

        n = (nResult > 50) ? 50 : nResult;

        for (i = 0; i < n; i++)
        {
            wsprintf(szDbgApi0, " %02x", pucBuf[i]);
            strcat(szDbgApi, szDbgApi0);
        }

        if (nResult > 50) strcat(szDbgApi, "...");

        //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
        OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
    }

#endif
    return nResult;
}

//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//入口参数：
//函数返回：
// -1： 调用失败
// 0:  调用成功。
//功能描述：
// 停止指定通道上的FSK数据接收器。
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int WINAPI SsmStopRcvFSK(int ch)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmStopRcvFSK(%d): ", ch);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

// if (pCh->bEnRcvFskOp)
    if (!pCh->bEnRcvFskOp) //add by wangjiang 2003.7.24 for fix bug
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Fata Error: Operation not supported! ch=%d", pCh->nAppCh);
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }

    int nResult = FSK_RcvHandler(pCh, E_APP_STOPRCVFSK, NULL);

    if (!nResult)
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowError(ch);

#endif
        return -1;
    }
    else
    {
#ifdef SHP_A3_TRACE

        if (Cfg.bApiDbg) DVApiShowOK(ch);

#endif
        return 0;
    }
}

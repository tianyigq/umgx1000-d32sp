
#include "platform/compat.h"
extern "C"
{
#include "mcmmn/mFIFO.h"
}

#if defined(OS_MSWIN)
#include <windows.h>
#endif

#include "shssm.h"
#include "Spy.h"
/*
typedef struct tag_SPY_MTP2_INFO
{
 UCHAR ucLinkStatue;
 UCHAR ucOldLinkStatue;
 PUCHAR pucTBuf;
 PUCHAR pucRBuf;
 PUCHAR pucOutBuf;
 DWORD  dwTime;

 int   nErrorCount;
 DWORD   dwLSSUCount;
 DWORD   dwFISUCount;
 DWORD   dwMSUCount;
 PFIFOMSGITEM pItem;
 BOOL   bItem;
}SPYMTP2INFO, *PSPYMTP2INFO;
*/

//#define MAX_SPY_LINK 8

//UCHAR    ucInitSpyPcm[MAX_SPY_LINK] = {0,0,0,0,0,0,0,0};
//SPYMTP2INFO SpyMtp2Info[MAX_SPY_LINK];


void Spy_Ss7Mtp2SendLinkStatueMsg(UCHAR ucPcmId)
{
    PSPYMTP2INFO p = &SpyInfo.pSpyMtp2Info[ucPcmId];

    if (p->ucOldLinkStatue != p->ucLinkStatue)//将链路状态改变情况写入队列
    {
        FIFOMSGITEM   FIFOMsgItem;
        PFIFOMSGITEM  pFIFOMsgItem = &FIFOMsgItem;
        pFIFOMsgItem->Msg.ucN[0] = SpyInfo.pSpyMtp2Info[ucPcmId].ucLinkStatue;
        pFIFOMsgItem->Head.wDataLen = 1;
        pFIFOMsgItem->Head.ucCommand = 2;
        FIFO_AppendMsg((PFIFOQUEUE)p->pucOutBuf, pFIFOMsgItem->Head.wDataLen + sizeof(FIFOMSGHEAD), (PUCHAR)pFIFOMsgItem);
        p->ucOldLinkStatue = p->ucLinkStatue;
    }

}

BOOL SpyMtp2GetMsg(UCHAR ucPcmId)
{
    PFIFOMSGITEM pItem;
    PSPYMTP2INFO p = &SpyInfo.pSpyMtp2Info[ucPcmId];

    p->bItem = FALSE;

    while (TRUE)
    {
        pItem = FIFO_PopMsg((PFIFOQUEUE)p->pucTBuf);

        if (pItem != NULL)
        {
            p->pItem = pItem;
            p->bItem = TRUE;

            switch (pItem->Head.wDataLen)
            {
            case 7:
                p->dwTime = 0;
                p->dwFISUCount ++;
                p->ucLinkStatue = 1; //有数据过来说明链路业务开通
                break;
            case 8:
            case 9:
                p->dwLSSUCount ++;
                break;
            default:
                p->dwTime = 0;
                p->ucLinkStatue = 1; //有数据过来说明链路业务开通
                p->dwMSUCount ++;
                return p->bItem;
            }

        }
        else
        {
            p->bItem = FALSE;
            return p->bItem;
        }
    }
}

void Spy_CloseSs7MTP2Handler(UCHAR ucPcmId)
{
    return;
}

BOOL Spy_InitSs7MTP2Handler(UCHAR ucPcmId, PUCHAR pucTBuf, PUCHAR pucRBuf, PUCHAR pucOutBuf)
{
    if (ucPcmId >= SpyInfo.nTotalSpyLink*2)
        return FALSE;

    PSPYMTP2INFO p = &SpyInfo.pSpyMtp2Info[ucPcmId];

    p->pucTBuf = pucTBuf;

    p->pucRBuf = pucRBuf;

    p->pucOutBuf = pucOutBuf;


    p->ucLinkStatue = 0xff;

    p->ucOldLinkStatue = 0xff;

    p->dwTime = 0;

    p->bItem = FALSE;

    p->dwFISUCount = 0;

    p->dwMSUCount = 0;

    p->dwLSSUCount = 0;

// ucInitSpyPcm[ucPcmId] = 1;//已初始化
    return TRUE;
}

void Spy_Ss7MTP2Handler(WORD wEvent, UCHAR ucPcmId)
{
    //if(ucPcmId >= MAX_SPY_LINK)
    if (ucPcmId >= SpyInfo.nTotalSpyLink*2)
        return;

// if( ucInitSpyPcm[ucPcmId] == 0)
//  return;

    PFIFOMSGITEM  pItem;

    PSPYMTP2INFO p = &SpyInfo.pSpyMtp2Info[ucPcmId];

    switch (wEvent)
    {
    case E_SPY_TIMER:

        while (SpyMtp2GetMsg(ucPcmId))
        {
            pItem = p->pItem;
            FIFOMSGITEM   FIFOMsgItem;
            PFIFOMSGITEM  pFIFOMsgItem = &FIFOMsgItem;
            memcpy(pFIFOMsgItem->Msg.ucN, pItem->Msg.ucN, 4);
            memcpy(pFIFOMsgItem->Msg.ucN + 4, pItem->Msg.ucN + 7, pItem->Head.wDataLen - 7);
            pFIFOMsgItem->Head.wDataLen = pItem->Head.wDataLen - 3;
            pFIFOMsgItem->Head.ucCommand = 1;
            FIFO_AppendMsg((PFIFOQUEUE)p->pucOutBuf, pFIFOMsgItem->Head.wDataLen + sizeof(FIFOMSGHEAD), (PUCHAR)pFIFOMsgItem);
        }

//         if (++p->dwTime == 125000)//8*125ms
//         {
//             p->ucLinkStatue = 0;
//         }

        Spy_Ss7Mtp2SendLinkStatueMsg(ucPcmId);

        break;
    default:
        return;
    }//switch
}




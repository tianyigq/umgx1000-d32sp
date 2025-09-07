//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：MsuQueue.cpp
//摘    要：MSU等队列实现模块
//
//
#include "platform/compat.h"

#if   defined(OS_UNIX)
#include "MsuQueue.h"
#endif

#if defined(OS_MSWIN)
#include <windows.h>
#include "MsuQueue.h"
#endif

BOOL FIFOInit(PFIFO_QUEUE p, WORD wMaxQueue, WORD wMaxBuf, WORD wMaxUnitLen, char* pszFifoName)
{
    p->pDot = (PUCHAR) GlobalAlloc(GMEM_FIXED, wMaxQueue * sizeof(FIFO_UNIT) + wMaxBuf);

    if (p->pDot == NULL) return FALSE;

    p->pBuf   = (PUCHAR)     p->pDot;

    p->pQueue = (PFIFO_UNIT)(p->pDot + wMaxBuf);

    p->dwInPos    = 0L;

    p->dwInOffset = 0L;

    p->dwOutPos    = 0L;

    p->dwOutOffset = 0L;

    p->dwMaxBuf     = (DWORD) wMaxBuf;

    p->dwMaxQueue   = (DWORD) wMaxQueue;

    p->dwMaxUnitLen = (DWORD) wMaxUnitLen;

    strcpy(p->szFifoName, pszFifoName);

    InitializeCriticalSection(&p->csLock);

    return TRUE;
}

void FIFOFree(PFIFO_QUEUE p)
{
    if (p->pDot != NULL)
    {
        DeleteCriticalSection(&p->csLock);
        p->pDot = (PUCHAR) GlobalFree((HGLOBAL)p->pDot);
    }
}

void FIFOClear(PFIFO_QUEUE p)
{
    InterlockedExchange((LONG*)(&p->dwInPos), 0);
    InterlockedExchange((LONG*)(&p->dwOutPos), 0);
    InterlockedExchange((LONG*)(&p->dwOutOffset), 0);
    InterlockedExchange((LONG*)(&p->dwInOffset), 0);
}


BOOL FIFOPush(PFIFO_QUEUE p, UCHAR ucType, WORD wLength, PVOID pvBuf)
{
    DWORD dwLength = (DWORD)wLength;
    BOOL bResult = FALSE;
    DWORD dwFree1, dwFree2;
    DWORD dwOutPos, dwOutOffset;

    EnterCriticalSection(&p->csLock);
    dwOutPos = p->dwOutPos;
    dwOutOffset = p->dwOutOffset;
    

    // 检查是否存放得下指定消息

    if ((p->dwInPos + 1) % p->dwMaxQueue != dwOutPos) // 还有空闲ITEM存储空间
    {
        if (dwOutOffset > p->dwInOffset)
        {
            dwFree1 = dwOutOffset - p->dwInOffset - 1;
            dwFree2 = 0;
        }
        else if (dwOutOffset == 0)
        {
            dwFree1 = p->dwMaxBuf - p->dwInOffset - 1;
            dwFree2 = 0;
        }
        else
        {
            dwFree1 = p->dwMaxBuf - p->dwInOffset;
            dwFree2 = dwOutOffset - 1;
        }

        if (dwFree1 >= wLength) bResult = TRUE;
        else if (dwFree2 >= wLength)
        {
            p->dwInOffset = 0;
            bResult = TRUE;
        }
    }

    if (!bResult) // 无法存放指定消息
    {
//         char s[300];
//         wsprintf(s, "<@FIFOPush> ERROR: FIFO=\"%s\" full: InPos=%u,OutPos=%u,InOffset=%u,OutOffset=%u",
//                  p->szFifoName,
//                  p->dwInPos,
//                  dwOutPos,
//                  p->dwInOffset,
//                  dwOutOffset);
//         OutputDebugString(s);
		LeaveCriticalSection(&p->csLock);
        return bResult;
    }

    PFIFO_UNIT pQueueInfo = p->pQueue + p->dwInPos;

    memcpy(p->pBuf + p->dwInOffset, pvBuf, dwLength);
    pQueueInfo->ucType        = ucType;
    pQueueInfo->dwStartOffset = p->dwInOffset;
    pQueueInfo->dwLength      = dwLength;

    p->dwInOffset += dwLength;

    if (p->dwInOffset >= p->dwMaxBuf)
        p->dwInOffset = 0;

    p->dwInPos = (p->dwInPos + 1) % p->dwMaxQueue;
	LeaveCriticalSection(&p->csLock);
    return TRUE;
}

#ifdef OS_UNIX

class Lock
{
public:
    Lock(pthread_mutex_t* lock): m_lock(lock)
    {
        pthread_mutex_lock(m_lock);
    }

    ~Lock()
    {
        pthread_mutex_unlock(m_lock);
    }

private:
    pthread_mutex_t*  m_lock;
};

#endif

WORD FIFOPop(PFIFO_QUEUE p, PUCHAR pucType, PUCHAR pucBuf)
{
#ifdef OS_MSWIN
    EnterCriticalSection(&p->csLock);
#elif defined (OS_UNIX)
    Lock  lock(&p->csLock);
#endif
    __try
    {

        if (p->dwOutPos == p->dwInPos) return 0;

        PFIFO_UNIT pQueueInfo = p->pQueue + p->dwOutPos;

        *pucType = pQueueInfo->ucType;

        //*ppucBuf = p->pBuf + pQueueInfo->dwStartOffset;
        memcpy(pucBuf,p->pBuf + pQueueInfo->dwStartOffset,pQueueInfo->dwLength);

        p->dwOutOffset = pQueueInfo->dwStartOffset + pQueueInfo->dwLength;

        if (p->dwOutOffset >= p->dwMaxBuf)
            p->dwOutOffset = 0;

        p->dwOutPos = (p->dwOutPos + 1) % p->dwMaxQueue;

        return (WORD) pQueueInfo->dwLength;
    }
    __finally
    {
        LeaveCriticalSection(&p->csLock);
    }
    return 0;
}

WORD FIFOQueryFreeBytes(PFIFO_QUEUE p)
{
    DWORD dwFreeBytes;

    if (p->dwInPos == p->dwOutPos)            dwFreeBytes = p->dwMaxBuf;
    else if (p->dwInOffset == p->dwOutOffset) dwFreeBytes = p->dwMaxBuf;
    else if (p->dwInOffset < p->dwOutOffset)  dwFreeBytes = p->dwOutOffset - p->dwInOffset;
    else                                     dwFreeBytes = (p->dwMaxBuf - p->dwInOffset) + p->dwOutOffset;

    return (WORD)dwFreeBytes;
}

WORD FIFOQueryFreeItem(PFIFO_QUEUE p)
{
    DWORD dwFreeItem;

    if (p->dwInPos == p->dwOutPos)   dwFreeItem = p->dwMaxQueue;
    else if (p->dwInPos > p->dwOutPos) dwFreeItem = p->dwMaxQueue - p->dwInPos + p->dwOutPos;
    else                              dwFreeItem = p->dwOutPos - p->dwInPos;

    return (WORD)dwFreeItem;
}

WORD FIFOQueryItem(PFIFO_QUEUE p)
{
    if (p->dwInPos >= p->dwOutPos)
        return (WORD)(p->dwInPos - p->dwOutPos);
    else
        return (WORD)(p->dwMaxQueue - p->dwOutPos + p->dwInPos);
}


//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：MsuQueue.h
//摘    要：MSU等队列声明部分
//
#ifndef MSUQUEUE_H
#define MSUQUEUE_H

#include "platform/compat.h"

//#pragma pack(1)
#pragma pack()

typedef struct tagFIFO_UNIT
{
    UCHAR  ucType;
    DWORD  dwStartOffset;
    DWORD  dwLength;
}FIFO_UNIT, *PFIFO_UNIT;

typedef struct tagFIFO_QUEUE
{
    DWORD   dwOutPos;
    DWORD   dwOutOffset;

    DWORD   dwInPos;
    DWORD   dwInOffset;

    DWORD   dwMaxBuf;
    PUCHAR   pBuf;
    PUCHAR   pDot;
    DWORD   dwMaxQueue;
    PFIFO_UNIT  pQueue;
    DWORD   dwMaxUnitLen;
    CRITICAL_SECTION csLock;
    char   szFifoName[20];
}FIFO_QUEUE, *PFIFO_QUEUE;

#pragma pack()

BOOL FIFOInit(PFIFO_QUEUE p, WORD wMaxQueue, WORD wMaxBuf, WORD wMaxUnitLen, char* pszFifoName);
void FIFOFree(PFIFO_QUEUE p);
void FIFOClear(PFIFO_QUEUE p);
BOOL FIFOPush(PFIFO_QUEUE p, UCHAR ucType, WORD wLength, PVOID pvBuf);
WORD FIFOPop(PFIFO_QUEUE p, PUCHAR pucType, PUCHAR pucBuf);
WORD FIFOQueryFreeBytes(PFIFO_QUEUE p);
WORD FIFOQueryFreeItem(PFIFO_QUEUE p);
WORD FIFOQueryItem(PFIFO_QUEUE p);


#endif

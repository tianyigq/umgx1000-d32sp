#ifndef __SYNS_FIFO_H
#define __SYNS_FIFO_H

//#include "port.h"

//#pragma pack(1)
#include "CmmHeader.h"

typedef struct _FIFOQUEUE
{
	INT32		dwQueueSize;	//数据缓冲区大小(字节数)
	INT32		dwInPos;		//写入指针(偏移量)
	INT32		dwOutPos;		//读出指针(偏移量)
}FIFOQUEUE, *PFIFOQUEUE;

//#pragma pack()

#ifdef __cplusplus
extern "C"
{
#endif

BOOL  FIFO_Append(PFIFOQUEUE pQ, INT32 dwBytes, PUCHAR pucItem);
INT32 FIFO_MoveAll(PFIFOQUEUE pQ, PUCHAR pucIoBuf, INT32 dwOutBufSize);
PFIFOQUEUE FIFO_FreeMem(PFIFOQUEUE pQ);
PFIFOQUEUE FIFO_AllocMem(INT32 dwMaxSize);
INT32 FIFO_PopByLen(PFIFOQUEUE pQ, PUCHAR pucBuf, INT32 dwMaxPopBytes);
INT32 FIFO_TryPopByLen(PFIFOQUEUE pQ, PUCHAR pucBuf, INT32 dwMaxPopBytes);
INT32 FIFO_TryPopByLenAndOffset(PFIFOQUEUE pQ, PUCHAR pucBuf, INT32 dwMaxPopBytes, INT32 dwOffset);
void FIFO_ClearAll(PFIFOQUEUE pQ);
INT32 FIFO_QueryBytes(PFIFOQUEUE pQ);
INT32 FIFO_QueryFreeBytes(PFIFOQUEUE pQ);
BOOL FIFO_WriteData(PFIFOQUEUE pQ, INT32 dwBytes, PUCHAR pucData,PINT32 lpNumberOfBytesWritten);
INT32 FIFO_GetCorrespondingSize(PFIFOQUEUE pQ);
void PrintData(CHAR *buffer, INT32 length);
#ifdef __cplusplus
}
#endif


#endif //!defined(__SYNS_MMFIFO_H)


#include "fifo.h"

#define likely(x)	x
#define unlikely(x)	x

PFIFOQUEUE FIFO_AllocMem(INT32 dwMaxSize)
{
	PFIFOQUEUE	pQ;

	pQ = (PFIFOQUEUE)malloc(sizeof(FIFOQUEUE) + dwMaxSize);
	if(pQ == NULL)
		return NULL;

	pQ->dwQueueSize = dwMaxSize;
	pQ->dwInPos    = 0L;
	pQ->dwOutPos   = 0L;
	return pQ;
}

PFIFOQUEUE FIFO_FreeMem(PFIFOQUEUE pQ)
{
	if(pQ != NULL) free(pQ);
	return NULL;
}

//**************************************************************************
//函数功能：
//	清空队列中所有的数据，即将读出指针与写入指针对齐
//调用参数: 
//	pQ：		队列指针
//函数返回: 
//	无
//注意事项：
//**************************************************************************
void FIFO_ClearAll(PFIFOQUEUE pQ)
{	
	pQ->dwOutPos = 0;
	pQ->dwInPos = 0;	
}

//**************************************************************************
//函数功能：
//	向队列写入指定长度的数据。本函数不识别数据格式
//调用参数: 
//	pQ：		队列指针
//	dwBytes：	放入队列的数据长度（字节数）
//	pucData：	数据首地址指针
//函数返回: 
//	FALSE：		调用失败
//	TRUE：		调用成功
//注意事项：
//	1、	本函数将数据连续写到队列底部边界时才翻转
//	2、	本函数具有多线程保护功能，即写入和读出队列的函数可以分别位于不同
//		优先级的线程。本函数使用局部变量dwInPos和dwOutPos而不是
//		pQ->dwInPos和pQ->dwOutPos是因为在函数执行过程中pQ->dwInPos可能被高
//		优先级函数修改，而pQ->dwOutPos可能被引用(pQ->dwOutPos在更新时可能瞬
//		间超过pQ->dwQueueSizes)
//**************************************************************************
BOOL  FIFO_Append(PFIFOQUEUE pQ, INT32 dwBytes, PUCHAR pucData)
{
	INT32	dwQueueSize = pQ->dwQueueSize;
	INT32	dwFreeSize, dw;
	INT32	dwInPos = pQ->dwInPos, dwOutPos = pQ->dwOutPos;
	PUCHAR	pucBuf = (PUCHAR)pQ + sizeof(FIFOQUEUE);
	CHAR	*buffer = (char *)pucBuf;

	if(likely(dwOutPos > dwInPos)) dwFreeSize = dwOutPos - dwInPos;
	else if(dwOutPos < dwInPos) dwFreeSize = dwQueueSize - dwInPos + dwOutPos;
	else                        dwFreeSize = dwQueueSize;
	if(unlikely(dwFreeSize-1L < dwBytes))
	{
//		printf("fata error: @MFIFO_Append()  failed %u %u : %u !", dwInPos, dwOutPos, dwBytes);
		return FALSE;
	}
	dw = dwQueueSize - dwInPos;
	
	if(likely(dw >= dwBytes))	//写指针不必翻转
	{
		memcpy(pucBuf+dwInPos, pucData, dwBytes);	
	}
	else				//写指针需要翻转
	{
		memcpy(pucBuf+dwInPos, pucData, dw);
		memcpy(pucBuf, pucData+dw, dwBytes-dw);
	}

	dwInPos += dwBytes;
	if(unlikely(dwInPos >= dwQueueSize))
		dwInPos -= dwQueueSize;
	pQ->dwInPos = dwInPos;

/*	printf("append data:0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x\n",
							buffer[0], buffer[1],buffer[2],buffer[3],buffer[4],buffer[5],buffer[6],buffer[7],buffer[8],buffer[9],buffer[10],buffer[11],buffer[12],buffer[13],buffer[14],buffer[15],buffer[16],buffer[17],buffer[18],buffer[19],buffer[20],buffer[21],buffer[22],buffer[23],buffer[24],buffer[25],buffer[26],buffer[27],buffer[28],buffer[29],buffer[30],buffer[31],buffer[32],buffer[33],buffer[34]);
	printf("dwinos(%d), out(%d), q(%d)\n", dwInPos, dwOutPos, dwQueueSize);
*/
	return TRUE;
}

//**************************************************************************
//函数功能：
//	查询队列是否能够存放指定长度的数据
//调用参数: 
//	pQ：		队列指针
//函数返回: 
//	队列中还剩余字节数
//注意事项：
//	1、	本函数将数据连续写到队列底部边界时才翻转
//	2、	本函数具有多线程保护功能，即写入和读出队列的函数可以分别位于不同
//		优先级的线程。本函数使用局部变量dwInPos和dwOutPos而不是
//		pQ->dwInPos和pQ->dwOutPos是因为在函数执行过程中pQ->dwInPos可能被高
//		优先级函数修改，而pQ->dwOutPos可能被引用
//**************************************************************************
INT32 FIFO_QueryFreeBytes(PFIFOQUEUE pQ)
{
	INT32	dwFreeSize;
	INT32	dwInPos=pQ->dwInPos, dwOutPos=pQ->dwOutPos;
	INT32	dwQueueSize = pQ->dwQueueSize;

	if     (dwOutPos > dwInPos) dwFreeSize = dwOutPos - dwInPos;
	else if(dwOutPos < dwInPos) dwFreeSize = dwQueueSize - dwInPos + dwOutPos;
	else                        dwFreeSize = dwQueueSize;

	return dwFreeSize-1L;
}

//**************************************************************************
//函数功能：
//	查询队列中已经写入数据的长度
//调用参数: 
//	pQ：		队列指针
//函数返回: 
//	队列中已经写入数据的长度
//注意事项：
//	1、	本函数将数据连续写到队列底部边界时才翻转
//	2、	本函数具有多线程保护功能，即写入和读出队列的函数可以分别位于不同
//		优先级的线程。本函数使用局部变量dwInPos和dwOutPos而不是
//		pQ->dwInPos和pQ->dwOutPos是因为在函数执行过程中pQ->dwInPos可能被高
//		优先级函数修改，而pQ->dwOutPos可能被引用(pQ->dwOutPos在更新时可能瞬
//		间超过pQ->dwQueueSizes)
//**************************************************************************
INT32 FIFO_QueryBytes(PFIFOQUEUE pQ)
{
	INT32	dwInPos=pQ->dwInPos, dwOutPos=pQ->dwOutPos;
	INT32	dwQueueSize = pQ->dwQueueSize;
#if 1
	if(dwInPos < dwOutPos) 
		return dwQueueSize-dwOutPos + dwInPos;
	else 
		return dwInPos - dwOutPos;
#else
	if(dwInPos < dwOutPos) 
	{
		return dwQueueSize-dwOutPos + dwInPos;
	}
	else 
	{
		return dwInPos - dwOutPos;
	}
	
#endif

}


//**************************************************************************
//函数功能：
//	从队列中取出指定长度的数据。如果队列中数据长度小于参数dwMaxPopBytes指定
//	的长度则返回实际数据长度。
//调用参数: 
//	pQ：			队列指针
//	pucBuf：		存放取出数据的首地址指针，由调用者分配存储空间
//	dwMaxPopBytes：	放入队列的数据长度（字节数）
//函数返回: 
//	实际取出的字节数
//注意事项：
//	1、	本函数将数据连续读到队列底部边界时才翻转
//	2、	本函数具有多线程保护功能，即写入和读出队列的函数可以分别位于不同
//		优先级的线程。本函数使用局部变量dwInPos和dwOutPos而不是
//		pQ->dwInPos和pQ->dwOutPos是因为在函数执行过程中pQ->dwInPos可能被高
//		优先级函数修改，而pQ->dwOutPos可能被引用
//**************************************************************************
INT32 FIFO_PopByLen(PFIFOQUEUE pQ, PUCHAR pucBuf, INT32 dwMaxPopBytes)
{
	INT32	dwMaxBytes, dw;
	BOOL	bEndOfQueue=TRUE;
	INT32	dwInPos=pQ->dwInPos, dwOutPos=pQ->dwOutPos;
	PUCHAR	pucQBuf = (PUCHAR)pQ + sizeof(FIFOQUEUE);
	INT32	dwQueueSize = pQ->dwQueueSize;
	
	//计算队列中保存数据的最大字节数
	if     (dwOutPos > dwInPos) dwMaxBytes = dwQueueSize - dwOutPos + dwInPos;
	else if(dwOutPos < dwInPos) dwMaxBytes = dwInPos - dwOutPos;
	else return 0L;		//没有数据

	//保证返回字节数不大于调用者的要求
	if(dwMaxBytes > dwMaxPopBytes)
	{
		dwMaxBytes = dwMaxPopBytes;
	}
/*
	printf("QueueSize is (%x), dwMaxBytes(%x), dwMaxPopBytes(%x), dwInPos(%x), dwOutPos(%x) in FIFO_PopByLen\n",

					 dwQueueSize,
					 dwMaxBytes,
					 dwMaxPopBytes,
					 dwInPos,
					 dwOutPos);
*/	
	//拷贝队列中数据到调用者指定的缓冲区中
	dw = dwQueueSize - dwOutPos;
	if(likely(dw >= dwMaxBytes))	//指针不必翻转
	{
		memcpy(pucBuf, pucQBuf+dwOutPos, dwMaxBytes);
	}
	else					//写指针需要翻转
	{
		memcpy(pucBuf, pucQBuf+dwOutPos, dw);
		memcpy(pucBuf+dw, pucQBuf, dwMaxBytes-dw);
	}

	//更新读出指针
	dwOutPos += dwMaxBytes;
	if(unlikely(dwOutPos >= dwQueueSize))
		dwOutPos -= dwQueueSize;
	pQ->dwOutPos = dwOutPos;

/*
	printf("after receive:addr(%x), size(%x), dwInPos(%x), dwOutPos(%x)\n",
			(PUCHAR)pQ,
			FIFO_GetCorrespondingSize(pQ),
			*((INT32 *)pQ + 1),
			*((INT32 *)pQ + 2));
*/
	return dwMaxBytes;
}

//**************************************************************************
//函数功能：
//	从队列中尝试取出指定长度的数据，但不从队列种删除数据。如果队列中数据长度小于参数dwMaxPopBytes指定
//	的长度则返回实际数据长度。
//调用参数: 
//	pQ：			队列指针
//	pucBuf：		存放取出数据的首地址指针，由调用者分配存储空间
//	dwMaxPopBytes：	放入队列的数据长度（字节数）
//函数返回: 
//	实际取出的字节数
//注意事项：
// 1、	本函数具有多线程保护功能，即写入和读出队列的函数可以分别位于不同
//		优先级的线程。本函数使用局部变量dwInPos和dwOutPos而不是
//		pQ->dwInPos和pQ->dwOutPos是因为在函数执行过程中pQ->dwInPos可能被高
//		优先级函数修改，而pQ->dwOutPos可能被引用
//**************************************************************************
INT32 FIFO_TryPopByLen(PFIFOQUEUE pQ, PUCHAR pucBuf, INT32 dwMaxPopBytes)
{
	INT32	dwMaxBytes, dw;
	BOOL	bEndOfQueue=TRUE;
	INT32	dwInPos=pQ->dwInPos, dwOutPos=pQ->dwOutPos;
	PUCHAR	pucQBuf = (PUCHAR)pQ + sizeof(FIFOQUEUE);
	INT32 	dwQueueSize = pQ->dwQueueSize;

	//计算队列中保存数据的最大字节数
	if     (dwOutPos > dwInPos) dwMaxBytes = dwQueueSize-dwOutPos + dwInPos;
	else if(dwOutPos < dwInPos) dwMaxBytes = dwInPos - dwOutPos;
	else return 0L;		//没有数据

	//保证返回字节数不大于调用者的要求
	if(likely(dwMaxBytes > dwMaxPopBytes))
		dwMaxBytes = dwMaxPopBytes;

	//拷贝队列中数据到调用者指定的缓冲区中
	dw = dwQueueSize - dwOutPos;
	if(likely(dw >= dwMaxBytes))	//指针不必翻转
	{
		memcpy(pucBuf, pucQBuf+dwOutPos, dwMaxBytes);
	}
	else					//写指针需要翻转
	{
		memcpy(pucBuf, pucQBuf+dwOutPos, dw);
		memcpy(pucBuf+dw, pucQBuf, dwMaxBytes-dw);
	}

	return dwMaxBytes;
}

//**************************************************************************
//函数功能：
//	从队列中指定偏移位置尝试取出指定长度的数据，但不从队列种删除数据。如果队列中数据长度小于参数dwMaxPopBytes指定
//	的长度则返回实际数据长度。
//调用参数: 
//	pQ：			队列指针
//	pucBuf：		存放取出数据的首地址指针，由调用者分配存储空间
//	dwMaxPopBytes：	放入队列的数据长度（字节数）
//函数返回: 
//	实际取出的字节数
//注意事项：
// 1、	本函数具有多线程保护功能，即写入和读出队列的函数可以分别位于不同
//		优先级的线程。本函数使用局部变量dwInPos和dwOutPos而不是
//		pQ->dwInPos和pQ->dwOutPos是因为在函数执行过程中pQ->dwInPos可能被高
//		优先级函数修改，而pQ->dwOutPos可能被引用
//**************************************************************************
INT32 FIFO_TryPopByLenAndOffset(PFIFOQUEUE pQ, PUCHAR pucBuf, INT32 dwMaxPopBytes, INT32 dwOffset)
{
	INT32	dwMaxBytes, dw;
	BOOL	bEndOfQueue=TRUE;
	INT32	dwInPos=pQ->dwInPos, dwOutPos=pQ->dwOutPos;
	INT32	dwOffsetPos;
	PUCHAR	pucQBuf = (PUCHAR)pQ + sizeof(FIFOQUEUE);
	INT32 	dwQueueSize = pQ->dwQueueSize;

	//计算队列中保存数据的最大字节数
	if     (dwOutPos > dwInPos) dwMaxBytes = dwQueueSize-dwOutPos + dwInPos - dwOffset;
	else if(dwOutPos < dwInPos) dwMaxBytes = dwInPos - dwOutPos - dwOffset;
	else return 0L;		//没有数据

	if(dwMaxBytes < 0)
		return 0L;

	//保证返回字节数不大于调用者的要求
	if(likely(dwMaxBytes > dwMaxPopBytes))
		dwMaxBytes = dwMaxPopBytes;

	dwOffsetPos = (dwOutPos + dwOffset) % pQ->dwQueueSize;

	//拷贝队列中数据到调用者指定的缓冲区中
	dw = dwQueueSize - dwOffsetPos;
	if(likely(dw >= dwMaxBytes))	//指针不必翻转
	{
		memcpy(pucBuf, pucQBuf+dwOffsetPos, dwMaxBytes);
	}
	else					//写指针需要翻转
	{
		memcpy(pucBuf, pucQBuf+dwOffsetPos, dw);
		memcpy(pucBuf+dw, pucQBuf, dwMaxBytes-dw);
	}

	return dwMaxBytes;
}


void PrintData(CHAR *buffer, INT32 length)
{
	INT32 i;

	printf("\n.....................................\n");

	for(i = 0; i < length; i++)
	{
		printf("%2x ", (UCHAR)buffer[i]);
		if(i % 40 == 0)
			printf("\n");
	}

	printf("\n.....................................\n");
}

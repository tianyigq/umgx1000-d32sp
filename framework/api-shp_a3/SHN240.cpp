#include "hwdll.h"
#include "shssm.h"
#include "SHN240.h"
#include "../../kernel/voip_537/common/common/md5.h"

#ifdef OS_MSWIN
//+++Start+++ added by yy for SC-4502, 2010.03.30
typedef BOOL (WINAPI *LPFN_ISWOW64PROCESS) (HANDLE, PBOOL);
typedef BOOL (WINAPI *LPFN_DisableWOW64FSR)(PVOID*);
typedef BOOL (WINAPI *LPFN_RevertWOW64FSR)(PVOID);

LPFN_ISWOW64PROCESS 
fnIsWow64Process = (LPFN_ISWOW64PROCESS)GetProcAddress(GetModuleHandle("kernel32"),"IsWow64Process");

//禁用文件系统重定向
LPFN_DisableWOW64FSR
fnWow64DisableWow64FsRedirection = (LPFN_DisableWOW64FSR)GetProcAddress(GetModuleHandle("kernel32"),"Wow64DisableWow64FsRedirection");
//恢复文件系统重定向
LPFN_RevertWOW64FSR
fnWow64RevertWow64FsRedirection = (LPFN_RevertWOW64FSR)GetProcAddress(GetModuleHandle("kernel32"),"Wow64RevertWow64FsRedirection");

//windows64位判断
BOOL IsWow64()
{
    BOOL bIsWow64 = FALSE;
 
    if (NULL != fnIsWow64Process)
    {
        fnIsWow64Process(GetCurrentProcess(),&bIsWow64);
    }
    return bIsWow64;
}
//+++End+++ added by yy for SC-4502, 2010.03.30
#endif

static PFIFOQUEUE recvQueue = NULL;		// 存放不完整消息的本地临时缓冲区

/***************************************************************************
*  RecvFromDevice
* ------------------------------------------------------------------------
* General:
*	根据设备句柄接收数据
*	
* 返回:
*   =0	表示成功
*	<0  表示失败    
***************************************************************************/
int RecvFromDevice(HANDLE hDevice, char *buffer, int bufferSize, int *pRealLen)
{
	int bResult;

	bResult = DeviceIoControl(hDevice,
		IOCTL_HwReadDsp,
		0,
		NULL,
		buffer,
		bufferSize,
		(DWORD*)pRealLen,
		NULL);

	if(!bResult)
		return -1;
	
	return 0;
}

/***************************************************************************
*  SendToDevice
* ------------------------------------------------------------------------
* General:
*	根据设备句柄接收数据
*	
* 返回:
*   =0	表示成功
*	<0  表示失败    
***************************************************************************/
int SendToDevice(HANDLE hDevice, char *buffer, int bufferSize) 
{
	int bResult;
	DWORD retsize;
	bResult = DeviceIoControl(hDevice,
		IOCTL_HwWriteDsp,
		buffer,
		bufferSize,
		0,
		NULL,
		&retsize,
		NULL);
	
	if(!bResult)
		return -1;

	
	
	return 0;
}

/***************************************************************************
*  ReceiveMessage
* ------------------------------------------------------------------------
* General:
*	接收数据，并组成完整消息返回
*	@boardiD:		板卡ID号
*	@hDevice:		设备句柄
*	@isBoardID:		是否根据板卡ID号接收数据
*	@buffer:	 	用户提供的用以存放接收到的消息缓冲区
*	@bufferSize: 	buffer大小
*	
* 返回:
*   =0	表示无消息
*   >0	表示接收到的消息大小 
*	=-1	表示buffer过小 
*	<-1 表示其他错误     
***************************************************************************/
static inline int ReceiveMessage(int boardID, HANDLE hDevice, BOOL isUseBoardID, char *buffer, unsigned int bufferSize, BOOL block)
{
	char tmpBuffer[MAX_MESSAGE_LENGTH];
	int	currLen;
	int	result;
	int	headSize, endSize;
	struct _tagMessageHead msgHead;
	struct _tagMessageEnd msgEnd;
	int	freeBytes;

	headSize = sizeof(msgHead);
	endSize = sizeof(msgEnd);

LOOP1:
	// 1. 检查recvQueue中已有数据的长度
	currLen = FIFO_QueryBytes(recvQueue);
	
	if(currLen > headSize)
	{
		// 如果已经有数据，那么取得recvQueue前headSize个字节的值
		result = FIFO_TryPopByLen(recvQueue, (unsigned char *)&msgHead, headSize);
		if(result < headSize)
		{
			// 接收队列错误
			char oneChar;
			printf("Get message head failed in recvQueue, empty queue!");
			FIFO_PopByLen(recvQueue, (unsigned char *)&oneChar, 1);
			goto LOOP1;
		}

		// 检测包头
		if(msgHead.flag != (unsigned short)0x00FF)
		{
			// 包头错误，那么移除recvQueue头一个字节，继续查找正确的包头
			char oneChar;
			printf("Vaild message head failed in recvQueue");
			FIFO_PopByLen(recvQueue, (unsigned char *)&oneChar, 1);
			goto LOOP1;
		}
	}
	else
	{
LOOP2:
		int realLen = 0;
		// 如果没有数据，那么先从消息DSP缓冲区中获取数据，并放入recvQueue
		result = FIFO_QueryFreeBytes(recvQueue);
		freeBytes = result > MAX_MESSAGE_LENGTH ? MAX_MESSAGE_LENGTH : result;
		if(isUseBoardID)
			result = HwShnMsgRx(boardID, tmpBuffer, freeBytes, &realLen); 
		else
			result = RecvFromDevice(hDevice, tmpBuffer, freeBytes, &realLen);
		if(result == 0)
		{
			if(realLen == 0)
			{
				if(block)
				{
					Sleep(20);
					goto LOOP2;
				}
				else		
					return 0;
			}
		}
		else if(result < 0)
			 {
				printf("Get dsp packet data in ReceiveMessage!\n");
				return -2;
			 }

		// 将实际数据写入本地接收缓冲区
		if(!FIFO_Append(recvQueue, realLen, (unsigned char *)tmpBuffer))
		{
			// 不能放下所有数据?那么清空以前的数据
			printf("Cann't put data in recvQueue, empty queue!result(%d)\n", result);	
			FIFO_ClearAll(recvQueue);
			return -3;
		}

		goto LOOP1;
	}
		
	if(msgHead.dataSize > bufferSize)
	{
		char oneChar;

		printf("msgSize is bigger than bufferSize in ReceiveMessage!msgSize(0x%x), bufferSize(0x%x)\n",
						msgHead.dataSize, bufferSize);

		FIFO_PopByLen(recvQueue, (unsigned char *)&oneChar, 1);
		return -1;
	}
		
	// 消息未接收完整，继续接收
	while(currLen < headSize + msgHead.dataSize + endSize)
	{
LOOP3:
		// 从消息DSP缓冲区中获取数据
		int realLen;
		result = FIFO_QueryFreeBytes(recvQueue);
		freeBytes = result > MAX_MESSAGE_LENGTH ? MAX_MESSAGE_LENGTH : result;

		if(isUseBoardID)
			result = HwShnMsgRx(boardID, tmpBuffer, freeBytes, &realLen);
		else
			result = RecvFromDevice(hDevice, tmpBuffer, freeBytes, &realLen);
		if(result == 0)
		{
			if(realLen == 0)
			{
				if(block)
				{
					Sleep(20);
					goto LOOP3;
				}
				else		
					return 0;
			}
		}
		else if(result < 0)
		{
			printf("Get dsp packet data in ReceiveMessage!\n");
			return -2;
		}

		// 将实际数据写入本地接收缓冲区
		if(!FIFO_Append(recvQueue, realLen, (unsigned char *)tmpBuffer))
		{
			// 不能放下所有数据? 那么清空所有数据
			printf("Cann't put data in recvQueue, empty queue!result(%d)\n", result);	
			FIFO_ClearAll(recvQueue);
			return -3;
		}
		
		currLen += result;
	}

	// 取的包尾
	result = FIFO_TryPopByLenAndOffset(recvQueue, (unsigned char *)&msgEnd, endSize, headSize + msgHead.dataSize);
	if(result < endSize)
	{
		// 未知错误，清空整个recvQueue
		printf("Get message end failed in recvQueue, empty queue!");
		FIFO_ClearAll(recvQueue);
		goto LOOP1;
	}
	
	// 检测包尾
	if(msgEnd.flag != (UINT32)0xEE000000)
	{
		// 包尾错误，那么移除recvQueue头一个字节，继续查找正确的包头
		char oneChar;
		FIFO_PopByLen(recvQueue, (unsigned char *)&oneChar, 1);
		printf("Get message end failed in recvQueue, empty queue!");
		goto LOOP1;
	}

	// 完整的消息包接收完毕
	FIFO_PopByLen(recvQueue, (unsigned char *)&msgHead, headSize);
	FIFO_PopByLen(recvQueue, (unsigned char *)buffer, msgHead.dataSize);
	FIFO_PopByLen(recvQueue, (unsigned char *)&msgEnd, endSize);

	return msgHead.dataSize;	
}
/***************************************************************************
*  SendMessageDown
* ------------------------------------------------------------------------
* General:
*	发送消息
*	@boardiD:		板卡ID号
*	@hDevice:		设备句柄
*	@isUseBoardID:		是否根据板卡ID号发送数据
*	@msgData:	 	用户提供的存放消息的缓冲区
*	@msgSize: 		msgData指向的缓冲区大小
*	
* 返回:  
*   >=0	表示已经发送的数据
*	<0	表示发送错误 
*             
***************************************************************************/
INT32 SendMessageDown(int boardID, HANDLE hDevice, BOOL isUseBoardID, char *msgData, unsigned int msgSize, BOOL block)
{
	struct _tagMessageHead msgHead;
	struct _tagMessageEnd msgEnd;
	int	headSize, endSize;
	unsigned int pos = 0;
	int nWrTime = 0;
	if(msgSize > MSGSIZE)
	{
		printf("msgSize is too bigger in SendMessageUp!");
		return -1;		// 消息包长度必须小于MSGSIZE
	}

	// 写入消息头
	msgHead.flag = 0x00FF;
	msgHead.dataSize = msgSize;
	headSize = sizeof(msgHead);

	if(isUseBoardID)
	{
		DWORD nFreeBytes;
		while((DWORD)(nFreeBytes = HwShnQueryFreeBytes(boardID)) < (sizeof(msgHead) + msgSize + sizeof(msgEnd)))
		{
			//char szErr[256];
			//sprintf(szErr,"BoardId %d: not enough QueueBuff(%d < %d)",boardID,nFreeBytes,sizeof(msgHead) + msgSize + sizeof(msgEnd));
			//OutputDebugString(szErr);
			Sleep(5);
			nWrTime++;
			if(nWrTime > 200) return -1;
		}
		nWrTime = 0;
		while(HwShnMsgTx(boardID, (char *)&msgHead, sizeof(msgHead)) < 0)
		{
			Sleep(5);
			nWrTime++;
			if(nWrTime > 200) return -1;
		}; 
		nWrTime = 0;
		// 写入消息体
		while(HwShnMsgTx(boardID, msgData, msgSize) < 0)
		{
			Sleep(5);
			nWrTime++;
			if(nWrTime > 200) return -1;
		};
	
		// 写入消息尾
		msgEnd.flag = 0xEE000000;
		endSize = sizeof(msgEnd);
		nWrTime = 0;
		while(HwShnMsgTx(boardID, (char *)&msgEnd, endSize) < 0)
		{
			Sleep(5);
			nWrTime++;
			if(nWrTime > 200) return -1;
		};
	}
	else
	{
		nWrTime = 0;
		while(SendToDevice(hDevice, (char *)&msgHead, sizeof(msgHead)) < 0)
		{
			Sleep(20);
			nWrTime++;
			if(nWrTime < 500) return -1;
		};
		
		// 写入消息体
		nWrTime = 0;
		while(SendToDevice(hDevice, msgData, msgSize) < 0)
		{
			Sleep(20);
			nWrTime++;
			if(nWrTime < 500) return -1;
		};
		
		// 写入消息尾
		msgEnd.flag = 0xEE000000;
		endSize = sizeof(msgEnd);
		nWrTime = 0;
		while(SendToDevice(hDevice, (char *)&msgEnd, endSize) < 0)
		{
			Sleep(20);
			nWrTime++;
			if(nWrTime < 500) return -1;
		};
	}
	
	return msgSize;
}
typedef UINT (WINAPI *WINAPI_GetWindowsDirectory)(LPTSTR lpBuffer, UINT uSize);
WINAPI_GetWindowsDirectory myGetWindowsDirectory;
int SHNLoad537(INT32 boardID)
{
	struct _tagLoaderMsg lMsg;
	FILE	*binFile = NULL;
	char	fullPath[MAX_PATH]="";
#ifdef OS_MSWIN
	char	filePath[MAX_PATH] = "\\system32\\drivers\\shn537.bin";
	HMODULE hDll = GetModuleHandle("Kernel32");
	if(NULL == hDll)
	{
		return -1; 
	}
    myGetWindowsDirectory = (WINAPI_GetWindowsDirectory)GetProcAddress(hDll,"GetSystemWindowsDirectoryA");
    if (NULL == myGetWindowsDirectory)
    {
        myGetWindowsDirectory = (WINAPI_GetWindowsDirectory)GetProcAddress(hDll,"GetWindowsDirectoryA");
		if(NULL == myGetWindowsDirectory)
		{
			return -1;
		}
    }
#elif  defined(OS_LINUX)
	char	filePath[MAX_PATH] = "/usr/local/lib/shcti/firmware/shn537.bin";
#endif
	int		fileLength;
	char	buffer[MSGSIZE];
	int		result;
	int		realLength = 0;
	int		lastPacket = FALSE;
	unsigned char	md5Buffer[16];
	int		i;
	ULONG	dwStartTick;
	PVOID pOld;//added by yy
	
	// 1. 分配消息接收缓冲区
	recvQueue = FIFO_AllocMem(NULL, 2 * MAX_MESSAGE_LENGTH, NULL);
	if(recvQueue == NULL)
	{
#ifndef OS_MSWIN
			fprintf(stderr,"\n%s:%d",__FUNCTION__,__LINE__);
#endif
			return -1;
	}

	// 启动传输计时
	dwStartTick = GetTickCount();
	
	// 2. 确定底层已经运行
	while(1)
	{
		// 2.1 发送运行loader消息
		lMsg.message = MSG_RUN_LOADER;
		lMsg.value = 0;
		
		if(SendMessageDown(boardID, NULL, TRUE, (char *)&lMsg, sizeof(lMsg), TRUE) < 0)
		{
#ifndef OS_MSWIN
				fprintf(stderr,"\n%s:%d",__FUNCTION__,__LINE__);
#endif
				goto ERROUT2;
		}

		// 2.2. 等待底层loader程序启动，并接收运行状态消息
		result = ReceiveMessage(boardID, NULL, TRUE, (char *)&lMsg, sizeof(lMsg), FALSE);
		if(result == sizeof(lMsg))
		{
	
			if(lMsg.message != MSG_LOADER_RUNSTATE || lMsg.value != LOADER_RS_RUNING)
			{
#ifndef OS_MSWIN
					fprintf(stderr,"\n%s:%d",__FUNCTION__,__LINE__);
#endif
					goto ERROUT2;
			}
			else
					break;
		}
		else
		{
			if(result < 0)
			{
#ifndef OS_MSWIN
				fprintf(stderr,"\n%s:%d",__FUNCTION__,__LINE__);
#endif
				goto ERROUT2;
			}
		}

		Sleep(100);

		// 如果时间超过30s, 那么传输超时
		if((GetTickCount() - dwStartTick) > 30000)
			goto ERROUT2; 
	}
	
#ifdef OS_MSWIN
	// 3. 获取shn537.bin文件地址
	if(!myGetWindowsDirectory(fullPath, MAX_PATH))
	{
		FreeLibrary(hDll);
		hDll = NULL;
		goto ERROUT2;
	}
	FreeLibrary(hDll);
	hDll = NULL;
	if(strlen(fullPath) + strlen(filePath) > MAX_PATH)
	{
		goto ERROUT2;
	}
#endif
	strcat(fullPath, filePath);
	//added by yy for SC-4502, 2010.03.29
#ifdef OS_MSWIN
	if (IsWow64())
	{
		if (fnWow64DisableWow64FsRedirection)
			fnWow64DisableWow64FsRedirection(&pOld);
	}
#endif
	// 4. 打开shn537 bin文件
	binFile = fopen(fullPath, "rb");
	if(binFile == NULL)
	{
#ifndef OS_MSWIN
		fprintf(stderr,"\n%s:%d,%s",__FUNCTION__,__LINE__,fullPath);
		perror("fopen");
#endif
		goto ERROUT2;
	}
	
	fseek(binFile, 0, SEEK_END);
	fileLength = ftell(binFile);
	fseek(binFile, 0, SEEK_SET);
	
	// 5. 发送文件长度消息
	memset((char *)&lMsg, 0, sizeof(lMsg));
	lMsg.message = MSG_LOAD_SHN537;
	lMsg.value = fileLength;
	
	if(SendMessageDown(boardID, NULL, TRUE, (char *)&lMsg, sizeof(lMsg), TRUE) < 0)
	{
#ifndef OS_MSWIN
			fprintf(stderr,"\n%s:%d",__FUNCTION__,__LINE__);
#endif
			goto ERROUT1;
	}

	// 6. 传送bin文件
	while(1)
	{
		Sleep(10);		
		result = fread(buffer, sizeof(char), MSGSIZE/2, binFile);
		//DbgPrint("send data len %d",result);
		if(result <= 0)
		{
				if(feof(binFile))
				{
					fclose(binFile);
					break;
				}
				else
				{
#ifndef OS_MSWIN
					fprintf(stderr,"\n%s:%d",__FUNCTION__,__LINE__);
#endif
					goto ERROUT1;
				}
		}

		if(lastPacket == TRUE)
		{
#ifndef OS_MSWIN
			fprintf(stderr,"\n%s:%d",__FUNCTION__,__LINE__);
#endif
			goto ERROUT1;
		}
		// 必须发送偶数数据，如果fread返回奇数数据，那么这包必须为bin文件最后一包数据，并且在后面补1位无用数据，凑成偶数
		// 接收端根据之前传送的文件大小来决定是否抛弃最后一位。
		if(result % 2 == 1)
		{
			result++;
			lastPacket = TRUE;
		}
	
		if(SendMessageDown(boardID, NULL, TRUE, (char *)&buffer, result, TRUE) < 0)
		{

#ifndef OS_MSWIN
			fprintf(stderr,"\n%s:%d",__FUNCTION__,__LINE__);
#endif
			goto ERROUT1;
		}
	}

	// 7.计算MD5码
	if(MD5_File(fullPath, md5Buffer))
	{
		return -1;
	}
		//added by yy for SC-4502, 2010.03.29
#ifdef OS_MSWIN
	if (IsWow64())
	{
		if (fnWow64RevertWow64FsRedirection)
			fnWow64RevertWow64FsRedirection(pOld);
	}
#endif
	
	// 8. 发送MD5码
	for(i = 0; i < 16; i++)
	{
		lMsg.message = MSG_FILE_MD5;
		lMsg.value = md5Buffer[i];
		
		if(SendMessageDown(boardID, NULL, TRUE, (char *)&lMsg, sizeof(lMsg), TRUE) < 0)
		{
#ifndef OS_MSWIN
			fprintf(stderr,"\n%s:%d",__FUNCTION__,__LINE__);
#endif
			goto ERROUT2;
		}
	}

	// 9. 获取运行状态
	while(1)
	{
		result = ReceiveMessage(boardID, NULL, TRUE, (char *)&lMsg, sizeof(lMsg), FALSE);
		if(result < 0)
		{
#ifndef OS_MSWIN
			fprintf(stderr,"\n%s:%d",__FUNCTION__,__LINE__);
#endif
			goto ERROUT2;
		}
		else if(result == 0)
		{
			Sleep(20);
			// 如果时间超过40s, 那么传输超时
			if((GetTickCount() - dwStartTick) > 40000)
			{
#ifndef OS_MSWIN
				fprintf(stderr,"\n%s:%d",__FUNCTION__,__LINE__);
#endif
				goto ERROUT2; 
			}
		}
		else
			break;
	}

	if(lMsg.message != MSG_LOADER_RUNSTATE || lMsg.value != LOADER_RS_DOWNLOADOK)
	{
#ifndef OS_MSWIN
			fprintf(stderr,"\n%s:%d",__FUNCTION__,__LINE__);
#endif
			goto ERROUT2;
	}

	// 10. 发送MD5 ACK
	lMsg.message = MSG_MD5_ACK;
	lMsg.value = 0;
	
	if(SendMessageDown(boardID, NULL, TRUE, (char *)&lMsg, sizeof(lMsg), TRUE) < 0)
	{
#ifndef OS_MSWIN
			fprintf(stderr,"\n%s:%d",__FUNCTION__,__LINE__);
#endif
			goto ERROUT2;
	}
	
	FIFO_FreeMem(recvQueue);

	Sleep(8);

#ifdef OS_MSWIN
	HwChange2DMA(boardID);	//aded by netwolf for sc-4345
#endif
	return 0;
ERROUT1:
	fclose(binFile);
	
ERROUT2:
	FIFO_FreeMem(recvQueue);

	return -1;
}

int WriteDevice(HANDLE hDevice, LPCSTR filePath)
{
	struct _tagLoaderMsg lMsg;
	FILE	*binFile = NULL;
	int		fileLength;
	char	buffer[MSGSIZE];
	int		result;
	int		realLength = 0;
	int		lastPacket = FALSE;
	unsigned char	md5Buffer[16];
	int		i;
	ULONG	dwStartTick;

	// 分配消息接收缓冲区
	recvQueue = FIFO_AllocMem(NULL, 2 * MAX_MESSAGE_LENGTH, NULL);
	if(recvQueue == NULL)
		return -1;

	// 启动传输计时
	dwStartTick = GetTickCount();

	// 确定底层已经运行
	while(1)
	{
		// 发送运行loader消息
		lMsg.message = MSG_RUN_LOADER;
		lMsg.value = 0;
		
		if(SendMessageDown(-1, hDevice, FALSE, (char *)&lMsg, sizeof(lMsg), TRUE) < 0)
		{
			goto ERROUT2;
		}

		// 等待底层loader程序启动，并接收运行状态消息
		result = ReceiveMessage(-1, hDevice, FALSE, (char *)&lMsg, sizeof(lMsg), FALSE);
		if(result == sizeof(lMsg))
		{
	
			if(lMsg.message != MSG_LOADER_RUNSTATE || lMsg.value != LOADER_RS_RUNING)
			{
				goto ERROUT2;
			}
			else
				break;
		}
		else
		{
			if(result < 0)
				goto ERROUT2;
		}

		Sleep(200);
		
		// 如果时间超过30s, 那么传输超时
		if((GetTickCount() - dwStartTick) > 30000)
			goto ERROUT2; 
	}

	// 打开updatelinux bin文件
	binFile = fopen(filePath, "rb");
	if(binFile == NULL)
	{
		goto ERROUT2;
	}
	
	fseek(binFile, 0, SEEK_END);
	fileLength = ftell(binFile);
	fseek(binFile, 0, SEEK_SET);
	
	// 发送文件长度消息
	memset((char *)&lMsg, 0, sizeof(lMsg));
	lMsg.message = MSG_UPDATE_SYSTEM;
	lMsg.value = fileLength;
	
	if(SendMessageDown(-1, hDevice, FALSE, (char *)&lMsg, sizeof(lMsg), TRUE) < 0)
	{
		goto ERROUT1;
	}

	// 传送bin文件
	while(1)
	{
		result = fread(buffer, sizeof(char), MSGSIZE/2, binFile);
		if(result <= 0)
		{
			if(feof(binFile))
			{
				fclose(binFile);
				break;
			}
			else
			{
				goto ERROUT1;
			}
		}

		if(lastPacket == TRUE)
			goto ERROUT1;
		
		// 必须发送偶数数据，如果fread返回奇数数据，那么这包必须为bin文件最后一包数据，并且在后面补1位无用数据，凑成偶数
		// 接收端根据之前传送的文件大小来决定是否抛弃最后一位。
		if(result % 2 == 1)
		{
			result++;
			lastPacket = TRUE;
		}
	
		if(SendMessageDown(-1, hDevice, FALSE, (char *)&buffer, result, TRUE) < 0)
		{
			goto ERROUT1;
		}
		Sleep(40);
	}

	// 计算MD5码
	if(MD5_File(filePath, md5Buffer))
	{
		return -1;
	}
	
	// 发送MD5码
	for(i = 0; i < 16; i++)
	{
		lMsg.message = MSG_FILE_MD5;
		lMsg.value = md5Buffer[i];
		
		if(SendMessageDown(-1, hDevice, FALSE, (char *)&lMsg, sizeof(lMsg), TRUE) < 0)
		{
			goto ERROUT2;
		}
	}

	// 获取运行状态
	while(1)
	{
		result = ReceiveMessage(-1, hDevice, FALSE, (char *)&lMsg, sizeof(lMsg), FALSE);
		if(result < 0)
		{
			goto ERROUT2;
		}
		else if(result == 0)
		{
			// 如果时间超过4分钟, 那么传输超时
			if((GetTickCount() - dwStartTick) > 240000)
				goto ERROUT2;
		}
		else
			break;
	}
	
	if(lMsg.message != MSG_LOADER_RUNSTATE || lMsg.value != LOADER_RS_DOWNLOADOK)
	{
		goto ERROUT2;
	}

	// 发送MD5 ACK
	lMsg.message = MSG_MD5_ACK;
	lMsg.value = 0;
	
	if(SendMessageDown(-1, hDevice, FALSE, (char *)&lMsg, sizeof(lMsg), TRUE) < 0)
	{
		goto ERROUT2;
	}

	// 接收更新状态
	result = ReceiveMessage(-1, hDevice, FALSE, (char *)&lMsg, sizeof(lMsg), TRUE);
	if(result < 0 || result < sizeof(lMsg))
	{
		goto ERROUT2;
	}
	
	if(lMsg.message != MSG_UPDATE_SYSTEM || lMsg.value != 0)
	{
		goto ERROUT2;
	}

	FIFO_FreeMem(recvQueue);

	Sleep(8);

	return 0;
ERROUT1:
	fclose(binFile);
ERROUT2:
	FIFO_FreeMem(recvQueue);
	return -1;
}

int SHNUpdateSystem(LPCSTR fileName)
{
	char	szDeviceName[100];
	HANDLE	hDevice;
	BOOL	bResult;
	DWORD 		iBytes;
	int		iDeviceID = 0;
	int		i;
	
	for(i = 0; i < 20; i++)
	{
		hDevice = NULL;
#ifdef OS_MSWIN
		wsprintf(szDeviceName, "\\\\.\\pci9050-%d", i);
		hDevice = CreateFile(szDeviceName,
			0,
			0,
			NULL,
			CREATE_NEW,
			FILE_ATTRIBUTE_NORMAL,
			NULL
			);
#elif defined(OS_UNIX)
//need linux special
#endif
		
		if(hDevice == INVALID_HANDLE_VALUE)
			continue;
		
		// 获取板卡序列号
		bResult = DeviceIoControl(hDevice,
			IOCTL_HwGetBoardModel,
			NULL,
			0,
			&iDeviceID,
			sizeof(int),
			&iBytes,
			0);
		if(!bResult)
		{
			wsprintf(szSsmErrMsg, "Get Board Model failed!");
			CloseHandle(hDevice);
			return -1;
		}
		
		if(iDeviceID == SHN_240B_CT_PCI_PLUS ||
		   iDeviceID == SHN_120B_CT_PCI_PLUS ||
		   iDeviceID == SHN_120B_CT_PCIE_PLUS ||
		   iDeviceID == SHN_60B_CT_PCI_PLUS 
		   //+++START+++ added by netwolf for new ipCard,08.11.06
		   || iDeviceID == SHN_32B_CT_PCI_PLUS
		   || iDeviceID == SHN_16B_CT_PCI_PLUS
		   || iDeviceID == SHN_8B_CT_PCI_PLUS 
		   //+++ END +++ added by netwolf for new ipCard,08.11.06
		   )

		{
			// 关闭驱动
			DeviceIoControl(hDevice,
				IOCTL_HwCloseMsgDSPBF537,
				NULL,
				0,
				NULL,
				0,
				&iBytes,
				NULL);	
			
			 // 初始化驱动
			 bResult = DeviceIoControl(hDevice,
					IOCTL_HwInitMsgDSPBF537,
					NULL,
					0,
					NULL,
					0,
					&iBytes,
					NULL);	

			if(!bResult)
			{
				wsprintf(szSsmErrMsg, "Init BF537 and DSP failed!");
				CloseHandle(hDevice);
				return -1;
			}
		
			// 更新系统
			if(WriteDevice(hDevice, fileName) < 0)
			{
				wsprintf(szSsmErrMsg, "Update linux failed for board(slot:%i)!", i);
				CloseHandle(hDevice);

				// 关闭驱动
				DeviceIoControl(hDevice,
					IOCTL_HwCloseMsgDSPBF537,
					NULL,
					0,
					NULL,
					0,
					&iBytes,
					NULL);	
				return -1;
			}

			// 关闭驱动
			DeviceIoControl(hDevice,
				IOCTL_HwCloseMsgDSPBF537,
				NULL,
				0,
				NULL,
				0,
				&iBytes,
				NULL);	
		}

		CloseHandle(hDevice);
	}
	return 0;
}

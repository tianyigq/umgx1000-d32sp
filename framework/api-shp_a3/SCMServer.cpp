//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：SCMServer.cpp
//摘    要：Ssm与ShCtiConfig.exe配置程序进行通信的功能模块
//


//*******************************************************************************
//修改记录:
// 1.   标记：wangjiang for cPCI 2003.4.23
//  增加对SHD-30/60/120A-CT/CPCI SHT-16B-CT/CPCI卡以及热插拔的支持。
//*******************************************************************************
#include "platform/compat.h"

#if defined(OS_MSWIN)
#include <windows.h>
#include <process.h>
#endif

#define _SCMA3_CPP
#include "shssm.h"
#include "Scma3.h"


//--Global Variables defines-------------------
typedef BOOL (*SCMA3MSGHANDLER)(UCHAR, UCHAR , UCHAR, DWORD);
HANDLE hSCMMmf;
LPVOID lpvSCMMmfVa;
PSCM_MSGBUFER  pToSCMServer, pToSCMClient;
SCMA3MSGHANDLER  RcvSCMMsgHandler = NULL;

HANDLE g_hsemToServer;
HANDLE g_hsemToClient;
HANDLE g_hSCMRcvMsgThread;
HANDLE g_heSCMServerClosing;
HANDLE g_heSCMClientClosed ;
BOOL g_bIsSCMOpen;
#ifdef OS_UNIX

int cpcievent_fd = -1;
int cpci_monitor_thread_finish = 0;
void*    CPCIUserSpaceMonitorThread(void*);
pthread_t  cpci_monitor_thread;
#endif


HANDLE g_hA3Load = NULL;// added by xxh for semaphore, 2006.7.14
//--Global Variables defines-------------------

extern void SafeCloseHandle(HANDLE h);
extern BOOL SendSCMServerInitMsg();

BOOL SCMServerInit()
{
#ifdef OS_MSWIN  // appended by cqb for Linux Transplant
    int  w;

    //+++start+++ added by xxb, for 060908-bug-广州聚星园-服务启动Test,配置程序热插拔不正常,2006.9.11
    SECURITY_DESCRIPTOR lsd;
    InitializeSecurityDescriptor(&lsd, SECURITY_DESCRIPTOR_REVISION);
    SetSecurityDescriptorDacl(&lsd, TRUE, NULL, FALSE);
    SECURITY_ATTRIBUTES  sa;
    sa.nLength = sizeof(SECURITY_ATTRIBUTES);
    sa.lpSecurityDescriptor = &lsd;
    sa.bInheritHandle = FALSE;
    //+++end+++ added by xxb, for 060908-bug-广州聚星园-服务启动Test,配置程序热插拔不正常,2006.9.11
	//hSCMMmf = OpenFileMapping(FILE_MAP_ALL_ACCESS, FALSE, "MMF_SCM_PIPE");//masked by gaoliang for SC-1580 Ss7ISUP 协议下以服务方式后台启动Ss7Monitor.exe,通道状态不可用，2009/11/30
 	hSCMMmf = OpenFileMapping(FILE_MAP_ALL_ACCESS,FALSE,"Global\\MMF_SCM_PIPE");//added by gaoliang for SC-1580 Ss7ISUP 协议下以服务方式后台启动Ss7Monitor.exe,通道状态不可用，2009/11/30
	//Add by pgy for SC-4443
	if (hSCMMmf == NULL)
	{
		hSCMMmf = OpenFileMapping(FILE_MAP_ALL_ACCESS,FALSE,"MMF_SCM_PIPE");
	}
	//End add by pgy for SC-4443
    if (hSCMMmf == NULL)
    {
		//+++START+++masked by gaoliang for SC-1580 Ss7ISUP 协议下以服务方式后台启动Ss7Monitor.exe,通道状态不可用，2009/11/30
		/*
        hSCMMmf = CreateFileMapping(INVALID_HANDLE_VALUE,
                                    &sa,
                                    PAGE_READWRITE | SEC_COMMIT,
                                    0,
                                    sizeof(SCM_MSGBUFER) * 2,
                                    "MMF_SCM_PIPE");

		*/
		//+++END+++masked by gaoliang for SC-1580 Ss7ISUP 协议下以服务方式后台启动Ss7Monitor.exe,通道状态不可用，2009/11/30
		//+++START+++added by gaoliang for SC-1580 Ss7ISUP 协议下以服务方式后台启动Ss7Monitor.exe,通道状态不可用，2009/11/30
		hSCMMmf = CreateFileMapping( INVALID_HANDLE_VALUE,
										&sa,
										PAGE_READWRITE|SEC_COMMIT,
										0,
										sizeof(SCM_MSGBUFER)*2,
										"MMF_SCM_PIPE");	//SC-4443
		//+++END+++added by gaoliang for SC-1580 Ss7ISUP 协议下以服务方式后台启动Ss7Monitor.exe,通道状态不可用，2009/11/30
    }

    if (hSCMMmf != NULL && GetLastError() == ERROR_ALREADY_EXISTS) return FALSE;

    if (hSCMMmf == NULL) return FALSE;

    if ((lpvSCMMmfVa = MapViewOfFile(hSCMMmf, FILE_MAP_WRITE, 0, 0, 0)) == NULL) return FALSE;

    pToSCMServer = (PSCM_MSGBUFER) lpvSCMMmfVa;

    pToSCMClient = pToSCMServer + 1;

    pToSCMServer->wInPos  = 0;

    pToSCMServer->wOutPos = 0;

    for (w = 0; w < MAX_SCM_RCV_QUEUE; w++)
        pToSCMServer->wMsgLen[w] = 0;

    pToSCMClient->wInPos  = 0;

    pToSCMClient->wOutPos = 0;

    for (w = 0; w < MAX_SCM_RCV_QUEUE; w++)
        pToSCMClient->wMsgLen[w] = 0;

#endif   // appended by cqb for Linux Transplant
    return TRUE;
}

void SCMServerClose()
{
#ifdef OS_MSWIN   // appended by cqb for Linux Transplant

    if (lpvSCMMmfVa != NULL)
        UnmapViewOfFile(lpvSCMMmfVa);

    SafeCloseHandle(hSCMMmf);

#endif    // appended by cqb for Linux Transplant
}

BOOL SCMServerSendMsg(WORD wLen, PUCHAR pucData = NULL)
{
#ifdef OS_MSWIN   // appended by cqb for Linux Transplant

    if (pToSCMClient == NULL || pucData == NULL)
        return FALSE;

    if ((pToSCMClient->wInPos + 1) % MAX_SCM_RCV_QUEUE == pToSCMClient->wOutPos) return FALSE;

    memcpy(pToSCMClient->ucMsg[pToSCMClient->wInPos], pucData, wLen);

    pToSCMClient->wMsgLen[pToSCMClient->wInPos] = wLen;

    pToSCMClient->wInPos = (pToSCMClient->wInPos + 1) % MAX_SCM_RCV_QUEUE;

    LONG lpre;

    ReleaseSemaphore(g_hsemToClient, 1, &lpre);

#ifdef _DEBUG

    char sz[200];

    wsprintf(sz, "SCMserver: the previous Semaphore count is %d", lpre);

    OutputDebugString(sz);
#endif

#endif    // appended by cqb for Linux Transplant

    return TRUE;
}

DWORD SCMServerReceiveMsgThread(PVOID pvParam)
{
#ifdef OS_MSWIN   // appended by cqb for Linux Transplant
    PSCM_MSG pSCMMsg;
    HANDLE  h[2];
    h[0] = g_hsemToServer;
    h[1] = g_heSCMServerClosing;

    while (1)
    {
        DWORD dwRet = WaitForMultipleObjects(2, h, FALSE, 5000);

        switch (dwRet)
        {
        case WAIT_OBJECT_0 + 0: //g_hsemToServer is signaled, there comes msg from client

            while (pToSCMServer->wOutPos != pToSCMServer->wInPos)
            {
                pSCMMsg = (PSCM_MSG)(pToSCMServer->ucMsg[pToSCMServer->wOutPos]);

                switch (pSCMMsg->ucCom)
                {
                case SCM_STARTDEVICE:
                    RcvSCMMsgHandler(SCM_STARTDEVICE,
                                     pSCMMsg->ucBoardId,
                                     pSCMMsg->ucBoardModel,
                                     pSCMMsg->dwSerialNo);
                    break;

                case SCM_STOPDEVICE:
                    RcvSCMMsgHandler(SCM_STOPDEVICE,
                                     pSCMMsg->ucBoardId,
                                     pSCMMsg->ucBoardModel,
                                     pSCMMsg->dwSerialNo);
                    break;

                case SCM_CLIENTRUN:

                    if (!SendSCMServerInitMsg())
					{
#ifdef _DEBUG
                        OutputDebugString("shp_a3: SCM Server Send Msg error!\n");
#endif
					}
                    break;

                default:
#ifdef _DEBUG
                    OutputDebugString("Shp_a3: Warning: receive unknown SCM Message!\n");
#endif

                    break;
                }

                pToSCMServer->wOutPos = (pToSCMServer->wOutPos + 1) % MAX_SCM_RCV_QUEUE;
            }

            break;

        case WAIT_OBJECT_0 + 1: //g_heSCMServerClosing is signaled, thread must exit
            return 0;

        case WAIT_TIMEOUT: //Time Out, to check the g_bIsSCMOpen, in the case of error happened with EVENT

            if (g_bIsSCMOpen == FALSE) //SCM server is being close
                //_endthreadex(0); //terminate the thread
                return 0;

            break;

        case WAIT_FAILED:
            DWORD err = GetLastError();
#ifdef _DEBUG

            char sz[200];

            wsprintf(sz, "Shp_a3: Warning: Wait for SCM Message failed!, errCode = %d", err);

            OutputDebugString(sz);
#endif

            Sleep(100);

            break;
        }
    }

#endif    // appended by cqb for Linux Transplant
    return 0;  // appended by cqb for Linux Transplant
}

void SCMServerSetRxMsgHandler(SCMA3MSGHANDLER Handler)
{
#ifdef OS_MSWIN   // appended by cqb for Linux Transplant
    RcvSCMMsgHandler = Handler;
#endif    // appended by cqb for Linux Transplant
}

//add by wangjiang for cPCI 2003.4.23---begin
void SetHotSwapStep(int nBId, UCHAR ucStep)
{
#ifdef OS_MSWIN   // appended by cqb for Linux Transplant
    Board[nBId].ucHotSwapStep = ucStep;
#endif    // appended by cqb for Linux Transplant
}

//add by wangjiang for cPCI 2003.4.23---end

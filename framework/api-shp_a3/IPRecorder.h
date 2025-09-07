#ifndef __IPRECORDER_H
#define __IPRECORDER_H

#ifdef WIN32
#include <windows.h>
#endif

#pragma warning(disable:4786)
#pragma warning(push)
#include <string>
#include <map>
#include <vector>
#pragma warning(pop)

using   namespace   std;

#include "common.h"

typedef struct tagCFG_IPR
{//SynIPRecorder相关的配置项，具体的函数请对照SynIPRecorder配置项说明
	char szRecorderServerIP[32];	//对应RecorderServerIP
	int nRecorderServerPort;		//对应RecorderServerPort
//	BOOL bEnableAGC;					//对应EnableAGC
//	BOOL bEnableInBindDTMFChk;		//对应EnableInBindDTMFChk
//	int	nReocrderMixerType;			//对应ReocrderMixerType
	int nTotalAuthChNO;				//授权通道数量
	int nUsefulChNO;				//可以使用的通道数量
	vector<pClientInfo> vClntInfo;	//客户端的相关信息
	//vector<pIPR_SessionInfo> vIPR_SessionInfo;	//Session信息
	CRITICAL_SECTION sec;
	HANDLE hGCIThread;		//SynGCI的线程句柄
	int nNowMaxSlaverId;	//用于保存最大的SlaverId,递增
	BOOL bHasKey;			//是否有USB KEY，授权控制

	HANDLE hSendEvent;		//用于存放发送事件，阻塞控制


	//以下几个配置项的值用于初始化Slaver======
	int nRcvTimeSpan;				//接收线程的工作周期，slaver端多长时间接收一次RTP数据，默认值为20
	int nCodecInBufferSize;			//临时存放等待解码的缓冲区的大小，单位为字节，默认值为4096
	int nSlaverLogLevel;			//Slaver端的日志等级，0系统级错误，1普通出错，2警告，3普通信息，4 api 进入退出信息,5 slaver和master之间通信数据信息 6调试信息
	int nSlaverLogType;				//Slaver端的日子显示方式，0在控制台输出，1在slaver端的DbgView输出，2在slaver端的log文件输出，3传回master，默认值为3
	int nMinRecorderJitterBuffer;
	int nMaxRecorderJitterBuffer;
	int nIPRRAppCHNum;  //IPRR通道的可用判断与其他不一致
	int nRTPTimeOut;
	int nRecordStateReturnTime;
	//========================================
}*pCFG_IPR;
//SlaverID+SessionID的组合,用于明确是哪个Slaver的Session
typedef union tagSlaverSession
{
	__int64	nSlSession;	//SlaverID+SessionID的组合	
	struct
	{
		DWORD dwSlaverId;
		DWORD dwSessionId;
	};
}SlaverSession,*pSlaverSession;

typedef int (*MsgCallBack)(IPR_Addr ipAddr,PVOID pvInfo,DWORD dwLen);
typedef bool (*CallBackListen)(IPR_Addr ipAddr,int nFlag);
typedef BOOL (* pfnMSInitIPRR)(CallBackListen fn,char* szRecorderServerIP,int nRecorderServerPort,char szSsmErrMsg[]);
typedef void (* pfnMSUnInitIPRR)();
typedef int (* pfnMSInitSlaver)(IPR_Addr ipAddr,WORD wRcvTimeSpan,DWORD dwCBInBLen,UCHAR ucLogType,UCHAR ucLogLevel,int nMinJB,int nMaxJB,int nRTPTimeOut);
typedef int (* pfnMSRecToFile)(IPR_Addr ipAddr,DWORD dwSessionId, LPTSTR pszFileName,int nFormat,int nRecorderMixerType, int nRecOtherType,int nRecorderPriVlm, int nRecorderSecVlm, DWORD dwStartPos, DWORD dwBytes, DWORD dwTime, int nMask,int nCh);
typedef int (* pfnMSPauseRecToFile)(IPR_Addr ipAddr,DWORD dwSessionId);
typedef int (* pfnMSRestartRecToFile)(IPR_Addr ipAddr,DWORD dwSessionId);
typedef int (* pfnMSStopRecToFile)(IPR_Addr ipAddr,DWORD dwSessionId);
typedef int (* pfnMSRecToMem)(IPR_Addr ipAddr,DWORD dwSessionId,int nFormat, int nRecorderMixerType,int nRecOtherType,int nRecorderPriVlm,int nRecorderSecVlm);
typedef int (* pfnMSStopRecToMem)(IPR_Addr ipAddr,DWORD dwSessionId);
typedef int (* pfnMSStartRecSlaver)(IPR_Addr ipAddr, int nTotalResources, int nThreadPairs);
typedef int (* pfnMSCloseRecSlaver)(IPR_Addr ipAddr);
typedef int (* pfnMSActiveSession)(IPR_Addr ipAddr, DWORD dwSessionId, 
							   LPSTR szPriAddr, int nPriPort, int nPriRcvPort, int nPriCodec,
							   LPSTR szSecAddr, int nSecPort, int nSecRcvPort, int nSecCodec);
typedef int (* pfnMSDeActiveSession)(IPR_Addr ipAddr,DWORD dwSessionId);
typedef int (* pfnMSActiveAndRec)(IPR_Addr ipAddr, DWORD dwSessionId, int nCodec, int nPriPort, int nSecPort,
							   LPTSTR pszFileName, int nFormat, int nRecorderMixerType, int nRecOtherType, 
							   int nRecorderPriVlm, int nRecorderSecVlm, DWORD dwStartPos, DWORD dwBytes, 
							   DWORD dwTime, int nMask);
typedef int (* pfnMSDeActiveAndStopRec)(IPR_Addr ipAddr,DWORD dwSessionId);
typedef int (* pfnMSRegMsgCallBack)(int nCmdId,MsgCallBack cbFn);
typedef int (* pfnSendInfo)(IPR_Addr ipAddr,WORD wCmd,PVOID pvInfo,DWORD dwLen);
typedef int (*pfnMSConnect)(char* szSvrAddr,int nSvrPort,char* szCltAddr,int nCltPort);

/******************************************************************************
 *	MsgHeartBeat
 * ----------------------------------------------------------------------------
 *	General: 处理ID_SM_HEARTBEAT的消息
 *
 *	ipAddr: 是谁发的？
 *
 *	pvInfo: 需要处理的消息
 *
 *	dwLen: 消息长度
 *
 *	return:	 0成功，-1失败
 *****************************************************************************/
int MsgHeartBeat(IPR_Addr ipAddr,PVOID pvInfo,DWORD dwLen);
int MsgDisconnect_SS(IPR_Addr ipAddr, PVOID pvInfo, DWORD dwLen);
int MsgStopRec(IPR_Addr ipAddr, PVOID pvInfo, DWORD dwLen);
//int MsgGetRecInfo_CB(IPR_Addr ipAddr, PVOID pvInfo, DWORD dwLen);
int MsgReportDTMFInfo(IPR_Addr ipAddr, PVOID pvInfo, DWORD dwLen);
int MsgRcvRecData(IPR_Addr ipAddr, PVOID pvInfo, DWORD dwLen);
int MsgReportRecInfo(IPR_Addr ipAddr, PVOID pvInfo, DWORD dwLen);
int MsgLogInfo_CB(IPR_Addr ipAddr, PVOID pvInfo, DWORD dwLen);
int MsgReportComputerInfo(IPR_Addr ipAddr, PVOID pvInfo, DWORD dwLen);
int MsgRequest_CB(IPR_Addr ipAddr, PVOID pvInfo, DWORD dwLen);

//BOOL IPRRecToFile(PCH_INFO pCh, LPCSTR pszFileName, int nFormat, DWORD dwStartPos, DWORD dwBytes, DWORD dwTime, int nMask, LPRECTOMEM pfnRecToMem);
//BOOL IPRPauseRecToFile(PCH_INFO pCh);
//BOOL IPRRestartRecToFile(PCH_INFO pCh);
//int IPRStopRecToFile(PCH_INFO pCh);
int IPRCheckRecordToFile(PCH_INFO pCh);
//BOOL IPRRecToMem(PCH_INFO pCh, int nFormat, LPBYTE pBuf, DWORD dwBufSize, DWORD dwStartOffset);
//BOOL IPRStopRecToMem(PCH_INFO pCh);
int	IPRSetRecAGC(int nChId, int nAGCSwitch);

BOOL InitIPRR(int nBId,LPSTR lpFile);
void UnInitIPRR();
//8MS中断
void IPROnTimer();
//授权管理
void IPRAuthManager(int nHasKey);

#if 0
//聪明锁，省去了加锁解锁的麻烦过程
//但也不会加锁一大块代码
class SmartLock
{
public:
	SmartLock(CRITICAL_SECTION* lock)
	{
		m_bLocked = FALSE;
		m_pLock = lock;
	}
	~SmartLock()
	{
		if(m_pLock && m_bLocked)
			LeaveCriticalSection(m_pLock);
	}
	void SLock()	//加锁
	{
		if(!m_bLocked && m_pLock)
		{
			EnterCriticalSection(m_pLock);
			m_bLocked = TRUE;
		}
	}
	void SUnLock()	//解锁
	{
		if(m_bLocked && m_pLock)
		{
			LeaveCriticalSection(m_pLock);
			m_bLocked = FALSE;
		}
	}
private:
	CRITICAL_SECTION* m_pLock;
	bool m_bLocked;	
};
#endif
#endif

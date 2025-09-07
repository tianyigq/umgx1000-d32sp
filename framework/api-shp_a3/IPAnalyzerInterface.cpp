#ifdef WIN32
#include "windows.h"
#endif
#include <arpa/inet.h>
#include "shssm.h"
#include "IPAnalyzerInterface.h"
#include "hwdll.h"

HINSTANCE hDllIPAnalyzer = NULL;
pfnIPAStart fIPAStart;
pfnIPAClose fIPAClose;
pfnIPAOnTimer fIPAOnTimer;
pfnIPA_PCAPInit fIPA_PCAPInit;
pfnIPA_PCAPClose fIPA_PCAPClose;
pfnIPAAddProtocol fIPAAddProtocol;
pfnIPARmvProtocol fIPARmvProtocol;
pfnIPAGetStationCount fIPAGetStationCount;
pfnIPAGetStationList fIPAGetStationList;
pfnIPAGetStationInfo fIPAGetStationInfo;
pfnIPAGetSessionInfo fIPAGetSessionInfo;
pfnIPASetMonitorType fIPASetMonitorType;
pfnIPAAddStationToMap fIPAAddStationToMap;
pfnIPARmvStationFromMap fIPARmvStationFromMap;
pfnIPRSendSession fIPRSendSession;
pfnIPAStopSendSession fIPAStopSendSession;
pfnIPAGetProtocol fIPAGetProtocol;    
pfnIPAGetLastErrMsg fIPAGetLastErrMsg;
pfnIPAChkForward fIPAChkForward;
pfnIPAGetMonitorType fIPAGetMonitorType;
pfnIPAGetPTWithSessionID fIPAGetPTWithSessionID;
pfnIPAGetStationInfoEx fIPAGetStationInfoEx;
pfnIPAAddStationToMapEx fIPAAddStationToMapEx;
pfnIPAGetCallInfo fIPAGetCallInfo;
tagCFG_IPA g_IPRAInfo;
int nIPA_BoardId = -1;
extern void ChannelToNextStep(PCH_INFO pCh, int nNewStep);

//加载IPAnalyzer.dll，并初始化接口函数指针
BOOL LoadDllIPAnalyzer()
{
	char szDllFile[MAX_PATH];
	
#ifdef WIN32
	lstrcpy(szDllFile , "IPAnalyzer.dll");
 #elif defined(OS_LINUX)
	lstrcpy(szDllFile , "libIPAnalyzer.so");
 #endif 
	hDllIPAnalyzer = LoadLibrary(szDllFile);
	
	if (hDllIPAnalyzer == NULL)
    {
        wsprintf(szSsmErrMsg, "Load IPAnalyzer.dll failed!");
        return FALSE;
    }

	fIPAStart = (pfnIPAStart)GetProcAddress(hDllIPAnalyzer, "IPAStart");
	if(NULL == fIPAStart)
	{
		wsprintf(szSsmErrMsg, "Init error: IPAStart() not found! DLL=%s!", szDllFile);
		return FALSE;
	}

	fIPAClose = (pfnIPAClose)GetProcAddress(hDllIPAnalyzer, "IPAClose");
	if(NULL == fIPAClose)
	{
		wsprintf(szSsmErrMsg, "Init error: IPAClose() not found! DLL=%s!", szDllFile);
		return FALSE;
	}

	fIPAOnTimer = (pfnIPAOnTimer)GetProcAddress(hDllIPAnalyzer, "IPAOnTimer");
	if(NULL == fIPAOnTimer)
	{
		wsprintf(szSsmErrMsg, "Init error: IPAOnTimer() not found! DLL=%s!", szDllFile);
		return FALSE;
	}
	
	fIPA_PCAPInit = (pfnIPA_PCAPInit)GetProcAddress(hDllIPAnalyzer, "IPAnalyzer_PCAPInit");
	if(NULL == fIPA_PCAPInit)
	{
		wsprintf(szSsmErrMsg, "Init error: IPAnalyzer_PCAPInit() not found! DLL=%s!", szDllFile);
		return FALSE;
	}

	fIPA_PCAPClose = (pfnIPA_PCAPClose)GetProcAddress(hDllIPAnalyzer, "IPAnalyzer_PCAPClose");
	if(NULL == fIPA_PCAPClose)
	{
		wsprintf(szSsmErrMsg, "Init error: IPAnalyzer_PCAPClose() not found! DLL=%s!", szDllFile);
		return FALSE;
	}

	fIPAAddProtocol = (pfnIPAAddProtocol)GetProcAddress(hDllIPAnalyzer, "IPAAddProtocol");
	if(NULL == fIPAAddProtocol)
	{
		wsprintf(szSsmErrMsg, "Init error: IPAAddProtocol() not found! DLL=%s!", szDllFile);
		return FALSE;
	}

	fIPARmvProtocol = (pfnIPARmvProtocol)GetProcAddress(hDllIPAnalyzer, "IPARmvProtocol");
	if(NULL == fIPARmvProtocol)
	{
		wsprintf(szSsmErrMsg, "Init error: IPARmvProtocol() not found! DLL=%s!", szDllFile);
		return FALSE;
	}

	fIPAGetStationCount = (pfnIPAGetStationCount)GetProcAddress(hDllIPAnalyzer, "IPAGetStationCount");
	if(NULL == fIPAGetStationCount)
	{
		wsprintf(szSsmErrMsg, "Init error: IPAGetStationCount() not found! DLL=%s!", szDllFile);
		return FALSE;
	}

	fIPAGetStationList = (pfnIPAGetStationList)GetProcAddress(hDllIPAnalyzer, "IPAGetStationList");
	if(NULL == fIPAGetStationList)
	{
		wsprintf(szSsmErrMsg, "Init error: IPAGetStationList() not found! DLL=%s!", szDllFile);
		return FALSE;
	}

	fIPAGetStationInfo = (pfnIPAGetStationInfo)GetProcAddress(hDllIPAnalyzer, "IPAGetStationInfo");
	if(NULL == fIPAGetStationInfo)
	{
		wsprintf(szSsmErrMsg, "Init error: IPAGetStationInfo() not found! DLL=%s!", szDllFile);
		return FALSE;
	}

	fIPAGetSessionInfo = (pfnIPAGetSessionInfo)GetProcAddress(hDllIPAnalyzer, "IPAGetSessionInfo");
	if(NULL == fIPAGetSessionInfo)
	{
		wsprintf(szSsmErrMsg, "Init error: IPAGetSessionInfo() not found! DLL=%s!", szDllFile);
		return FALSE;
	}

	fIPASetMonitorType = (pfnIPASetMonitorType)GetProcAddress(hDllIPAnalyzer, "IPASetMonitorType");
	if(NULL == fIPASetMonitorType)
	{
		wsprintf(szSsmErrMsg, "Init error: IPASetMonitorType() not found! DLL=%s!", szDllFile);
		return FALSE;
	}

	fIPAAddStationToMap = (pfnIPAAddStationToMap)GetProcAddress(hDllIPAnalyzer, "IPAAddStationToMap");
	if(NULL == fIPAAddStationToMap)
	{
		wsprintf(szSsmErrMsg, "Init error: IPAAddStationToMap() not found! DLL=%s!", szDllFile);
		return FALSE;
	}

	fIPARmvStationFromMap = (pfnIPARmvStationFromMap)GetProcAddress(hDllIPAnalyzer, "IPARmvStationFromMap");
	if(NULL == fIPARmvStationFromMap)
	{
		wsprintf(szSsmErrMsg, "Init error: IPARmvStationFromMap() not found! DLL=%s!", szDllFile);
		return FALSE;
	}

	fIPRSendSession = (pfnIPRSendSession)GetProcAddress(hDllIPAnalyzer, "IPRSendSession");
	if(NULL == fIPRSendSession)
	{
		wsprintf(szSsmErrMsg, "Init error: IPRSendSession() not found! DLL=%s!", szDllFile);
		return FALSE;
	}

	fIPAStopSendSession = (pfnIPAStopSendSession)GetProcAddress(hDllIPAnalyzer, "IPAStopSendSession");
	if(NULL == fIPAStopSendSession)
	{
		wsprintf(szSsmErrMsg, "Init error: IPAStopSendSession() not found! DLL=%s!", szDllFile);
		return FALSE;
	}

	fIPAGetProtocol = (pfnIPAGetProtocol)GetProcAddress(hDllIPAnalyzer, "IPAGetProtocol");
	if(NULL == fIPAGetProtocol)
	{
		wsprintf(szSsmErrMsg, "Init error: IPAGetProtocol() not found! DLL=%s!", szDllFile);
		return FALSE;
	}

	fIPAGetLastErrMsg = (pfnIPAGetLastErrMsg)GetProcAddress(hDllIPAnalyzer,"IPAGetLastErrMsg");
	if (NULL == fIPAGetLastErrMsg)
	{
		wsprintf(szSsmErrMsg, "Init error: IPAGetLastErrMsg() not found! DLL=%s!", szDllFile);
		return FALSE;
	}
	fIPAChkForward = (pfnIPAChkForward)GetProcAddress(hDllIPAnalyzer,"IPAChkForawrd");
	if (NULL == fIPAChkForward)
	{
		wsprintf(szSsmErrMsg, "Init error: fIPAChkForward() not found! DLL=%s!", szDllFile);
		return FALSE;
	}

	fIPAGetMonitorType = (pfnIPAGetMonitorType)GetProcAddress(hDllIPAnalyzer, "IPAGetMonitorType");
	if(NULL == fIPASetMonitorType)
	{
		wsprintf(szSsmErrMsg, "Init error: IPAGetMonitorType() not found! DLL=%s!", szDllFile);
		return FALSE;
	}

	fIPAGetPTWithSessionID = (pfnIPAGetPTWithSessionID)GetProcAddress(hDllIPAnalyzer, "IPAGetPTWithSessionID");
	if(NULL == fIPAGetPTWithSessionID)
	{
		wsprintf(szSsmErrMsg, "Init error: IPAGetPTWithSessionID() not found! DLL=%s!", szDllFile);
		return FALSE;
	}
	fIPAAddStationToMapEx = (pfnIPAAddStationToMapEx)GetProcAddress(hDllIPAnalyzer,"IPAAddStationToMapEx");
	if(NULL == fIPAAddStationToMapEx)
	{
		wsprintf(szSsmErrMsg, "Init error: IPAAddStationToMapEx() not found! DLL=%s!", szDllFile);
		return FALSE;
	}
	fIPAGetStationInfoEx = (pfnIPAGetStationInfoEx)GetProcAddress(hDllIPAnalyzer,"IPAGetStationInfoEx");
	if(NULL == fIPAGetStationInfoEx)
	{
		wsprintf(szSsmErrMsg, "Init error: IPAGetStationInfoEx() not found! DLL=%s!", szDllFile);
		return FALSE;
	}
	
	fIPAGetCallInfo = (pfnIPAGetCallInfo)GetProcAddress(hDllIPAnalyzer,"IPAGetCallInfo");
	if(NULL == fIPAGetCallInfo)
	{
		wsprintf(szSsmErrMsg, "Init error: IPAGetCallInfo() not found! DLL=%s!", szDllFile);
		return FALSE;
	}

	return TRUE;
}

int IPAnalyzer_CallBack(pIPA_CBINFO pCBInfo)
{
	int i;
	BOOL bFlag = FALSE;
	PCH_INFO pCh;
	SSM_SIMPLEEVENT SsmEvent;
	IPR_DEVENT* pIPRDEvent;
	pIPR_SessionInfo pSInfo;

	memset(&SsmEvent, 0, sizeof(SSM_SIMPLEEVENT));
	pIPRDEvent = &pCBInfo->IPRDEvent;
	if(pIPRDEvent->dwEventCode != 0)
	{
		if(pIPRDEvent->dwEventCode == E_RCV_IPR_MEDIA_SESSION_STARTED
			|| pIPRDEvent->dwEventCode == E_RCV_IPR_MEDIA_SESSION_STOPED
			|| pIPRDEvent->dwEventCode == E_RCV_IPR_MEDIA_SESSION_STARTED_TOO
			|| pIPRDEvent->dwEventCode == E_RCV_IPR_MEDIA_SESSION_FOWARDING
			|| pIPRDEvent->dwEventCode == E_RCV_IPR_MEDIA_SESSION_FOWARD_STOPED)
		{
			if(pIPRDEvent->dwEventCode == E_RCV_IPR_MEDIA_SESSION_STARTED)
			{
				pSInfo = (pIPR_SessionInfo)pIPRDEvent->pucBuffer;

				SsmEvent.nReference = -1;
				for(i = 0; i < Board[nIPA_BoardId].nMaxBoardCh; i++)
				{
					pCh = &Board[nIPA_BoardId].pCh[i];
					if(pCh->IPR_Info.bChBinding == FALSE)
					{
						pCh->IPR_Info.dwSessionId = pSInfo->dwSessionId;
						pCh->IPR_Info.bChBinding = TRUE;
						ChannelToNextStep(pCh, S_IPR_USING);
						SsmEvent.nReference = pCh->nAppCh;
						SsmEvent.dwParam = pSInfo->dwSessionId;
						break;
					}
				}
			}
			else if(pIPRDEvent->dwEventCode == E_RCV_IPR_MEDIA_SESSION_STARTED_TOO)
			{
				pSInfo = (pIPR_SessionInfo)pIPRDEvent->pucBuffer;

				SsmEvent.nReference = -1;
				for(i = 0; i < Board[nIPA_BoardId].nMaxBoardCh; i++)
				{
					pCh = &Board[nIPA_BoardId].pCh[i];
					//起码要处于绑定状态
					if(pCh->IPR_Info.bChBinding && pCh->IPR_Info.dwSessionId == pSInfo->dwSessionId)
					{
						SsmEvent.nReference = pCh->nAppCh;
						SsmEvent.dwParam = pSInfo->dwSessionId;
						bFlag = TRUE;
						break;
					}
				}
			}
			else if(pIPRDEvent->dwEventCode == E_RCV_IPR_MEDIA_SESSION_STOPED)
			{
				pSInfo = (pIPR_SessionInfo)pIPRDEvent->pucBuffer;
				for(i = 0; i < Board[nIPA_BoardId].nMaxBoardCh; i++)
				{
					pCh = &Board[nIPA_BoardId].pCh[i];
					if(pCh->IPR_Info.bChBinding && pCh->IPR_Info.dwSessionId == pSInfo->dwSessionId)
					{	
						SsmEvent.nReference = pCh->nAppCh;
						SsmEvent.dwParam = pSInfo->dwSessionId;
						pCh->IPR_Info.bChBinding = FALSE;
//						pCh->IPR_Info.dwSessionId = 0;
						ChannelToNextStep(pCh, S_CALL_STANDBY);
						break;
					}
				}
				if(i == Board[nIPA_BoardId].nMaxBoardCh)
				{
					SsmEvent.nReference = -1;
				}
			}
			else if(pIPRDEvent->dwEventCode == E_RCV_IPR_MEDIA_SESSION_FOWARDING
				|| pIPRDEvent->dwEventCode == E_RCV_IPR_MEDIA_SESSION_FOWARD_STOPED)
			{
				SsmEvent.nReference = -1;
				for(i = 0; i < Board[nIPA_BoardId].nMaxBoardCh; i++)
				{
					pCh = &Board[nIPA_BoardId].pCh[i];
					//起码要处于绑定状态
					if(pCh->IPR_Info.bChBinding && pCh->IPR_Info.dwSessionId == pCBInfo->dwSessionId)
					{
						SsmEvent.nReference = pCh->nAppCh;
						SsmEvent.dwParam = pCBInfo->dwSessionId;
						bFlag = TRUE;
						break;
					}
				}
			}

			SsmEvent.wEventCode = pIPRDEvent->dwEventCode;
			SsmEvent.dwXtraInfo = pIPRDEvent->dwXtraInfo;
			SsmEvent.dwDataLength = pIPRDEvent->dwDataLength;
			EnterCriticalSection(&csEventFilterLock);
			EventFilterA(&SsmEvent, pIPRDEvent->pucBuffer);
			LeaveCriticalSection(&csEventFilterLock);
			pSInfo = (pIPR_SessionInfo)pIPRDEvent->pucBuffer;
		}
		else
		{
			SsmEvent.wEventCode = E_RCV_IPR_DChannel;
			SsmEvent.dwParam = pIPRDEvent->dwEventCode;
			SsmEvent.dwSubReason = pIPRDEvent->dwSubReason;
			SsmEvent.dwXtraInfo = pIPRDEvent->dwXtraInfo;
			SsmEvent.dwDataLength = pIPRDEvent->dwDataLength;
			EnterCriticalSection(&csEventFilterLock);
			EventFilterA(&SsmEvent, pIPRDEvent->pucBuffer);
			LeaveCriticalSection(&csEventFilterLock);
			if(pIPRDEvent->dwEventCode == DST_CISCO_SCCP_CALL_INFO)
			{
				PIPR_CISCO_SCCP_CALL_INFO pSCCP = (PIPR_CISCO_SCCP_CALL_INFO)pIPRDEvent->pucBuffer;
			}
		}
	}

	memset(&SsmEvent, 0, sizeof(SSM_SIMPLEEVENT));
	if(pCBInfo->nEventId != 0)
	{
		if(pCBInfo->nEventId == E_RCV_IPR_AUTH_OVERFLOW)
		{
			SsmEvent.wEventCode = E_RCV_IPR_AUTH_OVERFLOW;
			SsmEvent.nReference = pCBInfo->nCallRef;
			SsmEvent.dwParam = pCBInfo->IPRDEvent.dwXtraInfo;
		}
		else if(pCBInfo->nEventId == E_RCV_IPR_STATION_ADDED)
		{
			SsmEvent.wEventCode = E_RCV_IPR_STATION_ADDED;
//			SsmEvent.dwParam = pCBInfo->nStationId;
			SsmEvent.dwXtraInfo = (pCBInfo->nPtlType << 16) | pCBInfo->nStationId;
		}
		else if(pCBInfo->nEventId == E_RCV_IPR_STATION_REMOVED)
		{
			SsmEvent.wEventCode = E_RCV_IPR_STATION_REMOVED;
//			SsmEvent.dwParam = pCBInfo->nStationId;
			SsmEvent.dwXtraInfo = (pCBInfo->nPtlType << 16) | pCBInfo->nStationId;
		}
		//此处还有几个事件需要处理
		



		/////////////////////////

		if(SsmEvent.wEventCode != 0)
		{
			EnterCriticalSection(&csEventFilterLock);
			EventFilterA(&SsmEvent, pIPRDEvent->pucBuffer);
			LeaveCriticalSection(&csEventFilterLock);
		}
	}
	
	return 0;
}

//将配置项内的协议ID转换成实际ID
int TransPtl(int nCfgId)
{
	//UDP
	if(nCfgId == 0)
		return IP_UDP;

	//TCP
	return IP_TCP;
}
//加载IPAnalyzer
BOOL StartIPAnalyzerHandler(LPSTR lpFile)
{
	int i, nBId;
	PCH_INFO pCh;
	char lpSubKey[32];
	LPSTR lpMainKey;	
	int nPortNO;
	IPR_MONITOR_CFGS IPParams;
	char szIPAddr[32];

//先检查事件类型对不对
	if(nEventInterfaceType == EVENTINTERFACETYPE_SIMPLE)
	{
		sprintf(szSsmErrMsg,"there is SynIPAnalyzer,it is better to set the configuration item \"EventInterfaceType\" = 1");
	}

	if(!LoadDllIPAnalyzer())
	{
		return FALSE;
	}

	if(fIPAStart(&g_IPRAInfo, IPAnalyzer_CallBack, TRUE) == -1)
	{
//		wsprintf(szSsmErrMsg, "Start IPAnalyzer failed !");
		fIPAGetLastErrMsg(szSsmErrMsg);
		FreeLibrary(hDllIPAnalyzer);
		return FALSE;
	}

	for (nBId = 0; nBId < Cfg.nTotalBoards; nBId++)
	{
		if (Board[nBId].nState != BS_USABLE) continue;

		if(Cfg.nBoardModel[nBId] == SSM_IPR_A_SOFT)
			break;
	}

	for(i = 0; i < Board[nBId].nMaxBoardCh; i++)
	{
		pCh = &Board[nBId].pCh[i];
		ChannelToNextStep(pCh, S_CALL_STANDBY);
	}
	nIPA_BoardId = nBId;

	//获取每个交换机的监控配置
	//CISCO SKINNY
	memset(&IPParams,0,sizeof(IPParams.CISCO));
	lpMainKey = "IPRSCCP";
	strcpy(lpSubKey,"MonitorPort");
	IPParams.CISCO.SCCP.Port = GetPrivateProfileInt(lpMainKey, lpSubKey, 0, lpFile);
	strcpy(lpSubKey,"MonitorPortType");
	IPParams.CISCO.SCCP.Protocol = TransPtl(GetPrivateProfileInt(lpMainKey, lpSubKey, 1, lpFile));
	if(IPParams.CISCO.SCCP.Port > 0)
	{
		if(fIPAAddProtocol(PTL_CISCO_SKINNY, &IPParams, sizeof(IPParams.CISCO)) == -1)
		{
//			wsprintf(szSsmErrMsg, "AddProtocol SCCP failed !");
			fIPAGetLastErrMsg(szSsmErrMsg);
			StopIPAnalyzerHandler();
			return FALSE;
	  	}
	}

	//SIP
	memset(&IPParams,0,sizeof(IPParams.SIP));
	lpMainKey = "IPRSIP";
	strcpy(lpSubKey,"MonitorPortNo");
	nPortNO = GetPrivateProfileInt(lpMainKey, lpSubKey, 0, lpFile);
	for(i = 0; i < nPortNO; i++)
	{
		if(i == 0)
		{
			strcpy(lpSubKey,"MonitorPort[0]");
			IPParams.SIP.Transport.Port = GetPrivateProfileInt(lpMainKey, lpSubKey, 5060, lpFile);
			strcpy(lpSubKey,"MonitorPortType[0]");
			IPParams.SIP.Transport.Protocol = TransPtl(GetPrivateProfileInt(lpMainKey, lpSubKey, 0, lpFile));
		}
		else
		{
			sprintf(lpSubKey,"MonitorPort[%d]",i);
			IPParams.SIP.Transport_Additional[i - 1].Port = GetPrivateProfileInt(lpMainKey, lpSubKey, 5060, lpFile);
			sprintf(lpSubKey,"MonitorPortType[%d]",i);
			IPParams.SIP.Transport_Additional[i - 1].Protocol = TransPtl(GetPrivateProfileInt(lpMainKey, lpSubKey, 0, lpFile));
			IPParams.SIP.TransportAdditionalCount++;
		}
	}
	if(IPParams.SIP.Transport.Port > 0)
	{
		strcpy(lpSubKey,"ProxyIPAddress");
		GetPrivateProfileString(lpMainKey, lpSubKey,"0.0.0.0",szIPAddr,sizeof(szIPAddr),lpFile);
		if(CheckIPForm(szIPAddr) == FALSE)
		{
			wsprintf(szSsmErrMsg, "ProxyIPAddress may be not Correct=%s!", szIPAddr);
			StopIPAnalyzerHandler();
			return FALSE;
		}
		IPParams.SIP.ProxyIPAddress = inet_addr(szIPAddr);

		strcpy(lpSubKey,"NonStationAddressNo");
		nPortNO = GetPrivateProfileInt(lpMainKey, lpSubKey, 0, lpFile);
		for(i = 0; i < nPortNO; i++)
		{
			sprintf(lpSubKey,"NonStationAddress[%d]",i);
			GetPrivateProfileString(lpMainKey, lpSubKey,"0.0.0.0",szIPAddr,sizeof(szIPAddr),lpFile);
			if(CheckIPForm(szIPAddr) == FALSE)
			{
				wsprintf(szSsmErrMsg, "NonStationAddress[%d] may be not Correct = %s!",i,szIPAddr);
				StopIPAnalyzerHandler();
				return FALSE;
			}
			IPParams.SIP.NonStationList[i] = inet_addr(szIPAddr);
			IPParams.SIP.NonStationListCount++;
		}

		if(fIPAAddProtocol(PTL_SIP, &IPParams, sizeof(IPParams.SIP)) == -1)
		{
//			wsprintf(szSsmErrMsg, "AddProtocol SIP failed !");
			fIPAGetLastErrMsg(szSsmErrMsg);
			StopIPAnalyzerHandler();
			return FALSE;
		}
	}

	//Avaya H323
	memset(&IPParams,0,sizeof(IPParams.Avaya_H323));
	lpMainKey = "IPRAvayaH323";
	strcpy(lpSubKey,"H225CSPortNO");
	nPortNO = GetPrivateProfileInt(lpMainKey, lpSubKey, 0, lpFile);
	for(i = 0; i < nPortNO; i++)
	{
		if(i == 0)
		{
			strcpy(lpSubKey,"H225CSPort[0]");
			IPParams.Avaya_H323.H225CS.Port= GetPrivateProfileInt(lpMainKey, lpSubKey, 1720, lpFile);
			strcpy(lpSubKey,"H225CSPortType[0]");
			IPParams.Avaya_H323.H225CS.Protocol = TransPtl(GetPrivateProfileInt(lpMainKey, lpSubKey, 0, lpFile));
		}
		else
		{
			sprintf(lpSubKey,"H225CSPort[%d]",i);
			IPParams.Avaya_H323.H225CS_Additional[i - 1].Port = GetPrivateProfileInt(lpMainKey, lpSubKey, 1720, lpFile);
			sprintf(lpSubKey,"H225CSPortType[%d]",i);
			IPParams.Avaya_H323.H225CS_Additional[i - 1].Protocol = TransPtl(GetPrivateProfileInt(lpMainKey, lpSubKey, 0, lpFile));
			IPParams.Avaya_H323.H225CSAdditionalCount++;
		}
	}
	strcpy(lpSubKey,"H225RASPortNO");
	nPortNO = GetPrivateProfileInt(lpMainKey, lpSubKey, 0, lpFile);
	for(i = 0; i < nPortNO; i++)
	{
		if(i == 0)
		{
			strcpy(lpSubKey,"H225RASPort[0]");
			IPParams.Avaya_H323.H225RAS.Port= GetPrivateProfileInt(lpMainKey, lpSubKey, 1719, lpFile);
			strcpy(lpSubKey,"H225RASPortType[0]");
			IPParams.Avaya_H323.H225RAS.Protocol = TransPtl(GetPrivateProfileInt(lpMainKey, lpSubKey, 0, lpFile));
		}
		else
		{
			sprintf(lpSubKey,"H225RASPort[%d]",i);
			IPParams.Avaya_H323.H225RAS_Additional[i - 1].Port = GetPrivateProfileInt(lpMainKey, lpSubKey, 1719, lpFile);
			sprintf(lpSubKey,"H225RASPortType[%d]",i);
			IPParams.Avaya_H323.H225RAS_Additional[i - 1].Protocol = TransPtl(GetPrivateProfileInt(lpMainKey, lpSubKey, 0, lpFile));
			IPParams.Avaya_H323.H225RASAdditionalCount++;
		}
	}
	strcpy(lpSubKey,"NAT");
	IPParams.Avaya_H323.bNAT = GetPrivateProfileInt(lpMainKey, lpSubKey, 0, lpFile);	
	if(IPParams.Avaya_H323.H225CS.Port > 0)
	{
		strcpy(lpSubKey,"NonStationAddressNo");
		nPortNO = GetPrivateProfileInt(lpMainKey, lpSubKey, 0, lpFile);
		for(i = 0; i < nPortNO; i++)
		{
			sprintf(lpSubKey,"NonStationAddress[%d]",i);
			GetPrivateProfileString(lpMainKey, lpSubKey,"0.0.0.0",szIPAddr,sizeof(szIPAddr),lpFile);
			if(CheckIPForm(szIPAddr) == FALSE)
			{
				wsprintf(szSsmErrMsg, "NonStationAddress[%d] may be not Correct = %s!",i,szIPAddr);
				StopIPAnalyzerHandler();
				return FALSE;
			}
			IPParams.Avaya_H323.NonStationList[i] = inet_addr(szIPAddr);
			IPParams.Avaya_H323.NonStationListCount++;
		}
		
		if(fIPAAddProtocol(PTL_AVAYA_H323, &IPParams, sizeof(IPParams.Avaya_H323)) == -1)
		{
			//			wsprintf(szSsmErrMsg, "AddProtocol SIP failed !");
			fIPAGetLastErrMsg(szSsmErrMsg);
			StopIPAnalyzerHandler();
			return FALSE;
		}
	}

	//Shortel MGCP
	memset(&IPParams,0,sizeof(IPParams.Shortel_MGCP));
	lpMainKey = "IPRShortelMGCP";
	strcpy(lpSubKey,"CallAgentPort");
	IPParams.Shortel_MGCP.Gateway.Port = GetPrivateProfileInt(lpMainKey, lpSubKey, 0, lpFile);
	strcpy(lpSubKey,"CallAgentPortType");
	IPParams.Shortel_MGCP.Gateway.Protocol = TransPtl(GetPrivateProfileInt(lpMainKey, lpSubKey, 1, lpFile));
	strcpy(lpSubKey,"GatewayPort");
	IPParams.Shortel_MGCP.Gateway.Port = GetPrivateProfileInt(lpMainKey, lpSubKey, 0, lpFile);
	strcpy(lpSubKey,"GatewayPortType");
	IPParams.Shortel_MGCP.Gateway.Protocol = TransPtl(GetPrivateProfileInt(lpMainKey, lpSubKey, 1, lpFile));
	if(IPParams.Shortel_MGCP.Gateway.Port > 0)
	{
		if(fIPAAddProtocol(PTL_SHORTEL_MGCP, &IPParams, sizeof(IPParams.Shortel_MGCP)) == -1)
		{
			fIPAGetLastErrMsg(szSsmErrMsg);
			StopIPAnalyzerHandler();
			return FALSE;
		}
	}

	//H323
	memset(&IPParams,0,sizeof(IPParams.H323));
	lpMainKey = "IPRH323";
	strcpy(lpSubKey,"H225CSPortNO");
	nPortNO = GetPrivateProfileInt(lpMainKey, lpSubKey, 0, lpFile);
	for(i = 0; i < nPortNO; i++)
	{
		if(i == 0)
		{
			strcpy(lpSubKey,"H225CSPort[0]");
			IPParams.H323.H225CS.Port= GetPrivateProfileInt(lpMainKey, lpSubKey, 1720, lpFile);
			strcpy(lpSubKey,"H225CSPortType[0]");
			IPParams.H323.H225CS.Protocol = TransPtl(GetPrivateProfileInt(lpMainKey, lpSubKey, 0, lpFile));
		}
		else
		{
			sprintf(lpSubKey,"H225CSPort[%d]",i);
			IPParams.H323.H225CS_Additional[i - 1].Port = GetPrivateProfileInt(lpMainKey, lpSubKey, 1720, lpFile);
			sprintf(lpSubKey,"H225CSPortType[%d]",i);
			IPParams.H323.H225CS_Additional[i - 1].Protocol = TransPtl(GetPrivateProfileInt(lpMainKey, lpSubKey, 0, lpFile));
			IPParams.H323.H225CSAdditionalCount++;
		}
	}
	if(IPParams.H323.H225CS.Port > 0)
	{
		strcpy(lpSubKey,"NonStationAddressNo");
		nPortNO = GetPrivateProfileInt(lpMainKey, lpSubKey, 0, lpFile);
		for(i = 0; i < nPortNO; i++)
		{
			sprintf(lpSubKey,"NonStationAddress[%d]",i);
			GetPrivateProfileString(lpMainKey, lpSubKey,"0.0.0.0",szIPAddr,sizeof(szIPAddr),lpFile);
			if(CheckIPForm(szIPAddr) == FALSE)
			{
				wsprintf(szSsmErrMsg, "NonStationAddress[%d] may be not Correct = %s!",i,szIPAddr);
				StopIPAnalyzerHandler();
				return FALSE;
			}
			IPParams.H323.NonStationList[i] = inet_addr(szIPAddr);
			IPParams.H323.NonStationListCount++;
		}
		
		if(fIPAAddProtocol(PTL_H323, &IPParams, sizeof(IPParams.H323)) == -1)
		{
			fIPAGetLastErrMsg(szSsmErrMsg);
			StopIPAnalyzerHandler();
			return FALSE;
		}
	}

	//Panasonic MGCP
	memset(&IPParams,0,sizeof(IPParams.Panasonic_MGCP));
	lpMainKey = "IPRPanasonicMGCP";
	strcpy(lpSubKey,"CallAgentPort");
	IPParams.Panasonic_MGCP.Gateway.Port = GetPrivateProfileInt(lpMainKey, lpSubKey, 0, lpFile);
	strcpy(lpSubKey,"CallAgentPortType");
	IPParams.Panasonic_MGCP.Gateway.Protocol = TransPtl(GetPrivateProfileInt(lpMainKey, lpSubKey, 1, lpFile));
	strcpy(lpSubKey,"GatewayPort");
	IPParams.Panasonic_MGCP.Gateway.Port = GetPrivateProfileInt(lpMainKey, lpSubKey, 0, lpFile);
	strcpy(lpSubKey,"GatewayPortType");
	IPParams.Panasonic_MGCP.Gateway.Protocol = TransPtl(GetPrivateProfileInt(lpMainKey, lpSubKey, 1, lpFile));
	if(IPParams.Panasonic_MGCP.Gateway.Port > 0)
	{
		if(fIPAAddProtocol(PTL_PANASONIC_MGCP, &IPParams, sizeof(IPParams.Panasonic_MGCP)) == -1)
		{
			fIPAGetLastErrMsg(szSsmErrMsg);
			return FALSE;
		}
	}

	//Toshiba MEGACO
	memset(&IPParams,0,sizeof(IPParams.Toshiba_MEGACO));
	lpMainKey = "IPRToshibaMEGACO";
	strcpy(lpSubKey,"MonitorPort");
	IPParams.Toshiba_MEGACO.Megaco_H248.Port = GetPrivateProfileInt(lpMainKey, lpSubKey, 0, lpFile);
	strcpy(lpSubKey,"MonitorPortType");
	IPParams.Toshiba_MEGACO.Megaco_H248.Protocol = TransPtl(GetPrivateProfileInt(lpMainKey, lpSubKey, 1, lpFile));
	if(IPParams.Toshiba_MEGACO.Megaco_H248.Port > 0)
	{
		if(fIPAAddProtocol(PTL_TOSHIBA_MEGACO, &IPParams, sizeof(IPParams.Toshiba_MEGACO)) == -1)
		{
			fIPAGetLastErrMsg(szSsmErrMsg);
			return FALSE;
		}
	}

	//其他
	//...
	
	return TRUE;
}
void IPAAuthManager(int nHasKey)
{
	SSM_SIMPLEEVENT SsmEvent;
	
	g_IPRAInfo.bHasKey = nHasKey;
	
	if(nHasKey)
	{
		SsmEvent.wEventCode = E_RCV_IPA_DONGLE_ADDED;
		SsmEvent.dwParam = 0;
		SsmEvent.dwSubReason = 0;
		SsmEvent.dwXtraInfo = 0;
		SsmEvent.dwDataLength = 0;
		EnterCriticalSection(&csEventFilterLock);
		EventFilterA(&SsmEvent, NULL);
		LeaveCriticalSection(&csEventFilterLock);
	}
	else
	{
		SsmEvent.wEventCode = E_RCV_IPA_DONGLE_REMOVED;
		SsmEvent.dwParam = 0;
		SsmEvent.dwSubReason = 0;
		SsmEvent.dwXtraInfo = 0;
		SsmEvent.dwDataLength = 0;
		EnterCriticalSection(&csEventFilterLock);
		EventFilterA(&SsmEvent, NULL);
		LeaveCriticalSection(&csEventFilterLock);		
	}
}
//停止IPAnalyzer
void StopIPAnalyzerHandler()
{//return ;
	if(hDllIPAnalyzer)
	{
		fIPAClose();
		FreeLibrary(hDllIPAnalyzer);
		hDllIPAnalyzer = NULL;
	}
	
	return;
}

//检测IP地址是否符合规范
BOOL CheckIPForm(const LPSTR lpIPaddr)
{
	struct in_addr addr;
	struct in6_addr addr6;
	int ret;
	int len = 0;

	len = strlen(lpIPaddr);
	if (len > 44 || len <= 0)
	{
		return FALSE;
	}

	ret = inet_pton(AF_INET, lpIPaddr, &addr);
	if (ret > 0)
	{
		//printf("--------------CheckIPForm %s is ipv4 addr\n", lpIPaddr);
		return TRUE;
	}
	else
	{
		ret = inet_pton(AF_INET6, lpIPaddr, &addr6);
		if (ret > 0 ) 
		{
			//printf("----------------CheckIPForm %s is ipv6 addr\n", lpIPaddr);
			return TRUE;
		}
		//printf("-----------------CheckIPForm %s is err addr\n", lpIPaddr);
		return FALSE;
	}
}

BOOL CheckMACForm(const LPSTR lpMACaddr)
{
	int i = 0,j = 0;
	if(strlen(lpMACaddr) != 17) return FALSE;
	while(j < 17)
	{
		if(i == 2 && lpMACaddr[j] != ':') return FALSE;
		if( i != 2)
		{
			if(lpMACaddr[j] >= '0' && lpMACaddr[j] <= '9'
				|| lpMACaddr[j] >= 'a' && lpMACaddr[j] <= 'f'
				|| lpMACaddr[j] >= 'A' && lpMACaddr[j] <= 'F'
				)
			{
			}
			else return FALSE;
		}

		i++;
		j++;
		if(i > 2) i = 0;
	}

	return TRUE;
}
BOOL LoadIPRAConfig(LPSTR lpFile)
{
	int i;
	LPSTR lpSec;
	struct sockaddr_in sin;
	SOCKET fd;
	char boardid_x[20];
	char szKey[50];
	char seps[]=".";
	char* token=NULL;
	char temp[32]={0};
	int nDotNum=0;
	int a=0,b=0,c=0,d=0;
	for(i=0; i<Cfg.nTotalBoards; i++)
	{
		if (Board[i].nState != BS_USABLE) continue;

		if(Cfg.nBoardModel[i] == SSM_IPR_A_SOFT)
			break;
	}
	wsprintf(boardid_x, "boardid=%d", i);
	lpSec = boardid_x;
	strcpy(szKey, "MonitorNIC");
	//暂时直接赋值本机网卡名称，便于调试
	//GetPrivateProfileString(lpSec, szKey, "\\Device\\NPF_{6AD1541B-5401-4520-A9ED-2CA9D967ED20}", g_IPRAInfo.szMonitorNIC, 100, lpFile);
#ifdef WIN32
	GetPrivateProfileString(lpSec, szKey, "\\Device\\NPF_{0BDE168F-48EB-4805-A711-64439F258CF1}", g_IPRAInfo.szMonitorNIC, 100, lpFile);
#else
	GetPrivateProfileString(lpSec, szKey, "eth0", g_IPRAInfo.szMonitorNIC, 100, lpFile);
#endif

	 //获取本地IP
	strcpy(szKey,"ForwardIP");
	GetPrivateProfileString(lpSec,szKey,"127.0.0.1",g_IPRAInfo.szForwardIP,sizeof(g_IPRAInfo.szForwardIP),lpFile);
	
	if(CheckIPForm(g_IPRAInfo.szForwardIP) == FALSE)
	{
		wsprintf(szSsmErrMsg, "ForwardIP may be not Correct=%s!", g_IPRAInfo.szForwardIP);
		return FALSE;
	}

	strcpy(szKey,"ForwardPort");
	g_IPRAInfo.nForwardPort = GetPrivateProfileInt(lpSec, szKey, 20000, lpFile);

	if (g_IPRAInfo.nForwardPort <= 0)
	{
		wsprintf(szSsmErrMsg, "Forward Port may cause unexpected error=%d!", g_IPRAInfo.nForwardPort);
		return FALSE;
	}

	memset(&sin, 0, sizeof(sin));
    sin.sin_family = AF_INET;
	sin.sin_addr.s_addr = inet_addr(g_IPRAInfo.szForwardIP);
    sin.sin_port = htons(g_IPRAInfo.nForwardPort);
	fd = socket(sin.sin_family, SOCK_STREAM, 0);
	if (fd == -1)
	{
		wsprintf(szSsmErrMsg, "Initilize forwarding failed! ip = %s, port = %d", g_IPRAInfo.szForwardIP, g_IPRAInfo.nForwardPort);
		return FALSE;
	}

	if(bind(fd, (struct sockaddr *)&sin, sizeof (sin)) != 0)
	{
		wsprintf(szSsmErrMsg, "Initilize forwarding failed! ip = %s, port = %d", g_IPRAInfo.szForwardIP, g_IPRAInfo.nForwardPort);
		return FALSE;
	}

	struct linger soLinger;
	soLinger.l_onoff = 1;
	soLinger.l_linger = 0;
	setsockopt(fd,   SOL_SOCKET, SO_LINGER,   (const char *) &soLinger,   sizeof(soLinger));
	closesocket(fd);

	//RTP超时时间
	 strcpy(szKey,"RTPTimeOut");
	 g_IPRAInfo.dwRTPTimeOut = GetPrivateProfileInt(lpSec, szKey, 15, lpFile);

	 //日志等级
	 strcpy(szKey,"IPALogLevel");
	 g_IPRAInfo.ucLogLevel = GetPrivateProfileInt(lpSec, szKey, 0, lpFile);
	 //日志输出方式
	 strcpy(szKey,"IPALogType");
	 g_IPRAInfo.ucLogType = GetPrivateProfileInt(lpSec, szKey, 2, lpFile);

	 //是否需要抓取IP包
	 strcpy(szKey,"DumpIPData");
	 g_IPRAInfo.ucDumpIPData = GetPrivateProfileInt(lpSec, szKey, 0, lpFile);

	strcpy(szKey,"MonitorType");
	g_IPRAInfo.nMonitorType = GetPrivateProfileInt(lpSec,szKey,0,lpFile);

	g_IPRAInfo.dwAuthNO = HwGetAuthChNum(i);
	g_IPRAInfo.wSessionHead = (WORD)(inet_addr(g_IPRAInfo.szForwardIP) & 0x0000FFFF);
	g_IPRAInfo.bHasKey = FALSE;
	
	return TRUE;
}

//*************************************************************************
//增加需要监控的协议
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//*************************************************************************
int WINAPI SsmIPRAddProtocol(int nBId, int nPtlId, PIPR_MONITOR_CFGS pParams, DWORD dwLen)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRAddProtocol(%d,0x%x,%d): ", nPtlId, pParams, dwLen);
		*DbgApiCh=-1;
    }
	
#endif

	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	/* +++ end +++ */
	if((nBId<0) || nBId>=Cfg.nTotalBoards ||Board[nBId].nType != SSM_IPR_A_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Board(%d) is not IPRAnalyzer Card!", nBId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	if(!g_IPRAInfo.bHasKey || HwGetAuthChNum(nBId) != g_IPRAInfo.dwAuthNO)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPAnalyzer card can't detected usb key!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	if(HwGetAuthExpired(nBId) == TRUE)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "SynIPAnalyzer card USB key authorization expired!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	if(nPtlId < 0 || nPtlId >= PTL_MAX)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Protocol not supported! nPtlId = %d", nPtlId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}

	if(fIPAAddProtocol(nPtlId, pParams, dwLen) == -1)
	{
		//此处需要增加获取错误信息
		fIPAGetLastErrMsg(szSsmErrMsg);
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        APIDEBUG_RETURN_OK
    }
#endif

	return 0;
}

//*************************************************************************
//删除对指定协议的支持
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//*************************************************************************
int WINAPI SsmIPRRmvProtocol(int nBId, int nPtlId)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRRmvProtocol(%d): ", nPtlId);
		*DbgApiCh=-1;
    }
	
#endif

	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	/* +++ end +++ */
	if((nBId<0) || nBId>=Cfg.nTotalBoards ||Board[nBId].nType != SSM_IPR_A_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Board(%d) is not IPRAnalyzer Card!", nBId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	if(!g_IPRAInfo.bHasKey || HwGetAuthChNum(nBId) != g_IPRAInfo.dwAuthNO)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPAnalyzer card can't detected usb key!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	if(HwGetAuthExpired(nBId) == TRUE)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "SynIPAnalyzer card USB key authorization expired!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	if(nPtlId < 0 || nPtlId >= PTL_MAX)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Protocol not supported! nPtlId = %d", nPtlId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}

	if(fIPARmvProtocol(nPtlId) == -1)
	{
		//此处需要增加获取错误信息
		fIPAGetLastErrMsg(szSsmErrMsg);
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        APIDEBUG_RETURN_OK
    }
#endif

	return 0;
}

//*************************************************************************
//获取Station的数量
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//*************************************************************************
int WINAPI SsmIPRGetStationCount(int nBId)
{
	int nStationCount;

#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRGetStationCount(%d): ", nBId);
		*DbgApiCh=-1;
    }
	
#endif
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	/* +++ end +++ */
	if((nBId<0) || nBId>=Cfg.nTotalBoards ||Board[nBId].nType != SSM_IPR_A_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Board(%d) is not IPRAnalyzer Card!", nBId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	if(!g_IPRAInfo.bHasKey || HwGetAuthChNum(nBId) != g_IPRAInfo.dwAuthNO)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPAnalyzer card can't detected usb key!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	if(HwGetAuthExpired(nBId) == TRUE)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "SynIPAnalyzer card USB key authorization expired!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	if((nStationCount = fIPAGetStationCount()) == -1)
	{
		//此处需要增加获取错误信息
		fIPAGetLastErrMsg(szSsmErrMsg);
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        APIDEBUG_RETURN_OK
    }
#endif

	return nStationCount;
}

//*************************************************************************
//获取指定数量Station的列表信息
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//*************************************************************************
int WINAPI SsmIPRGetStationList(int nBId, int nStationNum, PSTATION_LIST pStationList)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRGetStationList(%d,%d,0x%x): ", nBId, nStationNum, pStationList);
		*DbgApiCh=-1;
    }
	
#endif
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	/* +++ end +++ */
	if((nBId<0) || nBId>=Cfg.nTotalBoards ||Board[nBId].nType != SSM_IPR_A_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Board(%d) is not IPRAnalyzer Card!", nBId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	if(!g_IPRAInfo.bHasKey || HwGetAuthChNum(nBId) != g_IPRAInfo.dwAuthNO)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPAnalyzer card can't detected usb key!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	if(HwGetAuthExpired(nBId) == TRUE)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "SynIPAnalyzer card USB key authorization expired!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	if(fIPAGetStationList(nStationNum, pStationList) == -1)
	{
		//此处需要增加获取错误信息
		fIPAGetLastErrMsg(szSsmErrMsg);
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        APIDEBUG_RETURN_OK
    }
#endif

	return 0;
}
int WINAPI SsmIPRGetStationInfoEx(int nBId,int nStationId, PStationInfoEx pSInfoEx)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRGetStationInfoEx(%d,%d,0x%x): ", nBId, nStationId, pSInfoEx);
		*DbgApiCh=-1;
	}
	
#endif
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	/* +++ end +++ */
	if((nBId<0) || nBId>=Cfg.nTotalBoards ||Board[nBId].nType != SSM_IPR_A_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Board(%d) is not IPRAnalyzer Card!", nBId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	if(!g_IPRAInfo.bHasKey || HwGetAuthChNum(nBId) != g_IPRAInfo.dwAuthNO)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPAnalyzer card can't detected usb key!");
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	if(HwGetAuthExpired(nBId) == TRUE)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "SynIPAnalyzer card USB key authorization expired!");
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	if(fIPAGetStationInfoEx(nStationId, pSInfoEx) == -1)
	{
		//此处需要增加获取错误信息
		fIPAGetLastErrMsg(szSsmErrMsg);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        APIDEBUG_RETURN_OK
    }
#endif
	
	return 0;
}
//*************************************************************************
//获取指定Station的详细信息
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//*************************************************************************
int WINAPI SsmIPRGetStationInfo(int nBId, int nStationId, int* nPtlId, int* nTransType, int* nPort, LPSTR szIP, LPSTR szMAC)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRGetStationInfo(%d,%d,0x%x,0x%x,0x%x,0x%x,0x%x): ", nBId, nStationId, nPtlId, nTransType, nPort, szIP, szMAC);
		*DbgApiCh=-1;
	}
	
#endif
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	/* +++ end +++ */
	if((nBId<0) || nBId>=Cfg.nTotalBoards ||Board[nBId].nType != SSM_IPR_A_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Board(%d) is not IPRAnalyzer Card!", nBId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	if(!g_IPRAInfo.bHasKey || HwGetAuthChNum(nBId) != g_IPRAInfo.dwAuthNO)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPAnalyzer card can't detected usb key!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	if(HwGetAuthExpired(nBId) == TRUE)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "SynIPAnalyzer card USB key authorization expired!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	if(fIPAGetStationInfo(nStationId, nPtlId, nTransType, nPort, szIP, szMAC) == -1)
	{
		//此处需要增加获取错误信息
		fIPAGetLastErrMsg(szSsmErrMsg);
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        APIDEBUG_RETURN_OK
    }
#endif

	return 0;
}

//*************************************************************************
//启动发送Session
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//*************************************************************************
int WINAPI SsmIPRSendSession(int nChId, LPSTR szPriSlaverAddr, int nPriSlaverPort, LPSTR szSecSlaverAddr, int nSecSlaverPort)
{
	PCH_INFO pCh;
	
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRSendSession(%d,%s,%d,%s,%d): ", nChId, szPriSlaverAddr, nPriSlaverPort, szSecSlaverAddr, nSecSlaverPort);
		*DbgApiCh = nChId;    
	}
	
#endif
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	if (!ValidateAppCh(nChId))
	{
		return -1;
	}
	/* +++ end +++ */
	if(Board[pAppCh[nChId].nBId].nType != SSM_IPR_A_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Ch(%d) is not belong to IPRAnalyzer Card!", nChId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}

	if(!g_IPRAInfo.bHasKey || HwGetAuthChNum(pAppCh[nChId].nBId) != g_IPRAInfo.dwAuthNO)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPAnalyzer card can't detected usb key!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	if(HwGetAuthExpired(pAppCh[nChId].nBId) == TRUE)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "SynIPAnalyzer card USB key authorization expired!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	pCh = &Board[pAppCh[nChId].nBId].pCh[pAppCh[nChId].nBCh];
	if(fIPRSendSession(pCh->IPR_Info.dwSessionId, szPriSlaverAddr, nPriSlaverPort, szSecSlaverAddr, nSecSlaverPort) == -1)
	{
		//此处需要增加获取错误信息
		fIPAGetLastErrMsg(szSsmErrMsg);
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        APIDEBUG_RETURN_OK
    }
#endif

	return 0;
}

//*************************************************************************
//停止发送Session
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//*************************************************************************
int WINAPI SsmIPRStopSendSession(int nChId)
{
	PCH_INFO pCh;

#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRStopSendSession(%d): ", nChId);
		*DbgApiCh = nChId;
    }
	
#endif
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	if (!ValidateAppCh(nChId))
	{
		return -1;
	}
	/* +++ end +++ */
	if(Board[pAppCh[nChId].nBId].nType != SSM_IPR_A_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Ch(%d) is not belong to IPRAnalyzer Card!", nChId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}

	if(!g_IPRAInfo.bHasKey || HwGetAuthChNum(pAppCh[nChId].nBId) != g_IPRAInfo.dwAuthNO)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPAnalyzer card can't detected usb key!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	if(HwGetAuthExpired(pAppCh[nChId].nBId) == TRUE)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "SynIPAnalyzer card USB key authorization expired!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	pCh = &Board[pAppCh[nChId].nBId].pCh[pAppCh[nChId].nBCh];
	if(fIPAStopSendSession(pCh->IPR_Info.dwSessionId) == -1)
	{
		//此处需要增加获取错误信息
		fIPAGetLastErrMsg(szSsmErrMsg);
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
//	pCh->IPR_Info.bChBinding = FALSE;
//	pCh->IPR_Info.dwSessionId = -1;
	
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        APIDEBUG_RETURN_OK
    }
#endif

	return 0;
}
//*************************************************************************
//获取通道号对应的SessionID
//RETURN:
// -1:  error occured or the channel is not IPRA
//  >=0:operation succeeds
//*************************************************************************
int WINAPI SsmIPRGetSessionID(int nChId)
{	
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	if (!ValidateAppCh(nChId))
	{
		return -1;
	}
	/* +++ end +++ */
	if(Board[pAppCh[nChId].nBId].nType != SSM_IPR_A_SOFT)
		return -1;
	PCH_INFO pCh = &Board[pAppCh[nChId].nBId].pCh[pAppCh[nChId].nBCh];
	return pCh->IPR_Info.dwSessionId;
}

//*************************************************************************
//获取SessionID对应的payload
//RETURN:
//-1 SessionInfo中没有相应的SessionID 或板卡中没有IPAnalyzer
// 0 成功
//*************************************************************************
int WINAPI SsmIPRGetPTWithSessionID(int nSession,int* pPT,int* sPT)
{
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	/* +++ end +++ */
	BOOL bIPA = FALSE;
	for (int i=0;i<Cfg.nTotalBoards;++i)
	{
		if (Board[i].nState != BS_USABLE) continue;

		if (Cfg.nBoardModel[i] == SSM_IPR_A_SOFT)
		{
			bIPA = TRUE;
			break;
		}
	}
	if(bIPA)
		return fIPAGetPTWithSessionID(nSession,pPT,sPT);
	return -1;
}

//*************************************************************************
//获取IPAnalyzer的监控类型
//RETURN:
// -1:  error occured
//  0:  全部监控
//  1:  按station监控
//*************************************************************************
int WINAPI SsmIPRGetMonitorType(int nBId)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRGetMonitorType(): ");
		*DbgApiCh=-1;
    }
#endif
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	/* +++ end +++ */
	if((nBId<0) || nBId>=Cfg.nTotalBoards ||Board[nBId].nType != SSM_IPR_A_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Board(%d) is not belong to IPRAnalyzer Card!", nBId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	return fIPAGetMonitorType();
}
//*************************************************************************
//获取Session的详细信息
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//*************************************************************************
int WINAPI SsmIPRGetSessionInfo(int nChId, pIPR_SessionInfo pIPRSessionInfo)
{
	DWORD dwSessionId;

#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRGetSessionInfo(%d,0x%x): ", nChId, pIPRSessionInfo);
		*DbgApiCh = nChId;
    }
	
#endif
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	if (!ValidateAppCh(nChId))
	{
		return -1;
	}
	/* +++ end +++ */
	if(Board[pAppCh[nChId].nBId].nType != SSM_IPR_A_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Ch(%d) is not belong to IPRAnalyzer Card!", nChId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}

	if(!g_IPRAInfo.bHasKey || HwGetAuthChNum(pAppCh[nChId].nBId) != g_IPRAInfo.dwAuthNO)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPAnalyzer card can't detected usb key!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	if(HwGetAuthExpired(pAppCh[nChId].nBId) == TRUE)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "SynIPAnalyzer card USB key authorization expired!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	//这里需要获取Session的ID值
	PCH_INFO pCh = &Board[pAppCh[nChId].nBId].pCh[pAppCh[nChId].nBCh];
	dwSessionId = pCh->IPR_Info.dwSessionId;
	if(fIPAGetSessionInfo(dwSessionId, pIPRSessionInfo) == -1)
	{
		//此处需要增加获取错误信息
		fIPAGetLastErrMsg(szSsmErrMsg);
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        APIDEBUG_RETURN_OK
    }
#endif

	return 0;
}

//*************************************************************************
//设置监控方式
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//*************************************************************************
int WINAPI SsmIPRSetMonitorType(int nBId, int nMType)
{

#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRSetMonitorType(%d,%d): ", nBId, nMType);
		*DbgApiCh=-1;
    }
	
#endif
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	/* +++ end +++ */
	if((nBId<0) || nBId>=Cfg.nTotalBoards ||Board[nBId].nType != SSM_IPR_A_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Borad(%d) is not IPRAnalyzer Card!", nBId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	if(!g_IPRAInfo.bHasKey || HwGetAuthChNum(nBId) != g_IPRAInfo.dwAuthNO)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPAnalyzer card can't detected usb key!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	if(HwGetAuthExpired(nBId) == TRUE)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "SynIPAnalyzer card USB key authorization expired!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	if(fIPASetMonitorType(nMType) == -1)
	{
		//此处需要增加获取错误信息
		fIPAGetLastErrMsg(szSsmErrMsg);
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	g_IPRAInfo.nMonitorType = nMType;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        APIDEBUG_RETURN_OK
    }
#endif

	return 0;
}
int WINAPI SsmIPRAddStationToMapEx(int nBId,int nStationId,LPSTR szAddr,int nPort,LPSTR szName,LPVOID lpReserve)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRAddStationToMapEx(%d,%d,%s,%d,%s,%x): ", nBId, nStationId,
			szAddr,nPort,szName,lpReserve);
		*DbgApiCh=-1;
    }
	
#endif
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	/* +++ end +++ */
	if((nBId<0) || nBId>=Cfg.nTotalBoards ||Board[nBId].nType != SSM_IPR_A_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Board(%d) is not IPRAnalyzer Card!", nBId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	if (nStationId<0)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "the station ID can not be negative!");
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	if(!szName && !szAddr)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "both szAddr and szName can not be NULL simultaneity!");
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	
	if(szAddr && strlen(szAddr))
	{
		if(nPort >=0)
		{//需要检查IP地址的有效性
			if(CheckIPForm(szAddr) == FALSE)
			{
				wErrorCode = C_ERROR_INVALID_PARAMETER;
				wsprintf(szSsmErrMsg, "szAddr may be not Correct=%s!", szAddr);
				APIDEBUG_APPEND_ERRMSG
					return -1;
			}
		}
		else
		{//需要检查MAC地址的有效性
			if(CheckMACForm(szAddr) == FALSE)
			{
				wErrorCode = C_ERROR_INVALID_PARAMETER;
				wsprintf(szSsmErrMsg, "szAddr may be not Correct=%s!", szAddr);
				APIDEBUG_APPEND_ERRMSG
					return -1;
			}
		}
	}
	if(!g_IPRAInfo.bHasKey || HwGetAuthChNum(nBId) != g_IPRAInfo.dwAuthNO)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPAnalyzer card can't detected usb key!");
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	
	if(HwGetAuthExpired(nBId) == TRUE)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "SynIPAnalyzer card USB key authorization expired!");
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	
	if(fIPAAddStationToMapEx(nStationId,szAddr,nPort,szName,lpReserve) == -1)
	{
		//此处需要增加获取错误信息
		fIPAGetLastErrMsg(szSsmErrMsg);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        APIDEBUG_RETURN_OK
    }
#endif
	
	return 0;
}
//*************************************************************************
//增加Station到被监控列表
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//*************************************************************************
int WINAPI SsmIPRAddStationToMap(int nBId, int nStationId,LPSTR szAddr, int nPort)
{

#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRAddStationToMap(%d,%d,%s,%d): ", nBId, nStationId,szAddr, nPort);
		*DbgApiCh=-1;
    }
	
#endif
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	/* +++ end +++ */
	if((nBId<0) || nBId>=Cfg.nTotalBoards ||Board[nBId].nType != SSM_IPR_A_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Borad(%d) is not IPRAnalyzer Card!", nBId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	if (nStationId<0)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "the station ID can not be negative!");
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	if(nPort >=0)
	{//需要检查IP地址的有效性
		if(CheckIPForm(szAddr) == FALSE)
		{
			wErrorCode = C_ERROR_INVALID_PARAMETER;
			wsprintf(szSsmErrMsg, "szAddr may be not Correct=%s!", szAddr);
			APIDEBUG_APPEND_ERRMSG
			return -1;
		}
	}
	else
	{//需要检查MAC地址的有效性
		if(CheckMACForm(szAddr) == FALSE)
		{
			wErrorCode = C_ERROR_INVALID_PARAMETER;
			wsprintf(szSsmErrMsg, "szAddr may be not Correct=%s!", szAddr);
			APIDEBUG_APPEND_ERRMSG
			return -1;
		}
	}

	if(!g_IPRAInfo.bHasKey || HwGetAuthChNum(nBId) != g_IPRAInfo.dwAuthNO)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPAnalyzer card can't detected usb key!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}

	if(HwGetAuthExpired(nBId) == TRUE)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "SynIPAnalyzer card USB key authorization expired!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}

	if(fIPAAddStationToMap(nStationId,szAddr, nPort) == -1)
	{
		//此处需要增加获取错误信息
		fIPAGetLastErrMsg(szSsmErrMsg);
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        APIDEBUG_RETURN_OK
    }
#endif

	return 0;
}

//*************************************************************************
//增加Station到被监控列表
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//*************************************************************************
int IPRRmvStationFromMap(int nBId, LPSTR szAddr, int nPort,bool bDelAtOnce)
{

#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
		if(szAddr)
			wsprintf(szDbgApi, "<API> SsmIPRRmvStationFromMap(%d,%s,%d,%d): ", nBId, szAddr, nPort,bDelAtOnce);
		else
			wsprintf(szDbgApi, "<API> SsmIPRRmvStationFromMap(%d,%d,%d): ", nBId,nPort,bDelAtOnce);
		*DbgApiCh=-1;
    }
	
#endif
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	/* +++ end +++ */
	if((nBId<0) || nBId>=Cfg.nTotalBoards ||Board[nBId].nType != SSM_IPR_A_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Borad(%d) is not IPRAnalyzer Card!", nBId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	if(szAddr)
	{
		if(nPort >=0)
		{//需要检查IP地址的有效性
			if(CheckIPForm(szAddr) == FALSE)
			{
				wErrorCode = C_ERROR_INVALID_PARAMETER;
				wsprintf(szSsmErrMsg, "szAddr may be not Correct=%s!", szAddr);
				APIDEBUG_APPEND_ERRMSG
				return -1;
			}
		}
		else
		{//需要检查MAC地址的有效性
			if(CheckMACForm(szAddr) == FALSE)
			{
				wErrorCode = C_ERROR_INVALID_PARAMETER;
				wsprintf(szSsmErrMsg, "szAddr may be not Correct=%s!", szAddr);
				APIDEBUG_APPEND_ERRMSG
				return -1;
			}
		}
	}

	if(!g_IPRAInfo.bHasKey || HwGetAuthChNum(nBId) != g_IPRAInfo.dwAuthNO)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPAnalyzer card can't detected usb key!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}

	if(HwGetAuthExpired(nBId) == TRUE)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "SynIPAnalyzer card USB key authorization expired!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}

	int rtn = fIPARmvStationFromMap(szAddr, nPort,bDelAtOnce);
	if( rtn != 1)
	{
		//此处需要增加获取错误信息
		fIPAGetLastErrMsg(szSsmErrMsg);
		APIDEBUG_APPEND_ERRMSG
		return rtn;
	}
	
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        APIDEBUG_RETURN_OK
    }
#endif

	return rtn;
}

int WINAPI SsmIPRRmvStationFromMap(int nBId, LPSTR szAddr, int nPort)
{
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	/* +++ end +++ */
	int rtn = IPRRmvStationFromMap(nBId,szAddr,nPort,false);
	if(rtn == 0)
		rtn = -1;
	return rtn;
}
int WINAPI SsmIPRRmvStationFromMapEx(int nBId,int nStationId,bool bDelAtOnce)
{
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	/* +++ end +++ */
	return IPRRmvStationFromMap(nBId,NULL,nStationId,bDelAtOnce);
}
//*************************************************************************
//检查对应通道是否在进行RTP转发
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//*************************************************************************
int WINAPI SsmIPRChkFoward(int nChId)
{
	int nResult;

#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRChkFoward(%d): ", nChId);
		*DbgApiCh = nChId;
    }
	
#endif
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	if (!ValidateAppCh(nChId))
	{
		return -1;
	}
	/* +++ end +++ */
	if(Board[pAppCh[nChId].nBId].nType != SSM_IPR_A_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Ch(%d) is not belong to IPRAnalyzer Card!", nChId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
// 	int nBId;
// 	int ch;
// 	SsmGetChHdInfo(nChId,&nBId,&ch);
// 	if(!g_IPRAInfo.bHasKey || HwGetAuthChNum(nBId) != g_IPRAInfo.dwAuthNO)
// 	{
//         wErrorCode = C_ERROR_INVALID_PARAMETER;
//         wsprintf(szSsmErrMsg, "SynIPAnalyzer card can't detected usb key!");
// 		APIDEBUG_APPEND_ERRMSG
// 		return -1;
// 	}
	if(HwGetAuthExpired(pAppCh[nChId].nBId) == TRUE)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "SynIPAnalyzer card USB key authorization expired!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	PCH_INFO pCh = &Board[pAppCh[nChId].nBId].pCh[pAppCh[nChId].nBCh];
	DWORD dwSessionID = pCh->IPR_Info.dwSessionId;
	//此处需要处理nResult的取值
	nResult = fIPAChkForward(dwSessionID);	
// 	if(nResult == 0)
// 		return 0;
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        APIDEBUG_RETURN_INT(nResult);
    }
#endif

	return nResult;
}

int WINAPI SsmIPRGetProtocol(int nPtlId,PIPR_MONITOR_CFGS pParams,DWORD* pdwLen)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRGetProtocol(%d,0x%x,%d): ", nPtlId, pParams, *pdwLen);
		*DbgApiCh=-1;
    }
	
#endif
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	/* +++ end +++ */
// 	int nBId = pAppCh[nChId].nBId;
// 	if(Board[nBId].nType != SSM_IPR_A_SOFT)
// 	{
//        wErrorCode = C_ERROR_INVALID_PARAMETER;
//        wsprintf(szSsmErrMsg, "Board(%d) is not IPRAnalyzer Card!", nBId);
// 		APIDEBUG_APPEND_ERRMSG
// 			return -1;
// 	}
// 	if(!g_IPRAInfo.bHasKey || HwGetAuthChNum(nBId) != g_IPRAInfo.dwAuthNO)
// 	{
//         wErrorCode = C_ERROR_INVALID_PARAMETER;
//         wsprintf(szSsmErrMsg, "SynIPAnalyzer card can't detected usb key!");
// 		return -1;
// 	}
	if(nPtlId < 0 || nPtlId >= PTL_MAX)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Protocol not supported! nPtlId = %d", nPtlId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	int r = fIPAGetProtocol(nPtlId, pParams, pdwLen);
	if( r == -1)
	{
		//此处需要增加获取错误信息
		fIPAGetLastErrMsg(szSsmErrMsg);
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        APIDEBUG_RETURN_OK
    }
#endif

	return r;
}


//获得callref对应的call info
int WINAPI SsmIPRGetCallInfo(int nBId,int nCallRef,pIPR_SIP_CALL_INFOEX pCallInfo)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRGetCallInfo(%d,%d,%x): ", nBId, nCallRef,pCallInfo);
		*DbgApiCh=-1;
    }
	
#endif
	
	if((nBId<0) || nBId>=Cfg.nTotalBoards ||Board[nBId].nType != SSM_IPR_A_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Borad(%d) is not IPRAnalyzer Card!", nBId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	
	if(!g_IPRAInfo.bHasKey || HwGetAuthChNum(nBId) != g_IPRAInfo.dwAuthNO)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPAnalyzer card can't detected usb key!");
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	
	if(HwGetAuthExpired(nBId) == TRUE)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "SynIPAnalyzer card USB key authorization expired!");
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	
	if(fIPAGetCallInfo(nCallRef,pCallInfo) == -1)
	{
		//此处需要增加获取错误信息
		fIPAGetLastErrMsg(szSsmErrMsg);
		return -1;
	}
	
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        APIDEBUG_RETURN_OK
    }
#endif
	
	return 0;
}

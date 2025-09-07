#ifndef _IPANALYZERINTERFACE_H_
#define _IPANALYZERINTERFACE_H_
#include "IPACommon.h"
typedef int (WINAPI *pfnIPAStart)(pCFG_IPA pIpaCfg, pfnIPACallBack cb, BOOL bUseLock);
typedef void (WINAPI *pfnIPAClose)();
typedef void (WINAPI *pfnIPAOnTimer)(DWORD dwHwIntCnt);
typedef BOOL (WINAPI *pfnIPA_PCAPInit)(char* szAdapter);
typedef BOOL (WINAPI *pfnIPA_PCAPClose)();
typedef int (WINAPI *pfnIPAAddProtocol)(int nPtlId, PIPR_MONITOR_CFGS pParams, DWORD dwLen);
typedef int (WINAPI *pfnIPARmvProtocol)(int nPtlId);
typedef int (WINAPI *pfnIPAGetStationCount)();
typedef int (WINAPI *pfnIPAGetStationList)(int nStationNum, PSTATION_LIST pStationList);
typedef int (WINAPI *pfnIPAGetStationInfo)(int nStationId, int* nPtlId, int* nTransType, int* nPort, LPSTR szIP, LPSTR szMAC);
typedef int (WINAPI *pfnIPAGetSessionInfo)(DWORD dwSessionId, pIPR_SessionInfo pSessionInfo);
typedef int (WINAPI *pfnIPASetMonitorType)(int nMType);
typedef int (WINAPI *pfnIPAAddStationToMap)(int nStationId,LPSTR szAddr,int nPort);
typedef int (WINAPI *pfnIPARmvStationFromMap)(LPSTR szAddr,int nPort,bool bDelAtOnce);
typedef int (WINAPI *pfnIPRSendSession)(DWORD dwSessionId, LPSTR szPriSlaverAddr, int nPriSlaverPort, LPSTR szSecSlaverAddr, int nSecSlaverPort);
typedef int (WINAPI *pfnIPAStopSendSession)(DWORD dwSessionId);
typedef int (WINAPI *pfnIPAGetProtocol)(int nPtlId, PIPR_MONITOR_CFGS pParams, DWORD* pdwLen);
typedef int (WINAPI *pfnIPAGetLastErrMsg)(char* ErrMsgBuf);
typedef int (WINAPI *pfnIPAChkForward)(DWORD nSessionID);
typedef int (WINAPI *pfnIPAGetMonitorType)();
typedef int (WINAPI *pfnIPAGetPTWithSessionID)(int nSession,int* pPT,int* sPT);
typedef int (WINAPI *pfnIPAAddStationToMapEx)(int nStationId,LPSTR szAddr,int nPort,LPSTR szName,LPVOID lpReserve);
typedef int (WINAPI *pfnIPAGetStationInfoEx)(int nStationId, PStationInfoEx pSInfoEx);
typedef int (WINAPI *pfnIPAGetCallInfo)(int nCallRef,pIPR_SIP_CALL_INFOEX pCallInfo);
BOOL LoadIPRAConfig(LPSTR lpFile);
BOOL StartIPAnalyzerHandler(LPSTR lpFile);
void StopIPAnalyzerHandler();
BOOL CheckIPForm(const LPSTR lpIPaddr);
BOOL CheckMACForm(const LPSTR lpMACaddr);
void IPAAuthManager(int nHasKey);
#endif


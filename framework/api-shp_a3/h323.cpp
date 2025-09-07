/**************************************************************************************************
 Copyright @2006-2007, Hangzhou Synway Information Engineering Co.,Ltd , R&D and tech department.
 All rights reserved.

 file name : h323.cpp
 summary   : use h323dll to implement synway H323 function

 modify record:
 1. create by wza 2006.09.19
**************************************************************************************************/
/*
#ifndef OS_LINUX
#define OS_MSWIN
#endif
*/

#include "shssm.h"
#include "hwdll.h"
#include "../../protocol/voip.h323-synh323/synh323/synh323api.h"

#include "platform/compat.h"

#ifdef OS_MSWIN
#include <direct.h>
#include "errno.h"

#pragma warning(disable:4786)
#pragma warning(push)
#endif

#include <string>
#include <map>
#pragma warning(pop)
#ifdef OS_UNIX
#include <netdb.h>
#endif

using namespace std;
map<string, int> h323map;


using namespace std;

H323_DLL H323Dll;
H323_CFG H323_Cfg;
FILE * pLog;

int  nLogLevel = 5; //Log level
char szCap[50];    //Endpoint capability
HANDLE hNetCheckThread;  //Thread for net check
BOOL bNetIsOK = TRUE;  //Current net state
int  nNetFailedCount = 0;  //net broken times
int  nNetRestoreCount = 0;  //net restore times

#define H323_TIME_2S 250  // 2S  = 2*1000ms/8ms = 250
#define H323_TIME_30S 3750 // 30S = 30S*1000ms/8ms = 3750
#define H323_TIME_60S 7500 // 60S = 60S*1000ms/8ms = 7500

#define H323_NET_BROKEN_COUNT 2 //net broken times for set channel state as S_CALL_UNAVAILABLE
#define H323_NET_RSTORE_COUNT 2 //net restore times for set channel state as S_CALL_STANDBY

SYSTEMTIME curTime;      //Current time for create new log file
CRITICAL_SECTION csH323ChannelLock;  //Lock for H323 channel
CRITICAL_SECTION csMapLock;    //Lock for H323 channel token
CRITICAL_SECTION csStateLock;   //Lock for change channel state
CRITICAL_SECTION csLogLock;    //Lock for create new log file

extern void ChannelToNextStep(PCH_INFO pCh, int nNewStep);
static const char RFC2833Table1Events[] = "0123456789*#ABCD!";  //DTMF list for rfc2833

/*************************************************************************************************
 Create log file.
 Log file name's format: Synway_H323_Log_yyyy_mm_dd.txt.
 Create a new file everyday.
*************************************************************************************************/
BOOL CreateLogFile(SYSTEMTIME sTime)
{
    char szTmp[30] = "";
    char szTmpFileName[30] = "";
    char szPathName[200] = "";
    EnterCriticalSection(&csLogLock);

    curTime = sTime;
    GetCurrentDirectory(200, szPathName);
    strcat(szPathName, "\\Log");

    if (_mkdir(szPathName) == -1 && errno != EEXIST)
    {
        LeaveCriticalSection(&csLogLock);
        wsprintf(szSsmErrMsg, "Create  \"Log\" folder failed!!\n");
        return FALSE;
    }

    strcat(szTmpFileName, "Synway_H323_Log_");

    _ltoa(sTime.wYear, szTmp, 10);
    strcat(szTmpFileName, szTmp);
    strcat(szTmpFileName, "_");

    _ltoa(sTime.wMonth, szTmp, 10);
    strcat(szTmpFileName, szTmp);
    strcat(szTmpFileName, "_");

    _ltoa(sTime.wDay, szTmp, 10);
    strcat(szTmpFileName, szTmp);

    strcat(szTmpFileName, ".txt");

    if (pLog)
        fclose(pLog);

    if ((pLog = fopen(szTmpFileName, "w+")) == NULL)
    {
        LeaveCriticalSection(&csLogLock);
        wsprintf(szSsmErrMsg, "Create \"Synway_H323_Log\" file failed!!\n");
        return FALSE;
    }

    LeaveCriticalSection(&csLogLock);

    return TRUE;
}

/*************************************************************************************************
 Write log message to log file.
 There are 6 level:
  0:don't record
  1:noly record Error information
  2:add warning information
  3:add A3 call state information
  4:add H323 stack information
  5:add RTP information
*************************************************************************************************/
BOOL WINAPI WriteLog(int nLogLv, char * log, ...)
{
// if (nLogLv > nLogLevel)
//  return TRUE;

    SYSTEMTIME ttime;
    va_list VAList;
    char szMsgBuf[256] = "";
    char szLog[256] = "";
    char szTmp[30] = "";
    int nLen;

    va_start(VAList, log);
    wvsprintf(szMsgBuf, log, VAList);
    va_end(VAList);

    GetLocalTime(&ttime);

    if (ttime.wDay != curTime.wDay || ttime.wMonth != curTime.wMonth || ttime.wYear != curTime.wYear)
        CreateLogFile(ttime);

    _ltoa(ttime.wHour, szTmp, 10);

    strcat(szLog, szTmp);

    strcat(szLog, ":");

    _ltoa(ttime.wMinute, szTmp, 10);

    strcat(szLog, szTmp);

    strcat(szLog, ":");


    _ltoa(ttime.wSecond, szTmp, 10);

    strcat(szLog, szTmp);

    strcat(szLog, "::");

    _ltoa(ttime.wMilliseconds, szTmp, 10);

    strcat(szLog, szTmp);

    strcat(szLog, " ==>  ");

    strcat(szLog, szMsgBuf);

    if ((nLen = fwrite(szLog, sizeof(char), strlen(szLog), pLog)) < (int)strlen(szLog))
        return FALSE;

    fflush(pLog);

    return TRUE;
}

/*************************************************************************************************
 format state to string to print.
*************************************************************************************************/
char * StatetoStr(int nState)
{
    char * pState;

    switch (nState)
    {
    case S_CALL_STANDBY:
        pState = "S_CALL_STANDBY";
        break;

    case S_CALL_RINGING:
        pState = "S_CALL_RINGING";
        break;

    case S_CALL_TALKING:
        pState = "S_CALL_TALKING";
        break;

    case S_CALL_PENDING:
        pState = "S_CALL_PENDING";
        break;

    case S_CALL_WAIT_REMOTE_PICKUP:
        pState = "S_CALL_WAIT_REMOTE_PICKUP";
        break;

    case S_CALL_LOCKED:
        pState = "S_CALL_LOCKED";
        break;

    case S_CALL_VOIP_DIALING:
        pState = "S_CALL_VOIP_DIALING";
        break;

    case S_CALL_VOIP_WAIT_CONNECTED:
        pState = "S_CALL_VOIP_WAIT_CONNECTED";
        break;

    case S_CALL_UNAVAILABLE:
        pState = "S_CALL_UNAVAILABLE";
        break;

    default:
        pState = "Unknown State";
        break;
    }

    return pState;
}

BOOL LoadH323Dll(void)
{
#ifdef OS_MSWIN
    strcpy(H323Dll.szDllFile , "h323dll.dll");
#else
    strcpy(H323Dll.szDllFile , "libH323.so");
#endif
    H323Dll.hDll = LoadLibrary(H323Dll.szDllFile);

    if (H323Dll.hDll == NULL)
    {
        FreeH323Dll();
        wErrorCode = C_ERROR_INIT_FAILURE;
        wsprintf(szSsmErrMsg, "Load h323dll error,no h323dll.dll or no synh323.dll!");
        return FALSE;
    }

    if (!GetH323InitProcAddr())
    {
        FreeH323Dll();
        return FALSE;
    }

    return TRUE;
}

BOOL GetH323InitProcAddr(void)
{
    H323Dll.H323Dll_RegOnEvent = (LPF_H323RegOnEvent) GetProcAddress(H323Dll.hDll, "H323RegOnEvent");

    if (H323Dll.H323Dll_RegOnEvent == NULL)
    {
        return FALSE;
    }

    H323Dll.H323Dll_OnAppEvent = (LPF_OnAppEvent) GetProcAddress(H323Dll.hDll, "OnAppEvent");

    if (H323Dll.H323Dll_OnAppEvent == NULL)
    {
        return FALSE;
    }

    H323Dll.H323Dll_H323SendDataInRTP = (LPF_H323SendDataInRTP) GetProcAddress(H323Dll.hDll, "H323_SendDataInRTP");

    if (H323Dll.H323Dll_H323SendDataInRTP == NULL)
    {
        return FALSE;
    }

    H323Dll.H323Dll_H323RcvDataFromRTP = (LPF_H323SendDataInRTP) GetProcAddress(H323Dll.hDll, "H323_RcvDataFromRTP");

    if (H323Dll.H323Dll_H323RcvDataFromRTP == NULL)
    {
        return FALSE;
    }

    return TRUE;
}

BOOL FreeH323Dll(void)
{
    if (H323Dll.hDll != NULL)
    {
        FreeLibrary(H323Dll.hDll);
        H323Dll.hDll = NULL;
    }

    return TRUE;
}

/*************************************************************************************************
 Init some channel variables when session finished.
*************************************************************************************************/
BOOL ClearChannel(PCH_INFO pCh)
{
    EnterCriticalSection(&csMapLock);

    if (!(pCh->pH323Token))
    {
        LeaveCriticalSection(&csMapLock);
        return FALSE;
    }

    PCALL_OP p = pCh->pCallOp;

    h323map.erase(pCh->pH323Token);
    free(pCh->pH323Token);
    pCh->pH323Token = NULL;

    p->nH323RemoteNumLen = 0;
    memset(p->szH323RemoteNumBuf, 0, TxCallerIdBUFSIZE);
    memset(p->szH323CalleeNumBuf, 0, TxCallerIdBUFSIZE);
    p->nH323UsingCoderType = -1;
    memset(p->szH323TxDtmfBuf, -1, RxPhoNumBUFSIZE);
    LeaveCriticalSection(&csMapLock);
    return TRUE;
}

/*************************************************************************************************
 Search a idle H323 channel for incoming call.
 Return NULL when all channel is using.
 In old version, this function is also used for search a idle channel to make a call.
*************************************************************************************************/
PCH_INFO GetH323IdleCh(void)
{
    int i, ch;
    PCH_INFO pCh;
    PCALL_OP p;

    for (i = 0; i < Cfg.nTotalBoards; i++)
    {
        if (getIPCardProtocType(i) != H323_PROTOC)
            continue;

        for (ch = 0; ch < Board[i].nMaxBoardCh; ch++)
        {
            pCh = &Board[i].pCh[ch];
            p = pCh->pCallOp;

            if (pCh->pH323Token != NULL || p->wCallStep != S_CALL_STANDBY)
                continue;

            return pCh;
        }
    }

    WriteLog(WARNNING_INFO, "Warning :: No idle channel for incomming call\n");

    return NULL;
}

/*************************************************************************************************
 Search A3 Channel No. by H323 channel token.
 A3 Channel No. has mapped with OpenH323 channel token when a call start, it will unmap when
 call is terminal.
*************************************************************************************************/
PCH_INFO GetRelatedCh(PSTR token)
{
    //12.4 增加锁的范围 （这个锁是不是做成每个通道一个，效率更高）
    EnterCriticalSection(&csMapLock);

    if (!token)
    {
        LeaveCriticalSection(&csMapLock);
        WriteLog(FATAL_INFO, "Error :: token is NULL in function \"GetRelatedCh\" !!\n");
        return NULL;
    }


    map<string, int>::iterator iter = h323map.begin();

    iter = h323map.find(token);

    if (iter == h323map.end())
    {
        LeaveCriticalSection(&csMapLock);
        return NULL;
    }

    int ch = (*iter).second - 1;

    if (!ValidateAppCh(ch))
    {
        LeaveCriticalSection(&csMapLock);
        return NULL;
    }

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    LeaveCriticalSection(&csMapLock);

    return pCh;
}

void H323_InitCallProc(PCH_INFO pCh, BOOL bFirstTime)
{
    PCALL_OP p = pCh->pCallOp;
    ChannelToNextStep(pCh, S_CALL_STANDBY);
}

/*************************************************************************************************
 Lock a channel when application invoke "SsmPickup()" on state "S_CALL_STANDBY".
 The channel will not go back to state "S_CALL_STANDBY" until application invoke "SsmHangup()"
*************************************************************************************************/
void H323_Lock(PCH_INFO pCh, int nNewStep)
{
    PCALL_OP p = pCh->pCallOp;
    DWORD dw = p->wCallStep;
    //+++START+++added by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008/07/04

    if (p->wCallStep != nNewStep)
    {
        dw <<= 16;
        p->dwTimeCnt = H323_TIME_60S + 1;
        p->wCallStep = nNewStep;

        dw |= p->wCallStep;

        if (NO_EVENT != nEventWorkMode)
        {
            EventFilter(E_CHG_ChState, pCh->nAppCh, dw);
        }
    }

    //+++END+++added by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008/07/04
    //+++START+++masked by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008/07/04
    /*
    dw<<=16;
    p->dwTimeCnt = H323_TIME_60S+1;
    p->wCallStep = nNewStep;

    dw |= p->wCallStep;
    if (NO_EVENT != nEventWorkMode)
    {
     EventFilter(E_CHG_ChState, pCh->nAppCh, dw);
    }
    */
    //+++END+++masked by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008/07/04
}

/*************************************************************************************************
 H323 channels state machine are changed here.
 Please refer state-change-map in <<VOIP voice card design porject>> about how to change state.
*************************************************************************************************/
void H323ChCallProc(PCH_INFO pCh, int nEvent)
{

    EnterCriticalSection(&csStateLock);

    PCALL_OP p = pCh->pCallOp;
    PRINGCHK_OP pRing = &pCh->RingChkOp;

    switch (nEvent)
    {
    case E_APP_AUTODIAL:

        switch (p->wCallStep)
        {
        case S_CALL_STANDBY:
        case S_CALL_LOCKED: //start dial out
            WriteLog(CH_STATE_INFO, "Ch[%d] Start Dialing on State [%s] for E_APP_AUTODIAL!\n", pCh->nAppCh, StatetoStr(p->wCallStep));
            ChannelToNextStep(pCh, S_CALL_VOIP_DIALING);
            SetAutoDialResult(pCh, DIAL_DIALING);
            break;
        case S_CALL_WAIT_REMOTE_PICKUP: //remote ep don't pickup until timeout
            WriteLog(CH_STATE_INFO, "Ch[%d] Dial Timeout on State [%s]\n!", pCh->nAppCh, StatetoStr(p->wCallStep));
            ChannelToNextStep(pCh, S_CALL_STANDBY);
            p->wAutoDialFailReason = ATDL_WaitRemotePickupTimeout;
            SetAutoDialResult(pCh, DIAL_NOANSWER);
            break;
        default:
            wsprintf(szSsmErrMsg, "received E_APP_AUTODIAL on state %d!", p->wCallStep);
            WriteLog(WARNNING_INFO, "Warning :: Ch[%d] received E_APP_AUTODIAL on state [%s]!\n", pCh->nAppCh, StatetoStr(p->wCallStep));
            break;
        }

        break;

    case E_H323_OnReceivedSignalSetup://incmoing call

        switch (p->wCallStep)
        {
        case S_CALL_STANDBY:
            WriteLog(CH_STATE_INFO, "Ch[%d] have a incoming Call from [%s] on State [%s] for E_H323_OnReceivedSignalSetup!\n",
                     pCh->nAppCh, p->szH323RemoteNumBuf, StatetoStr(p->wCallStep));
            ChannelToNextStep(pCh, S_CALL_RINGING);
            break;
        default:
            wsprintf(szSsmErrMsg, "received E_H323_OnReceivedSignalSetup on state %d!", p->wCallStep);
            WriteLog(WARNNING_INFO, "Warning :: Ch[%d] received E_H323_OnReceivedSignalSetup on state [%s]!\n", pCh->nAppCh, StatetoStr(p->wCallStep));
            break;
        }

        break;

    case E_H323_OnAlerting://remote ep ringing ,local ep should ring back

        switch (p->wCallStep)
        {
        case S_CALL_VOIP_DIALING:
            WriteLog(CH_STATE_INFO, "Ch[%d] Get Ringback from [%s] on State [%s] for E_H323_OnAlerting!\n", pCh->nAppCh, p->szH323RemoteNumBuf, StatetoStr(p->wCallStep));
            ChannelToNextStep(pCh, S_CALL_WAIT_REMOTE_PICKUP);
            SetAutoDialResult(pCh, DIAL_ECHOTONE);
            break;
        default:
            wsprintf(szSsmErrMsg, "received E_H323_OnAlerting on state %d!", p->wCallStep);
            WriteLog(WARNNING_INFO, "Warning :: Ch[%d] received E_H323_OnAlerting on state %s!\n", pCh->nAppCh, StatetoStr(p->wCallStep));
            break;
        }

        break;

    case E_APP_HANGUP:

        switch (p->wCallStep)
        {
        case S_CALL_VOIP_DIALING://finish session by local ep
            p->wAutoDialFailReason = ATDL_Cancel;
        case S_CALL_WAIT_REMOTE_PICKUP:
        case S_CALL_RINGING://refuse incoming call
        case S_CALL_TALKING:
            WriteLog(CH_STATE_INFO, "Ch[%d] Hangup on State [%s] for E_APP_HANGUP!\n", pCh->nAppCh, StatetoStr(p->wCallStep));
            //modify by wza 2007.11.27
            //ChannelToNextStep(pCh, S_CALL_PENDING);
            ChannelToNextStep(pCh, S_CALL_STANDBY);
            break;
        case S_CALL_STANDBY:
        case S_CALL_UNAVAILABLE:
            break;
            //modify by wza 2007.11.27
        case S_CALL_PENDING:
            ChannelToNextStep(pCh, S_CALL_STANDBY);
            break;
        case S_CALL_LOCKED:
            WriteLog(CH_STATE_INFO, "Ch[%d] Hangup on State [%s] for E_APP_HANGUP!-->S_CALL_STANDBY\n", pCh->nAppCh, StatetoStr(p->wCallStep));
            ChannelToNextStep(pCh, S_CALL_STANDBY);
        default:
            ClearChannel(pCh);
            wsprintf(szSsmErrMsg, "received E_APP_HANGUP on state %d!", p->wCallStep);
            WriteLog(WARNNING_INFO, "Warning :: Ch[%d] received E_APP_HANGUP on state %s!-->S_CALL_STANDBY\n", pCh->nAppCh, StatetoStr(p->wCallStep));
            break;
        }

        break;

    case E_H323_OnReceivedReleaseComplete://finish session by remote ep

        switch (p->wCallStep)
        {
        case S_CALL_RINGING:   //local ep ringing  ,remote ep hangup
            WriteLog(CH_STATE_INFO, "Ch[%d] local ep ringing  ,remote ep hangup on State[%s] for E_H323_OnReceivedReleaseComplete!-->S_CALL_STANDBY\n", pCh->nAppCh, StatetoStr(p->wCallStep));
            ChannelToNextStep(pCh, S_CALL_STANDBY);
            break;
        case S_CALL_VOIP_DIALING:  //remote busy
            WriteLog(CH_STATE_INFO, "Ch[%d] Remote Busy on State [%s] for E_H323_OnReceivedReleaseComplete!-->S_CALL_STANDBY\n", pCh->nAppCh, StatetoStr(p->wCallStep));
            p->wAutoDialFailReason = ATDL_IPRemoteBusy;
            ClearChannel(pCh); //Clean channel when Connection is not establish
            ChannelToNextStep(pCh, S_CALL_STANDBY);
            SetAutoDialResult(pCh, DIAL_BUSYTONE);
            break;
        case S_CALL_WAIT_REMOTE_PICKUP: //be refused by remote ep
            WriteLog(CH_STATE_INFO, "Ch[%d] Be refused on State [%s] for E_H323_OnReceivedReleaseComplete!-->S_CALL_STANDBY\n", pCh->nAppCh, StatetoStr(p->wCallStep));
            p->wAutoDialFailReason = ATDL_IPBeenRefused;
            ClearChannel(pCh); //Clean channel when Connection is not establish
            ChannelToNextStep(pCh, S_CALL_STANDBY);
            SetAutoDialResult(pCh, DIAL_FAILURE);
            break;
        case S_CALL_TALKING:   //remote ep hangup
        case S_CALL_VOIP_WAIT_CONNECTED:
            WriteLog(CH_STATE_INFO, "Ch[%d] Remote Hangup on State [%s] for E_H323_OnReceivedReleaseComplete!\n", pCh->nAppCh, StatetoStr(p->wCallStep));
            StopRecAndPlayOnRemoteHangup(pCh); //stop record to file.
            SetAutoDialResult(pCh, DIAL_STANDBY);

            ChannelToNextStep(pCh, S_CALL_PENDING);
            break;
        case S_CALL_STANDBY:
        case S_CALL_UNAVAILABLE:
        case S_CALL_PENDING:  //lcoal hangup may receive "ReleaseComplete" message from remote too.
            break;
        default:
            wsprintf(szSsmErrMsg, "received E_H323_OnReceivedReleaseComplete on state %d!", p->wCallStep);
            WriteLog(WARNNING_INFO, "Warning :: Ch[%d] received E_H323_OnReceivedReleaseComplete on state [%s]!\n", pCh->nAppCh, StatetoStr(p->wCallStep));
            break;
        }

        break;

    case E_H323_OnConnectCleared://connection clean is finished

        switch (p->wCallStep)
        {
        case S_CALL_STANDBY:
            break;
        case S_CALL_PENDING:
            WriteLog(CH_STATE_INFO, "Ch[%d] Connection Cleared on State [%s] for E_H323_OnConnectCleared!-->S_CALL_STANDBY\n\n", pCh->nAppCh, StatetoStr(p->wCallStep));
            CancelWaitDtmf(pCh);
            ClearRxDtmfBuf(pCh);
            //ChannelToNextStep(pCh, S_CALL_STANDBY);//del by wza 2007.11.27
            SetAutoDialResult(pCh, DIAL_STANDBY);
            break;
        case S_CALL_WAIT_REMOTE_PICKUP: //remote ep is not support "faststart" mode
        case S_CALL_VOIP_WAIT_CONNECTED://capability exchange failed
        case S_CALL_RINGING:   //refused by gk when incoming call
            WriteLog(CH_STATE_INFO, "Ch[%d] Connection Cleared on State [%s] for E_H323_OnConnectCleared!-->S_CALL_STANDBY\n", pCh->nAppCh, StatetoStr(p->wCallStep));
            ChannelToNextStep(pCh, S_CALL_STANDBY);
            break;
        case S_CALL_TALKING:
            WriteLog(CH_STATE_INFO, "Ch[%d] Connection Cleared on State [%s] for E_H323_OnConnectCleared!-->S_CALL_STANDBY\n", pCh->nAppCh, StatetoStr(p->wCallStep));
            SetAutoDialResult(pCh, DIAL_STANDBY);
            ChannelToNextStep(pCh, S_CALL_STANDBY);
            break;
        case S_CALL_VOIP_DIALING:
            WriteLog(CH_STATE_INFO, "Ch[%d] Connection Cleared on State [%s] for E_H323_OnConnectCleared!-->S_CALL_STANDBY\n", pCh->nAppCh, StatetoStr(p->wCallStep));
            ChannelToNextStep(pCh, S_CALL_STANDBY);
            SetAutoDialResult(pCh, DIAL_INVALID_PHONUM);
            p->wAutoDialFailReason = ATDL_IPInvalidPhonum;
            break;
        case S_CALL_UNAVAILABLE:
            break;
        default:
            WriteLog(WARNNING_INFO, "Warning :: Ch[%d] received E_H323_OnConnectCleared on state %d!-->S_CALL_STANDBY\n", pCh->nAppCh, p->wCallStep);
            wsprintf(szSsmErrMsg, "received E_H323_OnConnectCleared on state %s!", StatetoStr(p->wCallStep));
            break;
        }

        break;

    case E_APP_PICKUP://application pick up

        switch (p->wCallStep)
        {
        case S_CALL_RINGING:
            WriteLog(CH_STATE_INFO, "Ch[%d] Answered Call form Ch[%s] on State [%s] for E_APP_PICKUP!\n", pCh->nAppCh, p->szH323RemoteNumBuf, StatetoStr(p->wCallStep));
            ChannelToNextStep(pCh, S_CALL_VOIP_WAIT_CONNECTED);
            break;
        case S_CALL_STANDBY:
            WriteLog(CH_STATE_INFO, "Ch[%d] Locked on State [%s] for E_APP_PICKUP!\n", pCh->nAppCh, StatetoStr(p->wCallStep));
            H323_Lock(pCh, S_CALL_LOCKED);
            break;
        default:
            WriteLog(WARNNING_INFO, "Warning :: Ch[%d] received E_APP_PICKUP on state %s!\n", pCh->nAppCh, StatetoStr(p->wCallStep));
            wsprintf(szSsmErrMsg, "received E_APP_PICKUP on state %d!", p->wCallStep);
            break;
        }

        break;

    case E_H323_OnConnectEstablished://session established and start RTP.

        switch (p->wCallStep)
        {
        case S_CALL_VOIP_DIALING:
        case S_CALL_WAIT_REMOTE_PICKUP:
            SetAutoDialResult(pCh, DIAL_VOICE);
        case S_CALL_VOIP_WAIT_CONNECTED:
            WriteLog(CH_STATE_INFO, "Ch[%d] Start Talk With [%s] on State [%s] for E_H323_OnConnectEstablished!\n", pCh->nAppCh, p->szH323RemoteNumBuf, StatetoStr(p->wCallStep));
            ChannelToNextStep(pCh, S_CALL_TALKING);
            break;
        default:
            WriteLog(WARNNING_INFO, "Warning :: Ch[%d] received E_H323_OnConnectEstablished on state %d!\n", pCh->nAppCh, p->wCallStep);
            wsprintf(szSsmErrMsg, "received E_H323_OnConnectEstablished on state %s!", StatetoStr(p->wCallStep));
            break;
        }

        break;

    default:
        break;
    }

    LeaveCriticalSection(&csStateLock);
}

/*************************************************************************************************
 When session want to finish ,we invoke "closeIPChan()" to tell sys to close hardware channel.
 If sys has finished this operation, it will invoke this function to tell us that hard channel
 has closed, and now ,we can close CSynRTPChannel in h323dll.dll
**************************************************************************************************/
int WINAPI Sys_HwChClosed(DWORD dwTxUser, DWORD dwRxUser)
{
    char szTxUser[50] = "";
    char szRxUser[50] = "";
    _ltoa(dwTxUser, szTxUser, 10);
    _ltoa(dwRxUser, szRxUser, 10);

    if (H323Dll.H323Dll_OnAppEvent(APP_HwChClosed, 0, szTxUser, szRxUser) == -1)
    {
        return -1;
    }

    return 0;
}

/*************************************************************************************************
 This function is invoked by h323dll.dll when h323.dll has a event to tell A3 to handle.
*************************************************************************************************/
int WINAPI OnH323Event(int nEvent, char * pToken, H323PARA & pPara)
{
    EnterCriticalSection(&csH323ChannelLock);
    int i = 0;
    PCH_INFO pCh = GetRelatedCh(pToken);
    PCALL_OP p;

    if (pCh)
        p = pCh->pCallOp;

    switch (nEvent)
    {
    case H323_OnAutoDial:

        if (!pCh)
        {
            LeaveCriticalSection(&csH323ChannelLock);
            wsprintf(szSsmErrMsg, "ClearCall->H323 token Error:Can't get related ch!");
            return -1;
        }

        H323ChCallProc(pCh, E_APP_AUTODIAL);

        break;

    case H323_OnReceivedSignalSetup:

        if (pCh)
        {
            WriteLog(WARNNING_INFO, "Warning :: Ch[%d] received SignalSetup after send setup on state %d!\n", pCh->nAppCh, p->wCallStep);
            break;
        }

        pCh = GetH323IdleCh();

        if (!pCh)
        {
            LeaveCriticalSection(&csH323ChannelLock);
            wsprintf(szSsmErrMsg, "OnReceivedSignalSetup->No more idle H323 channels for answer call!");
            return -1;
        }

        p = pCh->pCallOp;

        EnterCriticalSection(&csMapLock);
        pCh->pH323Token = _strdup((const char *)pToken);
        h323map[pCh->pH323Token] = pCh->nAppCh + 1;
        pCh->RingChkOp.wRingCnt = 1;

        strcpy(p->szRxCallerIdBuf, pPara.szRemoteName);
        p->nRxCallerIdLen = strlen(p->szRxCallerIdBuf);

        strcpy(p->pcRxPhoNumBuf, pPara.szDestE164);
        p->nRxPhoNumPos = strlen(p->pcRxPhoNumBuf);

        strcpy(p->szH323RemoteNumBuf, pPara.szRemoteNumber);
        p->nH323RemoteNumLen = strlen(p->szH323RemoteNumBuf);

        H323ChCallProc(pCh, E_H323_OnReceivedSignalSetup);
        LeaveCriticalSection(&csMapLock);

        break;

    case H323_OnSendSignalSetup:

        if (strlen(p->szTxCallerIdBuf) != 0)
            strcpy(pPara.szCallingPartyNumber, p->szTxCallerIdBuf); //sourceE164

        strcpy(pPara.szCalledPartyNumber, p->szH323CalleeNumBuf);

        break;

    case H323_OnSendCallProceeding:
        if (!pCh)
        {
            LeaveCriticalSection(&csH323ChannelLock);
            wsprintf(szSsmErrMsg, "OnAlerting->H323 token Error:Can't get related ch!");
            return -1;
        }

        break;

    case H323_OnReceivedCallProceeding:

        if (!pCh)
        {
            LeaveCriticalSection(&csH323ChannelLock);
            wsprintf(szSsmErrMsg, "OnAlerting->H323 token Error:Can't get related ch!");
            return -1;
        }

        strcpy(p->szH323RemoteNumBuf, pPara.szRemoteNumber);

        p->nH323RemoteNumLen = strlen(p->szH323RemoteNumBuf);
        break;

    case H323_OnAlerting:

        if (!pCh)
        {
            LeaveCriticalSection(&csH323ChannelLock);
            wsprintf(szSsmErrMsg, "OnAlerting->H323 token Error:Can't get related ch!");
            return -1;
        }

        H323ChCallProc(pCh, E_H323_OnAlerting);

        break;

    case H323_OnAnswerCall:

        if (!pCh)
        {
            LeaveCriticalSection(&csH323ChannelLock);
            wsprintf(szSsmErrMsg, "OnAnswerCall->H323 token Error:Can't get related ch!");
            return -1;
        }

        break;

    case H323_OnReceivedReleaseComplete:

        if (!pCh)
        {
            LeaveCriticalSection(&csH323ChannelLock);
            wsprintf(szSsmErrMsg, "OnReceivedReleaseComplete->H323 token Error:Can't get related ch!");
            return -1;
        }

        //WriteLog(1,"[%d] :OnReceivedReleaseComplete\n",pCh->nAppCh);
        H323ChCallProc(pCh, E_H323_OnReceivedReleaseComplete);

        break;

    case H323_OnConnectionCleared:
        if (!pCh)
        {
            LeaveCriticalSection(&csH323ChannelLock);
            wsprintf(szSsmErrMsg, "OnConnectionCleared->H323 token Error:Can't get related ch!");
            return -1;
        }

        H323ChCallProc(pCh, E_H323_OnConnectCleared);

        if (pCh->pH323Token)
        {
            EnterCriticalSection(&csMapLock);
            h323map.erase(pCh->pH323Token);
            free(pCh->pH323Token);
            pCh->pH323Token = NULL;
            LeaveCriticalSection(&csMapLock);
        }

        p->nH323RemoteNumLen = 0;

        memset(p->szH323RemoteNumBuf, 0, TxCallerIdBUFSIZE);
        memset(p->szH323CalleeNumBuf, 0, TxCallerIdBUFSIZE);
        p->nH323UsingCoderType = -1;
        break;

    case H323_OnConnectEstatbished:

        if (!pCh)
        {
            LeaveCriticalSection(&csH323ChannelLock);
            wsprintf(szSsmErrMsg, "OnConnectionEstablished->H323 token Error:Can't get related ch!");
            return -1;
        }

        strcpy(p->szRxCallerIdBuf, pPara.szRemoteName);

        p->nRxCallerIdLen = strlen(p->szRxCallerIdBuf);

        if (p->nH323RemoteNumLen <= 0)
        {
            strcpy(p->szH323RemoteNumBuf, pPara.szRemoteNumber);
            p->nH323RemoteNumLen = strlen(p->szH323RemoteNumBuf);
        }

        H323ChCallProc(pCh, E_H323_OnConnectEstablished);

        break;

    case H323_OnReceivedCapabilitySet:
        WriteLog(WARNNING_INFO, "Warning :: channel[%d] capability exchange failed!\n", pCh->nAppCh);
        break;

    case H323_OnGetUsingCoderType:
        p->nH323UsingCoderType = pPara.nH323UsingCoderType;
        pPara.nReference = pCh->nAppCh;
        break;

    case H323_OnSendUserInput:

        if (!ValidateTxDtmfString(pCh, pPara.szDtmfBuf, strlen(pPara.szDtmfBuf)))
        {
            LeaveCriticalSection(&csH323ChannelLock);
            return -1;
        }

        WriteTxDtmfBuf(pCh, pPara.szDtmfBuf);

        break;

    case H323_OnUserInputString:

        for (i = 0;i < (int)strlen(pPara.szDtmfBuf);i++)
        {
            onRcvOutBandDtmf(pCh->nAppCh, pPara.szDtmfBuf[i]);
        }

        break;

    case H323_OnUserInputTone:
    case H323_OnRcvRfc2833Dtmf:
        onRcvOutBandDtmf(pCh->nAppCh, pPara.szDtmfBuf[0]);
        break;

    case H323_OnstartRxIPDataFromRtp:

        if (!startRxIPDataFromRtp(pCh->nAppCh, pPara.nH323UsingCoderType, (PDWORD)pPara.dwUser))
        {
            WriteLog(FATAL_INFO, "Error : Ch[%d] startRxIPDataFromRtp failed!\n", pCh->nAppCh);
        }

        break;

    case H323_OnstartTxIPDataToRtp:

        if (!startTxIPDataToRtp(pCh->nAppCh, pPara.nH323UsingCoderType, (PDWORD)pPara.dwUser))
        {
            WriteLog(FATAL_INFO, "Error : Ch[%d] startTxIPDataToRtp failed!\n", pCh->nAppCh);
        }

        break;

    case H323_OnClearCall:

        if (pCh)
        {
            closeIPChan(pCh->nAppCh);

        }

        break;

    default:
        break;
    }

    LeaveCriticalSection(&csH323ChannelLock);

    if (!pCh)
        return -2;

    return pCh->nAppCh;
}

/*************************************************************************************************
 This function is Invoked by sys when sys has some data to send.
 We transfer the data to h323dll.dll to send in RTP.
*************************************************************************************************/
int WINAPI H323_SendDataInRTP(DWORD dwUser, int nCoderType, BYTE * pBuffer, int nLength)
{
    return H323Dll.H323Dll_H323SendDataInRTP(dwUser, nCoderType, pBuffer, nLength);
}

/*************************************************************************************************
 This function is Invoked by sys when sys want some data to play.
 We should get data from h323dll.dll by JitterBuffer.
*************************************************************************************************/
int WINAPI H323_RcvDataFromRTP(DWORD dwUser, int nCoderType, BYTE * pBuffer, int nLength)
{
    return H323Dll.H323Dll_H323RcvDataFromRTP(dwUser, nCoderType, pBuffer, nLength);
}

/*************************************************************************************************
 Start H323 module.
 Tell h323dll.dll to create Listener to receive incoming call.
 Give related message to application if load failed.
*************************************************************************************************/
BOOL H323_LoadModule(LPSTR lpCfg)
{
    int nRst = -1;
    GetLocalTime(&curTime);
    InitializeCriticalSection(&csLogLock);

    if (!CreateLogFile(curTime))
        return FALSE;

    WriteLog(BASE_INFO, "===========================Start Load Synway H323 Module===========================\n");

    H323Dll.H323Dll_RegOnEvent((void *)OnH323Event, (void *)WriteLog);

    if ((nRst = H323Dll.H323Dll_OnAppEvent(APP_LoadModule, 0, lpCfg, NULL)) != H323_LOAD_SUCCESS)
    {
        switch (nRst)
        {
        case H323_SINGALPORT_NUMBER_TOO_BIG:
            wsprintf(szSsmErrMsg, "H323 Localport config error : number is too big(should not > 0xfffd)!!\n");
            break;
        case H323_RTP_RANGE_CONFIG_ERROR:
            wsprintf(szSsmErrMsg, "H323 RTPRange config error : format error!!\n");
            break;
        case H323_RTP_START_END_ERROR:
            wsprintf(szSsmErrMsg, "RH323 TPRange config error : start port should not >= end port!!\n");
            break;
        case H323_RTP_START_NUMBER_TOO_BIG:
            wsprintf(szSsmErrMsg, "H323 RTPRange config error : start port number is too big(should not > 0xfffd)!!\n");
            break;
        case H323_RTP_END_NUMBER_TOO_BIG:
            wsprintf(szSsmErrMsg, "H323 RTPRange config error : end port number is too big(should not > 0xfffd)!!\n");
            break;
        case H323_SEND_DTMF_TYPE_ERROR:
            wsprintf(szSsmErrMsg, "H323 SendDtmfType config error : value is out of range!!\n");
            break;
        case H323_FASTSTART_ERROR:
            wsprintf(szSsmErrMsg, "H323 FastStart config error : value is out of range!!\n");
            break;
        case H323_TUNNEL_ERROR:
            wsprintf(szSsmErrMsg, "H323 Tunnel config error : value is out of range!!\n");
            break;
        case H323_JITTER_ERROR:
            wsprintf(szSsmErrMsg, "H323 JitterDelay config error : format error!!\n");
            break;
        case H323_JITTER_MAX_MIN_ERROR:
            wsprintf(szSsmErrMsg, "H323 JitterDelay config error : max delay should not >= end delay!!\n");
            break;
        case H323_ENDPOING_TYPE_ERROR:
            wsprintf(szSsmErrMsg, "H323 EndpointType config error : value is out of range!!\n");
            break;
        case H323_CAPBILITY_ERROR:
            wsprintf(szSsmErrMsg, "H323 AudioCodecList config error : value is out of range!!\n");
            break;
        case H323_LOCALIP_ERROR:
            wsprintf(szSsmErrMsg, "H323 LocalIP config error : LocalIP can't resolved!!\n");
            break;
        case H323_START_LISTEN_ERROR:
            wsprintf(szSsmErrMsg, "H323 start Listen error : LocalIP or Localport unusable!!\n");
            break;
        case H323_GATEKEEPER_ERROR:
            wsprintf(szSsmErrMsg, "H323 gatekeeper error :can't discover a gk or gk is unusable or refused by gk,use \"ethereal\" for detail!\n");
            break;
        case H323_LOG_LEVEL_ERROR:
            wsprintf(szSsmErrMsg, "H323 LogLevel config error : value is out of range!!\n");
            break;
        default:
            wsprintf(szSsmErrMsg, " Unknown H323 stack init error!!\n");
            break;
        }

        return FALSE;
    }

    regTxIPDataTxToRtp(TRUE, (void *)H323_SendDataInRTP);

    regRxIPDataRxFromRtp(TRUE, (void *)H323_RcvDataFromRTP);
    HwRegCloseIPChanAck(TRUE, (void *)Sys_HwChClosed);
    InitializeCriticalSection(&csH323ChannelLock);
    InitializeCriticalSection(&csMapLock);
    InitializeCriticalSection(&csStateLock);
    nLogLevel = H323Dll.H323Dll_OnAppEvent(APP_GetLogLevel, 0, NULL, NULL);

    if (!H323_StartNetCheck())
    {
        wsprintf(szSsmErrMsg, " Start H323 NetCheck module error!!\n");
        return FALSE;
    }

    WriteLog(BASE_INFO, "===========================H323 Module Load Success!!===========================\n");

    return TRUE;
}

/*************************************************************************************************
 Uninstall H323 module and release resource.
*************************************************************************************************/
BOOL H323_unLoadModule(void)
{
    H323_StopNetCheck();
    Sleep(10);

    H323Dll.H323Dll_OnAppEvent(APP_UnLoadModule, 0, NULL, NULL);

    DeleteCriticalSection(&csH323ChannelLock);
    DeleteCriticalSection(&csMapLock);
    DeleteCriticalSection(&csStateLock);
    DeleteCriticalSection(&csLogLock);

    WriteLog(BASE_INFO, "===========================unLoad Synway H323 Module===========================\n");

    if (pLog)
        fclose(pLog);

    return TRUE;
}

/*************************************************************************************************
 Get a idle channel for application to dial out.
*************************************************************************************************/
int  H323_SearchIdleCh()
{
    int i, ch;
    PCH_INFO pCh;
    PCALL_OP p;

//+++start+++ added by jyp for SsmSearchIdleCallOutCh搜索失败(SC-876), (2008.4.28)

    if (!CheckH323Support())
    {
        return -1;
    }

//++++end++++ added by jyp for SsmSearchIdleCallOutCh搜索失败(SC-876), (2008.4.28)

    EnterCriticalSection(&csH323ChannelLock);

    for (i = 0; i < Cfg.nTotalBoards; i++)
    {
        if (getIPCardProtocType(i) != H323_PROTOC)
            continue;

        for (ch = 0; ch < Board[i].nMaxBoardCh; ch++)
        {
            pCh = &Board[i].pCh[ch];

            if (!ValidateAppCh(pCh->nAppCh)) continue;   //added by jyp for SC-1192, 2008-7-9

            p = pCh->pCallOp;

            if (pCh->pH323Token != NULL || p->wCallStep != S_CALL_STANDBY)
                continue;

            ChannelToNextStep(pCh, S_CALL_LOCKED);

            LeaveCriticalSection(&csH323ChannelLock);

            //12.25
            return pCh->nAppCh;
        }
    }

    LeaveCriticalSection(&csH323ChannelLock);

    return -1;
}

/*************************************************************************************************
 Dial out.
 Send a "setup" message to destination.
*************************************************************************************************/
int H323_MakeCall(PCH_INFO pCh, LPCSTR pcDestination)
{
    PCALL_OP p;

    if (!pCh)
    {
        //tmp for test
        PCH_INFO pIdleCh = GetH323IdleCh();

        if (!pIdleCh)
        {
            //已经没有空闲硬件通道了
            wsprintf(szSsmErrMsg, "no more idle h323 channels for dial !");
            return -1;
        }

        pCh = pIdleCh;
    }
    else
    {
        p = pCh->pCallOp;

        if (pCh->pH323Token || (p->wCallStep != S_CALL_STANDBY && p->wCallStep != S_CALL_LOCKED))
        {
            wsprintf(szSsmErrMsg, "the channel[%d] is using or unavailable!", pCh->nAppCh);
            return -1;
        }
    }

    EnterCriticalSection(&csMapLock);

    char token[100] = "\0";

    if (H323Dll.H323Dll_OnAppEvent(APP_MakeCall, 0, token, (LPSTR)pcDestination) == -1)
    {
        wsprintf(szSsmErrMsg, "channel[%d] Dial Error!", pCh->nAppCh);
        LeaveCriticalSection(&csMapLock);
        return -1;
    }

    pCh->pH323Token = _strdup((const char *)token);

    h323map[pCh->pH323Token] = pCh->nAppCh + 1;

    LeaveCriticalSection(&csMapLock);

    H323ChCallProc(pCh, E_APP_AUTODIAL);

    return 0;
}

/*************************************************************************************************
 Accept a incoming call .
*************************************************************************************************/
BOOL H323_AnswerCall(PCH_INFO pCh)
{
    if (!pCh /*|| !pCh->pH323Tokenwza2007.5.16*/)
        return FALSE;

    PCALL_OP p = pCh->pCallOp;

    switch (p->wCallStep)
    {
    case S_CALL_RINGING:

        H323ChCallProc(pCh, E_APP_PICKUP);

        if (H323Dll.H323Dll_OnAppEvent(APP_AnswerCall, 0, pCh->pH323Token, NULL) == -1)
        {
            wsprintf(szSsmErrMsg, "channel[%d] Answer Error!", pCh->nAppCh);
            return FALSE;
        }

        break;

    case S_CALL_STANDBY:
        H323ChCallProc(pCh, E_APP_PICKUP);
        break;
    default:
        wsprintf(szSsmErrMsg, "Warning: Pickup on State [%d]!", p->wCallStep);
        return FALSE;
    }

    return TRUE;
}

/*************************************************************************************************
 Finish a session or Refuse a incoming call .
*************************************************************************************************/
BOOL H323_DropCall(PCH_INFO pCh, int nCause)
{
    PCALL_OP p = pCh->pCallOp;
    char * token;

    switch (p->wCallStep)
    {
    case S_CALL_VOIP_DIALING:
    case S_CALL_WAIT_REMOTE_PICKUP:
    case S_CALL_TALKING:

        if (!pCh->pH323Token)
            return FALSE;

        token = _strdup(pCh->pH323Token);

        H323ChCallProc(pCh, E_APP_HANGUP);

        if (H323Dll.H323Dll_OnAppEvent(APP_DropCall, 0, token, NULL) == -1)
        {
            free(token);
            wsprintf(szSsmErrMsg, "H323Error:Hangup Call Error!");
            return FALSE;
        }

        free(token);

        break;
    case S_CALL_RINGING:

        if (!pCh->pH323Token)
            return FALSE;

        token = _strdup(pCh->pH323Token);

        H323ChCallProc(pCh, E_APP_HANGUP);

        if (H323Dll.H323Dll_OnAppEvent(APP_DropCall, 1, token, NULL) == -1)
        {
            free(token);
            wsprintf(szSsmErrMsg, "H323Error:Connetion Has Not Established!");
            return FALSE;
        }

        free(token);

        break;
    case S_CALL_LOCKED:
    case S_CALL_PENDING:
        H323ChCallProc(pCh, E_APP_HANGUP);
        break;
    default:
        WriteLog(WARNNING_INFO, "Warning :: Ch[%d] DropCall on state [%s]!\n", pCh->nAppCh, StatetoStr(p->wCallStep));
        wsprintf(szSsmErrMsg, " APP hangup on state %d!", p->wCallStep);
        return FALSE;
    }

    return TRUE;
}

int H323_GetCallerAddress(PCH_INFO pCh, LPSTR szCallerId)
{
    PCALL_OP p = pCh->pCallOp;

    if (!pCh->pH323Token || (p->wCallStep != S_CALL_TALKING && p->wCallStep != S_CALL_RINGING))
        return -1;

    strcpy(szCallerId, p->szRxCallerIdBuf);

    return p->nRxCallerIdLen;
}

int H323_SetTxCallerId(PCH_INFO pCh, LPCSTR szCallerId)
{
    PCALL_OP p = pCh->pCallOp;

    p->nTxCallerIdLen = strlen(szCallerId);
    strcpy(p->szTxCallerIdBuf, szCallerId);

    return p->nTxCallerIdLen;
}

int H323_GetTxCallerId(PCH_INFO pCh, LPSTR szTxCallerId)
{
    PCALL_OP p = pCh->pCallOp;

    strcpy(szTxCallerId, p->szTxCallerIdBuf);
    return strlen(szTxCallerId);
}

BOOL H323_SendDtmf(PCH_INFO pCh, LPCSTR pszDtmf)
{
    PCALL_OP p = pCh->pCallOp;

    if (!pCh->pH323Token || p->wCallStep != S_CALL_TALKING)
        return FALSE;

    if (H323Dll.H323Dll_OnAppEvent(APP_SendDtmf, 0, pCh->pH323Token, (LPSTR)pszDtmf) == -1)
    {
        wsprintf(szSsmErrMsg, "H323Error:Send DTMF Error!");
        return FALSE;
    }

    return TRUE;
}


BOOL H323_StopSendDtmf(PCH_INFO pCh)
{
    PCALL_OP p = pCh->pCallOp;

    if (!pCh->pH323Token || p->wCallStep != S_CALL_TALKING)
        return FALSE;

    if (H323Dll.H323Dll_OnAppEvent(APP_StopSendDtmf, 0, pCh->pH323Token, NULL) == -1)
        return FALSE;

    return TRUE;
}


int  H323_GetPhoNumStr(PCH_INFO pCh, LPSTR pszPhoNum)
{
    PCALL_OP p = pCh->pCallOp;
    strcpy(pszPhoNum, p->pcRxPhoNumBuf);
    return p->nRxPhoNumPos;
}

int WINAPI SsmH323SetCalleeId(int ch, LPSTR lpRxCallerId)
{
    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;

    strcpy(p->szH323CalleeNumBuf, lpRxCallerId);

    return 0;
}


int WINAPI SsmH323GetRemoteNumber(int ch, LPSTR lpRmNumber)
{
    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;

    if (!pCh->pH323Token || (p->wCallStep != S_CALL_TALKING && p->wCallStep != S_CALL_RINGING))
        return -1;

    if (p->nH323RemoteNumLen > 0)
    {
        strcpy(lpRmNumber, p->szH323RemoteNumBuf);
        return p->nH323RemoteNumLen;
    }

    return -1;
}

int  H323_GetUsingCoderType(PCH_INFO pCh)
{
    PCALL_OP p = pCh->pCallOp;

    if (!pCh->pH323Token || p->wCallStep != S_CALL_TALKING)
        return -1;

    return p->nH323UsingCoderType;
}

void H323_OnTimer(PCH_INFO pCh)
{
    PCALL_OP p = pCh->pCallOp;
    DWORD dw = p->wCallStep;

    switch (++p->dwTimeCnt)
    {
    case H323_TIME_2S:
    case H323_TIME_30S:
        break;
    case H323_TIME_60S:

        switch (p->wCallStep)
        {
        case  S_CALL_LOCKED:
            /*If a channel is not used when it has been searched and has been locked for 60 seconds,
            then the channel should go  back to "S_CALL_STANDBY" state .*/
            ChannelToNextStep(pCh, S_CALL_STANDBY);
            break;
        default :
            break;
        }

        break;

    default:
        break;
    }
}

char szLocalA[50];
char * GetLocalAddress()
{
    H323Dll.H323Dll_OnAppEvent(APP_GetLocalAddress, 0, szLocalA, NULL);
    return szLocalA;
}

char * WINAPI SsmH323GetCapability(int ch)
{
    H323Dll.H323Dll_OnAppEvent(APP_GetCapability, 0, szCap, NULL);
    return szCap;
}

int WINAPI SsmH323GetDtmfTxType(int ch)
{
    return  H323Dll.H323Dll_OnAppEvent(APP_GetDtmfTxType, 0, NULL, NULL);
}

int WINAPI SsmH323GetMinJitterDelay(int ch)
{
    return  H323Dll.H323Dll_OnAppEvent(APP_GetMinJitterDelay, 0, NULL, NULL);
}

int WINAPI SsmH323GetMaxJitterDelay(int ch)
{
    return  H323Dll.H323Dll_OnAppEvent(APP_GetMaxJitterDelay, 0, NULL, NULL);
}


//+++Start+++ add for looptest by wza ,07.04.05
int WINAPI SsmH323SetDtmfSendType(int nSendType)
{
    return H323Dll.H323Dll_OnAppEvent(APP_SetSendDtmfType, nSendType, NULL, NULL);
}


int WINAPI SsmH323SetCapaBility(int nCap)
{
    return H323Dll.H323Dll_OnAppEvent(APP_SetCapability, nCap, NULL, NULL);
    return 0;
}

//+++ End +++ add for looptest by wza ,07.04.05


/*************************************************************************************************
 Write by wsy for check net state.
*************************************************************************************************/
#ifdef _WIN32

BOOL VaildNetworkIsOk(LPCTSTR szIpAddress)
{
    DWORD    result = -1;
    char    szHostName[255] = {0};
    BOOL    bIsHostName = FALSE;
    char    loopaddr[] = "127.0.0.1";
    char    szIP[256] = {0};

    struct hostent  *phost;
    sockaddr_in   sa;

    if ((strncmp(szIpAddress, loopaddr, strlen(loopaddr)) == 0)
            || (strcmp(szIpAddress, "localhost") == 0))
        return TRUE;

#ifdef WIN32
    {
        WORD  wVersionRequested;
        WSADATA  wsaData;
        int   i;
        wVersionRequested = MAKEWORD(1, 1);
        i = WSAStartup(wVersionRequested, &wsaData);

        if (i != 0)
            return FALSE;
    }
#endif

    // 首先判断是否主机名
    if (!gethostname(szHostName, 255))
    {
        if (strcmp(szHostName, szIpAddress) == 0)
            bIsHostName = TRUE;
    }
    else
        return FALSE;

    // 获得主机上所有IP地址
    phost = gethostbyname(szHostName);

    if (NULL == phost)
        return   FALSE;

    for (int i = 0; phost->h_addr_list[i]; i++)
    {
        memcpy(&sa.sin_addr.s_addr,  phost->h_addr_list[i], phost->h_length);
        strcpy(szIP, inet_ntoa(sa.sin_addr));

        if ((strcmp(szIpAddress, "0.0.0.0") == 0 || bIsHostName == TRUE) && strncmp(szIP, loopaddr, strlen(loopaddr)) != 0)
        {
            return TRUE;
        }
        else
        {
            if (strcmp(szIP, szIpAddress) == 0)
            {

                return TRUE;
            }
        }
    }



    return FALSE;
}

// #include <iphlpapi.h>
//BOOL VaildNetworkIsOk(LPCTSTR szIpAddress)
//{
// PIP_ADAPTER_INFO pAdapterInfo, ptr;
// DWORD    dwRet = -1;
// ULONG    ulSize = 0;
// IP_ADDR_STRING*  lp = NULL;
// MIB_IFROW   IfRow;
// DWORD    ret = -1;
// char    szHostName[255] = {0};
// BOOL    bIsHostName = FALSE;
//
// char    loopaddr[] = "127.0.0";
// if((strncmp(szIpAddress, loopaddr, strlen(loopaddr)) == 0)
//  || (strcmp(szIpAddress, "localhost") == 0))
// {
//  return TRUE;
// }
//
// if(!gethostname(szHostName,255))
// {
//  if(strcmp(szHostName, szIpAddress) == 0)
//   bIsHostName = TRUE;
// }
//
// ulSize = sizeof(IP_ADAPTER_INFO);
// pAdapterInfo = (PIP_ADAPTER_INFO)malloc(ulSize);
// dwRet = GetAdaptersInfo(pAdapterInfo, &ulSize);
//
// if(dwRet == ERROR_BUFFER_OVERFLOW)
// {
//  free(pAdapterInfo);
//  pAdapterInfo = (PIP_ADAPTER_INFO)malloc(ulSize);
//  dwRet = GetAdaptersInfo(pAdapterInfo, &ulSize);
// }
//
// if(dwRet != ERROR_SUCCESS)
//  goto error;
//
// if(dwRet == ERROR_NO_DATA)
//  goto error;
//
// ptr = pAdapterInfo;
// while(ptr != NULL)
// {
//  lp = &ptr->IpAddressList;
//  while(lp != NULL)
//  {
//   if(strcmp(lp->IpAddress.String, szIpAddress) == 0 || strcmp(szIpAddress, "0.0.0.0") == 0 || (bIsHostName == TRUE))
//   {
//    IfRow.dwIndex = ptr->Index;
//    ret = GetIfEntry(&IfRow);
//    if(ret == NO_ERROR)
//    {
//     if(IfRow.dwOperStatus == MIB_IF_OPER_STATUS_CONNECTED || IfRow.dwOperStatus == MIB_IF_OPER_STATUS_OPERATIONAL)
//     {
//      free(pAdapterInfo);
//      return TRUE;
//     }
//    }
//   }
//   lp = lp->Next;
//  }
//  ptr = ptr->Next;
// }
//
//error:
// free(pAdapterInfo);
// return FALSE;
// }
#endif

#ifdef OS_UNIX
BOOL VaildNetworkIsOk(LPCTSTR szIpAddress)
{
    DWORD    result = -1;
    char    szHostName[255] = {0};
    BOOL    bIsHostName = FALSE;
    char    loopaddr[] = "127.0.0";
    char    szIP[256] = {0};

    struct hostent  *phost;
    sockaddr_in   sa;
    PIP_ADAPTER_INFO IPinfo, ptr;

    if ((strncmp(szIpAddress, loopaddr, strlen(loopaddr)) == 0)
            || (strcmp(szIpAddress, "localhost") == 0))
        return TRUE;


    int size = sizeof(IP_ADAPTER_INFO);

    int ret = GetAdaptersInfo(&IPinfo, &size);

    ptr = IPinfo;

    while (ptr != NULL)
    {
        ret = ptr->Status;

        if (ret == IFF_UP)
        {
            if (strcmp(ptr->IPStr, szIpAddress) == 0 ||
                    strcmp(szIpAddress, "0.0.0.0") == 0 ||
                    (bIsHostName == TRUE) && strncmp(ptr->IPStr, loopaddr, strlen(loopaddr)) != 0)
            {
                return TRUE;
            }
        }

        ptr = ptr->Next;
    }

    /*
     // 首先判断是否主机名
     if(!gethostname(szHostName, 255))
     {
      if(strcmp(szHostName, szIpAddress) == 0)
       bIsHostName = TRUE;
     }
     else
     {
      fprintf(stderr, "\n %s %d\n", __FUNCTION__, __LINE__);
      return FALSE;
     }
     // 获得主机上所有IP地址
      fprintf(stderr, "\n %s %d\n", __FUNCTION__, __LINE__);
     phost = gethostbyname(szHostName);
     if(NULL == phost)
      return   FALSE;

     fprintf(stderr, "\n %s %d\n", __FUNCTION__, __LINE__);
     for(int i = 0; phost->h_addr_list[i]; i++)
     {
      memcpy(&sa.sin_addr.s_addr,  phost->h_addr_list[i], phost->h_length);
      strcpy(szIP,inet_ntoa(sa.sin_addr));

      fprintf(stderr, "\n %s %d szIP:%s\n", __FUNCTION__, __LINE__, szIP);

      if((strcmp(szIpAddress, "0.0.0.0") == 0 || bIsHostName == TRUE) && strncmp(szIP, loopaddr, strlen(loopaddr)) != 0)
       return TRUE;
      else
       if(strcmp(szIP, szIpAddress) == 0)
        return TRUE;
     }
    */
    return FALSE;
}

#endif


/*************************************************************************************************
 Set channel state as "S_CALL_UNAVAILABLE" when monitor thread find net is broken
*************************************************************************************************/
void H323_NetBroken(void)
{
    int ch;
    PCH_INFO pCh;
    PCALL_OP p;

    for (int nBId = 0; nBId < Cfg.nTotalBoards; nBId++)
    {
        if (getIPCardProtocType(nBId) != H323_PROTOC)
            continue;

        for (ch = 0; ch < Board[nBId].nMaxBoardCh; ch++)
        {
            pCh = &Board[nBId].pCh[ch];
            p = pCh->pCallOp;

            if (p->wCallStep != S_CALL_UNAVAILABLE)
            {
                H323_DropCall(pCh, 0);
                ChannelToNextStep(pCh, S_CALL_UNAVAILABLE);
            }
        }
    }

    WriteLog(BASE_INFO, "H323_NetBroken!\n");
}

/*************************************************************************************************
 Restore channel state to "S_CALL_STANDBY" when monitor thread find net is ok.
*************************************************************************************************/
void H323_NetRestore(void)
{
    int ch;
    PCH_INFO pCh;
    PCALL_OP p;

    for (int nBId = 0; nBId < Cfg.nTotalBoards; nBId++)
    {
        if (getIPCardProtocType(nBId) != H323_PROTOC)
            continue;

        for (ch = 0; ch < Board[nBId].nMaxBoardCh; ch++)
        {
            pCh = &Board[nBId].pCh[ch];
            p = pCh->pCallOp;

            if (p->wCallStep == S_CALL_UNAVAILABLE)
                ChannelToNextStep(pCh, S_CALL_STANDBY);
        }
    }

    WriteLog(BASE_INFO, "H323_NetRestore!!!\n");
}

/*************************************************************************************************
 Net state monitor thread .
*************************************************************************************************/
DWORD WINAPI StartCheck(LPVOID lpParam)
{
    PSTR pLocalAddr = GetLocalAddress();

    for (;;)
    {
        if (VaildNetworkIsOk(pLocalAddr))
        {
            if (!bNetIsOK && ++nNetRestoreCount >= H323_NET_RSTORE_COUNT)
            {
                H323_NetRestore();
                nNetRestoreCount = 0;
                bNetIsOK = TRUE;
            }

            nNetFailedCount = 0;
        }
        else
        {

            if (bNetIsOK && ++nNetFailedCount >= H323_NET_BROKEN_COUNT)
            {
                H323_NetBroken();
                nNetFailedCount = 0;
                bNetIsOK = FALSE;
            }

            nNetRestoreCount = 0;
        }

        Sleep(200*1000);
    }

    return 0;
}

/*************************************************************************************************
 Create a thread to monitor net state.
*************************************************************************************************/
BOOL H323_StartNetCheck(void)
{
    DWORD dwThreadId;
#ifdef OS_UNIX
    pthread_attr_t hNet_thread_attr;
    pthread_attr_init(&hNet_thread_attr);
    pthread_attr_setschedpolicy(&hNet_thread_attr, SCHED_RR);
    hNetCheckThread = CreateThread(&hNet_thread_attr, 0, (LPV_LPV)StartCheck, NULL, 0, &dwThreadId);

    if (hNetCheckThread == 0)
#endif
#ifdef OS_MSWIN
        hNetCheckThread = CreateThread(NULL, 0, StartCheck, NULL, 0, &dwThreadId);

    if (hNetCheckThread == NULL)
#endif
        return FALSE;

    return TRUE;
}

/*************************************************************************************************
 Stop net state monitor thread .
*************************************************************************************************/
BOOL H323_StopNetCheck(void)
{
#ifdef OS_MSWIN
    TerminateThread(hNetCheckThread, 0);
    CloseHandle(hNetCheckThread);
#endif
#ifdef OS_UNIX
    pthread_join(hNetCheckThread, NULL);
#endif
    return TRUE;
}

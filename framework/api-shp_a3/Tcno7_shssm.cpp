#include "platform/compat.h"
#if defined(OS_MSWIN)
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <math.h>
#include <winbase.h>
#include <conio.h>
#include <time.h>
#include <process.h> //add by wangjiang for CPCI 2002.10.11
#endif

#define _SHSSM_CPP


#include "shssm.h"
#include "pcm.h"

#include "../ss7/server.impl-ss7server/TcpIp.h"
#include "MCMMN/Ss7Msu.h"
#include "../ss7/server.impl-ss7server/MsuQueue.h"

#include "tup.h"  //add by wangjiang for cPCI 2003.4.23

#include "Isup.h"  //added by ouyang for isup,2003.9.20

//--Global Variables defines-------------------

int nEventWorkMode = NO_EVENT;
MMRESULT wBoardClockTimer;
BOOL bHandleSs7 = FALSE;


extern BOOL bAutoHandleTup;

extern BOOL bAutoHandleIsup;//added by ouyang for isup,2003.9.20

extern BOOL CheckSs7Support();
extern BOOL StartSs7Handler(LPSTR fnShConfig);
extern void CloseSs7Handler();
extern void Ss7OnTimer8s();
extern void CloseSs7Api();
extern void OpenSs7Api();
extern BOOL PrepareCloseSs7Client();
extern BOOL CheckCloseSs7Client();

extern BOOL QueryHandleTUP();
extern BOOL InitTup(LPSTR lpstrCfgFile, WORD wTimer);
extern BOOL CloseTup();
extern void TupOnTimer();
extern BOOL CloseTupApi();
extern BOOL OpenTupApi();
extern BOOL PrepareCloseTUP();

//extern void TupCallProcInit(PCH_INFO pCh); //masked by wangjiang for cPCI 2003.4.23
//extern void TupCallProcInit(PCH_INFO pCh, BOOL bFirstTime); //add by wangjiang for cPCI 2003.4.23
extern void TupCallProcInit(PCIC_INFO pCic, BOOL bFirstTime); //add by wangjiang for cPCI 2003.4.23

extern BOOL TupApiIsOpen();
extern void InitIsupCallProc(PISUPCIC_INFO p);//added by xxb, for new no voice res circuit,2005.07.28

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@ INITIALIZATION OPERATION  @@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
// BOOL HwInitBoard(int nBId, int nSysIntTime, int nIntNo, BOOL bOpenClock, LPSTR szCfgFile);
// void HwCloseBoard(int nBId)
// int HwIsr(int nBId)
// int HwGetMaxCh(int nBId)
// void HwGetErrMsg(int nBId, LPSTR errmsg)
// int HwGetBoardType(int nBId)
// int HwGetChType(int nBId, int nBCh)
// int HwGetCodecType(int nBId, int nBCh)
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

#ifdef OS_MSWIN
extern int WINAPI ShgClose();
BOOL WINAPI DllMain(HANDLE hModule, DWORD dwReason, LPVOID lpReserved)
{
    LPVOID lpvData;
	BOOL fIgnore;
	HANDLE hMapObject = NULL;

    switch (dwReason)
	{
	// The DLL is loading due to process 
    // initialization or a call to LoadLibrary. 
		
	case DLL_PROCESS_ATTACH: 
		
		// Allocate a TLS index.
		
		if ((tlsindex_szDbgApi = TlsAlloc()) == TLS_OUT_OF_INDEXES) 
			return FALSE; 
		if ((tlsindex_szDbgApi0 = TlsAlloc()) == TLS_OUT_OF_INDEXES) 
			return FALSE; 
		if ((tlsindex_DbgApiCh = TlsAlloc()) == TLS_OUT_OF_INDEXES) 
			return FALSE; 
		
		// No break: Initialize the index for first thread.
		
        // The attached process creates a new thread. 
		
	case DLL_THREAD_ATTACH: 
		
		// Initialize the TLS index for this thread.
		
		lpvData = (LPVOID) LocalAlloc(LPTR, 1000); 
		if (lpvData != NULL) 
			fIgnore = TlsSetValue(tlsindex_szDbgApi, lpvData); 
		lpvData = (LPVOID) LocalAlloc(LPTR, 300); 
		if (lpvData != NULL) 
			fIgnore = TlsSetValue(tlsindex_szDbgApi0, lpvData); 
		lpvData = (LPVOID) LocalAlloc(LPTR, sizeof(int)); 
		if (lpvData != NULL) 
			fIgnore = TlsSetValue(tlsindex_DbgApiCh, lpvData); 
		break; 
	case DLL_THREAD_DETACH:
		// Release the allocated memory for this thread.
 
        lpvData = TlsGetValue(tlsindex_szDbgApi); 
        if (lpvData != NULL) 
			LocalFree((HLOCAL) lpvData); 
		lpvData = TlsGetValue(tlsindex_szDbgApi0); 
        if (lpvData != NULL) 
			LocalFree((HLOCAL) lpvData); 
		lpvData = TlsGetValue(tlsindex_DbgApiCh); 
        if (lpvData != NULL) 
			LocalFree((HLOCAL) lpvData); 
		break;
		
	case DLL_PROCESS_DETACH:
		
		if (IsSsmLoaded()) ShgClose();

		lpvData = TlsGetValue(tlsindex_szDbgApi); 
        if (lpvData != NULL) 
			LocalFree((HLOCAL) lpvData); 
		lpvData = TlsGetValue(tlsindex_szDbgApi0); 
        if (lpvData != NULL) 
			LocalFree((HLOCAL) lpvData); 
		lpvData = TlsGetValue(tlsindex_DbgApiCh); 
        if (lpvData != NULL) 
			LocalFree((HLOCAL) lpvData); 

		TlsFree(tlsindex_szDbgApi); 
		TlsFree(tlsindex_szDbgApi0); 
		TlsFree(tlsindex_DbgApiCh); 
		break;
		
	default:
		break;
	}   

    return true;
}

#endif

void SetAutoDialResult(PCH_INFO pCh, WORD wDialResult)
{
    PCALL_OP p = pCh->pCallOp;
    p->wAutoDialResult = wDialResult;

// fprintf(stderr , "\n %s  %d \n", __FUNCTION__, __LINE__);

    if (NO_EVENT != nEventWorkMode)  //added by xxb,for 事件驱动,2004.05.14
    {
        EventFilter(E_PROC_AutoDial, pCh->nAppCh, p->wAutoDialResult);
    }

// fprintf(stderr , "\n %s  %d \n", __FUNCTION__, __LINE__);
}

BOOL HwQueryOp(int nBId, int nBCh, int nQueryType)
{
    return FALSE;
}

VOID CALLBACK BoardClock(UINT uID, UINT uMsg, DWORD dwUser, DWORD dw1, DWORD dw2)
{
    if (bHandleSs7)
    {
        EnterCriticalSection(&csSs7APILock);
        Ss7OnTimer8s();

        if (bAutoHandleTup) TupOnTimer();

        if (bAutoHandleIsup) IsupOnTimer();//added by ouyang for isup,2003.9.20

        LeaveCriticalSection(&csSs7APILock);
    }

}



//Description:
// This function do following:
//RETURN:
// FALSE: initialization failed
// TRUE: initialization succeeds
BOOL StartSsm(LPCSTR fnShConfig)
{
    int i;
    char fnCfg[MAX_PATH] = "";

    memset(&Cfg, 0, sizeof(SYS_CONFIG));
    memset(&Board[0], 0, sizeof(BOARD_INFO)*MAX_BOARD);


    if (!CheckConfigFile(fnShConfig, "UserNo7.ini", fnCfg)) return FALSE;

    if (!ReadShConfigFile(fnCfg)) return FALSE;

    InitializeCriticalSection(&csThreadLock); // appended by cxg for 坐席振铃.深圳海力邦, 2002.04.26

    for (i = 0; i < Cfg.nTotalBoards; i++)
    {
        Board[i].nMaxBoardCh   = nMaxPcm * 32;
    }

    if (!AllocSsmMem())
    {
        wErrorCode = C_ERROR_INIT_FAILURE;
        return FALSE;
    }

    if (!InitPcmLinkOp(fnCfg))
    {
        FreeSsmMem();
        wErrorCode = C_ERROR_INIT_FAILURE;
        return FALSE;
    }

    if (!ReadAppChList(fnCfg))
    {
        FreeSsmMem();
        wErrorCode = C_ERROR_INIT_FAILURE;
        return FALSE;
    }

    if ((bHandleSs7 = CheckSs7Support()) == TRUE)
    {
        InitializeCriticalSection(&csSs7APILock);

        if (!StartSs7Handler(fnCfg))
        {
            DeleteCriticalSection(&csSs7APILock);
            FreeAppChInfoMem();
            FreeSsmMem();
            wErrorCode = C_ERROR_INIT_FAILURE;
            return FALSE;
        }

        if (bAutoHandleTup == TRUE)
        {
            if (!InitTup(fnCfg, 8))
            {
                DeleteCriticalSection(&csSs7APILock);

                if (bHandleSs7) CloseSs7Handler();

                FreeAppChInfoMem();

                FreeSsmMem();

                wErrorCode = C_ERROR_INIT_FAILURE;

                return FALSE;
            }
        }

        //++Start++added by ouyang for isup,2003.9.20
        if (bAutoHandleIsup == TRUE)
        {
            if (!InitIsup(fnCfg))
            {
                CloseTup();
                DeleteCriticalSection(&csSs7APILock);

                if (bHandleSs7) CloseSs7Handler();

                FreeAppChInfoMem();

                FreeSsmMem();

                wErrorCode = C_ERROR_INIT_FAILURE;

                return FALSE;
            }
        }

        //++End++added by ouyang for isup,2003.9.20
    }

    //InitCallProc(); //masked by wangjiang for cPCI 2003.4.23
    InitCallProc(-1); //add by wangjiang for cPCI 2003.4.23




#ifdef OS_MSWIN
    wBoardClockTimer = timeSetEvent(8, 1, (LPTIMECALLBACK)BoardClock, 0, TIME_PERIODIC); //modify by yy for 64 bit sc-3970

#elif defined(OS_UNIX)
    wBoardClockTimer = timeSetEvent(8, 1, (void*)BoardClock, 0, TIME_PERIODIC);

#endif



    if (bHandleSs7)
    {
        if (bAutoHandleTup) OpenTupApi();

        if (bAutoHandleIsup)OpenIsupApi();//added by ouyang for isup,2003.9.20

        OpenSs7Api();
    }

    return TRUE;
}


void CloseSsm()
{
    int  n;
    BOOL bWaitCloseSs7Flag = FALSE;

    if (bHandleSs7)
    {
        if (bAutoHandleTup) CloseTupApi();

        if (bAutoHandleIsup) CloseIsupApi();//added by ouyang for isup,2003.9.20

        CloseSs7Api();

        if (bAutoHandleTup) PrepareCloseTUP();

        bWaitCloseSs7Flag = PrepareCloseSs7Client();
    }


    for (n = 0; n < 50; n++)
    {
        Sleep(20);

        if (bWaitCloseSs7Flag && CheckCloseSs7Client())
            bWaitCloseSs7Flag = FALSE;

        if (!bWaitCloseSs7Flag) break;
    }

    //added by ouyang 2002.10.15
// Sleep(100);

    if (wBoardClockTimer) timeKillEvent(wBoardClockTimer);

    DeleteCriticalSection(&csThreadLock); // appended by cxg for 坐席振铃.深圳海力邦, 2002.04.26

    Sleep(20); //add by wangjiang 2002.6.9

    if (bHandleSs7)
    {
        if (bAutoHandleTup) CloseTup();

        CloseSs7Handler();

        DeleteCriticalSection(&csSs7APILock);
    }

    FreeAppChInfoMem();

    FreeSsmMem();
}

void GetLastErrMsg(LPSTR szErrMsgBuf)
{
    strcpy(szErrMsgBuf, szSsmErrMsg);
}


//RETURN:
// 0: C_ERROR_INIT_FAILURE,
// 1: C_ERROR_SSMAPI_UNOPENED,
// 2: C_ERROR_INVALID_APPCH,
// 3: C_ERROR_UNSUPPORTED_OP,
// 4: C_ERROR_INDEX_UNOPENED,
// 5: C_ERROR_INVALID_BUSCH,
// 6: C_ERROR_OP_UNOPENED,
// 7: C_ERROR_INVALID_FORMAT,
// 8: C_ERROR_INVALID_PARAMETER,
// 9: C_ERROR_FILEOP_FAILURE,
// 10: C_ERROR_MEMORY_FAILURE,
// 11: C_ERROR_RESOURCE_USEUP,
// 12: C_ERROR_SYSTEM,


//FUNCTION:
// This function tries to find out the valid configuration file name with full path.
// If lpstrSrc is empty(or null), a default configruation file in windows directory is
// used. If lpstrSrc is with full path(that is, a ":" char is found), this function
// make no changes to lpstrSrc, otherwise lpstrSrc is appended to a string with
// current directory.
//INPUT:
// lpstrSrc: source configuration file to check
// lpcstrDefault: default configuration file name
// lpstrActual: the actual configuration file name with full path
//RETURN:
// FALSE: specified file not found
// TRUE: specified file is found, and the actual file name is in "lpstrActual"
BOOL CheckConfigFile(LPCSTR lpstrSrc, LPCSTR lpcstrDefault, LPSTR lpstrActual)
{
#ifdef OS_MSWIN

    if (lstrlen(lpstrSrc) == 0)
    {
        GetWindowsDirectory(lpstrActual, MAX_PATH);
        lstrcat(lpstrActual, "\\");
        lstrcat(lpstrActual, lpcstrDefault);
    }
    else
    {
        if (strchr(lpstrSrc, ':')) lstrcpy(lpstrActual, lpstrSrc);
        else
        {
            GetCurrentDirectory(MAX_PATH, lpstrActual);
            lstrcat(lpstrActual, "\\");
            lstrcat(lpstrActual, lpstrSrc);
        }
    }

#elif defined(OS_UNIX)
    if (lstrlen(lpstrSrc) == 0)
        sprintf(lpstrActual, "%s", lpcstrDefault);
    else
        sprintf(lpstrActual, "%s", lpstrSrc);

#endif

    HANDLE hFile = CreateFile(lpstrActual, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);

    if (hFile == INVALID_HANDLE_VALUE)
    {
        wsprintf(szSsmErrMsg, "Init error: Configuration file not found! FileName=%s", lpstrActual);
        wErrorCode = C_ERROR_INIT_FAILURE;
        return FALSE;
    }

    CloseHandle(hFile);

    return TRUE;
}

BOOL ReadShConfigFile(LPSTR lpFile)
{
    LPCTSTR lpSec;
    char strRead[51];
    int n1;

    //----------------------------------------------------------
    //------------------[DebugView] section------------------
    //----------------------------------------------------------
    lpSec = "DebugView";
    Cfg.bApiDbg                     = (BOOL) GetPrivateProfileInt(lpSec, "EnableDebugAPI", 0, lpFile);

    //----------------------------------------------------------
    //------------------[SystemConfig] section------------------
    //----------------------------------------------------------
    lpSec = "SystemConfig";
    wsprintf(szSsmErrMsg, "Can not Start ShCti-driver! config-file error: \n\n%s\n[%s]\n", lpFile, lpSec);

    Cfg.nTotalBoards = 1;
    Cfg.nSysIntTime  = 8;
    nMaxPcm          =  GetPrivateProfileInt(lpSec, "TotalPcm", 0, lpFile);

    GetPrivateProfileString(lpSec, "DefaultPcmLinkStatus", "0x0000", strRead, 30, lpFile);
    sscanf(strRead, "%x", &n1);
    wDefaultPcmLinkStatus = (WORD)n1;

    szSsmErrMsg[0] = '\0'; // zgy
    return TRUE;
}

//return:
// FALSE: loading AppCh list Ini file failed
// TRUE: loading AppCh list Ini file succeed
int ReadAppChList(LPSTR fnShConfig)
{
    int ch, k;
    LPCTSTR lpSec;
    char strRead[51], lpKey[50], szTmp[300], szErrReason[100];

    lpSec = "AppChToPcmTsTable";

    wsprintf(szTmp, "Can not Start ShCti-driver! config-file error: \n\n%s\n[%s]\n", fnShConfig, lpSec);
    strcpy(lpKey, "TotalAppCh");
    Cfg.nMaxAppCh = (int) GetPrivateProfileInt(lpSec, lpKey, 0, fnShConfig);

    if (Cfg.nMaxAppCh <= 0 || Cfg.nMaxAppCh > 20000)
    {
        wErrorCode = C_ERROR_INIT_FAILURE;
        wsprintf(szErrReason, "\"%s=%d\"  parameter out of range!", lpKey, Cfg.nMaxAppCh);
        strcat(szTmp, szErrReason);
        strcpy(szSsmErrMsg, szTmp);
        return FALSE;
    }

    if (!AllocAppChInfoMem()) return FALSE;

    ch = 0;

    while (ch < Cfg.nMaxAppCh)
    {
        wsprintf(lpKey, "AppCh[%d]", ch);
        GetPrivateProfileString(lpSec, lpKey, "-1,-1", strRead, 30, fnShConfig);

        if (strstr(strRead, "..") != NULL)
        {
            int bid, bch, nstart, nend, nStartCh;
            sscanf(strRead, "%d,%d..%d", &bid, &nstart, &nend); //pcm :st_begin-st_end

            if (nstart > nend)
            {
                wErrorCode = C_ERROR_INIT_FAILURE;
                wsprintf(szErrReason, "\"%s=%s\"  parameter out of range!", lpKey, strRead);
                strcat(szTmp, szErrReason);
                strcpy(szSsmErrMsg, szTmp);
                FreeAppChInfoMem();
                return FALSE;
            }

            nStartCh = ch;

            for (k = nstart; k <= nend; k++)
            {
                if (ch + k - nstart >= Cfg.nMaxAppCh)
                {
                    wErrorCode = C_ERROR_INIT_FAILURE;
                    wsprintf(szErrReason, "\"%s=%s\"  total channels out of range!", lpKey, strRead);
                    strcat(szTmp, szErrReason);
                    strcpy(szSsmErrMsg, szTmp);
                    FreeAppChInfoMem();
                    return FALSE;
                }

                pAppCh[ch+k-nstart].nBId = 0;

                pAppCh[ch+k-nstart].nBCh = k + bid * 32;

                pAppCh[ch+k-nstart].nTs  = k;
                pAppCh[ch+k-nstart].nBPcm = bid;
                pAppCh[ch+k-nstart].nLogicPcm = bid;

                PcmInfo[bid].dwSTUsed |= 1 << k;
            }

            ch += nend - nstart + 1;

            for (k = nStartCh + 1; k < ch; k++)
            {
                wsprintf(lpKey, "AppCh[%d]", k);
                GetPrivateProfileString(lpSec, lpKey, "-1,-1", strRead, 30, fnShConfig);
                sscanf(strRead, "%d,%d", &bid, &bch);

                if (bid != -1 && bch != -1)
                {
                    wErrorCode = C_ERROR_INIT_FAILURE;
                    wsprintf(szErrReason, "\"%s=%s\"  re-defined channel number!", lpKey, strRead);
                    strcat(szTmp, szErrReason);
                    strcpy(szSsmErrMsg, szTmp);
                    FreeAppChInfoMem();
                    return FALSE;
                }
            }
        }
        else
        {
            //sscanf(strRead,"%d,%d",&pAppCh[ch].nBId,&pAppCh[ch].nBCh);
            sscanf(strRead, "%d,%d", &pAppCh[ch].nBPcm, &pAppCh[ch].nTs);

            PcmInfo[pAppCh[ch].nBPcm].dwSTUsed |= 1 << pAppCh[ch].nTs;
            pAppCh[ch].nBId = 0;
            pAppCh[ch].nBCh = pAppCh[ch].nTs + pAppCh[ch].nBPcm * 32;
            pAppCh[ch].nLogicPcm = pAppCh[ch].nBPcm;

            ch++;
        }
    }


    //Validate mapping of AppCh to BoardId:BoardCh

    int bid, bch;

    for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
    {
        bid = pAppCh[ch].nBId;
        bch = pAppCh[ch].nBCh;

        if (bid == -1 && bch == -1)
            continue;

        if (bid < 0 || bid >= Cfg.nTotalBoards)
        {
            wErrorCode = C_ERROR_INIT_FAILURE;
            wsprintf(szErrReason, "AppCh[%d]=%d,%d  can't find associated hardware channel!", ch, bid, bch);
            strcat(szTmp, szErrReason);
            strcpy(szSsmErrMsg, szTmp);
            FreeAppChInfoMem();
            return FALSE;
        }

        if (bch < 0 || bch >= Board[bid].nMaxBoardCh)
        {
            wErrorCode = C_ERROR_INIT_FAILURE;
            wsprintf(szErrReason, "AppCh[%d]=%d,%d Maxch=%d can't find associated hardware-channel!", ch, bid, bch, Board[bid].nMaxBoardCh);
            strcat(szTmp, szErrReason);
            strcpy(szSsmErrMsg, szTmp);
            FreeAppChInfoMem();
            return FALSE;
        }

        pAppCh[ch].nState = APPCH_USABLE;
    }

    //check if repeated BoardId:BoardCh exists
    int TotUsableAppCh = 0;

    for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
    {
        for (k = 0; k < Cfg.nMaxAppCh; k++)
        {
            if (k == ch) continue;

            if (pAppCh[k].nBId == pAppCh[ch].nBId && pAppCh[k].nBCh == pAppCh[ch].nBCh)
            {
                wErrorCode = C_ERROR_INIT_FAILURE;
                wsprintf(szErrReason, "AppCh[%d]=%d,%d and AppCh[%d]=%d,%d  duplicated channel-definition!", ch, pAppCh[ch].nBId, pAppCh[ch].nBCh, k, pAppCh[k].nBId, pAppCh[k].nBCh);
                strcat(szTmp, szErrReason);
                strcpy(szSsmErrMsg, szTmp);
                FreeAppChInfoMem();
                return FALSE;
            }
        }

        TotUsableAppCh++;
    }

    if (TotUsableAppCh == 0)
    {
        wErrorCode = C_ERROR_INIT_FAILURE;
        strcat(szTmp, "No usable hardware-channel!");
        strcpy(szSsmErrMsg, szTmp);
        FreeAppChInfoMem();
        return FALSE;
    }

    PCH_INFO pCh;

    for (ch = 0; ch < Cfg.nMaxAppCh; ch++)
    {
        pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
        pCh->nAppCh = ch;
    }


    for (k = 0; k < nMaxPcm; k++)
    {
        PPCM_INFO p = &PcmInfo[k];

        if (p->dwSTUsed == 0) continue;

        int  begin = 0;

        int end = 0;

        int b = 0;

        WORD *pw;

        while (b < 32)
        {
            if (p->dwSTUsed & (1 << b))
            {
                if (begin == 0)
                {
                    begin = b;
                    end = b;
                }
                else end = b;
            }
            else
            {
                if (begin)
                {
                    p->wStBeginRange[p->wBeginRangeCnt] = begin;
                    p->wStBeginRange[p->wBeginRangeCnt] <<= 8;
                    p->wStBeginRange[p->wBeginRangeCnt] |= end - begin;
                    begin = 0;
                    end = 0;
                    p->wBeginRangeCnt++;
                }
            }

            b++;
        }

        if (begin)
        {
            pw = &p->wStBeginRange[p->wBeginRangeCnt];

            if (p->wStBeginRange[p->wBeginRangeCnt]) pw++;

            *pw = begin;

            *pw <<= 8;

            *pw |= end - begin;

            p->wBeginRangeCnt++;
        }
    }

    return TRUE;
}

//FUNCTION:
// validate channel number specified by application
//INPUT:
// ch:   channel number supplied by application (AppCh)
//RETURN:
BOOL ValidateAppCh(int ch)
{
    APIDEBUG_PROLOG();
	if (Cfg.nMaxAppCh == 0)
    {
        wsprintf(szSsmErrMsg, "Error channel number! No AppCh defined!");
        wErrorCode = C_ERROR_INVALID_APPCH;

        if (Cfg.bApiDbg)
        {
            wsprintf(szDbgApi0, "return=ERROR: Ch=%d not defined!", ch);
            strcat(szDbgApi, szDbgApi0);
            //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
            OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
        }

        return FALSE;
    }

    if (ch < 0 || ch >= Cfg.nMaxAppCh)
    {
        wsprintf(szSsmErrMsg, "Channel number out of range! AppCh=%d", ch);
        wErrorCode = C_ERROR_INVALID_APPCH;

        if (Cfg.bApiDbg)
        {
            wsprintf(szDbgApi0, "return=ERROR: Ch=%d out of range!", ch);
            strcat(szDbgApi, szDbgApi0);
            //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
            OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
        }

        return FALSE;
    }

    if (pAppCh[ch].nState == APPCH_UNDEFINED)
    {
        wsprintf(szSsmErrMsg, "Undefined channel number! AppCh=%d", ch);
        wErrorCode = C_ERROR_INVALID_APPCH;

        if (Cfg.bApiDbg)
        {
            wsprintf(szDbgApi0, "return=ERROR: Ch=%d not defined!", ch);
            strcat(szDbgApi, szDbgApi0);
            //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
            OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
        }

        return FALSE;
    }
    else if (pAppCh[ch].nState == APPCH_INIT_ERROR)
    {
        wsprintf(szSsmErrMsg, "Channel number is not usable! AppCh=%d", ch);
        wErrorCode = C_ERROR_INVALID_APPCH;

        if (Cfg.bApiDbg)
        {
            wsprintf(szDbgApi0, "return=ERROR: Ch=%d uninitialized!", ch);
            strcat(szDbgApi, szDbgApi0);
            //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
            OutputDbgviewMsg(ch, szDbgApi);  //added by xxh for write api to log, 2006.12.14
        }

        return FALSE;
    }

    return TRUE;
}



//calculate total channels in system, not including boards that are not initialized
int GetTotUsableBoardCh()
{
    int i, TotalBoardCh = 0;

    for (i = 0; i < Cfg.nTotalBoards; i++)
    {
        TotalBoardCh += Board[i].nMaxBoardCh;
    }

    return TotalBoardCh;
}

BOOL AllocChInfoMem()
{
    int i, ch, TotalBoardCh;
    PCH_INFO pCh;

    Cfg.pChInfoDot = (PCH_INFO) GlobalAlloc(GPTR, sizeof(CH_INFO) * GetTotUsableBoardCh());

    if (Cfg.pChInfoDot == NULL)
    {
        wErrorCode = C_ERROR_MEMORY_FAILURE;
        wsprintf(szSsmErrMsg, "Init error: Allocating ch-info-memory failed!");
        return FALSE;
    }

    for (i = 0, TotalBoardCh = 0; i < Cfg.nTotalBoards; i++)
    {
        Board[i].pCh = Cfg.pChInfoDot + TotalBoardCh;
        TotalBoardCh += Board[i].nMaxBoardCh;

        for (ch = 0; ch < Board[i].nMaxBoardCh; ch++)
        {
            pCh = &Board[i].pCh[ch];

            pCh->nAppCh = -1;
            pCh->nBId = i;
            pCh->nBCh = ch;
            pCh->nHwChType = TUP_CH;//缺省为TUP

            pCh->nSsmGetCallerId = -100;
			pCh->nSsmGetCallerIdA = -100;
            pCh->nGetCallerId = -100;

            pCh->nSsmChkAutoDial = -100;
            pCh->nSsmGetAutoDialFailureReason = -100;
            pCh->nSsmGetBlockReason = -100;
            pCh->dwSsmQueryLocalChBlockState = 0XFFFFFFFF;
            pCh->nSsmGetRemoteChBlockStatus = -100;
            pCh->nSsmGetChState = -100;
            pCh->lSsmGetChStateKeepTime = -100L;
            pCh->nSsmGetPendingReason = -100;
            pCh->nSsmGetPhoNumLen = -100;
            pCh->nSsmGetPhoNumStr = -100;
            pCh->nSsmGetAutoSendKBFlag = -100;
            pCh->nSsmGetTxCallerId = -100;
            pCh->nSsmGetKB = -100;


            pCh->wCicIndex =   0xffff; //added by ouyang for spy,2003.7.28
        }

    }

    return TRUE;
}

void FreeChInfoMem()
{
    if (Cfg.pChInfoDot != NULL)
    {
        Cfg.pChInfoDot = (PCH_INFO) GlobalFree((HGLOBAL)Cfg.pChInfoDot);
    }
}





BOOL AllocAppChInfoMem()
{
    pAppCh = (PAPP_CH) GlobalAlloc(GPTR, sizeof(APP_CH) * Cfg.nMaxAppCh);

    if (pAppCh == NULL)
    {
        wErrorCode = C_ERROR_MEMORY_FAILURE;
        wsprintf(szSsmErrMsg, "Init error: Allocating AppChList memory! MaxAppCh=%d", Cfg.nMaxAppCh);
        return FALSE;
    }

    return TRUE;
}

void FreeAppChInfoMem()
{
    if (pAppCh != NULL)
    {
        pAppCh = (PAPP_CH) GlobalFree((HGLOBAL)pAppCh);
    }
}

BOOL AllocSsmMem()
{
    //allocate memory for ch-info struct and initialize the pCh variable
    if (!AllocChInfoMem())
    {
        return FALSE;
    }

    return TRUE;
}



void FreeSsmMem()
{
    FreeChInfoMem();
}



int IsSsmLoaded()
{
#ifdef OS_UNIX
    // Appended by zgy in 11.30.2001 // begin
    bIsSsmLoaded = get_shm_value(ISSSMLOADED);

    if (bIsSsmLoaded < 0)
    {
        wErrorCode = C_ERROR_INIT_FAILURE;
        wsprintf(szSsmErrMsg, "Init error: Create (linux)shm failed!");
    }

    // Appended by zgy in 11.30.2001 // end
#endif
    if (bIsSsmLoaded)
    {
        wErrorCode = C_ERROR_INIT_FAILURE;
        wsprintf(szSsmErrMsg, "Init error: Driver already loaded!");
    }

    return bIsSsmLoaded;
}

void SetSsmLoadedFlag(BOOL bFlag)
{
    bIsSsmLoaded = bFlag;
#ifdef OS_UNIX
    // Appended by zgy in 11.30.2001 // begin
    set_shm_value(ISSSMLOADED, bIsSsmLoaded);
    // Appended by zgy in 11.30.2001 // end
#endif
}



void OpenSsmApi(BOOL bFlag)
{
    bOpenSsmAPI = bFlag;
}

BOOL SsmApiIsOpen()
{
    if (bOpenSsmAPI == FALSE)
    {
        wErrorCode = C_ERROR_SSMAPI_UNOPENED;
        wsprintf(szSsmErrMsg, "Fata error: API call disabled!");

        APIDEBUG_PROLOG();
		if (Cfg.bApiDbg)
        {
            wsprintf(szDbgApi0, "return=ERROR: API not open yet!");
            strcat(szDbgApi, szDbgApi0);
            //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
            OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
        }
    }

    return bOpenSsmAPI;
}


BOOL QueryOpGetCallerId(PCH_INFO pCh, BOOL bShowErrMsg)
{
    return TRUE;
}

void ClearCallerId(PCH_INFO pCh)
{
    PCALL_OP p = pCh->pCallOp;

    p->nRxCallerIdLen = 0;
}

void ClearCallerIdEx(PCH_INFO pCh)
{
    PCALL_OP p = pCh->pCallOp;

    p->nRxCallerIdLenEx = 0;
}

int FetchCallerId(PCH_INFO pCh, LPSTR szCallerId)
{
    int i, nRxCallerIdLen; // appended by xxb,2002.6.12
    PCALL_OP p = pCh->pCallOp;

    /*
    if(p->nRxCallerIdLen == 0) return 0;
    strcpy(szCallerId, p->szRxCallerIdBuf);
    return p->nRxCallerIdLen;
    */ // masked by xxb,2002.6.12

    // appended by xxb,2002.6.12 begin

    if (p->nRxCallerIdLen == 0)
    {
        szCallerId[0] = '\0'; // appended by cxg,2002.08.23
        return 0;
    }

    nRxCallerIdLen = 0;

    for (i = 0; i < p->nRxCallerIdLen; i++)
    {
        if (isprint(p->szRxCallerIdBuf[i])) // output printable character
            szCallerId[nRxCallerIdLen++] = p->szRxCallerIdBuf[i];
    }

    szCallerId[nRxCallerIdLen] = '\0';

    return nRxCallerIdLen;
    // appended by xxb,2002.6.12 end
}


//+++start+++ added by xxh for Write api to log, 2006.12.19
void DVApiShowError(int ch)
{
    APIDEBUG_PROLOG();
	wsprintf(szDbgApi0, "return=ERROR: %s", szSsmErrMsg);
    strcat(szDbgApi, szDbgApi0);
    OutputDbgviewMsg(ch, szDbgApi);
}

void DVApiShowOK(int ch)
{
    APIDEBUG_PROLOG();
	strcat(szDbgApi, "return=OK");
    OutputDbgviewMsg(ch, szDbgApi);
}

void DVApiShowINT(int ch, int nResult)
{
    APIDEBUG_PROLOG();
	wsprintf(szDbgApi0, "return=%d", nResult);
    strcat(szDbgApi, szDbgApi0);
    OutputDbgviewMsg(ch, szDbgApi);
}

void DVApiShowDWORD(int ch, DWORD dwResult)
{
    APIDEBUG_PROLOG();
	wsprintf(szDbgApi0, "return=%ld", dwResult);
    strcat(szDbgApi, szDbgApi0);
    OutputDbgviewMsg(ch, szDbgApi);
}

//+++End+++  added by xxh for Write api to log, 2006.12.19

void DVApiShowError()
{
    APIDEBUG_PROLOG();
	wsprintf(szDbgApi0, "return=ERROR: %s", szSsmErrMsg);
    strcat(szDbgApi, szDbgApi0);
    //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
    OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
}

void DVApiShowOK()
{
    APIDEBUG_PROLOG();
	strcat(szDbgApi, "return=OK");
    //OutputDebugString(szDbgApi);  //masked by xxh for write api to log, 2006.12.14
    OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
}

void DVApiShowINT(int nResult)
{
    APIDEBUG_PROLOG();
	wsprintf(szDbgApi0, "return=%d", nResult);
    strcat(szDbgApi, szDbgApi0);
    //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
    OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
}

void DVApiShowDWORD(DWORD dwResult)
{
    APIDEBUG_PROLOG();
	wsprintf(szDbgApi0, "return=%ld", dwResult);
    strcat(szDbgApi, szDbgApi0);
    //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
    OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
}

void InitCallProc(int nBId) //add by wangjiang for cPCI 2003.4.23
{
    PCH_INFO pCh;
    PCALL_OP p;

    for (int i = 0; i < Cfg.nTotalBoards; i++)
    {

        for (int ch = 0; ch < Board[i].nMaxBoardCh; ch++)
        {
            pCh = &Board[i].pCh[ch];

            switch (pCh->nHwChType)
            {
            case TUP_CH:

                if (0xffff != pCh->wCicIndex)
                {
                    pCh->pCallOp = &(TupCfg.pCicInfo + pCh->wCicIndex)->CallOp;
                    TupCallProcInit(TupCfg.pCicInfo + pCh->wCicIndex, 1);
                }
                else
                {
                    pCh->pCallOp = &pCh->CallOp;
                }

                break;

            case ISUP_CH:
                IsupCallProcInit(pCh, 1);
                pCh->pCallOp = &(IsupCfg.pCicInfo + pCh->wCicIndex)->CallOp;
                break;

            default:
                pCh->pCallOp = &pCh->CallOp;
                break;
            }

            p = pCh->pCallOp;

            memset(p->szAutoDialBuf, 0, AutoDialBUFSIZE);
            p->nTxPhoNumPos = 0;
            p->nTxPhoNumLen = 0;

            memset(p->pcRxPhoNumBuf, 0, RxPhoNumBUFSIZE);
            p->nRxPhoNumPos = 0;
            memset(p->pcRx1stPhoNumBuf, 0, RxPhoNumBUFSIZE);//added by xxb,2002.5.17
            p->nRx1stPhoNumPos = 0;//added by xxb,2002.5.17

            p->nMaxRxPhoNumLen = 0;

            memset(p->szRxCallerIdBuf, 0, RxCallerIdBUFSIZE);
            p->nRxCallerIdPos = 0;
            p->nRxCallerIdLen = 0;

            memset(p->szRxCallerIdExBuf, 0, RxCallerIdExBUFSIZE);
            p->nRxCallerIdWaitTime = 0;
            p->nRxOldCallerIdLenEx = 0;

            p->wAutoDialResult = DIAL_STANDBY;
            p->dwTimeCnt = 0L;
            p->bPickup = FALSE;
        }
    }

    //+++begin+++ added by xxb, for new no voice res circuit,2005.07.28
    // new no voice res circuit.
    PISUPCIC_INFO pCic;

    for (pCic = IsupCfg.pCicInfo; pCic < IsupCfg.pCicInfo + IsupCfg.wMaxCic; pCic++)
    {
        InitIsupCallProc(pCic);
    }//+++end+++ added by xxb, for new no voice res circuit,2005.07.28
}

WORD GetErrCode()
{
    return wErrorCode;
}

BOOL ValidateBdState(int nBId)
{
    return TRUE;
}

int GetChState(PCH_INFO pCh)
{

    PCALL_OP p = pCh->pCallOp;
    return p->wCallStep;
}

LPSTR ChStateToS(int nState, LPSTR s)
{
    switch (nState)
    {
    case S_CALL_STANDBY :    wsprintf(s,"S_CALL_STANDBY");  break;
    case S_CALL_PICKUPED:    wsprintf(s,"S_CALL_PICKUPED");  break;
    case S_CALL_RINGING :    wsprintf(s,"S_CALL_RINGING");  break;
    case S_CALL_TALKING :    wsprintf(s,"S_CALL_TALKING");  break;

    case S_CALL_ANALOG_WAITDIALTONE  : wsprintf(s,"S_CALL_ANALOG_WAITDIALTONE"); break;
    case S_CALL_ANALOG_TXPHONUM   : wsprintf(s,"S_CALL_ANALOG_TXPHONUM");  break;
    case S_CALL_ANALOG_WAITDIALRESULT: wsprintf(s,"S_CALL_ANALOG_WAITDIALRESULT"); break;

    case S_CALL_PENDING:    wsprintf(s,"S_CALL_PENDING");    break;
    case S_CALL_OFFLINE:    wsprintf(s,"S_CALL_OFFLINE");    break;
    case S_CALL_WAIT_REMOTE_PICKUP:  wsprintf(s,"S_CALL_WAIT_REMOTE_PICKUP"); break;
    case S_CALL_UNAVAILABLE:   wsprintf(s,"S_CALL_UNAVAILABLE");   break;
    case S_CALL_LOCKED:     wsprintf(s,"S_CALL_LOCKED");    break;

    case S_CALL_LocalBlock:    wsprintf(s,"S_CALL_LocalBlock");   break;
    case S_CALL_RemoteBlock:   wsprintf(s,"S_CALL_RemoteBlock");   break;

    case S_CALL_Ss1InWaitPhoNum  :  wsprintf(s,"S_CALL_Ss1InWaitPhoNum  ");  break;
    case S_CALL_Ss1InWaitFwdStop :  wsprintf(s,"S_CALL_Ss1InWaitFwdStop ");  break;
    case S_CALL_Ss1InWaitCallerID:  wsprintf(s,"S_CALL_Ss1InWaitCallerID");  break;
    case S_CALL_Ss1InWaitKD      :  wsprintf(s,"S_CALL_Ss1InWaitKD      ");  break;
    case S_CALL_Ss1InWaitKDStop  :  wsprintf(s,"S_CALL_Ss1InWaitKDStop  ");  break;
    case S_CALL_SS1_SAYIDLE      :  wsprintf(s,"S_CALL_SS1_SAYIDLE      ");  break;
    case S_CALL_SS1WaitIdleCAS   :  wsprintf(s,"S_CALL_SS1WaitIdleCAS   ");  break;
    case S_CALL_SS1PhoNumHoldup  :  wsprintf(s,"S_CALL_SS1PhoNumHoldup");  break;
    case S_CALL_Ss1InWaitStopSendA3p: wsprintf(s,"S_CALL_Ss1InWaitStopSendA3p"); break;

    case S_CALL_Ss1OutWaitBwdAck      : wsprintf(s,"S_CALL_Ss1OutWaitBwdAck      "); break;
    case S_CALL_Ss1OutTxPhoNum        : wsprintf(s,"S_CALL_Ss1OutTxPhoNum        "); break;
    case S_CALL_Ss1OutWaitAppendPhoNum: wsprintf(s,"S_CALL_Ss1OutWaitAppendPhoNum"); break;
    case S_CALL_Ss1OutDetectA3p       : wsprintf(s,"S_CALL_Ss1OutDetectA3p");   break;
    case S_CALL_Ss1OutTxCallerID      : wsprintf(s,"S_CALL_Ss1OutTxCallerID      "); break;
    case S_CALL_Ss1OutWaitKB          : wsprintf(s,"S_CALL_Ss1OutWaitKB          "); break;

    case S_FAX_ROUND   :    wsprintf(s,"S_FAX_ROUND");  break;
    case S_FAX_PhaseA  :    wsprintf(s,"S_FAX_PhaseA");  break;
    case S_FAX_PhaseB  :    wsprintf(s,"S_FAX_PhaseB");  break;
    case S_FAX_SendDCS :    wsprintf(s,"S_FAX_SendDCS"); break;
    case S_FAX_Train   :    wsprintf(s,"S_FAX_Train");  break;
    case S_FAX_PhaseC  :    wsprintf(s,"S_FAX_PhaseC");  break;
    case S_FAX_PhaseD  :    wsprintf(s,"S_FAX_PhaseD");  break;
    case S_FAX_NextPage:    wsprintf(s,"S_FAX_NextPage"); break;
    case S_FAX_AllSent :    wsprintf(s,"S_FAX_AllSent"); break;
    case S_FAX_PhaseE  :    wsprintf(s,"S_FAX_PhaseE");  break;
    case S_FAX_Reset   :    wsprintf(s,"S_FAX_Reset");  break;
    case S_FAX_Init    :    wsprintf(s,"S_FAX_Init");  break;
    case S_FAX_RcvDCS  :    wsprintf(s,"S_FAX_RcvDCS");  break;
    case S_FAX_SendFTT :    wsprintf(s,"S_FAX_SendFTT"); break;
    case S_FAX_SendCFR :    wsprintf(s,"S_FAX_SendCFR"); break;

    case S_TUP_WaitPcmReset:   wsprintf(s,"S_TUP_WaitPcmReset"); break;
    case S_TUP_WaitSAM:     wsprintf(s,"S_TUP_WaitSAM");  break;
    case S_TUP_WaitGSM:     wsprintf(s,"S_TUP_WaitGSM");  break;
    case S_TUP_WaitCLF:     wsprintf(s,"S_TUP_WaitCLF");  break;
    case S_TUP_WaitPrefix:    wsprintf(s,"S_TUP_WaitPrefix");  break;
    case S_TUP_WaitDialAnswer:   wsprintf(s,"S_TUP_WaitDialAnswer"); break;
    case S_TUP_WaitRLG:     wsprintf(s,"S_TUP_WaitRLG");  break;

    default:       wsprintf(s,"???"); break;
    }

    return s;
}

//+++start+++ added by xxh for write api to log, 2006.9.21

void GetEventName(PCHAR sz, WORD wEventID)
{
    switch (wEventID)
    {
    case E_PROC_Recognize:  sprintf(sz, "E_PROC_Recognize"); break; //0x0001 //语音识别结束事件
    case E_CHG_ISDNStatus:  sprintf(sz, "E_CHG_ISDNStatus"); break; //0x0002 //ISDN底层状态改变事件
    case E_RCV_Ss7Msu:   sprintf(sz, "E_RCV_Ss7Msu");  break; //0x0003 //SS7 MSU接收通知事件
    case E_CHG_Mtp3State:  sprintf(sz, "E_CHG_Mtp3State");  break; //0x0004 //Mtp3状态改变事件
    case E_CHG_FaxPages:  sprintf(sz, "E_CHG_FaxPages");  break; //0x0006 //传真接收/发送页结束事件
    case E_PROC_FaxEnd:   sprintf(sz, "E_PROC_FaxEnd");  break; //0x0007 //传真结束事件
    case E_CHG_PcmLinkStatus: sprintf(sz, "E_CHG_PcmLinkStatus"); break; //0x0008 //PCM线路同步状态改变事件
    case E_CHG_LineVoltage:  sprintf(sz, "E_CHG_LineVoltage"); break; //0x0009 //录音通道线路电压变化事件
    case E_RCV_CAS:    sprintf(sz, "E_RCV_CAS");   break; //0x000A //接收到的CAS值有变化
    case E_RCV_R2:    sprintf(sz, "E_RCV_R2");   break; //0x000B //收到新的R2 值
    case E_PROC_WaitDTMF:  sprintf(sz, "E_PROC_WaitDTMF");  break; //0x000C //WaitDTMF任务结束事件
    case E_CHG_RcvDTMF:   sprintf(sz, "E_CHG_RcvDTMF");  break; //0x000D
    case E_PROC_SendDTMF:  sprintf(sz, "E_PROC_SendDTMF");  break; //0x000E //发送DTMF任务结束事件
    case E_PROC_SendFlash:  sprintf(sz, "E_PROC_SendFlash"); break; //0x000F //发送闪断任务结束事件
    case E_PROC_PlayEnd:  sprintf(sz, "E_PROC_PlayEnd");  break; //0x0010 //放音任务结束
    case E_PROC_PlayFile:  sprintf(sz, "E_PROC_PlayFile");  break; //0x0011 //文件放音进程指示
    case E_PROC_PlayFileList: sprintf(sz, "E_PROC_PlayFileList"); break; //0x0012 //文件列表放音进程指示
    case E_PROC_PlayMem:  sprintf(sz, "E_PROC_PlayMem");  break; //0x0013 //内存放音进程指示
    case E_PROC_RecordEnd:  sprintf(sz, "E_PROC_RecordEnd"); break; //0x0014 //录音任务结束
    case E_PROC_RecordFile:  sprintf(sz, "E_PROC_RecordFile"); break; //0x0015 //文件录音任务进展指示
    case E_PROC_RecordMem:  sprintf(sz, "E_PROC_RecordMem"); break; //0x0016 //内存录音任务进展指示
    case E_PROC_SendFSK:  sprintf(sz, "E_PROC_SendFSK");  break; //0x0017 //发送FSK任务结束事件
    case E_PROC_RcvFSK:   sprintf(sz, "E_PROC_RcvFSK");  break; //0x0018 //RcvFSK任务结束
    case E_CHG_ChState:   sprintf(sz, "E_CHG_ChState");  break; //0x0019 //通道状态发生变化
    case E_PROC_AutoDial:  sprintf(sz, "E_PROC_AutoDial");  break; //0x001A //AutoDial任务有进展
    case E_CHG_RemoteChBlock: sprintf(sz, "E_CHG_RemoteChBlock"); break; //0x001B
    case E_CHG_RemotePCMBlock: sprintf(sz, "E_CHG_RemotePCMBlock");break; //0x001C
    case E_SYS_ActualPickup: sprintf(sz, "E_SYS_ActualPickup"); break; //0x001D //外线通道实际摘机
    case E_CHG_RingFlag:  sprintf(sz, "E_CHG_RingFlag");  break; //0x001E //铃流电平变化
    case E_CHG_RingCount:  sprintf(sz, "E_CHG_RingCount");  break; //0x002F //振铃计数变化
    case E_CHG_CIDExBuf:  sprintf(sz, "E_CHG_CIDExBuf");  break; //0x0020 //CID扩展接收缓冲区变化
    case E_CHG_RxPhoNumBuf:  sprintf(sz, "E_CHG_RxPhoNumBuf"); break; //0x0021 //被叫号码接收缓冲区变化
    case E_CHG_PolarRvrsCount: sprintf(sz, "E_CHG_PolarRvrsCount");break; //0x0022 //外线通道极性反转
    case E_SYS_RemotePickup: sprintf(sz, "E_CHG_PolarRvrsCount");break; //0x0023 //模拟电话线相对能量算法检测被叫摘机
    case E_CHG_FlashCount:  sprintf(sz, "E_CHG_FlashCount"); break; //0x0024 //flash计数发生变化
    case E_CHG_HookState:  sprintf(sz, "E_CHG_HookState");  break; //0x0025 //Hook状态发生变化
    case E_CHG_ToneAnalyze:  sprintf(sz, "E_CHG_ToneAnalyze"); break; //0x0026 //信号音分析结果变化事件
    case E_OverallEnergy:  sprintf(sz, "E_OverallEnergy");  break; //0x0027
    case E_CHG_OvrlEnrgLevel: sprintf(sz, "E_CHG_OvrlEnrgLevel"); break; //0x0028 //全频能量标识输出事件
    case E_CHG_BusyTone:  sprintf(sz, "E_CHG_BusyTone");  break; //0x0029 //忙音计数变化事件
    case E_CHG_BusyToneEx:  sprintf(sz, "E_CHG_BusyToneEx"); break; //0x002A //松散忙音变化
    case E_CHG_VocFxFlag:  sprintf(sz, "E_CHG_VocFxFlag");  break; //0x002B //单音频信号音电平变化
    case E_CHG_ToneValue:  sprintf(sz, "E_CHG_ToneValue");  break; //0x002C //信号音电平变化
    case E_CHG_RingEchoToneTime:sprintf(sz, "E_CHG_RingEchoToneTime");break; //0x002D
    case E_CHG_PeakFrq:   sprintf(sz, "E_CHG_PeakFrq");  break; //0x002E //PeakFrq有变化
    case E_SYS_BargeIn:   sprintf(sz, "E_SYS_BargeIn");  break; //0x003F //检测到BargeIn
    case E_SYS_NoSound:   sprintf(sz, "E_SYS_NoSound");  break; //0x0030 //检测到NoSound
    case E_SYS_TIMEOUT:   sprintf(sz, "E_SYS_TIMEOUT");  break; //0x0031 //定时器事件
    case E_CHG_SpyState:  sprintf(sz, "E_CHG_SpyState");  break; //0x0032 //被监控电路的接续状态通知事件
    case E_CHG_SpyLinkStatus: sprintf(sz, "E_CHG_SpyLinkStatus"); break; //0x0033 //被监控的PCM链路状态通知事件
    case E_RCV_DTR_AUDIO:  sprintf(sz, "E_RCV_DTR_AUDIO");  break; //0x0034 //语音通道开关事件
    case E_RCV_DTR_HOOK:  sprintf(sz, "E_RCV_DTR_HOOK");  break; //0x0035 //摘挂机事件
    case E_RCV_DTR_LAMP:  sprintf(sz, "E_RCV_DTR_LAMP");  break; //0x0036 //灯状态变化事件
    case E_RCV_DTR_FKEY:  sprintf(sz, "E_RCV_DTR_FKEY");  break; //0x0037 //Function Key 事件
    case E_RCV_DTR_DKEY:  sprintf(sz, "E_RCV_DTR_DKEY");  break; //0x0038 //Dial Key 事件
    case E_RCV_DTR_VOX:   sprintf(sz, "E_RCV_DTR_VOX");  break; //0x0039 //VOX开关事件
    case E_RCV_DTR_DISPLAY:  sprintf(sz, "E_RCV_DTR_DISPLAY"); break; //0x003a //显示事件
    case E_RCV_DTR_DIRECTION: sprintf(sz, "E_RCV_DTR_DIRECTION"); break; //0x003b //呼叫方向事件
    case E_RCV_DTR_RING:  sprintf(sz, "E_RCV_DTR_RING");  break; //0x003c //振铃事件  //added by yxh for Siemens, 2005.03.07
    case E_CHG_CICRxPhoNumBuf: sprintf(sz, "E_CHG_CICRxPhoNumBuf");break;
    case E_CHG_CICState:  sprintf(sz, "E_CHG_CICState");  break;
    case E_PROC_CICAutoDial: sprintf(sz, "E_PROC_CICAutoDial"); break;
    case E_RCV_Ss7IsupUtuinf: sprintf(sz, "E_RCV_Ss7IsupUtuinf"); break; //0x0040
    case E_CHG_Mtp2Status:  sprintf(sz, "E_CHG_Mtp2Status"); break; //0041
    case E_RCV_Ss7IsupCpg:  sprintf(sz, "E_RCV_Ss7IsupCpg"); break; //0x0048  //呼叫进展 //added by gaoliang for SC-1300 客户希望我方驱动提供一个驱动收到cpg消息的事件2008/07/10
    case E_CHG_RcvMF:   sprintf(sz, "E_CHG_RcvMF");  break; //0x0052//add by cy for sc-5976 at 2011-3-15
    case E_RCV_SS7Mtp2Msu:  sprintf(sz, "E_RCV_SS7Mtp2Msu"); break; //0x0052  //呼叫进展 //added by gaoliang for SC-1300 客户希望我方驱动提供一个驱动收到cpg消息的事件2008/07/10
	case E_Ss7_L2ToL3_IND:  sprintf(sz, "E_Ss7_L2ToL3_IND"); break;
    }
}

void CloseLog()
{
    if (Cfg.hApiLog != INVALID_HANDLE_VALUE)
    {
        CloseHandle(Cfg.hApiLog);
        Cfg.hApiLog = INVALID_HANDLE_VALUE;
    }
}

BOOL WriteEventToLog(WORD  wEvent, int nReference, DWORD dwParam)
{
    char szBuf[100];
    char szEvent[40];
    GetEventName(szEvent, wEvent);
    sprintf(szBuf, "Event:%22s(0x%x) Ref:0x%x Param:0x%x", szEvent, wEvent, nReference, dwParam);
    WriteApiMsgToLog(szBuf);
    return 1;
}

BOOL OutputDbgviewMsg(PCHAR p)
{
    if (Cfg.bApiDbg == OUTPUT_API_TO_LOG || Cfg.bApiDbg == OUTPUT_MSG_API_TO_LOG)
        WriteApiMsgToLog(p);
    else if (Cfg.bApiDbg == OUTPUT_API_TO_DEBUGVIEW || Cfg.bApiDbg == OUTPUT_MSG_API_TO_DEBUGVIEW)
        OutputDebugString(p);

    return TRUE;
}

BOOL OutputDbgviewMsg(int ch,  PCHAR p)
{
    if ((ch >= Cfg.nChStart || Cfg.nChStart == -1) &&
            (ch <= Cfg.nChEnd || Cfg.nChEnd == -1))
    {
        if (Cfg.bApiDbg == OUTPUT_API_TO_LOG || Cfg.bApiDbg == OUTPUT_MSG_API_TO_LOG)
            WriteApiMsgToLog(p);
        else if (Cfg.bApiDbg == OUTPUT_API_TO_DEBUGVIEW || Cfg.bApiDbg == OUTPUT_MSG_API_TO_DEBUGVIEW)
            OutputDebugString(p);
    }

    return TRUE;
}

BOOL WriteApiMsgToLog(PCHAR p)
{
    char szFile[50];
    SYSTEMTIME time;
    char szBuf[1000];
    DWORD dwWrite;

    GetLocalTime(&time);
    sprintf(szBuf, "%d-%d %d:%d:%d %s \r\n", time.wMonth, time.wDay, time.wHour, time.wMinute, time.wSecond, p);

    if (Cfg.hApiLog == INVALID_HANDLE_VALUE)
    {
        Cfg.wDay = time.wDay;
        sprintf(szFile, "ShLog%d.log", time.wDay);
        Cfg.hApiLog = CreateFile(szFile, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, 0, NULL);

        if (Cfg.hApiLog == INVALID_HANDLE_VALUE)
        {
            DeleteFile(szFile);
            return FALSE;
        }
    }
    else
    {
        if (Cfg.wDay != time.wDay)
        {
            Cfg.wDay = time.wDay;
            sprintf(szFile, "ShLog%d.log", time.wDay);
            CloseHandle(Cfg.hApiLog);
            Cfg.hApiLog = CreateFile(szFile, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, CREATE_ALWAYS, 0, NULL);

            if (Cfg.hApiLog == INVALID_HANDLE_VALUE)
            {
                DeleteFile(szFile);
                return FALSE;
            }
        }
    }

    WriteFile(Cfg.hApiLog, szBuf, strlen(szBuf), &dwWrite, NULL);

    return TRUE;
}

//+++End+++  added by xxh for write api to log, 2006.9.21

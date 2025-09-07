/**************************************************************************************************
 Copyright @2006-2007, Hangzhou Synway Information Engineering Co.,Ltd , R&D and tech department.
 All rights reserved.

 file name : h323.cpp
 summary   : use h323dll to implement synway H323 function, export api for A3.

 modify record:
 1. create by wza 2006.09.19
**************************************************************************************************/

#ifndef __H323_SSM_H__
#define __H323_SSM_H__


typedef void (WINAPI* LPF_H323RegOnEvent)(LPVOID, LPVOID);
typedef int (WINAPI* LPF_OnAppEvent)(int, int, PSTR, PSTR);
typedef int (WINAPI* LPF_H323SendDataInRTP)(DWORD, int, BYTE *, int);
typedef int (WINAPI* LPF_H323RcvDataFromRTP)(DWORD, int, BYTE *, int);


typedef struct tagH323_DLL
{
    char  szDllFile[MAX_PATH];
    HINSTANCE hDll;
    LPF_H323RegOnEvent  H323Dll_RegOnEvent;
    LPF_OnAppEvent   H323Dll_OnAppEvent;
    LPF_H323SendDataInRTP H323Dll_H323SendDataInRTP;
    LPF_H323RcvDataFromRTP H323Dll_H323RcvDataFromRTP;
}H323_DLL, *PH323_DLL;

extern H323_DLL H323Dll;

typedef struct tagCH_INFO CH_INFO, *PCH_INFO;

BOOL LoadH323Dll(void);
BOOL FreeH323Dll(void);
BOOL GetH323InitProcAddr(void);
BOOL H323_LoadModule(LPSTR lpCfg);
BOOL H323_unLoadModule(void);
int  H323_SearchIdleCh();
void H323_InitCallProc(PCH_INFO pCh, BOOL bFirstTime);
int  H323_MakeCall(PCH_INFO pCh, LPCSTR pcDestination);
BOOL H323_AnswerCall(PCH_INFO pCh);
BOOL H323_DropCall(PCH_INFO pCh, int nCause);
int  H323_GetCallerAddress(PCH_INFO pCh, LPSTR szCallerId);
int  H323_SetTxCallerId(PCH_INFO pCh, LPCSTR szCallerId);
int  H323_GetTxCallerId(PCH_INFO pCh, LPSTR szTxCallerId);
int  H323_GetPhoNumStr(PCH_INFO pCh, LPSTR pszPhoNum);
BOOL H323_SendDtmf(PCH_INFO pCh, LPCSTR pszDtmf);
BOOL H323_StopSendDtmf(PCH_INFO pCh);
void H323_OnTimer(PCH_INFO pCh);
void H323_NetBroken(void);
void H323_NetRestore(void);

BOOL H323_StartNetCheck(void);
BOOL H323_StopNetCheck(void);
char * GetLocalAddress();
int  H323_GetUsingCoderType(PCH_INFO pCh);

#endif

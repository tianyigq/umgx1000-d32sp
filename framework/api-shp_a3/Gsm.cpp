#include "platform/compat.h"

#if defined(OS_MSWIN)
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#endif

#define _GSM_CPP
#include "Gsm.h"

HINSTANCE hinstDll;

typedef int (__stdcall *LPFGSM_I_IpCpCdWI)(int, char *, char *, ULONG, int, BOOL, BOOL);
typedef BOOL (__stdcall *LPFGSM_B_V)(void);
typedef int (__stdcall *LPFGSM_I_I)(int);
typedef int (__stdcall *LPFGSM_I_IpCpCpCpdWdWI)(int, char *, char *, char *, ULONG *, ULONG, int, BOOL, BOOL);//modify by cy 2011-1-20 for sc-5812

BOOL LoadGsmDll(LPSTR errmsg)
{
#ifdef OS_MSWIN
    hinstDll = GetModuleHandle("mAcmCvt");

    if (hinstDll == NULL)
    {
        hinstDll = LoadLibrary("mAcmCvt");

        if (hinstDll == NULL)
        {
            //wsprintf(errmsg,"ShCti驱动程序启动失败：无法加载mAcmCvt.dll%!"); //masked by wangjiang for 不再输出中文错误信息 2003.9.1
            wsprintf(errmsg, "Initialization failed while loading mAcmCvt.dll!"); //add by wangjiang for 不再输出中文错误信息 2003.9.1
            return FALSE;
        }
    }

    pfnDeCompressBlock = (LPFGSM_I_IpCpCdWI)GetProcAddress(hinstDll, "DeCompressBlock");

    if (pfnDeCompressBlock == NULL)
    {
        wsprintf(errmsg, "Init error: \"DeCompressBlock()\" not found! DLL=mAcmCvt.dll!");
        return FALSE;
    }

    pfnCompressBlock = (LPFGSM_I_IpCpCpCpdWdWI)GetProcAddress(hinstDll, "CompressBlock");

    if (pfnCompressBlock == NULL)
    {
        wsprintf(errmsg, "Init error: \"CompressBlock()\" not found! DLL=mAcmCvt.dll!");
        return FALSE;
    }

    pfnStreamCvtInit = (LPFGSM_I_I)GetProcAddress(hinstDll, "StreamCvtInit");

    if (pfnStreamCvtInit == NULL)
    {
        wsprintf(errmsg, "Init error: \"StreamCvtInit()\" not found! DLL=mAcmCvt.dll!");
        return FALSE;
    }

	//add by cy begin for sc-5749 2010.12.23
	pfnSetMP3CodecSpd = (LPFGSM_I_I)GetProcAddress(hinstDll, "SetMP3CodecSpd");

    if (pfnSetMP3CodecSpd == NULL)
    {
        wsprintf(errmsg, "Init error: \"SetMP3CodecSpd()\" not found! DLL=mAcmCvt.dll!");
        return FALSE;
    }
	//add by cy end for sc-5749 2010.12.23
	
    pfnWorkEnd = (LPFGSM_B_V)GetProcAddress(hinstDll, "WorkEnd");

    if (pfnWorkEnd == NULL)
    {
        wsprintf(errmsg, "Init error: \"WorkEnd()\" not found! DLL=mAcmCvt.dll!");
        return FALSE;
    }

    return TRUE;

#elif defined(OS_UNIX)
    return FALSE;
#endif
}


extern BOOL g_bGsmDllLoaded; //add by pgy for ATP-24A GSM DLL load.

BOOL FreeGsmDll(LPSTR errmsg)
{
    if (hinstDll != NULL)
        FreeLibrary(hinstDll);

	g_bGsmDllLoaded=FALSE;
    return TRUE;
}
//+++START+++maskd by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
/*
void DebugMsg(LPTSTR lpszMessage, ...)
{
#ifdef OS_MSWIN
    va_list VAList;
    TCHAR   szMsgBuf[1024];

    // Pass the variable parameters to vsprintf to be formated.
    va_start(VAList, lpszMessage);
    vsprintf(szMsgBuf, lpszMessage, VAList);
    va_end(VAList);


    OutputDebugString(szMsgBuf);
#elif defined(OS_UNIX)
    va_list VAList;
    char   szMsgBuf[1024];

    // Pass the variable parameters to vsprintf to be formated.
    va_start(VAList, lpszMessage);
    vsprintf(szMsgBuf, lpszMessage, VAList);
    va_end(VAList);


    OutputDebugString(szMsgBuf);
#endif
}
*/
//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

/*
 * Copyright (c) 2002,杭州三汇数字信息技术有限公司语音开发部
 * All rights reserved.
 *
 * 文件名称：IbmRecognize.cpp
 * 摘    要：语音识别引擎ShReco.dll的加载和释放, 输出函数.
    Ssm层语音识别API函数.
 *
 * 当前版本：3.4.00
 * 作    者：徐兴标
 * 完成日期：2002年4月18日
*/
#include "platform/compat.h"
#if defined(OS_MSWIN)
#include <windows.h>
#endif

#include "shssm.h"
#include "hwdll.h"
#include "Gsm.h"

#define _IBMRECOGNIZE_CPP
#include "IbmRecognize.h"

HINSTANCE hIbmRecognizeDll;

typedef int (__stdcall *LPFVVT_I_I)(int);
typedef int (__stdcall *LPFVVT_I_III)(int, int, int);
typedef int (__stdcall *LPFVVT_I_pCII)(char *, int, int);

typedef int (__stdcall *LPFVVT_I_IpCIpCpC)(int, char *, int, char *, char *);
typedef int (__stdcall *LPFVVT_I_pCIpCpC)(char *, int, char *, char *);
typedef int (__stdcall *LPFVVT_I_IpC)(int *, char *);

typedef void (__stdcall *LPFVVT_V_V)();
typedef void (__stdcall *LPFVVT_V_I)(int);
typedef void (__stdcall *LPFVVT_V_II)(int, int);
typedef void (__stdcall *LPFVVT_V_III)(int, int, int);


BOOL LoadRecognizeDll(LPSTR errmsg)
{
#ifdef OS_MSWIN
    hIbmRecognizeDll = GetModuleHandle("ShReco");

    if (hIbmRecognizeDll == NULL)
    {
        hIbmRecognizeDll = LoadLibrary("ShReco");

        if (hIbmRecognizeDll == NULL)
        {
            //wsprintf(errmsg,"ShCti驱动程序启动失败：无法加载ShReco.dll%!"); //masked by wangjiang for 不再输出中文错误信息 2003.9.1
            wsprintf(errmsg, "Initialization failed while loading ShReco.dll!"); //add by wangjiang for 不再输出中文错误信息 2003.9.1
            return FALSE;
        }
    }

    //int (WINAPI *pfnStartSendData)(int channo,int bytes,int grammarid);
    pfnStartSendData = (LPFVVT_I_III)GetProcAddress(hIbmRecognizeDll, "StartSendData");

    if (pfnStartSendData == NULL)
    {
        wsprintf(errmsg, "Init error: \"StartSendData()\" not found! DLL=ShReco.dll!");
        FreeLibrary(hIbmRecognizeDll);
        hIbmRecognizeDll = NULL;
        return FALSE;
    }

    //int (WINAPI *pfnSendData)(LPSTR buf,int cbsize,int channo);
    pfnSendData = (LPFVVT_I_pCII)GetProcAddress(hIbmRecognizeDll, "SendData");

    if (pfnSendData == NULL)
    {
        wsprintf(errmsg, "Init error: \"SendData()\" not found! DLL=ShReco.dll!");
        FreeLibrary(hIbmRecognizeDll);
        hIbmRecognizeDll = NULL;
        return FALSE;
    }

    //int (WINAPI *pfnGetRcount)(int channo);
    pfnGetRcount = (LPFVVT_I_I)GetProcAddress(hIbmRecognizeDll, "GetRcount");

    if (pfnGetRcount == NULL)
    {
        wsprintf(errmsg, "Init error: \"GetRcount()\" not found! DLL=ShReco.dll!");
        FreeLibrary(hIbmRecognizeDll);
        hIbmRecognizeDll = NULL;
        return FALSE;
    }

    //int (WINAPI *pfnGetSens)(int channo);
    pfnGetSens = (LPFVVT_I_I)GetProcAddress(hIbmRecognizeDll, "GetSens");

    if (pfnGetSens == NULL)
    {
        wsprintf(errmsg, "Init error: \"GetSens()\" not found! DLL=ShReco.dll!");
        FreeLibrary(hIbmRecognizeDll);
        hIbmRecognizeDll = NULL;
        return FALSE;
    }

    //int (WINAPI *pfnGetNStatus)(int id,LPSTR Result,int channo,LPSTR score,LPSTR index);
    pfnGetNStatus = (LPFVVT_I_IpCIpCpC)GetProcAddress(hIbmRecognizeDll, "GetNStatus");

    if (pfnGetNStatus == NULL)
    {
        wsprintf(errmsg, "Init error: \"GetNStatus()\" not found! DLL=ShReco.dll!");
        FreeLibrary(hIbmRecognizeDll);
        hIbmRecognizeDll = NULL;
        return FALSE;
    }

    //int (WINAPI *pfnGetStatus)(LPSTR Result,int channo,LPSTR score,LPSTR index);
    pfnGetStatus = (LPFVVT_I_pCIpCpC)GetProcAddress(hIbmRecognizeDll, "GetStatus");

    if (pfnGetStatus == NULL)
    {
        wsprintf(errmsg, "Init error: \"GetStatus()\" not found! DLL=ShReco.dll!");
        FreeLibrary(hIbmRecognizeDll);
        hIbmRecognizeDll = NULL;
        return FALSE;
    }

    //int (WINAPI *pfnGetError)(int *err,LPSTR Errmsg);
    pfnGetError = (LPFVVT_I_IpC)GetProcAddress(hIbmRecognizeDll, "GetError");

    if (pfnGetError == NULL)
    {
        wsprintf(errmsg, "Init error: \"GetError()\" not found! DLL=ShReco.dll!");
        FreeLibrary(hIbmRecognizeDll);
        hIbmRecognizeDll = NULL;
        return FALSE;
    }

    //void (WINAPI *pfnShutDown)();
    pfnShutDown = (LPFVVT_V_V)GetProcAddress(hIbmRecognizeDll, "ShutDown");

    if (pfnShutDown == NULL)
    {
        wsprintf(errmsg, "Init error: \"ShutDown()\" not found! DLL=ShReco.dll!");
        FreeLibrary(hIbmRecognizeDll);
        hIbmRecognizeDll = NULL;
        return FALSE;
    }

    //void (WINAPI *pfnSetS)(int value);
    pfnSetS = (LPFVVT_V_I)GetProcAddress(hIbmRecognizeDll, "SetS");

    if (pfnSetS == NULL)
    {
        wsprintf(errmsg, "Init error: \"SetS()\" not found! DLL=ShReco.dll!");
        FreeLibrary(hIbmRecognizeDll);
        hIbmRecognizeDll = NULL;
        return FALSE;
    }

    //void (WINAPI *pfnSetRecoPara)(int begin,int end,int sound);
    pfnSetRecoPara = (LPFVVT_V_III)GetProcAddress(hIbmRecognizeDll, "SetRecoPara");

    if (pfnSetRecoPara == NULL)
    {
        wsprintf(errmsg, "Init error: \"SetRecoPara()\" not found! DLL=ShReco.dll!");
        FreeLibrary(hIbmRecognizeDll);
        hIbmRecognizeDll = NULL;
        return FALSE;
    }

    //void (WINAPI *pfnSetRecoWait)(int reco,int wait);
    pfnSetRecoWait = (LPFVVT_V_II)GetProcAddress(hIbmRecognizeDll, "SetRecoWait");

    if (pfnSetRecoWait == NULL)
    {
        wsprintf(errmsg, "Init error: \"SetRecoWait()\" not found! DLL=ShReco.dll!");
        FreeLibrary(hIbmRecognizeDll);
        hIbmRecognizeDll = NULL;
        return FALSE;
    }

    return TRUE;

#elif defined(OS_UNIX)
    return FALSE;
#endif
}

BOOL FreeRecognizeDll(LPSTR errmsg)
{
    if (hIbmRecognizeDll != NULL)
        FreeLibrary(hIbmRecognizeDll);

    return TRUE;
}

void InitRecognizeOp()
{
    int i, ch;
    PRECOGNIZE_OP p;
    PCH_INFO pCh;

    for (i = 0; i < Cfg.nTotalBoards; i++)
    {
        if (Board[i].nState != BS_USABLE) continue;

        for (ch = 0; ch < Board[i].nMaxBoardCh; ch++)
        {
            pCh = &Board[i].pCh[ch];
            p = &pCh->RecognizeOp;

            p->ucStartRecognize = 0;
            p->ucRecognizeStatus = 0xFF;
            memset(p->szRecognizeResult, 0, sizeof(p->szRecognizeResult));
        }
    }
}

/*
功能描述：启动本通道的语音识别
入口参数：ch  ：通道号
    grammarid ：语法序号，即本次识别使用contextlist.txt文件所指的第几个语法文件，
       编号从1开始。
    max_time ：本次识别的最大时间，如果使用了声控特性，可能提前结束。
函数返回：-1  ：启动语音识别失败；
    0   ：启动语音识别成功。
*/
int WINAPI SsmStartRecognize(int ch, int grammarid, int max_time)
{
#ifdef SHP_A3_TRACE
    APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
        //DebugMsg("<API> SsmStartRecognize(%d,%d,%d)", ch, grammarid, max_time);
		wsprintf(szDbgApi, "<API> SsmStartRecognize(%d,%d,%d)", ch, grammarid, max_time);
#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!Cfg.bLoadRecognize)
    {
        wsprintf(szSsmErrMsg, "Operation error: ViaVoice recognize function is not opened !!");
		//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowError(ch);
		#endif
		//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }

    if (pCh->RecognizeOp.ucStartRecognize == 0)
    {
        pCh->RecognizeOp.ucRecognizeStatus = 0;
        pCh->RecognizeOp.nSendLen = max_time * 8;


        if (pCh->RecOp.nRecType == REC_NULL)
        {
            pCh->RecOp.dwLastRecognizeOffset = 0;
            pCh->RecOp.dwSysRecBufSize = Cfg.dwRecBufSize;
            pCh->RecOp.nRecType = REC_RECOGNIZE;
            HwStartRecord(pCh->nBId, pCh->nBCh, pCh->RecOp.puRecBuf, pCh->RecOp.dwSysRecBufSize, 0L, Cfg.nRecognizeCodec);
        }
        else
        {
            if (pCh->RecOp.nCodec == Cfg.nRecognizeCodec
                    || ((pCh->RecOp.nCodec == GSM || pCh->RecOp.nCodec == MP3) && Cfg.nRecognizeCodec == 7))
                pCh->RecOp.dwLastRecognizeOffset = HwGetRecOffset(pCh->nBId, pCh->nBCh);
            else
            {
                wsprintf(szSsmErrMsg, "Operation error: Channel=%d  is recording!!", ch);
				//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
				#ifdef SHP_A3_TRACE
				if(Cfg.bApiDbg)DVApiShowError(ch);
				#endif
				//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
                return -1;
            }
        }

        pfnStartSendData(ch,

                         pCh->RecognizeOp.nSendLen,
                         grammarid);

        pCh->RecognizeOp.ucStartRecognize = 1;
		//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowOK(ch);
		#endif
		//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

        return 0;
    }
    else
    {
        wsprintf(szSsmErrMsg, "Operation error: Channel=%d  is recognizing!!", ch);
		//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowError(ch);
		#endif
		//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }
}

/*
功能描述：取得本次识别的符合最低得分标准的结果的个数
入口参数：ch：通道号
函数返回：识别结果的个数
*/
int WINAPI SsmGetResultCount(int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
        //DebugMsg("<API> SsmGetResultCount(%d)", ch);//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		wsprintf(szDbgApi, "<API> SsmGetResultCount(%d)", ch);//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#endif
    if (!Cfg.bLoadRecognize)
    {
        wsprintf(szSsmErrMsg, "Operation error: ViaVoice recognize function is not opened !!");
		//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowError(ch);
		#endif
		//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }

    //return pfnGetRcount(ch);//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	int nResult=pfnGetRcount(ch);	
	#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg)DVApiShowINT(ch,nResult);
	#endif
	return nResult;
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
}

int WINAPI SsmGetCurSens(int ch)
{
    if (!Cfg.bLoadRecognize)
    {
        wsprintf(szSsmErrMsg, "Operation error: ViaVoice recognize function is not opened !!");
        return -1;
    }

    //return pfnGetSens(ch);//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	int nResult=pfnGetSens(ch);	
	#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg)DVApiShowINT(ch,nResult);
	#endif
	return nResult;
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
}

/*
功能描述：取得语音识别的结果
入口参数：buf：  存放识别结果的缓冲区指针
    index：存放识别结果序号的缓冲区指针
    score：存放识别得分的缓冲区指针
    ch：  通道号
函数返回：0   空闲或正在识别
    1   取得识别结果(Accept)
    2   未听懂(Reject)
    3   未听清(failed)
    4   未听到(静音)
    >4或-1 出错
*/
int WINAPI SsmGetResult(LPSTR buf, LPSTR index, LPSTR score, int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
    //if (Cfg.bApiDbg)//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        //DebugMsg("<API> SsmGetResult(%08x,%08x,%08x,%d)", buf, index, score, ch);//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetResult( %08x,%08x,%08x,%d): ", buf, index, score, ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!Cfg.bLoadRecognize)
    {
        wsprintf(szSsmErrMsg, "Operation error: ViaVoice recognize function is not opened !!");
		//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowError(ch);
		#endif
		//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }

    if (pCh->RecognizeOp.ucRecognizeStatus == 1)
    {
        strcpy(buf, pCh->RecognizeOp.szRecognizeResult);
        strcpy(index, pCh->RecognizeOp.szIndex);
        strcpy(score, pCh->RecognizeOp.szScore);
    }
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg)DVApiShowINT(ch,pCh->RecognizeOp.ucRecognizeStatus);
	#endif
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    return pCh->RecognizeOp.ucRecognizeStatus;
}

/*
功能描述：取得多个识别结果
入口参数：id：  识别结果的序号(从0开始，0号结果与SsmGetResult函数的结果相同)
    buf：  存放识别结果的缓冲区指针
    index：存放识别结果序号的缓冲区指针
    score：存放识别得分的缓冲区指针
    ch：  通道号
函数返回：0   空闲或正在识别
    1   取得识别结果(Accept)
    2   未听懂(Reject)
    3   未听清(failed)
    4   未听到(静音)
    >4或-1 出错
*/
int WINAPI SsmGetNResult(int id, LPSTR buf, LPSTR index, LPSTR score, int ch)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	/*
    if (Cfg.bApiDbg)
        DebugMsg("<API> SsmGetNResult(%d,%08x,%08x,%08x,%d)", id, buf, index, score, ch);
	*/
    //+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetNResult(%d,%08x,%08x,%08x,%d): ", id, buf, index, score, ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!Cfg.bLoadRecognize)
    {
        wsprintf(szSsmErrMsg, "Operation error: ViaVoice recognize function is not opened !!");
		//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowError(ch);
		#endif
		//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }
	//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	/*
    if (pCh->RecognizeOp.ucRecognizeStatus == 1)
        return pfnGetNStatus(id, buf, ch, score, index);
    else
        return 0;
	*/
	//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	int nResult;
    if (pCh->RecognizeOp.ucRecognizeStatus == 1)
        nResult=pfnGetNStatus(id, buf, ch, score, index);
    else
        nResult=0;

	#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg)DVApiShowINT(ch,nResult);
	#endif
	return nResult;
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

}

/*
功能描述：设置声控开关，以决定是否由驱动程序对识别过程进行声控。
入口参数：nValue = 0 关闭声控，每次识别均要到达指定的最大时间才能完成。
    nValue = 1 开启声控，驱动程序自动判别使用者说话，当使用者说话完毕后驱动程序立即
      完成语音识别。
函数返回：无
*/
void WINAPI SsmSetSil(int nValue)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
        //DebugMsg("<API> SsmSetSil(%d)", nValue);//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		wsprintf(szDbgApi, "<API> SsmSetSil(%d)", nValue);//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#endif
    if (pfnSetS)
	{
        pfnSetS(nValue);
		//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowOK();
		#endif
		//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	}
    else
    {
		wsprintf(szSsmErrMsg, "Operation error: Recognize.dll export function \"SetS()\" unloaded!");
		//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowError();
		#endif
		//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	}
}

/*
功能描述：设置声控参数。
入口参数：nBeginLen：要求声音的起始无声的字节数，默认值为0。
    nEndLen：  要求结束后的无声字节数，默认值为3000。
    nSoundLen：最小的有声声音长度，当有声长度经过nSoundLen字节数后，被认为由语音输入，
      默认值为2000。
函数返回：无
注意 ：在声控无效的状态下，以下参数不必设置。
*/
void WINAPI SsmSetRecoSound(int nBeginLen, int nEndLen, int nSoundLen)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
        //DebugMsg("<API> SsmSetRecoSound(%d,%d,%d)", nBeginLen, nEndLen, nSoundLen);//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		wsprintf(szDbgApi, "<API> SsmSetRecoSound(%d,%d,%d)", nBeginLen, nEndLen, nSoundLen);//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#endif
    if (pfnSetRecoPara)
	{
        pfnSetRecoPara(nBeginLen, nEndLen, nSoundLen);
		//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowOK();
		#endif
		//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	}
    else
	{
        wsprintf(szSsmErrMsg, "Operation error: Recognize.dll export function \"SetRecoSound()\" unloaded!");
		//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowError();
		#endif
		//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	}
}

/*
功能描述：设定识别引擎的时间参数。

入口参数：nRecoTime：设定引擎可识别的最大时间数(单位：毫秒)，默认值为10000。
    nMaxWait： 设定等待识别结果的最大时间数(单位：100毫秒)，默认值为10。
函数返回：无
*/
void WINAPI SsmSetRecoTime(int nRecoTime, int nMaxWait)
{
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
	{
        //DebugMsg("<API> SsmSetRecoTime(%d,%d)", nRecoTime, nMaxWait);//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		wsprintf(szDbgApi, "<API> SsmSetRecoTime(%d,%d)", nRecoTime, nMaxWait);//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	}
#endif
    if (pfnSetRecoWait)
	{
        pfnSetRecoWait(nRecoTime, nMaxWait);
		//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowOK();
		#endif
		//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	}
    else
    {
        wsprintf(szSsmErrMsg, "Operation error: Recognize.dll export function \"SetRecoWait()\" unloaded!");
		//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowError();
		#endif
		//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    }
}


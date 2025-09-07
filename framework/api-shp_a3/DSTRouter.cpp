//
//Copyright @2006, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：DSTRouter.cpp
//摘    要：数字电话录音卡D信道信令分发模块接口定义，提供的模块初始化、关闭、信令接收、各种信息获取等接口由“SHP_A3”的初始化、关闭、中断等函数所调用。
//

#include "platform/compat.h"
#if defined(OS_MSWIN)
#include <windows.h>
#include <stdio.h>
#endif

#define _DSTROUTER_CPP

#include "shssm.h"
#include "hwdll.h"
#include "DSTRouter.h"
#include "DigitalTelRecFunc.h"
#include "DSTAnalyseFunc.h"

HINSTANCE hDSTDecodeDLL;
LPFDSTDecode_B_PDSTCIWLPFN DSTDecodeDLLDSTStartup;
LPFDSTDecode_V DSTDecodeDLLDSTShutdown;
//LPFDSTDecode_B_WUCWPUC DSTDecodeDLLDSTDecode;	//masked by wangfeng for sc-5880 and new lcd output methord, 2011.03.07
LPFDSTDecode_B_WUCWPUCDW DSTDecodeDLLDSTDecode;	//added by wangfeng for sc-5880 and new lcd output methord, 2011.03.07
LPFDSTDecode_V_LPSTR DSTDecodeDLLDSTGetLastErrMsg;
extern DEBUG_OP DbgLog;	//added by wangfeng for os-545, 2011.12.08

enum
{
    OUTPUTDECODEPROCESS_START = 0,
    OUTPUTDECODEPROCESS_RTNEVENT,
    OUTPUTDECODEPROCESS_END,
};
//typedef int (CALLBACK  *LPFNDSTOUTPUTDECODEPROCESS)(int nCh, UCHAR ucProcessType, UCHAR ucCmd, WORD wLen, PUCHAR pucData, PVOID pDSTEvent);	//masked by wangfeng for os-545, 2011.12.07
typedef int (CALLBACK  *LPFNDSTOUTPUTDECODEPROCESS)(int nNum, PCHAR pszTime, int nCh, UCHAR ucProcessType, UCHAR ucCmd, WORD wLen, PUCHAR pucData, PVOID pDSTEvent);	//added by wangfeng for os-545, 2011.12.07
LPFNDSTOUTPUTDECODEPROCESS DSTOutputDecodeProcess = NULL;

BOOL DSTRouter_StartDecodeDLL(PDST_CHINIT pDSTChInit, int nDSTChNum)
{
    hDSTDecodeDLL = NULL;
    DSTDecodeDLLDSTStartup = NULL;
    DSTDecodeDLLDSTShutdown = NULL;
    DSTDecodeDLLDSTDecode = NULL;
    DSTDecodeDLLDSTGetLastErrMsg = NULL;
	DSTDecodeDLLDSTOutputLCD = NULL;	//added by wangfeng for sc-5880 and new lcd output methord, 2011.03.07

#ifdef OS_MSWIN
    hDSTDecodeDLL = LoadLibrary("DSTDecode.dll");
#elif defined(OS_UNIX)
    hDSTDecodeDLL = LoadLibrary("libDSTDecode.so");
#endif

    if (hDSTDecodeDLL == NULL)
    {
        wsprintf(szSsmErrMsg, "Load DSTDecode.dll failed");
        return FALSE;
    }

    DSTDecodeDLLDSTStartup = (LPFDSTDecode_B_PDSTCIWLPFN)GetProcAddress(hDSTDecodeDLL, "DSTStartup");

    if (DSTDecodeDLLDSTStartup == NULL)
    {
        wsprintf(szSsmErrMsg, "Init error: \"DSTStartup()\" not found! DLL=DSTDecode");
        FreeLibrary(hDSTDecodeDLL);
        hDSTDecodeDLL = NULL;
        return FALSE;
    }

    DSTDecodeDLLDSTShutdown = (LPFDSTDecode_V)GetProcAddress(hDSTDecodeDLL, "DSTShutdown");

    if (DSTDecodeDLLDSTShutdown == NULL)
    {
        wsprintf(szSsmErrMsg, "Init error: \"DSTShutdown()\" not found! DLL=DSTDecode");
        FreeLibrary(hDSTDecodeDLL);
        hDSTDecodeDLL = NULL;
        return FALSE;
    }

	//DSTDecodeDLLDSTDecode = (LPFDSTDecode_B_WUCWPUC)GetProcAddress(hDSTDecodeDLL, "DSTDecode");	//masked by wangfeng for sc-5880 and new lcd output methord, 2011.03.07
    DSTDecodeDLLDSTDecode = (LPFDSTDecode_B_WUCWPUCDW)GetProcAddress(hDSTDecodeDLL, "DSTDecode");	//added by wangfeng for sc-5880 and new lcd output methord, 2011.03.07

    if (DSTDecodeDLLDSTDecode == NULL)
    {
        wsprintf(szSsmErrMsg, "Init error: \"DSTDecode()\" not found! DLL=DSTDecode");
        FreeLibrary(hDSTDecodeDLL);
        hDSTDecodeDLL = NULL;
        return FALSE;
    }

    DSTDecodeDLLDSTGetLastErrMsg = (LPFDSTDecode_V_LPSTR)GetProcAddress(hDSTDecodeDLL, "DSTGetLastErrMsg");

    if (DSTDecodeDLLDSTGetLastErrMsg == NULL)
    {
        wsprintf(szSsmErrMsg, "Init error: \"DSTGetLastErrMsg()\" not found! DLL=DSTDecode");
        FreeLibrary(hDSTDecodeDLL);
        hDSTDecodeDLL = NULL;
        return FALSE;
    }

	//+++start+++	added by wangfeng for sc-5880 and new lcd output methord, 2011.03.07
	DSTDecodeDLLDSTOutputLCD = (LPFDSTDecode_V_WDW)GetProcAddress(hDSTDecodeDLL, "DSTOutputLCD");
	
    if (DSTDecodeDLLDSTOutputLCD == NULL)
    {
        wsprintf(szSsmErrMsg, "Init error: \"DSTOutputLCD()\" not found! DLL=DSTDecode");
        FreeLibrary(hDSTDecodeDLL);
        hDSTDecodeDLL = NULL;
        return FALSE;
    }
	//+++ end +++	added by wangfeng for sc-5880 and new lcd output methord, 2011.03.07

    if (!DSTDecodeDLLDSTStartup(pDSTChInit, nDSTChNum, DSTRouterReturnDSTEvent))
    {
        DSTDecodeDLLDSTGetLastErrMsg(szSsmErrMsg);
        FreeLibrary(hDSTDecodeDLL);
        hDSTDecodeDLL = NULL;
        return FALSE;
    }

    return TRUE;
}

void DSTRouter_StopDecodeDLL()
{
    if (hDSTDecodeDLL != NULL)
    {
        DSTDecodeDLLDSTShutdown();
        FreeLibrary(hDSTDecodeDLL);
    }

    hDSTDecodeDLL = NULL;

    DSTDecodeDLLDSTStartup = NULL;
    DSTDecodeDLLDSTShutdown = NULL;
    DSTDecodeDLLDSTDecode = NULL;
    DSTDecodeDLLDSTGetLastErrMsg = NULL;
	DSTDecodeDLLDSTOutputLCD = NULL;	//added by wangfeng for sc-5880 and new lcd output methord, 2011.03.07

    return;
}

BOOL DSTRouterInit()
{
    int nBId;
    int nCh;
    int nDSTChNum;
    PCH_INFO pCh;
    DST_CHINIT DSTChInit[DSTCH_MAX];

    for (nBId = 0, nDSTChNum = 0; nBId < Cfg.nTotalBoards; nBId++)
    {
        if (Board[nBId].nState != BS_USABLE)
        {
            continue;
        }

        for (nCh = 0; nCh < Board[nBId].nMaxBoardCh; nCh++)
        {
            pCh = &Board[nBId].pCh[nCh];

            pCh->bHwEnOpDTRC = HwQueryOpDTRC(nBId, nCh);
            pCh->ucDSTRouterFlag = 0;
            pCh->Total8ms = -1; //added by yjl for DST, 2007.01.22

            if (!pCh->bHwEnOpDTRC)
            {
                continue;
            }

            switch (pCh->wPBXType)
            {
            case SiemensHicomHipath:
            {
                switch (pCh->ucPhoneType)
                {
                case 0:
                    pCh->ucDSTRouterFlag = CT | S_AL | AL;
                    break;
                case 1:
                    pCh->ucDSTRouterFlag = CT | S_CT;
                    break;
                case 2:
                    pCh->ucDSTRouterFlag = CT | S_CT;
                    break;
                case 3:
                    pCh->ucDSTRouterFlag = CT | S_CT;
                    break;
				//+++start+++	added by wangfeng for os-414, 2011.11.1
				case 8:
					pCh->ucDSTRouterFlag = AL;	//西门子交换机子母机环境专用
					break;
				//+++ end +++	added by wangfeng for os-414, 2011.11.1
                default:
                    pCh->ucDSTRouterFlag = 0;
                    break;
                }
            }

            break;
            //+++start+++ added by lgj for NEC DST,2006.09.27
            case NEC:
            {
                switch (pCh->ucPhoneType)
                {
                case 0:
                case 1:
                    pCh->ucDSTRouterFlag = CT | S_AL | AL;
                    break;
                case 2:
                    pCh->ucDSTRouterFlag = CT | S_CT;
                    break;
					//sc-3300
				case 3:
					pCh->ucDSTRouterFlag = S_AL | AL;
					break;
					//sc-3300
					//sc-3770
				case 5:
					pCh->ucDSTRouterFlag = AL;	//NEC SN716 DESK CONA-C 话务台信令与其他NEC话机不兼容
					break;
					//SC-3770
                default:
                    pCh->ucDSTRouterFlag = 0;
                    break;
                }
            }

            break;//+++ end +++ added by lgj for NEC DST,2006.09.27
            //+++START+++ added by hpf for Avaya 2W DST, 2006.10.14
            case AVAYA_2:
            case AVAYA_4: //added by hpf for Avaya 4W DST, 2006.10.20
                pCh->ucDSTRouterFlag = CT | S_AL | AL;
                break;
                //+++ END +++ added by hpf for Avaya 2W DST, 2006.10.14
			//+++start+++	added by wangfeng for sc-5864, 2011.02.25
			case AVAYA_MERLIN_MAGIX:
				pCh->ucDSTRouterFlag = AL;
				break;
			//+++ end +++	added by wangfeng for sc-5864, 2011.02.25
                //+++START+++ added by zyq for DST_alcatel4200/4400, 2006.08.18
                //+++START+++   added by yjl for SC-107, 2008.01.21
            case ALCATEL:
            {
                switch (pCh->ucPhoneType)
                {
                case 0:
                case 2:
                    pCh->ucDSTRouterFlag = CT | S_AL | AL;
                    break;
                case 1:
                case 3:
                    pCh->ucDSTRouterFlag = CT | S_CT;
                    break;
                    //+++start+++ added by yjl for SC-1123,2008.06.12
                case 5:
                    pCh->ucDSTRouterFlag = S_AL | AL;
                    break;
                    //+++ end +++ added by yjl for SC-1123,2008.06.12
                case 7:
                case 8:
                    pCh->ucDSTRouterFlag = S_AL | AL;
                    break;
                default:
                    pCh->ucDSTRouterFlag = 0;
                    break;
                }
            }

            break;
            //+++ END +++   added by yjl for SC-107, 2008.01.21
            //+++ END +++ added by zyq for DST_alcatel4200/4400, 2006.08.18
            //+++START+++ added by yjl for Nortel Meridian1 DST, 2006.10.20
            case MERIDIAN:
            {
                switch (pCh->ucPhoneType)
                {
                case 0:
                case 2:
                    pCh->ucDSTRouterFlag = CT | S_AL | AL;
                    break;
                case 9:
                    pCh->ucDSTRouterFlag = S_AL | AL;
                    break;
                case 1:
                    //pCh->ucDSTRouterFlag = CT | S_CT;	//masked by wangfeng for sc-3737, 2010.05.13
					pCh->ucDSTRouterFlag = CT | S_CT | AL;	//added by wangfeng for sc-3737, 2010.05.13
                    break;
				case 3:
					pCh->ucDSTRouterFlag = S_AL | AL;
					break;
                default:
                    pCh->ucDSTRouterFlag = 0;
                    break;
                }
            }

            break;
            //+++ END +++ added by yjl for Nortel Meridian1 DST, 2006.10.20
            //+++SATRT+++   added by yjl for NortelNorstar, 2007.01.22
            case NORSTAR:
            {
                switch (pCh->ucPhoneType)
                {
                case 0:
                case 1:
                    pCh->ucDSTRouterFlag = CT | S_AL | AL;
                    break;
                default:
                    pCh->ucDSTRouterFlag = 0;
                    break;
                }
            }

            break;
            //+++ END +++   added by yjl for NortelNorstar, 2007.01.22
            //+++START+++   added by yjl for SC-115, 2008.01.21
            case PANASONIC:
            {
                switch (pCh->ucPhoneType)
                {
                case 0:
                    pCh->ucDSTRouterFlag = CT | S_AL | AL;
                    break;
                case 1:
                case 2:
                    pCh->ucDSTRouterFlag = CT | S_CT;
                    break;
                case 8:
                    pCh->ucDSTRouterFlag = AL | S_AL;
                    break;
                default:
                    pCh->ucDSTRouterFlag = 0;
                    break;
                }
            }

            break;
            //+++ END +++   added by yjl for SC-115, 2008.01.21
            //+++START+++ added by hpf for Samsung DCS-828 DST, 2006.11.27
            case SAMSUNG_DCS_828:
                pCh->ucDSTRouterFlag = CT | S_AL | AL;
                break;
                //+++ END +++ added by hpf for Samsung DCS-828 DST, 2006.11.27
				//+++start+++	added by wangfeng for OS-261, 2011.08.05
			case SAMSUNG_IDCS_100:
				pCh->ucDSTRouterFlag = AL;
				break;
				//+++ end +++	added by wangfeng for OS-261, 2011.06.05
                //+++START+++ added by zyq for DST_Ericsson_ELU25,2006.9.18
            case ERICSSON:
            {
                switch (pCh->ucPhoneType)
                {
                case 0:
                case 1:   //4222  //modified by zyq for DST_Ericsson_ELU25,2007.1.31
                    pCh->ucDSTRouterFlag = CT | S_AL | AL;
                    break;
                case 2:
                case 3:
                case 4:
                case 5:
                    pCh->ucDSTRouterFlag = CT | S_CT;
                    break;
                default:
                    pCh->ucDSTRouterFlag = CT | S_CT;
                    break;
                }
            }

            break;
            //+++ END +++ added by zyq for DST_Ericsson_ELU25,2006.9.18
            //+++start+++ added by lgj for telkom, 2007.05.11
            case TELKOM:
                pCh->ucDSTRouterFlag = S_AL | AL;
                break;
                //+++ end +++ added by lgj for telkom, 2007.05.11
			//+++start+++ masked by xudong for sc-6280, 2011.05.25
			/*
                //+++start+++ added by lgj for NEC AspilaEx, 2007.06.26
            case NEC_ASPILAEX:
                pCh->ucDSTRouterFlag = CT | S_CT;
                break;
                //+++ end +++ added by lgj for NEC AspilaEx, 2007.06.26
             */
			//+++ end +++ masked by xudong for sc-6280, 2011.05.25
				//+++start+++ added by lgj for Mitel, 2007.07.10
            case MITEL:
                pCh->ucDSTRouterFlag = S_AL | AL;
                break;
                //+++ end +++ added by lgj for Mitel, 2007.07.10
                //+++start+++ added by lgj for ToShiBa,2007.12.04
            case TOSHIBA:

                switch (pCh->ucPhoneType)
                {
                case 0:
                    pCh->ucDSTRouterFlag = CT | S_CT | AL;
                    break;
                default:
                    pCh->ucDSTRouterFlag = CT | S_CT;
                    break;
                }

                break;

            case TOSHIBACTX:
                pCh->ucDSTRouterFlag = S_AL | AL;
                break;
                //+++ end +++ added by lgj for ToShiBa,2007.12.04
            case ALCATEL_VIEW32KD:
                pCh->ucDSTRouterFlag = AL;  //新增交换机只支持D信道
                break;
            case NEC_DX2U:
                pCh->ucDSTRouterFlag = AL;
                break;
            case ERICSSON_ELU5:
                pCh->ucDSTRouterFlag = AL;
                break;
            case HARRIS:
			case HARRIS2B:
                //pCh->ucDSTRouterFlag = CT | S_CT | AL;	//masked by wangfeng for sc-2513, 2009.03.11
				//+++start+++	added by wangfeng for sc-2513, 2009.2009.03.11
				switch(pCh->ucPhoneType)
				{
				case 0:
					pCh->ucDSTRouterFlag = CT | S_AL | AL;
					break;
				case 1:
					pCh->ucDSTRouterFlag = CT | S_CT | AL;
					break;
				default:
					pCh->ucDSTRouterFlag = CT | S_CT;
					break;
				}
				//+++ end +++	added by wangfeng for sc-2513, 2009.03.11
                break;
				//sc-5876
			case HARRIS_CONSOLE:
				pCh->ucDSTRouterFlag =	S_AL | AL;
				break;
				//sc-5876
            case HARRISMAP:
                pCh->ucDSTRouterFlag = AL;
                break;
			case PHILIPS_2:
			case PHILIPS_4:
				pCh->ucDSTRouterFlag = S_AL | AL;
				break;
				//sc-4128
			case ISDN_BRI:
				pCh->ucDSTRouterFlag = S_AL | AL;
				break;
				//sc-4128
				//+++start+++	added by wangfeng for sc-3752, 2009.10.30
			case TADICOM:
				switch(pCh->ucPhoneType) 
				{
				case 0:
					pCh->ucDSTRouterFlag = S_AL | AL;
					break;
				case 1:
					pCh->ucDSTRouterFlag = S_CT | CT;
					break;
				default:
					pCh->ucDSTRouterFlag = S_CT | CT;
					break;
				}
				break;
				//+++ end +++	added by wangfeng for sc-3752, 2009.10.30	
				//+++start+++	added by wangfeng for sc-3869 Aastra Nexspan, 2009.12.29
			case AASTRA:
				pCh->ucDSTRouterFlag = S_AL | AL;
				break;
				//+++ end +++	added by wangfeng for sc-3869 Aastra Nexspan, 2009.12.29
				//SC-4326
			case INTERTEL:
				pCh->ucDSTRouterFlag = AL;
				break;
				//SC-4326
				//+++start+++	added by wangfeng for sc-4777, 2010.06.10
			case IWATSU:
				pCh->ucDSTRouterFlag = CT | S_CT | AL;
				break;
			case IWATSU_512:
				pCh->ucDSTRouterFlag = AL;
				break;
				//+++ end +++	added by wangfeng for sc-4777, 2010.06.10
			case STAREX:
				pCh->ucDSTRouterFlag = S_AL | AL;
				break;
			case IAP:
				pCh->ucDSTRouterFlag = S_AL | AL;
				break;
				//sc-4830
			case PANASONICDBS:
				pCh->ucDSTRouterFlag = AL;
				break;
				//sc-4830
				//+++start+++	added by wangfeng for sc-5992, 2011.03.15
			case ROCKWELL:
				pCh->ucDSTRouterFlag = S_AL | AL;
				break;
				//+++ end +++	added by wangfeng for sc-5992, 2011.03.15
			case COMDIAL:
				pCh->ucDSTRouterFlag = AL;
				break;
			case AASTRA_INTELLIGATE:
				pCh->ucDSTRouterFlag = AL;
				break;
            default:
                pCh->ucDSTRouterFlag = CT | S_CT;
                break;
            }

            if ((pCh->ucDSTRouterFlag&AL) == AL)
            {
                if (nDSTChNum >= DSTCH_MAX)
                {
                    wsprintf(szSsmErrMsg, "DST Channels must less than or equal to %u", DSTCH_MAX);
                    return FALSE;
                }

                DSTChInit[nDSTChNum].wPBXType = pCh->wPBXType;

                DSTChInit[nDSTChNum].wPhoneType = (WORD)pCh->ucPhoneType;
				DSTChInit[nDSTChNum].wBCh = (WORD)pCh->nBCh;	//added by wangfeng for os-414, 2011.09.01
				DSTChInit[nDSTChNum].ucChannelSet = pCh->ucChannelSet;	//added by wangfeng for sc-3566, 2009.09.18
                DSTChInit[nDSTChNum].pvA3ChInfo = (PVOID)pCh;
                pCh->wDSTChNum = (WORD)nDSTChNum;
                nDSTChNum++;
            }
        }
    }

    if (nDSTChNum > 0)
    {
        if (!DSTRouter_StartDecodeDLL(DSTChInit, nDSTChNum))
        {
            return FALSE;
        }
    }

    for (nBId = 0; nBId < Cfg.nTotalBoards; nBId++)
    {
        if (Board[nBId].nState != BS_USABLE)
        {
            continue;
        }

        DTRCBasicProcInit(nBId);

        DSTAnalyseInit(nBId);
    }

    return TRUE;
}

void DSTRouterClose()
{
    if (hDSTDecodeDLL != NULL)
    {
        DSTRouter_StopDecodeDLL();
    }

    return;
}

void DSTRouterCallProcInit(PCH_INFO pCh, BOOL bFisrtTime)
{
    PCALL_OP p = pCh->pCallOp;

    EnableRxDtmf(pCh, TRUE);
    ClearRxDtmfBuf(pCh);

    CloseToneAnalyze(pCh, NULL);
    ClearToneAnalyzeResult(pCh);
    StartToneAnalyze(pCh, NULL);

    p->wCallStep = S_CALL_OFFLINE;

    return;
}
//+++start+++	added by wangfeng for os-545, 2011.12.08
//记录DST信令日志到日志文件或输出到DEBUGVIEW
void DSTPrintMsg(int ch , PCHAR p)
{
	char	szDSTLogFileName[MAX_PATH];
	char	szInPutDbgInfo[1024];
	char	szFileForSeatch[MAX_PATH];
	char	szFileForSeatchTemp[MAX_PATH];
	HANDLE	hFileSearch;
	WIN32_FIND_DATA FileData;
	SYSTEMTIME		ttime,*t;
	t=&ttime;
	int nDstFlushError=0;//add

	if (ch == -1)	//error ch!
	{
		return;
	}
	GetLocalTime(t);
	EnterCriticalSection(&DbgLog.csOpDSTLogFile);
	if (DbgLog.nDSTLogEnable==OUTPUT_TO_LOG&&t->wHour != DbgLog.nDSTLogOldHour
		||DbgLog.nDSTLogEnable==OUTPUT_TO_LOG&&DbgLog.nDSTLogOldHour==-1)//过了一个小时
	{
		
		if (++DbgLog.nDSTLogHourCnt>DbgLog.nLogCreatPeriod
			||DbgLog.nDSTLogOldHour==-1)//达到一个日志周期
		{
			DbgLog.nDSTLogHourCnt=1;
			if (DbgLog.nDSTLogCreateMode==CREAT_LOG_FILE_BY_CH)
			{
				if (DbgLog.bIsGetChType==FALSE)
				{
					/****start added by tlg for Q5315-8 BUG26**2012.07.19***/
					int nBId;
					for(nBId = 0;nBId < Cfg.nTotalBoards;nBId++)
					{
						if(Board[nBId].nState !=BS_USABLE)
						{
							break;
						}
					}
					if( nBId == Cfg.nTotalBoards )
					{
						GetChTypeForLog();
					}
					/****end added by tlg for Q5315-8 BUG26**2012.07.19***/
					
					DbgLog.bIsGetChType=TRUE;
				}
				for (int i=0;i<Cfg.nMaxAppCh;i++)
				{
					if (DbgLog.nChTypeForLog[i]==DST_CH_FOR_LOG)
					{
						if (DbgLog.lpDSTLogFileHandleList[i])
						{
							fclose(DbgLog.lpDSTLogFileHandleList[i]);
						}
					}
				}
			}
			else if (DbgLog.lpDSTLogFileHandle)
			{
				fclose(DbgLog.lpDSTLogFileHandle);
			}
			if (++DbgLog.nDSTLogPeriodCnt>DbgLog.nLogMaxPeriod&&DbgLog.nLogMaxPeriod!=-1)//达到自动停止日志输出的最大周期数目
			{
				CloseLog(SHCTI_DST_LOG);
				DbgLog.nDSTLogEnable=OUTPUT_DEBUG_NULL_EX;
				DbgLog.nDSTLogHourCnt=0;
				DbgLog.nDSTLogPeriodCnt=0;
				DbgLog.nDSTLogOldHour=-1;
			}
			else
			{
				if (DbgLog.nDSTLogPeriodCnt>DbgLog.nLogMaxKeep&&DbgLog.nLogMaxKeep!=-1)
				{
					if (DbgLog.nDSTLogCreateMode==CREAT_LOG_FILE_BY_CH)
					{
						for (int i=0;i<Cfg.nMaxAppCh;i++)
						{
							if(DbgLog.nChTypeForLog[i]==DST_CH_FOR_LOG)
							DeleteFile(DbgLog.lpDSTLogByChFileList[i][(DbgLog.nDSTLogPeriodCnt-1)%DbgLog.nLogMaxKeep]);
						}
					}
					else
					DeleteFile(DbgLog.lpDSTLogFileList[(DbgLog.nDSTLogPeriodCnt-1)%DbgLog.nLogMaxKeep]);
				}
			
				strcpy(szFileForSeatch, DbgLog.szSetLogDirectory);
#ifdef OS_LINUX
				strcat(szFileForSeatch, "/ShCtiLog");
#elif defined(OS_MSWIN)
				strcat(szFileForSeatch, "\\ShCtiLog");
#endif
				hFileSearch = FindFirstFile(szFileForSeatch, &FileData);
				if (hFileSearch==INVALID_HANDLE_VALUE)
				{
					CreateDirectory(szFileForSeatch, NULL);
				}
				FindClose(hFileSearch);

#ifdef OS_LINUX
				strcat(szFileForSeatch, "/ShCtiDstLog");
#elif defined(OS_MSWIN)
				strcat(szFileForSeatch, "\\ShCtiDstLog");
#endif
				hFileSearch = FindFirstFile(szFileForSeatch, &FileData);
				if (hFileSearch==INVALID_HANDLE_VALUE)
				{
					CreateDirectory(szFileForSeatch, NULL);
				}
				FindClose(hFileSearch);

				if (DbgLog.nDSTLogCreateMode==CREAT_LOG_FILE_BY_CH)
				{
					strcpy(szFileForSeatchTemp,szFileForSeatch);
					for (int i=0;i<Cfg.nMaxAppCh;i++)
					{
						if (DbgLog.nChTypeForLog[i]==DST_CH_FOR_LOG)
						{
#ifdef OS_LINUX
							sprintf(szDSTLogFileName,"/ShCtiDST_Ch%04d_%04d%02d%02d%02d.log",i,t->wYear,t->wMonth,t->wDay,t->wHour);
#elif defined(OS_MSWIN)
							sprintf(szDSTLogFileName,"\\ShCtiDST_Ch%04d_%04d%02d%02d%02d.log",i,t->wYear,t->wMonth,t->wDay,t->wHour);
#endif
							strcat(szFileForSeatch, szDSTLogFileName);
							if (DbgLog.nLogMaxKeep!=-1)
							{
								strcpy(DbgLog.lpDSTLogByChFileList[i][(DbgLog.nDSTLogPeriodCnt-1)%DbgLog.nLogMaxKeep],szFileForSeatch);
							}
							if (DbgLog.bLogOverWrite==TRUE)
							{
								DbgLog.lpDSTLogFileHandleList[i] = fopen(szFileForSeatch,"w");
							} 
							else
							{
								DbgLog.lpDSTLogFileHandleList[i] = fopen(szFileForSeatch,"aw");
							}
							strcpy(szFileForSeatch,szFileForSeatchTemp);
						}
					}
				}
				else
				{
#ifdef OS_LINUX
					sprintf(szDSTLogFileName,"/ShCtiDST_%04d%02d%02d%02d.log",t->wYear,t->wMonth,t->wDay,t->wHour);
#elif defined(OS_MSWIN)
					sprintf(szDSTLogFileName,"\\ShCtiDST_%04d%02d%02d%02d.log",t->wYear,t->wMonth,t->wDay,t->wHour);
#endif
					strcat(szFileForSeatch, szDSTLogFileName);
					if (DbgLog.nLogMaxKeep!=-1)
					{
						strcpy(DbgLog.lpDSTLogFileList[(DbgLog.nDSTLogPeriodCnt-1)%DbgLog.nLogMaxKeep],szFileForSeatch);
					}
					if (DbgLog.bLogOverWrite==TRUE)
					{
						DbgLog.lpDSTLogFileHandle = fopen(szFileForSeatch,"w");
					}
					else
					{
						DbgLog.lpDSTLogFileHandle = fopen(szFileForSeatch,"aw");
					}
				}
			}
		}
		DbgLog.nDSTLogOldHour=t->wHour;
	}
	LeaveCriticalSection(&DbgLog.csOpDSTLogFile);

	//输出信息到日志文件或者DebugView
	if(DbgLog.nDSTLogEnable==OUTPUT_TO_LOG)//写入日志文件
	{
		EnterCriticalSection(&DbgLog.csOpDSTLogFile);
		if (DbgLog.nDSTLogCreateMode==CREAT_LOG_FILE_BY_CH
			&&DbgLog.lpDSTLogFileHandleList[ch] && (DbgLog.nChTypeForLog[ch]==DST_CH_FOR_LOG))//modified by tlg for Q5314-23
		{
			fprintf(DbgLog.lpDSTLogFileHandleList[ch],"%02d%02d  %02d:%02d:%02d   %s\n",
				t->wMonth, t->wDay, t->wHour, t->wMinute, t->wSecond, p);
			nDstFlushError=fflush(DbgLog.lpDSTLogFileHandleList[ch]);
		}
		else if(DbgLog.lpDSTLogFileHandle)//检查文件句柄
		{
			fprintf(DbgLog.lpDSTLogFileHandle,"%02d%02d  %02d:%02d:%02d   %s\n",
				t->wMonth, t->wDay, t->wHour, t->wMinute, t->wSecond, p);
			nDstFlushError=fflush(DbgLog.lpDSTLogFileHandle);
		}
		LeaveCriticalSection(&DbgLog.csOpDSTLogFile);
	}
	else if(DbgLog.nDSTLogEnable==OUTPUT_TO_DEBUGVIEW)//输出到DebugView
	{
		wsprintf(szInPutDbgInfo,"%s\n", p);
		OutputDebugString(szInPutDbgInfo);
	}
	if(nDstFlushError!=0)
		DbgLog.nDSTLogEnable=0;

}
//+++ end +++	added by wangfeng for os-545, 2011.12.08

//void DSTRouterOnSysCmd(PBOARD_INFO pB, PFIFOMSGITEM pItem)	//masked by wangfeng for os-545, 2011.12.07
void DSTRouterOnSysCmd(PBOARD_INFO pB, PFIFOMSGITEM pItem, BOOL bCasLogDebug)	//added by wangfeng for os-545, 2011.12.07
{
	SYSTEMTIME localtime;
	DWORD dwNum;
    PCH_INFO pCh;
    UCHAR ucCmd;
    WORD wLen;
    PUCHAR pucData;
	char sz[20];

    pCh = &pB->pCh[pItem->Head.wPara];
    ucCmd = pItem->Head.ucCommand;
    wLen = pItem->Head.wDataLen;
    //pucData = pItem->Msg.ucN;	//masked by wangfeng for os-545, 2011.12.07
	//+++start+++	added by wangfeng for os-545, 2011.12.07	
	if(bCasLogDebug)
	{
		dwNum = pItem->Msg.DW1STR1UCN.dw;
		pucData = pItem->Msg.DW1STR1UCN.ucN;
		strcpy(sz, pItem->Msg.DW1STR1UCN.szString);
	}
	else
	{
		dwNum = 0;
		pucData = pItem->Msg.ucN;
		GetLocalTime(&localtime);
		wsprintf(sz, "%02d:%02d:%02d", localtime.wHour, localtime.wMinute, localtime.wSecond);
	}
	//+++ end +++	added by wangfeng for os-545, 2011.12.07

    //if (wLen > 0 && wLen < 255 && (Cfg.wOutputDTRRawData == DST_OUTPUTRAWDATA || Cfg.wOutputDTRRawData == DST_DEBUG))	//masked by wangfeng for os-545, 2011.12.08
	if (wLen > 0 && wLen < 255 && (Cfg.wOutputDTRRawData == DST_OUTPUTRAWDATA || Cfg.wOutputDTRRawData == DST_DEBUG || DbgLog.nDSTLogEnable))	//added by wangfeng for os-545, 2011.12.08
    {
        char szPrint[1000] = "";
        char szTemp[10] = "";

        switch (ucCmd)
        {
        case SYS_DTRC_CH_STATE:
            strcpy(szTemp, "S");
            break;
        case SYS_DTRC_CH_UP_CAS:
            strcpy(szTemp, "U");
            break;
        case SYS_DTRC_CH_DOWN_CAS:
            strcpy(szTemp, "D");
            break;
        case SYS_DTRC_CH_VOX:
            strcpy(szTemp, "V");
            break;
        default:
            break;
        }

        wsprintf(szPrint, "DST ch[%3d] CmdType[%s] Len[%3u] Data--> ", pCh->nAppCh, szTemp, wLen);

        for (int n = 0; n < wLen; n++)
        {
            wsprintf(szTemp, "%2x ", pucData[n]);
            strcat(szPrint, szTemp);
        }

        //OutputDebugString(szPrint);	//masked by wangfeng for os-545, 2011.12.08
		//+++start+++	added by wangfeng for os-545, 2011.12.08
		if(DbgLog.nDSTLogEnable)
			DSTPrintMsg(pCh->nAppCh, szPrint);
		if(Cfg.wOutputDTRRawData == DST_OUTPUTRAWDATA || Cfg.wOutputDTRRawData == DST_DEBUG)
		{	
			//OutputDebugString(szPrint);//modified by tlg for Q5320-88 2012.9.13
			;
		}
		//+++ end +++	added by wangfeng for os-545, 2011.12.08
    }

	//if (((pCh->ucDSTRouterFlag&CT) == CT)				//masked by xudong for sc-6076, 2011.06.07
    //       || ((pCh->ucDSTRouterFlag&S_CT) == S_CT))	//masked by xudong for sc-6076, 2011.06.07
    if ((((pCh->ucDSTRouterFlag&CT) == CT)
            || ((pCh->ucDSTRouterFlag&S_CT) == S_CT))&&(Board[pCh->nBId].bDSTChState))//added by xudong for sc-6076,设置状态机开关,2011.06.07
    {
        //DTRC_OnSysCmd(pB, pItem);	//masked by wangfeng for os-545, 2011.12.07
		DTRC_OnSysCmd(pB, pItem, bCasLogDebug);	//added by wangfeng for os-545, 2011.12.07
    }

    if (Cfg.wOutputDTRRawData == DST_DEBUG && DSTOutputDecodeProcess != NULL)
    {
        //DSTOutputDecodeProcess(pCh->nAppCh, OUTPUTDECODEPROCESS_START, ucCmd, wLen, pucData, NULL);	//masked by wangfeng for os-545, 2011.12.07
		DSTOutputDecodeProcess(dwNum, sz, pCh->nAppCh, OUTPUTDECODEPROCESS_START, ucCmd, wLen, pucData, NULL);	//added by wangfeng for os-545, 2011.12.07
    }

    if ((pCh->ucDSTRouterFlag&AL) == AL)
    {
		//+++start+++	added by wangfeng for sc-3738, 2010.05.13
		if((pCh->wPBXType ==  MERIDIAN) && (pCh->ucPhoneType == 1))
		{
			if(pItem->Head.wPara % 2)
				pItem->Head.wPara -= 1;
		}
		//+++ end +++	added by wangfeng for sc-3738, 2010.05.13
        DSTAnalyseDecode(pB, pItem, bCasLogDebug);
    }

    if (Cfg.wOutputDTRRawData == DST_DEBUG && DSTOutputDecodeProcess != NULL)
    {
        //DSTOutputDecodeProcess(pCh->nAppCh, OUTPUTDECODEPROCESS_END, 0, 0, NULL, NULL);	//masked by wangfeng for os-545, 2011.12.07
		DSTOutputDecodeProcess(dwNum, sz, pCh->nAppCh, OUTPUTDECODEPROCESS_END, 0, 0, NULL, NULL);	//added by wangfeng for os-545, 2011.12.07
    }

    return;
}

#if 0
//+++start+++ added by yjl for SC-702 D信道事件刷新开关, 2008.06.04
BOOL DSTDEventUpdates(PVOID pvA3ChInfo, PDST_EVENT pDSTEvent)
{
    /*--
      功能：过滤D信道重复事件
      返回：TRUE 事件重复 FASLE 不重复
    --*/

    PCH_INFO pCh = (PCH_INFO)pvA3ChInfo;
    PDST_EVENT pTempDSTEvent = &pCh->DEventUpdates_DSTEvent;

    switch (pCh->wPBXType)
    {
    case PANASONIC:
    {
        switch (pDSTEvent->dwEventCode)
        {
        case EVT_DIGIT_PRESSED:
        case EVT_DIGIT_RELEASED:
        case EVT_FUNCTION_BUTTON_PRESSED:
        case EVT_FUNCTION_BUTTON_RELEASED: //这类事件无法处理，例如：客户可能连续按数字键
            return FALSE;

        case EVT_AUDIO_CHANGE:
        {
            if (pDSTEvent->dwSubReason > 0xf)
            {
                return TRUE;
            }
        }

        break;

        case EVT_LINE_LIGHT_OFF:
        case EVT_DND_LIGHT_OFF:
        case EVT_SPEEDDIAL_LIGHT_OFF:
        case EVT_MUTE_LIGHT_OFF:
        case EVT_CONFERENCE_LIGHT_OFF: //直接作为重复事件
            return TRUE;

        default:
            break;
        }
    }

    break;

    /* 其他交换机作不重复处理 */
    default:
        return FALSE;
    }


    if (pTempDSTEvent->dwEventCode == pDSTEvent->dwEventCode &&
            pTempDSTEvent->dwSubReason == pDSTEvent->dwSubReason &&
            pTempDSTEvent->dwXtraInfo == pDSTEvent->dwXtraInfo &&
            pTempDSTEvent->dwDataLength == pDSTEvent->dwDataLength)
    {
        if (pDSTEvent->dwDataLength == 0)
        {
            return TRUE;
        }
        else
        {
            /* 对比数据 */
            if (strcmp((char *)pTempDSTEvent->pucBuffer, (char *)pDSTEvent->pucBuffer) == 0)
            {
                return TRUE;
            }
            else
            {
                memcpy(pTempDSTEvent->pucBuffer, pDSTEvent->pucBuffer, sizeof(UCHAR)*DSTEVENT_BUFFER_MAXLEN);
                return FALSE;
            }
        }
    }
    else
    {
        if (pDSTEvent->dwDataLength == 0)
        {
            pTempDSTEvent->dwEventCode = pDSTEvent->dwEventCode;
            pTempDSTEvent->dwSubReason = pDSTEvent->dwSubReason;
            pTempDSTEvent->dwXtraInfo = pDSTEvent->dwXtraInfo;
            pTempDSTEvent->dwDataLength = pDSTEvent->dwDataLength;
            memset(pTempDSTEvent->pucBuffer, 0, sizeof(UCHAR)*DSTEVENT_BUFFER_MAXLEN);
            return FALSE;
        }
        else
        {
            pTempDSTEvent->dwEventCode = pDSTEvent->dwEventCode;
            pTempDSTEvent->dwSubReason = pDSTEvent->dwSubReason;
            pTempDSTEvent->dwXtraInfo = pDSTEvent->dwXtraInfo;
            pTempDSTEvent->dwDataLength = pDSTEvent->dwDataLength;
            memcpy(pTempDSTEvent->pucBuffer, pDSTEvent->pucBuffer, sizeof(UCHAR)*DSTEVENT_BUFFER_MAXLEN);
            return FALSE;
        }
    }
}
#endif

//重复事件过滤
BOOL DSTDEventUpdates(PVOID pvA3ChInfo, PDST_EVENT pDSTEvent)
{
	UCHAR	ucLightNo;
	UCHAR	ucLightKind;
	PCH_INFO	pCh = (PCH_INFO)pvA3ChInfo;
	PDSTEVENTREPEAT_FILTER_INFO pDSTEventRepeat_Filter;

	pDSTEventRepeat_Filter = &pCh->DSTEventRepeatFilter;
	switch(pDSTEvent->dwEventCode)
	{
	case EVT_ONHOOK:
	case EVT_OFFHOOK:
		if(pDSTEventRepeat_Filter->DSTEventRepeatHookInfo.wEventCode != pDSTEvent->dwEventCode)
		{
			pDSTEventRepeat_Filter->DSTEventRepeatHookInfo.wEventCode = pDSTEvent->dwEventCode;
			pDSTEventRepeat_Filter->DSTEventRepeatLCDInfo.bOutput = TRUE;
			return FALSE;
		}
		else
		{
			return TRUE;
		}
	case EVT_AUDIO_CHANGE:
		if(pDSTEventRepeat_Filter->DSTEventRepeatAudioInfo.wSubReason != pDSTEvent->dwSubReason)
		{
			pDSTEventRepeat_Filter->DSTEventRepeatLCDInfo.bOutput = TRUE;
			pDSTEventRepeat_Filter->DSTEventRepeatAudioInfo.wSubReason = pDSTEvent->dwSubReason;
			return FALSE;
		}
		else
		{
			return TRUE;
		}
	case EVT_LIGHT_ON:
	case EVT_LIGHT_OFF:
	case EVT_LIGHT_FLASHING:
	case EVT_LIGHT_FASTFLASHING:
	case EVT_LIGHT_VERY_FASTFLASHING:
	case EVT_LIGHT_QUICKFLASH:
		ucLightNo = pDSTEvent->dwSubReason & 0xff;
		ucLightKind = ((pDSTEvent->dwSubReason)>>8)&0x3;
		if(ucLightNo >= MAX_LIGHT_EVENT_NUM)
			return FALSE;
		if((pDSTEventRepeat_Filter->DSTEventRepeatLightInfo[ucLightNo].wEventCode != pDSTEvent->dwEventCode)
			||(pDSTEventRepeat_Filter->DSTEventRepeatLightInfo[ucLightNo].ucLightKind != ucLightKind))
		{
			pDSTEventRepeat_Filter->DSTEventRepeatLightInfo[ucLightNo].wEventCode = pDSTEvent->dwEventCode;
			pDSTEventRepeat_Filter->DSTEventRepeatLightInfo[ucLightNo].ucLightKind = ucLightKind;
			return FALSE;
		}
		else
		{
			return TRUE;
		}
	case EVT_LINE_LIGHT_ON:
	case EVT_LINE_LIGHT_OFF:
	case EVT_LINE_LIGHT_FLASHING:
	case EVT_LINE_LIGHT_FASTFLASHING:
	case EVT_LINE_LIGHT_VERY_FASTFLASHING:
	case EVT_LINE_LIGHT_QUICKFLASH:
	case EVT_LINE_LIGHT_WINK:
	case EVT_LINE_LIGHT_SLOW_WINK:
		ucLightNo = pDSTEvent->dwSubReason & 0xff;
		ucLightKind = ((pDSTEvent->dwSubReason)>>8)&0x3;
		if(ucLightNo >= MAX_LIGHT_EVENT_NUM)
			return FALSE;
		if((pDSTEventRepeat_Filter->DSTEventRepeatLineLightInfo[ucLightNo].wEventCode != pDSTEvent->dwEventCode)
			||(pDSTEventRepeat_Filter->DSTEventRepeatLineLightInfo[ucLightNo].ucLightKind != ucLightKind))
		{
			pDSTEventRepeat_Filter->DSTEventRepeatLineLightInfo[ucLightNo].wEventCode = pDSTEvent->dwEventCode;
			pDSTEventRepeat_Filter->DSTEventRepeatLineLightInfo[ucLightNo].ucLightKind = ucLightKind;
			return FALSE;
		}
		else
		{
			return TRUE;
		}
	case EVT_MESSAGE_LIGHT_ON:
	case EVT_MESSAGE_LIGHT_OFF:
	case EVT_MESSAGE_LIGHT_FLASHING:
	case EVT_MESSAGE_LIGHT_FASTFLASHING:
	case EVT_MESSAGE_LIGHT_VERY_FASTFLASHING:
	case EVT_MESSAGE_LIGHT_QUICKFLASH:
	case EVT_MESSAGE_LIGHT_WINK:
	case EVT_MESSAGE_LIGHT_SLOW_WINK:
		if(pDSTEventRepeat_Filter->DSTEventRepeatMsgLightInfo.wEventCode != pDSTEvent->dwEventCode)
		{
			pDSTEventRepeat_Filter->DSTEventRepeatMsgLightInfo.wEventCode = pDSTEvent->dwEventCode;
			return FALSE;
		}
		else
		{
			return TRUE;
		}
	case EVT_SPEAKER_LIGHT_ON:
	case EVT_SPEAKER_LIGHT_OFF:
	case EVT_SPEAKER_LIGHT_FLASHING:
	case EVT_SPEAKER_LIGHT_FASTFLASHING:
	case EVT_SPEAKER_LIGHT_VERY_FASTFLASHING:
	case EVT_SPEAKER_LIGHT_QUICKFLASH:
	case EVT_SPEAKER_LIGHT_WINK:
	case EVT_SPEAKER_LIGHT_SLOW_WINK:
		if(pDSTEventRepeat_Filter->DSTEventRepeatSpeakerLightInfo.wEventCode != pDSTEvent->dwEventCode)
		{
			pDSTEventRepeat_Filter->DSTEventRepeatSpeakerLightInfo.wEventCode = pDSTEvent->dwEventCode;
			return FALSE;
		}
		else
		{
			return TRUE;
		}
	case EVT_INTERCOM_LIGHT_ON:
	case EVT_INTERCOM_LIGHT_OFF:
	case EVT_INTERCOM_LIGHT_FLASHING:
	case EVT_INTERCOM_LIGHT_FASTFLASHING:
	case EVT_INTERCOM_LIGHT_VERY_FASTFLASHING:
	case EVT_INTERCOM_LIGHT_QUICKFLASH:
	case EVT_INTERCOM_LIGHT_WINK:
	case EVT_INTERCOM_LIGHT_SLOW_WINK:
		if(pDSTEventRepeat_Filter->DSTEventRepeatIntercomLightInfo.wEventCode != pDSTEvent->dwEventCode)
		{
			pDSTEventRepeat_Filter->DSTEventRepeatIntercomLightInfo.wEventCode = pDSTEvent->dwEventCode;
			return FALSE;
		}
		else
		{
			return TRUE;
		}
	case EVT_SPEEDDIAL_LIGHT_ON:
	case EVT_SPEEDDIAL_LIGHT_OFF:
	case EVT_SPEEDDIAL_LIGHT_FLASHING:
	case EVT_SPEEDDIAL_LIGHT_FASTFLASHING:
	case EVT_SPEEDDIAL_LIGHT_VERY_FASTFLASHING:
	case EVT_SPEEDDIAL_LIGHT_QUICKFLASH:
	case EVT_SPEEDDIAL_LIGHT_WINK:
	case EVT_SPEEDDIAL_LIGHT_SLOW_WINK:
		if(pDSTEventRepeat_Filter->DSTEventRepeatSpeeddialLightInfo.wEventCode != pDSTEvent->dwEventCode)
		{
			pDSTEventRepeat_Filter->DSTEventRepeatSpeeddialLightInfo.wEventCode = pDSTEvent->dwEventCode;
			return FALSE;
		}
		else
		{
			return TRUE;
		}
	case EVT_DND_LIGHT_ON:
	case EVT_DND_LIGHT_OFF:
	case EVT_DND_LIGHT_FLASHING:
	case EVT_DND_LIGHT_FASTFLASHING:
	case EVT_DND_LIGHT_VERY_FASTFLASHING:
	case EVT_DND_LIGHT_QUICKFLASH:
	case EVT_DND_LIGHT_WINK:
	case EVT_DND_LIGHT_SLOW_WINK:
		if(pDSTEventRepeat_Filter->DSTEventRepeatDNDLightInfo.wEventCode != pDSTEvent->dwEventCode)
		{
			pDSTEventRepeat_Filter->DSTEventRepeatDNDLightInfo.wEventCode = pDSTEvent->dwEventCode;
			return FALSE;
		}
		else
		{
			return TRUE;
		}
	case EVT_MUTE_LIGHT_ON:
	case EVT_MUTE_LIGHT_OFF:
	case EVT_MUTE_LIGHT_FLASHING:
	case EVT_MUTE_LIGHT_FASTFLASHING:
	case EVT_MUTE_LIGHT_VERY_FASTFLASHING:
	case EVT_MUTE_LIGHT_QUICKFLASH:
	case EVT_MUTE_LIGHT_WINK:
	case EVT_MUTE_LIGHT_SLOW_WINK:
		if(pDSTEventRepeat_Filter->DSTEventRepeatMuteLightInfo.wEventCode != pDSTEvent->dwEventCode)
		{
			pDSTEventRepeat_Filter->DSTEventRepeatMuteLightInfo.wEventCode = pDSTEvent->dwEventCode;
			return FALSE;
		}
		else
		{
			return TRUE;
		}
	case EVT_CONFERENCE_LIGHT_ON:
	case EVT_CONFERENCE_LIGHT_OFF:
	case EVT_CONFERENCE_LIGHT_FLASHING:
	case EVT_CONFERENCE_LIGHT_FASTFLASHING:
	case EVT_CONFERENCE_LIGHT_VERY_FASTFLASHING:
	case EVT_CONFERENCE_LIGHT_QUICKFLASH:
	case EVT_CONFERENCE_LIGHT_WINK:
	case EVT_CONFERENCE_LIGHT_SLOW_WINK:
		if(pDSTEventRepeat_Filter->DSTEventRepeatConferenceLightInfo.wEventCode != pDSTEvent->dwEventCode)
		{
			pDSTEventRepeat_Filter->DSTEventRepeatConferenceLightInfo.wEventCode = pDSTEvent->dwEventCode;
			return FALSE;
		}
		else
		{
			return TRUE;
		}
	case EVT_FEATURE_LIGHT_ON:
	case EVT_FEATURE_LIGHT_OFF:
	case EVT_FEATURE_LIGHT_FLASHING:
	case EVT_FEATURE_LIGHT_FASTFLASHING:
	case EVT_FEATURE_LIGHT_VERY_FASTFLASHING:
	case EVT_FEATURE_LIGHT_QUICKFLASH:
	case EVT_FEATURE_LIGHT_WINK:
	case EVT_FEATURE_LIGHT_SLOW_WINK:
		if(pDSTEventRepeat_Filter->DSTEventRepeatFeatureLightInfo.wEventCode != pDSTEvent->dwEventCode)
		{
			pDSTEventRepeat_Filter->DSTEventRepeatFeatureLightInfo.wEventCode = pDSTEvent->dwEventCode;
			return FALSE;
		}
		else
		{
			return TRUE;
		}
	case EVT_MIC_LIGHT_ON:
	case EVT_MIC_LIGHT_OFF:
	case EVT_MIC_LIGHT_FLASHING:
	case EVT_MIC_LIGHT_FASTFLASHING:
	case EVT_MIC_LIGHT_VERY_FASTFLASHING:
	case EVT_MIC_LIGHT_QUICKFLASH:
	case EVT_MIC_LIGHT_WINK:
	case EVT_MIC_LIGHT_SLOW_WINK:
		if(pDSTEventRepeat_Filter->DSTEventRepeatMicLightInfo.wEventCode != pDSTEvent->dwEventCode)
		{
			pDSTEventRepeat_Filter->DSTEventRepeatMicLightInfo.wEventCode = pDSTEvent->dwEventCode;
			return FALSE;
		}
		else
		{
			return TRUE;
		}
	case EVT_ANSWER_LIGHT_ON:
	case EVT_ANSWER_LIGHT_OFF:
	case EVT_ANSWER_LIGHT_FLASHING:
	case EVT_ANSWER_LIGHT_FASTFLASHING:
	case EVT_ANSWER_LIGHT_VERY_FASTFLASHING:
	case EVT_ANSWER_LIGHT_QUICKFLASH:
	case EVT_ANSWER_LIGHT_WINK:
	case EVT_ANSWER_LIGHT_SLOW_WINK:
		if(pDSTEventRepeat_Filter->DSTEventRepeatAnswerLightInfo.wEventCode != pDSTEvent->dwEventCode)
		{
			pDSTEventRepeat_Filter->DSTEventRepeatAnswerLightInfo.wEventCode = pDSTEvent->dwEventCode;
			return FALSE;
		}
		else
		{
			return TRUE;
		}
	case EVT_RING_ON:
	case EVT_RING_LIGHT_ON:
	case EVT_RING_LIGHT_FLASHING:
	case EVT_RING_LIGHT_FASTFLASHING:
	case EVT_RING_LIGHT_VERY_FASTFLASHING:
	case EVT_RING_LIGHT_QUICKFLASH:
	case EVT_RING_LIGHT_WINK:
	case EVT_RING_LIGHT_SLOW_WINK:
		pDSTEventRepeat_Filter->DSTEventRepeatRingoffInfo.bOutput = TRUE;
		return FALSE;
	case EVT_FLASH_BUTTON_PRESSED:
	case EVT_FLASH_BUTTON_RELEASED:
		if(pDSTEventRepeat_Filter->DSTEventRepeatFlashBtnInfo.wEventCode != pDSTEvent->dwEventCode)
		{
			pDSTEventRepeat_Filter->DSTEventRepeatFlashBtnInfo.wEventCode = pDSTEvent->dwEventCode;
			return FALSE;
		}
		else
		{
			return TRUE;
		}
	case EVT_RING_OFF:
	case EVT_RING_LIGHT_OFF:
		if(pDSTEventRepeat_Filter->DSTEventRepeatRingoffInfo.bOutput)
		{
			pDSTEventRepeat_Filter->DSTEventRepeatRingoffInfo.bOutput = FALSE;
			return FALSE;
		}
		else
		{
			return TRUE;
		}
	case EVT_MESSAGE_CHANGE:
		if(strcmp((char *)pDSTEventRepeat_Filter->DSTEventRepeatLCDInfo.pucBuffer, (char *)pDSTEvent->pucBuffer) != 0)
		{
			memset(pDSTEventRepeat_Filter->DSTEventRepeatLCDInfo.pucBuffer, 0 , DSTEVENT_BUFFER_MAXLEN);
			memcpy(pDSTEventRepeat_Filter->DSTEventRepeatLCDInfo.pucBuffer, pDSTEvent->pucBuffer, pDSTEvent->dwDataLength);
			return FALSE;
		}
		else
		{
			if(pDSTEventRepeat_Filter->DSTEventRepeatLCDInfo.bOutput)
			{
				pDSTEventRepeat_Filter->DSTEventRepeatLCDInfo.bOutput = FALSE;
				return FALSE;
			}
			else
			{
				return TRUE;
			}
		}
	default:
		return FALSE;
	}
}
//重复事件过滤

//+++ end +++ added by yjl for SC-702 D信道事件刷新开关, 2008.06.04


//重复事件过滤

//void DSTRouterReturnDSTEvent(PVOID pvA3ChInfo, PDST_EVENT pDSTEvent)	//masked by wangfeng for os-414, 2011.09.01
void DSTRouterReturnDSTEvent(PVOID pvA3ChInfo, PDST_EVENT pDSTEvent, BOOL* pbVoxChSelectAutoSet, PWORD pwVoxChSelect)	//added by wangfeng for os-414, 2011.09.01
{
	//+++start+++	added by wangfeng for os-414, 2011.09.01
	PCH_INFO pCh;

	if(pbVoxChSelectAutoSet != NULL && pwVoxChSelect != NULL)
	{
		if(*pbVoxChSelectAutoSet == TRUE)
		{
			pCh = (PCH_INFO)pvA3ChInfo;
			SetVoxChSelect(pCh, *pwVoxChSelect);
		}
	}
	//+++ end +++	added by wangfeng for os-414, 2011.09.01
    //+++start+++ added by yjl for SC-702 D信道事件刷新开关, 2008.06.04
    if (Cfg.bDEventUpdates == FALSE)
    {
        if (DSTDEventUpdates(pvA3ChInfo, pDSTEvent) == TRUE)
        {
            return;
        }
    }

    //+++ end +++ added by yjl for SC-702 D信道事件刷新开关, 2008.06.04

    DSTAnalyseReturnDSTEvent(pvA3ChInfo, pDSTEvent);

    if (Cfg.wOutputDTRRawData == DST_DEBUG && DSTOutputDecodeProcess != NULL)
    {
        //PCH_INFO pCh = (PCH_INFO)pvA3ChInfo;	//masked by wangfeng for os-414, 2011.09.01
		pCh = (PCH_INFO)pvA3ChInfo;	//added by wangfeng for os-414, 2011.09.01
        //DSTOutputDecodeProcess(pCh->nAppCh, OUTPUTDECODEPROCESS_RTNEVENT, 0, 0, NULL, (PVOID)pDSTEvent);	//masked by wangfeng for os-545, 2011.12.07
		DSTOutputDecodeProcess(-1, "", pCh->nAppCh, OUTPUTDECODEPROCESS_RTNEVENT, 0, 0, NULL, (PVOID)pDSTEvent);	//added by wangfeng for os-545, 2011.12.07
    }

    return;
}

//BOOL DSTRouterSendRawData2A3(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)	//masked by wangfeng for os-545, 2011.12.07
BOOL DSTRouterSendRawData2A3(DWORD dwNum, PCHAR pszTime, PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)	//added by wangfeng for os-545, 2011.12.07
{
    PBOARD_INFO pB = &Board[pCh->nBId];
    FIFOMSGITEM Item;

    if (Cfg.wOutputDTRRawData == DST_DEBUG)
    {
        if (ucCmd == 0xff)
        {
            DSTOutputDecodeProcess = (LPFNDSTOUTPUTDECODEPROCESS)pucData;
        }
        else
        {
            if (wLen <= MAX_MSGBYTES && wLen > 0)
            {
                Item.Head.wPara = pCh->nBCh;
                Item.Head.ucCommand = ucCmd;
                Item.Head.wDataLen = wLen;
                //memcpy(Item.Msg.ucN, pucData, wLen);	//masked by wangfeng for os-545, 2011.12.07
                //DSTRouterOnSysCmd(pB, &Item);			//masked by wangfeng for os-545, 2011.12.07
				//+++start+++	added by wangfeng for os-545, 2011.12.07
				Item.Msg.DW1STR1UCN.dw = dwNum;
				strcpy(Item.Msg.DW1STR1UCN.szString, pszTime);
                memcpy(Item.Msg.DW1STR1UCN.ucN, pucData, wLen);
                DSTRouterOnSysCmd(pB, &Item, TRUE);
				//+++ end +++	added by wangfeng for os-545, 2011.12.07
            }
        }
    }
    else
    {
        return FALSE;
    }

    return TRUE;
}

int DSTRouterGetLCDStr(PCH_INFO pCh, LPSTR pszLCDStr)
{
    int nResult;

    if ((pCh->ucDSTRouterFlag&S_AL) == S_AL)
    {
        nResult = DSTAnalyseGetLCDStr(pCh, pszLCDStr);
    }
    else
    {
        nResult = DTRCGetLCDStr(pCh, pszLCDStr);
    }

    return nResult;
}

char* DSTRouterGetLCDStrA(PCH_INFO pCh)
{
    if ((pCh->ucDSTRouterFlag&S_AL) == S_AL)
    {
        return DSTAnalyseGetLCDStrA(pCh);
    }
    else
    {
        return DTRCGetLCDStrA(pCh);
    }

    return NULL;
}

int DSTRouterGetDKeyStr(PCH_INFO pCh, LPSTR pszDKeyStr)
{
    int nResult;

    if ((pCh->ucDSTRouterFlag&S_AL) == S_AL)
    {
        nResult = DSTAnalyseGetDKeyStr(pCh, pszDKeyStr);
    }
    else
    {
        nResult = DTRCGetDKeyStr(pCh, pszDKeyStr);
    }

    return nResult;
}

void DSTRouterClearDKeyStr(PCH_INFO pCh)
{
    if ((pCh->ucDSTRouterFlag&S_AL) == S_AL)
    {
        DSTAnalyseClearDKeyStr(pCh);
    }
    else
    {
        DTRCClearDKeyStr(pCh);
    }

    return;
}

//+++start+++ added by lgj for 24DST Release, 2007.01.15
void DSTStopRing(PCH_INFO pCh)
{
    if (pCh->DTRCOp.bAllowRingClose)
    {
        ++pCh->DTRCOp.wRingtime;
    }
    else
    {
        pCh->DTRCOp.wRingtime = 0;
    }

    if (pCh->DTRCOp.wRingtime > 687)
    {
        if (pCh->DTRCOp.bAllowRingClose)
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, 1, NULL);
        }

        pCh->DTRCOp.wRingtime = 0;

        pCh->DTRCOp.bAllowRingClose = FALSE;
    }
}

//+++ end +++ added by lgj for 24DST Release, 2007.01.15

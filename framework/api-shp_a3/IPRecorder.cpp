#include "shssm.h"
#include "IPRecorder.h"
#include "hwdll.h"
#include "SipExport.h"
map<__int64,PCH_INFO> g_mSessionId_Ch;	//存放SessionId与ch之间的对应关系
tagCFG_IPR g_IPRInfo;  
FILE* g_LogFileHandler = NULL;

#ifdef WIN32
#define MasterDllName "record_master.dll"
#else
#define MasterDllName "librecord_master.so"
#endif
HINSTANCE	g_hDllInstance;

extern void ChannelToNextStep(PCH_INFO pCh, int nNewStep);
BOOL bIPRRInit = FALSE;
//用于监听链接情况
bool ListenFn(IPR_Addr ipAddr,int nFlag);

//通过IP和端口判断是哪个Slaver
int GetSlaverID(IPR_Addr ipAddr);

pfnMSInitIPRR MSInitIPRR;
pfnMSConnect MSConnect;
pfnMSUnInitIPRR MSUnInitIPRR;
pfnMSInitSlaver MSInitSlaver;
pfnMSRecToFile MSRecToFile;
pfnMSPauseRecToFile MSPauseRecToFile;
pfnMSRestartRecToFile MSRestartRecToFile;
pfnMSStopRecToFile MSStopRecToFile;
pfnMSRecToMem MSRecToMem;
pfnMSStopRecToMem MSStopRecToMem;
pfnMSStartRecSlaver MSStartRecSlaver;
pfnMSCloseRecSlaver MSCloseRecSlaver;
pfnMSActiveSession MSActiveSession;
pfnMSDeActiveSession MSDeActiveSession;
pfnMSActiveAndRec MSActiveAndRec;
pfnMSDeActiveAndStopRec MSDeActiveAndStopRec;
pfnMSRegMsgCallBack MSRegMsgCallBack;
pfnSendInfo	MSSendInfo;

BOOL CheckIPRRSupport()
{
	int nBId;

	for (nBId = 0; nBId < Cfg.nTotalBoards; nBId++)
	{
		if (Board[nBId].nState != BS_USABLE) continue;

		if(Cfg.nBoardModel[nBId] == SSM_IPR_R_SOFT)
			return TRUE;
	}

	return FALSE;
}

BOOL CheckIPRASupport()
{
	int nBId;

	for (nBId = 0; nBId < Cfg.nTotalBoards; nBId++)
	{
		if (Board[nBId].nState != BS_USABLE) continue;

		if(Cfg.nBoardModel[nBId] == SSM_IPR_A_SOFT)
			return TRUE;
	}

	return FALSE;
}

void FreeDLL();

BOOL LoadDll(LPSTR ErrMsg)
{

	g_hDllInstance = LoadLibrary(MasterDllName);

	if(NULL == g_hDllInstance)
	{
		wsprintf(ErrMsg, "Load SynGCI dll Failed! %s", MasterDllName);
		return FALSE;
	}	
	MSStopRecToMem = (pfnMSStopRecToMem)GetProcAddress(g_hDllInstance,"MSStopRecToMem");
	if (NULL == MSStopRecToMem)
	{
		wsprintf(ErrMsg, "Init error: \"MSStopRecToMem()\" not found! DLL=%s!", MasterDllName);
		FreeDLL();
		return FALSE;
	}
	MSInitIPRR = (pfnMSInitIPRR)GetProcAddress(g_hDllInstance, "MSInitIPRR");
	if(NULL == MSInitIPRR)
	{
		wsprintf(ErrMsg, "Init error: \"MSInitIPRR()\" not found! DLL=%s!", MasterDllName);
		FreeDLL();
		return FALSE;
	}

	MSUnInitIPRR = (pfnMSUnInitIPRR)GetProcAddress(g_hDllInstance, "MSUnInitIPRR");
	if(NULL == MSUnInitIPRR)
	{
		wsprintf(ErrMsg, "Init error: \"MSUnInitIPRR()\" not found! DLL=%s!", MasterDllName);
		FreeDLL();
		return FALSE;
	}
	
	MSInitSlaver = (pfnMSInitSlaver)GetProcAddress(g_hDllInstance, "MSInitSlaver");
	if(NULL == MSInitSlaver)
	{
		wsprintf(ErrMsg, "Init error: \"MSInitSlaver()\" not found! DLL=%s!", MasterDllName);
		FreeDLL();
		return FALSE;
	}

	MSRecToFile = (pfnMSRecToFile)GetProcAddress(g_hDllInstance, "MSRecToFile");
	if(NULL == MSRecToFile)
	{
		wsprintf(ErrMsg, "Init error: \"MSRecToFile()\" not found! DLL=%s!", MasterDllName);
		FreeDLL();
		return FALSE;
	}

	MSPauseRecToFile = (pfnMSPauseRecToFile)GetProcAddress(g_hDllInstance, "MSPauseRecToFile");
	if(NULL == MSPauseRecToFile)
	{
		wsprintf(ErrMsg, "Init error: \"MSPauseRecToFile()\" not found! DLL=%s!", MasterDllName);
		FreeDLL();
		return FALSE;
	}

	MSRestartRecToFile = (pfnMSRestartRecToFile)GetProcAddress(g_hDllInstance, "MSRestartRecToFile");
	if(NULL == MSRestartRecToFile)
	{
		wsprintf(ErrMsg, "Init error: \"MSRestartRecToFile()\" not found! DLL=%s!", MasterDllName);
		FreeDLL();
		return FALSE;
	}

	MSStopRecToFile = (pfnMSStopRecToFile)GetProcAddress(g_hDllInstance, "MSStopRecToFile");
	if(NULL == MSStopRecToFile)
	{
		wsprintf(ErrMsg, "Init error: \"MSStopRecToFile()\" not found! DLL=%s!", MasterDllName);
		FreeDLL();
		return FALSE;
	}

	MSRecToMem = (pfnMSRecToMem)GetProcAddress(g_hDllInstance, "MSRecToMem");
	if(NULL == MSRecToMem)
	{
		wsprintf(ErrMsg, "Init error: \"MSRecToMem()\" not found! DLL=%s!", MasterDllName);
		FreeDLL();
		return FALSE;
	}

	MSStartRecSlaver = (pfnMSStartRecSlaver)GetProcAddress(g_hDllInstance, "MSStartRecSlaver");
	if(NULL == MSStartRecSlaver)
	{
		wsprintf(ErrMsg, "Init error: \"MSStartRecSlaver()\" not found! DLL=%s!", MasterDllName);
		FreeDLL();
		return FALSE;
	}

	MSCloseRecSlaver = (pfnMSCloseRecSlaver)GetProcAddress(g_hDllInstance, "MSCloseRecSlaver");
	if(NULL == MSCloseRecSlaver)
	{
		wsprintf(ErrMsg, "Init error: \"MSCloseRecSlaver()\" not found! DLL=%s!", MasterDllName);
		FreeDLL();
		return FALSE;
	}

	MSActiveSession = (pfnMSActiveSession)GetProcAddress(g_hDllInstance, "MSActiveSession");
	if(NULL == MSActiveSession)
	{
		wsprintf(ErrMsg, "Init error: \"MSActiveSession()\" not found! DLL=%s!", MasterDllName);
		FreeDLL();
		return FALSE;
	}

	MSDeActiveSession = (pfnMSDeActiveSession)GetProcAddress(g_hDllInstance, "MSDeActiveSession");
	if(NULL == MSDeActiveSession)
	{
		wsprintf(ErrMsg, "Init error: \"MSDeActiveSession()\" not found! DLL=%s!", MasterDllName);
		FreeDLL();
		return FALSE;
	}

//	MSActiveAndRec = (pfnMSActiveAndRec)GetProcAddress(g_hDllInstance, "MSActiveAndRec");
//	if(NULL == MSActiveAndRec)
//	{
//		wsprintf(ErrMsg, "Init error: \"MSActiveAndRec()\" not found! DLL=%s!", MasterDllName);
//		FreeDLL();
//		return FALSE;
//	}

//	MSDeActiveAndStopRec = (pfnMSDeActiveAndStopRec)GetProcAddress(g_hDllInstance, "MSDeActiveAndStopRec");
//	if(NULL == MSDeActiveAndStopRec)
//	{
//		wsprintf(ErrMsg, "Init error: \"MSDeActiveAndStopRec()\" not found! DLL=%s!", MasterDllName);
//		FreeDLL();
//		return FALSE;
//	}

	MSRegMsgCallBack = (pfnMSRegMsgCallBack)GetProcAddress(g_hDllInstance, "MSRegMsgCallBack");
	if(NULL == MSRegMsgCallBack)
	{
		wsprintf(ErrMsg, "Init error: \"MSRegMsgCallBack()\" not found! DLL=%s!", MasterDllName);
		FreeDLL();
		return FALSE;
	}

	MSSendInfo = (pfnSendInfo)GetProcAddress(g_hDllInstance, "SendInfo");
	if(NULL == MSSendInfo)
	{
		wsprintf(ErrMsg, "Init error: \"SendInfo()\" not found! DLL=%s!", MasterDllName);
		FreeDLL();
		return FALSE;
	}
	MSConnect = (pfnMSConnect)GetProcAddress(g_hDllInstance,"MSConnect");
	if(NULL == MSConnect)
	{
		wsprintf(ErrMsg, "Init error: \"MSConnect()\" not found! DLL=%s!", MasterDllName);
		FreeDLL();
		return FALSE;
	}
	return TRUE;
}


void FreeDLL()
{
	if(NULL != g_hDllInstance)
	{
		FreeLibrary(g_hDllInstance);
		g_hDllInstance = NULL;
	}
}

BOOL LoadIPRRConfig(int nBId,LPSTR lpFile)
{
	 char lpSec[256];
	 char szKey[256], szTemp[100];
	 char temp[32]={0};
	 char seps[]=".";
	 char* token=NULL;
	 char* pSafe=NULL;
	 int a=0,b=0,c=0,d=0;
	 int nDotNum=0;
	if(!lpFile) return FALSE;

	sprintf(lpSec,"BoardId=%d",nBId);
	//获取本地IP
	strcpy(szKey,"RecMasterIP");
	GetPrivateProfileString(lpSec,szKey,"127.0.0.1",g_IPRInfo.szRecorderServerIP,sizeof(g_IPRInfo.szRecorderServerIP),lpFile);
	strcpy(temp,g_IPRInfo.szRecorderServerIP);
	token=strtok_r(temp,seps,&pSafe);
	 while (token)
	{
		 ++nDotNum;
		token=strtok_r(NULL,seps,&pSafe);
	}
	 if (nDotNum<4)
	 {
		strcpy(szSsmErrMsg,"Server IP may be non't Correct");
	 }
	 else
	 {
		 sscanf(temp,"%d.%d.%d.%d",&a,&b,&c,&d);
		 if ((a>255 || a<0) || (b>255 || b<0) || (b>255 || b<0) || (b>255 || b<0))
		 {
			strcpy(szSsmErrMsg,"Server IP is non't Correct");
			return FALSE;
		 }
	 }

	//获取本地端口
	strcpy(szKey,"RecMasterPort");
	g_IPRInfo.nRecorderServerPort = GetPrivateProfileInt(lpSec, szKey, 9888, lpFile);	 
	if (g_IPRInfo.nRecorderServerPort<=0)
	{
		strcpy(szSsmErrMsg,"Server Port may cause unexpected error");
		return false;
	}

	//以下几个配置项的值用于初始化Slaver===========	
	g_IPRInfo.nRcvTimeSpan = GetPrivateProfileInt(lpSec, "RcvTimeSpan", 20, lpFile);	//接收线程的工作周期，slaver端多长时间接收一次RTP数据，默认值为20
	g_IPRInfo.nCodecInBufferSize = GetPrivateProfileInt(lpSec, "CodecInBufferSize", 4096, lpFile);	//临时存放等待解码的缓冲区的大小，单位为字节，默认值为4096
	g_IPRInfo.nSlaverLogLevel = GetPrivateProfileInt(lpSec, "SlaverLogLevel", 0, lpFile);	//Slaver端的日志等级，0系统级错误，1普通出错，2警告，3普通信息，4调试信息
	g_IPRInfo.nSlaverLogType = GetPrivateProfileInt(lpSec, "SlaverLogType", 3, lpFile);	//Slaver端的日子显示方式，0在控制台输出，1在slaver端的DbgView输出，2在slaver端的log文件输出，3传回master，默认值为3
	g_IPRInfo.nRTPTimeOut = GetPrivateProfileInt(lpSec, "RTPTimeOut", 15, lpFile);	//多少时间检测不到RTP，自动停止录音,值为0时表示不进行RTP超时检测
	g_IPRInfo.nRecordStateReturnTime = GetPrivateProfileInt(lpSec,"RecordStateReturnTime",300,lpFile);
	GetPrivateProfileString(lpSec, "RecorderJitterBuffer", "1280,3200", szTemp, 20, lpFile);
	sscanf((const char *)szTemp, "%d,%d", &g_IPRInfo.nMinRecorderJitterBuffer, &g_IPRInfo.nMaxRecorderJitterBuffer);
	//=============================================

	//其他相关配置，代码需要后续添加
	g_IPRInfo.nTotalAuthChNO = HwGetAuthChNum(nBId);	//这个应该是从配置项获取的


	return TRUE;
}

BOOL InitIPRR(int nBId,LPSTR lpFile)
{
	if(!LoadDll(szSsmErrMsg))
		return (bIPRRInit = FALSE);
	
	if(!LoadIPRRConfig(nBId,lpFile))
	{
		FreeDLL();
		return (bIPRRInit = FALSE);
	}
	
	InitializeCriticalSection(&g_IPRInfo.sec);
	
	if(!MSInitIPRR(ListenFn,g_IPRInfo.szRecorderServerIP,g_IPRInfo.nRecorderServerPort,szSsmErrMsg))
	{
		FreeDLL();
		DeleteCriticalSection(&g_IPRInfo.sec);
		return (bIPRRInit = FALSE);
	}

	//注册回调函数
	MSRegMsgCallBack(ID_SM_HEARTBEAT,MsgHeartBeat);
	MSRegMsgCallBack(ID_SM_DISCONNECT_SS,MsgDisconnect_SS);
	MSRegMsgCallBack(ID_SM_STOP_REC,MsgStopRec);
	MSRegMsgCallBack(ID_SM_REPORT_DTMF_INFO,MsgReportDTMFInfo);
	MSRegMsgCallBack(ID_SM_REC_DATA,MsgRcvRecData);
	MSRegMsgCallBack(ID_SM_REPORT_REC_INFO,MsgReportRecInfo);
	MSRegMsgCallBack(ID_SM_LOG_INFO_CB,MsgLogInfo_CB);
	MSRegMsgCallBack(ID_SM_REPORT_COMPUTER_INFO,MsgReportComputerInfo);
	MSRegMsgCallBack(ID_SM_REQUEST_CB,MsgRequest_CB);

	g_LogFileHandler = fopen("ipr_trace.log", "w+");
	if(NULL == g_LogFileHandler)
	{
		wsprintf(szSsmErrMsg,"SynIPRecorder create log file failed!\n");
		MSUnInitIPRR();
		FreeDLL();
		DeleteCriticalSection(&g_IPRInfo.sec);
		return (bIPRRInit = FALSE);
	}

//	InitializeCriticalSection(&g_IPRInfo.sec);

	bIPRRInit = TRUE;
	g_IPRInfo.nNowMaxSlaverId = 0;

	g_IPRInfo.bHasKey = FALSE;
	
	return TRUE;
}

void UnInitIPRR()
{
	vector<pClientInfo>::iterator iter;	
	
	if(!bIPRRInit)
		return;

	SmartLock slock(&g_IPRInfo.sec);
	slock.SLock();

	for(iter = g_IPRInfo.vClntInfo.begin(); iter < g_IPRInfo.vClntInfo.end(); iter++)
	{
		if((*iter)->bStarted)
		{
			MSCloseRecSlaver((*iter)->ipAddr);
			(*iter)->bStarted = FALSE;
		}
		free(*iter);
	}
	g_IPRInfo.vClntInfo.clear();

	g_mSessionId_Ch.clear();

	slock.SUnLock();

	if(g_hDllInstance)
		MSUnInitIPRR();

	FreeDLL();

	DeleteCriticalSection(&g_IPRInfo.sec);

	if(NULL != g_LogFileHandler)
	{
		fclose(g_LogFileHandler);
		g_LogFileHandler = NULL;
	}
	g_IPRInfo.nTotalAuthChNO = 0;
	g_IPRInfo.nUsefulChNO = 0;
	g_IPRInfo.nIPRRAppCHNum = 0;
	bIPRRInit = FALSE;
}

BOOL IPRPauseRecToFile(PCH_INFO pCh)
{
	IPR_Addr ipAddr;
	DWORD dwSessionId;
	PREC_OP pRecOp;
	
	if(pCh->IPR_Info.pTagetSlaver == NULL)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "Ch %d has no Target Slaver!", pCh->nAppCh/*pCh->nBCh*/);
		return FALSE;//这里后续还需要补充
	}
	
	if(pCh->CallOp.wCallStep != S_IPR_USING)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "Ch %d has not bind with a session or communicating with slaver!", pCh->nAppCh/*pCh->nBCh*/);
		return -1;
	}	

	pRecOp = &pCh->RecOp;
	if(pRecOp->nRecType == REC_FILE_PAUSED)
	{
		wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Channel recording process already paused!");
        return FALSE;
	}
	
	//pCh->RecOp.nRecType = REC_FILE_PAUSED;
	ChannelToNextStep(pCh, S_IPR_COMMUNICATING);
	ipAddr.nLLaddr = pCh->IPR_Info.pTagetSlaver->ipAddr.nLLaddr;
	dwSessionId = pCh->IPR_Info.dwSessionId;
	if(MSPauseRecToFile(ipAddr,dwSessionId) == -1)
		ChannelToNextStep(pCh,S_IPR_USING);
	
	return TRUE;
}

BOOL IPRRestartRecToFile(PCH_INFO pCh)
{
	IPR_Addr ipAddr;
	DWORD dwSessionId;
	PREC_OP pRecOp;
	
	if(pCh->IPR_Info.pTagetSlaver == NULL)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "Ch %d has no Target Slaver!", pCh->nAppCh/*pCh->nBCh*/);
		return FALSE;//这里后续还需要补充
	}
	if(pCh->CallOp.wCallStep != S_IPR_USING)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "Ch %d has not bind with a session or communicating with slaver!", pCh->nAppCh/*pCh->nBCh*/);
		return -1;
	}
	pRecOp = &pCh->RecOp;
	if(pRecOp->nRecType != REC_FILE_PAUSED)
	{
		wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Recording process not paused!");
        return FALSE;
	}
	
	//pRecOp->nRecType = REC_FILE;
	ChannelToNextStep(pCh, S_IPR_COMMUNICATING);
	ipAddr.nLLaddr = pCh->IPR_Info.pTagetSlaver->ipAddr.nLLaddr;
	dwSessionId = pCh->IPR_Info.dwSessionId;
	if(MSRestartRecToFile(ipAddr,dwSessionId) == -1)
	{
		ChannelToNextStep(pCh,S_IPR_USING);
	}
	
	return TRUE;
}

BOOL IPRRecToMem(PCH_INFO pCh, int nFormat, LPBYTE pBuf, DWORD dwBufSize, DWORD dwStartOffset)
{
	IPR_Addr ipAddr;
    UCHAR ucWatchDog = 0; //Added by xxb for DTMF Stop record error,2003.2.19
    PREC_OP p = &pCh->RecOp;
    PRECMDL_OP pRecCh = &pCh->RecMdlOp;
    int   nCodec;
	int nRecOtherType = 0;
	if(!g_IPRInfo.bHasKey || HwGetAuthChNum(pCh->nBId) != g_IPRInfo.nTotalAuthChNO)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPRecorder card can't detected usb key!");
		return FALSE;
	}
	if(HwGetAuthExpired(pCh->nBId) == TRUE)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "SynIPAnalyzer card USB key authorization expired!");
		return FALSE;
	}
	if(pCh->CallOp.wCallStep != S_IPR_USING)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "Ch %d has not bind with a session or communicating with slaver!", pCh->nAppCh/*pCh->nBCh*/);
		return FALSE;
	}
    if (nFormat == -1) nCodec = p->nDfltRecCodec;
    else              nCodec = nFormat;

    if (dwStartOffset >= dwBufSize)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Parameter out of range! StartOffset=%ld, BufSize=%ld", dwStartOffset, dwBufSize);
        return FALSE;
    }

    if (nCodec != A_LAW
            && nCodec != U_LAW
			&& nCodec != PCM_8 //Add by pgy SC-3069 for PCM8 Mem Rec,2009/06/10
            && nCodec != PCM_16 //add by jyp for SC-4865
            //  && nCodec != ADPCM   //masked by mengjin for VOX Rec,2005.7.11
            && (nCodec != ADPCM || !pCh->RecOp.bEnADPCMRec)  //added by mengjin for VOX Rec,2005.7.11
            && (nCodec != MP3 || !pCh->RecOp.bEnMp3Rec)
            && (nCodec != G729A || !pCh->RecOp.bEnG729ARec) //added by yxh for DTR Support RecToMem, 2006.05.24
            && (nCodec != VOX || !pCh->RecOp.bEnVOXRec)      //added by mengjin for VOX Rec,2005.7.11
            && (nCodec != GSM || !(Cfg.nGsmCodecEnable&0x1)) //added by cxq for GSM RecToMem, 2006.08.21
            && (nCodec != GSM || !pCh->RecOp.bEnGsmRec)  //added by cxq for gsm, 2007.01.12
       )
    {
        // record format error!
        wErrorCode = C_ERROR_INVALID_FORMAT;
        wsprintf(szSsmErrMsg, "Unsupported CODEC-format: CodecFormat=%d!", nFormat);
        return FALSE;
    }

    if (p->nRecType != REC_NULL
            && (p->nRecType != REC_RECOGNIZE || nCodec != Cfg.nRecognizeCodec))
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Channel is busy recording!");
        return FALSE;
    }

    pRecCh->bEnPrerecordProc = FALSE; //close pre-recoreding flag for REC_CH channel

    if (pRecCh->bIsPrerecording)
    {
        HwStopRecord(pCh->nBId, pCh->nBCh);
        pRecCh->bIsPrerecording = FALSE;
    }

    p->dwRecordedDataLen = 0L;

    p->nCodec = nCodec;

    if (p->nRecType == REC_NULL)
    {
		if(pCh->IPR_Info.bInBandDTMFChk)
			nRecOtherType = 0x02;
		if(pCh->IPR_Info.pTagetSlaver == NULL)
		{
			wErrorCode = C_ERROR_SYSTEM;
			return FALSE;
		}
		
		HwStartRecord(pCh->nBId, pCh->nBCh, pBuf, dwBufSize, dwStartOffset, nCodec);
		ChannelToNextStep(pCh, S_IPR_COMMUNICATING);
		ipAddr.nLLaddr = pCh->IPR_Info.pTagetSlaver->ipAddr.nLLaddr;

// 		MSRecToMem(ipAddr,pCh->IPR_Info.dwSessionId,nCodec,pCh->IPR_Info.nRecorderMixerType,nRecOtherType,
// 				pCh->IPR_Info.nRecorderPriVlm,pCh->IPR_Info.nRecorderSecVlm);

		tagStartRec startrec;
		
		startrec.dwSessionId = pCh->IPR_Info.dwSessionId;
		strcpy(startrec.szFilePath, "");
		startrec.dwStartPos = 0;
		startrec.dwRecLength = 0xffffffff;
		startrec.dwRecTime = 0xffffffff;
		startrec.nFormat = nCodec;
		startrec.nRecMixType = pCh->IPR_Info.nRecorderMixerType;
		startrec.nRecOtherType = nRecOtherType;	//暂时赋值测试
		startrec.nRecPVlm = pCh->IPR_Info.nRecorderPriVlm;
		startrec.nRecSVlm = pCh->IPR_Info.nRecorderSecVlm;
		startrec.nMask = 0;
		
		if(MSSendInfo(ipAddr, ID_MS_START_REC, (PVOID)&startrec, sizeof(startrec)) == -1)
		{
			ChannelToNextStep(pCh,S_IPR_USING);
			return FALSE;
		}

    }

    if ((nCodec == GSM) &&
            !pCh->RecOp.bEnGsmRec &&
            (Cfg.nGsmCodecEnable & 0x1))
    {
        p->nTimerStat = RECTIMER_FROM_A;
        p->puGsmRecBuf = pBuf;
        p->dwGsmOffset = 0L;
        p->dwGsmRecBufSize = dwBufSize;
    }

    p->nRecType = REC_MEM;

    p->nEndReason = CHKRECORD_RECORDING; //added by xxb for 恒生,01.09,2002 +++++
    p->nHwRecStep = CHKRECORD_RECORDING;

    p->dwStartRecIntNum = Board[pCh->nBId].dwHwIntCnt;
    p->dwMemRecBufSize = dwBufSize;
    p->dwMemRecOffset = dwStartOffset;

    return TRUE;
}


BOOL IPRStopRecToMem(PCH_INFO pCh)
{
	DWORD dwGsm;//added by yy for SC-4201, 2010.01.26
    PREC_OP p = &pCh->RecOp;
    PRECMDL_OP pRecCh = &pCh->RecMdlOp;
	IPR_Addr ipAddr;
	DWORD dwSessionId;
	if(pCh->CallOp.wCallStep != S_IPR_USING)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "Ch %d has not bind with a session or communicating with slaver!", pCh->nAppCh/*pCh->nBCh*/);
		return FALSE;
	}
    if (p->nRecType != REC_MEM)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Channel %d is not recording to memory!",pCh->nAppCh);
        return FALSE;
    }

    //+++begin+++ added by xxb,for 事件驱动中启动SsmRecToMem再调用Stop停止后,参数返回为0,2005.05.27
    pRecCh->bEnPrerecordProc = TRUE;

    p->nEndReason = CHKRECORD_APPLICATION_END;

    //+++end+++ added by xxb,for 事件驱动中启动SsmRecToMem再调用Stop停止后,参数返回为0,2005.05.27

    if ((p->nCodec == GSM) &&
            !p->bEnGsmRec &&
            (Cfg.nGsmCodecEnable & 0x1))
    {
        DWORD dwRecOffset = HwGetRecOffset(pCh->nBId, pCh->nBCh);
        LPBYTE pGsmBuf = NULL;
        LPBYTE pBuf = NULL, pDestBuf = NULL;
        DWORD dwToWrite = 0;
        DWORD dwHalfRecBufSize = p->dwSysRecBufSize / 2;

        if (p->nTimerStat != RECTIMER_IDLE)
        {
            switch (p->nTimerStat)
            {
            case RECTIMER_FROM_A:
                pBuf = p->puRecBuf;
                dwToWrite = (p->dwDataLen < dwRecOffset) ? p->dwDataLen : dwRecOffset;
                break;
            case RECTIMER_FROM_B:
                pBuf = p->puRecBuf + dwHalfRecBufSize;

                if (dwRecOffset < dwHalfRecBufSize) dwRecOffset = p->dwSysRecBufSize;

                dwToWrite = (p->dwDataLen < dwRecOffset - dwHalfRecBufSize) ? p->dwDataLen : dwRecOffset - dwHalfRecBufSize;

                break;
            }

           // dwToWrite = pfnCompressBlock(pCh->nAppCh, (char *)pBuf, (char *)p->puCompressDestBuf, NULL, NULL, dwToWrite, 0);

            pDestBuf = p->puCompressDestBuf;

			//masked by yy, 2009.04.21
			/*	 
            pGsmBuf = p->puGsmRecBuf + p->dwGsmOffset;
            memcpy(pGsmBuf, pDestBuf, dwToWrite);
            p->dwGsmOffset = p->dwGsmOffset + dwToWrite;
			*/ 
			// masked by yy, 2009.04.21
			//+++++Start+++++ Added by yy for 偏移量超出设定值 SC-2791, 2009.4.21 
			if (p->dwGsmRecBufSize >= (p->dwGsmOffset + dwToWrite))
			{
				pGsmBuf = p->puGsmRecBuf + p->dwGsmOffset;
				memcpy(pGsmBuf, pDestBuf, dwToWrite);
				p->dwGsmOffset = p->dwGsmOffset + dwToWrite;
			}
			//added by yy for SC-4201(获取偏移量超出缓冲区数据), 2010.01.26
			else
			{
				//获取缓冲区末尾数据
				pGsmBuf = p->puGsmRecBuf + p->dwGsmOffset;
				dwGsm = p->dwGsmRecBufSize - p->dwGsmOffset;
				memcpy(pGsmBuf, pDestBuf, dwGsm);

				//获取缓冲区重新起始数据
				pGsmBuf = p->puGsmRecBuf;
				memcpy(pGsmBuf, pDestBuf + dwGsm, dwToWrite - dwGsm);

				p->dwGsmOffset = p->dwGsmOffset + dwToWrite - p->dwGsmRecBufSize;
			}
			//+++++End+++++ Added by yy for 偏移量超出设定值 SC-2791, 2009.4.21
        }
    }

	p->nTimerStat = RECTIMER_IDLE; //Added by yy for 进入WriteBufToMem的错误 SC-2791, 2009.4.21 

    if (pCh->RecognizeOp.ucStartRecognize == 0)
    {
        p->nRecType = REC_NULL;

        HwStopRecord(pCh->nBId, pCh->nBCh);
    }
    else
        p->nRecType = REC_RECOGNIZE;

	if(pCh->IPR_Info.pTagetSlaver == NULL)
	{
		return -1;//这里后续还需要补充
	}
	ChannelToNextStep(pCh, S_IPR_COMMUNICATING);
	ipAddr.nLLaddr = pCh->IPR_Info.pTagetSlaver->ipAddr.nLLaddr;
	dwSessionId = pCh->IPR_Info.dwSessionId;
	if(MSStopRecToMem(ipAddr,dwSessionId) == -1)
		ChannelToNextStep(pCh,S_IPR_USING);

    return TRUE;
}

int IPRCheckRecordToFile(PCH_INFO pCh)
{
	PREC_OP p = &pCh->RecOp;

	return p->nRecState;
}

DWORD IPRGetRecordLen(PCH_INFO pCh)
{
	PREC_OP p;

	p = &pCh->RecOp;

	return p->dwRecordedDataLen;
}

int IPRSetRecAGC(int nChId, int nAGCSwitch)
{
	//SendInfo();

	return 0;
}

BOOL IPRCheckCodecSupport(int nCodec)
{
	switch(nCodec) 
	{
	case RTP_PCMU:
	case RTP_PCMA:
	case RTP_G729:
		return TRUE;
	default:
		return FALSE;
	}
}

//**************信令处理部分开始***********************************************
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
int MsgHeartBeat(IPR_Addr ipAddr,PVOID pvInfo,DWORD dwLen)
{
	pHeartBeat pInfo = NULL;
	vector<pClientInfo>::iterator iter;
	pClientInfo pClntInfo = NULL;
	SmartLock sLock(&g_IPRInfo.sec);
	//先检查数据长度是否够，否则容易造成程序crash
	if(dwLen < sizeof(tagHeartBeat))
	{
		wsprintf(szSsmErrMsg,"MsgInitSlaver : not enough msgsize(%d < %d)!",dwLen,sizeof(tagHeartBeat));
		return -1;
	}

	pInfo = (pHeartBeat)pvInfo;

	sLock.SLock();
	for(iter = g_IPRInfo.vClntInfo.begin(); iter < g_IPRInfo.vClntInfo.end(); iter++)
	{
		if((*iter)->ipAddr.nLLaddr == ipAddr.nLLaddr)//条件满足说明这个心跳包是已经存在的SLAVER发送过来的
		{
			//这里代码用来测试，需修改
			(*iter)->dwHeartBeatTime = pInfo->dwHeartBeatTime;
			(*iter)->nUsefulResources = pInfo->nTotalResources;
			(*iter)->nUsedResources = pInfo->nActiveResources;
			(*iter)->nThreadPairs = pInfo->nThreadPairs;
			sLock.SUnLock();
			return 0;
		}
 	}

	//新的SLAVER,保存相关信息,并向SLAVER发送初始化信息
	pClntInfo = (pClientInfo)malloc(sizeof(tagClientInfo));
	if(pClntInfo == NULL)
	{
		wsprintf(szSsmErrMsg,"MsgInitSlaver : malloc tagClientInfo failed!");
		sLock.SUnLock();
		return -1;
	}
	pClntInfo->nSlaverID = g_IPRInfo.nNowMaxSlaverId++;
	pClntInfo->bStarted = FALSE;	//新的SLAVER是处于未开启状态的
	pClntInfo->nUsefulResources = pInfo->nTotalResources;
	pClntInfo->nUsedResources = pInfo->nActiveResources;
	pClntInfo->tempRes = 0;
	pClntInfo->nThreadPairs = pInfo->nThreadPairs;
	pClntInfo->dwHeartBeatTime = pInfo->dwHeartBeatTime;
	pClntInfo->ipAddr.nLLaddr = ipAddr.nLLaddr;
	//这里需要修改通道状态，并发送事件
	g_IPRInfo.vClntInfo.push_back(pClntInfo);
	{
		SSM_SIMPLEEVENT SsmEvent;
		memset(&SsmEvent, 0, sizeof(SSM_SIMPLEEVENT));
		SsmEvent.wEventCode = E_IPR_LINK_REC_SLAVER_CONNECTED;
		SsmEvent.dwParam = (pClntInfo->nSlaverID << 16);
		SsmEvent.dwSubReason = 0;
		SsmEvent.dwXtraInfo = 0;
		SsmEvent.dwDataLength = 0;
		EnterCriticalSection(&csEventFilterLock);
		EventFilterA(&SsmEvent, NULL);
		LeaveCriticalSection(&csEventFilterLock);	
	}

//	MSInitSlaver(ipAddr,g_IPRInfo.nRcvTimeSpan,g_IPRInfo.nCodecInBufferSize,g_IPRInfo.nSlaverLogType,
//		g_IPRInfo.nSlaverLogLevel,g_IPRInfo.nMinRecorderJitterBuffer,g_IPRInfo.nMaxRecorderJitterBuffer,g_IPRInfo.nRTPTimeOut);
	{
		tagInitInfo InitInfo;
		
		memset(&InitInfo,0,sizeof(InitInfo));
		InitInfo.wRcvSpan = g_IPRInfo.nRcvTimeSpan*1000;
		InitInfo.wMainWorkSpan = g_IPRInfo.nRcvTimeSpan*1000;
		InitInfo.dwCInBLen = g_IPRInfo.nCodecInBufferSize;
		InitInfo.ucLogType = g_IPRInfo.nSlaverLogType;	//0=本地打印 1=本地DEBUGVIEW输出 2=本地LOGFILE 3=上传给MASTER，由MASTER记录
		InitInfo.ucLogLevel = g_IPRInfo.nSlaverLogLevel;
		InitInfo.dwMinJitterDelay = g_IPRInfo.nMinRecorderJitterBuffer;
		InitInfo.dwMaxJitterDelay = g_IPRInfo.nMaxRecorderJitterBuffer;
		InitInfo.dwReverse = g_IPRInfo.nRTPTimeOut;
		InitInfo.nRecordStateReturnTime = g_IPRInfo.nRecordStateReturnTime;
		int rtn = MSSendInfo(ipAddr,ID_MS_INITSLAVER,(PVOID)&InitInfo,sizeof(InitInfo));
		if(rtn == -1)
		{
			//移植注意 在vc6中 vector的迭代器被实现为指针 所以我在删除迭代器时 使用&pClntInfo 
			//其他编译器请参照具体情况 by cyq
#ifdef OS_MSWIN
			g_IPRInfo.vClntInfo.erase(&pClntInfo); 
#elif defined(OS_UNIX)
			for(iter = g_IPRInfo.vClntInfo.begin(); iter < g_IPRInfo.vClntInfo.end(); iter++)
			{
				if (*iter == pClntInfo)
				{
					g_IPRInfo.vClntInfo.erase(iter);
				}
			}
#endif
			free(pClntInfo);
			pClntInfo = NULL;
		}
		sLock.SUnLock();
		return rtn;
	}
}

/******************************************************************************
 *	MsgCreateNew_SS_CB
 * ----------------------------------------------------------------------------
 *	General: 处理ID_SM_CREATENEW_SS_CB的消息
 *
 *	ipAddr: 是谁发的？
 *
 *	pvInfo: 需要处理的消息
 *
 *	dwLen: 消息长度
 *
 *	return:	 0成功，-1失败
 *****************************************************************************/
int MsgRequest_CB(IPR_Addr ipAddr, PVOID pvInfo, DWORD dwLen)
{
	int i, nTemp;
	int nBId;
	int nBindingChNum;	//关闭Slaver时先关闭已经与该Slaver绑定的通道，再根据该Slaver的资源总数计算还需要释放的空闲通道
	pRequestCB pInfo;
	map<__int64,PCH_INFO>::iterator iter;
	vector<pClientInfo>::iterator iterClt;
	SSM_SIMPLEEVENT SsmEvent;
	PCH_INFO pCh = NULL;
	PCALL_OP pCallOp;
	PIPR_INFO pIPRInfo;
	SmartLock sLock(&g_IPRInfo.sec);
	SlaverSession Slss;
	pInfo = (pRequestCB)pvInfo;
	switch(pInfo->nCBCmdId)
	{
	case ID_MS_INITSLAVER:
		sLock.SLock();
		for(iterClt = g_IPRInfo.vClntInfo.begin(); iterClt < g_IPRInfo.vClntInfo.end(); iterClt++)
		{
			if((*iterClt)->ipAddr.nLLaddr == ipAddr.nLLaddr)//条件满足说明这个心跳包是已经存在的SLAVER发送过来的
			{
				(*iterClt)->nUsefulResources = pInfo->nTotalResources;
				(*iterClt)->nUsedResources = pInfo->nActiveResources;
				//如果为0，说明是被初始化过了
				if(pInfo->nTotalResources == 0) (*iterClt)->nThreadPairs = 0;

				if (NO_EVENT != nEventWorkMode)
				{
					memset(&SsmEvent, 0, sizeof(SSM_SIMPLEEVENT));
					SsmEvent.wEventCode = E_IPR_SLAVER_INIT_CB;
					SsmEvent.dwParam = ((*iterClt)->nSlaverID << 16) | pInfo->nResponse;
					SsmEvent.dwSubReason = 0;
					SsmEvent.dwXtraInfo = 0;
					SsmEvent.dwDataLength = 0;
					EnterCriticalSection(&csEventFilterLock);
					EventFilterA(&SsmEvent, NULL);
					LeaveCriticalSection(&csEventFilterLock);
					sLock.SUnLock();
				}
				
				return 0;
			}
		}
		sLock.SUnLock();
		return 0;
	case ID_MS_START_REC_SLAVER:
		sLock.SLock();
		for(iterClt = g_IPRInfo.vClntInfo.begin(); iterClt < g_IPRInfo.vClntInfo.end(); iterClt++)
		{
			if((*iterClt)->ipAddr.nLLaddr == ipAddr.nLLaddr)//条件满足说明这个心跳包是已经存在的SLAVER发送过来的
			{
// 				//这里代码用来测试，需修改
// 				(*iterClt)->nUsefulResources = pInfo->nTotalResources;
// 				(*iterClt)->nUsedResources = pInfo->nActiveResources;
// 				(*iterClt)->bStarted = TRUE;
// 				(*iterClt)->tempRes = 0;
// 				g_IPRInfo.nUsefulChNO += (*iterClt)->nUsefulResources;
		
				if(pInfo->nResponse == 0)
				{
					int nNewUsefuleCh;
					nBId = -1;

					//只有成功了才需要设置标志
					//这里代码用来测试，需修改
					(*iterClt)->nUsefulResources = pInfo->nTotalResources;
					(*iterClt)->nUsedResources = pInfo->nActiveResources;
					(*iterClt)->bStarted = TRUE;

					g_IPRInfo.nUsefulChNO -= (*iterClt)->tempRes;
					(*iterClt)->tempRes = 0;
					g_IPRInfo.nUsefulChNO += (*iterClt)->nUsefulResources;

					for(i = 0; i < Cfg.nTotalBoards; i++)
					{
						if (Board[i].nState != BS_USABLE) continue;

						if(Cfg.nBoardModel[i] == SSM_IPR_R_SOFT)
						{
							nBId = i;
							break ;
						}
					}

					//使相应数量的通道进入“空闲”状态
					if(nBId != -1)
					{
						for (i = 0, nNewUsefuleCh = 0; i < Board[nBId].nMaxBoardCh && nNewUsefuleCh < pInfo->nTotalResources; i++)
						{
							pCh = &Board[nBId].pCh[i];
							pCh->pCallOp = &pCh->CallOp;
							if(pCh->pCallOp->wCallStep == S_IPR_COMMUNICATING)
							{
								ChannelToNextStep(pCh, S_CALL_STANDBY);
								pCh->RecOp.nEndReason = CHECKRECORD_TIMEUP_END;
								nNewUsefuleCh++;
							}
						}

						if (NO_EVENT != nEventWorkMode)
						{
							memset(&SsmEvent, 0, sizeof(SSM_SIMPLEEVENT));
							SsmEvent.wEventCode = E_IPR_START_SLAVER_CB;
							SsmEvent.dwParam = ((*iterClt)->nSlaverID << 16) | pInfo->nResponse;
							SsmEvent.dwSubReason = 0;
							SsmEvent.dwXtraInfo = 0;
							SsmEvent.dwDataLength = 0;
							EnterCriticalSection(&csEventFilterLock);
							EventFilterA(&SsmEvent, NULL);
							LeaveCriticalSection(&csEventFilterLock);
						}
					}

				}
				else
				{
					int nNewUsefuleCh;
					nBId = -1;
					
					//只有成功了才需要设置标志
					//这里代码用来测试，需修改
					(*iterClt)->nUsefulResources = 0;
					(*iterClt)->nUsedResources = 0;
					(*iterClt)->bStarted = FALSE;
					
					g_IPRInfo.nUsefulChNO -= (*iterClt)->tempRes;
//					(*iterClt)->tempRes = 0;
					
					for(i = 0; i < Cfg.nTotalBoards; i++)
					{
						if (Board[i].nState != BS_USABLE) continue;

						if(Cfg.nBoardModel[i] == SSM_IPR_R_SOFT)
						{
							nBId = i;
							break ;
						}
					}
					
					//使相应数量的通道进入“空闲”状态
					if(nBId != -1)
					{
						for (i = 0, nNewUsefuleCh = 0; i < Board[nBId].nMaxBoardCh && nNewUsefuleCh < (*iterClt)->tempRes; i++)
						{
							pCh = &Board[nBId].pCh[i];
							pCh->pCallOp = &pCh->CallOp;
							if(pCh->pCallOp->wCallStep == S_IPR_COMMUNICATING)
							{
								ChannelToNextStep(pCh, S_CALL_UNAVAILABLE);
								nNewUsefuleCh++;
							}
						}
						
						(*iterClt)->tempRes = 0;

						if (NO_EVENT != nEventWorkMode)
						{
							memset(&SsmEvent, 0, sizeof(SSM_SIMPLEEVENT));
							SsmEvent.wEventCode = E_IPR_START_SLAVER_CB;
							SsmEvent.dwParam = ((*iterClt)->nSlaverID << 16) | pInfo->nResponse;
							SsmEvent.dwSubReason = 0;
							SsmEvent.dwXtraInfo = 0;
							SsmEvent.dwDataLength = 0;
							EnterCriticalSection(&csEventFilterLock);
							EventFilterA(&SsmEvent, NULL);
							LeaveCriticalSection(&csEventFilterLock);
						}
					}
				}
				sLock.SUnLock();

				return 0;
			}
 		}
		sLock.SUnLock();
		return 0;
	case ID_MS_CLOSE_REC_SLAVER:
		sLock.SLock();
		for(iterClt = g_IPRInfo.vClntInfo.begin(); iterClt < g_IPRInfo.vClntInfo.end(); iterClt++)
		{
			if((*iterClt)->ipAddr.nLLaddr == ipAddr.nLLaddr)//条件满足说明这个心跳包是已经存在的SLAVER发送过来的
			{
				//先将已经与SLAVER绑定的通道释放掉
				for (i = 0, nBindingChNum = 0; i < Board[(*iterClt)->nIPRBId].nMaxBoardCh; i++)
				{
					pCh = &Board[(*iterClt)->nIPRBId].pCh[i];
					pCallOp = &pCh->CallOp;
					pIPRInfo = &pCh->IPR_Info;
					if(pIPRInfo->pTagetSlaver)
					{
						if(pIPRInfo->pTagetSlaver->nSlaverID == (*iterClt)->nSlaverID)
						{
							SlaverSession Slss;
							Slss.dwSlaverId = (DWORD)((*iterClt)->nSlaverID);
							Slss.dwSessionId = pIPRInfo->dwSessionId;
							sLock.SLock();
							map<__int64,PCH_INFO>::iterator SCHIter;
							if((SCHIter = g_mSessionId_Ch.find(Slss.nSlSession)) != g_mSessionId_Ch.end())
								g_mSessionId_Ch.erase(SCHIter);
							sLock.SUnLock();
							
							pIPRInfo->bChBinding = FALSE;
							pIPRInfo->dwSessionId = 0;
							pIPRInfo->pTagetSlaver = NULL;
							pCh->RecOp.nRecType = REC_NULL;
							ChannelToNextStep(pCh,S_CALL_UNAVAILABLE);
							pCh->RecOp.nEndReason = CHECKRECORD_TIMEUP_END;
							nBindingChNum++;
							g_IPRInfo.nUsefulChNO--;
						}
					}
				}
				
				//再计算出还需要释放的空闲通道的数量，并由通道号由大到小释放需要释放的空闲通道
				nTemp = (*iterClt)->nUsefulResources - nBindingChNum;	//还需要释放的空闲通道的数量
				for(i = Board[(*iterClt)->nIPRBId].nMaxBoardCh - 1; i >= 0 && nTemp != 0; i--)
				{
					pCh = &Board[(*iterClt)->nIPRBId].pCh[i];
					pCallOp = &pCh->CallOp;
					if(pCallOp->wCallStep == S_CALL_STANDBY)
					{
						//			pCallOp->wCallStep = S_CALL_UNAVAILABLE;
						ChannelToNextStep(pCh,S_CALL_UNAVAILABLE);
						pCh->RecOp.nEndReason = CHECKRECORD_TIMEUP_END;
						nTemp--;
						g_IPRInfo.nUsefulChNO--;
					}
				}
				
				//清除客户端得数据
				(*iterClt)->dwHeartBeatTime = 0;
				(*iterClt)->nUsefulResources = 0;
				(*iterClt)->nUsedResources = 0;
				(*iterClt)->nThreadPairs = 0;
				(*iterClt)->tempRes=0;
				(*iterClt)->bStarted = FALSE;

				if (NO_EVENT != nEventWorkMode)
				{
					memset(&SsmEvent, 0, sizeof(SSM_SIMPLEEVENT));
					SsmEvent.wEventCode = E_IPR_CLOSE_SLAVER_CB;
					SsmEvent.dwParam = ((*iterClt)->nSlaverID << 16) | pInfo->nResponse;
					SsmEvent.dwSubReason = 0;
					SsmEvent.dwXtraInfo = 0;
					SsmEvent.dwDataLength = 0;
					EnterCriticalSection(&csEventFilterLock);
					EventFilterA(&SsmEvent, NULL);
					LeaveCriticalSection(&csEventFilterLock);
				}
				
				sLock.SUnLock();

				return 0;
			}
 		}
		sLock.SUnLock();
		return 0;
	case ID_MS_CREATENEW_SS:
		Slss.dwSlaverId = (DWORD)GetSlaverID(ipAddr);
		Slss.dwSessionId = pInfo->dwSessionId;
		sLock.SLock();
		iter = g_mSessionId_Ch.find(Slss.nSlSession);
		if(iter != g_mSessionId_Ch.end())
		{
			pCh = iter->second;
			pCh->IPR_Info.pTagetSlaver->nUsefulResources = pInfo->nTotalResources;
			pCh->IPR_Info.pTagetSlaver->nUsedResources = pInfo->nActiveResources;
			pCh->IPR_Info.pTagetSlaver->tempRes--;

			if(pInfo->nResponse != 0)	//nRespone值为0才表示成功
			{
				pCh->IPR_Info.bChBinding = FALSE;
				pCh->IPR_Info.dwSessionId = 0;
				g_mSessionId_Ch.erase(iter);
				ChannelToNextStep(pCh, S_CALL_STANDBY);
				pCh->RecOp.nEndReason = CHECKRECORD_TIMEUP_END;
			}
			else
			{
				ChannelToNextStep(pCh, S_IPR_USING);
			}
			
			if (NO_EVENT != nEventWorkMode)
			{
				memset(&SsmEvent, 0, sizeof(SSM_SIMPLEEVENT));
				SsmEvent.wEventCode = E_IPR_ACTIVE_SESSION_CB;
				SsmEvent.nReference = pCh->nAppCh;
				SsmEvent.dwParam = (pCh->IPR_Info.pTagetSlaver->nSlaverID << 16) | pInfo->nResponse;
				SsmEvent.dwSubReason = 0;
				SsmEvent.dwXtraInfo = 0;
				SsmEvent.dwDataLength = 0;
				EnterCriticalSection(&csEventFilterLock);
				EventFilterA(&SsmEvent, NULL);
				LeaveCriticalSection(&csEventFilterLock);
			}
		}
		sLock.SUnLock();
		return 0;
	case ID_MS_DISCONNECT_SS:
		Slss.dwSlaverId = (DWORD)GetSlaverID(ipAddr);
		Slss.dwSessionId = pInfo->dwSessionId;
		sLock.SLock();
		iter = g_mSessionId_Ch.find(Slss.nSlSession);
		if(iter != g_mSessionId_Ch.end())
		{
			pCh = iter->second;
			pCh->IPR_Info.pTagetSlaver->nUsefulResources = pInfo->nTotalResources;
			pCh->IPR_Info.pTagetSlaver->nUsedResources = pInfo->nActiveResources;
						
			if(pInfo->nResponse == 0)
			{
				pCh->IPR_Info.bChBinding = FALSE;
				pCh->IPR_Info.dwSessionId = 0;
				g_mSessionId_Ch.erase(iter);
				pCh->RecOp.nRecType = REC_NULL;
			}
			ChannelToNextStep(pCh, S_CALL_STANDBY);
			pCh->RecOp.nEndReason = CHECKRECORD_TIMEUP_END;
			if (NO_EVENT != nEventWorkMode)
			{
				memset(&SsmEvent, 0, sizeof(SSM_SIMPLEEVENT));
				SsmEvent.wEventCode = E_IPR_DEACTIVE_SESSION_CB;
				SsmEvent.nReference = pCh->nAppCh;
				SsmEvent.dwParam = (pCh->IPR_Info.pTagetSlaver->nSlaverID << 16) | pInfo->nResponse;
				SsmEvent.dwSubReason = 0;
				SsmEvent.dwXtraInfo = 0;
				SsmEvent.dwDataLength = 0;
				EnterCriticalSection(&csEventFilterLock);
				EventFilterA(&SsmEvent, NULL);
				LeaveCriticalSection(&csEventFilterLock);
			}
 		}
		sLock.SUnLock();
		return 0;
	case ID_MS_START_REC:
		Slss.dwSlaverId = (DWORD)GetSlaverID(ipAddr);
		Slss.dwSessionId = pInfo->dwSessionId;
		sLock.SLock();
		iter = g_mSessionId_Ch.find(Slss.nSlSession);
		if(iter != g_mSessionId_Ch.end())
		{
			pCh = iter->second;
			pCh->IPR_Info.pTagetSlaver->nUsefulResources = pInfo->nTotalResources;
			pCh->IPR_Info.pTagetSlaver->nUsedResources = pInfo->nActiveResources;			
			
			if(pInfo->nResponse != 0)
				pCh->RecOp.nRecType = REC_NULL;
			ChannelToNextStep(pCh, S_IPR_USING);

			if (NO_EVENT != nEventWorkMode)
			{
				memset(&SsmEvent, 0, sizeof(SSM_SIMPLEEVENT));
				SsmEvent.wEventCode = E_IPR_START_REC_CB;
				SsmEvent.nReference = pCh->nAppCh;
				SsmEvent.dwParam = (pCh->IPR_Info.pTagetSlaver->nSlaverID << 16) | pInfo->nResponse;
				SsmEvent.dwSubReason = 0;
				SsmEvent.dwXtraInfo = 0;
				SsmEvent.dwDataLength = 0;
				EnterCriticalSection(&csEventFilterLock);
				EventFilterA(&SsmEvent, NULL);
				LeaveCriticalSection(&csEventFilterLock);
			}
		}
		sLock.SUnLock();
		return 0;
	case ID_MS_STOP_REC:
		Slss.dwSlaverId = (DWORD)GetSlaverID(ipAddr);
		Slss.dwSessionId = pInfo->dwSessionId;
		sLock.SLock();
		iter = g_mSessionId_Ch.find(Slss.nSlSession);
		if(iter != g_mSessionId_Ch.end())
		{
			pCh = iter->second;
			pCh->IPR_Info.pTagetSlaver->nUsefulResources = pInfo->nTotalResources;
			pCh->IPR_Info.pTagetSlaver->nUsedResources = pInfo->nActiveResources;				
			if(pInfo->nResponse == 0)
				pCh->RecOp.nRecType = REC_NULL;
			ChannelToNextStep(pCh, S_IPR_USING);
			if (NO_EVENT != nEventWorkMode)
			{
				memset(&SsmEvent, 0, sizeof(SSM_SIMPLEEVENT));
				SsmEvent.wEventCode = E_IPR_STOP_REC_CB;
				SsmEvent.nReference = pCh->nAppCh;
				SsmEvent.dwParam = (pCh->IPR_Info.pTagetSlaver->nSlaverID << 16) | pInfo->nResponse;
				SsmEvent.dwSubReason = 0;
				SsmEvent.dwXtraInfo = 0;
				SsmEvent.dwDataLength = 0;
				EnterCriticalSection(&csEventFilterLock);
				EventFilterA(&SsmEvent, NULL);
				LeaveCriticalSection(&csEventFilterLock);
			}
		}
		sLock.SUnLock();
		return 0;
	case ID_MS_PAUSE_REC:
		Slss.dwSlaverId = (DWORD)GetSlaverID(ipAddr);
		Slss.dwSessionId = pInfo->dwSessionId;
		sLock.SLock();
		iter = g_mSessionId_Ch.find(Slss.nSlSession);
		if(iter != g_mSessionId_Ch.end())
		{
			pCh = iter->second;
			pCh->IPR_Info.pTagetSlaver->nUsefulResources = pInfo->nTotalResources;
			pCh->IPR_Info.pTagetSlaver->nUsedResources = pInfo->nActiveResources;			
			
			if(pInfo->nResponse == 0)
			{
				pCh->RecOp.nRecType = REC_FILE_PAUSED;
				pCh->RecOp.nEndReason = CHECKRECORD_FILE_PAUSED;
			}
			ChannelToNextStep(pCh, S_IPR_USING);

			if (NO_EVENT != nEventWorkMode)
			{
				memset(&SsmEvent, 0, sizeof(SSM_SIMPLEEVENT));
				SsmEvent.wEventCode = E_IPR_PAUSE_REC_CB;
				SsmEvent.nReference = pCh->nAppCh;
				SsmEvent.dwParam = (pCh->IPR_Info.pTagetSlaver->nSlaverID << 16) | pInfo->nResponse;
				SsmEvent.dwSubReason = 0;
				SsmEvent.dwXtraInfo = 0;
				SsmEvent.dwDataLength = 0;
				EnterCriticalSection(&csEventFilterLock);
				EventFilterA(&SsmEvent, NULL);
				LeaveCriticalSection(&csEventFilterLock);
			}
		}
		sLock.SUnLock();
		return 0;
	case ID_MS_RESTART_REC:	
		Slss.dwSlaverId = (DWORD)GetSlaverID(ipAddr);
		Slss.dwSessionId = pInfo->dwSessionId;
		sLock.SLock();
		iter = g_mSessionId_Ch.find(Slss.nSlSession);
		if(iter != g_mSessionId_Ch.end())
		{
			pCh = iter->second;
			pCh->IPR_Info.pTagetSlaver->nUsefulResources = pInfo->nTotalResources;
			pCh->IPR_Info.pTagetSlaver->nUsedResources = pInfo->nActiveResources;				
			
			if(pInfo->nResponse == 0)
			{
				pCh->RecOp.nRecType = REC_FILE;
				pCh->RecOp.nEndReason = CHKRECORD_RECORDING;
			}
			ChannelToNextStep(pCh, S_IPR_USING);

			if (NO_EVENT != nEventWorkMode)
			{
				memset(&SsmEvent, 0, sizeof(SSM_SIMPLEEVENT));
				SsmEvent.wEventCode = E_IPR_RESTART_REC_CB;
				SsmEvent.nReference = pCh->nAppCh;
				SsmEvent.dwParam = (pCh->IPR_Info.pTagetSlaver->nSlaverID << 16) | pInfo->nResponse;
				SsmEvent.dwSubReason = 0;
				SsmEvent.dwXtraInfo = 0;
				SsmEvent.dwDataLength = 0;
				EnterCriticalSection(&csEventFilterLock);
				EventFilterA(&SsmEvent, NULL);
				LeaveCriticalSection(&csEventFilterLock);
			}
		}
		sLock.SUnLock();
		return 0;
	case ID_MS_CONNECT_SS_AND_REC:
		Slss.dwSlaverId = (DWORD)GetSlaverID(ipAddr);
		Slss.dwSessionId = pInfo->dwSessionId;
		sLock.SLock();
		iter = g_mSessionId_Ch.find(Slss.nSlSession);
		if(iter != g_mSessionId_Ch.end())
		{
			pCh = iter->second;
			pCh->IPR_Info.pTagetSlaver->nUsefulResources = pInfo->nTotalResources;
			pCh->IPR_Info.pTagetSlaver->nUsedResources = pInfo->nActiveResources;
			pCh->IPR_Info.pTagetSlaver->tempRes--;
			
			if(pCh->IPR_Info.wWaitingforReplyMsgId == ID_MS_CONNECT_SS_AND_REC)
			{
				pCh->IPR_Info.wWaitingforReplyMsgId = 0;
			}
			
			if(pInfo->nResponse != 0)	//nRespone值为0才表示成功
			{
				pCh->IPR_Info.bChBinding = FALSE;
				pCh->IPR_Info.dwSessionId = 0;
				g_mSessionId_Ch.erase(iter);
				ChannelToNextStep(pCh, S_CALL_STANDBY);

				pCh->RecOp.nRecType = REC_NULL;
			}
			else
			{
				ChannelToNextStep(pCh, S_IPR_USING);
			}
			
			if (NO_EVENT != nEventWorkMode)
			{
				memset(&SsmEvent, 0, sizeof(SSM_SIMPLEEVENT));
				SsmEvent.wEventCode = E_IPR_ACTIVE_AND_REC_CB;
				SsmEvent.nReference = pCh->nAppCh;
				SsmEvent.dwParam = (pCh->IPR_Info.pTagetSlaver->nSlaverID << 16) | pInfo->nResponse;
				SsmEvent.dwSubReason = 0;
				SsmEvent.dwXtraInfo = 0;
				SsmEvent.dwDataLength = 0;
				EnterCriticalSection(&csEventFilterLock);
				EventFilterA(&SsmEvent, NULL);
				LeaveCriticalSection(&csEventFilterLock);
			}
		}
		sLock.SUnLock();
		return 0;
	case ID_MS_STOP_REC_AND_DISCONNECT:
		Slss.dwSlaverId = (DWORD)GetSlaverID(ipAddr);
		Slss.dwSessionId = pInfo->dwSessionId;
		sLock.SLock();
		iter = g_mSessionId_Ch.find(Slss.nSlSession);
		if(iter != g_mSessionId_Ch.end())
		{
			pCh = iter->second;
			pCh->IPR_Info.pTagetSlaver->nUsefulResources = pInfo->nTotalResources;
			pCh->IPR_Info.pTagetSlaver->nUsedResources = pInfo->nActiveResources;
			
			if(pInfo->nResponse == 0)
			{
				pCh->IPR_Info.bChBinding = FALSE;
				pCh->IPR_Info.dwSessionId = 0;
				g_mSessionId_Ch.erase(iter);

				pCh->RecOp.nRecType = REC_NULL;
			}
			ChannelToNextStep(pCh, S_CALL_STANDBY);
			pCh->RecOp.nEndReason = CHECKRECORD_TIMEUP_END;
			if (NO_EVENT != nEventWorkMode)
			{
				memset(&SsmEvent, 0, sizeof(SSM_SIMPLEEVENT));
				SsmEvent.wEventCode = E_IPR_DEACTIVE_AND_STOPREC_CB;
				SsmEvent.nReference = pCh->nAppCh;
				SsmEvent.dwParam = (pCh->IPR_Info.pTagetSlaver->nSlaverID << 16) | pInfo->nResponse;
				SsmEvent.dwSubReason = 0;
				SsmEvent.dwXtraInfo = 0;
				SsmEvent.dwDataLength = 0;
				EnterCriticalSection(&csEventFilterLock);
				EventFilterA(&SsmEvent, NULL);
				LeaveCriticalSection(&csEventFilterLock);
			}
		}
		sLock.SUnLock();
		return 0;
	default:
		break;
	}

	return 0;
}

/******************************************************************************
 *	MsgDisconnect_SS
 * ----------------------------------------------------------------------------
 *	General: 处理ID_SM_DISCONNECT_SS的消息
 *
 *	ipAddr: 是谁发的？
 *
 *	pvInfo: 需要处理的消息
 *
 *	dwLen: 消息长度
 *
 *	return:	 0成功，-1失败
 *****************************************************************************/
int MsgDisconnect_SS(IPR_Addr ipAddr, PVOID pvInfo, DWORD dwLen)
{
	pDisConnectSS pInfo;
	map<__int64,PCH_INFO>::iterator iter;
	SmartLock sLock(&g_IPRInfo.sec);
	pInfo = (pDisConnectSS)pvInfo;
	SlaverSession Slss;
	Slss.dwSlaverId = (DWORD)GetSlaverID(ipAddr);
	Slss.dwSessionId = pInfo->dwSessionId;
	sLock.SLock();
	iter = g_mSessionId_Ch.find(Slss.nSlSession);
	if(iter != g_mSessionId_Ch.end())
	{
		PCH_INFO pCh = iter->second;
		pCh->IPR_Info.bChBinding = FALSE;
		pCh->IPR_Info.dwSessionId = 0;
		ChannelToNextStep(pCh, S_CALL_STANDBY);
		g_mSessionId_Ch.erase(iter);	//CH和SESSION的绑定解除，删除绑定记录
	}
	sLock.SUnLock();
	return 0;
}

/******************************************************************************
 *	MsgStopRec
 * ----------------------------------------------------------------------------
 *	General: 处理ID_SM_STOP_REC的消息
 *
 *	ipAddr: 是谁发的？
 *
 *	pvInfo: 需要处理的消息
 *
 *	dwLen: 消息长度
 *
 *	return:	 0成功，-1失败
 *****************************************************************************/
int MsgStopRec(IPR_Addr ipAddr, PVOID pvInfo, DWORD dwLen)
{
	pSlaverStopRec pInfo;
	map<__int64,PCH_INFO>::iterator iter;
	SmartLock sLock(&g_IPRInfo.sec);
	pInfo = (pSlaverStopRec)pvInfo;
	SlaverSession Slss;
	Slss.dwSlaverId = (DWORD)GetSlaverID(ipAddr);
	Slss.dwSessionId = pInfo->dwSessionId;
	sLock.SLock();
	iter = g_mSessionId_Ch.find(Slss.nSlSession);
	if(iter != g_mSessionId_Ch.end())
	{
		PCH_INFO pCh = iter->second;
		pCh->RecOp.nRecType = REC_NULL;
		pCh->RecOp.nEndReason = pInfo->nEndReason;
        if (NO_EVENT != nEventWorkMode)  //added by xxb,for 事件驱动,2004.05.14
        {
            EventFilter(E_PROC_RecordEnd, pCh->nAppCh, pCh->RecOp.nEndReason);
        }
	}
	sLock.SUnLock();	
	return 0;
}

/******************************************************************************
 *	MsgReportRecInfo
 * ----------------------------------------------------------------------------
 *	General: 处理ID_SM_REPORT_REC_INFO_的消息
 *
 *	ipAddr: 是谁发的？
 *
 *	pvInfo: 需要处理的消息
 *
 *	dwLen: 消息长度
 *
 *	return:	 0成功，-1失败
 *****************************************************************************/
int MsgReportRecInfo(IPR_Addr ipAddr, PVOID pvInfo, DWORD dwLen)
{
	pReportRecInfo pInfo;
	SmartLock sLock(&g_IPRInfo.sec);
	map<__int64,PCH_INFO>::iterator iter;
	
	pInfo = (pReportRecInfo)pvInfo;
	SlaverSession Slss;
	Slss.dwSlaverId = (DWORD)GetSlaverID(ipAddr);
	Slss.dwSessionId = pInfo->dwSessionId;
	sLock.SLock();
	iter = g_mSessionId_Ch.find(Slss.nSlSession);
	if(iter != g_mSessionId_Ch.end())
	{
		PCH_INFO pCh = iter->second;
		PREC_OP p = &pCh->RecOp;
		p->nRecState = pInfo->nRecState;
		p->nEndReason = pInfo->nEndReason;
		p->dwRecTime = pInfo->dwRecTime;
		p->dwRecLastTime = pInfo->dwRecLastTime;
		p->dwRecordedDataLen = pInfo->dwRecLen;
		p->dwDataLen = pInfo->dwRecLastLen;
	}
	sLock.SUnLock();
	return 0;
}

/******************************************************************************
 *	MsgLogInfo_CB
 * ----------------------------------------------------------------------------
 *	General: 处理ID_SM_LOG_INFO_CB的消息
 *
 *	ipAddr: 是谁发的？
 *
 *	pvInfo: 需要处理的消息
 *
 *	dwLen: 消息长度
 *
 *	return:	 0成功，-1失败
 *****************************************************************************/
int MsgLogInfo_CB(IPR_Addr ipAddr, PVOID pvInfo, DWORD dwLen)
{
	pReportLogInfo pInfo;
	char szTemp[300];

	pInfo = (pReportLogInfo)pvInfo;
	wsprintf(szTemp, "[%3d.%3d.%3d.%3d:%5d]", ipAddr.S_un_b.s_b1, ipAddr.S_un_b.s_b2, ipAddr.S_un_b.s_b3, ipAddr.S_un_b.s_b4, ipAddr.usPort);
	strcat(szTemp, pInfo->szLog);
	fwrite(szTemp, sizeof(char), strlen(szTemp), g_LogFileHandler);
	
	return 0;
}

/******************************************************************************
 *	MsgReportDTMFInfo
 * ----------------------------------------------------------------------------
 *	General: 处理ID_SM_REPORT_DTMF_INFO的消息
 *
 *	ipAddr: 是谁发的？
 *
 *	pvInfo: 需要处理的消息
 *
 *	dwLen: 消息长度
 *
 *	return:	 0成功，-1失败
 *****************************************************************************/
int MsgReportDTMFInfo(IPR_Addr ipAddr, PVOID pvInfo, DWORD dwLen)
{
	pReportDTMFInfo pInfo;
	map<__int64,PCH_INFO>::iterator iter;
	SlaverSession Slss;
	SmartLock sLock(&g_IPRInfo.sec);
	pInfo = (pReportDTMFInfo)pvInfo;
	
	if(pInfo->cDTMF == 0) return -1;
	
	Slss.dwSlaverId = (DWORD)GetSlaverID(ipAddr);
	Slss.dwSessionId = pInfo->dwSessionId;
	sLock.SLock();
	iter = g_mSessionId_Ch.find(Slss.nSlSession);
	if(iter != g_mSessionId_Ch.end())
	{
		PCH_INFO pCh = iter->second;
		PRXDTMF_OP p = &pCh->RxDtmfOp;
		PCALL_OP pCall = pCh->pCallOp;
           
//		p->pcDot[p->wIn] = pInfo->cDTMF;
//        p->wIn = (p->wIn + 1) % Cfg.wRxDtmfBufSize;

        if (NO_EVENT != nEventWorkMode)
        {
            DWORD dw;
			dw = ((Slss.dwSlaverId << 16) | (pInfo->cDTMFSide << 8) | pInfo->cDTMF);
            EventFilter(E_IPR_RCV_DTMF, pCh->nAppCh, dw);
        }
		//DTMF_OnRcvDtmfChar(pCh, pInfo->cDTMF);
	}
	sLock.SUnLock();
	return 0;
}

/******************************************************************************
 *	MsgReportComputerInfo
 * ----------------------------------------------------------------------------
 *	General: 处理ID_SM_REPORT_COMPUTER_INFO的消息
 *
 *	ipAddr: 是谁发的？
 *
 *	pvInfo: 需要处理的消息
 *
 *	dwLen: 消息长度
 *
 *	return:	 0成功，-1失败
 *****************************************************************************/
int MsgReportComputerInfo(IPR_Addr ipAddr, PVOID pvInfo, DWORD dwLen)
{
	pComputerInfo pInfo;
	vector<pClientInfo>::iterator iter;
	SmartLock sLock(&g_IPRInfo.sec);

	pInfo = (pComputerInfo)pvInfo;
	sLock.SLock();
	for(iter = g_IPRInfo.vClntInfo.begin(); iter < g_IPRInfo.vClntInfo.end(); iter++)
	{
		if((*iter)->ipAddr.nLLaddr == ipAddr.nLLaddr)
		{
			(*iter)->wStartPort = pInfo->wStartRcvPort;
			(*iter)->wEndPort = pInfo->wEndRcvPort;
			(*iter)->wCurPort = pInfo->wStartRcvPort;
			strcpy((*iter)->ComputerInfo.szOSVersion, pInfo->szOSVersion);
			(*iter)->ComputerInfo.nCPUNO = pInfo->nCPUNO;
			strcpy((*iter)->ComputerInfo.szCPUInfo, pInfo->szCPUInfo);
			(*iter)->ComputerInfo.ulPhysicalMemory = pInfo->ulPhysicalMemory;
			(*iter)->ComputerInfo.ulHardDisk = pInfo->ulHardDisk;
			(*iter)->ComputerInfo.nNetAdapterNO = pInfo->nNetAdapterNO;
			for(int i=0; i<pInfo->nNetAdapterNO; i++)
			{
				wsprintf((*iter)->ComputerInfo.szMAC[i], "%02x-%02x-%02x-%02x-%02x-%02x", 
					pInfo->ucMAC[i][0], pInfo->ucMAC[i][1],pInfo->ucMAC[i][2],pInfo->ucMAC[i][3],
					pInfo->ucMAC[i][4],pInfo->ucMAC[i][5]);
				pInfo->dwIPAddr[i] = ntohl(pInfo->dwIPAddr[i]);
				wsprintf((*iter)->ComputerInfo.szIPAddr[i], "%d.%d.%d.%d", (pInfo->dwIPAddr[i]>>24)&0xff, 
					(pInfo->dwIPAddr[i]>>16)&0xff, (pInfo->dwIPAddr[i]>>8)&0xff, (pInfo->dwIPAddr[i])&0xff);
				pInfo->dwMask[i] = ntohl(pInfo->dwMask[i]);
				wsprintf((*iter)->ComputerInfo.szMask[i], "%d.%d.%d.%d", (pInfo->dwMask[i]>>24)&0xff, 
					(pInfo->dwMask[i]>>16)&0xff, (pInfo->dwMask[i]>>8)&0xff, (pInfo->dwMask[i])&0xff);
				pInfo->dwGateway[i] = ntohl(pInfo->dwGateway[i]);
				wsprintf((*iter)->ComputerInfo.szGateway[i], "%d.%d.%d.%d", (pInfo->dwGateway[i]>>24)&0xff, 
					(pInfo->dwGateway[i]>>16)&0xff, (pInfo->dwGateway[i]>>8)&0xff, (pInfo->dwGateway[i])&0xff);
			}
		}
	}
	sLock.SUnLock();	
	return 0;
}

/******************************************************************************
 *	MsgRcvRecData
 * ----------------------------------------------------------------------------
 *	General: 处理ID_SM_REC_DATA的消息
 *
 *	ipAddr: 是谁发的？
 *
 *	pvInfo: 需要处理的消息
 *
 *	dwLen: 消息长度
 *
 *	return:	 0成功，-1失败
 *****************************************************************************/
int MsgRcvRecData(IPR_Addr ipAddr, PVOID pvInfo, DWORD dwLen)
{
	int i, nBId, nTemp;
	pMemRecData pInfo;
	FIFOMSGITEM  Item;
	map<__int64,PCH_INFO>::iterator iter;
	SmartLock sLock(&g_IPRInfo.sec);
	pInfo = (pMemRecData)pvInfo;
	SlaverSession Slss;
	Slss.dwSlaverId = (DWORD)GetSlaverID(ipAddr);
	Slss.dwSessionId = pInfo->dwSessionId;
	sLock.SLock();
	iter = g_mSessionId_Ch.find(Slss.nSlSession);
#ifdef _DEBUG
	DbgPrint("datalen = %d", pInfo->nDataLen);
#endif
	if(iter != g_mSessionId_Ch.end())
	{
		PCH_INFO pCh = iter->second;
		nBId = pCh->nBId;
		nTemp = pInfo->nDataLen;
		i = 0;
		while(nTemp > 0)
		{
			if(nTemp > 256)
			{
				Item.Head.ucCommand = SYS_REC_DATALEN;
				Item.Head.wPara = pCh->nBCh;
				Item.Head.wDataLen = 256 + sizeof(WORD);
				Item.Msg.W1C1.w = pCh->RecOp.nCodec;
				memcpy(&Item.Msg.W1C1.uc, pInfo->szData + 256 * i, 256 + sizeof(WORD));
				HwIPRRecData(nBId, &Item);
			}
			else
			{
				Item.Head.ucCommand = SYS_REC_DATALEN;
				Item.Head.wPara = pCh->nBCh;
				Item.Head.wDataLen = nTemp + sizeof(WORD);
				Item.Msg.W1C1.w = pCh->RecOp.nCodec;
				memcpy(&Item.Msg.W1C1.uc, pInfo->szData + 256 * i, nTemp + sizeof(WORD));
				HwIPRRecData(nBId, &Item);
			}
			i++;
			nTemp -= 256;
		}
	}
	sLock.SUnLock();
	return 0;
}

//**************信令处理部分结束************************************************

/******************************************************************************
 *	ListenFn
 * ----------------------------------------------------------------------------
 *	General: 监听链接情况。
 *
 *	ipAddr: 地址
 *
 *	nFlag: 0断开，1链接上
 *****************************************************************************/
bool ListenFn(IPR_Addr ipAddr,int nFlag)
{
	//有新的Slaver链接上来
	if(nFlag == 1)
	{//这里不管，用更上层的心跳包来实现
	}
	else//有Slaver断开链接，需要将其释放
	{
		int i, nBId, nBindingChNum, nTemp;
		int nSlaverId;
		PCH_INFO pCh;
		PCALL_OP pCallOp;
		PIPR_INFO pIPRInfo;
		ipAddr.usPort = ntohs(ipAddr.usPort);
		SmartLock slock(&g_IPRInfo.sec);
		vector<pClientInfo>::iterator iter;
		SSM_SIMPLEEVENT SsmEvent;
		memset(&SsmEvent, 0, sizeof(SSM_SIMPLEEVENT));
		slock.SLock();
		for(iter = g_IPRInfo.vClntInfo.begin(); iter < g_IPRInfo.vClntInfo.end(); iter++)
		{
			if((*iter)->ipAddr.nLLaddr == ipAddr.nLLaddr)
			{//更新数据，代码需后续添加
				nSlaverId = (*iter)->nSlaverID;
				SsmEvent.wEventCode = E_IPR_LINK_REC_SLAVER_DISCONNECTED;
				SsmEvent.dwParam = ((*iter)->nSlaverID << 16);
				SsmEvent.dwSubReason = 0;
				SsmEvent.dwXtraInfo = 0;
				SsmEvent.dwDataLength = 0;
				for(nBId = 0; nBId < Cfg.nTotalBoards; nBId++)
				{
					if (Board[nBId].nState != BS_USABLE) continue;

					if(Board[nBId].nType == SSM_IPR_R_SOFT)
					{
						nSlaverId = (*iter)->nSlaverID;
						//先将已经与SLAVER绑定的通道释放掉
						for (i = 0, nBindingChNum = 0; i < Board[nBId].nMaxBoardCh; i++)
						{
							pCh = &Board[nBId].pCh[i];
							pCallOp = &pCh->CallOp;
							pIPRInfo = &pCh->IPR_Info;
							if(pIPRInfo->pTagetSlaver)
							{
								if(pIPRInfo->pTagetSlaver->nSlaverID == nSlaverId)
								{
									SlaverSession Slss;
									Slss.dwSlaverId = (DWORD)nSlaverId;
									Slss.dwSessionId = pIPRInfo->dwSessionId;
									map<__int64,PCH_INFO>::iterator SCHIter;
									if((SCHIter = g_mSessionId_Ch.find(Slss.nSlSession)) != g_mSessionId_Ch.end())
										g_mSessionId_Ch.erase(SCHIter);
									
									pIPRInfo->bChBinding = FALSE;
									pIPRInfo->dwSessionId = 0;
									pIPRInfo->pTagetSlaver = NULL;
									pCh->RecOp.nRecType = REC_NULL;
									pCh->RecOp.nEndReason = CHECKRECORD_TIMEUP_END;
									ChannelToNextStep(pCh,S_CALL_UNAVAILABLE);
									nBindingChNum++;
									g_IPRInfo.nUsefulChNO--;
								}
							}
						}
						
						//再计算出还需要释放的空闲通道的数量，并由通道号由大到小释放需要释放的空闲通道
						nTemp = (*iter)->nUsefulResources - nBindingChNum;	//还需要释放的空闲通道的数量
						for(i = Board[nBId].nMaxBoardCh - 1; i >= 0 && nTemp != 0; i--)
						{
							pCh = &Board[nBId].pCh[i];
							pCallOp = &pCh->CallOp;
							pCh->RecOp.nEndReason = CHECKRECORD_TIMEUP_END;
							if(pCallOp->wCallStep == S_CALL_STANDBY)
							{
								//			pCallOp->wCallStep = S_CALL_UNAVAILABLE;
								ChannelToNextStep(pCh,S_CALL_UNAVAILABLE);
								nTemp--;
								g_IPRInfo.nUsefulChNO--;
							}
						}
						
						//清除客户端得数据
						(*iter)->dwHeartBeatTime = 0;
						(*iter)->nUsefulResources = 0;
						(*iter)->nUsedResources = 0;
						(*iter)->nThreadPairs = 0;
						(*iter)->tempRes=0;
						(*iter)->bStarted = FALSE;
						break;
					}
				}
				break ;
			}
		}
		slock.SUnLock();
		slock.SLock();
		for(iter = g_IPRInfo.vClntInfo.begin(); iter < g_IPRInfo.vClntInfo.end(); iter++)
		{
			if((*iter)->ipAddr.nLLaddr == ipAddr.nLLaddr)
			{
				free(*iter);
				g_IPRInfo.vClntInfo.erase(iter);
				break;
			}
		}
		slock.SUnLock();
		if(SsmEvent.wEventCode != 0)
		{
			EnterCriticalSection(&csEventFilterLock);
			EventFilterA(&SsmEvent, NULL);
			LeaveCriticalSection(&csEventFilterLock);
		}
	}
	return true;
}

//*************************************************************************
//查询可用Slaver的数量
//RETURN:
// -1:  error occured
//else return count of slavers
//*************************************************************************
int WINAPI SsmIPRGetRecSlaverCount(int nBId)
{
	int nRecSlaverCount;
	
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRGetRecSlaverCount(%d): ", nBId);
		*DbgApiCh = -1;
    }
	
#endif
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	/* +++ end +++ */
	if(!g_IPRInfo.bHasKey)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPRecorder card can't detected usb key!");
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
	if(nBId < 0 || nBId >= Cfg.nTotalBoards)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "Invalid BoardID! BId = %d", nBId);
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}

	if(Cfg.nBoardModel[nBId] != SSM_IPR_R_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "BoardId=%d not SynIPRecorder!", nBId);
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}

	 nRecSlaverCount = g_IPRInfo.vClntInfo.size();

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        APIDEBUG_RETURN_INT(nRecSlaverCount)
    }
	
#endif
	
	return nRecSlaverCount;
}

//*************************************************************************
//查询可用Slaver列表，具体信息包括SlaverId、IP地址以及端口号
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//*************************************************************************
int WINAPI SsmIPRGetRecSlaverList(int nBId, int nRecSlaverNum, int* nReturnRecSlaverNum, PIPR_SLAVERADDR pIPR_SlaverAddr)
{
	int i; 
	vector<pClientInfo>::iterator iter;

#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRGetRecSlaverList(%d,%d,0x%08lx,0x%08lx): ", nBId, nRecSlaverNum, nReturnRecSlaverNum, pIPR_SlaverAddr);
		*DbgApiCh = -1;
	}
	
#endif
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	/* +++ end +++ */
	if(!g_IPRInfo.bHasKey)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPRecorder card can't detected usb key!");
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
	if(nBId < 0 || nBId >= Cfg.nTotalBoards)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "Invalid BoardID! BId = %d", nBId);
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	
	if(Cfg.nBoardModel[nBId] != SSM_IPR_R_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "BoardId=%d not SynIPRecorder!", nBId);
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}

	if(nRecSlaverNum <= 0)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "Invalid nRecSlaverNum! nRecSlaverNum = %d", nRecSlaverNum);
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}

	i = 0;
	SmartLock slock(&g_IPRInfo.sec);
	slock.SLock();
	for(iter = g_IPRInfo.vClntInfo.begin();iter < g_IPRInfo.vClntInfo.end();iter++)
	{
		pIPR_SlaverAddr->nRecSlaverID = (*iter)->nSlaverID;
		memcpy(&pIPR_SlaverAddr->ipAddr, &(*iter)->ipAddr, sizeof(IPR_Addr));
		pIPR_SlaverAddr->nThreadPairs = (*iter)->nThreadPairs;
		pIPR_SlaverAddr->nTotalResources = (*iter)->nUsefulResources;
		pIPR_SlaverAddr->nUsedResources = (*iter)->nUsedResources + (*iter)->tempRes;
		pIPR_SlaverAddr++;
		i++;
		if(i == nRecSlaverNum)
			break;
	}
	*nReturnRecSlaverNum = i;	//实际的SLAVER的个数，有可能小于nRecSlaverNum的值
	slock.SUnLock();

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        APIDEBUG_RETURN_OK
    }
#endif

	return 0;
}

//*************************************************************************
//查询指定Slaver的资源信息
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//*************************************************************************
int WINAPI SsmIPRGetRecSlaverInfo(int nBId, int nRecSlaverId, BOOL *bStarted, int *nTotalResources, int *nUsedResources, int *nThreadPairs, PCOMPUTER_INFO pcomputerinfo)
{
	BOOL bSlaverIdInvalid;
	vector<pClientInfo>::iterator iter;
	
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRGetRecSlaverInfo(%d,%d,0x%08lx,0x%08lx,0x%08lx,0x%08lx,0x%08lx): ", nBId,nRecSlaverId,bStarted,nTotalResources,nUsedResources,nThreadPairs,pcomputerinfo);
		*DbgApiCh = -1;
	}
	
#endif
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	/* +++ end +++ */
	if(!g_IPRInfo.bHasKey)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPRecorder card can't detected usb key!");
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
	if(nBId < 0 || nBId >= Cfg.nTotalBoards)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "Invalid BoardID! BId = %d", nBId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	
	if(Cfg.nBoardModel[nBId] != SSM_IPR_R_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "BoardId=%d not SynIPRecorder!", nBId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}

	SmartLock slock(&g_IPRInfo.sec);
	slock.SLock();
	bSlaverIdInvalid = TRUE;
	for(iter = g_IPRInfo.vClntInfo.begin(); iter < g_IPRInfo.vClntInfo.end(); iter++)
	{
		if((*iter)->nSlaverID == nRecSlaverId)
		{
			//输出参数赋值
			*bStarted = (*iter)->bStarted;
			*nTotalResources = (*iter)->nUsefulResources;
			*nUsedResources = (*iter)->nUsedResources + (*iter)->tempRes;
			*nThreadPairs = (*iter)->nThreadPairs;
			memcpy(pcomputerinfo, &(*iter)->ComputerInfo, sizeof(COMPUTER_INFO));

			bSlaverIdInvalid = FALSE;
			break;
		}
	}
	slock.SUnLock();

	if(bSlaverIdInvalid)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "nRecSlaverId = %d is invalid!", nRecSlaverId);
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
//启动指定的Slaver
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//*************************************************************************
int WINAPI SsmIPRStartRecSlaver(int nBId, int nRecSlaverId, int* nTotalResources, int* nThreadPairs)
{
	vector<pClientInfo>::iterator iter;
//	int i;
//    PCH_INFO pCh;
//     PCALL_OP p;
	int nNewUsefuleCh = 0;

#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRStartRecSlaver(%d,%d,%d,%d): ", nBId,nRecSlaverId,*nTotalResources,*nThreadPairs);
		*DbgApiCh = -1;
	}

#endif
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	/* +++ end +++ */
	if(!g_IPRInfo.bHasKey || HwGetAuthChNum(nBId) != g_IPRInfo.nTotalAuthChNO)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPRecorder card can't detected usb key!");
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
	if(nBId < 0 || nBId >= Cfg.nTotalBoards)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "Invalid BoardID! BId = %d", nBId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}

	if(Cfg.nBoardModel[nBId] != SSM_IPR_R_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "BoardId=%d not SynIPRecorder!", nBId);
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)
		{
			DVApiShowError();
		}
#endif
		APIDEBUG_APPEND_ERRMSG
        return -1;
	}

	if(*nTotalResources <= 0 || *nThreadPairs <= 0 || *nThreadPairs > 64)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "Value of parameter nTotalResources or nThreadPairs is invalid!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	if(*nTotalResources < *nThreadPairs)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "the number of total resources must equal to or more than the number of thread pairs!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	//找到对应的Slaver,并将相关配置发送出去
	SmartLock slock(&g_IPRInfo.sec);
	slock.SLock();
	for(iter = g_IPRInfo.vClntInfo.begin(); iter < g_IPRInfo.vClntInfo.end(); iter++)
	{
		if((*iter)->nSlaverID == nRecSlaverId)
		{
			//如果SLAVER已经启动，返回错误信息
			if((*iter)->bStarted)
			{
				wErrorCode = C_ERROR_INVALID_PARAMETER;
				wsprintf(szSsmErrMsg, "The Slaver has been started! SlaverID = %d", nRecSlaverId);
				APIDEBUG_APPEND_ERRMSG
				slock.SUnLock();
				return -1;
			}

			//获取真正可以继续开通的通道数量
 			if (*nTotalResources > g_IPRInfo.nIPRRAppCHNum - g_IPRInfo.nUsefulChNO)
			{
				wErrorCode = C_ERROR_INVALID_PARAMETER;
				wsprintf(szSsmErrMsg, "StartRecSlaver Failed! not enough Channel can use!");
				APIDEBUG_APPEND_ERRMSG
					slock.SUnLock();
					return -1;
			}
			if(*nTotalResources > (HwGetAuthChNum(nBId) - g_IPRInfo.nUsefulChNO))
			{
//				*nTotalResources = (HwGetAuthChNum(nBId) - g_IPRInfo.nUsefulChNO);
//				if(*nTotalResources <= 0)
//				{
					wErrorCode = C_ERROR_INVALID_PARAMETER;
					wsprintf(szSsmErrMsg, "StartRecSlaver Failed! not enough Auth Channel number!");
					APIDEBUG_APPEND_ERRMSG
					slock.SUnLock();
					return -1;
//				}
			}
			//发送消息
			//代码需后续添加			
			int nRtn = MSStartRecSlaver((*iter)->ipAddr,*nTotalResources,*nThreadPairs);
			if(nRtn == -1)
			{
				wErrorCode = C_ERROR_INVALID_PARAMETER;
				wsprintf(szSsmErrMsg, "StartRecSlaver Failed! at line %d",__LINE__);
				APIDEBUG_APPEND_ERRMSG
				slock.SUnLock();
				return -1;
			}
			//赋值相关成员
//			(*iter)->bStarted = TRUE;
//			(*iter)->nUsefulResources = *nTotalResources;
			(*iter)->nThreadPairs = *nThreadPairs;
			(*iter)->nIPRBId = nBId;
//			(*iter)->nUsedResources = 0;
			(*iter)->tempRes=*nTotalResources;
			//使相应数量的通道进入“空闲”状态
			for (int i = 0, nNewUsefuleCh = 0; i < Board[nBId].nMaxBoardCh && nNewUsefuleCh < *nTotalResources; i++)
			{
				PCH_INFO pCh = &Board[nBId].pCh[i];
				pCh->pCallOp = &pCh->CallOp;
				PCALL_OP p = pCh->pCallOp;
				if(p->wCallStep == S_CALL_UNAVAILABLE)
				{
					ChannelToNextStep(pCh, S_IPR_COMMUNICATING);
					nNewUsefuleCh++;
				}
			}

			g_IPRInfo.nUsefulChNO += (*iter)->tempRes/*(*nTotalResources)*/;

			APIDEBUG_RETURN_OK
			slock.SUnLock();
			return 0;
		}
	}
	slock.SUnLock();

	if(iter == g_IPRInfo.vClntInfo.end())
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "StartRecSlaver Failed! The Slaver is not exist! nRecSlaverId = %d.", nRecSlaverId);
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)
		{
			DVApiShowError();
		}
#endif
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
					
	wErrorCode = C_ERROR_INVALID_PARAMETER;
	wsprintf(szSsmErrMsg, "StartRecSlaver Failed! not enough Auth Channel number!");
#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg)
	{
		DVApiShowError();
	}
#endif
	APIDEBUG_APPEND_ERRMSG
	return -1;
}

//*************************************************************************
//关闭指定的Slaver
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//*************************************************************************
int WINAPI SsmIPRCloseRecSlaver(int nBId, int nRecSlaverId)
{
	BOOL bSlaverIdInvalid;
	vector<pClientInfo>::iterator iter;
	
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRCloseRecSlaver(%d, %d): ", nBId, nRecSlaverId);
		*DbgApiCh = -1;
	}
	
#endif
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	/* +++ end +++ */
	if(!g_IPRInfo.bHasKey)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPRecorder card can't detected usb key!");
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
	if(nBId < 0 || nBId >= Cfg.nTotalBoards)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "Invalid BoardID! BId = %d", nBId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	
	if(Cfg.nBoardModel[nBId] != SSM_IPR_R_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "BoardId=%d not SynIPRecorder!", nBId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}

	bSlaverIdInvalid = TRUE;
	SmartLock slock(&g_IPRInfo.sec);
	slock.SLock();
	for(iter = g_IPRInfo.vClntInfo.begin(); iter < g_IPRInfo.vClntInfo.end(); iter++)
	{
		if((*iter)->nSlaverID == nRecSlaverId)
		{
			//指定的SLAVER已经处于关闭状态
			if((*iter)->bStarted == FALSE)
			{
				wErrorCode = C_ERROR_INVALID_PARAMETER;
				wsprintf(szSsmErrMsg, "The Slaver has been closed! SlaverID = %d.", nRecSlaverId);
				APIDEBUG_APPEND_ERRMSG
				slock.SUnLock();
				return -1;
			}

			//向指定SLAVER发送关闭命令
			MSCloseRecSlaver((*iter)->ipAddr);
//			(*iter)->bStarted = FALSE;
			
			bSlaverIdInvalid = FALSE;
			break;
		}
	}
	slock.SUnLock();
	
	if(bSlaverIdInvalid)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "nRecSlaverId = %d is invalid!", nRecSlaverId);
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
//通知Slaver开始接收指定IP和PORT的RTP数据包
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//*************************************************************************
int WINAPI SsmIPRActiveSession(int nCh, int nRecSlaverId, DWORD dwSessionId, 
							   LPSTR szPriAddr, int nPriPort, int* pnPriRcvPort, int nPriCodec,
							   LPSTR szSecAddr, int nSecPort, int* pnSecRcvPort, int nSecCodec)
{
	BOOL bSlaverIdInvalid;
	vector<pClientInfo>::iterator iter;
	PCH_INFO pCh;
	PCALL_OP pCallOp;
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRActiveSession(%d,%d,%d,0x%08lx,%d,%d,0x%08lx,%d,%d): ",
			nCh,nRecSlaverId, dwSessionId, szPriAddr, nPriPort, nPriCodec, szSecAddr, nSecPort, nSecCodec);
		*DbgApiCh = nCh;
	}
	
#endif

	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	if (!ValidateAppCh(nCh))
	{
		return -1;
	}
	/* +++ end +++ */
	pCh = &Board[pAppCh[nCh].nBId].pCh[pAppCh[nCh].nBCh];
//	nBId = pCh->nBId;
// 	if(Cfg.nBoardModel[nBId] != SSM_IPR_R_SOFT)
// 	{
// 		wErrorCode = C_ERROR_INVALID_PARAMETER;
// 		wsprintf(szSsmErrMsg, "the channel is not IPRR!");
// 		APIDEBUG_APPEND_ERRMSG
// 		return -1;
// 	}
	pCallOp = pCh->pCallOp;
	if(Cfg.nBoardModel[pAppCh[nCh].nBId] != SSM_IPR_R_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Ch %d is not belong to a SynIPRecorder card!", nCh);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}

	if(!g_IPRInfo.bHasKey || HwGetAuthChNum(pCh->nBId) != g_IPRInfo.nTotalAuthChNO)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPRecorder card can't detected usb key!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}

	if(HwGetAuthExpired(pCh->nBId) == TRUE)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "SynIPAnalyzer card USB key authorization expired!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}

	if(IPRCheckCodecSupport(nPriCodec) == FALSE)
	{
		wErrorCode = C_ERROR_INVALID_FORMAT;
		wsprintf(szSsmErrMsg, "Primary station's codec %d unsupported!", nPriCodec);
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}

	if(IPRCheckCodecSupport(nSecCodec) == FALSE)
	{
		wErrorCode = C_ERROR_INVALID_FORMAT;
		wsprintf(szSsmErrMsg, "Secondary station's codec %d unsupported!", nSecCodec);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	
// 	pCallOp = pCh->pCallOp;
// 	if(Cfg.nBoardModel[pAppCh[nCh].nBId] != SSM_IPR_R_SOFT)
// 	{
//         wErrorCode = C_ERROR_INVALID_PARAMETER;
//         wsprintf(szSsmErrMsg, "Ch %d is not belong to a SynIPRecorder card!", nCh);
// 		APIDEBUG_APPEND_ERRMSG
// 			return -1;
// 	}

	if(pCallOp->wCallStep != S_CALL_STANDBY)
	{
		wErrorCode = C_ERROR_IdleChNotFound;
		wsprintf(szSsmErrMsg, "Ch %d is unusable or using!", nCh);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	SmartLock slock(&g_IPRInfo.sec);
	SlaverSession Slss;
	Slss.dwSlaverId = (DWORD)nRecSlaverId;
	Slss.dwSessionId = dwSessionId;
	slock.SLock();
	if(g_mSessionId_Ch.find(Slss.nSlSession) != g_mSessionId_Ch.end())
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "nRecSlaverId %d dwSessionId %d is Activing!", nRecSlaverId,dwSessionId);
		APIDEBUG_APPEND_ERRMSG
		slock.SUnLock();
		return -1;
	}
	slock.SUnLock();
	bSlaverIdInvalid = TRUE;
	slock.SLock();
	for(iter = g_IPRInfo.vClntInfo.begin(); iter < g_IPRInfo.vClntInfo.end(); iter++)
	{
		if((*iter)->nSlaverID == nRecSlaverId)
		{
			(*iter)->tempRes+=1;
			int temp=(*iter)->nUsedResources + (*iter)->tempRes;
			if(temp<=(*iter)->nUsefulResources)
			{
				int nRcvPPort,nRcvSPort;
				//向指定SLAVER发送开启相应的端口用于接收RTP数据的命令
//				map_res_slaver.insert(pair<int,int>(nCh,nRecSlaverId));
				nRcvPPort = (*iter)->wCurPort;
				(*iter)->wCurPort += 2;
				if((*iter)->wCurPort > (*iter)->wEndPort)
					(*iter)->wCurPort = (*iter)->wStartPort;
				*pnPriRcvPort = nRcvPPort;
				
				nRcvSPort = (*iter)->wCurPort;
				(*iter)->wCurPort += 2;
				if((*iter)->wCurPort > (*iter)->wEndPort)
					(*iter)->wCurPort = (*iter)->wStartPort;
				*pnSecRcvPort = nRcvSPort;
				
				if(MSActiveSession((*iter)->ipAddr,dwSessionId,szPriAddr,nPriPort,nRcvPPort,nPriCodec,
					szSecAddr,nSecPort,nRcvSPort,nSecCodec) == -1)
				{
					(*iter)->tempRes--;
					(*iter)->wCurPort = nRcvPPort;
					break;
				}
				
				bSlaverIdInvalid = FALSE;
				//pCallOp->wCallStep = S_IPR_USING;
				ChannelToNextStep(pCh, S_IPR_COMMUNICATING);
				pCh->IPR_Info.bChBinding = TRUE;
				pCh->IPR_Info.dwSessionId = dwSessionId;
				pCh->IPR_Info.pTagetSlaver = *iter;
				Slss.dwSlaverId = (DWORD)(*iter)->nSlaverID;
				Slss.dwSessionId = dwSessionId;
				g_mSessionId_Ch.insert(map<__int64, PCH_INFO>::value_type(Slss.nSlSession, pCh));	//当应用程序通过API函数将一个SESSION与一个通道成功绑定后，将SESSION与CH的对应关系保存到MAP中
				break;
			}
			else
			{
				(*iter)->tempRes--;
				wErrorCode=C_ERROR_ALL_RES_USED;
				wsprintf(szSsmErrMsg, "the resources of nRecSlaverId = %d are all on use!", nRecSlaverId);
				APIDEBUG_APPEND_ERRMSG
				slock.SUnLock();
				return -1;
			}
		}
	}
	slock.SUnLock();
	
	if(bSlaverIdInvalid)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "nRecSlaverId = %d is invalid!", nRecSlaverId);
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
//通知Slaver停止接收指定IP和PORT的RTP数据包
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//*************************************************************************
int WINAPI SsmIPRDeActiveSession(int nCh)
{
	PCH_INFO pCh;
	IPR_Addr ipAddr;
	
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRDeActiveSession(%d): ", nCh);
		*DbgApiCh = nCh;
    }
	
#endif
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	if (!ValidateAppCh(nCh))
	{
		return -1;
	}
	/* +++ end +++ */
	if(!g_IPRInfo.bHasKey)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPRecorder card can't detected usb key!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}	
	if(HwGetAuthExpired(pAppCh[nCh].nBId) == TRUE)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "SynIPAnalyzer card USB key authorization expired!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	if(Cfg.nBoardModel[pAppCh[nCh].nBId] != SSM_IPR_R_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Ch %d is not belong to a SynIPRecorder card!", nCh);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	
	pCh = &Board[pAppCh[nCh].nBId].pCh[pAppCh[nCh].nBCh];

	if(pCh->CallOp.wCallStep != S_IPR_USING)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "Ch %d has not bind with a session or communicating with slaver!", nCh);
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	
	if(pCh->IPR_Info.pTagetSlaver == NULL)
	{
		return -1;	//是否有必要对这里的指针进行判断，再讨论
	}
	//ChannelToNextStep(pCh, S_CALL_STANDBY);
	//pCh->pCallOp->wCallStep = S_CALL_STANDBY;
	ipAddr.nLLaddr = pCh->IPR_Info.pTagetSlaver->ipAddr.nLLaddr;
	if(MSDeActiveSession(ipAddr,pCh->IPR_Info.dwSessionId) == -1)
		ChannelToNextStep(pCh,S_IPR_USING);
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        APIDEBUG_RETURN_OK
    }
#endif
	
	return 0;
}

//*************************************************************************
//通知Slaver开始接收指定IP和PORT的RTP数据包并开始录音
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//*************************************************************************
int WINAPI SsmIPRActiveAndRecToFile(int nCh, int nRecSlaverId, int dwSessionId,
							  int nCodec, int* pnPriRcvPort, int* pnSecRcvPort,
							  LPCSTR pszFileName, int nFormat, DWORD dwStartPos, DWORD dwBytes, 
							  DWORD dwTime, int nMask)
{
	BOOL bSlaverIdInvalid;
	int nRecOtherType = 0;
	vector<pClientInfo>::iterator iter;
	PCH_INFO pCh;
	PCALL_OP pCallOp;
	tagNewSSAndRec ActiveAndRecInfo;
	
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRActiveAndRecToFile(%d,%d,%d,%d,0x%08lx,0x%08lx, %s, %d,%d,%d,%d,%d): ", nCh, nRecSlaverId, 
			dwSessionId, nCodec, pnPriRcvPort, pnSecRcvPort, pszFileName, nFormat, dwStartPos, dwBytes, dwTime, nMask);
		*DbgApiCh = nCh;
	}
	
#endif

	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	if (!ValidateAppCh(nCh))
	{
		return -1;
	}
	/* +++ end +++ */
	pCh = &Board[pAppCh[nCh].nBId].pCh[pAppCh[nCh].nBCh];
// 	int nBId = pCh->nBId;
// 	if(Cfg.nBoardModel[nBId] != SSM_IPR_R_SOFT)
// 	{
// 		wErrorCode = C_ERROR_INVALID_PARAMETER;
// 		wsprintf(szSsmErrMsg, "the channel is not IPRR!");
// 		APIDEBUG_APPEND_ERRMSG
// 			return -1;
// 	}
	if (G729A_EX == nFormat)
	{
		nFormat = G729A;
    }
	pCallOp = pCh->pCallOp;
	if(Cfg.nBoardModel[pAppCh[nCh].nBId] != SSM_IPR_R_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Ch %d is not belong to a SynIPRecorder card!", nCh);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	if(!g_IPRInfo.bHasKey || HwGetAuthChNum(pCh->nBId) != g_IPRInfo.nTotalAuthChNO)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPRecorder card can't detected usb key!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}

	if(HwGetAuthExpired(pCh->nBId) == TRUE)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "SynIPAnalyzer card USB key authorization expired!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}

	if(IPRCheckCodecSupport(nCodec) == FALSE)
	{
		wErrorCode = C_ERROR_INVALID_FORMAT;
		wsprintf(szSsmErrMsg, "Primary station's codec %d unsupported!", nCodec);
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	
// 	pCallOp = pCh->pCallOp;
// 	if(Cfg.nBoardModel[pAppCh[nCh].nBId] != SSM_IPR_R_SOFT)
// 	{
//         wErrorCode = C_ERROR_INVALID_PARAMETER;
//         wsprintf(szSsmErrMsg, "Ch %d is not belong to a SynIPRecorder card!", nCh);
// 		APIDEBUG_APPEND_ERRMSG
// 			return -1;
// 	}

	if(pCallOp->wCallStep != S_CALL_STANDBY)
	{
		wErrorCode = C_ERROR_IdleChNotFound;
		wsprintf(szSsmErrMsg, "Ch %d is unusable or using!", nCh);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}

	PREC_OP p = &pCh->RecOp; 
	if (p-> nRecType != REC_NULL)
	{
		wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Channel is busy recording! ch = %d.", pCh->nAppCh);
		APIDEBUG_APPEND_ERRMSG
        return /*FALSE*/-1;
	}
	int Codec;
	if (nFormat == -1) Codec = p->nDfltRecCodec;
    else              Codec = nFormat;

	p->nRecType = REC_FILE;

	SmartLock slock(&g_IPRInfo.sec);
	SlaverSession Slss;
	Slss.dwSlaverId = (DWORD)nRecSlaverId;
	Slss.dwSessionId = dwSessionId;
	slock.SLock();
	if(g_mSessionId_Ch.find(Slss.nSlSession) != g_mSessionId_Ch.end())
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "nRecSlaverId %d dwSessionId %d is Activing!", nRecSlaverId,dwSessionId);
		p->nRecType = REC_NULL;
		APIDEBUG_APPEND_ERRMSG
		slock.SUnLock();
		return -1;
	}

	slock.SUnLock();
	bSlaverIdInvalid = TRUE;
	slock.SLock();
	for(iter = g_IPRInfo.vClntInfo.begin(); iter < g_IPRInfo.vClntInfo.end(); iter++)
	{
		if((*iter)->nSlaverID == nRecSlaverId)
		{
			(*iter)->tempRes+=1;
			int temp=(*iter)->nUsedResources + (*iter)->tempRes;
			if(temp<=(*iter)->nUsefulResources)
			{
				int nRcvPPort,nRcvSPort;
				//向指定SLAVER发送开启相应的端口用于接收RTP数据的命令
//				map_res_slaver.insert(pair<int,int>(nCh,nRecSlaverId));
				nRcvPPort = (*iter)->wCurPort;
				(*iter)->wCurPort += 2;
				if((*iter)->wCurPort > (*iter)->wEndPort)
					(*iter)->wCurPort = (*iter)->wStartPort;
				*pnPriRcvPort = nRcvPPort;
				
				nRcvSPort = (*iter)->wCurPort;
				(*iter)->wCurPort += 2;
				if((*iter)->wCurPort > (*iter)->wEndPort)
					(*iter)->wCurPort = (*iter)->wStartPort;
				*pnSecRcvPort = nRcvSPort;
				
				if(pCh->IPR_Info.bInBandDTMFChk)
					nRecOtherType |= 0x2;

				ActiveAndRecInfo.dwSessionId = dwSessionId;
				strcpy(ActiveAndRecInfo.szFilePath, pszFileName);
				ActiveAndRecInfo.dwStartPos = dwStartPos;
				ActiveAndRecInfo.dwRecTime = dwTime;
				ActiveAndRecInfo.dwRecLength = dwBytes;
				ActiveAndRecInfo.nFormat = /*nFormat*/Codec;
				ActiveAndRecInfo.nRecMixType = pCh->IPR_Info.nRecorderMixerType;
				ActiveAndRecInfo.nRecOtherType = nRecOtherType;
				ActiveAndRecInfo.nRecPVlm = pCh->IPR_Info.nRecorderPriVlm;
				ActiveAndRecInfo.nRecSVlm = pCh->IPR_Info.nRecorderSecVlm;
				ActiveAndRecInfo.nMask = nMask;
				ActiveAndRecInfo.nRTPPayload = nCodec;
				ActiveAndRecInfo.nRcvPPort = nRcvPPort;
				ActiveAndRecInfo.nRcvSPort = nRcvSPort;
				if(MSSendInfo((*iter)->ipAddr, ID_MS_CONNECT_SS_AND_REC, &ActiveAndRecInfo, sizeof(tagNewSSAndRec)) == -1)
				{
					(*iter)->tempRes--;
					(*iter)->wCurPort = nRcvPPort;
					break;
				}

				bSlaverIdInvalid = FALSE;
				ChannelToNextStep(pCh, S_IPR_COMMUNICATING);
				pCh->IPR_Info.bChBinding = TRUE;
				pCh->IPR_Info.dwSessionId = dwSessionId;
				pCh->IPR_Info.wWaitingforReplyMsgId = ID_MS_CONNECT_SS_AND_REC;
				pCh->IPR_Info.pTagetSlaver = *iter;
				Slss.dwSlaverId = (DWORD)(*iter)->nSlaverID;
				Slss.dwSessionId = dwSessionId;
				g_mSessionId_Ch.insert(map<__int64, PCH_INFO>::value_type(Slss.nSlSession, pCh));	//当应用程序通过API函数将一个SESSION与一个通道成功绑定后，将SESSION与CH的对应关系保存到MAP中
				break;

			}
			else
			{
				(*iter)->tempRes--;
				wErrorCode=C_ERROR_ALL_RES_USED;
				wsprintf(szSsmErrMsg, "the resources of nRecSlaverId = %d are all on use!", nRecSlaverId);
				p->nRecType = REC_NULL;
				APIDEBUG_APPEND_ERRMSG
				slock.SUnLock();
				return -1;
			}
		}
	}
	slock.SUnLock();
	
	if(bSlaverIdInvalid)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "nRecSlaverId = %d is invalid!", nRecSlaverId);
		p->nRecType = REC_NULL;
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
//通知Slaver停止接收指定IP和PORT的RTP数据包并停止录音
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//*************************************************************************
int WINAPI SsmIPRDeActiveAndStopRecToFile(int nCh)
{
	PCH_INFO pCh;
	IPR_Addr ipAddr;
	
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRDeActiveAndStopRecToFile(%d): ", nCh);
		*DbgApiCh = nCh;
    }
	
#endif
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	if (!ValidateAppCh(nCh))
	{
		return -1;
	}
	/* +++ end +++ */
	if(!g_IPRInfo.bHasKey)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPRecorder card can't detected usb key!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}	
	if(HwGetAuthExpired(pAppCh[nCh].nBId) == TRUE)
	{
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg, "SynIPAnalyzer card USB key authorization expired!");
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	if(Cfg.nBoardModel[pAppCh[nCh].nBId] != SSM_IPR_R_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Ch %d is not belong to a SynIPRecorder card!", nCh);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	
	pCh = &Board[pAppCh[nCh].nBId].pCh[pAppCh[nCh].nBCh];

	if(pCh->CallOp.wCallStep == S_IPR_COMMUNICATING)
	{
		pCh->IPR_Info.wDelaySendMsgId = ID_MS_STOP_REC_AND_DISCONNECT;
		return 0;
	}
	if(pCh->CallOp.wCallStep != S_IPR_USING)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "Ch %d has not bind with a session or communicating with slaver!", nCh);
		APIDEBUG_APPEND_ERRMSG
		return -1;
	}
	
	if(pCh->IPR_Info.pTagetSlaver == NULL)
	{
		return -1;	//是否有必要对这里的指针进行判断，再讨论
	}

	ipAddr.nLLaddr = pCh->IPR_Info.pTagetSlaver->ipAddr.nLLaddr;
	MSSendInfo(ipAddr, ID_MS_STOP_REC_AND_DISCONNECT, &(pCh->IPR_Info.dwSessionId), sizeof(DWORD));
	if(pCh->IPR_Info.wDelaySendMsgId == ID_MS_STOP_REC_AND_DISCONNECT)
	{
		pCh->IPR_Info.wDelaySendMsgId = 0;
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
//设置录音音量
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//*************************************************************************
int WINAPI SsmIPRSetRecVolume(int nChId, int nPrimaryVlm, int nSecondaryVlm)
{
	PCH_INFO pCh;
	
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRSetRecVolume(%d,%d,%d): ", nChId, nPrimaryVlm, nSecondaryVlm);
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
	if(!g_IPRInfo.bHasKey)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPRecorder card can't detected usb key!");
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
	if(Cfg.nBoardModel[pAppCh[nChId].nBId] != SSM_IPR_R_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Ch %d is not belong to a SynIPRecorder card!", nChId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	
	pCh->IPR_Info.nRecorderPriVlm = nPrimaryVlm;
	pCh->IPR_Info.nRecorderSecVlm = nSecondaryVlm;
	
	if((pCh->RecOp.nRecType == REC_FILE) ||
       (pCh->RecOp.nRecType == REC_FILE_PAUSED) ||
       (pCh->RecOp.nRecType == REC_MEM))
	{
		tagSetVolumn setVolumn;
		setVolumn.nRecPrimaryVolume = nPrimaryVlm;
		setVolumn.nRecSecondaryVolume = nSecondaryVlm;
		setVolumn.dwSessionId = pCh->IPR_Info.dwSessionId;
		MSSendInfo(pCh->IPR_Info.pTagetSlaver->ipAddr,ID_MS_SET_VOLUMN,&setVolumn,sizeof(setVolumn));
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
//设置带内DTMF检测功能开关
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//*************************************************************************
int WINAPI SsmIPRSetInBandDTMFChkFlag(int nChId, BOOL bEnable)
{
	PCH_INFO pCh;
	
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRSetInBandDTMFChkFlag(%d,%d): ", nChId, bEnable);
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
	if(!g_IPRInfo.bHasKey)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPRecorder card can't detected usb key!");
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
	if(Cfg.nBoardModel[pAppCh[nChId].nBId] != SSM_IPR_R_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Ch %d is not belong to a SynIPRecorder card!", nChId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}

	if(bEnable !=0 && bEnable != 1)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "The value of parameter 2 is invalid! value = %d.", bEnable);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	
	pCh->IPR_Info.bInBandDTMFChk = bEnable;
	
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        APIDEBUG_RETURN_OK
    }
#endif
	
	return 0;
}

//*************************************************************************
//查询带内DTMF检测功能开关
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//*************************************************************************
int WINAPI SsmIPRGetInBandDTMFChkFlag(int nChId)
{
	PCH_INFO pCh;
	
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRGetInBandDTMFChkFlag(%d): ", nChId);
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
	if(!g_IPRInfo.bHasKey)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPRecorder card can't detected usb key!");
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
	if(Cfg.nBoardModel[pAppCh[nChId].nBId] != SSM_IPR_R_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Ch %d is not belong to a SynIPRecorder card!", nChId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        APIDEBUG_RETURN_INT(pCh->IPR_Info.bInBandDTMFChk)
    }
#endif

	return pCh->IPR_Info.bInBandDTMFChk;
}

//*************************************************************************
//设置混音类型
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//*************************************************************************
int WINAPI SsmIPRSetMixerType(int nChId, int nFlag)
{
	PCH_INFO pCh;
	
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRSetMixerType(%d,%d): ", nChId, nFlag);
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
	if(!g_IPRInfo.bHasKey)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPRecorder card can't detected usb key!");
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
	if(Cfg.nBoardModel[pAppCh[nChId].nBId] != SSM_IPR_R_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Ch %d is not belong to a SynIPRecorder card!", nChId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	
	pCh->IPR_Info.nRecorderMixerType = nFlag;
	
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        APIDEBUG_RETURN_OK
    }
#endif
	
	return 0;
}

//*************************************************************************
//查询混音类型
//RETURN:
// -1:  error occured
//  0:  operation succeeds
//*************************************************************************
int WINAPI SsmIPRGetMixerType(int nChId)
{
	PCH_INFO pCh;
	
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRGetMixerType(%d): ", nChId);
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
	if(!g_IPRInfo.bHasKey)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPRecorder card can't detected usb key!");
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
	if(Cfg.nBoardModel[pAppCh[nChId].nBId] != SSM_IPR_R_SOFT)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Ch %d is not belong to a SynIPRecorder card!", nChId);
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        APIDEBUG_RETURN_INT(pCh->IPR_Info.nRecorderMixerType)
    }
#endif
	
	return pCh->IPR_Info.nRecorderMixerType;
}

//Recorder模块的8ms中断，主要是为了检测USB KEY是否在正常工作着
void IPROnTimer()
{

}

//授权管理
void IPRAuthManager(int nHasKey)
{
	SSM_SIMPLEEVENT SsmEvent;
	
	g_IPRInfo.bHasKey = nHasKey;

	memset(&SsmEvent, 0, sizeof(SSM_SIMPLEEVENT));
	if(nHasKey)
	{
		SsmEvent.wEventCode = E_RCV_IPR_DONGLE_ADDED;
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
		SsmEvent.wEventCode = E_RCV_IPR_DONGLE_REMOVED;
		SsmEvent.dwParam = 0;
		SsmEvent.dwSubReason = 0;
		SsmEvent.dwXtraInfo = 0;
		SsmEvent.dwDataLength = 0;
		EnterCriticalSection(&csEventFilterLock);
		EventFilterA(&SsmEvent, NULL);
		LeaveCriticalSection(&csEventFilterLock);		
	}
}

//通过IP和端口判断是哪个Slaver
int GetSlaverID(IPR_Addr ipAddr)
{
	vector<pClientInfo>::iterator iterClt;
	PCH_INFO pCh = NULL;
	int nSlaverID;
	SmartLock sLock(&g_IPRInfo.sec);
	sLock.SLock();
	for(iterClt = g_IPRInfo.vClntInfo.begin(); iterClt < g_IPRInfo.vClntInfo.end(); iterClt++)
	{
		if((*iterClt)->ipAddr.nLLaddr == ipAddr.nLLaddr)//条件满足说明这个心跳包是已经存在的SLAVER发送过来的
		{	
			nSlaverID = (*iterClt)->nSlaverID;
			sLock.SUnLock();
			return nSlaverID;
		}
	}
	sLock.SUnLock();
	return -1;
}


//+++start++ add by cyq for iprr and ipra
DWORD WINAPI SsmGetUSBKeySerial(int nBId)
{
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	/* +++ end +++ */
	int nBoardMoodel = SsmGetBoardModel(nBId);
	if (nBoardMoodel==0xFD )
		return HwUSBKeySerial(nBId,20);
	else if (nBoardMoodel==0xFE)
		return HwUSBKeySerial(nBId,21);
	return -1;
}

BOOL WINAPI SsmIsBoardIPR(int nBID)
{
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	/* +++ end +++ */
	int nBoardMoodel = SsmGetBoardModel(nBID);
	if (nBoardMoodel==0xFD || nBoardMoodel==0xFE)
		return true;
	return false;
}
//+++ end ++ add by cyq for iprr and ipra

int WINAPI SsmIPRConnectToSlaver(char* szSvrAddr,int nSvrPort)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmIPRConnectToSlaver(%s,%d): ", szSvrAddr,nSvrPort);
		*DbgApiCh = -1;
    }
	
#endif
	/* +++ start +++ add by jince problem:Q5320-19 修改原因:添加判断*/
	if (!SsmApiIsOpen())
	{
		return -1;
	}
	/* +++ end +++ */
	if(!g_IPRInfo.bHasKey)
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "SynIPRecorder card can't detected usb key!");
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	if(!strcmp(szSvrAddr,g_IPRInfo.szRecorderServerIP)&&(nSvrPort == g_IPRInfo.nRecorderServerPort))
	{
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "the szSvrAddr and nSvrPort are not slaver listen address!");
		APIDEBUG_APPEND_ERRMSG
			return -1;
	}
	int rtn = MSConnect(szSvrAddr,nSvrPort,NULL,0);
	if(rtn<0)
	{
		wsprintf(szSsmErrMsg,"Connect to slaver(%s:%d) fail",szSvrAddr,nSvrPort);
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)
		{
			APIDEBUG_RETURN_INT(rtn);
		}
#endif
	}
	else
	{
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)
		{
			APIDEBUG_RETURN_OK;
		}
#endif
	}
	return rtn;
}

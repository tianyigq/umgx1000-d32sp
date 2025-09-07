//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：isdncall.h
//摘    要：有关ISDN呼叫函数声明
//

//*******************************************************************************
// 修改记录：
// 1.   标记：wangjiang for cPCI 2003.4.23
//  增加对SHD-30/60/120A-CT/CPCI SHT-16B-CT/CPCI卡以及热插拔的支持。
//*******************************************************************************

#ifdef OS_MSWIN
#include <windows.h>
#endif

//#ifdef _DSS1DLL_CPP
// #define DSS1DLL_CPP
//#else
// #define DSS1DLL_CPP extern
//#endif

#ifdef _ISDNCALL_CPP
#define DSS1DLL_CPP
#else
#define DSS1DLL_CPP extern
#endif

//+++START+++ modified by ys for 30c/60c/30b-fj, 2007.05.30
typedef BOOL (WINAPI* DSS1_B_LppVpB)(LPSTR, PVOID, BOOL *);
//+++ END +++ modified by ys for 30c/60c/30b-fj, 2007.05.30
typedef BOOL (WINAPI* DSS1_I_I)(int);
//typedef BOOL (WINAPI* DSS1_I_p)   (int *);
typedef int (WINAPI* DSS1_I_p)(int *);
typedef int (WINAPI* DSS1_I_IpI)(int, int *);
typedef BOOL (WINAPI* DSS1_I_V)(void);
typedef BOOL (WINAPI* DSS1_V_V)(void);
typedef BOOL (WINAPI* DSS1_I_Bt)(BYTE);
typedef BOOL (WINAPI* DSS1_I_pB)(BYTE *);
typedef BOOL (WINAPI* DSS1_I_lpB)(LPBYTE);

typedef BOOL (WINAPI* DSS1_I_II)(int, int);
typedef BOOL (WINAPI* DSS1_I_IpU)(int, PUINT);
typedef BOOL (WINAPI* DSS1_I_IP)(int, PVOID);

typedef BOOL (WINAPI* DSS1_I_III)(int, int, int);
typedef BOOL (WINAPI* DSS1_I_IIpI)(int, int, int *, BOOL);
typedef BOOL (WINAPI* DSS1_I_IIpB)(int, int, int *, int);//added by xxj for OS-2863 指定通道区间搜索空闲呼出通道 2012.11.06
typedef BOOL (WINAPI* DSS1_I_IIBt)(int, int, BYTE);
typedef BOOL (WINAPI* DSS1_I_IIlpB)(int, int, LPBYTE);
typedef BOOL (WINAPI* DSS1_I_IIlpBUc)(int, int, LPBYTE,UCHAR);
typedef BOOL (WINAPI* DSS1_I_IWP)(int, WORD, PVOID);

typedef BOOL (WINAPI* DSS1_I_IIBtBt)(int, int, BYTE, BYTE);
typedef BOOL (WINAPI* DSS1_I_IIlpBlpBUc)(int, int, LPBYTE, LPBYTE,UCHAR);

typedef void (WINAPI* DSS1_V_pWpWpWpW)(WORD*, WORD*, WORD*, WORD*);   //Appended by wangjiang 2003.5.21 for Version Check

//add by JK shi for 支持SetKB功能, begin
typedef int (WINAPI* DSS1_I_II2)(int, int);
typedef int (WINAPI* DSS1_I_IIBt2)(int, int, BYTE);
typedef int (WINAPI* DSS1_I_IIBL)(int, int, BOOL);
//add by JK shi for 支持SetKB功能, end

typedef int (WINAPI* DSS1_I_IIUc)(int, int, UCHAR);   //added by sh for 新增函数设置ISDN主叫号码是否显示,2008-01-15

//add by JKS for 万腾-得到号码类型 2007.12.10, 0
typedef int (WINAPI* DSS1_I_I4)(int, int, int, int);
typedef int (WINAPI* DSS1_I_I3pI)(int, int, int, int*);
//add by JKS for 万腾-得到号码类型 2007.12.10, 1
typedef int (WINAPI* DSS1_I_I3pcS)(int, int, int, LPCSTR);//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
typedef void (WINAPI* DSS1_V_W)(WORD);//added by yy for SC-3602, 2009.12.01
typedef int (WINAPI* DSS1_I_IpS)(int, int, LPSTR);	//added by wangfeng for sc-5268, 2010.09.07

typedef int (WINAPI* DSS1_I_IIW)(int,int,WORD);//added by yy for SC-5215, 2010.08.24
typedef int (WINAPI *LPFDSS1GetIsdnParameter)(int , int , UCHAR , UCHAR ,UCHAR ,
                     PUCHAR , WORD , LPWORD );

typedef int (WINAPI *LPFDSS1SetIsdnParameter)(int , int , UCHAR , UCHAR ,
                     PUCHAR , WORD );

typedef int (WINAPI *LPFDSS1SetIsdnParameterA)(int , int , UCHAR , PUCHAR , PUCHAR , PUCHAR, WORD );//added by xzw for DS-30118

typedef int (WINAPI* LPFDSS1SetUserInfo)(int , int , BYTE* ,WORD );

#define ISDNTxCallerIdBUFSZIE 21

typedef struct tagISDN_CFG
{
    int  nUseISDNMode;
    char szCalloutCallerIdPcm[MAX_PCM][ISDNTxCallerIdBUFSZIE];//modify by yy for SC-5855
	char szCalloutCallerId[ISDNTxCallerIdBUFSZIE];
    UCHAR ucCRCMode[MAX_PCM]; //add by wangjiang 2002.10.29
}ISDN_CFG, *PISDN_CFG;

//+++Start+++ added by xxj for OS-2863 指定通道区间搜索空闲呼出通道 2012.11.06
#define MAX_CHSECTION 0x400

typedef struct _CHSEARCH
{
	int	nPcmFrom;	//开始PCM
	int	nPcmTo;		//结束PCM，类型和开始PCM一致
	int	nTsFrom;	//开始Ts
	int nTsTo;		//结束Ts
}CHSEARCH, *PCHSEARCH;
//+++End+++ added by xxj for OS-2863 指定通道区间搜索空闲呼出通道 2012.11.06

typedef struct tagDSS1_DLL
{
    char  szDllFile[MAX_PATH];
    HINSTANCE hDll;

    //--------Init the DSS1, Set the Para
    DSS1_V_pWpWpWpW  DSS1GetVersion; //add by wangjiang for Ver4.0 2003.5.21
    //+++START+++ modified by ys for 30c/60c/30b-fj, 2007.05.30
    DSS1_B_LppVpB  DSS1VarInit0;
    //+++ END +++ modified by ys for 30c/60c/30b-fj, 2007.05.30
    DSS1_V_V   DSS1Close;
    DSS1_I_I   DSS1SetMaxLinker;
    DSS1_I_V   DSS1GetMaxLinker;
    DSS1_I_II   DSS1SetDialTimeOut;
    DSS1_I_I   DSS1GetDialTimeOut;
    DSS1_I_II   DSS1SetRestartTimeOut;
    DSS1_I_I   DSS1GetRestartTimeOut;
    DSS1_I_II   DSS1SetEstablishTimeOut;
    DSS1_I_III   DSS1SetCircuitAttribute;
    DSS1_I_II   DSS1GetCircuitAttribute;

    //---------Control the Call Proc
    DSS1_I_p   DSS1SearchIdleCallOutCircuit;
    //DSS1_I_IpI   DSS1SearchNextIdleCallOutCircuit;
	DSS1_I_IIpI	DSS1SearchNextIdleCallOutCircuit ;
	DSS1_I_IIpB DSS1SearchNextIdleCallOutCircuitA ; //added by xxj for OS-2863 指定通道区间搜索空闲呼出通道 2012.11.06
    DSS1_I_IIlpB  DSS1SetTxCallerId;
    DSS1_I_IIlpB  DSS1GetTxCallerId;

    DSS1_I_IIlpBUc  DSS1SetTxSubAddress;

    DSS1_I_II   DSS1GetCircuitStateKeepTime;
    DSS1_I_IIlpB  DSS1GetPhoNumStr;
    DSS1_I_II   DSS1GetPhoNumLen;
    DSS1_I_IIlpB  DSS1GetSubAddress;

    DSS1_I_IIlpB  DSS1GetCallerSubAddress;
    DSS1_I_IIlpB  DSS1GetCallerId;
    DSS1_I_IIlpB  DSS1GetTxCallerSubAddress;
    DSS1_I_IIlpB  DSS1GetDisplayMsg;
    DSS1_I_I   DSS1GetLinkerStatus;
    DSS1_I_IpU   DSS1GetRestartFailCic;
    DSS1_I_IIlpB  DSS1GetDiscReason;
    DSS1_I_lpB   DSS1GetLastErrMsg;

    DSS1_I_IIlpBlpBUc  DSS1AutoDial;
	DSS1_I_I  DSS1SetSyslogLevel;
    DSS1_I_II   DSS1ChkAutoDial;
    DSS1_I_II   DSS1GetChStat;
    DSS1_I_II   DSS1Alerting;
    DSS1_I_II   DSS1PickUp;
    DSS1_I_III   DSS1HangUp;
    DSS1_I_IIlpB  DSS1AppendPhoNum;
    DSS1_V_V   DSS1MainLoop;

    //-------Transfer the IFrame, Cmd, Status between LAPD and DSS1
    DSS1_I_IWP   DSS1WriteLapdMsg;
    DSS1_I_IP   DSS1ReadLapdMsg;
    DSS1_I_IP   DSS1UpdateLapdStatus;
    DSS1_I_IP   DSS1UpdateLapdCommand;
    DSS1_I_I   DSS1GetReadLapdMsgLen;
    DSS1_I_I   DSS1GetMsgInFree;

    DSS1_I_IIlpB  DSS1GetFollowMeCallerId; //add by wangjiang 2002.5.19

    DSS1_I_I   DSS1StartLinker; //Add by wangjiang for cPCI 2003.4.23
    DSS1_I_I   DSS1StopLinker;  //Add by wangjiang for cPCI 2003.4.23
	DSS1_I_IIlpB		DSS1GetProgressMsg;//added by sh for 获取PROGRESS消息, 2008-03-27
	
    //add by JK shi for 支持SetKB功能, begin
    DSS1_I_II2   Dss1GetAutoSendKBFlag;
    DSS1_I_II2   Dss1GetKB;
    DSS1_I_IIBt2  Dss1SetKB;
    DSS1_I_IIBL   Dss1EnableAutoSendKB;
    //add by JK shi for 支持SetKB功能, end

    //add by JK Shi for 设置原主叫号码, begin
    DSS1_I_IIlpB  DSS1SetTxOriginalCallerID;
    //add by JK Shi for 设置原主叫号码, end

    //add for 大连天信-接收用户自定义主叫号码, 2006-11-21, begin
    DSS1_I_IIlpB  DSS1GetUserCallerId;
    //add for 大连天信-接收用户自定义主叫号码, 2006-11-21, end
    DSS1_I_IIUc   DSS1SetCallerIdPresent;//added by sh for 新增函数设置ISDN主叫号码是否显示,2008-01-15


    //add by JKS for 万腾-得到号码类型 2007.12.10, 0
    DSS1_I_I4   DSS1SetNumType;
    DSS1_I_I3pI   DSS1GetNumType;
    //add by JKS for 万腾-得到号码类型 2007.12.10, 1

    //add by JK for 强讯-计费 2007.12.10
    DSS1_I_III   DSS1SetCharge;
    //add by JK for 强讯-计费 2007.12.10
	//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	DSS1_I_II2			DSS1SetLogEnable;
	DSS1_I_I3pcS		DSS1SetLogAttribute;
	//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

	//add by JK for for sc-3041, obtain user-user information, 3-6-09
	DSS1_I_IIlpB		DSS1GetUserInfo;
	DSS1_V_W	DSS1SetMaxWaitAutoDialAnswerTime;//added by yy for SC-3602, 2009.12.01
	DSS1_I_III  DSS1SetMaxWaitAutoDialAnswerTimeEx;//added by yy for SC-5215, 2010.08.24
	LPFDSS1SetUserInfo		DSS1SetUserInfo;

	LPFDSS1GetIsdnParameter DSS1GetIsdnParameter;
	LPFDSS1SetIsdnParameter DSS1SetIsdnParameter;
	LPFDSS1SetIsdnParameterA DSS1SetIsdnParameterA;//added by xzw for DS-30118
	DSS1_I_II   DSS1GetRedirReason;	//added by wangfeng for sc-5268, 2010.09.07
	DSS1_I_IpS	DSS1GetRedirectNum;	//added by wangfeng for sc-5268, 2010.09.07

	DSS1_I_I    ISDNControlWriteFile;//added by ym for isdn record 2014/06/26
	DSS1_I_II2   DSS1GetRmtCircuitNo;
}DSS1_DLL, *PDSS1_DLL;

DSS1DLL_CPP DSS1_DLL DSS1_dll[2]; //User side or Net side

DSS1DLL_CPP BOOL LoadDllDSS1(LPSTR errmsg, int i);
DSS1DLL_CPP void FreeDllDSS1(int nUserOrNet);

DSS1DLL_CPP void DSS1GetVersion(int nUserOrNet, WORD *pwMajor, WORD *pwMinor, WORD *pwThird, WORD *pwBuild); //add by wangjiang for Ver4.0 2003.5.21
//+++START+++ modified by ys for 30c/60c/30b-fj, 2007.05.30
DSS1DLL_CPP BOOL DSS1VarInit0(int nUserOrNet, LPSTR lpCfgFile, BOOL *bUseT1);
//+++ END +++ modified by ys for 30c/60c/30b-fj, 2007.05.30
DSS1DLL_CPP int DSS1SetMaxLinker(int nUserOrNet, int nMaxLinker);
DSS1DLL_CPP int DSS1GetMaxLinker(int nUserOrNet);
DSS1DLL_CPP int DSS1SetDialTimeOut(int nUserOrNet, int nTimeOut);
DSS1DLL_CPP int DSS1GetDialTimeOut(int nUserOrNet);
DSS1DLL_CPP int DSS1SetRestartTimeOut(int nUserOrNet, int nTimeOut);
DSS1DLL_CPP int DSS1GetRestartTimeOut(int nUserOrNet);
DSS1DLL_CPP int DSS1SetEstablishTimeOut(int nUserOrNet, int nTimeOut);
DSS1DLL_CPP int DSS1SetCircuitAttribute(int nUserOrNet, int nLinkerNo, int nCircuitNo, int nAttribute);
DSS1DLL_CPP int DSS1GetCircuitAttribute(int nUserOrNet, int nLinkerNo, int nCircuitNo);
DSS1DLL_CPP int DSS1SearchIdleCallOutCircuit(int nUserOrNet, int *pLinkerNo);
DSS1DLL_CPP int DSS1SetTxCallerId(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszTxCallerId);
DSS1DLL_CPP int DSS1SetTxSubAddress(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszTxSubAddress,UCHAR ucSubAddressLen);
DSS1DLL_CPP int DSS1AutoDial(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszPhoNum, BYTE* pszPhoSubAddress,UCHAR ucSubAddressLen);
DSS1DLL_CPP int DSS1SetSyslogLevel(int nUserOrNet, int nLogLevel);
DSS1DLL_CPP int DSS1ChkAutoDial(int nUserOrNet, int nLinkerNo, int nCircuitNo);
DSS1DLL_CPP int DSS1GetChStat(int nUserOrNet, int nLinkerNo, int nCircuitNo);
DSS1DLL_CPP int DSS1GetCircuitStateKeepTime(int nUserOrNet, int nLinkerNo, int nCircuitNo);
DSS1DLL_CPP int DSS1GetPhoNumStr(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszPhoNum);
DSS1DLL_CPP int DSS1GetPhoNumLen(int nUserOrNet, int nLinkerNo, int nCircuitNo);
DSS1DLL_CPP int DSS1GetSubAddress(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszSubAddress);
DSS1DLL_CPP int DSS1GetCallerId(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszCallerId);
DSS1DLL_CPP int DSS1GetCallerSubAddress(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszSubAddress);
DSS1DLL_CPP int DSS1GetTxCallerId(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszTxCallerId);
DSS1DLL_CPP int DSS1GetTxCallerSubAddress(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszTxSubAddress);
DSS1DLL_CPP int DSS1GetDisplayMsg(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pbDispMsg);
DSS1DLL_CPP int DSS1Alerting(int nUserOrNet, int nLinkerNo, int nCircuitNo);
DSS1DLL_CPP int DSS1PickUp(int nUserOrNet, int nLinkerNo, int nCircuitNo);
DSS1DLL_CPP int DSS1HangUp(int nUserOrNet, int nLinkerNo, int nCircuitNo, int nReason);
DSS1DLL_CPP int DSS1GetLinkerStatus(int nUserOrNet, int nLinkerNo);
DSS1DLL_CPP void DSS1Close(int nUserOrNet);
DSS1DLL_CPP int DSS1AppendPhoNum(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszPhoNum);
DSS1DLL_CPP int DSS1GetRestartFailCic(int nUserOrNet, int nLinkerNo, UINT *pRestartFailCic);
DSS1DLL_CPP void DSS1MainLoop(int nUserOrNet);
DSS1DLL_CPP int DSS1GetDiscReason(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* bDiscReason);
DSS1DLL_CPP int DSS1GetLastErrMsg(int nUserOrNet, PUCHAR bErrMsg);
DSS1DLL_CPP int DSS1WriteLapdMsg(int nUserOrNet, int LinkerNum, WORD Length, PVOID *pMesg);
DSS1DLL_CPP int DSS1ReadLapdMsg(int nUserOrNet, int LinkerNum, PVOID *pMesg);
DSS1DLL_CPP int DSS1UpdateLapdStatus(int nUserOrNet, int LinkerNum, PVOID *pMesg);
DSS1DLL_CPP int DSS1UpdateLapdCommand(int nUserOrNet, int LinkerNum, PVOID *pMesg);
DSS1DLL_CPP int DSS1GetReadLapdMsgLen(int nUserOrNet, int LinkerNum);
DSS1DLL_CPP int DSS1GetMsgInFree(int nUserOrNet, int LinkerNum);
DSS1DLL_CPP int DSS1GetFollowMeCallerId(int, int, int, BYTE *);

DSS1DLL_CPP int DSS1StartLinker(int nUserOrNet, int LinkerNum); //Add by wangjiang for cPCI 2003.4.23
DSS1DLL_CPP int DSS1StopLinker(int nUserOrNet, int LinkerNum); //Add by wangjiang for cPCI 2003.4.23

//add by JK shi for 支持SetKB功能, begin
DSS1DLL_CPP int Dss1SetKB(int nUserOrNet, int nLinkerNum, int nCircuitNum, BYTE btSigKB);
DSS1DLL_CPP int Dss1EnableAutoSendKB(int nUserOrNet, int nLinkerNum, int nCircuitNum, BOOL bEnable);
DSS1DLL_CPP int Dss1GetAutoSendKBFlag(int nUserOrNet, int nLinkerNum, int nCircuitNum);
DSS1DLL_CPP int Dss1GetKB(int nUserOrNet, int nLinkerNum, int nCircuitNum);
//add by JK shi for 支持SetKB功能, end
DSS1DLL_CPP int Dss1SetCallerIdPresent(int nUserOrNet, int nLinkerNum, int nCircuitNum, UCHAR ucPresentation);//added by sh for 新增函数设置ISDN主叫号码是否显示,2008-01-15
//add by JK Shi for 设置原主叫号码, begin
DSS1DLL_CPP int DSS1SetTxOriginalCallerID(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszTxCallerId);
//add by JK Shi for 设置原主叫号码, end

//add for 大连天信-接收用户自定义主叫号码, 2006-11-21, begin
DSS1DLL_CPP int DSS1GetUserCallerId(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pszCallerId);
//add for 大连天信-接收用户自定义主叫号码, 2006-11-21, end

//add by JKS for 万腾-得到号码类型 2007.12.10, 0
DSS1DLL_CPP int DSS1SetNumType(int nUserOrNet, int nLinkerNo, int nCircuitNo, int nNumClass, int nNumType);
DSS1DLL_CPP int DSS1GetNumType(int nUserOrNet, int nLinkerNo, int nCircuitNo, int nNumClass, int* pNumType);
//add by JKS for 万腾-得到号码类型 2007.12.10, 1


//add by JK for 强讯-计费 2007.12.10
DSS1DLL_CPP int DSS1SetCharge(int nUserOrNet, int nLinkerNo, int nCircuitNo, int ChargeFlag);
//add by JK for 强讯-计费 2007.12.10
//add by JK for for sc-3041, obtain user-user information, 3-6-09
DSS1DLL_CPP int DSS1GetUserInfo(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pUUI);
DSS1DLL_CPP int DSS1SetUserInfo(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pUUI,WORD wLen);
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
DSS1DLL_CPP	int  DSS1SetLogEnable(int nUserOrNet, int nLogEnable,int nLogCreatMode);
DSS1DLL_CPP	int  DSS1SetLogAttribute(int nUserOrNet, int nLogCreatPeriod,int nLogMaxKeep,int nLogMaxPeriod,LPCSTR pLogFilePath);
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
DSS1DLL_CPP void DSS1SetMaxWaitAutoDialAnswerTime(WORD wSeconds);//added by yy for SC-3602, 2009.12.01
DSS1DLL_CPP int  DSS1SetMaxWaitAutoDialAnswerTimeEx(int nUserOrNet, int nLinkerNum, int nCircuitNum, int wSeconds);//added by yy for SC-5215, 2010.08.24

DSS1DLL_CPP int DSS1GetProgressMsg(int nUserOrNet, int nLinkerNo, int nCircuitNo, BYTE* pbMsg);//added by sh for 获取PROGRESS消息, 2008-03-27

DSS1DLL_CPP int DSS1GetRedirReason(int nUserOrNet, int nLinkerNo, int nCircuitNo);	//added by wangfeng for sc-5268, 2010.09.07
DSS1DLL_CPP int DSS1GetRedirectNum(int nUserOrNet, int nLinkerNo, int nCircuitNo, LPSTR szRedirectNum);	//added by wangfeng for sc-5268, 2010.09.07

DSS1DLL_CPP ISDN_CFG ISDNCfg;

DSS1DLL_CPP int GetIsdnParameter(PCH_INFO pCh, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,UCHAR ucParamIndex,
                     PUCHAR pucContent, WORD wNumberOfBytesToWrite, LPWORD lpNumberOfBytesWritten);

DSS1DLL_CPP int DSS1GetIsdnParameter(int nUserOrNet,int nLinkerNo, int nCircuitNo, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,UCHAR ucParamIndex,
                     PUCHAR pucContent, WORD wNumberOfBytesToWrite, LPWORD lpNumberOfBytesWritten);

DSS1DLL_CPP int GetISDNRmtAppCh(PCH_INFO pCh);

DSS1DLL_CPP int DSS1GetRmtCircuitNo(int nUserOrNet, int nLinkerNo, int nCircuitNo);

DSS1DLL_CPP int SetIsdnParameter(PCH_INFO pCh, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,
                     PUCHAR pucContent, WORD wNumberOfBytesToWrite);

DSS1DLL_CPP int SetIsdnParameterA(PCH_INFO pCh, UCHAR ucMsgTypeCode, PUCHAR pucParamTypeCode,
                     PUCHAR pucContent, PUCHAR pucNumberOfBytesToWrite,WORD wNumberOfUnit);//added by xzw for DS-30118

DSS1DLL_CPP int DSS1SetIsdnParameter(int nUserOrNet, int nLinkerNo, int nCircuitNo, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,
                     PUCHAR pucContent, WORD wNumberOfBytesToWrite);

DSS1DLL_CPP int DSS1SetIsdnParameterA(int nUserOrNet, int nLinkerNo, int nCircuitNo, UCHAR ucMsgTypeCode, PUCHAR pucParamTypeCode,
                     PUCHAR pucContent, PUCHAR pucNumberOfBytesToWrite,	WORD wNumberOfUnit);//added by xzw for DS-30118

//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：HwDll.h
//摘    要：有关硬件层函数等声明
//

//*******************************************************************************
// 修改记录：
// 1.   标记：wangjiang for cPCI 2003.4.23
//  增加对SHD-30/60/120A-CT/CPCI SHT-16B-CT/CPCI卡以及热插拔的支持。
//*******************************************************************************

#ifndef _HWDLL_H_
#define _HWDLL_H_

#include "platform/compat.h"

extern "C"
{
#include "mcmmn/mFIFO.h"
}

#ifdef OS_MSWIN
#include <windows.h>
#endif

#include "mcmmn/mCONST.h"
#include "mcmmn/mSTCT.h"
#include "mcmmn/Ss7Msu.h"   //added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
#include "../adapter.pci_usb-shdpci_shdusb/HwFax.h"

#ifdef _HWDLL_CPP
#define HWDLL_CPP
#else
#define HWDLL_CPP extern
#endif

//#define MAX_BOARD 8 //masked by wangjiang 2002.10.10
#define MAX_BOARD 22 //added by wangjiang 2002.10.10  //by xxb 10-->20,2005.05.27
					//changed by netwolf for SynIPR from 20 to 22,2011.08.03

/*enum {
 HW_QUERY_OpPlay,  //0
 HW_QUERY_OpRecord,  //1
 HW_QUERY_OpTxDtmf,  //2
 HW_QUERY_OpTxFlash,  //3
 HW_QUERY_OpRxDtmf,  //4

 HW_QUERY_OpBus,   //5

 HW_QUERY_OpInter,  //6
 HW_QUERY_OpRing,  //7
 HW_QUERY_ASDT,   //8
 HW_QUERY_OpTxTone,  //9

 HW_QUERY_OpToneDetect, //10

 HW_QUERY_OpRingDetect, //11
 HW_QUERY_OpCallerId, //12
 HW_QUERY_OpBargeIn,  //13
 HW_QUERY_OpPickup,  //14

 HW_QUERY_OpAdaptiveFilter, //15
 HW_QUERY_OpRecAGC,   //16
 HW_QUERY_OpAccreditId,  //17
 HW_QUERY_OpConf,   //18
 HW_QUERY_OpSetRecMixer,  //19

 HW_QUERY_OpADC,    //20
 HW_QUERY_OpPowerAmp,  //21

 HW_QUERY_OpPolarRvrs,  //22
 HW_QUERY_OpMicGain,   //23

 HW_QUERY_OpPcmLineStatus, //24
 HW_QUERY_OpSS1,    //25
 HW_QUERY_OpSetLinkFromBusVolume, //26

 HW_QUERY_OpSetTxTonePara=27, // appended by cxg,2001.07.19

 HW_QUERY_OpRcvFSK=28,   // appended by cxg for RcvFSK, 2001.08.06

 HW_QUERY_OpModem = 30,   // 30 appended by xxb,07.04,2001
 HW_QUERY_OpSerialIo,   // 31  appended by xxb,07.04,2001
 HW_QUERY_STOPDIALTONEONDTMF=32, //appended by cxg,2001.09.21
 HW_QUERY_OpCTBus = 40,        //40  appended by xxb,2001.11.07

 HW_QUERY_OpSoftFax=41,  // soft-fax 2002.07.03
 HW_QUERY_OpMp3Rec=42,  // MP3 record. Appended by xxb,2002.10.24
};*/

typedef	int		(WINAPI* LPFHw_I_IpVI)				(int, void *, int);
typedef	int		(WINAPI* LPFHw_I_IpVIpI)			(int, void *, int, int *);


typedef int (WINAPI* LPFHw_I_I)(int);
typedef WORD(WINAPI* LPFHw_W_I)(int);
typedef DWORD (WINAPI* LPFHw_dW_I)(int);
typedef void (WINAPI* LPFHw_V_I)(int);
typedef BOOL (WINAPI* LPFHw_B_I)(int);     //add by wangjiang for cPCI 2003.4.23
typedef char(WINAPI* LPFHw_C_II)(int, int);
typedef int (WINAPI* LPFHw_I_II)(int, int);
typedef void (WINAPI* LPFHw_V_II)(int, int);
typedef WORD(WINAPI* LPFHw_W_II)(int, int);
typedef BYTE(WINAPI* LPFHw_Y_II)(int, int);
typedef void (WINAPI* LPFHw_V_IpC)(int, LPSTR);
typedef void (WINAPI* LPFHw_V_IpVoid)(int, PFIFOMSGITEM);	//added by wangfeng for synIPR, 2011.06.29
typedef void (WINAPI* LPFHw_V_IIpNpN)(int, int, int*, int*);	//added by wangfeng for synIPR, 2011.06.30
typedef DWORD (WINAPI* LPFHw_dW_II)(int, int);
typedef BOOL (WINAPI* LPFHw_B_II)(int, int);
typedef LPDWORD(WINAPI* LPFHw_pW_II)(int, int);
typedef BOOL (WINAPI* LPFHw_B_IpUC)(int, UCHAR *);    //add by wangjiang 2002.10.29
typedef BOOL (WINAPI* LPFHw_B_III)(int, int, int);
typedef void (WINAPI* LPFHw_V_III)(int, int, int);
typedef void (WINAPI* LPFHw_V_IIC)(int, int, char);
typedef void (WINAPI* LPFHw_V_IIB)(int, int, BOOL);
typedef void (WINAPI* LPFHw_V_IIY)(int, int, BYTE);
typedef void (WINAPI* LPFHw_V_IIW)(int, int, WORD);
typedef void (WINAPI* LPFHw_V_IIdW)(int, int, DWORD);
typedef int (WINAPI* LPFHw_I_IIpC)(int, int, LPSTR);
typedef BOOL (WINAPI* LPFHw_B_IIpC)(int, int, LPSTR);
typedef BOOL (WINAPI* LPFHw_B_IIpN)(int, int, int*);
typedef int (WINAPI* LPFHw_I_IIUC)(int, int, UCHAR);     //add by wangjiang 2002.8.14
typedef void (WINAPI* LPFHw_V_IIWpW)(int, int, WORD, LPWORD);
typedef BOOL (WINAPI* LPFHw_B_IIWW)(int, int, WORD, WORD);
typedef void (WINAPI* LPFHw_V_IIpWpW)(int, int, PWORD, PWORD);
typedef void (WINAPI* LPFHw_V_IIII)(int, int, int, int);
typedef BOOL (WINAPI* LPFHw_B_IIII)(int, int, int, int);    // appended by cxg,02.20,2002 for API-DEBUG
typedef void (WINAPI* LPFHw_V_IIIB)(int, int, int, BOOL);
typedef void (WINAPI* LPFHw_V_IIIY)(int, int, int, BYTE);
typedef void (WINAPI* LPFHw_V_IIBI)(int, int, BOOL, int);
typedef void (WINAPI* LPFHw_V_IIpdWpdW)(int, int, PDWORD, PDWORD);
typedef void (WINAPI* LPFHw_V_pWpWpWpW)(WORD*, WORD*, WORD*, WORD*);   //Appended by wangjiang 2002.5.8 for Version Check
typedef void (WINAPI* LPFHw_V_IIpYdWdWI)(int, int, LPBYTE, DWORD, DWORD, int);

typedef void (WINAPI* LPFHw_V_IIIpV)(int, int, int, PVOICEIOINFO);

typedef void (WINAPI* LPFHw_V_IIIpYdWdWI)(int, int, int, LPBYTE, DWORD, DWORD, int);//Appended by xxb,2002.10.30
typedef BOOL (WINAPI* LPFHw_B_IIIBpC)(int, int, int, BOOL, LPSTR);
typedef BOOL (WINAPI* LPFHw_B_IIIII)(int, int, int, int, int);
typedef BOOL (WINAPI* LPFHw_B_IIIIII)(int, int, int, int, int, int);     //appended by cxg,2001.07.19
typedef BOOL (WINAPI* LPFHw_B_IIpIpIpIpI)(int, int, int*, int*, int*, int*);   //appended by cxg,2001.07.19
typedef int (WINAPI* LPFHw_I_IIpuCW)(int, int, PUCHAR, WORD);
typedef void (WINAPI* LPFHw_V_IIpfn)(int, int, PFNONSYSTODLLMSG);

typedef void (WINAPI* LPFHw_V_IIpDW)(int, int, PDWORD);     //Added by xxb for 模拟电话线被叫摘机检测新算法,2003.2.26
typedef void (WINAPI* LPFHw_V_IpV)(int, LPVOID);		//added by wangfeng for DST-24B Release, 2009.06.09

// appended by xxb 07.16.2001 ++++++
typedef int (WINAPI* LPFHw_I_IIIpC)(int, int, int, char*);
typedef int (WINAPI* LPFHw_I_IIC)(int, int, char);
typedef int (WINAPI* LPFHw_I_IIpY)(int, int, unsigned char*);
// appended by xxb 07.16.2001 ------
typedef int (WINAPI* LPFHw_I_IIIIpC)(int, int, int, char*);	//added by netwolf for 防止读取数据过头，2010.11.17
// soft-fax mjb 2002.08.21 ++++++
typedef int (WINAPI* LPFHw_I_IIpW)(int, int, WORD *);
// soft-fax mjb 2002.08.21 ------


typedef void (WINAPI* LPFHw_V_IB)(int, BOOL);

// appended by cxg for RcvFSK, 2001.08.06
typedef int (WINAPI* LPFHw_I_IIWWYW)(int , int , WORD , WORD , UCHAR , WORD);

// appended by mjb for RcvFSK, 2001.12.04
typedef int (WINAPI* LPFHw_I_IIWWPYY)(int , int , WORD , WORD , PUCHAR , UCHAR);

typedef void (WINAPI* LPFHw_V_IdW)(int, DWORD);   //add by wangjiang for CPCI 2002.10.11

typedef int (WINAPI* LPFLTM_I_IIII)(int, int, int, int);
typedef int (WINAPI* LPFLTM_I_IIWII)(int, int, WORD, int, int);   //added by xxh for 会议放背景音成员可听可不听, 2004.12.08
typedef int (WINAPI* LPFLTM_I_IIIIpVpVBB)(int, int, int, int, PLTM_LINKINFO, PLTM_LINKINFO,BOOL,BOOL);//动态发言停止后，失去默认发言能力
typedef void (WINAPI* LPFLTM_V_IIII)(int, int, int, int);

#include "mcmmn/Ss7Msu.h"
typedef int (WINAPI* LPFHw_I_III)(int, int, int);
typedef int (WINAPI* LPFHw_I_IIWpuC)(int, int, WORD, PUCHAR);
typedef int (WINAPI* LPFHw_I_IIIpuC)(int, int, int, PUCHAR);
//+++START+++ modified by ys for 30c/60c/30b-fj, 2007.05.30
//typedef int  (WINAPI* LPFHw_I_IIpL3CMD)   (int,int,PL3CMD);
//typedef int  (WINAPI* LPFHw_I_IIpMTP2_STATUS) (int,int,PMTP2_STATUS);
//+++ END +++ modified by ys for 30c/60c/30b-fj, 2007.05.30
typedef int (WINAPI* LPFHw_I_IIpW)(int, int, PWORD);

typedef int (WINAPI* LPFHw_I_IuCuC)(int, UCHAR, UCHAR);

#include "mcmmn/mISDN.h"
typedef BOOL (WINAPI* LPFHw_B_IIWpUC)(int, int, WORD, PUCHAR);
typedef BOOL (WINAPI* LPFHw_B_IIpUC)(int, int, PUCHAR);
typedef BOOL (WINAPI* LPFHw_B_IIPLAPDCMD)(int, int , PLAPDCMD);
typedef BOOL (WINAPI* LPFHw_B_IIPLAPDSTATUS)(int , int , PLAPD_STATUS);

typedef int (WINAPI* LPFHw_I_IIIpL)(int, int, int, LONG *);

typedef BOOL (WINAPI* LPFHw_B_uCIWWpuCpCS)(UCHAR, int, WORD, WORD, PUCHAR, CRITICAL_SECTION*);
typedef int (WINAPI* LPFHw_I_IIuC)(int, int, unsigned char *);
//definition of board information struct

//add by wangjiang for cPCI 2003.4.23
typedef int (WINAPI* LPFHw_B_IpUpU)(int, PUCHAR, PUCHAR);

typedef BOOL (WINAPI* LPFHw_B_IPDW)(int, PDWORD);     //added by yxh for 深圳海力邦, 2004.11.15
typedef void (WINAPI* LPFHw_V_IIIII)(int, int, int, int, int);     //added by yxh for 2B+D, 2004.12.27
typedef void (WINAPI* LPFHw_V_IIIPIPI)(int, int, int, int*, int*);    //added by yxh for 2B+D, 2004.12.27
typedef BOOL (WINAPI* LPFHw_B_IUpVI)(int, UCHAR, PVOID, int);     //added by yxh for 051121-new-北京慧点-使用9052、9030芯片的卡增加读写EEPROM中固定8字节接口, 2005.12.06
//+++START+++ added by helei, modified & merged by jyp for voip-group,2006.12.25
typedef BOOL (WINAPI *LPFHw_B_IIIDW)(int, int,  int, DWORD);
typedef BOOL (WINAPI *LPFHw_B_IIIPDW)(int, int,  int, PDWORD);
typedef void (WINAPI *LPFHw_V_BpV)(BOOL, LPVOID);
typedef BOOL (WINAPI *LPFHw_B_IIC)(int, int, CHAR);
//+++ END +++ added by helei, modified & merged by jyp for voip-group,2006.12.25
typedef void (WINAPI *LPFHw_V_IIpV)(int, int, void *);

typedef void (WINAPI *LPFHw_B_IIp4345)(int);//added by netwolf for sc-4345
typedef BOOL (WINAPI *LPFHw_B_IUC)(int,UCHAR);//added by netwolf for sc-4345
typedef BOOL(WINAPI *LPFHw_B_IPW)(int, PWORD);
typedef BOOL (WINAPI *LPFHwSetRecReadOffset)(int,int,LPDWORD);//added by pgy for OS-1190

typedef DWORD (WINAPI *LPFHw_B_IPUSBS)(int);//add by cyq for IPRR and IPRA to get usb Serial

//+++start+++ added by netwolf for v.34,2010.05.20
typedef void (WINAPI *LPFHw_II_FaxVox)(int,int,WORD);
typedef void (WINAPI *LPFHw_III_FaxVox)(int,int,WORD);
//+++ end +++ added by netwolf for v.34,2010.05.20


typedef void (WINAPI *LPFHw_I_GetHardwareMessage)(unsigned short *message);
typedef void (WINAPI *LPFHw_I_AddMemToList)(unsigned char *buf, unsigned int len, int format, int index);
typedef void (WINAPI *LPFHw_I_StartPlayList)(int nBId, int nBCh, unsigned short wListLen, unsigned short *pwList, int nFormat,BOOL bCallWait);
typedef void (WINAPI *LPFHw_I_FreeIndexData)(int index);
typedef BOOL (WINAPI *LPFHw_III_IsOctExist)();
typedef int  (WINAPI *LPFHw_III_ConnectOctTerms)(int nBId,int nCh1,int nCh2);
typedef int  (WINAPI *LPFHw_III_DisconnectTerms)(int nBId,int ch1,int ch2);

typedef BOOL (WINAPI *LPFHw_III_InitOctBoard)(int nBId,char* strConfigFile);

typedef BOOL (WINAPI *LPFHw_III_ResetOctBoard)(int nBId,char* strConfigFile);

typedef BOOL (WINAPI *LPFHw_III_CloseOctBoard)(int nBId);

typedef int (WINAPI* LPFHw_I_IIICpC)(int, int, int, const char*);
#if defined(S905X_LINUX)
typedef void (WINAPI *LPFHw_I_ModifyT38Attribute)(int, PVOID);
typedef BOOL (WINAPI *LPFHw_III_ActiveRtpSession)(int nBId,int nBCh,int nPayload,int nRtpPayload,int nPtime,int nDynTvNumber,int nSendDTMFType,int nFaxMode,PCHAR pIP,int nPort);
#else
typedef void (WINAPI *LPFHw_I_ModifyT38Attribute)(int,WORD *);
typedef BOOL(WINAPI *LPFHw_III_ActiveRtpSession)(int nBId, int octid, int nBCh, int nPayload, int nRtpPayload, int nPtime,int nAmrAlign,int nSendDTMFType,int nFaxMode);
#endif
typedef BOOL (WINAPI *LPFHw_I_ChangeFaxMode)(int, int, PVOID);
typedef void (WINAPI* LPFHw_SRTPMessage)(int nBId,int nBCh, int suite, char *key_send, int key_send_len,
unsigned int ssrc_send,char *key_recv, int key_recv_len, int srtp_flag);
typedef BOOL (WINAPI *LPFHw_II_DeActiveRtpSession)(int nBId,int nBCh);
typedef BOOL (WINAPI *LPFHw_III_StartCapture)(int nBId,int nCh,int nTimeOut);
typedef BOOL (WINAPI *LPFHw_III_StopCapture)(int nBId, int nCh);
typedef void (WINAPI *LPFHW_III_SetOctSyslogLevel)(int nLevel);
typedef BOOL (WINAPI *LPFHw_B_V)();
typedef BOOL (WINAPI *LPFHw_B_IIDWDWB)(int, int, DWORD, DWORD, BOOL);
typedef BOOL (WINAPI *LPFHw_B_IIW)(int, int, WORD);
typedef BOOL(WINAPI *LPFHw_III_StartRecorder)(int nBId, int nCh);
typedef BOOL(WINAPI *LPFHw_III_StopRecorder)(int nBId, int nCh);
typedef BOOL(WINAPI *LPFHw_I_SetLoopBack)(int nBId, int nPcmNo, int dwMode);
typedef BOOL(WINAPI *LPFHw_I_SetPTT)(int nBId, int nCh, int operation);
typedef int (WINAPI* LPFHw_RawMessage)(int nBId, WORD wPara, UCHAR uCommand, WORD wDataLen, void* pData);
typedef void (WINAPI* LPFHw_V_IIUCUC)(int, int, UCHAR,UCHAR);

typedef struct tagHW_DLL
{
    char  szDllFile[MAX_PATH];
    HINSTANCE hDll;
#ifdef OS_UNIX
    LPFHw_V_I           HwDelayIntTime; //appended by zgy in 3.6.2002
#endif
    LPFHw_B_IIIBpC  HwInitBoard;
    LPFHw_V_I   HwCloseBoard;
    LPFHw_B_III   HwQuery;
    LPFHw_I_I   HwIsr;
	LPFHw_V_IpV		HwOnRecRawData;		//added by wangfeng for DST-24B Release, 2009.06.09
	LPFHw_V_IpV		HwOnRecBitFlow;		//added by wangfeng for DST-24B Release, 2009.06.09

    LPFHw_V_IB   HwSuspendClock;

    LPFHw_I_I   HwGetMaxCh;
    LPFHw_V_IpC   HwGetErrMsg;
    LPFHw_I_I   HwGetBoardType;
    LPFHw_I_II   HwGetChType;
    LPFHw_I_II   HwGetCodecType;

    LPFHw_I_I   HwGetBoardState; // appended by xxb, 07.06,2001

    LPFHw_B_II   HwGetHookFlag;

    LPFHw_B_IIpIpIpIpI HwGetTxTonePara;  //appended by cxg,2001.07.19

    LPFHw_B_II   HwChkTxFlash;

    LPFHw_W_II   HwGetPeakBW;
    LPFHw_V_IIB   HwSetIsToneFlag; //appended by CXG for 放宽背靠背忙音检测条件,2001.11.22

    LPFHw_B_II   HwGetRingFlag;
    LPFHw_V_II   HwStartRingDetect;
    LPFHw_V_II   HwCloseRingDetect;
    LPFHw_V_II   HwInitCallerIdAnalizer;
    LPFHw_V_II   HwStartCallerIdReceiver;
    LPFHw_V_II   HwCloseCallerIdReceiver;
    LPFHw_I_II   HwGetCallerIdStyle;

    LPFHw_V_II   HwPickup;
    LPFHw_V_II   HwHangup;

    LPFHw_W_II   HwGetBargeInSens;
    LPFHw_W_II   HwGetIsBargeInDtrmTime;

    LPFHw_V_IIB   HwSwitchAdaptiveFilter;
    LPFHw_V_IIB   HwSwitchAdaptiveFilterStudy;
    LPFHw_B_II   HwGetAdaptiveFilter;
    LPFHw_B_II   HwGetAdaptiveFilterStudy;

    LPFHw_V_II   HwSaveEchoKillerPara;
    LPFHw_dW_II   HwGetEchoKillerRatio;

    LPFHw_I_II   HwGetDfltPlayCodec;
    LPFHw_V_III   HwSetPlayVolume;
    LPFHw_V_IIB   HwSetDSPF;
    LPFHw_B_II   HwGetDSPF;
    LPFHw_V_IIB   HwSetBISPF;
    LPFHw_B_II   HwGetBISPF;

    //LPFHw_V_IIpYdWdWI HwStartPlay;
    LPFHw_V_IIIpV  HwStartPlay;
    LPFHw_V_II   HwStopPlay;
    LPFHw_dW_II   HwGetPlayedLen;
    LPFHw_dW_II   HwGetPlayOffset;
    LPFHw_V_IIdW  HwSetStopPlayOffset;
    LPFHw_I_II   HwChkPlay;

    // 01.09.2002
    LPFHw_I_IIpC  HwSetDTMFStopPlayCharSet;
    LPFHw_I_IIpC  HwGetDTMFStopPlayCharSet;
    LPFHw_B_II   HwGetHSPF;
    // 01.09.2002

    LPFHw_I_II   HwGetDfltRecCodec;
    LPFHw_V_III   HwSetRecVolume;
    LPFHw_V_IIBI  HwSetRecMixer;
//+++start+++ masked by jyp for 使G729a和其他格式操作一样 SC-1647
// LPFHw_V_IIBI  HwSetG729RecMixer;    //added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
//+++ end +++ masked by jyp for 使G729a和其他格式操作一样 SC-1647

    LPFHw_B_IIpN  HwGetRecMixer;
    LPFHw_V_IIpYdWdWI HwStartRecord;
    LPFHw_V_II   HwStopRecord;
    LPFHw_dW_II   HwGetRecOffset;
    LPFHw_dW_II   HwGetRecordedLen;
	LPFHw_V_IpVoid	  HwIPRRecData;		//added by wangfeng for synIPR, 2011.06.29
	LPFHw_V_IIpNpN	HwIPRGetRecVlm;		//added by wangfeng for synIPR, 2011.06.30
	LPFHw_I_II HwIPRGetMixerType;		//added by wangfeng for synIPR, 2011.06.30
	LPFHw_B_II HwIPRGetInBandDTMFChk;	//added by wangfeng for synIPR, 2011.06.30
	LPFHw_W_I	HwGetAuthChNum;			//added by netwolf for SynIPR USBKey,2011.07.20
	LPFHw_B_I HwGetAuthExpired;		//added by wangfeng for vp-42, 2012.01.10

	LPFHw_V_II			HwRecRawData;		//added by wangfeng for DST-24B Release, 2009.06.09
	LPFHw_V_II			HwStopRecRawData;	//added by wangfeng for DST-24B Release, 2009.06.09
	LPFHw_V_IIW			HwSetRecRawCtrl0;	//added by wangfeng for DST-24B Release, 2009.06.09
	LPFHw_V_IIW			HwSetRecRawCtrl1;	//added by wangfeng for DST-24B Release, 2009.06.09
	LPFHw_V_II			HwStartRecBitFlow;	//added by wangfeng for DST-24B Release, 2009.06.09
	LPFHw_V_II			HwStopRecBitFlow;	//added by wangfeng for DST-24B Release, 2009.06.09
	LPFHw_V_IIW			HwSetVoxChSelect;	//added by wangfeng for os-414, 2011.09.01

    LPFHw_V_IIB   HwSetRecAGC;
    LPFHw_B_II   HwGetRecAGCSwitch;
    LPFHw_V_III   HwSetNoModuleChBusRec; //added by xxh for 10f, 2004.5.16
    LPFHw_I_II   HwGetNoModuleChBusRec; //added by xxh for 10f, 2004.5.16

    // 01.09.2002
    LPFHw_B_II   HwGetHSRF;
    LPFHw_I_II   HwChkRecord;
    LPFHw_I_IIpC  HwSetDTMFStopRecCharSet;
    LPFHw_I_IIpC  HwGetDTMFStopRecCharSet;
    // 01.09.2002

    LPFHw_V_IIII  HwLinkPlayToBus;//added by xxh for 混合放音, 2003.6.24
    LPFHw_V_IIII  HwLinkToBus;
    LPFHw_V_II   HwLinkBusToG729;
    LPFHw_V_IIII  HwSetLinkToBus; //added by xxh for support shv, 2006.8.30
    LPFHw_V_IIII  HwUnLinkToBus;
    LPFHw_B_IIII  HwLinkFromBus;
    LPFHw_B_IIII  HwUnLinkFromBus;
    LPFHw_B_IIIII  HwSetLinkFromBusVolume;
    LPFHw_I_II   HwLinkResDsp; //added by yxh for 16E1 Init, 2004.05.31

    LPFHw_dW_I   HwGetAccreditId;

    LPFHw_I_II   HwGetIsHangupDtrmVoltage;
    LPFHw_B_II   HwGetIgnoreLineVoltageFlag;
    LPFHw_V_III   HwSetMicGain;
    LPFHw_I_II   HwGetMicGain;

    LPFHw_V_III   HwSetPowerAmpVlm;
    LPFHw_B_II   HwGetPolarRvrs;

    LPFHw_W_I   HwGetPcmNumber;   //PCM
    LPFHw_dW_II   HwGetPcmRcvrMode;  //PCM
    LPFHw_I_II   HwGetPcmSSxMode;  //PCM
    LPFHw_I_II   HwGetPcmTS16UseMode; //PCM
    LPFHw_I_II   HwGetPcmChCallType;  //PCM
    LPFHw_V_IIpdWpdW HwGetPcmAutoCallConfig; //PCM
    LPFHw_I_IuCuC  HwPcmTsToBCh;
    LPFHw_I_II   HwGetPcmMaxCh;  //PCM


    // appended by xxb ,07.04,2001 +++++++
    LPFHw_I_IIIpC  HwReadRxBuf;
    LPFHw_I_II   HwGetRxBufLen;
    LPFHw_V_II   HwClearRxBuf;

    LPFHw_I_IIIpC  HwWriteTxBuf;
    LPFHw_I_IIpC  HwWriteTxBuf_S;
    LPFHw_I_IIC   HwWriteTxBuf_C;
    LPFHw_I_II   HwGetTxBufRemain;
    LPFHw_I_II   HwGetTxBufLen;
    LPFHw_V_II   HwClearTxBuf;

    LPFHw_I_II   HwEnableCh;
    LPFHw_I_II   HwDisableCh;
    LPFHw_I_II   HwResetCh;
    LPFHw_I_II   HwCheckResetCh;

    LPFHw_I_IIpY  HwGetLSR;
    LPFHw_I_IIpY  HwGetMSR;
    LPFHw_I_II   HwGetRTS;
    LPFHw_I_II   HwGetCTS;
    LPFHw_I_II   HwGetOH;
    LPFHw_I_II   HwDetectCarry;
// appended by xxb ,07.04,2001 ------
	LPFHw_I_IIIIpC  HwTryReadRxBuf;	//added by netwolf for 防止数据读取过头,2010.11.17
    LPFHw_dW_I   HwGetSlotNum;
    LPFHw_dW_I   HwCont812Resistor;

// LPFHw_I_IIpC  HwGetDT;

    LPFHw_V_pWpWpWpW  HwGetDllVersion; //add by wangjiang for version check 2002.5.8

    LPFHw_dW_I   HwGetSerialNo; //add by wangjiang 2002.5.23

    LPFHw_I_IIIpL  HwGetFlag; //add by wangjiang 2002.6.12

    //masked by xxh for setcontact in conf, 2008.1.31
    //LPFHw_B_IIII  HwSetFlag; //added by xxh for SetListenVlmInConf, 2005.11.16
    //added by xxh for setcontact in conf, 2008.1.31
    LPFHw_B_IIIII  HwSetFlag; //added by xxh for SetListenVlmInConf, 2005.11.16

    LPFHw_I_IIUC  HwSetPolarState; //add by wangjiang 2002.8.14

    LPFHw_V_III   HwSetPlayDest; //add mjb for op-playdest 2002.08.29

    LPFHw_V_IdW   HwSetSerialNo; //add by wangjiang for CPCI 2002.10.11

    LPFHw_V_III   HwSetRecBack;//added by mjb for 放音上总线的数据是否录回来 2003.01.14

    // Appended by xxb,2002.10.24 ++++
    // Hw support function for MP3 record.
    /*
    void WINAPI HwStartMp3Record(int nBId,int nBCh,int nPubTs, LPBYTE pBuf, DWORD dwSize, DWORD dwStartOffset, int nCodec);
    void WINAPI HwStopMp3Record(int nBId, int nPubTs);
    DWORD WINAPI HwGetMp3RecOffset(int nBId, int nPubTs);
    DWORD WINAPI HwGetMp3RecordedLen(int nBId, int nPubTs);
    */
    LPFHw_V_IIIpYdWdWI HwStartMp3Record;
    LPFHw_V_II   HwStopMp3Record;
    LPFHw_dW_II   HwGetMp3RecOffset;
    LPFHw_dW_II   HwGetMp3RecordedLen;
    LPFHw_V_III   HwSetMp3RecVolume;
    LPFHw_I_II   HwChkMp3Record;

    LPFHw_V_IIB   HwSetMp3RecAGC;
    LPFHw_B_II   HwGetMp3RecAGCSwitch;
    LPFHw_B_uCIWWpuCpCS HwSendMsgToSys;
    LPFHw_V_IIpfn  HwRegisterFun;
    // Appended by xxb,2002.10.24 ----

    //LPFHw_V_IIpDW  HwGetBargeInEnergy;//Added by xxb for 模拟电话线被叫摘机检测新算法,2003.2.26

    LPFHw_W_II   HwGetUserHookFilterTime; //add by wangjiang for 增加坐席摘机设置 2003.3.3

    LPFHw_V_IIW   HwSetDelayFilterSize; //add by ouyang for adjustfilter,2003.3.19
    LPFHw_W_II   HwGetDelayFilterSize; //add by ouyang for adjustfilter,2003.3.19
    LPFHw_I_II   HwGetUserIsRcvDtmfOnIdle;
    LPFHw_V_IIpWpW  HwGetTxDtmfPara;

    LPFHw_B_IpUpU  HwGetDeviceLocation; //add by wangjiang for cPCI 2003.4.23
    LPFHw_V_II   HwReInit812;   //add by wangjiang for cPCI 2003.4.23

    LPFHw_W_II   HwGetDisablePolarReverseFlag; //add by ouyang for 增加判断远端挂机检测条件设置 2003.7.15

    LPFHw_I_II   HwGetSpeakVolume; //add by wangjiang for 10楼设置总线连接音量 2003.7.23

    LPFHw_B_I           HwGetSpyFlag;           //added by ouyang for spy,2003.6.18

    LPFHw_B_IPDW  HwGetToneAnalyzeAtRcvFskInfo; //added by yxh for 深圳海力邦, 2004.11.15

    //LPFLTM_I_IIII  LTM_Join; //masked by xxb, for 会议放背景音成员可听可不听,2004.12.08
    LPFLTM_I_IIWII  LTM_Join; //added  by xxb, for 会议放背景音成员可听可不听,2004.12.08
    LPFLTM_I_IIII  LTM_Exit;
    LPFLTM_I_IIIIpVpVBB LTM_Connect;
    LPFLTM_V_IIII  LTM_CheckOut;

    LPFHw_I_II   HwGetIsRcvDtmfOnIdle;
    LPFHw_I_II   HwGetIsDetectBIOnIdle;
    //+++START+++ added by yxh for 2B+D, 2004.12.14
    LPFHw_W_I   HwGetPBXType;
	LPFHw_W_II	 HwGetChannelSet;	//added by wangfeng for sc-3566, 2009.09.18	
    LPFHw_V_IIIII  HwSetDTRCMixerVolume;
    LPFHw_V_IIIPIPI  HwGetDTRCMixerVolume;
    //+++ END +++ added by yxh for 2B+D, 2004.12.14
    LPFHw_W_II   HwGetPhoneType; //added by yxh for Siemens AC, 2005.07.15

    LPFHw_I_III   HwSetFskEchoCancDelay; //added by xxh for FskEchoCancelDelay, 2005.1.10
    LPFHw_I_II   HwGetFskEchoCancDelay; //added by xxh for FskEchoCancelDelay, 2005.1.10

    LPFHw_I_II   HwGetPcmSs7SignalingTS;  //PCM
	LPFHw_I_II   HwGetPcmSs7MyCtrl;  //PCM
    LPFHw_I_II   HwGetPcmSs7CircuitMap;  //PCM

    LPFHw_B_IUpVI  HwRdWtEeprom; //added by yxh for 051121-new-北京慧点-使用9052、9030芯片的卡增加读写EEPROM中固定8字节接口, 2005.12.06


    //+++start+++ added by cxq for gsm, 2007.01.12
    LPFHw_V_IIIpYdWdWI HwStartGsmRecord;
    LPFHw_V_II   HwStopGsmRecord;
    LPFHw_V_III   HwSetGsmRecVolume;
    //+++ end +++ added by cxq for gsm, 2007.01.12

    LPFHw_I_I   HwGetCardType;  //added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
    //+++START+++ added by helei, merged by jyp for voip-group,2006.10.13
    LPFHw_B_IIIPDW   HwStartTxIPDataToRtp;
    LPFHw_B_II   HwCloseIPChan;
    LPFHw_V_BpV   HwRegTxIPDataToRtp;
    LPFHw_V_BpV   HwRegRxIPDataFromRtp;
    LPFHw_B_IIIPDW   HwStartRxIPDataFromRtp;
    LPFHw_B_IIC   HwOnRcvOutBandDtmf;
    LPFHw_V_BpV   HwRegCloseIPChanAck;
    //+++ END +++ added by helei, merged by jyp for voip-group,2006.10.13

    LPFHw_B_I   HwGetWhetherAllowingStateMachineTimeoutInSpyISDN;

    //void WINAPI HwSetRecListen(int nBId, int nBCh, void *pvoid)
    LPFHw_V_IIpV   HwSetRecListen;
	LPFHw_I_IpVI		HwShnMsgTx;
	LPFHw_I_IpVIpI		HwShnMsgRx;
	LPFHw_dW_I			HwShnQueryFreeBytes;

	LPFHw_B_IIp4345		HwChange2DMA;	//added by netwolf for sc-4345


	LPFHw_B_II			HwGetIsAnalogToRec;
	LPFHw_B_IUC			HwDeviceIOCmd;
	LPFHw_B_IPW			HwDeviceIOCmd2;
	LPFHw_B_II          HwDeviceIOSDHLoopBack;
	LPFHwSetRecReadOffset	HwSetRecReadOffset;

	LPFHw_B_IPUSBS      HwUSBKeySerial; //add by cyq for iprr and ipra
	//+++start+++ added by netwolf for v.34,2010.05.20
	LPFHw_II_FaxVox		HwSetChType;
	LPFHw_III_FaxVox	HwSetChState;
	//+++ end +++ added by netwolf for v.34,2010.05.20
	LPFHw_III_FaxVox	HwSetChV8Speed;

	LPFHw_III_IsOctExist HwIsOctExist;
	LPFHw_III_ConnectOctTerms HwConnectOctTerms;
	LPFHw_III_DisconnectTerms HwDisconnectTerms;

	LPFHw_III_InitOctBoard HwInitOctBoard;
	LPFHw_III_CloseOctBoard HwCloseOctBoard; 
	LPFHw_III_ActiveRtpSession HwActiveRtpSession; 
	LPFHw_III_StartCapture HwStartCapture;
	LPFHw_III_StopCapture HwStopCapture; 
	LPFHw_I_GetHardwareMessage HwGetHardwareMessage;
	LPFHW_III_SetOctSyslogLevel HwSetOctSyslogLevel;
	LPFHw_I_AddMemToList HwAddMemToList;
	LPFHw_I_StartPlayList HwStartPlayList;
	LPFHw_I_FreeIndexData HwFreeIndexData;
	LPFHw_I_ModifyT38Attribute HwModifyT38Attribute;
	LPFHw_II_DeActiveRtpSession HwDeActiveRtpSession;
	LPFHw_III_InitOctBoard HwResetOctBoard;
	LPFHw_III_StartRecorder HwStartRecorder;
	LPFHw_III_StopRecorder HwStopRecorder;
	LPFHw_I_SetLoopBack HwSetLoopBack;
	LPFHw_I_ChangeFaxMode HwChangeFaxMode;
	LPFHw_B_IIDWDWB HwSetHookVT;
	LPFHw_B_IIW HwSetLineFeed;
	LPFHw_B_V HwReloadCfg;
	LPFHw_I_IIICpC HwStartSendRFC2833;
	LPFHw_I_II	HwStopSendRFC2833;	
	LPFHw_RawMessage HwRawMessage;
#ifdef S905X_LINUX
	LPFHw_V_IIC  HwSend2833DT;
	LPFHw_I_II   HwCheckRTPTimeOut;
	LPFHw_I_I    HwSetRTPTimeout;
	LPFHw_I_II   HwResetRTPTime;
	LPFHw_I_I    HwSetDSCP;
	LPFHw_V_IIUCUC HwSetEncrypt;
	LPFHw_SRTPMessage HwSetSRTP;
	LPFHw_I_SetPTT HwSetPTT;
#endif
}HW_DLL, *PHW_DLL;


HWDLL_CPP HW_DLL HwDll[MAX_BOARD];


HWDLL_CPP BOOL LoadHwDll(int totboard, LPSTR* ppfn, LPSTR errmsg);
HWDLL_CPP void FreeHwDll(int totboard);
HWDLL_CPP BOOL GetHwProcAddr(int totboard, LPSTR errmsg);


//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@ INITIALIZATION OPERATION  @@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

HWDLL_CPP BOOL HwGetDeviceLocation(int nBId, UCHAR * pucBus, UCHAR * pucDevice); //add by wangjiang for cPCI 2003.4.23
HWDLL_CPP void HwReInit812(int nBId, BOOL bOpenClock); //add by wangjiang for cPCI 2003.4.23

HWDLL_CPP BOOL HwInitBoard(int nBId, int nSysIntTime, int nIntNo, BOOL bOpenClock, LPSTR szCfgFile);
HWDLL_CPP void HwCloseBoard(int nBId);
HWDLL_CPP int HwIsr(int nBId);
HWDLL_CPP void HwOnRecRawData(int nBId, LPVOID p);	//added by wangfeng for DST-24B Release, 2009.06.09
HWDLL_CPP void HwOnRecBitFlow(int nBId, LPVOID p);	//added by wangfeng for DST-24B Release, 2009.06.09
HWDLL_CPP void HwSuspendClock(int nBId, BOOL bSuspend);
HWDLL_CPP int HwGetMaxCh(int nBId);
HWDLL_CPP void HwGetErrMsg(int nBId, LPSTR errmsg);
HWDLL_CPP int HwGetBoardType(int nBId);
HWDLL_CPP int HwGetChType(int nBId, int nBCh);
HWDLL_CPP int HwGetCodecType(int nBId, int nBCh);
HWDLL_CPP BOOL HwQueryOp(int nBId, int nBCh, int nQueryType);
HWDLL_CPP int HwGetBoardState(int nBId);  // appended by xxb 07.16.2001
HWDLL_CPP DWORD HwGetSerialNo(int nBId);   //add by wangjiang 2002.5.23
HWDLL_CPP void HwSetSerialNo(int nBId, DWORD dwSerialNo); //add by wangjiang for CPCI 2002.10.11
HWDLL_CPP WORD HwGetUserHookFilterTime(int nBId, int nBCh); //add by wangjiang for 增加坐席摘机设置 2003.3.3

HWDLL_CPP WORD HwGetDisablePolarReverseFlag(int nBId, int nBCh);  //add by ouyang for 增加判断远端挂机检测条件设置 2003.7.15

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@   RxDTMF OPERATION   @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
HWDLL_CPP BOOL HWRcvDtmfOff(int nBId, int nBCh, char *pcDtmf);
HWDLL_CPP BOOL HWRcvDtmfOn(int nBId, int nBCh, char *pcDtmf);
//HWDLL_CPP int HwGetDT(int nBId,int nBCh, char *pcDtmf );

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@ TXDTMF OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
HWDLL_CPP void HwSendFlash(int nBId, int nBCh, WORD wTxFlashTime);
HWDLL_CPP void HwGetTxDtmfPara(int nBId, int nBCh, PWORD pwOnTime, PWORD pwOffTime);
HWDLL_CPP BOOL HwChkTxFlash(int nBId, int nBCh);


//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@ TONE ANALYZE OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
HWDLL_CPP WORD HwGetPeakBW(int nBId, int nBCh);
HWDLL_CPP void HwSetIsToneFlag(int nBId, int nBCh, BOOL bIsTone);

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@ RING DETECT OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
HWDLL_CPP void HwStartRingDetect(int nBId, int nBCh);
HWDLL_CPP void HwCloseRingDetect(int nBId, int nBCh);
HWDLL_CPP BOOL HwGetRingFlag(int nBId, int nBCh);
HWDLL_CPP void HwInitCallerIdAnalizer(int nBId, int nBCh);
HWDLL_CPP void HwStartCallerIdReceiver(int nBId, int nBCh);
HWDLL_CPP void HwCloseCallerIdReceiver(int nBId, int nBCh);
HWDLL_CPP int  HwGetCallerIdStyle(int nBId, int nBCh);

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@ CALL OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
HWDLL_CPP void HwPickup(int nBId, int nBCh);
HWDLL_CPP void HwHangup(int nBId, int nBCh);

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@ BARGEIN OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
WORD HwGetBargeInSens(int nBId, int nBCh);
WORD HwGetIsBargeInDtrmTime(int nBId, int nBCh);
/*
//Added by xxb for 模拟电话线被叫摘机检测新算法,2003.2.26
void HwGetBargeInEnergy(int nBId,int nBCh,LPDWORD lpdwEng);
*/

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@ PLAY OPERATION @@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//add mjb for op-playdest 2002.08.29]
HWDLL_CPP void HwSetPlayDest(int nBId, int nBCh, int nSelDest);

//added by mjb for 放音上总线的数据是否录回来 2003.01.14
HWDLL_CPP void HwSetRecBack(int nBId, int nBCh, int nRecBack);

HWDLL_CPP int HwGetDfltPlayCodec(int nBId, int nBCh);
HWDLL_CPP void HwSetPlayVolume(int nBId, int nBCh, int nVolume);
HWDLL_CPP void HwSetDSPF(int nBId, int nBCh, BOOL bDspf);
HWDLL_CPP BOOL HwGetDSPF(int nBId, int nBCh);
HWDLL_CPP void HwSetBISPF(int nBId, int nBCh, BOOL bBispf);
HWDLL_CPP BOOL HwGetBISPF(int nBId, int nBCh);
HWDLL_CPP void HwStartPlay(int nBId, int nBCh, LPBYTE pBuf, DWORD dwBufSize, DWORD dwStartOffset, int nFormat);
HWDLL_CPP void HwStopPlay(int nBId, int nBCh);
HWDLL_CPP DWORD HwGetPlayedLen(int nBId, int nBCh);
HWDLL_CPP DWORD HwGetPlayOffset(int nBId, int nBCh);
HWDLL_CPP void HwSetStopPlayOffset(int nBId, int nBCh, DWORD dwStopPlayOffset);
HWDLL_CPP int HwChkPlay(int nBId, int nBCh);
//appended by xxb for 恒生,01.09,2001 +++++
HWDLL_CPP int HwSetDTMFStopPlayCharSet(int nBId, int nBCh, LPCSTR lpstrDtmfCharSet);
HWDLL_CPP int HwGetDTMFStopPlayCharSet(int nBId, int nBCh, LPSTR lpstrDtmfCharSet);
HWDLL_CPP BOOL HwGetHSPF(int nBId, int nBCh);
//appended by xxb for 恒生,01.09,2001 -----

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@ RECORD OPERATION @@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
HWDLL_CPP int HwGetDfltRecCodec(int nBId, int nBCh);
HWDLL_CPP void HwSetRecVolume(int nBId, int nBCh, int nVolume);
HWDLL_CPP void HwStartRecord(int nBId, int nBCh, LPBYTE pBuf, DWORD dwSize, DWORD dwStartOffset, int nCodec);
HWDLL_CPP void HwStopRecord(int nBId, int nBCh);
HWDLL_CPP DWORD HwGetRecOffset(int nBId, int nBCh);
HWDLL_CPP DWORD HwGetRecordedLen(int nBId, int nBCh);
HWDLL_CPP BOOL HwSetRecReadOffset(int nBId, int nBCh ,PDWORD pdwRecReadOffset);

HWDLL_CPP void HwIPRRecData(int nBId, PFIFOMSGITEM pItem);	//added by wangfeng for synIPR, 2011.06.29
HWDLL_CPP void HwIPRGetRecVlm(int nBId, int nBCh, int* pnRecPriVlm, int* pnRecSecVlm);	//added by wangfeng for synIPR, 2011.06.29
HWDLL_CPP int HwIPRGetMixerType(int nBId, int nBCh);	//added by wangfeng for synIPR, 2011.06.29
HWDLL_CPP BOOL HwIPRGetInBandDTMFChk(int nBId, int nBCh);	//added by wangfeng for synIPR, 2011.06.29
HWDLL_CPP WORD HwGetAuthChNum(int nBId);	//added by netwolf for SynIPR USBKey,2011.07.20

//HWDLL_CPP void HwSetRecAGC(int nBId, int nBCh, BOOL bEnable);		//masked by wangfeng for sc-4650, 2010.04.30
HWDLL_CPP void HwSetRecAGC(int nBId, int nBCh, int nAGCSwitch);		//added by wangfeng for sc-4650, 2010.04.30
HWDLL_CPP BOOL HwGetRecAGCSwitch(int nBId, int nBCh);

HWDLL_CPP void HwSetRecMixer(int nBId, int nBCh, BOOL bRecMixer, int nVolume);

//+++start+++ masked by jyp for 使G729a和其他格式操作一样 SC-1647
//HWDLL_CPP void HwSetG729RecMixer(int nBId, int nBCh, BOOL bRecMixer, int nVolume); //added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
//+++ end +++ masked by jyp for 使G729a和其他格式操作一样 SC-1647

HWDLL_CPP BOOL HwGetRecMixer(int nBId, int nBCh, int* pnVolume);
//appended by xxb for 恒生,01.09,2002 +++++
HWDLL_CPP BOOL HwGetHSRF(int nBId, int nBCh);
HWDLL_CPP int HwChkRecord(int nBId, int nBCh);
HWDLL_CPP int HwSetDTMFStopRecCharSet(int nBId, int nBCh, LPCSTR lpstrDtmfCharSet);
HWDLL_CPP int HwGetDTMFStopRecCharSet(int nBId, int nBCh, LPSTR lpstrDtmfCharSet);
//appended by xxb for 恒生,01.09,2002 -----

HWDLL_CPP void HwSetNoModuleChBusRec(int nBId, int nBCh, int bBusRec); //added by xxh for 10f, 2004.5.16
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@ ADAPTIVE FILTER OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
HWDLL_CPP void HwSwitchAdaptiveFilter(int nBId, int nBCh, BOOL bRun);
HWDLL_CPP void HwSwitchAdaptiveFilterStudy(int nBId, int nBCh, BOOL bRun);
HWDLL_CPP BOOL HwGetAdaptiveFilter(int nBId, int nBCh);
HWDLL_CPP BOOL HwGetAdaptiveFilterStudy(int nBId, int nBCh);
HWDLL_CPP void HwSaveEchoKillerPara(int nBId, int nBCh);
HWDLL_CPP DWORD HwGetEchoKillerRatio(int nBId, int nBCh);

HWDLL_CPP void HwSetDelayFilterSize(int nBId, int nBCh, WORD wSize);//added by ouyang for adjustfilter,2003.3.19
HWDLL_CPP WORD HwGetDelayFilterSize(int nBId, int nBCh);           //added by ouyang for adjustfilter,2003.3.19

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@ ACCREDIT_ID OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
HWDLL_CPP DWORD HwGetAccreditId(int nBId);

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@ RECORD MODULE OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
HWDLL_CPP void HwSetPowerAmpVlm(int nBId, int nBCh, int nVolume);


//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@ POLAR REVERSE OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
HWDLL_CPP BOOL HwGetPolarRvrs(int nBId, int nBCh);
HWDLL_CPP int  HwSetPolarState(int nBId, int nBCh, UCHAR ucState); //ADD by wangjiang 2002.8.14

// appended by xxb 07.16.2001 +++++++
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@ MODEM OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
HWDLL_CPP BOOL HwQueryOpModem(int nBId, int nBCh);
HWDLL_CPP int HwEnableCh(int nBId, int nBCh);
HWDLL_CPP int HwDisableCh(int nBId, int nBCh);
HWDLL_CPP int HwResetCh(int nBId, int nBCh);
HWDLL_CPP int HwCheckResetCh(int nBId, int nBCh);
HWDLL_CPP int HwGetLSR(int nBId, int nBCh, unsigned char *retu);
HWDLL_CPP int HwGetMSR(int nBId, int nBCh, unsigned char *retu);
HWDLL_CPP int HwGetRTS(int nBId, int nBCh);
HWDLL_CPP int HwGetCTS(int nBId, int nBCh);
HWDLL_CPP int HwGetOH(int nBId, int nBCh);
HWDLL_CPP int HwDetectCarry(int nBId, int nBCh);

// soft-fax 2002.07.03
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@ SOFTFAX OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
HWDLL_CPP BOOL HwQueryOpSoftFax(int nBId, int nBCh);
HWDLL_CPP int  HwGetRTS(int nBId, int nBCh);
HWDLL_CPP int  HwDetectCarry(int nBId, int nBCh); //dll implement

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@ SERIAL PORT IO OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
HWDLL_CPP BOOL HwQueryOpSerialIo(int nBId, int nBCh);
HWDLL_CPP int  HwReadRxBuf(int nBId, int nBCh, int nLen, char *lpcRxBuf);
//+++start+++ added by netwolf for 防止读取数据过头，2010.11.17
HWDLL_CPP int  HwTryReadRxBuf(int nBId, int nBCh, int nLen, char *lpcRxBuf);
//+++ end +++ added by netwolf for 防止读取数据过头，2010.11.17
HWDLL_CPP int  HwGetRxBufLen(int nBId, int nBCh);
HWDLL_CPP void HwClearRxBuf(int nBId, int nBCh);

HWDLL_CPP int  HwWriteTxBuf(int nBId, int nBCh, int nLen, char * lpcTxBuf);
HWDLL_CPP int  HwWriteTxBuf_S(int nBId, int nBCh, char *s);
HWDLL_CPP int  HwWriteTxBuf_C(int nBId, int nBCh, char buf);
HWDLL_CPP int  HwGetTxBufRemain(int nBId, int nBCh);
HWDLL_CPP int  HwGetTxBufLen(int nBId, int nBCh);
HWDLL_CPP void HwClearTxBuf(int nBId, int nBCh);
// appended by xxb 07.16.2001 ------

//+++start+++ added by xxh for FskEchoCancelDelay, 2005.1.10
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@ Set or Get Hw Flags  @@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
HWDLL_CPP int HwSetFskEchoCancDelay(int nBId, int nBCh, int nFlag);
HWDLL_CPP int HwGetFskEchoCancDelay(int nBID, int nBCh);
//+++end+++  added by xxh for FskEchoCancelDelay, 2005.1.10

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@ DTRC OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//+++START+++ added by yxh for 2B+D, 2004.12.22
HWDLL_CPP WORD HwGetPBXType(int nBId);
//+++START+++ modified by ys for 30c/60c/30b-fj, 2007.05.30
HWDLL_CPP int HwGetCardType(int nBId);
//+++ END +++ modified by ys for 30c/60c/30b-fj, 2007.05.30
HWDLL_CPP BOOL HwQueryOpDTRC(int nBId, int nBCh);
HWDLL_CPP void HwSetDTRCMixerVolume(int nBId, int nBCh, int nGroup, int nVolume1, int nVolume2);
HWDLL_CPP void HwGetDTRCMixerVolume(int nBId, int nBCh, int nGroup, int* pnVolume1, int* pnVolume2);
//+++ END +++ added by yxh for 2B+D, 2004.12.22
HWDLL_CPP WORD HwGetPhoneType(int nBId, int nBCh); //added by yxh for Siemens AC, 2005.07.15
HWDLL_CPP WORD HwGetChannelSet(int nBId, int nBCh);	//added by wangfeng for sc-3566, 2009.09.18
HWDLL_CPP void HwRecRawData(int nBId, int nBCh);		//added by wangfeng for DST-24B Release, 2009.06.09
HWDLL_CPP void HwStopRecRawData(int nBId, int nBCh);	//added by wangfeng for DST-24B Release, 2009.06.09
HWDLL_CPP void HwSetRecRawCtrl0(int nBId, int nBCh, WORD wCtrlData);	//added by wangfeng for DST-24B Release, 2009.06.09
HWDLL_CPP void HwSetRecRawCtrl1(int nBId, int nBCh, WORD wCtrlData);	//added by wangfeng for DST-24B Release, 2009.06.09
HWDLL_CPP void HwStartRecBitFlow(int nBId, int nBCh);	//added by wangfeng for DST-24B Release, 2009.06.09
HWDLL_CPP void HwStopRecBitFlow(int nBId, int nBCh);	//added by wangfeng for DST-24B Release, 2009.06.09
HWDLL_CPP void HwSetVoxChSelect(int, int, WORD);	//added by wangfeng for os-414, 2011.09.01
//add by wangjiang 2002.6.12
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@ Set or Get Hw Flags  @@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
HWDLL_CPP int HwGetFlag(int nBId, int nBCh, int nType, LONG* plValue);
//masked by xxh for setcontact in conf, 2008.1.31
//HWDLL_CPP BOOL HwSetFlag(int nBId, int nBCh, int nType, int nValue); //added by xxh for SetListenVlmInConf, 2005.11.16
//added by xxh for setcontact in conf, 2008.1.31
HWDLL_CPP BOOL HwSetFlag(int nBId, int nBCh, int nType, int nValue, int nData);
//+++START+++ added by yxh for 051121-new-北京慧点-使用9052、9030芯片的卡增加读写EEPROM中固定8字节接口, 2005.12.06
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@   Board Eeprom OPERATION   @@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
HWDLL_CPP BOOL HwRdWtEeprom(int nBId, UCHAR ucRdWtFlag, PVOID pV, int nLen);
//+++ END +++ added by yxh for 051121-new-北京慧点-使用9052、9030芯片的卡增加读写EEPROM中固定8字节接口, 2005.12.06

//Added by xxb,2002.12.17
#ifdef TcNo7_EXPORTS
#define HwSendMsgToSys(x,y,z,a,b,c) (0)
#else
HWDLL_CPP BOOL HwSendMsgToSys(UCHAR ucCmd, int nBId, int nBCh, WORD wLen, PUCHAR pucData, CRITICAL_SECTION* pCS);
#endif
HWDLL_CPP void HwRegisterFun(int nBId, int nIndex, PFNONSYSTODLLMSG pfn);
HWDLL_CPP void HwSetChPickupState(int nBId, int nBCh, BOOL bPickup);
HWDLL_CPP void HwSetIgnoreLineVoltage(int nBId, int nBCh, BOOL bEnable);  // added by cqb for 031124 : 传是否忽略电压检测到SYS层 , 2003.11.24

//masked  by xxb, for 会议放背景音成员可听可不听,2004.12.08
//HWDLL_CPP int LTM_Join(int nGrpId, int nMaxSpeaking,int nBId, int nBCh);
//added  by xxb, for 会议放背景音成员可听可不听,2004.12.08
HWDLL_CPP int LTM_Join(int nGrpId, int nMaxSpeaking, WORD wJoinMode, int nBId, int nBCh);
HWDLL_CPP int LTM_Exit(int nGrpId, int nMaxSpeaking, int nBId, int nBCh);

//动态通道发言结束后，取消默认发言的能力
//HWDLL_CPP int LTM_Connect(int nBId, int nLTM, int nGrpId, int nSpeaks, PLTM_LINKINFO pLI, PLTM_LINKINFO pLIResult);
HWDLL_CPP int LTM_Connect(int nBId, int nLTM, int nGrpId, int nSpeaks, PLTM_LINKINFO pLI, PLTM_LINKINFO pLIResult, BOOL bAllChQuiet, BOOL WhetherHavePowerWhenQuiet);
HWDLL_CPP void LTM_CheckOut(int nBId, int nLTM, int nGrpId, int nBus);
// appended by zgy 3.6.2002

HWDLL_CPP int HwSetLine0OutTo(BOOL bEnable); // added by mengjin for USB卡Line0输出, 2006.03.13
HWDLL_CPP int HwGetCardType(int nBId);   //added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
//+++START+++ added by helei, merged by jyp for voip-group,2006.12.25
HWDLL_CPP int HwStartTxIPDataToRtp(int nBId, int BCh, int nCodec, PDWORD pdwUser);
HWDLL_CPP BOOL HwCloseIPChan(int nBId, int nBCh);
HWDLL_CPP void HwRegTxIPDataToRtp(BOOL bH323, LPVOID lpTxIPDataToRtp);
HWDLL_CPP void HwRegRxIPDataFromRtp(BOOL bH323, LPVOID lpRxIPDataFromRtp);
HWDLL_CPP BOOL HwStartRxIPDataFromRtp(int nBId, int nBCh, int nCodec, PDWORD pdwRxUser);
HWDLL_CPP BOOL HwOnRcvOutBandDtmf(int nBId, int nBCh, CHAR cDtmf);
HWDLL_CPP void HwRegCloseIPChanAck(BOOL bH323, LPVOID lpCloseIPChanAck);
//+++ END +++ added by helei, merged by jyp for voip-group,2006.12.25
//added by cxq for SHT-16C-CT/PCI/EC, 2007.07.25
HWDLL_CPP void HwSetAdjustCtl(int nBId, int nBCh, BOOL bEnable);

#ifdef OS_UNIX
HWDLL_CPP void HwDelayIntTime(int nBId);
#endif

HWDLL_CPP int HwShnMsgRx(int BoardId, void * RawBuffer, int RawBufferLength, int * DataRecievedLength);
HWDLL_CPP int HwShnMsgTx(int BoardId, void * RawData, int RawDataLength);
HWDLL_CPP DWORD HwShnQueryFreeBytes(int BoardId);
HWDLL_CPP void HwChange2DMA(int BoardId);	//added by netwolf for sc-4345

HWDLL_CPP BOOL HwDeviceIOCmd(int nBId,UCHAR ucParam);
HWDLL_CPP BOOL HwDeviceIOCmd2(int nBId, PWORD cmdBuffer);
HWDLL_CPP BOOL HwDeviceIOSDHLoopBack(int nBId, int nMode);
//+++start+++ add by cyq for sgw 2013.4.24
HWDLL_CPP BOOL HwInitOctBoard(char* strConfigFile);
HWDLL_CPP BOOL HwResetOctBoard(int nBId,char* strConfigFile);
HWDLL_CPP BOOL HwCloseOctBoard();
//+++ end +++ add by cyq for sgw 2013.4.24
#endif


//+++start+++ added by netwolf for v.34,2010.05.20
HWDLL_CPP void HwSetChType(int nBId, int nBCh, WORD wChType);
HWDLL_CPP void HwSetChState(int nBId, int nBCh, WORD wChState);
//+++ end +++ added by netwolf for v.34,2010.05.20
HWDLL_CPP void HwSetChV8Speed(int nBId, int nBCh, WORD nSpeed);
HWDLL_CPP DWORD HwUSBKeySerial(int nBId,int nIndex); //add by cyq for iprr and ipra
HWDLL_CPP BOOL HwGetAuthExpired(int nBId);	//added by wang for vp-42, 2012.01.10
int HwConnectOctTerms(int nCh1,int nCh2);
int HwDisconnectTerms(int ch1,int ch2);
HWDLL_CPP BOOL HwReloadCfg();
#if defined(S905X_LINUX)
HWDLL_CPP int HwActiveRtpSession(int nBId, int nBCh, int nPayload, int nRtpPayload, int nPtime, int nDynTvNumber, int nSendDTMFType, int nFaxMode, PCHAR pIP, int nPort);
HWDLL_CPP void HwModifyT38Attribute(int nBCh, PS905X_T38_ATTR pT38Attr);
#else
int HwActiveRtpSession(int nBId, int octid, int nBCh, int nPayload, int nRtpPayload, int nPtime, int nAmrAlign, int nSendDTMFType, int nFaxMode);
#endif
HWDLL_CPP void HwChangeFaxMode(int nBId, int nBCh, PS905X_FAX_ATTR pFaxAttr);

int HwDeActiveRtpSession(int nBId,int nBCh);
int HwStartCapture(int nBId, int nCh,int nTimeOut);
int HwStopCapture(int nBId, int nCh);
HWDLL_CPP void HwGetHardwareMessage(unsigned short *message);
HWDLL_CPP void HwAddMemToList(unsigned char *buf, unsigned int len, int format, int index);
HWDLL_CPP void HwStartPlayList(int nBId, int nBCh, unsigned short wListLen, unsigned short *pwList, int nFormat);
HWDLL_CPP void HwFreeIndexData(int index);
void HwSetOctSyslogLevel(int nLevel);
HWDLL_CPP void HwAddMemToList(unsigned char *buf, unsigned int len, int format, int index);
HWDLL_CPP void HwStartPlayList(int nBId, int nBCh, unsigned short wListLen, unsigned short *pwList, int nFormat);
HWDLL_CPP void HwFreeIndexData(int index);
HWDLL_CPP BOOL HwSetHookVT(int nBId, int nBCh, DWORD dwMinTime, DWORD dwMaxTime, BOOL bFlash);
HWDLL_CPP BOOL HwSetLineFeed(int nBId, int nBCh, WORD wLineFeed);
HWDLL_CPP void HwStartDetectVoice(int nBId, int nBCh, UCHAR ucFlag);
int HwStartRecorder(int nBId, int nCh);
int HwStopRecorder(int nBId, int nCh);
int HwSetLoopBack(int nBId,int nPcmNo,int dwMode);
int HwSetPTT(int nBId, int nCh, int operation);
int HwRawMessage(int nBId, WORD wPara, UCHAR uCommand, WORD wDataLen, void* pData);
#ifdef S905X_LINUX
HWDLL_CPP void HwSend2833DT(int nBId, int nBCh, char ndt);
HWDLL_CPP int HwCheckRTPTimeOut(int nBid,int nBCh);
HWDLL_CPP int HwSetRTPTimeout(int nTimeout);
HWDLL_CPP int HwResetRTPTime(int nBid,int nBCh);
HWDLL_CPP int HwSetDSCP(int nDSCP);
HWDLL_CPP void HwSetEncrypt(int nBId,int nBCh, UCHAR enc_flag, UCHAR enc11_value);
HWDLL_CPP void HwSetSRTP(int nBId, int nBCh, int suite, char *key_send, int key_send_len,
unsigned int ssrc_send, char *key_recv, int key_recv_len, int srtp_flag);
#endif

/*
 * Copyright @2003,杭州三汇信息工程有限公司语音开发部
 * All rights reserved.
 *
 * 文件名称：Spy.h
 * 摘    要：ISDN、SS7和SS1信令监控。
 *
 * 当前版本：4.0
 * 作    者：欧阳添倍
 * 完成日期：2003年07月30日
*/

#ifndef  SPY_H
#define  SPY_H

#ifdef OS_MSWIN
#include <windows.h>
#endif

#include "mcmmn/mISDN.h"
//#include "../NO.7SERVER/SS7Server/msuqueue.h"

#define MAX_SPY_PCM                32
#define CALLERIDBUFSIZE            50
#define PHONUMBUFSIZE              50

#define MAX_RCV_HDLC_BUFSIZE       4*1024

#define MAX_MSU_BUFSIZE            64*1024
#define MAX_ISDN_BUFSIZE           16*1024

#define MAX_SO_BUFSIZE             2*1024


enum
{
    SPY_SS1 = 1,           //一号信令监控
    SPY_ISDN = 2,   //ISDN信令监控
    SPY_DASS2 = 3,			//DASS2信令监控,ISDN监控仅包含Q931. //Add by pgy SC-2370 for DASS2 Spy,2009/02/23
	SPY_SS7_LINK = 7,       //7号信令监控
    SPY_SS7_CIC = 8,  //7号信令话路监控
};

enum
{
    E_SPY_TIMER,

    //SS7
    E_SPY_RCV_MSU,
    E_SPY_MTP2USABLE,
    E_SPY_MTP2UNUSABLE,
    E_SPY_MTP3_USABLE,
    E_SPY_MTP3_UNUSABLE,

    //ISDN
    E_SPY_RCV_IFRAME,
    E_SPY_LAPD_USABLE,
    E_SPY_LAPD_UNUSABLE,

	//+++START+++ Add by pgy SC-2370 for DASS2 Spy,2009/02/24
	//DASS2
	E_SPY_RCV_UICFRAME,
	//+++END+++ Add by pgy SC-2370 for DASS2 Spy,2009/02/24
    //SS1
    E_SPY_RCV_CAS,
    E_SPY_RCV_R2,

    //PCM
// E_SPY_PCMSYN_OK,
// E_SPY_PCMSYN_LOS,

    //++START++ added by yxh for SS1Spy,2003.06.18
    E_SPY_CICPCMSYN_LOS,  //事件处理模块：电路失步
    E_SPY_CICPCMSYN_OK,   //事件处理模块：电路同步建立

    E_SPY_SELF_CAS00,   //事件处理模块：本通道信令00
    E_SPY_SELF_CAS01,   //事件处理模块：本通道信令01
    E_SPY_SELF_CAS10,   //事件处理模块：本通道信令10
    E_SPY_SELF_CAS11,   //事件处理模块：本通道信令11

    E_SPY_OTHER_CAS00,   //事件处理模块：另通道信令00
    E_SPY_OTHER_CAS01,   //事件处理模块：另通道信令01
    E_SPY_OTHER_CAS10,   //事件处理模块：另通道信令10
    E_SPY_OTHER_CAS11,   //事件处理模块：另通道信令11
    //++END++ added by yxh for SS1Spy,2003.06.18
	E_SPY_RCV_R1,		//接收到R1
	E_SPY_RCV_DTMF,		//接收到DTMF
};

#pragma pack(1)


typedef struct _tagSPY_HDLC_MSG
{
    UCHAR ucTS;       //时隙
    DWORD dwIntCounter;     //中断计数
    CHAR  pcMsg[273];       //消息内容
}SPY_HDLC_MSG, *PSPY_HDLC_MSG;        //定义从SYS层取到的消息


typedef struct _tagSPYCICINFO
{

    WORD        wCICType;                      //电路类型

    int         nBId;
    PCH_INFO    pCh[2];                         //对应两个通道，且它们必须在同一块板卡上

    PCH_INFO    pCallInCh;

    int         nRecordState;                   //0:表示不在录音，1：表示正在来话录音，2：去话录音，3：混合录音
    int         nRecordingCh;                   //进行录音的通道
    int         nOldMixer;                      //保存原来混音开关的状态
    int         nOldMixerVolume;

    //+++start+++ added by cxq for E_CHG_SpyState事件, 2005.11.17
    int   nCicState;      //用于暂存状态
    //+++ end +++ added by cxq for E_CHG_SpyState事件, 2005.11.17
	//+++START+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/12
	int			nCardType;	//0 : 60B fj,etc. 1 : DTP serial cards! ,目的是为了区分Spy_RecToFile,不同卡混音方式不同！
	//+++END+++ Add by pgy DPC-1 support DTP-120C serial cards,2008/12/12
	DWORD		dwHangupInfo;						//用于暂存状态
	int			nAppSpyCIC;
}SPYCICINFO, *PSPYCICINFO;                     //监控电路信息


typedef struct _tagSINGLESPYPCMINFO
{
    UCHAR          ucLocalPcmNo; //对应本地PCM编号
    PFIFOQUEUE     pTXHDLCMsgBuf; //HDLC消息发送缓冲,对于SS7纯话路PCM，为NULL
    PFIFOQUEUE     pRXHDLCMsgBuf; //HDLC消息接收缓冲,对于SS7纯话路PCM，为NULL,目前不用
    PFIFOQUEUE     pSOBuf;   //MTP2/LAPD处理好后放入的消息缓冲,对于SS7纯话路PCM，为NULL

    UCHAR          ucLinkState;
	IFRAME		   data[128];
}SINGLESPYPCMINFO, *PSINGLESPYPCMINFO;

typedef struct _tagSPYPCMINFO
{
    SINGLESPYPCMINFO SingleSpyPcmInfo[2];

    PFIFOQUEUE       Q_SpyIFrm;                  //排好序的信令消息缓冲,对于SS7，为NULL
    SPYCICINFO       SpyCICInfo[31];            //监控电路信息 //Add by pgy SC-3438 60b fj spy 31 voc,2009/08/26
    WORD             wSpySSXType;               //监控信令类型

    UCHAR            ucSpyLinkStatus;

    int              nSpyIsdnId;
    int     nIdxSpyLinkSet;
	DWORD			 timetick;
	BOOL	bT1TransE1Line;	//对T1转E1设备线路进行支持，t1转e1设备：通路识别号码：1-23，1-15对应pcm ts1-ts15,16-23对应pcm ts17-ts24.
}SPYPCMINFO, *PSPYPCMINFO;                    //定义监控PCM信息



//下面两个针对SS7

typedef struct _tagSPY_CIC_PCM
{
    int            nMaxSpyPcm;                  //7号信令话路PCM最大数目
    int            nCIC_PCM[MAX_SPY_PCM];       //CIC的PCM部分
    int            nSpyPcmNum[MAX_SPY_PCM];  //监控PCM编号
}SPY_CIC_PCM, *PSPY_CIC_PCM;                    //定义SS7的CIC的PCM部分对应本地监控PCM编号

//+++START+++ added by yxh for SpyIsup, 2003.09.26

typedef struct _tagSPY_ISUP_CIC_PCM
{
    int            nMaxSpyPcm;                  //ISUP通道话路PCM最大数目
    int            nCIC_PCM[MAX_SPY_PCM];       //CIC的PCM部分
    int            nSpyPcmNum[MAX_SPY_PCM];  //监控PCM编号
}SPY_ISUP_CIC_PCM, *PSPY_ISUP_CIC_PCM;                    //定义ISUP的CIC的PCM部分对应本地监控PCM编号

//+++END+++  added by yxh for SpyIsup, 2003.09.26

typedef struct _tagSPYLINKSET
{
    int            nMaxSpyPcm;
    PSPYPCMINFO    pSpyPCMInfo[2];         //监控PCM

    WORD           wMTP3State;

    PFIFOQUEUE    Q_SpyMsu;               //排好序的信令消息缓冲
    SPY_CIC_PCM    Spy_CIC_PCM;            //CIC和本地话路PCM的对应关系
    SPY_ISUP_CIC_PCM Spy_ISUP_CIC_PCM; //added by yxh for SpyIsup, 2003.09.26
}SPYLINKSET, *PSPYLINKSET;                 //定义监控信令链路组


typedef struct _tagSpyISDN
{
    int           nMaxSpyPcm;     //最大监控PCM数目
    PSPYPCMINFO   pSpyPCMInfo[MAX_SPY_PCM];  //监控PCM信息
}SPYISDN, *PSPYISDN;
//+++START+++ Add by pgy SC-2370 for DASS2 Spy,2009/02/23
typedef struct _tagSpyDASS2{
	int           nMaxSpyPcm;					//最大监控PCM数目
	PSPYPCMINFO   pSpyPCMInfo[MAX_SPY_PCM];		//监控PCM信息
}SPYDASS2,*PSPYDASS2;
//+++END+++ Add by pgy SC-2370 for DASS2 Spy,2009/02/23

typedef struct _tagSPYSS1
{
    int           nMaxSpyPcm;
    PSPYPCMINFO   pSpyPCMInfo[MAX_SPY_PCM];
}SPYSS1, *PSPYSS1;

typedef struct tag_SPY_MTP2_INFO
{
    UCHAR ucLinkStatue;
    UCHAR ucOldLinkStatue;
    PUCHAR pucTBuf;
    PUCHAR pucRBuf;
    PUCHAR pucOutBuf;
    DWORD  dwTime;

    int   nErrorCount;
    DWORD   dwLSSUCount;
    DWORD   dwFISUCount;
    DWORD   dwMSUCount;
    PFIFOMSGITEM pItem;
    BOOL   bItem;
}SPYMTP2INFO, *PSPYMTP2INFO;

typedef struct _tagCicMapInfo
{
    int        nDPC1;
    int        nDPC2;
    int        nDPC3;
    int        nOPC1;
    int        nOPC2;
    int        nOPC3;
	int			nCIC_PCM;
	int			nCIC;
	int			nLocalPcm;
	int			nLocalTs;
}CicMapInfo, *PCicMapInfo;

typedef struct _tagSPYINFO
{
    int           nMaxSpyPCM;   //监控PCM数目
    int           nMaxSpyCIC;           //监控CIC的数目

    SPYISDN       SpyIsdn;    //ISDN监控信息
//    BOOL    bHandleISDN;   //是否进行分析ISDN
	int		nISDNProtocolType;	//0 : Q931  1 : CorNet(like Q931)
//	BOOL	bT1TransE1Line;	//对T1转E1设备线路进行支持，t1转e1设备：通路识别号码：1-23，1-15对应pcm ts1-ts15,16-23对应pcm ts17-ts24.

    SPYSS1        SpySS1;    //SS1监控信息
//    BOOL          bHandleSS1;   //是否进行SS1分析
	SPYDASS2	  SpyDASS2;		
    //PSPYLINKSET   pSpyLinkSet;           //SS7监控信息
    int     nTotalSpyLinkSet;
    PSPYLINKSET   pSpyLinkSet;           //SS7监控信息
//    BOOL          bHandleTUP;           //是否分析TUP
    int     nTotalSpyLink;
    PSPYMTP2INFO  pSpyMtp2Info;
	int			nSpySpCodeLen;	//SS7监控,DPC采用的点码bit长度，有效值:24Bit 14Bit

	int			nTotalCicMap;	//SS7监控，CIC映射表
	PCicMapInfo pCicMapInfo;	//CIC映射表
	
}SPYINFO, *PSPYINFO;//定义监控信息

typedef struct _tagAPP_SPYCIC
{
    int        nSpyPcm;
    int        nSpyCic;
}APP_SPYCIC, *PAPP_SPYCIC;

#pragma pack()

#endif



#ifdef _SPY_CPP
#define SPY_CPP
#else
#define SPY_CPP extern
#endif

SPY_CPP SPYINFO        SpyInfo;                  //监控信息入口
//SPY_CPP SPYPCMINFO     SpyPCMInfo[MAX_SPY_PCM];  //监控PCM信息入口
SPY_CPP PSPYPCMINFO    pSpyPCMInfo;  //监控PCM信息入口
SPY_CPP PAPP_SPYCIC    pAppSpyCIC;               //应用CIC信息入口


SPY_CPP int  Spy_GetState(int nCic);
SPY_CPP int  Spy_GetCallerId(int nCic, char *pcCid);
SPY_CPP int  Spy_GetCalleeId(int nCic, char *pcCid);
SPY_CPP int  Spy_GetCallerType(int nCic);
SPY_CPP int  Spy_GetCalleeType(int nCic);
SPY_CPP DWORD  Spy_GetHangupInfo(int nCic);	//SC-2608
SPY_CPP int  Spy_GetCallInCh(int nCic);
SPY_CPP int  Spy_GetCallOutCh(int nCic);
SPY_CPP BOOL Spy_ValidateCic(int nCic);
SPY_CPP BOOL Spy_RecToFile(int    nCic,      WORD  wDirection,
                           LPSTR  pszFileName, int   nCodecFormat,
                           DWORD  dwStartPos, DWORD dwBytes, DWORD dwTime,
                           int    nMask, LPRECTOMEM pfnCallbackA, LPRECTOMEMB pfnCallbackB, PVOID pVoid);

SPY_CPP BOOL Spy_StopRecToFile(int nCic, BOOL bCloseFile);

SPY_CPP int Spy_GetLinkStatus(int nSpyPcmNo, UCHAR ucFlag);

SPY_CPP int  Spy_GetConId(int nCic,char *pcCid);
//add by JK Shi for 10F, 监控状态输出, begin
SPY_CPP int IsSpyPcm(int nLocPcm, int *nPcm);
//add by JK Shi for 10F, 监控状态输出, end
SPY_CPP void IsdnSpyPrintMsg(BYTE ucMsg_Direct, PUCHAR pucMsg_Data, WORD wMsg_Len,PCHAR pcErrMsg,BOOL bUpdatePara);//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
SPY_CPP void Ss7SpyPrintMsg(BYTE ucMsg_Direct, PUCHAR pucMsg_Data, WORD wMsg_Len,BOOL bUpdatePara);//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
SPY_CPP int Spy_GetCicMap(PUCHAR pucData, WORD wDataLen, int * pnLocalTs,int nSs7Type);
SPY_CPP void dump_pcap(FILE* f, int len, BYTE *buf);
SPY_CPP void pchartobyte(char* msg, BYTE* bt);	
//+++start+++ added by fw for SC-4536, 2010.4.6
SPY_CPP BOOL Spy_RecToMem(int nCic, WORD wDirection, int nFormat, LPBYTE pBuf, DWORD dwBufSize, DWORD dwStartOffse);	//启动内存录音
SPY_CPP BOOL Spy_StopRecToMem(int nCic);								//停止内存录音
SPY_CPP BOOL Spy_SetRecVolume(int nCic, WORD wDirection, int nVolume);	//设置来话音量
SPY_CPP BOOL Spy_SetRecMixer(int nCic, BOOL bEnRecMixer, int nMixerVolume);
//+++end+++ added by fw for SC-4536, 2010.4.6

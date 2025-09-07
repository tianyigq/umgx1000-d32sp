#ifndef _SS7MONITOR_H
#define _SS7MONITOR_H
#include "platform/compat.h"
#include <dlfcn.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <ctype.h>
#include <sys/time.h>
#include "Ss7Msu.h"
#include "MsuQueue.h"
#include "TcpIp.h"
#include "Ss7Server.h"
#include "ioctl.h"
#include "isup.h"
#include "UdpServer.h"

enum
{
    MTP3_MSURX,
    MTP3_MSUTX,
    PCM_LIST,
    CLIENT_LIST,
    DPC_LIST,
    LNK_LIST,
    RUNLOG_LIST
};

#define TIMER_PERIOD 100

enum
{
    ITEM_LinkSetNo =-1,   // appended by cxg for multi-DPC,2002.04.02
    ITEM_LinkSetStatus =0,
    ITEM_LinkNoAndLocalion =1,
    ITEM_NetWork =2,
    ITEM_LinkSync =3,
    ITEM_LinkStatus =4,
    ITEM_KeepTime =5,
    ITEM_ReAllocTime =6,
    ITEM_L2TxMsuCnt =7,
    ITEM_L2RcvMsuCnt =8,
    ITEM_L2RcvChoMsuCnt =9,
    MAX_SS7PCMLIST_COLUMN =11
};

enum
{
    DPC_DpcNo = -1,
    DPC_Dpc = 0,
    DPC_DpcUsable =1,
    DPC_DpcRouter =2,
    MAX_DPCLIST_COLUMN =4
};

enum
{
    ITEM_ClientNo = -1,
    ITEM_ClientIPId = 0,
    ITEM_ClientNetWork =1,
	MAX_CLIENT_COLUMN =3
};

#pragma pack(1)
typedef union tagMSUINFO_HEAD
{
#ifdef CONVERTHIGHLOW
		struct
		{   
				unsigned long long ucCic: 8;
				unsigned long long wMilliseconds: 13; 
				unsigned long long wSecond: 7;
				unsigned long long wMinute: 7;
				unsigned long long wHour: 7;
				unsigned long long ucRS: 2;
				unsigned long long wLen: 12; 		
		}head;

#else
		struct
		{   
				unsigned long long wLen: 12; 
				unsigned long long ucRS: 2;
				unsigned long long wHour: 7;
				unsigned long long wMinute: 7;
				unsigned long long wSecond: 7;
				unsigned long long wMilliseconds: 13; 
				unsigned long long ucCic: 8;
		}head;
#endif
		UCHAR uc[7];
}MSUINFO_HEAD, *PMSUINFO_HEAD;
#pragma pack()

//add by w_h
//Pcap  struct head_file
struct pcap_file_header
{
		DWORD magic; //
		WORD  version_major;
		WORD  version_minor;
		DWORD thiszone;
		DWORD sigfigs;
		DWORD snaplen;
		DWORD linktype;
};

// packet date_packet
struct tim   //time 
{
       DWORD GMTtime; //second
	   DWORD microTime; //micro
};

struct pcap_pkthdr
{
       tim    ts;
	   DWORD  caplen;
	   DWORD  len;
};

struct pcap_pakect
{
       pcap_pkthdr pcapPktHdr;
	   BYTE*       pcapPktBody;
};
//int nLogToPcap;
//FILE *pMsuBufPcapFile;
//end  by w_h

/*
BOOL InitMonitor(void);
void AfxMessageBox(LPCTSTR lpszText,UINT nType,UINT nIDHelp);
void PostQuitMessage(int id);
int GetProfStr(char* sz, int* offset, char* buf, int flag);
BOOL LoadDllSs7Server(LPSTR errmsg);
void FreeDllSs7Server(void);
void OutputDebugString(char *msg);
void FreeDllSs7Server(void);
BOOL LoadDllSs7Server(LPSTR errmsg);
BOOL LoadDllShpA3(LPSTR errmsg);
void FreeDllShpA3(void);
char * _itoa(int val,char *str,int mode);
void MonitorExit(void);
*/
BOOL InitMonitor();
void AfxMessageBox(LPCTSTR lpszText, UINT nType, UINT nIDHelp);
void PostQuitMessage(int id);
int GetProfStr(char* sz, int* offset, char* buf, int flag);
BOOL LoadDllSs7Server(LPSTR errmsg);
void FreeDllSs7Server(void);
//void OutputDebugString(char *msg);
//void InitSs7PcmList(void);
//void InitRcvMsuList(void);
//void InitTxMsuList(void);
//void InitMtp2StatusList(void);
//void InitClientList(void);
//void InitDpcLIst(void);
void InitErrLogList(void);
void SetServerIPText(char *str);
void FreeDllSs7Server(void);
BOOL LoadDllSs7Server(LPSTR errmsg);
BOOL LoadDllShpA3(LPSTR errmsg);
void FreeDllShpA3(void);
void EnableWindow(char *name, BOOL isV);
int timeout_callback(void * data);
BOOL MakeRawMsuStr(WORD wLength, PUCHAR pMsuBuf, LPSTR lpStr);
BOOL TranslateMsu(WORD wLength, PUCHAR pMsuBuf, LPSTR lpStr);
WORD GetCicPcm(PUCHAR pucBuf);
UCHAR GetCicTs(PUCHAR pucBuf);
void MonitorExit(void);
void * time_thread(void *arg);
//void AdjustScroll(GtkScrolledWindow *swWin);
void msutx_disp(int row, int item, char *msg);
void Display(int id, int row, int item, char *msg);
void Runlog_disp(int row, int item, char *msg);
void Runlog_disp_cn(int row, int item, const char *msg);
//void CloseWin(WINDOW *win);
//void CreateWin(WINDOW *win,int lines,int cols,int y,int x,char *name);
void Parse_Config(void);
void Parse_GwSwitch(int signo);


#endif

#include "ss7monitor.h"
#include <syslog.h>
#include <sys/time.h>
#include "Public_Interface.h"

/***start added by tlg for OS-1044******/ 
#define IDS_ASync  "ASync"
#define IDS_Sync   "Sync"
#define IDS_Service_Open   "In Service"
#define IDS_Service_I      "Out Of Service"
#define IDS_Available           "Available"
#define IDS_Unavailable         "Unavailable"


#define MAX_LINE_LENGTH 500
#define SECTION_START_FLAG          0x5B
#define SECTION_END_FLAG          0x5D
#define COMMENT_FLAG                  0x3b
#define KEY_FLAG                 0x3D

#if defined(P8309_LINUX)
#define LOG_SIZE	1024*1024*2
#elif defined(MARVELL_A9_LINUX)
#define LOG_SIZE	1024*1024*5
#else
#define LOG_SIZE	1024*1024*50
#endif

struct cfgline
{
    int  nType;
    char *pcName;
    char *pcValue;
    char *pcComment;
	
    struct cfgline *next;
};

typedef struct cfgline linenode;
typedef linenode *linelink;

int Graphic_Flag = -1; 
bool Graphic_ShowSNT=false;
bool Graphic_ShowSNM=false;
bool Graphic_AutoTranslate =false;
extern void DeleteAllItems(int type);
extern void SetItemText(int type,int nItem, int nSubItem, const char * str);
//extern void InitRcvMsuList();
//extern void InitTxMsuList();
extern void InitMtp2StatusList();
/***end added by tlg for OS-1044******/ 
char ss7_cfg[MAX_PATH] = "Ss7Server.ini";
char shd_cfg[MAX_PATH] = "ShConfig.ini";
char idx_cfg[MAX_PATH] = "ShIndex.ini";
pthread_t time_th;
pthread_mutex_t time_mut;


linelink strPathFile;
char szStrPath[256];
BOOL bRun;
BOOL bRestart = FALSE;
BOOL m_AutoTranslate = FALSE;
BOOL m_ShowMSU = FALSE;
BOOL m_sys_log = FALSE;
BOOL m_linkerror_exit = FALSE;
BOOL m_daily_log = FALSE;
unsigned int m_log_file_size = 1024 * 1024 * 2; //5M default MSU log
unsigned int m_total_log_files = 1; //msu.[0..7].log
unsigned int m_msu_file_size = 1024 * 1024 * 30; //50M default MSU
unsigned int m_total_msu_files = 9; //msu
BOOL m_ShowStatus = FALSE;
BOOL m_ShowSNM = FALSE;
BOOL m_ShowSNT = FALSE;
BOOL m_CurrentShowMSU = FALSE;
BOOL m_CurrentShowStatus =  FALSE;
int m_LogPathLen = 0;
char m_LogPath[256];
char    m_LogPathMsu0[256];
//char    m_LogPathInfo0[256];

char szPathName[256];
char ttt[9];
BYTE bt[4096];
char szbufTemp[4096];

BOOL m_EnDisplayL32Msu = true;
BOOL m_EnDisplayL23Msu = true;
BOOL m_WriteToFile   = /*true*/false;//默认改为false
BOOL m_bShowDPCOPC = FALSE;
BOOL m_bWritePrimaryMSU  = FALSE;
int  g_nNTPZone = 1200;
L3CMD   L3CmdOld[MAX_SS7LINK];
SS7LINK   OldSs7LinkInfo[MAX_SS7LINK];
SS7CLIENT  OldClientInfo[MAX_SS7_CLIENT];
PSERVER_INFO  pSrvrInfo;
PSS7LINK  pSs7LinkInfo;
PLINKSET  pLinkSet_v;
PDPC   pDpc;
PSS7CLIENT  pClient;
static int  m_old_client_status[MAX_SS7_CLIENT];
static int  m_now_client_status[MAX_SS7_CLIENT];

// Ss7monitor watchdog
PORT_WRITE_INPUT InputBuffer;

UCHAR ucMaxSs7Link;
MTP2_STATUS  OldMtp2Status[MAX_SS7LINK];
int    nRcvMtp2StatusItem;

time_t PcmStatusStartTime[16];
DWORD PcmStatusStartTimeCount[16];
DWORD g_dwTmpTimeCount[16];
int g_nUptime[16]; //系统运行时间
WORD wReAllocationCnt[16];

int  nLnkItemNo[MAX_SS7LINK];  // appended by cxg for multi-DPC,2002.04.02
int  nLnkSetItemNo[MAX_LINKSET];  // appended by cxg for multi-DPC,2002.04.02

char szStr[4096];
char szStrcn[4096];
char sztemp[4096];
int nLogToPcap;
FILE *pMsuInfoPcapFile;

int nTxMsuListMaxItem;
int nRcvMsuListMaxItem;
int nListLogMaxItem;
BOOL   bConfigAsGateway;
BOOL  bDllSs7ServerIsLoaded = FALSE;
BOOL  bSs7ServerStarted = FALSE;
BOOL  bDllShpA3IsLoaded = FALSE;
int   nIsSsmStartCtiOK = -1;
char   szDbgVw[500];

const DWORD MSUINFO_FILEINDEX_SIZE = 144;
const DWORD SAVEMSUINFO_PERIOD    = 3 * 1000 / TIMER_PERIOD;
FILE  *pMsuInfoFile;
DWORD dwCurBlockSize;
DWORD dwSaveMsuInfoCnt;
struct tm OldSysTime;

int nSyslogLevel = 0;
UCHAR ucGwtyWorkMode = -1;
//BOOL    bEnableWatchdog;

/*
void debug_print(int level, char *szlog)
{
	char szTempBuf[256] = {0};
	strncpy(szTempBuf,szlog,255);
	szTempBuf[255] = '\0';
	if(level <= nSyslogLevel)	
		syslog(level, szTempBuf);
}
*/

void debug_print(int level, char *szlog)
{
	//printf("%s\n",szlog);
	char szTempBuf0[256] = {0};
	char szTempBuf1[256] = {0};
	if (strlen(szlog) > 200)
	{
		strncpy(szTempBuf0,szlog,200);
		szTempBuf0[200] = '\0';

		strncpy(szTempBuf1, &szlog[200], 200);
		szTempBuf1[200] = '\0';
		if(level <= nSyslogLevel)
		{
			syslog(level, szTempBuf0);
			syslog(level, szTempBuf1);
		}
	}
	else
	{
		strncpy(szTempBuf0,szlog,200);
		szTempBuf0[200] = '\0';
		if(level <= nSyslogLevel)	
			syslog(level, szTempBuf0);
	}
}

typedef BOOL (WINAPI* SS7SERVER_B_pC)(char*);
typedef BOOL (WINAPI* SS7SERVER_B_V)();
typedef LPSTR (WINAPI* SS7SERVER_LPSTR_V)(void);
typedef WORD(WINAPI* SS7SERVER_W_puCppuC)(PUCHAR, PUCHAR);
typedef PSERVER_INFO(WINAPI* SS7SERVER_pSERVERINFO_V)(void);
typedef PSS7CLIENT(WINAPI* SS7SERVER_pSS7CLIENT_V)(void);
typedef PSS7LINK(WINAPI* SS7SERVER_pSS7LINK_V)(void);
typedef PLINKSET(WINAPI* SS7SERVER_pLINKSET_V)(void);
typedef PDPC(WINAPI* SS7SERVER_pDPC_V)(void);

static SS7SERVER_B_pC   StartSs7Server;
SS7SERVER_B_V   CloseSs7Server;
SS7SERVER_pSERVERINFO_V GetServerInfo;
SS7SERVER_pSS7CLIENT_V GetClientInfo;
SS7SERVER_pSS7LINK_V GetSs7LinkInfo;
SS7SERVER_pLINKSET_V GetLinkSetInfo;
SS7SERVER_pDPC_V  GetDpcLinkInfo;
SS7SERVER_LPSTR_V  GetSs7ErrMsg;
SS7SERVER_W_puCppuC  GetMsuQueue;
SS7SERVER_B_V   GwSwitch;

HINSTANCE  hDllSs7Server;

typedef BOOL (WINAPI* SHPA3_I_pCpC)(LPSTR, LPSTR);
typedef BOOL (WINAPI* SHPA3_I_V)(void);
typedef BOOL (WINAPI* SHPA3_V_pC)(LPSTR);

SHPA3_I_pCpC SsmStartCti;
SHPA3_I_V  SsmCloseCti;
SHPA3_V_pC  SsmGetLastErrMsg;

HINSTANCE  hDllShpA3;
extern Ss7Info_T Ss7Info;
extern int InitUdpServer();
extern int CloseUdpServer();

void Display(int id, int row, int item, const char* msg);
void Display(int id, int row, int item, char* msg);
void msutx_disp(int row, int item, const char *msg);
void Runlog_disp(int row, int item, const char *msg);
void Runlog_disp_cn(int row, int item, const char *msg);
void link_disp(int row, int item, const char *msg);
void write_msu_log(const char*  msg);
void write_pcm_log(const char*  msg);
void write_pcm_log_cn(const char*  msg);
void write_link_log(const char* msg);
void write_syslog(const char* msg);

void init_pcap_file(FILE* f);
void pchartobyte(char* msg, BYTE* bt);
void dump_pcap(FILE* f, int len, BYTE* buf);
void getdaytime(char* s_time);

int modifyKey(const char *secName, const char *keyName, const char *newValue, const linelink head);

linelink locateKey(const linelink head, const char *secName, const char *keyName);

linelink locateSection(const linelink head, const char *secName);

linelink fInitCfg(char *pcFileName);

int strAnalyse(char *pcName, char *pcValue, char *pcComment, const char *pcSource, int maxlength);

int  fReadLine(FILE *fp, char *buffer);

int strSplitComment(char *pcNComment, char *pcComment, const char *pcSource, int maxlength);

int addKey(const char *secName, const char *keyName, const char *keyValue, const linelink head);

linelink addSection(const linelink head, const char *secName);

int  strTrimSpace(char *pcResult, const char *pcSource, int maxlength);

int strGetSection(char *pcResult, const char *pcSource, int maxlength);

int strGetKeyAndValue(char *pcKey, char *pcValue, const char *pcSource, int maxlength);

void fCloseCfg(linelink head);

bool WritePrivateProfileString(char *lpAppName,    // pointer to section name
                               char *lpKeyName,  // pointer to key name
                               char *lpString,   // pointer to string to add
                               linelink lpFileName  // pointer to initialization filename
							   );

void fWriteCfg(char *filename, linelink head);









#ifdef CONVERTHIGHLOW
void convertHighLow(char * data, int num)
{
	UINT *tmp4;
	USHORT *tmp2;
	if(num == 4){
		tmp4 = (UINT *)data;
		*tmp4 = ((*tmp4 & 0x0000ffff) << 16) + ((*tmp4 & 0xffff0000) >> 16);
		tmp2 = (USHORT *)data;
		*tmp2 = ((*tmp2 & 0x00ff) << 8) + ((*tmp2 & 0xff00) >> 8);
		tmp2++;
		*tmp2 = ((*tmp2 & 0x00ff) << 8) + ((*tmp2 & 0xff00) >> 8);
	}
	else if(num == 2){
		tmp2 = (USHORT *)data;
		*tmp2 = ((*tmp2 & 0x00ff) << 8) + ((*tmp2 & 0xff00) >> 8);
	}
	else{

	}

}
#endif


void init_pcap_file(FILE* f)
{
   pcap_file_header pcapISDNFileHeader;
   pcapISDNFileHeader.magic = 0xa1b2c3d4;
   pcapISDNFileHeader.version_major=2;
   pcapISDNFileHeader.version_minor=4;
   pcapISDNFileHeader.thiszone=0;
   pcapISDNFileHeader.sigfigs=0;
   pcapISDNFileHeader.snaplen=102400;
   pcapISDNFileHeader.linktype=141;

#ifdef CONVERTHIGHLOW
	convertHighLow((char *)&pcapISDNFileHeader.magic, 4);
	convertHighLow((char *)&pcapISDNFileHeader.version_major, 4);
	convertHighLow((char *)&pcapISDNFileHeader.version_minor, 4);
	convertHighLow((char *)&pcapISDNFileHeader.thiszone, 4);
	convertHighLow((char *)&pcapISDNFileHeader.sigfigs, 4);
	convertHighLow((char *)&pcapISDNFileHeader.snaplen, 4);
	convertHighLow((char *)&pcapISDNFileHeader.linktype, 4);
#endif
   DWORD dw;
   dw = sizeof(pcapISDNFileHeader);
   fwrite(&pcapISDNFileHeader,dw,1,f);
   fflush(f);

}
void dump_pcap(FILE* f, int len, BYTE* buf)
{

	SYSTEMTIME t1;
	GetLocalTime(&t1);
	pcap_pakect pcapPakect;
	pcapPakect.pcapPktHdr.ts.GMTtime = time(NULL);
	pcapPakect.pcapPktHdr.ts.microTime = t1.wMilliseconds;
	pcapPakect.pcapPktHdr.caplen = len;
    pcapPakect.pcapPktHdr.len = len;
	pcapPakect.pcapPktBody  = buf;
#ifdef CONVERTHIGHLOW
	convertHighLow((char *)&pcapPakect.pcapPktHdr.ts.GMTtime, 4);
	convertHighLow((char *)&pcapPakect.pcapPktHdr.ts.microTime, 4);
	convertHighLow((char *)&pcapPakect.pcapPktHdr.caplen, 4);
	convertHighLow((char *)&pcapPakect.pcapPktHdr.len, 4);
#endif
	DWORD dw;
	dw = sizeof(pcapPakect.pcapPktHdr);
	fwrite(&pcapPakect.pcapPktHdr, dw, 1, f);
	fflush(f);
	fwrite(pcapPakect.pcapPktBody, len, 1, f);
	fflush(f);

}



void pchartobyte(char* msg, BYTE* bt)

{

	for (int i=0;i<(strlen(msg)/2);i++)
		{
				char c[3];
				memcpy(c,msg+i*2,2);
				c[2]='\0';
				unsigned char value;
				sscanf(c,"%x",&value);//緾String靠靠靠靠靠靠靠靠靠
				bt[i] = value;

		}
}
void Close_msu_file();
BOOL Deal_msu_file(tm* pSysTime, FILE* pFile, DWORD* pdwCurSize, tm* pOldSysTime);
BOOL WriteMsuToFile(UCHAR* pucBuf, WORD wLen, tm* pSystemTime);
BOOL LoadDllShpA3(LPSTR errmsg)
{
    char szDllFile[] = "libshpa3.so";
    hDllShpA3 = LoadLibrary(szDllFile);

    if (hDllShpA3 == NULL)
    {
        wsprintf(errmsg, "Start ShCti Device Driver failed: Unload libshpa3.so!");
        return FALSE;
    }

    SsmStartCti = (SHPA3_I_pCpC) GetProcAddress(hDllShpA3, "SsmStartCti");

    if (SsmStartCti == NULL)
    {
        wsprintf(errmsg, "Start ShCti Device Driver failed:: \"SsmStartCti()\" not found! DLL=%s!", szDllFile);
        FreeLibrary(hDllShpA3);
        return FALSE;
    }

    SsmCloseCti = (SHPA3_I_V) GetProcAddress(hDllShpA3, "SsmCloseCti");

    if (SsmCloseCti == NULL)
    {
        wsprintf(errmsg, "Start ShCti Device Driver failed:: \"SsmCloseCti()\" not found! DLL=%s!", szDllFile);
        FreeLibrary(hDllShpA3);
        return FALSE;
    }

    SsmGetLastErrMsg = (SHPA3_V_pC) GetProcAddress(hDllShpA3, "SsmGetLastErrMsg");

    if (SsmGetLastErrMsg == NULL)
    {
        wsprintf(errmsg, "Start ShCti Device Driver failed:: \"SsmGetLastErrMsg()\" not found! DLL=%s!", szDllFile);
        FreeLibrary(hDllShpA3);
        return FALSE;
    }

    return TRUE;
}

void FreeDllShpA3()
{
    if (hDllShpA3 != NULL)
    {
        FreeLibrary(hDllShpA3);
        hDllShpA3 = NULL;
    }
}

BOOL LoadDllSs7Server(LPSTR errmsg)
{
    char szDllFile[] = "libSs7Server.so";

    hDllSs7Server = LoadLibrary(szDllFile);

    if (hDllSs7Server == NULL)
    {
        wsprintf(errmsg, "Start Ss7Server fail:Can't load lib:\"%s\"!Resean:%s", szDllFile, dlerror());
        return FALSE;
    }

    StartSs7Server = (SS7SERVER_B_pC) GetProcAddress(hDllSs7Server, "StartSs7Server");

    if (StartSs7Server == NULL)
    {
        wsprintf(errmsg, "Function \"StartSs7Server()\" not found! DLL=%s!", szDllFile);
        FreeLibrary(hDllSs7Server);
        return FALSE;
    }

    CloseSs7Server = (SS7SERVER_B_V) GetProcAddress(hDllSs7Server, "CloseSs7Server");

    if (CloseSs7Server == NULL)
    {
        wsprintf(errmsg, "Function: \"CloseSs7Server()\" not found! DLL=%s!", szDllFile);
        FreeLibrary(hDllSs7Server);
        return FALSE;
    }

    GetServerInfo = (SS7SERVER_pSERVERINFO_V) GetProcAddress(hDllSs7Server, "GetServerInfo");

    if (GetServerInfo == NULL)
    {
        wsprintf(errmsg, "Function: \"GetServerInfo()\" not found! DLL=%s!", szDllFile);
        FreeLibrary(hDllSs7Server);
        return FALSE;
    }


    GetClientInfo = (SS7SERVER_pSS7CLIENT_V) GetProcAddress(hDllSs7Server, "GetClientInfo");

    if (GetClientInfo == NULL)
    {
        wsprintf(errmsg, "Function: \"GetClientInfo()\" not found! DLL=%s!", szDllFile);
        FreeLibrary(hDllSs7Server);
        return FALSE;
    }

    GetSs7LinkInfo = (SS7SERVER_pSS7LINK_V) GetProcAddress(hDllSs7Server, "GetSs7LinkInfo");

    if (GetSs7LinkInfo == NULL)
    {
        wsprintf(errmsg, "Function: \"GetSs7LinkInfo()\" not found! DLL=%s!", szDllFile);
        FreeLibrary(hDllSs7Server);
        return FALSE;
    }

    GetLinkSetInfo = (SS7SERVER_pLINKSET_V) GetProcAddress(hDllSs7Server, "GetLinkSetInfo");

    if (GetLinkSetInfo == NULL)
    {
        wsprintf(errmsg, "Function: \"GetLinkSetInfo()\" not found! DLL=%s!", szDllFile);
        FreeLibrary(hDllSs7Server);
        return FALSE;
    }

    GetDpcLinkInfo = (SS7SERVER_pDPC_V) GetProcAddress(hDllSs7Server, "GetDpcLinkInfo");

    if (GetDpcLinkInfo == NULL)
    {
        wsprintf(errmsg, "Function: \"GetDpcLinkInfo()\" not found! DLL=%s!", szDllFile);
        FreeLibrary(hDllSs7Server);
        return FALSE;
    }

    GetSs7ErrMsg = (SS7SERVER_LPSTR_V) GetProcAddress(hDllSs7Server, "GetSs7ErrMsg");

    if (GetSs7ErrMsg == NULL)
    {
        wsprintf(errmsg, "Function: \"GetSs7ErrMsg()\" not found! DLL=%s!", szDllFile);
        FreeLibrary(hDllSs7Server);
        return FALSE;
    }

    GetMsuQueue = (SS7SERVER_W_puCppuC) GetProcAddress(hDllSs7Server, "GetMsuQueue");

    if (GetMsuQueue == NULL)
    {
        wsprintf(errmsg, "Function: \"GetMsuQueue()\" not found! DLL=%s!", szDllFile);
        FreeLibrary(hDllSs7Server);
        return FALSE;
    }

    GwSwitch = (SS7SERVER_B_V) GetProcAddress(hDllSs7Server, "GwSwitch");

    if (GwSwitch == NULL)
    {
        wsprintf(errmsg, "Function: \"GwSwitch()\" not found! DLL=%s!", szDllFile);
        FreeLibrary(hDllSs7Server);
        return FALSE;
    }


    return TRUE;
}

void FreeDllSs7Server()
{
    if (hDllSs7Server != NULL)
    {
        FreeLibrary(hDllSs7Server);
        hDllSs7Server = NULL;
    }
}

void AfxMessageBox(LPCTSTR lpszText, UINT nIDHelp)
{
    fprintf(stderr, lpszText);
}

void PostQuitMessage(int id)
{
    //exit(1);
    return ;
}

void Parse_Config()
{
    HANDLE h;
    h = CreateFile(ss7_cfg, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);

    if (h <= 0)
    {
        wsprintf(szStr, "SS7monitor init fail: Can't find config file \"%s\"", ss7_cfg);
		debug_print(LOG_ERR,szStr);
        return ;
    }

    close(h);

    m_ShowMSU  = (BOOL) GetPrivateProfileInt("Monitor", "ShowMSU", 0, ss7_cfg);

    m_sys_log  = (BOOL) GetPrivateProfileInt("Monitor", "SysLog", 0, ss7_cfg);

    m_daily_log  = (BOOL) GetPrivateProfileInt("Monitor", "DailyLog", 0, ss7_cfg);
    m_linkerror_exit  = (BOOL) GetPrivateProfileInt("Monitor", "LinkErrorExit", 0, ss7_cfg);
    m_log_file_size  = 1024 * 1024 * (unsigned int) GetPrivateProfileInt("Monitor", "LogFileSize", 5, ss7_cfg);
    m_total_log_files  = (unsigned int) GetPrivateProfileInt("Monitor", "TotalLogFiles", 1, ss7_cfg);

#ifdef MARVELL_A9_LINUX
	m_msu_file_size = 1024 * 1024 * 5;
	m_total_msu_files = 2;
#else
    m_msu_file_size  = 1024 * 1024 * (unsigned int) GetPrivateProfileInt("Monitor", "MsuFileSize", 30, ss7_cfg);
    m_total_msu_files  = (unsigned int) GetPrivateProfileInt("Monitor", "TotalMsuFiles", 9, ss7_cfg);
#endif

    m_AutoTranslate = (BOOL) GetPrivateProfileInt("Monitor", "AutoTranslate", 1, ss7_cfg);

    m_ShowSNT  = (BOOL) GetPrivateProfileInt("Monitor", "ShowSNT", 0, ss7_cfg);

    m_ShowSNM  = (BOOL) GetPrivateProfileInt("Monitor", "ShowSNM", 0, ss7_cfg);

    m_ShowStatus  = (BOOL) GetPrivateProfileInt("Monitor", "ShowStatus", 0, ss7_cfg);
}

void Parse_GwSwitch(int signo)
{

    if (signo != SIGINT)
    {
        if (pSrvrInfo && pSrvrInfo->bDblGtwy && pSrvrInfo->ucState == SS_MASTER)
        {
            if (!GwSwitch())
            {
                //fprintf(stderr,"\nGwSwitch Failed");
            }
            else
            {
                //fprintf(stderr,"\nGwSwitch OK");
            }
        }
    }

}

BOOL InitMonitor()
{
    LPSTR p;
    HANDLE h;

	strcpy(szStrPath,"/usr/local/apache/htdocs/Config/MoniterInfo");
	strPathFile = fInitCfg(szStrPath);



    h = CreateFile(ss7_cfg, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);

    if (h <= 0)
    {
        wsprintf(szStr, "SS7monitor init fail: Can't find config file \"%s\"", ss7_cfg);
		debug_print(LOG_ERR,szStr);
 //       AfxMessageBox(szStr, 0);
		write_pcm_log(szStr);
		write_pcm_log_cn("打开配置文件Ss7Server.ini失败！");
        return FALSE;
    }

    close(h);
    
	pMsuInfoPcapFile = NULL;
	char szPcapPathName[MAX_PATH];
	char szPcapFileName[MAX_PATH];

    m_ShowMSU = (BOOL) GetPrivateProfileInt("Monitor", "ShowMSU", 0, ss7_cfg);
    m_sys_log  = (BOOL) GetPrivateProfileInt("Monitor", "SysLog", 0, ss7_cfg);
    m_daily_log  = (BOOL) GetPrivateProfileInt("Monitor", "DailyLog", 0, ss7_cfg);
    m_log_file_size  = 1024 * 1024 * (unsigned int) GetPrivateProfileInt("Monitor", "LogFileSize", 5, ss7_cfg);
    m_total_log_files  = (unsigned int) GetPrivateProfileInt("Monitor", "TotalLogFiles", 1, ss7_cfg);
#ifdef MARVELL_A9_LINUX
	m_msu_file_size = 1024 * 1024 * 5;
	m_total_msu_files = 2;
#else
    m_msu_file_size  = 1024 * 1024 * (unsigned int) GetPrivateProfileInt("Monitor", "MsuFileSize", 30, ss7_cfg);
    m_total_msu_files  = (unsigned int) GetPrivateProfileInt("Monitor", "TotalMsuFiles", 9, ss7_cfg);
#endif
    m_AutoTranslate = (BOOL) GetPrivateProfileInt("Monitor", "AutoTranslate", 1, ss7_cfg);
    m_ShowSNT = (BOOL) GetPrivateProfileInt("Monitor", "ShowSNT", 0, ss7_cfg);
    m_ShowSNM = (BOOL) GetPrivateProfileInt("Monitor", "ShowSNM", 0, ss7_cfg);
    m_ShowStatus  = (BOOL) GetPrivateProfileInt("Monitor", "ShowStatus", 0, ss7_cfg);
    m_LogPathLen = (BOOL) GetPrivateProfileString("Monitor", "LogPath", "HOME", m_LogPath, 256, ss7_cfg);
	m_bShowDPCOPC = (BOOL) GetPrivateProfileInt("Monitor", "ShowDPCOPC", 0, ss7_cfg);
    g_nNTPZone = GetPrivateProfileInt("SysInfo", "NTPZone", 1200, "SMGConfig.ini");
	if(g_nNTPZone < 100)
		g_nNTPZone *= 100;
    if (strcmp(m_LogPath, "HOME") == 0)
    {
        sprintf(m_LogPath, "/var/log/ss7log");//getenv("HOME");
    }
	struct stat fsstat;
	if (stat(m_LogPath, &fsstat))
	{
			mkdir(m_LogPath, 00644);
	}

    nTxMsuListMaxItem  = (int) GetPrivateProfileInt("Monitor", "TxMsuListMaxItem" , 50, ss7_cfg);

    nRcvMsuListMaxItem = (int) GetPrivateProfileInt("Monitor", "RcvMsuListMaxItem", 50, ss7_cfg);
    nListLogMaxItem    = (int) GetPrivateProfileInt("Monitor", "ListLogMaxItem"   , 50, ss7_cfg);
    bConfigAsGateway   = (BOOL) GetPrivateProfileInt("Monitor", "ConfigAsGateway", 0, ss7_cfg);
    nLogToPcap         = (int)GetPrivateProfileInt("Monitor","LogToPcap",0,ss7_cfg);
    if (!bRestart)
    {
        if (!(bDllSs7ServerIsLoaded = LoadDllSs7Server(szStr)))
        {
			debug_print(LOG_ERR,szStr);
//            AfxMessageBox(szStr, 0);
			write_pcm_log(szStr);
			write_pcm_log_cn(szStr);
            PostQuitMessage(0);
            return FALSE;
        }
    }

    if (!(bSs7ServerStarted = StartSs7Server(ss7_cfg)))
    {
        p = GetSs7ErrMsg();
		debug_print(LOG_ERR,p);
//        AfxMessageBox(p, 0);
		write_pcm_log(p);
		write_pcm_log_cn(p);
        PostQuitMessage(0);
        return FALSE;
    }

    //wsprintf(szDbgVw,"\nss7bg started ok!");
    //fprintf(stderr,"\n\rss7bg started ok!");
    //OutputDebugString(szDbgVw);
    if (!bRestart)
    {
        if (bConfigAsGateway)
        {
            if (!(bDllShpA3IsLoaded = LoadDllShpA3(szStr)))
            {
				debug_print(LOG_ERR,szStr);
//                AfxMessageBox(szStr, 0);
                return FALSE;
            }

            if ((nIsSsmStartCtiOK = SsmStartCti(shd_cfg, idx_cfg)) != 0)
            {
                SsmGetLastErrMsg(szStr);
				debug_print(LOG_ERR,szStr);
//                AfxMessageBox(szStr, 0);
                PostQuitMessage(0);
                return FALSE;
            }
        }
    }

    pSrvrInfo    = GetServerInfo();

    pClient      = GetClientInfo();
    pSs7LinkInfo = GetSs7LinkInfo();
    pLinkSet_v     = GetLinkSetInfo();
    pDpc         = GetDpcLinkInfo();
    
	if(1 == Graphic_Flag)//graphical interfaces
	{
		
		m_EnDisplayL23Msu = false;
		m_EnDisplayL32Msu = false;
	}
    InitErrLogList();

    pSrvrInfo->bEnDisplayL23Msu = m_EnDisplayL23Msu;
    pSrvrInfo->bEnDisplayL32Msu = m_EnDisplayL32Msu;
 

	if (!bRestart)
    {
        pthread_mutex_init(&time_mut, NULL);

    }

    bRun = TRUE;

    Graphic_Flag = 0;//added by yy this must be set 0 otherwise ss7d crash.2012.06.27 
    bRestart = FALSE;
    pthread_create(&time_th, NULL, time_thread, NULL);
   
	memset(szPcapPathName,0,MAX_PATH);
	memset(szPcapFileName,0,MAX_PATH);
	memset(szPathName,0,MAX_PATH);
    strcpy(szPathName,m_LogPath);
    char s_time[50];
	getdaytime(s_time);
	wsprintf(szPcapFileName, "/%s.pcap",s_time);
	strcpy(szPcapPathName,szPathName);
	strcat(szPcapPathName,szPcapFileName);
	pMsuInfoPcapFile = fopen(szPcapPathName,"wb");
	init_pcap_file(pMsuInfoPcapFile);

	InitUdpServer();
	write_pcm_log("NO.7 server started normally!");
	write_pcm_log_cn("7号服务器正常启动!");
	return TRUE;
}

BOOL  TransformSp14ToSp24(PMSU pSource, PMSU pResult)
{
	unsigned char ucTmp;
    if (pSource->wLength < 6)
        return FALSE;

    pResult->ucMsgBuf[0] = pSource->ucMsgBuf[0];//SIO

    //DPC
    pResult->ucMsgBuf[1]  = pSource->ucMsgBuf[1] & 0x07; //0000 0xxx

    pResult->ucMsgBuf[2]  = (pSource->ucMsgBuf[1] & 0xf8) >> 3;//0000 0xxx xxxx x000

    pResult->ucMsgBuf[2] |= (pSource->ucMsgBuf[2] & 0x07) << 5;

    pResult->ucMsgBuf[3]  = (pSource->ucMsgBuf[2] & 0x38) >> 3;//00xx x000

    //OPC
    pResult->ucMsgBuf[4]  = (pSource->ucMsgBuf[2] & 0xc0) >> 6;//0000 000x xx00 0000

    pResult->ucMsgBuf[4] |= (pSource->ucMsgBuf[3] & 0x01) << 2;

    pResult->ucMsgBuf[5]  = (pSource->ucMsgBuf[3] & 0xfe) >> 1;//0000 000x xxxx xxx0

    pResult->ucMsgBuf[5] |= (pSource->ucMsgBuf[4] & 0x01) << 7;

    pResult->ucMsgBuf[6]  = (pSource->ucMsgBuf[4] & 0x0e) >> 1;//0000 xxx0

    switch (pSource->ucMsgBuf[0]&0x0f)
    {
    case SIO_TUP&0x0f:
        //CIC:12->16
		
        pResult->ucMsgBuf[7]  = (pSource->ucMsgBuf[4] & 0xf0) >> 4; //0000 xxxx xxxx 0000
        pResult->ucMsgBuf[7] |= (pSource->ucMsgBuf[5] & 0x0f) << 4;
        pResult->ucMsgBuf[8]  = (pSource->ucMsgBuf[5] & 0xf0) >> 4; //xxxx 0000
#ifndef MARVELL_LINUX
		ucTmp = pResult->ucMsgBuf[7];
		pResult->ucMsgBuf[7] = pResult->ucMsgBuf[8];
		pResult->ucMsgBuf[8] = ucTmp;
#endif
        memcpy(&pResult->ucMsgBuf[9], &pSource->ucMsgBuf[6], pSource->wLength - 6);
        pResult->wLength = pSource->wLength + 3;
        break;
	case SIO_SNT&0x0f:
		pResult->ucMsgBuf[7]  = (pSource->ucMsgBuf[4] & 0xf0) >> 4; //xxxx 0000
        memcpy(&pResult->ucMsgBuf[8], &pSource->ucMsgBuf[5], pSource->wLength - 5);
		pResult->wLength = pSource->wLength + 3;
		break;
    default:
        //SLS:4->8
		
        pResult->ucMsgBuf[7]  = (pSource->ucMsgBuf[4] & 0xf0) >> 4; //xxxx 0000

        memcpy(&pResult->ucMsgBuf[8], &pSource->ucMsgBuf[5], pSource->wLength - 5);
#ifndef MARVELL_LINUX
		ucTmp = pResult->ucMsgBuf[8];
		pResult->ucMsgBuf[8] = pResult->ucMsgBuf[9];
		pResult->ucMsgBuf[9] = ucTmp;
#endif
        pResult->wLength = pSource->wLength + 3;
        break;
    }

    return TRUE;
}

void * time_thread(void *arg)
{

    struct timeval timeout;
   
	char szPcapPathName[MAX_PATH];
    char szPcapFileName[MAX_PATH];
    char szPathName[MAX_PATH];

    if(pMsuInfoPcapFile != NULL)
	{
       fclose(pMsuInfoPcapFile);
	   pMsuInfoPcapFile = NULL;
	}
    memset(szPcapPathName,0,MAX_PATH);
	memset(szPcapFileName,0,MAX_PATH);
	memset(szPathName,0,MAX_PATH);
	strcpy(szPathName,m_LogPath);
	
    char s_time[50];
	getdaytime(s_time);
    wsprintf(szPcapFileName, "/%s.pcap",s_time);
    strcpy(szPcapPathName,szPathName);
	strcat(szPcapPathName,szPcapFileName);
	pMsuInfoPcapFile = fopen(szPcapPathName,"wb");
    init_pcap_file(pMsuInfoPcapFile);


    while (1)
    {
        pthread_mutex_lock(&time_mut);

        if (!bRun)
        {
            pthread_mutex_unlock(&time_mut);
            break;
        }

        pthread_mutex_unlock(&time_mut);

        timeout_callback(NULL);
        //usleep(TIMER_PERIOD*1000/2);
        timeout.tv_sec = 0;
        timeout.tv_usec = TIMER_PERIOD * 1000 / 2;
        select(0, NULL, NULL, NULL, &timeout);
   
	
	
	}


    return (void *)0;
}

BOOL MakeRawMsuStr(WORD wLength, PUCHAR pMsuBuf, LPSTR lpStr)
{
    static char t[9];
    WORD w;
	UCHAR convert_ch = 0;
	UCHAR convert_ch2 = 0;
	BOOL bIsTupConvert = FALSE;
	BOOL bIsIsupConvert = FALSE;
	
#ifndef MARVELL_LINUX
	//tup CIC 字节顺序转换
	if (pMsuBuf[0] == 0x84 && wLength>=9)
	{
		convert_ch = pMsuBuf[8];
		convert_ch2 = pMsuBuf[7];
		bIsTupConvert = TRUE;
	}

	//ISUP CIC 字节顺序转换
	if (pMsuBuf[0] == 0x85 && wLength>=10)
	{
		convert_ch = pMsuBuf[9];
		convert_ch2 = pMsuBuf[8];
		bIsIsupConvert = TRUE;
	}
#endif
	
    for (w = 0; w < wLength; w++)
    {
		if (bIsTupConvert && (w==7 || w==8) )
		{
			if (w==7)
				wsprintf(t, " %02x", convert_ch);
			else
				wsprintf(t, " %02x", convert_ch2);
		}
		else if (bIsIsupConvert && (w==8 || w==9))
		{
			if (w==8)
				wsprintf(t, " %02x", convert_ch);
			else
				wsprintf(t, " %02x", convert_ch2);
		}
		else
			wsprintf(t, " %02x", pMsuBuf[w]);
        strcat(lpStr, t);
    }

    return TRUE;
}

BOOL MakeRawMsuStr2(WORD wLength, PUCHAR pMsuBuf, LPSTR lpStr)
{
    static char t[9];
    WORD w;
	
    for (w = 0; w < wLength; w++)
    {
        wsprintf(t, " %02x", pMsuBuf[w]);
        strcat(lpStr, t);
    }

    return TRUE;
}


WORD GetCicPcm(PUCHAR pucBuf)

{

    WORD wCic;



    wCic   = *((PWORD)pucBuf);

    return (wCic&0x0fe0) >> 5;

}



UCHAR GetCicTs(PUCHAR pucBuf)

{

    WORD wCic;



    wCic   = *((PWORD)pucBuf);

    return (UCHAR)(wCic&0x001f);

}


BOOL TranslateMsu(WORD wLength, PUCHAR pMsuBuf, LPSTR lpStr)
{
    WORD  w, w2, wCicPcm, wCicTs;
    char  t[100];
    PTUP_HEAD pTupHead;
    PSNT_HEAD pSntHead;
    PUCHAR  pU;
    UCHAR  u, r, m, len;
    char tt;
    UCHAR  ucMsgNum, ucSls;
    WORD  wV;
    wV = 0;
	
	PUCHAR	 p_convert_ch;
	UCHAR convert_ch;

	if ((Graphic_Flag == 1 && m_bShowDPCOPC) || (Graphic_Flag != 1 && m_bShowDPCOPC) )
    {
		//===>start fix "SC-4630 翻译过来的MSU消息里没有包含DPC、OPC信息 " by xzg 2010.7.2
		wsprintf(t, "DPC=%u.%u.%u OPC=%u.%u.%u ", pMsuBuf[3], pMsuBuf[2], pMsuBuf[1], pMsuBuf[6], pMsuBuf[5], pMsuBuf[4]);
		strcat(lpStr, t);
		//<===end fix "SC-4630 翻译过来的MSU消息里没有包含DPC、OPC信息 " by xzg 2010.7.2
	}
    switch (pMsuBuf[0] & 0x0f)
    {
    case SIO_SNM:

		if ( Graphic_Flag == 1 && Graphic_ShowSNM==false)
		{
			return FALSE;
		}
		else if(Graphic_Flag != 1 && m_ShowSNM==false)
        {
			return FALSE;
		}
        strcat(lpStr, "SNM ");

        for (w = 7; w < wLength; w++)
        {
            wsprintf(t, " %02x", pMsuBuf[w]);
            strcat(lpStr, t);
        }

        break;

    case SIO_SNT:
		if ( Graphic_Flag == 1 && Graphic_ShowSNT==false)
		{
			return FALSE;
		}
		else if(Graphic_Flag != 1 && m_ShowSNT==false)
        {
			return FALSE;
		}
        pSntHead = (PSNT_HEAD)pMsuBuf;

        w2 = (WORD)(pSntHead->ucLength >> 4);

        if (pSntHead->ucH1H0 == SNT_SLTM) wsprintf(t, "SNT SLC=%d SLTM len=%d:", pSntHead->ucSlc, w2);

        else if (pSntHead->ucH1H0 == SNT_SLTA) wsprintf(t, "SNT SLC=%d SLTA len=%d:", pSntHead->ucSlc, w2);

        else                                   wsprintf(t, "SNT");

        strcat(lpStr, t);

        if (pSntHead->ucH1H0 == SNT_SLTM || pSntHead->ucH1H0 == SNT_SLTA)

        {

            w2 = (WORD)(pSntHead->ucLength >> 4);

            for (w = 0; w < w2; w++)

            {

                wsprintf(t, " %02x", pSntHead->ucCode[w]);

                strcat(lpStr, t);
            }
        }

        break;


    case SIO_SCCP:

        strcat(lpStr, "SCCP ");

        for (w = 7; w < wLength; w++)

        {

            wsprintf(t, " %02x", pMsuBuf[w]);

            strcat(lpStr, t);

        }

        break;



    case SIO_TUP:

        pTupHead = (PTUP_HEAD) pMsuBuf;

        wCicPcm = GetCicPcm(&pMsuBuf[7]);

        wCicTs  = (WORD) GetCicTs(&pMsuBuf[7]);

        switch (pTupHead->ucH1H0)

        {

        case C_TUP_IAM: wsprintf(t,"TUP IAM  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_IAI: wsprintf(t,"TUP IAI  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_SAM: wsprintf(t,"TUP SAM  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_SAO: wsprintf(t,"TUP SAO  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_GSM: wsprintf(t,"TUP GSM  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_COT: wsprintf(t,"TUP COT  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_CCF: wsprintf(t,"TUP CCF  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_GRQ: wsprintf(t,"TUP GRQ  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_ACM: wsprintf(t,"TUP ACM  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_CHG: wsprintf(t,"TUP CHG  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_SEC: wsprintf(t,"TUP SEC  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_CGC: wsprintf(t,"TUP CGC  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_NNC: wsprintf(t,"TUP NNC  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_ADI: wsprintf(t,"TUP ADI  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_CFL: wsprintf(t,"TUP CFL  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_SSB: wsprintf(t,"TUP SSB  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_UNN: wsprintf(t,"TUP UNN  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_LOS: wsprintf(t,"TUP LOS  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_SST: wsprintf(t,"TUP SST  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_ACB: wsprintf(t,"TUP ACB  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_DPN: wsprintf(t,"TUP DPN  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_EUM: wsprintf(t,"TUP EUM  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_ANU: wsprintf(t,"TUP ANU  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_ANC: wsprintf(t,"TUP ANC  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_ANN: wsprintf(t,"TUP ANN  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_CBK: wsprintf(t,"TUP CBK  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_CLF: wsprintf(t,"TUP CLF  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_RAN: wsprintf(t,"TUP RAN  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_FOT: wsprintf(t,"TUP FOT  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_CCL: wsprintf(t,"TUP CCL  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_RLG: wsprintf(t,"TUP RLG  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_BLO: wsprintf(t,"TUP BLO  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_BLA: wsprintf(t,"TUP BLA  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_UBL: wsprintf(t,"TUP UBL  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_UBA: wsprintf(t,"TUP UBA  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_CCR: wsprintf(t,"TUP CCR  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_RSC: wsprintf(t,"TUP RSC  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_MGB: wsprintf(t,"TUP MGB  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_MBA: wsprintf(t,"TUP MBA  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_MGU: wsprintf(t,"TUP MGU  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_MUA: wsprintf(t,"TUP MUA  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_HGB: wsprintf(t,"TUP HGB  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_HBA: wsprintf(t,"TUP HBA  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_HGU: wsprintf(t,"TUP HGU  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_HUA: wsprintf(t,"TUP HUA  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_GRS: wsprintf(t,"TUP GRS  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_GRA: wsprintf(t,"TUP GRA  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_SGB: wsprintf(t,"TUP SGB  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_SBA: wsprintf(t,"TUP SBA  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_SGU: wsprintf(t,"TUP SGU  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_SUA: wsprintf(t,"TUP SUA  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_ACC: wsprintf(t,"TUP ACC  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_MPM: wsprintf(t,"TUP MPM  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_OPR: wsprintf(t,"TUP OPR  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_SLB: wsprintf(t,"TUP SLB  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_STB: wsprintf(t,"TUP STB  CIC=%d:%d",wCicPcm, wCicTs); break;

        case C_TUP_MAL: wsprintf(t,"TUP MAL  CIC=%d:%d",wCicPcm, wCicTs); break;



        default:  wsprintf(t,"TUP  CIC=%d:%d",wCicPcm, wCicTs); break;

        }

        strcat(lpStr, t);

        switch (pTupHead->ucH1H0)

        {

        case C_TUP_IAM:

        case C_TUP_IAI:

            pU = (PUCHAR) pMsuBuf + sizeof(TUP_HEAD);

            u = *pU;   pU++;

            w2 = *((PWORD)pU); pU += 2;
#ifdef CONVERTHIGHLOW
			p_convert_ch = (PUCHAR) &w2;
			convert_ch = p_convert_ch[0];
			p_convert_ch[0] = p_convert_ch[1];
			p_convert_ch[1] = convert_ch;
#endif

            wsprintf(t, " CAT=%02x MP=%04x Called=", u, w2);

            len = strlen(t);

            for (w = 0, w2 = (w2 & 0xf000) >> 12; w < w2; w++)

            {

                r = w % 2;

                m = w / 2;

				tt = ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

				if (tt >= 0 && tt <=9)
				{
					tt+=0x30;
				}
				else
				{
					tt+=0x57;
				}
				
				if (tt >= '0' && tt <= '9' ||  tt >= 'a' && tt <= 'f')
					t[len++] = tt;

            }

            t[len] = 0;

            strcat(lpStr, t);

            pU += (w2 + 1) / 2;



            if (pTupHead->ucH1H0 == C_TUP_IAI)

            {

                u = *pU; pU++;     //display 1st pointer octet

                wsprintf(t, " 1PO=%02x", u);

                strcat(lpStr, t);



                if ((u&0x1f) == 0x10)

                {

                    UCHAR u1st = *pU; pU++;     //display 1st pointer octet

                    wsprintf(t, " Caller=%02x,", u1st);

                    len = strlen(t);

                    for (w = 0, w2 = (u1st & 0xf0) >> 4; w < w2; w++)

                    {

                        r = w % 2;

                        m = w / 2;

						tt = ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

						if (tt >= 0 && tt <=9)
						{
							tt+=0x30;
						}
						else
						{
							tt+=0x57;
						}

                        if (tt >= '0' && tt <= '9' ||  tt >= 'a' && tt <= 'f')

                            t[len++] = tt;

                    }

                    t[len] = 0;

                    strcat(lpStr, t);

                    pU += (w2 + 1) / 2;

                }

                if (u&0x04)
                {
                    UCHAR u1st = *pU;
                    char tt;
                    pU++;
                    wsprintf(t, " CallerID=%02x,", u1st);
                    len = strlen(t);

                    for (w = 0, w2 = (u1st & 0xf0) >> 4; w < w2; w++)
                    {
                        r = w % 2;
                        m = w / 2;

 						tt = ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

						if (tt >= 0 && tt <=9)
						{
							tt+=0x30;
						}
						else
						{
							tt+=0x57;
						}

                        if (tt >= '0' && tt <= '9' ||  tt >= 'a' && tt <= 'f')
                            t[len++] = tt;
                    }

                    t[len] = 0;

                    strcat(lpStr, t);
                    pU += (w2 + 1) / 2;
                }

                if (u & 0x20)
                {
                    UCHAR ucOriCalleeIDFlag = *pU;
                    char tt;
                    pU++;
                    wsprintf(t, " OriginalCallerID=%02x,", ucOriCalleeIDFlag);
                    len = strlen(t);

                    for (w = 0, w2 = (ucOriCalleeIDFlag & 0xf0) >> 4; w < w2; w++)
                    {
                        r = w % 2;
                        m = w / 2;
						tt = ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

						if (tt >= 0 && tt <=9)
						{
							tt+=0x30;
						}
						else
						{
							tt+=0x57;
						}

                        if (tt >= '0' && tt <= '9' ||  tt >= 'a' && tt <= 'f')
                            t[len++] = tt;
                    }

                    t[len] = 0;

                    strcat(lpStr, t);
                    pU += (w2 + 1) / 2;
                }


            }

            break;
		//+++START+++added by ym for DS-36141 Q22：信令消息的解析，比如GSM消息中的号码需要解析 2015/5/14
		case C_TUP_GSM:
			pU = (PUCHAR)pMsuBuf + sizeof(TUP_HEAD);
			u = *pU;   pU++;
			wsprintf(t, " RSPT=%02x", u);
			strcat(lpStr, t);
			//主叫用户类别
			if ((u & 0x01) == 0x01)
			{
				UCHAR u1st = *pU; pU++;     //display 主叫用户类别
				wsprintf(t, " CAT=%02x", u1st);
				strcat(lpStr, t);
			}
			//主叫用户线标识
			if ((u & 0x02) == 0x02)
			{
				UCHAR u1st = *pU; pU++;     //display 1st pointer octet

				wsprintf(t, " Caller=%02x,", u1st);

				len = strlen(t);

				for (w = 0, w2 = (u1st & 0xf0) >> 4; w < w2; w++)
				{

					r = w % 2;

					m = w / 2;

					tt = ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

					if (tt >= 0 && tt <=9)
					{
						tt+=0x30;
					}
					else
					{
						tt+=0x57;
					}

					if (tt >= '0' && tt <= '9' ||  tt >= 'a' && tt <= 'f')

						t[len++] = tt;

				}

				t[len] = 0;

				strcat(lpStr, t);

				pU += (w2 + 1) / 2;
			}
			//来话中继和转接交换局标识
			if ((u & 0x04) == 0x04)
			{
				UCHAR u1st = *pU; pU++;     //display 1st pointer octet

				wsprintf(t, " Exchange=%02x,", u1st);

				len = strlen(t);

				for (w = 0, w2 = (u1st & 0xf0) >> 4; w < w2; w++)
				{

					r = w % 2;

					m = w / 2;

					tt = ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

					if (tt >= 0 && tt <=9)
					{
						tt+=0x30;
					}
					else
					{
						tt+=0x57;
					}

					if (tt >= '0' && tt <= '9' ||  tt >= 'a' && tt <= 'f')

						t[len++] = tt;

				}

				t[len] = 0;

				strcat(lpStr, t);

				pU += (w2 + 1) / 2;

				u1st = *pU; pU++;     //display 1st pointer octet

				wsprintf(t, " Incoming Trunk=%02x,", u1st);

				len = strlen(t);

				for (w = 0, w2 = (u1st & 0xf0) >> 4; w < w2; w++)
				{

					r = w % 2;

					m = w / 2;

					tt = ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

					if (tt >= 0 && tt <=9)
					{
						tt+=0x30;
					}
					else
					{
						tt+=0x57;
					}

					if (tt >= '0' && tt <= '9' ||  tt >= 'a' && tt <= 'f')

						t[len++] = tt;

				}

				t[len] = 0;

				strcat(lpStr, t);

				pU += (w2 + 1) / 2;

			}
			//来话中继和转接交换局标识
			if ((u & 0x08) == 0x08)
			{
				UCHAR ucOriCalleeIDFlag = *pU;
				char tt;
				pU++;
				wsprintf(t, " OriginalCallerID=%02x,", ucOriCalleeIDFlag);
				len = strlen(t);

				for (w = 0, w2 = (ucOriCalleeIDFlag & 0xf0) >> 4; w < w2; w++)
				{
					r = w % 2;
					m = w / 2;
					tt = ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

					if (tt >= 0 && tt <=9)
					{
						tt+=0x30;
					}
					else
					{
						tt+=0x57;
					}


					if (tt >= '0' && tt <= '9' ||  tt >= 'a' && tt <= 'f')
						t[len++] = tt;
				}

				t[len] = 0;

				strcat(lpStr, t);
				pU += (w2 + 1) / 2;
			}
			break;
		//+++END+++added by ym for DS-36141 Q22：信令消息的解析，比如GSM消息中的号码需要解析 2015/5/14
        case C_TUP_GRS:

        case C_TUP_GRA:

        case C_TUP_MGB:

        case C_TUP_MBA:

        case C_TUP_MGU:

        case C_TUP_MUA:

        case C_TUP_HGB:

        case C_TUP_HBA:

        case C_TUP_HGU:

        case C_TUP_HUA:

        case C_TUP_SGB:

        case C_TUP_SBA:

        case C_TUP_SGU:

        case C_TUP_SUA:

            pU = (PUCHAR) pMsuBuf + sizeof(TUP_HEAD);

            len = *pU;

            pU++;

            wsprintf(t, " Range=%02x", len);

            strcat(lpStr, t);

            if (len != 0 && pTupHead->ucH1H0 != C_TUP_GRS)

            {

                strcat(lpStr, " State=");

                len = (len + 1) / 8 + (((len + 1) % 8 == 0) ? 0 : 1);

                for (r = 0; r < len; r++)

                {

                    wsprintf(t, "%02x ", pU[r]);

                    strcat(lpStr, t);

                }

            }

            break;



        default:

            for (w = 10; w < wLength; w++)

            {

                wsprintf(t, " %02x", pMsuBuf[w]);

                strcat(lpStr, t);

            }

            break;

        }

        break;



    case SIO_ISUP:

        ucSls  = pMsuBuf[7];
        ucMsgNum = pMsuBuf[10];
        wCicPcm = GetCicPcm(&pMsuBuf[8]);
        wCicTs  = (WORD) GetCicTs(&pMsuBuf[8]);

        switch (ucMsgNum)
        {
        case C_ISUP_IAM : wsprintf(t,"ISUP IAM   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_SAM : wsprintf(t,"ISUP SAM   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_INR : wsprintf(t,"ISUP INR   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_INF : wsprintf(t,"ISUP INF   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_COT : wsprintf(t,"ISUP COT   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_ACM : wsprintf(t,"ISUP ACM   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_CON : wsprintf(t,"ISUP CON   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_FOT : wsprintf(t,"ISUP FOT   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_ANM : wsprintf(t,"ISUP ANM   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_REL : wsprintf(t,"ISUP REL   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_SUS : wsprintf(t,"ISUP SUS   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_RES : wsprintf(t,"ISUP RES   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_RLC : wsprintf(t,"ISUP RLC   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_CCR : wsprintf(t,"ISUP CCR   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_RSC : wsprintf(t,"ISUP RSC   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_BLO : wsprintf(t,"ISUP BLO   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_UBL : wsprintf(t,"ISUP UBL   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_BLA : wsprintf(t,"ISUP BLA   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_UBA : wsprintf(t,"ISUP UBA   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_GRS : wsprintf(t,"ISUP GRS   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_CGB : wsprintf(t,"ISUP CGB   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_CGU : wsprintf(t,"ISUP CGU   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_CGBA: wsprintf(t,"ISUP CGBA  SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_CGUA: wsprintf(t,"ISUP CGUA  SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_CMRJ: wsprintf(t,"ISUP CMRJ  SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_CMC : wsprintf(t,"ISUP CMC   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_CMR : wsprintf(t,"ISUP CMR   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_FAR : wsprintf(t,"ISUP FAR   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_FAA : wsprintf(t,"ISUP FAA   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_FRJ : wsprintf(t,"ISUP FRJ   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_LBA : wsprintf(t,"ISUP LBA   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_DRS : wsprintf(t,"ISUP DRS   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_PAM : wsprintf(t,"ISUP PAM   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_GRA : wsprintf(t,"ISUP GRA   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_CQM : wsprintf(t,"ISUP CQM   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_CQR : wsprintf(t,"ISUP CQR   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_CPG : wsprintf(t,"ISUP CPG   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_UUI : wsprintf(t,"ISUP UUI   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_UCIC: wsprintf(t,"ISUP UCIC  SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_CFN : wsprintf(t,"ISUP CFN   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_OLM : wsprintf(t,"ISUP OLM   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_CHG : wsprintf(t,"ISUP CHG   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_NRM : wsprintf(t,"ISUP NRM   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_FAC : wsprintf(t,"ISUP FAC   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_UPT : wsprintf(t,"ISUP UPT   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_UPA : wsprintf(t,"ISUP UPA   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_IDM : wsprintf(t,"ISUP IDM   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_IDR : wsprintf(t,"ISUP IDR   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_SGM : wsprintf(t,"ISUP SGM   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_LPP : wsprintf(t,"ISUP LPP   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_TLS : wsprintf(t,"ISUP TLS   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        case C_ISUP_MPM : wsprintf(t,"ISUP MPM   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;

        default:   wsprintf(t,"ISUP  SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        }

        strcat(lpStr, t);

        pU = pMsuBuf + 11;
        wV += 11;

        switch (ucMsgNum)
        {
        case C_ISUP_IAM :
            u  = *pU;   //接续性质指示码
            pU++; wV++;

            if (wV >= wLength)break;

            w  = *(PWORD)pU; //前向呼叫指示码
#ifdef CONVERTHIGHLOW
			p_convert_ch = (PUCHAR) &w;
			convert_ch = p_convert_ch[0];
			p_convert_ch[0] = p_convert_ch[1];
			p_convert_ch[1] = convert_ch;
#endif

            pU += 2; wV += 2;

            r  = *pU;   //主叫用户类别

            pU++; wV++;

            if (wV >= wLength)break;

            m  = *pU;   //传输媒介要求

            wsprintf(t, " NOCI=%02x, FCI=%04x, CAT=%02x, TMR=%02x,", u, w, r, m);

            strcat(lpStr, t);

            pU += 3; wV += 3;

            w = *pU;   //被叫号码段长度

			if (w > 2)
			{
            pU++; wV++;

            if (wV >= wLength)break;

            u = *pU;   //地址性质指示码

            pU++; wV++;

            if (wV >= wLength)break;

            r = *pU;   //号码计划

			wsprintf(t, " Called=%02x %02x, ", r, u);
/*#ifdef CONVERTHIGHLOW
			wsprintf(t, " Called=%02x %02x, ", r, u);
#else
            wsprintf(t, " Called=%02x %02x, ", u, r);
#endif*/

            pU++; 
	     wsprintf(t, " Called=%02x %02x, ", r, u);
		 
	     wV++;
            if (wV >= wLength)break;

            len = strlen(t);

            w -= 2;    //减去头上两个字节

            if (u & 0x80)
            {
                w = w * 2 - 1;
            }
            else
            {
                w = w * 2;
            }

			if (w > 50) //异常消息！
			{
				break;
			}

            for (u = 0; u < w; u++)
            {
                r = u % 2;
                m = u / 2;
				tt = ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

				if (tt >= 0 && tt <=9)
				{
					tt+=0x30;
				}
				else
				{
					tt+=0x57;
				}

		   if (tt >= '0' && tt <= '9' ||  tt >= 'a' && tt <= 'f')
			t[len++] = tt;
            }

            t[len] = 0;

            
				strcat(lpStr, t);
			}
			else
			{
				//rcv error msu
				strcat(lpStr, ",CalledID Len Error:");
				for(int  cid= 0; cid <= w; cid++) 
				{
					wsprintf(t, " %02x", *(pU+cid));
					strcat(lpStr, t);
				}
				pU++; wV++;
			}
            pU += (w + 1) / 2; wV += (w + 1) / 2;

            //取主叫号码,若非主叫号码就简单打印出

            while ((*pU) && (wV < wLength))
            {
                if (*pU == C_ISUP_PARAM_CGPN)
                {
                    pU++; wV++;

                    if (wV >= wLength)break;

                    w = *pU; //主叫号码部分长度

                    pU++; wV++;

                    if (wV >= wLength)break;

                    u = *pU; //地址性质指示码

                    pU++; wV++;

                    if (wV >= wLength)break;

                    r = *pU; //号码计划

					wsprintf(t, ", Caller=%02x %02x, ", r, u);

/*#ifdef CONVERTHIGHLOW
					wsprintf(t, ", Caller=%02x %02x, ", r, u);
#else
                    wsprintf(t, ", Caller=%02x %02x, ", u, r);
#endif*/

                    w -= 2;  //减去头上两个字节

                    if (u & 0x80)
                    {
                        w = 2 * w - 1;
                    }
                    else
                    {
                        w = 2 * w;
                    }

                    pU++; wV++;

                    if (wV >= wLength)break;

                    len = strlen(t);

					if (w > 50) //异常消息！
					{
						break;
					}

                    for (u = 0; u < w; u++)
                    {
                        r = u % 2;
                        m = u / 2;
						tt = ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

						if (tt >= 0 && tt <=9)
						{
							tt+=0x30;
						}
						else
						{
							tt+=0x57;
						}

			    if (tt >= '0' && tt <= '9' ||  tt >= 'a' && tt <= 'f')
				 t[len++] = tt;
                    }
                    t[len] = 0;

                    strcat(lpStr, t);
                    pU += (w + 1) / 2; wV += (w + 1) / 2;
                }
                else
                {
                    u = *pU; //参数
                    pU++; wV++;

                    if (wV >= wLength)break;

                    w = *pU; //长度

                    pU++; wV++;

                    if (wV >= wLength)break;

                    wsprintf(t, ", PARAM(%02x)=", u);

                    strcat(lpStr, t);

					if (w > 50) //异常消息！
					{
						break;
					}

                    for (u = 0; u < w; u++)
                    {
                        wsprintf(t, " %02x", *pU);
                        pU++; wV++;

                        if (wV >= wLength)break;

                        strcat(lpStr, t);
                    }
                }
            }

            break;

        case C_ISUP_SAM :
            u = *pU;
            pU += u; wV += u;
            w = *pU;     //后续号码的长度
            pU++; wV++;
            u = *pU;     //奇偶
            wsprintf(t, "Back Number=");
            pU++; wV++;
            len = strlen(t);
            w--;      //减去头上一个字节

            if (u & 0x80)
            {
                w = 2 * w - 1;
            }
            else
            {
                w = 2 * w;
            }

			if (w > 50) //异常消息！
			{
				break;
			}

            for (u = 0; u < w; u++)
            {
                r = u % 2;
                m = u / 2;
                t[len++] = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);
            }

            t[len] = 0;

            strcat(lpStr, t);
            strcat(lpStr, ", Back Data:");
            pU += (w + 1) / 2; wV += (w + 1) / 2;

			if (wV >= wLength)break;
            wV = wLength - wV; //打印出余下部分数据

            for (w = 0; w < wV; w++)
            {
                wsprintf(t, " %02x", *pU);
                pU++;
                strcat(lpStr, t);
            }

            break;

        case C_ISUP_ACM :
            w = *(PWORD)pU;     //后向呼叫指示码
#ifdef CONVERTHIGHLOW
			p_convert_ch = (PUCHAR) &w;
			convert_ch = p_convert_ch[0];
			p_convert_ch[0] = p_convert_ch[1];
			p_convert_ch[1] = convert_ch;
#endif
            wsprintf(t, " BCI=%04x, Back Data:", w);
            strcat(lpStr, t);
            pU += 2; wV += 2;
			if (wV >= wLength)break;
            wV = wLength - wV; //打印出余下部分数据

            for (w = 0; w < wV; w++)
            {
                wsprintf(t, " %02x", *pU);
                pU++;
                strcat(lpStr, t);
            }

            break;

        case C_ISUP_CPG :
            u = *pU;   //事件信息
            wsprintf(t, " EI=%02x, Back Data:", u);
            strcat(lpStr, t);
            pU++; wV++;
			if (wV >= wLength)break;
            wV = wLength - wV;  //打印出余下部分数据

            for (w = 0; w < wV; w++)
            {
                wsprintf(t, " %02x", *pU);
                pU++;
                strcat(lpStr, t);
            }

            break;

        case C_ISUP_INR :
            w = *(PWORD)pU;  //信息请求指示码
#ifdef CONVERTHIGHLOW
			p_convert_ch = (PUCHAR) &w;
			convert_ch = p_convert_ch[0];
			p_convert_ch[0] = p_convert_ch[1];
			p_convert_ch[1] = convert_ch;
#endif
            wsprintf(t, " IRI=%04x, Back Data:", w);
            strcat(lpStr, t);
            pU += 2; wV += 2;
			if (wV >= wLength)break;
            wV = wLength - wV; //打印出余下部分数据

            for (w = 0; w < wV; w++)
            {
                wsprintf(t, " %02x", *pU);
                pU++;
                strcat(lpStr, t);
            }

            break;

        case C_ISUP_INF :
            w = *(PWORD)pU;  //信息指示码
#ifdef CONVERTHIGHLOW
			p_convert_ch = (PUCHAR) &w;
			convert_ch = p_convert_ch[0];
			p_convert_ch[0] = p_convert_ch[1];
			p_convert_ch[1] = convert_ch;
#endif
            wsprintf(t, " II=%04x, Back Data:", w);
            strcat(lpStr, t);
            pU += 2; wV += 2;
			if (wV >= wLength)break;
            wV = wLength - wV; //打印出余下部分数据

            for (w = 0; w < wV; w++)
            {
                wsprintf(t, " %02x", *pU);
                pU++;
                strcat(lpStr, t);
            }

            break;

        case C_ISUP_CON :
            w = *(PWORD)pU;
#ifdef CONVERTHIGHLOW
			p_convert_ch = (PUCHAR) &w;
			convert_ch = p_convert_ch[0];
			p_convert_ch[0] = p_convert_ch[1];
			p_convert_ch[1] = convert_ch;
#endif
            wsprintf(t, " BCI=%04x, Back Data:", w);
            strcat(lpStr, t);
            pU += 2; wV += 2;
			if (wV >= wLength)break;
            wV = wLength - wV; //打印出余下部分数据

            for (w = 0; w < wV; w++)
            {
                wsprintf(t, " %02x", *pU);
                pU++;
                strcat(lpStr, t);
            }

            break;

        case C_ISUP_UUI :
            u = *pU;
            pU += u; wV += u;
            u = *pU;
            pU++; wV++;
            strcat(lpStr, " UTUINF="); //用户至用户信息

            for (r = 0; r < u; r++)
            {
                wsprintf(t, " %02x", *pU);
                pU++; wV++;
                strcat(lpStr, t);
            }

            strcat(lpStr, ", Back Data:");

			if (wV >= wLength)break;
            wV = wLength - wV; //打印出余下部分数据

            for (w = 0; w < wV; w++)
            {
                wsprintf(t, " %02x", *pU);
                pU++;
                strcat(lpStr, t);
            }

            break;

        case C_ISUP_REL :
            u = *pU;
            pU += u; wV += u;
            u = *pU; //原因指示码部分长度
            pU++; wV++;
            strcat(lpStr, " Reason code:");

            for (w = 0; w < u; w++)
            {
                wsprintf(t, " %02x", *pU);
                pU++; wV++;
                strcat(lpStr, t);
            }

            strcat(lpStr, ", Back Data:");

			if (wV >= wLength)break;
            wV = wLength - wV; //打印出余下部分数据

            for (w = 0; w < wV; w++)
            {
                wsprintf(t, " %02x", *pU);
                pU++;
                strcat(lpStr, t);
            }

            break;

            //Group Msg
        case C_ISUP_CQR :
            u = *pU;   //范围和状态部分指针
            pU += u;
            u = *pU;   //范围和状态部分的长度
            pU++;
            u = *pU;   //范围部分数据
            wsprintf(t, " Range=%02x, Circuit state indication=", u);
            strcat(lpStr, t);
            pU++;
            u = *pU;   //电路状态指示码的长度
            pU++;

            for (r = 0; r < u; r++)
            {
                wsprintf(t, " %02x", *pU);
                pU++;
                strcat(lpStr, t);
            }

            break;

        case C_ISUP_GRA :
            u = *pU;   //范围和状态位置指针
            pU += u;
            u = *pU;   //范围和状态段的长度
            pU++;
            r = *pU;   //范围
            wsprintf(t, " Range=%02x, State=", r);
            strcat(lpStr, t);
            pU++;
            u--;

            for (r = 0; r < u; r++)
            {
                wsprintf(t, " %02x", *pU);
                pU++;
                strcat(lpStr, t);
            }

            break;

        case C_ISUP_CGB :
        case C_ISUP_CGU :
        case C_ISUP_CGBA:
        case C_ISUP_CGUA:
            u = *pU;   //电路群监视消息类型指示码
            wsprintf(t, " Interdiction type=%02x", u);
            strcat(lpStr, t);
            pU++;
            u = *pU;   //范围和状态指针
            pU += u;
            u = *pU;   //范围和状态段长度
            pU++;
            r = *pU;   //范围
            wsprintf(t, " Range=%02x, State=", r);
            strcat(lpStr, t);
            pU++;
            u--;

            for (r = 0; r < u; r++)
            {
                wsprintf(t, " %02x", *pU);
                pU++;
                strcat(lpStr, t);
            }

            break;

        case C_ISUP_GRS :
        case C_ISUP_CQM :
            pU += 2;
            u  = *pU;
            wsprintf(t, " Range=%02x", u);
            strcat(lpStr, t);
            break;

        default:

            for (w = 11; w < wLength; w++)
            {
                wsprintf(t, " %02x", pMsuBuf[w]);
                strcat(lpStr, t);
            }

            break;
        }

        break;



    case SIO_DUP1:

        strcat(lpStr, "DUP1 ");

        for (w = 7; w < wLength; w++)

        {

            wsprintf(t, " %02x", pMsuBuf[w]);

            strcat(lpStr, t);

        }

        break;



    case SIO_DUP2:

        strcat(lpStr, "DUP2 ");

        for (w = 7; w < wLength; w++)

        {

            wsprintf(t, " %02x", pMsuBuf[w]);

            strcat(lpStr, t);

        }

        break;



    default:

        strcat(lpStr, " ");

        for (w = 0; w < wLength; w++)

        {

            wsprintf(t, " %02x", pMsuBuf[w]);

            strcat(lpStr, t);

        }

        break;

    }

    return TRUE;

}

int timeout_callback(void *data)
{
    int    k;
    time_t t0, t;
    WORD   wLength, wDataLen;
    UCHAR   uc, i, ucType, *pMsuBuf, ucPara;
    time_t   tnow, day, hour, minute, second;
    //char   szCurTime[50];
    char   s[100], s1[100];
    char   scn[100], s1cn[100];
    static BOOL  bResult;
    static int  nTxMsuItem = 0, nRcvMsuItem = 0, nLogItem = 0;
    static DWORD dwTimerCnt = 0L, dwTxMsuCnt = 0L, dwRcvMsuCnt = 0L;
	int offset = 0;
	struct sysinfo info;
    //static int  looptimes;
   
    UCHAR   ucOriginal[900];
	WORD    ucJ;
    MSUINFO_HEAD MsuInfoHead;

    PSS7LINK pOld, pNew;
    PMTP2_STATUS pMtp2Status;
    PL3CMD   pL3Cmd;
	TCP_MSG  TcpMsg;
    PTCP_MSG  pTcpMsg = &TcpMsg;
    PMSU   pMsu;
    MSU             TempMsu;
    PMSU            pTempMsu = &TempMsu;
	UCHAR convert_ch;
	char szKey[100];
	char szWriteValue[100];

    time(&tnow);
   //strtime(szCurTime);
    //strftime(szCurTime,sizeof(szCurTime),"%y/%m/%d %H:%M:%S",localtime(&tnow));
         
	static struct tm* system_time;
	struct timeval valtime;
	gettimeofday(&valtime, NULL);
	//long sec = valtime.tv_sec + (g_nNTPZone-1200)*36;
	//system_time = gmtime(&sec);
	system_time = localtime(&valtime.tv_sec);
	if(FALSE == m_bWritePrimaryMSU)
	{
		m_WriteToFile = TRUE;
		m_bWritePrimaryMSU = TRUE;
		memset(&OldSysTime,0,sizeof(OldSysTime));
		system("cp /usr/local/apache/htdocs/Config/MsuDecode.exe /var/log/ss7log");
	}
    
	if (m_WriteToFile && 0 == OldSysTime.tm_year)
    	{
			if (pMsuInfoFile != NULL)
			{
					fclose(pMsuInfoFile);
					pMsuInfoFile = NULL;
			}
			//+++ END +++ added by yxh for Ss7Monitor write msu bug, 2004.04.21
			if (!Deal_msu_file(system_time, pMsuInfoFile, &dwCurBlockSize, &OldSysTime))
			{
				char szDbg[50];
					sprintf(szDbg,"open msu_file failed \n");
					debug_print(LOG_ERR,szDbg);
			}
		}
		dwSaveMsuInfoCnt++;
		dwTimerCnt += TIMER_PERIOD;
		if(dwTimerCnt%TIMER_PERIOD != 0)
			dwTimerCnt = 0;
		
		static WORD OldMinute = 60;
		if (OldMinute != system_time->tm_min && system_time->tm_min % 10 == 0) //靠靠靠靠靠靠靠靠靠
		{
				dwCurBlockSize = 0;
				OldMinute = system_time->tm_min;
		}

// if(pSrvrInforvrInfo->bDblGtwy && pSrvrInfo->ucState == SS_MASTER)
//  EnableWindow("m_GwSwitch",TRUE);
// else
//  EnableWindow("m_GwSwitch",FALSE);

    //update list of SS7 PCM link
    for (k = 0; k < pSrvrInfo->nMaxSs7Link; k++)
    {
        pOld = &OldSs7LinkInfo[k];
        pNew = pSs7LinkInfo + k;

        if (pOld->dwSendMsuCnt != pNew->dwSendMsuCnt)
        {
            pOld->dwSendMsuCnt = pNew->dwSendMsuCnt;
			sprintf(szStr,"%d",pOld->dwSendMsuCnt);
			if ( 1 == Graphic_Flag )
			{
				SetItemText(Ss7PcmList,nLnkItemNo[k],ITEM_L2TxMsuCnt,szStr);
			}
			sprintf(szKey,"SendMsu%d",k);
			WritePrivateProfileString("LINKSET",szKey,szStr,strPathFile);
//   gtk_clist_set_text(m_Ss7PcmList, nLnkItemNo[k], ITEM_L2TxMsuCnt, _itoa(pOld->dwSendMsuCnt,szStr,10));
            //Display(PCM_LIST, nLnkItemNo[k], ITEM_L2TxMsuCnt, _itoa(pOld->dwSendMsuCnt,szStr,10));
        }

        if (pOld->dwRcvMsuCnt != pNew->dwRcvMsuCnt)
        {
            pOld->dwRcvMsuCnt = pNew->dwRcvMsuCnt;
	
			sprintf(szStr,"%d",pOld->dwRcvMsuCnt);
			if ( 1 == Graphic_Flag )
			{
				SetItemText(Ss7PcmList,nLnkItemNo[k], ITEM_L2RcvMsuCnt,szStr);
			}
			sprintf(szKey,"RecvMsu%d",k);
			WritePrivateProfileString("LINKSET",szKey,szStr,strPathFile);
//   gtk_clist_set_text(m_Ss7PcmList, nLnkItemNo[k], ITEM_L2RcvMsuCnt, _itoa(pOld->dwRcvMsuCnt,szStr,10));
            //Display(PCM_LIST, nLnkItemNo[k], ITEM_L2RcvMsuCnt, _itoa(pOld->dwRcvMsuCnt,szStr,10));
        }

        if (pOld->dwRcvChoMsuCnt != pNew->dwRcvChoMsuCnt)
        {
            pOld->dwRcvChoMsuCnt = pNew->dwRcvChoMsuCnt;
	
			sprintf(szStr,"%d",pOld->dwRcvChoMsuCnt);
			if ( 1 == Graphic_Flag )
			{
				SetItemText(Ss7PcmList,nLnkItemNo[k], ITEM_L2RcvChoMsuCnt,szStr);
			}
			sprintf(szKey,"RcvChoMsu%d",k);
			WritePrivateProfileString("LINKSET",szKey,szStr,strPathFile);
//   gtk_clist_set_text(m_Ss7PcmList, nLnkItemNo[k], ITEM_L2RcvChoMsuCnt, _itoa(pOld->dwRcvChoMsuCnt,szStr,10));
            //Display(PCM_LIST, nLnkItemNo[k], ITEM_L2RcvChoMsuCnt, _itoa(pOld->dwRcvChoMsuCnt,szStr,10));
        }


        if (pNew->bActive)
        {
			
            if (pOld->ucLinkSync != pNew->ucLinkSync)
            {
                pOld->ucLinkSync = pNew->ucLinkSync;

                if (pOld->ucLinkSync)
                {
                    wsprintf(szStr, "LinkNo[%u] DisSync and SendMsuCount[%u]", k, pOld->dwSendMsuCnt);
                    //gtk_clist_set_text(m_Ss7PcmList, nLnkItemNo[k], ITEM_LinkSync, "DisSync"); 
				    //Display(PCM_LIST, nLnkItemNo[k], ITEM_LinkSync, _itoa(pOld->dwSendMsuCnt,szStr,10));
                    if ( 1 == Graphic_Flag )
					{
						SetItemText(Ss7PcmList,nLnkItemNo[k], ITEM_LinkSync, IDS_ASync);
					}
					Display(PCM_LIST, nLnkItemNo[k], ITEM_LinkSync, szStr);
					sprintf(szKey,"LinkSync%d",k);
					WritePrivateProfileString("LINKSET",szKey,IDS_ASync,strPathFile);
                }
                else
                {
                    //gtk_clist_set_text(m_Ss7PcmList, nLnkItemNo[k], ITEM_LinkSync, "Sync");
                    wsprintf(szStr, "LinkNo[%u] Sync and SendMsuCount[%u]", k, pOld->dwSendMsuCnt);
                    //Display(PCM_LIST, nLnkItemNo[k], ITEM_LinkSync, _itoa(pOld->dwSendMsuCnt,szStr,10));
                    if ( 1 == Graphic_Flag )
					{
						SetItemText(Ss7PcmList,nLnkItemNo[k], ITEM_LinkSync, IDS_Sync);
					}
					Display(PCM_LIST, nLnkItemNo[k], ITEM_LinkSync, szStr);
					sprintf(szKey,"LinkSync%d",k);
					WritePrivateProfileString("LINKSET",szKey,IDS_Sync,strPathFile);
                }
            }
			if(!pNew->ucLinkSync)
			{
				sprintf(szKey,"LinkSync%d",k);
				WritePrivateProfileString("LINKSET",szKey,IDS_Sync,strPathFile);
			}
        }
    }
	fWriteCfg(szStrPath,strPathFile);

#if 0
    if (looptimes++ == 100)
    {
        *((int*)0) = 1000; //SIGSEGV
    }

#endif

 
#if 1

    if (dwTimerCnt % 500L == 0L)
    {
        for (uc = 0; uc < pSrvrInfo->ucMaxClient; uc++)
        {
            if ((pClient + uc)->bActive)
            {
                m_now_client_status[uc] = 1;

                if (m_now_client_status[uc] != m_old_client_status[uc])
                {
                    wsprintf(szStr, "Client[%u] Connected", uc);
					if ( 1 == Graphic_Flag )
					{
						SetItemText(ClientList,uc, ITEM_ClientNetWork, "Connected");
                    }
                    Display(CLIENT_LIST, uc, 2, szStr);
					sprintf(szKey,"ClientStatus%d",uc);
					WritePrivateProfileString("CLIENT",szKey,"Connected",strPathFile);
                    m_old_client_status[uc] = 1;
                }


            }
            else
            {
                m_now_client_status[uc] = 0;

                if (m_now_client_status[uc] != m_old_client_status[uc])
                {
                    wsprintf(szStr, "Client[%u] DisConnected", uc);
					if ( 1 == Graphic_Flag )
					{
						SetItemText(ClientList,uc, ITEM_ClientNetWork, "DisConnected");
                    }
					Display(CLIENT_LIST, uc, 2, szStr);
					sprintf(szKey,"ClientStatus%d",uc);
					WritePrivateProfileString("CLIENT",szKey,"DisConnected",strPathFile);
                    m_old_client_status[uc] = 0;
                }
            }
        }



        for (k = 0; k < pSrvrInfo->nMaxSs7Link; k++)
        {
            if (OldSs7LinkInfo[k].bActive != (pSs7LinkInfo + k)->bActive)
            {
                OldSs7LinkInfo[k].bActive = (pSs7LinkInfo + k)->bActive;

                if ((pSs7LinkInfo + k)->bActive)
               	{//     gtk_clist_set_text(m_Ss7PcmList, nLnkItemNo[k], ITEM_NetWork, "Connect");
                    Display(PCM_LIST, nLnkItemNo[k], ITEM_NetWork, "Connected");
					sprintf(szKey,"NetStatus%d",k);
					WritePrivateProfileString("LINKSET",szKey,"Connected",strPathFile);
					if ( 1 == Graphic_Flag )
					{
						SetItemText(Ss7PcmList,nLnkItemNo[k], ITEM_NetWork,"Connected");
					}
				}
				else
                {
                    //     gtk_clist_set_text(m_Ss7PcmList, nLnkItemNo[k], ITEM_NetWork, "");
                    Display(PCM_LIST, nLnkItemNo[k], ITEM_NetWork, "");
					sprintf(szKey,"NetStatus%d",k);
					WritePrivateProfileString("LINKSET",szKey,"",strPathFile);
					if ( 1 == Graphic_Flag )
					{
						SetItemText(Ss7PcmList,nLnkItemNo[k], ITEM_NetWork, "");
                    }
					OldSs7LinkInfo[k].ucLinkSync = 0xff;
                    //     gtk_clist_set_text(m_Ss7PcmList, nLnkItemNo[k], ITEM_LinkSync, "");
                    Display(PCM_LIST, nLnkItemNo[k], ITEM_LinkSync, "");
					sprintf(szKey,"LinkSync%d",k);
					WritePrivateProfileString("LINKSET",szKey,"",strPathFile);
					if ( 1 == Graphic_Flag )
					{
						SetItemText(Ss7PcmList,nLnkItemNo[k], ITEM_LinkSync, "");
					}
                }

                memset(&OldMtp2Status[k], 0, sizeof(MTP2_STATUS));

                time(&PcmStatusStartTime[k]);
				PcmStatusStartTimeCount[k] = 0;
				g_dwTmpTimeCount[k] = 0;
				sysinfo(&info);
				g_nUptime[k] = info.uptime;
            }
			if (dwTimerCnt % 2000L == 0L)
			{
				PcmStatusStartTimeCount[k]++;
				g_dwTmpTimeCount[k]++;
				if(g_dwTmpTimeCount[k] % 600L == 0L)
				{//每隔10分钟修正一次链路状态时间
					sysinfo(&info);
					offset = (info.uptime - g_nUptime[k]) - 600;
					PcmStatusStartTimeCount[k] += offset;
					g_nUptime[k] = info.uptime;
				}
			}
            //t0 = tnow - PcmStatusStartTime[k];
            //使用计数的方法来计算运行时间
            t0 = PcmStatusStartTimeCount[k];

            day    = t0 / 86400;  t = t0 % 86400;
            hour   = t  / 3600;   t %= 3600;
            minute = t  / 60;   t %= 60;
            second = t % 60;

            if (day == 0) wsprintf(szStr, "%02ld:%02ld:%02ld", hour, minute, second);
            else         wsprintf(szStr, "%3ld:%02ld:%02ld:%02ld", day, hour, minute, second);

            //   gtk_clist_set_text(m_Ss7PcmList, nLnkItemNo[k], ITEM_KeepTime, szStr);
            //Display(PCM_LIST, nLnkItemNo[k], ITEM_KeepTime, szStr);
			sprintf(szKey,"LinksetKeepTime%d",k);
			WritePrivateProfileString("LINKSET",szKey,szStr,strPathFile);
			if ( 1 == Graphic_Flag )
			{
				SetItemText(Ss7PcmList,nLnkItemNo[k], ITEM_KeepTime, szStr);
			}
        }

		if(pSrvrInfo->ucState != ucGwtyWorkMode)
		{
			ucGwtyWorkMode = pSrvrInfo->ucState;
			sprintf(szWriteValue,"%d",pSrvrInfo->ucState);
			WritePrivateProfileString("GTWYWORKMODE","WorkMode",szWriteValue,strPathFile);
		}
		if(pSrvrInfo->bGw2Connected == TRUE)
			WritePrivateProfileString("CASCADEGW","Status","1",strPathFile);
		else
			WritePrivateProfileString("CASCADEGW","Status","0",strPathFile);
    }
	fWriteCfg(szStrPath,strPathFile);
#endif


    //update list of receiving MSU for MTP3
    //update list of transmitting MSU to MTP2
    while (1)
    {
        if ((wDataLen = GetMsuQueue(&ucPara, (PUCHAR)pTcpMsg)) == 0) break;

        wLength = wDataLen - sizeof(TCP_MSG_HEAD);
		if(wLength > 300)
		{
			printf("error msg: type=%d,para=%d,length=%d\n",pTcpMsg->ucType,pTcpMsg->ucPara,wLength);
		}

        pMsuBuf = pTcpMsg->ucMsu;

        ucType  = pTcpMsg->ucType;

        i = pTcpMsg->ucPara;
        switch (ucType)
        {
		case WEB_DisplayL32Msu:
			m_ShowMSU = pTcpMsg->ucPara;
			break;
		case WEB_DisplayL23Msu:
			m_ShowMSU = pTcpMsg->ucPara;
			break;
		case WEB_ShowDPCOPC:
			m_bShowDPCOPC = pTcpMsg->ucPara;
			break;
		case WEB_ShowSNT:
			m_ShowSNT = pTcpMsg->ucPara;
			break;
		case WEB_ShowSNM:
			m_ShowSNM = pTcpMsg->ucPara;
			break;
		case WEB_AutoTranslate:
			m_AutoTranslate = pTcpMsg->ucPara;
			break;
		case SYSLOG_LEVEL_CHANGE:
			nSyslogLevel = pTcpMsg->ucPara;
			break;

		case MSU_RECORD_CONTROL:
			if(1 == pTcpMsg->ucPara)
			{
				m_WriteToFile = true;
				memset(&OldSysTime,0,sizeof(OldSysTime));
			}
			else if(2 == pTcpMsg->ucPara)
			{
				m_WriteToFile = false;
				Close_msu_file();
			}
			break;

        case MTP3_MsuFromL3ToL2:
            wsprintf(szStr, "%u %d#:Tx ", dwTxMsuCnt++, ucPara);
			strcpy(sztemp,szStr);
            pMsu = (PMSU)(pTcpMsg->ucMsu);

			if (pMsu->wLength > 300)
			{
				//msu过长，会引起崩溃的！
				break;
			}

			if(nLogToPcap == 1)
			{
				memset(szbufTemp, 0, 4096);
				memset(bt, 0, 4096);
				for(WORD w=0;w < pMsu->wLength; w++)
				{
                    wsprintf(ttt,"%02x",pMsu->ucMsgBuf[w]);
					strcat(szbufTemp,ttt);
				}
				pchartobyte(szbufTemp,bt);
				dump_pcap(pMsuInfoPcapFile,pMsu->wLength,bt);
			}
			MakeRawMsuStr2(pMsu->wLength, pMsu->ucMsgBuf, sztemp);
            if ((Graphic_Flag !=1 && m_AutoTranslate) || (Graphic_Flag ==1 && Graphic_AutoTranslate))
            {
                if (pSs7LinkInfo[ucPara].nSpCodeLen == 14)
                {
                    TransformSp14ToSp24(pMsu, pTempMsu);
                    //pMsu = pTempMsu; //mask by yy for SC-5009, 14bit signal ps mode, rec msu log issue, 2010.07.20
                }
				//+++start+++add by yy for SC-5009, 14bit signal ps mode, rec msu log issue
				else
				{
					pTempMsu = pMsu;
				}
				//+++end+++

                //bResult = TranslateMsu(pMsu->wLength, pMsu->ucMsgBuf, szStr);//mask by yy, 2010.07.20
				bResult = TranslateMsu(pTempMsu->wLength, pTempMsu->ucMsgBuf, szStr);//add by yy,2010.07.20
            }
            else  
			{
				if (pSs7LinkInfo[ucPara].nSpCodeLen == 14)
                {
					bResult = MakeRawMsuStr2(pMsu->wLength, pMsu->ucMsgBuf, szStr);
                }
				else
				{
					bResult = MakeRawMsuStr(pMsu->wLength, pMsu->ucMsgBuf, szStr);
				}
				
			}

            if (!bResult) break;

			write_syslog(sztemp);
            if (nTxMsuItem >= nTxMsuListMaxItem)
            {
                nTxMsuItem = 0;
				if ( 1 == Graphic_Flag )
				{
					DeleteAllItems(ucType);
            	}
			}
			if ( 1 == Graphic_Flag )
			{
				InsertItem(TxMsuList,nTxMsuItem,szStr);//added by tlg for os-1044
			}
            if (m_WriteToFile && m_EnDisplayL32Msu)
			{
					memset(ucOriginal, 0, 900);
					MsuInfoHead.head.wLen = pMsu->wLength;
					MsuInfoHead.head.ucRS = 1;
					MsuInfoHead.head.wHour = system_time->tm_hour;//system_time.wHour;
					MsuInfoHead.head.wMinute = system_time->tm_min;//system_time.wMinute;
					MsuInfoHead.head.wSecond = system_time->tm_sec;//system_time.wSecond;
					MsuInfoHead.head.wMilliseconds = valtime.tv_usec / 1000;//system_time.wMillisecond
					MsuInfoHead.head.ucCic = ucPara;
					
					for (ucJ = 0; ucJ < 7; ucJ++)
					{
							ucOriginal[ucJ] = MsuInfoHead.uc[ucJ];
					}
					for (ucJ = 0; ucJ < pMsu->wLength; ucJ++)
					{
							ucOriginal[7 + ucJ] = pMsu->ucMsgBuf[ucJ];
					}
#ifdef CONVERTHIGHLOW
					
					for(ucJ = 0; ucJ < 3; ucJ++){
						convert_ch = ucOriginal[6-ucJ];
						ucOriginal[6-ucJ] = ucOriginal[ucJ];
						ucOriginal[ucJ] = convert_ch;
					}
					/*
					if(ucOriginal[7] == 0x84){
						convert_ch = ucOriginal[7+7];
						ucOriginal[7+7] = ucOriginal[7+8];
						ucOriginal[7+8] = convert_ch;
					}
					else if(ucOriginal[7] == 0x85){
						convert_ch = ucOriginal[7+8];
						ucOriginal[7+8] = ucOriginal[7+9];
						ucOriginal[7+9] = convert_ch;
					}
					*/
#endif					
					WriteMsuToFile(ucOriginal, pMsu->wLength + 7, system_time);
			}
            
			Display(MTP3_MSUTX, nTxMsuItem++, 0, szStr);
			
            break;
        case MTP3_CmdFromL3ToL2:
            pL3Cmd = (PL3CMD)pMsuBuf;
            bResult = FALSE;
            strcpy(s1, "");
            strcpy(s1cn, "");

            if (L3CmdOld[ucPara].L3_L2_Indi != pL3Cmd->L3_L2_Indi)
            {
                L3CmdOld[ucPara].L3_L2_Indi = pL3Cmd->L3_L2_Indi;

                if (pL3Cmd->L3_L2_Indi == 1)
                {
                    if (pL3Cmd->L3_L2_Emergy == 0) wsprintf(s, "Start MTP2 ");
                    else if (pL3Cmd->L3_L2_Emergy == 1) wsprintf(s, "Emergent Start MTP2 ");

                    strcat(s1, s);
                    if (pL3Cmd->L3_L2_Emergy == 0) wsprintf(scn, "启动 MTP2 ");
                    else if (pL3Cmd->L3_L2_Emergy == 1) wsprintf(scn, "紧急启动 MTP2 ");

                    strcat(s1cn, scn);

                    bResult = TRUE;
                }
                else if (pL3Cmd->L3_L2_Indi == 2)
                {
                    wsprintf(s, "Stop MTP2 ");
                    strcat(s1, s);
                    wsprintf(scn, "停止 MTP2 ");
                    strcat(s1cn, scn);
                    bResult = TRUE;
                }
            }

            if (pL3Cmd->L3_L2_Obstacle != L3CmdOld[ucPara].L3_L2_Obstacle)
            {
                bResult = TRUE;
                L3CmdOld[ucPara].L3_L2_Obstacle = pL3Cmd->L3_L2_Obstacle;

                if (pL3Cmd->L3_L2_Obstacle == 0) wsprintf(s, "Cancel Processer obstacle ");
                else if (pL3Cmd->L3_L2_Obstacle == 1) wsprintf(s, "Marked Process obstacle ");
                else                                 wsprintf(s, "??%d??", pL3Cmd->L3_L2_Obstacle);

                strcat(s1, s);
                if (pL3Cmd->L3_L2_Obstacle == 0) wsprintf(scn, "取消处理机故障");
                else if (pL3Cmd->L3_L2_Obstacle == 1) wsprintf(scn, "标志处理机故障");
                else                                 wsprintf(scn, "??%d??", pL3Cmd->L3_L2_Obstacle);

                strcat(s1cn, scn);
            }

            if (pL3Cmd->ChangeOver != L3CmdOld[ucPara].ChangeOver)
            {
                bResult = TRUE;
                L3CmdOld[ucPara].ChangeOver = pL3Cmd->ChangeOver;

                if (pL3Cmd->ChangeOver == 1) wsprintf(s, "Start normal to Switch FSN=%d ", pL3Cmd->AFSN);
                else if (pL3Cmd->ChangeOver == 0) wsprintf(s, "End normal Switch ");
                else                             wsprintf(s, "??%d??", pL3Cmd->ChangeOver);

                strcat(s1, s);
                if (pL3Cmd->ChangeOver == 1) wsprintf(scn, "开始正常倒换FSN=%d ", pL3Cmd->AFSN);
                else if (pL3Cmd->ChangeOver == 0) wsprintf(scn, "结束正常倒换 ");
                else                             wsprintf(scn, "??%d??", pL3Cmd->ChangeOver);

                strcat(s1cn, scn);
            }

            if (pL3Cmd->EmergencyChangeOver != L3CmdOld[ucPara].EmergencyChangeOver)
            {
                bResult = TRUE;
                L3CmdOld[ucPara].EmergencyChangeOver = pL3Cmd->EmergencyChangeOver;

                if (pL3Cmd->EmergencyChangeOver == 1) wsprintf(s, "Start emergent switch ");
                else if (pL3Cmd->EmergencyChangeOver == 0) wsprintf(s, "End emergent switch ");
                else                                      wsprintf(s, "??%d??", pL3Cmd->EmergencyChangeOver);

                strcat(s1, s);

                if (pL3Cmd->EmergencyChangeOver == 1) wsprintf(scn, "开始紧急倒换 ");
                else if (pL3Cmd->EmergencyChangeOver == 0) wsprintf(scn, "结束紧急倒换 ");
                else                                      wsprintf(scn, "??%d??", pL3Cmd->EmergencyChangeOver);

                strcat(s1cn, scn);
            }

            if (bResult)
            {
                wsprintf(szStr, "MTP3 -> %d# signal trunk send command=\"%s\"", ucPara, s1);
                wsprintf(szStrcn, "MTP3 向 %d# 信令链路发布命令=\"%s\"", ucPara, s1cn);

                if (nLogItem >= nListLogMaxItem)
                {
                    nLogItem = 0;
					if ( 1 == Graphic_Flag )
                	{
                    	DeleteAllItems(ucType);
 					}
                }
				if ( 1 == Graphic_Flag )
				{
					InsertItem(LogList,nLogItem, szStr);
				}	
				Display(RUNLOG_LIST, nLogItem++, 0, szStr);
				Runlog_disp_cn(0,0,szStrcn);
            }

            break;

        case MNTR_LinkStatusChange:     // 信令t繁嗪旁?问齯cPara?

            if (pTcpMsg->ucPara == 5)
            {
                wReAllocationCnt[ucPara] ++;
                wsprintf(szStr, "LinkStatusChange allocation Count[%d]", wReAllocationCnt[ucPara]);
                Display(PCM_LIST, nLnkItemNo[ucPara], ITEM_ReAllocTime, szStr);
				if ( 1 == Graphic_Flag )
				{
					wsprintf(szStr, "%d", wReAllocationCnt[ucPara]);
					SetItemText(Ss7PcmList,nLnkItemNo[ucPara], ITEM_ReAllocTime, szStr);
				}
				sprintf(szKey,"ReAllocTime%d",ucPara);
				sprintf(szWriteValue, "%d", wReAllocationCnt[ucPara]);
				WritePrivateProfileString("LINKSET",szKey,szWriteValue,strPathFile);
			}

            switch (pTcpMsg->ucPara)
            {
            case 0: wsprintf(szStr,"Not Start");
                break;
            case 1: wsprintf(szStr,"Out Of Service");
                break;
            case 2: wsprintf(szStr,"Initial Alignment");
                break;
            case 3: wsprintf(szStr,"Locate/Rdy");
                break;
            case 4: wsprintf(szStr,"Locate/...");
                break;
            case 5: wsprintf(szStr,"In Service");
                break;
            case 6: wsprintf(szStr,"Processer obstacle");
                break;
            default:wsprintf(szStr,"?%d",pMtp2Status->Link_Status); break;
            }

            Display(PCM_LIST, nLnkItemNo[ucPara], ITEM_LinkStatus, szStr);

			sprintf(szKey,"LinkStatus%d",ucPara);
			WritePrivateProfileString("LINKSET",szKey,szStr,strPathFile);

			if ( 1 == Graphic_Flag )
			{
				SetItemText(Ss7PcmList,nLnkItemNo[ucPara], ITEM_LinkStatus, szStr);
			}
            break;
        case SS7LNK_L2StatusToL3: // 信令t繁嗪旁?问齯cPara?

            pMtp2Status = (PMTP2_STATUS) pMsuBuf;
            //time(&PcmStatusStartTime[0]);
			//+++START+++ added by yxh for 16E1 ss7, 2004.08.20

            if (ucPara < pSrvrInfo->nMaxSs7Link)
            {
                time(&PcmStatusStartTime[ucPara]);
				PcmStatusStartTimeCount[ucPara] = 0;
				g_dwTmpTimeCount[ucPara] = 0;
				sysinfo(&info);
				g_nUptime[ucPara] = info.uptime;
            }

            //+++ END +++ added by yxh for 16E1 ss7, 2004.08.20
            wsprintf(szStr, "%d#    %02x    %02x    %02x    %02x    %02x    %02x    %02x",
                     ucPara,
                     pMtp2Status->Link_Status,
                     pMtp2Status->L2_Obstacle,
                     pMtp2Status->Poc_Obstacle,
                     (pMtp2Status->LSC_Link_Error & (1 << 0)),
                     pMtp2Status->CFSN,
                     pMtp2Status->Error_Type,
                     pMtp2Status->Change_Move_Completed
                    );

            //for udp ss7 info grab
            Ss7Info.LinkInfo[ucPara] = *((pMtp2_Status_T)pMtp2Status);

            if (nRcvMtp2StatusItem >= 200)
            {
                nRcvMtp2StatusItem = 0;
				if ( 1 == Graphic_Flag )
				{
					DeleteAllItems(ucType);
				}
            }

            if (pMtp2Status->Link_Status == 0x06)
            {
                //kill(getpid(),SIGUSR1);
            }
			if ( 1 == Graphic_Flag )
			{
				InsertItem(Mtp2StatusList,nRcvMtp2StatusItem, szStr);
			}	
            Display(LNK_LIST, nRcvMtp2StatusItem++, 0, szStr);

            break;
        case SS7LNK_L2ToL3RcvMSU:
        case SS7LNK_L2ToL3ChoMSU:
            wsprintf(szStr, "%u %d#:Rx ", dwRcvMsuCnt++, ucPara);
			strcpy(sztemp,szStr);
            pMsu = (PMSU)(pTcpMsg->ucMsu);
          
			if (pMsu->wLength > 300)
			{
				//msu过长，会引起崩溃的！
				break;
			}

			if(nLogToPcap == 1)
			{
				memset(szbufTemp, 0, 4096);
				memset(bt, 0, 4096);
				for(WORD w=0;w < pMsu->wLength; w++)
				{
                    wsprintf(ttt,"%02x",pMsu->ucMsgBuf[w]);
					strcat(szbufTemp,ttt);
				}
				pchartobyte(szbufTemp,bt);
				dump_pcap(pMsuInfoPcapFile,pMsu->wLength,bt);
			}
			MakeRawMsuStr2(pMsu->wLength, pMsu->ucMsgBuf, sztemp);
			
           if ((Graphic_Flag !=1 && m_AutoTranslate) || (Graphic_Flag ==1 && Graphic_AutoTranslate))
            {
                if (pSs7LinkInfo[ucPara].nSpCodeLen == 14)
                {
                    TransformSp14ToSp24(pMsu, pTempMsu);
                    //pMsu = pTempMsu; //mask by yy for SC-5009, 14bit signal ps mode, rec msu log issue, 2010.07.20
                }
				//+++start+++add by yy for SC-5009, 14bit signal ps mode, rec msu log issue
				else
				{
					pTempMsu = pMsu;
				}
				//+++end+++
				
				//bResult = TranslateMsu(pMsu->wLength, pMsu->ucMsgBuf, szStr);//mask by yy, 2010.07.20
				bResult = TranslateMsu(pTempMsu->wLength, pTempMsu->ucMsgBuf, szStr);//add by yy,2010.07.20
			}
            else 
			{
				if (pSs7LinkInfo[ucPara].nSpCodeLen == 14)
                {
					bResult = MakeRawMsuStr2(pMsu->wLength, pMsu->ucMsgBuf, szStr);
                }
				else
				{
					bResult = MakeRawMsuStr(pMsu->wLength, pMsu->ucMsgBuf, szStr);
				}
			}

            if (!bResult) break;

            write_syslog(sztemp);
            if (nTxMsuItem >= nTxMsuListMaxItem)
            {
                nTxMsuItem = 0;
                nRcvMsuItem = 0;	
				if ( 1 == Graphic_Flag )
				{
					DeleteAllItems(ucType);
				}
            }
			if ( 1 == Graphic_Flag )
			{
				InsertItem(RcvMsuList,nRcvMsuItem, szStr);
			}	
           
			if (m_WriteToFile && m_EnDisplayL23Msu)
			{
					memset(ucOriginal, 0, 900);
					MsuInfoHead.head.wLen = pMsu->wLength;
					MsuInfoHead.head.ucRS = 0;
					MsuInfoHead.head.wHour = system_time->tm_hour;//system_time.wHour;
					MsuInfoHead.head.wMinute = system_time->tm_min;//system_time.wMinute;
					MsuInfoHead.head.wSecond = system_time->tm_sec;//system_time.wSecond;
					MsuInfoHead.head.wMilliseconds = valtime.tv_usec / 1000;//system_time.wMillisecond
					MsuInfoHead.head.ucCic = ucPara;
					
					for (ucJ = 0; ucJ < 7; ucJ++)
					{
							ucOriginal[ucJ] = MsuInfoHead.uc[ucJ];
					}
					for (ucJ = 0; ucJ < pMsu->wLength; ucJ++)
					{
							ucOriginal[7 + ucJ] = pMsu->ucMsgBuf[ucJ];
					}
#ifdef CONVERTHIGHLOW
					
					for(ucJ = 0; ucJ < 3; ucJ++){
						convert_ch = ucOriginal[6-ucJ];
						ucOriginal[6-ucJ] = ucOriginal[ucJ];
						ucOriginal[ucJ] = convert_ch;
					}
					/*
					if(ucOriginal[7] == 0x84){
						convert_ch = ucOriginal[7+7];
						ucOriginal[7+7] = ucOriginal[7+8];
						ucOriginal[7+8] = convert_ch;
					}
					else if(ucOriginal[7] == 0x85){
						convert_ch = ucOriginal[7+8];
						ucOriginal[7+8] = ucOriginal[7+9];
						ucOriginal[7+9] = convert_ch;
					}
					*/
#endif
					WriteMsuToFile(ucOriginal, pMsu->wLength + 7, system_time);
			}
			
			Display(MTP3_MSURX, nRcvMsuItem++, 0, szStr);

            break;
       
        case SERVER_MTP3OK:
        case SERVER_MTP3Unusuable:

            if (ucPara == 1) // ?个DPC的?务??消?
            {
                wsprintf(szStr, ":To DPC[%hu] Router", pTcpMsg->ucPara);

                if (ucType == SERVER_MTP3OK)
                {
                    strcat(szStr, " SERVER MTP3 Enable Operation Start");
                    Display(DPC_LIST, (int)pTcpMsg->ucPara, DPC_DpcUsable, szStr);
					if ( 1 == Graphic_Flag )
					{
						SetItemText(DpcList,(int)pTcpMsg->ucPara, DPC_DpcUsable,IDS_Available);
					}

					sprintf(szKey,"DPCStatus%d",(int)pTcpMsg->ucPara);
					WritePrivateProfileString("DPC",szKey,IDS_Available,strPathFile);
				}
                else
                {
                    strcat(szStr, " SERVER MTP3 Disable Operation Stop");
                    Display(DPC_LIST, (int)pTcpMsg->ucPara, DPC_DpcUsable, szStr);
					if ( 1 == Graphic_Flag )
					{
						SetItemText(DpcList,(int)pTcpMsg->ucPara, DPC_DpcUsable, IDS_Unavailable);
					}

					sprintf(szKey,"DPCStatus%d",(int)pTcpMsg->ucPara);
					WritePrivateProfileString("DPC",szKey,IDS_Unavailable,strPathFile);
                }
            }
            else if (ucPara == 0) // ?个t纷榈?务??消?
            {
                Display(PCM_LIST, nLnkSetItemNo[pTcpMsg->ucPara], ITEM_LinkSetStatus, (ucType == SERVER_MTP3OK) ? "SERVER MTP3 Enable Operation" : "SERVER MTP3 Disable Operation");
				if ( 1 == Graphic_Flag )
				{
					SetItemText(Ss7PcmList,nLnkSetItemNo[pTcpMsg->ucPara],
                                         ITEM_LinkSetStatus,
									(ucType == SERVER_MTP3OK) ? IDS_Service_Open : IDS_Service_I);
				}
				if(ucType == SERVER_MTP3OK)
				{
					sprintf(szKey,"LinksetStatus%d",(int)pTcpMsg->ucPara);
					WritePrivateProfileString("LINKSET",szKey,IDS_Service_Open,strPathFile);
				}
				else
				{
					sprintf(szKey,"LinksetStatus%d",(int)pTcpMsg->ucPara);
					WritePrivateProfileString("LINKSET",szKey,IDS_Service_I,strPathFile);
				}
			}

            break;

        default:

            switch (ucType)
            {
            case CLIENT_SsmReady:
                wsprintf(szStr, "%d# Client connected with Server!", pTcpMsg->ucPara);
                wsprintf(szStrcn, "%d# 客户端连接到服务器!", pTcpMsg->ucPara);
                break;
			case CLIENT_SsmExit:
				if (pTcpMsg->ucPara < 100)
				{
					wsprintf(szStr, "%d# Client initactive disconnected with Server!", pTcpMsg->ucPara);
					wsprintf(szStrcn, "%d# 客户端主动断开与服务器的连接!", pTcpMsg->ucPara);
				}
				else
				{
					wsprintf(szStr, "Server Lost connect with %d# Client!", pTcpMsg->ucPara-100);
					wsprintf(szStrcn, "服务器因超时或网络故障与 %d# 客户端失去连接!", pTcpMsg->ucPara-100);
				}
				break;
            case SS7LNK_LinkReady:
                wsprintf(szStr, "%d# Signal trunk connected with Server!", pTcpMsg->ucPara);
                wsprintf(szStrcn, "%d# 信令链路连接到服务器!", pTcpMsg->ucPara);
                break;
            case SS7LNK_LinkExit:
                wsprintf(szStr, "%d# Signal trunk disconnect from Server!", pTcpMsg->ucPara);
                wsprintf(szStrcn, "%d# 信令链路断开与服务器的连接!", pTcpMsg->ucPara);
                break;
            case CLIENT_TUPCicPcmNoAckError:
                wsprintf(szStr,
                         "Err: Create map \"DPC[%hu]:CicPcm[%hu] <==> LocalPcm[%hu]@IP[%hu]\"",
                         pTcpMsg->ucPara,
                         pTcpMsg->ucMsu[0],
                         pTcpMsg->ucMsu[1],
                         ucPara);
                wsprintf(szStrcn,
                         "错误: TUP建立映射 \"DPC[%hu]:CicPcm[%hu] <==> LocalPcm[%hu]@IP[%hu]\"失败",
                         pTcpMsg->ucPara,
                         pTcpMsg->ucMsu[0],
                         pTcpMsg->ucMsu[1],
                         ucPara);
                break;
            case ERROR_RcvInvalidTupCic:
                wsprintf(szStr, "Err: DPC[%hu] recieve TUP message without route! PCM:TS=%d:%d", pTcpMsg->ucMsu[1], pTcpMsg->ucPara, pTcpMsg->ucMsu[0]);
                wsprintf(szStrcn, "错误: 在DPC[%hu]上收到未指定路由TUP消息! PCM:TS=%d:%d", pTcpMsg->ucMsu[1], pTcpMsg->ucPara, pTcpMsg->ucMsu[0]);
                break;
            case ERROR_UndefinedClientCic:
                wsprintf(szStr, "Cricle(Query master contraler) unconfig in Server! IpID=%d,PCM=%d,TS=%d", ucPara, pTcpMsg->ucPara, pTcpMsg->ucMsu[0]);
                wsprintf(szStrcn, "错误：查询主控的电路未在服务器中配置!!IpID=%d,PCM=%d,TS=%d", ucPara, pTcpMsg->ucPara, pTcpMsg->ucMsu[0]);
                break;
            case SERVER_DisableClientTcpipSend:
                wsprintf(szStr, "Flow CTL: Disable %d# any Send operation from client!", ucPara);
                wsprintf(szStrcn, "流控：禁止 %d# 客户端任何发送操作!", ucPara);
                break;
            case SERVER_EnableClientTcpipSend:
                wsprintf(szStr, "Flow CTL: Enable %d# any Send operation from client!", ucPara);
                wsprintf(szStrcn, "流控：允许 %d# 客户端任何发送操作!", ucPara);
                break;
            case SERVER_DisableL4SendMsu:
            case SERVER_EnableL4SendMsu:

                if (ucType == SERVER_EnableL4SendMsu) strcpy(s1, "continue");
                else                               strcpy(s1, "Pause");

                if (ucType == SERVER_EnableL4SendMsu) strcpy(s1cn, "恢复");
                else                               strcpy(s1cn, "暂停");

                wsprintf(szStr,
                         "Flow CTL:%s Client's IP[%d]->DPC[%hu] send L4MSU",
                         s1,
                         ucPara,
                         pTcpMsg->ucPara);
                wsprintf(szStrcn,
                         "流控：%s 客户端IP[%d]向DPC[%hu] 发送L4MSU",
                         s1cn,
                         ucPara,
                         pTcpMsg->ucPara);

                break;

            case MNTR_RcvMsgOnUndefinedLink:
                wsprintf(szStr, "Err: Undefine signal trunk(IP[%hu]:%hu#) recieve message", ucPara, pTcpMsg->ucPara);
                wsprintf(szStrcn, "错误：在未定义信令链路(IP[%hu]:%hu#)上收到消息", ucPara, pTcpMsg->ucPara);

                break;

            case SERVER_DisableL2SendMsu:
                wsprintf(szStr, "Flow CTL: Disable %d# signal trunk MTP2 send L2-MSU!", pTcpMsg->ucPara);
                wsprintf(szStrcn, "流控：禁止 %d# 信令链路MTP2发送L2-MSU!", pTcpMsg->ucPara);

                break;

            case SERVER_EnableL2SendMsu:
                wsprintf(szStr, "Flow CTL: Enable %d# signal trunk MTP2 send L2-MSU!", pTcpMsg->ucPara);
                wsprintf(szStrcn, "流控：允许 %d# 信令链路MTP2发送L2-MSU!", pTcpMsg->ucPara);

                break;

            case SS7LNK_DisableMtp3SendL2Msu:
                wsprintf(szStr, "Flow CTL:%d# Client ask Server stop send L2-MSU to local %d# trunk!", ucPara, pTcpMsg->ucPara);
                wsprintf(szStrcn, "流控：%d# 客户端请求服务器停止向本机 %d#链路发送L2-MSU!", ucPara, pTcpMsg->ucPara);

                break;

            case SS7LNK_EnableMtp3SendL2Msu:
                wsprintf(szStr, "Flow CTL:%d# Client ask Server start send L2-MSU to local %d# trunk!!", ucPara, pTcpMsg->ucPara);
                wsprintf(szStrcn, "流控：%d# 客户端请求服务器开启向本机 %d# 链路发送L2-MSU!", ucPara, pTcpMsg->ucPara);

                break;

            case SLTM_NOACK_ERR:
                if (pTcpMsg->ucMsu[0])
				{
                    wsprintf(szStr, "Err: %d# SLTM : Switch no response!", i);
                    wsprintf(szStrcn, "错误: %d# 链路发送的信号链路测试消息(SLTM)对端交换机没有应答", i);
				}
                else
				{
                    wsprintf(szStr, "Info: %d# SLTM : response OK!", i);
                    wsprintf(szStrcn, "Info: %d# 链路发送的信号链路测试消息(SLTM)应答正常!", i);
				}

                break;

            default:
                wsprintf(szStr, ": unexpected ucType=%d", ucType);
                wsprintf(szStrcn, ": 收到非期望的消息 类型=%d", ucType);
            }

            if (nLogItem >= nListLogMaxItem)
            {
                nLogItem = 0;	
				if ( 1 == Graphic_Flag )
				{
					DeleteAllItems(ucType);
            	}
            }
			if ( 1 == Graphic_Flag )
			{
				InsertItem(LogList,nLogItem, szStr);
			}	
            
            Display(RUNLOG_LIST, nLogItem++, 0, szStr);
			Runlog_disp_cn(0,0,szStrcn);

            break;
        }//end of switch(ucType)
		fWriteCfg(szStrPath,strPathFile);
    }//end of while(1)

    return 0;
}

void Display(int id, int row, int item, char* msg)
{
    switch (id)
    {
    case MTP3_MSURX:
        msutx_disp(row, item, const_cast<const char*>(msg));
        break;
    case MTP3_MSUTX:
        msutx_disp(row, item, const_cast<const char*>(msg));
        break;
    case PCM_LIST:
        Runlog_disp(row, item, const_cast<const char*>(msg));
        break;
    case CLIENT_LIST:
        Runlog_disp(row, item, const_cast<const char*>(msg));
        break;
    case DPC_LIST:
        Runlog_disp(row, item, const_cast<const char*>(msg));
        break;
    case LNK_LIST:
        link_disp(row, item, const_cast<const char*>(msg));
        break;
    case RUNLOG_LIST:
		m_CurrentShowStatus = m_ShowStatus;
		m_ShowStatus = TRUE;
        Runlog_disp(row, item, const_cast<const char*>(msg));
		m_ShowStatus = m_CurrentShowStatus;
        break;
    }
}

void Display(int id, int row, int item, const char* msg)
{
	switch (id)
    {
    case MTP3_MSURX:
        msutx_disp(row, item, msg);
        break;
    case MTP3_MSUTX:
        msutx_disp(row, item, msg);
        break;
    case PCM_LIST:
        Runlog_disp(row, item, msg);
        break;
    case CLIENT_LIST:
        Runlog_disp(row, item, msg);
        break;
    case DPC_LIST:
        Runlog_disp(row, item, msg);
        break;
    case LNK_LIST:
        Runlog_disp(row, item, msg);
        break;
    case RUNLOG_LIST:
        Runlog_disp(row, item, msg);
        break;
    }
}

void msutx_disp(int row, int item, const char *msg)
{
	static struct tm* newptm;
	struct timeval valtime;
	
    gettimeofday(&valtime, NULL);
	//long sec = valtime.tv_sec + (g_nNTPZone-1200)*36;
	//newptm = gmtime(&sec);
    newptm = localtime(&valtime.tv_sec);

	char szDbg[4096];
	memset(szDbg,0,sizeof(szDbg));
	
    snprintf(szDbg,sizeof(szDbg) - 1,"%02d-%02d %02d:%02d:%02d:%03d=>%s\n",
		
		newptm->tm_mon + 1,
		newptm->tm_mday,
		newptm->tm_hour,
		newptm->tm_min,
		newptm->tm_sec,
		valtime.tv_usec / 1000,
		msg);
	
	debug_print(LOG_INFO,szDbg);

    if (m_ShowMSU)
    {
        if (m_sys_log)
            debug_print(LOG_INFO,szDbg);//syslog(LOG_DEBUG | LOG_LOCAL5, "%s", msg);
        else
            write_msu_log(msg);
    }
}

void write_syslog(const char* msg)
{
	static struct tm* newptm;
	struct timeval valtime;
	
    gettimeofday(&valtime, NULL);
	//long sec = valtime.tv_sec + (g_nNTPZone-1200)*36;
	//newptm = gmtime(&sec);
    newptm = localtime(&valtime.tv_sec);

	char szDbg[4096];
	memset(szDbg,0,sizeof(szDbg));
	
    snprintf(szDbg,sizeof(szDbg) - 1,"msulog:%04d-%02d-%02d  %02d:%02d:%02d:%03d=>%s",	
		newptm->tm_year+1900,
		newptm->tm_mon + 1,
		newptm->tm_mday,
		newptm->tm_hour,
		newptm->tm_min,
		newptm->tm_sec,
		valtime.tv_usec / 1000,
		msg);
	
	debug_print(LOG_INFO,szDbg);
}
void link_disp(int row, int item, const char *msg)
{
    static struct tm* newptm;
	
    struct timeval valtime;
	
    gettimeofday(&valtime, NULL);
	//long sec = valtime.tv_sec + (g_nNTPZone-1200)*36;
	//newptm = gmtime(&sec);
    newptm = localtime(&valtime.tv_sec);
	
	char szDbg[4096];
	memset(szDbg,0,sizeof(szDbg));
	
    snprintf(szDbg,sizeof(szDbg) - 1,"\n%02d-%02d %02d:%02d:%02d:%03d=>%s",
		
		newptm->tm_mon + 1,
		newptm->tm_mday,
		newptm->tm_hour,
		newptm->tm_min,
		newptm->tm_sec,
		valtime.tv_usec / 1000,
		msg);
	debug_print(LOG_INFO,szDbg);

	write_link_log(msg);
}


void Runlog_disp(int row, int item, const char *msg)
{

	static struct tm* newptm;
	
    struct timeval valtime;
	
    gettimeofday(&valtime, NULL);
	//long sec = valtime.tv_sec + (g_nNTPZone-1200)*36;
	//newptm = gmtime(&sec);
    newptm = localtime(&valtime.tv_sec);

	char szDbg[4096];
	memset(szDbg,0,sizeof(szDbg));
	
    snprintf(szDbg,sizeof(szDbg) - 1,"\n%02d-%02d %02d:%02d:%02d:%03d=>%s",
		
		newptm->tm_mon + 1,
		newptm->tm_mday,
		newptm->tm_hour,
		newptm->tm_min,
		newptm->tm_sec,
		valtime.tv_usec / 1000,
		msg);
	debug_print(LOG_INFO,szDbg);

    if (m_ShowStatus)
    {
        if (!m_sys_log)
		{
			write_pcm_log(msg);
		}        
    }

}

void Runlog_disp_cn(int row, int item, const char *msg)
{

	static struct tm* newptm;
	
    struct timeval valtime;
	
    gettimeofday(&valtime, NULL);
	//long sec = valtime.tv_sec + (g_nNTPZone-1200)*36;
	//newptm = gmtime(&sec);
    newptm = localtime(&valtime.tv_sec);

	char szDbg[4096];
	memset(szDbg,0,sizeof(szDbg));
	
    snprintf(szDbg,sizeof(szDbg) - 1,"\n%02d-%02d %02d:%02d:%02d:%03d=>%s",
		
		newptm->tm_mon + 1,
		newptm->tm_mday,
		newptm->tm_hour,
		newptm->tm_min,
		newptm->tm_sec,
		valtime.tv_usec / 1000,
		msg);
	debug_print(LOG_INFO,szDbg);

    if (1)
    {
        if (!m_sys_log)
            write_pcm_log_cn(msg);
    }

}


void getdaytime(char* s_time)
{
    static struct tm* newptm;
    struct timeval valtime;
    gettimeofday(&valtime, NULL);
	//long sec = valtime.tv_sec + (g_nNTPZone-1200)*36;
	//newptm = gmtime(&sec);
    newptm = localtime(&valtime.tv_sec);
	    sprintf(s_time, "%02d-%02d-%02d",
            newptm->tm_mon + 1,
            newptm->tm_mday,
            newptm->tm_hour);
}
void write_msu_log(const char*  msg)
{
	
    static struct tm* newptm;
    static char fname_pre[256];
    static char fname_next[256];
    static FILE*  fp=NULL;
    static int   logs;

    struct stat fsstat;

    struct timeval valtime;

    gettimeofday(&valtime, NULL);
	//long sec = valtime.tv_sec + (g_nNTPZone-1200)*36;
	//newptm = gmtime(&sec);
    newptm = localtime(&valtime.tv_sec);

#if 1
	if (fp == NULL)
    {

        if (stat(m_LogPath, &fsstat))
        {
            mkdir(m_LogPath, 00644);
        }

        sprintf(m_LogPathMsu0, "%s/msu.0.log", m_LogPath);
        if ((fp = fopen(m_LogPathMsu0, "a+")) == NULL)
        {
            syslog(LOG_ERR, "fopen(%s)=%s", m_LogPathMsu0, strerror(errno));
            return ;
        }
    }
#endif
#if 0
	char szDbg[4096];
	memset(szDbg,0,sizeof(szDbg));

    snprintf(szDbg,sizeof(szDbg) - 1,"%02d-%02d %02d:%02d:%02d:%03d=>%s\n",

            newptm->tm_mon + 1,
            newptm->tm_mday,
            newptm->tm_hour,
            newptm->tm_min,
            newptm->tm_sec,
            valtime.tv_usec / 1000,
            msg);

	debug_print(LOG_INFO,szDbg);
#endif
#if 1
	if (msg != NULL)
	{
		char sztmp[4096];
		memset(sztmp,0,sizeof(sztmp));
		snprintf(sztmp,sizeof(sztmp)-1,"\n%02d-%02d %02d:%02d:%02d:%03d=>%s",
			newptm->tm_mon + 1,
			newptm->tm_mday,
			newptm->tm_hour,
			newptm->tm_min,
			newptm->tm_sec,
			valtime.tv_usec / 1000,
            msg);
		fwrite(sztmp,strlen(sztmp),1,fp);
		/*fprintf(fp, "\n%02d-%02d %02d:%02d:%02d:%03d=>%s",
			
			newptm->tm_mon + 1,
			newptm->tm_mday,
			newptm->tm_hour,
			newptm->tm_min,
			newptm->tm_sec,
			valtime.tv_usec / 1000,
            msg);*/
	}
	

    fflush(fp);
    logs = (++logs) % 100;

    if (!logs)
    {
        if (!stat(m_LogPathMsu0, &fsstat))
        {
            if (fsstat.st_size > LOG_SIZE)
            {
                if (fclose(fp))
                {
                    syslog(LOG_ERR , "fclose(%s)=%s", m_LogPathMsu0, strerror(errno));
					fp = NULL;	//关闭文件失败也要置为空，因为文件句柄已失效！
                    return ;

                }

                fp = NULL;

                {
                    int i;

                    for (i = m_total_log_files - 1; i >= 0; i--)
                    {
                        sprintf(fname_pre, "%s/msu.%u.log", m_LogPath, i);
                        sprintf(fname_next, "%s/msu.%u.log", m_LogPath, i + 1);

                        if (!stat(fname_pre, &fsstat))
                        {
                            rename(fname_pre, fname_next);
                        }
                    }
                }

            }

        }

    }
#endif
}

void write_pcm_log(const char*  msg)
{

    static struct tm* newptm;
    static char fname_pre[256];
    static char fname_next[256];
    static FILE*  fp=NULL;
    static int   logs;
	static char m_LogPathInfo0[256];

    struct stat fsstat;

    struct timeval valtime;

    gettimeofday(&valtime, NULL);
	//long sec = valtime.tv_sec + (g_nNTPZone-1200)*36;
	//newptm = gmtime(&sec);
    newptm = localtime(&valtime.tv_sec);


#if 1
    if (fp == NULL)
    {
        if (stat(m_LogPath, &fsstat))
        {
            mkdir(m_LogPath, 00644);
        }

        sprintf(m_LogPathInfo0, "%s/Ss7RunInfo.0.log", m_LogPath);

        if ((fp = fopen(m_LogPathInfo0, "a+")) == NULL)
        {
            syslog(LOG_ERR , "fopen(%s)=%s", m_LogPathInfo0, strerror(errno));
            return ;
        }
    }
#endif
#if 0 
	char szDbg[4096];
	memset(szDbg,0,sizeof(szDbg));

    snprintf(szDbg,sizeof(szDbg) - 1,"\n%02d-%02d %02d:%02d:%02d:%03d=>%s",

            newptm->tm_mon + 1,
            newptm->tm_mday,
            newptm->tm_hour,
            newptm->tm_min,
            newptm->tm_sec,
            valtime.tv_usec / 1000,
            msg);
	debug_print(LOG_INFO,szDbg);
#endif
#if 1
	if (msg != NULL)
	{
		char sztmp[4096];
		memset(sztmp,0,sizeof(sztmp));
		snprintf(sztmp,sizeof(sztmp)-1,"\n%02d-%02d %02d:%02d:%02d:%03d=>%s",
			newptm->tm_mon + 1,
			newptm->tm_mday,
			newptm->tm_hour,
			newptm->tm_min,
			newptm->tm_sec,
			valtime.tv_usec / 1000,
            msg);
		fwrite(sztmp,strlen(sztmp),1,fp);
		/*fprintf(fp, "\n%02d-%02d %02d:%02d:%02d:%03d=>%s",
			
			newptm->tm_mon + 1,
			newptm->tm_mday,
			newptm->tm_hour,
			newptm->tm_min,
			newptm->tm_sec,
			valtime.tv_usec / 1000,
            msg);*/
	}

    fflush(fp);
    logs = (++logs) % 3;

    if (!logs)
    {
        if (!stat(m_LogPathInfo0, &fsstat))
        {
            if (fsstat.st_size > 1024*1024*2)
            {
                if (fclose(fp))
                {
                    syslog(LOG_ERR , "fclose(%s)=%s", m_LogPathInfo0, strerror(errno));
					fp = NULL;	//关闭文件失败也要置为空，因为文件句柄已失效！
                    return ;
                }

                fp = NULL;

                {
                    int i;

                    for (i = 0; i >= 0; i--)
                    {
                        sprintf(fname_pre, "%s/Ss7RunInfo.%u.log", m_LogPath, i);
                        sprintf(fname_next, "%s/Ss7RunInfo.%u.log", m_LogPath, i + 1);

                        if (!stat(fname_pre, &fsstat))
                        {
                            rename(fname_pre, fname_next);
                        }
                    }
                }

            }

        }

    }
#endif
}

void write_pcm_log_cn(const char*  msg)
{

    static struct tm* newptm;
    static char fname_pre[256];
    static char fname_next[256];
    static FILE*  fp=NULL;
    static int   logs;
	static char m_LogPathInfo0[256];

    struct stat fsstat;

    struct timeval valtime;

    gettimeofday(&valtime, NULL);
	//long sec = valtime.tv_sec + (g_nNTPZone-1200)*36;
	//newptm = gmtime(&sec);
    newptm = localtime(&valtime.tv_sec);


#if 1
    if (fp == NULL)
    {
        if (stat(m_LogPath, &fsstat))
        {
            mkdir(m_LogPath, 00644);
        }

        sprintf(m_LogPathInfo0, "%s/Ss7RunInfoCn.0.log", m_LogPath);

        if ((fp = fopen(m_LogPathInfo0, "a+")) == NULL)
        {
            syslog(LOG_ERR , "fopen(%s)=%s", m_LogPathInfo0, strerror(errno));
            return ;
        }
    }
#endif
#if 0 
	char szDbg[4096];
	memset(szDbg,0,sizeof(szDbg));

    snprintf(szDbg,sizeof(szDbg) - 1,"\n%02d-%02d %02d:%02d:%02d:%03d=>%s",

            newptm->tm_mon + 1,
            newptm->tm_mday,
            newptm->tm_hour,
            newptm->tm_min,
            newptm->tm_sec,
            valtime.tv_usec / 1000,
            msg);
	debug_print(LOG_INFO,szDbg);
#endif
#if 1
	if (msg != NULL)
	{
		char sztmp[4096];
		memset(sztmp,0,sizeof(sztmp));
		snprintf(sztmp,sizeof(sztmp)-1,"\n%02d-%02d %02d:%02d:%02d:%03d=>%s",
			newptm->tm_mon + 1,
			newptm->tm_mday,
			newptm->tm_hour,
			newptm->tm_min,
			newptm->tm_sec,
			valtime.tv_usec / 1000,
            msg);
		fwrite(sztmp,strlen(sztmp),1,fp);
		/*fprintf(fp, "\n%02d-%02d %02d:%02d:%02d:%03d=>%s",
			
			newptm->tm_mon + 1,
			newptm->tm_mday,
			newptm->tm_hour,
			newptm->tm_min,
			newptm->tm_sec,
			valtime.tv_usec / 1000,
            msg);*/
	}

    fflush(fp);
    logs = (++logs) % 3;

    if (!logs)
    {
        if (!stat(m_LogPathInfo0, &fsstat))
        {
            if (fsstat.st_size > 1024*1024*2)
            {
                if (fclose(fp))
                {
                    syslog(LOG_ERR , "fclose(%s)=%s", m_LogPathInfo0, strerror(errno));
					fp = NULL;	//关闭文件失败也要置为空，因为文件句柄已失效！
                    return ;
                }

                fp = NULL;

                {
                    int i;

                    for (i = 0; i >= 0; i--)
                    {
                        sprintf(fname_pre, "%s/Ss7RunInfoCn.%u.log", m_LogPath, i);
                        sprintf(fname_next, "%s/Ss7RunInfoCn.%u.log", m_LogPath, i + 1);

                        if (!stat(fname_pre, &fsstat))
                        {
                            rename(fname_pre, fname_next);
                        }
                    }
                }

            }

        }

    }
#endif
}

void write_link_log(const char*  msg)
{
	
    static struct tm* newptm;
    static char fname_pre[256];
    static char fname_next[256];
    static FILE*  fp = NULL;
    static int   logs;
	static char m_LogPathInfo0[256];
	
    struct stat fsstat;
	
    struct timeval valtime;
	
    gettimeofday(&valtime, NULL);
	//long sec = valtime.tv_sec + (g_nNTPZone-1200)*36;
	//newptm = gmtime(&sec);
    newptm = localtime(&valtime.tv_sec);

    if (fp == NULL)
    {
        if (stat(m_LogPath, &fsstat))
        {
            mkdir(m_LogPath, 00644);
        }
		
        sprintf(m_LogPathInfo0, "%s/Ss7Link.0.log", m_LogPath);
		
        if ((fp = fopen(m_LogPathInfo0, "a+")) == NULL)
        {
            syslog(LOG_ERR , "fopen(%s)=%s", m_LogPathInfo0, strerror(errno));
            return ;
        }
    }
	if (msg != NULL)
	{
		char sztmp[4096];
		memset(sztmp,0,sizeof(sztmp));
		snprintf(sztmp,sizeof(sztmp)-1,"\n%02d-%02d %02d:%02d:%02d:%03d=>%s",
			newptm->tm_mon + 1,
			newptm->tm_mday,
			newptm->tm_hour,
			newptm->tm_min,
			newptm->tm_sec,
			valtime.tv_usec / 1000,
            msg);
		fwrite(sztmp,strlen(sztmp),1,fp);
		/*fprintf(fp, "\n%02d-%02d %02d:%02d:%02d:%03d=>%s",
			
			newptm->tm_mon + 1,
			newptm->tm_mday,
			newptm->tm_hour,
			newptm->tm_min,
			newptm->tm_sec,
			valtime.tv_usec / 1000,
			msg);*/
	}
	
    fflush(fp);
    logs = (++logs) % 3;
	
    if (!logs)
    {
        if (!stat(m_LogPathInfo0, &fsstat))
        {
            if (fsstat.st_size > 1024*1024*1)
            {
                if (fclose(fp))
                {
                    syslog(LOG_ERR , "fclose(%s)=%s", m_LogPathInfo0, strerror(errno));
					fp = NULL;	//关闭文件失败也要置为空，因为文件句柄已失效！
                    return ;
                }
				
                fp = NULL;
				
                {
                    int i;
					
                    for (i = 0; i >= 0; i--)
                    {
                        sprintf(fname_pre, "%s/Ss7Link.%u.log", m_LogPath, i);
                        sprintf(fname_next, "%s/Ss7Link.%u.log", m_LogPath, i + 1);
						
                        if (!stat(fname_pre, &fsstat))
                        {
                            rename(fname_pre, fname_next);
                        }
                    }
                }
				
            }
			
        }
		
    }
}

void Close_msu_file()
{
	if (pMsuInfoFile != NULL)
	{    
		fclose(pMsuInfoFile);
		pMsuInfoFile = NULL;
	}
}

BOOL Deal_msu_file(tm* pSysTime, FILE* pFile, DWORD* pdwCurSize, tm* pOldSysTime)
{
		char szPathName[MAX_PATH];
		char szFileName[MAX_PATH];
		DWORD dwIndex[MSUINFO_FILEINDEX_SIZE];
		WORD wCurPos, w;
		
		if (pFile != NULL)
		{
				fclose(pFile);
				pFile = NULL;
		}
		*pdwCurSize = 0;
		memset(szPathName, 0, MAX_PATH);
		memset(szFileName, 0, MAX_PATH);
		
		//GetCurrentDirectory(MAX_PATH, szPathName); //靠靠靠糠靠
//		wsprintf(szFileName, "/var/log/ss7log/%d%d%d.msu", pSysTime->tm_year+1900, pSysTime->tm_mon+1, pSysTime->tm_mday);
		if(access("/var/log/ss7log",F_OK) != 0)
		{
			mkdir("/var/log/ss7log",00644);
		}
		wsprintf(szFileName, "/var/log/ss7log/msu0.msu");

		//  strcat(szPathName, "\\log");
		//  strcat(szPathName, szFileName);
		memcpy(pOldSysTime, pSysTime, sizeof(struct tm));
		//pMsuInfoFile = fopen(szPathName, "a+b"); //靠靠靠靠靠靠靠靠
		//pMsuInfoFile = fopen(szFileName, "a+b"); //靠靠靠靠靠靠靠靠
		//modify by ym 2014/06/17
		pMsuInfoFile = fopen(szFileName, "w+b");
		if (pMsuInfoFile == NULL)
		{
				return FALSE;
		}
		fseek(pMsuInfoFile, 0L, SEEK_END);
		if (ftell(pMsuInfoFile) >= MSUINFO_FILEINDEX_SIZE*sizeof(DWORD))
		{
				fseek(pMsuInfoFile, 0L, SEEK_SET);
				fread(&dwIndex, sizeof(DWORD), MSUINFO_FILEINDEX_SIZE, pMsuInfoFile);
				if (pMsuInfoFile != NULL)
				{
						fclose(pMsuInfoFile);
						pMsuInfoFile = NULL;
				}
				
				//wCurPos = pSysTime->wHour * 6 + pSysTime->wMinute / 10;
				wCurPos = pSysTime->tm_hour * 6 + pSysTime->tm_min / 10;
				for (w = wCurPos + 1; w < MSUINFO_FILEINDEX_SIZE; w++)
				{
						if (dwIndex[w] > 0)
								break;
				}    
				
				if (w == MSUINFO_FILEINDEX_SIZE)
				{    
						pMsuInfoFile = fopen(szFileName, "r+b");
						if (pMsuInfoFile == NULL)
						{    
								return FALSE;
						}    
#ifdef CONVERTHIGHLOW
						convertHighLow((char *)&dwIndex[wCurPos],4);
#endif
						*pdwCurSize = dwIndex[wCurPos];
						return TRUE;
				}    
		}    
		if (pMsuInfoFile != NULL)
		{    
				fclose(pMsuInfoFile);
				pMsuInfoFile = NULL;
		}//    
		pMsuInfoFile = fopen(szFileName, "w+b");
		
		if (pMsuInfoFile == NULL)
		{
				return FALSE;
		}
		fseek(pMsuInfoFile, 0L, SEEK_SET);
		DWORD dwConst[MSUINFO_FILEINDEX_SIZE];
		memset(dwConst, 0, MSUINFO_FILEINDEX_SIZE*sizeof(DWORD));
		fwrite(dwConst, sizeof(DWORD), MSUINFO_FILEINDEX_SIZE, pMsuInfoFile);
		*pdwCurSize = 0;
		return TRUE;
}
BOOL WriteMsuToFile(UCHAR* pucBuf, WORD wLen, tm* pSystemTime)
{	
	    static char fname_pre[256];
        static char fname_next[256];
		struct stat fsstat;

		static struct tm* system_time;
		struct timeval valtime;
		gettimeofday(&valtime, NULL);
		//long sec = valtime.tv_sec + (g_nNTPZone-1200)*36;
		//system_time = gmtime(&sec);
		system_time = localtime(&valtime.tv_sec);	     
		if (pMsuInfoFile == NULL)
				return FALSE;
		
		fseek(pMsuInfoFile, 0L, SEEK_END);
		int nFileSize = ftell(pMsuInfoFile);
		if (nFileSize > m_msu_file_size)
		{
			if (fclose(pMsuInfoFile))
            {
                syslog(LOG_ERR , "fclose msu error=%s", strerror(errno));
				pMsuInfoFile = NULL;	//关闭文件失败也要置为空，因为文件句柄已失效！
                return FALSE;
            }

            pMsuInfoFile = NULL;

            int i;

            for (i = m_total_msu_files - 1; i >= 0; i--)
            {
                sprintf(fname_pre, "/var/log/ss7log/msu%u.msu", i);
                sprintf(fname_next, "/var/log/ss7log/msu%u.msu", i + 1);

                if (!stat(fname_pre, &fsstat))
                {
                    rename(fname_pre, fname_next);
                }
            }
			if (!Deal_msu_file(system_time, pMsuInfoFile, &dwCurBlockSize, &OldSysTime))
			{
				char szDbg[50];
				sprintf(szDbg,"open msu_file failed \n");
				debug_print(LOG_ERR,szDbg);
		}
		}
		 
		fwrite(pucBuf, 1, wLen, pMsuInfoFile);
		dwCurBlockSize += (DWORD)wLen;
	
		fseek(pMsuInfoFile, ((pSystemTime->tm_hour) * 6 + (pSystemTime->tm_min) / 10)*sizeof(DWORD), SEEK_SET);
#ifdef CONVERTHIGHLOW
		DWORD CVCurBlockSize = dwCurBlockSize;
		convertHighLow((char *)&CVCurBlockSize,4);
		fwrite(&CVCurBlockSize, sizeof(DWORD), 1, pMsuInfoFile);
#else
		fwrite(&dwCurBlockSize, sizeof(DWORD), 1, pMsuInfoFile);
#endif
		if (dwSaveMsuInfoCnt >= SAVEMSUINFO_PERIOD)
		{
				dwSaveMsuInfoCnt = 0;
				if (fflush(pMsuInfoFile) == EOF)
						return FALSE;
						
		}
		return TRUE;
}

void MonitorExit()

{

    bRun = 0;
	if(time_th)
	{
	  pthread_join(time_th, NULL);
	}
    if (nIsSsmStartCtiOK == 0) SsmCloseCti();

    if (bSs7ServerStarted) CloseSs7Server();

    //syslog(LOG_INFO, "ss7bg closed");
	debug_print(LOG_INFO,"ss7bg closed");
	write_pcm_log("NO.7 server exited normally!");
	write_pcm_log_cn("7号服务器正常退出!");
    closelog();
    exit(0);
}

void MonitorClose()
{
    bRun = 0;
    pthread_join(time_th, NULL);
    //fprintf(stderr,"CloseUpdServer");
    CloseUdpServer();
    //fprintf(stderr,"CloseUpdServer OK");

    if (nIsSsmStartCtiOK == 0) SsmCloseCti();

    if (bSs7ServerStarted) CloseSs7Server();
if (pSrvrInfo && pSrvrInfo->bDblGtwy && pSrvrInfo->ucState == SS_MASTER)
        {
            if (!GwSwitch())
            {
                //fprintf(stderr,"\nGwSwitch Failed");
            }
            else
            {
                //fprintf(stderr,"\nGwSwitch OK");
            }
        }

   
	if(pMsuInfoPcapFile != NULL)
	{
       fclose(pMsuInfoPcapFile);
	   pMsuInfoPcapFile = NULL;
	}
    //syslog(LOG_INFO | LOG_LOCAL6, "ss7bg restart");
	debug_print(LOG_INFO,"ss7bg restart");
	write_pcm_log("NO.7 server exited normally!");
	write_pcm_log_cn("7号服务器正常退出!");
}

#if 0
void CreateWin(WINDOW *win, int lines, int cols, int y, int x, char *name)
{
}

void CloseWin(WINDOW *win)
{
}

#endif

void InitErrLogList()
{
}

void GrabSs7Info(Ss7Info_T*  pSs7Info)
{
    int i;
    int k;
    PIP pIp;
    PSS7LINK pNew;
    //Grab Client Info
    pSs7Info->MaxClient = pSrvrInfo->ucMaxClient;
    pSs7Info->MaxLink = pSrvrInfo->nMaxSs7Link;

    for (i = 0; i < pSrvrInfo->ucMaxClient; i++)
    {
        pIp = &(pClient + i)->Ip;
#if 0
        sprintf(&(pLinkInfo->Ss7ClientInfo[i].IpAddr),
                "%d.%d.%d.%d", pIp->field.dwA, pIp->field.dwB,
                pIp->field.dwC, pIp->field.dwD);

        if ((pClient + i)->bActive)
            sprintf(&(pLinkInfo->Ss7ClientInfo[i].Status),
                    "Connected");
        else
            sprintf(&(pLinkInfo->Ss7ClientInfo[i].Status),
                    "DisConnected");

#endif
        pSs7Info->ClientInfo[i].IpAddr.s_addr = pIp->dwIp;

        pSs7Info->ClientInfo[i].bConnected = (pClient + i)->bActive;
    }

    pSs7Info->bMaster = pSrvrInfo->bMaster;

    pSs7Info->bGw2Connected = pSrvrInfo->bGw2Connected;
    pSs7Info->GwState = pSrvrInfo->ucState;
}

bool WritePrivateProfileString(char *lpAppName,    // pointer to section name
                               char *lpKeyName,  // pointer to key name
                               char *lpString,   // pointer to string to add
                               linelink lpFileName  // pointer to initialization filename
                              )
{
    int nResult;

    nResult = modifyKey(lpAppName, lpKeyName, lpString, lpFileName);

    if (0 != nResult)
    {
        addKey(lpAppName, lpKeyName, lpString, lpFileName);
    }

// fWriteCfg(cfgfilename, lpFileName);
}

int modifyKey(const char *secName, const char *keyName, const char *newValue, const linelink head)
{
    assert(((head != NULL) && (secName != NULL)) && ((keyName != NULL) && (newValue != NULL)));
	
    linelink ptr = locateKey(head, secName, keyName);
	
    if (ptr == NULL)
        return -1;
    else
    {
        free(ptr->pcValue);
        ptr->pcValue = (char *)malloc(sizeof(char) * (strlen(newValue) + 1));
        memset(ptr->pcValue, 0x00, sizeof(char)*(strlen(newValue) + 1));
        strcpy(ptr->pcValue, newValue);
		
        return 0;
    }
}

linelink locateKey(const linelink head, const char *secName, const char *keyName)
{
    assert(((head != NULL) && (secName != NULL)) && (keyName != NULL));
	
    linelink ptr = locateSection(head, secName);
	
    if (ptr == NULL)
        return NULL;
	
    ptr = ptr->next;
	
    while ((ptr != NULL) && (ptr->nType != 1))
    {
        if ((ptr->nType == 2) && (strcmp(ptr->pcName, keyName) == 0))
            return ptr;
		
        ptr = ptr->next;
    }
	
    return NULL;
}

/* ------------------------------------------------------------------------- */
linelink locateSection(const linelink head, const char *secName)
{
    assert((head != NULL) && (secName != NULL));
	
    linelink ptr = head;
	
    while (ptr != NULL)
    {
		
		//   printf("ptr->pcName is %s\n", ptr->pcName);
		//   printf("secname is %s \n", secName);
        if ((ptr->nType == 1) && (strcmp(ptr->pcName, secName) == 0))
            return ptr;
		
        ptr = ptr->next;
    }
	
    return NULL;
}

linelink fInitCfg(char *pcFileName)
{
    FILE *fp;
    linelink head, ptr;

    head = ptr = NULL;

    assert(pcFileName != NULL);

    fp = fopen(pcFileName, "r");
// printf("file name is %s \n", pcFileName);

    if (fp == NULL)
        printf("open file failed");

    assert(fp != NULL);

    char buffer[MAX_LINE_LENGTH+1];

    memset(buffer, 0x00, MAX_LINE_LENGTH + 1);

    int i = 0;

    //while ((fReadLine(fp, buffer) >= 0) && (!feof(fp)))//masked by yy for SC-4444
	do 
    {
        char bufName[MAX_LINE_LENGTH+1];
        char bufValue[MAX_LINE_LENGTH+1];
        char bufComment[MAX_LINE_LENGTH+1];

        i++;
        //printf("i is %d \n",i);
        //printf("buffer is %s \n", buffer);
        memset(bufName, 0x00, MAX_LINE_LENGTH + 1);
        memset(bufValue, 0x00, MAX_LINE_LENGTH + 1);
        memset(bufComment, 0x00, MAX_LINE_LENGTH + 1);
        int nType;
        nType = strAnalyse(bufName, bufValue, bufComment, buffer, MAX_LINE_LENGTH);
	//printf("nType=%u  buffer=%s\n",nType,buffer);
        //printf("nType is %d \n", nType);

        if (nType > 0)
        {
            char *pcName = NULL;
            char *pcValue = NULL;
            char *pcComment = NULL;

            linelink t = (linelink)malloc(sizeof(linenode));
            assert(t != NULL);

            t->nType = nType;
            t->pcName = NULL;
            t->pcValue = NULL;
            t->pcComment = NULL;
            t->next = NULL;

            if (nType == 1)
                nType = 1;

            if (((nType == 1) || (nType == 2)) && (bufName[0] != '\0'))
            {
                pcName = (char *)malloc(sizeof(char) * (200));
                assert(pcName != NULL);

                strcpy(pcName, bufName);
                pcName[strlen(bufName)] = '\0';

                t->pcName = pcName;
            }

            if (nType == 2) //&& (bufValue[0] != '\0'))
            {
	        if(bufValue[0] != '\0')
		{
                    //pcValue=(char *)malloc(sizeof(char)*(200));
                    pcValue = (char *)malloc(sizeof(char) * (strlen(bufValue) + 1));
                    assert(pcValue != NULL);

                    strcpy(pcValue, bufValue);

                    pcValue[strlen(bufValue)] = '\0';

                    t->pcValue = pcValue;
		}
		else
		{
		    pcValue = (char *)malloc(sizeof(char) * (strlen(bufValue) + 1));
                    assert(pcValue != NULL);

                    strcpy(pcValue, bufValue);
		    
                    t->pcValue = pcValue;

		
		}
            }

            if (bufComment[0] != '\0')
            {
                //pcComment=(char *)malloc(sizeof(char)*(500));
                pcComment = (char *)malloc(sizeof(char) * (strlen(bufComment) + 1));
                assert(pcComment != NULL);

                strcpy(pcComment, bufComment);
                pcComment[strlen(bufComment)] = '\0';

                t->pcComment = pcComment;
            }

            if (head == NULL)
            {
                head = t;
                ptr = t;
            }
            else
            {


                ptr->next = t;
                ptr = t;

            }
        }
    }while ((fReadLine(fp, buffer) >= 0) && (!feof(fp)));//added by yy for SC-4444

    fclose(fp);

    return head;
}

int strAnalyse(char *pcName, char *pcValue, char *pcComment, const char *pcSource, int maxlength)
{
    assert(((pcName != NULL) && (pcValue != NULL)) && (pcComment != NULL));
    assert((pcSource != NULL) && (strlen(pcSource) <= maxlength));
	
    char temp[maxlength+1];
    memset(temp, 0x00, maxlength + 1);
	
    if (pcSource[0] == ';')
    {
        strcpy(pcComment, pcSource + 1);
        return 3;
    }
	
    /* COMMENT is prior to SECTION,KEY*/
	
    strSplitComment(temp, pcComment, pcSource, maxlength);
	
    if (temp[0] == '\0')
    {
		//  if(pcComment[0]!='\0')
        return 3;
		//  else
		//   return -1;
    }
	
    /*SECTION is prior to KEY*/
    else if (strGetSection(pcName, temp, maxlength) == 0)
        return 1;
	
    /*KEY is prior to others*/
    else if ((strGetKeyAndValue(pcName, pcValue, temp, maxlength)) == 0)
        return 2;
	
    return -1;
}

int strSplitComment(char *pcNComment, char *pcComment, const char *pcSource, int maxlength)
{
    char source[20];
    //strcpy(source, pcSource);
    assert((pcNComment != NULL) && (pcComment != NULL));
    assert((pcSource != NULL) && (strlen(source) <= maxlength));
	
    /*locate the index of COMMENT_FLAG*/
    int i = 0;
	
    while ((pcSource[i] != COMMENT_FLAG) && (i < strlen(pcSource)))
        i++;
	
    /*save result*/
    int j = 0;
	
    for (j = 0;j < i;j++)
        pcNComment[j] = pcSource[j];
	
    pcNComment[j] = '\0';
	
	
    for (j = i + 1;j < strlen(pcSource);j++)
        pcComment[j-i-1] = pcSource[j];
	
    pcComment[j-i-1] = '\0';
	
	
    char temp[maxlength+1];
	
    memset(temp, 0x00, maxlength + 1);
	
    strcpy(temp, pcNComment);
	
    strTrimSpace(pcNComment, temp, maxlength);
	
    strcpy(temp, pcComment);
	
    strTrimSpace(pcComment, temp, maxlength);
	
    return 0;
}

int  strTrimSpace(char *pcResult, const char *pcSource, int maxlength)
{
    assert(pcResult != NULL);
    assert((pcSource != NULL) && (strlen(pcSource) <= maxlength));
	
    /*delete the head space&TAB */
    int i = 0;
    //char source[20];
    //strcpy(source, pcSource);
	
    while (((32 == (pcSource[i])) || (9 == (pcSource[i]))) && (i < strlen(pcSource)))
        i++;
	
    /*delete the tail space&TAB&'\r' */
    int j = strlen(pcSource) - 1;
	
    while (((32 == pcSource[j]) || (9 == pcSource[j]) || ('\r' == pcSource[j])) && (j >= 0))
        j--;
	
    /*save result*/
    int k = 0;
	
    for (k = 0;k <= j - i;k++)
        pcResult[k] = pcSource[i+k];
	
    pcResult[k] = '\0';
	
    return 0;
}

int strGetSection(char *pcResult, const char *pcSource, int maxlength)
{
    int i;
    int len;
	
	
    assert(pcResult != NULL);        assert((pcSource != NULL) && (strlen(pcSource) <= maxlength));
	
    if (strlen(pcSource) > 2)
    {
        int l = strlen(pcSource);
        int len = l - 1;
		
        if ((pcSource[0] == SECTION_START_FLAG) && (pcSource[len] == SECTION_END_FLAG))
        {
            for (i = 0;i < len - 1;i++)
                pcResult[i] = pcSource[i+1];
			
            pcResult[i] = '\0';
			
            //printf("result is %s\n", pcResult);
            char temp[maxlength+1];
			
            memset(temp, 0x00, maxlength + 1);
			
            strcpy(temp, pcResult);
			
            strTrimSpace(pcResult, temp, maxlength);
			
            len = strlen(pcSource);
			
            //printf("sec len is %d \n", len);
            if (pcResult[0] != '\0')
                return 0;
        }
    }
	
    return -1;
}

int addKey(const char *secName, const char *keyName, const char *keyValue, const linelink head)
{
    assert(((head != NULL) && (secName != NULL)) && ((keyName != NULL) && (keyValue != NULL)));
	
    linelink ptr = locateSection(head, secName);
	
    if (ptr == NULL)
        ptr = addSection(head, secName);
	
    if (ptr == NULL)
        return -1;
    else
    {
        linelink t = (linelink)malloc(sizeof(linenode));
        assert(t != NULL);
		
        t->nType = 2;
		
        t->pcName = (char *)malloc(sizeof(char) * (strlen(keyName) + 1));
        memset(t->pcName, 0x00, sizeof(char)*(strlen(keyName) + 1));
        strcpy(t->pcName, keyName);
		
        t->pcValue = (char *)malloc(sizeof(char) * (strlen(keyValue) + 1));
        memset(t->pcValue, 0x00, sizeof(char)*(strlen(keyValue) + 1));
        strcpy(t->pcValue, keyValue);
		
        t->pcComment = NULL;
		
        t->next = ptr->next;
        ptr->next = t;
		
        return 0;
    }
}

int  fReadLine(FILE *fp, char *buffer)
{
    int  i = 0;
	
    if (fgets(buffer, MAX_LINE_LENGTH, fp) == NULL)
    {
        i = strlen(buffer);
		
        if (feof(fp) != 0)
        {
            if (i == 0) return -1;          /* EOF */
        }
        else return -2;                         /* error */
    }
	
    i = strlen(buffer);
	
    if (i > 0 && (buffer[i-1] == '\n'))
        buffer[--i] = '\0';
	
    return i;
}

linelink addSection(const linelink head, const char *secName)
{
    assert((head != NULL) && (secName != NULL));
	
    int nType = 1;
    linelink t = (linelink)malloc(sizeof(linenode));
    assert(t != NULL);
    t->nType = nType;
    t->pcName = NULL;
    t->pcValue = NULL;
    t->pcComment = NULL;
    t->next = NULL;
	
    linelink ptr = head;
	
    while (ptr ->next != NULL)
        ptr = ptr -> next;
	
    t->pcName = (char *)malloc(sizeof(char) * (strlen(secName) + 1));
	
    memset(t->pcName, 0x00, sizeof(char)*(strlen(secName) + 1));
	
    strcpy(t->pcName, secName);
	
    t->nType = nType;
	
    ptr->next = t;
	
    ptr = t;
	
    return ptr;
	
}

int strGetKeyAndValue(char *pcKey, char *pcValue, const char *pcSource, int maxlength)
{
    assert(pcValue != NULL);
    assert(pcKey != NULL);
    assert((pcSource != NULL) && (strlen(pcSource) <= maxlength));
	
    char temp[maxlength+1];
    memset(temp, 0x00, maxlength + 1);
	
    char keyTemp[maxlength+1];
    char valueTemp[maxlength+1];
	
    memset(keyTemp, 0x00, maxlength + 1);
    memset(valueTemp, 0x00, maxlength + 1);
    /*locate the index of KEY_FLAG*/
    int i = 0;
	
    while ((KEY_FLAG != pcSource[i]) && (i < strlen(pcSource)))
        i++;
	
    /*get key name*/
    int j = 0;
	
    for (j = 0;j < i;j++)
        keyTemp[j] = pcSource[j];
	
    keyTemp[j] = '\0';
	
    strcpy(temp, keyTemp);
	
    //printf("key is %s\n", temp);
    strTrimSpace(keyTemp, temp, maxlength);
	
    if (keyTemp[0] == '\0')
        return -1;
	
    /*get key value*/
    for (j = i + 1;j < strlen(pcSource);j++)
        valueTemp[j-i-1] = pcSource[j];
	
    valueTemp[j-i-1] = '\0';
	
    strcpy(temp, valueTemp);
	
    //printf("key is %s\n", temp);
    strTrimSpace(valueTemp, temp, maxlength);
	
#if 0
    if (valueTemp[0] == '\0')
    {
		bLn = true;  
        //return -1;  //masked by byl becase of string
    }
#endif    
	
    /*save result*/
    strcpy(pcKey, keyTemp);
	
    strcpy(pcValue, valueTemp);
	
    return 0;
}

void fCloseCfg(linelink head)
{
    linelink ptr = head;
	
    while (ptr != NULL)
    {
        linelink temp = ptr;
        ptr = ptr->next;
		
        if (temp->pcName != NULL) free(temp->pcName);
		
        if (temp->pcValue != NULL) free(temp->pcValue);
		
        if (temp->pcComment != NULL) free(temp->pcComment);
		
        free(temp);
    }
	
    head = NULL;
}

void fWriteCfg(char *filename, linelink head)
{
    assert(head != NULL);
	
    FILE *fp;
    linelink ptr = head;
	
    fp = fopen(filename, "w");
    assert(fp != NULL);
	
    while (ptr != NULL)
    {
        char buf[MAX_LINE_LENGTH+1];
        memset(buf, 0x00, MAX_LINE_LENGTH + 1);
		
        int i = 0;
        int j = 0;
		
        if (ptr->nType == 1)
        {
            buf[i++] = SECTION_START_FLAG;
			
            for (j = 0;j < strlen(ptr->pcName);j++)
                buf[i++] = ptr->pcName[j];
			
            buf[i++] = SECTION_END_FLAG;
//不需要写comment			
#if 0
            if (ptr->pcComment != NULL)
            {
                buf[i++] = '\t';
                buf[i++] = COMMENT_FLAG;
				
                for (j = 0;j < strlen(ptr->pcComment);j++)
                    buf[i++] = ptr->pcComment[j];
            }
#endif
			
            buf[i] = '\0';
        }
        else if (ptr->nType == 2)
        {
			//                        buf[i++]='\t';
			
            for (j = 0;j < strlen(ptr->pcName);j++)
                buf[i++] = ptr->pcName[j];
			
			//                        buf[i++]=' ';
            buf[i++] = KEY_FLAG;
			
			//                        buf[i++]=' ';
			
            if (NULL != ptr->pcValue)
            {
                for (j = 0;j < strlen(ptr->pcValue);j++)
                    buf[i++] = ptr->pcValue[j];
            }
//不需要写comment			
#if 0
            if (ptr->pcComment != NULL)
            {
                buf[i++] = '\t';
                buf[i++] = COMMENT_FLAG;
				
                for (j = 0;j < strlen(ptr->pcComment);j++)
                    buf[i++] = ptr->pcComment[j];
            }
#endif
			
            buf[i] = '\0';
        }
        else
        {
//不需要写comment			
#if 0

            if (NULL != ptr->pcComment)
            {
                buf[i++] = COMMENT_FLAG;
				
                for (j = 0;j < strlen(ptr->pcComment);j++)
                    buf[i++] = ptr->pcComment[j];
            }
#endif

			
            buf[i] = '\0';
        }
		
        if(i != 0){
        	fputs(buf, fp);

        	if (i < 1 || '\n' != buf[i-1])
        		fputs("\n", fp);
        }
        ptr = ptr->next;
		
		//                if((ptr!=NULL)&&(ptr->nType==1))
		//                      fputs("\n", fp);
    }
	
    fclose(fp);
}



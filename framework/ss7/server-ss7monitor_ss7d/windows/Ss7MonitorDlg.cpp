// Ss7MonitorDlg.cpp : implementation file
//

#include "stdafx.h"

#include "Ss7ServerApi.h"
#include "ShpA3API.h"

#include "Ss7Monitor.h"
#include "Ss7MonitorDlg.h"
#include "ioctl.h"
#include "Watchdog.h"
#include "direct.h" //added by yxh for 修改MSU写入文件方式, 2003.11.10
#include <errno.h> //added by yxh for 修改MSU写入文件方式, 2003.11.10
#include "ISUP.h"//added by yxh for isup,2003.9.20
#include <time.h>
#include <winsvc.h>

#define   MaxFileSize 4*1024*1024
/****start added by tlg for 2012.04.16****/
extern CSs7MonitorDlg dlg;
char szPath[1024];
char *pServiceName = "Ss7Monitor_Srv";
char *pDisplayName = "Ss7Monitor";
void   WINAPI   ServiceMain(DWORD   argc,   LPTSTR   *argv);
void WINAPI ServiceCtrlHandler(DWORD Opcode);
SERVICE_STATUS   m_ServiceStatus; 
SERVICE_STATUS_HANDLE   m_ServiceStatusHandle;
/****end added by tlg for 2012.04.16****/
BOOL  bDllSs7ServerIsLoaded = FALSE;
BOOL  bSs7ServerStarted = FALSE;
BOOL  bDllShpA3IsLoaded = FALSE;
int   nIsSsmStartCtiOK = -1;

L3CMD   L3CmdOld[MAX_SS7LINK];
SS7LINK   OldSs7LinkInfo[MAX_SS7LINK];
SS7CLIENT  OldClientInfo[MAX_SS7_CLIENT];
PSERVER_INFO pSrvrInfo;
PSS7LINK  pSs7LinkInfo;
PLINKSET  pLinkSet;
PDPC   pDpc;
PSS7CLIENT  pClient;
BOOL   bConfigAsGateway;
char   szDbgVw[500];

BOOL  TransformSp14ToSp24(PMSU pSource, PMSU pResult);//added by ouyang for ss7支持14位点码,2003.10.21

// Ss7monitor watchdog
BOOL    bEnableWatchdog;
PORT_WRITE_INPUT InputBuffer;

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CAboutDlg dialog used for App About

class CAboutDlg : public CDialog
{
public:
    CAboutDlg();

// Dialog Data
    //{{AFX_DATA(CAboutDlg)
    enum { IDD = IDD_ABOUTBOX };
    //}}AFX_DATA

    // ClassWizard generated virtual function overrides
    //{{AFX_VIRTUAL(CAboutDlg)
protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
    //}}AFX_VIRTUAL

// Implementation
protected:
    //{{AFX_MSG(CAboutDlg)
    virtual BOOL OnInitDialog();
    //}}AFX_MSG
    DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialog(CAboutDlg::IDD)
{
    //{{AFX_DATA_INIT(CAboutDlg)
    //}}AFX_DATA_INIT
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CAboutDlg)
    //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
    //{{AFX_MSG_MAP(CAboutDlg)
    //}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CSs7MonitorDlg dialog

CSs7MonitorDlg::CSs7MonitorDlg(CWnd* pParent /*=NULL*/)
        : CDialog(CSs7MonitorDlg::IDD, pParent), bSetSystemTray(FALSE)
{
    //{{AFX_DATA_INIT(CSs7MonitorDlg)
    m_AutoTranslate = TRUE;
    m_ShowSNM = TRUE;
    m_ShowSNT = TRUE;
    m_EnDisplayL32Msu = FALSE;
    m_EnDisplayL23Msu = FALSE;
    m_WriteToFile = FALSE;
    m_bShowDPCOPC = FALSE;
    //}}AFX_DATA_INIT
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CSs7MonitorDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CSs7MonitorDlg)
    DDX_Control(pDX, IDC_DPCLIST, m_DpcList);
    DDX_Control(pDX, IDC_BUTTON_GwSwitch, m_GwSwitch);
    DDX_Control(pDX, IDC_LIST_CLIENT, m_Client);
    DDX_Control(pDX, IDC_LIST_LOG, m_ListLog);
    DDX_Control(pDX, IDC_MTP2_STATUS, m_Mtp2StatusList);
    DDX_Control(pDX, IDC_TX_MSU_LIST, m_TxMsuList);
    DDX_Control(pDX, IDC_RCV_MSU_LIST, m_RcvMsuList);
    DDX_Control(pDX, IDC_TRUNKSTATE, m_Ss7PcmList);
    DDX_Check(pDX, IDC_CHECK_AutoTranslate, m_AutoTranslate);
    DDX_Check(pDX, IDC_CHECK_ShowSNM, m_ShowSNM);
    DDX_Check(pDX, IDC_CHECK_ShowSNT, m_ShowSNT);
    DDX_Check(pDX, IDC_CHECK_EnDisplayL32Msu, m_EnDisplayL32Msu);
    DDX_Check(pDX, IDC_CHECK_EnDisplayL23Msu, m_EnDisplayL23Msu);
    DDX_Check(pDX, IDC_CHECK_WriteToFile, m_WriteToFile);
    DDX_Check(pDX, IDC_CHECK_SHOW_DPCOPC, m_bShowDPCOPC);
    //}}AFX_DATA_MAP
}

//added by xxb, for ss7monitor.exe界面无法显示, 2005.10.12
const UINT WM_TASKBARCREATED = ::RegisterWindowMessage(_T("TaskbarCreated"));
BEGIN_MESSAGE_MAP(CSs7MonitorDlg, CDialog)
    //{{AFX_MSG_MAP(CSs7MonitorDlg)
    ON_WM_SYSCOMMAND()
    ON_WM_PAINT()
    ON_WM_QUERYDRAGICON()
    ON_WM_DESTROY()
    ON_WM_TIMER()
    ON_BN_CLICKED(IDC_CHECK_AutoTranslate, OnCHECKAutoTranslate)
    ON_WM_CREATE()
    ON_BN_CLICKED(IDC_CHECK_ShowSNM, OnCHECKShowSNM)
    ON_BN_CLICKED(IDC_CHECK_ShowSNT, OnCHECKShowSNT)
    ON_BN_CLICKED(IDC_CHECK_EnDisplayL32Msu, OnCHECKEnDisplayL32Msu)
    ON_BN_CLICKED(IDC_CHECK_EnDisplayL23Msu, OnCHECKEnDisplayL23Msu)
    ON_BN_CLICKED(IDC_BUTTON_GwSwitch, OnBUTTONGwSwitch)
    ON_BN_CLICKED(IDC_CHECK_WriteToFile, OnCHECKWriteToFile)
    ON_BN_CLICKED(IDC_CHECK_SHOW_DPCOPC, OnCheckShowDpcopc)
    ON_REGISTERED_MESSAGE(WM_TASKBARCREATED, OnTaskBarCreated)
	ON_BN_CLICKED(IDC_Registration_System, OnRegistrationSystem)
	ON_BN_CLICKED(IDC_Cancellation_Service, OnCancellationService)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CSs7MonitorDlg message handlers


#define TIMER_PERIOD 100
//+++START+++ added by yxh for 修改MSU写入文件方式, 2003.11.10
const DWORD MSUINFO_FILEINDEX_SIZE = 144;
const DWORD SAVEMSUINFO_PERIOD    = 3 * 1000 / TIMER_PERIOD;   //3秒存盘一次
//+++ END +++ added by yxh for 修改MSU写入文件方式, 2003.11.10

void CSs7MonitorDlg::InitLab()
{
    SetWindowText(Ss7MonitorLab1);

    SetEngWinLab(this, IDC_STATIC_SS7M2         , Ss7MonitorLab2);
    SetEngWinLab(this, IDC_STATIC_SERVERIP      , Ss7MonitorLab3);
    SetEngWinLab(this, IDC_CHECK_EnDisplayL32Msu, Ss7MonitorLab4);
    SetEngWinLab(this, IDC_CHECK_EnDisplayL23Msu, Ss7MonitorLab5);
    SetEngWinLab(this, IDC_CHECK_ShowSNT        , Ss7MonitorLab6);
    SetEngWinLab(this, IDC_CHECK_ShowSNM        , Ss7MonitorLab7);
    SetEngWinLab(this, IDC_CHECK_AutoTranslate  , Ss7MonitorLab8);
    SetEngWinLab(this, IDC_CHECK_WriteToFile    , Ss7MonitorLab9);
    SetEngWinLab(this, IDC_CHECK_SHOW_DPCOPC    , Ss7MonitorLab10);
    SetEngWinLab(this, IDC_BUTTON_GwSwitch      , Ss7MonitorLab11);
    SetEngWinLab(this, IDOK                     , Ss7MonitorLab12);
	SetEngWinLab(this, IDC_Registration_System  , Ss7MonitorLab13);
	SetEngWinLab(this, IDC_Cancellation_Service , Ss7MonitorLab14);
}

void init_pcap_file(FILE* f)
{
	pcap_file_header pcapISDNFileHeader;
	pcapISDNFileHeader.magic = 0xa1b2c3d4;
	pcapISDNFileHeader.version_major = 2;
	pcapISDNFileHeader.version_minor = 4;
	pcapISDNFileHeader.thiszone = 0;
	pcapISDNFileHeader.sigfigs = 0;
	pcapISDNFileHeader.snaplen = 102400;
	pcapISDNFileHeader.linktype = 141;

	DWORD dw;
	dw = sizeof(pcapISDNFileHeader);

	fwrite(&pcapISDNFileHeader, dw, 1, f);
	fflush(f);
}

void dump_pcap(FILE* f, int len, BYTE *buf)
{  
	SYSTEMTIME t1;
	GetLocalTime(&t1);
	pcap_pakect pcapPakect;
	pcapPakect.pcapPktHdr.ts.GMTtime = time(NULL);
	pcapPakect.pcapPktHdr.ts.microTime = t1.wMilliseconds;
	pcapPakect.pcapPktHdr.caplen = len;
	pcapPakect.pcapPktHdr.len = len;
	pcapPakect.pcapPktBody = buf;
	DWORD dw;
	dw = sizeof(pcapPakect.pcapPktHdr);

	fwrite(&pcapPakect.pcapPktHdr, dw, 1, f);
	fflush(f);
	fwrite(pcapPakect.pcapPktBody, len, 1, f);
	fflush(f);
}

void pchartobyte(char* msg, BYTE* bt)
{
	for (int i=0;i<(strlen(msg)/3);i++)
	{
		char c[4];
		memcpy(c,msg+i*3,3);
		c[3]='\0';
		unsigned char value;
		sscanf(c,"%x",&value);//将CString表示的十六进制字符串转换成十六进制数
		bt[i] = value;
	}
}

BOOL CSs7MonitorDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    g_dwLanguageConversion = GetThreadLocale();

    if (g_dwLanguageConversion != g_dwCHINESE_SIMPLIFIED)
    {
        SetThreadLocale(MAKELANGID(LANG_ENGLISH, SUBLANG_DEFAULT));

//	masked by jyp for sc-2976, 2009-12-7
//	Modified label by auto loading english resource
//        InitLab();
    }

    // Add "About..." menu item to system menu.

    // IDM_ABOUTBOX must be in the system command range.
    ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);

    ASSERT(IDM_ABOUTBOX < 0xF000);

    CMenu* pSysMenu = GetSystemMenu(FALSE);

    if (pSysMenu != NULL)
    {
        CString strAboutMenu;
        strAboutMenu.LoadString(IDS_ABOUTBOX);

        if (!strAboutMenu.IsEmpty())
        {
            pSysMenu->AppendMenu(MF_SEPARATOR);
            pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
        }
    }

    SetIcon(m_hIcon, TRUE);   // Set big icon

    SetIcon(m_hIcon, FALSE);  // Set small icon

    // TODO: Add extra initialization here

    //+++START+++ masked by yxh for 修改MSU写入文件方式, 2003.11.10
    /*
    pFile[0]=NULL;
    pFile[1]=NULL;
    FileIndex[0]=0;
    FileIndex[1]=0;
    */
    //+++ END +++ masked by yxh for 修改MSU写入文件方式, 2003.11.10

    //+++START+++ added by yxh for 修改MSU写入文件方式, 2003.11.10
    pMsuInfoFile = NULL;
	pMsuInfoPcapFile = NULL;
    pRunInfoFile = NULL;
    dwCurBlockSize = 0;
    dwSaveMsuInfoCnt = 0;

    char szPathName[MAX_PATH];
    char szFileName[MAX_PATH]; //added by cxq for Ss7RunInfo.log, 2007.10.16
	char szPcapPathName[MAX_PATH];
	char szPcapFileName[MAX_PATH];
    SYSTEMTIME system_time;
    CString    cString1, cString2;
	CString		strCmdLine;

    //创建文件夹：log
    memset(szPathName, 0, MAX_PATH);
    GetModuleFileName(NULL,szPathName,MAX_PATH);
	char *p = &szPathName[strlen(szPathName)-1];
    while (*p != '\\') p--;
    if (p) *p = '\0';
    strcat(szPathName, "\\log");

    if (_mkdir(szPathName) == -1 && errno != EEXIST)  //创建文件夹，创建失败而且失败原因不是文件夹已经存在
    {
        cString1.LoadString(IDS_FailToCLF);
        cString2.LoadString(IDS_Alarm);

        MessageBox(cString1, cString2, MB_OK | MB_ICONSTOP);
        //MessageBox("创建存放日志文件的文件夹失败", "警告", MB_OK|MB_ICONSTOP);
        return FALSE;
    }

    GetLocalTime(&system_time);

    //打开运行日志文件
    //+++start+++ added by cxq for Ss7RunInfo.log, 2007.10.16
    wsprintf(szFileName, "\\%04d%02d%02d-%02d%02d%02dSs7RunInfo.log", 
		system_time.wYear, system_time.wMonth, system_time.wDay,system_time.wHour,system_time.wMinute,system_time.wSecond);
    strcat(szPathName, szFileName);
// strcat(szPathName, "\\Ss7RunInfo.log");
    //+++ end +++ added by cxq for Ss7RunInfo.log, 2007.10.16
    pRunInfoFile = fopen(szPathName, "a+t");

    if (pRunInfoFile == NULL)
	{
		wsprintf(szStr, "Can not create log file:%s,errorno=%d", szPathName,errno);
		AfxMessageBox(szStr);
		PostQuitMessage(0);
        return FALSE;
	}
    //打开MsuInfo文件
    //masked by yxh for Ss7Monitor write msu bug, 2004.04.21
    /*
    if(!GetCurFileHandle(&system_time, pMsuInfoFile, &dwCurBlockSize, &OldSysTime))
     return FALSE;
    */
    //+++ END +++ added by yxh for 修改MSU写入文件方式, 2003.11.10


    char CfgFileName[MAX_PATH];

//+++BEGIN+++ added by xxb,for 程序自动启动找不到配置文件,2004.09.17
    GetModuleFileName(NULL, CfgFileName, _MAX_PATH);

    p = &CfgFileName[strlen(CfgFileName)-1];

    while (*p != '\\') p--;

    if (p) *p = '\0';

//+++END+++ added by xxb,for 程序自动启动找不到配置文件,2004.09.17

//masked by xxb,for 程序自动启动找不到配置文件,2004.09.17
// GetCurrentDirectory(MAX_PATH,CfgFileName);
    lstrcat(CfgFileName, "\\Ss7Server.ini");

    HANDLE h = CreateFile(CfgFileName, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);

    if (h == INVALID_HANDLE_VALUE)
    {
        GetWindowsDirectory(CfgFileName, MAX_PATH);
        lstrcat(CfgFileName, "\\Ss7Server.ini");
        h = CreateFile(CfgFileName, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);

        if (h == INVALID_HANDLE_VALUE)
        {
            cString1.LoadString(IDS_Server_InitFail);
            wsprintf(szStr, cString1, "\\Ss7Server.ini");
            //wsprintf(szStr,"SS7服务器初始化失败：找不到配置文件%s","\\Ss7Server.ini");
            AfxMessageBox(szStr, MB_OK, 0);
			PostQuitMessage(0);
            return FALSE;
        }
    }

    CloseHandle(h);

    nTxMsuListMaxItem  = (int) GetPrivateProfileInt("Monitor", "TxMsuListMaxItem" , 50, CfgFileName);
    nRcvMsuListMaxItem = (int) GetPrivateProfileInt("Monitor", "RcvMsuListMaxItem", 50, CfgFileName);
    nListLogMaxItem    = (int) GetPrivateProfileInt("Monitor", "ListLogMaxItem"   , 50, CfgFileName);
    bConfigAsGateway   = (BOOL) GetPrivateProfileInt("Monitor", "ConfigAsGateway", 0, CfgFileName);

    bEnableWatchdog   = (BOOL) GetPrivateProfileInt("Watchdog", "EnableWatchdog", 0, CfgFileName);
	nLogToPcap = (int)GetPrivateProfileInt("Monitor","LogToPcap",0,CfgFileName);
	
	m_WriteToFile  = (BOOL) GetPrivateProfileInt("Monitor", "WriteToFile" , 0, CfgFileName);
	m_AutoTranslate = (BOOL) GetPrivateProfileInt("Monitor", "AutoTranslate" , 1, CfgFileName);
    m_ShowSNM = (BOOL) GetPrivateProfileInt("Monitor", "ShowSNM" , 1, CfgFileName);
    m_ShowSNT = (BOOL) GetPrivateProfileInt("Monitor", "ShowSNT" , 1, CfgFileName);
    m_EnDisplayL32Msu = (BOOL) GetPrivateProfileInt("Monitor", "EnDisplayL32Msu" , 0, CfgFileName);
    m_EnDisplayL23Msu = (BOOL) GetPrivateProfileInt("Monitor", "EnDisplayL23Msu" , 0, CfgFileName);
    m_bShowDPCOPC = (BOOL) GetPrivateProfileInt("Monitor", "ShowDPCOPC" , 0, CfgFileName);
    
    if (bEnableWatchdog)
    {
        InputBuffer.PortAddress = GetPrivateProfileInt("Watchdog", "PortAddress", 0, CfgFileName);
        InputBuffer.CharData = GetPrivateProfileInt("Watchdog", "PortValue", 0, CfgFileName);

        if (!InputBuffer.PortAddress || !InputBuffer.CharData)
            bEnableWatchdog = FALSE;
        else
        {
            if (!StartWatchdog(&InputBuffer))
                bEnableWatchdog = FALSE;
        }
    }

    if (!(bDllSs7ServerIsLoaded = LoadDllSs7Server(szStr)))
    {
        AfxMessageBox(szStr, MB_OK, 0);
        PostQuitMessage(0);
        return FALSE;
    }

    if (!(bSs7ServerStarted = StartSs7Server()))
    {
        LPSTR p = GetSs7ErrMsg();
        AfxMessageBox(p, MB_OK, 0);
        PostQuitMessage(0);
        return FALSE;
    }

    wsprintf(szDbgVw, "\nSs7-server started successfully!\n");

    OutputDebugString(szDbgVw);

    if (bConfigAsGateway)
    {
        if (!(bDllShpA3IsLoaded = LoadDllShpA3(szStr)))
        {
            AfxMessageBox(szStr, MB_OK, 0);
            return FALSE;
        }

        if ((nIsSsmStartCtiOK = SsmStartCti("ShConfig.ini", "ShIndex.ini")) != 0)
        {
            SsmGetLastErrMsg(szStr);
            AfxMessageBox(szStr, MB_OK, 0);
            PostQuitMessage(0);
            return FALSE;
        }
    }

    pSrvrInfo    = GetServerInfo();

    pClient      = GetClientInfo();
    pSs7LinkInfo = GetSs7LinkInfo();
    pLinkSet     = GetLinkSetInfo();
    pDpc         = GetDpcLinkInfo();


    InitSs7PcmList();
    InitRcvMsuList();
    InitTxMsuList();
    InitMtp2StatusList();
    InitClientList();
    InitDpcLIst();

    InitErrLogList();

    pSrvrInfo->bEnDisplayL23Msu = m_EnDisplayL23Msu;
    pSrvrInfo->bEnDisplayL32Msu = m_EnDisplayL32Msu;

    if (pSrvrInfo->bDblGtwy) m_GwSwitch.EnableWindow(TRUE);
    else     m_GwSwitch.EnableWindow(FALSE);
	
	if (nLogToPcap==1)
	{
		
		memset(szPcapPathName, 0, MAX_PATH);
		memset(szPcapFileName, 0, MAX_PATH);
		memset(szPathName, 0, MAX_PATH);
		GetModuleFileName(NULL, szPathName, _MAX_PATH);	
		p = &szPathName[strlen(szPathName)-1];		
		while (*p != '\\') p--;	
		if (p) *p = '\0';
		strcat(szPathName, "\\log");
		wsprintf(szPcapFileName, "\\%d%d%d.pcap", system_time.wYear, system_time.wMonth, system_time.wDay);
		strcpy(szPcapPathName,szPathName);
		strcat(szPcapPathName,szPcapFileName);
		pMsuInfoPcapFile = fopen(szPcapPathName,"wb");
		init_pcap_file(pMsuInfoPcapFile);
	}

	
	UpdateData(FALSE);
    SetTimer(1, TIMER_PERIOD, NULL);

	char   szCurTime[30], szCurDate[30];
	SYSTEMTIME	t;
	GetLocalTime(&t);
	wsprintf(szCurDate,"%02d/%02d/%02d",t.wMonth,t.wDay,t.wYear);	// 05/10/12
	wsprintf(szCurTime,"%02d:%02d:%02d.%03d",t.wHour,t.wMinute,t.wSecond,t.wMilliseconds);	// 13:18:38.001

	wsprintf(szStr,"%s %s: NO.7 server started normally!",szCurDate,szCurTime);
	WriteRunInfoToFile(szStr);

	/****start added by tlg for DS-8678 for 2012.04.14 *****/
	//根据命令行来判断是否需要启动ServiceMain
	strCmdLine=GetCommandLine();
	if (strCmdLine.Find("-service") != -1)
	{
		SERVICE_TABLE_ENTRY  DispatchTable[]={{ pServiceName,ServiceMain},{NULL,NULL}};     
		StartServiceCtrlDispatcher(DispatchTable); 
	}
	/****end added by tlg for DS-8678 for 2012.04.14 *****/

	GetVersionAndDisplay(); //added by xxj for DS-12150 2012.08.07
    return TRUE;  // return TRUE  unless you set the focus to a control
}

void CSs7MonitorDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
    CString cString1, cString2;

    if ((nID & 0xFFF0) == IDM_ABOUTBOX)
    {
        CAboutDlg dlgAbout;
        dlgAbout.DoModal();
    }

    /* else
     {
      CDialog::OnSysCommand(nID, lParam);
     }*/
    else if (nID == SC_CLOSE)
    {
        cString1.LoadString(IDS_Other_CPCNWNITSC);
        cString2.LoadString(IDS_Alarm);
        int k = MessageBox(cString1, cString2, MB_ICONWARNING | MB_OKCANCEL);
//  int k = MessageBox( "关闭本No.7信令服务程序将导致其他客户端程序不能正常运行！真的要关闭？",
//       "警告", MB_ICONWARNING|MB_OKCANCEL );

        if (k != IDOK) return;

        //added by ouyang  2002.10.21
        if (m_GwSwitch)
        {
            GwSwitch();
            Sleep(2000);
        }

		char   szCurTime[30], szCurDate[30];
		SYSTEMTIME	t;
		GetLocalTime(&t);
		wsprintf(szCurDate,"%02d/%02d/%02d",t.wMonth,t.wDay,t.wYear);	// 05/10/12
		wsprintf(szCurTime,"%02d:%02d:%02d.%03d",t.wHour,t.wMinute,t.wSecond,t.wMilliseconds);	// 13:18:38.001
		wsprintf(szStr,"%s %s: NO.7 server exited normally!",szCurDate,szCurTime);
		WriteRunInfoToFile(szStr);
        CDialog::OnOK();
    }

    CDialog::OnSysCommand(nID, lParam);
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CSs7MonitorDlg::OnPaint()
{
    if (IsIconic())
    {
        CPaintDC dc(this); // device context for painting

        SendMessage(WM_ICONERASEBKGND, (WPARAM) dc.GetSafeHdc(), 0);

        // Center icon in client rectangle
        int cxIcon = GetSystemMetrics(SM_CXICON);
        int cyIcon = GetSystemMetrics(SM_CYICON);
        CRect rect;
        GetClientRect(&rect);
        int x = (rect.Width() - cxIcon + 1) / 2;
        int y = (rect.Height() - cyIcon + 1) / 2;

        // Draw the icon
        dc.DrawIcon(x, y, m_hIcon);
    }
    else
    {
        CDialog::OnPaint();
    }
}

HCURSOR CSs7MonitorDlg::OnQueryDragIcon()
{
    return (HCURSOR) m_hIcon;
}

void CSs7MonitorDlg::OnOK()
{
    CString cString1, cString2;

    cString1.LoadString(IDS_Other_CPCNWNITSC);
    cString2.LoadString(IDS_Alarm);
    int k = MessageBox(cString1, cString2, MB_ICONWARNING | MB_OKCANCEL);
// int k = MessageBox( "关闭本No.7信令服务程序将导致其他客户端程序不能正常运行！真的要关闭？",
//      "警告", MB_ICONWARNING|MB_OKCANCEL );

    if (k != IDOK) return;

    //added by ouyang 2002.10.21
    if (m_GwSwitch)
    {
        //GwSwitch();//masked by gaoliang for SC-1444 5010，5020发布分支，应用程序当前目录不存在ss7server.ini文件时，启动Ss7Monitor.exe后关闭会出现非法操作的现象/2008/7/30
        //+++START+++added by gaoliang for SC-1444 5010，5020发布分支，应用程序当前目录不存在ss7server.ini文件时，启动Ss7Monitor.exe后关闭会出现非法操作的现象/2008/7/30
        if (GwSwitch != NULL)
        {
            GwSwitch();
        }

        //+++END+++added by gaoliang for SC-1444 5010，5020发布分支，应用程序当前目录不存在ss7server.ini文件时，启动Ss7Monitor.exe后关闭会出现非法操作的现象/2008/7/30
        Sleep(2000);
    }
	char   szCurTime[30], szCurDate[30];
	SYSTEMTIME	t;
	GetLocalTime(&t);
	wsprintf(szCurDate,"%02d/%02d/%02d",t.wMonth,t.wDay,t.wYear);	// 05/10/12
	wsprintf(szCurTime,"%02d:%02d:%02d.%03d",t.wHour,t.wMinute,t.wSecond,t.wMilliseconds);	// 13:18:38.001
	wsprintf(szStr,"%s %s: NO.7 server exited normally!",szCurDate,szCurTime);
    WriteRunInfoToFile(szStr);
    CDialog::OnOK();
}

BOOL CSs7MonitorDlg::OnCommand(WPARAM wParam, LPARAM lParam)
{
    switch (LOWORD(wParam))
    {
    case IDCANCEL:
        return TRUE;
    }

    return CDialog::OnCommand(wParam, lParam);
}

void CSs7MonitorDlg::OnDestroy()
{
    CDialog::OnDestroy();

    // TODO: Add your message handler code here
    KillTimer(1);

    DisableWatchdog(&InputBuffer);

    if (nIsSsmStartCtiOK == 0) SsmCloseCti();

    if (bDllShpA3IsLoaded) FreeDllShpA3();

    if (bSs7ServerStarted) CloseSs7Server();

    if (bDllSs7ServerIsLoaded) FreeDllSs7Server();

    wsprintf(szDbgVw, "Ss7-server closed\n");

    OutputDebugString(szDbgVw);

    //+++START+++ added by yxh for 修改MSU写入文件方式, 2003.11.10
    if (pMsuInfoFile != NULL)
    {
        fclose(pMsuInfoFile);
        pMsuInfoFile = NULL;
    }

	if (pMsuInfoPcapFile != NULL)
	{
		fclose(pMsuInfoPcapFile);
		pMsuInfoPcapFile = NULL;
	}
	
    if (pRunInfoFile != NULL)
    {
        fclose(pRunInfoFile);
        pRunInfoFile = NULL;
    }

    //+++ END +++ added by yxh for 修改MSU写入文件方式, 2003.11.10

    ClearSystemTray();

    AfxPostQuitMessage(0);
}

#define MAX_SS7PCMLIST_COLUMN 11

enum
{
    ITEM_LinkSetNo,   // appended by cxg for multi-DPC,2002.04.02
    ITEM_LinkSetStatus,
    ITEM_LinkNoAndLocalion,
    ITEM_NetWork,
    ITEM_LinkSync,
    ITEM_LinkStatus,
    ITEM_KeepTime,
    ITEM_ReAllocTime,
    ITEM_L2TxMsuCnt,
    ITEM_L2RcvMsuCnt,
    ITEM_L2RcvChoMsuCnt
};
void CSs7MonitorDlg::InitSs7PcmList()
{
    CString cString , cString1, cString2, cString3, cString4, cString5, cString6;
    CString cString7, cString8, cString9, cString10, cString11;

    LIST_PARA Ss7PcmListPara[MAX_SS7PCMLIST_COLUMN] =
    {
        {70, ""},  // appended by cxg for multi-DPC,2002.04.02
        {90, ""},  // appended by cxg for multi-DPC,2002.04.02
        {150, ""},
        {60, ""},
        {60, ""},
        {90, ""},
        {100, ""},
        {60, ""},
        {80, ""},
        {80, ""},
        {80, ""}
    };
    cString1.LoadString(IDS_Linkset);
    cString2.LoadString(IDS_Linkset_State);
    cString3.LoadString(IDS_Link_PP);
    cString4.LoadString(IDS_NetWork);
    cString5.LoadString(IDS_Sync);
    cString6.LoadString(IDS_Link_State);
    cString7.LoadString(IDS_State_Time);
    cString8.LoadString(IDS_Positioning);
    cString9.LoadString(IDS_Send_MSU);
    cString10.LoadString(IDS_Receive_MSU);
    cString11.LoadString(IDS_Switchover_MSU);

    strcpy(Ss7PcmListPara[0].szText, cString1);
    strcpy(Ss7PcmListPara[1].szText, cString2);
    strcpy(Ss7PcmListPara[2].szText, cString3);
    strcpy(Ss7PcmListPara[3].szText, cString4);
    strcpy(Ss7PcmListPara[4].szText, cString5);
    strcpy(Ss7PcmListPara[5].szText, cString6);
    strcpy(Ss7PcmListPara[6].szText, cString7);
    strcpy(Ss7PcmListPara[7].szText, cString8);
    strcpy(Ss7PcmListPara[8].szText, cString9);
    strcpy(Ss7PcmListPara[9].szText, cString10);
    strcpy(Ss7PcmListPara[10].szText, cString11);
// LIST_PARA Ss7PcmListPara[MAX_SS7PCMLIST_COLUMN] =
//     {
//      {54,"链路组"},   // appended by cxg for multi-DPC,2002.04.02
//      {72,"链路组状态"},   // appended by cxg for multi-DPC,2002.04.02
//      {126,"链路@物理位置"},
//      {36,"网络"},
//      {36,"同步"},
//      {74,"链路状态"},
//      {86,"保持时间"},
//      {36,"定位"},
//      {60,"发送MSU"},
//      {60,"接收MSU"},
//      {60,"倒换MSU"}
//     };
    LV_COLUMN lvc;
    UCHAR  uc, ucItemNo;
    int   i;

    m_Ss7PcmList.SetBkColor(RGB(0, 127, 127));
    m_Ss7PcmList.SetTextColor(RGB(255, 255, 255));
    m_Ss7PcmList.SetTextBkColor(RGB(0, 127, 127));

    for (i = 0; i < MAX_SS7PCMLIST_COLUMN; i++)
    {
        lvc.pszText  = Ss7PcmListPara[i].szText;
        lvc.cx       = Ss7PcmListPara[i].ColumnWidth;
        lvc.mask     =  LVCF_WIDTH | LVCF_TEXT | LVCF_SUBITEM | LVCF_FMT;
        lvc.iSubItem = i;
        lvc.fmt = LVCFMT_LEFT;

        m_Ss7PcmList.InsertColumn(i, &lvc);
    }

// m_Ss7PcmList.InsertItem(0,"",10);       // masked by cxg for multi-DPC,2002.04.02
// appended by cxg for multi-DPC,2002.04.02 ++++START++++
    for (i = 0; i < pSrvrInfo->nMaxSs7Link; i++)
    {
        m_Ss7PcmList.InsertItem((int)i, "");
        //nLnkItemNo[i] = (int)(pSrvrInfo->nMaxSs7Link-1);
        nLnkItemNo[i] = -1;
    }

    for (uc = 0, ucItemNo = 0; uc < pSrvrInfo->ucMaxLinkSet; uc++)
    {
        /* wsprintf(szStr,"%hu",uc);
         m_Ss7PcmList.SetItemText( ucItemNo, ITEM_LinkSetNo, szStr);
         nLnkSetItemNo[uc] = (int)ucItemNo;

         for(i=0; i<(pLinkSet+uc)->nMaxLink; i++)
         {
          nLnkItemNo[(pLinkSet+uc)->nArSs7LinkIndex[i]] = (int)ucItemNo;
          ucItemNo++;
         }
         */
        nLnkSetItemNo[uc] = ucItemNo;
        wsprintf(szStr, "%hu", uc);
        m_Ss7PcmList.SetItemText(nLnkSetItemNo[uc], ITEM_LinkSetNo, szStr);


        for (i = 0; i < (pLinkSet + uc)->nMaxLink; i++)
        {
            nLnkItemNo[(pLinkSet+uc)->nArSs7LinkIndex[i]] = ucItemNo++;
        }
    }

// appended by cxg for multi-DPC,2002.04.02 ++++END++++

    for (i = 0; i < pSrvrInfo->nMaxSs7Link; i++)
    {
        if (nLnkItemNo[i] == -1) continue;

        wsprintf(szStr, "%3d @ IP[%d]:PCM[%d]", (int)i, (pSs7LinkInfo + i)->ucIpId, (pSs7LinkInfo + i)->ucLocalPcmNo);

        m_Ss7PcmList.SetItemText(nLnkItemNo[i], ITEM_LinkNoAndLocalion, szStr);

        nRcvMtp2StatusItem = 0;

        memset(&OldMtp2Status, 0, sizeof(MTP2_STATUS)*MAX_SS7LINK);

        time(&PcmStatusStartTime[i]);

        //initialize TCP/IP connection information

        OldSs7LinkInfo[i].bActive = (pSs7LinkInfo + i)->bActive;

        cString.LoadString(IDS_Connected);

        if (OldSs7LinkInfo[i].bActive)
            m_Ss7PcmList.SetItemText(nLnkItemNo[i], ITEM_NetWork, cString);

        else
		{
            cString.LoadString(IDS_Disconnected);
			m_Ss7PcmList.SetItemText(nLnkItemNo[i], ITEM_NetWork, cString);
		}

        wsprintf(szStr, "");

        m_Ss7PcmList.SetItemText(nLnkItemNo[i], ITEM_LinkStatus, szStr);

        wReAllocationCnt[i] = 0;

        wsprintf(szStr, "%d", wReAllocationCnt[i]);

        m_Ss7PcmList.SetItemText(nLnkItemNo[i], ITEM_ReAllocTime, szStr);

        ucOldLinkStatus[i] = 0XFF; //added by yxh for 16E1 ss7, 2004.08.20

        OldSs7LinkInfo[i].dwSendMsuCnt   = 0xffffffff;

        OldSs7LinkInfo[i].dwRcvMsuCnt    = 0xffffffff;

        OldSs7LinkInfo[i].dwRcvChoMsuCnt = 0xffffffff;

        OldSs7LinkInfo[i].ucLinkSync = 0xff;

        m_Ss7PcmList.SetItemText(nLnkItemNo[i], ITEM_LinkSync, "");

        L3CmdOld[i].L3_L2_Indi           = 0;  // 低八位=1:启动MTP2  2:停止MTP2

        L3CmdOld[i].L3_L2_Emergy         = 0;  // 低八位=0:取消紧急 1:标志紧急

        L3CmdOld[i].L3_L2_Obstacle       = 0;  // 低八位=0:取消处理机故障  1:标志处理机故障

        L3CmdOld[i].ChangeOver           = 0;  //=1：正常倒换开始； =0：倒换结束

        L3CmdOld[i].EmergencyChangeOver  = 0;  //=1：紧急倒换开始； =0：倒换结束

        L3CmdOld[i].AFSN                 = 0;  //通知MTP2倒换开始的FSN编号

    }

    /* // masked by cxg for multi-DPC,2002.04.02
     PSPC pDpc=&pSrvrInfo->Dpc, pOpc=&pSrvrInfo->Opc;
     wsprintf(szStr,"%d.%d.%d", pDpc->ucMsa,pDpc->ucSsa, pDpc->ucSp);
     SetDlgItemText(IDC_STATIC_DPC,szStr);
     wsprintf(szStr,"%d.%d.%d", pOpc->ucMsa,pOpc->ucSsa, pOpc->ucSp);
     SetDlgItemText(IDC_STATIC_OPC,szStr);
    */
    wsprintf(szStr, "%d.%d.%d.%d", pSrvrInfo->Ip.field.dwA, pSrvrInfo->Ip.field.dwB, pSrvrInfo->Ip.field.dwC, pSrvrInfo->Ip.field.dwD);

    SetDlgItemText(IDC_STATIC_SERVERIP, szStr);
}


#define MAX_CLIENT_COLUMN 3
enum
{
    ITEM_ClientNo,
    ITEM_ClientIPId,
    ITEM_ClientNetWork,
};

CSs7MonitorDlg::InitClientList()
{
    CString cString1, cString2, cString3;
    LV_COLUMN lvc[MAX_CLIENT_COLUMN];
// LIST_PARA Ss7PcmListPara[MAX_CLIENT_COLUMN] =
//     {
//      {36,"客户"},
//      {110,"IP地址"},
//      {36,"网络"},
//     };
    LIST_PARA Ss7PcmListPara[MAX_CLIENT_COLUMN] =
    {
        {36, ""},
        {110, ""},
        {36, ""},
    };

    cString1.LoadString(IDS_ClientID);
    cString2.LoadString(IDS_Address);
    cString3.LoadString(IDS_NetWork);

    strcpy(Ss7PcmListPara[0].szText, cString1);
    strcpy(Ss7PcmListPara[1].szText, cString2);
    strcpy(Ss7PcmListPara[2].szText, cString3);

    for (UCHAR i = 0; i < MAX_CLIENT_COLUMN; i++)
    {
        lvc[i].pszText  = Ss7PcmListPara[i].szText;
        lvc[i].cx       = Ss7PcmListPara[i].ColumnWidth;
        lvc[i].mask     =  LVCF_WIDTH | LVCF_TEXT | LVCF_SUBITEM | LVCF_FMT;
        lvc[i].iSubItem = i;
        lvc[i].fmt      = LVCFMT_LEFT;
        m_Client.InsertColumn(i, &lvc[i]);
    }

    for (i = 0; i < pSrvrInfo->ucMaxClient; i++)
    {
        PIP pIp = &(pClient + i)->Ip;
        m_Client.InsertItem(i, _itoa(i, szStr, 10));
		wsprintf(szStr, "%d.%d.%d.%d-%d", pIp->field.dwA, pIp->field.dwB, pIp->field.dwC, pIp->field.dwD, (pClient+i)->Port);
        m_Client.SetItemText(i, 1, szStr);

        cString1.LoadString(IDS_Connected);
        cString2.LoadString(IDS_Disconnected);

        if ((pClient + i)->bActive)
            wsprintf(szStr, cString1);

//   wsprintf(szStr,"连接");
        else
            wsprintf(szStr, cString2);

//   wsprintf(szStr,"断开");
        m_Client.SetItemText(i, 2, szStr);
    }

    PSS7CLIENT pOld = &OldClientInfo[i];

    m_Client.SetBkColor(RGB(0, 127, 127));
    m_Client.SetTextColor(RGB(255, 255, 255));
    m_Client.SetTextBkColor(RGB(0, 127, 127));
}


void CSs7MonitorDlg::InitRcvMsuList()
{
// LIST_PARA RcvMsuListPara = {1600,"MTP3监视终端：从对端接收到的MSU"};
    CString cString;

    LIST_PARA RcvMsuListPara = {1600, ""};
    cString.LoadString(IDS_MTP3_MT_MFRE);
    strcpy(RcvMsuListPara.szText, cString);

    LV_COLUMN lvc;

    lvc.pszText  = RcvMsuListPara.szText;
    lvc.cx       = RcvMsuListPara.ColumnWidth;
    lvc.mask     = LVCF_WIDTH | LVCF_TEXT | LVCF_SUBITEM | LVCF_FMT;
    lvc.iSubItem = 0;
    lvc.fmt      = LVCFMT_LEFT;
    m_RcvMsuList.InsertColumn(0, &lvc);

    m_RcvMsuList.SetBkColor(RGB(0, 127, 127));
    m_RcvMsuList.SetTextColor(RGB(255, 255, 255));
    m_RcvMsuList.SetTextBkColor(RGB(0, 127, 127));
}

void CSs7MonitorDlg::InitTxMsuList()
{
// LIST_PARA TxMsuListPara = {1600,"MTP3监视终端：向对端发送的MSU"};
    CString cString;

    LIST_PARA TxMsuListPara = {1600, ""};
    cString.LoadString(IDS_MTP3_MT_MSTRE);
    strcpy(TxMsuListPara.szText, cString);


    LV_COLUMN lvc;

    lvc.pszText  = TxMsuListPara.szText;
    lvc.cx       = TxMsuListPara.ColumnWidth;
    lvc.mask     = LVCF_WIDTH | LVCF_TEXT | LVCF_SUBITEM | LVCF_FMT;
    lvc.iSubItem = 0;
    lvc.fmt      = LVCFMT_LEFT;
    m_TxMsuList.InsertColumn(0, &lvc);

    m_TxMsuList.SetBkColor(RGB(0, 127, 127));
    m_TxMsuList.SetTextColor(RGB(255, 255, 255));
    m_TxMsuList.SetTextBkColor(RGB(0, 127, 127));
}

void CSs7MonitorDlg::InitMtp2StatusList()
{
    LIST_PARA TxMsuListPara = {202, "lnk# STA L2 POC LSC FSN ERR CHO"};
    LV_COLUMN lvc;

    lvc.pszText  = TxMsuListPara.szText;
    lvc.cx       = TxMsuListPara.ColumnWidth;
    lvc.mask     = LVCF_WIDTH | LVCF_TEXT | LVCF_SUBITEM | LVCF_FMT;
    lvc.iSubItem = 0;
    lvc.fmt      = LVCFMT_LEFT;
    m_Mtp2StatusList.InsertColumn(0, &lvc);

    m_Mtp2StatusList.SetBkColor(RGB(0, 127, 127));
    m_Mtp2StatusList.SetTextColor(RGB(255, 255, 255));
    m_Mtp2StatusList.SetTextBkColor(RGB(0, 127, 127));
}

// appended by cxg for multi-DPC,2002.04.02 ++++START++++
#define MAX_DPCLIST_COLUMN 4
enum
{
    DPC_DpcNo,
    DPC_Dpc,
    DPC_DpcUsable,
    DPC_DpcRouter,
};
void CSs7MonitorDlg::InitDpcLIst()
{
// LIST_PARA DpcListPara[MAX_DPCLIST_COLUMN] =
//     {
//      {40,""},
//      {65,"DPC编码"},
//      {64,"DPC状态"},
//      {140,"DPC路由(链路组)表"},
//     };
    CString cString2, cString3, cString4;
    LIST_PARA DpcListPara[MAX_DPCLIST_COLUMN] =
    {
        {40, "DPC#"},
        {65, ""},
        {64, ""},
        {140, ""},
    };
    cString2.LoadString(IDS_DPC_Code);
    cString3.LoadString(IDS_DPC_State);
    cString4.LoadString(IDS_DPC_RT);

    strcpy(DpcListPara[1].szText, cString2);
    strcpy(DpcListPara[2].szText, cString3);
    strcpy(DpcListPara[3].szText, cString4);

    LV_COLUMN lvc;
    UCHAR  uc;
    int   i;

    m_DpcList.SetBkColor(RGB(0, 127, 127));
    m_DpcList.SetTextColor(RGB(255, 255, 255));
    m_DpcList.SetTextBkColor(RGB(0, 127, 127));

    for (i = 0; i < MAX_DPCLIST_COLUMN; i++)
    {
        lvc.pszText  = DpcListPara[i].szText;
        lvc.cx       = DpcListPara[i].ColumnWidth;
        lvc.mask     =  LVCF_WIDTH | LVCF_TEXT | LVCF_SUBITEM | LVCF_FMT;
        lvc.iSubItem = i;
        lvc.fmt      = LVCFMT_LEFT;

        m_DpcList.InsertColumn(i, &lvc);
    }

    for (uc = 0; uc < pSrvrInfo->ucMaxDpc; uc++)
    {
        wsprintf(szStr, "%hu", uc);
        m_DpcList.InsertItem((int)uc, szStr);

        wsprintf(szStr, "%hu.%hu.%hu",
                 (pDpc + uc)->Dpc.ucMsa,
                 (pDpc + uc)->Dpc.ucSsa,
                 (pDpc + uc)->Dpc.ucSp);
        m_DpcList.SetItemText((int)uc, DPC_Dpc, szStr);

        char s[10];
        wsprintf(szStr, "%d", (pDpc + uc)->nLinkSetNo[0]);

        for (i = 1; i < (pDpc + uc)->nMaxRouter; i++)
        {
            wsprintf(s, " + %d", (pDpc + uc)->nLinkSetNo[i]);
            strcat(szStr, s);
        }

        m_DpcList.SetItemText((int)uc, DPC_DpcRouter, szStr);

    }

}

// appended by cxg for multi-DPC,2002.04.02 ++++END++++

static UCHAR ucOldMaxSs7LinkOkCnt = 0;
void CSs7MonitorDlg::UpdateMonitorSysTrayIcon()
{
    static int nIconTimerCnt = 0;

    nIconTimerCnt++;

    if (pSrvrInfo->ucMaxSs7LinkOkCnt != pSrvrInfo->nMaxSs7Link)
    {
        int t = nIconTimerCnt % 6;

        if (t == 2)  ModifySystemTrayIcon(m_hIconMtp3Error);
        else if (t == 5) ModifySystemTrayIcon(m_hIconMtp3);

        ucOldMaxSs7LinkOkCnt = 0;
    }
    else if (ucOldMaxSs7LinkOkCnt != pSrvrInfo->ucMaxSs7LinkOkCnt)
    {
        ModifySystemTrayIcon(m_hIconMtp3Ok);
        ucOldMaxSs7LinkOkCnt  = pSrvrInfo->ucMaxSs7LinkOkCnt;
    }
}

void CSs7MonitorDlg::OnTimer(UINT nIDEvent)
{
    int    k;
	//start modified by tlg DS-8559 for 2012.04.01
	static bool Client_Flag[300]; 
	static bool LinkStatus_Flag[600];
	CString buffer=""; 
	CString buffer1="";
	int Length,Length1;
	//end modified by tlg DS-8559 for 2012.04.01
    WORD   wLength, wDataLen;
    UCHAR   uc, ucPara, ucType, *pMsuBuf, ucMainPara;
    time_t   tnow, day, hour, minute, second;
    char   szCurTime[30], szCurDate[30], s[100], s1[100], szbufTemp[1024];
	SYSTEMTIME	t;
	char ttt[9];
	BYTE bt[1024];
    static BOOL  bResult;
    static int  nTxMsuItem = 0, nRcvMsuItem = 0, nLogItem = 0;
    static DWORD dwTimerCnt = 0L, dwTxMsuCnt = 0L, dwMtp3ToMtp2CmdCnt = 0L, dwRcvMsuCnt = 0L;

    PMTP2_STATUS pMtp2Status;
    PL3CMD   pL3Cmd;
    PTCP_MSG  pTcpMsg;
    PMSU   pMsu;
    MSU             TempMsu;
    PMSU            pTempMsu = &TempMsu;

	char szPcapPathName[MAX_PATH];
	char szPcapFileName[MAX_PATH];
	char szPathName[MAX_PATH];
	
    if (bEnableWatchdog) // watchdog
        ResetWatchdog(&InputBuffer);

    //+++START+++ added by yxh for 修改MSU写入文件方式, 2003.11.10
    SYSTEMTIME  system_time;

    CString   strCurFileName;

    char   szRunInfo[900];

    UCHAR   ucOriginal[900];

    MSUINFO_HEAD MsuInfoHead;

    UCHAR   ucJ;

    CString   cString, cString1;

    GetLocalTime(&system_time);

    //masked by yxh for Ss7Monitor write msu bug, 2004.04.21
    /*if(system_time.wYear != OldSysTime.wYear
     || system_time.wMonth != OldSysTime.wMonth
     || system_time.wDay != OldSysTime.wDay)
    {
     fclose(pMsuInfoFile);
     pMsuInfoFile = NULL;*/
    //+++START+++ added by yxh for Ss7Monitor write msu bug, 2004.04.21
    if (m_WriteToFile && (system_time.wYear != OldSysTime.wYear || system_time.wMonth != OldSysTime.wMonth || system_time.wDay != OldSysTime.wDay))
    {
        if (pMsuInfoFile != NULL)
        {
            fclose(pMsuInfoFile);
            pMsuInfoFile = NULL;
        }

        //+++ END +++ added by yxh for Ss7Monitor write msu bug, 2004.04.21
		
        if (!GetCurFileHandle(&system_time, pMsuInfoFile, &dwCurBlockSize, &OldSysTime))
        {
            cString.LoadString(IDS_Fail_TULF);
            m_ListLog.InsertItem(nLogItem, cString);
//   m_ListLog.InsertItem(nLogItem, "更新日志文件失败，MSU消息将不会被写入日志文件");
            m_ListLog.EnsureVisible(nLogItem++, FALSE);
        }
    }

	if (nLogToPcap==1&& (system_time.wYear != OldSysTime.wYear || system_time.wMonth != OldSysTime.wMonth || system_time.wDay != OldSysTime.wDay))
	{
		if (pMsuInfoPcapFile != NULL)
		{
			fclose(pMsuInfoPcapFile);
			pMsuInfoPcapFile = NULL;
		}
		memset(szPcapPathName, 0, MAX_PATH);
		memset(szPcapFileName, 0, MAX_PATH);
		memset(szPathName, 0, MAX_PATH);
		GetModuleFileName(NULL, szPathName, _MAX_PATH);	
		char *p = &szPathName[strlen(szPathName)-1];		
		while (*p != '\\') p--;	
		if (p) *p = '\0';
		strcat(szPathName, "\\log");
		wsprintf(szPcapFileName, "\\%d%d%d.pcap", system_time.wYear, system_time.wMonth, system_time.wDay);
		strcpy(szPcapPathName,szPathName);
		strcat(szPcapPathName,szPcapFileName);
		pMsuInfoPcapFile = fopen(szPcapPathName,"wb");
		init_pcap_file(pMsuInfoPcapFile);
	}

    dwSaveMsuInfoCnt++;

    //+++START+++ added by yxh for Ss7Monitor write msu bug, 2004.04.21
    static WORD OldMinute = 60;

    if (OldMinute != system_time.wMinute && system_time.wMinute % 10 == 0) //避免一分中内连续清零
    {
        dwCurBlockSize = 0;
        OldMinute = system_time.wMinute;
    }

    //+++ END +++ added by yxh for Ss7Monitor write msu bug, 2004.04.21
    //+++ END +++ added by yxh for 修改MSU写入文件方式, 2003.11.10


	GetLocalTime(&t);
	wsprintf(szCurDate,"%02d/%02d/%02d",t.wMonth,t.wDay,t.wYear);	// 05/10/12
	wsprintf(szCurTime,"%02d:%02d:%02d.%03d",t.wHour,t.wMinute,t.wSecond,t.wMilliseconds);	// 13:18:38.001

    time(&tnow);

    dwTimerCnt += TIMER_PERIOD;

    if (pSrvrInfo->bDblGtwy && pSrvrInfo->ucState == SS_MASTER)
        m_GwSwitch.EnableWindow(TRUE);
    else
        m_GwSwitch.EnableWindow(FALSE);

    if (bSetSystemTray)
        UpdateMonitorSysTrayIcon();
    else
        SetSystemTray();

    //update list of SS7 PCM link

    for (k = 0; k < pSrvrInfo->nMaxSs7Link; k++)
    {
        PSS7LINK pOld = &OldSs7LinkInfo[k];
        PSS7LINK pNew = pSs7LinkInfo + k;

        if (pOld->dwSendMsuCnt != pNew->dwSendMsuCnt)
        {
            pOld->dwSendMsuCnt = pNew->dwSendMsuCnt;
            m_Ss7PcmList.SetItemText(nLnkItemNo[k], ITEM_L2TxMsuCnt, _itoa(pOld->dwSendMsuCnt, szStr, 10));
        }

        if (pOld->dwRcvMsuCnt != pNew->dwRcvMsuCnt)
        {
            pOld->dwRcvMsuCnt = pNew->dwRcvMsuCnt;
            m_Ss7PcmList.SetItemText(nLnkItemNo[k], ITEM_L2RcvMsuCnt, _itoa(pOld->dwRcvMsuCnt, szStr, 10));
        }

        if (pOld->dwRcvChoMsuCnt != pNew->dwRcvChoMsuCnt)
        {
            pOld->dwRcvChoMsuCnt = pNew->dwRcvChoMsuCnt;
            m_Ss7PcmList.SetItemText(nLnkItemNo[k], ITEM_L2RcvChoMsuCnt, _itoa(pOld->dwRcvChoMsuCnt, szStr, 10));
        }


        if (pNew->bActive)
        {
            if (pOld->ucLinkSync != pNew->ucLinkSync)
            {
                pOld->ucLinkSync = pNew->ucLinkSync;

                if (pOld->ucLinkSync)
                {
                    cString.LoadString(IDS_ASync);
                    m_Ss7PcmList.SetItemText(nLnkItemNo[k], ITEM_LinkSync, cString);
//     m_Ss7PcmList.SetItemText( nLnkItemNo[k], ITEM_LinkSync, "失步");
                }
                else
                {
                    cString.LoadString(IDS_Sync);
                    m_Ss7PcmList.SetItemText(nLnkItemNo[k], ITEM_LinkSync, cString);
//     m_Ss7PcmList.SetItemText( nLnkItemNo[k], ITEM_LinkSync, "同步");
                }
            }
        }
    }

    if (dwTimerCnt % 500L == 0L)
    {
        
        time_t t0, t;

        for (k = 0; k < pSrvrInfo->nMaxSs7Link; k++)
        {
            if (OldSs7LinkInfo[k].bActive != (pSs7LinkInfo + k)->bActive)
            {
                OldSs7LinkInfo[k].bActive = (pSs7LinkInfo + k)->bActive;

                if ((pSs7LinkInfo + k)->bActive)
                {
                    cString.LoadString(IDS_Connected);
                    m_Ss7PcmList.SetItemText(nLnkItemNo[k], ITEM_NetWork, cString);
//     m_Ss7PcmList.SetItemText( nLnkItemNo[k], ITEM_NetWork, "连接");
                }
                else
                {
                    //m_Ss7PcmList.SetItemText(nLnkItemNo[k], ITEM_NetWork, "");
					//start modified by tlg DS-8559 for 2012.04.01
					cString.LoadString(IDS_Disconnected);
                    m_Ss7PcmList.SetItemText(nLnkItemNo[k], ITEM_NetWork, cString);
					//end modified by tlg DS-8559 for 2012.04.01

                    OldSs7LinkInfo[k].ucLinkSync = 0xff;
                    m_Ss7PcmList.SetItemText(nLnkItemNo[k], ITEM_LinkSync, "");
                }

                memset(&OldMtp2Status[k], 0, sizeof(MTP2_STATUS));

                time(&PcmStatusStartTime[k]);
            }

            t0 = tnow - PcmStatusStartTime[k];

            day    = t0 / 86400;  t = t0 % 86400;
            hour   = t  / 3600;   t %= 3600;
            minute = t  / 60;   t %= 60;
            second = t % 60;

            if (day == 0) wsprintf(szStr, "%02d:%02d:%02d", hour, minute, second);
            else         wsprintf(szStr, "%3d:%02d:%02d:%02d", day, hour, minute, second);

            m_Ss7PcmList.SetItemText(nLnkItemNo[k], ITEM_KeepTime, szStr);
        }
		for (uc = 0; uc < pSrvrInfo->ucMaxClient; uc++)
        {

			if ((pClient + uc)->bActive )
			{
				cString.LoadString(IDS_Connected);
				wsprintf(szStr, cString);
				m_Client.SetItemText(uc, 2, szStr);
				/*****start added by tlg for DS-8559***********/
				for (k = 0; k < pSrvrInfo->nMaxSs7Link; k++)
				{
					if(!LinkStatus_Flag[k])
					{
						buffer=m_Ss7PcmList.GetItemText(nLnkItemNo[k],ITEM_LinkNoAndLocalion);
						buffer1=m_Ss7PcmList.GetItemText(nLnkItemNo[k],ITEM_NetWork);
						wsprintf(szStr,"IP[%d]",uc);
						Length = buffer.Find(szStr);
						cString.LoadString(IDS_Disconnected);
						wsprintf(szStr,cString);
						Length1 = buffer1.Compare(szStr);
						if(Length != -1   && Length1 ==0 )//&& buffer1.Find("Connected") != -1)
						{
							if (nLogItem >= nListLogMaxItem)
							{	
								m_ListLog.DeleteAllItems();
								nLogItem = 0;
							}
							cString.LoadString(IDS_Judge_Signaling_Mode);
							wsprintf(szStr,cString, szCurDate, szCurTime,(int)k,(pSs7LinkInfo + k)->ucIpId, (pSs7LinkInfo + k)->ucLocalPcmNo);
							m_ListLog.InsertItem(nLogItem, szStr);
							m_ListLog.EnsureVisible(nLogItem++, FALSE);
							WriteRunInfoToFile(szStr);
							LinkStatus_Flag[k] =TRUE;	
						}
					  
					}
				}	
			}
			/*****end added by tlg for DS-8559***********/ 
			else
			{
				cString.LoadString(IDS_Disconnected);
				wsprintf(szStr,cString);
				m_Client.SetItemText(uc, 2, szStr);
				for (k = 0; k < pSrvrInfo->nMaxSs7Link; k++)
				{
					buffer=m_Ss7PcmList.GetItemText(nLnkItemNo[k],ITEM_LinkNoAndLocalion);
					wsprintf(szStr,"IP[%d]:PCM[%d]",uc,(pSs7LinkInfo + k)->ucLocalPcmNo);
					Length =buffer.Find(szStr);
					if( Length != -1 && uc ==0 )
					{
						 LinkStatus_Flag[k] =FALSE;
					}
				}
				if(!Client_Flag[uc])
				{
					/*****start added by tlg for DS-8559***********/ 
					if (nLogItem >= nListLogMaxItem)
					{	
						m_ListLog.DeleteAllItems();
						nLogItem = 0;
					}
					cString.LoadString(IDS_Init_NetWork);
					wsprintf(szStr, cString, szCurDate, szCurTime,uc);
					m_ListLog.InsertItem(nLogItem, szStr);
					m_ListLog.EnsureVisible(nLogItem++, FALSE);
					WriteRunInfoToFile(szStr);
					Client_Flag[uc] =TRUE;		
					/*****end added by tlg for DS-8559***********/ 
				}
			}
        
		}
    }

    //update list of receiving MSU for MTP3
    //update list of transmitting MSU to MTP2

    while (1)
    {
        if ((wDataLen = GetMsuQueue(&ucMainPara, (PUCHAR*)(&pTcpMsg))) == 0) break;

        wLength = wDataLen - sizeof(TCP_MSG_HEAD);

        pMsuBuf = pTcpMsg->ucMsu;

        ucType  = pTcpMsg->ucType;

        ucPara = pTcpMsg->ucPara;

        switch (ucType)
        {
        case MTP3_MsuFromL3ToL2:
            wsprintf(szStr, "%s %u %d#: ", szCurTime, dwTxMsuCnt++, ucMainPara);
            pMsu = (PMSU)(pTcpMsg->ucMsu);

			if (nLogToPcap==1 && m_EnDisplayL32Msu)
			{
				ZeroMemory(szbufTemp,1024);
				for (WORD w = 0; w < pMsu->wLength; w++)
				{
					wsprintf(ttt, " %02x", pMsu->ucMsgBuf[w]);
					strcat(szbufTemp, ttt);
				}
				pchartobyte(szbufTemp,bt);
				dump_pcap(pMsuInfoPcapFile,pMsu->wLength,bt);
			}
			
            if (m_AutoTranslate)
            {
                //++Start++added by ouyang for ss7支持14位点码,2003.10.21
                if (pSs7LinkInfo[ucMainPara].nSpCodeLen == 14)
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

                //++End++added by ouyang for ss7支持14位点码,2003.10.21

                //bResult = TranslateMsu(pMsu->wLength, pMsu->ucMsgBuf, szStr);//mask by yy, 2010.07.20
				bResult = TranslateMsu(pTempMsu->wLength, pTempMsu->ucMsgBuf, szStr);//add by yy,2010.07.20
            }
            else bResult = MakeRawMsuStr(pMsu->wLength, pMsu->ucMsgBuf, szStr);

            if (!bResult) break;

            if (nTxMsuItem >= nTxMsuListMaxItem)
            {
                m_TxMsuList.DeleteAllItems();
                nTxMsuItem = 0;
            }

            //added by ouyang 2002.10.18
            //+++START+++masked by yxh for 修改MSU写入文件方式, 2003.11.10
            /*
            if(m_WriteToFile)
             WriteMsuToFile(szStr,1);
            */
            //+++ END +++masked by yxh for 修改MSU写入文件方式, 2003.11.10

            //+++START+++added by yxh for 修改MSU写入文件方式, 2003.11.10
            if (m_WriteToFile && m_EnDisplayL32Msu)
            {
                memset(ucOriginal, 0, 900);
                MsuInfoHead.head.wLen = pMsu->wLength;
                MsuInfoHead.head.ucRS = 1;
                MsuInfoHead.head.wHour = system_time.wHour;
                MsuInfoHead.head.wMinute = system_time.wMinute;
                MsuInfoHead.head.wSecond = system_time.wSecond;
                MsuInfoHead.head.wMilliseconds = system_time.wMilliseconds;
                MsuInfoHead.head.ucCic = ucMainPara;

                for (ucJ = 0; ucJ < 7; ucJ++)
                {
                    ucOriginal[ucJ] = MsuInfoHead.uc[ucJ];
                }

                for (ucJ = 0; ucJ < pMsu->wLength; ucJ++)
                {
                    ucOriginal[7 + ucJ] = pMsu->ucMsgBuf[ucJ];
                }

                WriteMsuToFile(ucOriginal, pMsu->wLength + 7, &system_time);
            }

            //+++ END +++added by yxh for 修改MSU写入文件方式, 2003.11.10

            m_TxMsuList.InsertItem(nTxMsuItem, szStr);

            m_TxMsuList.EnsureVisible(nTxMsuItem++, FALSE);

            break;

        case MTP3_CmdFromL3ToL2:
            pL3Cmd = (PL3CMD)pMsuBuf;

            bResult = FALSE;

            strcpy(s1, "");

            if (L3CmdOld[ucMainPara].L3_L2_Indi != pL3Cmd->L3_L2_Indi)
            {
                L3CmdOld[ucMainPara].L3_L2_Indi = pL3Cmd->L3_L2_Indi;

                if (pL3Cmd->L3_L2_Indi == 1)
                {
                    if (pL3Cmd->L3_L2_Emergy == 0)
                    {
                        cString.LoadString(IDS_Init_MTP2);
                        wsprintf(s, cString);
//      wsprintf(s,"启动MTP2 ");
                    }
                    else if (pL3Cmd->L3_L2_Emergy == 1)
                    {
                        cString.LoadString(IDS_Init_MPT2U);
                        wsprintf(s, cString);
//      wsprintf(s,"紧急启动MTP2 ");
                    }

                    strcat(s1, s);

                    bResult = TRUE;
                }
                else if (pL3Cmd->L3_L2_Indi == 2)
                {
                    cString.LoadString(IDS_Terminate_MTP2);
                    wsprintf(s, cString);
//     wsprintf(s,"停止MTP2 ");
                    strcat(s1, s);
                    bResult = TRUE;
                }
            }

            if (pL3Cmd->L3_L2_Obstacle != L3CmdOld[ucMainPara].L3_L2_Obstacle)
            {
                bResult = TRUE;
                L3CmdOld[ucMainPara].L3_L2_Obstacle = pL3Cmd->L3_L2_Obstacle;

                if (pL3Cmd->L3_L2_Obstacle == 0)
                {
                    cString.LoadString(IDS_Canel_PF);
                    wsprintf(s, cString);
//     wsprintf(s,"取消处理机故障 ");
                }
                else if (pL3Cmd->L3_L2_Obstacle == 1)
                {
                    cString.LoadString(IDS_Mark_PF);
                    wsprintf(s, cString);
//     wsprintf(s,"标志处理机故障 ");
                }
                else
                    wsprintf(s, "??%d??", pL3Cmd->L3_L2_Obstacle);

                strcat(s1, s);
            }

            if (pL3Cmd->ChangeOver != L3CmdOld[ucMainPara].ChangeOver)
            {
                bResult = TRUE;
                L3CmdOld[ucMainPara].ChangeOver = pL3Cmd->ChangeOver;

                if (pL3Cmd->ChangeOver == 1)
                {
                    cString.LoadString(IDS_Start_NSOF);
                    wsprintf(s, cString, pL3Cmd->AFSN);
//     wsprintf(s,"开始正常倒换FSN=%d ",pL3Cmd->AFSN);
                }
                else if (pL3Cmd->ChangeOver == 0)
                {
                    cString.LoadString(IDS_Terminate_NS);
                    wsprintf(s, cString);
//     wsprintf(s,"结束正常倒换 ");
                }
                else
                    wsprintf(s, "??%d??", pL3Cmd->ChangeOver);

                strcat(s1, s);
            }

            if (pL3Cmd->EmergencyChangeOver != L3CmdOld[ucMainPara].EmergencyChangeOver)
            {
                bResult = TRUE;
                L3CmdOld[ucMainPara].EmergencyChangeOver = pL3Cmd->EmergencyChangeOver;

                if (pL3Cmd->EmergencyChangeOver == 1)
                {
                    cString.LoadString(IDS_Start_US);
                    wsprintf(s, cString);
//     wsprintf(s,"开始紧急倒换 ");
                }
                else if (pL3Cmd->EmergencyChangeOver == 0)
                {
                    cString.LoadString(IDS_Terminate_US);
                    wsprintf(s, cString);
//     wsprintf(s,"结束紧急倒换 ");
                }
                else
                    wsprintf(s, "??%d??", pL3Cmd->EmergencyChangeOver);

                strcat(s1, s);
            }

            if (bResult)
            {
                cString.LoadString(IDS_MTP3_SCOM);
                wsprintf(szStr, cString, szCurDate, szCurTime, ucMainPara, s1);
//    wsprintf(szStr,"%s %s: MTP3向 %d# 信令链路发布命令=\"%s\"",szCurDate,szCurTime,ucPara,s1);

                if (nLogItem >= nListLogMaxItem)
                {
                    m_ListLog.DeleteAllItems();
                    nLogItem = 0;
                }

                m_ListLog.InsertItem(nLogItem, szStr);

                m_ListLog.EnsureVisible(nLogItem++, FALSE);
                //+++START+++added by yxh for 修改MSU写入文件方式, 2003.11.10
                WriteRunInfoToFile(szStr);
                //+++ END +++added by yxh for 修改MSU写入文件方式, 2003.11.10
            }

            break;

        case MNTR_LinkStatusChange:     // 信令链路编号在参数ucPara中传递
            //if(pTcpMsg->ucPara == 5)  //masked by yxh for 16E1 ss7, 2004.08.20

            if ((pTcpMsg->ucPara == 5) && (ucOldLinkStatus[ucMainPara] != 6)) //added by yxh for 16E1 ss7, 2004.08.20
            {
                wReAllocationCnt[ucMainPara] ++;
                wsprintf(szStr, "%d", wReAllocationCnt[ucMainPara]);
                m_Ss7PcmList.SetItemText(nLnkItemNo[ucMainPara], ITEM_ReAllocTime, szStr);
            }

            ucOldLinkStatus[ucMainPara] = pTcpMsg->ucPara; //added by yxh for 16E1 ss7, 2004.08.20

            switch (pTcpMsg->ucPara)
            {
            case 0:
                wsprintf(szStr, " ");
                break;
            case 1:
                cString.LoadString(IDS_Service_I);
                wsprintf(szStr, cString);
//    wsprintf(szStr,"业务中断" );
                break;
            case 2:
                cString.LoadString(IDS_Initial_P);
                wsprintf(szStr, cString);
//    wsprintf(szStr,"初始定位" );
                break;
            case 3:
                cString.LoadString(IDS_Positioining_Rdy);
                wsprintf(szStr, cString);
//    wsprintf(szStr,"定位/Rdy" );
                break;
            case 4:
                cString.LoadString(IDS_Positioning1);
                wsprintf(szStr, cString);
//    wsprintf(szStr,"定位/..." );
                break;
            case 5:
                cString.LoadString(IDS_Service_Open);
                wsprintf(szStr, cString);
//    wsprintf(szStr,"业务开通" );
                break;
            case 6:
                cString.LoadString(IDS_Processor_Failure);
                wsprintf(szStr, cString);
//    wsprintf(szStr,"处理机故障" );
                break;
                //default:wsprintf(szStr,"?%d",pMtp2Status->Link_Status); break;//masked by xxb,for c0000005 (访问侵犯) bug,2004.04.30
            default:wsprintf(szStr,"?%u", pTcpMsg->ucPara); break; //added by xxb,for c0000005 (访问侵犯) bug,2004.04.30
            }

            m_Ss7PcmList.SetItemText(nLnkItemNo[ucMainPara], ITEM_LinkStatus, szStr);

            break;

        case SS7LNK_L2StatusToL3: // 信令链路编号在参数ucPara中传递
            pMtp2Status = (PMTP2_STATUS) pMsuBuf;
            //time(&PcmStatusStartTime[0]);  //masked by yxh for 16E1 ss7, 2004.08.20
            //+++START+++ added by yxh for 16E1 ss7, 2004.08.20

            if (ucMainPara < pSrvrInfo->nMaxSs7Link)
            {
                time(&PcmStatusStartTime[ucMainPara]);
            }

            //+++ END +++ added by yxh for 16E1 ss7, 2004.08.20
            wsprintf(szStr, "%d#:  %2x  %2x %2x  %2x  %2x  %2x  %2x",
                     ucMainPara,
                     pMtp2Status->Link_Status,
                     pMtp2Status->L2_Obstacle,
                     pMtp2Status->Poc_Obstacle,
                     pMtp2Status->LSC_Link_Error,
                     pMtp2Status->CFSN,
                     pMtp2Status->Error_Type,
                     pMtp2Status->Change_Move_Completed
                    );

            if (nRcvMtp2StatusItem >= 200)
            {
                m_Mtp2StatusList.DeleteAllItems();
                nRcvMtp2StatusItem = 0;
            }

            m_Mtp2StatusList.InsertItem(nRcvMtp2StatusItem++, szStr);

            m_Mtp2StatusList.EnsureVisible(nRcvMtp2StatusItem - 1, FALSE);
            //+++START+++added by yxh for 修改MSU写入文件方式, 2003.11.10
            wsprintf(szRunInfo, "%s %s: %s", szCurDate, szCurTime, szStr);
            WriteRunInfoToFile(szRunInfo);
            //+++ END +++added by yxh for 修改MSU写入文件方式, 2003.11.10
            break;

        case SS7LNK_L2ToL3RcvMSU:
        case SS7LNK_L2ToL3ChoMSU:
            wsprintf(szStr, "%s %u %d#: ", szCurTime, dwRcvMsuCnt++, ucMainPara);
            pMsu = (PMSU)(pTcpMsg->ucMsu);

			if (nLogToPcap==1&& m_EnDisplayL23Msu)
			{
				ZeroMemory(szbufTemp,1024);
				for (WORD w = 0; w < pMsu->wLength; w++)
				{
					wsprintf(ttt, " %02x", pMsu->ucMsgBuf[w]);
					strcat(szbufTemp, ttt);
				}
				pchartobyte(szbufTemp,bt);
				dump_pcap(pMsuInfoPcapFile,pMsu->wLength,bt);
			}
			
            if (m_AutoTranslate)
            {
                //++Start++added by ouyang for ss7支持14位点码,2003.10.21
                if (pSs7LinkInfo[ucMainPara].nSpCodeLen == 14)
                {
                    TransformSp14ToSp24(pMsu, pTempMsu);
                    //pMsu = pTempMsu;//mask by yy for SC-5009, 14bit signal ps mode, rec msu log issue, 2010.07.20
                }
				//+++start+++add by yy for SC-5009, 14bit signal ps mode, rec msu log issue
				else
				{
					pTempMsu = pMsu;
				}
				//+++end+++

                //++End++added by ouyang for ss7支持14位点码,2003.10.21

                //bResult = TranslateMsu(pMsu->wLength, pMsu->ucMsgBuf, szStr);//mask by yy, 2010.07.20
				bResult = TranslateMsu(pTempMsu->wLength, pTempMsu->ucMsgBuf, szStr);//add by yy,2010.07.20
            }
            else     bResult = MakeRawMsuStr(pMsu->wLength, pMsu->ucMsgBuf, szStr);

            if (!bResult) break;

            if (nRcvMsuItem >= nRcvMsuListMaxItem)
            {
                m_RcvMsuList.DeleteAllItems();
                nRcvMsuItem = 0;
            }

            //added by ouyang 2002.10.18
            //+++START+++masked by yxh for 修改MSU写入文件方式, 2003.11.10
            /*
            if(m_WriteToFile)
             WriteMsuToFile(szStr,0);
            */
            //+++ END +++masked by yxh for 修改MSU写入文件方式, 2003.11.10

            //+++START+++added by yxh for 修改MSU写入文件方式, 2003.11.10
            if (m_WriteToFile && m_EnDisplayL23Msu)
            {
                memset(ucOriginal, 0, 900);
                MsuInfoHead.head.wLen = pMsu->wLength;
                MsuInfoHead.head.ucRS = 0;
                MsuInfoHead.head.wHour = system_time.wHour;
                MsuInfoHead.head.wMinute = system_time.wMinute;
                MsuInfoHead.head.wSecond = system_time.wSecond;
                MsuInfoHead.head.wMilliseconds = system_time.wMilliseconds;
                MsuInfoHead.head.ucCic = ucMainPara;

                for (ucJ = 0; ucJ < 7; ucJ++)
                {
                    ucOriginal[ucJ] = MsuInfoHead.uc[ucJ];
                }

                for (ucJ = 0; ucJ < pMsu->wLength; ucJ++)
                {
                    ucOriginal[7 + ucJ] = pMsu->ucMsgBuf[ucJ];
                }

                WriteMsuToFile(ucOriginal, pMsu->wLength + 7, &system_time);
            }

            //+++ END +++added by yxh for 修改MSU写入文件方式, 2003.11.10

            m_RcvMsuList.InsertItem(nRcvMsuItem, szStr);

            m_RcvMsuList.EnsureVisible(nRcvMsuItem++, FALSE);

            break;

        case SERVER_MTP3OK:
        case SERVER_MTP3Unusuable:
            if (ucMainPara == 1) // 某个DPC的业务状态消息
            {
                cString.LoadString(IDS_Route_TDPC);
                wsprintf(szStr, cString, szCurDate, szCurTime, pTcpMsg->ucPara);
//    wsprintf(szStr,"%s %s: 到DPC[%hu]的路由",szCurDate,szCurTime,pTcpMsg->ucPara);

                if (ucType == SERVER_MTP3OK)
                {
                    cString.LoadString(IDS_Available);
                    strcat(szStr, cString);
//     strcat(szStr,"可用");
                    cString.LoadString(IDS_Service_Open);
                    m_DpcList.SetItemText((int)pTcpMsg->ucPara, DPC_DpcUsable, cString);
//     m_DpcList.SetItemText( (int)pTcpMsg->ucPara, DPC_DpcUsable, "业务开通");
                }
                else
                {
                    cString.LoadString(IDS_Unavailable);
                    strcat(szStr, cString);
//     strcat(szStr,"不可用");
                    cString.LoadString(IDS_Service_I);
                    m_DpcList.SetItemText((int)pTcpMsg->ucPara, DPC_DpcUsable, cString);
//     m_DpcList.SetItemText( (int)pTcpMsg->ucPara, DPC_DpcUsable, "业务中断");
                }
            }
            else if (ucMainPara == 0) // 某个链路组的业务状态消息
            {
                cString.LoadString(IDS_Service_Open);
                cString1.LoadString(IDS_Service_I);
                m_Ss7PcmList.SetItemText(nLnkSetItemNo[pTcpMsg->ucPara],
                                         ITEM_LinkSetStatus,
                                         (ucType == SERVER_MTP3OK) ? cString : cString1);
//    m_Ss7PcmList.SetItemText( nLnkSetItemNo[pTcpMsg->ucPara],
//            ITEM_LinkSetStatus,
//            (ucType==SERVER_MTP3OK)?"业务开通":"业务中断");
            }

            break;

        default:

            switch (ucType)
            {
            case CLIENT_SsmReady:
                cString.LoadString(IDS_Client_ICTS);
                wsprintf(szStr, cString, szCurDate, szCurTime, ucPara);
//    wsprintf(szStr,"%s %s: %d# 客户端连接到服务器!",szCurDate,szCurTime,ucPara);
                break;

            case CLIENT_SsmExit:
                cString.LoadString(IDS_STRING_DISCLIENT);
                wsprintf(szStr, cString, szCurDate, szCurTime, ucPara);
//    wsprintf(szStr,"%s %s: %d# 客户端断开到服务器的连接!",szCurDate,szCurTime,ucPara);
                break;

            case SS7LNK_LinkReady:
                cString.LoadString(IDS_Signaling_LICTS);
                wsprintf(szStr, cString, szCurDate, szCurTime, ucPara);
//    wsprintf(szStr,"%s %s: %d# 信令链路连接到服务器!",szCurDate,szCurTime,ucPara);
                break;
            case SS7LNK_LinkExit:
                cString.LoadString(IDS_Signaling_LIDFS);
                wsprintf(szStr, cString, szCurDate, szCurTime, ucPara);
//    wsprintf(szStr,"%s %s: %d# 信令链路断开到服务器的连接!",szCurDate,szCurTime,ucPara);
                break;

            case CLIENT_TUPCicPcmNoAckError:
                cString.LoadString(IDS_Error_TFTSM);
                wsprintf(szStr,
                         cString,
                         szCurDate, szCurTime,
                         pTcpMsg->ucPara,
                         pTcpMsg->ucMsu[0],
                         pTcpMsg->ucMsu[1],
                         ucMainPara);
//    wsprintf(szStr,
//      "%s %s: 错误：TUP建立映射 \"DPC[%hu]:CicPcm[%hu] <==> LocalPcm[%hu]@IP[%hu]\" 失败",
//      szCurDate,szCurTime,
//      pTcpMsg->ucPara,
//      pTcpMsg->ucMsu[0],
//      pTcpMsg->ucMsu[1],
//      ucPara);
                break;

            case CLIENT_ISUPCicPcmNoAckError:
                cString.LoadString(IDS_Error_IFTSM);
                wsprintf(szStr,
                         cString,
                         szCurDate, szCurTime,
                         pTcpMsg->ucPara,
                         pTcpMsg->ucMsu[0],
                         pTcpMsg->ucMsu[1],
                         ucMainPara);
//    wsprintf(szStr,
//      "%s %s: 错误：ISUP建立映射 \"DPC[%hu]:CicPcm[%hu] <==> LocalPcm[%hu]@IP[%hu]\" 失败",
//      szCurDate,szCurTime,
//      pTcpMsg->ucPara,
//      pTcpMsg->ucMsu[0],
//      pTcpMsg->ucMsu[1],
//      ucPara);
                break;

            case ERROR_RcvInvalidTupCic:
                cString.LoadString(IDS_Error_TMWRIROD);
                wsprintf(szStr, cString, szCurDate, szCurTime, pTcpMsg->ucMsu[1], pTcpMsg->ucPara, pTcpMsg->ucMsu[0]);
//    wsprintf(szStr,"%s %s: 错误：在DPC[%hu]上收到未指定路由TUP消息! PCM:TS=%d:%d",szCurDate,szCurTime,pTcpMsg->ucMsu[1],pTcpMsg->ucPara,pTcpMsg->ucMsu[0]);
                break;
            case ERROR_UndefinedClientCic:
                cString.LoadString(IDS_Error_ECCINCITS);
                wsprintf(szStr, cString, szCurDate, szCurTime, ucMainPara, pTcpMsg->ucPara, pTcpMsg->ucMsu[0]);
//    wsprintf(szStr,"%s %s: 错误：查询主控的电路未在服务器中配置! IpID=%d,PCM=%d,TS=%d",szCurDate,szCurTime,ucPara,pTcpMsg->ucPara,pTcpMsg->ucMsu[0]);
                break;
            case SERVER_DisableClientTcpipSend:
                cString.LoadString(IDS_Stream_CATOOCAP);
                wsprintf(szStr, cString, szCurDate, szCurTime, ucMainPara);
//    wsprintf(szStr,"%s %s: 流控：禁止 %d# 客户端任何发送操作!",szCurDate,szCurTime,ucPara);
                break;
            case SERVER_EnableClientTcpipSend:
                cString.LoadString(IDS_Stream_CACFATO);
                wsprintf(szStr, cString, szCurDate, szCurTime, ucMainPara);
//    wsprintf(szStr,"%s %s: 流控：允许 %d# 客户端任何发送操作!",szCurDate,szCurTime,ucPara);
                break;

            case SERVER_DisableL4SendMsu:
            case SERVER_EnableL4SendMsu:

                if (ucType == SERVER_EnableL4SendMsu)
                {
                    cString.LoadString(IDS_Resume);
                    strcpy(s1, cString);
//     strcpy(s1,"恢复");
                }
                else
                {
                    cString.LoadString(IDS_Pause);
                    strcpy(s1, cString);
//     strcpy(s1,"暂停");
                }

                cString.LoadString(IDS_Stream_CCISLTD);

                wsprintf(szStr,
                         cString,
                         szCurDate, szCurTime,
                         s1,
                         ucMainPara,
                         pTcpMsg->ucPara);
//    wsprintf(szStr,
//      "%s %s: 流控：%s客户端IP[%d]向DPC[%hu]发送L4MSU",
//      szCurDate,szCurTime,
//      s1,
//      ucPara,
//      pTcpMsg->ucPara);
                break;

            case MNTR_RcvMsgOnUndefinedLink:
                cString.LoadString(IDS_Error_MIROUSL);
                wsprintf(szStr, cString, szCurDate, szCurTime, ucMainPara, pTcpMsg->ucPara);
//    wsprintf(szStr,"%s %s: 错误：在未定义信令链路(IP[%hu]:%hu#)上收到消息",szCurDate,szCurTime,ucPara,pTcpMsg->ucPara);
                break;

            case SERVER_DisableL2SendMsu:
                cString.LoadString(IDS_Stream_CProhibitSLMTSL);
                wsprintf(szStr, cString, szCurDate, szCurTime, ucMainPara);
//    wsprintf(szStr,"%s %s: 流控：禁止 %d# 信令链路MTP2发送L2-MSU!",szCurDate,szCurTime,ucPara);
                break;
            case SERVER_EnableL2SendMsu:
                cString.LoadString(IDS_Stream_CPermitSLMTSL);
                wsprintf(szStr, cString, szCurDate, szCurTime, ucMainPara);
//    wsprintf(szStr,"%s %s: 流控：允许 %d# 信令链路MTP2发送L2-MSU!",szCurDate,szCurTime,ucPara);
                break;
            case SS7LNK_DisableMtp3SendL2Msu:
                cString.LoadString(IDS_Stream_CCRSTStopSLTLL);
                wsprintf(szStr, cString, szCurDate, szCurTime, ucMainPara, pTcpMsg->ucPara);
//    wsprintf(szStr,"%s %s: 流控：%d# 客户端请求服务器停止向本机%d#链路发送L2-MSU!",szCurDate,szCurTime,ucPara,pTcpMsg->ucPara);
                break;
            case SS7LNK_EnableMtp3SendL2Msu:
                cString.LoadString(IDS_Stream_CCRSTStartSLTLL);
                wsprintf(szStr, cString, szCurDate, szCurTime, ucMainPara, pTcpMsg->ucPara);
//    wsprintf(szStr,"%s %s: 流控：%d# 客户端请求服务器开启向本机%d#链路发送L2-MSU!",szCurDate,szCurTime,ucPara,pTcpMsg->ucPara);
                break;
                //+++BEGIN+++ Added by xxb, for SS7支持发送SLTM,2004.02.06
            case SLTM_NOACK_ERR:

                if (pTcpMsg->ucMsu[0])
                {
                    cString.LoadString(IDS_Error_NATSLTMSOLLRFRS);
                    wsprintf(szStr, cString, szCurDate, szCurTime, ucPara);
//     wsprintf(szStr,"%s %s: 错误：%d# 链路发送的信号链路测试消息(SLTM)对端交换机没有应答!", szCurDate, szCurTime, i);
                }
                else
                {
                    cString.LoadString(IDS_Information_NATSLTMSOLLRFRS);
                    wsprintf(szStr, cString, szCurDate, szCurTime, ucPara);
//     wsprintf(szStr,"%s %s: 信息：%d# 链路发送的信号链路测试消息(SLTM)应答正常!", szCurDate, szCurTime, i);
                }

                break;

                //+++END+++ Added by xxb, for SS7支持发送SLTM,2004.02.06
            default:
                wsprintf(szStr, "%s: ??? unexpected ucType=%d", szCurTime, ucType);
            }

            if (nLogItem >= nListLogMaxItem)
            {
                m_ListLog.DeleteAllItems();
                nLogItem = 0;
            }

            m_ListLog.InsertItem(nLogItem, szStr);

            m_ListLog.EnsureVisible(nLogItem++, FALSE);
            //+++START+++added by yxh for 修改MSU写入文件方式, 2003.11.10
            WriteRunInfoToFile(szStr);
            //+++ END +++added by yxh for 修改MSU写入文件方式, 2003.11.10
            break;
        }//end of switch(ucType)
    }//end of while(1)
}






void CSs7MonitorDlg::OnCHECKAutoTranslate()
{
    UpdateData(TRUE);
}

void CSs7MonitorDlg::OnCHECKShowSNM()
{
    UpdateData(TRUE);
}

void CSs7MonitorDlg::OnCHECKShowSNT()
{
    UpdateData(TRUE);
}


BOOL CSs7MonitorDlg::MakeRawMsuStr(WORD wLength, PUCHAR pMsuBuf, LPSTR lpStr)
{
    static char t[9];

    for (WORD w = 0; w < wLength; w++)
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

BOOL CSs7MonitorDlg::TranslateMsu(WORD wLength, PUCHAR pMsuBuf, LPSTR lpStr)
{
    WORD  w, w2, wCicPcm, wCicTs;
    char  t[100];
    PTUP_HEAD pTupHead;
    PSNT_HEAD pSntHead;
    PUCHAR  pU;
    UCHAR  u, r, m, len;
    //+++START+++ added by yxh for Translate ISUP Msu, 2003.09.18
    UCHAR  ucMsgNum, ucSls;
    WORD  wV;
    wV = 0;
    CString  cString;
    //+++END++  added by yxh for Translate ISUP Msu, 2003.09.19

    //+++START+++ added by yxh for Show DPCOPC, 2004.04.26

    if (m_bShowDPCOPC)
    {
        wsprintf(t, "DPC=%u.%u.%u OPC=%u.%u.%u ", pMsuBuf[3], pMsuBuf[2], pMsuBuf[1], pMsuBuf[6], pMsuBuf[5], pMsuBuf[4]);
        strcat(lpStr, t);
    }

    //+++ END +++ added by yxh for Show DPCOPC, 2004.04.26
    switch (pMsuBuf[0]&0x0f)// modify by xxb, for Ss7子业务字段可配置,2005.02.28
    {
    case SIO_SNM:

        if (!m_ShowSNM) return FALSE;

        strcat(lpStr, "SNM ");

        for (w = 7; w < wLength; w++)
        {
            wsprintf(t, " %02x", pMsuBuf[w]);
            strcat(lpStr, t);
        }

        break;

    case SIO_SNT:

        if (!m_ShowSNT) return FALSE;

        pSntHead = (PSNT_HEAD)pMsuBuf;

        w2 = (WORD)(pSntHead->ucLength >> 4);

        if (pSntHead->ucH1H0 == SNT_SLTM) wsprintf(t, "SNT SLC=%d SLTM len=%d:", pSntHead->ucSlc, w2);
        else if (pSntHead->ucH1H0 == SNT_SLTA) wsprintf(t, "SNT SLC=%d SLTA len=%d:", pSntHead->ucSlc, w2);
        else                                   wsprintf(t, "SNT ???? ");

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

        default:  wsprintf(t,"TUP ???  CIC=%d:%d",wCicPcm, wCicTs); break;
        }

        strcat(lpStr, t);

        switch (pTupHead->ucH1H0)
        {
        case C_TUP_IAM:
        case C_TUP_IAI:
            pU = (PUCHAR) pMsuBuf + sizeof(TUP_HEAD);
            u = *pU;   pU++;
            w2 = *((PWORD)pU); pU += 2;
            cString.LoadString(IDS_Cat_MC);
            wsprintf(t, cString, u, w2);
//   wsprintf(t," CAT=%02x MP=%04x 被叫=", u, w2);
            len = strlen(t);

            for (w = 0, w2 = (w2 & 0xf000) >> 12; w < w2; w++)
            {
                r = w % 2;
                m = w / 2;
                t[len++] = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);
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
                    cString.LoadString(IDS_CallerID);
                    wsprintf(t, cString, u1st);
//     wsprintf(t," 主叫=%02x,", u1st);
                    len = strlen(t);

                    for (w = 0, w2 = (u1st & 0xf0) >> 4; w < w2; w++)
                    {
                        r = w % 2;
                        m = w / 2;
                        char tt;
                        tt = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

                        if (tt >= '0' && tt <= '9')
                            t[len++] = tt;
                    }

                    t[len] = 0;

                    strcat(lpStr, t);
                    pU += (w2 + 1) / 2;
                }

                //+++BEGIN+++ Appended by xxb, for IAI主叫信息由附加主叫信息位指示,2003.11.27
                if (u&0x04)
                {
                    UCHAR u1st = *pU; pU++;     //display 1st pointer octet
                    cString.LoadString(IDS_CallerID);
                    wsprintf(t, cString, u1st);
//     wsprintf(t," 主叫=%02x,", u1st);
                    len = strlen(t);

                    for (w = 0, w2 = (u1st & 0xf0) >> 4; w < w2; w++)
                    {
                        r = w % 2;
                        m = w / 2;
                        char tt;
                        tt = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

                        if (tt >= '0' && tt <= '9')
                            t[len++] = tt;
                    }

                    t[len] = 0;

                    strcat(lpStr, t);
                    pU += (w2 + 1) / 2;
                }//+++END+++ Appended by xxb, for IAI主叫信息由附加主叫信息位指示,2003.11.27

                //+++START+++ added by yxh for Translate IAI's orginal calleeID, 2003.11.19
                if (u & 0x20)
                {
                    UCHAR ucOriCalleeIDFlag = *pU; pU++;
                    cString.LoadString(IDS_OrigianlCalledID);
                    wsprintf(t, cString, ucOriCalleeIDFlag);
//     wsprintf(t," 原被叫=%02x,", ucOriCalleeIDFlag);
                    len = strlen(t);

                    for (w = 0, w2 = (ucOriCalleeIDFlag & 0xf0) >> 4; w < w2; w++)
                    {
                        r = w % 2;
                        m = w / 2;
                        char tt;
                        tt = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

                        if (tt >= '0' && tt <= '9')
                            t[len++] = tt;
                    }

                    t[len] = 0;

                    strcat(lpStr, t);
                    pU += (w2 + 1) / 2;
                }

                //+++ END +++ added by yxh for Translate IAI's orginal calleeID, 2003.11.19
            }

            break;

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
            cString.LoadString(IDS_Range);
            wsprintf(t, cString, len);
//   wsprintf(t," 范围=%02x", len);
            strcat(lpStr, t);

            if (len != 0 && pTupHead->ucH1H0 != C_TUP_GRS)
            {
                cString.LoadString(IDS_State);
                strcat(lpStr, cString);
//    strcat(lpStr," 状态=");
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

        /*strcat(lpStr,"ISUP ");
        for(w=7; w<wLength; w++)
        {
         wsprintf(t," %02x",pMsuBuf[w]);
         strcat(lpStr,t);
        }
        break;
        break;*/
        //+++START+++ added by yxh for Translate ISUP Msu, 2003.09.18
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

        default:   wsprintf(t,"ISUP ???   SLS=%02x, CIC=%d:%d",ucSls, wCicPcm, wCicTs); break;
        }

        strcat(lpStr, t);

        pU = pMsuBuf + 11;
        wV += 11;

        switch (ucMsgNum)
        {
        case C_ISUP_IAM :
            u  = *pU;   //接续性质指示码
            pU++; wV++;
            w  = *(PWORD)pU; //前向呼叫指示码
            pU += 2; wV += 2;
            r  = *pU;   //主叫用户类别
            pU++; wV++;
            m  = *pU;   //传输媒介要求
            wsprintf(t, " NOCI=%02x, FCI=%04x, CAT=%02x, TMR=%02x,", u, w, r, m);
            strcat(lpStr, t);
            pU += 3; wV += 3;
            w = *pU;   //被叫号码段长度
            pU++; wV++;
            u = *pU;   //地址性质指示码
            pU++; wV++;
            r = *pU;   //号码计划
            cString.LoadString(IDS_CalledID);
            wsprintf(t, cString, u, r);
//   wsprintf(t, " 被叫号码=%02x %02x, ", u, r);
            pU++; wV++;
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

            for (u = 0; u < w; u++)
            {
                r = u % 2;
                m = u / 2;
                t[len++] = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);
            }

            t[len] = 0;

            strcat(lpStr, t);
            pU += (w + 1) / 2; wV += (w + 1) / 2;

            //取主叫号码,若非主叫号码就简单打印出

            while ((*pU) && (wV < wLength))
            {
                if (*pU == C_ISUP_PARAM_CGPN)
                {
                    pU++; wV++;
                    w = *pU; //主叫号码部分长度
                    pU++; wV++;
                    u = *pU; //地址性质指示码
                    pU++; wV++;
                    r = *pU; //号码计划
                    //wsprintf(t, ", 主叫号码=%02x %02x, ", u, r); //masked by wangfeng for sc-908, 2008.5.5
                    //+++start+++ added by wangfeng for sc-908, 2008.5.5
                    cString.LoadString(IDS_CallerIDEx);
                    wsprintf(t, cString, u, r);
                    //+++end+++  added by wangfeng for sc-908, 2008.5.5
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

                    len = strlen(t);

                    for (u = 0; u < w; u++)
                    {
                        r = u % 2;
                        m = u / 2;
                        t[len++] = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);
                    }

                    t[len] = 0;

                    strcat(lpStr, t);
                    pU += (w + 1) / 2; wV += (w + 1) / 2;
                }
                else
                {
                    u = *pU; //参数
                    pU++; wV++;
                    w = *pU; //长度
                    pU++; wV++;
                    wsprintf(t, ", PARAM(%02x)=", u);
                    strcat(lpStr, t);

                    for (u = 0; u < w; u++)
                    {
                        wsprintf(t, " %02x", *pU);
                        pU++; wV++;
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
            cString.LoadString(IDS_Subsequent_N);
            wsprintf(t, cString);
//   wsprintf(t, "后续号码=");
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

            //+++start+++ added by cxq for ss7monitor解析错误的协议时异常退出, 2007.03.15

            if (wLength < wV)
            {
                strcat(lpStr, " error:");

                for (w = 7; w < wLength; w++)
                {
                    wsprintf(t, " %02x", pMsuBuf[w]);
                    strcat(lpStr, t);
                }

                break;
            }

            //+++ end +++ added by cxq for ss7monitor解析错误的协议时异常退出, 2007.03.15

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
            wsprintf(t, " BCI=%04x, Back Data:", w);
            strcat(lpStr, t);
            pU += 2; wV += 2;

            //+++start+++ added by cxq for ss7monitor解析错误的协议时异常退出, 2007.03.15

            if (wLength < wV)
            {
                strcat(lpStr, " error:");

                for (w = 7; w < wLength; w++)
                {
                    wsprintf(t, " %02x", pMsuBuf[w]);
                    strcat(lpStr, t);
                }

                break;
            }

            //+++ end +++ added by cxq for ss7monitor解析错误的协议时异常退出, 2007.03.15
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

            //+++start+++ added by cxq for ss7monitor解析错误的协议时异常退出, 2007.03.15

            if (wLength < wV)
            {
                strcat(lpStr, " error:");

                for (w = 7; w < wLength; w++)
                {
                    wsprintf(t, " %02x", pMsuBuf[w]);
                    strcat(lpStr, t);
                }

                break;
            }

            //+++ end +++ added by cxq for ss7monitor解析错误的协议时异常退出, 2007.03.15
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
            wsprintf(t, " IRI=%04x, Back Data:", w);
            strcat(lpStr, t);
            pU += 2; wV += 2;

            //+++start+++ added by cxq for ss7monitor解析错误的协议时异常退出, 2007.03.15

            if (wLength < wV)
            {
                strcat(lpStr, " error:");

                for (w = 7; w < wLength; w++)
                {
                    wsprintf(t, " %02x", pMsuBuf[w]);
                    strcat(lpStr, t);
                }

                break;
            }

            //+++ end +++ added by cxq for ss7monitor解析错误的协议时异常退出, 2007.03.15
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
            wsprintf(t, " II=%04x, Back Data:", w);
            strcat(lpStr, t);
            pU += 2; wV += 2;

            //+++start+++ added by cxq for ss7monitor解析错误的协议时异常退出, 2007.03.15

            if (wLength < wV)
            {
                strcat(lpStr, " error:");

                for (w = 7; w < wLength; w++)
                {
                    wsprintf(t, " %02x", pMsuBuf[w]);
                    strcat(lpStr, t);
                }

                break;
            }

            //+++ end +++ added by cxq for ss7monitor解析错误的协议时异常退出, 2007.03.15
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
            wsprintf(t, " BCI=%04x, Back Data:", w);
            strcat(lpStr, t);
            pU += 2; wV += 2;

            //+++start+++ added by cxq for ss7monitor解析错误的协议时异常退出, 2007.03.15

            if (wLength < wV)
            {
                strcat(lpStr, " error:");

                for (w = 7; w < wLength; w++)
                {
                    wsprintf(t, " %02x", pMsuBuf[w]);
                    strcat(lpStr, t);
                }

                break;
            }

            //+++ end +++ added by cxq for ss7monitor解析错误的协议时异常退出, 2007.03.15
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

            //+++start+++ added by cxq for ss7monitor解析错误的协议时异常退出, 2007.03.15

            if (wLength < wV)
            {
                strcat(lpStr, " error:");

                for (w = 7; w < wLength; w++)
                {
                    wsprintf(t, " %02x", pMsuBuf[w]);
                    strcat(lpStr, t);
                }

                break;
            }

            //+++ end +++ added by cxq for ss7monitor解析错误的协议时异常退出, 2007.03.15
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
            cString.LoadString(IDS_Cause_Indicator);
            strcat(lpStr, cString);
//   strcat(lpStr, " 原因指示码:");

            for (w = 0; w < u; w++)
            {
                wsprintf(t, " %02x", *pU);
                pU++; wV++;
                strcat(lpStr, t);
            }

            strcat(lpStr, ", Back Data:");

            //+++start+++ added by cxq for ss7monitor解析错误的协议时异常退出, 2007.03.15

            if (wLength < wV)
            {
                strcat(lpStr, " error:");

                for (w = 7; w < wLength; w++)
                {
                    wsprintf(t, " %02x", pMsuBuf[w]);
                    strcat(lpStr, t);
                }

                break;
            }

            //+++ end +++ added by cxq for ss7monitor解析错误的协议时异常退出, 2007.03.15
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
            cString.LoadString(IDS_Range_CSI);
            wsprintf(t, cString, u);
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
            cString.LoadString(IDS_Range_State);
            wsprintf(t, cString, r);
//   wsprintf(t, " 范围=%02x, 状态=", r);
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
            cString.LoadString(IDS_Inhibit_Type);
            wsprintf(t, cString, u);
//   wsprintf(t, " 阻断类型=%02x", u);
            strcat(lpStr, t);
            pU++;
            u = *pU;   //范围和状态指针
            pU += u;
            u = *pU;   //范围和状态段长度
            pU++;
            r = *pU;   //范围
            cString.LoadString(IDS_Range_State);
            wsprintf(t, cString, r);
//   wsprintf(t, " 范围=%02x, 状态=", r);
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
            cString.LoadString(IDS_Range);
            wsprintf(t, cString, u);
//   wsprintf(t, " 范围=%02x", u);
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

        //+++END+++  added by yxh for Translate ISUP Msu, 2003.09.18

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
        strcat(lpStr, "??? ");

        for (w = 0; w < wLength; w++)
        {
            wsprintf(t, " %02x", pMsuBuf[w]);
            strcat(lpStr, t);
        }

        break;
    }

    return TRUE;
}


void CSs7MonitorDlg::InitErrLogList()
{
// LIST_PARA Mtp3ToMtp2CmdListPara = {465,"运行日志"};
    CString cString;

    LIST_PARA Mtp3ToMtp2CmdListPara = {465, ""};
    cString.LoadString(IDS_Run_Log);
    strcpy(Mtp3ToMtp2CmdListPara.szText, cString);

    LV_COLUMN lvc;

    lvc.pszText  = Mtp3ToMtp2CmdListPara.szText;
    lvc.cx       = Mtp3ToMtp2CmdListPara.ColumnWidth;
    lvc.mask     = LVCF_WIDTH | LVCF_TEXT | LVCF_SUBITEM | LVCF_FMT;
    lvc.iSubItem = 0;
    lvc.fmt      = LVCFMT_LEFT;
    m_ListLog.InsertColumn(0, &lvc);

    m_ListLog.SetBkColor(RGB(0, 127, 127));
    m_ListLog.SetTextColor(RGB(255, 255, 255));
    m_ListLog.SetTextBkColor(RGB(0, 127, 127));
}

int CSs7MonitorDlg::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CDialog::OnCreate(lpCreateStruct) == -1)
        return -1;

    PostMessage(CXG_CREATE, 0, 0);

    m_hIconMtp3      = AfxGetApp()->LoadIcon(IDI_ICON_MTP3S0);

    m_hIconMtp3Error = AfxGetApp()->LoadIcon(IDI_ICON_MTP3S1);

    m_hIconMtp3Ok    = AfxGetApp()->LoadIcon(IDI_ICON_MTP3OK);

    SetSystemTray();

    return 0;
}

LRESULT CSs7MonitorDlg::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case CXG_SELICON:

        switch (lParam)
        {
        case WM_LBUTTONDBLCLK:
            ShowWindow(SW_SHOW);
            SetFocus();
            break;

        case WM_RBUTTONDOWN:

            if (wParam == IDR_MAINFRAME)
            {/*
    POINT pt;
    GetCursorPos(&pt);   //取得鼠标位置

    CMenu m_Menu, *pMenu;
    m_Menu.LoadMenu(IDR_SS7SERVER_MENU);

    pMenu = m_Menu.GetSubMenu(0);
    SetForegroundWindow();
    pMenu->TrackPopupMenu(TPM_RIGHTBUTTON, pt.x, pt.y, this);
    pMenu->

    PostMessage(WM_NULL, 0, 0 );*/
            }

            break;
        }

        break;

    case WM_SYSCOMMAND:

        if (wParam == SC_MINIMIZE)
        {
            ShowWindow(SW_HIDE); //接收到最小化消息时主窗口隐藏
            return 0;
        }

        break;

    case CXG_CREATE:
        ShowWindow(SW_HIDE);
        return 0;
    }

    return CDialog::WindowProc(message, wParam, lParam);
}


BOOL CSs7MonitorDlg::SetSystemTray()
{
    Tray.cbSize           = sizeof(NOTIFYICONDATA);
    Tray.hWnd             = this->m_hWnd;
    Tray.uID              = IDR_MAINFRAME;
    Tray.uFlags           = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    Tray.uCallbackMessage = CXG_SELICON;
    Tray.hIcon            = LoadIcon(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDR_MAINFRAME));

    CString cString;
    cString.LoadString(IDS_SS7_Server);
    strcpy(Tray.szTip, cString);
// strcpy(Tray.szTip,"No.7信令服务器");

    if (Shell_NotifyIcon(NIM_ADD, &Tray))
        bSetSystemTray = TRUE;

    return TRUE;
}

BOOL CSs7MonitorDlg::ClearSystemTray()
{
    if (bSetSystemTray)
    {
        Tray.cbSize = sizeof(NOTIFYICONDATA);
        Tray.hWnd   = this->m_hWnd;
        Tray.uID    = IDR_MAINFRAME;     //保证删除的是我们的图标
        Shell_NotifyIcon(NIM_DELETE, &Tray);
    }

    return TRUE;
}


void CSs7MonitorDlg::ModifySystemTrayIcon(HICON hIcon)
{
    Tray.hIcon   = hIcon;
    Tray.uFlags |= NIF_ICON;
    Shell_NotifyIcon(NIM_MODIFY, &Tray);
}



void CSs7MonitorDlg::OnCHECKEnDisplayL32Msu()
{
    UpdateData(TRUE);
    pSrvrInfo->bEnDisplayL32Msu = m_EnDisplayL32Msu;
}

void CSs7MonitorDlg::OnCHECKEnDisplayL23Msu()
{
    UpdateData(TRUE);
    pSrvrInfo->bEnDisplayL23Msu = m_EnDisplayL23Msu;
}

void CSs7MonitorDlg::OnBUTTONGwSwitch()
{
    CString cString;

    if (!GwSwitch())
    {
        cString.LoadString(IDS_Fail_TSG);
        MessageBox(cString, NULL, MB_OK);
    }
}

//+++START+++ masked by yxh for 修改MSU写入文件方式, 2003.11.10
/*
//added by ouyang 2002.10.18 ---begin
//该函数的打开或关闭文件，当打开的文件大于MaxFileSize时候关闭，
//生成一个新的文件，文件名为原文件名中序号部分加1
void CSs7MonitorDlg::OnCHECKWriteToFile()
{
 char str[100];
 UpdateData(TRUE);
 if(m_WriteToFile)
 {
  if(pFile[0])
   fclose(pFile[0]);
  if(pFile[1])
   fclose(pFile[1]);
//打开要写入收到的消息的文件
  if(m_EnDisplayL23Msu)
  {
   while(1)
   {
   wsprintf(Filename[0],"msu_rcv%d%s",FileIndex[0],".txt");
   pFile[0]=fopen(Filename[0],"a+t");

   if(pFile[0]==NULL)
   {
    m_WriteToFile=FALSE;
    wsprintf(str,"打开或创建%s文件失败!",Filename[0]);
    MessageBox(str,NULL,MB_OK);
    return;
   }
   fseek(pFile[0],0,SEEK_END);
   if(ftell(pFile[0])<MaxFileSize)break;
   else
    FileIndex[0]++;
   fclose(pFile[0]);

   }

  }
//打开要发送的消息的文件
  if(m_EnDisplayL32Msu)
  {
   while(1)
   {
   wsprintf(Filename[1],"msu_send%d%s",FileIndex[1],".txt");
   pFile[1]=fopen(Filename[1],"a+t");
   if(pFile[1]==NULL)
   {
    m_WriteToFile=FALSE;
    if(pFile[0])fclose(pFile[0]);
    wsprintf(str,"打开或创建%s文件失败!",Filename[1]);
    MessageBox(str,NULL,MB_OK);
    return;
   }
   fseek(pFile[1],0,SEEK_END);
   if(ftell(pFile[1])<MaxFileSize)break;
   else
    FileIndex[1]++;
   fclose(pFile[1]);
   }

  }
 }
 else
 {
  if(pFile[0])fclose(pFile[0]);
  if(pFile[1])fclose(pFile[1]);
 }
}
//写入消息到文件，2个参数分别为要写入的消息缓冲和写入的文件
BOOL CSs7MonitorDlg::WriteMsuToFile(LPSTR lpStr,int i)
{

 if(i==0)
 {
  if(!m_EnDisplayL23Msu)
   return TRUE;
 }
 else
 {
  if(!m_EnDisplayL32Msu)
   return TRUE;
 }
//对要写入的文件进行处理，看文件是否打开，以及文件大小是否超过1200*1024
 if(!pFile[i])
 {
  if(i==0)
   while(1)
   {
   wsprintf(Filename[0],"msu_rcv%d%s",FileIndex[0],".txt");
   pFile[i]=fopen(Filename[0],"a+t");
   if(!pFile[i])
    return FALSE;
   fseek(pFile[i],0,SEEK_END);
   if(ftell(pFile[i])<MaxFileSize)
    break;
   else
    FileIndex[0]++;
   fclose(pFile[0]);
   }
  else
   while(1)
   {
   wsprintf(Filename[1],"msu_send%d%s",FileIndex[1],".txt");
   pFile[i]=fopen(Filename[1],"a+t");
   if(!pFile[i])
    return FALSE;
   fseek(pFile[i],0,SEEK_END);
   if(ftell(pFile[i])<MaxFileSize)
    break;
   else
    FileIndex[1]++;
   fclose(pFile[1]);
   }
 }
 else
 {
  if(i==0)
   while(1)
   {
   fseek(pFile[i],0,SEEK_END);
   if(ftell(pFile[i])<MaxFileSize)
    break;
   else
    FileIndex[0]++;
   fclose(pFile[0]);
   wsprintf(Filename[0],"msu_rcv%d%s",FileIndex[0],".txt");
   pFile[i]=fopen(Filename[0],"a+t");
   if(!pFile[i])
    return FALSE;
   }
  else
   while(1)
   {
   fseek(pFile[i],0,SEEK_END);

   if(ftell(pFile[i])<MaxFileSize)
    break;
   else
    FileIndex[1]++;
   fclose(pFile[1]);
   wsprintf(Filename[1],"msu_send%d%s",FileIndex[1],".txt");
   pFile[i]=fopen(Filename[1],"a+t");
   if(!pFile[i])
    return FALSE;
   }

 }

   fprintf(pFile[i],"%s\n",lpStr);

   return TRUE;
}

void CSs7MonitorDlg::OnClose()
{
 if(pFile[0])fclose(pFile[0]);

 if(pFile[1])fclose(pFile[1]);
 CDialog::OnClose();
}
//added by ouyang 2002.10.18 ---end
*/
//+++ END +++ masked by yxh for 修改MSU写入文件方式, 2003.11.10

BOOL  TransformSp14ToSp24(PMSU pSource, PMSU pResult)
{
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

    switch (pSource->ucMsgBuf[0])
    {
    case SIO_TUP:
        //CIC:12->16
        pResult->ucMsgBuf[7]  = (pSource->ucMsgBuf[4] & 0xf0) >> 4; //0000 xxxx xxxx 0000
        pResult->ucMsgBuf[7] |= (pSource->ucMsgBuf[5] & 0x0f) << 4;
        pResult->ucMsgBuf[8]  = (pSource->ucMsgBuf[5] & 0xf0) >> 4; //xxxx 0000

        memcpy(&pResult->ucMsgBuf[9], &pSource->ucMsgBuf[6], pSource->wLength - 6);
        pResult->wLength = pSource->wLength + 3;
        break;

    default:
        //SLS:4->8
        pResult->ucMsgBuf[7]  = (pSource->ucMsgBuf[4] & 0xf0) >> 4; //xxxx 0000

        memcpy(&pResult->ucMsgBuf[8], &pSource->ucMsgBuf[5], pSource->wLength - 5);
        pResult->wLength = pSource->wLength + 3;
        break;
    }

    return TRUE;
}

//+++START+++ added by yxh for 修改MSU写入文件方式, 2003.11.10
BOOL CSs7MonitorDlg::GetCurFileHandle(PSYSTEMTIME pSysTime, FILE* pFile, DWORD* pdwCurSize, PSYSTEMTIME pOldSysTime)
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
    GetModuleFileName(NULL,szPathName,MAX_PATH);
	char *p = &szPathName[strlen(szPathName)-1];
    while (*p != '\\') p--;
    if (p) *p = '\0';
    wsprintf(szFileName, "\\%d%d%d.msu", pSysTime->wYear, pSysTime->wMonth, pSysTime->wDay);
    strcat(szPathName, "\\log");
    strcat(szPathName, szFileName);
    memcpy(pOldSysTime, pSysTime, sizeof(SYSTEMTIME));

    pMsuInfoFile = fopen(szPathName, "a+b"); //首先以追加的方式打开

    if (pMsuInfoFile == NULL)
        return FALSE;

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

        wCurPos = pSysTime->wHour * 6 + pSysTime->wMinute / 10;

        for (w = wCurPos + 1; w < MSUINFO_FILEINDEX_SIZE; w++)
        {
            if (dwIndex[w] > 0)
                break;
        }

        if (w == MSUINFO_FILEINDEX_SIZE)
        {
            pMsuInfoFile = fopen(szPathName, "r+b");

            if (pMsuInfoFile == NULL)
                return FALSE;

            *pdwCurSize = dwIndex[wCurPos];

            return TRUE;
        }
    }

    if (pMsuInfoFile != NULL)
    {
        fclose(pMsuInfoFile);
        pMsuInfoFile = NULL;
    }

    pMsuInfoFile = fopen(szPathName, "w+b");

    if (pMsuInfoFile == NULL)
        return FALSE;

    fseek(pMsuInfoFile, 0L, SEEK_SET);

    DWORD dwConst[MSUINFO_FILEINDEX_SIZE];

    memset(dwConst, 0, MSUINFO_FILEINDEX_SIZE*sizeof(DWORD));

    fwrite(dwConst, sizeof(DWORD), MSUINFO_FILEINDEX_SIZE, pMsuInfoFile);

    *pdwCurSize = 0;

    return TRUE;
}

BOOL CSs7MonitorDlg::WriteMsuToFile(UCHAR* pucBuf, WORD wLen, PSYSTEMTIME pSystemTime)
{
    if (pMsuInfoFile == NULL)
        return FALSE;

    //masked by yxh for Ss7Monitor write msu bug, 2004.04.21
    /*
    static WORD OldMinute=60;
    if(OldMinute!=pSystemTime->wMinute && pSystemTime->wMinute%10==0) //避免一分中内连续清零
    {
     dwCurBlockSize = 0;
     OldMinute = pSystemTime->wMinute;
    }
    */
    fseek(pMsuInfoFile, 0L, SEEK_END);

    fwrite(pucBuf, 1, wLen, pMsuInfoFile);

    dwCurBlockSize += (DWORD)wLen;

    fseek(pMsuInfoFile, ((pSystemTime->wHour) * 6 + (pSystemTime->wMinute) / 10)*sizeof(DWORD), SEEK_SET);

    fwrite(&dwCurBlockSize, sizeof(DWORD), 1, pMsuInfoFile);

    if (dwSaveMsuInfoCnt >= SAVEMSUINFO_PERIOD)
    {
        dwSaveMsuInfoCnt = 0;

        if (fflush(pMsuInfoFile) == EOF)
            return FALSE;
    }

    return TRUE;
}

BOOL CSs7MonitorDlg::WriteRunInfoToFile(LPSTR lpStr)
{
    if (pRunInfoFile == NULL)
        return FALSE;

    fseek(pRunInfoFile, 0L, SEEK_END);

    fprintf(pRunInfoFile, "%s\n", lpStr);

    if (fflush(pRunInfoFile) == EOF)
        return FALSE;

    return TRUE;
}

void CSs7MonitorDlg::OnCHECKWriteToFile()
{
    // TODO: Add your control notification handler code here
    SYSTEMTIME  system_time;
    CString   strCurFileName;
    CString   cString1, cString2;
    UpdateData(TRUE);
    GetLocalTime(&system_time);

    if (pMsuInfoFile != NULL)
    {
        fclose(pMsuInfoFile);
        pMsuInfoFile = NULL;
    }

    //+++START+++ added by yxh for Ss7Monitor write msu bug, 2004.04.21
    if (!m_WriteToFile)
    {
        return;
    }

    //+++ END +++ added by yxh for Ss7Monitor write msu bug, 2004.04.21
    if (!GetCurFileHandle(&system_time, pMsuInfoFile, &dwCurBlockSize, &OldSysTime))
    {
        cString1.LoadString(IDS_Fail_TULFMINWTLF);
        cString2.LoadString(IDS_Prompt);
        MessageBox(cString1, cString2, MB_OK | MB_ICONWARNING);
//  MessageBox("更新日志文件失败，MSU消息将不会被写入日志文件", "提示", MB_OK|MB_ICONWARNING);
    }
}

//+++ END +++ added by yxh for 修改MSU写入文件方式, 2003.11.10

void CSs7MonitorDlg::OnCheckShowDpcopc()
{
    // TODO: Add your control notification handler code here
    UpdateData(TRUE);
}

BOOL CAboutDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    // TODO: Add extra initialization here

    if (g_dwLanguageConversion != g_dwCHINESE_SIMPLIFIED)
    {
        SetWindowText(Ss7AboutLab1);
        SetEngWinLab(this, IDC_STATIC_SS7A2, Ss7AboutLab2);
        SetEngWinLab(this, IDC_STATIC_SS7A3, Ss7AboutLab3);
        SetEngWinLab(this, IDC_STATIC_SS7A4, Ss7AboutLab4);
        SetEngWinLab(this, IDOK, Ss7AboutLab5);
    }

    return TRUE;  // return TRUE unless you set the focus to a control

    // EXCEPTION: OCX Property Pages should return FALSE
}

//+++begin+++ added by xxb, for ss7monitor.exe界面无法显示, 2005.10.12
LRESULT CSs7MonitorDlg::OnTaskBarCreated(WPARAM wParam, LPARAM lParam)
{
    ClearSystemTray();
    SetSystemTray();
    ucOldMaxSs7LinkOkCnt = 0;
    return 1;
}//+++end+++ added by xxb, for ss7monitor.exe界面无法显示, 2005.10.12


//+++start added by tlg for DS-8678 for 2012.04.14 
void CSs7MonitorDlg::OnRegistrationSystem() 
{
	char szErrMsg[300];

	// TODO: Add your control notification handler code here
	//char szErrMsg[300];
	SC_HANDLE Service,scm;
	char szCmdLine[1024]="";
	
	scm = OpenSCManager(NULL,NULL,SC_MANAGER_CREATE_SERVICE );
	if (!scm)
	{
		wsprintf(szErrMsg,"OpenSCManager ERROR!");
		MessageBox(szErrMsg,"CreateService ERROR!",MB_OK);
		return;
	}
		
	GetModuleFileName(GetModuleHandle(NULL),szPath,1024);
	wsprintf(szCmdLine,"\"%s\" -service",szPath);

	Service = CreateService(scm,pServiceName,pDisplayName,SERVICE_ALL_ACCESS,SERVICE_WIN32_OWN_PROCESS,
		SERVICE_AUTO_START,SERVICE_ERROR_NORMAL,szCmdLine,
         0,0,0,0,0);
	if (!Service)
	{
		//OUT_DEBUG("CreateService ERROR!");
		wsprintf(szErrMsg,"Services have been registered");
		MessageBox(szErrMsg,"CreateService ERROR!",MB_OK);
		CloseServiceHandle(scm);	
		return;
	}
	//+++Start+++Add by zyj for DS-12526 for 2012.08.29
	else
	{
		MessageBox("Register Service Successful",MB_OK);
	}
    //+++End+++Add by zyj for DS-12526 for 2012.08.29
	CloseServiceHandle(Service);
	CloseServiceHandle(scm);

	return;

	 
}

void CSs7MonitorDlg::OnCancellationService() 
{
	// TODO: Add your control notification handler code here
	char szErrMsg[300];
	SC_HANDLE Service,scm;
     SERVICE_STATUS status;
     BOOL success;
     if (pServiceName==NULL)
     {
         return;
     }
     scm = OpenSCManager(NULL,NULL,SC_MANAGER_ENUMERATE_SERVICE);
     if (!scm)
	 {
		wsprintf(szErrMsg,"OpenSCManager ERROR!");
		MessageBox(szErrMsg,"Cancellation of Service Failure!",MB_OK);
         CloseServiceHandle(scm);
         return;
     }
     Service = OpenService(scm,pServiceName,SERVICE_ALL_ACCESS|DELETE);
     if (!Service)
	 {
		 wsprintf(szErrMsg,"The service has been cancellation of registration!");
		 MessageBox(szErrMsg,"Cancellation of Service Failure!",MB_OK);
         CloseServiceHandle(Service);
         CloseServiceHandle(scm);
         return;
     }
     success = QueryServiceStatus(Service,&status);
     if (!success)
	 {
         wsprintf(szErrMsg,"QueryServiceStatus ERROR!");
		 MessageBox(szErrMsg,"Cancellation of Service Failure!",MB_OK);
         CloseServiceHandle(Service);
         CloseServiceHandle(scm);
         return;
     }
     if (status.dwCurrentState!=SERVICE_STOPPED)
     {
         success = ControlService(Service,SERVICE_CONTROL_STOP,&status);
         if (!success)
		 {
			  wsprintf(szErrMsg,"ControlService ERROR!");
		      MessageBox(szErrMsg,"Cancellation of Service Failure!",MB_OK);
              CloseServiceHandle(Service);
              CloseServiceHandle(scm);
              return;
         }
     }
     success = DeleteService(Service);
     if (!success)
	 {
         wsprintf(szErrMsg,"DeleteService ERROR!");
		 MessageBox(szErrMsg,"Cancellation of Service Failure!",MB_OK);
         CloseServiceHandle(Service);
         CloseServiceHandle(scm);
         return;
     }
	 //+++Start+++Add by zyj for DS-12526 for 2012.08.29
	 else
	 {
		 MessageBox("Delete Service Successful",MB_OK);
	 }
     //+++End+++Add by zyj for DS-12526 for 2012.08.29
     CloseServiceHandle(Service);
     CloseServiceHandle(scm);
     return;


}

void WINAPI ServiceMain(DWORD argc, LPTSTR *argv) 
{
	
	char szErrMsg[300];  
	DWORD   specificError; 
	PROCESS_INFORMATION pi; 
	STARTUPINFO si; //一些必备参数设置 
    m_ServiceStatus.dwServiceType = SERVICE_WIN32;   
    m_ServiceStatus.dwCurrentState = SERVICE_START_PENDING;   
    m_ServiceStatus.dwControlsAccepted = SERVICE_ACCEPT_STOP;   
    m_ServiceStatus.dwWin32ExitCode = 0;   
    m_ServiceStatus.dwServiceSpecificExitCode = 0;   
    m_ServiceStatus.dwCheckPoint = 0;   
    m_ServiceStatus.dwWaitHint = 0;  

	OutputDebugString("enter");
    m_ServiceStatusHandle = RegisterServiceCtrlHandler(pServiceName, ServiceCtrlHandler);     
    if (m_ServiceStatusHandle == (SERVICE_STATUS_HANDLE)0)   
    {   
		return;
    }  
	SetServiceStatus(m_ServiceStatusHandle, &m_ServiceStatus);
	m_ServiceStatus.dwWin32ExitCode = S_OK;
	m_ServiceStatus.dwCheckPoint = 0;
	m_ServiceStatus.dwWaitHint = 0;

    m_ServiceStatus.dwCurrentState = SERVICE_RUNNING;   
    if(!SetServiceStatus(m_ServiceStatusHandle,&m_ServiceStatus))   
    {   
		return;
    } 
// 	GetModuleFileName(GetModuleHandle(NULL),szPath,1024);
// 	memset(&si, 0, sizeof(STARTUPINFO)); 
// 	si.cb = sizeof(STARTUPINFO);
// 	si.dwFlags = STARTF_USESHOWWINDOW;
// 	si.wShowWindow = SW_SHOW;
// 	
// 	if(!CreateProcess(szPath,NULL,NULL,NULL,FALSE,0,NULL,NULL,&si,&pi))
// 	{
// 		  
// 		 //wsprintf(szErrMsg,"%s:Call failure",szPath);
// 		 return;
// 	}
// 	wsprintf(szErrMsg,"enter");
// 	AfxMessageBox(szErrMsg, MB_OK, 0);
 	while(m_ServiceStatus.dwCurrentState == SERVICE_START_PENDING)
 	{
 		;
 	}
}


void WINAPI ServiceCtrlHandler(DWORD Opcode) 
{ 
	switch(Opcode)   
    {   
		case SERVICE_CONTROL_PAUSE:   
			 m_ServiceStatus.dwWin32ExitCode = 0; 
             m_ServiceStatus.dwCurrentState   =   SERVICE_PAUSED;  
			 SetServiceStatus(m_ServiceStatusHandle,&m_ServiceStatus);
             break;   
  
        case SERVICE_CONTROL_CONTINUE:   
              m_ServiceStatus.dwCurrentState   =   SERVICE_RUNNING;   
              break;   
                
		case SERVICE_CONTROL_STOP:   
             m_ServiceStatus.dwWin32ExitCode   =   0;   
             m_ServiceStatus.dwCurrentState     =   SERVICE_STOPPED;   
             m_ServiceStatus.dwCheckPoint         =   0;   
             m_ServiceStatus.dwWaitHint             =   0;   
             SetServiceStatus   (m_ServiceStatusHandle,&m_ServiceStatus); 
			if (GwSwitch != NULL)
			{
				GwSwitch();
			}
			Sleep(2000);
			dlg.DestroyWindow();
			break; 
		default: 
             break;   
    }             
        return;   
} 
//+++end added by tlg for DS-8678 for 2012.04.14 

//++Start++ added by xxj for DS-12150 2012.08.07
BOOL CSs7MonitorDlg::GetVersionAndDisplay()
{
    CString strWndText;  
	CString strVersionProgram, strVersionDriver;

	strVersionProgram.Empty();
	strVersionDriver.Empty();
	GetWindowText(strWndText);
	if (g_dwLanguageConversion != g_dwCHINESE_SIMPLIFIED)
		strWndText += "   Driver Version : ";
	else
		strWndText += "   驱动版本: ";
	strVersionDriver = GetDriverVersion();
	if (strVersionDriver.IsEmpty())
	{
		return FALSE;
	}
	strWndText += strVersionDriver;
	if (g_dwLanguageConversion != g_dwCHINESE_SIMPLIFIED)
		strWndText += " --- Program Version: ";
	else		
		strWndText += " --- 程序版本: ";
	strVersionProgram = GetProgramVersion();
	if (strVersionProgram.IsEmpty())
	{
		return FALSE;
	}
	strWndText += strVersionProgram;
	SetWindowText(strWndText);

	if (strVersionDriver.Compare(strVersionProgram))
	{
		if (g_dwLanguageConversion != g_dwCHINESE_SIMPLIFIED)
			MessageBox("Program Version is not identical to Driver, that may make the program fail to work.", "Warning", MB_ICONWARNING);
		else
			MessageBox("程序版本和驱动版本不匹配，这可能导致本程序不能正常工作.", "警告", MB_ICONWARNING);
	}
	return TRUE;
}

CString CSs7MonitorDlg::GetProgramVersion() 
{
	LPBYTE mVersionData;
    //Allocate buffer and retrieve version information
    DWORD dwHandle;
    DWORD dwVersionInfoSzie;
    char szFilePath[MAX_PATH];
    //Retrieve the language character-set
    UINT  querySize;
    DWORD* pTransTable;
    DWORD mLangCharset;
	HANDLE hFile;
	CString strProgramVersion;

	strProgramVersion.Empty();
	ZeroMemory(szFilePath, MAX_PATH);
	GetModuleFileName(NULL, szFilePath, MAX_PATH);

	hFile = ::CreateFile(szFilePath,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
	if (hFile == INVALID_HANDLE_VALUE)
	{
		return strProgramVersion;
	}
	CloseHandle(hFile);
	
	dwVersionInfoSzie = GetFileVersionInfoSize(szFilePath, &dwHandle);
	mVersionData = new BYTE[dwVersionInfoSzie];
	if(!::GetFileVersionInfo(szFilePath, NULL, dwVersionInfoSzie, (void **)mVersionData))
	{
		delete []mVersionData;
		return strProgramVersion;
	}  
    
	//get the language setting first  
	if(!::VerQueryValue(mVersionData, "\\VarFileInfo\\Translation", (void **)&pTransTable, &querySize))
	{
		delete []mVersionData;
		return strProgramVersion;
	}
	
    
	mLangCharset = MAKELONG(HIWORD(pTransTable[0]), LOWORD(pTransTable[0]));
    
	char strValue[256];
	LPVOID lpData = NULL;
    
	//get Version Infomation
	sprintf(strValue, "\\StringFileInfo\\%08lx\\FileVersion", mLangCharset);
	if(!::VerQueryValue(mVersionData, strValue, &lpData, &querySize))
	{
		delete []mVersionData;
		return strProgramVersion;
	}
	strProgramVersion = (char* )lpData;
	delete []mVersionData;
	return strProgramVersion;
}

CString CSs7MonitorDlg::GetDriverVersion() 
{
    LPBYTE mVersionData;
    CString strFilePath;
    //Allocate buffer and retrieve version information
    DWORD dwHandle;
    DWORD dwVersionInfoSzie;
    char szWindowsDirBuf[MAX_PATH];
    //Retrieve the language character-set
    UINT  querySize;
    DWORD* pTransTable;
    DWORD mLangCharset;
    HANDLE hFile;
    LPVOID lpMsgBuf;
    CString strMsgOutput;
	CString strDriverVersion;

	strDriverVersion.Empty();
	
	//Get Current Directory
	ZeroMemory(szWindowsDirBuf, MAX_PATH);
	GetCurrentDirectory(MAX_PATH, szWindowsDirBuf);
	strFilePath =szWindowsDirBuf;
	strFilePath += "\\SHP_A3.dll";
	hFile = ::CreateFile(strFilePath,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
	if (hFile == INVALID_HANDLE_VALUE)
	{
		//Get Windows Directory
		ZeroMemory(szWindowsDirBuf, MAX_PATH);
		GetWindowsDirectory(szWindowsDirBuf, MAX_PATH);	//SC-2366 2009/02/10
		strFilePath = szWindowsDirBuf;
		strFilePath += "\\SHP_A3.dll";
		hFile = ::CreateFile(strFilePath,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
		if (hFile == INVALID_HANDLE_VALUE)
		{
			::FormatMessage( 
				FORMAT_MESSAGE_ALLOCATE_BUFFER | 
				FORMAT_MESSAGE_FROM_SYSTEM | 
				FORMAT_MESSAGE_IGNORE_INSERTS,
				NULL,
				::GetLastError(),
				MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), // Default language
				(LPTSTR) &lpMsgBuf,
				0,
				NULL 
				);
			// Process any inserts in lpMsgBuf.
			// Display the string.
			strMsgOutput = "Filename: SHP_A3.dll ";
			strMsgOutput += (LPTSTR)lpMsgBuf;
			::MessageBox( NULL, strMsgOutput, "Error", MB_OK | MB_ICONINFORMATION );
			// Free the buffer.
			::LocalFree( lpMsgBuf );
			CloseHandle(hFile);
			return strDriverVersion;
		}
	}
	CloseHandle(hFile);
	dwVersionInfoSzie = GetFileVersionInfoSize(strFilePath.GetBuffer(0), &dwHandle);
	mVersionData = new BYTE[dwVersionInfoSzie];
	if(!::GetFileVersionInfo(strFilePath.GetBuffer(0), NULL, dwVersionInfoSzie, (void **)mVersionData))
	{
		delete []mVersionData;
		return strDriverVersion;
	}  
    
	//get the language setting first  
	if(!::VerQueryValue(mVersionData, "\\VarFileInfo\\Translation", (void **)&pTransTable, &querySize))
	{
		delete []mVersionData;
		return strDriverVersion;
	}
	
    
	mLangCharset = MAKELONG(HIWORD(pTransTable[0]), LOWORD(pTransTable[0]));
    
	char strValue[256];
	LPVOID lpData = NULL;
    
	//get Version Infomation
	sprintf(strValue, "\\StringFileInfo\\%08lx\\FileVersion", mLangCharset);
	if(!::VerQueryValue(mVersionData, strValue, &lpData, &querySize))
	{
		delete []mVersionData;
		return strDriverVersion;
	}
	strDriverVersion = (char* )lpData;
	delete []mVersionData;
	return strDriverVersion;
}

//++End++ added by xxj for DS-12150 2012.08.07
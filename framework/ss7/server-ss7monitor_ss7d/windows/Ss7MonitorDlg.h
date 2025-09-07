// Ss7MonitorDlg.h : header file
//

#if !defined(AFX_SS7MONITORDLG_H__96F66906_93C1_11D5_ABCD_0050BA227437__INCLUDED_)
#define AFX_SS7MONITORDLG_H__96F66906_93C1_11D5_ABCD_0050BA227437__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

/////////////////////////////////////////////////////////////////////////////
// CSs7MonitorDlg dialog

typedef struct tagLIST_PARA
{
    int ColumnWidth;
    char szText[80];
}LIST_PARA, *PLIST_PARA;

#define MAX_ITEM  4000
#define CXG_SELICON  WM_USER+100
#define CXG_CREATE  WM_USER+101

//+++START+++ added by yxh for 修改MSU写入文件方式, 2003.11.10
#pragma pack(1)
typedef union tagMSUINFO_HEAD
{

    struct
    {
unsigned __int64 wLen: 12;
unsigned __int64 ucRS: 2;
unsigned __int64 wHour: 7;
unsigned __int64 wMinute: 7;
unsigned __int64 wSecond: 7;
unsigned __int64 wMilliseconds: 13;
unsigned __int64 ucCic: 8;
    }head;

    UCHAR uc[7];
}MSUINFO_HEAD, *PMSUINFO_HEAD;
#pragma pack()
//+++ END +++ added by yxh for 修改MSU写入文件方式, 2003.11.10

//Pcap文件头结构体
struct  pcap_file_header
{
	DWORD	magic ;			//标识位
	WORD	version_major ;	//主版本号
	WORD	version_minor ;	//副版本号
	DWORD	thiszone ;		//区域时间
	DWORD	sigfigs ;		//精确时间戳
	DWORD	snaplen ;		//数据包长度
	DWORD	linktype ;		//链路层类型
};

//packet数据包头
struct tim                                  //时间戳
{											
DWORD       GMTtime;						//秒计时
DWORD       microTime;						//微秒计时
};
struct pcap_pkthdr
{
	  tim         ts;
      DWORD              caplen;			//数据包长度
      DWORD              len;				//数据包实际长度
};
struct pcap_pakect 
{
	pcap_pkthdr pcapPktHdr;
	BYTE*		pcapPktBody;
};


class CSs7MonitorDlg : public CDialog
{
// Construction
public:
    BOOL bSetSystemTray;
    void UpdateMonitorSysTrayIcon();
    void InitDpcLIst();
    UCHAR ucMaxClient;
    InitClientList();
    int nTxMsuListMaxItem;
    int nRcvMsuListMaxItem;
    int nListLogMaxItem;
	int nLogToPcap;
    void ModifySystemTrayIcon(HICON  hIcon);
    BOOL ClearSystemTray();
    BOOL SetSystemTray();
    void InitErrLogList();
    BOOL MakeRawMsuStr(WORD wLength, PUCHAR pMsuBuf, LPSTR lpStr);
    BOOL TranslateMsu(WORD wLength, PUCHAR pMsuBuf, LPSTR lpStr);
    //+++START+++ masked by yxh for 修改MSU写入文件方式, 2003.11.10
    /*
    //added by ouyang 2002.10.18
    BOOL WriteMsuToFile(LPSTR lpStr,int i);
    FILE *pFile[2];
    char Filename[2][20];
    int  FileIndex[2];
    */
    //+++ END +++ masked by yxh for 修改MSU写入文件方式, 2003.11.10

    //+++START+++ added by yxh for 修改MSU写入文件方式, 2003.11.10
    FILE  *pMsuInfoFile;
	FILE  *pMsuInfoPcapFile;
    FILE  *pRunInfoFile;
    DWORD dwCurBlockSize;
    DWORD dwSaveMsuInfoCnt;
    SYSTEMTIME OldSysTime;
    BOOL WriteMsuToFile(UCHAR* pucBuf, WORD wLen, PSYSTEMTIME pSystemTime);
    BOOL WriteRunInfoToFile(LPSTR lpStr);
    BOOL GetCurFileHandle(PSYSTEMTIME pSysTime, FILE* pFile, DWORD* pdwCurSize, PSYSTEMTIME pOldSysTime);
    //+++ END +++ added by yxh for 修改MSU写入文件方式, 2003.11.10


    UCHAR ucMaxSs7Link;
    MTP2_STATUS  OldMtp2Status[MAX_SS7LINK];
    int    nRcvMtp2StatusItem;

    //time_t PcmStatusStartTime[16];
    //WORD wReAllocationCnt[16];
    //UCHAR ucOldLinkStatus[16];   //added by yxh for 16E1, 2004.08.20
    time_t PcmStatusStartTime[MAX_SS7LINK];
    WORD wReAllocationCnt[MAX_SS7LINK];
    UCHAR ucOldLinkStatus[MAX_SS7LINK];

    int  nLnkItemNo[MAX_SS7LINK];  // appended by cxg for multi-DPC,2002.04.02
    int  nLnkSetItemNo[MAX_LINKSET];  // appended by cxg for multi-DPC,2002.04.02

    void InitMtp2StatusList();
    void InitTxMsuList();
    void InitRcvMsuList();
    void InitSs7PcmList();
	//++Start++ added by xxj for DS-12150 2012.08.07
	BOOL GetVersionAndDisplay(); 
	CString GetProgramVersion(); 
	CString GetDriverVersion(); 
	//++End++ added by xxj for DS-12150 2012.08.07
    char szStr[900];

    CSs7MonitorDlg(CWnd* pParent = NULL); // standard constructor

    void InitLab();
// Dialog Data
    //{{AFX_DATA(CSs7MonitorDlg)
    enum { IDD = IDD_SS7MONITOR_DIALOG };
    CListCtrl m_DpcList;
    CButton m_GwSwitch;
    CListCtrl m_Client;
    CListCtrl m_ListLog;
    CListCtrl m_Mtp2StatusList;
    CListCtrl m_TxMsuList;
    CListCtrl m_RcvMsuList;
    CListCtrl m_Ss7PcmList;
    BOOL m_AutoTranslate;
    BOOL m_ShowSNM;
    BOOL m_ShowSNT;
    BOOL m_EnDisplayL32Msu;
    BOOL m_EnDisplayL23Msu;
    BOOL m_WriteToFile;
    BOOL m_bShowDPCOPC;
    //}}AFX_DATA

    // ClassWizard generated virtual function overrides
    //{{AFX_VIRTUAL(CSs7MonitorDlg)
protected:
    virtual void DoDataExchange(CDataExchange* pDX); // DDX/DDV support
    virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);
    virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam);
    //}}AFX_VIRTUAL

// Implementation
protected:
    HICON m_hIcon;

    NOTIFYICONDATA Tray;
    HICON m_hIconMtp3;
    HICON m_hIconMtp3Error;
    HICON m_hIconMtp3Ok;

    // Generated message map functions
    //{{AFX_MSG(CSs7MonitorDlg)
    virtual BOOL OnInitDialog();
    afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
    afx_msg void OnPaint();
    afx_msg HCURSOR OnQueryDragIcon();
    afx_msg void OnDestroy();
    afx_msg void OnTimer(UINT nIDEvent);
    virtual void OnOK();
    afx_msg void OnCHECKAutoTranslate();
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnCHECKShowSNM();
    afx_msg void OnCHECKShowSNT();
    afx_msg void OnCHECKEnDisplayL32Msu();
    afx_msg void OnCHECKEnDisplayL23Msu();
    afx_msg void OnBUTTONGwSwitch();
    afx_msg void OnCHECKWriteToFile();
    afx_msg void OnCheckShowDpcopc();
    afx_msg LRESULT OnTaskBarCreated(WPARAM wParam, LPARAM lParam);
	afx_msg void OnRegistrationSystem();
	afx_msg void OnCancellationService();
	//}}AFX_MSG
    DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SS7MONITORDLG_H__96F66906_93C1_11D5_ABCD_0050BA227437__INCLUDED_)

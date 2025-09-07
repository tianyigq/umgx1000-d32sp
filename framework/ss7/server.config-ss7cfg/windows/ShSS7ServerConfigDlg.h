// ShSS7ServerConfigDlg.h : header file
//

#if !defined(AFX_SHSS7SERVERCONFIGDLG_H__FAE97822_00D3_4530_9709_EB267E593FF3__INCLUDED_)
#define AFX_SHSS7SERVERCONFIGDLG_H__FAE97822_00D3_4530_9709_EB267E593FF3__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define MAXSS7CLIENT 8
/*
#define MAXSS7PCM  16
//#define MAXLINKSET  8
//#define MAXDPC   8

#define MAXLINKSET  16    //modified by mengjin for 16DPC,2005.10.12
#define MAXDPC   16    //modified by mengjin for 16DPC,2005.10.12
*/
#define MAXSS7PCM  96
//#define MAXLINKSET  8
//#define MAXDPC   8

#define MAXLINKSET  48    //modified by mengjin for 16DPC,2005.10.12
#define MAXDPC   48    //modified by mengjin for 16DPC,2005.10.12

#define MAXCICPCM  128

#define MAXROUTER (MAXDPC*MAXCICPCM)

#define MAXIPLEN  20
#define MAXDPCLEN  20

typedef struct Ss7PcmLinkInfotag
{
    int Client;
    int nLocalPCM;
    int bUsed;
}SS7PCMLINKINFO;

typedef struct LinkSetInfotag
{
    int PcmLink[2];
    int PcmLinkCount;
    int bUsed;
    BOOL bDefaultOpc;
    char OPC[MAXDPCLEN];
}LINKSETINFO;

typedef struct TUPRoutertag
{
    int nDPC;
    int nCIC_PCM;
    int Client;
    int nLocalPCM;
}TUPROUTER;

typedef struct DPCInfotag
{
    char DPC[MAXDPCLEN];
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    char UP_DPC[MAXDPCLEN];
//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    int nLinkSet;
}DPCINFO;

typedef struct tagLIST_PARA
{
    int ColumnWidth;
    char szText[40];
}LIST_PARA, *PLIST_PARA;

/////////////////////////////////////////////////////////////////////////////
// CShSS7ServerConfigDlg dialog

class CShSS7ServerConfigDlg : public CDialog
{
// Construction
public:
    CShSS7ServerConfigDlg(CWnd* pParent = NULL); // standard constructor
    void initclient();
    void initDPC();
    void initSs7Link();
    void initLinkSet();
    void initCICPCM();
    void initsys();

    void initSystemConfig();

    void checkReadInfo();
    void UpdateCICList();
    void UpdateISUPCICList();
    void UpdateList();
    bool WriteSs7ServerConfig(char *wfilename);
    bool ReadSS7ServerConfig(char *Ss7ServerFileName);
    void UpdateComboData();
    int nMaxSs7Client, nMaxSs7Pcm, nMaxLinkSet, nMaxDPC, nMaxRouter;
    int nMaxIsupRouter;

    int DefaultRouter, Port, nloadcti, DefaultIsupRouter;
    char OPC[MAXDPCLEN];
    char ServerIP[MAXIPLEN], SecondServerIP[MAXIPLEN];

    char cClient[MAXSS7CLIENT][MAXIPLEN];

    DPCINFO DPCInfo[MAXDPC];
    TUPROUTER TUPRouter[MAXROUTER];
    LINKSETINFO LinkSetInfo[MAXLINKSET];
    SS7PCMLINKINFO Ss7PcmLinkInfo[MAXSS7PCM];
    TUPROUTER ISUPRouter[MAXROUTER];

    char Currentfilename[180];
    char cCurrentPath[160];

    void InitLab();

	int GetLocalPcmDPCIndex(int nLocalPcm);		//added by fw for SC-4543, 根据LocalPcm索引获取相应的DPC索引号, 2010.5.11

// Dialog Data
    //{{AFX_DATA(CShSS7ServerConfigDlg)
	enum { IDD = IDD_SHSS7SERVERCONFIG_DIALOG };
    CTabCtrl m_tabCIC;
    CComboBox m_cmbSPCode;
    CEdit m_TupCic;
    CButton m_LoadCTI;
    CButton m_CIC_Edit;
    CButton m_CIC_Del;
    CButton m_CIC_Add;
    CListCtrl m_List_CIC_PCM;
    CButton m_LinkSet_Edit;
    CButton m_LinkSet_Del;
    CButton m_LinkSet_Add;
    CListCtrl m_List_LinkSet;
    CIPAddressCtrl m_ClientIP;
    CButton m_Client_Edit;
    CButton m_Client_Del;
    CButton m_Client_Add;
    CButton m_DPC_Del;
    CButton m_DPC_Add;
    CButton m_DPC_Edit;
    CButton m_Ss7LinkEdit;
    CButton m_Ss7LinkDel;
    CButton m_Ss7LinkAdd;
    CListCtrl m_List_SS7Link;
    CListCtrl m_List_DPC;
    CListCtrl m_List_Client;
    BOOL m_loadcti;
    BOOL m_SendSNT;
    int  m_DefaultTup;
	BOOL	m_bAutoGetOpcDpc;
	//}}AFX_DATA

    // ClassWizard generated virtual function overrides
    //{{AFX_VIRTUAL(CShSS7ServerConfigDlg)
protected:
    virtual void DoDataExchange(CDataExchange* pDX); // DDX/DDV support
    virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);
    //}}AFX_VIRTUAL

// Implementation
protected:
    HICON m_hIcon;

    // Generated message map functions
    //{{AFX_MSG(CShSS7ServerConfigDlg)
    virtual BOOL OnInitDialog();
    afx_msg void OnPaint();
    afx_msg HCURSOR OnQueryDragIcon();
    afx_msg void OnBUTTONSs7LinkAdd();
    afx_msg void OnBUTTONSS7LinkEdit();
    afx_msg void OnBUTTONSS7LinkDel();
    afx_msg void OnBUTTONDPCAdd();
    afx_msg void OnChangeEDITClientNum();
    afx_msg void OnBUTTONClientEdit();
    afx_msg void OnBUTTONClientAdd();
    afx_msg void OnBUTTONDPCEdit();
    afx_msg void OnBUTTONDPCDel();
    afx_msg void OnBUTTONClientDel();
    afx_msg void OnBUTTONLinkSetAdd();
    afx_msg void OnBUTTONLinkSetDel();
    afx_msg void OnChangeEDITCICNum();
    afx_msg void OnBUTTONCICAdd();
    afx_msg void OnBUTTONCICEdit();
    afx_msg void OnBUTTONCICDel();
    afx_msg void OnBUTTONOpen();
    afx_msg void OnBUTTONSave();
    afx_msg void OnBUTTONSaveAs();
    afx_msg void OnBUTTONLinkSetEdit();
    afx_msg void OnCHECKLoadCTI();
    afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
    afx_msg void OnBUTTONExit();
    afx_msg void OnBUTTONDefault();
    afx_msg void OnChangeEDITCICDefault();
    afx_msg void OnDblclkLISTClient(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnDblclkLISTSS7Link(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnDblclkLISTLinkSet(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnDblclkListCicPcm(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnDblclkListDpc(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnKillfocusEDITCICDefault();
    afx_msg void OnSelchangeCicTab(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnCheckAutogetopcdpc();
	//}}AFX_MSG
    DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SHSS7SERVERCONFIGDLG_H__FAE97822_00D3_4530_9709_EB267E593FF3__INCLUDED_)

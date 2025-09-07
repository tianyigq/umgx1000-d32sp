#if !defined(AFX_DPC_H__444841A1_23B4_45EC_B0C9_81D8BD944B37__INCLUDED_)
#define AFX_DPC_H__444841A1_23B4_45EC_B0C9_81D8BD944B37__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// Dpc.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDpc dialog

class CDpc : public CDialog
{
// Construction
public:
    CDpc(CWnd* pParent = NULL);   // standard constructor

    void InitLab();
// Dialog Data
    //{{AFX_DATA(CDpc)
    enum { IDD = IDD_DIALOG_DPC };
    int  m_Dpc1;
    int  m_Dpc2;
    int  m_Dpc3;
    int  m_LinkSetNum;
    int  m_UpDpc1;
    int  m_UpDpc2;
    int  m_UpDpc3;
    int  m_nWorkMode;
    //}}AFX_DATA


// Overrides
    // ClassWizard generated virtual function overrides
    //{{AFX_VIRTUAL(CDpc)
protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
    //}}AFX_VIRTUAL

// Implementation
protected:
    CString m_szSTP, m_szSP;
    void ShowControls();

    // Generated message map functions
    //{{AFX_MSG(CDpc)
    virtual void OnOK();
    virtual BOOL OnInitDialog();
    afx_msg void OnRadioStaight();
    afx_msg void OnRadioSemi();
    //}}AFX_MSG
    DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DPC_H__444841A1_23B4_45EC_B0C9_81D8BD944B37__INCLUDED_)

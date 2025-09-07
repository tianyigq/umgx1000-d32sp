#if !defined(AFX_LINKSET_H__A5170D24_7D5D_4DB7_9087_F69D5A0D3767__INCLUDED_)
#define AFX_LINKSET_H__A5170D24_7D5D_4DB7_9087_F69D5A0D3767__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// LinkSet.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CLinkSet dialog

class CLinkSet : public CDialog
{
// Construction
public:
    CLinkSet(CWnd* pParent = NULL);   // standard constructor

    void InitLab();
// Dialog Data
    //{{AFX_DATA(CLinkSet)
    enum { IDD = IDD_DIALOG_LinkSet };
    CEdit m_COpc3;
    CEdit m_COpc2;
    CEdit m_COpc1;
    CEdit m_CLink;
    BOOL m_DoubleLink;
    int  m_Link1;
    int  m_Link2;
    int  m_Opc1;
    int  m_Opc2;
    int  m_Opc3;
    BOOL m_DefaultOpc;
    //}}AFX_DATA


// Overrides
    // ClassWizard generated virtual function overrides
    //{{AFX_VIRTUAL(CLinkSet)
protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
    //}}AFX_VIRTUAL

// Implementation
protected:

    // Generated message map functions
    //{{AFX_MSG(CLinkSet)
    afx_msg void OnCHECKDoubleLink();
    virtual void OnOK();
    virtual BOOL OnInitDialog();
    afx_msg void OnCHECKDefaultOpc();
    //}}AFX_MSG
    DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_LINKSET_H__A5170D24_7D5D_4DB7_9087_F69D5A0D3767__INCLUDED_)

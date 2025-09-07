#if !defined(AFX_LINK_H__16D22E70_407A_46A0_92F9_DC87CE6903EC__INCLUDED_)
#define AFX_LINK_H__16D22E70_407A_46A0_92F9_DC87CE6903EC__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// Link.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CLink dialog

class CLink : public CDialog
{
// Construction
public:
    CLink(CWnd* pParent = NULL);   // standard constructor

    void InitLab();
// Dialog Data
    //{{AFX_DATA(CLink)
    enum { IDD = IDD_DIALOG_LINK };
    int  m_IpNum;
    int  m_PcmNum;
    //}}AFX_DATA


// Overrides
    // ClassWizard generated virtual function overrides
    //{{AFX_VIRTUAL(CLink)
protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
    //}}AFX_VIRTUAL

// Implementation
protected:

    // Generated message map functions
    //{{AFX_MSG(CLink)
    virtual void OnOK();
    virtual BOOL OnInitDialog();
    //}}AFX_MSG
    DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_LINK_H__16D22E70_407A_46A0_92F9_DC87CE6903EC__INCLUDED_)

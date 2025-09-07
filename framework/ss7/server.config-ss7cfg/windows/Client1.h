#if !defined(AFX_CLIENT1_H__641FFC93_9FD1_4FA9_ACB8_601F64558F21__INCLUDED_)
#define AFX_CLIENT1_H__641FFC93_9FD1_4FA9_ACB8_601F64558F21__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// Client1.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CClient dialog

class CClient : public CDialog
{
// Construction
public:
    CClient(CWnd* pParent = NULL);   // standard constructor
    void GetIp(char *str);
    void SetIp(char *str);
    char IPStr[20];

    void InitLab();
// Dialog Data
    //{{AFX_DATA(CClient)
    enum { IDD = IDD_DIALOG_Client };
    //}}AFX_DATA


// Overrides
    // ClassWizard generated virtual function overrides
    //{{AFX_VIRTUAL(CClient)
protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
    //}}AFX_VIRTUAL

// Implementation
protected:

    // Generated message map functions
    //{{AFX_MSG(CClient)
    virtual void OnOK();
    virtual BOOL OnInitDialog();
    //}}AFX_MSG
    DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_CLIENT1_H__641FFC93_9FD1_4FA9_ACB8_601F64558F21__INCLUDED_)

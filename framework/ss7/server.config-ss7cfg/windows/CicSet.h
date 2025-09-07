#if !defined(AFX_CICSET_H__C4BE8E50_5FF6_4CE9_B06A_37ADCD2A5D06__INCLUDED_)
#define AFX_CICSET_H__C4BE8E50_5FF6_4CE9_B06A_37ADCD2A5D06__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// CicSet.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CCicSet dialog

class CCicSet : public CDialog
{
// Construction
public:
    CCicSet(CWnd* pParent = NULL);   // standard constructor

    void InitLab();
// Dialog Data
    //{{AFX_DATA(CCicSet)
    enum { IDD = IDD_DIALOG_CIC };
    int  m_CicPcm;
    int  m_Dpc;
    int  m_Ip;
    int  m_LocalPcm;
    int  m_Cic1;
    int  m_Cic2;
    int  m_PcmNum;
    //}}AFX_DATA


// Overrides
    // ClassWizard generated virtual function overrides
    //{{AFX_VIRTUAL(CCicSet)
protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
    //}}AFX_VIRTUAL

// Implementation
protected:

    // Generated message map functions
    //{{AFX_MSG(CCicSet)
    virtual void OnOK();
    afx_msg void OnChangeEditCicpcm();
    virtual BOOL OnInitDialog();
    //}}AFX_MSG
    DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_CICSET_H__C4BE8E50_5FF6_4CE9_B06A_37ADCD2A5D06__INCLUDED_)

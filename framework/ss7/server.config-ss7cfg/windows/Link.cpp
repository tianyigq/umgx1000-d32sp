// Link.cpp : implementation file
//

#include "stdafx.h"
#include "ShSS7ServerConfig.h"
#include "Link.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CLink dialog


CLink::CLink(CWnd* pParent /*=NULL*/)
        : CDialog(CLink::IDD, pParent)
{
    //{{AFX_DATA_INIT(CLink)
    m_IpNum = 0;
    m_PcmNum = 0;
    //}}AFX_DATA_INIT
}


void CLink::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CLink)
    DDX_Text(pDX, IDC_EDIT_IP_NUM, m_IpNum);
	DDV_MinMaxInt(pDX, m_IpNum, 0, 10000);
    DDX_Text(pDX, IDC_EDIT_PCM_NUM, m_PcmNum);
	DDV_MinMaxInt(pDX, m_PcmNum, 0, 10000);
    //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CLink, CDialog)
    //{{AFX_MSG_MAP(CLink)
    //}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CLink message handlers

void CLink::OnOK()
{
    UpdateData(TRUE);
    CDialog::OnOK();
}

void CLink::InitLab()
{
    SetWindowText(DLGLINKLab1);

    SetEngWinLab(this, IDC_STATIC_LINK2, DLGLINKLab2);
    SetEngWinLab(this, IDC_STATIC_LINK3, DLGLINKLab3);
    SetEngWinLab(this, IDC_STATIC_LINK4, DLGLINKLab4);
    SetEngWinLab(this, IDC_STATIC_LINK5, DLGLINKLab5);
    SetEngWinLab(this, IDC_STATIC_LINK6, DLGLINKLab6);
    SetEngWinLab(this, IDOK            , DLGLINKLab7);
    SetEngWinLab(this, IDCANCEL        , DLGLINKLab8);
}

BOOL CLink::OnInitDialog()
{
    CDialog::OnInitDialog();

    // TODO: Add extra initialization here

    if (g_dwLanguageConversion != g_dwCHINESE_SIMPLIFIED)
    {
        InitLab();
    }

    return TRUE;  // return TRUE unless you set the focus to a control

    // EXCEPTION: OCX Property Pages should return FALSE
}

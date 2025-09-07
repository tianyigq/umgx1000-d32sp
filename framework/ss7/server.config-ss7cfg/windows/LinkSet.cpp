// LinkSet.cpp : implementation file
//

#include "stdafx.h"
#include "ShSS7ServerConfig.h"
#include "LinkSet.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CLinkSet dialog


CLinkSet::CLinkSet(CWnd* pParent /*=NULL*/)
        : CDialog(CLinkSet::IDD, pParent)
{
    //{{AFX_DATA_INIT(CLinkSet)
    m_DoubleLink = FALSE;
    m_Link1 = 0;
    m_Link2 = 0;
    m_Opc1 = 0;
    m_Opc2 = 0;
    m_Opc3 = 0;
    m_DefaultOpc = FALSE;
    //}}AFX_DATA_INIT
}


void CLinkSet::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CLinkSet)
    DDX_Control(pDX, IDC_EDIT_OPC3, m_COpc3);
    DDX_Control(pDX, IDC_EDIT_OPC2, m_COpc2);
    DDX_Control(pDX, IDC_EDIT_OPC1, m_COpc1);
    DDX_Control(pDX, IDC_EDIT_Link2, m_CLink);
    DDX_Check(pDX, IDC_CHECK_DoubleLink, m_DoubleLink);
    DDX_Text(pDX, IDC_EDIT_Link1, m_Link1);
	DDV_MinMaxInt(pDX, m_Link1, 0, 10000);
    DDX_Text(pDX, IDC_EDIT_Link2, m_Link2);
	DDV_MinMaxInt(pDX, m_Link2, 0, 10000);
    DDX_Text(pDX, IDC_EDIT_OPC1, m_Opc1);
	DDV_MinMaxInt(pDX, m_Opc1, 0, 10000);
    DDX_Text(pDX, IDC_EDIT_OPC2, m_Opc2);
	DDV_MinMaxInt(pDX, m_Opc2, 0, 10000);
    DDX_Text(pDX, IDC_EDIT_OPC3, m_Opc3);
	DDV_MinMaxInt(pDX, m_Opc3, 0, 10000);
    DDX_Check(pDX, IDC_CHECK_DefaultOpc, m_DefaultOpc);
    //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CLinkSet, CDialog)
    //{{AFX_MSG_MAP(CLinkSet)
    ON_BN_CLICKED(IDC_CHECK_DoubleLink, OnCHECKDoubleLink)
    ON_BN_CLICKED(IDC_CHECK_DefaultOpc, OnCHECKDefaultOpc)
    //}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CLinkSet message handlers

void CLinkSet::OnCHECKDoubleLink()
{
    UpdateData(TRUE);

    if (m_DoubleLink)
        m_CLink.EnableWindow(TRUE);
    else
        m_CLink.EnableWindow(FALSE);

}

void CLinkSet::OnOK()
{
    UpdateData(TRUE);

    CDialog::OnOK();
}

void CLinkSet::InitLab()
{
    SetWindowText(LinkSetLab1);

    SetEngWinLab(this, IDC_STATIC_LSET2    , LinkSetLab2);
    SetEngWinLab(this, IDC_STATIC_LSET3    , LinkSetLab3);
    SetEngWinLab(this, IDC_STATIC_LSET4    , LinkSetLab4);
    SetEngWinLab(this, IDC_STATIC_LSET5    , LinkSetLab5);
    SetEngWinLab(this, IDC_STATIC_LSET6    , LinkSetLab6);
    SetEngWinLab(this, IDC_CHECK_DoubleLink, LinkSetLab7);
    SetEngWinLab(this, IDC_STATIC_LSET8    , LinkSetLab8);
    SetEngWinLab(this, IDC_CHECK_DefaultOpc, LinkSetLab9);
    SetEngWinLab(this, IDOK                , LinkSetLab10);
    SetEngWinLab(this, IDCANCEL            , LinkSetLab11);
}

BOOL CLinkSet::OnInitDialog()
{
    CDialog::OnInitDialog();

    if (g_dwLanguageConversion != g_dwCHINESE_SIMPLIFIED)
    {
        InitLab();
    }

    if (m_DoubleLink)
    {
        m_CLink.EnableWindow(TRUE);
    }

    if (m_DefaultOpc)
    {
        m_COpc1.EnableWindow(FALSE);
        m_COpc2.EnableWindow(FALSE);
        m_COpc3.EnableWindow(FALSE);
    }
    else
    {
        m_COpc1.EnableWindow(TRUE);
        m_COpc2.EnableWindow(TRUE);
        m_COpc3.EnableWindow(TRUE);
    }

    // TODO: Add extra initialization here

    return TRUE;  // return TRUE unless you set the focus to a control

    // EXCEPTION: OCX Property Pages should return FALSE
}

void CLinkSet::OnCHECKDefaultOpc()
{
    UpdateData(TRUE);

    if (m_DefaultOpc)
    {
        m_COpc1.EnableWindow(FALSE);
        m_COpc2.EnableWindow(FALSE);
        m_COpc3.EnableWindow(FALSE);
    }
    else
    {
        m_COpc1.EnableWindow(TRUE);
        m_COpc2.EnableWindow(TRUE);
        m_COpc3.EnableWindow(TRUE);
    }
}

// Dpc.cpp : implementation file
//

#include "stdafx.h"
#include "ShSS7ServerConfig.h"
#include "Dpc.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CDpc dialog


CDpc::CDpc(CWnd* pParent /*=NULL*/)
        : CDialog(CDpc::IDD, pParent)
{
    //{{AFX_DATA_INIT(CDpc)
    m_Dpc1 = 0;
    m_Dpc2 = 0;
    m_Dpc3 = 0;
    m_LinkSetNum = 0;
    m_UpDpc1 = 0;
    m_UpDpc2 = 0;
    m_UpDpc3 = 0;
    m_nWorkMode = 0;
    //}}AFX_DATA_INIT
}


void CDpc::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CDpc)
    DDX_Text(pDX, IDC_EDIT_DPC1, m_Dpc1);
	DDV_MinMaxInt(pDX, m_Dpc1, 0, 10000);
    DDX_Text(pDX, IDC_EDIT_DPC2, m_Dpc2);
	DDV_MinMaxInt(pDX, m_Dpc2, 0, 10000);
    DDX_Text(pDX, IDC_EDIT_DPC3, m_Dpc3);
	DDV_MinMaxInt(pDX, m_Dpc3, 0, 10000);
    DDX_Text(pDX, IDC_EDIT_LinkSet, m_LinkSetNum);
	DDV_MinMaxInt(pDX, m_LinkSetNum, 0, 10000);
    DDX_Text(pDX, IDC_EDIT_UPDPC1, m_UpDpc1);
	DDV_MinMaxInt(pDX, m_UpDpc1, 0, 10000);
    DDX_Text(pDX, IDC_EDIT_UPDPC2, m_UpDpc2);
	DDV_MinMaxInt(pDX, m_UpDpc2, 0, 10000);
    DDX_Text(pDX, IDC_EDIT_UPDPC3, m_UpDpc3);
	DDV_MinMaxInt(pDX, m_UpDpc3, 0, 10000);
    DDX_Radio(pDX, IDC_RADIO_STAIGHT, m_nWorkMode);
    //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CDpc, CDialog)
    //{{AFX_MSG_MAP(CDpc)
    ON_BN_CLICKED(IDC_RADIO_STAIGHT, OnRadioStaight)
    ON_BN_CLICKED(IDC_RADIO_SEMI, OnRadioSemi)
    //}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDpc message handlers

void CDpc::OnOK()
{
    // TODO: Add extra validation here
    UpdateData(TRUE);
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17

    if ((m_nWorkMode == 1) && (m_Dpc1 == m_UpDpc1) && (m_Dpc2 == m_UpDpc2) && (m_Dpc3 == m_UpDpc3))
    {
        if (AfxMessageBox(IDS_WARNING_SAMEDPC, MB_OKCANCEL) == IDCANCEL)
            return;
    }

//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    CDialog::OnOK();
}

void CDpc::InitLab()
{
    SetWindowText(DLGDPCLab1);

    SetEngWinLab(this, IDC_STATIC_DDPC2, DLGDPCLab2);
    SetEngWinLab(this, IDC_STATIC_DDPC3, DLGDPCLab3);
    SetEngWinLab(this, IDC_STATIC_DDPC4, DLGDPCLab4);
    SetEngWinLab(this, IDOK            , DLGDPCLab5);
    SetEngWinLab(this, IDCANCEL        , DLGDPCLab6);

//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    SetEngWinLab(this, IDC_STATIC_DDPC5,  DLGDPCLab7);
    SetEngWinLab(this, IDC_RADIO_STAIGHT, DLGDPCLab8);
    SetEngWinLab(this, IDC_RADIO_SEMI,  DLGDPCLab9);
//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17

}

BOOL CDpc::OnInitDialog()
{
    CDialog::OnInitDialog();

    // TODO: Add extra initialization here

    if (g_dwLanguageConversion != g_dwCHINESE_SIMPLIFIED)
    {
        InitLab();
    }

//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    m_szSP.LoadString(IDS_ONLY_SP_CODE);

    m_szSTP.LoadString(IDS_STP_CODE);

    ShowControls();

//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17

    return TRUE;  // return TRUE unless you set the focus to a control

    // EXCEPTION: OCX Property Pages should return FALSE
}

//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
void CDpc::OnRadioStaight()
{
    UpdateData(TRUE);
    ShowControls();
}


void CDpc::OnRadioSemi()
{
    UpdateData(TRUE);
    ShowControls();
}

void CDpc::ShowControls()
{
    if (m_nWorkMode)
    {
        GetDlgItem(IDC_EDIT_UPDPC1)->ShowWindow(SW_SHOW);
        GetDlgItem(IDC_EDIT_UPDPC2)->ShowWindow(SW_SHOW);
        GetDlgItem(IDC_EDIT_UPDPC3)->ShowWindow(SW_SHOW);
        GetDlgItem(IDC_STATIC_DDPC5)->ShowWindow(SW_SHOW);
        GetDlgItem(IDC_STATIC_DDPC3)->SetWindowText(m_szSTP);
    }
    else
    {
        GetDlgItem(IDC_EDIT_UPDPC1)->ShowWindow(SW_HIDE);
        GetDlgItem(IDC_EDIT_UPDPC2)->ShowWindow(SW_HIDE);
        GetDlgItem(IDC_EDIT_UPDPC3)->ShowWindow(SW_HIDE);
        GetDlgItem(IDC_STATIC_DDPC5)->ShowWindow(SW_HIDE);
        GetDlgItem(IDC_STATIC_DDPC3)->SetWindowText(m_szSP);
    }
}

//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17

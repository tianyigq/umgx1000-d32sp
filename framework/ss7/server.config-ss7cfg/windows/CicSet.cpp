// CicSet.cpp : implementation file
//

#include "stdafx.h"
#include "ShSS7ServerConfig.h"
#include "CicSet.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CCicSet dialog


CCicSet::CCicSet(CWnd* pParent /*=NULL*/)
        : CDialog(CCicSet::IDD, pParent)
{
    //{{AFX_DATA_INIT(CCicSet)
    m_CicPcm = 0;
    m_Dpc = 0;
    m_Ip = 0;
    m_LocalPcm = 0;
    m_Cic1 = 0;
    m_Cic2 = 31;
    m_PcmNum = 1;
    //}}AFX_DATA_INIT
}


void CCicSet::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CCicSet)
    DDX_Text(pDX, IDC_EDIT_CICPCM, m_CicPcm);
	DDV_MinMaxInt(pDX, m_CicPcm, 0, 10000);
    DDX_Text(pDX, IDC_EDIT_DPC, m_Dpc);
	DDV_MinMaxInt(pDX, m_Dpc, 0, 10000);
    DDX_Text(pDX, IDC_EDIT_IP, m_Ip);
	DDV_MinMaxInt(pDX, m_Ip, 0, 10000);
    DDX_Text(pDX, IDC_EDIT_LOCALPCM, m_LocalPcm);
	DDV_MinMaxInt(pDX, m_LocalPcm, 0, 10000);
    DDX_Text(pDX, IDC_EDIT_CIC1, m_Cic1);
    DDX_Text(pDX, IDC_EDIT_CIC2, m_Cic2);
    DDX_Text(pDX, IDC_EDIT_PCM_Number, m_PcmNum);
	DDV_MinMaxInt(pDX, m_PcmNum, 0, 10000);
    //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CCicSet, CDialog)
    //{{AFX_MSG_MAP(CCicSet)
    ON_EN_CHANGE(IDC_EDIT_CICPCM, OnChangeEditCicpcm)
    //}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CCicSet message handlers

void CCicSet::OnOK()
{
    // TODO: Add extra validation here
    UpdateData(TRUE);

    CDialog::OnOK();
}

void CCicSet::OnChangeEditCicpcm()
{
    UpdateData(TRUE);
    SetDlgItemInt(IDC_EDIT_CIC1, m_CicPcm*32, FALSE);
    SetDlgItemInt(IDC_EDIT_CIC2, m_CicPcm*32 + 31, FALSE);

}

void CCicSet::InitLab()
{
    SetWindowText(DLGCICLab1);

    SetEngWinLab(this, IDC_STATIC_DCIC2, DLGCICLab2);
    SetEngWinLab(this, IDC_STATIC_DCIC3, DLGCICLab3);
    SetEngWinLab(this, IDC_STATIC_DCIC4, DLGCICLab4);
//    SetEngWinLab(this, IDC_STATIC_DCIC5, DLGCICLab5);
    SetEngWinLab(this, IDC_STATIC_DCIC6, DLGCICLab6);
    SetEngWinLab(this, IDC_STATIC_DCIC7, DLGCICLab7);
    SetEngWinLab(this, IDC_STATIC_DCIC8, DLGCICLab8);
    SetEngWinLab(this, IDOK            , DLGCICLab9);
    SetEngWinLab(this, IDCANCEL        , DLGCICLab10);

//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    SetEngWinLab(this, IDC_STATIC_DCIC9 , DLGCICLab11);
    SetEngWinLab(this, IDC_STATIC_DCIC10, DLGCICLab12);
//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
}

BOOL CCicSet::OnInitDialog()
{
    CDialog::OnInitDialog();

    if (g_dwLanguageConversion != g_dwCHINESE_SIMPLIFIED)
    {
        InitLab();
    }

    // TODO: Add extra initialization here
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    if (m_PcmNum < 1)
    {
        GetDlgItem(IDC_EDIT_PCM_Number)->EnableWindow(FALSE);
    }

//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    return TRUE;  // return TRUE unless you set the focus to a control

    // EXCEPTION: OCX Property Pages should return FALSE
}

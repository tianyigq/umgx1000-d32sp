// Client1.cpp : implementation file
//

#include "stdafx.h"
#include "ShSS7ServerConfig.h"
#include "Client1.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CClient dialog


CClient::CClient(CWnd* pParent /*=NULL*/)
        : CDialog(CClient::IDD, pParent)
{
    //{{AFX_DATA_INIT(CClient)
    //}}AFX_DATA_INIT
}


void CClient::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CClient)
    //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CClient, CDialog)
    //{{AFX_MSG_MAP(CClient)
    //}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CClient message handlers

void CClient::OnOK()
{
    // TODO: Add extra validation here

    GetDlgItemText(IDC_IPADDRESS_IP, IPStr, 19);
    CDialog::OnOK();
}

void CClient::GetIp(char *str)
{
    wsprintf(str, IPStr);
}

void CClient::SetIp(char *str)
{
    wsprintf(IPStr, str);
}

void CClient::InitLab()
{
    SetWindowText(ClientLab1);

    SetEngWinLab(this, IDC_STATIC_CLIE2, ClientLab2);
    SetEngWinLab(this, IDOK            , ClientLab3);
    SetEngWinLab(this, IDCANCEL        , ClientLab4);
}

BOOL CClient::OnInitDialog()
{
    CDialog::OnInitDialog();

    if (g_dwLanguageConversion != g_dwCHINESE_SIMPLIFIED)
    {
        InitLab();
    }

    SetDlgItemText(IDC_IPADDRESS_IP, IPStr);

    return TRUE;  // return TRUE unless you set the focus to a control
    // EXCEPTION: OCX Property Pages should return FALSE
}

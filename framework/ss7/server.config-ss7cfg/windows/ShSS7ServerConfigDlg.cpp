// ShSS7ServerConfigDlg.cpp : implementation file
//

#include "stdafx.h"
#include "ShSS7ServerConfig.h"
#include "ShSS7ServerConfigDlg.h"
#include "client1.h"
#include "link.h"
#include "linkset.h"
#include "dpc.h"
#include "cicset.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CShSS7ServerConfigDlg dialog

CShSS7ServerConfigDlg::CShSS7ServerConfigDlg(CWnd* pParent /*=NULL*/)
        : CDialog(CShSS7ServerConfigDlg::IDD, pParent)
{
    //{{AFX_DATA_INIT(CShSS7ServerConfigDlg)
    m_loadcti = FALSE;
    m_SendSNT = FALSE;
    m_DefaultTup = 0;
	m_bAutoGetOpcDpc = FALSE;
	//}}AFX_DATA_INIT
    // Note that LoadIcon does not require a subsequent DestroyIcon in Win32
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CShSS7ServerConfigDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CShSS7ServerConfigDlg)
    DDX_Control(pDX, IDC_CIC_TAB, m_tabCIC);
    DDX_Control(pDX, IDC_COMBO_SP_Code, m_cmbSPCode);
    DDX_Control(pDX, IDC_EDIT_CIC_Default, m_TupCic);
    DDX_Control(pDX, IDC_CHECK_LoadCTI, m_LoadCTI);
    DDX_Control(pDX, IDC_BUTTON_CIC_Edit, m_CIC_Edit);
    DDX_Control(pDX, IDC_BUTTON_CIC_Del, m_CIC_Del);
    DDX_Control(pDX, IDC_BUTTON_CIC_Add, m_CIC_Add);
    DDX_Control(pDX, IDC_LIST_CIC_PCM, m_List_CIC_PCM);
    DDX_Control(pDX, IDC_BUTTON_LinkSet_Edit, m_LinkSet_Edit);
    DDX_Control(pDX, IDC_BUTTON_LinkSet_Del, m_LinkSet_Del);
    DDX_Control(pDX, IDC_BUTTON_LinkSet_Add, m_LinkSet_Add);
    DDX_Control(pDX, IDC_LIST_LinkSet, m_List_LinkSet);
    DDX_Control(pDX, IDC_BUTTON_Client_Edit, m_Client_Edit);
    DDX_Control(pDX, IDC_BUTTON_Client_Del, m_Client_Del);
    DDX_Control(pDX, IDC_BUTTON_Client_Add, m_Client_Add);
    DDX_Control(pDX, IDC_BUTTON_DPCDel, m_DPC_Del);
    DDX_Control(pDX, IDC_BUTTON_DPCAdd, m_DPC_Add);
    DDX_Control(pDX, IDC_BUTTON_DPCEdit, m_DPC_Edit);
    DDX_Control(pDX, IDC_BUTTON_SS7LinkEdit, m_Ss7LinkEdit);
    DDX_Control(pDX, IDC_BUTTON_SS7LinkDel, m_Ss7LinkDel);
    DDX_Control(pDX, IDC_BUTTON_Ss7LinkAdd, m_Ss7LinkAdd);
    DDX_Control(pDX, IDC_LIST_SS7Link, m_List_SS7Link);
    DDX_Control(pDX, IDC_LIST_DPC, m_List_DPC);
    DDX_Control(pDX, IDC_LIST_Client, m_List_Client);
    DDX_Check(pDX, IDC_CHECK_LoadCTI, m_loadcti);
    DDX_Check(pDX, IDC_CHECK_SendSNT, m_SendSNT);
    DDX_Text(pDX, IDC_EDIT_CIC_Default, m_DefaultTup);
    DDV_MinMaxInt(pDX, m_DefaultTup, -1, 100);
	DDX_Check(pDX, IDC_CHECK_AUTOGETOPCDPC, m_bAutoGetOpcDpc);
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CShSS7ServerConfigDlg, CDialog)
    //{{AFX_MSG_MAP(CShSS7ServerConfigDlg)
    ON_WM_PAINT()
    ON_WM_QUERYDRAGICON()
    ON_BN_CLICKED(IDC_BUTTON_Ss7LinkAdd, OnBUTTONSs7LinkAdd)
    ON_BN_CLICKED(IDC_BUTTON_SS7LinkEdit, OnBUTTONSS7LinkEdit)
    ON_BN_CLICKED(IDC_BUTTON_SS7LinkDel, OnBUTTONSS7LinkDel)
    ON_BN_CLICKED(IDC_BUTTON_DPCAdd, OnBUTTONDPCAdd)
    ON_BN_CLICKED(IDC_BUTTON_Client_Edit, OnBUTTONClientEdit)
    ON_BN_CLICKED(IDC_BUTTON_Client_Add, OnBUTTONClientAdd)
    ON_BN_CLICKED(IDC_BUTTON_DPCEdit, OnBUTTONDPCEdit)
    ON_BN_CLICKED(IDC_BUTTON_DPCDel, OnBUTTONDPCDel)
    ON_BN_CLICKED(IDC_BUTTON_Client_Del, OnBUTTONClientDel)
    ON_BN_CLICKED(IDC_BUTTON_LinkSet_Add, OnBUTTONLinkSetAdd)
    ON_BN_CLICKED(IDC_BUTTON_LinkSet_Del, OnBUTTONLinkSetDel)
    ON_BN_CLICKED(IDC_BUTTON_CIC_Add, OnBUTTONCICAdd)
    ON_BN_CLICKED(IDC_BUTTON_CIC_Edit, OnBUTTONCICEdit)
    ON_BN_CLICKED(IDC_BUTTON_CIC_Del, OnBUTTONCICDel)
    ON_BN_CLICKED(IDC_BUTTON_Open, OnBUTTONOpen)
    ON_BN_CLICKED(IDC_BUTTON_Save, OnBUTTONSave)
    ON_BN_CLICKED(IDC_BUTTON_SaveAs, OnBUTTONSaveAs)
    ON_BN_CLICKED(IDC_BUTTON_LinkSet_Edit, OnBUTTONLinkSetEdit)
    ON_BN_CLICKED(IDC_CHECK_LoadCTI, OnCHECKLoadCTI)
    ON_WM_SYSCOMMAND()
    ON_BN_CLICKED(IDC_BUTTON_Exit, OnBUTTONExit)
    ON_BN_CLICKED(IDC_BUTTON_Default, OnBUTTONDefault)
    ON_EN_CHANGE(IDC_EDIT_CIC_Default, OnChangeEDITCICDefault)
    ON_NOTIFY(NM_DBLCLK, IDC_LIST_Client, OnDblclkLISTClient)
    ON_NOTIFY(NM_DBLCLK, IDC_LIST_SS7Link, OnDblclkLISTSS7Link)
    ON_NOTIFY(NM_DBLCLK, IDC_LIST_LinkSet, OnDblclkLISTLinkSet)
    ON_NOTIFY(NM_DBLCLK, IDC_LIST_CIC_PCM, OnDblclkListCicPcm)
    ON_NOTIFY(NM_DBLCLK, IDC_LIST_DPC, OnDblclkListDpc)
    ON_EN_KILLFOCUS(IDC_EDIT_CIC_Default, OnKillfocusEDITCICDefault)
    ON_NOTIFY(TCN_SELCHANGE, IDC_CIC_TAB, OnSelchangeCicTab)
	ON_BN_CLICKED(IDC_CHECK_AUTOGETOPCDPC, OnCheckAutogetopcdpc)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CShSS7ServerConfigDlg message handlers

void CShSS7ServerConfigDlg::InitLab()
{
    SetEngWinLab(this, IDC_STATIC_SS7C1       , SS7SERVERCONFIGLab1);
    SetEngWinLab(this, IDC_STATIC_SS7C2       , SS7SERVERCONFIGLab2);
    SetEngWinLab(this, IDC_STATIC_SS7C3       , SS7SERVERCONFIGLab3);
    SetEngWinLab(this, IDC_BUTTON_Client_Add  , SS7SERVERCONFIGLab4);
    SetEngWinLab(this, IDC_BUTTON_Client_Edit , SS7SERVERCONFIGLab5);
    SetEngWinLab(this, IDC_BUTTON_Client_Del  , SS7SERVERCONFIGLab6);
    SetEngWinLab(this, IDC_STATIC_SS7C7       , SS7SERVERCONFIGLab7);
    SetEngWinLab(this, IDC_BUTTON_Ss7LinkAdd  , SS7SERVERCONFIGLab8);
    SetEngWinLab(this, IDC_BUTTON_SS7LinkEdit , SS7SERVERCONFIGLab9);
    SetEngWinLab(this, IDC_BUTTON_SS7LinkDel  , SS7SERVERCONFIGLab10);
    SetEngWinLab(this, IDC_STATIC_SS7C11      , SS7SERVERCONFIGLab11);
    SetEngWinLab(this, IDC_BUTTON_LinkSet_Add , SS7SERVERCONFIGLab12);
    SetEngWinLab(this, IDC_BUTTON_LinkSet_Edit, SS7SERVERCONFIGLab13);
    SetEngWinLab(this, IDC_BUTTON_LinkSet_Del , SS7SERVERCONFIGLab14);
    SetEngWinLab(this, IDC_STATIC_SS7C15      , SS7SERVERCONFIGLab15);
    SetEngWinLab(this, IDC_BUTTON_DPCAdd      , SS7SERVERCONFIGLab16);
    SetEngWinLab(this, IDC_BUTTON_DPCEdit     , SS7SERVERCONFIGLab17);
    SetEngWinLab(this, IDC_BUTTON_DPCDel      , SS7SERVERCONFIGLab18);
// SetEngWinLab(this,IDC_STATIC_SS7C19      ,SS7SERVERCONFIGLab19);
    SetEngWinLab(this, IDC_BUTTON_CIC_Add     , SS7SERVERCONFIGLab20);
    SetEngWinLab(this, IDC_BUTTON_CIC_Edit    , SS7SERVERCONFIGLab21);
    SetEngWinLab(this, IDC_BUTTON_CIC_Del     , SS7SERVERCONFIGLab22);
    SetEngWinLab(this, IDC_STATIC_SS7C23      , SS7SERVERCONFIGLab23);
// SetEngWinLab(this,IDC_STATIC_SS7C24      ,SS7SERVERCONFIGLab24);
// SetEngWinLab(this,IDC_BUTTON_ISUP_Add    ,SS7SERVERCONFIGLab25);
// SetEngWinLab(this,IDC_BUTTON_ISUP__Edit  ,SS7SERVERCONFIGLab26);
// SetEngWinLab(this,IDC_BUTTON_ISUP_Del    ,SS7SERVERCONFIGLab27);
// SetEngWinLab(this,IDC_STATIC_SS7C28      ,SS7SERVERCONFIGLab28);
    SetEngWinLab(this, IDC_STATIC_SS7C29      , SS7SERVERCONFIGLab29);
    SetEngWinLab(this, IDC_STATIC_SS7C30      , SS7SERVERCONFIGLab30);
    SetEngWinLab(this, IDC_STATIC_SS7C31      , SS7SERVERCONFIGLab31);
    SetEngWinLab(this, IDC_CHECK_LoadCTI      , SS7SERVERCONFIGLab32);
    SetEngWinLab(this, IDC_CHECK_SendSNT      , SS7SERVERCONFIGLab33);
    SetEngWinLab(this, IDC_BUTTON_Default     , SS7SERVERCONFIGLab34);
    SetEngWinLab(this, IDC_BUTTON_Open        , SS7SERVERCONFIGLab35);
    SetEngWinLab(this, IDC_BUTTON_Save        , SS7SERVERCONFIGLab36);
    SetEngWinLab(this, IDC_BUTTON_SaveAs      , SS7SERVERCONFIGLab37);
    SetEngWinLab(this, IDC_BUTTON_Exit        , SS7SERVERCONFIGLab38);

	SetEngWinLab(this, IDC_STATIC_IP , SS7SERVERCONFIGLabIP);
    SetEngWinLab(this, IDC_CHECK_AUTOGETOPCDPC , SS7SERVERCONFIGLabAUTOGETOPCDPC);// added by yy for SC-5461
}

BOOL CShSS7ServerConfigDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    CString cString;

    g_dwLanguageConversion = GetThreadLocale();
    g_dwCHINESE_SIMPLIFIED = GetPrivateProfileInt("Ss7SystemConfig", "Conversion", MAKELANGID(LANG_CHINESE, SUBLANG_CHINESE_SIMPLIFIED), ".\\Ss7server.ini");

//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    char temp[100];
    TC_ITEM TabCtrlItem;
    TabCtrlItem.mask = TCIF_TEXT;
    TabCtrlItem.pszText = temp;
    LoadString(AfxGetResourceHandle(), IDS_TUP_CIC, temp, 100);
    m_tabCIC.InsertItem(0, &TabCtrlItem);
    LoadString(AfxGetResourceHandle(), IDS_ISUP_CIC, temp, 100);
    m_tabCIC.InsertItem(1, &TabCtrlItem);
//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17

    if (g_dwLanguageConversion != g_dwCHINESE_SIMPLIFIED)
    {
        SetThreadLocale(MAKELANGID(LANG_ENGLISH, SUBLANG_DEFAULT));

        InitLab();
    }

    // Set the icon for this dialog.  The framework does this automatically
    //  when the application's main window is not a dialog
    SetIcon(m_hIcon, TRUE);   // Set big icon

    SetIcon(m_hIcon, FALSE);  // Set small icon

    GetCurrentDirectory(MAX_PATH, cCurrentPath);

    strcpy(Currentfilename, cCurrentPath);

    strcat(Currentfilename, "\\Ss7Server.ini");

    HANDLE hFile = CreateFile(Currentfilename, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);

    initclient();

    initDPC();

    initSs7Link();

    initLinkSet();

    initCICPCM();

    if (hFile == INVALID_HANDLE_VALUE)
    {
        initsys();
        initSystemConfig();
    }
    else
    {
        CloseHandle(hFile);
        ReadSS7ServerConfig(Currentfilename);
        char temp[200];
        cString.LoadString(IDS_INIT1);
        wsprintf(temp, cString, Currentfilename);
//  char temp[200];
//  strcpy(temp,"七号信令服务器配置程序-[");
//  strcat(temp,Currentfilename);
//  strcat(temp,"]");
        SetWindowText(temp) ;
    }

    checkReadInfo();

    UpdateList();
//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
// UpdateCICList();
// UpdateISUPCICList();
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    OnSelchangeCicTab(NULL, NULL);
//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    UpdateComboData();

    UpdateData(TRUE);
    return TRUE;  // return TRUE  unless you set the focus to a control
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CShSS7ServerConfigDlg::OnPaint()
{
    if (IsIconic())
    {
        CPaintDC dc(this); // device context for painting

        SendMessage(WM_ICONERASEBKGND, (WPARAM) dc.GetSafeHdc(), 0);

        // Center icon in client rectangle
        int cxIcon = GetSystemMetrics(SM_CXICON);
        int cyIcon = GetSystemMetrics(SM_CYICON);
        CRect rect;
        GetClientRect(&rect);
        int x = (rect.Width() - cxIcon + 1) / 2;
        int y = (rect.Height() - cyIcon + 1) / 2;

        // Draw the icon
        dc.DrawIcon(x, y, m_hIcon);
    }
    else
    {
        CDialog::OnPaint();
    }
}

// The system calls this to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CShSS7ServerConfigDlg::OnQueryDragIcon()
{
    return (HCURSOR) m_hIcon;
}

void CShSS7ServerConfigDlg::initDPC()
{
    CString cString1, cString2, cString3;

//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    /* LV_COLUMN lvc[3];
     LIST_PARA Ss7PcmListPara[3] =
         {
          {37,"编号"},
          {75,"编码"},
          {75,"链路组编号"},
         };
     cString1.LoadString(IDS_INITDPC1);
     cString2.LoadString(IDS_INITDPC2);
     cString3.LoadString(IDS_INITDPC3);

     strcpy(Ss7PcmListPara[0].szText, cString1);
     strcpy(Ss7PcmListPara[1].szText, cString2);
     strcpy(Ss7PcmListPara[2].szText, cString3);
    */
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    LV_COLUMN lvc[4];
    LIST_PARA Ss7PcmListPara[4] =
    {
        {37, "编号"},
        {73, "信令转接点编码"},
        {75, "局端SP编码"},
        {75, "链路组编号"},
    };
    LoadString(AfxGetResourceHandle(), IDS_INITDPC1, Ss7PcmListPara[0].szText, 40);
    LoadString(AfxGetResourceHandle(), IDS_STP_CODE, Ss7PcmListPara[1].szText, 40);
    LoadString(AfxGetResourceHandle(), IDS_SP_CODE, Ss7PcmListPara[2].szText, 40);
    LoadString(AfxGetResourceHandle(), IDS_INITDPC3, Ss7PcmListPara[3].szText, 40);
//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17

//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
// for(UCHAR i=0; i<3; i++ )
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17

    for (UCHAR i = 0; i < 4; i++)
//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    {
        lvc[i].pszText  = Ss7PcmListPara[i].szText;
        lvc[i].cx       = Ss7PcmListPara[i].ColumnWidth;
        lvc[i].mask     =  LVCF_WIDTH | LVCF_TEXT | LVCF_SUBITEM | LVCF_FMT;
        lvc[i].iSubItem = i;
        lvc[i].fmt      = LVCFMT_LEFT;
        m_List_DPC.InsertColumn(i, &lvc[i]);
    }

    DWORD dwExtendedStyle = m_List_DPC.GetExtendedStyle();

    dwExtendedStyle |= LVS_EX_FULLROWSELECT;
    m_List_DPC.SetExtendedStyle(dwExtendedStyle);

    m_List_DPC.SetBkColor(RGB(0, 127, 127));
    m_List_DPC.SetTextColor(RGB(255, 255, 255));
    m_List_DPC.SetTextBkColor(RGB(0, 127, 127));

}

void CShSS7ServerConfigDlg::initSystemConfig()
{
    int d1, d2, d3;

    if (OPC[0] != 0)
    {
        sscanf(OPC, "%d.%d.%d", &d1, &d2, &d3);
        SetDlgItemInt(IDC_EDIT_OPC_Edit1, d1, TRUE);
        SetDlgItemInt(IDC_EDIT_OPC_Edit2, d2, TRUE);
        SetDlgItemInt(IDC_EDIT_OPC_Edit3, d3, TRUE);
    }
    else
    {
        SetDlgItemText(IDC_EDIT_OPC_Edit1, "");
        SetDlgItemText(IDC_EDIT_OPC_Edit2, "");
        SetDlgItemText(IDC_EDIT_OPC_Edit2, "");
    }

    SetDlgItemText(IDC_IPADDRESS_Server1IP, ServerIP);

    SetDlgItemText(IDC_IPADDRESS_Server2IP, SecondServerIP);

}

void CShSS7ServerConfigDlg::initLinkSet()
{
    LV_COLUMN lvc[3];
    CString cString1, cString2, cString3;

// LIST_PARA Ss7PcmListPara[3] =
//     {
//      {37,"编号"},
//      {84,"信令链路编号"},
//      {60,"对应OPC"},
//     };
    LIST_PARA Ss7PcmListPara[3] =
    {
        {37, ""},
        {65, ""},
        {70, ""},
    };
    cString1.LoadString(IDS_INITLINKSET1);
    cString2.LoadString(IDS_INITLINKSET2);
    cString3.LoadString(IDS_INITLINKSET3);

    strcpy(Ss7PcmListPara[0].szText, cString1);
    strcpy(Ss7PcmListPara[1].szText, cString2);
    strcpy(Ss7PcmListPara[2].szText, cString3);

    for (UCHAR i = 0; i < 3; i++)
    {
        lvc[i].pszText  = Ss7PcmListPara[i].szText;
        lvc[i].cx       = Ss7PcmListPara[i].ColumnWidth;
        lvc[i].mask     =  LVCF_WIDTH | LVCF_TEXT | LVCF_SUBITEM | LVCF_FMT;
        lvc[i].iSubItem = i;
        lvc[i].fmt      = LVCFMT_LEFT;
        m_List_LinkSet.InsertColumn(i, &lvc[i]);
    }

    DWORD dwExtendedStyle = m_List_LinkSet.GetExtendedStyle();

    dwExtendedStyle |= LVS_EX_FULLROWSELECT;
    m_List_LinkSet.SetExtendedStyle(dwExtendedStyle);

    m_List_LinkSet.SetBkColor(RGB(0, 127, 127));
    m_List_LinkSet.SetTextColor(RGB(255, 255, 255));
    m_List_LinkSet.SetTextBkColor(RGB(0, 127, 127));
}

void CShSS7ServerConfigDlg::initCICPCM()
{
    LV_COLUMN lvc[7];
    CString cString1, cString2, cString3, cString4, cString5;

// LIST_PARA Ss7PcmListPara[5] =
//     {
//      {38,"编号"},
//      {55,"DPC编号"},
//      {55,"CIC_PCM"},
//      {68,"CIC范围"},
//      {95,"本地PCM地址"},
//     };
    LIST_PARA Ss7PcmListPara[7] =
    {
        {50, ""},
        {75, ""},
        {60, ""},
        {68, ""},
        {130, ""},
        {100, ""},
        {105, ""},
    };
    cString1.LoadString(IDS_INITCICPCM1);
    cString2.LoadString(IDS_INITCICPCM2);
    cString3.LoadString(IDS_INITCICPCM3);
    cString4.LoadString(IDS_INITCICPCM4);
    cString5.LoadString(IDS_INITCICPCM5);

    strcpy(Ss7PcmListPara[0].szText, cString1);
    strcpy(Ss7PcmListPara[1].szText, cString2);
    strcpy(Ss7PcmListPara[2].szText, cString3);
    strcpy(Ss7PcmListPara[3].szText, cString4);
    strcpy(Ss7PcmListPara[4].szText, cString5);
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    LoadString(AfxGetResourceHandle(), IDS_SP_CODE, Ss7PcmListPara[5].szText, 40);
    LoadString(AfxGetResourceHandle(), IDS_STP_CODE, Ss7PcmListPara[6].szText, 40);
//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17

    for (UCHAR i = 0; i < 7; i++)
    {
        lvc[i].pszText  = Ss7PcmListPara[i].szText;
        lvc[i].cx       = Ss7PcmListPara[i].ColumnWidth;
        lvc[i].mask     =  LVCF_WIDTH | LVCF_TEXT | LVCF_SUBITEM | LVCF_FMT;
        lvc[i].iSubItem = i;
        lvc[i].fmt      = LVCFMT_LEFT;
        m_List_CIC_PCM.InsertColumn(i, &lvc[i]);
//  m_List_Isup.InsertColumn(i,&lvc[i]);
    }

    DWORD dwExtendedStyle = m_List_CIC_PCM.GetExtendedStyle();

    dwExtendedStyle |= LVS_EX_FULLROWSELECT;
    m_List_CIC_PCM.SetExtendedStyle(dwExtendedStyle);

    m_List_CIC_PCM.SetBkColor(RGB(0, 127, 127));
    m_List_CIC_PCM.SetTextColor(RGB(255, 255, 255));
    m_List_CIC_PCM.SetTextBkColor(RGB(0, 127, 127));

}

void CShSS7ServerConfigDlg::initclient()
{
    LV_COLUMN lvc[2];
    CString cString1, cString2;

// LIST_PARA Ss7PcmListPara[2] =
//     {
//      {40,"编号"},
//      {110,"IP地址"},
//     };
    LIST_PARA Ss7PcmListPara[2] =
    {
        {37, ""},
        {84, ""},
    };
    cString1.LoadString(IDS_INITCLIENT1);
    cString2.LoadString(IDS_INITCLIENT2);

    strcpy(Ss7PcmListPara[0].szText, cString1);
    strcpy(Ss7PcmListPara[1].szText, cString2);

    for (UCHAR i = 0; i < 2; i++)
    {
        lvc[i].pszText  = Ss7PcmListPara[i].szText;
        lvc[i].cx       = Ss7PcmListPara[i].ColumnWidth;
        lvc[i].mask     =  LVCF_WIDTH | LVCF_TEXT | LVCF_SUBITEM | LVCF_FMT;
        lvc[i].iSubItem = i;
        lvc[i].fmt      = LVCFMT_LEFT;
        m_List_Client.InsertColumn(i, &lvc[i]);
    }

    DWORD dwExtendedStyle = m_List_Client.GetExtendedStyle();

    dwExtendedStyle |= LVS_EX_FULLROWSELECT;
    m_List_Client.SetExtendedStyle(dwExtendedStyle);

    m_List_Client.SetBkColor(RGB(0, 127, 127));
    m_List_Client.SetTextColor(RGB(255, 255, 255));
    m_List_Client.SetTextBkColor(RGB(0, 127, 127));
}

void CShSS7ServerConfigDlg::initSs7Link()
{
    CString cString1, cString2;

    LV_COLUMN lvc[2];
// LIST_PARA Ss7PcmListPara[2] =
//     {
//      {40,"编号"},
//      {90,"物理地址"},
//     };
    LIST_PARA Ss7PcmListPara[2] =
    {
        {36, ""},
        {99, ""},
    };

    cString1.LoadString(IDS_INITSS7LINK1);
    cString2.LoadString(IDS_INITSS7LINK2);

    strcpy(Ss7PcmListPara[0].szText, cString1);
    strcpy(Ss7PcmListPara[1].szText, cString2);

    for (UCHAR i = 0; i < 2; i++)
    {
        lvc[i].pszText  = Ss7PcmListPara[i].szText;
        lvc[i].cx       = Ss7PcmListPara[i].ColumnWidth;
        lvc[i].mask     =  LVCF_WIDTH | LVCF_TEXT | LVCF_SUBITEM | LVCF_FMT;
        lvc[i].iSubItem = i;
        lvc[i].fmt      = LVCFMT_LEFT;
        m_List_SS7Link.InsertColumn(i, &lvc[i]);
    }

    DWORD dwExtendedStyle = m_List_SS7Link.GetExtendedStyle();

    dwExtendedStyle |= LVS_EX_FULLROWSELECT;
    m_List_SS7Link.SetExtendedStyle(dwExtendedStyle);

    m_List_SS7Link.SetBkColor(RGB(0, 127, 127));
    m_List_SS7Link.SetTextColor(RGB(255, 255, 255));
    m_List_SS7Link.SetTextBkColor(RGB(0, 127, 127));

}

bool CShSS7ServerConfigDlg::ReadSS7ServerConfig(char *Ss7ServerFileName)
{
    char str1[30];
    char tempResult[200];
    int i;

    LPCTSTR lpSec = "Ss7SystemConfig";
    GetPrivateProfileString(lpSec, "OPC", "", OPC, 12, Ss7ServerFileName);

    GetPrivateProfileString(lpSec, "ServerIP", "127.0.0.1", ServerIP, 16, Ss7ServerFileName);

    GetPrivateProfileString(lpSec, "SecondServerIP", "", SecondServerIP, 16, Ss7ServerFileName);

    Port = GetPrivateProfileInt(lpSec, "Port", 5150, Ss7ServerFileName);

    i = GetPrivateProfileInt(lpSec, "SendSNT", 0, Ss7ServerFileName);

    if (i) m_SendSNT = TRUE;
    else  m_SendSNT = FALSE;

    i = GetPrivateProfileInt(lpSec, "SpCodeLen", 24, Ss7ServerFileName);

//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
// if(i != 14) m_SpCode = 24;
// else  m_SpCode = 14;
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    if (i != 14) m_cmbSPCode.SetCurSel(0);
    else m_cmbSPCode.SetCurSel(1);

//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17

	m_bAutoGetOpcDpc = GetPrivateProfileInt(lpSec, "AutoGetDPCOPC", 0, Ss7ServerFileName);

    UpdateData(FALSE);

    lpSec = "Ss7ClientInfo";

    nMaxSs7Client = GetPrivateProfileInt(lpSec, "MaxSs7Client", 0, Ss7ServerFileName);

    for (i = 0;i < nMaxSs7Client;i++)
    {
        wsprintf(str1, "IP[%d]", i);
        GetPrivateProfileString(lpSec, str1, "", cClient[i], 20, Ss7ServerFileName);
    }


    lpSec = "DPCInfo";

    nMaxDPC = GetPrivateProfileInt(lpSec, "MaxDPC", 0, Ss7ServerFileName);

    for (i = 0;i < nMaxDPC;i++)
    {
        wsprintf(str1, "DPC[%d]", i);
        int d1, d2, d3, n;
        GetPrivateProfileString(lpSec, str1, "", tempResult, 30, Ss7ServerFileName);

        if (tempResult[0] == 0)
        {
            DPCInfo[i].nLinkSet = -1;
            continue;
        }

        sscanf(tempResult, "%d.%d.%d,LinkSet[%d]", &d1, &d2, &d3, &n);

        wsprintf(DPCInfo[i].DPC, "%d.%d.%d", d1, d2, d3);
        DPCInfo[i].nLinkSet = n;
    }

    lpSec = "Ss7PcmLinkInfo";

    nMaxSs7Pcm = GetPrivateProfileInt(lpSec, "MaxSs7Pcm", 0, Ss7ServerFileName);

    for (i = 0;i < nMaxSs7Pcm;i++)
    {
        wsprintf(str1, "Ss7PcmLink[%d]", i);
        int nIP, nLocalPCM;
        GetPrivateProfileString(lpSec, str1, "", tempResult, 30, Ss7ServerFileName);

        if (tempResult[0] == 0)
        {
            Ss7PcmLinkInfo[i].Client = -1;
            continue;
        }

        sscanf(tempResult, "IP[%d],LocalPCM[%d]", &nIP, &nLocalPCM);

        Ss7PcmLinkInfo[i].Client    = nIP;
        Ss7PcmLinkInfo[i].nLocalPCM = nLocalPCM;
    }

    lpSec = "LinkSetInfo";

    nMaxLinkSet = GetPrivateProfileInt(lpSec, "MaxLinkSet", 0, Ss7ServerFileName);

    for (i = 0;i < nMaxLinkSet;i++)
    {
        wsprintf(str1, "LinkSet[%d]", i);
        char *temp;
        int d1, d2, d3;

        GetPrivateProfileString(lpSec, str1, "", tempResult, sizeof(tempResult) - 1, Ss7ServerFileName);

        if (tempResult == 0)
        {
            LinkSetInfo[i].PcmLinkCount = 0;
            continue;
        }

        sscanf(tempResult, "Ss7PcmLink[%d]", &LinkSetInfo[i].PcmLink[0]);

        LinkSetInfo[i].PcmLinkCount = 1;

        if (temp = strchr(tempResult, '+'))
        {
            sscanf(temp, "+Ss7PcmLink[%d]", &LinkSetInfo[i].PcmLink[1]);
            LinkSetInfo[i].PcmLinkCount = 2;
        }

        if (temp = strchr(tempResult, ','))
        {
            d1 = d2 = d3 = 0;
            sscanf(temp, ",%d.%d.%d", &d1, &d2, &d3);
            LinkSetInfo[i].bDefaultOpc = FALSE;
            wsprintf(LinkSetInfo[i].OPC, "%d.%d.%d", d1, d2, d3);
        }
        else
            LinkSetInfo[i].bDefaultOpc = TRUE;


    }

//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    //UP_DPC==DPC by default
    BOOL bStraight = TRUE;

    for (i = 0;i < nMaxDPC;i++)
        _tcscpy(DPCInfo[i].UP_DPC, DPCInfo[i].DPC);

    lpSec = "UP_DPCInfo";

    int nMaxUP_DPC = GetPrivateProfileInt(lpSec, "MaxUP_DPC", 0, Ss7ServerFileName);

    if (nMaxUP_DPC > 0)
    {
        int d1, d2, d3, n, j;

        for (i = 0; i < nMaxUP_DPC;i++)
        {
            wsprintf(str1, "UP_DPC[%d]", i);
            GetPrivateProfileString(lpSec, str1, "", tempResult, /*30*/sizeof(tempResult) - 1, Ss7ServerFileName);	//modified by fw for SC-4543, 读取的长度不够, 2010.5.10

            if (tempResult[0] == 0) continue;

            sscanf(tempResult, "%d.%d.%d,LinkSet[%d]", &d1, &d2, &d3, &n);

            for (j = 0; i < nMaxDPC;j++)
            {
                if (DPCInfo[j].nLinkSet == n)
                {
                    wsprintf(DPCInfo[j].UP_DPC, "%d.%d.%d", d1, d2, d3);
                    break;
                }
            }

			//+++start+++ added by fw for SC-4543, 2010.5.10
			char *LinkSet_second = NULL;
			LinkSet_second = strchr(tempResult, '+');
			
			if (LinkSet_second != NULL)
			{
				n = -1;
				sscanf(LinkSet_second, "+LinkSet[%d]", &n);
				for (j = 0; j < nMaxDPC; j++)
				{
					if (n == DPCInfo[j].nLinkSet)
					{
						wsprintf(DPCInfo[j].UP_DPC, "%d.%d.%d", d1, d2, d3);
						break;
					}
				}
			}
			//+++end+++ added by fw for SC-4543, 2010.5.10
        }

        bStraight = FALSE;
    }

//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17

	//+++start+++ added by fw for SC-4543, 如果配置了MaxUP_DPC, 则根据UP_DPC编号读取路由信息, 2010.5.11
	int nRouterMaxDPC = nMaxDPC;
	if (nMaxUP_DPC > 0)
	{
		nRouterMaxDPC = nMaxUP_DPC;
	}
	//+++end+++ added by fw for SC-4543, 2010.5.11

    lpSec = "TUPRouter";

    DefaultRouter = GetPrivateProfileInt(lpSec, "DefaultTupRouterClientIpId", -1, Ss7ServerFileName);

    nMaxRouter = 0;

    for (i = 0;i < /*nMaxDPC*/nRouterMaxDPC;i++)	//modified by fw for sc-4543, 2010.5.11
        for (int j = 0;j < MAXCICPCM;j++)
        {
//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//   wsprintf(str1,"DPC[%d]:CIC_PCM[%d]",i,j);
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
            if (bStraight)
                wsprintf(str1, "DPC[%d]:CIC_PCM[%d]", i, j);
            else
                wsprintf(str1, "UP_DPC[%d]:CIC_PCM[%d]", i, j);

//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
            char tempResult[60];

            GetPrivateProfileString(lpSec, str1, "", tempResult, 30, Ss7ServerFileName);

            if (tempResult[0] == 0)
                continue;

            sscanf(tempResult, "IP[%d],LocalPCM[%d]", &TUPRouter[nMaxRouter].Client, &TUPRouter[nMaxRouter].nLocalPCM);

            TUPRouter[nMaxRouter].nDPC = i/*GetLocalPcmDPCIndex(TUPRouter[nMaxRouter].nLocalPCM)*/; //modified by fw for SC-4543, 2010.5.11

            TUPRouter[nMaxRouter].nCIC_PCM  = j;

            nMaxRouter++;
        }

    lpSec = "ISUPRouter";

    DefaultIsupRouter = GetPrivateProfileInt(lpSec, "DefaultIsupRouterClientIpId", -1, Ss7ServerFileName);

    nMaxIsupRouter = 0;

    for (i = 0;i < /*nMaxDPC*/nRouterMaxDPC;i++)	//modified by fw for sc-4543, 2010.5.11
        for (int j = 0;j < MAXCICPCM;j++)
        {
//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//   wsprintf(str1,"DPC[%d]:CIC_PCM[%d]",i,j);
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
            if (bStraight)
                wsprintf(str1, "DPC[%d]:CIC_PCM[%d]", i, j);
            else
                wsprintf(str1, "UP_DPC[%d]:CIC_PCM[%d]", i, j);

//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
            char tempResult[60];

            GetPrivateProfileString(lpSec, str1, "", tempResult, 30, Ss7ServerFileName);

            if (tempResult[0] == 0)
                continue;

            sscanf(tempResult, "IP[%d],LocalPCM[%d]", &ISUPRouter[nMaxIsupRouter].Client, &ISUPRouter[nMaxIsupRouter].nLocalPCM);

            ISUPRouter[nMaxIsupRouter].nDPC = i/*GetLocalPcmDPCIndex(ISUPRouter[nMaxIsupRouter].nLocalPCM)*/; //modified by fw for SC-4543, 2010.5.11

            ISUPRouter[nMaxIsupRouter].nCIC_PCM  = j;

            nMaxIsupRouter++;
        }

    lpSec = "Monitor";

    nloadcti = GetPrivateProfileInt(lpSec, "ConfigAsGateway", 0, Ss7ServerFileName);

    if (nloadcti == 1)
        m_LoadCTI.SetCheck(IDC_CHECK_LoadCTI);
    else
        m_LoadCTI.SetCheck(0) ;


    return TRUE;
}

//+++start+++ added by fw for SC-4543, 2010.5.11
int CShSS7ServerConfigDlg::GetLocalPcmDPCIndex(int nLocalPcm)
{
	int i;
	int nSs7PcmIndex = 0;
	int nLinkSetIndex = 0;

	for (i = 0; i < nMaxSs7Pcm; i++)
	{
		if (nLocalPcm == Ss7PcmLinkInfo[i].nLocalPCM)
		{
			break;
		}
	}

	nSs7PcmIndex = i;

	for (i = 0; i < nMaxLinkSet; i++)
	{
		if ((nSs7PcmIndex == LinkSetInfo[i].PcmLink[0]) || (nSs7PcmIndex == LinkSetInfo[i].PcmLink[1]))
		{
			break;
		}
	}

	nLinkSetIndex = i;

	for (i = 0; i < nMaxDPC; i++)
	{
		if (nLinkSetIndex == DPCInfo[i].nLinkSet)
		{
			break;
		}
	}

	return i;
}
//+++end+++ added by fw for SC-4543, 2010.5.11

void CShSS7ServerConfigDlg::OnBUTTONSs7LinkAdd()
{
    CLink LinkPcm;
    CString cString;

    if (LinkPcm.DoModal() != IDOK)
        return;

    char temp[100];

    int i;

    if (nMaxSs7Pcm == MAXSS7PCM)
    {
//  wsprintf(temp,"信令链路数最大为%d条",MAXSS7PCM);
        cString.LoadString(IDS_SS7LINKADD1);
        wsprintf(temp, cString, MAXSS7PCM);
        MessageBox(temp, NULL, MB_OK);
        return;
    }

    int Client = LinkPcm.m_IpNum;

    int nLocalPCM = LinkPcm.m_PcmNum;

    if (Client >= nMaxSs7Client)
    {
//  wsprintf(temp,"客户端IP[%d]没有被设置",Client);
        cString.LoadString(IDS_SS7LINKADD2);
        wsprintf(temp, cString, Client);
        MessageBox(temp, NULL, MB_OK);
        return;
    }


    for (i = 0;i < nMaxSs7Pcm;i++)
        if (Ss7PcmLinkInfo[i].Client == Client && Ss7PcmLinkInfo[i].nLocalPCM == nLocalPCM)
        {
//   wsprintf(temp,"与信令链路[%d]重复",i);
            cString.LoadString(IDS_SS7LINKADD3);
            wsprintf(temp, cString, i);
            MessageBox(temp, NULL, MB_OK);
            return;
        }

    i = nMaxSs7Pcm++;

    Ss7PcmLinkInfo[i].Client = Client;
    Ss7PcmLinkInfo[i].nLocalPCM = nLocalPCM;
    Ss7PcmLinkInfo[i].bUsed = 0;
    m_List_SS7Link.InsertItem(i, _itoa(i, temp, 10));
    wsprintf(temp, "IP[%d]:PCM[%d]", Ss7PcmLinkInfo[i].Client, Ss7PcmLinkInfo[i].nLocalPCM);
    m_List_SS7Link.SetItemText(i, 1, temp);
// SetDlgItemInt(IDC_EDIT_SS7PCM_Num,i,FALSE);

}

void CShSS7ServerConfigDlg::OnBUTTONSS7LinkEdit()
{
    CString cString;
    int nFlags = LVNI_SELECTED;
    int i = m_List_SS7Link.GetNextItem(-1, nFlags);

    if (i == -1)
        return;

    CLink LinkPcm;

    LinkPcm.m_IpNum = Ss7PcmLinkInfo[i].Client;

    LinkPcm.m_PcmNum = Ss7PcmLinkInfo[i].nLocalPCM;

    if (LinkPcm.DoModal() != IDOK)
        return;

    int Client = LinkPcm.m_IpNum;

    int nLocalPCM = LinkPcm.m_PcmNum;

    char temp[100];

    if (Client >= nMaxSs7Client)
    {
//  wsprintf(temp,"客户端IP[%d]没有被设置",Client);
        cString.LoadString(IDS_SS7LINKADD2);
        wsprintf(temp, cString, Client);
        MessageBox(temp, NULL, MB_OK);
        return;
    }

    for (int j = 0;j < nMaxSs7Pcm;j++)
        if (j != i)
            if (Ss7PcmLinkInfo[j].Client == Client
                    && Ss7PcmLinkInfo[j].nLocalPCM == nLocalPCM)
            {
//    wsprintf(temp,"与[%d]设置重复",j);
                cString.LoadString(IDS_SS7LINKEDIT1);
                wsprintf(temp, cString, j);
                MessageBox(temp, NULL, MB_OK);
                return;

            }

    Ss7PcmLinkInfo[i].Client = Client;

    Ss7PcmLinkInfo[i].nLocalPCM = nLocalPCM;
    wsprintf(temp, "IP[%d]:PCM[%d]", Ss7PcmLinkInfo[i].Client, Ss7PcmLinkInfo[i].nLocalPCM);
    m_List_SS7Link.SetItemText(i, 1, temp);
// SetDlgItemInt(IDC_EDIT_SS7PCM_Num,i,FALSE);

}


void CShSS7ServerConfigDlg::OnBUTTONSS7LinkDel()
{
    int Num, i;
    char temp[100];
    CString cString;

    if (nMaxSs7Pcm == 0)return;

    int nFlags = LVNI_SELECTED;

    Num = m_List_SS7Link.GetNextItem(-1, nFlags);

    if (Num == -1)
        return;

    if (Num != nMaxSs7Pcm - 1)
    {
//  wsprintf(temp,"错误：只能从最后一条信令链路开始删除！");
//  MessageBox(temp,NULL,MB_OK);
        cString.LoadString(IDS_SS7LINKDEL1);
        MessageBox(cString, NULL, MB_OK);
        return;
    }

    if (Ss7PcmLinkInfo[Num].bUsed)
    {
//  wsprintf(temp,"错误：该信令链路已被引用，不能被删除！");
//  MessageBox(temp,NULL,MB_OK);
        cString.LoadString(IDS_SS7LINKDEL2);
        MessageBox(cString, NULL, MB_OK);
        return;
    }

    for (i = Num + 1;i < nMaxSs7Pcm;i++)
    {
        Ss7PcmLinkInfo[i-1].Client = Ss7PcmLinkInfo[i].Client ;
        Ss7PcmLinkInfo[i-1].nLocalPCM  = Ss7PcmLinkInfo[i].nLocalPCM ;
    }

    nMaxSs7Pcm--;

    m_List_SS7Link.DeleteAllItems();

    for (i = 0; i < nMaxSs7Pcm; i++)
    {
        m_List_SS7Link.InsertItem(i, _itoa(i, temp, 10));
        wsprintf(temp, "IP[%d]:PCM[%d]", Ss7PcmLinkInfo[i].Client, Ss7PcmLinkInfo[i].nLocalPCM);
        m_List_SS7Link.SetItemText(i, 1, temp);
    }

}



void CShSS7ServerConfigDlg::OnBUTTONDPCAdd()
{
    CString cString;
    char temp[100], cDPC[MAXDPCLEN], cUP_DPC[MAXDPCLEN];

    if (nMaxDPC == MAXDPC)
    {
//  wsprintf(temp,"错误：DPC最大为%d个",MAXDPC);
        cString.LoadString(IDS_DPCADD1);
        wsprintf(temp, cString, MAXDPC);
        MessageBox(temp, NULL, MB_OK);
        return;
    }

    CDpc DpcSet;

    if (DpcSet.DoModal() != IDOK)
        return;

    int i;

    BOOL bUpDpcFlag = 1;//added by gaoliang for SC-1309 7号信令自动配置程序需要支持配置多个UP_DPC2008/07/18

    int d1 = DpcSet.m_Dpc1;

    int d2 = DpcSet.m_Dpc2;

    int d3 = DpcSet.m_Dpc3;

    int nLinkSet = DpcSet.m_LinkSetNum;

    wsprintf(cDPC, "%d.%d.%d", d1, d2, d3);

//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    if (DpcSet.m_nWorkMode)
    {
        d1 = DpcSet.m_UpDpc1;
        d2 = DpcSet.m_UpDpc2;
        d3 = DpcSet.m_UpDpc3;
        bUpDpcFlag = 0;//added by gaoliang for SC-1309 7号信令自动配置程序需要支持配置多个UP_DPC2008/07/18
    }

    wsprintf(cUP_DPC, "%d.%d.%d", d1, d2, d3);

//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17

// for(i=0;i<nMaxDPC;i++)
//  if(strcmp(DPCInfo[i].DPC,cDPC)==0)
//  {
//   wsprintf(temp,"错误：与DPC[%d]设置重复",i);
//   cString.LoadString(IDS_DPCADD2);
//   wsprintf(temp,cString,i);
//   MessageBox(temp,NULL,MB_OK);
//   return;
//  }

    if (nLinkSet >= nMaxLinkSet)
    {
//  wsprintf(temp,"错误：链路组[%d]没有被配置",nLinkSet);
        cString.LoadString(IDS_DPCADD3);
        wsprintf(temp, cString, nLinkSet);
        MessageBox(temp, NULL, MB_OK);
        return;
    }

//  if(LinkSetInfo[nLinkSet].bUsed==1)//masked by gaoliang for SC-1309 7号信令自动配置程序需要支持配置多个UP_DPC2008/07/18
    if (LinkSetInfo[nLinkSet].bUsed == 1 && bUpDpcFlag == 1)
    {
//  wsprintf(temp,"错误：链路组[%d]已被引用",nLinkSet);
        cString.LoadString(IDS_DPCADD4);
        wsprintf(temp, cString, nLinkSet);
        MessageBox(temp, NULL, MB_OK);
        return;
    }

    strcpy(DPCInfo[nMaxDPC].DPC, cDPC);

//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    strcpy(DPCInfo[nMaxDPC].UP_DPC, cUP_DPC);
//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    DPCInfo[nMaxDPC].nLinkSet = nLinkSet;
    LinkSetInfo[nLinkSet].bUsed = 1;

    i = nMaxDPC++;
    m_List_DPC.InsertItem(i, _itoa(i, temp, 10));
//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
// m_List_DPC.SetItemText( i, 1, cDPC);
// m_List_DPC.SetItemText( i, 2, _itoa(nLinkSet,temp,10));
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17

    if (_tcscmp(DPCInfo[i].DPC, DPCInfo[i].UP_DPC) == 0)
    {
        LoadString(AfxGetResourceHandle(), IDS_DIRECT_CONN, temp, 100);
        m_List_DPC.SetItemText(i, 1, temp);
        m_List_DPC.SetItemText(i, 2, DPCInfo[i].DPC);
    }
    else
    {
        m_List_DPC.SetItemText(i, 1, DPCInfo[i].DPC);
        m_List_DPC.SetItemText(i, 2, DPCInfo[i].UP_DPC);
    }

    m_List_DPC.SetItemText(i, 3, _itoa(DPCInfo[i].nLinkSet, temp, 10));

//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17

}




void CShSS7ServerConfigDlg::OnBUTTONClientEdit()
{
    CString cString;
    CClient Client;
    int nFlags = LVNI_SELECTED;
    int i = m_List_Client.GetNextItem(-1, nFlags);

    if (i == -1)
    {
        return;
    }

    Client.SetIp(cClient[i]);

    if (Client.DoModal() != IDOK)
    {
        return;
    }

    char tempIP[20], temp[40];

    Client.GetIp(tempIP);


    for (int j = 0;j < nMaxSs7Client;j++)
    {
        if (i != j)
            if (strcmp(cClient[j], tempIP) == 0)
            {
//   wsprintf(temp,"与[%d]设置重复",j);
                cString.LoadString(IDS_SS7LINKEDIT1);
                wsprintf(temp, cString, j);
                MessageBox(temp, NULL, MB_OK);
                return ;
            }

    }

    strcpy(cClient[i], tempIP);

    m_List_Client.SetItemText(i, 1, cClient[i]);
}

void CShSS7ServerConfigDlg::OnBUTTONClientAdd()
{
    CString cString;
    char tempIP[40], temp[40];

    if (nMaxSs7Client == MAXSS7CLIENT)
    {
//  wsprintf(temp,"客户端设置数目最大为%d",MAXSS7CLIENT);
        cString.LoadString(IDS_CLIENTADD1);
        wsprintf(temp, cString, MAXSS7CLIENT);
        MessageBox(temp, NULL, MB_OK);
        return;
    }

    CClient Client;

    if (Client.DoModal() != IDOK)
        return;


    Client.GetIp(tempIP);

    if (strcmp(tempIP, "0.0.0.0") == 0)
    {
//  MessageBox("错误：请输入正确！",NULL,MB_OK);
        cString.LoadString(IDS_CLIENTADD2);
        MessageBox(cString, NULL, MB_OK);
        return ;
    }

    for (int i = 0;i < nMaxSs7Client;i++)
        if (strcmp(tempIP, cClient[i]) == 0)
        {
//   wsprintf(temp,"与[%d]设置重复",i);
            cString.LoadString(IDS_SS7LINKEDIT1);
            wsprintf(temp, cString, i);
            MessageBox(temp, NULL, MB_OK);
            return ;
        }

    i = nMaxSs7Client++;

    strcpy(cClient[i], tempIP);

    m_List_Client.InsertItem(i, _itoa(i, temp, 10));
    m_List_Client.SetItemText(i, 1, tempIP);

}

void CShSS7ServerConfigDlg::OnBUTTONDPCEdit()
{
    CString cString;
    int nFlags = LVNI_SELECTED;
    int d1, d2, d3;
    int i = m_List_DPC.GetNextItem(-1, nFlags);

    if (i == -1)
        return;

    BOOL bUpDpcFlag = 1;//added by gaoliang for SC-1309 7号信令自动配置程序需要支持配置多个UP_DPC2008/07/18

    CDpc DpcSet;

    sscanf(DPCInfo[i].DPC, "%d.%d.%d", &d1, &d2, &d3);

    DpcSet.m_Dpc1 = d1;

    DpcSet.m_Dpc2 = d2;

    DpcSet.m_Dpc3 = d3;

    DpcSet.m_LinkSetNum = DPCInfo[i].nLinkSet;

//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    sscanf(DPCInfo[i].UP_DPC, "%d.%d.%d", &d1, &d2, &d3);

    DpcSet.m_UpDpc1 = d1;

    DpcSet.m_UpDpc2 = d2;

    DpcSet.m_UpDpc3 = d3;

    if (_tcscmp(DPCInfo[i].DPC, DPCInfo[i].UP_DPC) == 0)
        DpcSet.m_nWorkMode = 0;
    else
        DpcSet.m_nWorkMode = 1;

//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    if (DpcSet.DoModal() != IDOK)
        return;


    char cDPC[15], cUP_DPC[15];

    char temp[100];

    int nLinkSet = DpcSet.m_LinkSetNum;

    d1 = DpcSet.m_Dpc1;

    d2 = DpcSet.m_Dpc2;

    d3 = DpcSet.m_Dpc3;


    wsprintf(cDPC, "%d.%d.%d", d1, d2, d3);

//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    if (DpcSet.m_nWorkMode)
    {
        d1 = DpcSet.m_UpDpc1;
        d2 = DpcSet.m_UpDpc2;
        d3 = DpcSet.m_UpDpc3;
        bUpDpcFlag = 0;//added by gaoliang for SC-1309 7号信令自动配置程序需要支持配置多个UP_DPC2008/07/18
    }

    wsprintf(cUP_DPC, "%d.%d.%d", d1, d2, d3);

//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
// for(int j=0;j<nMaxDPC;j++)
//  if(strcmp(DPCInfo[j].DPC,cDPC)==0)
//  {
//   if(j==i)continue;
////   wsprintf(temp,"错误：与DPC[%d]设置重复",j);
//
//   cString.LoadString(IDS_DPCEDIT1);
//   wsprintf(temp,cString,j);
//   MessageBox(temp,NULL,MB_OK);
//   return;
//  }

    if (nLinkSet >= nMaxLinkSet)
    {
//  wsprintf(temp,"错误：链路组[%d]没有被配置",nLinkSet);
        cString.LoadString(IDS_DPCEDIT2);
        wsprintf(temp, cString, nLinkSet);
        MessageBox(temp, NULL, MB_OK);
        return;
    }

// if(LinkSetInfo[nLinkSet].bUsed==1)//masked by gaoliang for SC-1309 7号信令自动配置程序需要支持配置多个UP_DPC2008/07/18
    if (LinkSetInfo[nLinkSet].bUsed == 1 && bUpDpcFlag == 1)//added by gaoliang for SC-1309 7号信令自动配置程序需要支持配置多个UP_DPC2008/07/18
    {
        if (DPCInfo[i].nLinkSet != nLinkSet)
        {
//   wsprintf(temp,"错误：链路组[%d]已被引用",nLinkSet);
            cString.LoadString(IDS_DPCEDIT3);
            wsprintf(temp, cString, nLinkSet);
            MessageBox(temp, NULL, MB_OK);
            return;
        }
    }

    LinkSetInfo[DPCInfo[i].nLinkSet].bUsed = 0;

    DPCInfo[i].nLinkSet = nLinkSet;
    LinkSetInfo[nLinkSet].bUsed = 1;
    strcpy(DPCInfo[i].DPC, cDPC);
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    strcpy(DPCInfo[i].UP_DPC, cUP_DPC);
//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
// m_List_DPC.SetItemText( i, 1, cDPC);
// m_List_DPC.SetItemText( i, 2, _itoa(DPCInfo[i].nLinkSet,temp,10));
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17

    if (_tcscmp(DPCInfo[i].DPC, DPCInfo[i].UP_DPC) == 0)
    {
        cString.LoadString(IDS_DIRECT_CONN);
        m_List_DPC.SetItemText(i, 1, cString);
        m_List_DPC.SetItemText(i, 2, DPCInfo[i].DPC);
    }
    else
    {
        m_List_DPC.SetItemText(i, 1, DPCInfo[i].DPC);
        m_List_DPC.SetItemText(i, 2, DPCInfo[i].UP_DPC);
    }

    m_List_DPC.SetItemText(i, 3, _itoa(DPCInfo[i].nLinkSet, temp, 10));

    OnSelchangeCicTab(NULL, NULL);
//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
}


void CShSS7ServerConfigDlg::OnBUTTONDPCDel()
{
    int nFlags = LVNI_SELECTED;
    int i = m_List_DPC.GetNextItem(-1, nFlags);

    if (i == -1)
        return;

    if (nMaxDPC == 0)return;

    m_List_DPC.DeleteAllItems();

    nMaxDPC--;

    int nLinkSetNum = DPCInfo[i].nLinkSet;

    for (int j = i;j < nMaxDPC;j++)
    {
        strcpy(DPCInfo[j].DPC, DPCInfo[j+1].DPC);
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
        strcpy(DPCInfo[j].UP_DPC, DPCInfo[j+1].UP_DPC);
//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
        DPCInfo[j].nLinkSet = DPCInfo[j+1].nLinkSet;
    }

    char temp[100];

    for (j = 0;j < nMaxDPC;j++)
    {
        m_List_DPC.InsertItem(j, _itoa(j, temp, 10));
        m_List_DPC.SetItemText(j, 1, DPCInfo[j].DPC);
//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//  m_List_DPC.SetItemText( j, 2, _itoa(DPCInfo[j].nLinkSet,temp,10));
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
        m_List_DPC.SetItemText(i, 2, DPCInfo[j].UP_DPC);
        m_List_DPC.SetItemText(j, 3, _itoa(DPCInfo[j].nLinkSet, temp, 10));
//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    }

    LinkSetInfo[nLinkSetNum].bUsed = 0;

    for (j = 0;j < nMaxRouter;j++)
    {
        if (TUPRouter[j].nDPC == i)
        {
            nMaxRouter = j;
            break;
        }
    }

//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
// UpdateCICList();
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17

    for (j = 0;j < nMaxIsupRouter;j++)
    {
        if (ISUPRouter[j].nDPC == i)
        {
            nMaxIsupRouter = j;
            break;
        }
    }

//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
// UpdateISUPCICList();
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    OnSelchangeCicTab(NULL, NULL);

//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
}

void CShSS7ServerConfigDlg::OnBUTTONClientDel()
{
    CString cString;

    if (nMaxSs7Client == 0)return;

    char temp[100];

    int nFlags = LVNI_SELECTED;

    int i = m_List_Client.GetNextItem(-1, nFlags);

    if (i == -1)
    {
        return;
    }

    if (i != nMaxSs7Client - 1)
    {
//  wsprintf(temp,"错误：只能从最后一个客户端开始删除");
//  MessageBox(temp,NULL,MB_OK);
        cString.LoadString(IDS_CLIENTDEL1);
        MessageBox(cString, NULL, MB_OK);
        return;
    }

    //检查是否被引用了，如是，则不能被删除

    for (int j = 0;j < nMaxSs7Pcm;j++)
    {
        if (Ss7PcmLinkInfo[j].Client == i)
        {
//   wsprintf(temp,"已被信令链路[%d]引用，不能被删除",j);
            cString.LoadString(IDS_CLIENTDEL2);
            wsprintf(temp, cString, j);
            MessageBox(temp, NULL, MB_OK);
            return;
        }
    }

    for (j = 0;j < nMaxRouter;j++)
    {
        if (TUPRouter[j].Client == i)
        {
//    wsprintf(temp,"已被CIC表引用，不能被删除");
//    MessageBox(temp,NULL,MB_OK);
            cString.LoadString(IDS_CLIENTDEL3);
            MessageBox(cString, NULL, MB_OK);
            return;
        }
    }

    for (j = 0;j < nMaxIsupRouter;j++)
    {
        if (ISUPRouter[j].Client == i)
        {
//    wsprintf(temp,"已被CIC表引用，不能被删除");
//    MessageBox(temp,NULL,MB_OK);
            cString.LoadString(IDS_CLIENTDEL3);
            MessageBox(cString, NULL, MB_OK);
            return;
        }
    }


    m_List_Client.DeleteAllItems();

    nMaxSs7Client--;

    for (j = i;j < nMaxSs7Client;j++)
        strcpy(cClient[j], cClient[j+1]);

    for (j = 0;j < nMaxSs7Client;j++)
    {
        m_List_Client.InsertItem(j, _itoa(j, temp, 10));
        m_List_Client.SetItemText(j, 1, cClient[j]);
    }
	OnKillfocusEDITCICDefault();//added by tlg for DS-9673 2012.05.22

}



void CShSS7ServerConfigDlg::OnBUTTONLinkSetAdd()
{
    char temp[100];
    CString cString;

    if (nMaxLinkSet == MAXLINKSET)
    {
//  wsprintf(temp,"最大链路组为%d组",MAXLINKSET);
        cString.LoadString(IDS_LINKSETADD1);
        wsprintf(temp, cString, MAXLINKSET);
        MessageBox(temp, NULL, MB_OK);
        return;
    }

    CLinkSet LinkSet;

    LinkSet.m_DefaultOpc = TRUE;

    if (LinkSet.DoModal() != IDOK)
        return;

    int nlink1 = LinkSet.m_Link1;

    int nlink2 = LinkSet.m_Link2;

    BOOL bDoubleLink = LinkSet.m_DoubleLink;



    int count;

    if (nlink1 >= nMaxSs7Pcm)
    {
//  wsprintf(temp,"错误：信令链路[%d]没有被配置",nlink1);
        cString.LoadString(IDS_LINKSETADD2);
        wsprintf(temp, cString, nlink1);
        MessageBox(temp, NULL, MB_OK);
        return;
    }

    if (Ss7PcmLinkInfo[nlink1].bUsed == 1)
    {
//  wsprintf(temp,"错误：信令链路[%d]已被设置为链路组成员",nlink1);
        cString.LoadString(IDS_LINKSETADD3);
        wsprintf(temp, cString, nlink1);
        MessageBox(temp, NULL, MB_OK);
        return;
    }

    Ss7PcmLinkInfo[nlink1].bUsed = 1;

    LinkSetInfo[nMaxLinkSet].PcmLink[0] = nlink1;

    if (bDoubleLink)
    {
        if (nlink2 >= nMaxSs7Pcm)
        {
            Ss7PcmLinkInfo[nlink1].bUsed = 0;
//   wsprintf(temp,"信令链路[%d]没有被配置",nlink2);
            cString.LoadString(IDS_LINKSETADD4);
            wsprintf(temp, cString, nlink2);
            MessageBox(temp, NULL, MB_OK);
            return;
        }

        if (nlink1 == nlink2)
        {
//   MessageBox("两条信令链路设置重复",NULL,MB_OK);
            cString.LoadString(IDS_LINKSETADD5);
            MessageBox(cString, NULL, MB_OK);
            Ss7PcmLinkInfo[nlink1].bUsed = 0;
            return;
        }

        if (Ss7PcmLinkInfo[nlink2].bUsed == 1)
        {
            Ss7PcmLinkInfo[nlink1].bUsed = 0;
//   wsprintf(temp,"错误：信令链路[%d]已被设置为链路组成员",nlink2);
            cString.LoadString(IDS_LINKSETADD6);
            wsprintf(temp, cString, nlink2);
            MessageBox(temp, NULL, MB_OK);
            return;
        }

        Ss7PcmLinkInfo[nlink2].bUsed = 1;

        LinkSetInfo[nMaxLinkSet].PcmLink[1] = nlink2;
        count = 2;
    }
    else
        count = 1;

    LinkSetInfo[nMaxLinkSet].PcmLinkCount = count;

    LinkSetInfo[nMaxLinkSet].bUsed = 0;

    LinkSetInfo[nMaxLinkSet].bDefaultOpc = LinkSet.m_DefaultOpc;

    if (!LinkSetInfo[nMaxLinkSet].bDefaultOpc)
    {
        wsprintf(LinkSetInfo[nMaxLinkSet].OPC, "%d.%d.%d", LinkSet.m_Opc1, LinkSet.m_Opc2, LinkSet.m_Opc3);
    }

    m_List_LinkSet.InsertItem(nMaxLinkSet, _itoa(nMaxLinkSet, temp, 10));

    if (count > 1)
        wsprintf(temp, "%d,%d", LinkSetInfo[nMaxLinkSet].PcmLink[0], LinkSetInfo[nMaxLinkSet].PcmLink[1]);
    else
        wsprintf(temp, "%d", LinkSetInfo[nMaxLinkSet].PcmLink[0]);

    m_List_LinkSet.SetItemText(nMaxLinkSet, 1, temp);

    cString.LoadString(IDS_LINKSETADD7);

    if (!LinkSetInfo[nMaxLinkSet].bDefaultOpc)
        m_List_LinkSet.SetItemText(nMaxLinkSet, 2, LinkSetInfo[nMaxLinkSet].OPC);
    else
        m_List_LinkSet.SetItemText(nMaxLinkSet, 2, cString);

    nMaxLinkSet++;
}

void CShSS7ServerConfigDlg::OnBUTTONLinkSetDel()
{
    CString cString;

    if (nMaxLinkSet == 0)return;

    int nFlags = LVNI_SELECTED;

    int cur = m_List_LinkSet.GetNextItem(-1, nFlags);

    if (cur == -1)
        return;

    if (cur != nMaxLinkSet - 1)
    {
//  wsprintf(temp,"错误：只能从最后一个链路组开始删除！");
//  MessageBox(temp,NULL,MB_OK);
        cString.LoadString(IDS_LINKSETDEL1);
        MessageBox(cString, NULL, MB_OK);
        return;
    }


    if (LinkSetInfo[cur].bUsed == 1)
    {
//  wsprintf(temp,"错误：该链路组已被引用，不能被删除！");
//  MessageBox(temp,NULL,MB_OK);
        cString.LoadString(IDS_LINKSETDEL2);
        MessageBox(cString, NULL, MB_OK);
        return;
    }

    if (LinkSetInfo[cur].PcmLinkCount > 1)
    {
        Ss7PcmLinkInfo[LinkSetInfo[cur].PcmLink[0]].bUsed = 0;
        Ss7PcmLinkInfo[LinkSetInfo[cur].PcmLink[1]].bUsed = 0;
    }
    else
        Ss7PcmLinkInfo[LinkSetInfo[cur].PcmLink[0]].bUsed = 0;

    nMaxLinkSet--;

    m_List_LinkSet.DeleteItem(nMaxLinkSet);
}



void CShSS7ServerConfigDlg::OnChangeEDITCICNum()
{
}

void CShSS7ServerConfigDlg::OnBUTTONCICAdd()
{
    CCicSet CicSet;
    CString cString;

    if (CicSet.DoModal() != IDOK)
        return;

    int ndpc, npcm, ip, lpcm;

    char temp[100];

    char str[100];

    ndpc = CicSet.m_Dpc;

    npcm = CicSet.m_CicPcm;

    ip   = CicSet.m_Ip;

    lpcm = CicSet.m_LocalPcm;

    if (ndpc >= nMaxDPC)
    {
//  wsprintf(temp,"错误：DPC[%d]没有配置,请检查",ndpc);
        cString.LoadString(IDS_CICADD1);
        wsprintf(temp, cString, ndpc);
        MessageBox(temp, NULL, MB_OK);
        return;
    }

    if (npcm + CicSet.m_PcmNum > 127 || npcm < 0)
    {
//  wsprintf(temp,"错误：CIC_PCM[%d]超出范围0..127,请检查",npcm);
        cString.LoadString(IDS_CICADD2);
        wsprintf(temp, cString, npcm);
        MessageBox(temp, NULL, MB_OK);
        return;
    }

    if (ip >= nMaxSs7Client)
    {
//  wsprintf(temp,"错误：客户端IP[%d]没有配置,请检查",ip);
        cString.LoadString(IDS_CICADD3);
        wsprintf(temp, cString, ip);
        MessageBox(temp, NULL, MB_OK);
        return;
    }


//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    /* for(int i=0;i<nMaxRouter;i++)
     {
      if(TUPRouter[i].nDPC ==ndpc&&TUPRouter[i].nCIC_PCM==npcm)
      {
    //   wsprintf(temp,"错误：DPC[%d]:CIC_PCM[%d]已配置,请检查",ndpc,npcm);
       cString.LoadString(IDS_CICADD4);
       wsprintf(temp,cString,ndpc,npcm);
       MessageBox(temp,NULL,MB_OK);
       return;
      }
      if(TUPRouter[i].Client ==ip&&TUPRouter[i].nLocalPCM ==lpcm )
      {
    //   wsprintf(temp,"错误：IP[%d]:PCM[%d]已分配,请检查",ip,lpcm);
       cString.LoadString(IDS_CICADD5);
       wsprintf(temp,cString,ip,lpcm);
       MessageBox(temp,NULL,MB_OK);
       return;
      }
     }

     int j;
     for(i=0;i<nMaxRouter;i++)
     {
      if(TUPRouter[i].nDPC >ndpc)
       break;
      if(TUPRouter[i].nDPC ==ndpc)
       if(TUPRouter[i].nCIC_PCM >npcm)
        break;
     }
     for(j=nMaxRouter;j>i;j--)
     {
      TUPRouter[j].Client =TUPRouter[j-1].Client ;
      TUPRouter[j].nCIC_PCM =TUPRouter[j-1].nCIC_PCM ;
      TUPRouter[j].nDPC  =TUPRouter[j-1].nDPC ;
      TUPRouter[j].nLocalPCM =TUPRouter[j-1].nLocalPCM ;
     }

     TUPRouter[i].Client=ip;
     TUPRouter[i].nLocalPCM =lpcm;
     TUPRouter[i].nDPC  =ndpc;
     TUPRouter[i].nCIC_PCM  =npcm;

     nMaxRouter++;
     UpdateCICList();
     */
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    if (CicSet.m_PcmNum < 1) return;

    TUPROUTER * pStartRouter;

    int * pnMax;

    switch (m_tabCIC.GetCurSel())
    {
    case 0:
        pnMax = &nMaxRouter;
        pStartRouter = &TUPRouter[0];
        break;
    case 1:
        pnMax = &nMaxIsupRouter;
        pStartRouter = &ISUPRouter[0];
        break;
    }

    do
    {
        for (int i = 0; i < *pnMax; i++)
        {
            if (pStartRouter[i].nDPC == ndpc && pStartRouter[i].nCIC_PCM == npcm)
            {
//    wsprintf(temp,"错误：DPC[%d]:CIC_PCM[%d]已配置,请检查",ndpc,npcm);
                cString.LoadString(IDS_CICADD4);
                wsprintf(temp, cString, ndpc, npcm);
                MessageBox(temp, NULL, MB_OK);
                return;
            }
        }

        for (i = 0;i < nMaxRouter;i++)
        {
            if (TUPRouter[i].Client == ip && TUPRouter[i].nLocalPCM == lpcm)
            {
//    wsprintf(temp,"错误：IP[%d]:PCM[%d]已分配,请检查",ip,lpcm);
                cString.LoadString(IDS_CICADD5);
                wsprintf(str, "[TUPRouter]\n =IP[%d]:PCM[%d]", ip, lpcm);
                wsprintf(temp, cString, str);
                MessageBox(temp, NULL, MB_OK);
                return;
            }
        }

        for (i = 0;i < nMaxIsupRouter;i++)
        {
            if (ISUPRouter[i].Client == ip && ISUPRouter[i].nLocalPCM == lpcm)
            {
//    wsprintf(temp,"错误：IP[%d]:PCM[%d]已分配,请检查",ip,lpcm);
                cString.LoadString(IDS_CICADD5);
                wsprintf(str, "[ISUPRouter]\n =IP[%d]:PCM[%d]", ip, lpcm);
                wsprintf(temp, cString, str);
                MessageBox(temp, NULL, MB_OK);
                return;
            }
        }

        int j;

        for (i = 0;i < (*pnMax);i++)
        {
            if ((pStartRouter + i)->nDPC > ndpc)
                break;

            if ((pStartRouter + i)->nDPC == ndpc)
                if ((pStartRouter + i)->nCIC_PCM > npcm)
                    break;
        }

        for (j = (*pnMax);j > i;j--)
        {
            (pStartRouter + j)->Client = (pStartRouter + j - 1)->Client ;
            (pStartRouter + j)->nCIC_PCM = (pStartRouter + j - 1)->nCIC_PCM ;
            (pStartRouter + j)->nDPC  = (pStartRouter + j - 1)->nDPC ;
            (pStartRouter + j)->nLocalPCM = (pStartRouter + j - 1)->nLocalPCM ;
        }

        (pStartRouter + i)->Client = ip;
        (pStartRouter + i)->nLocalPCM = lpcm;
        (pStartRouter + i)->nDPC  = ndpc;
        (pStartRouter + i)->nCIC_PCM  = npcm;

        (*pnMax)++;

        OnSelchangeCicTab(NULL, NULL);

        CicSet.m_PcmNum--;
        npcm++;
        lpcm++;
    }
    while (CicSet.m_PcmNum > 0);

//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
}

void CShSS7ServerConfigDlg::UpdateCICList()
{
    int i;
    char temp[100];
    m_List_CIC_PCM.DeleteAllItems();

    for (i = 0;i < nMaxRouter;i++)
    {
        m_List_CIC_PCM.InsertItem(i, _itoa(i, temp, 10));
        m_List_CIC_PCM.SetItemText(i, 1, _itoa(TUPRouter[i].nDPC, temp, 10));
        m_List_CIC_PCM.SetItemText(i, 2,  _itoa(TUPRouter[i].nCIC_PCM , temp, 10));
        wsprintf(temp, "%d-%d", TUPRouter[i].nCIC_PCM*32, TUPRouter[i].nCIC_PCM*32 + 31);
        m_List_CIC_PCM.SetItemText(i, 3,  temp);
        wsprintf(temp, "IP[%d]:PCM[%d]", TUPRouter[i].Client, TUPRouter[i].nLocalPCM);
        m_List_CIC_PCM.SetItemText(i, 4,  temp);
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
        m_List_CIC_PCM.SetItemText(i, 5, DPCInfo[TUPRouter[i].nDPC].UP_DPC);

        if (_tcscmp(DPCInfo[TUPRouter[i].nDPC].UP_DPC, DPCInfo[TUPRouter[i].nDPC].DPC) == 0)
        {
            LoadString(AfxGetResourceHandle(), IDS_NONE, temp, 100);
            m_List_CIC_PCM.SetItemText(i, 6, temp);
        }
        else
			//+++start+++ modified by fw for SC-4543, 路由表中信令转接点编码显示有误, 2010.8.20
//             m_List_CIC_PCM.SetItemText(i, 6, DPCInfo[TUPRouter[i].nDPC].DPC);
            m_List_CIC_PCM.SetItemText(i, 6, DPCInfo[GetLocalPcmDPCIndex(TUPRouter[i].nLocalPCM)].DPC);
			//+++end+++ modified by fw for SC-4543, 路由表中信令转接点编码显示有误, 2010.8.20

//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    }

//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
// SetDlgItemInt(IDC_EDIT_CIC_Default,DefaultRouter,FALSE);
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    m_DefaultTup = DefaultRouter;

    CString caption;

    caption.LoadString(IDS_DEFAULT_TUP_IP);

    GetDlgItem(IDC_STATIC_SS7C23)->SetWindowText(caption);

    UpdateData(FALSE);

//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
}

void CShSS7ServerConfigDlg::OnBUTTONCICEdit()
{
    CString cString;
    int nFlags = LVNI_SELECTED;
    int num = m_List_CIC_PCM.GetNextItem(-1, nFlags);

    if (num == -1)
        return;

//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//  CCicSet CicSet;
//  CicSet.m_Dpc = TUPRouter[num].nDPC;
//  CicSet.m_CicPcm = TUPRouter[num].nCIC_PCM;
//  CicSet.m_Ip = TUPRouter[num].Client;
//  CicSet.m_LocalPcm = TUPRouter[num].nLocalPCM;
//  CicSet.m_Cic1 = TUPRouter[num].nCIC_PCM * 32;
//  CicSet.m_Cic2 = TUPRouter[num].nCIC_PCM * 32 + 31;
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    TUPROUTER * pRouter, * pStartRouter;

    int nMax;

    switch (m_tabCIC.GetCurSel())
    {
    case 0:
        nMax = nMaxRouter;
        pRouter = &TUPRouter[num];
        pStartRouter = &TUPRouter[0];
        break;
    case 1:
        nMax = nMaxIsupRouter;
        pRouter = &ISUPRouter[num];
        pStartRouter = &ISUPRouter[0];
        break;
    }

    CCicSet CicSet;

    CicSet.m_Dpc = pRouter->nDPC;
    CicSet.m_CicPcm = pRouter->nCIC_PCM;
    CicSet.m_Ip = pRouter->Client;
    CicSet.m_LocalPcm = pRouter->nLocalPCM;
    CicSet.m_Cic1 = pRouter->nCIC_PCM * 32;
    CicSet.m_Cic2 = pRouter->nCIC_PCM * 32 + 31;

    CicSet.m_PcmNum = 0;
//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17

    if (CicSet.DoModal() != IDOK)
        return;


    int ndpc, npcm, ip, lpcm;

    ndpc = CicSet.m_Dpc;

    npcm = CicSet.m_CicPcm;

    ip   = CicSet.m_Ip;

    lpcm = CicSet.m_LocalPcm;

    char temp[100];

    char str[100];

    int j;

    if (ndpc >= nMaxDPC)
    {
//  wsprintf(temp,"错误：DPC[%d]没有配置,请检查",ndpc);
        cString.LoadString(IDS_CICADD1);
        wsprintf(temp, cString, ndpc);
        MessageBox(temp, NULL, MB_OK);
        return;
    }

    if (npcm > 127 || npcm < 0)
    {
//  wsprintf(temp,"错误：CIC_PCM[%d]超出范围0..127,请检查",npcm);
        cString.LoadString(IDS_CICADD2);
        wsprintf(temp, cString, npcm);
        MessageBox(temp, NULL, MB_OK);
        return;
    }

    if (ip >= nMaxSs7Client)
    {
//  wsprintf(temp,"错误：客户端IP[%d]没有配置,请检查",ip);
        cString.LoadString(IDS_CICADD3);
        wsprintf(temp, cString, ip);
        MessageBox(temp, NULL, MB_OK);
        return;
    }

//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    /* for(j=0;j<nMaxRouter;j++)
     {
      if(j==num)continue;
      if(TUPRouter[j].nDPC==ndpc&&TUPRouter[j].nCIC_PCM ==npcm )
      {
    //   wsprintf(temp,"错误：DPC[%d]:CIC_PCM[%d]已配置,请检查",ndpc,npcm);
       cString.LoadString(IDS_CICADD4);
       wsprintf(temp,cString,ndpc,npcm);
       MessageBox(temp,NULL,MB_OK);
       return;
      }
      if(TUPRouter[j].Client ==ip&&TUPRouter[j].nLocalPCM ==lpcm )
      {
    //   wsprintf(temp,"错误：IP[%d]:PCM[%d]已分配,请检查",ip,lpcm);
       cString.LoadString(IDS_CICADD5);
       wsprintf(temp,cString,ip,lpcm);
       MessageBox(temp,NULL,MB_OK);
       return;
      }
     }

     for(j=num;j<nMaxRouter-1;j++)
      {
       TUPRouter[j].Client =TUPRouter[j+1].Client ;
       TUPRouter[j].nCIC_PCM =TUPRouter[j+1].nCIC_PCM ;
       TUPRouter[j].nDPC  =TUPRouter[j+1].nDPC ;
       TUPRouter[j].nLocalPCM =TUPRouter[j+1].nLocalPCM ;
      }

     for(int i=0;i<nMaxRouter-1;i++)
     {
      if(TUPRouter[i].nDPC >ndpc)
       break;
      if(TUPRouter[i].nDPC ==ndpc)
       if(TUPRouter[i].nCIC_PCM >npcm)
        break;
     }

     for(j=nMaxRouter-1;j>i;j--)
     {
      TUPRouter[j].Client =TUPRouter[j-1].Client ;
      TUPRouter[j].nCIC_PCM =TUPRouter[j-1].nCIC_PCM ;
      TUPRouter[j].nDPC  =TUPRouter[j-1].nDPC ;
      TUPRouter[j].nLocalPCM =TUPRouter[j-1].nLocalPCM ;
     }

     TUPRouter[i].Client=ip;
     TUPRouter[i].nLocalPCM =lpcm;
     TUPRouter[i].nDPC  =ndpc;
     TUPRouter[i].nCIC_PCM  =npcm;

     UpdateCICList();
    */
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    for (int i = 0; i < nMax; i++)
    {
        if (i == num) continue;

        if (pStartRouter[i].nDPC == ndpc && pStartRouter[i].nCIC_PCM == npcm)
        {
//   wsprintf(temp,"错误：DPC[%d]:CIC_PCM[%d]已配置,请检查",ndpc,npcm);
            cString.LoadString(IDS_CICADD4);
            wsprintf(temp, cString, ndpc, npcm);
            MessageBox(temp, NULL, MB_OK);
            return;
        }
    }

    for (i = 0;i < nMaxRouter;i++)
    {
        if ((i == num) && (m_tabCIC.GetCurSel() == 0)) continue;

        if (TUPRouter[i].Client == ip && TUPRouter[i].nLocalPCM == lpcm)
        {
//   wsprintf(temp,"错误：IP[%d]:PCM[%d]已分配,请检查",ip,lpcm);
            cString.LoadString(IDS_CICADD5);
            wsprintf(str, "[TUPRouter]\n =IP[%d]:PCM[%d]", ip, lpcm);
            wsprintf(temp, cString, str);
            MessageBox(temp, NULL, MB_OK);
            return;
        }
    }

    for (i = 0;i < nMaxIsupRouter;i++)
    {
        if ((i == num) && (m_tabCIC.GetCurSel() == 1)) continue;

        if (ISUPRouter[i].Client == ip && ISUPRouter[i].nLocalPCM == lpcm)
        {
//   wsprintf(temp,"错误：IP[%d]:PCM[%d]已分配,请检查",ip,lpcm);
            cString.LoadString(IDS_CICADD5);
            wsprintf(str, "[ISUPRouter]\n =IP[%d]:PCM[%d]", ip, lpcm);
            wsprintf(temp, cString, str);
            MessageBox(temp, NULL, MB_OK);
            return;
        }
    }

#if 0
    for (j = num;j < nMax - 1;j++)
    {
        (pStartRouter + j)->Client = (pStartRouter + j + 1)->Client ;
        (pStartRouter + j)->nCIC_PCM = (pStartRouter + j + 1)->nCIC_PCM ;
        (pStartRouter + j)->nDPC  = (pStartRouter + j + 1)->nDPC ;
        (pStartRouter + j)->nLocalPCM = (pStartRouter + j + 1)->nLocalPCM ;
    }

    for (i = 0;i < nMax - 1;i++)
    {
        if ((pStartRouter + i)->nDPC > ndpc)
            break;

        if ((pStartRouter + i)->nDPC == ndpc)
            if ((pStartRouter + i)->nCIC_PCM > npcm)
                break;
    }

    for (j = nMaxRouter - 1;j > i;j--)
    {
        (pStartRouter + j)->Client = (pStartRouter + j - 1)->Client ;
        (pStartRouter + j)->nCIC_PCM = (pStartRouter + j - 1)->nCIC_PCM ;
        (pStartRouter + j)->nDPC  = (pStartRouter + j - 1)->nDPC ;
        (pStartRouter + j)->nLocalPCM = (pStartRouter + j - 1)->nLocalPCM ;
    }
#endif
	i = num;
    (pStartRouter + i)->Client = ip;
    (pStartRouter + i)->nLocalPCM = lpcm;
    (pStartRouter + i)->nDPC  = ndpc;
    (pStartRouter + i)->nCIC_PCM  = npcm;

    OnSelchangeCicTab(NULL, NULL);
//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
}

void CShSS7ServerConfigDlg::OnBUTTONCICDel()
{
    int j;
    int nFlags = LVNI_SELECTED;
    int num = m_List_CIC_PCM.GetNextItem(-1, nFlags);

    if (num == -1)
        return;

//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    /* if(nMaxRouter==0)return;
     for(j=num;j<nMaxRouter;j++)
     {
      TUPRouter[j].Client =TUPRouter[j+1].Client;
      TUPRouter[j].nCIC_PCM =TUPRouter[j+1].nCIC_PCM ;
      TUPRouter[j].nDPC =TUPRouter[j+1].nDPC ;
      TUPRouter[j].nLocalPCM  =TUPRouter[j+1].nLocalPCM ;
     }
     nMaxRouter--;

     UpdateCICList();
    */
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    TUPROUTER * pStartRouter;

    int * pnMax;

    switch (m_tabCIC.GetCurSel())
    {
    case 0:
        pnMax = &nMaxRouter;
        pStartRouter = &TUPRouter[0];
        break;
    case 1:
        pnMax = &nMaxIsupRouter;
        pStartRouter = &ISUPRouter[0];
        break;
    }

    if (*pnMax == 0)return;

    for (j = num;j < *pnMax - 1;j++)
    {
        (pStartRouter + j)->Client = (pStartRouter + j + 1)->Client;
        (pStartRouter + j)->nCIC_PCM = (pStartRouter + j + 1)->nCIC_PCM ;
        (pStartRouter + j)->nDPC  = (pStartRouter + j + 1)->nDPC ;
        (pStartRouter + j)->nLocalPCM = (pStartRouter + j + 1)->nLocalPCM ;
    }

    (*pnMax)--;

    OnSelchangeCicTab(NULL, NULL);
//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
}

void CShSS7ServerConfigDlg::OnBUTTONOpen()
{
    CString cString;

    cString.LoadString(IDS_OPEN1);
    CFileDialog cf(1, NULL, NULL, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, cString, NULL);
// CFileDialog cf(1,NULL,NULL,OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT,"配置文件(*.ini)|*.ini|所有(*.*)|*.*|",NULL);
    cf.m_ofn.lpstrInitialDir = cCurrentPath;

    if (cf.DoModal() == IDOK)
    {
        strcpy(Currentfilename, cf.GetPathName());
        ReadSS7ServerConfig(Currentfilename);
        checkReadInfo();
        UpdateList();
//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//  UpdateCICList();
//  UpdateISUPCICList();
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
        OnSelchangeCicTab(NULL, NULL);
//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
        UpdateComboData();
        char temp[200];
        cString.LoadString(IDS_INIT1);
        wsprintf(temp, cString, Currentfilename);
//  strcpy(temp,"七号信令服务器配置程序-[");
//  strcat(temp,Currentfilename);
//  strcat(temp,"]");
        SetWindowText(temp) ;

        UpdateData(TRUE);
    }
}

bool  CShSS7ServerConfigDlg::WriteSs7ServerConfig(char *wfilename)
{
    //将配置文件清空
    FILE *file;
    file = fopen(Currentfilename, "w+t");
    fclose(file);

    UpdateData(TRUE);
    //下面开始把各配置项写入配置文件
    char str1[30], tempstr[80];
    int i;

    LPCTSTR lpSec = "Ss7SystemConfig";
    WritePrivateProfileString(lpSec, "OPC", OPC, wfilename);
    WritePrivateProfileString(lpSec, "ServerIP", ServerIP, wfilename);

    if (SecondServerIP[0] != 0)
        WritePrivateProfileString(lpSec, "SecondServerIP", SecondServerIP, wfilename);

    WritePrivateProfileString(lpSec, "Port", "5150", wfilename);

    if (m_bAutoGetOpcDpc) wsprintf(tempstr, "1");
    else    wsprintf(tempstr, "0");

	WritePrivateProfileString(lpSec, "AutoGetDPCOPC", tempstr , wfilename);

//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
// i = GetDlgItemInt(IDC_EDIT_SP_Code,NULL,FALSE);
// wsprintf(str1,"SpCodeLen");
// if (i != 14)  i = 24;
// wsprintf(tempstr,"%d",i);
// WritePrivateProfileString(lpSec,str1,tempstr,wfilename);
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    m_cmbSPCode.GetWindowText(tempstr, 40);

    WritePrivateProfileString(lpSec, "SpCodeLen", tempstr, wfilename);

//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17

    wsprintf(str1, "SendSNT");

    if (m_SendSNT) wsprintf(tempstr, "1");
    else    wsprintf(tempstr, "0");

    WritePrivateProfileString(lpSec, str1, tempstr, wfilename);


    lpSec = "Ss7ClientInfo";

    WritePrivateProfileString(lpSec, "MaxSs7Client", _itoa(nMaxSs7Client, tempstr, 10), wfilename);

    for (i = 0;i < nMaxSs7Client;i++)
    {
        wsprintf(str1, "IP[%d]", i);
        WritePrivateProfileString(lpSec, str1, cClient[i], wfilename);
    }


    lpSec = "Ss7PcmLinkInfo";

    WritePrivateProfileString(lpSec, "MaxSs7Pcm", _itoa(nMaxSs7Pcm, tempstr, 10), wfilename);

    for (i = 0;i < nMaxSs7Pcm;i++)
    {
        wsprintf(str1, "Ss7PcmLink[%d]", i);
        wsprintf(tempstr, "IP[%d],LocalPCM[%d]", Ss7PcmLinkInfo[i].Client, Ss7PcmLinkInfo[i].nLocalPCM);
        WritePrivateProfileString(lpSec, str1, tempstr, wfilename);
        GetPrivateProfileString(lpSec, str1, "", tempstr, 30, wfilename);
    }

    lpSec = "LinkSetInfo";

    WritePrivateProfileString(lpSec, "MaxLinkSet", _itoa(nMaxLinkSet, tempstr, 10), wfilename);

    for (i = 0;i < nMaxLinkSet;i++)
    {
        wsprintf(str1, "LinkSet[%d]", i);

        if (LinkSetInfo[i].PcmLinkCount > 1)
            wsprintf(tempstr, "Ss7PcmLink[%d]+Ss7PcmLink[%d]", LinkSetInfo[i].PcmLink[0], LinkSetInfo[i].PcmLink[1]);
        else
            wsprintf(tempstr, "Ss7PcmLink[%d]", LinkSetInfo[i].PcmLink[0]);


		if (!LinkSetInfo[i].bDefaultOpc)
        {
			wsprintf(tempstr, "%s,%s", tempstr, LinkSetInfo[i].OPC);
		}

        WritePrivateProfileString(lpSec, str1, tempstr, wfilename);
    }

    lpSec = "DPCInfo";

    WritePrivateProfileString(lpSec, "MaxDPC", _itoa(nMaxDPC, tempstr, 10), wfilename);

    for (i = 0;i < nMaxDPC;i++)
    {
        wsprintf(str1, "DPC[%d]", i);

        char tempResult[30], temp[10];

		strcpy(tempResult, DPCInfo[i].DPC);

		strcat(tempResult, ",");
        wsprintf(temp, "LinkSet[%d]", DPCInfo[i].nLinkSet);
        strcat(tempResult, temp);
        WritePrivateProfileString(lpSec, str1, tempResult, wfilename);
    }

//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    BOOL bStraight = TRUE;

    for (i = 0;i < nMaxDPC;i++)
        if (_tcscmp(DPCInfo[i].DPC, DPCInfo[i].UP_DPC) != 0)
        {
            bStraight = FALSE;
            break;
        }

    if (!bStraight)
    {
        lpSec = "UP_DPCInfo";
        WritePrivateProfileString(lpSec, "MaxUP_DPC", _itoa(nMaxDPC, tempstr, 10), wfilename);

        for (i = 0;i < nMaxDPC;i++)
        {
            wsprintf(str1, "UP_DPC[%d]", i);
            wsprintf(tempstr, "%s,LinkSet[%d]", DPCInfo[i].UP_DPC, DPCInfo[i].nLinkSet);
            WritePrivateProfileString(lpSec, str1, tempstr, wfilename);
        }

        lpSec = "Ss7SystemConfig";

        WritePrivateProfileString(lpSec, "ConfigMtp3AsSTP", _itoa(0, tempstr, 10), wfilename);
    }

//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17

    lpSec = "TUPRouter";

    if (DefaultRouter >= 0)
        WritePrivateProfileString(lpSec, "DefaultTupRouterClientIpId", _itoa(DefaultRouter, tempstr, 10), wfilename);

    for (i = 0;i < nMaxRouter;i++)
    {
//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//   wsprintf(str1,"DPC[%d]:CIC_PCM[%d]",TUPRouter[i].nDPC,TUPRouter[i].nCIC_PCM );
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
        if (bStraight)
            wsprintf(str1, "DPC[%d]:CIC_PCM[%d]", TUPRouter[i].nDPC, TUPRouter[i].nCIC_PCM);
        else
            wsprintf(str1, "UP_DPC[%d]:CIC_PCM[%d]", TUPRouter[i].nDPC, TUPRouter[i].nCIC_PCM);

//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
        wsprintf(tempstr, "IP[%d],LocalPCM[%d]", TUPRouter[i].Client, TUPRouter[i].nLocalPCM);

        WritePrivateProfileString(lpSec, str1, tempstr, wfilename);
    }

    lpSec = "ISUPRouter";

    if (DefaultIsupRouter >= 0)
        WritePrivateProfileString(lpSec, "DefaultIsupRouterClientIpId", _itoa(DefaultIsupRouter, tempstr, 10), wfilename);

    for (i = 0;i < nMaxIsupRouter;i++)
    {
//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//   wsprintf(str1,"DPC[%d]:CIC_PCM[%d]",ISUPRouter[i].nDPC,ISUPRouter[i].nCIC_PCM );
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
        if (bStraight)
            wsprintf(str1, "DPC[%d]:CIC_PCM[%d]", ISUPRouter[i].nDPC, ISUPRouter[i].nCIC_PCM);
        else
            wsprintf(str1, "UP_DPC[%d]:CIC_PCM[%d]", ISUPRouter[i].nDPC, ISUPRouter[i].nCIC_PCM);

//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
        wsprintf(tempstr, "IP[%d],LocalPCM[%d]", ISUPRouter[i].Client, ISUPRouter[i].nLocalPCM);

        WritePrivateProfileString(lpSec, str1, tempstr, wfilename);
    }

    lpSec = "Monitor";
    if (m_loadcti)nloadcti = 1;else nloadcti = 0;

    WritePrivateProfileString(lpSec, "ConfigAsGateway", _itoa(nloadcti, tempstr, 10), wfilename);

    WritePrivateProfileString(lpSec, "RcvMsuListMaxItem", "2000", wfilename);

    WritePrivateProfileString(lpSec, "TxMsuListMaxItem", "2000", wfilename);

    return true;
}

void CShSS7ServerConfigDlg::UpdateList()
{
    char temp[100];
    CString cString;

    m_List_Client.DeleteAllItems();

    for (int i = 0; i < nMaxSs7Client; i++)
    {
        m_List_Client.InsertItem(i, _itoa(i, temp, 10));
        m_List_Client.SetItemText(i, 1, cClient[i]);
    }

    m_List_DPC.DeleteAllItems();

    for (i = 0; i < nMaxDPC; i++)
    {
        m_List_DPC.InsertItem(i, _itoa(i, temp, 10));
//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//  m_List_DPC.SetItemText( i, 1, DPCInfo[i].DPC );
//  m_List_DPC.SetItemText( i, 2,_itoa(DPCInfo[i].nLinkSet,temp,10));
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17

        if (_tcscmp(DPCInfo[i].DPC, DPCInfo[i].UP_DPC) == 0)
        {
            LoadString(AfxGetResourceHandle(), IDS_DIRECT_CONN, temp, 100);
            m_List_DPC.SetItemText(i, 1, temp);
            m_List_DPC.SetItemText(i, 2, DPCInfo[i].DPC);
        }
        else
        {
            m_List_DPC.SetItemText(i, 1, DPCInfo[i].DPC);
            m_List_DPC.SetItemText(i, 2, DPCInfo[i].UP_DPC);
        }

        m_List_DPC.SetItemText(i, 3, _itoa(DPCInfo[i].nLinkSet, temp, 10));

//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    }

    m_List_LinkSet.DeleteAllItems();

    cString.LoadString(IDS_LINKSETADD7);

    for (i = 0;i < nMaxLinkSet;i++)
    {
        m_List_LinkSet.InsertItem(i, _itoa(i, temp, 10));

        if (LinkSetInfo[i].PcmLinkCount > 1)
            wsprintf(temp, "%d,%d", LinkSetInfo[i].PcmLink[0], LinkSetInfo[i].PcmLink[1]);
        else
            wsprintf(temp, "%d", LinkSetInfo[i].PcmLink[0]);

        m_List_LinkSet.SetItemText(i, 1, temp);

        if (!LinkSetInfo[i].bDefaultOpc)
            m_List_LinkSet.SetItemText(i, 2, LinkSetInfo[i].OPC);
        else
            m_List_LinkSet.SetItemText(i, 2, cString);
    }

    m_List_SS7Link.DeleteAllItems();

    for (i = 0; i < nMaxSs7Pcm; i++)
    {
        m_List_SS7Link.InsertItem(i, _itoa(i, temp, 10));
        wsprintf(temp, "IP[%d]:PCM[%d]", Ss7PcmLinkInfo[i].Client, Ss7PcmLinkInfo[i].nLocalPCM);
        m_List_SS7Link.SetItemText(i, 1, temp);
    }

    initSystemConfig();

    if (nloadcti == 1)
        m_LoadCTI.SetCheck(IDC_CHECK_LoadCTI) ;
    else
        m_LoadCTI.SetCheck(0) ;

    UpdateData(TRUE);
}


void CShSS7ServerConfigDlg::OnBUTTONSave()
{
    char temp[200];
    CString cString;

    if (Currentfilename[0] == 0)
    {
        cString.LoadString(IDS_OPEN1);
        CFileDialog cf(0, "ini", NULL, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, cString, NULL);
//  CFileDialog cf(0,NULL,NULL,OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT,cString,NULL);
//  CFileDialog cf(0,NULL,NULL,OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT,"配置文件(*.ini)|*.ini||",NULL);
        cf.m_ofn.lpstrInitialDir = cCurrentPath;
        cString.LoadString(IDS_SAVE1);
        cf.m_ofn.lpstrTitle = cString;
//  cf.m_ofn.lpstrTitle ="保存为" ;

        if (cf.DoModal() == IDOK)
        {
            strcpy(Currentfilename, cf.GetPathName());

            if (strchr(Currentfilename, '.') == NULL)
                strcat(Currentfilename, ".ini");

            cString.LoadString(IDS_INIT1);

            wsprintf(temp, cString, Currentfilename);

//   strcpy(temp,"七号信令服务器配置程序-[");
//   strcat(temp,Currentfilename);
//   strcat(temp,"]");
            SetWindowText(temp) ;

            UpdateData(TRUE);
        }
        else
            return;
    }

    GetDlgItemText(IDC_EDIT_OPC_Edit1, OPC, 4);

    if (OPC[0] == 0)
    {
        cString.LoadString(IDS_SAVE2);
        MessageBox(cString, NULL, MB_OK);
//  MessageBox("请设置完整OPC",NULL,MB_OK);
        return;
    }

    GetDlgItemText(IDC_EDIT_OPC_Edit2, temp, 4);

    if (temp[0] == 0)
    {
        cString.LoadString(IDS_SAVE2);
        MessageBox(cString, NULL, MB_OK);
//  MessageBox("请设置完整OPC",NULL,MB_OK);
        return;
    }

    strcat(OPC, ".");

    strcat(OPC, temp);

    GetDlgItemText(IDC_EDIT_OPC_Edit3, temp, 4);

    if (temp[0] == 0)
    {
        cString.LoadString(IDS_SAVE2);
        MessageBox(cString, NULL, MB_OK);
//  MessageBox("请设置完整OPC",NULL,MB_OK);
        return;
    }

    strcat(OPC, ".");

    strcat(OPC, temp);
    GetDlgItemText(IDC_IPADDRESS_Server1IP, ServerIP, 20);

    if (ServerIP[0] == 0 || ServerIP[0] == '0')
    {
        SetDlgItemText(IDC_IPADDRESS_Server1IP, "127.0.0.1");
        cString.LoadString(IDS_SAVE4);
        MessageBox(cString, NULL, MB_OK);
//  MessageBox("请设置服务器1地址",NULL,MB_OK);
        return;
    }

    GetDlgItemText(IDC_IPADDRESS_Server2IP, SecondServerIP, 20);

    if (strcmp(SecondServerIP, "0.0.0.0") == 0)SecondServerIP[0] = 0;

//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
// DefaultRouter=GetDlgItemInt(IDC_EDIT_CIC_Default,NULL,FALSE);
// DefaultIsupRouter=GetDlgItemInt(IDC_EDIT_ISUP_Default,NULL,FALSE);
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    UpdateData(TRUE);

    switch (m_tabCIC.GetCurSel())
    {
    case 0: DefaultRouter  = m_DefaultTup;break;
    case 1: DefaultIsupRouter = m_DefaultTup;break;
    }

//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    WriteSs7ServerConfig(Currentfilename);

    char temp1[200];

    cString.LoadString(IDS_SAVE5);

    wsprintf(temp1, cString, Currentfilename);

// strcpy(temp1,"成功保存到");
// strcat(temp1,Currentfilename);
    MessageBox(temp1, NULL, MB_OK);
}

void CShSS7ServerConfigDlg::initsys()
{
    CString cString;

    nMaxSs7Client = 1;
    nMaxSs7Pcm = 1;
    nMaxLinkSet = 1;
    nMaxDPC = 1;
    nMaxRouter = 1;
    nMaxIsupRouter = 0;
    DefaultIsupRouter = -1;

    strcpy(DPCInfo[0].DPC, "9.9.9");
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    strcpy(DPCInfo[0].UP_DPC, "9.9.9");
//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    DPCInfo[0].nLinkSet = 0;

    TUPRouter[0].Client = 0;
    TUPRouter[0].nCIC_PCM = 0;
    TUPRouter[0].nDPC = 0;
    TUPRouter[0].nLocalPCM = 0;

    LinkSetInfo[0].PcmLinkCount = 1;
    LinkSetInfo[0].PcmLink[0] = 0;
    LinkSetInfo[0].bDefaultOpc = TRUE;

    Ss7PcmLinkInfo[0].Client = 0;
    Ss7PcmLinkInfo[0].nLocalPCM = 0;

    DefaultRouter = -1;
    Port = 5150;
    nloadcti = 0;
    m_LoadCTI.SetCheck(0);
    strcpy(OPC, "1.2.3");
    strcpy(ServerIP, "127.0.0.1");
    strcpy(SecondServerIP, "");
    strcpy(cClient[0], "127.0.0.1");
    strcpy(Currentfilename, "");

    for (int i = 0;i < MAXSS7PCM;i++)
        Ss7PcmLinkInfo[i].bUsed = 0;

    for (i = 0;i < MAXLINKSET;i++)
        LinkSetInfo[i].bUsed = 0;

// strcpy(temp,"七号信令服务器配置程序-[No File]");
    cString.LoadString(IDS_INITSYS1);

    SetWindowText(cString) ;

// SetWindowText(temp) ;
    m_SendSNT = 0;
	m_bAutoGetOpcDpc=FALSE;
//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
// m_SpCode = 24;
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    m_cmbSPCode.SetCurSel(0);

//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    UpdateData(FALSE);

}

void CShSS7ServerConfigDlg::OnBUTTONSaveAs()
{
    CString cString;
    cString.LoadString(IDS_OPEN1);
// CFileDialog cf(0,NULL,NULL,OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT,"配置文件(*.ini)|*.ini||",NULL);
    CFileDialog cf(0, "ini", NULL, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, cString, NULL);
    cf.m_ofn.lpstrInitialDir = cCurrentPath;

    if (cf.DoModal() == IDOK)
    {
        strcpy(Currentfilename, cf.GetPathName());

        if (strchr(Currentfilename, '.') == NULL)
            strcat(Currentfilename, ".ini");

        char temp[200];

        cString.LoadString(IDS_INIT1);

        wsprintf(temp, cString, Currentfilename);

//  strcpy(temp,"七号信令服务器配置程序-[");
//  strcat(temp,Currentfilename);
//  strcat(temp,"]");
        SetWindowText(temp) ;

        UpdateData(TRUE);
    }
    else
        return;

    OnBUTTONSave();
}

void CShSS7ServerConfigDlg::checkReadInfo()
{
    int i, j;

    for (i = 0;i < MAXSS7PCM;i++)
        Ss7PcmLinkInfo[i].bUsed = 0;

    for (i = 0;i < nMaxSs7Pcm;i++)
    {
        if (Ss7PcmLinkInfo[i].Client < nMaxSs7Client) continue;

        nMaxSs7Pcm = i;

        break;
    }

    for (i = 0;i < MAXLINKSET;i++)
        LinkSetInfo[i].bUsed = 0;

    //检查是否存在没有定义的信令链路
    for (i = 0;i < nMaxLinkSet;i++)
    {
        if (LinkSetInfo[i].PcmLinkCount > 0)
        {
            if (LinkSetInfo[i].PcmLinkCount == 1)
            {
                if (LinkSetInfo[i].PcmLink[0] < nMaxSs7Pcm)
                    continue;

                nMaxLinkSet = i;

                break;
            }
            else
            {
                if (LinkSetInfo[i].PcmLink[0] < nMaxSs7Pcm && LinkSetInfo[i].PcmLink[1] < nMaxSs7Pcm)
                    continue;

                nMaxLinkSet = i;

                break;
            }
        }
        else
        {
            nMaxLinkSet = i;
            break;
        }
    }

    //检查是否有重复引用某条信令链路
    for (i = 0;i < nMaxLinkSet;i++)
    {
        if (LinkSetInfo[i].PcmLinkCount > 1)
        {
            j = LinkSetInfo[i].PcmLink[0] ;

            if (Ss7PcmLinkInfo[j].bUsed == 0)
                Ss7PcmLinkInfo[j].bUsed = 1;
            else
            {
                nMaxLinkSet = i;
                break;
            }

            j = LinkSetInfo[i].PcmLink[1] ;

            if (Ss7PcmLinkInfo[j].bUsed == 0)
                Ss7PcmLinkInfo[j].bUsed = 1;
            else
            {
                nMaxLinkSet = i;
                break;
            }
        }
        else
        {
            j = LinkSetInfo[i].PcmLink[0] ;

            if (Ss7PcmLinkInfo[j].bUsed == 0)
                Ss7PcmLinkInfo[j].bUsed = 1;
            else
            {
                nMaxLinkSet = i;
                break;
            }
        }
    }

    for (i = 0;i < nMaxDPC;i++)
    {
        if (DPCInfo[i].nLinkSet < nMaxLinkSet)
            continue;

        nMaxDPC = i;

        break;
    }

    for (i = 0;i < nMaxDPC;i++)
    {
        j = DPCInfo[i].nLinkSet;

        if (LinkSetInfo[j].bUsed == 0)
            LinkSetInfo[j].bUsed = 1;
        else
        {
            nMaxDPC = i;
            break;
        }
    }

    //检查是否引用了没定义的客户端
    for (i = 0;i < nMaxRouter;i++)
    {
        if (TUPRouter[i].Client < nMaxSs7Client)
            continue;

        nMaxRouter = i;

        break;
    }

    //检查是否重复定义了本地PCM
    for (i = 0;i < nMaxRouter;i++)
    {
        for (j = 0;j < i;j++)
        {
            if (TUPRouter[j].nLocalPCM == TUPRouter[i].nLocalPCM
                    && TUPRouter[j].Client == TUPRouter[i].Client)
                break;
        }

        if (j == i)continue;

        nMaxRouter = i;

        break;
    }
}

void CShSS7ServerConfigDlg::OnBUTTONLinkSetEdit()
{
    int count = 0, num;
    int nlink1, nlink2;
    int d1, d2, d3;
    CString cString;

    int nFlags = LVNI_SELECTED;
    num = m_List_LinkSet.GetNextItem(-1, nFlags);

    if (num == -1)
        return;

    CLinkSet LinkSet;

    if (LinkSetInfo[num].PcmLinkCount > 1)
    {
        LinkSet.m_DoubleLink = TRUE;
        LinkSet.m_Link1 = LinkSetInfo[num].PcmLink[0];
        LinkSet.m_Link2 = LinkSetInfo[num].PcmLink[1];
    }
    else
    {
        LinkSet.m_DoubleLink = FALSE;
        LinkSet.m_Link1 = LinkSetInfo[num].PcmLink[0];
        LinkSet.m_Link2 = 0;
    }

    if (LinkSetInfo[num].bDefaultOpc)
    {
        LinkSet.m_DefaultOpc = LinkSetInfo[num].bDefaultOpc;
    }
    else
    {
        LinkSet.m_DefaultOpc = LinkSetInfo[num].bDefaultOpc;

        d1 = d2 = d3 = 0;
        sscanf(LinkSetInfo[num].OPC, "%d.%d.%d", &d1, &d2, &d3);
        LinkSet.m_Opc1 = d1;
        LinkSet.m_Opc2 = d2;
        LinkSet.m_Opc3 = d3;
    }

    if (LinkSet.DoModal() != IDOK)
        return;

    nlink1 = LinkSet.m_Link1;

    nlink2 = LinkSet.m_Link2;

    BOOL  bDoubleLink = LinkSet.m_DoubleLink;

    char temp[100];

    if (nlink1 >= nMaxSs7Pcm)
    {
//  wsprintf(temp,"错误：信令链路[%d]没有被配置",nlink1);
        cString.LoadString(IDS_LINKSETADD2);
        wsprintf(temp, cString, nlink1);
        MessageBox(temp, NULL, MB_OK);
        return;
    }

    if (bDoubleLink && (nlink2 >= nMaxSs7Pcm || nlink2 == nlink1))
    {
//  wsprintf(temp,"错误：信令链路[%d]没有被配置",nlink1);
        cString.LoadString(IDS_LINKSETADD2);
        wsprintf(temp, cString, nlink1);
        MessageBox(temp, NULL, MB_OK);
        return;
    }


    if (LinkSetInfo[num].PcmLinkCount > 1)
    {
        Ss7PcmLinkInfo[LinkSetInfo[num].PcmLink[0]].bUsed = 0;
        Ss7PcmLinkInfo[LinkSetInfo[num].PcmLink[1]].bUsed = 0;
    }
    else
        Ss7PcmLinkInfo[LinkSetInfo[num].PcmLink[0]].bUsed = 0;



    if (Ss7PcmLinkInfo[nlink1].bUsed == 1)
    {
//  wsprintf(temp,"错误：信令链路[%d]已被设置为链路组成员",nlink1);
        cString.LoadString(IDS_LINKSETADD6);
        wsprintf(temp, cString, nlink1);
        MessageBox(temp, NULL, MB_OK);

        if (LinkSetInfo[num].PcmLinkCount > 1)
        {
            Ss7PcmLinkInfo[LinkSetInfo[num].PcmLink[0]].bUsed = 1;
            Ss7PcmLinkInfo[LinkSetInfo[num].PcmLink[1]].bUsed = 1;
        }
        else
            Ss7PcmLinkInfo[LinkSetInfo[num].PcmLink[0]].bUsed = 1;

        return;

    }

    count = 1;


    if (bDoubleLink)
    {
        if (Ss7PcmLinkInfo[nlink2].bUsed == 1)
        {
//   wsprintf(temp,"错误：信令链路[%d]已被设置为链路组成员",nlink2);
            cString.LoadString(IDS_LINKSETADD6);
            wsprintf(temp, cString, nlink2);
            MessageBox(temp, NULL, MB_OK);
            Ss7PcmLinkInfo[nlink1].bUsed = 0;

            if (LinkSetInfo[num].PcmLinkCount > 1)
            {
                Ss7PcmLinkInfo[LinkSetInfo[num].PcmLink[0]].bUsed = 1;
                Ss7PcmLinkInfo[LinkSetInfo[num].PcmLink[1]].bUsed = 1;
            }
            else
                Ss7PcmLinkInfo[LinkSetInfo[num].PcmLink[0]].bUsed = 1;

            return;
        }

        Ss7PcmLinkInfo[nlink2].bUsed = 1;

        LinkSetInfo[num].PcmLink[1] = nlink2;
        count = 2;
    }

    Ss7PcmLinkInfo[nlink1].bUsed = 1;

    LinkSetInfo[num].PcmLink[0] = nlink1;

    LinkSetInfo[num].PcmLinkCount = count;

    LinkSetInfo[num].bDefaultOpc = LinkSet.m_DefaultOpc;

    if (!LinkSetInfo[num].bDefaultOpc)
    {
        wsprintf(LinkSetInfo[num].OPC, "%d.%d.%d", LinkSet.m_Opc1, LinkSet.m_Opc2, LinkSet.m_Opc3);
    }

    if (count > 1)
        wsprintf(temp, "%d,%d", LinkSetInfo[num].PcmLink[0], LinkSetInfo[num].PcmLink[1]);
    else
        wsprintf(temp, "%d", LinkSetInfo[num].PcmLink[0]);

    m_List_LinkSet.SetItemText(num, 1, temp);

    cString.LoadString(IDS_LINKSETADD7);

    if (!LinkSetInfo[num].bDefaultOpc)
        m_List_LinkSet.SetItemText(num, 2, LinkSetInfo[num].OPC);
    else
        m_List_LinkSet.SetItemText(num, 2, cString);
}

void CShSS7ServerConfigDlg::UpdateComboData()
{
}



void CShSS7ServerConfigDlg::OnCHECKLoadCTI()
{
    UpdateData(TRUE);
}


BOOL CShSS7ServerConfigDlg::OnCommand(WPARAM wParam, LPARAM lParam)
{
    /* char szErrMsg[100];
     wsprintf(szErrMsg,"Command=%2d",LOWORD(wParam));
     AfxMessageBox(szErrMsg, MB_OK, 0);*/
    switch (LOWORD(wParam))
    {
    case IDCANCEL:
        return TRUE;
    case IDOK:
        return TRUE;

    }

    return CDialog::OnCommand(wParam, lParam);
}


void CShSS7ServerConfigDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
    if (nID == SC_CLOSE)
    {
        CDialog::OnOK();
        return;
    }

    CDialog::OnSysCommand(nID, lParam);
}


void CShSS7ServerConfigDlg::OnBUTTONExit()
{
    CDialog::OnOK();
}


void CShSS7ServerConfigDlg::OnBUTTONDefault()
{
    initsys();
    initSystemConfig();
    checkReadInfo();
    UpdateList();
//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
// UpdateCICList();
// UpdateISUPCICList();
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    OnSelchangeCicTab(NULL, NULL);
//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17

    UpdateComboData();
}

void CShSS7ServerConfigDlg::OnChangeEDITCICDefault()
{
    DefaultRouter = GetDlgItemInt(IDC_EDIT_CIC_Default, NULL, FALSE);
}

void CShSS7ServerConfigDlg::OnDblclkLISTClient(NMHDR* pNMHDR, LRESULT* pResult)
{
    // TODO: Add your control notification handler code here

    OnBUTTONClientEdit();
    *pResult = 0;
}

void CShSS7ServerConfigDlg::OnDblclkLISTSS7Link(NMHDR* pNMHDR, LRESULT* pResult)
{
    OnBUTTONSS7LinkEdit();
    *pResult = 0;
}

void CShSS7ServerConfigDlg::OnDblclkLISTLinkSet(NMHDR* pNMHDR, LRESULT* pResult)
{
    OnBUTTONLinkSetEdit();

    *pResult = 0;
}

//DEL void CShSS7ServerConfigDlg::OnBUTTONISUPAdd()
//DEL {
//DEL  CCicSet CicSet;
//DEL  CString cString;
//DEL
//DEL  if(CicSet.DoModal() != IDOK)
//DEL   return;
//DEL
//DEL  int ndpc,npcm,ip,lpcm;
//DEL  char temp[100];
//DEL  ndpc = CicSet.m_Dpc;
//DEL  npcm = CicSet.m_CicPcm;
//DEL  ip   = CicSet.m_Ip;
//DEL  lpcm = CicSet.m_LocalPcm;
//DEL
//DEL  if(ndpc >= nMaxDPC)
//DEL  {
//DEL //  wsprintf(temp,"错误：DPC[%d]没有配置,请检查",ndpc);
//DEL   cString.LoadString(IDS_CICADD1);
//DEL   wsprintf(temp,cString,ndpc);
//DEL   MessageBox(temp,NULL,MB_OK);
//DEL   return;
//DEL  }
//DEL  if (npcm>127 || npcm<0)
//DEL  {
//DEL //  wsprintf(temp,"错误：CIC_PCM[%d]超出范围0..127,请检查",npcm);
//DEL   cString.LoadString(IDS_CICADD2);
//DEL   wsprintf(temp,cString,npcm);
//DEL   MessageBox(temp,NULL,MB_OK);
//DEL   return;
//DEL  }
//DEL  if(ip >= nMaxSs7Client)
//DEL  {
//DEL //  wsprintf(temp,"错误：客户端IP[%d]没有配置,请检查",ip);
//DEL   cString.LoadString(IDS_CICADD3);
//DEL   wsprintf(temp,cString,ip);
//DEL   MessageBox(temp,NULL,MB_OK);
//DEL   return;
//DEL  }
//DEL
//DEL  for(int i=0;i<nMaxIsupRouter;i++)
//DEL  {
//DEL   if(ISUPRouter[i].nDPC ==ndpc&&ISUPRouter[i].nCIC_PCM==npcm)
//DEL   {
//DEL //   wsprintf(temp,"错误：DPC[%d]:CIC_PCM[%d]已配置,请检查",ndpc,npcm);
//DEL    cString.LoadString(IDS_CICADD4);
//DEL    wsprintf(temp,cString,ndpc,npcm);
//DEL    MessageBox(temp,NULL,MB_OK);
//DEL    return;
//DEL   }
//DEL   if(ISUPRouter[i].Client ==ip&&ISUPRouter[i].nLocalPCM ==lpcm )
//DEL   {
//DEL //   wsprintf(temp,"错误：IP[%d]:PCM[%d]已分配,请检查",ip,lpcm);
//DEL    cString.LoadString(IDS_CICADD5);
//DEL    wsprintf(temp,cString,ip,lpcm);
//DEL    MessageBox(temp,NULL,MB_OK);
//DEL    return;
//DEL   }
//DEL  }
//DEL
//DEL  int j;
//DEL  for(i=0;i<nMaxIsupRouter;i++)
//DEL  {
//DEL   if(ISUPRouter[i].nDPC >ndpc)
//DEL    break;
//DEL   if(ISUPRouter[i].nDPC ==ndpc)
//DEL    if(ISUPRouter[i].nCIC_PCM >npcm)
//DEL     break;
//DEL  }
//DEL  for(j=nMaxIsupRouter;j>i;j--)
//DEL  {
//DEL   ISUPRouter[j].Client = ISUPRouter[j-1].Client ;
//DEL   ISUPRouter[j].nCIC_PCM = ISUPRouter[j-1].nCIC_PCM ;
//DEL   ISUPRouter[j].nDPC  = ISUPRouter[j-1].nDPC ;
//DEL   ISUPRouter[j].nLocalPCM = ISUPRouter[j-1].nLocalPCM ;
//DEL  }
//DEL
//DEL  ISUPRouter[i].Client=ip;
//DEL  ISUPRouter[i].nLocalPCM =lpcm;
//DEL  ISUPRouter[i].nDPC  =ndpc;
//DEL  ISUPRouter[i].nCIC_PCM  =npcm;
//DEL
//DEL  nMaxIsupRouter++;
//DEL  UpdateISUPCICList();
//DEL }


void CShSS7ServerConfigDlg::UpdateISUPCICList()
{
//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    /* int i;
     char temp[100];
     m_List_Isup.DeleteAllItems();

     for(i=0;i<nMaxIsupRouter;i++)
     {
       m_List_Isup.InsertItem( i, _itoa(i,temp,10));
       m_List_Isup.SetItemText( i,1, _itoa(ISUPRouter[i].nDPC,temp,10));
       m_List_Isup.SetItemText( i,2,  _itoa(ISUPRouter[i].nCIC_PCM ,temp,10));
       wsprintf(temp,"%d-%d",ISUPRouter[i].nCIC_PCM*32,ISUPRouter[i].nCIC_PCM*32+31);
       m_List_Isup.SetItemText( i, 3,  temp);
       wsprintf(temp,"IP[%d]:PCM[%d]",ISUPRouter[i].Client,ISUPRouter[i].nLocalPCM);
       m_List_Isup.SetItemText( i, 4,  temp);
     }
     SetDlgItemInt(IDC_EDIT_ISUP_Default,DefaultIsupRouter,FALSE);
    */
//+++++end+++++  masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    int i;
    char temp[100];
    m_List_CIC_PCM.DeleteAllItems();

    for (i = 0;i < nMaxIsupRouter;i++)
    {
        m_List_CIC_PCM.InsertItem(i, _itoa(i, temp, 10));
        m_List_CIC_PCM.SetItemText(i, 1, _itoa(ISUPRouter[i].nDPC, temp, 10));
        m_List_CIC_PCM.SetItemText(i, 2,  _itoa(ISUPRouter[i].nCIC_PCM , temp, 10));
        wsprintf(temp, "%d-%d", ISUPRouter[i].nCIC_PCM*32, ISUPRouter[i].nCIC_PCM*32 + 31);
        m_List_CIC_PCM.SetItemText(i, 3,  temp);
        wsprintf(temp, "IP[%d]:PCM[%d]", ISUPRouter[i].Client, ISUPRouter[i].nLocalPCM);
        m_List_CIC_PCM.SetItemText(i, 4,  temp);
        m_List_CIC_PCM.SetItemText(i, 5, DPCInfo[ISUPRouter[i].nDPC].UP_DPC);

        if (_tcscmp(DPCInfo[ISUPRouter[i].nDPC].UP_DPC, DPCInfo[ISUPRouter[i].nDPC].DPC) == 0)
        {
            LoadString(AfxGetResourceHandle(), IDS_NONE, temp, 100);
            m_List_CIC_PCM.SetItemText(i, 6, temp);
        }
        else
			//+++start+++ modified by fw for SC-4543, 路由表中信令转接点编码显示有误, 2010.8.20
//             m_List_CIC_PCM.SetItemText(i, 6, DPCInfo[ISUPRouter[i].nDPC].DPC);
            m_List_CIC_PCM.SetItemText(i, 6, DPCInfo[GetLocalPcmDPCIndex(ISUPRouter[i].nLocalPCM)].DPC);
			//+++end+++ modified by fw for SC-4543, 路由表中信令转接点编码显示有误, 2010.8.20
    }

    m_DefaultTup = DefaultIsupRouter;

    UpdateData(FALSE);
    CString caption;
    caption.LoadString(IDS_DEFAULT_ISUP_IP);
    GetDlgItem(IDC_STATIC_SS7C23)->SetWindowText(caption);
//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
}

//DEL void CShSS7ServerConfigDlg::OnBUTTONISUPEdit()
//DEL {
//DEL  CString cString;
//DEL   int nFlags = LVNI_SELECTED;
//DEL   int num = m_List_Isup.GetNextItem(-1, nFlags );
//DEL   if(num == -1)
//DEL    return;
//DEL
//DEL   CCicSet CicSet;
//DEL   CicSet.m_Dpc = ISUPRouter[num].nDPC;
//DEL   CicSet.m_CicPcm = ISUPRouter[num].nCIC_PCM;
//DEL   CicSet.m_Ip = ISUPRouter[num].Client;
//DEL   CicSet.m_LocalPcm = ISUPRouter[num].nLocalPCM;
//DEL   CicSet.m_Cic1 = ISUPRouter[num].nCIC_PCM * 32;
//DEL   CicSet.m_Cic2 = ISUPRouter[num].nCIC_PCM * 32 + 31;
//DEL   if(CicSet.DoModal() != IDOK)
//DEL    return;
//DEL
//DEL
//DEL  int ndpc,npcm,ip,lpcm;
//DEL  ndpc = CicSet.m_Dpc;
//DEL  npcm = CicSet.m_CicPcm;
//DEL  ip   = CicSet.m_Ip;
//DEL  lpcm = CicSet.m_LocalPcm;
//DEL
//DEL
//DEL  char temp[100];
//DEL  int j;
//DEL
//DEL  if(ndpc >= nMaxDPC)
//DEL  {
//DEL //  wsprintf(temp,"错误：DPC[%d]没有配置,请检查",ndpc);
//DEL   cString.LoadString(IDS_CICADD1);
//DEL   wsprintf(temp,cString,ndpc);
//DEL   MessageBox(temp,NULL,MB_OK);
//DEL   return;
//DEL  }
//DEL  if (npcm>127 || npcm<0)
//DEL  {
//DEL //  wsprintf(temp,"错误：CIC_PCM[%d]超出范围0..127,请检查",npcm);
//DEL   cString.LoadString(IDS_CICADD2);
//DEL   wsprintf(temp,cString,npcm);
//DEL   MessageBox(temp,NULL,MB_OK);
//DEL   return;
//DEL  }
//DEL  if(ip >= nMaxSs7Client)
//DEL  {
//DEL //  wsprintf(temp,"错误：客户端IP[%d]没有配置,请检查",ip);
//DEL   cString.LoadString(IDS_CICADD3);
//DEL   wsprintf(temp,cString,ip);
//DEL   MessageBox(temp,NULL,MB_OK);
//DEL   return;
//DEL  }
//DEL
//DEL  for(j=0;j<nMaxIsupRouter;j++)
//DEL  {
//DEL   if(j==num)continue;
//DEL   if(ISUPRouter[j].nDPC==ndpc&&ISUPRouter[j].nCIC_PCM ==npcm )
//DEL   {
//DEL //   wsprintf(temp,"错误：DPC[%d]:CIC_PCM[%d]已配置,请检查",ndpc,npcm);
//DEL    cString.LoadString(IDS_CICADD4);
//DEL    wsprintf(temp,cString,ndpc,npcm);
//DEL    MessageBox(temp,NULL,MB_OK);
//DEL    return;
//DEL   }
//DEL   if(ISUPRouter[j].Client ==ip&&ISUPRouter[j].nLocalPCM ==lpcm )
//DEL   {
//DEL //   wsprintf(temp,"错误：IP[%d]:PCM[%d]已分配,请检查",ip,lpcm);
//DEL    cString.LoadString(IDS_CICADD5);
//DEL    wsprintf(temp,cString,ip,lpcm);
//DEL    MessageBox(temp,NULL,MB_OK);
//DEL    return;
//DEL   }
//DEL  }
//DEL
//DEL  for(j=num;j<nMaxIsupRouter-1;j++)
//DEL   {
//DEL    ISUPRouter[j].Client =ISUPRouter[j+1].Client ;
//DEL    ISUPRouter[j].nCIC_PCM =ISUPRouter[j+1].nCIC_PCM ;
//DEL    ISUPRouter[j].nDPC  =ISUPRouter[j+1].nDPC ;
//DEL    ISUPRouter[j].nLocalPCM =ISUPRouter[j+1].nLocalPCM ;
//DEL   }
//DEL
//DEL  for(int i=0;i<nMaxIsupRouter-1;i++)
//DEL  {
//DEL   if(ISUPRouter[i].nDPC >ndpc)
//DEL    break;
//DEL   if(ISUPRouter[i].nDPC ==ndpc)
//DEL    if(ISUPRouter[i].nCIC_PCM >npcm)
//DEL     break;
//DEL  }
//DEL  for(j=nMaxIsupRouter-1;j>i;j--)
//DEL  {
//DEL   ISUPRouter[j].Client =ISUPRouter[j-1].Client ;
//DEL   ISUPRouter[j].nCIC_PCM =ISUPRouter[j-1].nCIC_PCM ;
//DEL   ISUPRouter[j].nDPC  =ISUPRouter[j-1].nDPC ;
//DEL   ISUPRouter[j].nLocalPCM =ISUPRouter[j-1].nLocalPCM ;
//DEL  }
//DEL
//DEL  ISUPRouter[i].Client=ip;
//DEL  ISUPRouter[i].nLocalPCM =lpcm;
//DEL  ISUPRouter[i].nDPC  =ndpc;
//DEL  ISUPRouter[i].nCIC_PCM  =npcm;
//DEL
//DEL  UpdateISUPCICList();
//DEL
//DEL }

//DEL void CShSS7ServerConfigDlg::OnBUTTONISUPDel()
//DEL {
//DEL  int j;
//DEL  int nFlags = LVNI_SELECTED;
//DEL  int num = m_List_Isup.GetNextItem(-1, nFlags );
//DEL  if (num == -1)
//DEL    return;
//DEL
//DEL  if(nMaxIsupRouter==0)return;
//DEL  for(j=num;j<nMaxIsupRouter;j++)
//DEL  {
//DEL   ISUPRouter[j].Client =ISUPRouter[j+1].Client;
//DEL   ISUPRouter[j].nCIC_PCM =ISUPRouter[j+1].nCIC_PCM ;
//DEL   ISUPRouter[j].nDPC =ISUPRouter[j+1].nDPC ;
//DEL   ISUPRouter[j].nLocalPCM  =ISUPRouter[j+1].nLocalPCM ;
//DEL  }
//DEL  nMaxIsupRouter--;
//DEL
//DEL  UpdateISUPCICList();
//DEL
//DEL }

void CShSS7ServerConfigDlg::OnDblclkListCicPcm(NMHDR* pNMHDR, LRESULT* pResult)
{
    // TODO: Add your control notification handler code here
    OnBUTTONCICEdit();
    *pResult = 0;
}

//DEL void CShSS7ServerConfigDlg::OnDblclkListIsupCic(NMHDR* pNMHDR, LRESULT* pResult)
//DEL {
//DEL  // TODO: Add your control notification handler code here
//DEL  OnBUTTONISUPEdit();
//DEL  *pResult = 0;
//DEL }

void CShSS7ServerConfigDlg::OnDblclkListDpc(NMHDR* pNMHDR, LRESULT* pResult)
{
    OnBUTTONDPCEdit();
    *pResult = 0;
}

void CShSS7ServerConfigDlg::OnKillfocusEDITCICDefault()
{
    CString cString;
//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
// DefaultRouter=GetDlgItemInt(IDC_EDIT_CIC_Default,NULL,FALSE);
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    UpdateData(TRUE);

    switch (m_tabCIC.GetCurSel())
    {
    case 0: DefaultRouter=m_DefaultTup;break;
    case 1: DefaultIsupRouter=m_DefaultTup;break;
    }

//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
    if (DefaultRouter >= nMaxSs7Client || DefaultIsupRouter >= nMaxSs7Client/* || DefaultRouter<0*/)//modified by tlg for 2012.08.21
    {
        char temp[100];
//  wsprintf(temp, "错误：%d#IP客户端没有定义!",DefaultRouter);
        cString.LoadString(IDS_MAINERROR1);
		/****start added by tlg for DS-9673..2012.08.21****/
		if(DefaultRouter >= nMaxSs7Client)
		{
			wsprintf(temp, cString, DefaultRouter);
		}
		else if (DefaultIsupRouter >= nMaxSs7Client)
		{
            wsprintf(temp, cString, DefaultIsupRouter);
		}
		/****end added by tlg for DS-9673..2012.08.21****/
        MessageBox(temp, NULL, MB_OK);
//  SetDlgItemInt(IDC_EDIT_CIC_Default,0,FALSE);
        m_TupCic.SetFocus();
    }
}

//DEL void CShSS7ServerConfigDlg::OnKillfocusEDITISUPDefault()
//DEL {
//DEL   CString cString;
//DEL
//DEL //++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//DEL //  DefaultIsupRouter=GetDlgItemInt(IDC_EDIT_ISUP_Default,NULL,FALSE);
//DEL //+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//DEL //++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//DEL   UpdateData(TRUE);
//DEL  DefaultIsupRouter=m_DefaultIsup;
//DEL //+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//DEL   if(DefaultIsupRouter >= nMaxSs7Client/* || DefaultIsupRouter<0*/)
//DEL   {
//DEL    char temp[100];
//DEL //  wsprintf(temp, "错误：%d#IP客户端没有定义!",DefaultIsupRouter);
//DEL    cString.LoadString(IDS_MAINERROR1);
//DEL    wsprintf(temp, cString,DefaultIsupRouter);
//DEL    MessageBox(temp,NULL,MB_OK);
//DEL //   SetDlgItemInt(IDC_EDIT_ISUP_Default,0,FALSE);
//DEL    m_IsupCic.SetFocus();
//DEL  }
//DEL
//DEL }

//++++start++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
/*void CShSS7ServerConfigDlg::OnKillfocusEDITSPCode()
{
 CString cString;
 int i=GetDlgItemInt(IDC_EDIT_SP_Code,NULL,FALSE);
 if(i != 14 && i!=24)
 {
  char temp[100];
//  wsprintf(temp, "错误：只能为24或14位点码标准!");
  cString.LoadString(IDS_MAINERROR2);
  wsprintf(temp, cString);
  MessageBox(temp,NULL,MB_OK);
  SetDlgItemInt(IDC_EDIT_SP_Code,24,FALSE);
  m_CSpCode.SetFocus();
 }

}*/
//+++++end+++++ masked by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17


void CShSS7ServerConfigDlg::OnSelchangeCicTab(NMHDR* pNMHDR, LRESULT* pResult)
{
    if (pNMHDR != NULL)//from NOTIFY, not from other function
    {
        UpdateData(TRUE);
    }

    switch (m_tabCIC.GetCurSel())
    {
    case 0:

        if (pNMHDR != NULL)//from NOTIFY, not from other function
        {
            DefaultIsupRouter = m_DefaultTup;
        }

        UpdateCICList();

        break;
    case 1:

        if (pNMHDR != NULL)//from NOTIFY, not from other function
        {
            DefaultRouter = m_DefaultTup;
        }

        UpdateISUPCICList();

        break;
    }

    if (pResult)
        *pResult = 0;
}

void CShSS7ServerConfigDlg::OnCheckAutogetopcdpc() 
{
 	UpdateData(TRUE);
}

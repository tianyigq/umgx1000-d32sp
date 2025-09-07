//用于版本界面更换
//add by cxq 2005.5.18

extern void SetEngWinLab(CDialog* pDlg, int itemnum, CString strin);
extern DWORD g_dwLanguageConversion;
extern DWORD g_dwCHINESE_SIMPLIFIED;

//--- begin --- IDD_DIALOG_CIC
//++++start++++  modified by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
/*
#define DLGCICLab1 "CIC setting"   //IDD_DIALOG_CIC
#define DLGCICLab2 "CIC setting"   //IDC_STATIC_DCIC2
#define DLGCICLab3 "with"     //IDC_STATIC_DCIC3
#define DLGCICLab4 "#DPC CIC setting:"  //IDC_STATIC_DCIC4
#define DLGCICLab5 "Local"     //IDC_STATIC_DCIC5
#define DLGCICLab6 "#IP client correspond with" //IDC_STATIC_DCIC6
#define DLGCICLab7 "#PCM"    //IDC_STATIC_DCIC7
#define DLGCICLab8 "#CIC_PCM(CIC range"  //IDC_STATIC_DCIC8
#define DLGCICLab9 "OK"    //IDOK
#define DLGCICLab10 "Cancel"   //IDCANCEL
*/
#define DLGCICLab1 "CIC Route setting"   //IDD_DIALOG_CIC
#define DLGCICLab2 "CIC Route setting"   //IDC_STATIC_DCIC2
#define DLGCICLab3 "MSU route to:"  //IDC_STATIC_DCIC3
#define DLGCICLab4 "#DPC's"    //IDC_STATIC_DCIC4
#define DLGCICLab5 "Local"     //IDC_STATIC_DCIC5
#define DLGCICLab6 "#Client's" //IDC_STATIC_DCIC6
#define DLGCICLab7 "#PCM"    //IDC_STATIC_DCIC7
#define DLGCICLab8 "#CIC_PCM(CIC range"  //IDC_STATIC_DCIC8
#define DLGCICLab9 "OK"    //IDOK
#define DLGCICLab10 "Cancel"   //IDCANCEL

#define DLGCICLab11 "Add successive"
#define DLGCICLab12 "CIC_PCM(s) to the specified DPC"
//+++++end+++++  modified by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17

//--- end --- IDD_DIALOG_CIC

//--- begin --- IDD_DIALOG_Client
#define ClientLab1 "Client IP address setting" //IDD_DIALOG_Client
#define ClientLab2 "Client IP address setting" //IDC_STATIC_CLIE2
#define ClientLab3 "OK"    //IDOK
#define ClientLab4 "Cancel"   //IDCANCEL
//--- end --- IDD_DIALOG_Client


//--- begin --- IDD_DIALOG_DPC
#define DLGDPCLab1 "DPC setting"   //IDD_DIALOG_DPC
#define DLGDPCLab2 "DPC setting"   //IDC_STATIC_DDPC2
#define DLGDPCLab3 "Signaling point code:"  //IDC_STATIC_DDPC3
#define DLGDPCLab4 "Corresponding link group:" //IDC_STATIC_DDPC4
#define DLGDPCLab5 "OK"    //IDOK
#define DLGDPCLab6 "Cancel"   //IDCANCEL

//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
#define DLGDPCLab7 "SP code"
#define DLGDPCLab8 "Associated Mode"
#define DLGDPCLab9 "Quasi-Associated Mode"
//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
//--- end --- IDD_DIALOG_DPC


//--- begin --- IDD_DIALOG_LINK
#define DLGLINKLab1 "Signaling link setting" //IDD_DIALOG_LINK
#define DLGLINKLab2 "Signaling link setting" //IDC_STATIC_LINK2
#define DLGLINKLab3 "the"    //IDC_STATIC_LINK3
#define DLGLINKLab4 "client"   //IDC_STATIC_LINK4
#define DLGLINKLab5 "the"    //IDC_STATIC_LINK5
#define DLGLINKLab6 "PCM"    //IDC_STATIC_LINK6
#define DLGLINKLab7 "OK"    //IDOK
#define DLGLINKLab8 "Cancel"   //IDCANCEL
//--- end --- IDD_DIALOG_LINK


//--- begin --- IDD_DIALOG_LinkSet
#define LinkSetLab1 "link group setting"  //IDD_DIALOG_LinkSet
#define LinkSetLab2 "Link group setting"  //IDC_STATIC_LSET2
#define LinkSetLab3 "the"     //IDC_STATIC_LSET3
#define LinkSetLab4 "signaling link with"  //IDC_STATIC_LSET4
#define LinkSetLab5 "the"     //IDC_STATIC_LSET5
#define LinkSetLab6 "signaling link"  //IDC_STATIC_LSET6
#define LinkSetLab7 "Double link"   //IDC_CHECK_DoubleLink
#define LinkSetLab8 "Corresponding OPC:"  //IDC_STATIC_LSET8
#define LinkSetLab9 "Corresponding OPC:"  //IDC_CHECK_DefaultOpc
#define LinkSetLab10 "OK"    //IDOK
#define LinkSetLab11 "Cancel"   //IDCANCEL
//--- end --- IDD_DIALOG_LinkSet


//--- begin --- IDD_SHSS7SERVERCONFIG_DIALOG
#define SS7SERVERCONFIGLab1 "Basic setting"  //IDC_STATIC_SS7C1
#define SS7SERVERCONFIGLab2 "Server 1IP:"  //IDC_STATIC_SS7C2

#define SS7SERVERCONFIGLab3 "Client Setting"  //IDC_STATIC_SS7C3
#define SS7SERVERCONFIGLab4 "Add"  //IDC_BUTTON_Client_Add
#define SS7SERVERCONFIGLab5 "Modify"  //IDC_BUTTON_Client_Edit
#define SS7SERVERCONFIGLab6 "Delete"  //IDC_BUTTON_Client_Del

#define SS7SERVERCONFIGLab7 "Signaling link setting"  //IDC_STATIC_SS7C7
#define SS7SERVERCONFIGLab8 "Add"  //IDC_BUTTON_Ss7LinkAdd
#define SS7SERVERCONFIGLab9 "Modify"  //IDC_BUTTON_SS7LinkEdit
#define SS7SERVERCONFIGLab10 "Delete"  //IDC_BUTTON_SS7LinkDel

#define SS7SERVERCONFIGLab11 "Link group setting"  //IDC_STATIC_SS7C11
#define SS7SERVERCONFIGLab12 "Add"  //IDC_BUTTON_LinkSet_Add
#define SS7SERVERCONFIGLab13 "Modify"  //IDC_BUTTON_LinkSet_Edit
#define SS7SERVERCONFIGLab14 "Delete"  //IDC_BUTTON_LinkSet_Del

#define SS7SERVERCONFIGLab15 "DPC setting"  //IDC_STATIC_SS7C15
#define SS7SERVERCONFIGLab16 "Add"  //IDC_BUTTON_DPCAdd
#define SS7SERVERCONFIGLab17 "Modify"  //IDC_BUTTON_DPCEdit
#define SS7SERVERCONFIGLab18 "Delete"  //IDC_BUTTON_DPCDel

#define SS7SERVERCONFIGLab19 "TUP CIC setting"  //IDC_STATIC_SS7C19
#define SS7SERVERCONFIGLab20 "Add"  //IDC_BUTTON_CIC_Add
#define SS7SERVERCONFIGLab21 "Modify"  //IDC_BUTTON_CIC_Edit
#define SS7SERVERCONFIGLab22 "Delete"  //IDC_BUTTON_CIC_Del
#define SS7SERVERCONFIGLab23 "TUP message defaults to"  //IDC_STATIC_SS7C23

#define SS7SERVERCONFIGLab24 "ISUP CIC setting"  //IDC_STATIC_SS7C24
#define SS7SERVERCONFIGLab25 "Add"  //IDC_BUTTON_ISUP_Add
#define SS7SERVERCONFIGLab26 "Modify"  //IDC_BUTTON_ISUP__Edit
#define SS7SERVERCONFIGLab27 "Delete"  //IDC_BUTTON_ISUP_Del
#define SS7SERVERCONFIGLab28 "TUP message defaults to"  //IDC_STATIC_SS7C28

#define SS7SERVERCONFIGLab29 "Advanced setting"  //IDC_STATIC_SS7C29
#define SS7SERVERCONFIGLab30 "Server 2IP:"  //IDC_STATIC_SS7C30
#define SS7SERVERCONFIGLab31 "signaling point code standard:"  //IDC_STATIC_SS7C31
#define SS7SERVERCONFIGLab32 "Start in gateway mode"  //IDC_CHECK_LoadCTI
#define SS7SERVERCONFIGLab33 "Send test message"  //IDC_CHECK_SendSNT

#define SS7SERVERCONFIGLab34 "Default"  //IDC_BUTTON_Default
#define SS7SERVERCONFIGLab35 "Open"  //IDC_BUTTON_Open
#define SS7SERVERCONFIGLab36 "Save"  //IDC_BUTTON_Save
#define SS7SERVERCONFIGLab37 "Save as"  //IDC_BUTTON_SaveAs
#define SS7SERVERCONFIGLab38 "Exit"  //IDC_BUTTON_Exit

//++++start++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
#define SS7SERVERCONFIGLabIP "#IP(-1 means no default client IP)"
//+++++end+++++  added by jyp for 070406-new-技术部-为ss7cfg.exe程序增加准直连的功能，2007.4.17
#define SS7SERVERCONFIGLabAUTOGETOPCDPC "Auto Get DPC/OPC" //IDC_CHECK_AUTOGETOPCDPC// added by yy for SC-5461
//--- end --- IDD_SHSS7SERVERCONFIG_DIALOG



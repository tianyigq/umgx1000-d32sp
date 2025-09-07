#include "platform/compat.h"
#include "Graphic_Ss7monitor.h"
#include "Public_Interface.h"
#include "main.h"

extern int InitApp();
extern void EnDisplayL32Msu(bool bChecked);
extern void EnDisplayL23Msu(bool bChecked);
extern void DisplaySNT(bool bChecked);
extern void DisplaySNM(bool bChecked);
extern void ReadDefaultValue();
extern void AutoTranslate(bool bChecked);
extern bool m_bShowDPCOPC;
extern void DisplayWritetoLog(bool bChecked);
extern  void MonitorClose();

enum
{
    ITEM_LinkSetNo,   // appended by cxg for multi-DPC,2002.04.02
    ITEM_LinkSetStatus,
    ITEM_LinkNoAndLocalion,
    ITEM_NetWork,
    ITEM_LinkSync,
    ITEM_LinkStatus,
    ITEM_KeepTime,
    ITEM_ReAllocTime,
    ITEM_L2TxMsuCnt,
    ITEM_L2RcvMsuCnt,
    ITEM_L2RcvChoMsuCnt,
	MAX_SS7PCMLIST_COLUMN
};

enum
{
    ITEM_ClientNo,
    ITEM_ClientIPId,
    ITEM_ClientNetWork,
	MAX_CLIENT_COLUMN
};

enum
{
    DPC_DpcNo,
    DPC_Dpc,
    DPC_DpcUsable,
    DPC_DpcRouter,
	MAX_DPCLIST_COLUMN
};



typedef struct tagLIST_PARA
{
    int ColumnWidth;
    char szText[40];
}LIST_PARA, *PLIST_PARA;

 LIST_PARA Ss7PcmListPara[MAX_SS7PCMLIST_COLUMN] =
    {
        {8, ""},  // appended by cxg for multi-DPC,2002.04.02
        {14, ""},  // appended by cxg for multi-DPC,2002.04.02
        {23, ""},
        {8, ""},
        {5, ""},
        {14, ""},
        {11, ""},
        {12, ""},
        {9, ""},
        {12, ""},
        {15, ""}
    };
  

 LIST_PARA ClientListPara[MAX_CLIENT_COLUMN] =
    {
        {12, ""},
        {18, ""},
        {10, ""},
    };

 LIST_PARA DpcListPara[MAX_DPCLIST_COLUMN] =
    {
        {6, "DPC#"},
        {13, ""},
        {16, ""},
        {26, ""},
    };

 LIST_PARA Mtp2StatusListPara = {34, "lnk#  STA  L2  POC  LSC  FSN  ERR  CHO"};
	
////////////////////////////////////////////////////

CMainForm ::CMainForm()
: CECForm(C_FORM_LINES - C_TOP - 3, C_FORM_COLS - C_LEFT -2, C_TOP , C_LEFT + 1 )
{
	int i;

	SetTitle("ShCti-No.7 signaling server");
	OnKeyPress.Object   = this;
    OnKeyPress.Method   = (CECControl::TDoKeyPress)&CMainForm::DoKeyPress;//tlg
////////////////////////////////////////////////////////////
//m_RcvMsuList
	m_RcvMsuList = new CECListView(6, Width()/2-1,
                               C_TOP+2 ,
                               C_LEFT +1);
    m_RcvMsuList->AddHdr("Display received message",50);
	m_RcvMsuList->SetParent(this);
    m_RcvMsuList->SetSelectMode(false);

////////////////////////////////////////////////////////////
//m_TxMsuList
	m_TxMsuList = new CECListView(6, m_RcvMsuList->Width(),
								m_RcvMsuList->Top(),m_RcvMsuList->Right());
    m_TxMsuList->AddHdr("Display Sent Message", 50);
	m_TxMsuList->SetParent(this);
    m_TxMsuList->SetSelectMode(false);

////////////////////////////////////////////////////////////
//m_Ss7PcmList
	m_Ss7PcmList = new CECListView(5,m_TxMsuList->Width()+m_RcvMsuList->Width(),
								m_RcvMsuList->Bottom(),m_RcvMsuList->Left());
	m_Ss7PcmList->SetParent(this);
    m_Ss7PcmList->SetSelectMode(false);

	strcpy(Ss7PcmListPara[ITEM_LinkSetNo].szText, IDS_Linkset);
    strcpy(Ss7PcmListPara[ITEM_LinkSetStatus].szText, IDS_Linkset_State);
    strcpy(Ss7PcmListPara[ITEM_LinkNoAndLocalion].szText, IDS_Link_PP);
    strcpy(Ss7PcmListPara[ITEM_NetWork].szText, IDS_NetWork);
    strcpy(Ss7PcmListPara[ITEM_LinkSync].szText, IDS_Sync);
    strcpy(Ss7PcmListPara[ITEM_LinkStatus].szText, IDS_Link_State);
    strcpy(Ss7PcmListPara[ITEM_KeepTime].szText, IDS_State_Time);
    strcpy(Ss7PcmListPara[ITEM_ReAllocTime].szText, IDS_Positioning);
    strcpy(Ss7PcmListPara[ITEM_L2TxMsuCnt].szText, IDS_Send_MSU);
    strcpy(Ss7PcmListPara[ITEM_L2RcvMsuCnt].szText, IDS_Receive_MSU);
    strcpy(Ss7PcmListPara[ITEM_L2RcvChoMsuCnt].szText,IDS_Switchover_MSU);
	
	for ( i = 0; i < MAX_SS7PCMLIST_COLUMN; i++ )
	{

		m_Ss7PcmList->AddHdr(Ss7PcmListPara[i].szText,Ss7PcmListPara[i].ColumnWidth);
	}
		m_Ss7PcmList->Clear();
////////////////////////////////////////////////////////////
//m_ClientList	
	m_ClientList = new CECListView(5,m_Ss7PcmList->Width()/2 -5,
								m_Ss7PcmList->Bottom(),m_Ss7PcmList->Left());
	m_ClientList->SetParent(this);
    m_ClientList->SetSelectMode(false);

	strcpy(ClientListPara[ITEM_ClientNo].szText,IDS_ClientID);
    strcpy(ClientListPara[ITEM_ClientIPId].szText, IDS_Address);
	strcpy(ClientListPara[ITEM_ClientNetWork].szText,IDS_NetWork);

	for ( i = 0; i < MAX_CLIENT_COLUMN; i++ )
	{

		m_ClientList->AddHdr(ClientListPara[i].szText,ClientListPara[i].ColumnWidth);
	}
	
////////////////////////////////////////////////////////////
//m_DpcList
	m_DpcList =  new CECListView(5,m_ClientList->Width()+10,
								m_ClientList->Top(),m_ClientList->Right());
	m_DpcList->SetParent(this);
    m_DpcList->SetSelectMode(false);

    strcpy(DpcListPara[DPC_Dpc].szText, IDS_DPC_Code);
	strcpy(DpcListPara[DPC_DpcUsable].szText,IDS_DPC_State);
	strcpy(DpcListPara[DPC_DpcRouter].szText,IDS_DPC_RT);

	for ( i = 0; i < MAX_DPCLIST_COLUMN; i++ )
	{

		m_DpcList->AddHdr(DpcListPara[i].szText,DpcListPara[i].ColumnWidth);
	}
		
	////////////////////////////////////////////////////////////
//m_LogList	
	m_LogList = new CECListView(8,Width()/2-1,
								m_ClientList->Bottom(),m_ClientList->Left());
	m_LogList->SetParent(this);
    m_LogList->SetSelectMode(false);
	m_LogList->AddHdr(Show_Ss7_Log,50);
	
	////////////////////////////////////////////////////////////
//m_Mtp2StatusList
	m_Mtp2StatusList = new CECListView(8,Width()/2-1,
                                m_LogList->Top(),m_LogList->Right());
    m_Mtp2StatusList->SetParent(this);
    m_Mtp2StatusList->SetSelectMode(false);

    m_Mtp2StatusList->AddHdr(Mtp2StatusListPara.szText,Mtp2StatusListPara.ColumnWidth);
    


	m_LblSs7M2 = new CECLabel(1,12,m_LogList->Bottom(),m_LogList->Left());
	m_LblSs7M2->SetParent(this);
	m_LblSs7M2->SetTitle(Ss7MonitorLab2);

	m_LblServerIP = new CECLabel(1,18,m_LblSs7M2->Top(),m_LblSs7M2->Right()+1);
	m_LblServerIP->SetParent(this);
	m_LblServerIP->SetTitle(Ss7MonitorLab3 );

	m_ChkEnDisplaySNT = new CECCheckBox(28,m_LblSs7M2->Top(),m_LblServerIP->Right()+1);
	m_ChkEnDisplaySNT ->SetParent(this);
	m_ChkEnDisplaySNT ->SetCaption(Ss7MonitorLab14);
	m_ChkEnDisplaySNT ->OnClick.Object  = this;
    m_ChkEnDisplaySNT->OnClick.Method  = (CECCheckBox::TDoClick)&CMainForm::OnCHECKEnDisplaySNT;

	m_ChkEnDisplaySNM = new CECCheckBox(28,m_ChkEnDisplaySNT->Top(),m_ChkEnDisplaySNT->Right()+1);
	m_ChkEnDisplaySNM ->SetParent(this);
	m_ChkEnDisplaySNM ->SetCaption(Ss7MonitorLab15);
	m_ChkEnDisplaySNM ->OnClick.Object  = this;
    m_ChkEnDisplaySNM->OnClick.Method  = (CECCheckBox::TDoClick)&CMainForm::OnCHECKEnDisplaySNM;


	m_ChkEnDisplayL32Msu = new CECCheckBox(28,m_LblSs7M2->Bottom(),m_LblSs7M2->Left());
	m_ChkEnDisplayL32Msu ->SetParent(this);
	m_ChkEnDisplayL32Msu ->SetCaption(Ss7MonitorLab4);
	m_ChkEnDisplayL32Msu ->OnClick.Object  = this;
    m_ChkEnDisplayL32Msu->OnClick.Method  = (CECCheckBox::TDoClick)&CMainForm::OnCHECKEnDisplayL32Msu;
	
	m_ChkEnDisplayL23Msu = new CECCheckBox(35,m_ChkEnDisplayL32Msu->Top(),m_ChkEnDisplayL32Msu->Right());
	m_ChkEnDisplayL23Msu ->SetParent(this);
	m_ChkEnDisplayL23Msu ->SetCaption(Ss7MonitorLab5);
	m_ChkEnDisplayL23Msu ->OnClick.Object  = this;
    m_ChkEnDisplayL23Msu->OnClick.Method  = (CECCheckBox::TDoClick)&CMainForm::OnCHECKEnDisplayL23Msu;

	m_ChkDPCOPC = new CECCheckBox(28,m_ChkEnDisplayL23Msu->Top(),m_ChkEnDisplayL23Msu->Right());
	m_ChkDPCOPC ->SetParent(this);
	m_ChkDPCOPC ->SetCaption(Ss7MonitorLab10);
	m_ChkDPCOPC ->OnClick.Object  = this;
    m_ChkDPCOPC->OnClick.Method  = (CECCheckBox::TDoClick)&CMainForm::OnCheckShowDpcopc;

	m_ChkWritetoLog = new CECCheckBox(28,m_ChkEnDisplayL32Msu->Bottom(),m_ChkEnDisplayL32Msu->Left());
	m_ChkWritetoLog ->SetParent(this);
	m_ChkWritetoLog ->SetCaption(Ss7MonitorLab13);
	m_ChkWritetoLog ->OnClick.Object  = this;
    m_ChkWritetoLog->OnClick.Method  = (CECCheckBox::TDoClick)&CMainForm::OnCheckWritetoLog;

	m_ChkAutoTranslate = new CECCheckBox(28,m_ChkWritetoLog->Bottom(),m_ChkWritetoLog->Left());
	m_ChkAutoTranslate ->SetParent(this);
	m_ChkAutoTranslate ->SetCaption(Ss7MonitorLab16);
	m_ChkAutoTranslate ->OnClick.Object  = this;
    m_ChkAutoTranslate->OnClick.Method  = (CECCheckBox::TDoClick)&CMainForm::OnCheckAutoTranslate;

	//m_ChkWritetoLog ->SetChecked(true);
	m_BtnCancel = new CECButton(18,m_ChkEnDisplayL32Msu->Bottom(),m_ChkEnDisplayL32Msu->Left()+40);
	m_BtnCancel->SetParent(this);
    m_BtnCancel->SetTitle(Ss7MonitorLab12);
    m_BtnCancel->OnClick.Object    = this;
    m_BtnCancel->OnClick.Method    = (CECButton::TDoClick)&CMainForm::OnBUTTONClose;
	m_BtnCancel->SetClick2Form(false);
  
}
/////////////////////////////////////////////////////////////
//~CShConfig
CMainForm ::~CMainForm()
{
	FreeAndNil(m_LblSs7M2);
	FreeAndNil(m_LblServerIP);
	FreeAndNil(m_RcvMsuList);
	FreeAndNil(m_TxMsuList);
	FreeAndNil(m_Ss7PcmList);
	FreeAndNil(m_ClientList);
	FreeAndNil(m_DpcList);
	FreeAndNil(m_LogList);
	FreeAndNil(m_Mtp2StatusList);
	FreeAndNil(m_ChkEnDisplayL32Msu);
	FreeAndNil(m_ChkEnDisplayL23Msu);
	FreeAndNil(m_ChkDPCOPC);
	FreeAndNil(m_ChkWritetoLog);
	//FreeAndNil(m_BtnGwSwitch);
	FreeAndNil(m_BtnCancel);
	FreeAndNil(m_LblSs7M2);

}

void CMainForm ::OnCHECKEnDisplayL32Msu(TObject* Sender, bool bChecked)
{
	EnDisplayL32Msu(bChecked);
}

void CMainForm ::OnCHECKEnDisplayL23Msu(TObject* Sender, bool bChecked)
{
	EnDisplayL23Msu(bChecked);
}  
 
void CMainForm ::OnCheckShowDpcopc(TObject* Sender, bool bChecked)
{
	m_bShowDPCOPC = bChecked;
}  

void CMainForm :: OnCheckWritetoLog(TObject* Sender, bool bChecked)
{
	DisplayWritetoLog(bChecked);
}

void CMainForm :: OnCheckAutoTranslate(TObject* Sender, bool bChecked)
{
	AutoTranslate(bChecked);
}

void CMainForm ::OnCHECKEnDisplaySNT(TObject* Sender, bool bChecked)
{
	DisplaySNT(bChecked);
}
void CMainForm ::OnCHECKEnDisplaySNM(TObject* Sender, bool bChecked)
{
	DisplaySNM(bChecked);
}

void CMainForm::OnBUTTONClose(TObject* Sender)
{
	if(CECMsgBox::MsgBox(this,IDS_Other_Note,IDS_Other_CPCNWNITSC,MB_OK | MB_OKCANCEL) == IDCANCEL)
	{
		
	
		m_BtnCancel->SetClick2Form(false);
	}
	else
	{	
		 MonitorClose(); 
		m_BtnCancel->SetClick2Form(true);
	}
}

bool CMainForm::DoKeyPress(TObject* Sender, int nKey)
{
    CECControl* pActiveChild = ActiveChild();
    if (pActiveChild != NULL && pActiveChild->DoKeyPress(Sender, nKey))
        return true;
 
    switch (nKey)
    {
    case KEY_LEFT:
        LeftCtrl();
        break;
    case KEY_RIGHT:
        RightCtrl();
        break;
    case KEY_DOWN:
        BottomCtrl();
        break;
    case KEY_UP:
        TopCtrl();
        break;
    case 9:
    case KEY_NPAGE:
        Next();
        break;
        
    case KEY_PPAGE:
        Prior();
        break;
    case 32:
        break;
    case 10:
        if (IsChildActive(m_BtnCancel) && m_BtnCancel->Click2Form())
             return false;
        break;
    default:
        break;
    }
    return true;
}

///////////////////////////////////////////////////////////////////////////////








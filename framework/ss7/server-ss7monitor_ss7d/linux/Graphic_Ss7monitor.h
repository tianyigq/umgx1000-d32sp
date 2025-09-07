#ifndef GRAPHIC_SS7MONITOR_H
#define  GRAPHIC_SS7MONITOR_H
#include "KYLin.h"
#include "eccontrols.h"


//#define

#define    IDS_Linkset             "Linkset"
#define    IDS_Linkset_State       "Linkset_State"
#define    IDS_Link_PP             "Link@physical_Position"
#define    IDS_NetWork             "Network"
#define    IDS_Sync                "Sync"
#define    IDS_Link_State          "Link_State"
#define    IDS_State_Time          "State_Time"
#define    IDS_Positioning         "Position"
#define    IDS_Send_MSU            "Send_MSU"
#define    IDS_Receive_MSU         "Receive_MSU"
#define    IDS_Switchover_MSU      "Switchover_MSU"
#define    IDS_Connected           "Connected"
#define    IDS_Disconnected        "DisConnected"
#define    IDS_ClientID            "ClientId"
#define    IDS_Address             "IP address"
#define    IDS_DPC_Code            "DPC code"
#define    IDS_DPC_State           "DPC state"
#define    IDS_DPC_RT              "DPC route table"
#define    Ss7MonitorLab4          "Display sent message"  //IDC_CHECK_EnDisplayL32Msu
#define    Ss7MonitorLab5          "Display received message" //IDC_CHECK_EnDisplayL23Msu
#define    Ss7MonitorLab10         "Display DPC and OPC"  //IDC_CHECK_SHOW_DPCOPC
#define    Ss7MonitorLab11         "Switch Gateway"  //IDC_BUTTON_GwSwitch
#define    Ss7MonitorLab12         "Close"    //IDOK
#define    Ss7MonitorLab13         "Show Msg Write To Log"    //IDOK
#define    Ss7MonitorLab14         "Display SNT Message"    //IDOK
#define    Ss7MonitorLab15         "Display SNM Message"    //IDOK
#define    Ss7MonitorLab16         "Auto Translate"    //IDOK

#define    Ss7MonitorLab3          "xxx"
#define    Ss7MonitorLab2          "Server IP: "   //IDC_STATIC_SS7M2
#define    Show_Ss7_Log            "Show Ss7 Log"
#define 	IDS_Other_CPCNWNITSC    "Other client programs can not work normally if this SS7 server is closed! are you sure to close it ?"
//#define 	IDS_Fail_TSG            "Fail to swtich gateway!"
#define 	IDS_Other_Note         "Warning"
#define 	C_PRODUCT    	"Synway Ss7monitor"
#define  	C_FORM_COLS     100                      // ´°Ìå¿í¶È A
#define 	C_FORM_LINES    37                       // ´°Ìå¸ß¶È B
#define	 	C_LEFT          1                        // ×ó²à¿ÕÏ¶ C
#define  	C_TOP           1                        // ¶¥²¿¿ÕÏ¶
#define  	C_COL1          15                       // µÚÒ»ÁÐ¿í¶È
#define	 	C_COL2          36                       // µÚ¶þÁÐ¿í¶È
#define  	C_LINE_SPACE    2                        // ÐÐ¼ä¸ô
#define	 	C_LINE_SPACED   1                        // ÐÐ¼ä¸ô
#define 	C_FORM_LINESD   30                       // ´°Ìå¸ß¶È B
#define 	C_COLSX         60                       // 



class CMainForm : public CECForm
{
public:
    CMainForm();
    virtual ~CMainForm();
    void OnBUTTONClose(TObject* Sender);
	void OnCHECKEnDisplayL32Msu(TObject* Sender, bool bChecked);
	void OnCHECKEnDisplayL23Msu(TObject* Sender, bool bChecked);
	void OnCheckShowDpcopc(TObject* Sender, bool bChecked);
	void OnCHECKEnDisplaySNT(TObject* Sender, bool bChecked);
	void OnCHECKEnDisplaySNM(TObject* Sender, bool bChecked);
	void OnCheckAutoTranslate(TObject* Sender, bool bChecked);
	void OnCheckWritetoLog(TObject* Sender, bool bChecked);
private:
    virtual bool DoKeyPress(TObject* Sender, int nKey);
protected:
    // void ReadDefaultValue();
    // void ReadDefaultHint();
public:
CECLabel*      m_LblSs7M2;
CECLabel*      m_LblServerIP;
CECListView*   m_RcvMsuList;
CECListView*   m_TxMsuList;
CECListView*   m_Ss7PcmList;
CECListView*   m_ClientList;
CECListView*   m_DpcList;
CECListView*   m_Mtp2StatusList;
CECListView*   m_LogList;
CECCheckBox*   m_ChkEnDisplayL32Msu;
CECCheckBox*   m_ChkEnDisplayL23Msu;
CECCheckBox*   m_ChkDPCOPC;
CECCheckBox*   m_ChkEnDisplaySNT;
CECCheckBox*   m_ChkEnDisplaySNM;
CECCheckBox*   m_ChkAutoTranslate;
CECButton*     m_BtnCancel;
CECCheckBox*   m_ChkWritetoLog;
};
#endif

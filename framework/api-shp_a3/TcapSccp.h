#ifndef  TCAPSCCP_H
#define  TCAPSCCP_H

enum TCAPSCCP_CLASS
{
    SCCP_MSG_TX_REQ = 0xc740,
    SCCP_MSG_TX_REQ_ITU = 0xc741,
    SCCP_MSG_RX_IND = 0x8742,
    SCCP_MSG_RX_IND_ITU = 0x8743,
    SCCP_MSG_SCMG_REQ = 0xc744,
    SCCP_MSG_SCMG_IND = 0x8740,//Sccp

    MTP_TRANSFER_REQ = 0x8f00,
    MTP_TRANSFER_IND,
    MTP_PAUSE_IND = 0x8403,
    MTP_RESUME_IND,
    MTP_STATUS_IND,
    MTP_RESTART_IND,//Mtp

    TCAP_MSG_CPT_REQ = 0xc781,
    TCAP_MSG_CPT_IND = 0xc782,
    TCAP_MSG_DLG_REQ = 0xc783,
    TCAP_MSG_DLG_IND = 0xc784,//Component and Dialogue Message Type
    TCAP_MSG_TR_REQ  = 0xc785,
    TCAP_MSG_TR_IND  = 0xc786,//TR level Message Type Tcap

};

enum SS7_TASK_ID
{
    MtpTaskId = 0x22,
    IsupTaskId = 0x23,
    SccpTaskId = 0x33,
    TcapTaskId = 0x14
};

//Tcap内部函数 封装成对外函数.
#ifdef unix
extern LPVOID hSccpDll;
extern LPVOID hTcapDll;
#else
extern HINSTANCE hSccpDll;
extern HINSTANCE hTcapDll;

#endif

typedef int (WINAPI* LPFTcap_I)();
typedef int (WINAPI* LPFTcap_I_IpB)(int, BYTE*);
typedef int (WINAPI* LPFTcap_I_pIpB)(int*, BYTE*);
typedef int (WINAPI* LPFTcap_I_pIIIpB)(int*, int, int, BYTE*);
typedef BYTE*(WINAPI* LPFTcap_pI_IpB)(int, BYTE*);
typedef void (WINAPI* LPFTcap_V_ppc)(char[100][50]);

extern LPFTcap_I_IpB  UserSendMessageToTcap;
extern LPFTcap_I_pIpB  UserGetTcapDlgMessage;
extern LPFTcap_I_pIIIpB  UserGetTcapCmpMessage;
extern LPFTcap_I_pIpB  UserGetLocalMessage;
extern LPFTcap_pI_IpB  UserGetISMState;
extern LPFTcap_I   StartTcap;
extern LPFTcap_V_ppc  TcapGetErrorMsg;

typedef int (WINAPI* LPFSccp_I)();
typedef int (WINAPI* LPFSccp_I_IpB)(int, BYTE*);
typedef int (WINAPI* LPFSccp_I_pIpB)(int*, BYTE*);

extern LPFSccp_I_IpB SccpSaveReceivedMessage;
extern LPFSccp_I_pIpB SccpGetReceivedMessage;
extern LPFSccp_I_pIpB MtpGetSccpMessage;
extern LPFSccp_I  SccpInit;
extern LPFSccp_I  SccpConfig;

#endif

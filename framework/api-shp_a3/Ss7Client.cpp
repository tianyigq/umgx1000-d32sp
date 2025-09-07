//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：Ss7Client.cpp
//摘    要：7号信令客户端实现
//

//*******************************************************************************
//修改记录：
// 1、客户端在向服务器发送CLIENT_SsmReady消息之前，发送CLIENT_SsmReset服务器复位请求
// 标记：by xxb,for SS7 客户端非法退出,通道不可用,2003.04.16
//
//  2.  标记：wangjiang for cPCI 2003.4.23
//  增加对SHD-30/60/120A-CT/CPCI SHT-16B-CT/CPCI卡以及热插拔的支持。
//*******************************************************************************
#include "platform/compat.h"
#if defined(OS_MSWIN)
#include <windows.h>
#include <stdio.h>
#include <crtdbg.h>
#endif

#include "event.h" // added by xxb,for 事件驱动,2004.05.14
#include "hwdll.h"
#include "pcm.h"
#include "shssm.h"
#include "tup.h"

#include "Isup.h"//added by ouyang for isup,2003.9.20
#include "TcapSccp.h"//appended by cxq for Tcap and Sccp 2005.04.28

#include "tcpclient.h"
#include "Ss7Clnt.h"

extern "C"
{
#include "mcmmn/mFIFO.h"
}

#include "mcmmn/Ss7Msu.h"



#define MAX_C4TBYTES 40960
#define MAX_C4TITEM  2000

#define CHOMSU TRUE
#define RCVMSU FALSE

enum
{
    S_CONNECTED,
    S_DISCONNECTED,
    S_ACTIVE,
};

SERVERINFO Master, Slave;
CFC   Cfc;
IP   MasterServerIp; 
IP   SlaveServerIp;  //server ip  add by wang_hui 2011/07/11
IP   LocalIp;
static  DWORD gw1_base_port;
static  DWORD gw2_base_port;
static  DWORD gw1_client_id;
static  DWORD gw2_client_id;
static int b_use_tcpip = 1;
static int b_use_sctp = 0;

int			mmf_client_id;
int   nMaxSs7Link;
SS7LINK  Ss7Link[MAX_SS7LINK];

SPC   Opc;
int   nMaxDpc = 0;
DPCLIST  DpcList[MAX_DPC];

BOOL bHandleSs7Msg = FALSE;
BOOL bEnSs7Api = FALSE;
BOOL bAutoHandleTup = FALSE;

BOOL bAutoHandleIsup = FALSE;//added by ouyang for isup,2003.9.20

BOOL    bAutoHandleSccp = FALSE;//added by cxq for Tcap 2005.04.27
BOOL bAutoHandleTcap = FALSE;//added by cxq for Tcap 2005.04.27
BOOL bGetMsuOnAutoHandle = FALSE;

EVENT_INFO LinkMtp2StatusEvt[MAX_SS7LINK]; //added by xxh for Get Event of SsmGetMtp2Status, 2006.12.18
int     nSs7LinkStatus[MAX_SS7LINK];//added by ouyang for 提供链路状态,2004.7.7
int     nSsmGetSs7LinkStatus[MAX_SS7LINK];//added by ouyang for 提供链路状态,2004.7.7
int     nMaxSs7LinkStatus;//added by ouyang for 提供链路状态,2004.7.7 ***动态链路总数！***

int    nAppHandleMtp2Msu = 0;	//0:驱动自动处理msu以及mtp2状态 1：用户处理msu，monitor处理mtp2状态 2：用户处理msu且用户处理mtp2状态
extern int msu_control;
extern int pre_msu_control;
enum
{
    CLOSE_OK,
    CLOSE_WAIT_LOGOUTLINK,
    CLOSE_WAIT_SSMEXITACK,
};
int  nCloseStep = CLOSE_OK;


BOOL bDblGtwy;
BOOL bUseMmf;

BOOL bQ_C4RAllocated      = FALSE;
BOOL bQ_C4SysCmdAllocated[2] = {FALSE, FALSE};
BOOL bXXXClntDllLoaded    = FALSE;
BOOL bXXXClntDllStarted    = FALSE;

FIFO_QUEUE Q_C4R;
FIFO_QUEUE Q_C4SysCmd[2];
EVENT_INFO Q_C4RWriteEvent; // added by xxb,for 事件驱动,2004.05.14

int nSpCodeLen = 24;

extern unsigned char set_debug_level;
static unsigned char pre_ss7_loglevel = 0;

extern unsigned char ucDisplayL32Msu;
static unsigned char preDisplayL32Msu;

extern unsigned char ucDisplayL23Msu;
static unsigned char preDisplayL23Msu;

extern unsigned char ucShowDPCOPC;
static unsigned char preShowDPCOPC;

extern unsigned char ucShowSNT;
static unsigned char preShowSNT = 1;

extern unsigned char ucShowSNM;
static unsigned char preShowSNM = 1;

extern unsigned char ucAutoTranslate;
static unsigned char preAutoTranslate;

extern BOOL bMaster;

extern void debug_print(int level, char *szlog);


WORD  wTcpipFreeSendItem[2];
//+++BEGIN+++ added by xxb, for Ss7子业务字段可配置,2005.02.28
UCHAR  ucSubService;
extern TUP_MSU  TxTupMsu;
extern TUP_ACM  TxTupACM;
extern TUP_GRQ  TxTupGRQ;
extern TUP_HEAD  TxTupHead;
//+++END+++ added by xxb, for Ss7子业务字段可配置,2005.02.28

//added by ouyang
int       bSetSlave = -1;

int CalculateMaxSs7Link();
void CloseSs7Handler();

void InitDpcList();
void FreeQ_C4T();
BOOL RegisterTupPcm(UCHAR ucIpId, UCHAR ucCmd, UCHAR ucLocalPcmNo, UCHAR ucTs);
BOOL Ss7SendCmd(UCHAR ucIpId, UCHAR ucCmd, UCHAR ucPara, UCHAR ucTs);
BOOL WriteL2MsuToMtp2();
BOOL CheckTcpipSendbuf(UCHAR ucIpId);
BOOL CheckL2MsuFlowCtrl(UCHAR ucIpId);
BOOL WriteSysCmdQueueToTcpip(UCHAR ucIpId);
BOOL WriteLinkStateToTcpip(UCHAR ucIpId);
BOOL TransferL2MsuToTcpip(UCHAR ucIpId, BOOL bChoMsu);
BOOL WriteC4TToTcpip(UCHAR ucIpId);
BOOL WriteLinkSynToTcpip(UCHAR ucIpId);
//BOOL Ss7EvtHandler(WORD wEvent, UCHAR ucIpId, WORD wLen, PUCHAR pucData); //masked by wangjiang for cPCI 2003.4.23
BOOL Ss7EvtHandler(WORD wEvent, UCHAR ucIpId, WORD wLen, PUCHAR pucData, int nPara); //added by wangjiang for cPCI 2003.4.23
void ss7_l2tol3_event(int ss7link, int ind_type, WORD wLen, PUCHAR pData);

extern void TupDispatch(WORD wLen, PUCHAR pMsuData, UCHAR ucDpcId);
extern WORD GetCicPcm(PUCHAR pucBuf);
extern void ChangeCicPcm(PUCHAR pucBuf, WORD wNewCicPcm);
extern UCHAR GetCicTs(PUCHAR pucBuf);
extern UCHAR CheckTupSupport();

extern void TupOnMtp3StatusTrans(int nDpcIndex, BOOL bMtp3Ok);
extern BOOL HandlePcmEvent(WORD wEvent, PTUP_PCM p, PTUP_MSU pTupMsu); //add by wangjiang for cPCI 2003.4.23

extern void OnRcvISUPCicPcmNo(UCHAR ucIpId, PTCP_MSG pTcpMsg);//added by ouyang for isup,2003.9.20

BOOL bDVSs7ClntProc;

int  TransformSp14ToSp24Ex(PUCHAR pSource, PUCHAR pResult, int nLen);//added by ouyang for Ss7支持14点码,2003.10.21
BOOL  TransformSp24ToSp14(PMSU pSource, PMSU pResult);//added by ouyang for Ss7支持14点码,2003.10.21
void InitSs7LinkStatus();//added by ouyang for 提供链路状态,2004.7.7

char* TcpipMsgToS(UCHAR ucType, char* s)
{
    switch (ucType)
    {
    case SS7LNK_L2ToL3ChoMSU   : wsprintf(s,"SS7LNK_L2ToL3ChoMSU"); break;
    case SS7LNK_L2ToL3RcvMSU   : wsprintf(s,"SS7LNK_L2ToL3RcvMSU"); break;
    case SS7LNK_L2StatusToL3   : wsprintf(s,"SS7LNK_L2StatusToL3"); break;
    case SS7LNK_L2ErrCodeToL3   : wsprintf(s,"SS7LNK_L2ErrCodeToL3"); break;
    case MTP3_CmdFromL3ToL2    : wsprintf(s,"MTP3_CmdFromL3ToL2"); break;
    case MTP3_MsuFromL3ToL2    : wsprintf(s,"MTP3_MsuFromL3ToL2"); break;
    case CLIENT_MsuFromL4ToL3   : wsprintf(s,"CLIENT_MsuFromL4ToL3"); break;
    case MTP3_L3ToL4Msu     : wsprintf(s,"MTP3_L3ToL4Msu"); break;
    case SS7LNK_LinkReady    : wsprintf(s,"SS7LNK_LinkReady"); break;
    case SERVER_LinkReadyAck   : wsprintf(s,"SERVER_LinkReadyAck "); break;
    case SS7LNK_LinkExit    : wsprintf(s,"SS7LNK_LinkExit"); break;
    case SERVER_LinkLogoutAck   : wsprintf(s,"SERVER_LinkLogoutAck"); break;
    case SERVER_MTP3OK     : wsprintf(s,"SERVER_MTP3OK"); break;
    case SERVER_MTP3Unusuable   : wsprintf(s,"SERVER_MTP3Unusuable"); break;
    case CLIENT_SsmReady    : wsprintf(s,"CLIENT_SsmReady"); break;
    case SERVER_SsmReadyAck    : wsprintf(s,"SERVER_SsmReadyAck"); break;
    case CLIENT_SsmExit     : wsprintf(s,"CLIENT_SsmExit"); break;
    case SERVER_SsmExitAck    : wsprintf(s,"SERVER_SsmExitAck"); break;
    case SS7LNK_EnableMtp3SendL2Msu  : wsprintf(s,"SS7LNK_EnableMtp3SendL2Msu"); break;
    case SS7LNK_DisableMtp3SendL2Msu : wsprintf(s,"SS7LNK_DisableMtp3SendL2Msu"); break;
    case SERVER_DisableL4SendMsu  : wsprintf(s,"SERVER_DisableL4SendMsu"); break;
    case SERVER_EnableL4SendMsu   : wsprintf(s,"SERVER_EnableL4SendMsu"); break;
    case SERVER_DisableL2SendMsu  : wsprintf(s,"SERVER_DisableL2SendMsu"); break;
    case SERVER_EnableL2SendMsu   : wsprintf(s,"SERVER_EnableL2SendMsu"); break;
    case SERVER_DisableClientTcpipSend : wsprintf(s,"SERVER_DisableClientTcpipSend"); break;
    case SERVER_EnableClientTcpipSend : wsprintf(s,"SERVER_EnableClientTcpipSend "); break;
    case SS7LNK_Ss7LinkSync    : wsprintf(s,"SS7LNK_Ss7LinkSync"); break;
    case SYSCMD_FILLMSU     : wsprintf(s,"SYSCMD_FILLMSU"); break;
    case ERROR_RcvInvalidTupCic   : wsprintf(s,"ERROR_RcvInvalidTupCic"); break;
    case ERROR_UndefinedClientCic  : wsprintf(s,"ERROR_UndefinedClientCic"); break;
    case GW_ServerState     : wsprintf(s,"GW_ServerState"); break;
    case GW_QuerySwitch     : wsprintf(s,"GW_QuerySwitch"); break;
    case GW_Switch      : wsprintf(s,"GW_Switch"); break;
    case GW_EmrgSwitch     : wsprintf(s,"GW_EmrgSwitch"); break;
    case GW_SwitchAck     : wsprintf(s,"GW_SwitchAck"); break;
    case GW_QuerySwitchAck    : wsprintf(s,"GW_QuerySwitchAck"); break;
    case GW_NULL      : wsprintf(s,"GW_NULL"); break;
    case GW_PauseSs7Link    : wsprintf(s,"GW_PauseSs7Link"); break;
    case GW_PauseL4SendMsu    : wsprintf(s,"GW_PauseL4SendMsu"); break;
    case GW_PauseL4SendMsuAck   : wsprintf(s,"GW_PauseL4SendMsuAck"); break;
    case GW_TestClntRxPathEmpty   : wsprintf(s,"GW_TestClntRxPathEmpty"); break;
    case GW_TestClntRxPathEmptyAck  : wsprintf(s,"GW_TestClntRxPathEmptyAck"); break;
    case SERVER_Close     : wsprintf(s,"SERVER_Close"); break;
    case SERVER_CloseAck    : wsprintf(s,"SERVER_CloseAck"); break;
    case SERVER_DpcOpc     : wsprintf(s,"SERVER_DpcOpc"); break;
    case SERVER_TUPCicPcmNo    : wsprintf(s,"SERVER_TUPCicPcmNo"); break;

    default:
        wsprintf(s, "???=%u", ucType);
        break;
    }

    return s;
}

#ifdef SHP_A3_TRACE
//void DVRcvLinkMsg(UCHAR ucIpId, PTCP_MSG pTcpMsg)
#define DVRcvLinkMsg(ucIpId, pTcpMsg) \
    { \
        TcpipMsgToS(pTcpMsg->ucType, szDVStr0); \
        wsprintf(szDVStr, "<Ss7C@Ss7EvtHandler> rcv \"%s\" on Link[%hu] frm S@%hu", \
                 szDVStr0, \
                 (pTcpMsg)->ucPara, \
                 (ucIpId)); \
        OutputDebugString(szDVStr); \
    }
#else
#define DVRcvLinkMsg(ucIpId, pTcpMsg) {}
#endif

//+++START+++added by ym for DS-35415 翻译SS7，SS7客户端信令输出到syslog 2015/05/11
void write_ss7_syslog(const char* msg,bool bSend)
{
	static struct tm* newptm;
	struct timeval valtime;

	gettimeofday(&valtime, NULL);
	newptm = localtime(&valtime.tv_sec);

	char szDbg[4096];
	memset(szDbg, 0, sizeof(szDbg));
	if (bSend)
	{
		snprintf(szDbg, sizeof(szDbg)-1, "%04d-%02d-%02d  %02d:%02d:%02d:%03d=>Ss7Client TX %s",
			newptm->tm_year + 1900,
			newptm->tm_mon + 1,
			newptm->tm_mday,
			newptm->tm_hour,
			newptm->tm_min,
			newptm->tm_sec,
			valtime.tv_usec / 1000,
			msg);
	}
	else
	{
		snprintf(szDbg, sizeof(szDbg)-1, "%04d-%02d-%02d  %02d:%02d:%02d:%03d=>Ss7Client RX %s",
			newptm->tm_year + 1900,
			newptm->tm_mon + 1,
			newptm->tm_mday,
			newptm->tm_hour,
			newptm->tm_min,
			newptm->tm_sec,
			valtime.tv_usec / 1000,
			msg);
	}


	debug_print(LOG_INFO, szDbg);
}



BOOL MakeRawMsuStr(int nSpCodeLen,WORD wLength, PUCHAR pMsuBuf, LPSTR lpStr)
{
	static char t[9];
	WORD w;
	UCHAR convert_ch = 0;
	UCHAR convert_ch2 = 0;
	BOOL bIsTupConvert = FALSE;
	BOOL bIsIsupConvert = FALSE;

#ifndef MARVELL_LINUX
	//tup CIC 字节顺序转换
	if (pMsuBuf[0] == 0x84 && wLength >= 9)
	{
		convert_ch = pMsuBuf[8];
		convert_ch2 = pMsuBuf[7];
		bIsTupConvert = TRUE;
	}
	//ISUP CIC 字节顺序转换
	if (pMsuBuf[0] == 0x85 && wLength >= 10)
	{
		convert_ch = pMsuBuf[9];
		convert_ch2 = pMsuBuf[8];
		bIsIsupConvert = TRUE;
	}
#endif

	for (w = 0; w < wLength; w++)
	{
		if (bIsTupConvert && (w == 7 || w == 8) && nSpCodeLen==24)
		{
			if (w == 7)
				wsprintf(t, " %02x", convert_ch);
			else
				wsprintf(t, " %02x", convert_ch2);
		}
		else if (bIsIsupConvert && (w == 8 || w == 9) && nSpCodeLen == 24)
		{
			if (w == 8)
				wsprintf(t, " %02x", convert_ch);
			else
				wsprintf(t, " %02x", convert_ch2);
		}
		else
			wsprintf(t, " %02x", pMsuBuf[w]);
		strcat(lpStr, t);
	}
}

BOOL  TransformSp14ToSp24(PMSU pSource, PMSU pResult)
{
	unsigned char tmp;
	if (pSource->wLength < 6)
		return FALSE;

	pResult->ucMsgBuf[0] = pSource->ucMsgBuf[0];//SIO

	//DPC
	pResult->ucMsgBuf[1] = pSource->ucMsgBuf[1] & 0x07; //0000 0xxx

	pResult->ucMsgBuf[2] = (pSource->ucMsgBuf[1] & 0xf8) >> 3;//0000 0xxx xxxx x000

	pResult->ucMsgBuf[2] |= (pSource->ucMsgBuf[2] & 0x07) << 5;

	pResult->ucMsgBuf[3] = (pSource->ucMsgBuf[2] & 0x38) >> 3;//00xx x000

	//OPC
	pResult->ucMsgBuf[4] = (pSource->ucMsgBuf[2] & 0xc0) >> 6;//0000 000x xx00 0000

	pResult->ucMsgBuf[4] |= (pSource->ucMsgBuf[3] & 0x01) << 2;

	pResult->ucMsgBuf[5] = (pSource->ucMsgBuf[3] & 0xfe) >> 1;//0000 000x xxxx xxx0

	pResult->ucMsgBuf[5] |= (pSource->ucMsgBuf[4] & 0x01) << 7;

	pResult->ucMsgBuf[6] = (pSource->ucMsgBuf[4] & 0x0e) >> 1;//0000 xxx0

	switch (pSource->ucMsgBuf[0] & 0x0f)// modify by xxb, for Ss7子业务字段可配置,2005.02.28
	{
	case SIO_TUP:
		//CIC:12->16
		pResult->ucMsgBuf[7] = (pSource->ucMsgBuf[4] & 0xf0) >> 4; //0000 xxxx xxxx 0000
		pResult->ucMsgBuf[7] |= (pSource->ucMsgBuf[5] & 0x0f) << 4;
		pResult->ucMsgBuf[8] = (pSource->ucMsgBuf[5] & 0xf0) >> 4; //xxxx 0000
#ifndef MARVELL_LINUX		
		tmp = pResult->ucMsgBuf[7];
		pResult->ucMsgBuf[7] = pResult->ucMsgBuf[8];
		pResult->ucMsgBuf[8] = tmp;
#endif
		memcpy(&pResult->ucMsgBuf[9], &pSource->ucMsgBuf[6], pSource->wLength - 6);
		pResult->wLength = pSource->wLength + 3;
		break;
	case SIO_SNT:
		//SLS:4->8
		pResult->ucMsgBuf[7] = (pSource->ucMsgBuf[4] & 0xf0) >> 4; //xxxx 0000
		memcpy(&pResult->ucMsgBuf[8], &pSource->ucMsgBuf[5], pSource->wLength - 5);
		pResult->wLength = pSource->wLength + 3;
		break;
	default:
		//SLS:4->8
		pResult->ucMsgBuf[7] = (pSource->ucMsgBuf[4] & 0xf0) >> 4; //xxxx 0000

		memcpy(&pResult->ucMsgBuf[8], &pSource->ucMsgBuf[5], pSource->wLength - 5);

#ifndef MARVELL_LINUX
		tmp = pResult->ucMsgBuf[8];
		pResult->ucMsgBuf[8] = pResult->ucMsgBuf[9];
		pResult->ucMsgBuf[9] = tmp;
#endif
		pResult->wLength = pSource->wLength + 3;
		break;
	}

	return TRUE;
}
BOOL TranslateMsu(WORD wLength, PUCHAR pMsuBuf, LPSTR lpStr)
{
	WORD  w, w2, wCicPcm, wCicTs;
	char  t[100];
	PTUP_HEAD pTupHead;
	PSNT_HEAD pSntHead;
	PUCHAR  pU;
	UCHAR  u, r, m, len;
	char tt;
	UCHAR  ucMsgNum, ucSls;
	WORD  wV;
	wV = 0;

	PUCHAR	 p_convert_ch;
	UCHAR convert_ch;

	if (1)
	{
		//===>start fix "SC-4630 翻译过来的MSU消息里没有包含DPC、OPC信息 " by xzg 2010.7.2
		wsprintf(t, "DPC=%u.%u.%u OPC=%u.%u.%u ", pMsuBuf[3], pMsuBuf[2], pMsuBuf[1], pMsuBuf[6], pMsuBuf[5], pMsuBuf[4]);
		strcat(lpStr, t);
		//<===end fix "SC-4630 翻译过来的MSU消息里没有包含DPC、OPC信息 " by xzg 2010.7.2
	}
	switch (pMsuBuf[0])
	{
	case SIO_SNM:

		strcat(lpStr, "SNM ");

		for (w = 7; w < wLength; w++)
		{
			wsprintf(t, " %02x", pMsuBuf[w]);
			strcat(lpStr, t);
		}

		break;

	case SIO_SNT:

		pSntHead = (PSNT_HEAD)pMsuBuf;

		w2 = (WORD)(pSntHead->ucLength >> 4);

		if (pSntHead->ucH1H0 == SNT_SLTM) wsprintf(t, "SNT SLC=%d SLTM len=%d:", pSntHead->ucSlc, w2);

		else if (pSntHead->ucH1H0 == SNT_SLTA) wsprintf(t, "SNT SLC=%d SLTA len=%d:", pSntHead->ucSlc, w2);

		else                                   wsprintf(t, "SNT");

		strcat(lpStr, t);

		if (pSntHead->ucH1H0 == SNT_SLTM || pSntHead->ucH1H0 == SNT_SLTA)

		{

			w2 = (WORD)(pSntHead->ucLength >> 4);

			for (w = 0; w < w2; w++)

			{

				wsprintf(t, " %02x", pSntHead->ucCode[w]);

				strcat(lpStr, t);
			}
		}

		break;


	case SIO_SCCP:

		strcat(lpStr, "SCCP ");

		for (w = 7; w < wLength; w++)

		{

			wsprintf(t, " %02x", pMsuBuf[w]);

			strcat(lpStr, t);

		}

		break;



	case SIO_TUP:

		pTupHead = (PTUP_HEAD)pMsuBuf;

		wCicPcm = GetCicPcm(&pMsuBuf[7]);

		wCicTs = (WORD)GetCicTs(&pMsuBuf[7]);

		switch (pTupHead->ucH1H0)

		{

		case C_TUP_IAM: wsprintf(t, "TUP IAM  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_IAI: wsprintf(t, "TUP IAI  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_SAM: wsprintf(t, "TUP SAM  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_SAO: wsprintf(t, "TUP SAO  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_GSM: wsprintf(t, "TUP GSM  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_COT: wsprintf(t, "TUP COT  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_CCF: wsprintf(t, "TUP CCF  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_GRQ: wsprintf(t, "TUP GRQ  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_ACM: wsprintf(t, "TUP ACM  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_CHG: wsprintf(t, "TUP CHG  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_SEC: wsprintf(t, "TUP SEC  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_CGC: wsprintf(t, "TUP CGC  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_NNC: wsprintf(t, "TUP NNC  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_ADI: wsprintf(t, "TUP ADI  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_CFL: wsprintf(t, "TUP CFL  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_SSB: wsprintf(t, "TUP SSB  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_UNN: wsprintf(t, "TUP UNN  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_LOS: wsprintf(t, "TUP LOS  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_SST: wsprintf(t, "TUP SST  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_ACB: wsprintf(t, "TUP ACB  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_DPN: wsprintf(t, "TUP DPN  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_EUM: wsprintf(t, "TUP EUM  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_ANU: wsprintf(t, "TUP ANU  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_ANC: wsprintf(t, "TUP ANC  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_ANN: wsprintf(t, "TUP ANN  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_CBK: wsprintf(t, "TUP CBK  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_CLF: wsprintf(t, "TUP CLF  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_RAN: wsprintf(t, "TUP RAN  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_FOT: wsprintf(t, "TUP FOT  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_CCL: wsprintf(t, "TUP CCL  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_RLG: wsprintf(t, "TUP RLG  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_BLO: wsprintf(t, "TUP BLO  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_BLA: wsprintf(t, "TUP BLA  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_UBL: wsprintf(t, "TUP UBL  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_UBA: wsprintf(t, "TUP UBA  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_CCR: wsprintf(t, "TUP CCR  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_RSC: wsprintf(t, "TUP RSC  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_MGB: wsprintf(t, "TUP MGB  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_MBA: wsprintf(t, "TUP MBA  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_MGU: wsprintf(t, "TUP MGU  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_MUA: wsprintf(t, "TUP MUA  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_HGB: wsprintf(t, "TUP HGB  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_HBA: wsprintf(t, "TUP HBA  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_HGU: wsprintf(t, "TUP HGU  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_HUA: wsprintf(t, "TUP HUA  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_GRS: wsprintf(t, "TUP GRS  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_GRA: wsprintf(t, "TUP GRA  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_SGB: wsprintf(t, "TUP SGB  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_SBA: wsprintf(t, "TUP SBA  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_SGU: wsprintf(t, "TUP SGU  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_SUA: wsprintf(t, "TUP SUA  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_ACC: wsprintf(t, "TUP ACC  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_MPM: wsprintf(t, "TUP MPM  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_OPR: wsprintf(t, "TUP OPR  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_SLB: wsprintf(t, "TUP SLB  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_STB: wsprintf(t, "TUP STB  CIC=%d:%d", wCicPcm, wCicTs); break;

		case C_TUP_MAL: wsprintf(t, "TUP MAL  CIC=%d:%d", wCicPcm, wCicTs); break;



		default:  wsprintf(t, "TUP  CIC=%d:%d", wCicPcm, wCicTs); break;

		}

		strcat(lpStr, t);

		switch (pTupHead->ucH1H0)

		{

		case C_TUP_IAM:

		case C_TUP_IAI:

			pU = (PUCHAR)pMsuBuf + sizeof(TUP_HEAD);

			u = *pU;   pU++;

			w2 = *((PWORD)pU); pU += 2;
#ifdef CONVERTHIGHLOW
			p_convert_ch = (PUCHAR)&w2;
			convert_ch = p_convert_ch[0];
			p_convert_ch[0] = p_convert_ch[1];
			p_convert_ch[1] = convert_ch;
#endif

			wsprintf(t, " CAT=%02x MP=%04x Called=", u, w2);

			len = strlen(t);

			for (w = 0, w2 = (w2 & 0xf000) >> 12; w < w2; w++)

			{

				r = w % 2;

				m = w / 2;

				t[len++] = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

			}

			t[len] = 0;

			strcat(lpStr, t);

			pU += (w2 + 1) / 2;



			if (pTupHead->ucH1H0 == C_TUP_IAI)

			{

				u = *pU; pU++;     //display 1st pointer octet

				wsprintf(t, " 1PO=%02x", u);

				strcat(lpStr, t);



				if ((u & 0x1f) == 0x10)

				{

					UCHAR u1st = *pU; pU++;     //display 1st pointer octet

					wsprintf(t, " Caller=%02x,", u1st);

					len = strlen(t);

					for (w = 0, w2 = (u1st & 0xf0) >> 4; w < w2; w++)

					{

						r = w % 2;

						m = w / 2;

						tt = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

						if (tt >= '0' && tt <= '9')

							t[len++] = tt;

					}

					t[len] = 0;

					strcat(lpStr, t);

					pU += (w2 + 1) / 2;

				}

				if (u & 0x04)
				{
					UCHAR u1st = *pU;
					char tt;
					pU++;
					wsprintf(t, " CallerID=%02x,", u1st);
					len = strlen(t);

					for (w = 0, w2 = (u1st & 0xf0) >> 4; w < w2; w++)
					{
						r = w % 2;
						m = w / 2;
						tt = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

						if (tt >= '0' && tt <= '9')
							t[len++] = tt;
					}

					t[len] = 0;

					strcat(lpStr, t);
					pU += (w2 + 1) / 2;
				}

				if (u & 0x20)
				{
					UCHAR ucOriCalleeIDFlag = *pU;
					char tt;
					pU++;
					wsprintf(t, " OriginalCallerID=%02x,", ucOriCalleeIDFlag);
					len = strlen(t);

					for (w = 0, w2 = (ucOriCalleeIDFlag & 0xf0) >> 4; w < w2; w++)
					{
						r = w % 2;
						m = w / 2;
						tt = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

						if (tt >= '0' && tt <= '9')
							t[len++] = tt;
					}

					t[len] = 0;

					strcat(lpStr, t);
					pU += (w2 + 1) / 2;
				}


			}

			break;
		//+++START+++added by ym for DS-36141 Q22：信令消息的解析，比如GSM消息中的号码需要解析 2015/5/14
		case C_TUP_GSM:
			
			pU = (PUCHAR)pMsuBuf + sizeof(TUP_HEAD);
			u = *pU;   pU++;
			wsprintf(t, " RSPT=%02x", u);
			strcat(lpStr, t);
			//主叫用户类别
			if ((u & 0x01) == 0x01)
			{
				UCHAR u1st = *pU; pU++;     //display 主叫用户类别
				wsprintf(t, " CAT=%02x", u1st);
				strcat(lpStr, t);
			}
			//主叫用户线标识
			if ((u & 0x02) == 0x02)
			{
				UCHAR u1st = *pU; pU++;     //display 1st pointer octet

				wsprintf(t, " Caller=%02x,", u1st);

				len = strlen(t);

				for (w = 0, w2 = (u1st & 0xf0) >> 4; w < w2; w++)
				{

					r = w % 2;

					m = w / 2;

					tt = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

					if (tt >= '0' && tt <= '9')

						t[len++] = tt;

				}

				t[len] = 0;

				strcat(lpStr, t);

				pU += (w2 + 1) / 2;
			}
			//来话中继和转接交换局标识
			if ((u & 0x04) == 0x04)
			{
				UCHAR u1st = *pU; pU++;     //display 1st pointer octet

				wsprintf(t, " Exchange=%02x,", u1st);

				len = strlen(t);

				for (w = 0, w2 = (u1st & 0xf0) >> 4; w < w2; w++)
				{

					r = w % 2;

					m = w / 2;

					tt = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

					if (tt >= '0' && tt <= '9')

						t[len++] = tt;

				}

				t[len] = 0;

				strcat(lpStr, t);

				pU += (w2 + 1) / 2;

				u1st = *pU; pU++;     //display 1st pointer octet

				wsprintf(t, " Incoming Trunk=%02x,", u1st);

				len = strlen(t);

				for (w = 0, w2 = (u1st & 0xf0) >> 4; w < w2; w++)
				{

					r = w % 2;

					m = w / 2;

					tt = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

					if (tt >= '0' && tt <= '9')

						t[len++] = tt;

				}

				t[len] = 0;

				strcat(lpStr, t);

				pU += (w2 + 1) / 2;

			}
			//来话中继和转接交换局标识
			if ((u & 0x08) == 0x08)
			{
				UCHAR ucOriCalleeIDFlag = *pU;
				char tt;
				pU++;
				wsprintf(t, " OriginalCallerID=%02x,", ucOriCalleeIDFlag);
				len = strlen(t);

				for (w = 0, w2 = (ucOriCalleeIDFlag & 0xf0) >> 4; w < w2; w++)
				{
					r = w % 2;
					m = w / 2;
					tt = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);

					if (tt >= '0' && tt <= '9')
						t[len++] = tt;
				}

				t[len] = 0;

				strcat(lpStr, t);
				pU += (w2 + 1) / 2;
			}
			break;
		//+++END+++added by ym for DS-36141 Q22：信令消息的解析，比如GSM消息中的号码需要解析 2015/5/14
		case C_TUP_GRS:

		case C_TUP_GRA:

		case C_TUP_MGB:

		case C_TUP_MBA:

		case C_TUP_MGU:

		case C_TUP_MUA:

		case C_TUP_HGB:

		case C_TUP_HBA:

		case C_TUP_HGU:

		case C_TUP_HUA:

		case C_TUP_SGB:

		case C_TUP_SBA:

		case C_TUP_SGU:

		case C_TUP_SUA:

			pU = (PUCHAR)pMsuBuf + sizeof(TUP_HEAD);

			len = *pU;

			pU++;

			wsprintf(t, " Range=%02x", len);

			strcat(lpStr, t);

			if (len != 0 && pTupHead->ucH1H0 != C_TUP_GRS)

			{

				strcat(lpStr, " State=");

				len = (len + 1) / 8 + (((len + 1) % 8 == 0) ? 0 : 1);

				for (r = 0; r < len; r++)

				{

					wsprintf(t, "%02x ", pU[r]);

					strcat(lpStr, t);

				}

			}

			break;



		default:

			for (w = 10; w < wLength; w++)

			{

				wsprintf(t, " %02x", pMsuBuf[w]);

				strcat(lpStr, t);

			}

			break;

		}

		break;



	case SIO_ISUP:

		ucSls = pMsuBuf[7];
		ucMsgNum = pMsuBuf[10];
		wCicPcm = GetCicPcm(&pMsuBuf[8]);
		wCicTs = (WORD)GetCicTs(&pMsuBuf[8]);

		switch (ucMsgNum)
		{
		case C_ISUP_IAM: wsprintf(t, "ISUP IAM   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_SAM: wsprintf(t, "ISUP SAM   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_INR: wsprintf(t, "ISUP INR   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_INF: wsprintf(t, "ISUP INF   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_COT: wsprintf(t, "ISUP COT   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_ACM: wsprintf(t, "ISUP ACM   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_CON: wsprintf(t, "ISUP CON   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_FOT: wsprintf(t, "ISUP FOT   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_ANM: wsprintf(t, "ISUP ANM   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_REL: wsprintf(t, "ISUP REL   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_SUS: wsprintf(t, "ISUP SUS   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_RES: wsprintf(t, "ISUP RES   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_RLC: wsprintf(t, "ISUP RLC   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_CCR: wsprintf(t, "ISUP CCR   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_RSC: wsprintf(t, "ISUP RSC   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_BLO: wsprintf(t, "ISUP BLO   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_UBL: wsprintf(t, "ISUP UBL   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_BLA: wsprintf(t, "ISUP BLA   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_UBA: wsprintf(t, "ISUP UBA   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_GRS: wsprintf(t, "ISUP GRS   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_CGB: wsprintf(t, "ISUP CGB   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_CGU: wsprintf(t, "ISUP CGU   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_CGBA: wsprintf(t, "ISUP CGBA  SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_CGUA: wsprintf(t, "ISUP CGUA  SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_CMRJ: wsprintf(t, "ISUP CMRJ  SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_CMC: wsprintf(t, "ISUP CMC   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_CMR: wsprintf(t, "ISUP CMR   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_FAR: wsprintf(t, "ISUP FAR   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_FAA: wsprintf(t, "ISUP FAA   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_FRJ: wsprintf(t, "ISUP FRJ   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_LBA: wsprintf(t, "ISUP LBA   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_DRS: wsprintf(t, "ISUP DRS   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_PAM: wsprintf(t, "ISUP PAM   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_GRA: wsprintf(t, "ISUP GRA   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_CQM: wsprintf(t, "ISUP CQM   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_CQR: wsprintf(t, "ISUP CQR   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_CPG: wsprintf(t, "ISUP CPG   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		//case C_ISUP_UUI: wsprintf(t, "ISUP UUI   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_UCIC: wsprintf(t, "ISUP UCIC  SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_CFN: wsprintf(t, "ISUP CFN   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_OLM: wsprintf(t, "ISUP OLM   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_CHG: wsprintf(t, "ISUP CHG   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_NRM: wsprintf(t, "ISUP NRM   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_FAC: wsprintf(t, "ISUP FAC   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_UPT: wsprintf(t, "ISUP UPT   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_UPA: wsprintf(t, "ISUP UPA   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_IDM: wsprintf(t, "ISUP IDM   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_IDR: wsprintf(t, "ISUP IDR   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_SGM: wsprintf(t, "ISUP SGM   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_LPP: wsprintf(t, "ISUP LPP   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_TLS: wsprintf(t, "ISUP TLS   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		case C_ISUP_MPM: wsprintf(t, "ISUP MPM   SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;

		default:   wsprintf(t, "ISUP  SLS=%02x, CIC=%d:%d", ucSls, wCicPcm, wCicTs); break;
		}

		strcat(lpStr, t);

		pU = pMsuBuf + 11;
		wV += 11;

		switch (ucMsgNum)
		{
		case C_ISUP_IAM:
			u = *pU;   //接续性质指示码
			pU++; wV++;

			if (wV >= wLength)break;

			w = *(PWORD)pU; //前向呼叫指示码
#ifdef CONVERTHIGHLOW
			p_convert_ch = (PUCHAR)&w;
			convert_ch = p_convert_ch[0];
			p_convert_ch[0] = p_convert_ch[1];
			p_convert_ch[1] = convert_ch;
#endif

			pU += 2; wV += 2;

			r = *pU;   //主叫用户类别

			pU++; wV++;

			if (wV >= wLength)break;

			m = *pU;   //传输媒介要求

			wsprintf(t, " NOCI=%02x, FCI=%04x, CAT=%02x, TMR=%02x,", u, w, r, m);

			strcat(lpStr, t);

			pU += 3; wV += 3;

			w = *pU;   //被叫号码段长度

			if (w > 2)
			{
				pU++; wV++;

				if (wV >= wLength)break;

				u = *pU;   //地址性质指示码

				pU++; wV++;

				if (wV >= wLength)break;

				r = *pU;   //号码计划

				wsprintf(t, " Called=%02x %02x, ", r, u);

/*#ifdef CONVERTHIGHLOW
				wsprintf(t, " Called=%02x %02x, ", r, u);
#else
				wsprintf(t, " Called=%02x %02x, ", u, r);
#endif*/


				pU++; wV++;

				if (wV >= wLength)break;

				len = strlen(t);

				w -= 2;    //减去头上两个字节

				if (u & 0x80)
				{
					w = w * 2 - 1;
				}
				else
				{
					w = w * 2;
				}

				if (w > 50) //异常消息！
				{
					break;
				}

				for (u = 0; u < w; u++)
				{
					r = u % 2;
					m = u / 2;
					t[len++] = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);
				}

				t[len] = 0;


				strcat(lpStr, t);
			}
			else
			{
				//rcv error msu
				strcat(lpStr, ",CalledID Len Error:");
				for (int cid = 0; cid <= w; cid++)
				{
					wsprintf(t, " %02x", *(pU + cid));
					strcat(lpStr, t);
				}
				pU++; wV++;
			}
			pU += (w + 1) / 2; wV += (w + 1) / 2;

			//取主叫号码,若非主叫号码就简单打印出

			while ((*pU) && (wV < wLength))
			{
				if (*pU == C_ISUP_PARAM_CGPN)
				{
					pU++; wV++;

					if (wV >= wLength)break;

					w = *pU; //主叫号码部分长度

					pU++; wV++;

					if (wV >= wLength)break;

					u = *pU; //地址性质指示码

					pU++; wV++;

					if (wV >= wLength)break;

					r = *pU; //号码计划

					wsprintf(t, ", Caller=%02x %02x, ", r, u);
/*#ifdef CONVERTHIGHLOW
					wsprintf(t, ", Caller=%02x %02x, ", r, u);
#else
					wsprintf(t, ", Caller=%02x %02x, ", u, r);
#endif*/


					w -= 2;  //减去头上两个字节

					if (u & 0x80)
					{
						w = 2 * w - 1;
					}
					else
					{
						w = 2 * w;
					}

					pU++; wV++;

					if (wV >= wLength)break;

					len = strlen(t);

					if (w > 50) //异常消息！
					{
						break;
					}

					for (u = 0; u < w; u++)
					{
						r = u % 2;
						m = u / 2;
						t[len++] = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);
					}

					t[len] = 0;

					strcat(lpStr, t);
					pU += (w + 1) / 2; wV += (w + 1) / 2;
				}
				else
				{
					u = *pU; //参数
					pU++; wV++;

					if (wV >= wLength)break;

					w = *pU; //长度

					pU++; wV++;

					if (wV >= wLength)break;

					wsprintf(t, ", PARAM(%02x)=", u);

					strcat(lpStr, t);

					if (w > 50) //异常消息！
					{
						break;
					}

					for (u = 0; u < w; u++)
					{
						wsprintf(t, " %02x", *pU);
						pU++; wV++;

						if (wV >= wLength)break;

						strcat(lpStr, t);
					}
				}
			}

			break;

		case C_ISUP_SAM:
			u = *pU;
			pU += u; wV += u;
			w = *pU;     //后续号码的长度
			pU++; wV++;
			u = *pU;     //奇偶
			wsprintf(t, "Back Number=");
			pU++; wV++;
			len = strlen(t);
			w--;      //减去头上一个字节

			if (u & 0x80)
			{
				w = 2 * w - 1;
			}
			else
			{
				w = 2 * w;
			}

			if (w > 50) //异常消息！
			{
				break;
			}

			for (u = 0; u < w; u++)
			{
				r = u % 2;
				m = u / 2;
				t[len++] = 0x30 + ((r == 0) ? (*(pU + m)) & 0x0f : ((*(pU + m)) & 0xf0) >> 4);
			}

			t[len] = 0;

			strcat(lpStr, t);
			strcat(lpStr, ", Back Data:");
			pU += (w + 1) / 2; wV += (w + 1) / 2;

			if (wV >= wLength)break;
			wV = wLength - wV; //打印出余下部分数据

			for (w = 0; w < wV; w++)
			{
				wsprintf(t, " %02x", *pU);
				pU++;
				strcat(lpStr, t);
			}

			break;

		case C_ISUP_ACM:
			w = *(PWORD)pU;     //后向呼叫指示码
#ifdef CONVERTHIGHLOW
			p_convert_ch = (PUCHAR)&w;
			convert_ch = p_convert_ch[0];
			p_convert_ch[0] = p_convert_ch[1];
			p_convert_ch[1] = convert_ch;
#endif
			wsprintf(t, " BCI=%04x, Back Data:", w);
			strcat(lpStr, t);
			pU += 2; wV += 2;
			if (wV >= wLength)break;
			wV = wLength - wV; //打印出余下部分数据

			for (w = 0; w < wV; w++)
			{
				wsprintf(t, " %02x", *pU);
				pU++;
				strcat(lpStr, t);
			}

			break;

		case C_ISUP_CPG:
			u = *pU;   //事件信息
			wsprintf(t, " EI=%02x, Back Data:", u);
			strcat(lpStr, t);
			pU++; wV++;
			if (wV >= wLength)break;
			wV = wLength - wV;  //打印出余下部分数据

			for (w = 0; w < wV; w++)
			{
				wsprintf(t, " %02x", *pU);
				pU++;
				strcat(lpStr, t);
			}

			break;

		case C_ISUP_INR:
			w = *(PWORD)pU;  //信息请求指示码
#ifdef CONVERTHIGHLOW
			p_convert_ch = (PUCHAR)&w;
			convert_ch = p_convert_ch[0];
			p_convert_ch[0] = p_convert_ch[1];
			p_convert_ch[1] = convert_ch;
#endif
			wsprintf(t, " IRI=%04x, Back Data:", w);
			strcat(lpStr, t);
			pU += 2; wV += 2;
			if (wV >= wLength)break;
			wV = wLength - wV; //打印出余下部分数据

			for (w = 0; w < wV; w++)
			{
				wsprintf(t, " %02x", *pU);
				pU++;
				strcat(lpStr, t);
			}

			break;

		case C_ISUP_INF:
			w = *(PWORD)pU;  //信息指示码
#ifdef CONVERTHIGHLOW
			p_convert_ch = (PUCHAR)&w;
			convert_ch = p_convert_ch[0];
			p_convert_ch[0] = p_convert_ch[1];
			p_convert_ch[1] = convert_ch;
#endif
			wsprintf(t, " II=%04x, Back Data:", w);
			strcat(lpStr, t);
			pU += 2; wV += 2;
			if (wV >= wLength)break;
			wV = wLength - wV; //打印出余下部分数据

			for (w = 0; w < wV; w++)
			{
				wsprintf(t, " %02x", *pU);
				pU++;
				strcat(lpStr, t);
			}

			break;

		case C_ISUP_CON:
			w = *(PWORD)pU;
#ifdef CONVERTHIGHLOW
			p_convert_ch = (PUCHAR)&w;
			convert_ch = p_convert_ch[0];
			p_convert_ch[0] = p_convert_ch[1];
			p_convert_ch[1] = convert_ch;
#endif
			wsprintf(t, " BCI=%04x, Back Data:", w);
			strcat(lpStr, t);
			pU += 2; wV += 2;
			if (wV >= wLength)break;
			wV = wLength - wV; //打印出余下部分数据

			for (w = 0; w < wV; w++)
			{
				wsprintf(t, " %02x", *pU);
				pU++;
				strcat(lpStr, t);
			}

			break;

		/*case C_ISUP_UUI:
			u = *pU;
			pU += u; wV += u;
			u = *pU;
			pU++; wV++;
			strcat(lpStr, " UTUINF="); //用户至用户信息

			for (r = 0; r < u; r++)
			{
				wsprintf(t, " %02x", *pU);
				pU++; wV++;
				strcat(lpStr, t);
			}

			strcat(lpStr, ", Back Data:");

			if (wV >= wLength)break;
			wV = wLength - wV; //打印出余下部分数据

			for (w = 0; w < wV; w++)
			{
				wsprintf(t, " %02x", *pU);
				pU++;
				strcat(lpStr, t);
			}

			break;*/

		case C_ISUP_REL:
			u = *pU;
			pU += u; wV += u;
			u = *pU; //原因指示码部分长度
			pU++; wV++;
			strcat(lpStr, " Reason code:");

			for (w = 0; w < u; w++)
			{
				wsprintf(t, " %02x", *pU);
				pU++; wV++;
				strcat(lpStr, t);
			}

			strcat(lpStr, ", Back Data:");

			if (wV >= wLength)break;
			wV = wLength - wV; //打印出余下部分数据

			for (w = 0; w < wV; w++)
			{
				wsprintf(t, " %02x", *pU);
				pU++;
				strcat(lpStr, t);
			}

			break;

			//Group Msg
		case C_ISUP_CQR:
			u = *pU;   //范围和状态部分指针
			pU += u;
			u = *pU;   //范围和状态部分的长度
			pU++;
			u = *pU;   //范围部分数据
			wsprintf(t, " Range=%02x, Circuit state indication=", u);
			strcat(lpStr, t);
			pU++;
			u = *pU;   //电路状态指示码的长度
			pU++;

			for (r = 0; r < u; r++)
			{
				wsprintf(t, " %02x", *pU);
				pU++;
				strcat(lpStr, t);
			}

			break;

		case C_ISUP_GRA:
			u = *pU;   //范围和状态位置指针
			pU += u;
			u = *pU;   //范围和状态段的长度
			pU++;
			r = *pU;   //范围
			wsprintf(t, " Range=%02x, State=", r);
			strcat(lpStr, t);
			pU++;
			u--;

			for (r = 0; r < u; r++)
			{
				wsprintf(t, " %02x", *pU);
				pU++;
				strcat(lpStr, t);
			}

			break;

		case C_ISUP_CGB:
		case C_ISUP_CGU:
		case C_ISUP_CGBA:
		case C_ISUP_CGUA:
			u = *pU;   //电路群监视消息类型指示码
			wsprintf(t, " Interdiction type=%02x", u);
			strcat(lpStr, t);
			pU++;
			u = *pU;   //范围和状态指针
			pU += u;
			u = *pU;   //范围和状态段长度
			pU++;
			r = *pU;   //范围
			wsprintf(t, " Range=%02x, State=", r);
			strcat(lpStr, t);
			pU++;
			u--;

			for (r = 0; r < u; r++)
			{
				wsprintf(t, " %02x", *pU);
				pU++;
				strcat(lpStr, t);
			}

			break;

		case C_ISUP_GRS:
		case C_ISUP_CQM:
			pU += 2;
			u = *pU;
			wsprintf(t, " Range=%02x", u);
			strcat(lpStr, t);
			break;

		default:

			for (w = 11; w < wLength; w++)
			{
				wsprintf(t, " %02x", pMsuBuf[w]);
				strcat(lpStr, t);
			}

			break;
		}

		break;



	case SIO_DUP1:

		strcat(lpStr, "DUP1 ");

		for (w = 7; w < wLength; w++)

		{

			wsprintf(t, " %02x", pMsuBuf[w]);

			strcat(lpStr, t);

		}

		break;



	case SIO_DUP2:

		strcat(lpStr, "DUP2 ");

		for (w = 7; w < wLength; w++)

		{

			wsprintf(t, " %02x", pMsuBuf[w]);

			strcat(lpStr, t);

		}

		break;



	default:

		strcat(lpStr, " ");

		for (w = 0; w < wLength; w++)

		{

			wsprintf(t, " %02x", pMsuBuf[w]);

			strcat(lpStr, t);

		}

		break;

	}

	return TRUE;

}
//+++END+++added by ym for DS-35415 翻译SS7，SS7客户端信令输出到syslog 2015/05/11	


void SS7_OnSysToDllCmd(PBOARD_INFO pB, PFIFOMSGITEM pItem)
{
    //UCHAR ucLocalPcmNo = pB->ucLocalPcmNo[pItem->Head.wPara];
	UCHAR ucSs7LinkId = pItem->Head.wPara;

    int   n;
	int nLinkId=-1;
    PSS7LINK pL = NULL;
	MTP2_STATUS *ptr_mtp2_status;
	int _xor;

	char szStr[4096] = { 0 };

/*

    if (ucLocalPcmNo == UNDEFINED_LOCALPCMNO || PcmInfo[ucLocalPcmNo].nState != PCM_USABLE)
        return;

    for (n = 0; n < nMaxSs7Link; n++)
	{
        if (Ss7Link[n].ucLocalPcmNo == ucLocalPcmNo)
		{
            pL = &Ss7Link[n];
			nLinkId=n;	//record the link id
			break;
		}
	}
	
    if (pL == NULL) return;
	*/

	
	if (ucSs7LinkId >= pB->totoal_borad_ss7link) return;
	n = pB->gobal_ss7link_index[ucSs7LinkId];
	pL = &Ss7Link[n];

    switch (pItem->Head.ucCommand)
    {
    case SYS_SS7SendMsuCount:
        pL->ucL2TFreeItem += pItem->Msg.ucN[0];
        break;

    case SYS_SS7RcvMsu:
		if (nAppHandleMtp2Msu) {
			FIFOPush(&pL->Q_C2R, 0, pItem->Head.wDataLen -2, &pItem->Msg.ucN[2]);
			pL->ucCnt_DllRcvMsuDispatch++;

			if (nLinkId != -1)
			{
				//pop a event
				if (NO_EVENT != nEventWorkMode)
				{
					EventFilter(E_RCV_SS7Mtp2Msu, nLinkId, pItem->Head.wDataLen -2);
				}
			}
			
			if (nAppHandleMtp2Msu == 2)
			{
				ss7_l2tol3_event(n, MTP2_MSU_RX_IND, pItem->Head.wDataLen -2, &pItem->Msg.ucN[2]);
			}
		}
		else {
			FIFO_AppendMsg(pL->pQ_L2R,
						   sizeof(FIFOMSGHEAD) + pItem->Head.wDataLen,
						   (PUCHAR)pItem);
		}
        break;

    case SYS_SS7ChoMsu:
		if (nAppHandleMtp2Msu) 
		{
			FIFOPush(&pL->Q_C2R, 1, pItem->Head.wDataLen -2, &pItem->Msg.ucN[2]);
			pL->ucCnt_DllChoMsuDispatch++;
			if (nAppHandleMtp2Msu == 2)
			{
				ss7_l2tol3_event(n, SS7_MTP2_RTVD_MSG, pItem->Head.wDataLen -2, &pItem->Msg.ucN[2]);			
			}
		}
		else
		{
			FIFO_AppendMsg(pL->pQ_L2Cho,
				sizeof(FIFOMSGHEAD) + pItem->Head.wDataLen,
				(PUCHAR)pItem);
		}
        break;

    case SYS_SS7RcvMtp2Status:
		if (nAppHandleMtp2Msu == 2) {
			ptr_mtp2_status = (MTP2_STATUS *)pItem->Msg.wN;
			
			if (ptr_mtp2_status->Change_Move_Completed == 1 &&  pL->OldMtp2Status.Poc_Obstacle == 0)
			{
				if (pL->L3_command.ChangeOver == 1)
				{
					pL->L3_command.ChangeOver = 0;
					pL->update_cmd = 1;
				}

				if (pL->L3_command.EmergencyChangeOver == 1)
				{
					pL->L3_command.EmergencyChangeOver = 0;
					pL->update_cmd = 1;
				}
				
				ss7_l2tol3_event(n, SS7_MTP2_RTVL_COMPL, 0, NULL);
			}

			if (ptr_mtp2_status->Poc_Obstacle != pL->OldMtp2Status.Poc_Obstacle)
			{
				_xor = (ptr_mtp2_status->Poc_Obstacle & 0x02)^(pL->OldMtp2Status.Poc_Obstacle & 0x2);
				if (_xor) {
					if ((ptr_mtp2_status->Poc_Obstacle & 0x02))
						ss7_l2tol3_event(n, SS7_MTP2_REM_PR_OUT, 0, NULL);
					else
						ss7_l2tol3_event(n, SS7_MTP2_REM_PR_OK, 0, NULL);
				}
			}

			if (ptr_mtp2_status->Link_Status == 5 && pL->OldMtp2Status.Link_Status < 5)
			{
				ss7_l2tol3_event(n, SS7_MTP2_IN_SVC, 0, NULL);
			}
			else if ((pL->OldMtp2Status.L2_Obstacle != ptr_mtp2_status->L2_Obstacle && ptr_mtp2_status->L2_Obstacle > 0) ||
				(pL->OldMtp2Status.LSC_Link_Error == 1 && ptr_mtp2_status->LSC_Link_Error == 0))
			{
				ss7_l2tol3_event(n, SS7_MTP2_OUT_SVC, 0, NULL);
			}

			memcpy((void *) &pL->OldMtp2Status, (void *) pItem->Msg.wN, sizeof(MTP2_STATUS));
			pL->ucCnt_DllMtp2StatusDispatch++;
		}
		else
		{
			FIFO_AppendMsg(pL->pQ_L2Status,
				sizeof(FIFOMSGHEAD) + pItem->Head.wDataLen,
				(PUCHAR)pItem);
		}
        break;

    case SYS_SS7RcvMtp2ErrCode:
        //注：因服务器并未实际处理本消息，故暂时屏蔽下列代码 by cxg, 2002.12.06
//  FIFO_AppendMsg( pL->pQ_L2ErrCode,
//      sizeof(FIFOMSGHEAD)+pItem->Head.wDataLen,
//      (PUCHAR)pItem);
        break;
    }
}


int CalculateMaxSs7Link()
{
    int   k, t = 0;
    PSS7LINK pL;

	PBOARD_INFO pB;

    for (k = 0; k < nMaxPcm; k++)
    {
        if (PcmInfo[k].nState != PCM_USABLE) continue;

        if (PcmInfo[k].nSSx == 7 && PcmInfo[k].bTS16AsCircuit == 0)
        {
            pB = &Board[PcmInfo[k].nBId];

			for (int i=1; i<32; i++)
			{
				if(PcmInfo[k].nSs7SignalingTS & (1<<i))
				{
					if (t >= MAX_SS7LINK)
					{
						t++;
						continue;
					}
					
					Cfc.bEnMtp3SendL2Msu[t] = TRUE;
					
					pL = &Ss7Link[t];
					
					pL->bIsActive       = FALSE;
					pL->ucLocalPcmNo    = (UCHAR) k;
					pL->ss7_link_id = t;

					pB->gobal_ss7link_index[pB->totoal_borad_ss7link] = pL->ss7_link_id;
					pL->board_ss7link_index = pB->totoal_borad_ss7link;

					//DbgPrint("Ss7Link %d %d %d ", pL->ss7_link_id, PcmInfo[k].nBId, pB->totoal_borad_ss7link);

					pB->totoal_borad_ss7link++;

					

					pL->ucL2TFreeItem   = SS7_SENDMSU_MAXITEM;
					pL->pQ_L2Status     = NULL;
					pL->pQ_L2R          = NULL;
					pL->pQ_L2Cho        = NULL;
					pL->bQ_C2TAllocated = FALSE;
					pL->bQ_C2RAllocated = FALSE;
					
					pL->bChangingOver   = FALSE;  //add by wangjiang for cPCI 2003.4.23
					
					PcmInfo[k].nSs7LinkInedx = t; //append by xxb,2003.06.11.
					
					pL->ucCnt_DllChoMsuDispatch = 0;
					pL->ucCnt_DllRcvMsuDispatch = 0;
					pL->ucCnt_DllMtp2StatusDispatch = 0;
					pL->bBackStatusIndex = FALSE;//added by liuby for 双网关 05.2.1
					
					pL->L3_command.L3_L2_Indi = 0x0002;
					pL->L3_command.L3_L2_Emergy = 0x0001;
					pL->L3_command.L3_L2_Obstacle = 0x0000;
					pL->L3_command.ChangeOver = 0x0000;
					pL->L3_command.EmergencyChangeOver = 0x0000;
					pL->L3_command.AFSN = 0x0000;
					pL->L3_command.WATCHDOG = 0;
					
					pL->update_cmd = 0;
					
					t++;
				}
			}
        }
    }

    Cfc.bEnClientSend = TRUE;

    return t;
}


BOOL CheckSs7Support()
{
    int k;

    for (k = 0; k < nMaxPcm; k++)
    {
        if (PcmInfo[k].nState != PCM_USABLE) continue;
		if(-1 != PcmInfo[k].nBId) 
		{
			if(Board[PcmInfo[k].nBId].bRunAsSpy) continue;	//SC-2742 多卡多进程，监控卡蓝屏，监控卡（不支持SS7接续！，无需处理SS7 Server msg）
		}

        if (PcmInfo[k].nSSx == 7)
        {
            bHandleSs7Msg = TRUE;
            return bHandleSs7Msg;
        }
    }

    return FALSE;
}


BOOL ReadSs7ClientConfig(LPSTR lpFile)
{
    char strRead[50];
    LPCTSTR lpKey, lpSec;
    DWORD dwA, dwB, dwC, dwD, dwE, dwPort, dwClientId;
#ifdef __unix__  
    int  match_items;
#endif
    lpSec = "SS7";

	nAppHandleMtp2Msu = GetPrivateProfileInt(lpSec, "AppHandleMtp2Msu", 0, lpFile);
	if (nAppHandleMtp2Msu == 2) return TRUE;

    bAutoHandleTup = (BOOL) GetPrivateProfileInt(lpSec, "AutoHandleTup", 1, lpFile);
    bGetMsuOnAutoHandle = (BOOL) GetPrivateProfileInt(lpSec, "GetMsuOnAutoHandle", 0, lpFile);
    bDVSs7ClntProc = (BOOL) GetPrivateProfileInt(lpSec, "DebugViewSs7ClientProc", 0, lpFile);

    //added by ouyang for isup,2003.9.20
    bAutoHandleIsup = (BOOL) GetPrivateProfileInt(lpSec, "AutoHandleIsup", 1, lpFile);

    //--- start --- added by cxq for Tcap 2005.04.28
    bAutoHandleTcap = (BOOL) GetPrivateProfileInt(lpSec, "AutoHandleTcap", 1, lpFile);
    bAutoHandleSccp = (BOOL) GetPrivateProfileInt(lpSec, "AutoHandleSccp", 1, lpFile);
    //--- end --- added by cxq for Tcap 2005.04.28

	/*++start++ add by fangbo for DS-55104, 2017-07-13 */
	int mmfss7mes = (BOOL) GetPrivateProfileInt(lpSec, "MmfMessage", 0, lpFile);
	if (0 == mmfss7mes)   //未开启
	{
    	b_use_tcpip = (BOOL) GetPrivateProfileInt(lpSec, "UseTcpIp", 1, lpFile);
    	b_use_sctp = (BOOL) GetPrivateProfileInt(lpSec, "UseSctp", 0, lpFile);		
	}
	else if (1 == mmfss7mes)    //开启
	{
		b_use_tcpip = 0;
    	b_use_sctp = 0;
	}
	/*++end++ add by fangbo for DS-55104, 2017-07-13 */

    lpKey = "Ss7ServerIP";
    GetPrivateProfileString(lpSec, lpKey, "127.0.0.1:5150-0", strRead, sizeof(strRead) - 1, lpFile);  //by wy for multiport

    dwPort = 5150; //default port
    dwClientId = 0; //default client id
	dwE=0; //default server id

    //sscanf(strRead, "%d.%d.%d.%d:%d-%d", &dwA, &dwB, &dwC, &dwD, &dwPort, &dwClientId);
    sscanf(strRead, "%d.%d.%d.%d-%d:%d-%d", &dwA, &dwB, &dwC, &dwD, &dwE, &dwPort, &dwClientId);//++%dwE 识别serverIP add by wang_hui 2011/07/11
    MasterServerIp.field.dwA = dwA;
    MasterServerIp.field.dwB = dwB;
    MasterServerIp.field.dwC = dwC;
    MasterServerIp.field.dwD = dwD;
	MasterServerIp.field.dwE = dwE;
#ifdef __unix__ 
    match_items = sscanf(strRead, "%d.%d.%d.%d:%d-%d", &dwA, &dwB, &dwC, &dwD, &dwPort, &dwClientId);
    MasterServerIp.field.dwA = dwA;
    MasterServerIp.field.dwB = dwB;
    MasterServerIp.field.dwC = dwC;
    MasterServerIp.field.dwD = dwD;

    if (match_items < 5)
    {
        dwPort = 5150;
        dwClientId = 0;
    }
    else if (match_items < 6)
    {
        dwClientId = 0;
    }

#endif
    gw1_base_port = dwPort; //by wy for multiport

    gw1_client_id = dwClientId;

    if (MasterServerIp.dwIp == 0L)
    {
        wsprintf(szSsmErrMsg, "SS7-config error: \"%s=%s\"", lpKey, strRead);
		debug_print(LOG_ERR,szSsmErrMsg);
        return FALSE;
    }

    lpKey = "LocalIP";

	mmf_client_id = 0;

	GetPrivateProfileString(lpSec, lpKey, "127.0.0.1-0", strRead, sizeof(strRead) - 1, lpFile);
	sscanf(strRead, "%d.%d.%d.%d-%d", &dwA, &dwB, &dwC, &dwD, &mmf_client_id);
    LocalIp.field.dwA = dwA;
    LocalIp.field.dwB = dwB;
    LocalIp.field.dwC = dwC;
    LocalIp.field.dwD = dwD;

    if (LocalIp.dwIp == 0L)
    {
        wsprintf(szSsmErrMsg, "SS7-config error: \"%s=%s\"", lpKey, strRead);
		debug_print(LOG_ERR,szSsmErrMsg);
        return FALSE;
    }

    lpKey = "SecondServerIP";

    GetPrivateProfileString(lpSec, lpKey, "0.0.0.0:5150-0", strRead, sizeof(strRead) - 1, lpFile);
    dwPort = 5150; //default port
    dwClientId = 0;//default client
    sscanf(strRead, "%d.%d.%d.%d:%d-%d", &dwA, &dwB, &dwC, &dwD, &dwPort, &dwClientId);
    SlaveServerIp.field.dwA = dwA;
    SlaveServerIp.field.dwB = dwB;
    SlaveServerIp.field.dwC = dwC;
    SlaveServerIp.field.dwD = dwD;
#ifdef __unix__
    match_items = sscanf(strRead, "%d.%d.%d.%d:%d-%d", &dwA, &dwB, &dwC, &dwD, &dwPort, &dwClientId);
    SlaveServerIp.field.dwA = dwA;
    SlaveServerIp.field.dwB = dwB;
    SlaveServerIp.field.dwC = dwC;
    SlaveServerIp.field.dwD = dwD;

    if (match_items < 5)
    {
        dwPort = 5150;
        dwClientId = 0;
    }
    else if (match_items < 6)
    {
        dwClientId = 0;
    }

#endif

    gw2_base_port = dwPort;

    gw2_client_id = dwClientId;

    if (SlaveServerIp.dwIp == 0L)
    {
        bDblGtwy = FALSE; // 单网关方式

        Master.bMaster = TRUE;

#ifdef OS_MSWIN

        if (MasterServerIp.dwIp == LocalIp.dwIp) // 判定服务器与客户端的通信方式
            bUseMmf = TRUE;      // 使用MMF方式
        else
            bUseMmf = FALSE;     // 使用TCPIP方式

#elif defined(OS_UNIX)
        bUseMmf = b_use_tcpip ? FALSE : TRUE;

#endif
    }
    else
    {
        bDblGtwy = TRUE; // 双网关方式
        Master.bMaster = FALSE;
        Slave.bMaster = FALSE;
    }

    Master.ucIpId  = MASTER_IPID;

    Master.ucState = S_DISCONNECTED;

    Slave.ucIpId  = SLAVE_IPID;
    Slave.ucState = S_DISCONNECTED;

//++Start++added by ouyang for isup,2003.9.20
    int nTotal, i, j;
    lpKey = "TotalIsupPcm";
    nTotal = GetPrivateProfileInt(lpSec, lpKey, 0, lpFile);

	if ((nTotal<0) || (nTotal>nMaxPcm) || nTotal>MAX_ISUP_LINK)
    {
		wsprintf(szSsmErrMsg,"SS7-config error: \"%s=%d\"",lpKey,nTotal);
		debug_print(LOG_ERR,szSsmErrMsg);
        return FALSE;
    }

    for (i = 0; i < nTotal; i++)
    {
        char str[100];
        wsprintf(str, "IsupPcm[%d]", i);
        lpKey = str;
        GetPrivateProfileString(lpSec, lpKey, "LocalPcm[-1]", strRead, 20, lpFile);
        sscanf(strRead, "LocalPcm[%d]", &j);

        if ((j < 0) || (j >= nMaxPcm))
        {
            wsprintf(szSsmErrMsg, "SS7-config error: \"%s=%s\"", lpKey, strRead);
			debug_print(LOG_ERR,szSsmErrMsg);
            return FALSE;
        }

        PPCM_INFO  p = &PcmInfo[j];

        if (p->nSSx != 7)
        {
            wsprintf(szSsmErrMsg, "SS7-config error: \"%s=%s\"", lpKey, strRead);
			debug_print(LOG_ERR,szSsmErrMsg);
            return FALSE;
        }

        p->nSs7_XUP = 1;
    }

    //如果没有定义ISUP话路PCM，则自动处理ISUP为FALSE
    if (nTotal == 0)
        bAutoHandleIsup = FALSE ;
    else
        bAutoHandleIsup = (BOOL) GetPrivateProfileInt(lpSec, "AutoHandleIsup", 1, lpFile);

//++End++added by ouyang for isup,2003.9.20

    return TRUE;
}



BOOL StartSs7Handler(LPSTR fnShConfig)
{
	int   k;
	DWORD  dwLen;
	char  szDllFile[50], szFifoName[20];
	PSS7LINK pL;

	bXXXClntDllLoaded  = FALSE; //added by xxh for 重复关闭, 2004.3.8
	bXXXClntDllStarted = FALSE; //added by xxh for 重复关闭, 2004.3.8

	InitDpcList();
	InitSs7LinkStatus();//added by ouyang for 提供链路状态,2004.7.7

	//本函数读取配置文件，并设置bDblGtwy和bUseMmf的值

	if (!ReadSs7ClientConfig(fnShConfig)) return FALSE;

	if (nAppHandleMtp2Msu == 2)
	{
		bQ_C4RAllocated = FALSE;
		bQ_C4SysCmdAllocated[MASTER_IPID] = FALSE;
		bQ_C4SysCmdAllocated[SLAVE_IPID] = FALSE;
	}
	else
	{
		if (!FIFOInit(&Q_C4R, 2000, 40960, TCPIPMSGLEN, "Q_C4R"))
		{
			CloseSs7Handler();
			strcpy(szSsmErrMsg, "can not allocate memory for SS7 UP-MSU-QUEUE!");
			debug_print(LOG_ERR,szSsmErrMsg);
			return FALSE;
		}
		
		bQ_C4RAllocated = TRUE;
		
		wsprintf(szFifoName, "Q_C4SysCmd[MASTER]");
		
		if (!FIFOInit(&Q_C4SysCmd[MASTER_IPID], 600, 600*6, 20 + 2, szFifoName))
		{
			CloseSs7Handler();
			strcpy(szSsmErrMsg, "can not allocate memory for SS7 SSM-command queue!");
			debug_print(LOG_ERR,szSsmErrMsg);
			return FALSE;
		}
		
		bQ_C4SysCmdAllocated[MASTER_IPID] = TRUE;
		
		wsprintf(szFifoName, "Q_C4SysCmd[SLAVE]");
		
		if (bDblGtwy && !FIFOInit(&Q_C4SysCmd[SLAVE_IPID], 600, 600*4, 5 + 2, szFifoName))
		{
			CloseSs7Handler();
			strcpy(szSsmErrMsg, "can not allocate memory for SS7 SSM-command queue!");
			debug_print(LOG_ERR,szSsmErrMsg);
			return FALSE;
		}
		
		bQ_C4SysCmdAllocated[SLAVE_IPID] = TRUE;
	}


	if ((nMaxSs7Link = CalculateMaxSs7Link()))
	{
		if (nMaxSs7Link > MAX_SS7LINK)
		{
			CloseSs7Handler();
			wsprintf(szSsmErrMsg, "Total SS7-LINK(=%d) out of range", nMaxSs7Link);
			debug_print(LOG_ERR,szSsmErrMsg);
			return FALSE;
		}

		for (k = 0; k < nMaxSs7Link; k++)
		{
			pL = &Ss7Link[k];

			//初始化队列Q_C2T
			wsprintf(szFifoName, "Q_C2T[%d]", k);

			if (!FIFOInit(&pL->Q_C2T, SSM_C2T_BUF / 15, SSM_C2T_BUF, MAX_SS7MSUBYTES, szFifoName))
			{
				CloseSs7Handler();
				strcpy(szSsmErrMsg, "can not allocate memory for SS7 C2 queue!");
				debug_print(LOG_ERR,szSsmErrMsg);
				return FALSE;
			}

			pL->bQ_C2TAllocated = TRUE;

			wsprintf(szFifoName,"Q_C2R[%d]",k);
			if(!FIFOInit(&pL->Q_C2R, SSM_C2T_BUF/10, SSM_C2T_BUF, MAX_SS7MSUBYTES, szFifoName))
			{
				CloseSs7Handler();
				strcpy(szSsmErrMsg,"can not allocate memory for SS7 C2 queue!");
				debug_print(LOG_ERR,szSsmErrMsg);
				return FALSE;
			}
			pL->bQ_C2RAllocated = TRUE;

			//初始化队列pQ_L2Status
			wsprintf(szFifoName, "pQ_L2Status[%d]", k);
			dwLen = (DWORD)(sizeof(MTP2_STATUS) + sizeof(FIFOMSGHEAD)) * SS7_L2STATUS_MAXITEM;
			pL->pQ_L2Status = FIFO_AllocMem(szFifoName, dwLen, szSsmErrMsg);

			if (pL->pQ_L2Status == NULL)
			{
				CloseSs7Handler();
				return FALSE;
			}

			//初始化队列pQ_L2R
			wsprintf(szFifoName, "Q_L2R[%d]", k);

			pL->pQ_L2R = FIFO_AllocMem(szFifoName, MAX_SS7MSUBYTES * SS7_L2RCVMSU_MAXITEM, szSsmErrMsg);

			if (pL->pQ_L2R == NULL)
			{
				CloseSs7Handler();
				return FALSE;
			}

			//初始化队列pQ_L2Cho
			wsprintf(szFifoName, "Q_L2Cho[%d]", k);

			pL->pQ_L2Cho = FIFO_AllocMem(szFifoName, MAX_SS7MSUBYTES * SS7_L2RCVMSU_MAXITEM, szSsmErrMsg);

			if (pL->pQ_L2Cho == NULL)
			{
				CloseSs7Handler();
				return FALSE;
			}
		}
	}

	if (!(nAppHandleMtp2Msu == 2))
	{
#ifdef OS_MSWIN
	if (bDblGtwy)      strcpy(szDllFile, "TcpClnt.DLL"); // 双网关方式
	else if (bUseMmf)  strcpy(szDllFile, "MMFClnt.DLL"); // 单网关方式 && MMF方式
	else              strcpy(szDllFile, "TcpClnt.DLL"); // 单网关方式 && TCPIP方式

#elif defined(OS_UNIX)
	{
		if (b_use_sctp) {
			strcpy(szDllFile, "libSctpClnt.so");
		} else if (b_use_tcpip){
			strcpy(szDllFile, "libTcpClnt.so"); 
		} else  strcpy(szDllFile, "libMmfClnt.so"); 
	}

#endif
	if (!LoadDllTcpClient(szDllFile, szSsmErrMsg))
	{
		CloseSs7Handler();
		return FALSE;
	}

	bXXXClntDllLoaded = TRUE;

	if(bUseMmf)
	{
		if(!StartTcpClient(&MasterServerIp,&SlaveServerIp, &LocalIp, Ss7EvtHandler, mmf_client_id, szSsmErrMsg))
		{
			CloseSs7Handler();
			return FALSE;
		}
	}
	else
	{
#ifdef OS_MSWIN
		if(!StartTcpClient(&MasterServerIp, &SlaveServerIp, &LocalIp, Ss7EvtHandler, bDVSs7ClntProc, szSsmErrMsg))
		{
			CloseSs7Handler();
			return FALSE;
		}
#elif defined(OS_UNIX)
		if (!StartTcpClient_linux(&MasterServerIp, gw1_base_port, gw1_client_id, &SlaveServerIp, gw2_base_port, gw2_client_id,&LocalIp,Ss7EvtHandler, bDVSs7ClntProc, szSsmErrMsg))
		{
			char errmsg[50];
			sprintf(errmsg,"StartTcpClient fail\n");
			debug_print(LOG_ERR,errmsg);
			CloseSs7Handler();
			return FALSE;
		}
#endif
	}

	
	bXXXClntDllStarted = TRUE;
	}

	return TRUE;
}

void CloseSs7Api()
{
    bEnSs7Api = FALSE;
}

void OpenSs7Api()
{
    bEnSs7Api = TRUE;
}
BOOL ValidateSs7Api(int mtp2api = 0);
BOOL ValidateSs7Api(int mtp2api)
{
    if (!bEnSs7Api)
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Unsupported operation!");
		debug_print(LOG_ERR,szSsmErrMsg);
#ifdef SHP_A3_TRACE 
		APIDEBUG_PROLOG();
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        APIDEBUG_APPEND_ERRMSG
#endif
        return FALSE;
    }

    if (!mtp2api)
	{
		if (nMaxDpc <= 0)
		{
			wErrorCode = C_ERROR_OP_UNOPENED;
			wsprintf(szSsmErrMsg, "Operation not open because DPC not available!");
			debug_print(LOG_ERR,szSsmErrMsg);
#ifdef SHP_A3_TRACE 
			APIDEBUG_PROLOG();
			*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
			APIDEBUG_APPEND_ERRMSG
#endif
			return FALSE;
		}
	}
	else 
	{
		if (!nAppHandleMtp2Msu)
		{
			wErrorCode = C_ERROR_OP_UNOPENED;
			wsprintf(szSsmErrMsg, "Operation not open, set [SS7]AppHandleMtp2Msu to 1 or 2.");
			debug_print(LOG_ERR,szSsmErrMsg);
#ifdef SHP_A3_TRACE 
			APIDEBUG_PROLOG();
			*DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
			APIDEBUG_APPEND_ERRMSG
#endif
			return FALSE;
		}
	}

    return TRUE;
}

BOOL ValidateDpcNo(int nDpcNo)
{
    if (nDpcNo >= nMaxDpc)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Invalid DPC!");
		debug_print(LOG_ERR,szSsmErrMsg);
#ifdef SHP_A3_TRACE 
		APIDEBUG_PROLOG();
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        APIDEBUG_APPEND_ERRMSG
#endif
        return FALSE;
    }

    return TRUE;
}


BOOL PrepareCloseSs7Client()
{
    CloseSs7Api();

    EnterCriticalSection(&csSs7APILock);
    //Ss7EvtHandler(E_APP_CloseClient, MASTER_IPID, 0, NULL); //masked by wangjiang for cPCI 2003.4.23
    //if(bDblGtwy) Ss7EvtHandler(E_APP_CloseClient, SLAVE_IPID, 0, NULL); //masked by wangjiang for cPCI 2003.4.23

    //add by wangjiang for cPCI 2003.4.23---begin
    Ss7EvtHandler(E_APP_CloseClient, MASTER_IPID, 0, NULL, -1);

    if (bDblGtwy)
        Ss7EvtHandler(E_APP_CloseClient, SLAVE_IPID, 0, NULL, -1);

    //add by wangjiang for cPCI 2003.4.23---end

    LeaveCriticalSection(&csSs7APILock);

    nCloseStep = CLOSE_WAIT_LOGOUTLINK;

    return TRUE;
}

BOOL CheckCloseSs7Client()
{
    return (nCloseStep == CLOSE_OK);
}

void CloseSs7Handler()
{
    int   k;
    PSS7LINK pL;

    if (bXXXClntDllStarted)
    {
        bXXXClntDllStarted = FALSE; //added by xxh for 重复关闭, 2004.3.8
        CloseTcpClient();
    }

    if (bXXXClntDllLoaded)
    {
        bXXXClntDllLoaded = FALSE; //added by xxh for 重复关闭, 2004.3.8
        FreeDllTcpClient();
    }

    for (k = 0; k < nMaxSs7Link; k++)
    {
        pL = &Ss7Link[k];

        if (pL->bQ_C2TAllocated) FIFOFree(&pL->Q_C2T);

		if (pL->bQ_C2RAllocated) FIFOFree(&pL->Q_C2R);

        if (pL->pQ_L2R)   pL->pQ_L2R  = FIFO_FreeMem(pL->pQ_L2R);

        if (pL->pQ_L2Cho)  pL->pQ_L2Cho = FIFO_FreeMem(pL->pQ_L2Cho);

        if (pL->pQ_L2Status) pL->pQ_L2Status = FIFO_FreeMem(pL->pQ_L2Status);
    }

    if (bQ_C4SysCmdAllocated[MASTER_IPID]) FIFOFree(&Q_C4SysCmd[MASTER_IPID]);

    if (bQ_C4SysCmdAllocated[SLAVE_IPID])  FIFOFree(&Q_C4SysCmd[SLAVE_IPID]);

    FreeQ_C4T();

    if (bQ_C4RAllocated)   FIFOFree(&Q_C4R);
}

void Ss7OnTimer8s()
{
    static DWORD tmr8ms_cnt;
	tmr8ms_cnt++;

	unsigned char tmp_syslog_level = set_debug_level;//先用临时变量保存起来 简单同步
	if(tmp_syslog_level != pre_ss7_loglevel)
	{
		pre_ss7_loglevel = tmp_syslog_level;
		Ss7SendCmd(MASTER_IPID,SYSLOG_LEVEL_CHANGE,pre_ss7_loglevel,0);

		if (bDblGtwy)
		{
			Ss7SendCmd(SLAVE_IPID,SYSLOG_LEVEL_CHANGE,pre_ss7_loglevel,0);
		}

	//	Ss7SendCmd(MASTER_IPID,SYSLOG_LEVEL_CHANGE,pre_ss7_loglevel,0);
	}

	unsigned char tmp_msu_ctrl = msu_control;
	if(tmp_msu_ctrl != pre_msu_control)
	{
		pre_msu_control = tmp_msu_ctrl;
		Ss7SendCmd(MASTER_IPID,MSU_RECORD_CONTROL,pre_msu_control,0);

		if (bDblGtwy)
		{
			Ss7SendCmd(SLAVE_IPID,MSU_RECORD_CONTROL,pre_msu_control,0);
		}
	}

	unsigned char tmp_web_cmd = ucDisplayL32Msu;
	unsigned char tmp_web_cmd1 = ucDisplayL23Msu;
	if(tmp_web_cmd != preDisplayL32Msu)
	{
		//printf("tmp_web_cmd= %d,preDisplayL32Msu=%d\n",tmp_web_cmd,preDisplayL32Msu);
		preDisplayL32Msu = tmp_web_cmd;
		if(tmp_web_cmd == 0 && tmp_web_cmd1 == 1)
		{
			
		}
		else
		{
			if(bMaster)
			{
				Ss7SendCmd(MASTER_IPID,WEB_DisplayL32Msu,preDisplayL32Msu,0);
			}
			else
			{
				Ss7SendCmd(SLAVE_IPID,WEB_DisplayL32Msu,preDisplayL32Msu,0);
			}
		}
	}

	tmp_web_cmd = ucDisplayL23Msu;
	tmp_web_cmd1 = ucDisplayL32Msu;
	if(tmp_web_cmd != preDisplayL23Msu)
	{
		preDisplayL23Msu = tmp_web_cmd;
		if (tmp_web_cmd == 0 && tmp_web_cmd1 == 1)
		{
			
		}
		else
		{
			if(bMaster)
			{
				Ss7SendCmd(MASTER_IPID,WEB_DisplayL23Msu,preDisplayL23Msu,0);
			}
			else
			{
				Ss7SendCmd(SLAVE_IPID,WEB_DisplayL23Msu,preDisplayL23Msu,0);
			}
		}
	}

	tmp_web_cmd = ucShowDPCOPC;
	if(tmp_web_cmd != preShowDPCOPC)
	{
		preShowDPCOPC = tmp_web_cmd;
		if(bMaster)
		{
			Ss7SendCmd(MASTER_IPID,WEB_ShowDPCOPC,preShowDPCOPC,0);
		}
		else
		{
			Ss7SendCmd(SLAVE_IPID,WEB_ShowDPCOPC,preShowDPCOPC,0);
		}
		
	}

	tmp_web_cmd = ucShowSNT;
	if(tmp_web_cmd != preShowSNT)
	{
		preShowSNT = tmp_web_cmd;
		if(bMaster)
		{
			Ss7SendCmd(MASTER_IPID,WEB_ShowSNT,preShowSNT,0);
		}
		else
		{
			Ss7SendCmd(SLAVE_IPID,WEB_ShowSNT,preShowSNT,0);
		}
		
	}

	tmp_web_cmd = ucShowSNM;
	if(tmp_web_cmd != preShowSNM)
	{
		preShowSNM = tmp_web_cmd;
		if(bMaster)
		{
			Ss7SendCmd(MASTER_IPID,WEB_ShowSNM,preShowSNM,0);
		}
		else
		{
			Ss7SendCmd(SLAVE_IPID,WEB_ShowSNM,preShowSNM,0);
		}
	}

	tmp_web_cmd = ucAutoTranslate;
	if(tmp_web_cmd != preAutoTranslate)
	{
		preAutoTranslate = tmp_web_cmd;
		if(bMaster)
		{
			Ss7SendCmd(MASTER_IPID,WEB_AutoTranslate,preAutoTranslate,0);
		}
		else
		{
			Ss7SendCmd(SLAVE_IPID,WEB_AutoTranslate,preAutoTranslate,0);
		}
	}

	if (!(nAppHandleMtp2Msu == 2)) 
	{
		TcpClientOnTimer8ms();
		
		if (bHandleSs7Msg)
		{
			Ss7EvtHandler(E_TIMER, MASTER_IPID, 0, NULL, -1);
			
			if (bDblGtwy)
				Ss7EvtHandler(E_TIMER, SLAVE_IPID, 0, NULL, -1);
		}

	}
	else 
	{
		SS7LINK		*pL;
		int i;	
		PPCM_INFO  p;

		if ((tmr8ms_cnt & 0x3f) == 0x3f)
		{
			for (i=0; i<nMaxSs7Link; i++)
			{
				pL = &Ss7Link[i];
				if (pL->L3_command.L3_L2_Indi == 1)
				{
					pL->L3_command.WATCHDOG++;
					pL->L3_command.WATCHDOG &= 1;
					pL->update_cmd = 1;
				}
			}
		}

		for (i = 0; i < nMaxSs7Link; i++)
		{
			pL = &Ss7Link[i];
			p = &PcmInfo[pL->ucLocalPcmNo];
			
			if (pL->ucCnt_DllRcvMsuDispatch > 0)
			{
				if (HwSendMsgToSys(DLLCMD_SS7RcvMsuDispatched, p->nBId, pL->board_ss7link_index,
					sizeof(UCHAR), &pL->ucCnt_DllRcvMsuDispatch, NULL))
				{
					pL->ucCnt_DllRcvMsuDispatch = 0;
				}
			}
			
			if (pL->ucCnt_DllChoMsuDispatch > 0)
			{
				if (HwSendMsgToSys(DLLCMD_SS7ChoMsuDispatched, p->nBId, pL->board_ss7link_index,
					sizeof(UCHAR), &pL->ucCnt_DllChoMsuDispatch, NULL))
				{
					pL->ucCnt_DllChoMsuDispatch = 0;
				}
			}

			if (pL->ucCnt_DllMtp2StatusDispatch > 0)
			{
				if (HwSendMsgToSys(DLLCMD_SS7Mtp2StatusDispatched,
					PcmInfo[pL->ucLocalPcmNo].nBId,
					pL->board_ss7link_index,
					sizeof(UCHAR),
					&pL->ucCnt_DllMtp2StatusDispatch,
					NULL))
				{
					pL->ucCnt_DllMtp2StatusDispatch = 0;
				}
			}

			if (pL->update_cmd) {
				if (HwSendMsgToSys(DLLCMD_SS7SendL3ToMtp2Cmd,
					PcmInfo[pL->ucLocalPcmNo].nBId,
					pL->board_ss7link_index,
					sizeof(L3CMD),
					(unsigned char *)&pL->L3_command,
					NULL))
				{
					pL->update_cmd = 0;
				}
			}
		}	

		WriteL2MsuToMtp2();
	}
}

//RETURN:
// FALSE: TCP/IP transmit-buffer is full
// TRUE: sending MSU succeeds
BOOL Ss7SendCmd(UCHAR ucIpId, UCHAR ucCmd, UCHAR ucPara, UCHAR ucTs)
{
    TCP_MSG  TcpMsg;

    TcpMsg.ucType   = ucCmd;
    TcpMsg.ucPara   = ucPara;
    TcpMsg.ucMsu[0] = ucTs;
    FIFOPush(&Q_C4SysCmd[ucIpId], 0, sizeof(TCP_MSG_HEAD) + 1, (PUCHAR)(&TcpMsg));
//#ifdef SHP_A3_TRACE

    if (!bDVSs7ClntProc) return TRUE;

    TcpipMsgToS(ucCmd, szDVStr0);

    switch (ucCmd)
    {
    case SERVER_CloseAck:
    case CLIENT_SsmReady:
    case CLIENT_SsmExit:
        wsprintf(szDVStr, "<Ss7C@Ss7SendCmd> snd \"%s\" to S@%hu",
                 szDVStr0,
                 ucIpId);
        break;

    case SS7LNK_LinkReady:
    case SS7LNK_LinkExit:
    case SS7LNK_EnableMtp3SendL2Msu:
    case SS7LNK_DisableMtp3SendL2Msu:
        wsprintf(szDVStr, "<Ss7C@Ss7SendCmd> snd \"%s\" on Link[%hu] to S@%hu",
                 szDVStr0,
                 ucPara,
                 ucIpId);
        break;

    default:
        wsprintf(szDVStr, "<Ss7C@Ss7SendCmd> ERROR: Unexpected SysCmd=%d! IpId=%x",
                 ucIpId,
                 ucCmd);
        break;
    }
#ifndef OCT_LINUX
    OutputDebugString(szDVStr);
#else
	debug_print(LOG_INFO,szDVStr);
#endif

//#endif
    return TRUE;
}


BOOL ValidateMtp3Usable(UCHAR ucLocalPcmNo)
{
    if (!DpcList[PcmInfo[ucLocalPcmNo].nDpcIndex].bMtp3OK)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Operation not open when the ROUTER to DPC[%hu] is unavailable!", PcmInfo[ucLocalPcmNo].nDpcIndex);
#ifdef SHP_A3_TRACE 
		APIDEBUG_PROLOG();
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        APIDEBUG_APPEND_ERRMSG
#endif
		debug_print(LOG_ERR,szSsmErrMsg);
        return FALSE;
    }

    return TRUE;
}


//检查TCPIP/MMF发送缓冲区剩余条数
BOOL CheckTcpipSendbuf(UCHAR ucIpId)
{
    if (!Cfc.bEnClientSend) return FALSE;

    wTcpipFreeSendItem[ucIpId] = TcpClientQueryFreeSendItem(ucIpId);

    if (!wTcpipFreeSendItem[ucIpId])
    {
//#ifdef SHP_A3_TRACE

        if (bDVSs7ClntProc)
        {
            wsprintf(szDVStr, "<Ss7C@CheckTcpipSendbuf> WARNING:  TcpipSendBuffer to S@%hu is full", ucIpId);
#ifndef OCT_LINUX
            OutputDebugString(szDVStr);
#else
			debug_print(LOG_WARNING,szDVStr);
#endif
        }

//#endif
        return FALSE;
    }

    return TRUE;
}

//将C2T缓冲区中存放的L2-MSU消息发送给硬件层
BOOL WriteL2MsuToMtp2()
{
    int   i;
    UCHAR  k;
    WORD  wLen;
    PPCM_INFO p;
    UCHAR  pUc[MAX_SS7MSUBYTES];
    PSS7LINK pL;
    MSU  Msu;
	MSU         TempMsu;
	PMSU        pTempMsu = &TempMsu;
	char szStr[4096] = { 0 };

    for (i = 0; i < nMaxSs7Link; i++)
    {
        pL = &Ss7Link[i];
        p  = &PcmInfo[pL->ucLocalPcmNo];

        while (pL->ucL2TFreeItem)       // SYS层缓存L2T还有空间
        {
            if (!(wLen = FIFOPop(&pL->Q_C2T, &k, pUc))) break; // C2T队列已经为空

            Msu.wLength = wLen;

            memcpy(Msu.ucMsgBuf, pUc, Msu.wLength);

            if (HwSendMsgToSys(DLLCMD_SS7SendMsu,
                               p->nBId,
                               pL->board_ss7link_index,
                               Msu.wLength + sizeof(WORD),
                               (PUCHAR)&Msu,
                               NULL))
            {
                pL->ucL2TFreeItem--;
			 }
            else break;
        }
    }

    return TRUE;
}


//客户端L2MSU流量控制
BOOL CheckL2MsuFlowCtrl(UCHAR ucIpId)
{
    int   i;
    WORD  wFreeBytes;
    TCP_MSG  TcpMsg;
    PMSU  pMsu = (PMSU)(TcpMsg.ucMsu);
    PSS7LINK pL;

    for (i = 0; i < nMaxSs7Link; i++)
    {
        pL = &Ss7Link[i];

        if (!pL->bIsActive) continue;

        wFreeBytes = FIFOQueryFreeBytes(&pL->Q_C2T);

        if ((Cfc.bEnMtp3SendL2Msu[i] && wFreeBytes < SSM_C2T_DISABLE) ||
                (!Cfc.bEnMtp3SendL2Msu[i] && wFreeBytes > SSM_C2T_ENBLE))
        {
            Cfc.bEnMtp3SendL2Msu[i] = !Cfc.bEnMtp3SendL2Msu[i];

            Ss7SendCmd(ucIpId,
                       Cfc.bEnMtp3SendL2Msu[i] ? SS7LNK_EnableMtp3SendL2Msu : SS7LNK_DisableMtp3SendL2Msu,
                       pL->ss7_link_id,
                       0);
        }
    }

    return TRUE;
}


//发送系统命令到服务器
BOOL WriteSysCmdQueueToTcpip(UCHAR ucIpId)
{
    UCHAR  k;
    UCHAR  pUc[TCPIPMSGLEN];
    WORD  wLen;
    TCP_MSG  TcpMsg;
    PMSU  pMsu = (PMSU)(TcpMsg.ucMsu);

    while (wLen = FIFOPop(&Q_C4SysCmd[ucIpId], &k, pUc))
    {
        TcpClientSendMsg((WORD)ucIpId, wLen, pUc);

        if (--wTcpipFreeSendItem[ucIpId] == 0) return FALSE;
    }

    return TRUE;
}


extern int WriteToFile1(char *filename, char* info, int flag);

//发送信令链路上状态到服务器
BOOL WriteLinkStateToTcpip(UCHAR ucIpId)
{
    int    i;
    TCP_MSG   TcpMsg;
    PSS7LINK  pL;
    PFIFOMSGITEM pItem;
    PMTP2_STATUS pCurS;


    for (i = 0; i < nMaxSs7Link; i++)
    {
        pL = &Ss7Link[i];

        if (!pL->bIsActive) continue; //链路退出服务

        //transfer STATUS-MSU coming from MTP2 to MTP3
        if ((pItem = FIFO_PopMsg(pL->pQ_L2Status)) != NULL)
        {
            //将STATUS发送给MTP3
            TcpMsg.ucType = SS7LNK_L2StatusToL3;
            TcpMsg.ucPara = pL->ss7_link_id;

            memcpy(TcpMsg.ucMsu, pItem->Msg.ucN, pItem->Head.wDataLen);

            //++Start++added by liuby for 双网关 05.2.1
//   if(Slave.ucState != S_ACTIVE || Master.ucState != S_ACTIVE)
            //   {
            memcpy(pL->BackStatus.Msg.ucN, pItem->Msg.ucN, pItem->Head.wDataLen);//added by liuby for 双网关
            pL->BackStatus.Head.wDataLen = pItem->Head.wDataLen;
            pL->bBackStatusIndex = TRUE;
//   }
            //++End++added by liuby for 双网关 05.2.1

            if (TcpClientSendMsg((WORD)ucIpId, sizeof(TCP_MSG_HEAD) + sizeof(MTP2_STATUS), (PUCHAR)(&TcpMsg)))
            {
                wTcpipFreeSendItem[ucIpId]--;
            }

            pCurS = (PMTP2_STATUS)(TcpMsg.ucMsu); //add by wangjiang for cPCI 2003.4.23

            //add by wangjiang for cPCI 2003.4.23---begin

            if (pL->bChangingOver
                    && (pL->OldMtp2Status.Change_Move_Completed == 1)
                    && (pCurS->Change_Move_Completed == 0))
            {
                pL->bChangingOver = FALSE;
                pL->bIsActive = FALSE;
            }
#ifdef SMG3064_MO
			nSs7LinkStatus[pL->ss7_link_id]=pCurS->Link_Status;
#endif
			if (pL->OldMtp2Status.Link_Status == 5 && pCurS->Link_Status != 5) //只有从开通到异常才报警！
			{
				char szWarning[256] = { 0 };
				sprintf(szWarning, "WARNING:MTP2 state of SS7 link %2d changes to 0x%04x, Please Check!", i, pCurS->Link_Status);
				WriteToFile1("ErrorData", szWarning, 0);
				WriteToFile1("warning.log", szWarning, 1);
			}

            memcpy((void *) &pL->OldMtp2Status, (void *) pCurS, sizeof(MTP2_STATUS));

            //add by wangjiang for cPCI 2003.4.23---end

            //将DLL已经处理一条STATUS的消息反馈给SYS
            /* HwSendMsgToSys( DLLCMD_SS7Mtp2StatusDispatched,
                 PcmInfo[pL->ucLocalPcmNo].nBId,
                 PcmInfo[pL->ucLocalPcmNo].nBPcm,
                 0,
                 NULL,
                 NULL);*/
            pL->ucCnt_DllMtp2StatusDispatch++;

            if (bDblGtwy)
            {
                if (ucIpId == MASTER_IPID)
                {
                    if (Slave.ucState == S_ACTIVE)
                    {
                        if (TcpClientSendMsg((WORD)SLAVE_IPID, sizeof(TCP_MSG_HEAD) + sizeof(MTP2_STATUS), (PUCHAR)(&TcpMsg)))
                        {
                            wTcpipFreeSendItem[SLAVE_IPID]--;
                        }
                    }
                }
                else
                {
                    if (Master.ucState == S_ACTIVE)
                    {
                        if (TcpClientSendMsg((WORD)MASTER_IPID, sizeof(TCP_MSG_HEAD) + sizeof(MTP2_STATUS), (PUCHAR)(&TcpMsg)))
                        {
                            wTcpipFreeSendItem[MASTER_IPID]--;
                        }
                    }
                }
            }

            if (wTcpipFreeSendItem[ucIpId] == 0) return FALSE;
        }
    }

    for (i = 0; i < nMaxSs7Link; i++)
    {
        pL = &Ss7Link[i];

        if (pL->ucCnt_DllMtp2StatusDispatch > 0)
        {
            if (HwSendMsgToSys(DLLCMD_SS7Mtp2StatusDispatched,
                               PcmInfo[pL->ucLocalPcmNo].nBId,
                               pL->board_ss7link_index,
                               sizeof(UCHAR),
                               &pL->ucCnt_DllMtp2StatusDispatch,
                               NULL))
            {
                pL->ucCnt_DllMtp2StatusDispatch = 0;
            }
        }
    }

    return TRUE;
}

//发送信令链路上状态到从服务器
BOOL WriteLastLinkStateToTcpip(UCHAR ucIpId)
{
    int    i;
    TCP_MSG   TcpMsg;
    PSS7LINK  pL;

    for (i = 0; i < nMaxSs7Link; i++)
    {
        pL = &Ss7Link[i];

        if (!pL->bIsActive) continue; //链路退出服务

        //transfer STATUS-MSU coming from MTP2 to MTP3
        //将STATUS发送给MTP3
        TcpMsg.ucType = SS7LNK_L2StatusToL3;

        TcpMsg.ucPara = pL->ss7_link_id;

        memcpy(TcpMsg.ucMsu, (void *) &pL->OldMtp2Status, sizeof(MTP2_STATUS));

        if (TcpClientSendMsg((WORD)ucIpId, sizeof(TCP_MSG_HEAD) + sizeof(MTP2_STATUS), (PUCHAR)(&TcpMsg)))
        {
            wTcpipFreeSendItem[ucIpId]--;
        }

        if (wTcpipFreeSendItem[ucIpId] == 0) return FALSE;
    }

    return TRUE;
}


//发送信令链路接收数据到服务器
BOOL TransferL2MsuToTcpip(UCHAR ucIpId, BOOL bChoMsu)
{
    int    i, nLinkCnt, nTotL2Msu[MAX_SS7LINK], nMsuType;
    BOOL   bEnLinkSend[MAX_SS7LINK];
    UCHAR   ucMsgType, ToSysMsgType;
    PPCM_INFO  p;
    TCP_MSG   TcpMsg;
    PMSU   pMsu = (PMSU)(TcpMsg.ucMsu);
	MSU    TempMsu;
	PMSU   pTempMsu = &TempMsu;
    PSS7LINK  pL;
    PFIFOMSGITEM pItem;
    PFIFOQUEUE  pQ;
    unsigned int cbCopy;//added by xxb,for MSU>=274 stack overrun,2004.04.29
	char szStr[4096] = { 0 };
    if (bChoMsu == CHOMSU) // ChoMsu
    {
        nMsuType  = 0;
        ucMsgType = SS7LNK_L2ToL3ChoMSU;
        ToSysMsgType = DLLCMD_SS7ChoMsuDispatched;
    }
    else
    {
        nMsuType  = 1;
        ucMsgType = SS7LNK_L2ToL3RcvMSU;
        ToSysMsgType = DLLCMD_SS7RcvMsuDispatched;
    }

    for (i = 0, nLinkCnt = 0; i < nMaxSs7Link; i++)
    {
        if (!Ss7Link[i].bEnL2SendMsu || !Ss7Link[i].bIsActive) //流控禁止或链路退出服务
            bEnLinkSend[i] = FALSE;
        else
        {
            bEnLinkSend[i] = TRUE;
            nTotL2Msu[i] = 0;
            nLinkCnt++;
        }
    }

    while (nLinkCnt > 0)
    {
        for (i = 0; i < nMaxSs7Link; i++)
        {
            if (!bEnLinkSend[i]) continue;

            pL = &Ss7Link[i];

            p = &PcmInfo[pL->ucLocalPcmNo];

            //transfer RCV-MSU coming from MTP2 to MTP3
            pQ = (bChoMsu == CHOMSU) ? pL->pQ_L2Cho : pL->pQ_L2R;

            if (nTotL2Msu[i] >= MAX_L2MsuCnt || (pItem = FIFO_PopMsg(pQ)) == NULL)
            {
                bEnLinkSend[i] = FALSE;
                nLinkCnt--;
                continue;
            }

            //将MSU传递给TCPIP模块
            TcpMsg.ucType = ucMsgType;

            TcpMsg.ucPara = pL->ss7_link_id;

            //+++BEGIN+++ modify by xxb,for MSU>=274 stack overrun,2004.04.29
            cbCopy = pItem->Head.wDataLen;

            if (cbCopy > sizeof(TcpMsg.ucMsu))
            {
                cbCopy = sizeof(TcpMsg.ucMsu);
            }

            memcpy(TcpMsg.ucMsu, pItem->Msg.ucN, cbCopy);

            TcpClientSendMsg((WORD)ucIpId,
                             sizeof(TCP_MSG_HEAD) + cbCopy,
                             (PUCHAR)&TcpMsg);

            //+++END+++ modify by xxb,for MSU>=274 stack overrun,2004.04.29

            //将DLL层已经处理掉1条接收MSU的信息通知SYS层
            /*HwSendMsgToSys( ToSysMsgType,
                p->nBId,
                p->nBPcm,
                0,
                NULL,
                NULL);*/

            if (ToSysMsgType == DLLCMD_SS7ChoMsuDispatched) pL->ucCnt_DllChoMsuDispatch++;
            else if (ToSysMsgType == DLLCMD_SS7RcvMsuDispatched) pL->ucCnt_DllRcvMsuDispatch++;

            if (--wTcpipFreeSendItem[ucIpId] == 0) return FALSE;

            nTotL2Msu[i]++;
        }//end of for(k=0; k<(UCHAR)nMaxPcm; k++)
    }

    for (i = 0; i < nMaxSs7Link; i++)
    {
        pL = &Ss7Link[i];
        p = &PcmInfo[pL->ucLocalPcmNo];

        if (pL->ucCnt_DllRcvMsuDispatch > 0)
        {
            if (HwSendMsgToSys(DLLCMD_SS7RcvMsuDispatched, p->nBId, pL->board_ss7link_index,
                               sizeof(UCHAR), &pL->ucCnt_DllRcvMsuDispatch, NULL))
            {
                pL->ucCnt_DllRcvMsuDispatch = 0;
            }
        }

        if (pL->ucCnt_DllChoMsuDispatch > 0)
        {
            if (HwSendMsgToSys(DLLCMD_SS7ChoMsuDispatched, p->nBId, pL->board_ss7link_index,
                               sizeof(UCHAR), &pL->ucCnt_DllChoMsuDispatch, NULL))
            {
                pL->ucCnt_DllChoMsuDispatch = 0;
            }
        }
    }

    return TRUE;
}


//发送L4-MSU到服务器
BOOL WriteC4TToTcpip(UCHAR ucIpId)
{
    int   n, nDpc, nTotItem = 0;
    BOOL  bMasked[MAX_DPC];
    UCHAR  k;
    UCHAR  pUc[MAX_SS7MSUBYTES];
    TCP_MSG  TcpMsg;
    PMSU  pMsu = (PMSU)(TcpMsg.ucMsu);
	MSU         TempMsu;
	PMSU        pTempMsu = &TempMsu;
	char szStr[4096] = { 0 };
	int  nTempLen = 0;
	unsigned char tempMsgBuf[300] = { 0 };

    for (n = 0, nDpc = 0; n < nMaxDpc; n++)
    {
        if (DpcList[n].bEnL4SendMsu)
        {
            nDpc++;
            bMasked[n] = FALSE;
        }
        else bMasked[n] = TRUE;
    }

    while (nDpc)
    {
        for (n = 0; n < nMaxDpc; n++)
        {
            if (bMasked[n]) continue;

            if (!(pMsu->wLength = FIFOPop(&DpcList[n].Q_C4T, &k, pUc)))
            {
                bMasked[n] = TRUE;
                nDpc--;
                continue;
            }

            TcpMsg.ucType = CLIENT_MsuFromL4ToL3;

            TcpMsg.ucPara = (UCHAR)n;
            memcpy(pMsu->ucMsgBuf, pUc, pMsu->wLength);
            TcpClientSendMsg((WORD)ucIpId, sizeof(TCP_MSG_HEAD) + sizeof(WORD) + pMsu->wLength, (PUCHAR)(&TcpMsg));

			//+++START+++added by ym for DS-35415 翻译SS7，SS7客户端信令输出到syslog 2015/05/11
			//原始信令输出到syslog
			memset(szStr, 0, 4096);
			memset(tempMsgBuf, 0, 300);
			memcpy(tempMsgBuf, pUc, pMsu->wLength);
			nTempLen = pMsu->wLength;
			if (nSpCodeLen == 14)
			{
				TransformSp24ToSp14(pMsu, pTempMsu);
			}
			else pTempMsu = pMsu;
			MakeRawMsuStr(nSpCodeLen, pTempMsu->wLength, (PUCHAR)pTempMsu->ucMsgBuf, szStr);
			write_ss7_syslog(szStr, true);
			
			//翻译后输出到syslog
			memset(szStr, 0, 4096);
			TranslateMsu(nTempLen, (PUCHAR)tempMsgBuf, szStr);
			write_ss7_syslog(szStr, true);
			//+++END+++added by ym for DS-35415 翻译SS7，SS7客户端信令输出到syslog 2015/05/11
            if (--wTcpipFreeSendItem[ucIpId] == 0) return FALSE;

            if (++nTotItem >= MAX_L4MSUITEM) return TRUE;
        }
    }

    return TRUE;
}


// 发送信令链路同步信号和错误状态到服务器
BOOL WriteLinkSynToTcpip(UCHAR ucIpId)
{
    int   i;
    PPCM_INFO p;
    TCP_MSG  TcpMsg;
    PMSU  pMsu = (PMSU)(TcpMsg.ucMsu);
    PSS7LINK pL;

    for (i = 0; i < nMaxSs7Link; i++)
    {
        pL = &Ss7Link[i];

        if (!pL->bIsActive) continue; //链路退出服务

        p = &PcmInfo[pL->ucLocalPcmNo];

        //发送信令链路错误状态到服务器
//注：因服务器并未实际处理本消息，故暂时屏蔽下列代码 by cxg, 2002.12.06
//  if( (pItem=FIFO_PopMsg(pL->pQ_L2ErrCode)) != NULL )
//  {
//   TcpMsg.ucType = SS7LNK_L2ErrCodeToL3;
//   TcpMsg.ucPara = pL->ucLocalPcmNo;
//   TcpClientSendMsg((WORD)ucIpId,sizeof(TCP_MSG_HEAD)+wLen, (PUCHAR)(&TcpMsg));
//   if(--wTcpipFreeSendItem[ucIpId] == 0) return FALSE;
//  }

        //发送信令链路同步信号、C2T缓冲区剩余字节数到服务器
        TcpMsg.ucType = SS7LNK_Ss7LinkSync;

        TcpMsg.ucPara = pL->ss7_link_id;

        TcpMsg.ucMsu[0]     = (UCHAR)(p->wPcmLinkStatus);

        if (TcpClientSendMsg((WORD)ucIpId, sizeof(TCP_MSG_HEAD) + sizeof(UCHAR), (PUCHAR)(&TcpMsg)))
        {
            wTcpipFreeSendItem[ucIpId]--;
        }

        if (wTcpipFreeSendItem[ucIpId] == 0) return FALSE;
    }

    return TRUE;
}

BOOL WriteLinkSynToTcpipEx(UCHAR ucIpId, int nSs7Link)
{

    PPCM_INFO p;
    TCP_MSG  TcpMsg;
    PMSU  pMsu = (PMSU)(TcpMsg.ucMsu);
    PSS7LINK pL;

    pL = &Ss7Link[nSs7Link];

    if (pL->bIsActive)
    {
        p = &PcmInfo[pL->ucLocalPcmNo];

        //发送信令链路同步信号到服务器
        TcpMsg.ucType = SS7LNK_Ss7LinkSync;
        TcpMsg.ucPara = pL->ss7_link_id;
        TcpMsg.ucMsu[0]     = (UCHAR)(p->wPcmLinkStatus);

        if (TcpClientSendMsg((WORD)ucIpId, sizeof(TCP_MSG_HEAD) + sizeof(UCHAR), (PUCHAR)(&TcpMsg)))
        {
            wTcpipFreeSendItem[ucIpId]--;
        }
    }

    if (wTcpipFreeSendItem[ucIpId] == 0) return FALSE;

    return TRUE;
}

//日志全开吧
#if /*SHP_A3_TRACE*/1
//void DVShowClntRcvTcpMsg(UCHAR ucIpId, PTCP_MSG pTcpMsg)
#define DVShowClntRcvTcpMsg(ucIpId, pTcpMsg) \
    { \
        switch(pTcpMsg->ucType) \
        { \
        case SERVER_DisableL4SendMsu: \
        case SERVER_EnableL4SendMsu: \
        case SERVER_MTP3OK: \
        case SERVER_MTP3Unusuable: \
            TcpipMsgToS(pTcpMsg->ucType, szDVStr0); \
            wsprintf(szDVStr, "<Ss7C@Ss7EvtHandler>: rcv \"%s\" on DPC[%hu] frm S@%hu",  \
                     szDVStr0, \
                     (pTcpMsg)->ucPara, \
                     (ucIpId)); \
            break; \
        default: \
            TcpipMsgToS(pTcpMsg->ucType, szDVStr0); \
            wsprintf(szDVStr, "<Ss7C@Ss7EvtHandler>: rcv \"%s\" frm S@%hu", \
                     szDVStr0, \
                     (ucIpId)); \
            break; \
        } \
		debug_print(LOG_INFO,szDVStr);\
    }
#else
#define DVShowClntRcvTcpMsg(ucIpId, pTcpMsg) {}
#endif

PSS7LINK ValidateSs7Link(UCHAR ucIpId, PTCP_MSG pTcpMsg)
{
    /*int i;

    for (i = 0; i < nMaxSs7Link; i++)
    {
        if (pTcpMsg->ucPara == Ss7Link[i].ucLocalPcmNo)
        {
            return &Ss7Link[i];
        }
    }
	*/
	if (pTcpMsg->ucPara < nMaxSs7Link)
		return &Ss7Link[pTcpMsg->ucPara];

//#ifdef SHP_A3_TRACE
    TcpipMsgToS(pTcpMsg->ucType, szDVStr0);

    wsprintf(szDVStr, "<Ss7C@Ss7EvtHandler> ERROR: rcv \"%s\" on undefined Link[%hu] from S@%hu",
             szDVStr0,
             pTcpMsg->ucPara,
             ucIpId);

	debug_print(LOG_ERR,szDVStr);
//   OutputDebugString(szDVStr);

//#endif
    return NULL;
}


void InitDpcList()
{
    int n;

    nMaxDpc = 0;

    for (n = 0; n < MAX_DPC; n++)
    {
        DpcList[n].Dpc.ucMsa = 0;
        DpcList[n].Dpc.ucSp  = 0;
        DpcList[n].Dpc.ucSsa = 0;
        DpcList[n].dwDpc     = 0;

        DpcList[n].bEnL4SendMsu    = FALSE;
        DpcList[n].bQ_C4TAllocated = FALSE;
		DpcList[n].bMtp3OK         = FALSE;
    }
}


void FreeQ_C4T()
{
    int n;

    for (n = 0; n < MAX_DPC; n++)
    {
        if (!DpcList[n].bQ_C4TAllocated) continue;

        FIFOFree(&DpcList[n].Q_C4T);

        DpcList[n].bQ_C4TAllocated = FALSE;

//#ifdef SHP_A3_TRACE
        if (bDVSs7ClntProc)
        {
            wsprintf(szDVStr, "<Ss7C@FreeQ_C4T>:     DpcList[%d].Q_C4T released", n);
			debug_print(LOG_INFO,szDVStr);
//            OutputDebugString(szDVStr);
        }

//#endif
    }
}

void OnRcvDpcOpc(UCHAR ucIpId, PTCP_MSG pTcpMsg, PSERVERINFO pS)
{
    char szStr[30];
    int  n;
    PSPC p = (PSPC)(pTcpMsg->ucMsu);
//#ifdef SHP_A3_TRACE

    if (bDVSs7ClntProc)
    {
        wsprintf(szDVStr, "<Ss7C@Ss7EvtHandler>: rcv \"SERVER_DpcOpc\" frm S@%hu with MaxDpc=%hu", ucIpId, pTcpMsg->ucPara);
//        OutputDebugString(szDVStr);
		debug_print(LOG_INFO,szDVStr);
    }

//#endif
    if (nMaxDpc) FreeQ_C4T(); // DPC信息已经存在,首先释放其内存空间

    nMaxDpc = pTcpMsg->ucPara;

    if (nMaxDpc > MAX_DPC)
    {
//#ifdef SHP_A3_TRACE
        wsprintf(szDVStr, "<Ss7C@Ss7EvtHandler> ERROR: rcv \"SERVER_DpcOpc\" frm S@%hu with MaxDpc=%hu out of range!",
                 ucIpId,
                 nMaxDpc);
		debug_print(LOG_ERR,szDVStr);
//        OutputDebugString(szDVStr);
//#endif
        nMaxDpc = MAX_DPC;
    }


    //++Start++masked by ouyang for 多OPC,2004.7.8
    /*
    Opc.ucMsa = p->ucMsa;
    Opc.ucSp  = p->ucSp;
    Opc.ucSsa = p->ucSsa;
    p++;

    for(n=0; n<nMaxDpc; n++)
    {
     DpcList[n].Dpc.ucMsa = (p+n)->ucMsa;
     DpcList[n].Dpc.ucSp  = (p+n)->ucSp;
     DpcList[n].Dpc.ucSsa = (p+n)->ucSsa;
     DpcList[n].dwDpc     = (DpcList[n].Dpc.ucMsa<<16) +
             (DpcList[n].Dpc.ucSsa<<8)  +
              DpcList[n].Dpc.ucSp;

     wsprintf(szDVStr0, "DpcList[%d].Q_C4T",n);
     DpcList[n].bQ_C4TAllocated = FIFOInit(&DpcList[n].Q_C4T,
               MAX_C4TITEM,
               MAX_C4TBYTES,
               TCPIPMSGLEN,
               szDVStr0);
     if(bDVSs7ClntProc)
     {
      if(DpcList[n].bQ_C4TAllocated)
       wsprintf(szDVStr, "<Ss7C@OnRcvDpcOpc>:     %s allocated", szDVStr0);
      else
       wsprintf(szDVStr, "<Ss7C@OnRcvDpcOpc> ERROR: failed to allocate %s", szDVStr0);
      OutputDebugString(szDVStr);
     }
    }

     */
    //++End++masked by ouyang for 多OPC,2004.7.8

    //++Start++added by ouyang for 多OPC,2004.7.8

    Opc.ucMsa = p->ucMsa;

    Opc.ucSp  = p->ucSp;

    Opc.ucSsa = p->ucSsa;

    for (n = 0; n < nMaxDpc; n++)
    {
        DpcList[n].Opc.ucMsa = (p + n * 2)->ucMsa;
        DpcList[n].Opc.ucSp  = (p + n * 2)->ucSp;
        DpcList[n].Opc.ucSsa = (p + n * 2)->ucSsa;
        DpcList[n].dwOpc = (DpcList[n].Opc.ucMsa << 16) +
                           (DpcList[n].Opc.ucSsa << 8)  +
                           DpcList[n].Opc.ucSp;


        DpcList[n].Dpc.ucMsa = (p + n * 2 + 1)->ucMsa;
        DpcList[n].Dpc.ucSp  = (p + n * 2 + 1)->ucSp;
        DpcList[n].Dpc.ucSsa = (p + n * 2 + 1)->ucSsa;
        DpcList[n].dwDpc     = (DpcList[n].Dpc.ucMsa << 16) +
                               (DpcList[n].Dpc.ucSsa << 8)  +
                               DpcList[n].Dpc.ucSp;

        wsprintf(szStr, "DpcList[%d].Q_C4T", n);
        DpcList[n].bQ_C4TAllocated = FIFOInit(&DpcList[n].Q_C4T,
                                              MAX_C4TITEM,
                                              MAX_C4TBYTES,
                                              TCPIPMSGLEN,
                                              szStr);
//#ifdef SHP_A3_TRACE

        if (bDVSs7ClntProc)
        {
            if (DpcList[n].bQ_C4TAllocated)
                wsprintf(szDVStr, "<Ss7C@OnRcvDpcOpc>:     %s allocated", szStr);
            else
                wsprintf(szDVStr, "<Ss7C@OnRcvDpcOpc> ERROR: failed to allocate %s", szStr);

			debug_print(LOG_INFO,szDVStr);
//            OutputDebugString(szDVStr);
        }

//#endif
    }

    //++End++added by ouyang for 多OPC,2004.7.8
//#ifdef SHP_A3_TRACE
    if (pS->ucState != S_ACTIVE)
    {
        wsprintf(szDVStr, "<Ss7C@Ss7EvtHandler> ERROR: rcv \"SERVER_DpcOpc\" frm S@%hu but S!=\"S_ACTIVE\"", ucIpId);
		debug_print(LOG_ERR,szDVStr);
//        OutputDebugString(szDVStr);
    }

//#endif
}


void OnRcvTUPCicPcmNo(UCHAR ucIpId, PTCP_MSG pTcpMsg)
{
    int  nDpcNo, nLocalPcmNo;
    WORD wCicPcm;
    TCP_MSG TcpMsg;

    nDpcNo      = (int)  pTcpMsg->ucPara;
    wCicPcm     = (WORD) pTcpMsg->ucMsu[0];
    nLocalPcmNo = (WORD) pTcpMsg->ucMsu[1];

    if (nDpcNo >= nMaxDpc || nLocalPcmNo >= (UCHAR)nMaxPcm ||
            PcmInfo[nLocalPcmNo].nSs7_XUP != 0)  //added by ouyang for isup,2003.9.20
    {
        TcpMsg.ucType   = CLIENT_TUPCicPcmNoAckError;
        TcpMsg.ucPara   = pTcpMsg->ucPara;
        TcpMsg.ucMsu[0] = pTcpMsg->ucMsu[0];
        TcpMsg.ucMsu[1] = pTcpMsg->ucMsu[1];
        FIFOPush(&Q_C4SysCmd[ucIpId], 0, TCPHEAD + 2, (PUCHAR)(&TcpMsg));
//#ifdef SHP_A3_TRACE
        wsprintf(szDVStr,
                 "<Ss7C@Ss7EvtHandler> ERROR: rcv \"SERVER_TUPCicPcmNo\" frm ");
        wsprintf(szDVStr0,
                 "S@%hu with DPC[%hu]:CicPcm[%hu]=LclPcm[%hu]",
                 ucIpId,
                 nDpcNo,
                 wCicPcm,
                 nLocalPcmNo);
        strcat(szDVStr, szDVStr0);
		debug_print(LOG_ERR,szDVStr);
//        OutputDebugString(szDVStr);
//#endif
        return;
    }

    PcmInfo[nLocalPcmNo].nDpcIndex = nDpcNo;

    PcmInfo[nLocalPcmNo].wCicPcm   = wCicPcm;
//#ifdef SHP_A3_TRACE

    if (bDVSs7ClntProc)
    {
        wsprintf(szDVStr,
                 "<Ss7C@Ss7EvtHandler>: rcv \"SERVER_TUPCicPcmNo\" frm ");
        wsprintf(szDVStr0,
                 "S@%hu with DPC[%hu]:CicPcm[%hu]=LclPcm[%hu]",
                 ucIpId,
                 nDpcNo,
                 wCicPcm,
                 nLocalPcmNo);
        strcat(szDVStr, szDVStr0);
//        OutputDebugString(szDVStr);
		debug_print(LOG_INFO,szDVStr);
    }

//#endif
}

PDPCLIST ValidateDpcIndex(UCHAR ucIpId, PTCP_MSG pTcpMsg)
{
    if ((int)pTcpMsg->ucPara >= nMaxDpc)
    {
//#ifdef SHP_A3_TRACE
        TcpipMsgToS(pTcpMsg->ucType, szDVStr0);
        wsprintf(szDVStr, "<Ss7C@Ss7EvtHandler> ERROR: rcv \"%s\" on undefined DPC[%hu] frm S@_%x",
                 szDVStr0,
                 pTcpMsg->ucPara,
                 ucIpId);
		debug_print(LOG_ERR,szDVStr);
//        OutputDebugString(szDVStr);
//#endif
        return NULL;
    }

    return &DpcList[pTcpMsg->ucPara];
}

//日志全开
#if /*SHP_A3_TRACE*/1
//void DVRcvTcpEvent(BOOL bError, char* pszEvent, UCHAR ucIpId, char* pszString)
#define DVRcvTcpEvent(bError, pszEvent, ucIpId, pszString) \
    { \
        wsprintf(szDVStr, "<Ss7C@Ss7EvtHandler>"); \
        if((bError)) strcat(szDVStr, " ERROR: "); \
        else       strcat(szDVStr, ": "); \
        wsprintf(szDVStr0, "rcv \"%s\" frm S@%hu:  %s",(pszEvent), (ucIpId), (pszString)); \
        strcat(szDVStr, szDVStr0); \
if(bError){\
		debug_print(LOG_ERR,szDVStr);\
} else {\
	debug_print(LOG_INFO,szDVStr);\
}\
    }
#else
#define DVRcvTcpEvent(bError, pszEvent, ucIpId, pszString) {}
#endif
void BreakSs7Link(int nSs7LinkNo)
{
    L3CMD  L3Cmd;
    PPCM_INFO p = &PcmInfo[ Ss7Link[nSs7LinkNo].ucLocalPcmNo ];

    L3Cmd.L3_L2_Indi = 0x0002;
    HwSendMsgToSys(DLLCMD_SS7SendL3ToMtp2Cmd,  // 直接向信令链路发送阻断命令以阻断链路
                   p->nBId,
                   Ss7Link[nSs7LinkNo].board_ss7link_index,
                   sizeof(L3CMD),
                   (PUCHAR)(&L3Cmd),
                   NULL);
}

BOOL CheckSs7LinkLogout()
{
    int n;

    for (n = 0; n < nMaxSs7Link; n++)
    {
        if (Ss7Link[n].bIsActive) return FALSE;
    }

    return TRUE;
}


//************************************************************************************************
//本函数处理客户端收到下列事件时的状态转移：
// SOCKET_CONNECTED:   // TCPIP事件：与服务器的SOCKET连接成功
// SOCKET_DISCONNECTED:  // TCPIP事件：与服务器的SOCKET连接断开
// SOCKET_RCVMSG:    // TCPIP事件：与服务器的SOCKET连接断开
// E_TIMER:     // 定时器事件：每8毫秒一次
// E_APP_CloseClient:   // API命令：关闭客户端

//客户端可能的状态：
// S_DISCONNECTED:    // 与服务器的连接尚未建立
// S_CONNECTED:    // 与服务器的连接已经建立
// S_ACTIVE:     // 客户端成功注册到服务器
//************************************************************************************************
//BOOL Ss7EvtHandler(WORD wEvent, UCHAR ucIpId, WORD wLen, PUCHAR pucData) //masked by wangjiang for cPCI 2003.4.23
//新增参数说明：int nPara : -1: 无用参数 , >=0 : 板卡ID号，启动、停止板卡时用到

MSU  g_tempMsu;
int g_linkstatesend = 0;
BOOL Ss7EvtHandler(WORD wEvent, UCHAR ucIpId, WORD wLen, PUCHAR pucData, int nPara) //add by wangjiang for cPCI 2003.4.23
{
    int  k;
    BOOL  bResult;
	PTCP_MSG pTcpMsg;
	PMSU  pMsu;
	if(pucData){
   		pTcpMsg = (PTCP_MSG) pucData;
    	pMsu = (PMSU)(pTcpMsg->ucMsu);
	}
	else{
		pTcpMsg = NULL;
		pMsu = NULL;
	}
    MSU         TempMsu;
    PMSU        pTempMsu = &TempMsu;
    TCP_MSG     TcpMsg;//added by ouyang 2002.10.15

    int   n, *ptr_int;
    PSERVERINFO pS;
    PDPCLIST pDpcList;
    PPCM_INFO pPcmInfo;
    PSS7LINK pL;
	char szStr[4096] = { 0 };
	int nTempLen = 0;
	unsigned char tempMsgBuf[300] = { 0 };
    //+++BEGIN+++ appened by xxb,for 七号信令服务器与客户端连接非正常断开,客户端状态错误, 2003.06.24
	WORD		u;
    PTUP_PCM pPcm;
    //+++END+++ appened by xxb,for 七号信令服务器与客户端连接非正常断开,客户端状态错误, 2003.06.24
#ifndef TcNo7_EXPORTS
    //++Start++ appended by cxq, for Tcap Sccp Message 2005.04.28
    BYTE        *pucMtp3Msg;//存放给Sccp的消息体
    int         nSccpWritePtr = 0;//写消息体指针
    BYTE        szSccpMsg[4096] = "";
    WORD        wSccpMsgLen = 0;
    //++End++ appended by cxq, for Tcap Sccp Message 2005.04.28
#endif
    PISUP_MSU pIsupMsu;
    DWORD  *p;
	
    if (nAppHandleMtp2Msu == 2) return TRUE;

	switch (ucIpId)
    {
    case MASTER_IPID: pS = &Master; break;
    case SLAVE_IPID: pS = &Slave; break;
    default:
//#ifdef SHP_A3_TRACE
        wsprintf(szDVStr, "<Ss7C@Ss7EvtHandler> ERROR: IpId=%x out of range! wEvent=%u", ucIpId, wEvent);
		debug_print(LOG_ERR,szDVStr);
//       OutputDebugString(szDVStr);
//#endif
        return TRUE;
    }

    switch (wEvent)
    {
    case E_TIMER:  // 定时器事件

        switch (pS->ucState)
        {
        case S_CONNECTED:

            if (!CheckTcpipSendbuf(ucIpId)) return TRUE;  //检查TCPIP/MMF发送缓冲区剩余条数
		
            if (!WriteSysCmdQueueToTcpip(ucIpId)) return TRUE; //发送系统命令到TCPIP

            break;

        case S_ACTIVE:
            if (pS->bMaster)
            {
                if (nMaxSs7Link) WriteL2MsuToMtp2();     //将C2T缓冲区中L2-MSU消息发送给硬件层

                if (!CheckTcpipSendbuf(ucIpId)) return TRUE;   //检查TCPIP/MMF发送缓冲区剩余条数

                if (nMaxSs7Link) CheckL2MsuFlowCtrl(ucIpId);   //客户端L2MSU流量控制

                if (!WriteSysCmdQueueToTcpip(ucIpId)) return TRUE; //发送系统命令到TCPIP

                if (nMaxSs7Link)
                {
                    if (!WriteLinkStateToTcpip(ucIpId)) return TRUE;  //发送信令链路上状态到TCPIP

                    if (!TransferL2MsuToTcpip(ucIpId, CHOMSU)) return TRUE; //发送信令链路倒换数据到TCPIP

                    if (!TransferL2MsuToTcpip(ucIpId, RCVMSU)) return TRUE; //发送信令链路接收数据到TCPIP
                }

                if (!WriteC4TToTcpip(ucIpId)) return TRUE;    //发送L4-MSU到服务器

                if (nMaxSs7Link)
                {
					g_linkstatesend++;
					if ((g_linkstatesend%100) == 0)
					{
						if (!WriteLinkSynToTcpip(ucIpId)) return TRUE;  // 发送信令链路同步信号和错误状态到服务器
					}
                }
            }
            else
            {
                if (!CheckTcpipSendbuf(ucIpId)) return TRUE;    //检查TCPIP/MMF发送缓冲区剩余条数

                if (!WriteSysCmdQueueToTcpip(ucIpId)) return TRUE;  //发送系统命令到TCPIP

                /*
                   if(nMaxSs7Link)
                   {
                //if(!WriteLinkStateToTcpip(ucIpId)) return TRUE;   //发送信令链路上状态到TCPIP
                //if(!WriteLinkSynToTcpip(ucIpId)) return TRUE;   // 发送信令链路同步信号和错误状态到服务器
                }
                */
            }

            break;
        }

        break;

    case E_LINKSTATE_CHANGED:

        if (!WriteLinkSynToTcpipEx(ucIpId, nPara)) return TRUE;   // 发送信令链路同步信号和错误状态到服务器

        break;

    case SOCKET_RCVMSG:    // TCPIP事件：收到消息
        switch (pTcpMsg->ucType)
        {
        case SERVER_DpcOpc:
            OnRcvDpcOpc(ucIpId, pTcpMsg, pS);
            return TRUE;

        case SERVER_TUPCicPcmNo:
            OnRcvTUPCicPcmNo(ucIpId, pTcpMsg);
            return TRUE;

            //++Start++added by ouyang for isup,2003.9.20
        case SERVER_ISUPCicPcmNo:
            OnRcvISUPCicPcmNo(ucIpId, pTcpMsg);
            return TRUE;
            //++End++added by ouyang for isup,2003.9.20
        case SERVER_SsmReadyAck:
            //+++BEGIN+++ added by xxb, for Ss7子业务字段可配置,2005.02.28
            ucSubService = pTcpMsg->ucMsu[0];
            TxTupMsu.ucSIO =
                TxTupACM.ucSIO =
                    TxTupGRQ.ucSIO  =
                        TxTupHead.ucSIO  = (ucSubService << 4) | (SIO_TUP & 0x0f);
            //+++END+++ added by xxb, for Ss7子业务字段可配置,2005.02.28

            if (pS->ucState != S_CONNECTED) DVRcvTcpEvent(TRUE,  "SERVER_SsmReadyAck", ucIpId, "S!=S_CONNECTED ==> S_ACTIVE")
                else if (bDVSs7ClntProc)        DVRcvTcpEvent(FALSE, "SERVER_SsmReadyAck", ucIpId, "S_CONNECTED ==> S_ACTIVE");

            //added by ouyang 2002.10.15
            if (pS->ucState != S_DISCONNECTED)
            {
                pS->ucState = S_ACTIVE;
                //added by liuby for 双网关 DSP速度处理太快，拔网线之后状态信息被提早
                //处理，导致真正ACTIVE的时候状态不能更新

                for (n = 0; n < nMaxSs7Link; n++)
                {
                    pL = &Ss7Link[n];

                    if (!pL->bIsActive) continue; //链路退出服务 //双网关

                    if (pL->bBackStatusIndex == TRUE)
                    {
                        FIFO_AppendMsg(pL->pQ_L2Status,
                                       sizeof(FIFOMSGHEAD) + pL->BackStatus.Head.wDataLen,
                                       (PUCHAR)&pL->BackStatus);
                        pL->bBackStatusIndex = FALSE;
                    }
                }

                //end
            }

            return TRUE;

        case SERVER_SsmExitAck:

            if (pS->ucState != S_ACTIVE) DVRcvTcpEvent(TRUE,  "SERVER_SsmExitAck", ucIpId, "S!=S_ACTIVE ==> S_CONNECTED")
                else if (bDVSs7ClntProc)     DVRcvTcpEvent(FALSE, "SERVER_SsmExitAck", ucIpId, "S_ACTIVE ==> S_CONNECTED");

            //added by ouyang 2002.10.15
            if (pS->ucState != S_DISCONNECTED)
            {
                pS->ucState = S_CONNECTED;
            }

            nCloseStep = CLOSE_OK;

            return TRUE;

        case SERVER_Close:

            if (!pS->bMaster)return TRUE;//added by ouyang 2002.10.15

            if (pS->ucState != S_ACTIVE) DVRcvTcpEvent(TRUE,  "SERVER_Close", ucIpId, "S!=S_ACTIVE ==> S_CONNECTED")
                else if (bDVSs7ClntProc)     DVRcvTcpEvent(FALSE, "SERVER_Close", ucIpId, "S_ACTIVE ==> S_CONNECTED");

            Ss7SendCmd(ucIpId, SERVER_CloseAck, 0, 0);

            //masked by ouyang 2002.10.15
            /* for(n=0; n<nMaxSs7Link; n++)
             {
             BreakSs7Link(n);
             Ss7Link[n].bIsActive = FALSE;
             }*/
            //added by ouyang 2002.10.15
            if (!bDblGtwy)
            {
                for (n = 0; n < nMaxSs7Link; n++)
                {
                    BreakSs7Link(n);
                    Ss7Link[n].bIsActive = FALSE;
                }

                for (n = 0; n < nMaxSs7LinkStatus; n++)  nSs7LinkStatus[n] = 0; //added by ouyang for 提供链路状态,2004.7.7
            }
            else if ((Master.ucState == S_DISCONNECTED) || (Slave.ucState == S_DISCONNECTED))
            {
                for (n = 0; n < nMaxSs7Link; n++)
                {
                    BreakSs7Link(n);
                    Ss7Link[n].bIsActive = FALSE;
                }

                for (n = 0; n < nMaxSs7LinkStatus; n++) nSs7LinkStatus[n] = 0; //added by ouyang for 提供链路状态,2004.7.7
            }

            //added by ouyang 2002.10.15
            if (pS->ucState != S_DISCONNECTED)
            {
                pS->ucState = S_CONNECTED;
            }

            return TRUE;

        case SERVER_MTP3OK:
        case SERVER_MTP3Unusuable:

            if (!pS->bMaster || pS->ucState != S_ACTIVE) return TRUE;

            if ((pDpcList = ValidateDpcIndex(ucIpId, pTcpMsg)) == NULL) return TRUE;

            bResult = (pTcpMsg->ucType == SERVER_MTP3OK) ? TRUE : FALSE;

            if (pDpcList->bMtp3OK != bResult)
            {
                pDpcList->bMtp3OK = bResult;

                if (bDVSs7ClntProc) DVShowClntRcvTcpMsg(ucIpId, pTcpMsg);

                //TupOnMtp3StatusTrans((int)pTcpMsg->ucPara, pDpcList->bMtp3OK);// masked by yy for SC-3542, 2009.10.27
                //IsupOnMtp3StatusTrans((int)pTcpMsg->ucPara, pDpcList->bMtp3OK);//masked by yy for SC-3542, 2009.10.27
				if (bAutoHandleTup) TupOnMtp3StatusTrans((int)pTcpMsg->ucPara, pDpcList->bMtp3OK);// added by yy for SC-3542, 2009.10.27
				if (bAutoHandleIsup) IsupOnMtp3StatusTrans((int)pTcpMsg->ucPara, pDpcList->bMtp3OK);//added by yy for SC-3542, 2009.10.27

                if (NO_EVENT != nEventWorkMode) // added by xxb,for 事件驱动,2004.05.14
                {
                    EventFilter(E_CHG_Mtp3State, pTcpMsg->ucPara, pDpcList->bMtp3OK);
                }
            }

            return TRUE;

        case SERVER_DisableL4SendMsu:
        case SERVER_EnableL4SendMsu:

            if (bDVSs7ClntProc) DVShowClntRcvTcpMsg(ucIpId, pTcpMsg);

            if (!pS->bMaster || pS->ucState != S_ACTIVE) return TRUE;

            if ((pDpcList = ValidateDpcIndex(ucIpId, pTcpMsg)) == NULL) return TRUE;

            pDpcList->bEnL4SendMsu = (pTcpMsg->ucType == SERVER_EnableL4SendMsu);

            return TRUE;

        case SERVER_LinkReadyAck:
            //added by ouyang 2002.10.15
            //if (!pS->bMaster || pS->ucState != S_ACTIVE) return TRUE;

            if ((pL = ValidateSs7Link(ucIpId, pTcpMsg)) == NULL) return TRUE;

            if (bDVSs7ClntProc) DVRcvLinkMsg(ucIpId, pTcpMsg);

            pL->bIsActive = TRUE;

            return TRUE;

        case SERVER_LinkLogoutAck:
            //added by ouyang 2002.10.15
            //if (!pS->bMaster || pS->ucState != S_ACTIVE) return TRUE;
#if 0 //防止起来时收到该消息！
            if ((pL = ValidateSs7Link(ucIpId, pTcpMsg)) == NULL) return TRUE;

            if (bDVSs7ClntProc) DVRcvLinkMsg(ucIpId, pTcpMsg);

            pL->bIsActive = FALSE;

            if (CheckSs7LinkLogout())
            {
                Ss7SendCmd(ucIpId, CLIENT_SsmExit, 0, 0);
                nCloseStep = CLOSE_WAIT_SSMEXITACK;
            }
            else if (Board[PcmInfo[pL->ucLocalPcmNo].nBId].nState == BS_STOPPING) //add by wangjiang for cPCI 2003.4.23---begin
            {
                pL->bChangingOver = TRUE;
                pL->bIsActive = TRUE;
            }   //add by wangjiang for cPCI 2003.4.23---end
#endif
            return TRUE;

        case SERVER_EnableL2SendMsu:
        case SERVER_DisableL2SendMsu:
            if (!pS->bMaster || pS->ucState != S_ACTIVE) return TRUE;

            if ((pL = ValidateSs7Link(ucIpId, pTcpMsg)) == NULL) return TRUE;

            if (bDVSs7ClntProc) DVRcvLinkMsg(ucIpId, pTcpMsg);

            pL->bEnL2SendMsu = (pTcpMsg->ucType == SERVER_EnableL2SendMsu);

            return TRUE;

        case MTP3_CmdFromL3ToL2:
            if (!pS->bMaster || pS->ucState != S_ACTIVE) return TRUE;

            if ((pL = ValidateSs7Link(ucIpId, pTcpMsg)) == NULL) return TRUE;

            pPcmInfo = &PcmInfo[pL->ucLocalPcmNo];			

            HwSendMsgToSys(DLLCMD_SS7SendL3ToMtp2Cmd,
                           pPcmInfo->nBId,
                           pL->board_ss7link_index,
                           sizeof(L3CMD),
                           pTcpMsg->ucMsu,
                           NULL);

            return TRUE;

        case MTP3_MsuFromL3ToL2:
			if (!nAppHandleMtp2Msu) {
				if (!pS->bMaster || pS->ucState != S_ACTIVE) return TRUE;

				if ((pL = ValidateSs7Link(ucIpId, pTcpMsg)) == NULL) return TRUE;

				FIFOPush(&pL->Q_C2T, 0, pMsu->wLength, pMsu->ucMsgBuf);
			}
            return TRUE;

        case MTP3_L3ToL4Msu:
            if (!pS->bMaster || pS->ucState != S_ACTIVE) return TRUE;

            //+++BEGIN+++ modify by xxb, for Ss7子业务字段可配置,2005.02.28
            if (bAutoHandleTup
                    && (pMsu->ucMsgBuf[0] ==/*SIO_TUP*/((ucSubService << 4) | (SIO_TUP&0x0f))))
            {

                if (bGetMsuOnAutoHandle)
                {
                    if (nSpCodeLen == 14)
                    {
                        TransformSp24ToSp14(pMsu, pTempMsu);
                    }
                    else pTempMsu = pMsu;

                    FIFOPush(&Q_C4R, pTcpMsg->ucType, pTempMsu->wLength, pTempMsu->ucMsgBuf);

                    if (NO_EVENT != nEventWorkMode)
                    {
                        EventFilter(E_RCV_Ss7Msu, 0, 0);
                    }
                }

				memcpy(g_tempMsu.ucMsgBuf,pMsu->ucMsgBuf,pMsu->wLength);	//backup origin msu.
				g_tempMsu.wLength=pMsu->wLength;

                ChangeCicPcm(&pMsu->ucMsgBuf[7], (WORD)pTcpMsg->ucPara);

                TupDispatch(pMsu->wLength, pMsu->ucMsgBuf, pTcpMsg->ucPara);
            }

            //++Start++added by ouyang for isup,2003.9.20
            else if (bAutoHandleIsup
                     && (pMsu->ucMsgBuf[0] ==/*SIO_ISUP*/((ucSubService << 4) | (SIO_ISUP&0x0f))))
            {//+++END+++ modify by xxb, for Ss7子业务字段可配置,2005.02.28

                if (bGetMsuOnAutoHandle)
                {
                    if (nSpCodeLen == 14)
                    {
                        TransformSp24ToSp14(pMsu, pTempMsu);
                    }
                    else pTempMsu = pMsu;

                    FIFOPush(&Q_C4R, pTcpMsg->ucType, pTempMsu->wLength, pTempMsu->ucMsgBuf);

                    if (NO_EVENT != nEventWorkMode)
                    {
                        EventFilter(E_RCV_Ss7Msu, 0, 0);
                    }
                }

                pIsupMsu = (PISUP_MSU)pMsu->ucMsgBuf;

                //pIsupMsu->wCic = pIsupMsu->wCic - PcmInfo[pTcpMsg->ucPara].cic_start;
                // ChangeCicPcm(&pMsu->ucMsgBuf[8], (WORD)pTcpMsg->ucPara);
                IsupDispatch(pMsu->wLength, pMsu->ucMsgBuf, pTcpMsg->ucPara);
            }

            //++End++added by ouyang for isup,2003.9.20
#if 0
#ifndef TcNo7_EXPORTS
            //++Start++added by cxq for Tcap Sccp,2005.04.28
            else if (bAutoHandleSccp//added by cxq for sccp原始消息, 2006.05.11
                     && pMsu->ucMsgBuf[0] == SIO_SCCP)
            {//打包源语头
                if (bGetMsuOnAutoHandle)
                {
                    if (nSpCodeLen == 14)
                    {
                        TransformSp24ToSp14(pMsu, pTempMsu);
                    }
                    else pTempMsu = pMsu;

                    FIFOPush(&Q_C4R, pTcpMsg->ucType, pTempMsu->wLength, pTempMsu->ucMsgBuf);

                    if (NO_EVENT != nEventWorkMode)
                    {
                        EventFilter(E_RCV_Ss7Msu, 0, 0);
                    }
                }

                pucMtp3Msg = (BYTE *)malloc(pMsu->wLength + 16);//消息长度 + 原语头长度

                memset(pucMtp3Msg, 0, pMsu->wLength + 16);
                *(WORD *)&pucMtp3Msg[nSccpWritePtr] = MTP_TRANSFER_IND;
                nSccpWritePtr += 2;
                *(WORD *)&pucMtp3Msg[nSccpWritePtr] = 0;
                nSccpWritePtr += 2;
                pucMtp3Msg[nSccpWritePtr++] = MtpTaskId;
                pucMtp3Msg[nSccpWritePtr++] = SccpTaskId;
                nSccpWritePtr += 8;
                *(WORD *)&pucMtp3Msg[nSccpWritePtr] = pMsu->wLength;
                nSccpWritePtr += 2;
                memcpy(&pucMtp3Msg[nSccpWritePtr], pMsu->ucMsgBuf, pMsu->wLength);
                SccpSaveReceivedMessage(pMsu->wLength + 16, &pucMtp3Msg[0]);
                SccpGetReceivedMessage((int *)&wSccpMsgLen, &szSccpMsg[0]);
				free(pucMtp3Msg);// added by for SC-5176 对方发SCCP包，系统内存就会增加, 2010.08.16
            }

            //++End++added by cxq for Tcap Sccp,2005.04.28
#endif
#endif
            else
            {
                //++Start++added by ouyang for Ss7支持14点码,2003.10.21
                if (nSpCodeLen == 14)
                {
                    TransformSp24ToSp14(pMsu, pTempMsu);
                    pMsu = pTempMsu;
                }

                //++End++added by ouyang for Ss7支持14点码,2003.10.21

                FIFOPush(&Q_C4R, pTcpMsg->ucType, pMsu->wLength, pMsu->ucMsgBuf);

                if (NO_EVENT != nEventWorkMode)  // added by xxb,for 事件驱动,2004.05.14
                {
                    EventFilter(E_RCV_Ss7Msu, 0, 0);
                }
            }

			//+++START+++added by ym for DS-35415 翻译SS7，SS7客户端信令输出到syslog 2015/05/11
			//原始信令输出到syslog
			memset(szStr, 0, 4096);
			memset(tempMsgBuf, 0, 300);
			memcpy(tempMsgBuf, pMsu->ucMsgBuf, pMsu->wLength);
			nTempLen = pMsu->wLength;
			if (nSpCodeLen == 14)
			{
				TransformSp24ToSp14(pMsu, pTempMsu);
			}
			else pTempMsu = pMsu;

			MakeRawMsuStr(nSpCodeLen, pTempMsu->wLength, (PUCHAR)pTempMsu->ucMsgBuf, szStr);
			write_ss7_syslog(szStr, false);
			//翻译后输出到syslog
			memset(szStr, 0, 4096);
			TranslateMsu(nTempLen, (PUCHAR)tempMsgBuf, szStr);
			write_ss7_syslog(szStr, false);
			//+++END+++added by ym for DS-35415 翻译SS7，SS7客户端信令输出到syslog 2015/05/11
            return TRUE;

        case SERVER_DisableClientTcpipSend:
        case SERVER_EnableClientTcpipSend:

            if (bDVSs7ClntProc) DVShowClntRcvTcpMsg(ucIpId, pTcpMsg);

            if (!pS->bMaster || pS->ucState != S_ACTIVE) return TRUE;

            Cfc.bEnClientSend = (pTcpMsg->ucType == SERVER_EnableClientTcpipSend) ? TRUE : FALSE;

            return TRUE;

            //added by ouyang 2002.10.15 for double gateway
        case GW_Switch:
            if (!pS->bMaster || pS->ucState != S_ACTIVE) return TRUE;

            Cfc.bEnClientSend = FALSE;

            TcpMsg.ucType = GW_SwitchAck;

            TcpMsg.ucPara = 0xff;

            TcpMsg.ucMsu[0] = 0;

            TcpClientSendMsg((WORD)ucIpId, sizeof(TCP_MSG_HEAD) + sizeof(UCHAR), (PUCHAR)(&TcpMsg));

            return TRUE;

        case GW_EmrgSwitch:
            //if (pS->bMaster || pS->ucState != S_ACTIVE) return TRUE;

            pS->bMaster = TRUE;

            if (ucIpId == MASTER_IPID) Slave.bMaster = FALSE;
            else                    Master.bMaster = FALSE;

            Cfc.bEnClientSend = TRUE;

            Ss7SendCmd(ucIpId, CLIENT_SsmReady, 0, 0);
            for (k = 0; k < nMaxSs7Link; k++)
                Ss7SendCmd(ucIpId, SS7LNK_LinkReady, Ss7Link[k].ucLocalPcmNo, 0);

            return TRUE;

        case GW_SwitchSuccess:
            //if (!pS->bMaster || pS->ucState != S_ACTIVE) return TRUE;

            pS->bMaster = FALSE;

            if (ucIpId == MASTER_IPID)
                Slave.bMaster = TRUE;
            else
                Master.bMaster = TRUE;

            Cfc.bEnClientSend = TRUE;

            Ss7SendCmd(ucIpId, CLIENT_SsmReady, 0, 0);

            for (k = 0; k < nMaxSs7Link; k++)
                Ss7SendCmd(ucIpId, SS7LNK_LinkReady, Ss7Link[k].ucLocalPcmNo, 0);

            return TRUE;

        case GW_Sync:
            break;

            //下面确定主从关系
        case GW_Master:
            //如果另外一个服务器为从服务器，则设置该服务器为主为正确，否则设置冲突
            if (ucIpId == MASTER_IPID)
            {
                if (!Slave.bMaster)
				{
                    pS->bMaster = TRUE;
				}
            }
            else if (!Master.bMaster)
            {
                pS->bMaster = TRUE;
            }

            if (!pS->bMaster)
            {
                TcpMsg.ucType = GW_SetMasterError;
                TcpMsg.ucPara = 0xff;
                TcpMsg.ucMsu[0] = 0;
                TcpClientSendMsg((WORD)ucIpId, sizeof(TCP_MSG_HEAD) + sizeof(UCHAR), (PUCHAR)(&TcpMsg));
            }

            Ss7SendCmd(ucIpId, CLIENT_SsmReady, 0, 0);

            for (k = 0; k < nMaxSs7Link; k++)
                Ss7SendCmd(ucIpId, SS7LNK_LinkReady, Ss7Link[k].ucLocalPcmNo, 0);


            return TRUE;

        case CONNECT_Sync:

            if (pS->ucState == S_CONNECTED || pS->ucState == S_ACTIVE)
            {
                TcpMsg.ucType = CONNECT_SyncAck;
                TcpMsg.ucPara = 0;
                p = (DWORD *)TcpMsg.ucMsu;
                *p = GetTickCount();
				
                TcpClientSendMsg((WORD)ucIpId, sizeof(TCP_MSG_HEAD) + sizeof(DWORD), (PUCHAR)(&TcpMsg));
            }

            break;

        case GW_Slave:
            pS->bMaster = FALSE;

            if (!WriteLastLinkStateToTcpip(ucIpId)) return TRUE; //发送信令链路上状态到TCPIP

            if (!WriteLinkSynToTcpip(ucIpId)) return TRUE;  // 发送信令链路同步信号和错误状态到服务器

            Ss7SendCmd(ucIpId, CLIENT_SsmReady, 0, 0);

            for (k = 0; k < nMaxSs7Link; k++)
                Ss7SendCmd(ucIpId, SS7LNK_LinkReady, Ss7Link[k].ucLocalPcmNo, 0);

            return TRUE;

        case GW_SetSlave:
            TcpMsg.ucType = GW_SetSlaveFail;

            TcpMsg.ucPara = 0xff;

            TcpMsg.ucMsu[0] = 0;

            if ((bSetSlave == ucIpId) || (bSetSlave == -1))
            {
                bSetSlave = ucIpId;
                TcpMsg.ucType = GW_SetSlaveAck;
            }

            TcpClientSendMsg((WORD)ucIpId, sizeof(TCP_MSG_HEAD) + sizeof(UCHAR), (PUCHAR)(&TcpMsg));

            return TRUE;

        case GW_SetSlaveOK:

            if (bSetSlave == ucIpId)
            {
                pS->bMaster = FALSE;
                bSetSlave = -1;

                if (ucIpId == MASTER_IPID) Slave.bMaster = TRUE;
                else                    Master.bMaster = TRUE;

				Ss7SendCmd(ucIpId, CLIENT_SsmReady, 0, 0);
				
				for (k = 0; k < nMaxSs7Link; k++)
					Ss7SendCmd(ucIpId, SS7LNK_LinkReady, Ss7Link[k].ucLocalPcmNo, 0);


            }

            return TRUE;

            //added by ouyang 2002.10.15.........end
        case SERVER_SpCodeLen:
            nSpCodeLen = (int)pTcpMsg->ucPara;
            return TRUE;

            //++start++added by ouyang for 提供链路状态,2004.7.7
        case SERVER_MTP2LinkStatus:

            if (!pS->bMaster || pS->ucState != S_ACTIVE) return TRUE;

            try  //added by xxh for SC-904, 2008.5.5
            {
                ptr_int = (int *)pTcpMsg->ucMsu;
                n = *ptr_int++;

                if (n >= nMaxSs7LinkStatus) return TRUE;

#ifndef SMG3064_MO
                nSs7LinkStatus[n] = *ptr_int;
#endif

                //+++Start+++ added by xxh for Get Event of SsmGetMtp2Status, 2006.12.18
                if (NO_EVENT != nEventWorkMode)
                {
                    EventFilter(E_CHG_Mtp2Status, pTcpMsg->ucPara, nSs7LinkStatus[pTcpMsg->ucPara]);
                }

                //+++end+++  added by xxh for Get Event of SsmGetMtp2Status, 2006.12.18
                return TRUE;
            }
            catch (...)   //added by xxh for SC-904, 2008.5.5
            {
                return FALSE;
            }

        case SERVER_MaxLink:

            if (!pS->bMaster || pS->ucState != S_ACTIVE) return TRUE;

            n = *((int*)pTcpMsg->ucMsu);

            if (n > MAX_SS7LINK) return TRUE;

            nMaxSs7LinkStatus = n;
#ifndef SMG3064_MO
            for (k = 0; k < nMaxSs7LinkStatus; k++) nSs7LinkStatus[k] = -1;
#endif
            return TRUE;

            //++end++added by ouyang for 提供链路状态,2004.7.7

        default:
//#ifdef SHP_A3_TRACE
            TcpipMsgToS(pTcpMsg->ucType, szDVStr0);

            wsprintf(szDVStr, "<Ss7C@Ss7EvtHandler>: rcv unexpected \"%S\" from TCPIP_%x", szDVStr0, ucIpId);

			debug_print(LOG_ERR,szDVStr);
//            OutputDebugString(szDVStr);

//#endif
            return TRUE;
        }

        break;

    case SOCKET_CONNECTED:   // TCPIP事件：与服务器的SOCKET连接成功
        if (pS->ucState == S_DISCONNECTED)
        {
            pS->ucState = S_CONNECTED;

            if (bDVSs7ClntProc) DVRcvTcpEvent(FALSE, "SOCKET_CONNECTED", ucIpId, "S_DISCONNECTED ==> S_CONNECTED");

            //+++BEGIN+++ Added by xxb,for SS7 客户端非法退出,通道不可用,2003.04.16
            Ss7SendCmd(ucIpId, CLIENT_SsmReset, 0, 0);

            Sleep(10);

            //+++END+++ Added by xxb,for SS7 客户端非法退出,通道不可用,2003.04.16

            Ss7SendCmd(ucIpId, CLIENT_SsmReady, 0, 0);

            for (k = 0; k < nMaxSs7Link; k++)
                Ss7SendCmd(ucIpId, SS7LNK_LinkReady, Ss7Link[k].ss7_link_id, 0);
        }
        break;

    case SOCKET_DISCONNECTED:  // TCPIP事件：与服务器的SOCKET连接断开
        //+++BEGIN+++ masked by xxb,for 七号信令服务器与客户端连接非正常断开,客户端状态错误, 2003.06.24
        /*
           if(pS->ucState != S_CONNECTED) DVRcvTcpEvent(TRUE,  "SOCKET_DISCONNECTED", ucIpId, "S!=S_CONNECTED ==> S_DISCONNECTED");
           else if(bDVSs7ClntProc)        DVRcvTcpEvent(FALSE, "SOCKET_DISCONNECTED", ucIpId, "S_CONNECTED ==> S_DISCONNECTED");
           pS->ucState = S_DISCONNECTED;
        //added by ouyang 2002.10.15

        //added by ouyang 2002.10.15
        if(bDblGtwy)// 双网关方式 //Added by xxb,2002.12.11
        {
        pS->bMaster=FALSE;
        bSetSlave=-1;
        }
        //pS->bMaster=FALSE;
        //bSetSlave=-1;
        */
        //+++END+++ masked by xxb,for 七号信令服务器与客户端连接非正常断开,客户端状态错误, 2003.06.24
	
        //+++BEGIN+++ appened by xxb,for 七号信令服务器与客户端连接非正常断开,客户端状态错误, 2003.06.24
        if (pS->ucState == S_CONNECTED || pS->ucState == S_ACTIVE)
        {
            //added by ouyang 2002.10.15
            if (bDblGtwy)// 双网关方式 //Added by xxb,2002.12.11
            {
                pS->bMaster = FALSE;
                bSetSlave = -1;

				Ss7SendCmd(ucIpId, CLIENT_SsmReady, 0, 0);
				
				for (k = 0; k < nMaxSs7Link; k++)
					Ss7SendCmd(ucIpId, SS7LNK_LinkReady, Ss7Link[k].ucLocalPcmNo, 0);


            }
            else if (pS->ucState == S_ACTIVE)
            {
				for(u=0; u<TupCfg.wMaxTupPcm; u++)
                {
                    pPcm = TupCfg.pTupPcm + u;
                    HandlePcmEvent(E_NET_DISCONNECTED, pPcm, NULL);
                }

                //++Start++added by ouyang for isup,2003.9.20
                PISUP_PCM pIsupPcm;
				for(u=0; u<IsupCfg.wMaxIsupPcm; u++)
                {
                    pIsupPcm = IsupCfg.pIsupPcm + u;
                    IsupHandlePcmEvent(E_ISUP_DISCONNECT, pIsupPcm, NULL, 0);
                }

                //++End++added by ouyang for isup,2003.9.20
#ifndef SMG3064_MO
                for (k = 0; k < nMaxSs7LinkStatus; k++) nSs7LinkStatus[k] = 0;//added by ouyang for 提供链路状态,2004.7.7
#endif
                for (u = 0; u < nMaxDpc; u++) DpcList[u].bMtp3OK = 0;//added by ouyang for 提供链路状态,2004.7.7
            }

            pS->ucState = S_DISCONNECTED;
        }//+++BEGIN+++ appened by xxb,for 七号信令服务器与客户端连接非正常断开,客户端状态错误, 2003.06.24
        break;

    case E_APP_CloseClient:  // SSM层命令：准备关闭客户端
        if (bDVSs7ClntProc) //OutputDebugString("<Ss7C@Ss7EvtHandler>: rcv \"E_APP_CloseClient\" from APP");
		{
			char szErr[100];
			sprintf(szErr,"<Ss7C@Ss7EvtHandler>: rcv \"E_APP_CloseClient\" from APP");
			debug_print(LOG_INFO,szErr);
		}

        switch (pS->ucState)
        {
        case S_CONNECTED:
        case S_ACTIVE:

            for (k = 0; k < nMaxSs7Link; k++) Ss7SendCmd(ucIpId, SS7LNK_LinkExit, Ss7Link[k].ss7_link_id, 0);

            break;
        }

        break;

        //add by wangjiang for cPCI 2003.4.23----begin
    case E_APP_StopBoard:

        if (bDVSs7ClntProc) //OutputDebugString("<Ss7C@Ss7EvtHandler>: rcv \"E_APP_StopBoard \" from APP");
		{
			char szErr[100];
			sprintf(szErr,"<Ss7C@Ss7EvtHandler>: rcv \"E_APP_StopBoard \" from APP");
			debug_print(LOG_INFO,szErr);
		}

        switch (pS->ucState)
        {
        case S_CONNECTED:
        case S_ACTIVE:

            for (k = 0; k < nMaxSs7Link; k++)
            {
                int nLocalPcm = Ss7Link[k].ucLocalPcmNo;

                if (PcmInfo[nLocalPcm ].nBId == nPara)
                    Ss7SendCmd(ucIpId, SS7LNK_LinkExit, Ss7Link[k].ss7_link_id , 0);
            }

            break;

        default:
            ;
        }

        break;

    case E_APP_StartBoard:

        if (bDVSs7ClntProc) //OutputDebugString("<Ss7C@Ss7EvtHandler>: rcv \"E_APP_StartBoard \" from APP");
		{
			char szErr[100];
			sprintf(szErr,"<Ss7C@Ss7EvtHandler>: rcv \"E_APP_StartBoard \" from APP");
			debug_print(LOG_INFO,szErr);
		}

        switch (pS->ucState)
        {
        case S_CONNECTED:
        case S_ACTIVE:
            Ss7SendCmd(ucIpId, CLIENT_SsmReady, 0, 0); //也许可以去掉？

            for (k = 0; k < nMaxSs7Link; k++)
            {
                int nLocalPcm = Ss7Link[k].ucLocalPcmNo;

                if (PcmInfo[nLocalPcm ].nBId == nPara)
                    Ss7SendCmd(ucIpId, SS7LNK_LinkReady, Ss7Link[k].ss7_link_id , 0);
            }

            break;

        default:
            ;
        }

        break;

        //add by wangjiang for cPCI 2003.4.23----end

    default:
//#ifdef SHP_A3_TRACE
        wsprintf(szDVStr, "<Ss7C@Ss7EvtHandler> ERROR: rcv unexpected event=%d, IpId=%x", wEvent, ucIpId);
		debug_print(LOG_ERR,szDVStr);
//        OutputDebugString(szDVStr);
//#endif
        return TRUE;
    }

    return TRUE;
}


//RETURN:
// FALSE: TCP/IP transmit-buffer is full
// TRUE: sending MSU succeeds
BOOL Ss7SendMsu(WORD wLen, PVOID pV, int nDpcIndex)
{
    //masked by xxb, for 错误的失败原因,2004.05.10
    //return FIFOPush(&DpcList[nDpcIndex].Q_C4T, 0, wLen, pV);
    //+++BEGIN+++ added by xxb, for 错误的失败原因,2004.05.10
    BOOL bRet = FIFOPush(&DpcList[nDpcIndex].Q_C4T, 0, wLen, pV);

    if (!bRet)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Ss7 sending-MSU-buffer is full");
		debug_print(LOG_ERR,szSsmErrMsg);
    }

    return bRet;

    //+++END+++ added by xxb, for 错误的失败原因,2004.05.10
}


//add by wangjiang for cPCI 2003.4.23---begin
void Ss7OnStopBoard(int nBId)
{
    EnterCriticalSection(&csSs7APILock);
    Ss7EvtHandler(E_APP_StopBoard, MASTER_IPID, 0, NULL, nBId);

    if (bDblGtwy)
        Ss7EvtHandler(E_APP_StopBoard, SLAVE_IPID, 0, NULL, nBId);

    LeaveCriticalSection(&csSs7APILock);
}


void Ss7OnStartBoard(int nBId)
{
    PTUP_PCM pPcm;
	WORD		w, u;

	for(u=0; u<TupCfg.wMaxTupPcm; u++)
    {
        pPcm = TupCfg.pTupPcm + u;

        if (PcmInfo[pPcm->ucLocalPcmNo].nBId != nBId)
            continue;

        w = PcmInfo[pPcm->ucLocalPcmNo].wPcmLinkStatus & 0x0002;

        HandlePcmEvent(w ? E_TUPPCM_SyncLos : E_TUPPCM_Sync, pPcm, NULL);
    }

    EnterCriticalSection(&csSs7APILock);

    Ss7EvtHandler(E_APP_StartBoard, MASTER_IPID, 0, NULL, nBId);

    if (bDblGtwy)
        Ss7EvtHandler(E_APP_StartBoard, SLAVE_IPID, 0, NULL, nBId);

    LeaveCriticalSection(&csSs7APILock);
}

//add by wangjiang for cPCI 2003.4.23---end


//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@ SS7 API FUNCTION @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@




//RETURN:
// -1:  error occured
// 0:  SS1 operatoin is not supported by this channel
int WINAPI SsmSendSs7Msu(WORD wMsuLength, PUCHAR pucMsuBuf)
{
    BOOL  bResult;
    PMSU_HEAD pSs7Head = (PMSU_HEAD)pucMsuBuf;
    DWORD  dwDpc;
    int   nDpcIndex;

    UCHAR       pucMsu[MAX_SS7MSUBYTES];//added by ouyang for Ss7支持14点码,2003.10.21
    WORD        wLen = wMsuLength;

    //+++start+++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25

    if (wMsuLength > 273)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Value of wMsuLength must less than or equal to 273");
        return -1;
    }

    //+++ end +++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmSendSs7Msu(%d, 0x%08lx): ", wMsuLength, pucMsuBuf);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateSs7Api()) return -1;

    //++Start++added by ouyang for Ss7支持14点码,2003.10.21
    if (nSpCodeLen == 14)
    {
        wLen = TransformSp14ToSp24Ex(pucMsuBuf, pucMsu, wMsuLength);
        pSs7Head = (PMSU_HEAD)pucMsu;
        pucMsuBuf = pucMsu;
    }

    //++End++added by ouyang for Ss7支持14点码,2003.10.21

    // 检查DPC字段是否合法
    dwDpc = (pSs7Head->Dpc.ucMsa << 16) + (pSs7Head->Dpc.ucSsa << 8) + pSs7Head->Dpc.ucSp;

    for (nDpcIndex = 0; nDpcIndex < nMaxDpc; nDpcIndex++)
        if (dwDpc == DpcList[nDpcIndex].dwDpc) break;

    if (!ValidateDpcNo(nDpcIndex)) return -1;
    else if (!DpcList[nDpcIndex].bQ_C4TAllocated)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Operation not open when C4T for DPC[%d] unallocated!", nDpcIndex);
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }
    else if (!DpcList[nDpcIndex].bMtp3OK) // DPC信令不可达
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Operation not open when router to DPC[%d] unavailable!", nDpcIndex);
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }

    EnterCriticalSection(&csSs7APILock);

    //bResult = Ss7SendMsu(wMsuLength, pucMsuBuf, nDpcIndex);//masked by ouyang for Ss7支持14点码,2003.10.21
    bResult = Ss7SendMsu(wLen, pucMsuBuf, nDpcIndex);//added by ouyang for Ss7支持14点码,2003.10.21
    LeaveCriticalSection(&csSs7APILock);

    if (!bResult)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "UP-MSU transmit buffer is full!");
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }

    APIDEBUG_RETURN_OK

    return 0;
}

//+++start+++ added by cxq for Send ss7 msu, 2007.03.02
int WINAPI SsmSendSs7MsuEx(int ch, int nNewStep, WORD wMsuLength, PUCHAR pucMsuBuf)
{
    int nResult = -1;
    int nPcmNo = -1;
    int nDpcIndex = -1;
    PISUPCIC_INFO pISUPCic = NULL;
    PCIC_INFO   pTupCic = NULL;

    UCHAR       ucMsu[MAX_SS7MSUBYTES];
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmSendSs7MsuEx(%d, %d, %d, 0x%08lx): ", ch, nNewStep, wMsuLength, pucMsuBuf);
    }
	
#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    if (wMsuLength > 264)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Value of wMsuLength must less than or equal to 264");
        
#ifdef SHP_A3_TRACE
		if (Cfg.bApiDbg)
		{
			DVApiShowError(ch);
		}
#endif
		return -1;
    }

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    switch (pCh->nHwChType)
    {
    case TUP_CH:

        if (0xffff == pCh->wCicIndex) return -1;

        pTupCic = TupCfg.pCicInfo + pCh->wCicIndex;

        nPcmNo = pTupCic->ucLocalPcmNo;

        nDpcIndex = PcmInfo[nPcmNo].nDpcIndex;

        PTUP_HEAD pTupHead;

        pTupHead = (PTUP_HEAD)ucMsu;

        pTupHead->ucSIO = SIO_TUP;

        // 设置DPC字段
        pTupHead->Dpc.ucSp  = DpcList[nDpcIndex].Dpc.ucSp ;

        pTupHead->Dpc.ucSsa = DpcList[nDpcIndex].Dpc.ucSsa;

        pTupHead->Dpc.ucMsa = DpcList[nDpcIndex].Dpc.ucMsa;

        // 设置OPC字段
        pTupHead->Opc.ucSp  = DpcList[nDpcIndex].Opc.ucSp;

        pTupHead->Opc.ucSsa = DpcList[nDpcIndex].Opc.ucSsa;

        pTupHead->Opc.ucMsa = DpcList[nDpcIndex].Opc.ucMsa;

        pTupHead->wCic = pTupCic->wCic;

        memcpy(ucMsu + 9, pucMsuBuf, wMsuLength);

        EnterCriticalSection(&csSs7APILock);

        nResult = Ss7SendMsu(wMsuLength + 9, ucMsu, nDpcIndex);

        LeaveCriticalSection(&csSs7APILock);

        break;

    case ISUP_CH:
        if (0xffff == pCh->wCicIndex) return -1;//added by xxb, for new no voice res circuit,2005.07.28

        pISUPCic = IsupCfg.pCicInfo + pCh->wCicIndex;

        nPcmNo = pISUPCic->ucLocalPcmNo;

        nDpcIndex = PcmInfo[nPcmNo].nDpcIndex;

        PISUP_MSU pIsupMsu;

        pIsupMsu = (PISUP_MSU)ucMsu;

        pIsupMsu->ucSIO = (ucSubService << 4) | (SIO_ISUP & 0x0f);

        // 设置DPC字段
        pIsupMsu->Dpc.ucSp  = DpcList[nDpcIndex].Dpc.ucSp ;

        pIsupMsu->Dpc.ucSsa = DpcList[nDpcIndex].Dpc.ucSsa;

        pIsupMsu->Dpc.ucMsa = DpcList[nDpcIndex].Dpc.ucMsa;

        // 设置OPC字段
        pIsupMsu->Opc.ucSp  = DpcList[nDpcIndex].Opc.ucSp;

        pIsupMsu->Opc.ucSsa = DpcList[nDpcIndex].Opc.ucSsa;

        pIsupMsu->Opc.ucMsa = DpcList[nDpcIndex].Opc.ucMsa;

        pIsupMsu->ucSLS = pISUPCic->wCic & 0x0f; //SLC用CIC的低4位

        pIsupMsu->wCic = pISUPCic->wCic;

        memcpy(ucMsu + 10, pucMsuBuf, wMsuLength);

        EnterCriticalSection(&csSs7APILock);

        nResult = Ss7SendMsu(wMsuLength + 10, ucMsu, nDpcIndex);

        LeaveCriticalSection(&csSs7APILock);

        break;

    default:
        nResult = -1;
    }
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
		if (nResult == -1)
		{
			DVApiShowError(ch);
		} 
		else
		{
			DVApiShowOK(ch);
		}
    }
#endif
    return nResult;
}

//+++ end +++ added by cxq for Send ss7 msu, 2007.03.02

//RETURN:
// -1:  error occured
// 0:  no SS7-UP-MSU received
// >0:  length of received SS7-UP-MSU
int WINAPI SsmGetSs7Msu(PUCHAR pucMsuBuf)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmGetSs7Msu(0x%08lx): ", pucMsuBuf);
    }

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateSs7Api()) return -1;

    UCHAR uc;

    int nResult = (int) FIFOPop(&Q_C4R, &uc, pucMsuBuf);

    static int nSsmGetSs7Msu = -100;

#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        if (nResult > 0)
        {
            nSsmGetSs7Msu = nResult;
            wsprintf(szDbgApi0, "return=%d", nResult);
            strcat(szDbgApi, szDbgApi0);

            if (nResult > 0)
            {
                wsprintf(szDbgApi0, ": data=");
                strcat(szDbgApi, szDbgApi0);
                int n = (nResult > 50) ? 50 : nResult;
                int k;
                PUCHAR pucMsu = pucMsuBuf;

                for (k = 0; k < n; k++)
                {
                    wsprintf(szDbgApi0, "%02x ", pucMsu[k]);
                    strcat(szDbgApi, szDbgApi0);
                }

                if (nResult > 50) strcat(szDbgApi, "......");

                //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
                OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.121.4
            }
        }
        else if (nSsmGetSs7Msu != nResult)
        {
            nSsmGetSs7Msu = nResult;
            APIDEBUG_RETURN_INT(nResult);
        }
    }

#endif
    return nResult;
}

int WINAPI SsmGetMaxSs7link()
{	
#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) {
		*DbgApiCh = -1;
		wsprintf(szDbgApi,"<API> SsmGetMaxSs7link(): ");
	}
#endif

	if(!SsmApiIsOpen()) return -1;

#ifdef SHP_A3_TRACE	
	static int nSsmGetMaxSs7link = -100;
	if(Cfg.bApiDbg && nSsmGetMaxSs7link != nMaxSs7Link)
	{
		nSsmGetMaxSs7link = nMaxSs7Link;
		APIDEBUG_RETURN_INT(nMaxSs7Link);
	}
#endif
	
	return nMaxSs7Link;
}

int WINAPI SsmGetSs7Mtp2Msu(int ss7link, PUCHAR pucPara, PUCHAR pucMsuBuf)
{
#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) {
		*DbgApiCh = -1;
		wsprintf(szDbgApi,"<API> SsmGetSs7Mtp2Msu(%d, 0x%08lx, 0x%08lx): ", ss7link, pucPara, pucMsuBuf);
	}
#endif
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateSs7Api(1)) return -1;

	SS7LINK		*pL;
	unsigned char uc;

	if (ss7link >= nMaxSs7Link || ss7link <0) {
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg,"Parameter ss7link=%d invalid\n!", ss7link);
#ifdef SHP_A3_TRACE 
		if(Cfg.bApiDbg) {
			APIDEBUG_APPEND_ERRMSG
		}
#endif
		return -1;
	}

	pL = &Ss7Link[ss7link];
	int nResult = (int)FIFOPop(&pL->Q_C2R, &uc, pucMsuBuf);
	
#ifdef SHP_A3_TRACE 
	static int nSsmGetSs7Mtp2Msu = -100;
	if (Cfg.bApiDbg) {
		if (nResult > 0) {
			nSsmGetSs7Mtp2Msu = nResult;
			wsprintf(szDbgApi0,"return=%d",nResult);
			strcat(szDbgApi,szDbgApi0);
			if(nResult > 0) 
			{
				wsprintf(szDbgApi0,": data=");
				strcat(szDbgApi,szDbgApi0);
				int n = (nResult>50) ? 50: nResult;
				int k;
				PUCHAR pucMsu = pucMsuBuf;
				for(k=0; k<n; k++)
				{
					wsprintf(szDbgApi0,"%02x ",pucMsu[k]);
					strcat(szDbgApi,szDbgApi0);
				}
				if(nResult > 50) strcat(szDbgApi,"......");				
				OutputDbgviewMsg(szDbgApi);
			}
		}
		else if(nSsmGetSs7Mtp2Msu != nResult)
		{
			nSsmGetSs7Mtp2Msu = nResult;
			APIDEBUG_RETURN_INT(nResult);
		}
	}
#endif

	return nResult;
}

//RETURN:
// 0: Successful
// -1:	error occured.
int WINAPI SsmSendSs7Mtp2Msu(int ss7link, WORD wMsuLength, PUCHAR pucMsuBuf)
{
	SS7LINK		*pL;
	int			nRet;

#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) {
		*DbgApiCh = -1;
		wsprintf(szDbgApi, "<API> SsmSendSs7Mtp2Msu(%d, %u, 0x%08lx): ", ss7link, wMsuLength, pucMsuBuf);
	}
#endif

	if(wMsuLength > 273)
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg, "Value of wMsuLength must less than or equal to 273");
#ifdef SHP_A3_TRACE 
		if(Cfg.bApiDbg) {
			APIDEBUG_APPEND_ERRMSG
		}
#endif
		return -1;
	}

	if(!SsmApiIsOpen()) return -1;
	if(!ValidateSs7Api(1)) return -1;
	if (ss7link >= nMaxSs7Link || ss7link <0) {
		wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg,"Parameter ss7link=%d invalid\n!", ss7link);
#ifdef SHP_A3_TRACE 
		if(Cfg.bApiDbg) {
			APIDEBUG_APPEND_ERRMSG
		}
#endif		
		return -1;
	}

	pL = &Ss7Link[ss7link];
	if (FIFOPush(&pL->Q_C2T, 0, wMsuLength, pucMsuBuf)) {
		nRet = 0;
	}
	else {
		wErrorCode = C_ERROR_OP_FAILURE;
		wsprintf(szSsmErrMsg,"Send Ss7Mtp2Msu error: FIFO full\n!");
		nRet = -1;
	}

#ifdef SHP_A3_TRACE 
	if(Cfg.bApiDbg) {
		APIDEBUG_RETURN_INT(nRet)
	}
#endif

	return nRet;
}

int WINAPI SsmSs7Mtp2CmdCtrl(int ss7link, int l3_cmd, unsigned char *param, int len)
{
	unsigned char fsn;

#ifdef SHP_A3_TRACE 
	APIDEBUG_PROLOG();
	if(Cfg.bApiDbg) {
		*DbgApiCh = -1;
		wsprintf(szDbgApi,"<API> SsmSs7Mtp2CmdCtrl(%d, %d): ", ss7link, l3_cmd);
	}
#endif
	
	if(!SsmApiIsOpen()) return -1;
	if(!ValidateSs7Api(1)) return -1;
	
	SS7LINK		*pL;
	
	if (ss7link >= nMaxSs7Link || ss7link <0) {
		wErrorCode = wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg,"Parameter ss7link=%d invaild!\n", ss7link);
#ifdef SHP_A3_TRACE 
		if(Cfg.bApiDbg) {
			APIDEBUG_APPEND_ERRMSG
		}
#endif
		return -1;
	}
	
	pL = &Ss7Link[ss7link];	
	switch (l3_cmd)
	{
	case SS7_MTP2_START:
		if (pL->L3_command.L3_L2_Indi != 1) 
		{
			pL->L3_command.L3_L2_Indi = 1;
			pL->update_cmd = 1;
		}
		break;
		
	case SS7_MTP2_STOP:
		if (pL->L3_command.L3_L2_Indi != 2) 
		{
			pL->L3_command.L3_L2_Indi = 2;
			pL->update_cmd = 1;
		}
		break;
		
	case SS7_MTP2_EMGCY:
		if (pL->L3_command.L3_L2_Emergy != 1) 
		{
			pL->L3_command.L3_L2_Emergy = 1;
			pL->update_cmd = 1;
		}
		break;
		
	case SS7_MTP2_EMGCY_CLRD:
		if (pL->L3_command.L3_L2_Emergy != 0) 
		{
			pL->L3_command.L3_L2_Emergy = 0;
			pL->update_cmd = 1;
		}
		break;

	case SS7_MTP2_RTV_BSNT: //MTP2 BSNT Retrieval Request
		ss7_l2tol3_event(ss7link, SS7_MTP2_RXD_BSNT, 1, (unsigned char *)&pL->OldMtp2Status.CFSN);
		break;

	case SS7_MTP2_RTVL_REQ: //MTP2 Retrieval Request
		if(len >= 1) fsn = *param;
		
		if (fsn <128) 
		{
			if (pL->L3_command.ChangeOver != 1)
			{
				pL->L3_command.ChangeOver = 1;
				pL->L3_command.AFSN = fsn;
				pL->update_cmd = 1;
			}
		}
		else
		{
			if (pL->L3_command.EmergencyChangeOver != 1)
			{
				pL->L3_command.EmergencyChangeOver = 1;
				pL->update_cmd = 1;
			}
		}
		break;
		
	default:
		wErrorCode = wErrorCode = C_ERROR_INVALID_PARAMETER;
		wsprintf(szSsmErrMsg,"Parameter l3_cmd=%d unknow!\n", l3_cmd);
#ifdef SHP_A3_TRACE 
		if(Cfg.bApiDbg) {
			APIDEBUG_APPEND_ERRMSG
		}
#endif
		return -1;
	}	

#ifdef SHP_A3_TRACE 
	APIDEBUG_RETURN_OK;
#endif
		
	return 0;
}

//
// PCH_INFO pCh, pointer channel struct.
// int direct, ss7 msu direction: 0 receive, 1 send.
// WORD wLen, ss7 msu length
// PUCHAR pMsuData, pointer ss7 msu context.
//
void ss7_l2tol3_event(int ss7link, int ind_type, WORD wLen, PUCHAR pData)
{
	SSM_SIMPLEEVENT SimpleEvent;

	memset(&SimpleEvent, 0, sizeof(SSM_SIMPLEEVENT));
	
	SimpleEvent.wEventCode = E_Ss7_L2ToL3_IND;	
	SimpleEvent.nReference = ss7link;
	SimpleEvent.dwParam = ind_type;
	SimpleEvent.dwDataLength = wLen;
	EnterCriticalSection(&csEventFilterLock);
	EventFilterA(&SimpleEvent, pData);
	LeaveCriticalSection(&csEventFilterLock);


	return;
}

int WINAPI SsmGetMtp3State()
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmGetMtp3State( ): ");
    }

#endif
    int nResult = DpcList[0].bMtp3OK ? 1 : 0;

    static int nSsmGetMtp3State = -100;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& nSsmGetMtp3State!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        nSsmGetMtp3State = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

#endif
    return nResult;
}

int WINAPI SsmGetMtp3StateEx(int nDpcNo)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmGetMtp3StateEx(%d): ", nDpcNo);
    }

#endif
    if (!ValidateSs7Api()) return -1;

    if (!ValidateDpcNo(nDpcNo)) return -1;

    int nResult = DpcList[nDpcNo].bMtp3OK ? 1 : 0;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& DpcList[nDpcNo].nSsmGetMtp3StateEx!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        DpcList[nDpcNo].nSsmGetMtp3StateEx = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

#endif
    return nResult;
}

//++Start++added by ouyang for Ss7支持14点码,2003.10.21
int  TransformSp14ToSp24Ex(PUCHAR pSource, PUCHAR pResult, int nLen)
{
	unsigned char ucTmp;
    if (nLen < 6)
        return 0;

    pResult[0] = pSource[0];//SIO

    //DPC
    pResult[1]  = pSource[1] & 0x07; //0000 0xxx

    pResult[2]  = (pSource[1] & 0xf8) >> 3;//0000 0xxx xxxx x000

    pResult[2] |= (pSource[2] & 0x07) << 5;

    pResult[3]  = (pSource[2] & 0x38) >> 3;//00xx x000

    //OPC
    pResult[4]  = (pSource[2] & 0xc0) >> 6;//0000 000x xx00 0000

    pResult[4] |= (pSource[3] & 0x01) << 2;

    pResult[5]  = (pSource[3] & 0xfe) >> 1;//0000 000x xxxx xxx0

    pResult[5] |= (pSource[4] & 0x01) << 7;

    pResult[6]  = (pSource[4] & 0x0e) >> 1;//0000 xxx0

    switch (pSource[0]&0x0f)
    {
    case SIO_TUP&0x0f:
        //CIC:12->16
        pResult[7]  = (pSource[4] & 0xf0) >> 4; //0000 xxxx xxxx 0000
        pResult[7] |= (pSource[5] & 0x0f) << 4;
        pResult[8]  = (pSource[5] & 0xf0) >> 4; //xxxx 0000

		ucTmp = pResult[7];
		pResult[7] = pResult[8];
		pResult[8] = ucTmp;

        memcpy(&pResult[9], &pSource[6], nLen - 6);
        break;

    default:
        //SLS:4->8
        pResult[7]  = (pSource[4] & 0xf0) >> 4; //xxxx 0000

        memcpy(&pResult[8], &pSource[5], nLen - 5);

		ucTmp = pResult[8];
		pResult[8] = pResult[9];
		pResult[9] = ucTmp;

        break;
    }

    return nLen + 3;
}


BOOL  TransformSp24ToSp14(PMSU pSource, PMSU pResult)
{
	unsigned char ucTmp;
    if (pSource->wLength < 9)
        return FALSE;

    pResult->ucMsgBuf[0] = pSource->ucMsgBuf[0];//SIO

    //DPC
    pResult->ucMsgBuf[1]  = pSource->ucMsgBuf[1] & 0x07;        //0000 0xxx

    pResult->ucMsgBuf[1] |= (pSource->ucMsgBuf[2] & 0x1f) << 3;//0000 0xxx xxxx x000

    pResult->ucMsgBuf[2]  = (pSource->ucMsgBuf[2] & 0xe0) >> 5;

    pResult->ucMsgBuf[2] |= (pSource->ucMsgBuf[3] & 0x07) << 3;//00xx x000

    //OPC
    pResult->ucMsgBuf[2] |= (pSource->ucMsgBuf[4] & 0x03) << 6;//0000 000x xx00 0000

    pResult->ucMsgBuf[3]  = (pSource->ucMsgBuf[4] & 0x04) >> 2;

    pResult->ucMsgBuf[3] |= (pSource->ucMsgBuf[5] & 0x7f) << 1;//0000 000x xxxx xxx0

    pResult->ucMsgBuf[4]  = (pSource->ucMsgBuf[5] & 0x80) >> 7;

    pResult->ucMsgBuf[4] |= (pSource->ucMsgBuf[6] & 0x07) << 1;//0000 xxx0

    switch (pSource->ucMsgBuf[0]&0x0f)
    {
    case SIO_TUP&0x0f:
        //CIC:12->16
		ucTmp = pSource->ucMsgBuf[7];
		pSource->ucMsgBuf[7] = pSource->ucMsgBuf[8];
		pSource->ucMsgBuf[8] = ucTmp;

        pResult->ucMsgBuf[4] |= (pSource->ucMsgBuf[7] & 0x0f) << 4; //0000 xxxx xxxx 0000
        pResult->ucMsgBuf[5]  = (pSource->ucMsgBuf[7] & 0xf0) >> 4;
        pResult->ucMsgBuf[5] |= (pSource->ucMsgBuf[8] & 0x0f) << 4; //xxxx 0000

        memcpy(&pResult->ucMsgBuf[6], &pSource->ucMsgBuf[9], pSource->wLength - 9);
        pResult->wLength = pSource->wLength - 3;
        break;

    default:
        //SLS:4->8
        pResult->ucMsgBuf[4] |= (pSource->ucMsgBuf[7] & 0x0f) << 4; //xxxx 0000

		ucTmp = pSource->ucMsgBuf[8];
		pSource->ucMsgBuf[8] = pSource->ucMsgBuf[9];
		pSource->ucMsgBuf[9] = ucTmp;

        memcpy(&pResult->ucMsgBuf[5], &pSource->ucMsgBuf[8], pSource->wLength - 8);
        pResult->wLength = pSource->wLength - 3;
        break;
    }

    return TRUE;
}

//++End++added by ouyang for Ss7支持14点码,2003.10.21

//++Start++added by ouyang for 提供链路状态,2004.7.7
void InitSs7LinkStatus()
{
    int i;
    nMaxSs7LinkStatus = 0;

    for (i = 0; i < MAX_SS7LINK; i++)
    {
        nSsmGetSs7LinkStatus[i] = -100;
#ifndef SMG3064_MO
        nSs7LinkStatus[i] = 0;
#else
		nSs7LinkStatus[i] = -1;
#endif
    }
}

int WINAPI SsmGetMtp2Status(int nLinkNum)
{
#ifdef SHP_A3_TRACE

	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> SsmGetMtp2Status(%d): ", nLinkNum);
    }

#endif
    if (!ValidateSs7Api()) return -1;

    if (nLinkNum >= nMaxSs7LinkStatus)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Invalid Parameter,Max Number of SS7_Link = %d!", nMaxSs7LinkStatus);
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }

    int nResult = nSs7LinkStatus[nLinkNum];

#ifdef SHP_A3_TRACE

	if(Cfg.bApiDbg ) //&& nSsmGetSs7LinkStatus[nLinkNum]!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        nSsmGetSs7LinkStatus[nLinkNum] = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

#endif
    return nResult;

}

//++end++added by ouyang for 提供链路状态,2004.7.7

#ifdef TcNo7_EXPORTS
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@ SS7 SHG API FUNCTION @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

//RETURN:
// -1:  error occured
// 0:  SS1 operatoin is not supported by this channel
int WINAPI ShgSendSs7Msu(WORD wMsuLength, PUCHAR pucMsuBuf)
{
    BOOL  bResult;
    PMSU_HEAD pSs7Head = (PMSU_HEAD)pucMsuBuf;
    DWORD  dwDpc;
    int   nDpcIndex;

    UCHAR       pucMsu[MAX_SS7MSUBYTES];//added by ouyang for Ss7支持14点码,2003.10.21
    WORD        wLen = wMsuLength;

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> ShgSendSs7Msu(%d, 0x%08lx): ", wMsuLength, pucMsuBuf);
    }

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateSs7Api()) return -1;

    //++Start++added by ouyang for Ss7支持14点码,2003.10.21
    if (nSpCodeLen == 14)
    {
        wLen = TransformSp14ToSp24Ex(pucMsuBuf, pucMsu, wMsuLength);
        pSs7Head = (PMSU_HEAD)pucMsu;
        pucMsuBuf = pucMsu;
    }

    //++End++added by ouyang for Ss7支持14点码,2003.10.21

    // 检查DPC字段是否合法
    dwDpc = (pSs7Head->Dpc.ucMsa << 16) + (pSs7Head->Dpc.ucSsa << 8) + pSs7Head->Dpc.ucSp;

    for (nDpcIndex = 0; nDpcIndex < nMaxDpc; nDpcIndex++)
        if (dwDpc == DpcList[nDpcIndex].dwDpc) break;

    if (!ValidateDpcNo(nDpcIndex)) return -1;
    else if (!DpcList[nDpcIndex].bQ_C4TAllocated)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Operation not open when C4T for DPC[%d] unallocated!", nDpcIndex);
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }
    else if (!DpcList[nDpcIndex].bMtp3OK) // DPC信令不可达
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "Operation not open when router to DPC[%d] unavailable!", nDpcIndex);
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }

    EnterCriticalSection(&csSs7APILock);

    //bResult = Ss7SendMsu(wMsuLength, pucMsuBuf, nDpcIndex);//masked by ouyang for Ss7支持14点码,2003.10.21
    bResult = Ss7SendMsu(wLen, pucMsuBuf, nDpcIndex);//added by ouyang for Ss7支持14点码,2003.10.21
    LeaveCriticalSection(&csSs7APILock);

    if (!bResult)
    {
        wErrorCode = C_ERROR_OP_UNOPENED;
        wsprintf(szSsmErrMsg, "UP-MSU transmit buffer is full!");
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }

    APIDEBUG_RETURN_OK

    return 0;
}

//RETURN:
// -1:  error occured
// 0:  no SS7-UP-MSU received
// >0:  length of received SS7-UP-MSU
int WINAPI ShgGetSs7Msu(PUCHAR pucMsuBuf)
{
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> ShgGetSs7Msu(0x%08lx): ", pucMsuBuf);
    }

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateSs7Api()) return -1;

    UCHAR uc;

    int nResult = (int) FIFOPop(&Q_C4R, &uc, pucMsuBuf);

    static int nSsmGetSs7Msu = -100;

    if (Cfg.bApiDbg)
    {
        if (nResult > 0)
        {
            nSsmGetSs7Msu = nResult;
            wsprintf(szDbgApi0, "return=%d", nResult);
            strcat(szDbgApi, szDbgApi0);

            if (nResult > 0)
            {
                wsprintf(szDbgApi0, ": data=");
                strcat(szDbgApi, szDbgApi0);
                int n = (nResult > 50) ? 50 : nResult;
                int k;
                PUCHAR pucMsu = pucMsuBuf;

                for (k = 0; k < n; k++)
                {
                    wsprintf(szDbgApi0, "%02x ", pucMsu[k]);
                    strcat(szDbgApi, szDbgApi0);
                }

                if (nResult > 50) strcat(szDbgApi, "......");

                //OutputDebugString(szDbgApi); //masked by xxh for write api to log, 2006.12.14
                OutputDbgviewMsg(szDbgApi);  //added by xxh for write api to log, 2006.12.14
            }
        }
        else if (nSsmGetSs7Msu != nResult)
        {
            nSsmGetSs7Msu = nResult;
            APIDEBUG_RETURN_INT(nResult);
        }
    }

    return nResult;
}



int WINAPI ShgGetMtp3State()
{
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> ShgGetMtp3State( ): ");
    }

    int nResult = DpcList[0].bMtp3OK ? 1 : 0;

    static int nSsmGetMtp3State = -100;

	if(Cfg.bApiDbg ) //&& nSsmGetMtp3State!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        nSsmGetMtp3State = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

    return nResult;
}

int WINAPI ShgGetMtp3StateEx(int nDpcNo)
{
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> ShgGetMtp3StateEx(%d): ", nDpcNo);
    }

    if (!ValidateSs7Api()) return -1;

    if (!ValidateDpcNo(nDpcNo)) return -1;

    int nResult = DpcList[nDpcNo].bMtp3OK ? 1 : 0;

    if (Cfg.bApiDbg)// && DpcList[nDpcNo].nSsmGetMtp3StateEx != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        DpcList[nDpcNo].nSsmGetMtp3StateEx = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

    return nResult;
}


int WINAPI ShgGetMtp2Status(int nLinkNum)
{
    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg)
    {
        *DbgApiCh = -1; //added by xxh for write api to log, 2006.12.19
        wsprintf(szDbgApi, "<API> ShgGetMtp2Status(%d): ", nLinkNum);
    }

    if (!ValidateSs7Api()) return -1;

    if (nLinkNum >= nMaxSs7LinkStatus)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Invalid Parameter,Max Number of SS7_Link = %d!", nMaxSs7LinkStatus);
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }

    int nResult = nSs7LinkStatus[nLinkNum];

	if(Cfg.bApiDbg ) //&& nSsmGetSs7LinkStatus[nLinkNum]!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        nSsmGetSs7LinkStatus[nLinkNum] = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

    return nResult;

}

//+++START+++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
WORD WINAPI ShgGetReleaseReason(int ch)
{
    PCH_INFO pCh;

    if (!SsmApiIsOpen())
        return 0;

    if (!ValidateAppCh(ch))
        return 0;

    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PCALL_OP p = pCh->pCallOp;

    if (pCh->nHwChType == ISUP_CH)
    {
        return p->wReleaseReason;
    }

    return 0;
}

int WINAPI ShgGetIsupUPPara(int nBCh, WORD wEventType, LPWORD pwLength, PUCHAR pucContent)
{
    if (!ValidateAppCh(nBCh))
        return -1;

    PCH_INFO pCh = &Board[pAppCh[nBCh].nBId].pCh[pAppCh[nBCh].nBCh];

    return GetIsupUPPara(pCh, wEventType, pwLength, pucContent);
}

//+++ END +++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
#endif //TcNo7_EXPORTS

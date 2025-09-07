//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：Ss1func.h
//摘    要：1号信令函数声明
//

#ifdef _SS1_CPP
#define SS1_CPP
#else
#define SS1_CPP extern
#endif

SS1_CPP BOOL SS1ReadConfig(LPSTR lpFile);
SS1_CPP void SS1BasicProcInit(int nBId);
//SS1_CPP void SS1InitCallProc(PCH_INFO pCh); //masked by wangjiang for cPCI 2003.4.23
SS1_CPP void SS1InitCallProc(PCH_INFO pCh, BOOL bFisrtTime); //add by wangjiang for cPCI 2003.4.23

//++START++ Added by yxh for Ss1RcvCtrl, 2003.07.10
SS1_CPP BOOL InitSs1(LPSTR lpstrCfgFile);
SS1_CPP BOOL CloseSs1(void);
SS1_CPP WORD CheckPrefix(PCH_INFO pCh);
//++END++   Added by yxh for Ss1RcvCtrl, 2003.07.10

SS1_CPP void SS1_SendMFCHandler(PCH_INFO pCh, int nEvent);
SS1_CPP void SS1_OnSysCmd(PCH_INFO pCh, UCHAR ucCmd, PUCHAR pucData);
SS1_CPP BOOL SS1CallProc(PCH_INFO pCh, int nEvent);
SS1_CPP BOOL SS1SetKB(PCH_INFO pCh, BYTE btSigKB);
//SS1_CPP BOOL BlockSs1Ch();       // appended by cxg for event-driving mode, 2002.04.29 //masked by wangjiang for cPCI 2003.4.23
SS1_CPP BOOL BlockSs1Ch(int nBId);     //add by wangjiang for cPCI 2003.4.23

SS1_CPP BOOL Ss1Flash(PCH_INFO pCh, int nTime); //added by lgr for sc-533 support lineside flash
SS1_CPP BOOL Ss1Pickup(PCH_INFO pCh);
SS1_CPP BOOL SS1Hangup(PCH_INFO pCh);
SS1_CPP int SS1AutoDial(PCH_INFO pCh, LPCSTR szPhoNum);
SS1_CPP BOOL Ss1QueryOpAutoDial(PCH_INFO pCh);
SS1_CPP BOOL SS1AppendPhoNum(PCH_INFO pCh, LPCSTR szPhoNum);
SS1_CPP BOOL SS1TxDtmf(PCH_INFO pCh, LPCSTR pszDtmf, int nLen);
SS1_CPP int SS1SetTxCallerId(PCH_INFO pCh, LPCSTR pszTxCallerId);
SS1_CPP int SS1GetTxCallerId(PCH_INFO pCh, LPSTR pszTxCallerId);
SS1_CPP int SS1SearchIdleCallOutCh(WORD wPcm);
SS1_CPP int SS1SearchIdleCallOutChInRange(int nchFrom,int nchTo);
SS1_CPP int SS1SetAutoCallDirection(PCH_INFO pCh, BOOL bEnAutoCall, int nDirection);
SS1_CPP int SS1GetAutoCallDirection(PCH_INFO pCh, int* pnDirection);
SS1_CPP BOOL QueryOpSS1(PCH_INFO pCh, BOOL bShowErrMsg);
SS1_CPP BOOL QueryOpSS1BasicFunc(PCH_INFO pCh);
SS1_CPP void SendCAS(PCH_INFO pCh, BYTE btCas);
SS1_CPP BYTE GetCAS(PCH_INFO pCh);
SS1_CPP BOOL SetRxR2Mode(PCH_INFO pCh, int nMode, BOOL bEnable);
SS1_CPP BYTE GetR2(PCH_INFO pCh);
SS1_CPP BOOL SendR2(PCH_INFO pCh, int nMode, BYTE btR2, DWORD dwKeepTime);
SS1_CPP void StopSendR2(PCH_INFO pCh);
SS1_CPP void StartSendFwdMfc(PCH_INFO pCh, BYTE btMfc, BOOL bIsSendingKD);
SS1_CPP void StopSendFwdMfc(PCH_INFO pCh);
SS1_CPP BYTE ChkSendFwdMfc(PCH_INFO pCh);

SS1_CPP void SS1OnStartBoard(int nBId);  //add by wangjiang for cPCI 2003.4.23
SS1_CPP int SS1SetMaxWaitAutoDialAnswerTime(PCH_INFO pCh, int nSeconds);// +++start+++ added by yy for SC-5215, 2010.08.24


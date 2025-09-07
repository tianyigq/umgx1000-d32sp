//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：Ss1func.h
//摘    要：1号信令函数声明
//

#ifndef EM_H
#define EM_H
#ifdef _EM_CPP
#define EM_CPP
#else
#define EM_CPP extern
#endif

EM_CPP BOOL EMPickup(PCH_INFO pCh);
EM_CPP BOOL EMHangup(PCH_INFO pCh);
EM_CPP int  EMAutoDial(PCH_INFO pCh, LPCSTR szPhoNum);
EM_CPP void CB_OnSysCmd(PCH_INFO pCh, UCHAR ucCmd, PUCHAR pucData);
EM_CPP BOOL EMCallProc(PCH_INFO pCh, int nEvent);
EM_CPP void EMSendCAS(PCH_INFO pCh, BYTE btCas);
EM_CPP void EMInitCallProc(PCH_INFO pCh, BOOL bFirstTime);
EM_CPP BOOL EMTxDtmf(PCH_INFO pCh, LPSTR pszDtmf, int nLen);
EM_CPP void CbCh_OnSysCmd(PCH_INFO pCh, UCHAR ucCmd, WORD wCbChStatus);
#endif

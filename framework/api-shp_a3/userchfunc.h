//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：UserChFunc.h
//摘    要：坐席模块函数声明
//

//*******************************************************************************
// 修改记录：
// 1.   标记：wangjiang for cPCI 2003.4.23
//  增加对SHD-30/60/120A-CT/CPCI SHT-16B-CT/CPCI卡以及热插拔的支持。
//*******************************************************************************


#ifdef _USERCH_CPP
#define USERCH_CPP
#else
#define USERCH_CPP extern
#endif


//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@ HARDWARE OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
USERCH_CPP BOOL GetHwOpInterProcAddr(int totboard, LPSTR errmsg);
USERCH_CPP BOOL HwGetHookFlag(int nBId, int nBCh);
USERCH_CPP void HwStartRing(int nBId, int nBCh);
USERCH_CPP void HwStopRing(int nBId, int nBCh);

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@ ROUTINE OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
USERCH_CPP BOOL ReadUserChCfgInfo(LPSTR lpFile);
USERCH_CPP void InitInterOp(int nBId);
USERCH_CPP void InterChHandler(PCH_INFO pCh, int nEvent);
USERCH_CPP BOOL SetLocalFlashTime(int nFlashTime);
USERCH_CPP BOOL ChkInterOp(PCH_INFO pCh);
USERCH_CPP BOOL ChkInterRingOp(PCH_INFO pCh);
USERCH_CPP void SetASDT(PCH_INFO pCh, BOOL bEnAutoSendDialTone);
USERCH_CPP BOOL GetASDT(PCH_INFO pCh);
USERCH_CPP BOOL InterStartRing(PCH_INFO pCh);
BOOL InterStartRingEx(PCH_INFO pCh, LPSTR pBuf, DWORD dwMaxBit, DWORD dw1stRingOffDelay);//appended by xxb, for 坐席振铃时发送FSK主叫,2003.6.26
USERCH_CPP void InterStopRing(PCH_INFO pCh);
USERCH_CPP BOOL GetHookState(PCH_INFO pCh);

//USERCH_CPP void UserChCallProcInit(PCH_INFO pCh); //masked by wangjiang for cPCI 2003.4.23
USERCH_CPP void UserChCallProcInit(PCH_INFO pCh, BOOL bFirstTime); //add by wangjiang for cPCI 2003.4.23

USERCH_CPP void UserChChCallProc(PCH_INFO pCh, int nEvent);

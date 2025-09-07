//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：Recch.cpp
//摘    要：录音通道相关函数声明
//

//*******************************************************************************
// 修改记录：
// 1.   标记：by wangjiang for cPCI 2003.4.23
//  增加对SHD-30/60/120A-CT/CPCI SHT-16B-CT/CPCI卡以及热插拔的支持。
//*******************************************************************************

#ifdef _RECCH_CPP
#define RECCH_CPP
#else
#define RECCH_CPP extern
#endif


RECCH_CPP BOOL GetHwOpADCProcAddr(int totboard, LPSTR errmsg);
RECCH_CPP int HwGetIsHangupDtrmVoltage(int nBId, int nBCh);
RECCH_CPP BOOL HwGetIgnoreLineVoltageFlag(int nBId, int nBCh);
RECCH_CPP void HwSetMicGain(int nBId, int nBCh, int nGain);
RECCH_CPP int  HwGetMicGain(int nBId, int nBCh);
RECCH_CPP BOOL HwGetIsAnalogToRec(int nBId, int nBCh);


RECCH_CPP BOOL ReadRecChCfgInfo(LPSTR lpFile);
RECCH_CPP void InitRecMdlOp(int nBId);
RECCH_CPP void RecMdlProc(PCH_INFO pCh, int nEvent);

//RECCH_CPP void RecChCallProcInit(PCH_INFO pCh); //masked by wangjiang for cPCI 2003.4.23
RECCH_CPP void RecChCallProcInit(PCH_INFO pCh, BOOL bFirstTime); //add by wangjiang for cPCI 2003.4.23

RECCH_CPP void RecChCallProc(PCH_INFO pCh);
RECCH_CPP BOOL QueryOpADC(PCH_INFO pCh, BOOL bShowErrMsg);
RECCH_CPP WORD GetIsHangupDtrmVoltage(PCH_INFO pCh);
RECCH_CPP void SetIsHangupDtrmVoltage(PCH_INFO pCh, WORD wDtrmValtage);
RECCH_CPP BOOL QueryOpMicGain(PCH_INFO pCh, BOOL bShowErrMsg);
RECCH_CPP BOOL SetMicGain(PCH_INFO pCh, int nGain);
RECCH_CPP int GetMicGain(PCH_INFO pCh);
RECCH_CPP void StartPreRecordToMem(PCH_INFO pCh);
RECCH_CPP int SetPrerecord(PCH_INFO pCh, BOOL bEnable, int nMode, WORD wInsertTime, int nFormat);
RECCH_CPP BOOL WritePrerecordBufToFile(PCH_INFO pCh, BOOL bFromBufA);
RECCH_CPP BOOL StartPreRecToFile(PCH_INFO pCh);

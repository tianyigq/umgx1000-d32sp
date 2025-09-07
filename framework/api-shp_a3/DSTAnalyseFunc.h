//
//Copyright @2006, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：DSTAnalyseFunc.h
//摘    要：数字电话录音卡使用SHRDecode.dll进行D信道信令分析模块接口声明，提供的模块初始化、关闭、信令接收、各种信息获取等接口由“数字电话录音卡D信道信令分发模块（定义在DSTRouter.cpp）”函数所调用。
//

#ifdef _DSTANALYSE_CPP
#define DSTANALYSE_CPP
#else
#define DSTANALYSE_CPP extern
#endif

DSTANALYSE_CPP BOOL DSTAnalyseInit(int nBId);
DSTANALYSE_CPP void DSTAnalyseClose();
//DSTANALYSE_CPP void DSTAnalyseDecode(PBOARD_INFO pB, PFIFOMSGITEM pItem);	//masked by wangfeng for os-545, 2011.12.07
DSTANALYSE_CPP void DSTAnalyseDecode(PBOARD_INFO pB, PFIFOMSGITEM pItem, BOOL bCasLogDebug);	//added by wangfeng for os-545, 2011.12.07
DSTANALYSE_CPP void DSTAnalyseReturnDSTEvent(PVOID pvA3ChInfo, PDST_EVENT pDSTEvent);

DSTANALYSE_CPP int DSTAnalyseGetLCDStr(PCH_INFO pCh, LPSTR pszLCDStr);
DSTANALYSE_CPP char* DSTAnalyseGetLCDStrA(PCH_INFO pCh);
DSTANALYSE_CPP int DSTAnalyseGetDKeyStr(PCH_INFO pCh, LPSTR pszDKeyStr);
DSTANALYSE_CPP void DSTAnalyseClearDKeyStr(PCH_INFO pCh);
DSTANALYSE_CPP void DSTAnalyseClearLCDStr(PCH_INFO pCh);

DSTANALYSE_CPP void DSTAnalyse_TakeCountOf8ms(PCH_INFO pCh); //added by yjl for DST, 2007.01.22
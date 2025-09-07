//
//Copyright @2006, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：DSTRouter.h
//摘    要：数字电话录音卡D信道信令分发模块接口声明，提供的模块初始化、关闭、信令接收、各种信息获取等接口由“SHP_A3”的初始化、关闭、中断等函数所调用。
//

#ifdef _DSTROUTER_CPP
#define DSTROUTER_CPP
#else
#define DSTROUTER_CPP extern
#endif

typedef BOOL (WINAPI* LPFDSTDecode_B_PDSTCIWLPFN)(PDST_CHINIT, WORD, LPFNDSTRETURNDSTEVNET);
typedef void (WINAPI* LPFDSTDecode_V)();
//typedef BOOL (WINAPI* LPFDSTDecode_B_WUCWPUC)(WORD, UCHAR, WORD, PUCHAR);	//masked by wangfeng for sc-5880 and new lcd output methord, 2011.03.07
typedef BOOL (WINAPI* LPFDSTDecode_B_WUCWPUCDW)(WORD, UCHAR, WORD, PUCHAR, DWORD);	//added by wangfeng for sc-5880 and new lcd output methord, 2011.03.07
typedef void (WINAPI* LPFDSTDecode_V_LPSTR)(LPSTR);
typedef void (WINAPI* LPFDSTDecode_V_WDW)(WORD, DWORD);	//added by wangfeng for sc-5880 and new lcd output methord, 2011.03.07

DSTROUTER_CPP BOOL DSTRouterInit();
DSTROUTER_CPP void DSTRouterClose();
DSTROUTER_CPP void DSTRouterCallProcInit(PCH_INFO pCh, BOOL bFisrtTime);
//DSTROUTER_CPP void DSTRouterOnSysCmd(PBOARD_INFO pB, PFIFOMSGITEM pItem);	//masked by wangfeng for os-545, 2011.12.07
DSTROUTER_CPP void DSTRouterOnSysCmd(PBOARD_INFO pB, PFIFOMSGITEM pItem, BOOL bCasLogDebug);	//added by wangfeng for os-545, 2011.12.07
//DSTROUTER_CPP void DSTRouterReturnDSTEvent(PVOID pvA3ChInfo, PDST_EVENT pDSTEvent);	//masked by wangfeng for os-414, 2011.09.01
DSTROUTER_CPP void DSTRouterReturnDSTEvent(PVOID pvA3ChInfo, PDST_EVENT pDSTEvent, BOOL* pbVoxChSelectAutoSet, PWORD pwVoxChSelect);	//added by wangfeng for os-414, 2011.09.01

//DSTROUTER_CPP BOOL DSTRouterSendRawData2A3(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);	//masked by wangfeng for os-545, 2011.12.07
DSTROUTER_CPP BOOL DSTRouterSendRawData2A3(DWORD dwNum, PCHAR pszTime, PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData);	//added by wangfeng for os-545, 2011.12.07
DSTROUTER_CPP int DSTRouterGetLCDStr(PCH_INFO pCh, LPSTR pszLCDStr);
DSTROUTER_CPP char* DSTRouterGetLCDStrA(PCH_INFO pCh);
DSTROUTER_CPP int DSTRouterGetDKeyStr(PCH_INFO pCh, LPSTR pszDKeyStr);
DSTROUTER_CPP void DSTRouterClearDKeyStr(PCH_INFO pCh);
DSTROUTER_CPP void DSTStopRing(PCH_INFO pCh);

DSTROUTER_CPP DWORD NortelMerdianTotalTime;//added by yjl for Nortel Meridian1 DST, 2006.10.20
DSTROUTER_CPP LPFDSTDecode_V_WDW DSTDecodeDLLDSTOutputLCD;	//added by wangfeng for sc-5880 and new lcd output methord, 2011.03.07
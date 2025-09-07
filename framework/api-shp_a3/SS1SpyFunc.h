//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：SS1SpyFunc.h
//摘    要：1号信令监控函数声明
//

#ifdef _SS1SPY_CPP
#define SS1SPY_CPP
#else
#define SS1SPY_CPP extern
#endif

enum
{
	RBSTYPE_NOT,
	RBSTYPE_EM,
	RBSTYPE_EMWINK,
	RBSTYPE_EM2,
};

SS1SPY_CPP void  Spy_SS1BasicProcInit(int nBId);
SS1SPY_CPP void  Spy_SS1InitCallProc(PCH_INFO pCh);
SS1SPY_CPP BOOL  Spy_SS1Init(void);
SS1SPY_CPP void  Spy_SS1Close(void);
SS1SPY_CPP void  Spy_SS1OnRcvMsg(WORD wEvent, PCH_INFO pCh, PUCHAR pucData, int nLen);
SS1SPY_CPP BOOL  Spy_SS1OnEvent(WORD wEvent, PCH_INFO pCh, PCH_INFO pPartnerCh);
SS1SPY_CPP BOOL  Spy_SS1OnRcvR2(PCH_INFO pCh, PUCHAR pucData, int nLen);
SS1SPY_CPP UCHAR Spy_SS1PhoNumAnalyze(PCH_INFO pFirstCh, PCH_INFO pSecondCh, char* pcCallingPhoNum, int* pnCallingNumLen, char* pcCalledPhoNum, int* pnCalledNumLen);

SS1SPY_CPP void  Spy_SS1OnEvent_EMWINK(WORD wEvent, PCH_INFO pCh, PCH_INFO pPartnerCh);	//added by fw for SC-4588, 支持E&M Wink Signalling, 2010.6.7
SS1SPY_CPP void  Spy_SS1OnEvent_EM(WORD wEvent, PCH_INFO pCh, PCH_INFO pPartnerCh);		//added by fw for SC-4588, 支持E&M Signalling, 2010.6.7
SS1SPY_CPP void  Spy_SS1OnEvent_EM2(WORD wEvent, PCH_INFO pCh, PCH_INFO pPartnerCh);	//added by fw for SC-4588, 支持E&M Wink Signalling, 2010.6.7

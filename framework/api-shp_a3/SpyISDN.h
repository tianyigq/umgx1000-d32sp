#ifdef _SPYISDN_CPP
#define SPYISDN_CPP
#else
#define SPYISDN_CPP extern
#endif

//function Declaration begin

SPYISDN_CPP void SpyIsdnInitLinker(BYTE nLinkerNo);
SPYISDN_CPP void SpyIsdnCloseLinker(BYTE nLinkerNo);
SPYISDN_CPP void SpyIsdnCloseAllLinker(void);
SPYISDN_CPP void SpyIsdnStatusUpdate(int LocalPcmNo, BYTE ucMsg_Direct, PLINKER pOutLinker);
SPYISDN_CPP BYTE SpyIsdnAnalyseMsg(BYTE ucMsg_Direct, PUCHAR pucMsg_Data, WORD wMsg_Len, PLINKER pOutLinker);

SPYISDN_CPP int SpyIsdnGetCallerId(int nCic, char *pucCId);
SPYISDN_CPP int SpyIsdnGetCalleeId(int nCic, char *pucCId);
SPYISDN_CPP int SpyIsdnGetCallerType(int nCic);
SPYISDN_CPP int SpyIsdnGetCalleeType(int nCic);
SPYISDN_CPP int SpyIsdnGetCallInCh(int nCic);
SPYISDN_CPP int SpyIsdnGetCallOutCh(int nCic);
SPYISDN_CPP int SpyIsdnGetState(int nCic);


SPYISDN_CPP int SpyIsdnGetConId(int nCic,char *pucCId);

//function Declaration end

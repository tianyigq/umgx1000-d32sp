#ifdef _SPYDL_ISDN_CPP
#define SPYDL_ISDN_CPP
#else
#define SPYDL_ISDN_CPP extern
#endif

//function Declaration begin

SPYDL_ISDN_CPP void SpyIsdnInitDataLinker(BYTE nDataLinkerNum);
SPYDL_ISDN_CPP void SpyIsdnCloseDataLinker(BYTE nDataLinkerNo);
SPYDL_ISDN_CPP void SpyIsdnCloseAllDataLinker(void);
SPYDL_ISDN_CPP void SpyIsdnLapdHandler(WORD wEvent, UCHAR SpyPcm);
SPYDL_ISDN_CPP BOOL SpyIsdnInitLapdHandler(UCHAR ucId, PUCHAR pucTBuf, PUCHAR pucRBuf, PUCHAR pucOutBuf);
//SPYDL_ISDN_CPP void SpyIsdnCloseLapdHandler(UCHAR ucId);


//function Declaration end


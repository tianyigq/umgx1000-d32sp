
#ifdef _GSM_CPP
#define GSM_CPP
#else
#define GSM_CPP extern
#endif

GSM_CPP BOOL LoadGsmDll(LPSTR errmsg);
GSM_CPP BOOL FreeGsmDll(LPSTR errmsg);

GSM_CPP int (WINAPI *pfnDeCompressBlock)(int ch, HPSTR SourceBuf, HPSTR DestBuf, DWORD length, int type, BOOL bFirstDec, BOOL bLastDec);//modify by cy 2011-1-20 for sc-5812
GSM_CPP int (WINAPI *pfnCompressBlock)(int ch, HPSTR SourceBuf, HPSTR DestBuf, HPSTR SaveBuf, DWORD *remain_bytes, DWORD length, int type, BOOL bFirstCo, BOOL bLastCo);//modify by cy 2011-1-20 for sc-5812

GSM_CPP int (WINAPI *pfnStreamCvtInit)(int);
GSM_CPP int (WINAPI *pfnSetMP3CodecSpd)(int);//add by cy for sc-5749 2010.12.23
GSM_CPP BOOL (WINAPI *pfnWorkEnd)(void);
//GSM_CPP void DebugMsg(LPTSTR lpszMessage, ...);//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

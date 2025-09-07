#ifdef _FSK_CPP
#define FSK_CPP
#else
#define FSK_CPP extern
#endif

FSK_CPP BOOL ReadFskConfig(LPCTSTR lpFile);
FSK_CPP void SetFskPara(int nFreqBit0, int nFreqBit1, int nBaudrate, int nMdlAmp);
FSK_CPP BOOL ModulateFskToBuf(PCH_INFO pCh, BOOL bToBufA);
FSK_CPP BOOL StartSendFSK(PCH_INFO pCh, LPSTR pBuf, DWORD dwMaxBit);
FSK_CPP int CheckSendFsk(PCH_INFO pCh);
FSK_CPP BOOL StopSendFsk(PCH_INFO pCh);// modified by yy for 改变函数类型为BOOL SC-2612, 2009.04.22

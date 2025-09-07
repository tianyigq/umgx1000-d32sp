#ifdef OS_MSWIN
#include <windows.h>
//#include "wave.h"
#endif

#ifdef _INDEX_CPP
#define INDEX_CPP
#else
#define INDEX_CPP extern
#endif


INDEX_CPP BOOL LoadIndexIniFile(LPCSTR lpstrIndexIniFile);
INDEX_CPP BOOL CheckIndexIniFile(LPCSTR lpstrSrc, LPCSTR lpcstrDefault, LPSTR lpstrActual);
INDEX_CPP BOOL UnloadIndex();
INDEX_CPP void FreeIdxDataMem(WORD wSegNo);
INDEX_CPP WORD GetTotalIdxSegNo();

INDEX_CPP BOOL IsIndexUsable();
INDEX_CPP BOOL IsSegNoUsable(WORD wSegNo);
INDEX_CPP BOOL ValidateSegNo(WORD wSegNo);
INDEX_CPP WORD ValidateAlias(LPSTR pszAlias);
INDEX_CPP WORD IsIdxSegInUse(WORD wSegNo);
//+++start+++ modified by cxq for 通道支持内存索引放音的语音加载, 2006.09.15
//INDEX_CPP void LockIndexSegNo(WORD wSegNo);
//INDEX_CPP void UnLockIndexSegNo(WORD wSegNo);
INDEX_CPP void LockIndexSegNo(int ch, WORD wSegNo);
INDEX_CPP void UnLockIndexSegNo(int ch, WORD wSegNo);

//INDEX_CPP LPBYTE GetSegDataDot(WORD wSegNo);
//INDEX_CPP int GetSegDataCodec(WORD wSegNo);
//INDEX_CPP DWORD GetSegDataSize(WORD wSegNo);
//INDEX_CPP WORD IdxStrToArray(LPSTR pszIdxStr, PWORD pwIdxList, WORD wMaxList );
INDEX_CPP LPBYTE GetSegDataDot(int ch, WORD wSegNo, int i);
INDEX_CPP int GetSegDataCodec(int ch, WORD wSegNo, int i);
INDEX_CPP DWORD GetSegDataSize(int ch, WORD wSegNo, int i);
INDEX_CPP WORD IdxStrToArray(int ch, LPCSTR pszIdxStr, PWORD pwIdxList, WORD wMaxList);
//+++ end +++ modified by cxq for 通道支持内存索引放音的语音加载, 2006.09.15

INDEX_CPP BOOL SetMaxIdxSeg(WORD wMaxIdxSeg);
INDEX_CPP BOOL LoadIndexData(WORD wSegNo, LPCSTR szAlias, int nCodec, LPCSTR szFileName, DWORD dwStartPos, DWORD dwLen);
INDEX_CPP BOOL FreeIndexData(WORD wSegNo);

//+++start+++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.08
INDEX_CPP BOOL ValidateSegNo(int ch, WORD wSegNo);
INDEX_CPP WORD ValidateAlias(int ch, LPSTR pszAlias);

INDEX_CPP void FreeChIdxDataMem(int ch, WORD wSegNo);

INDEX_CPP BOOL LoadChIndexData(int ch, WORD wSegNo, LPCSTR szAlias, int nCodec, LPCSTR szFileName, DWORD dwStartPos, DWORD dwLen);
INDEX_CPP BOOL FreeChIndexData(int ch, WORD wSegNo);
//+++ end +++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.08

//for compatibility with DJ_xxx functions
INDEX_CPP void ClearPlayMemList(void);
INDEX_CPP BOOL AddToPlayMemList(LPBYTE pBuf, DWORD dwDataLen, int nFormat);
INDEX_CPP BOOL ChkPlayMemListMember(WORD wPos);
INDEX_CPP BOOL GetPlayMemListInfo(WORD wPos, LPBYTE* pBuf, PDWORD dwDataLen, int* nFormat);

INDEX_CPP void FreePlayMemListBuf(void);//Added by xxb for 列表放音中最大列表数不可调,2003.3.7
INDEX_CPP BOOL AllocPlayMemListBuf(void);//Added by xxb for 列表放音中最大列表数不可调,2003.3.7
void HwAddMemToList(unsigned char *buf, unsigned int len, int format, int index);
void HwFreeIndexData(int index);

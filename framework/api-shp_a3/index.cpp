//修改记录
//1、 标记by xxh for 支持vox格式
//  板卡支持vox放音,文件放音和内存索引放音
#include "platform/compat.h"

#if defined(OS_MSWIN)
#include <windows.h>
#endif


#define _INDEX_CPP

#include "index.h"
#include "shssm.h"

//+++start+++ masked by cxq for 通道支持内存索引放音的语音加载, 2006.09.19
/*
#define MAX_ALIAS_LEN 21
#define MAX_PLAYMEMLIST_LEN 256

typedef struct tagSEG_INFO{
 char szCfgFileName[MAX_PATH];
 long lCfgStartPos;
 long lCfgLen;
 BOOL bHasAlias;
 char szAlias[MAX_ALIAS_LEN];
 int  nCodec;  //0=A_LAW,1=U_LAW,2=ADPCM
 LPBYTE lpucDot;
 DWORD dwLoadLen;
 UCHAR wInUse;
}SEG_INFO, *PSEG_INFO;

typedef struct tagINDEX{
 WORD  wMaxSeg;
 char  fnIni[MAX_PATH];
 PSEG_INFO pSegInfo;
}INDEX, *PINDEX;

//This struct is for compatibility with DJ_xxx functions
typedef struct tagPLAY_MEM_INFO{
 int   nCodec;
 LPBYTE  pBuf;
 DWORD  dwDataLen;
}PLAY_MEM_INFO, *PPLAY_MEM_INFO;

typedef struct tagPLAY_MEM_LIST_INFO{
 WORD   wPlayMemListLen;
 //Masked by xxb for 列表放音中最大列表数不可调,2003.3.7
 //PLAY_MEM_INFO pPlayMemInfo[MAX_PLAYMEMLIST_LEN];
 PPLAY_MEM_INFO pPlayMemInfo; //Added by xxb for 列表放音中最大列表数不可调,2003.3.7
}PLAY_MEM_LIST_INFO, *PPLAY_MEM_LIST_INFO;*/
//+++ end +++ masked by cxq for 通道支持内存索引放音的语音加载, 2006.09.19

INDEX    Idx;
PLAY_MEM_LIST_INFO PlayMemListInfo; //for compatibility with DJ_xxx functions

extern char szSsmErrMsg[300];
extern int IsWavFile(LPCSTR filename, int *codec, LPDWORD dwHeadLen, LPDWORD pdwDataLen);
extern BOOL IsValidCodec(int codec, PREC_OP pOpRec); //modified by yxh for 2B+D rec, 2004.12.20
extern BOOL IsValidDeCodec(int codec);
extern BOOL IsValidDeCodecA(int codec, PPLAY_OP pOpPlay);  //added by mengjin for VOX Play,2005.8.9
extern BOOL IsValidDataSize(LONG datasize, int codec);
extern BOOL ChkStartOffset(int nCodec, DWORD dwStartOffset);
extern DWORD AdjustDataLen(int nCodec, DWORD dwDataLen);

//+++BEGIN+++ Added by xxb for 列表放音中最大列表数不可调,2003.3.7
BOOL AllocPlayMemListBuf(void)
{
    PlayMemListInfo.wPlayMemListLen = 0;
    PlayMemListInfo.pPlayMemInfo = NULL;

    if (Cfg.wMaxPlayMemList)
    {
        PlayMemListInfo.pPlayMemInfo = (PPLAY_MEM_INFO)GlobalAlloc(GMEM_FIXED | GMEM_ZEROINIT,
                                       sizeof(PLAY_MEM_INFO) * Cfg.wMaxPlayMemList);

        if (!PlayMemListInfo.pPlayMemInfo)
        {
            wErrorCode = C_ERROR_MEMORY_FAILURE;
            wsprintf(szSsmErrMsg, "Init error: Allocating memory failed!");
            return FALSE;
        }
    }

    return TRUE;
}

void FreePlayMemListBuf(void)
{
    PlayMemListInfo.wPlayMemListLen = 0;

    if (PlayMemListInfo.pPlayMemInfo)
    {
        GlobalFree(PlayMemListInfo.pPlayMemInfo);
        PlayMemListInfo.pPlayMemInfo = NULL;
    }
}

//+++END+++ Added by xxb for 列表放音中最大列表数不可调,2003.3.7

//for compatibility with DJ_xxx functions
void ClearPlayMemList(void)
{
    PlayMemListInfo.wPlayMemListLen = 0;
}

//for compatibility with DJ_xxx functions
BOOL AddToPlayMemList(LPBYTE pBuf, DWORD dwDataLen, int nFormat)
{
    WORD k = PlayMemListInfo.wPlayMemListLen;

    //if(k >= MAX_PLAYMEMLIST_LEN)//Masked by xxb for 列表放音中最大列表数不可调,2003.3.7

    if (k >= Cfg.wMaxPlayMemList)//Added by xxb for 列表放音中最大列表数不可调,2003.3.7
    {
        wsprintf(szSsmErrMsg, "PlayMemList is full!");
        return FALSE;
    }

    //Modified by xbb,2002.10.24
    if (nFormat != -1
            && nFormat != A_LAW
            && nFormat != U_LAW
            && nFormat != ADPCM) //Appended by xxb,2002.10.16 ++++
    {
        wErrorCode = C_ERROR_INVALID_FORMAT;
        wsprintf(szSsmErrMsg, "Mem-list play unsupported CODEC-format: CodecFormat=%d!", nFormat);
        return FALSE;
    }//Appended by xxb,2002.10.16 ----

    PlayMemListInfo.pPlayMemInfo[k].pBuf = pBuf;

    PlayMemListInfo.pPlayMemInfo[k].dwDataLen = dwDataLen;

    PlayMemListInfo.pPlayMemInfo[k].nCodec = nFormat;

    PlayMemListInfo.wPlayMemListLen++;

    return TRUE;
}

//for compatibility with DJ_xxx functions
BOOL ChkPlayMemListMember(WORD wPos)
{
    if (wPos >= PlayMemListInfo.wPlayMemListLen)
    {
        wsprintf(szSsmErrMsg, "Invalid parameter: wPos=%u!", wPos);
        return FALSE;
    }

    return TRUE;
}

//for compatibility with DJ_xxx functions
BOOL GetPlayMemListInfo(WORD wPos, LPBYTE* pBuf, PDWORD dwDataLen, int* nFormat)
{
    *pBuf = PlayMemListInfo.pPlayMemInfo[wPos].pBuf;
    *dwDataLen = PlayMemListInfo.pPlayMemInfo[wPos].dwDataLen;
    *nFormat = PlayMemListInfo.pPlayMemInfo[wPos].nCodec;

    return TRUE;
}


//RETURN:
// FALSE: fata error occured.
// TRUE: success.
//NOTE:
// Operation for index is enabled only when following conditions are fit:
// (1) Idx.wMaxSeg > 0
// (2) idx.
BOOL LoadIndexIniFile(LPCSTR lpstrIndexIniFile)
{
    LPCTSTR lpSec;
    char alias[50], fn[MAX_PATH];
    int  codec;
    DWORD dwStartOffset, dwLen;
    DWORD dwResult; //Added by xxb,for MaxIndexSeg>65535 error,2003.3.12
	PCH_INFO pCh;
    int i, ch, tot;
	size_t size;
	u64 u64_size;
	//MEMORYSTATUSEX mem; masked by yy for SC-6197

    memset(&Idx, '\0', sizeof(INDEX));

    if (lpstrIndexIniFile == NULL) return TRUE; //no need to load index-config-file

    if (!CheckIndexIniFile(lpstrIndexIniFile, "ShIndex.ini", Idx.fnIni))
    {
        wsprintf(szSsmErrMsg, "Index config-file not found! file name=%s", Idx.fnIni);
        return FALSE;
    }

    //read maximum segment number in config-file

    lpSec = "System";

    dwResult = (DWORD) GetPrivateProfileInt(lpSec, "MaxIndexSeg", 0, Idx.fnIni);

    if (dwResult > 65535)
    {
        wsprintf(szSsmErrMsg, "Error loading index config-file: MaxIndexSeg=%u out of range!", dwResult);
        Idx.wMaxSeg = 0;
        return FALSE;
    }

    Idx.wMaxSeg = (WORD)dwResult;
	if (!Idx.wMaxSeg) return TRUE;

    //Allocating memory for segment-infogmation struct
    Idx.pSegInfo = (PSEG_INFO) GlobalAlloc(GMEM_FIXED | GMEM_ZEROINIT, sizeof(SEG_INFO) * Idx.wMaxSeg);

    if (Idx.pSegInfo == NULL)
    {
        wsprintf(szSsmErrMsg, "Allocating IndexSeg-memory failed! MaxSeg=%d,ErrorCode = %d", Idx.wMaxSeg, GetLastError());
        Idx.wMaxSeg = 0;
        return FALSE;
    }

    //+++start+++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.15
    
	u64_size = (u64)sizeof(SEG_INFO) * Idx.wMaxSeg * GetTotUsableBoardCh();//added by yy for SC-5760 data overflow, 2010.12.27

    Cfg.pSegInfoDot = (PSEG_INFO) GlobalAlloc(GMEM_FIXED | GMEM_ZEROINIT,(size_t)u64_size);

    if (Cfg.pSegInfoDot == NULL)
    {
        wsprintf(szSsmErrMsg, "Allocating IndexSeg-memory failed! MaxSeg=%d,ErrorCode = %d", Idx.wMaxSeg, GetLastError());
        UnloadIndex();
        return FALSE;
    }
	//+++start+++//added by yy for SC-5760 data overflow, 2010.12.27
	size = GlobalSize(Cfg.pSegInfoDot);

	//masked by yy for SC-6197
	/*
	mem.dwLength=sizeof(MEMORYSTATUSEX);

	if(!GlobalMemoryStatusEx(&mem))//获取系统内存信息
	{
        wsprintf(szSsmErrMsg, "GlobalMemoryStatusEx failed! ErrorCode = %d", GetLastError());
		UnloadIndex();
		return FALSE;
	}
	if (u64_size > size || size > mem.ullTotalPhys*2/3)//最大只能分配物理内存的三分之二，留有余地，防止应用没有空间可用
	{
        wsprintf(szSsmErrMsg, "Allocating IndexSeg-memory failed data overflow! MaxSeg=%d", Idx.wMaxSeg);
        UnloadIndex();
		return FALSE;
	}
	*/

	if (u64_size > size || size > (size_t)1024*1024*1024/2*3)//最大只能分配1.5G内存
	{
        wsprintf(szSsmErrMsg, "Allocating IndexSeg-memory failed! MaxSeg=%d,AllocSize=%d", Idx.wMaxSeg, size);
        UnloadIndex();
		return FALSE;
	}
	//+++end+++//added by yy for SC-5760 data overflow, 2010.12.27

    for (i = 0, tot = 0; i < Cfg.nTotalBoards; i++)
    {
        if (Board[i].nState != BS_USABLE) continue;

        for (ch = 0; ch < Board[i].nMaxBoardCh; ch++)
        {
            pCh = &Board[i].pCh[ch];
            pCh->Idx.pSegInfo = Cfg.pSegInfoDot + tot * Idx.wMaxSeg;
            tot++;
        }
    }

    //+++ end +++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.15

    char szSection[50];

    for (i = 0; i < Idx.wMaxSeg; i++)
    {
        //read contents of index-config-file into a temporary pointer
        wsprintf(szSection, "SegNo=%d", i);
        lpSec = szSection;
        GetPrivateProfileString(lpSec, "FileName", "", fn, MAX_PATH, Idx.fnIni);
        GetPrivateProfileString(lpSec, "Alias", "", alias, 50, Idx.fnIni);
        codec = GetPrivateProfileInt(lpSec, "CodecFormat", 6, Idx.fnIni);
        dwStartOffset = (DWORD)GetPrivateProfileInt(lpSec, "StartOffset", 0, Idx.fnIni);
        dwLen = (DWORD)GetPrivateProfileInt(lpSec, "Length", 0xffffffff, Idx.fnIni);

        if (strlen(fn) == 0) continue; //SegNo not defined

        if (!LoadIndexData(i, alias, codec, fn, dwStartOffset, dwLen))
        {
            UnloadIndex();
            return FALSE;
        }
    }

    return TRUE;
}


//FUNCTION:
// This function tries to find out the valid configuration file name with full path.
// If lpstrSrc is empty(or null), a default configruation file in windows directory is
// used. If lpstrSrc is with full path(that is, a ":" char is found), this function
// make no changes to lpstrSrc, otherwise lpstrSrc is appended to a string with
// current directory.
//INPUT:
// lpstrSrc: source configuration file to check
// lpcstrDefault: default configuration file name
// lpstrActual: the actual configuration file name with full path
//RETURN:
// 0: specified file not found
// 1: specified file is found, and the actual file name is in "lpstrActual"
BOOL CheckIndexIniFile(LPCSTR lpstrSrc, LPCSTR lpcstrDefault, LPSTR lpstrActual)
{
#ifdef OS_MSWIN
    //+++BEGIN+++ added by xxb,for 程序自动启动找不到配置文件,2004.09.17
    char CfgFileName[MAX_PATH];
    GetModuleFileName(NULL, CfgFileName, _MAX_PATH);
    char *p = &CfgFileName[strlen(CfgFileName)-1];

    while (*p != '\\') p--;

    if (p) *p = '\0';

    //+++END+++ added by xxb,for 程序自动启动找不到配置文件,2004.09.17

    if (lpstrSrc == NULL || lstrlen(lpstrSrc) == 0)
    {
        GetWindowsDirectory(lpstrActual, MAX_PATH);
        lstrcat(lpstrActual, "\\");
        lstrcat(lpstrActual, lpcstrDefault);
    }
    else
    {
        if (strchr(lpstrSrc, ':')) lstrcpy(lpstrActual, lpstrSrc);
        else
        {
            //masked by xxb,for 程序自动启动找不到配置文件,2004.09.17
            //GetCurrentDirectory(MAX_PATH,lpstrActual);
            lstrcpy(lpstrActual, CfgFileName);//added by xxb,for 程序自动启动找不到配置文件,2004.09.17
            lstrcat(lpstrActual, "\\");
            lstrcat(lpstrActual, lpstrSrc);
        }
    }

#elif defined(OS_UNIX)
    if (lstrlen(lpstrSrc) == 0)
    {
        sprintf(lpstrActual, "/etc/shcti/%s", lpcstrDefault);
    }
    else
    {
        sprintf(lpstrActual, "%s", lpstrSrc);
    }

#endif
    HANDLE hFile = CreateFile(lpstrActual, 0, 0, NULL, OPEN_EXISTING, 0, NULL);

    if (hFile == INVALID_HANDLE_VALUE) return FALSE;

    CloseHandle(hFile);

    return TRUE;
}


BOOL UnloadIndex()
{
    if (Idx.wMaxSeg == 0) return TRUE;

    for (int i = 0; i < Idx.wMaxSeg; i++) //free memory allocated for segment data
    {
        if (Idx.pSegInfo[i].lpucDot != NULL)
            Idx.pSegInfo[i].lpucDot = (LPBYTE) GlobalFree((HGLOBAL)Idx.pSegInfo[i].lpucDot);
    }

    if (Idx.pSegInfo != NULL) //free memory allocated for segment info
        Idx.pSegInfo = (PSEG_INFO) GlobalFree(Idx.pSegInfo);

    //+++start+++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.15
    if (Cfg.pSegInfoDot != NULL)
    {
        Cfg.pSegInfoDot = (PSEG_INFO) GlobalFree((HGLOBAL)Cfg.pSegInfoDot);
    }

    //+++ end +++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.15

    Idx.wMaxSeg = 0;

    return TRUE;
}





BOOL IsIndexUsable()
{
    if (Idx.wMaxSeg == 0)
    {
        wsprintf(szSsmErrMsg, "Index operation is unavailable!");
        return FALSE;
    }

    return TRUE;
}

BOOL IsSegNoUsable(WORD wSegNo)
{
    if (Idx.pSegInfo[wSegNo].dwLoadLen == 0L)
    {
        wsprintf(szSsmErrMsg, "Voice data for specified segment not loaded! SegNo=%d", wSegNo);
        return FALSE;
    }

    return TRUE;
}

WORD IsIdxSegInUse(WORD wSegNo)
{
    return Idx.pSegInfo[wSegNo].wInUse;
}

//+++start+++ modified by cxq for 通道支持内存索引放音的语音加载, 2006.09.13
/*void LockIndexSegNo(WORD wSegNo)
{
 Idx.pSegInfo[wSegNo].wInUse ++;
}

void UnLockIndexSegNo(WORD wSegNo)
{
 if(Idx.pSegInfo[wSegNo].wInUse != 0)
  Idx.pSegInfo[wSegNo].wInUse --;
}*/
void LockIndexSegNo(int ch, WORD wSegNo)
{
    PCH_INFO pCh = NULL;
    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (pCh->wIdxChable[wSegNo])
    {
        pCh->Idx.pSegInfo[wSegNo].wInUse ++;
    }
    else
    {
        Idx.pSegInfo[wSegNo].wInUse ++;
    }
}

void UnLockIndexSegNo(int ch, WORD wSegNo)
{
    PCH_INFO pCh = NULL;
    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (pCh->wIdxChable[wSegNo])
    {
        if (pCh->Idx.pSegInfo[wSegNo].wInUse != 0)
            pCh->Idx.pSegInfo[wSegNo].wInUse --;
    }
    else
    {
        if (Idx.pSegInfo[wSegNo].wInUse != 0)
            Idx.pSegInfo[wSegNo].wInUse --;
    }
}

//+++ end +++ modified by cxq for 通道支持内存索引放音的语音加载, 2006.09.13

//+++start+++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.13
//RETURN:
// FALSE: Invalid index-segment-number
// TRUE: wSegNo is a valid segment number.
BOOL ValidateSegNo(WORD wSegNo)
{
    if (wSegNo >= Idx.wMaxSeg)
    {
        wsprintf(szSsmErrMsg, "Invalid index-segment-number! SegNo=%d!", wSegNo);
        return FALSE;
    }

    return TRUE;
}

BOOL ValidateSegNo(int ch, WORD wSegNo)
{
    PCH_INFO pCh = NULL;
    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (wSegNo >= Idx.wMaxSeg)
    {
        wsprintf(szSsmErrMsg, "Invalid index-segment-number! SegNo=%d!", wSegNo);
        return FALSE;
    }

    if (pCh->Idx.pSegInfo[wSegNo].dwLoadLen > 0L)
    {
        pCh->bIdxChable = TRUE;
        return TRUE;
    }

    if (Idx.pSegInfo[wSegNo].dwLoadLen == 0L)
    {
        wsprintf(szSsmErrMsg, "Voice data for specified segment not loaded! SegNo=%d", wSegNo);
        return FALSE;
    }

    pCh->bIdxChable = FALSE;

    return TRUE;
}


//RETURN:
// 0XFFFF:  Invalid index alias
// other:  segment number associated with specified alias
WORD ValidateAlias(LPSTR pszAlias)
{
    for (WORD i = 0; i < Idx.wMaxSeg; i++)
    {
        if (Idx.pSegInfo[i].lpucDot == NULL) continue;

        if (!Idx.pSegInfo[i].bHasAlias) continue;

        if (strcmp(pszAlias, Idx.pSegInfo[i].szAlias) == 0) return i;
    }

    wsprintf(szSsmErrMsg, "Invalid index alias! alias=\"%s\"", pszAlias);

    return 0XFFFF;
}

//RETURN:
// 0XFFFF:  Invalid index alias
// other:  segment number associated with specified alias
WORD ValidateAlias(int ch, LPSTR pszAlias)
{
    WORD i;
    PCH_INFO pCh = NULL;
    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    for (i = 0; i < Idx.wMaxSeg; i++)
    {
        if (pCh->Idx.pSegInfo[i].lpucDot == NULL) continue;

        if (!pCh->Idx.pSegInfo[i].bHasAlias) continue;

        if (strcmp(pszAlias, pCh->Idx.pSegInfo[i].szAlias) == 0)
        {
            pCh->bIdxChable = TRUE;
            return i;
        }
    }

    for (i = 0; i < Idx.wMaxSeg; i++)
    {
        if (Idx.pSegInfo[i].lpucDot == NULL) continue;

        if (!Idx.pSegInfo[i].bHasAlias) continue;

        if (strcmp(pszAlias, Idx.pSegInfo[i].szAlias) == 0)
        {
            pCh->bIdxChable = FALSE;
            return i;
        }
    }

    wsprintf(szSsmErrMsg, "Invalid index alias! alias=\"%s\"", pszAlias);

    return 0XFFFF;
}

WORD IsChIdxSegInUse(PCH_INFO pCh, WORD wSegNo)
{
    return pCh->Idx.pSegInfo[wSegNo].wInUse;
}

//+++ end +++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.13


LPBYTE GetSegDataDot(int ch, WORD wSegNo, int i)
{
    //+++start+++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.15
    PCH_INFO pCh = NULL;
    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (pCh->wIdxChable[i])
    {
        return pCh->Idx.pSegInfo[wSegNo].lpucDot;
    }

    //+++ end +++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.15

    return Idx.pSegInfo[wSegNo].lpucDot;
}

int GetSegDataCodec(int ch, WORD wSegNo, int i)
{
    //+++start+++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.15
    PCH_INFO pCh = NULL;
    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (pCh->wIdxChable[i])
    {
        return pCh->Idx.pSegInfo[wSegNo].nCodec;
    }

    //+++ end +++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.15

    return Idx.pSegInfo[wSegNo].nCodec;
}

DWORD GetSegDataSize(int ch, WORD wSegNo, int i)
{
    //+++start+++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.15
    PCH_INFO pCh = NULL;
    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (pCh->wIdxChable[i])
    {
        return pCh->Idx.pSegInfo[wSegNo].dwLoadLen;
    }

    //+++ end +++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.15

    return Idx.pSegInfo[wSegNo].dwLoadLen;
}



BOOL SetMaxIdxSeg(WORD wMaxIdxSeg)
{
    //+++start+++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.15
    PCH_INFO pCh;
    int i, ch, tot;
	size_t size;
	u64 u64_size;
	//MEMORYSTATUSEX mem;
	
    //+++ end +++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.15


    if (wMaxIdxSeg == 0)
    {
        wsprintf(szSsmErrMsg, "Invalid parameter: MaxIdxSeg=%d!", wMaxIdxSeg);
        return FALSE;
    }

    for (i = 0; i < Idx.wMaxSeg; i++)
    {
        if (IsIdxSegInUse(i))
        {
            wsprintf(szSsmErrMsg, "Fata error: some segment is in use! SegNo=%d", i);
            return FALSE;
        }
    }

    UnloadIndex();

    Idx.pSegInfo = (PSEG_INFO) GlobalAlloc(GMEM_FIXED | GMEM_ZEROINIT, sizeof(SEG_INFO) * wMaxIdxSeg);

    if (Idx.pSegInfo == NULL)
    {
        wsprintf(szSsmErrMsg, "Allocating IndexSeg-memory failed! MaxSeg=%d,ErrorCode = %d", wMaxIdxSeg, GetLastError());
        return FALSE;
    }

    
	u64_size = (u64)sizeof(SEG_INFO) * wMaxIdxSeg * GetTotUsableBoardCh();//added by yy for SC-5760 data overflow, 2010.12.27

    Cfg.pSegInfoDot = (PSEG_INFO) GlobalAlloc(GMEM_FIXED | GMEM_ZEROINIT,(size_t)u64_size);

    if (Cfg.pSegInfoDot == NULL)
    {
        wsprintf(szSsmErrMsg, "Allocating IndexSeg-memory failed! MaxSeg=%d,ErrorCode = %d", wMaxIdxSeg, GetLastError());
		UnloadIndex();
        return FALSE;
    }
	//+++start+++//added by yy for SC-5760 data overflow, 2010.12.27
	size = GlobalSize(Cfg.pSegInfoDot);

	/*
	mem.dwLength=sizeof(MEMORYSTATUSEX);

	if(!GlobalMemoryStatusEx(&mem))//获取系统内存信息
	{
        wsprintf(szSsmErrMsg, "GlobalMemoryStatusEx failed! ErrorCode = %d", GetLastError());
 		UnloadIndex();
		return FALSE;
	}
	if (u64_size > size || size > mem.ullTotalPhys*2/3)//最大只能分配物理内存的三分之二，留有余地，防止应用没有空间可用
	{
        wsprintf(szSsmErrMsg, "Allocating IndexSeg-memory failed data overflow! MaxSeg=%d", wMaxIdxSeg);
        UnloadIndex();
		return FALSE;
	}
	*/
	if (u64_size > size || size > (size_t)1024*1024*1024/2*3)//最大只能分配1.5G内存
	{
        wsprintf(szSsmErrMsg, "Allocating IndexSeg-memory failed! MaxSeg=%d,AllocSize=%d", Idx.wMaxSeg, size);
        UnloadIndex();
		return FALSE;
	}

    for (i = 0, tot = 0; i < Cfg.nTotalBoards; i++)
    {
        if (Board[i].nState != BS_USABLE) continue;

        for (ch = 0; ch < Board[i].nMaxBoardCh; ch++)
        {
            pCh = &Board[i].pCh[ch];
            pCh->Idx.pSegInfo = Cfg.pSegInfoDot + tot * wMaxIdxSeg;
            tot++;
        }
    }

    //+++ end +++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.15

    Idx.wMaxSeg = wMaxIdxSeg;

    //added by cxq for 10F崩溃, 2006.10.19
    for (i = 0; i < Idx.wMaxSeg; i++)
    {
        Idx.pSegInfo[i].lpucDot = NULL;
        Idx.pSegInfo[i].dwLoadLen = 0;
    }

    return TRUE;
}



//RETURN:
// FALSE: fata error occured
// TRUE: success.
BOOL LoadIndexData(WORD wSegNo, LPCSTR szAlias, int nCodec, LPCSTR szFileName, DWORD dwStartPos, DWORD dwLen)
{
    int  nIsWav, nFormat;
    DWORD dwWavHeadLen, dwFileSize;
    HANDLE hFile;
	
    //+++START+++ added by yxh for 060220-bug-重庆音浮-16E1卡应用系统运行2-3小时后调用API报应用通道越界错误并有非法操作现象, 2006.05.09

    if (szFileName == NULL || strlen(szFileName) >= MAX_PATH)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "parameter szFileName invalid!");
        return FALSE;
    }

    //+++ END +++ added by yxh for 060220-bug-重庆音浮-16E1卡应用系统运行2-3小时后调用API报应用通道越界错误并有非法操作现象, 2006.05.09

    if (!ValidateSegNo(wSegNo)) return FALSE;

    PSEG_INFO p = &Idx.pSegInfo[wSegNo];

    if (p->lpucDot != NULL)
    {
        wsprintf(szSsmErrMsg, "Index data already exists, free it first! SegNo=%d", wSegNo);
        return FALSE;
    }

    //validation of paramerer "szAlias"
    if (strlen(szAlias) > MAX_ALIAS_LEN - 1)
    {
        wsprintf(szSsmErrMsg, "Length of alias must less than %d !", MAX_ALIAS_LEN);
        return FALSE;
    }

    for (WORD i = 0; i < Idx.wMaxSeg; i++)
    {
        if (Idx.pSegInfo[i].lpucDot == NULL) continue;

        if (!Idx.pSegInfo[i].bHasAlias) continue;

        if (strcmp(szAlias, Idx.pSegInfo[i].szAlias) == 0)
        {
            wsprintf(szSsmErrMsg, "Alias already exists! alias=\"%s\"", szAlias);
            return FALSE;
        }
    }

    DWORD dwWaveData;

    nIsWav = IsWavFile(szFileName, &nFormat, &dwWavHeadLen, &dwWaveData);

    if (nIsWav == -1) return FALSE;

    if (nIsWav ==  0) nFormat = nCodec;

    //+++BEGIN+++ masked by xxb,for 增加放音格式23(vox), 2004.03.15
    ////+++start+++ added by xxh for 支持vox格式, 2003.8.25
    //else if(nIsWav == 100)
    //{
    // nIsWav = 0;
    // nFormat = VOX;
    //}
    ////+++end+++ added by xxh for 支持vox格式, 2003.8.25
    //+++END+++ masked by xxb,for 增加放音格式23(vox), 2004.03.15

    if (!IsValidDeCodec(nFormat)) return FALSE;

    if ((nFormat == GSM /*&& !(Cfg.nGsmCodecEnable & 0x4)*/ )
            || (nFormat == MP3 /*&& !(Cfg.nGsmCodecEnable & 0x8)*/) // appended by xxb for support GSM,2002.4.4 
            || (nFormat == G729A /*&& !(Cfg.nGsmCodecEnable & 0x10)*/)) //added by lgj for 支持G729放音,2006.07.18
    {
        wErrorCode = C_ERROR_INVALID_FORMAT;
		//masked by xiaxinjun for Q5315-63 SsmPlayIndexList播放GSM MP3 G729A有杂音 2012.07.20
        /*if (nFormat == MP3)
		{
			wsprintf(szSsmErrMsg, "Unsupported CODEC-format: CodecFormat=%d!Please install MP3_Multiple_Stream_Engine", nFormat);
		}
		else*/
			wsprintf(szSsmErrMsg, "Unsupported CODEC-format: CodecFormat=%d!", nFormat);
       
        return FALSE;
    }

    hFile = CreateFile(szFileName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);

    if (hFile == INVALID_HANDLE_VALUE)
    {
        wsprintf(szSsmErrMsg, "Error opening file! Filename=%s!", szFileName);
        return FALSE;
    }

    if ((dwFileSize = GetFileSize(hFile, NULL)) == 0xffffffff)
    {
        wsprintf(szSsmErrMsg, "Invalid file size! Filename=%s!", szFileName);
        CloseHandle(hFile);
        return FALSE;
    }

    //+++start+++ added by xxh for loadindexdata, 2005.8.24
    if ((nIsWav == 1) && (dwFileSize - dwWavHeadLen) < dwWaveData)
        dwWaveData  = dwFileSize - dwWavHeadLen;

    //+++end+++  added by xxh for loadindexdata, 2005.8.24

    //validate and adjust absolute starting offset in file(wave file or non-wave file)
    DWORD dwDataSize = (nIsWav == 1) ? dwWaveData : dwFileSize;

    if (dwStartPos >= dwDataSize)
    {
        wsprintf(szSsmErrMsg, "Invalid parameter: StartPos=%ld, FileDataSize=%ld!", dwStartPos, dwDataSize);
        CloseHandle(hFile);
        return FALSE;
    }

    if (nIsWav == 1 && !ChkStartOffset(nFormat, dwStartPos))
    {
        wsprintf(szSsmErrMsg, "Invalid parameter: StartPos=%ld, FileName=\"%s\"!", dwStartPos, szFileName);
        CloseHandle(hFile);
        return FALSE;
    }

    DWORD dwStartOffset = (nIsWav == 1) ? dwStartPos + dwWavHeadLen : dwStartPos;

    //calculate data length to play
    //DWORD dwMaxLen = dwFileSize - dwStartOffset; //masked by xxb,for 加载由GoldWave处理的wave文件索引播放时有杂音,2004.02.11
    DWORD dwMaxLen = dwDataSize - dwStartOffset; //added by xxb,for 加载由GoldWave处理的wave文件索引播放时有杂音,2004.02.11
    DWORD dwPlayDataLen = AdjustDataLen(nFormat, (dwMaxLen < dwLen) ? dwMaxLen : dwLen);

    if (dwPlayDataLen == 0L)
    {
        wsprintf(szSsmErrMsg, "Invalid parameter: No index data is loaded! FileName=\"%s\"!", szFileName);
        CloseHandle(hFile);
        return FALSE;
    }

    DWORD dwResult = SetFilePointer(hFile, dwStartOffset, NULL, FILE_BEGIN);

    if (dwResult == 0xffffffff)
    {
        wsprintf(szSsmErrMsg, "Error setting file pointer! Filename=\"%s\"!", szFileName);
        CloseHandle(hFile);
        return FALSE;
    }

    
	p->lpucDot = (LPBYTE) GlobalAlloc(GMEM_FIXED, dwPlayDataLen);
    

    if (p->lpucDot == NULL)
    {
        wsprintf(szSsmErrMsg, "Error allocating memory for index segment data!");
        CloseHandle(hFile);
        return FALSE;
    }

    DWORD dwTotRead = 0L;

	
    ReadFile(hFile, p->lpucDot, dwPlayDataLen, &dwTotRead, NULL);
    CloseHandle(hFile);

    if (dwTotRead != dwPlayDataLen)
    {
        wsprintf(szSsmErrMsg, "Error reading file: FileName=\"%s\", ToRead=%ld, TotalRead=%ld!", szFileName, dwPlayDataLen, dwTotRead);
        FreeIdxDataMem(wSegNo);
        return FALSE;
    }
#ifdef OCT_LINUX
    HwAddMemToList(p->lpucDot, dwTotRead, nFormat, wSegNo);
#endif

//    p->lCfgStartPos = dwStartPos;

//    p->lCfgLen = dwLen;
//    strcpy(p->szCfgFileName, szFileName);


	p->nCodec = nFormat;
    p->wInUse = 0;
    p->dwLoadLen = dwPlayDataLen;
    p->bHasAlias = FALSE;

    if (strlen(szAlias))
    {
        p->bHasAlias = TRUE;
        strcpy(p->szAlias, szAlias);
    }

    return TRUE;
}


//RETURN:
// FALSE: failure.
// TRUE: success.
BOOL FreeIndexData(WORD wSegNo)
{
    if (!ValidateSegNo(wSegNo)) return FALSE;

    if (Idx.pSegInfo[wSegNo].lpucDot != NULL)
    {
        if (IsIdxSegInUse(wSegNo))
        {
            wsprintf(szSsmErrMsg, "Index data is in use, stop it first! SegNo=%d!", wSegNo);
            return FALSE;
        }

        FreeIdxDataMem(wSegNo);

        Idx.pSegInfo[wSegNo].dwLoadLen = 0;//added by cxq for 10F崩溃, 2006.10.19
    }

    return TRUE;
}

void FreeIdxDataMem(WORD wSegNo)
{
    PSEG_INFO p = &Idx.pSegInfo[wSegNo];

    if (p->lpucDot != NULL)
    {
        p->lpucDot = (LPBYTE) GlobalFree((HGLOBAL)p->lpucDot);
        memset(p, '\0', sizeof(SEG_INFO));
		HwFreeIndexData(wSegNo);
    }
}

//+++start+++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.08
//RETURN:
// FALSE: fata error occured
// TRUE: success.
BOOL LoadChIndexData(int ch, WORD wSegNo, LPCSTR szAlias, int nCodec, LPCSTR szFileName, DWORD dwStartPos, DWORD dwLen)
{
    int  nIsWav, nFormat;
    DWORD dwWavHeadLen, dwFileSize;
    HANDLE hFile;
    PCH_INFO pCh = NULL;
    WORD i;

    //+++START+++ added by yxh for 060220-bug-重庆音浮-16E1卡应用系统运行2-3小时后调用API报应用通道越界错误并有非法操作现象, 2006.05.09

    if (szFileName == NULL || strlen(szFileName) >= MAX_PATH)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "parameter szFileName invalid!");
        return FALSE;
    }

    //+++ END +++ added by yxh for 060220-bug-重庆音浮-16E1卡应用系统运行2-3小时后调用API报应用通道越界错误并有非法操作现象, 2006.05.09

    if (!ValidateSegNo(wSegNo)) return FALSE;

    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PSEG_INFO p = &pCh->Idx.pSegInfo[wSegNo];

    if (p->lpucDot != NULL)
    {
        wsprintf(szSsmErrMsg, "Index data already exists, free it first! SegNo=%d", wSegNo);
        return FALSE;
    }

    //validation of paramerer "szAlias"
    if (strlen(szAlias) > MAX_ALIAS_LEN - 1)
    {
        wsprintf(szSsmErrMsg, "Length of alias must less than %d !", MAX_ALIAS_LEN);
        return FALSE;
    }

    //搜索全局
    for (i = 0; i < Idx.wMaxSeg; i++)
    {
        if (Idx.pSegInfo[i].lpucDot == NULL) continue;

        if (!Idx.pSegInfo[i].bHasAlias) continue;

        if (strcmp(szAlias, Idx.pSegInfo[i].szAlias) == 0)
        {
            wsprintf(szSsmErrMsg, "Alias already exists! alias=\"%s\"", szAlias);
            return FALSE;
        }
    }

    //搜索本通道
    for (i = 0; i < Idx.wMaxSeg; i++)
    {
        if (pCh->Idx.pSegInfo[i].lpucDot == NULL) continue;

        if (!pCh->Idx.pSegInfo[i].bHasAlias) continue;

        if (strcmp(szAlias, pCh->Idx.pSegInfo[i].szAlias) == 0)
        {
            wsprintf(szSsmErrMsg, "Alias already exists! alias=\"%s\"", szAlias);
            return FALSE;
        }
    }

    DWORD dwWaveData;

    nIsWav = IsWavFile(szFileName, &nFormat, &dwWavHeadLen, &dwWaveData);

    if (nIsWav == -1) return FALSE;

    if (nIsWav ==  0) nFormat = nCodec;

    if (!IsValidDeCodec(nFormat)) return FALSE;

    if ((nFormat == GSM && !(Cfg.nGsmCodecEnable & 0x4))
            || (nFormat == MP3 && !(Cfg.nGsmCodecEnable & 0x8))// appended by xxb for support GSM,2002.4.4
            || (nFormat == G729A && !(Cfg.nGsmCodecEnable & 0x10))) //added by lgj for 支持G729放音,2006.07.18
    {
        wErrorCode = C_ERROR_INVALID_FORMAT;
        if (nFormat == MP3)
		{
			wsprintf(szSsmErrMsg, "Unsupported CODEC-format: CodecFormat=%d!Please install MP3_Multiple_Stream_Engine", nFormat);
		}
		else
			wsprintf(szSsmErrMsg, "Unsupported CODEC-format: CodecFormat=%d!", nFormat);
       
        return FALSE;
    }

    hFile = CreateFile(szFileName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);

    if (hFile == INVALID_HANDLE_VALUE)
    {
        wsprintf(szSsmErrMsg, "Error opening file! Filename=%s!", szFileName);
        return FALSE;
    }

    if ((dwFileSize = GetFileSize(hFile, NULL)) == 0xffffffff)
    {
        wsprintf(szSsmErrMsg, "Invalid file size! Filename=%s!", szFileName);
        CloseHandle(hFile);
        return FALSE;
    }

    //+++start+++ added by xxh for loadindexdata, 2005.8.24
    if ((nIsWav == 1) && (dwFileSize - dwWavHeadLen) < dwWaveData)
        dwWaveData  = dwFileSize - dwWavHeadLen;

    //+++end+++  added by xxh for loadindexdata, 2005.8.24

    //validate and adjust absolute starting offset in file(wave file or non-wave file)
    DWORD dwDataSize = (nIsWav == 1) ? dwWaveData : dwFileSize;

    if (dwStartPos >= dwDataSize)
    {
        wsprintf(szSsmErrMsg, "Invalid parameter: StartPos=%ld, FileDataSize=%ld!", dwStartPos, dwDataSize);
        CloseHandle(hFile);
        return FALSE;
    }

    if (nIsWav == 1 && !ChkStartOffset(nFormat, dwStartPos))
    {
        wsprintf(szSsmErrMsg, "Invalid parameter: StartPos=%ld, FileName=\"%s\"!", dwStartPos, szFileName);
        CloseHandle(hFile);
        return FALSE;
    }

    DWORD dwStartOffset = (nIsWav == 1) ? dwStartPos + dwWavHeadLen : dwStartPos;

    //calculate data length to play
    //DWORD dwMaxLen = dwFileSize - dwStartOffset; //masked by xxb,for 加载由GoldWave处理的wave文件索引播放时有杂音,2004.02.11
    DWORD dwMaxLen = dwDataSize - dwStartOffset; //added by xxb,for 加载由GoldWave处理的wave文件索引播放时有杂音,2004.02.11
    DWORD dwPlayDataLen = AdjustDataLen(nFormat, (dwMaxLen < dwLen) ? dwMaxLen : dwLen);

    if (dwPlayDataLen == 0L)
    {
        wsprintf(szSsmErrMsg, "Invalid parameter: No index data is loaded! FileName=\"%s\"!", szFileName);
        CloseHandle(hFile);
        return FALSE;
    }

    DWORD dwResult = SetFilePointer(hFile, dwStartOffset, NULL, FILE_BEGIN);

    if (dwResult == 0xffffffff)
    {
        wsprintf(szSsmErrMsg, "Error setting file pointer! Filename=\"%s\"!", szFileName);
        CloseHandle(hFile);
        return FALSE;
    }

    p->lpucDot = (LPBYTE) GlobalAlloc(GMEM_FIXED, dwPlayDataLen);

    if (p->lpucDot == NULL)
    {
        wsprintf(szSsmErrMsg, "Error allocating memory for index segment data!");
        CloseHandle(hFile);
        return FALSE;
    }

    DWORD dwTotRead = 0L;

    ReadFile(hFile, p->lpucDot, dwPlayDataLen, &dwTotRead, NULL);
    CloseHandle(hFile);

    if (dwTotRead != dwPlayDataLen)
    {
        wsprintf(szSsmErrMsg, "Error reading file: FileName=\"%s\", ToRead=%ld, TotalRead=%ld!", szFileName, dwPlayDataLen, dwTotRead);
        FreeIdxDataMem(wSegNo);
        return FALSE;
    }

//    p->lCfgStartPos = dwStartPos;

//    p->lCfgLen = dwLen;
//    strcpy(p->szCfgFileName, szFileName);

    p->dwLoadLen = dwPlayDataLen;
    p->wInUse = 0;
    p->nCodec = nFormat;
    p->bHasAlias = FALSE;

    if (strlen(szAlias))
    {
        p->bHasAlias = TRUE;
        strcpy(p->szAlias, szAlias);
    }

    return TRUE;
}

//RETURN:
// FALSE: failure.
// TRUE: success.
BOOL FreeChIndexData(int ch, WORD wSegNo)
{
    PCH_INFO pCh = NULL;

    if (!ValidateSegNo(wSegNo)) return FALSE;

    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (pCh->Idx.pSegInfo[wSegNo].lpucDot != NULL)
    {
        if (IsChIdxSegInUse(pCh, wSegNo))
        {
            wsprintf(szSsmErrMsg, "Index data is in use, stop it first! SegNo=%d!", wSegNo);
            return FALSE;
        }

        FreeChIdxDataMem(ch, wSegNo);
    }

    return TRUE;
}

void FreeChIdxDataMem(int ch, WORD wSegNo)
{
    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
    PSEG_INFO p = &pCh->Idx.pSegInfo[wSegNo];

    if (p->lpucDot != NULL)
    {
        p->lpucDot = (LPBYTE) GlobalFree((HGLOBAL)p->lpucDot);
        memset(p, '\0', sizeof(SEG_INFO));
    }
}

//+++ end +++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.08

//INPUT:
// pszIdxStr:  pointer of index string terminated with NULL
// pwIdxList:  array to store index segment number
// wMaxList:  maximum length of the input array
//RETURN:
// 0: error occured
// >0: total number of index segments
WORD IdxStrToArray(int ch, LPCSTR pszIdxStr, PWORD pwIdxList, WORD wMaxList)
{
    LPSTR pdot;
	LPSTR pCur = (LPSTR)pszIdxStr;
    char szTmp[MAX_ALIAS_LEN+1];
    WORD wSegNo, wTotSeg = 0;

    //+++start+++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.15
    PCH_INFO pCh = NULL;
    pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
    //+++ end +++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.15

    while (*pCur != '\0')
    {
        pdot = (char *)strchr(pCur, ',');

        if (pdot != pCur) //current char pointed by pCur is ','
        {
            memset(szTmp, '\0', MAX_ALIAS_LEN + 1);

            if (pdot == NULL) //end of index string
                strncpy(szTmp, pCur, strlen(pCur) < MAX_ALIAS_LEN ? strlen(pCur) : MAX_ALIAS_LEN);
            else
                strncpy(szTmp, pCur, (pdot - pCur) < MAX_ALIAS_LEN ? (pdot - pCur) : MAX_ALIAS_LEN);

            if (isdigit(szTmp[0]))
            {
                //modified by cxq for 通道支持内存索引放音的语音加载, 2006.09.18
//    if(!ValidateSegNo(wSegNo=(WORD)atoi(szTmp))) return 0;
                if (!ValidateSegNo(ch, wSegNo = (WORD)atoi(szTmp))) return 0;
            }
            else
            {
                //modified by cxq for 通道支持内存索引放音的语音加载, 2006.09.18
//    if((wSegNo=ValidateAlias(szTmp)) == 0xffff) return 0;
                if ((wSegNo = ValidateAlias(ch, szTmp)) == 0xffff) return 0;
            }

//   if(!IsSegNoUsable(wSegNo)) return 0;//masked by cxq for 通道支持内存索引放音的语音加载, 2006.09.18

            if (wTotSeg == wMaxList)
            {
                wsprintf(szSsmErrMsg, "Total index segments must less than or equal to %d!", wMaxList);
                return 0;
            }

            //+++start+++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.15
            if (wTotSeg >= 512)
            {
                wsprintf(szSsmErrMsg, "Total index segments must less than or equal to %d!", 512);
                return 0;
            }

            if (pCh->bIdxChable)
            {
                pCh->wIdxChable[wTotSeg] = 1;
            }
            else
            {
                pCh->wIdxChable[wTotSeg] = 0;
            }

            //+++ end +++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.15
            pwIdxList[wTotSeg++] = wSegNo;

            if (pdot == NULL) return wTotSeg;
        }

        pCur = pdot + 1;
    }

    if (wTotSeg == 0) wsprintf(szSsmErrMsg, "No index segment found!");

    return wTotSeg;
}











WORD GetTotalIdxSegNo()
{
    return Idx.wMaxSeg;
}

/*

int GetIndexSegInfo(WORD wSegNo, LPSTR pAlias, int* pnCodec, LPSTR pVocFile,
     long* plStartPos, long* plCfgLen,long* plLoadLen)
{
 if(!ValidateSegNo(wSegNo)) return 0;

 *pnCodec = Idx.pSegInfo[wSegNo].nCodec;
 *plStartPos = Idx.pSegInfo[wSegNo].lCfgStartPos;
 *plLoadLen = Idx.pSegInfo[wSegNo].dwLoadLen;
 *plCfgLen = Idx.pSegInfo[wSegNo].lCfgLen;
 strcpy(pAlias, Idx.pSegInfo[wSegNo].szAlias);
 strcpy(pVocFile, Idx.pSegInfo[wSegNo].szFileName);

 return 1;
}
*/

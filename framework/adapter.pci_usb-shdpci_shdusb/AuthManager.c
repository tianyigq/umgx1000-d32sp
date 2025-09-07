//
//Copyright@2011, 杭州三汇信息工程有限公司
//All rights reserved.
//
//文件名称：AuthManager.c
//文件标识：授权管理
//摘    要：实现纯软模块的授权管理
//
//当前版本：v1.0
//作    者：netwolf
//完成日期：2011-7-14
//
#include "platform/compat.h"
#ifdef WIN32
#include <windows.h>
#include <winsock.h>
#pragma comment(lib, "ws2_32.lib") 
#endif
#include "hasp_api.h"
#include "../../kernel/voip_537/common/common/md5.h"
//获取本机硬件信息
extern void GetHardInfoAsChar(char* strRtn);
HINSTANCE g_hUSBLock = NULL;
HINSTANCE g_hXMLParser = NULL;
BOOL g_bAuthStart = FALSE;

//HASP需要FEATURE ID
#define IPRECORDER_FEATURE	1000
#define IPANALYZER_FEATURE	1001
//每个产品所对应的数据区地址
#define IPRECORDER_ADDRESS			0x11
#define IPR_SERIALNO_ADDRESS		0x21
#define IPANALYZER_ADDRESS			0x31
#define IPR_VALID_PERIOD_ADDRESS	0x4a
//用于管理USB锁
enum
{
	RECORDER_KEY = 0,
	ANALYZER_KEY = 1,
	MAX_USB_KEY
};
typedef struct tagUSBLockManager
{
	UCHAR ucLockNum;			//加密锁数量
	HANDLE wLockHandle[MAX_USB_KEY];		//加密锁句柄
	DWORD dwLockSerial[MAX_USB_KEY];	//加密锁的序列号
}USBLockManager,*PUSBLockManager;
USBLockManager g_LockManager;	

#define ENTRY_KEY_VALYE "@Syn%IPR$ip*Grp!"	//16位密钥 DES2
#ifdef WIN32
#define USB_LOCK_NAME "hasp_windows.dll"	//加密锁的名称
#define XML_PARSER "xmlParser.dll"		//XML解析器的名称
#else
#define USB_LOCK_NAME "libhasp_linux.so"	//加密锁的名称
#define XML_PARSER "libxmlParser.so"		//XML解析器的名称
#endif


BOOL	g_bTestAuth = FALSE;	//测试授权，只有2路
BOOL bHaveIPR = FALSE;
//加密锁的MD5码
#ifdef AMD64
//const UCHAR ucUSBLockMD5[] = {235,47,207,73,5,227,14,255,106,158,138,85,105,0,34,72};//这里的数组需要更换
const UCHAR ucUSBLockMD5[] = {0x2b,0x75,0xd5,0x00,0x1b,0x67,0x64,0xe2,0xf9,0xba,0x3b,0x0e,0x99,0x4d,0x84,0xeb};
#else 
#ifdef WIN32
const UCHAR ucUSBLockMD5[] = {235,47,207,73,5,227,14,255,106,158,138,85,105,0,34,72};
#else
#ifdef OS_LINUX

#ifdef LINUX_64
const UCHAR ucUSBLockMD5[] = {15, 33, 65, 125, 91, 146, 45, 127, 221, 56, 177, 247, 107, 159, 77, 255};
#elif LINUX_32
const UCHAR ucUSBLockMD5[] = {75, 129, 190, 97, 33, 15, 109, 4, 3, 74, 188, 61, 133, 246, 90, 232};
#endif

#endif//OS_LINUX
#endif//WIN32
#endif//AMD64

const UCHAR ucFreeLicenseMD5[] = {208,4,191,14,15,164,244,150,87,212,102,58,76,179,65,54};
////////////////HASP START///////////////////////////////////////////////////
/* HASP vendor code for demo keys */
unsigned char vendor_code[] =
"cIouKTHP4otLRGIaANCxNBOxJD6ELdQO+ylPwWJpItzxxCV6aN3Umtp0HZWAkZh+cHzGEFRydvPCxtF5"
"xQ/FLnhvJ10yKpppBClFMyJ9dAAApS+M43ZkUVJfiTQ6spVp/dao/+Lu+I4Vkt+I/ij0+FNu9nkrbNg9"
"YWUb8TQl0iYH297qLLeVnsRVY2ipAIXDKcR1pHDbmDd/2H50F/uBQCvicFb1vFkGKt58B7DutNs7AIrG"
"9DtRVrors5G1IVEpycgFWck5aA2SGRH1Wlqu3QvNp6P0IIU5rcgt8/vbUFbkdC/hAVYnPuM2HG6jLtAN"
"ouDwe+pxjENTZWumxPFEV3eGZdMtSz04704OoIT5huajhSfoLmelD2I8nRnqdCrt8BqmnDmwnmGfKRK1"
"28+J8/MMiOaPPXd0Lv20Lo72rEe3mkNmgzGkskpzEjnge8+wKe7O7WbYKfrImzenmmfYwiDxV3mI4NV3"
"kLcE4M++OG+UjuMY/jfA8MthWemRWp/eKNjxkFZvJQA3R0YdTjRThdxM/yZDPR5tng08A5N/BAzbvkqS"
"V3BRaSAfqlG6vDQa3WLRrMnJ4pRGkWOB+iv1h1SsuhuvMcD945XX3UhxirUvbFeqSgynO19UctKsp8Ov"
"BezvJJIMcM0NI4z8dTScZmW3PyuzUWfcgzP2lU1nb8bmSF/5KliYfjVbosfKZqIqDYp2Y+l4VNY/M/hO"
"i/Cw1Ob0q4j/KoI5SHpsJHeof/NZJb/tINAF3LjOy2qbupxvIdgSQYkNOeEfj86HppZ7OZcp6CFEy8hM"
"c37qR8gsEEiccepPkiOF1Xw7CdYKdJE2yxShUHCjyGXTJSdX0IFpA7C5aQ5qhFnR9+nGOfRAG+KAK/Nw"
"yWgsroS20ss3BvpO3yUOwF4a1sf94xIr7PbQITP0l3Afep5/wbMQRpxPMOg=";

typedef int (* pfXMLParseBuf)(char* szXMLBuf,char* szMainNode,char* szChildNode,char* szAttribute,char* szData);
pfXMLParseBuf XMLParseBuf;
pfnhasp_login hasp_login;
pfnhasp_get_info hasp_get_info;
pfnhasp_read hasp_read;
pfnhasp_write hasp_write;
pfnhasp_get_sessioninfo hasp_get_sessioninfo;
pfnhasp_free hasp_free;
pfnhasp_logout hasp_logout;
CHAR IPRErrMsg[300];
//加载/卸载加密锁的主DLL

#ifdef _WIN32
typedef BOOL (WINAPI *LPFN_ISWOW64PROCESS) (HANDLE, PBOOL);
typedef BOOL (WINAPI *LPFN_DisableWOW64FSR)(PVOID*);
typedef BOOL (WINAPI *LPFN_RevertWOW64FSR)(PVOID);

LPFN_ISWOW64PROCESS fnIsWow64Process;
LPFN_DisableWOW64FSR fnWow64DisableWow64FsRedirection;
LPFN_RevertWOW64FSR fnWow64RevertWow64FsRedirection;

//windows64位判断
BOOL IsWow64()
{
    BOOL bIsWow64 = FALSE;
    if (NULL != fnIsWow64Process)
    {		
        fnIsWow64Process(GetCurrentProcess(),&bIsWow64);
    }
    return bIsWow64;
}
#endif

typedef UINT (WINAPI *WINAPI_GetWindowsDirectory)(LPTSTR lpBuffer, UINT uSize);
WINAPI_GetWindowsDirectory myGetWindowsDirectory;
BOOL CheckHASPmd5(	UCHAR md5Buffer[16])
{
	PVOID pOld;
#ifdef OS_MSWIN
	char	filePath[MAX_PATH] = "\\hasp_windows.dll";
#elif  defined(OS_LINUX)
	char	filePath[MAX_PATH] = "/libhasp_linux.so";
#endif
	char	fullPath[MAX_PATH] ="";
	BOOL	bResult = FALSE;
	memset(md5Buffer,0,16);


#ifdef _WIN32
	if(MD5_File(USB_LOCK_NAME, md5Buffer) == 0) return TRUE;
    myGetWindowsDirectory = (WINAPI_GetWindowsDirectory)GetProcAddress(GetModuleHandle("Kernel32"),"GetSystemWindowsDirectoryA");
    if (NULL == myGetWindowsDirectory)
    {
        myGetWindowsDirectory = (WINAPI_GetWindowsDirectory)GetProcAddress(GetModuleHandle("Kernel32"),"GetWindowsDirectoryA");
		if(NULL == myGetWindowsDirectory)
			return FALSE;
    }
	fnIsWow64Process = (LPFN_ISWOW64PROCESS)GetProcAddress(GetModuleHandle("kernel32"),"IsWow64Process");

	if(!myGetWindowsDirectory(fullPath, MAX_PATH))
		return FALSE;

	if(strlen(fullPath) + strlen(filePath) > MAX_PATH)
		return FALSE;
#else
	if(sizeof(long) ==8 )
		sprintf(fullPath,"/usr/lib64");
	else
		sprintf(fullPath,"/usr/lib");
#endif
	strcat(fullPath, filePath);
#ifdef _WIN32
	if (IsWow64())
	{
		//禁用文件系统重定向
		fnWow64DisableWow64FsRedirection = (LPFN_DisableWOW64FSR)GetProcAddress(GetModuleHandle("kernel32"),"Wow64DisableWow64FsRedirection");

		if (fnWow64DisableWow64FsRedirection)
			fnWow64DisableWow64FsRedirection(&pOld);
	}
#endif
	
	memset(md5Buffer,0,16);

	if(MD5_File(fullPath,md5Buffer) == 0)
		bResult = TRUE;

#ifdef /*OS_MSWIN*/_WIN32
	if (IsWow64())
	{
		//恢复文件系统重定向
		fnWow64RevertWow64FsRedirection = (LPFN_RevertWOW64FSR)GetProcAddress(GetModuleHandle("kernel32"),"Wow64RevertWow64FsRedirection");

		if (fnWow64RevertWow64FsRedirection)
			fnWow64RevertWow64FsRedirection(pOld);
	}
#endif

	return bResult;
}
BOOL LoadDllLock()
{
	char szDllFile[MAX_PATH];
	UCHAR md5Buffer[16];
	BOOL bResult = FALSE;
	bHaveIPR = FALSE;

	if(g_bAuthStart) return TRUE;
	memset(md5Buffer,0,sizeof(md5Buffer));
	if(CheckHASPmd5(md5Buffer) == FALSE)
	{
		wsprintf(IPRErrMsg, "LoadDllLock error: generate md5 code failed");
		return FALSE;
	}
	if(memcmp(md5Buffer,ucUSBLockMD5,16) != 0)
	{
		wsprintf(IPRErrMsg, "LoadDllLock error: md5 code Wrong!");
		return FALSE;
	}
	//加载XML解析器
	g_hXMLParser = LoadLibrary(XML_PARSER);
	if(g_hXMLParser == NULL)
	{
		wsprintf(IPRErrMsg, "Load %s failed!",XML_PARSER);
		return FALSE;
	}
	XMLParseBuf = (pfXMLParseBuf)GetProcAddress(g_hXMLParser, "XMLParseBuf");
	if(NULL == XMLParseBuf)
	{
		wsprintf(IPRErrMsg, "LoadDllLock error: \"XMLParseBuf()\" not found! DLL=%s!", XML_PARSER);
		return FALSE;
	}
	
	lstrcpy(szDllFile , USB_LOCK_NAME);
	g_hUSBLock = LoadLibrary(szDllFile);
	
	if (g_hUSBLock == NULL)
    {
        wsprintf(IPRErrMsg, "Load %s failed!",USB_LOCK_NAME);
        return FALSE;
    }

	hasp_login = (pfnhasp_login)GetProcAddress(g_hUSBLock, "hasp_login");
	if(NULL == hasp_login)
	{
		wsprintf(IPRErrMsg, "LoadDllLock error: \"hasp_login()\" not found! DLL=%s!", USB_LOCK_NAME);
		return FALSE;
	}

	hasp_get_info = (pfnhasp_get_info)GetProcAddress(g_hUSBLock, "hasp_get_info");
	if(NULL == hasp_get_info)
	{
		wsprintf(IPRErrMsg, "LoadDllLock error: \"hasp_get_info()\" not found! DLL=%s!", USB_LOCK_NAME);
		return FALSE;
	}

	hasp_get_sessioninfo = (pfnhasp_get_sessioninfo)GetProcAddress(g_hUSBLock, "hasp_get_sessioninfo");
	if(NULL == hasp_get_sessioninfo)
	{
		wsprintf(IPRErrMsg, "LoadDllLock error: \"hasp_get_sessioninfo()\" not found! DLL=%s!", USB_LOCK_NAME);
		return FALSE;
	}

	hasp_read = (pfnhasp_read)GetProcAddress(g_hUSBLock, "hasp_read");
	if(NULL == hasp_read)
	{
		wsprintf(IPRErrMsg, "LoadDllLock error: \"hasp_read()\" not found! DLL=%s!", USB_LOCK_NAME);
		return FALSE;
	}

	hasp_write = (pfnhasp_write)GetProcAddress(g_hUSBLock, "hasp_write");
	if(NULL == hasp_write)
	{
		wsprintf(IPRErrMsg, "LoadDllLock error: \"hasp_write()\" not found! DLL=%s!", USB_LOCK_NAME);
		return FALSE;
	}

	hasp_free = (pfnhasp_free)GetProcAddress(g_hUSBLock, "hasp_free");
	if(NULL == hasp_free)
	{
		wsprintf(IPRErrMsg, "LoadDllLock error: \"hasp_free()\" not found! DLL=%s!", USB_LOCK_NAME);
		return FALSE;
	}

	hasp_logout = (pfnhasp_logout)GetProcAddress(g_hUSBLock, "hasp_logout");
	if(NULL == hasp_logout)
	{
		wsprintf(IPRErrMsg, "LoadDllLock error: \"hasp_logout()\" not found! DLL=%s!", USB_LOCK_NAME);
		return FALSE;
	}
	bHaveIPR = TRUE;
	return TRUE;
}
////////////////HASP END/////////////////////////////////////////////////////

BOOL ChkHasp()
{
#ifdef WIN32
	HKEY hServiceKey;
	//这个路径在x64下不会被重定向
	LONG lOpenRtn = RegOpenKeyEx(HKEY_LOCAL_MACHINE,"SYSTEM\\CurrentControlSet\\Services\\hasplms",0,KEY_READ,&hServiceKey);
	if(lOpenRtn != ERROR_SUCCESS)
	{
		wsprintf(IPRErrMsg, "ChkHasp error:RegOpenKeyEx,error code:%d", GetLastError());
		return FALSE;
	}
	RegCloseKey(hServiceKey);
	return TRUE;
#else
	int fd1 = open("/etc/init.d/aksusbd",O_RDONLY);
	int fd2 = open("/etc/rc.d/aksusbd",O_RDONLY);
	if(fd1 == -1 && fd2 == -1)
	{
		return FALSE;
	}
	else
	{
		close(fd1);
		close(fd2);
		return TRUE;
	}
#endif
}

///////////////授权管理START ////////////////////////////////////////////////////
//开启授权管理
//szIPRErr: 错误返回信息
BOOL StartAuthManager(CHAR* szIPRErr)
{
	hasp_status_t   status;
	
//	char *info = 0;
//
//	const char* scope = 
//	"<?xml version=\"1.0\" encoding=\"UTF-8\" ?>"
//	"<haspscope/>";
//
//	const char* format = 
//	"<?xml version=\"1.0\" encoding=\"UTF-8\" ?>"
//	"<haspformat root=\"hasp_info\">"
//	"    <hasp>"
//	"        <attribute name=\"id\" />"
//	"        <attribute name=\"type\" />"
//	"        <feature>"
//	"            <attribute name=\"id\" />"
//	"        </feature>"
//	"    </hasp>"
//	"</haspformat>";

//	char szXml[256];

	char szCmpData[16];
	unsigned char ucData[16];

	if(g_bAuthStart) return TRUE;
	
	//加载锁
	if(!ChkHasp() || !LoadDllLock()) goto FINDFREELICENSE;

	memset(&g_LockManager,0,sizeof(g_LockManager));


	//找寻Recorder的USB KEY
    status = hasp_login(IPRECORDER_FEATURE,
                    (hasp_vendor_code_t *)vendor_code,
                    &g_LockManager.wLockHandle[RECORDER_KEY]);

	if(status == HASP_STATUS_OK) 
	{
		g_LockManager.ucLockNum++;

		/*
		//+++start+++	masked by wangfeng for vp-42, 2012.01.09
		status = hasp_get_sessioninfo(g_LockManager.wLockHandle[RECORDER_KEY], format, &info);

		//获取序列号
		if (status == HASP_STATUS_OK)
		{
			if(XMLParseBuf(info,"hasp_info","hasp","id",szXml) == 0)
				g_LockManager.dwLockSerial[RECORDER_KEY] = (DWORD)atoi(szXml);
		}
		hasp_free(info);
	
		info = NULL;
		*/
		//+++ end +++	masked by wangfeng for vp-42, 2012.01.09

		//+++start+++	added by wangfeng for vp-42, 2012.01.09
		memset(ucData,0,sizeof(ucData));
		status = hasp_read(g_LockManager.wLockHandle[RECORDER_KEY], HASP_FILEID_RO, IPR_SERIALNO_ADDRESS, 15, ucData);
		if(status == HASP_STATUS_OK)
		{
			strcpy(szCmpData,"Serial:");
			if(strncmp((char*)ucData,szCmpData,7) != 0) return FALSE;
			ucData[15] = 0;
			g_LockManager.dwLockSerial[RECORDER_KEY] = (DWORD)atoi(ucData + 7);
		}
		else
		{
			return FALSE;
		}
		//+++ end +++	added by wangfeng for vp-42, 2012.01.09
		
		g_bAuthStart = TRUE;
		g_bTestAuth = FALSE;
	}
	else goto FINDFREELICENSE;

	//找寻Analyzer的USB KEY
    status = hasp_login(IPANALYZER_FEATURE,
                    (hasp_vendor_code_t *)vendor_code,
                    &g_LockManager.wLockHandle[ANALYZER_KEY]);

	if(status == HASP_STATUS_OK) 
	{
		g_LockManager.ucLockNum++;

		/*
		//+++start+++	masked by wangfeng for vp-42, 2012.01.09
		status = hasp_get_sessioninfo(g_LockManager.wLockHandle[ANALYZER_KEY], format, &info);

		//获取序列号
		if (status == HASP_STATUS_OK)
		{
			if(XMLParseBuf(info,"hasp_info","hasp","id",szXml) == 0)
				g_LockManager.dwLockSerial[ANALYZER_KEY] = (DWORD)atoi(szXml);
		}
		hasp_free(info);
		*/
		//+++ end +++	masked by wangfeng for vp-42, 2012.01.09

		//+++start+++	added by wangfeng for vp-42, 2012.01.09
		memset(ucData,0,sizeof(ucData));
		status = hasp_read(g_LockManager.wLockHandle[ANALYZER_KEY], HASP_FILEID_RO, IPR_SERIALNO_ADDRESS, 15, ucData);
		if(status == HASP_STATUS_OK)
		{
		    g_bTestAuth = FALSE;
			strcpy(szCmpData,"Serial:");
			if(strncmp((char*)ucData,szCmpData,7) != 0) return FALSE;
			ucData[15] = 0;
			g_LockManager.dwLockSerial[ANALYZER_KEY] = (DWORD)atoi(ucData + 7);
		}
		else
		{
			g_bTestAuth = FALSE;
			goto FINDFREELICENSE;
		}
		//+++ end +++	added by wangfeng for vp-42, 2012.01.09

		g_bAuthStart = TRUE;
	}
FINDFREELICENSE:
	if(!g_bAuthStart)
	{
		UCHAR md5Buffer[16];
		memset(md5Buffer,0,16);

		MD5_File("SynIPR Free License.lic",md5Buffer);
		if(memcmp(md5Buffer,ucFreeLicenseMD5,16) != 0)
		{
			return FALSE;
		}

		g_bTestAuth = TRUE;
		return TRUE;
	}
	return g_bAuthStart;
}

DWORD GetUSBKeySerial(int nKeyID)
{
	if(g_bTestAuth) return 0x7FFFFFFF;

	if(!g_bAuthStart || nKeyID < 0 || nKeyID >= MAX_USB_KEY) return -1;
	
	if(g_LockManager.wLockHandle[nKeyID] == 0) return -1;
	
	return g_LockManager.dwLockSerial[nKeyID];
}

BOOL CheckIPRecorderKEY()
{
	hasp_status_t   status;
	
	char *info = 0;
	
	const char* format = 
	"<?xml version=\"1.0\" encoding=\"UTF-8\" ?>"
	"<haspformat root=\"hasp_info\">"
	""
	"   <feature>"
	"       <attribute name=\"id\" />"
	"    </feature>"
	""
	"</haspformat>";
	
	WORD wFeatureID = 0;

	char szXml[256];

	if(g_bTestAuth) return TRUE;

	if(!bHaveIPR || !g_bAuthStart) return FALSE;

	if(g_LockManager.wLockHandle[RECORDER_KEY] <= 0) return FALSE;

	status = hasp_get_sessioninfo(g_LockManager.wLockHandle[RECORDER_KEY], format, &info);
	if(status != HASP_STATUS_OK)
	{
		hasp_free(info);
		return FALSE;
	}
	
	if(XMLParseBuf(info,"hasp_info","feature","id",szXml) != 0)
	{
		hasp_free(info);
		return FALSE;
	}

	hasp_free(info);

	wFeatureID = (WORD)atoi(szXml);

	if(wFeatureID != IPRECORDER_FEATURE) return FALSE;

	return TRUE;
}

BOOL CheckIPAnalyzerKEY()
{
	hasp_status_t   status;
	
	char *info = 0;
	
	const char* format = 
	"<?xml version=\"1.0\" encoding=\"UTF-8\" ?>"
	"<haspformat root=\"hasp_info\">"
	""
	"   <feature>"
	"       <attribute name=\"id\" />"
	"    </feature>"
	""
	"</haspformat>";
	
	WORD wFeatureID = 0;

	char szXml[256];

	if(g_bTestAuth) return TRUE;

	if(!bHaveIPR || !g_bAuthStart) return FALSE;

	if(g_LockManager.wLockHandle[ANALYZER_KEY] <= 0) return FALSE;

	status = hasp_get_sessioninfo(g_LockManager.wLockHandle[ANALYZER_KEY], format, &info);
	if(status != HASP_STATUS_OK)
	{
		hasp_free(info);
		return FALSE;
	}
	
	if(XMLParseBuf(info,"hasp_info","feature","id",szXml) != 0)
	{
		hasp_free(info);
		return FALSE;
	}

	hasp_free(info);

	wFeatureID = (WORD)atoi(szXml);

	if(wFeatureID != IPANALYZER_FEATURE) return FALSE;

	return TRUE;
}

//获取授权的通道数，测试用480路
WORD GetAuthChNum(int nKeyID)
{
	unsigned char ucData[32];

	hasp_status_t   status;
	
	hasp_size_t offset = 0;

	WORD wChNum = 0;

	char szCmpData[16];

	if(g_bTestAuth) return 2;

	//如果不是免费版 没有usbkey之类的 滚粗
	if(!bHaveIPR || !g_bAuthStart || nKeyID < 0 || nKeyID >= MAX_USB_KEY) return 0;

	if(g_LockManager.wLockHandle[nKeyID] <= 0) return 0;

	if(nKeyID == RECORDER_KEY)
	{
		offset = IPRECORDER_ADDRESS;
		strcpy(szCmpData,"IPRecorder:");
	}
	else if(nKeyID == ANALYZER_KEY)
	{
		offset = IPANALYZER_ADDRESS;
		strcpy(szCmpData,"IPAnalyzer:");
	}

	memset(ucData,0,sizeof(ucData));

	status = hasp_read(g_LockManager.wLockHandle[nKeyID],HASP_FILEID_RO,offset,15,ucData);

	if(status != HASP_STATUS_OK) return 0;
	
	if(strncmp((char*)ucData,szCmpData,11) != 0) return 0;
	
	ucData[15] = 0;

	wChNum = atoi((char *)(ucData+11));

	return wChNum;
}

//关闭授权管理
void CloseAuthManager()
{
	int i,j;

	if(!bHaveIPR || !g_bAuthStart) return ;

	g_bAuthStart = FALSE;

	for(i = 0,j = 0; i < MAX_USB_KEY; i++)
	{
		if(j >= g_LockManager.ucLockNum) return ;

		if(g_LockManager.wLockHandle[i] == 0) continue ;

		hasp_logout(g_LockManager.wLockHandle[i]);

		g_LockManager.wLockHandle[i] = 0;
		
		j++;
	}
}

//获取用户授权号
int GetUserAcc(int nKeyID)
{
	unsigned char ucData[32];

	hasp_status_t   status;
	
	hasp_size_t offset = 0x01;

	int nAccNum = 0;

	char szCmpData[16] = "Authorize";

	if(g_bTestAuth) return -1;

	if(!bHaveIPR || !g_bAuthStart || nKeyID < 0 || nKeyID >= MAX_USB_KEY) return 0;

	if(g_LockManager.wLockHandle[nKeyID] <= 0) return 0;

	memset(ucData,0,sizeof(ucData));

	status = hasp_read(g_LockManager.wLockHandle[nKeyID],HASP_FILEID_RO,offset,15,ucData);

	if(status != HASP_STATUS_OK) return 0;
	
	if(strncmp((char*)ucData,szCmpData,9) != 0) return 0;
	
	ucData[15] = 0;

	nAccNum = atoi((char *)(ucData+11));

	return nAccNum;	
}

//获取授权期限，单位为分钟
DWORD GetValidPeriod(int nKeyID)
{
	unsigned char ucData[32];
	
	hasp_status_t   status;
	
	hasp_size_t offset = 0x41;
	
	DWORD dwValidPeriod = 0;
	
	
	char szCmpData[16] = "Validity:";
	
	if(g_bTestAuth) return 0;
	
	if(!bHaveIPR || !g_bAuthStart || nKeyID < 0 || nKeyID >= MAX_USB_KEY) return -1;
	
	if(g_LockManager.wLockHandle[nKeyID] <= 0) return -1;
	
	memset(ucData,0,sizeof(ucData));
	
	status = hasp_read(g_LockManager.wLockHandle[nKeyID],HASP_FILEID_RO,offset,13,ucData);
	
	if(status != HASP_STATUS_OK) return -1;
	
	if(strncmp((char*)ucData,szCmpData,9) != 0) return -1;
	
	ucData[13] = 0;
	
	dwValidPeriod = atoi((char *)(ucData+9));

	return dwValidPeriod * 24 *60;	
}

//获取已经使用的授权时间，单位为分钟
DWORD GetUsedPeriod(int nKeyID)
{
	unsigned char ucData[32];
	
	hasp_status_t   status;
	
	hasp_size_t offset = 0x0;
	
	DWORD dwUsedPeriod = 0;
	
	char szCmpData[16] = "UsedPeriod:";
	
	if(g_bTestAuth) return 0;
	
	if(!bHaveIPR || !g_bAuthStart || nKeyID < 0 || nKeyID >= MAX_USB_KEY) return -1;
	
	if(g_LockManager.wLockHandle[nKeyID] <= 0) return -1;
	
	memset(ucData,0,sizeof(ucData));
	
	status = hasp_read(g_LockManager.wLockHandle[nKeyID],HASP_FILEID_RW,offset,21,ucData);
	
	if(status != HASP_STATUS_OK) return -1;

	if(ucData[0] == 0x0)	//第一次使用的USB KEY，需要初始化
	{
		strcpy(ucData, "UsedPeriod:0000000000");
		
		status = hasp_write(g_LockManager.wLockHandle[nKeyID],HASP_FILEID_RW,offset,21,ucData);

		if(status != HASP_STATUS_OK) return -1;

		return 0;
	}
	
	if(strncmp((char*)ucData,szCmpData,11) != 0) return -1;
	
	ucData[21] = 0;
	
	dwUsedPeriod = atoi((char *)(ucData+11));
	
	return dwUsedPeriod;	
}

//向USB KEY写入已经使用的授权时间，单位为分钟
BOOL WriteUsedPeriod(int nKeyID, DWORD dwUsedPeriod)
{
	int i, len;
	
	unsigned char ucData[32];

	unsigned char ucTemp[11];
	
	hasp_status_t   status;
	
	hasp_size_t offset = 0x0;
	
	if(g_bTestAuth) return TRUE;
	
	if(!bHaveIPR || !g_bAuthStart || nKeyID < 0 || nKeyID >= MAX_USB_KEY) return FALSE;
	
	if(g_LockManager.wLockHandle[nKeyID] <= 0) return FALSE;
	
	memset(ucData,0,sizeof(ucData));

	sprintf(ucData, "UsedPeriod:%010d", dwUsedPeriod);
	
	status = hasp_write(g_LockManager.wLockHandle[nKeyID],HASP_FILEID_RW,offset,21,ucData);
	
	if(status != HASP_STATUS_OK) return FALSE;
	
	return TRUE;	
}

void FreeAuthDll()
{
	if(NULL != g_hUSBLock)
	{
		FreeLibrary(g_hUSBLock);
		g_hUSBLock = NULL;
	}

	if(NULL != g_hXMLParser)
	{
		FreeLibrary(g_hXMLParser);
		g_hXMLParser = NULL;
	}
}

//人家没有授权，直接让程序崩掉
void RunToCrash(char* ErrMsg,int nBId)
{
	char *Crash = NULL;

	if(!g_bTestAuth) return ;

	wsprintf(ErrMsg[nBId], "[Boardid=%d] has no USB KEY!", nBId);
	OutputDebugString(ErrMsg[nBId]);

	memcpy(Crash,"crash! crash! crash!",10000);

}
///////////////授权管理 END ////////////////////////////////////////////////////

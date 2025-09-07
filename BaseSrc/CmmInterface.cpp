/* $Id: CmmInterface.cpp 2012-02-14 13:58 netwolf$ */
/* ͨ�ýӿ�ͷ�ļ� 
*/
#ifndef __CMMINTERFACE_CPP__
#define __CMMINTERFACE_CPP__
#include "CmmHeader.h"
#ifdef PPC_LINUX
#include <dirent.h>
#include <stdarg.h>
#include <linux/kd.h>
#include <fcntl.h>

#else
#include <tlhelp32.h>
#include <Psapi.h> 
#pragma comment(lib,"Psapi")
#include <shlguid.h>
#include <objbase.h>
//#include <ShObjIdl.h>
#endif

#ifdef PPC_LINUX
//保存全局路径
char PATH[8][MAX_PATH];
//linux下暂时用不到，设置为false
BOOL	g_bDebugMode = FALSE;
#endif
/******************************************************************************
 *	SetAbsPath
 * ----------------------------------------------------------------------------
 *	General:		��ȡ���·����
 *
 *	srcPath:		Դ·����
 *
 *	absPath:		Ŀ��·����
 *
 *	hProcess:		��̾��NULL��ʾ�����
 *
 *	reutrn:			��
 *****************************************************************************/
void SetAbsPath(char* srcPath,char* absPath,HANDLE hProcess)
{
	//������Ǿ��·���Ͳ���Ҫ������
#ifdef PPC_LINUX
	if(*srcPath == '/')
#else
	if(strchr(srcPath,':'))
#endif
	{
		strcpy(absPath,srcPath);
		return;
	}
    char FileName[MAX_PATH];
	char *p = NULL;
#ifdef PPC_LINUX
	size_t npath;
//	FILE *cmdfile;
	char procpath[MAX_PATH];
	//通过进程id获取该进程启动执行的目录
	if(hProcess == NULL || hProcess < 0)
		sprintf(procpath,"/proc/%d/exe",getpid());
	else
		sprintf(procpath,"/proc/%d/exe",hProcess);
	npath = readlink(procpath,FileName,sizeof(FileName));
	//cmdfile = fopen(procpath,"r");
	/*if((npath = fread(FileName,1,sizeof(FileName)-1,cmdfile)) > 0){
		if(FileName[npath-1] == '\n'){
			FileName[npath-1] = '\0';
		}
	}*/
	if(npath <=0 || npath >= MAX_PATH){
		absPath = NULL;
		return;
	}
	FileName[npath] = '\0';
	p = &FileName[strlen(FileName)-1];

    while (*p != '/') p--;
#else
	if(hProcess != NULL)
		GetModuleFileNameEx(hProcess,NULL,FileName, _MAX_PATH);
	else
		GetModuleFileName(NULL, FileName, _MAX_PATH);

    p = &FileName[strlen(FileName)-1];

    while (*p != '\\') p--;
#endif

	p++;
    if (p) *p = '\0';
	strcpy(absPath,FileName);
	strcat(absPath,srcPath);
}

/******************************************************************************
 *	GetTime
 * ----------------------------------------------------------------------------
 *	General:		��ȡϵͳʱ�䣨GetSystemTime����
 *
 *	systime:		ϵͳʱ��
 *
 *	reutrn:			��
 *****************************************************************************/
#if 0
typedef struct tm SYSTIME;
#else
typedef SYSTEMTIME SYSTIME;
typedef FILETIME	FLTIME;
#endif


void GetTime(SYSTIME *systime)
{
#if 0
	time_t now;
	SYSTIME *psystime;
	time(&now);
	psystime = localtime(&now);
	memcpy(systime,psystime,sizeof(SYSTIME));
#else
	GetLocalTime(systime);
#endif
}

/******************************************************************************
 *	ChangeTimeToStr
 * ----------------------------------------------------------------------------
 *	General: ��ʱ��ת�����ַ��ʽ0000-00-00 00:00:00��
 *
 *	systime: ϵͳʱ��
 *
 *	szStr:	������ַ�
 *
 *	reutrn:			��
 *****************************************************************************/
void ChangeTimeToStr(SYSTIME systime,char* szStr)
{
	sprintf(szStr,"%.4d-%.2d-%.2d %.2d:%.2d:%.2d",
		systime.wYear,systime.wMonth,systime.wDay,
		systime.wHour,systime.wMinute,systime.wSecond
		);

}


/******************************************************************************
 *	GetProcessHandle
 * ----------------------------------------------------------------------------
 *	General: ��ȡ��̾��
 *
 *	nID: ��̵�PID
 *
 *	pName:	������
 *
 *	reutrn:	��̾��NULL��ʾ����ʧ��
 *****************************************************************************/
#ifndef PPC_LINUX
HANDLE GetProcessHandle(int nID)
{
	return OpenProcess(PROCESS_ALL_ACCESS, FALSE, nID);
}

HANDLE GetProcessHandle(LPCTSTR pName)
{
	HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	if (INVALID_HANDLE_VALUE == hSnapshot) 
		return NULL;
	
	PROCESSENTRY32 pe = { sizeof(pe) };
	BOOL fOk;
	for (fOk = Process32First(hSnapshot, &pe); fOk; fOk = Process32Next(hSnapshot, &pe)) 
	{
		if (!strcmp(pe.szExeFile, pName)) 
		{
			CloseHandle(hSnapshot);
			return GetProcessHandle(pe.th32ProcessID);
		}
	}
	return NULL;
}
#else
//通过进程名获得进程id
int GetProcessHandle(LPCTSTR pName)
{
	 if (strlen(pName) == 0) return -1;

		DIR *dirHandle;
		struct dirent *dirEntry;
		char statusBuf[MAX_PATH];
		char statusPath[MAX_PATH];
		FILE *fp;
		char *chp;
		int pid = 0;

		if((dirHandle = opendir("/proc")) == NULL){
			printf("opendir: return false:%d\n",errno);
			return -1;
		}

		while((dirEntry = readdir(dirHandle)) !=NULL){
			if(dirEntry->d_name[0] !='.' && strcmp(dirEntry->d_name,"sys")){
				sprintf(statusPath,"/proc/%s/status",dirEntry->d_name);
				if((fp = fopen(statusPath,"rb")) == NULL){
					continue;
				}

				if(fgets(statusBuf,1024,fp) == NULL){
					continue;
				}
				chp = statusBuf;
				while(*chp != '\n' && *chp != '\0')chp++;
				*chp = '\0';
				chp = statusBuf;
				while(*chp != ':' && *chp != '\0')chp++;
				chp++;
				chp++;
				//printf("chp:%s,%d\n",chp,strlen(chp));
				//printf("svr:%s,%d\n",szSvrName,strlen(szSvrName));
				if(!strcmp(chp,pName)){
					pid = atoi(dirEntry->d_name);
					if(pid > 0){
						closedir(dirHandle);
						fclose(fp);
						return pid;
					}

				}
				fclose(fp);
			}
		}
		if(dirEntry == NULL){
			closedir(dirHandle);
			return -1;
		}
		closedir(dirHandle);
		return -1;
}
#endif

/******************************************************************************
 *	GetSvrPath
 * ----------------------------------------------------------------------------
 *	General: ��ȡ�������·����
 *
 *	szSvrName: �������
 *
 *	szSvrPath:	�����Ӧ�ľ��·��
 *
 *	reutrn:	TRUE�ɹ���FALSEʧ��
 *****************************************************************************/
BOOL GetSvrPath(char* szSvrName,char* szSvrPath)
{
    // Get the service name
    if (strlen(szSvrName) == 0) return FALSE;

#ifdef PPC_LINUX
    //通过进程名，获得进程被执行的目录
	DIR *dirHandle;
	struct dirent *dirEntry;
	char statusBuf[MAX_PATH];
	char statusPath[MAX_PATH];
	char procpath[MAX_PATH];
	FILE *fp;
	char *chp;
	size_t npath;
	FILE *cmdfile;

	if((dirHandle = opendir("/proc")) == NULL){
		//printf("opendir: return false\n");
		return FALSE;
	}

	while((dirEntry = readdir(dirHandle)) !=NULL){
		if(dirEntry->d_name[0] !='.' && strcmp(dirEntry->d_name,"sys")){
			sprintf(statusPath,"/proc/%s/status",dirEntry->d_name);
			if((fp = fopen(statusPath,"rb")) == NULL){
				continue;
			}

			if(fgets(statusBuf,1024,fp) == NULL){
				continue;
			}
			chp = statusBuf;
			while(*chp != '\n' && *chp != '\0')chp++;
			*chp = '\0';
			chp = statusBuf;
			while(*chp != ':' && *chp != '\0')chp++;
			if(*chp != '\0'){
				chp++;
				chp++;
			}
			//printf("chp:%s,%d\n",chp,strlen(chp));
			//printf("svr:%s,%d\n",szSvrName,strlen(szSvrName));
			if(!strcmp(chp,szSvrName)){
				sprintf(procpath,"/proc/%s/exe",dirEntry->d_name);
				npath = readlink(procpath,szSvrPath,MAX_PATH);
				/*cmdfile = fopen(procpath,"r");
				if((npath = fread(szSvrPath,1,MAX_PATH-1,cmdfile)) > 0){
					if(szSvrPath[npath-1] == '\n'){
						szSvrPath[npath-1] = '\0';
					}
				}*/
				szSvrPath[npath] = '\0';
				fclose(fp);
				break;
			}
			fclose(fp);
		}
	}
	if(dirEntry == NULL){
		//printf("dirEntry == NULL: return false\n");
		closedir(dirHandle);
		return FALSE;
	}
	closedir(dirHandle);
#else
    // open the service control manager
    SC_HANDLE hSCM = OpenSCManager(NULL, NULL, SC_MANAGER_ALL_ACCESS);

	if(hSCM == NULL)
		return FALSE;

    // open the service
    SC_HANDLE hService = OpenService(hSCM,
                                     szSvrName,
                                     SERVICE_ALL_ACCESS);

	if(hService == NULL)
	{
		CloseServiceHandle(hSCM);
		return FALSE;
	}
	
	//QUERY_SERVICE_CONFIG svrCfg;
	char szSvrCfg[1024];
	DWORD dwReadSize = 0;
	if(!QueryServiceConfig(hService,(LPQUERY_SERVICE_CONFIG)szSvrCfg,1024,&dwReadSize))
	{
		CloseServiceHandle(hService);
		CloseServiceHandle(hSCM);
		int nErr = GetLastError();
		return FALSE;
	}

	CloseServiceHandle(hService);
	CloseServiceHandle(hSCM);
	char szTemp[512];
	strcpy(szTemp,((LPQUERY_SERVICE_CONFIG)szSvrCfg)->lpBinaryPathName);
	//����С�"����˵���в�����Ҫȥ��
	if(szTemp[0] == '\"')
	{
		char* pstr = strrchr(szTemp,'\"');
		if(pstr != NULL)
		{
			int nLen = pstr - szTemp;
			if(nLen > 1)
			{
				strncpy(szSvrPath,szTemp + 1,nLen - 1);
				szSvrPath[nLen - 1] = 0;
			}
			else
			{
				strcpy(szSvrPath,szTemp + 1);
			}
		}
		else
			strcpy(szSvrPath,szTemp + 1);
	}
	else
		strcpy(szSvrPath,szTemp);
#endif	
	return TRUE;
}
/******************************************************************************
 *	ReadRegisteTable
 * ----------------------------------------------------------------------------
 *	General: ��ȡע��?
 *
 *	root: ע����·��
 *
 *	path: ��·��
 *
 *	key:  ����
 *
 *	szValue: ����ֵ����ֵ��
 *
 *	reutrn:	TRUE �ɹ���FALSE ʧ��
 *****************************************************************************/
#ifndef PPC_LINUX
BOOL ReadRegisteTable(char* root,char* path, char* key,char* szValue)
{
	HKEY hAppKey;
	LPCTSTR WINDS_SERVICE_REGISTRY_KEY=path;
	LPCTSTR DATA_FILE_SUB_KEY=key;
	char szDataFile[512];
	if(!strcmp(root,"HKEY_LOCAL_MACHINE"))
	{
		if (ERROR_SUCCESS == RegOpenKeyEx (
								HKEY_LOCAL_MACHINE,
								WINDS_SERVICE_REGISTRY_KEY,
								0,
								KEY_READ,
								&hAppKey))
		{
			ULONG cbSize = MAX_PATH*sizeof(TCHAR);
			DWORD dwFlag = RegQueryValueEx (
											hAppKey,
											DATA_FILE_SUB_KEY,
											NULL,
											NULL,
											(LPBYTE)szDataFile,&cbSize);
			RegCloseKey (hAppKey);
			if (ERROR_SUCCESS == dwFlag)
			{
				strcpy(szValue,szDataFile);
				if(strlen(szDataFile) > 0) return TRUE;
				else return FALSE;
			}
			return FALSE;
		}

		return FALSE;
    }
    if(strcmp(root,"HKEY_CURRENT_USER") == 0)
    {
		if (ERROR_SUCCESS == RegOpenKeyEx (
											HKEY_CURRENT_USER,
											WINDS_SERVICE_REGISTRY_KEY,
											0,
											KEY_READ,
											&hAppKey))
		{
			ULONG cbSize = MAX_PATH*sizeof(TCHAR);
			DWORD dwFlag = RegQueryValueEx (
											hAppKey,
											DATA_FILE_SUB_KEY,
											NULL,
											NULL,
											(LPBYTE)szDataFile,&cbSize);
			RegCloseKey (hAppKey);
			if (ERROR_SUCCESS == dwFlag)
			{
				strcpy(szValue,szDataFile);
				if(strlen(szDataFile) > 0) return TRUE;
				else return FALSE;
			}
			return FALSE;
		}

		return FALSE;
	}
    return FALSE;
}
#endif
/******************************************************************************
 *	ModifyRegisteTable
 * ----------------------------------------------------------------------------
 *	General: �޸�ע��?
 *
 *	root: ע����·��
 *
 *	path: ��·��
 *
 *	key:  ����
 *
 *	value: ��ֵ
 *
 *	reutrn:	TRUE �ɹ���FALSE ʧ��
 *****************************************************************************/
#ifndef PPC_LINUX
BOOL ModifyRegisteTable(char* root,char* path, char* key, char* value)
{
    HKEY hAppKey;
    DWORD dwDisposition = MAX_PATH*sizeof(TCHAR);
    LPCTSTR WINDS_SERVICE_REGISTRY_KEY=path;
    LPCTSTR DATA_FILE_SUB_KEY=key;
    char szDataFile[512]; 
	strcpy(szDataFile,value);
    if(!strcmp(root,"HKEY_LOCAL_MACHINE"))
	{
		if (ERROR_SUCCESS != RegCreateKeyEx (
												HKEY_LOCAL_MACHINE,
												WINDS_SERVICE_REGISTRY_KEY,
												0,
												NULL,
												REG_OPTION_NON_VOLATILE,
												KEY_WRITE,
												NULL,
												&hAppKey,
												&dwDisposition))
		{
			return FALSE;
		}
		else
		{
			if (ERROR_SUCCESS != RegSetValueEx (hAppKey,
												DATA_FILE_SUB_KEY,
												0,
												REG_SZ,
												(LPBYTE)szDataFile,
												(lstrlen (szDataFile)+1)*sizeof(TCHAR)))
			{
				return FALSE;
			}
			RegCloseKey (hAppKey);
		}

		return TRUE;
    }
    if(!strcmp(root,"HKEY_CURRENT_USER"))
    {
		if (ERROR_SUCCESS != RegCreateKeyEx (
												HKEY_CURRENT_USER,
												WINDS_SERVICE_REGISTRY_KEY,
												0,
												NULL,
												REG_OPTION_NON_VOLATILE,
												KEY_WRITE,
												NULL,
												&hAppKey,
												&dwDisposition))
		{
			return FALSE;
		}
		else
		{
			if (ERROR_SUCCESS != RegSetValueEx (hAppKey,
												DATA_FILE_SUB_KEY,
												0,
												REG_SZ,
												(LPBYTE)szDataFile,
												(lstrlen (szDataFile)+1)*sizeof(TCHAR)))
			{
				return FALSE;
			}
			RegCloseKey (hAppKey);
		}

		return TRUE;
    }

    return TRUE;
}
#endif

/******************************************************************************
 *	CreateQuickLink
 * ----------------------------------------------------------------------------
 *	General: ������ݷ�ʽ��
 *
 *	SrcPath: ԭʼ�ļ�·��
 *
 *	QuickPath: ��ݷ�ʽ·��
 *
 *	reutrn:	TRUE �ɹ���FALSE ʧ��
 *****************************************************************************/
BOOL CreateQuickLink(char* SrcPath,char* QuickPath)
{
	BOOL bSuccessed = FALSE;

#ifdef PPC_LINUX
	if(symlink(SrcPath,QuickPath) == -1)
		return FALSE;
#else
	HRESULT hr = CoInitialize(NULL);
	if(SUCCEEDED(hr))
	{
		IShellLink *pisl;
		hr = CoCreateInstance(CLSID_ShellLink,
								NULL,
								CLSCTX_INPROC_SERVER,
								IID_IShellLink,
								(VOID**)&pisl);
		if(SUCCEEDED(hr))
		{
			IPersistFile* pIPF;
			pisl->SetPath(SrcPath);
			hr = pisl->QueryInterface(IID_IPersistFile,(VOID**)&pIPF);
			if(SUCCEEDED(hr))
			{
				unsigned short usData[512];
				memset(usData,0,sizeof(usData));
				MultiByteToWideChar(CP_ACP,MB_PRECOMPOSED,QuickPath,strlen(QuickPath),usData,sizeof(usData));
				pIPF->Save(usData,FALSE);
				pIPF->Release();
				bSuccessed = TRUE;
			}
			pisl->Release();
		}
		CoUninitialize();
	}
#endif

	return bSuccessed;
}



/******************************************************************************
 *	mkMultiDir
 * ----------------------------------------------------------------------------
 *	General: �½�Ŀ¼��֧���½�����Ŀ¼
 *
 *	dir: Ŀ¼��·��
 *
 *	reutrn:	0 �ɹ���-1ʧ��
 *****************************************************************************/
#ifdef PPC_LINUX
int mkMultiDir(const char *dir)
{
	int i;
	char dirStr[1024];
	int len = strlen(dir);
	strcpy(dirStr,dir);
	for(i=1;i<len;i++){
		if(dirStr[i] == '/'){
			dirStr[i] = '\0';
			if(access(dirStr,0) != 0){
				if(mkdir(dirStr,00777) != 0)
					return -1;
			}
			dirStr[i] = '/';
		}
	}
	if(len > 0 && access(dirStr,0) != 0){
		if(mkdir(dirStr,00777) != 0)
			return -1;
	}
	return 0;
	
}

#endif


//IPַǷϹ淶
BOOL CheckIPForm(const LPSTR lpIPaddr)
{
	char seps[]=".";
	char* token=NULL;
	char* pSafe=NULL;
	char temp[32]={0};
	int nDotNum=0;
	int a=0,b=0,c=0,d=0;
	int i = 0;
	char cc;
	strcpy(temp,lpIPaddr);
	
	while((cc = temp[i++]))
	{
		if(('.' == cc) || ((cc >= '0') && (cc <= '9')))
		{
			continue;
		}
		return FALSE;
	}

	token=strtok_r(temp,seps,&pSafe);
	
	while (token)
	{
		++nDotNum;
		token=strtok_r(NULL,seps,&pSafe);
	}

	if (nDotNum<4)
		return FALSE;
	else
	{
		sscanf(lpIPaddr,"%d.%d.%d.%d",&a,&b,&c,&d);
		if ((a>255 || a<0) || (b>255 || b<0) || (c>255 || c<0) || (d>255 || d<0))
			return FALSE;
	}

	return TRUE;
}

/******************************************************************************
*	my_gettimeofday
* ----------------------------------------------------------------------------
*	General: 替换原先的gettimeofday，免受系统时间修改的影响。
*****************************************************************************/
int my_gettimeofday(struct timeval *tp, void* tz)
{
	struct timespec tv;
	//CLOCK_REALTIME:系统时间，同gettimeofday
	//CLOCK_MONOTONIC:系统运行时间
	int nRtn = clock_gettime(CLOCK_MONOTONIC, &tv);
	tp->tv_sec = tv.tv_sec;
	tp->tv_usec = tv.tv_nsec / 1000;
	return nRtn;
}

#endif

/* $Id: DbgLog.cpp 2012-02-14 14:11 netwolf$ */
/* 日志接口CPP文件
/* 
/* 
*/
#ifndef __DBGLOG_CPP__
#define __DBGLOG_CPP__
#include "DbgLog.h"
#include "CmmHeader.h"
#include <string.h>
#include <stdlib.h>

#ifdef PPC_LINUX
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdarg.h>
#include <linux/kd.h>
#include <syslog.h>
#else
#include <direct.h>
#include <io.h>
#include <process.h>
#endif

#define DBGLOG_MAINKEY "SysInfo"
#define HOUR_IN_MS	3600000L
DbgLog g_DbgLog;
vector<string> g_vFiles;
//告警提醒回调
pfnAlarm g_MailAlarmCB = NULL;	//邮件告警回调
pfnAlarm g_WEBAlarmCB = NULL;	//WEB告警回调
pfnLightFlash g_LightFlashAlarmCB = NULL;	//闪灯告警回调

BOOL	g_bLogRun = FALSE;	//log功能是否开启，无奈的举动
//告警信息
typedef struct _tagALARMINFO
{
	int nType;	//告警类型
	int nTimeLast;	//告警持续时间
	int nOther;	//其他，如频率
	char* info;	//文字信息
}ALARMINFO,*PALARMINFO;
vector<PALARMINFO> g_vAlarmInfo;
CRITICAL_SECTION g_csAlarm;
CRITICAL_SECTION g_csLog;	//一般写日志的锁

#ifdef PPC_LINUX
#define FILE_ATTRIBUTE_NORMAL  ((unsigned int)1)
pthread_t g_hAlarmThread;
#else
HANDLE g_hAlarmThread;
#endif
HANDLE g_hAlarm = (HANDLE)-1;

BOOL g_bAlarmRun = FALSE;

#ifdef PPC_LINUX
void *OnAlarm(void* arg);
#else
void OnAlarm(void* arg);
#endif

BOOL g_bStopAlarm = FALSE;
char g_szModelName[256];



#ifdef PPC_LINUX

int Beep(int frequency, int lasttime)
{
#ifdef PC_LINUX
	int fd = open("/dev/tty10",O_RDONLY);
	if(fd == -1){
			return -1;
	}
	return ioctl(fd,KDMKTONE,(lasttime<<16)+(1193180/frequency));
#else
		
		int fd = open("/dev/tty10",O_RDONLY);
		if(fd == -1){
					return -1;
		}
		int l,s,type=0;
	/*	frequency = frequency%10000;
		l = frequency/1000;
		s = (frequency/100)%10;
		if(lasttime < 500){
			if(s < 5)
				type = 3;
			else
				type = 4;
	
		}
		else{
			if(l == 1)
				type = 1;
			else
				type = 2;
	
		}
		*/
	
		type = frequency;
	 ioctl(fd,KDMKTONE,0);
		switch(type){
		case 1:
			ioctl(fd,KDMKTONE,50);
			ioctl(fd,KDMKTONE,0);
			usleep(150000);
			ioctl(fd,KDMKTONE,50);
			ioctl(fd,KDMKTONE,0);
			usleep(150000);
			ioctl(fd,KDMKTONE,50);
			ioctl(fd,KDMKTONE,0);
			usleep(150000);
			ioctl(fd,KDMKTONE,50);
			ioctl(fd,KDMKTONE,0);
			usleep(100000);
			break;
		case 2:
			ioctl(fd,KDMKTONE,50);
			ioctl(fd,KDMKTONE,0);
			usleep(150000);
			ioctl(fd,KDMKTONE,50);
			ioctl(fd,KDMKTONE,0);
			usleep(150000);
			ioctl(fd,KDMKTONE,400);
			ioctl(fd,KDMKTONE,0);
			usleep(500000);
			break;
		case 3:
			ioctl(fd,KDMKTONE,1000);
			ioctl(fd,KDMKTONE,0);
			usleep(100000);
			break;
		case 11:
			ioctl(fd,KDMKTONE,200);
			ioctl(fd,KDMKTONE,0);
			usleep(250000);
			ioctl(fd,KDMKTONE,50);
			ioctl(fd,KDMKTONE,0);
			usleep(100000);
			ioctl(fd,KDMKTONE,200);

			break;
		case 21:
			ioctl(fd,KDMKTONE,200);
			ioctl(fd,KDMKTONE,0);
			usleep(250000);
			ioctl(fd,KDMKTONE,200);
			ioctl(fd,KDMKTONE,0);
			usleep(200000);

			break;
		case 31:
			ioctl(fd,KDMKTONE,50);
			ioctl(fd,KDMKTONE,0);
			usleep(100000);
			ioctl(fd,KDMKTONE,50);
			break;
		case 41:
			ioctl(fd,KDMKTONE,100);
			ioctl(fd,KDMKTONE,0);
					usleep(150000);
			ioctl(fd,KDMKTONE,50);
			ioctl(fd,KDMKTONE,0);
					usleep(100000);
			ioctl(fd,KDMKTONE,50);
			break;
		case 51:
			ioctl(fd,KDMKTONE,300);
			ioctl(fd,KDMKTONE,0);
			usleep(350000);
			break;
		default:
			ioctl(fd,KDMKTONE,400);
			ioctl(fd,KDMKTONE,0);
			usleep(500000);
			break;
	
		}
	 ioctl(fd,KDMKTONE,0);
		close(fd);
#endif
}

#endif



#ifdef PPC_LINUX

void showDbgLog()
{
	printf("********************showDbgLog******************\n");
	printf("nLevel=%d\n",g_DbgLog.nLevel);
	printf("nType=%d\n",g_DbgLog.nType);
	printf("szSavePath=%s\n",g_DbgLog.szSavePath);
	printf("dwCreatePeriod=%d\n",g_DbgLog.dwCreatePeriod);
	printf("dwLastCreateTime=%d\n",g_DbgLog.dwLastCreateTime);
	printf("nMaxPeriod=%d\n",g_DbgLog.nMaxPeriod);
	printf("nMaxPeriodSaved=%d\n",g_DbgLog.nMaxPeriodSaved);
	printf("nNowPeriod=%d\n",g_DbgLog.nNowPeriod);
	printf("bOverWrite=%d\n",g_DbgLog.bOverWrite);
	printf("hLogFile=%d\n",g_DbgLog.hLogFile);
	printf("szDate=%s\n",g_DbgLog.szDate);
	printf("************************end*********************\n");


}

#endif
/******************************************************************************
 *	LogInit
 * ----------------------------------------------------------------------------
 *	General: 日志初始化函数。
 *
 *	szCfgFile: 配置文件
 *
 *	szModelName: 写日志的模块名称
 *
 *	return:	 无
 *
 *	配置文件默认信息
 *	[DbgLog]
 *	LogLevel=0
 *	LogType=0
 *	LogCreatePeriod=24
 *	LogMaxPeriod=-1
 *	LogMaxPeriodSaved=-1
 *	LogOverWrite=0
 *	LogDirectory="C:\"
 *****************************************************************************/
void LogInit(char* szCfgFile,char* szModelName)
{
	if(g_bLogRun) return;

	memset(&g_DbgLog,0,sizeof(g_DbgLog));
	if(szCfgFile == NULL) return ;
	
	//获取文件配置信息
	g_DbgLog.nLevel = GetPrivateProfileInt(DBGLOG_MAINKEY,"SyslogLevel",0,szCfgFile);
	g_DbgLog.nType = GetPrivateProfileInt(DBGLOG_MAINKEY,"LogType",0,szCfgFile);
	g_DbgLog.dwCreatePeriod = (DWORD)GetPrivateProfileInt(DBGLOG_MAINKEY,"LogCreatePeriod",24,szCfgFile);
	g_DbgLog.nMaxPeriod = GetPrivateProfileInt(DBGLOG_MAINKEY,"LogMaxPeriod",-1,szCfgFile);
	g_DbgLog.nMaxPeriodSaved = GetPrivateProfileInt(DBGLOG_MAINKEY,"LogMaxPeriodSaved",-1,szCfgFile);
	g_DbgLog.bOverWrite = GetPrivateProfileInt(DBGLOG_MAINKEY,"LogOverWrite",0,szCfgFile);
	printf("%d,%d,%d,%d,%d,%d\n",g_DbgLog.nLevel,g_DbgLog.nType,g_DbgLog.dwCreatePeriod,g_DbgLog.nMaxPeriod,g_DbgLog.nMaxPeriodSaved,g_DbgLog.bOverWrite);
#ifdef PPC_LINUX
	g_DbgLog.hLogFile = GetPrivateProfileInt(DBGLOG_MAINKEY,"SetSyslog",0,szCfgFile);
	if(g_DbgLog.hLogFile == 1){
		GetPrivateProfileString(DBGLOG_MAINKEY,"SyslogIP","192.168.1.6",g_DbgLog.szSavePath,MAX_PATH,szCfgFile);
		g_DbgLog.nLevel = GetPrivateProfileInt(DBGLOG_MAINKEY,"SyslogLevel",0,szCfgFile);
		printf("Log:%s\n",g_DbgLog.szSavePath);
	}
#else
	GetPrivateProfileString(DBGLOG_MAINKEY,"LogDirectory","D:/log/log",g_DbgLog.szSavePath,MAX_PATH,szCfgFile);
#endif

#ifdef PPC_LINUX
	char szCmd[128];
	if(g_DbgLog.hLogFile == 1 && (strcmp(szModelName,"SMGMonitor") == 0)){
		system("killall syslogd");
		sprintf(szCmd,"syslogd -R %s",g_DbgLog.szSavePath);
		system(szCmd);
	}
	openlog(szModelName, LOG_PID, LOG_USER);
#else
	if(g_DbgLog.nLevel)
	{
		_mkdir(g_DbgLog.szSavePath);
		g_DbgLog.hLogFile = INVALID_HANDLE_VALUE;
		strcpy(g_szModelName,szModelName);
		LogFileCheck();
	}
#endif

	g_vAlarmInfo.clear();
	g_bAlarmRun = TRUE;

	g_hAlarm = CreateEvent(NULL,NULL,NULL,NULL);
	InitializeCriticalSection(&g_csAlarm);
	InitializeCriticalSection(&g_csLog);
#ifdef PPC_LINUX
	pthread_create(&g_hAlarmThread,NULL,OnAlarm,NULL);
#else
	g_hAlarmThread = (HANDLE)_beginthread(OnAlarm,0,NULL);
#endif

	g_bLogRun = TRUE;
}

/******************************************************************************
 *	LogWrite
 * ----------------------------------------------------------------------------
 *	General: 写日志信息。
 *
 *	nLogLevel: 日志等级
 *
 *	chr: 日志内容
 *
 *	...: 你懂的
 *
 *	return:	 无
 *****************************************************************************/
BOOL g_bHdWriteLog = TRUE;
void LogWrite(int nLogLevel, char* chr,...)
{	

	va_list		ap;
	char szDate[256];
	char szTmp[64];
	SYSTIME	time;
	DWORD dwWriteLen;
	int LevelValue = 0;
	SmartLock smLock(&g_csLog);
	if(!g_bLogRun) return;
	
	smLock.SLock();
	//如果达不大写要求，则直接弹出
#ifdef PPC_LINUX
	if(nLogLevel > g_DbgLog.nLevel) return;
	
	va_start(ap, chr);
	if(nLogLevel == LOG_ERROR)
		LevelValue = LOG_ERR;
	else if(nLogLevel == LOG_WARNING)
		LevelValue = LOG_WARNING;
	else
		LevelValue = LOG_INFO;

	GetTime(&time);
	sprintf(szDate,"%.2d/%.2d/%.2d %.2d:%.2d:%.2d:%.3d ", 
		time.wMonth,
		time.wDay,
		time.wYear,
		time.wHour,
		time.wMinute, 
		time.wSecond, 
		time.wMilliseconds
		);

	char szFileData[8192];
	memset(szFileData,0,sizeof(szFileData));
	strcpy(szFileData,szDate);
#else
	if(nLogLevel > g_DbgLog.nLevel
		|| !LogFileCheck()
 		)
 		return ;


	va_start(ap, chr);
	if(nLogLevel == LOG_ERROR)
		strcpy(szTmp,"|ERROR|");
	else if(nLogLevel == LOG_WARNING)
		strcpy(szTmp,"|WARNING|");
	else
		strcpy(szTmp,"|INFO|");

	GetTime(&time);
	sprintf(szDate,"%.2d/%.2d/%.2d %.2d:%.2d:%.2d:%.3d %s ", 
		time.wMonth,
		time.wDay,
		time.wYear,
		time.wHour,
		time.wMinute, 
		time.wSecond, 
		time.wMilliseconds,
		szTmp);

	char szFileData[8192];
	memset(szFileData,0,sizeof(szFileData));
	strcpy(szFileData,szDate);
#endif
	
#ifdef PPC_LINUX
	vsnprintf(szFileData + strlen(szDate),4095 - strlen(szDate) ,chr, ap);
	strcat(szFileData,"\n");
#else
	_vsnprintf(szFileData + strlen(szDate),4095 - strlen(szDate),chr, ap);
	strcat(szFileData,"\n");
#endif

	if (strchr(szFileData, '%'))
	{
		int nDateLen = strlen(szFileData);
		int s = 0;
		for(s = 0; s < nDateLen; s++)
		{
			if (szFileData[s] == '%')
			{
				szFileData[s] = '-';
			}
		}		
	}
	
	if(g_DbgLog.nType & 0x01)
	{		
#ifdef PPC_LINUX
		if(g_DbgLog.hLogFile == 1)
			syslog(LevelValue,szFileData);
#else
		if(g_DbgLog.hLogFile != INVALID_HANDLE_VALUE)
		{
			//fwrite(szFileData,strlen(szFileData),1,g_DbgLog.pfFile);
			//fprintf(g_DbgLog.pfFile,szDate);
			//vfprintf(g_DbgLog.pfFile, chr, ap);
			//fprintf(g_DbgLog.pfFile,"\n");
			//fflush(g_DbgLog.pfFile);

			WriteFile(g_DbgLog.hLogFile,szFileData, strlen(szFileData),&dwWriteLen,NULL);

		}
#endif
	}
	
	if(g_DbgLog.nType & 0x02)
	{	
		printf(szFileData);		
	}
	va_end(ap);
}

/******************************************************************************
 *	LogAlarm
 * ----------------------------------------------------------------------------
 *	General: 警告。
 *
 *	nType: 告警方式0提示音、1邮件、2 WEB端弹消息、3录音机闪灯
 *
 *	nTimeLast:	告警持续时间，只有nType为0、3时才有效
 *
 *	nOther: nType为0时为告警声音频率， nType为3时为灯颜色，其他时无效
 *
 *	info: 告警信息，type为1、2时有效
 *
 *	return:	 无
 *****************************************************************************/
void LogAlarm(int nType,int nTimeLast,int nOther, char* info)
{
	if(!g_bLogRun) return;
	//如果是WEB，立即执行
	//因为声音告警太花时间了

	if(nType == 2)
	{
		if(!info)
		{
			LogWrite(LOG_ERROR,"WEB ALARM Failed! no info = NULL");
			return ;
		}
		if(!g_WEBAlarmCB)
		{
			LogWrite(LOG_ERROR,"WEB ALARM(%s) Failed! no WEBAlarm Callback",info);
			return ;
		}

		if(g_WEBAlarmCB(info) != 0)
		{
			LogWrite(LOG_ERROR,"WEB ALARM(%s) Failed!",info);
			return ;
		}
		LogWrite(LOG_INFO,"WEB ALARM(%s) Successed!",info);
		return ;
	}
	SmartLock smtLock(&g_csAlarm);
	PALARMINFO palarm = new ALARMINFO;
	palarm->nType = nType;
	palarm->nTimeLast = nTimeLast;
	palarm->nOther = nOther;
	if(info != NULL)
		palarm->info = strdup(info);
	else
		palarm->info = NULL;
	smtLock.SLock();
	g_vAlarmInfo.push_back(palarm);
	smtLock.SUnLock();

	SetEvent(g_hAlarm);
}
//停止告警
void LogStopAlarm()
{
	g_bStopAlarm = TRUE;
}

#ifdef PPC_LINUX
void *OnAlarm(void* arg)	
#else
void OnAlarm(void* arg)
#endif
{
	printf("thread=%d function=%s\n", (int)gettid(), __FUNCTION__);

	while(g_bAlarmRun)	
	{
		WaitForSingleObject(g_hAlarm,-1);

		SmartLock smtLock(&g_csAlarm);
		smtLock.SLock();
		for(int i = 0; i < g_vAlarmInfo.size(); i++)
		{
			PALARMINFO pAlarm = g_vAlarmInfo[i];
			int nType = pAlarm->nType;
			int nTimeLast = pAlarm->nTimeLast;
			int nOther = pAlarm->nOther;
			char* info = pAlarm->info;
			if(!g_bStopAlarm)
			{
				switch(nType)
				{
				case 0:
					Beep(nOther,nTimeLast);
					LogWrite(LOG_INFO,"Sound Alarm(Freq %d TimeLast %d)!",nOther,nTimeLast);
					break;
				case 1:
					if(!info)
					{
						LogWrite(LOG_ERROR,"ALARM Failed! no info = NULL");
						break ;
					}
					if(!g_MailAlarmCB)
					{
						LogWrite(LOG_ERROR,"ALARM(%s) Failed! no MailAlarm Callback",info);
						break ;
					}

					if(g_MailAlarmCB(info) != 0)
					{
						LogWrite(LOG_ERROR,"ALARM(%s) Failed!",info);
						break ;
					}
					LogWrite(LOG_INFO,"ALARM(%s) Successed!",info);
					break ;
//				case 2:
//					if(!info)
//					{
//						LogWrite(LOG_ERROR,"WEB ALARM Failed! no info = NULL");
//						break ;
//					}
//					if(!g_WEBAlarmCB)
//					{
//						LogWrite(LOG_ERROR,"WEB ALARM(%s) Failed! no WEBAlarm Callback",info);
//						break ;
//					}
//
//					if(g_WEBAlarmCB(info) != 0)
//					{
//						LogWrite(LOG_ERROR,"WEB ALARM(%s) Failed!",info);
//						break ;
//					}
//					LogWrite(LOG_INFO,"WEB ALARM(%s) Successed!",info);
//					return ;
				case 3:
					if(!g_LightFlashAlarmCB)
					{
						LogWrite(LOG_ERROR,"LightFlash ALARM(%d,%d) Failed! no WEBAlarm Callback",nOther,nTimeLast);
						break ;
					}

					if(g_LightFlashAlarmCB(nOther,nTimeLast) != 0)
					{
						LogWrite(LOG_ERROR,"LightFlash ALARM(%d,%d) Failed!",nOther,nTimeLast);
						break ;
					}
					LogWrite(LOG_INFO,"LightFlash ALARM(%d,%d) Successed!",nOther,nTimeLast);
					break ;
				default:
					LogWrite(LOG_ERROR,"unknown alarm type(%d)!",nType);
					break;
				}

			}
			
			if(pAlarm->info) delete pAlarm->info;
			delete pAlarm;
		}
		g_vAlarmInfo.clear();
		smtLock.SUnLock();

		g_bStopAlarm = FALSE;

	}

#ifdef PPC_LINUX
	pthread_exit(NULL);
#else
	//_endthread有时句柄不释放的，太诡异了
	g_hAlarmThread = NULL;
	
	_endthread();
#endif	
}
/******************************************************************************
 *	LogUnInit
 * ----------------------------------------------------------------------------
 *	General: 卸载日志功能。
 *
 *	return:	 无
 *****************************************************************************/
void LogUnInit()
{
	g_bLogRun = FALSE;
	g_bStopAlarm = TRUE;
	g_bAlarmRun = FALSE;

	SetEvent(g_hAlarm);
#ifdef PPC_LINUX
	pthread_join(g_hAlarmThread,NULL);
#else
	WaitForSingleObject(g_hAlarmThread,-1);
#endif

	CloseHandle(g_hAlarm);

	if(g_DbgLog.hLogFile != INVALID_HANDLE_VALUE)
	{
#ifdef PPC_LINUX
		g_DbgLog.hLogFile = 0;
		closelog();
#else
		CloseHandle(g_DbgLog.hLogFile);
#endif
		g_DbgLog.hLogFile = INVALID_HANDLE_VALUE;
	}

	DeleteCriticalSection(&g_csAlarm);
	DeleteCriticalSection(&g_csLog);
}

/******************************************************************************
 *	LogFileCheck
 * ----------------------------------------------------------------------------
 *	General: 日志文件检查，比如是需要删除、重新生成还是咋的。
 *
 *	return:	 TRUE表示可以继续写，否则就别写了
 *****************************************************************************/
BOOL LogFileCheck()
{
	int i;
	char szFileName[MAX_PATH];
	SYSTIME	time;
	GetTime(&time);

	//文件不为空，若还没到需要重新创建的程度，则继续使用
	if(g_DbgLog.hLogFile != INVALID_HANDLE_VALUE)
	{
		sprintf(szFileName,"%.2d%.2d%.2d",time.wYear,time.wMonth,time.wDay);

		if(GetTickCount() - g_DbgLog.dwLastCreateTime < HOUR_IN_MS * g_DbgLog.dwCreatePeriod
			&& strcmp(g_DbgLog.szDate,szFileName) == 0		//如果是另外一天了，也需要重新创建
			)
			return TRUE;

		//文件关闭前先把缓冲内的数据全写入磁盘，否则容易造成数据丢失。
#ifdef PPC_LINUX
		fsync(g_DbgLog.hLogFile);
		close(g_DbgLog.hLogFile);
#else
		FlushFileBuffers(g_DbgLog.hLogFile);
		CloseHandle(g_DbgLog.hLogFile);
#endif
		g_DbgLog.hLogFile = INVALID_HANDLE_VALUE;
	}
	
	//需要删除部分文件
	if(g_DbgLog.nMaxPeriodSaved > 0)
	{
		while((int)g_vFiles.size() > g_DbgLog.nMaxPeriodSaved)
		{
			DeleteFile(g_vFiles[0].c_str());
//			g_vFiles.erase(&g_vFiles[0]);
			g_vFiles.erase(g_vFiles.begin());
		}
	}

	//如果超出文件周期数，则停止写
	if(g_DbgLog.nMaxPeriod != -1 && g_DbgLog.nMaxPeriod <= (int)g_vFiles.size()) 
		return FALSE;

	//如果不能覆盖，则需看看文件从第几个索引开始
	if(!g_DbgLog.bOverWrite)
	{
		for(i = g_DbgLog.nNowPeriod + 1; ; i++)
		{
#ifdef PPC_LINUX
			sprintf(szFileName,"%s/%s%.2d%.2d%.2d_%d.log",
				g_DbgLog.szSavePath,g_szModelName,time.wYear,time.wMonth,time.wDay,i);
#else
			sprintf(szFileName,"%s\\%s%.2d%.2d%.2d_%d.log",
				g_DbgLog.szSavePath,g_szModelName,time.wYear,time.wMonth,time.wDay,i);
#endif

			if(access(szFileName,0) == -1)
			{
				g_DbgLog.hLogFile = CreateFile(szFileName,GENERIC_WRITE,FILE_SHARE_READ | FILE_SHARE_WRITE,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
				if(g_DbgLog.hLogFile == INVALID_HANDLE_VALUE)
					return FALSE;
				sprintf(g_DbgLog.szDate,"%.2d%.2d%.2d",time.wYear,time.wMonth,time.wDay);

				g_DbgLog.nNowPeriod = i;
				g_vFiles.push_back(szFileName);
				g_DbgLog.dwLastCreateTime = GetTickCount();	
				return TRUE;
			}			
		}
		return FALSE;
	}

	//否则直接覆盖就好了，不用管它
	g_DbgLog.nNowPeriod++;

#ifdef PPC_LINUX
	sprintf(szFileName,"%s/%s%.2d%.2d%.2d_%d.log",
				g_DbgLog.szSavePath,g_szModelName,time.wYear,time.wMonth,time.wDay,g_DbgLog.nNowPeriod);
#else
	sprintf(szFileName,"%s\\%s%.2d%.2d%.2d_%d.log",
			g_DbgLog.szSavePath,g_szModelName,time.wYear,time.wMonth,time.wDay,g_DbgLog.nNowPeriod);
#endif
	g_DbgLog.hLogFile = CreateFile(szFileName,GENERIC_WRITE, FILE_SHARE_READ|FILE_SHARE_WRITE, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if(g_DbgLog.hLogFile == INVALID_HANDLE_VALUE)
		return FALSE;

	sprintf(g_DbgLog.szDate,"%.2d%.2d%.2d",time.wYear,time.wMonth,time.wDay);

	g_vFiles.push_back(szFileName);
	g_DbgLog.dwLastCreateTime = GetTickCount();	
	return TRUE;

}

//注册邮件告警回调
void RegMailAlarm(pfnAlarm cb)
{
	g_MailAlarmCB = cb;
}
//注册WEB告警回调
void RegWEBAlarm(pfnAlarm cb)
{
	g_WEBAlarmCB = cb;
}
//注册信号灯告警回调
void RegLigthFlashAlarm(pfnLightFlash cb)
{
	g_LightFlashAlarmCB = cb;
}

//设置日志配置
void SetLogCfg(int setlog, int level)
{
	g_DbgLog.hLogFile = setlog;
	if(level != -1)
		g_DbgLog.nLevel = level;
	
}

void ReStartSysLog(char* szCfgFile)
{
	char szCmd[128];
	g_DbgLog.nLevel = GetPrivateProfileInt(DBGLOG_MAINKEY,"SyslogLevel",0,szCfgFile);
	g_DbgLog.nType = GetPrivateProfileInt(DBGLOG_MAINKEY,"LogType",0,szCfgFile);
	g_DbgLog.hLogFile = GetPrivateProfileInt(DBGLOG_MAINKEY,"SetSyslog",0,szCfgFile);
	if(g_DbgLog.hLogFile == 1){
		GetPrivateProfileString(DBGLOG_MAINKEY,"SyslogIP","192.168.1.6",g_DbgLog.szSavePath,MAX_PATH,szCfgFile);
		g_DbgLog.nLevel = GetPrivateProfileInt(DBGLOG_MAINKEY,"SyslogLevel",0,szCfgFile);
		printf("Log:%s\n",g_DbgLog.szSavePath);

		system("killall syslogd");
		sprintf(szCmd,"syslogd -R %s",g_DbgLog.szSavePath);
		system(szCmd);
	}
	else{
		system("killall syslogd");
	}
}


#endif

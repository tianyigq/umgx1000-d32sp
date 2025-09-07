/* $Id: DbgLog.h 2012-02-14 14:04 netwolf$ *
 * 日志接口头文件
 * 
 * 
**/
#ifndef __DBGLOG_H__
#define __DBGLOG_H__
#include "CmmHeader.h"
#include <vector>
using namespace std;

#ifndef PPC_LINUX
enum
{
	LOG_FATA = 0,
	LOG_ERROR = 1,
	LOG_WARNING = 2,
	LOG_INFO = 3
};
#else
#define LOG_ERROR 3
#define DEG_Print (printf("[%s %s  %s: %u] :\t", __DATE__, __TIME__, __FILE__, __LINE__), printf)
#endif

//日志结构体定义
typedef struct _tagDbgLog
{
	int nLevel;		//日志等级
	int nType;		//显示格式
	char szSavePath[MAX_PATH];	//保存路径
	DWORD dwCreatePeriod;		//创建周期,单位是小时
	DWORD dwLastCreateTime;		//上一次创建的时间
	int nMaxPeriod;				//最大周期数限制,-1为无限制
	int nMaxPeriodSaved;		//最大保留周期数,-1为无限制
	int nNowPeriod;				//当前周期数
	BOOL	bOverWrite;			//是否覆盖原先的文件
	HANDLE	hLogFile;			//日志文件句柄
	char szDate[64];			//日期文件，免得重复去获取
}DbgLog,*PDbgLog;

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
void LogInit(char* szCfgFile,char* szModelName);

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
void LogWrite(int nLogLevel, char* chr,...);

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
void LogAlarm(int nType,int nTimeLast,int nOther, char* info);
//停止告警
void LogStopAlarm();
//告警提醒回调
typedef int(*pfnAlarm)(char* info);
typedef int(* pfnLightFlash)(int nLightColor,int nTimeLast);
void RegMailAlarm(pfnAlarm cb);	//注册邮件告警回调
void RegWEBAlarm(pfnAlarm cb);	//注册WEB告警回调
void RegLigthFlashAlarm(pfnLightFlash cb); //注册信号灯告警回调
/******************************************************************************
 *	LogUnInit
 * ----------------------------------------------------------------------------
 *	General: 卸载日志功能。
 *
 *	return:	 无
 *****************************************************************************/
void LogUnInit();


/******************************************************************************
 *	LogFileCheck
 * ----------------------------------------------------------------------------
 *	General: 日志文件检查，比如是需要删除、重新生成还是咋的。
 *
 *	return:	 TRUE表示可以继续写，否则就别写了
 *****************************************************************************/
BOOL LogFileCheck();

//设置日志的配置项
void SetLogCfg(int setlog, int level);
void ReStartSysLog(char* szCfgFile);

extern BOOL g_bHdWriteLog;
#endif

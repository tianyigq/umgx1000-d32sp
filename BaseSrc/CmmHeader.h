/* $Id: CmmHeader.h 2012-02-14 13:58 netwolf$ 
 * 通用接口头文件
 * 
 * 
*/
#ifndef __CMMHEADER_H__
#define __CMMHEADER_H__

#include <stdio.h>
#include <string>
#include "typedef.h"
#include "fifo.h"
#include "olist.h"
#ifdef PPC_LINUX
#include <pthread.h>
#include <unistd.h>
#include <time.h>
#include <errno.h>
#include <vector>
#include <map>
#include "compat.unix.h"
#include "Inirwcfg.h"
#else
#include <ShObjIdl.h>
#include <windows.h>
#include <process.h>
#pragma warning(disable:4786)
#pragma warning(disable:4800)
#pragma warning(push)
#include <map>
#include <vector>
#pragma warning(pop)
#endif


using   namespace   std;

#ifdef SMG3064_FR
#define MAX_MODULE_NUM		4
#define MAX_MODULE_CH	512

#elif SBO2000_FR
#define MAX_MODULE_NUM		4
#define MAX_MODULE_CH	1024

#elif SBC200
#define MAX_MODULE_NUM		4
#define MAX_MODULE_CH	512

#elif SBC60
#define MAX_MODULE_NUM		1
#define MAX_MODULE_CH	128

#elif UNIWAY_FR
#define MAX_MODULE_NUM		8
#define MAX_MODULE_CH	256

#else
#define MAX_MODULE_NUM		8
#endif

#if defined(SMG3064_FR)|| defined(SBO2000_FR)
#define SLV_NUM		4
#define MAX_PCM_NUM	64	//PCM上限
#else
#define MAX_PCM_NUM	16	//PCM上限
#endif

#define MAX_EM_CH	4	//EM通道数量
#define MAX_IP_CH	128	//IP通道数量

#define ETH_NUM					6
#define VLAN_NUM				3		//vlan 的数量
#define	VLAN_START_NUM			3		//vlan 是重第3个网口序开始的
#define	BUFF_LEN_512			512
#define BUFF_LEN_128			128

#if !defined(MARVELL_LINUX) || defined(MARVELL_A9_LINUX)
#define  MAX_SIP_TRUNKS	128
#else
#ifdef SBC_500
#ifdef SR120
#define  MAX_SIP_TRUNKS	1
#else
#define  MAX_SIP_TRUNKS	1024
#endif
#else
#ifdef SBC_1000
#define  MAX_SIP_TRUNKS	2048
#else
#define  MAX_SIP_TRUNKS	512
#endif
#endif
#endif
#define  MAX_REMOTE_ADDRESS_LENGTH	128

#define CTI_SYNWAY	1	//CTI使用三汇的驱动
#define SQL_MYSQL	1	//数据库使用MySql
#define SQL_SQLSVR	2	//数据库使用SQL SERVER
#define SQL_ORCAL	3	//数据库使用Orcal

/******************************/
#define MAX_CODEC    256   //网关协商编解码最大范围

enum
{
	UMG_EM,
	UMG_AUDIO
};

extern CRITICAL_SECTION g_csConfigLock;

//聪明锁，省去了加锁解锁的麻烦过程
//但也不会加锁一大块代码
class SmartLock
{
public:
	SmartLock(CRITICAL_SECTION* lock)
	{
		m_bLocked = FALSE;
		m_pLock = lock;
	}
	~SmartLock()
	{
		if(m_pLock && m_bLocked)
			LeaveCriticalSection(m_pLock);
	}
	void SLock()	//加锁
	{
		if(!m_bLocked && m_pLock)
		{
			m_bLocked = TRUE;
			EnterCriticalSection(m_pLock);
		}
	}
	void SUnLock()	//解锁
	{
		if(m_bLocked && m_pLock)
		{
			m_bLocked = FALSE;
			LeaveCriticalSection(m_pLock);
		}
	}
private:
	CRITICAL_SECTION* m_pLock;
	bool m_bLocked;	
};

/******************************************************************************
 *	SetAbsPath
 * ----------------------------------------------------------------------------
 *	General:		获取绝对路径。
 *
 *	srcPath:		源路径名
 *
 *	absPath:		目的路径名
 *
 *	hProcess:		进程句柄，NULL表示本进程
 *
 *	reutrn:			无
 *****************************************************************************/
void SetAbsPath(char* srcPath,char* absPath,HANDLE hProcess = NULL);

/******************************************************************************
 *	GetTime
 * ----------------------------------------------------------------------------
 *	General:		获取系统时间（GetSystemTime）。
 *
 *	systime:		系统时间
 *
 *	reutrn:			无
 *****************************************************************************/
typedef SYSTEMTIME SYSTIME;
typedef FILETIME	FLTIME;

void GetTime(SYSTIME *systime);

/******************************************************************************
 *	ChangeTimeToStr
 * ----------------------------------------------------------------------------
 *	General: 将时间转换成字符串格式0000-00-00 00:00:00。
 *
 *	systime: 系统时间
 *
 *	szStr:	输出的字符串
 *
 *	reutrn:			无
 *****************************************************************************/
void ChangeTimeToStr(SYSTIME systime,char* szStr);

/******************************************************************************
 *	GetProcessHandle
 * ----------------------------------------------------------------------------
 *	General: 获取进程句柄。
 *
 *	nID: 进程的PID
 *
 *	pName:	进程名称
 *
 *	reutrn:	进程句柄，NULL表示调用失败
 *****************************************************************************/
#ifndef PPC_LINUX
HANDLE GetProcessHandle(int nID);
HANDLE GetProcessHandle(LPCTSTR pName);
#else
int GetProcessHandle(LPCTSTR pName);
#endif

/******************************************************************************
 *	ReadRegisteTable
 * ----------------------------------------------------------------------------
 *	General: 读取注册表。
 *
 *	root: 注册表根路径
 *
 *	path: 主路径
 *
 *	key:  键名
 *
 *	szValue: 返回值（键值）
 *
 *	reutrn:	TRUE 成功，FALSE 失败
 *****************************************************************************/
#ifndef PPC_LINUX
BOOL ReadRegisteTable(char* root,char* path, char* key,char* szValue);
#endif

/******************************************************************************
 *	ModifyRegisteTable
 * ----------------------------------------------------------------------------
 *	General: 修改注册表。
 *
 *	root: 注册表根路径
 *
 *	path: 主路径
 *
 *	key:  键名
 *
 *	value: 键值
 *
 *	reutrn:	TRUE 成功，FALSE 失败
 *****************************************************************************/
#ifndef PPC_LINUX
BOOL ModifyRegisteTable(char* root,char* path, char* key, char* value);
#endif

/******************************************************************************
 *	CreateQuickLink
 * ----------------------------------------------------------------------------
 *	General: 创建快捷方式。
 *
 *	SrcPath: 原始文件路径
 *
 *	QuickPath: 快捷方式路径
 *
 *	reutrn:	TRUE 成功，FALSE 失败
 *****************************************************************************/
BOOL CreateQuickLink(char* SrcPath,char* QuickPath);

/******************************************************************************
 *	GetSvrPath
 * ----------------------------------------------------------------------------
 *	General: 获取服务程序路径。
 *
 *	szSvrName: 服务名称
 *
 *	szSvrPath:	服务对应的绝对路径
 *
 *	reutrn:	TRUE成功，FALSE失败
 *****************************************************************************/
BOOL GetSvrPath(char* szSvrName,char* szSvrPath);

int mkMultiDir(const char *dir);

//检测IP地址是否符合规范
BOOL CheckIPForm(const LPSTR lpIPaddr);
/******************************************************************************
*	my_gettimeofday
* ----------------------------------------------------------------------------
*	General: 替换原先的gettimeofday，免受系统时间修改的影响。
*****************************************************************************/
int my_gettimeofday(struct timeval *tv, void* tz);
#ifdef PPC_LINUX
//保存全局路径
extern char PATH[8][MAX_PATH];
#endif

#endif

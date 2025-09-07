/* $Id: Sql.cpp 2012-02-15 18:26 netwolf$ */
/* 数据库操作统一接口源文件
/* 
/* 
*/

#ifndef __SQL_CPP__
#define __SQL_CPP__
#include "Sql.h"
#include "CmmHeader.h"
#include "DbgLog.h"
#include "mysql.h"
#ifdef PPC_LINUX
#include <pthread.h>
#endif

MYSQL* g_pMySql = NULL;
int g_nSqlType = SQL_MYSQL;
char g_szUser[256] = {0};
char g_szPassWord[256] = {0};
char g_szDBName[256] = {0};
char g_szDBAddress[256] = {0};
char g_szLang[64] = {0};
int g_nDBPort = 0;
#ifdef PPC_LINUX
int g_nMoveSql = 0;
#endif
CRITICAL_SECTION g_csDB;
CRITICAL_SECTION g_csDBASyn;	//异步更新所需要的锁
//存储bind绑定的临时变量,主要是给mysql用的，SQL SERVER用不到
typedef struct _tagParamInfo
{
	DWORD	unAddress;	//变量地址
	int nType;	//变量类型
	int nColumn;	//列号
}ParamInfo,*PParamInfo;
typedef struct _tagVecParamInfo
{
	vector<PParamInfo> vecpi; 
}VecParamInfo,*PVecParamInfo;
map<DWORD,DWORD> g_mpParam;

BOOL g_bAsyRun = FALSE;	//异步运行

#ifdef PPC_LINUX
//pthread_cond_t g_hAsyEvent;
//pthread_mutex_t g_hAsyEvent_mutex;
void *OnSqlAsyQuery(void* arg);
pthread_t g_hAsyThread; 
#else
void OnSqlAsyQuery(void* arg);
HANDLE g_hAsyThread;
#endif
HANDLE g_hAsyEvent = (HANDLE)-1;
#ifndef PPC_LINUX
vector<char*> g_vAsyQuery;	//异步更新的信息
#else
o_list_t g_vAsyQuery;
#endif
/******************************************************************************
 *	SqlInit
 * ----------------------------------------------------------------------------
 *	General: 数据库初始化函数。
 *
 *	return:	 0成功，其他失败
 *****************************************************************************/
int SqlInit(int nSqlType)
{
	int nRtn = -1;
	g_nSqlType = nSqlType;
	g_mpParam.clear();
#ifndef PPC_LINUX
	g_vAsyQuery.clear();
#else
	o_list_init(&g_vAsyQuery);
#endif
	char cValue = 1;
	InitializeCriticalSection(&g_csDB);
	InitializeCriticalSection(&g_csDBASyn);

	if(g_nSqlType == SQL_MYSQL)
	{
		g_pMySql = mysql_init(NULL);
		mysql_options(g_pMySql,MYSQL_OPT_RECONNECT,(char *)&cValue);
		LogWrite(LOG_INFO,"SqlInit(%d) successed with mysql",nSqlType);
		nRtn = 0;
	}
	else
	{
		LogWrite(LOG_ERROR,"SqlInit(%d) failed unknown sql type",nSqlType);
		nRtn = -1;
	}

	g_hAsyEvent = CreateEvent(NULL,NULL,NULL,NULL);
	g_bAsyRun = TRUE;
#ifdef PPC_LINUX
	pthread_create(&g_hAsyThread,NULL,OnSqlAsyQuery,NULL);
#else
	g_hAsyThread = (HANDLE)_beginthread(OnSqlAsyQuery,0,NULL);
#endif
	
	return nRtn;
}

/******************************************************************************
 *	SqlUnInit
 * ----------------------------------------------------------------------------
 *	General: 数据库卸载函数。
 *
 *	return:	 无
 *****************************************************************************/
void SqlUnInit()
{
	g_bAsyRun = FALSE;
	SetEvent(g_hAsyEvent);
#ifdef PPC_LINUX
	pthread_join(g_hAsyThread,NULL);
#else
	WaitForSingleObject(g_hAsyThread,-1);
#endif
	CloseHandle(g_hAsyEvent);


	if(g_nSqlType == SQL_MYSQL)
	{
		if(g_pMySql != NULL)
		{
			mysql_close(g_pMySql);
			g_pMySql = NULL;
		}

		LogWrite(LOG_INFO,"SqlUnInit() successed with mysql");
	}
	else
	{
		LogWrite(LOG_ERROR,"SqlUnInit() failed unknown sql type");
	}

	//释放没有用过的MAP
	map<DWORD,DWORD>::iterator iter = g_mpParam.begin();
	PVecParamInfo vecpi = NULL;
	while(iter != g_mpParam.end())
	{
		vecpi = (PVecParamInfo)iter->second;
		PParamInfo ppi;		
		for(unsigned int i = 0; i < vecpi->vecpi.size(); i++)
		{
			ppi = vecpi->vecpi[i];
			delete ppi;
		}
		delete vecpi;
		iter++;
	}
	g_mpParam.clear();

#ifdef PPC_LINUX
	SmartLock smtLock(&g_csDBASyn);
	smtLock.SLock();
	while(!o_list_eol (&g_vAsyQuery, 0))
	{
		char* pStr = (char*)o_list_get(&g_vAsyQuery,0);
		if(pStr)
		{
			delete pStr;
			pStr = NULL;
		}
		o_list_remove(&g_vAsyQuery,0);
	}
	smtLock.SUnLock();
#endif
	DeleteCriticalSection(&g_csDB);
	DeleteCriticalSection(&g_csDBASyn);

}

/******************************************************************************
 *	SqlConnect
 * ----------------------------------------------------------------------------
 *	General: 数据库连接函数。
 *
 *	user: 数据库用户名
 *
 *	password: 数据库密码
 *
 *	dbName: 数据库名
 *
 *	dbAddress: 数据库链接地址
 *
 *	dbPort: 数据库链接端口
 *
 *	szLang: 文本类型
 *
 *	return:	 0连接成功，否则失败
 *****************************************************************************/
int SqlConnect(char* user,char* password,char* dbName,char* dbAddress,int dbPort,char* szLang)
{
	SmartLock smtLock(&g_csDB);
	smtLock.SLock();
	//保存现场
	strcpy(g_szUser,user);
	strcpy(g_szPassWord,password);
	strcpy(g_szDBName,dbName);
	strcpy(g_szDBAddress,dbAddress);
	strcpy(g_szLang,szLang);
	g_nDBPort = dbPort;
	//现场保存完毕
	if(g_nSqlType == SQL_MYSQL)
	{
		if(g_pMySql == NULL)
		{
			LogWrite(LOG_ERROR,"SqlConnect(%s,%s,%s,%s,%d) failed with mysql not inititalized",
				dbAddress,user,password,dbName,dbPort);
			return -1;
		}
		if(!mysql_real_connect(g_pMySql,dbAddress,user,password,dbName,dbPort,NULL,0))
		{
			LogWrite(LOG_ERROR,"SqlConnect(%s,%s,%s,%s,%d) failed with mysql,ErrMsg=%s",
				dbAddress,user,password,dbName,dbPort,mysql_error(g_pMySql));
			return -1;
 		}
		LogWrite(LOG_INFO,"SqlConnect(%s,%s,%s,%s,%d) successed with mysql",
					dbAddress,user,password,dbName,dbPort);
		
		//设置语言类型
		{
			smtLock.SUnLock();
			char szQuery[256];
			sprintf(szQuery,"set names %s",szLang);
			SqlQuery(szQuery);
		}
		return 0;
	}
	else
	{
		LogWrite(LOG_ERROR,"SqlConnect(%s,%s,%s,%s,%d) failed unknown sql type",
				dbAddress,user,password,dbName,dbPort);
		return -1;
	}


}

/******************************************************************************
 *	SqlQuery
 * ----------------------------------------------------------------------------
 *	General: 数据库查询函数,带有重新链接功能。
 *
 *	szQuery: 查询语句
 *
 *	bSys: 是否进行同步更新，TRUE同步，FALSE异步
 *
 *	return:	 0连接成功，否则失败
 *****************************************************************************/
int SqlQueryA(const char* szQuery)
{
	SmartLock smtLock(&g_csDB);
	smtLock.SLock();
	if(g_nSqlType == SQL_MYSQL)
	{
		if(g_pMySql == NULL)
		{
			LogWrite(LOG_ERROR,"SqlQueryA(%s) failed with mysql not inititalized",
				szQuery);
			smtLock.SUnLock();
			return 2;
 		}
		if(!mysql_ping(g_pMySql))
		{
			if(mysql_real_query(g_pMySql,szQuery,strlen(szQuery)) != 0)
			{
				LogWrite(LOG_ERROR,"SqlQueryA(%s) failed with mysql,ErrMsg=%s",szQuery,mysql_error(g_pMySql));
				smtLock.SUnLock();
				return 1;
 			}
			LogWrite(LOG_INFO,"SqlQueryA(%s) successed with mysql",szQuery);
			system("sync");
			smtLock.SUnLock();
			return 0;
		}
		else
		{
			LogWrite(LOG_ERROR,"MySQL server has gone away,need reconnect!");
			return 2;
		}
	}
	else
	{
		LogWrite(LOG_ERROR,"SqlQueryA(%s) failed unknown sql type",szQuery);
		smtLock.SUnLock();
		return 3;
	}
}
int SqlQuery(const char* szQuery,BOOL bSys)
{
#ifdef PPC_LINUX
	//if moving mysql db_recorder,disable SqlQuery
	if(g_nMoveSql){
		return 0;
		/*if(g_nMoveSql == 2){
			return 0;
		}
		else if(g_nMoveSql == 1){
			SetEvent(g_hAsyEvent);
			if(!bSys){
				return 0;
			}
		}*/
	}
#endif
	//如果是异步更新，直接把他加入到更新容器中就可以了
	int nResult = -1;
	SmartLock smtLock(&g_csDB);
	if(!bSys)
	{
		SmartLock smtASynLock(&g_csDBASyn);
		smtASynLock.SLock();
		char* szData = strdup(szQuery);
#ifndef PPC_LINUX
		g_vAsyQuery.push_back(szData);
#else
		o_list_add(&g_vAsyQuery,szData,-1);
#endif

		SetEvent(g_hAsyEvent);

		smtASynLock.SUnLock();
		return 0;
	}
	nResult = SqlQueryA(szQuery);
	if(nResult != 0)
	{
		//第一次查询不成功，重新初始化过
		smtLock.SLock();
		LogWrite(LOG_INFO,"SqlQuery(%s) first failed need reconnect and query!",szQuery);
		if(nResult == 2)
		{
			if(g_nSqlType == SQL_MYSQL)
			{
				if(g_pMySql == NULL)
				{
					//mysql_close(g_pMySql);
					g_pMySql = mysql_init(NULL);
				}
			}		
			if(!mysql_real_connect(g_pMySql,g_szDBAddress,g_szUser,g_szPassWord,g_szDBName,g_nDBPort,NULL,0))
			{
				LogWrite(LOG_ERROR,"SqlQuery(%s) failed at call SqlConnect(%s,%s,%s,%s,%d) again",
					szQuery,
					g_szUser,g_szPassWord,g_szDBName,g_szDBAddress,g_nDBPort);
				smtLock.SUnLock();
				return -1;
 			}
			char szQuery2[256];
			sprintf(szQuery2,"set names %s",g_szLang);
			if(mysql_real_query(g_pMySql,szQuery2,strlen(szQuery)) != 0)
			{
				LogWrite(LOG_ERROR,"SqlQueryA(%s) failed with mysql,ErrMsg=%s",szQuery2,mysql_error(g_pMySql));
				smtLock.SUnLock();
				return -1;
 			}
			smtLock.SUnLock();
		}
//		if(SqlConnect(g_szUser,g_szPassWord,g_szDBName,g_szDBAddress,g_nDBPort,g_szLang)!=0)
//		{
//			LogWrite(LOG_ERROR,"SqlQuery(%s) failed at call SqlConnect(%s,%s,%s,%s,%d) again",
//				szQuery,
//				g_szUser,g_szPassWord,g_szDBName,g_szDBAddress,g_nDBPort);
//			return -1;
// 		}
		
		if(SqlQueryA(szQuery) != 0)
		{
			LogWrite(LOG_ERROR,"SqlQuery(%s) failed query twice",szQuery);
			return -1;
		}

		LogWrite(LOG_INFO,"SqlQuery(%s) successed query twice",szQuery);
		return 0;
	}
	return 0;

}

/******************************************************************************
 *	SqlResult
 * ----------------------------------------------------------------------------
 *	General: 获取数据库查询情况。
 *
 *	return:	 返回查询句柄
 *****************************************************************************/
HANDLE SqlResult()
{
	if(g_nMoveSql)
		 return NULL;
	HANDLE h;
	SmartLock smtLock(&g_csDB);
	if(g_nSqlType == SQL_MYSQL)
	{
		smtLock.SLock();
		if(g_pMySql == NULL)
		{
			LogWrite(LOG_ERROR,"SqlResult() failed with mysql not inititalized");
			return NULL;
		}
		h = (HANDLE)mysql_use_result(g_pMySql);
		if(h == NULL)
		{
			LogWrite(LOG_ERROR,"SqlResult() failed with mysql,ErrMsg=%s",mysql_error(g_pMySql));
			return NULL;
 		}
		LogWrite(LOG_INFO,"SqlResult() successed with mysql");
		return h;
	}
	else
	{
		LogWrite(LOG_ERROR,"SqlResult() failed unknown sql type");
		return NULL;
	}
}

/******************************************************************************
 *	SqlFreeResult
 * ----------------------------------------------------------------------------
 *	General: 释放查询结果。
 *
 *	h: 查询结果句柄
 *
 *	return:	 无
 *****************************************************************************/
void SqlFreeResult(HANDLE h)
{
	SmartLock smtLock(&g_csDB);
	smtLock.SLock();
	if(g_nSqlType == SQL_MYSQL)
	{
		if(h)
			mysql_free_result((MYSQL_RES*)h);
		LogWrite(LOG_INFO,"SqlFreeResult(0x%x) successed with mysql",h);
	}
	else
	{
		LogWrite(LOG_ERROR,"SqlFreeResult(0x%x) failed unknown sql type",h);
	}
	smtLock.SUnLock();
}

/******************************************************************************
 *	SqlBind
 * ----------------------------------------------------------------------------
 *	General: 绑定表中的某一个单元，将查询结果放到对应的缓冲。
 *
 *	h: 查询句柄
 *
 *	nColumn: 查询结果的第几列
 *
 *	nType: 该列的变量类型，根据SQL Server定义
 *
 *	lpAddr: 查询结果放置的缓冲地址
 *
 *	return:	 0连接成功，否则失败
 *****************************************************************************/
int SqlBind(HANDLE h,int nColumn,int nType,unsigned char* lpAddr)
{
	if(g_nSqlType == SQL_MYSQL)
	{
		PVecParamInfo vecpi = NULL;
		map<DWORD,DWORD>::iterator iter;
		ParamInfo* ppi =  new ParamInfo;
		if(nType != SQL_VARYCHARBIND)
		{
			LogWrite(LOG_ERROR,"SqlBind(0x%x,%d,%d,0x%x) failed with mysql nType only support %d",h,nColumn,nType,lpAddr,SQL_VARYCHARBIND);
			delete ppi;
			return -1;
		}
		if((iter = g_mpParam.find((DWORD)h)) == g_mpParam.end())
		{
			vecpi = new VecParamInfo;
			g_mpParam.insert(pair<DWORD,DWORD>((DWORD)h,(DWORD)vecpi));
		}
		else
		{
			vecpi = (PVecParamInfo)iter->second;
		}
		ppi->nType = nType;
		ppi->unAddress = (DWORD)lpAddr;
		ppi->nColumn = nColumn;
		vecpi->vecpi.push_back(ppi);
		//LogWrite(LOG_INFO,"SqlBind(0x%x,%d,%d,0x%x) successed with mysql",h,nColumn,nType,lpAddr);
		return 0;
	}
	else
	{
		LogWrite(LOG_ERROR,"SqlBind(0x%x,%d,%d,0x%x) failed unknown sql type",h,nColumn,nType,lpAddr);
		return -1;
	}

}

/******************************************************************************
 *	SqlGetNextRow
 * ----------------------------------------------------------------------------
 *	General: 获取查询结果的下一行数据。
 *
 *	h: 查询结果句柄
 *
 *	return:	 0成功，其他失败
 *****************************************************************************/
int SqlGetNextRow(HANDLE h)
{
	if(g_nMoveSql)
		 return -1;
	unsigned int i;
	SmartLock smtLock(&g_csDB);
	smtLock.SLock();
	if(g_nSqlType == SQL_MYSQL)
	{
		map<DWORD,DWORD>::iterator iter;
		PVecParamInfo vecpi = NULL;
		if((iter = g_mpParam.find((DWORD)h)) == g_mpParam.end())
		{
			LogWrite(LOG_ERROR,"SqlGetNextRow(0x%x) failed with mysql,can't find the 0x%x",h,h);
			return -1;
		}
		vecpi = (PVecParamInfo)iter->second;
		MYSQL_ROW row = mysql_fetch_row((MYSQL_RES*)h);
		PParamInfo ppi;
		if(!row)
		{			
			for(i = 0; i < vecpi->vecpi.size(); i++)
			{
				ppi = vecpi->vecpi[i];
				delete ppi;
			}
			delete vecpi;
			g_mpParam.erase(iter);
			LogWrite(LOG_WARNING,"SqlGetNextRow(0x%x) failed with mysql,can't find the next row",h);
			return -1;			
 		}
		for(i = 0; i < vecpi->vecpi.size(); i++)
		{
			ppi = vecpi->vecpi[i];
			strcpy((char*)ppi->unAddress,row[ppi->nColumn]);
			delete ppi;
 		}
		delete vecpi;
		g_mpParam.erase(iter);
		LogWrite(LOG_INFO,"SqlGetNextRow(0x%x) successed with mysql",h);
		return 0;
	}
	else
	{
		LogWrite(LOG_ERROR,"SqlGetNextRow(0x%x) failed unknown sql type",h);
		return -1;
	}	
}

/******************************************************************************
 *	ChangeToDBStr
 * ----------------------------------------------------------------------------
 *	General: 将普通字符串转换成DB的查询字段\上需要再加个\。
 *
 *	szSrc: 源字符串
 *
 *	szDst: 目的字符串
 *
 *	return:	无
 *****************************************************************************/
void ChangeToDBStr(const char* szSrc,char* szDst)
{
	int nSrcLen = strlen(szSrc);
	int i,j;
	for(i = 0,j = 0; i < nSrcLen; i++)
	{
		szDst[j++] = szSrc[i];
		if(szSrc[i] == 92)
			szDst[j++] = 92;
	}
	szDst[j] = 0;
}

//异步数据库更新，只解决更新用的数据库字段
//不处理查询结果
#ifdef PPC_LINUX
void *OnSqlAsyQuery(void* arg)
{
	while(g_bAsyRun)
	{
		WaitForSingleObject(g_hAsyEvent,1000);

		//这里的线程锁用的有点悲剧...
		SmartLock smtLock(&g_csDBASyn);
		o_list_iterator_t iter;
		smtLock.SLock();
		//char* pStr = (char*)o_list_get_first(&g_vAsyQuery,&iter);
		char* pStr;
		while(!o_list_eol(&g_vAsyQuery,0))
		{
			pStr = (char*)o_list_get(&g_vAsyQuery,0);
			if(pStr){
				smtLock.SUnLock();
				SqlQuery(pStr);
				smtLock.SLock();
				delete pStr;
				pStr = NULL;
			}
			o_list_remove(&g_vAsyQuery,0);
		}
		smtLock.SUnLock();
	}

	pthread_exit(NULL);
}
#else
void OnSqlAsyQuery(void* arg)
{
	while(g_bAsyRun)
	{
		WaitForSingleObject(g_hAsyEvent,-1);

		//这里的线程锁用的有点悲剧...
		SmartLock smtLock(&g_csDBASyn);
		for(int i = 0; ; i++)
		{
			smtLock.SLock();
			if(i >= g_vAsyQuery.size())
			{
				smtLock.SUnLock();
				break;
			}
			char szQuery[4096];
			strcpy(szQuery,g_vAsyQuery[i]);
			smtLock.SUnLock();
			SqlQuery(szQuery);
			delete g_vAsyQuery[i];
		}

		smtLock.SLock();
		g_vAsyQuery.clear();
		smtLock.SUnLock();
	}

	g_hAsyThread = NULL;
	_endthread();
}
#endif

int SqlReconnect(char* user,char* password,char* dbName,char* dbAddress,int dbPort,char* szLang)
{
	char cValue = 1;
	if(g_nSqlType == SQL_MYSQL)
	{
		g_pMySql = mysql_init(NULL);
		mysql_options(g_pMySql,MYSQL_OPT_RECONNECT,(char *)&cValue);
		//LogWrite(LOG_INFO,"SqlInit(%d) successed with mysql",nSqlType);
	}
	sleep(2);
	SmartLock smtLock(&g_csDB);
	smtLock.SLock();

	if(g_nSqlType == SQL_MYSQL)
	{
		if(g_pMySql == NULL)
		{
			//LogWrite(LOG_ERROR,"SqlConnect(%s,%s,%s,%s,%d) failed with mysql not inititalized",
			//	dbAddress,user,password,dbName,dbPort);
			return -1;
		}
		if(!mysql_real_connect(g_pMySql,dbAddress,user,password,dbName,dbPort,NULL,0))
		{
			printf("error=%s\n",mysql_error(g_pMySql));
			//LogWrite(LOG_ERROR,"SqlConnect(%s,%s,%s,%s,%d) failed with mysql,ErrMsg=%s",
			//	dbAddress,user,password,dbName,dbPort,mysql_error(g_pMySql));
			return -1;
 		}
		//LogWrite(LOG_INFO,"SqlConnect(%s,%s,%s,%s,%d) successed with mysql",
			//		dbAddress,user,password,dbName,dbPort);
		
		//设置语言类型
			smtLock.SUnLock();
			char szQuery[256];
			sprintf(szQuery,"set names %s",szLang);
			SqlQuery(szQuery);
		return 0;
	}
}


void closeSqlConn()
{
	if(g_nSqlType == SQL_MYSQL)
	{
		if(g_pMySql != NULL)
		{
			mysql_close(g_pMySql);
			g_pMySql = NULL;
		}

	}
}


#endif

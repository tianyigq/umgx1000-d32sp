/* $Id: Sql.h 2012-02-15 18:26 netwolf$ */
/* 数据库操作统一接口头文件
/* 
/* 
*/

#ifndef __SQL_H__
#define __SQL_H__
#include "CmmHeader.h"

//start the db types to be defined
#define SQL_TINYBIND         1			//TINY			in SQL while	unsigned char		in C
#define SQL_SMALLBIND        2			//SMALL			in SQL while	short				in C
#define SQL_INTBIND          3			//INT			in SQL while	long				in C
#define SQL_CHARBIND         4			//char			in SQL while	char				in C
#define SQL_BINARYBIND       5			//BINARY		in SQL while	unsigned char		in C
#define SQL_BITBIND          6			//BIT			in SQL while	unsigned char		in C 
#define SQL_DATETIMEBIND     7			//DEIETIME		in SQL while	struct DBDATETIME	in C
#define SQL_MONEYBIND        8			//MONEY			in SQL while	struct DBMONEY		in C
#define SQL_FLT8BIND         9			//FLT8			in SQL while	double				in C
#define SQL_STRINGBIND      10			//STRING		in SQL while	NO relative struct	in C
#define SQL_NTBSTRINGBIND   11			//NTBSTRING		in SQL while	NO relative struct	in C
#define SQL_VARYCHARBIND    12			//VARYCHAR		in SQL while	struct DBVARYCHAR	in C
#define SQL_VARYBINBIND     13			//VARYBIN		in SQL while	struct DBVARYBIN	in C
#define SQL_FLT4BIND        14			//FLT4			in SQL while	float				in C
#define SQL_SMALLMONEYBIND  15			//SMALLMONEY	in SQL while	unknown				in C
#define SQL_SMALLDATETIBIND 16			//SMALLDATETI	in SQL while	struct DBDATETIM4	in C
#define SQL_DECIMALBIND     17			//DECIMAL		in SQL while	unknown				in C
#define SQL_NUMERICBIND     18			//NUMERIC		in SQL while	struct DBNUMERIC	in C
#define SQL_SRCDECIMALBIND  19			//SRCDECIMAL	in SQL while	unknown				in C
#define SQL_SRCNUMERICBIND  20			//SRCNUMERIC	in SQL while	unknown				in C
#define SQL_MAXBIND         SQL_SRCNUMERICBIND
//end the db types to be defined

extern int g_nSqlType;
extern char g_szUser[256];
extern char g_szPassWord[256];
extern char g_szDBName[256];
extern char g_szDBAddress[256];
extern char g_szLang[64];
extern int g_nDBPort;
extern int g_nMoveSql;

/******************************************************************************
 *	SqlInit
 * ----------------------------------------------------------------------------
 *	General: 数据库初始化函数。
 *
 *	nSqlType: 数据库类型，mysql、sql server、orcal
 *
 *	return:	 0成功，其他失败
 *****************************************************************************/
int SqlInit(int nSqlType = SQL_MYSQL);

/******************************************************************************
 *	SqlUnInit
 * ----------------------------------------------------------------------------
 *	General: 数据库卸载函数。
 *
 *	return:	 无
 *****************************************************************************/
void SqlUnInit();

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
int SqlConnect(char* user,char* password,char* dbName,char* dbAddress,int dbPort,char* szLang);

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
int SqlQuery(const char* szQuery,BOOL bSys = TRUE);

/******************************************************************************
 *	SqlResult
 * ----------------------------------------------------------------------------
 *	General: 获取数据库查询情况。
 *
 *	return:	 返回查询句柄
 *****************************************************************************/
HANDLE SqlResult();

/******************************************************************************
 *	SqlFreeResult
 * ----------------------------------------------------------------------------
 *	General: 释放查询结果。
 *
 *	h: 查询结果句柄
 *
 *	return:	 无
 *****************************************************************************/
void SqlFreeResult(HANDLE h);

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
int SqlBind(HANDLE h,int nColumn,int nType,unsigned char* lpAddr);

/******************************************************************************
 *	SqlGetNextRow
 * ----------------------------------------------------------------------------
 *	General: 获取查询结果的下一行数据。
 *
 *	h: 查询结果句柄
 *
 *	return:	 0成功，其他失败
 *****************************************************************************/
int SqlGetNextRow(HANDLE h);

/******************************************************************************
 *	ChangeToDBStr
 * ----------------------------------------------------------------------------
 *	General: 将普通字符串转换成DB的查询字段。
 *
 *	szSrc: 源字符串
 *
 *	szDst: 目的字符串
 *
 *	return:	无
 *****************************************************************************/
void ChangeToDBStr(const char* szSrc,char* szDst);
void closeSqlConn();
int SqlReconnect(char* user,char* password,char* dbName,char* dbAddress,int dbPort,char* szLang);
#endif

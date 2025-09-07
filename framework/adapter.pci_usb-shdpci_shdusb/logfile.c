/*
 * Copyright (c) 2007-2010, 杭州三汇信息工程有限公司
 * All rights reserved.
 *
 * 文件名称: Utility.c
 * 文件标识: ****
 * 摘    要: ****
 * 
 * 当前版本: 0.1
 * 完成日期: ***
 */

#include "logfile.h"
#include <time.h>

static FILE *logFile = NULL;

/***************************************************************************
* OpenLogFile
* ------------------------------------------------------------------------
* General:
*
* 
*             
***************************************************************************/
BOOL OpenLogFile(char *filePath)
{
	// 关闭原先的日志文件
	CloseLogFile();
	
	// 打开新的日志文件
	logFile = fopen(filePath, "w+");
	if(logFile == NULL)
		return FALSE;
	
	return TRUE;
}

/***************************************************************************
* CloseLogFile
* ------------------------------------------------------------------------
* General:
*
* 
*             
***************************************************************************/
void CloseLogFile()
{
	if(logFile != NULL)
	{
		fclose(logFile);
		logFile = NULL;
	}
}

/***************************************************************************
* SetLogFile
* ------------------------------------------------------------------------
* General:
*
* 
*             
***************************************************************************/
void SetLogFile(FILE *file)
{
	logFile	= file;
}

static void LogvOut(LogLevel lev, char *fi, INT32 li,  const char *modulename, const char *fmt, va_list args);

LogFunc logvOut = LogvOut;

void SetLogHandler(LogFunc func)
{
	logvOut= func;
}

INT32 logMask = LOG_WARNING_|LOG_ERROR|LOG_FATAL;

void SetLogLevelMask(INT32 levelMask)
{
	logMask = levelMask;
}

INT32	GetLogLevelMask()
{
	return logMask;
}

static char * StrdupVprintf(const char *fmt, va_list ap)
{
	/* Guess we need no more than 100 bytes. */
	INT32 n;
	INT32 size = 200;
	char *p, *np;

	//va_list ap;
	if ((p = (char *) SynsMalloc (size)) == NULL)
		return NULL;

	while (1)
	{
		/* Try to print in the allocated space. */
		//va_start(ap, fmt);
		n = vsnprintf (p, size, fmt, ap);
		//va_end(ap);
		/* If that worked, return the string. */
		if (n > -1 && n < size)
			return p;
		//printf("Reallocing space.\n");
		/* Else try again with more space. */
		if (n > -1)	/* glibc 2.1 */
			size = n + 1;	/* precisely what is needed */
		else		/* glibc 2.0 */
			size *= 2;	/* twice the old size */
		if ((np = (char *) SynsRealloc (p, size)) == NULL)
		{
			SynsFree(p);
		    return NULL;
		}
		else
		{
		    p = np;
		}
	}
}

char *StrdupPrintf(const char *fmt,...)
{
	char	*ret;
	va_list args;

	va_start (args, fmt);
	ret = StrdupVprintf(fmt, args);
 	va_end (args);

	return ret;
}

char * GetLocalTimeStr()
{
	static char LocalTimeStr[256] = {0};
	time_t t;
	struct tm *p;
	struct timeval tv;
	
	time(&t);
	p = localtime(&t);
	gettimeofday(&tv, NULL);

	sprintf(LocalTimeStr, "%02d/%02d/%02d %02d:%02d:%02d:%03d", 
		(p->tm_year + 1900) % 100,
		p->tm_mon + 1,
		p->tm_mday,
		p->tm_hour,
		p->tm_min,
		p->tm_sec,
		tv.tv_usec / 1000);
	
	return LocalTimeStr;
}

#if	defined(WIN32) || defined(_WIN32_WCE)
#define ENDLINE "\r\n"
#else
#define ENDLINE "\n"
#endif

void PrintToScreen(INT32 level, char *fi, INT32 li,  const char *modulename, const char *fmt, va_list args)
{
	const char	*lname = "Undef:  ";
	char		*msg;
	char		fileName[MAX_PATH] = {0};
	
#ifdef _DEBUG
	if(NULL != fi)
	{
		char *pos = strrchr(fi, '\\');
		
		if(strlen(pos + 1) > MAX_PATH)
			return;
	
		strcpy(fileName, pos + 1);
	}
#endif

	switch(level)
	{
	case LOG_DEBUG_:
		{
			lname = "Debug";
			break;
			// return;		//to do
		}
	case LOG_MESSAGE:
		{
			lname = "Message";
			break;
		}
	case LOG_WARNING_:
		{
			lname = "Warning";
			break;
		}
	case LOG_ERROR:
		{
			lname = "Error";
			break;
		}
	case LOG_FATAL:
		{
			lname = "Fatal";
			break;
		}
	default:
		break;
	}

	msg = StrdupVprintf(fmt, args);
	
#ifdef _DEBUG
	printf("[%s]|%s|[%s(%d)] %s:%s\n", GetLocalTimeStr(), lname, fileName, li, modulename, msg);
#else
	{
		if(modulename != NULL)
			printf("[%s]|%s|%s:%s\n", GetLocalTimeStr(), lname, modulename, msg);
		else
			printf("[%s]|%s|%s\n", GetLocalTimeStr(), lname, msg);
	}
#endif
	SynsFree(msg);
}

#if	defined(WIN32) || defined(_WIN32_WCE)
void Logv(INT32 level, char *fi, INT32 li,  const char *modulename, const char *fmt, va_list args)
{
	if (logvOut != NULL && LogLevelEnabled(level) && logFile != NULL)
			logvOut(level, fi, li, modulename, fmt, args);
	else
		PrintToScreen(level, fi, li, modulename, fmt, args);

#if !defined(_WIN32_WCE)
	if ((level) == LOG_FATAL) abort();
#endif

}
#endif
#ifdef OS_LINUX
void Logv(INT32 level, char *fi, INT32 li,  const char *modulename, const char *fmt, va_list args)
{
	//	PrintToScreen(level, fi, li, modulename, fmt, args);
		fprintf(stderr,"\nlevel = %d,%s:%d %s,%s",level,fi,li,modulename);
		fprintf(stderr,fmt,args);


}

#endif

static void LogvOut(LogLevel lev, char *fi, INT32 li, const char *modulename, const char *fmt, va_list args)
{
	const char	*lname = "Undef";
	char		*msg;
	char		fileName[MAX_PATH] = {0};

	if (logFile == NULL) 
		logFile = stderr;

#ifdef _DEBUG
	if(NULL != fi)
	{
		char *pos = strrchr(fi, '\\');
		
		if(strlen(pos + 1) > MAX_PATH)
			return;
	//	strcpy(fileName, fi);	
		strcpy(fileName, pos + 1);
	}
#endif

	switch(lev)
	{
		case LOG_DEBUG_:
			{
				lname = "Debug";
				break;
			}
		case LOG_MESSAGE:
			{
				lname = "Message";
				break;
			}
		case LOG_WARNING_:
			{
				lname = "Warning";
				break;
			}
		case LOG_ERROR:
			{
				lname = "Error";
				break;
			}
		case LOG_FATAL:
			{
				lname = "Fatal";
				break;
			}
		default:
			LogFatal(__FILE__, __LINE__, NULL, "LogFile: Bad level !");
	}

	msg = StrdupVprintf(fmt, args);

#ifdef _DEBUG
	fprintf(logFile, "[%s]|%s|{%s(%d)} %s:%s\n", GetLocalTimeStr(), lname, fileName, li, modulename, msg);
#else
	{
		if(modulename != NULL)
			fprintf(logFile, "[%s]|%s| %s:%s\n", GetLocalTimeStr(), lname, modulename, msg);
		else
			fprintf(logFile, "[%s]|%s| %s\n", GetLocalTimeStr(), lname, msg);
	}
#endif
	fflush(logFile);
	SynsFree(msg);
}

#ifndef __SYNS_LOGFILE_H
#define __SYNS_LOGFILE_H

#include "port.h"
#define  UC_LINUX
/***************/
/* logging api */
/***************/
#ifdef __cplusplus
extern "C" 
{
#endif

typedef enum 
{
	LOG_DEBUG_ = 1,
	LOG_MESSAGE = 1 << 1,
	LOG_WARNING_ = 1 << 2,
	LOG_ERROR= 1 << 3,
	LOG_FATAL= 1 << 4,
	LOG_LOGLEV_END=1<<5
}LogLevel;

typedef void (*LogFunc)(LogLevel lev, char *fi, INT32 li, const char *modulename, const char *fmt, va_list args);

BOOL OpenLogFile(char *filePath);
void CloseLogFile();
void SetLogFile(FILE *file);
void SetLogHandler(LogFunc func);

extern LogFunc logvOut;

extern INT32 logMask;

#define LogLevelEnabled(level)	(logMask & (level))
void Logv(int level, char *fi, INT32 li, const char * modulename, const char *fmt, va_list args);

void	SetLogLevelMask(INT32 levelmask);
INT32	GetLogLevelMask();

#if defined(USE_LOGFILE) || defined(USE_LOGSTDERR)
static inline void LogDebug(char *fi, INT32 li, const char * modulename, const char *fmt,...)
{
	va_list args;
	va_start (args, fmt);
	//Logv(LOG_DEBUG, fi, li, modulename, fmt, args);
	Logv(1, fi, li, modulename, fmt, args);
	va_end (args);
}

static inline void Log(LogLevel lev, char *fi, INT32 li, const char * modulename, const char *fmt,...)
{
	va_list args;
	va_start (args, fmt);
	Logv(lev, fi, li, modulename, fmt, args);
	va_end (args);
}

static inline void LogMessage(char *fi, INT32 li, const char * modulename, const char *fmt,...)
{
	va_list args;
	va_start (args, fmt);
	Logv(LOG_MESSAGE, fi, li, modulename, fmt, args);
	va_end (args);
}

static inline void LogWarning(char *fi, INT32 li, const char * modulename, const char *fmt,...)
{
	va_list args;
	va_start (args, fmt);
	Logv(LOG_WARNING_, fi, li, modulename, fmt, args);
	va_end (args);
}

static inline void LogError(char *fi, INT32 li, const char * modulename, const char *fmt,...)
{
	va_list args;
	va_start (args, fmt);
	Logv(LOG_ERROR, fi, li, modulename, fmt, args);
	va_end (args);
}

static inline void LogFatal(char *fi, INT32 li, const char * modulename, const char *fmt,...)
{
	va_list args;
	va_start (args, fmt);
	Logv(LOG_FATAL, fi, li, modulename, fmt, args);
	va_end (args);
}

#else
	extern inline void WriteLog(UCHAR ucLogLevel,char* chr,...);
	extern inline BOOL ValidLogLevel(UCHAR ucLogLevel);
	static inline void LogDebug(char *fi, INT32 li, const char * modulename, const char *fmt,...)
	{
#ifdef UC_LINUX
		//if(!ValidLogLevel(4)) return;

		va_list		ap;

		char szBaseInfo[512];

		va_start(ap, fmt);

		vsprintf(szBaseInfo, fmt, ap);

		va_end(ap);

		WriteLog(4,szBaseInfo);
#endif
#if 0
	va_list args;
	va_start (args, fmt);
	fprintf(stderr,"\nlevel= debug %s:%d %s", fi, li, modulename);
	vfprintf(stderr,fmt, args);
	va_end (args);
#endif
	}
	
	static inline void Log(LogLevel lev, char *fi, INT32 li, const char * modulename, const char *fmt,...)
	{
#if 0
	va_list args;
	va_start (args, fmt);

	fprintf(stderr,"\nlevel= %d %s:%d %s",lev ,fi, li, modulename);
	vfprintf(stderr,fmt, args);

	va_end (args);
#endif
	}
	
	static inline void LogMessage(char *fi, INT32 li, const char * modulename, const char *fmt,...)
	{
#ifdef UC_LINUX
		if(!ValidLogLevel(3)) return;

		va_list		ap;

		char szBaseInfo[512];

		va_start(ap, fmt);

		vsprintf(szBaseInfo, fmt, ap);

		va_end(ap);

		WriteLog(3,szBaseInfo);
#endif
#if 0
	va_list args;
	va_start (args, fmt);

	fprintf(stderr,"\nlevel= message %s:%d %s", fi, li, modulename);
	vfprintf(stderr,fmt, args);

	va_end (args);
#endif

	}
	
	static inline void LogWarning(char *fi, INT32 li, const char * modulename, const char *fmt,...)
	{
#ifdef UC_LINUX
		if(!ValidLogLevel(2)) return;
		va_list		ap;

		char szBaseInfo[512];

		va_start(ap, fmt);

		vsprintf(szBaseInfo, fmt, ap);

		va_end(ap);

		WriteLog(2,szBaseInfo);
#endif
#if 0
	va_list args;
	va_start (args, fmt);

	fprintf(stderr,"\nlevel= warning %s:%d %s", fi, li, modulename);
	vfprintf(stderr,fmt, args);

	va_end (args);
#endif
	}
	
	static inline void LogError(char *fi, INT32 li, const char * modulename, const char *fmt,...)
	{

#ifdef UC_LINUX
		if(!ValidLogLevel(1)) return;

		va_list		ap;

		char szBaseInfo[512];

		va_start(ap, fmt);

		vsprintf(szBaseInfo, fmt, ap);

		va_end(ap);

		WriteLog(1,szBaseInfo);
#endif
#if 0
	va_list args;
	va_start (args, fmt);

	fprintf(stderr,"\nlevel= error %s:%d %s", fi, li, modulename);
	vfprintf(stderr,fmt, args);

	va_end (args);
#endif
	}
	
	static inline void LogFatal(char *fi, INT32 li, const char * modulename, const char *fmt,...)
	{
#ifdef UC_LINUX
		if(!ValidLogLevel(0)) return;

		va_list		ap;

		char szBaseInfo[512];

		va_start(ap, fmt);

		vsprintf(szBaseInfo, fmt, ap);

		va_end(ap);

		WriteLog(0,szBaseInfo);
#endif
#if 0
	va_list args;
	va_start (args, fmt);

	fprintf(stderr,"\nlevel= fatal %s:%d %s", fi, li, modulename);
	vfprintf(stderr,fmt, args);

	va_end (args);
#endif
	}
#endif

#ifdef __cplusplus
}
#endif
#endif // __SYNS_LOGFILE_H

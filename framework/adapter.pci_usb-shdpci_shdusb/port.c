/*
 * Copyright (c) 2007-2010, 杭州三汇信息工程有限公司
 * All rights reserved.
 *
 * 文件名称: Port.c
 * 文件标识: ****
 * 摘    要: ****
 * 
 * 当前版本: 0.1
 * 完成日期: ***
 */
#include "port.h"

#if	defined(WIN32) && !defined(_WIN32_WCE)
#include <process.h>
#endif

#ifndef MEMORYTEST
void * SynsMalloc(size_t sz)
{
    return malloc(sz);
}

 void* SynsRealloc(void *ptr, size_t sz)
{
    return realloc(ptr, sz);
}

void * SynsMalloc0(size_t size)
{
	void *ptr = malloc(size);
	if(ptr == NULL)
		return NULL;

	memset(ptr, 0, size);
	return ptr;
}

char * SynsStrdup(const char *tmp)
{
#if	defined(_WIN32) || defined(_WIN32_WCE)
    return _strdup(tmp);
#else
    return strdup(tmp);
#endif
}

void SynsFree(void* ptr)
{
	free(ptr);
}
#endif

int SetNonBlockingSocket(SynsSocket sock)
{
#ifndef _WIN32
	return fcntl (sock, F_SETFL, O_NONBLOCK);
#else
	ULONG nonBlock = 1;
	return ioctlsocket(sock, FIONBIO , &nonBlock);
#endif
}

int SetBlockingSocket(SynsSocket sock)
{
#ifndef _WIN32
	int flags = fcntl(sock, F_GETFL,0);
	return fcntl(sock, F_SETFL, (~O_NONBLOCK)&flags);
#else
	ULONG nonBlock = 0;
	return ioctlsocket(sock, FIONBIO , &nonBlock);
#endif
}

int CloseSocket(SynsSocket sock)
{
#ifndef _WIN32
	return close (sock);
#else
	return closesocket(sock);
#endif
}

void SynsSleep (INT32 useconds)
{
#if defined(__PALMOS__) && (__PALMOS__ >= 0x06000000)
	/* This bit will work for the Protein API, but not the Palm 68K API */
	nsecs_t nanoseconds = useconds * 1000;
	
	SysThreadDelay (nanoseconds, P_ABSOLUTE_TIMEOUT);
#elif defined(__PALMOS__) && (__PALMOS__ < 0x06000000)
	UINT32 stoptime = TimGetTicks () + (useconds / 1000000) * SysTicksPerSecond ();
	
	while (stoptime > TimGetTicks ())
		/* I wish there was some type of yield function here */
		;
#elif defined(WIN32)
	Sleep (useconds / 1000);
#else
	struct timeval delay;
	INT32 sec;
	
	sec = (INT32) useconds / 1000000;
	if (sec > 0)
    {
		delay.tv_sec = sec;
		delay.tv_usec = 0;
	} else
    {
		delay.tv_sec = 0;
		delay.tv_usec = useconds;
    }
	select (0, 0, 0, 0, &delay);
#endif
}

#ifdef UC_LINUX
ULONG GetTickCount()
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
	return ((tv.tv_sec * 1000) + (tv.tv_usec / 1000));
}

#endif


#ifndef _WIN32
int pthread_cond_timedwait_wrap (pthread_cond_t * pcond, pthread_mutex_t *pmutex, struct timespec * pabstime)
{
	struct timeval  now;
	struct timespec timeout;
	gettimeofday(&now,NULL);
	timeout.tv_sec = pabstime->tv_sec + now.tv_sec;
	timeout.tv_nsec =pabstime->tv_nsec + now.tv_usec*1000;
	return pthread_cond_timedwait(pcond,pmutex,&timeout);
}

#endif

#ifndef _WIN32
/* Use UNIX inet_aton method */
#else
int inet_aton(const char * cp, struct in_addr * addr)
{
	ULONG retval;
	
	retval = inet_addr (cp);
	
	if (retval == INADDR_NONE) 
	{
		return -1;
	}
	else
	{
		addr->S_un.S_addr = retval;
		return 1;
	}
}
#endif

char *SynsStrndup(const char *str,INT32 n)
{
	INT32 min = MIN((INT32)strlen(str), n)+1;
	char *ret = (char*)SynsMalloc(min);

	strncpy(ret, str , n);
	ret[min-1]='\0';

	return ret;
}

#if	!defined(_WIN32) && !defined(_WIN32_WCE)
INT32 SynsThreadJoin(SynsThread thread, void **ptr)
{
	INT32 err=pthread_join(thread, ptr);

	return err;
}
#endif

#if	(defined(_WIN32) || defined(_WIN32_WCE) )
INT32 WinInitMutex(SynsMutex *mutex, void *attr)
{	
	*mutex= CreateMutex(NULL, FALSE, NULL);
	return 0;
}

INT32 WinWaitkMutex(SynsMutex * hMutex)
{
	return WaitForSingleObject(*hMutex, 0);
}

INT32 WinLockMutex(SynsMutex * hMutex)
{
	//+++start+++ changed by netwolf for 解决死锁问题
	//WaitForSingleObject(*hMutex, INFINITE); /* == WAIT_TIMEOUT; */
	WaitForSingleObject(*hMutex, 30000);
	//+++ end +++ changed by netwolf for 解决死锁问题
	return 0;
}

INT32 WinUnlockMutex(SynsMutex * hMutex)
{
	ReleaseMutex(*hMutex);
	return 0;
}

 INT32 WinDestroyMutex(SynsMutex * hMutex)
{
	CloseHandle(*hMutex);
	return 0;
}

typedef struct _tagThreadParam
{
	void *(*func)(void *);
	void *arg;
}ThreadParam;

unsigned WINAPI ThreadStarter(void *data)
{
	ThreadParam *params = (ThreadParam*)data;
	void *ret= params->func(params->arg);
	SynsFree(data);
	return (DWORD)ret;
}

#if defined _WIN32_WCE
#    define _beginthreadex	CreateThread
#    define	_endthreadex	ExitThread
#endif

INT32 WinThreadCreate(SynsThread *th, void *attr, void * (*func)(void *), void *data)
{
    ThreadParam *params=(ThreadParam *)SynsNew(ThreadParam,1);

    params->func = func;
    params->arg	 = data;

	*th = (HANDLE)_beginthreadex( NULL, 0, ThreadStarter, params, 0, NULL);
	return 0;
}
INT32 WinThreadClose(SynsThread t)
{
	CloseHandle(t);
	return 0;
}
INT32 WinThreadJoin(SynsThread thread, void **unused)
{
	if (thread != NULL)
	{
		WaitForSingleObject(thread, INFINITE);
		CloseHandle(thread);
	}
	return 0;
}

INT32 WinInitCond(SynsCond *cond, void *attr)
{
	*cond = CreateEvent(NULL, FALSE, FALSE, NULL);
    return 0;
}

INT32 WinWaitCond(SynsCond* hCond, SynsMutex * hMutex)
{
	//gulp: this is not very atomic ! bug here ?
	WinUnlockMutex(hMutex);	
	WaitForSingleObject(*hCond, INFINITE);
	WinLockMutex(hMutex);
    return 0;
}

INT32 WinTimedWaitCond(SynsCond *hCond, SynsMutex *hMutex, TimeSpec *time)
{
	INT32 result;
	WinUnlockMutex(hMutex);	
	result = WaitForSingleObject(*hCond, (time->ts_sec * 1000) + (time->ts_nsec/1000));
	WinLockMutex(hMutex);
    
	return result;
 }
 INT32 WinSignalCond(SynsCond * hCond)
{
	SetEvent(*hCond);
	return 0;
}

 INT32 WinBoardcastCond(SynsCond * hCond)
{
	WinSignalCond(hCond);
	return 0;
}

 INT32 WinDestroyCond(SynsCond * hCond)
{
	CloseHandle(*hCond);
	return 0;
}
#endif

#if defined(_WIN32) || defined(_WIN32_WCE)
#if defined(_WIN32_WCE)
#include <time.h>

INT32 gettimeofday(struct timeval *tv, void *tz)
{
  DWORD timemillis = GetTickCount();
  tv->tv_sec  = timemillis/1000;
  tv->tv_usec = (timemillis - (tv->tv_sec*1000)) * 1000;
  return 0;
}

#else
INT32 gettimeofday(struct timeval *tv, void* tz) 
{ 
	union 
	{ 
		__int64 ns100; /*time since 1 Jan 1601 in 100ns units */ 
		FILETIME fileTime; 
	} now; 

	GetSystemTimeAsFileTime (&now.fileTime); 
//  modified by hunnad
//	tv->tv_usec = (long) ((now.ns100 / 10LL) % 1000000LL); 
//	tv->tv_sec = (long) ((now.ns100 - 116444736000000000LL) / 10000000LL); 
	tv->tv_usec = (long) ((now.ns100 / 10UL) % 1000000UL); 
	tv->tv_sec = (long) ((now.ns100 - 116444736000000000UL) / 10000000UL); 

	return (0); 
} 

#endif

const char *GetWinSocketError(int error)
{
	static char buf[80];
	
	switch (error)
	{
	case WSANOTINITIALISED:
		return "Windows sockets not initialized : call WSAStartup";
	case WSAEADDRINUSE:	
		return "Local Address already in use";
	case WSAEADDRNOTAVAIL:
		return "The specified address is not a valid address for this machine";
	case WSAEINVAL:		
		return "The socket is already bound to an address.";
	case WSAENOBUFS:	
		return "Not enough buffers available, too many connections.";
	case WSAENOTSOCK:	
		return "The descriptor is not a socket.";
	case WSAECONNRESET:	
		return "Connection reset by peer";
	default :
		sprintf(buf, "Error code : %d", error);
		return buf;
		break;
	}
	
	return buf;
}

#ifdef _WORKAROUND_MINGW32_BUGS
char * WSAAPI gai_strerrorA(int errnum)
{
	return (char*)GettWinSocketError(errnum);
}
#endif

#endif


/*
 * Copyright (c) 2007-2010, 杭州三汇信息工程有限公司
 * All rights reserved.
 *
 * 文件名称: Port.h
 * 文件标识: ****
 * 摘    要: ****
 * 
 * 当前版本: 0.1
 * 完成日期: ***
 */


#ifndef __SYNS_PORT_H
#define __SYNS_PORT_H

#if (!defined(WIN32) && !defined(_WIN32_WCE))
/********************************/
/* definitions for UNIX flavour */
/********************************/

#include <errno.h>
#include <sys/types.h>
#include <pthread.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include<semaphore.h>
//#include <wchar.h>

#ifdef __linux
#include <stdint.h>
#endif

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#if defined(_XOPEN_SOURCE_EXTENDED) || !defined(__hpux)
#include <arpa/inet.h>
#endif

#include <sys/time.h>
#include <netdb.h>

typedef struct { char octet[16]; }				INT128;
typedef INT128 *								PINT128;
typedef struct { unsigned char octet[16]; }		UINT128;
typedef UINT128 *								PUINT128;
#ifndef COMPAT_UNIX_H
typedef __int64_t								INT64;
typedef INT64 *									PINT64;
typedef __uint64_t								UINT64;
typedef UINT64 *								PUINT64;
typedef __int32_t								INT32;
typedef INT32 *									PINT32;
typedef __uint32_t								UINT32;
typedef UINT32 *								PUINT32;
typedef short									INT16;
typedef INT16 *									PINT16;
typedef unsigned short							UINT16;
typedef UINT16 *								PUINT16;
 typedef unsigned int   DWORD;
typedef char									CHAR;
typedef char *									PCHAR;
typedef unsigned char							UCHAR;
typedef UCHAR *									PUCHAR;
typedef short									SHORT;
typedef SHORT *									PSHORT;
typedef unsigned short							USHORT;
typedef USHORT *								PUSHORT;
typedef int										LONG;
typedef LONG *									PLONG;
typedef unsigned int							ULONG;
typedef ULONG *									PULONG;
typedef void									VOID;
typedef void *									PVOID;
typedef PVOID *									PPVOID;
typedef LONG *									LPLONG;


typedef int		BOOL;
#define TRUE    1
#define FALSE   0

#define MAX_PATH 512
#endif

typedef int					SynsSocket;
typedef pthread_t			SynsThread;
typedef pthread_mutex_t		SynsMutex;
typedef pthread_cond_t		SynsCond;
typedef struct timespec		TimeSpec;


#define SynsThreadCreate	pthread_create
#define SynsThreadExit		pthread_exit
#define SynsInitMutex		pthread_mutex_init
#define SynsThreadJoin		SynsThreadJoin
#define SynsLockMutex		pthread_mutex_lock
#define SynsWaitMutex		pthread_mutex_trylock
#define SynsUnlockMutex		pthread_mutex_unlock
#define SynsDestroyMutex	pthread_mutex_destroy
#define SynsInitCond		pthread_cond_init
#define SynsSignalCond		pthread_cond_signal
#define SynsBoardcastCond	pthread_cond_broadcast
#define SynsWaitCond		pthread_cond_wait
//#define SynsTimedWaitCond	pthread_cond_timedwait
#define SynsTimedWaitCond	pthread_cond_timedwait_wrap
#define SynsDestroyCond		pthread_cond_destroy

#ifdef __cplusplus
extern "C" 
{
#endif

INT32 SynsThreadJoin(SynsThread thread, void **ptr);

#ifdef __cplusplus
}
#endif

#define STIMEDOUT			ETIMEDOUT

#ifdef __INTEL_COMPILER
#pragma warning(disable : 111)		// statement is unreachable
#pragma warning(disable : 181)		// argument is incompatible with corresponding format string conversion
#pragma warning(disable : 188)		// enumerated type mixed with another type
#pragma warning(disable : 593)		// variable "xxx" was set but never used
#pragma warning(disable : 810)		// conversion from "int" to "unsigned short" may lose significant bits
#pragma warning(disable : 869)		// parameter "xxx" was never referenced
#pragma warning(disable : 981)		// operands are evaluated in unspecified order
#pragma warning(disable : 1418)		// external function definition with no prior declaration
#pragma warning(disable : 1419)		// external declaration in primary source file
#pragma warning(disable : 1469)		// "cc" clobber ignored
#endif

#define SOCKET_OPTION_VALUE	void *
#define SOCKET_BUFFER		void *

#define GetSocketError() strerror(errno)
#define GetSocketErrorCode() (errno)

//#define likely(x)	__builtin_expect(!!(x), 1)
//#define unlikely(x)	__builtin_expect(!!(x), 0)
#define likely(x)	x
#define unlikely(x)	x
#define stricmp strcasecmp
#define strnicmp strncasecmp

#else /* WIN32 || WIN32_WCE */
/*********************************/
/* definitions for WIN32 flavour */
/*********************************/

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#pragma comment(lib, "ws2_32.lib")

#ifndef _WINSOCKAPI_
	#include <winsock2.h>
	#include <ws2tcpip.h>
	#define _WINSOCKAPI_
#endif

typedef struct { char octet[16]; }				INT128;
typedef INT128 *								PINT128;
typedef struct { unsigned char octet[16]; }		UINT128;
typedef UINT128 *								PUINT128;
typedef __int64									INT64;
typedef INT64 *									PINT64;
typedef unsigned __int64						UINT64;
typedef UINT64 *								PUINT64;
typedef int										INT32;
typedef INT32 *									PINT32;
typedef unsigned int							UINT32;
typedef UINT32 *								PUINT32;
typedef short									INT16;
typedef INT16 *									PINT16;
typedef unsigned short							UINT16;
typedef UINT16 *								PUINT16;
typedef char									CHAR;
typedef char *									PCHAR;
typedef unsigned char							UCHAR;
typedef UCHAR *									PUCHAR;
typedef short									SHORT;
typedef SHORT *									PSHORT;
typedef unsigned short							USHORT;
typedef USHORT *								PUSHORT;
typedef long									LONG;        //int 的话 编译不下去
typedef LONG *									PLONG;
typedef unsigned long							ULONG;
typedef ULONG *									PULONG;

/* typedef __int16	INT16; */

#define vsnprintf	_vsnprintf
#define srandom		srand
#define random		rand

typedef SOCKET SynsSocket;
typedef struct
{
	LONG       ts_sec;
	LONG       ts_nsec;
}TimeSpec;

typedef int	 socklen_t;

typedef HANDLE SynsCond;
typedef HANDLE SynsMutex;
typedef HANDLE SynsThread;
#define SynsThreadCreate	WinThreadCreate
#define SynsThreadExit		WinThreadClose
#define SynsThreadJoin		WinThreadJoin
#define SynsInitMutex		WinInitMutex
#define SynsLockMutex		WinLockMutex
#define SynsWaitMutex		WinWaitkMutex
#define SynsUnlockMutex		WinUnlockMutex
#define SynsDestroyMutex	WinDestroyMutex
#define SynsInitCond		WinInitCond
#define SynsSignalCond		WinSignalCond
#define SynsBoardcastCond	WinBoardcastCond
#define SynsWaitCond		WinWaitCond
#define SynsTimedWaitCond   WinTimedWaitCond
#define SynsDestroyCond		WinDestroyCond

#define STIMEDOUT			WAIT_TIMEOUT

#ifdef __cplusplus
extern "C" 
{
#endif

INT32 WinInitMutex(SynsMutex *m, void *attr_unused);
INT32 WinLockMutex(SynsMutex *mutex);
INT32 WinWaitkMutex(SynsMutex *mutex);
INT32 WinUnlockMutex(SynsMutex *mutex);
INT32 WinDestroyMutex(SynsMutex *mutex);
INT32 WinThreadCreate(SynsThread *t, void *attr_unused, void *(*func)(void*), void *arg); 
INT32 WinThreadJoin(SynsThread thread, void **unused);
INT32 WinInitCond(SynsCond *cond, void *attr_unused);
INT32 WinWaitCond(SynsCond * cond, SynsMutex * mutex);
INT32 WinTimedWaitCond(SynsCond * cond, SynsMutex * mutex, TimeSpec * time);
INT32 WinSignalCond(SynsCond * cond);
INT32 WinBoardcastCond(SynsCond * cond);
INT32 WinDestroyCond(SynsCond * cond);
INT32 WinThreadClose(SynsThread t);
#define SOCKET_OPTION_VALUE	char *
#define inline			__inline

const char *GetWinSocketError(int error);
#define GetSocketErrorCode() WSAGetLastError()
#define GetSocketError() GetWinSocketError(WSAGetLastError())

#define snprintf _snprintf
#define strcasecmp _stricmp

int gettimeofday (struct timeval *tv, void* tz);
int inet_aton(const char * cp, struct in_addr * addr);

#ifdef _WORKAROUND_MINGW32_BUGS
char * WSAAPI gai_strerror(int errnum);
#endif

#ifdef __cplusplus
}
#endif

#define likely(x)	x
#define unlikely(x)	x

#endif /* end start WIN32 || WIN32_WCE */

#ifndef MIN
#define MIN(a,b) (((a)>(b)) ? (b) : (a))
#endif
#ifndef MAX
#define MAX(a,b) (((a)>(b)) ? (a) : (b))
#endif


#ifdef __cplusplus
extern "C"
{
#endif

#ifndef MEMORYTEST
void*	SynsMalloc(size_t sz);
void	SynsFree(void *ptr);
void*	SynsRealloc(void *ptr, size_t sz);
void*	SynsMalloc0(size_t sz);
char*	SynsStrdup(const char *tmp);
#endif

void	SynsSleep(INT32 useconds);
#define SynsNew(type, count)		SynsMalloc(sizeof(type)*(count))
#define SynsNew0(type, count)	SynsMalloc0(sizeof(type)*(count))

int CloseSocket(SynsSocket sock);
int SetNonBlockingSocket(SynsSocket sock);
int SetBlockingSocket(SynsSocket sock);

char *SynsStrndup(const char *str,int n);
char *SynsStrdupPrintf(const char *fmt,...);
#ifdef __linux
int pthread_cond_timedwait_wrap (pthread_cond_t * pcond, pthread_mutex_t *pmutex, struct timespec * pabstime);
#endif

#ifdef __cplusplus
}
#endif

#ifndef DATA_PACKAGES_STATIC
//#define DATA_PACKAGES_STATIC
#endif

#endif // __SYNS_PORT_H

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           MediaOs.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description:    This file contains the OCTASIC Kernel NT porting definitions

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 40758 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __MEDIA_OS_H__
#define __MEDIA_OS_H__

#ifdef WIN32

#if _MSC_VER < 1300
#define cMSDEV6_COMPILATION
#endif

#include <wchar.h>

#endif

#include "../../include/octdev_types.h"        

#include <string.h>
#include <stdio.h>
#include <stdlib.h>


#ifdef __cplusplus
extern "C" {                                    /* Assume C declarations for C++ */
#endif /* __cplusplus */


typedef void         *PVOID;
typedef PVOID         tMEDIA_OS_LOCK,     *tPMEDIA_OS_LOCK;
typedef unsigned int  tMEDIA_OS_RESULT,   *tPMEDIA_OS_RESULT;
typedef PVOID	      tMEDIA_OS_SYNC_SIG, *tPMEDIA_OS_SYNC_SIG;

#ifndef OUT
#define OUT
#endif

#ifndef IN
#define IN
#endif

#ifndef VOID
#define VOID void
#endif

#ifndef NULL
#ifdef __cplusplus
#define NULL    0
#else
#define NULL    ((void *)0)
#endif
#endif


typedef char *PSZ;

#define mOCTMEDIA_UNREFERENCED_PARAMETER(P) { (void)(P); }

#ifndef FALSE
#define FALSE               0
#endif

#ifndef TRUE
#define TRUE                1
#endif

#ifndef MAX
#define MAX(a,b)            (((a) > (b)) ? (a) : (b))
#endif

#ifndef MIN
#define MIN(a,b)            (((a) < (b)) ? (a) : (b))
#endif

#ifndef ABS
#define ABS(a)              (((a) < 0) ? -(a) : (a))
#endif

/*  Assert related functions */
#ifdef OCTMEDIA_OPT_ASSERT
#define	mMEDIA_DEBUG( __Debug ) __Debug
#include <assert.h>
#ifndef OCT_OPT_REMOVE_INTERNAL_COMMENTS
#ifdef WIN32
#define	mMEDIA_DEBUG_ASSERT( _f_fCondition )   \
    do{ if ( !(_f_fCondition) ){ _asm{ int 3} }}while(0)
#else  /* !WIN32 */
#define	mMEDIA_DEBUG_ASSERT( _f_fCondition )            \
    do{ if ( !(_f_fCondition) ){ __asm__("int $0x03");}}while(0)
#endif /* WIN32 */
#else
#define	mMEDIA_DEBUG_ASSERT( _f_fCondition ) assert( _f_fCondition )
#endif

#else /* !OCTMEDIA_OPT_ASSERT */

#define	mMEDIA_DEBUG_ASSERT( _f_fCondition ) 
#define	mMEDIA_DEBUG( __Debug )

#endif /* OCTMEDIA_OPT_ASSERT */

/*----------------------------------------------------------------------------
	Semaphore functions 
----------------------------------------------------------------------------*/

tMEDIA_OS_RESULT MediaOsCreateLock( OUT tPMEDIA_OS_LOCK f_pLock );

tMEDIA_OS_RESULT MediaOsFreeLock( IN tMEDIA_OS_LOCK f_Lock );

tMEDIA_OS_RESULT MediaOsWaitLock( IN tMEDIA_OS_LOCK f_Lock,  
		                          IN tOCT_UINT32 f_ulMaxWait );

tMEDIA_OS_RESULT MediaOsReleaseLock( IN tMEDIA_OS_LOCK f_Lock );


tMEDIA_OS_RESULT MediaOsCreateSyncSignal( OUT tPMEDIA_OS_SYNC_SIG f_pSig );

tMEDIA_OS_RESULT MediaOsWaitSyncSignal( IN tMEDIA_OS_SYNC_SIG f_Sig, 
										IN tOCT_UINT32 f_ulMaxWait );

tMEDIA_OS_RESULT MediaOsSetSyncSignal( IN tMEDIA_OS_SYNC_SIG f_Sig );

tMEDIA_OS_RESULT MediaOsFreeSyncSignal( IN tMEDIA_OS_SYNC_SIG f_Sig );


/*--------------------------------------------------------------------------
	Os services
----------------------------------------------------------------------------*/

VOID  MediaOsInitCriticalSection(    VOID );
VOID  MediaOsEnterCriticalSection(   VOID );
VOID  MediaOsLeaveCriticalSection(   VOID );


tMEDIA_OS_RESULT	 MediaOsCreateThread( IN PSZ f_pszName,
								          IN VOID f_pfnThreadFunc( VOID *), 
								          IN tOCT_UINT32 f_ulPrio, 
								          IN PVOID f_pArg1,
								          IN tOCT_UINT32 f_ulStackSize,
								          OUT tOCT_UINT32 * f_pulThreadId );

tMEDIA_OS_RESULT	 MediaOsKillThread(   IN tOCT_UINT32 f_ulThreadId  );



tOCT_UINT32	MediaOsGetTimeMs( VOID );
tOCT_UINT32	MediaOsGetTimeUs( VOID );


tOCT_INT32 MediaOsSleepMs( tOCT_UINT32 f_ulSleepMs );


#ifdef WIN32

/* Windows reduce stat function */
int    OctmediaOsStat(const char * f_szPath , struct stat * f_pStatStruct );

#endif


/*--------------------------------------------------------------------------
	ID values
----------------------------------------------------------------------------*/

#define cMEDIA_OS_INVALID_LOCK		    	0

/*--------------------------------------------------------------------------
	Wait options
----------------------------------------------------------------------------*/

#define cMEDIA_OS_NO_WAIT			        0			/* Do not wait */
#define cMEDIA_OS_WAIT_FOREVER		        0xffffffff	/* Wait forever */

/*----------------------------------------------------------------------------
	Thread priorities
----------------------------------------------------------------------------*/

#define cMEDIA_OS_THREADPRIO_NORMAL		    0
#define cMEDIA_OS_THREADPRIO_LOW			1
#define cMEDIA_OS_THREADPRIO_HIGH			2
#define cMEDIA_OS_THREADPRIO_INTERRUPT	    3		    /* Thread only ... not for taskEx */

/*----------------------------------------------------------------------------
	Thread size
----------------------------------------------------------------------------*/

#define cMEDIA_OS_DEFAULT_THREAD_STACK_SIZE	0


/*----------------------------------------------------------------------------
	Return codes
----------------------------------------------------------------------------*/

#define cMEDIA_OS_RC_BASE


#define	cMEDIA_OS_RC_OK				    	0
#define cMEDIA_OS_RC_BAD_PARAM				(cMEDIA_OS_RC_BASE+0x01)
#define cMEDIA_OS_RC_NO_MEMORY				(cMEDIA_OS_RC_BASE+0x02)
#define cMEDIA_OS_RC_NO_TASKCB				(cMEDIA_OS_RC_BASE+0x03)
#define cMEDIA_OS_RC_BAD_TASKID		    	(cMEDIA_OS_RC_BASE+0x04)
#define cMEDIA_OS_RC_QUEUE_CORRUPTED		(cMEDIA_OS_RC_BASE+0x05)
#define cMEDIA_OS_RC_NOT_FOUND				(cMEDIA_OS_RC_BASE+0x06)
#define cMEDIA_OS_RC_NO_TIMERCB			    (cMEDIA_OS_RC_BASE+0x07)
#define cMEDIA_OS_RC_TIMER_ALREADY_ACTIVE 	(cMEDIA_OS_RC_BASE+0x08)
#define cMEDIA_OS_RC_TIMER_NOT_FOUND		(cMEDIA_OS_RC_BASE+0x09)
#define cMEDIA_OS_RC_BAD_TIMER_ID		    (cMEDIA_OS_RC_BASE+0x0A)
#define cMEDIA_OS_RC_TIMER_NOT_ACTIVE		(cMEDIA_OS_RC_BASE+0x0B)
#define cMEDIA_OS_RC_INTERNAL_ERROR		    (cMEDIA_OS_RC_BASE+0x0C)
#define cMEDIA_OS_RC_BAD_OFFSET			    (cMEDIA_OS_RC_BASE+0x0D)
#define cMEDIA_OS_RC_BAD_POOL				(cMEDIA_OS_RC_BASE+0x0E)
#define cMEDIA_OS_RC_MSGPOOL_EMPTY			(cMEDIA_OS_RC_BASE+0x0F)
#define cMEDIA_OS_RC_LEN_EXCEEDS_POOL_MAX	(cMEDIA_OS_RC_BASE+0x10)
#define cMEDIA_OS_RC_NOT_INITIALIZED		(cMEDIA_OS_RC_BASE+0x11)
#define cMEDIA_OS_RC_TOO_MANY_SEGMENTS		(cMEDIA_OS_RC_BASE+0x12)
#define cMEDIA_OS_RC_NO_LOCKCB				(cMEDIA_OS_RC_BASE+0x13)
#define cMEDIA_OS_RC_BAD_LOCK				(cMEDIA_OS_RC_BASE+0x14)
#define cMEDIA_OS_RC_TIMEOUT				(cMEDIA_OS_RC_BASE+0x15)
#define cMEDIA_OS_RC_NOT_SUPPORTED			(cMEDIA_OS_RC_BASE+0x16)
#define cMEDIA_OS_RC_CONTEXT_ALREADY_EXIST	(cMEDIA_OS_RC_BASE+0x17)
#define cMEDIA_OS_RC_NO_CONTEXT			    (cMEDIA_OS_RC_BASE+0x18)
#define cMEDIA_OS_RC_IPC_ALREADY_EXIST		(cMEDIA_OS_RC_BASE+0x19)
#define cMEDIA_OS_RC_REMOTE_IPC_CLOSED		(cMEDIA_OS_RC_BASE+0x1A)
#define cMEDIA_OS_RC_BUFFER_TOO_SMALL		(cMEDIA_OS_RC_BASE+0x1B)
#define cMEDIA_OS_RC_BUFFER_TOO_BIG		    (cMEDIA_OS_RC_BASE+0x1C)
#define cMEDIA_OS_RC_PROCESS_ALREADY_EXIST	(cMEDIA_OS_RC_BASE+0x1D)
#define cMEDIA_OS_RC_NAME_TOO_LONG			(cMEDIA_OS_RC_BASE+0x1E)
#define cMEDIA_OS_RC_DUPLICATED_PROC_NAME	(cMEDIA_OS_RC_BASE+0x1F)
#define cMEDIA_OS_RC_IPC_MSG_NOT_ENABLED  	(cMEDIA_OS_RC_BASE+0x20)
#define cMEDIA_OS_RC_REMOTE_PROCESS_DEAD	(cMEDIA_OS_RC_BASE+0x21)
#define cMEDIA_OS_RC_NO_LOG_FUNCTION		(cMEDIA_OS_RC_BASE+0x22)
#define cMEDIA_OS_RC_BAD_LOG_LEVEL			(cMEDIA_OS_RC_BASE+0x23)
#define cMEDIA_OS_RC_ALREADY_INITIALIZED  	(cMEDIA_OS_RC_BASE+0x24)
#define cMEDIA_OS_RC_TASK_TERMINATED		(cMEDIA_OS_RC_BASE+0x25)
#define cMEDIA_OS_RC_MSGQ_EMPTY		    	(cMEDIA_OS_RC_BASE+0x26)
#define cMEDIA_OS_RC_MSGBUF_CORRUPTED	    (cMEDIA_OS_RC_BASE+0x27)
#define cMEDIA_OS_RC_MSGBUF_ALREADY_FREE  	(cMEDIA_OS_RC_BASE+0x28)
#define cMEDIA_OS_RC_BAD_MSG_HEADER_LEN	    (cMEDIA_OS_RC_BASE+0x29)
#define cMEDIA_OS_RC_NOMORE_INSTANCE		(cMEDIA_OS_RC_BASE+0x2A)
#define cMEDIA_OS_RC_MSGTRC_ALREADY_STARTED (cMEDIA_OS_RC_BASE+0x2B)
#define cMEDIA_OS_RC_MSGTRC_NOT_STARTED	    (cMEDIA_OS_RC_BASE+0x2C)
#define cMEDIA_OS_RC_MEM_BLK_CORRUPTED 	    (cMEDIA_OS_RC_BASE+0x2D)
#define cMEDIA_OS_RC_MEM_BLK_ALREADY_FREED	(cMEDIA_OS_RC_BASE+0x2E)
#define cMEDIA_OS_RC_ALREADY_STOPPED		(cMEDIA_OS_RC_BASE+0x2F)
#define cMEDIA_OS_RC_BAD_DATAORVERSION		(cMEDIA_OS_RC_BASE+0x30)
#define cMEDIA_OS_RC_UNKNOWN_REQUEST		(cMEDIA_OS_RC_BASE+0x31)
#define cMEDIA_OS_RC_MGMT_TASK_RUNNING		(cMEDIA_OS_RC_BASE+0x32)
#define cMEDIA_OS_RC_BUSY					(cMEDIA_OS_RC_BASE+0x33)
#define cMEDIA_OS_RC_BAD_CONNECTION	    	(cMEDIA_OS_RC_BASE+0x34)
#define cMEDIA_OS_RC_TRANSPORT_ERROR	    (cMEDIA_OS_RC_BASE+0x35)
#define cMEDIA_OS_RC_ENCODE_ERROR		    (cMEDIA_OS_RC_BASE+0x36)
#define cMEDIA_OS_RC_DECODE_ERROR		    (cMEDIA_OS_RC_BASE+0x37)
#define cMEDIA_OS_RC_TRUNC_SIZE_TOO_LARGE	(cMEDIA_OS_RC_BASE+0x38)
#define cMEDIA_OS_RC_NO_MORE_HANDLE	    	(cMEDIA_OS_RC_BASE+0x39)
#define cMEDIA_OS_RC_BAD_MSG_CLASS			(cMEDIA_OS_RC_BASE+0x3A)
#define cMEDIA_OS_RC_MEM_BLK_NO_MORE_SPACE	(cMEDIA_OS_RC_BASE+0x3B)
#define cMEDIA_OS_RC_TOO_MANY_MEM_BLK_MGR	(cMEDIA_OS_RC_BASE+0x3C)
#define cMEDIA_OS_RC_DUPLICATED_MODULE_NAME (cMEDIA_OS_RC_BASE+0x3D)
#define cMEDIA_OS_RC_BAD_PACK_COMPILER_OPT  (cMEDIA_OS_RC_BASE+0x3E)
#define cMEDIA_OS_RC_BAD_FILE_DESCRIPTOR  (cMEDIA_OS_RC_BASE+0x3F)

/*--------------------------------------------------------------------------
	Context Control Block
----------------------------------------------------------------------------*/

typedef struct _MEDIA_OS_CONTEXT_CB_
{
	PVOID	    pUserSection;
	tOCT_UINT32	ulProcessId;
	tOCT_UINT32	ulAlign;			/* To align following info (user section) */

} tMEDIA_OS_CONTEXT_CB, *tPMEDIA_OS_CONTEXT_CB;


#ifdef __cplusplus
}                                               /* End of extern "C" { */
#endif /* __cplusplus */


#endif	/* __MEDIA_OS_H__ */

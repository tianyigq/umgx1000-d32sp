/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           MediaOs.c

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description:    This module contains the Kernel NT-specific functions 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 38828 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*============================ INCLUDE FILES  ============================== */

#include <stdio.h>
#include <stdlib.h>

/* expvoip 1 */

#define CLOCK_REALTIME	0

#define tPMEDIA_OSPORT_THREAD_ENTRY_FUNC(X) 	void (*X) (void*)

#define OSRHL7X_LOG_ERROR( __log )

/* #define __USE_GNU */
/* #define _GNU_SOURCE */
/* #define _SVID_SOURCE */

/* expvoip 1 */
#include <sys/types.h>
#include <pthread.h>

#include <sys/unistd.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/fcntl.h>
#include <sys/stat.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/mman.h>

#include <errno.h>
#include <signal.h>
#include <semaphore.h>
#include <stdint.h>

#include "../../MediaOs.h"

#ifndef _POSIX_SEMAPHORES
  #error "Posix semaphores not supported"
#endif

/* As per man pages, The user should define a union like the following to use it for arguments
   for `semctl'. */
union semun
{
	int val;					/* value for SETVAL**/
	struct semid_ds *buf;		/* buffer for IPC_STAT & IPC_SET*/
	unsigned short int *array;	/* array for GETALL & SETALL*/
	struct seminfo *__buf;		/* buffer for IPC_INFO */
};

/* ============================== DEFINES ================================== */

#define MEDIA_OS_MAGIC_NUMBER		(0x14271106)



/* Macros to to manipulate timespec and timeval entities */
#ifndef MS_TO_TIMESPEC
#define	MS_TO_TIMESPEC(ms, ts) { \
	(ts)->tv_sec = (ms) / 1000; \
	(ts)->tv_nsec = ((ms) % 1000 )*10000;  \
}
#endif

#ifndef TIMEVAL_TO_TIMESPEC
#define	TIMEVAL_TO_TIMESPEC(tv, ts) { \
	(ts)->tv_sec = (tv)->tv_sec; \
	(ts)->tv_nsec = (tv)->tv_usec * 1000; \
}
#endif

#ifndef TIMESPEC_TO_TIMEVAL
#define	TIMESPEC_TO_TIMEVAL(tv, ts) { \
	(tv)->tv_sec = (ts)->tv_sec; \
	(tv)->tv_usec = (ts)->tv_nsec / 1000; \
}
#endif

#ifndef TIMESPEC_ADD
#define	TIMESPEC_ADD(vvp, uvp) { \
	(vvp)->tv_sec += (uvp)->tv_sec; \
	(vvp)->tv_nsec += (uvp)->tv_nsec;  \
	if ((vvp)->tv_nsec >= 1000000000) { \
    	(vvp)->tv_sec++; \
        (vvp)->tv_nsec -= 1000000000; \
	} \
}
#endif

/* =============================== TYPES =================================== */


/* Lock control block */
typedef struct _tOSRHL7X_LOCK_CB_
{
	tOCT_UINT32			ulMagic;
	pthread_mutex_t	PthreadMutex;

} tOSRHL7X_LOCK_CB, *tPOSRHL7X_LOCK_CB;

/* Signal control block */
typedef struct _tOSRHL7X_SIGNAL_CB_
{
	tOCT_UINT32			ulMagic;
	pthread_mutex_t	PthreadMutex;
	pthread_cond_t	PthreadCond;
	long			lSigCount;

} tOSRHL7X_SIGNAL_CB, *tPOSRHL7X_SIGNAL_CB;

/* Parameters given to the thread entry function... */
typedef struct _tOSRHL7X_THREAD_PARMS_
{
	tPMEDIA_OSPORT_THREAD_ENTRY_FUNC	(pfnThreadFunc);
	PVOID						 		 pArg1;

} tOSRHL7X_THREAD_PARMS, *tPOSRHL7X_THREAD_PARMS;

/* ============================== GLOBALS ================================== */


/* Mutex for critical section */
static	pthread_mutex_t					g_CriticalSectionMutex = PTHREAD_MUTEX_INITIALIZER;

/* Store the PID before creating the first thread because getpid return
* the thread ID inj the case of Linux... */
#define OSRHL7X_INVALID_PID				((pid_t)-1)
static pid_t							g_Pid = OSRHL7X_INVALID_PID;

/* =========================== LOCAL FUNCTIONS ============================= */

/*----------------------------------------------------------------------------
	MediaOsSleepMs	:		Sleep the current thread for the specified number
						of millisecond
----------------------------------------------------------------------------*/

tOCT_INT32	MediaOsSleepMs(
							IN tOCT_UINT32 f_ulMilliSeconds
							)
{
	if( 0 == f_ulMilliSeconds )
	{
		usleep( 0 );
	}
	else
	{
		int					rc;
		struct timespec		SleepSpec;
		struct timespec		RemainingSleepSpec;

		SleepSpec.tv_sec = f_ulMilliSeconds / 1000;
		SleepSpec.tv_nsec = ( f_ulMilliSeconds % 1000 ) * 1000000;

		do
		{
			rc = nanosleep( &SleepSpec, &RemainingSleepSpec );
			SleepSpec = RemainingSleepSpec;
		} while( -1 == rc && EINTR == errno );
	}

	return 0;
}

/*----------------------------------------------------------------------------
	MediaOsGetTimeMs	:
----------------------------------------------------------------------------*/
tOCT_UINT32	MediaOsGetTimeMs( VOID )
{
	struct timespec		CurrentTime;
	clock_gettime( CLOCK_REALTIME, &CurrentTime );

	return( (tOCT_UINT32)
		((CurrentTime.tv_sec * 1000)+
		(CurrentTime.tv_nsec / 1000000)) );
}

/*----------------------------------------------------------------------------
	MediaOsGetTimeUs	:
----------------------------------------------------------------------------*/
tOCT_UINT32	MediaOsGetTimeUs( VOID )
{
	struct timespec		CurrentTime;
	clock_gettime( CLOCK_REALTIME, &CurrentTime );

	return( (tOCT_UINT32)
		((CurrentTime.tv_sec * 1000000)+
		(CurrentTime.tv_nsec / 1000)) );
}

/*----------------------------------------------------------------------------
	MediaOsCreateLock	:
----------------------------------------------------------------------------*/

tMEDIA_OS_RESULT	MediaOsCreateLock( 	OUT tPMEDIA_OS_LOCK f_pLock 	)
{
	tMEDIA_OS_RESULT					rc;
	tPOSRHL7X_LOCK_CB			pLock = NULL;



	/* Allocate memory for mutex object */
	pLock = (tPOSRHL7X_LOCK_CB)malloc( sizeof( *pLock ) );
	if( NULL == pLock )
	{
		rc = cMEDIA_OS_RC_NO_MEMORY;
		OSRHL7X_LOG_ERROR( fprintf( stderr, "ERROR:MediaOsCreateLock() 0x%x\n", rc ); )
	}
	else
	{
		pLock->ulMagic			= MEDIA_OS_MAGIC_NUMBER;
		/* Init mutex for fast mutex - no recusivity allowed */
		pLock->PthreadMutex		= (( pthread_mutex_t )PTHREAD_ERRORCHECK_MUTEX_INITIALIZER_NP);

		/* Return lock */
		*f_pLock = (tPMEDIA_OS_LOCK)pLock;

		rc = cMEDIA_OS_RC_OK;
	}

	if( cMEDIA_OS_RC_OK != rc )
	{
		/* Free semaphore memory */
		if( NULL != pLock )
		{
			free( pLock );
		}
	}



	return rc;
}


/*----------------------------------------------------------------------------
	MediaOsFreeLock	:
----------------------------------------------------------------------------*/

tMEDIA_OS_RESULT	MediaOsFreeLock( 	IN tMEDIA_OS_LOCK f_Lock )
{
	tMEDIA_OS_RESULT					rc = cMEDIA_OS_RC_OK;
	int							iRc;
	int							i;
	tPOSRHL7X_LOCK_CB			pLock = (tPOSRHL7X_LOCK_CB )f_Lock;



	/* Check lock exist */
	if ( !pLock
		||
		pLock->ulMagic != MEDIA_OS_MAGIC_NUMBER )
	{
		return cMEDIA_OS_RC_NOT_FOUND;
	}

	/* Destroy mutex object.
	 * Try until noboby holds it or a timeout occurs */
	/* pthread version */
	pthread_mutex_unlock( &pLock->PthreadMutex );
	iRc = pthread_mutex_destroy( &pLock->PthreadMutex );
	for( i = 0;
		 i < 100 && 0 != iRc;
		 i++ )
	{
		usleep( 100 );
		iRc = pthread_mutex_destroy( &pLock->PthreadMutex );
	}

	/* Log an error */
	if( 0 != iRc )
	{
		OSRHL7X_LOG_ERROR( fprintf( stderr, "ERROR:MediaOsFreeLock failed (pthread_mutex_destroy --> iRc=0x%x)\n",  iRc ); )
		rc = cMEDIA_OS_RC_TIMEOUT;
	}

	if ( cMEDIA_OS_RC_OK == rc )
	{
		/* Release mutex memory */
		memset( pLock, 0x0, sizeof(*pLock) );
		free( pLock );
		f_Lock = NULL;
	}



	return rc;
}




/*----------------------------------------------------------------------------
	MediaOsWaitLock	:
----------------------------------------------------------------------------*/

tMEDIA_OS_RESULT	MediaOsWaitLock(		IN tMEDIA_OS_LOCK f_Lock,
								IN tOCT_UINT32 f_ulMaxWait )
{
	int							iRc;
	tOCT_UINT32						ulStartTime;
	tOCT_UINT32						ulElapsedTime = 0;
	tPOSRHL7X_LOCK_CB			pLock = (tPOSRHL7X_LOCK_CB)f_Lock;

	/* Check lock exist */
	if ( !pLock
		||
		pLock->ulMagic != MEDIA_OS_MAGIC_NUMBER )
	{
		return cMEDIA_OS_RC_NOT_FOUND;
	}
	/* Try to lock the mutex */
	ulStartTime = MediaOsGetTimeMs();
	/* pthread version */
	if( cMEDIA_OS_WAIT_FOREVER == f_ulMaxWait )
	{
		iRc = pthread_mutex_lock( &pLock->PthreadMutex );
		if( 0 != iRc )
		{

			return cMEDIA_OS_RC_BAD_LOCK;
		}
	}
	else
	{
		iRc = pthread_mutex_trylock( &pLock->PthreadMutex );
		while( EBUSY == iRc && ulElapsedTime <= f_ulMaxWait )
		{
			usleep( 1000 );
			iRc = pthread_mutex_trylock( &pLock->PthreadMutex );
			ulElapsedTime = MediaOsGetTimeMs() - ulStartTime;
		}

		if( EBUSY == iRc )
		{

			return cMEDIA_OS_RC_TIMEOUT;
		}
	}


	/* Remember to release this lock if the current thread dies */
	/* pthread_cleanup_push( MediaOsReleaseLock, f_Lock );*/


	return cMEDIA_OS_RC_OK;
}

/*----------------------------------------------------------------------------
	MediaOsReleaseLock	:
----------------------------------------------------------------------------*/

tMEDIA_OS_RESULT	MediaOsReleaseLock(
									IN tMEDIA_OS_LOCK f_Lock
									)
{
	int							iRc;
	tPOSRHL7X_LOCK_CB			pLock = (tPOSRHL7X_LOCK_CB)f_Lock;



	/* Check lock exist */
	if ( !pLock
		||
		pLock->ulMagic != MEDIA_OS_MAGIC_NUMBER )
	{
		return cMEDIA_OS_RC_NOT_FOUND;
	}

	/* Forget the release of this lock */
	/* pthread_cleanup_pop( 0 );*/

	/* Unlock the mutex */
	/* pthread version */
	iRc = pthread_mutex_unlock( &pLock->PthreadMutex );
	if( 0 != iRc )
	{

		return cMEDIA_OS_RC_BAD_PARAM;
	}


	return cMEDIA_OS_RC_OK;
}

/*----------------------------------------------------------------------------
	MediaOsInitCriticalSection
----------------------------------------------------------------------------*/
VOID MediaOsInitCriticalSection( VOID )
{

	/* Nothing to do */
	return;
}

/*----------------------------------------------------------------------------
	MediaOsEnterCriticalSection
----------------------------------------------------------------------------*/
VOID MediaOsEnterCriticalSection( VOID )
{
	int					iRc;
	int					i;



	/* Wait until success */
	iRc = pthread_mutex_lock( &g_CriticalSectionMutex );
	for( i = 0;
		 i < 100 && 0 != iRc;
		 i++ )
	{
		usleep( 100 );
		iRc = pthread_mutex_lock( &g_CriticalSectionMutex );
	}

	/* Log an error */
	if( 0 != iRc )
	{
		OSRHL7X_LOG_ERROR( fprintf( stderr, "ERROR:MediaOsEnterCriticalSection failed errno=%d\n",  iRc ); )
	}


	return;
}

/*----------------------------------------------------------------------------
	MediaOsLeaveCriticalSection
----------------------------------------------------------------------------*/
VOID MediaOsLeaveCriticalSection( VOID )
{
	int					iRc;



	iRc = pthread_mutex_unlock( &g_CriticalSectionMutex );
	if( 0 != iRc )
	{
		OSRHL7X_LOG_ERROR( fprintf( stderr, "ERROR:MediaOsLeaveCriticalSection failed errno=%d\n",  iRc ); )
	}


	return;
}

/*----------------------------------------------------------------------------
	_pthread entry function
----------------------------------------------------------------------------*/

static void* _OSRHL7X_ThreadFunction( void*  f_pParms )
{
	tPOSRHL7X_THREAD_PARMS			pParms = (tPOSRHL7X_THREAD_PARMS)f_pParms;

	/* Call the user function */
	pParms->pfnThreadFunc( pParms->pArg1 );

	free( pParms );

	/* Normal return */
	return NULL;
}

/*----------------------------------------------------------------------------
	MediaOsCreateThread	:
----------------------------------------------------------------------------*/

tMEDIA_OS_RESULT	MediaOsCreateThread( 	  IN PSZ f_pszName,
								              IN tPMEDIA_OSPORT_THREAD_ENTRY_FUNC (f_pfnThreadFunc),
								              IN tOCT_UINT32 f_ulPrio,
								              IN PVOID f_pArg1,
								              IN tOCT_UINT32 f_ulStackSize,
								              OUT tOCT_UINT32 * f_pulThreadId )
{
	tMEDIA_OS_RESULT		rc;
	pthread_t				Thread;
	pthread_attr_t			ThreadAttrib;
	size_t					StackSize;
	tOCT_BOOL32				fAttribInitialized = FALSE;
	int						iRc;
	struct sched_param		ShedParms;
	tPOSRHL7X_THREAD_PARMS	pThreadParms = NULL;


	/* Store the PID at the first thread creation */
	if( OSRHL7X_INVALID_PID == g_Pid )
	{
		g_Pid = getpid();
	}

	/* Prepare thread attributes */
	pthread_attr_init( &ThreadAttrib );
	fAttribInitialized = TRUE;

	/* ... stack size*/
	pthread_attr_getstacksize( &ThreadAttrib, &StackSize );
   	if( StackSize < f_ulStackSize)
   	{
    	pthread_attr_setstacksize(&ThreadAttrib, (size_t)f_ulStackSize);
	}

	/* ... priority */
	/* Determinate the normal priority level base on default values */
	iRc = pthread_attr_getschedparam( &ThreadAttrib, &ShedParms );
	if( -1 == iRc )
	{
		OSRHL7X_LOG_ERROR( fprintf( stderr, "ERROR:MediaOsCreateThread failed (pthread_attr_getschedparam iRc=0x%x)\n",  iRc ); )
		rc = cMEDIA_OS_RC_BAD_PARAM;
		goto MediaOsCreateThread_cleanup;
	}

	/* In Linux priority goes from -20 to 20, where 0 is the normal priority
	 * and -20 is the highest */
	switch( f_ulPrio )
	{
		default:
		case cMEDIA_OS_THREADPRIO_NORMAL: break;
		case cMEDIA_OS_THREADPRIO_LOW: ShedParms.sched_priority += 1; break;
		case cMEDIA_OS_THREADPRIO_HIGH: ShedParms.sched_priority -= 1; break;
		case cMEDIA_OS_THREADPRIO_INTERRUPT: ShedParms.sched_priority -= 2; break;
	}
	iRc = pthread_attr_setschedparam(  &ThreadAttrib, &ShedParms );
	if( -1 == iRc )
	{
		OSRHL7X_LOG_ERROR( fprintf( stderr, "ERROR:MediaOsCreateThread failed (pthread_attr_setschedparam iRc=0x%x)\n",  iRc ); )
		rc = cMEDIA_OS_RC_BAD_PARAM;
		goto MediaOsCreateThread_cleanup;
	}

	/* ...Thread is not joinable by the MEDIA_OS architecture */
	iRc = pthread_attr_setdetachstate(	&ThreadAttrib, PTHREAD_CREATE_DETACHED );
	if( -1 == iRc )
	{
		OSRHL7X_LOG_ERROR( fprintf( stderr, "ERROR:MediaOsCreateThread failed (pthread_attr_setdetachstate iRc=0x%x)\n",  iRc ); )
		rc = cMEDIA_OS_RC_BAD_PARAM;
		goto MediaOsCreateThread_cleanup;
	}

	/* Allocate memory for thread parms */
	pThreadParms = (tPOSRHL7X_THREAD_PARMS)malloc( sizeof (*pThreadParms) );
	if( NULL == pThreadParms )
	{
		rc = cMEDIA_OS_RC_NO_MEMORY;
		OSRHL7X_LOG_ERROR( fprintf( stderr, "ERROR:MediaOsCreateThread failed can't allocate memory)\n" ); )
		goto MediaOsCreateThread_cleanup;
	}

	pThreadParms->pfnThreadFunc = f_pfnThreadFunc;
	pThreadParms->pArg1			= f_pArg1;

	/* Start the thread */
	iRc = pthread_create( &Thread, &ThreadAttrib, _OSRHL7X_ThreadFunction, pThreadParms );
	if( -1 == iRc )
	{
		OSRHL7X_LOG_ERROR( fprintf( stderr, "ERROR:MediaOsCreateThread failed (pthread_create iRc=0x%x)\n",  iRc ); )
		rc = cMEDIA_OS_RC_BAD_PARAM;
		goto MediaOsCreateThread_cleanup;
	}

	*f_pulThreadId = ( tOCT_UINT32 )Thread;

	rc = cMEDIA_OS_RC_OK;

MediaOsCreateThread_cleanup:

	if( cMEDIA_OS_RC_OK != rc )
	{
		/* Release thread param memory */
		if( NULL != pThreadParms )
		{
			free( pThreadParms );
		}
	}

	/* Release attrib resources */
	if( fAttribInitialized )
	{
		pthread_attr_destroy( &ThreadAttrib );
	}



	return rc;
}

/*----------------------------------------------------------------------------
	MediaOsKillThread	:
----------------------------------------------------------------------------*/

tMEDIA_OS_RESULT	MediaOsKillThread(
								IN tOCT_UINT32 f_ulThreadId
								  )
{
	int				iRc;



	iRc = pthread_cancel( (pthread_t)f_ulThreadId );
	if( 0 != iRc)
	{
		OSRHL7X_LOG_ERROR( fprintf( stderr, "ERROR:MediaOsKillThread failed iRc=0x%x\n",  iRc ); )
		return cMEDIA_OS_RC_BAD_TASKID;
	}


	return cMEDIA_OS_RC_OK;
}

/*----------------------------------------------------------------------------
	MediaOsGetCurrentTaskId	:
----------------------------------------------------------------------------*/

tOCT_UINT32			MediaOsGetCurrentTaskId( VOID )
{

	return ( tOCT_UINT32 )pthread_self();
}

/*----------------------------------------------------------------------------
	MediaOsGetCurrentThreadId	:
----------------------------------------------------------------------------*/

tOCT_UINT32			MediaOsGetCurrentThreadId( VOID )
{

	return ( tOCT_UINT32 )pthread_self();
}

/*----------------------------------------------------------------------------
	MediaOsThreadIdVerify	:
----------------------------------------------------------------------------*/

tMEDIA_OS_RESULT	MediaOsThreadIdVerify(
								   IN tOCT_UINT32 f_ulThreadId
								   )
{

	return( cMEDIA_OS_RC_OK );
}

/*----------------------------------------------------------------------------
	MediaOsCreateSyncSignal	: 
----------------------------------------------------------------------------*/

tMEDIA_OS_RESULT MediaOsCreateSyncSignal( OUT tPMEDIA_OS_SYNC_SIG f_pSig )
{
	tMEDIA_OS_RESULT		rc;

	if ( f_pSig )
	{
		tPOSRHL7X_SIGNAL_CB			pSignal = NULL;


		/* Allocate memory for mutex object */
		pSignal = (tPOSRHL7X_SIGNAL_CB)malloc( sizeof( *pSignal ) );
		if( NULL == pSignal )
		{
			rc = cMEDIA_OS_RC_NO_MEMORY;
		}
		else
		{
			pSignal->ulMagic			= MEDIA_OS_MAGIC_NUMBER;
			pSignal->lSigCount			= 0;
			/* Init mutex for fast mutex - no recusivity allowed */
			pSignal->PthreadCond		= (pthread_cond_t)PTHREAD_COND_INITIALIZER;
			pSignal->PthreadMutex		= (pthread_mutex_t)PTHREAD_ERRORCHECK_MUTEX_INITIALIZER_NP;

			/* Return lock */
			*f_pSig = (PVOID)pSignal;

			rc = cMEDIA_OS_RC_OK;
		}

		if( cMEDIA_OS_RC_OK != rc )
		{
			/* Free signal memory */
			if( NULL != pSignal )
			{
				free( pSignal );
			}
		}
	}
	else
	{
		rc = cMEDIA_OS_RC_BAD_PARAM;
	}

	return( rc );
}

/*----------------------------------------------------------------------------
	MediaOsWaitSyncSignal	: 
----------------------------------------------------------------------------*/

tMEDIA_OS_RESULT MediaOsWaitSyncSignal( IN tMEDIA_OS_SYNC_SIG f_Sig, 
										IN tOCT_UINT32        f_ulMaxWait )
{
	tMEDIA_OS_RESULT	Rc;


	if ( f_Sig > 0  )
	{
		int							iRc;
		tPOSRHL7X_SIGNAL_CB			pSignal = (tPOSRHL7X_SIGNAL_CB)f_Sig;


		/* Check lock exist */
		if ( !pSignal
			||
			pSignal->ulMagic != MEDIA_OS_MAGIC_NUMBER )
		{
			return cMEDIA_OS_RC_NOT_FOUND;
		}
		/* pthread version */
		if( cMEDIA_OS_WAIT_FOREVER == f_ulMaxWait )
		{
			pthread_mutex_lock( &pSignal->PthreadMutex );
			if ( !pSignal->lSigCount )
			{
				pthread_cond_wait( &pSignal->PthreadCond, &pSignal->PthreadMutex );
			}
			pSignal->lSigCount = 0;
			pthread_mutex_unlock( &pSignal->PthreadMutex );
		}
		else
		{
			struct timespec ts_timeout;
			struct timeval	tv_now;
			long            usec;      /* microseconds of target time */

			/* Fill the timeout structure */
			gettimeofday(&tv_now, NULL);
			usec = tv_now.tv_usec + (f_ulMaxWait * 1000); /* milli to micro */
			ts_timeout.tv_sec = tv_now.tv_sec + (usec / 1000000); /* micro to sec */
			ts_timeout.tv_nsec = (usec % 1000000) * 1000;     /* micro to nano */

			iRc = 0;
			pthread_mutex_lock( &pSignal->PthreadMutex );
			if ( !pSignal->lSigCount )
			{
				do
				{
					iRc = pthread_cond_timedwait(
								&pSignal->PthreadCond,
								&pSignal->PthreadMutex,
								&ts_timeout );

				} while ( EINTR == iRc );
			}
			if ( iRc == 0 )
			{
				pSignal->lSigCount = 0;
			}

			pthread_mutex_unlock( &pSignal->PthreadMutex );

			if( ETIMEDOUT == iRc )
			{

				return cMEDIA_OS_RC_TIMEOUT;
			}
		}
	}
	else
	{
		Rc = cMEDIA_OS_RC_BAD_LOCK;
	}

	return( Rc );
}

/*----------------------------------------------------------------------------
	MediaOsSetSyncSignal	: 
----------------------------------------------------------------------------*/

tMEDIA_OS_RESULT MediaOsSetSyncSignal( IN tMEDIA_OS_SYNC_SIG f_Sig )
{
	tMEDIA_OS_RESULT		Rc = cMEDIA_OS_RC_OK;
	

	if ( f_Sig > 0  )
	{
		tPOSRHL7X_SIGNAL_CB			pSignal = (tPOSRHL7X_SIGNAL_CB)f_Sig;


		/* Check lock exist */
		if ( !pSignal
			||
			pSignal->ulMagic != MEDIA_OS_MAGIC_NUMBER )
		{
			return cMEDIA_OS_RC_NOT_FOUND;
		}

		/* Unlock the mutex */
		pthread_mutex_lock( &pSignal->PthreadMutex );
		pSignal->lSigCount = 1;
		pthread_cond_signal( &pSignal->PthreadCond );
		pthread_mutex_unlock( &pSignal->PthreadMutex );
	}
	else
	{
		Rc = cMEDIA_OS_RC_BAD_LOCK;
	}

	return( Rc );
}

/*----------------------------------------------------------------------------
	MediaOsFreeSyncSignal	: 
----------------------------------------------------------------------------*/

tMEDIA_OS_RESULT MediaOsFreeSyncSignal( IN tMEDIA_OS_SYNC_SIG f_Sig )
{
	tMEDIA_OS_RESULT		Rc = cMEDIA_OS_RC_OK;


	if ( f_Sig > 0  )
	{
		int							iRc;
		int							i;
		tPOSRHL7X_SIGNAL_CB			pSignal = ( tPOSRHL7X_SIGNAL_CB )f_Sig;

		/* Check lock exist */
		if ( !pSignal
			||
			pSignal->ulMagic != MEDIA_OS_MAGIC_NUMBER )
		{
			return cMEDIA_OS_RC_NOT_FOUND;
		}


		/* Destroy signal object.
		 * Try until noboby holds it or a timeout occurs */
		/* pthread version */
		iRc = pthread_cond_destroy( &pSignal->PthreadCond );
		for( i = 0;
			 i < 100 && 0 != iRc;
			 i++ )
		{
			usleep( 100 );
			iRc = pthread_cond_destroy( &pSignal->PthreadCond );
		}

		if( 0 != iRc )
		{
			OSRHL7X_LOG_ERROR( fprintf( stderr, "ERROR:_os_FreeSyncSignal failed (pthread_cond_destroy --> iRc=0x%x)\n",  iRc ); )
			Rc = cMEDIA_OS_RC_TIMEOUT;
		}
		else
		{
			iRc = pthread_mutex_destroy( &pSignal->PthreadMutex );
			for( i = 0;
				 i < 100 && 0 != iRc;
				 i++ )
			{
				usleep( 100 );
				iRc = pthread_mutex_destroy( &pSignal->PthreadMutex );
			}

			if( 0 != iRc )
			{
				OSRHL7X_LOG_ERROR( fprintf( stderr, "ERROR:_os_FreeSyncSignal failed (pthread_mutex_destroy --> iRc=0x%x)\n",  iRc ); )
				if( cMEDIA_OS_RC_OK == Rc )
					Rc = cMEDIA_OS_RC_TIMEOUT;
			}
		}

		if ( cMEDIA_OS_RC_OK == Rc )
		{
			memset( pSignal, 0x0, sizeof(*pSignal) );
			/* Release mutex memory */
			free( pSignal );
			f_Sig = NULL;
		}
	}
	else
	{
		Rc = cMEDIA_OS_RC_BAD_LOCK;
	}

	return( Rc );
}

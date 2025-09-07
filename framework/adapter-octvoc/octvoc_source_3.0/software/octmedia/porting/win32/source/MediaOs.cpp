/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           MediaOs.c

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description:    This module contains the Kernel NT-specific functions 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 40758 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*--------------------------------------------------------------------------
	Includes
----------------------------------------------------------------------------*/
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <process.h>
#include <stddef.h>
#include <stdlib.h>
#include <time.h>

#include "../../MediaOs.h"


/*--------------------------------------------------------------------------
	Globals
----------------------------------------------------------------------------*/

static tPMEDIA_OS_CONTEXT_CB	g_pCurrentContext = NULL;
static CRITICAL_SECTION			g_CriticalSection;
static LONG						g_fInitCriticalSection;
static tMEDIA_OS_LOCK			g_SmemHandleLock;


/*--------------------------------------------------------------------------
	MediaOsSleepMs
----------------------------------------------------------------------------*/
tOCT_INT32 MediaOsSleepMs( tOCT_UINT32 f_ulSleepMs )
{
	SleepEx( f_ulSleepMs, 0 );
	return 0;
}

/*--------------------------------------------------------------------------
	OctOsalGetTimeMs
----------------------------------------------------------------------------*/
unsigned int MediaOsGetTimeMs( )
{

	LARGE_INTEGER liTicksPerSecond;
	LARGE_INTEGER liCurTicks;

	QueryPerformanceFrequency(&liTicksPerSecond);
	QueryPerformanceCounter(&liCurTicks); 

	return (tOCT_UINT32)((liCurTicks.QuadPart)/(liTicksPerSecond.QuadPart/1000)&0xFFFFFFFF);
}

/*--------------------------------------------------------------------------
	MediaOsGetTimeUs
----------------------------------------------------------------------------*/
unsigned int MediaOsGetTimeUs( )
{

	LARGE_INTEGER liTicksPerSecond;
	LARGE_INTEGER liCurTicks;

	QueryPerformanceFrequency(&liTicksPerSecond);
	QueryPerformanceCounter(&liCurTicks); 

	return (tOCT_UINT32)((liCurTicks.QuadPart)/(liTicksPerSecond.QuadPart/1000000)&0xFFFFFFFF);
}

/*----------------------------------------------------------------------------
	MediaOsCreateLock	: 
----------------------------------------------------------------------------*/

tMEDIA_OS_RESULT MediaOsCreateLock( OUT tPMEDIA_OS_LOCK f_pLock )
{
	tMEDIA_OS_RESULT Rc;
	HANDLE			 hLockSem;
	tOCT_UINT32      ulSizeofHandle =  sizeof(HANDLE);

	if ( sizeof(*f_pLock) < ulSizeofHandle )		
	{	/* UNEXPECTED! */
		return( cMEDIA_OS_RC_INTERNAL_ERROR );

	}

	hLockSem = CreateSemaphore( NULL, 0, 1, NULL );

	if ( hLockSem != NULL )
	{
		ReleaseSemaphore( hLockSem, 1, NULL );
		
		*f_pLock = (tMEDIA_OS_LOCK)hLockSem;

		Rc = cMEDIA_OS_RC_OK;
	}
	else
	{
		Rc = cMEDIA_OS_RC_NO_LOCKCB;
	}

	return( Rc );
}

/*----------------------------------------------------------------------------
	MediaOsFreeLock	: 
----------------------------------------------------------------------------*/
#ifdef OCT_OPT_OS_LOCK_POINTER
tMEDIA_OS_RESULT MediaOsFreeLockEx( 
	                               IN tMEDIA_OS_LOCK *	f_pLock
                                  )
#endif /* OCT_OPT_OS_LOCK_POINTER */

#ifndef OCT_OPT_OS_LOCK_POINTER
tMEDIA_OS_RESULT MediaOsFreeLock( 
	                             IN tMEDIA_OS_LOCK		f_Lock
                                )
#endif /* OCT_OPT_OS_LOCK_POINTER */
{
	tMEDIA_OS_RESULT Rc;
	HANDLE		     hSem;
	DWORD			 dwInf;
    BOOL			 fRc;
    DWORD			 dwLastError;
	

#ifdef OCT_OPT_OS_LOCK_POINTER
	hSem = (HANDLE) (*f_pLock);
#endif /* OCT_OPT_OS_LOCK_POINTER */

#ifndef OCT_OPT_OS_LOCK_POINTER
	hSem = (HANDLE) f_Lock;
#endif /* OCT_OPT_OS_LOCK_POINTER */

	if( ( hSem != NULL ) &&
		GetHandleInformation( hSem, &dwInf ) )
	{
        fRc = CloseHandle( hSem );
        if( fRc )
        {
            Rc = cMEDIA_OS_RC_OK;
        }
        else 
        {
		    dwLastError = GetLastError();
		    switch( dwLastError )
		    {
            case cMEDIA_OS_RC_OK:
		    default:
			    Rc = cMEDIA_OS_RC_INTERNAL_ERROR;
			    break;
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
	MediaOsWaitLock	: 
----------------------------------------------------------------------------*/
#ifdef OCT_OPT_OS_LOCK_POINTER
tMEDIA_OS_RESULT MediaOsWaitLockEx(		
	                               IN tMEDIA_OS_LOCK *	f_pLock, 
	                               IN UINT32			f_ulMaxWait
                                  )
#endif /* OCT_OPT_OS_LOCK_POINTER */

#ifndef OCT_OPT_OS_LOCK_POINTER
tMEDIA_OS_RESULT MediaOsWaitLock(		
	                             IN tMEDIA_OS_LOCK	f_Lock, 
	                             IN UINT32			f_ulMaxWait
                                )
#endif /* OCT_OPT_OS_LOCK_POINTER */
{
	tMEDIA_OS_RESULT Rc;
	HANDLE			 hLockSem;
	DWORD			 dwWaitTime;
	DWORD			 dwRc;

#ifdef OCT_OPT_OS_LOCK_POINTER
	if ( NULL == f_pLock || *f_pLock == cMEDIA_OS_INVALID_LOCK )
#endif /* OCT_OPT_OS_LOCK_POINTER */

#ifndef OCT_OPT_OS_LOCK_POINTER
	if ( f_Lock == cMEDIA_OS_INVALID_LOCK )
#endif /* OCT_OPT_OS_LOCK_POINTER */
	{
		return( cMEDIA_OS_RC_BAD_LOCK );
	}

	if ( f_ulMaxWait == cMEDIA_OS_WAIT_FOREVER )
	{
		dwWaitTime = INFINITE;
	}
	else
	{
		dwWaitTime = f_ulMaxWait;
	}

#ifdef OCT_OPT_OS_LOCK_POINTER
	hLockSem = (HANDLE)(*f_pLock);
#endif /* OCT_OPT_OS_LOCK_POINTER */

#ifndef OCT_OPT_OS_LOCK_POINTER
	hLockSem = (HANDLE)f_Lock;
#endif /* OCT_OPT_OS_LOCK_POINTER */

	dwRc = WaitForSingleObject( hLockSem, dwWaitTime );

	switch( dwRc )
	{
	case WAIT_OBJECT_0:
		Rc = cMEDIA_OS_RC_OK;
		break;
	case WAIT_TIMEOUT:
		Rc = cMEDIA_OS_RC_TIMEOUT;
		break;
	default:
		Rc = cMEDIA_OS_RC_INTERNAL_ERROR;
		break;
	}

	return( Rc );
}

/*----------------------------------------------------------------------------
	MediaOsReleaseLock	: 
----------------------------------------------------------------------------*/
#ifdef OCT_OPT_OS_LOCK_POINTER
tMEDIA_OS_RESULT MediaOsReleaseLockEx(	
	                                  IN tMEDIA_OS_LOCK *	f_pLock
                                     )
#endif /* OCT_OPT_OS_LOCK_POINTER */

#ifndef OCT_OPT_OS_LOCK_POINTER
tMEDIA_OS_RESULT MediaOsReleaseLock(	
	                                IN tMEDIA_OS_LOCK		f_Lock
                                   )
#endif /* OCT_OPT_OS_LOCK_POINTER */
{
	tMEDIA_OS_RESULT Rc;
	HANDLE			 hLockSem;
	BOOL			 fRc;
	DWORD			 dwLastError;

#ifdef OCT_OPT_OS_LOCK_POINTER
	if ( NULL == f_pLock || *f_pLock == cMEDIA_OS_INVALID_LOCK )
#endif /* OCT_OPT_OS_LOCK_POINTER */

#ifndef OCT_OPT_OS_LOCK_POINTER
	if ( f_Lock == cMEDIA_OS_INVALID_LOCK )
#endif /* OCT_OPT_OS_LOCK_POINTER */
	{
		return( cMEDIA_OS_RC_BAD_LOCK );
	}

#ifdef OCT_OPT_OS_LOCK_POINTER
	hLockSem = (HANDLE)(*f_pLock);
#endif /* OCT_OPT_OS_LOCK_POINTER */

#ifndef OCT_OPT_OS_LOCK_POINTER
	hLockSem = (HANDLE)f_Lock;
#endif /* OCT_OPT_OS_LOCK_POINTER */

	fRc = ReleaseSemaphore( hLockSem, 1, NULL );

	if ( fRc )
	{
		Rc = cMEDIA_OS_RC_OK;
	}
	else
	{
		dwLastError = GetLastError();
		switch( dwLastError )
		{
        case cMEDIA_OS_RC_OK:
		default:
			Rc = cMEDIA_OS_RC_INTERNAL_ERROR;
			break;
		}
	}

	return( Rc );
}

/*----------------------------------------------------------------------------
	MediaOsInitCriticalSection
----------------------------------------------------------------------------*/
VOID MediaOsInitCriticalSection( VOID )
{
	/* Use InterlockedIncrement and InterlockedDecrement to avoid 
		multi init ... 	*/

	if( InterlockedIncrement( &g_fInitCriticalSection ) != 1 )
	{
		/* somebody else did it */
		InterlockedDecrement( &g_fInitCriticalSection );

		return;
	}
	InitializeCriticalSection(&g_CriticalSection);
}

/*----------------------------------------------------------------------------
	MediaOsEnterCriticalSection
----------------------------------------------------------------------------*/
VOID MediaOsEnterCriticalSection( VOID )
{
	MediaOsInitCriticalSection();

	// Enter the critical section.
	EnterCriticalSection(&g_CriticalSection); 
}

/*----------------------------------------------------------------------------
	MediaOsLeaveCriticalSection
----------------------------------------------------------------------------*/
VOID MediaOsLeaveCriticalSection( VOID )
{
	// Leave the critical section.
	LeaveCriticalSection(&g_CriticalSection);
}

/*----------------------------------------------------------------------------
	MediaOsCreateThread	: 
----------------------------------------------------------------------------*/

tMEDIA_OS_RESULT MediaOsCreateThread( 
								     IN PSZ f_pszName,
								     IN VOID f_pfnThreadFunc( VOID *), 
								     IN UINT32 f_ulPrio, 
								     IN PVOID f_pArg1,
								     IN UINT32 f_ulStackSize,
								     OUT UINT32 * f_pulThreadId 
								    )
{
	tMEDIA_OS_RESULT Rc;
	UINT32			 ulRc;
	INT32			 lThreadPriority;

	mOCTMEDIA_UNREFERENCED_PARAMETER(f_pszName);

	ulRc = (UINT32)_beginthread( f_pfnThreadFunc, f_ulStackSize, f_pArg1 );

	if ( ulRc != -1 )
	{
		Rc = cMEDIA_OS_RC_OK;
		*f_pulThreadId = ulRc;

		/* Set the thread's priority */
		lThreadPriority = THREAD_PRIORITY_NORMAL;

		if ( f_ulPrio == cMEDIA_OS_THREADPRIO_LOW )
		{
			lThreadPriority = THREAD_PRIORITY_BELOW_NORMAL;
		}
		else if ( f_ulPrio == cMEDIA_OS_THREADPRIO_HIGH )
		{
			lThreadPriority = THREAD_PRIORITY_ABOVE_NORMAL;
		}
		else if  ( f_ulPrio == cMEDIA_OS_THREADPRIO_INTERRUPT )
		{
			lThreadPriority = THREAD_PRIORITY_HIGHEST;
		}
		SetThreadPriority( (HANDLE)*f_pulThreadId, (int)lThreadPriority );
	}
	else
	{	/* Too many threads */
		Rc = cMEDIA_OS_RC_NO_MEMORY; 
	}

	return( Rc );
}

/*----------------------------------------------------------------------------
	MediaOsKillThread	: 
----------------------------------------------------------------------------*/

tMEDIA_OS_RESULT MediaOsKillThread( 
								   IN UINT32 f_ulThreadId
								  )
{
	
	mOCTMEDIA_UNREFERENCED_PARAMETER(f_ulThreadId);
	return cMEDIA_OS_RC_OK;
}

/*----------------------------------------------------------------------------
	MediaOsGetCurrentTaskId	: 
----------------------------------------------------------------------------*/

UINT32 MediaOsGetCurrentTaskId( VOID ) 
{
	return( _threadid );
}

/*----------------------------------------------------------------------------
	MediaOsGetCurrentThreadId	: 
----------------------------------------------------------------------------*/

UINT32 MediaOsGetCurrentThreadId( VOID ) 
{
	return( _threadid );
}

/*----------------------------------------------------------------------------
	MediaOsThreadIdVerify	: 
----------------------------------------------------------------------------*/

tMEDIA_OS_RESULT MediaOsThreadIdVerify( 
								       IN UINT32 f_ulThreadId
								      )
{
	tMEDIA_OS_RESULT Rc;
	INT				 iThreadRc;

	iThreadRc = GetThreadPriority( (HANDLE)f_ulThreadId );

	if ( iThreadRc != THREAD_PRIORITY_ERROR_RETURN )
	{
		Rc = cMEDIA_OS_RC_OK;
	}
	else
	{
		Rc = cMEDIA_OS_RC_NOT_FOUND;
	}

	return( Rc ); 
}

/*----------------------------------------------------------------------------
	MediaOsCreateSyncSignal	: 
----------------------------------------------------------------------------*/

tMEDIA_OS_RESULT MediaOsCreateSyncSignal( OUT tPMEDIA_OS_SYNC_SIG f_pSig )
{
	tMEDIA_OS_RESULT		Rc;

	if ( f_pSig )
	{
		HANDLE      hEvent;
		tOCT_UINT32 ulSizeofHandle =  sizeof(HANDLE);

		if ( sizeof(tMEDIA_OS_SYNC_SIG) < ulSizeofHandle )		
		{	/* UNEXPECTED! */
			return( cMEDIA_OS_RC_INTERNAL_ERROR );

		}

		hEvent = CreateEvent( NULL, FALSE, FALSE, NULL );

		if ( hEvent != NULL )
		{
			*f_pSig = (tMEDIA_OS_SYNC_SIG)hEvent;

			Rc = cMEDIA_OS_RC_OK;
		}
		else
		{
			Rc = cMEDIA_OS_RC_NO_LOCKCB;
		}
	}
	else
	{
		Rc = cMEDIA_OS_RC_BAD_PARAM;
	}

	return( Rc );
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
		HANDLE			hEvent;
		DWORD			dwWaitTime;
		DWORD			dwRc;

		if ( f_ulMaxWait == cMEDIA_OS_WAIT_FOREVER )
		{
			dwWaitTime = INFINITE;
		}
		else
		{
			dwWaitTime = f_ulMaxWait;
		}

		hEvent = (HANDLE)f_Sig;

		dwRc = WaitForSingleObject( hEvent, dwWaitTime );

		switch( dwRc )
		{
		case WAIT_OBJECT_0:
			Rc = cMEDIA_OS_RC_OK;
			break;
		case WAIT_TIMEOUT:
			Rc = cMEDIA_OS_RC_TIMEOUT;
			break;
		default:
			Rc = cMEDIA_OS_RC_INTERNAL_ERROR;
			break;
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
	tMEDIA_OS_RESULT		Rc;
	

	if ( f_Sig > 0  )
	{
		HANDLE			hEvent;
		BOOL			fRc;
		DWORD			dwLastError;

		hEvent = (HANDLE) f_Sig;

		fRc = SetEvent( hEvent );

		if ( fRc )
		{
			Rc = cMEDIA_OS_RC_OK;
		}
		else
		{
			dwLastError = GetLastError();
			Rc = cMEDIA_OS_RC_INTERNAL_ERROR;
		}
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
	tMEDIA_OS_RESULT		Rc;


	if ( f_Sig > 0  )
	{
		BOOL			fRc;
		DWORD			dwInf;

		if( !GetHandleInformation( (HANDLE)f_Sig, &dwInf ) )
			return cMEDIA_OS_RC_NOT_FOUND;
			
		fRc = CloseHandle( (HANDLE)f_Sig );
		if ( fRc )
		{
			Rc = cMEDIA_OS_RC_OK;
		}
		else
		{
			Rc = cMEDIA_OS_RC_NOT_FOUND;
		}
	}
	else
	{
		Rc = cMEDIA_OS_RC_BAD_LOCK;
	}

	return( Rc );
}



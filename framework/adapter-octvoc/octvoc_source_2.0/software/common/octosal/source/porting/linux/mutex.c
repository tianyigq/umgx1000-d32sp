#ifndef WIN32
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: mutex.c

Copyright (c) 2013 Octasic Inc. All rights reserved.

Description: Operating System Abstraction Layer
				mutex related functions

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit OCTVOC-02.00.02-B6-PR (2013/08/14)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <pthread.h>
#include <unistd.h>

/* Porting interface */
#include "../../../include/octosal.h"


/****************************  STATIC FUNCTION ********************************/

/***************************  INTERNAL FUNCTION *******************************/

/****************************  USER INTERFACE *********************************/

#ifdef OCTOSAL_OPT_MULTI_THREAD

/*--------------------------------------------------------------------------
	OctOsalMutexOpen
----------------------------------------------------------------------------*/
tOCT_INT32			OctOsalMutexOpen(
								tOCTOSAL_CONTEXT f_pContext,
								tPOCTOSAL_HANDLE_MUTEX	f_phMutex )
{
	pthread_mutex_t *		pMutex;
	int						iRc = -1;

	pMutex = (pthread_mutex_t *)malloc( sizeof( pthread_mutex_t ) );

	if ( pMutex != NULL )
	{
		/* Create a "fast" mutex, the one created when the attribute */
		/* parameter is set to NULL. */
		iRc = pthread_mutex_init( pMutex, NULL );
	
		if ( iRc == 0 )
		{
			*f_phMutex = (void *)pMutex;
		}
		else
		{
			free ( pMutex ) ;
		}
	}

	return iRc;
}

/*--------------------------------------------------------------------------
	OctOsalMutexClose
----------------------------------------------------------------------------*/
tOCT_INT32			OctOsalMutexClose(
	tOCTOSAL_HANDLE_MUTEX	f_hMutex )
{
	int iRc;
	
	iRc = pthread_mutex_destroy( (pthread_mutex_t *)f_hMutex );

	/* Free the memory no matter what. */
	free( f_hMutex );
	
	return iRc;
}

/*--------------------------------------------------------------------------
	OctOsalMutexSeize
----------------------------------------------------------------------------*/
tOCT_INT32			OctOsalMutexSeize( 
	tOCTOSAL_HANDLE_MUTEX	f_hMutex,
	tOCT_UINT32		f_ulTimeoutMs)
{
	if ( cOCTOSAL_TIMEOUT_FOREVER == f_ulTimeoutMs )
	{
		return pthread_mutex_lock( (pthread_mutex_t *)f_hMutex );
	}
	else
	{
		struct timespec ts;
		struct timeval tv;
		
		gettimeofday( &tv, NULL);

		tv.tv_usec += ((f_ulTimeoutMs % 1000) * 1000);
		tv.tv_sec += f_ulTimeoutMs / 1000;
		if(tv.tv_usec >= 1000000)
		{
			tv.tv_usec -= 1000000;
			tv.tv_sec++;
		}

		TIMEVAL_TO_TIMESPEC(&tv,&ts)
		return pthread_mutex_timedlock( (pthread_mutex_t *)f_hMutex, &ts );
	}
}

/*--------------------------------------------------------------------------
	OctOsalMutexRelease
----------------------------------------------------------------------------*/
tOCT_INT32			OctOsalMutexRelease(
	tOCTOSAL_HANDLE_MUTEX	f_hMutex )
{
	return pthread_mutex_unlock( (pthread_mutex_t *)f_hMutex );
}

#endif /* OCTOSAL_OPT_MULTI_THREAD */

#endif /* WIN32 */

#ifdef WIN32
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: mutex.c

Copyright (c) 2015 Octasic Inc. All rights reserved.

Description: Operating System Abstraction Layer
				mutex related functions

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit OCTVOC-02.01.10-B5-PR (2015/09/03)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/
#include <Windows.h>
#include "../../../include/octosal.h"

#ifdef OCTOSAL_OPT_MULTI_THREAD

/*--------------------------------------------------------------------------
	OctOsalMutexOpen
----------------------------------------------------------------------------*/
tOCT_INT32 OctOsalMutexOpen( tOCTOSAL_CONTEXT f_pContext,
	tPOCTOSAL_HANDLE_MUTEX		f_phMutex )
{
	HANDLE			hLockSem;
	int				iRc = 0;

	hLockSem = CreateSemaphore( NULL, 0, 1, NULL );

	if ( hLockSem != NULL )
	{
		ReleaseSemaphore( hLockSem, 1, NULL );
		
		*f_phMutex = (void *)hLockSem;
	}
	else
	{
		iRc = (int)GetLastError();
	}

	return iRc;
}

/*--------------------------------------------------------------------------
	OctOsalMutexClose
----------------------------------------------------------------------------*/
tOCT_INT32	OctOsalMutexClose(
	tOCTOSAL_HANDLE_MUTEX				f_hMutex )
{
	int	iRc = 0;

	if ( TRUE != CloseHandle( (HANDLE)f_hMutex ) )
	{
		iRc = (int)GetLastError();
	}
	
	return iRc;
}

/*--------------------------------------------------------------------------
	OctOsalMutexSeize
----------------------------------------------------------------------------*/
tOCT_INT32	OctOsalMutexSeize( 
	tOCTOSAL_HANDLE_MUTEX				f_hMutex,
	tOCT_UINT32		f_ulTimeoutMs)
{
	DWORD			dwRc;
	int				iRc;

	dwRc = WaitForSingleObject( (HANDLE)f_hMutex, (cOCTOSAL_TIMEOUT_FOREVER == f_ulTimeoutMs)?INFINITE:f_ulTimeoutMs );

	switch( dwRc )
	{
	case WAIT_OBJECT_0:
		iRc = 0;
		break;
	case WAIT_TIMEOUT:
		iRc = 1;
		break;
	default:
		iRc = (int)GetLastError();
		break;
	}

	return iRc;
}

/*--------------------------------------------------------------------------
	OctOsalMutexRelease
----------------------------------------------------------------------------*/
int			OctOsalMutexRelease(
	tOCTOSAL_HANDLE_MUTEX				f_hMutex )
{
	int	iRc = 0;

	if ( TRUE != ReleaseSemaphore( (HANDLE)f_hMutex, 1, NULL ) )
	{
		iRc = (int)GetLastError();
	}

	return iRc;
}

#endif /* OCTOSAL_OPT_MULTI_THREAD */

#endif /* WIN32 */

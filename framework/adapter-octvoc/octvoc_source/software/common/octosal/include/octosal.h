/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: octosal.h

Copyright (c) 2015 Octasic Inc. All rights reserved.

Description:	Operating System Abstraction Layer

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit OCTVOC-02.01.10-B5-PR (2015/09/03)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTOSAL_H__
#define __OCTOSAL_H__

/*****************************  INCLUDE FILES  *******************************/
#include "../../../include/octdev_types.h"
#include "../../include/octcommon_base.h"


/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
extern "C" {
#endif

/*----------------------------------------------------------------------------
	POINTER DEFINITION.
----------------------------------------------------------------------------*/
#ifdef WIN32
#include <basetsd.h>

#define tOCTOSAL_UINT_PTR	UINT_PTR
#define tOCTOSAL_INT_PTR	INT_PTR

#else

#include <inttypes.h>


#define tOCTOSAL_UINT_PTR	uintptr_t
#define tOCTOSAL_INT_PTR	intptr_t

#endif /* WIN32 */

/*----------------------------------------------------------------------------
	Keep previous compatibility.
----------------------------------------------------------------------------*/
#ifdef OCTVC1_PKT_API_OS_OPT_MULTI_THREAD
#ifndef OCTOSAL_OPT_MULTI_THREAD
#define OCTOSAL_OPT_MULTI_THREAD
#endif /* OCTOSAL_OPT_MULTI_THREAD */	
#endif /* OCTVC1_PKT_API_OS_OPT_MULTI_THREAD */

#ifdef OCTVC1_PKT_API_OS_OPT_ASSERT
#ifndef OCTOSAL_OPT_ASSERT
#define OCTOSAL_OPT_ASSERT
#endif /* OCTOSAL_OPT_ASSERT */
#endif /* OCTVC1_PKT_API_OS_OPT_ASSERT */

/*----------------------------------------------------------------------------
	Make sure we use THREAD option under WIN32
----------------------------------------------------------------------------*/
#ifdef WIN32
#ifndef OCTOSAL_OPT_MULTI_THREAD
#define OCTOSAL_OPT_MULTI_THREAD
#endif /* OCTOSAL_OPT_MULTI_THREAD */
#endif /* WIN32 */



/*----------------------------------------------------------------------------
	Return code
----------------------------------------------------------------------------*/
typedef tOCT_UINT32					tOCTOSAL_RC;

#define cOCTOSAL_RC_OK				0

/*****************************  DEFINES **************************************/

#define	cOCTOSAL_TIMEOUT_FOREVER	cOCTDEV_TIMEOUT_FOREVER

#define tOCTOSAL_CONTEXT	void *

/*----------------------------------------------------------------------------
	OctOs API handle
----------------------------------------------------------------------------*/
#define tOCTOSAL_HANDLE_MUTEX	void *
#define tPOCTOSAL_HANDLE_MUTEX	tOCTOSAL_HANDLE_MUTEX *

/***************************  STRUCTURES *************************************/


/*****************************  FUNCTIONS ************************************/

/*  Time related functions */
/*--------------------------------------------------------------------------
	OctOsalSleepMs

		This function sleep for number of milliseconds.

  f_ulSleepMs		: IN Number of milliseconds to sleep

Return :	0 means success
			Negative value means error.			
----------------------------------------------------------------------------*/
extern tOCT_INT32 OctOsalSleepMs( tOCTOSAL_CONTEXT f_Context, tOCT_UINT32 f_ulSleepMs );

/*--------------------------------------------------------------------------
	OctOsalGetTimeMs

		This function number of milliseconds since the system start.

Return :	time in milli sec

----------------------------------------------------------------------------*/
extern tOCT_UINT32	OctOsalGetTimeMs( tOCTOSAL_CONTEXT f_Context );


#ifdef OCTOSAL_OPT_MULTI_THREAD

/*  Mutex related functions */
/*--------------------------------------------------------------------------
	OctOsalMutexOpen

		This function opens a system mutex.

  f_phMutex			: OUT Pointer to opened mutex handle.

Return :	0 means success
			Negative value means error.			
----------------------------------------------------------------------------*/
extern tOCT_INT32	OctOsalMutexOpen( tOCTOSAL_CONTEXT f_pOsContext, tPOCTOSAL_HANDLE_MUTEX f_phMutex );


/*--------------------------------------------------------------------------
	OctOsalMutexClose

		This function close a system mutex.

  f_hMutex			: IN opened mutex handle.

Return :	0 means success
			Negative value means error.			
----------------------------------------------------------------------------*/
extern tOCT_INT32	OctOsalMutexClose( tOCTOSAL_HANDLE_MUTEX f_hMutex );

/*--------------------------------------------------------------------------
	OctOsalMutexSeize

		This function wait a system mutex for a maximum of milliseconds

  f_hMutex		: IN opened mutex handle.
  f_ulTimeoutMs	: Max milliseconds to wait.

Return :	0 means success
			Negative value means error.			
----------------------------------------------------------------------------*/
extern tOCT_INT32	OctOsalMutexSeize( tOCTOSAL_HANDLE_MUTEX f_hMutex, tOCT_UINT32 	f_ulTimeoutMs );


/*--------------------------------------------------------------------------
	OctOsalMutexRelease

		This function release a system mutex 

  f_hMutex		: IN opened mutex handle.
  

Return :	0 means success
			Negative value means error.			
----------------------------------------------------------------------------*/
extern tOCT_INT32	OctOsalMutexRelease( tOCTOSAL_HANDLE_MUTEX f_hMutex );

#endif /* OCTOSAL_OPT_MULTI_THREAD */


/*  Assert related functions */
#ifdef OCTOSAL_OPT_ASSERT
#include <assert.h>
#ifdef WIN32
#define	mOCTOSAL_ASSERT( _f_fCondition ) \
	assert( _f_fCondition )
#else /* WIN32*/
#define	mOCTOSAL_ASSERT( _f_fCondition ) \
	assert( _f_fCondition )
#endif /* WIN32*/
#else
#define	mOCTOSAL_ASSERT( _f_fCondition ) 
#endif /* OCTOSAL_OPT_ASSERT */

/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif


#endif /* __OCTOSAL_H__*/

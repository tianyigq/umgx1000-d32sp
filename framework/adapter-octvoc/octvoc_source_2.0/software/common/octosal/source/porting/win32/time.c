#ifdef WIN32
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: time.c

Copyright (c) 2013 Octasic Inc. All rights reserved.

Description: Operating System Abstraction Layer
				Time related functions

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit OCTVOC-02.00.02-B6-PR (2013/08/14)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/
#include <Windows.h>
#include "../../../include/octosal.h"

/*--------------------------------------------------------------------------
	OctOsalSleepMs
----------------------------------------------------------------------------*/
tOCT_INT32 OctOsalSleepMs( tOCTOSAL_CONTEXT f_Context, tOCT_UINT32 f_ulSleepMs )
{
	SleepEx( f_ulSleepMs, 0 );
	return 0;
}

/*--------------------------------------------------------------------------
	OctOsalGetTimeMs
----------------------------------------------------------------------------*/
unsigned int	OctOsalGetTimeMs( tOCTOSAL_CONTEXT f_Context )
{
	return GetTickCount();
}
#endif /* WIN32 */

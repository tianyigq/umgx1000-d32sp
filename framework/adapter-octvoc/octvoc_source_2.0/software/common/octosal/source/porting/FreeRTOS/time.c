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

$Octasic_Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/

#include "FreeRTOS.h"
#include "../../../include/octosal.h"

/*--------------------------------------------------------------------------
	OctOsalGetTimeMs
----------------------------------------------------------------------------*/
unsigned int	OctOsalGetTimeMs( tOCTOSAL_CONTEXT f_Context )
{
	return xTaskGetTickCount() * portTICK_RATE_MS;
}

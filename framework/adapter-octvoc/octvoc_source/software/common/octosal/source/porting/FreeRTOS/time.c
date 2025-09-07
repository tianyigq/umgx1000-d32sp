/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: time.c

Copyright (c) 2015 Octasic Inc. All rights reserved.

Description: Operating System Abstraction Layer
				Time related functions

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit OCTVOC-02.01.10-B5-PR (2015/09/03)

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

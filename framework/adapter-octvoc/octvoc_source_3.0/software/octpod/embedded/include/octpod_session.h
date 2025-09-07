/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTPOD_SESSION.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Octasic System Development Framework OCTSYSTEM-02.02.00-B264 (2014/12/01)

$Revision: 6798 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTPOD_SESSION_H__
#define __OCTPOD_SESSION_H__

/*****************************  INCLUDE FILES  *******************************/

#include "octpod_sys_bdi.h"
#include "../../include/octpodapi.h"

/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
extern "C" {
#endif


/*****************************  DEFINES **************************************/

/*--------------------------------------------------------------------------
	Structures
----------------------------------------------------------------------------*/

typedef struct _OCTPODEMBEDDEDAPI_SESS_
{
	void *					pSpiPortContext;
	void *					pGpioContext;
	void *					pOctOsalContext;

	/* User-provided pin descriptions */
	tOCTPODAPI_SIGNAL		OctasicMaintenanceSignal;
	tOCTPODAPI_SIGNAL		CustomerMaintenanceSignal;
	tOCTPODAPI_SIGNAL		ResetSignal;

	tOCT_UINT32				ulBdiTimeoutMs;

	/* Info retrieved from the porting */
	tOCT_UINT32				ulLastDeviceIndex;
	
	/* We save memory by using a common buffer for all transactions */
	tOCT_UINT16				ausSpiBuffer[cMAX_SYS_BDI_TRANSACTION_SIZE/sizeof(tOCT_UINT16)];

} tOCTPODEMBEDDEDAPI_SESS, *tPOCTPODEMBEDDEDAPI_SESS;


/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif


#endif /* __OCTPOD_SESSION_H__*/

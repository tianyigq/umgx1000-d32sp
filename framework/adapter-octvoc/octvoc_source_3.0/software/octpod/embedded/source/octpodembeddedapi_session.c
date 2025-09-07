/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTPODEMBEDDEDAPI_SESSION.c

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Octasic System Development Framework OCTSYSTEM-02.02.00-B264 (2014/12/01)

$Revision: 7513 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/
#include <stdlib.h> 
#include <string.h> 
#include <stdio.h> 

#include "../../include/octpodapi.h"
#include "../../../hwdeviceapi/spi/include/octspi.h"
#include "../../../hwdeviceapi/gpio/include/octgpio.h"
#include "../include/octpod_sys_bdi.h"
#include "../include/octpod_session.h"

/*****************************  DEFINES	 *************************************/

/*****************************  GLOBALS	 *************************************/

/*****************************  LOCAL FUNCTIONS	 *********************************/

/*****************************  FUNCTIONS	 *************************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiSessGetSize

	Description:	This function must be called prior to any other function of
					the OctPodApi. The user application must allocate a block
					of memory of the returned size on behalf of OctPodApi.
					This function returns the size in bytes of the OctPodApi
					session context.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/


tOCT_UINT32 OctPodApiSessGetSize (						
								tPOCTPODAPI_SESS_GET_SIZE_PARMS					f_pParms
								)
{
	f_pParms->ulRequiredSize = 	sizeof(tOCTPODEMBEDDEDAPI_SESS);

	return( cOCTPODAPI_RC_OK );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiSessOpen

	Description:	This function must be called prior to any other function of
					the embedded OctPodApi. This function will initialize the
					provided OctPodApi session context, previously allocated
					to the size provided by OctPodEmbeddedApiSessGetSize. It will also
					configure board-level parameters (such as GPIO
					configurations) using the provided spi and gpio portings.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiSessOpen(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_SESS_OPEN_PARMS				f_pParms
								)
{
	tPOCTPODEMBEDDEDAPI_SESS pSession = (tPOCTPODEMBEDDEDAPI_SESS)f_pSession;
	tOCT_INT32 nPortingRc;
	tOCT_UINT32	ulRc = cOCTPODAPI_RC_OK;

	pSession->pSpiPortContext			= f_pParms->pSpiPortContext;
	pSession->pGpioContext				= f_pParms->pGpioContext;
	pSession->pOctOsalContext			= f_pParms->pOctOsalContext;
	pSession->OctasicMaintenanceSignal	= f_pParms->OctasicMaintenanceSignal;	
	pSession->CustomerMaintenanceSignal	= f_pParms->CustomerMaintenanceSignal;
	pSession->ResetSignal				= f_pParms->ResetSignal;							

	pSession->ulBdiTimeoutMs			= f_pParms->ulBdiTimeoutMs;
		
	ulRc = OctGpioOpen( pSession->pGpioContext );

	if( cOCTPODAPI_RC_OK == ulRc )
	{
		nPortingRc = OctSpiPortOpen( pSession->pSpiPortContext );
		ulRc = mSPI_PORTING_RC_2_PODAPI_RC( nPortingRc );

		if( cOCTPODAPI_RC_OK != ulRc )
		{
			OctGpioClose( pSession->pGpioContext );
		}
	}

	if( cOCTPODAPI_RC_OK == ulRc )
	{
		nPortingRc = OctSpiPortInfoGet( pSession->pSpiPortContext, &pSession->ulLastDeviceIndex );
		ulRc = mSPI_PORTING_RC_2_PODAPI_RC( nPortingRc );
	}
	
	return( ulRc );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiSessClose

	Description:	This function is used to terminate pod usage. Note that
	                this function will leave the SPI and GPIO pins in their
					current state. That is, the state of the SPI and GPIO
					interfaces prior to the call to OctPodApiSessOpen is _NOT_
					restored.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiSessClose(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_SESS_CLOSE_PARMS			f_pParms
								)
{
	tPOCTPODEMBEDDEDAPI_SESS pSession = (tPOCTPODEMBEDDEDAPI_SESS)f_pSession;
	tOCT_UINT32	ulRc = cOCTPODAPI_RC_OK;
	tOCT_INT32 nPortingRc;

	ulRc = OctGpioClose( pSession->pGpioContext );

	nPortingRc = OctSpiPortClose( pSession->pSpiPortContext );

	if( cOCTPODAPI_RC_OK == ulRc )
	{
		ulRc = mSPI_PORTING_RC_2_PODAPI_RC( nPortingRc );
	}
	
	return( ulRc );
}


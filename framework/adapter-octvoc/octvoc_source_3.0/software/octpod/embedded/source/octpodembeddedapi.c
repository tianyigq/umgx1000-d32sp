/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTPODEMBEDDEDAPI.c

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
#include "../../include/octpodapi_version.h"
#include "../../../hwdeviceapi/spi/include/octspi.h"
#include "../../../hwdeviceapi/gpio/include/octgpio.h"
#include "../include/octpod_sys_bdi.h"
#include "../include/octpod_session.h"

/*****************************  DEFINES	 *************************************/

/*****************************  GLOBALS	 *************************************/

/*****************************  LOCAL FUNCTIONS	 *********************************/

/*****************************  FUNCTIONS  ************************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiVersionGet

	Description:	This function is used to the pod embedded API version.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiVersionGet(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_VERSION_GET_PARMS			f_pParms
								)
{
	tOCT_UINT32	ulRc = cOCTPODAPI_RC_OK;

	strncpy( (char*)f_pParms->szVersion, "OctPodEmbeddedApi=" cOCTPODAPI_VERSION_STRING ";", sizeof(f_pParms->szVersion));

	return( ulRc );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiSpiTransaction

	Description:	This function will perform a full-duplex transaction on
	                the SPI bus.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 	OctPodApiSpiTransaction(						
								tPOCTPODAPI_SESS								f_pSession,
								tPOCTPODAPI_SPI_TRANSACTION_PARMS				f_pParms
								)
{
	tPOCTPODEMBEDDEDAPI_SESS pSession = (tPOCTPODEMBEDDEDAPI_SESS)f_pSession;
	tOCT_INT32 nPortingRc;

	nPortingRc = OctSpiPortTransaction( pSession->pSpiPortContext,
							   f_pParms->ulDeviceIndex,
							   f_pParms->ulNumWord,
							   f_pParms->ausData );

	return mSPI_PORTING_RC_2_PODAPI_RC( nPortingRc );
}
																			
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiSpiConfigure

	Description:	This function will configure a SPI port's physical
					characteristics.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 	OctPodApiSpiConfigure(						
								tPOCTPODAPI_SESS							f_pSession,
								tPOCTPODAPI_SPI_CONFIGURE_PARMS				f_pParms
								)
{
	tPOCTPODEMBEDDEDAPI_SESS pSession = (tPOCTPODEMBEDDEDAPI_SESS)f_pSession;
	tOCT_INT32 nPortingRc;

	nPortingRc = OctSpiPortConfigure( pSession->pSpiPortContext,
							   f_pParms->ulPolarity,
							   f_pParms->ulPhase,
							   f_pParms->ulClockKhz == cOCTPOD_SPI_PORT_SPEED_HIGH ? cOCTSPI_SPEED_HIGH : f_pParms->ulClockKhz);

	return mSPI_PORTING_RC_2_PODAPI_RC( nPortingRc );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiGpioRead

	Description:	This function will read the state of the GPIO pins from
	                the specified GPIO bank. All of the bank's pins are read
					at once.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 	OctPodApiGpioRead(						
								tPOCTPODAPI_SESS								f_pSession,
								tPOCTPODAPI_GPIO_READ_PARMS						f_pParms
								)
{
	tPOCTPODEMBEDDEDAPI_SESS pSession = (tPOCTPODEMBEDDEDAPI_SESS)f_pSession;
	tOCT_UINT32	ulRc = cOCTPODAPI_RC_OK;

	if( OctGpioBankRead( pSession->pGpioContext,
						 f_pParms->ulBankIndex,
						 &f_pParms->ulValue ) < 0 )
	{
		ulRc = cOCTPODAPI_RC_GPIO_PORTING_ERROR;
	}

	return( ulRc );
}
																			
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiGpioWrite

	Description:	This function writes the provided value to the GPIO bank's
	                pins, under control of the pin mask.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 	OctPodApiGpioWrite(						
								tPOCTPODAPI_SESS								f_pSession,
								tPOCTPODAPI_GPIO_WRITE_PARMS					f_pParms
								)
{
	tPOCTPODEMBEDDEDAPI_SESS pSession = (tPOCTPODEMBEDDEDAPI_SESS)f_pSession;
	tOCT_UINT32	ulRc = cOCTPODAPI_RC_OK;

	if( OctGpioBankWrite( pSession->pGpioContext,
						  f_pParms->ulBankIndex,
						  f_pParms->ulValue,
						  f_pParms->ulPinMask) < 0 )
	{
		ulRc = cOCTPODAPI_RC_GPIO_PORTING_ERROR;
	}

	return( ulRc );
}
																			
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiGpioConfigure

	Description:	This function will configure a GPIO bank's pins, Under
                    the control of the provided pin mask.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 	OctPodApiGpioConfigure(						
								tPOCTPODAPI_SESS								f_pSession,
								tPOCTPODAPI_GPIO_CONFIGURE_PARMS				f_pParms
								)
{
	tPOCTPODEMBEDDEDAPI_SESS pSession = (tPOCTPODEMBEDDEDAPI_SESS)f_pSession;
	tOCT_UINT32	ulRc = cOCTPODAPI_RC_OK;

	if( OctGpioBankConfigure( pSession->pGpioContext,
							  f_pParms->ulBankIndex,
							  f_pParms->ulDirection,
							  f_pParms->ulOpenDrain,
							  f_pParms->ulPinMask) < 0 )
	{
		ulRc = cOCTPODAPI_RC_GPIO_PORTING_ERROR;
	}

	return( ulRc );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiInfoGet

	Description:	This function will return information bout the POD's
	                capabilities.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 	OctPodApiInfoGet(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_INFO_GET_PARMS				f_pParms
								)
{
	tPOCTPODEMBEDDEDAPI_SESS pSession = (tPOCTPODEMBEDDEDAPI_SESS)f_pSession;
	tOCT_INT32 nPortingRc;
	tOCT_UINT32	ulRc = cOCTPODAPI_RC_OK;

	nPortingRc = OctSpiPortInfoGet( pSession->pSpiPortContext, &f_pParms->ulLastDeviceIndex );
	ulRc = mSPI_PORTING_RC_2_PODAPI_RC( nPortingRc );

	if( ulRc == cOCTPODAPI_RC_OK )
	{
		if( OctGpioInfoGet( pSession->pGpioContext, &f_pParms->ulLastBankIndex ) < 0 )
		{
			ulRc = cOCTPODAPI_RC_GPIO_PORTING_ERROR;
		}
	}

	return( ulRc );
}


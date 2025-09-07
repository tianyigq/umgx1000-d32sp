/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: pod_embedded_app.c

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

    POD Embedded API sample application.

	This program initializes the POD Embedded API, issues an I/O Read command,
	closes the API and exits.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Octasic System Development Framework OCTSYSTEM-02.02.00-B264 (2014/12/01)

$Revision: 21078 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#include <stdlib.h>

/* This file, along with the POD Embedded API files must be compiled
 * with cOCTPODAPI_EMBEDDED defined.
 *
 * Defined in the Properties of the Visual C++ project.
 */

/* POD Embedded API header files. */
#include "../../../../../software/octpod/include/octpodapi.h"
#include "../../../../../software/octpod/include/octpodapi_default.h"

/* Program version. */
#define cPOD_EMBEDDED_APP_VERSION_MAJOR			1
#define cPOD_EMBEDDED_APP_VERSION_MINOR			0
#define cPOD_EMBEDDED_APP_VERSION_MAINTENANCE	7
#define cPOD_EMBEDDED_APP_VERSION_BUILD			0

/* 
 * GPIO and SPI porting contexts.  This sample uses the GPIO and SPI templates
 * provided in the package.  These templates do not currently require porting
 * structres, however these structures are defined here in order to show how 
 * porting structures would normally be used during API initialization.  Note
 * that typically these structures would be defined in the GPIO and SPI porting 
 * code. 
 */

typedef struct 
{
	unsigned int ulParam0;
	unsigned int ulParam1;

} tPOD_EMBEDDED_APP_GPIO, *tPPOD_EMBEDDED_APP_GPIO;

typedef struct 
{
	unsigned int ulParam0;
	unsigned int ulParam1;

} tPOD_EMBEDDED_APP_SPI, *tPPOD_EMBEDDED_APP_SPI;

tPOD_EMBEDDED_APP_GPIO g_GpioStruct;
tPOD_EMBEDDED_APP_SPI g_SpiStruct;


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       main

Description:    Main program.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int main()
{
	tOCT_UINT32 ulRc = 0;

	tPOCTPODAPI_SESS					pSession;
	tOCTPODAPI_SESS_GET_SIZE_PARMS		SessionGetSizeParms;
	tOCTPODAPI_SESS_OPEN_PARMS			SessionOpen;
	tOCTPODAPI_SESS_CLOSE_PARMS			SessionClose;
	tOCTPODAPI_DEVICE_IO_READ_PARMS		IoRead;

	printf( "pod_embedded_app, version %d.%d.%d.%d\n", 
			cPOD_EMBEDDED_APP_VERSION_MAJOR, cPOD_EMBEDDED_APP_VERSION_MINOR,
			cPOD_EMBEDDED_APP_VERSION_MAINTENANCE,cPOD_EMBEDDED_APP_VERSION_BUILD );

	/* Porting structure initialization. */
	memset(&g_GpioStruct,  0, sizeof(g_GpioStruct));
	g_GpioStruct.ulParam0 = 0;
	g_GpioStruct.ulParam1 = 1;

	memset(&g_SpiStruct,  0, sizeof(g_SpiStruct));
	g_SpiStruct.ulParam0 = 0;
	g_SpiStruct.ulParam1 = 1;

	/* Initialize the Session parameters. */
	mOCTPODAPI_SESS_OPEN_PARMS_DEF(&SessionOpen);

	SessionOpen.pSpiPortContext							= &g_SpiStruct;
	SessionOpen.pGpioContext							= &g_GpioStruct;
	SessionOpen.pOctOsalContext							= NULL;
	SessionOpen.CustomerMaintenanceSignal.ulBankIndex	= 0;
	SessionOpen.CustomerMaintenanceSignal.ulPinMask		= 4;
	SessionOpen.OctasicMaintenanceSignal.ulBankIndex	= 0;
	SessionOpen.OctasicMaintenanceSignal.ulPinMask		= 2;
	SessionOpen.ResetSignal.ulBankIndex					= 0;
	SessionOpen.ResetSignal.ulPinMask					= 1;
	SessionOpen.ulBdiTimeoutMs							= 5000;

	/* Retrieve session structure size */
	mOCTPODAPI_SESS_GET_SIZE_PARMS_DEF( &SessionGetSizeParms );

	SessionGetSizeParms.pSessionOpenParms = &SessionOpen;

	OctPodApiSessGetSize( &SessionGetSizeParms );

	/* Allocate session structure */
	pSession = malloc( SessionGetSizeParms.ulRequiredSize );

	if ( pSession == NULL )
	{
		printf( "Error allocating session structure\n" );
		return -1;
	}

	/* Open session. */
    ulRc = OctPodApiSessOpen( pSession, &SessionOpen );

	if ( ulRc == cOCTPODAPI_RC_OK )
	{

		/* Read I/O */
		mOCTPODAPI_DEVICE_IO_READ_PARMS_DEF( &IoRead );

		IoRead.ulDeviceIndex = 0;
		IoRead.ulAddress = 0x90000000; /* ICE Regs for Core 0 */
		IoRead.ulNumDword = 1;
		
		ulRc = OctPodApiDeviceIoRead( pSession, &IoRead );

		if ( ulRc == cOCTPODAPI_RC_OK )
		{
			printf( "Value at address 0x%08x is 0x%08x\n", IoRead.ulAddress, IoRead.aulData[0] );
		}
		else
		{
			printf( "Error 0x%08x returned by OctPodApiDeviceIoRead\n", ulRc );
		}

		/* Close session and free structure */
		mOCTPODAPI_SESS_CLOSE_PARMS_DEF( &SessionClose );

		OctPodApiSessClose( pSession, &SessionClose );
	}
	else
	{
		printf( "Error 0x%08x returned by OctPodApiSessOpen\n", ulRc );
	}

	free( pSession );

	return (int)ulRc;
	
}

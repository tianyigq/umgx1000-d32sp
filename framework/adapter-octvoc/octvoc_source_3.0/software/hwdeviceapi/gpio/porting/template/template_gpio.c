/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: TEMPLATE_GPIO.c

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Octasic System Development Framework OCTSYSTEM-02.02.00-B264 (2014/12/01)

$Revision: 6576 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/

#include "../../include/octgpio.h"

/****************************  USER INTERFACE *********************************/


/*--------------------------------------------------------------------------
	OctGpioOpen
----------------------------------------------------------------------------*/
int OctGpioOpen( void *	f_pGpioContext )
{
	/* Perform any initializations to be able to use
	   your GPIO pins here */

	return 0;
}

/*--------------------------------------------------------------------------
	OctGpioOpen
----------------------------------------------------------------------------*/
int OctGpioClose( void * f_pGpioContext )
{
	/* Use this function to clean up any work that had been done in OctGpioOpen() */

	return 0;
}

/*--------------------------------------------------------------------------
	OctGpioBankConfigure
----------------------------------------------------------------------------*/
int OctGpioBankConfigure( void *		f_pGpioContext,
						  tOCT_UINT32	f_ulBankId,
						  tOCT_UINT32	f_ulDirection,
						  tOCT_UINT32	f_ulOpenDrain,
						  tOCT_UINT32	f_ulPinMask)
{
	/* Use this function to change the direction and open drain properties
	   of the GPIO bank's pins. f_ulDirection and f_ulOpenDrain are bit
	   masks of the new configuration settings for each of the bank's
	   pins (up to 32 of them). A bit set to '1' in f_ulDirection indicates
	   that the corresponding pin should be configured as an output. Only
	   pins for which the correspindong bit in f_ulPinMask is set to '1'
	   should have their configuration changed by this call. */

	   
	return -1;
}

/*--------------------------------------------------------------------------
	OctGpioBankRead
----------------------------------------------------------------------------*/
int OctGpioBankRead( void *			f_pGpioContext,
					 tOCT_UINT32	f_ulBankId,
					 tOCT_UINT32	*f_pulValue)
{
	/* Set *f_pulValue to the value of the GPIO pins of the specified. */
	
	return -1;
}

/*--------------------------------------------------------------------------
	OctGpioBankWrite
----------------------------------------------------------------------------*/
int OctGpioBankWrite( void *		f_pGpioContext,
					  tOCT_UINT32	f_ulBankId,
					  tOCT_UINT32	f_ulValue,
					  tOCT_UINT32	f_ulPinMask)
{
	/* Set the output value of the pins that are configured as an output.
	   Only the pins for which their corresponding bit in f_ulPinMask have
	   their value changed by this call */
	
	return -1;
}

/*--------------------------------------------------------------------------
	OctGpioInfoGet
----------------------------------------------------------------------------*/
int OctGpioInfoGet( void *			f_pSpiPortContext,
				   tOCT_UINT32 *	f_pulLastBankIndex )
{
	/* Set *f_pulLastBankIndex to the highest value that can take the
	   f_ulBankId parameter of the OctGpioBankConfigure( ), OctGpioBankRead( )
	   and OctGpioBankWrite( ) calls */

	return 0;
}


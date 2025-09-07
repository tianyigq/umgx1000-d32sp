/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: TEMPLATE_SPI.c

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Octasic System Development Framework OCTSYSTEM-02.02.00-B264 (2014/12/01)

$Octasic_Revision: 1 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/


/*****************************  INCLUDE FILES  *******************************/

#include "../../include/octspi.h"

/****************************  USER INTERFACE *********************************/

/*--------------------------------------------------------------------------
	OctSpiPortOpen
----------------------------------------------------------------------------*/
int OctSpiPortOpen( void *			f_pSpiPortContext )
{
	/* Perform any initializations to be able to use
	   your SPI port here */
	
	return cOCTSPI_RC_OK;
}

/*--------------------------------------------------------------------------
	OctSpiPortConfigure
----------------------------------------------------------------------------*/
int OctSpiPortConfigure( void *			f_pSpiPortContext,
						 tOCT_UINT32	f_ulPolarity,
						 tOCT_UINT32	f_ulPhase,
						 tOCT_UINT32	f_ulClockKhz )
{
	/* Use the f_ulPolarity, f_ulPhase and f_ulClockKhz variables to
	   set the polarity, phase and clock speed of your master SPI port */

	if( cOCTSPI_SPEED_HIGH == f_ulClockKhz )
	{
		/* Set the SPI master port's clock rate to its highest value */
		/* Note that this value will likely depend on board design, given
		   the propagation delays of the circuitry leading to the octasic device */
	}
	else
	{
		/* Set the SPI master port's clock rate to the value that is the
		   closest to f_ulClockKhz, without going over. */
	}

	
	return cOCTSPI_RC_OK;
}

/*--------------------------------------------------------------------------
	OctSpiPortClose
----------------------------------------------------------------------------*/
int OctSpiPortClose( void *		f_pSpiPortContext )
{
	/* Use this function to clean up any work that had been done in OctSpiPortOpen() */

	return cOCTSPI_RC_OK;
}

/*--------------------------------------------------------------------------
	OctSpiPortTransaction
----------------------------------------------------------------------------*/
int OctSpiPortTransaction( void *			f_pSpiPortContext,
						   tOCT_UINT32		f_ulDeviceId,
						   tOCT_UINT32		f_ulDataSize,
						   tOCT_UINT16 *	f_pusData )
{
	tOCT_UINT32 i;
	
	/* Start by asserting you SPI port's chip select lines, according to
	   the provided f_ulDeviceId */

	for( i=0; i < f_ulDataSize; i++ )
	{
		/* Send out f_pusData[i] over SPI */

		/* Fill f_pusData[i] with the data that was sampled on the receiving
		   end of the SPI port while the bits in f_pusData[i] were being sent
		   out */
	}
	
	/* Return the number of 16-bit words exchanged during the transaction.
	   Unless an error occurred, this should amount to f_ulDataSize. */
	return cOCTSPI_RC_ERROR;
}

/*--------------------------------------------------------------------------
	OctSpiPortInfoGet

	Retruns information about the porting's capabilities
----------------------------------------------------------------------------*/
int OctSpiPortInfoGet( void *			f_pSpiPortContext,
					   tOCT_UINT32 *	f_pulLastDeviceIndex )
{
	/* Set *f_pulLastDeviceIndex to the highest value that may take the
	   f_ulDeviceId argument to OctSpiPortTransaction(). */
	
	return cOCTSPI_RC_OK;
}


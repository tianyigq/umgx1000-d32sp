/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTSPI.h

Copyright (c) 2015 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit OCTVOC-02.01.10-B5-PR (2015/09/03)

$Revision: 7512 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/

#ifndef __OCTSPI_H__
#define __OCTSPI_H__

#include "../../../include/octdev_types.h"


/*******************************  DEFINES ***********************************/

/*	SPI port settings */
#define cOCTSPI_SPEED_HIGH		(0xfffffffe)	/* Request that the porting
												   uses its high clock rate */

/* Errors returned by the porting layer */
#define cOCTSPI_RC_OK			( 0)
#define cOCTSPI_RC_ERROR		(-1)	/* Generic porting error */
#define cOCTSPI_RC_TIMEOUT		(-2)	/* Operation timed out */
#define cOCTSPI_RC_BAD_PARAM	(-3)	/* Porting has been provided with an invalid parameter */

/*******************************  PROTOTYPES ***********************************/

int OctSpiPortOpen( void *			f_pSpiPortContext );

int OctSpiPortConfigure( void *			f_pSpiPortContext,
						 tOCT_UINT32	f_ulPolarity,
						 tOCT_UINT32	f_ulPhase,
						 tOCT_UINT32	f_ulClockKhz );

int OctSpiPortClose( void *		f_pSpiPortContext );

int OctSpiPortTransaction( void *			f_pSpiPortContext,
						   tOCT_UINT32		f_ulDeviceId,
						   tOCT_UINT32		f_ulDataSize,
						   tOCT_UINT16 *	f_pusData );

int OctSpiPortInfoGet( void *			f_pSpiPortContext,
					   tOCT_UINT32 *	f_pulLastDeviceIndex );

#endif /* __OCTSPI_H__ */

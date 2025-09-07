/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTSPI.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Octasic System Development Framework OCTSYSTEM-02.02.00-B264 (2014/12/01)

$Revision: 10605 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/

#ifndef __OCTSPI_H__
#define __OCTSPI_H__

#include "../../../include/octdev_types.h"

/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
extern "C" {
#endif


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


/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif /* __OCTSPI_H__ */

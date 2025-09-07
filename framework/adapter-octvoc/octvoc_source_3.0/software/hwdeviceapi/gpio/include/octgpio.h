/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTGPIO.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: Contains the definition of the interface of the GPIO porting
layer, to which the gpio implementation must adhere.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Octasic System Development Framework OCTSYSTEM-02.02.00-B264 (2014/12/01)

$Revision: 10789 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTGPIO_H__
#define __OCTGPIO_H__

/*****************************  INCLUDE FILES  *******************************/

#include "../../../include/octdev_types.h"

/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
extern "C" {
#endif

/*****************************  DEFINES  *******************************/

/* Errors returned by the porting layer */
#define cOCTGPIO_RC_OK			( 0)
#define cOCTGPIO_RC_ERROR		(-1)	/* Generic porting error */
#define cOCTGPIO_RC_TIMEOUT		(-2)	/* Operation timed out */
#define cOCTGPIO_RC_BAD_PARAM	(-3)	/* Porting has been provided with an invalid parameter */

	
/*****************************  PROTOTYPES  *******************************/

int OctGpioOpen( void *	f_pGpioContext );

int OctGpioClose( void * f_pGpioContext );

int OctGpioBankConfigure( void *		f_pGpioContext,
						  tOCT_UINT32	f_ulBankId,
						  tOCT_UINT32	f_ulDirection,
						  tOCT_UINT32	f_ulOpenDrain,
						  tOCT_UINT32	f_ulPinMask);

int OctGpioBankRead( void *			f_pGpioContext,
					 tOCT_UINT32	f_ulBankId,
					 tOCT_UINT32	*f_pulValue);

int OctGpioBankWrite( void *		f_pGpioContext,
					  tOCT_UINT32	f_ulBankId,
					  tOCT_UINT32	f_ulValue,
					  tOCT_UINT32	f_ulPinMask);

int OctGpioInfoGet( void *			f_pSpiPortContext,
					tOCT_UINT32 *	f_pulLastBankIndex );


/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif /* __OCTGPIO_H__ */

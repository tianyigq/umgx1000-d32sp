/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTGPIO.h

Copyright (c) 2015 Octasic Inc. All rights reserved.

Description: Contains the definition of the interface of the GPIO porting
layer, to which the gpio implementation must adhere.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit OCTVOC-02.01.10-B5-PR (2015/09/03)

$Revision: 6276 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTGPIO_H__
#define __OCTGPIO_H__

/*****************************  INCLUDE FILES  *******************************/

#include "../../../include/octdev_types.h"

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

#endif /* __OCTGPIO_H__ */

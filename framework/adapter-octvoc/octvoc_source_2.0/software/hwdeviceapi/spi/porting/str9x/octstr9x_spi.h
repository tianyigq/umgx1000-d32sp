/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTSTR9X_SPI.h

Copyright (c) 2013 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit OCTVOC-02.00.02-B6-PR (2013/08/14)

$Revision: 6382 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/

#ifndef __OCTSTR9X_SPI_H__
#define __OCTSTR9X_SPI_H__

#include "../../include/octspi.h"

#include <91x_lib.h>

/*******************************  STRUCTURE ***********************************/

typedef struct _OCTSTR9X_SPI_PORT_CONTEXT_
{
	SSP_TypeDef*		pSspPort;
	int					fInterruptTransaction;
	xSemaphoreHandle	Mutex;
	
} tOCTSTR9X_SPI_PORT_CONTEXT, *tPOCTSTR9X_SPI_PORT_CONTEXT;


#endif /* __OCTSTR9X_SPI_H__ */

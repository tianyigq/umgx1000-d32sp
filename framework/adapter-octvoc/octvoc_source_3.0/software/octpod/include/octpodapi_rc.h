/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTPODAPI_RC.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Octasic System Development Framework OCTSYSTEM-02.02.00-B264 (2014/12/01)

$Revision: 10895 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTPODAPI_RC_H__
#define __OCTPODAPI_RC_H__

/*****************************  INCLUDE FILES  *******************************/
#include <stdio.h>
#include "../../include/octdev_types.h"
#include "../../hwdeviceapi/include/octdevice_base.h"

/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
extern "C" {
#endif


/*****************************  DEFINES **************************************/

/*----------------------------------------------------------------------------
	Return Codes
----------------------------------------------------------------------------*/


#define cOCTPODAPI_RC_OK								0
														
#define cOCTPODAPI_RC_BAD_PARAM							(cOCTPODAPI_RC_BASE +  0)
#define cOCTPODAPI_RC_SPI_PORTING_ERROR					(cOCTPODAPI_RC_BASE +  1)
#define cOCTPODAPI_RC_GPIO_PORTING_ERROR				(cOCTPODAPI_RC_BASE +  2)
#define cOCTPODAPI_RC_SYS_BDI_RESPONSE_INVALID			(cOCTPODAPI_RC_BASE +  3)
#define cOCTPODAPI_RC_SYS_BDI_BUFFER_ERROR				(cOCTPODAPI_RC_BASE +  4)
#define cOCTPODAPI_RC_SYS_BDI_BUSY_ERROR				(cOCTPODAPI_RC_BASE +  5)
#define cOCTPODAPI_RC_SYS_BDI_DMA_ERROR					(cOCTPODAPI_RC_BASE +  6)
#define cOCTPODAPI_RC_UNSUPPORTED_OPTION				(cOCTPODAPI_RC_BASE +  7)
#define cOCTPODAPI_RC_TCP_TRANSPORT_ERROR				(cOCTPODAPI_RC_BASE +  8)
#define cOCTPODAPI_RC_INTERNAL_ERROR					(cOCTPODAPI_RC_BASE +  9)
#define cOCTPODAPI_RC_PROTOCOL_INVALID					(cOCTPODAPI_RC_BASE + 10)
#define cOCTPODAPI_RC_COMMAND_MISMATCH					(cOCTPODAPI_RC_BASE + 11)
#define cOCTPODAPI_RC_LOCK_ACQUISITION_FAILED			(cOCTPODAPI_RC_BASE + 12)
#define cOCTPODAPI_RC_UDP_TRANSPORT_ERROR				(cOCTPODAPI_RC_BASE + 13)
#define cOCTPODAPI_RC_TCP_PORTING_ERROR					(cOCTPODAPI_RC_BASE + 14)
#define cOCTPODAPI_RC_SYS_BDI_TIMEOUT					(cOCTPODAPI_RC_BASE + 15)
#define cOCTPODAPI_RC_SPI_PORTING_TIMEOUT				(cOCTPODAPI_RC_BASE + 16)
#define cOCTPODAPI_RC_DEVICE_INDEX_INVALID				(cOCTPODAPI_RC_BASE + 17)
#define cOCTPODAPI_RC_RESET_TIMEOUT						(cOCTPODAPI_RC_BASE + 18)


/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif


#endif /* __OCTPODAPI_RC_H__*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTPODAPI_RC2STRING.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: API Command Return Code string

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Octasic System Development Framework OCTSYSTEM-02.02.00-B264 (2014/12/01)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTPODAPI_RC2STRING_H__
#define __OCTPODAPI_RC2STRING_H__

/*****************************  INCLUDE FILES  *******************************/
#include "octpodapi_rc.h"

/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
extern "C" {
#endif

/* -------------------------------------------------------------------------------------
	mOCTPODAPI_RC2STRING
   -------------------------------------------------------------------------------------*/
#define mOCTPODAPI_RC2STRING( _f_ulRc ) \
	octpodapi_rc2string( _f_ulRc )

#ifndef OCTPODAPI_RC2STRING_DECLARE
extern const char * octpodapi_rc2string( tOCT_UINT32 f_ulRc );
#endif 

#ifdef OCTPODAPI_RC2STRING_DECLARE
#include <stdio.h>

/* -------------------------------------------------------------------------------------
	octpodapi_rc2string
   -------------------------------------------------------------------------------------*/
const char * octpodapi_rc2string( tOCT_UINT32 f_ulRc )
{
	static char g_szUnknownoctpodapi_rc2string[32];
	switch( f_ulRc )
	{
		case cOCTPODAPI_RC_OK:
			return "cOCTPODAPI_RC_OK";

		case cOCTPODAPI_RC_BAD_PARAM:
			return "cOCTPODAPI_RC_BAD_PARAM";

		case cOCTPODAPI_RC_SPI_PORTING_ERROR:
			return "cOCTPODAPI_RC_SPI_PORTING_ERROR";

		case cOCTPODAPI_RC_GPIO_PORTING_ERROR:
			return "cOCTPODAPI_RC_GPIO_PORTING_ERROR";

		case cOCTPODAPI_RC_SYS_BDI_RESPONSE_INVALID:
			return "cOCTPODAPI_RC_SYS_BDI_RESPONSE_INVALID";

		case cOCTPODAPI_RC_SYS_BDI_BUFFER_ERROR:
			return "cOCTPODAPI_RC_SYS_BDI_BUFFER_ERROR";

		case cOCTPODAPI_RC_SYS_BDI_BUSY_ERROR:
			return "cOCTPODAPI_RC_SYS_BDI_BUSY_ERROR";

		case cOCTPODAPI_RC_SYS_BDI_DMA_ERROR:
			return "cOCTPODAPI_RC_SYS_BDI_DMA_ERROR";

		case cOCTPODAPI_RC_UNSUPPORTED_OPTION:
			return "cOCTPODAPI_RC_UNSUPPORTED_OPTION";

		case cOCTPODAPI_RC_TCP_TRANSPORT_ERROR:
			return "cOCTPODAPI_RC_TCP_TRANSPORT_ERROR";

		case cOCTPODAPI_RC_INTERNAL_ERROR:
			return "cOCTPODAPI_RC_INTERNAL_ERROR";

		case cOCTPODAPI_RC_PROTOCOL_INVALID:
			return "cOCTPODAPI_RC_PROTOCOL_INVALID";

		case cOCTPODAPI_RC_COMMAND_MISMATCH:
			return "cOCTPODAPI_RC_COMMAND_MISMATCH";

		case cOCTPODAPI_RC_LOCK_ACQUISITION_FAILED:
			return "cOCTPODAPI_RC_LOCK_ACQUISITION_FAILED";

		case cOCTPODAPI_RC_UDP_TRANSPORT_ERROR:
			return "cOCTPODAPI_RC_UDP_TRANSPORT_ERROR";		

		case cOCTPODAPI_RC_TCP_PORTING_ERROR:
			return "cOCTPODAPI_RC_TCP_PORTING_ERROR";			

		case cOCTPODAPI_RC_SYS_BDI_TIMEOUT:
			return "cOCTPODAPI_RC_SYS_BDI_TIMEOUT";			

		case cOCTPODAPI_RC_SPI_PORTING_TIMEOUT:
			return "cOCTPODAPI_RC_SPI_PORTING_TIMEOUT";		

		case cOCTPODAPI_RC_DEVICE_INDEX_INVALID:
			return "cOCTPODAPI_RC_DEVICE_INDEX_INVALID";

		case cOCTPODAPI_RC_RESET_TIMEOUT:
			return "cOCTPODAPI_RC_RESET_TIMEOUT";

	}
	sprintf( g_szUnknownoctpodapi_rc2string, "0x%.8X", f_ulRc ); 
	return g_szUnknownoctpodapi_rc2string;
}

#endif /* OCTPODAPI_RC2STRING_DECLARE */

/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif /* __OCTPODAPI_RC2STRING_H__ */



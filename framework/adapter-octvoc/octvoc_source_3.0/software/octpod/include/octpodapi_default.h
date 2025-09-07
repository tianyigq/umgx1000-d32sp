/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTPODAPI_DEF.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Octasic System Development Framework OCTSYSTEM-02.02.00-B264 (2014/12/01)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTPODAPI_DEFAULT_H__
#define __OCTPODAPI_DEFAULT_H__

/*****************************  INCLUDE FILES  *******************************/
#include <string.h>
#include "octpodapi.h"

/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
extern "C" {
#endif


/*****************************  DEFINES **************************************/

/*----------------------------------------------------------------------------
	Default macro for tOCTPODAPI_DISCOVER_PARMS structure
----------------------------------------------------------------------------*/
#define mOCTPODAPI_DISCOVER_PARMS_DEF( _f_pParms )				\
{																\
	tPOCTPODAPI_DISCOVER_PARMS pParms = (_f_pParms);			\
	memset( pParms, 0, sizeof(*pParms) );						\
	pParms->ulTimeoutMs = 1000;									\
}

/*----------------------------------------------------------------------------
	Default macro for tOCTPODAPI_SESS_GET_SIZE_PARMS structure
----------------------------------------------------------------------------*/
#define mOCTPODAPI_SESS_GET_SIZE_PARMS_DEF( _f_pParms )				\
{																	\
	tPOCTPODAPI_SESS_GET_SIZE_PARMS pParms = (_f_pParms);			\
	memset( pParms, 0, sizeof(*pParms) );							\
}

/*----------------------------------------------------------------------------
	Default macro for tOCTPODAPI_SESS_OPEN_PARMS structure
----------------------------------------------------------------------------*/
#ifdef cOCTPODAPI_CONTROL_HOST
#define mOCTPODAPI_SESS_OPEN_PARMS_DEF( _f_pParms )						\
{																		\
	tPOCTPODAPI_SESS_OPEN_PARMS pParms = (_f_pParms);					\
	memset( pParms, 0, sizeof(*pParms) );								\
	pParms->TcpAddress.IpAddress.ulIpVersion = cOCTDEV_IP_VERSION_ENUM_4;	\
	pParms->TcpAddress.IpAddress.aulIpAddress[0] = cOCTPOD_IP_ADDRESS_DEFAULT;	\
	pParms->TcpAddress.ulTcpPort = cOCTPOD_TCP_PORT_DEFAULT;			\
	pParms->ulTimeoutMs			= 2000;									\
}
#endif /* cOCTPODAPI_CONTROL_HOST */
#ifdef cOCTPODAPI_EMBEDDED
#define mOCTPODAPI_SESS_OPEN_PARMS_DEF( _f_pParms )						\
{																		\
	tPOCTPODAPI_SESS_OPEN_PARMS pParms = (_f_pParms);					\
	memset( pParms, 0, sizeof(*pParms) );								\
	pParms->ulBdiTimeoutMs = 500;										\
}
#endif /* cOCTPODAPI_EMBEDDED */

/*----------------------------------------------------------------------------
	Default macro for tOCTPODAPI_SESS_CLOSE_PARMS structure
----------------------------------------------------------------------------*/
#define mOCTPODAPI_SESS_CLOSE_PARMS_DEF( _f_pParms )				\
{																	\
	tPOCTPODAPI_SESS_CLOSE_PARMS pParms = (_f_pParms);				\
	memset( pParms, 0, sizeof(*pParms) );							\
}

/*----------------------------------------------------------------------------
	Default macro for tOCTPODAPI_VERSION_GET_PARMS structure
----------------------------------------------------------------------------*/
#define mOCTPODAPI_VERSION_GET_PARMS_DEF( _f_pParms )			\
{																	\
	tPOCTPODAPI_VERSION_GET_PARMS pParms = (_f_pParms);		\
	memset( pParms, 0, sizeof(*pParms) );							\
}

/*----------------------------------------------------------------------------
	Default macro for mOCTPODAPI_INFO_GET_PARMS_DEF structure
----------------------------------------------------------------------------*/
#define mOCTPODAPI_INFO_GET_PARMS_DEF( _f_pParms )			\
{																	\
	tPOCTPODAPI_INFO_GET_PARMS pParms = (_f_pParms);		\
	memset( pParms, 0, sizeof(*pParms) );							\
}

#ifdef cOCTPODAPI_CONTROL_HOST
/*----------------------------------------------------------------------------
	Default macro for tOCTPODAPI_LOCK_ACQUIRE_PARMS structure
----------------------------------------------------------------------------*/
#define mOCTPODAPI_LOCK_ACQUIRE_PARMS_DEF( _f_pParms )			\
{																	\
	tPOCTPODAPI_LOCK_ACQUIRE_PARMS pParms = (_f_pParms);			\
	memset( pParms, 0, sizeof(*pParms) );							\
}
/*----------------------------------------------------------------------------
	Default macro for tOCTPODAPI_LOCK_RELEASE_PARMS structure
----------------------------------------------------------------------------*/
#define mOCTPODAPI_LOCK_RELEASE_PARMS_DEF( _f_pParms )			\
{																	\
	tPOCTPODAPI_LOCK_RELEASE_PARMS pParms = (_f_pParms);			\
	memset( pParms, 0, sizeof(*pParms) );							\
}

#endif /* cOCTPODAPI_CONTROL_HOST */

/*----------------------------------------------------------------------------
	Default macro for tOCTPODAPI_DEVICE_INFO_GET_PARMS structure
----------------------------------------------------------------------------*/
#define mOCTPODAPI_DEVICE_INFO_GET_PARMS_DEF( _f_pParms )			\
{																	\
	tPOCTPODAPI_DEVICE_INFO_GET_PARMS pParms = (_f_pParms);			\
	memset( pParms, 0, sizeof(*pParms) );							\
}

/*----------------------------------------------------------------------------
	Default macro for tOCTPODAPI_SPI_CONFIGURE_PARMS structure
----------------------------------------------------------------------------*/
#define mOCTPODAPI_SPI_CONFIGURE_PARMS_DEF( _f_pParms )				\
{																	\
	tPOCTPODAPI_SPI_CONFIGURE_PARMS pParms = (_f_pParms);			\
	memset( pParms, 0, sizeof(*pParms) );							\
	pParms->ulPolarity = 1;											\
	pParms->ulClockKhz = cOCTPOD_SPI_PORT_SPEED_HIGH;				\
}
	
/*----------------------------------------------------------------------------
	Default macro for tOCTPODAPI_SPI_TRANSACTION_PARMS structure
----------------------------------------------------------------------------*/
#define mOCTPODAPI_SPI_TRANSACTION_PARMS_DEF( _f_pParms )			\
{																	\
	tPOCTPODAPI_SPI_TRANSACTION_PARMS pParms = (_f_pParms);			\
	memset( pParms, 0, sizeof(*pParms) );							\
	pParms->ulNumWord = 1;											\
}
	
/*----------------------------------------------------------------------------
	Default macro for tOCTPODAPI_GPIO_READ_PARMS_PARMS structure
----------------------------------------------------------------------------*/
#define mOCTPODAPI_GPIO_READ_PARMS_DEF( _f_pParms )					\
{																	\
	tPOCTPODAPI_GPIO_READ_PARMS pParms = (_f_pParms);				\
	memset( pParms, 0, sizeof(*pParms) );							\
}


/*----------------------------------------------------------------------------
	Default macro for tOCTPODAPI_GPIO_WRITE_PARMS structure
----------------------------------------------------------------------------*/
#define mOCTPODAPI_GPIO_WRITE_PARMS_DEF( _f_pParms )				\
{																	\
	tPOCTPODAPI_GPIO_WRITE_PARMS pParms = (_f_pParms);				\
	memset( pParms, 0, sizeof(*pParms) );							\
}

/*----------------------------------------------------------------------------
	Default macro for tPOCTPODAPI_GPIO_CONFIGURE_PARMS structure
----------------------------------------------------------------------------*/
#define mOCTPODAPI_GPIO_CONFIGURE_PARMS_DEF( _f_pParms )			\
{																	\
	tPOCTPODAPI_GPIO_CONFIGURE_PARMS pParms = (_f_pParms);	\
	memset( pParms, 0, sizeof(*pParms) );							\
}

/*----------------------------------------------------------------------------
	Default macro for tPOCTPODAPI_DEVICE_INFO_GET_PARMS structure
----------------------------------------------------------------------------*/
#define mOCTPODAPI_DEVICE_INFO_GET_PARMS_DEF( _f_pParms )					\
{																			\
	tPOCTPODAPI_DEVICE_INFO_GET_PARMS pParms = (_f_pParms);					\
	memset( pParms, 0, sizeof(*pParms) );									\
}

/*----------------------------------------------------------------------------
	Default macro for tPOCTPODAPI_DEVICE_MEM_READ_PARMS structure
----------------------------------------------------------------------------*/
#define mOCTPODAPI_DEVICE_MEM_READ_PARMS_DEF( _f_pParms )		\
{																			\
	tPOCTPODAPI_DEVICE_MEM_READ_PARMS pParms = (_f_pParms);	\
	memset( pParms, 0, sizeof(*pParms) );									\
	pParms->fPlaintext = 1;													\
	pParms->ulNumByte = sizeof(tOCT_UINT32);								\
}

/*----------------------------------------------------------------------------
	Default macro for tPOCTPODAPI_DEVICE_MEM_WRITE_PARMS structure
----------------------------------------------------------------------------*/
#define mOCTPODAPI_DEVICE_MEM_WRITE_PARMS_DEF( _f_pParms )		\
{																			\
	tPOCTPODAPI_DEVICE_MEM_WRITE_PARMS pParms = (_f_pParms);	\
	memset( pParms, 0, sizeof(*pParms) );									\
	pParms->fPlaintext = 1;													\
}

/*----------------------------------------------------------------------------
	Default macro for tOCTPODAPI_DEVICE_IO_READ_PARMS structure
----------------------------------------------------------------------------*/
#define mOCTPODAPI_DEVICE_IO_READ_PARMS_DEF( _f_pParms )					\
{																			\
	tPOCTPODAPI_DEVICE_IO_READ_PARMS pParms = (_f_pParms);					\
	memset( pParms, 0, sizeof(*pParms) );									\
	pParms->ulNumDword = 1;													\
}

/*----------------------------------------------------------------------------
	Default macro for tOCTPODAPI_DEVICE_IO_WRITE_PARMS structure
----------------------------------------------------------------------------*/
#define mOCTPODAPI_DEVICE_IO_WRITE_PARMS_DEF( _f_pParms )					\
{																			\
	tPOCTPODAPI_DEVICE_IO_WRITE_PARMS pParms = (_f_pParms);					\
	memset( pParms, 0, sizeof(*pParms) );									\
	pParms->ulNumDword = 1;													\
}
/*----------------------------------------------------------------------------
	Default macro for tOCTPODAPI_DEVICE_RESET_PARMS structure
----------------------------------------------------------------------------*/
#define mOCTPODAPI_DEVICE_RESET_PARMS_DEF( _f_pParms )					\
{																			\
	tPOCTPODAPI_DEVICE_RESET_PARMS pParms = (_f_pParms);					\
	memset( pParms, 0, sizeof(*pParms) );									\
	pParms->fDevice = 1;													\
}
/*----------------------------------------------------------------------------
	Default macro for tOCTPODAPI_DEVICE_STATUS_GET_PARMS structure
----------------------------------------------------------------------------*/
#define mOCTPODAPI_DEVICE_STATUS_GET_PARMS_DEF( _f_pParms )					\
{																			\
	tPOCTPODAPI_DEVICE_STATUS_GET_PARMS pParms = (_f_pParms);					\
	memset( pParms, 0, sizeof(*pParms) );									\
}
/*----------------------------------------------------------------------------
	Default macro for tOCTPODAPI_DEVICE_KEY_SET_PARMS structure
----------------------------------------------------------------------------*/
#define mOCTPODAPI_DEVICE_KEY_SET_PARMS_DEF( _f_pParms )					\
{																			\
	tPOCTPODAPI_DEVICE_KEY_SET_PARMS pParms = (_f_pParms);					\
	memset( pParms, 0, sizeof(*pParms) );									\
}

/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif /* __OCTPODAPI_DEFAULT_H__*/

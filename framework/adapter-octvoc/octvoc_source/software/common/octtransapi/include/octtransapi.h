/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTTRANS_API.h

Copyright (c) 2015 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit OCTVOC-02.01.10-B5-PR (2015/09/03)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTTRANSAPI_H__
#define __OCTTRANSAPI_H__

/*****************************  INCLUDE FILES  *******************************/
#include "../../../include/octdev_types.h"


/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
extern "C" {
#endif

/*****************************  DEFINES **************************************/
/*----------------------------------------------------------------------------
	Transport RC
----------------------------------------------------------------------------*/
#define cOCTTRANSAPI_RC_ERROR_NONE			0		/* No error */
#define cOCTTRANSAPI_RC_ERROR_PORTING		-1		/* corruption in porting implementation */
#define cOCTTRANSAPI_RC_ERROR_TRANSPORT		-2		/* transport problem .. remote disconnect, etc */
#define cOCTTRANSAPI_RC_ERROR_PARAM			-3		/* function param are not valid */

/*----------------------------------------------------------------------------
	Keep previous compatibility.
----------------------------------------------------------------------------*/
#ifdef OCTVC1_PKT_API_TRANSPORT_OPT_SELECT
#ifndef OCTTRANSAPI_OPT_SELECT	
#define OCTTRANSAPI_OPT_SELECT	
#endif /* OCTTRANSAPI_OPT_SELECT */
#endif /* OCTVC1_PKT_API_TRANSPORT_OPT_SELECT */

/*----------------------------------------------------------------------------
	Make sure we use SELECT option under WIN32
----------------------------------------------------------------------------*/
#ifdef WIN32
#ifndef OCTTRANSAPI_OPT_SELECT
#define OCTTRANSAPI_OPT_SELECT
#endif /* OCTTRANSAPI_OPT_SELECT */
#endif /* WIN32 */


#ifdef OCTTRANSAPI_OPT_SELECT

/*----------------------------------------------------------------------------
	Transport object is not ready for a non-blocking operation
----------------------------------------------------------------------------*/
#define cOCTTRANSAPI_SELECT_STATE_NONE		(0)

/*----------------------------------------------------------------------------
	Transport object is ready for a non-blocking receive operation
----------------------------------------------------------------------------*/
#define cOCTTRANSAPI_SELECT_STATE_RECV		(1)

#endif /* OCTTRANSAPI_OPT_SELECT */


/*----------------------------------------------------------------------------
	Endless timeout value.
----------------------------------------------------------------------------*/
#define cOCTTRANSAPI_TIMEOUT_FOREVER	cOCTDEV_TIMEOUT_FOREVER


/*----------------------------------------------------------------------------
	Transport API handle
----------------------------------------------------------------------------*/
#define tOCTTRANSAPI_HANDLE	void *
#define tOCTTRANSAPI_CONTEXT	void *

/*----------------------------------------------------------------------------
	Transport common def
----------------------------------------------------------------------------*/
#define tOCTTRANSAPI_MAC_ADDRESS	tOCTDEV_MAC_ADDRESS
#define tPOCTTRANSAPI_MAC_ADDRESS	tOCTDEV_MAC_ADDRESS*

#define tOCTTRANSAPI_UDP_ADDRESS	tOCTDEV_UDP_ADDRESS
#define tPOCTTRANSAPI_UDP_ADDRESS	tOCTDEV_UDP_ADDRESS*

#define tOCTTRANSAPI_TCP_ADDRESS	tOCTDEV_TCP_ADDRESS
#define tPOCTTRANSAPI_TCP_ADDRESS	tOCTDEV_TCP_ADDRESS*


#define tOCTTRANSAPI_IP_VERSION_ENUM			tOCTDEV_IP_VERSION_ENUM
#define cOCTTRANSAPI_IP_VERSION_ENUM_4			cOCTDEV_IP_VERSION_ENUM_4
#define cOCTTRANSAPI_IP_VERSION_ENUM_6			cOCTDEV_IP_VERSION_ENUM_6
#define cOCTTRANSAPI_IP_VERSION_ENUM_INVALID	cOCTDEV_IP_VERSION_ENUM_INVALID



/*****************************  FUNCTIONS ************************************/


/*****************************  MACROS ************************************/


/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif /* __OCTTRANSAPI_H__*/



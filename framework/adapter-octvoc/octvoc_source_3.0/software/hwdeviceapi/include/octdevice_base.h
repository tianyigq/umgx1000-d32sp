/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTDEVICE_BASE.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: Contains the definition of the return code base values for the various
common Octasic APIs.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Octasic System Development Framework OCTSYSTEM-02.02.00-B264 (2014/12/01)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/
#include "../../include/octdev_rc_base.h"

#ifndef __OCTVDEVICE_BASE_H__
#define __OCTVDEVICE_BASE_H__


/****************************************************************************
	Device API utility unique identifiers
 ****************************************************************************/
#define cOCT1010DIAGAPI_UID						( 0x01 )	
#define cOCTMFA_API_UID							( 0x02 )
#define cOCTPOD_API_UID							( 0x03 )

/****************************************************************************
	Device identifier bases
 ****************************************************************************/

#define cOCT1010DIAGAPI_RC_BASE					( (cOCT1010DIAGAPI_UID << 16) + cOCTDEVICE_API_RC_BASE )
#define cOCTMFA_API_RC_BASE						( (cOCTMFA_API_UID << 16) + cOCTDEVICE_API_RC_BASE )
#define cOCTPODAPI_RC_BASE						( (cOCTPOD_API_UID << 16) + cOCTDEVICE_API_RC_BASE )

#endif /* __OCTVDEVICE_BASE_H__ */

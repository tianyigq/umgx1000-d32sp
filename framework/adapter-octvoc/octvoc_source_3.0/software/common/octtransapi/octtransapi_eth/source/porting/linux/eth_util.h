#if defined( _LINUX_ ) || defined( __linux__ )
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: ETH_UTIL.c

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: ETH linux porting transport

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release. 

Release: Octasic System Development Framework OCTSYSTEM-02.02.00-B243 (2014/12/01)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __ETH_UTIL_H__
#define __ETH_UTIL_H__

/*****************************  INCLUDE FILES  *******************************/
#include "../../../include/octtransapi_eth.h"

/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
extern "C" {
#endif

/****************************  STATIC FUNCTION ********************************/
extern tOCTTRANSAPI_RC_ERROR TransApiEthGetLocalMac(unsigned f_uiIndex, tOCTTRANSAPI_MAC_ADDRESS *f_pMacAddress, char *f_pszName );
extern tOCTTRANSAPI_RC_ERROR TransApiEthGetLocalMacByName(char *f_pszInterfaceName, tOCTTRANSAPI_MAC_ADDRESS *f_pMacAddress, unsigned * f_uiIndex );
extern tOCTTRANSAPI_RC_ERROR TransApiEthGetLocalMacIndex(tOCTTRANSAPI_MAC_ADDRESS *f_pMacAddress, unsigned * f_puiIndex, char *f_pszInterfaceName );

/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif /* __ETH_UTIL_H__*/
#endif /* __linux__ */

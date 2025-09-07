/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTVC1_APP.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: Contains the definition of the OCTVC1 API.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Octasic_Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTVC1_APP_H__
#define __OCTVC1_APP_H__


/*****************************  INCLUDE FILES  *******************************/
#include "../octdev_types.h"
/****************************************************************************
	Generic application definitions
 ****************************************************************************/

#define cOCTVC1_APP_COMPANY_NAME			"Octasic"
#define cOCTVC1_APP_PRODUCT_NAME			"Vocallo Media Gateway"
#define cOCTVC1_APP_PRODUCT_SHORT_NAME			"mgw"
#define cOCTVC1_APP_VERSION_MAJOR			3
#define cOCTVC1_APP_VERSION_MINOR			0
#define cOCTVC1_APP_VERSION_MAINTENANCE			0
#define cOCTVC1_APP_VERSION_BUILD			0
#define cOCTVC1_APP_VERSION_ID			((cOCTVC1_APP_VERSION_MAJOR << 25) + \
								(cOCTVC1_APP_VERSION_MINOR << 18) + \
								(cOCTVC1_APP_VERSION_MAINTENANCE << 11) + \
								(cOCTVC1_APP_VERSION_BUILD) ) 

#endif /* __OCTVC1_APP_H__ */


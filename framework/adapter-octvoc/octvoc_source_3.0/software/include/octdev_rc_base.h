/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTDEV_RC_BASE.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTDEV_RC_BASE_H__
#define __OCTDEV_RC_BASE_H__


/************************  COMMON DEFINITIONS  *******************************/

/*-------------------------------------------------------------------------------------
 	Gemeric Return Code bases
-------------------------------------------------------------------------------------*/

#define cOCTADF_TARGET_RC_BASE								0x01000000	
#define cOCTVC1_API_RC_BASE									0x0A000000	
#define cOCTCOMMON_API_RC_BASE								0x0E000000	
#define cOCTDEVICE_API_RC_BASE								0x0F000000	

/*-------------------------------------------------------------------------------------
 	Return Code fatal flag
-------------------------------------------------------------------------------------*/

#define cOCTDEV_RC_FATAL_FLAG								0x80000000	

/*-------------------------------------------------------------------------------------
 	MGW OCTDEV Return Code bases
-------------------------------------------------------------------------------------*/

#define cOCTVQE1_API_RC_BASE								0x0B000000	
#define cOCTEC2_API_RC_BASE									0x0C000000	
#define cOCTVEB_API_RC_BASE									0x0D000000	

#endif /* __OCTDEV_RC_BASE_H__ */


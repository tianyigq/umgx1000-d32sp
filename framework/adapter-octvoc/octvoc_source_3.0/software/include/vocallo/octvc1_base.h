/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTVC1_BASE.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: Contains the definition of the OCTVC1 API.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Octasic_Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTVC1_BASE_H__
#define __OCTVC1_BASE_H__


/*****************************  INCLUDE FILES  *******************************/
#include "../octdev_rc_base.h"

/****************************************************************************
	Command identifier base
 ****************************************************************************/
#define cOCTVC1_CID_BASE                        ( 0x00100000 )

/****************************************************************************
	Event identifier base
 ****************************************************************************/
#define cOCTVC1_EID_BASE                        ( 0x00200000 )

/****************************************************************************
	Supervisory identifier base
 ****************************************************************************/
#define cOCTVC1_SID_BASE                        ( 0x00300000 )

/****************************************************************************
	return code identifier base
 ****************************************************************************/
#define cOCTVC1_RC_BASE                         ( cOCTVC1_API_RC_BASE )

/****************************************************************************
	Module unique identifiers
 ****************************************************************************/
#define cOCTVC1_GENERIC_UID                     ( 0x00 )
#define cOCTVC1_MAIN_UID                        ( 0x01 )
#define cOCTVC1_PKT_API_UID                     ( 0x02 )
#define cOCTVC1_CTRL_UID                        ( 0x03 )
#define cOCTVC1_LICENSING_UID                   ( 0x04 )
#define cOCTVC1_VSPMP_VOC_UID                   ( 0x08 )
#define cOCTVC1_CPP_UID                         ( 0x09 )
#define cOCTVC1_NET_UID                         ( 0x0A )
#define cOCTVC1_VSPMP_VID_UID                   ( 0x0B )

/****************************************************************************
	Module identifier bases
 ****************************************************************************/

/* Module: GENERIC */
#define cOCTVC1_GENERIC_RC_BASE                 ( (cOCTVC1_GENERIC_UID << 16) + cOCTVC1_RC_BASE )

/* Module: MAIN */
#define cOCTVC1_MAIN_CID_BASE                   ( (cOCTVC1_MAIN_UID << 16) + cOCTVC1_CID_BASE )
#define cOCTVC1_MAIN_EID_BASE                   ( (cOCTVC1_MAIN_UID << 16) + cOCTVC1_EID_BASE )
#define cOCTVC1_MAIN_RC_BASE                    ( (cOCTVC1_MAIN_UID << 16) + cOCTVC1_RC_BASE )

/* Module: PKT_API */
#define cOCTVC1_PKT_API_RC_BASE                 ( (cOCTVC1_PKT_API_UID << 16) + cOCTVC1_RC_BASE )

/* Module: CTRL */
#define cOCTVC1_CTRL_SID_BASE                   ( (cOCTVC1_CTRL_UID << 16) + cOCTVC1_SID_BASE )

/* Module: LICENSING */
#define cOCTVC1_LICENSING_RC_BASE               ( (cOCTVC1_LICENSING_UID << 16) + cOCTVC1_RC_BASE )

/* Module: VSPMP_VOC */
#define cOCTVC1_VSPMP_VOC_CID_BASE              ( (cOCTVC1_VSPMP_VOC_UID << 16) + cOCTVC1_CID_BASE )
#define cOCTVC1_VSPMP_VOC_EID_BASE              ( (cOCTVC1_VSPMP_VOC_UID << 16) + cOCTVC1_EID_BASE )
#define cOCTVC1_VSPMP_VOC_RC_BASE               ( (cOCTVC1_VSPMP_VOC_UID << 16) + cOCTVC1_RC_BASE )

/* Module: CPP */
#define cOCTVC1_CPP_CID_BASE                    ( (cOCTVC1_CPP_UID << 16) + cOCTVC1_CID_BASE )
#define cOCTVC1_CPP_RC_BASE                     ( (cOCTVC1_CPP_UID << 16) + cOCTVC1_RC_BASE )

/* Module: NET */
#define cOCTVC1_NET_CID_BASE                    ( (cOCTVC1_NET_UID << 16) + cOCTVC1_CID_BASE )
#define cOCTVC1_NET_EID_BASE                    ( (cOCTVC1_NET_UID << 16) + cOCTVC1_EID_BASE )
#define cOCTVC1_NET_RC_BASE                     ( (cOCTVC1_NET_UID << 16) + cOCTVC1_RC_BASE )

/* Module: VSPMP_VID */
#define cOCTVC1_VSPMP_VID_CID_BASE              ( (cOCTVC1_VSPMP_VID_UID << 16) + cOCTVC1_CID_BASE )
#define cOCTVC1_VSPMP_VID_EID_BASE              ( (cOCTVC1_VSPMP_VID_UID << 16) + cOCTVC1_EID_BASE )
#define cOCTVC1_VSPMP_VID_RC_BASE               ( (cOCTVC1_VSPMP_VID_UID << 16) + cOCTVC1_RC_BASE )

#endif /* __OCTVC1_BASE_H__ */


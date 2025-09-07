/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTMEDIA_BASE.h

$Octasic_Copyright: $

Description: Contains the definition of the OCTMEDIA API.

$Octasic_Confidentiality: $

$Octasic_Release: $

$Octasic_Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTMEDIA_BASE_H__
#define __OCTMEDIA_BASE_H__


/*****************************  INCLUDE FILES  *******************************/
#include "../../include/octdev_rc_base.h"

/****************************************************************************
	Command identifier base
 ****************************************************************************/
#define cOCTMEDIA_CID_BASE                      ( 0x00100000 )

/****************************************************************************
	Event identifier base
 ****************************************************************************/
#define cOCTMEDIA_EID_BASE                      ( 0x00200000 )

/****************************************************************************
	Supervisory identifier base
 ****************************************************************************/
#define cOCTMEDIA_SID_BASE                      ( 0x00300000 )

/****************************************************************************
	return code identifier base
 ****************************************************************************/
#define cOCTMEDIA_RC_BASE                       ( 0x00400000 )

/****************************************************************************
	Module unique identifiers
 ****************************************************************************/
#define cOCTMEDIA_FSE_UID                       ( 0x01 )

/****************************************************************************
	Module identifier bases
 ****************************************************************************/

/* Module: FSE */
#define cOCTMEDIA_FSE_CID_BASE                  ( (cOCTMEDIA_FSE_UID << 16) + cOCTMEDIA_CID_BASE )
#define cOCTMEDIA_FSE_EID_BASE                  ( (cOCTMEDIA_FSE_UID << 16) + cOCTMEDIA_EID_BASE )
#define cOCTMEDIA_FSE_RC_BASE                   ( (cOCTMEDIA_FSE_UID << 16) + cOCTMEDIA_RC_BASE )

#endif /* __OCTMEDIA_BASE_H__ */


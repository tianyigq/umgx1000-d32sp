/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTVC1_CPP_ID.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: Contains the identifiers for the CPP API.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Octasic_Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTVC1_CPP_ID_H__
#define __OCTVC1_CPP_ID_H__


/*****************************  INCLUDE FILES  *******************************/
#include "../octvc1_base.h"

/****************************************************************************
	Command IDs
 ****************************************************************************/
#define cOCTVC1_CPP_MSG_MODULE_STATS_GLOBAL_CID         ( 0x001 + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_MODULE_STATS_IP_CID             ( 0x002 + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_MODULE_STATS_ETH_CID            ( 0x003 + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_MODULE_GET_CONFIG_CID           ( 0x004 + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_RX_UDP_PORT_OPEN_CID            ( 0x010 + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_RX_UDP_PORT_CLOSE_CID           ( 0x011 + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CID           ( 0x012 + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_RX_UDP_PORT_ACTIVATE_CNCT_CID   ( 0x013 + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_RX_UDP_PORT_DEACTIVATE_CNCT_CID ( 0x014 + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CNCT_CID      ( 0x015 + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_TX_UDP_CNCT_OPEN_CID            ( 0x016 + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_TX_UDP_CNCT_MODIFY_CID          ( 0x017 + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_TX_UDP_CNCT_CLOSE_CID           ( 0x018 + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_TX_UDP_CNCT_STATS_CID           ( 0x019 + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_RX_IP_PORT_OPEN_CID             ( 0x01A + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_RX_IP_PORT_CLOSE_CID            ( 0x01B + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_RX_IP_PORT_STATS_CID            ( 0x01C + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_RX_TCP_PORT_OPEN_CID            ( 0x01D + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_RX_TCP_PORT_CLOSE_CID           ( 0x01E + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CID           ( 0x01F + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_RX_TCP_PORT_ACTIVATE_CNCT_CID   ( 0x020 + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_RX_TCP_PORT_DEACTIVATE_CNCT_CID ( 0x021 + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CNCT_CID      ( 0x022 + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_FORWARD_OPEN_CID                ( 0x023 + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_FORWARD_CLOSE_CID               ( 0x024 + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_FORWARD_STATS_CID               ( 0x025 + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_FORWARD_INFO_CID                ( 0x026 + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_MODULE_ADD_DEST_CID             ( 0x030 + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_MODULE_REMOVE_DEST_CID          ( 0x031 + cOCTVC1_CPP_CID_BASE )
#define cOCTVC1_CPP_MSG_MODULE_INFO_DEST_CID            ( 0x032 + cOCTVC1_CPP_CID_BASE )

#define cOCTVC1_CPP_CID_MAX                             (( 0x032 + 1 ) & 0xFFF)


#endif /* __OCTVC1_CPP_ID_H__ */


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTVC1_VSPMP_VID_ID.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: Contains the identifiers for the VSPMP_VID API.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Octasic_Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTVC1_VSPMP_VID_ID_H__
#define __OCTVC1_VSPMP_VID_ID_H__


/*****************************  INCLUDE FILES  *******************************/
#include "../octvc1_base.h"

/****************************************************************************
	Command IDs
 ****************************************************************************/
#define cOCTVC1_VSPMP_VID_MSG_TX_TERM_OPEN_CID                  ( 0x001 + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_CID                    ( 0x002 + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_CID                  ( 0x003 + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_TERM_DISCONNECT_CID               ( 0x004 + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_CID                ( 0x005 + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_TX_TERM_MODIFY_CID                ( 0x006 + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_EVT_CID               ( 0x007 + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_CID                  ( 0x008 + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_TX_TERM_INFO_CID                  ( 0x009 + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_RX_TERM_STATS_CID                 ( 0x00A + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_TX_TERM_STATS_CID                 ( 0x00B + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_DEST_CID              ( 0x00C + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_RXTX_TERM_LIST_CID                ( 0x00D + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_RX_TERM_LIST_CID                  ( 0x00E + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_MODE_CID              ( 0x00F + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_TX_TERM_LIST_CID                  ( 0x010 + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_TEST_CID           ( 0x012 + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_TEST_CID             ( 0x013 + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_MIXER_INFO_CID                    ( 0x014 + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_CID                  ( 0x015 + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_MIXER_STATS_CID                   ( 0x016 + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_MIXER_OPEN_CID                    ( 0x017 + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_MIXER_CLOSE_CID                   ( 0x018 + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_MIXER_ADD_LAYER_CID               ( 0x019 + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_MIXER_REMOVE_LAYER_CID            ( 0x01A + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_CID            ( 0x01B + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_MIXER_INFO_LAYER_CID              ( 0x01C + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_CID                  ( 0x01D + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_CID                 ( 0x01E + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_GRAPHIC_INFO_CID                  ( 0x01F + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_CID                 ( 0x020 + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_MODULE_GET_CONFIG_CID             ( 0x021 + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_EVT_CID              ( 0x022 + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_DEST_CID             ( 0x023 + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_RXTX_TERM_GROUP_CID               ( 0x024 + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_RXTX_TERM_UNGROUP_CID             ( 0x025 + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_RXTX_TERM_INFO_CID                ( 0x026 + cOCTVC1_VSPMP_VID_CID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_RX_TERM_OPEN_CID                  ( 0x02A + cOCTVC1_VSPMP_VID_CID_BASE )

#define cOCTVC1_VSPMP_VID_CID_MAX                               (( 0x047 + 1 ) & 0xFFF)

/****************************************************************************
	Event IDs
 ****************************************************************************/
#define cOCTVC1_VSPMP_VID_MSG_RX_TERM_ERROR_EID                         ( 0x0001 + cOCTVC1_VSPMP_VID_EID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_TX_TERM_ERROR_EID                         ( 0x0002 + cOCTVC1_VSPMP_VID_EID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_RX_TERM_RESOLUTION_CHANGE_EID             ( 0x0003 + cOCTVC1_VSPMP_VID_EID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_MIXER_ERROR_EID                           ( 0x0006 + cOCTVC1_VSPMP_VID_EID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_RX_TERM_JITTER_BUFFER_RESET_EID           ( 0x0007 + cOCTVC1_VSPMP_VID_EID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_RX_TERM_BAD_DECODER_CONFIG_EID            ( 0x0008 + cOCTVC1_VSPMP_VID_EID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_TERM_FRAME_DROPPED_EID                    ( 0x0009 + cOCTVC1_VSPMP_VID_EID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_TERM_CHECKPOINT_EID                       ( 0x000A + cOCTVC1_VSPMP_VID_EID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_MIXER_CHECKPOINT_EID                      ( 0x000B + cOCTVC1_VSPMP_VID_EID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_TERM_EFFECT_CHECKPOINT_EID                ( 0x000C + cOCTVC1_VSPMP_VID_EID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_RX_TERM_UNKNOWN_RTP_PAYLOAD_TYPE_EID      ( 0x000D + cOCTVC1_VSPMP_VID_EID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_RX_TERM_DECODER_CONFIG_EID                ( 0x000E + cOCTVC1_VSPMP_VID_EID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_MIXER_EFFECT_CHECKPOINT_EID               ( 0x000F + cOCTVC1_VSPMP_VID_EID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_RX_TERM_PACKET_LOSS_EID                   ( 0x0010 + cOCTVC1_VSPMP_VID_EID_BASE )
#define cOCTVC1_VSPMP_VID_MSG_RX_TERM_FRAME_DECODED_EID                 ( 0x0012 + cOCTVC1_VSPMP_VID_EID_BASE )

#define cOCTVC1_VSPMP_VID_EID_MAX                                       (( 0x0012 + 1 ) & 0xFFFF)


#endif /* __OCTVC1_VSPMP_VID_ID_H__ */


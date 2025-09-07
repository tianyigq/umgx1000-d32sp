/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTMEDIA_FSE_ID.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: Contains the identifiers for the FSE API.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Octasic_Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTMEDIA_FSE_ID_H__
#define __OCTMEDIA_FSE_ID_H__


/*****************************  INCLUDE FILES  *******************************/
#include "../octmedia_base.h"
#include "../octmedia_msg.h"

/****************************************************************************
	Command IDs
 ****************************************************************************/
#define cOCTMEDIA_FSE_MSG_PLAYER_OPEN_CID                          ( 0x001 + cOCTMEDIA_FSE_CID_BASE )
#define cOCTMEDIA_FSE_MSG_PLAYER_MODIFY_CID                        ( 0x002 + cOCTMEDIA_FSE_CID_BASE )
#define cOCTMEDIA_FSE_MSG_PLAYER_INFO_CID                          ( 0x003 + cOCTMEDIA_FSE_CID_BASE )
#define cOCTMEDIA_FSE_MSG_RECORDER_OPEN_CID                        ( 0x005 + cOCTMEDIA_FSE_CID_BASE )
#define cOCTMEDIA_FSE_MSG_RECORDER_MODIFY_CID                      ( 0x006 + cOCTMEDIA_FSE_CID_BASE )
#define cOCTMEDIA_FSE_MSG_RECORDER_INFO_CID                        ( 0x007 + cOCTMEDIA_FSE_CID_BASE )
#define cOCTMEDIA_FSE_MSG_STREAMER_CLOSE_CID                       ( 0x009 + cOCTMEDIA_FSE_CID_BASE )
#define cOCTMEDIA_FSE_MSG_STREAMER_INFO_CID                        ( 0x00A + cOCTMEDIA_FSE_CID_BASE )
#define cOCTMEDIA_FSE_MSG_STREAMER_START_CID                       ( 0x00C + cOCTMEDIA_FSE_CID_BASE )
#define cOCTMEDIA_FSE_MSG_STREAMER_PAUSE_CID                       ( 0x00D + cOCTMEDIA_FSE_CID_BASE )
#define cOCTMEDIA_FSE_MSG_STREAMER_STOP_CID                        ( 0x00E + cOCTMEDIA_FSE_CID_BASE )
#define cOCTMEDIA_FSE_MSG_STREAMER_ADD_REMOTE_CID                  ( 0x00F + cOCTMEDIA_FSE_CID_BASE )
#define cOCTMEDIA_FSE_MSG_STREAMER_REMOVE_REMOTE_CID               ( 0x010 + cOCTMEDIA_FSE_CID_BASE )
#define cOCTMEDIA_FSE_MSG_STREAMER_MODIFY_REMOTE_CID               ( 0x011 + cOCTMEDIA_FSE_CID_BASE )
#define cOCTMEDIA_FSE_MSG_STREAMER_INFO_REMOTE_CID                 ( 0x012 + cOCTMEDIA_FSE_CID_BASE )
#define cOCTMEDIA_FSE_MSG_STREAMER_STATS_CID                       ( 0x013 + cOCTMEDIA_FSE_CID_BASE )
#define cOCTMEDIA_FSE_MSG_STREAMER_REFRESH_REMOTE_FLOW_CONTROL_CID ( 0x014 + cOCTMEDIA_FSE_CID_BASE )

#define cOCTMEDIA_FSE_CID_MAX                                      (( 0x014 + 1 ) & 0xFFF)

/****************************************************************************
	Event IDs
 ****************************************************************************/
#define cOCTMEDIA_FSE_MSG_PLAYER_ERROR_EID                ( 0x0001 + cOCTMEDIA_FSE_EID_BASE )
#define cOCTMEDIA_FSE_MSG_PLAYER_FILE_COMPLETED_EID       ( 0x0002 + cOCTMEDIA_FSE_EID_BASE )
#define cOCTMEDIA_FSE_MSG_PLAYER_FILE_FLUSH_COMPLETED_EID ( 0x0003 + cOCTMEDIA_FSE_EID_BASE )

#define cOCTMEDIA_FSE_EID_MAX                             (( 0x0003 + 1 ) & 0xFFFF)


#endif /* __OCTMEDIA_FSE_ID_H__ */


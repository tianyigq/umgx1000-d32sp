/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: octmedia_id2string.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description:

This file contains the id2string implementation for package OCTMEDIA

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision:  $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/


#ifndef __OCTMEDIA_ID2STRING__
#define __OCTMEDIA_ID2STRING__

#include "../octdev_types.h"
/* -------------------------------------------------------------------------------------
	OCTMEDIA_ID2STRING
   -------------------------------------------------------------------------------------*/
#define mOCTMEDIA_ID2STRING( _f_ulId ) \
	octmedia_id2string( _f_ulId )

#ifndef OCTMEDIA_ID2STRING_DECLARE
extern const char * octmedia_id2string( tOCT_UINT32 f_ulId );
#endif 


#ifdef OCTMEDIA_ID2STRING_DECLARE
#include <stdio.h>
#include "fse/octmedia_fse_id.h"


/* -------------------------------------------------------------------------------------
	octmedia_id2string
   -------------------------------------------------------------------------------------*/
const char * octmedia_id2string( tOCT_UINT32 f_ulId )
{
	static char g_szUnknownoctmedia_id2string[32];
	switch( f_ulId )
	{
		/* OCTMEDIA_FSE */
		case cOCTMEDIA_FSE_MSG_PLAYER_OPEN_CID:
			return "cOCTMEDIA_FSE_MSG_PLAYER_OPEN_CID";
		case cOCTMEDIA_FSE_MSG_PLAYER_MODIFY_CID:
			return "cOCTMEDIA_FSE_MSG_PLAYER_MODIFY_CID";
		case cOCTMEDIA_FSE_MSG_PLAYER_INFO_CID:
			return "cOCTMEDIA_FSE_MSG_PLAYER_INFO_CID";
		case cOCTMEDIA_FSE_MSG_RECORDER_OPEN_CID:
			return "cOCTMEDIA_FSE_MSG_RECORDER_OPEN_CID";
		case cOCTMEDIA_FSE_MSG_RECORDER_MODIFY_CID:
			return "cOCTMEDIA_FSE_MSG_RECORDER_MODIFY_CID";
		case cOCTMEDIA_FSE_MSG_RECORDER_INFO_CID:
			return "cOCTMEDIA_FSE_MSG_RECORDER_INFO_CID";
		case cOCTMEDIA_FSE_MSG_STREAMER_CLOSE_CID:
			return "cOCTMEDIA_FSE_MSG_STREAMER_CLOSE_CID";
		case cOCTMEDIA_FSE_MSG_STREAMER_INFO_CID:
			return "cOCTMEDIA_FSE_MSG_STREAMER_INFO_CID";
		case cOCTMEDIA_FSE_MSG_STREAMER_START_CID:
			return "cOCTMEDIA_FSE_MSG_STREAMER_START_CID";
		case cOCTMEDIA_FSE_MSG_STREAMER_PAUSE_CID:
			return "cOCTMEDIA_FSE_MSG_STREAMER_PAUSE_CID";
		case cOCTMEDIA_FSE_MSG_STREAMER_STOP_CID:
			return "cOCTMEDIA_FSE_MSG_STREAMER_STOP_CID";
		case cOCTMEDIA_FSE_MSG_STREAMER_ADD_REMOTE_CID:
			return "cOCTMEDIA_FSE_MSG_STREAMER_ADD_REMOTE_CID";
		case cOCTMEDIA_FSE_MSG_STREAMER_REMOVE_REMOTE_CID:
			return "cOCTMEDIA_FSE_MSG_STREAMER_REMOVE_REMOTE_CID";
		case cOCTMEDIA_FSE_MSG_STREAMER_MODIFY_REMOTE_CID:
			return "cOCTMEDIA_FSE_MSG_STREAMER_MODIFY_REMOTE_CID";
		case cOCTMEDIA_FSE_MSG_STREAMER_INFO_REMOTE_CID:
			return "cOCTMEDIA_FSE_MSG_STREAMER_INFO_REMOTE_CID";
		case cOCTMEDIA_FSE_MSG_STREAMER_STATS_CID:
			return "cOCTMEDIA_FSE_MSG_STREAMER_STATS_CID";
		case cOCTMEDIA_FSE_MSG_STREAMER_REFRESH_REMOTE_FLOW_CONTROL_CID:
			return "cOCTMEDIA_FSE_MSG_STREAMER_REFRESH_REMOTE_FLOW_CONTROL_CID";
		case cOCTMEDIA_FSE_MSG_PLAYER_ERROR_EID:
			return "cOCTMEDIA_FSE_MSG_PLAYER_ERROR_EID";
		case cOCTMEDIA_FSE_MSG_PLAYER_FILE_COMPLETED_EID:
			return "cOCTMEDIA_FSE_MSG_PLAYER_FILE_COMPLETED_EID";
		case cOCTMEDIA_FSE_MSG_PLAYER_FILE_FLUSH_COMPLETED_EID:
			return "cOCTMEDIA_FSE_MSG_PLAYER_FILE_FLUSH_COMPLETED_EID";

	}
	sprintf( g_szUnknownoctmedia_id2string, "0x%.8X", f_ulId ); 
	return g_szUnknownoctmedia_id2string;
}
#endif 

#endif /* __OCTMEDIA_ID2STRING__ */

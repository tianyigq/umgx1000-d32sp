/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTMEDIA_FSE_RC.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: Contains the return codes for the FSE API.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Octasic_Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef OCTMEDIA_FSE_RC_H__
#define OCTMEDIA_FSE_RC_H__


/*****************************  INCLUDE FILES  *******************************/
#include "../../../include/octdev_types.h"
#include "../octmedia_base.h"

/*****************************  DATA TYPES  *******************************/

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_RC : 	Generic message and commands errors
-------------------------------------------------------------------------------------*/
#define tOCTMEDIA_FSE_RC									tOCT_UINT32


/****************************************************************************
	FSE return codes
 ****************************************************************************/

/*-------------------------------------------------------------------------------------
 	Generic message and commands errors
-------------------------------------------------------------------------------------*/
#define cOCTMEDIA_FSE_RC_OK									 ( 0x0000 )
#define cOCTMEDIA_FSE_RC_HANDLE_INVALID						 ( 0x0001 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_OUT_OF_MEMORY						 ( 0x0002 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_MAX_ACTIVE_STREAMER				 ( 0x0003 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_CMD_TIMEOUT_ERROR					 ( 0x0004 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_PKTAPI_INST_INVALID				 ( 0x0005 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_PKTAPI_CNCT_INVALID				 ( 0x0006 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_REMOTE_TRACK_TYPE_INVALID			 ( 0x0007 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_REMOTE_RATE_INVALID				 ( 0x0008 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_REMOTE_AUTO_RATE_NOT_SUPPORTED		 ( 0x0009 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_REMOTE_VIDEO_SIZE_INVALID			 ( 0x000A + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_BUFFER_NO_DATA						 ( 0x000B + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_BUFFER_FULL						 ( 0x000C + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_BUFFER_RDPTR_MISMATCH_ERROR		 ( 0x000D + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_BUFFER_WRPTR_MISMATCH_ERROR		 ( 0x000E + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_STOP_TIMEOUT_ERROR					 ( 0x000F + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_CLOSE_TIMEOUT_ERROR				 ( 0x0010 + cOCTMEDIA_FSE_RC_BASE )

/*-------------------------------------------------------------------------------------
 	Error codes that are return by opeating system
-------------------------------------------------------------------------------------*/
#define cOCTMEDIA_FSE_RC_OS_ERROR							 ( 0x0051 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_OS_ERROR_TOO_MANY_FILE_OPEN		 ( 0x0052 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_OS_ERROR_CANNOT_OPEN_FILE			 ( 0x0053 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_OS_ERROR_CANNOT_CREATE_FILE		 ( 0x0054 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_OS_ERROR_CANNOT_READ_FILE			 ( 0x0055 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_OS_ERROR_CANNOT_WRITE_FILE			 ( 0x0056 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_STREAM_NOT_SUPPORTED				 ( 0x00ff + cOCTMEDIA_FSE_RC_BASE )

/*-------------------------------------------------------------------------------------
 	Generic media stream player (MSP) object errors
-------------------------------------------------------------------------------------*/
#define cOCTMEDIA_FSE_RC_PLAYER_HANDLE_INVALID				 ( 0x0101 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_PLAYER_MODIFY_CMD_ERROR			 ( 0x0102 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_PLAYER_ALREADY_STARTED				 ( 0x0103 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_PLAYER_ALREADY_STOPPED				 ( 0x0104 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_PLAYER_ALREADY_PAUSED				 ( 0x0105 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_PLAYER_FILE_TYPE_INVALID			 ( 0x0106 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_PLAYER_FILENAME_INVALID			 ( 0x0107 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_PLAYER_PLAYLIST_INVALID			 ( 0x0108 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_PLAYER_FILE_FORMAT_UNSUPPORTED		 ( 0x0109 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_PLAYER_RIFF_SYNTAX_NOT_SUPPORTED	 ( 0x010A + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_PLAYER_AVI_SYNTAX_INCORRECT		 ( 0x010B + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_PLAYER_AVI_SYNTAX_NOT_SUPPORTED	 ( 0x010C + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_PLAYER_AVI_INTERNAL_ERROR			 ( 0x010D + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_PLAYER_WAVE_SYNTAX_NOT_SUPPORTED	 ( 0x010E + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_PLAYER_WAVE_BAD_INPUT_PARAMS		 ( 0x010F + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_PLAYER_RGB_INCOMPLETE_FRAME		 ( 0x0110 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_PLAYER_RGB_INVALID_SIZE			 ( 0x0111 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_PLAYER_YUV_INCOMPLETE_FRAME		 ( 0x0112 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_PLAYER_YUV_INVALID_SIZE			 ( 0x0113 + cOCTMEDIA_FSE_RC_BASE )

/*-------------------------------------------------------------------------------------
 	Generic media stream recorder (MSR) object errors
-------------------------------------------------------------------------------------*/
#define cOCTMEDIA_FSE_RC_RECORDER_HANDLE_INVALID			 ( 0x0201 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_RECORDER_INVALID_CMD				 ( 0x0202 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_RECORDER_ALREADY_STARTED			 ( 0x0203 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_RECORDER_ALREADY_STOPPED			 ( 0x0204 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_RECORDER_FILE_ALREADY_USED			 ( 0x0205 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_RECORDER_FILE_TYPE_INVALID			 ( 0x0206 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_RECORDER_FILENAME_INVALID			 ( 0x0207 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_RECORDER_IS_NOT_STOPPED			 ( 0x0208 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_RECORDER_CANNOT_WRITE_AVI_FILE		 ( 0x0209 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_RECORDER_CANNOT_WRITE_MEDIA_FILE	 ( 0x020A + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_RECORDER_PKT_BAD_SEQUENCE			 ( 0x020B + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_RECORDER_PKT_PAST_TIMESTAMP		 ( 0x020C + cOCTMEDIA_FSE_RC_BASE )

/*-------------------------------------------------------------------------------------
 	Generic media streamer object (MSO) errors
-------------------------------------------------------------------------------------*/
#define cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID			 ( 0x0301 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_STREAMER_INVALID_STREAM_TYPE		 ( 0x0302 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_STREAMER_INVALID_CMD				 ( 0x0303 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_STREAMER_NOT_STOPPED				 ( 0x0304 + cOCTMEDIA_FSE_RC_BASE )

/*-------------------------------------------------------------------------------------
 	Generic remote errors
-------------------------------------------------------------------------------------*/
#define cOCTMEDIA_FSE_RC_REMOTE_ID_INVALID					 ( 0x0401 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_MAX_ACTIVE_REMOTE					 ( 0x0402 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_REMOTE_INVALID_MEDIA_TRACK_TYPE	 ( 0x0403 + cOCTMEDIA_FSE_RC_BASE )
#define cOCTMEDIA_FSE_RC_NO_ACTIVE_REMOTE					 ( 0x0404 + cOCTMEDIA_FSE_RC_BASE )

#endif /* OCTMEDIA_FSE_RC_H__ */


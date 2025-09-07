/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTMEDIA_FSE_EVT.h
Copyright (c) 2015 Octasic Inc. All rights reserved.

Description: Contains the event definition of the FSE API.
             Contains the definition of the Octasic Media Stream Engine (MSE).

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit OCTVOC-02.01.10-B5-PR (2015/09/03)

$Octasic_Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTMEDIA_FSE_EVT_H__
#define __OCTMEDIA_FSE_EVT_H__


/*****************************  INCLUDE FILES  *******************************/

#include "octmedia_fse_api.h"

/************************  COMMON DEFINITIONS  *******************************/

/*****************************  NOTIFICATIONS  **********************************/
/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_PLAYER_ERROR_EVT

 Members:
	Header
 		OCTVC1 Event Header.
	StreamerInfo
 		Streamer information
	ulErrorCode
 		Reported error code
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_EVENT_HEADER		Header;
	tOCTMEDIA_FSE_STREAMER_INFO	StreamerInfo;
	tOCT_UINT32					ulErrorCode;

} tOCTMEDIA_FSE_MSG_PLAYER_ERROR_EVT;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_PLAYER_FILE_COMPLETED_EVT

 Members:
	Header
 		OCTVC1 Event Header.
	StreamerInfo
 		Streamer information
	ulFileType
 		File Type.
	szFileName
 		File name (character string)
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_EVENT_HEADER			Header;
	tOCTMEDIA_FSE_STREAMER_INFO		StreamerInfo;
	tOCTMEDIA_FSE_FILE_TYPE_ENUM	ulFileType;
	tOCT_UINT8						szFileName[cOCTMEDIA_FSE_FILE_NAME_MAX_STRING_LENGTH];

} tOCTMEDIA_FSE_MSG_PLAYER_FILE_COMPLETED_EVT;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_PLAYER_FILE_FLUSH_COMPLETED_EVT

 Members:
	Header
 		OCTVC1 Event Header.
	StreamerInfo
 		Streamer information
	ulFileType
 		File Type.
	szFileName
 		File name (character string)
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_EVENT_HEADER			Header;
	tOCTMEDIA_FSE_STREAMER_INFO		StreamerInfo;
	tOCTMEDIA_FSE_FILE_TYPE_ENUM	ulFileType;
	tOCT_UINT8						szFileName[cOCTMEDIA_FSE_FILE_NAME_MAX_STRING_LENGTH];

} tOCTMEDIA_FSE_MSG_PLAYER_FILE_FLUSH_COMPLETED_EVT;


#endif /* __OCTMEDIA_FSE_EVT_H__ */


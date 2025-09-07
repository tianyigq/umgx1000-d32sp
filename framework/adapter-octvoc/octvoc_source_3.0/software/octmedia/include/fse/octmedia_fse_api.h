/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTMEDIA_FSE_API.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: Contains the definition of the FSE API.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTMEDIA_FSE_API_H__
#define __OCTMEDIA_FSE_API_H__


/*****************************  INCLUDE FILES  *******************************/
#include "../../../common/octosal/include/octosal.h"
#include "../../../include/octdev_types.h"
#include "../../../include/vocallo/octvc1_fifo.h"
#include "../../../include/vocallo/octvc1_handle.h"
#include "../../../include/vocallo/octvc1_ip.h"
#include "../../../include/vocallo/octvc1_mac.h"
#include "../../../include/vocallo/octvc1_udp.h"
#include "../../../include/vocallo/pkt_api/octvc1_pkt_api.h"

#include "octmedia_fse_id.h"
#include "octmedia_fse_rc.h"

/************************  COMMON DEFINITIONS  *******************************/

/*-------------------------------------------------------------------------------------
 	Media File Stream Engine (FSE) API Constants
-------------------------------------------------------------------------------------*/

                
                
#ifndef __OCTMEDIA_FSE_API_INOUT__
                
#ifndef IN
#define IN
#endif
#ifndef OUT
#define OUT
#endif

typedef void			*tVOID_PTR;

#define __OCTMEDIA_FSE_API_INOUT__
#endif /* __OCTMEDIA_FSE_API_INOUT__ */



              
#define cOCTMEDIA_FSE_FILE_IO_BUFFER_SIZE					304128	 	/* Media stream object file buffering size (in bytes) */
#define cOCTMEDIA_FSE_AUDIO_TRACK_BUFFER_SIZE				16000	 	/* Media stream object send audio buffering size (in bytes) */
#define cOCTMEDIA_FSE_VIDEO_TRACK_BUFFER_SIZE				405504	 	/* Media stream object send video buffering size (in bytes) */
#define cOCTMEDIA_FSE_FILE_NAME_MAX_STRING_LENGTH			256		 	/* Maximum string length of a File name. */
#define cOCTMEDIA_FSE_PLAYLIST_MAX_FILE						32		 	/* Maximum number of files in a playlist. */
#define cOCTMEDIA_FSE_AUDIO_MAX_TRACK						1		 	/* Maximum number of audio track in a Media Stream Object (MSO). */
#define cOCTMEDIA_FSE_VIDEO_MAX_TRACK						1		 	/* Maximum number of video track in a Media Stream Object (MSO). */
#define cOCTMEDIA_FSE_AUDIO_MAX_REMOTE						1		 	/* Maximum number of remote audio connection in a Media Stream Object (MSO). */
#define cOCTMEDIA_FSE_VIDEO_MAX_REMOTE						1		 	/* Maximum number of remote video connection in a Media Stream Object (MSO). */
#define cOCTMEDIA_FSE_HANDLE_INVALID						0xFFFFFFFF	 	/* Invalid object handle. */
#define cOCTMEDIA_FSE_REMOTE_ID_INVALID						0xFFFFFFFF	 	/* Invalid session ID. */
#define cOCTMEDIA_FSE_TRACK_ID_INVALID						0xFFFFFFFF	 	/* Invalid media Track ID. */
#define cOCTMEDIA_FSE_RATE_AUTOSET							0xFFFFFFFF	 	/* Set rate value to appropriate value. */
#define cOCTMEDIA_FSE_SIZE_AUTOSET							0xFFFFFFFF	 	/* When possible, set sample size value to appropriate value. */
#define cOCTMEDIA_FSE_NULL									((void *)0)	 	/* Null function pointer definition. */

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_LOG_MASK : 	Bit field of the Media Streamer Object (MSO)'s logging mechanism.
-------------------------------------------------------------------------------------*/
#define tOCTMEDIA_FSE_LOG_MASK									tOCT_UINT32

#define cOCTMEDIA_FSE_LOG_MASK_NONE								0		 	/* No Logs. */
#define cOCTMEDIA_FSE_LOG_MASK_FILE_IO_THREAD					((tOCT_UINT32)(1<<0) )	 	/* Logs the file stream engine (FSE)'s File IO thread informations. */
#define cOCTMEDIA_FSE_LOG_MASK_CAPTURE_THREAD					((tOCT_UINT32)(1<<1) )	 	/* Logs the file stream engine (FSE)'s Capture thread informations. */
#define cOCTMEDIA_FSE_LOG_MASK_STREAMER_THREAD					((tOCT_UINT32)(1<<2) )	 	/* Logs the file stream engine (FSE)'s Streamer thread informations. */
#define cOCTMEDIA_FSE_LOG_MASK_PACKET_IO_THREAD					((tOCT_UINT32)(1<<3) )	 	/* Logs the file stream engine (FSE)'s packet IO thread informations. */
#define cOCTMEDIA_FSE_LOG_MASK_MSO_API_CMD						((tOCT_UINT32)(1<<4) )	 	/* Logs the Media Streamer Object (MSO) processed API commands. */
#define cOCTMEDIA_FSE_LOG_MASK_MSO_ERROR						((tOCT_UINT32)(1<<5) )	 	/* Logs the Media Streamer Object (MSO) encountered errors. */
#define cOCTMEDIA_FSE_LOG_MASK_MSO_PLAYER_TIMING				((tOCT_UINT32)(1<<6) )	 	/* Logs the Media Streamer Player (MSO)'s timing informations. */
#define cOCTMEDIA_FSE_LOG_MASK_MSO_PLAYER_EVENT					((tOCT_UINT32)(1<<7) )	 	/* Logs the Media Streamer Object (MSO)'s events. */
#define cOCTMEDIA_FSE_LOG_MASK_MSO_PACKET_IO_STATE				((tOCT_UINT32)(1<<8) )	 	/* Logs the Media Streamer Object (MSO) packetization status. */
#define cOCTMEDIA_FSE_LOG_MASK_MSO_FILE_IO_STATE				((tOCT_UINT32)(1<<9) )	 	/* Logs the Media Streamer Object (MSO) file access status. */
#define cOCTMEDIA_FSE_LOG_MASK_MSO_CONTAINER_AND_PACKET_PROC	((tOCT_UINT32)(1<<10) )	 	/* Logs the Media Streamer Object (MSO) File container and packet processing */
 																		/* information. */
#define cOCTMEDIA_FSE_LOG_MASK_THREAD_ALL						((tOCT_UINT32)(cOCTMEDIA_FSE_LOG_MASK_FILE_IO_THREAD|cOCTMEDIA_FSE_LOG_MASK_CAPTURE_THREAD|cOCTMEDIA_FSE_LOG_MASK_STREAMER_THREAD|cOCTMEDIA_FSE_LOG_MASK_PACKET_IO_THREAD) )	
#define cOCTMEDIA_FSE_LOG_MASK_MSO_ALL							((tOCT_UINT32)(cOCTMEDIA_FSE_LOG_MASK_MSO_API_CMD|cOCTMEDIA_FSE_LOG_MASK_MSO_ERROR|cOCTMEDIA_FSE_LOG_MASK_MSO_PLAYER_TIMING|cOCTMEDIA_FSE_LOG_MASK_MSO_PLAYER_EVENT|cOCTMEDIA_FSE_LOG_MASK_MSO_PACKET_IO_STATE|cOCTMEDIA_FSE_LOG_MASK_MSO_FILE_IO_STATE|cOCTMEDIA_FSE_LOG_MASK_MSO_CONTAINER_AND_PACKET_PROC) )	
#define cOCTMEDIA_FSE_LOG_MASK_ALL								((tOCT_UINT32)(cOCTMEDIA_FSE_LOG_MASK_MSO_ALL|cOCTMEDIA_FSE_LOG_MASK_THREAD_ALL) )	

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_EVENT_MASK : 	Bit field of the Media Streamer Object (MSO)'s notification mechanism .
-------------------------------------------------------------------------------------*/
#define tOCTMEDIA_FSE_EVENT_MASK							tOCT_UINT32

#define cOCTMEDIA_FSE_EVENT_MASK_NONE						0		 	/* No notification is activated. */
#define cOCTMEDIA_FSE_EVENT_MASK_ERROR						((tOCT_UINT32)(1<<0) )	 	/* The media streamer object will notify user when error occurs. . */
#define cOCTMEDIA_FSE_EVENT_MASK_FILE_COMPLETED				((tOCT_UINT32)(1<<1) )	 	/* The media streamer object will notify user when a file is completed. */
#define cOCTMEDIA_FSE_EVENT_MASK_FILE_FLUSH_COMPLETED		((tOCT_UINT32)(1<<2) )	 	/* The media streamer object will notify user when a file flush is completed. */
#define cOCTMEDIA_FSE_EVENT_MASK_ALL						((tOCT_UINT32)(cOCTMEDIA_FSE_EVENT_MASK_ERROR|cOCTMEDIA_FSE_EVENT_MASK_FILE_COMPLETED|cOCTMEDIA_FSE_EVENT_MASK_FILE_FLUSH_COMPLETED) )	 	/* Active all available notifications */

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_TRACK_TYPE_ENUM : 	Media Track type.
-------------------------------------------------------------------------------------*/
#define tOCTMEDIA_FSE_TRACK_TYPE_ENUM						tOCT_UINT32

#define cOCTMEDIA_FSE_TRACK_TYPE_ENUM_INVALID				0		 	/* Invalid media track type. */
#define cOCTMEDIA_FSE_TRACK_TYPE_ENUM_AUDIO					1		 	/* Audio media track type. */
#define cOCTMEDIA_FSE_TRACK_TYPE_ENUM_VIDEO					2		 	/* Video media track type. */

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_STREAMER_TYPE_ENUM : 	Media Streamer Object (MSO) type.
-------------------------------------------------------------------------------------*/
#define tOCTMEDIA_FSE_STREAMER_TYPE_ENUM					tOCT_UINT32

#define cOCTMEDIA_FSE_STREAMER_TYPE_ENUM_INVALID			0		 	/* Invalid Media Streamer Object (MSO) type. */
#define cOCTMEDIA_FSE_STREAMER_TYPE_ENUM_PLAYER				1		 	/* Media Stream Player (MSP) object type. */
#define cOCTMEDIA_FSE_STREAMER_TYPE_ENUM_RECORDER			2		 	/* Media Stream Recorder (MSR) object type. */

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_FILE_TYPE_ENUM : 	Media Streamer Object (MSO) type.
-------------------------------------------------------------------------------------*/
#define tOCTMEDIA_FSE_FILE_TYPE_ENUM						tOCT_UINT32

#define cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID				0		 	/* Invalid file type. */
#define cOCTMEDIA_FSE_FILE_TYPE_ENUM_AVI					1		 	/* Audio Video Interleave (AVI) file type. */
#define cOCTMEDIA_FSE_FILE_TYPE_ENUM_WAVE					2		 	/* Waveform Audio file format (WAVE) file type. */
#define cOCTMEDIA_FSE_FILE_TYPE_ENUM_PCAP					3		 	/* Packet CAPture (PCAP) file type. */
#define cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_ALAW				4		 	/* 64 kbits pcm alaw files */
#define cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_ULAW				5		 	/* 64 kbits pcm ulaw files */
#define cOCTMEDIA_FSE_FILE_TYPE_ENUM_RGB					6		 	/* RGB video image, in the format of 16x16 R, followed by 16x16 G and 16x16 B. */
#define cOCTMEDIA_FSE_FILE_TYPE_ENUM_YUV					7		 	/* YUV video format. */
#define cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_H264				8		 	/* Raw H264 video format. */
#define cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_H263				9		 	/* Raw H263 video format. */
#define cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_MPEG4				10		 	/* Raw H263 video format. */
#define cOCTMEDIA_FSE_FILE_TYPE_ENUM_LAST					11		 	/* Last valid file type */

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_HANDLE : 	Media Stream Engine (MSE) handle.
-------------------------------------------------------------------------------------*/
#define tOCTMEDIA_FSE_HANDLE								tOCTOSAL_UINT_PTR


/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_STREAMER_HANDLE : 	Media Streamer Object (MSO) handle.
-------------------------------------------------------------------------------------*/
#define tOCTMEDIA_FSE_STREAMER_HANDLE						tOCTOSAL_UINT_PTR


/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_REMOTE_ID : 	Remote Identification number (ID).
-------------------------------------------------------------------------------------*/
#define tOCTMEDIA_FSE_REMOTE_ID								tOCT_UINT32


/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_TRACK_ID : 	Track Identification number (ID).
-------------------------------------------------------------------------------------*/
#define tOCTMEDIA_FSE_TRACK_ID								tOCT_UINT32


                
                
#ifndef __OCTMEDIA_FSE_API_FCT_PTR__

/*-------------------------------------------------------------------------------------
    Callback function prototypes
-------------------------------------------------------------------------------------*/

#ifdef __cplusplus
#undef cOCTMEDIA_FSE_NULL
#define cOCTMEDIA_FSE_NULL    0
#endif

/* Event handler */
typedef void ( * tPFN_OCTMEDIA_FSE_EVENT )( tOCTMEDIA_FSE_HANDLE         f_hMediaFseInst,
                                            tVOID_PTR                    f_pEngineUserContext,
                                            tOCTMEDIA_EVENT_HEADER *     f_pEvtStruct );
                                        
                                        
typedef int *   (* tPFN_OCTMEDIA_FSE_FOPEN )       ( const char * f_szFilename, const char * f_szMode );
typedef int     (* tPFN_OCTMEDIA_FSE_FCLOSE )      ( int * f_pHandle );
typedef int     (* tPFN_OCTMEDIA_FSE_FREAD_FWRITE )( void * f_pbyData, int f_ulSize, int f_ulNbItems,  int * f_phStream);
typedef int     (* tPFN_OCTMEDIA_FSE_STAT )        ( const char * f_szPath,  struct stat *buf );

#define __OCTMEDIA_FSE_API_FCT_PTR__
#endif /* __OCTMEDIA_FSE_API_FCT_PTR__ */



              
/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_IO_HANDLER

 Members:
	pfnOpen
		Default:	cOCTMEDIA_FSE_NULL
 		File Type.
	pfnClose
		Default:	cOCTMEDIA_FSE_NULL
 		File Type.
	pfnRead
		Default:	cOCTMEDIA_FSE_NULL
 		File Type.
	pfnWrite
		Default:	cOCTMEDIA_FSE_NULL
 		File Type.
	pfnStat
		Default:	cOCTMEDIA_FSE_NULL
 		File Type.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tPFN_OCTMEDIA_FSE_FOPEN			pfnOpen;
	tPFN_OCTMEDIA_FSE_FCLOSE		pfnClose;
	tPFN_OCTMEDIA_FSE_FREAD_FWRITE	pfnRead;
	tPFN_OCTMEDIA_FSE_FREAD_FWRITE	pfnWrite;
	tPFN_OCTMEDIA_FSE_STAT			pfnStat;

} tOCTMEDIA_FSE_IO_HANDLER;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_FILE

 Members:
	ulFileType
		Default:	cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID
 		File Type.
	szFileName
 		File name (character string)
	ulUserEventId
		Default:	0
 		When an file associated evenement occurs, this value will be return in the user
 		event id of the tOCTMEDIA_EVENT_HEADER structure
	IoHandlers
 		Data access handlers.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_FILE_TYPE_ENUM	ulFileType;
	tOCT_UINT8						szFileName[cOCTMEDIA_FSE_FILE_NAME_MAX_STRING_LENGTH];
	tOCT_UINT32						ulUserEventId;
	tOCTMEDIA_FSE_IO_HANDLER		IoHandlers;

} tOCTMEDIA_FSE_FILE;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_PLAYLIST

 Members:
	ulNumFiles
		Default:	0
 		Number of valid files in the current playlist.
	ulRate2x
		Default:	cOCTMEDIA_FSE_RATE_AUTOSET
 		Specify the expected rate samples or frames per seconds. This value is
 		expressed in 0.5Hz units
 		This is used for raw file type, and does not override file header information
	ulWidth
		Default:	cOCTMEDIA_FSE_SIZE_AUTOSET
 		Specify the width of video stream or images.
 		This is used for raw file type, and does not override file header information
	ulHeight
		Default:	cOCTMEDIA_FSE_SIZE_AUTOSET
 		Specify the height of video stream or images.
 		This is used for raw file type, and does not override file header information
	aMediaFiles
 		Media File array.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32			ulNumFiles;
	tOCT_UINT32			ulRate2x;
	tOCT_UINT32			ulWidth;
	tOCT_UINT32			ulHeight;
	tOCTMEDIA_FSE_FILE	aMediaFiles[cOCTMEDIA_FSE_PLAYLIST_MAX_FILE];

} tOCTMEDIA_FSE_PLAYLIST;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_RECORDFILE

 Members:
	ulWidth
		Default:	cOCTMEDIA_FSE_SIZE_AUTOSET
 		Specify the width of video stream or images.
 		This is used for raw file type, and does not override file header information
	ulHeight
		Default:	cOCTMEDIA_FSE_SIZE_AUTOSET
 		Specify the height of video stream or images.
 		This is used for raw file type, and does not override file header information
	MediaFile
 		Media File.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32			ulWidth;
	tOCT_UINT32			ulHeight;
	tOCTMEDIA_FSE_FILE	MediaFile;

} tOCTMEDIA_FSE_RECORDFILE;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_REMOTE

 Members:
	ulMediaTrackType
		Default:	cOCTMEDIA_FSE_TRACK_TYPE_ENUM_INVALID
 		Media track type.
	ulMediaTrackId
		Default:	0
 		Media track Identification number (ID).
	hTerm
 		Handle of the destination object where we are playing/recording.
	ulDestFifoId
		Default:	cOCTVC1_FIFO_ID_INVALID
 		Destination FIFO identification number (ID).
	hPktApiCnct
 		Packet API Connection handle.
	ulRate2x
		Default:	cOCTMEDIA_FSE_RATE_AUTOSET
 		Specify the expected rate samples or frames per seconds. This value is
 		expressed in 0.5Hz units
	ulWidth
 		For video Track, the expected image width
	ulHeight
 		For video Track, the expected image Height
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_TRACK_TYPE_ENUM	ulMediaTrackType;
	tOCTMEDIA_FSE_TRACK_ID			ulMediaTrackId;
	tOCTVC1_HANDLE					hTerm;
	tOCT_UINT32						ulDestFifoId;
	tOCTMEDIA_FSE_HANDLE			hPktApiCnct;
	tOCT_UINT32						ulRate2x;
	tOCT_UINT32						ulWidth;
	tOCT_UINT32						ulHeight;

} tOCTMEDIA_FSE_REMOTE;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_PLAYER

 Members:
	ulLoopFlag
		Default:	cOCT_FALSE
 		cOCT_TRUE: Play in loop the playlist.
 		cOCT_FALSE: Play only one time the playlist and stop at the end of it.
	ulAsyncModeFlag
		Default:	cOCT_FALSE
 		cOCT_TRUE: Activate the asynchronous mode for a player ( Advanced Users )
 		cOCT_TRUE: Use the default player mode
	ulVideoRxFifoSizeInOwords
		Default:	3000
 		This parameter is taken into account only if the ulAsyncModeFlag is Set.
 		Determine the expected remote input fifo size. This value is used to perform
 		flow control within the MSP object.
	Playlist
 		List of media files to play in the Media Stream Player (MSP) object.
	ulLogMask
		Default:	cOCTMEDIA_FSE_LOG_MASK_NONE
 		Bit field of the Media Streamer Object (MSO)'s logging mechanism.
	ulEventMask
		Default:	cOCTMEDIA_FSE_EVENT_MASK_NONE
 		Bit field of the Media Streamer Object (MSO)'s notification mechanism.
	pMsoUserContext
		Default:	0
 		User defined identifier specific to this MSO.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_BOOL32					ulLoopFlag;
	tOCT_BOOL32					ulAsyncModeFlag;
	tOCT_UINT32					ulVideoRxFifoSizeInOwords;
	tOCTMEDIA_FSE_PLAYLIST		Playlist;
	tOCTMEDIA_FSE_LOG_MASK		ulLogMask;
	tOCTMEDIA_FSE_EVENT_MASK	ulEventMask;
	tVOID_PTR					pMsoUserContext;

} tOCTMEDIA_FSE_PLAYER;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_RECORDER

 Members:
	RecordFile
 		Media file to record from the Media Stream Recorder (MSR) object.
	ulLogMask
		Default:	cOCTMEDIA_FSE_LOG_MASK_NONE
 		Bit field of the Media Streamer Object (MSO)'s logging mechanism.
	ulEventMask
		Default:	cOCTMEDIA_FSE_EVENT_MASK_NONE
 		Bit field of the Media Streamer Object (MSO)'s notification mechanism.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_RECORDFILE	RecordFile;
	tOCTMEDIA_FSE_LOG_MASK		ulLogMask;
	tOCTMEDIA_FSE_EVENT_MASK	ulEventMask;

} tOCTMEDIA_FSE_RECORDER;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_STREAMER_INFO
 		Octmedia Streamer info

 Members:
	hObject
 		Media Streamer Object (MSO) handle.
	pMsoUserContext
 		User defined identifier.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_STREAMER_HANDLE	hObject;
	tVOID_PTR						pMsoUserContext;

} tOCTMEDIA_FSE_STREAMER_INFO;

/*****************************  METHODS  *************************************/
/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_PLAYER_OPEN_CMD
 		Open a Media Stream Player (MSP) object.

 Members:
	hMediaFse
		Default:	cOCTMEDIA_FSE_HANDLE_INVALID
 		Handle of the media File Stream Engine (FSE) module object on which to open a
 		Media Stream Player (MSP) object.
	PlayerConfig
 		Media Stream Player (MSP) object configuration.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_HANDLE	hMediaFse;
	tOCTMEDIA_FSE_PLAYER	PlayerConfig;

} tOCTMEDIA_FSE_MSG_PLAYER_OPEN_CMD;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_PLAYER_OPEN_RSP

 Members:
	hStreamerObject
 		Handle of the opened Media Stream Player (MSP) object.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_STREAMER_HANDLE	hStreamerObject;

} tOCTMEDIA_FSE_MSG_PLAYER_OPEN_RSP;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_PLAYER_MODIFY_CMD
 		Modify the configuration settings of a Media Stream Player (MSP) object.

 Members:
	hStreamerObject
 		Handle of the Media Stream Player (MSP) object.
	PlayerConfig
 		Media Stream Player (MSP) object configuration.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_STREAMER_HANDLE	hStreamerObject;
	tOCTMEDIA_FSE_PLAYER			PlayerConfig;

} tOCTMEDIA_FSE_MSG_PLAYER_MODIFY_CMD;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_PLAYER_MODIFY_RSP

 Members:
	ulReserved
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	ulReserved;

} tOCTMEDIA_FSE_MSG_PLAYER_MODIFY_RSP;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_PLAYER_INFO_CMD
 		Retrieve the configuration settings of a Media Stream Player (MSP) object.

 Members:
	hStreamerObject
		Default:	cOCTMEDIA_FSE_HANDLE_INVALID
 		Handle of the Media Streamer Object (MSO).
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_STREAMER_HANDLE	hStreamerObject;

} tOCTMEDIA_FSE_MSG_PLAYER_INFO_CMD;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_PLAYER_INFO_RSP

 Members:
	PlayerConfig
 		Media Stream Player (MSP) object configuration.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_PLAYER	PlayerConfig;

} tOCTMEDIA_FSE_MSG_PLAYER_INFO_RSP;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_RECORDER_OPEN_CMD
 		Open a Media Stream Recorder (MSR) object.

 Members:
	hMediaFse
		Default:	cOCTMEDIA_FSE_HANDLE_INVALID
 		Handle of the media File Stream Engine (FSE) module object on which to open a
 		Media Stream Recorder (MSR) object.
	RecorderConfig
 		Media Stream Recorder (MSR) object configuration.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_HANDLE	hMediaFse;
	tOCTMEDIA_FSE_RECORDER	RecorderConfig;

} tOCTMEDIA_FSE_MSG_RECORDER_OPEN_CMD;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_RECORDER_OPEN_RSP

 Members:
	hStreamerObject
 		Handle of the opened Media Stream Recorder (MSR) object.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_STREAMER_HANDLE	hStreamerObject;

} tOCTMEDIA_FSE_MSG_RECORDER_OPEN_RSP;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_RECORDER_MODIFY_CMD
 		Modify the configuration settings of a Media Stream Recorder (MSR) object.

 Members:
	hStreamerObject
 		Handle of the Media Stream Recorder (MSR) object.
	RecorderConfig
 		Media Stream Recorder (MSR) object configuration.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_STREAMER_HANDLE	hStreamerObject;
	tOCTMEDIA_FSE_RECORDER			RecorderConfig;

} tOCTMEDIA_FSE_MSG_RECORDER_MODIFY_CMD;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_RECORDER_MODIFY_RSP

 Members:
	ulReserved
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	ulReserved;

} tOCTMEDIA_FSE_MSG_RECORDER_MODIFY_RSP;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_RECORDER_INFO_CMD
 		Retrieve the configuration settings of a Media Stream Recorder (MSR) object.

 Members:
	hStreamerObject
		Default:	cOCTMEDIA_FSE_HANDLE_INVALID
 		Handle of the Media Streamer Object (MSO).
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_STREAMER_HANDLE	hStreamerObject;

} tOCTMEDIA_FSE_MSG_RECORDER_INFO_CMD;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_RECORDER_INFO_RSP

 Members:
	RecorderConfig
 		Media Stream Recorder (MSR) object configuration.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_RECORDER	RecorderConfig;

} tOCTMEDIA_FSE_MSG_RECORDER_INFO_RSP;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_STREAMER_CLOSE_CMD
 		Close a Media Streamer Object (MSO).

 Members:
	hStreamerObject
		Default:	cOCTMEDIA_FSE_HANDLE_INVALID
 		Handle of the Media Streamer Object (MSO).
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_STREAMER_HANDLE	hStreamerObject;

} tOCTMEDIA_FSE_MSG_STREAMER_CLOSE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_STREAMER_CLOSE_RSP

 Members:
	ulReserved
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	ulReserved;

} tOCTMEDIA_FSE_MSG_STREAMER_CLOSE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_STREAMER_INFO_CMD
 		Retrieve the configuration settings of a Media Streamer Object (MSO).

 Members:
	hStreamerObject
		Default:	cOCTMEDIA_FSE_HANDLE_INVALID
 		Handle of the Media Streamer Object (MSO).
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_STREAMER_HANDLE	hStreamerObject;

} tOCTMEDIA_FSE_MSG_STREAMER_INFO_CMD;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_STREAMER_INFO_RSP

 Members:
	ulStreamType
 		Media Stream type.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_STREAMER_TYPE_ENUM	ulStreamType;

} tOCTMEDIA_FSE_MSG_STREAMER_INFO_RSP;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_STREAMER_START_CMD
 		Start command over a Media Streamer Object (MSO).

 Members:
	hStreamerObject
		Default:	cOCTMEDIA_FSE_HANDLE_INVALID
 		Handle of the Media Streamer Object (MSO).
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_STREAMER_HANDLE	hStreamerObject;

} tOCTMEDIA_FSE_MSG_STREAMER_START_CMD;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_STREAMER_START_RSP

 Members:
	ulReserved
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	ulReserved;

} tOCTMEDIA_FSE_MSG_STREAMER_START_RSP;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_STREAMER_PAUSE_CMD
 		Pause command over a Media Stream Object (MSO).

 Members:
	hStreamerObject
		Default:	cOCTMEDIA_FSE_HANDLE_INVALID
 		Handle of the Media Streamer Object (MSO).
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_STREAMER_HANDLE	hStreamerObject;

} tOCTMEDIA_FSE_MSG_STREAMER_PAUSE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_STREAMER_PAUSE_RSP

 Members:
	ulReserved
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	ulReserved;

} tOCTMEDIA_FSE_MSG_STREAMER_PAUSE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_STREAMER_STOP_CMD
 		Stop command over a Media Stream Object (MSO).

 Members:
	hStreamerObject
		Default:	cOCTMEDIA_FSE_HANDLE_INVALID
 		Handle of the Media Streamer Object (MSO).
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_STREAMER_HANDLE	hStreamerObject;

} tOCTMEDIA_FSE_MSG_STREAMER_STOP_CMD;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_STREAMER_STOP_RSP

 Members:
	ulReserved
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	ulReserved;

} tOCTMEDIA_FSE_MSG_STREAMER_STOP_RSP;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_STREAMER_ADD_REMOTE_CMD
 		Add a Remote child object to a Media Stream Object (MSO).

 Members:
	hStreamerObject
		Default:	cOCTMEDIA_FSE_HANDLE_INVALID
 		Handle of the Media Streamer Object (MSO).
	Remote
 		Structure describing the Remote object.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_STREAMER_HANDLE	hStreamerObject;
	tOCTMEDIA_FSE_REMOTE			Remote;

} tOCTMEDIA_FSE_MSG_STREAMER_ADD_REMOTE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_STREAMER_ADD_REMOTE_RSP

 Members:
	ulRemoteId
 		Remote unique identifier number (ID).
	hStreamingDest
 		Logical handle to which the recorder will capture data.
	ulDestObjPort
	ulDestObjFifoId
		Default:	cOCTVC1_FIFO_ID_INVALID
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_REMOTE_ID	ulRemoteId;
	tOCTVC1_HANDLE			hStreamingDest;
	tOCT_UINT32				ulDestObjPort;
	tOCT_UINT32				ulDestObjFifoId;

} tOCTMEDIA_FSE_MSG_STREAMER_ADD_REMOTE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_STREAMER_REMOVE_REMOTE_CMD
 		Remove a Remote child object from a Media Stream Object (MSO).

 Members:
	hStreamerObject
		Default:	cOCTMEDIA_FSE_HANDLE_INVALID
 		Handle of the Media Streamer Object (MSO).
	ulRemoteId
		Default:	cOCTMEDIA_FSE_REMOTE_ID_INVALID
 		Session unique identifier number (ID).
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_STREAMER_HANDLE	hStreamerObject;
	tOCTMEDIA_FSE_REMOTE_ID			ulRemoteId;

} tOCTMEDIA_FSE_MSG_STREAMER_REMOVE_REMOTE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_STREAMER_REMOVE_REMOTE_RSP

 Members:
	ulReserved
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	ulReserved;

} tOCTMEDIA_FSE_MSG_STREAMER_REMOVE_REMOTE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_STREAMER_MODIFY_REMOTE_CMD
 		Modify the configuration settings of a Remote child object.

 Members:
	hStreamerObject
		Default:	cOCTMEDIA_FSE_HANDLE_INVALID
 		Handle of the Media Streamer Object (MSO).
	ulRemoteId
		Default:	cOCTMEDIA_FSE_REMOTE_ID_INVALID
 		Remote unique identifier number (ID).
	Remote
 		Structure describing the Remote object.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_STREAMER_HANDLE	hStreamerObject;
	tOCTMEDIA_FSE_REMOTE_ID			ulRemoteId;
	tOCTMEDIA_FSE_REMOTE			Remote;

} tOCTMEDIA_FSE_MSG_STREAMER_MODIFY_REMOTE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_STREAMER_MODIFY_REMOTE_RSP

 Members:
	ulReserved
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	ulReserved;

} tOCTMEDIA_FSE_MSG_STREAMER_MODIFY_REMOTE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_STREAMER_INFO_REMOTE_CMD
 		Retrieve the configuration settings of a Remote child object.

 Members:
	hStreamerObject
		Default:	cOCTMEDIA_FSE_HANDLE_INVALID
 		Handle of the Media Streamer Object (MSO).
	ulRemoteId
		Default:	cOCTMEDIA_FSE_REMOTE_ID_INVALID
 		Remote unique identifier number (ID).
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_STREAMER_HANDLE	hStreamerObject;
	tOCTMEDIA_FSE_REMOTE_ID			ulRemoteId;

} tOCTMEDIA_FSE_MSG_STREAMER_INFO_REMOTE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_STREAMER_INFO_REMOTE_RSP

 Members:
	Remote
 		Structure describing the Remote object.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_REMOTE	Remote;

} tOCTMEDIA_FSE_MSG_STREAMER_INFO_REMOTE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_STREAMER_STATS_CMD
 		Retrieve the statistics over of a Media Streamer Object (MSO).

 Members:
	hStreamerObject
		Default:	cOCTMEDIA_FSE_HANDLE_INVALID
 		Handle of the Media Streamer Object (MSO).
	ulResetStatsFlag
		Default:	cOCT_FALSE
 		cOCT_TRUE: Resets the statistics counters to zero after the current values are
 		returned.
 		cOCT_FALSE: Returns the current values but does not reset the statistics
 		counters.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_STREAMER_HANDLE	hStreamerObject;
	tOCT_BOOL32						ulResetStatsFlag;

} tOCTMEDIA_FSE_MSG_STREAMER_STATS_CMD;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_STREAMER_STATS_RSP

 Members:
	ulAudioTxPktCnt
 		Number of audio packets sent by the Media Streamer Object (MSO).
	ulAudioTxPktDropCnt
 		Number of audio packets drop by the Media Streamer Object (MSO) for transport
 		errors .
	ulAudioRxPktCnt
 		Number of audio packets received by the Media Streamer Object (MSO).
	ulAudioRxFifoFullPktDropCnt
 		Number of audio packets droped by the Media Streamer Object (MSO) because the
 		receiving FIFO was full.
	ulInvalidAudioRxPktSeqNumCnt
 		Number of audio packets with invalid sequence number received by the Media
 		Streamer Object (MSO).
	ulVideoTxPktCnt
 		Number of video packets sent by the Media Streamer Object (MSO).
	ulVideoTxPktDropCnt
 		Number of video packets drop by the Media Streamer Object (MSO) for transport
 		errors .
	ulVideoTxFrmCnt
 		Number of video frames sent by the Media Streamer Object (MSO).
	ulVideoRxPktCnt
 		Number of video packets received by the Media Streamer Object (MSO).
	ulVideoRxFrmCnt
 		Number of video frames received by the Media Streamer Object (MSO).
	ulVideoRxFifoFullPktDropCnt
 		Number of video packets droped by the Media Streamer Object (MSO) because the
 		receiving FIFO was full.
	ulInvalidVideoRxPktSeqNumCnt
 		Number of video packets with invalid sequence number received by the Media
 		Streamer Object (MSO).
	ulUnusedRxPktDropCnt
 		Number of unused received packets droped by the Media Streamer Object (MSO),
 		i.e. these packets are using an unwanted packet type.
	ulMaxAudioJitterMs
 		Maximum jitter introduced in the video data stream by Media Streamer.
	ulMaxVideoJitterMs
 		Maximum jitter introduced in the video data stream by Media Streamer.
	ulTxLoopedInPlaylistCnt
 		Number of time a Media Streamer Object (MSO) looped in a playlist.
	ulTxPlayedFileCnt
 		Number of file a Media Streamer Object (MSO) played from a playlist.
	ulEventDropCnt
 		Number of events that was dropped.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	ulAudioTxPktCnt;
	tOCT_UINT32	ulAudioTxPktDropCnt;
	tOCT_UINT32	ulAudioRxPktCnt;
	tOCT_UINT32	ulAudioRxFifoFullPktDropCnt;
	tOCT_UINT32	ulInvalidAudioRxPktSeqNumCnt;
	tOCT_UINT32	ulVideoTxPktCnt;
	tOCT_UINT32	ulVideoTxPktDropCnt;
	tOCT_UINT32	ulVideoTxFrmCnt;
	tOCT_UINT32	ulVideoRxPktCnt;
	tOCT_UINT32	ulVideoRxFrmCnt;
	tOCT_UINT32	ulVideoRxFifoFullPktDropCnt;
	tOCT_UINT32	ulInvalidVideoRxPktSeqNumCnt;
	tOCT_UINT32	ulUnusedRxPktDropCnt;
	tOCT_UINT32	ulMaxAudioJitterMs;
	tOCT_UINT32	ulMaxVideoJitterMs;
	tOCT_UINT32	ulTxLoopedInPlaylistCnt;
	tOCT_UINT32	ulTxPlayedFileCnt;
	tOCT_UINT32	ulEventDropCnt;

} tOCTMEDIA_FSE_MSG_STREAMER_STATS_RSP;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_STREAMER_REFRESH_REMOTE_FLOW_CONTROL_CMD
 		Refresh the flow control information of the associated remote.

 Members:
	hStreamerObject
		Default:	cOCTMEDIA_FSE_HANDLE_INVALID
 		Handle of the Media Streamer Object (MSO).
	ulRemoteId
 		Remote unique identifier number (ID).
	ulDecodedRtpTimestamp
 		The last rtp timestamp decoded (Player only) .
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTMEDIA_FSE_STREAMER_HANDLE	hStreamerObject;
	tOCTMEDIA_FSE_REMOTE_ID			ulRemoteId;
	tOCT_UINT32						ulDecodedRtpTimestamp;

} tOCTMEDIA_FSE_MSG_STREAMER_REFRESH_REMOTE_FLOW_CONTROL_CMD;

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_MSG_STREAMER_REFRESH_REMOTE_FLOW_CONTROL_RSP

 Members:
	ulReserved
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	ulReserved;

} tOCTMEDIA_FSE_MSG_STREAMER_REFRESH_REMOTE_FLOW_CONTROL_RSP;


/***************  INCLUDE FILES WITH DEPENDENCIES ON THIS FILE  **************/
#include "octmedia_fse_evt.h"

#endif /* __OCTMEDIA_FSE_API_H__ */


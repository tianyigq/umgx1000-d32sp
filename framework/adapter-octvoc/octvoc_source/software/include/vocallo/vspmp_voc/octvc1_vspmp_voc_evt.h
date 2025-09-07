/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTVC1_VSPMP_VOC_EVT.h
Copyright (c) 2015 Octasic Inc. All rights reserved.

Description: Contains the event definition of the VSPMP_VOC API.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit OCTVOC-02.01.10-B5-PR (2015/09/03)

$Octasic_Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTVC1_VSPMP_VOC_EVT_H__
#define __OCTVC1_VSPMP_VOC_EVT_H__


/*****************************  INCLUDE FILES  *******************************/

#include "octvc1_vspmp_voc_api.h"

/************************  COMMON DEFINITIONS  *******************************/

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_EVT_TONE_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_EVT_TONE_ENUM						tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_EVT_TONE_ENUM_PRESENT				1		
#define cOCTVC1_VSPMP_VOC_EVT_TONE_ENUM_STOP				3		
#define cOCTVC1_VSPMP_VOC_EVT_TONE_ENUM_PHASE_REVERSAL		2		

#define cOCTVC1_VSPMP_VOC_EVT_TERM_MAX_TONE_ENTRY			4		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_PLAYOUT_STOP_ENUM : 	Reason of the playout stop
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_PLAYOUT_STOP_ENUM							tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_PLAYOUT_STOP_ENUM_NO_MORE_ENTRY			0		
#define cOCTVC1_VSPMP_VOC_PLAYOUT_STOP_ENUM_INVALID_STATE			1		
#define cOCTVC1_VSPMP_VOC_PLAYOUT_STOP_ENUM_CALLER_ID				2		
#define cOCTVC1_VSPMP_VOC_PLAYOUT_STOP_ENUM_PLAYOUT_FORCED_START	3		
#define cOCTVC1_VSPMP_VOC_PLAYOUT_STOP_ENUM_TONE_BARGE_IN			4		
#define cOCTVC1_VSPMP_VOC_PLAYOUT_STOP_ENUM_API_COMMAND				5		

#define cOCTVC1_VSPMP_VOC_MAX_TEXT_BYTE_SIZE				16		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_TERM_TONE_ENTRY

 Members:
	ulToneType
 		Event Type (Start or Stop)
	ulEventType
 		Event Type (Start or Stop)
	ulToneDurationMs
 		Duration of the tone in ms.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_TONE_ID_ENUM			ulToneType;
	tOCTVC1_VSPMP_VOC_EVT_TONE_ENUM	ulEventType;
	tOCT_UINT32						ulToneDurationMs;

} tOCTVC1_VSPMP_VOC_TERM_TONE_ENTRY;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_FEATURE_ENUM : 	List of features that are unsupported by a voice termination
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_FEATURE_ENUM						tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_FEATURE_ENUM_EVRC_B_TTY_MODULE	0		

/*****************************  NOTIFICATIONS  **********************************/
/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_MC_DECODER_CHANGE_EVT

 Members:
	Header
 		OCTVC1 Event Header
	hTerm
 		Termination Handle.
	ulDecdrPreviousVocoderType
 		Previous Vocoder Type.
	ulDecdrNewVocoderType
 		New Vocoder Type.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER					Header;
	tOCTVC1_HANDLE							hTerm;
	tOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM	ulDecdrPreviousVocoderType;
	tOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM	ulDecdrNewVocoderType;

} tOCTVC1_VSPMP_VOC_MSG_TERM_MC_DECODER_CHANGE_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_MC_DECODER_BAD_EVT

 Members:
	Header
 		OCTVC1 Event Header
	hTerm
 		Termination Handle.
	ulRxPktEncodingType
 		Bad Encoding Type.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER		Header;
	tOCTVC1_HANDLE				hTerm;
	tOCTVOCNET_PKT_D_TYPE_ENUM	ulRxPktEncodingType;

} tOCTVC1_VSPMP_VOC_MSG_TERM_MC_DECODER_BAD_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_MC_DECODER_RTP_PAYLOAD_TYPE_EVT

 Members:
	Header
 		OCTVC1 Event Header
	hTerm
 		Termination Handle.
	ulRxPktEncodingType
 		Encoding Type.
	ulRxRtpPayloadType
 		Rtp Payload Type.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER		Header;
	tOCTVC1_HANDLE				hTerm;
	tOCTVOCNET_PKT_D_TYPE_ENUM	ulRxPktEncodingType;
	tOCT_UINT32					ulRxRtpPayloadType;

} tOCTVC1_VSPMP_VOC_MSG_TERM_MC_DECODER_RTP_PAYLOAD_TYPE_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_MC_DECODER_RATE_CHANGE_EVT

 Members:
	Header
 		OCTVC1 Event Header
	hTerm
 		Termination Handle.
	ulDecdrVocoderType
 		Vocoder Type.
	ulRxDecdrPreviousRate
 		Previous Vocoder Rate.
	ulRxDecdrNewRate
 		New Vocoder Rate.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER					Header;
	tOCTVC1_HANDLE							hTerm;
	tOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM	ulDecdrVocoderType;
	tOCT_UINT32								ulRxDecdrPreviousRate;
	tOCT_UINT32								ulRxDecdrNewRate;

} tOCTVC1_VSPMP_VOC_MSG_TERM_MC_DECODER_RATE_CHANGE_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_FAX_STATE_CHANGE_EVT

 Members:
	Header
 		OCTVC1 Event Header
	hTerm
 		Termination Handle.
	ulPreviousFaxState
 		Previous Fax Connection State.
	ulNewFaxState
 		New Fax Connection State.
	ulCurrentPagesCnt
 		The number of pages processed by the termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER				Header;
	tOCTVC1_HANDLE						hTerm;
	tOCTVC1_VSPMP_VOC_FAX_STATE_ENUM	ulPreviousFaxState;
	tOCTVC1_VSPMP_VOC_FAX_STATE_ENUM	ulNewFaxState;
	tOCT_UINT32							ulCurrentPagesCnt;

} tOCTVC1_VSPMP_VOC_MSG_TERM_FAX_STATE_CHANGE_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_STATE_CHANGE_EVT

 Members:
	Header
 		OCTVC1 Event Header
	hTerm
 		Termination Handle.
	ulPreviousOperState
 		Previous channel operational state.
	ulNewOperState
 		New channel operational state.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER				Header;
	tOCTVC1_HANDLE						hTerm;
	tOCTVC1_VSPMP_VOC_TERM_STATE_ENUM	ulPreviousOperState;
	tOCTVC1_VSPMP_VOC_TERM_STATE_ENUM	ulNewOperState;

} tOCTVC1_VSPMP_VOC_MSG_TERM_STATE_CHANGE_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_TONE_DETECTOR_INDICATION_EVT

 Members:
	Header
 		OCTVC1 Event Header
	hTerm
 		Termination Handle.
	ulToneMode
	ulNumToneEntry
 		Number of valid tone entries.
	aToneEntry
 		Detected Tone Entries array.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER				Header;
	tOCTVC1_HANDLE						hTerm;
	tOCTVC1_VSPMP_VOC_TONE_MODE_ENUM	ulToneMode;
	tOCT_UINT32							ulNumToneEntry;
	tOCTVC1_VSPMP_VOC_TERM_TONE_ENTRY	aToneEntry[cOCTVC1_VSPMP_VOC_EVT_TERM_MAX_TONE_ENTRY];

} tOCTVC1_VSPMP_VOC_MSG_TERM_TONE_DETECTOR_INDICATION_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_DISPLAY_SERVICE_DETECTOR_INDICATION_EVT

 Members:
	Header
 		OCTVC1 Event Header
	hTerm
 		Termination Handle.
	ulDeactivatedFlag
 		Expiration of the deactivation timer which triggers the disabling of the
 		Display Service detector.
	ulErrorType
 		The type or error that has been found during detection, if applicable.
	ulMessageType
 		The Display Service Data Message Type.
	ulMessageLength
 		The Display Service Data Length.
	abyMessage
 		The Display Service Data.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER								Header;
	tOCTVC1_HANDLE										hTerm;
	tOCT_BOOL32											ulDeactivatedFlag;
	tOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_ERROR_TYPE_ENUM	ulErrorType;
	tOCT_UINT32											ulMessageType;
	tOCT_UINT32											ulMessageLength;
	tOCT_UINT8											abyMessage[256];

} tOCTVC1_VSPMP_VOC_MSG_TERM_DISPLAY_SERVICE_DETECTOR_INDICATION_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_DISPLAY_SERVICE_GENERATE_DONE_EVT

 Members:
	Header
 		OCTVC1 Event Header
	hTerm
 		Termination Handle.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER	Header;
	tOCTVC1_HANDLE			hTerm;

} tOCTVC1_VSPMP_VOC_MSG_TERM_DISPLAY_SERVICE_GENERATE_DONE_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_PLAYOUT_STOP_EVT
 		Event generated when playout stops

 Members:
	Header
 		OCTVC1 Event Header
	hTerm
 		Termination handle
	ulPlayoutStop
 		Reason of the stoppage.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER				Header;
	tOCTVC1_HANDLE						hTerm;
	tOCTVC1_VSPMP_VOC_PLAYOUT_STOP_ENUM	ulPlayoutStop;

} tOCTVC1_VSPMP_VOC_MSG_TERM_PLAYOUT_STOP_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_UNSUPPORTED_FEATURE_EVT
 		Event thrown when a termination determines it would need to do something it
 		does not support

 Members:
	Header
 		OCTVC1 Event Header
	hTerm
 		Voice termination Handle.
	ulFeature
 		Feature that is unsupported
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER			Header;
	tOCTVC1_HANDLE					hTerm;
	tOCTVC1_VSPMP_VOC_FEATURE_ENUM	ulFeature;

} tOCTVC1_VSPMP_VOC_MSG_TERM_UNSUPPORTED_FEATURE_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_TTY_MESSAGE_EVT
 		Event thrown when there is available TTY character to report

 Members:
	Header
 		OCTVC1 Event Header
	hTerm
 		Voice termination Handle.
	ulTextByteSize
 		Number of TTY characters to report (UTF-8 format)
	abyText
 		Array containing the TTY characters (UTF-8 format)
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER	Header;
	tOCTVC1_HANDLE			hTerm;
	tOCT_UINT32				ulTextByteSize;
	tOCT_UINT8				abyText[cOCTVC1_VSPMP_VOC_MAX_TEXT_BYTE_SIZE];

} tOCTVC1_VSPMP_VOC_MSG_TERM_TTY_MESSAGE_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_SPEAKER_CHANGE_EVT
 		Event thrown when the speaker list in a conference changes.

 Members:
	Header
 		OCTVC1 Event Header
	hConfBridge
 		Conference Bridge Handle.
	ulUserEventId
 		User defined ID of the conference bridge
	aSpeaker
 		Array of the current active speakers on the conference bridge.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER				Header;
	tOCTVC1_HANDLE						hConfBridge;
	tOCT_UINT32							ulUserEventId;
	tOCTVC1_VSPMP_VOC_CONF_SPEAKER_INFO	aSpeaker[cOCTVC1_VSPMP_VOC_CONFERENCE_MAX_SPEAKER];

} tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_SPEAKER_CHANGE_EVT;


#endif /* __OCTVC1_VSPMP_VOC_EVT_H__ */


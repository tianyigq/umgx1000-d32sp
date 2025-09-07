/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTVC1_VSPMP_VID_EVT.h
Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: Contains the event definition of the VSPMP_VID API.
             Contains the definition related to the Vocallo Video API.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Octasic_Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTVC1_VSPMP_VID_EVT_H__
#define __OCTVC1_VSPMP_VID_EVT_H__


/*****************************  INCLUDE FILES  *******************************/

#include "octvc1_vspmp_vid_api.h"

/************************  COMMON DEFINITIONS  *******************************/

#define cOCTVC1_VSPMP_VID_FRAME_DECODED_RESERVED_SIZE		3		

/*-------------------------------------------------------------------------------------
 	Runtime Video codec errors.
-------------------------------------------------------------------------------------*/
/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_FRM_DROP_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VID_FRM_DROP_ENUM						tOCT_UINT32

#define cOCTVC1_VSPMP_VID_FRM_DROP_ENUM_FRM_RATE_CONV		0		
#define cOCTVC1_VSPMP_VID_FRM_DROP_ENUM_BIT_RATE_CTRL		1		
#define cOCTVC1_VSPMP_VID_FRM_DROP_ENUM_ERROR				2		
#define cOCTVC1_VSPMP_VID_FRM_DROP_ENUM_NOT_CNCT			3		
#define cOCTVC1_VSPMP_VID_FRM_DROP_ENUM_NO_DROP				0xFFFFFFFF	

/*-------------------------------------------------------------------------------------
 	Processing event fields definitions.
-------------------------------------------------------------------------------------*/
/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_OBJ_SUBTYPE_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VID_OBJ_SUBTYPE_ENUM					tOCT_UINT32

#define cOCTVC1_VSPMP_VID_OBJ_SUBTYPE_ENUM_NONE				0		
#define cOCTVC1_VSPMP_VID_OBJ_SUBTYPE_ENUM_DECODER			1		
#define cOCTVC1_VSPMP_VID_OBJ_SUBTYPE_ENUM_DECODER_PARSER	2		
#define cOCTVC1_VSPMP_VID_OBJ_SUBTYPE_ENUM_DECODER_RECON	3		
#define cOCTVC1_VSPMP_VID_OBJ_SUBTYPE_ENUM_RESIZER			4		
#define cOCTVC1_VSPMP_VID_OBJ_SUBTYPE_ENUM_ENCODER			5		
#define cOCTVC1_VSPMP_VID_OBJ_SUBTYPE_ENUM_MIXER			6		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_CHECKPOINT_TYPE_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VID_CHECKPOINT_TYPE_ENUM				tOCT_UINT32

#define cOCTVC1_VSPMP_VID_CHECKPOINT_TYPE_ENUM_START		0		
#define cOCTVC1_VSPMP_VID_CHECKPOINT_TYPE_ENUM_END			1		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_CHECKPOINT_STATE_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VID_CHECKPOINT_STATE_ENUM								tOCT_UINT32

#define cOCTVC1_VSPMP_VID_CHECKPOINT_STATE_ENUM_OK							0		
#define cOCTVC1_VSPMP_VID_CHECKPOINT_STATE_ENUM_NOT_CONNECTED				1		
#define cOCTVC1_VSPMP_VID_CHECKPOINT_STATE_ENUM_DROP_DEST_BUSY				2		
#define cOCTVC1_VSPMP_VID_CHECKPOINT_STATE_ENUM_DROP_FRAME_RATE_CONVERSION	3		
#define cOCTVC1_VSPMP_VID_CHECKPOINT_STATE_ENUM_DROP_RATE_CONTROLLER		4		
#define cOCTVC1_VSPMP_VID_CHECKPOINT_STATE_ENUM_DROP_BAD_DECODER_CONFIG		5		
#define cOCTVC1_VSPMP_VID_CHECKPOINT_STATE_ENUM_DROP_PROCESSING_ERROR		6		
#define cOCTVC1_VSPMP_VID_CHECKPOINT_STATE_ENUM_JITTER_RESET				7		
#define cOCTVC1_VSPMP_VID_CHECKPOINT_STATE_ENUM_PASSTHROUGH					8		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_CONTRIBUTING_LAYER_INFO_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VID_CONTRIBUTING_LAYER_INFO_ENUM					tOCT_UINT32

#define cOCTVC1_VSPMP_VID_CONTRIBUTING_LAYER_INFO_ENUM_UNUSED			0		
#define cOCTVC1_VSPMP_VID_CONTRIBUTING_LAYER_INFO_ENUM_USED				1		
#define cOCTVC1_VSPMP_VID_CONTRIBUTING_LAYER_INFO_ENUM_NOT_AVAILABLE	2		

/*-------------------------------------------------------------------------------------
 	Runtime Video codec errors.
-------------------------------------------------------------------------------------*/
/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_CONTRIBUTING_LAYER

 Members:
	ulLayerUsedInfo
 		Indicate this layer was used in the current mixed frame
	aulReserved
 		Reserved for future use.
	ulRtpTimestamp
 		Timestamp of this layer.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_VSPMP_VID_CONTRIBUTING_LAYER_INFO_ENUM	ulLayerUsedInfo;
	tOCT_UINT32										aulReserved[2];
	tOCT_UINT32										ulRtpTimestamp;

} tOCTVC1_VSPMP_VID_CONTRIBUTING_LAYER;

/*****************************  NOTIFICATIONS  **********************************/
/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TERM_FRAME_DROPPED_EVT

 Members:
	Header
 		OCTVC1 Event Header.
	hTerm
 		Handle of the VSP Termination that sent the event.
	ulCause
 		Cause of the frame drop.
	ulTimestamp
 		RTP Timestamp of the dropped frame.
	ulReserved
 		Reserved.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER			Header;
	tOCTVC1_HANDLE					hTerm;
	tOCTVC1_VSPMP_VID_FRM_DROP_ENUM	ulCause;
	tOCT_UINT32						ulTimestamp;
	tOCT_UINT32						ulReserved;

} tOCTVC1_VSPMP_VID_MSG_TERM_FRAME_DROPPED_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TERM_CHECKPOINT_EVT

 Members:
	Header
 		OCTVC1 Event Header.
	hObject
 		Handle of the object that is sending the event.
	ulCoreId
 		The logical core Id, on which the data processing occurs.
	ulRtpTimestamp
 		RTP Timestamp of the frame being processed.
	ulCheckPointType
 		Type of checkpoint .
	ulSubtype
 		Type of data or codec processed.
	ulState
 		The status of the actual processing
	aulReserved
 		Reserved for future used.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER					Header;
	tOCTVC1_HANDLE							hObject;
	tOCT_UINT32								ulCoreId;
	tOCT_UINT32								ulRtpTimestamp;
	tOCTVC1_VSPMP_VID_CHECKPOINT_TYPE_ENUM	ulCheckPointType;
	tOCTVC1_VSPMP_VID_OBJ_SUBTYPE_ENUM		ulSubtype;
	tOCTVC1_VSPMP_VID_CHECKPOINT_STATE_ENUM	ulState;
	tOCT_UINT32								aulReserved[3];

} tOCTVC1_VSPMP_VID_MSG_TERM_CHECKPOINT_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TERM_EFFECT_CHECKPOINT_EVT

 Members:
	Header
 		OCTVC1 Event Header.
	hObject
 		Handle of the object that is sending the event.
	ulCoreId
 		The logical core Id, on which the data processing occurs.
	ulRtpTimestamp
 		RTP Timestamp of the frame being processed.
	ulCheckPointType
 		Type of checkpoint .
	ulSubtype
 		Type of data or codec processed.
	ulState
 		The status of the actual processing
	aulReserved
 		Reserved for future used.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER					Header;
	tOCTVC1_HANDLE							hObject;
	tOCT_UINT32								ulCoreId;
	tOCT_UINT32								ulRtpTimestamp;
	tOCTVC1_VSPMP_VID_CHECKPOINT_TYPE_ENUM	ulCheckPointType;
	tOCTVC1_VSPMP_VID_OBJ_SUBTYPE_ENUM		ulSubtype;
	tOCTVC1_VSPMP_VID_CHECKPOINT_STATE_ENUM	ulState;
	tOCT_UINT32								aulReserved[3];

} tOCTVC1_VSPMP_VID_MSG_TERM_EFFECT_CHECKPOINT_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RX_TERM_FRAME_DECODED_EVT

 Members:
	Header
 		OCTVC1 Event Header.
	hTerm
 		Handle of the VSP Termination that sent the event.
	ulTimestamp
 		Timestamp in 90KHz of the decoded frame.
	bErrorsWereConcealed
 		Indicates if errors were concealed when decoding the frame.
	aulReserved
 		Reserved for future used.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER	Header;
	tOCTVC1_HANDLE			hTerm;
	tOCT_UINT32				ulTimestamp;
	tOCT_BOOL32				bErrorsWereConcealed;
	tOCT_UINT32				aulReserved[cOCTVC1_VSPMP_VID_FRAME_DECODED_RESERVED_SIZE];

} tOCTVC1_VSPMP_VID_MSG_RX_TERM_FRAME_DECODED_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RX_TERM_ERROR_EVT

 Members:
	Header
 		OCTVC1 Event Header.
	hTerm
 		Handle of the VSP Termination that sent the event.
	ulVspMpVidErrCode
 		cOCTVC1_VSPMP_VID_ERR_ ... defined in octcv1_vspmp_vid_rc.h
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER		Header;
	tOCTVC1_HANDLE				hTerm;
	tOCTVC1_VSPMP_VID_ERR_ENUM	ulVspMpVidErrCode;

} tOCTVC1_VSPMP_VID_MSG_RX_TERM_ERROR_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RX_TERM_RESOLUTION_CHANGE_EVT

 Members:
	Header
 		OCTVC1 Event Header.
	hTerm
 		Handle of the VSP Termination that sent the event.
	ulNewInputWidth
 		A multiple of 16, up to 352
 		New Resolution width, in pixels, of the input video data
	ulNewInputHeight
 		A multiple of 16, up to 288
 		New resolution height, in pixels, of the input video data
	ulOldInputWidth
 		A multiple of 16, up to 352
 		Old Resolution width, in pixels, of the input video data
	ulOldInputHeight
 		A multiple of 16, up to 288
 		Old resolution height, in pixels, of the input video data
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER	Header;
	tOCTVC1_HANDLE			hTerm;
	tOCT_UINT32				ulNewInputWidth;
	tOCT_UINT32				ulNewInputHeight;
	tOCT_UINT32				ulOldInputWidth;
	tOCT_UINT32				ulOldInputHeight;

} tOCTVC1_VSPMP_VID_MSG_RX_TERM_RESOLUTION_CHANGE_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RX_TERM_JITTER_BUFFER_RESET_EVT

 Members:
	Header
 		OCTVC1 Event Header.
	hTerm
 		Handle of the VSP Termination that sent the event.
	ulCause
 		The cause of the Jitter buffer reset.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER				Header;
	tOCTVC1_HANDLE						hTerm;
	tOCTVC1_VSPMP_VID_JITTER_RESET_ENUM	ulCause;

} tOCTVC1_VSPMP_VID_MSG_RX_TERM_JITTER_BUFFER_RESET_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RX_TERM_BAD_DECODER_CONFIG_EVT

 Members:
	Header
 		OCTVC1 Event Header.
	hTerm
 		Handle of the VSP Termination that sent the event.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER	Header;
	tOCTVC1_HANDLE			hTerm;

} tOCTVC1_VSPMP_VID_MSG_RX_TERM_BAD_DECODER_CONFIG_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RX_TERM_UNKNOWN_RTP_PAYLOAD_TYPE_EVT

 Members:
	Header
 		OCTVC1 Event Header.
	hTerm
 		Handle of the VSP Termination that sent the event.
	ulRxPktEncodingType
 		The Pkt Encoding type.
	ulRxRtpPayloadType
 		The Pkt Encoding type.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER		Header;
	tOCTVC1_HANDLE				hTerm;
	tOCTVOCNET_PKT_D_TYPE_ENUM	ulRxPktEncodingType;
	tOCT_UINT32					ulRxRtpPayloadType;

} tOCTVC1_VSPMP_VID_MSG_RX_TERM_UNKNOWN_RTP_PAYLOAD_TYPE_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RX_TERM_DECODER_CONFIG_EVT

 Members:
	Header
 		OCTVC1 Event Header.
	hTerm
 		Handle of the VSP Termination that sent the event.
	DecoderConfig
 		Received decoder config.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER				Header;
	tOCTVC1_HANDLE						hTerm;
	tOCTVC1_VSPMP_VID_DECODER_CONFIG	DecoderConfig;

} tOCTVC1_VSPMP_VID_MSG_RX_TERM_DECODER_CONFIG_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RX_TERM_PACKET_LOSS_EVT

 Members:
	Header
 		OCTVC1 Event Header.
	hTerm
 		Handle of the VSP Termination that sent the event.
	ulRtpTimestamp
 		RTP Timestamp of the frame being processed.
	ulFirstIntraFrameDecoded
 		Indicates that the first Intra frame has been decoded.
	ulValidConfigHeaderReceived
 		Indicates that a valid configuration header has been received.
	ulFrameType
 		Type of the frame being processed.
	ulFrameConcealed
 		Indicates that concealment occured in this frame.
	ulFramePacketReceivedCnt
 		Number of packets received for this frame.
	ulFramePacketMissingCnt
 		Number of packets lost since the last decoded frame.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER				Header;
	tOCTVC1_HANDLE						hTerm;
	tOCT_UINT32							ulRtpTimestamp;
	tOCT_BOOL32							ulFirstIntraFrameDecoded;
	tOCT_BOOL32							ulValidConfigHeaderReceived;
	tOCTVC1_VSPMP_VID_FRAME_TYPE_ENUM	ulFrameType;
	tOCT_BOOL32							ulFrameConcealed;
	tOCT_UINT32							ulFramePacketReceivedCnt;
	tOCT_UINT32							ulFramePacketMissingCnt;

} tOCTVC1_VSPMP_VID_MSG_RX_TERM_PACKET_LOSS_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TX_TERM_ERROR_EVT

 Members:
	Header
 		OCTVC1 Event Header.
	hTerm
 		Handle of the VSP Termination that sent the event.
	ulVspMpVidErrCode
 		cOCTVC1_VSPMP_VID_ERR_ ... defined in octcv1_vspmp_vid_rc.h
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER		Header;
	tOCTVC1_HANDLE				hTerm;
	tOCTVC1_VSPMP_VID_ERR_ENUM	ulVspMpVidErrCode;

} tOCTVC1_VSPMP_VID_MSG_TX_TERM_ERROR_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MIXER_ERROR_EVT

 Members:
	Header
 		OCTVC1 Event Header.
	hMixer
 		Handle of the VSP Termination that sent the event.
	ulVspMpVidErrCode
 		cOCTVC1_VSPMP_VID_ERR_ ... defined in octcv1_vspmp_vid_rc.h
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER		Header;
	tOCTVC1_HANDLE				hMixer;
	tOCTVC1_VSPMP_VID_ERR_ENUM	ulVspMpVidErrCode;

} tOCTVC1_VSPMP_VID_MSG_MIXER_ERROR_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MIXER_CHECKPOINT_EVT

 Members:
	Header
 		OCTVC1 Event Header.
	hObject
 		Handle of the object that is sending the event.
	ulCoreId
 		The logical core Id, on which the data processing occurs.
	ulRtpTimestamp
 		RTP Timestamp of the frame being processed.
	ulCheckPointType
 		Type of checkpoint .
	ulSubtype
 		Type of data or codec processed.
	ulState
 		The status of the actual processing
	BgLayer
 		The background layer that contributes to the generated output frame.
	aFgLayer
 		This is an array of the foreground layers that contribute to the generated
 		output frame.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER					Header;
	tOCTVC1_HANDLE							hObject;
	tOCT_UINT32								ulCoreId;
	tOCT_UINT32								ulRtpTimestamp;
	tOCTVC1_VSPMP_VID_CHECKPOINT_TYPE_ENUM	ulCheckPointType;
	tOCTVC1_VSPMP_VID_OBJ_SUBTYPE_ENUM		ulSubtype;
	tOCTVC1_VSPMP_VID_CHECKPOINT_STATE_ENUM	ulState;
	tOCTVC1_VSPMP_VID_CONTRIBUTING_LAYER	BgLayer;
	tOCTVC1_VSPMP_VID_CONTRIBUTING_LAYER	aFgLayer[cOCTVC1_VSPMP_VID_MAX_NUM_FG_LAYERS];

} tOCTVC1_VSPMP_VID_MSG_MIXER_CHECKPOINT_EVT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MIXER_EFFECT_CHECKPOINT_EVT

 Members:
	Header
 		OCTVC1 Event Header.
	hObject
 		Handle of the object that is sending the event.
	ulCoreId
 		The logical core Id, on which the data processing occurs.
	ulRtpTimestamp
 		RTP Timestamp of the frame being processed.
	ulCheckPointType
 		Type of checkpoint .
	ulSubtype
 		Type of data or codec processed.
	ulState
 		The status of the actual processing
	aulReserved
 		Reserved for future used.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_EVENT_HEADER					Header;
	tOCTVC1_HANDLE							hObject;
	tOCT_UINT32								ulCoreId;
	tOCT_UINT32								ulRtpTimestamp;
	tOCTVC1_VSPMP_VID_CHECKPOINT_TYPE_ENUM	ulCheckPointType;
	tOCTVC1_VSPMP_VID_OBJ_SUBTYPE_ENUM		ulSubtype;
	tOCTVC1_VSPMP_VID_CHECKPOINT_STATE_ENUM	ulState;
	tOCT_UINT32								aulReserved[3];

} tOCTVC1_VSPMP_VID_MSG_MIXER_EFFECT_CHECKPOINT_EVT;


#endif /* __OCTVC1_VSPMP_VID_EVT_H__ */


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTVC1_VSPMP_VID_API.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: Contains the definition of the VSPMP_VID API.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTVC1_VSPMP_VID_API_H__
#define __OCTVC1_VSPMP_VID_API_H__


/*****************************  INCLUDE FILES  *******************************/
#include "../../octdev_types.h"
#include "../octvc1_msg.h"
#include "../octvc1_handle.h"
#include "../octvc1_cursor.h"
#include "../octvc1_list.h"
#include "../octvc1_fifo.h"
#include "../octvocnet_pkt.h"
#include "../octvc1_vspmp.h"

#include "octvc1_vspmp_vid_id.h"
#include "octvc1_vspmp_vid_rc.h"

/************************  COMMON DEFINITIONS  *******************************/



/*-------------------------------------------------------------------------------------
 	VSPMP API Constants
-------------------------------------------------------------------------------------*/

#define cOCTVC1_VSPMP_VID_MAX_NUM_EFFECTS					1		 	/* Maximum number of effects supported on a termination or a mixer. */
#define cOCTVC1_VSPMP_VID_MAX_NUM_OUTGOING_CONNECTIONS		16		 	/* Maximum number of outgoing connections that a Rx Termination or Mixer can have. */
#define cOCTVC1_VSPMP_VID_MAX_BITSTREAM_HDR_DATA_BYTE_SIZE	124		 	/* Maximum number of bytes in the bitstream header data array. */
#define cOCTVC1_VSPMP_VID_MAX_GRAPHIC_DATA_BYTE_SIZE		1344	 	/* Maximum number of bytes that can be written at a time. */
#define cOCTVC1_VSPMP_VID_MAX_NUM_FG_LAYERS					15		 	/* Maximum number of foreground layers supported on a video mixer termination */
#define cOCTVC1_VSPMP_VID_MAX_NUM_CONTRIBUTING_LAYERS		cOCTVC1_VSPMP_VID_MAX_NUM_FG_LAYERS	 	/* Maximum number of contributing source of an output video frame */
#define cOCTVC1_VSPMP_VID_MAX_NUM_PACKETS_IN_JITTER_BUFFER	916		 	/* Maximum number of packets that jitter buffer can contain. */
#define cOCTVC1_VSPMP_VID_MIXER_LAYER_ID_INVALID			0xFFFFFFFF	 	/* Invalid layer ID. see cOCTVC1_VSPMP_VID_MIXER_LAYER_ID_AUTO_SET. */
#define cOCTVC1_VSPMP_VID_MIXER_LAYER_ID_AUTO_SET			(cOCTVC1_VSPMP_VID_MIXER_LAYER_ID_INVALID)	 	/* When this ID is used in the cOCTVC1_VSPMP_VID_MSG_MIXER_ADD_LAYER_CID, the next */
 																		/* available layer ID is added and returned in the response. */
#define cOCTVC1_VSPMP_VID_MIN_QP_AUTOSET					0xFFFFFFFE	 	/* Minimum Quantization Parameter (QP) automatic setting. */
#define cOCTVC1_VSPMP_VID_MAX_QP_AUTOSET					0xFFFFFFFD	 	/* Maximum Quantization Parameter (QP) automatic setting. */
#define cOCTVC1_VSPMP_VID_FRAME_RATE_CONVERSION_PASSTHROUGH	0xFFFFFFFC	 	/* Indicates that no Frame Rate Conversion should be applied. */
 																		/* Can be specified as ulOutputFramesPerSecond2x in the */
 																		/* tOCTVC1_VSPMP_VID_ENCODER_CONFIG structure if the ulMediaCoderType is */
 																		/* cOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM_RAW. */
#define cOCTVC1_VSPMP_VID_IGNORE_RESOLUTION					0xFFFFFFFB	 	/* Indicates that the resolution should be ignored, can be used in */
 																		/* tOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_CMD. */
#define cOCTVC1_VSPMP_VID_MIN_NUM_REF_FRM					1		 	/* Minimum number of supported reference frames. */
#define cOCTVC1_VSPMP_VID_MAX_NUM_REF_FRM					16		 	/* Maximum number of supported reference frames. */

/*-------------------------------------------------------------------------------------
 	VSPMP API Object Type
-------------------------------------------------------------------------------------*/

#define cOCTVC1_VSPMP_VID_OBJ_TYPE_DSP_TERM_TX				(0x0001|cOCTVC1_HANDLE_BASE_OBJ_TYPE_VSPMP_VID)	
#define cOCTVC1_VSPMP_VID_OBJ_TYPE_DSP_TERM_RX				(0x0002|cOCTVC1_HANDLE_BASE_OBJ_TYPE_VSPMP_VID)	
#define cOCTVC1_VSPMP_VID_OBJ_TYPE_DSP_TERM_RXTX			(0x0003|cOCTVC1_HANDLE_BASE_OBJ_TYPE_VSPMP_VID)	
#define cOCTVC1_VSPMP_VID_OBJ_TYPE_DSP_MIXER				(0x0008|cOCTVC1_HANDLE_BASE_OBJ_TYPE_VSPMP_VID)	
#define cOCTVC1_VSPMP_VID_OBJ_TYPE_DSP_GRAPHIC				(0x0009|cOCTVC1_HANDLE_BASE_OBJ_TYPE_VSPMP_VID)	
#define cOCTVC1_VSPMP_VID_OBJ_TYPE_CAMERA					(0x000A|cOCTVC1_HANDLE_BASE_OBJ_TYPE_VSPMP_VID)	 	/* Fully DEPRECATED as of OCTVOC-2.00.00-PR. */


/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_TERM_PROCESSING_MODE_ENUM : 	Scheduling mode for processing input packets.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VID_TERM_PROCESSING_MODE_ENUM						tOCT_UINT32

#define cOCTVC1_VSPMP_VID_TERM_PROCESSING_MODE_ENUM_ASYNCHRONOUS_BULK	0		
#define cOCTVC1_VSPMP_VID_TERM_PROCESSING_MODE_ENUM_SYNCHRONOUS			1		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_TERM_CNCT_STATE_ENUM : 	Connection state
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VID_TERM_CNCT_STATE_ENUM					tOCT_UINT32

#define cOCTVC1_VSPMP_VID_TERM_CNCT_STATE_ENUM_DISCONNECTED		0		 	/* Disconnected. */
#define cOCTVC1_VSPMP_VID_TERM_CNCT_STATE_ENUM_CONNECTED_TERM	1		 	/* Connected to a video termination. */

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_COLOR_SPACE_TYPE_ENUM : 	Color space type.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VID_COLOR_SPACE_TYPE_ENUM				tOCT_UINT32

#define cOCTVC1_VSPMP_VID_COLOR_SPACE_TYPE_ENUM_RGB			0		
#define cOCTVC1_VSPMP_VID_COLOR_SPACE_TYPE_ENUM_YUV			1		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_GRAPHIC_FILE_FORMAT_ENUM : 	Graphic file format.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VID_GRAPHIC_FILE_FORMAT_ENUM					tOCT_UINT32

#define cOCTVC1_VSPMP_VID_GRAPHIC_FILE_FORMAT_ENUM_BMP_RGB_24BITS	0		 	/* Bitmap file (.bmp) containing RGB data at 24 bits per pixels. */
#define cOCTVC1_VSPMP_VID_GRAPHIC_FILE_FORMAT_ENUM_RAW_YUV_420		1		 	/* Raw yuv file (.yuv) containing YUV 420 data. The data is composed of the full Y */
 																			/* plane followed by the U plane and the V plane. */
#define cOCTVC1_VSPMP_VID_GRAPHIC_FILE_FORMAT_ENUM_RAW_RGB_24BITS	2		 	/* Raw rgb file (.rgb) containing RGB data at 24 bits per pixels. The data is */
 																			/* composed of the three color components for one pixel followed by the three */
 																			/* color components of the next pixel in raster order. */

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_EVT_MASK : 	Bit field that contains the list of API events that can be generated by this
 	video object ( RX, TX or Mixer object ).
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VID_EVT_MASK									tOCT_UINT32

#define cOCTVC1_VSPMP_VID_EVT_MASK_NONE								0x00000000	 	/* No event will be generated by the termination. */
#define cOCTVC1_VSPMP_VID_EVT_MASK_RX_FRAME_DECODED					((tOCT_UINT32)(1<<0) )	 	/* The decoder decoded a frame. */
#define cOCTVC1_VSPMP_VID_EVT_MASK_ERROR							((tOCT_UINT32)(1<<1) )	 	/* The Rx termination encountered a processing error. */
#define cOCTVC1_VSPMP_VID_EVT_MASK_RX_RESOLUTION_CHANGE				((tOCT_UINT32)(1<<3) )	 	/* The decoder automatically switched input resolution. */
#define cOCTVC1_VSPMP_VID_EVT_MASK_RX_JITTER_BUFFER_RESET			((tOCT_UINT32)(1<<6) )	 	/* Jitter buffer reset. Different causes: too many consecutive late packets, */
 																			/* jitter buffer full, important mismatch between expected timestamp and internal */
 																			/* clock, static overrun boundary reached, etc. */
#define cOCTVC1_VSPMP_VID_EVT_MASK_RX_BAD_DECODER_CONFIG			((tOCT_UINT32)(1<<7) )	 	/* The RX term received data without having proper decoder configuration. */
#define cOCTVC1_VSPMP_VID_EVT_MASK_FRAME_DROPPED					((tOCT_UINT32)(1<<8) )	 	/* The Tx term dropped a frame. */
#define cOCTVC1_VSPMP_VID_EVT_MASK_CHECKPOINT_START					((tOCT_UINT32)(1<<9) )	 	/* The video term started frame processing. */
#define cOCTVC1_VSPMP_VID_EVT_MASK_CHECKPOINT_END					((tOCT_UINT32)(1<<10) )	 	/* The video term finished frame processing. */
#define cOCTVC1_VSPMP_VID_EVT_MASK_EFFECT_CHECKPOINT_START			((tOCT_UINT32)(1<<11) )	 	/* Effect processing started for a frame. */
#define cOCTVC1_VSPMP_VID_EVT_MASK_EFFECT_CHECKPOINT_END			((tOCT_UINT32)(1<<12) )	 	/* Effect processing finished for the frame. */
#define cOCTVC1_VSPMP_VID_EVT_MASK_UNKNOWN_RTP_PAYLOAD				((tOCT_UINT32)(1<<13) )	 	/* Unknown rtp payload type is detected. */
#define cOCTVC1_VSPMP_VID_EVT_MASK_DECODER_CONFIG_RECEIVED			((tOCT_UINT32)(1<<14) )	 	/* Inband decoder configuration received. */
#define cOCTVC1_VSPMP_VID_EVT_MASK_PACKET_LOSS						((tOCT_UINT32)(1<<15) )	 	/* Packet loss detected in the frame being processed. */
#define cOCTVC1_VSPMP_VID_EVT_MASK_CHECKPOINT_ALL					((tOCT_UINT32)(cOCTVC1_VSPMP_VID_EVT_MASK_CHECKPOINT_START|cOCTVC1_VSPMP_VID_EVT_MASK_CHECKPOINT_END|cOCTVC1_VSPMP_VID_EVT_MASK_EFFECT_CHECKPOINT_START|cOCTVC1_VSPMP_VID_EVT_MASK_EFFECT_CHECKPOINT_END) )	 	/* All processing events */
#define cOCTVC1_VSPMP_VID_EVT_MASK_ALL_NO_CHECKPOINTS				((tOCT_UINT32)(cOCTVC1_VSPMP_VID_EVT_MASK_RX_FRAME_DECODED|cOCTVC1_VSPMP_VID_EVT_MASK_ERROR|cOCTVC1_VSPMP_VID_EVT_MASK_RX_RESOLUTION_CHANGE|cOCTVC1_VSPMP_VID_EVT_MASK_RX_JITTER_BUFFER_RESET|cOCTVC1_VSPMP_VID_EVT_MASK_RX_BAD_DECODER_CONFIG|cOCTVC1_VSPMP_VID_EVT_MASK_FRAME_DROPPED|cOCTVC1_VSPMP_VID_EVT_MASK_UNKNOWN_RTP_PAYLOAD|cOCTVC1_VSPMP_VID_EVT_MASK_DECODER_CONFIG_RECEIVED|cOCTVC1_VSPMP_VID_EVT_MASK_PACKET_LOSS) )	
#define cOCTVC1_VSPMP_VID_EVT_MASK_ALL								((tOCT_UINT32)(cOCTVC1_VSPMP_VID_EVT_MASK_ALL_NO_CHECKPOINTS|cOCTVC1_VSPMP_VID_EVT_MASK_CHECKPOINT_ALL) )	 	/* All processing events */

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK : 	Bit field containing the list of layers on which the mixer synchronizes its
 	output frame rate.
 	If set to NONE, the mixer will ouput images at the frame rate specified in the
 	connected Tx Termination.
 	Otherwise, the mixer outputs an image when the synchronized layer is updated,
 	up to a maximum frame rate specified in the connected Tx Termination.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK				tOCT_UINT32

#define cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_NONE		0x00000000	 	/* The Mixer will produce frames at the frame rate specified in the connected Tx */
 																			/* Termination. */
#define cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_BACKGROUND	((tOCT_UINT32)(1<<0) )	 	/* The mixer produces frames when the hInput of layer 0 changes. */
#define cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_0		((tOCT_UINT32)(1<<1) )	 	/* The mixer produces frames when the hInput of layer 0 changes. */
#define cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_1		((tOCT_UINT32)(1<<2) )	 	/* The mixer produces frames when the hInput of layer 1 changes. */
#define cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_2		((tOCT_UINT32)(1<<3) )	 	/* The mixer produces frames when the hInput of layer 2 changes. */
#define cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_3		((tOCT_UINT32)(1<<4) )	 	/* The mixer produces frames when the hInput of layer 3 changes. */
#define cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_4		((tOCT_UINT32)(1<<5) )	 	/* The mixer produces frames when the hInput of layer 4 changes. */
#define cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_5		((tOCT_UINT32)(1<<6) )	 	/* The mixer produces frames when the hInput of layer 5 changes. */
#define cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_6		((tOCT_UINT32)(1<<7) )	 	/* The mixer produces frames when the hInput of layer 6 changes. */
#define cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_7		((tOCT_UINT32)(1<<8) )	 	/* The mixer produces frames when the hInput of layer 7 changes. */
#define cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_8		((tOCT_UINT32)(1<<9) )	 	/* The mixer produces frames when the hInput of layer 8 changes. */
#define cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_9		((tOCT_UINT32)(1<<10) )	 	/* The mixer produces frames when the hInput of layer 9 changes. */
#define cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_10	((tOCT_UINT32)(1<<11) )	 	/* The mixer produces frames when the hInput of layer 10 changes. */
#define cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_11	((tOCT_UINT32)(1<<12) )	 	/* The mixer produces frames when the hInput of layer 11 changes. */
#define cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_12	((tOCT_UINT32)(1<<13) )	 	/* The mixer produces frames when the hInput of layer 12 changes. */
#define cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_13	((tOCT_UINT32)(1<<14) )	 	/* The mixer produces frames when the hInput of layer 13 changes. */
#define cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_14	((tOCT_UINT32)(1<<15) )	 	/* The mixer produces frames when the hInput of layer 14 changes. */
#define cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_ALL			((tOCT_UINT32)(cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_BACKGROUND|cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_0|cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_1|cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_2|cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_3|cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_4|cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_5|cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_6|cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_7|cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_8|cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_9|cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_10|cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_11|cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_12|cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_13|cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_LAYER_14) )	

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_EFFECT_TYPE_ENUM : 	The effect to apply.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VID_EFFECT_TYPE_ENUM					tOCT_UINT32

#define cOCTVC1_VSPMP_VID_EFFECT_TYPE_ENUM_NO_EFFECT		0		 	/* No effect. */
#define cOCTVC1_VSPMP_VID_EFFECT_TYPE_ENUM_RESIZER			1		 	/* Video resize effect. */
#define cOCTVC1_VSPMP_VID_EFFECT_TYPE_ENUM_LUMA_KEYER		2		 	/* Video luma keyer effect. */

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_JITTER_MODE_ENUM : 	Jitter buffer mode of operation.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VID_JITTER_MODE_ENUM						tOCT_UINT32

#define cOCTVC1_VSPMP_VID_JITTER_MODE_ENUM_STATIC_ADJUSTMENT	1		 	/* When slips occur, adjustments to the jitter buffer average delay are performed */
 																		/* according to the configured static adjustment values. */
#define cOCTVC1_VSPMP_VID_JITTER_MODE_ENUM_ADAPTIVE				2		 	/* Adjustments to the jitter buffer average delay are performed based on the */
 																		/* observed network delay. */

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_INTRA_REFRESH_MODE_ENUM : 	Intra-refresh mode.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VID_INTRA_REFRESH_MODE_ENUM							tOCT_UINT32

#define cOCTVC1_VSPMP_VID_INTRA_REFRESH_MODE_ENUM_FIXED						1		 	/* Intra-Frame refresh is fixed. The Intra-Frame refresh period is preserved even */
 																					/* if an Intra-Frame could have been generated earlier. */
#define cOCTVC1_VSPMP_VID_INTRA_REFRESH_MODE_ENUM_AT_MOST					2		 	/* Intra-Frame refresh period is variable, but not longer than the specified */
 																					/* refresh period. This mode takes advantage of available bandwidth and can */
 																					/* generate Intra-Frames more frequently than the fixed mode. */
#define cOCTVC1_VSPMP_VID_INTRA_REFRESH_MODE_ENUM_ADAPTIVE_INTRA_REFRESH	3		 	/* Intra refresh is done at macroblock level instead of frame level. Encoder */
 																					/* refreshes some macroblocks in intra at each encoded P-frames, so that it's */
 																					/* guaranteed that all macroblocks will be refreshed in intra within the period of */
 																					/* intra frame refresh specified. This mode is particularly useful in fixed */
 																					/* networjk condition (ex: 3G-324M) and when low delay is required. */

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_PACKET_LOSS_CONCEALMENT_MODE_ENUM : 	Video image concealment technique to use in case of packet loss.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VID_PACKET_LOSS_CONCEALMENT_MODE_ENUM							tOCT_UINT32

#define cOCTVC1_VSPMP_VID_PACKET_LOSS_CONCEALMENT_MODE_ENUM_COLOR_GREY				1		 	/* Replace missing information with a grey color. */
#define cOCTVC1_VSPMP_VID_PACKET_LOSS_CONCEALMENT_MODE_ENUM_PREVIOUS				2		 	/* Replace missing information with the same information from the previous frame. */
#define cOCTVC1_VSPMP_VID_PACKET_LOSS_CONCEALMENT_MODE_ENUM_COMPENSATED_PREVIOUS	3		 	/* Replace missing information with a motion compensated information from the */
 																							/* previous frame. */

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_CODEC_MPEG4_LEVEL_ENUM : 	Codec level.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VID_CODEC_MPEG4_LEVEL_ENUM			tOCT_UINT32

#define cOCTVC1_VSPMP_VID_CODEC_MPEG4_LEVEL_ENUM_AUTOSET	1		 	/* MPEG-4 Level automatic setting. */
#define cOCTVC1_VSPMP_VID_CODEC_MPEG4_LEVEL_ENUM_0			2		 	/* MPEG-4 Level 0. Maximum QCIF @ 64 kbps. */
#define cOCTVC1_VSPMP_VID_CODEC_MPEG4_LEVEL_ENUM_1			3		 	/* MPEG-4 Level 1. Maximum QCIF @ 64 kbps. */
#define cOCTVC1_VSPMP_VID_CODEC_MPEG4_LEVEL_ENUM_2			4		 	/* MPEG-4 Level 2. Maximum CIF @ 128 kbps. */
#define cOCTVC1_VSPMP_VID_CODEC_MPEG4_LEVEL_ENUM_3			5		 	/* MPEG-4 Level 3. Maximum CIF @ 384 kbps. */
#define cOCTVC1_VSPMP_VID_CODEC_MPEG4_LEVEL_ENUM_4A			6		 	/* MPEG-4 Level 4A. Maximum CIF @ 768 kbps. */

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_CODEC_H264_LEVEL_ENUM : 	Codec level.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VID_CODEC_H264_LEVEL_ENUM				tOCT_UINT32

#define cOCTVC1_VSPMP_VID_CODEC_H264_LEVEL_ENUM_AUTOSET		1		 	/* H.264 Level automatic setting. */
#define cOCTVC1_VSPMP_VID_CODEC_H264_LEVEL_ENUM_1			2		 	/* H.264 Level 1. Maximum QCIF 15fps @ 64 kbps. */
#define cOCTVC1_VSPMP_VID_CODEC_H264_LEVEL_ENUM_1B			3		 	/* H.264 Level 1b. Maximum QCIF 15fps @ 128 kbps. */
#define cOCTVC1_VSPMP_VID_CODEC_H264_LEVEL_ENUM_1_1			4		 	/* H.264 Level 1.1. Maximum CIF 7.5fps @ 192 kbps. */
#define cOCTVC1_VSPMP_VID_CODEC_H264_LEVEL_ENUM_1_2			5		 	/* H.264 Level 1.2. Maximum CIF 15fps @ 384 kbps. */
#define cOCTVC1_VSPMP_VID_CODEC_H264_LEVEL_ENUM_1_3			6		 	/* H.264 Level 1.3. Maximum CIF 30fps @ 768 kbps. */
#define cOCTVC1_VSPMP_VID_CODEC_H264_LEVEL_ENUM_2			7		 	/* H.264 Level 2. Maximum CIF 30fps @ 2000 kbps. */
#define cOCTVC1_VSPMP_VID_CODEC_H264_LEVEL_ENUM_2_1			8		 	/* H.264 Level 2.1. Maximum 2CIF 25fps @ 4000 kbps. */
#define cOCTVC1_VSPMP_VID_CODEC_H264_LEVEL_ENUM_2_2			9		 	/* H.264 Level 2.2. Maximum PAL 12.5fps @ 4000 kbps. */
#define cOCTVC1_VSPMP_VID_CODEC_H264_LEVEL_ENUM_3			10		 	/* H.264 Level 3. Maximum PAL 25fps @ 10000 kbps. */
#define cOCTVC1_VSPMP_VID_CODEC_H264_LEVEL_ENUM_3_1			11		 	/* H.264 Level 3.1. Maximum 720p 30fps @ 14000 kbps. */
#define cOCTVC1_VSPMP_VID_CODEC_H264_LEVEL_ENUM_3_2			12		 	/* H.264 Level 3.2. Maximum 720p 60fps @ 14000 kbps. */
#define cOCTVC1_VSPMP_VID_CODEC_H264_LEVEL_ENUM_4			13		 	/* H.264 Level 4. Maximum 1080p 30fps @ 20000 kbps. */
#define cOCTVC1_VSPMP_VID_CODEC_H264_LEVEL_ENUM_4_1			14		 	/* H.264 Level 4.1. Maximum 1080p 30fps @ 50000 kbps. */

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_CODEC_H264_PROFILE_IDC_ENUM : 	H.264 profile identifier code.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VID_CODEC_H264_PROFILE_IDC_ENUM			tOCT_UINT32

#define cOCTVC1_VSPMP_VID_CODEC_H264_PROFILE_IDC_ENUM_BASELINE	66		 	/* H.264 Baseline Profile (BP). */
#define cOCTVC1_VSPMP_VID_CODEC_H264_PROFILE_IDC_ENUM_MAIN		77		 	/* H.264 Main Profile (MP). */
#define cOCTVC1_VSPMP_VID_CODEC_H264_PROFILE_IDC_ENUM_HIGH		100		 	/* H.264 High Profile (HP). */

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_H264_BITSTREAM_HEADER_FORMAT_ENUM : 	H.264 bitstream header format.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VID_H264_BITSTREAM_HEADER_FORMAT_ENUM			tOCT_UINT32

#define cOCTVC1_VSPMP_VID_H264_BITSTREAM_HEADER_FORMAT_ENUM_HEX		1		 	/* H.264 bitstream header data is in hexadecimal (PPS/SPS are using the byte */
 																				/* stream format specified in Annex B/H.264, separated with a start code). */
#define cOCTVC1_VSPMP_VID_H264_BITSTREAM_HEADER_FORMAT_ENUM_BASE64	2		 	/* H.264 bitstream header data is in base64 string (SDP). */

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_FRAME_TYPE_ENUM : 	Video frame types.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VID_FRAME_TYPE_ENUM					tOCT_UINT32

#define cOCTVC1_VSPMP_VID_FRAME_TYPE_ENUM_INVALID			0		 	/* Invalid frame type. */
#define cOCTVC1_VSPMP_VID_FRAME_TYPE_ENUM_I_FRAME			1		 	/* Intra frame type. */
#define cOCTVC1_VSPMP_VID_FRAME_TYPE_ENUM_P_FRAME			2		 	/* Inter frame type. */
#define cOCTVC1_VSPMP_VID_FRAME_TYPE_ENUM_B_FRAME			3		 	/* Bi-directional frame type. */

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_TERM_CNCT_INFO

 Members:
	ulConnectionState
 		Connnection state.
	hConnectedObj
 		Handle of the object connected to this object.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_VSPMP_VID_TERM_CNCT_STATE_ENUM	ulConnectionState;
	tOCTVC1_HANDLE							hConnectedObj;

} tOCTVC1_VSPMP_VID_TERM_CNCT_INFO;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_JITTER_RESET_ENUM : 	Jitter buffer reset possible causes.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VID_JITTER_RESET_ENUM						tOCT_UINT32

#define cOCTVC1_VSPMP_VID_JITTER_RESET_ENUM_UNKNOWN				0		
#define cOCTVC1_VSPMP_VID_JITTER_RESET_ENUM_UNDERRUN			1		
#define cOCTVC1_VSPMP_VID_JITTER_RESET_ENUM_OVERRUN				2		
#define cOCTVC1_VSPMP_VID_JITTER_RESET_ENUM_TIMESTAMP_JUMP		3		
#define cOCTVC1_VSPMP_VID_JITTER_RESET_ENUM_FIFO_FULL			4		
#define cOCTVC1_VSPMP_VID_JITTER_RESET_ENUM_TOO_MANY_PACKETS	5		
#define cOCTVC1_VSPMP_VID_JITTER_RESET_ENUM_TOO_MANY_FRAMES		6		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_JITTER_BUFFER_CONFIG

 Members:
	ulJitterMode
		Default:	cOCTVC1_VSPMP_VID_JITTER_MODE_ENUM_ADAPTIVE
 		Jitter buffer mode of operation.
	ulInitialDelayInMs
		Default:	250
 		Initial average delay, in milliseconds, to accumulate incoming packets in the
 		jitter buffer before starting to decode. In adaptive jitter mode, this value is
 		used at the beginning and then changed by the algorithm as per network
 		comportment. In static jitter mode, this value is always used until underrun
 		conditions occur.
	ulAdaptiveJitterMinDelayInMs
		Default:	120
 		In adaptive jitter mode, minimum average delay, in milliseconds, to accumulate
 		incoming packets in the jitter buffer before starting to decode. Based on the
 		observed network delay, the adaptive mode will automatically choose the
 		appropriate average jitter buffer delay which will never be smaller than the
 		value specified in this parameter. This parameter is ignored in static jitter
 		mode.
	ulStaticJitterOverrunBoundaryInMs
		Default:	500
 		In static jitter mode, average delay boundary, in milliseconds, at which the
 		jitter buffer detects an overrun condition and re-adjusts itself to reduce
 		communication delay. This parameter is ignored in adpative jitter mode.
	ulStaticJitterUnderrunBoundaryInMs
		Default:	120
 		In static jitter mode, average delay boundary, in milliseconds, at which the
 		jitter buffer detects an underrun condition and adds an extra average delay
 		(ulStaticJitterUnderrunAdjustmentInMs) to prevent decoder starvation. This
 		parameter is ignored in adpative jitter mode.
	ulStaticJitterUnderrunAdjustmentInMs
		Default:	10
 		In static jitter mode, extra average delay added, in milliseconds, when an
 		underrun condition is encountered. This parameter is ignored in adpative jitter
 		mode.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_VSPMP_VID_JITTER_MODE_ENUM	ulJitterMode;
	tOCT_UINT32							ulInitialDelayInMs;
	tOCT_UINT32							ulAdaptiveJitterMinDelayInMs;
	tOCT_UINT32							ulStaticJitterOverrunBoundaryInMs;
	tOCT_UINT32							ulStaticJitterUnderrunBoundaryInMs;
	tOCT_UINT32							ulStaticJitterUnderrunAdjustmentInMs;

} tOCTVC1_VSPMP_VID_JITTER_BUFFER_CONFIG;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_BITSTREAM_HEADER

 Members:
	ulBitstreamHeaderDataByteSize
		Range:		[0..124]
		Default:	0
 		Number of bytes in the bitstream header data array.
	abyBitstreamHeaderData
 		Byte array containing the bitstream header data.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	ulBitstreamHeaderDataByteSize;
	tOCT_UINT8	abyBitstreamHeaderData[cOCTVC1_VSPMP_VID_MAX_BITSTREAM_HDR_DATA_BYTE_SIZE];

} tOCTVC1_VSPMP_VID_BITSTREAM_HEADER;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_DECODER_MPEG2_CONFIG

 Members:
	ulDeinterlacerEnableFlag
		Default:	cOCT_TRUE
 		When set to cOCT_TRUE, the MPEG-2 deinterlacer is turned ON, when set to
 		cOCT_FALSE (default), the MPEG-2 deinterlacer is turned OFF.
	ulReserved0
		Default:	0
 		Reserved field.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_BOOL32	ulDeinterlacerEnableFlag;
	tOCT_UINT32	ulReserved0;

} tOCTVC1_VSPMP_VID_DECODER_MPEG2_CONFIG;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_DECODER_H263_CONFIG

 Members:
	ulPacketType
		Default:	cOCTVOCNET_PKT_D_TYPE_ENUM_H263_RTP_RFC2429
 		Packet type used for input video data.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVOCNET_PKT_D_TYPE_ENUM	ulPacketType;

} tOCTVC1_VSPMP_VID_DECODER_H263_CONFIG;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_DECODER_MPEG4_CONFIG

 Members:
	ulReserved0
		Default:	1
 		Reserved for future use.
	ulUseDataPartitionedFlag
		Default:	cOCTVC1_DO_NOT_MODIFY
 		cOCT_TRUE: The video stream is encoded with data partitioning.
 		cOCT_FALSE: The video stream is not encoded with data partitioning.
 		cOCTVC1_DO_NOT_MODIFY: If unknown.
	ulUseReversibleVlcFlag
		Default:	cOCTVC1_DO_NOT_MODIFY
 		cOCT_TRUE: The video stream is encoded with reversible VLC.
 		cOCT_FALSE: The video stream is not encoded with reversible VLC.
 		cOCTVC1_DO_NOT_MODIFY: If unknown.
	ulUpdateDecoderWithInputBitstreamHeader
		Default:	cOCT_FALSE
 		When set to cOCT_TRUE, update the decoder with the input bitstream header.
 		Otherwise, when set to cOCT_FALSE (default), do not update the decoder with the
 		input bitstream header.
	BitstreamHeader
 		Bitstream header structure containing the VOS/VO/VOL headers.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32							ulReserved0;
	tOCT_BOOL32							ulUseDataPartitionedFlag;
	tOCT_BOOL32							ulUseReversibleVlcFlag;
	tOCT_BOOL32							ulUpdateDecoderWithInputBitstreamHeader;
	tOCTVC1_VSPMP_VID_BITSTREAM_HEADER	BitstreamHeader;

} tOCTVC1_VSPMP_VID_DECODER_MPEG4_CONFIG;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_DECODER_H264_CONFIG

 Members:
	ulMaxNumRefFrm
		Range:		[1..16]
		Default:	1
 		Maximum number of supported reference frames.
	ulInputBitstreamHeaderFormat
		Default:	cOCTVC1_VSPMP_VID_H264_BITSTREAM_HEADER_FORMAT_ENUM_HEX
 		The input H.264 bistream header format (hexadecimal or base64 string).
	ulOutputBitstreamHeaderFormat
		Default:	cOCTVC1_VSPMP_VID_H264_BITSTREAM_HEADER_FORMAT_ENUM_HEX
 		The output H.264 bistream header format (hexadecimal or base64 string).
	ulUpdateDecoderWithInputBitstreamHeader
		Default:	cOCT_FALSE
 		When set to cOCT_TRUE, update the decoder with the input bitstream header.
 		Otherwise, when set to cOCT_FALSE (default), do not update the decoder with the
 		input bitstream header.
	BitstreamHeader
 		Bitstream header structure containing the SPS/PPS headers.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32											ulMaxNumRefFrm;
	tOCTVC1_VSPMP_VID_H264_BITSTREAM_HEADER_FORMAT_ENUM	ulInputBitstreamHeaderFormat;
	tOCTVC1_VSPMP_VID_H264_BITSTREAM_HEADER_FORMAT_ENUM	ulOutputBitstreamHeaderFormat;
	tOCT_BOOL32											ulUpdateDecoderWithInputBitstreamHeader;
	tOCTVC1_VSPMP_VID_BITSTREAM_HEADER					BitstreamHeader;

} tOCTVC1_VSPMP_VID_DECODER_H264_CONFIG;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_DECODER_RAW_CONFIG

 Members:
	ulPacketType
		Default:	cOCTVOCNET_PKT_D_TYPE_ENUM_RAW_YUV_EXTENDED
 		Packet type used for input video data.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVOCNET_PKT_D_TYPE_ENUM	ulPacketType;

} tOCTVC1_VSPMP_VID_DECODER_RAW_CONFIG;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_DECODER_CONFIG

 Members:
	ulInputFramesPerSecond2x
		Range:		[2..60]
		Default:	30
 		Input frame rate, in frames per second (fps), multiplied by 2 (60 for 30fps, 25
 		for 12.5fps).
	ulInputWidth
		Range:		[16..1920]
		Default:	352
 		Resolution width, in pixels, of the input video data.
	ulInputHeight
		Range:		[16..1088]
		Default:	288
 		Resolution height, in pixels, of the input video data.
	ulMediaCoderType
		Default:	cOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM_MPEG4
	DecoderSpecificConfig.Mpeg4DecoderConfig
	DecoderSpecificConfig.Mpeg2DecoderConfig
	DecoderSpecificConfig.RawDecoderConfig
	DecoderSpecificConfig.H263DecoderConfig
	DecoderSpecificConfig.H264DecoderConfig
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32								ulInputFramesPerSecond2x;
	tOCT_UINT32								ulInputWidth;
	tOCT_UINT32								ulInputHeight;
	tOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM	ulMediaCoderType;
    union
    {
		tOCTVC1_VSPMP_VID_DECODER_MPEG4_CONFIG	Mpeg4DecoderConfig;
		tOCTVC1_VSPMP_VID_DECODER_MPEG2_CONFIG	Mpeg2DecoderConfig;
		tOCTVC1_VSPMP_VID_DECODER_RAW_CONFIG	RawDecoderConfig;
		tOCTVC1_VSPMP_VID_DECODER_H263_CONFIG	H263DecoderConfig;
		tOCTVC1_VSPMP_VID_DECODER_H264_CONFIG	H264DecoderConfig;

    } DecoderSpecificConfig;

} tOCTVC1_VSPMP_VID_DECODER_CONFIG;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_ENCODER_H263_CONFIG

 Members:
	ulPacketType
		Default:	cOCTVOCNET_PKT_D_TYPE_ENUM_H263_RTP_RFC2429
 		Packet type used for output video data.
	ulPacketizeAtGobBoundary
		Default:	cOCT_TRUE
 		When set to cOCT_TRUE (default), packets start at a GOB boundary. Otherwise,
 		when set to cOCT_FALSE, ulMaxVideoPacketSizeInBytes is use to determine the
 		start and end of packets
 		When used with RFC2190, setting to cOCT_TRUE will favor MODE A packets.
 		Otherwise, when set to cOCT_FALSE, one MODE A packet will be followed by MODE B
 		packets for each video image
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVOCNET_PKT_D_TYPE_ENUM	ulPacketType;
	tOCT_BOOL32					ulPacketizeAtGobBoundary;

} tOCTVC1_VSPMP_VID_ENCODER_H263_CONFIG;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_ENCODER_MPEG4_CONFIG

 Members:
	ulCodecLevel
		Default:	cOCTVC1_VSPMP_VID_CODEC_MPEG4_LEVEL_ENUM_AUTOSET
 		Codec level.
	ulReserved0
		Default:	0
 		Reserved for future use.
	ulReserved1
		Default:	0
 		Reserved for future use.
	ulReserved2
		Default:	0
 		Reserved for future use.
	ulReserved3
		Default:	0
 		Reserved for future use.
	BitstreamHeader
 		Bitstream header structure containing the VOS/VO/VOL headers.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_VSPMP_VID_CODEC_MPEG4_LEVEL_ENUM	ulCodecLevel;
	tOCT_UINT32									ulReserved0;
	tOCT_UINT32									ulReserved1;
	tOCT_UINT32									ulReserved2;
	tOCT_UINT32									ulReserved3;
	tOCTVC1_VSPMP_VID_BITSTREAM_HEADER			BitstreamHeader;

} tOCTVC1_VSPMP_VID_ENCODER_MPEG4_CONFIG;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_ENCODER_H264_CONFIG

 Members:
	ulCodecProfileIdc
		Default:	cOCTVC1_VSPMP_VID_CODEC_H264_PROFILE_IDC_ENUM_BASELINE
 		Codec profile identifier code.
	ulCodecLevel
		Default:	cOCTVC1_VSPMP_VID_CODEC_H264_LEVEL_ENUM_AUTOSET
 		Codec level.
	ulUseFragmentedNaluTypeAPacket
		Default:	cOCT_FALSE
 		When set to cOCT_TRUE, use Fragmented NAL Unit type A (FU-A) packet. Otherwise,
 		when set to cOCT_FALSE (default), use Single NAL Unit packet
	ulDeblockingFilterEnableFlag
		Default:	cOCT_FALSE
 		When set to cOCT_TRUE, the H.264 Loop Filter is turned ON, when set to
 		cOCT_FALSE (default), the H.264 Loop Filter is turned OFF.
	ulOutputBitstreamHeaderFormat
		Default:	cOCTVC1_VSPMP_VID_H264_BITSTREAM_HEADER_FORMAT_ENUM_HEX
 		The output H.264 bitstream header format (hexadecimal or base64 string).
	BitstreamHeader
 		Bitstream header structure containing the SPS/PPS headers.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_VSPMP_VID_CODEC_H264_PROFILE_IDC_ENUM		ulCodecProfileIdc;
	tOCTVC1_VSPMP_VID_CODEC_H264_LEVEL_ENUM				ulCodecLevel;
	tOCT_BOOL32											ulUseFragmentedNaluTypeAPacket;
	tOCT_BOOL32											ulDeblockingFilterEnableFlag;
	tOCTVC1_VSPMP_VID_H264_BITSTREAM_HEADER_FORMAT_ENUM	ulOutputBitstreamHeaderFormat;
	tOCTVC1_VSPMP_VID_BITSTREAM_HEADER					BitstreamHeader;

} tOCTVC1_VSPMP_VID_ENCODER_H264_CONFIG;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_ENCODER_RAW_CONFIG

 Members:
	ulPacketType
		Default:	cOCTVOCNET_PKT_D_TYPE_ENUM_RAW_YUV_EXTENDED
 		Packet type used for input video data.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVOCNET_PKT_D_TYPE_ENUM	ulPacketType;

} tOCTVC1_VSPMP_VID_ENCODER_RAW_CONFIG;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_ENCODER_CONFIG

 Members:
	ulOutputWidth
		Default:	352
 		Resolution width, in pixels, of the output video data.
 		Note: If effects are applied on this Termination, the output of the last effect
 		must match this output width resolution. If no effect is applied, the output of
 		the connected source object must match this output width resolution.
	ulOutputHeight
		Default:	288
 		Resolution height, in pixels, of the output video data.
 		Note: If effects are applied on this Termination, the output of the last effect
 		must match this output height resolution. If no effect is applied, the output
 		of the connected source object must match this output height resolution.
	ulOutputFramesPerSecond2x
		Range:		[1..60],cOCTVC1_VSPMP_VID_FRAME_RATE_CONVERSION_PASSTHROUGH
		Default:	30
 		Output frame rate, in frames per second, multiplied by 2 (60 for 30fps, 15 for
 		7.5fps).
 		Note: ulOutputFramesPerSecond2x must be less than or equal to than the incoming
 		video frame rate specified by the member ulInputFramesPerSecond2x of the
 		tOCTVC1_VSPMP_VID_DECODER_CONFIG structure. If ulOutputFramesPerSecond2x is
 		greater than ulInputFramesPerSecond2x, the latter will be the effective output
 		frame rate. If input and output frame rates are different, the termination
 		automatically performs a frame rate conversion.
	ulMaxVideoPacketSizeInBytes
		Default:	1400
 		Maximum size (in bytes) of the encoded video packets, including the data
 		payload header. VocalloNet/RTP, UDP and IP headers size are not included in
 		this size.
	ulEncodingBitRate
		Default:	384000
 		Encoding target bit rate, in bits per second (ex: 64000). If set to zero, a
 		variable bitrate (VBR) is performed (rate controller is disabled) and the
 		ulMinQPAllowed is always used. Note: This value should be lower than the
 		network allocated bandwidth because the network bandwidth includes the
 		IP/UDP/RTP headers which add overhead.
	ulMinQPAllowed
		Default:	cOCTVC1_VSPMP_VID_MIN_QP_AUTOSET
 		Minimum Quantization Parameter (QP) that can be used by the encoder. Must be
 		less than or equal to ulMaxQPAllowed. 1 is best quality.
	ulMaxQPAllowed
		Default:	cOCTVC1_VSPMP_VID_MAX_QP_AUTOSET
 		Maximum Quantization Parameter (QP) that can be used by the encoder. Must be
 		greater than or equal to ulMinQPAllowed. 1 is best quality.
	ulIntraFrameRefresh
		Default:	90
 		Frequency of the Intra-Frame generation (75 = Intra-Frame every 75 frames).
	ulPacketHeaderSize
		Default:	0
 		Packet header size in bytes that the rate controller must take into acount with
 		each packets when evaluating the frame size (by example, a typical IP/UDP/RTP
 		header size is 54 bytes).
	ulIntraRefreshMode
		Default:	cOCTVC1_VSPMP_VID_INTRA_REFRESH_MODE_ENUM_FIXED
 		Intra-refresh mode.
	ulIntraRefreshWithBitstreamConfigHeaderFlag
		Default:	cOCT_TRUE
 		When set to cOCT_TRUE, the bitstream config header (examples: VO/VOS/VOL for
 		Mpeg-4 or SPS/PPS for H.264) will be generated at every intra frame. Otherwise,
 		when set to cOCT_FALSE (default), the bitstream config header will be generated
 		once, at the very first frame.
	ulMediaCoderType
		Default:	cOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM_MPEG4
 		Coding type of the output video data.
	EncoderSpecificConfig.Mpeg4EncoderConfig
	EncoderSpecificConfig.RawEncoderConfig
	EncoderSpecificConfig.H263EncoderConfig
	EncoderSpecificConfig.H264EncoderConfig
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32									ulOutputWidth;
	tOCT_UINT32									ulOutputHeight;
	tOCT_UINT32									ulOutputFramesPerSecond2x;
	tOCT_UINT32									ulMaxVideoPacketSizeInBytes;
	tOCT_UINT32									ulEncodingBitRate;
	tOCT_UINT32									ulMinQPAllowed;
	tOCT_UINT32									ulMaxQPAllowed;
	tOCT_UINT32									ulIntraFrameRefresh;
	tOCT_UINT32									ulPacketHeaderSize;
	tOCTVC1_VSPMP_VID_INTRA_REFRESH_MODE_ENUM	ulIntraRefreshMode;
	tOCT_BOOL32									ulIntraRefreshWithBitstreamConfigHeaderFlag;
	tOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM		ulMediaCoderType;
    union
    {
		tOCTVC1_VSPMP_VID_ENCODER_MPEG4_CONFIG	Mpeg4EncoderConfig;
		tOCTVC1_VSPMP_VID_ENCODER_RAW_CONFIG	RawEncoderConfig;
		tOCTVC1_VSPMP_VID_ENCODER_H263_CONFIG	H263EncoderConfig;
		tOCTVC1_VSPMP_VID_ENCODER_H264_CONFIG	H264EncoderConfig;

    } EncoderSpecificConfig;

} tOCTVC1_VSPMP_VID_ENCODER_CONFIG;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_EFFECT_RESIZER_CONFIG

 Members:
	ulReserved
 		Reserved parameter for future usage.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	ulReserved;

} tOCTVC1_VSPMP_VID_EFFECT_RESIZER_CONFIG;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_EFFECT_LUMA_KEYER_CONFIG

 Members:
	ulLumaKeyThreshold
		Range:		[0..255]
		Default:	254
 		The Luma Key Threshold is used to define the luma pixel value from which the
 		pixels are completely keyed in or opaque.
	ulLumaKeyCutoff
		Range:		[0..255]
		Default:	255
 		The Luma Key Cutoff is used to define the luma pixel value from which the
 		pixels are completely keyed out or transparent.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	ulLumaKeyThreshold;
	tOCT_UINT32	ulLumaKeyCutoff;

} tOCTVC1_VSPMP_VID_EFFECT_LUMA_KEYER_CONFIG;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_EFFECT_CONFIG

 Members:
	ulEffectType
		Default:	cOCTVC1_VSPMP_VID_EFFECT_TYPE_ENUM_NO_EFFECT
 		The effect to apply.
	ulEffectEnabledFlag
 		cOCT_TRUE: The effect is enabled. cOCT_FALSE: The effect is disabled.
	EffectSpecificConfig.EffectLumaKeyerConfig
	EffectSpecificConfig.EffectResizerConfig
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_VSPMP_VID_EFFECT_TYPE_ENUM	ulEffectType;
	tOCT_BOOL32							ulEffectEnabledFlag;
    union
    {
		tOCTVC1_VSPMP_VID_EFFECT_LUMA_KEYER_CONFIG	EffectLumaKeyerConfig;
		tOCTVC1_VSPMP_VID_EFFECT_RESIZER_CONFIG		EffectResizerConfig;

    } EffectSpecificConfig;

} tOCTVC1_VSPMP_VID_EFFECT_CONFIG;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_COLOR

 Members:
	ulColorSpaceType
		Default:	cOCTVC1_VSPMP_VID_COLOR_SPACE_TYPE_ENUM_RGB
 		Video color space used in the color structure.
	ulComp1
		Range:		[0..255]
		Default:	0
 		First color Component. This is the red component when color type is RGB, or the
 		Luminance (Y) component when color type is YUV.
	ulComp2
		Range:		[0..255]
		Default:	0
 		Second color Component. This is the green component when color type is RGB, or
 		the U-Chrominance (U) component when color type is YUV.
	ulComp3
		Range:		[0..255]
		Default:	0
 		Third color Component. This is the blue component when color type is RGB, or
 		the V-Chrominance (V) component when color type is YUV.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_VSPMP_VID_COLOR_SPACE_TYPE_ENUM	ulColorSpaceType;
	tOCT_UINT32								ulComp1;
	tOCT_UINT32								ulComp2;
	tOCT_UINT32								ulComp3;

} tOCTVC1_VSPMP_VID_COLOR;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_BG_LAYER_CONFIG

 Members:
	Color
 		Layer default color.
	hInput
 		Handle of the Graphic Object or RX Term Object to auto-connect to this
 		termination. De-activated connection must be specified with the
 		cOCTVC1_HANDLE_INVALID value. If it's not opened already, it can be connected
 		later with the command cOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_CID. Default color
 		will be used if no hInput object is connected.
	aEffectConfig
 		List of effects to apply to the layer before mixing it. Index 0 is the first
 		effect applied.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_VSPMP_VID_COLOR			Color;
	tOCTVC1_HANDLE					hInput;
	tOCTVC1_VSPMP_VID_EFFECT_CONFIG	aEffectConfig[cOCTVC1_VSPMP_VID_MAX_NUM_EFFECTS];

} tOCTVC1_VSPMP_VID_BG_LAYER_CONFIG;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_LAYER_CONFIG

 Members:
	Color
 		Layer default color.
	hInput
 		Handle of the Graphic Object or RX Term Object to auto-connect to this
 		termination. De-activated connection must be specified with the
 		cOCTVC1_HANDLE_INVALID value. If it's not opened already, it can be connected
 		later with the command cOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_CID. Default color
 		will be used if no hInput object is connected.
	ulDestWidth
		Default:	352
 		Resolution width, in pixels, of the output video data.
 		Note: Destination width must be a multiple of 2 pixels, or a multiple of 16
 		pixels if a resizer effect is used.
 		Note: If effects are applied on this Termination, the output of the last effect
 		must match this output width resolution. If no effect is applied, the output of
 		the connected source object must match this destination width resolution.
	ulDestHeight
		Default:	288
 		Resolution height, in pixels, of the output video data.
 		Note: Destination height must be a multiple of 2 pixels, or a multiple of 16
 		pixels if a resizer effect is used.
 		Note: If effects are applied on this Termination, the output of the last effect
 		must match this output height resolution. If no effect is applied, the output
 		of the connected source object must match this destination height resolution.
	lDestTopLeftPosX
		Default:	0
 		X coordinate of the top left position, in pixels, where the layer will be
 		rendered in the destination.
 		Note: Position coordinate must be a multiple of 2 pixels.
 		Note: The top-left position of the destination image is (0,0) and its
 		bottom-right position is (width, height).
	lDestTopLeftPosY
		Default:	0
 		Y coordinate of the top left position, in pixels, where the layer will be
 		rendered in the destination.
 		Note: Position coordinate must be a multiple of 2 pixels.
 		Note: The top-left position of the destination image is (0,0) and its
 		bottom-right position is (width, height).
	ulLayerOpacity
		Range:		[0..1024]
		Default:	1024
 		Opacity Level between 0 and 1024. Opacity level at 0 means that the layer will
 		be fully transparent. Opacity level at 1024 means that the layer will be fully
 		opaque. Intermediate values between 0 and 1024 will make the layer to be
 		translucide.
	ulDisplayLayerFlag
		Default:	cOCT_TRUE
 		cOCT_TRUE: The video layer is displayed.
 		cOCT_FALSE: The video layer is not displayed.
 		cOCTVC1_DO_NOT_MODIFY: If unknown.
	aEffectConfig
 		List of effects to apply to the layer before mixing it. Index 0 is the first
 		effect applied.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_VSPMP_VID_COLOR			Color;
	tOCTVC1_HANDLE					hInput;
	tOCT_UINT32						ulDestWidth;
	tOCT_UINT32						ulDestHeight;
	tOCT_INT32						lDestTopLeftPosX;
	tOCT_INT32						lDestTopLeftPosY;
	tOCT_UINT32						ulLayerOpacity;
	tOCT_BOOL32						ulDisplayLayerFlag;
	tOCTVC1_VSPMP_VID_EFFECT_CONFIG	aEffectConfig[cOCTVC1_VSPMP_VID_MAX_NUM_EFFECTS];

} tOCTVC1_VSPMP_VID_LAYER_CONFIG;

/*****************************  METHODS  *************************************/
/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TX_TERM_OPEN_CMD
 		This command opens an Video Tx Termination Logical Object.

 Members:
	Header
 		OCTVC1 Message Header
	hVspMgrProcess
		Default:	1
 		Handle of the VSP Manager process.
	ulEventMask
 		Bit field that contains the list of API events that can be generated by this
 		termination.
	ulDebugFwdEventMask
 		Bit field that contains the list of API events that can be generated by this
 		termination. Those events will be forwarded by the
 		OCTVC1_MAIN_MSG_DEBUG_FORWARD object.
	ulUserEventId
 		User-specified value that is included in the events packets generated by this
 		termination.
	hAutoConnectTerm
 		Video Termination object handle to connect to this termination. De-activated
 		connection must be specified with the cOCTVC1_HANDLE_INVALID value. If it's not
 		opened already, it can be connected later with the command
 		cOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_CID.
	hDestObj
 		Destination object handle inserted in packets output on media port 1. If the
 		destination object is unknown at the time this command is issued, this
 		parameter must be set to cOCTVC1_HANDLE_INVALID. The destination information
 		can later be specified using command cOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_DEST_CID.
	ulDestObjPort
 		Destination Logical Object port inserted in packets output on media port 1.
 		This field is ignored when hDestObj is set to cOCTVC1_HANDLE_INVALID.
	ulDestObjFifoId
		Default:	cOCTVC1_FIFO_ID_INVALID
 		Destination FIFO ID inserted in packets sent on media port 1. This field is
 		ignored when hDestObj is set to cOCTVC1_HANDLE_INVALID.
	hEventDestObj
 		Handle of the destination Logical Object to which event packets will be sent.
 		If the destination object is not known at the time this command is issued, this
 		parameter must be set to cOCTVC1_HANDLE_INVALID. The destination information
 		can always be specified using the cOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_DEST_CID
 		command.
	ulEventDestObjPort
 		Input Packet Port on the destination Logical Object. This field is ignored when
 		hEventDestObj is set to cOCTVC1_HANDLE_INVALID.
	ulEventDestObjFifoId
		Default:	cOCTVC1_FIFO_ID_INVALID
 		FIFO ID from which from the destination Logical Object receives packets. This
 		field is ignored when hEventDestObj is set to cOCTVC1_HANDLE_INVALID.
	EncoderConfig
 		Structure describing the encoder configuration.
	aEffectConfig
 		List of effects to apply after the decoding. Index 0 is the first effect
 		applied.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCT_UINT32							hVspMgrProcess;
	tOCTVC1_VSPMP_VID_EVT_MASK			ulEventMask;
	tOCTVC1_VSPMP_VID_EVT_MASK			ulDebugFwdEventMask;
	tOCT_UINT32							ulUserEventId;
	tOCTVC1_HANDLE						hAutoConnectTerm;
	tOCTVC1_HANDLE						hDestObj;
	tOCT_UINT32							ulDestObjPort;
	tOCT_UINT32							ulDestObjFifoId;
	tOCTVC1_HANDLE						hEventDestObj;
	tOCT_UINT32							ulEventDestObjPort;
	tOCT_UINT32							ulEventDestObjFifoId;
	tOCTVC1_VSPMP_VID_ENCODER_CONFIG	EncoderConfig;
	tOCTVC1_VSPMP_VID_EFFECT_CONFIG		aEffectConfig[cOCTVC1_VSPMP_VID_MAX_NUM_EFFECTS];

} tOCTVC1_VSPMP_VID_MSG_TX_TERM_OPEN_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TX_TERM_OPEN_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the newly created Video Termination Logical Object.
	ulFifoId
 		FIFO ID from which the termination receives packets.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;
	tOCT_UINT32			ulFifoId;

} tOCTVC1_VSPMP_VID_MSG_TX_TERM_OPEN_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_CMD
 		This command closes a Video Termination.
 		The termination is automatically disconnected if this command is received while
 		the termination is connected.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the newly created Video Termination Logical Object.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the newly created Video Termination Logical Object.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_CMD
 		This command connects two Video Termination Logical Objects.

 Members:
	Header
 		OCTVC1 Message Header
	ulForceFlag
 		Behavior of the command when one or both terminations are already connected.
 		cOCT_TRUE: The connected terminations are disconnected and a connection is
 		established between the terminations specified in the command.
 		cOCT_FALSE: The command is rejected if one of the terminations is already
 		connected.
	hSourceTerm
 		Handle of the Video Termination to connect as the source.
	hDestinationTerm
 		Handle of the Video Termination to connect as the destination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_BOOL32			ulForceFlag;
	tOCTVC1_HANDLE		hSourceTerm;
	tOCTVC1_HANDLE		hDestinationTerm;

} tOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hSourceTerm
 		Handle of the Video Termination to connect as the source.
	hDestinationTerm
 		Handle of the Video Termination to connect as the destination.
	aSourceTermPrevConnInfo
 		Connection information about the source termination before the command was
 		received.
	DestinationTermPrevConnInfo
 		Connection information about the destination termination before the command was
 		received.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_HANDLE						hSourceTerm;
	tOCTVC1_HANDLE						hDestinationTerm;
	tOCTVC1_VSPMP_VID_TERM_CNCT_INFO	aSourceTermPrevConnInfo[cOCTVC1_VSPMP_VID_MAX_NUM_OUTGOING_CONNECTIONS];
	tOCTVC1_VSPMP_VID_TERM_CNCT_INFO	DestinationTermPrevConnInfo;

} tOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TERM_DISCONNECT_CMD
 		This command connects two Video Termination Logical Objects.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the Video Termination to disconnect.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VID_MSG_TERM_DISCONNECT_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TERM_DISCONNECT_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the disconnected Video Termination.
	aPrevConnInfo
 		Connection information about the termination before the command was received.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_HANDLE						hTerm;
	tOCTVC1_VSPMP_VID_TERM_CNCT_INFO	aPrevConnInfo[cOCTVC1_VSPMP_VID_MAX_NUM_OUTGOING_CONNECTIONS];

} tOCTVC1_VSPMP_VID_MSG_TERM_DISCONNECT_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_CMD
 		This command modifies the values of an Video Rx Termination Logical Object.
 		Parameters that do not need to be modified must be set to cOCTVC1_DO_NOT_MODIFY.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the VSP Termination that sent the event.
	ulEventMask
		Default:	cOCTVC1_DO_NOT_MODIFY
 		Bit field that contains the list of API events that can be generated by this
 		termination.
	ulDebugFwdEventMask
		Default:	cOCTVC1_DO_NOT_MODIFY
 		Bit field that contains the list of API events that can be generated by this
 		termination. Those events will be forwarded by the
 		OCTVC1_MAIN_MSG_DEBUG_FORWARD object.
	ulUserEventId
 		User-specified value that is included in the events packets generated by this
 		termination.
	ulJitterBufferConfigModifyFlag
 		cOCT_TRUE: Modify the termination settings with the JitterBufferConfig
 		structure's parameters new values.
 		cOCT_FALSE: Do not modify the termination settings.
	JitterBufferConfig
 		Structure describing the Jitter Buffer configuration.
	ulDecoderConfigModifyFlag
 		cOCT_TRUE: Modify the termination settings with the DecoderConfig structure's
 		parameters new values.
 		cOCT_FALSE: Do not modify the termination settings.
	DecoderConfig
 		Structure describing the decoder configuration.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER						Header;
	tOCTVC1_HANDLE							hTerm;
	tOCTVC1_VSPMP_VID_EVT_MASK				ulEventMask;
	tOCTVC1_VSPMP_VID_EVT_MASK				ulDebugFwdEventMask;
	tOCT_UINT32								ulUserEventId;
	tOCT_BOOL32								ulJitterBufferConfigModifyFlag;
	tOCTVC1_VSPMP_VID_JITTER_BUFFER_CONFIG	JitterBufferConfig;
	tOCT_BOOL32								ulDecoderConfigModifyFlag;
	tOCTVC1_VSPMP_VID_DECODER_CONFIG		DecoderConfig;

} tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the VSP Termination that sent the event.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TX_TERM_MODIFY_CMD
 		This command modifies the values of an Video Tx Termination Logical Object.
 		Parameters that do not need to be modified must be set to cOCTVC1_DO_NOT_MODIFY.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the VSP Termination that sent the event.
	ulEventMask
		Default:	cOCTVC1_DO_NOT_MODIFY
 		Bit field that contains the list of API events that can be generated by this
 		termination.
	ulDebugFwdEventMask
		Default:	cOCTVC1_DO_NOT_MODIFY
 		Bit field that contains the list of API events that can be generated by this
 		termination. Those events will be forwarded by the
 		OCTVC1_MAIN_MSG_DEBUG_FORWARD object.
	ulUserEventId
 		User-specified value that is included in the events packets generated by this
 		termination.
	ulForceIntraFrameFlag
		Default:	cOCTVC1_DO_NOT_MODIFY
 		cOCT_TRUE: The next frame must be encoded as an Intra-Frame.
 		cOCT_FALSE: Do not force an Intra-Frame.
	ulForceBitstreamConfigHeader
		Default:	cOCTVC1_DO_NOT_MODIFY
 		cOCT_TRUE: Bitstream config header (example: VO/VOS/VOL for Mpeg-4 or SPS/PPS
 		for H.264) will be generated at the next frame.
 		cOCT_FALSE: Do not force the generation of bitstream config header.
	ulEncoderConfigModifyFlag
 		cOCT_TRUE: Modify the termination settings with the EncoderConfig structure's
 		parameters new values.
 		cOCT_FALSE: Do not modify the termination settings.
	EncoderConfig
 		Structure describing the encoder configuration.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_HANDLE						hTerm;
	tOCTVC1_VSPMP_VID_EVT_MASK			ulEventMask;
	tOCTVC1_VSPMP_VID_EVT_MASK			ulDebugFwdEventMask;
	tOCT_UINT32							ulUserEventId;
	tOCT_BOOL32							ulForceIntraFrameFlag;
	tOCT_BOOL32							ulForceBitstreamConfigHeader;
	tOCT_BOOL32							ulEncoderConfigModifyFlag;
	tOCTVC1_VSPMP_VID_ENCODER_CONFIG	EncoderConfig;

} tOCTVC1_VSPMP_VID_MSG_TX_TERM_MODIFY_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TX_TERM_MODIFY_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the VSP Termination that sent the event.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VID_MSG_TX_TERM_MODIFY_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_EVT_CMD
 		This command modifies the event parameters of a Video Termination Logical
 		Object.
 		Event parameters can be sent upon detection of errors or particular situation.
 		This command allows the user to specify which events are returned and which are
 		masked by the device.
 		This can be useful for both in-system monitoring and debugging.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the VSP Termination.
	ulUserEventId
		Default:	cOCTVC1_DO_NOT_MODIFY
 		User-specified value that is included in the events packets generated by this
 		termination.
	ulEventMask
		Default:	cOCTVC1_DO_NOT_MODIFY
	ulDebugFwdEventMask
		Default:	cOCTVC1_DO_NOT_MODIFY
 		Bit field that contains the list of API events that can be generated by this
 		termination. Those events will be forwarded by the
 		OCTVC1_MAIN_MSG_DEBUG_FORWARD object.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_HANDLE				hTerm;
	tOCT_UINT32					ulUserEventId;
	tOCTVC1_VSPMP_VID_EVT_MASK	ulEventMask;
	tOCTVC1_VSPMP_VID_EVT_MASK	ulDebugFwdEventMask;

} tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_EVT_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_EVT_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the VSP Termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_EVT_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_CMD
 		This command retrieves the configuration settings of an Video Rx Termination
 		Logical Object.

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;

} tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulFifoId
 		FIFO ID from which the termination receives packets.
	hVspMgrProcess
 		Handle of the VSP Manager process.
	hGroupTerm
 		Handle of the termination group (RXTX_TERM) that this Rx termination belongs
 		to. The value is cOCTVC1_HANDLE_INVALID if this Rx termination has not been
 		grouped (using the tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_GROUP_CID command).
	ulUserEventId
 		User-specified value that is included in the events packets generated by this
 		termination.
	ulEventMask
 		Bit field that contains the list of API events that can be generated by this
 		termination.
	ulDebugFwdEventMask
 		Bit field that contains the list of API events that can be generated by this
 		termination. Those events will be forwarded by the
 		OCTVC1_MAIN_MSG_DEBUG_FORWARD object.
	ulProcessingMode
 		Scheduling mode for processing input packets.
	aConnInfo
 		Structure giving the connection information.
	JitterBufferConfig
 		Structure describing the Jitter Buffer configuration.
	DecoderConfig
 		Structure describing the decoder configuration.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER							Header;
	tOCTVC1_CURSOR_HANDLE_GET					ObjectGet;
	tOCT_UINT32									ulFifoId;
	tOCT_UINT32									hVspMgrProcess;
	tOCTVC1_HANDLE								hGroupTerm;
	tOCT_UINT32									ulUserEventId;
	tOCTVC1_VSPMP_VID_EVT_MASK					ulEventMask;
	tOCTVC1_VSPMP_VID_EVT_MASK					ulDebugFwdEventMask;
	tOCTVC1_VSPMP_VID_TERM_PROCESSING_MODE_ENUM	ulProcessingMode;
	tOCTVC1_VSPMP_VID_TERM_CNCT_INFO			aConnInfo[cOCTVC1_VSPMP_VID_MAX_NUM_OUTGOING_CONNECTIONS];
	tOCTVC1_VSPMP_VID_JITTER_BUFFER_CONFIG		JitterBufferConfig;
	tOCTVC1_VSPMP_VID_DECODER_CONFIG			DecoderConfig;

} tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TX_TERM_INFO_CMD
 		This command retrieves the configuration settings of an Video Tx Termination
 		Logical Object.

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;

} tOCTVC1_VSPMP_VID_MSG_TX_TERM_INFO_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TX_TERM_INFO_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	hVspMgrProcess
 		Handle of the VSP Manager process.
	hGroupTerm
 		Handle of the termination group (RXTX_TERM) that this Tx termination belongs
 		to. The value is cOCTVC1_HANDLE_INVALID if this Tx termination has not been
 		grouped (using the tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_GROUP_CID command).
	hDestObj
 		Destination object handle (handle inserted in packet ouputed on port )
	ulDestObjPort
 		Destination object port (logical object port inserted in packet ouputed on port
 		1)
	ulDestObjFifoId
		Default:	cOCTVC1_FIFO_ID_INVALID
 		Destination Fifo ID (Fifo ID inserted in packet sent on port 1)
	ulEventMask
 		Bit field that contains the list of API events that can be generated by this
 		termination.
	ulDebugFwdEventMask
 		Bit field that contains the list of API events that can be generated by this
 		termination. Those events will be forwarded by the
 		OCTVC1_MAIN_MSG_DEBUG_FORWARD object.
	ulUserEventId
 		User-specified value that is included in the events packets generated by this
 		termination.
	ConnInfo
 		Structure giving the connection information.
	EncoderConfig
 		Structure describing the encoder configuration.
	aEffectConfig
 		List of effects to apply after the decoding. Index 0 is the first effect
 		applied.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_CURSOR_HANDLE_GET			ObjectGet;
	tOCT_UINT32							hVspMgrProcess;
	tOCTVC1_HANDLE						hGroupTerm;
	tOCTVC1_HANDLE						hDestObj;
	tOCT_UINT32							ulDestObjPort;
	tOCT_UINT32							ulDestObjFifoId;
	tOCTVC1_VSPMP_VID_EVT_MASK			ulEventMask;
	tOCTVC1_VSPMP_VID_EVT_MASK			ulDebugFwdEventMask;
	tOCT_UINT32							ulUserEventId;
	tOCTVC1_VSPMP_VID_TERM_CNCT_INFO	ConnInfo;
	tOCTVC1_VSPMP_VID_ENCODER_CONFIG	EncoderConfig;
	tOCTVC1_VSPMP_VID_EFFECT_CONFIG		aEffectConfig[cOCTVC1_VSPMP_VID_MAX_NUM_EFFECTS];

} tOCTVC1_VSPMP_VID_MSG_TX_TERM_INFO_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RX_TERM_STATS_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulResetStatsFlag
 		Whether or not to reset the statistics counters to zero after the current
 		values are returned. cOCT_TRUE: resets the statistics counters to zero after
 		the current values are returned. cOCT_FALSE: returns the current values but
 		does not reset the statistics counters.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;
	tOCT_BOOL32					ulResetStatsFlag;

} tOCTVC1_VSPMP_VID_MSG_RX_TERM_STATS_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RX_TERM_STATS_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulInFrameCnt
 		Number of video frames received from the packet network.
	ulInPacketCnt
 		Number of packets received from the packet network.
	ulInByteCnt
 		Number of bytes received from the packet network.
	ulFrameConcealedCnt
 		Number of video frames that has been concealed by the decoder because of errors
 		in packets or packet lost.
	ulFrameDropCnt
 		Number of Frame dropped for dejittering purposes or dropped from a FIFO
 		overflow.
	ulFrameLateCnt
 		Number of Frame dropped because it arrives too late to be decoded.
	ulPacketLostCnt
 		Number of packets detected to be lost in the network.
	ulPacketDropCnt
 		Number of packets dropped for dejittering purposes or dropped from a FIFO
 		overflow.
	ulPacketLateCnt
 		Number of packets dropped because it arrives too late to be decoded.
	ulProcessingErrorCnt
 		Processing error count. Processing ends when a processing error occurs, no
 		image will be produced.
	ulLastProcessingError
 		Last processing error that occured on this termination.
	ulFifoOverflowCnt
 		Number of fifo overflows that occured on this rx termination.
	ulDestBusyCnt
 		Number of fifo overflows or jitter buffer resets that occured because the
 		destination object has not completed its processing on time.
	ulCurrentInputWidth
 		Current Resolution width, in pixels, of the input video data.
	ulCurrentInputHeight
 		Current Resolution height, in pixels, of the input video data.
	ulCurrentInputNumRefFrm
 		Current number of reference frames of the input video data.
	ulDecoderFrameRate2X
 		Current decoder frame rate (average over the last 32 received frames),
 		multiplied by 2.
	ulMaxDecoderFrameRate2X
 		Maximum average decoder frame rate, multiplied by 2.
	ulDecoderBitRate
 		Current decoder bit rate (average over the last 64 received frames).
	ulMaxDecoderBitRate
 		Maximum average decoder bit rate.
	ulFrameProcessingDurationUs
 		The average decoding duration for a single frame.
	ulMaxFrameProcessingDurationUs
 		The Maximum decoding duration for a single frame.
	ulMaxConsecutiveNonRealTimeFrame
 		Maximum number of consecutive frame for which the processing was not real time.
	ulNonRealTimeFrameCnt
 		Number of frame for which the processing was not real time.
	ulAccExceedingDelayMs
 		Accumulation of non real time delay in ms
	ulMaxAccExceedingDelayMs
 		Maximum accumulated exceeding delay reached in ms
	ulLastProcStartTimestamp
 		The value of system timestamp (8khz) last time this terminaison have been
 		processed..
	ulJitterResetCnt
 		Number of jitter buffer resets that occured on this rx termination.
	ulLastJitterResetCause
 		The casue of the last jitter buffer reset on this rx termination.
	ulJitterCurrentDelay
 		Current delay in the jitter buffer.
	ulJitterLevelInPackets
 		Number of packets contain in the jitter buffer.
	ulJitterLevelInFrames
 		Number of frames contain in the jitter buffer.
	ulJitterLevelInBytes
 		Number of bytes contain in the jitter buffer.
	ulJitterUnderrunSlipCnt
 		Number of underruns detected by the jitter buffer.
	ulJitterOverrunSlipCnt
 		Number of overruns detected by the jitter buffer.
	ulJitterFrameRateSlipCnt
 		Number of frame rate slips detected by the jitter buffer.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_CURSOR_HANDLE_GET			ObjectGet;
	tOCT_UINT32							ulInFrameCnt;
	tOCT_UINT32							ulInPacketCnt;
	tOCT_UINT32							ulInByteCnt;
	tOCT_UINT32							ulFrameConcealedCnt;
	tOCT_UINT32							ulFrameDropCnt;
	tOCT_UINT32							ulFrameLateCnt;
	tOCT_UINT32							ulPacketLostCnt;
	tOCT_UINT32							ulPacketDropCnt;
	tOCT_UINT32							ulPacketLateCnt;
	tOCT_UINT32							ulProcessingErrorCnt;
	tOCTVC1_VSPMP_VID_ERR_ENUM			ulLastProcessingError;
	tOCT_UINT32							ulFifoOverflowCnt;
	tOCT_UINT32							ulDestBusyCnt;
	tOCT_UINT32							ulCurrentInputWidth;
	tOCT_UINT32							ulCurrentInputHeight;
	tOCT_UINT32							ulCurrentInputNumRefFrm;
	tOCT_UINT32							ulDecoderFrameRate2X;
	tOCT_UINT32							ulMaxDecoderFrameRate2X;
	tOCT_UINT32							ulDecoderBitRate;
	tOCT_UINT32							ulMaxDecoderBitRate;
	tOCT_UINT32							ulFrameProcessingDurationUs;
	tOCT_UINT32							ulMaxFrameProcessingDurationUs;
	tOCT_UINT32							ulMaxConsecutiveNonRealTimeFrame;
	tOCT_UINT32							ulNonRealTimeFrameCnt;
	tOCT_UINT32							ulAccExceedingDelayMs;
	tOCT_UINT32							ulMaxAccExceedingDelayMs;
	tOCT_UINT32							ulLastProcStartTimestamp;
	tOCT_UINT32							ulJitterResetCnt;
	tOCTVC1_VSPMP_VID_JITTER_RESET_ENUM	ulLastJitterResetCause;
	tOCT_UINT32							ulJitterCurrentDelay;
	tOCT_UINT32							ulJitterLevelInPackets;
	tOCT_UINT32							ulJitterLevelInFrames;
	tOCT_UINT32							ulJitterLevelInBytes;
	tOCT_UINT32							ulJitterUnderrunSlipCnt;
	tOCT_UINT32							ulJitterOverrunSlipCnt;
	tOCT_UINT32							ulJitterFrameRateSlipCnt;

} tOCTVC1_VSPMP_VID_MSG_RX_TERM_STATS_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TX_TERM_STATS_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulResetStatsFlag
 		Whether or not to reset the statistics counters to zero after the current
 		values are returned. cOCT_TRUE: resets the statistics counters to zero after
 		the current values are returned. cOCT_FALSE: returns the current values but
 		does not reset the statistics counters.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;
	tOCT_BOOL32					ulResetStatsFlag;

} tOCTVC1_VSPMP_VID_MSG_TX_TERM_STATS_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TX_TERM_STATS_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulOutFrameCnt
 		Number of video frames sent to the packet network.
	ulOutPacketCnt
 		Number of packets sent to the packet network.
	ulOutByteCnt
 		Number of payload bytes sent to the packet network.
	ulEncoderFrameRate2X
 		Current encoder frame rate (average over the last 32 sent frames), multiplied
 		by 2.
	ulMaxEncoderFrameRate2X
 		Maximum average encoder frame rate, multiplied by 2.
	ulEncoderBitRate
 		Current encoder bit rate (average over the last 64 sent frames).
	ulMaxEncoderBitRate
 		Maximum average encoder bit rate.
	ulProcessingErrorCnt
 		Processing error count. Processing ends when a processing error occurs, no
 		image will be produced.
	ulLastProcessingError
 		Last processing error that occured on this termination.
	ulFrameProcessingDurationUs
 		The average encoding duration for a single frame.
	ulMaxFrameProcessingDurationUs
 		The Maximum encoding duration for a single frame.
	ulMaxConsecutiveNonRealTimeFrame
 		Maximum number of consecutive frame for which the processing was not real time.
	ulNonRealTimeFrameCnt
 		Number of frame for which the processing was not real time.
	ulAccExceedingDelayMs
 		Accumulation of non real time delay in ms
	ulMaxAccExceedingDelayMs
 		Maximum accumulated exceeding delay reached in ms
	ulLastProcStartTimestamp
 		The value of system timestamp (8khz) last time this terminaison have been
 		processed..
	ulBitRateCtrlFrameDropCnt
 		Number of frames dropped for bit rate control.
	ulFrmRateConvFrameDropCnt
 		Number of frames dropped for frame rate control.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;
	tOCT_UINT32					ulOutFrameCnt;
	tOCT_UINT32					ulOutPacketCnt;
	tOCT_UINT32					ulOutByteCnt;
	tOCT_UINT32					ulEncoderFrameRate2X;
	tOCT_UINT32					ulMaxEncoderFrameRate2X;
	tOCT_UINT32					ulEncoderBitRate;
	tOCT_UINT32					ulMaxEncoderBitRate;
	tOCT_UINT32					ulProcessingErrorCnt;
	tOCTVC1_VSPMP_VID_ERR_ENUM	ulLastProcessingError;
	tOCT_UINT32					ulFrameProcessingDurationUs;
	tOCT_UINT32					ulMaxFrameProcessingDurationUs;
	tOCT_UINT32					ulMaxConsecutiveNonRealTimeFrame;
	tOCT_UINT32					ulNonRealTimeFrameCnt;
	tOCT_UINT32					ulAccExceedingDelayMs;
	tOCT_UINT32					ulMaxAccExceedingDelayMs;
	tOCT_UINT32					ulLastProcStartTimestamp;
	tOCT_UINT32					ulBitRateCtrlFrameDropCnt;
	tOCT_UINT32					ulFrmRateConvFrameDropCnt;

} tOCTVC1_VSPMP_VID_MSG_TX_TERM_STATS_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_DEST_CMD
 		This command sets the destination parameters of one of the Output Packet Ports
 		of the specified Video Termination Logical Object.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the Video Termination.
	ulTermPort
		Default:	1
 		Packet port on which the destination information must be applied.
	hDestObj
 		Object handle inserted in packets output on the event port.
 		cOCTVC1_HANDLE_INVALID: invalidates the destination information and disables
 		transmission on this port.
	ulDestObjPort
 		Logical Object port inserted in packets output on the event port. This
 		parameter is ignored when hDestObj is set to cOCTVC1_HANDLE_INVALID.
	ulDestObjFifoId
		Default:	cOCTVC1_FIFO_ID_INVALID
 		FIFO ID inserted in packets output on the event port. This parameter is ignored
 		when hEventDestObj is set to cOCTVC1_HANDLE_INVALID.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;
	tOCT_UINT32			ulTermPort;
	tOCTVC1_HANDLE		hDestObj;
	tOCT_UINT32			ulDestObjPort;
	tOCT_UINT32			ulDestObjFifoId;

} tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_DEST_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_DEST_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the Video Termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_DEST_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_LIST_CMD
 		List all opened voice terminations

 Members:
	Header
 		OCTVC1 Message Header
	ObjectCursor
 		Object Cursor.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectCursor;

} tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_LIST_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_LIST_RSP

 Members:
	Header
	ObjectCursor
 		Object Cursor.
	ObjectList
 		List of opened voice terminations.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectCursor;
	tOCTVC1_LIST_HANDLE_GET		ObjectList;

} tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_LIST_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RX_TERM_LIST_CMD
 		List all opened voice terminations

 Members:
	Header
 		OCTVC1 Message Header
	ObjectCursor
 		Object Cursor.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectCursor;

} tOCTVC1_VSPMP_VID_MSG_RX_TERM_LIST_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RX_TERM_LIST_RSP

 Members:
	Header
	ObjectCursor
 		Object Cursor.
	ObjectList
 		List of opened voice terminations.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectCursor;
	tOCTVC1_LIST_HANDLE_GET		ObjectList;

} tOCTVC1_VSPMP_VID_MSG_RX_TERM_LIST_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_MODE_CMD
 		This command modifies the streaming mode of a Video Termination Logical Object.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the Video Termination.
	ulMode
		Default:	cOCTVC1_DO_NOT_MODIFY
 		Media stream muting mode on the Termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCTVC1_HANDLE					hTerm;
	tOCTVC1_VSPMP_TERM_MODE_ENUM	ulMode;

} tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_MODE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_MODE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the Video Termination created.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_MODE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TX_TERM_LIST_CMD
 		List all opened voice terminations

 Members:
	Header
 		OCTVC1 Message Header
	ObjectCursor
 		Object Cursor.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectCursor;

} tOCTVC1_VSPMP_VID_MSG_TX_TERM_LIST_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_TX_TERM_LIST_RSP

 Members:
	Header
	ObjectCursor
 		Object Cursor.
	ObjectList
 		List of opened voice terminations.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectCursor;
	tOCTVC1_LIST_HANDLE_GET		ObjectList;

} tOCTVC1_VSPMP_VID_MSG_TX_TERM_LIST_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_TEST_CMD
 		This command modifies some test values of an Video Rx Termination Logical
 		Object. This command should be used for test/demo purposes only.
 		Parameters that do not need to be modified must be set to cOCTVC1_DO_NOT_MODIFY.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the VSP Termination to modify.
	ulPacketLossConcealmentMode
		Default:	cOCTVC1_DO_NOT_MODIFY
 		Video image concealment technique to use in case of packet loss.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER									Header;
	tOCTVC1_HANDLE										hTerm;
	tOCTVC1_VSPMP_VID_PACKET_LOSS_CONCEALMENT_MODE_ENUM	ulPacketLossConcealmentMode;

} tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_TEST_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_TEST_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the VSP Termination that sent the event.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_TEST_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_TEST_CMD
 		This command retrieves the test configuration settings of an Video Rx
 		Termination Logical Object.

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;

} tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_TEST_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_TEST_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulPacketLossConcealmentMode
 		Video image concealment technique to use in case of packet loss.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER									Header;
	tOCTVC1_CURSOR_HANDLE_GET							ObjectGet;
	tOCTVC1_VSPMP_VID_PACKET_LOSS_CONCEALMENT_MODE_ENUM	ulPacketLossConcealmentMode;

} tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_TEST_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_CMD
 		This command retrieves the configuration settings of a Video Mixer Termination
 		Logical Object.

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;

} tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	hVspMgrProcess
 		Handle of the VSP Manager process.
	ulEventMask
 		Bit field that contains the list of API events that can be generated by this
 		termination.
	ulDebugFwdEventMask
 		Bit field that contains the list of API events that can be generated by this
 		termination. Those events will be forwarded by the
 		OCTVC1_MAIN_MSG_DEBUG_FORWARD object.
	ulUserEventId
 		User-specified value that is included in the events packets generated by this
 		termination.
	aOutputConnInfo
 		Structure giving the output connection information.
	ulOutputWidth
		Default:	352
 		Resolution width, in pixels, of the output video data.
	ulOutputHeight
		Default:	288
 		Resolution height, in pixels, of the output video data.
	ulFrameRateSyncMask
 		Bit field that contains the list of the layers that on which the mixer
 		synchoronizes its output frame rate.
	BgLayerConfig
 		Structure describing the background layer configuration.
	aulDisplayOrder
 		Display Order composed of an array of ulLayerId. The first entry
 		(aulDisplayOrder[0]) is the first rendered layer, each following entry is
 		rendered on top of the last.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER							Header;
	tOCTVC1_CURSOR_HANDLE_GET					ObjectGet;
	tOCT_UINT32									hVspMgrProcess;
	tOCTVC1_VSPMP_VID_EVT_MASK					ulEventMask;
	tOCTVC1_VSPMP_VID_EVT_MASK					ulDebugFwdEventMask;
	tOCT_UINT32									ulUserEventId;
	tOCTVC1_VSPMP_VID_TERM_CNCT_INFO			aOutputConnInfo[cOCTVC1_VSPMP_VID_MAX_NUM_OUTGOING_CONNECTIONS];
	tOCT_UINT32									ulOutputWidth;
	tOCT_UINT32									ulOutputHeight;
	tOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK	ulFrameRateSyncMask;
	tOCTVC1_VSPMP_VID_BG_LAYER_CONFIG			BgLayerConfig;
	tOCT_UINT32									aulDisplayOrder[cOCTVC1_VSPMP_VID_MAX_NUM_FG_LAYERS];

} tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_CMD
 		This command modifies the values of an Video Mixer Termination Logical Object.
 		Parameters that do not need to be modified must be set to cOCTVC1_DO_NOT_MODIFY.

 Members:
	Header
 		OCTVC1 Message Header
	hMixer
 		Handle of the VSP Mixer Termination to modify.
	ulEventMask
		Default:	cOCTVC1_DO_NOT_MODIFY
 		Bit field that contains the list of API events that can be generated by this
 		termination.
	ulDebugFwdEventMask
		Default:	cOCTVC1_DO_NOT_MODIFY
 		Bit field that contains the list of API events that can be generated by this
 		termination. Those events will be forwarded by the
 		OCTVC1_MAIN_MSG_DEBUG_FORWARD object.
	ulUserEventId
		Default:	cOCTVC1_DO_NOT_MODIFY
 		User-specified value that is included in the events packets generated by this
 		termination.
	ulFrameRateSyncMask
		Default:	cOCTVC1_DO_NOT_MODIFY
 		Bit field that contains the list of the layers that on which the mixer
 		synchronizes its output frame rate.
	ulForceMixerUpdateFlag
		Default:	cOCT_FALSE
 		When set to cOCT_TRUE, the mixer will at least produce one frame after the
 		command is processed.
	ulBgLayerConfigModifyFlag
 		cOCT_TRUE: Modify the termination settings with the BgLayerConfig structure's
 		parameters new values.
 		cOCT_FALSE: Do not modify the termination settings.
	BgLayerConfig
 		Structure describing the background layer configuration.
	aulDisplayOrder
 		Display Order composed of an array of ulLayerId. The first entry
 		(aulDisplayOrder[0]) is the first rendered layer, each following entry is
 		rendered on top of the last.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER							Header;
	tOCTVC1_HANDLE								hMixer;
	tOCTVC1_VSPMP_VID_EVT_MASK					ulEventMask;
	tOCTVC1_VSPMP_VID_EVT_MASK					ulDebugFwdEventMask;
	tOCT_UINT32									ulUserEventId;
	tOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK	ulFrameRateSyncMask;
	tOCT_BOOL32									ulForceMixerUpdateFlag;
	tOCT_BOOL32									ulBgLayerConfigModifyFlag;
	tOCTVC1_VSPMP_VID_BG_LAYER_CONFIG			BgLayerConfig;
	tOCT_UINT32									aulDisplayOrder[cOCTVC1_VSPMP_VID_MAX_NUM_FG_LAYERS];

} tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hMixer
 		Handle of the VSP Mixer Termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hMixer;

} tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MIXER_STATS_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulResetStatsFlag
 		Whether or not to reset the statistics counters to zero after the current
 		values are returned. cOCT_TRUE: resets the statistics counters to zero after
 		the current values are returned. cOCT_FALSE: returns the current values but
 		does not reset the statistics counters.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;
	tOCT_BOOL32					ulResetStatsFlag;

} tOCTVC1_VSPMP_VID_MSG_MIXER_STATS_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MIXER_STATS_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulOutFrameCnt
 		Number of output video frames produced by the mixer.
	ulFrameProcessingDurationUs
 		The average mixing duration for a single frame.
	ulMaxFrameProcessingDurationUs
 		The Maximum mixing duration for a single frame.
	ulMaxConsecutiveNonRealTimeFrame
 		Maximum number of consecutive frame for which the processing was not real time.
	ulNonRealTimeFrameCnt
 		Number of frame for which the processing was not real time.
	ulAccExceedingDelayMs
 		Accumulation of non real time delay in ms
	ulMaxAccExceedingDelayMs
 		Maximum accumulated exceeding delay reached in ms
	ulLastProcStartTimestamp
 		The value of system timestamp (8khz) last time this terminaison have been
 		processed..
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;
	tOCT_UINT32					ulOutFrameCnt;
	tOCT_UINT32					ulFrameProcessingDurationUs;
	tOCT_UINT32					ulMaxFrameProcessingDurationUs;
	tOCT_UINT32					ulMaxConsecutiveNonRealTimeFrame;
	tOCT_UINT32					ulNonRealTimeFrameCnt;
	tOCT_UINT32					ulAccExceedingDelayMs;
	tOCT_UINT32					ulMaxAccExceedingDelayMs;
	tOCT_UINT32					ulLastProcStartTimestamp;

} tOCTVC1_VSPMP_VID_MSG_MIXER_STATS_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MIXER_OPEN_CMD
 		This command opens a Video Mixer Termination Logical Object.

 Members:
	Header
 		OCTVC1 Message Header
	hVspMgrProcess
		Default:	1
 		Handle of the VSP Manager process.
	ulEventMask
 		Bit field that contains the list of API events that can be generated by this
 		termination.
	ulDebugFwdEventMask
 		Bit field that contains the list of API events that can be generated by this
 		termination. Those events will be forwarded by the
 		OCTVC1_MAIN_MSG_DEBUG_FORWARD object.
	ulUserEventId
 		User-specified value that is included in the events packets generated by this
 		termination
	hAutoConnectTxTerm
 		Video Tx Termination object handle to connect to this mixer termination.
 		De-activated connection must be specified with the cOCTVC1_HANDLE_INVALID
 		value. If it's not opened already, it can be connected later with the command
 		cOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_CID.
	hEventDestObj
 		Handle of the destination Logical Object to which event packets will be sent.
 		If the destination object is not known at the time this command is issued, this
 		parameter must be set to cOCTVC1_HANDLE_INVALID. The destination information
 		can always be specified using the cOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_DEST_CID
 		command.
	ulEventDestObjPort
 		Input Packet Port on the destination Logical Object. This field is ignored when
 		hEventDestObj is set to cOCTVC1_HANDLE_INVALID.
	ulEventDestObjFifoId
		Default:	cOCTVC1_FIFO_ID_INVALID
 		FIFO ID from which from the destination Logical Object receives packets. This
 		field is ignored when hEventDestObj is set to cOCTVC1_HANDLE_INVALID.
	ulOutputWidth
		Default:	352
 		Resolution width, in pixels, of the output video data.
	ulOutputHeight
		Default:	288
 		Resolution height, in pixels, of the output video data.
	ulFrameRateSyncMask
		Default:	cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_NONE
 		Bit field that contains the list of the layers that on which the mixer
 		synchronizes its output frame rate.
	ulForceMixerUpdateFlag
		Default:	cOCT_FALSE
 		When set to cOCT_TRUE, the mixer will at least produce one frame after the
 		command is processed.
	BgLayerConfig
 		Structure describing the background layer configuration.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER							Header;
	tOCT_UINT32									hVspMgrProcess;
	tOCTVC1_VSPMP_VID_EVT_MASK					ulEventMask;
	tOCTVC1_VSPMP_VID_EVT_MASK					ulDebugFwdEventMask;
	tOCT_UINT32									ulUserEventId;
	tOCTVC1_HANDLE								hAutoConnectTxTerm;
	tOCTVC1_HANDLE								hEventDestObj;
	tOCT_UINT32									ulEventDestObjPort;
	tOCT_UINT32									ulEventDestObjFifoId;
	tOCT_UINT32									ulOutputWidth;
	tOCT_UINT32									ulOutputHeight;
	tOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK	ulFrameRateSyncMask;
	tOCT_BOOL32									ulForceMixerUpdateFlag;
	tOCTVC1_VSPMP_VID_BG_LAYER_CONFIG			BgLayerConfig;

} tOCTVC1_VSPMP_VID_MSG_MIXER_OPEN_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MIXER_OPEN_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hMixer
 		Handle of the newly created Video Termination Logical Object.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hMixer;

} tOCTVC1_VSPMP_VID_MSG_MIXER_OPEN_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MIXER_CLOSE_CMD
 		This command closes a Video Mixer.
 		The mixer is automatically disconnected if this command is received while the
 		mixer is connected.

 Members:
	Header
 		OCTVC1 Message Header
	hMixer
 		Handle of the Video Mixer Logical Object.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hMixer;

} tOCTVC1_VSPMP_VID_MSG_MIXER_CLOSE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MIXER_CLOSE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hMixer
 		Handle of the closed Video Mixer Logical Object.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hMixer;

} tOCTVC1_VSPMP_VID_MSG_MIXER_CLOSE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MIXER_ADD_LAYER_CMD
 		This command adds a foreground layer to a Video Mixer Termination Logical
 		Object.
 		Up to cOCTVC1_VSPMP_VID_MAX_NUM_LAYERS foreground layers can be added on a
 		single Video Mixer Termination Logical Object.

 Members:
	Header
 		OCTVC1 Message Header
	ulLayerId
		Default:	cOCTVC1_VSPMP_VID_MIXER_LAYER_ID_AUTO_SET
 		Unique identifier of the layer.
	hMixer
 		Handle of the VSP Mixer Termination Logical Object on which to add the layer.
	ulUserEventId
 		Unused, reserved for future use.
	ulForceMixerUpdateFlag
		Default:	cOCT_FALSE
 		When set to cOCT_TRUE, the mixer will at least produce one frame after the
 		command is processed.
	LayerConfig
 		Structure describing the foreground layer configuration.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCTVC1_SUB_OBJECT_ID			ulLayerId;
	tOCTVC1_HANDLE					hMixer;
	tOCT_UINT32						ulUserEventId;
	tOCT_BOOL32						ulForceMixerUpdateFlag;
	tOCTVC1_VSPMP_VID_LAYER_CONFIG	LayerConfig;

} tOCTVC1_VSPMP_VID_MSG_MIXER_ADD_LAYER_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MIXER_ADD_LAYER_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hMixer
 		Handle of the VSP Mixer Termination Logical Object.
	ulLayerId
 		Unique identifier of the layer.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE			hMixer;
	tOCTVC1_SUB_OBJECT_ID	ulLayerId;

} tOCTVC1_VSPMP_VID_MSG_MIXER_ADD_LAYER_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MIXER_REMOVE_LAYER_CMD
 		This command removes foreground layer from a Video Mixer Termination Logical
 		Object.

 Members:
	Header
 		OCTVC1 Message Header
	hMixer
 		Handle of the VSP Mixer Termination Logical Object.
	ulLayerId
		Default:	cOCTVC1_VSPMP_VID_MIXER_LAYER_ID_INVALID
 		Unique identifier of the layer.
	ulForceMixerUpdateFlag
		Default:	cOCT_FALSE
 		When set to cOCT_TRUE, the mixer will at least produce one frame after the
 		command is processed.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE			hMixer;
	tOCTVC1_SUB_OBJECT_ID	ulLayerId;
	tOCT_BOOL32				ulForceMixerUpdateFlag;

} tOCTVC1_VSPMP_VID_MSG_MIXER_REMOVE_LAYER_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MIXER_REMOVE_LAYER_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hMixer
 		Handle of the VSP Mixer Termination Logical Object.
	ulLayerId
 		Unique identifier of the layer.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE			hMixer;
	tOCTVC1_SUB_OBJECT_ID	ulLayerId;

} tOCTVC1_VSPMP_VID_MSG_MIXER_REMOVE_LAYER_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_CMD
 		This command modifies the values of a foreground layer.
 		Parameters that do not need to be modified must be set to cOCTVC1_DO_NOT_MODIFY.

 Members:
	Header
 		OCTVC1 Message Header
	hMixer
 		Handle of the VSP Mixer Termination Logical Object.
	ulLayerId
		Default:	cOCTVC1_VSPMP_VID_MIXER_LAYER_ID_INVALID
 		Unique identifier of the foreground layer to modify.
	ulForceMixerUpdateFlag
		Default:	cOCT_FALSE
 		When set to cOCT_TRUE, the mixer will at least produce one frame after the
 		command is processed.
	LayerConfig
 		Structure describing the foreground layer configuration.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCTVC1_HANDLE					hMixer;
	tOCTVC1_SUB_OBJECT_ID			ulLayerId;
	tOCT_BOOL32						ulForceMixerUpdateFlag;
	tOCTVC1_VSPMP_VID_LAYER_CONFIG	LayerConfig;

} tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hMixer
 		Handle of the VSP Mixer Termination Logical Object.
	ulLayerId
 		Unique identifier of the layer.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE			hMixer;
	tOCTVC1_SUB_OBJECT_ID	ulLayerId;

} tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_LAYER_CMD
 		This command retrieves the configuration settings of a foreground layer.

 Members:
	Header
 		OCTVC1 Message Header
	SubObjectIdGet
 		Sub-Object Id get structure.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER						Header;
	tOCTVC1_CURSOR_HANDLE_GET_SUB_OBJECT_ID	SubObjectIdGet;

} tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_LAYER_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_LAYER_RSP

 Members:
	Header
 		OCTVC1 Message Header
	SubObjectIdGet
 		Sub-Object Id get structure.
	LayerConfig
 		Structure describing the foreground layer configuration.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER						Header;
	tOCTVC1_CURSOR_HANDLE_GET_SUB_OBJECT_ID	SubObjectIdGet;
	tOCTVC1_VSPMP_VID_LAYER_CONFIG			LayerConfig;

} tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_LAYER_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_CMD
 		This command creates a graphic object that can be used with a video mixer.

 Members:
	Header
 		OCTVC1 Message Header
	ulUserId
 		User-specified value to identify this graphic.
	ulWidth
		Default:	cOCTVC1_VSPMP_VID_IGNORE_RESOLUTION
 		Resolution width, in pixels, of the graphic data. Must be provided only in the
 		case where ulFileFormat is a raw pixel file format
 		(cOCTVC1_VSPMP_VID_GRAPHIC_FILE_FORMAT_ENUM_RAW_YUV_420 or
 		cOCTVC1_VSPMP_VID_GRAPHIC_FILE_FORMAT_ENUM_RAW_RGB_24BITS).
	ulHeight
		Default:	cOCTVC1_VSPMP_VID_IGNORE_RESOLUTION
 		Resolution height, in pixels, of the graphic data. Must be provided only in the
 		case where ulFileFormat is a raw pixel file format
 		(cOCTVC1_VSPMP_VID_GRAPHIC_FILE_FORMAT_ENUM_RAW_YUV_420 or
 		cOCTVC1_VSPMP_VID_GRAPHIC_FILE_FORMAT_ENUM_RAW_RGB_24BITS)
	ulFileSizeInBytes
		Default:	0
 		The size of the graphic file. The actual number of bytes that will be sent with
 		WRITE commands.
	ulFileFormat
		Default:	cOCTVC1_VSPMP_VID_GRAPHIC_FILE_FORMAT_ENUM_BMP_RGB_24BITS
 		Type of the video mixer layer.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER							Header;
	tOCT_UINT32									ulUserId;
	tOCT_UINT32									ulWidth;
	tOCT_UINT32									ulHeight;
	tOCT_UINT32									ulFileSizeInBytes;
	tOCTVC1_VSPMP_VID_GRAPHIC_FILE_FORMAT_ENUM	ulFileFormat;

} tOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hGraphic
 		Handle of the Graphic Object.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hGraphic;

} tOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_CMD
 		This command modifies the values of an Video Mixer Termination Logical Object.
 		Parameters that do not need to be modified must be set to cOCTVC1_DO_NOT_MODIFY.

 Members:
	Header
 		OCTVC1 Message Header
	hGraphic
 		Handle of the Graphic Object.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hGraphic;

} tOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hGraphic
 		Handle of the Graphic Object.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hGraphic;

} tOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_GRAPHIC_INFO_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;

} tOCTVC1_VSPMP_VID_MSG_GRAPHIC_INFO_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_GRAPHIC_INFO_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulUserId
 		User-specified value to identify this graphic.
	ulWidth
		Default:	352
 		Resolution width, in pixels, of the graphic data.
	ulHeight
		Default:	288
 		Resolution height, in pixels, of the graphic data.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;
	tOCT_UINT32					ulUserId;
	tOCT_UINT32					ulWidth;
	tOCT_UINT32					ulHeight;

} tOCTVC1_VSPMP_VID_MSG_GRAPHIC_INFO_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_CMD
 		This command loads graphic file data.

 Members:
	Header
 		OCTVC1 Message Header
	hGraphic
 		Handle of the Graphic Object.
	ulWriteByteLength
 		Write byte length.
	abyWriteData
 		Write data.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hGraphic;
	tOCT_UINT32			ulWriteByteLength;
	tOCT_UINT8			abyWriteData[cOCTVC1_VSPMP_VID_MAX_GRAPHIC_DATA_BYTE_SIZE];

} tOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hGraphic
 		Handle of the Graphic Object.
	ulNumBytesWritten
 		Number of bytes successfully written into the buffer.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hGraphic;
	tOCT_UINT32			ulNumBytesWritten;

} tOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MODULE_GET_CONFIG_CMD
 		VSPMP_VID config get.

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_VSPMP_VID_MSG_MODULE_GET_CONFIG_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MODULE_GET_CONFIG_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulMaxNumVideoRxQcif
 		Maximum number of Rx Video objects with a resolution smaller or equal to
 		176x144 (QCIF).
	ulMaxNumVideoRxCif
 		Maximum number of Rx Video objects with a resolution smaller or equal to
 		352x288 (CIF).
	ulMaxNumVideoRxSd
 		Maximum number of Rx Video objects with a resolution smaller or equal to
 		720x576 (SD).
	ulMaxNumVideoRx720p
 		Maximum number of Rx Video objects with a resolution smaller or equal to
 		1280x720 (720p).
	ulMaxNumVideoRx1080p
 		Maximum number of Rx Video objects with a resolution smaller or equal to
 		1920x1080 (1080p).
	ulMaxNumVideoBufferQcif
 		Maximum number of video buffers with a resolution smaller or equal to 176x144
 		(QCIF).
	ulMaxNumVideoBufferCif
 		Maximum number of video buffers with a resolution smaller or equal to 352x288
 		(CIF).
	ulMaxNumVideoBufferSd
 		Maximum number of video buffers with a resolution smaller or equal to 720x576
 		(SD).
	ulMaxNumVideoBuffer720p
 		Maximum number of video buffers with a resolution smaller or equal to 1280x720
 		(720p).
	ulMaxNumVideoBuffer1080p
 		Maximum number of video buffers with a resolution smaller or equal to 1920x1080
 		(1080p).
	ulVideoRxQcifFifoSizeInOwords
 		Size in OWords (1 OWord = 16 Bytes) of RX input fifo, with a resolution smaller
 		or equal to 176x144 (QCIF).
	ulVideoRxCifFifoSizeInOwords
 		Size in OWords (1 OWord = 16 Bytes) of RX input fifo, with a resolution smaller
 		or equal to 352x288 (CIF).
	ulVideoRxSdFifoSizeInOwords
 		Size in OWords (1 OWord = 16 Bytes) of RX input fifo, with a resolution smaller
 		or equal to 720x576 (SD).
	ulVideoRx720pFifoSizeInOwords
 		Size in OWords (1 OWord = 16 Bytes) of RX input fifo, with a resolution smaller
 		or equal to 1280x720 (720p).
	ulVideoRx1080pFifoSizeInOwords
 		Size in OWords (1 OWord = 16 Bytes) of RX input fifo, with a resolution smaller
 		or equal to 1920x1080 (1080p).
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulMaxNumVideoRxQcif;
	tOCT_UINT32			ulMaxNumVideoRxCif;
	tOCT_UINT32			ulMaxNumVideoRxSd;
	tOCT_UINT32			ulMaxNumVideoRx720p;
	tOCT_UINT32			ulMaxNumVideoRx1080p;
	tOCT_UINT32			ulMaxNumVideoBufferQcif;
	tOCT_UINT32			ulMaxNumVideoBufferCif;
	tOCT_UINT32			ulMaxNumVideoBufferSd;
	tOCT_UINT32			ulMaxNumVideoBuffer720p;
	tOCT_UINT32			ulMaxNumVideoBuffer1080p;
	tOCT_UINT32			ulVideoRxQcifFifoSizeInOwords;
	tOCT_UINT32			ulVideoRxCifFifoSizeInOwords;
	tOCT_UINT32			ulVideoRxSdFifoSizeInOwords;
	tOCT_UINT32			ulVideoRx720pFifoSizeInOwords;
	tOCT_UINT32			ulVideoRx1080pFifoSizeInOwords;

} tOCTVC1_VSPMP_VID_MSG_MODULE_GET_CONFIG_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_EVT_CMD
 		This command modifies the event parameters of a Video Termination Logical
 		Object.
 		Event parameters can be sent upon detection of errors or particular situation.
 		This command allows the user to specify which events are returned and which are
 		masked by the device.
 		This can be useful for both in-system monitoring and debugging.

 Members:
	Header
 		OCTVC1 Message Header
	hMixer
 		Handle of the VSP Termination.
	ulUserEventId
		Default:	cOCTVC1_DO_NOT_MODIFY
 		User-specified value that is included in the events packets generated by this
 		termination.
	ulEventMask
		Default:	cOCTVC1_DO_NOT_MODIFY
	ulDebugFwdEventMask
		Default:	cOCTVC1_DO_NOT_MODIFY
 		Bit field that contains the list of API events that can be generated by this
 		termination. Those events will be forwarded by the
 		OCTVC1_MAIN_MSG_DEBUG_FORWARD object.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_HANDLE				hMixer;
	tOCT_UINT32					ulUserEventId;
	tOCTVC1_VSPMP_VID_EVT_MASK	ulEventMask;
	tOCTVC1_VSPMP_VID_EVT_MASK	ulDebugFwdEventMask;

} tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_EVT_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_EVT_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hMixer
 		Handle of the VSP Termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hMixer;

} tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_EVT_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_DEST_CMD
 		This command sets the destination parameters of one of the Output Packet Ports
 		of the specified Video Mixer Logical Object.

 Members:
	Header
 		OCTVC1 Message Header
	hMixer
 		Handle of the Video Termination.
	ulMixerPort
		Default:	256
 		Packet port on which the destination information must be applied.
	hDestObj
 		Object handle inserted in packets output on the event port.
 		cOCTVC1_HANDLE_INVALID: invalidates the destination information and disables
 		transmission on this port.
	ulDestObjPort
 		Logical Object port inserted in packets output on the event port. This
 		parameter is ignored when hDestObj is set to cOCTVC1_HANDLE_INVALID.
	ulDestObjFifoId
		Default:	cOCTVC1_FIFO_ID_INVALID
 		FIFO ID inserted in packets output on the event port. This parameter is ignored
 		when hEventDestObj is set to cOCTVC1_HANDLE_INVALID.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hMixer;
	tOCT_UINT32			ulMixerPort;
	tOCTVC1_HANDLE		hDestObj;
	tOCT_UINT32			ulDestObjPort;
	tOCT_UINT32			ulDestObjFifoId;

} tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_DEST_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_DEST_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hMixer
 		Handle of the Video Termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hMixer;

} tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_DEST_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_GROUP_CMD
 		This command groups one Rx Termination and one Tx Termination to create a
 		bi-directional object. The hTerm created can be used in the MemberActivate
 		command of the NetAPI.

 Members:
	Header
 		OCTVC1 Message Header
	hRxTerm
 		Handle of the Video Rx Termination.
	hTxTerm
 		Handle of the Video Tx Termination.
	ulMode
		Default:	cOCTVC1_VSPMP_TERM_MODE_ENUM_NORMAL
 		Media stream muting mode on the Termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCTVC1_HANDLE					hRxTerm;
	tOCTVC1_HANDLE					hTxTerm;
	tOCTVC1_VSPMP_TERM_MODE_ENUM	ulMode;

} tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_GROUP_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_GROUP_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the Bi-directional Video Termination group created.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_GROUP_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_UNGROUP_CMD
 		This command ungroups a bidrectional object created with
 		cOCTVC1_VSPMP_VID_MSG_TERM_GROUP_CID command. This command doesn’t close the
 		unidirectional RxTerm and TxTerm that were composing the bi-directional object.
 		Command cOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_CID must be called to close RxTerm and
 		TxTerm.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the Video Termination to ungroup and delete.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_UNGROUP_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_UNGROUP_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the Video Termination deleted.
	hRxTerm
 		Handle of the Video Rx Termination that was composing the group.
	hTxTerm
 		Handle of the Video Tx Termination that was composing the group.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;
	tOCTVC1_HANDLE		hRxTerm;
	tOCTVC1_HANDLE		hTxTerm;

} tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_UNGROUP_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_INFO_CMD
 		This command retrieves the configuration settings of an Video bi-directional
 		object.

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;

} tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_INFO_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_INFO_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	hRxTerm
 		Handle of the Video Rx Termination.
	hTxTerm
 		Handle of the Video Tx Termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;
	tOCTVC1_HANDLE				hRxTerm;
	tOCTVC1_HANDLE				hTxTerm;

} tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_INFO_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RX_TERM_OPEN_CMD
 		This command opens an Video Rx Termination Logical Object.

 Members:
	Header
 		OCTVC1 Message Header
	hVspMgrProcess
		Default:	1
 		Handle of the VSP Manager process.
	ulEventMask
 		Bit field that contains the list of API events that can be generated by this
 		termination.
	ulDebugFwdEventMask
 		Bit field that contains the list of API events that can be generated by this
 		termination. Those events will be forwarded by the
 		OCTVC1_MAIN_MSG_DEBUG_FORWARD object.
	ulUserEventId
 		User-specified value that is included in the events packets generated by this
 		termination.
	hAutoConnectTerm
 		Video Termination object handle to connect to this termination. De-activated
 		connection must be specified with the cOCTVC1_HANDLE_INVALID value. If it's not
 		opened already, it can be connected later with the command
 		cOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_CID.
	hEventDestObj
 		Handle of the destination Logical Object to which event packets will be sent.
 		If the destination object is not known at the time this command is issued, this
 		parameter must be set to cOCTVC1_HANDLE_INVALID. The destination information
 		can always be specified using the cOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_DEST_CID
 		command.
	ulEventDestObjPort
 		Input Packet Port on the destination Logical Object. This field is ignored when
 		hEventDestObj is set to cOCTVC1_HANDLE_INVALID.
	ulEventDestObjFifoId
		Default:	cOCTVC1_FIFO_ID_INVALID
 		FIFO ID from which from the destination Logical Object receives packets. This
 		field is ignored when hEventDestObj is set to cOCTVC1_HANDLE_INVALID.
	ulProcessingMode
		Default:	cOCTVC1_VSPMP_VID_TERM_PROCESSING_MODE_ENUM_SYNCHRONOUS
 		Scheduling mode for processing input packets.
	JitterBufferConfig
 		Structure describing the Jitter Buffer configuration.
	DecoderConfig
 		Structure describing the decoder configuration.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER							Header;
	tOCT_UINT32									hVspMgrProcess;
	tOCTVC1_VSPMP_VID_EVT_MASK					ulEventMask;
	tOCTVC1_VSPMP_VID_EVT_MASK					ulDebugFwdEventMask;
	tOCT_UINT32									ulUserEventId;
	tOCTVC1_HANDLE								hAutoConnectTerm;
	tOCTVC1_HANDLE								hEventDestObj;
	tOCT_UINT32									ulEventDestObjPort;
	tOCT_UINT32									ulEventDestObjFifoId;
	tOCTVC1_VSPMP_VID_TERM_PROCESSING_MODE_ENUM	ulProcessingMode;
	tOCTVC1_VSPMP_VID_JITTER_BUFFER_CONFIG		JitterBufferConfig;
	tOCTVC1_VSPMP_VID_DECODER_CONFIG			DecoderConfig;

} tOCTVC1_VSPMP_VID_MSG_RX_TERM_OPEN_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VID_MSG_RX_TERM_OPEN_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the newly created Video Termination Logical Object.
	ulFifoId
 		FIFO ID from which the termination receives packets.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;
	tOCT_UINT32			ulFifoId;

} tOCTVC1_VSPMP_VID_MSG_RX_TERM_OPEN_RSP;


/***************  INCLUDE FILES WITH DEPENDENCIES ON THIS FILE  **************/
#include "octvc1_vspmp_vid_evt.h"

#endif /* __OCTVC1_VSPMP_VID_API_H__ */


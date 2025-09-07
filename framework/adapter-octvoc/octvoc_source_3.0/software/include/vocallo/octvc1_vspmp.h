/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTVC1_VSPMP.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTVC1_VSPMP_H__
#define __OCTVC1_VSPMP_H__


/*****************************  INCLUDE FILES  *******************************/
#include "../octdev_types.h"


/************************  COMMON DEFINITIONS  *******************************/

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_TERM_MODE_ENUM : 	Media stream muting mode on the Termination.
 	Muting can be activated in the Tx direction,
 	the Rx direction or in both directions.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_TERM_MODE_ENUM						tOCT_UINT32

#define cOCTVC1_VSPMP_TERM_MODE_ENUM_NORMAL					0		 	/* No muting. This is the required configuration when a bi-directional */
 														/* conversation is ongoing. */
#define cOCTVC1_VSPMP_TERM_MODE_ENUM_RX_ONLY				1		 	/* The Rx media stream is forwarded and the Tx direction is muted. */
#define cOCTVC1_VSPMP_TERM_MODE_ENUM_TX_ONLY				2		 	/* The Tx media stream is forwarded and the Rx direction is muted. */
#define cOCTVC1_VSPMP_TERM_MODE_ENUM_INACTIVE				3		 	/* Neither Rx or Tx media streams are forwarded. Both are muted. */

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM : 	Vocoder Type Encoding:
 	7 6 5 4 3 2 1 0
 	+-----+---------+
 	|group| type |
 	+-----+---------+
 	Each Vocoder type value can be converted into a single bit of a an
 	array of unsigned 32-bit values. That way the user can use the array
 	as a bit mask where multiple vocoder types can be specified.
 	Bits[7:5]: Vocoder group. (0..7),
 	what 32-bit DWORD index the bit mask corresponds to.
 	Bits[4:0]: Vocoder bit mask (0..31),
 	indicates the corresponding bit to select this vocoder
 	when used as a bit mask.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM					tOCT_UINT32

#define cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64			((tOCT_UINT32)((0<<5)+0) )	
#define cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G726			((tOCT_UINT32)((0<<5)+1) )	
#define cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G722			((tOCT_UINT32)((0<<5)+2) )	
#define cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G723_1			((tOCT_UINT32)((0<<5)+3) )	
#define cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_FR				((tOCT_UINT32)((0<<5)+4) )	
#define cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G729AB_8		((tOCT_UINT32)((0<<5)+5) )	
#define cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_AMR				((tOCT_UINT32)((0<<5)+6) )	
#define cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_AMR_WB			((tOCT_UINT32)((0<<5)+7) )	
#define cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_EFR				((tOCT_UINT32)((0<<5)+8) )	
#define cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_ILBC			((tOCT_UINT32)((0<<5)+9) )	
#define cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G722_1			((tOCT_UINT32)((0<<5)+10) )	
#define cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G729_1			((tOCT_UINT32)((0<<5)+11) )	
#define cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_T38				((tOCT_UINT32)((0<<5)+12) )	
#define cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_EVRC_A			((tOCT_UINT32)((0<<5)+13) )	
#define cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_EVRC_B			((tOCT_UINT32)((0<<5)+14) )	
#define cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_SILK			((tOCT_UINT32)((0<<5)+15) )	
#define cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_OPUS			((tOCT_UINT32)((0<<5)+16) )	
#define cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_EVRC_NW2K		((tOCT_UINT32)((0<<5)+17) )	
#define cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_CLEAR_CHANNEL	((tOCT_UINT32)((0<<5)+18) )	
#define cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_DEFAULT_TX		0xFFFFFFFF	

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM : 	Coding type of the video data.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM				tOCT_UINT32

#define cOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM_INVALID		0		 	/* Invalid codec. */
#define cOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM_YUV			1		 	/* YUV uncompressed video data. */
#define cOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM_H263		2		 	/* H.263 compressed video data. */
#define cOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM_MPEG4		3		 	/* MPEG-4 compressed video data. */
#define cOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM_H264		4		 	/* H.264 compressed video data. */
#define cOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM_RAW			5		 	/* RAW 16x16 macroblock. */
#define cOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM_MPEG2		6		 	/* MPEG-2 compressed video data. */
#define cOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM_RESERVED_1	7		 	/* Reserved for future use. */


#endif /* __OCTVC1_VSPMP_H__ */


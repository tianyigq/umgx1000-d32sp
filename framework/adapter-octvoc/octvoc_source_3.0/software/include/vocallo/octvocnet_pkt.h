/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTVOCNET_PKT.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTVOCNET_PKT_H__
#define __OCTVOCNET_PKT_H__


/*****************************  INCLUDE FILES  *******************************/
#include "../octdev_types.h"
#include "../octpkt/octpkt_hdr.h"
#include "octvc1_handle.h"


/************************  COMMON DEFINITIONS  *******************************/

#define cOCTVOCNET_PKT_ETHERTYPE							cOCTPKT_HDR_ETHERTYPE	

/*-------------------------------------------------------------------------------------
 	VocalloNet Packet Format Values
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_FORMAT_MASK							cOCTPKT_HDR_FORMAT_PROTO_TYPE_LEN_MASK_FORMAT	
#define cOCTVOCNET_PKT_FORMAT_BIT_OFFSET					cOCTPKT_HDR_FORMAT_PROTO_TYPE_LEN_MASK_FORMAT_BIT_OFFSET	
#define cOCTVOCNET_PKT_FORMAT_BIT_MASK						cOCTPKT_HDR_FORMAT_PROTO_TYPE_LEN_MASK_FORMAT_BIT_MASK	
#define cOCTVOCNET_PKT_TRACE_MASK							cOCTPKT_HDR_FORMAT_PROTO_TYPE_LEN_MASK_TRACE	
#define cOCTVOCNET_PKT_TRACE_BIT_OFFSET						cOCTPKT_HDR_FORMAT_PROTO_TYPE_LEN_MASK_TRACE_BIT_OFFSET	
#define cOCTVOCNET_PKT_TRACE_BIT_MASK						cOCTPKT_HDR_FORMAT_PROTO_TYPE_LEN_MASK_TRACE_BIT_MASK	
#define cOCTVOCNET_PKT_CONTROL_PROTOCOL_TYPE_MASK			cOCTPKT_HDR_FORMAT_PROTO_TYPE_LEN_MASK_CONTROL_PROTOCOL_TYPE	
#define cOCTVOCNET_PKT_CONTROL_PROTOCOL_TYPE_BIT_OFFSET		cOCTPKT_HDR_FORMAT_PROTO_TYPE_LEN_MASK_CONTROL_PROTOCOL_TYPE_BIT_OFFSET	
#define cOCTVOCNET_PKT_CONTROL_PROTOCOL_TYPE_BIT_MASK		cOCTPKT_HDR_FORMAT_PROTO_TYPE_LEN_MASK_CONTROL_PROTOCOL_TYPE_BIT_MASK	
#define cOCTVOCNET_PKT_LENGTH_MASK							cOCTPKT_HDR_FORMAT_PROTO_TYPE_LEN_MASK_LENGTH	
#define cOCTVOCNET_PKT_LENGTH_BIT_OFFSET					cOCTPKT_HDR_FORMAT_PROTO_TYPE_LEN_MASK_LENGTH_BIT_OFFSET	
#define cOCTVOCNET_PKT_LENGTH_BIT_MASK						cOCTPKT_HDR_FORMAT_PROTO_TYPE_LEN_MASK_LENGTH_BIT_MASK	

/*-------------------------------------------------------------------------------------
 	VocalloNet Format Control Packet
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_FORMAT_CTRL							0x00	
#define cOCTVOCNET_PKT_FORMAT_A								0x01	
#define cOCTVOCNET_PKT_FORMAT_B								0x02	
#define cOCTVOCNET_PKT_FORMAT_D								0x04	
#define cOCTVOCNET_PKT_FORMAT_F								0x06	
#define cOCTVOCNET_PKT_FORMAT_H								0x08	
#define cOCTVOCNET_PKT_FORMAT_I								0x09	

/*-------------------------------------------------------------------------------------
 	VocalloNet Format Control Bit Shifted
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_BITSHIFTED_FORMAT_CTRL				(cOCTVOCNET_PKT_FORMAT_CTRL<<cOCTVOCNET_PKT_FORMAT_BIT_OFFSET)	
#define cOCTVOCNET_PKT_BITSHIFTED_FORMAT_A					(cOCTVOCNET_PKT_FORMAT_A<<cOCTVOCNET_PKT_FORMAT_BIT_OFFSET)	
#define cOCTVOCNET_PKT_BITSHIFTED_FORMAT_B					(cOCTVOCNET_PKT_FORMAT_B<<cOCTVOCNET_PKT_FORMAT_BIT_OFFSET)	
#define cOCTVOCNET_PKT_BITSHIFTED_FORMAT_D					(cOCTVOCNET_PKT_FORMAT_D<<cOCTVOCNET_PKT_FORMAT_BIT_OFFSET)	
#define cOCTVOCNET_PKT_BITSHIFTED_FORMAT_F					(cOCTVOCNET_PKT_FORMAT_F<<cOCTVOCNET_PKT_FORMAT_BIT_OFFSET)	
#define cOCTVOCNET_PKT_BITSHIFTED_FORMAT_H					(cOCTVOCNET_PKT_FORMAT_H<<cOCTVOCNET_PKT_FORMAT_BIT_OFFSET)	
#define cOCTVOCNET_PKT_BITSHIFTED_FORMAT_I					(cOCTVOCNET_PKT_FORMAT_I<<cOCTVOCNET_PKT_FORMAT_BIT_OFFSET)	

/*-------------------------------------------------------------------------------------
 	VocalloNet Packet sub-type Values
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_SUBTYPE_UNSPECIFIED					0x0		
#define cOCTVOCNET_PKT_SUBTYPE_API_EVENT					0x1		
#define cOCTVOCNET_PKT_SUBTYPE_ETH							0x2		
#define cOCTVOCNET_PKT_SUBTYPE_IP							0x3		
#define cOCTVOCNET_PKT_SUBTYPE_UDP_PAYLOAD					0x4		
#define cOCTVOCNET_PKT_SUBTYPE_TCP_PAYLOAD					0x5		

/*-------------------------------------------------------------------------------------
 	Control Protocol Types.
-------------------------------------------------------------------------------------*/
/*-------------------------------------------------------------------------------------
	tOCTVOCNET_PKT_CONTROL_PROTOCOL_TYPE_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVOCNET_PKT_CONTROL_PROTOCOL_TYPE_ENUM			tOCTPKT_HDR_CONTROL_PROTOCOL_TYPE_ENUM

#define cOCTVOCNET_PKT_CONTROL_PROTOCOL_TYPE_ENUM_OCTVC1	cOCTPKT_HDR_CONTROL_PROTOCOL_TYPE_ENUM_OCTVOCNET	 	/* Vocallo Control Protocol */

/*-------------------------------------------------------------------------------------
 	VocalloNet D packet types.
-------------------------------------------------------------------------------------*/
/*-------------------------------------------------------------------------------------
	tOCTVOCNET_PKT_HEADER :
-------------------------------------------------------------------------------------*/
#define tOCTVOCNET_PKT_HEADER								tOCTPKT_HDR


/*-------------------------------------------------------------------------------------
	tOCTVOCNET_PKT_CTL_HEADER
 		VocalloNet Control Packet Header

 Members:
	ulDestFifoId
 		Destination FIFO ID.
	ulSourceFifoId
 		Source FIFO ID.
	ulSocketId
 		Return socket identifier.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	ulDestFifoId;
	tOCT_UINT32	ulSourceFifoId;
	tOCT_UINT32	ulSocketId;

} tOCTVOCNET_PKT_CTL_HEADER;

/*-------------------------------------------------------------------------------------
	tOCTVOCNET_PKT_DATA_HEADER
 		VocalloNet Data Packet Header

 Members:
	hLogicalObj
 		Logical Obj Handle.
	ulLogicalObjPktPort
 		Logical_Object Packet_Port.
	ulDestFifoId
 		Destination FIFO ID.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_HANDLE	hLogicalObj;
	tOCT_UINT32		ulLogicalObjPktPort;
	tOCT_UINT32		ulDestFifoId;

} tOCTVOCNET_PKT_DATA_HEADER;

/*-------------------------------------------------------------------------------------
 	VocalloNet Logical Object port signature for event session
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_DATA_LOGICAL_OBJ_PKT_PORT_EVENT_SESSION	0x19751007	
/*-------------------------------------------------------------------------------------
	tOCTVOCNET_PKT_DATA_D_HEADER
 		VocalloNet Format D Packet Header (Voice packet).

 Members:
	VocNetHeader
	ulReserved
	ul_Rtp_PktType_Pad_Offset
 		bit[31] = Valid RTP header indicator:
 		This packet format carries either partial or complete Real Time
 		Protocol (RTP) header information. This indicator specifies the level
 		of information included in the packet. The following fields are always
 		valid regardless of the setting of this indicator: Packet encoding type,
 		Marker, Sequence number and Timestamp.
 		0 -> Fields marked with "valid_rtp=1" are not valid;
 		1 -> Fields marked with "valid_rtp=1" are valid. In this case,
 		aulRtp[] contains a complete RTP header which can also include a
 		CSRC list and a RTP extension. Refer to RFC 1889 for additional
 		details.
 		bits[30:22] = Packet encoding type.
 		bits[21:14] = RTP padding size in bytes. (valid_rtp=1)
 		bits[13:11] = Reserved and must be 0.
 		bits[10:0] = RTP payload offset in bytes. (valid_rtp=1)
	aulRtp
 		aulRtp[ 0 ].bits[31:30] = RTP version = 0x2. (valid_rtp=1)
 		.bit[29] = RTP padding. (valid_rtp=1)
 		.bit[28] = RTP extension. (valid_rtp=1)
 		.bits[27:24] = RTP contributing source count. (valid_rtp=1)
 		.bit[23] = Marker.
 		.bits[22:16] = RTP payload type. (valid_rtp=1)
 		.bits[15:0] = Sequence Number
 		aulRtp[ 1 ].bits[31:0] = Timestamp
 		aulRtp[ 2 ].bits[31:0] =
 		valid_rtp=1: RTP Synchronization source.
 		valid_rtp=0: Vocoder-dependant flags as defined below:
 		Enhanced Full Rate (EFR), see 3GPP TS 48.081
 		.bits[31:4]:reserved, must be 0
 		.bit[3]:BFI
 		.bit[2]:TAF
 		.bits[1:0]:SID
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVOCNET_PKT_DATA_HEADER	VocNetHeader;
	tOCT_UINT32					ulReserved;
	tOCT_UINT32					ul_Rtp_PktType_Pad_Offset;
	tOCT_UINT32					aulRtp[3];

} tOCTVOCNET_PKT_DATA_D_HEADER;

/*-------------------------------------------------------------------------------------
	tOCTVOCNET_PKT_DATA_F_HEADER
 		VocalloNet Format F Packet Header (Raw Data packet)

 Members:
	VocNetHeader
	ulTimestamp
 		bits[31:0] = Timestamp
	ulSubType
 		bits[31:4] = Reserved, bits[3:0] = SubType
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVOCNET_PKT_DATA_HEADER	VocNetHeader;
	tOCT_UINT32					ulTimestamp;
	tOCT_UINT32					ulSubType;

} tOCTVOCNET_PKT_DATA_F_HEADER;

/*-------------------------------------------------------------------------------------
 	MGW: VocalloNet Packet sub-type Values
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_SUBTYPE_VIDEO_IMAGE_DESCRIPTOR		0x6		

/*-------------------------------------------------------------------------------------
 	MGW: RTP Profile .
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_MAX_RTP_PROFILE_ENTRY				9		

/*-------------------------------------------------------------------------------------
 	MGW: VocalloNet D packet types.
-------------------------------------------------------------------------------------*/
/*-------------------------------------------------------------------------------------
	tOCTVOCNET_PKT_D_TYPE_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVOCNET_PKT_D_TYPE_ENUM							tOCT_UINT32

#define cOCTVOCNET_PKT_D_TYPE_ENUM_TONE						0		
#define cOCTVOCNET_PKT_D_TYPE_ENUM_GEN_SID					1		
#define cOCTVOCNET_PKT_D_TYPE_ENUM_LINEAR_8KSS				2		 	/* Linear */
#define cOCTVOCNET_PKT_D_TYPE_ENUM_LINEAR_16KSS				3		 	/* Linear 16-bit, 16000Hz sampling */

/*-------------------------------------------------------------------------------------
 	G.711 PCM
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_U_LAW				4		
#define cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW				5		

/*-------------------------------------------------------------------------------------
 	G.711 PCM VB_DATA
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_U_LAW_VBD			6		
#define cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW_VBD			7		

/*-------------------------------------------------------------------------------------
 	G.726 ADPCM
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_G726_16					10		 	/* ITU-T Recommendation I.366.2 Annex E. */
#define cOCTVOCNET_PKT_D_TYPE_ENUM_G726_24					11		
#define cOCTVOCNET_PKT_D_TYPE_ENUM_G726_32					12		
#define cOCTVOCNET_PKT_D_TYPE_ENUM_G726_40					13		
#define cOCTVOCNET_PKT_D_TYPE_ENUM_G726_16_RTP				14		 	/* ITU-T Recommendation X.420. */
#define cOCTVOCNET_PKT_D_TYPE_ENUM_G726_24_RTP				15		
#define cOCTVOCNET_PKT_D_TYPE_ENUM_G726_32_RTP				16		
#define cOCTVOCNET_PKT_D_TYPE_ENUM_G726_40_RTP				17		

/*-------------------------------------------------------------------------------------
 	G.722 ADPCM
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_G722_48					18		
#define cOCTVOCNET_PKT_D_TYPE_ENUM_G722_56					19		
#define cOCTVOCNET_PKT_D_TYPE_ENUM_G722_64					20		

/*-------------------------------------------------------------------------------------
 	G.723.1
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_G723_1					21		

/*-------------------------------------------------------------------------------------
 	G.729
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_G729A					22		
#define cOCTVOCNET_PKT_D_TYPE_ENUM_G729AB_8					23		

/*-------------------------------------------------------------------------------------
 	AMR
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_AMR						24		 	/* Output from codec */
#define cOCTVOCNET_PKT_D_TYPE_ENUM_AMR_RTP					25		 	/* IETF RFC 3267 */

/*-------------------------------------------------------------------------------------
 	EFR
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_EFR						26		 	/* Output from codec */
#define cOCTVOCNET_PKT_D_TYPE_ENUM_EFR_RTP					27		 	/* IETF RFC 3551 */

/*-------------------------------------------------------------------------------------
 	Full Rate (FR)
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_FR						28		 	/* Output from codec. */
#define cOCTVOCNET_PKT_D_TYPE_ENUM_FR_RTP					29		 	/* RFC 3551 */

/*-------------------------------------------------------------------------------------
 	AMR Wide-Band
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_AMR_WB					30		 	/* Output from codec. */
#define cOCTVOCNET_PKT_D_TYPE_ENUM_AMR_WB_RTP				31		 	/* IETF RFC 3267 */

/*-------------------------------------------------------------------------------------
 	iLBC
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_ILBC						32		 	/* RFC 3951 */

/*-------------------------------------------------------------------------------------
 	G.722.1
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_G722_1_24				33		
#define cOCTVOCNET_PKT_D_TYPE_ENUM_G722_1_32				34		

/*-------------------------------------------------------------------------------------
 	G.729.1
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_G729_1					35		 	/* Output from codec. */
#define cOCTVOCNET_PKT_D_TYPE_ENUM_G729_1_RTP				36		 	/* IETF RFC 4749 */

/*-------------------------------------------------------------------------------------
 	T.38 Fax Relay
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_T38_UDPTL				37		 	/* T.38 over UDPTL */
#define cOCTVOCNET_PKT_D_TYPE_ENUM_T38_RTP					38		 	/* T.38 over RTP */

/*-------------------------------------------------------------------------------------
 	DIALOGIC ADPCM
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_VOX						39		

/*-------------------------------------------------------------------------------------
 	EVRC A (Enhanced Variable Rate Codec, speech service option 3)
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_EVRC_A_HEADER_FREE		40		
#define cOCTVOCNET_PKT_D_TYPE_ENUM_EVRC_A_INTERLEAVED_BUNDLED	41		
#define cOCTVOCNET_PKT_D_TYPE_ENUM_EVRC_A_COMPACT_BUNDLED	42		

/*-------------------------------------------------------------------------------------
 	EVRC B (Enhanced Variable Rate Codec, speech service option 68)
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_EVRC_B_HEADER_FREE		43		
#define cOCTVOCNET_PKT_D_TYPE_ENUM_EVRC_B_INTERLEAVED_BUNDLED	44		
#define cOCTVOCNET_PKT_D_TYPE_ENUM_EVRC_B_COMPACT_BUNDLED	45		

/*-------------------------------------------------------------------------------------
 	SILK
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_SILK_8_KHZ				46		
#define cOCTVOCNET_PKT_D_TYPE_ENUM_SILK_16_KHZ				48		

/*-------------------------------------------------------------------------------------
 	OPUS
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_OPUS						50		

/*-------------------------------------------------------------------------------------
 	RTP REDUNDANCY
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_RTP_REDUNDANCY			51		 	/* RFC 2198 */

/*-------------------------------------------------------------------------------------
 	TTY
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_T140						52		 	/* RFC 4103 */

/*-------------------------------------------------------------------------------------
 	EVRC NW2K (Enhanced Variable Rate Codec)
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_EVRC_NW2K_HEADER_FREE	53		
#define cOCTVOCNET_PKT_D_TYPE_ENUM_EVRC_NW2K_INTERLEAVED_BUNDLED	54		
#define cOCTVOCNET_PKT_D_TYPE_ENUM_EVRC_NW2K_COMPACT_BUNDLED	55		

/*-------------------------------------------------------------------------------------
 	CLEAR CHANNEL
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_CLEAR_CHANNEL			56		

/*-------------------------------------------------------------------------------------
 	Video Codecs
-------------------------------------------------------------------------------------*/

/*-------------------------------------------------------------------------------------
 	Uncompressed Video
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_YUV_RTP_RFC4175			300		 	/* IETF RFC 4175 for YUV uncompressed video data. Only YUV420 is supported. */
#define cOCTVOCNET_PKT_D_TYPE_ENUM_RAW_YUV					301		 	/* Packets containing sequential 16x16 macroblock of YUV420. */
#define cOCTVOCNET_PKT_D_TYPE_ENUM_RAW_RGB					302		 	/* Packets containing sequential 16x16 macroblock of RGB. */
#define cOCTVOCNET_PKT_D_TYPE_ENUM_RAW_YUV_EXTENDED			303		 	/* Packets containing sequential 16x16 macroblock of YUV420 with cropping. */

/*-------------------------------------------------------------------------------------
 	Video H263
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_H263_RTP_RFC2190			310		 	/* IETF RFC 2190 for H.263 compressed video data. */
#define cOCTVOCNET_PKT_D_TYPE_ENUM_H263_RTP_RFC2190_BYTE_BOUNDARY	311		 	/* IETF RFC 2190 for H.263 compressed video data. Packetized at Byte boundaries. */
 															/* Identical to H263_RTP_RFC2190 for Rx Video Terminations. */
#define cOCTVOCNET_PKT_D_TYPE_ENUM_H263_RTP_RFC2429			312		 	/* IETF RFC 2429 (or RFC 4629) for H.263 compressed video data. */

/*-------------------------------------------------------------------------------------
 	Video MPEG-4
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_MPEG4_RTP_RFC3016		320		 	/* IETF RFC 3016 for MPEG-4 compressed elementary stream video data. */

/*-------------------------------------------------------------------------------------
 	Video H264
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_H264_RTP_RFC3984			330		 	/* IETF RFC 3984: RTP Payload Format for H.264 Video. */

/*-------------------------------------------------------------------------------------
 	Reserved Id
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_RESERVED					340		 	/* Reserved for future use. */

/*-------------------------------------------------------------------------------------
 	MPEG2 RTP RFC2250
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_MPEG2_RTP_RFC2250		350		 	/* IETF RFC 2250: RTP Payload Format for MPEG2 Video. */

/*-------------------------------------------------------------------------------------
 	Unknown packet type
-------------------------------------------------------------------------------------*/
#define cOCTVOCNET_PKT_D_TYPE_ENUM_UNKNOWN_RTP_PAYLOAD_TYPE	511		 	/* For internal use only. */


#endif /* __OCTVOCNET_PKT_H__ */


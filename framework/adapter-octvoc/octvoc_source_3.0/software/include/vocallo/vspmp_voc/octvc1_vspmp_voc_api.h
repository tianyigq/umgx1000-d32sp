/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTVC1_VSPMP_VOC_API.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: Contains the definition of the VSPMP_VOC API.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTVC1_VSPMP_VOC_API_H__
#define __OCTVC1_VSPMP_VOC_API_H__


/*****************************  INCLUDE FILES  *******************************/
#include "../../octdev_types.h"
#include "../octvc1_msg.h"
#include "../octvc1_handle.h"
#include "../octvc1_fifo.h"
#include "../octvc1_tone.h"
#include "../octvc1_vspmp.h"
#include "../octvc1_cursor.h"
#include "../octvc1_list.h"
#include "../octvocnet_pkt.h"
#include "../octvc1_log.h"

#include "octvc1_vspmp_voc_id.h"
#include "octvc1_vspmp_voc_rc.h"

/************************  COMMON DEFINITIONS  *******************************/

#define cOCTVC1_VSPMP_VOC_MAX_TERMINATION					2000	
#define cOCTVC1_VSPMP_VOC_MAX_ECHO_TERMINATION				cOCTVC1_VSPMP_VOC_MAX_TERMINATION	
#define cOCTVC1_VSPMP_VOC_MAX_TRAU_FRAMER1					10		
#define cOCTVC1_VSPMP_VOC_MAX_HDLC_TERM						20		
#define cOCTVC1_VSPMP_VOC_DEFAULT_NUM_TERM_PROFILE			16		
#define cOCTVC1_VSPMP_VOC_DEFAULT_RX_JITTER_MAX_PDV_SIZE_MS	100		
#define cOCTVC1_VSPMP_VOC_DEFAULT_MAX_PKT_SIZE_MS			60		
#define cOCTVC1_VSPMP_VOC_INVALID_TSST						0xFFFFFFFF	
#define cOCTVC1_VSPMP_VOC_MAX_TONE_ENTRY					16		 	/* Maximum number of Tone Entry supported by the INFO command. */
#define cOCTVC1_VSPMP_VOC_MAX_FILE_NAME_LENGTH				127		 	/* Maximum file name length. */
#define cOCTVC1_VSPMP_VOC_TRAU_FRAMER1_MAX_NUM_CHANNEL_SUPPORTED	128		 	/* Maximum number of channels supported per TRAU framer. */
#define cOCTVC1_VSPMP_VOC_TRAU_FRAMER1_CHANNEL_BIT_MASK_SIZE	4		 	/* Size of the TRAU Framer channel bit mask. */
#define cOCTVC1_VSPMP_VOC_HDLC_MIN_FRAME_SIZE				4		 	/* Minimum size of an HDLC frame in bytes. */
#define cOCTVC1_VSPMP_VOC_HDLC_MAX_FRAME_SIZE				266		 	/* Maximum size of an HDLC frame in bytes. */
#define cOCTVC1_VSPMP_VOC_HDLC_MAX_INPUT_BUFFER_BYTE_SIZE	1932	 	/* Maximum size of HDLC frames that can be buffered for transmission to TDM. */
#define cOCTVC1_VSPMP_VOC_CONFERENCE_MAX_PARTICIPANT		256		 	/* Conference definitions. */
#define cOCTVC1_VSPMP_VOC_CONFERENCE_MIN_PARTICIPANT		3		
#define cOCTVC1_VSPMP_VOC_CONFERENCE_MAX_SPEAKER			9		

/*-------------------------------------------------------------------------------------
 	VSPMP API object types
-------------------------------------------------------------------------------------*/

#define cOCTVC1_VSPMP_VOC_OBJ_TYPE_DSP_TERM					(0x0001|cOCTVC1_HANDLE_BASE_OBJ_TYPE_VSPMP_VOC)	 	/* Voice DSP termination */
#define cOCTVC1_VSPMP_VOC_OBJ_TYPE_CONFERENCE				(0x0002|cOCTVC1_HANDLE_BASE_OBJ_TYPE_VSPMP_VOC)	 	/* Conference bridge */
#define cOCTVC1_VSPMP_VOC_OBJ_TYPE_TRAU_FRAMER1				(0x0003|cOCTVC1_HANDLE_BASE_OBJ_TYPE_VSPMP_VOC)	 	/* TRAU Framer */
#define cOCTVC1_VSPMP_VOC_OBJ_TYPE_HDLC_RX_TERM				(0x0004|cOCTVC1_HANDLE_BASE_OBJ_TYPE_VSPMP_VOC)	 	/* HDLC Rx termination */
#define cOCTVC1_VSPMP_VOC_OBJ_TYPE_HDLC_TX_TERM				(0x0005|cOCTVC1_HANDLE_BASE_OBJ_TYPE_VSPMP_VOC)	 	/* HDLC Tx termination */
#define cOCTVC1_VSPMP_VOC_OBJ_TYPE_CAS_TERM					(0x0006|cOCTVC1_HANDLE_BASE_OBJ_TYPE_VSPMP_VOC)	 	/* CAS Termination */

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_PCM_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_PCM_ENUM							tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_PCM_ENUM_LAW_U					0		
#define cOCTVC1_VSPMP_VOC_PCM_ENUM_LAW_A					1		
#define cOCTVC1_VSPMP_VOC_PCM_ENUM_LINEAR_8KSS				2		
#define cOCTVC1_VSPMP_VOC_PCM_ENUM_LINEAR_16KSS				3		

#define cOCTVC1_VSPMP_VOC_MAX_TAP_DATA_BYTE_SIZE			1024	

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_PLAYOUT_DIR_ENUM : 	Direction in which a playout object is active
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_PLAYOUT_DIR_ENUM					tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_PLAYOUT_DIR_ENUM_RX				0		
#define cOCTVC1_VSPMP_VOC_PLAYOUT_DIR_ENUM_TX				1		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_PLAYOUT_STATUS_ENUM : 	Describes the status of a playout object.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_PLAYOUT_STATUS_ENUM				tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_PLAYOUT_STATUS_ENUM_STOP			0		
#define cOCTVC1_VSPMP_VOC_PLAYOUT_STATUS_ENUM_START			1		
#define cOCTVC1_VSPMP_VOC_PLAYOUT_STATUS_ENUM_PAUSE			2		

#define cOCTVC1_VSPMP_VOC_MAX_PLAYOUT_ENTRY					16		
#define cOCTVC1_VSPMP_VOC_PLAYLIST_MAX_ENTRY				1024	

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_TERM_STATE_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_TERM_STATE_ENUM					tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_INVALID			0		
#define cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_VOICE				1		
#define cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_VB_DATA			2		
#define cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_FAX_RELAY			3		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_VBD_AUTO_SWITCH_MASK :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_VBD_AUTO_SWITCH_MASK				tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_VBD_AUTO_SWITCH_MASK_G168_2100		((tOCT_UINT32)(1<<0) )	
#define cOCTVC1_VSPMP_VOC_VBD_AUTO_SWITCH_MASK_G168_2100_PR		((tOCT_UINT32)(1<<1) )	
#define cOCTVC1_VSPMP_VOC_VBD_AUTO_SWITCH_MASK_G168_1100		((tOCT_UINT32)(1<<2) )	
#define cOCTVC1_VSPMP_VOC_VBD_AUTO_SWITCH_MASK_SYSTEM_5_6_7		((tOCT_UINT32)(1<<3) )	

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_FAX_AUTO_SWITCH_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_FAX_AUTO_SWITCH_ENUM				tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_FAX_AUTO_SWITCH_ENUM_DISABLE		0		
#define cOCTVC1_VSPMP_VOC_FAX_AUTO_SWITCH_ENUM_CURRENT		1		
#define cOCTVC1_VSPMP_VOC_FAX_AUTO_SWITCH_ENUM_CONNECTED	2		

#define cOCTVC1_VSPMP_VOC_EC_INVALID_STAT					-32768	

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_TONE_DISABLER_VQE_STATUS_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_TONE_DISABLER_VQE_STATUS_ENUM						tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_TONE_DISABLER_VQE_STATUS_ENUM_ENABLED				0		
#define cOCTVC1_VSPMP_VOC_TONE_DISABLER_VQE_STATUS_ENUM_DISABLED_2100_1100	1		
#define cOCTVC1_VSPMP_VOC_TONE_DISABLER_VQE_STATUS_ENUM_DISABLED_2100_PR	2		
#define cOCTVC1_VSPMP_VOC_TONE_DISABLER_VQE_STATUS_ENUM_DISABLED_SYS_5_6_7	3		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_TONE_DISABLER_EC_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_TONE_DISABLER_EC_ENUM						tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_TONE_DISABLER_EC_ENUM_DISABLED_2100_1100	2		
#define cOCTVC1_VSPMP_VOC_TONE_DISABLER_EC_ENUM_DISABLED_2100_PR	3		
#define cOCTVC1_VSPMP_VOC_TONE_DISABLER_EC_ENUM_DISABLED_SYS_5_6_7	4		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_TONE_MODE_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_TONE_MODE_ENUM					tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_TONE_MODE_ENUM_INBAND				0		
#define cOCTVC1_VSPMP_VOC_TONE_MODE_ENUM_RELAY				1		
#define cOCTVC1_VSPMP_VOC_TONE_MODE_ENUM_RELAY_AUTO			2		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_TONE_MODE_MASK :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_TONE_MODE_MASK					tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_TONE_MODE_MASK_NONE				0		
#define cOCTVC1_VSPMP_VOC_TONE_MODE_MASK_INBAND				((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_TONE_MODE_ENUM_INBAND) )	
#define cOCTVC1_VSPMP_VOC_TONE_MODE_MASK_RELAY				((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_TONE_MODE_ENUM_RELAY) )	
#define cOCTVC1_VSPMP_VOC_TONE_MODE_MASK_RELAY_AUTO			((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_TONE_MODE_ENUM_RELAY_AUTO) )	

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_TONE_REMOVAL_MASK :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_TONE_REMOVAL_MASK						tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_TONE_REMOVAL_MASK_INBAND_GROUP_DTMF	((tOCT_UINT32)(1<<0) )	
#define cOCTVC1_VSPMP_VOC_TONE_REMOVAL_MASK_RELAY				((tOCT_UINT32)(1<<1) )	
#define cOCTVC1_VSPMP_VOC_TONE_REMOVAL_MASK_INBAND_TTY			((tOCT_UINT32)(1<<2) )	

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_TX_TONE_RELAY_CONFIG_MASK :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_TX_TONE_RELAY_CONFIG_MASK							tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_TX_TONE_RELAY_CONFIG_MASK_NONE					0		
#define cOCTVC1_VSPMP_VOC_TX_TONE_RELAY_CONFIG_MASK_GROUP_DTMF				((tOCT_UINT32)(1<<0) )	
#define cOCTVC1_VSPMP_VOC_TX_TONE_RELAY_CONFIG_MASK_GROUP_G168				((tOCT_UINT32)(1<<1) )	
#define cOCTVC1_VSPMP_VOC_TX_TONE_RELAY_CONFIG_MASK_GROUP_SYSTEM_5_6_7		((tOCT_UINT32)(1<<2) )	
#define cOCTVC1_VSPMP_VOC_TX_TONE_RELAY_CONFIG_MASK_GROUP_MFR1				((tOCT_UINT32)(1<<3) )	
#define cOCTVC1_VSPMP_VOC_TX_TONE_RELAY_CONFIG_MASK_GROUP_MF_FR2			((tOCT_UINT32)(1<<4) )	
#define cOCTVC1_VSPMP_VOC_TX_TONE_RELAY_CONFIG_MASK_GROUP_MF_BR2			((tOCT_UINT32)(1<<5) )	
#define cOCTVC1_VSPMP_VOC_TX_TONE_RELAY_CONFIG_MASK_GROUP_USER				((tOCT_UINT32)(1<<6) )	
#define cOCTVC1_VSPMP_VOC_TX_TONE_RELAY_CONFIG_MASK_GROUP_ANS				((tOCT_UINT32)(1<<7) )	
#define cOCTVC1_VSPMP_VOC_TX_TONE_RELAY_CONFIG_MASK_REDUNDANCY_END			((tOCT_UINT32)(1<<8) )	
#define cOCTVC1_VSPMP_VOC_TX_TONE_RELAY_CONFIG_MASK_TELEPHONY				((tOCT_UINT32)(1<<9) )	
#define cOCTVC1_VSPMP_VOC_TX_TONE_RELAY_CONFIG_MASK_REMOVE_VOICE_PKT		((tOCT_UINT32)(1<<10) )	
#define cOCTVC1_VSPMP_VOC_TX_TONE_RELAY_CONFIG_MASK_NO_EVENT_CHANGE_AT_PR	((tOCT_UINT32)(1<<11) )	

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_TONE_EVT_MASK :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_TONE_EVT_MASK						tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_NONE				0		
#define cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_PRESENT				((tOCT_UINT32)(1<<0) )	
#define cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_STOP				((tOCT_UINT32)(1<<1) )	
#define cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_PHASE_REVERSAL		((tOCT_UINT32)(1<<2) )	

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_TONE_RELAY_EVT_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_TONE_RELAY_EVT_ENUM				tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_TONE_RELAY_EVT_ENUM_NONE			0		
#define cOCTVC1_VSPMP_VOC_TONE_RELAY_EVT_ENUM_TYPE_NAMED	1		
#define cOCTVC1_VSPMP_VOC_TONE_RELAY_EVT_ENUM_TYPE_TEL		2		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_TTY_MODE_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_TTY_MODE_ENUM						tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_TTY_MODE_ENUM_INACTIVE			0		
#define cOCTVC1_VSPMP_VOC_TTY_MODE_ENUM_INBAND				1		
#define cOCTVC1_VSPMP_VOC_TTY_MODE_ENUM_RELAY				2		
#define cOCTVC1_VSPMP_VOC_TTY_MODE_ENUM_RELAY_VOCODER		3		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_TTY_BAUD_RATE_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_TTY_BAUD_RATE_ENUM				tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_TTY_BAUD_RATE_ENUM_45_BPS			0		
#define cOCTVC1_VSPMP_VOC_TTY_BAUD_RATE_ENUM_50_BPS			1		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_JITTER_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_JITTER_ENUM						tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_JITTER_ENUM_NONE					0		
#define cOCTVC1_VSPMP_VOC_JITTER_ENUM_STATIC_ADJUSTMENT		1		
#define cOCTVC1_VSPMP_VOC_JITTER_ENUM_ADAPTIVE				2		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_TERM_EVT_MASK :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_TERM_EVT_MASK							tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_TERM_EVT_MASK_NONE					0		
#define cOCTVC1_VSPMP_VOC_TERM_EVT_MASK_STATE_CHANGE			((tOCT_UINT32)(1<<0) )	
#define cOCTVC1_VSPMP_VOC_TERM_EVT_MASK_DECDR_CHANGE			((tOCT_UINT32)(1<<1) )	
#define cOCTVC1_VSPMP_VOC_TERM_EVT_MASK_DECDR_RATE_CHANGE		((tOCT_UINT32)(1<<2) )	
#define cOCTVC1_VSPMP_VOC_TERM_EVT_MASK_DECDR_BAD				((tOCT_UINT32)(1<<3) )	
#define cOCTVC1_VSPMP_VOC_TERM_EVT_MASK_DECDR_RTP_PAYLOAD_TYPE	((tOCT_UINT32)(1<<4) )	
#define cOCTVC1_VSPMP_VOC_TERM_EVT_MASK_RX_TONE_RELAY_PRESENT	((tOCT_UINT32)(1<<5) )	
#define cOCTVC1_VSPMP_VOC_TERM_EVT_MASK_RX_TONE_RELAY_STOP		((tOCT_UINT32)(1<<6) )	
#define cOCTVC1_VSPMP_VOC_TERM_EVT_MASK_RX_TONE_RELAY_PR		((tOCT_UINT32)(1<<7) )	
#define cOCTVC1_VSPMP_VOC_TERM_EVT_MASK_PLAYOUT_STOP			((tOCT_UINT32)(1<<8) )	
#define cOCTVC1_VSPMP_VOC_TERM_EVT_MASK_RX_TTY					((tOCT_UINT32)(1<<9) )	
#define cOCTVC1_VSPMP_VOC_TERM_EVT_MASK_ALL						0xFFFFFFFF	

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_CONF_EVT_MASK : 	Conference bridge event mask
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_CONF_EVT_MASK							tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_CONF_EVT_MASK_NONE					0		
#define cOCTVC1_VSPMP_VOC_CONF_EVT_MASK_LOUDEST_SPEAKER_CHANGE	((tOCT_UINT32)(1<<0) )	

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_AMR_FMT_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_AMR_FMT_ENUM						tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_AMR_FMT_ENUM_NONE					0		
#define cOCTVC1_VSPMP_VOC_AMR_FMT_ENUM_RTP					1		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_AMR_PAYLOAD_FMT_MASK :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_AMR_PAYLOAD_FMT_MASK				tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_AMR_PAYLOAD_FMT_MASK_OCTET_ALIGN	((tOCT_UINT32)(1<<0) )	

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_AMR_MODE_MASK :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_AMR_MODE_MASK						tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_AMR_MODE_MASK_0					((tOCT_UINT32)(1<<0) )	
#define cOCTVC1_VSPMP_VOC_AMR_MODE_MASK_1					((tOCT_UINT32)(1<<1) )	
#define cOCTVC1_VSPMP_VOC_AMR_MODE_MASK_2					((tOCT_UINT32)(1<<2) )	
#define cOCTVC1_VSPMP_VOC_AMR_MODE_MASK_3					((tOCT_UINT32)(1<<3) )	
#define cOCTVC1_VSPMP_VOC_AMR_MODE_MASK_4					((tOCT_UINT32)(1<<4) )	
#define cOCTVC1_VSPMP_VOC_AMR_MODE_MASK_5					((tOCT_UINT32)(1<<5) )	
#define cOCTVC1_VSPMP_VOC_AMR_MODE_MASK_6					((tOCT_UINT32)(1<<6) )	
#define cOCTVC1_VSPMP_VOC_AMR_MODE_MASK_7					((tOCT_UINT32)(1<<7) )	
#define cOCTVC1_VSPMP_VOC_AMR_MODE_MASK_8					((tOCT_UINT32)(1<<8) )	
#define cOCTVC1_VSPMP_VOC_AMR_MODE_MASK_ALL					0xFFFFFFFF	

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_G726_FMT_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_G726_FMT_ENUM						tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_G726_FMT_ENUM_NONE				0		 	/* AAL2 format - ITU-T Recommendation I.366.2 Annex E. */
#define cOCTVC1_VSPMP_VOC_G726_FMT_ENUM_RTP					1		 	/* RFC3551 - ITU-T Recommendation X.420. */

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_G729_1_FMT_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_G729_1_FMT_ENUM					tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_G729_1_FMT_ENUM_NONE				0		
#define cOCTVC1_VSPMP_VOC_G729_1_FMT_ENUM_RTP				1		 	/* RFC4749. */

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_G729_1_RATE_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_G729_1_RATE_ENUM					tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_G729_1_RATE_ENUM_NONE				0		
#define cOCTVC1_VSPMP_VOC_G729_1_RATE_ENUM_RTP				1		 	/* RFC4749. */

#define cOCTVC1_VSPMP_VOC_CMR_NOT_PRESENT					0xF		
#define cOCTVC1_VSPMP_VOC_ENCDR_RATE_DEFAULT				0xF		
#define cOCTVC1_VSPMP_VOC_TX_OUT_PKT_SIZE_AUTO				0xFFFF	
#define cOCTVC1_VSPMP_VOC_RX_IN_PKT_SIZE_AUTO				0xFFFF	

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_FR_FMT_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_FR_FMT_ENUM						tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_FR_FMT_ENUM_NONE					0		
#define cOCTVC1_VSPMP_VOC_FR_FMT_ENUM_RTP					1		 	/* RFC3551. */

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_EVRC_FMT_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_EVRC_FMT_ENUM						tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_EVRC_FMT_ENUM_HEADER_FREE				0		 	/* Header-free packet format - RFC 3558. */
#define cOCTVC1_VSPMP_VOC_EVRC_FMT_ENUM_INTERLEAVED_BUNDLED		1		 	/* Interleaved/bundled packet format - RFC 3558. */
#define cOCTVC1_VSPMP_VOC_EVRC_FMT_ENUM_COMPACT_BUNDLED			2		 	/* Compact bundled packet format - RFC 4788. */

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_EVRC_RATE_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_EVRC_RATE_ENUM					tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_EVRC_RATE_ENUM_EIGHT				1		
#define cOCTVC1_VSPMP_VOC_EVRC_RATE_ENUM_QUARTER			2		
#define cOCTVC1_VSPMP_VOC_EVRC_RATE_ENUM_HALF				3		
#define cOCTVC1_VSPMP_VOC_EVRC_RATE_ENUM_FULL				4		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_EVRC_TX_ENCDR_CONFIG_MASK :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_EVRC_TX_ENCDR_CONFIG_MASK							tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_EVRC_TX_ENCDR_CONFIG_MASK_NONE						0		
#define cOCTVC1_VSPMP_VOC_EVRC_TX_ENCDR_CONFIG_MASK_NOISE_SUPRESSION_ENABLE		((tOCT_UINT32)(1<<0) )	
#define cOCTVC1_VSPMP_VOC_EVRC_TX_ENCDR_CONFIG_MASK_HONOR_MODE_REQUEST			((tOCT_UINT32)(1<<7) )	

#define cOCTVC1_VSPMP_VOC_EVRC_MODE_MANUAL					0xFF	

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_SAMPLING_FREQ_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_SAMPLING_FREQ_ENUM				tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_SAMPLING_FREQ_ENUM_8_KHZ			0		
#define cOCTVC1_VSPMP_VOC_SAMPLING_FREQ_ENUM_16_KHZ			1		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_FAX_TRANSPORT_PROTOCOL_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_FAX_TRANSPORT_PROTOCOL_ENUM		tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_FAX_TRANSPORT_PROTOCOL_ENUM_UDPTL		1		
#define cOCTVC1_VSPMP_VOC_FAX_TRANSPORT_PROTOCOL_ENUM_RTP		2		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_FAX_MAX_RATE_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_FAX_MAX_RATE_ENUM					tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_FAX_MAX_RATE_ENUM_4800			1		
#define cOCTVC1_VSPMP_VOC_FAX_MAX_RATE_ENUM_9600			3		
#define cOCTVC1_VSPMP_VOC_FAX_MAX_RATE_ENUM_14400			5		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_FAX_ECC_TYPE_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_FAX_ECC_TYPE_ENUM					tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_FAX_ECC_TYPE_ENUM_REDUNDANCY		1		
#define cOCTVC1_VSPMP_VOC_FAX_ECC_TYPE_ENUM_FEC				2		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_FAX_RATE_MANAGEMENT_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_FAX_RATE_MANAGEMENT_ENUM					tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_FAX_RATE_MANAGEMENT_ENUM_LOCAL_TCF		1		
#define cOCTVC1_VSPMP_VOC_FAX_RATE_MANAGEMENT_ENUM_TRANSFERRED_TCF	2		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_FAX_STATE_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_FAX_STATE_ENUM					tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_FAX_STATE_ENUM_INVALID			0		
#define cOCTVC1_VSPMP_VOC_FAX_STATE_ENUM_IDLE				1		
#define cOCTVC1_VSPMP_VOC_FAX_STATE_ENUM_PREPARE			2		
#define cOCTVC1_VSPMP_VOC_FAX_STATE_ENUM_NEGOTIATING		3		
#define cOCTVC1_VSPMP_VOC_FAX_STATE_ENUM_TRAINR				4		
#define cOCTVC1_VSPMP_VOC_FAX_STATE_ENUM_TRAINT				5		
#define cOCTVC1_VSPMP_VOC_FAX_STATE_ENUM_CONNECTED			6		
#define cOCTVC1_VSPMP_VOC_FAX_STATE_ENUM_EOP				7		
#define cOCTVC1_VSPMP_VOC_FAX_STATE_ENUM_PROCINTERRUPT		8		
#define cOCTVC1_VSPMP_VOC_FAX_STATE_ENUM_EOF				9		
#define cOCTVC1_VSPMP_VOC_FAX_STATE_ENUM_PI					10		
#define cOCTVC1_VSPMP_VOC_FAX_STATE_ENUM_DISCONNECT			11		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK				tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_NONE			0		
#define cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_IDLE			((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_FAX_STATE_ENUM_IDLE) )	
#define cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_PREPARE		((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_FAX_STATE_ENUM_PREPARE) )	
#define cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_NEGOTIATING	((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_FAX_STATE_ENUM_NEGOTIATING) )	
#define cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_TRAINR			((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_FAX_STATE_ENUM_TRAINR) )	
#define cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_TRAINT			((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_FAX_STATE_ENUM_TRAINT) )	
#define cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_CONNECTED		((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_FAX_STATE_ENUM_CONNECTED) )	
#define cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_EOP			((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_FAX_STATE_ENUM_EOP) )	
#define cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_PROCINTERRUPT	((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_FAX_STATE_ENUM_PROCINTERRUPT) )	
#define cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_EOF			((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_FAX_STATE_ENUM_EOF) )	
#define cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_PI				((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_FAX_STATE_ENUM_PI) )	
#define cOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK_DISCONNECT		((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_FAX_STATE_ENUM_DISCONNECT) )	

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_FAX_CAP_MASK :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_FAX_CAP_MASK						tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_FAX_CAP_MASK_FILL_BIT_REMOVAL		((tOCT_UINT32)(1<<0) )	
#define cOCTVC1_VSPMP_VOC_FAX_CAP_MASK_TRANSCODING_MMR		((tOCT_UINT32)(1<<1) )	
#define cOCTVC1_VSPMP_VOC_FAX_CAP_MASK_TRANSCODING_JBIG		((tOCT_UINT32)(1<<2) )	

#define cOCTVC1_VSPMP_VOC_DURATION_INFINITE					-1		
#define cOCTVC1_VSPMP_VOC_DURATION_COMPLETE_ENTRY			0xFFFFFFFF	

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_TAP_DATA_ID_ENUM : 	VSPMP VOC TAP data point list.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_TAP_DATA_ID_ENUM						tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_TAP_DATA_ID_ENUM_INVALID				0x1000	
#define cOCTVC1_VSPMP_VOC_TAP_DATA_ID_ENUM_RX_OUTPUT			0x1001	
#define cOCTVC1_VSPMP_VOC_TAP_DATA_ID_ENUM_TX_INPUT				0x1002	
#define cOCTVC1_VSPMP_VOC_TAP_DATA_ID_ENUM_TX_OUTPUT			0x1003	
#define cOCTVC1_VSPMP_VOC_TAP_DATA_ID_ENUM_RX_BEFORE_EC			0x1004	
#define cOCTVC1_VSPMP_VOC_TAP_DATA_ID_ENUM_TX_BEFORE_EC			0x1005	
#define cOCTVC1_VSPMP_VOC_TAP_DATA_ID_ENUM_RX_BEFORE_DETECTION	0x1006	
#define cOCTVC1_VSPMP_VOC_TAP_DATA_ID_ENUM_TX_ENCODED			0x1007	
#define cOCTVC1_VSPMP_VOC_TAP_DATA_ID_ENUM_RX_ENCODED			0x1008	

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM : 	VSPMP VOC TAP context point list.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM						tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_INVALID					0		
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_RX_CODEC					1		
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_TX_CODEC					2		
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_RX_ECHO					3		
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_TX_ECHO					4		
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_PLAYOUT					5		
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_RX_TONE_RELAY				6		
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_TX_TONE_RELAY				7		
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_TX_VAD					8		
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_RX_VAD					9		
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_TONE_DETECTOR				10		
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_TONE_GENERATOR			11		
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_DISPLAY_SVC_DETECTOR		12		
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_DISPLAY_SVC_GENERATOR		13		
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_FSK_DETECTOR				14		
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_FSK_GENERATOR				15		
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_RX_STATE_MANAGER			16		
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_TX_SRTP					17		
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_RX_SRTP					18		
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_RX_VQE					19		
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_TX_VQE					20		
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_V21_DETECTOR				21		
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_TX_ENCAP					22		
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_RX_DECAP					23		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_TAP_DATA_MASK :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_TAP_DATA_MASK						tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_NONE					0		
#define cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_RX_OUTPUT				((tOCT_UINT32)(1<<(cOCTVC1_VSPMP_VOC_TAP_DATA_ID_ENUM_RX_OUTPUT&0xFF)) )	
#define cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_TX_INPUT				((tOCT_UINT32)(1<<(cOCTVC1_VSPMP_VOC_TAP_DATA_ID_ENUM_TX_INPUT&0xFF)) )	
#define cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_TX_OUTPUT				((tOCT_UINT32)(1<<(cOCTVC1_VSPMP_VOC_TAP_DATA_ID_ENUM_TX_OUTPUT&0xFF)) )	
#define cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_RX_BEFORE_EC			((tOCT_UINT32)(1<<(cOCTVC1_VSPMP_VOC_TAP_DATA_ID_ENUM_RX_BEFORE_EC&0xFF)) )	
#define cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_TX_BEFORE_EC			((tOCT_UINT32)(1<<(cOCTVC1_VSPMP_VOC_TAP_DATA_ID_ENUM_TX_BEFORE_EC&0xFF)) )	
#define cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_RX_BEFORE_DETECTION		((tOCT_UINT32)(1<<(cOCTVC1_VSPMP_VOC_TAP_DATA_ID_ENUM_RX_BEFORE_DETECTION&0xFF)) )	
#define cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_TX_ENCODED				((tOCT_UINT32)(1<<(cOCTVC1_VSPMP_VOC_TAP_DATA_ID_ENUM_TX_ENCODED&0xFF)) )	
#define cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_RX_ENCODED				((tOCT_UINT32)(1<<(cOCTVC1_VSPMP_VOC_TAP_DATA_ID_ENUM_RX_ENCODED&0xFF)) )	
#define cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_T38						((tOCT_UINT32)(cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_RX_OUTPUT|cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_TX_INPUT|cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_RX_ENCODED|cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_TX_ENCODED) )	 	/* Represents all data taps required to debug T.38 issues */

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK							tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK_NONE						0		
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK_RX_CODEC					((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_RX_CODEC) )	
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK_TX_CODEC					((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_TX_CODEC) )	
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK_RX_ECHO					((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_RX_ECHO) )	
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK_TX_ECHO					((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_TX_ECHO) )	
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK_PLAYOUT					((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_PLAYOUT) )	
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK_RX_TONE_RELAY			((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_RX_TONE_RELAY) )	
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK_TX_TONE_RELAY			((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_TX_TONE_RELAY) )	
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK_TX_VAD					((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_TX_VAD) )	
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK_RX_VAD					((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_RX_VAD) )	
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK_TONE_DETECTOR			((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_TONE_DETECTOR) )	
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK_TONE_GENERATOR			((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_TONE_GENERATOR) )	
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK_DISPLAY_SVC_DETECTOR		((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_DISPLAY_SVC_DETECTOR) )	
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK_DISPLAY_SVC_GENERATOR	((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_DISPLAY_SVC_GENERATOR) )	
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK_FSK_DETECTOR				((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_FSK_DETECTOR) )	
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK_FSK_GENERATOR			((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_FSK_GENERATOR) )	
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK_RX_STATE_MANAGER			((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_RX_STATE_MANAGER) )	
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK_TX_SRTP					((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_TX_SRTP) )	
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK_RX_SRTP					((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_RX_SRTP) )	
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK_RX_VQE					((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_RX_VQE) )	
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK_TX_VQE					((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_TX_VQE) )	
#define cOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK_V21_DETECTOR				((tOCT_UINT32)(1<<cOCTVC1_VSPMP_VOC_TAP_CONTEXT_ID_ENUM_V21_DETECTOR) )	

#define cOCTVC1_VSPMP_VOC_NUM_VOCODER_GROUPS				8		 	/* Maximum number of vocoder groups supported by the API */
#define cOCTVC1_VSPMP_VOC_VOCODER_TYPE_INVALID				0xFF	 	/* Invalid DSP Vocoder type. */

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_ATTENUATION_ENUM : 	Termination attenuation definitions.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_ATTENUATION_ENUM					tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_ATTENUATION_ENUM_0_DB				0		
#define cOCTVC1_VSPMP_VOC_ATTENUATION_ENUM_MINUS_6_DB		1		
#define cOCTVC1_VSPMP_VOC_ATTENUATION_ENUM_MINUS_12_DB		2		
#define cOCTVC1_VSPMP_VOC_ATTENUATION_ENUM_MINUS_18_DB		3		
#define cOCTVC1_VSPMP_VOC_ATTENUATION_ENUM_MINUS_24_DB		4		
#define cOCTVC1_VSPMP_VOC_ATTENUATION_ENUM_MUTE				16		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_TERM_CNCT_STATE_ENUM : 	Termination connection state.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_TERM_CNCT_STATE_ENUM						tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_TERM_CNCT_STATE_ENUM_DISCONNECTED				0		
#define cOCTVC1_VSPMP_VOC_TERM_CNCT_STATE_ENUM_CONNECTED_TERM			1		
#define cOCTVC1_VSPMP_VOC_TERM_CNCT_STATE_ENUM_CONNECTED_CONFERENCE		2		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_TERM_RECORD_MODE_ENUM : 	Termination voice recording mode.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_TERM_RECORD_MODE_ENUM				tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_TERM_RECORD_MODE_ENUM_RXTX		0		
#define cOCTVC1_VSPMP_VOC_TERM_RECORD_MODE_ENUM_RX			1		
#define cOCTVC1_VSPMP_VOC_TERM_RECORD_MODE_ENUM_TX			2		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_CONFERENCE_TYPE_ENUM : 	DSP Conference Bridge type.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_CONFERENCE_TYPE_ENUM				tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_CONFERENCE_TYPE_ENUM_NORMAL		0		
#define cOCTVC1_VSPMP_VOC_CONFERENCE_TYPE_ENUM_RECORDER		1		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_TYPE_ENUM : 	Display Service Types.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_TYPE_ENUM			tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_TYPE_ENUM_NONE	0x00	
#define cOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_TYPE_ENUM_ETSI	0x01	
#define cOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_TYPE_ENUM_GR30	0x02	
#define cOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_TYPE_ENUM_NTT		0x03	

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_ERROR_TYPE_ENUM : 	Display Service Error Types.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_ERROR_TYPE_ENUM								tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_ERROR_TYPE_ENUM_NONE							0x00	
#define cOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_ERROR_TYPE_ENUM_INVALID_PARITY				0x01	
#define cOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_ERROR_TYPE_ENUM_NO_MESSAGE_AFTER_MARK_BITS	0x02	
#define cOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_ERROR_TYPE_ENUM_INVALID_LENGTH				0x03	
#define cOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_ERROR_TYPE_ENUM_CHECKSUM_ERROR				0x04	

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_EVT_MASK :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_EVT_MASK			tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_EVT_MASK_NONE		0		
#define cOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_EVT_MASK_FSK		((tOCT_UINT32)(1<<0) )	

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_CONFERENCE_PARTICIPANT_GROUP_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_CONFERENCE_PARTICIPANT_GROUP_ENUM				tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_CONFERENCE_PARTICIPANT_GROUP_ENUM_BASIC		0		
#define cOCTVC1_VSPMP_VOC_CONFERENCE_PARTICIPANT_GROUP_ENUM_SUPERVISED	1		
#define cOCTVC1_VSPMP_VOC_CONFERENCE_PARTICIPANT_GROUP_ENUM_SUPERVISOR	2		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_TRAU_FRAMER1_SAMPLING_PERIOD_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_TRAU_FRAMER1_SAMPLING_PERIOD_ENUM			tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_TRAU_FRAMER1_SAMPLING_PERIOD_ENUM_5MS		0		
#define cOCTVC1_VSPMP_VOC_TRAU_FRAMER1_SAMPLING_PERIOD_ENUM_10MS	1		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_HDLC_TERM_FRAMING_MODE_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_HDLC_TERM_FRAMING_MODE_ENUM				tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_HDLC_TERM_FRAMING_MODE_ENUM_SYNCHRONOUS	0		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_HDLC_TERM_FCS_LENGTH_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_HDLC_TERM_FCS_LENGTH_ENUM			tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_HDLC_TERM_FCS_LENGTH_ENUM_16_BIT	0		

/*-------------------------------------------------------------------------------------
 	CAS definitions.
-------------------------------------------------------------------------------------*/

#define cOCTVC1_VSPMP_VOC_OBJ_TYPE_CAS						(0x0003|cOCTVC1_HANDLE_BASE_OBJ_TYPE_VSPMP_VOC)	
#define cOCTVC1_VSPMP_VOC_CAS_TERM_MAX_NUM_CHAN				30		
#define cOCTVC1_VSPMP_VOC_CAS_TERM_E1_NUM_CHAN				30		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_CAS_TERM_ALARM_MASK :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_CAS_TERM_ALARM_MASK				tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_CAS_TERM_ALARM_MASK_DISABLE		((tOCT_UINT32)(0<<0) )	
#define cOCTVC1_VSPMP_VOC_CAS_TERM_ALARM_MASK_ENABLE_E1		((tOCT_UINT32)(1<<0) )	

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_CAS_TERM_TRUNK_TYPE_ENUM : 	CAS TDM trunk type.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_CAS_TERM_TRUNK_TYPE_ENUM			tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_CAS_TERM_TRUNK_TYPE_ENUM_E1		0		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_CAS_TERM_EVT_MASK : 	CAS TDM trunk type.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_CAS_TERM_EVT_MASK					tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_CAS_TERM_EVT_MASK_NONE				0		
#define cOCTVC1_VSPMP_VOC_CAS_TERM_EVT_MASK_ALL					0xFFFFFFFF	
#define cOCTVC1_VSPMP_VOC_CAS_TERM_EVT_MASK_SYNCHRONIZATION		((tOCT_UINT32)(1<<0) )	
#define cOCTVC1_VSPMP_VOC_CAS_TERM_EVT_MASK_REMOTE_ALARM		((tOCT_UINT32)(1<<1) )	
#define cOCTVC1_VSPMP_VOC_CAS_TERM_EVT_MASK_CAS_CHANGE			((tOCT_UINT32)(1<<2) )	
#define cOCTVC1_VSPMP_VOC_CAS_TERM_EVT_MASK_PLAYOUT_STOP		((tOCT_UINT32)(1<<3) )	

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_CAS_TERM_BIT_MASK :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_CAS_TERM_BIT_MASK					tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_CAS_TERM_BIT_MASK_A				((tOCT_UINT32)(1<<3) )	
#define cOCTVC1_VSPMP_VOC_CAS_TERM_BIT_MASK_B				((tOCT_UINT32)(1<<2) )	
#define cOCTVC1_VSPMP_VOC_CAS_TERM_BIT_MASK_C				((tOCT_UINT32)(1<<1) )	
#define cOCTVC1_VSPMP_VOC_CAS_TERM_BIT_MASK_D				((tOCT_UINT32)(1<<0) )	
#define cOCTVC1_VSPMP_VOC_CAS_TERM_BIT_MASK_ALL				0xFFFFFFFF	

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_CAS_TERM_CHANNEL_CAS_DATA

 Members:
	ulChannelNumber
	ulPreviousValue
	ulNewValue
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	ulChannelNumber;
	tOCT_UINT32	ulPreviousValue;
	tOCT_UINT32	ulNewValue;

} tOCTVC1_VSPMP_VOC_CAS_TERM_CHANNEL_CAS_DATA;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_CAS_PLAYOUT_ENTRY

 Members:
	ulTxChannelValue
		Range:		[0x1..0xF]
 		The CAS channel bits values transmitted on the TDM TX timeslot.
	ulDurationMs
		Range:		[2..10000]
 		The duration of the CAS playout entry in milliseconds. The duration must be a 2
 		ms multiple.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	ulTxChannelValue;
	tOCT_UINT32	ulDurationMs;

} tOCTVC1_VSPMP_VOC_CAS_PLAYOUT_ENTRY;

#define cOCTVC1_VSPMP_VOC_MAX_NUM_CAS_PLAYOUT_ENTRY			16		
#define cOCTVC1_VSPMP_VOC_MAX_NUM_CAS_PLAYOUT_REPEAT		16		

/*-------------------------------------------------------------------------------------
 	Echo definitions.
-------------------------------------------------------------------------------------*/
/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_EC_COMFORT_NOISE_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_EC_COMFORT_NOISE_ENUM				tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_EC_COMFORT_NOISE_ENUM_OFF			0		
#define cOCTVC1_VSPMP_VOC_EC_COMFORT_NOISE_ENUM_ON			1		
#define cOCTVC1_VSPMP_VOC_EC_COMFORT_NOISE_ENUM_G168		2		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_EC_ADAPTIVE_FILTER_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_EC_ADAPTIVE_FILTER_ENUM			tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_EC_ADAPTIVE_FILTER_ENUM_ENABLE	0		
#define cOCTVC1_VSPMP_VOC_EC_ADAPTIVE_FILTER_ENUM_INHIBIT	1		
#define cOCTVC1_VSPMP_VOC_EC_ADAPTIVE_FILTER_ENUM_DISABLE	2		 	/* Should only be used for testing. */

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_EC_MODE_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_EC_MODE_ENUM						tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_EC_MODE_ENUM_DISABLE				0		
#define cOCTVC1_VSPMP_VOC_EC_MODE_ENUM_LINE_ECHO			1		
#define cOCTVC1_VSPMP_VOC_EC_MODE_ENUM_ACOUSTIC_ECHO		2		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_EC_NLP_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_EC_NLP_ENUM						tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_EC_NLP_ENUM_DISABLE				0		
#define cOCTVC1_VSPMP_VOC_EC_NLP_ENUM_ENABLE				1		
#define cOCTVC1_VSPMP_VOC_EC_NLP_ENUM_G168_OFF				2		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_EC_SAMPLE_RATE_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_EC_SAMPLE_RATE_ENUM					tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_EC_SAMPLE_RATE_ENUM_8K_SAMPLE_SEC		0		
#define cOCTVC1_VSPMP_VOC_EC_SAMPLE_RATE_ENUM_16K_SAMPLE_SEC	1		

#define cOCTVC1_VSPMP_VOC_EC_VERSION_MAX_SIZE				64		
#define cOCTVC1_VSPMP_VOC_EC_MAX_PKTLENTH_SUPPORTED			400		
#define cOCTVC1_VSPMP_VOC_EC_PKT_JITTER_BETWEEN_SIN_RIN		5		
#define cOCTVC1_VSPMP_VOC_EC_MAX_TAIL_SUPPORTED				20		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_VQE_RX_LEVEL_CONTROL_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_VQE_RX_LEVEL_CONTROL_ENUM					tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_VQE_RX_LEVEL_CONTROL_ENUM_DISABLE			0		
#define cOCTVC1_VSPMP_VOC_VQE_RX_LEVEL_CONTROL_ENUM_MANUAL			1		
#define cOCTVC1_VSPMP_VOC_VQE_RX_LEVEL_CONTROL_ENUM_AUTOMATIC		2		
#define cOCTVC1_VSPMP_VOC_VQE_RX_LEVEL_CONTROL_ENUM_AUTOMATIC_G169	3		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_VQE_TX_LEVEL_CONTROL_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_VSPMP_VOC_VQE_TX_LEVEL_CONTROL_ENUM							tOCT_UINT32

#define cOCTVC1_VSPMP_VOC_VQE_TX_LEVEL_CONTROL_ENUM_DISABLE						0		
#define cOCTVC1_VSPMP_VOC_VQE_TX_LEVEL_CONTROL_ENUM_MANUAL						1		
#define cOCTVC1_VSPMP_VOC_VQE_TX_LEVEL_CONTROL_ENUM_AUTOMATIC					2		
#define cOCTVC1_VSPMP_VOC_VQE_TX_LEVEL_CONTROL_ENUM_AUTOMATIC_G169				3		
#define cOCTVC1_VSPMP_VOC_VQE_TX_LEVEL_CONTROL_ENUM_HIGH_LEVEL_COMPENSATION		4		

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_TERM_CNCT_INFO

 Members:
	ulConnectionState
 		Connnection state
	hConnectedObj
 		Handle of the object connected to this object.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_VSPMP_VOC_TERM_CNCT_STATE_ENUM	ulConnectionState;
	tOCTVC1_HANDLE							hConnectedObj;

} tOCTVC1_VSPMP_VOC_TERM_CNCT_INFO;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_AMR_CONFIG

 Members:
	ulModeSetMask
	ulModeChangeNeighborFlag
	ulModeChangePeriod
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_VSPMP_VOC_AMR_MODE_MASK	ulModeSetMask;
	tOCT_BOOL32						ulModeChangeNeighborFlag;
	tOCT_UINT32						ulModeChangePeriod;

} tOCTVC1_VSPMP_VOC_AMR_CONFIG;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_EVRC_CONFIG

 Members:
	ulTxMaxRate
	ulTxMinRate
	ulTxFormat
	ulTxModeRequest
	ulTxInterleaveLength
	ulTxBundlingValue
	ulTxEncdrConfigMask
	ulTxAnchorOperatingPoint
		Range:		[0..3]
		Default:	2
 		Anchor operating point of the encoder
	ulTxMode
		Default:	cOCTVC1_VSPMP_VOC_EVRC_MODE_MANUAL
 		Capacity operating point of the encoder
	ulTxDtxMin
		Range:		[0..255]
		Default:	12
 		Indicates the minimum DTX update interval in number of frames. See section 6.1
 		of RFC4788.
	ulTxDtxMax
		Range:		[0..255]
		Default:	32
 		Indicates the maximum DTX update interval in number of frames. See section 6.1
 		of RFC4788.
	ulTxDtxHangover
		Range:		[0..255]
		Default:	1
 		Indicates the number of consecutive silence frames transmitted at the end of
 		an active speech interval but before the DTX interval begins. See section 6.1
 		of RFC4788.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_VSPMP_VOC_EVRC_RATE_ENUM			ulTxMaxRate;
	tOCTVC1_VSPMP_VOC_EVRC_RATE_ENUM			ulTxMinRate;
	tOCTVC1_VSPMP_VOC_EVRC_FMT_ENUM				ulTxFormat;
	tOCT_UINT32									ulTxModeRequest;
	tOCT_UINT32									ulTxInterleaveLength;
	tOCT_UINT32									ulTxBundlingValue;
	tOCTVC1_VSPMP_VOC_EVRC_TX_ENCDR_CONFIG_MASK	ulTxEncdrConfigMask;
	tOCT_UINT32									ulTxAnchorOperatingPoint;
	tOCT_UINT32									ulTxMode;
	tOCT_UINT32									ulTxDtxMin;
	tOCT_UINT32									ulTxDtxMax;
	tOCT_UINT32									ulTxDtxHangover;

} tOCTVC1_VSPMP_VOC_EVRC_CONFIG;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_SILK_CONFIG

 Members:
	ulTxMaxInternalSamplingFrequency
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_VSPMP_VOC_SAMPLING_FREQ_ENUM	ulTxMaxInternalSamplingFrequency;

} tOCTVC1_VSPMP_VOC_SILK_CONFIG;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_OPUS_CONFIG

 Members:
	ulTxInBandFecFlag
	ulTxExpectedPacketLossPercent
	ulRxInBandFecFlag
	ulTxSamplingFrequency
	ulRxSamplingFrequency
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_BOOL32								ulTxInBandFecFlag;
	tOCT_UINT32								ulTxExpectedPacketLossPercent;
	tOCT_BOOL32								ulRxInBandFecFlag;
	tOCTVC1_VSPMP_VOC_SAMPLING_FREQ_ENUM	ulTxSamplingFrequency;
	tOCTVC1_VSPMP_VOC_SAMPLING_FREQ_ENUM	ulRxSamplingFrequency;

} tOCTVC1_VSPMP_VOC_OPUS_CONFIG;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_TTY_CONFIG

 Members:
	ulMode
	ulBaudRate
	ulTxBufferingDelayMs
	ulTxStopBitLength
	lTxEnergyLevelDbm0
	ulTxRedundancyDepth
 		Number of RFC 2198 redundant blocks to use along with TTY relay (RFC 4103)
	ulInbandMissingTextMarker
		Default:	0x0000003F
 		Character to be inserted in place of a non-Baudot character to be regenerated.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_VSPMP_VOC_TTY_MODE_ENUM			ulMode;
	tOCTVC1_VSPMP_VOC_TTY_BAUD_RATE_ENUM	ulBaudRate;
	tOCT_UINT32								ulTxBufferingDelayMs;
	tOCT_UINT32								ulTxStopBitLength;
	tOCT_INT32								lTxEnergyLevelDbm0;
	tOCT_UINT32								ulTxRedundancyDepth;
	tOCT_UINT32								ulInbandMissingTextMarker;

} tOCTVC1_VSPMP_VOC_TTY_CONFIG;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_CLEAR_CHANNEL_CONFIG

 Members:
	ulRxSilenceFillingPattern
		Default:	0xff
 		8-bit pattern to generate on TDM when an underrun occurs or at callback time
 		when no packet is received on PKT side
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	ulRxSilenceFillingPattern;

} tOCTVC1_VSPMP_VOC_CLEAR_CHANNEL_CONFIG;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_TONE_DETECTOR_ENTRY

 Members:
	ulToneType
		Default:	cOCTVC1_TONE_ID_ENUM_TYPE_INVALID
 		Tone Identifier.
	ulEventMask
		Default:	cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_PRESENT
 		API tone event mask, used to specify which API events must be generated.
	ulBargeInFlag
		Default:	cOCT_FALSE
 		When set to cOCT_TRUE, detection of the tone will automatically stop any
 		playout on the termination
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_TONE_ID_ENUM			ulToneType;
	tOCTVC1_VSPMP_VOC_TONE_EVT_MASK	ulEventMask;
	tOCT_BOOL32						ulBargeInFlag;

} tOCTVC1_VSPMP_VOC_TONE_DETECTOR_ENTRY;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_FREQUENCY_FILTER

 Members:
	ulDeviationIn
		Range:		[10..50]
		Default:	10
 		Deviation, in per mil, above and below the central frequency.
	ulDeviationOut
		Range:		[10..100]
		Default:	30
 		Deviation, in per mil, around the range of frequencies valid for the tone in
 		which the tone may be considered valid.
	lLevelMinIn
		Range:		[-40..-9]
		Default:	-20
 		Minimum level required for the tone to be considered valid.
	lLevelMinOut
		Range:		[-40..-9]
		Default:	-20
 		Maximum level for which the tone is considered invalid.
	lSnrMinIn
		Range:		[-9..0]
		Default:	-3
 		Minimum signal-to-noise ratio required for the tone to be considered valid.
	lSnrMinOut
		Range:		[-9..0]
		Default:	-3
 		Maximum signal-to-noise ratio for which the tone is considered invalid.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	ulDeviationIn;
	tOCT_UINT32	ulDeviationOut;
	tOCT_INT32	lLevelMinIn;
	tOCT_INT32	lLevelMinOut;
	tOCT_INT32	lSnrMinIn;
	tOCT_INT32	lSnrMinOut;

} tOCTVC1_VSPMP_VOC_FREQUENCY_FILTER;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_USER_TONE_DETECTION

 Members:
	ulPositiveTwist
		Range:		[0..24]
		Default:	5
 		Maximum value by which the high frequency energy level can surpass the low
 		frequency energy level.
	ulNegativeTwist
		Range:		[0..24]
		Default:	9
 		Maximum value by which the low frequency energy level can surpass the high
 		frequency energy level.
	ulMinDurationMs
		Range:		[10..2000]
		Default:	23
 		The number of milliseconds for which the tone must be present to be considered
 		valid
	ulMaxInterruptionMs
		Range:		[0..20]
		Default:	10
 		Longest interruption tolerated without considering the tone as terminated.
	aFrequencyFilter
 		Array of frequency configuration structures.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32							ulPositiveTwist;
	tOCT_UINT32							ulNegativeTwist;
	tOCT_UINT32							ulMinDurationMs;
	tOCT_UINT32							ulMaxInterruptionMs;
	tOCTVC1_VSPMP_VOC_FREQUENCY_FILTER	aFrequencyFilter[2];

} tOCTVC1_VSPMP_VOC_USER_TONE_DETECTION;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_USER_TONE_PLAYOUT

 Members:
	lTwist
		Range:		[-24..24]
		Default:	0
 		Difference in energy between ulFrequency0 and ulFrequency1
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_INT32	lTwist;

} tOCTVC1_VSPMP_VOC_USER_TONE_PLAYOUT;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_PROFILE_MC

 Members:
	ulRxJitterMode
	ulRxJitterMaxPdv
	ulRxJitterInitialDelay
	ulRxJitterMinDelay
	ulRxJitterUnderrunLead
	ulRxJitterOverrunLead
	ulRxJitterDelayDecreaseRatio
	ulRxJitterDelayIncreaseMax
	ulTxAmrFormat
	ulAmrPayloadFormatMask
		Default:	cOCTVC1_VSPMP_VOC_AMR_PAYLOAD_FMT_MASK_OCTET_ALIGN
 		Specify payload format that should be used by Amr vocoders: -Octet-Align: (RFC
 		4867) Align CMR, Tables of content and frames on octet boundaries
	ulTxG726Format
	ulTxG729_1Format
	ulRxG729_1MaxRate
		Range:		[0..11]
		Default:	11
	ulTxFrFormat
	ulTxCmrValue
	AmrConfig
	EvrcConfig
	SilkConfig
	OpusConfig
	TtyConfig
	ClearChannelConfig
	ulPcmLaw
	ulVbdPktEncodingEnableFlag
	ulTxEnableSilenceSuppressionFlag
	ulTxSidFlag
	ulTxSidRefreshIntervalMs
	ulTxSidRefreshEnergyThreshold
	ulTxNumScnCoefficients
	lVadThresholdDbm0
	ulRxCngFlag
	ulRxPlcEnableFlag
	ulRxVbdAutoSwitchMask
	ulRxFaxAutoSwitchMode
	ulRxPktStateAutoSwitchEnableFlag
	ulAutoSwitchFallbackTimer
	ulFaxTransportProtocol
	ulFaxMaxRate
	ulFaxMaxJitter
		Range:		[0..300]
		Default:	200
	ulFaxEccType
	ulFaxEccDepthSignal
	ulFaxEccDepthData
	ulFaxRateManagement
	ulFaxVersion
	ulFaxEcmEnableFlag
	ulTxToneModeMask
	ulTxToneRemovalMask
		Default:	0
 		This parameter defines the behavior of the tone removal algorithm in
 		transmission.
	ulRxToneRemovalFlag
		Default:	cOCT_FALSE
	ulTxToneRelayConfigMask
	ulTxToneRelayRefreshMs
	lTxToneRegenLowFreqLevelDbm0
	lTxToneRegenHighFreqLevelDbm0
	ulTxToneRegenOnTimeMs
	ulTxToneRegenOffTimeMs
	ulRxToneDetectDtmfTwistPositiveDb
	ulRxToneDetectDtmfTwistNegativeDb
	ulTxHighPassFilterFlag
	ulRxPostFilterFlag
	ulLowBitstreamFlag
	ulRxLowDelayFlag
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_VSPMP_VOC_JITTER_ENUM					ulRxJitterMode;
	tOCT_UINT32										ulRxJitterMaxPdv;
	tOCT_UINT32										ulRxJitterInitialDelay;
	tOCT_UINT32										ulRxJitterMinDelay;
	tOCT_UINT32										ulRxJitterUnderrunLead;
	tOCT_UINT32										ulRxJitterOverrunLead;
	tOCT_UINT32										ulRxJitterDelayDecreaseRatio;
	tOCT_UINT32										ulRxJitterDelayIncreaseMax;
	tOCTVC1_VSPMP_VOC_AMR_FMT_ENUM					ulTxAmrFormat;
	tOCTVC1_VSPMP_VOC_AMR_PAYLOAD_FMT_MASK			ulAmrPayloadFormatMask;
	tOCTVC1_VSPMP_VOC_G726_FMT_ENUM					ulTxG726Format;
	tOCTVC1_VSPMP_VOC_G729_1_FMT_ENUM				ulTxG729_1Format;
	tOCT_UINT32										ulRxG729_1MaxRate;
	tOCTVC1_VSPMP_VOC_FR_FMT_ENUM					ulTxFrFormat;
	tOCT_UINT32										ulTxCmrValue;
	tOCTVC1_VSPMP_VOC_AMR_CONFIG					AmrConfig;
	tOCTVC1_VSPMP_VOC_EVRC_CONFIG					EvrcConfig;
	tOCTVC1_VSPMP_VOC_SILK_CONFIG					SilkConfig;
	tOCTVC1_VSPMP_VOC_OPUS_CONFIG					OpusConfig;
	tOCTVC1_VSPMP_VOC_TTY_CONFIG					TtyConfig;
	tOCTVC1_VSPMP_VOC_CLEAR_CHANNEL_CONFIG			ClearChannelConfig;
	tOCTVC1_VSPMP_VOC_PCM_ENUM						ulPcmLaw;
	tOCT_BOOL32										ulVbdPktEncodingEnableFlag;
	tOCT_BOOL32										ulTxEnableSilenceSuppressionFlag;
	tOCT_BOOL32										ulTxSidFlag;
	tOCT_UINT32										ulTxSidRefreshIntervalMs;
	tOCT_UINT32										ulTxSidRefreshEnergyThreshold;
	tOCT_UINT32										ulTxNumScnCoefficients;
	tOCT_INT32										lVadThresholdDbm0;
	tOCT_BOOL32										ulRxCngFlag;
	tOCT_BOOL32										ulRxPlcEnableFlag;
	tOCTVC1_VSPMP_VOC_VBD_AUTO_SWITCH_MASK			ulRxVbdAutoSwitchMask;
	tOCTVC1_VSPMP_VOC_FAX_AUTO_SWITCH_ENUM			ulRxFaxAutoSwitchMode;
	tOCT_BOOL32										ulRxPktStateAutoSwitchEnableFlag;
	tOCT_UINT32										ulAutoSwitchFallbackTimer;
	tOCTVC1_VSPMP_VOC_FAX_TRANSPORT_PROTOCOL_ENUM	ulFaxTransportProtocol;
	tOCTVC1_VSPMP_VOC_FAX_MAX_RATE_ENUM				ulFaxMaxRate;
	tOCT_UINT32										ulFaxMaxJitter;
	tOCTVC1_VSPMP_VOC_FAX_ECC_TYPE_ENUM				ulFaxEccType;
	tOCT_UINT32										ulFaxEccDepthSignal;
	tOCT_UINT32										ulFaxEccDepthData;
	tOCTVC1_VSPMP_VOC_FAX_RATE_MANAGEMENT_ENUM		ulFaxRateManagement;
	tOCT_UINT32										ulFaxVersion;
	tOCT_BOOL32										ulFaxEcmEnableFlag;
	tOCTVC1_VSPMP_VOC_TONE_MODE_MASK				ulTxToneModeMask;
	tOCTVC1_VSPMP_VOC_TONE_REMOVAL_MASK				ulTxToneRemovalMask;
	tOCT_BOOL32										ulRxToneRemovalFlag;
	tOCTVC1_VSPMP_VOC_TX_TONE_RELAY_CONFIG_MASK		ulTxToneRelayConfigMask;
	tOCT_UINT32										ulTxToneRelayRefreshMs;
	tOCT_INT32										lTxToneRegenLowFreqLevelDbm0;
	tOCT_INT32										lTxToneRegenHighFreqLevelDbm0;
	tOCT_UINT32										ulTxToneRegenOnTimeMs;
	tOCT_UINT32										ulTxToneRegenOffTimeMs;
	tOCT_UINT32										ulRxToneDetectDtmfTwistPositiveDb;
	tOCT_UINT32										ulRxToneDetectDtmfTwistNegativeDb;
	tOCT_BOOL32										ulTxHighPassFilterFlag;
	tOCT_BOOL32										ulRxPostFilterFlag;
	tOCT_BOOL32										ulLowBitstreamFlag;
	tOCT_BOOL32										ulRxLowDelayFlag;

} tOCTVC1_VSPMP_VOC_PROFILE_MC;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_PROFILE_EC

 Members:
	ulNlpOperationMode
	ulAfOperationMode
	ulTailDisplacement
	ulTailLength
	ulComfortNoiseMode
	lDefaultErlDb
	ulEchoType
	ulNlpThreshold
		Range:		[0..15]
		Default:	12
 		Adjusts the NLP compensation sensitivity for non-linearity in the echo path
 		signal. The default value will work for most applications. This parameter must
 		be modified with caution because it can have a major negative impact on the
 		resulting voice quality.
	ulSinSODEnableFlag
		Default:	cOCT_FALSE
 		Enables the Sin Signal Onset Detection algorithm.
	ulMaxERLE
		Range:		[24..54]
		Default:	30
 		Maximum echo return loss enhancement.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_VSPMP_VOC_EC_NLP_ENUM				ulNlpOperationMode;
	tOCTVC1_VSPMP_VOC_EC_ADAPTIVE_FILTER_ENUM	ulAfOperationMode;
	tOCT_UINT32									ulTailDisplacement;
	tOCT_UINT32									ulTailLength;
	tOCTVC1_VSPMP_VOC_EC_COMFORT_NOISE_ENUM		ulComfortNoiseMode;
	tOCT_INT32									lDefaultErlDb;
	tOCTVC1_VSPMP_VOC_EC_MODE_ENUM				ulEchoType;
	tOCT_UINT32									ulNlpThreshold;
	tOCT_BOOL32									ulSinSODEnableFlag;
	tOCT_UINT32									ulMaxERLE;

} tOCTVC1_VSPMP_VOC_PROFILE_EC;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_PROFILE_VQE

 Members:
	ulToneDisablerFlag
		Default:	cOCT_FALSE
 		Whether or not the echo canceller is disabled by 2100Hz tones and other
 		signaling tones.
	ulToneDisablerActivationDelay
		Range:		[300..5100]
		Default:	300
 		After the data transmission is complete, this parameter specifies the required
 		silence period, in milliseconds, before the re-activation of the VQE features.
 		The value is specified in increments of 20 milliseconds.
	ulDcOffsetRemovalFlag
		Default:	cOCT_FALSE
 		Controls the activation of the DC Offset Removal module. This module removes
 		the DC component from both the Rx and Tx signals. This improves the performance
 		of the echo canceller and should always be left on. It is typically turned off
 		to perform bypass tests.
	ulTxLevelControlMode
		Default:	cOCTVC1_VSPMP_VOC_VQE_TX_LEVEL_CONTROL_ENUM_DISABLE
 		This parameter represents the level control applied to the Tx direction of the
 		termination.
	lTxLevelControlGainDb
		Range:		[-24..24]
		Default:	0
 		Controls the gain applied to the Tx signal when ulTxLevelControlMode is set to
 		cOCTVC1_VSPMP_VOC_VQE_TX_LEVEL_CONTROL_ENUM_MANUAL. This parameter must be
 		specified in increments of 3 dB.
	lTxAutomaticLevelControlTargetDbm0
		Range:		[-42..-6]
		Default:	-21
 		The target level, in dBm0, to be reached on the Tx signal when
 		ulTxLevelControlMode is set to
 		cOCTVC1_VSPMP_VOC_VQE_TX_LEVEL_CONTROL_ENUM_AUTOMATIC or
 		cOCTVC1_VSPMP_VOC_VQE_TX_LEVEL_CONTROL_ENUM_AUTOMATIC_G169. This parameter must
 		be specified in increments of 1 dBm0.
	lTxHighLevelCompensationThresholdDbm0
		Range:		[-30..0]
		Default:	-12
 		The level, in dBm0, at which the HLC starts reducing the signal when
 		ulTxLevelControlMode is set to
 		cOCTVC1_VSPMP_VOC_VQE_TX_LEVEL_CONTROL_ENUM_HIGH_LEVEL_COMPENSATION. This
 		parameter must be specified in increments of 1 dBm0.
	ulRxLevelControlMode
		Default:	cOCTVC1_VSPMP_VOC_VQE_RX_LEVEL_CONTROL_ENUM_DISABLE
 		This parameter represents the level control applied to the Rx direction of the
 		termination.
	lRxLevelControlGainDb
		Range:		[-24..24]
		Default:	0
 		Controls the gain applied to the Rx signal when ulRxLevelControlMode is set to
 		cOCTVC1_VSPMP_VOC_VQE_RX_LEVEL_CONTROL_ENUM_MANUAL. This parameter must be
 		specified in increments of 3 dB.
	lRxAutomaticLevelControlTargetDbm0
		Range:		[-42..-6]
		Default:	-21
 		The target level, in dBm0, to be reached on the Rx signal when
 		ulRxLevelControlMode is set to
 		cOCTVC1_VSPMP_VOC_VQE_RX_LEVEL_CONTROL_ENUM_AUTOMATIC or
 		cOCTVC1_VSPMP_VOC_VQE_RX_LEVEL_CONTROL_ENUM_AUTOMATIC_G169. This parameter must
 		be specified in increments of 1 dBm0.
	ulTxGainCompressionFlag
		Default:	cOCT_FALSE
 		Controls the activation Tx gain compression module.
	lTxGainCompressionThresholdDbm0
		Range:		[-45..0]
		Default:	-6
 		The level, in dBm0, at which the Gain Compression starts reducing the signal
 		when ulTxGainCompressionFlag is set to cOCT_TRUE. This parameter must be
 		specified in increments of 1 dBm0.
	ulRxNaturalListenerEnhancementFlag
		Default:	cOCT_FALSE
 		Controls the Rx natural listener enhancement module. The natural listener
 		enhancement algorithm adjusts the voice level of the Rx talker so that it is
 		higher than the Tx voice level by n dB, where n is given by
 		lNaturalListenerEnhancementDb.
	lRxNaturalListenerEnhancementdB
		Range:		[0..24]
		Default:	0
 		The Rx natural listener enhancement gain to apply. This value determines by how
 		many dBs the user wants the Rx voice to be above the Tx voice level. This will
 		result in the signal on Rx being amplified so that the level of the voice on Rx
 		is louder than the voice on Tx by lNaturalListenerEnhancementdB dB.
	ulRxAutomaticListenerEnhancementFlag
		Default:	cOCT_FALSE
 		Controls the Rx automatic listener enhancement module. This feature adjusts the
 		level of the Rx Path to compensate for loud noise present in the environment of
 		the listener. This amplifies the signal on Rx being amplified so that the level
 		of the voice on the Rx signal is louder than the noise on Tx by the value of
 		lAutomaticListenerEnhancementDb dB. Only a gain can be applied and no
 		attenuation of the signal at Rx is possible.
	lRxAutomaticListenerEnhancementdB
		Range:		[0..24]
		Default:	0
 		The Rx automatic listener enhancement gain to apply. This feature adjusts the
 		level of the Rx Path to compensate for loud noise present in the environment of
 		the listener. Only a gain can be applied and no attenuation of the signal at Rx
 		is possible.
	ulRxAdaptiveNoiseReductionFlag
		Default:	cOCT_FALSE
 		Controls the activation of the Adaptive Noise Reduction module. Enabling this
 		feature will remove the noise present while leaving voice intact.
	lRxAnrSnrEnhancementDb
		Range:		[6..24]
		Default:	12
 		The attenuation in dB applied when noise is detected at Rx and
 		ulRxAdaptiveNoiseReductionFlag is set to cOCT_TRUE. This parameter must be
 		specified in multiples of 6dB.
	ulRxNoiseBleachingFlag
		Default:	cOCT_FALSE
 		This module implements a noise reduction algorithm that completely removes all
 		background noise present during silence periods. The
 		ulRxAdaptiveNoiseReductionFlag must be set to cOCT_TRUE for this feature to
 		work.
	ulRxVoiceActivityDetectorEnableFlag
		Default:	cOCT_FALSE
 		Controls the activation of the voice activity detector in the RX direction.
 		Note that if the termination's jitter mode is
 		cOCTVC1_VSPMP_VOC_JITTER_ENUM_ADAPTIVE, the termination is connected to a
 		conference bridge, or has been configured to perform operating state
 		auto-switching, the feature is always on.
	ulFreqEnergyAvgWeightLog2
		Range:		[0..16]
		Default:	0
 		Power of 2 used as weight of new samples in averaging of lRxLowFreqEnergyDbm0
 		and lRxHighFreqEnergyDbm0 VQE stats. Every 10 ms, the total energy is averaged
 		according to the following formula: New_Average = (Old_Average *
 		(2^ulFreqEnergyAvgWeightLog2 - 1) + Current_Energy)/2^ulFreqEnergyAvgWeightLog2
 		Setting this value to 0 disables the computation of lRxLowFreqEnergyDbm0 and
 		lRxHighFreqEnergyDbm0.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_BOOL32									ulToneDisablerFlag;
	tOCT_UINT32									ulToneDisablerActivationDelay;
	tOCT_BOOL32									ulDcOffsetRemovalFlag;
	tOCTVC1_VSPMP_VOC_VQE_TX_LEVEL_CONTROL_ENUM	ulTxLevelControlMode;
	tOCT_INT32									lTxLevelControlGainDb;
	tOCT_INT32									lTxAutomaticLevelControlTargetDbm0;
	tOCT_INT32									lTxHighLevelCompensationThresholdDbm0;
	tOCTVC1_VSPMP_VOC_VQE_RX_LEVEL_CONTROL_ENUM	ulRxLevelControlMode;
	tOCT_INT32									lRxLevelControlGainDb;
	tOCT_INT32									lRxAutomaticLevelControlTargetDbm0;
	tOCT_BOOL32									ulTxGainCompressionFlag;
	tOCT_INT32									lTxGainCompressionThresholdDbm0;
	tOCT_BOOL32									ulRxNaturalListenerEnhancementFlag;
	tOCT_INT32									lRxNaturalListenerEnhancementdB;
	tOCT_BOOL32									ulRxAutomaticListenerEnhancementFlag;
	tOCT_INT32									lRxAutomaticListenerEnhancementdB;
	tOCT_BOOL32									ulRxAdaptiveNoiseReductionFlag;
	tOCT_INT32									lRxAnrSnrEnhancementDb;
	tOCT_BOOL32									ulRxNoiseBleachingFlag;
	tOCT_BOOL32									ulRxVoiceActivityDetectorEnableFlag;
	tOCT_UINT32									ulFreqEnergyAvgWeightLog2;

} tOCTVC1_VSPMP_VOC_PROFILE_VQE;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_PROFILE_DEBUG

 Members:
	ulTapDurationMs
		Range:		[1000..]
		Default:	1000
 		Duration in milliseconds of the tap
	ulTapDataMask
 		Tap point(s) to save in the tap buffer.
	ulTapCtxMask
 		Contexts to save in the tap buffer.
	ulTapWrapEnableFlag
 		Indicate whether the tap buffer can wrap wehen full
	ulTraceMask
		Default:	cOCTVC1_LOG_TRACE_MASK_NONE
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32							ulTapDurationMs;
	tOCTVC1_VSPMP_VOC_TAP_DATA_MASK		ulTapDataMask;
	tOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK	ulTapCtxMask;
	tOCT_BOOL32							ulTapWrapEnableFlag;
	tOCTVC1_LOG_TRACE_MASK				ulTraceMask;

} tOCTVC1_VSPMP_VOC_PROFILE_DEBUG;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_TERM_TONE_CURSOR
 		Tone Info Get structure.

 Members:
	hTerm
 		Termination handle.
	ulGetMode
		Default:	cOCTVC1_OBJECT_CURSOR_ENUM_SUB_OBJECT_FIRST
	ulToneType
		Default:	cOCTVC1_TONE_ID_ENUM_TYPE_INVALID
 		Tone Identifier.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_HANDLE				hTerm;
	tOCTVC1_OBJECT_CURSOR_ENUM	ulGetMode;
	tOCTVC1_TONE_ID_ENUM		ulToneType;

} tOCTVC1_VSPMP_VOC_TERM_TONE_CURSOR;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_PLAYOUT_ENTRY
 		Playout object entry.

 Members:
	hEntry
		Default:	0
 		Object identifier (buffer or tone)
	ulEntryIndex
		Range:		[0..0xFFFFFFFF]
		Default:	0
 		Index in the playlist of the entry
	ulPlayoutInitialOffsetMs
		Default:	0
 		Offset, in ms, where to start the playout of this entry
	ulPlayoutDurationMs
		Default:	100
 		Playout duration, in milliseconds. 0 is invalid.
	ulSilenceDurationMs
		Default:	0
 		Duration of the silence played after the playout entry. In milliseconds.
	ulRepeatForeverFlag
		Default:	cOCT_FALSE
 		Indicate if the entry and following silence should be played forever.
	lGainDb
		Range:		[-36..24]
		Default:	0
 		Gain applied to the entry. In increments of 1 dB
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_HANDLE_OBJECT	hEntry;
	tOCTVC1_SUB_OBJECT_ID	ulEntryIndex;
	tOCT_UINT32				ulPlayoutInitialOffsetMs;
	tOCT_UINT32				ulPlayoutDurationMs;
	tOCT_UINT32				ulSilenceDurationMs;
	tOCT_BOOL32				ulRepeatForeverFlag;
	tOCT_INT32				lGainDb;

} tOCTVC1_VSPMP_VOC_PLAYOUT_ENTRY;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_CONF_SPEAKER_INFO

 Members:
	hPart
 		Handle of the participant that is acting as a speaker in the conference.
	ulUserEventId
 		User defined ID of the participant that is acting as a speaker in the
 		conference.
	lVolumeDb
 		Volume of the speaker, in dB.
	ulVoiceActiveFlag
 		Flag indicating if the speaker currently emits voice (cOCT_TRUE) or silence
 		(cOCT_FALSE).
	ulPrimeSpeakerFlag
 		Flag indicating is the speaker is currently the prime speaker
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_HANDLE	hPart;
	tOCT_UINT32		ulUserEventId;
	tOCT_INT32		lVolumeDb;
	tOCT_BOOL32		ulVoiceActiveFlag;
	tOCT_BOOL32		ulPrimeSpeakerFlag;

} tOCTVC1_VSPMP_VOC_CONF_SPEAKER_INFO;

/*****************************  METHODS  *************************************/
/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EVT_CMD
 		Termination Event filtering Modify.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle.
	ulUserEventId
		Default:	cOCTVC1_DO_NOT_MODIFY
 		User-specified value that will be set back in the events packets.
	ulEventMask
		Default:	cOCTVC1_DO_NOT_MODIFY
 		Specifies what API events can be generated by this channel.
	ulFaxEventMask
		Default:	cOCTVC1_DO_NOT_MODIFY
 		Specifies what Fax events can be generated by this channel.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER						Header;
	tOCTVC1_HANDLE							hTerm;
	tOCT_UINT32								ulUserEventId;
	tOCTVC1_VSPMP_VOC_TERM_EVT_MASK			ulEventMask;
	tOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK	ulFaxEventMask;

} tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EVT_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EVT_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EVT_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_STATE_CMD
 		Termination State Modify.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle.
	ulOperState
		Default:	cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_VOICE
 		Specifies the initial channel operational state.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_HANDLE						hTerm;
	tOCTVC1_VSPMP_VOC_TERM_STATE_ENUM	ulOperState;

} tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_STATE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_STATE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle.
	ulOperStatePrevious
 		Specifies the previous channel operational state.
	ulOperStateNew
 		Specifies the new channel operational state.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_HANDLE						hTerm;
	tOCTVC1_VSPMP_VOC_TERM_STATE_ENUM	ulOperStatePrevious;
	tOCTVC1_VSPMP_VOC_TERM_STATE_ENUM	ulOperStateNew;

} tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_STATE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EC_CMD
 		Termination Echo modify.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle.
	ulEcProfileModifiedFlag
 		Specifies if the API should read theEcProfileg structure's parameters for new
 		values.
	ulAfResetFlag
	EcProfile
 		Value of the echo cancellation parameters.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCTVC1_HANDLE					hTerm;
	tOCT_BOOL32						ulEcProfileModifiedFlag;
	tOCT_BOOL32						ulAfResetFlag;
	tOCTVC1_VSPMP_VOC_PROFILE_EC	EcProfile;

} tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EC_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EC_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EC_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_VQE_CMD
 		Termination VQE modify.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle.
	VqeProfile
 		Value of the VQE parameters.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCTVC1_HANDLE					hTerm;
	tOCTVC1_VSPMP_VOC_PROFILE_VQE	VqeProfile;

} tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_VQE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_VQE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_VQE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_MC_CMD
 		Termination Vocoder Info.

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

} tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_MC_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_MC_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	hVspMgrProcess
 		Handle of the VSP Manager process.
	ulOperState
 		Specifies the initial channel operational state.
	ulTxVocoderType
 		Current vocoder to be used for encoding voice packets.
	ulTxEncdrRate
 		Configured rate of the vocoder.
	ulTxOperEncdrRate
 		Current operating rate of used vocoder.
	ulTxOperCmrValue
 		Current CMR sent in compressed speech packets.
	ulTxOutPktSize
 		Output packet size in the Tx direction.
	ulRxInPktSize
 		Input packet size in the Rx direction.
	ulMode
 		Voice stream muting control.
	aulAllowedVocoders
 		Vectors of bits representing Vocoders allowed by user.
	McProfile
 		Value of the other vocoder parameters.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER						Header;
	tOCTVC1_CURSOR_HANDLE_GET				ObjectGet;
	tOCT_UINT32								hVspMgrProcess;
	tOCTVC1_VSPMP_VOC_TERM_STATE_ENUM		ulOperState;
	tOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM	ulTxVocoderType;
	tOCT_UINT32								ulTxEncdrRate;
	tOCT_UINT32								ulTxOperEncdrRate;
	tOCT_UINT32								ulTxOperCmrValue;
	tOCT_UINT32								ulTxOutPktSize;
	tOCT_UINT32								ulRxInPktSize;
	tOCTVC1_VSPMP_TERM_MODE_ENUM			ulMode;
	tOCT_UINT32								aulAllowedVocoders[cOCTVC1_VSPMP_VOC_NUM_VOCODER_GROUPS];
	tOCTVC1_VSPMP_VOC_PROFILE_MC			McProfile;

} tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_MC_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_CMD
 		Termination Echo Info.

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

} tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	EcProfile
 		Value of the echo cancellation parameters.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCTVC1_CURSOR_HANDLE_GET		ObjectGet;
	tOCTVC1_VSPMP_VOC_PROFILE_EC	EcProfile;

} tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_VQE_CMD
 		Termination Voice Quality Enhancements Features Info.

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

} tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_VQE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_VQE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	VqeProfile
 		Value of the VQE parameters.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCTVC1_CURSOR_HANDLE_GET		ObjectGet;
	tOCTVC1_VSPMP_VOC_PROFILE_VQE	VqeProfile;

} tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_VQE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_MC_CMD
 		Termination Vocoder Info.

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulResetStatsFlag
 		Statistics counters will be reset to zero after the current values are returned.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;
	tOCT_BOOL32					ulResetStatsFlag;

} tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_MC_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_MC_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	aulRxInPktCnt
 		Number of packets received from the packet network
	aulRxInByteCnt
 		Number of bytes received from the packet network
	ulRxOutPktCnt
 		Number of packets transmitted in the Rx direction
	ulRxInSidPktCnt
 		Number of SID packets received from the packet network
	ulRxNoPktCnt
 		Number of times input packets in the Rx direction were not received at the
 		expected packetization interval
	ulRxBadPktTypeCnt
 		Number of input packets in the Rx direction that were associated with an
 		unsupported vocoder
	ulRxBadRtpPayloadTypeCnt
 		Number of input packets in the Rx direction that had an unknown Rtp payload type
	ulRxBadPktHdrFormatCnt
 		Number of packets received with an unexpected VocalloNet format
	ulRxBadPktPayloadFormatCnt
 		The number of packets received with malformed payload format
	ulRxBadPktLengthCnt
 		Number of Rx input packets dropped because their payload length was incorrect
	ulRxMisorderedPktCnt
 		Number of Rx input packets dropped because of a timestamp smaller than the
 		previous received packet
	ulRxLostPktCnt
 		Number of packets lost by the termination. Stat is based on gaps in sequence
 		number.
	ulRxBadPktChecksumCnt
 		Number of input packets in the Rx direction that were dropped because of an
 		invalid checksum
	ulRxUnderrunSlipCnt
 		Number of Rx underruns detected on the channel
	ulRxOverrunSlipCnt
 		Number of overruns detected on the channel
	ulRxLastVocoderType
 		Specifies the vocoder type associated with the last voice packet received from
 		the network
	ulRxVocoderChangeCnt
 		Number of times the type of the Rx vocoder was automatically changed due to
 		reception of new packet types
	ulRxMaxDetectedPdv
 		Maximum Packet Delay Variation detected for this channel in the Rx direction
	ulRxDecdrRate
 		Current decoder rate associated with the current vocoder
	ulRxJitterCurrentDelay
 		Current value of the jitter buffer delay, in units of 125 microseconds.
	ulRxJitterEstimatedDelay
 		Estimated value of the jitter buffer delay, in units of 125 microseconds. Only
 		for adaptive jitter.
	lRxJitterClkDriftingPendingDelta
 		Clock drift for which no correction has yet been applied, in units of 125
 		microseconds. Only for adaptive jitter.
	lRxJitterClkDriftingDelta
 		Clock drifting correction applied, in units of 125 microseconds. Only for
 		adaptive jitter.
	ulRxJitterClkDriftingCorrectionCnt
 		Number of time clock drifting correction have been applied.
	ulRxJitterInitializationCnt
 		Number of time jitter functionality have been initialized. Jitter can be
 		re-initialized on state change or when too many jitter errors are detected
	ulRxCircularBufferWriteErrCnt
 		The number of times an error occurred while writing to the inter-termination
 		circular buffer
	ulRxApiEventCnt
 		Number of API events transmitted in the Rx direction
	ulTxCurrentVocoderType
 		Current Vocoder used for encoding voice packets
	ulTxCurrentEvrcMode
 		Current EVRC transmission mode
	ulTxInPktCnt
 		Number of packets received as input in the Rx direction
	aulTxOutPktCnt
 		Number of packets sent to the packet network
	aulTxOutByteCnt
 		Number of bytes sent to the packet network
	ulTxInBadPktPayloadCnt
 		Number of Tx input packets dropped because their payload was incorrect
	ulTxTimestampGapCnt
 		Number of timestamp gap filled with silence
	ulTxTdmWriteErrCnt
 		The number of times an error occurred while writing to the TDM buffer
	ulRxToneDetectedCnt
 		Number of Rx tones detected
	ulRxToneRelayEventPktCnt
 		Number of tone event packets received
	ulRxToneRelayUnsupportedCnt
 		Number of unsupported tone event packets received
	ulTxToneRelayEventPktCnt
 		Number of tone event packets received
	ulRxTtyRelayPktCnt
 		Number of TTY packets received
	ulRxTtyRelayMissingTextCnt
 		Number of RFC 4103 missing text markers inserted at reception.
	ulRxTtyRelayDropPktCnt
 		Number of RFC 4103 packets dropped by the termination.
	ulTxTtyRelayPktCnt
 		Number of TTY packets transmitted
	ulTxApiEventCnt
 		Number of API events transmitted in the Tx direction
	ulTxNoRtpEntryPktDropCnt
 		Number of Packets drop because not found RTP entry in the Tx direction
	ulConnectionWaitAckFlag
 		Indicate if termination an acknowledgment from the object connected to this
 		object. Note that this parameter is only valid when connected to a termination.
	ulRxMipsProtectionDropCnt
 		Estimated number of packets drop when MIPS protection be activated in the Rx
 		direction.
	ulTxMipsProtectionDropCnt
 		Estimated number of packets drop when MIPS protection be activated in the Tx
 		direction
	ulCallTimerMsec
 		Milliseconds elapsed since the termination was opened.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER						Header;
	tOCTVC1_CURSOR_HANDLE_GET				ObjectGet;
	tOCT_UINT32								aulRxInPktCnt[2];
	tOCT_UINT32								aulRxInByteCnt[2];
	tOCT_UINT32								ulRxOutPktCnt;
	tOCT_UINT32								ulRxInSidPktCnt;
	tOCT_UINT32								ulRxNoPktCnt;
	tOCT_UINT32								ulRxBadPktTypeCnt;
	tOCT_UINT32								ulRxBadRtpPayloadTypeCnt;
	tOCT_UINT32								ulRxBadPktHdrFormatCnt;
	tOCT_UINT32								ulRxBadPktPayloadFormatCnt;
	tOCT_UINT32								ulRxBadPktLengthCnt;
	tOCT_UINT32								ulRxMisorderedPktCnt;
	tOCT_UINT32								ulRxLostPktCnt;
	tOCT_UINT32								ulRxBadPktChecksumCnt;
	tOCT_UINT32								ulRxUnderrunSlipCnt;
	tOCT_UINT32								ulRxOverrunSlipCnt;
	tOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM	ulRxLastVocoderType;
	tOCT_UINT32								ulRxVocoderChangeCnt;
	tOCT_UINT32								ulRxMaxDetectedPdv;
	tOCT_UINT32								ulRxDecdrRate;
	tOCT_UINT32								ulRxJitterCurrentDelay;
	tOCT_UINT32								ulRxJitterEstimatedDelay;
	tOCT_INT32								lRxJitterClkDriftingPendingDelta;
	tOCT_INT32								lRxJitterClkDriftingDelta;
	tOCT_UINT32								ulRxJitterClkDriftingCorrectionCnt;
	tOCT_UINT32								ulRxJitterInitializationCnt;
	tOCT_UINT32								ulRxCircularBufferWriteErrCnt;
	tOCT_UINT32								ulRxApiEventCnt;
	tOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM	ulTxCurrentVocoderType;
	tOCT_UINT32								ulTxCurrentEvrcMode;
	tOCT_UINT32								ulTxInPktCnt;
	tOCT_UINT32								aulTxOutPktCnt[2];
	tOCT_UINT32								aulTxOutByteCnt[2];
	tOCT_UINT32								ulTxInBadPktPayloadCnt;
	tOCT_UINT32								ulTxTimestampGapCnt;
	tOCT_UINT32								ulTxTdmWriteErrCnt;
	tOCT_UINT32								ulRxToneDetectedCnt;
	tOCT_UINT32								ulRxToneRelayEventPktCnt;
	tOCT_UINT32								ulRxToneRelayUnsupportedCnt;
	tOCT_UINT32								ulTxToneRelayEventPktCnt;
	tOCT_UINT32								ulRxTtyRelayPktCnt;
	tOCT_UINT32								ulRxTtyRelayMissingTextCnt;
	tOCT_UINT32								ulRxTtyRelayDropPktCnt;
	tOCT_UINT32								ulTxTtyRelayPktCnt;
	tOCT_UINT32								ulTxApiEventCnt;
	tOCT_UINT32								ulTxNoRtpEntryPktDropCnt;
	tOCT_BOOL32								ulConnectionWaitAckFlag;
	tOCT_UINT32								ulRxMipsProtectionDropCnt;
	tOCT_UINT32								ulTxMipsProtectionDropCnt;
	tOCT_UINT32								ulCallTimerMsec;

} tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_MC_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_CMD
 		Termination Echo stats.

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulResetStatsFlag
 		Statistics counters will be reset to zero after the current values are returned.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;
	tOCT_BOOL32					ulResetStatsFlag;

} tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	lCurrentERL
	lCurrentERLE
	lMinERL
	lMinERLE
	lEchoPathChangesCnt
	lCurrentEchoDelay
	lMaxEchoDelay
	ulToneDisablerStatus
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER								Header;
	tOCTVC1_CURSOR_HANDLE_GET						ObjectGet;
	tOCT_INT32										lCurrentERL;
	tOCT_INT32										lCurrentERLE;
	tOCT_INT32										lMinERL;
	tOCT_INT32										lMinERLE;
	tOCT_INT32										lEchoPathChangesCnt;
	tOCT_INT32										lCurrentEchoDelay;
	tOCT_INT32										lMaxEchoDelay;
	tOCTVC1_VSPMP_VOC_TONE_DISABLER_VQE_STATUS_ENUM	ulToneDisablerStatus;

} tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_CMD
 		Termination Vocoder Info.

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulResetStatsFlag
 		Statistics counters will be reset to zero after the current values are returned.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;
	tOCT_BOOL32					ulResetStatsFlag;

} tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	lRxInputEnergyDbm0
	ulRxVoiceActiveFlag
	ulTxVoiceActiveFlag
	lRxLowFreqEnergyDbm0
	lRxHighFreqEnergyDbm0
	ulRxMaxConsecutiveSilenceMs
 		Maximal number of consecutive milliseconds of silence received in the Rx
 		direction. Any decoded sample that falls between linear value -15 and 15
 		inclusively is considered as silence. G.711 (ulaw/alaw) silence samples are
 		included within this range. DTX periods and concealed packets are ignored.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;
	tOCT_INT32					lRxInputEnergyDbm0;
	tOCT_BOOL32					ulRxVoiceActiveFlag;
	tOCT_BOOL32					ulTxVoiceActiveFlag;
	tOCT_INT32					lRxLowFreqEnergyDbm0;
	tOCT_INT32					lRxHighFreqEnergyDbm0;
	tOCT_UINT32					ulRxMaxConsecutiveSilenceMs;

} tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_CMD
 		Termination FAX Stats.

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulResetStatsFlag
 		Statistics counters will be reset to zero after the current values are returned.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;
	tOCT_BOOL32					ulResetStatsFlag;

} tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulConnectionState
 		Specifies the current state of a fax connection.
	ulCurrentPagesCnt
 		The number of pages processed by the termination.
	ulTrainDownsCnt
 		The number of train-downs encountered by the termination.
	ulCrcErrorsCnt
 		The number of CRC errors encountered by the termination.
	ulUnrecoveredPacketsCnt
 		The number of packets that could not be recovered by the termination.
	ulJitterBufferOverflowsCnt
 		The number of times that the fax's jitter buffer overflowed.
	ulModemOverflowsCnt
 		The number of times that one of the termination's modems overflowed.
	ulRxT38PktTooBigCnt
 		The number of times that a T.38 packet was dropped because it was bigger then
 		the max frame byte size.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_CURSOR_HANDLE_GET			ObjectGet;
	tOCTVC1_VSPMP_VOC_FAX_STATE_ENUM	ulConnectionState;
	tOCT_UINT32							ulCurrentPagesCnt;
	tOCT_UINT32							ulTrainDownsCnt;
	tOCT_UINT32							ulCrcErrorsCnt;
	tOCT_UINT32							ulUnrecoveredPacketsCnt;
	tOCT_UINT32							ulJitterBufferOverflowsCnt;
	tOCT_UINT32							ulModemOverflowsCnt;
	tOCT_UINT32							ulRxT38PktTooBigCnt;

} tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD
 		Termination Tone Enable.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle.
	ulNumToneEntry
		Default:	1
	aToneEntry
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER						Header;
	tOCTVC1_HANDLE							hTerm;
	tOCT_UINT32								ulNumToneEntry;
	tOCTVC1_VSPMP_VOC_TONE_DETECTOR_ENTRY	aToneEntry[16];

} tOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CMD
 		Termination Tone Disable.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle.
	ulNumToneType
		Default:	1
	aulToneType
		Default:	cOCTVC1_TONE_ID_ENUM_TYPE_INVALID
 		Tone Identifier.
	ulDisableAllFlag
 		Disable all tones on the associated termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE			hTerm;
	tOCT_UINT32				ulNumToneType;
	tOCTVC1_TONE_ID_ENUM	aulToneType[16];
	tOCT_BOOL32				ulDisableAllFlag;

} tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_TONE_DETECTOR_CMD
 		Termination Tone Info.

 Members:
	Header
 		OCTVC1 Message Header
	ToneInfoGet
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_VSPMP_VOC_TERM_TONE_CURSOR	ToneInfoGet;

} tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_TONE_DETECTOR_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_TONE_DETECTOR_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ToneInfoGet
	ulNumToneEntry
	aToneEntry
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER						Header;
	tOCTVC1_VSPMP_VOC_TERM_TONE_CURSOR		ToneInfoGet;
	tOCT_UINT32								ulNumToneEntry;
	tOCTVC1_VSPMP_VOC_TONE_DETECTOR_ENTRY	aToneEntry[cOCTVC1_VSPMP_VOC_MAX_TONE_ENTRY];

} tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_TONE_DETECTOR_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_CMD
 		Termination Voc modify.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle.
	ulTxVocoderType
		Default:	cOCTVC1_DO_NOT_MODIFY
 		Current vocoder to be used for encoding voice packets.
	ulTxEncdrRate
		Default:	cOCTVC1_DO_NOT_MODIFY
 		Configured rate of the vocoder.
	ulTxOutPktSize
		Default:	cOCTVC1_DO_NOT_MODIFY
 		Output packet size in the Tx direction
	ulRxInPktSize
		Default:	cOCTVC1_DO_NOT_MODIFY
 		Input packet size in the Rx direction
	ulMode
		Default:	cOCTVC1_DO_NOT_MODIFY
 		Voice stream muting control.
	ulMcProfileModifiedFlag
 		Specifies if the API should read the VOCConfig structure's parameters for new
 		values.
	ulEventMask
		Default:	cOCTVC1_DO_NOT_MODIFY
 		Specifies what API events can be generated by this channel.
	ulFaxEventMask
		Default:	cOCTVC1_DO_NOT_MODIFY
 		Specifies what Fax events can be generated by this channel.
	McProfile
 		Value of the vocoder parameters.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER						Header;
	tOCTVC1_HANDLE							hTerm;
	tOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM	ulTxVocoderType;
	tOCT_UINT32								ulTxEncdrRate;
	tOCT_UINT32								ulTxOutPktSize;
	tOCT_UINT32								ulRxInPktSize;
	tOCTVC1_VSPMP_TERM_MODE_ENUM			ulMode;
	tOCT_BOOL32								ulMcProfileModifiedFlag;
	tOCTVC1_VSPMP_VOC_TERM_EVT_MASK			ulEventMask;
	tOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK	ulFaxEventMask;
	tOCTVC1_VSPMP_VOC_PROFILE_MC			McProfile;

} tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_DETECTOR_CMD
 		Termination Display Service Detection.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle.
	ulDisplayServiceDetectionType
		Default:	cOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_TYPE_ENUM_NONE
 		Specifies the type of Display Service Detection to be performed.
	ulDetectDtasFlag
 		Specifies the activation method of the FSK detector.
	ulDeactivationTimer
		Default:	5000
 		Number of milliseconds to wait for the service message.
	ulEventMask
 		Specifies what API events can be generated by this channel.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER							Header;
	tOCTVC1_HANDLE								hTerm;
	tOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_TYPE_ENUM	ulDisplayServiceDetectionType;
	tOCT_BOOL32									ulDetectDtasFlag;
	tOCT_UINT32									ulDeactivationTimer;
	tOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_EVT_MASK	ulEventMask;

} tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_DETECTOR_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_DETECTOR_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_DETECTOR_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_DETECTOR_CMD
 		Termination Display Service Detection.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_DETECTOR_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_DETECTOR_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_DETECTOR_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_DISPLAY_SERVICE_DETECTOR_CMD
 		Termination Display Service Detection.

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulResetStatsFlag
 		the statistics counters will be reset to zero after the current values are
 		returned.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;
	tOCT_BOOL32					ulResetStatsFlag;

} tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_DISPLAY_SERVICE_DETECTOR_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_DISPLAY_SERVICE_DETECTOR_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulDisplayServiceDetectionType
 		Specifies the type of Display Service Detection to be performed.
	ulDetectDtasFlag
 		Specifies the activation method of the FSK detector.
	ulDeactivationTimer
 		Number of milliseconds to wait for the service message.
	ulEventMask
 		Specifies what API events can be generated by this channel.
	ulDetectMessageCnt
 		Counter of message.
	ulDetectMessageFormatErrCnt
 		Counter of message format error.
	ulDetectChecksumErrCnt
 		Counter of checksum error.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER							Header;
	tOCTVC1_CURSOR_HANDLE_GET					ObjectGet;
	tOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_TYPE_ENUM	ulDisplayServiceDetectionType;
	tOCT_BOOL32									ulDetectDtasFlag;
	tOCT_UINT32									ulDeactivationTimer;
	tOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_EVT_MASK	ulEventMask;
	tOCT_UINT32									ulDetectMessageCnt;
	tOCT_UINT32									ulDetectMessageFormatErrCnt;
	tOCT_UINT32									ulDetectChecksumErrCnt;

} tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_DISPLAY_SERVICE_DETECTOR_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_GENERATE_CMD
 		DSP Channel Display Service Transmission.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle.
	ulDisplayServiceType
		Default:	cOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_TYPE_ENUM_ETSI
 		Specifies the type of Display Service Detection to be performed.
	ulMessageType
 		Message type to be set in the transmitted Display Service message.
	ulMessageLength
 		Length of the message to be transmitted.
	ulNumMarkBits
		Default:	180
 		Number of mark bits that will be inserted after the seizure signal is
 		transmitted.
	ulTransmitSeizureSignalFlag
		Default:	cOCT_TRUE
 		Whether or not the channel seizure signal will be transmitted.
	ulPreTransmitDelayMs
 		This parameter specifies the amount of pure silence in milliseconds that is
 		inserted before the display service information is transmitted.
	lEnergyLevel
		Default:	-6
 		The energy level in dBm0 applied during playout.
	ulGenerateEndEventFlag
 		Set to TRUE in order to generate the
 		cOCTVC1_VSPMP_VOC_EVT_ID_DISPLAY_SERVICE_TX_DONE event when the Display Service
 		playout operation is completed.
	ulGenerateDtasFlag
 		Set to TRUE in order to generate the DT-AS before the CallerId .
	abyMessage
 		The presentation layer message portion.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER							Header;
	tOCTVC1_HANDLE								hTerm;
	tOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_TYPE_ENUM	ulDisplayServiceType;
	tOCT_UINT32									ulMessageType;
	tOCT_UINT32									ulMessageLength;
	tOCT_UINT32									ulNumMarkBits;
	tOCT_BOOL32									ulTransmitSeizureSignalFlag;
	tOCT_UINT32									ulPreTransmitDelayMs;
	tOCT_INT32									lEnergyLevel;
	tOCT_BOOL32									ulGenerateEndEventFlag;
	tOCT_BOOL32									ulGenerateDtasFlag;
	tOCT_UINT8									abyMessage[128];

} tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_GENERATE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_GENERATE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle.
	ulDurationMs
 		The calculated duration, in milliseconds, of the transmission of the display
 		service message.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;
	tOCT_UINT32			ulDurationMs;

} tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_GENERATE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_GENERATE_CMD
 		Termination Display Service Detection.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_GENERATE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_GENERATE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle.
	ulDisplayServiceNotActiveFlag
 		This parameter is set to TRUE in case no Display Service transmission was
 		active upon reception of the command.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;
	tOCT_BOOL32			ulDisplayServiceNotActiveFlag;

} tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_GENERATE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD
 		DSP Vocoder Profile modify.

 Members:
	Header
 		OCTVC1 Message Header
	ulProfileIndex
 		Specifies the index of the termination profile.
	ulRestoreDefaultFlag
 		Restores the profile's default values.
	McProfile
 		Value of the individual parameters to be set in the corresponding profile.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCTVC1_INDEX					ulProfileIndex;
	tOCT_BOOL32						ulRestoreDefaultFlag;
	tOCTVC1_VSPMP_VOC_PROFILE_MC	McProfile;

} tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulProfileIndex
 		Specifies the index of the termination profile.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_INDEX		ulProfileIndex;

} tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_MC_CMD
 		DSP Vocoder Profile modify.

 Members:
	Header
 		OCTVC1 Message Header
	ulProfileIndex
 		Specifies the index of the termination profile.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_INDEX		ulProfileIndex;

} tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_MC_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_MC_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulProfileIndex
 		Specifies the index of the termination profile.
	McProfile
 		Value of the individual parameters to be set in the corresponding profile.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCTVC1_INDEX					ulProfileIndex;
	tOCTVC1_VSPMP_VOC_PROFILE_MC	McProfile;

} tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_MC_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_EC_CMD
 		DSP Echo Profile modify.

 Members:
	Header
 		OCTVC1 Message Header
	ulProfileIndex
 		Specifies the index of the termination profile.
	ulRestoreDefaultFlag
 		Restores the profile's default values.
	EcProfile
 		Value of the individual parameters to be set in the corresponding profile.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCTVC1_INDEX					ulProfileIndex;
	tOCT_BOOL32						ulRestoreDefaultFlag;
	tOCTVC1_VSPMP_VOC_PROFILE_EC	EcProfile;

} tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_EC_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_EC_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulProfileIndex
 		Specifies the index of the termination profile.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_INDEX		ulProfileIndex;

} tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_EC_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_EC_CMD
 		DSP Echo Profile modify.

 Members:
	Header
 		OCTVC1 Message Header
	ulProfileIndex
 		Specifies the index of the termination profile.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_INDEX		ulProfileIndex;

} tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_EC_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_EC_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulProfileIndex
 		Specifies the index of the termination profile.
	EcProfile
 		Value of the individual parameters to be set in the corresponding profile.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCTVC1_INDEX					ulProfileIndex;
	tOCTVC1_VSPMP_VOC_PROFILE_EC	EcProfile;

} tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_EC_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD
 		DSP Echo Profile modify.

 Members:
	Header
 		OCTVC1 Message Header
	ulProfileIndex
 		Specifies the index of the termination profile.
	ulRestoreDefaultFlag
 		Restores the profile's default values.
	VqeProfile
 		Value of the individual parameters to be set in the corresponding profile.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCTVC1_INDEX					ulProfileIndex;
	tOCT_BOOL32						ulRestoreDefaultFlag;
	tOCTVC1_VSPMP_VOC_PROFILE_VQE	VqeProfile;

} tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulProfileIndex
 		Specifies the index of the termination profile.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_INDEX		ulProfileIndex;

} tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_VQE_CMD
 		DSP VQE Profile modify.

 Members:
	Header
 		OCTVC1 Message Header
	ulProfileIndex
 		Specifies the index of the termination profile.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_INDEX		ulProfileIndex;

} tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_VQE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_VQE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulProfileIndex
 		Specifies the index of the termination profile.
	VqeProfile
 		Value of the individual parameters to be set in the corresponding profile.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCTVC1_INDEX					ulProfileIndex;
	tOCTVC1_VSPMP_VOC_PROFILE_VQE	VqeProfile;

} tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_VQE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_DEBUG_CMD
 		DSP Debug Profile modify.

 Members:
	Header
 		OCTVC1 Message Header
	ulProfileIndex
 		Specifies the index of the termination profile.
	ulRestoreDefaultFlag
 		Restores the profile's default values.
	DebugProfile
 		Value of the individual parameters to be set in the corresponding profile.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCTVC1_INDEX					ulProfileIndex;
	tOCT_BOOL32						ulRestoreDefaultFlag;
	tOCTVC1_VSPMP_VOC_PROFILE_DEBUG	DebugProfile;

} tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_DEBUG_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_DEBUG_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulProfileIndex
 		Specifies the index of the termination profile.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_INDEX		ulProfileIndex;

} tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_DEBUG_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_DEBUG_CMD
 		DSP Debug Profile modify.

 Members:
	Header
 		OCTVC1 Message Header
	ulProfileIndex
 		Specifies the index of the termination profile.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_INDEX		ulProfileIndex;

} tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_DEBUG_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_DEBUG_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulProfileIndex
 		Specifies the index of the termination profile.
	DebugProfile
 		Value of the individual parameters to be set in the corresponding profile.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCTVC1_INDEX					ulProfileIndex;
	tOCTVC1_VSPMP_VOC_PROFILE_DEBUG	DebugProfile;

} tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_DEBUG_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_MODULE_LIST_PROFILE_CMD
 		List the Profile present in the system

 Members:
	Header
 		OCTVC1 Message Header
	ObjectCursor
 		Object cursor
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_INDEX_GET	ObjectCursor;

} tOCTVC1_VSPMP_VOC_MSG_MODULE_LIST_PROFILE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_MODULE_LIST_PROFILE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectCursor
 		Object cursor
	ObjectList
 		Object List structure.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_INDEX_GET	ObjectCursor;
	tOCTVC1_LIST_INDEX_GET		ObjectList;

} tOCTVC1_VSPMP_VOC_MSG_MODULE_LIST_PROFILE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_MODULE_GET_CONFIG_CMD
 		VSPMP version get.

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_VSPMP_VOC_MSG_MODULE_GET_CONFIG_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_MODULE_GET_CONFIG_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulMaxNumTermination
	ulMaxNumEchoTermination
	ulMaxNumConferenceParticipants
	ulMaxNumCasTermination
	ulMaxNumHdlcTerm
	ulMaxNumTrauFramer1
	ulNumTermProfile
	ulMaxNumPlaylist
	ulMaxNumUserTone
	ulMaxPktSizeMs
	ulMaxRxJitterPdvMs
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulMaxNumTermination;
	tOCT_UINT32			ulMaxNumEchoTermination;
	tOCT_UINT32			ulMaxNumConferenceParticipants;
	tOCT_UINT32			ulMaxNumCasTermination;
	tOCT_UINT32			ulMaxNumHdlcTerm;
	tOCT_UINT32			ulMaxNumTrauFramer1;
	tOCT_UINT32			ulNumTermProfile;
	tOCT_UINT32			ulMaxNumPlaylist;
	tOCT_UINT32			ulMaxNumUserTone;
	tOCT_UINT32			ulMaxPktSizeMs;
	tOCT_UINT32			ulMaxRxJitterPdvMs;

} tOCTVC1_VSPMP_VOC_MSG_MODULE_GET_CONFIG_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD
 		DSP Prompt List.

 Members:
	Header
 		OCTVC1 Message Header
	hVspMgrProcess
		Default:	1
 		Handle of the VSP Manager Virtual process used to create the Termination
	ulProfileIndex
 		Specifies the index of the dsp profile
	ulOperState
		Default:	cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_VOICE
 		Specifies the initial channel operational state
	ulRxExpectedVocoderType
		Default:	cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_DEFAULT_TX
 		Specifies the current voice decoder
	ulTxVocoderType
		Default:	cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64
 		Current vocoder to be used for encoding voice packets
	ulTxEncdrRate
		Default:	cOCTVC1_VSPMP_VOC_ENCDR_RATE_DEFAULT
 		Current operating rate of used vocoder
	ulTxOutPktSize
		Default:	cOCTVC1_VSPMP_VOC_TX_OUT_PKT_SIZE_AUTO
 		Output packet size in the Tx direction
	ulRxInPktSize
		Default:	cOCTVC1_VSPMP_VOC_RX_IN_PKT_SIZE_AUTO
 		Input packet size in the Rx direction
	ulMode
		Default:	cOCTVC1_VSPMP_TERM_MODE_ENUM_NORMAL
 		Voice stream muting control.
	aulAllowedVocoders
 		Vectors of bits representing Vocoders allowed by user
	ulTxTsstId
		Default:	cOCTVC1_VSPMP_VOC_INVALID_TSST
 		Specifies the TDM timeslot in which the termination writes its output packets.
	ulRxTsstId
		Default:	cOCTVC1_VSPMP_VOC_INVALID_TSST
 		Specifies the TDM timeslot from which the termination reads packets.
	ulTdmAccessInterval
		Default:	160
 		Defines the time interval between consecutive read accesses on the TDM.
	ulEventMask
 		Specifies what API events can be generated by this channel
	ulFaxEventMask
 		Specifies what Fax events can be generated by this channel
	ulUserEventId
 		User-specified value that will be set back in the events packets
	ulMonitoringEventFlag
		Default:	cOCT_FALSE
 		This flag enables the termination monitoring mechanism for debugging purposes.
 		Note: This feature should only be enabled if requested by the support team.
	ulPktTestModeFlag
 		Specify if the channel is opened in packet test mode
	hAutoConnectTerm
 		Handle of the associated Termination object
	hDestObj
 		Destination object handle (handle inserted in packet ouputed on port 1)
	ulDestObjPort
 		Destination object port (logical object port inserted in packet ouputed on port
 		1)
	ulDestObjFifoId
		Default:	cOCTVC1_FIFO_ID_INVALID
 		Destination Fifo ID (Fifo ID inserted in packet sent on port 1)
	hEventDestObj
 		Event object handle (handle inserted in packet sent on port 256)
	ulEventDestObjPort
 		Event object port (logical object port inserted in packet sent on port 256)
	ulEventDestObjFifoId
		Default:	cOCTVC1_FIFO_ID_INVALID
 		Event Fifo ID (Fifo ID inserted in packet sent on port 256)
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER						Header;
	tOCT_UINT32								hVspMgrProcess;
	tOCTVC1_INDEX							ulProfileIndex;
	tOCTVC1_VSPMP_VOC_TERM_STATE_ENUM		ulOperState;
	tOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM	ulRxExpectedVocoderType;
	tOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM	ulTxVocoderType;
	tOCT_UINT32								ulTxEncdrRate;
	tOCT_UINT32								ulTxOutPktSize;
	tOCT_UINT32								ulRxInPktSize;
	tOCTVC1_VSPMP_TERM_MODE_ENUM			ulMode;
	tOCT_UINT32								aulAllowedVocoders[cOCTVC1_VSPMP_VOC_NUM_VOCODER_GROUPS];
	tOCT_UINT32								ulTxTsstId;
	tOCT_UINT32								ulRxTsstId;
	tOCT_UINT32								ulTdmAccessInterval;
	tOCTVC1_VSPMP_VOC_TERM_EVT_MASK			ulEventMask;
	tOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK	ulFaxEventMask;
	tOCT_UINT32								ulUserEventId;
	tOCT_BOOL32								ulMonitoringEventFlag;
	tOCT_BOOL32								ulPktTestModeFlag;
	tOCTVC1_HANDLE							hAutoConnectTerm;
	tOCTVC1_HANDLE							hDestObj;
	tOCT_UINT32								ulDestObjPort;
	tOCT_UINT32								ulDestObjFifoId;
	tOCTVC1_HANDLE							hEventDestObj;
	tOCT_UINT32								ulEventDestObjPort;
	tOCT_UINT32								ulEventDestObjFifoId;

} tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the Termination.
	ulFifoId
 		FifoId ID used to send packet to this Termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;
	tOCT_UINT32			ulFifoId;

} tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD
 		DSP Prompt List.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the Termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the Termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD
 		DSP Prompt List.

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

} tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulFifoId
 		FifoId ID used to send packet to this Termination.
	ConnInfo
	hVspMgrProcess
 		Handle of the VSP Manager Virtual process used to create the Termination
	ulInitialProfileIndex
 		Initial Profile Index specify in
 		tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD.ulProfileIndex
	ulOperState
 		Specifies the initial channel operational state
	ulTxVocoderType
 		Current vocoder to be used for encoding voice packets
	ulTxEncdrRate
 		Current operating rate of used vocoder
	ulTxOutPktSize
 		Output packet size in the Tx direction
	ulRxInPktSize
 		Input packet size in the Rx direction
	ulMode
 		Voice stream muting control.
	aulAllowedVocoders
 		Vectors of bits representing Vocoders allowed by user
	ulTxTsstId
 		Specifies the TDM timeslot in which the termination writes its output packets.
	ulRxTsstId
 		Specifies the TDM timeslot from which the termination reads packets.
	ulTdmAccessInterval
 		Defines the time interval between consecutive read accesses on the TDM.
	ulEventMask
 		Specifies what API events can be generated by this channel
	ulFaxEventMask
 		Specifies what Fax events can be generated by this channel
	ulUserEventId
 		User-specified value that will be set back in the events packets
	ulPktTestModeFlag
 		Specify if the channel is opened in packet test mode
	hDestObj
 		Destination object handle (handle inserted in packet ouputed on port 1)
	ulDestObjPort
 		Destination object port (logical object port inserted in packet ouputed on port
 		1)
	ulDestObjFifoId
 		Destination Fifo ID (Fifo ID inserted in packet sent on port 1)
	hEventDestObj
 		Event object handle (handle inserted in packet sent on port 256)
	ulEventDestObjPort
 		Event object port (logical object port inserted in packet sent on port 256)
	ulEventDestObjFifoId
 		Event Fifo ID (Fifo ID inserted in packet sent on port 256)
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER						Header;
	tOCTVC1_CURSOR_HANDLE_GET				ObjectGet;
	tOCT_UINT32								ulFifoId;
	tOCTVC1_VSPMP_VOC_TERM_CNCT_INFO		ConnInfo;
	tOCT_UINT32								hVspMgrProcess;
	tOCTVC1_INDEX							ulInitialProfileIndex;
	tOCTVC1_VSPMP_VOC_TERM_STATE_ENUM		ulOperState;
	tOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM	ulTxVocoderType;
	tOCT_UINT32								ulTxEncdrRate;
	tOCT_UINT32								ulTxOutPktSize;
	tOCT_UINT32								ulRxInPktSize;
	tOCTVC1_VSPMP_TERM_MODE_ENUM			ulMode;
	tOCT_UINT32								aulAllowedVocoders[cOCTVC1_VSPMP_VOC_NUM_VOCODER_GROUPS];
	tOCT_UINT32								ulTxTsstId;
	tOCT_UINT32								ulRxTsstId;
	tOCT_UINT32								ulTdmAccessInterval;
	tOCTVC1_VSPMP_VOC_TERM_EVT_MASK			ulEventMask;
	tOCTVC1_VSPMP_VOC_FAX_STATE_EVT_MASK	ulFaxEventMask;
	tOCT_UINT32								ulUserEventId;
	tOCT_BOOL32								ulPktTestModeFlag;
	tOCTVC1_HANDLE							hDestObj;
	tOCT_UINT32								ulDestObjPort;
	tOCT_UINT32								ulDestObjFifoId;
	tOCTVC1_HANDLE							hEventDestObj;
	tOCT_UINT32								ulEventDestObjPort;
	tOCT_UINT32								ulEventDestObjFifoId;

} tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CMD
 		Termination connection.

 Members:
	Header
 		OCTVC1 Message Header
	ulForceFlag
	hTermFirst
 		Handle of the first Termination.
	hTermSecond
 		Handle of the second Termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_BOOL32			ulForceFlag;
	tOCTVC1_HANDLE		hTermFirst;
	tOCTVC1_HANDLE		hTermSecond;

} tOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTermFirst
 		Handle of the first Termination.
	hTermSecond
 		Handle of the second Termination.
	TermPrevConnInfoFirst
	TermPrevConnInfoSecond
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_HANDLE						hTermFirst;
	tOCTVC1_HANDLE						hTermSecond;
	tOCTVC1_VSPMP_VOC_TERM_CNCT_INFO	TermPrevConnInfoFirst;
	tOCTVC1_VSPMP_VOC_TERM_CNCT_INFO	TermPrevConnInfoSecond;

} tOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CMD
 		Termination Disconnection.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the Termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the Termination.
	PrevConnInfo
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_HANDLE						hTerm;
	tOCTVC1_VSPMP_VOC_TERM_CNCT_INFO	PrevConnInfo;

} tOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_DEST_CMD
 		Termination Destination Modify.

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

} tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_DEST_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_DEST_RSP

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

} tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_DEST_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_LIST_CMD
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

} tOCTVC1_VSPMP_VOC_MSG_TERM_LIST_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_LIST_RSP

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

} tOCTVC1_VSPMP_VOC_MSG_TERM_LIST_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_OPEN_CMD
 		DSP Conference Bridge Open.

 Members:
	Header
 		OCTVC1 Message Header
	hVspMgrProcess
		Default:	1
 		Handle of the VSP Manager process.
	ulBridgePcmLinearType
		Default:	cOCTVC1_VSPMP_VOC_PCM_ENUM_LINEAR_8KSS
 		PCM linear type mixed per the bridge:
 		linear NB : cOCTVC1_VSPMP_VOC_PCM_ENUM_LINEAR_8KSS or
 		linear WB 16 kss : cOCTVC1_VSPMP_VOC_PCM_ENUM_LINEAR_16KSS
	ulNumVotingParticipant
 		Number of voting participants. Selects the number of highest energy
 		participants.
	ulPrimeAttenuation
		Default:	cOCTVC1_VSPMP_VOC_ATTENUATION_ENUM_MINUS_18_DB
 		Attenuation of non-prime participant when prime participant speaks.
	ulLowerSpeakerAttenuation
		Default:	cOCTVC1_VSPMP_VOC_ATTENUATION_ENUM_MINUS_18_DB
 		Attenuation of non-selected lower speaker when voting is activated.
	ulMonitoringEventFlag
		Default:	cOCT_FALSE
 		This flag enables the conference monitoring mechanism for debugging purposes.
 		Note: This feature should only be enabled if requested by the support team.
	ulEventMask
		Default:	0
 		Event mask of the conference bridge
	ulUserEventId
		Default:	0
 		User defined ID of the conference bridge
	hEventDestObj
 		Handle of the object that events will be sent to
	ulEventDestObjPort
		Default:	0
 		Port of the object that events will be sent to
	ulEventDestObjFifoId
		Default:	cOCTVC1_FIFO_ID_INVALID
 		FIFO ID of the object that the events will be sent to
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCT_UINT32							hVspMgrProcess;
	tOCTVC1_VSPMP_VOC_PCM_ENUM			ulBridgePcmLinearType;
	tOCT_UINT32							ulNumVotingParticipant;
	tOCTVC1_VSPMP_VOC_ATTENUATION_ENUM	ulPrimeAttenuation;
	tOCTVC1_VSPMP_VOC_ATTENUATION_ENUM	ulLowerSpeakerAttenuation;
	tOCT_BOOL32							ulMonitoringEventFlag;
	tOCTVC1_VSPMP_VOC_CONF_EVT_MASK		ulEventMask;
	tOCT_UINT32							ulUserEventId;
	tOCTVC1_HANDLE						hEventDestObj;
	tOCT_UINT32							ulEventDestObjPort;
	tOCT_UINT32							ulEventDestObjFifoId;

} tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_OPEN_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_OPEN_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hConfBridge
 		Handle of the DSP Conference Bridge.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hConfBridge;

} tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_OPEN_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_CLOSE_CMD
 		DSP Conference Bridge Close.

 Members:
	Header
 		OCTVC1 Message Header
	hConfBridge
 		Handle of the DSP Conference Bridge.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hConfBridge;

} tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_CLOSE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_CLOSE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hConfBridge
 		Handle of the DSP Conference Bridge.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hConfBridge;

} tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_CLOSE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_CMD
 		DSP Conference Bridge Info.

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

} tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	hVspMgrProcess
 		Handle of the VSP Manager process.
	ulConfType
 		Conference Bridge type.
	ulBridgePcmLinearType
 		PCM linear type mixed per the bridge:
 		linear NB : cOCTVC1_VSPMP_VOC_PCM_ENUM_LINEAR_8KSS or
 		linear WB 16 kss : cOCTVC1_VSPMP_VOC_PCM_ENUM_LINEAR_16KSS
	ulNumVotingParticipant
 		Number of voting participants. Selects the number of highest energy
 		participants.
	ulPrimeAttenuation
 		Attenuation of non-prime participant when prime participant speaks.
	ulLowerSpeakerAttenuation
 		Attenuation of non-selected lower speaker when voting is activated.
	ulNumActiveParticipant
 		The total number of participants added this Bridge.
	ulNumActiveBasicParticipant
 		The number of Basic's participants added this Bridge.
	ulNumActiveSupervisedParticipant
 		The number of Supervised's participants added this Bridge.
	ulNumActiveSupervisorParticipant
 		The number of Supervisor's participants added this Bridge.
	hPrimeSpeaker
 		Prime speaker Participant handle.
	ulCallTimerMsec
 		Milliseconds elapsed since the conference bridge was opened.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER						Header;
	tOCTVC1_CURSOR_HANDLE_GET				ObjectGet;
	tOCT_UINT32								hVspMgrProcess;
	tOCTVC1_VSPMP_VOC_CONFERENCE_TYPE_ENUM	ulConfType;
	tOCTVC1_VSPMP_VOC_PCM_ENUM				ulBridgePcmLinearType;
	tOCT_UINT32								ulNumVotingParticipant;
	tOCTVC1_VSPMP_VOC_ATTENUATION_ENUM		ulPrimeAttenuation;
	tOCTVC1_VSPMP_VOC_ATTENUATION_ENUM		ulLowerSpeakerAttenuation;
	tOCT_UINT32								ulNumActiveParticipant;
	tOCT_UINT32								ulNumActiveBasicParticipant;
	tOCT_UINT32								ulNumActiveSupervisedParticipant;
	tOCT_UINT32								ulNumActiveSupervisorParticipant;
	tOCTVC1_HANDLE							hPrimeSpeaker;
	tOCT_UINT32								ulCallTimerMsec;

} tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_ADD_PARTICIPANT_CMD
 		DSP Participant Conference Bridge Add.

 Members:
	Header
 		OCTVC1 Message Header
	hConfBridge
 		Handle of the DSP Conference Bridge.
	hPart
 		Handle of the Termination to Add.
	ulUserEventId
		Default:	0
 		User defined ID of the participant
	ulParticipantGroup
		Default:	cOCTVC1_VSPMP_VOC_CONFERENCE_PARTICIPANT_GROUP_ENUM_BASIC
 		Specifies participant group.
	ulMuteFlag
 		Specifies if the participant is muted in the conference.
	ulPrimeSpeakerFlag
 		Specifies if the participant is the Prime Speaker.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER									Header;
	tOCTVC1_HANDLE										hConfBridge;
	tOCTVC1_HANDLE										hPart;
	tOCT_UINT32											ulUserEventId;
	tOCTVC1_VSPMP_VOC_CONFERENCE_PARTICIPANT_GROUP_ENUM	ulParticipantGroup;
	tOCT_BOOL32											ulMuteFlag;
	tOCT_BOOL32											ulPrimeSpeakerFlag;

} tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_ADD_PARTICIPANT_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_ADD_PARTICIPANT_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hConfBridge
 		Handle of the DSP Conference Bridge.
	hPart
 		Handle of the Termination to Add.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hConfBridge;
	tOCTVC1_HANDLE		hPart;

} tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_ADD_PARTICIPANT_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_REMOVE_PARTICIPANT_CMD
 		DSP Participant Conference Bridge Add.

 Members:
	Header
 		OCTVC1 Message Header
	hConfBridge
 		Handle of the DSP Conference Bridge.
	hPart
 		Handle of the Termination to remove.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hConfBridge;
	tOCTVC1_HANDLE		hPart;

} tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_REMOVE_PARTICIPANT_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_REMOVE_PARTICIPANT_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hConfBridge
 		Handle of the DSP Conference Bridge.
	hPart
 		Handle of the Termination to remove.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hConfBridge;
	tOCTVC1_HANDLE		hPart;

} tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_REMOVE_PARTICIPANT_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_MUTE_PARTICIPANT_CMD
 		DSP Participant Conference Bridge Mute.

 Members:
	Header
 		OCTVC1 Message Header
	hConfBridge
 		Handle of the DSP Conference Bridge.
	hPart
 		Handle of the Termination to remove.
	ulMuteFlag
 		Specifies if the participant is muted in the conference.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hConfBridge;
	tOCTVC1_HANDLE		hPart;
	tOCT_BOOL32			ulMuteFlag;

} tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_MUTE_PARTICIPANT_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_MUTE_PARTICIPANT_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hConfBridge
 		Handle of the DSP Conference Bridge.
	hPart
 		Handle of the Termination to remove.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hConfBridge;
	tOCTVC1_HANDLE		hPart;

} tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_MUTE_PARTICIPANT_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_PARTICIPANT_CMD
 		DSP Participant Conference Bridge info.

 Members:
	Header
 		OCTVC1 Message Header
	SubObjectGet
 		Generic sub-object get structure.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_CURSOR_HANDLE_GET_HANDLE	SubObjectGet;

} tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_PARTICIPANT_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_PARTICIPANT_RSP

 Members:
	Header
 		OCTVC1 Message Header
	SubObjectGet
	ulParticipantGroup
 		Specifies participant group.
	ulMuteFlag
 		Specifies if the participant is muted in the conference.
	ulPrimeSpeakerFlag
 		Specifies if the participant is the Prime Speaker.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER									Header;
	tOCTVC1_CURSOR_HANDLE_GET_HANDLE					SubObjectGet;
	tOCTVC1_VSPMP_VOC_CONFERENCE_PARTICIPANT_GROUP_ENUM	ulParticipantGroup;
	tOCT_BOOL32											ulMuteFlag;
	tOCT_BOOL32											ulPrimeSpeakerFlag;

} tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_PARTICIPANT_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CMD
 		Debugging Tap read Buffer.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the Termination.
	ulReadByteOffset
 		Read byte offset.
	ulTapBufferReleaseFlag
 		Release the tap buffer when end of file is reached.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;
	tOCT_UINT32			ulReadByteOffset;
	tOCT_BOOL32			ulTapBufferReleaseFlag;

} tOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the Termination.
	ulEofFlag
 		Reached the end of file.
	ulNumBytesRead
 		Number of bytes read.
	abyReadData
 		Read data.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;
	tOCT_BOOL32			ulEofFlag;
	tOCT_UINT32			ulNumBytesRead;
	tOCT_UINT8			abyReadData[cOCTVC1_VSPMP_VOC_MAX_TAP_DATA_BYTE_SIZE];

} tOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_CMD
 		Debugging Tap record start Buffer.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the Termination.
	ulDurationMs
		Range:		[1000..]
		Default:	1000
 		Duration in milliseconds of the tap
	ulTapDataMask
	ulTapCtxMask
	ulWrapEnableFlag
		Default:	cOCT_TRUE
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_HANDLE						hTerm;
	tOCT_UINT32							ulDurationMs;
	tOCTVC1_VSPMP_VOC_TAP_DATA_MASK		ulTapDataMask;
	tOCTVC1_VSPMP_VOC_TAP_CONTEXT_MASK	ulTapCtxMask;
	tOCT_BOOL32							ulWrapEnableFlag;

} tOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the Termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CMD
 		Debugging Tap record stop Buffer.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the Termination.
	ulTapBufferReleaseFlag
		Default:	cOCT_FALSE
 		Whether or not to release the tap buffer when it is stopped.
 		NOTE: After the buffer is released, it will impossible to retreive its contents
 		afterwards.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;
	tOCT_BOOL32			ulTapBufferReleaseFlag;

} tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the Termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TONE_INFO_CMD
 		Get the info of a specific standard tone.

 Members:
	Header
 		OCTVC1 Message Header
	hTone
		Default:	cOCTVC1_HANDLE_INVALID
 		Handle object of the tone to get the info from
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hTone;

} tOCTVC1_VSPMP_VOC_MSG_TONE_INFO_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TONE_INFO_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTone
 		Handle object of the tone
	szToneName
 		Name assigned to the tone.
	ulFrequency1
 		First frequency of the tone.
	ulFrequency2
 		Second frequency of the tone. If the tone is single-frequency, set to 0.
	ulToneRelayId
 		ID assigned to the tone in the Tone Relay RFC
	ulToneRelayGroupId
 		Tone group the tone belongs to.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hTone;
	tOCT_UINT8				szToneName[32];
	tOCT_UINT32				ulFrequency1;
	tOCT_UINT32				ulFrequency2;
	tOCTVC1_TONE_ID_ENUM	ulToneRelayId;
	tOCTVC1_TONE_ID_ENUM	ulToneRelayGroupId;

} tOCTVC1_VSPMP_VOC_MSG_TONE_INFO_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TONE_LIST_CMD
 		List all the supported standard tones.

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_VSPMP_VOC_MSG_TONE_LIST_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TONE_LIST_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ToneList
 		List containing the handle object of every standard tone configured.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCTVC1_LIST_HANDLE_OBJECT_GET	ToneList;

} tOCTVC1_VSPMP_VOC_MSG_TONE_LIST_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD
 		Create a new user tone for detection and playout.

 Members:
	Header
 		OCTVC1 Message Header
	ulFrequency0
		Range:		[200..3500]
		Default:	200
 		First frequency of the tone, in Hz. 16-bit value.
	ulFrequency1
		Range:		[200..3500]
		Default:	0
 		Second frequency of the tone, in Hz. Zero indicates a mono-frequency tone.
 		16-bit value.
	Detection
 		User Tone Detection Parameters
	Playout
 		User Tone Playout Parameters
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER						Header;
	tOCT_UINT32								ulFrequency0;
	tOCT_UINT32								ulFrequency1;
	tOCTVC1_VSPMP_VOC_USER_TONE_DETECTION	Detection;
	tOCTVC1_VSPMP_VOC_USER_TONE_PLAYOUT		Playout;

} tOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_RSP

 Members:
	Header
	hUserTone
 		Handle of the newly created user tone.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hUserTone;

} tOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_USER_TONE_CLOSE_CMD

 Members:
	Header
	hUserTone
		Default:	cOCTVC1_HANDLE_INVALID
 		Handle of the user tone to remove.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hUserTone;

} tOCTVC1_VSPMP_VOC_MSG_USER_TONE_CLOSE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_USER_TONE_CLOSE_RSP

 Members:
	Header
	hUserTone
 		Handle of the user tone that was just removed.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hUserTone;

} tOCTVC1_VSPMP_VOC_MSG_USER_TONE_CLOSE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_USER_TONE_LIST_CMD

 Members:
	Header
	ObjectCursor
 		Object Cursor.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_CURSOR_HANDLE_OBJECT_GET	ObjectCursor;

} tOCTVC1_VSPMP_VOC_MSG_USER_TONE_LIST_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_USER_TONE_LIST_RSP

 Members:
	Header
	ObjectCursor
 		Object Cursor.
	ObjectList
 		List of user tones currently configured.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_CURSOR_HANDLE_OBJECT_GET	ObjectCursor;
	tOCTVC1_LIST_HANDLE_OBJECT_GET		ObjectList;

} tOCTVC1_VSPMP_VOC_MSG_USER_TONE_LIST_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_USER_TONE_INFO_CMD

 Members:
	Header
	hUserTone
		Default:	cOCTVC1_HANDLE_INVALID
 		Handle of the user tone.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hUserTone;

} tOCTVC1_VSPMP_VOC_MSG_USER_TONE_INFO_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_USER_TONE_INFO_RSP

 Members:
	Header
	hUserTone
 		Handle of the user tone.
	ulFrequency0
 		First frequency of the user tone.
	ulFrequency1
 		Second frequency of the user tone. 0 indicates a mono-frequency tone.
	Detection
 		User Tone Detection Parameters
	Playout
 		User Tone Playout Parameters
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER						Header;
	tOCTVC1_HANDLE_OBJECT					hUserTone;
	tOCT_UINT32								ulFrequency0;
	tOCT_UINT32								ulFrequency1;
	tOCTVC1_VSPMP_VOC_USER_TONE_DETECTION	Detection;
	tOCTVC1_VSPMP_VOC_USER_TONE_PLAYOUT		Playout;

} tOCTVC1_VSPMP_VOC_MSG_USER_TONE_INFO_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_OPEN_CMD
 		Create a new playlist.

 Members:
	Header
 		OCTVC1 Message Header
	ulMaxPlayoutEntry
		Range:		[1..cOCTVC1_VSPMP_VOC_PLAYLIST_MAX_ENTRY]
		Default:	16
 		Maximum number of playout entries supported by the playlist.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulMaxPlayoutEntry;

} tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_OPEN_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_OPEN_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hPlaylist
 		Unique playlist identifier
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hPlaylist;

} tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_OPEN_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_CLOSE_CMD

 Members:
	Header
 		OCTVC1 Message Header
	hPlaylist
		Default:	cOCTVC1_HANDLE_INVALID
 		Unique playlist identifier
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hPlaylist;

} tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_CLOSE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_CLOSE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hPlaylist
 		Unique playlist identifier
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hPlaylist;

} tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_CLOSE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ObjectCursor
 		Object cursor
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_CURSOR_HANDLE_OBJECT_GET	ObjectCursor;

} tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectCursor
 		Object cursor
	ObjectList
 		Generic handle object list structure
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_CURSOR_HANDLE_OBJECT_GET	ObjectCursor;
	tOCTVC1_LIST_HANDLE_OBJECT_GET		ObjectList;

} tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_STATS_CMD

 Members:
	Header
 		OCTVC1 Message Header
	hPlaylist
		Default:	cOCTVC1_HANDLE_INVALID
 		Unique playlist identifier
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hPlaylist;

} tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_STATS_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_STATS_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hPlaylist
 		Unique playlist identifier
	ulMaxPlayoutEntry
		Range:		[1..cOCTVC1_VSPMP_VOC_PLAYLIST_MAX_ENTRY]
 		Maximum number of playout entries supported by the list
	ulDependencyCount
 		Number of terms currently using this playlist.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hPlaylist;
	tOCT_UINT32				ulMaxPlayoutEntry;
	tOCT_UINT32				ulDependencyCount;

} tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_STATS_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_MODIFY_CMD

 Members:
	Header
 		OCTVC1 Message Header
	hPlaylist
		Default:	cOCTVC1_HANDLE_INVALID
 		Unique playlist identifier
	ulResetFlag
		Default:	cOCT_FALSE
 		When cOCT_TRUE, will reset every playout entry in the playlist.
	ulNumPlayoutEntry
		Range:		[1..cOCTVC1_VSPMP_VOC_MAX_PLAYOUT_ENTRY]
		Default:	1
 		Number of valid entries in aPlayoutEntry
	aPlayoutEntry
 		Array of playout entries, containing information about buffer or tone.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCTVC1_HANDLE_OBJECT			hPlaylist;
	tOCT_BOOL32						ulResetFlag;
	tOCT_UINT32						ulNumPlayoutEntry;
	tOCTVC1_VSPMP_VOC_PLAYOUT_ENTRY	aPlayoutEntry[cOCTVC1_VSPMP_VOC_MAX_PLAYOUT_ENTRY];

} tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_MODIFY_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_MODIFY_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hPlaylist
 		Unique playlist identifier
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hPlaylist;

} tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_MODIFY_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_ENTRY_CMD

 Members:
	Header
 		OCTVC1 Message Header
	SubObjectIdGet
 		Object cursor
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER								Header;
	tOCTVC1_CURSOR_HANDLE_OBJECT_GET_SUB_OBJECT_ID	SubObjectIdGet;

} tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_ENTRY_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_ENTRY_RSP

 Members:
	Header
 		OCTVC1 Message Header
	SubObjectIdGet
 		Object cursor
	SubObjectList
 		Generic handle object list structure
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER								Header;
	tOCTVC1_CURSOR_HANDLE_OBJECT_GET_SUB_OBJECT_ID	SubObjectIdGet;
	tOCTVC1_LIST_HANDLE_OBJECT_GET_SUB_OBJECT_ID	SubObjectList;

} tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_ENTRY_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_INFO_ENTRY_CMD

 Members:
	Header
 		OCTVC1 Message Header
	hPlaylist
		Default:	cOCTVC1_HANDLE_INVALID
 		Unique playlist identifier
	ulEntryIndex
 		Generic sub-object ID get structure
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hPlaylist;
	tOCTVC1_SUB_OBJECT_ID	ulEntryIndex;

} tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_INFO_ENTRY_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_INFO_ENTRY_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hPlaylist
 		Unique playlist identifier
	ulEntryIndex
 		Generic sub-object ID get structure
	PlayoutEntry
 		Array of playout entries, containing information about buffer or tone.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCTVC1_HANDLE_OBJECT			hPlaylist;
	tOCTVC1_SUB_OBJECT_ID			ulEntryIndex;
	tOCTVC1_VSPMP_VOC_PLAYOUT_ENTRY	PlayoutEntry;

} tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_INFO_ENTRY_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_CMD
 		Termination start playout object

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle
	ulUserEventId
		Default:	0
 		User specified identifier
	ulPlayoutDirection
		Default:	cOCTVC1_VSPMP_VOC_PLAYOUT_DIR_ENUM_TX
 		Playout direction
	ulRepeatForeverFlag
		Default:	cOCT_FALSE
 		When cOCT_TRUE, the configured list will be played until a STOP or PAUSE
 		command.
	ulForceStartFlag
		Default:	cOCT_FALSE
 		Force the start of the playout. If playout was already started,
 		it will restart using the supplied playlist
	ulMixVoiceFlag
		Default:	cOCT_FALSE
 		Whether or not to mix voice with playout.
	ulNumPlayoutEntry
		Range:		[1..cOCTVC1_VSPMP_VOC_MAX_PLAYOUT_ENTRY]
		Default:	1
 		Number of valid playout entries in aPlayoutEntry
	aPlayoutEntry
 		Array of playout entries, containing information about buffer or tone.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_HANDLE						hTerm;
	tOCT_UINT32							ulUserEventId;
	tOCTVC1_VSPMP_VOC_PLAYOUT_DIR_ENUM	ulPlayoutDirection;
	tOCT_BOOL32							ulRepeatForeverFlag;
	tOCT_BOOL32							ulForceStartFlag;
	tOCT_BOOL32							ulMixVoiceFlag;
	tOCT_UINT32							ulNumPlayoutEntry;
	tOCTVC1_VSPMP_VOC_PLAYOUT_ENTRY		aPlayoutEntry[cOCTVC1_VSPMP_VOC_MAX_PLAYOUT_ENTRY];

} tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_FROM_PLAYLIST_CMD
 		Termination start playout object from a preconfigures playlist

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle
	ulUserEventId
		Default:	0
 		User specified identifier
	ulPlayoutDirection
		Default:	cOCTVC1_VSPMP_VOC_PLAYOUT_DIR_ENUM_TX
 		Playout direction
	ulRepeatForeverFlag
		Default:	cOCT_FALSE
 		When cOCT_TRUE, the configures list will be played until a STOP or PAUSE
 		command.
	ulForceStartFlag
		Default:	cOCT_FALSE
 		Force the start of the playout. If playout was already started,
 		it will restart from the beginning of the supplied playlist
	hPlaylist
		Default:	cOCTVC1_HANDLE_INVALID
 		Unique identifier of the playlist to play
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_HANDLE						hTerm;
	tOCT_UINT32							ulUserEventId;
	tOCTVC1_VSPMP_VOC_PLAYOUT_DIR_ENUM	ulPlayoutDirection;
	tOCT_BOOL32							ulRepeatForeverFlag;
	tOCT_BOOL32							ulForceStartFlag;
	tOCTVC1_HANDLE_OBJECT				hPlaylist;

} tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_FROM_PLAYLIST_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_FROM_PLAYLIST_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_FROM_PLAYLIST_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_CMD

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_PAUSE_PLAYOUT_CMD

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VOC_MSG_TERM_PAUSE_PLAYOUT_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_PAUSE_PLAYOUT_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle
	ulPlayoutTimeMs
 		Time, in ms, at which the playout was paused (from the beginning of the list)
	ulEntryTimeMs
 		Time, in ms, at which the playout was paused (from the beginning of the current
 		entry)
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;
	tOCT_UINT32			ulPlayoutTimeMs;
	tOCT_UINT32			ulEntryTimeMs;

} tOCTVC1_VSPMP_VOC_MSG_TERM_PAUSE_PLAYOUT_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_RESUME_PLAYOUT_CMD

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle
	lResumeOffsetMs
		Default:	0
 		Offset in ms where to resume the playout (from position of pause)
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;
	tOCT_INT32			lResumeOffsetMs;

} tOCTVC1_VSPMP_VOC_MSG_TERM_RESUME_PLAYOUT_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_RESUME_PLAYOUT_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VOC_MSG_TERM_RESUME_PLAYOUT_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_PLAYOUT_CMD

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTerm;

} tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_PLAYOUT_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_PLAYOUT_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Termination handle
	ulStatus
 		Playout status of the termination.
	ulUserEventId
 		Playout User event ID
	hPlaylist
 		Handle of the pre-generated playlist currently playing
	ulPlayoutDirection
 		Direction in which the playout is active
	ulTotalPlayoutDurationMs
 		Summation in ms of all the playout entries configures to play
	ulTotalPlayoutTimeMs
 		Playout time in ms since the beginning of the playout
	ulCurEntryIndex
 		Index in aPlayoutEntry of the entry currently playing
	ulCurEntryTimeMs
 		Playout time in ms since the beginning of the currently playing playout entry
	aPlayoutEntry
 		Array of playout entries, containing information about buffer or tone.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER						Header;
	tOCTVC1_HANDLE							hTerm;
	tOCTVC1_VSPMP_VOC_PLAYOUT_STATUS_ENUM	ulStatus;
	tOCT_UINT32								ulUserEventId;
	tOCTVC1_HANDLE_OBJECT					hPlaylist;
	tOCTVC1_VSPMP_VOC_PLAYOUT_DIR_ENUM		ulPlayoutDirection;
	tOCT_UINT32								ulTotalPlayoutDurationMs;
	tOCT_UINT32								ulTotalPlayoutTimeMs;
	tOCT_UINT32								ulCurEntryIndex;
	tOCT_UINT32								ulCurEntryTimeMs;
	tOCTVC1_VSPMP_VOC_PLAYOUT_ENTRY			aPlayoutEntry[cOCTVC1_VSPMP_VOC_MAX_PLAYOUT_ENTRY];

} tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_PLAYOUT_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_ADD_RECORDER_CMD
 		Add a recorder object to a Termination.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the Termination.
	hTermRecorder
 		Handle of the recorder Termination that outputs the recorded signal.
	ulRecordMode
		Default:	cOCTVC1_VSPMP_VOC_TERM_RECORD_MODE_ENUM_RXTX
 		Recorder Termination recording mode.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER						Header;
	tOCTVC1_HANDLE							hTerm;
	tOCTVC1_HANDLE							hTermRecorder;
	tOCTVC1_VSPMP_VOC_TERM_RECORD_MODE_ENUM	ulRecordMode;

} tOCTVC1_VSPMP_VOC_MSG_TERM_ADD_RECORDER_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_ADD_RECORDER_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the Termination.
	hRecorder
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE			hTerm;
	tOCTVC1_SUB_OBJECT_ID	hRecorder;

} tOCTVC1_VSPMP_VOC_MSG_TERM_ADD_RECORDER_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_REMOVE_RECORDER_CMD
 		Remove a recorder object from a Termination.

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the Termination.
	hRecorder
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE			hTerm;
	tOCTVC1_SUB_OBJECT_ID	hRecorder;

} tOCTVC1_VSPMP_VOC_MSG_TERM_REMOVE_RECORDER_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_REMOVE_RECORDER_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTerm
 		Handle of the Termination.
	hRecorder
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE			hTerm;
	tOCTVC1_SUB_OBJECT_ID	hRecorder;

} tOCTVC1_VSPMP_VOC_MSG_TERM_REMOVE_RECORDER_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RECORDER_CMD

 Members:
	Header
 		OCTVC1 Message Header
	SubObjectIdGet
 		Object cursor
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER						Header;
	tOCTVC1_CURSOR_HANDLE_GET_SUB_OBJECT_ID	SubObjectIdGet;

} tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RECORDER_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RECORDER_RSP

 Members:
	Header
 		OCTVC1 Message Header
	SubObjectIdGet
 		Object cursor
	hTermRecorder
 		Handle of the recorder Termination.
	ulRecordMode
 		Recorder Termination recording mode.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER						Header;
	tOCTVC1_CURSOR_HANDLE_GET_SUB_OBJECT_ID	SubObjectIdGet;
	tOCTVC1_HANDLE							hTermRecorder;
	tOCTVC1_VSPMP_VOC_TERM_RECORD_MODE_ENUM	ulRecordMode;

} tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RECORDER_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_OPEN_CMD
 		This command opens a Transcoder and Rate Adaptation Unit (TRAU) framer.

 Members:
	Header
 		OCTVC1 Message Header
	hVspMgrProcess
		Default:	1
 		Handle of the VSP Manager process.
	ulFirstRxTsstId
		Default:	cOCTVC1_VSPMP_VOC_INVALID_TSST
 		The first Rx TDM timeslot of the group contiguous TDM timeslots from which the
 		TRAU framer reads TRAU data.
	ulFirstTxTsstId
		Default:	cOCTVC1_VSPMP_VOC_INVALID_TSST
 		The first Tx TDM timeslot of the group of contiguous TDM timeslots in which the
 		TRAU framer writes TRAU data.
	ulSamplingPeriodMs
		Default:	cOCTVC1_VSPMP_VOC_TRAU_FRAMER1_SAMPLING_PERIOD_ENUM_10MS
 		Interval, in milliseconds, between each packet sent by the TRAU framer.
	ulMonitoringEventFlag
		Default:	cOCT_FALSE
 		Whether or not to enable the TRAU framer monitoring mechanism for debugging
 		purposes.
	hDestObj
		Default:	cOCTVC1_HANDLE_INVALID
 		Handle of the destination Logical Object.
	ulDestObjPort
		Default:	0
 		Input Packet Port on the destination Logical Object.
	ulDestObjFifoId
		Default:	cOCTVC1_FIFO_ID_INVALID
 		FIFO ID from which the destination Logical Object receives packets.
	hEventDestObj
		Default:	cOCTVC1_HANDLE_INVALID
 		Handle of the destination Logical Object to which event packets are sent.
	ulEventDestObjPort
		Default:	0
 		Port of the object that events will be sent to
	ulEventDestObjFifoId
		Default:	cOCTVC1_FIFO_ID_INVALID
 		FIFO ID from which the destination Logical Object receives packets.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER									Header;
	tOCT_UINT32											hVspMgrProcess;
	tOCT_UINT32											ulFirstRxTsstId;
	tOCT_UINT32											ulFirstTxTsstId;
	tOCTVC1_VSPMP_VOC_TRAU_FRAMER1_SAMPLING_PERIOD_ENUM	ulSamplingPeriodMs;
	tOCT_BOOL32											ulMonitoringEventFlag;
	tOCTVC1_HANDLE										hDestObj;
	tOCT_UINT32											ulDestObjPort;
	tOCT_UINT32											ulDestObjFifoId;
	tOCTVC1_HANDLE										hEventDestObj;
	tOCT_UINT32											ulEventDestObjPort;
	tOCT_UINT32											ulEventDestObjFifoId;

} tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_OPEN_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_OPEN_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTrauFramer
 		Handle of the TRAU framer.
	ulFifoId
 		FIFO ID from which the TRAU framer receives packets.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTrauFramer;
	tOCT_UINT32			ulFifoId;

} tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_OPEN_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_CLOSE_CMD
 		This command removes the association with the group of Rx/Tx TDM timeslots,
 		ends the connection with the destination object, and closes the TRAU framer.

 Members:
	Header
 		OCTVC1 Message Header
	hTrauFramer
		Default:	cOCTVC1_HANDLE_INVALID
 		Handle of the TRAU framer.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTrauFramer;

} tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_CLOSE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_CLOSE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTrauFramer
 		Handle of the TRAU framer.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTrauFramer;

} tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_CLOSE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_INFO_CMD
 		This command returns information about a TRAU framer.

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

} tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_INFO_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_INFO_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulFirstRxTsstId
 		The first Rx TDM timeslot of the group of contiguous TDM timeslots from which
 		the TRAU framer reads TRAU data.
	ulFirstTxTsstId
 		The first Tx TDM timeslot of the group of contiguous TDM timeslots in which the
 		TRAU framer writes TRAU data.
	ulFifoId
 		FIFO ID from which the TRAU framer receives packets.
	ulSamplingPeriodMs
 		Interval, in milliseconds, between each packet sent by TRAU framer.
	hDestObj
 		Handle of the destination Logical Object.
	ulDestObjPort
 		Input Packet Port on the destination Logical Object.
	ulDestObjFifoId
 		FIFO ID from which the destination Logical Object receives packets.
	hEventDestObj
 		Handle of the destination Logical Object to which event packets are sent.
	ulEventDestObjPort
 		Input Packet Port on the destination Logical Object.
	ulEventDestObjFifoId
 		FIFO ID from which the destination Logical Object receives packets.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER									Header;
	tOCTVC1_CURSOR_HANDLE_GET							ObjectGet;
	tOCT_UINT32											ulFirstRxTsstId;
	tOCT_UINT32											ulFirstTxTsstId;
	tOCT_UINT32											ulFifoId;
	tOCTVC1_VSPMP_VOC_TRAU_FRAMER1_SAMPLING_PERIOD_ENUM	ulSamplingPeriodMs;
	tOCTVC1_HANDLE										hDestObj;
	tOCT_UINT32											ulDestObjPort;
	tOCT_UINT32											ulDestObjFifoId;
	tOCTVC1_HANDLE										hEventDestObj;
	tOCT_UINT32											ulEventDestObjPort;
	tOCT_UINT32											ulEventDestObjFifoId;

} tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_INFO_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_STATS_CMD
 		This command returns statistics for a TRAU framer.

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

} tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_STATS_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_STATS_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	aulChannelStateMask
 		Bit field providing the state of all channels of this TRAU framer.
	aulRxTdmFrameCnt
 		Number of valid TRAU frames received on TDM.
	ausRxTdmBadFrameSequenceCnt
 		Number of TRAU frames received with a bad sequence identifier.
	ausRxTdmInvalidChecksumCnt
 		Number of TRAU frame received with an invalid checksum.
	ulRxPktCnt
 		Number of packets received.
	ulTxPktCnt
 		Number of packets sent.
	usRxMipsProtectionDropCnt
 		Estimated number of packets dropped when MIPS protection is activated in the Rx
 		direction.
	usTxMipsProtectionDropCnt
 		Estimated number of packets dropped when MIPS protection is activated in the Tx
 		direction.
	usRxInvalidPktSizeCnt
 		Number of packets received with an invalid packet size.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;
	tOCT_UINT32					aulChannelStateMask[cOCTVC1_VSPMP_VOC_TRAU_FRAMER1_CHANNEL_BIT_MASK_SIZE];
	tOCT_UINT32					aulRxTdmFrameCnt[cOCTVC1_VSPMP_VOC_TRAU_FRAMER1_MAX_NUM_CHANNEL_SUPPORTED];
	tOCT_UINT16					ausRxTdmBadFrameSequenceCnt[cOCTVC1_VSPMP_VOC_TRAU_FRAMER1_MAX_NUM_CHANNEL_SUPPORTED];
	tOCT_UINT16					ausRxTdmInvalidChecksumCnt[cOCTVC1_VSPMP_VOC_TRAU_FRAMER1_MAX_NUM_CHANNEL_SUPPORTED];
	tOCT_UINT32					ulRxPktCnt;
	tOCT_UINT32					ulTxPktCnt;
	tOCT_UINT32					usRxMipsProtectionDropCnt;
	tOCT_UINT32					usTxMipsProtectionDropCnt;
	tOCT_UINT32					usRxInvalidPktSizeCnt;

} tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_STATS_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_MODIFY_DEST_CMD
 		This command sets the destination parameters of Output Packet Port of the
 		specified TRAU framer.

 Members:
	Header
 		OCTVC1 Message Header
	hTrauFramer
		Default:	cOCTVC1_HANDLE_INVALID
 		Handle of the TRAU framer.
	hDestObj
		Default:	cOCTVC1_HANDLE_INVALID
 		Handle of the destination Logical Object.
	ulDestObjPort
		Default:	0
 		Input Packet Port on the destination Logical Object.
	ulDestObjFifoId
		Default:	cOCTVC1_FIFO_ID_INVALID
 		FIFO ID from which the destination Logical Object receives packets.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTrauFramer;
	tOCTVC1_HANDLE		hDestObj;
	tOCT_UINT32			ulDestObjPort;
	tOCT_UINT32			ulDestObjFifoId;

} tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_MODIFY_DEST_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_MODIFY_DEST_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hTrauFramer
 		Handle of the TRAU framer.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hTrauFramer;

} tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_MODIFY_DEST_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_OPEN_CMD
 		This command opens an Rx High-Level Data Link Control (HDLC) termination.

 Members:
	Header
 		OCTVC1 Message Header
	hVspMgrProcess
		Default:	1
 		Handle of the VSP Manager process.
	ulTsstId
		Default:	cOCTVC1_VSPMP_VOC_INVALID_TSST
 		Input TDM timeslot from which the HDLC termination reads samples.
	ulFramingMode
		Default:	cOCTVC1_VSPMP_VOC_HDLC_TERM_FRAMING_MODE_ENUM_SYNCHRONOUS
 		Transparency method used to extract and generate HDLC frames.
	ulFcsLength
		Default:	cOCTVC1_VSPMP_VOC_HDLC_TERM_FCS_LENGTH_ENUM_16_BIT
 		Length of the FCS (CRC) calculation.
	ulMinOutputFrameSize
		Range:		[cOCTVC1_VSPMP_VOC_HDLC_MIN_FRAME_SIZE..cOCTVC1_VSPMP_VOC_HDLC_MAX_FRAME_SIZE]
		Default:	cOCTVC1_VSPMP_VOC_HDLC_MIN_FRAME_SIZE
 		Minimum HDLC frame size, in bytes, allowed by the MGW (after bit un-stuffing).
	ulMaxOutputFrameSize
		Range:		[cOCTVC1_VSPMP_VOC_HDLC_MIN_FRAME_SIZE..cOCTVC1_VSPMP_VOC_HDLC_MAX_FRAME_SIZE]
		Default:	cOCTVC1_VSPMP_VOC_HDLC_MAX_FRAME_SIZE
 		Maximum HDLC frame size, in bytes, allowed by the MGW (after bit un-stuffing).
	ulMonitoringEventFlag
		Default:	cOCT_FALSE
 		Whether or not to enable the HDLC RX termination monitoring mechanism for
 		debugging purposes.
	hDestObj
		Default:	cOCTVC1_HANDLE_INVALID
 		Handle of the destination Logical Object.
	ulDestObjPort
		Default:	0
 		Input Packet Port on the destination Logical Object.
	ulDestObjFifoId
		Default:	cOCTVC1_FIFO_ID_INVALID
 		FIFO ID from which the destination Logical Object receives packets.
	hEventDestObj
 		Handle of the destination Logical Object to which event packets are sent.
	ulEventDestObjPort
		Default:	0
 		Input Packet Port on the destination Logical Object.
	ulEventDestObjFifoId
		Default:	cOCTVC1_FIFO_ID_INVALID
 		FIFO ID from which the destination Logical Object receives packets.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER								Header;
	tOCT_UINT32										hVspMgrProcess;
	tOCT_UINT32										ulTsstId;
	tOCTVC1_VSPMP_VOC_HDLC_TERM_FRAMING_MODE_ENUM	ulFramingMode;
	tOCTVC1_VSPMP_VOC_HDLC_TERM_FCS_LENGTH_ENUM		ulFcsLength;
	tOCT_UINT32										ulMinOutputFrameSize;
	tOCT_UINT32										ulMaxOutputFrameSize;
	tOCT_BOOL32										ulMonitoringEventFlag;
	tOCTVC1_HANDLE									hDestObj;
	tOCT_UINT32										ulDestObjPort;
	tOCT_UINT32										ulDestObjFifoId;
	tOCTVC1_HANDLE									hEventDestObj;
	tOCT_UINT32										ulEventDestObjPort;
	tOCT_UINT32										ulEventDestObjFifoId;

} tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_OPEN_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_OPEN_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hHdlcRxTerm
 		Handle of the HDLC RX termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hHdlcRxTerm;

} tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_OPEN_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_CLOSE_CMD
 		This command closes a HDLC RX termination.

 Members:
	Header
 		OCTVC1 Message Header
	hHdlcRxTerm
		Default:	cOCTVC1_HANDLE_INVALID
 		Handle of the HDLC RX termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hHdlcRxTerm;

} tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_CLOSE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_CLOSE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hHdlcRxTerm
		Default:	cOCTVC1_HANDLE_INVALID
 		Handle of the HDLC RX termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hHdlcRxTerm;

} tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_CLOSE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_INFO_CMD
 		This command returns the configuration of an HDLC RX termination.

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

} tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_INFO_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_INFO_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulTsstId
 		The input TDM timeslot from which the HDLC termination reads samples.
	ulFramingMode
 		Transparency method used to extract and generate HDLC frames.
	ulFcsLength
 		Length of the Frame Check Sequence (FCS).
	ulMinOutputFrameSize
 		Minimum HDLC frame size, in bytes, allowed by the MGW (after bit un-stuffing).
	ulMaxOutputFrameSize
 		Maximum HDLC frame size, in bytes, allowed by the MGW (after bit un-stuffing).
	ulMonitoringEventFlag
 		Whether or not to enable the HDLC RX termination monitoring mechanism for
 		debugging purposes.
	hDestObj
 		Handle of the destination Logical Object.
	ulDestObjPort
 		Input Packet Port on the destination Logical Object.
	ulDestObjFifoId
 		FIFO ID from which the destination Logical Object receives packets.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER								Header;
	tOCTVC1_CURSOR_HANDLE_GET						ObjectGet;
	tOCT_UINT32										ulTsstId;
	tOCTVC1_VSPMP_VOC_HDLC_TERM_FRAMING_MODE_ENUM	ulFramingMode;
	tOCTVC1_VSPMP_VOC_HDLC_TERM_FCS_LENGTH_ENUM		ulFcsLength;
	tOCT_UINT32										ulMinOutputFrameSize;
	tOCT_UINT32										ulMaxOutputFrameSize;
	tOCT_BOOL32										ulMonitoringEventFlag;
	tOCTVC1_HANDLE									hDestObj;
	tOCT_UINT32										ulDestObjPort;
	tOCT_UINT32										ulDestObjFifoId;

} tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_INFO_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_STATS_CMD
 		This command returns statistics for an Rx HDLC termination.

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulResetStatsFlag
		Default:	cOCT_FALSE
 		Whether or not to reset the statistics counters to zero after the current
 		values are returned.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;
	tOCT_BOOL32					ulResetStatsFlag;

} tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_STATS_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_STATS_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulFrameCnt
 		Number of valid HDLC frames received by the HDLC termination.
	aulByteCnt
 		Number of bytes received in valid HDLC frames by the HDLC termination.
	ulInvalidFcsFrameCnt
 		Number of HDLC frames received with an invalid FCS.
	ulInvalidLengthFrameCnt
 		Number of HDLC frames received with invalid length (smaller than
 		ulMinOutputFrameSize or greater than ulMaxOutputFrameSize).
	ulNonOctetAlignedFrameCnt
 		Number of frames whose length is not a multiple number of bytes after bit
 		un-stuffing.
	ulAbortSequenceCnt
 		Number of ABORT sequences detected. ABORT is triggered on the detection of the
 		0x7F bit sequence during reception of an HDLC frame.
	ulMipsProtectionDropCnt
 		Estimated number of packets dropped when MIPS protection is activated in the RX
 		direction.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;
	tOCT_UINT32					ulFrameCnt;
	tOCT_UINT32					aulByteCnt[2];
	tOCT_UINT32					ulInvalidFcsFrameCnt;
	tOCT_UINT32					ulInvalidLengthFrameCnt;
	tOCT_UINT32					ulNonOctetAlignedFrameCnt;
	tOCT_UINT32					ulAbortSequenceCnt;
	tOCT_UINT32					ulMipsProtectionDropCnt;

} tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_STATS_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_MODIFY_DEST_CMD
 		This command sets the destination parameters of Output Packet Port of the
 		specified HDLC RX termination.

 Members:
	Header
 		OCTVC1 Message Header
	hHdlcRxTerm
		Default:	cOCTVC1_HANDLE_INVALID
 		Handle of the HDLC RX termination.
	hDestObj
		Default:	cOCTVC1_HANDLE_INVALID
 		Handle of the destination Logical Object.
	ulDestObjPort
		Default:	0
 		Input Packet Port on the destination Logical Object.
	ulDestObjFifoId
		Default:	cOCTVC1_FIFO_ID_INVALID
 		FIFO ID from which the destination Logical Object receives packets.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hHdlcRxTerm;
	tOCTVC1_HANDLE		hDestObj;
	tOCT_UINT32			ulDestObjPort;
	tOCT_UINT32			ulDestObjFifoId;

} tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_MODIFY_DEST_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_MODIFY_DEST_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hHdlcRxTerm
 		Handle of the HDLC RX termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hHdlcRxTerm;

} tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_MODIFY_DEST_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_OPEN_CMD
 		This command opens a Tx High-Level Data Link Control (HDLC) termination.

 Members:
	Header
 		OCTVC1 Message Header
	hVspMgrProcess
		Default:	1
 		Handle of the VSP Manager process.
	ulTsstId
		Default:	cOCTVC1_VSPMP_VOC_INVALID_TSST
 		Output TDM timeslot in which the HDLC TX termination writes its samples.
	ulFramingMode
		Default:	cOCTVC1_VSPMP_VOC_HDLC_TERM_FRAMING_MODE_ENUM_SYNCHRONOUS
 		Transparency method used to extract and generate HDLC frames.
	ulFcsLength
		Default:	cOCTVC1_VSPMP_VOC_HDLC_TERM_FCS_LENGTH_ENUM_16_BIT
 		Lenght of the FCS (CRC) calculation.
	ulMinInputFrameSize
		Range:		[cOCTVC1_VSPMP_VOC_HDLC_MIN_FRAME_SIZE..cOCTVC1_VSPMP_VOC_HDLC_MAX_FRAME_SIZE]
		Default:	cOCTVC1_VSPMP_VOC_HDLC_MIN_FRAME_SIZE
 		Minimum HDLC frame size, in bytes, allowed by the MGW (before bit stuffing).
	ulMaxInputFrameSize
		Range:		[cOCTVC1_VSPMP_VOC_HDLC_MIN_FRAME_SIZE..cOCTVC1_VSPMP_VOC_HDLC_MAX_FRAME_SIZE]
		Default:	cOCTVC1_VSPMP_VOC_HDLC_MAX_FRAME_SIZE
 		Maximum HDLC frame size, in bytes, allowed by the MGW (before bit stuffing).
	ulInputFrameBufferByteSize
		Range:		[4..cOCTVC1_VSPMP_VOC_HDLC_MAX_INPUT_BUFFER_BYTE_SIZE]
		Default:	cOCTVC1_VSPMP_VOC_HDLC_MAX_INPUT_BUFFER_BYTE_SIZE
 		Number of bytes of HDLC frames that can be buffered for transmission to TDM.
 		This buffer size considers CRC, bit stuffing, opening and closing flags.
	ulMergeOpenCloseFlags
		Default:	cOCT_TRUE
 		Whether consecutive HDLC frames are delimited by one flag (merged) or two flags
 		(explicit end of previous frame, start of following frame).
	ulMonitoringEventFlag
		Default:	cOCT_FALSE
 		Whether or not to enable the HDLC Tx termination monitoring mechanism for
 		debugging purposes.
	hEventDestObj
 		Handle of the destination Logical Object to which event packets are sent.
	ulEventDestObjPort
		Default:	0
 		Input Packet Port on the destination Logical Object.
	ulEventDestObjFifoId
		Default:	cOCTVC1_FIFO_ID_INVALID
 		FIFO ID from which the destination Logical Object receives packets.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER								Header;
	tOCT_UINT32										hVspMgrProcess;
	tOCT_UINT32										ulTsstId;
	tOCTVC1_VSPMP_VOC_HDLC_TERM_FRAMING_MODE_ENUM	ulFramingMode;
	tOCTVC1_VSPMP_VOC_HDLC_TERM_FCS_LENGTH_ENUM		ulFcsLength;
	tOCT_UINT32										ulMinInputFrameSize;
	tOCT_UINT32										ulMaxInputFrameSize;
	tOCT_UINT32										ulInputFrameBufferByteSize;
	tOCT_BOOL32										ulMergeOpenCloseFlags;
	tOCT_BOOL32										ulMonitoringEventFlag;
	tOCTVC1_HANDLE									hEventDestObj;
	tOCT_UINT32										ulEventDestObjPort;
	tOCT_UINT32										ulEventDestObjFifoId;

} tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_OPEN_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_OPEN_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hHdlcTxTerm
 		Handle of the HDLC TX termination.
	ulFifoId
 		FIFO ID from which the HDLC TX termination receives packets.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hHdlcTxTerm;
	tOCT_UINT32			ulFifoId;

} tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_OPEN_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_CLOSE_CMD
 		This command removes the association between the HDLC termination and the TSST,
 		ends the connection with the destination object, and closes the Tx HDLC
 		termination.

 Members:
	Header
 		OCTVC1 Message Header
	hHdlcTxTerm
		Default:	cOCTVC1_HANDLE_INVALID
 		Handle of the HDLC TX termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hHdlcTxTerm;

} tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_CLOSE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_CLOSE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hHdlcTxTerm
		Default:	cOCTVC1_HANDLE_INVALID
 		Handle of the HDLC TX termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hHdlcTxTerm;

} tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_CLOSE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_INFO_CMD
 		This command returns the configuration of a Tx HDLC termination.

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

} tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_INFO_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_INFO_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulFifoId
 		FIFO ID from which the HDLC TX termination receives packets.
	ulTsstId
 		Output TDM timeslot in which the HDLC TX termination writes its samples.
	ulFramingMode
 		Transparency method used to extract and generate HDLC frames.
	ulFcsLength
 		Length of the Frame Check Sequence (FCS).
	ulMinInputFrameSize
 		Minimum HDLC frame size, in bytes, allowed by the MGW (before bit un-stuffing).
	ulMaxInputFrameSize
 		Maximum HDLC frame size, in bytes, allowed by the MGW (before bit un-stuffing).
	ulInputFrameBufferByteSize
 		Number of bytes of HDLC frames that can be buffered for transmission to TDM.
	ulMergeOpenCloseFlags
 		Whether consecutive HDLC frames are delimited by one flag (merged) or two flags
 		(explicit end of previous frame, start of following frame).
	ulMonitoringEventFlag
 		Whether or not to enable the HDLC TX termination monitoring mechanism for
 		debugging purposes.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER								Header;
	tOCTVC1_CURSOR_HANDLE_GET						ObjectGet;
	tOCT_UINT32										ulFifoId;
	tOCT_UINT32										ulTsstId;
	tOCTVC1_VSPMP_VOC_HDLC_TERM_FRAMING_MODE_ENUM	ulFramingMode;
	tOCTVC1_VSPMP_VOC_HDLC_TERM_FCS_LENGTH_ENUM		ulFcsLength;
	tOCT_UINT32										ulMinInputFrameSize;
	tOCT_UINT32										ulMaxInputFrameSize;
	tOCT_UINT32										ulInputFrameBufferByteSize;
	tOCT_BOOL32										ulMergeOpenCloseFlags;
	tOCT_BOOL32										ulMonitoringEventFlag;

} tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_INFO_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_STATS_CMD
 		This command returns the stats of a HDLC TX termination

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulResetStatsFlag
		Default:	cOCT_FALSE
 		Whether or not to reset the statistics counters to zero after the current
 		values are returned.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;
	tOCT_BOOL32					ulResetStatsFlag;

} tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_STATS_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_STATS_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulFrameCnt
 		Number of valid HDLC frames sent by the termination.
	aulByteCnt
 		Number of bytes sent by the HDLC termination.
	ulInvalidLengthFrameCnt
 		Number of HDLC frames received with invalid length (smaller than
 		ulMinInputFrameSize or greater than ulMaxInputFrameSize).
	ulFrameBufferOverflowDropCnt
 		Number of frames dropped due to overflow of the buffer holding HDLC frames for
 		transmission.
	ulFifoOverflowCnt
 		Number of times that the internal FIFO of HDLC_TX_TERM overflowed and all
 		pending packets were discarded.
	ulFrameBufferByteFree
 		Number of bytes free in the buffer holding HDLC frames for TDM transmission.
	ulMipsProtectionDropCnt
 		Estimated number of packets dropped when MIPS protection is activated in the Tx
 		direction.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;
	tOCT_UINT32					ulFrameCnt;
	tOCT_UINT32					aulByteCnt[2];
	tOCT_UINT32					ulInvalidLengthFrameCnt;
	tOCT_UINT32					ulFrameBufferOverflowDropCnt;
	tOCT_UINT32					ulFifoOverflowCnt;
	tOCT_UINT32					ulFrameBufferByteFree;
	tOCT_UINT32					ulMipsProtectionDropCnt;

} tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_STATS_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_OPEN_CMD
 		This command opens a CAS termination on a Tx and Rx TDM timeslot.

 Members:
	Header
 		OCTVC1 Message Header
	hVspMgrProcess
		Default:	1
 		Handle of the VSP Manager process.
	ulRxTsstId
		Default:	cOCTVC1_VSPMP_VOC_INVALID_TSST
 		The input TDM timeslot from which the CAS termination reads samples.
	ulTxTsstId
		Default:	cOCTVC1_VSPMP_VOC_INVALID_TSST
 		Output TDM timeslot in which the CAS termination writes its samples.
	ulTrunkType
		Default:	cOCTVC1_VSPMP_VOC_CAS_TERM_TRUNK_TYPE_ENUM_E1
 		The TDM trunk type.
	ulTxAlarmState
		Range:		[cOCTVC1_VSPMP_VOC_CAS_TERM_ALARM_MASK_DISABLE..cOCTVC1_VSPMP_VOC_CAS_TERM_ALARM_MASK_ENABLE_E1]
		Default:	cOCTVC1_VSPMP_VOC_CAS_TERM_ALARM_MASK_DISABLE
 		The initial alarm bit value transmitted on the TDM Tx timeslot.
	ulTxSpareBits
		Range:		[0..7]
		Default:	7
 		The initial spare bits values transmitted on the TDM Tx timeslot.
	aulTxChannelValue
		Default:	0xD
 		The initial CAS channel bits values transmitted on the TDM TX timeslot.
	ulRxPersistence
		Range:		[1..20]
		Default:	1
 		The number of consecutive times a new CAS channel bits value must be detected
 		at the CAS termination TDM input to trigger a CAS change event.
	ulRxChangeBitMask
		Default:	cOCTVC1_VSPMP_VOC_CAS_TERM_BIT_MASK_ALL
 		Bit mask specifying which combination of CAS channel bits are used to perform
 		the detection of CAS channel bits change.
	ulEventMask
		Default:	cOCTVC1_VSPMP_VOC_CAS_TERM_EVT_MASK_NONE
 		Bit field containing the list of API events that can be generated by this CAS
 		termination.
	ulUserEventId
		Default:	0
 		User-specified value that is included in the events packets generated by this
 		CAS termination.
	ulMonitoringEventFlag
		Default:	cOCT_FALSE
 		Whether or not to enable the CAS termination monitoring mechanism for debugging
 		purposes.
	hEventDestObj
		Default:	cOCTVC1_HANDLE_INVALID
 		Handle of the destination Logical Object to which event packets will be sent.
	ulEventDestObjPort
		Default:	0
 		Input Packet Port on the destination Logical Object.
	ulEventDestObjFifoId
		Default:	cOCTVC1_FIFO_ID_INVALID
 		FIFO ID from which the destination Logical Object receives packets.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER							Header;
	tOCT_UINT32									hVspMgrProcess;
	tOCT_UINT32									ulRxTsstId;
	tOCT_UINT32									ulTxTsstId;
	tOCTVC1_VSPMP_VOC_CAS_TERM_TRUNK_TYPE_ENUM	ulTrunkType;
	tOCTVC1_VSPMP_VOC_CAS_TERM_ALARM_MASK		ulTxAlarmState;
	tOCT_UINT32									ulTxSpareBits;
	tOCT_UINT32									aulTxChannelValue[cOCTVC1_VSPMP_VOC_CAS_TERM_MAX_NUM_CHAN];
	tOCT_UINT32									ulRxPersistence;
	tOCTVC1_VSPMP_VOC_CAS_TERM_BIT_MASK			ulRxChangeBitMask;
	tOCTVC1_VSPMP_VOC_CAS_TERM_EVT_MASK			ulEventMask;
	tOCT_UINT32									ulUserEventId;
	tOCT_BOOL32									ulMonitoringEventFlag;
	tOCTVC1_HANDLE								hEventDestObj;
	tOCT_UINT32									ulEventDestObjPort;
	tOCT_UINT32									ulEventDestObjFifoId;

} tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_OPEN_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_OPEN_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hCasTerm
 		Handle of the CAS termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hCasTerm;

} tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_OPEN_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_CLOSE_CMD
 		This command closes a CAS termination.

 Members:
	Header
 		OCTVC1 Message Header
	hCasTerm
		Default:	cOCTVC1_HANDLE_INVALID
 		Handle of the CAS termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hCasTerm;

} tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_CLOSE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_CLOSE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hCasTerm
		Default:	cOCTVC1_HANDLE_INVALID
 		Handle of the CAS termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hCasTerm;

} tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_CLOSE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_INFO_CMD
 		This command returns the configuration of a CAS termination.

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

} tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_INFO_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_INFO_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulRxTsstId
 		The input TDM timeslot from which the CAS termination reads samples.
	ulTxTsstId
 		The output TDM timeslot in which the CAS termination writes its samples.
	ulTrunkType
 		The TDM trunk type.
	ulTxAlarmState
 		The initial alarm bit value transmitted on the TDM Tx timeslot.
	ulTxSpareBits
 		The initial spare bits values transmitted on the TDM Tx timeslot.
	aulTxChannelValue
 		The initial CAS channel bits values transmitted on the TDM TX timeslot. Index 0
 		maps to channel 1.
	ulRxPersistence
 		The number of consecutive times a new CAS channel bits value must be seen to
 		trigger a CAS change event.
	ulRxChangeBitMask
 		Bit mask specifying which combination of CAS channel bits are used to perform
 		the detection of CAS channel bits change.
	ulEventMask
 		Bit field containing the list of API events that can be generated by this CAS
 		termination.
	ulUserEventId
 		User-specified value that is included in the events packets generated by this
 		CAS termination.
	ulMonitoringEventFlag
 		Whether or not to enable the CAS termination monitoring mechanism for debugging
 		purposes.
	hEventDestObj
 		Handle of the destination Logical Object to which event packets will be sent.
	ulEventDestObjPort
 		Input Packet Port on the destination Logical Object.
	ulEventDestObjFifoId
 		FIFO ID from which the destination Logical Object receives packets.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER							Header;
	tOCTVC1_CURSOR_HANDLE_GET					ObjectGet;
	tOCT_UINT32									ulRxTsstId;
	tOCT_UINT32									ulTxTsstId;
	tOCTVC1_VSPMP_VOC_CAS_TERM_TRUNK_TYPE_ENUM	ulTrunkType;
	tOCTVC1_VSPMP_VOC_CAS_TERM_ALARM_MASK		ulTxAlarmState;
	tOCT_UINT32									ulTxSpareBits;
	tOCT_UINT32									aulTxChannelValue[cOCTVC1_VSPMP_VOC_CAS_TERM_MAX_NUM_CHAN];
	tOCT_UINT32									ulRxPersistence;
	tOCTVC1_VSPMP_VOC_CAS_TERM_BIT_MASK			ulRxChangeBitMask;
	tOCTVC1_VSPMP_VOC_CAS_TERM_EVT_MASK			ulEventMask;
	tOCT_UINT32									ulUserEventId;
	tOCT_BOOL32									ulMonitoringEventFlag;
	tOCTVC1_HANDLE								hEventDestObj;
	tOCT_UINT32									ulEventDestObjPort;
	tOCT_UINT32									ulEventDestObjFifoId;

} tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_INFO_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_CMD
 		This command returns all last detected values of the CAS channels.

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

} tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulApiEventCnt
 		The number of API events generated by the CAS termination.
	ulRxAlarmState
 		The alarm bit value received on the TDM Rx timeslot.
	ulRxSpareBits
 		The spare bits values received on the TDM Rx timeslot.
	aulRxChannelValue
 		The CAS channel bits values received on the TDM Rx timeslot.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER						Header;
	tOCTVC1_CURSOR_HANDLE_GET				ObjectGet;
	tOCT_UINT32								ulApiEventCnt;
	tOCTVC1_VSPMP_VOC_CAS_TERM_ALARM_MASK	ulRxAlarmState;
	tOCT_UINT32								ulRxSpareBits;
	tOCT_UINT32								aulRxChannelValue[cOCTVC1_VSPMP_VOC_CAS_TERM_MAX_NUM_CHAN];

} tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_MODIFY_CMD
 		This command is used to modify the CAS control data and channel values

 Members:
	Header
 		OCTVC1 Message Header
	hCasTerm
		Default:	cOCTVC1_HANDLE_INVALID
 		Handle of the CAS termination.
	ulTxAlarmState
		Range:		[cOCTVC1_VSPMP_VOC_CAS_TERM_ALARM_MASK_DISABLE..cOCTVC1_VSPMP_VOC_CAS_TERM_ALARM_MASK_ENABLE_E1]
		Default:	cOCTVC1_DO_NOT_MODIFY
 		The alarm bit value transmitted on the TDM Tx timeslot.
	ulTxSpareBits
		Range:		[0..7]
		Default:	cOCTVC1_DO_NOT_MODIFY
 		The spare bits values transmitted on the TDM Tx timeslot.
	aulTxChannelValue
		Default:	cOCTVC1_DO_NOT_MODIFY
 		The initial CAS channel bits values transmitted on the TDM TX timeslot.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER						Header;
	tOCTVC1_HANDLE							hCasTerm;
	tOCTVC1_VSPMP_VOC_CAS_TERM_ALARM_MASK	ulTxAlarmState;
	tOCT_UINT32								ulTxSpareBits;
	tOCT_UINT32								aulTxChannelValue[cOCTVC1_VSPMP_VOC_CAS_TERM_MAX_NUM_CHAN];

} tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_MODIFY_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_MODIFY_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hCasTerm
 		Handle of the CAS termination.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hCasTerm;

} tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_MODIFY_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_PLAYOUT_CMD
 		This command returns the CAS Playout statistics for the specified CAS channel.

 Members:
	Header
 		OCTVC1 Message Header
	hCasTerm
 		Handle of the CAS termination.
	ulChannelNumber
		Range:		[1..cOCTVC1_VSPMP_VOC_CAS_TERM_MAX_NUM_CHAN]
 		The CAS channel number.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hCasTerm;
	tOCT_UINT32			ulChannelNumber;

} tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_PLAYOUT_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_PLAYOUT_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hCasTerm
 		Handle of the CAS termination.
	ulChannelNumber
 		The CAS channel number.
	ulCasPlayoutActiveFlag
 		Flag indicating whether or not a CAS playout is active on the CAS termination.
	ulNumRemainingCasPlayoutEntry
 		Number of remaining CAS Playout entries for the current sequence.
	ulNumRemainingCasPlayoutRepeat
 		Number of times left to repeat the CAS Playout sequence.
	ulTotalRemainingDurationMs
 		Total remaining duration for all remaining entries in all remaining sequences,
 		in milliseconds.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hCasTerm;
	tOCT_UINT32			ulChannelNumber;
	tOCT_BOOL32			ulCasPlayoutActiveFlag;
	tOCT_UINT32			ulNumRemainingCasPlayoutEntry;
	tOCT_UINT32			ulNumRemainingCasPlayoutRepeat;
	tOCT_UINT32			ulTotalRemainingDurationMs;

} tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_PLAYOUT_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_START_PLAYOUT_CMD
 		This command starts the CAS Playout on the specified CAS channel.

 Members:
	Header
 		OCTVC1 Message Header
	hCasTerm
 		Handle of the CAS termination.
	ulChannelNumber
		Range:		[1..cOCTVC1_VSPMP_VOC_CAS_TERM_MAX_NUM_CHAN]
		Default:	0
 		The CAS channel number.
	ulForceStartFlag
		Default:	cOCT_FALSE
 		When set to cOCT_TRUE, stops the currently active CAS playout and start with
 		new entries provided in aCasPlayoutEntry.
	ulNumCasPlayoutEntry
		Range:		[1..cOCTVC1_VSPMP_VOC_MAX_NUM_CAS_PLAYOUT_ENTRY]
 		The number of valid CAS playout entries in aCasPlayoutEntry.
	aCasPlayoutEntry
 		Array of CAS playout entries. Each entry contains information about the CAS
 		channel bits values transmitted on the TDM TX timeslot and their duration.
	ulNumCasPlayoutRepeat
		Range:		[0..cOCTVC1_VSPMP_VOC_MAX_NUM_CAS_PLAYOUT_REPEAT]
 		The nubmer of times to repeat the sequence of entries specified in
 		aCasPlayoutEntry.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_HANDLE						hCasTerm;
	tOCT_UINT32							ulChannelNumber;
	tOCT_BOOL32							ulForceStartFlag;
	tOCT_UINT32							ulNumCasPlayoutEntry;
	tOCTVC1_VSPMP_VOC_CAS_PLAYOUT_ENTRY	aCasPlayoutEntry[cOCTVC1_VSPMP_VOC_MAX_NUM_CAS_PLAYOUT_ENTRY];
	tOCT_UINT32							ulNumCasPlayoutRepeat;

} tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_START_PLAYOUT_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_START_PLAYOUT_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hCasTerm
 		Handle of the CAS termination.
	ulChannelNumber
 		The CAS channel number.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hCasTerm;
	tOCT_UINT32			ulChannelNumber;

} tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_START_PLAYOUT_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STOP_PLAYOUT_CMD
 		This command stops the CAS Playout on the specified CAS channel.

 Members:
	Header
 		OCTVC1 Message Header
	hCasTerm
 		Handle of the CAS termination.
	ulChannelNumber
		Range:		[1..cOCTVC1_VSPMP_VOC_CAS_TERM_MAX_NUM_CHAN]
		Default:	0
 		The CAS channel number.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hCasTerm;
	tOCT_UINT32			ulChannelNumber;

} tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STOP_PLAYOUT_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STOP_PLAYOUT_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hCasTerm
 		Handle of the CAS termination.
	ulChannelNumber
 		The CAS channel number.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hCasTerm;
	tOCT_UINT32			ulChannelNumber;

} tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STOP_PLAYOUT_RSP;


/***************  INCLUDE FILES WITH DEPENDENCIES ON THIS FILE  **************/
#include "octvc1_vspmp_voc_evt.h"

#endif /* __OCTVC1_VSPMP_VOC_API_H__ */


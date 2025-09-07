/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTVC1_TONE.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTVC1_TONE_H__
#define __OCTVC1_TONE_H__


/*****************************  INCLUDE FILES  *******************************/
#include "../octdev_types.h"
#include "octvc1_handle.h"


/************************  COMMON DEFINITIONS  *******************************/

/*-------------------------------------------------------------------------------------
	tOCTVC1_TONE_ID_ENUM : 	Tone Identifier:
 	31 ... 16 15 ... 0
 	+----------+-------------+
 	| Reserved | Tone ID |
 	+----------+-------------+
 	Tones can be regrouped under a single tone ID to minimize the number of
 	command required to activate detection for that whole group.
 	Bits[31:16] Reserved
 	Bits[15:0] specify the type type of a tone or group of tones.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_TONE_ID_ENUM								tOCTVC1_HANDLE_OBJECT

#define cOCTVC1_TONE_ID_ENUM_TYPE_INVALID					0xFFFFFFFF	
#define cOCTVC1_TONE_ID_ENUM_GROUP_INVALID					0xFFFFFFFF	
#define cOCTVC1_TONE_ID_ENUM_GROUP_DTMF						0x8000	
#define cOCTVC1_TONE_ID_ENUM_GROUP_G168						0x8001	
#define cOCTVC1_TONE_ID_ENUM_GROUP_SYSTEM_5_6_7				0x8002	
#define cOCTVC1_TONE_ID_ENUM_GROUP_MFR1						0x8003	
#define cOCTVC1_TONE_ID_ENUM_GROUP_MF_FR2					0x8004	
#define cOCTVC1_TONE_ID_ENUM_GROUP_MF_BR2					0x8005	
#define cOCTVC1_TONE_ID_ENUM_GROUP_USER						0x8006	
#define cOCTVC1_TONE_ID_ENUM_GROUP_ANS						0x8007	
#define cOCTVC1_TONE_ID_ENUM_GROUP_KOREA					0x8008	
#define cOCTVC1_TONE_ID_ENUM_GROUP_POS						0x8009	
#define cOCTVC1_TONE_ID_ENUM_GROUP_LAST						0x800A	
#define cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_0					0		
#define cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_1					1		
#define cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_2					2		
#define cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_3					3		
#define cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_4					4		
#define cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_5					5		
#define cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_6					6		
#define cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_7					7		
#define cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_8					8		
#define cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_9					9		
#define cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_STAR					10		
#define cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_POUND				11		
#define cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_A					12		
#define cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_B					13		
#define cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_C					14		
#define cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_D					15		
#define cOCTVC1_TONE_ID_ENUM_TYPE_ANS						32		
#define cOCTVC1_TONE_ID_ENUM_TYPE_ANS_BAR					33		
#define cOCTVC1_TONE_ID_ENUM_TYPE_ANSAM						34		
#define cOCTVC1_TONE_ID_ENUM_TYPE_ANSAM_BAR					35		
#define cOCTVC1_TONE_ID_ENUM_TYPE_G168_1100					36		
#define cOCTVC1_TONE_ID_ENUM_TYPE_G168_2100					50		
#define cOCTVC1_TONE_ID_ENUM_TYPE_SYSTEM7_2000				121		
#define cOCTVC1_TONE_ID_ENUM_TYPE_SYSTEM7_1780				122		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MFR1_SPARE_700_1700		123		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MFR1_KP					124		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MFR1_SPARE_1300_1700		125		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MFR1_ST					126		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MFR1_SPARE_900_1700		127		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MFR1_0					128		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MFR1_1					129		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MFR1_2					130		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MFR1_3					131		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MFR1_4					132		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MFR1_5					133		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MFR1_6					134		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MFR1_7					135		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MFR1_8					136		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MFR1_9					137		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY1				176		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY2				177		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY3				178		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY4				179		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY5				180		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY6				181		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY7				182		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY8				183		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY9				184		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY10				185		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY11				186		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY12				187		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY13				188		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY14				189		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_FR2KEY15				190		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY1				191		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY2				192		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY3				193		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY4				194		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY5				195		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY6				196		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY7				197		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY8				198		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY9				199		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY10				200		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY11				201		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY12				202		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY13				203		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY14				204		
#define cOCTVC1_TONE_ID_ENUM_TYPE_MF_BR2KEY15				205		
#define cOCTVC1_TONE_ID_ENUM_TYPE_SYSTEM5_2400_2600			208		
#define cOCTVC1_TONE_ID_ENUM_TYPE_SYSTEM5_2600				209		
#define cOCTVC1_TONE_ID_ENUM_TYPE_SYSTEM5_2400				210		
#define cOCTVC1_TONE_ID_ENUM_TYPE_V21_FLAGS					256		
#define cOCTVC1_TONE_ID_ENUM_TYPE_DISPLAY_SERVICE_DT_AS		257		
#define cOCTVC1_TONE_ID_ENUM_TYPE_KOREA_DIAL_TONE			270		
#define cOCTVC1_TONE_ID_ENUM_TYPE_KOREA_RINGING_TONE		271		
#define cOCTVC1_TONE_ID_ENUM_TYPE_KOREA_BUSY_CONG_TONE		272		
#define cOCTVC1_TONE_ID_ENUM_TYPE_POS_980					273		
#define cOCTVC1_TONE_ID_ENUM_TYPE_POS_2225					274		
#define cOCTVC1_TONE_ID_ENUM_TYPE_POS_2250					275		
#define cOCTVC1_TONE_ID_ENUM_TYPE_SILENCE					280		


#endif /* __OCTVC1_TONE_H__ */


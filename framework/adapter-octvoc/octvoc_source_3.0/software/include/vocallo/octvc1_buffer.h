/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTVC1_BUFFER.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTVC1_BUFFER_H__
#define __OCTVC1_BUFFER_H__


/*****************************  INCLUDE FILES  *******************************/
#include "../octdev_types.h"
#include "octvc1_base.h"


/************************  COMMON DEFINITIONS  *******************************/

/*-------------------------------------------------------------------------------------
	tOCTVC1_BUFFER_FORMAT_ENUM : 	Buffer format
 	Bits[31:16] Reserved
 	Bits[15:12] Specify the API type of a buffer.
 	Bits[11: 0] Specify the content type of a buffer.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_BUFFER_FORMAT_ENUM							tOCT_UINT32

#define cOCTVC1_BUFFER_FORMAT_ENUM_UNKNOWN					0x0000	
#define cOCTVC1_BUFFER_FORMAT_ENUM_MAIN						((tOCT_UINT32)(cOCTVC1_MAIN_UID<<12) )	
#define cOCTVC1_BUFFER_FORMAT_ENUM_VSPMP_VOC				((tOCT_UINT32)(cOCTVC1_VSPMP_VOC_UID<<12) )	
#define cOCTVC1_BUFFER_FORMAT_ENUM_VSPMP_VID				((tOCT_UINT32)(cOCTVC1_VSPMP_VID_UID<<12) )	

/*-------------------------------------------------------------------------------------
	tOCTVC1_BUFFER_FORMAT_MAIN_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_BUFFER_FORMAT_MAIN_ENUM						tOCTVC1_BUFFER_FORMAT_ENUM

#define cOCTVC1_BUFFER_FORMAT_MAIN_ENUM_PCAP_TRACE			((tOCTVC1_BUFFER_FORMAT_ENUM)(0x0001|cOCTVC1_BUFFER_FORMAT_ENUM_MAIN) )	
#define cOCTVC1_BUFFER_FORMAT_MAIN_ENUM_FILE_SYS			((tOCTVC1_BUFFER_FORMAT_ENUM)(0x0002|cOCTVC1_BUFFER_FORMAT_ENUM_MAIN) )	

/*-------------------------------------------------------------------------------------
	tOCTVC1_BUFFER_FORMAT_VSPMP_VOC_ENUM :
-------------------------------------------------------------------------------------*/
#define tOCTVC1_BUFFER_FORMAT_VSPMP_VOC_ENUM					tOCTVC1_BUFFER_FORMAT_ENUM

#define cOCTVC1_BUFFER_FORMAT_VSPMP_VOC_ENUM_RAW_G711_PCM_U_LAW		((tOCTVC1_BUFFER_FORMAT_ENUM)(0x0001|cOCTVC1_BUFFER_FORMAT_ENUM_VSPMP_VOC) )	
#define cOCTVC1_BUFFER_FORMAT_VSPMP_VOC_ENUM_RAW_G711_PCM_A_LAW		((tOCTVC1_BUFFER_FORMAT_ENUM)(0x0002|cOCTVC1_BUFFER_FORMAT_ENUM_VSPMP_VOC) )	
#define cOCTVC1_BUFFER_FORMAT_VSPMP_VOC_ENUM_RAW_LINEAR_8KSS		((tOCTVC1_BUFFER_FORMAT_ENUM)(0x0003|cOCTVC1_BUFFER_FORMAT_ENUM_VSPMP_VOC) )	
#define cOCTVC1_BUFFER_FORMAT_VSPMP_VOC_ENUM_RAW_LINEAR_16KSS		((tOCTVC1_BUFFER_FORMAT_ENUM)(0x0004|cOCTVC1_BUFFER_FORMAT_ENUM_VSPMP_VOC) )	
#define cOCTVC1_BUFFER_FORMAT_VSPMP_VOC_ENUM_RAW_G726_32KBPS		((tOCTVC1_BUFFER_FORMAT_ENUM)(0x0005|cOCTVC1_BUFFER_FORMAT_ENUM_VSPMP_VOC) )	
#define cOCTVC1_BUFFER_FORMAT_VSPMP_VOC_ENUM_FILE_VOX				((tOCTVC1_BUFFER_FORMAT_ENUM)(0x0006|cOCTVC1_BUFFER_FORMAT_ENUM_VSPMP_VOC) )	
#define cOCTVC1_BUFFER_FORMAT_VSPMP_VOC_ENUM_FILE_WAV				((tOCTVC1_BUFFER_FORMAT_ENUM)(0x0007|cOCTVC1_BUFFER_FORMAT_ENUM_VSPMP_VOC) )	


#endif /* __OCTVC1_BUFFER_H__ */


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           _MediaStreamH264CommonDefine.h

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:    Class

This section defines the intent of the file.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 14959 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTMEDIA_FSE_LIB_MSO_FILE_H264_COMMON_DEFINE_H__
#define __OCTMEDIA_FSE_LIB_MSO_FILE_H264_COMMON_DEFINE_H__

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
    Name:           tOCTVOCNET_PKT_VIDEO_RFC3984_NAL_UNIT
                    
    Description:    structure that reunite all the Nal Unit fields
  
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
typedef struct
{
    tOCT_UINT8		ubyNalUnitType			: 5;	// Typr	
    tOCT_UINT8		ubyNalUnitRefIdc		: 2;	// NRI        
	tOCT_UINT8		ubyNalUnitForbiden0Bit	: 1;	// F
	
} tRFC3984_NAL_UNIT;

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
    Name:           tRFC3984_FRAG_UNIT
                    
    Description:    structure that reunite all the frag Unit fields
  
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
typedef struct
{
    tOCT_UINT8		ubyFragUnitType			: 5;	// Type Frag Unit
    tOCT_UINT8		ubyFragUnitReserved		: 1;	// R
    tOCT_UINT8		ubyFragUnitEnd			: 1;	// E
	tOCT_UINT8		ubyFragUnitStart		: 1;	// S

} tRFC3984_FRAG_UNIT;

/********************************* DEFINE ***********************************/
#define cMAX_PACKET_SIZE								1500
#define cPACKET_HEADER_SIZE								sizeof(tOCTVOCNET_PKT_DATA_D_HEADER)
#define cH264_FUA_HEADER_SIZE							1
#define cH264_NAL_HEADER_SIZE							1
#define cMAX_PACKET_PAYLOAD_SIZE						cMAX_PACKET_SIZE - cPACKET_HEADER_SIZE - cH264_FUA_HEADER_SIZE - 5
#define cH264_START_CODE_SIZE_IN_BYTES					3
#define cH264_NAL_UNIT_SIZE_IN_BYTES					1
#define cH264_FRAG_UNIT_SIZE_IN_BYTES					1

#define cH264_NB_ZERO_IN_START_CODE						2
#define cH264_START_CODE_VALUE							1


/* Table 7-1 - NAL Unit Type Codes */
#define	 cNALU_TYPE_SLICE   			1
#define	 cNALU_TYPE_DPA     			2
#define	 cNALU_TYPE_DPB     			3
#define	 cNALU_TYPE_DPC     			4
#define	 cNALU_TYPE_IDR     			5
#define	 cNALU_TYPE_SEI     			6
#define	 cNALU_TYPE_SPS     			7
#define	 cNALU_TYPE_PPS     			8
#define	 cNALU_TYPE_PD      			9
#define	 cNALU_TYPE_EOSEQ   			10
#define	 cNALU_TYPE_EOSTREAM			11
#define	 cNALU_TYPE_FILL    			12

#define	 cRFC3984_TYPE_MTAP16			26
#define	 cRFC3984_TYPE_MTAP24			27
#define	 cRFC3984_TYPE_FU_A				28
#define	 cRFC3984_TYPE_FU_B				29

#define  cNAL_TYPE_MASK					0x1F
#define  cNAL_START_BIT_MASK			0x80
#define  cNAL_START_BIT					0x80
/* 
	0 in Exp-golomb is 1 and is 1 bit long. a exp-golomb sequence goes like this
	0	=	1
	1	=	010
	2	=	011
	3	=	00100
	4	=	00101 ...
*/
#define  cFIRST_MB_IN_SLICE_IS_0_MASK	0x80

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       FindNextStartCodeAndNalUnit
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 FindNextStartCodeAndNalUnit( 
					tOCT_UINT32			 * fi_pulPreviousNbZeros, 													
					tOCT_UINT8			 * fi_pabyBufferStart, 
					tOCT_UINT8			 * fi_pabyBufferEnd, 
					tOCT_UINT8			** fo_ppabyStartCodeAddr, 
					tRFC3984_NAL_UNIT   ** fo_pptNalUnit, 
					tOCT_UINT8			** fo_ppbyFirstMbInSlice);
#endif /* __OCTMEDIA_FSE_LIB_MSO_FILE_H264_COMMON_DEFINE_H__ */

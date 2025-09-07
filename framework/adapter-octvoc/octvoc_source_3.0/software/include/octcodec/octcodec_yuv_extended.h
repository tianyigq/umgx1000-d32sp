/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTCODEC_YUV_EXTENDED.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTCODEC_YUV_EXTENDED_H__
#define __OCTCODEC_YUV_EXTENDED_H__


/*****************************  INCLUDE FILES  *******************************/
#include "../octdev_types.h"


/************************  COMMON DEFINITIONS  *******************************/

/*-------------------------------------------------------------------------------------
 	OctPkt-Packet Format Values
-------------------------------------------------------------------------------------*/

/*-------------------------------------------------------------------------------------
	tOCTCODEC_YUV_EXTENDED_CONTROL :
-------------------------------------------------------------------------------------*/
#define tOCTCODEC_YUV_EXTENDED_CONTROL						tOCT_UINT32

#define cOCTCODEC_YUV_EXTENDED_CONTROL_VERSION_LENGTH		4		
#define cOCTCODEC_YUV_EXTENDED_CONTROL_VERSION_OFFSET		28		
#define cOCTCODEC_YUV_EXTENDED_CONTROL_VERSION_MASK			((tOCT_UINT32)(((1<<cOCTCODEC_YUV_EXTENDED_CONTROL_VERSION_LENGTH)-1)<<cOCTCODEC_YUV_EXTENDED_CONTROL_VERSION_OFFSET) )	

#define cOCTCODEC_YUV_EXTENDED_CONTROL_NUM_MB_LENGTH		4		
#define cOCTCODEC_YUV_EXTENDED_CONTROL_NUM_MB_OFFSET		24		
#define cOCTCODEC_YUV_EXTENDED_CONTROL_NUM_MB_MASK			((tOCT_UINT32)(((1<<cOCTCODEC_YUV_EXTENDED_CONTROL_NUM_MB_LENGTH)-1)<<cOCTCODEC_YUV_EXTENDED_CONTROL_NUM_MB_OFFSET) )	

#define cOCTCODEC_YUV_EXTENDED_CONTROL_FIRST_MB_IDX_LENGTH	16		
#define cOCTCODEC_YUV_EXTENDED_CONTROL_FIRST_MB_IDX_OFFSET	0		
#define cOCTCODEC_YUV_EXTENDED_CONTROL_FIRST_MB_IDX_MASK	((tOCT_UINT32)(((1<<cOCTCODEC_YUV_EXTENDED_CONTROL_FIRST_MB_IDX_LENGTH)-1)<<cOCTCODEC_YUV_EXTENDED_CONTROL_FIRST_MB_IDX_OFFSET) )	

						 				
#define mOCTCODEC_YUV_EXTENDED_CONTROL_VERSION_RD(fi_pHdr)               ((((fi_pHdr)->ulControl) & cOCTCODEC_YUV_EXTENDED_CONTROL_VERSION_MASK      ) >> cOCTCODEC_YUV_EXTENDED_CONTROL_VERSION_OFFSET)
#define mOCTCODEC_YUV_EXTENDED_CONTROL_NUM_MB_RD(fi_pHdr)                ((((fi_pHdr)->ulControl) & cOCTCODEC_YUV_EXTENDED_CONTROL_NUM_MB_MASK       ) >> cOCTCODEC_YUV_EXTENDED_CONTROL_NUM_MB_OFFSET)
#define mOCTCODEC_YUV_EXTENDED_CONTROL_FIRST_MB_IDX_RD(fi_pHdr)          ((((fi_pHdr)->ulControl) & cOCTCODEC_YUV_EXTENDED_CONTROL_FIRST_MB_IDX_MASK ) >> cOCTCODEC_YUV_EXTENDED_CONTROL_FIRST_MB_IDX_OFFSET)

#define mOCTCODEC_YUV_EXTENDED_CONTROL_VERSION_WR(fi_pHdr,fi_Val)      ((fi_pHdr)->ulControl) = (((fi_pHdr)->ulControl) &  ~cOCTCODEC_YUV_EXTENDED_CONTROL_VERSION_MASK      ) | (((fi_Val) & ((1<<cOCTCODEC_YUV_EXTENDED_CONTROL_VERSION_LENGTH     ) - 1)) << cOCTCODEC_YUV_EXTENDED_CONTROL_VERSION_OFFSET)                                                            
#define mOCTCODEC_YUV_EXTENDED_CONTROL_NUM_MB_WR(fi_pHdr,fi_Val)       ((fi_pHdr)->ulControl) = (((fi_pHdr)->ulControl) &  ~cOCTCODEC_YUV_EXTENDED_CONTROL_NUM_MB_MASK       ) | (((fi_Val) & ((1<<cOCTCODEC_YUV_EXTENDED_CONTROL_NUM_MB_LENGTH      ) - 1)) << cOCTCODEC_YUV_EXTENDED_CONTROL_NUM_MB_OFFSET)
#define mOCTCODEC_YUV_EXTENDED_CONTROL_FIRST_MB_IDX_WR(fi_pHdr,fi_Val) ((fi_pHdr)->ulControl) = (((fi_pHdr)->ulControl) &  ~cOCTCODEC_YUV_EXTENDED_CONTROL_FIRST_MB_IDX_MASK ) | (((fi_Val) & ((1<<cOCTCODEC_YUV_EXTENDED_CONTROL_FIRST_MB_IDX_LENGTH) - 1)) << cOCTCODEC_YUV_EXTENDED_CONTROL_FIRST_MB_IDX_OFFSET)
							                                                                                                                                                                          
				  
/*-------------------------------------------------------------------------------------
	tOCTCODEC_YUV_EXTENDED_WIDTH :
-------------------------------------------------------------------------------------*/
#define tOCTCODEC_YUV_EXTENDED_WIDTH						tOCT_UINT32

#define cOCTCODEC_YUV_EXTENDED_WIDTH_MB_WIDTH_LENGTH		8		
#define cOCTCODEC_YUV_EXTENDED_WIDTH_MB_WIDTH_OFFSET		24		
#define cOCTCODEC_YUV_EXTENDED_WIDTH_MB_WIDTH_MASK			((tOCT_UINT32)(((1<<cOCTCODEC_YUV_EXTENDED_WIDTH_MB_WIDTH_LENGTH)-1)<<cOCTCODEC_YUV_EXTENDED_WIDTH_MB_WIDTH_OFFSET) )	

#define cOCTCODEC_YUV_EXTENDED_WIDTH_RIGHT_CROPPING_LENGTH	12		
#define cOCTCODEC_YUV_EXTENDED_WIDTH_RIGHT_CROPPING_OFFSET	12		
#define cOCTCODEC_YUV_EXTENDED_WIDTH_RIGHT_CROPPING_MASK	((tOCT_UINT32)(((1<<cOCTCODEC_YUV_EXTENDED_WIDTH_RIGHT_CROPPING_LENGTH)-1)<<cOCTCODEC_YUV_EXTENDED_WIDTH_RIGHT_CROPPING_OFFSET) )	

#define cOCTCODEC_YUV_EXTENDED_WIDTH_LEFT_CROPPING_LENGTH	12		
#define cOCTCODEC_YUV_EXTENDED_WIDTH_LEFT_CROPPING_OFFSET	0		
#define cOCTCODEC_YUV_EXTENDED_WIDTH_LEFT_CROPPING_MASK		((tOCT_UINT32)(((1<<cOCTCODEC_YUV_EXTENDED_WIDTH_LEFT_CROPPING_LENGTH)-1)<<cOCTCODEC_YUV_EXTENDED_WIDTH_LEFT_CROPPING_OFFSET) )	

						 				
#define mOCTCODEC_YUV_EXTENDED_WIDTH_MB_WIDTH_RD(fi_pHdr)                ((((fi_pHdr)->ulWidthCropping) & cOCTCODEC_YUV_EXTENDED_WIDTH_MB_WIDTH_MASK       ) >> cOCTCODEC_YUV_EXTENDED_WIDTH_MB_WIDTH_OFFSET)
#define mOCTCODEC_YUV_EXTENDED_WIDTH_LEFT_CROPPING_RD(fi_pHdr)           ((((fi_pHdr)->ulWidthCropping) & cOCTCODEC_YUV_EXTENDED_WIDTH_LEFT_CROPPING_MASK  ) >> cOCTCODEC_YUV_EXTENDED_WIDTH_LEFT_CROPPING_OFFSET)
#define mOCTCODEC_YUV_EXTENDED_WIDTH_RIGHT_CROPPING_RD(fi_pHdr)          ((((fi_pHdr)->ulWidthCropping) & cOCTCODEC_YUV_EXTENDED_WIDTH_RIGHT_CROPPING_MASK ) >> cOCTCODEC_YUV_EXTENDED_WIDTH_RIGHT_CROPPING_OFFSET)

#define mOCTCODEC_YUV_EXTENDED_WIDTH_MB_WIDTH_WR(fi_pHdr,fi_Val)       ((fi_pHdr)->ulWidthCropping) = (((fi_pHdr)->ulWidthCropping) &  ~cOCTCODEC_YUV_EXTENDED_WIDTH_MB_WIDTH_MASK       ) | (((fi_Val) & ((1<<cOCTCODEC_YUV_EXTENDED_WIDTH_MB_WIDTH_LENGTH       )- 1)) << cOCTCODEC_YUV_EXTENDED_WIDTH_MB_WIDTH_OFFSET)                                                                        
#define mOCTCODEC_YUV_EXTENDED_WIDTH_RIGHT_CROPPING_WR(fi_pHdr,fi_Val) ((fi_pHdr)->ulWidthCropping) = (((fi_pHdr)->ulWidthCropping) &  ~cOCTCODEC_YUV_EXTENDED_WIDTH_RIGHT_CROPPING_MASK ) | (((fi_Val) & ((1<<cOCTCODEC_YUV_EXTENDED_WIDTH_RIGHT_CROPPING_LENGTH )- 1)) << cOCTCODEC_YUV_EXTENDED_WIDTH_RIGHT_CROPPING_OFFSET)
#define mOCTCODEC_YUV_EXTENDED_WIDTH_LEFT_CROPPING_WR(fi_pHdr,fi_Val)  ((fi_pHdr)->ulWidthCropping) = (((fi_pHdr)->ulWidthCropping) &  ~cOCTCODEC_YUV_EXTENDED_WIDTH_LEFT_CROPPING_MASK  ) | (((fi_Val) & ((1<<cOCTCODEC_YUV_EXTENDED_WIDTH_LEFT_CROPPING_LENGTH  )- 1)) << cOCTCODEC_YUV_EXTENDED_WIDTH_LEFT_CROPPING_OFFSET)
							
				  
/*-------------------------------------------------------------------------------------
	tOCTCODEC_YUV_EXTENDED_HEIGHT :
-------------------------------------------------------------------------------------*/
#define tOCTCODEC_YUV_EXTENDED_HEIGHT							tOCT_UINT32

#define cOCTCODEC_YUV_EXTENDED_HEIGHT_MB_HEIGHT_LENGTH			8		
#define cOCTCODEC_YUV_EXTENDED_HEIGHT_MB_HEIGHT_OFFSET			24		
#define cOCTCODEC_YUV_EXTENDED_HEIGHT_MB_HEIGHT_MASK			((tOCT_UINT32)(((1<<cOCTCODEC_YUV_EXTENDED_HEIGHT_MB_HEIGHT_LENGTH)-1)<<cOCTCODEC_YUV_EXTENDED_HEIGHT_MB_HEIGHT_OFFSET) )	

#define cOCTCODEC_YUV_EXTENDED_HEIGHT_BOTTOM_CROPPING_LENGTH	12		
#define cOCTCODEC_YUV_EXTENDED_HEIGHT_BOTTOM_CROPPING_OFFSET	12		
#define cOCTCODEC_YUV_EXTENDED_HEIGHT_BOTTOM_CROPPING_MASK		((tOCT_UINT32)(((1<<cOCTCODEC_YUV_EXTENDED_HEIGHT_BOTTOM_CROPPING_LENGTH)-1)<<cOCTCODEC_YUV_EXTENDED_HEIGHT_BOTTOM_CROPPING_OFFSET) )	

#define cOCTCODEC_YUV_EXTENDED_HEIGHT_TOP_CROPPING_LENGTH		12		
#define cOCTCODEC_YUV_EXTENDED_HEIGHT_TOP_CROPPING_OFFSET		0		
#define cOCTCODEC_YUV_EXTENDED_HEIGHT_TOP_CROPPING_MASK			((tOCT_UINT32)(((1<<cOCTCODEC_YUV_EXTENDED_HEIGHT_TOP_CROPPING_LENGTH)-1)<<cOCTCODEC_YUV_EXTENDED_HEIGHT_TOP_CROPPING_OFFSET) )	

		               				
#define mOCTCODEC_YUV_EXTENDED_HEIGHT_MB_HEIGHT_RD(fi_pHdr)                ((((fi_pHdr)->ulHeightCropping) & cOCTCODEC_YUV_EXTENDED_HEIGHT_MB_HEIGHT_MASK       ) >> cOCTCODEC_YUV_EXTENDED_HEIGHT_MB_HEIGHT_OFFSET)
#define mOCTCODEC_YUV_EXTENDED_HEIGHT_TOP_CROPPING_RD(fi_pHdr)             ((((fi_pHdr)->ulHeightCropping) & cOCTCODEC_YUV_EXTENDED_HEIGHT_TOP_CROPPING_MASK    ) >> cOCTCODEC_YUV_EXTENDED_HEIGHT_TOP_CROPPING_OFFSET)
#define mOCTCODEC_YUV_EXTENDED_HEIGHT_BOTTOM_CROPPING_RD(fi_pHdr)          ((((fi_pHdr)->ulHeightCropping) & cOCTCODEC_YUV_EXTENDED_HEIGHT_BOTTOM_CROPPING_MASK ) >> cOCTCODEC_YUV_EXTENDED_HEIGHT_BOTTOM_CROPPING_OFFSET)

#define mOCTCODEC_YUV_EXTENDED_HEIGHT_MB_HEIGHT_WR(fi_pHdr,fi_Val)       ((fi_pHdr)->ulHeightCropping) = (((fi_pHdr)->ulHeightCropping) &  ~cOCTCODEC_YUV_EXTENDED_HEIGHT_MB_HEIGHT_MASK       ) | (((fi_Val) & ((1<<cOCTCODEC_YUV_EXTENDED_HEIGHT_MB_HEIGHT_LENGTH       ) - 1)) << cOCTCODEC_YUV_EXTENDED_HEIGHT_MB_HEIGHT_OFFSET)                                                                      
#define mOCTCODEC_YUV_EXTENDED_HEIGHT_BOTTOM_CROPPING_WR(fi_pHdr,fi_Val) ((fi_pHdr)->ulHeightCropping) = (((fi_pHdr)->ulHeightCropping) &  ~cOCTCODEC_YUV_EXTENDED_HEIGHT_BOTTOM_CROPPING_MASK ) | (((fi_Val) & ((1<<cOCTCODEC_YUV_EXTENDED_HEIGHT_BOTTOM_CROPPING_LENGTH ) - 1)) << cOCTCODEC_YUV_EXTENDED_HEIGHT_BOTTOM_CROPPING_OFFSET)
#define mOCTCODEC_YUV_EXTENDED_HEIGHT_TOP_CROPPING_WR(fi_pHdr,fi_Val)    ((fi_pHdr)->ulHeightCropping) = (((fi_pHdr)->ulHeightCropping) &  ~cOCTCODEC_YUV_EXTENDED_HEIGHT_TOP_CROPPING_MASK    ) | (((fi_Val) & ((1<<cOCTCODEC_YUV_EXTENDED_HEIGHT_TOP_CROPPING_LENGTH    ) - 1)) << cOCTCODEC_YUV_EXTENDED_HEIGHT_TOP_CROPPING_OFFSET)
			            
                

/*-------------------------------------------------------------------------------------
	tOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER
 		u4Version
 		Header version.
 		u4NumMb
 		Number of macroblocks in the packet payload.
 		u8Reserved_0
 		u16FirstMbIdxInPkt
 		First macroblock index in the packet payload.
 		u8FrmWidthInMb
 		Frame width (in macroblocks).
 		u12FrmCropRightOffsetInPels
 		Frame cropping: Right rectangle offset (in pixels)
 		u12FrmCropLeftOffsetInPels
 		Frame cropping: Left rectangle offset (in pixels)
 		u8FrmHeightInMb
 		Frame height (in macroblocks).
 		u12FrmCropBottomOffsetInPels
 		Frame cropping: Bottom rectangle offset (in pixels)
 		u12FrmCropTopOffsetInPels
 		Frame cropping: Top rectangle offset (in pixels)
 		u32Reserved_1

 Members:
	ulControl
	ulWidthCropping
	ulHeightCropping
	ulReserved
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTCODEC_YUV_EXTENDED_CONTROL	ulControl;
	tOCTCODEC_YUV_EXTENDED_WIDTH	ulWidthCropping;
	tOCTCODEC_YUV_EXTENDED_HEIGHT	ulHeightCropping;
	tOCT_UINT32						ulReserved;

} tOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER;


#endif /* __OCTCODEC_YUV_EXTENDED_H__ */


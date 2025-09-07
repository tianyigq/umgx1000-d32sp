/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTCODEC_FAST_YUV.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTCODEC_FAST_YUV_H__
#define __OCTCODEC_FAST_YUV_H__


/*****************************  INCLUDE FILES  *******************************/
#include "../octdev_types.h"


/************************  COMMON DEFINITIONS  *******************************/

/*-------------------------------------------------------------------------------------
 	Enumerations
-------------------------------------------------------------------------------------*/

/*-------------------------------------------------------------------------------------
 	Encoding mode.
-------------------------------------------------------------------------------------*/
#define tOCTCODEC_FAST_YUV_MODE_ENUM						tOCT_UINT32

#define cOCTCODEC_FAST_YUV_MODE_ENUM_LOSSLESS				0		

/*-------------------------------------------------------------------------------------
 	Packet ID, indicates if the group is coded with multiple packets.
-------------------------------------------------------------------------------------*/
#define tOCTCODEC_FAST_YUV_PKT_ID_ENUM						tOCT_UINT32

#define cOCTCODEC_FAST_YUV_PKT_ID_ENUM_ONE_PKT				0		
#define cOCTCODEC_FAST_YUV_PKT_ID_ENUM_FIRST_PKT			1		
#define cOCTCODEC_FAST_YUV_PKT_ID_ENUM_SECOND_PKT			2		

/*-------------------------------------------------------------------------------------
 	OctPkt-Packet Format Values
-------------------------------------------------------------------------------------*/

/*-------------------------------------------------------------------------------------
	tOCTCODEC_FAST_YUV_CONTROL :
-------------------------------------------------------------------------------------*/
#define tOCTCODEC_FAST_YUV_CONTROL							tOCT_UINT32

#define cOCTCODEC_FAST_YUV_CONTROL_VERSION_LENGTH			4		
#define cOCTCODEC_FAST_YUV_CONTROL_VERSION_OFFSET			28		
#define cOCTCODEC_FAST_YUV_CONTROL_VERSION_MASK				((tOCT_UINT32)(((1<<cOCTCODEC_FAST_YUV_CONTROL_VERSION_LENGTH)-1)<<cOCTCODEC_FAST_YUV_CONTROL_VERSION_OFFSET) )	

#define cOCTCODEC_FAST_YUV_CONTROL_MODE_LENGTH				3		
#define cOCTCODEC_FAST_YUV_CONTROL_MODE_OFFSET				25		
#define cOCTCODEC_FAST_YUV_CONTROL_MODE_MASK				((tOCT_UINT32)(((1<<cOCTCODEC_FAST_YUV_CONTROL_MODE_LENGTH)-1)<<cOCTCODEC_FAST_YUV_CONTROL_MODE_OFFSET) )	
#define cOCTCODEC_FAST_YUV_CONTROL_PKT_ID_LENGTH			2		
#define cOCTCODEC_FAST_YUV_CONTROL_PKT_ID_OFFSET			23		
#define cOCTCODEC_FAST_YUV_CONTROL_PKT_ID_MASK				((tOCT_UINT32)(((1<<cOCTCODEC_FAST_YUV_CONTROL_PKT_ID_LENGTH)-1)<<cOCTCODEC_FAST_YUV_CONTROL_PKT_ID_OFFSET) )	
#define cOCTCODEC_FAST_YUV_CONTROL_GROUP_IDX_LENGTH			14		
#define cOCTCODEC_FAST_YUV_CONTROL_GROUP_IDX_OFFSET			9		
#define cOCTCODEC_FAST_YUV_CONTROL_GROUP_IDX_MASK			((tOCT_UINT32)(((1<<cOCTCODEC_FAST_YUV_CONTROL_GROUP_IDX_LENGTH)-1)<<cOCTCODEC_FAST_YUV_CONTROL_GROUP_IDX_OFFSET) )	

                                         
#define mOCTCODEC_FAST_YUV_CONTROL_VERSION_RD(fi_pHdr)               (((fi_pHdr->ulControl) & cOCTCODEC_FAST_YUV_CONTROL_VERSION_MASK   ) >> cOCTCODEC_FAST_YUV_CONTROL_VERSION_OFFSET)
#define mOCTCODEC_FAST_YUV_CONTROL_MODE_RD(fi_pHdr)                  (((fi_pHdr->ulControl) & cOCTCODEC_FAST_YUV_CONTROL_MODE_MASK      ) >> cOCTCODEC_FAST_YUV_CONTROL_MODE_OFFSET)
#define mOCTCODEC_FAST_YUV_CONTROL_PKT_ID_RD(fi_pHdr)                (((fi_pHdr->ulControl) & cOCTCODEC_FAST_YUV_CONTROL_PKT_ID_MASK    ) >> cOCTCODEC_FAST_YUV_CONTROL_PKT_ID_OFFSET)
#define mOCTCODEC_FAST_YUV_CONTROL_GROUP_IDX_RD(fi_pHdr)             (((fi_pHdr->ulControl) & cOCTCODEC_FAST_YUV_CONTROL_GROUP_IDX_MASK ) >> cOCTCODEC_FAST_YUV_CONTROL_GROUP_IDX_OFFSET)

#define mOCTCODEC_FAST_YUV_CONTROL_VERSION_WR(fi_pHdr,fi_Val)        (fi_pHdr->ulControl) = ((fi_pHdr->ulControl) &  ~cOCTCODEC_FAST_YUV_CONTROL_VERSION_MASK   ) | (((fi_Val) & ((1<<cOCTCODEC_FAST_YUV_CONTROL_VERSION_LENGTH   ) - 1)) << cOCTCODEC_FAST_YUV_CONTROL_VERSION_OFFSET)                                                            
#define mOCTCODEC_FAST_YUV_CONTROL_MODE_WR(fi_pHdr,fi_Val)           (fi_pHdr->ulControl) = ((fi_pHdr->ulControl) &  ~cOCTCODEC_FAST_YUV_CONTROL_MODE_MASK      ) | (((fi_Val) & ((1<<cOCTCODEC_FAST_YUV_CONTROL_MODE_LENGTH      ) - 1)) << cOCTCODEC_FAST_YUV_CONTROL_MODE_OFFSET)
#define mOCTCODEC_FAST_YUV_CONTROL_PKT_ID_WR(fi_pHdr,fi_Val)         (fi_pHdr->ulControl) = ((fi_pHdr->ulControl) &  ~cOCTCODEC_FAST_YUV_CONTROL_PKT_ID_MASK    ) | (((fi_Val) & ((1<<cOCTCODEC_FAST_YUV_CONTROL_PKT_ID_LENGTH    ) - 1)) << cOCTCODEC_FAST_YUV_CONTROL_PKT_ID_OFFSET)
#define mOCTCODEC_FAST_YUV_CONTROL_GROUP_IDX_WR(fi_pHdr,fi_Val)      (fi_pHdr->ulControl) = ((fi_pHdr->ulControl) &  ~cOCTCODEC_FAST_YUV_CONTROL_GROUP_IDX_MASK ) | (((fi_Val) & ((1<<cOCTCODEC_FAST_YUV_CONTROL_GROUP_IDX_LENGTH ) - 1)) << cOCTCODEC_FAST_YUV_CONTROL_GROUP_IDX_OFFSET)
                                                                                                                                                                                                      
                  
/*-------------------------------------------------------------------------------------
	tOCTCODEC_FAST_YUV_WIDTH :
-------------------------------------------------------------------------------------*/
#define tOCTCODEC_FAST_YUV_WIDTH							tOCT_UINT32

#define cOCTCODEC_FAST_YUV_WIDTH_MB_WIDTH_LENGTH			8		
#define cOCTCODEC_FAST_YUV_WIDTH_MB_WIDTH_OFFSET			24		
#define cOCTCODEC_FAST_YUV_WIDTH_MB_WIDTH_MASK				((tOCT_UINT32)(((1<<cOCTCODEC_FAST_YUV_WIDTH_MB_WIDTH_LENGTH)-1)<<cOCTCODEC_FAST_YUV_WIDTH_MB_WIDTH_OFFSET) )	

#define cOCTCODEC_FAST_YUV_WIDTH_RIGHT_CROPPING_LENGTH		12		
#define cOCTCODEC_FAST_YUV_WIDTH_RIGHT_CROPPING_OFFSET		12		
#define cOCTCODEC_FAST_YUV_WIDTH_RIGHT_CROPPING_MASK		((tOCT_UINT32)(((1<<cOCTCODEC_FAST_YUV_WIDTH_RIGHT_CROPPING_LENGTH)-1)<<cOCTCODEC_FAST_YUV_WIDTH_RIGHT_CROPPING_OFFSET) )	

#define cOCTCODEC_FAST_YUV_WIDTH_LEFT_CROPPING_LENGTH		12		
#define cOCTCODEC_FAST_YUV_WIDTH_LEFT_CROPPING_OFFSET		0		
#define cOCTCODEC_FAST_YUV_WIDTH_LEFT_CROPPING_MASK			((tOCT_UINT32)(((1<<cOCTCODEC_FAST_YUV_WIDTH_LEFT_CROPPING_LENGTH)-1)<<cOCTCODEC_FAST_YUV_WIDTH_LEFT_CROPPING_OFFSET) )	

                                         
#define mOCTCODEC_FAST_YUV_WIDTH_MB_WIDTH_RD(fi_pHdr)                (((fi_pHdr->ulWidthCropping) & cOCTCODEC_FAST_YUV_WIDTH_MB_WIDTH_MASK       ) >> cOCTCODEC_FAST_YUV_WIDTH_MB_WIDTH_OFFSET)
#define mOCTCODEC_FAST_YUV_WIDTH_LEFT_CROPPING_RD(fi_pHdr)           (((fi_pHdr->ulWidthCropping) & cOCTCODEC_FAST_YUV_WIDTH_LEFT_CROPPING_MASK  ) >> cOCTCODEC_FAST_YUV_WIDTH_LEFT_CROPPING_OFFSET)
#define mOCTCODEC_FAST_YUV_WIDTH_RIGHT_CROPPING_RD(fi_pHdr)          (((fi_pHdr->ulWidthCropping) & cOCTCODEC_FAST_YUV_WIDTH_RIGHT_CROPPING_MASK ) >> cOCTCODEC_FAST_YUV_WIDTH_RIGHT_CROPPING_OFFSET)

#define mOCTCODEC_FAST_YUV_WIDTH_MB_WIDTH_WR(fi_pHdr,fi_Val)       (fi_pHdr->ulWidthCropping) = ((fi_pHdr->ulWidthCropping) &  ~cOCTCODEC_FAST_YUV_WIDTH_MB_WIDTH_MASK       ) | (((fi_Val) & ((1<<cOCTCODEC_FAST_YUV_WIDTH_MB_WIDTH_LENGTH       )- 1)) << cOCTCODEC_FAST_YUV_WIDTH_MB_WIDTH_OFFSET)                                                                        
#define mOCTCODEC_FAST_YUV_WIDTH_RIGHT_CROPPING_WR(fi_pHdr,fi_Val) (fi_pHdr->ulWidthCropping) = ((fi_pHdr->ulWidthCropping) &  ~cOCTCODEC_FAST_YUV_WIDTH_RIGHT_CROPPING_MASK ) | (((fi_Val) & ((1<<cOCTCODEC_FAST_YUV_WIDTH_RIGHT_CROPPING_LENGTH )- 1)) << cOCTCODEC_FAST_YUV_WIDTH_RIGHT_CROPPING_OFFSET)
#define mOCTCODEC_FAST_YUV_WIDTH_LEFT_CROPPING_WR(fi_pHdr,fi_Val)  (fi_pHdr->ulWidthCropping) = ((fi_pHdr->ulWidthCropping) &  ~cOCTCODEC_FAST_YUV_WIDTH_LEFT_CROPPING_MASK  ) | (((fi_Val) & ((1<<cOCTCODEC_FAST_YUV_WIDTH_LEFT_CROPPING_LENGTH  )- 1)) << cOCTCODEC_FAST_YUV_WIDTH_LEFT_CROPPING_OFFSET)
                            
                  
/*-------------------------------------------------------------------------------------
	tOCTCODEC_FAST_YUV_HEIGHT :
-------------------------------------------------------------------------------------*/
#define tOCTCODEC_FAST_YUV_HEIGHT							tOCT_UINT32

#define cOCTCODEC_FAST_YUV_HEIGHT_MB_HEIGHT_LENGTH			8		
#define cOCTCODEC_FAST_YUV_HEIGHT_MB_HEIGHT_OFFSET			24		
#define cOCTCODEC_FAST_YUV_HEIGHT_MB_HEIGHT_MASK			((tOCT_UINT32)(((1<<cOCTCODEC_FAST_YUV_HEIGHT_MB_HEIGHT_LENGTH)-1)<<cOCTCODEC_FAST_YUV_HEIGHT_MB_HEIGHT_OFFSET) )	

#define cOCTCODEC_FAST_YUV_HEIGHT_BOTTOM_CROPPING_LENGTH	12		
#define cOCTCODEC_FAST_YUV_HEIGHT_BOTTOM_CROPPING_OFFSET	12		
#define cOCTCODEC_FAST_YUV_HEIGHT_BOTTOM_CROPPING_MASK		((tOCT_UINT32)(((1<<cOCTCODEC_FAST_YUV_HEIGHT_BOTTOM_CROPPING_LENGTH)-1)<<cOCTCODEC_FAST_YUV_HEIGHT_BOTTOM_CROPPING_OFFSET) )	

#define cOCTCODEC_FAST_YUV_HEIGHT_TOP_CROPPING_LENGTH		12		
#define cOCTCODEC_FAST_YUV_HEIGHT_TOP_CROPPING_OFFSET		0		
#define cOCTCODEC_FAST_YUV_HEIGHT_TOP_CROPPING_MASK			((tOCT_UINT32)(((1<<cOCTCODEC_FAST_YUV_HEIGHT_TOP_CROPPING_LENGTH)-1)<<cOCTCODEC_FAST_YUV_HEIGHT_TOP_CROPPING_OFFSET) )	

                                       
#define mOCTCODEC_FAST_YUV_HEIGHT_MB_HEIGHT_RD(fi_pHdr)                (((fi_pHdr->ulHeightCropping) & cOCTCODEC_FAST_YUV_HEIGHT_MB_HEIGHT_MASK       ) >> cOCTCODEC_FAST_YUV_HEIGHT_MB_HEIGHT_OFFSET)
#define mOCTCODEC_FAST_YUV_HEIGHT_TOP_CROPPING_RD(fi_pHdr)             (((fi_pHdr->ulHeightCropping) & cOCTCODEC_FAST_YUV_HEIGHT_TOP_CROPPING_MASK    ) >> cOCTCODEC_FAST_YUV_HEIGHT_TOP_CROPPING_OFFSET)
#define mOCTCODEC_FAST_YUV_HEIGHT_BOTTOM_CROPPING_RD(fi_pHdr)          (((fi_pHdr->ulHeightCropping) & cOCTCODEC_FAST_YUV_HEIGHT_BOTTOM_CROPPING_MASK ) >> cOCTCODEC_FAST_YUV_HEIGHT_BOTTOM_CROPPING_OFFSET)

#define mOCTCODEC_FAST_YUV_HEIGHT_MB_HEIGHT_WR(fi_pHdr,fi_Val)       (fi_pHdr->ulHeightCropping) = ((fi_pHdr->ulHeightCropping) &  ~cOCTCODEC_FAST_YUV_HEIGHT_MB_HEIGHT_MASK       ) | (((fi_Val) & ((1<<cOCTCODEC_FAST_YUV_HEIGHT_MB_HEIGHT_LENGTH       ) - 1)) << cOCTCODEC_FAST_YUV_HEIGHT_MB_HEIGHT_OFFSET)                                                                      
#define mOCTCODEC_FAST_YUV_HEIGHT_BOTTOM_CROPPING_WR(fi_pHdr,fi_Val) (fi_pHdr->ulHeightCropping) = ((fi_pHdr->ulHeightCropping) &  ~cOCTCODEC_FAST_YUV_HEIGHT_BOTTOM_CROPPING_MASK ) | (((fi_Val) & ((1<<cOCTCODEC_FAST_YUV_HEIGHT_BOTTOM_CROPPING_LENGTH ) - 1)) << cOCTCODEC_FAST_YUV_HEIGHT_BOTTOM_CROPPING_OFFSET)
#define mOCTCODEC_FAST_YUV_HEIGHT_TOP_CROPPING_WR(fi_pHdr,fi_Val)    (fi_pHdr->ulHeightCropping) = ((fi_pHdr->ulHeightCropping) &  ~cOCTCODEC_FAST_YUV_HEIGHT_TOP_CROPPING_MASK    ) | (((fi_Val) & ((1<<cOCTCODEC_FAST_YUV_HEIGHT_TOP_CROPPING_LENGTH    ) - 1)) << cOCTCODEC_FAST_YUV_HEIGHT_TOP_CROPPING_OFFSET)
                        
                

/*-------------------------------------------------------------------------------------
	tOCTCODEC_FAST_YUV_HEADER
 		u4Version
 		Header version.
 		u3Mode
 		Encoding mode, see tOCTCODEC_FAST_YUV_MODE_ENUM.
 		u2PktId
 		Packet ID, indicates if the group is coded with multiple packets, see
 		tOCTCODEC_FAST_YUV_PKT_ID_ENUM.
 		u14GroupIdx
 		Index of the group within the image, 0 based.
 		u9Reserved_0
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
	tOCTCODEC_FAST_YUV_CONTROL	ulControl;
	tOCTCODEC_FAST_YUV_WIDTH	ulWidthCropping;
	tOCTCODEC_FAST_YUV_HEIGHT	ulHeightCropping;
	tOCT_UINT32					ulReserved;

} tOCTCODEC_FAST_YUV_HEADER;


#endif /* __OCTCODEC_FAST_YUV_H__ */


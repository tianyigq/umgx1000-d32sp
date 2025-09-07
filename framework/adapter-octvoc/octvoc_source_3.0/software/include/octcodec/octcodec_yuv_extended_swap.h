/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*
File: octcodec_yuv_extended_swap.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description:
This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTCODEC_YUV_EXTENDED_SWAP_H__
#define __OCTCODEC_YUV_EXTENDED_SWAP_H__

#ifdef __cplusplus
extern "C" {
#endif

/*****************************  INCLUDE FILES  *******************************/
#include "octcodec_swap_hdrs.h"
#include "octcodec_yuv_extended.h"

/*********************************  MACROS  **********************************/

#if defined( _OCT_ENDIAN_TYPE_LE_ )
#define mOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER_SWAP( _f_pParms ){ 	tOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER * pOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER = (_f_pParms); SWAP_UNUSED(pOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER)\
	((tOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER *)pOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER)->ulControl = \
		mOCT_SWAP32_IF_LE(((tOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER *)pOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER)->ulControl); \
	((tOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER *)pOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER)->ulWidthCropping = \
		mOCT_SWAP32_IF_LE(((tOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER *)pOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER)->ulWidthCropping); \
	((tOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER *)pOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER)->ulHeightCropping = \
		mOCT_SWAP32_IF_LE(((tOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER *)pOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER)->ulHeightCropping); \
	((tOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER *)pOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER)->ulReserved = \
		mOCT_SWAP32_IF_LE(((tOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER *)pOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER)->ulReserved); \
}
#else
#define mOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER_SWAP( pOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER )
#endif /* _OCT_ENDIAN_TYPE_LE_ */

#ifdef __cplusplus
}

#endif

#endif /* __OCTCODEC_YUV_EXTENDED_SWAP_H__ */

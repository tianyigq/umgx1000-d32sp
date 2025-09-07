/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*
File: octcodec_fast_yuv_swap.h

Copyright (c) 2013 Octasic Inc. All rights reserved.

Description:
This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit OCTVOC-02.00.02-B6-PR (2013/08/14)

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTCODEC_FAST_YUV_SWAP_H__
#define __OCTCODEC_FAST_YUV_SWAP_H__

#ifdef __cplusplus
extern "C" {
#endif

/*****************************  INCLUDE FILES  *******************************/
#include "octcodec_swap_hdrs.h"
#include "octcodec_fast_yuv.h"

/*********************************  MACROS  **********************************/

#if defined( _OCT_ENDIAN_TYPE_LE_ )
#define mOCTCODEC_FAST_YUV_HEADER_SWAP( _f_pParms ){ 	tOCTCODEC_FAST_YUV_HEADER * pOCTCODEC_FAST_YUV_HEADER = (_f_pParms); \
	((tOCTCODEC_FAST_YUV_HEADER *)pOCTCODEC_FAST_YUV_HEADER)->ulControl = \
		mOCT_SWAP32_IF_LE(((tOCTCODEC_FAST_YUV_HEADER *)pOCTCODEC_FAST_YUV_HEADER)->ulControl); \
	((tOCTCODEC_FAST_YUV_HEADER *)pOCTCODEC_FAST_YUV_HEADER)->ulWidthCropping = \
		mOCT_SWAP32_IF_LE(((tOCTCODEC_FAST_YUV_HEADER *)pOCTCODEC_FAST_YUV_HEADER)->ulWidthCropping); \
	((tOCTCODEC_FAST_YUV_HEADER *)pOCTCODEC_FAST_YUV_HEADER)->ulHeightCropping = \
		mOCT_SWAP32_IF_LE(((tOCTCODEC_FAST_YUV_HEADER *)pOCTCODEC_FAST_YUV_HEADER)->ulHeightCropping); \
	((tOCTCODEC_FAST_YUV_HEADER *)pOCTCODEC_FAST_YUV_HEADER)->ulReserved = \
		mOCT_SWAP32_IF_LE(((tOCTCODEC_FAST_YUV_HEADER *)pOCTCODEC_FAST_YUV_HEADER)->ulReserved); \
}
#else
#define mOCTCODEC_FAST_YUV_HEADER_SWAP( pOCTCODEC_FAST_YUV_HEADER )
#endif /* _OCT_ENDIAN_TYPE_LE_ */

#ifdef __cplusplus
}

#endif

#endif /* __OCTCODEC_FAST_YUV_SWAP_H__ */

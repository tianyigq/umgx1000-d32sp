/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*

File: octvc1_handle_swap.h	

Copyright (c) 2015 Octasic Inc. All rights reserved.	

Description:	

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.	

Release: Vocallo Software Development Kit OCTVOC-02.01.10-B5-PR (2015/09/03)	

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/	
#ifndef __OCTVC1_HANDLE_SWAP_H__
#define __OCTVC1_HANDLE_SWAP_H__

#ifdef __cplusplus
extern "C" {
#endif

/*****************************  INCLUDE FILES  *******************************/
#include "octvc1_swap_hdrs.h"
#include "octvc1_handle.h"

/*********************************  MACROS  **********************************/


#if defined( _OCT_ENDIAN_TYPE_LE_ )
#define mOCTVC1_HANDLE_SWAP( _f_pParms ){ 	tOCTVC1_HANDLE * pOCTVC1_HANDLE = (_f_pParms); \
	{ tOCT_UINT32 iOCTVC1_HANDLE; \
	for( iOCTVC1_HANDLE=0; \
		iOCTVC1_HANDLE<(3);iOCTVC1_HANDLE++ ) \
	((tOCTVC1_HANDLE *)pOCTVC1_HANDLE)->aulHandle[iOCTVC1_HANDLE] = \
		mOCT_SWAP32_IF_LE(((tOCTVC1_HANDLE *)pOCTVC1_HANDLE)->aulHandle[iOCTVC1_HANDLE]);}\
}
#else
#define mOCTVC1_HANDLE_SWAP( pOCTVC1_HANDLE )
#endif /* _OCT_ENDIAN_TYPE_LE_ */

#ifdef __cplusplus
}

#endif

#endif /* __OCTVC1_HANDLE_SWAP_H__ */

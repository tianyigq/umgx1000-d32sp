/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           _MediaStreamYUVCommonDefine.h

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

#ifndef __OCTMEDIA_FSE_LIB_MSO_FILE_YUV_COMMON_DEFINE_H__
#define __OCTMEDIA_FSE_LIB_MSO_FILE_YUV_COMMON_DEFINE_H__

#define cYUV_MB_WIDTH			16
#define cYUV_MB_HEIGHT			16
#define cYUV_BLOCK_WIDTH		8
#define cYUV_BLOCK_HEIGHT		8
#define cYUV_MB_SIZE			(cYUV_MB_WIDTH*cYUV_MB_HEIGHT + 2*cYUV_BLOCK_WIDTH*cYUV_BLOCK_HEIGHT)
#define cYUV_RAW_NB_MB_PER_PKT	3
#define cYUV_DATA_SIZE			(cYUV_RAW_NB_MB_PER_PKT*cYUV_MB_SIZE)

#define cINDEX_Y				0
#define cINDEX_Cb				(cYUV_MB_WIDTH*cYUV_MB_HEIGHT)
#define cINDEX_Cr				(cINDEX_Cb + cYUV_BLOCK_WIDTH*cYUV_BLOCK_HEIGHT)

#endif /* __OCTMEDIA_FSE_LIB_MSO_FILE_YUV_COMMON_DEFINE_H__ */

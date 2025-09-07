/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: octvocsamples_veb_api_session.h

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 27374 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTVOCSAMPLES_VEB_API_SESSION_H__
#define __OCTVOCSAMPLES_VEB_API_SESSION_H__

#include "octvebapi/octvebapi.h"

#ifdef __cplusplus
extern "C" {                                    /* Assume C declarations for C++ */
#endif /* __cplusplus */

/***************************  TYPE DEFINITIONS  ******************************/

/*
 * VEB API information.
 */
typedef struct tOCTVOCSAMPLES_VEB_API_INFO_TAG
{
    tPOCTVEBAPI_SESS pVebApiSess; /* VEB API session. */
} tOCTVOCSAMPLES_VEB_API_INFO, *tPOCTVOCSAMPLES_VEB_API_INFO, **tPPOCTVOCSAMPLES_VEB_API_INFO;

/***************************  FUNCTION PROTOTYPES  ***************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesOpenVebApiSession

Description:    Opens a VEB API session.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesOpenVebApiSession(tPOCTVOCSAMPLES_VEB_API_INFO f_pVebApiInfo,
                                           tPOCTVC1_PKT_API_SESS        f_pPktApiSess,
                                           tOCT_UINT32                  *f_pulBoardType);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesCloseVebApiSession

Description:    Closes a VEB API session.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesCloseVebApiSession(tPOCTVOCSAMPLES_VEB_API_INFO f_pVebApiInfo);

#ifdef __cplusplus
}                                               /* End of extern "C" { */
#endif /* __cplusplus */

#endif /* __OCTVOCSAMPLES_VEB_API_SESSION_H__ */


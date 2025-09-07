/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: octvocsamples_cpt.h

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

    Call Progress Tones.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 27374 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTVOCSAMPLES_CPT_H__
#define __OCTVOCSAMPLES_CPT_H__

#include "vocallo/pkt_api/octvc1_pkt_api.h"

#ifdef __cplusplus
extern "C" {                                    /* Assume C declarations for C++ */
#endif /* __cplusplus */

/***************************  DEFINES  ***************************************/

/*
 * Call Progress Tones.
 */
#define tOCTVOCSAMPLES_CPT_ID_ENUM           tOCT_UINT32
#define cOCTVOCSAMPLES_CPT_ID_ENUM_BUSY      0
#define cOCTVOCSAMPLES_CPT_ID_ENUM_DIAL      1
#define cOCTVOCSAMPLES_CPT_ID_ENUM_FAST_BUSY 2
#define cOCTVOCSAMPLES_CPT_ID_ENUM_RINGBACK  3

/***************************  FUNCTION PROTOTYPES  ***************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesCreateCpt

Description:    Creates the Call Progress Tones in the system.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesCreateCpt(tPOCTVC1_PKT_API_SESS f_pPktApiSess,
                                   const char            *f_pszMediaDirectoryPath);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesCloseCpt

Description:    Closes all Call Progress Tones previously created.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesCloseCpt(tPOCTVC1_PKT_API_SESS f_pPktApiSess);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPlayCpt

Description:    Plays a Call Progress Tone on a voice termination.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPlayCpt(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                 tOCTVC1_HANDLE             f_hVocTerm,
                                 tOCTVOCSAMPLES_CPT_ID_ENUM f_ulCptId);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesStopCpt

Description:    Stops a Call Progress Tone that is currently playing.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesStopCpt(tPOCTVC1_PKT_API_SESS f_pPktApiSess,
                                 tOCTVC1_HANDLE        f_hVocTerm);

#ifdef __cplusplus
}                                               /* End of extern "C" { */
#endif /* __cplusplus */

#endif /* __OCTVOCSAMPLES_CPT_H__ */


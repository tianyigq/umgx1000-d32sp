/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: octvocsamples_pkt_api_session.h

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 27374 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTVOCSAMPLES_PKT_API_SESSION_H__
#define __OCTVOCSAMPLES_PKT_API_SESSION_H__

#include "vocallo/pkt_api/octvc1_pkt_api.h"
#include "../../../../software/common/octosal/include/octosal.h"

#ifdef __cplusplus
extern "C" {                                    /* Assume C declarations for C++ */
#endif /* __cplusplus */

/***************************  TYPE DEFINITIONS  ******************************/

#define cOCTVOCSAMPLES_PKT_API_SESSION_MAX_CNCT           8
#define cOCTVOCSAMPLES_PKT_API_SESSION_MAX_SESS           8

/*
 * Packet API information.
 */
typedef struct tOCTVOCSAMPLES_PKT_API_INFO_TAG
{
    tPOCTVC1_PKT_API_INST pPktApiInst;          /* Packet API instance. */
    tPOCTVC1_PKT_API_CNCT pPktApiCnct;          /* Packet API connection. */
    tPOCTVC1_PKT_API_SESS pPktApiSess;          /* Packet API session. */
    tOCT_UINT32           ulPktApiCnctPortIdx;  /* Packet API connection port index. */
} tOCTVOCSAMPLES_PKT_API_INFO, *tPOCTVOCSAMPLES_PKT_API_INFO, **tPPOCTVOCSAMPLES_PKT_API_INFO;

typedef struct tOCTVOCSAMPLES_DISCOVER_DEVICE_PARMS_TAG
{
    /* OUT */
    tOCTVC1_PKT_API_DEV_INFO     aDeviceInfo[cOCTVC1_PKT_API_DEV_MAX];   /* Array of Vocallo MGw capable devices */
    tOCT_UINT32                  ulDeviceCnt;
    
} tOCTVOCSAMPLES_DISCOVER_DEVICE_PARMS, *tPOCTVOCSAMPLES_DISCOVER_DEVICE_PARMS, **tPPOCTVOCSAMPLES_DISCOVER_DEVICE_PARMS;


/***************************  FUNCTION PROTOTYPES  ***************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesSelectLocalMacAddr

Description:    Allows the user to select a local MAC address.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesSelectLocalMacAddr( tOCT_UINT8 f_abyLocalMacAddr[6] );

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesDiscoverDevice

Description:    Returns a list of Vocallo MGw capable devices.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesDiscoverDevice( tPOCTVC1_PKT_API_INST                 f_pPktApiInst,
                                         tPOCTVOCSAMPLES_DISCOVER_DEVICE_PARMS f_pDeviceParms );

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesOpenPktApiSession

Description:    Opens a packet API session.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesOpenPktApiSession(tPOCTVOCSAMPLES_PKT_API_INFO f_pPktApiInfo,
                                           tOCT_UINT8                   f_abyLocalMacAddr[6],
                                           tOCT_UINT8                   f_abyRemoteMacAddr[6]);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesClosePktApiSession

Description:    Closes a packet API session.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesClosePktApiSession(tPOCTVOCSAMPLES_PKT_API_INFO f_pPktApiInfo);

#ifdef __cplusplus
}                                               /* End of extern "C" { */
#endif /* __cplusplus */

#endif /* __OCTVOCSAMPLES_PKT_API_SESSION_H__ */


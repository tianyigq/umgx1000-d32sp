/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: octvocsamples_vspmp_vid_api_stats.h

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

    Vocallo Scheduled Process Media Processor (VSPMP) Video API statistics.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 36823 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTVOCSAMPLES_VSPMP_VID_API_STATS_H__
#define __OCTVOCSAMPLES_VSPMP_VID_API_STATS_H__

#include "vocallo/pkt_api/octvc1_pkt_api.h"

#ifdef __cplusplus
extern "C" {                                    /* Assume C declarations for C++ */
#endif /* __cplusplus */

/***************************  FUNCTION PROTOTYPES  ***************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintModuleVidConfigInfo

Description:    Prints the current VSPMP-VID API configuration parameters.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VID_MSG_GET_CONFIG_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintModuleVidConfigInfo(tPOCTVC1_PKT_API_SESS f_pPktApiSess);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVidGraphicInfo

Description:    Prints the information of a video graphic.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VID_MSG_GRAPHIC_INFO_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVidGraphicInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                             tOCTVC1_HANDLE             *f_phVidGraphic,
                                             tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVidLayerInfo

Description:    Prints the information of a video layer.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VID_MSG_MIXER_INFO_LAYER_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVidLayerInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                           tOCTVC1_HANDLE             *f_hVidMixer,
                                           tOCT_UINT32                *f_pulLayerId,
                                           tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVidMixerInfo

Description:    Prints the information of a video mixer.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VID_MSG_MIXER_INFO_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVidMixerInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                           tOCTVC1_HANDLE             *f_phVidMixer,
                                           tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVidMixerStats

Description:    Prints the statistics of a video mixer.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VID_MSG_MIXER_STATS_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVidMixerStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                            tOCTVC1_HANDLE             *f_phVidMixer,
                                            tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVidRxTermInfo

Description:    Prints the information of a video Rx termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVidRxTermInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                            tOCTVC1_HANDLE             *f_phVidTerm,
                                            tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVidRxTermStats

Description:    Prints the statistics of a video Rx termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VID_MSG_RX_TERM_STATS_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVidRxTermStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                             tOCTVC1_HANDLE             *f_phVidTerm,
                                             tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVidTxTermInfo

Description:    Prints the information of a video Tx termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VID_MSG_TX_TERM_INFO_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVidTxTermInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                            tOCTVC1_HANDLE             *f_phVidTerm,
                                            tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVidTxTermStats

Description:    Prints the statistics of a video Tx termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VID_MSG_TX_TERM_STATS_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVidTxTermStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                             tOCTVC1_HANDLE             *f_phVidTerm,
                                             tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

#ifdef __cplusplus
}                                               /* End of extern "C" { */
#endif /* __cplusplus */

#endif /* __OCTVOCSAMPLES_VSPMP_VID_API_STATS_H__ */


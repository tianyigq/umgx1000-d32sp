/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: octvocsamples_vspmp_voc_api_stats.h

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

    Vocallo Scheduled Process Media Processor (VSPMP) Voice API statistics.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 27374 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTVOCSAMPLES_VSPMP_VOC_API_STATS_H__
#define __OCTVOCSAMPLES_VSPMP_VOC_API_STATS_H__

#include "vocallo/pkt_api/octvc1_pkt_api.h"

#ifdef __cplusplus
extern "C" {                                    /* Assume C declarations for C++ */
#endif /* __cplusplus */

/***************************  FUNCTION PROTOTYPES  ***************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintModuleEcProfileInfo

Description:    Prints the echo cancellation parameters of a voice termination profile.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_EC_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintModuleEcProfileInfo(tPOCTVC1_PKT_API_SESS f_pPktApiSess,
                                                  tOCT_UINT32           f_ulProfileIndex);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintModuleMcProfileInfo

Description:    Prints the media-coder parameters of a voice termination profile.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_MC_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintModuleMcProfileInfo(tPOCTVC1_PKT_API_SESS f_pPktApiSess,
                                                  tOCT_UINT32           f_ulProfileIndex);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintModulePlayListInfo

Description:    Prints the content of a play list.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PLAY_LIST_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintModulePlayListInfo(tPOCTVC1_PKT_API_SESS f_pPktApiSess,
                                                 tOCT_UINT32           f_ulPlayListIndex);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintModuleVocConfigInfo

Description:    Prints the current VSPMP-VOC API configuration parameters.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_GET_CONFIG_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintModuleVocConfigInfo(tPOCTVC1_PKT_API_SESS f_pPktApiSess);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintModuleVqeProfileInfo

Description:    Prints the VQE parameters of a voice termination profile.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_VQE_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintModuleVqeProfileInfo(tPOCTVC1_PKT_API_SESS f_pPktApiSess,
                                                   tOCT_UINT32           f_ulProfileIndex);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVocConferenceInfo

Description:    Prints the information of a conference bridge.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVocConferenceInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                                tOCTVC1_HANDLE             *f_phConferenceBridge,
                                                tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVocConferenceParticipantInfo

Description:    Prints the information of a conference participant.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_-
                PARTICIPANT_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVocConferenceParticipantInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                                           tOCTVC1_HANDLE             f_hConferenceBridge,
                                                           tOCTVC1_HANDLE             *f_phParticipant,
                                                           tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVocPromptInfo

Description:    Prints the information of a prompt buffer.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_PROMPT_INFO_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVocPromptInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                            tOCTVC1_HANDLE             *f_phPromptBuffer,
                                            tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVocTermInfo

Description:    Prints the information of a voice termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVocTermInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                          tOCTVC1_HANDLE             *f_phVocTerm,
                                          tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVocTermDisplayServiceDetectorStats

Description:    Prints the display service detector statistics of a voice
                termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_TERM_STATS_-
                DISPLAY_SERVICE_DETECTOR_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVocTermDisplayServiceDetectorStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                                                 tOCTVC1_HANDLE             *f_phVocTerm,
                                                                 tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVocTermEcInfo

Description:    Prints the echo cancellation information of a voice termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVocTermEcInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                            tOCTVC1_HANDLE             *f_phVocTerm,
                                            tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVocTermEcStats

Description:    Prints the echo cancellation statistics of a voice termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVocTermEcStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                             tOCTVC1_HANDLE             *f_phVocTerm,
                                             tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVocTermFaxStats

Description:    Prints the fax statistics of a voice termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVocTermFaxStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                              tOCTVC1_HANDLE             *f_phVocTerm,
                                              tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVocTermMcInfo

Description:    Prints the media-coder information of a voice termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_TERM_INFO_MC_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVocTermMcInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                            tOCTVC1_HANDLE             *f_phVocTerm,
                                            tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVocTermMcStats

Description:    Prints the media-coder statistics of a voice termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_TERM_STATS_MC_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVocTermMcStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                             tOCTVC1_HANDLE             *f_phVocTerm,
                                             tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVocTermToneDetectorInfo

Description:    Prints the tone detector information of a voice termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_TERM_INFO_-
                TONE_DETECTOR_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVocTermToneDetectorInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                                      tOCTVC1_HANDLE             f_hVocTerm,
                                                      tOCTVC1_TONE_ID_ENUM       *f_pulToneType,
                                                      tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVocTermVqeInfo

Description:    Prints the VQE information of a voice termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_TERM_INFO_VQE_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVocTermVqeInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                             tOCTVC1_HANDLE             *f_phVocTerm,
                                             tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVocTermVqeStats

Description:    Prints the VQE statistics of a voice termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVocTermVqeStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                              tOCTVC1_HANDLE             *f_phVocTerm,
                                              tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

#ifdef __cplusplus
}                                               /* End of extern "C" { */
#endif /* __cplusplus */

#endif /* __OCTVOCSAMPLES_VSPMP_VOC_API_STATS_H__ */


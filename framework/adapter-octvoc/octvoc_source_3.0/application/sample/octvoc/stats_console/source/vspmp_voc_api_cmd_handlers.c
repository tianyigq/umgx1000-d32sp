/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: vspmp_voc_api_cmd_handlers.c

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description:

    Vocallo Scheduled Process Media Processor (VSPMP) Voice API command handlers.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 27374 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/***************************  INCLUDE FILES  *********************************/

#include <stdlib.h>

/* Vocallo samples' common header files */
#include "octvocsamples_pkt_api_session.h"
#include "octvocsamples_string_utils.h"
#include "octvocsamples_vspmp_voc_api_stats.h"

/* Console application's header files */
#include "vspmp_voc_api_cmd_handlers.h"

/***************************  DEFINES  ***************************************/

/*
 * Command usage and help strings.
 */
#define cVSPMP_VOC_CONF_INFO_CMD_USAGE               "vspmp-voc-conf-info [ hConferenceBridge ]"
#define cVSPMP_VOC_CONF_INFO_CMD_HELP                "Prints the information of a conference bridge."
#define cVSPMP_VOC_CONF_PARTICIPANT_INFO_CMD_USAGE   "vspmp-voc-conf-participant-info hConferenceBridge [ hParticipant ]"
#define cVSPMP_VOC_CONF_PARTICIPANT_INFO_CMD_HELP    "Prints the information of a conference participant."
#define cVSPMP_VOC_MODULE_CONFIG_INFO_CMD_USAGE      "vspmp-voc-module-config-info"
#define cVSPMP_VOC_MODULE_CONFIG_INFO_CMD_HELP       "Prints the current VSPMP-VOC API configuration parameters."
#define cVSPMP_VOC_MODULE_EC_PROFILE_INFO_CMD_USAGE  "vspmp-voc-module-ec-profile-info profileIndex"
#define cVSPMP_VOC_MODULE_EC_PROFILE_INFO_CMD_HELP   "Prints the echo cancellation parameters of a voice termination profile."
#define cVSPMP_VOC_MODULE_MC_PROFILE_INFO_CMD_USAGE  "vspmp-voc-module-mc-profile-info profileIndex"
#define cVSPMP_VOC_MODULE_MC_PROFILE_INFO_CMD_HELP   "Prints the media-coder parameters of a voice termination profile."
#define cVSPMP_VOC_MODULE_PLAYLIST_INFO_CMD_USAGE    "vspmp-voc-module-playlist-info playListIndex"
#define cVSPMP_VOC_MODULE_PLAYLIST_INFO_CMD_HELP     "Prints the content of a play list."
#define cVSPMP_VOC_MODULE_VQE_PROFILE_INFO_CMD_USAGE "vspmp-voc-module-vqe-profile-info profileIndex"
#define cVSPMP_VOC_MODULE_VQE_PROFILE_INFO_CMD_HELP  "Prints the VQE parameters of a voice termination profile."
#define cVSPMP_VOC_PROMPT_INFO_CMD_USAGE             "vspmp-voc-prompt-info [ hPromptBuffer ]"
#define cVSPMP_VOC_PROMPT_INFO_CMD_HELP              "Prints the information of a prompt buffer."
#define cVSPMP_VOC_TERM_INFO_CMD_USAGE               "vspmp-voc-term-info [ hVocTerm ]"
#define cVSPMP_VOC_TERM_INFO_CMD_HELP                "Prints the information of a voice termination."
#define cVSPMP_VOC_TERM_DSD_STATS_CMD_USAGE          "vspmp-voc-term-dsd-stats [ hVocTerm ]"
#define cVSPMP_VOC_TERM_DSD_STATS_CMD_HELP           "Prints the display service detector statistics of a voice termination."
#define cVSPMP_VOC_TERM_EC_INFO_CMD_USAGE            "vspmp-voc-term-ec-info [ hVocTerm ]"
#define cVSPMP_VOC_TERM_EC_INFO_CMD_HELP             "Prints the echo cancellation information of a voice termination."
#define cVSPMP_VOC_TERM_EC_STATS_CMD_USAGE           "vspmp-voc-term-ec-stats [ hVocTerm ]"
#define cVSPMP_VOC_TERM_EC_STATS_CMD_HELP            "Prints the echo cancellation statistics of a voice termination."
#define cVSPMP_VOC_TERM_FAX_STATS_CMD_USAGE          "vspmp-voc-term-fax-stats [ hVocTerm ]"
#define cVSPMP_VOC_TERM_FAX_STATS_CMD_HELP           "Prints the fax statistics of a voice termination."
#define cVSPMP_VOC_TERM_MC_INFO_CMD_USAGE            "vspmp-voc-term-mc-info [ hVocTerm ]"
#define cVSPMP_VOC_TERM_MC_INFO_CMD_HELP             "Prints the media-coder information of a voice termination."
#define cVSPMP_VOC_TERM_MC_STATS_CMD_USAGE           "vspmp-voc-term-mc-stats [ hVocTerm ]"
#define cVSPMP_VOC_TERM_MC_STATS_CMD_HELP            "Prints the media-coder statistics of a voice termination."
#define cVSPMP_VOC_TERM_TONE_DETECTOR_INFO_CMD_USAGE "vspmp-voc-term-tone-detector-info hVocTerm [ toneType ]"
#define cVSPMP_VOC_TERM_TONE_DETECTOR_INFO_CMD_HELP  "Prints the tone detector information of a voice termination."
#define cVSPMP_VOC_TERM_VQE_INFO_CMD_USAGE           "vspmp-voc-term-vqe-info [ hVocTerm ]"
#define cVSPMP_VOC_TERM_VQE_INFO_CMD_HELP            "Prints the VQE information of a voice termination."
#define cVSPMP_VOC_TERM_VQE_STATS_CMD_USAGE          "vspmp-voc-term-vqe-stats [ hVocTerm ]"
#define cVSPMP_VOC_TERM_VQE_STATS_CMD_HELP           "Prints the VQE statistics of a voice termination."

/***************************  PRIVATE FUNCTIONS  *****************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnVspmpVocConfInfoCmd

Description:    "vspmp-voc-conf-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnVspmpVocConfInfoCmd(tOCT_SHELL_OBJ f_shell,
                                 char           *f_papszToken[],
                                 tOCT_UINT32    f_ulTokens,
                                 void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hConferenceBridge;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hConferenceBridge, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintVocConferenceInfo(pPktApiInfo->pPktApiSess,
                                                       &hConferenceBridge,
                                                       &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintVocConferenceInfo() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnVspmpVocConfParticipantInfoCmd

Description:    "vspmp-voc-conf-participant-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnVspmpVocConfParticipantInfoCmd(tOCT_SHELL_OBJ f_shell,
                                            char           *f_papszToken[],
                                            tOCT_UINT32    f_ulTokens,
                                            void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hConferenceBridge;
    tOCTVC1_HANDLE               hParticipant;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    OctVocStr2Handle(&hConferenceBridge, f_papszToken[1]);
    if (3 == f_ulTokens)
    {
        OctVocStr2Handle(&hParticipant, f_papszToken[2]);
        ulGetMode  = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintVocConferenceParticipantInfo(pPktApiInfo->pPktApiSess,
                                                                  hConferenceBridge,
                                                                  &hParticipant,
                                                                  &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintVocConferenceParticipantInfo() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnVspmpVocModuleConfigInfoCmd

Description:    "vspmp-voc-module-config-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnVspmpVocModuleConfigInfoCmd(tOCT_SHELL_OBJ f_shell,
                                         char           *f_papszToken[],
                                         tOCT_UINT32    f_ulTokens,
                                         void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                  ulResult;

    /* Unreferenced parameters. */
    (void)f_papszToken;
    (void)f_ulTokens;

    ulResult = OctVocSamplesPrintModuleVocConfigInfo(pPktApiInfo->pPktApiSess);
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintModuleVocConfigInfo() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnVspmpVocModuleEcProfileInfoCmd

Description:    "vspmp-voc-module-ec-profile-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnVspmpVocModuleEcProfileInfoCmd(tOCT_SHELL_OBJ f_shell,
                                            char           *f_papszToken[],
                                            tOCT_UINT32    f_ulTokens,
                                            void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                  ulResult;

    /* Unreferenced parameter. */
    (void)f_ulTokens;

    ulResult = OctVocSamplesPrintModuleEcProfileInfo(pPktApiInfo->pPktApiSess,
                                                     strtol(f_papszToken[1], NULL, 10));
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintModuleEcProfileInfo() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnVspmpVocModuleMcProfileInfoCmd

Description:    "vspmp-voc-module-mc-profile-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnVspmpVocModuleMcProfileInfoCmd(tOCT_SHELL_OBJ f_shell,
                                            char           *f_papszToken[],
                                            tOCT_UINT32    f_ulTokens,
                                            void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                  ulResult;

    /* Unreferenced parameter. */
    (void)f_ulTokens;

    ulResult = OctVocSamplesPrintModuleMcProfileInfo(pPktApiInfo->pPktApiSess,
                                                     strtol(f_papszToken[1], NULL, 10));
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintModuleMcProfileInfo() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnVspmpVocModuleVqeProfileInfoCmd

Description:    "vspmp-voc-module-vqe-profile-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnVspmpVocModuleVqeProfileInfoCmd(tOCT_SHELL_OBJ f_shell,
                                             char           *f_papszToken[],
                                             tOCT_UINT32    f_ulTokens,
                                             void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                  ulResult;

    /* Unreferenced parameter. */
    (void)f_ulTokens;

    ulResult = OctVocSamplesPrintModuleVqeProfileInfo(pPktApiInfo->pPktApiSess,
                                                      strtol(f_papszToken[1], NULL, 10));
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintModuleVqeProfileInfo() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnVspmpVocTermInfoCmd

Description:    "vspmp-voc-term-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnVspmpVocTermInfoCmd(tOCT_SHELL_OBJ f_shell,
                                 char           *f_papszToken[],
                                 tOCT_UINT32    f_ulTokens,
                                 void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hVocTerm;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hVocTerm, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintVocTermInfo(pPktApiInfo->pPktApiSess,
                                                 &hVocTerm,
                                                 &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintVocTermInfo() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnVspmpVocTermDsdStatsCmd

Description:    "vspmp-voc-term-dsd-stats" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnVspmpVocTermDsdStatsCmd(tOCT_SHELL_OBJ f_shell,
                                     char           *f_papszToken[],
                                     tOCT_UINT32    f_ulTokens,
                                     void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hVocTerm;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hVocTerm, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintVocTermDisplayServiceDetectorStats(pPktApiInfo->pPktApiSess,
                                                                        &hVocTerm,
                                                                        &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintVocTermDisplayServiceDetectorStats() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnVspmpVocTermEcInfoCmd

Description:    "vspmp-voc-term-ec-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnVspmpVocTermEcInfoCmd(tOCT_SHELL_OBJ f_shell,
                                   char           *f_papszToken[],
                                   tOCT_UINT32    f_ulTokens,
                                   void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hVocTerm;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hVocTerm, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintVocTermEcInfo(pPktApiInfo->pPktApiSess,
                                                   &hVocTerm,
                                                   &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintVocTermEcInfo() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnVspmpVocTermEcStatsCmd

Description:    "vspmp-voc-term-ec-stats" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnVspmpVocTermEcStatsCmd(tOCT_SHELL_OBJ f_shell,
                                    char           *f_papszToken[],
                                    tOCT_UINT32    f_ulTokens,
                                    void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hVocTerm;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hVocTerm, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintVocTermEcStats(pPktApiInfo->pPktApiSess,
                                                    &hVocTerm,
                                                    &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintVocTermEcStats() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnVspmpVocTermFaxStatsCmd

Description:    "vspmp-voc-term-fax-stats" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnVspmpVocTermFaxStatsCmd(tOCT_SHELL_OBJ f_shell,
                                     char           *f_papszToken[],
                                     tOCT_UINT32    f_ulTokens,
                                     void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hVocTerm;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hVocTerm, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintVocTermFaxStats(pPktApiInfo->pPktApiSess,
                                                     &hVocTerm,
                                                     &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintVocTermFaxStats() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnVspmpVocTermMcInfoCmd

Description:    "vspmp-voc-term-mc-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnVspmpVocTermMcInfoCmd(tOCT_SHELL_OBJ f_shell,
                                   char           *f_papszToken[],
                                   tOCT_UINT32    f_ulTokens,
                                   void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hVocTerm;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hVocTerm, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintVocTermMcInfo(pPktApiInfo->pPktApiSess,
                                                   &hVocTerm,
                                                   &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintVocTermMcInfo() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnVspmpVocTermMcStatsCmd

Description:    "vspmp-voc-term-mc-stats" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnVspmpVocTermMcStatsCmd(tOCT_SHELL_OBJ f_shell,
                                    char           *f_papszToken[],
                                    tOCT_UINT32    f_ulTokens,
                                    void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hVocTerm;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hVocTerm, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintVocTermMcStats(pPktApiInfo->pPktApiSess,
                                                    &hVocTerm,
                                                    &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintVocTermMcStats() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnVspmpVocTermToneDetectorInfoCmd

Description:    "vspmp-voc-term-tone-detector-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnVspmpVocTermToneDetectorInfoCmd(tOCT_SHELL_OBJ f_shell,
                                             char           *f_papszToken[],
                                             tOCT_UINT32    f_ulTokens,
                                             void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hVocTerm;
    tOCTVC1_TONE_ID_ENUM         ulToneType;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    OctVocStr2Handle(&hVocTerm, f_papszToken[1]);
    if (3 == f_ulTokens)
    {
        ulToneType = strtol(f_papszToken[2], NULL, 10);
        ulGetMode  = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintVocTermToneDetectorInfo(pPktApiInfo->pPktApiSess,
                                                             hVocTerm,
                                                             &ulToneType,
                                                             &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintVocTermToneDetectorInfo() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnVspmpVocTermVqeInfoCmd

Description:    "vspmp-voc-term-vqe-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnVspmpVocTermVqeInfoCmd(tOCT_SHELL_OBJ f_shell,
                                    char           *f_papszToken[],
                                    tOCT_UINT32    f_ulTokens,
                                    void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hVocTerm;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hVocTerm, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintVocTermVqeInfo(pPktApiInfo->pPktApiSess,
                                                    &hVocTerm,
                                                    &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintVocTermVqeInfo() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnVspmpVocTermVqeStatsCmd

Description:    "vspmp-voc-term-vqe-stats" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnVspmpVocTermVqeStatsCmd(tOCT_SHELL_OBJ f_shell,
                                     char           *f_papszToken[],
                                     tOCT_UINT32    f_ulTokens,
                                     void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hVocTerm;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hVocTerm, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintVocTermVqeStats(pPktApiInfo->pPktApiSess,
                                                     &hVocTerm,
                                                     &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintVocTermVqeStats() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/***************************  PUBLIC FUNCTIONS  ******************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       ShellAddVspmpVocApiCommands

Description:    Add the Scheduled Process Media Processor (VSPMP) Voice API
                commands to the command-line interpreter.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int ShellAddVspmpVocApiCommands(tOCT_SHELL_OBJ f_shell)
{
    if (!OctShellAddCommand(f_shell,
                            OnVspmpVocTermVqeStatsCmd,
                            "vspmp-voc-term-vqe-stats",
                            cVSPMP_VOC_TERM_VQE_STATS_CMD_USAGE,
                            cVSPMP_VOC_TERM_VQE_STATS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnVspmpVocTermVqeInfoCmd,
                            "vspmp-voc-term-vqe-info",
                            cVSPMP_VOC_TERM_VQE_INFO_CMD_USAGE,
                            cVSPMP_VOC_TERM_VQE_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnVspmpVocTermToneDetectorInfoCmd,
                            "vspmp-voc-term-tone-detector-info",
                            cVSPMP_VOC_TERM_TONE_DETECTOR_INFO_CMD_USAGE,
                            cVSPMP_VOC_TERM_TONE_DETECTOR_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_1 | cOCT_SHELL_PARAM_MASK_2) ||
        !OctShellAddCommand(f_shell,
                            OnVspmpVocTermMcStatsCmd,
                            "vspmp-voc-term-mc-stats",
                            cVSPMP_VOC_TERM_MC_STATS_CMD_USAGE,
                            cVSPMP_VOC_TERM_MC_STATS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnVspmpVocTermMcInfoCmd,
                            "vspmp-voc-term-mc-info",
                            cVSPMP_VOC_TERM_MC_INFO_CMD_USAGE,
                            cVSPMP_VOC_TERM_MC_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnVspmpVocTermFaxStatsCmd,
                            "vspmp-voc-term-fax-stats",
                            cVSPMP_VOC_TERM_FAX_STATS_CMD_USAGE,
                            cVSPMP_VOC_TERM_FAX_STATS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnVspmpVocTermEcStatsCmd,
                            "vspmp-voc-term-ec-stats",
                            cVSPMP_VOC_TERM_EC_STATS_CMD_USAGE,
                            cVSPMP_VOC_TERM_EC_STATS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnVspmpVocTermEcInfoCmd,
                            "vspmp-voc-term-ec-info",
                            cVSPMP_VOC_TERM_EC_INFO_CMD_USAGE,
                            cVSPMP_VOC_TERM_EC_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnVspmpVocTermDsdStatsCmd,
                            "vspmp-voc-term-dsd-stats",
                            cVSPMP_VOC_TERM_DSD_STATS_CMD_USAGE,
                            cVSPMP_VOC_TERM_DSD_STATS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnVspmpVocTermInfoCmd,
                            "vspmp-voc-term-info",
                            cVSPMP_VOC_TERM_INFO_CMD_USAGE,
                            cVSPMP_VOC_TERM_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnVspmpVocModuleVqeProfileInfoCmd,
                            "vspmp-voc-module-vqe-profile-info",
                            cVSPMP_VOC_MODULE_VQE_PROFILE_INFO_CMD_USAGE,
                            cVSPMP_VOC_MODULE_VQE_PROFILE_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnVspmpVocModuleMcProfileInfoCmd,
                            "vspmp-voc-module-mc-profile-info",
                            cVSPMP_VOC_MODULE_MC_PROFILE_INFO_CMD_USAGE,
                            cVSPMP_VOC_MODULE_MC_PROFILE_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnVspmpVocModuleEcProfileInfoCmd,
                            "vspmp-voc-module-ec-profile-info",
                            cVSPMP_VOC_MODULE_EC_PROFILE_INFO_CMD_USAGE,
                            cVSPMP_VOC_MODULE_EC_PROFILE_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnVspmpVocModuleConfigInfoCmd,
                            "vspmp-voc-module-config-info",
                            cVSPMP_VOC_MODULE_CONFIG_INFO_CMD_USAGE,
                            cVSPMP_VOC_MODULE_CONFIG_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE) ||
        !OctShellAddCommand(f_shell,
                            OnVspmpVocConfParticipantInfoCmd,
                            "vspmp-voc-conf-participant-info",
                            cVSPMP_VOC_CONF_PARTICIPANT_INFO_CMD_USAGE,
                            cVSPMP_VOC_CONF_PARTICIPANT_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_1 | cOCT_SHELL_PARAM_MASK_2) ||
        !OctShellAddCommand(f_shell,
                            OnVspmpVocConfInfoCmd,
                            "vspmp-voc-conf-info",
                            cVSPMP_VOC_CONF_INFO_CMD_USAGE,
                            cVSPMP_VOC_CONF_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1))
    {
        /* An error has occurred. */
        return 0;
    }

    return 1;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: vspmp_vid_api_cmd_handlers.c

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description:

    Vocallo Scheduled Process Media Processor (VSPMP) Video API command handlers.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 36823 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/***************************  INCLUDE FILES  *********************************/

#include <stdlib.h>

/* Vocallo samples' common header files */
#include "octvocsamples_pkt_api_session.h"
#include "octvocsamples_string_utils.h"
#include "octvocsamples_vspmp_vid_api_stats.h"

/* Console application's header files */
#include "vspmp_vid_api_cmd_handlers.h"

/***************************  DEFINES  ***************************************/

/*
 * Command usage and help strings.
 */
#define cVSPMP_VID_GRAPHIC_INFO_CMD_USAGE        "vspmp-vid-graphic-info [ hVidGraphic ]"
#define cVSPMP_VID_GRAPHIC_INFO_CMD_HELP         "Prints the information of a video graphic."
#define cVSPMP_VID_LAYER_INFO_CMD_USAGE          "vspmp-vid-layer-info hVidMixer [ layerId ]"
#define cVSPMP_VID_LAYER_INFO_CMD_HELP           "Prints the information of a video layer."
#define cVSPMP_VID_MIXER_INFO_CMD_USAGE          "vspmp-vid-mixer-info [ hVidMixer ]"
#define cVSPMP_VID_MIXER_INFO_CMD_HELP           "Prints the information of a video mixer."
#define cVSPMP_VID_MIXER_STATS_CMD_USAGE         "vspmp-vid-mixer-stats [ hVidMixer ]"
#define cVSPMP_VID_MIXER_STATS_CMD_HELP          "Prints the statistics of a video mixer."
#define cVSPMP_VID_MODULE_CONFIG_INFO_CMD_USAGE  "vspmp-vid-module-config-info"
#define cVSPMP_VID_MODULE_CONFIG_INFO_CMD_HELP   "Prints the current VSPMP-VID API configuration parameters."
#define cVSPMP_VID_RX_TERM_INFO_CMD_USAGE        "vspmp-vid-rx-term-info [ hVidTerm ]"
#define cVSPMP_VID_RX_TERM_INFO_CMD_HELP         "Prints the information of a video Rx termination."
#define cVSPMP_VID_RX_TERM_STATS_CMD_USAGE       "vspmp-vid-rx-term-stats [ hVidTerm ]"
#define cVSPMP_VID_RX_TERM_STATS_CMD_HELP        "Prints the statistics of a video Rx termination."
#define cVSPMP_VID_TX_TERM_INFO_CMD_USAGE        "vspmp-vid-tx-term-info [ hVidTerm ]"
#define cVSPMP_VID_TX_TERM_INFO_CMD_HELP         "Prints the information of a video Tx termination."
#define cVSPMP_VID_TX_TERM_STATS_CMD_USAGE       "vspmp-vid-tx-term-stats [ hVidTerm ]"
#define cVSPMP_VID_TX_TERM_STATS_CMD_HELP        "Prints the statistics of a video Tx termination."

/***************************  PRIVATE FUNCTIONS  *****************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnVspmpVidGraphicInfoCmd

Description:    "vspmp-vid-graphic-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnVspmpVidGraphicInfoCmd(tOCT_SHELL_OBJ f_shell,
                                    char           *f_papszToken[],
                                    tOCT_UINT32    f_ulTokens,
                                    void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hVidGraphic;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hVidGraphic, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintVidGraphicInfo(pPktApiInfo->pPktApiSess,
                                                    &hVidGraphic,
                                                    &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintVidGraphicInfo() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnVspmpVidLayerInfoCmd

Description:    "vspmp-vid-layer-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnVspmpVidLayerInfoCmd(tOCT_SHELL_OBJ f_shell,
                                  char           *f_papszToken[],
                                  tOCT_UINT32    f_ulTokens,
                                  void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hVidMixer;
    tOCT_UINT32                  ulLayerId;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    OctVocStr2Handle(&hVidMixer, f_papszToken[1]);
    if (3 == f_ulTokens)
    {
        ulLayerId = strtol(f_papszToken[2], NULL, 16);
        ulGetMode  = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintVidLayerInfo(pPktApiInfo->pPktApiSess,
                                                  &hVidMixer,
                                                  &ulLayerId,
                                                  &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintVidLayerInfo() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnVspmpVidMixerInfoCmd

Description:    "vspmp-vid-mixer-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnVspmpVidMixerInfoCmd(tOCT_SHELL_OBJ f_shell,
                                  char           *f_papszToken[],
                                  tOCT_UINT32    f_ulTokens,
                                  void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hVidMixer;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hVidMixer, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintVidMixerInfo(pPktApiInfo->pPktApiSess,
                                                  &hVidMixer,
                                                  &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintVidMixerInfo() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnVspmpVidMixerStatsCmd

Description:    "vspmp-vid-mixer-stats" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnVspmpVidMixerStatsCmd(tOCT_SHELL_OBJ f_shell,
                                   char           *f_papszToken[],
                                   tOCT_UINT32    f_ulTokens,
                                   void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hVidMixer;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hVidMixer, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintVidMixerStats(pPktApiInfo->pPktApiSess,
                                                   &hVidMixer,
                                                   &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintVidMixerStats() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnVspmpVidModuleConfigInfoCmd

Description:    "vspmp-vid-module-config-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnVspmpVidModuleConfigInfoCmd(tOCT_SHELL_OBJ f_shell,
                                         char           *f_papszToken[],
                                         tOCT_UINT32    f_ulTokens,
                                         void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                  ulResult;

    /* Unreferenced parameters. */
    (void)f_papszToken;
    (void)f_ulTokens;

    ulResult = OctVocSamplesPrintModuleVidConfigInfo(pPktApiInfo->pPktApiSess);
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintModuleVidConfigInfo() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnVspmpVidRxTermInfoCmd

Description:    "vspmp-vid-rx-term-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnVspmpVidRxTermInfoCmd(tOCT_SHELL_OBJ f_shell,
                                   char           *f_papszToken[],
                                   tOCT_UINT32    f_ulTokens,
                                   void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hVidTerm;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hVidTerm, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintVidRxTermInfo(pPktApiInfo->pPktApiSess,
                                                   &hVidTerm,
                                                   &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintVidRxTermInfo() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnVspmpVidRxTermStatsCmd

Description:    "vspmp-vid-rx-term-stats" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnVspmpVidRxTermStatsCmd(tOCT_SHELL_OBJ f_shell,
                                    char           *f_papszToken[],
                                    tOCT_UINT32    f_ulTokens,
                                    void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hVidTerm;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hVidTerm, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintVidRxTermStats(pPktApiInfo->pPktApiSess,
                                                    &hVidTerm,
                                                    &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintVidRxTermStats() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnVspmpVidTxTermInfoCmd

Description:    "vspmp-vid-tx-term-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnVspmpVidTxTermInfoCmd(tOCT_SHELL_OBJ f_shell,
                                   char           *f_papszToken[],
                                   tOCT_UINT32    f_ulTokens,
                                   void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hVidTerm;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hVidTerm, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintVidTxTermInfo(pPktApiInfo->pPktApiSess,
                                                   &hVidTerm,
                                                   &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintVidTxTermInfo() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnVspmpVidTxTermStatsCmd

Description:    "vspmp-vid-tx-term-stats" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnVspmpVidTxTermStatsCmd(tOCT_SHELL_OBJ f_shell,
                                    char           *f_papszToken[],
                                    tOCT_UINT32    f_ulTokens,
                                    void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hVidTerm;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hVidTerm, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintVidTxTermStats(pPktApiInfo->pPktApiSess,
                                                    &hVidTerm,
                                                    &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintVidTxTermStats() failed, rc = 0x%08x\n", ulResult);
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

Function:       ShellAddVspmpVidApiCommands

Description:    Add the Scheduled Process Media Processor (VSPMP) Video API
                commands to the command-line interpreter.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int ShellAddVspmpVidApiCommands(tOCT_SHELL_OBJ f_shell)
{
    if (!OctShellAddCommand(f_shell,
                            OnVspmpVidTxTermStatsCmd,
                            "vspmp-vid-tx-term-stats",
                            cVSPMP_VID_TX_TERM_STATS_CMD_USAGE,
                            cVSPMP_VID_TX_TERM_STATS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnVspmpVidTxTermInfoCmd,
                            "vspmp-vid-tx-term-info",
                            cVSPMP_VID_TX_TERM_INFO_CMD_USAGE,
                            cVSPMP_VID_TX_TERM_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnVspmpVidRxTermStatsCmd,
                            "vspmp-vid-rx-term-stats",
                            cVSPMP_VID_RX_TERM_STATS_CMD_USAGE,
                            cVSPMP_VID_RX_TERM_STATS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnVspmpVidRxTermInfoCmd,
                            "vspmp-vid-rx-term-info",
                            cVSPMP_VID_RX_TERM_INFO_CMD_USAGE,
                            cVSPMP_VID_RX_TERM_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnVspmpVidModuleConfigInfoCmd,
                            "vspmp-vid-module-config-info",
                            cVSPMP_VID_MODULE_CONFIG_INFO_CMD_USAGE,
                            cVSPMP_VID_MODULE_CONFIG_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE) ||
        !OctShellAddCommand(f_shell,
                            OnVspmpVidMixerStatsCmd,
                            "vspmp-vid-mixer-stats",
                            cVSPMP_VID_MIXER_STATS_CMD_USAGE,
                            cVSPMP_VID_MIXER_STATS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnVspmpVidMixerInfoCmd,
                            "vspmp-vid-mixer-info",
                            cVSPMP_VID_MIXER_INFO_CMD_USAGE,
                            cVSPMP_VID_MIXER_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnVspmpVidLayerInfoCmd,
                            "vspmp-vid-layer-info",
                            cVSPMP_VID_LAYER_INFO_CMD_USAGE,
                            cVSPMP_VID_LAYER_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_1 | cOCT_SHELL_PARAM_MASK_2) ||
        !OctShellAddCommand(f_shell,
                            OnVspmpVidGraphicInfoCmd,
                            "vspmp-vid-graphic-info",
                            cVSPMP_VID_GRAPHIC_INFO_CMD_USAGE,
                            cVSPMP_VID_GRAPHIC_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1))
    {
        /* An error has occurred. */
        return 0;
    }

    return 1;
}


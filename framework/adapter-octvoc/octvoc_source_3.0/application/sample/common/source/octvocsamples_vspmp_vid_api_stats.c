/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: octvocsamples_vspmp_vid_api_stats.c

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

    Vocallo Scheduled Process Media Processor (VSPMP) Video API statistics.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 38249 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/***************************  INCLUDE FILES  *********************************/

#include <stdio.h>

/* Vocallo API header files */
#include "vocallo/pkt_api/octvc1_pkt_api.h"
#include "vocallo/pkt_api/octvc1_pkt_api_default.h"
#include "vocallo/vspmp_vid/octvc1_vspmp_vid_api.h"
#include "vocallo/vspmp_vid/octvc1_vspmp_vid_api_swap.h"
#include "vocallo/vspmp_vid/octvc1_vspmp_vid_default.h"

/* Vocallo samples' common header files */
#include "octvocsamples_hexdump.h"
#include "octvocsamples_vspmp_vid_api_stats.h"

/***************************  PUBLIC FUNCTIONS  ******************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintModuleVidConfigInfo

Description:    Prints the current VSPMP-VID API configuration parameters.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VID_MSG_GET_CONFIG_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintModuleVidConfigInfo(tPOCTVC1_PKT_API_SESS f_pPktApiSess)
{
    tOCTVC1_VSPMP_VID_MSG_MODULE_GET_CONFIG_CMD ModuleGetConfigCmd;
    tOCTVC1_VSPMP_VID_MSG_MODULE_GET_CONFIG_RSP ModuleGetConfigRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS           CmdExecuteParms;
    tOCT_UINT32                                 ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VID_MSG_MODULE_GET_CONFIG_CMD_DEF(&ModuleGetConfigCmd);
    mOCTVC1_VSPMP_VID_MSG_MODULE_GET_CONFIG_CMD_SWAP(&ModuleGetConfigCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &ModuleGetConfigCmd;
    CmdExecuteParms.pRsp           = &ModuleGetConfigRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(ModuleGetConfigRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_VSPMP_VID_MSG_MODULE_GET_CONFIG_RSP_SWAP(&ModuleGetConfigRsp);

    /*
     * Print the information.
     */
    printf("+-- MODULE CONFIGURATION INFORMATION -----------------------------------------\n");
    printf("| MaxNumVideoRxQcif            : %u\n", ModuleGetConfigRsp.ulMaxNumVideoRxQcif);
    printf("| MaxNumVideoRxCif             : %u\n", ModuleGetConfigRsp.ulMaxNumVideoRxCif);
    printf("| MaxNumVideoRxSd              : %u\n", ModuleGetConfigRsp.ulMaxNumVideoRxSd);
    printf("| MaxNumVideoRx720p            : %u\n", ModuleGetConfigRsp.ulMaxNumVideoRx720p);
    printf("| MaxNumVideoRx1080p           : %u\n", ModuleGetConfigRsp.ulMaxNumVideoRx1080p);
    printf("| ulMaxNumVideoBufferQcif      : %u\n", ModuleGetConfigRsp.ulMaxNumVideoBufferQcif);
    printf("| ulMaxNumVideoBufferCif       : %u\n", ModuleGetConfigRsp.ulMaxNumVideoBufferCif);
    printf("| ulMaxNumVideoBufferSd        : %u\n", ModuleGetConfigRsp.ulMaxNumVideoBufferSd);
    printf("| ulMaxNumVideoBuffer720p      : %u\n", ModuleGetConfigRsp.ulMaxNumVideoBuffer720p);
    printf("| ulMaxNumVideoBuffer1080p     : %u\n", ModuleGetConfigRsp.ulMaxNumVideoBuffer1080p);
    printf("| VideoRxQcifFifoSizeInOwords  : %u\n", ModuleGetConfigRsp.ulVideoRxQcifFifoSizeInOwords);
    printf("| VideoRxCifFifoSizeInOwords   : %u\n", ModuleGetConfigRsp.ulVideoRxCifFifoSizeInOwords);
    printf("| VideoRxSdFifoSizeInOwords    : %u\n", ModuleGetConfigRsp.ulVideoRxSdFifoSizeInOwords);
    printf("| VideoRx720pFifoSizeInOwords  : %u\n", ModuleGetConfigRsp.ulVideoRx720pFifoSizeInOwords);
    printf("| VideoRx1080pFifoSizeInOwords : %u\n", ModuleGetConfigRsp.ulVideoRx1080pFifoSizeInOwords);
    printf("\n");

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVidGraphicInfo

Description:    Prints the information of a video graphic.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VID_MSG_GRAPHIC_INFO_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVidGraphicInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                             tOCTVC1_HANDLE             *f_phVidGraphic,
                                             tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_VSPMP_VID_MSG_GRAPHIC_INFO_CMD GraphicInfoCmd;
    tOCTVC1_VSPMP_VID_MSG_GRAPHIC_INFO_RSP GraphicInfoRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS      CmdExecuteParms;
    tOCT_UINT32                            ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VID_MSG_GRAPHIC_INFO_CMD_DEF(&GraphicInfoCmd);
    GraphicInfoCmd.ObjectGet.hObject   = *f_phVidGraphic;
    GraphicInfoCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_VSPMP_VID_MSG_GRAPHIC_INFO_CMD_SWAP(&GraphicInfoCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &GraphicInfoCmd;
    CmdExecuteParms.pRsp           = &GraphicInfoRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(GraphicInfoRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_VSPMP_VID_MSG_GRAPHIC_INFO_RSP_SWAP(&GraphicInfoRsp);

    /*
     * Print the information.
     */
    printf("+-- VID GRAPHIC INFORMATION (%08x-%08x-%08x) -----------------\n",
            GraphicInfoRsp.ObjectGet.hObject.aulHandle[0],
            GraphicInfoRsp.ObjectGet.hObject.aulHandle[1],
            GraphicInfoRsp.ObjectGet.hObject.aulHandle[2]);
    printf("| UserId : 0x%08x\n", GraphicInfoRsp.ulUserId);
    printf("| Width  : %u\n", GraphicInfoRsp.ulWidth);
    printf("| Height : %u\n", GraphicInfoRsp.ulHeight);
    printf("\n");

    *f_phVidGraphic = GraphicInfoRsp.ObjectGet.hObject;
    *f_pulGetMode   = GraphicInfoRsp.ObjectGet.ulGetMode;
    
    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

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
                                           tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_LAYER_CMD MixerInfoLayerCmd;
    tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_LAYER_RSP MixerInfoLayerRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS          CmdExecuteParms;
    tOCT_UINT32                                ulResult;
    tOCT_UINT32                                i;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VID_MSG_MIXER_INFO_LAYER_CMD_DEF(&MixerInfoLayerCmd);
    MixerInfoLayerCmd.SubObjectIdGet.hObject       = *f_hVidMixer;
    MixerInfoLayerCmd.SubObjectIdGet.ulSubObjectId = *f_pulLayerId;
    MixerInfoLayerCmd.SubObjectIdGet.ulGetMode     = *f_pulGetMode;
    mOCTVC1_VSPMP_VID_MSG_MIXER_INFO_LAYER_CMD_SWAP(&MixerInfoLayerCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms)
    CmdExecuteParms.pCmd           = &MixerInfoLayerCmd;
    CmdExecuteParms.pRsp           = &MixerInfoLayerRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(MixerInfoLayerRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }
    
    /*
     * Swap the command response.
     */
    mOCTVC1_VSPMP_VID_MSG_MIXER_INFO_LAYER_RSP_SWAP(&MixerInfoLayerRsp);

    /*
     * Print the information.
     */
    printf("+-- VID LAYER INFORMATION (%08x-%08x-%08x/%08x) --------------\n",
            MixerInfoLayerRsp.SubObjectIdGet.hObject.aulHandle[0],
            MixerInfoLayerRsp.SubObjectIdGet.hObject.aulHandle[1],
            MixerInfoLayerRsp.SubObjectIdGet.hObject.aulHandle[2],
            MixerInfoLayerRsp.SubObjectIdGet.ulSubObjectId);
    printf("| Layer Configuration\n");
    printf("|  Color\n");
    printf("|   ColorSpaceType     : %u\n", MixerInfoLayerRsp.LayerConfig.Color.ulColorSpaceType);
    printf("|   Comp1              : %u\n", MixerInfoLayerRsp.LayerConfig.Color.ulComp1);
    printf("|   Comp2              : %u\n", MixerInfoLayerRsp.LayerConfig.Color.ulComp2);
    printf("|   Comp3              : %u\n", MixerInfoLayerRsp.LayerConfig.Color.ulComp3);
    printf("|  Input               : %08x-%08x-%08x\n",
            MixerInfoLayerRsp.LayerConfig.hInput.aulHandle[0],
            MixerInfoLayerRsp.LayerConfig.hInput.aulHandle[1],
            MixerInfoLayerRsp.LayerConfig.hInput.aulHandle[2]);
    printf("|  DestWidth           : %u\n", MixerInfoLayerRsp.LayerConfig.ulDestWidth);
    printf("|  DestHeight          : %u\n", MixerInfoLayerRsp.LayerConfig.ulDestHeight);
    printf("|  DestTopLeftPosX     : %d\n", MixerInfoLayerRsp.LayerConfig.lDestTopLeftPosX);
    printf("|  DestTopLeftPosY     : %d\n", MixerInfoLayerRsp.LayerConfig.lDestTopLeftPosY);
    printf("|  LayerOpacity        : %u\n", MixerInfoLayerRsp.LayerConfig.ulLayerOpacity);
    printf("|  DisplayLayerFlag    : %u\n", MixerInfoLayerRsp.LayerConfig.ulDisplayLayerFlag);
    printf("|  Effect Configuration\n");
    for (i = 0; i < cOCTVC1_VSPMP_VID_MAX_NUM_EFFECTS; i++)
    {
        printf("|   Effect %u\n", i);
        printf("|    EffectType        : %u\n", MixerInfoLayerRsp.LayerConfig.aEffectConfig[i].ulEffectType);
        printf("|    EffectEnabledFlag : %u\n", MixerInfoLayerRsp.LayerConfig.aEffectConfig[i].ulEffectEnabledFlag);
        switch (MixerInfoLayerRsp.LayerConfig.aEffectConfig[i].ulEffectType)
        {
            case cOCTVC1_VSPMP_VID_EFFECT_TYPE_ENUM_LUMA_KEYER:
                printf("|    Luma Keyer Configuration\n");
                printf("|     LumaKeyThreshold : %u\n",
                        MixerInfoLayerRsp.LayerConfig.aEffectConfig[i].EffectSpecificConfig.EffectLumaKeyerConfig.ulLumaKeyThreshold);
                printf("|     LumaKeyCutoff    : %u\n",
                        MixerInfoLayerRsp.LayerConfig.aEffectConfig[i].EffectSpecificConfig.EffectLumaKeyerConfig.ulLumaKeyCutoff);
                break;
            case cOCTVC1_VSPMP_VID_EFFECT_TYPE_ENUM_RESIZER:
                break;
        }
    }
    printf("\n");

    *f_pulLayerId = MixerInfoLayerRsp.SubObjectIdGet.ulSubObjectId;
    *f_pulGetMode = MixerInfoLayerRsp.SubObjectIdGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVidMixerInfo

Description:    Prints the information of a video mixer.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VID_MSG_MIXER_INFO_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVidMixerInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                           tOCTVC1_HANDLE             *f_phVidMixer,
                                           tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_CMD MixerInfoCmd;
    tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_RSP MixerInfoRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
    tOCT_UINT32                          ulResult;
    tOCT_UINT32                          i;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VID_MSG_MIXER_INFO_CMD_DEF(&MixerInfoCmd);
    MixerInfoCmd.ObjectGet.hObject   = *f_phVidMixer;
    MixerInfoCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_VSPMP_VID_MSG_MIXER_INFO_CMD_SWAP(&MixerInfoCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &MixerInfoCmd;
    CmdExecuteParms.pRsp           = &MixerInfoRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(MixerInfoRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_VSPMP_VID_MSG_MIXER_INFO_RSP_SWAP(&MixerInfoRsp);

    /*
     * Print the information.
     */
    printf("+-- VID MIXER INFORMATION (%08x-%08x-%08x) -------------------\n",
            MixerInfoRsp.ObjectGet.hObject.aulHandle[0],
            MixerInfoRsp.ObjectGet.hObject.aulHandle[1],
            MixerInfoRsp.ObjectGet.hObject.aulHandle[2]);
    printf("| VspMgrProcess           : 0x%08x\n", MixerInfoRsp.hVspMgrProcess);
    printf("| EventMask               : 0x%08x\n", MixerInfoRsp.ulEventMask);
    printf("| DebugFwdEventMask       : 0x%08x\n", MixerInfoRsp.ulDebugFwdEventMask);
    printf("| UserEventId             : %u\n", MixerInfoRsp.ulUserEventId);
    printf("| Output Connection Information\n");
    for (i = 0; i < cOCTVC1_VSPMP_VID_MAX_NUM_OUTGOING_CONNECTIONS; i++)
    {
        printf("|  ConnectionState        : %u\n", MixerInfoRsp.aOutputConnInfo[i].ulConnectionState);
        printf("|  ConnectedObj           : %08x-%08x-%08x\n",
                MixerInfoRsp.aOutputConnInfo[i].hConnectedObj.aulHandle[0],
                MixerInfoRsp.aOutputConnInfo[i].hConnectedObj.aulHandle[1],
                MixerInfoRsp.aOutputConnInfo[i].hConnectedObj.aulHandle[2]);
    }
    printf("| OutputWidth             : %u\n", MixerInfoRsp.ulOutputWidth);
    printf("| OutputHeight            : %u\n", MixerInfoRsp.ulOutputHeight);
    printf("| FrameRateSyncMask       : %u\n", MixerInfoRsp.ulFrameRateSyncMask);
    printf("| Background Layer Configuration\n");
    printf("|  Color\n");
    printf("|   ColorSpaceType        : %u\n", MixerInfoRsp.BgLayerConfig.Color.ulColorSpaceType);
    printf("|   Comp1                 : %u\n", MixerInfoRsp.BgLayerConfig.Color.ulComp1);
    printf("|   Comp2                 : %u\n", MixerInfoRsp.BgLayerConfig.Color.ulComp2);
    printf("|   Comp3                 : %u\n", MixerInfoRsp.BgLayerConfig.Color.ulComp3);
    printf("|  Input                  : %08x-%08x-%08x\n",
            MixerInfoRsp.BgLayerConfig.hInput.aulHandle[0],
            MixerInfoRsp.BgLayerConfig.hInput.aulHandle[1],
            MixerInfoRsp.BgLayerConfig.hInput.aulHandle[2]);
    printf("|  Effect Configuration\n");
    for (i = 0; i < cOCTVC1_VSPMP_VID_MAX_NUM_EFFECTS; i++)
    {
        printf("|   Effect %u\n", i);
        printf("|    EffectType           : %u\n", MixerInfoRsp.BgLayerConfig.aEffectConfig[i].ulEffectType);
        printf("|    EffectEnabledFlag    : %u\n", MixerInfoRsp.BgLayerConfig.aEffectConfig[i].ulEffectEnabledFlag);
        switch (MixerInfoRsp.BgLayerConfig.aEffectConfig[i].ulEffectType)
        {
            case cOCTVC1_VSPMP_VID_EFFECT_TYPE_ENUM_LUMA_KEYER:
                printf("|    Luma Keyer Configuration\n");
                printf("|     LumaKeyThreshold    : %u\n",
                        MixerInfoRsp.BgLayerConfig.aEffectConfig[i].EffectSpecificConfig.EffectLumaKeyerConfig.ulLumaKeyThreshold);
                printf("|     LumaKeyCutoff       : %u\n",
                        MixerInfoRsp.BgLayerConfig.aEffectConfig[i].EffectSpecificConfig.EffectLumaKeyerConfig.ulLumaKeyCutoff);
                break;
            case cOCTVC1_VSPMP_VID_EFFECT_TYPE_ENUM_RESIZER:
                break;
        }
    }
    printf("| Display Order\n");
    for (i = 0; i < cOCTVC1_VSPMP_VID_MAX_NUM_FG_LAYERS; i++);
    {
        printf("|  [%02u]                 : 0x%08x\n", i, MixerInfoRsp.aulDisplayOrder[i]);
    }
    printf("\n");

    *f_phVidMixer = MixerInfoRsp.ObjectGet.hObject;
    *f_pulGetMode = MixerInfoRsp.ObjectGet.ulGetMode;
    
    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVidMixerStats

Description:    Prints the statistics of a video mixer.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VID_MSG_MIXER_STATS_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVidMixerStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                            tOCTVC1_HANDLE             *f_phVidMixer,
                                            tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_VSPMP_VID_MSG_MIXER_STATS_CMD MixerStatsCmd;
    tOCTVC1_VSPMP_VID_MSG_MIXER_STATS_RSP MixerStatsRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS     CmdExecuteParms;
    tOCT_UINT32                           ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VID_MSG_MIXER_STATS_CMD_DEF(&MixerStatsCmd);
    MixerStatsCmd.ObjectGet.hObject   = *f_phVidMixer;
    MixerStatsCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_VSPMP_VID_MSG_MIXER_STATS_CMD_SWAP(&MixerStatsCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &MixerStatsCmd;
    CmdExecuteParms.pRsp           = &MixerStatsRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(MixerStatsRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_VSPMP_VID_MSG_MIXER_STATS_RSP_SWAP(&MixerStatsRsp);

    /*
     * Print the statistics.
     */
    printf("+-- VID MIXER STATISTICS (%08x-%08x-%08x) --------------------\n",
            MixerStatsRsp.ObjectGet.hObject.aulHandle[0],
            MixerStatsRsp.ObjectGet.hObject.aulHandle[1],
            MixerStatsRsp.ObjectGet.hObject.aulHandle[2]);
    printf("| OutFrameCnt                       : %u\n", MixerStatsRsp.ulOutFrameCnt);
    printf("| FrameProcessingDurationUs         : %u\n", MixerStatsRsp.ulFrameProcessingDurationUs);
    printf("| MaxFrameProcessingDurationUs      : %u\n", MixerStatsRsp.ulMaxFrameProcessingDurationUs);
    printf("| MaxConsecutiveNonRealTimeFrame    : %u\n", MixerStatsRsp.ulMaxConsecutiveNonRealTimeFrame);
    printf("| NonRealTimeFrameCnt               : %u\n", MixerStatsRsp.ulNonRealTimeFrameCnt);
    printf("| AccExceedingDelayMs               : %u\n", MixerStatsRsp.ulAccExceedingDelayMs);
    printf("| MaxAccExceedingDelayMs            : %u\n", MixerStatsRsp.ulMaxAccExceedingDelayMs);
    printf("| LastProcStartTimestamp            : %u\n", MixerStatsRsp.ulLastProcStartTimestamp);
    printf("\n");

    *f_phVidMixer = MixerStatsRsp.ObjectGet.hObject;
    *f_pulGetMode = MixerStatsRsp.ObjectGet.ulGetMode;
    
    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVidRxTermInfo

Description:    Prints the information of a video Rx termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVidRxTermInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                            tOCTVC1_HANDLE             *f_phVidTerm,
                                            tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_CMD RxTermInfoCmd;
    tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_RSP RxTermInfoRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS      CmdExecuteParms;
    tOCT_UINT32                            ulResult;
    tOCT_UINT32                            i;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_CMD_DEF(&RxTermInfoCmd);
    RxTermInfoCmd.ObjectGet.hObject   = *f_phVidTerm;
    RxTermInfoCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_CMD_SWAP(&RxTermInfoCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &RxTermInfoCmd;
    CmdExecuteParms.pRsp           = &RxTermInfoRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(RxTermInfoRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_RSP_SWAP(&RxTermInfoRsp);

    /*
     * Print the information.
     */
    printf("+-- VID RX TERM INFORMATION (%08x-%08x-%08x) -----------------\n",
            RxTermInfoRsp.ObjectGet.hObject.aulHandle[0],
            RxTermInfoRsp.ObjectGet.hObject.aulHandle[1],
            RxTermInfoRsp.ObjectGet.hObject.aulHandle[2]);
    printf("| FifoId                              : 0x%08x\n", RxTermInfoRsp.ulFifoId);
    printf("| VspMgrProcess                       : 0x%08x\n", RxTermInfoRsp.hVspMgrProcess);
    printf("| GroupTerm                           : %08x-%08x-%08x\n",
            RxTermInfoRsp.hGroupTerm.aulHandle[0],
            RxTermInfoRsp.hGroupTerm.aulHandle[1],
            RxTermInfoRsp.hGroupTerm.aulHandle[2]);
    printf("| UserEventId                         : %u\n", RxTermInfoRsp.ulUserEventId);
    printf("| EventMask                           : 0x%08x\n", RxTermInfoRsp.ulEventMask);
    printf("| DebugFwdEventMask                   : 0x%08x\n", RxTermInfoRsp.ulDebugFwdEventMask);
    printf("| ProcessingMode                      : %u\n", RxTermInfoRsp.ulProcessingMode);
    printf("| Connection Information\n");
    for (i = 0; i < cOCTVC1_VSPMP_VID_MAX_NUM_OUTGOING_CONNECTIONS; i++)
    {
        printf("|  ConnectionState                    : %u\n", RxTermInfoRsp.aConnInfo[i].ulConnectionState);
        printf("|  ConnectedObj                       : %08x-%08x-%08x\n",
                RxTermInfoRsp.aConnInfo[i].hConnectedObj.aulHandle[0],
                RxTermInfoRsp.aConnInfo[i].hConnectedObj.aulHandle[1],
                RxTermInfoRsp.aConnInfo[i].hConnectedObj.aulHandle[2]);
    }
    printf("| Jitter Buffer Configuration\n");
    printf("|  JitterMode                         : %u\n", RxTermInfoRsp.JitterBufferConfig.ulJitterMode);
    printf("|  InitialDelayInMs                   : %u ms\n", RxTermInfoRsp.JitterBufferConfig.ulInitialDelayInMs);
    printf("|  AdaptiveJitterMinDelayInMs         : %u ms\n", RxTermInfoRsp.JitterBufferConfig.ulAdaptiveJitterMinDelayInMs);
    printf("|  StaticJitterOverrunBoundaryInMs    : %u ms\n", RxTermInfoRsp.JitterBufferConfig.ulStaticJitterOverrunBoundaryInMs);
    printf("|  StaticJitterUnderrunBoundaryInMs   : %u ms\n", RxTermInfoRsp.JitterBufferConfig.ulStaticJitterUnderrunBoundaryInMs);
    printf("|  StaticJitterUnderrunAdjustmentInMs : %u ms\n", RxTermInfoRsp.JitterBufferConfig.ulStaticJitterUnderrunAdjustmentInMs);
    printf("| Decoder Configuration\n");
    printf("|  InputFramesPerSecond2x             : %u\n", RxTermInfoRsp.DecoderConfig.ulInputFramesPerSecond2x);
    printf("|  InputWidth                         : %u\n", RxTermInfoRsp.DecoderConfig.ulInputWidth);
    printf("|  InputHeight                        : %u\n", RxTermInfoRsp.DecoderConfig.ulInputHeight);
    printf("|  MediaCoderType                     : %u\n", RxTermInfoRsp.DecoderConfig.ulMediaCoderType);
    switch (RxTermInfoRsp.DecoderConfig.ulMediaCoderType)
    {
        case cOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM_MPEG4:
            printf("| MPEG-4 Decoder Configuration\n");
            printf("|  UseDataPartitionedFlag                : %u\n",
                    RxTermInfoRsp.DecoderConfig.DecoderSpecificConfig.Mpeg4DecoderConfig.ulUseDataPartitionedFlag);
            printf("|  UseReversibleVlcFlag                  : %u\n",
                    RxTermInfoRsp.DecoderConfig.DecoderSpecificConfig.Mpeg4DecoderConfig.ulUseReversibleVlcFlag);
            printf("|  UpdateDecoderWithInputBitstreamHeader : %u\n",
                    RxTermInfoRsp.DecoderConfig.DecoderSpecificConfig.Mpeg4DecoderConfig.ulUpdateDecoderWithInputBitstreamHeader);
            OctVocSamplesHexDump(RxTermInfoRsp.DecoderConfig.DecoderSpecificConfig.Mpeg4DecoderConfig.BitstreamHeader.abyBitstreamHeaderData,
                    RxTermInfoRsp.DecoderConfig.DecoderSpecificConfig.Mpeg4DecoderConfig.BitstreamHeader.ulBitstreamHeaderDataByteSize,
                   "|  BitstreamHeader: ", NULL);
            break;
        case cOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM_RAW:
            printf("| Raw Decoder Configuration\n");
            printf("|  PacketType                         : %u\n",
                    RxTermInfoRsp.DecoderConfig.DecoderSpecificConfig.RawDecoderConfig.ulPacketType);
            break;
        case cOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM_H263:
            printf("| H.263 Decoder Configuration\n");
            printf("|  PacketType                         : %u\n",
                    RxTermInfoRsp.DecoderConfig.DecoderSpecificConfig.H263DecoderConfig.ulPacketType);
            break;
        case cOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM_H264:
            printf("| H.264 Decoder Configuration\n");
            printf("|  MaxNumRefFrm                          : %u\n",
                    RxTermInfoRsp.DecoderConfig.DecoderSpecificConfig.H264DecoderConfig.ulMaxNumRefFrm);
            printf("|  InputBitstreamHeaderFormat            : %u\n",
                    RxTermInfoRsp.DecoderConfig.DecoderSpecificConfig.H264DecoderConfig.ulInputBitstreamHeaderFormat);
            printf("|  OutputBitstreamHeaderFormat           : %u\n",
                    RxTermInfoRsp.DecoderConfig.DecoderSpecificConfig.H264DecoderConfig.ulOutputBitstreamHeaderFormat);
            printf("|  UpdateDecoderWithInputBitstreamHeader : %u\n",
                    RxTermInfoRsp.DecoderConfig.DecoderSpecificConfig.H264DecoderConfig.ulUpdateDecoderWithInputBitstreamHeader);
            OctVocSamplesHexDump(RxTermInfoRsp.DecoderConfig.DecoderSpecificConfig.H264DecoderConfig.BitstreamHeader.abyBitstreamHeaderData,
                    RxTermInfoRsp.DecoderConfig.DecoderSpecificConfig.H264DecoderConfig.BitstreamHeader.ulBitstreamHeaderDataByteSize,
                   "|  BitstreamHeader: ", NULL);
            break;
    };
    printf("\n");

    *f_phVidTerm  = RxTermInfoRsp.ObjectGet.hObject;
    *f_pulGetMode = RxTermInfoRsp.ObjectGet.ulGetMode;
    
    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVidRxTermStats

Description:    Prints the statistics of a video Rx termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VID_MSG_RX_TERM_STATS_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVidRxTermStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                             tOCTVC1_HANDLE             *f_phVidTerm,
                                             tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_VSPMP_VID_MSG_RX_TERM_STATS_CMD RxTermStatsCmd;
    tOCTVC1_VSPMP_VID_MSG_RX_TERM_STATS_RSP RxTermStatsRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS       CmdExecuteParms;
    tOCT_UINT32                             ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VID_MSG_RX_TERM_STATS_CMD_DEF(&RxTermStatsCmd);
    RxTermStatsCmd.ObjectGet.hObject   = *f_phVidTerm;
    RxTermStatsCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_VSPMP_VID_MSG_RX_TERM_STATS_CMD_SWAP(&RxTermStatsCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &RxTermStatsCmd;
    CmdExecuteParms.pRsp           = &RxTermStatsRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(RxTermStatsRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_VSPMP_VID_MSG_RX_TERM_STATS_RSP_SWAP(&RxTermStatsRsp);

    /*
     * Print the statistics.
     */
    printf("+-- VID RX TERM STATISTICS (%08x-%08x-%08x) ------------------\n",
            RxTermStatsRsp.ObjectGet.hObject.aulHandle[0],
            RxTermStatsRsp.ObjectGet.hObject.aulHandle[1],
            RxTermStatsRsp.ObjectGet.hObject.aulHandle[2]);
    printf("| InFrameCnt                        : %u\n", RxTermStatsRsp.ulInFrameCnt);
    printf("| InPacketCnt                       : %u\n", RxTermStatsRsp.ulInPacketCnt);
    printf("| InByteCnt                         : %u\n", RxTermStatsRsp.ulInByteCnt);
    printf("| FrameConcealedCnt                 : %u\n", RxTermStatsRsp.ulFrameConcealedCnt);
    printf("| FrameDropCnt                      : %u\n", RxTermStatsRsp.ulFrameDropCnt);
    printf("| FrameLateCnt                      : %u\n", RxTermStatsRsp.ulFrameLateCnt);
    printf("| PacketLostCnt                     : %u\n", RxTermStatsRsp.ulPacketLostCnt);
    printf("| PacketDropCnt                     : %u\n", RxTermStatsRsp.ulPacketDropCnt);
    printf("| PacketLateCnt                     : %u\n", RxTermStatsRsp.ulPacketLateCnt);
    printf("| ProcessingErrorCnt                : %u\n", RxTermStatsRsp.ulProcessingErrorCnt);
    printf("| LastProcessingError               : %u\n", RxTermStatsRsp.ulLastProcessingError);
    printf("| FifoOverflowCnt                   : %u\n", RxTermStatsRsp.ulFifoOverflowCnt);
    printf("| DestBusyCnt                       : %u\n", RxTermStatsRsp.ulDestBusyCnt);
    printf("| CurrentInputWidth                 : %u\n", RxTermStatsRsp.ulCurrentInputWidth);
    printf("| CurrentInputHeight                : %u\n", RxTermStatsRsp.ulCurrentInputHeight);
    printf("| CurrentInputNumRefFrm             : %u\n", RxTermStatsRsp.ulCurrentInputNumRefFrm);
    printf("| DecoderFrameRate2X                : %u\n", RxTermStatsRsp.ulDecoderFrameRate2X);
    printf("| DecoderBitRate                    : %u\n", RxTermStatsRsp.ulDecoderBitRate);
    printf("| MaxDecoderBitRate                 : %u\n", RxTermStatsRsp.ulMaxDecoderBitRate);
    printf("| FrameProcessingDurationUs         : %u\n", RxTermStatsRsp.ulFrameProcessingDurationUs);
    printf("| MaxFrameProcessingDurationUs      : %u\n", RxTermStatsRsp.ulMaxFrameProcessingDurationUs);
    printf("| MaxConsecutiveNonRealTimeFrame    : %u\n", RxTermStatsRsp.ulMaxConsecutiveNonRealTimeFrame);
    printf("| NonRealTimeFrameCnt               : %u\n", RxTermStatsRsp.ulNonRealTimeFrameCnt);
    printf("| AccExceedingDelayMs               : %u\n", RxTermStatsRsp.ulAccExceedingDelayMs);
    printf("| MaxAccExceedingDelayMs            : %u\n", RxTermStatsRsp.ulMaxAccExceedingDelayMs);
    printf("| LastProcStartTimestamp            : %u\n", RxTermStatsRsp.ulLastProcStartTimestamp);
    printf("| JitterResetCnt                    : %u\n", RxTermStatsRsp.ulJitterResetCnt);
    printf("| JitterCurrentDelay                : %u\n", RxTermStatsRsp.ulJitterCurrentDelay);
    printf("| JitterLevelInPackets              : %u\n", RxTermStatsRsp.ulJitterLevelInPackets);
    printf("| JitterLevelInFrames               : %u\n", RxTermStatsRsp.ulJitterLevelInFrames);
    printf("| JitterLevelInBytes                : %u\n", RxTermStatsRsp.ulJitterLevelInBytes);
    printf("| JitterUnderrunSlipCnt             : %u\n", RxTermStatsRsp.ulJitterUnderrunSlipCnt);
    printf("| JitterOverrunSlipCnt              : %u\n", RxTermStatsRsp.ulJitterOverrunSlipCnt);
    printf("\n");

    *f_phVidTerm  = RxTermStatsRsp.ObjectGet.hObject;
    *f_pulGetMode = RxTermStatsRsp.ObjectGet.ulGetMode;
    
    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVidTxTermInfo

Description:    Prints the information of a video Tx termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VID_MSG_TX_TERM_INFO_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVidTxTermInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                            tOCTVC1_HANDLE             *f_phVidTerm,
                                            tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_VSPMP_VID_MSG_TX_TERM_INFO_CMD TxTermInfoCmd;
    tOCTVC1_VSPMP_VID_MSG_TX_TERM_INFO_RSP TxTermInfoRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS      CmdExecuteParms;
    tOCT_UINT32                            ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VID_MSG_TX_TERM_INFO_CMD_DEF(&TxTermInfoCmd);
    TxTermInfoCmd.ObjectGet.hObject   = *f_phVidTerm;
    TxTermInfoCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_VSPMP_VID_MSG_TX_TERM_INFO_CMD_SWAP(&TxTermInfoCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &TxTermInfoCmd;
    CmdExecuteParms.pRsp           = &TxTermInfoRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(TxTermInfoRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_VSPMP_VID_MSG_TX_TERM_INFO_RSP_SWAP(&TxTermInfoRsp);

    /*
     * Print the information.
     */
    printf("+-- VID TX TERM INFORMATION (%08x-%08x-%08x) -----------------\n",
            TxTermInfoRsp.ObjectGet.hObject.aulHandle[0],
            TxTermInfoRsp.ObjectGet.hObject.aulHandle[1],
            TxTermInfoRsp.ObjectGet.hObject.aulHandle[2]);
    printf("| VspMgrProcess              : 0x%08x\n", TxTermInfoRsp.hVspMgrProcess);
    printf("| GroupTerm                  : %08x-%08x-%08x\n",
            TxTermInfoRsp.hGroupTerm.aulHandle[0],
            TxTermInfoRsp.hGroupTerm.aulHandle[1],
            TxTermInfoRsp.hGroupTerm.aulHandle[2]);
    printf("| DestObj                    : %08x-%08x-%08x\n",
            TxTermInfoRsp.hDestObj.aulHandle[0],
            TxTermInfoRsp.hDestObj.aulHandle[1],
            TxTermInfoRsp.hDestObj.aulHandle[2]);
    printf("| DestObjPort                : %u\n", TxTermInfoRsp.ulDestObjPort);
    printf("| DestObjFifoId              : %u\n", TxTermInfoRsp.ulDestObjFifoId);
    printf("| EventMask                  : 0x%08x\n", TxTermInfoRsp.ulEventMask);
    printf("| DebugFwdEventMask          : 0x%08x\n", TxTermInfoRsp.ulDebugFwdEventMask);
    printf("| UserEventId                : %u\n", TxTermInfoRsp.ulUserEventId);
    printf("| Connection Information\n");
    printf("|  ConnectionState           : %u\n", TxTermInfoRsp.ConnInfo.ulConnectionState);
    printf("|  ConnectedObj              : %08x-%08x-%08x\n",
            TxTermInfoRsp.ConnInfo.hConnectedObj.aulHandle[0],
            TxTermInfoRsp.ConnInfo.hConnectedObj.aulHandle[1],
            TxTermInfoRsp.ConnInfo.hConnectedObj.aulHandle[2]);
    printf("| Encoder Configuration\n");
    printf("|  OutputWidth               : %u\n", TxTermInfoRsp.EncoderConfig.ulOutputWidth);
    printf("|  OutputHeight              : %u\n", TxTermInfoRsp.EncoderConfig.ulOutputHeight);
    printf("|  OutputFramesPerSecond2x   : %u\n", TxTermInfoRsp.EncoderConfig.ulOutputFramesPerSecond2x);    
    printf("|  MaxVideoPacketSizeInBytes : %u\n", TxTermInfoRsp.EncoderConfig.ulMaxVideoPacketSizeInBytes);
    printf("|  EncodingBitRate           : %u\n", TxTermInfoRsp.EncoderConfig.ulEncodingBitRate);
    printf("|  MinQPAllowed              : %u\n", TxTermInfoRsp.EncoderConfig.ulMinQPAllowed);
    printf("|  MaxQPAllowed              : %u\n", TxTermInfoRsp.EncoderConfig.ulMaxQPAllowed);
    printf("|  IntraFrameRefresh         : %u\n", TxTermInfoRsp.EncoderConfig.ulIntraFrameRefresh);
    printf("|  PacketHeaderSize          : %u\n", TxTermInfoRsp.EncoderConfig.ulPacketHeaderSize);
    printf("|  IntraRefreshMode          : %u\n", TxTermInfoRsp.EncoderConfig.ulIntraRefreshMode);
    printf("|  IntraRefreshWithBitstreamConfigHeaderFlag : %u\n", TxTermInfoRsp.EncoderConfig.ulIntraRefreshWithBitstreamConfigHeaderFlag);
    printf("|  MediaCoderType            : %u\n", TxTermInfoRsp.EncoderConfig.ulMediaCoderType);
    switch (TxTermInfoRsp.EncoderConfig.ulMediaCoderType)
    {
        case cOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM_MPEG4:
            printf("| MPEG-4 Encoder Configuration\n");
            printf("|  CodecLevel        : %u\n",
                    TxTermInfoRsp.EncoderConfig.EncoderSpecificConfig.Mpeg4EncoderConfig.ulCodecLevel);
            OctVocSamplesHexDump(TxTermInfoRsp.EncoderConfig.EncoderSpecificConfig.Mpeg4EncoderConfig.BitstreamHeader.abyBitstreamHeaderData,
                    TxTermInfoRsp.EncoderConfig.EncoderSpecificConfig.Mpeg4EncoderConfig.BitstreamHeader.ulBitstreamHeaderDataByteSize,
                   "|  BitstreamHeader: ", NULL);
            break;
        case cOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM_H263:
            printf("| H.263 Encoder Configuration\n");
            printf("|  PacketType        : %u\n",
                    TxTermInfoRsp.EncoderConfig.EncoderSpecificConfig.H263EncoderConfig.ulPacketType);
            break;
        case cOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM_H264:
            printf("| H.264 Encoder Configuration\n");
            printf("|  CodecLevel        : %u\n",
                    TxTermInfoRsp.EncoderConfig.EncoderSpecificConfig.H264EncoderConfig.ulCodecLevel);
            OctVocSamplesHexDump(TxTermInfoRsp.EncoderConfig.EncoderSpecificConfig.H264EncoderConfig.BitstreamHeader.abyBitstreamHeaderData,
                    TxTermInfoRsp.EncoderConfig.EncoderSpecificConfig.H264EncoderConfig.BitstreamHeader.ulBitstreamHeaderDataByteSize,
                   "|  BitstreamHeader: ", NULL);
            break;
    };
    printf("\n");

    *f_phVidTerm  = TxTermInfoRsp.ObjectGet.hObject;
    *f_pulGetMode = TxTermInfoRsp.ObjectGet.ulGetMode;
    
    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVidTxTermStats

Description:    Prints the statistics of a video Tx termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VID_MSG_TX_TERM_STATS_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVidTxTermStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                             tOCTVC1_HANDLE             *f_phVidTerm,
                                             tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_VSPMP_VID_MSG_TX_TERM_STATS_CMD TxTermStatsCmd;
    tOCTVC1_VSPMP_VID_MSG_TX_TERM_STATS_RSP TxTermStatsRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS       CmdExecuteParms;
    tOCT_UINT32                             ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VID_MSG_TX_TERM_STATS_CMD_DEF(&TxTermStatsCmd);
    TxTermStatsCmd.ObjectGet.hObject   = *f_phVidTerm;
    TxTermStatsCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_VSPMP_VID_MSG_TX_TERM_STATS_CMD_SWAP(&TxTermStatsCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &TxTermStatsCmd;
    CmdExecuteParms.pRsp           = &TxTermStatsRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(TxTermStatsRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_VSPMP_VID_MSG_TX_TERM_STATS_RSP_SWAP(&TxTermStatsRsp);

    /*
     * Print the statistics.
     */
    printf("+-- VID TX TERM STATISTICS (%08x-%08x-%08x) ------------------\n",
            TxTermStatsRsp.ObjectGet.hObject.aulHandle[0],
            TxTermStatsRsp.ObjectGet.hObject.aulHandle[1],
            TxTermStatsRsp.ObjectGet.hObject.aulHandle[2]);
    printf("| OutFrameCnt                       : %u\n", TxTermStatsRsp.ulOutFrameCnt);
    printf("| OutPacketCnt                      : %u\n", TxTermStatsRsp.ulOutPacketCnt);
    printf("| OutByteCnt                        : %u\n", TxTermStatsRsp.ulOutByteCnt);
    printf("| EncoderFrameRate2X                : %u\n", TxTermStatsRsp.ulEncoderFrameRate2X);
    printf("| MaxEncoderFrameRate2X             : %u\n", TxTermStatsRsp.ulMaxEncoderFrameRate2X);
    printf("| EncoderBitRate                    : %u\n", TxTermStatsRsp.ulEncoderBitRate);
    printf("| MaxEncoderBitRate                 : %u\n", TxTermStatsRsp.ulMaxEncoderBitRate);
    printf("| ProcessingErrorCnt                : %u\n", TxTermStatsRsp.ulProcessingErrorCnt);
    printf("| LastProcessingError               : %u\n", TxTermStatsRsp.ulLastProcessingError);
    printf("| FrameProcessingDurationUs         : %u\n", TxTermStatsRsp.ulFrameProcessingDurationUs);
    printf("| MaxFrameProcessingDurationUs      : %u\n", TxTermStatsRsp.ulMaxFrameProcessingDurationUs);
    printf("| MaxConsecutiveNonRealTimeFrame    : %u\n", TxTermStatsRsp.ulMaxConsecutiveNonRealTimeFrame);
    printf("| NonRealTimeFrameCnt               : %u\n", TxTermStatsRsp.ulNonRealTimeFrameCnt);
    printf("| AccExceedingDelayMs               : %u\n", TxTermStatsRsp.ulAccExceedingDelayMs);
    printf("| MaxAccExceedingDelayMs            : %u\n", TxTermStatsRsp.ulMaxAccExceedingDelayMs);
    printf("| LastProcStartTimestamp            : %u\n", TxTermStatsRsp.ulLastProcStartTimestamp);
    printf("| BitRateCtrlFrameDropCnt           : %u\n", TxTermStatsRsp.ulBitRateCtrlFrameDropCnt);
    printf("| FrmRateConvFrameDropCnt           : %u\n", TxTermStatsRsp.ulFrmRateConvFrameDropCnt);
    printf("\n");

    *f_phVidTerm  = TxTermStatsRsp.ObjectGet.hObject;
    *f_pulGetMode = TxTermStatsRsp.ObjectGet.ulGetMode;
    
    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}


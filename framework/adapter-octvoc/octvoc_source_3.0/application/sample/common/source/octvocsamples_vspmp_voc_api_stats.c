/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: octvocsamples_vspmp_voc_api_stats.c

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

    Vocallo Scheduled Process Media Processor (VSPMP) Voice API statistics.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 37401 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/***************************  INCLUDE FILES  *********************************/

#include <stdio.h>

/* Vocallo API header files */
#include "vocallo/pkt_api/octvc1_pkt_api.h"
#include "vocallo/pkt_api/octvc1_pkt_api_default.h"
#include "vocallo/vspmp_voc/octvc1_vspmp_voc_api.h"
#include "vocallo/vspmp_voc/octvc1_vspmp_voc_api_swap.h"
#include "vocallo/vspmp_voc/octvc1_vspmp_voc_default.h"

/* Octasic applications' common header files */
#include "oct_common_macro.h"

/* Vocallo samples' common header files */
#include "octvocsamples_vspmp_voc_api_stats.h"

/***************************  PRIVATE FUNCTIONS  *****************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       PrintEcProfileInfo

Description:    Prints the parameters associated with the echo cancellation
                function.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the tOCTVC1_VSPMP_VOC_PROFILE_EC structure.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static void PrintEcProfileInfo(const tOCTVC1_VSPMP_VOC_PROFILE_EC *f_pEcProfile)
{
    printf("| EC Profile\n");
    printf("|  NlpOperationMode          : %u\n", f_pEcProfile->ulNlpOperationMode);
    printf("|  AfOperationMode           : %u\n", f_pEcProfile->ulAfOperationMode);
    printf("|  TailDisplacement          : %u\n", f_pEcProfile->ulTailDisplacement);
    printf("|  TailLength                : %u\n", f_pEcProfile->ulTailLength);
    printf("|  ComfortNoiseMode          : %u\n", f_pEcProfile->ulComfortNoiseMode);
    printf("|  DefaultErlDb              : %d dB\n", f_pEcProfile->lDefaultErlDb);
    printf("|  EchoType                  : %u\n", f_pEcProfile->ulEchoType);    
    printf("|  NlpThreshold              : %u\n", f_pEcProfile->ulNlpThreshold);
    printf("|  SinSODEnableFlag          : %u\n", f_pEcProfile->ulSinSODEnableFlag);
    printf("|  MaxERLE                   : %u\n", f_pEcProfile->ulMaxERLE);
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       PrintMcProfileInfo

Description:    Prints the parameters associated with the media-coder
                functions.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the tOCTVC1_VSPMP_VOC_PROFILE_MC structure.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static void PrintMcProfileInfo(const tOCTVC1_VSPMP_VOC_PROFILE_MC *f_pMcProfile)
{
    printf("| MC Profile\n");
    printf("|  RxJitterMode                   : %u\n", f_pMcProfile->ulRxJitterMode);
    printf("|  RxJitterMaxPdv                 : %u (in 125 us)\n", f_pMcProfile->ulRxJitterMaxPdv);
    printf("|  RxJitterInitialDelay           : %u (in 125 us)\n", f_pMcProfile->ulRxJitterInitialDelay);
    printf("|  RxJitterMinDelay               : %u (in 125 us)\n", f_pMcProfile->ulRxJitterMinDelay);
    printf("|  RxJitterUnderrunLead           : %u (in 125 us)\n", f_pMcProfile->ulRxJitterUnderrunLead);
    printf("|  RxJitterOverrunLead            : %u (in 125 us)\n", f_pMcProfile->ulRxJitterOverrunLead);
    printf("|  RxJitterDelayDecreaseRatio     : %u\n", f_pMcProfile->ulRxJitterDelayDecreaseRatio);
    printf("|  RxJitterDelayIncreaseMax       : %u (in 125 us)\n", f_pMcProfile->ulRxJitterDelayIncreaseMax);
    printf("|  TxAmrFormat                    : %u\n", f_pMcProfile->ulTxAmrFormat);
    printf("|  AmrPayloadFormatMask           : %u\n", f_pMcProfile->ulAmrPayloadFormatMask);
    printf("|  TxG726Format                   : %u\n", f_pMcProfile->ulTxG726Format);
    printf("|  TxG729_1Format                 : %u\n", f_pMcProfile->ulTxG729_1Format);
    printf("|  RxG729_1MaxRate                : %u\n", f_pMcProfile->ulRxG729_1MaxRate);
    printf("|  TxFrFormat                     : %u\n", f_pMcProfile->ulTxFrFormat);    
    printf("|  TxCmrValue                     : %u\n", f_pMcProfile->ulTxCmrValue);
    printf("|   EVRC Configuration\n");
    printf("|    TxMaxRate                    : %u\n", f_pMcProfile->EvrcConfig.ulTxMaxRate);
    printf("|    TxMinRate                    : %u\n", f_pMcProfile->EvrcConfig.ulTxMinRate);
    printf("|    TxFormat                     : %u\n", f_pMcProfile->EvrcConfig.ulTxFormat);
    printf("|    TxModeRequest                : %u\n", f_pMcProfile->EvrcConfig.ulTxModeRequest);
    printf("|    TxInterleaveLength           : %u\n", f_pMcProfile->EvrcConfig.ulTxInterleaveLength);
    printf("|    TxBundlingValue              : %u\n", f_pMcProfile->EvrcConfig.ulTxBundlingValue);
    printf("|    TxEncdrConfigMask            : %u\n", f_pMcProfile->EvrcConfig.ulTxEncdrConfigMask);    
    printf("|    TxAnchorOperatingPoint       : %u\n", f_pMcProfile->EvrcConfig.ulTxAnchorOperatingPoint);
    printf("|    TxDtxMin                     : %u\n", f_pMcProfile->EvrcConfig.ulTxDtxMin);
    printf("|    TxDtxMax                     : %u\n", f_pMcProfile->EvrcConfig.ulTxDtxMax);
    printf("|    TxDtxHangover                : %u\n", f_pMcProfile->EvrcConfig.ulTxDtxHangover);
    printf("|  PcmLaw                         : %u\n", f_pMcProfile->ulPcmLaw);
    printf("|  VbdPktEncodingEnableFlag       : %u\n", f_pMcProfile->ulVbdPktEncodingEnableFlag);
    printf("|  TxEnableSilenceSuppressionFlag : %u\n", f_pMcProfile->ulTxEnableSilenceSuppressionFlag);
    printf("|  TxSidFlag                      : %u\n", f_pMcProfile->ulTxSidFlag);
    printf("|  TxSidRefreshIntervalMs         : %u ms\n", f_pMcProfile->ulTxSidRefreshIntervalMs);
    printf("|  TxSidRefreshEnergyThreshold    : %u\n", f_pMcProfile->ulTxSidRefreshEnergyThreshold);
    printf("|  TxNumScnCoefficients           : %u\n", f_pMcProfile->ulTxNumScnCoefficients);
    printf("|  VadThresholdDbm0               : %d\n", f_pMcProfile->lVadThresholdDbm0);
    printf("|  RxCngFlag                      : %u\n", f_pMcProfile->ulRxCngFlag);
    printf("|  RxPlcEnableFlag                : %u\n", f_pMcProfile->ulRxPlcEnableFlag);
    printf("|  RxVbdAutoSwitchMask            : 0x%08x\n", f_pMcProfile->ulRxVbdAutoSwitchMask);
    printf("|  RxFaxAutoSwitchMode            : %u\n", f_pMcProfile->ulRxFaxAutoSwitchMode);
    printf("|  RxPktStateAutoSwitchEnableFlag : %u\n", f_pMcProfile->ulRxPktStateAutoSwitchEnableFlag);
    printf("|  AutoSwitchFallbackTimer        : %u ms\n", f_pMcProfile->ulAutoSwitchFallbackTimer);
    printf("|  FaxTransportProtocol           : %u\n", f_pMcProfile->ulFaxTransportProtocol);
    printf("|  FaxMaxRate                     : %u\n", f_pMcProfile->ulFaxMaxRate);
    printf("|  FaxMaxJitter                   : %u ms\n", f_pMcProfile->ulFaxMaxJitter);
    printf("|  FaxEccType                     : %u\n", f_pMcProfile->ulFaxEccType);
    printf("|  FaxEccDepthSignal              : %u\n", f_pMcProfile->ulFaxEccDepthSignal);
    printf("|  FaxEccDepthData                : %u\n", f_pMcProfile->ulFaxEccDepthData);
    printf("|  FaxRateManagement              : %u\n", f_pMcProfile->ulFaxRateManagement);
    printf("|  FaxVersion                     : %u\n", f_pMcProfile->ulFaxVersion);
    printf("|  FaxEcmEnableFlag               : %u\n", f_pMcProfile->ulFaxEcmEnableFlag);
    printf("|  TxToneModeMask                 : 0x%08x\n", f_pMcProfile->ulTxToneModeMask);
	printf("|  TxToneRemovalMask              : 0x%08x\n", f_pMcProfile->ulTxToneRemovalMask);
    printf("|  RxToneRemovalFlag              : %u\n", f_pMcProfile->ulRxToneRemovalFlag);
	printf("|  TxToneRelayConfigMask          : 0x%08x\n", f_pMcProfile->ulTxToneRelayConfigMask);
    printf("|  TxToneRelayRefreshMs           : %u ms\n", f_pMcProfile->ulTxToneRelayRefreshMs);    
    printf("|  TxToneRegenLowFreqLevelDbm0    : %i dBm0\n", f_pMcProfile->lTxToneRegenLowFreqLevelDbm0);
    printf("|  TxToneRegenHighFreqLevelDbm0   : %i dBm0\n", f_pMcProfile->lTxToneRegenHighFreqLevelDbm0);
    printf("|  TxToneRegenOnTimeMs            : %u ms\n", f_pMcProfile->ulTxToneRegenOnTimeMs);
	printf("|  TxToneRegenOffTimeMs           : %u ms\n", f_pMcProfile->ulTxToneRegenOffTimeMs);
    printf("|  RxToneDetectDtmfTwistPositiveDb  : %i dB\n", f_pMcProfile->ulRxToneDetectDtmfTwistPositiveDb);
    printf("|  RxToneDetectDtmfTwistNegativeDb  : %i dB\n", f_pMcProfile->ulRxToneDetectDtmfTwistNegativeDb);
    printf("|  TxHighPassFilterFlag           : %u\n", f_pMcProfile->ulTxHighPassFilterFlag);
    printf("|  RxPostFilterFlag               : %u\n", f_pMcProfile->ulRxPostFilterFlag);
    printf("|  LowBitstreamFlag               : %u\n", f_pMcProfile->ulLowBitstreamFlag);
    printf("|  RxLowDelayFlag                 : %u\n", f_pMcProfile->ulRxLowDelayFlag);
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       PrintVqeProfileInfo

Description:    Prints the parameters associated with the VQE functions.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the tOCTVC1_VSPMP_VOC_PROFILE_VQE structure.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static void PrintVqeProfileInfo(const tOCTVC1_VSPMP_VOC_PROFILE_VQE *f_pVqeProfile)
{
    printf("| VQE Profile\n");
    printf("|  ToneDisablerFlag						: %u\n", f_pVqeProfile->ulToneDisablerFlag);
    printf("|  ToneDisablerActivationDelay			: %u\n", f_pVqeProfile->ulToneDisablerActivationDelay);
    printf("|  DcOffsetRemovalFlag					: %u\n", f_pVqeProfile->ulDcOffsetRemovalFlag);
    printf("|  ulTxLevelControlMode                 : %u\n", f_pVqeProfile->ulTxLevelControlMode);
    printf("|  TxLevelControlGainDb                 : %d dB\n", f_pVqeProfile->lTxLevelControlGainDb);
    printf("|  TxAutomaticLevelControlTargetDbm0    : %d dBm0\n", f_pVqeProfile->lTxAutomaticLevelControlTargetDbm0);
    printf("|  TxHighLevelCompensationThresholdDbm0 : %d dBm0\n", f_pVqeProfile->lTxHighLevelCompensationThresholdDbm0);
    printf("|  RxLevelControlMode                   : %u\n", f_pVqeProfile->ulRxLevelControlMode);
    printf("|  RxLevelControlGainDb                 : %d dB\n", f_pVqeProfile->lRxLevelControlGainDb);
    printf("|  RxAutomaticLevelControlTargetDbm0    : %d dBm0\n", f_pVqeProfile->lRxAutomaticLevelControlTargetDbm0);
    printf("|  TxGainCompressionFlag                : %u\n", f_pVqeProfile->ulTxGainCompressionFlag);
    printf("|  TxGainCompressionThresholdDbm0       : %d\n", f_pVqeProfile->lTxGainCompressionThresholdDbm0);
    printf("|  RxNaturalListenerEnhancementFlag     : %u\n", f_pVqeProfile->ulRxNaturalListenerEnhancementFlag);
    printf("|  RxAutomaticListenerEnhancementdB     : %d dB\n", f_pVqeProfile->lRxNaturalListenerEnhancementdB);
    printf("|  RxNaturalListenerEnhancementFlag     : %u\n", f_pVqeProfile->ulRxAutomaticListenerEnhancementFlag);
    printf("|  RxAutomaticListenerEnhancementdB     : %d dB\n", f_pVqeProfile->lRxAutomaticListenerEnhancementdB);
    printf("|  RxAdaptiveNoiseReductionFlag         : %u\n", f_pVqeProfile->ulRxAdaptiveNoiseReductionFlag);
    printf("|  RxAnrSnrEnhancementDb                : %d dB\n", f_pVqeProfile->lRxAnrSnrEnhancementDb);
    printf("|  RxNoiseBleachingFlag                 : %u\n", f_pVqeProfile->ulRxNoiseBleachingFlag);
}

/***************************  PUBLIC FUNCTIONS  ******************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintModuleEcProfileInfo

Description:    Prints the echo cancellation parameters of a voice termination profile.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_EC_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintModuleEcProfileInfo(tPOCTVC1_PKT_API_SESS f_pPktApiSess,
                                                  tOCT_UINT32           f_ulProfileIndex)
{
    tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_EC_CMD ModuleInfoProfileEcCmd;
    tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_EC_RSP ModuleInfoProfileEcRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                CmdExecuteParms;
    tOCT_UINT32                                      ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_EC_CMD_DEF(&ModuleInfoProfileEcCmd);
    ModuleInfoProfileEcCmd.ulProfileIndex = f_ulProfileIndex;
    mOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_EC_CMD_SWAP(&ModuleInfoProfileEcCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &ModuleInfoProfileEcCmd;
    CmdExecuteParms.pRsp           = &ModuleInfoProfileEcRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(ModuleInfoProfileEcRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_EC_RSP_SWAP(&ModuleInfoProfileEcRsp);

    /*
     * Print the information.
     */
    printf("+-- MODULE EC PROFILE INFORMATION (%02d) ---------------------------------------\n",
            ModuleInfoProfileEcRsp.ulProfileIndex);
    PrintEcProfileInfo(&ModuleInfoProfileEcRsp.EcProfile);
    printf("\n");

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintModuleMcProfileInfo

Description:    Prints the media-coder parameters of a voice termination profile.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_MC_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintModuleMcProfileInfo(tPOCTVC1_PKT_API_SESS f_pPktApiSess,
                                                  tOCT_UINT32           f_ulProfileIndex)
{
    tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_MC_CMD ModuleInfoProfileMcCmd;
    tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_MC_RSP ModuleInfoProfileMcRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                CmdExecuteParms;
    tOCT_UINT32                                      ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_MC_CMD_DEF(&ModuleInfoProfileMcCmd);
    ModuleInfoProfileMcCmd.ulProfileIndex = f_ulProfileIndex;
    mOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_MC_CMD_SWAP(&ModuleInfoProfileMcCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &ModuleInfoProfileMcCmd;
    CmdExecuteParms.pRsp           = &ModuleInfoProfileMcRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(ModuleInfoProfileMcRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_MC_RSP_SWAP(&ModuleInfoProfileMcRsp);

    /*
     * Print the information.
     */
    printf("+-- MODULE MC PROFILE INFORMATION (%02d) ---------------------------------------\n",
            ModuleInfoProfileMcRsp.ulProfileIndex);
    PrintMcProfileInfo(&ModuleInfoProfileMcRsp.McProfile);
    printf("\n");

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}



/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintModuleVocConfigInfo

Description:    Prints the current VSPMP-VOC API configuration parameters.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_GET_CONFIG_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintModuleVocConfigInfo(tPOCTVC1_PKT_API_SESS f_pPktApiSess)
{
    tOCTVC1_VSPMP_VOC_MSG_MODULE_GET_CONFIG_CMD ModuleGetConfigCmd;
    tOCTVC1_VSPMP_VOC_MSG_MODULE_GET_CONFIG_RSP ModuleGetConfigRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS           CmdExecuteParms;
    tOCT_UINT32                                 ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VOC_MSG_MODULE_GET_CONFIG_CMD_DEF(&ModuleGetConfigCmd);
    mOCTVC1_VSPMP_VOC_MSG_MODULE_GET_CONFIG_CMD_SWAP(&ModuleGetConfigCmd);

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
    mOCTVC1_VSPMP_VOC_MSG_MODULE_GET_CONFIG_RSP_SWAP(&ModuleGetConfigRsp);

    /*
     * Print the information.
     */
    printf("+-- MODULE CONFIGURATION INFORMATION -----------------------------------------\n");
    printf("| MaxNumTermination            : %u\n", ModuleGetConfigRsp.ulMaxNumTermination);
    printf("| MaxNumEchoTermination        : %u\n", ModuleGetConfigRsp.ulMaxNumEchoTermination);
    printf("| MaxNumConferenceParticipants : %u\n", ModuleGetConfigRsp.ulMaxNumConferenceParticipants);
    printf("| NumTermProfile               : %u\n", ModuleGetConfigRsp.ulNumTermProfile);
    printf("| MaxNumPlaylist               : %u\n", ModuleGetConfigRsp.ulMaxNumPlaylist);
    printf("| MaxNumUserTone               : %u\n", ModuleGetConfigRsp.ulMaxNumUserTone);
    printf("| MaxPktSizeMs                 : %u\n", ModuleGetConfigRsp.ulMaxPktSizeMs);
    printf("| MaxRxJitterPdvMs             : %u\n", ModuleGetConfigRsp.ulMaxRxJitterPdvMs);
    printf("\n");

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintModuleVqeProfileInfo

Description:    Prints the VQE parameters of a voice termination profile.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_VQE_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintModuleVqeProfileInfo(tPOCTVC1_PKT_API_SESS f_pPktApiSess,
                                                   tOCT_UINT32           f_ulProfileIndex)
{
    tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_VQE_CMD ModuleInfoProfileVqeCmd;
    tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_VQE_RSP ModuleInfoProfileVqeRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                 CmdExecuteParms;
    tOCT_UINT32                                       ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_VQE_CMD_DEF(&ModuleInfoProfileVqeCmd);
    ModuleInfoProfileVqeCmd.ulProfileIndex = f_ulProfileIndex;
    mOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_VQE_CMD_SWAP(&ModuleInfoProfileVqeCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &ModuleInfoProfileVqeCmd;
    CmdExecuteParms.pRsp           = &ModuleInfoProfileVqeRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(ModuleInfoProfileVqeRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_VQE_RSP_SWAP(&ModuleInfoProfileVqeRsp);

    /*
     * Print the information.
     */
    printf("+-- MODULE VQE PROFILE INFORMATION (%02d) --------------------------------------\n",
            ModuleInfoProfileVqeRsp.ulProfileIndex);
    PrintVqeProfileInfo(&ModuleInfoProfileVqeRsp.VqeProfile);
    printf("\n");

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVocConferenceInfo

Description:    Prints the information of a conference bridge.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVocConferenceInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                                tOCTVC1_HANDLE             *f_phConferenceBridge,
                                                tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_CMD ConferenceInfoCmd;
    tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_RSP ConferenceInfoRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS         CmdExecuteParms;
    tOCT_UINT32                               ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_CMD_DEF(&ConferenceInfoCmd);
    ConferenceInfoCmd.ObjectGet.hObject   = *f_phConferenceBridge;
    ConferenceInfoCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_CMD_SWAP(&ConferenceInfoCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &ConferenceInfoCmd;
    CmdExecuteParms.pRsp           = &ConferenceInfoRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(ConferenceInfoRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_RSP_SWAP(&ConferenceInfoRsp);

    /*
     * Print the information.
     */
    printf("+-- VOC CONFERENCE INFORMATION (%08x-%08x-%08x) ------------------\n",
            ConferenceInfoRsp.ObjectGet.hObject.aulHandle[0],
            ConferenceInfoRsp.ObjectGet.hObject.aulHandle[1],
            ConferenceInfoRsp.ObjectGet.hObject.aulHandle[2]);
    printf("| VspMgrProcess                  : 0x%08x\n", ConferenceInfoRsp.hVspMgrProcess);
    printf("| ConfType                       : %u\n", ConferenceInfoRsp.ulConfType);
    printf("| BridgePcmLinearType            : %u\n", ConferenceInfoRsp.ulBridgePcmLinearType);
    printf("| NumVotingParticipant           : %u\n", ConferenceInfoRsp.ulNumVotingParticipant);
    printf("| PrimeAttenuation               : %u\n", ConferenceInfoRsp.ulPrimeAttenuation);
    printf("| LowerSpeakerAttenuation        : %u\n", ConferenceInfoRsp.ulLowerSpeakerAttenuation);
    printf("| NumActiveParticipant           : %u\n", ConferenceInfoRsp.ulNumActiveParticipant);
    printf("| NumActiveBasicParticipant      : %u\n", ConferenceInfoRsp.ulNumActiveBasicParticipant);
    printf("| NumActiveSupervisedParticipant : %u\n", ConferenceInfoRsp.ulNumActiveSupervisedParticipant);
    printf("| NumActiveSupervisorParticipant : %u\n", ConferenceInfoRsp.ulNumActiveSupervisorParticipant);
    printf("| PrimeSpeaker                   : %08x-%08x-%08x\n",
            ConferenceInfoRsp.hPrimeSpeaker.aulHandle[0],
            ConferenceInfoRsp.hPrimeSpeaker.aulHandle[1],
            ConferenceInfoRsp.hPrimeSpeaker.aulHandle[2]);
    printf("| CallTimerMsec                  : %u\n", ConferenceInfoRsp.ulCallTimerMsec);
    printf("\n");

    *f_phConferenceBridge = ConferenceInfoRsp.ObjectGet.hObject;
    *f_pulGetMode         = ConferenceInfoRsp.ObjectGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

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
                                                           tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_PARTICIPANT_CMD ConferenceInfoParticipantCmd;
    tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_PARTICIPANT_RSP ConferenceInfoParticipantRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                     CmdExecuteParms;
    tOCT_UINT32                                           ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_PARTICIPANT_CMD_DEF(&ConferenceInfoParticipantCmd);
    ConferenceInfoParticipantCmd.SubObjectGet.hObject    = f_hConferenceBridge;
    ConferenceInfoParticipantCmd.SubObjectGet.hSubObject = *f_phParticipant;
    ConferenceInfoParticipantCmd.SubObjectGet.ulGetMode  = *f_pulGetMode;
    mOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_PARTICIPANT_CMD_SWAP(&ConferenceInfoParticipantCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &ConferenceInfoParticipantCmd;
    CmdExecuteParms.pRsp           = &ConferenceInfoParticipantRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(ConferenceInfoParticipantRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_PARTICIPANT_RSP_SWAP(&ConferenceInfoParticipantRsp);

    /*
     * Print the information.
     */
    printf("+-- VOC CONF PART INFO (%08x-%08x-%08x/%08x-%08x-%08x)\n",
            ConferenceInfoParticipantRsp.SubObjectGet.hObject.aulHandle[0],
            ConferenceInfoParticipantRsp.SubObjectGet.hObject.aulHandle[1],
            ConferenceInfoParticipantRsp.SubObjectGet.hObject.aulHandle[2],
            ConferenceInfoParticipantRsp.SubObjectGet.hSubObject.aulHandle[0],
            ConferenceInfoParticipantRsp.SubObjectGet.hSubObject.aulHandle[1],
            ConferenceInfoParticipantRsp.SubObjectGet.hSubObject.aulHandle[2]);
    printf("| ParticipantGroup : %u\n", ConferenceInfoParticipantRsp.ulParticipantGroup);
    printf("| MuteFlag         : %u\n", ConferenceInfoParticipantRsp.ulMuteFlag);
    printf("| PrimeSpeakerFlag : %u\n", ConferenceInfoParticipantRsp.ulPrimeSpeakerFlag);
    printf("\n");

    *f_phParticipant = ConferenceInfoParticipantRsp.SubObjectGet.hSubObject;
    *f_pulGetMode    = ConferenceInfoParticipantRsp.SubObjectGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVocTermInfo

Description:    Prints the information of a voice termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVocTermInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                          tOCTVC1_HANDLE             *f_phVocTerm,
                                          tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD TermInfoCmd;
    tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RSP TermInfoRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS   CmdExecuteParms;
    tOCT_UINT32                         ulResult;
    tOCT_UINT32                         i;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD_DEF(&TermInfoCmd);
    TermInfoCmd.ObjectGet.hObject   = *f_phVocTerm;
    TermInfoCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD_SWAP(&TermInfoCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &TermInfoCmd;
    CmdExecuteParms.pRsp           = &TermInfoRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(TermInfoRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RSP_SWAP(&TermInfoRsp);

    /*
     * Print the information.
     */
    printf("+-- VOC TERM INFORMATION (%08x-%08x-%08x) ------------------------\n",
            TermInfoRsp.ObjectGet.hObject.aulHandle[0],
            TermInfoRsp.ObjectGet.hObject.aulHandle[1],
            TermInfoRsp.ObjectGet.hObject.aulHandle[2]);
    printf("| FifoId             : 0x%08x\n", TermInfoRsp.ulFifoId);
    printf("| Connection Information\n");
    printf("|  ConnectionState   : %u\n", TermInfoRsp.ConnInfo.ulConnectionState);
    printf("|  ConnectedObj      : %08x-%08x-%08x\n",
            TermInfoRsp.ConnInfo.hConnectedObj.aulHandle[0],
            TermInfoRsp.ConnInfo.hConnectedObj.aulHandle[1],
            TermInfoRsp.ConnInfo.hConnectedObj.aulHandle[2]);
    printf("| VspMgrProcess      : 0x%08x\n", TermInfoRsp.hVspMgrProcess);
    printf("| InitialProfileIndex : %u\n", TermInfoRsp.ulInitialProfileIndex);    
    printf("| OperState          : %u\n", TermInfoRsp.ulOperState);
    printf("| TxVocoderType      : %u\n", TermInfoRsp.ulTxVocoderType);
    printf("| TxEncdrRate        : %u\n", TermInfoRsp.ulTxEncdrRate);
    printf("| TxOutPktSize       : %u\n", TermInfoRsp.ulTxOutPktSize);
    printf("| Mode               : %u\n", TermInfoRsp.ulMode);
    for (i = 0; i < cOCTVC1_VSPMP_VOC_NUM_VOCODER_GROUPS; i++)
    {
        printf("| AllowedVocoders[%u] : 0x%08x\n", i, TermInfoRsp.aulAllowedVocoders[i]);
    }
    printf("| TxTsstId           : 0x%08x\n", TermInfoRsp.ulTxTsstId);
    printf("| RxTsstId           : 0x%08x\n", TermInfoRsp.ulRxTsstId);
    printf("| TdmAccessInterval  : %u (in 125 us)\n", TermInfoRsp.ulTdmAccessInterval);
    printf("| EventMask          : 0x%08x\n", TermInfoRsp.ulEventMask);
    printf("| FaxEventMask       : 0x%08x\n", TermInfoRsp.ulFaxEventMask);
    printf("| UserEventId        : 0x%08x\n", TermInfoRsp.ulUserEventId);
    printf("| PktTestModeFlag    : %u\n", TermInfoRsp.ulPktTestModeFlag);
    printf("| DestObj            : %08x-%08x-%08x\n",
            TermInfoRsp.hDestObj.aulHandle[0],
            TermInfoRsp.hDestObj.aulHandle[1],
            TermInfoRsp.hDestObj.aulHandle[2]);
    printf("| DestObjPort        : 0x%08x\n", TermInfoRsp.ulDestObjPort);
    printf("| DestObjFifoId      : 0x%08x\n", TermInfoRsp.ulDestObjFifoId);
    printf("| EventDestObj       : %08x-%08x-%08x\n",
            TermInfoRsp.hEventDestObj.aulHandle[0],
            TermInfoRsp.hEventDestObj.aulHandle[1],
            TermInfoRsp.hEventDestObj.aulHandle[2]);
    printf("| EventDestObjPort   : 0x%08x\n", TermInfoRsp.ulEventDestObjPort);
    printf("| EventDestObjFifoId : 0x%08x\n", TermInfoRsp.ulEventDestObjFifoId);
    printf("\n");

    *f_phVocTerm  = TermInfoRsp.ObjectGet.hObject;
    *f_pulGetMode = TermInfoRsp.ObjectGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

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
                                                                 tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_DISPLAY_SERVICE_DETECTOR_CMD TermStatsDsdCmd;
    tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_DISPLAY_SERVICE_DETECTOR_RSP TermStatsDsdRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                             CmdExecuteParms;
    tOCT_UINT32                                                   ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_DISPLAY_SERVICE_DETECTOR_CMD_DEF(&TermStatsDsdCmd);
    TermStatsDsdCmd.ObjectGet.hObject   = *f_phVocTerm;
    TermStatsDsdCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_DISPLAY_SERVICE_DETECTOR_CMD_SWAP(&TermStatsDsdCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &TermStatsDsdCmd;
    CmdExecuteParms.pRsp           = &TermStatsDsdRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(TermStatsDsdRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_DISPLAY_SERVICE_DETECTOR_RSP_SWAP(&TermStatsDsdRsp);

    /*
     * Print the statistics.
     */
    printf("+-- VOC TERM DSD STATISTICS (%08x-%08x-%08x) ---------------------\n",
            TermStatsDsdRsp.ObjectGet.hObject.aulHandle[0],
            TermStatsDsdRsp.ObjectGet.hObject.aulHandle[1],
            TermStatsDsdRsp.ObjectGet.hObject.aulHandle[2]);
    printf("| DisplayServiceDetectionType : %u\n", TermStatsDsdRsp.ulDisplayServiceDetectionType);
    printf("| DetectDtasFlag              : %u\n", TermStatsDsdRsp.ulDetectDtasFlag);
    printf("| DeactivationTimer           : %u\n", TermStatsDsdRsp.ulDeactivationTimer);
    printf("| EventMask                   : 0x%08x\n", TermStatsDsdRsp.ulEventMask);
    printf("| DetectMessageCnt            : %u\n", TermStatsDsdRsp.ulDetectMessageCnt);
    printf("| DetectMessageFormatErrCnt   : %u\n", TermStatsDsdRsp.ulDetectMessageFormatErrCnt);
    printf("| DetectChecksumErrCnt        : %u\n", TermStatsDsdRsp.ulDetectChecksumErrCnt);
    printf("\n");

    *f_phVocTerm  = TermStatsDsdRsp.ObjectGet.hObject;
    *f_pulGetMode = TermStatsDsdRsp.ObjectGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVocTermEcInfo

Description:    Prints the echo cancellation information of a voice termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVocTermEcInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                            tOCTVC1_HANDLE             *f_phVocTerm,
                                            tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_CMD TermInfoEcCmd;
    tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_RSP TermInfoEcRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS      CmdExecuteParms;
    tOCT_UINT32                            ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_CMD_DEF(&TermInfoEcCmd);
    TermInfoEcCmd.ObjectGet.hObject   = *f_phVocTerm;
    TermInfoEcCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_CMD_SWAP(&TermInfoEcCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &TermInfoEcCmd;
    CmdExecuteParms.pRsp           = &TermInfoEcRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(TermInfoEcRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_RSP_SWAP(&TermInfoEcRsp);

    /*
     * Print the information.
     */
    printf("+-- VOC TERM EC INFORMATION (%08x-%08x-%08x) ---------------------\n",
            TermInfoEcRsp.ObjectGet.hObject.aulHandle[0],
            TermInfoEcRsp.ObjectGet.hObject.aulHandle[1],
            TermInfoEcRsp.ObjectGet.hObject.aulHandle[2]);
    PrintEcProfileInfo(&TermInfoEcRsp.EcProfile);
    printf("\n");

    *f_phVocTerm  = TermInfoEcRsp.ObjectGet.hObject;
    *f_pulGetMode = TermInfoEcRsp.ObjectGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVocTermEcStats

Description:    Prints the echo cancellation statistics of a voice termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVocTermEcStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                             tOCTVC1_HANDLE             *f_phVocTerm,
                                             tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_CMD TermStatsEcCmd;
    tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_RSP TermStatsEcRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS       CmdExecuteParms;
    tOCT_UINT32                             ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_CMD_DEF(&TermStatsEcCmd);
    TermStatsEcCmd.ObjectGet.hObject   = *f_phVocTerm;
    TermStatsEcCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_CMD_SWAP(&TermStatsEcCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &TermStatsEcCmd;
    CmdExecuteParms.pRsp           = &TermStatsEcRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(TermStatsEcRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_RSP_SWAP(&TermStatsEcRsp);

    /*
     * Print the statistics.
     */
    printf("+-- VOC TERM EC STATISTICS (%08x-%08x-%08x) ----------------------\n",
            TermStatsEcRsp.ObjectGet.hObject.aulHandle[0],
            TermStatsEcRsp.ObjectGet.hObject.aulHandle[1],
            TermStatsEcRsp.ObjectGet.hObject.aulHandle[2]);
    printf("| CurrentERL         : %d dB\n", TermStatsEcRsp.lCurrentERL);
    printf("| CurrentERLE        : %d dB\n", TermStatsEcRsp.lCurrentERLE);
    printf("| MinERL             : %d dB\n", TermStatsEcRsp.lMinERL);
    printf("| MinERLE            : %d dB\n", TermStatsEcRsp.lMinERLE);
    printf("| EchoPathChangesCnt : %d\n", TermStatsEcRsp.lEchoPathChangesCnt);
    printf("| CurrentEchoDelay   : %d ms\n", TermStatsEcRsp.lCurrentEchoDelay);
    printf("| MaxEchoDelay       : %d ms\n", TermStatsEcRsp.lMaxEchoDelay);
    printf("| ToneDisablerStatus : %u\n", TermStatsEcRsp.ulToneDisablerStatus);
    printf("\n");

    *f_phVocTerm  = TermStatsEcRsp.ObjectGet.hObject;
    *f_pulGetMode = TermStatsEcRsp.ObjectGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVocTermFaxStats

Description:    Prints the fax statistics of a voice termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVocTermFaxStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                              tOCTVC1_HANDLE             *f_phVocTerm,
                                              tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_CMD TermStatsFaxCmd;
    tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_RSP TermStatsFaxRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS        CmdExecuteParms;
    tOCT_UINT32                              ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_CMD_DEF(&TermStatsFaxCmd);
    TermStatsFaxCmd.ObjectGet.hObject   = *f_phVocTerm;
    TermStatsFaxCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_CMD_SWAP(&TermStatsFaxCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &TermStatsFaxCmd;
    CmdExecuteParms.pRsp           = &TermStatsFaxRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(TermStatsFaxRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_RSP_SWAP(&TermStatsFaxRsp);

    /*
     * Print the statistics.
     */
    printf("+-- VOC TERM FAX STATISTICS (%08x-%08x-%08x) ---------------------\n",
            TermStatsFaxRsp.ObjectGet.hObject.aulHandle[0],
            TermStatsFaxRsp.ObjectGet.hObject.aulHandle[1],
            TermStatsFaxRsp.ObjectGet.hObject.aulHandle[2]);
    printf("| ConnectionState          : %u\n", TermStatsFaxRsp.ulConnectionState);
    printf("| CurrentPagesCnt          : %u\n", TermStatsFaxRsp.ulCurrentPagesCnt);
    printf("| TrainDownsCnt            : %u\n", TermStatsFaxRsp.ulTrainDownsCnt);
    printf("| CrcErrorsCnt             : %u\n", TermStatsFaxRsp.ulCrcErrorsCnt);
    printf("| UnrecoveredPacketsCnt    : %u\n", TermStatsFaxRsp.ulUnrecoveredPacketsCnt);
    printf("| JitterBufferOverflowsCnt : %u\n", TermStatsFaxRsp.ulJitterBufferOverflowsCnt);
    printf("| ModemOverflowsCnt        : %u\n", TermStatsFaxRsp.ulModemOverflowsCnt);
    printf("| RxT38PktTooBigCnt        : %u\n", TermStatsFaxRsp.ulRxT38PktTooBigCnt);
    printf("\n");

    *f_phVocTerm  = TermStatsFaxRsp.ObjectGet.hObject;
    *f_pulGetMode = TermStatsFaxRsp.ObjectGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVocTermMcInfo

Description:    Prints the media-coder information of a voice termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_TERM_INFO_MC_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVocTermMcInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                            tOCTVC1_HANDLE             *f_phVocTerm,
                                            tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_MC_CMD TermInfoMcCmd;
    tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_MC_RSP TermInfoMcRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS      CmdExecuteParms;
    tOCT_UINT32                            ulResult;
    tOCT_UINT32                            i;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_MC_CMD_DEF(&TermInfoMcCmd);
    TermInfoMcCmd.ObjectGet.hObject   = *f_phVocTerm;
    TermInfoMcCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_MC_CMD_SWAP(&TermInfoMcCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &TermInfoMcCmd;
    CmdExecuteParms.pRsp           = &TermInfoMcRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(TermInfoMcRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_MC_RSP_SWAP(&TermInfoMcRsp);

    /*
     * Print the information.
     */
    printf("+-- VOC TERM MC INFORMATION (%08x-%08x-%08x) ---------------------\n",
            TermInfoMcRsp.ObjectGet.hObject.aulHandle[0],
            TermInfoMcRsp.ObjectGet.hObject.aulHandle[1],
            TermInfoMcRsp.ObjectGet.hObject.aulHandle[2]);
    printf("| VspMgrProcess                   : %08x\n", TermInfoMcRsp.hVspMgrProcess);
    printf("| OperState                       : %u\n", TermInfoMcRsp.ulOperState);
    printf("| TxVocoderType                   : %u\n", TermInfoMcRsp.ulTxVocoderType);
    printf("| TxEncdrRate                     : %u\n", TermInfoMcRsp.ulTxEncdrRate);
    printf("| TxOperEncdrRate                 : %u\n", TermInfoMcRsp.ulTxOperEncdrRate);
    printf("| TxOperCmrValue                  : %u\n", TermInfoMcRsp.ulTxOperCmrValue);
    printf("| TxOutPktSize                    : %u\n", TermInfoMcRsp.ulTxOutPktSize);
    printf("| RxInPktSize                     : %u\n", TermInfoMcRsp.ulRxInPktSize);
    printf("| Mode                            : %u\n", TermInfoMcRsp.ulMode);
    for (i = 0; i < cOCTVC1_VSPMP_VOC_NUM_VOCODER_GROUPS; i++)
    {
        printf("| AllowedVocoders[%u]              : 0x%08x\n", i, TermInfoMcRsp.aulAllowedVocoders[i]);
    }
    PrintMcProfileInfo(&TermInfoMcRsp.McProfile);
    printf("\n");

    *f_phVocTerm  = TermInfoMcRsp.ObjectGet.hObject;
    *f_pulGetMode = TermInfoMcRsp.ObjectGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVocTermMcStats

Description:    Prints the media-coder statistics of a voice termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_TERM_STATS_MC_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVocTermMcStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                             tOCTVC1_HANDLE             *f_phVocTerm,
                                             tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_MC_CMD TermStatsMcCmd;
    tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_MC_RSP TermStatsMcRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS       CmdExecuteParms;
    char                                    szBuffer[32];
    tOCT_UINT32                             ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_MC_CMD_DEF(&TermStatsMcCmd);
    TermStatsMcCmd.ObjectGet.hObject   = *f_phVocTerm;
    TermStatsMcCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_MC_CMD_SWAP(&TermStatsMcCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &TermStatsMcCmd;
    CmdExecuteParms.pRsp           = &TermStatsMcRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(TermStatsMcRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_MC_RSP_SWAP(&TermStatsMcRsp);

    /*
     * Print the statistics.
     */
    printf("+-- VOC TERM MC STATISTICS (%08x-%08x-%08x) ----------------------\n",
            TermStatsMcRsp.ObjectGet.hObject.aulHandle[0],
            TermStatsMcRsp.ObjectGet.hObject.aulHandle[1],
            TermStatsMcRsp.ObjectGet.hObject.aulHandle[2]);
    mOCT_UINT64TOA(szBuffer, TermStatsMcRsp.aulRxInPktCnt);
    printf("| RxInPktCnt                       : %s\n", szBuffer);
    mOCT_UINT64TOA(szBuffer, TermStatsMcRsp.aulRxInByteCnt);
    printf("| RxInByteCnt                      : %s\n", szBuffer);
    printf("| RxOutPktCnt                      : %u\n", TermStatsMcRsp.ulRxOutPktCnt);
    printf("| RxInSidPktCnt                    : %u\n", TermStatsMcRsp.ulRxInSidPktCnt);
    printf("| RxNoPktCnt                       : %u\n", TermStatsMcRsp.ulRxNoPktCnt);
    printf("| RxBadPktTypeCnt                  : %u\n", TermStatsMcRsp.ulRxBadPktTypeCnt);
    printf("| RxBadRtpPayloadTypeCnt           : %u\n", TermStatsMcRsp.ulRxBadRtpPayloadTypeCnt);    
    printf("| RxBadPktHdrFormatCnt             : %u\n", TermStatsMcRsp.ulRxBadPktHdrFormatCnt);
    printf("| RxBadPktLengthCnt                : %u\n", TermStatsMcRsp.ulRxBadPktLengthCnt);
    printf("| RxMisorderedPktCnt               : %u\n", TermStatsMcRsp.ulRxMisorderedPktCnt);
    printf("| RxLostPktCnt                     : %u\n", TermStatsMcRsp.ulRxLostPktCnt);
    printf("| RxBadPktChecksumCnt              : %u\n", TermStatsMcRsp.ulRxBadPktChecksumCnt);
    printf("| RxUnderrunSlipCnt                : %u\n", TermStatsMcRsp.ulRxUnderrunSlipCnt);
    printf("| RxOverrunSlipCnt                 : %u\n", TermStatsMcRsp.ulRxOverrunSlipCnt);
    printf("| RxLastVocoderType                : %u\n", TermStatsMcRsp.ulRxLastVocoderType);
    printf("| RxVocoderChangeCnt               : %u\n", TermStatsMcRsp.ulRxVocoderChangeCnt);
    printf("| RxMaxDetectedPdv                 : %u (in 125 us)\n", TermStatsMcRsp.ulRxMaxDetectedPdv);
    printf("| RxDecdrRate                      : %u\n", TermStatsMcRsp.ulRxDecdrRate);
    printf("| RxJitterCurrentDelay             : %u (in 125 us)\n", TermStatsMcRsp.ulRxJitterCurrentDelay);
    printf("| RxJitterEstimatedDelay           : %u (in 125 us)\n", TermStatsMcRsp.ulRxJitterEstimatedDelay);
    printf("| RxJitterClkDriftingDelta         : %u (in 125 us)\n", TermStatsMcRsp.lRxJitterClkDriftingDelta);
    printf("| RxJitterClkDriftingCorrectionCnt : %u\n", TermStatsMcRsp.ulRxJitterClkDriftingCorrectionCnt);
    printf("| RxJitterInitializationCnt        : %u\n", TermStatsMcRsp.ulRxJitterInitializationCnt);
    printf("| RxCircularBufferWriteErrCnt      : %u\n", TermStatsMcRsp.ulRxCircularBufferWriteErrCnt);
    printf("| RxApiEventCnt                    : %u\n", TermStatsMcRsp.ulRxApiEventCnt);
    printf("| TxCurrentVocoderType             : %u\n", TermStatsMcRsp.ulTxCurrentVocoderType);
    printf("| TxInPktCnt                       : %u\n", TermStatsMcRsp.ulTxInPktCnt);
    mOCT_UINT64TOA(szBuffer, TermStatsMcRsp.aulTxOutPktCnt);
    printf("| TxOutPktCnt                      : %s\n", szBuffer);
    mOCT_UINT64TOA(szBuffer, TermStatsMcRsp.aulTxOutByteCnt);
    printf("| TxOutByteCnt                     : %s\n", szBuffer);
    printf("| TxInBadPktPayloadCnt             : %u\n", TermStatsMcRsp.ulTxInBadPktPayloadCnt);
    printf("| TxTimestampGapCnt                : %u\n", TermStatsMcRsp.ulTxTimestampGapCnt);
    printf("| TxTdmWriteErrCnt                 : %u\n", TermStatsMcRsp.ulTxTdmWriteErrCnt);
    printf("| RxToneDetectedCnt                : %u\n", TermStatsMcRsp.ulRxToneDetectedCnt);
    printf("| RxToneRelayEventPktCnt           : %u\n", TermStatsMcRsp.ulRxToneRelayEventPktCnt);
    printf("| RxToneRelayUnsupportedCnt        : %u\n", TermStatsMcRsp.ulRxToneRelayUnsupportedCnt);
    printf("| TxToneRelayEventPktCnt           : %u\n", TermStatsMcRsp.ulTxToneRelayEventPktCnt);
    printf("| TxApiEventCnt                    : %u\n", TermStatsMcRsp.ulTxApiEventCnt);
    printf("| TxNoRtpEntryPktDropCnt           : %u\n", TermStatsMcRsp.ulTxNoRtpEntryPktDropCnt);
    printf("| ConnectionWaitAckFlag            : %u\n", TermStatsMcRsp.ulConnectionWaitAckFlag);
    printf("| RxMipsProtectionDropCnt          : %u\n", TermStatsMcRsp.ulRxMipsProtectionDropCnt);
    printf("| TxMipsProtectionDropCnt          : %u\n", TermStatsMcRsp.ulTxMipsProtectionDropCnt);
    printf("| CallTimerMsec                    : %u\n", TermStatsMcRsp.ulCallTimerMsec);
    printf("\n");

    *f_phVocTerm  = TermStatsMcRsp.ObjectGet.hObject;
    *f_pulGetMode = TermStatsMcRsp.ObjectGet.ulGetMode;
    
    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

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
                                                      tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_TONE_DETECTOR_CMD TermInfoToneDetectorCmd;
    tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_TONE_DETECTOR_RSP TermInfoToneDetectorRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                 CmdExecuteParms;
    tOCT_UINT32                                       ulResult;
    tOCT_UINT32                                       i;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_TONE_DETECTOR_CMD_DEF(&TermInfoToneDetectorCmd);
    TermInfoToneDetectorCmd.ToneInfoGet.hTerm      = f_hVocTerm;
    TermInfoToneDetectorCmd.ToneInfoGet.ulToneType = *f_pulToneType;
    TermInfoToneDetectorCmd.ToneInfoGet.ulGetMode  = *f_pulGetMode;
    mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_TONE_DETECTOR_CMD_SWAP(&TermInfoToneDetectorCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &TermInfoToneDetectorCmd;
    CmdExecuteParms.pRsp           = &TermInfoToneDetectorRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(TermInfoToneDetectorRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_TONE_DETECTOR_RSP_SWAP(&TermInfoToneDetectorRsp);

    /*
     * Print the information.
     */
    printf("+-- VOC TERM TONE DETECTOR INFORMATION (%08x-%08x-%08x) ----------\n",
            TermInfoToneDetectorRsp.ToneInfoGet.hTerm.aulHandle[0],
            TermInfoToneDetectorRsp.ToneInfoGet.hTerm.aulHandle[1],
            TermInfoToneDetectorRsp.ToneInfoGet.hTerm.aulHandle[2]);
    for (i = 0; i < TermInfoToneDetectorRsp.ulNumToneEntry; i++)
    {
        printf("| Tone Entry %u\n", i);
        printf("|  ToneType    : %u\n", TermInfoToneDetectorRsp.aToneEntry[i].ulToneType);
        printf("|  EventMask   : 0x%08x\n", TermInfoToneDetectorRsp.aToneEntry[i].ulEventMask);
        printf("|  BargeInFlag : %u\n", TermInfoToneDetectorRsp.aToneEntry[i].ulBargeInFlag);
    }
    printf("\n");

    *f_pulToneType = TermInfoToneDetectorRsp.ToneInfoGet.ulToneType;
    *f_pulGetMode  = TermInfoToneDetectorRsp.ToneInfoGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVocTermVqeInfo

Description:    Prints the VQE information of a voice termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_TERM_INFO_VQE_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVocTermVqeInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                             tOCTVC1_HANDLE             *f_phVocTerm,
                                             tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_VQE_CMD TermInfoVqeCmd;
    tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_VQE_RSP TermInfoVqeRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS       CmdExecuteParms;
    tOCT_UINT32                             ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_VQE_CMD_DEF(&TermInfoVqeCmd);
    TermInfoVqeCmd.ObjectGet.hObject   = *f_phVocTerm;
    TermInfoVqeCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_VQE_CMD_SWAP(&TermInfoVqeCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &TermInfoVqeCmd;
    CmdExecuteParms.pRsp           = &TermInfoVqeRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(TermInfoVqeRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_VQE_RSP_SWAP(&TermInfoVqeRsp);

    /*
     * Print the information.
     */
    printf("+-- VOC TERM VQE INFORMATION (%08x-%08x-%08x) --------------------\n",
            TermInfoVqeRsp.ObjectGet.hObject.aulHandle[0],
            TermInfoVqeRsp.ObjectGet.hObject.aulHandle[1],
            TermInfoVqeRsp.ObjectGet.hObject.aulHandle[2]);
    PrintVqeProfileInfo(&TermInfoVqeRsp.VqeProfile);
    printf("\n");

    *f_phVocTerm  = TermInfoVqeRsp.ObjectGet.hObject;
    *f_pulGetMode = TermInfoVqeRsp.ObjectGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintVocTermVqeStats

Description:    Prints the VQE statistics of a voice termination.

Note:           See the Vocallo Scheduled Process Media Processor (VSPMP)
                documentation for the cOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintVocTermVqeStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                              tOCTVC1_HANDLE             *f_phVocTerm,
                                              tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_CMD TermStatsVqeCmd;
    tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_RSP TermStatsVqeRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS        CmdExecuteParms;
    tOCT_UINT32                              ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_CMD_DEF(&TermStatsVqeCmd);
    TermStatsVqeCmd.ObjectGet.hObject   = *f_phVocTerm;
    TermStatsVqeCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_CMD_SWAP(&TermStatsVqeCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &TermStatsVqeCmd;
    CmdExecuteParms.pRsp           = &TermStatsVqeRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(TermStatsVqeRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_RSP_SWAP(&TermStatsVqeRsp);

    /*
     * Print the statistics.
     */
    printf("+-- VOC TERM VQE STATISTICS (%08x-%08x-%08x) ---------------------\n",
            TermStatsVqeRsp.ObjectGet.hObject.aulHandle[0],
            TermStatsVqeRsp.ObjectGet.hObject.aulHandle[1],
            TermStatsVqeRsp.ObjectGet.hObject.aulHandle[2]);    
    printf("| RxInputEnergyDbm0      : %d dBm0\n", TermStatsVqeRsp.lRxInputEnergyDbm0);
    printf("| TxVoiceActiveFlag      : %u\n", TermStatsVqeRsp.ulTxVoiceActiveFlag);
    printf("\n");

    *f_phVocTerm  = TermStatsVqeRsp.ObjectGet.hObject;
    *f_pulGetMode = TermStatsVqeRsp.ObjectGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}


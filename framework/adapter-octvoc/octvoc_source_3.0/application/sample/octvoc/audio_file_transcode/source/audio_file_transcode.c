/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: audio_file_transcode.c

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

    This samples demonstrates how to open a packet-to-packet voice channel to
    transcode voice file

    Block diagram:

    +---------+  +---------+  +---------+
    |  VOC    |->|  VOC    |  | Forward |
    |  TERM A |  |  TERM B |  |         | to Host
    |         |  |         |->|         |-------->
    |  G.711  |  |  G.711  |  |         |
    | (U-LAW) |<-| (A-LAW) |  |         |
    +---------+  +---------+  +---------+
                                                                                          
    |  SIDE A  || ------ SIDE B -------- |                                                                            

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 27374 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#define OCTVC1_OPT_DECLARE_DEFAULTS

/***************************  INCLUDE FILES  *********************************/

#include <stdio.h>
#include <string.h>

/* Vocallo API header files */
#include "vocallo/main/octvc1_main_api.h"
#include "vocallo/main/octvc1_main_api_swap.h"
#include "vocallo/main/octvc1_main_default.h"
#include "vocallo/main/octvc1_main_version.h"
#include "vocallo/cpp/octvc1_cpp_api.h"
#include "vocallo/cpp/octvc1_cpp_api_swap.h"
#include "vocallo/cpp/octvc1_cpp_default.h"
#include "vocallo/net/octvc1_net_api.h"
#include "vocallo/net/octvc1_net_api_swap.h"
#include "vocallo/net/octvc1_net_default.h"
#include "vocallo/pkt_api/octvc1_pkt_api.h"
#include "vocallo/pkt_api/octvc1_pkt_api_default.h"
#include "vocallo/vspmp_voc/octvc1_vspmp_voc_api.h"
#include "vocallo/vspmp_voc/octvc1_vspmp_voc_api_swap.h"
#include "vocallo/vspmp_voc/octvc1_vspmp_voc_default.h"

/* Octasic applications' common header files */
#include "oct_common_macro.h"

/* Vocallo samples' common header files */
#include "octvocsamples_pkt_api_session.h"
#include "octvocsamples_main_api_stats.h"

/* Verbose OCTVC1 return code */
#define OCTVC1_RC2STRING_DECLARE
#include "vocallo/octvc1_rc2string.h"

/***************************  DEFINES  ***************************************/

/*
 * Voice termination profile indexes.
 */
#define cOCTVOCSAMPLES_TERM_PROFILE_INDEX_A    0
#define cOCTVOCSAMPLES_TERM_PROFILE_INDEX_B    1
#define cOCTVOCSAMPLES_MAX_PACKET_SIZE      2048
#define COCTVOCSAMPLES_SAMPLES_PER_PACKET    320

/***************************  TYPE DEFINITIONS  ******************************/

/*
 * This structure contains application configuration data.
 */
typedef struct tOCTVOCSAMPLES_APP_CFG_TAG
{
    /* Packet API's physical network interfaces for commands and responses. */
    tOCT_UINT8          abyProcessorCtrlMacAddr[6];   /* Processor control port's MAC address. */
    tOCT_UINT8          abyVocalloCtrlMacAddr[6];     /* Vocallo control port's MAC address (port 0 or 1). */
    tOCT_INT8           achInputFileName[1024];       /* Input file name */
    tOCT_INT8           achOutputFileName[1024];      /* Output file name */
} tOCTVOCSAMPLES_APP_CFG, *tPOCTVOCSAMPLES_APP_CFG, **tPPOCTVOCSAMPLES_APP_CFG;

/*
 * This structure contains application context data.
 */
typedef struct tOCTVOCSAMPLES_APP_CTX_TAG
{
    tOCTVOCSAMPLES_PKT_API_INFO PktApiInfo;       /* Packet API information. */
    tOCTVC1_HANDLE              hVocTermA;        /* Voice termination A's handle. */
    tOCT_UINT32                 ulVocFifoIdA;     /* Voice termination A's fifo id. */
    tOCTVC1_HANDLE              hVocTermB;        /* Voice termination B's handle. */
    tOCTVC1_HANDLE              hVocForwardB;     /* Voice termination B's forward handle. */
    tOCT_UINT16                 usSeqNum;         /* RTP Sequence Number counter */
    tOCT_UINT32                 ulTimeStamp;      /* RTP Timestamp*/
} tOCTVOCSAMPLES_APP_CTX, *tPOCTVOCSAMPLES_APP_CTX, **tPPOCTVOCSAMPLES_APP_CTX;

/***************************  GLOBAL VARIABLES  ******************************/

/*
 * Application configuration data.
 *
 * Note: The values used in this sample are provided as a guide for supplying
 *       the real values in the actual system.
 */
tOCTVOCSAMPLES_APP_CFG g_AppCfg =
{
    /* Packet API's physical network interfaces for commands and responses. */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },          /* Processor control port's MAC address. */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },          /* Vocallo control port's MAC address (port 0 or 1). */
    { "../../common/media/audio/prompt0_ulaw.pcm" }, /* Input PCM File */
    { "prompt0_alaw.pcm" }                           /* Output PCM File */
};

/*
 * Application context data.
 */
tOCTVOCSAMPLES_APP_CTX g_AppCtx;

/***************************  FUNCTION PROTOTYPES  ***************************/

static int CloseSideA(void);
static int CloseSideB(void);

/***************************  PRIVATE FUNCTIONS  *****************************/
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       CreateSideA

Description:    Creates side A.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int CreateSideA(void)
{

    /*************************************************************************\
     * Set the media-coder parameters of the voice termination profile A.
    \*************************************************************************/
    {
        tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD ModuleModifyProfileMcCmd;
        tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_RSP ModuleModifyProfileMcRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
        tOCT_UINT32                                        ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD_DEF(&ModuleModifyProfileMcCmd);
        ModuleModifyProfileMcCmd.ulProfileIndex                             = cOCTVOCSAMPLES_TERM_PROFILE_INDEX_A;
        ModuleModifyProfileMcCmd.ulRestoreDefaultFlag                       = cOCT_TRUE;
        ModuleModifyProfileMcCmd.McProfile.ulTxEnableSilenceSuppressionFlag = cOCT_FALSE;
        ModuleModifyProfileMcCmd.McProfile.ulPcmLaw                         = cOCTVC1_VSPMP_VOC_PCM_ENUM_LAW_U;
        mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD_SWAP(&ModuleModifyProfileMcCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &ModuleModifyProfileMcCmd;
        CmdExecuteParms.pRsp           = &ModuleModifyProfileMcRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(ModuleModifyProfileMcRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CID failed (Side A), rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
    }

    /*************************************************************************\
     * Open voice termination A.
    \*************************************************************************/
    {
        tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD TermOpenCmd;
        tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_RSP TermOpenRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS   CmdExecuteParms;
        tOCT_UINT32                         ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD_DEF(&TermOpenCmd);
        TermOpenCmd.ulProfileIndex          = cOCTVOCSAMPLES_TERM_PROFILE_INDEX_A;
        TermOpenCmd.ulOperState             = cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_VOICE;
        TermOpenCmd.ulRxExpectedVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64;
        TermOpenCmd.ulTxVocoderType         = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64;
        TermOpenCmd.aulAllowedVocoders[mOCTVC1_GET_VOCMASK_INDEX(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64)]
                                            |= mOCTVC1_GET_VOCMASK_BIT(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64);
        
        /*
         * Activating ulPktTestMode: this means that a packet gets processed 
         * as soon as it arrives but Packet Loss Concealment and de-jittering 
         * are deactivated
         */
        TermOpenCmd.ulPktTestModeFlag        = cOCT_TRUE;
        mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD_SWAP(&TermOpenCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &TermOpenCmd;
        CmdExecuteParms.pRsp           = &TermOpenRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(TermOpenRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CID failed (Side A), rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_RSP_SWAP(&TermOpenRsp);

        /*
         * Save the handle of the opened voice termination.
         */
        g_AppCtx.hVocTermA = TermOpenRsp.hTerm;
        g_AppCtx.ulVocFifoIdA = TermOpenRsp.ulFifoId;
    }

   return 0;

ErrorHandling:
    CloseSideA();
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       CreateSideB

Description:    Creates side B.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int CreateSideB(void)
{
    tOCT_UINT32        ulVocForwardFifoId;

    /*************************************************************************\
     * Set the media-coder parameters of the voice termination profile B.
    \*************************************************************************/
    {
        tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD ModuleModifyProfileMcCmd;
        tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_RSP ModuleModifyProfileMcRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
        tOCT_UINT32                                        ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD_DEF(&ModuleModifyProfileMcCmd);
        ModuleModifyProfileMcCmd.ulProfileIndex                             = cOCTVOCSAMPLES_TERM_PROFILE_INDEX_B;
        ModuleModifyProfileMcCmd.ulRestoreDefaultFlag                       = cOCT_TRUE;
        ModuleModifyProfileMcCmd.McProfile.ulTxEnableSilenceSuppressionFlag = cOCT_FALSE;
        ModuleModifyProfileMcCmd.McProfile.ulPcmLaw                         = cOCTVC1_VSPMP_VOC_PCM_ENUM_LAW_A;
        mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD_SWAP(&ModuleModifyProfileMcCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &ModuleModifyProfileMcCmd;
        CmdExecuteParms.pRsp           = &ModuleModifyProfileMcRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(ModuleModifyProfileMcRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CID failed (Side B), rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
    }

    /*************************************************************************\
     * Open voice termination B.
    \*************************************************************************/
    {
        tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD TermOpenCmd;
        tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_RSP TermOpenRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS   CmdExecuteParms;
        tOCT_UINT32                         ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD_DEF(&TermOpenCmd);
        TermOpenCmd.ulProfileIndex          = cOCTVOCSAMPLES_TERM_PROFILE_INDEX_B;
        TermOpenCmd.ulOperState             = cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_VOICE;
        TermOpenCmd.ulRxExpectedVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64;
        TermOpenCmd.ulTxVocoderType         = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64;
        TermOpenCmd.aulAllowedVocoders[mOCTVC1_GET_VOCMASK_INDEX(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64)]
                                            |= mOCTVC1_GET_VOCMASK_BIT(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64);
        
        /*
         * Activating ulPktTestMode: this means that a packet gets processed 
         * as soon as it arrives but Packet Loss Concealment and de-jittering 
         * are deactivated
         */                                    
        TermOpenCmd.ulPktTestModeFlag        = cOCT_TRUE;
        mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD_SWAP(&TermOpenCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &TermOpenCmd;
        CmdExecuteParms.pRsp           = &TermOpenRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(TermOpenRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CID failed (Side A1), rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_RSP_SWAP(&TermOpenRsp);

        /*
         * Save the handle of the opened voice termination.
         */
        g_AppCtx.hVocTermB = TermOpenRsp.hTerm;
    }

    /*************************************************************************\
     * Open Forward B
    \*************************************************************************/
    {
        tOCTVC1_CPP_MSG_FORWARD_OPEN_CMD    ForwardOpenCmd;
        tOCTVC1_CPP_MSG_FORWARD_OPEN_RSP    ForwardOpenRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS   CmdExecuteParms;
        tOCT_UINT32                         ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_CPP_MSG_FORWARD_OPEN_CMD_DEF(&ForwardOpenCmd);
        ForwardOpenCmd.hDestObj.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
        mOCTVC1_CPP_MSG_FORWARD_OPEN_CMD_SWAP(&ForwardOpenCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &ForwardOpenCmd;
        CmdExecuteParms.pRsp           = &ForwardOpenRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(ForwardOpenRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_CPP_MSG_FORWARD_OPEN_CID failed (Side A), rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_CPP_MSG_FORWARD_OPEN_RSP_SWAP(&ForwardOpenRsp);

        /*
         * Save the handle of the opened voice termination.
         */
        g_AppCtx.hVocForwardB = ForwardOpenRsp.hForward;
        ulVocForwardFifoId = ForwardOpenRsp.ulFifoId;
    }

    /*************************************************************************\
     * Change destination of term
    \*************************************************************************/
    {
        tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_DEST_CMD TermModifyDestCmd;
        tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_DEST_RSP TermModifyDestRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS   CmdExecuteParms;
        tOCT_UINT32                         ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_DEST_CMD_DEF(&TermModifyDestCmd);
        TermModifyDestCmd.hTerm = g_AppCtx.hVocTermB;
        TermModifyDestCmd.ulTermPort = 1;
        TermModifyDestCmd.hDestObj = g_AppCtx.hVocForwardB;
        TermModifyDestCmd.ulDestObjFifoId = ulVocForwardFifoId;
        TermModifyDestCmd.ulDestObjPort = 0;
        mOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_DEST_CMD_SWAP(&TermModifyDestCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &TermModifyDestCmd;
        CmdExecuteParms.pRsp           = &TermModifyDestRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(TermModifyDestRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CID failed (Side A1), rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_DEST_RSP_SWAP(&TermModifyDestRsp);

    }

    return 0;

ErrorHandling:
    CloseSideA();
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       CloseSideA

Description:    Closes side A.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int CloseSideA(void)
{

    /*************************************************************************\
     * Close voice termination A.
    \*************************************************************************/

    if (cOCTVC1_HANDLE_INVALID != g_AppCtx.hVocTermA.aulHandle[0])
    {
        tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD TermCloseCmd;
        tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_RSP TermCloseRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
        tOCT_UINT32                          ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD_DEF(&TermCloseCmd);
        TermCloseCmd.hTerm = g_AppCtx.hVocTermA;
        mOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD_SWAP(&TermCloseCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &TermCloseCmd;
        CmdExecuteParms.pRsp           = &TermCloseRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(TermCloseRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CID failed (Side A1), rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
        g_AppCtx.hVocTermA.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
    }

    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       CloseSideB

Description:    Closes side B.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int CloseSideB(void)
{

    /*************************************************************************\
     * Close forward B.
    \*************************************************************************/

    if (cOCTVC1_HANDLE_INVALID != g_AppCtx.hVocForwardB.aulHandle[0])
    {
        tOCTVC1_CPP_MSG_FORWARD_CLOSE_CMD ForwardCloseCmd;
        tOCTVC1_CPP_MSG_FORWARD_CLOSE_CMD ForwardCloseRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;
        tOCT_UINT32                       ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_CPP_MSG_FORWARD_CLOSE_CMD_DEF(&ForwardCloseCmd);
        ForwardCloseCmd.hForward     = g_AppCtx.hVocForwardB;
        mOCTVC1_CPP_MSG_FORWARD_CLOSE_CMD_SWAP(&ForwardCloseCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &ForwardCloseCmd;
        CmdExecuteParms.pRsp           = &ForwardCloseRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(ForwardCloseRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_CPP_MSG_FORWARD_CLOSE_CID failed (Side A), rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
        g_AppCtx.hVocForwardB.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
    }

    /*************************************************************************\
     * Close voice termination B.
    \*************************************************************************/

    if (cOCTVC1_HANDLE_INVALID != g_AppCtx.hVocTermB.aulHandle[0])
    {
        tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD TermCloseCmd;
        tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_RSP TermCloseRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
        tOCT_UINT32                          ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD_DEF(&TermCloseCmd);
        TermCloseCmd.hTerm = g_AppCtx.hVocTermB;
        mOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD_SWAP(&TermCloseCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &TermCloseCmd;
        CmdExecuteParms.pRsp           = &TermCloseRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(TermCloseRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CID failed (Side A1), rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
        g_AppCtx.hVocTermB.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
    }
    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       ConnectTerms

Description:    Connects the two voice terminations (A and B).

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int ConnectTerms(void)
{
    {
        tOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CMD TermConnectCmd;
        tOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_RSP TermConnectRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS      CmdExecuteParms;
        tOCT_UINT32                            ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CMD_DEF(&TermConnectCmd);
        TermConnectCmd.hTermFirst  = g_AppCtx.hVocTermA;
        TermConnectCmd.hTermSecond = g_AppCtx.hVocTermB;
        mOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CMD_SWAP(&TermConnectCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &TermConnectCmd;
        CmdExecuteParms.pRsp           = &TermConnectRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(TermConnectRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
    }

    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       ForwardAddDest

Description:    Add destination of the forward object (host)

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int ForwardAddDest(void)
{
    {
        tOCTVC1_CPP_MSG_MODULE_ADD_DEST_CMD        AddDestCmd;
        tOCTVC1_CPP_MSG_MODULE_ADD_DEST_RSP        AddDestRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS        CmdExecuteParms;
        tOCT_UINT32                                ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_CPP_MSG_MODULE_ADD_DEST_CMD_DEF(&AddDestCmd);

        AddDestCmd.hCppObj = g_AppCtx.hVocForwardB;
        AddDestCmd.ulCppObjPort = 1;
        /*
         * We don't have to set a value for ulDestObjFifoId since the 
         * destination is not a Vocallo object. We are re-using the 
         * ulDestObjFifoId parameter here to set the "channel ID" to 1; if 
         * mutiple files are transcoded at once we can use this field to 
         * identify where the data belongs.
         */
        AddDestCmd.ulDestObjFifoId = 1; 

        memcpy(&AddDestCmd.SrcMacAddress.abyMacAddress, &g_AppCfg.abyVocalloCtrlMacAddr, sizeof(g_AppCfg.abyVocalloCtrlMacAddr));
        memcpy(&AddDestCmd.DestMacAddress.abyMacAddress, &g_AppCfg.abyProcessorCtrlMacAddr, sizeof(g_AppCfg.abyProcessorCtrlMacAddr));
        
        mOCTVC1_CPP_MSG_MODULE_ADD_DEST_CMD_SWAP(&AddDestCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &AddDestCmd;
        CmdExecuteParms.pRsp           = &AddDestRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(AddDestRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_CPP_MSG_MODULE_ADD_DEST_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
    }

    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       DisconnectTerms

Description:    Disconnects both voice terminations (A and B).

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int DisconnectTerms(void)
{
    if (cOCTVC1_HANDLE_INVALID != g_AppCtx.hVocTermA.aulHandle[0])
    {
        tOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CMD TermDisconnectCmd;
        tOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_RSP TermDisconnectRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS         CmdExecuteParms;
        tOCT_UINT32                               ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CMD_DEF(&TermDisconnectCmd);
        TermDisconnectCmd.hTerm = g_AppCtx.hVocTermA;
        mOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CMD_SWAP(&TermDisconnectCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &TermDisconnectCmd;
        CmdExecuteParms.pRsp           = &TermDisconnectRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(TermDisconnectRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CID (Side A) failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
    }

    if (cOCTVC1_HANDLE_INVALID != g_AppCtx.hVocTermB.aulHandle[0])
    {
        tOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CMD TermDisconnectCmd;
        tOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_RSP TermDisconnectRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS         CmdExecuteParms;
        tOCT_UINT32                               ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CMD_DEF(&TermDisconnectCmd);
        TermDisconnectCmd.hTerm = g_AppCtx.hVocTermB;
        mOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CMD_SWAP(&TermDisconnectCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &TermDisconnectCmd;
        CmdExecuteParms.pRsp           = &TermDisconnectRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(TermDisconnectRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CID (Side B) failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
    }

    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       SendPkt

Description:    This function encapsultes the data provided in argument into 
                a VocalloNet_Data_Packet_D packet and sends it to a VSPMP 
                termination.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
static int SendPkt( tOCT_UINT8 *f_pbyDataToSend, tOCT_UINT32 f_ulDataByteLength)
{
    tOCT_UINT32   ulResult;
    
    tOCTVC1_PKT_API_DATA_SEND_PARMS    DataSendParms;

    tOCTVOCNET_PKT_DATA_D_HEADER * pHdrFormatD;
    tOCT_UINT8   abyBuffer[ cOCTVOCSAMPLES_MAX_PACKET_SIZE ] = {0};
    tOCT_UINT8 * pbyData;
    tOCT_UINT32  ulPktByteLength = 0;

    pHdrFormatD = (tOCTVOCNET_PKT_DATA_D_HEADER *)&abyBuffer[ 0 ];

    /*
     * Set voice termination A as the destination logical object. We first set
     * the handle, then the packet port and the FIFO ID. 
     */
    memcpy(pHdrFormatD->VocNetHeader.hLogicalObj.aulHandle, &g_AppCtx.hVocTermA, sizeof(tOCTVC1_HANDLE));
    mOCTVC1_HANDLE_SWAP( (tOCTVC1_HANDLE*)&pHdrFormatD->VocNetHeader.hLogicalObj);
    
    pHdrFormatD->VocNetHeader.ulLogicalObjPktPort = mOCTVC1_SWAP32_IF_LE(0);
    pHdrFormatD->VocNetHeader.ulDestFifoId        = mOCTVC1_SWAP32_IF_LE(g_AppCtx.ulVocFifoIdA);    

    /*
     * ul_Rtp_PktType_Pad_Offset is a 32 bit filed used to indicate if the 
     * packet is a valid RTP packet (bit[31]), the packet encoding type 
     * (bits[30:22]), the padding size (bits[21:14) and the RTP payload offset
     * (bits[10:0]). Since our terminations are using the test mode 
     * (ulPktTestModeFlag == TRUE), we only set the packet encoding type.
     */
    pHdrFormatD->ul_Rtp_PktType_Pad_Offset = mOCTVC1_SWAP32_IF_LE( ((cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_U_LAW & 0x1ff) << 22) );

    /*
     * Since we are not building a valid RTP packet, we only set the Sequence
     * Number (bits[15:0]) and the Timestamp.
     */    
    pHdrFormatD->aulRtp[0] = mOCTVC1_SWAP32_IF_LE( g_AppCtx.usSeqNum );
    pHdrFormatD->aulRtp[1] = mOCTVC1_SWAP32_IF_LE( g_AppCtx.ulTimeStamp );
    pHdrFormatD->aulRtp[2] = mOCTVC1_SWAP32_IF_LE( 0 );

    /*
     * Initialize the packet byte length
     */
    ulPktByteLength = sizeof(tOCTVOCNET_PKT_DATA_D_HEADER);

    /*
     * Set the payload pointer.
     */
    pbyData = (tOCT_UINT8*)(pHdrFormatD + 1);

    /*
     * Copy data into packet payload and update packet byte length
     */
    memcpy(pbyData, f_pbyDataToSend, f_ulDataByteLength);
    ulPktByteLength += f_ulDataByteLength;

    /*
     * Set default values 
     */
    mOCTVC1_PKT_API_DATA_SEND_PARMS_DEF( &DataSendParms );

    DataSendParms.ulFormat = cOCTVOCNET_PKT_FORMAT_D;    /* cOCTVOCNET_PKT_FORMAT_ */
    DataSendParms.pData = abyBuffer;
    DataSendParms.ulLength = ulPktByteLength;

    /*
     * Send the packet
     */
    ulResult = OctVc1PktApiCnctDataSend(g_AppCtx.PktApiInfo.pPktApiCnct, &DataSendParms);
    if (cOCTVC1_RC_OK != ulResult)
    {            
        fprintf(stderr, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CID (Side B) failed, rc = 0x%08x\n", ulResult);
        fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
        goto ErrorHandling;
    }


    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       RcvPkt

Description:    This function receives a VocalloNet_Data_Packet_D packet and 
                returns the extracted payload.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
static int RcvPkt(tOCT_UINT8 *f_pbyRcvData, tOCT_UINT32 f_ulExpDataByteLength)
{
    tOCT_UINT32        ulResult;
    tOCT_UINT8        abyPktBuffer[ cOCTVOCSAMPLES_MAX_PACKET_SIZE ] = {0};
    tOCTVOCNET_PKT_DATA_D_HEADER * pHdrFormatD;
    tOCT_UINT8       *pPayload;
    tOCT_UINT32        ulPayloadByteLength;
    
    tOCTVC1_PKT_API_INST_RECV_PARMS    RecvParms;

    /*
     * Set default values 
     */
    mOCTVC1_PKT_API_INST_RECV_PARMS_DEF( &RecvParms );

    /*
     * Prepare command data.
     */
    RecvParms.PktRcvMask = cOCTVC1_PKT_API_RCV_MASK_DATA;
    RecvParms.pPayload = abyPktBuffer;
    RecvParms.ulMaxPayloadLength = sizeof(abyPktBuffer);
    RecvParms.ulTimeoutMs = 100;

    /*
     * Receive the packet
     */
    ulResult = OctVc1PktApiInstRecv(g_AppCtx.PktApiInfo.pPktApiInst, &RecvParms);
    if ( cOCTVC1_RC_OK != ulResult )
    {            
        fprintf(stderr, "Error: cOCTVC1_PKT_API_RC_TIMEOUT failed, rc = 0x%08x\n", ulResult);
        fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
        goto ErrorHandling;
    }

    pHdrFormatD = (tOCTVOCNET_PKT_DATA_D_HEADER*)abyPktBuffer;

    pPayload = (tOCT_UINT8*)pHdrFormatD + sizeof(tOCTVOCNET_PKT_DATA_D_HEADER);

    ulPayloadByteLength = RecvParms.ulRcvPayloadLength - sizeof(tOCTVOCNET_PKT_DATA_D_HEADER);

    if ( ulPayloadByteLength != f_ulExpDataByteLength )
    {
        fprintf(stderr, "Error: bad packet length");
        goto ErrorHandling;
    }

    memcpy(f_pbyRcvData, pPayload, f_ulExpDataByteLength);

    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       TranscodeFile

Description:    

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
static int TranscodeFile(void)
{

    tOCT_UINT8    abyTranscodingData[COCTVOCSAMPLES_SAMPLES_PER_PACKET];

    FILE *pFileRead, *pFileWrite;

    pFileRead = fopen( g_AppCfg.achInputFileName, "rb" );
    pFileWrite = fopen( g_AppCfg.achOutputFileName, "wb");

    if ( pFileRead == NULL || pFileWrite == NULL )
    {
        fprintf(stderr, "Error: file open");
        goto ErrorHandling;
    }

    /*
     * Initialize RTP Sequence Number and Timestamp
     */
    g_AppCtx.usSeqNum = 0;
    g_AppCtx.ulTimeStamp = 0;

    /*
     * Transcode the file.
     */
    while (fread(abyTranscodingData, 1, COCTVOCSAMPLES_SAMPLES_PER_PACKET, pFileRead) == COCTVOCSAMPLES_SAMPLES_PER_PACKET )
    {

        if ( 0 != SendPkt(abyTranscodingData, COCTVOCSAMPLES_SAMPLES_PER_PACKET))
        {
            goto ErrorHandling;
        }

        if ( 0 != RcvPkt(abyTranscodingData, COCTVOCSAMPLES_SAMPLES_PER_PACKET))
        {
            goto ErrorHandling;
        }

        fwrite(abyTranscodingData, 1, COCTVOCSAMPLES_SAMPLES_PER_PACKET, pFileWrite);

        g_AppCtx.usSeqNum ++;
        g_AppCtx.ulTimeStamp += COCTVOCSAMPLES_SAMPLES_PER_PACKET;
    }

     fclose(pFileRead);
     fclose(pFileWrite);
    
     return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       InitApplication

Description:    Performs initialization tasks required by the application.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int InitApplication(void)
{
    tOCT_UINT32 ulResult;

    /*
     * Initialize all handles to invalid.
     */
    g_AppCtx.hVocTermA.aulHandle[0]     = cOCTVC1_HANDLE_INVALID;
    g_AppCtx.hVocTermB.aulHandle[0]     = cOCTVC1_HANDLE_INVALID;
    g_AppCtx.hVocForwardB.aulHandle[0]  = cOCTVC1_HANDLE_INVALID;
    g_AppCtx.ulVocFifoIdA                = 0;

    /*
     * Open a transport packet API session.
     */
    ulResult = OctVocSamplesOpenPktApiSession(&g_AppCtx.PktApiInfo,
                                              g_AppCfg.abyProcessorCtrlMacAddr,
                                              g_AppCfg.abyVocalloCtrlMacAddr);
    if (cOCTVC1_RC_OK != ulResult)
    {
        fprintf(stderr, "Error: OctVocSamplesOpenPktApiSession() failed, rc = 0x%08x\n", ulResult);
        fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
        goto ErrorHandling;
    }

    /*
     * Print the version of Vocallo in use on the device.
     */
    ulResult = OctVocSamplesPrintModuleVersionInfo(g_AppCtx.PktApiInfo.pPktApiSess);
    if (cOCTVC1_RC_OK != ulResult)
    {
        fprintf(stderr, "Error: OctVocSamplesPrintModuleVersionInfo() failed, rc = 0x%08x\n", ulResult);
        fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
        return -1;
    }
    
    /*
     * Print the info for the device.
     */
    ulResult = OctVocSamplesPrintDeviceInfo(g_AppCtx.PktApiInfo.pPktApiSess);
    if (cOCTVC1_RC_OK != ulResult)
    {
        fprintf(stderr, "Error: OctVocSamplesPrintDeviceInfo() failed, rc = 0x%08x\n", ulResult);
        fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
        return -1;
    }

    /*
     * Free the resources previously allocated by the CPP, VSPMP and NET APIs.
     */
    {
        tOCTVC1_MAIN_MSG_MODULE_CLEANUP_API_RESOURCE_CMD ModuleCleanupApiResourceCmd;
        tOCTVC1_MAIN_MSG_MODULE_CLEANUP_API_RESOURCE_RSP ModuleCleanupApiResourceRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                CmdExecuteParms;

        /*
         * Prepare command data.
         */
        mOCTVC1_MAIN_MSG_MODULE_CLEANUP_API_RESOURCE_CMD_DEF(&ModuleCleanupApiResourceCmd);
        mOCTVC1_MAIN_MSG_MODULE_CLEANUP_API_RESOURCE_CMD_SWAP(&ModuleCleanupApiResourceCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &ModuleCleanupApiResourceCmd;
        CmdExecuteParms.pRsp           = &ModuleCleanupApiResourceRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(ModuleCleanupApiResourceRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            fprintf(stderr, "Error: cOCTVC1_MAIN_MSG_MODULE_CLEANUP_API_RESOURCE_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
    }

    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       ExitApplication

Description:    Frees any resources used by the application.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static void ExitApplication(void)
{
    tOCT_UINT32 ulResult;

    /*
     * Close the packet API session.
     */
    ulResult = OctVocSamplesClosePktApiSession(&g_AppCtx.PktApiInfo);
    if (cOCTVC1_RC_OK != ulResult)
    {
        fprintf(stderr, "Error: OctVocSamplesClosePktApiSession() failed, rc = 0x%08x\n", ulResult);
        fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
    }
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       main

Description:    Main program.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int main(int argc, char *argv[])
{
    /*
     * Display application version information.
     */
    mOCT_PRINT_APP_VERSION_INFO("audio_file_transcode",
                                ((cOCTVC1_MAIN_VERSION_ID >> 25 ) & 0x7F),
                                ((cOCTVC1_MAIN_VERSION_ID >> 18)  & 0x7F),
                                ((cOCTVC1_MAIN_VERSION_ID >> 11)  & 0x7F));

    /*
     * Perform initialization tasks required by the application.
     */
    if (0 != InitApplication())
    {
        return 1;
    }

    /*
     * Create the packet-to-packet voice transcoding channel.
     */
    if ((0 != CreateSideA())       ||
        (0 != CreateSideB())       ||
        (0 != ConnectTerms())      ||
        (0 != ForwardAddDest()))
    {
        goto ErrorHandling;
    }

    printf("Starting to transcode file...\n");
    
    /*
     * Send file through D packet to the Vocallo
     * Record received D packet and write to a new file
     */
    if ( 0 != TranscodeFile())
    {
        goto ErrorHandling;
    }

    /*
     * Wait for the user to quit the application.
     */
    printf("File transcoded, press [Enter] to quit the application\n");
    getchar();

    /*
     * Close the packet-to-packet voice transcoding channel.
     */
    DisconnectTerms();
    CloseSideA();
    CloseSideB();

    /*
     * Free any resources used by the application.
     */
    ExitApplication();

    return 0;

ErrorHandling:
    ExitApplication();

    return 1;
}


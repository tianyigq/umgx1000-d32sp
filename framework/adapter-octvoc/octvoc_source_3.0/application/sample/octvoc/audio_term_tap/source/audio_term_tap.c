/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: audio_term_tap.c

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

    This sample demonstrates how to tap an audio termination.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#define OCTVC1_OPT_DECLARE_DEFAULTS

/***************************  INCLUDE FILES  *********************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Vocallo API header files */
#include "vocallo/main/octvc1_main_api.h"
#include "vocallo/main/octvc1_main_default.h"
#include "vocallo/main/octvc1_main_api_swap.h"
#include "vocallo/main/octvc1_main_version.h"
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

/* Maximum number of terminations to list with VspMpVocTermList() */
#define cOCTVOCSAMPLES_LIST_MAX_NUM_TERM 8

/***************************  TYPE DEFINITIONS  ******************************/
/*
 * VSPMP Voc termination info used to retrieve the stats.
 */
typedef struct tVSPMP_VOC_TERM_ENTRY
{
    tOCTVC1_HANDLE    hTerm;
    tOCT_UINT32        ulTdmFlag;

}tVSPMP_VOC_TERM_ENTRY;

/*
 * This structure contains application configuration data.
 */
typedef struct tOCTVOCSAMPLES_APP_CFG_TAG
{
    /* Packet API's physical network interfaces for commands and responses. */
    tOCT_UINT8                  abyProcessorCtrlMacAddr[cOCTVC1_PKT_API_MAC_ADDR_SIZE];   /* Processor control port's MAC address. */
    tOCT_UINT8                  abyVocalloCtrlMacAddr[cOCTVC1_PKT_API_MAC_ADDR_SIZE];     /* Vocallo control port's MAC address (port 0 or 1). */
}tOCTVOCSAMPLES_APP_CFG, *tPOCTVOCSAMPLES_APP_CFG, **tPPOCTVOCSAMPLES_APP_CFG;

/*
 * This structure contains application context data.
 */
typedef struct tOCTVOCSAMPLES_APP_CTX_TAG
{    
    tOCTVOCSAMPLES_PKT_API_INFO PktApiInfo;     /* Packet API information. */
} tOCTVOCSAMPLES_APP_CTX, *tPOCTVOCSAMPLES_APP_CTX, **tPPOCTVOCSAMPLES_APP_CTX;

/***************************  GLOBAL VARIABLES  ******************************/

/*
 * Application configuration data.
 */
tOCTVOCSAMPLES_APP_CFG g_AppCfg =
{
    /* Packet API's physical network interfaces for commands and responses. */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },                           /* Processor control port's MAC address. */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }                           /* Vocallo control port's MAC address (port 0 or 1). */
};

/*
 * Application context data.
 */
tOCTVOCSAMPLES_APP_CTX g_AppCtx;

/***************************  PRIVATE FUNCTIONS  *****************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       VspMpVocTermList

Description:    Starts recording the tap buffers on the voice termination.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int VspMpVocTermList( tVSPMP_VOC_TERM_ENTRY * f_aVocTermEntry, tOCT_UINT32 * f_pulNumVocTerm )
{
    tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD        InfoCmd;
    tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RSP        InfoRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS          CmdExecute;
    tOCT_UINT32                                ulResult;
    tOCT_UINT32                                ulIdx = 0;
       
    /*************************************************************************\
     * Init the first command to retrieve the first VSPMP termination
    \*************************************************************************/
    mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD_DEF( &InfoCmd );
    mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD_SWAP( &InfoCmd );

    do
    {
        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecute);
        CmdExecute.pCmd           = &InfoCmd;
        CmdExecute.pRsp           = &InfoRsp;
        CmdExecute.ulMaxRspLength = sizeof(InfoRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecute);
        if (cOCTVC1_RC_OK != ulResult)
        {
            fprintf(stderr, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            break;
        }
        else
        {
            mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RSP_SWAP( &InfoRsp );

            /* Store the termination info in the array.
             */
            f_aVocTermEntry[ulIdx].hTerm = InfoRsp.ObjectGet.hObject;
            if ( InfoRsp.ulRxTsstId == 0xFFFFFFFF )
            {
                f_aVocTermEntry[ulIdx].ulTdmFlag = cOCT_FALSE;
            }
            else
            {
                f_aVocTermEntry[ulIdx].ulTdmFlag = cOCT_TRUE;
            }
            
            /* Printing the termination info
             */
            printf("Idx %u => hTerm ={0x%08x:0x%08x:0x%08x}, ulTdmFlag=%u]\n", ulIdx, f_aVocTermEntry[ulIdx].hTerm.aulHandle[0], f_aVocTermEntry[ulIdx].hTerm.aulHandle[1], f_aVocTermEntry[ulIdx].hTerm.aulHandle[2], f_aVocTermEntry[ulIdx].ulTdmFlag );

            /* Move to the next entry.
             */
            ulIdx++;

            /* Exit loop if array is full.
            */
            if ( cOCTVOCSAMPLES_LIST_MAX_NUM_TERM == ulIdx )
            {
                printf("Vocallo terminations array is full.\n");
                break;
            }
            mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD_DEF( &InfoCmd );
            memcpy( &InfoCmd.ObjectGet, &InfoRsp.ObjectGet, sizeof(InfoRsp.ObjectGet));

            mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD_SWAP( &InfoCmd );
        }

    }while ( InfoRsp.ObjectGet.ulGetMode != cOCTVC1_OBJECT_CURSOR_ENUM_DONE );

    *f_pulNumVocTerm = ulIdx;

    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       StartTapBuffer

Description:    Starts recording the tap buffers on the voice termination.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int StartTapBuffer(tOCTVC1_HANDLE f_hVocTerm)
{
    /*************************************************************************\
     * Start the recording of the tap buffer.
    \*************************************************************************/
    {
        tOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_CMD   VocTermTapStartCmd;
        tOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_RSP   VocTermTapStartRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS          CmdExecute;
        tOCT_UINT32                                ulResult;

        mOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_CMD_DEF(&VocTermTapStartCmd);
        VocTermTapStartCmd.hTerm            = f_hVocTerm;
        VocTermTapStartCmd.ulTapDataMask    = (cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_TX_INPUT |
                                               cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_TX_OUTPUT |
                                               cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_RX_BEFORE_EC |
                                               cOCTVC1_VSPMP_VOC_TAP_DATA_MASK_RX_OUTPUT );
        VocTermTapStartCmd.ulDurationMs     = 30000;
        VocTermTapStartCmd.ulWrapEnableFlag = cOCT_TRUE;
        mOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_CMD_SWAP(&VocTermTapStartCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecute);
        CmdExecute.pCmd           = &VocTermTapStartCmd;
        CmdExecute.pRsp           = &VocTermTapStartRsp;
        CmdExecute.ulMaxRspLength = sizeof(VocTermTapStartRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecute);
        if (cOCTVC1_RC_OK != ulResult)
        {
            fprintf(stderr, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
    }

    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       StopTapBuffer

Description:    Stops the prompt buffer that is currently playing.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int StopTapBuffer(tOCTVC1_HANDLE f_hVocTerm)
{
    /*************************************************************************\
     * Stop the recording of the tap buffer.
    \*************************************************************************/
    {
        tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CMD VocTermTapStopCmd;
        tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_RSP VocTermTapStopRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS       CmdExecute;
        tOCT_UINT32                             ulResult;

        mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CMD_DEF(&VocTermTapStopCmd);
        VocTermTapStopCmd.hTerm = f_hVocTerm;
        mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CMD_SWAP(&VocTermTapStopCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecute);
        CmdExecute.pCmd           = &VocTermTapStopCmd;
        CmdExecute.pRsp           = &VocTermTapStopRsp;
        CmdExecute.ulMaxRspLength = sizeof(VocTermTapStopRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecute);
        if (cOCTVC1_RC_OK != ulResult)
        {
            fprintf(stderr, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
    }

    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       ReadTapBuffer

Description:    Read the content of the Tap buffer.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static void ReadTapBuffer(const char* f_pszTapFileName, tOCTVC1_HANDLE f_hVocTerm)
{
    tOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CMD VocTermTapReadCmd;
    tOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_RSP VocTermTapReadRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS       CmdExecute;
    tOCT_UINT32                             ulResult;
    FILE*                                    pfTapData;

    pfTapData = fopen(f_pszTapFileName, "wb");

    do
    {
        mOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CMD_DEF(&VocTermTapReadCmd);
        VocTermTapReadCmd.hTerm            = f_hVocTerm;
        VocTermTapReadCmd.ulReadByteOffset = ftell(pfTapData);
        mOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CMD_SWAP(&VocTermTapReadCmd);
        
        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecute);
        CmdExecute.pCmd           = &VocTermTapReadCmd;
        CmdExecute.pRsp           = &VocTermTapReadRsp;
        CmdExecute.ulMaxRspLength = sizeof(VocTermTapReadRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecute);
        if (cOCTVC1_RC_OK != ulResult)
        {    
            fprintf(stderr, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            break;
        }

        mOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_RSP_SWAP(&VocTermTapReadRsp);

        if(0 != VocTermTapReadRsp.ulNumBytesRead)
        {
            fwrite(VocTermTapReadRsp.abyReadData, 1, VocTermTapReadRsp.ulNumBytesRead, pfTapData);
        }
    
    }while(!VocTermTapReadRsp.ulEofFlag);

    fclose(pfTapData);
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       InitApplication

Description:    Performs initialization tasks required by the application.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int InitApplication(void)
{
    tOCT_UINT32 ulResult;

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
    tOCT_UINT32    ulRc = cOCTVC1_RC_OK;
    tOCT_UINT32    ulNumVocTerm = 0;
    tOCT_UINT32    ulSelectedTermIdx = 0;
    tVSPMP_VOC_TERM_ENTRY    aVspMpVocTerm[cOCTVOCSAMPLES_LIST_MAX_NUM_TERM];

    /*
     * Display application version information.
     */
    mOCT_PRINT_APP_VERSION_INFO("audio_term_tap",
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
     * Retrieve the Termination from the Vocallo Gateway.
     */
    {
        ulRc = VspMpVocTermList( aVspMpVocTerm, &ulNumVocTerm);
        if ( cOCTVC1_RC_OK != ulRc )
            goto ErrorHandling;
    }

    /*
     * Wait for the user to select the termination to tap.
     */
    {
        char szSelection[80];

        printf("Please select the desired VSPMP Voc Termination to TAP and press [Enter].\n");
        fgets(szSelection, 80, stdin);

        ulSelectedTermIdx = atoi(szSelection);

        if ( ulSelectedTermIdx >= ulNumVocTerm )
            goto ErrorHandling;
    }
     
    /*
     * Start Tapping on the selected termination.
     */
    ulRc = StartTapBuffer( aVspMpVocTerm[ulSelectedTermIdx].hTerm );
    if ( cOCTVC1_RC_OK != ulRc )
        goto ErrorHandling;

    /*
     * Wait for the stop tapping request and read the tap content from the buffer.
     */
    {
        char szFileName[256]={0};
        printf("Press [Enter] to stop tapping.\n");
        getchar();

        ulRc = StopTapBuffer( aVspMpVocTerm[ulSelectedTermIdx].hTerm );
        if ( ulRc != cOCTVC1_RC_OK )
            goto ErrorHandling;

        sprintf(szFileName, "tap%i.bin", ulSelectedTermIdx);
        ReadTapBuffer( szFileName, aVspMpVocTerm[ulSelectedTermIdx].hTerm );
    }
    printf("Tap buffer content has been retrieved successfully!\n");
    printf("Press [Enter] to quit the application\n");
    getchar();


    /*
     * Free any resources used by the application.
     */
    ExitApplication();

    return 0;

ErrorHandling:
    ExitApplication();

    return 1;
}


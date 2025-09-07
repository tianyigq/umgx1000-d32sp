/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: octvocsamples_cpt.c

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

    Call Progress Tones.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 38739 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/***************************  INCLUDE FILES  *********************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Vocallo API header files */
#include "vocallo/pkt_api/octvc1_pkt_api.h"
#include "vocallo/pkt_api/octvc1_pkt_api_default.h"
#include "vocallo/vspmp_voc/octvc1_vspmp_voc_api.h"
#include "vocallo/vspmp_voc/octvc1_vspmp_voc_api_swap.h"
#include "vocallo/vspmp_voc/octvc1_vspmp_voc_default.h"
#include "vocallo/main/octvc1_main_api.h"
#include "vocallo/main/octvc1_main_api_swap.h"
#include "vocallo/main/octvc1_main_default.h"

/* Vocallo samples' common header files */
#include "octvocsamples_cpt.h"
#include "oct_common_macro.h"

/***************************  TYPE DEFINITIONS  ******************************/

/*
 * Call Progress Tone information.
 */
typedef struct tOCTVOCSAMPLES_CPT_INFO_TAG
{
    tOCTVOCSAMPLES_CPT_ID_ENUM ulCptId;             /* Call Progress Tone's ID. */
    char                       *pszPromptFileName;  /* Prompt file's name. */
    tOCTVC1_HANDLE_OBJECT       hPromptBuffer;      /* Prompt buffer's handle. */
} tOCTVOCSAMPLES_CPT_INFO, *tPOCTVOCSAMPLES_CPT_INFO, **tPPOCTVOCSAMPLES_CPT_INFO;

/***************************  GLOBAL VARIABLES  ******************************/

/*
 * Call Progress Tone information lookup table.
 */
tOCTVOCSAMPLES_CPT_INFO g_aCptInfoLut[] =
{
    /* Busy tone. */
    {
        cOCTVOCSAMPLES_CPT_ID_ENUM_BUSY,
        "busy_tone_ulaw.pcm",
        cOCTVC1_BUFFER_FORMAT_ENUM_UNKNOWN
    },
    /* Dial tone. */
    {
        cOCTVOCSAMPLES_CPT_ID_ENUM_DIAL,
        "dial_tone_ulaw.pcm",
        cOCTVC1_BUFFER_FORMAT_ENUM_UNKNOWN
    },
    /* Fast busy tone. */
    {
        cOCTVOCSAMPLES_CPT_ID_ENUM_FAST_BUSY,
        "fast_busy_tone_ulaw.pcm",
        cOCTVC1_BUFFER_FORMAT_ENUM_UNKNOWN
    },
    /* Ringback tone. */
    {
        cOCTVOCSAMPLES_CPT_ID_ENUM_RINGBACK,
        "ringback_tone_ulaw.pcm",
        cOCTVC1_BUFFER_FORMAT_ENUM_UNKNOWN
    }
};
#define cOCTVOCSAMPLES_NUM_CPT (sizeof(g_aCptInfoLut) / sizeof(g_aCptInfoLut[0]))

/***************************  FUNCTION PROTOTYPES  ***************************/

static tOCT_UINT32 ClosePromptBuffer(tPOCTVC1_PKT_API_SESS f_pPktApiSess,
                                       tOCTVC1_HANDLE_OBJECT f_hPromptBuffer);

/***************************  PRIVATE FUNCTIONS  *****************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       CreatePromptBuffer

Description:    Creates a prompt buffer and loads its content from the
                specified prompt file.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static tOCT_UINT32 CreatePromptBuffer(tPOCTVC1_PKT_API_SESS f_pPktApiSess,
                                      const char            *f_pszPromptFileName,
                                      tOCTVC1_HANDLE_OBJECT *f_phPromptBuffer)
{
    FILE        *pPromptFileStream = NULL;
    tOCT_UINT32 ulPromptFileSize;
    tOCT_UINT32 ulResult = cOCTVC1_RC_OK;

    /*
     * Open the prompt file.
     */
    pPromptFileStream = fopen(f_pszPromptFileName, "rb");
    if (NULL == pPromptFileStream)
    {
        fprintf(stderr, "Error: can't open %s\n", f_pszPromptFileName);
        exit(1);
    }

    /*
     * Get the size, in bytes, of the prompt file.
     */
    fseek(pPromptFileStream, 0, SEEK_END);
    ulPromptFileSize = ftell(pPromptFileStream);
    rewind(pPromptFileStream);

    /*
     * Create a prompt buffer in the system.
     */
    {
        tOCTVC1_MAIN_MSG_BUFFER_OPEN_CMD  BufferOpenCmd;
        tOCTVC1_MAIN_MSG_BUFFER_OPEN_RSP  BufferOpenRsp;        
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;
        tOCT_UINT32                       ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_MAIN_MSG_BUFFER_OPEN_CMD_DEF(&BufferOpenCmd);
        BufferOpenCmd.ulByteLength = ulPromptFileSize;
        BufferOpenCmd.ulFormat   = cOCTVC1_BUFFER_FORMAT_VSPMP_VOC_ENUM_RAW_G711_PCM_U_LAW;
        strncpy((char *)BufferOpenCmd.szBufferName, f_pszPromptFileName, cOCTVC1_MAIN_FILE_NAME_MAX_LENGTH - 1);
        mOCTVC1_MAIN_MSG_BUFFER_OPEN_CMD_SWAP(&BufferOpenCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &BufferOpenCmd;
        CmdExecuteParms.pRsp           = &BufferOpenRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(BufferOpenRsp);
        ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_MAIN_MSG_BUFFER_OPEN_RSP_SWAP(&BufferOpenRsp);

        /*
         * Save the handle of the created prompt buffer.
         */
        *f_phPromptBuffer = BufferOpenRsp.hBuffer;
    }

    /*
     * Load the content of the prompt buffer.
     */
    {
        tOCTVC1_MAIN_MSG_BUFFER_WRITE_CMD BufferWriteCmd;
        tOCTVC1_MAIN_MSG_BUFFER_WRITE_RSP BufferWriteRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;
        tOCT_UINT32                       ulResult;

        /*
         * Initialize the write command.
         */
        mOCTVC1_MAIN_MSG_BUFFER_WRITE_CMD_DEF(&BufferWriteCmd);
        BufferWriteCmd.hBuffer = *f_phPromptBuffer;
        mOCTVC1_MAIN_MSG_BUFFER_WRITE_CMD_SWAP(&BufferWriteCmd);

        while (!feof(pPromptFileStream))
        {
            /*
             * Read data from the prompt file.
             */
            BufferWriteCmd.ulWriteByteOffset = ftell(pPromptFileStream);
            BufferWriteCmd.ulWriteByteLength = fread(BufferWriteCmd.abyWriteData,
                                                     1,
                                                     cOCTVC1_MAIN_BUFFER_MAX_DATA_BYTE_SIZE,
                                                     pPromptFileStream);
            if (0 != ferror(pPromptFileStream))
            {
                fprintf(stderr, "\n\nError: failed to read from the prompt file\n");
                exit(1);
            }
            if (0 == BufferWriteCmd.ulWriteByteLength)
            {
                continue;
            }

            BufferWriteCmd.ulWriteByteOffset = mOCTVC1_SWAP32_IF_LE(BufferWriteCmd.ulWriteByteOffset);
            BufferWriteCmd.ulWriteByteLength = mOCTVC1_SWAP32_IF_LE(BufferWriteCmd.ulWriteByteLength);

            /*
             * Write data to the prompt buffer.
             */
            mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
            CmdExecuteParms.pCmd           = &BufferWriteCmd;
            CmdExecuteParms.pRsp           = &BufferWriteRsp;
            CmdExecuteParms.ulMaxRspLength = sizeof(BufferWriteRsp);
            ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
            if (cOCTVC1_RC_OK != ulResult)
            {
                goto ErrorHandling;
            }
        }
    }

    /*
     * Close the prompt file.
     */
    fclose(pPromptFileStream);
    pPromptFileStream = NULL;

    return cOCTVC1_RC_OK;

ErrorHandling:
    if (pPromptFileStream)
    {
        fclose(pPromptFileStream);
        pPromptFileStream = NULL;
    }

    ClosePromptBuffer(f_pPktApiSess, *f_phPromptBuffer);

    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       ClosePromptBuffer

Description:    Removes a prompt buffer from memory.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static tOCT_UINT32 ClosePromptBuffer(tPOCTVC1_PKT_API_SESS f_pPktApiSess,
                                       tOCTVC1_HANDLE_OBJECT f_hPromptBuffer)
{
    tOCT_UINT32 ulResult;

    if (cOCTVC1_BUFFER_FORMAT_ENUM_UNKNOWN != f_hPromptBuffer)
    {
        tOCTVC1_MAIN_MSG_BUFFER_CLOSE_CMD BufferCloseCmd;
        tOCTVC1_MAIN_MSG_BUFFER_CLOSE_RSP BufferCloseRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;

        /*
         * Prepare command data.
         */
        mOCTVC1_MAIN_MSG_BUFFER_CLOSE_CMD_DEF(&BufferCloseCmd);
        BufferCloseCmd.hBuffer = f_hPromptBuffer;
        mOCTVC1_MAIN_MSG_BUFFER_CLOSE_CMD_SWAP(&BufferCloseCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &BufferCloseCmd;
        CmdExecuteParms.pRsp           = &BufferCloseRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(BufferCloseRsp);
        ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            goto ErrorHandling;
        }
    }

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/***************************  PUBLIC FUNCTIONS  ******************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesCreateCpt

Description:    Creates the Call Progress Tones in the system.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesCreateCpt(tPOCTVC1_PKT_API_SESS f_pPktApiSess,
                                   const char            *f_pszMediaDirectoryPath)
{
    tOCT_UINT32 ulResult;
    tOCT_UINT32 i;

    for (i = 0; i < cOCTVOCSAMPLES_NUM_CPT; i++)
    {
        char szFullFileName[256];

        strcpy(szFullFileName, f_pszMediaDirectoryPath);
        strncat(szFullFileName, "/audio/", 255);
        strncat(szFullFileName, g_aCptInfoLut[i].pszPromptFileName, 255);

        ulResult = CreatePromptBuffer(f_pPktApiSess, szFullFileName, &g_aCptInfoLut[i].hPromptBuffer);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            goto ErrorHandling;
        }
    }

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesCloseCpt

Description:    Closes all Call Progress Tones previously created.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesCloseCpt(tPOCTVC1_PKT_API_SESS f_pPktApiSess)
{
    tOCT_UINT32 ulResult;
    tOCT_UINT32 i;

    for (i = 0; i < cOCTVOCSAMPLES_NUM_CPT; i++)
    {
        ulResult = ClosePromptBuffer(f_pPktApiSess, g_aCptInfoLut[i].hPromptBuffer);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            goto ErrorHandling;
        }
    }

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPlayCpt

Description:    Plays a Call Progress Tone on a voice termination.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPlayCpt(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                 tOCTVC1_HANDLE             f_hVocTerm,
                                 tOCTVOCSAMPLES_CPT_ID_ENUM f_ulCptId)
{
    tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_CMD TermStartPlayCmd;
    tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_RSP TermStartPlayRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS            CmdExecuteParms;
    tOCT_UINT32                                  ulResult;
    tOCT_UINT32                                  i;

    /*
     * Search for the Call Progress Tone with the specified ID.
     */
    for (i = 0; i < cOCTVOCSAMPLES_NUM_CPT; i++)
    {
        if (g_aCptInfoLut[i].ulCptId == f_ulCptId)
        {
            break;
        }
    }

    if (cOCTVOCSAMPLES_NUM_CPT > i)
    {
        /*
         * Prepare command data.
         */
        mOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_CMD_DEF(&TermStartPlayCmd);
        TermStartPlayCmd.hTerm                          = f_hVocTerm;
        TermStartPlayCmd.ulForceStartFlag               = cOCT_TRUE;
        TermStartPlayCmd.ulRepeatForeverFlag            = cOCT_TRUE;
        TermStartPlayCmd.ulNumPlayoutEntry              = 1;
        TermStartPlayCmd.aPlayoutEntry[0].hEntry        = g_aCptInfoLut[i].hPromptBuffer;
        TermStartPlayCmd.aPlayoutEntry[0].ulPlayoutDurationMs = cOCTVC1_VSPMP_VOC_DURATION_COMPLETE_ENTRY;
        mOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_CMD_SWAP(&TermStartPlayCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &TermStartPlayCmd;
        CmdExecuteParms.pRsp           = &TermStartPlayRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(TermStartPlayRsp);
        ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            goto ErrorHandling;
        }
    }

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesStopCpt

Description:    Stops a Call Progress Tone that is currently playing.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesStopCpt(tPOCTVC1_PKT_API_SESS f_pPktApiSess,
                                 tOCTVC1_HANDLE        f_hVocTerm)
{
    tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_CMD TermStopPlayCmd;
    tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_RSP TermStopPlayRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS           CmdExecuteParms;
    tOCT_UINT32                                 ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_CMD_DEF(&TermStopPlayCmd);
    TermStopPlayCmd.hTerm                 = f_hVocTerm;
    mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_CMD_SWAP(&TermStopPlayCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &TermStopPlayCmd;
    CmdExecuteParms.pRsp           = &TermStopPlayRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(TermStopPlayRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}


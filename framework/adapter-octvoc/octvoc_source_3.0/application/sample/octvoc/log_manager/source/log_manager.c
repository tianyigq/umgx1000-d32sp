/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: log_manager.c

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

    Log manager utility.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 37196 $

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

/* Octasic applications' common header files */
#include "oct_common_getopt.h"
#include "oct_common_macro.h"

/* Vocallo samples' common header files */
#include "octvocsamples_pkt_api_session.h"
#include "octvocsamples_main_api_stats.h"

/* Verbose OCTVC1 return code */
#define OCTVC1_RC2STRING_DECLARE
#include "vocallo/octvc1_rc2string.h"

/***************************  TYPE DEFINITIONS  ******************************/

/*
 * This structure contains application configuration data.
 */
typedef struct tOCTVOCSAMPLES_APP_CFG_TAG
{
    /* Packet API's physical network interfaces for commands and responses. */
    tOCT_UINT8 abyProcessorCtrlMacAddr[6]; /* Processor control port's MAC address. */
    tOCT_UINT8 abyVocalloCtrlMacAddr[6];   /* Vocallo control port's MAC address (port 0 or 1). */
} tOCTVOCSAMPLES_APP_CFG, *tPOCTVOCSAMPLES_APP_CFG, **tPPOCTVOCSAMPLES_APP_CFG;

/*
 * This structure contains application context data.
 */
typedef struct tOCTVOCSAMPLES_APP_CTX_TAG
{
    tOCTVOCSAMPLES_PKT_API_INFO PktApiInfo;         /* Packet API information. */
    char                        chLogOperation;     /* Log operation (r = read or e = erase). */
    tOCT_UINT32                 ulMaxNumLogEntries; /* Maximum number of log entries to read. */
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
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }, /* Processor control port's MAC address. */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }  /* Vocallo control port's MAC address (port 0 or 1). */
};

/*
 * Application context data.
 */
tOCTVOCSAMPLES_APP_CTX g_AppCtx;

/***************************  PRIVATE FUNCTIONS  *****************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       ReadLog

Description:    Reads the list of log events included in the log buffer.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int ReadLog(void)
{
    tOCTVC1_MAIN_MSG_LOG_READ_ENTRY_CMD LogReadEntryCmd;
    tOCTVC1_MAIN_MSG_LOG_READ_ENTRY_RSP LogReadEntryRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS   CmdExecuteParms;
    tOCT_UINT32                         ulNumLogEntries;
    tOCT_UINT32                         ulResult;

    /*
     * Initialize the read command.
     */
    mOCTVC1_MAIN_MSG_LOG_READ_ENTRY_CMD_DEF(&LogReadEntryCmd);
    LogReadEntryCmd.ulGetNewestFlag = cOCT_TRUE;
    mOCTVC1_MAIN_MSG_LOG_READ_ENTRY_CMD_SWAP(&LogReadEntryCmd);

    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd = &LogReadEntryCmd;
    CmdExecuteParms.pRsp = &LogReadEntryRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(LogReadEntryRsp);

    /*
     * Print a log header.
     */
    printf("%-10s %-10s %s\n", "Sequence", "Timestamp", "Message");

    /*
     * Perform the read operation.
     */
    ulNumLogEntries = 0;
    do
    {
        tOCT_UINT32 i;

        /*
         * Execute the command.
         */
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            fprintf(stderr, "Error: cOCTVC1_MAIN_MSG_LOG_READ_ENTRY_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
    
        /*
         * Swap the command response.
         */
        mOCTVC1_MAIN_MSG_LOG_READ_ENTRY_RSP_SWAP(&LogReadEntryRsp);

        /*
         * Let user know if no log entries are present.
         */
        if (0 == LogReadEntryRsp.ulNumLogEntry)
            printf("No log entries are present.\n");
            
        /*
         * Print the log entries.
         */
        for (i = 0; (i < LogReadEntryRsp.ulNumLogEntry) && (ulNumLogEntries < g_AppCtx.ulMaxNumLogEntries); i++)
        {
            printf("%-10u %-10u %s\n",
                    LogReadEntryRsp.aLogEntry[i].ulLogSeqNumber,
                    LogReadEntryRsp.aLogEntry[i].ulLogTimestamp,
                    LogReadEntryRsp.aLogEntry[i].achLogMsg);
            
            ulNumLogEntries++;
        }

        /*
         * Set the ulGetNewestFlag to FALSE for subsequent calls.
         */
        LogReadEntryCmd.ulGetNewestFlag = mOCTVC1_SWAP32_IF_LE(cOCT_FALSE);
    }
    while ((5 == LogReadEntryRsp.ulNumLogEntry) && (ulNumLogEntries < g_AppCtx.ulMaxNumLogEntries));

    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       EraseLog

Description:    Erases the event log buffer.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int EraseLog(void)
{
    tOCTVC1_MAIN_MSG_LOG_ERASE_CMD    LogEraseCmd;
    tOCTVC1_MAIN_MSG_LOG_ERASE_RSP    LogEraseRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;
    tOCT_UINT32                       ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_MAIN_MSG_LOG_ERASE_CMD_DEF(&LogEraseCmd);
    mOCTVC1_MAIN_MSG_LOG_ERASE_CMD_SWAP(&LogEraseCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd = &LogEraseCmd;
    CmdExecuteParms.pRsp = &LogEraseRsp;
    CmdExecuteParms.ulCmdTimeoutMs = 100000; /* Erase command can take a while; make sure we don't timeout. */
    CmdExecuteParms.ulMaxRspLength = sizeof(LogEraseRsp);
    ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        fprintf(stderr, "Error: cOCTVC1_MAIN_MSG_LOG_ERASE_CID failed, rc = 0x%08x\n", ulResult);
        fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
        goto ErrorHandling;
    }

    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       Usage

Description:    Displays a help screen for the program.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static void Usage(void)
{
    printf("Usage: log_manager -r<numentries>|-e\n");
    printf(" -r<numentries> Read and display the specified number of log entries.\n");
    printf(" -e             Erase the event log buffer.\n");
    printf(" -h|-?          Display this help screen and exit.\n");
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       ParseCommandLine

Description:    Parses the command line string and extracts the required
                information.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static void ParseCommandLine(int argc, char **argv)
{
    tOCT_INT32 iOpt;
    tOCT_UINT32 ulRequiredOpt = cOCT_FALSE;
        
    while (-1 != (iOpt = OctGetOpt(argc, argv, "r:eh?")))
    {
        tOCT_INT8 chOpt = (tOCT_INT8)iOpt;
        switch (chOpt)
        {
            case 'r':
                if (ulRequiredOpt)
                {
                    fprintf(stderr, "Error: too many operations requested\n");
                    exit(1);
                }
                g_AppCtx.chLogOperation     = chOpt;
                g_AppCtx.ulMaxNumLogEntries = atoi(optarg);
                ulRequiredOpt               = cOCT_TRUE;
                break;
            case 'e':
                if (ulRequiredOpt)
                {
                    fprintf(stderr, "Error: too many operations requested\n");
                    exit(1);
                }
                g_AppCtx.chLogOperation = chOpt;
                ulRequiredOpt           = cOCT_TRUE;
                break;
            case 'h':
            case '?':
                Usage();
                exit(1);
                break;
            default:
                exit(1);
                break;
        }
    }

    if (!ulRequiredOpt)
    {
        fprintf(stderr, "Error: required parameter(s) missing\n");
        exit(1);
    }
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
        return -1;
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
    mOCT_PRINT_APP_VERSION_INFO("log_manager",
                                ((cOCTVC1_MAIN_VERSION_ID >> 25 ) & 0x7F),
                                ((cOCTVC1_MAIN_VERSION_ID >> 18)  & 0x7F),
                                ((cOCTVC1_MAIN_VERSION_ID >> 11)  & 0x7F));

    /*
     * Parse the command line string.
     */
    ParseCommandLine(argc, argv);

    /*
     * Perform initialization tasks required by the application.
     */
    if (0 != InitApplication())
    {
        return 1;
    }

    /*
     * Perform the specified log operation.
     */
    if ('r' == g_AppCtx.chLogOperation)
    {
        if (0 != ReadLog())
        {
            goto ErrorHandling;
        }
    }
    else
    {
        printf("Erasing log...");
        if (0 != EraseLog())
        {
            goto ErrorHandling;
        }
    }

    printf("\n\nPress [Enter] to quit the application\n");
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


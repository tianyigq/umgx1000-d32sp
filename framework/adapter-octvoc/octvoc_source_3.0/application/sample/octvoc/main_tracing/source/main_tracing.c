/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: main_tracing.c

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description:

    This samples demonstrates how to use Vocallo's tracing mechanism, used 
    to capture VocalloNet packets within the device.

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
#include "vocallo/cpp/octvc1_cpp_api.h"
#include "vocallo/cpp/octvc1_cpp_api_swap.h"
#include "vocallo/cpp/octvc1_cpp_default.h"
#include "vocallo/main/octvc1_main_api.h"
#include "vocallo/main/octvc1_main_default.h"
#include "vocallo/main/octvc1_main_api_swap.h"
#include "vocallo/main/octvc1_main_version.h"
#include "vocallo/pkt_api/octvc1_pkt_api.h"
#include "vocallo/pkt_api/octvc1_pkt_api_default.h"

/* Octasic applications' common header files */
#include "oct_common_getopt.h"
#include "oct_common_conio.h"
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
    tOCTVOCSAMPLES_PKT_API_INFO    PktApiInfo;              /* Packet API information. */
    tOCTVC1_HANDLE                 hForwarder;              /* Forwarder's handle. */
    tOCT_UINT32                    ulForwarderFifoId;       /* Forwarder's FIFO ID. */
    tOCT_UINT32                    ulTracingActiveFlag;     /* Tracing enable flag. */
    tOCTVC1_MAIN_TRACING_MODE_ENUM ulTracingMode;           /* Tracing mode. */
    tOCTVC1_MAIN_TRACING_TYPE_ENUM ulTracingType;           /* Tracing type. */
    tOCTVC1_HANDLE_OBJECT          ahBuffer[cOCTVC1_MAIN_TRACING_START_MAX_NUM_BUFFER]; /* Vocallo buffer handle. */
    tOCT_UINT32                    ulBufferSize;            /* Vocallo buffer size in bytes. */
    FILE                           *hPcapFile;              /* Pcap file handle. */
    char                           *pszPcapFileName;        /* Pcap file name. */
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

/***************************  FUNCTION PROTOTYPES  ***************************/

static int ExitApplication(void);

/***************************  PRIVATE FUNCTIONS  *****************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       ReadBuffer

Description:    Read a buffer from the Vocallo's memory.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
static int ReadBuffer(tOCTVC1_HANDLE_OBJECT    f_hBuffer)
{
    tOCTVC1_MAIN_MSG_BUFFER_READ_CMD    BufferReadCmd;
    tOCTVC1_MAIN_MSG_BUFFER_READ_RSP    BufferReadRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS   CmdExecuteParms;
    tOCT_UINT32                         ulResult;

    tOCT_UINT32        ulNumByteRead = 0;
    tOCT_UINT32        ulNumByteToRead = g_AppCtx.ulBufferSize;
    tOCT_UINT8         *pbyBuffer = (tOCT_UINT8 *)malloc(ulNumByteToRead);

    do
    {
        /*
         * Prepare command data.
         */
        mOCTVC1_MAIN_MSG_BUFFER_READ_CMD_DEF(&BufferReadCmd);
        BufferReadCmd.hBuffer             = f_hBuffer;
        BufferReadCmd.ulReadByteOffset    = ulNumByteRead;
        BufferReadCmd.ulMaxReadByteLength = ulNumByteToRead;
        if(BufferReadCmd.ulMaxReadByteLength > cOCTVC1_MAIN_BUFFER_MAX_DATA_BYTE_SIZE)
        {
            BufferReadCmd.ulMaxReadByteLength = cOCTVC1_MAIN_BUFFER_MAX_DATA_BYTE_SIZE;
        }
        mOCTVC1_MAIN_MSG_BUFFER_READ_CMD_SWAP(&BufferReadCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &BufferReadCmd;
        CmdExecuteParms.pRsp           = &BufferReadRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(BufferReadRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            fprintf(stderr, "Error: cOCTVC1_MAIN_MSG_BUFFER_READ_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_MAIN_MSG_BUFFER_READ_RSP_SWAP(&BufferReadRsp);

        memcpy( &pbyBuffer[ulNumByteRead], BufferReadRsp.abyData, BufferReadRsp.ulNumByteRead );
        ulNumByteRead   += BufferReadRsp.ulNumByteRead;
        ulNumByteToRead -= BufferReadRsp.ulNumByteRead;
    }
    while( ulNumByteToRead > 0 && BufferReadRsp.ulDoneFlag == cOCT_FALSE );

    fwrite( pbyBuffer, 1, ulNumByteRead, g_AppCtx.hPcapFile );
    fflush( g_AppCtx.hPcapFile );
    free( pbyBuffer );
    pbyBuffer = NULL;

    return 0;

ErrorHandling:
    if( NULL != pbyBuffer )
    {
        free( pbyBuffer );
    }
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       StartTrace

Description:    Start the tracing mechanism.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int StartTrace(void)
{
    tOCTVC1_MAIN_MSG_MODULE_START_TRACING_CMD    TracingStartCmd;
    tOCTVC1_MAIN_MSG_MODULE_START_TRACING_RSP    TracingStartRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS            CmdExecuteParms;
    tOCT_UINT32                                 i;
    tOCT_UINT32                                 ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_MAIN_MSG_MODULE_START_TRACING_CMD_DEF(&TracingStartCmd);
    TracingStartCmd.ulTracingMode = g_AppCtx.ulTracingMode;
    TracingStartCmd.ulTracingType = g_AppCtx.ulTracingType;
    TracingStartCmd.ulNumBuffer   = cOCTVC1_MAIN_TRACING_START_MAX_NUM_BUFFER;
    for( i = 0; i < cOCTVC1_MAIN_TRACING_START_MAX_NUM_BUFFER; i++ )
    {
        TracingStartCmd.aBufferId[i] = g_AppCtx.ahBuffer[i];
    }
    mOCTVC1_MAIN_MSG_MODULE_START_TRACING_CMD_SWAP(&TracingStartCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &TracingStartCmd;
    CmdExecuteParms.pRsp           = &TracingStartRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(TracingStartRsp);
    ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        fprintf(stderr, "Error: cOCTVC1_MAIN_MSG_MODULE_START_TRACING_CID failed, rc = 0x%08x\n", ulResult);
        fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
        goto ErrorHandling;
    }

    g_AppCtx.hPcapFile = fopen( g_AppCtx.pszPcapFileName, "wb" );

    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       StopTrace

Description:    Stop the tracing mechanism.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int StopTrace(void)
{
    tOCTVC1_MAIN_MSG_MODULE_STOP_TRACING_CMD TracingStopCmd;
    tOCTVC1_MAIN_MSG_MODULE_STOP_TRACING_RSP TracingStopRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS        CmdExecuteParms;
    tOCT_UINT32                              ulResult;

    g_AppCtx.ulTracingActiveFlag = cOCT_FALSE;

    /*
     * Prepare command data.
     */
    mOCTVC1_MAIN_MSG_MODULE_STOP_TRACING_CMD_DEF(&TracingStopCmd);
    mOCTVC1_MAIN_MSG_MODULE_STOP_TRACING_CMD_SWAP(&TracingStopCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &TracingStopCmd;
    CmdExecuteParms.pRsp           = &TracingStopRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(TracingStopRsp);
    ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        fprintf(stderr, "Error: cOCTVC1_CMAIN_MSG_MODULE_STOP_TRACING_CID failed, rc = 0x%08x\n", ulResult);
        fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
        goto ErrorHandling;
    }

    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       WaitTraceEvents

Description:    Waits until a Tracing event is received or the timeout
                interval elapses.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int WaitTraceEvents(tOCTVC1_MAIN_MSG_MODULE_TRACING_BUFFER_FULL_EVT *f_pEvent,
                           tOCT_UINT32                                      f_ulTimeoutMs)
{
    tOCTVC1_PKT_API_INST_RECV_PARMS                  PktApiInstRecvParms;
    tOCT_UINT8                                       abyPayload[1500]; /* 1500 is the MTU for Ethernet. */
    tOCTVC1_MAIN_MSG_MODULE_TRACING_BUFFER_FULL_EVT *pEvent = NULL;
    tOCT_UINT32                                      ulResult;

    /*
     * Wait until an event occurs or time out.
     */
    mOCTVC1_PKT_API_INST_RECV_PARMS_DEF(&PktApiInstRecvParms);
    PktApiInstRecvParms.PktRcvMask         = cOCTVC1_PKT_API_RCV_MASK_EVENT;
    PktApiInstRecvParms.ulTimeoutMs        = f_ulTimeoutMs;
    PktApiInstRecvParms.pPayload           = abyPayload;
    PktApiInstRecvParms.ulMaxPayloadLength = sizeof(abyPayload);
    ulResult = OctVc1PktApiInstRecv(g_AppCtx.PktApiInfo.pPktApiInst, &PktApiInstRecvParms);
    if (cOCTVC1_PKT_API_RC_TIMEOUT == ulResult)
    {
        /* The timeout interval has elapsed. */
        return 1;
    }
    if (cOCTVC1_RC_OK != ulResult)
    {
        fprintf(stderr, "Error: OctVc1PktApiInstRecv() failed, rc = 0x%08x\n", ulResult);
        fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
        goto ErrorHandling;
    }

    /*
     * Make sure we received a Tone Detection event.
     */
    if (cOCTVC1_MAIN_MSG_MODULE_TRACING_BUFFER_FULL_EID != PktApiInstRecvParms.Info.Evt.ulEvtId)
    {
        /* Unexpected event. */
        return 2;
    }

    /*
     * Swap the event structure.
     */
    pEvent = (tOCTVC1_MAIN_MSG_MODULE_TRACING_BUFFER_FULL_EVT *)abyPayload;
    mOCTVC1_MAIN_MSG_MODULE_TRACING_BUFFER_FULL_EVT_SWAP(pEvent);

    /*
     * Return the event structure.
     */
    memcpy(f_pEvent, pEvent, sizeof(tOCTVC1_MAIN_MSG_MODULE_TRACING_BUFFER_FULL_EVT));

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
    printf("Usage: main_tracing [-TracingMode] [-TracingType] [-option] <pcapfile>\n");
    printf(" TracingMode can be:\n");
    printf("  -n Normal tracing mode.\n");
    printf("  -w Wrap tracing mode.\n");
    printf("  -a AutoWrap tracing mode (application default).\n");
    printf(" TracingType can be:\n");
    printf("  -h Only trace the API command/response headers.\n");
    printf("  -c Only trace the API command/response (application default).\n");
    printf("  -f Trace the API command/response and OCTVOCNET packets.\n");
    printf(" option can be:\n");
    printf(" -s Size in kilobytes of each buffer.\n");
    printf(" -? Display this help screen and exit.\n");
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       ParseCommandLine

Description:    Parses the command line string and extracts the required
                information.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static void ParseCommandLine(int argc, char **argv)
{
    char        chOption;

    /*
     * Set default value
     */
    g_AppCtx.ulTracingMode = cOCTVC1_MAIN_TRACING_MODE_ENUM_AUTO_WRAP;
    g_AppCtx.ulTracingType = cOCTVC1_MAIN_TRACING_TYPE_ENUM_CONTROL_ONLY;
    g_AppCtx.ulBufferSize = 1024*1024;    /* 1 Mo */
    g_AppCtx.ulTracingActiveFlag = cOCT_TRUE;

    while (-1 != (chOption = OctGetOpt(argc, argv, "nwahcfs?")))
    {
        switch (chOption)
        {
            case 'n':
                g_AppCtx.ulTracingMode = cOCTVC1_MAIN_TRACING_MODE_ENUM_NORMAL;
                break;
            case 'w':
                g_AppCtx.ulTracingMode = cOCTVC1_MAIN_TRACING_MODE_ENUM_WRAP;
                break;
            case 'a':
                g_AppCtx.ulTracingMode = cOCTVC1_MAIN_TRACING_MODE_ENUM_AUTO_WRAP;
                break;
            case 'h':
                g_AppCtx.ulTracingType = cOCTVC1_MAIN_TRACING_TYPE_ENUM_HEADER;
                break;
            case 'c':
                g_AppCtx.ulTracingType = cOCTVC1_MAIN_TRACING_TYPE_ENUM_CONTROL_ONLY;
                break;
            case 'f':
                g_AppCtx.ulTracingType = cOCTVC1_MAIN_TRACING_TYPE_ENUM_ALL;
                break;
            case 's':
                g_AppCtx.ulBufferSize = 1024 * atoi(argv[optind++]);
                break;
            case '?':
            default:
                Usage();
                exit(1);
                break;
        }
    }

    if ( (argc < optind + 1))
    {
        fprintf(stderr, "Error: required parameter(s) missing\n");
        Usage();
        exit(1);
    }

    if (argc > optind + 1)
    {
        fprintf(stderr, "Error: invalid parameter -- %s\n", argv[optind]);
        Usage();
        exit(1);
    }

    g_AppCtx.pszPcapFileName = argv[optind];
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       InitApplication

Description:    Performs initialization tasks required by the application.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int InitApplication(void)
{
    tOCT_UINT32 ulResult;
    tOCT_UINT32 i;

    /*
     * Initialize all handles to invalid.
     */
    g_AppCtx.hPcapFile               = NULL;
    g_AppCtx.hForwarder.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
    for( i = 0; i < cOCTVC1_MAIN_TRACING_START_MAX_NUM_BUFFER; i++ )
    {
        g_AppCtx.ahBuffer[i] = cOCTVC1_HANDLE_INVALID;
    }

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

    /*************************************************************************\
     * Open a forwarder to transmit the events generated to the 
     * control processor.
    \*************************************************************************/
    {
        tOCTVC1_CPP_MSG_FORWARD_OPEN_CMD  ForwardOpenCmd;
        tOCTVC1_CPP_MSG_FORWARD_OPEN_RSP  ForwardOpenRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;

        /*
         * Prepare command data.
         */
        mOCTVC1_CPP_MSG_FORWARD_OPEN_CMD_DEF(&ForwardOpenCmd);
        memcpy(ForwardOpenCmd.SrcMacAddress.abyMacAddress, g_AppCfg.abyVocalloCtrlMacAddr, 6);
        memcpy(ForwardOpenCmd.DestMacAddress.abyMacAddress, g_AppCfg.abyProcessorCtrlMacAddr, 6);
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
            fprintf(stderr, "Error: cOCTVC1_CPP_MSG_FORWARD_OPEN_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_CPP_MSG_FORWARD_OPEN_RSP_SWAP(&ForwardOpenRsp);

        /*
         * Save the handle of the opened forwarder as well as the FIFO ID
         * from which the object receives packets.
         */
        g_AppCtx.hForwarder        = ForwardOpenRsp.hForward;
        g_AppCtx.ulForwarderFifoId = ForwardOpenRsp.ulFifoId;
    }

    /*************************************************************************\
     * Retrieve and set the configured events destination.
    \*************************************************************************/
    {
        tOCTVC1_MAIN_MSG_MODULE_INFO_EVT_CMD MainInfoEvtCmd;
        tOCTVC1_MAIN_MSG_MODULE_INFO_EVT_RSP MainInfoEvtRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;

        /*
         * Prepare command data.
         */
        mOCTVC1_MAIN_MSG_MODULE_INFO_EVT_CMD_DEF(&MainInfoEvtCmd);
        mOCTVC1_MAIN_MSG_MODULE_INFO_EVT_CMD_SWAP(&MainInfoEvtCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &MainInfoEvtCmd;
        CmdExecuteParms.pRsp           = &MainInfoEvtRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(MainInfoEvtRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            fprintf(stderr, "Error: cOCTVC1_MAIN_MSG_MODULE_INFO_EVT_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_MAIN_MSG_MODULE_INFO_EVT_RSP_SWAP(&MainInfoEvtRsp);

        if( cOCTVC1_HANDLE_INVALID == MainInfoEvtRsp.hEventDestObj.aulHandle[0] )
        {
            /* 
             * If no event destination is configured, set one
             */
            tOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_CMD MainEvtCmd;
            tOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_RSP MainEvtRsp;

            /*
             * Prepare command data.
             */
            mOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_CMD_DEF(&MainEvtCmd);
            MainEvtCmd.hEventDestObj        = g_AppCtx.hForwarder;
            MainEvtCmd.ulEventDestObjPort   = 0;
            MainEvtCmd.ulEventDestObjFifoId = g_AppCtx.ulForwarderFifoId;
            mOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_CMD_SWAP(&MainEvtCmd);

            /*
             * Execute the command.
             */
            mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
            CmdExecuteParms.pCmd           = &MainEvtCmd;
            CmdExecuteParms.pRsp           = &MainEvtRsp;
            CmdExecuteParms.ulMaxRspLength = sizeof(MainEvtRsp);
            ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
            if (cOCTVC1_RC_OK != ulResult)
            {
                fprintf(stderr, "Error: cOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_CID failed, rc = 0x%08x\n", ulResult);
                fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
                goto ErrorHandling;
            }
        }
        else
        {
            /* 
             * If an event destination is configured, modify it to add another destination
             */
            tOCTVC1_CPP_MSG_MODULE_ADD_DEST_CMD CppDestCmd;
            tOCTVC1_CPP_MSG_MODULE_ADD_DEST_RSP CppDestRsp;
        
            /*
             * Prepare command data.
             */
            mOCTVC1_CPP_MSG_MODULE_ADD_DEST_CMD_DEF(&CppDestCmd);
            CppDestCmd.hCppObj         = MainInfoEvtRsp.hEventDestObj;
            CppDestCmd.ulCppObjPort    = 1;
            CppDestCmd.hDestObj        = g_AppCtx.hForwarder;
            CppDestCmd.ulDestObjPort   = 0;
            CppDestCmd.ulDestObjFifoId = g_AppCtx.ulForwarderFifoId;
            mOCTVC1_CPP_MSG_MODULE_ADD_DEST_CMD_SWAP(&CppDestCmd);

            /*
             * Execute the command.
             */
            mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
            CmdExecuteParms.pCmd           = &CppDestCmd;
            CmdExecuteParms.pRsp           = &CppDestRsp;
            CmdExecuteParms.ulMaxRspLength = sizeof(CppDestRsp);
            ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
            if (cOCTVC1_RC_OK != ulResult)
            {
                fprintf(stderr, "Error: cOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_CID failed, rc = 0x%08x\n", ulResult);
                fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
                goto ErrorHandling;
            }
        }
    }

    /*************************************************************************\
     * Create Vocallo buffer for the tracing mechanism.
    \*************************************************************************/
    for( i = 0; i < cOCTVC1_MAIN_TRACING_START_MAX_NUM_BUFFER; i++ )
    {
        tOCTVC1_MAIN_MSG_BUFFER_OPEN_CMD  BufferOpenCmd;
        tOCTVC1_MAIN_MSG_BUFFER_OPEN_RSP  BufferOpenRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;

        /*
         * Prepare command data.
         */
        mOCTVC1_MAIN_MSG_BUFFER_OPEN_CMD_DEF(&BufferOpenCmd);
        BufferOpenCmd.ulFormat     = cOCTVC1_BUFFER_FORMAT_MAIN_ENUM_PCAP_TRACE;
        BufferOpenCmd.ulByteLength = g_AppCtx.ulBufferSize;
        mOCTVC1_MAIN_MSG_BUFFER_OPEN_CMD_SWAP(&BufferOpenCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &BufferOpenCmd;
        CmdExecuteParms.pRsp           = &BufferOpenRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(BufferOpenRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            fprintf(stderr, "Error: cOCTVC1_MAIN_MSG_BUFFER_OPEN_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_MAIN_MSG_BUFFER_OPEN_RSP_SWAP(&BufferOpenRsp);

        printf("Buffer 0x%08x opened\n",BufferOpenRsp.hBuffer);
        /*
         * Save the handle of the opened buffer.
         */
        g_AppCtx.ahBuffer[i] = BufferOpenRsp.hBuffer;
        g_AppCtx.ulBufferSize = BufferOpenRsp.ulAllocatedByteLength;
    }

    return 0;

ErrorHandling:
    ExitApplication();
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       ExitApplication

Description:    Frees any resources used by the application.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int ExitApplication(void)
{
    tOCT_UINT32 ulResult;
    tOCT_UINT32 i;

    if( NULL != g_AppCtx.hPcapFile )
    {
        fclose( g_AppCtx.hPcapFile );
        g_AppCtx.hPcapFile = NULL;
    }

    /*************************************************************************\
     * Stop the Tracing mechanism.
    \*************************************************************************/
    if( g_AppCtx.ulTracingActiveFlag != cOCT_FALSE )
    {
        ulResult = StopTrace();
        if (cOCTVC1_RC_OK != ulResult)
        {
            goto ErrorHandling;
        }
    }

    /*************************************************************************\
     * Set event destination to INVALID.
    \*************************************************************************/

    {
        tOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_CMD MainEvtCmd;
        tOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_RSP MainEvtRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS      CmdExecuteParms;

        /*
         * Prepare command data.
         */
        mOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_CMD_DEF(&MainEvtCmd);
        mOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_CMD_SWAP(&MainEvtCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &MainEvtCmd;
        CmdExecuteParms.pRsp           = &MainEvtRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(MainEvtRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            fprintf(stderr, "Error: cOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
    }

    /*************************************************************************\
     * Close Vocallo buffer.
    \*************************************************************************/

    for( i = 0; i < cOCTVC1_MAIN_TRACING_START_MAX_NUM_BUFFER; i++ )
    {
        tOCTVC1_MAIN_MSG_BUFFER_CLOSE_CMD BufferCloseCmd;
        tOCTVC1_MAIN_MSG_BUFFER_CLOSE_RSP BufferCloseRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;

        /*
         * Prepare command data.
         */
        mOCTVC1_MAIN_MSG_BUFFER_CLOSE_CMD_DEF(&BufferCloseCmd);
        BufferCloseCmd.hBuffer = g_AppCtx.ahBuffer[i];
        mOCTVC1_MAIN_MSG_BUFFER_CLOSE_CMD_SWAP(&BufferCloseCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &BufferCloseCmd;
        CmdExecuteParms.pRsp           = &BufferCloseRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(BufferCloseRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            fprintf(stderr, "Error: cOCTVC1_MAIN_MSG_BUFFER_CLOSE_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        g_AppCtx.ahBuffer[i] = cOCTVC1_HANDLE_INVALID;
    }

    /*************************************************************************\
     * Close forwarder.
    \*************************************************************************/

    if (cOCTVC1_HANDLE_INVALID != g_AppCtx.hForwarder.aulHandle[0])
    {
        tOCTVC1_CPP_MSG_FORWARD_CLOSE_CMD ForwardCloseCmd;
        tOCTVC1_CPP_MSG_FORWARD_CLOSE_RSP ForwardCloseRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;

        /*
         * Prepare command data.
         */
        mOCTVC1_CPP_MSG_FORWARD_CLOSE_CMD_DEF(&ForwardCloseCmd);
        ForwardCloseCmd.hForward = g_AppCtx.hForwarder;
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
            fprintf(stderr, "Error: cOCTVC1_CPP_MSG_FORWARD_CLOSE_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
        g_AppCtx.hForwarder.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
    }

    /*
     * Close the packet API session.
     */
    ulResult = OctVocSamplesClosePktApiSession(&g_AppCtx.PktApiInfo);
    if (cOCTVC1_RC_OK != ulResult)
    {
        fprintf(stderr, "Error: OctVocSamplesClosePktApiSession() failed, rc = 0x%08x\n", ulResult);
        fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
    }

    return 0;

ErrorHandling:
    return -1;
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
    mOCT_PRINT_APP_VERSION_INFO("main_tracing",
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
     * Start tracing.
     */
    if (0 != StartTrace())
    {
        return 1;
    }

    /*
     * Perform the specified operation.
     */
    printf("Press any key to quit the application\n\n");
    printf("Tracing started...\n\n");

    {
        tOCTVC1_MAIN_MSG_MODULE_TRACING_BUFFER_FULL_EVT TracingBufferFullEvt;
        int lRC;
        int lTimeout = 20;
        int lStopFlag = cOCT_FALSE;

        while( 1 )
        {
            if( lStopFlag == cOCT_FALSE )
            {
                if( OctKbhit() )
                {
                    lStopFlag = cOCT_TRUE;

                    lRC = StopTrace();
                    if( 0 != lRC )
                    {
                        goto ErrorHandling;
                    }
                }
            }
            else if( --lTimeout == 0 )
            {
                break;
            }

            lRC = WaitTraceEvents(&TracingBufferFullEvt, 100);
            if (0 > lRC)
            {
                goto ErrorHandling;
            }

            if (0 == lRC)
            {
                printf("Received event for 0x%08x trace buffer...\n");
                lRC = ReadBuffer( TracingBufferFullEvt.BufferId );
                if( 0 != lRC )
                {
                    goto ErrorHandling;
                }
            }
        }
    }

    /*
     * Free any resources used by the application.
     */
    ExitApplication();

    return 0;

ErrorHandling:
    ExitApplication();

    return 1;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: cpp_api_cmd_handlers.c

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description:

    Vocallo Cell and Packet Processor (CPP) API command handlers.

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
#include "octvocsamples_cpp_api_stats.h"
#include "octvocsamples_pkt_api_session.h"
#include "octvocsamples_string_utils.h"

/* Console application's header files */
#include "cpp_api_cmd_handlers.h"

/***************************  DEFINES  ***************************************/

/*
 * Command usage and help strings.
 */
#define cCPP_RX_UDP_PORT_STATS_CMD_USAGE   "cpp-rx-udp-port-stats [ hRxUdpPort ]"
#define cCPP_RX_UDP_PORT_STATS_CMD_HELP    "Prints the statistics of a Rx UDP port."
#define cCPP_RX_UDP_CNCT_STATS_CMD_USAGE   "cpp-rx-udp-cnct-stats hRxUdpPort [ rxCnctId ]"
#define cCPP_RX_UDP_CNCT_STATS_CMD_HELP    "Prints the statistics of a Rx UDP connection."
#define cCPP_TX_UDP_CNCT_STATS_CMD_USAGE   "cpp-tx-udp-cnct-stats [ hTxUdpCnct ]"
#define cCPP_TX_UDP_CNCT_STATS_CMD_HELP    "Prints the statistics of a Tx UDP connection."
#define cCPP_RX_TCP_PORT_STATS_CMD_USAGE   "cpp-rx-tcp-port-stats [ hRxTcpPort ]"
#define cCPP_RX_TCP_PORT_STATS_CMD_HELP    "Prints the statistics of a Rx TCP port."
#define cCPP_RX_TCP_CNCT_STATS_CMD_USAGE   "cpp-rx-tcp-cnct-stats hRxTcpPort [ rxCnctId ]"
#define cCPP_RX_TCP_CNCT_STATS_CMD_HELP    "Prints the statistics of a Rx TCP connection."
#define cCPP_RX_IP_PORT_STATS_CMD_USAGE    "cpp-rx-ip-port-stats [ hRxIpPort ]"
#define cCPP_RX_IP_PORT_STATS_CMD_HELP     "Prints the statistics of a Rx IP port."
#define cCPP_MODULE_GLOBAL_STATS_CMD_USAGE "cpp-module-global-stats"
#define cCPP_MODULE_GLOBAL_STATS_CMD_HELP  "Prints the global CPP statistics."
#define cCPP_MODULE_ETH_STATS_CMD_USAGE    "cpp-module-eth-stats ethPort"
#define cCPP_MODULE_ETH_STATS_CMD_HELP     "Prints the global Ethernet statistics."
#define cCPP_MODULE_IP_STATS_CMD_USAGE     "cpp-module-ip-stats"
#define cCPP_MODULE_IP_STATS_CMD_HELP      "Prints the global IP statistics."

/***************************  PRIVATE FUNCTIONS  *****************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnCppRxUdpPortStatsCmd

Description:    "cpp-rx-udp-port-stats" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnCppRxUdpPortStatsCmd(tOCT_SHELL_OBJ f_shell,
                                  char           *f_papszToken[],
                                  tOCT_UINT32    f_ulTokens,
                                  void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hRxUdpPort;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hRxUdpPort, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintRxUdpPortStats(pPktApiInfo->pPktApiSess,
                                                    &hRxUdpPort,
                                                    &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintRxUdpPortStats() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnCppRxUdpCnctStatsCmd

Description:    "cpp-rx-udp-cnct-stats" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnCppRxUdpCnctStatsCmd(tOCT_SHELL_OBJ f_shell,
                                  char           *f_papszToken[],
                                  tOCT_UINT32    f_ulTokens,
                                  void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hRxUdpPort;
    tOCT_UINT32                  ulRxCnctId;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    OctVocStr2Handle(&hRxUdpPort, f_papszToken[1]);
    if (3 == f_ulTokens)
    {
        ulRxCnctId = strtol(f_papszToken[2], NULL, 16);
        ulGetMode  = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintRxUdpCnctStats(pPktApiInfo->pPktApiSess,
                                                    hRxUdpPort,
                                                    &ulRxCnctId,
                                                    &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintRxUdpCnctStats() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnCppTxUdpCnctStatsCmd

Description:    "cpp-tx-udp-cnct-stats" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnCppTxUdpCnctStatsCmd(tOCT_SHELL_OBJ f_shell,
                                  char           *f_papszToken[],
                                  tOCT_UINT32    f_ulTokens,
                                  void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hTxUdpCnct;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hTxUdpCnct, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintTxUdpCnctStats(pPktApiInfo->pPktApiSess,
                                                    &hTxUdpCnct,
                                                    &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintTxUdpCnctStats() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnCppRxTcpPortStatsCmd

Description:    "cpp-rx-tcp-port-stats" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnCppRxTcpPortStatsCmd(tOCT_SHELL_OBJ f_shell,
                                  char           *f_papszToken[],
                                  tOCT_UINT32    f_ulTokens,
                                  void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hRxTcpPort;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hRxTcpPort, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintRxTcpPortStats(pPktApiInfo->pPktApiSess,
                                                    &hRxTcpPort,
                                                    &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintRxTcpPortStats() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnCppRxTcpCnctStatsCmd

Description:    "cpp-rx-tcp-cnct-stats" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnCppRxTcpCnctStatsCmd(tOCT_SHELL_OBJ f_shell,
                                  char           *f_papszToken[],
                                  tOCT_UINT32    f_ulTokens,
                                  void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hRxTcpPort;
    tOCT_UINT32                  ulRxCnctId;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    OctVocStr2Handle(&hRxTcpPort, f_papszToken[1]);
    if (3 == f_ulTokens)
    {
        ulRxCnctId = strtol(f_papszToken[2], NULL, 16);
        ulGetMode  = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintRxTcpCnctStats(pPktApiInfo->pPktApiSess,
                                                    hRxTcpPort,
                                                    &ulRxCnctId,
                                                    &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintRxTcpCnctStats() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnCppRxIpPortStatsCmd

Description:    "cpp-rx-ip-port-stats" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnCppRxIpPortStatsCmd(tOCT_SHELL_OBJ f_shell,
                                 char           *f_papszToken[],
                                 tOCT_UINT32    f_ulTokens,
                                 void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hRxIpPort;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hRxIpPort, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintRxIpPortStats(pPktApiInfo->pPktApiSess,
                                                   &hRxIpPort,
                                                   &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintRxIpPortStats() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnCppModuleGlobalStatsCmd

Description:    "cpp-module-global-stats" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnCppModuleGlobalStatsCmd(tOCT_SHELL_OBJ f_shell,
                                     char           *f_papszToken[],
                                     tOCT_UINT32    f_ulTokens,
                                     void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                  ulResult;

    /* Unreferenced parameters. */
    (void)f_papszToken;
    (void)f_ulTokens;

    ulResult = OctVocSamplesPrintModuleGlobalStats(pPktApiInfo->pPktApiSess);
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintModuleGlobalStats() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnCppModuleEthStatsCmd

Description:    "cpp-module-eth-stats" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnCppModuleEthStatsCmd(tOCT_SHELL_OBJ f_shell,
                                  char           *f_papszToken[],
                                  tOCT_UINT32    f_ulTokens,
                                  void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                  ulResult;

    /* Unreferenced parameter. */
    (void)f_ulTokens;

    ulResult = OctVocSamplesPrintModuleEthStats(pPktApiInfo->pPktApiSess,
                                                strtol(f_papszToken[1], NULL, 10));
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintModuleEthStats() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnCppModuleIpStatsCmd

Description:    "cpp-module-ip-stats" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnCppModuleIpStatsCmd(tOCT_SHELL_OBJ f_shell,
                                 char           *f_papszToken[],
                                 tOCT_UINT32    f_ulTokens,
                                 void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                  ulResult;

    /* Unreferenced parameters. */
    (void)f_papszToken;
    (void)f_ulTokens;

    ulResult = OctVocSamplesPrintModuleIpStats(pPktApiInfo->pPktApiSess);
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintModuleIpStats() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}

/***************************  PUBLIC FUNCTIONS  ******************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       ShellAddCppApiCommands

Description:    Add the Cell and Packet Processor (CPP) API commands to the
                command-line interpreter.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int ShellAddCppApiCommands(tOCT_SHELL_OBJ f_shell)
{
    if (!OctShellAddCommand(f_shell,
                            OnCppModuleIpStatsCmd,
                            "cpp-module-ip-stats",
                            cCPP_MODULE_IP_STATS_CMD_USAGE,
                            cCPP_MODULE_IP_STATS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE) ||
        !OctShellAddCommand(f_shell,
                            OnCppModuleEthStatsCmd,
                            "cpp-module-eth-stats",
                            cCPP_MODULE_ETH_STATS_CMD_USAGE,
                            cCPP_MODULE_ETH_STATS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnCppModuleGlobalStatsCmd,
                            "cpp-module-global-stats",
                            cCPP_MODULE_GLOBAL_STATS_CMD_USAGE,
                            cCPP_MODULE_GLOBAL_STATS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE) ||
        !OctShellAddCommand(f_shell,
                            OnCppRxIpPortStatsCmd,
                            "cpp-rx-ip-port-stats",
                            cCPP_RX_IP_PORT_STATS_CMD_USAGE,
                            cCPP_RX_IP_PORT_STATS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnCppRxTcpCnctStatsCmd,
                            "cpp-rx-tcp-cnct-stats",
                            cCPP_RX_TCP_CNCT_STATS_CMD_USAGE,
                            cCPP_RX_TCP_CNCT_STATS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_1 | cOCT_SHELL_PARAM_MASK_2) ||
        !OctShellAddCommand(f_shell,
                            OnCppRxTcpPortStatsCmd,
                            "cpp-rx-tcp-port-stats",
                            cCPP_RX_TCP_PORT_STATS_CMD_USAGE,
                            cCPP_RX_TCP_PORT_STATS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnCppTxUdpCnctStatsCmd,
                            "cpp-tx-udp-cnct-stats",
                            cCPP_TX_UDP_CNCT_STATS_CMD_USAGE,
                            cCPP_TX_UDP_CNCT_STATS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnCppRxUdpCnctStatsCmd,
                            "cpp-rx-udp-cnct-stats",
                            cCPP_RX_UDP_CNCT_STATS_CMD_USAGE,
                            cCPP_RX_UDP_CNCT_STATS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_1 | cOCT_SHELL_PARAM_MASK_2) ||
        !OctShellAddCommand(f_shell,
                            OnCppRxUdpPortStatsCmd,
                            "cpp-rx-udp-port-stats",
                            cCPP_RX_UDP_PORT_STATS_CMD_USAGE,
                            cCPP_RX_UDP_PORT_STATS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1))
    {
        /* An error has occurred. */
        return 0;
    }

    return 1;
}


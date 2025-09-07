/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: main_api_cmd_handlers.c

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description:

    Vocallo Main API command handlers.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 27374 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/***************************  INCLUDE FILES  *********************************/

#include <stdlib.h>

/* Vocallo API header files */
#include "vocallo/main/octvc1_main_api.h"
#include "vocallo/main/octvc1_main_default.h"
#include "vocallo/main/octvc1_main_api_swap.h"
#include "vocallo/pkt_api/octvc1_pkt_api.h"
#include "vocallo/pkt_api/octvc1_pkt_api_default.h"

/* Vocallo samples' common header files */
#include "octvocsamples_main_api_stats.h"
#include "octvocsamples_pkt_api_session.h"

/* Console application's header files */
#include "main_api_cmd_handlers.h"

/***************************  DEFINES  ***************************************/

/*
 * Command usage and help strings.
 */
#define cMAIN_ETH_PORT_CONFIG_INFO_CMD_USAGE       "main-eth-port-config-info"
#define cMAIN_ETH_PORT_CONFIG_INFO_CMD_HELP        "Prints the current Ethernet ports configuration parameters."
#define cMAIN_FILE_INFO_CMD_USAGE                  "main-file-info"
#define cMAIN_FILE_INFO_CMD_HELP                   "Prints the list of files included in the Vocallo file system."
#define cMAIN_FILE_SYSTEM_INFO_CMD_USAGE           "main-file-system-info"
#define cMAIN_FILE_SYSTEM_INFO_CMD_HELP            "Prints usage information about the file system."
#define cMAIN_LICENSING_INFO_CMD_USAGE             "main-licensing-info"
#define cMAIN_LICENSING_INFO_CMD_HELP              "Prints information associated with the license provided with the Vocallo instance."
#define cMAIN_MODULE_AF_STATS_CMD_USAGE            "main-module-af-stats"
#define cMAIN_MODULE_AF_STATS_CMD_HELP             "Prints the adaptive filter statistics."
#define cMAIN_MODULE_SCHEDULER_STATS_CMD_USAGE     "main-module-scheduler-stats hVspMgrProcess"
#define cMAIN_MODULE_SCHEDULER_STATS_CMD_HELP      "Prints information and statistics on the Scheduler process."
#define cMAIN_MODULE_SW_CONFIG_INFO_CMD_USAGE      "main-module-sw-config-info"
#define cMAIN_MODULE_SW_CONFIG_INFO_CMD_HELP       "Prints the current software configuration parameters."
#define cMAIN_MODULE_VERSION_INFO_CMD_USAGE        "main-module-version-info"
#define cMAIN_MODULE_VERSION_INFO_CMD_HELP         "Prints the version information of all APIs."
#define cMAIN_OCT1010_CORE_INFO_CMD_USAGE          "main-oct1010-core-info"
#define cMAIN_OCT1010_CORE_INFO_CMD_HELP           "Prints information about each core in the OCT1010."
#define cMAIN_DEVICE_INFO_OPUS_CORE_CMD_USAGE      "main-device-info-opus-core"
#define cMAIN_DEVICE_INFO_OPUS_CORE_CMD_HELP       "Prints information about each Opus core in the device."
#define cMAIN_OCT1010_CORE_STATUS_CMD_USAGE        "main-oct1010-core-status"
#define cMAIN_OCT1010_CORE_STATUS_CMD_HELP         "Prints status of each core in the OCT1010."
#define cMAIN_DEVICE_OPUS_CORE_STATUS_CMD_USAGE    "main-device-status-opus-core"
#define cMAIN_DEVICE_OPUS_CORE_STATUS_CMD_HELP     "Prints status of each Opus core in the device."
#define cMAIN_OCT1010_INFO_CMD_USAGE               "main-oct1010-info"
#define cMAIN_OCT1010_INFO_CMD_HELP                "Prints the current hardware configuration parameters."
#define cMAIN_DEVICE_INFO_CMD_USAGE                "main-device-info"
#define cMAIN_DEVICE_INFO_CMD_HELP                 "Prints the current hardware configuration parameters."
#define cMAIN_OCT1010_RESET_CMD_USAGE              "main-oct1010-reset"
#define cMAIN_OCT1010_RESET_CMD_HELP               "Resets the OCT1010 device."
#define cMAIN_DEVICE_RESET_CMD_USAGE               "main-device-reset"
#define cMAIN_DEVICE_RESET_CMD_HELP                "Resets the device."
#define cMAIN_PROCESS_CPU_USAGE_INFO_CMD_USAGE     "main-process-cpu-usage-info hProcess"
#define cMAIN_PROCESS_CPU_USAGE_INFO_CMD_HELP      "Prints the current CPU usage of a virtual process or of a VSPMGR process and of its associated threads."

/***************************  PRIVATE FUNCTIONS  *****************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnMainEthPortConfigInfoCmd

Description:    "main-eth-port-config-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnMainEthPortConfigInfoCmd(tOCT_SHELL_OBJ f_shell,
                                      char           *f_papszToken[],
                                      tOCT_UINT32    f_ulTokens,
                                      void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                  ulResult;

    /* Unreferenced parameters. */
    (void)f_papszToken;
    (void)f_ulTokens;

    ulResult = OctVocSamplesPrintEthPortConfigInfo(pPktApiInfo->pPktApiSess);
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintEthPortConfigInfo() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnMainFileInfoCmd

Description:    "main-file-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnMainFileInfoCmd(tOCT_SHELL_OBJ f_shell,
                             char           *f_papszToken[],
                             tOCT_UINT32    f_ulTokens,
                             void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                  ulResult;

    /* Unreferenced parameters. */
    (void)f_papszToken;
    (void)f_ulTokens;

    ulResult = OctVocSamplesPrintFileInfo(pPktApiInfo->pPktApiSess);
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintFileInfo() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnMainFileSystemInfoCmd

Description:    "main-file-system-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnMainFileSystemInfoCmd(tOCT_SHELL_OBJ f_shell,
                                   char           *f_papszToken[],
                                   tOCT_UINT32    f_ulTokens,
                                   void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                  ulResult;

    /* Unreferenced parameters. */
    (void)f_papszToken;
    (void)f_ulTokens;

    ulResult = OctVocSamplesPrintFileSystemInfo(pPktApiInfo->pPktApiSess);
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintFileSystemInfo() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnMainLicensingInfoCmd

Description:    "main-licensing-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnMainLicensingInfoCmd(tOCT_SHELL_OBJ f_shell,
                                  char           *f_papszToken[],
                                  tOCT_UINT32    f_ulTokens,
                                  void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                  ulResult;

    /* Unreferenced parameters. */
    (void)f_papszToken;
    (void)f_ulTokens;

    ulResult = OctVocSamplesPrintLicensingInfo(pPktApiInfo->pPktApiSess);
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintLicensingInfo() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnMainModuleAfStatsCmd

Description:    "main-module-af-stats" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnMainModuleAfStatsCmd(tOCT_SHELL_OBJ f_shell,
                                  char           *f_papszToken[],
                                  tOCT_UINT32    f_ulTokens,
                                  void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                  ulResult;

    /* Unreferenced parameters. */
    (void)f_papszToken;
    (void)f_ulTokens;

    ulResult = OctVocSamplesPrintModuleAfStats(pPktApiInfo->pPktApiSess);
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintModuleAfStats() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnMainModuleSchedulerStatsCmd

Description:    "main-module-scheduler-stats" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnMainModuleSchedulerStatsCmd(tOCT_SHELL_OBJ f_shell,
                                         char           *f_papszToken[],
                                         tOCT_UINT32    f_ulTokens,
                                         void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                  ulResult;

    /* Unreferenced parameter. */
    (void)f_ulTokens;

    ulResult = OctVocSamplesPrintModuleSchedulerStats(pPktApiInfo->pPktApiSess,
                                                      strtol(f_papszToken[1], NULL, 16));
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintModuleSchedulerStats() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}
        
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnMainModuleSwConfigInfoCmd

Description:    "main-module-sw-config-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnMainModuleSwConfigInfoCmd(tOCT_SHELL_OBJ f_shell,
                                       char           *f_papszToken[],
                                       tOCT_UINT32    f_ulTokens,
                                       void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                  ulResult;

    /* Unreferenced parameters. */
    (void)f_papszToken;
    (void)f_ulTokens;

    ulResult = OctVocSamplesPrintModuleSwConfigInfo(pPktApiInfo->pPktApiSess);
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintModuleSwConfigInfo() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}
        
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnMainModuleVersionInfoCmd

Description:    "main-module-version-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnMainModuleVersionInfoCmd(tOCT_SHELL_OBJ f_shell,
                                      char           *f_papszToken[],
                                      tOCT_UINT32    f_ulTokens,
                                      void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                  ulResult;

    /* Unreferenced parameters. */
    (void)f_papszToken;
    (void)f_ulTokens;

    ulResult = OctVocSamplesPrintModuleVersionInfo(pPktApiInfo->pPktApiSess);
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintModuleVersionInfo() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}
        
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnMainOct1010CoreInfoCmd

Description:    "main-oct1010-core-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnMainOct1010CoreInfoCmd(tOCT_SHELL_OBJ f_shell,
                                    char           *f_papszToken[],
                                    tOCT_UINT32    f_ulTokens,
                                    void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                  ulResult;

    /* Unreferenced parameters. */
    (void)f_papszToken;
    (void)f_ulTokens;

    ulResult = OctVocSamplesPrintOct1010CoreInfo(pPktApiInfo->pPktApiSess);
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintOct1010CoreInfo() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnMainDeviceInfoOpusCoreCmd

Description:    "main-device-info-opus-core" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnMainDeviceInfoOpusCoreCmd(tOCT_SHELL_OBJ f_shell,
                                       char           *f_papszToken[],
                                       tOCT_UINT32    f_ulTokens,
                                       void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                  ulResult;

    /* Unreferenced parameters. */
    (void)f_papszToken;
    (void)f_ulTokens;

    ulResult = OctVocSamplesPrintDeviceInfoOpusCore(pPktApiInfo->pPktApiSess);
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintDeviceInfoOpusCore() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}
        
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnMainOct1010CoreStatusCmd

Description:    "main-oct1010-core-status" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnMainOct1010CoreStatusCmd(tOCT_SHELL_OBJ f_shell,
                                      char           *f_papszToken[],
                                      tOCT_UINT32    f_ulTokens,
                                      void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                  ulResult;

    /* Unreferenced parameters. */
    (void)f_papszToken;
    (void)f_ulTokens;

    ulResult = OctVocSamplesPrintOct1010CoreStatus(pPktApiInfo->pPktApiSess);
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintOct1010CoreStatus() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnMainDeviceStatusOpusCoreCmd

Description:    "main-device-status-opus-core" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnMainDeviceStatusOpusCoreCmd(tOCT_SHELL_OBJ f_shell,
                                         char           *f_papszToken[],
                                         tOCT_UINT32    f_ulTokens,
                                         void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                  ulResult;

    /* Unreferenced parameters. */
    (void)f_papszToken;
    (void)f_ulTokens;

    ulResult = OctVocSamplesPrintDeviceStatusOpusCore(pPktApiInfo->pPktApiSess);
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintDeviceStatusOpusCore() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnMainOct1010InfoCmd

Description:    "main-oct1010-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnMainOct1010InfoCmd(tOCT_SHELL_OBJ f_shell,
                                char           *f_papszToken[],
                                tOCT_UINT32    f_ulTokens,
                                void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                  ulResult;

    /* Unreferenced parameters. */
    (void)f_papszToken;
    (void)f_ulTokens;

    ulResult = OctVocSamplesPrintOct1010Info(pPktApiInfo->pPktApiSess);
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintOct1010Info() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnMainDeviceInfoCmd

Description:    "main-device-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnMainDeviceInfoCmd(tOCT_SHELL_OBJ f_shell,
                               char           *f_papszToken[],
                               tOCT_UINT32    f_ulTokens,
                               void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                  ulResult;

    /* Unreferenced parameters. */
    (void)f_papszToken;
    (void)f_ulTokens;

    ulResult = OctVocSamplesPrintDeviceInfo(pPktApiInfo->pPktApiSess);
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintDeviceInfo() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}
        
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnMainOct1010ResetCmd

Description:    "main-oct1010-reset" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnMainOct1010ResetCmd(tOCT_SHELL_OBJ f_shell,
                                 char           *f_papszToken[],
                                 tOCT_UINT32    f_ulTokens,
                                 void           *f_pvContext)
{
    tOCTVC1_MAIN_MSG_OCT1010_RESET_CMD Oct1010ResetCmd;
    tOCTVC1_MAIN_MSG_OCT1010_RESET_RSP Oct1010ResetRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS  CmdExecuteParms;
    tPOCTVOCSAMPLES_PKT_API_INFO       pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                        ulResult;

    /* Unreferenced parameters. */
    (void)f_papszToken;
    (void)f_ulTokens;

    /*
     * Prepare command data.
     */
    mOCTVC1_MAIN_MSG_OCT1010_RESET_CMD_DEF(&Oct1010ResetCmd);
    mOCTVC1_MAIN_MSG_OCT1010_RESET_CMD_SWAP(&Oct1010ResetCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &Oct1010ResetCmd;
    CmdExecuteParms.pRsp           = &Oct1010ResetRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(Oct1010ResetRsp);
    ulResult = OctVc1PktApiSessCmdExecute(pPktApiInfo->pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: cOCTVC1_MAIN_MSG_OCT1010_RESET_CID() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnMainDeviceResetCmd

Description:    "main-device-reset" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnMainDeviceResetCmd(tOCT_SHELL_OBJ f_shell,
                                char           *f_papszToken[],
                                tOCT_UINT32    f_ulTokens,
                                void           *f_pvContext)
{
    tOCTVC1_MAIN_MSG_DEVICE_RESET_CMD OctDeviceResetCmd;
    tOCTVC1_MAIN_MSG_DEVICE_RESET_RSP OctDeviceResetRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;
    tPOCTVOCSAMPLES_PKT_API_INFO      pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                       ulResult;

    /* Unreferenced parameters. */
    (void)f_papszToken;
    (void)f_ulTokens;

    /*
     * Prepare command data.
     */
    mOCTVC1_MAIN_MSG_DEVICE_RESET_CMD_DEF(&OctDeviceResetCmd);
    mOCTVC1_MAIN_MSG_DEVICE_RESET_CMD_SWAP(&OctDeviceResetCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &OctDeviceResetCmd;
    CmdExecuteParms.pRsp           = &OctDeviceResetRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(OctDeviceResetRsp);
    ulResult = OctVc1PktApiSessCmdExecute(pPktApiInfo->pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: cOCTVC1_MAIN_MSG_DEVICE_RESET_CID() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}
        
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnMainProcessCpuUsageInfoCmd

Description:    "main-process-cpu-usage-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnMainProcessCpuUsageInfoCmd(tOCT_SHELL_OBJ f_shell,
                                        char           *f_papszToken[],
                                        tOCT_UINT32    f_ulTokens,
                                        void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                  ulResult;

    /* Unreferenced parameter. */
    (void)f_ulTokens;

    ulResult = OctVocSamplesPrintProcessCpuUsageInfo(pPktApiInfo->pPktApiSess,
                                                     strtol(f_papszToken[1], NULL, 16));
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintProcessCpuUsageInfo() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}

/***************************  PUBLIC FUNCTIONS  ******************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       ShellAddMainApiCommands

Description:    Add the Main API commands to the command-line interpreter.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int ShellAddMainApiCommands(tOCT_SHELL_OBJ f_shell)
{
    if (!OctShellAddCommand(f_shell,
                            OnMainProcessCpuUsageInfoCmd,
                            "main-process-cpu-usage-info",
                            cMAIN_PROCESS_CPU_USAGE_INFO_CMD_USAGE,
                            cMAIN_PROCESS_CPU_USAGE_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnMainOct1010ResetCmd,
                            "main-oct1010-reset",
                            cMAIN_OCT1010_RESET_CMD_USAGE,
                            cMAIN_OCT1010_RESET_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE) ||
        !OctShellAddCommand(f_shell,
                            OnMainDeviceResetCmd,
                            "main-device-reset",
                            cMAIN_DEVICE_RESET_CMD_USAGE,
                            cMAIN_DEVICE_RESET_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE) ||
        !OctShellAddCommand(f_shell,
                            OnMainOct1010InfoCmd,
                            "main-oct1010-info",
                            cMAIN_OCT1010_INFO_CMD_USAGE,
                            cMAIN_OCT1010_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE) ||
        !OctShellAddCommand(f_shell,
                            OnMainDeviceInfoCmd,
                            "main-device-info",
                            cMAIN_DEVICE_INFO_CMD_USAGE,
                            cMAIN_DEVICE_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE) ||
        !OctShellAddCommand(f_shell,
                            OnMainOct1010CoreStatusCmd,
                            "main-oct1010-core-status",
                            cMAIN_OCT1010_CORE_STATUS_CMD_USAGE,
                            cMAIN_OCT1010_CORE_STATUS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE) ||
        !OctShellAddCommand(f_shell,
                            OnMainDeviceStatusOpusCoreCmd,
                            "main-device-status-opus-core",
                            cMAIN_DEVICE_OPUS_CORE_STATUS_CMD_USAGE,
                            cMAIN_DEVICE_OPUS_CORE_STATUS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE) ||
        !OctShellAddCommand(f_shell,
                            OnMainOct1010CoreInfoCmd,
                            "main-oct1010-core-info",
                            cMAIN_OCT1010_CORE_INFO_CMD_USAGE,
                            cMAIN_OCT1010_CORE_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE) ||
        !OctShellAddCommand(f_shell,
                            OnMainDeviceInfoOpusCoreCmd,
                            "main-device-info-opus-core",
                            cMAIN_DEVICE_INFO_OPUS_CORE_CMD_USAGE,
                            cMAIN_DEVICE_INFO_OPUS_CORE_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE) ||
        !OctShellAddCommand(f_shell,
                            OnMainModuleVersionInfoCmd,
                            "main-module-version-info",
                            cMAIN_MODULE_VERSION_INFO_CMD_USAGE,
                            cMAIN_MODULE_VERSION_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE) ||
        !OctShellAddCommand(f_shell,
                            OnMainModuleSwConfigInfoCmd,
                            "main-module-sw-config-info",
                            cMAIN_MODULE_SW_CONFIG_INFO_CMD_USAGE,
                            cMAIN_MODULE_SW_CONFIG_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE) ||
		!OctShellAddCommand(f_shell,
                            OnMainModuleAfStatsCmd,
                            "main-module-af-stats",
                            cMAIN_MODULE_AF_STATS_CMD_USAGE,
                            cMAIN_MODULE_AF_STATS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE) ||
        !OctShellAddCommand(f_shell,
                            OnMainModuleSchedulerStatsCmd,
                            "main-module-scheduler-stats",
                            cMAIN_MODULE_SCHEDULER_STATS_CMD_USAGE,
                            cMAIN_MODULE_SCHEDULER_STATS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnMainLicensingInfoCmd,
                            "main-licensing-info",
                            cMAIN_LICENSING_INFO_CMD_USAGE,
                            cMAIN_LICENSING_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE) ||
        !OctShellAddCommand(f_shell,
                            OnMainFileSystemInfoCmd,
                            "main-file-system-info",
                            cMAIN_FILE_SYSTEM_INFO_CMD_USAGE,
                            cMAIN_FILE_SYSTEM_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE) ||
        !OctShellAddCommand(f_shell,
                            OnMainFileInfoCmd,
                            "main-file-info",
                            cMAIN_FILE_INFO_CMD_USAGE,
                            cMAIN_FILE_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE) ||
        !OctShellAddCommand(f_shell,
                            OnMainEthPortConfigInfoCmd,
                            "main-eth-port-config-info",
                            cMAIN_ETH_PORT_CONFIG_INFO_CMD_USAGE,
                            cMAIN_ETH_PORT_CONFIG_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE))
    {
        /* An error has occurred. */
        return 0;
    }

    return 1;
}


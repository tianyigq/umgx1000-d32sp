/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: octvocsamples_main_api_stats.c

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

    Vocallo Main API statistics.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 37428 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/***************************  INCLUDE FILES  *********************************/

#include <stdio.h>
#include <string.h>

/* Vocallo API header files */
#include "vocallo/main/octvc1_main_api.h"
#include "vocallo/main/octvc1_main_default.h"
#include "vocallo/main/octvc1_main_api_swap.h"
#include "vocallo/pkt_api/octvc1_pkt_api.h"
#include "vocallo/pkt_api/octvc1_pkt_api_default.h"

/* Vocallo samples' common header files */
#include "octvocsamples_hexdump.h"
#include "octvocsamples_net_api_stats.h"
#include "octvocsamples_string_utils.h"

/***************************  PUBLIC FUNCTIONS  ******************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintEthPortConfigInfo

Description:    Prints the current Ethernet ports configuration parameters.

Note:           See the Main API documentation for the
                cOCTVC1_MAIN_MSG_ETH_INFO_PORT_CONFIG_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintEthPortConfigInfo(tPOCTVC1_PKT_API_SESS f_pPktApiSess)
{
    tOCTVC1_MAIN_MSG_ETH_INFO_PORT_CONFIG_CMD EthInfoPortConfigCmd;
    tOCTVC1_MAIN_MSG_ETH_INFO_PORT_CONFIG_RSP EthInfoPortConfigRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS         CmdExecuteParms;
    char                                      szMacAddr[20];
    tOCT_UINT32                               ulResult;
    tOCT_UINT32                               i;

    /*
     * Prepare command data.
     */
    mOCTVC1_MAIN_MSG_ETH_INFO_PORT_CONFIG_CMD_DEF(&EthInfoPortConfigCmd);
    mOCTVC1_MAIN_MSG_ETH_INFO_PORT_CONFIG_CMD_SWAP(&EthInfoPortConfigCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &EthInfoPortConfigCmd;
    CmdExecuteParms.pRsp           = &EthInfoPortConfigRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(EthInfoPortConfigRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_MAIN_MSG_ETH_INFO_PORT_CONFIG_RSP_SWAP(&EthInfoPortConfigRsp);

    /*
     * Print the information.
     */
    printf("+-- ETHERNET PORT CONFIGURATION ----------------------------------------------\n");
    for (i = 0; i < 2; i++)
    {
        printf("| Ethernet Port %u\n", i);
        printf("|  Dynamic Configuration\n");
        OctVocSamplesMacAddr2Str(szMacAddr, EthInfoPortConfigRsp.aDynamic[i].MacAddress.abyMacAddress);
        printf("|   EthPortEnableFlag       : %u\n", EthInfoPortConfigRsp.aDynamic[i].ulEthPortEnableFlag);
        printf("|   MacAddress              : %s\n", szMacAddr);		
        printf("|   AcceptAllMacFlag        : %u\n", EthInfoPortConfigRsp.aDynamic[i].ulAcceptAllMacFlag);
        printf("|   AcceptUnicastFlag       : %u\n", EthInfoPortConfigRsp.aDynamic[i].ulAcceptUnicastFlag);
        printf("|   AcceptMulticastFlag     : %u\n", EthInfoPortConfigRsp.aDynamic[i].ulAcceptMulticastFlag);
        printf("|   AcceptBadCrcPktFlag     : %u\n", EthInfoPortConfigRsp.aDynamic[i].ulAcceptBadCrcPktFlag);
        printf("|   AcceptLongPktFormatFlag : %u\n", EthInfoPortConfigRsp.aDynamic[i].ulAcceptLongPktFormatFlag);
        printf("|   BroadcastForwardPort    : 0x%08x\n", EthInfoPortConfigRsp.aDynamic[i].ulBroadcastForwardPort);
        printf("|   MulticastForwardPort    : 0x%08x\n", EthInfoPortConfigRsp.aDynamic[i].ulMulticastForwardPort);
        printf("|   UnicastForwardPort      : 0x%08x\n", EthInfoPortConfigRsp.aDynamic[i].ulUnicastForwardPort);
        printf("|   RxMirrorForwardPor      : 0x%08x\n", EthInfoPortConfigRsp.aDynamic[i].ulRxMirrorForwardPort);
        printf("|   RestrictedApiFlag       : %u\n", EthInfoPortConfigRsp.aDynamic[i].ulRestrictedApiFlag);
        printf("|  Static Configuration\n");     
        printf("|   InterfaceType           : %u\n", EthInfoPortConfigRsp.aStatic[i].ulInterfaceType);        
        printf("|   Mode                    : %u\n", EthInfoPortConfigRsp.aStatic[i].ulMode);
        printf("|   Speed                   : %u\n", EthInfoPortConfigRsp.aStatic[i].ulSpeed);
        printf("|   FullDuplexFlag          : %u\n", EthInfoPortConfigRsp.aStatic[i].ulFullDuplexFlag);
        printf("|   PhyAddress              : %u\n", EthInfoPortConfigRsp.aStatic[i].ulPhyAddress);
        printf("|   PktQueuesByteSize       : %u\n", EthInfoPortConfigRsp.aStatic[i].ulPktQueuesByteSize);
    }
    printf("\n");

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintFileInfo

Description:    Prints the list of files included in the Vocallo file system.

Note:           See the Main API documentation for the
                cOCTVC1_MAIN_MSG_FILE_SYSTEM_INFO_FILE_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintFileInfo(tPOCTVC1_PKT_API_SESS f_pPktApiSess)
{
    tOCTVC1_MAIN_MSG_FILE_SYSTEM_INFO_FILE_CMD    FileInfoCmd;
    tOCTVC1_MAIN_MSG_FILE_SYSTEM_INFO_FILE_RSP    FileInfoRsp;
    tOCTVC1_MAIN_FILE_SYSTEM_FILE_CURSOR          FileCursor;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;
    tOCT_UINT32                       ulResult;
    tOCT_UINT32                       i = 0;

    FileCursor.ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;

    printf("+-- FILE INFORMATION ---------------------------------------------------------\n");
    do
    {
        /*
         * Prepare command data.
         */
        mOCTVC1_MAIN_MSG_FILE_SYSTEM_INFO_FILE_CMD_DEF(&FileInfoCmd);
        FileInfoCmd.ObjectGet = FileCursor;
        mOCTVC1_MAIN_MSG_FILE_SYSTEM_INFO_FILE_CMD_SWAP(&FileInfoCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &FileInfoCmd;
        CmdExecuteParms.pRsp           = &FileInfoRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(FileInfoRsp);
        ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_MAIN_MSG_FILE_SYSTEM_INFO_FILE_RSP_SWAP(&FileInfoRsp);

        /*
         * Print the information.
         */
        printf("| File %u\n", i++);
		printf("|  FileName   : %s\n", FileInfoRsp.ObjectGet.szFileName);
        printf("|  AccessMode : 0x%08x\n", FileInfoRsp.ulAccessMode);
        
        strncpy((char *)FileCursor.szFileName, (char *)FileInfoRsp.ObjectGet.szFileName, cOCTVC1_MAIN_FILE_NAME_MAX_LENGTH - 1);
        FileCursor.ulGetMode = FileInfoRsp.ObjectGet.ulGetMode;
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != FileInfoRsp.ObjectGet.ulGetMode);
    printf("\n");

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintFileSystemInfo

Description:    Prints usage information about the file system.

Note:           See the Main API documentation for the
                cOCTVC1_MAIN_MSG_FILE_SYSTEM_INFO_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintFileSystemInfo(tPOCTVC1_PKT_API_SESS f_pPktApiSess)
{
    tOCTVC1_MAIN_MSG_FILE_SYSTEM_INFO_CMD FileSystemInfoCmd;
    tOCTVC1_MAIN_MSG_FILE_SYSTEM_INFO_RSP FileSystemInfoRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS     CmdExecuteParms;
    tOCT_UINT32                           ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_MAIN_MSG_FILE_SYSTEM_INFO_CMD_DEF(&FileSystemInfoCmd);
    mOCTVC1_MAIN_MSG_FILE_SYSTEM_INFO_CMD_SWAP(&FileSystemInfoCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &FileSystemInfoCmd;
    CmdExecuteParms.pRsp           = &FileSystemInfoRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(FileSystemInfoRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_MAIN_MSG_FILE_SYSTEM_INFO_RSP_SWAP(&FileSystemInfoRsp);

    /*
     * Print the information.
     */
    printf("+-- FILE SYSTEM INFORMATION --------------------------------------------------\n");
    printf("| MaxFileEntry           : %u\n", FileSystemInfoRsp.ulMaxFileEntry);
    printf("\n");

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintLicensingInfo

Description:    Prints information associated with the license provided with
                the Vocallo instance.

Note:           See the Main API documentation for the
                cOCTVC1_MAIN_MSG_LICENSING_INFO_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintLicensingInfo(tPOCTVC1_PKT_API_SESS f_pPktApiSess)
{
    tOCTVC1_MAIN_MSG_LICENSING_INFO_CMD LicensingInfoCmd;
    tOCTVC1_MAIN_MSG_LICENSING_INFO_RSP LicensingInfoRsp;
    tOCTVC1_MAIN_LICENSING_CURSOR       LicensingCursor;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS   CmdExecuteParms;
    tOCT_UINT32                         ulResult;
    tOCT_UINT32                         i = 0;

    LicensingCursor.ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;

    printf("+-- LICENSING INFORMATION ----------------------------------------------------\n");
    do
    {
        /*
         * Prepare command data.
         */
        mOCTVC1_MAIN_MSG_LICENSING_INFO_CMD_DEF(&LicensingInfoCmd);
        LicensingInfoCmd.ObjectGet = LicensingCursor;
        mOCTVC1_MAIN_MSG_LICENSING_INFO_CMD_SWAP(&LicensingInfoCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &LicensingInfoCmd;
        CmdExecuteParms.pRsp           = &LicensingInfoRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(LicensingInfoRsp);
        ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_MAIN_MSG_LICENSING_INFO_RSP_SWAP(&LicensingInfoRsp);

        /*
         * Print the information.
         */
        printf("| Feature %u\n", i++);
		printf("|  FeatureName  : %s\n", LicensingInfoRsp.ObjectGet.szFeatureName);
        printf("|  FeatureType  : %u\n", LicensingInfoRsp.ulFeatureType);
        printf("|  ManagedFlag  : %u\n", LicensingInfoRsp.ulManagedFlag);
        printf("|  LicenseValue : 0x%08x\n", LicensingInfoRsp.ulLicenseValue);
        printf("|  CurrentCount : %u\n", LicensingInfoRsp.ulCurrentCount);

        strncpy((char *)LicensingCursor.szFeatureName, (char *)LicensingInfoRsp.ObjectGet.szFeatureName, cOCTVC1_MAIN_API_LICENSING_MAX_STRING_LENGTH - 1);
        LicensingCursor.ulGetMode = LicensingInfoRsp.ObjectGet.ulGetMode;
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != LicensingInfoRsp.ObjectGet.ulGetMode);
    printf("\n");

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintModuleAfStats

Description:    Prints the adaptive filter statistics.

Note:           See the Main API documentation for the
                cOCTVC1_MAIN_MSG_MODULE_STATS_AF_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintModuleAfStats(tPOCTVC1_PKT_API_SESS f_pPktApiSess)
{
    tOCTVC1_MAIN_MSG_MODULE_STATS_AF_CMD ModuleStatsAfCmd;
    tOCTVC1_MAIN_MSG_MODULE_STATS_AF_RSP ModuleStatsAfRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
    tOCT_UINT32                          ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_MAIN_MSG_MODULE_STATS_AF_CMD_DEF(&ModuleStatsAfCmd);
    mOCTVC1_MAIN_MSG_MODULE_STATS_AF_CMD_SWAP(&ModuleStatsAfCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &ModuleStatsAfCmd;
    CmdExecuteParms.pRsp           = &ModuleStatsAfRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(ModuleStatsAfRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_MAIN_MSG_MODULE_STATS_AF_RSP_SWAP(&ModuleStatsAfRsp);

    /*
     * Print the statistics.
     */
    printf("+-- MODULE AF STATISTICS -----------------------------------------------------\n");
    printf("| RequestCnt               : %u\n", ModuleStatsAfRsp.ulRequestCnt);
    printf("| AbortCnt                 : %u\n", ModuleStatsAfRsp.ulAbortCnt);
    printf("| AverageProcessingDelay   : %u (in 125 us)\n", ModuleStatsAfRsp.ulAverageProcessingDelay);
    printf("| PeakProcessingDelay      : %u (in 125 us)\n", ModuleStatsAfRsp.ulPeakProcessingDelay);
    printf("| NumOfRequestBySec        : %u\n", ModuleStatsAfRsp.ulNumOfRequestBySec);
    printf("| AverageNumOfRequestBySec : %u\n", ModuleStatsAfRsp.ulAverageNumOfRequestBySec);
    printf("| PeakNumOfRequestBySec    : %u\n", ModuleStatsAfRsp.ulPeakNumOfRequestBySec);
    printf("\n");

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintModuleSchedulerStats

Description:    Prints information and statistics on the scheduler process.

Note:           See the Main API documentation for the
                cOCTVC1_MAIN_MSG_MODULE_STATS_SCHEDULER_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintModuleSchedulerStats(tPOCTVC1_PKT_API_SESS f_pPktApiSess,
                                                   tOCT_UINT32           f_hVspMgrProcess)
{
    tOCTVC1_MAIN_MSG_MODULE_STATS_SCHEDULER_CMD ModuleStatsSchedulerCmd;
    tOCTVC1_MAIN_MSG_MODULE_STATS_SCHEDULER_RSP ModuleStatsSchedulerRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS           CmdExecuteParms;
    tOCT_UINT32                                 ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_MAIN_MSG_MODULE_STATS_SCHEDULER_CMD_DEF(&ModuleStatsSchedulerCmd);
    ModuleStatsSchedulerCmd.hVspMgrProcess = f_hVspMgrProcess;
    mOCTVC1_MAIN_MSG_MODULE_STATS_SCHEDULER_CMD_SWAP(&ModuleStatsSchedulerCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &ModuleStatsSchedulerCmd;
    CmdExecuteParms.pRsp           = &ModuleStatsSchedulerRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(ModuleStatsSchedulerRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_MAIN_MSG_MODULE_STATS_SCHEDULER_RSP_SWAP(&ModuleStatsSchedulerRsp);

    /*
     * Print the statistics.
     */
    printf("+-- MODULE SCHEDULER STATISTICS (%08x) -----------------------------------\n",
            f_hVspMgrProcess);
    printf("| NumActiveCore         	 : %u\n", ModuleStatsSchedulerRsp.ulNumActiveCore);
    printf("| RegisteredMsPerSecond 	 : %u\n", ModuleStatsSchedulerRsp.ulRegisteredMsPerSecond);
    printf("| DataPktCnt            	 : %u\n", ModuleStatsSchedulerRsp.ulDataPktCnt);
    printf("| CtrlCmdCnt            	 : %u\n", ModuleStatsSchedulerRsp.ulCtrlCmdCnt);
    printf("| DataPktLostCnt        	 : %u\n", ModuleStatsSchedulerRsp.ulDataPktLostCnt);
    printf("| CtrlCmdLostCnt        	 : %u\n", ModuleStatsSchedulerRsp.ulCtrlCmdLostCnt);
    printf("| TimeoutCoreMask       	 : 0x%08x\n", ModuleStatsSchedulerRsp.ulTimeoutCoreMask);
	printf("| SchedulerCoreUsagePercent	 : %u\n", ModuleStatsSchedulerRsp.ulSchedulerCoreUsagePercent);
	printf("| MipsProtectionCnt			 : %u\n", ModuleStatsSchedulerRsp.ulMipsProtectionCnt);
    printf("\n");

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintModuleSwConfigInfo

Description:    Prints the current software configuration parameters.

Note:           See the Main API documentation for the
                cOCTVC1_MAIN_MSG_MODULE_GET_SW_CONFIG_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintModuleSwConfigInfo(tPOCTVC1_PKT_API_SESS f_pPktApiSess)
{
    tOCTVC1_MAIN_MSG_MODULE_GET_SW_CONFIG_CMD ModuleGetSwConfigCmd;
    tOCTVC1_MAIN_MSG_MODULE_GET_SW_CONFIG_RSP ModuleGetSwConfigRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS         CmdExecuteParms;
    tOCT_UINT32                               ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_MAIN_MSG_MODULE_GET_SW_CONFIG_CMD_DEF(&ModuleGetSwConfigCmd);
    mOCTVC1_MAIN_MSG_MODULE_GET_SW_CONFIG_CMD_SWAP(&ModuleGetSwConfigCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &ModuleGetSwConfigCmd;
    CmdExecuteParms.pRsp           = &ModuleGetSwConfigRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(ModuleGetSwConfigRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_MAIN_MSG_MODULE_GET_SW_CONFIG_RSP_SWAP(&ModuleGetSwConfigRsp);

    /*
     * Print the information.
     */
    printf("+-- MODULE SOFTWARE CONFIGURATION --------------------------------------------\n");
    printf("| MaxApiSession             : %u\n", ModuleGetSwConfigRsp.ulMaxApiSession);
    printf("| FifoPool0ByteSize         : %u\n", ModuleGetSwConfigRsp.ulFifoPool0ByteSize);
    printf("| FifoPool1ByteSize         : %u\n", ModuleGetSwConfigRsp.ulFifoPool1ByteSize);
    printf("| FifoPool2ByteSize         : %u\n", ModuleGetSwConfigRsp.ulFifoPool2ByteSize);
    printf("| MaxNumVspCore             : %u\n", ModuleGetSwConfigRsp.ulMaxNumVspCore);
    printf("| TdmFramePolarity          : %u\n", ModuleGetSwConfigRsp.ulTdmFramePolarity);
    printf("| TdmFrameSamplingMode      : %u\n", ModuleGetSwConfigRsp.ulTdmFrameSamplingMode);
    printf("| TdmDataSamplingMode       : %u\n", ModuleGetSwConfigRsp.ulTdmDataSamplingMode);
    printf("| TdmDataResolution         : %u\n", ModuleGetSwConfigRsp.ulTdmDataResolution);
    printf("| TdmNumStream              : %u\n", ModuleGetSwConfigRsp.ulTdmNumStream);
    printf("| TdmStreamFrequency        : %u\n", ModuleGetSwConfigRsp.ulTdmStreamFrequency);
    printf("| TdmNumTsst                : %u\n", ModuleGetSwConfigRsp.ulTdmNumTsst);
    printf("| TdmFromTsstBufferSizeMs   : %u\n", ModuleGetSwConfigRsp.ulTdmFromTsstBufferSizeMs);
    printf("| TdmToTsstBufferSizeMs     : %u\n", ModuleGetSwConfigRsp.ulTdmToTsstBufferSizeMs);
    printf("| TdmLoopbackFlag           : %u\n", ModuleGetSwConfigRsp.ulTdmLoopbackFlag);
	printf("| TdmDisabledFrameSrc       : %u\n", ModuleGetSwConfigRsp.ulTdmDisabledFrameSrc);
    printf("| TdmOutputEnableConfigFlag : %u\n", ModuleGetSwConfigRsp.ulTdmOutputEnableConfigFlag);
	printf("| MaxNumBuffer     		    : %u\n", ModuleGetSwConfigRsp.ulMaxNumBuffer);
    printf("\n");

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintModuleVersionInfo

Description:    Prints the version information of all APIs.

Note:           See the Main API documentation for the
                cOCTVC1_MAIN_MSG_MODULE_GET_VERSION_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintModuleVersionInfo(tPOCTVC1_PKT_API_SESS f_pPktApiSess)
{
    tOCTVC1_MAIN_MSG_MODULE_GET_VERSION_CMD ModuleGetVersionCmd;
    tOCTVC1_MAIN_MSG_MODULE_GET_VERSION_RSP ModuleGetVersionRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS       CmdExecuteParms;
    tOCT_UINT32                             ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_MAIN_MSG_MODULE_GET_VERSION_CMD_DEF(&ModuleGetVersionCmd);
    mOCTVC1_MAIN_MSG_MODULE_GET_VERSION_CMD_SWAP(&ModuleGetVersionCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &ModuleGetVersionCmd;
    CmdExecuteParms.pRsp           = &ModuleGetVersionRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(ModuleGetVersionRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_MAIN_MSG_MODULE_GET_VERSION_RSP_SWAP(&ModuleGetVersionRsp);

    /*
     * Print the information.
     */
    printf("+-- MODULE VERSION INFORMATION -----------------------------------------------\n");
    printf("| FirmwareVersion    : %s\n", ModuleGetVersionRsp.szFirmwareVersion);
    printf("| MainApiVersion     : %s\n", ModuleGetVersionRsp.szMainApiVersion);
    printf("| CppApiVersion      : %s\n", ModuleGetVersionRsp.szCppApiVersion);
    printf("| VspMpVocApiVersion : %s\n", ModuleGetVersionRsp.szVspMpVocApiVersion);
    printf("| VspMpVidApiVersion : %s\n", ModuleGetVersionRsp.szVspMpVidApiVersion);
    printf("| NetApiVersion      : %s\n", ModuleGetVersionRsp.szNetApiVersion);
    printf("\n");

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintOct1010Info

Description:    Prints the current hardware configuration parameters.

Noter           See the Main API documentation for the
                cOCTVC1_MAIN_MSG_OCT1010_INFO_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintOct1010Info(tPOCTVC1_PKT_API_SESS f_pPktApiSess)
{
    tOCTVC1_MAIN_MSG_OCT1010_INFO_CMD Oct1010InfoCmd;
    tOCTVC1_MAIN_MSG_OCT1010_INFO_RSP Oct1010InfoRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;
    char                              szMacAddr[20];
    tOCT_UINT32                       ulResult;
    tOCT_UINT32                       i;

    /*
     * Prepare command data.
     */
    mOCTVC1_MAIN_MSG_OCT1010_INFO_CMD_DEF(&Oct1010InfoCmd);
    mOCTVC1_MAIN_MSG_OCT1010_INFO_CMD_SWAP(&Oct1010InfoCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &Oct1010InfoCmd;
    CmdExecuteParms.pRsp           = &Oct1010InfoRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(Oct1010InfoRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_MAIN_MSG_OCT1010_INFO_RSP_SWAP(&Oct1010InfoRsp);

    /*
     * Print the information.
     */
    printf("+-- OCT1010 INFORMATION ------------------------------------------------------\n");
    printf("| OCT1010Version       : %s\n", Oct1010InfoRsp.szOCT1010Version);
    printf("| SerialNumber         : %u\n", Oct1010InfoRsp.ulSerialNumber);
    printf("| ProjectNumber        : %u\n", Oct1010InfoRsp.ulProjectNumber);
    for (i = 0; i < cOCTVC1_MAIN_OCT1010_ETH_MAX_NUM_PORT; i++)
    {
        OctVocSamplesMacAddr2Str(szMacAddr, Oct1010InfoRsp.aOCT1010MacAddress[i].abyMacAddress);
        printf("| OCT1010MacAddress[%u] : %s\n", i, szMacAddr);
    }
    printf("| OCT1010IDVersion     : %s\n", Oct1010InfoRsp.szOCT1010IDVersion);
    printf("| TdmNumStream         : %u\n", Oct1010InfoRsp.ulTdmNumStream);
    printf("| TdmStreamFrequency   : %u\n", Oct1010InfoRsp.ulTdmStreamFrequency);
    for (i = 0; i < cOCTVC1_MAIN_ETH_MAX_NUM_PORT; i++)
    {
        OctVocSamplesMacAddr2Str(szMacAddr, Oct1010InfoRsp.aMacAddress[i].abyMacAddress);
        printf("| MacAddress[%u]        : %s\n", i, szMacAddr);
    }
    printf("| UserInfo :\n");
    printf("\"\n%s\n",(tOCT_UINT8 *)Oct1010InfoRsp.aulUserInfo);
    printf("\"\n\n\n");

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintDeviceInfo

Description:    Prints the current hardware configuration parameters.

Noter           See the Main API documentation for the
                cOCTVC1_MAIN_MSG_DEVICE_INFO_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintDeviceInfo(tPOCTVC1_PKT_API_SESS f_pPktApiSess)
{
    tOCTVC1_MAIN_MSG_DEVICE_INFO_CMD  DeviceInfoCmd;
    tOCTVC1_MAIN_MSG_DEVICE_INFO_RSP  DeviceInfoRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;
    char                              szDeviceType[20];
    char *                            szResult;
    tOCT_UINT32                       ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_MAIN_MSG_DEVICE_INFO_CMD_DEF(&DeviceInfoCmd);
    mOCTVC1_MAIN_MSG_DEVICE_INFO_CMD_SWAP(&DeviceInfoCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &DeviceInfoCmd;
    CmdExecuteParms.pRsp           = &DeviceInfoRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(DeviceInfoRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_MAIN_MSG_DEVICE_INFO_RSP_SWAP(&DeviceInfoRsp);

    switch(DeviceInfoRsp.ulDeviceType)
    {
    case cOCTDEV_DEVICES_TYPE_ENUM_INVALID:
        sprintf(szDeviceType, "INVALID");
        break;
    case cOCTDEV_DEVICES_TYPE_ENUM_OCT1010:
        sprintf(szDeviceType, "OCT1010");
        break;
    case cOCTDEV_DEVICES_TYPE_ENUM_OCT2200:
        sprintf(szDeviceType, "OCT2200");
        break;
    }

    /*
     * Print the information.
     */
    printf("+-- DEVICE INFORMATION ------------------------------------------------------\n");
    printf("| DeviceType           : %s\n", szDeviceType);
    printf("| DeviceInfo :\n");
    szResult = strtok( (char *)DeviceInfoRsp.abyDeviceInfo, ";" );
    while(NULL != szResult)
    {
        printf("| %s\n",szResult);
        szResult = strtok( NULL, ";" );
    }
    printf("| \n");
    szResult = strtok( (char *)DeviceInfoRsp.abyUserInfo, ";\n" );
    printf("| UserInfo :\n");
    while(NULL != szResult)
    {
        printf("| %s\n",szResult);
        szResult = strtok( NULL, ";\n" );
    }
    printf("|\n\n");

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintOct1010CoreInfo

Description:    Prints information about each core in the OCT1010.

Note:           See the Main API documentation for the
                cOCTVC1_MAIN_MSG_OCT1010_INFO_CORE_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintOct1010CoreInfo(tPOCTVC1_PKT_API_SESS f_pPktApiSess)
{
    tOCTVC1_MAIN_MSG_OCT1010_INFO_CORE_CMD Oct1010InfoCoreCmd;
    tOCTVC1_MAIN_MSG_OCT1010_INFO_CORE_RSP Oct1010InfoCoreRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS      CmdExecuteParms;
    tOCT_UINT32                            ulResult;
    tOCT_UINT32                            i;

    /*
     * Prepare command data.
     */
    mOCTVC1_MAIN_MSG_OCT1010_INFO_CORE_CMD_DEF(&Oct1010InfoCoreCmd);
    mOCTVC1_MAIN_MSG_OCT1010_INFO_CORE_CMD_SWAP(&Oct1010InfoCoreCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &Oct1010InfoCoreCmd;
    CmdExecuteParms.pRsp           = &Oct1010InfoCoreRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(Oct1010InfoCoreRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_MAIN_MSG_OCT1010_INFO_CORE_RSP_SWAP(&Oct1010InfoCoreRsp);

    /*
     * Print the information.
     */
    printf("+-- OCT1010 CORE INFORMATION -------------------------------------------------\n");
    for (i = 0; i < 15; i++)
    {
        printf("| Core %u\n", i);
		printf("|  Process 			: %u\n", Oct1010InfoCoreRsp.aCoreInfo[i].hProcess);
		printf("|  Thread  			: %u\n", Oct1010InfoCoreRsp.aCoreInfo[i].hThread);
		printf("|  ProcessImageType : %u\n", Oct1010InfoCoreRsp.aCoreInfo[i].ulProcessImageType);
        printf("|  ProcessImageName : %s\n", Oct1010InfoCoreRsp.aCoreInfo[i].szProcessImageName);
    }
    printf("\n");

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintDeviceInfoOpusCore

Description:    Prints information about each core in the device.

Note:           See the Main API documentation for the
                cOCTVC1_MAIN_MSG_DEVICE_INFO_OPUS_CORE_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintDeviceInfoOpusCore(tPOCTVC1_PKT_API_SESS f_pPktApiSess)
{
    tOCTVC1_MAIN_MSG_DEVICE_INFO_OPUS_CORE_CMD DeviceInfoOpusCoreCmd;
    tOCTVC1_MAIN_MSG_DEVICE_INFO_OPUS_CORE_RSP DeviceInfoOpusCoreRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS          CmdExecuteParms;
    tOCT_UINT32                                ulResult;
    tOCT_UINT32                                i;

    /*
     * Prepare command data.
     */
    mOCTVC1_MAIN_MSG_DEVICE_INFO_OPUS_CORE_CMD_DEF(&DeviceInfoOpusCoreCmd);
    mOCTVC1_MAIN_MSG_DEVICE_INFO_OPUS_CORE_CMD_SWAP(&DeviceInfoOpusCoreCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &DeviceInfoOpusCoreCmd;
    CmdExecuteParms.pRsp           = &DeviceInfoOpusCoreRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(DeviceInfoOpusCoreRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_MAIN_MSG_DEVICE_INFO_OPUS_CORE_RSP_SWAP(&DeviceInfoOpusCoreRsp);

    /*
     * Print the information.
     */
    printf("+-- OPUS CORE INFORMATION -------------------------------------------------\n");
    for (i = 0; i < cOCTVC1_MAIN_MAX_CORE_NUMBER; i++)
    {
        printf("| Core %u\n", i);
		printf("|  Process 			: %u\n", DeviceInfoOpusCoreRsp.aCoreInfo[i].hProcess);
        printf("|  PhysicalCoreId   : %u\n", DeviceInfoOpusCoreRsp.aCoreInfo[i].ulPhysicalCoreId);
		printf("|  ProcessImageType : %u\n", DeviceInfoOpusCoreRsp.aCoreInfo[i].ulProcessImageType);
    }
    printf("\n");

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintOct1010CoreStatus

Description:    Prints status of each core in the OCT1010.

Note:           See the Main API documentation for the
                cOCTVC1_MAIN_MSG_OCT1010_STATUS_CORE_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintOct1010CoreStatus(tPOCTVC1_PKT_API_SESS f_pPktApiSess)
{
    tOCTVC1_MAIN_MSG_OCT1010_STATUS_CORE_CMD Oct1010StatusCoreCmd;
    tOCTVC1_MAIN_MSG_OCT1010_STATUS_CORE_RSP Oct1010StatusCoreRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS        CmdExecuteParms;
    tOCT_UINT32                              ulResult;
    tOCT_UINT32                              i;

    /*
     * Prepare command data.
     */
    mOCTVC1_MAIN_MSG_OCT1010_STATUS_CORE_CMD_DEF(&Oct1010StatusCoreCmd);
    mOCTVC1_MAIN_MSG_OCT1010_STATUS_CORE_CMD_SWAP(&Oct1010StatusCoreCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &Oct1010StatusCoreCmd;
    CmdExecuteParms.pRsp           = &Oct1010StatusCoreRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(Oct1010StatusCoreRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_MAIN_MSG_OCT1010_STATUS_CORE_RSP_SWAP(&Oct1010StatusCoreRsp);

    /*
     * Print the information.
     */
    printf("+-- OCT1010 CORE STATUS ------------------------------------------------------\n");
    for (i = 0; i < 15; i++)
    {
        printf("| Core %u\n", i);
        printf("|  CoreStatus             : %u\n", Oct1010StatusCoreRsp.aCoreStatus[i].ulCoreStatus);
        printf("|  ProgramCounter         : 0x%08x\n", Oct1010StatusCoreRsp.aCoreStatus[i].ulProgramCounter);
        printf("|  AccessViolationAddress : 0x%08x\n", Oct1010StatusCoreRsp.aCoreStatus[i].ulAccessViolationAddress);
    }
    printf("\n");

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintDeviceStatusOpusCore

Description:    Prints status of each core in the device.

Note:           See the Main API documentation for the
                cOCTVC1_MAIN_MSG_DEVICE_STATUS_OPUS_CORE_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintDeviceStatusOpusCore(tPOCTVC1_PKT_API_SESS f_pPktApiSess)
{
    tOCTVC1_MAIN_MSG_DEVICE_STATUS_OPUS_CORE_CMD DeviceStatusOpusCoreCmd;
    tOCTVC1_MAIN_MSG_DEVICE_STATUS_OPUS_CORE_RSP DeviceStatusOpusCoreRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS            CmdExecuteParms;
    tOCT_UINT32                                  ulResult;
    tOCT_UINT32                                  i;

    /*
     * Prepare command data.
     */
    mOCTVC1_MAIN_MSG_DEVICE_STATUS_OPUS_CORE_CMD_DEF(&DeviceStatusOpusCoreCmd);
    mOCTVC1_MAIN_MSG_DEVICE_STATUS_OPUS_CORE_CMD_SWAP(&DeviceStatusOpusCoreCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &DeviceStatusOpusCoreCmd;
    CmdExecuteParms.pRsp           = &DeviceStatusOpusCoreRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(DeviceStatusOpusCoreRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_MAIN_MSG_DEVICE_STATUS_OPUS_CORE_RSP_SWAP(&DeviceStatusOpusCoreRsp);

    /*
     * Print the information.
     */
    printf("+-- OPUS CORE STATUS ------------------------------------------------------\n");
    for (i = 0; i < cOCTVC1_MAIN_MAX_CORE_NUMBER; i++)
    {
        printf("| Core %u\n", i);
        printf("|  CoreStatus             : %u\n", DeviceStatusOpusCoreRsp.aCoreStatus[i].ulCoreStatus);
        printf("|  ProgramCounter         : 0x%08x\n", DeviceStatusOpusCoreRsp.aCoreStatus[i].ulProgramCounter);
        printf("|  FailureMask            : 0x%08x\n", DeviceStatusOpusCoreRsp.aCoreStatus[i].ulFailureMask);
        printf("|  AccessViolationAddress : 0x%08x\n", DeviceStatusOpusCoreRsp.aCoreStatus[i].ulAccessViolationAddress);
    }
    printf("\n");

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintProcessCpuUsageInfo

Description:    Prints the current CPU usage of a virtual process or of a
                VSPMGR process and of its associated threads.

Note:           See the Main API documentation for the
                cOCTVC1_MAIN_MSG_PROCESS_INFO_CPU_USAGE_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintProcessCpuUsageInfo(tPOCTVC1_PKT_API_SESS f_pPktApiSess,
                                                  tOCT_UINT32           f_hProcess)
{
    tOCTVC1_MAIN_MSG_PROCESS_INFO_CPU_USAGE_CMD ProcessInfoCpuUsageCmd;
    tOCTVC1_MAIN_MSG_PROCESS_INFO_CPU_USAGE_RSP ProcessInfoCpuUsageRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS           CmdExecuteParms;
    tOCT_UINT32                                 ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_MAIN_MSG_PROCESS_INFO_CPU_USAGE_CMD_DEF(&ProcessInfoCpuUsageCmd);
    ProcessInfoCpuUsageCmd.hProcess = f_hProcess;
    mOCTVC1_MAIN_MSG_PROCESS_INFO_CPU_USAGE_CMD_SWAP(&ProcessInfoCpuUsageCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &ProcessInfoCpuUsageCmd;
    CmdExecuteParms.pRsp           = &ProcessInfoCpuUsageRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(ProcessInfoCpuUsageRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_MAIN_MSG_PROCESS_INFO_CPU_USAGE_RSP_SWAP(&ProcessInfoCpuUsageRsp);

    /*
     * Print the information.
     */
    printf("+-- PROCESS CPU USAGE INFORMATION (%08x) -------------------------------\n",
            ProcessInfoCpuUsageRsp.hProcess);
	printf("| ProcessImageType          : %u\n", ProcessInfoCpuUsageRsp.ulProcessImageType);
    printf("| AlarmThresholdHighPercent : %u\n", ProcessInfoCpuUsageRsp.ulAlarmThresholdHighPercent);
    printf("| AlarmThresholdLowPercent  : %u\n", ProcessInfoCpuUsageRsp.ulAlarmThresholdLowPercent);
    printf("| ProcessCpuUsagePercent    : %u\n", ProcessInfoCpuUsageRsp.ulProcessCpuUsagePercent);
    printf("| ProcessCpuUsageMinPercent : %u\n", ProcessInfoCpuUsageRsp.ulProcessCpuUsageMinPercent);
	printf("| ProcessCpuUsageMaxPercent : %u\n", ProcessInfoCpuUsageRsp.ulProcessCpuUsageMaxPercent);
	printf("| NumThread                 : %u\n", ProcessInfoCpuUsageRsp.ulNumThread);
    
    printf("\n");

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: main_tracing.c

Copyright (c) 2013 Octasic Inc. All rights reserved.

Description:

    This samples demonstrates how to use Vocallo's process info commands.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit OCTVOC-02.00.02-B6-PR (2013/08/14)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#define OCTVC1_OPT_DECLARE_DEFAULTS

/***************************  INCLUDE FILES  *********************************/

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <sys/stat.h>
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
    tOCTVOCSAMPLES_PKT_API_INFO PktApiInfo;         /* Packet API information. */
    tOCTVC1_HANDLE              hForwarder;         /* Forwarder's handle. */
    tOCT_UINT32                 ulForwarderFifoId;  /* Forwarder's FIFO ID. */
    tOCTVC1_MAIN_OPUS_CORE_INFO aCoreInfo[cOCTVC1_MAIN_MAX_CORE_NUMBER]; /* Array of core information. */
    tOCT_UINT8                  szProcessImageName[(cOCTVC1_MAIN_PROCESS_IMAGE_NAME_MAX_LENGTH+1)];
    tOCT_UINT32                 ulNumActiveCores;   /* Number of active cores. */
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

unsigned char byOctMac[2][6] = { 0 };
unsigned char byHostMac[6] = { 0 };
/***************************  FUNCTION PROTOTYPES  ***************************/

static int ExitApplication(void);


/***************************  PRIVATE FUNCTIONS  *****************************/

tOCT_UINT32 GetNumLocalNetworkAdapters(void)
{
	tOCTVC1_PKT_API_SYSTEM_GET_MAC_ADDR_PARMS SystemGetLocalMacAddrParms;

	for (SystemGetLocalMacAddrParms.ulAdaptorIndex = 0; cOCT_TRUE; SystemGetLocalMacAddrParms.ulAdaptorIndex++)
	{
		if (cOCTVC1_RC_OK != OctVc1PktApiGetLocalMacAddr(&SystemGetLocalMacAddrParms))
		{
			break;
		}
	}

	return (SystemGetLocalMacAddrParms.ulAdaptorIndex);
}

tOCT_UINT32 MySelectLocalMacAddr(tOCT_UINT8 f_abyLocalMacAddr[6])
{
	tOCTVC1_PKT_API_SYSTEM_GET_MAC_ADDR_PARMS SystemGetLocalMacAddrParms;
	tOCT_UINT32                               ulSelectedAdapterIndex;
	tOCT_UINT32                               ulNumAdapters;
	tOCT_UINT32                               ulResult;

	/*
	* Get the number of local network adapters present.
	*/
	ulNumAdapters = GetNumLocalNetworkAdapters();
	if (0 == ulNumAdapters)
	{
		printf("No network adapters found\n\n");
		return cOCTVC1_PKT_API_RC_LOCAL_MAC_INDEX_NOT_FOUND;
	}

	if (1 < ulNumAdapters)
	{
		/*
		* List all local network adapters.
		*/
		printf("Local network adapters:\n");
		for (SystemGetLocalMacAddrParms.ulAdaptorIndex = 0; cOCT_TRUE; SystemGetLocalMacAddrParms.ulAdaptorIndex++)
		{
			char szMacAddr[18];

			ulResult = OctVc1PktApiGetLocalMacAddr(&SystemGetLocalMacAddrParms);
			if (cOCTVC1_RC_OK != ulResult)
			{
				break;
			}
		}

		/*
		* Prompt the user to select an adapter.
		*/

		//8309:2 1010:3
#ifndef MARVELL_LINUX
		ulSelectedAdapterIndex = 3 + 2;
#else
#ifdef MARVELL_A9_LINUX
		ulSelectedAdapterIndex = 3;
#else
		ulSelectedAdapterIndex = 2;
#endif
#endif
		//            if (ulSelectedAdapterIndex < SystemGetLocalMacAddrParms.ulAdaptorIndex)
		//            {
		//                printf("SelectLocalMacAddr error at line %d  %d\n",SystemGetLocalMacAddrParms.ulAdaptorIndex);
		//            }
	}
	else
	{
		/*
		* Only one adapter is present.
		*/
		ulSelectedAdapterIndex = 0;
	}

	/*
	* Return the selected network adapter's MAC address.
	*/
	SystemGetLocalMacAddrParms.ulAdaptorIndex = ulSelectedAdapterIndex;
	ulResult = OctVc1PktApiGetLocalMacAddr(&SystemGetLocalMacAddrParms);
	memcpy(f_abyLocalMacAddr, SystemGetLocalMacAddrParms.abyLocalMac, 6);

	return ulResult;
}


tOCT_UINT32 OctVocSelectLocalMacAddr(tOCT_UINT8 f_abyLocalMacAddr[6])
{
	return MySelectLocalMacAddr(f_abyLocalMacAddr);
}

int GetOctNumAndMac()
{
	char cmd[64] = { 0 };
	char mac1[64] = { 0 };
	char mac2[64] = { 0 };
	char temp[64] = { 0 };
	int  tempmac[6] = { 0 };
	int nSize = 0;
	int i = 0, j = 0;
	struct stat buf1, buf2;
	FILE * fp = NULL;

	//删除保存MAC的临时文件
	sprintf(cmd, "rm /tftpboot/tempMac.tmp");
	system(cmd);
	//将Mac地址保存在文件当中
	strcpy(cmd, "ls /tftpboot/boot_status* > /tftpboot/tempMac.tmp");
	system(cmd);

	//删除mac文件
	//strcpy(cmd,"rm boot_status*");
	//system(cmd);

	fp = fopen("/tftpboot/tempMac.tmp", "r");
	if (fp == NULL)
	{
		return 0;
	}
	fseek(fp, 0, SEEK_END);
	nSize = ftell(fp);
	fseek(fp, 0, SEEK_SET);
	if (nSize == 0)
	{
		fclose(fp);
		return 0;
	}
	if (nSize / 34 < 2)
	{
		fgets(temp, 40, fp);
		strncpy(mac1, temp, 34);
		fclose(fp);

		printf(mac1 + 22);
		printf("\n");
		sscanf(mac1 + 22, "%02x%02x%02x%02x%02x%02x", &tempmac[0], &tempmac[1], &tempmac[2], &tempmac[3], &tempmac[4], &tempmac[5]);

		byOctMac[0][0] = tempmac[0];
		byOctMac[0][1] = tempmac[1];
		byOctMac[0][2] = tempmac[2];
		byOctMac[0][3] = tempmac[3];
		byOctMac[0][4] = tempmac[4];
		byOctMac[0][5] = tempmac[5];


		printf("OCT MAC: %02x-%02x-%02x-%02x-%02x-%02x\n", byOctMac[0][0], byOctMac[0][1], byOctMac[0][2], byOctMac[0][3], byOctMac[0][4], byOctMac[0][5]);

		return 1;
	}
	fgets(temp, 40, fp);
	strncpy(mac1, temp, 34);
	fgets(temp, 40, fp);
	strncpy(mac2, temp, 34);
	fclose(fp);
	stat(mac1, &buf1);
	stat(mac2, &buf2);

	if (buf1.st_mtime > buf2.st_mtime)
	{
		printf(mac2 + 22);
		printf("\n");
		printf(mac1 + 22);
		printf("\n");

		sscanf(mac2 + 22, "%02x%02x%02x%02x%02x%02x", &tempmac[0], &tempmac[1], &tempmac[2], &tempmac[3], &tempmac[4], &tempmac[5]);

		byOctMac[0][0] = tempmac[0];
		byOctMac[0][1] = tempmac[1];
		byOctMac[0][2] = tempmac[2];
		byOctMac[0][3] = tempmac[3];
		byOctMac[0][4] = tempmac[4];
		byOctMac[0][5] = tempmac[5];

		printf("OCT0 MAC: %02x-%02x-%02x-%02x-%02x-%02x\n", byOctMac[0][0], byOctMac[0][1], byOctMac[0][2], byOctMac[0][3], byOctMac[0][4], byOctMac[0][5]);


		sscanf(mac1 + 22, "%02x%02x%02x%02x%02x%02x", &tempmac[0], &tempmac[1], &tempmac[2], &tempmac[3], &tempmac[4], &tempmac[5]);

		byOctMac[1][0] = tempmac[0];
		byOctMac[1][1] = tempmac[1];
		byOctMac[1][2] = tempmac[2];
		byOctMac[1][3] = tempmac[3];
		byOctMac[1][4] = tempmac[4];
		byOctMac[1][5] = tempmac[5];

		printf("OCT1 MAC: %02x-%02x-%02x-%02x-%02x-%02x\n", byOctMac[1][0], byOctMac[1][1], byOctMac[1][2], byOctMac[1][3], byOctMac[1][4], byOctMac[1][5]);

	}
	else
	{
		printf(mac1 + 22);
		printf("\n");
		printf(mac2 + 22);
		printf("\n");

		sscanf(mac1 + 22, "%02x%02x%02x%02x%02x%02x", &tempmac[0], &tempmac[1], &tempmac[2], &tempmac[3], &tempmac[4], &tempmac[5]);

		byOctMac[0][0] = tempmac[0];
		byOctMac[0][1] = tempmac[1];
		byOctMac[0][2] = tempmac[2];
		byOctMac[0][3] = tempmac[3];
		byOctMac[0][4] = tempmac[4];
		byOctMac[0][5] = tempmac[5];

		printf("OCT0 MAC: %02x-%02x-%02x-%02x-%02x-%02x\n", byOctMac[0][0], byOctMac[0][1], byOctMac[0][2], byOctMac[0][3], byOctMac[0][4], byOctMac[0][5]);

		sscanf(mac2 + 22, "%02x%02x%02x%02x%02x%02x", &tempmac[0], &tempmac[1], &tempmac[2], &tempmac[3], &tempmac[4], &tempmac[5]);

		byOctMac[1][0] = tempmac[0];
		byOctMac[1][1] = tempmac[1];
		byOctMac[1][2] = tempmac[2];
		byOctMac[1][3] = tempmac[3];
		byOctMac[1][4] = tempmac[4];
		byOctMac[1][5] = tempmac[5];

		printf("OCT1 MAC: %02x-%02x-%02x-%02x-%02x-%02x\n", byOctMac[1][0], byOctMac[1][1], byOctMac[1][2], byOctMac[1][3], byOctMac[1][4], byOctMac[1][5]);

	}
	return nSize / 34;
}





























/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       GetProcInfo

Description:    Retrieve the information for a specific process.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int GetProcInfo(int f_Idx)
{
    tOCTVC1_MAIN_MSG_PROCESS_INFO_CMD MainProcessInfoCmd;
    tOCTVC1_MAIN_MSG_PROCESS_INFO_RSP MainProcessInfoRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;
    tOCT_UINT32                       ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_MAIN_MSG_PROCESS_INFO_CMD_DEF(&MainProcessInfoCmd);
    MainProcessInfoCmd.hProcess = g_AppCtx.aCoreInfo[f_Idx].hProcess;
    mOCTVC1_MAIN_MSG_PROCESS_INFO_CMD_SWAP(&MainProcessInfoCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &MainProcessInfoCmd;
    CmdExecuteParms.pRsp           = &MainProcessInfoRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(MainProcessInfoRsp);
    ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        fprintf(stderr, "Error: cOCTVC1_MAIN_MSG_PROCESS_INFO_CID failed, rc = 0x%08x\n", ulResult);
        fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
        goto ErrorHandling;
    }

    mOCTVC1_MAIN_MSG_PROCESS_INFO_RSP_SWAP(&MainProcessInfoRsp);

    /*
     * Store the process' name for printout.
     */
    memcpy(g_AppCtx.szProcessImageName, MainProcessInfoRsp.szProcessImageName, sizeof(MainProcessInfoRsp.szProcessImageName));

    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       GetInfoOpusCore

Description:    Retrieve Opus core information from device.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int GetInfoOpusCore(void)
{
    tOCTVC1_MAIN_MSG_DEVICE_INFO_OPUS_CORE_CMD MainInfoOpusCoreCmd;
    tOCTVC1_MAIN_MSG_DEVICE_INFO_OPUS_CORE_RSP MainInfoOpusCoreRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS          CmdExecuteParms;
    tOCT_UINT32                                ulResult;
    tOCT_UINT32                                i;

    /*
     * Prepare command data.
     */
    mOCTVC1_MAIN_MSG_DEVICE_INFO_OPUS_CORE_CMD_DEF(&MainInfoOpusCoreCmd);
    mOCTVC1_MAIN_MSG_DEVICE_INFO_OPUS_CORE_CMD_SWAP(&MainInfoOpusCoreCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &MainInfoOpusCoreCmd;
    CmdExecuteParms.pRsp           = &MainInfoOpusCoreRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(MainInfoOpusCoreRsp);
    ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        fprintf(stderr, "Error: cOCTVC1_MAIN_MSG_DEVICE_INFO_OPUS_CORE_CID failed, rc = 0x%08x\n", ulResult);
        fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_MAIN_MSG_DEVICE_INFO_OPUS_CORE_RSP_SWAP(&MainInfoOpusCoreRsp);

    /*
     * Save the returned Opus core information.
     */
    memcpy (g_AppCtx.aCoreInfo, MainInfoOpusCoreRsp.aCoreInfo, sizeof(MainInfoOpusCoreRsp.aCoreInfo) );
    
    /*
     * Retrieve process information for all cores.
     */
    for (i = 0; i < cOCTVC1_MAIN_MAX_CORE_NUMBER; i++)
    {
        if (cOCTVC1_HANDLE_INVALID == g_AppCtx.aCoreInfo[i].hProcess)
        {
            g_AppCtx.ulNumActiveCores = i;
            break;
        }

        ulResult = GetProcInfo(i);
        if (cOCTVC1_RC_OK != ulResult)
        {
            goto ErrorHandling;
        }

        printf("Core #%02u is running process \"%s\"\n", g_AppCtx.aCoreInfo[i].ulPhysicalCoreId, g_AppCtx.szProcessImageName);
    }

    if (!g_AppCtx.ulNumActiveCores)
        g_AppCtx.ulNumActiveCores = i;

    printf("\n%u cores are active on the device.\n\n",  g_AppCtx.ulNumActiveCores);

    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       GetCpuUsage

Description:    Retrieve CPU usage for a specific process.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int GetCpuUsage(void)
{
    tOCTVC1_MAIN_MSG_PROCESS_INFO_CPU_USAGE_CMD MainProcInfCpuUsgCmd;
    tOCTVC1_MAIN_MSG_PROCESS_INFO_CPU_USAGE_RSP MainProcInfCpuUsgRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS           CmdExecuteParms;
    tOCT_UINT32                                 ulResult;
    tOCT_UINT32                                 i;
    tOCT_UINT32                                 ulPrintVSPFlag = 0;

    for (i = 0; i < g_AppCtx.ulNumActiveCores; i++)
    {
        if ( (cOCTVC1_MAIN_PROCESS_TYPE_ENUM_INVALID == g_AppCtx.aCoreInfo[i].ulProcessImageType) ||
             (cOCTVC1_MAIN_PROCESS_TYPE_ENUM_CONTROL == g_AppCtx.aCoreInfo[i].ulProcessImageType) ||
             (cOCTVC1_MAIN_PROCESS_TYPE_ENUM_AF_SRV == g_AppCtx.aCoreInfo[i].ulProcessImageType) ||
             (cOCTVC1_MAIN_PROCESS_TYPE_ENUM_VSPMGR == g_AppCtx.aCoreInfo[i].ulProcessImageType) )
        {
            if ( (cOCTVC1_MAIN_PROCESS_TYPE_ENUM_VSPMGR == g_AppCtx.aCoreInfo[i].ulProcessImageType) && !ulPrintVSPFlag )
            {
                /*
                 * Only print once the usage for VSPMGR.
                 */
                ulPrintVSPFlag = 1;
            }
            else
                continue;
        }
       
        /*
         * Prepare command data.
         */
        mOCTVC1_MAIN_MSG_PROCESS_INFO_CPU_USAGE_CMD_DEF(&MainProcInfCpuUsgCmd);
        MainProcInfCpuUsgCmd.hProcess = g_AppCtx.aCoreInfo[i].hProcess;
        mOCTVC1_MAIN_MSG_PROCESS_INFO_CPU_USAGE_CMD_SWAP(&MainProcInfCpuUsgCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &MainProcInfCpuUsgCmd;
        CmdExecuteParms.pRsp           = &MainProcInfCpuUsgRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(MainProcInfCpuUsgRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            fprintf(stderr, "Error: cOCTVC1_MAIN_MSG_PROCESS_INFO_CPU_USAGE_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_MAIN_MSG_PROCESS_INFO_CPU_USAGE_RSP_SWAP(&MainProcInfCpuUsgRsp);

        ulResult = GetProcInfo(i);
        if (cOCTVC1_RC_OK != ulResult)
        {
            goto ErrorHandling;
        }

        printf("CPU usage is %u%% for process %s\n", MainProcInfCpuUsgRsp.ulProcessCpuUsagePercent, g_AppCtx.szProcessImageName);
    }    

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
	tOCT_UINT32 ulResult;
	int oct_num = 0;
    /*
     * Display application version information.
     */
    mOCT_PRINT_APP_VERSION_INFO("main_process_info",
                                ((cOCTVC1_MAIN_VERSION_ID >> 25 ) & 0x7F),
                                ((cOCTVC1_MAIN_VERSION_ID >> 18)  & 0x7F),
                                ((cOCTVC1_MAIN_VERSION_ID >> 11)  & 0x7F));
    


	ulResult = OctVocSelectLocalMacAddr(byHostMac);	//获取主机MAC地址
	if (ulResult != cOCTVC1_RC_OK)
	{
		printf("In OCT: OCTInitApplication faile at lone %d \n", __LINE__);
		return 1;
	}

	oct_num=GetOctNumAndMac();

	printf("oct num = %d\n", oct_num);

	if (oct_num == 0)
	{
		printf("not found any oct mac addr!\n");
		return 1;
	}

	//根据传递的参数，来看哪个oct的信息。

	if (argc < 2)
	{
		printf("app need input param 0 or 1!\n");
		return 1;
	}

	if (argv[1][0] == '0')	//first oct
	{
		memcpy(g_AppCfg.abyProcessorCtrlMacAddr, byHostMac,6);
		memcpy(g_AppCfg.abyVocalloCtrlMacAddr, byOctMac[0],6);
	}
	else if (argv[1][0] == '1')
	{
		if (oct_num < 2)
		{
			printf("no oct dev id 1!\n");
			return 1;
		}
		memcpy(g_AppCfg.abyProcessorCtrlMacAddr, byHostMac, 6);
		memcpy(g_AppCfg.abyVocalloCtrlMacAddr, byOctMac[1], 6);
	}
	else
	{
		printf("param must be 0 or 1 not %s!\n", argv[1]);
		return 1;
	}



    /*
     * Perform initialization tasks required by the application.
     */
    if (0 != InitApplication())
    {
        return 1;
    }

    /*
     * Retrieve and display information about processes running on Opus cores.
     */
    g_AppCtx.ulNumActiveCores = 0;
    printf("\n\nRetrieving Opus core information:\n\n");
    if (0 != GetInfoOpusCore())
    {
        goto ErrorHandling;
    }

#if 0
    /*
     * Prompt user to select which process to inspect.
     */
    while (cOCT_TRUE)
    {
        char szChoice[80];
        char chKey;

        printf("\nPress [Enter] key to get CPU usage, 'Q' to quit.");
        fgets(szChoice, 80, stdin);
        chKey = toupper(*szChoice);

        if ('Q' == chKey)
        {
            break;
        }

        if (0 != GetCpuUsage())
        {
            goto ErrorHandling;
        }
    }
#endif

	if (0 != GetCpuUsage())
	{
		goto ErrorHandling;
	}

	ulResult = OctVocSamplesPrintDeviceStatusOpusCore(g_AppCtx.PktApiInfo.pPktApiSess);
	if (cOCTVC1_RC_OK != ulResult)
	{
		printf("get opus core info fail result=0x%x\n", ulResult);
		goto ErrorHandling;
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


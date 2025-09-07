/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: cpp_passthrough.c

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

    This samples demonstrates how to open a unidirectional pass-through path 
    using the CPP API.

              +------------------+  +---------+           
    HOST<->|  | RX UDP PORT      |  |  TX UDP |  |<->HOST 
     A     |  |                  |  |  CNCT   |  |    B   
           |  |  +---------------+  |         |  |        
           |  |  | RX UDP CNCT   |  |         |  |        
           |->|  |               |->|         |->|        
              +------------------+  +---------+           
                                                          
    |---------- SIDE A -----------||------ SIDE B -------|

    Note that Ethernet Link and Local Host are used to be able to answer 
    ARP requests.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 37305 $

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

/* Octasic applications' common header files */
#include "oct_common_macro.h"

/* Vocallo samples' common header files */
#include "octvocsamples_pkt_api_session.h"
#include "octvocsamples_main_api_stats.h"

/* Verbose OCTVC1 return code */
#define OCTVC1_RC2STRING_DECLARE
#include "vocallo/octvc1_rc2string.h"

/***************************  DEFINES  ***************************************/

/***************************  TYPE DEFINITIONS  ******************************/

/*
 * This structure contains application configuration data.
 */
typedef struct tOCTVOCSAMPLES_APP_CFG_TAG
{
    /* Packet API's physical network interfaces for commands and responses. */
    tOCT_UINT8          abyProcessorCtrlMacAddr[6];                              /* Processor control port's MAC address. */
    tOCT_UINT8          abyVocalloCtrlMacAddr[6];                                /* Vocallo control port's MAC address (port 0 or 1). */
    /* Side A's settings. */
    tOCTVC1_UDP_ADDRESS HostRtpUdpAddressA;                                      /* Host A's RTP UDP address. */
    tOCT_UINT32         ulVocalloHostEthPortA;                                   /* Vocallo host A's Ethernet port (port 0 or 1). */
    tOCTVC1_IP_ADDRESS  VocalloHostIpAddrA;                                      /* Vocallo host A's IP address. */
    tOCTVC1_IP_ADDRESS  VocalloHostNetworkMaskA;                                 /* Vocallo host A's network mask. */
    tOCT_UINT32         ulRtpMemberRtpUdpPortA;                                  /* RTP member A's RTP UDP port. */
    /* Side B's settings. */
    tOCTVC1_UDP_ADDRESS HostRtpUdpAddressB;                                      /* Host B's RTP UDP address. */
    tOCT_UINT32         ulVocalloHostEthPortB;                                   /* Vocallo host B's Ethernet port (port 0 or 1). */
    tOCTVC1_IP_ADDRESS  VocalloHostIpAddrB;                                      /* Vocallo host B's IP address. */
    tOCTVC1_IP_ADDRESS  VocalloHostNetworkMaskB;                                 /* Vocallo host B's network mask. */
    tOCT_UINT32         ulRtpMemberRtpUdpPortB;                                  /* RTP member B's RTP UDP port. */
} tOCTVOCSAMPLES_APP_CFG, *tPOCTVOCSAMPLES_APP_CFG, **tPPOCTVOCSAMPLES_APP_CFG;

/*
 * This structure contains application context data.
 */
typedef struct tOCTVOCSAMPLES_APP_CTX_TAG
{
    tOCTVOCSAMPLES_PKT_API_INFO PktApiInfo;     /* Packet API information. */
    tOCTVC1_HANDLE              ahEthLinks[2];  /* Ethernet link handles. */
    tOCTVC1_HANDLE              hVocalloHost;   /* Vocallo host's handle. */
    tOCTVC1_HANDLE              hRxUdpPort;     /* Rx UDP port's handle */
    tOCT_UINT32                 ulRxUdpCnctId;  /* Rx UDP cnct ID */
    tOCTVC1_HANDLE              hTxUdpCnct;     /* Tx UDP cnct's handle */
    tOCT_UINT32                 ulTxUdpFifoId;  /* Tx UDP Fifo ID */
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
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },                            /* Processor control port's MAC address. */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },                            /* Vocallo control port's MAC address (port 0 or 1). */
    /* Side A's settings. */
    { { cOCTVC1_IP_VERSION_ENUM_4, { 0xC0A80064, 0, 0, 0 } }, 49152 }, /* Host A's RTP UDP address [192.168.0.100:49152]. */
    0,                                                                 /* Vocallo host A's Ethernet port (port 0 or 1). */
    { cOCTVC1_IP_VERSION_ENUM_4, { 0xC0A80040, 0, 0, 0 } },            /* Vocallo host A's IP address [192.168.0.64]. */
    { cOCTVC1_IP_VERSION_ENUM_4, { 0xFFFFFF00, 0, 0, 0 } },            /* Vocallo host A's network mask [255.255.255.0]. */
    49152,                                                             /* RTP member A's RTP UDP port. */
    /* Side B's settings. */
    { { cOCTVC1_IP_VERSION_ENUM_4, { 0xC0A80064, 0, 0, 0 } }, 49152 }, /* Host B's RTP UDP address [192.168.0.100:49152]. */
    0,                                                                 /* Vocallo host B's Ethernet port (port 0 or 1). */
    { cOCTVC1_IP_VERSION_ENUM_4, { 0xC0A80041, 0, 0, 0 } },            /* Vocallo host B's IP address [192.168.0.65]. */
    { cOCTVC1_IP_VERSION_ENUM_4, { 0xFFFFFF00, 0, 0, 0 } },            /* Vocallo host B's network mask [255.255.255.0]. */
    49152,                                                             /* RTP member B's RTP UDP port. */
};

/*
 * Application context data.
 */
tOCTVOCSAMPLES_APP_CTX g_AppCtx;

/***************************  FUNCTION PROTOTYPES  ***************************/

static int CloseNetworkResources(void);
static int ClosePassthrough(void);

/***************************  PRIVATE FUNCTIONS  *****************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OpenNetworkResources

Description:    Opens all Ethernet links (0 and 1) and Vocallo host.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OpenNetworkResources(void)
{
    tOCT_UINT32 i;

    /*************************************************************************\
     * Open Ethernet links.
    \*************************************************************************/

    for (i = 0; i < 2; i++)
    {
        tOCTVC1_NET_MSG_ETH_LINK_OPEN_CMD EthLinkOpenCmd;
        tOCTVC1_NET_MSG_ETH_LINK_OPEN_RSP EthLinkOpenRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;
        tOCT_UINT32                       ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_NET_MSG_ETH_LINK_OPEN_CMD_DEF(&EthLinkOpenCmd);
        EthLinkOpenCmd.ulEthPort         = i;
        EthLinkOpenCmd.IPv4.ulEnableFlag = cOCT_TRUE;
        EthLinkOpenCmd.IPv6.ulEnableFlag = cOCT_TRUE;
        mOCTVC1_NET_MSG_ETH_LINK_OPEN_CMD_SWAP(&EthLinkOpenCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &EthLinkOpenCmd;
        CmdExecuteParms.pRsp           = &EthLinkOpenRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(EthLinkOpenRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            fprintf(stderr, "Error: cOCTVC1_NET_MSG_ETH_LINK_OPEN_CID failed (Ethernet %u), rc = 0x%08x\n", i, ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_NET_MSG_ETH_LINK_OPEN_RSP_SWAP(&EthLinkOpenRsp);

        /*
         * Save the handle of the opened Ethernet link.
         */
        g_AppCtx.ahEthLinks[i] = EthLinkOpenRsp.hEthLink;
    }

    /*************************************************************************\
     * Open a Vocallo host to be able to answer ARP requests.
    \*************************************************************************/
    {
        tOCTVC1_NET_MSG_LOCAL_HOST_OPEN_CMD LocalHostOpenCmd;
        tOCTVC1_NET_MSG_LOCAL_HOST_OPEN_RSP LocalHostOpenRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS   CmdExecuteParms;
        tOCT_UINT32                         ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_NET_MSG_LOCAL_HOST_OPEN_CMD_DEF(&LocalHostOpenCmd);
        LocalHostOpenCmd.IpAddress   = g_AppCfg.VocalloHostIpAddrA;
        LocalHostOpenCmd.NetworkMask = g_AppCfg.VocalloHostNetworkMaskA;
        LocalHostOpenCmd.hLink       = g_AppCtx.ahEthLinks[g_AppCfg.ulVocalloHostEthPortA];
        mOCTVC1_NET_MSG_LOCAL_HOST_OPEN_CMD_SWAP(&LocalHostOpenCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &LocalHostOpenCmd;
        CmdExecuteParms.pRsp           = &LocalHostOpenRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(LocalHostOpenRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            fprintf(stderr, "Error: cOCTVC1_NET_MSG_LOCAL_HOST_OPEN_CID failed (Side A), rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_NET_MSG_LOCAL_HOST_OPEN_RSP_SWAP(&LocalHostOpenRsp);

        /*
         * Save the handle of the opened local host.
         */
        g_AppCtx.hVocalloHost = LocalHostOpenRsp.hLocalHost;
    }

    return 0;

ErrorHandling:
    CloseNetworkResources();
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       CloseNetworkResources

Description:    Closes all Ethernet links (0 and 1) and Vocallo host.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int CloseNetworkResources(void)
{
    tOCT_UINT32 i;

    /*************************************************************************\
     * Close local host
    \*************************************************************************/

    if ( cOCTVC1_HANDLE_INVALID != g_AppCtx.hVocalloHost.aulHandle[0] )
    {
        tOCTVC1_NET_MSG_LOCAL_HOST_CLOSE_CMD LocalHostCloseCmd;
        tOCTVC1_NET_MSG_LOCAL_HOST_CLOSE_RSP LocalHostCloseRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS   CmdExecuteParms;
        tOCT_UINT32                         ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_NET_MSG_LOCAL_HOST_CLOSE_CMD_DEF(&LocalHostCloseCmd);
        LocalHostCloseCmd.hLocalHost = g_AppCtx.hVocalloHost;
        mOCTVC1_NET_MSG_LOCAL_HOST_CLOSE_CMD_SWAP(&LocalHostCloseCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &LocalHostCloseCmd;
        CmdExecuteParms.pRsp           = &LocalHostCloseRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(LocalHostCloseRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            fprintf(stderr, "Error: cOCTVC1_NET_MSG_LOCAL_HOST_CLOSE_CID failed (Side A), rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_NET_MSG_LOCAL_HOST_CLOSE_RSP_SWAP(&LocalHostCloseRsp);

        /*
         * Save the handle of the opened local host.
         */
        g_AppCtx.hVocalloHost.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
    }

    /*************************************************************************\
     * Close Ethernet links.
    \*************************************************************************/

    for (i = 0; i < 2; i++)
    {
        if (cOCTVC1_HANDLE_INVALID != g_AppCtx.ahEthLinks[i].aulHandle[0])
        {
            tOCTVC1_NET_MSG_ETH_LINK_CLOSE_CMD EthLinkCloseCmd;
            tOCTVC1_NET_MSG_ETH_LINK_CLOSE_RSP EthLinkCloseRsp;
            tOCTVC1_PKT_API_CMD_EXECUTE_PARMS  CmdExecuteParms;
            tOCT_UINT32                        ulResult;

            /*
             * Prepare command data.
             */
            mOCTVC1_NET_MSG_ETH_LINK_CLOSE_CMD_DEF(&EthLinkCloseCmd);
            EthLinkCloseCmd.hEthLink = g_AppCtx.ahEthLinks[i];
            mOCTVC1_NET_MSG_ETH_LINK_CLOSE_CMD_SWAP(&EthLinkCloseCmd);

            /*
             * Execute the command.
             */
            mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
            CmdExecuteParms.pCmd           = &EthLinkCloseCmd;
            CmdExecuteParms.pRsp           = &EthLinkCloseRsp;
            CmdExecuteParms.ulMaxRspLength = sizeof(EthLinkCloseRsp);
            ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
            if (cOCTVC1_RC_OK != ulResult)
            {
                fprintf(stderr, "Error: cOCTVC1_NET_MSG_ETH_LINK_CLOSE_CID failed (Ethernet %u), rc = 0x%08x\n", i, ulResult);
                fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
                goto ErrorHandling;
            }
            g_AppCtx.ahEthLinks[i].aulHandle[0] = cOCTVC1_HANDLE_INVALID;
        }
    }

    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OpenPassthrough

Description:    Open CPP resources for a uni-directionnal passthrough

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OpenPassthrough(void)
{

    /*************************************************************************\
     * Open Rx UDP port.
    \*************************************************************************/
    {
        tOCTVC1_CPP_MSG_RX_UDP_PORT_OPEN_CMD CppRxUdpPortOpenCmd;
        tOCTVC1_CPP_MSG_RX_UDP_PORT_OPEN_RSP CppRxUdpPortOpenRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
        tOCT_UINT32                          ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_CPP_MSG_RX_UDP_PORT_OPEN_CMD_DEF(&CppRxUdpPortOpenCmd);
        CppRxUdpPortOpenCmd.LocalIpAddr       = g_AppCfg.VocalloHostIpAddrA;
        CppRxUdpPortOpenCmd.ulLocalUdpPort    = g_AppCfg.ulRtpMemberRtpUdpPortA;
        CppRxUdpPortOpenCmd.ulCnctRoutingType = cOCTVC1_CPP_UDP_SEARCH_TYPE_ENUM_NONE;
        
        /* Ingress filtering won't be done on the received RTP header content 
         * The RTP header is considered as payload and will be forwarded as-is
         */
        CppRxUdpPortOpenCmd.ulRtpPresentFlag    = cOCT_FALSE;
        CppRxUdpPortOpenCmd.ulT38AutoDetectFlag = cOCT_FALSE;
        CppRxUdpPortOpenCmd.ulEnableStatsFlag   = cOCT_TRUE;
        mOCTVC1_CPP_MSG_RX_UDP_PORT_OPEN_CMD_SWAP(&CppRxUdpPortOpenCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &CppRxUdpPortOpenCmd;
        CmdExecuteParms.pRsp           = &CppRxUdpPortOpenRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(CppRxUdpPortOpenRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_CPP_MSG_RX_UDP_PORT_OPEN_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_CPP_MSG_RX_UDP_PORT_OPEN_RSP_SWAP(&CppRxUdpPortOpenRsp);

        /*
         * Save the handle of the opened RTP session.
         */
        g_AppCtx.hRxUdpPort = CppRxUdpPortOpenRsp.hRxUdpPort;
    }

    /*************************************************************************\
     * Activate Rx cnct.
    \*************************************************************************/
    {
        tOCTVC1_CPP_MSG_RX_UDP_PORT_ACTIVATE_CNCT_CMD CppRxUdpPortActivateCnctCmd;
        tOCTVC1_CPP_MSG_RX_UDP_PORT_ACTIVATE_CNCT_RSP CppRxUdpPortActivateCnctRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
        tOCT_UINT32                          ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_CPP_MSG_RX_UDP_PORT_ACTIVATE_CNCT_CMD_DEF(&CppRxUdpPortActivateCnctCmd);
        CppRxUdpPortActivateCnctCmd.hRxUdpPort        = g_AppCtx.hRxUdpPort;
        CppRxUdpPortActivateCnctCmd.RemoteIpAddr      = g_AppCfg.HostRtpUdpAddressA.IpAddress;
        CppRxUdpPortActivateCnctCmd.ulRemoteUdpPort   = g_AppCfg.HostRtpUdpAddressA.ulUdpPort;
        /* No RTP profile is defined since we will forward the existing RTP */
        CppRxUdpPortActivateCnctCmd.ulNumProfileEntry = 0;
        CppRxUdpPortActivateCnctCmd.ulEnableStatsFlag = cOCT_TRUE;
        mOCTVC1_CPP_MSG_RX_UDP_PORT_ACTIVATE_CNCT_CMD_SWAP(&CppRxUdpPortActivateCnctCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &CppRxUdpPortActivateCnctCmd;
        CmdExecuteParms.pRsp           = &CppRxUdpPortActivateCnctRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(CppRxUdpPortActivateCnctRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_CPP_MSG_RX_UDP_PORT_ACTIVATE_CNCT_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_CPP_MSG_RX_UDP_PORT_ACTIVATE_CNCT_RSP_SWAP(&CppRxUdpPortActivateCnctRsp);

        /*
         * Save the handle of the opened RTP session.
         */
        g_AppCtx.ulRxUdpCnctId = CppRxUdpPortActivateCnctRsp.ulRxUdpCnctId;
    }

    /*************************************************************************\
     * Activate Tx cnct.
    \*************************************************************************/
    {
        tOCTVC1_CPP_MSG_TX_UDP_CNCT_OPEN_CMD * pCppTxUdpCnctOpenCmd;
        tOCTVC1_CPP_MSG_TX_UDP_CNCT_OPEN_RSP CppTxUdpCnctOpenRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
        tOCT_UINT32                          ulResult;

        unsigned char    abyCmdBuffer[  sizeof(tOCTVC1_CPP_MSG_TX_UDP_CNCT_OPEN_CMD) + 
                                        sizeof(tOCTVC1_CPP_TX_HDR_ETHERNET) + 
                                        sizeof(tOCTVC1_CPP_TX_HDR_IPV4) + 
                                        sizeof(tOCTVC1_CPP_TX_HDR_UDP)];

        tOCTVC1_CPP_TX_HDR_ETHERNET        * pEthHdr;
        tOCTVC1_CPP_TX_HDR_IPV4            * pIpHdr;
        tOCTVC1_CPP_TX_HDR_UDP             * pUdpHdr;

        pCppTxUdpCnctOpenCmd = (tOCTVC1_CPP_MSG_TX_UDP_CNCT_OPEN_CMD*)abyCmdBuffer;

        /*
         * Prepare command data.
         */
        mOCTVC1_CPP_MSG_TX_UDP_CNCT_OPEN_CMD_DEF(pCppTxUdpCnctOpenCmd);

        pCppTxUdpCnctOpenCmd->Header.ulLength = sizeof(abyCmdBuffer) - sizeof(pCppTxUdpCnctOpenCmd->aulTxHeaders);

        /* Create the Ethernet Header.
         */
        pEthHdr = (tOCTVC1_CPP_TX_HDR_ETHERNET *)&pCppTxUdpCnctOpenCmd->aulTxHeaders;
        pEthHdr->CommonHeader.ulHeaderType = cOCTVC1_CPP_TX_HDR_TYPE_ENUM_ETHERNET;
        pEthHdr->CommonHeader.ulHeaderLength = sizeof(tOCTVC1_CPP_TX_HDR_ETHERNET);

        pEthHdr->ulEthertype = 0x800;
        pEthHdr->ulEthertypeEncoding = cOCTVC1_CPP_ETHERTYPE_ENUM_ETH_II;
        
        memcpy( pEthHdr->DestinationMacAddr.abyMacAddress, g_AppCfg.abyProcessorCtrlMacAddr, 6 );
        memcpy( pEthHdr->SourceMacAddr.abyMacAddress, g_AppCfg.abyVocalloCtrlMacAddr, 6 );

        mOCTVC1_CPP_TX_HDR_ETHERNET_SWAP(pEthHdr);

        /* Create the IP Header.
         */
        pIpHdr = (tOCTVC1_CPP_TX_HDR_IPV4 *)(pEthHdr + 1);
        pIpHdr->CommonHeader.ulHeaderType   = cOCTVC1_CPP_TX_HDR_TYPE_ENUM_IPV4;
        pIpHdr->CommonHeader.ulHeaderLength = sizeof(tOCTVC1_CPP_TX_HDR_IPV4);

        pIpHdr->ulDestinationAddr = g_AppCfg.HostRtpUdpAddressB.IpAddress.aulIpAddress[0];
        pIpHdr->ulSourceAddr  = g_AppCfg.VocalloHostIpAddrB.aulIpAddress[0];

        pIpHdr->ulFlags = 0;
        pIpHdr->ulOptionsLength = 0;
        pIpHdr->ulProtocol = 0x11; /* UDP */
        pIpHdr->ulTimeToLive = 64;
        pIpHdr->ulTypeOfService = 0;
        pIpHdr->ulUdpChecksumAddr = g_AppCfg.HostRtpUdpAddressB.IpAddress.aulIpAddress[0];

        mOCTVC1_CPP_TX_HDR_IPV4_SWAP(pIpHdr);

        /* Create the UDP Header.
         */
        pUdpHdr = (tOCTVC1_CPP_TX_HDR_UDP *)(pIpHdr + 1);
        pUdpHdr->CommonHeader.ulHeaderType   = cOCTVC1_CPP_TX_HDR_TYPE_ENUM_UDP;
        pUdpHdr->CommonHeader.ulHeaderLength = sizeof(tOCTVC1_CPP_TX_HDR_UDP);

        pUdpHdr->ulDestinationPort = g_AppCfg.HostRtpUdpAddressB.ulUdpPort;
        pUdpHdr->ulSourcePort = g_AppCfg.ulRtpMemberRtpUdpPortB;

        mOCTVC1_CPP_TX_HDR_UDP_SWAP(pUdpHdr);

        pCppTxUdpCnctOpenCmd->ulTxHeaderByteSize = sizeof(tOCTVC1_CPP_TX_HDR_ETHERNET) +
                                                   sizeof(tOCTVC1_CPP_TX_HDR_IPV4) +
                                                   sizeof(tOCTVC1_CPP_TX_HDR_UDP);
        pCppTxUdpCnctOpenCmd->ulEnableStatsFlag  = cOCT_TRUE;

        mOCTVC1_CPP_MSG_TX_UDP_CNCT_OPEN_CMD_SWAP(pCppTxUdpCnctOpenCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = pCppTxUdpCnctOpenCmd;
        CmdExecuteParms.pRsp           = &CppTxUdpCnctOpenRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(CppTxUdpCnctOpenRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_CPP_MSG_TX_UDP_CNCT_OPEN_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_CPP_MSG_TX_UDP_CNCT_OPEN_RSP_SWAP(&CppTxUdpCnctOpenRsp);

        /*
         * Save Tx UDP info.
         */
        g_AppCtx.hTxUdpCnct    = CppTxUdpCnctOpenRsp.hTxUdpCnct;
        g_AppCtx.ulTxUdpFifoId = CppTxUdpCnctOpenRsp.ulFifoId;
    }

    /*************************************************************************\
     * Connect Rx UDP port to Tx Cnct
    \*************************************************************************/
    {
        tOCTVC1_CPP_MSG_MODULE_ADD_DEST_CMD CppAddDestCmd;
        tOCTVC1_CPP_MSG_MODULE_ADD_DEST_RSP CppAddDestRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS   CmdExecuteParms;
        tOCT_UINT32                         ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_CPP_MSG_MODULE_ADD_DEST_CMD_DEF(&CppAddDestCmd);
        CppAddDestCmd.ulCppObjPort    = 0x1000 + g_AppCtx.ulRxUdpCnctId;
        CppAddDestCmd.ulDestObjPort   = 0;
        CppAddDestCmd.hCppObj         = g_AppCtx.hRxUdpPort;
        CppAddDestCmd.hDestObj        = g_AppCtx.hTxUdpCnct;
        CppAddDestCmd.ulDestObjFifoId = g_AppCtx.ulTxUdpFifoId;
        mOCTVC1_CPP_MSG_MODULE_ADD_DEST_CMD_SWAP(&CppAddDestCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &CppAddDestCmd;
        CmdExecuteParms.pRsp           = &CppAddDestRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(CppAddDestRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_CPP_MSG_MODULE_ADD_DEST_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_CPP_MSG_MODULE_ADD_DEST_RSP_SWAP(&CppAddDestRsp);
    }

    return 0;

ErrorHandling:
    ClosePassthrough();
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       ClosePassthrough

Description:    Close CPP resources.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int ClosePassthrough(void)
{

    /*************************************************************************\
     * Disconnect Rx Cnct from Tx Cnct
    \*************************************************************************/
    if (( cOCTVC1_HANDLE_INVALID != g_AppCtx.hTxUdpCnct.aulHandle[0] ) &&
        ( cOCTVC1_HANDLE_INVALID != g_AppCtx.hRxUdpPort.aulHandle[0] ))
    {
        tOCTVC1_CPP_MSG_MODULE_REMOVE_DEST_CMD  CppRemoveDestCmd;
        tOCTVC1_CPP_MSG_MODULE_REMOVE_DEST_RSP  CppRemoveDestRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS       CmdExecuteParms;
        tOCT_UINT32                             ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_CPP_MSG_MODULE_REMOVE_DEST_CMD_DEF(&CppRemoveDestCmd);
        CppRemoveDestCmd.ulRemoveMode    = cOCTVC1_CPP_DEST_REMOVE_MODE_ENUM_ALL;
        CppRemoveDestCmd.ulDestObjPort   = 0;
        CppRemoveDestCmd.hCppObj         = g_AppCtx.hRxUdpPort;
        CppRemoveDestCmd.hDestObj        = g_AppCtx.hTxUdpCnct;
        CppRemoveDestCmd.ulDestObjFifoId = g_AppCtx.ulTxUdpFifoId;
        mOCTVC1_CPP_MSG_MODULE_REMOVE_DEST_CMD_SWAP(&CppRemoveDestCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &CppRemoveDestCmd;
        CmdExecuteParms.pRsp           = &CppRemoveDestRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(CppRemoveDestRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_CPP_MSG_MODULE_REMOVE_DEST_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_CPP_MSG_MODULE_REMOVE_DEST_RSP_SWAP(&CppRemoveDestRsp);

    }

    /*************************************************************************\
     * Close Tx cnct.
    \*************************************************************************/
    if ( cOCTVC1_HANDLE_INVALID != g_AppCtx.hTxUdpCnct.aulHandle[0] )
    {
        tOCTVC1_CPP_MSG_TX_UDP_CNCT_CLOSE_CMD CppTxUdpCnctCloseCmd;
        tOCTVC1_CPP_MSG_TX_UDP_CNCT_CLOSE_RSP CppTxUdpCnctCloseRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS     CmdExecuteParms;
        tOCT_UINT32                           ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_CPP_MSG_TX_UDP_CNCT_CLOSE_CMD_DEF(&CppTxUdpCnctCloseCmd);
        CppTxUdpCnctCloseCmd.hTxUdpCnct = g_AppCtx.hTxUdpCnct;
        mOCTVC1_CPP_MSG_TX_UDP_CNCT_CLOSE_CMD_SWAP(&CppTxUdpCnctCloseCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &CppTxUdpCnctCloseCmd;
        CmdExecuteParms.pRsp           = &CppTxUdpCnctCloseRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(CppTxUdpCnctCloseRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_CPP_MSG_TX_UDP_CNCT_CLOSE_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_CPP_MSG_TX_UDP_CNCT_CLOSE_RSP_SWAP(&CppTxUdpCnctCloseRsp);

        g_AppCtx.hTxUdpCnct.aulHandle[0] = cOCTVC1_HANDLE_INVALID;

    }

    /*************************************************************************\
     * Deactivate Rx cnct.
    \*************************************************************************/
    {
        tOCTVC1_CPP_MSG_RX_UDP_PORT_DEACTIVATE_CNCT_CMD CppRxUdpPortDeactivateCnctCmd;
        tOCTVC1_CPP_MSG_RX_UDP_PORT_DEACTIVATE_CNCT_RSP CppRxUdpPortdeactivateCnctRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS               CmdExecuteParms;
        tOCT_UINT32                                     ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_CPP_MSG_RX_UDP_PORT_DEACTIVATE_CNCT_CMD_DEF(&CppRxUdpPortDeactivateCnctCmd);
        CppRxUdpPortDeactivateCnctCmd.hRxUdpPort    = g_AppCtx.hRxUdpPort;
        CppRxUdpPortDeactivateCnctCmd.ulRxUdpCnctId = g_AppCtx.ulRxUdpCnctId;
        mOCTVC1_CPP_MSG_RX_UDP_PORT_DEACTIVATE_CNCT_CMD_SWAP(&CppRxUdpPortDeactivateCnctCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &CppRxUdpPortDeactivateCnctCmd;
        CmdExecuteParms.pRsp           = &CppRxUdpPortdeactivateCnctRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(CppRxUdpPortdeactivateCnctRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_CPP_MSG_RX_UDP_PORT_DEACTIVATE_CNCT_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_CPP_MSG_RX_UDP_PORT_DEACTIVATE_CNCT_RSP_SWAP(&CppRxUdpPortdeactivateCnctRsp);

        g_AppCtx.ulRxUdpCnctId = 0;
    }

    /*************************************************************************\
     * Close Rx UDP port.
    \*************************************************************************/
    if ( cOCTVC1_HANDLE_INVALID != g_AppCtx.hRxUdpPort.aulHandle[0] )
    {
        tOCTVC1_CPP_MSG_RX_UDP_PORT_CLOSE_CMD CppRxUdpPortCloseCmd;
        tOCTVC1_CPP_MSG_RX_UDP_PORT_CLOSE_RSP CppRxUdpPortCloseRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS     CmdExecuteParms;
        tOCT_UINT32                           ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_CPP_MSG_RX_UDP_PORT_CLOSE_CMD_DEF(&CppRxUdpPortCloseCmd);
        CppRxUdpPortCloseCmd.hRxUdpPort = g_AppCtx.hRxUdpPort;
        mOCTVC1_CPP_MSG_RX_UDP_PORT_CLOSE_CMD_SWAP(&CppRxUdpPortCloseCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &CppRxUdpPortCloseCmd;
        CmdExecuteParms.pRsp           = &CppRxUdpPortCloseRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(CppRxUdpPortCloseRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_CPP_MSG_RX_UDP_PORT_CLOSE_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_CPP_MSG_RX_UDP_PORT_CLOSE_RSP_SWAP(&CppRxUdpPortCloseRsp);

        /*
         * Save the handle of the opened RTP session.
         */
        g_AppCtx.hRxUdpPort.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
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
     * Initialize all handles to invalid.
     */
    g_AppCtx.ahEthLinks[0].aulHandle[0] = cOCTVC1_HANDLE_INVALID;
    g_AppCtx.ahEthLinks[1].aulHandle[0] = cOCTVC1_HANDLE_INVALID;
    g_AppCtx.hVocalloHost.aulHandle[0]  = cOCTVC1_HANDLE_INVALID;
    g_AppCtx.hRxUdpPort.aulHandle[0]    = cOCTVC1_HANDLE_INVALID;
    g_AppCtx.hTxUdpCnct.aulHandle[0]    = cOCTVC1_HANDLE_INVALID;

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
     * Update Ethernet port number to the port we are connected to.
     */
    printf("Connected to port %u of Vocallo device\n", g_AppCtx.PktApiInfo.ulPktApiCnctPortIdx);
    if (g_AppCfg.ulVocalloHostEthPortA != g_AppCtx.PktApiInfo.ulPktApiCnctPortIdx)
    {
        printf("Updating Vocallo host Ethernet port configuration to %u\n\n", g_AppCtx.PktApiInfo.ulPktApiCnctPortIdx);
        g_AppCfg.ulVocalloHostEthPortA = g_AppCtx.PktApiInfo.ulPktApiCnctPortIdx;
    }
    else
        printf("\n");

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
    mOCT_PRINT_APP_VERSION_INFO("cpp_passthrough",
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
     * Create the pass-through path
     */
    if ((0 != OpenNetworkResources()) ||
        (0 != OpenPassthrough()))
    {
        goto ErrorHandling;
    }

    /*
     * Wait for the user to quit the application.
     */
    printf("Ready to forward packets...\n\n");
    printf("Press [Enter] to quit the application\n");
    getchar();

    /*
     * Close the pass-through path
     */
    ClosePassthrough();
    CloseNetworkResources();

    /*
     * Free any resources used by the application.
     */
    ExitApplication();

    return 0;

ErrorHandling:
    ExitApplication();

    return 1;
}


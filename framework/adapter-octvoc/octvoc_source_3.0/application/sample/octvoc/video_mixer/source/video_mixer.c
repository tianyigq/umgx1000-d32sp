/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: video_mixer.c

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

    This samples demonstrates how to set up a video mixer.

    Block diagram:

                                              +-------------------+
                                              | VIDEO MIXER       |
           +------------------+  +---------+  +-------+           | 
HOST-->|   | VOCALLO HOST A   |  |  VID    |  |       |           |
 A     |   +----------------+ |  |  TERM A |  | BG    |           |
       |   | RTP SESSION A  | |  |         |  | LAYER |           |
       |   +--------------+ | |  |  H.263  |  | (BLUE)|   +-------+  +---------+  +------------------+
       |-->| RTP MEMBER A |-|-|->|  RX     |->|       |   |       |  |  VID    |  | VOCALLO HOST B   |   |-->HOST
           +--------------+-+-+  +---------+  +-------+   |       |  |  TERM B |  | +----------------+   |    B
                                              |   +     = | OUT   |  |         |  | | RTP SESSION B  |   |
           +-------+             +---------+  +-------+   |       |  |  H.264  |  | | +--------------+   |
           |        \            | GRAPHIC |  |       |   |       |->|  TX     |--|-|>| RTP MEMBER B |-->|
           | OCTASIC |           | OBJECT  |  | FG    |   +-------+  +---------+  +-+-+--------------+
           | LOGO    |           |         |  | LAYER |           |
           |         |           |         |  |   1   |           |
           | BITMAP  |- - - - - >|         |->|       |           |
           +---------+           +---------+  +-------+-----------+

|----------------- SIDE A -----------------|                         |----------------- SIDE B -----------------|

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 29117 $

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
#include "vocallo/net/octvc1_net_api.h"
#include "vocallo/net/octvc1_net_api_swap.h"
#include "vocallo/net/octvc1_net_default.h"
#include "vocallo/pkt_api/octvc1_pkt_api.h"
#include "vocallo/pkt_api/octvc1_pkt_api_default.h"
#include "vocallo/vspmp_vid/octvc1_vspmp_vid_api.h"
#include "vocallo/vspmp_vid/octvc1_vspmp_vid_api_swap.h"
#include "vocallo/vspmp_vid/octvc1_vspmp_vid_default.h"

/* Octasic applications' common header files */
#include "oct_common_macro.h"

/* Vocallo samples' common header files */
#include "octvocsamples_pkt_api_session.h"
#include "octvocsamples_image_magick_text_renderer.h"
#include "octvocsamples_main_api_stats.h"

/* Verbose OCTVC1 return code */
#define OCTVC1_RC2STRING_DECLARE
#include "vocallo/octvc1_rc2string.h"

/***************************  DEFINES  ***************************************/

/*
 * Octasic logo's file properties.
 */
#define cOCTVOCSAMPLES_OCTASIC_LOGO_FILE_PATH "../../common/media/images/octasic_logo.bmp"
#define cOCTVOCSAMPLES_OCTASIC_LOGO_WIDTH     120
#define cOCTVOCSAMPLES_OCTASIC_LOGO_HEIGHT    64


#define cOCTVOCSAMPLES_IMAGE_MAGICK_TEXT_RENDERING_MAX_WIDTH    352
#define cOCTVOCSAMPLES_IMAGE_MAGICK_TEXT_RENDERING_MAX_HEIGHT   288

#define cOCTVOCSAMPLES_IMAGE_MAGICK_TEXT_RENDERING_FONT_SIZE    40
#define cOCTVOCSAMPLES_IMAGE_MAGICK_TEXT_RENDERING_FONT_STYLE   NormalStyle
#define cOCTVOCSAMPLES_IMAGE_MAGICK_TEXT_RENDERING_FONT_WEIGHT  400
#define cOCTVOCSAMPLES_IMAGE_MAGICK_TEXT_RENDERING_FONT_NAME    "../../common/media/images/NanumGothic_Bold.ttf"
#define cOCTVOCSAMPLES_IMAGE_MAGICK_TEXT_RENDERING_FONT_COLOR   "rgb(255,255,255)" /* White */
#define cOCTVOCSAMPLES_IMAGE_MAGICK_TEXT_RENDERING_BG_COLOR     "rgb(0,0,255)"     /* Blue */

/*
 * Video decoder parameters.
 */
#define cOCTVOCSAMPLES_VID_DEC_CFG_FPS    15
#define cOCTVOCSAMPLES_VID_DEC_CFG_WIDTH  176
#define cOCTVOCSAMPLES_VID_DEC_CFG_HEIGHT 144

/*
 * Video encoder parameters.
 */
#define cOCTVOCSAMPLES_VID_ENC_CFG_FPS    15
#define cOCTVOCSAMPLES_VID_ENC_CFG_WIDTH  352
#define cOCTVOCSAMPLES_VID_ENC_CFG_HEIGHT 288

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
    tOCTVC1_UDP_ADDRESS HostRtcpUdpAddressA;                                     /* Host A's RTCP UDP address. */
    char                szHostRtcpCnameA[cOCTVC1_NET_MAX_CNAME_LENGTH + 1];      /* Host A's RTCP canonical name. */
    tOCT_UINT32         ulVocalloHostEthPortA;                                   /* Vocallo host A's Ethernet port (port 0 or 1). */
    tOCTVC1_IP_ADDRESS  VocalloHostIpAddrA;                                      /* Vocallo host A's IP address. */
    tOCTVC1_IP_ADDRESS  VocalloHostNetworkMaskA;                                 /* Vocallo host A's network mask. */
    tOCT_UINT32         ulRtpMemberRtpUdpPortA;                                  /* RTP member A's RTP UDP port. */
    tOCT_UINT32         ulRtpMemberRtcpUdpPortA;                                 /* RTP member A's RTCP UDP port. */
    tOCT_UINT32         ulRtpPayloadTypeA;                                       /* RTP member A's RTP payload type */
    tOCT_UINT32         ulPktEncodingTypeA;                                      /* RTP member A's packet encoding type */
    char                szRtpMemberRtcpCnameA[cOCTVC1_NET_MAX_CNAME_LENGTH + 1]; /* RTP member A's RTCP canonical name. */
    /* Side B's settings. */
    tOCTVC1_UDP_ADDRESS HostRtpUdpAddressB;                                      /* Host B's RTP UDP address. */
    tOCTVC1_UDP_ADDRESS HostRtcpUdpAddressB;                                     /* Host B's RTCP UDP address. */
    char                szHostRtcpCnameB[cOCTVC1_NET_MAX_CNAME_LENGTH + 1];      /* Host B's RTCP canonical name. */
    tOCT_UINT32         ulVocalloHostEthPortB;                                   /* Vocallo host B's Ethernet port (port 0 or 1). */
    tOCTVC1_IP_ADDRESS  VocalloHostIpAddrB;                                      /* Vocallo host B's IP address. */
    tOCTVC1_IP_ADDRESS  VocalloHostNetworkMaskB;                                 /* Vocallo host B's network mask. */
    tOCT_UINT32         ulRtpMemberRtpUdpPortB;                                  /* RTP member B's RTP UDP port. */
    tOCT_UINT32         ulRtpMemberRtcpUdpPortB;                                 /* RTP member B's RTCP UDP port. */
    tOCT_UINT32         ulRtpPayloadTypeB;                                       /* RTP member B's RTP payload type */
    tOCT_UINT32         ulPktEncodingTypeB;                                      /* RTP member B's packet encoding type */
    char                szRtpMemberRtcpCnameB[cOCTVC1_NET_MAX_CNAME_LENGTH + 1]; /* RTP member B's RTCP canonical name. */

} tOCTVOCSAMPLES_APP_CFG, *tPOCTVOCSAMPLES_APP_CFG, **tPPOCTVOCSAMPLES_APP_CFG;

/*
 * This structure contains application context data.
 */
typedef struct tOCTVOCSAMPLES_APP_CTX_TAG
{
    tOCTVOCSAMPLES_PKT_API_INFO PktApiInfo;     /* Packet API information. */
    tOCTVC1_HANDLE              ahEthLinks[2];  /* Ethernet link handles. */
    tOCTVC1_HANDLE              hVocalloHostA;  /* Vocallo host A's handle. */
    tOCTVC1_HANDLE              hVidRxTermA;    /* Video Rx termination A's handle. */
    tOCTVC1_HANDLE              hRtpSessionA;   /* RTP session A's handle. */
    tOCT_UINT32                 ulRtpMemberIdA; /* RTP member A's ID. */
    tOCTVC1_HANDLE              hVocalloHostB;  /* Vocallo host B's handle. */
    tOCTVC1_HANDLE              hVidTxTermB;    /* Video Tx termination B's handle. */
    tOCTVC1_HANDLE              hRtpSessionB;   /* RTP session B's handle. */
    tOCT_UINT32                 ulRtpMemberIdB; /* RTP member B's ID. */
    tOCTVC1_HANDLE              hGraphic;       /* Graphic object's handle. */
    tOCTVC1_HANDLE              hVideoMixer;    /* Video mixer's handle. */
    
#ifdef cOCTVOCSAMPLES_IMAGE_MAGIK_AVAILABLE
    tOCTVC1_SUB_OBJECT_ID       ulTextLayerId;      /* Layer ID of text overlay layer */
    tOCTVOCSAMPLES_IM_TXT_CTX   IMTextRenderingCtx; /* ImageMagick Text Rendering Ctx */
#endif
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
    { { cOCTVC1_IP_VERSION_ENUM_4, { 0xC0A80064, 0, 0, 0 } }, 49153 }, /* Host A's RTCP UDP address [192.168.0.100:49153]. */
    "host_a@octasic.com",                                              /* Host A's RTCP canonical name. */
    0,                                                                 /* Vocallo host A's Ethernet port (port 0 or 1). */
    { cOCTVC1_IP_VERSION_ENUM_4, { 0xC0A80040, 0, 0, 0 } },            /* Vocallo host A's IP address [192.168.0.64]. */
    { cOCTVC1_IP_VERSION_ENUM_4, { 0xFFFFFF00, 0, 0, 0 } },            /* Vocallo host A's network mask [255.255.255.0]. */
    49152,                                                             /* RTP member A's RTP UDP port. */
    49153,                                                             /* RTP member A's RTCP UDP port. */
    96,                                                                /* RTP member A's RTP payload type */
    cOCTVOCNET_PKT_D_TYPE_ENUM_H263_RTP_RFC2429,                       /* RTP member A's packet encoding type */
    "rtp_member_a@octasic.com",                                        /* RTP member A's RTCP canonical name. */
    /* Side B's settings. */
    { { cOCTVC1_IP_VERSION_ENUM_4, { 0xC0A80A64, 0, 0, 0 } }, 49152 }, /* Host B's RTP UDP address [192.168.10.100:49152]. */
    { { cOCTVC1_IP_VERSION_ENUM_4, { 0xC0A80A64, 0, 0, 0 } }, 49153 }, /* Host B's RTCP UDP address [192.168.10.100:49153]. */
    "host_b@octasic.com",                                              /* Host B's RTCP canonical name. */
    0,                                                                 /* Vocallo host B's Ethernet port (port 0 or 1). */
    { cOCTVC1_IP_VERSION_ENUM_4, { 0xC0A80A40, 0, 0, 0 } },            /* Vocallo host B's IP address [192.168.10.64]. */
    { cOCTVC1_IP_VERSION_ENUM_4, { 0xFFFFFF00, 0, 0, 0 } },            /* Vocallo host B's network mask [255.255.255.0]. */
    49152,                                                             /* RTP member B's RTP UDP port. */
    49153,                                                             /* RTP member B's RTCP UDP port. */
    98,                                                                /* RTP member B's RTP payload type */
    cOCTVOCNET_PKT_D_TYPE_ENUM_H264_RTP_RFC3984,                       /* RTP member B's packet encoding type */
    "rtp_member_b@octasic.com"                                         /* RTP member B's RTCP canonical name. */
};

/*
 * Application context data.
 */
tOCTVOCSAMPLES_APP_CTX g_AppCtx;

/***************************  FUNCTION PROTOTYPES  ***************************/

static int CloseNetworkResources(void);
static int CloseSideA(void);
static int CloseSideB(void);
static int CloseGraphic(void);

/***************************  PRIVATE FUNCTIONS  *****************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OpenNetworkResources

Description:    Opens all Ethernet links (0 and 1) and Vocallo hosts.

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
     * Open Vocallo host A.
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
        g_AppCtx.hVocalloHostA = LocalHostOpenRsp.hLocalHost;
    }

    /*************************************************************************\
     * Open Vocallo host B.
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
        LocalHostOpenCmd.IpAddress   = g_AppCfg.VocalloHostIpAddrB;
        LocalHostOpenCmd.NetworkMask = g_AppCfg.VocalloHostNetworkMaskB;
        LocalHostOpenCmd.hLink       = g_AppCtx.ahEthLinks[g_AppCfg.ulVocalloHostEthPortB];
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
            fprintf(stderr, "Error: cOCTVC1_NET_MSG_LOCAL_HOST_OPEN_CID failed (Side B), rc = 0x%08x\n", ulResult);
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
        g_AppCtx.hVocalloHostB = LocalHostOpenRsp.hLocalHost;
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
     * Close Vocallo host A.
    \*************************************************************************/

    if (cOCTVC1_HANDLE_INVALID != g_AppCtx.hVocalloHostA.aulHandle[0])
    {
        tOCTVC1_NET_MSG_LOCAL_HOST_CLOSE_CMD LocalHostCloseCmd;
        tOCTVC1_NET_MSG_LOCAL_HOST_CLOSE_RSP LocalHostCloseRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
        tOCT_UINT32                          ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_NET_MSG_LOCAL_HOST_CLOSE_CMD_DEF(&LocalHostCloseCmd);
        LocalHostCloseCmd.hLocalHost = g_AppCtx.hVocalloHostA;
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
        g_AppCtx.hVocalloHostA.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
    }

    /*************************************************************************\
     * Close Vocallo host B.
    \*************************************************************************/

    if (cOCTVC1_HANDLE_INVALID != g_AppCtx.hVocalloHostB.aulHandle[0])
    {
        tOCTVC1_NET_MSG_LOCAL_HOST_CLOSE_CMD LocalHostCloseCmd;
        tOCTVC1_NET_MSG_LOCAL_HOST_CLOSE_RSP LocalHostCloseRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
        tOCT_UINT32                          ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_NET_MSG_LOCAL_HOST_CLOSE_CMD_DEF(&LocalHostCloseCmd);
        LocalHostCloseCmd.hLocalHost = g_AppCtx.hVocalloHostB;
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
            fprintf(stderr, "Error: cOCTVC1_NET_MSG_LOCAL_HOST_CLOSE_CID failed (Side B), rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
        g_AppCtx.hVocalloHostB.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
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

Function:       CreateSideA

Description:    Creates side A.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int CreateSideA(void)
{
    /*************************************************************************\
     * Open video Rx termination A.
    \*************************************************************************/
    {
        tOCTVC1_VSPMP_VID_MSG_RX_TERM_OPEN_CMD RxTermOpenCmd;
        tOCTVC1_VSPMP_VID_MSG_RX_TERM_OPEN_RSP RxTermOpenRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS      CmdExecuteParms;
        tOCT_UINT32                            ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_VSPMP_VID_MSG_RX_TERM_OPEN_CMD_DEF(&RxTermOpenCmd);
        RxTermOpenCmd.DecoderConfig.ulInputFramesPerSecond2x = cOCTVOCSAMPLES_VID_DEC_CFG_FPS * 2;
        RxTermOpenCmd.DecoderConfig.ulInputWidth             = cOCTVOCSAMPLES_VID_DEC_CFG_WIDTH;
        RxTermOpenCmd.DecoderConfig.ulInputHeight            = cOCTVOCSAMPLES_VID_DEC_CFG_HEIGHT;
        RxTermOpenCmd.DecoderConfig.ulMediaCoderType         = cOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM_H263;
        mOCTVC1_VSPMP_VID_DECODER_H263_CONFIG_DEF(&RxTermOpenCmd.DecoderConfig.DecoderSpecificConfig.H263DecoderConfig);
        RxTermOpenCmd.DecoderConfig.DecoderSpecificConfig.H263DecoderConfig.ulPacketType = cOCTVOCNET_PKT_D_TYPE_ENUM_H263_RTP_RFC2429;
        mOCTVC1_VSPMP_VID_MSG_RX_TERM_OPEN_CMD_SWAP(&RxTermOpenCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &RxTermOpenCmd;
        CmdExecuteParms.pRsp           = &RxTermOpenRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(RxTermOpenRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_VSPMP_VID_MSG_RX_TERM_OPEN_CID failed (Side A), rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_VSPMP_VID_MSG_RX_TERM_OPEN_RSP_SWAP(&RxTermOpenRsp);

        /*
         * Save the handle of the opened video Rx termination.
         */
        g_AppCtx.hVidRxTermA = RxTermOpenRsp.hTerm;
    }

    /*************************************************************************\
     * Open RTP session A.
    \*************************************************************************/
    {
        tOCTVC1_NET_MSG_RTP_SESSION_OPEN_CMD RtpSessionOpenCmd;
        tOCTVC1_NET_MSG_RTP_SESSION_OPEN_RSP RtpSessionOpenRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
        tOCT_UINT32                          ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_NET_MSG_RTP_SESSION_OPEN_CMD_DEF(&RtpSessionOpenCmd);
        RtpSessionOpenCmd.hLocalHost = g_AppCtx.hVocalloHostA;
        mOCTVC1_NET_MSG_RTP_SESSION_OPEN_CMD_SWAP(&RtpSessionOpenCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &RtpSessionOpenCmd;
        CmdExecuteParms.pRsp           = &RtpSessionOpenRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionOpenRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_NET_MSG_RTP_SESSION_OPEN_CID failed (Side A), rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_NET_MSG_RTP_SESSION_OPEN_RSP_SWAP(&RtpSessionOpenRsp);

        /*
         * Save the handle of the opened RTP session.
         */
        g_AppCtx.hRtpSessionA = RtpSessionOpenRsp.hRtpSession;
    }

    /*************************************************************************\
     * Activate RTP member A.
    \*************************************************************************/
    {
        tOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CMD RtpSessionActivateMemberCmd;
        tOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_RSP RtpSessionActivateMemberRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS               CmdExecuteParms;
        tOCT_UINT32                                     ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CMD_DEF(&RtpSessionActivateMemberCmd);
        RtpSessionActivateMemberCmd.hRtpSession                        = g_AppCtx.hRtpSessionA;
        RtpSessionActivateMemberCmd.hTerm                              = g_AppCtx.hVidRxTermA;
        RtpSessionActivateMemberCmd.ulRxPktFilter                      = cOCTVC1_NET_RX_PKT_FILTER_ENUM_NONE;
        RtpSessionActivateMemberCmd.ulLocalUdpPortRtp                  = g_AppCfg.ulRtpMemberRtpUdpPortA;
        RtpSessionActivateMemberCmd.ulLocalUdpPortRtcp                 = g_AppCfg.ulRtpMemberRtcpUdpPortA;
        RtpSessionActivateMemberCmd.ulLocalCnameLength                 = strlen(g_AppCfg.szRtpMemberRtcpCnameA);
        strncpy((char *)RtpSessionActivateMemberCmd.achLocalCname, g_AppCfg.szRtpMemberRtcpCnameA, cOCTVC1_NET_MAX_CNAME_LENGTH);
        RtpSessionActivateMemberCmd.RemoteUdpAddressRtp                = g_AppCfg.HostRtpUdpAddressA;
        RtpSessionActivateMemberCmd.RemoteUdpAddressRtcp               = g_AppCfg.HostRtcpUdpAddressA;
        RtpSessionActivateMemberCmd.ulRemoteCnameLength                = strlen(g_AppCfg.szHostRtcpCnameA);
        strncpy((char *)RtpSessionActivateMemberCmd.achRemoteCname, g_AppCfg.szHostRtcpCnameA, cOCTVC1_NET_MAX_CNAME_LENGTH);
        RtpSessionActivateMemberCmd.ulNumProfEntry                     = 1;
        RtpSessionActivateMemberCmd.aRtpProfEntry[0].ulPktEncodingType = g_AppCfg.ulPktEncodingTypeA;
        RtpSessionActivateMemberCmd.aRtpProfEntry[0].ulRtpPayloadType  = g_AppCfg.ulRtpPayloadTypeA; /* Dynamic payload type. */
        mOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CMD_SWAP(&RtpSessionActivateMemberCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &RtpSessionActivateMemberCmd;
        CmdExecuteParms.pRsp           = &RtpSessionActivateMemberRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionActivateMemberRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CID failed (Side A), rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_RSP_SWAP(&RtpSessionActivateMemberRsp);
                    
        /*
         * Save the ID of the activated RTP member.
         */
        g_AppCtx.ulRtpMemberIdA = RtpSessionActivateMemberRsp.ulLocalMemberId;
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
     * Deactivate RTP member A.
    \*************************************************************************/

    if (cOCTVC1_HANDLE_INVALID != g_AppCtx.hRtpSessionA.aulHandle[0])
    {
        tOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CMD RtpSessionDeactivateMemberCmd;
        tOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_RSP RtpSessionDeactivateMemberRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                 CmdExecuteParms;
        tOCT_UINT32                                       ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CMD_DEF(&RtpSessionDeactivateMemberCmd);
        RtpSessionDeactivateMemberCmd.hRtpSession     = g_AppCtx.hRtpSessionA;
        RtpSessionDeactivateMemberCmd.ulLocalMemberId = g_AppCtx.ulRtpMemberIdA;
        mOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CMD_SWAP(&RtpSessionDeactivateMemberCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &RtpSessionDeactivateMemberCmd;
        CmdExecuteParms.pRsp           = &RtpSessionDeactivateMemberRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionDeactivateMemberRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CID failed (Side A), rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
    }

    /*************************************************************************\
     * Close RTP session A.
    \*************************************************************************/

    if (cOCTVC1_HANDLE_INVALID != g_AppCtx.hRtpSessionA.aulHandle[0])
    {
        tOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CMD RtpSessionCloseCmd;
        tOCTVC1_NET_MSG_RTP_SESSION_CLOSE_RSP RtpSessionCloseRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS     CmdExecuteParms;
        tOCT_UINT32                           ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CMD_DEF(&RtpSessionCloseCmd);
        RtpSessionCloseCmd.hRtpSession = g_AppCtx.hRtpSessionA;
        mOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CMD_SWAP(&RtpSessionCloseCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &RtpSessionCloseCmd;
        CmdExecuteParms.pRsp           = &RtpSessionCloseRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionCloseRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CID failed (Side A), rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
        g_AppCtx.hRtpSessionA.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
    }

    /*************************************************************************\
     * Close video Rx termination A.
    \*************************************************************************/

    if (cOCTVC1_HANDLE_INVALID != g_AppCtx.hVidRxTermA.aulHandle[0])
    {
        tOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_CMD TermCloseCmd;
        tOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_RSP TermCloseRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
        tOCT_UINT32                          ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_CMD_DEF(&TermCloseCmd);
        TermCloseCmd.hTerm = g_AppCtx.hVidRxTermA;
        mOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_CMD_SWAP(&TermCloseCmd);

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
            fprintf(stderr, "Error: cOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_CID failed (Side A), rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
        g_AppCtx.hVidRxTermA.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
    }

    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       CreateSideB

Description:    Creates side B.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int CreateSideB(void)
{
    /*************************************************************************\
     * Open video Tx termination B.
    \*************************************************************************/
    {
        tOCTVC1_VSPMP_VID_MSG_TX_TERM_OPEN_CMD TxTermOpenCmd;
        tOCTVC1_VSPMP_VID_MSG_TX_TERM_OPEN_RSP TxTermOpenRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS      CmdExecuteParms;
        tOCT_UINT32                            ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_VSPMP_VID_MSG_TX_TERM_OPEN_CMD_DEF(&TxTermOpenCmd);
        TxTermOpenCmd.EncoderConfig.ulOutputFramesPerSecond2x = cOCTVOCSAMPLES_VID_ENC_CFG_FPS * 2;
        TxTermOpenCmd.EncoderConfig.ulOutputWidth             = cOCTVOCSAMPLES_VID_ENC_CFG_WIDTH;
        TxTermOpenCmd.EncoderConfig.ulOutputHeight            = cOCTVOCSAMPLES_VID_ENC_CFG_HEIGHT;
        TxTermOpenCmd.EncoderConfig.ulMediaCoderType          = cOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM_H264;
        mOCTVC1_VSPMP_VID_ENCODER_H264_CONFIG_DEF(&TxTermOpenCmd.EncoderConfig.EncoderSpecificConfig.H264EncoderConfig);
        TxTermOpenCmd.EncoderConfig.EncoderSpecificConfig.H264EncoderConfig.ulCodecLevel                   = cOCTVC1_VSPMP_VID_CODEC_H264_LEVEL_ENUM_AUTOSET;
        TxTermOpenCmd.EncoderConfig.EncoderSpecificConfig.H264EncoderConfig.ulUseFragmentedNaluTypeAPacket = cOCT_TRUE;
        TxTermOpenCmd.EncoderConfig.EncoderSpecificConfig.H264EncoderConfig.ulDeblockingFilterEnableFlag   = cOCT_TRUE;
        TxTermOpenCmd.EncoderConfig.EncoderSpecificConfig.H264EncoderConfig.ulOutputBitstreamHeaderFormat  = cOCTVC1_VSPMP_VID_H264_BITSTREAM_HEADER_FORMAT_ENUM_HEX;
        mOCTVC1_VSPMP_VID_MSG_TX_TERM_OPEN_CMD_SWAP(&TxTermOpenCmd);
   
        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &TxTermOpenCmd;
        CmdExecuteParms.pRsp           = &TxTermOpenRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(TxTermOpenRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_VSPMP_VID_MSG_TX_TERM_OPEN_CID failed (Side B), rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_VSPMP_VID_MSG_TX_TERM_OPEN_RSP_SWAP(&TxTermOpenRsp);

        /*
         * Save the handle of the opened video Tx termination.
         */
        g_AppCtx.hVidTxTermB = TxTermOpenRsp.hTerm;
    }

    /*************************************************************************\
     * Open RTP session B.
    \*************************************************************************/
    {
        tOCTVC1_NET_MSG_RTP_SESSION_OPEN_CMD RtpSessionOpenCmd;
        tOCTVC1_NET_MSG_RTP_SESSION_OPEN_RSP RtpSessionOpenRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
        tOCT_UINT32                          ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_NET_MSG_RTP_SESSION_OPEN_CMD_DEF(&RtpSessionOpenCmd);
        RtpSessionOpenCmd.hLocalHost = g_AppCtx.hVocalloHostB;
        mOCTVC1_NET_MSG_RTP_SESSION_OPEN_CMD_SWAP(&RtpSessionOpenCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &RtpSessionOpenCmd;
        CmdExecuteParms.pRsp           = &RtpSessionOpenRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionOpenRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_NET_MSG_RTP_SESSION_OPEN_CID failed (Side B), rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_NET_MSG_RTP_SESSION_OPEN_RSP_SWAP(&RtpSessionOpenRsp);

        /*
         * Save the handle of the opened RTP session.
         */
        g_AppCtx.hRtpSessionB = RtpSessionOpenRsp.hRtpSession;
    }

    /*************************************************************************\
     * Activate RTP member B.
    \*************************************************************************/
    {
        tOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CMD RtpSessionActivateMemberCmd;
        tOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_RSP RtpSessionActivateMemberRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS               CmdExecuteParms;
        tOCT_UINT32                                     ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CMD_DEF(&RtpSessionActivateMemberCmd);
        RtpSessionActivateMemberCmd.hRtpSession                        = g_AppCtx.hRtpSessionB;
        RtpSessionActivateMemberCmd.hTerm                              = g_AppCtx.hVidTxTermB;
        RtpSessionActivateMemberCmd.ulLocalUdpPortRtp                  = g_AppCfg.ulRtpMemberRtpUdpPortB;
        RtpSessionActivateMemberCmd.ulLocalUdpPortRtcp                 = g_AppCfg.ulRtpMemberRtcpUdpPortB;
        RtpSessionActivateMemberCmd.ulLocalCnameLength                 = strlen(g_AppCfg.szRtpMemberRtcpCnameB);
        strncpy((char *)RtpSessionActivateMemberCmd.achLocalCname, g_AppCfg.szRtpMemberRtcpCnameB, cOCTVC1_NET_MAX_CNAME_LENGTH);
        RtpSessionActivateMemberCmd.RemoteUdpAddressRtp                = g_AppCfg.HostRtpUdpAddressB;
        RtpSessionActivateMemberCmd.RemoteUdpAddressRtcp               = g_AppCfg.HostRtcpUdpAddressB;
        RtpSessionActivateMemberCmd.ulRemoteCnameLength                = strlen(g_AppCfg.szHostRtcpCnameB);
        strncpy((char *)RtpSessionActivateMemberCmd.achRemoteCname, g_AppCfg.szHostRtcpCnameB, cOCTVC1_NET_MAX_CNAME_LENGTH);
        RtpSessionActivateMemberCmd.ulNumProfEntry                     = 1;
        RtpSessionActivateMemberCmd.aRtpProfEntry[0].ulPktEncodingType = g_AppCfg.ulPktEncodingTypeB;
        RtpSessionActivateMemberCmd.aRtpProfEntry[0].ulRtpPayloadType  = g_AppCfg.ulRtpPayloadTypeB; /* Dynamic payload type. */
        mOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CMD_SWAP(&RtpSessionActivateMemberCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &RtpSessionActivateMemberCmd;
        CmdExecuteParms.pRsp           = &RtpSessionActivateMemberRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionActivateMemberRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CID failed (Side B), rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_RSP_SWAP(&RtpSessionActivateMemberRsp);
                    
        /*
         * Save the ID of the activated RTP member.
         */
        g_AppCtx.ulRtpMemberIdB = RtpSessionActivateMemberRsp.ulLocalMemberId;
    }

    return 0;

ErrorHandling:
    CloseSideB();
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       CloseSideB

Description:    Closes side B.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int CloseSideB(void)
{
    /*************************************************************************\
     * Deactivate RTP member B.
    \*************************************************************************/

    if (cOCTVC1_HANDLE_INVALID != g_AppCtx.hRtpSessionB.aulHandle[0])
    {
        tOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CMD RtpSessionDeactivateMemberCmd;
        tOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_RSP RtpSessionDeactivateMemberRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                 CmdExecuteParms;
        tOCT_UINT32                                       ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CMD_DEF(&RtpSessionDeactivateMemberCmd);
        RtpSessionDeactivateMemberCmd.hRtpSession     = g_AppCtx.hRtpSessionB;
        RtpSessionDeactivateMemberCmd.ulLocalMemberId = g_AppCtx.ulRtpMemberIdB;
        mOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CMD_SWAP(&RtpSessionDeactivateMemberCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &RtpSessionDeactivateMemberCmd;
        CmdExecuteParms.pRsp           = &RtpSessionDeactivateMemberRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionDeactivateMemberRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {
            fprintf(stderr, "Error: cOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CID failed (Side B), rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
    }

    /*************************************************************************\
     * Close RTP session B.
    \*************************************************************************/

    if (cOCTVC1_HANDLE_INVALID != g_AppCtx.hRtpSessionB.aulHandle[0])
    {
        tOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CMD RtpSessionCloseCmd;
        tOCTVC1_NET_MSG_RTP_SESSION_CLOSE_RSP RtpSessionCloseRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS     CmdExecuteParms;
        tOCT_UINT32                           ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CMD_DEF(&RtpSessionCloseCmd);
        RtpSessionCloseCmd.hRtpSession = g_AppCtx.hRtpSessionB;
        mOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CMD_SWAP(&RtpSessionCloseCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &RtpSessionCloseCmd;
        CmdExecuteParms.pRsp           = &RtpSessionCloseRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionCloseRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CID failed (Side B), rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
        g_AppCtx.hRtpSessionB.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
    }

    /*************************************************************************\
     * Close video Tx termination B.
    \*************************************************************************/

    if (cOCTVC1_HANDLE_INVALID != g_AppCtx.hVidTxTermB.aulHandle[0])
    {
        tOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_CMD TermCloseCmd;
        tOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_RSP TermCloseRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
        tOCT_UINT32                          ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_CMD_DEF(&TermCloseCmd);
        TermCloseCmd.hTerm = g_AppCtx.hVidTxTermB;
        mOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_CMD_SWAP(&TermCloseCmd);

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
            fprintf(stderr, "Error: cOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_CID failed (Side B), rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
        g_AppCtx.hVidTxTermB.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
    }

    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       CreateGraphic

Description:    Creates a video graphic object and loads its content from a
                24-bit bitmap file.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int CreateGraphic(void)
{
    FILE        *pFileStream = NULL;
    tOCT_UINT32 ulFileSize;
    tOCT_UINT32 ulFileOffset = 0;

    /*
     * Open the bitmap file.
     */
    pFileStream = fopen(cOCTVOCSAMPLES_OCTASIC_LOGO_FILE_PATH, "rb");
    if (NULL == pFileStream)
    {
        fprintf(stderr, "Error: can't open %s\n", cOCTVOCSAMPLES_OCTASIC_LOGO_FILE_PATH);
        goto ErrorHandling;
    }

    /*
     * Get the size, in bytes, of the graphic file.
     */
    fseek(pFileStream, 0, SEEK_END);
    ulFileSize = ftell(pFileStream);
    rewind(pFileStream);

    /*
     * Create a video graphic object in the system.
     */
    {
        tOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_CMD GraphicOpenCmd;
        tOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_RSP GraphicOpenRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS      CmdExecuteParms;
        tOCT_UINT32                            ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_CMD_DEF(&GraphicOpenCmd);
        GraphicOpenCmd.ulWidth           = cOCTVOCSAMPLES_OCTASIC_LOGO_WIDTH;
        GraphicOpenCmd.ulHeight          = cOCTVOCSAMPLES_OCTASIC_LOGO_HEIGHT;
        GraphicOpenCmd.ulFileSizeInBytes = ulFileSize;
        GraphicOpenCmd.ulFileFormat      = cOCTVC1_VSPMP_VID_GRAPHIC_FILE_FORMAT_ENUM_BMP_RGB_24BITS;
        mOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_CMD_SWAP(&GraphicOpenCmd);        

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &GraphicOpenCmd;
        CmdExecuteParms.pRsp           = &GraphicOpenRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(GraphicOpenRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }

        /*
         * Swap the command response.
         */
        mOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_RSP_SWAP(&GraphicOpenRsp);

        /*
         * Save the handle of the opened video graphic object.
         */
        g_AppCtx.hGraphic = GraphicOpenRsp.hGraphic;
    }

    /*
     * Load the content of the video graphic object.
     */
    {
        tOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_CMD GraphicWriteCmd;
        tOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_RSP GraphicWriteRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS       CmdExecuteParms;
        tOCT_UINT32                             ulResult;

        /*
         * Initialize the write command.
         */
        mOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_CMD_DEF(&GraphicWriteCmd);
        GraphicWriteCmd.hGraphic = g_AppCtx.hGraphic;
        mOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_CMD_SWAP(&GraphicWriteCmd);

        do
        {
            /*
             * Seek in file
             */
            fseek(pFileStream, ulFileOffset, SEEK_SET);

            /*
             * Read data from the bitmap file.
             */
            GraphicWriteCmd.ulWriteByteLength = fread(GraphicWriteCmd.abyWriteData,
                    1,
                    cOCTVC1_VSPMP_VID_MAX_GRAPHIC_DATA_BYTE_SIZE,
                    pFileStream);
            if (0 != ferror(pFileStream))
            {
                fprintf(stderr, "\n\nError: failed to read from the bitmap file\n");
                goto ErrorHandling;
            }
            if (0 == GraphicWriteCmd.ulWriteByteLength)
            {
                continue;
            }

            GraphicWriteCmd.ulWriteByteLength = mOCTVC1_SWAP32_IF_LE(GraphicWriteCmd.ulWriteByteLength);

            /*
             * Write data to the graphic object.
             */
            mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
            CmdExecuteParms.pCmd           = &GraphicWriteCmd;
            CmdExecuteParms.pRsp           = &GraphicWriteRsp;
            CmdExecuteParms.ulMaxRspLength = sizeof(GraphicWriteRsp);
            ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
            if (cOCTVC1_RC_OK != ulResult)
            {
                fprintf(stderr, "Error: cOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_CID failed, rc = 0x%08x\n", ulResult);
                fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
                goto ErrorHandling;
            }

            mOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_RSP_SWAP(&GraphicWriteRsp);

            /*
             * Adjust the file offset with the number of bytes that have been actually written.
             */
            ulFileOffset += GraphicWriteRsp.ulNumBytesWritten;
        }
        while (ulFileOffset < ulFileSize);
    }

    /*
     * Close the bitmap file.
     */
    fclose(pFileStream);
    pFileStream = NULL;

    return 0;

ErrorHandling:
    if (pFileStream)
    {
        fclose(pFileStream);
        pFileStream = NULL;
    }

    CloseGraphic();

    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       CloseGraphic

Description:    Removes the video graphic object from memory.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int CloseGraphic(void)
{
    if (cOCTVC1_HANDLE_INVALID != g_AppCtx.hGraphic.aulHandle[0])
    {
        tOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_CMD GraphicCloseCmd;
        tOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_RSP GraphicCloseRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS       CmdExecuteParms;
        tOCT_UINT32                             ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_CMD_DEF(&GraphicCloseCmd);
        GraphicCloseCmd.hGraphic = g_AppCtx.hGraphic;
        mOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_CMD_SWAP(&GraphicCloseCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &GraphicCloseCmd;
        CmdExecuteParms.pRsp           = &GraphicCloseRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(GraphicCloseRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
        g_AppCtx.hGraphic.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
    }

    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OpenVideoMixer

Description:    Opens a video mixer.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OpenVideoMixer(void)
{
    tOCTVC1_VSPMP_VID_MSG_MIXER_OPEN_CMD MixerOpenCmd;
    tOCTVC1_VSPMP_VID_MSG_MIXER_OPEN_RSP MixerOpenRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
    tOCT_UINT32                          ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VID_MSG_MIXER_OPEN_CMD_DEF(&MixerOpenCmd);
    MixerOpenCmd.ulOutputWidth                                      = cOCTVOCSAMPLES_VID_ENC_CFG_WIDTH;
    MixerOpenCmd.ulOutputHeight                                     = cOCTVOCSAMPLES_VID_ENC_CFG_HEIGHT;
    MixerOpenCmd.ulFrameRateSyncMask                                = cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_NONE;
    MixerOpenCmd.BgLayerConfig.Color.ulColorSpaceType               = cOCTVC1_VSPMP_VID_COLOR_SPACE_TYPE_ENUM_RGB;
    MixerOpenCmd.BgLayerConfig.Color.ulComp1                        = 0;
    MixerOpenCmd.BgLayerConfig.Color.ulComp2                        = 0;
    MixerOpenCmd.BgLayerConfig.Color.ulComp3                        = 255;
    MixerOpenCmd.BgLayerConfig.hInput                               = g_AppCtx.hVidRxTermA;
    MixerOpenCmd.BgLayerConfig.aEffectConfig[0].ulEffectType        = cOCTVC1_VSPMP_VID_EFFECT_TYPE_ENUM_RESIZER;
    MixerOpenCmd.BgLayerConfig.aEffectConfig[0].ulEffectEnabledFlag = cOCT_TRUE;
    mOCTVC1_VSPMP_VID_MSG_MIXER_OPEN_CMD_SWAP(&MixerOpenCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &MixerOpenCmd;
    CmdExecuteParms.pRsp           = &MixerOpenRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(MixerOpenRsp);
    ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        fprintf(stderr, "Error: cOCTVC1_VSPMP_VID_MSG_MIXER_OPEN_CID failed, rc = 0x%08x\n", ulResult);
        fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_VSPMP_VID_MSG_MIXER_OPEN_RSP_SWAP(&MixerOpenRsp);

    /*
     * Save the handle of the opened video mixer.
     */
    g_AppCtx.hVideoMixer = MixerOpenRsp.hMixer;

    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       CloseVideoMixer

Description:    Closes a video mixer.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int CloseVideoMixer(void)
{
    if (cOCTVC1_HANDLE_INVALID != g_AppCtx.hVideoMixer.aulHandle[0])
    {
        tOCTVC1_VSPMP_VID_MSG_MIXER_CLOSE_CMD MixerCloseCmd;
        tOCTVC1_VSPMP_VID_MSG_MIXER_CLOSE_RSP MixerCloseRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS     CmdExecuteParms;
        tOCT_UINT32                           ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_VSPMP_VID_MSG_MIXER_CLOSE_CMD_DEF(&MixerCloseCmd);
        MixerCloseCmd.hMixer = g_AppCtx.hVideoMixer;
        mOCTVC1_VSPMP_VID_MSG_MIXER_CLOSE_CMD_SWAP(&MixerCloseCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &MixerCloseCmd;
        CmdExecuteParms.pRsp           = &MixerCloseRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(MixerCloseRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_VSPMP_VID_MSG_MIXER_CLOSE_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
        g_AppCtx.hVideoMixer.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
    }

    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       AddForegroundLayer

Description:    Adds a foreground layer to the video mixer.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int AddForegroundLayer(void)
{
    tOCTVC1_VSPMP_VID_MSG_MIXER_ADD_LAYER_CMD MixerAddLayerCmd;
    tOCTVC1_VSPMP_VID_MSG_MIXER_ADD_LAYER_RSP MixerAddLayerRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS         CmdExecuteParms;
    tOCT_UINT32                               ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VID_MSG_MIXER_ADD_LAYER_CMD_DEF(&MixerAddLayerCmd);
    MixerAddLayerCmd.hMixer                             = g_AppCtx.hVideoMixer;
    MixerAddLayerCmd.LayerConfig.Color.ulColorSpaceType = cOCTVC1_VSPMP_VID_COLOR_SPACE_TYPE_ENUM_RGB;
    MixerAddLayerCmd.LayerConfig.Color.ulComp1          = 0;
    MixerAddLayerCmd.LayerConfig.Color.ulComp2          = 0;
    MixerAddLayerCmd.LayerConfig.Color.ulComp3          = 255;
    MixerAddLayerCmd.LayerConfig.hInput                 = g_AppCtx.hGraphic;
    MixerAddLayerCmd.LayerConfig.ulDestWidth            = cOCTVOCSAMPLES_OCTASIC_LOGO_WIDTH;
    MixerAddLayerCmd.LayerConfig.ulDestHeight           = cOCTVOCSAMPLES_OCTASIC_LOGO_HEIGHT;
    MixerAddLayerCmd.LayerConfig.lDestTopLeftPosX       = 0;
    MixerAddLayerCmd.LayerConfig.lDestTopLeftPosY       = 0;
    MixerAddLayerCmd.LayerConfig.ulLayerOpacity         = 820;
    mOCTVC1_VSPMP_VID_MSG_MIXER_ADD_LAYER_CMD_SWAP(&MixerAddLayerCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &MixerAddLayerCmd;
    CmdExecuteParms.pRsp           = &MixerAddLayerRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(MixerAddLayerRsp);
    ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {            
        fprintf(stderr, "Error: cOCTVC1_VSPMP_VID_MSG_MIXER_ADD_LAYER_CID failed, rc = 0x%08x\n", ulResult);
        fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
        goto ErrorHandling;
    }

    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       ConnectTerms

Description:    Connects the video mixer to the video Tx termination.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int ConnectTerms(void)
{
    tOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_CMD TermConnectCmd;
    tOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_RSP TermConnectRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS      CmdExecuteParms;
    tOCT_UINT32                            ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_CMD_DEF(&TermConnectCmd);
    TermConnectCmd.hSourceTerm      = g_AppCtx.hVideoMixer;
    TermConnectCmd.hDestinationTerm = g_AppCtx.hVidTxTermB;
    mOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_CMD_SWAP(&TermConnectCmd);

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
        fprintf(stderr, "Error: cOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_CID failed, rc = 0x%08x\n", ulResult);
        fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
        goto ErrorHandling;
    }

    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       DisconnectTerms

Description:    Disconnects the video mixer from the video Tx termination.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int DisconnectTerms(void)
{
    if (cOCTVC1_HANDLE_INVALID != g_AppCtx.hVidTxTermB.aulHandle[0])
    {
        tOCTVC1_VSPMP_VID_MSG_TERM_DISCONNECT_CMD TermDisconnectCmd;
        tOCTVC1_VSPMP_VID_MSG_TERM_DISCONNECT_RSP TermDisconnectRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS         CmdExecuteParms;
        tOCT_UINT32                               ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_VSPMP_VID_MSG_TERM_DISCONNECT_CMD_DEF(&TermDisconnectCmd);
        TermDisconnectCmd.hTerm = g_AppCtx.hVidTxTermB;
        mOCTVC1_VSPMP_VID_MSG_TERM_DISCONNECT_CMD_SWAP(&TermDisconnectCmd);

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
            fprintf(stderr, "Error: cOCTVC1_VSPMP_VID_MSG_TERM_DISCONNECT_CID failed, rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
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
    g_AppCtx.hVocalloHostA.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
    g_AppCtx.hVidRxTermA.aulHandle[0]   = cOCTVC1_HANDLE_INVALID;
    g_AppCtx.hRtpSessionA.aulHandle[0]  = cOCTVC1_HANDLE_INVALID;
    g_AppCtx.hVocalloHostB.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
    g_AppCtx.hVidTxTermB.aulHandle[0]   = cOCTVC1_HANDLE_INVALID;
    g_AppCtx.hRtpSessionB.aulHandle[0]  = cOCTVC1_HANDLE_INVALID;
    g_AppCtx.hGraphic.aulHandle[0]      = cOCTVC1_HANDLE_INVALID;
    g_AppCtx.hVideoMixer.aulHandle[0]   = cOCTVC1_HANDLE_INVALID;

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
    if (g_AppCfg.ulVocalloHostEthPortA != g_AppCtx.PktApiInfo.ulPktApiCnctPortIdx &&
        g_AppCfg.ulVocalloHostEthPortB != g_AppCtx.PktApiInfo.ulPktApiCnctPortIdx)
    {
        printf("Updating Vocallo host A Ethernet port configuration to %u\n\n", g_AppCtx.PktApiInfo.ulPktApiCnctPortIdx);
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

#ifdef cOCTVOCSAMPLES_IMAGE_MAGIK_AVAILABLE
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       UpdateTextOverlay

Description:    Creates a video graphic object and loads its content from a
                24-bit bitmap file.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int UpdateTextOverlay(char * f_pchTextString)
{
    tOCT_UINT8  * pbyRbgPixels;
    tOCT_UINT32   ulPixelWidth;
    tOCT_UINT32   ulPixelHeight;
    tOCT_UINT32   ulPixelSizeInBytes;

    /*
     * Render the text in a RGB Buffer using ImageMagick
     */
    OctVocImageMagickTextRendererGetRenderedPixels(
        &g_AppCtx.IMTextRenderingCtx,
        f_pchTextString,
        &pbyRbgPixels,
        &ulPixelWidth,
        &ulPixelHeight,
        &ulPixelSizeInBytes);

    /*
     * Remove the current text overlay
     */
    if (cOCTVC1_HANDLE_INVALID != g_AppCtx.hGraphic.aulHandle[0])
    {
        /*
         * Remove the Text Graphic from the Mixer inputs
         */
        {
            tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_CMD MixerLayerModifyCmd;
            tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_CMD MixerLayerModifyRsp;
            tOCTVC1_PKT_API_CMD_EXECUTE_PARMS       CmdExecuteParms;
            tOCT_UINT32                             ulResult;

            /*
             * Prepare command data.
             */
            mOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_CMD_DEF(&MixerLayerModifyCmd);
            MixerLayerModifyCmd.hMixer                          = g_AppCtx.hVideoMixer;
            MixerLayerModifyCmd.ulLayerId                       = g_AppCtx.ulTextLayerId;
            MixerLayerModifyCmd.LayerConfig.hInput.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
            MixerLayerModifyCmd.LayerConfig.hInput.aulHandle[1] = 0;
            MixerLayerModifyCmd.LayerConfig.hInput.aulHandle[2] = 0;
            mOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_CMD_SWAP(&MixerLayerModifyCmd);

            /*
             * Execute the command.
             */
            mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
            CmdExecuteParms.pCmd           = &MixerLayerModifyCmd;
            CmdExecuteParms.pRsp           = &MixerLayerModifyRsp;
            CmdExecuteParms.ulMaxRspLength = sizeof(MixerLayerModifyRsp);
            ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
            if (cOCTVC1_RC_OK != ulResult)
            {
                fprintf(stderr, "Error: cOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_CID failed, rc = 0x%08x\n", ulResult);
                fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
                goto ErrorHandling;
            }
        }
        
        /*
         * Close the Text Graphic
         */
        {
            tOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_CMD GraphicCloseCmd;
            tOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_RSP GraphicCloseRsp;
            tOCTVC1_PKT_API_CMD_EXECUTE_PARMS       CmdExecuteParms;
            tOCT_UINT32                             ulResult;

            /*
             * Prepare command data.
             */
            mOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_CMD_DEF(&GraphicCloseCmd);
            GraphicCloseCmd.hGraphic = g_AppCtx.hGraphic;
            mOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_CMD_SWAP(&GraphicCloseCmd);

            /*
             * Execute the command.
             */
            mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
            CmdExecuteParms.pCmd           = &GraphicCloseCmd;
            CmdExecuteParms.pRsp           = &GraphicCloseRsp;
            CmdExecuteParms.ulMaxRspLength = sizeof(GraphicCloseRsp);
            ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
            if (cOCTVC1_RC_OK != ulResult)
            {
                fprintf(stderr, "Error: cOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_CID failed, rc = 0x%08x\n", ulResult);
                fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
                goto ErrorHandling;
            }
            g_AppCtx.hGraphic.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
        }
    }

    /*
     * Add a new text overlay
     */
    {
        /*
         * Open a the Graphic
         */
        {
            tOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_CMD GraphicOpenCmd;
            tOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_RSP GraphicOpenRsp;
            tOCTVC1_PKT_API_CMD_EXECUTE_PARMS      CmdExecuteParms;
            tOCT_UINT32                            ulResult;

            /*
             * Prepare command data.
             */
            mOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_CMD_DEF(&GraphicOpenCmd);
            GraphicOpenCmd.ulWidth           = ulPixelWidth;
            GraphicOpenCmd.ulHeight          = ulPixelHeight;
            GraphicOpenCmd.ulFileFormat      = cOCTVC1_VSPMP_VID_GRAPHIC_FILE_FORMAT_ENUM_RAW_RGB_24BITS;
            GraphicOpenCmd.ulFileSizeInBytes = ulPixelSizeInBytes;
            mOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_CMD_SWAP(&GraphicOpenCmd);

            /*
             * Execute the command.
             */
            mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
            CmdExecuteParms.pCmd           = &GraphicOpenCmd;
            CmdExecuteParms.pRsp           = &GraphicOpenRsp;
            CmdExecuteParms.ulMaxRspLength = sizeof(GraphicOpenRsp);
            ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
            if (cOCTVC1_RC_OK != ulResult)
            {
                fprintf(stderr, "Error: cOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_CID failed, rc = 0x%08x\n", ulResult);
                fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
                goto ErrorHandling;
            }

            /*
             * Swap the command response.
             */
            mOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_RSP_SWAP(&GraphicOpenRsp);

            /*
             * Save the handle of the opened video graphic object.
             */
            g_AppCtx.hGraphic = GraphicOpenRsp.hGraphic;
        }

        /*
         * Load the generated pixels in the Text Graphic
         */
        {
            tOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_CMD   GraphicWriteCmd;
            tOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_RSP   GraphicWriteRsp;
            tOCTVC1_PKT_API_CMD_EXECUTE_PARMS         CmdExecuteParms;
            tOCT_UINT32                               ulResult;
            tOCT_UINT8                              * pbyRbgPixelsItr = pbyRbgPixels;

            /*
             * Initialize the write command.
             */
            mOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_CMD_DEF(&GraphicWriteCmd);
            GraphicWriteCmd.hGraphic = g_AppCtx.hGraphic;
            mOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_CMD_SWAP(&GraphicWriteCmd);

            do
            {
                /*
                 * Copy the image data into the command.
                 */
                GraphicWriteCmd.ulWriteByteLength  = mOCT_MIN(ulPixelSizeInBytes, cOCTVC1_VSPMP_VID_MAX_GRAPHIC_DATA_BYTE_SIZE);

                memcpy(GraphicWriteCmd.abyWriteData, pbyRbgPixelsItr, GraphicWriteCmd.ulWriteByteLength);

                /*
                 * Write data to the Vocallo memory.
                 */
                GraphicWriteCmd.ulWriteByteLength = mOCTVC1_SWAP32_IF_LE(GraphicWriteCmd.ulWriteByteLength);

                mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
                CmdExecuteParms.pCmd           = &GraphicWriteCmd;
                CmdExecuteParms.pRsp           = &GraphicWriteRsp;
                CmdExecuteParms.ulMaxRspLength = sizeof(GraphicWriteRsp);
                ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
                if (cOCTVC1_RC_OK != ulResult)
                {
                    fprintf(stderr, "Error: cOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_CID failed, rc = 0x%08x\n", ulResult);
                    fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
                    goto ErrorHandling;
                }

                mOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_RSP_SWAP(&GraphicWriteRsp);

                /*
                 * Adjust the number of remaining bytes with the number of bytes that have actually been written.
                 */
                ulPixelSizeInBytes -= GraphicWriteRsp.ulNumBytesWritten;
                pbyRbgPixelsItr    += GraphicWriteRsp.ulNumBytesWritten;
            }
            while (ulPixelSizeInBytes > 0);
        }

        /*
         * Add the Text Graphic as a Mixer input
         */
        {
            tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_CMD MixerLayerModifyCmd;
            tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_CMD MixerLayerModifyRsp;
            tOCTVC1_PKT_API_CMD_EXECUTE_PARMS       CmdExecuteParms;
            tOCT_UINT32                             ulResult;

            /*
             * Prepare command data.
             */
            mOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_CMD_DEF(&MixerLayerModifyCmd);
            MixerLayerModifyCmd.hMixer                   = g_AppCtx.hVideoMixer;
            MixerLayerModifyCmd.ulLayerId                = g_AppCtx.ulTextLayerId;
            MixerLayerModifyCmd.LayerConfig.hInput       = g_AppCtx.hGraphic;
            MixerLayerModifyCmd.LayerConfig.ulDestWidth  = ulPixelWidth;
            MixerLayerModifyCmd.LayerConfig.ulDestHeight = ulPixelHeight;
            mOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_CMD_SWAP(&MixerLayerModifyCmd);

            /*
             * Execute the command.
             */
            mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
            CmdExecuteParms.pCmd           = &MixerLayerModifyCmd;
            CmdExecuteParms.pRsp           = &MixerLayerModifyRsp;
            CmdExecuteParms.ulMaxRspLength = sizeof(MixerLayerModifyRsp);
            ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx.PktApiInfo.pPktApiSess, &CmdExecuteParms);
            if (cOCTVC1_RC_OK != ulResult)
            {
                fprintf(stderr, "Error: cOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_CID failed, rc = 0x%08x\n", ulResult);
                fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
                goto ErrorHandling;
            }
        }
    }

    /*
     * Release the ImageMagick resources
     */
    OctVocImageMagickTextRendererReleaseRenderedPixels(
        &g_AppCtx.IMTextRenderingCtx,
        pbyRbgPixels);
    
    return 0;

ErrorHandling:
    /* Everthing will be Closeed in the calling function */

    return -1;
}
#endif /*cOCTVOCSAMPLES_IMAGE_MAGIK_AVAILABLE*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       main

Description:    Main program.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int main(int argc, char *argv[])
{  
    tOCT_BOOL32   bQuitApplication        = cOCT_FALSE;
#ifdef cOCTVOCSAMPLES_IMAGE_MAGIK_AVAILABLE
    char          achUserInputString[256];
#endif

    /*
     * Display application version information.
     */
    mOCT_PRINT_APP_VERSION_INFO("video_mixer",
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
     * Create the video mixing channel.
     */
    if ((0 != OpenNetworkResources()) ||
        (0 != CreateSideA()) ||
        (0 != CreateSideB()) ||
        (0 != CreateGraphic()) ||
        (0 != OpenVideoMixer()) ||
        (0 != AddForegroundLayer()) ||
        (0 != ConnectTerms()))
    {
        goto ErrorHandling;
    }

    /*
     * Wait for the user to quit the application.
     */
    printf("Ready to perform video mixing...\n\n");
    printf("Press [Enter] to quit the application\n");


#ifdef cOCTVOCSAMPLES_IMAGE_MAGIK_AVAILABLE
    /*
     * Initialize the ImageMagick librairy and create needed objects
     */
    OctVocImageMagickTextRendererInit( );
    OctVocImageMagickTextRendererCreateInstance(
        &g_AppCtx.IMTextRenderingCtx,
        cOCTVOCSAMPLES_IMAGE_MAGICK_TEXT_RENDERING_MAX_WIDTH,
        cOCTVOCSAMPLES_IMAGE_MAGICK_TEXT_RENDERING_MAX_HEIGHT,
        cOCTVOCSAMPLES_IMAGE_MAGICK_TEXT_RENDERING_FONT_SIZE,
        cOCTVOCSAMPLES_IMAGE_MAGICK_TEXT_RENDERING_FONT_STYLE,
        cOCTVOCSAMPLES_IMAGE_MAGICK_TEXT_RENDERING_FONT_WEIGHT,
        cOCTVOCSAMPLES_IMAGE_MAGICK_TEXT_RENDERING_FONT_NAME, 
        cOCTVOCSAMPLES_IMAGE_MAGICK_TEXT_RENDERING_FONT_COLOR,
        cOCTVOCSAMPLES_IMAGE_MAGICK_TEXT_RENDERING_BG_COLOR); 

    while( bQuitApplication == cOCT_FALSE )
    {
        printf("Enter text to overlay, enter an empty string to quit the application\n");
        fgets(achUserInputString, sizeof(achUserInputString), stdin);

        /* 
         * Quit if the user enters an empty string
         */ 
        if( '\n' == achUserInputString[0] )
        {
            bQuitApplication = cOCT_TRUE;
            break;
        }

        /* 
         * Update Text Overlay
         */ 
        if(0 != UpdateTextOverlay(achUserInputString))
        {
            goto ErrorHandling;
        }
    }

#else
    getchar();
#endif

    /*
     * Close the video mixing channel.
     */
    DisconnectTerms();
    CloseVideoMixer();
    CloseGraphic();
    CloseSideB();
    CloseSideA();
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


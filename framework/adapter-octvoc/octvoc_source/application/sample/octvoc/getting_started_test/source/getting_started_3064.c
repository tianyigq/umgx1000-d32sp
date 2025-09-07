/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: getting_started.c

Copyright (c) 2015 Octasic Inc. All rights reserved.
    
Description:

    This samples demonstrates how to open a TDM-to-packet voice transcoding
    channel as illustrated in the Media Gateway Getting Started guide.

    Block diagram:

           +---------+  +---------+  +------------------+
        |->|  VOC    |->|  VOC    |  | VOCALLO HOST B   |   |<->HOST
        |  |  TERM A |  |  TERM B |  | +----------------+   |    B
    TDM |  |         |  |         |  | | RTP SESSION B  |   |
     A  |  |  G.711  |  |  G.729  |  | | +--------------+   |
        |<-| (U-LAW) |<-|         |<-|-|>| RTP MEMBER B |<->|
           +---------+  +---------+  +-+-+--------------+

    |----- SIDE A ----||------------------ SIDE B -----------------|

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit OCTVOC-02.01.10-B5-PR (2015/09/03)

$Revision: 29117 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#define OCTVC1_OPT_DECLARE_DEFAULTS

unsigned char MAX_OCT_NUM=8;
#define MAX_CHANNEL 16
/***************************  INCLUDE FILES  *********************************/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>

/*建立转发关系需要用的头文件*/
#include <netinet/in.h>
#include <sys/socket.h>
#include <errno.h>
#include <arpa/inet.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <arpa/inet.h>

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



/***************************  DEFINES  ***************************************/

/*
 * Voice termination profile indexes.
 */
#define cOCTVOCSAMPLES_TERM_PROFILE_INDEX_A 0
#define cOCTVOCSAMPLES_TERM_PROFILE_INDEX_B 1

/***************************  TYPE DEFINITIONS  ******************************/

/*
 * This structure contains application configuration data.
 */
typedef struct tOCTVOCSAMPLES_APP_CFG_TAG
{
    /* Packet API's physical network interfaces for commands and responses. */
    tOCT_UINT8         abyProcessorCtrlMacAddr[6];                               /* Processor control port's MAC address. */
    tOCT_UINT8         abyVocalloCtrlMacAddr[6];                                 /* Vocallo control port's MAC address (port 0 or 1). */
    /* Side A's settings. */
    tOCT_UINT32        ulTxTsstIdA;                                              /* Tx timeslot/stream A's ID. */
    tOCT_UINT32        ulRxTsstIdA;                                              /* Rx timeslot/stream A's ID. */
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
	tOCTVC1_HANDLE              hVocTermA[MAX_CHANNEL];      /* Voice termination A's handle. (TDM)*/
    tOCTVC1_HANDLE              hVocalloHostB;  /* Vocallo host B's handle. */
	tOCTVC1_HANDLE              hVocTermB[MAX_CHANNEL];      /* Voice termination B's handle. (IP)*/
	tOCTVC1_HANDLE              hRtpSessionB[MAX_CHANNEL];   /* RTP session B's handle. */
	tOCT_UINT32                 ulRtpMemberIdB[MAX_CHANNEL]; /* RTP member B's ID. */
} tOCTVOCSAMPLES_APP_CTX, *tPOCTVOCSAMPLES_APP_CTX, **tPPOCTVOCSAMPLES_APP_CTX;

/*
* Device port information.
*/
typedef struct tOCTVOCSAMPLES_DEV_PORT_INFO_TAG
{
	tOCT_UINT8  abyPort0MacAddr[6]; /* Vocallo device's port 0 MAC address. */
	tOCT_UINT32 fIsPort0Reachable;  /* Flag: cOCT_TRUE if port 0 is reachable. */
	tOCT_UINT8  abyPort1MacAddr[6]; /* Vocallo device's port 1 MAC address. */
	tOCT_UINT32 fIsPort1Reachable;  /* Flag: cOCT_TRUE if port 1 is reachable. */
} tMY_DEV_PORT_INFO;

/***************************  GLOBAL VARIABLES  ******************************/

/*
 * Application configuration data.
 *
 * Note: The values used in this sample are provided as a guide for supplying
 *       the real values in the actual system.
 */
tOCTVOCSAMPLES_APP_CFG g_AppCfg[8] =
{
	{
		/* Packet API's physical network interfaces for commands and responses. */
		{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },                            /* Processor control port's MAC address. */
		{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },                            /* Vocallo control port's MAC address (port 0 or 1). */
		/* Side A's settings. */
		mOCTVC1_MAKE_TSST_ID(0, 8),                                        /* Tx timeslot/stream A's ID. */
		mOCTVC1_MAKE_TSST_ID(0, 8),                                        /* Rx timeslot/stream A's ID. */
		/* Side B's settings. */
		{ { cOCTVC1_IP_VERSION_ENUM_4, { 0xa9fe0164, 0, 0, 0 } }, 49152 }, /* Host B's RTP UDP address [192.168.0.100:49152]. *///169.254.1.100 eth2
		{ { cOCTVC1_IP_VERSION_ENUM_4, { 0xa9fe0164, 0, 0, 0 } }, 49153 }, /* Host B's RTCP UDP address [192.168.0.100:49153]. *///169.254.1.100 
		"host_b@octasic.com",                                              /* Host B's RTCP canonical name. */
		1,                                                                 /* Vocallo host B's Ethernet port (port 0 or 1). */
		{ cOCTVC1_IP_VERSION_ENUM_4, { 0xa9fe01c8, 0, 0, 0 } },            /* Vocallo host B's IP address [192.168.0.64]. */
		{ cOCTVC1_IP_VERSION_ENUM_4, { 0xFFFFFF00, 0, 0, 0 } },            /* Vocallo host B's network mask [255.255.255.0]. */
		49152,                                                             /* RTP member B's RTP UDP port. */
		49153,                                                             /* RTP member B's RTCP UDP port. */
		8,                                                                /* RTP member B's RTP payload type */
		cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW,                               /* RTP member B's packet encoding type */
		"rtp_member_b@octasic.com",                                        /* RTP member B's RTCP canonical name. */
    },
	{
		/* Packet API's physical network interfaces for commands and responses. */
		{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },                            /* Processor control port's MAC address. */
		{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },                            /* Vocallo control port's MAC address (port 0 or 1). */
		/* Side A's settings. */
		mOCTVC1_MAKE_TSST_ID(0, 8),                                        /* Tx timeslot/stream A's ID. */
		mOCTVC1_MAKE_TSST_ID(0, 8),                                        /* Rx timeslot/stream A's ID. */
		/* Side B's settings. */
		{ { cOCTVC1_IP_VERSION_ENUM_4, { 0xa9fe0164, 0, 0, 0 } }, 49184 }, /* Host B's RTP UDP address [192.168.0.100:49152]. *///169.254.0.2 eth2
		{ { cOCTVC1_IP_VERSION_ENUM_4, { 0xa9fe0164, 0, 0, 0 } }, 49185 }, /* Host B's RTCP UDP address [192.168.0.100:49153]. *///169.254.0.2 
		"host_b@octasic.com",                                              /* Host B's RTCP canonical name. */
		1,                                                                 /* Vocallo host B's Ethernet port (port 0 or 1). */
		{ cOCTVC1_IP_VERSION_ENUM_4, { 0xa9fe01c9, 0, 0, 0 } },            /* Vocallo host B's IP address [192.168.0.64]. */
		{ cOCTVC1_IP_VERSION_ENUM_4, { 0xFFFFFF00, 0, 0, 0 } },            /* Vocallo host B's network mask [255.255.255.0]. */
		49184,                                                             /* RTP member B's RTP UDP port. */
		49185,                                                             /* RTP member B's RTCP UDP port. */
		8,                                                                /* RTP member B's RTP payload type */
		cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW,                               /* RTP member B's packet encoding type */
		"rtp_member_b@octasic.com",                                        /* RTP member B's RTCP canonical name. */
	},
	{
		/* Packet API's physical network interfaces for commands and responses. */
		{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },                            /* Processor control port's MAC address. */
		{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },                            /* Vocallo control port's MAC address (port 0 or 1). */
		/* Side A's settings. */
		mOCTVC1_MAKE_TSST_ID(0, 8),                                        /* Tx timeslot/stream A's ID. */
		mOCTVC1_MAKE_TSST_ID(0, 8),                                        /* Rx timeslot/stream A's ID. */
		/* Side B's settings. */
		{ { cOCTVC1_IP_VERSION_ENUM_4, { 0xa9fe0164, 0, 0, 0 } }, 49216 }, /* Host B's RTP UDP address [192.168.0.100:49152]. *///169.254.0.2 eth2
		{ { cOCTVC1_IP_VERSION_ENUM_4, { 0xa9fe0164, 0, 0, 0 } }, 49217 }, /* Host B's RTCP UDP address [192.168.0.100:49153]. *///169.254.0.2 
		"host_b@octasic.com",                                              /* Host B's RTCP canonical name. */
		1,                                                                 /* Vocallo host B's Ethernet port (port 0 or 1). */
		{ cOCTVC1_IP_VERSION_ENUM_4, { 0xa9fe01ca, 0, 0, 0 } },            /* Vocallo host B's IP address [192.168.0.64]. */
		{ cOCTVC1_IP_VERSION_ENUM_4, { 0xFFFFFF00, 0, 0, 0 } },            /* Vocallo host B's network mask [255.255.255.0]. */
		49216,                                                             /* RTP member B's RTP UDP port. */
		49217,                                                             /* RTP member B's RTCP UDP port. */
		8,                                                                /* RTP member B's RTP payload type */
		cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW,                               /* RTP member B's packet encoding type */
		"rtp_member_b@octasic.com",                                        /* RTP member B's RTCP canonical name. */
	},
	{
		/* Packet API's physical network interfaces for commands and responses. */
		{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },                            /* Processor control port's MAC address. */
		{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },                            /* Vocallo control port's MAC address (port 0 or 1). */
		/* Side A's settings. */
		mOCTVC1_MAKE_TSST_ID(0, 8),                                        /* Tx timeslot/stream A's ID. */
		mOCTVC1_MAKE_TSST_ID(0, 8),                                        /* Rx timeslot/stream A's ID. */
		/* Side B's settings. */
		{ { cOCTVC1_IP_VERSION_ENUM_4, { 0xa9fe0164, 0, 0, 0 } }, 49248 }, /* Host B's RTP UDP address [192.168.0.100:49152]. *///169.254.0.2 eth2
		{ { cOCTVC1_IP_VERSION_ENUM_4, { 0xa9fe0164, 0, 0, 0 } }, 49249 }, /* Host B's RTCP UDP address [192.168.0.100:49153]. *///169.254.0.2 
		"host_b@octasic.com",                                              /* Host B's RTCP canonical name. */
		1,                                                                 /* Vocallo host B's Ethernet port (port 0 or 1). */
		{ cOCTVC1_IP_VERSION_ENUM_4, { 0xa9fe01cb, 0, 0, 0 } },            /* Vocallo host B's IP address [192.168.0.64]. */
		{ cOCTVC1_IP_VERSION_ENUM_4, { 0xFFFFFF00, 0, 0, 0 } },            /* Vocallo host B's network mask [255.255.255.0]. */
		49248,                                                             /* RTP member B's RTP UDP port. */
		49249,                                                             /* RTP member B's RTCP UDP port. */
		8,                                                                /* RTP member B's RTP payload type */
		cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW,                               /* RTP member B's packet encoding type */
		"rtp_member_b@octasic.com",                                        /* RTP member B's RTCP canonical name. */
	},
	{/* Packet API's physical network interfaces for commands and responses. */
		{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },                            /* Processor control port's MAC address. */
		{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },                            /* Vocallo control port's MAC address (port 0 or 1). */
		//    { 0x00, 0x0c, 0x90, 0x2d, 0xeb, 0x77 },                            /* Vocallo control port's MAC address (port 0 or 1). */
		//    { 0x00, 0x0c, 0x90, 0x2d, 0xeb, 0x97 },                            /* Vocallo control port's MAC address (port 0 or 1). */
		/* Side A's settings. */
		mOCTVC1_MAKE_TSST_ID(0, 8),                                        /* Tx timeslot/stream A's ID. */
		mOCTVC1_MAKE_TSST_ID(0, 8),                                        /* Rx timeslot/stream A's ID. */
		/* Side B's settings. */
		{ { cOCTVC1_IP_VERSION_ENUM_4, { 0xa9fe0164, 0, 0, 0 } }, 49280 }, /* Host B's RTP UDP address [192.168.1.102:49700]. */ //169.254.1.100 eth2
		{ { cOCTVC1_IP_VERSION_ENUM_4, { 0xa9fe0164, 0, 0, 0 } }, 49281 }, /* Host B's RTCP UDP address [192.168.1.102:49701]. *///169.254.1.100
		"host_b@octasic.com",                                              /* Host B's RTCP canonical name. */
		1,                                                                 /* Vocallo host B's Ethernet port (port 0 or 1). */
		{ cOCTVC1_IP_VERSION_ENUM_4, { 0xa9fe01cc, 0, 0, 0 } },            /* Vocallo host B's IP address [192.168.1.65]. */
		{ cOCTVC1_IP_VERSION_ENUM_4, { 0xFFFFFF00, 0, 0, 0 } },            /* Vocallo host B's network mask [255.255.255.0]. */
		49280,                                                             /* RTP member B's RTP UDP port. */
		49281,                                                             /* RTP member B's RTCP UDP port. */
		8,                                                                /* RTP member B's RTP payload type */
		cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW,                               /* RTP member B's packet encoding type */
		"rtp_member_b@octasic.com",                                        /* RTP member B's RTCP canonical name. */
	},
	{/* Packet API's physical network interfaces for commands and responses. */
		{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },                            /* Processor control port's MAC address. */
		{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },                            /* Vocallo control port's MAC address (port 0 or 1). */
		//    { 0x00, 0x0c, 0x90, 0x2d, 0xeb, 0x77 },                            /* Vocallo control port's MAC address (port 0 or 1). */
		//    { 0x00, 0x0c, 0x90, 0x2d, 0xeb, 0x97 },                            /* Vocallo control port's MAC address (port 0 or 1). */
		/* Side A's settings. */
		mOCTVC1_MAKE_TSST_ID(0, 8),                                        /* Tx timeslot/stream A's ID. */
		mOCTVC1_MAKE_TSST_ID(0, 8),                                        /* Rx timeslot/stream A's ID. */
		/* Side B's settings. */
		{ { cOCTVC1_IP_VERSION_ENUM_4, { 0xa9fe0164, 0, 0, 0 } }, 49312 }, /* Host B's RTP UDP address [192.168.1.102:49700]. */ //169.254.1.100 eth2
		{ { cOCTVC1_IP_VERSION_ENUM_4, { 0xa9fe0164, 0, 0, 0 } }, 49313 }, /* Host B's RTCP UDP address [192.168.1.102:49701]. *///169.254.1.100
		"host_b@octasic.com",                                              /* Host B's RTCP canonical name. */
		1,                                                                 /* Vocallo host B's Ethernet port (port 0 or 1). */
		{ cOCTVC1_IP_VERSION_ENUM_4, { 0xa9fe01cd, 0, 0, 0 } },            /* Vocallo host B's IP address [192.168.1.65]. */
		{ cOCTVC1_IP_VERSION_ENUM_4, { 0xFFFFFF00, 0, 0, 0 } },            /* Vocallo host B's network mask [255.255.255.0]. */
		49312,                                                             /* RTP member B's RTP UDP port. */
		49313,                                                             /* RTP member B's RTCP UDP port. */
		8,                                                                /* RTP member B's RTP payload type */
		cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW,                               /* RTP member B's packet encoding type */
		"rtp_member_b@octasic.com",                                        /* RTP member B's RTCP canonical name. */
	}, 
	{/* Packet API's physical network interfaces for commands and responses. */
		{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },                            /* Processor control port's MAC address. */
		{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },                            /* Vocallo control port's MAC address (port 0 or 1). */
		//    { 0x00, 0x0c, 0x90, 0x2d, 0xeb, 0x77 },                            /* Vocallo control port's MAC address (port 0 or 1). */
		//    { 0x00, 0x0c, 0x90, 0x2d, 0xeb, 0x97 },                            /* Vocallo control port's MAC address (port 0 or 1). */
		/* Side A's settings. */
		mOCTVC1_MAKE_TSST_ID(0, 8),                                        /* Tx timeslot/stream A's ID. */
		mOCTVC1_MAKE_TSST_ID(0, 8),                                        /* Rx timeslot/stream A's ID. */
		/* Side B's settings. */
		{ { cOCTVC1_IP_VERSION_ENUM_4, { 0xa9fe0164, 0, 0, 0 } }, 49344 }, /* Host B's RTP UDP address [192.168.1.102:49700]. */ //169.254.1.100 eth2
		{ { cOCTVC1_IP_VERSION_ENUM_4, { 0xa9fe0164, 0, 0, 0 } }, 49345 }, /* Host B's RTCP UDP address [192.168.1.102:49701]. *///169.254.1.100
		"host_b@octasic.com",                                              /* Host B's RTCP canonical name. */
		1,                                                                 /* Vocallo host B's Ethernet port (port 0 or 1). */
		{ cOCTVC1_IP_VERSION_ENUM_4, { 0xa9fe01ce, 0, 0, 0 } },            /* Vocallo host B's IP address [192.168.1.65]. */
		{ cOCTVC1_IP_VERSION_ENUM_4, { 0xFFFFFF00, 0, 0, 0 } },            /* Vocallo host B's network mask [255.255.255.0]. */
		49344,                                                             /* RTP member B's RTP UDP port. */
		49345,                                                             /* RTP member B's RTCP UDP port. */
		8,                                                                /* RTP member B's RTP payload type */
		cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW,                               /* RTP member B's packet encoding type */
		"rtp_member_b@octasic.com",                                        /* RTP member B's RTCP canonical name. */
	},
	{/* Packet API's physical network interfaces for commands and responses. */
		{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },                            /* Processor control port's MAC address. */
		{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },                            /* Vocallo control port's MAC address (port 0 or 1). */
		//    { 0x00, 0x0c, 0x90, 0x2d, 0xeb, 0x77 },                            /* Vocallo control port's MAC address (port 0 or 1). */
		//    { 0x00, 0x0c, 0x90, 0x2d, 0xeb, 0x97 },                            /* Vocallo control port's MAC address (port 0 or 1). */
		/* Side A's settings. */
		mOCTVC1_MAKE_TSST_ID(0, 8),                                        /* Tx timeslot/stream A's ID. */
		mOCTVC1_MAKE_TSST_ID(0, 8),                                        /* Rx timeslot/stream A's ID. */
		/* Side B's settings. */
		{ { cOCTVC1_IP_VERSION_ENUM_4, { 0xa9fe0164, 0, 0, 0 } }, 49376 }, /* Host B's RTP UDP address [192.168.1.102:49700]. */ //169.254.1.100 eth2
		{ { cOCTVC1_IP_VERSION_ENUM_4, { 0xa9fe0164, 0, 0, 0 } }, 49377 }, /* Host B's RTCP UDP address [192.168.1.102:49701]. *///169.254.1.100
		"host_b@octasic.com",                                              /* Host B's RTCP canonical name. */
		1,                                                                 /* Vocallo host B's Ethernet port (port 0 or 1). */
		{ cOCTVC1_IP_VERSION_ENUM_4, { 0xa9fe01cf, 0, 0, 0 } },            /* Vocallo host B's IP address [192.168.1.65]. */
		{ cOCTVC1_IP_VERSION_ENUM_4, { 0xFFFFFF00, 0, 0, 0 } },            /* Vocallo host B's network mask [255.255.255.0]. */
		49376,                                                             /* RTP member B's RTP UDP port. */
		49377,                                                             /* RTP member B's RTCP UDP port. */
		8,                                                                /* RTP member B's RTP payload type */
		cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW,                               /* RTP member B's packet encoding type */
		"rtp_member_b@octasic.com",                                        /* RTP member B's RTCP canonical name. */
	}
};

/*
 * Application context data.
 */
tOCTVOCSAMPLES_APP_CTX g_AppCtx[8];

/***************************  FUNCTION PROTOTYPES  ***************************/

static int CloseNetworkResources(void);
static int CloseSideA(void);//tdm
static int CloseSideB(void);//ip

tOCT_UINT32 MySelectLocalMacAddr(tOCT_UINT8 f_abyLocalMacAddr[6]);
tOCT_UINT32 MyOpenPktApiSession(void);
tOCT_UINT32 GetNumLocalNetworkAdapters(void);
tOCT_UINT32 InitializeMyPktApiInst(tPOCTVOCSAMPLES_PKT_API_INFO f_pPktApiInfo, const tOCT_UINT8 f_abyLocalMacAddr[6]);
tOCT_UINT32 OpenMyPktApiCnct(tPOCTVOCSAMPLES_PKT_API_INFO f_pPktApiInfo, const tOCT_UINT8 f_abyRemoteMacAddr[6]);
static tOCT_UINT32 MySelectRemoteMacAddr(void);

void InitTdm(void);
int GetOctNum();



/***************************建立转发关系-申明处*****************************/
#define SIOCSIFPFLAGS_ADDR_PORT 0x89E1 /*to ip addr and port*/
#define SIOCSIFPFLAGS_SET_START_PORT 0x89E2
#define SIOCSIFPFLAGS_GET_START_PORT 0x89E3

#define IOC_SET_START_PORT 0x89E1
#define IOC_GET_START_PORT 0x89E2
#define IOC_SET_PORTS 0x89E3
#define IOC_Get_PORTS 0x89E4
#define IOC_SET_ENABLE 0x89E5
#define IOC_SET_FWD_ENV 0x89E6
#define IOC_GET_FWD_ENV 0x89E7
#define IOC_LOCAL_CATCH 0x89E8
#define IOC_SET_RTP_AUTO_DETECT_ADDR 0x89E9
#define IOC_SET_UDPCHECKSUM 0x89EA

#define MAX_CH  128
#define MAX_PORTS MAX_CH*2


struct ioc_set_env{
	uint8_t fill_in[3];
	uint16_t send_port;
};


struct ioc_set_ports{
	uint8_t work_flag;
	uint16_t index;
	uint16_t self_port;
	uint16_t remote_port;
	uint16_t fwd_port;
	uint16_t ucc_num;
	uint16_t fwd_ucc_num;
	uint32_t fwd_ip;
	uint32_t self_ip;
	uint32_t remote_ip;
	uint32_t count;
	struct rtp_tx_buf_t *tx_buf;
};



struct ioc_start_port{
	int ucc_num;
	unsigned short port;
};



//inet_addr("ip");
struct local_remote_info{
	unsigned short remote_port;
	unsigned short local_port;
	unsigned short fwd_port;

	unsigned int fwd_ip;
	unsigned int local_ip;
	unsigned int remote_ip;
};



struct s_eth_IP_map{
	unsigned short num;
	unsigned int ip;
};

static struct s_eth_IP_map eth_IP_map[3];

int Start_RtpFwd();
/********************************************************/

/***************************  PRIVATE FUNCTIONS  *****************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OpenNetworkResources

Description:    Opens all Ethernet links (0 and 1) and Vocallo host.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OpenNetworkResources(void)
{
    tOCT_UINT32 i,j;

	for(j=0;j<MAX_OCT_NUM;j++)
	{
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
			EthLinkOpenCmd.IPv6.ulEnableFlag = cOCT_FALSE;
			mOCTVC1_NET_MSG_ETH_LINK_OPEN_CMD_SWAP(&EthLinkOpenCmd);

			/*
			 * Execute the command.
			 */
			mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			CmdExecuteParms.pCmd           = &EthLinkOpenCmd;
			CmdExecuteParms.pRsp           = &EthLinkOpenRsp;
			CmdExecuteParms.ulMaxRspLength = sizeof(EthLinkOpenRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[j].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			if (cOCTVC1_RC_OK != ulResult)
			{
				fprintf(stderr, "Error: cOCTVC1_NET_MSG_ETH_LINK_OPEN_CID failed device %d(Ethernet %u), rc = 0x%08x\n", j,i, ulResult);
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
			g_AppCtx[j].ahEthLinks[i] = EthLinkOpenRsp.hEthLink;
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
			LocalHostOpenCmd.IpAddress   = g_AppCfg[j].VocalloHostIpAddrB;
			LocalHostOpenCmd.NetworkMask = g_AppCfg[j].VocalloHostNetworkMaskB;
			LocalHostOpenCmd.hLink       = g_AppCtx[j].ahEthLinks[g_AppCfg[j].ulVocalloHostEthPortB];
			mOCTVC1_NET_MSG_LOCAL_HOST_OPEN_CMD_SWAP(&LocalHostOpenCmd);

			/*
			 * Execute the command.
			 */
			mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			CmdExecuteParms.pCmd           = &LocalHostOpenCmd;
			CmdExecuteParms.pRsp           = &LocalHostOpenRsp;
			CmdExecuteParms.ulMaxRspLength = sizeof(LocalHostOpenRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[j].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			if (cOCTVC1_RC_OK != ulResult)
			{
			   fprintf(stderr, "Error: cOCTVC1_NET_MSG_LOCAL_HOST_OPEN_CID failed device %d (Side B), rc = 0x%08x\n",j, ulResult);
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
			g_AppCtx[j].hVocalloHostB = LocalHostOpenRsp.hLocalHost;
		}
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
    tOCT_UINT32 i,j;

    /*************************************************************************\
     * Close Vocallo host B.
    \*************************************************************************/
	for (j = 0; j < MAX_OCT_NUM; j++)
	{
		if (cOCTVC1_HANDLE_INVALID != g_AppCtx[j].hVocalloHostB.aulHandle[0])
		{
			tOCTVC1_NET_MSG_LOCAL_HOST_CLOSE_CMD LocalHostCloseCmd;
			tOCTVC1_NET_MSG_LOCAL_HOST_CLOSE_RSP LocalHostCloseRsp;
			tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
			tOCT_UINT32                          ulResult;

			/*
			 * Prepare command data.
			 */
			mOCTVC1_NET_MSG_LOCAL_HOST_CLOSE_CMD_DEF(&LocalHostCloseCmd);
			LocalHostCloseCmd.hLocalHost = g_AppCtx[j].hVocalloHostB;
			mOCTVC1_NET_MSG_LOCAL_HOST_CLOSE_CMD_SWAP(&LocalHostCloseCmd);

			/*
			 * Execute the command.
			 */
			mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			CmdExecuteParms.pCmd = &LocalHostCloseCmd;
			CmdExecuteParms.pRsp = &LocalHostCloseRsp;
			CmdExecuteParms.ulMaxRspLength = sizeof(LocalHostCloseRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[j].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			if (cOCTVC1_RC_OK != ulResult)
			{
				fprintf(stderr, "Error: cOCTVC1_NET_MSG_LOCAL_HOST_CLOSE_CID failed (Side B), rc = 0x%08x\n", ulResult);
				fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
				goto ErrorHandling;
			}
			g_AppCtx[j].hVocalloHostB.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
		}

		/*************************************************************************\
		 * Close Ethernet links.
		 \*************************************************************************/

		for (i = 0; i < 2; i++)
		{
			if (cOCTVC1_HANDLE_INVALID != g_AppCtx[j].ahEthLinks[i].aulHandle[0])
			{
				tOCTVC1_NET_MSG_ETH_LINK_CLOSE_CMD EthLinkCloseCmd;
				tOCTVC1_NET_MSG_ETH_LINK_CLOSE_RSP EthLinkCloseRsp;
				tOCTVC1_PKT_API_CMD_EXECUTE_PARMS  CmdExecuteParms;
				tOCT_UINT32                        ulResult;

				/*
				 * Prepare command data.
				 */
				mOCTVC1_NET_MSG_ETH_LINK_CLOSE_CMD_DEF(&EthLinkCloseCmd);
				EthLinkCloseCmd.hEthLink = g_AppCtx[j].ahEthLinks[i];
				mOCTVC1_NET_MSG_ETH_LINK_CLOSE_CMD_SWAP(&EthLinkCloseCmd);

				/*
				 * Execute the command.
				 */
				mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
				CmdExecuteParms.pCmd = &EthLinkCloseCmd;
				CmdExecuteParms.pRsp = &EthLinkCloseRsp;
				CmdExecuteParms.ulMaxRspLength = sizeof(EthLinkCloseRsp);
				ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[j].PktApiInfo.pPktApiSess, &CmdExecuteParms);
				if (cOCTVC1_RC_OK != ulResult)
				{
					fprintf(stderr, "Error: cOCTVC1_NET_MSG_ETH_LINK_CLOSE_CID failed (Ethernet %u), rc = 0x%08x\n", i, ulResult);
					fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
					goto ErrorHandling;
				}
				g_AppCtx[j].ahEthLinks[i].aulHandle[0] = cOCTVC1_HANDLE_INVALID;
			}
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
	unsigned short i, j, temp;
    /*************************************************************************\
     * Set the media-coder parameters of the voice termination profile A.
    \*************************************************************************/
	for (i = 0; i<MAX_OCT_NUM; i++)
    {
        tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD ModuleModifyProfileMcCmd;
        tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_RSP ModuleModifyProfileMcRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
        tOCT_UINT32                                        ulResult;

        /*
         * Prepare command data.
         */
        mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD_DEF(&ModuleModifyProfileMcCmd);
        ModuleModifyProfileMcCmd.ulProfileIndex       = cOCTVOCSAMPLES_TERM_PROFILE_INDEX_A;
        ModuleModifyProfileMcCmd.ulRestoreDefaultFlag = cOCT_TRUE;
		ModuleModifyProfileMcCmd.McProfile.ulPcmLaw = cOCTVC1_VSPMP_VOC_PCM_ENUM_LAW_A;
		ModuleModifyProfileMcCmd.McProfile.ulTxToneModeMask = cOCTVC1_VSPMP_VOC_TONE_MODE_MASK_INBAND;
		ModuleModifyProfileMcCmd.McProfile.ulTxToneRegenOffTimeMs = 80;
		ModuleModifyProfileMcCmd.McProfile.ulTxToneRegenOnTimeMs = 120;

        mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD_SWAP(&ModuleModifyProfileMcCmd);

        /*
         * Execute the command.
         */
        mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
        CmdExecuteParms.pCmd           = &ModuleModifyProfileMcCmd;
        CmdExecuteParms.pRsp           = &ModuleModifyProfileMcRsp;
        CmdExecuteParms.ulMaxRspLength = sizeof(ModuleModifyProfileMcRsp);
        ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[i].PktApiInfo.pPktApiSess, &CmdExecuteParms);
        if (cOCTVC1_RC_OK != ulResult)
        {            
            fprintf(stderr, "Error: cOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CID failed (Side A), rc = 0x%08x\n", ulResult);
            fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
            goto ErrorHandling;
        }
    }

    /*************************************************************************\
     * Open voice termination A.
    \*************************************************************************/
	for (j = 0; j < MAX_OCT_NUM; j++)
	{
		for (i = 0; i < MAX_CHANNEL; i++)
		{
			tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD TermOpenCmd;
			tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_RSP TermOpenRsp;
			tOCTVC1_PKT_API_CMD_EXECUTE_PARMS   CmdExecuteParms;
			tOCT_UINT32                         ulResult;


			/*
			* Prepare command data.
			*/
			mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD_DEF(&TermOpenCmd);
			TermOpenCmd.ulProfileIndex = cOCTVOCSAMPLES_TERM_PROFILE_INDEX_A;
			TermOpenCmd.ulOperState = cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_VOICE;
			TermOpenCmd.ulRxExpectedVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64;
			TermOpenCmd.ulTxVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64;
			TermOpenCmd.aulAllowedVocoders[mOCTVC1_GET_VOCMASK_INDEX(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64)] |= mOCTVC1_GET_VOCMASK_BIT(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64);

			//TermOpenCmd.ulTxTsstId = g_AppCfg.ulTxTsstIdA;
			//TermOpenCmd.ulRxTsstId = g_AppCfg.ulRxTsstIdA;
			if (i<8)
			{
				temp = i + 4;
				if (temp >= 64)
					temp += 4;
				TermOpenCmd.ulTxTsstId = mOCTVC1_MAKE_TSST_ID(0, temp);
				//TermOpenCmd.ulRxTsstId              = mOCTVC1_MAKE_TSST_ID(0,i+4);
				TermOpenCmd.ulRxTsstId = mOCTVC1_MAKE_TSST_ID(0, temp);
			}
			else
			{
				temp = i + 4 - 8;
				if (temp >= 64)
					temp += 4;
				TermOpenCmd.ulTxTsstId = mOCTVC1_MAKE_TSST_ID(1, temp);
				//TermOpenCmd.ulRxTsstId              = mOCTVC1_MAKE_TSST_ID(0,i+4);
				TermOpenCmd.ulRxTsstId = mOCTVC1_MAKE_TSST_ID(1, temp);
			}

			mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD_SWAP(&TermOpenCmd);

			/*
			 * Execute the command.
			 */
			mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			CmdExecuteParms.pCmd = &TermOpenCmd;
			CmdExecuteParms.pRsp = &TermOpenRsp;
			CmdExecuteParms.ulMaxRspLength = sizeof(TermOpenRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[j].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			if (cOCTVC1_RC_OK != ulResult)
			{
				fprintf(stderr, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CID failed (Side A), rc = 0x%08x\n", ulResult);
				fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
				goto ErrorHandling;
			}

			/*
			 * Swap the command response.
			 */
			mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_RSP_SWAP(&TermOpenRsp);

			/*
			 * Save the handle of the opened voice termination.
			 */
			g_AppCtx[j].hVocTermA[i] = TermOpenRsp.hTerm;
		}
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
	tOCT_UINT32 i, j;

	
    /*************************************************************************\
     * Close voice termination A.
    \*************************************************************************/
	for (j = 0; j < MAX_OCT_NUM; j++)
	{
		for (i = 0; i < MAX_CHANNEL; i++)
		{
			if (cOCTVC1_HANDLE_INVALID != g_AppCtx[j].hVocTermA[i].aulHandle[0])
			{
				tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD TermCloseCmd;
				tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_RSP TermCloseRsp;
				tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
				tOCT_UINT32                          ulResult;

				/*
				* Prepare command data.
				*/
				mOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD_DEF(&TermCloseCmd);
				TermCloseCmd.hTerm = g_AppCtx[j].hVocTermA[i];
				mOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD_SWAP(&TermCloseCmd);

				/*
				* Execute the command.
				*/
				mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
				CmdExecuteParms.pCmd = &TermCloseCmd;
				CmdExecuteParms.pRsp = &TermCloseRsp;
				CmdExecuteParms.ulMaxRspLength = sizeof(TermCloseRsp);
				ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[j].PktApiInfo.pPktApiSess, &CmdExecuteParms);
				if (cOCTVC1_RC_OK != ulResult)
				{
					fprintf(stderr, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CID failed (Side A), rc = 0x%08x\n", ulResult);
					fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
					goto ErrorHandling;
				}
				g_AppCtx[j].hVocTermA[i].aulHandle[0] = cOCTVC1_HANDLE_INVALID;
			}
		}
	}
   

    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       CreateSideB

Description:

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int CreateSideB(void)
{
	unsigned short i, j;
    /*************************************************************************\
     * Set the media-coder parameters of the voice termination profile B.
    \*************************************************************************/
	for (i = 0; i<MAX_OCT_NUM; i++)
    {
        tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD ModuleModifyProfileMcCmd;
        tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_RSP ModuleModifyProfileMcRsp;
        tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
        tOCT_UINT32                                        ulResult;

		/*
		* Prepare command data.
		*/
		mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD_DEF(&ModuleModifyProfileMcCmd);
		ModuleModifyProfileMcCmd.ulProfileIndex = cOCTVOCSAMPLES_TERM_PROFILE_INDEX_B;
		ModuleModifyProfileMcCmd.ulRestoreDefaultFlag = cOCT_TRUE;
		ModuleModifyProfileMcCmd.McProfile.ulPcmLaw = cOCTVC1_VSPMP_VOC_PCM_ENUM_LAW_A;
		ModuleModifyProfileMcCmd.McProfile.ulTxToneModeMask = cOCTVC1_VSPMP_VOC_TONE_MODE_MASK_INBAND;
		ModuleModifyProfileMcCmd.McProfile.ulTxToneRegenOffTimeMs = 80;
		ModuleModifyProfileMcCmd.McProfile.ulTxToneRegenOnTimeMs = 120;
		mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD_SWAP(&ModuleModifyProfileMcCmd);

		/*
		* Execute the command.
		*/
		mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
		CmdExecuteParms.pCmd = &ModuleModifyProfileMcCmd;
		CmdExecuteParms.pRsp = &ModuleModifyProfileMcRsp;
		CmdExecuteParms.ulMaxRspLength = sizeof(ModuleModifyProfileMcRsp);
		ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[i].PktApiInfo.pPktApiSess, &CmdExecuteParms);
		if (cOCTVC1_RC_OK != ulResult)
		{
			fprintf(stderr, "Error: cOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CID failed (Side B), rc = 0x%08x\n", ulResult);
			fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
			goto ErrorHandling;
		}
    }

    /*************************************************************************\
     * Open voice termination B.
    \*************************************************************************/
	for (j = 0; j < MAX_OCT_NUM; j++)
	{
		for (i = 0; i < MAX_CHANNEL; i++)
		{
			tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD TermOpenCmd;
			tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_RSP TermOpenRsp;
			tOCTVC1_PKT_API_CMD_EXECUTE_PARMS   CmdExecuteParms;
			tOCT_UINT32                         ulResult;

			/*
			* Prepare command data.
			*/
			mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD_DEF(&TermOpenCmd);
			TermOpenCmd.ulProfileIndex = cOCTVOCSAMPLES_TERM_PROFILE_INDEX_B;
			TermOpenCmd.ulOperState = cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_VOICE;
			TermOpenCmd.ulRxExpectedVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64;
			TermOpenCmd.ulTxVocoderType = cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64;
			TermOpenCmd.aulAllowedVocoders[mOCTVC1_GET_VOCMASK_INDEX(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64)]
				|= mOCTVC1_GET_VOCMASK_BIT(cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64);
			mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD_SWAP(&TermOpenCmd);


			/*
			* Execute the command.
			*/
			mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			CmdExecuteParms.pCmd = &TermOpenCmd;
			CmdExecuteParms.pRsp = &TermOpenRsp;
			CmdExecuteParms.ulMaxRspLength = sizeof(TermOpenRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[j].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			if (cOCTVC1_RC_OK != ulResult)
			{
				fprintf(stderr, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CID failed (Side B), rc = 0x%08x\n", ulResult);
				fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
				goto ErrorHandling;
			}

			/*
			* Swap the command response.
			*/
			mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_RSP_SWAP(&TermOpenRsp);

			/*
			* Save the handle of the opened voice termination.
			*/
			g_AppCtx[j].hVocTermB[i] = TermOpenRsp.hTerm;

#if 1
			/*************************************************************************\
			* This command modifies the Media-coder parameters of the specified  Voice Termination.
			\*************************************************************************/
			{
				tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_CMD TermModifyMcCmd;
				tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_RSP TermModifyMcRsp;
				tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
				tOCT_UINT32                          ulResult;

				/*
				* Prepare command data.
				*/
				mOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_CMD_DEF(&TermModifyMcCmd);
				TermModifyMcCmd.hTerm = g_AppCtx[j].hVocTermB[i];
				TermModifyMcCmd.ulMcProfileModifiedFlag = cOCT_TRUE;
				TermModifyMcCmd.McProfile.ulRxJitterInitialDelay = 2000;
				TermModifyMcCmd.McProfile.ulRxJitterUnderrunLead = 2000;
				TermModifyMcCmd.McProfile.ulRxJitterOverrunLead = 2000;

				mOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_CMD_SWAP(&TermModifyMcCmd);

				/*
				* Execute the command.
				*/
				mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
				CmdExecuteParms.pCmd = &TermModifyMcCmd;
				CmdExecuteParms.pRsp = &TermModifyMcRsp;
				CmdExecuteParms.ulMaxRspLength = sizeof(TermModifyMcRsp);
				ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[j].PktApiInfo.pPktApiSess, &CmdExecuteParms);
				if (cOCTVC1_RC_OK != ulResult)
				{
					fprintf(stderr, "Error: tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_CMD failed Device %d (Channel %d), rc = 0x%08x\n", j, i, ulResult);
					fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
					goto ErrorHandling;
				}

				/*
				* Swap the command response.
				*/

				/*
				* Save the handle of the opened RTP session.
				*/
			}
#endif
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
				RtpSessionOpenCmd.hLocalHost = g_AppCtx[j].hVocalloHostB;
				RtpSessionOpenCmd.ulRtcpEnableFlag = cOCT_FALSE;
				mOCTVC1_NET_MSG_RTP_SESSION_OPEN_CMD_SWAP(&RtpSessionOpenCmd);

				/*
				* Execute the command.
				*/
				mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
				CmdExecuteParms.pCmd = &RtpSessionOpenCmd;
				CmdExecuteParms.pRsp = &RtpSessionOpenRsp;
				CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionOpenRsp);
				ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[j].PktApiInfo.pPktApiSess, &CmdExecuteParms);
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
				g_AppCtx[j].hRtpSessionB[i] = RtpSessionOpenRsp.hRtpSession;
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
				RtpSessionActivateMemberCmd.hRtpSession = g_AppCtx[j].hRtpSessionB[i];
				RtpSessionActivateMemberCmd.hTerm = g_AppCtx[j].hVocTermB[i];
				RtpSessionActivateMemberCmd.ulRxPktFilter = cOCTVC1_NET_RX_PKT_FILTER_ENUM_NONE;
				RtpSessionActivateMemberCmd.ulLocalUdpPortRtp = g_AppCfg[j].ulRtpMemberRtpUdpPortB + 2 * i;
				RtpSessionActivateMemberCmd.ulLocalUdpPortRtcp = g_AppCfg[j].ulRtpMemberRtcpUdpPortB + 2 * i;
				RtpSessionActivateMemberCmd.ulLocalCnameLength = strlen(g_AppCfg[j].szRtpMemberRtcpCnameB);
				strncpy((char *)RtpSessionActivateMemberCmd.achLocalCname, g_AppCfg[j].szRtpMemberRtcpCnameB, cOCTVC1_NET_MAX_CNAME_LENGTH);
	           g_AppCfg[j].HostRtpUdpAddressB.ulUdpPort=g_AppCfg[j].ulRtpMemberRtpUdpPortB+i*2;
     		   g_AppCfg[j].HostRtcpUdpAddressB.ulUdpPort=g_AppCfg[j].ulRtpMemberRtcpUdpPortB+i*2;
				RtpSessionActivateMemberCmd.RemoteUdpAddressRtp = g_AppCfg[j].HostRtpUdpAddressB;
				RtpSessionActivateMemberCmd.RemoteUdpAddressRtcp = g_AppCfg[j].HostRtcpUdpAddressB;
				RtpSessionActivateMemberCmd.ulRemoteCnameLength = strlen(g_AppCfg[j].szHostRtcpCnameB);
				strncpy((char *)RtpSessionActivateMemberCmd.achRemoteCname, g_AppCfg[j].szHostRtcpCnameB, cOCTVC1_NET_MAX_CNAME_LENGTH);
				RtpSessionActivateMemberCmd.ulNumProfEntry = 1;
				RtpSessionActivateMemberCmd.aRtpProfEntry[0].ulPktEncodingType = g_AppCfg[j].ulPktEncodingTypeB;
				RtpSessionActivateMemberCmd.aRtpProfEntry[0].ulRtpPayloadType = g_AppCfg[j].ulRtpPayloadTypeB;
				mOCTVC1_NET_MSG_RTP_SESSION_ACTIVATE_MEMBER_CMD_SWAP(&RtpSessionActivateMemberCmd);


				/*
				* Execute the command.
				*/
				mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
				CmdExecuteParms.pCmd = &RtpSessionActivateMemberCmd;
				CmdExecuteParms.pRsp = &RtpSessionActivateMemberRsp;
				CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionActivateMemberRsp);
				ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[j].PktApiInfo.pPktApiSess, &CmdExecuteParms);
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
				g_AppCtx[j].ulRtpMemberIdB[i] = RtpSessionActivateMemberRsp.ulLocalMemberId;
			}
		}		
	}

    return 0;

ErrorHandling:
    CloseSideB();
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       CloseSideB

Description:

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int CloseSideB(void)
{
	unsigned short i, j;
    /*************************************************************************\
     * Deactivate RTP member B.
    \*************************************************************************/
	for (j = 0; j < MAX_OCT_NUM; j++)
	{
		for (i = 0; i < MAX_CHANNEL; i++)
		{
			if (cOCTVC1_HANDLE_INVALID != g_AppCtx[j].hRtpSessionB[i].aulHandle[0])
			{
				tOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CMD RtpSessionDeactivateMemberCmd;
				tOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_RSP RtpSessionDeactivateMemberRsp;
				tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                 CmdExecuteParms;
				tOCT_UINT32                                       ulResult;

				/*
				* Prepare command data.
				*/
				mOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CMD_DEF(&RtpSessionDeactivateMemberCmd);
				RtpSessionDeactivateMemberCmd.hRtpSession = g_AppCtx[j].hRtpSessionB[i];
				RtpSessionDeactivateMemberCmd.ulLocalMemberId = g_AppCtx[j].ulRtpMemberIdB[i];
				mOCTVC1_NET_MSG_RTP_SESSION_DEACTIVATE_MEMBER_CMD_SWAP(&RtpSessionDeactivateMemberCmd);

				/*
				* Execute the command.
				*/
				mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
				CmdExecuteParms.pCmd = &RtpSessionDeactivateMemberCmd;
				CmdExecuteParms.pRsp = &RtpSessionDeactivateMemberRsp;
				CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionDeactivateMemberRsp);
				ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[j].PktApiInfo.pPktApiSess, &CmdExecuteParms);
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

			if (cOCTVC1_HANDLE_INVALID != g_AppCtx[j].hRtpSessionB[i].aulHandle[0])
			{
				tOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CMD RtpSessionCloseCmd;
				tOCTVC1_NET_MSG_RTP_SESSION_CLOSE_RSP RtpSessionCloseRsp;
				tOCTVC1_PKT_API_CMD_EXECUTE_PARMS     CmdExecuteParms;
				tOCT_UINT32                           ulResult;

				/*
				* Prepare command data.
				*/
				mOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CMD_DEF(&RtpSessionCloseCmd);
				RtpSessionCloseCmd.hRtpSession = g_AppCtx[j].hRtpSessionB[i];
				mOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CMD_SWAP(&RtpSessionCloseCmd);

				/*
				* Execute the command.
				*/
				mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
				CmdExecuteParms.pCmd = &RtpSessionCloseCmd;
				CmdExecuteParms.pRsp = &RtpSessionCloseRsp;
				CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionCloseRsp);
				ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[j].PktApiInfo.pPktApiSess, &CmdExecuteParms);
				if (cOCTVC1_RC_OK != ulResult)
				{
					fprintf(stderr, "Error: cOCTVC1_NET_MSG_RTP_SESSION_CLOSE_CID failed (Side B), rc = 0x%08x\n", ulResult);
					fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
					goto ErrorHandling;
				}
				g_AppCtx[j].hRtpSessionB[i].aulHandle[0] = cOCTVC1_HANDLE_INVALID;
			}

			/*************************************************************************\
			* Close voice termination B.
			\*************************************************************************/

			if (cOCTVC1_HANDLE_INVALID != g_AppCtx[j].hVocTermB[i].aulHandle[0])
			{
				tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD TermCloseCmd;
				tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_RSP TermCloseRsp;
				tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
				tOCT_UINT32                          ulResult;

				/*
				* Prepare command data.
				*/
				mOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD_DEF(&TermCloseCmd);
				TermCloseCmd.hTerm = g_AppCtx[j].hVocTermB[i];
				mOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD_SWAP(&TermCloseCmd);

				/*
				* Execute the command.
				*/
				mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
				CmdExecuteParms.pCmd = &TermCloseCmd;
				CmdExecuteParms.pRsp = &TermCloseRsp;
				CmdExecuteParms.ulMaxRspLength = sizeof(TermCloseRsp);
				ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[j].PktApiInfo.pPktApiSess, &CmdExecuteParms);
				if (cOCTVC1_RC_OK != ulResult)
				{
					fprintf(stderr, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CID failed (Side B), rc = 0x%08x\n", ulResult);
					fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
					goto ErrorHandling;
				}
				g_AppCtx[j].hVocTermB[i].aulHandle[0] = cOCTVC1_HANDLE_INVALID;
			}
		}
	}
    
    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       ConnectTerms

Description:    Connects the two voice terminations (A and B).

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int ConnectTerms(void)
{
	unsigned short i, j;
    tOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CMD TermConnectCmd;
    tOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_RSP TermConnectRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS      CmdExecuteParms;
    tOCT_UINT32                            ulResult;

	for (j = 0; j<MAX_OCT_NUM; j++)
	{
		for (i = 0; i<MAX_CHANNEL; i++)
		{
			/*
			* Prepare command data.
			*/
			mOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CMD_DEF(&TermConnectCmd);
			TermConnectCmd.hTermFirst = g_AppCtx[j].hVocTermA[i];
			TermConnectCmd.hTermSecond = g_AppCtx[j].hVocTermB[i];
			mOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CMD_SWAP(&TermConnectCmd);

			/*
			* Execute the command.
			*/
			mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			CmdExecuteParms.pCmd = &TermConnectCmd;
			CmdExecuteParms.pRsp = &TermConnectRsp;
			CmdExecuteParms.ulMaxRspLength = sizeof(TermConnectRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[j].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			if (cOCTVC1_RC_OK != ulResult)
			{
				fprintf(stderr, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CID failed, rc = 0x%08x\n", ulResult);
				fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
				goto ErrorHandling;
			}

		}
	}

   
    return 0;

ErrorHandling:
    return -1;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       DisconnectTerms

Description:    Disconnects both voice terminations (A and B).

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int DisconnectTerms(void)
{
	unsigned short i, j;
	for (j = 0; j < MAX_OCT_NUM; j++)
	{
		for (i = 0; i < MAX_CHANNEL; i++)
		{
			if (cOCTVC1_HANDLE_INVALID != g_AppCtx[j].hVocTermA[i].aulHandle[0])
			{
				tOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CMD TermDisconnectCmd;
				tOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_RSP TermDisconnectRsp;
				tOCTVC1_PKT_API_CMD_EXECUTE_PARMS         CmdExecuteParms;
				tOCT_UINT32                               ulResult;

				/*
				* Prepare command data.
				*/
				mOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CMD_DEF(&TermDisconnectCmd);
				TermDisconnectCmd.hTerm = g_AppCtx[j].hVocTermA[i];
				mOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CMD_SWAP(&TermDisconnectCmd);

				/*
				* Execute the command.
				*/
				mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
				CmdExecuteParms.pCmd = &TermDisconnectCmd;
				CmdExecuteParms.pRsp = &TermDisconnectRsp;
				CmdExecuteParms.ulMaxRspLength = sizeof(TermDisconnectRsp);
				ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[j].PktApiInfo.pPktApiSess, &CmdExecuteParms);
				if (cOCTVC1_RC_OK != ulResult)
				{
					fprintf(stderr, "Error: cOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CID failed, rc = 0x%08x\n", ulResult);
					fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
					goto ErrorHandling;
				}
			}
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
	tOCT_UINT32 i, j;

    /*
     * Initialize all handles to invalid.
     */
	for (i = 0; i < MAX_OCT_NUM; i++)
	{
		g_AppCtx[i].ahEthLinks[0].aulHandle[0] = cOCTVC1_HANDLE_INVALID;
		g_AppCtx[i].ahEthLinks[1].aulHandle[0] = cOCTVC1_HANDLE_INVALID;
		g_AppCtx[i].hVocalloHostB.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
		for (j = 0; j < MAX_CHANNEL; j++)
		{
			g_AppCtx[i].hVocTermA[j].aulHandle[0] = cOCTVC1_HANDLE_INVALID;
			g_AppCtx[i].hVocTermB[j].aulHandle[0] = cOCTVC1_HANDLE_INVALID;
			g_AppCtx[i].hRtpSessionB[j].aulHandle[0] = cOCTVC1_HANDLE_INVALID;
		}
	}

	

    /*
     * Open a transport packet API session.
     */
	ulResult = MyOpenPktApiSession();
    if (cOCTVC1_RC_OK != ulResult)
    {
        fprintf(stderr, "Error: MyOpenPktApiSession() failed, rc = 0x%08x\n", ulResult);
        fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
        goto ErrorHandling;
    }

    /*
     * Update Ethernet port number to the port we are connected to.
     */
	for (i = 0; i < MAX_OCT_NUM; i++)
	{
		printf("Connected to port %u of Vocallo device %d\n", g_AppCtx[i].PktApiInfo.ulPktApiCnctPortIdx,i);
		if (g_AppCfg[i].ulVocalloHostEthPortB != g_AppCtx[i].PktApiInfo.ulPktApiCnctPortIdx)
		{
			printf("Updating Vocallo host Ethernet port configuration to %u\n\n", g_AppCtx[i].PktApiInfo.ulPktApiCnctPortIdx);
			g_AppCfg[i].ulVocalloHostEthPortB = g_AppCtx[i].PktApiInfo.ulPktApiCnctPortIdx;
		}
		else
			printf("\n");

		/*
		* Print the version of Vocallo in use on the device.
		*/
		ulResult = OctVocSamplesPrintModuleVersionInfo(g_AppCtx[i].PktApiInfo.pPktApiSess);
		if (cOCTVC1_RC_OK != ulResult)
		{
			fprintf(stderr, "Error: OctVocSamplesPrintModuleVersionInfo() failed, rc = 0x%08x\n", ulResult);
			fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
			return -1;
		}

		/*
		* Print the info for the device.
		*/
		ulResult = OctVocSamplesPrintDeviceInfo(g_AppCtx[i].PktApiInfo.pPktApiSess);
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
			CmdExecuteParms.pCmd = &ModuleCleanupApiResourceCmd;
			CmdExecuteParms.pRsp = &ModuleCleanupApiResourceRsp;
			CmdExecuteParms.ulMaxRspLength = sizeof(ModuleCleanupApiResourceRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[i].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			if (cOCTVC1_RC_OK != ulResult)
			{
				fprintf(stderr, "Error: cOCTVC1_MAIN_MSG_MODULE_CLEANUP_API_RESOURCE_CID failed, rc = 0x%08x\n", ulResult);
				fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
				goto ErrorHandling;
			}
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
    tOCT_UINT32 ulResult,i;

    /*
     * Close the packet API session.
     */
	for (i = 0; i < MAX_OCT_NUM; i++)
	{
		ulResult = OctVocSamplesClosePktApiSession(&g_AppCtx[i].PktApiInfo);
		if (cOCTVC1_RC_OK != ulResult)
		{
			fprintf(stderr, "Error: OctVocSamplesClosePktApiSession() failed, rc = 0x%08x\n", ulResult);
			fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
		}
	}
   
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       main

Description:    Main program.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int main(int argc, char *argv[])
{  

	int wdt_fd;
	int nfd = 0;
	int octnum = 0;
	//关闭看门狗
	wdt_fd = open("/dev/watchdog", O_RDWR);
	if (wdt_fd == -1)
	{
		printf("error,open %s\n", "/dev/watchdog");
	}
	write(wdt_fd, "V", 1);
	close(wdt_fd);


	/*
	cp OCT 固件
	*/
	/*printf("begin test oct ")
	while (1)
	{
		octnum = GetOctNum();
		if (octnum == 8)
			break;
		sleep(3);
	}*/

/*	nfd = open("/tftpboot/opendhcp.ini", O_RDWR);
	if (nfd == -1)
	{
		system("mkdir /tftpboot");
		system("cp octvocmgw.img /tftpboot/");
		system("cp opendhcp.ini /tftpboot/");
		system("cp opendhcpd /tftpboot/");
		system("killall -9 opendhcpd");
		printf("start dhcp........\n");
		system("chmod +x /tftpboot/opendhcpd");
		system("./tftpboot/opendhcpd");
		while (1)
		{
			octnum = GetOctNum();
			if (octnum == 8)
				break;
			sleep(3);
		}
		printf("start dhcp finish\n");
	}*/
    /*
     * Display application version information.
     */
    mOCT_PRINT_APP_VERSION_INFO("getting_started",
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

	InitTdm();
    /*
     * Create the TDM-to-packet voice transcoding channel.
     */
    if ((0 != OpenNetworkResources()) ||
        (0 != CreateSideA()) ||
        (0 != CreateSideB()) ||
        (0 != ConnectTerms()))
    {
        goto ErrorHandling;
    }

    /*
     * Wait for the user to quit the application.
     */

	char szMacAddr[18];
	int i = 0;
	for (i = 0; i < MAX_OCT_NUM; i++)
	{
		memset(szMacAddr, 0, 18);
		OctVocSamplesMacAddr2Str(szMacAddr, g_AppCfg[i].abyVocalloCtrlMacAddr);
		printf("device %d mac: %s,ip is %d.%d.%d.%d\n", i, szMacAddr, (unsigned char)(g_AppCfg[i].VocalloHostIpAddrB.aulIpAddress[0] >> 24),
			(unsigned char)((g_AppCfg[i].VocalloHostIpAddrB.aulIpAddress[0] >> 16) % 0x100),
			(unsigned char)((g_AppCfg[i].VocalloHostIpAddrB.aulIpAddress[0] >> 8) % 0x100),
			(unsigned char)((g_AppCfg[i].VocalloHostIpAddrB.aulIpAddress[0]) % 0x100));
		//printf("i=%d,ip=%x\n", i, ntohl(g_AppCfg[i].VocalloHostIpAddrB.aulIpAddress[0]));
	}
	
	
	Start_RtpFwd();

   // printf("Ready to perform TDM-to-packet voice transcoding...\n\n");
	printf("Press [Enter] to quit the application\n");
	getchar();
    /*
     * Close the TDM-to-packet voice transcoding channel.
     */
    DisconnectTerms();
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

tOCT_UINT32 MyOpenPktApiSession(void)
{
	tOCTVC1_PKT_API_SESS_OPEN_PARMS SessOpenParms;
	tOCT_UINT32                     ulResult;
	tOCT_UINT8                      f_abyLocalMacAddr[6];
	tOCT_UINT32                     i;

	/*
	* select a local MAC address.
	*/
	ulResult = MySelectLocalMacAddr(f_abyLocalMacAddr);
	if (cOCTVC1_RC_OK != ulResult)
	{
		goto ErrorHandling;
	}

	for (i = 0; i < MAX_OCT_NUM; i++)
	{
		memcpy(g_AppCfg[i].abyProcessorCtrlMacAddr, f_abyLocalMacAddr, 6);

		/*
		* Initialize a packet API instance on the specified local MAC address.
		*/
		//printf("***%d*************%x:%x:%x:%x:%x:%x\n", i, f_abyLocalMacAddr[0], f_abyLocalMacAddr[1], f_abyLocalMacAddr[2], f_abyLocalMacAddr[3], f_abyLocalMacAddr[4], f_abyLocalMacAddr[5]);
		ulResult = InitializeMyPktApiInst(&g_AppCtx[i].PktApiInfo, g_AppCfg[i].abyProcessorCtrlMacAddr);
		if (cOCTVC1_RC_OK != ulResult)
		{
			goto ErrorHandling;
		}
	}

	/*
	* select a remote MAC address.
	*/
	ulResult = MySelectRemoteMacAddr();
	if (cOCTVC1_RC_OK != ulResult)
	{
		goto ErrorHandling;
	}

	for (i = 0; i < MAX_OCT_NUM; i++)
	{
		/*
		* Open a connection between the transport packet API instance and the Vocallo device.
		*/

		ulResult = OpenMyPktApiCnct(&g_AppCtx[i].PktApiInfo, g_AppCfg[i].abyVocalloCtrlMacAddr);
		if (cOCTVC1_RC_OK != ulResult)
		{
			goto ErrorHandling;
		}
		/*
		* Open a packet API session to communicate with the MGW process running on Vocallo.
		*/
		mOCTVC1_PKT_API_SESS_OPEN_PARMS_DEF(&SessOpenParms);
		SessOpenParms.ulControlProcessFifoId = cOCTVC1_FIFO_ID_MGW_CONTROL;

		ulResult = OctVc1PktApiSessOpen(g_AppCtx[i].PktApiInfo.pPktApiCnct, &SessOpenParms);
		if (cOCTVC1_RC_OK != ulResult)
		{
			goto ErrorHandling;
		}
		g_AppCtx[i].PktApiInfo.pPktApiSess = SessOpenParms.pSession;
	}
	return cOCTVC1_RC_OK;

	

ErrorHandling:
	for (i = 0; i<MAX_OCT_NUM; i++)
	{
		OctVocSamplesClosePktApiSession(&g_AppCtx[i].PktApiInfo);
	}
	return ulResult;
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

			OctVocSamplesMacAddr2Str(szMacAddr, SystemGetLocalMacAddrParms.abyLocalMac);
			printf(" [%u]: %s\n", SystemGetLocalMacAddrParms.ulAdaptorIndex, szMacAddr);
		}

		/*
		* Prompt the user to select an adapter.
		*/

		//8309:2 1010:3
		ulSelectedAdapterIndex = 2;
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


tOCT_UINT32 InitializeMyPktApiInst(tPOCTVOCSAMPLES_PKT_API_INFO f_pPktApiInfo,
	const tOCT_UINT8             f_abyLocalMacAddr[6])
{
	tOCTVC1_PKT_API_INST_GET_SIZE_PARMS InstGetSizeParms;
	tOCTVC1_PKT_API_INST_INIT_PARMS     InstInitParms;
	tOCT_UINT32                         ulResult;
	tOCT_UINT16                         usTime;

	/*
	* Get current time to create unique instance.
	*/
	usTime = (tOCT_UINT16)OctOsalGetTimeMs(NULL);

	mOCTVC1_PKT_API_INST_GET_SIZE_PARMS_DEF(&InstGetSizeParms);
	InstGetSizeParms.pInitParms = &InstInitParms;

	mOCTVC1_PKT_API_INST_INIT_PARMS_DEF(&InstInitParms);
	InstInitParms.ulMaxConnection = 1;
	InstInitParms.ulMaxSession = 1;
	InstInitParms.ulMaxSyncCmd = 200;
	InstInitParms.ulMaxRetry = 20;
	InstInitParms.ulMaxPendingEvt = 1280;
	InstInitParms.usSessionInstanceStart = usTime;
	memcpy(&InstInitParms.abyLocalMac, f_abyLocalMacAddr, 6);

	/*
	* Get the size, in bytes, of the packet API instance.
	*/
	ulResult = OctVc1PktApiInstGetSize(&InstGetSizeParms);
	if (cOCTVC1_RC_OK != ulResult)
	{
		goto ErrorHandling;
	}

	/*
	* Allocate memory for the packet API instance.
	*/
	f_pPktApiInfo->pPktApiInst = (tPOCTVC1_PKT_API_INST)malloc(InstGetSizeParms.ulRequiredSize);
	if (NULL == f_pPktApiInfo->pPktApiInst)
	{
		return cOCTVC1_PKT_API_RC_OS_ERROR;
	}

	/*
	* Initialize a packet API instance.
	*/
	ulResult = OctVc1PktApiInstInit(f_pPktApiInfo->pPktApiInst, &InstInitParms);
	if (cOCTVC1_RC_OK != ulResult)
	{
		goto ErrorHandling;
	}

	return cOCTVC1_RC_OK;

ErrorHandling:
	if (f_pPktApiInfo->pPktApiInst)
	{
		free(f_pPktApiInfo->pPktApiInst);
		f_pPktApiInfo->pPktApiInst = NULL;
	}

	return ulResult;
}

tOCT_UINT32 OpenMyPktApiCnct(tPOCTVOCSAMPLES_PKT_API_INFO f_pPktApiInfo,
	const tOCT_UINT8             f_abyRemoteMacAddr[6])
{
	tOCTVC1_PKT_API_CNCT_OPEN_PARMS CnctOpenParms;
	tOCT_UINT32                     ulResult;

	mOCTVC1_PKT_API_CNCT_OPEN_PARMS_DEF(&CnctOpenParms);
	memcpy(CnctOpenParms.abyRemoteMac, f_abyRemoteMacAddr, 6);

	ulResult = OctVc1PktApiCnctOpen(f_pPktApiInfo->pPktApiInst, &CnctOpenParms);
	if (cOCTVC1_RC_OK != ulResult)
	{
		goto ErrorHandling;
	}
	f_pPktApiInfo->pPktApiCnct = CnctOpenParms.pConnection;

	return cOCTVC1_RC_OK;

ErrorHandling:
	return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       MySelectRemoteMacAddr

Description:    Lets the user select a MAC address from the list of available
remote MAC addresses.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static tOCT_UINT32 MySelectRemoteMacAddr()
{
	tOCTVC1_PKT_API_INST_DISCOVER_DEV_PARMS InstDiscoverDevParms = { 0 };
	tOCT_UINT32                             ulDeviceIdx;
	tPOCTVC1_PKT_API_DEV_INFO               pSelectedDevInfo = NULL;
	tMY_DEV_PORT_INFO                       DevPortInfo = {  0  };
	tOCT_UINT32                             ulPortIndex;
	tOCT_UINT32								k;
	tOCT_UINT32                             nIsHaveMac = 0;

	/*
	* Discover the Vocallo devices reachable through the specified instance.
	*/
	mOCTVC1_PKT_API_INST_DISCOVER_DEV_PARMS_DEF(&InstDiscoverDevParms);
	InstDiscoverDevParms.ulTimeoutMs = 2000;
	OctVc1PktApiInstDiscoverDev(g_AppCtx[0].PktApiInfo.pPktApiInst, &InstDiscoverDevParms);


	if (0 == InstDiscoverDevParms.ulDeviceCnt)
	{
		printf("No Vocallo device found\n\n");
		return cOCTVC1_PKT_API_RC_TRANSPORT_ERROR;
	}
	else if (InstDiscoverDevParms.ulDeviceCnt < MAX_OCT_NUM)
	{
		printf("The Vocallo devices find %d,less than request number %d\n", InstDiscoverDevParms.ulDeviceCnt, MAX_OCT_NUM);
	}
	else
	{
		/*
		* List all Vocallo devices.
		*/
		/*printf("List all Vocallo devices(%d):\n", InstDiscoverDevParms.ulDeviceCnt);
		for (ulDeviceIdx = 0; ulDeviceIdx < InstDiscoverDevParms.ulDeviceCnt; ulDeviceIdx++)
		{
			tPOCTVC1_PKT_API_DEV_INFO pDevInfo = &InstDiscoverDevParms.aDeviceInfo[ulDeviceIdx];

			//printf("Dev[%u]: PortCount %u\n", ulDeviceIdx, pDevInfo->ulPortCnt);
			for (ulPortIndex = 0; ulPortIndex < pDevInfo->ulPortCnt; ulPortIndex++)
			{
				if (cOCTVC1_PKT_API_DEV_PORT_TYPE_ETH == pDevInfo->aPortInfo[ulPortIndex].ulPortType)
				{
					if (pDevInfo->aPortInfo[ulPortIndex].fReachable)
					{
						char szMacAddr[18];

						OctVocSamplesMacAddr2Str(szMacAddr, pDevInfo->aPortInfo[ulPortIndex].Type.Eth.abyMacAddr);
						printf("Dev[%u] Port[%u] Mac %s\n", ulDeviceIdx, pDevInfo->aPortInfo[ulPortIndex].Type.Eth.ulPortId, szMacAddr);
					}
				}
			}
		}*/
		for (ulDeviceIdx = 0; ulDeviceIdx < InstDiscoverDevParms.ulDeviceCnt; ulDeviceIdx++)
		{
			pSelectedDevInfo = &InstDiscoverDevParms.aDeviceInfo[ulDeviceIdx];

			/*
			* Retrieve the port information of the selected device.
			*/
			for (ulPortIndex = 0; ulPortIndex < pSelectedDevInfo->ulPortCnt; ulPortIndex++)
			{
				if (cOCTVC1_PKT_API_DEV_PORT_TYPE_ETH == pSelectedDevInfo->aPortInfo[ulPortIndex].ulPortType)
				{
					if (0 == pSelectedDevInfo->aPortInfo[ulPortIndex].Type.Eth.ulPortId)
					{
						/* Ethernet port 0. */
						memcpy(DevPortInfo.abyPort0MacAddr, pSelectedDevInfo->aPortInfo[ulPortIndex].Type.Eth.abyMacAddr, 6);
						DevPortInfo.fIsPort0Reachable = pSelectedDevInfo->aPortInfo[ulPortIndex].fReachable;
					}
					else if (1 == pSelectedDevInfo->aPortInfo[ulPortIndex].Type.Eth.ulPortId)
					{
						/* Ethernet port 1. */
						memcpy(DevPortInfo.abyPort1MacAddr, pSelectedDevInfo->aPortInfo[ulPortIndex].Type.Eth.abyMacAddr, 6);
						DevPortInfo.fIsPort1Reachable = pSelectedDevInfo->aPortInfo[ulPortIndex].fReachable;
					}
				}
			}
			if (DevPortInfo.fIsPort0Reachable && DevPortInfo.fIsPort1Reachable)
			{
				char szMacAddr[18];

				printf("Two reachable ports were found:\n");
				OctVocSamplesMacAddr2Str(szMacAddr, DevPortInfo.abyPort0MacAddr);
				printf(" [0]: Port 0: %s\n", szMacAddr);
				OctVocSamplesMacAddr2Str(szMacAddr, DevPortInfo.abyPort1MacAddr);
				printf(" [1]: Port 1: %s\n", szMacAddr);

				memcpy(g_AppCfg[ulDeviceIdx].abyVocalloCtrlMacAddr, DevPortInfo.abyPort0MacAddr, 6);
				g_AppCtx[ulDeviceIdx].PktApiInfo.ulPktApiCnctPortIdx = 0;
			}
			else if (DevPortInfo.fIsPort0Reachable)
			{
				char szMacAddr[18];
				OctVocSamplesMacAddr2Str(szMacAddr, DevPortInfo.abyPort0MacAddr);
				printf("dev[%u] connect port[0]  mac %s\n", ulDeviceIdx,szMacAddr);

				memcpy(g_AppCfg[ulDeviceIdx].abyVocalloCtrlMacAddr, DevPortInfo.abyPort0MacAddr, 6);
				g_AppCtx[ulDeviceIdx].PktApiInfo.ulPktApiCnctPortIdx = 0;
			}
			else if (DevPortInfo.fIsPort1Reachable)
			{
				char szMacAddr[18];
				OctVocSamplesMacAddr2Str(szMacAddr, DevPortInfo.abyPort1MacAddr);
				printf("dev[%u] connect port[1]  mac %s\n", ulDeviceIdx,szMacAddr);
				memcpy(g_AppCfg[ulDeviceIdx].abyVocalloCtrlMacAddr, DevPortInfo.abyPort1MacAddr, 6);
				g_AppCtx[ulDeviceIdx].PktApiInfo.ulPktApiCnctPortIdx = 1;
			}
			else
			{
				printf("no port is reachable\n");
			}
		}

	}

	return cOCTVC1_RC_OK;
}


/*************************************以下为建立转发关系代码***************************************************/
//开启RTP转发
int Start_RtpFwd()
{
	int i;
	struct local_remote_info info;
	int start_port = 49152;
	int sock[MAX_CH];
	char csRemoteIP[64] = { 0 };

	init_eth();
	
	set_start_port(start_port, 0);
	set_start_port(start_port, 1);
	set_start_port(start_port, 2);
	//printf("please input test PC Ip:\n");
	//scanf("%s", csRemoteIP);
	strcpy(csRemoteIP, "192.168.0.100");
	printf("remoteip=%s\n", csRemoteIP);

	printf("start bulid rtp fwd relation.........\n");
	for (i = 0; i<MAX_CH; i++){
		info.remote_port = start_port + i * 2;
		info.local_port = start_port + i * 2;
		info.fwd_port = start_port + i * 2;

		info.fwd_ip = eth_IP_map[2].ip;//eth2 ip
		info.local_ip = eth_IP_map[1].ip;//eth0 ip
		info.remote_ip = inet_addr(csRemoteIP);//remote ip

		cancel_bind(&info);
		sock[i] = bind_addr_port(&info);
		close(sock[i]);
	}
	for (i = 0; i<MAX_CH; i++){
		info.remote_port = start_port + i * 2;
		info.local_port = start_port + i * 2;
		info.fwd_port = start_port + i * 2;

		info.fwd_ip = eth_IP_map[1].ip;//eth0 ip
		info.local_ip = eth_IP_map[2].ip;//eth2 ip

		/*if (i < 240)
			info.remote_ip = ntohl(g_AppCfg[0].VocalloHostIpAddrB.aulIpAddress[0]);
		else
			info.remote_ip = ntohl(g_AppCfg[1].VocalloHostIpAddrB.aulIpAddress[0]);*/
		info.remote_ip = ntohl(g_AppCfg[i/16].VocalloHostIpAddrB.aulIpAddress[0]);

		cancel_bind(&info);
		sock[i] = bind_addr_port(&info);
		close(sock[i]);
	}
	printf("rtp forward relationship build completed!\n");
}
int init_sock(unsigned int ip, unsigned short port)
{
	struct sockaddr_in sockAddr;
	int optval, x;
	int sock;
	sockAddr.sin_family = AF_INET;
	sockAddr.sin_addr.s_addr = ip;
	sockAddr.sin_port = port;
	sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	bind(sock, (struct sockaddr*)&sockAddr, sizeof(sockAddr));

	x = fcntl(sock, F_GETFL, 0);
	fcntl(sock, F_SETFL, x | O_NONBLOCK);

	optval = 1;
	setsockopt(sock, SOL_SOCKET, SO_NO_CHECK, &optval, sizeof(optval));

	return sock;

}

int init_eth()
{
	int sock;
	int i;
	struct sockaddr_in *sock_addr;
	struct ifreq ifr;
	char name[8];

	sock = socket(AF_INET, SOCK_DGRAM, 0);
	if (sock == -1){
		printf("socket error!\n");
		return -1;
	}
	
	for (i = 0; i<3; i++){
		sprintf(name, "eth%d", i);
		strcpy(ifr.ifr_name, name);
		ioctl(sock, SIOCGIFADDR, &ifr);
		usleep(20);
		sock_addr = (struct sockaddr_in *)&(ifr.ifr_addr);
		eth_IP_map[i].num = i;
		eth_IP_map[i].ip = sock_addr->sin_addr.s_addr;
		//printf("eth%u ip %x\n", i, eth_IP_map[i].ip);
		
		usleep(20);
	}
	//printf("eth0ip=%x \n", inet_addr("201.123.111.81"));
	//printf("eth2ip=%x \n", inet_addr("169.254.0.2"));
	close(sock);
}

int set_start_port(int start_port, int nUccNum)
{
	int fd = open("/dev/net_dev", O_RDONLY);
	if (fd < 0){
		printf("open dev errro1:%d\n", errno);
		return -1;
	}
	struct ioc_start_port s_start_port;
	s_start_port.ucc_num = nUccNum;
	s_start_port.port = start_port;
	ioctl(fd, IOC_SET_START_PORT, &s_start_port);
	close(fd);
	return 0;
}



unsigned short get_start_port(unsigned int ip)
{
	int i, ucc_num;

	for (i = 0; i<3; i++){
		if (ip == eth_IP_map[i].ip){
			ucc_num = eth_IP_map[i].num;
			break;
		}
	}
	if (i == 3)
	{
		printf("get_start_port ucc_num\n");
		return 0;
	}

	int fd = open("/dev/net_dev", O_RDONLY);
	if (fd < 0){
		printf("open dev errro2:%d\n", errno);
		return 0;
	}
	struct ioc_start_port s_start_port;
	s_start_port.ucc_num = ucc_num;
	s_start_port.port = 0;
	ioctl(fd, IOC_GET_START_PORT, &s_start_port);
	close(fd);
	return s_start_port.port;
}


int get_eth_from_IP(unsigned int ip)
{
	int i, ucc_num;

	for (i = 0; i<3; i++){
		if (ip == eth_IP_map[i].ip){
			ucc_num = eth_IP_map[i].num;
			break;
		}
	}
	if (i == 3)
	{
		printf("get eth from ip error!\n");
		return -1;
	}
	else
		return ucc_num;

}


int bind_addr_port(struct local_remote_info *info)
{
	if (!info)
		return -1;

	int ucc_num, fwd_ucc_num;
	unsigned short start_port = get_start_port(info->local_ip);

	if (start_port < 1024)
	{
		printf("start port too small! %d\n", start_port);
		return -1;
	}
	if (info->local_port < start_port || info->local_port >= start_port + MAX_PORTS)
	{
		printf("local port range error %d\n", info->local_port);
		return -1;
	}

	int sock;
	struct sockaddr_in RmtsockAddr;
	char szDataBuf[1];

	sock = init_sock(info->local_ip, info->local_port);
	ucc_num = get_eth_from_IP(info->local_ip);
	fwd_ucc_num = get_eth_from_IP(info->fwd_ip);

	struct ioc_set_ports s_set_ports;
	if (ucc_num == -1 || fwd_ucc_num == -1)
	{
		printf("ucc num error %d %d\n", ucc_num, fwd_ucc_num);
		return -1;
	}


	s_set_ports.index = (info->local_port - start_port);
	s_set_ports.self_port = info->local_port;
	s_set_ports.fwd_port = info->fwd_port;
	s_set_ports.remote_port = info->remote_port;
	s_set_ports.remote_ip = info->remote_ip;
	s_set_ports.fwd_ip = info->fwd_ip;
	s_set_ports.fwd_ucc_num = fwd_ucc_num;
	s_set_ports.ucc_num = ucc_num;
	s_set_ports.self_ip = info->local_ip;

	s_set_ports.count = 0;

	int fd = open("/dev/net_dev", O_RDONLY);
	if (fd < 0){
		printf("open dev errro3:%d\n", errno);
		return -1;
	}
	ioctl(fd, IOC_SET_PORTS, &s_set_ports);
	close(fd);

	RmtsockAddr.sin_family = AF_INET;
	RmtsockAddr.sin_addr.s_addr = info->remote_ip;
	RmtsockAddr.sin_port = htons(20000 + (info->local_port - start_port));
	sendto(sock, szDataBuf, 0, 0, (struct sockaddr*)&RmtsockAddr, sizeof(struct sockaddr_in));
	usleep(10);
	sendto(sock, szDataBuf, 0, 0, (struct sockaddr*)&RmtsockAddr, sizeof(struct sockaddr_in));
	usleep(10);
	sendto(sock, szDataBuf, 0, 0, (struct sockaddr*)&RmtsockAddr, sizeof(struct sockaddr_in));
	return sock;

}


void cancel_bind(struct local_remote_info *info)
{
	unsigned short start_port = get_start_port(info->local_ip);
	int i, ucc_num;
	ucc_num = get_eth_from_IP(info->local_ip);
	struct ioc_set_ports s_set_ports;
	if (ucc_num == -1)
		return;
	s_set_ports.index = (info->local_port - start_port);
	//printf("index=%d",s_set_ports.index);
	s_set_ports.ucc_num = ucc_num;
	//printf("ucc_num=%d",s_set_ports.ucc_num);
	s_set_ports.work_flag = 0;

	int fd = open("/dev/net_dev", O_RDONLY);
	if (fd < 0){
		printf("open dev errro4:%d\n", errno);
		return;
	}
	ioctl(fd, IOC_SET_ENABLE, &s_set_ports);
	close(fd);
}

/*将TDM初始化为禁音数据*/
void InitTdm(void)
{
	tOCTVC1_MAIN_MSG_TDM_INITIALIZE_BUFFER_CMD TDM_temp;
	tOCTVC1_MAIN_MSG_TDM_INITIALIZE_BUFFER_RSP TDM_tempRsp;
	tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;
	tOCT_UINT32                       ulResult;
	int                               i, j;

	for (j = 0; j<MAX_OCT_NUM; j++)
	{
		for (i = 0; i<MAX_CHANNEL; i++)
		{
			mOCTVC1_MAIN_MSG_TDM_INITIALIZE_BUFFER_CMD_DEF(&TDM_temp);
			if (i < 8)
			{
				TDM_temp.ulTxTsstId = mOCTVC1_MAKE_TSST_ID(0, i);
				//      TDM_temp.ulValue            = 0xd5;       //for a_low
				TDM_temp.ulValue = 0xff;       //for a_low 0xff
			}
			else
			{
				TDM_temp.ulTxTsstId = mOCTVC1_MAKE_TSST_ID(1, i-8);
				//      TDM_temp.ulValue            = 0xd5;       //for a_low
				TDM_temp.ulValue = 0xff;       //for a_low 0xff
			}
			
			mOCTVC1_MAIN_MSG_TDM_INITIALIZE_BUFFER_CMD_SWAP(&TDM_temp);

			/*
			* Execute the command.
			*/
			mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
			CmdExecuteParms.pCmd = &TDM_temp;
			CmdExecuteParms.pRsp = &TDM_tempRsp;
			CmdExecuteParms.ulMaxRspLength = sizeof(TDM_tempRsp);
			ulResult = OctVc1PktApiSessCmdExecute(g_AppCtx[j].PktApiInfo.pPktApiSess, &CmdExecuteParms);
			if (cOCTVC1_RC_OK != ulResult)
			{
				fprintf(stderr, "Error: tOCTVC1_MAIN_MSG_TDM_INITIALIZE_BUFFER_CMD failed device %d,chanel %d, rc = 0x%08x\n", j, i, ulResult);
				fprintf(stderr, "(%s)\n\n", octvc1_rc2string(ulResult));
			}
		}
	}
}

int GetOctNum()
{
	char cmd[64] = { 0 };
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
	return nSize / 34;
}
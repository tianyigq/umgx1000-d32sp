/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTVC1_CPP_DEFAULT.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: Contains the event definition of the CPP API.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Octasic_Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTVC1_CPP_DEFAULT_H__
#define __OCTVC1_CPP_DEFAULT_H__


/*****************************  INCLUDE FILES  *******************************/
#include "octvc1_cpp_api.h"

/*****************************  COMMAND DEFAULT *****************************/

/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_MODULE_STATS_GLOBAL_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_MODULE_STATS_GLOBAL_CMD buf_tOCTVC1_CPP_MSG_MODULE_STATS_GLOBAL_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_MODULE_STATS_GLOBAL_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_MODULE_STATS_GLOBAL_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   0  /* ulResetStatsFlag */
};

const tOCTVC1_CPP_MSG_MODULE_STATS_GLOBAL_CMD *g_pOctDef_tOCTVC1_CPP_MSG_MODULE_STATS_GLOBAL_CMD =
    &buf_tOCTVC1_CPP_MSG_MODULE_STATS_GLOBAL_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_MODULE_STATS_GLOBAL_CMD *g_pOctDef_tOCTVC1_CPP_MSG_MODULE_STATS_GLOBAL_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_MODULE_STATS_GLOBAL_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_MODULE_STATS_GLOBAL_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_MODULE_STATS_IP_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_MODULE_STATS_IP_CMD buf_tOCTVC1_CPP_MSG_MODULE_STATS_IP_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_MODULE_STATS_IP_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_MODULE_STATS_IP_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   }
};

const tOCTVC1_CPP_MSG_MODULE_STATS_IP_CMD *g_pOctDef_tOCTVC1_CPP_MSG_MODULE_STATS_IP_CMD =
    &buf_tOCTVC1_CPP_MSG_MODULE_STATS_IP_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_MODULE_STATS_IP_CMD *g_pOctDef_tOCTVC1_CPP_MSG_MODULE_STATS_IP_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_MODULE_STATS_IP_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_MODULE_STATS_IP_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_MODULE_STATS_ETH_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_MODULE_STATS_ETH_CMD buf_tOCTVC1_CPP_MSG_MODULE_STATS_ETH_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_MODULE_STATS_ETH_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_MODULE_STATS_ETH_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   0  /* ulEthPort */
};

const tOCTVC1_CPP_MSG_MODULE_STATS_ETH_CMD *g_pOctDef_tOCTVC1_CPP_MSG_MODULE_STATS_ETH_CMD =
    &buf_tOCTVC1_CPP_MSG_MODULE_STATS_ETH_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_MODULE_STATS_ETH_CMD *g_pOctDef_tOCTVC1_CPP_MSG_MODULE_STATS_ETH_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_MODULE_STATS_ETH_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_MODULE_STATS_ETH_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_MODULE_GET_CONFIG_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_MODULE_GET_CONFIG_CMD buf_tOCTVC1_CPP_MSG_MODULE_GET_CONFIG_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_MODULE_GET_CONFIG_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_MODULE_GET_CONFIG_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   }
};

const tOCTVC1_CPP_MSG_MODULE_GET_CONFIG_CMD *g_pOctDef_tOCTVC1_CPP_MSG_MODULE_GET_CONFIG_CMD =
    &buf_tOCTVC1_CPP_MSG_MODULE_GET_CONFIG_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_MODULE_GET_CONFIG_CMD *g_pOctDef_tOCTVC1_CPP_MSG_MODULE_GET_CONFIG_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_MODULE_GET_CONFIG_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_MODULE_GET_CONFIG_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_RX_UDP_PORT_OPEN_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_RX_UDP_PORT_OPEN_CMD buf_tOCTVC1_CPP_MSG_RX_UDP_PORT_OPEN_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_RX_UDP_PORT_OPEN_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_RX_UDP_PORT_OPEN_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* Vlan */
       0, /* ulNumVlanTag */
       { /* aVlanTag */
           { /* aVlanTag[0] */
               5, /* ulPriority */
               0, /* ulVlanId */
               cOCTVC1_VLAN_PROTOCOL_ID_ENUM_8100  /* ulProtocolId */
           },
           { /* aVlanTag[1] */
               5, /* ulPriority */
               0, /* ulVlanId */
               cOCTVC1_VLAN_PROTOCOL_ID_ENUM_8100  /* ulProtocolId */
           },
           { /* aVlanTag[2] */
               5, /* ulPriority */
               0, /* ulVlanId */
               cOCTVC1_VLAN_PROTOCOL_ID_ENUM_8100  /* ulProtocolId */
           },
           { /* aVlanTag[3] */
               5, /* ulPriority */
               0, /* ulVlanId */
               cOCTVC1_VLAN_PROTOCOL_ID_ENUM_8100  /* ulProtocolId */
           }
       }
   },
   { /* LocalIpAddr */
       cOCTVC1_IP_VERSION_ENUM_INVALID, /* ulIpVersion */
       { /* aulIpAddress */
           0, /* aulIpAddress[0] */
           0, /* aulIpAddress[1] */
           0, /* aulIpAddress[2] */
           0  /* aulIpAddress[3] */
       }
   },
   cOCTVC1_UDP_PORT_INVALID, /* ulLocalUdpPort */
   cOCT_TRUE, /* ulRtpPresentFlag */
   0, /* ulT38AutoDetectFlag */
   1, /* ulMaxCncts */
   cOCTVC1_CPP_UDP_SEARCH_TYPE_ENUM_NONE, /* ulCnctRoutingType */
   cOCT_FALSE  /* ulEnableStatsFlag */
};

const tOCTVC1_CPP_MSG_RX_UDP_PORT_OPEN_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_UDP_PORT_OPEN_CMD =
    &buf_tOCTVC1_CPP_MSG_RX_UDP_PORT_OPEN_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_RX_UDP_PORT_OPEN_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_UDP_PORT_OPEN_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_RX_UDP_PORT_OPEN_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_RX_UDP_PORT_OPEN_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_RX_UDP_PORT_CLOSE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_RX_UDP_PORT_CLOSE_CMD buf_tOCTVC1_CPP_MSG_RX_UDP_PORT_CLOSE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_RX_UDP_PORT_CLOSE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_RX_UDP_PORT_CLOSE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hRxUdpPort */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0  /* ulForceFlag */
};

const tOCTVC1_CPP_MSG_RX_UDP_PORT_CLOSE_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_UDP_PORT_CLOSE_CMD =
    &buf_tOCTVC1_CPP_MSG_RX_UDP_PORT_CLOSE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_RX_UDP_PORT_CLOSE_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_UDP_PORT_CLOSE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_RX_UDP_PORT_CLOSE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_RX_UDP_PORT_CLOSE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CMD buf_tOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   },
   0  /* ulResetStatsFlag */
};

const tOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CMD =
    &buf_tOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_RX_UDP_PORT_ACTIVATE_CNCT_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_RX_UDP_PORT_ACTIVATE_CNCT_CMD buf_tOCTVC1_CPP_MSG_RX_UDP_PORT_ACTIVATE_CNCT_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_RX_UDP_PORT_ACTIVATE_CNCT_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_RX_UDP_PORT_ACTIVATE_CNCT_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hRxUdpPort */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_U_LAW, /* ulPacketEncodeTypeWhenNoRtp */
   0, /* ulNumProfileEntry */
   { /* aProfileEntry */
       { /* aProfileEntry[0] */
           0, /* ulPacketEncodeType */
           0, /* ulRtpPayloadType */
           0  /* ulPktPortIndex */
       },
       { /* aProfileEntry[1] */
           0, /* ulPacketEncodeType */
           0, /* ulRtpPayloadType */
           0  /* ulPktPortIndex */
       },
       { /* aProfileEntry[2] */
           0, /* ulPacketEncodeType */
           0, /* ulRtpPayloadType */
           0  /* ulPktPortIndex */
       },
       { /* aProfileEntry[3] */
           0, /* ulPacketEncodeType */
           0, /* ulRtpPayloadType */
           0  /* ulPktPortIndex */
       },
       { /* aProfileEntry[4] */
           0, /* ulPacketEncodeType */
           0, /* ulRtpPayloadType */
           0  /* ulPktPortIndex */
       },
       { /* aProfileEntry[5] */
           0, /* ulPacketEncodeType */
           0, /* ulRtpPayloadType */
           0  /* ulPktPortIndex */
       },
       { /* aProfileEntry[6] */
           0, /* ulPacketEncodeType */
           0, /* ulRtpPayloadType */
           0  /* ulPktPortIndex */
       },
       { /* aProfileEntry[7] */
           0, /* ulPacketEncodeType */
           0, /* ulRtpPayloadType */
           0  /* ulPktPortIndex */
       },
       { /* aProfileEntry[8] */
           0, /* ulPacketEncodeType */
           0, /* ulRtpPayloadType */
           0  /* ulPktPortIndex */
       }
   },
   { /* RemoteIpAddr */
       cOCTVC1_IP_VERSION_ENUM_INVALID, /* ulIpVersion */
       { /* aulIpAddress */
           0, /* aulIpAddress[0] */
           0, /* aulIpAddress[1] */
           0, /* aulIpAddress[2] */
           0  /* aulIpAddress[3] */
       }
   },
   cOCTVC1_UDP_PORT_INVALID, /* ulRemoteUdpPort */
   0, /* ulRtpSsrc */
   0, /* ulRxUdpCnctId */
   cOCT_FALSE  /* ulEnableStatsFlag */
};

const tOCTVC1_CPP_MSG_RX_UDP_PORT_ACTIVATE_CNCT_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_UDP_PORT_ACTIVATE_CNCT_CMD =
    &buf_tOCTVC1_CPP_MSG_RX_UDP_PORT_ACTIVATE_CNCT_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_RX_UDP_PORT_ACTIVATE_CNCT_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_UDP_PORT_ACTIVATE_CNCT_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_RX_UDP_PORT_ACTIVATE_CNCT_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_RX_UDP_PORT_ACTIVATE_CNCT_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_RX_UDP_PORT_DEACTIVATE_CNCT_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_RX_UDP_PORT_DEACTIVATE_CNCT_CMD buf_tOCTVC1_CPP_MSG_RX_UDP_PORT_DEACTIVATE_CNCT_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_RX_UDP_PORT_DEACTIVATE_CNCT_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_RX_UDP_PORT_DEACTIVATE_CNCT_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hRxUdpPort */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0  /* ulRxUdpCnctId */
};

const tOCTVC1_CPP_MSG_RX_UDP_PORT_DEACTIVATE_CNCT_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_UDP_PORT_DEACTIVATE_CNCT_CMD =
    &buf_tOCTVC1_CPP_MSG_RX_UDP_PORT_DEACTIVATE_CNCT_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_RX_UDP_PORT_DEACTIVATE_CNCT_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_UDP_PORT_DEACTIVATE_CNCT_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_RX_UDP_PORT_DEACTIVATE_CNCT_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_RX_UDP_PORT_DEACTIVATE_CNCT_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CNCT_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CNCT_CMD buf_tOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CNCT_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CNCT_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CNCT_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* SubObjectIdGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST, /* ulGetMode */
       0  /* ulSubObjectId */
   },
   0  /* ulResetStatsFlag */
};

const tOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CNCT_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CNCT_CMD =
    &buf_tOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CNCT_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CNCT_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CNCT_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CNCT_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CNCT_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_TX_UDP_CNCT_OPEN_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_TX_UDP_CNCT_OPEN_CMD buf_tOCTVC1_CPP_MSG_TX_UDP_CNCT_OPEN_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_TX_UDP_CNCT_OPEN_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_TX_UDP_CNCT_OPEN_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   cOCT_FALSE, /* ulEnableStatsFlag */
   0, /* ulRemoveRtpWhenT38Flag */
   0, /* ulNumProfileEntry */
   { /* aProfileEntry */
       { /* aProfileEntry[0] */
           0, /* ulPacketEncodeType */
           0  /* ulRtpPayloadType */
       },
       { /* aProfileEntry[1] */
           0, /* ulPacketEncodeType */
           0  /* ulRtpPayloadType */
       },
       { /* aProfileEntry[2] */
           0, /* ulPacketEncodeType */
           0  /* ulRtpPayloadType */
       },
       { /* aProfileEntry[3] */
           0, /* ulPacketEncodeType */
           0  /* ulRtpPayloadType */
       },
       { /* aProfileEntry[4] */
           0, /* ulPacketEncodeType */
           0  /* ulRtpPayloadType */
       },
       { /* aProfileEntry[5] */
           0, /* ulPacketEncodeType */
           0  /* ulRtpPayloadType */
       },
       { /* aProfileEntry[6] */
           0, /* ulPacketEncodeType */
           0  /* ulRtpPayloadType */
       },
       { /* aProfileEntry[7] */
           0, /* ulPacketEncodeType */
           0  /* ulRtpPayloadType */
       },
       { /* aProfileEntry[8] */
           0, /* ulPacketEncodeType */
           0  /* ulRtpPayloadType */
       },
       { /* aProfileEntry[9] */
           0, /* ulPacketEncodeType */
           0  /* ulRtpPayloadType */
       }
   },
   { /* hDestObj */
       { /* aulHandle */
           cOCTVC1_HANDLE_TX_ETHERNET, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulDestObjPort */
   0, /* ulDestObjFifoId */
   0, /* ulTxHeaderByteSize */
   { /* aulTxHeaders */
       0  /* aulTxHeaders[0] */
   }
};

const tOCTVC1_CPP_MSG_TX_UDP_CNCT_OPEN_CMD *g_pOctDef_tOCTVC1_CPP_MSG_TX_UDP_CNCT_OPEN_CMD =
    &buf_tOCTVC1_CPP_MSG_TX_UDP_CNCT_OPEN_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_TX_UDP_CNCT_OPEN_CMD *g_pOctDef_tOCTVC1_CPP_MSG_TX_UDP_CNCT_OPEN_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_TX_UDP_CNCT_OPEN_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_TX_UDP_CNCT_OPEN_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_TX_UDP_CNCT_MODIFY_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_TX_UDP_CNCT_MODIFY_CMD buf_tOCTVC1_CPP_MSG_TX_UDP_CNCT_MODIFY_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_TX_UDP_CNCT_MODIFY_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_TX_UDP_CNCT_MODIFY_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTxUdpCnct */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulModifyTxHeadersFlag */
   0, /* ulModifyDestFlag */
   0, /* ulModifyRtpProfilesFlag */
   0, /* ulDisableFlag */
   0, /* ulRemoveRtpWhenT38Flag */
   0, /* ulNumProfileEntry */
   { /* aProfileEntry */
       { /* aProfileEntry[0] */
           0, /* ulPacketEncodeType */
           0  /* ulRtpPayloadType */
       },
       { /* aProfileEntry[1] */
           0, /* ulPacketEncodeType */
           0  /* ulRtpPayloadType */
       },
       { /* aProfileEntry[2] */
           0, /* ulPacketEncodeType */
           0  /* ulRtpPayloadType */
       },
       { /* aProfileEntry[3] */
           0, /* ulPacketEncodeType */
           0  /* ulRtpPayloadType */
       },
       { /* aProfileEntry[4] */
           0, /* ulPacketEncodeType */
           0  /* ulRtpPayloadType */
       },
       { /* aProfileEntry[5] */
           0, /* ulPacketEncodeType */
           0  /* ulRtpPayloadType */
       },
       { /* aProfileEntry[6] */
           0, /* ulPacketEncodeType */
           0  /* ulRtpPayloadType */
       },
       { /* aProfileEntry[7] */
           0, /* ulPacketEncodeType */
           0  /* ulRtpPayloadType */
       },
       { /* aProfileEntry[8] */
           0, /* ulPacketEncodeType */
           0  /* ulRtpPayloadType */
       },
       { /* aProfileEntry[9] */
           0, /* ulPacketEncodeType */
           0  /* ulRtpPayloadType */
       }
   },
   { /* hDestObj */
       { /* aulHandle */
           cOCTVC1_HANDLE_TX_ETHERNET, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulDestObjPort */
   0, /* ulDestObjFifoId */
   0, /* ulTxHeaderByteSize */
   { /* aulTxHeaders */
       0  /* aulTxHeaders[0] */
   }
};

const tOCTVC1_CPP_MSG_TX_UDP_CNCT_MODIFY_CMD *g_pOctDef_tOCTVC1_CPP_MSG_TX_UDP_CNCT_MODIFY_CMD =
    &buf_tOCTVC1_CPP_MSG_TX_UDP_CNCT_MODIFY_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_TX_UDP_CNCT_MODIFY_CMD *g_pOctDef_tOCTVC1_CPP_MSG_TX_UDP_CNCT_MODIFY_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_TX_UDP_CNCT_MODIFY_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_TX_UDP_CNCT_MODIFY_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_TX_UDP_CNCT_CLOSE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_TX_UDP_CNCT_CLOSE_CMD buf_tOCTVC1_CPP_MSG_TX_UDP_CNCT_CLOSE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_TX_UDP_CNCT_CLOSE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_TX_UDP_CNCT_CLOSE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTxUdpCnct */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   }
};

const tOCTVC1_CPP_MSG_TX_UDP_CNCT_CLOSE_CMD *g_pOctDef_tOCTVC1_CPP_MSG_TX_UDP_CNCT_CLOSE_CMD =
    &buf_tOCTVC1_CPP_MSG_TX_UDP_CNCT_CLOSE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_TX_UDP_CNCT_CLOSE_CMD *g_pOctDef_tOCTVC1_CPP_MSG_TX_UDP_CNCT_CLOSE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_TX_UDP_CNCT_CLOSE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_TX_UDP_CNCT_CLOSE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_TX_UDP_CNCT_STATS_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_TX_UDP_CNCT_STATS_CMD buf_tOCTVC1_CPP_MSG_TX_UDP_CNCT_STATS_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_TX_UDP_CNCT_STATS_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_TX_UDP_CNCT_STATS_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   },
   0  /* ulResetStatsFlag */
};

const tOCTVC1_CPP_MSG_TX_UDP_CNCT_STATS_CMD *g_pOctDef_tOCTVC1_CPP_MSG_TX_UDP_CNCT_STATS_CMD =
    &buf_tOCTVC1_CPP_MSG_TX_UDP_CNCT_STATS_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_TX_UDP_CNCT_STATS_CMD *g_pOctDef_tOCTVC1_CPP_MSG_TX_UDP_CNCT_STATS_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_TX_UDP_CNCT_STATS_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_TX_UDP_CNCT_STATS_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_RX_IP_PORT_OPEN_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_RX_IP_PORT_OPEN_CMD buf_tOCTVC1_CPP_MSG_RX_IP_PORT_OPEN_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_RX_IP_PORT_OPEN_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_RX_IP_PORT_OPEN_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* Vlan */
       0, /* ulNumVlanTag */
       { /* aVlanTag */
           { /* aVlanTag[0] */
               5, /* ulPriority */
               0, /* ulVlanId */
               cOCTVC1_VLAN_PROTOCOL_ID_ENUM_8100  /* ulProtocolId */
           },
           { /* aVlanTag[1] */
               5, /* ulPriority */
               0, /* ulVlanId */
               cOCTVC1_VLAN_PROTOCOL_ID_ENUM_8100  /* ulProtocolId */
           },
           { /* aVlanTag[2] */
               5, /* ulPriority */
               0, /* ulVlanId */
               cOCTVC1_VLAN_PROTOCOL_ID_ENUM_8100  /* ulProtocolId */
           },
           { /* aVlanTag[3] */
               5, /* ulPriority */
               0, /* ulVlanId */
               cOCTVC1_VLAN_PROTOCOL_ID_ENUM_8100  /* ulProtocolId */
           }
       }
   },
   { /* LocalIpAddr */
       cOCTVC1_IP_VERSION_ENUM_INVALID, /* ulIpVersion */
       { /* aulIpAddress */
           0, /* aulIpAddress[0] */
           0, /* aulIpAddress[1] */
           0, /* aulIpAddress[2] */
           0  /* aulIpAddress[3] */
       }
   },
   cOCT_FALSE  /* ulEnableStatsFlag */
};

const tOCTVC1_CPP_MSG_RX_IP_PORT_OPEN_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_IP_PORT_OPEN_CMD =
    &buf_tOCTVC1_CPP_MSG_RX_IP_PORT_OPEN_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_RX_IP_PORT_OPEN_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_IP_PORT_OPEN_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_RX_IP_PORT_OPEN_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_RX_IP_PORT_OPEN_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_RX_IP_PORT_CLOSE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_RX_IP_PORT_CLOSE_CMD buf_tOCTVC1_CPP_MSG_RX_IP_PORT_CLOSE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_RX_IP_PORT_CLOSE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_RX_IP_PORT_CLOSE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hRxIpPort */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   }
};

const tOCTVC1_CPP_MSG_RX_IP_PORT_CLOSE_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_IP_PORT_CLOSE_CMD =
    &buf_tOCTVC1_CPP_MSG_RX_IP_PORT_CLOSE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_RX_IP_PORT_CLOSE_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_IP_PORT_CLOSE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_RX_IP_PORT_CLOSE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_RX_IP_PORT_CLOSE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_RX_IP_PORT_STATS_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_RX_IP_PORT_STATS_CMD buf_tOCTVC1_CPP_MSG_RX_IP_PORT_STATS_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_RX_IP_PORT_STATS_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_RX_IP_PORT_STATS_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   },
   0  /* ulResetStatsFlag */
};

const tOCTVC1_CPP_MSG_RX_IP_PORT_STATS_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_IP_PORT_STATS_CMD =
    &buf_tOCTVC1_CPP_MSG_RX_IP_PORT_STATS_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_RX_IP_PORT_STATS_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_IP_PORT_STATS_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_RX_IP_PORT_STATS_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_RX_IP_PORT_STATS_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_RX_TCP_PORT_OPEN_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_RX_TCP_PORT_OPEN_CMD buf_tOCTVC1_CPP_MSG_RX_TCP_PORT_OPEN_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_RX_TCP_PORT_OPEN_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_RX_TCP_PORT_OPEN_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* Vlan */
       0, /* ulNumVlanTag */
       { /* aVlanTag */
           { /* aVlanTag[0] */
               5, /* ulPriority */
               0, /* ulVlanId */
               cOCTVC1_VLAN_PROTOCOL_ID_ENUM_8100  /* ulProtocolId */
           },
           { /* aVlanTag[1] */
               5, /* ulPriority */
               0, /* ulVlanId */
               cOCTVC1_VLAN_PROTOCOL_ID_ENUM_8100  /* ulProtocolId */
           },
           { /* aVlanTag[2] */
               5, /* ulPriority */
               0, /* ulVlanId */
               cOCTVC1_VLAN_PROTOCOL_ID_ENUM_8100  /* ulProtocolId */
           },
           { /* aVlanTag[3] */
               5, /* ulPriority */
               0, /* ulVlanId */
               cOCTVC1_VLAN_PROTOCOL_ID_ENUM_8100  /* ulProtocolId */
           }
       }
   },
   { /* LocalIpAddr */
       cOCTVC1_IP_VERSION_ENUM_INVALID, /* ulIpVersion */
       { /* aulIpAddress */
           0, /* aulIpAddress[0] */
           0, /* aulIpAddress[1] */
           0, /* aulIpAddress[2] */
           0  /* aulIpAddress[3] */
       }
   },
   0, /* ulLocalTcpPort */
   cOCTVC1_CPP_TCP_SEARCH_TYPE_ENUM_NONE, /* ulCnctRoutingType */
   cOCT_FALSE  /* ulEnableStatsFlag */
};

const tOCTVC1_CPP_MSG_RX_TCP_PORT_OPEN_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_TCP_PORT_OPEN_CMD =
    &buf_tOCTVC1_CPP_MSG_RX_TCP_PORT_OPEN_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_RX_TCP_PORT_OPEN_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_TCP_PORT_OPEN_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_RX_TCP_PORT_OPEN_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_RX_TCP_PORT_OPEN_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_RX_TCP_PORT_CLOSE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_RX_TCP_PORT_CLOSE_CMD buf_tOCTVC1_CPP_MSG_RX_TCP_PORT_CLOSE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_RX_TCP_PORT_CLOSE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_RX_TCP_PORT_CLOSE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hRxTcpPort */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0  /* ulForceFlag */
};

const tOCTVC1_CPP_MSG_RX_TCP_PORT_CLOSE_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_TCP_PORT_CLOSE_CMD =
    &buf_tOCTVC1_CPP_MSG_RX_TCP_PORT_CLOSE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_RX_TCP_PORT_CLOSE_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_TCP_PORT_CLOSE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_RX_TCP_PORT_CLOSE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_RX_TCP_PORT_CLOSE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CMD buf_tOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   },
   0  /* ulResetStatsFlag */
};

const tOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CMD =
    &buf_tOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_RX_TCP_PORT_ACTIVATE_CNCT_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_RX_TCP_PORT_ACTIVATE_CNCT_CMD buf_tOCTVC1_CPP_MSG_RX_TCP_PORT_ACTIVATE_CNCT_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_RX_TCP_PORT_ACTIVATE_CNCT_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_RX_TCP_PORT_ACTIVATE_CNCT_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hRxTcpPort */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulRxTcpCnctId */
   0, /* ulRemovePktHeadersFlag */
   { /* RemoteIpAddr */
       cOCTVC1_IP_VERSION_ENUM_INVALID, /* ulIpVersion */
       { /* aulIpAddress */
           0, /* aulIpAddress[0] */
           0, /* aulIpAddress[1] */
           0, /* aulIpAddress[2] */
           0  /* aulIpAddress[3] */
       }
   },
   0, /* ulRemoteTcpPort */
   cOCT_FALSE  /* ulEnableStatsFlag */
};

const tOCTVC1_CPP_MSG_RX_TCP_PORT_ACTIVATE_CNCT_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_TCP_PORT_ACTIVATE_CNCT_CMD =
    &buf_tOCTVC1_CPP_MSG_RX_TCP_PORT_ACTIVATE_CNCT_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_RX_TCP_PORT_ACTIVATE_CNCT_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_TCP_PORT_ACTIVATE_CNCT_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_RX_TCP_PORT_ACTIVATE_CNCT_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_RX_TCP_PORT_ACTIVATE_CNCT_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_RX_TCP_PORT_DEACTIVATE_CNCT_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_RX_TCP_PORT_DEACTIVATE_CNCT_CMD buf_tOCTVC1_CPP_MSG_RX_TCP_PORT_DEACTIVATE_CNCT_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_RX_TCP_PORT_DEACTIVATE_CNCT_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_RX_TCP_PORT_DEACTIVATE_CNCT_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hRxTcpPort */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0  /* ulRxTcpCnctId */
};

const tOCTVC1_CPP_MSG_RX_TCP_PORT_DEACTIVATE_CNCT_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_TCP_PORT_DEACTIVATE_CNCT_CMD =
    &buf_tOCTVC1_CPP_MSG_RX_TCP_PORT_DEACTIVATE_CNCT_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_RX_TCP_PORT_DEACTIVATE_CNCT_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_TCP_PORT_DEACTIVATE_CNCT_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_RX_TCP_PORT_DEACTIVATE_CNCT_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_RX_TCP_PORT_DEACTIVATE_CNCT_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CNCT_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CNCT_CMD buf_tOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CNCT_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CNCT_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CNCT_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* SubObjectIdGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST, /* ulGetMode */
       0  /* ulSubObjectId */
   },
   0  /* ulResetStatsFlag */
};

const tOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CNCT_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CNCT_CMD =
    &buf_tOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CNCT_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CNCT_CMD *g_pOctDef_tOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CNCT_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CNCT_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CNCT_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_FORWARD_OPEN_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_FORWARD_OPEN_CMD buf_tOCTVC1_CPP_MSG_FORWARD_OPEN_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_FORWARD_OPEN_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_FORWARD_OPEN_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hDestObj */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulDestObjPort */
   cOCTVC1_FIFO_ID_INVALID, /* ulDestObjFifoId */
   { /* DestMacAddress */
       { /* abyReserved */
           0, /* abyReserved[0] */
           0  /* abyReserved[1] */
       },
       { /* abyMacAddress */
           0, /* abyMacAddress[0] */
           0, /* abyMacAddress[1] */
           0, /* abyMacAddress[2] */
           0, /* abyMacAddress[3] */
           0, /* abyMacAddress[4] */
           0  /* abyMacAddress[5] */
       }
   },
   { /* SrcMacAddress */
       { /* abyReserved */
           0, /* abyReserved[0] */
           0  /* abyReserved[1] */
       },
       { /* abyMacAddress */
           0, /* abyMacAddress[0] */
           0, /* abyMacAddress[1] */
           0, /* abyMacAddress[2] */
           0, /* abyMacAddress[3] */
           0, /* abyMacAddress[4] */
           0  /* abyMacAddress[5] */
       }
   }
};

const tOCTVC1_CPP_MSG_FORWARD_OPEN_CMD *g_pOctDef_tOCTVC1_CPP_MSG_FORWARD_OPEN_CMD =
    &buf_tOCTVC1_CPP_MSG_FORWARD_OPEN_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_FORWARD_OPEN_CMD *g_pOctDef_tOCTVC1_CPP_MSG_FORWARD_OPEN_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_FORWARD_OPEN_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_FORWARD_OPEN_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_FORWARD_CLOSE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_FORWARD_CLOSE_CMD buf_tOCTVC1_CPP_MSG_FORWARD_CLOSE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_FORWARD_CLOSE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_FORWARD_CLOSE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hForward */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   }
};

const tOCTVC1_CPP_MSG_FORWARD_CLOSE_CMD *g_pOctDef_tOCTVC1_CPP_MSG_FORWARD_CLOSE_CMD =
    &buf_tOCTVC1_CPP_MSG_FORWARD_CLOSE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_FORWARD_CLOSE_CMD *g_pOctDef_tOCTVC1_CPP_MSG_FORWARD_CLOSE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_FORWARD_CLOSE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_FORWARD_CLOSE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_FORWARD_STATS_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_FORWARD_STATS_CMD buf_tOCTVC1_CPP_MSG_FORWARD_STATS_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_FORWARD_STATS_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_FORWARD_STATS_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   },
   0  /* ulResetStatsFlag */
};

const tOCTVC1_CPP_MSG_FORWARD_STATS_CMD *g_pOctDef_tOCTVC1_CPP_MSG_FORWARD_STATS_CMD =
    &buf_tOCTVC1_CPP_MSG_FORWARD_STATS_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_FORWARD_STATS_CMD *g_pOctDef_tOCTVC1_CPP_MSG_FORWARD_STATS_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_FORWARD_STATS_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_FORWARD_STATS_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_FORWARD_INFO_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_FORWARD_INFO_CMD buf_tOCTVC1_CPP_MSG_FORWARD_INFO_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_FORWARD_INFO_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_FORWARD_INFO_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   },
   cOCTVC1_CPP_DEST_INFO_ENUM_OBJ_FIRST, /* ulGetType */
   { /* hDestObj */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulDestObjPort */
   cOCTVC1_FIFO_ID_INVALID, /* ulDestObjFifoId */
   { /* DestMacAddress */
       { /* abyReserved */
           0, /* abyReserved[0] */
           0  /* abyReserved[1] */
       },
       { /* abyMacAddress */
           0, /* abyMacAddress[0] */
           0, /* abyMacAddress[1] */
           0, /* abyMacAddress[2] */
           0, /* abyMacAddress[3] */
           0, /* abyMacAddress[4] */
           0  /* abyMacAddress[5] */
       }
   }
};

const tOCTVC1_CPP_MSG_FORWARD_INFO_CMD *g_pOctDef_tOCTVC1_CPP_MSG_FORWARD_INFO_CMD =
    &buf_tOCTVC1_CPP_MSG_FORWARD_INFO_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_FORWARD_INFO_CMD *g_pOctDef_tOCTVC1_CPP_MSG_FORWARD_INFO_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_FORWARD_INFO_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_FORWARD_INFO_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_MODULE_ADD_DEST_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_MODULE_ADD_DEST_CMD buf_tOCTVC1_CPP_MSG_MODULE_ADD_DEST_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_MODULE_ADD_DEST_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_MODULE_ADD_DEST_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hCppObj */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulCppObjPort */
   { /* hDestObj */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulDestObjPort */
   cOCTVC1_FIFO_ID_INVALID, /* ulDestObjFifoId */
   { /* DestMacAddress */
       { /* abyReserved */
           0, /* abyReserved[0] */
           0  /* abyReserved[1] */
       },
       { /* abyMacAddress */
           0, /* abyMacAddress[0] */
           0, /* abyMacAddress[1] */
           0, /* abyMacAddress[2] */
           0, /* abyMacAddress[3] */
           0, /* abyMacAddress[4] */
           0  /* abyMacAddress[5] */
       }
   },
   { /* SrcMacAddress */
       { /* abyReserved */
           0, /* abyReserved[0] */
           0  /* abyReserved[1] */
       },
       { /* abyMacAddress */
           0, /* abyMacAddress[0] */
           0, /* abyMacAddress[1] */
           0, /* abyMacAddress[2] */
           0, /* abyMacAddress[3] */
           0, /* abyMacAddress[4] */
           0  /* abyMacAddress[5] */
       }
   }
};

const tOCTVC1_CPP_MSG_MODULE_ADD_DEST_CMD *g_pOctDef_tOCTVC1_CPP_MSG_MODULE_ADD_DEST_CMD =
    &buf_tOCTVC1_CPP_MSG_MODULE_ADD_DEST_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_MODULE_ADD_DEST_CMD *g_pOctDef_tOCTVC1_CPP_MSG_MODULE_ADD_DEST_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_MODULE_ADD_DEST_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_MODULE_ADD_DEST_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_MODULE_REMOVE_DEST_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_MODULE_REMOVE_DEST_CMD buf_tOCTVC1_CPP_MSG_MODULE_REMOVE_DEST_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_MODULE_REMOVE_DEST_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_MODULE_REMOVE_DEST_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   cOCTVC1_CPP_DEST_REMOVE_MODE_ENUM_SPECIFIC, /* ulRemoveMode */
   { /* hCppObj */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulCppObjPort */
   { /* hDestObj */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulDestObjPort */
   cOCTVC1_FIFO_ID_INVALID, /* ulDestObjFifoId */
   { /* DestMacAddress */
       { /* abyReserved */
           0, /* abyReserved[0] */
           0  /* abyReserved[1] */
       },
       { /* abyMacAddress */
           0, /* abyMacAddress[0] */
           0, /* abyMacAddress[1] */
           0, /* abyMacAddress[2] */
           0, /* abyMacAddress[3] */
           0, /* abyMacAddress[4] */
           0  /* abyMacAddress[5] */
       }
   }
};

const tOCTVC1_CPP_MSG_MODULE_REMOVE_DEST_CMD *g_pOctDef_tOCTVC1_CPP_MSG_MODULE_REMOVE_DEST_CMD =
    &buf_tOCTVC1_CPP_MSG_MODULE_REMOVE_DEST_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_MODULE_REMOVE_DEST_CMD *g_pOctDef_tOCTVC1_CPP_MSG_MODULE_REMOVE_DEST_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_MODULE_REMOVE_DEST_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_MODULE_REMOVE_DEST_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_CPP_MSG_MODULE_INFO_DEST_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_CPP_MSG_MODULE_INFO_DEST_CMD buf_tOCTVC1_CPP_MSG_MODULE_INFO_DEST_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_CPP_MSG_MODULE_INFO_DEST_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_CPP_MSG_MODULE_INFO_DEST_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   cOCTVC1_CPP_DEST_INFO_ENUM_OBJ_FIRST, /* ulGetType */
   { /* hCppObj */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulCppObjPort */
   { /* hDestObj */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulDestObjPort */
   cOCTVC1_FIFO_ID_INVALID, /* ulDestObjFifoId */
   { /* DestMacAddress */
       { /* abyReserved */
           0, /* abyReserved[0] */
           0  /* abyReserved[1] */
       },
       { /* abyMacAddress */
           0, /* abyMacAddress[0] */
           0, /* abyMacAddress[1] */
           0, /* abyMacAddress[2] */
           0, /* abyMacAddress[3] */
           0, /* abyMacAddress[4] */
           0  /* abyMacAddress[5] */
       }
   }
};

const tOCTVC1_CPP_MSG_MODULE_INFO_DEST_CMD *g_pOctDef_tOCTVC1_CPP_MSG_MODULE_INFO_DEST_CMD =
    &buf_tOCTVC1_CPP_MSG_MODULE_INFO_DEST_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_CPP_MSG_MODULE_INFO_DEST_CMD *g_pOctDef_tOCTVC1_CPP_MSG_MODULE_INFO_DEST_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_CPP_MSG_MODULE_INFO_DEST_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_CPP_MSG_MODULE_INFO_DEST_CMD; \
    }


#endif /* __OCTVC1_CPP_DEFAULT_H__ */


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: octvocsamples_net_api_stats.c

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:
    
    Vocallo Network (NET) API statistics.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 36823 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/***************************  INCLUDE FILES  *********************************/

#include <stdio.h>
#include <string.h>

/* Vocallo API header files */
#include "vocallo/net/octvc1_net_api.h"
#include "vocallo/net/octvc1_net_api_swap.h"
#include "vocallo/net/octvc1_net_default.h"
#include "vocallo/pkt_api/octvc1_pkt_api.h"
#include "vocallo/pkt_api/octvc1_pkt_api_default.h"

/* Octasic applications' common header files */
#include "oct_common_macro.h"

/* Vocallo samples' common header files */
#include "octvocsamples_hexdump.h"
#include "octvocsamples_net_api_stats.h"
#include "octvocsamples_string_utils.h"

/***************************  PRIVATE FUNCTIONS  *****************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       PrintSrtpKeyInfo

Description:    Prints the information of SRTP keys.

Note:           See the Vocallo Network (NET) API documentation for the
                tOCTVC1_NET_SRTP_KEY_ENTRY structure.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static void PrintSrtpKeyInfo(const tOCTVC1_NET_SRTP_KEY_ENTRY f_aSrtpKeyList[],
                             tOCT_UINT32                      f_ulSrtpKeyNum)
{
    char        szBuffer[32];
    tOCT_UINT32 i;

    for (i = 0; i < f_ulSrtpKeyNum; i++)
    {
        printf("|  SRTP Key %u\n", i);
        printf("|   MasterKeyBitSize          : %u\n", f_aSrtpKeyList[i].ulMasterKeyBitSize);
        printf("|   MasterKey                 :\n");
        OctVocSamplesHexDump(f_aSrtpKeyList[i].abyMasterKey, cOCTVC1_NET_MAX_SRTP_MASTER_KEY_BYTE_SIZE, "|    ", NULL);
        printf("|   MasterSaltBitSize         : %u\n", f_aSrtpKeyList[i].ulMasterSaltBitSize);
        printf("|   MasterSalt                :\n");
        OctVocSamplesHexDump(f_aSrtpKeyList[i].abyMasterSalt, cOCTVC1_NET_MAX_SRTP_MASTER_SALT_KEY_BYTE_SIZE, "|    ", NULL);
        printf("|   KeyDerivationRateLog2     : %u\n", f_aSrtpKeyList[i].ulKeyDerivationRateLog2);
        mOCT_UINT64TOA(szBuffer, f_aSrtpKeyList[i].aulRtpMasterKeyMaxLifeTime);
        printf("|   RtpMasterKeyMaxLifeTime   : %s\n", szBuffer);
        mOCT_UINT64TOA(szBuffer, f_aSrtpKeyList[i].aulRtpMasterKeyFromLifeTime);
        printf("|   RtpMasterKeyFromLifeTime  : %s\n", szBuffer);
        mOCT_UINT64TOA(szBuffer, f_aSrtpKeyList[i].aulRtpMasterKeyToLifeTime);
        printf("|   RtpMasterKeyToLifeTime    : %s\n", szBuffer);
        mOCT_UINT64TOA(szBuffer, f_aSrtpKeyList[i].aulRtpReKeyEventThreshold);
        printf("|   RtpReKeyEventThreshold    : %s\n", szBuffer);
        printf("|   RtcpMasterKeyMaxLifeTime  : %u\n", f_aSrtpKeyList[i].ulRtcpMasterKeyMaxLifeTime);
        printf("|   RtcpMasterKeyFromLifeTime : %u\n", f_aSrtpKeyList[i].ulRtcpMasterKeyFromLifeTime);
        printf("|   RtcpMasterKeyToLifeTime   : %u\n", f_aSrtpKeyList[i].ulRtcpMasterKeyToLifeTime);
        printf("|   RtcpReKeyEventThreshold   : %u\n", f_aSrtpKeyList[i].ulRtcpReKeyEventThreshold);
        printf("|   MkiValue                  :\n");
        OctVocSamplesHexDump(f_aSrtpKeyList[i].abyMkiValue, cOCTVC1_NET_MAX_SRTP_MKI_VALUE_BYTE_SIZE, "|    ", NULL);
    }
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       PrintSrtpStreamInfo

Description:    Prints the information of a SRTP stream.

Note:           See the Vocallo Network (NET) API documentation for the
                tOCTVC1_NET_SRTP_STREAM_CONFIG structure.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static void PrintSrtpStreamInfo(const tOCTVC1_NET_SRTP_STREAM_CONFIG *f_pSrtpStreamConfig)
{
    printf("|  CryptoTransform            : %u\n", f_pSrtpStreamConfig->ulCryptoTransform);
    printf("|  AuthTransform              : %u\n", f_pSrtpStreamConfig->ulAuthTransform);
    printf("|  AuthTagBitSize             : %u\n", f_pSrtpStreamConfig->ulAuthTagBitSize);
    printf("|  MkiByteSize                : %u\n", f_pSrtpStreamConfig->ulMkiByteSize);
    printf("|  SessionCryptoKeyBitSize    : %u\n", f_pSrtpStreamConfig->ulSessionCryptoKeyBitSize);
    printf("|  SessionSaltKeyBitSize      : %u\n", f_pSrtpStreamConfig->ulSessionSaltKeyBitSize);
    printf("|  SessionAuthKeyBitSize      : %u\n", f_pSrtpStreamConfig->ulSessionAuthKeyBitSize);    
    printf("|  InitialRoc                 : %u\n", f_pSrtpStreamConfig->ulInitialRoc);
    printf("|  SrtpServiceMask            : 0x%08x\n", f_pSrtpStreamConfig->ulSrtpServiceMask);
    printf("|  SrtcpServiceMask           : 0x%08x\n", f_pSrtpStreamConfig->ulSrtcpServiceMask);
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       PrintSrtpStreamStats

Description:    Prints the statistics of a SRTP stream.

Note:           See the Vocallo Network (NET) API documentation for the
                tOCTVC1_NET_SRTP_STREAM_STATS structure.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static void PrintSrtpStreamStats(const tOCTVC1_NET_SRTP_STREAM_STATS *f_pSrtpStreamStats)
{
    char        szBuffer[32];
    tOCT_UINT32 i;

    printf("|  SrtpState                : %u\n", f_pSrtpStreamStats->ulSrtpState);
    printf("|  Ssrc                     : %u\n", f_pSrtpStreamStats->ulSsrc);
    printf("|  LastRoc                  : %u\n", f_pSrtpStreamStats->ulLastRoc);
    printf("|  LastSeq                  : %u\n", f_pSrtpStreamStats->ulLastSeq);
    printf("|  LastSrtcpIndex           : %u\n", f_pSrtpStreamStats->ulLastSrtcpIndex);
    mOCT_UINT64TOA(szBuffer, f_pSrtpStreamStats->aulTotalSrtpPktCnt);
    printf("|  TotalSrtpPktCnt          : %s\n", szBuffer);
    mOCT_UINT64TOA(szBuffer, f_pSrtpStreamStats->aulTotalSrtcpPktCnt);
    printf("|  TotalSrtcpPktCnt         : %s\n", szBuffer);
    printf("|  UnAuthPktCnt             : %u\n", f_pSrtpStreamStats->ulUnAuthPktCnt);
    printf("|  ReplayPktCnt             : %u\n", f_pSrtpStreamStats->ulReplayPktCnt);
    printf("|  ReKeyCnt                 : %u\n", f_pSrtpStreamStats->ulReKeyCnt);            
    printf("|  ActiveKeyIdx             : %u\n", f_pSrtpStreamStats->ulActiveKeyIdx);
    for (i = 0; i < f_pSrtpStreamStats->ulSrtpKeyNum; i++)
    {
        printf("|  SRTP Key %u\n", i);
        printf("|   KeyState                : %u\n", f_pSrtpStreamStats->aSrtpKeyStats[i].ulKeyState);
        mOCT_UINT64TOA(szBuffer, f_pSrtpStreamStats->aSrtpKeyStats[i].aulSrtpPacketCnt);
        printf("|   SrtpPacketCnt           : %s\n", szBuffer);
        printf("|   SrtcpPacketCnt          : %u\n", f_pSrtpStreamStats->aSrtpKeyStats[i].ulSrtcpPacketCnt);
    }
}

/***************************  PUBLIC FUNCTIONS  ******************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintEthLinkInfo

Description:    Prints the information of an Ethernet link.

Note:           See the Vocallo Network (NET) API documentation for the
                cOCTVC1_NET_MSG_ETH_LINK_INFO_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintEthLinkInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                          tOCTVC1_HANDLE             *f_phEthLink,
                                          tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_NET_MSG_ETH_LINK_INFO_CMD EthLinkInfoCmd;
    tOCTVC1_NET_MSG_ETH_LINK_INFO_RSP EthLinkInfoRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS CmdExecuteParms;
    char                              szIpAddr[40];
    tOCT_UINT32                       ulResult;
    tOCT_UINT32                       i;

    /*
     * Prepare command data.
     */
    mOCTVC1_NET_MSG_ETH_LINK_INFO_CMD_DEF(&EthLinkInfoCmd);
    EthLinkInfoCmd.ObjectGet.hObject   = *f_phEthLink;
    EthLinkInfoCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_NET_MSG_ETH_LINK_INFO_CMD_SWAP(&EthLinkInfoCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &EthLinkInfoCmd;
    CmdExecuteParms.pRsp           = &EthLinkInfoRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(EthLinkInfoRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_NET_MSG_ETH_LINK_INFO_RSP_SWAP(&EthLinkInfoRsp);

    /*
     * Print the information.
     */
    printf("+-- ETHERNET LINK INFORMATION (%08x-%08x-%08x) -------------------\n",
            EthLinkInfoRsp.ObjectGet.hObject.aulHandle[0],
            EthLinkInfoRsp.ObjectGet.hObject.aulHandle[1],
            EthLinkInfoRsp.ObjectGet.hObject.aulHandle[2]);
    printf("| EthPort                      : %u\n", EthLinkInfoRsp.ulEthPort);
	printf("| InternalLoopbackFlag         : %u\n", EthLinkInfoRsp.ulInternalLoopbackFlag);
	printf("| MacAddrResolutionEnableFlag  : %u\n", EthLinkInfoRsp.ulMacAddrResolutionEnableFlag);
    printf("| SolicitationReplyEnableFlag  : %u\n", EthLinkInfoRsp.ulSolicitationReplyEnableFlag);
	printf("| IcmpRedirectEnableFlag       : %u\n", EthLinkInfoRsp.ulIcmpRedirectEnableFlag);
    printf("| TxPauseFlag                  : %u\n", EthLinkInfoRsp.ulTxPauseFlag);
    printf("| IPv4 Configuration\n");
    printf("|  EnableFlag                  : %u\n", EthLinkInfoRsp.IPv4.ulEnableFlag);
    printf("|  AddrAutoconfigMode          : %u\n", EthLinkInfoRsp.IPv4.ulAddrAutoconfigMode);
    printf("|  ARPRefreshTimeMs            : %u ms\n", EthLinkInfoRsp.IPv4.ulARPRefreshTimeMs);
    printf("|  ARPReplyTimeMs              : %u ms\n", EthLinkInfoRsp.IPv4.ulARPReplyTimeMs);
    printf("|  ARPUnusedTimeMs             : %u ms\n", EthLinkInfoRsp.IPv4.ulARPUnusedTimeMs);
    printf("|  ARPReqCreateCnt             : %u\n", EthLinkInfoRsp.IPv4.ulARPReqCreateCnt);
    printf("|  ARPReqRefreshCnt            : %u\n", EthLinkInfoRsp.IPv4.ulARPReqRefreshCnt);
    printf("|  ARPReqRefreshBroadcastCnt   : %u\n", EthLinkInfoRsp.IPv4.ulARPReqRefreshBroadcastCnt);
    printf("|  ARPReqDupAddrCnt            : %u\n", EthLinkInfoRsp.IPv4.ulARPReqDupAddrCnt);
    printf("|  ARPDupAddrDefenseType       : %u\n", EthLinkInfoRsp.IPv4.ulARPDupAddrDefenseType);
    printf("|  ARPDupAddrDefenseTime       : %u\n", EthLinkInfoRsp.IPv4.ulARPDupAddrDefenseTime);
    printf("|  GARPRequestCnt              : %u\n", EthLinkInfoRsp.IPv4.ulGARPRequestCnt);
    printf("| IPv6 Configuration\n");
    printf("|  EnableFlag                  : %u\n", EthLinkInfoRsp.IPv6.ulEnableFlag);
    printf("|  CreateLoopbackEntryFlag     : %u\n", EthLinkInfoRsp.IPv6.ulCreateLoopbackEntryFlag);    
    printf("|  AddrAutoconfigMode          : %u\n", EthLinkInfoRsp.IPv6.ulAddrAutoconfigMode);
    printf("|  NDPBaseReachableTimeMs      : %u ms\n", EthLinkInfoRsp.IPv6.ulNDPBaseReachableTimeMs);
    printf("|  NDPRetransTimeMs            : %u ms\n", EthLinkInfoRsp.IPv6.ulNDPRetransTimeMs);
    printf("|  NDPUnusedTimeMs             : %u ms\n", EthLinkInfoRsp.IPv6.ulNDPUnusedTimeMs);
    printf("|  NDPSolicitCreateCnt         : %u\n", EthLinkInfoRsp.IPv6.ulNDPSolicitCreateCnt);
    printf("|  NDPSolicitDupAddrCnt        : %u\n", EthLinkInfoRsp.IPv6.ulNDPSolicitDupAddrCnt);
    printf("|  NDPSolicitProbeCnt          : %u\n", EthLinkInfoRsp.IPv6.ulNDPSolicitProbeCnt);
    printf("|  NDPSolicitProbeMulticastCnt : %u\n", EthLinkInfoRsp.IPv6.ulNDPSolicitProbeMulticastCnt);
    printf("|  NDPSolicitRouterCnt         : %u\n", EthLinkInfoRsp.IPv6.ulNDPSolicitRouterCnt);
    printf("| 802.1pQ Configuration\n");
    printf("|  EnableFlag                  : %u\n", EthLinkInfoRsp.Eth802_1PQ.ulEnableFlag);
    printf("|  DefaultUserPriority         : 0x%08x\n", EthLinkInfoRsp.Eth802_1PQ.ulDefaultUserPriority);
    printf("|  VlanId                      : 0x%08x\n", EthLinkInfoRsp.Eth802_1PQ.ulVlanId);
	printf("| UserEventId                  : %u\n", EthLinkInfoRsp.ulUserEventId);
    printf("| EventMask                    : %u\n", EthLinkInfoRsp.ulEventMask);
    printf("| EventDestObj                 : %08x-%08x-%08x\n", EthLinkInfoRsp.hEventDestObj.aulHandle[0], 
                                                                EthLinkInfoRsp.hEventDestObj.aulHandle[1],
                                                                EthLinkInfoRsp.hEventDestObj.aulHandle[2]);
    printf("| EventDestObjPort             : %u\n", EthLinkInfoRsp.ulEventDestObjPort);
    printf("| EventDestObjFifoId           : %u\n", EthLinkInfoRsp.ulEventDestObjFifoId);
    for (i = 0; i < EthLinkInfoRsp.ulNumGateway; i++)
    {
        printf("| Gateway %u\n", i);
        OctVocSamplesIpAddr2Str(szIpAddr, &EthLinkInfoRsp.aGateway[i].IpAddress);
        printf("|  IpAddress                   : %s\n", szIpAddr);
        printf("|  LifetimeSec                 : %u s\n", EthLinkInfoRsp.aGateway[i].ulLifetimeSec);
    }
    for (i = 0; i < EthLinkInfoRsp.ulNumIPv6Prefix; i++)
    {
        printf("| IPv6 Prefix %u\n", i);
        OctVocSamplesIpAddr2Str(szIpAddr, &EthLinkInfoRsp.aIPv6Prefix[i].IPv6Prefix.IpAddress);
        printf("|  IpAddress                   : %s\n", szIpAddr);
        printf("|  BitLength                   : %u\n", EthLinkInfoRsp.aIPv6Prefix[i].IPv6Prefix.ulBitLength);
        printf("|  OnLinkFlag                  : %u\n", EthLinkInfoRsp.aIPv6Prefix[i].ulOnLinkFlag);
        printf("|  AddrAutoConfigFlag          : %u\n", EthLinkInfoRsp.aIPv6Prefix[i].ulAddrAutoConfigFlag);
        printf("|  ValidLifetimeSec            : %u s\n", EthLinkInfoRsp.aIPv6Prefix[i].ulValidLifetimeSec);
        printf("|  PreferredLifetimeSec        : %u s\n", EthLinkInfoRsp.aIPv6Prefix[i].ulPreferredLifetimeSec);
    }
    printf("\n");

    *f_phEthLink  = EthLinkInfoRsp.ObjectGet.hObject;
    *f_pulGetMode = EthLinkInfoRsp.ObjectGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintEthLinkStats

Description:    Prints the statistics of an Ethernet link.

Note:           See the Vocallo Network (NET) API documentation for the
                cOCTVC1_NET_MSG_ETH_LINK_STATS_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintEthLinkStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                           tOCTVC1_HANDLE             *f_phEthLink,
                                           tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_NET_MSG_ETH_LINK_STATS_CMD EthLinkStatsCmd;
    tOCTVC1_NET_MSG_ETH_LINK_STATS_RSP EthLinkStatsRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS  CmdExecuteParms;
    tOCT_UINT32                        ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_NET_MSG_ETH_LINK_STATS_CMD_DEF(&EthLinkStatsCmd);
    EthLinkStatsCmd.ObjectGet.hObject   = *f_phEthLink;
    EthLinkStatsCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_NET_MSG_ETH_LINK_STATS_CMD_SWAP(&EthLinkStatsCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &EthLinkStatsCmd;
    CmdExecuteParms.pRsp           = &EthLinkStatsRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(EthLinkStatsRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_NET_MSG_ETH_LINK_STATS_RSP_SWAP(&EthLinkStatsRsp);

    /*
     * Print the information.
     */
    printf("+-- ETHERNET LINK STATISTICS (%08x-%08x-%08x) --------------------\n",
            EthLinkStatsRsp.ObjectGet.hObject.aulHandle[0],
            EthLinkStatsRsp.ObjectGet.hObject.aulHandle[1],
            EthLinkStatsRsp.ObjectGet.hObject.aulHandle[2]);
    printf("| RxPktCntARP     : %u\n", EthLinkStatsRsp.ulRxPktCntARP);
    printf("| RxPktCntICMPv4  : %u\n", EthLinkStatsRsp.ulRxPktCntICMPv4);
    printf("| RxPktCntICMPv6  : %u\n", EthLinkStatsRsp.ulRxPktCntICMPv6);
    printf("| TxPktCntARP     : %u\n", EthLinkStatsRsp.ulTxPktCntARP);
    printf("| TxPktCntICMPv4  : %u\n", EthLinkStatsRsp.ulTxPktCntICMPv4);
    printf("| TxPktCntICMPv6  : %u\n", EthLinkStatsRsp.ulTxPktCntICMPv6);
    printf("| RxErrCntARP     : %u\n", EthLinkStatsRsp.ulRxErrCntARP);
    printf("| RxErrCntICMPv4  : %u\n", EthLinkStatsRsp.ulRxErrCntICMPv4);
    printf("| RxErrCntICMPv6  : %u\n", EthLinkStatsRsp.ulRxErrCntICMPv6);
    printf("| RxErrCntUnknown : %u\n", EthLinkStatsRsp.ulRxErrCntUnknown);
    printf("| ApiEventCnt     : %u\n", EthLinkStatsRsp.ulApiEventCnt);
    printf("\n");

    *f_phEthLink  = EthLinkStatsRsp.ObjectGet.hObject;
    *f_pulGetMode = EthLinkStatsRsp.ObjectGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintLocalHostInfo

Description:    Prints the information of a local host.

Note:           See the Vocallo Network (NET) API documentation for the
                cOCTVC1_NET_MSG_LOCAL_HOST_INFO_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintLocalHostInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                            tOCTVC1_HANDLE             *f_phLocalHost,
                                            tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_NET_MSG_LOCAL_HOST_INFO_CMD LocalHostInfoCmd;
    tOCTVC1_NET_MSG_LOCAL_HOST_INFO_RSP LocalHostInfoRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS   CmdExecuteParms;
    char                                szIpAddr[40];
    tOCT_UINT32                         ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_NET_MSG_LOCAL_HOST_INFO_CMD_DEF(&LocalHostInfoCmd);
    LocalHostInfoCmd.ObjectGet.hObject   = *f_phLocalHost;
    LocalHostInfoCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_NET_MSG_LOCAL_HOST_INFO_CMD_SWAP(&LocalHostInfoCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &LocalHostInfoCmd;
    CmdExecuteParms.pRsp           = &LocalHostInfoRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(LocalHostInfoRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_NET_MSG_LOCAL_HOST_INFO_RSP_SWAP(&LocalHostInfoRsp);

    /*
     * Print the information.
     */
    printf("+-- LOCAL HOST INFORMATION (%08x-%08x-%08x) ----------------------\n",
            LocalHostInfoRsp.ObjectGet.hObject.aulHandle[0],
            LocalHostInfoRsp.ObjectGet.hObject.aulHandle[1],
            LocalHostInfoRsp.ObjectGet.hObject.aulHandle[2]);
    printf("| AddrAutoConfigFlag : %u\n", LocalHostInfoRsp.ulAddrAutoConfigFlag);
    OctVocSamplesIpAddr2Str(szIpAddr, &LocalHostInfoRsp.IpAddress);
    printf("| IpAddress          : %s\n", szIpAddr);
    OctVocSamplesIpAddr2Str(szIpAddr, &LocalHostInfoRsp.NetworkMask);
    printf("| NetworkMask        : %s\n", szIpAddr);
    printf("| Link               : %08x-%08x-%08x\n",
            LocalHostInfoRsp.hLink.aulHandle[0],
            LocalHostInfoRsp.hLink.aulHandle[1],
            LocalHostInfoRsp.hLink.aulHandle[2]);
    printf("| AddrStatus         : %u\n", LocalHostInfoRsp.ulAddrStatus);
    printf("| UserEventId        : 0x%08x\n", LocalHostInfoRsp.ulUserEventId);
    printf("| EventThrottle      : 0x%08x\n", LocalHostInfoRsp.ulEventThrottle);
    printf("| EventMask          : 0x%08x\n", LocalHostInfoRsp.ulEventMask);
    printf("| EventDestObj       : %08x-%08x-%08x\n",
            LocalHostInfoRsp.hEventDestObj.aulHandle[0],
            LocalHostInfoRsp.hEventDestObj.aulHandle[1],
            LocalHostInfoRsp.hEventDestObj.aulHandle[2]);
    printf("| EventDestObjPort   : 0x%08x\n", LocalHostInfoRsp.ulEventDestObjPort);
    printf("| EventDestObjFifoId : 0x%08x\n", LocalHostInfoRsp.ulEventDestObjFifoId);
    printf("\n");

    *f_phLocalHost = LocalHostInfoRsp.ObjectGet.hObject;
    *f_pulGetMode  = LocalHostInfoRsp.ObjectGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintModuleNetConfigInfo

Description:    Prints the NET API module configuration parameters.

Note:           See the Vocallo Network (NET) API documentation for the
                cOCTVC1_NET_MSG_MODULE_GET_CONFIG_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintModuleNetConfigInfo(tPOCTVC1_PKT_API_SESS f_pPktApiSess)
{
    tOCTVC1_NET_MSG_MODULE_GET_CONFIG_CMD ModuleGetConfigCmd;
    tOCTVC1_NET_MSG_MODULE_GET_CONFIG_RSP ModuleGetConfigRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS     CmdExecuteParms;
    tOCT_UINT32                           ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_NET_MSG_MODULE_GET_CONFIG_CMD_DEF(&ModuleGetConfigCmd);
    mOCTVC1_NET_MSG_MODULE_GET_CONFIG_CMD_SWAP(&ModuleGetConfigCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &ModuleGetConfigCmd;
    CmdExecuteParms.pRsp           = &ModuleGetConfigRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(ModuleGetConfigRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_NET_MSG_MODULE_GET_CONFIG_RSP_SWAP(&ModuleGetConfigRsp);

    /*
     * Print the information.
     */
    printf("+-- MODULE CONFIGURATION INFORMATION -----------------------------------------\n");
    printf("| Static Parameters\n");
    printf("|  MaxRtpMember   : %u\n", ModuleGetConfigRsp.Static.ulMaxRtpMember);
    printf("|  MaxRtpSession  : %u\n", ModuleGetConfigRsp.Static.ulMaxRtpSession);
    printf("|  MaxLocalIpHost : %u\n", ModuleGetConfigRsp.Static.ulMaxLocalIpHost);
    printf("\n");

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintRtpSessionInfo

Description:    Prints the information of a RTP session.

Note:           See the Vocallo Network (NET) API documentation for the
                cOCTVC1_NET_MSG_RTP_SESSION_INFO_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintRtpSessionInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                             tOCTVC1_HANDLE             *f_phRtpSession,
                                             tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_NET_MSG_RTP_SESSION_INFO_CMD RtpSessionInfoCmd;
    tOCTVC1_NET_MSG_RTP_SESSION_INFO_RSP RtpSessionInfoRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
    tOCT_UINT32                          ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_NET_MSG_RTP_SESSION_INFO_CMD_DEF(&RtpSessionInfoCmd);
    RtpSessionInfoCmd.ObjectGet.hObject   = *f_phRtpSession;
    RtpSessionInfoCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_NET_MSG_RTP_SESSION_INFO_CMD_SWAP(&RtpSessionInfoCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &RtpSessionInfoCmd;
    CmdExecuteParms.pRsp           = &RtpSessionInfoRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionInfoRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_NET_MSG_RTP_SESSION_INFO_RSP_SWAP(&RtpSessionInfoRsp);

    /*
     * Print the information.
     */
    printf("+-- RTP SESSION INFORMATION (%08x-%08x-%08x) ---------------------\n",
            RtpSessionInfoRsp.ObjectGet.hObject.aulHandle[0],
            RtpSessionInfoRsp.ObjectGet.hObject.aulHandle[1],
            RtpSessionInfoRsp.ObjectGet.hObject.aulHandle[2]);
    printf("| LocalHost                : %08x-%08x-%08x\n",
            RtpSessionInfoRsp.hLocalHost.aulHandle[0],
            RtpSessionInfoRsp.hLocalHost.aulHandle[1],
            RtpSessionInfoRsp.hLocalHost.aulHandle[2]);
    printf("| FifoId                   : 0x%08x\n", RtpSessionInfoRsp.ulFifoId);
    printf("| RtpEventMask             : 0x%08x\n", RtpSessionInfoRsp.ulRtpEventMask);
    printf("| RtcpEventMask            : 0x%08x\n", RtpSessionInfoRsp.ulRtcpEventMask);
    printf("| SrtpEventMask            : 0x%08x\n", RtpSessionInfoRsp.ulSrtpEventMask);
    printf("| UserEventId              : 0x%08x\n", RtpSessionInfoRsp.ulUserEventId);
    printf("| InitialOperationMode     : %u\n", RtpSessionInfoRsp.ulInitialOperationMode);
    printf("| SenderMaxPendingTimeSec  : %u s\n", RtpSessionInfoRsp.ulSenderMaxPendingTimeSec);
    printf("| SenderMaxInactiveTimeSec : %u s\n", RtpSessionInfoRsp.ulSenderMaxInactiveTimeSec);
    printf("| RtcpEnableFlag           : %u\n", RtpSessionInfoRsp.ulRtcpEnableFlag);
    printf("| RtpSessionBandwidth      : %u\n", RtpSessionInfoRsp.ulRtpSessionBandwidth);
    printf("| HighFractionLost         : %u\n", RtpSessionInfoRsp.ulHighFractionLost);
    printf("| HighCumulativePacketLost : %u\n", RtpSessionInfoRsp.ulHighCumulativePacketLost);
    printf("| HighJitter               : %u\n", RtpSessionInfoRsp.ulHighJitter);
    printf("| HighRoundTripTime        : %u ms\n", RtpSessionInfoRsp.ulHighRoundTripTime);
    printf("| LowFractionLost          : %u\n", RtpSessionInfoRsp.ulLowFractionLost);
    printf("| LowJitter                : %u\n", RtpSessionInfoRsp.ulLowJitter);
    printf("| LowRoundTripTime         : %u ms\n", RtpSessionInfoRsp.ulLowRoundTripTime);
    printf("| EventDestObj             : %08x-%08x-%08x\n",
            RtpSessionInfoRsp.hEventDestObj.aulHandle[0],
            RtpSessionInfoRsp.hEventDestObj.aulHandle[1],
            RtpSessionInfoRsp.hEventDestObj.aulHandle[2]);
    printf("| EventDestObjPort         : 0x%08x\n", RtpSessionInfoRsp.ulEventDestObjPort);
    printf("| EventDestObjFifoId       : 0x%08x\n", RtpSessionInfoRsp.ulEventDestObjFifoId);
    printf("\n");

    *f_phRtpSession = RtpSessionInfoRsp.ObjectGet.hObject;
    *f_pulGetMode   = RtpSessionInfoRsp.ObjectGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintRtpSessionStats

Description:    Prints the statistics about a RTP session.

Note:           See the Vocallo Network (NET) API documentation for the
                cOCTVC1_NET_MSG_RTP_SESSION_STATS_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintRtpSessionStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                              tOCTVC1_HANDLE             *f_phRtpSession,
                                              tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_NET_MSG_RTP_SESSION_STATS_CMD RtpSessionStatsCmd;
    tOCTVC1_NET_MSG_RTP_SESSION_STATS_RSP RtpSessionStatsRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS     CmdExecuteParms;
    tOCT_UINT32                           ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_NET_MSG_RTP_SESSION_STATS_CMD_DEF(&RtpSessionStatsCmd);
    RtpSessionStatsCmd.ObjectGet.hObject   = *f_phRtpSession;
    RtpSessionStatsCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_NET_MSG_RTP_SESSION_STATS_CMD_SWAP(&RtpSessionStatsCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &RtpSessionStatsCmd;
    CmdExecuteParms.pRsp           = &RtpSessionStatsRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionStatsRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_NET_MSG_RTP_SESSION_STATS_RSP_SWAP(&RtpSessionStatsRsp);

    /*
     * Print the statistics.
     */
    printf("+-- RTP SESSION STATISTICS (%08x-%08x-%08x) ----------------------\n",
            RtpSessionStatsRsp.ObjectGet.hObject.aulHandle[0],
            RtpSessionStatsRsp.ObjectGet.hObject.aulHandle[1],
            RtpSessionStatsRsp.ObjectGet.hObject.aulHandle[2]);
    printf("| NumMember            : %u\n", RtpSessionStatsRsp.ulNumMember);
    printf("| NumSender            : %u\n", RtpSessionStatsRsp.ulNumSender);
    printf("| SessionStartTime     : %u (in 10 ms)\n", RtpSessionStatsRsp.ulSessionStartTime);
    printf("| RxByePktCnt          : %u\n", RtpSessionStatsRsp.ulRxByePktCnt);
    printf("| RxSenderJoinCnt      : %u\n", RtpSessionStatsRsp.ulRxSenderJoinCnt);
    printf("| RxMemberJoinCnt      : %u\n", RtpSessionStatsRsp.ulRxMemberJoinCnt);
    printf("| ErrCollisionCnt      : %u\n", RtpSessionStatsRsp.ulErrCollisionCnt);
    printf("| ErrLoopCnt           : %u\n", RtpSessionStatsRsp.ulErrLoopCnt);
    printf("| ErrRtcpPktInvalidCnt : %u\n", RtpSessionStatsRsp.ulErrRtcpPktInvalidCnt);
    printf("\n");

    *f_phRtpSession = RtpSessionStatsRsp.ObjectGet.hObject;
    *f_pulGetMode   = RtpSessionStatsRsp.ObjectGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintRtpSessionMemberInfo

Description:    Prints the information of a RTP session member.

Note:           See the Vocallo Network (NET) API documentation for the
                cOCTVC1_NET_MSG_RTP_SESSION_INFO_MEMBER_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintRtpSessionMemberInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                                   tOCTVC1_HANDLE             f_hRtpSession,
                                                   tOCT_UINT32                *f_pulMemberId,
                                                   tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_NET_MSG_RTP_SESSION_INFO_MEMBER_CMD RtpSessionInfoMemberCmd;
    tOCTVC1_NET_MSG_RTP_SESSION_INFO_MEMBER_RSP RtpSessionInfoMemberRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS           CmdExecuteParms;
    char                                        szCname[cOCTVC1_NET_MAX_CNAME_LENGTH + 1];
    char                                        szUdpAddr[50];
    tOCT_UINT32                                 ulResult;
    tOCT_UINT32                                 i;

    /*
     * Prepare command data.
     */
    mOCTVC1_NET_MSG_RTP_SESSION_INFO_MEMBER_CMD_DEF(&RtpSessionInfoMemberCmd);
    RtpSessionInfoMemberCmd.SubObjectIdGet.hObject       = f_hRtpSession;
    RtpSessionInfoMemberCmd.SubObjectIdGet.ulSubObjectId = *f_pulMemberId;
    RtpSessionInfoMemberCmd.SubObjectIdGet.ulGetMode     = *f_pulGetMode;
    mOCTVC1_NET_MSG_RTP_SESSION_INFO_MEMBER_CMD_SWAP(&RtpSessionInfoMemberCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms)
    CmdExecuteParms.pCmd           = &RtpSessionInfoMemberCmd;
    CmdExecuteParms.pRsp           = &RtpSessionInfoMemberRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionInfoMemberRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }
    
    /*
     * Swap the command response.
     */
    mOCTVC1_NET_MSG_RTP_SESSION_INFO_MEMBER_RSP_SWAP(&RtpSessionInfoMemberRsp);

    /*
     * Print the information.
     */
    printf("+-- RTP MEMBER INFORMATION (%08x-%08x-%08x/%08x) -------------\n",
            RtpSessionInfoMemberRsp.SubObjectIdGet.hObject.aulHandle[0],
            RtpSessionInfoMemberRsp.SubObjectIdGet.hObject.aulHandle[1],
            RtpSessionInfoMemberRsp.SubObjectIdGet.hObject.aulHandle[2],
            RtpSessionInfoMemberRsp.SubObjectIdGet.ulSubObjectId);
    printf("| OperationMode        : %u\n", RtpSessionInfoMemberRsp.ulOperationMode);
    printf("| TxRtpPauseFlag       : %u\n", RtpSessionInfoMemberRsp.ulTxRtpPauseFlag);
    printf("| TxRtcpPauseFlag      : %u\n", RtpSessionInfoMemberRsp.ulTxRtcpPauseFlag);
    printf("| Term                 : %08x-%08x-%08x\n",
            RtpSessionInfoMemberRsp.hTerm.aulHandle[0],
            RtpSessionInfoMemberRsp.hTerm.aulHandle[1],
            RtpSessionInfoMemberRsp.hTerm.aulHandle[2]);
    printf("| DestObj              : %08x-%08x-%08x\n",
            RtpSessionInfoMemberRsp.hDestObj.aulHandle[0],
            RtpSessionInfoMemberRsp.hDestObj.aulHandle[1],
            RtpSessionInfoMemberRsp.hDestObj.aulHandle[2]);
    printf("| DestObjPort          : 0x%08x\n", RtpSessionInfoMemberRsp.ulDestObjPort);
    printf("| DestObjFifoId        : 0x%08x\n", RtpSessionInfoMemberRsp.ulDestObjFifoId);
    printf("| RxPktFilter          : 0x%08x\n", RtpSessionInfoMemberRsp.ulRxPktFilter);
    printf("| LocalUdpPortRtp      : %u\n", RtpSessionInfoMemberRsp.ulLocalUdpPortRtp);
    printf("| LocalUdpPortRtcp     : %u\n", RtpSessionInfoMemberRsp.ulLocalUdpPortRtcp);
    printf("| LocalUdpPortT38      : %u\n", RtpSessionInfoMemberRsp.ulLocalUdpPortT38);
    memcpy(szCname, RtpSessionInfoMemberRsp.achLocalCname, RtpSessionInfoMemberRsp.ulLocalCnameLength);
    szCname[RtpSessionInfoMemberRsp.ulLocalCnameLength] = '\0';
    printf("| LocalCname           : %s\n", szCname);
    printf("| RemoteAutoDetectFlag : %u\n", RtpSessionInfoMemberRsp.ulRemoteAutoDetectFlag);
    printf("| ValidRemoteFlag      : %u\n", RtpSessionInfoMemberRsp.ulValidRemoteFlag);
    OctVocSamplesUdpAddr2Str(szUdpAddr, &RtpSessionInfoMemberRsp.RemoteUdpAddressRtp);
    printf("| RemoteUdpAddressRtp  : %s\n", szUdpAddr);
    OctVocSamplesUdpAddr2Str(szUdpAddr, &RtpSessionInfoMemberRsp.RemoteUdpAddressRtcp);
    printf("| RemoteUdpAddressRtcp : %s\n", szUdpAddr);
    OctVocSamplesUdpAddr2Str(szUdpAddr, &RtpSessionInfoMemberRsp.RemoteUdpAddressT38);
    printf("| RemoteUdpAddressT38  : %s\n", szUdpAddr);
    memcpy(szCname, RtpSessionInfoMemberRsp.achRemoteCname, RtpSessionInfoMemberRsp.ulRemoteCnameLength);
    szCname[RtpSessionInfoMemberRsp.ulRemoteCnameLength] = '\0';
    printf("| RemoteCname          : %s\n", szCname);
    printf("| Ipv4TimeToLive       : %u\n", RtpSessionInfoMemberRsp.ulIpv4TimeToLive);
    printf("| Ipv4TypeOfService    : %u\n", RtpSessionInfoMemberRsp.ulIpv4TypeOfService);
    printf("| Ipv6HopLimit         : %u\n", RtpSessionInfoMemberRsp.ulIpv6HopLimit);
    printf("| Ipv6FlowLabel        : %u\n", RtpSessionInfoMemberRsp.ulIpv6FlowLabel);
    printf("| Ipv6TrafficClass     : %u\n", RtpSessionInfoMemberRsp.ulIpv6TrafficClass);
    for (i = 0; i < RtpSessionInfoMemberRsp.ulNumProfEntry; i++)
    {
        printf("| RTP Profile Entry %u\n", i);
        printf("|  RtpPayloadType           : %u\n", RtpSessionInfoMemberRsp.aRtpProfEntry[i].ulRtpPayloadType);
        printf("|  PktEncodingType          : %u\n", RtpSessionInfoMemberRsp.aRtpProfEntry[i].ulPktEncodingType);
        printf("|  OverrideRxRtpPayloadType : %u\n", RtpSessionInfoMemberRsp.aRtpProfEntry[i].ulOverrideRxRtpPayloadType);
    }
    printf("| Connection Information\n");
    printf("|  ConnectionState     : %u\n", RtpSessionInfoMemberRsp.RtpMemberConnInfo.ulConnectionState);
    printf("|  ConnectedRtpSession : %08x-%08x-%08x\n",
            RtpSessionInfoMemberRsp.RtpMemberConnInfo.hConnectedRtpSession.aulHandle[0],
            RtpSessionInfoMemberRsp.RtpMemberConnInfo.hConnectedRtpSession.aulHandle[1],
            RtpSessionInfoMemberRsp.RtpMemberConnInfo.hConnectedRtpSession.aulHandle[2]);
    printf("|  ConnectedMemberId   : %u\n", RtpSessionInfoMemberRsp.RtpMemberConnInfo.ulConnectedMemberId);
    printf("\n");

    *f_pulMemberId = RtpSessionInfoMemberRsp.SubObjectIdGet.ulSubObjectId;
    *f_pulGetMode  = RtpSessionInfoMemberRsp.SubObjectIdGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintRtpSessionLocalMemberStats

Description:    Prints the statistics of a local member.

Note:           See the Vocallo Network (NET) API documentation for the
                cOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_LOCAL_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintRtpSessionLocalMemberStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                                         tOCTVC1_HANDLE             f_hRtpSession,
                                                         tOCT_UINT32                *f_pulLocalMemberId,
                                                         tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_LOCAL_CMD RtpSessionStatsMemberLocalCmd;
    tOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_LOCAL_RSP RtpSessionStatsMemberLocalRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                  CmdExecuteParms;
    char                                               szBuffer[32];
    tOCT_UINT32                                        ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_LOCAL_CMD_DEF(&RtpSessionStatsMemberLocalCmd);
    RtpSessionStatsMemberLocalCmd.SubObjectIdGet.hObject       = f_hRtpSession;
    RtpSessionStatsMemberLocalCmd.SubObjectIdGet.ulSubObjectId = *f_pulLocalMemberId;
    RtpSessionStatsMemberLocalCmd.SubObjectIdGet.ulGetMode     = *f_pulGetMode;
    mOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_LOCAL_CMD_SWAP(&RtpSessionStatsMemberLocalCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms)
    CmdExecuteParms.pCmd           = &RtpSessionStatsMemberLocalCmd;
    CmdExecuteParms.pRsp           = &RtpSessionStatsMemberLocalRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionStatsMemberLocalRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }
    
    /*
     * Swap the command response.
     */
    mOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_LOCAL_RSP_SWAP(&RtpSessionStatsMemberLocalRsp);

    /*
     * Print the statistics.
     */
    printf("+-- RTCP LOCAL MEMBER STATISTICS (%08x-%08x-%08x/%08x) -------\n",
            RtpSessionStatsMemberLocalRsp.SubObjectIdGet.hObject.aulHandle[0],
            RtpSessionStatsMemberLocalRsp.SubObjectIdGet.hObject.aulHandle[1],
            RtpSessionStatsMemberLocalRsp.SubObjectIdGet.hObject.aulHandle[2],
            RtpSessionStatsMemberLocalRsp.SubObjectIdGet.ulSubObjectId);    
    mOCT_UINT64TOA(szBuffer, RtpSessionStatsMemberLocalRsp.aulReceivedPktCnt);
    printf("| ReceivedPktCnt             : %s\n", szBuffer);
    mOCT_UINT64TOA(szBuffer, RtpSessionStatsMemberLocalRsp.aulReceivedByteCnt);
    printf("| ReceivedByteCnt            : %s\n", szBuffer);
    printf("| Sender Statistics\n");
    mOCT_UINT64TOA(szBuffer, RtpSessionStatsMemberLocalRsp.SenderStats.aulSentPktCnt);
    printf("|  SentPktCnt                : %s\n", szBuffer);
    mOCT_UINT64TOA(szBuffer, RtpSessionStatsMemberLocalRsp.SenderStats.aulSentByteCnt);
    printf("|  SentByteCnt               : %s\n", szBuffer);
    printf("|  NtpTimestamp              : 0x%08x%08x\n",
            RtpSessionStatsMemberLocalRsp.SenderStats.aulNtpTimestamp[1],
            RtpSessionStatsMemberLocalRsp.SenderStats.aulNtpTimestamp[0]);
    printf("|  RtpTimestamp              : 0x%08x\n", RtpSessionStatsMemberLocalRsp.SenderStats.ulRtpTimestamp);
    printf("|  SenderSsrc                : 0x%08x\n", RtpSessionStatsMemberLocalRsp.SenderStats.ulSenderSsrc);
    printf("|  SenderStartTime           : %u ms\n", RtpSessionStatsMemberLocalRsp.SenderStats.ulSenderStartTime);
    printf("|  SenderReportCnt           : %u\n", RtpSessionStatsMemberLocalRsp.SenderStats.ulSenderReportCnt);
    printf("|  SenderState               : %u\n", RtpSessionStatsMemberLocalRsp.SenderStats.ulSenderState);
    printf("|  LastSenderReportTime      : %u ms\n", RtpSessionStatsMemberLocalRsp.SenderStats.ulLastSenderReportTime);
    printf("|  SsrcChangeCnt             : %u\n", RtpSessionStatsMemberLocalRsp.SenderStats.ulSsrcChangeCnt);
    printf("| Receiver Statistics\n");
    printf("|  HighestSeqNumber          : %u\n", RtpSessionStatsMemberLocalRsp.ReceiverStats.ulHighestSeqNumber);
    printf("|  CumulativeLostCnt         : %u\n", RtpSessionStatsMemberLocalRsp.ReceiverStats.ulCumulativeLostCnt);
    printf("|  FractionLost              : %u\n", RtpSessionStatsMemberLocalRsp.ReceiverStats.ulFractionLost);
    printf("|  InterArrivalJitter        : %u\n", RtpSessionStatsMemberLocalRsp.ReceiverStats.ulInterArrivalJitter);
    printf("|  MaxFractionLost           : %u\n", RtpSessionStatsMemberLocalRsp.ReceiverStats.ulMaxFractionLost);
    printf("|  MaxInterArrivalJitter     : %u\n", RtpSessionStatsMemberLocalRsp.ReceiverStats.ulMaxInterArrivalJitter);
    printf("|  AverageFractionLost       : %u\n", RtpSessionStatsMemberLocalRsp.ReceiverStats.ulAverageFractionLost);
    printf("|  AverageInterArrivalJitter : %u\n", RtpSessionStatsMemberLocalRsp.ReceiverStats.ulAverageInterArrivalJitter);
    printf("|  ReceiverStartTime         : %u (in 10 ms)\n", RtpSessionStatsMemberLocalRsp.ReceiverStats.ulReceiverStartTime);
    printf("|  ReceiverReportCnt         : %u\n", RtpSessionStatsMemberLocalRsp.ReceiverStats.ulReceiverReportCnt);
    printf("|  LastReceiverReportTime    : %u (in 10 ms)\n", RtpSessionStatsMemberLocalRsp.ReceiverStats.ulLastReceiverReportTime);
    printf("|  RemoteSenderSsrc          : 0x%08x\n", RtpSessionStatsMemberLocalRsp.ReceiverStats.ulRemoteSenderSsrc);
    printf("|  AlarmRxThreshold          : 0x%08x\n", RtpSessionStatsMemberLocalRsp.ReceiverStats.ulAlarmRxThreshold);
    printf("|  AlarmRxThresholdCnt       : %u\n", RtpSessionStatsMemberLocalRsp.ReceiverStats.ulAlarmRxThresholdCnt);
    printf("\n");

    *f_pulLocalMemberId = RtpSessionStatsMemberLocalRsp.SubObjectIdGet.ulSubObjectId;
    *f_pulGetMode       = RtpSessionStatsMemberLocalRsp.SubObjectIdGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintRtpSessionRemoteMemberStats

Description:    Prints the statistics of a remote member.

Note:           See the Vocallo Network (NET) API documentation for the
                cOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_REMOTE_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintRtpSessionRemoteMemberStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                                          tOCTVC1_HANDLE             f_hRtpSession,
                                                          tOCT_UINT32                *f_pulRemoteMemberId,
                                                          tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_REMOTE_CMD RtpSessionStatsMemberRemoteCmd;
    tOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_REMOTE_RSP RtpSessionStatsMemberRemoteRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                   CmdExecuteParms;
    char                                                szBuffer[32];
    tOCT_UINT32                                         ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_REMOTE_CMD_DEF(&RtpSessionStatsMemberRemoteCmd);
    RtpSessionStatsMemberRemoteCmd.SubObjectIdGet.hObject       = f_hRtpSession;
    RtpSessionStatsMemberRemoteCmd.SubObjectIdGet.ulSubObjectId = *f_pulRemoteMemberId;
    RtpSessionStatsMemberRemoteCmd.SubObjectIdGet.ulGetMode     = *f_pulGetMode;
    mOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_REMOTE_CMD_SWAP(&RtpSessionStatsMemberRemoteCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms)
    CmdExecuteParms.pCmd           = &RtpSessionStatsMemberRemoteCmd;
    CmdExecuteParms.pRsp           = &RtpSessionStatsMemberRemoteRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionStatsMemberRemoteRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }
    
    /*
     * Swap the command response.
     */
    mOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_REMOTE_RSP_SWAP(&RtpSessionStatsMemberRemoteRsp);

    /*
     * Print the statistics.
     */
    printf("+-- RTCP REMOTE MEMBER STATISTICS (%08x-%08x-%08x/%08x) ------\n",
            RtpSessionStatsMemberRemoteRsp.SubObjectIdGet.hObject.aulHandle[0],
            RtpSessionStatsMemberRemoteRsp.SubObjectIdGet.hObject.aulHandle[1],
            RtpSessionStatsMemberRemoteRsp.SubObjectIdGet.hObject.aulHandle[2],
            RtpSessionStatsMemberRemoteRsp.SubObjectIdGet.ulSubObjectId);
    printf("| RoundTripTime              : %u ms\n", RtpSessionStatsMemberRemoteRsp.ulRoundTripTime);
    printf("| MaxRoundTripTime           : %u ms\n", RtpSessionStatsMemberRemoteRsp.ulMaxRoundTripTime);
    printf("| AverageRoundTripTime       : %u ms\n", RtpSessionStatsMemberRemoteRsp.ulAverageRoundTripTime);
    printf("| Sender Statistics\n");
    mOCT_UINT64TOA(szBuffer, RtpSessionStatsMemberRemoteRsp.SenderStats.aulSentPktCnt);
    printf("|  SentPktCnt                : %s\n", szBuffer);
    mOCT_UINT64TOA(szBuffer, RtpSessionStatsMemberRemoteRsp.SenderStats.aulSentByteCnt);
    printf("|  SentByteCnt               : %s\n", szBuffer);
    printf("|  NtpTimestamp              : 0x%08x%08x\n",
            RtpSessionStatsMemberRemoteRsp.SenderStats.aulNtpTimestamp[1],
            RtpSessionStatsMemberRemoteRsp.SenderStats.aulNtpTimestamp[0]);
    printf("|  RtpTimestamp              : 0x%08x\n", RtpSessionStatsMemberRemoteRsp.SenderStats.ulRtpTimestamp);
    printf("|  SenderSsrc                : 0x%08x\n", RtpSessionStatsMemberRemoteRsp.SenderStats.ulSenderSsrc);
    printf("|  SenderStartTime           : %u ms\n", RtpSessionStatsMemberRemoteRsp.SenderStats.ulSenderStartTime);
    printf("|  SenderReportCnt           : %u\n", RtpSessionStatsMemberRemoteRsp.SenderStats.ulSenderReportCnt);
    printf("|  SenderState               : %u\n", RtpSessionStatsMemberRemoteRsp.SenderStats.ulSenderState);
    printf("|  LastSenderReportTime      : %u ms\n", RtpSessionStatsMemberRemoteRsp.SenderStats.ulLastSenderReportTime);
    printf("|  SsrcChangeCnt             : %u\n", RtpSessionStatsMemberRemoteRsp.SenderStats.ulSsrcChangeCnt);
    printf("| Receiver Statistics\n");
    printf("|  HighestSeqNumber          : %u\n", RtpSessionStatsMemberRemoteRsp.ReceiverStats.ulHighestSeqNumber);
    printf("|  CumulativeLostCnt         : %u\n", RtpSessionStatsMemberRemoteRsp.ReceiverStats.ulCumulativeLostCnt);
    printf("|  FractionLost              : %u\n", RtpSessionStatsMemberRemoteRsp.ReceiverStats.ulFractionLost);
    printf("|  InterArrivalJitter        : %u\n", RtpSessionStatsMemberRemoteRsp.ReceiverStats.ulInterArrivalJitter);
    printf("|  MaxFractionLost           : %u\n", RtpSessionStatsMemberRemoteRsp.ReceiverStats.ulMaxFractionLost);
    printf("|  MaxInterArrivalJitter     : %u\n", RtpSessionStatsMemberRemoteRsp.ReceiverStats.ulMaxInterArrivalJitter);
    printf("|  AverageFractionLost       : %u\n", RtpSessionStatsMemberRemoteRsp.ReceiverStats.ulAverageFractionLost);
    printf("|  AverageInterArrivalJitter : %u\n", RtpSessionStatsMemberRemoteRsp.ReceiverStats.ulAverageInterArrivalJitter);
    printf("|  ReceiverStartTime         : %u (in 10 ms)\n", RtpSessionStatsMemberRemoteRsp.ReceiverStats.ulReceiverStartTime);
    printf("|  ReceiverReportCnt         : %u\n", RtpSessionStatsMemberRemoteRsp.ReceiverStats.ulReceiverReportCnt);
    printf("|  LastReceiverReportTime    : %u (in 10 ms)\n", RtpSessionStatsMemberRemoteRsp.ReceiverStats.ulLastReceiverReportTime);
    printf("|  RemoteSenderSsrc          : %u\n", RtpSessionStatsMemberRemoteRsp.ReceiverStats.ulRemoteSenderSsrc);
    printf("|  AlarmRxThreshold          : 0x%08x\n", RtpSessionStatsMemberRemoteRsp.ReceiverStats.ulAlarmRxThreshold);
    printf("|  AlarmRxThresholdCnt       : %u\n", RtpSessionStatsMemberRemoteRsp.ReceiverStats.ulAlarmRxThresholdCnt);
    printf("\n");

    *f_pulRemoteMemberId = RtpSessionStatsMemberRemoteRsp.SubObjectIdGet.ulSubObjectId;
    *f_pulGetMode        = RtpSessionStatsMemberRemoteRsp.SubObjectIdGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintRtpSessionMemberSrtpInfo

Description:    Prints the SRTP information of a RTP session member.

Note:           See the Vocallo Network (NET) API documentation for the
                cOCTVC1_NET_MSG_RTP_SESSION_INFO_MEMBER_SRTP_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintRtpSessionMemberSrtpInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                                       tOCTVC1_HANDLE             f_hRtpSession,
                                                       tOCT_UINT32                *f_pulMemberId,
                                                       tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_NET_MSG_RTP_SESSION_INFO_MEMBER_SRTP_CMD RtpSessionInfoMemberSrtpCmd;
    tOCTVC1_NET_MSG_RTP_SESSION_INFO_MEMBER_SRTP_RSP RtpSessionInfoMemberSrtpRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                CmdExecuteParms;
    tOCT_UINT32                                      ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_NET_MSG_RTP_SESSION_INFO_MEMBER_SRTP_CMD_DEF(&RtpSessionInfoMemberSrtpCmd);
    RtpSessionInfoMemberSrtpCmd.SubObjectIdGet.hObject       = f_hRtpSession;
    RtpSessionInfoMemberSrtpCmd.SubObjectIdGet.ulSubObjectId = *f_pulMemberId;
    RtpSessionInfoMemberSrtpCmd.SubObjectIdGet.ulGetMode     = *f_pulGetMode;
    mOCTVC1_NET_MSG_RTP_SESSION_INFO_MEMBER_SRTP_CMD_SWAP(&RtpSessionInfoMemberSrtpCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms)
    CmdExecuteParms.pCmd           = &RtpSessionInfoMemberSrtpCmd;
    CmdExecuteParms.pRsp           = &RtpSessionInfoMemberSrtpRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionInfoMemberSrtpRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }
    
    /*
     * Swap the command response.
     */
    mOCTVC1_NET_MSG_RTP_SESSION_INFO_MEMBER_SRTP_RSP_SWAP(&RtpSessionInfoMemberSrtpRsp);

    /*
     * Print the statistics.
     */
    printf("+-- SRTP MEMBER INFORMATION (%08x-%08x-%08x/%08x) ------------\n",
            RtpSessionInfoMemberSrtpRsp.SubObjectIdGet.hObject.aulHandle[0],
            RtpSessionInfoMemberSrtpRsp.SubObjectIdGet.hObject.aulHandle[1],
            RtpSessionInfoMemberSrtpRsp.SubObjectIdGet.hObject.aulHandle[2],
            RtpSessionInfoMemberSrtpRsp.SubObjectIdGet.ulSubObjectId);
    printf("| Sender Statistics\n");
    PrintSrtpStreamInfo(&RtpSessionInfoMemberSrtpRsp.SenderSrtp);
    printf("|  SenderSrtpKeyActiveIdx     : %u\n", RtpSessionInfoMemberSrtpRsp.ulSenderSrtpKeyActiveIdx);
    PrintSrtpKeyInfo(RtpSessionInfoMemberSrtpRsp.aSenderSrtpKeyList, RtpSessionInfoMemberSrtpRsp.ulSenderSrtpKeyNum);
    printf("| Receiver Statistics\n");
    PrintSrtpStreamInfo(&RtpSessionInfoMemberSrtpRsp.ReceiverSrtp);
    printf("|  ReceiverSrtpKeyActiveIdx   : %u\n", RtpSessionInfoMemberSrtpRsp.ulReceiverSrtpKeyActiveIdx);
    PrintSrtpKeyInfo(RtpSessionInfoMemberSrtpRsp.aReceiverSrtpKeyList, RtpSessionInfoMemberSrtpRsp.ulReceiverSrtpKeyNum);
    printf("\n");

    *f_pulMemberId = RtpSessionInfoMemberSrtpRsp.SubObjectIdGet.ulSubObjectId;
    *f_pulGetMode  = RtpSessionInfoMemberSrtpRsp.SubObjectIdGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintRtpSessionMemberSrtpStats

Description:    Prints the SRTP statistics of a RTP session member.

Note:           See the Vocallo Network (NET) API documentation for the
                cOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_SRTP_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintRtpSessionMemberSrtpStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                                        tOCTVC1_HANDLE             f_hRtpSession,
                                                        tOCT_UINT32                *f_pulMemberId,
                                                        tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_SRTP_CMD RtpSessionStatsMemberSrtpCmd;
    tOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_SRTP_RSP RtpSessionStatsMemberSrtpRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS                 CmdExecuteParms;
    tOCT_UINT32                                       ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_SRTP_CMD_DEF(&RtpSessionStatsMemberSrtpCmd);
    RtpSessionStatsMemberSrtpCmd.SubObjectIdGet.hObject       = f_hRtpSession;
    RtpSessionStatsMemberSrtpCmd.SubObjectIdGet.ulSubObjectId = *f_pulMemberId;
    RtpSessionStatsMemberSrtpCmd.SubObjectIdGet.ulGetMode     = *f_pulGetMode;
    mOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_SRTP_CMD_SWAP(&RtpSessionStatsMemberSrtpCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms)
    CmdExecuteParms.pCmd           = &RtpSessionStatsMemberSrtpCmd;
    CmdExecuteParms.pRsp           = &RtpSessionStatsMemberSrtpRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(RtpSessionStatsMemberSrtpRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }
    
    /*
     * Swap the command response.
     */
    mOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_SRTP_RSP_SWAP(&RtpSessionStatsMemberSrtpRsp);

    /*
     * Print the statistics.
     */
    printf("+-- SRTP MEMBER STATISTICS (%08x-%08x-%08x/%08x) -------------\n",
            RtpSessionStatsMemberSrtpRsp.SubObjectIdGet.hObject.aulHandle[0],
            RtpSessionStatsMemberSrtpRsp.SubObjectIdGet.hObject.aulHandle[1],
            RtpSessionStatsMemberSrtpRsp.SubObjectIdGet.hObject.aulHandle[2],
            RtpSessionStatsMemberSrtpRsp.SubObjectIdGet.ulSubObjectId);
    printf("| Sender Statistics\n");
    PrintSrtpStreamStats(&RtpSessionStatsMemberSrtpRsp.SenderSrtpStats);
    printf("| Receiver Statistics\n");
    PrintSrtpStreamStats(&RtpSessionStatsMemberSrtpRsp.ReceiverSrtpStats);
    printf("\n");

    *f_pulMemberId = RtpSessionStatsMemberSrtpRsp.SubObjectIdGet.ulSubObjectId;
    *f_pulGetMode  = RtpSessionStatsMemberSrtpRsp.SubObjectIdGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}


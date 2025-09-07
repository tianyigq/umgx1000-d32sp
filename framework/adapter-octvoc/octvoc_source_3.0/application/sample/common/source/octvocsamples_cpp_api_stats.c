/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: octvocsamples_cpp_api_stats.c

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

    Vocallo Cell and Packet Processor (CPP) API statistics.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 27374 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/***************************  INCLUDE FILES  *********************************/

#include <stdio.h>

/* Vocallo API header files */
#include "vocallo/cpp/octvc1_cpp_api.h"
#include "vocallo/cpp/octvc1_cpp_api_swap.h"
#include "vocallo/cpp/octvc1_cpp_default.h"
#include "vocallo/pkt_api/octvc1_pkt_api.h"
#include "vocallo/pkt_api/octvc1_pkt_api_default.h"

/* Vocallo samples' common header files */
#include "octvocsamples_cpp_api_stats.h"
#include "octvocsamples_string_utils.h"

/***************************  PUBLIC FUNCTIONS  ******************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintRxUdpPortStats

Description:    Prints the statistics of a Rx UDP port.

Note:           See the Vocallo Cell and Packet Processor (CPP) API
                documentation for the cOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintRxUdpPortStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                             tOCTVC1_HANDLE             *f_phRxUdpPort,
                                             tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CMD RxUdpPortStatsCmd;
    tOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_RSP RxUdpPortStatsRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS     CmdExecuteParms;
    char                                  szLocalIpAddr[40];
    tOCT_UINT32                           ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CMD_DEF(&RxUdpPortStatsCmd);
    RxUdpPortStatsCmd.ObjectGet.hObject   = *f_phRxUdpPort;
    RxUdpPortStatsCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CMD_SWAP(&RxUdpPortStatsCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &RxUdpPortStatsCmd;
    CmdExecuteParms.pRsp           = &RxUdpPortStatsRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(RxUdpPortStatsRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_RSP_SWAP(&RxUdpPortStatsRsp);

    /*
     * Print the statistics.
     */
    printf("+-- RX UDP PORT STATISTICS (%08x-%08x-%08x) ----------------------\n",
            RxUdpPortStatsRsp.ObjectGet.hObject.aulHandle[0],
            RxUdpPortStatsRsp.ObjectGet.hObject.aulHandle[1],
            RxUdpPortStatsRsp.ObjectGet.hObject.aulHandle[2]);
    OctVocSamplesIpAddr2Str(szLocalIpAddr, &RxUdpPortStatsRsp.LocalIpAddr);
    printf("| LocalIpAddr      : %s\n", szLocalIpAddr);
    printf("| LocalUdpPort     : %u\n", RxUdpPortStatsRsp.ulLocalUdpPort);
    printf("| RtpPresentFlag   : %u\n", RxUdpPortStatsRsp.ulRtpPresentFlag);
    printf("| MaxCncts         : %u\n", RxUdpPortStatsRsp.ulMaxCncts);
    printf("| CnctRoutingType  : %u\n", RxUdpPortStatsRsp.ulCnctRoutingType);
    printf("| EnableStatsFlag  : %u\n", RxUdpPortStatsRsp.ulEnableStatsFlag);
    printf("| NumActiveCnct    : %u\n", RxUdpPortStatsRsp.ulNumActiveCnct);
    printf("| RxUnknownCnctCnt : %u\n", RxUdpPortStatsRsp.ulRxUnknownCnctCnt);
    printf("| RxPktCnt         : %u\n", RxUdpPortStatsRsp.ulRxPktCnt);
    printf("| RxByteCnt        : %u\n", RxUdpPortStatsRsp.ulRxByteCnt);
    printf("| T38BadPktLenCnt  : %u\n", RxUdpPortStatsRsp.ulT38BadPktLenCnt);
    printf("| RtpBadVersionCnt : %u\n", RxUdpPortStatsRsp.ulRtpBadVersionCnt);
    printf("| RtpBadHdrLenCnt  : %u\n", RxUdpPortStatsRsp.ulRtpBadHdrLenCnt);
    printf("\n");

    *f_phRxUdpPort = RxUdpPortStatsRsp.ObjectGet.hObject;
    *f_pulGetMode  = RxUdpPortStatsRsp.ObjectGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintRxUdpCnctStats

Description:    Prints the statistics of a Rx UDP connection.

Note:           See the Vocallo Cell and Packet Processor (CPP) API
                documentation for the cOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CNCT_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintRxUdpCnctStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                             tOCTVC1_HANDLE             f_hRxUdpPort,
                                             tOCT_UINT32                *f_pulRxCnctId,
                                             tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CNCT_CMD RxUdpPortStatsCnctCmd;
    tOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CNCT_RSP RxUdpPortStatsCnctRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS          CmdExecuteParms;
    char                                       szRemoteIpAddr[40];
    tOCT_UINT32                                ulResult;
    tOCT_UINT32                                i;

    /*
     * Prepare command data.
     */
    mOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CNCT_CMD_DEF(&RxUdpPortStatsCnctCmd);
    RxUdpPortStatsCnctCmd.SubObjectIdGet.hObject       = f_hRxUdpPort;
    RxUdpPortStatsCnctCmd.SubObjectIdGet.ulSubObjectId = *f_pulRxCnctId;
    RxUdpPortStatsCnctCmd.SubObjectIdGet.ulGetMode     = *f_pulGetMode;
    mOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CNCT_CMD_SWAP(&RxUdpPortStatsCnctCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms)
    CmdExecuteParms.pCmd           = &RxUdpPortStatsCnctCmd;
    CmdExecuteParms.pRsp           = &RxUdpPortStatsCnctRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(RxUdpPortStatsCnctRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }
    
    /*
     * Swap the command response.
     */
    mOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CNCT_RSP_SWAP(&RxUdpPortStatsCnctRsp);

    /*
     * Print the statistics.
     */
    printf("+-- RX UDP CONNECTION STATISTICS (%08x-%08x-%08x/%08x) -------\n",
            RxUdpPortStatsCnctRsp.SubObjectIdGet.hObject.aulHandle[0],
            RxUdpPortStatsCnctRsp.SubObjectIdGet.hObject.aulHandle[1],
            RxUdpPortStatsCnctRsp.SubObjectIdGet.hObject.aulHandle[2],
            RxUdpPortStatsCnctRsp.SubObjectIdGet.ulSubObjectId);
    printf("| PacketEncodeTypeWhenNoRtp  : %u\n", RxUdpPortStatsCnctRsp.ulPacketEncodeTypeWhenNoRtp);
    for (i = 0; i < RxUdpPortStatsCnctRsp.ulNumProfileEntry; i++)
    {
        printf("| RTP Profile Entry %u\n", i);
        printf("|  PacketEncodeType          : %u\n", RxUdpPortStatsCnctRsp.aProfileEntry[i].ulPacketEncodeType);
        printf("|  RtpPayloadType            : %u\n", RxUdpPortStatsCnctRsp.aProfileEntry[i].ulRtpPayloadType);
        printf("|  PktPortIndex              : %u\n", RxUdpPortStatsCnctRsp.aProfileEntry[i].ulPktPortIndex);
    }
    OctVocSamplesIpAddr2Str(szRemoteIpAddr, &RxUdpPortStatsCnctRsp.RemoteIpAddr);
    printf("| RemoteIpAddr               : %s\n", szRemoteIpAddr);
    printf("| RemoteUdpPort              : %u\n", RxUdpPortStatsCnctRsp.ulRemoteUdpPort);
    printf("| RtpSsrc                    : 0x%08x\n", RxUdpPortStatsCnctRsp.ulRtpSsrc);
    printf("| EnableStatsFlag            : %u\n", RxUdpPortStatsCnctRsp.ulEnableStatsFlag);
    printf("| RxPktCnt                   : %u\n", RxUdpPortStatsCnctRsp.ulRxPktCnt);
    printf("| RtpUnknownPtCnt            : %u\n", RxUdpPortStatsCnctRsp.ulRtpUnknownPtCnt);
    printf("| RtpLastReceivedSequenceNum : %u\n", RxUdpPortStatsCnctRsp.ulRtpLastReceivedSequenceNum);
    printf("| RtpLastReceivedTimestamp   : 0x%08x\n", RxUdpPortStatsCnctRsp.ulRtpLastReceivedTimestamp);
    printf("| LastLocalTimestamp         : 0x%08x\n", RxUdpPortStatsCnctRsp.ulLastLocalTimestamp);
    printf("\n");

    *f_pulRxCnctId = RxUdpPortStatsCnctRsp.SubObjectIdGet.ulSubObjectId;
    *f_pulGetMode  = RxUdpPortStatsCnctRsp.SubObjectIdGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintTxUdpCnctStats

Description:    Prints the statistics of a Tx UDP connection.

Note:           See the Vocallo Cell and Packet Processor (CPP) API
                documentation for the cOCTVC1_CPP_MSG_TX_UDP_CNCT_STATS_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintTxUdpCnctStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                             tOCTVC1_HANDLE             *f_phTxUdpCnct,
                                             tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_CPP_MSG_TX_UDP_CNCT_STATS_CMD TxUdpCnctStatsCmd;
    tOCTVC1_CPP_MSG_TX_UDP_CNCT_STATS_RSP TxUdpCnctStatsRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS     CmdExecuteParms;
    tOCT_UINT32                           ulResult;
    tOCT_UINT32                           i;

    /*
     * Prepare command data.
     */
    mOCTVC1_CPP_MSG_TX_UDP_CNCT_STATS_CMD_DEF(&TxUdpCnctStatsCmd);
    TxUdpCnctStatsCmd.ObjectGet.hObject   = *f_phTxUdpCnct;
    TxUdpCnctStatsCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_CPP_MSG_TX_UDP_CNCT_STATS_CMD_SWAP(&TxUdpCnctStatsCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms)
    CmdExecuteParms.pCmd           = &TxUdpCnctStatsCmd;
    CmdExecuteParms.pRsp           = &TxUdpCnctStatsRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(TxUdpCnctStatsRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_CPP_MSG_TX_UDP_CNCT_STATS_RSP_SWAP(&TxUdpCnctStatsRsp);

    /*
     * Print the statistics.
     */
    printf("+-- TX UDP CONNECTION STATISTICS (%08x-%08x-%08x) ----------------\n",
            TxUdpCnctStatsRsp.ObjectGet.hObject.aulHandle[0],
            TxUdpCnctStatsRsp.ObjectGet.hObject.aulHandle[1],
            TxUdpCnctStatsRsp.ObjectGet.hObject.aulHandle[2]);
    printf("| FifoId               : 0x%08x\n", TxUdpCnctStatsRsp.ulFifoId);
    for (i = 0; i < TxUdpCnctStatsRsp.ulNumProfileEntry; i++)
    {
        printf("| RTP Profile Entry %u\n", i);
        printf("|  PacketEncodeType    : %u\n", TxUdpCnctStatsRsp.aProfileEntry[i].ulPacketEncodeType);
        printf("|  RtpPayloadType      : %u\n", TxUdpCnctStatsRsp.aProfileEntry[i].ulRtpPayloadType);
    }
    printf("| DisabledFlag         : %u\n", TxUdpCnctStatsRsp.ulDisabledFlag);
    printf("| RemoveRtpWhenT38Flag : %u\n", TxUdpCnctStatsRsp.ulRemoveRtpWhenT38Flag);
    printf("| DestObj              : %08x-%08x-%08x\n",
            TxUdpCnctStatsRsp.hDestObj.aulHandle[0],
            TxUdpCnctStatsRsp.hDestObj.aulHandle[1],
            TxUdpCnctStatsRsp.hDestObj.aulHandle[2]);
    printf("| DestObjPort          : 0x%08x\n", TxUdpCnctStatsRsp.ulDestObjPort);
    printf("| DestObjFifoId        : 0x%08x\n", TxUdpCnctStatsRsp.ulDestObjFifoId);
    printf("| EnableStatsFlag      : %u\n", TxUdpCnctStatsRsp.ulEnableStatsFlag);
    printf("| TxPktCnt             : %u\n", TxUdpCnctStatsRsp.ulTxPktCnt);
    printf("| LastLocalTimestamp   : 0x%08x\n", TxUdpCnctStatsRsp.ulLastLocalTimestamp);
    printf("\n");

    *f_phTxUdpCnct = TxUdpCnctStatsRsp.ObjectGet.hObject;
    *f_pulGetMode  = TxUdpCnctStatsRsp.ObjectGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintRxTcpPortStats

Description:    Prints the statistics of a Rx TCP port.

Note:           See the Vocallo Cell and Packet Processor (CPP) API
                documentation for the cOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintRxTcpPortStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                             tOCTVC1_HANDLE             *f_phRxTcpPort,
                                             tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CMD RxTcpPortStatsCmd;
    tOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_RSP RxTcpPortStatsRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS     CmdExecuteParms;
    char                                  szLocalIpAddr[40];
    tOCT_UINT32                           ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CMD_DEF(&RxTcpPortStatsCmd);
    RxTcpPortStatsCmd.ObjectGet.hObject   = *f_phRxTcpPort;
    RxTcpPortStatsCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CMD_SWAP(&RxTcpPortStatsCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &RxTcpPortStatsCmd;
    CmdExecuteParms.pRsp           = &RxTcpPortStatsRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(RxTcpPortStatsRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_RSP_SWAP(&RxTcpPortStatsRsp);

    /*
     * Print the statistics.
     */
    printf("+-- RX TCP PORT STATISTICS (%08x-%08x-%08x) ----------------------\n",
            RxTcpPortStatsRsp.ObjectGet.hObject.aulHandle[0],
            RxTcpPortStatsRsp.ObjectGet.hObject.aulHandle[1],
            RxTcpPortStatsRsp.ObjectGet.hObject.aulHandle[2]);
    OctVocSamplesIpAddr2Str(szLocalIpAddr, &RxTcpPortStatsRsp.LocalIpAddr);
    printf("| LocalIpAddr      : %s\n", szLocalIpAddr);
    printf("| LocalTcpPort     : %u\n", RxTcpPortStatsRsp.ulLocalTcpPort);
    printf("| CnctRoutingType  : %u\n", RxTcpPortStatsRsp.ulCnctRoutingType);
    printf("| EnableStatsFlag  : %u\n", RxTcpPortStatsRsp.ulEnableStatsFlag);
    printf("| NumActiveCnct    : %u\n", RxTcpPortStatsRsp.ulNumActiveCnct);
    printf("| RxUnknownCnctCnt : %u\n", RxTcpPortStatsRsp.ulRxUnknownCnctCnt);
    printf("| RxPktCnt         : %u\n", RxTcpPortStatsRsp.ulRxPktCnt);
    printf("| RxByteCnt        : %u\n", RxTcpPortStatsRsp.ulRxByteCnt);
    printf("\n");

    *f_phRxTcpPort = RxTcpPortStatsRsp.ObjectGet.hObject;
    *f_pulGetMode  = RxTcpPortStatsRsp.ObjectGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintRxTcpCnctStats

Description:    Prints the statistics of a Rx TCP connection.

Note:           See the Vocallo Cell and Packet Processor (CPP) API
                documentation for the cOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CNCT_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintRxTcpCnctStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                             tOCTVC1_HANDLE             f_hRxTcpPort,
                                             tOCT_UINT32                *f_pulRxCnctId,
                                             tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CNCT_CMD RxTcpPortStatsCnctCmd;
    tOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CNCT_RSP RxTcpPortStatsCnctRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS          CmdExecuteParms;
    char                                       szRemoteIpAddr[40];
    tOCT_UINT32                                ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CNCT_CMD_DEF(&RxTcpPortStatsCnctCmd);
    RxTcpPortStatsCnctCmd.SubObjectIdGet.hObject       = f_hRxTcpPort;
    RxTcpPortStatsCnctCmd.SubObjectIdGet.ulSubObjectId = *f_pulRxCnctId;
    RxTcpPortStatsCnctCmd.SubObjectIdGet.ulGetMode     = *f_pulGetMode;
    mOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CNCT_CMD_SWAP(&RxTcpPortStatsCnctCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms)
    CmdExecuteParms.pCmd           = &RxTcpPortStatsCnctCmd;
    CmdExecuteParms.pRsp           = &RxTcpPortStatsCnctRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(RxTcpPortStatsCnctRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }
    
    /*
     * Swap the command response.
     */
    mOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CNCT_RSP_SWAP(&RxTcpPortStatsCnctRsp);

    /*
     * Print the statistics.
     */
    printf("+-- RX TCP CONNECTION STATISTICS (%08x-%08x-%08x/%08x) -------\n",
            RxTcpPortStatsCnctRsp.SubObjectIdGet.hObject.aulHandle[0],
            RxTcpPortStatsCnctRsp.SubObjectIdGet.hObject.aulHandle[1],
            RxTcpPortStatsCnctRsp.SubObjectIdGet.hObject.aulHandle[2],
            RxTcpPortStatsCnctRsp.SubObjectIdGet.ulSubObjectId);
    printf("| RemovePktHeadersFlag : %u\n", RxTcpPortStatsCnctRsp.ulRemovePktHeadersFlag);
    OctVocSamplesIpAddr2Str(szRemoteIpAddr, &RxTcpPortStatsCnctRsp.RemoteIpAddr);
    printf("| RemoteIpAddr         : %s\n", szRemoteIpAddr);
    printf("| RemoteTcpPort        : %u\n", RxTcpPortStatsCnctRsp.ulRemoteTcpPort);
    printf("| EnableStatsFlag      : %u\n", RxTcpPortStatsCnctRsp.ulEnableStatsFlag);
    printf("| RxPktCnt             : %u\n", RxTcpPortStatsCnctRsp.ulRxPktCnt);
    printf("| LastLocalTimestamp   : 0x%08x\n", RxTcpPortStatsCnctRsp.ulLastLocalTimestamp);
    printf("\n");

    *f_pulRxCnctId = RxTcpPortStatsCnctRsp.SubObjectIdGet.ulSubObjectId;
    *f_pulGetMode  = RxTcpPortStatsCnctRsp.SubObjectIdGet.ulGetMode;
    
    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintRxIpPortStats

Description:    Prints the statistics of a Rx IP port.

Note:           See the Vocallo Cell and Packet Processor (CPP) API
                documentation for the cOCTVC1_CPP_MSG_RX_IP_PORT_STATS_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintRxIpPortStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                            tOCTVC1_HANDLE             *f_phRxIpPort,
                                            tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode)
{
    tOCTVC1_CPP_MSG_RX_IP_PORT_STATS_CMD RxIpPortStatsCmd;
    tOCTVC1_CPP_MSG_RX_IP_PORT_STATS_RSP RxIpPortStatsRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
    char                                 szLocalIpAddr[40];
    tOCT_UINT32                          ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_CPP_MSG_RX_IP_PORT_STATS_CMD_DEF(&RxIpPortStatsCmd);
    RxIpPortStatsCmd.ObjectGet.hObject   = *f_phRxIpPort;
    RxIpPortStatsCmd.ObjectGet.ulGetMode = *f_pulGetMode;
    mOCTVC1_CPP_MSG_RX_IP_PORT_STATS_CMD_SWAP(&RxIpPortStatsCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &RxIpPortStatsCmd;
    CmdExecuteParms.pRsp           = &RxIpPortStatsRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(RxIpPortStatsRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_CPP_MSG_RX_IP_PORT_STATS_RSP_SWAP(&RxIpPortStatsRsp);

    /*
     * Print the statistics.
     */
    printf("+-- RX IP PORT STATISTICS (%08x-%08x-%08x) -----------------------\n",
            RxIpPortStatsRsp.ObjectGet.hObject.aulHandle[0],
            RxIpPortStatsRsp.ObjectGet.hObject.aulHandle[1],
            RxIpPortStatsRsp.ObjectGet.hObject.aulHandle[2]);
    OctVocSamplesIpAddr2Str(szLocalIpAddr, &RxIpPortStatsRsp.LocalIpAddr);
    printf("| LocalIpAddr          : %s\n", szLocalIpAddr);
    printf("| EnableStatsFlag      : %u\n", RxIpPortStatsRsp.ulEnableStatsFlag);
    printf("| RxUnknownProtocolCnt : %u\n", RxIpPortStatsRsp.ulRxUnknownProtocolCnt);
    printf("| RxIcmpCnt            : %u\n", RxIpPortStatsRsp.ulRxIcmpCnt);
    printf("| RxIgmpCnt            : %u\n", RxIpPortStatsRsp.ulRxIgmpCnt);
    printf("| RxUdpCnt             : %u\n", RxIpPortStatsRsp.ulRxUdpCnt);
    printf("| RxTcpCnt             : %u\n", RxIpPortStatsRsp.ulRxTcpCnt);
    printf("| RxEspCnt             : %u\n", RxIpPortStatsRsp.ulRxEspCnt);
    printf("| RxSegmentedCnt       : %u\n", RxIpPortStatsRsp.ulRxSegmentedCnt);
    printf("\n");

    *f_phRxIpPort = RxIpPortStatsRsp.ObjectGet.hObject;
    *f_pulGetMode = RxIpPortStatsRsp.ObjectGet.ulGetMode;

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintModuleGlobalStats

Description:    Prints the global CPP statistics.

Note:           See the Vocallo Cell and Packet Processor (CPP) API
                documentation for the cOCTVC1_CPP_MSG_MODULE_STATS_GLOBAL_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintModuleGlobalStats(tPOCTVC1_PKT_API_SESS f_pPktApiSess)
{
    tOCTVC1_CPP_MSG_MODULE_STATS_GLOBAL_CMD ModuleStatsGlobalCmd;
    tOCTVC1_CPP_MSG_MODULE_STATS_GLOBAL_RSP ModuleStatsGlobalRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS       CmdExecuteParms;
    tOCT_UINT32                             ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_CPP_MSG_MODULE_STATS_GLOBAL_CMD_DEF(&ModuleStatsGlobalCmd);
    mOCTVC1_CPP_MSG_MODULE_STATS_GLOBAL_CMD_SWAP(&ModuleStatsGlobalCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &ModuleStatsGlobalCmd;
    CmdExecuteParms.pRsp           = &ModuleStatsGlobalRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(ModuleStatsGlobalRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_CPP_MSG_MODULE_STATS_GLOBAL_RSP_SWAP(&ModuleStatsGlobalRsp);

    /*
     * Print the statistics.
     */
    printf("+-- GLOBAL CPP STATISTICS ----------------------------------------------------\n");
    printf("| ControlRxPktCnt              : %u\n", ModuleStatsGlobalRsp.ulControlRxPktCnt);
    printf("| DataRxPktCnt                 : %u\n", ModuleStatsGlobalRsp.ulDataRxPktCnt);
    printf("| ControlBadHdrLenCnt          : %u\n", ModuleStatsGlobalRsp.ulControlBadHdrLenCnt);
    printf("| DataBadHdrLenCnt             : %u\n", ModuleStatsGlobalRsp.ulDataBadHdrLenCnt);
    printf("| InvalidPktFormatCnt          : %u\n", ModuleStatsGlobalRsp.ulInvalidPktFormatCnt);
    printf("| NoFwdPktCnt                  : %u\n", ModuleStatsGlobalRsp.ulNoFwdPktCnt);
    printf("| CppCmdOverflowCnt            : %u\n", ModuleStatsGlobalRsp.ulCppCmdOverflowCnt);
    printf("| TxPktQueueOverflowFlag       : %u\n", ModuleStatsGlobalRsp.ulTxPktQueueOverflowFlag);
    printf("| TxPktQueueOverflowFifoPoolId : 0x%08x\n", ModuleStatsGlobalRsp.ulTxPktQueueOverflowFifoPoolId);
    printf("| TxPktQueueOverflowFifoIndex  : %u\n", ModuleStatsGlobalRsp.ulTxPktQueueOverflowFifoIndex);
    printf("| RxFifoResynchFlag            : %u\n", ModuleStatsGlobalRsp.ulRxFifoResynchFlag);
    printf("| RxFifoResynchFifoPoolId      : 0x%08x\n", ModuleStatsGlobalRsp.ulRxFifoResynchFifoPoolId);
    printf("| RxFifoResynchFifoIndex       : %u\n", ModuleStatsGlobalRsp.ulRxFifoResynchFifoIndex);
    printf("\n");

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintModuleEthStats

Description:    Prints the global Ethernet statistics.

Note:           See the Vocallo Cell and Packet Processor (CPP) API
                documentation for the cOCTVC1_CPP_MSG_MODULE_STATS_ETH_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintModuleEthStats(tPOCTVC1_PKT_API_SESS f_pPktApiSess,
                                             tOCT_UINT32           f_ulEthPort)
{
    tOCTVC1_CPP_MSG_MODULE_STATS_ETH_CMD ModuleStatsEthCmd;
    tOCTVC1_CPP_MSG_MODULE_STATS_ETH_RSP ModuleStatsEthRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS    CmdExecuteParms;
    tOCT_UINT32                          ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_CPP_MSG_MODULE_STATS_ETH_CMD_DEF(&ModuleStatsEthCmd);
    ModuleStatsEthCmd.ulEthPort = f_ulEthPort;
    mOCTVC1_CPP_MSG_MODULE_STATS_ETH_CMD_SWAP(&ModuleStatsEthCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd           = &ModuleStatsEthCmd;
    CmdExecuteParms.pRsp           = &ModuleStatsEthRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(ModuleStatsEthRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_CPP_MSG_MODULE_STATS_ETH_RSP_SWAP(&ModuleStatsEthRsp);

    /*
     * Print the statistics.
     */
    printf("+-- GLOBAL ETHERNET STATISTICS (PORT %u) --------------------------------------\n", f_ulEthPort);
    printf("| EthPort               : %u\n", ModuleStatsEthRsp.ulEthPort);
    printf("| EthRxPktCnt           : %u\n", ModuleStatsEthRsp.ulEthRxPktCnt);
    printf("| EthTxPktCnt           : %u\n", ModuleStatsEthRsp.ulEthTxPktCnt);
    printf("| EthRxByteCnt          : %u\n", ModuleStatsEthRsp.ulEthRxByteCnt);
    printf("| EthTxByteCnt          : %u\n", ModuleStatsEthRsp.ulEthTxByteCnt);
    printf("| EthBadHdrCnt          : %u\n", ModuleStatsEthRsp.ulEthBadHdrCnt);
    printf("| EthBadHdrLenCnt       : %u\n", ModuleStatsEthRsp.ulEthBadHdrLenCnt);
    printf("| Eth8023BadLlcOuiCnt   : %u\n", ModuleStatsEthRsp.ulEth8023BadLlcOuiCnt);
    printf("| RxFifoReSyncCnt       : %u\n", ModuleStatsEthRsp.ulRxFifoReSyncCnt);
    printf("| TxPktQueueOverflowCnt : %u\n", ModuleStatsEthRsp.ulTxPktQueueOverflowCnt);
    printf("\n");

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintModuleIpStats

Description:    Prints the global IP statistics.

Note:           See the Vocallo Cell and Packet Processor (CPP) API
                documentation for the cOCTVC1_CPP_MSG_MODULE_STATS_IP_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintModuleIpStats(tPOCTVC1_PKT_API_SESS f_pPktApiSess)
{
    tOCTVC1_CPP_MSG_MODULE_STATS_IP_CMD ModuleStatsIpCmd;
    tOCTVC1_CPP_MSG_MODULE_STATS_IP_RSP ModuleStatsIpRsp;
    tOCTVC1_PKT_API_CMD_EXECUTE_PARMS   CmdExecuteParms;
    tOCT_UINT32                         ulResult;

    /*
     * Prepare command data.
     */
    mOCTVC1_CPP_MSG_MODULE_STATS_IP_CMD_DEF(&ModuleStatsIpCmd);
    mOCTVC1_CPP_MSG_MODULE_STATS_IP_CMD_SWAP(&ModuleStatsIpCmd);

    /*
     * Execute the command.
     */
    mOCTVC1_PKT_API_CMD_EXECUTE_PARMS_DEF(&CmdExecuteParms);
    CmdExecuteParms.pCmd = &ModuleStatsIpCmd;
    CmdExecuteParms.pRsp = &ModuleStatsIpRsp;
    CmdExecuteParms.ulMaxRspLength = sizeof(ModuleStatsIpRsp);
    ulResult = OctVc1PktApiSessCmdExecute(f_pPktApiSess, &CmdExecuteParms);
    if (cOCTVC1_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Swap the command response.
     */
    mOCTVC1_CPP_MSG_MODULE_STATS_IP_RSP_SWAP(&ModuleStatsIpRsp);

    /*
     * Print the statistics.
     */
    printf("+-- GLOBAL IP STATISTICS -----------------------------------------------------\n");
    printf("| IpRxPktCnt            : %u\n", ModuleStatsIpRsp.ulIpRxPktCnt);
    printf("| IpTxPktCnt            : %u\n", ModuleStatsIpRsp.ulIpTxPktCnt);
    printf("| IpRxUnassignedAddrCnt : %u\n", ModuleStatsIpRsp.ulIpRxUnassignedAddrCnt);
    printf("| IpBadHdrCnt           : %u\n", ModuleStatsIpRsp.ulIpBadHdrCnt);
    printf("| IpBadChecksumCnt      : %u\n", ModuleStatsIpRsp.ulIpBadChecksumCnt);
    printf("| UdpRxPktCnt           : %u\n", ModuleStatsIpRsp.ulUdpRxPktCnt);
    printf("| UdpTxPktCnt           : %u\n", ModuleStatsIpRsp.ulUdpTxPktCnt);
    printf("| UdpBadHdrLenCnt       : %u\n", ModuleStatsIpRsp.ulUdpBadHdrLenCnt);
    printf("| UdpBadChecksumCnt     : %u\n", ModuleStatsIpRsp.ulUdpBadChecksumCnt);
    printf("| TcpRxPktCnt           : %u\n", ModuleStatsIpRsp.ulTcpRxPktCnt);
    printf("| TcpBadHdrLenCnt       : %u\n", ModuleStatsIpRsp.ulTcpBadHdrLenCnt);
    printf("| TcpBadChecksumCnt     : %u\n", ModuleStatsIpRsp.ulTcpBadChecksumCnt);
    printf("| T38BadPktLenCnt       : %u\n", ModuleStatsIpRsp.ulT38BadPktLenCnt);
    printf("| RtpBadVersionCnt      : %u\n", ModuleStatsIpRsp.ulRtpBadVersionCnt);
    printf("| RtpBadHdrLenCnt       : %u\n", ModuleStatsIpRsp.ulRtpBadHdrLenCnt);
    printf("\n");

    return cOCTVC1_RC_OK;

ErrorHandling:
    return ulResult;
}


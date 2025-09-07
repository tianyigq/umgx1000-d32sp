/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: octvocsamples_cpp_api_stats.h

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

#ifndef __OCTVOCSAMPLES_CPP_API_STATS_H__
#define __OCTVOCSAMPLES_CPP_API_STATS_H__

#include "vocallo/pkt_api/octvc1_pkt_api.h"

#ifdef __cplusplus
extern "C" {                                    /* Assume C declarations for C++ */
#endif /* __cplusplus */

/***************************  FUNCTION PROTOTYPES  ***************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintRxUdpPortStats

Description:    Prints the statistics of a Rx UDP port.

Note:           See the Vocallo Cell and Packet Processor (CPP) API
                documentation for the cOCTVC1_CPP_MSG_RX_UDP_PORT_STATS_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintRxUdpPortStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                             tOCTVC1_HANDLE             *f_phRxUdpPort,
                                             tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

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
                                             tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintTxUdpCnctStats

Description:    Prints the statistics of a Tx UDP connection.

Note:           See the Vocallo Cell and Packet Processor (CPP) API
                documentation for the cOCTVC1_CPP_MSG_TX_UDP_CNCT_STATS_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintTxUdpCnctStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                             tOCTVC1_HANDLE             *f_phTxUdpCnct,
                                             tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintRxTcpPortStats

Description:    Prints the statistics of a Rx TCP port.

Note:           See the Vocallo Cell and Packet Processor (CPP) API
                documentation for the cOCTVC1_CPP_MSG_RX_TCP_PORT_STATS_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintRxTcpPortStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                             tOCTVC1_HANDLE             *f_phRxTcpPort,
                                             tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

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
                                             tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintRxIpPortStats

Description:    Prints the statistics of a Rx IP port.

Note:           See the Vocallo Cell and Packet Processor (CPP) API
                documentation for the cOCTVC1_CPP_MSG_RX_IP_PORT_STATS_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintRxIpPortStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                            tOCTVC1_HANDLE             *f_phRxIpPort,
                                            tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintModuleGlobalStats

Description:    Prints the global CPP statistics.

Note:           See the Vocallo Cell and Packet Processor (CPP) API
                documentation for the cOCTVC1_CPP_MSG_MODULE_STATS_GLOBAL_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintModuleGlobalStats(tPOCTVC1_PKT_API_SESS f_pPktApiSess);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintModuleEthStats

Description:    Prints the global Ethernet statistics.

Note:           See the Vocallo Cell and Packet Processor (CPP) API
                documentation for the cOCTVC1_CPP_MSG_MODULE_STATS_ETH_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintModuleEthStats(tPOCTVC1_PKT_API_SESS f_pPktApiSess,
                                             tOCT_UINT32           f_ulEthPort);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintModuleIpStats

Description:    Prints the global IP statistics.

Note:           See the Vocallo Cell and Packet Processor (CPP) API
                documentation for the cOCTVC1_CPP_MSG_MODULE_STATS_IP_CID
                command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintModuleIpStats(tPOCTVC1_PKT_API_SESS f_pPktApiSess);

#ifdef __cplusplus
}                                               /* End of extern "C" { */
#endif /* __cplusplus */

#endif /* __OCTVOCSAMPLES_CPP_API_STATS_H__ */


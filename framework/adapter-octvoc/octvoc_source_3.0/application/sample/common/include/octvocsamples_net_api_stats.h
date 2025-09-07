/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: octvocsamples_net_api_stats.h

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

    Vocallo Network (NET) API statistics.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 27374 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTVOCSAMPLES_NET_API_STATS_H__
#define __OCTVOCSAMPLES_NET_API_STATS_H__

#include "vocallo/pkt_api/octvc1_pkt_api.h"

#ifdef __cplusplus
extern "C" {                                    /* Assume C declarations for C++ */
#endif /* __cplusplus */

/***************************  FUNCTION PROTOTYPES  ***************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintEthLinkInfo

Description:    Prints the information of an Ethernet link.

Note:           See the Vocallo Network (NET) API documentation for the
                cOCTVC1_NET_MSG_ETH_LINK_INFO_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintEthLinkInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                          tOCTVC1_HANDLE             *f_phEthLink,
                                          tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintEthLinkStats

Description:    Prints the statistics of an Ethernet link.

Note:           See the Vocallo Network (NET) API documentation for the
                cOCTVC1_NET_MSG_ETH_LINK_STATS_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintEthLinkStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                           tOCTVC1_HANDLE             *f_phEthLink,
                                           tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintLocalHostInfo

Description:    Prints the information of a local host.

Note:           See the Vocallo Network (NET) API documentation for the
                cOCTVC1_NET_MSG_LOCAL_HOST_INFO_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintLocalHostInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                            tOCTVC1_HANDLE             *f_phLocalHost,
                                            tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintModuleNetConfigInfo

Description:    Prints the NET API module configuration parameters.

Note:           See the Vocallo Network (NET) API documentation for the
                cOCTVC1_NET_MSG_MODULE_GET_CONFIG_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintModuleNetConfigInfo(tPOCTVC1_PKT_API_SESS f_pPktApiSess);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintRtpSessionInfo

Description:    Prints the information of a RTP session.

Note:           See the Vocallo Network (NET) API documentation for the
                cOCTVC1_NET_MSG_RTP_SESSION_INFO_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintRtpSessionInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                             tOCTVC1_HANDLE             *f_phRtpSession,
                                             tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintRtpSessionStats

Description:    Prints the statistics of a RTP session.

Note:           See the Vocallo Network (NET) API documentation for the
                cOCTVC1_NET_MSG_RTP_SESSION_STATS_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintRtpSessionStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                              tOCTVC1_HANDLE             *f_phRtpSession,
                                              tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintRtpSessionMemberInfo

Description:    Prints the information of a RTP session member.

Note:           See the Vocallo Network (NET) API documentation for the
                cOCTVC1_NET_MSG_RTP_SESSION_INFO_MEMBER_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintRtpSessionMemberInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                                   tOCTVC1_HANDLE             f_hRtpSession,
                                                   tOCT_UINT32                *f_pulMemberId,
                                                   tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintRtpSessionLocalMemberStats

Description:    Prints the statistics of a local member.

Note:           See the Vocallo Network (NET) API documentation for the
                cOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_LOCAL_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintRtpSessionLocalMemberStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                                         tOCTVC1_HANDLE             f_hRtpSession,
                                                         tOCT_UINT32                *f_pulLocalMemberId,
                                                         tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintRtpSessionRemoteMemberStats

Description:    Prints the statistics of a remote member.

Note:           See the Vocallo Network (NET) API documentation for the
                cOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_REMOTE_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintRtpSessionRemoteMemberStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                                          tOCTVC1_HANDLE             f_hRtpSession,
                                                          tOCT_UINT32                *f_pulRemoteMemberId,
                                                          tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintRtpSessionMemberSrtpInfo

Description:    Prints the SRTP information of a RTP session member.

Note:           See the Vocallo Network (NET) API documentation for the
                cOCTVC1_NET_MSG_RTP_SESSION_INFO_MEMBER_SRTP_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintRtpSessionMemberSrtpInfo(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                                       tOCTVC1_HANDLE             f_hRtpSession,
                                                       tOCT_UINT32                *f_pulMemberId,
                                                       tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesPrintRtpSessionMemberSrtpStats

Description:    Prints the SRTP statistics of a RTP session member.

Note:           See the Vocallo Network (NET) API documentation for the
                cOCTVC1_NET_MSG_RTP_SESSION_STATS_MEMBER_SRTP_CID command.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesPrintRtpSessionMemberSrtpStats(tPOCTVC1_PKT_API_SESS      f_pPktApiSess,
                                                        tOCTVC1_HANDLE             f_hRtpSession,
                                                        tOCT_UINT32                *f_pulMemberId,
                                                        tOCTVC1_OBJECT_CURSOR_ENUM *f_pulGetMode);

#ifdef __cplusplus
}                                               /* End of extern "C" { */
#endif /* __cplusplus */

#endif /* __OCTVOCSAMPLES_NET_API_STATS_H__ */


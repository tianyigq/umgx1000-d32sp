/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: net_api_cmd_handlers.c

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description:

    Vocallo Network (NET) API command handlers.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 27374 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/***************************  INCLUDE FILES  *********************************/

#include <stdlib.h>

/* Vocallo samples' common header files */
#include "octvocsamples_net_api_stats.h"
#include "octvocsamples_pkt_api_session.h"
#include "octvocsamples_string_utils.h"

/* Console application's header files */
#include "net_api_cmd_handlers.h"

/***************************  DEFINES  ***************************************/

/*
 * Command usage and help strings.
 */
#define cNET_ETH_LINK_INFO_CMD_USAGE                   "net-eth-link-info [ hEthLink ]"
#define cNET_ETH_LINK_INFO_CMD_HELP                    "Prints the information of an Ethernet link."
#define cNET_ETH_LINK_STATS_CMD_USAGE                  "net-eth-link-stats [ hEthLink ]"
#define cNET_ETH_LINK_STATS_CMD_HELP                   "Prints the statistics of an Ethernet link."
#define cNET_LOCAL_HOST_INFO_CMD_USAGE                 "net-local-host-info [ hLocalHost ]"
#define cNET_LOCAL_HOST_INFO_CMD_HELP                  "Prints the information of a local host."
#define cNET_MODULE_CONFIG_INFO_CMD_USAGE              "net-module-config-info"
#define cNET_MODULE_CONFIG_INFO_CMD_HELP               "Prints the NET API module configuration parameters."
#define cNET_RTP_SESSION_INFO_CMD_USAGE                "net-rtp-session-info [ hRtpSession ]"
#define cNET_RTP_SESSION_INFO_CMD_HELP                 "Prints the information of a RTP session."
#define cNET_RTP_SESSION_STATS_CMD_USAGE               "net-rtp-session-stats [ hRtpSession ]"
#define cNET_RTP_SESSION_STATS_CMD_HELP                "Prints the statistics of a RTP session."
#define cNET_RTP_SESSION_MEMBER_INFO_CMD_USAGE         "net-rtp-session-member-info hRtpSession [ memberId ]"
#define cNET_RTP_SESSION_MEMBER_INFO_CMD_HELP          "Prints the information of a RTP session member."
#define cNET_RTP_SESSION_LOCAL_MEMBER_STATS_CMD_USAGE  "net-rtp-session-local-member-stats hRtpSession [ localMemberId ]"
#define cNET_RTP_SESSION_LOCAL_MEMBER_STATS_CMD_HELP   "Prints the statistics of a local member."
#define cNET_RTP_SESSION_REMOTE_MEMBER_STATS_CMD_USAGE "net-rtp-session-remote-member-stats hRtpSession [ remoteMemberId ]"
#define cNET_RTP_SESSION_REMOTE_MEMBER_STATS_CMD_HELP  "Prints the statistics of a remote member."
#define cNET_RTP_SESSION_MEMBER_SRTP_INFO_CMD_USAGE    "net-rtp-session-member-srtp-info hRtpSession [ memberId ]"
#define cNET_RTP_SESSION_MEMBER_SRTP_INFO_CMD_HELP     "Prints the SRTP information of a RTP session member."
#define cNET_RTP_SESSION_MEMBER_SRTP_STATS_CMD_USAGE   "net-rtp-session-member-srtp-stats hRtpSession [ memberId ]"
#define cNET_RTP_SESSION_MEMBER_SRTP_STATS_CMD_HELP    "Prints the SRTP statistics of a RTP session member."

/***************************  PRIVATE FUNCTIONS  *****************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnNetEthLinkInfoCmd

Description:    "net-eth-link-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnNetEthLinkInfoCmd(tOCT_SHELL_OBJ f_shell,
                               char           *f_papszToken[],
                               tOCT_UINT32    f_ulTokens,
                               void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hEthLink;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hEthLink, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintEthLinkInfo(pPktApiInfo->pPktApiSess,
                                                 &hEthLink,
                                                 &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintEthLinkInfo() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnNetEthLinkStatsCmd

Description:    "net-eth-link-stats" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnNetEthLinkStatsCmd(tOCT_SHELL_OBJ f_shell,
                                char           *f_papszToken[],
                                tOCT_UINT32    f_ulTokens,
                                void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hEthLink;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hEthLink, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintEthLinkStats(pPktApiInfo->pPktApiSess,
                                                  &hEthLink,
                                                  &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintEthLinkStats() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnNetLocalHostInfoCmd

Description:    "net-local-host-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnNetLocalHostInfoCmd(tOCT_SHELL_OBJ f_shell,
                                 char           *f_papszToken[],
                                 tOCT_UINT32    f_ulTokens,
                                 void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hLocalHost;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hLocalHost, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintLocalHostInfo(pPktApiInfo->pPktApiSess,
                                                   &hLocalHost,
                                                   &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintLocalHostInfo() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnNetRtpSessionInfoCmd

Description:    "net-rtp-session-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnNetModuleConfigInfoCmd(tOCT_SHELL_OBJ f_shell,
                                    char           *f_papszToken[],
                                    tOCT_UINT32    f_ulTokens,
                                    void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCT_UINT32                  ulResult;

    /* Unreferenced parameters. */
    (void)f_papszToken;
    (void)f_ulTokens;
    
    ulResult = OctVocSamplesPrintModuleNetConfigInfo(pPktApiInfo->pPktApiSess);
    if (cOCTVC1_RC_OK != ulResult)
    {
        OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintModuleNetConfigInfo() failed, rc = 0x%08x\n", ulResult);
    }

    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnNetRtpSessionInfoCmd

Description:    "net-rtp-session-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnNetRtpSessionInfoCmd(tOCT_SHELL_OBJ f_shell,
                                  char           *f_papszToken[],
                                  tOCT_UINT32    f_ulTokens,
                                  void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hRtpSession;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hRtpSession, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintRtpSessionInfo(pPktApiInfo->pPktApiSess,
                                                    &hRtpSession,
                                                    &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintRtpSessionInfo() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnNetRtpSessionStatsCmd

Description:    "net-rtp-session-stats" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnNetRtpSessionStatsCmd(tOCT_SHELL_OBJ f_shell,
                                   char           *f_papszToken[],
                                   tOCT_UINT32    f_ulTokens,
                                   void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hRtpSession;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    if (2 == f_ulTokens)
    {
        OctVocStr2Handle(&hRtpSession, f_papszToken[1]);
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintRtpSessionStats(pPktApiInfo->pPktApiSess,
                                                     &hRtpSession,
                                                     &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintRtpSessionStats() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnNetRtpSessionMemberInfoCmd

Description:    "net-rtp-session-member-info" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnNetRtpSessionMemberInfoCmd(tOCT_SHELL_OBJ f_shell,
                                        char           *f_papszToken[],
                                        tOCT_UINT32    f_ulTokens,
                                        void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hRtpSession;
    tOCT_UINT32                  ulMemberId;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    OctVocStr2Handle(&hRtpSession, f_papszToken[1]);
    if (3 == f_ulTokens)
    {
        ulMemberId = strtol(f_papszToken[2], NULL, 16);
        ulGetMode  = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintRtpSessionMemberInfo(pPktApiInfo->pPktApiSess,
                                                          hRtpSession,
                                                          &ulMemberId,
                                                          &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintRtpSessionMemberInfo() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnNetRtpSessionLocalMemberStatsCmd

Description:    "net-rtp-session-local-member-stats" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnNetRtpSessionLocalMemberStatsCmd(tOCT_SHELL_OBJ f_shell,
                                              char           *f_papszToken[],
                                              tOCT_UINT32    f_ulTokens,
                                              void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hRtpSession;
    tOCT_UINT32                  ulLocalMemberId;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    OctVocStr2Handle(&hRtpSession, f_papszToken[1]);
    if (3 == f_ulTokens)
    {
        ulLocalMemberId = strtol(f_papszToken[2], NULL, 16);
        ulGetMode  = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintRtpSessionLocalMemberStats(pPktApiInfo->pPktApiSess,
                                                                hRtpSession,
                                                                &ulLocalMemberId,
                                                                &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintRtpSessionLocalMemberStats() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnNetRtpSessionRemoteMemberStatsCmd

Description:    "net-rtp-session-remote-member-stats" command handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnNetRtpSessionRemoteMemberStatsCmd(tOCT_SHELL_OBJ f_shell,
                                               char           *f_papszToken[],
                                               tOCT_UINT32    f_ulTokens,
                                               void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hRtpSession;
    tOCT_UINT32                  ulRemoteMemberId;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    OctVocStr2Handle(&hRtpSession, f_papszToken[1]);
    if (3 == f_ulTokens)
    {
        ulRemoteMemberId = strtol(f_papszToken[2], NULL, 16);
        ulGetMode  = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintRtpSessionRemoteMemberStats(pPktApiInfo->pPktApiSess,
                                                                 hRtpSession,
                                                                 &ulRemoteMemberId,
                                                                 &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintRtpSessionRemoteMemberStats() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnNetRtpSessionMemberSrtpInfoCmd

Description:    "net-rtp-session-member-srtp-info" commants handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnNetRtpSessionMemberSrtpInfoCmd(tOCT_SHELL_OBJ f_shell,
                                            char           *f_papszToken[],
                                            tOCT_UINT32    f_ulTokens,
                                            void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hRtpSession;
    tOCT_UINT32                  ulMemberId;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    OctVocStr2Handle(&hRtpSession, f_papszToken[1]);
    if (3 == f_ulTokens)
    {
        ulMemberId = strtol(f_papszToken[2], NULL, 16);
        ulGetMode  = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintRtpSessionMemberSrtpInfo(pPktApiInfo->pPktApiSess,
                                                              hRtpSession,
                                                              &ulMemberId,
                                                              &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintRtpSessionMemberSrtpInfo() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OnNetRtpSessionMemberSrtpStatsCmd

Description:    "net-rtp-session-member-srtp-stats" commants handler.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int OnNetRtpSessionMemberSrtpStatsCmd(tOCT_SHELL_OBJ f_shell,
                                             char           *f_papszToken[],
                                             tOCT_UINT32    f_ulTokens,
                                             void           *f_pvContext)
{
    tPOCTVOCSAMPLES_PKT_API_INFO pPktApiInfo = (tPOCTVOCSAMPLES_PKT_API_INFO)f_pvContext;
    tOCTVC1_HANDLE               hRtpSession;
    tOCT_UINT32                  ulMemberId;
    tOCT_UINT32                  ulGetMode;
    tOCT_UINT32                  ulResult;

    OctVocStr2Handle(&hRtpSession, f_papszToken[1]);
    if (3 == f_ulTokens)
    {
        ulMemberId = strtol(f_papszToken[2], NULL, 16);
        ulGetMode  = cOCTVC1_OBJECT_CURSOR_ENUM_SPECIFIC;
    }
    else
    {
        ulGetMode = cOCTVC1_OBJECT_CURSOR_ENUM_FIRST;
    }

    do
    {
        ulResult = OctVocSamplesPrintRtpSessionMemberSrtpStats(pPktApiInfo->pPktApiSess,
                                                               hRtpSession,
                                                               &ulMemberId,
                                                               &ulGetMode);
        if (cOCTVC1_RC_OK != ulResult)
        {
            OctShellWrite_va(f_shell, "Error: OctVocSamplesPrintRtpSessionMemberSrtpStats() failed, rc = 0x%08x\n", ulResult);
            goto ErrorHandling;
        }
    }
    while (cOCTVC1_OBJECT_CURSOR_ENUM_DONE != ulGetMode);

    return cOCT_SHELL_SESSION_CONTINUE;

ErrorHandling:
    return cOCT_SHELL_SESSION_CONTINUE;
}

/***************************  PUBLIC FUNCTIONS  ******************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       ShellAddNetApiCommands

Description:    Add the Network (NET) API commands to the command-line interpreter.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int ShellAddNetApiCommands(tOCT_SHELL_OBJ f_shell)
{
    if (!OctShellAddCommand(f_shell,
                            OnNetRtpSessionMemberSrtpStatsCmd,
                            "net-rtp-session-member-srtp-stats",
                            cNET_RTP_SESSION_MEMBER_SRTP_STATS_CMD_USAGE,
                            cNET_RTP_SESSION_MEMBER_SRTP_STATS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_1 | cOCT_SHELL_PARAM_MASK_2) ||
        !OctShellAddCommand(f_shell,
                            OnNetRtpSessionMemberSrtpInfoCmd,
                            "net-rtp-session-member-srtp-info",
                            cNET_RTP_SESSION_MEMBER_SRTP_INFO_CMD_USAGE,
                            cNET_RTP_SESSION_MEMBER_SRTP_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_1 | cOCT_SHELL_PARAM_MASK_2) ||
        !OctShellAddCommand(f_shell,
                            OnNetRtpSessionRemoteMemberStatsCmd,
                            "net-rtp-session-remote-member-stats",
                            cNET_RTP_SESSION_REMOTE_MEMBER_STATS_CMD_USAGE,
                            cNET_RTP_SESSION_REMOTE_MEMBER_STATS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_1 | cOCT_SHELL_PARAM_MASK_2) ||
        !OctShellAddCommand(f_shell,
                            OnNetRtpSessionLocalMemberStatsCmd,
                            "net-rtp-session-local-member-stats",
                            cNET_RTP_SESSION_LOCAL_MEMBER_STATS_CMD_USAGE,
                            cNET_RTP_SESSION_LOCAL_MEMBER_STATS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_1 | cOCT_SHELL_PARAM_MASK_2) ||
        !OctShellAddCommand(f_shell,
                            OnNetRtpSessionMemberInfoCmd,
                            "net-rtp-session-member-info",
                            cNET_RTP_SESSION_MEMBER_INFO_CMD_USAGE,
                            cNET_RTP_SESSION_MEMBER_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_1 | cOCT_SHELL_PARAM_MASK_2) ||
        !OctShellAddCommand(f_shell,
                            OnNetRtpSessionStatsCmd,
                            "net-rtp-session-stats",
                            cNET_RTP_SESSION_STATS_CMD_USAGE,
                            cNET_RTP_SESSION_STATS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnNetRtpSessionInfoCmd,
                            "net-rtp-session-info",
                            cNET_RTP_SESSION_INFO_CMD_USAGE,
                            cNET_RTP_SESSION_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnNetModuleConfigInfoCmd,
                            "net-module-config-info",
                            cNET_MODULE_CONFIG_INFO_CMD_USAGE,
                            cNET_MODULE_CONFIG_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE) ||
        !OctShellAddCommand(f_shell,
                            OnNetLocalHostInfoCmd,
                            "net-local-host-info",
                            cNET_LOCAL_HOST_INFO_CMD_USAGE,
                            cNET_LOCAL_HOST_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnNetEthLinkStatsCmd,
                            "net-eth-link-stats",
                            cNET_ETH_LINK_STATS_CMD_USAGE,
                            cNET_ETH_LINK_STATS_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1) ||
        !OctShellAddCommand(f_shell,
                            OnNetEthLinkInfoCmd,
                            "net-eth-link-info",
                            cNET_ETH_LINK_INFO_CMD_USAGE,
                            cNET_ETH_LINK_INFO_CMD_HELP,
                            cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1))
    {
        /* An error has occurred. */
        return 0;
    }

    return 1;
}


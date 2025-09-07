/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: vspmp_vid_api_cmd_handlers.h

Copyright (c) 2013 Octasic Inc. All rights reserved.
    
Description:

    Vocallo Scheduled Process Media Processor (VSPMP) Video API command handlers.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit OCTVOC-02.00.02-B6-PR (2013/08/14)

$Revision: 27374 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __STATS_CONSOLE_VSPMP_VID_API_CMD_HANDLERS_H__
#define __STATS_CONSOLE_VSPMP_VID_API_CMD_HANDLERS_H__

#include "oct_common_shell.h"

#ifdef __cplusplus
extern "C" {                                    /* Assume C declarations for C++ */
#endif /* __cplusplus */

/***************************  FUNCTION PROTOTYPES  ***************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       ShellAddVspmpVidApiCommands

Description:    Add the Scheduled Process Media Processor (VSPMP) Video API
                commands to the command-line interpreter.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int ShellAddVspmpVidApiCommands(tOCT_SHELL_OBJ f_shell);

#ifdef __cplusplus
}                                               /* End of extern "C" { */
#endif /* __cplusplus */

#endif /* __STATS_CONSOLE_VSPMP_VID_API_CMD_HANDLERS_H__ */

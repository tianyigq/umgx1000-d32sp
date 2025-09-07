/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: oct_common_shell.h

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

    Command-line interpreter.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCT_COMMON_SHELL_H__
#define __OCT_COMMON_SHELL_H__

#include <stdio.h>
#include "octdev_types.h"

#ifdef __cplusplus
extern "C" {                                    /* Assume C declarations for C++ */
#endif /* __cplusplus */

/***************************  TYPE DEFINITIONS  ******************************/

/*
 * Shell object.
 */
typedef struct tOCT_SHELL_TAG *tOCT_SHELL_OBJ;

/*
 * Default shell values.
 */
#define cOCT_SHELL_DEFAULT_INPUT  stdin
#define cOCT_SHELL_DEFAULT_OUTPUT stdout
#define cOCT_SHELL_DEFAULT_PROMPT "prompt> "

/*
 * This mask specifies the number of allowed parameters.
 */
#define cOCT_SHELL_PARAM_MASK_NONE 0x0001
#define cOCT_SHELL_PARAM_MASK_1    0x0002
#define cOCT_SHELL_PARAM_MASK_2    0x0004
#define cOCT_SHELL_PARAM_MASK_3    0x0008
#define cOCT_SHELL_PARAM_MASK_4    0x0010
#define cOCT_SHELL_PARAM_MASK_5    0x0020
#define cOCT_SHELL_PARAM_MASK_6    0x0040
#define cOCT_SHELL_PARAM_MASK_7    0x0080
#define cOCT_SHELL_PARAM_MASK_8    0x0100
#define cOCT_SHELL_PARAM_MASK_9    0x0200
#define cOCT_SHELL_PARAM_MASK_10   0x0400
#define cOCT_SHELL_PARAM_MASK_11   0x0800
#define cOCT_SHELL_PARAM_MASK_12   0x1000
#define cOCT_SHELL_PARAM_MASK_13   0x2000
#define cOCT_SHELL_PARAM_MASK_14   0x4000
#define cOCT_SHELL_PARAM_MASK_15   0x8000

/*
 * Callback function prototypes.
 */
typedef int (*tOCT_SHELL_COMMAND_CALLBACK_FN) (tOCT_SHELL_OBJ f_shell,
                                               char           *f_papToken[],
        	                                   tOCT_UINT32    f_ulTokens,
                                               void           *f_pvContext);

/*
 * Return codes for the command callbacks.
 */
#define cOCT_SHELL_SESSION_QUIT     2
#define cOCT_SHELL_SESSION_FATAL    0
#define cOCT_SHELL_SESSION_CONTINUE 1

/***************************  FUNCTION PROTOTYPES  ***************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellNew

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellNew(tOCT_SHELL_OBJ *f_pShell);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellFree

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellFree(tOCT_SHELL_OBJ *f_pShell);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellSetPrompt

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellSetPrompt(tOCT_SHELL_OBJ f_shell,
                      const char     *f_pszPrompt);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellSetStreams

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellSetStreams(tOCT_SHELL_OBJ f_shell,
                       FILE           *f_fdInput,
                       FILE           *f_fdOutput);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellSetContext

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellSetContext(tOCT_SHELL_OBJ f_shell,
                       void           *f_pvContext);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellSetVariable

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellSetVariable(tOCT_SHELL_OBJ f_shell,
                        char           *f_pszName,
                        char           *f_pszValue);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellUnsetVariable

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellUnsetVariable(tOCT_SHELL_OBJ f_shell,
                          char           *f_pszName);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellGetVariable

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellGetVariable(tOCT_SHELL_OBJ f_shell,
                        char           *f_pszName,
                        char           **f_ppszValue);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellWrite_va

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellWrite_va(tOCT_SHELL_OBJ f_shell,
                     const char     *f_psz,
                     ...);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellAddCommand

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellAddCommand(tOCT_SHELL_OBJ                 f_shell,
                       tOCT_SHELL_COMMAND_CALLBACK_FN f_pfnCallback,
                       const char                     *f_pszToken,
                       const char                     *f_pszUsage,
                       const char                     *f_pszHelp,
                       tOCT_UINT32                    f_ulParamMask);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellRun

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellRun(tOCT_SHELL_OBJ f_shell);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellCommandSet

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellCommandSet(tOCT_SHELL_OBJ f_shell,
                       char           *f_papszToken[],
                       tOCT_UINT32    f_ulTokens,
                       void           *f_pvContext);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellCommandUnset

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellCommandUnset(tOCT_SHELL_OBJ f_shell,
                         char           *f_papszToken[],
                         tOCT_UINT32    f_ulTokens,
                         void           *f_pvContext);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellCommandEcho

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellCommandEcho(tOCT_SHELL_OBJ f_shell,
                        char           *f_papszToken[],
                        tOCT_UINT32    f_ulTokens,
                        void           *f_pvContext);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellCommandPrompt

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellCommandPrompt(tOCT_SHELL_OBJ f_shell,
                          char           *f_papszToken[],
                          tOCT_UINT32    f_ulTokens,
                          void           *f_pvContext);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellCommandSource

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellCommandSource(tOCT_SHELL_OBJ f_shell,
                          char           *f_papszToken[],
                          tOCT_UINT32    f_ulTokens,
                          void           *f_pvContext);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellCommandQuit

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellCommandQuit(tOCT_SHELL_OBJ f_shell,
                        char           *f_papszToken[],
                        tOCT_UINT32    f_ulTokens,
                        void           *f_pvContext);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellCommandHelp

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellCommandHelp(tOCT_SHELL_OBJ f_shell,
                        char           *f_papszToken[],
                        tOCT_UINT32    f_ulTokens,
                        void           *f_pvContext);

#ifdef __cplusplus
}                                               /* End of extern "C" { */
#endif /* __cplusplus */

#endif /* __OCT_COMMON_SHELL_H__ */


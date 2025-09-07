/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: oct_common_shell.c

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

/***************************  INCLUDE FILES  *********************************/

#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

/* Octasic applications' common header files */
#include "oct_common_ascii.h"
#include "oct_common_hash.h"
#include "oct_common_macro.h"
#include "oct_common_shell.h"

/***************************  TYPE DEFINITIONS  ******************************/

#define cOCT_SHELL_MAX_TOKENS   32
#define cOCT_SHELL_TOKEN_SIZE   40
#define cOCT_SHELL_PROMPT_SIZE  40
#define cOCT_SHELL_COMMAND_SIZE 1024

typedef struct tOCT_SHELL_COMMAND_TAG
{
    char                           szToken[cOCT_SHELL_TOKEN_SIZE + 1];
    char                           *pszUsage;
    char                           *pszHelp;
    tOCT_SHELL_COMMAND_CALLBACK_FN pfnCallback;
    tOCT_UINT32                    ulParamMask;
    struct tOCT_SHELL_COMMAND_TAG  *pLink;
} tOCT_SHELL_COMMAND, *tPOCT_SHELL_COMMAND, **tPPOCT_SHELL_COMMAND;

typedef struct tOCT_SHELL_TAG
{
    char                szPrompt[cOCT_SHELL_PROMPT_SIZE + 1];
    tPOCT_SHELL_COMMAND pCommand;
    tOCT_UINT32         ulCommands;
    FILE                *fdInput;
    FILE                *fdOutput;
    void                *pvContext;
    tOCT_HASH_OBJ       hashVars;
} tOCT_SHELL, *tPOCT_SHELL, **tPPOCT_SHELL;

typedef struct tOCT_SHELL_STANDARD_COMMAND_TAG
{
    const char                     *pszToken;
    const char                     *pszUsage;
    const char                     *pszHelp;
    tOCT_SHELL_COMMAND_CALLBACK_FN pfnCallback;
    tOCT_UINT32                    ulParamMask;
} tOCT_SHELL_STANDARD_COMMAND, *tPOCT_SHELL_STANDARD_COMMAND, **tPPOCT_SHELL_STANDARD_COMMAND;

/***************************  GLOBAL VARIABLES  ******************************/

static tOCT_SHELL_STANDARD_COMMAND g_aStandardCommand[] =
{
    {
        "help",
        "help [ command ]",
        "When the \"command\" parameter is not specified, help will list all "
        "commands which are currently available in the shell. If a command is "
        "specified, a complete description of the command will be displayed.",
        OctShellCommandHelp,
        cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1
    },
    {
        "?",
        "? [ command ]",
        "This is an alias for the help command.",
        OctShellCommandHelp,
        cOCT_SHELL_PARAM_MASK_NONE | cOCT_SHELL_PARAM_MASK_1
    },
    {
        "quit",
        "quit",
        "Terminates the current shell session.",
        OctShellCommandQuit,
        cOCT_SHELL_PARAM_MASK_NONE
    },
    {
        "source",
        "source filename",
        "Reads a file of commands and execute them.",
        OctShellCommandSource,
        cOCT_SHELL_PARAM_MASK_1
    },
    {
        "prompt",
        "prompt string",
        "This resets the current shell prompt to the specified string.",
        OctShellCommandPrompt,
        cOCT_SHELL_PARAM_MASK_1
    },
    {
        "unset",
        "unset name",
        "Unsets a variable from the shell environment.",
        OctShellCommandUnset,
        cOCT_SHELL_PARAM_MASK_1
    },
    {
        "set",
        "set [ name value ]",
        "Sets a variable called \"name\" to the specified value string. If no "
        "name and value pair is specified, all currently set variables will be "
        "listed.",
        OctShellCommandSet,
        cOCT_SHELL_PARAM_MASK_2 | cOCT_SHELL_PARAM_MASK_NONE
    },
    {
        "echo",
        "echo [ parm1 ... parmN ]",
        "Displays a line of text.",
        OctShellCommandEcho,
        0xFFFF
    }
};
#define cOCT_SHELL_STANDARD_COMMAND_SIZE (sizeof(g_aStandardCommand) / sizeof(g_aStandardCommand[0]))

/***************************  PRIVATE FUNCTIONS  *****************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       ShellExpandDollar

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int ShellExpandDollar(tOCT_SHELL_OBJ f_shell,
                             char           *f_pszCommandLine)
{
    char        szBuffer[cOCT_SHELL_COMMAND_SIZE + 1];
    char        *pch             = NULL;
    char        tmp;
    char        *pszVariableName = NULL;
    char        *pszValue        = NULL;
    tOCT_BOOL32 bSubstitute      = cOCT_TRUE;
    tOCT_UINT32 cb               = 0;

    strncpy(szBuffer, f_pszCommandLine, cOCT_SHELL_COMMAND_SIZE);
    szBuffer[cOCT_SHELL_COMMAND_SIZE] = '\0';

    pch = szBuffer;
    while (*pch && (cOCT_SHELL_COMMAND_SIZE > cb))
    {
        if ('$' == *pch)
        {
            if (bSubstitute)
            {
                /*
                 * Get the variable name.
                 */
                pszVariableName = ++pch;
                for ( ; *pch && (isalpha(*pch) || isdigit(*pch)); pch++);
                tmp             = *pch; *pch = '\0';

                /*
                 * Substitute the value of the variable.
                 */
                if (OctShellGetVariable(f_shell, pszVariableName, &pszValue))
                {
                    f_pszCommandLine[cb] = '\0';
                    strncat(f_pszCommandLine, pszValue, cOCT_SHELL_COMMAND_SIZE - cb);
                    cb                   += strlen(pszValue);
                }
                *pch = tmp;
                continue;
            }
            else {
                /*
                 * Overwrite the backslash.
                 */
                cb--;
            }
        }
        bSubstitute            = ('\\' == *pch) ? !bSubstitute : cOCT_TRUE;
        f_pszCommandLine[cb++] = *pch++;
    }
    f_pszCommandLine[mOCT_MIN(cb, cOCT_SHELL_COMMAND_SIZE)] = '\0';
    return ('\0' == *pch) ? 1 : 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       ShellTokenizeLine

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int ShellTokenizeLine (char        *f_pszCommandLine,
                              char        *f_papToken[],
                              tOCT_UINT32 *f_pulTokens)
{
    tOCT_BOOL32 bQuoteOpened = cOCT_FALSE;
    tOCT_BOOL32 bBackslash   = cOCT_FALSE;
    tOCT_BOOL32 bTokenize    = cOCT_TRUE;
    char        *pch         = NULL;

    *f_pulTokens = 0;
    for (pch = f_pszCommandLine; *pch && (cOCT_SHELL_MAX_TOKENS > *f_pulTokens); pch++)
    {
        switch (*pch)
        {
            case cOCT_ASCII_SPACE:
            case cOCT_ASCII_TAB:
            case cOCT_ASCII_LF:
            case cOCT_ASCII_CR:
                if (bQuoteOpened)
                {
                    *f_pszCommandLine++ = *pch;
                }
                else
                {
                    bTokenize           = cOCT_TRUE;
                    *f_pszCommandLine++ = '\0';
                }
                bBackslash = cOCT_FALSE;
                break;
                case '\"':
                    if (bBackslash)
                    {
                        if (bTokenize)
                        {
                            bTokenize                = cOCT_FALSE;
                            f_papToken[*f_pulTokens] = f_pszCommandLine;
                            (*f_pulTokens)++;
                        }
                        *f_pszCommandLine++ = *pch;
                    }
                    else
                    {
                        bQuoteOpened = !bQuoteOpened;
                    }
                bBackslash = cOCT_FALSE;
                break;
            case '\\':
                if (bBackslash)
                {
                    if (bTokenize)
                    {
                        bTokenize                = cOCT_FALSE;
                        f_papToken[*f_pulTokens] = f_pszCommandLine;
                        (*f_pulTokens)++;
                    }
                    *f_pszCommandLine++ = *pch;
                }
                bBackslash = !bBackslash;
                break;
            default:
                if (bTokenize)
                {
                    bTokenize                = cOCT_FALSE;
                    f_papToken[*f_pulTokens] = f_pszCommandLine;
                    (*f_pulTokens)++;
                }
                *f_pszCommandLine++ = *pch;
                bBackslash          = cOCT_FALSE;
                break;
        }
    }
    *f_pszCommandLine = '\0';
    return (!bQuoteOpened && (cOCT_SHELL_MAX_TOKENS >= *f_pulTokens)) ? 1 : 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       ShellProcessCommand

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int ShellProcessCommand(tPOCT_SHELL f_shell,
                               char        *f_pszCommandLine)
{
    tPOCT_SHELL_COMMAND pCommand = NULL;
    char                *apToken[cOCT_SHELL_MAX_TOKENS];
    tOCT_UINT32         ulTokens;

    /*
     * Expand variables and tokenize the command line.
     */
    if (!ShellExpandDollar(f_shell, f_pszCommandLine) ||
        !ShellTokenizeLine(f_pszCommandLine, apToken, &ulTokens))
    {
        OctShellWrite_va(f_shell, "Error: unable to parse the command line\n");
        return cOCT_SHELL_SESSION_CONTINUE;
    }
    if (1 > ulTokens)
    {
        return cOCT_SHELL_SESSION_CONTINUE;
    }

    /*
     * Find the command in the current shell.
     */
    for (pCommand = f_shell->pCommand; pCommand; pCommand = pCommand->pLink)
    {
        if (0 == strcmp(apToken[0], pCommand->szToken))
        {
            break;
        }
    }
    if (NULL == pCommand)
    {
        OctShellWrite_va(f_shell, "Error: %s: command not found\n", apToken[0]);
        return cOCT_SHELL_SESSION_CONTINUE;
    }

    /*
     * Check the parameter mask ...
     */
    if (!((1 << (ulTokens - 1)) & pCommand->ulParamMask))
    {
        OctShellWrite_va(f_shell, "Error: incorrect number of parameters\n");
        return cOCT_SHELL_SESSION_CONTINUE;
    }

    /*
     * Call the command callback.
     */
    return pCommand->pfnCallback(f_shell, apToken, ulTokens, f_shell->pvContext);
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       ShellVariableHash

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static tOCT_UINT32 ShellVariableHash(tOCT_HASH_OBJ f_hash,
                                     void          *f_pvKey,
                                     void          *f_pvUserData)
{
    char        *pch = f_pvKey;
    tOCT_UINT32 v    = 0;
    tOCT_UINT32 i;

    /* Unreferenced parameters. */
    (void)f_hash;
    (void)f_pvUserData;

    for (i = 0; pch[i]; i++)
    {
        v = v * 33 + pch[i];
    }
    return v;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       ShellVariableFree

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int ShellVariableFree(tOCT_HASH_OBJ f_hash,
                             void          *f_pvData,
                             void          *f_pvUserData)
{
    /* Unreferenced parameter. */
    (void)f_pvUserData;

    if (f_hash && f_pvData)
    {
        free(f_pvData);
        return 1;
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       ShellVariableTraverse

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

static int ShellVariableTraverse(void *f_pvKey,
                                 void *f_pvData,
                                 void *f_pvUserData)
{
    tPOCT_SHELL pShell = (tPOCT_SHELL)f_pvUserData;

    OctShellWrite_va(pShell, "%s=\"%s\"\n", (char *)f_pvKey, (char *)f_pvData);
    return 1;
}

/***************************  PUBLIC FUNCTIONS  ******************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellNew

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellNew(tOCT_SHELL_OBJ *f_pShell)
{
    tOCT_UINT32 i;

    if (f_pShell)
    {
        if (NULL == (*f_pShell = (tPOCT_SHELL)malloc(sizeof(tOCT_SHELL))))
        {
            return 0;
        }

        OctShellSetPrompt(*f_pShell, cOCT_SHELL_DEFAULT_PROMPT);
        OctShellSetStreams(*f_pShell, cOCT_SHELL_DEFAULT_INPUT, cOCT_SHELL_DEFAULT_OUTPUT);
        (*f_pShell)->pCommand   = NULL;
        (*f_pShell)->ulCommands = 0;
        (*f_pShell)->pvContext  = NULL;

        /*
         * Initialize the variable hash table.
         */
        if (!(OctHashNew(&((*f_pShell)->hashVars)) &&
              OctHashSetHashFn((*f_pShell)->hashVars, ShellVariableHash) &&
              OctHashSetUserData((*f_pShell)->hashVars, NULL) &&
              OctHashSetKeyFreeFn((*f_pShell)->hashVars, ShellVariableFree) &&
              OctHashSetDataFreeFn((*f_pShell)->hashVars, ShellVariableFree) &&
              OctHashSetTableSize((*f_pShell)->hashVars, 37)))
        {
            OctHashFree(&((*f_pShell)->hashVars));
            OctShellFree(f_pShell);
            return 0;
        }

        /*
         * Load the builtin commands.
         */
        for (i = 0; i < cOCT_SHELL_STANDARD_COMMAND_SIZE; i++)
        {
            OctShellAddCommand(*f_pShell, g_aStandardCommand[i].pfnCallback,
                               g_aStandardCommand[i].pszToken, g_aStandardCommand[i].pszUsage,
                               g_aStandardCommand[i].pszHelp, g_aStandardCommand[i].ulParamMask);
        }
        return 1;
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellFree

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellFree(tOCT_SHELL_OBJ *f_pShell)
{
    tPOCT_SHELL_COMMAND pCommand     = NULL;
    tPOCT_SHELL_COMMAND pNextCommand = NULL;

    if (f_pShell)
    {
        if (*f_pShell)
        {
            pCommand = (*f_pShell)->pCommand;
            while (pCommand)
            {
                pNextCommand = pCommand->pLink;

                if (pCommand->pszHelp)
                {
                    free(pCommand->pszHelp);
                }
                if (pCommand->pszUsage)
                {
                    free(pCommand->pszUsage);
                }
                memset(pCommand, 0, sizeof(tOCT_SHELL_COMMAND));
                free(pCommand);
                pCommand = pNextCommand;
            }
            if ((*f_pShell)->hashVars)
            {
                OctHashFree(&((*f_pShell)->hashVars));
            }
            memset(*f_pShell, 0, sizeof(tOCT_SHELL));
            free(*f_pShell);
            *f_pShell = NULL;
            return 1;
        }
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellSetPrompt

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellSetPrompt(tOCT_SHELL_OBJ f_shell,
                      const char     *f_pszPrompt)
{
    if (f_shell && f_pszPrompt)
    {
        strncpy(f_shell->szPrompt, f_pszPrompt, cOCT_SHELL_PROMPT_SIZE);
        f_shell->szPrompt[cOCT_SHELL_PROMPT_SIZE] = '\0';
        return 1;
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellSetStreams

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellSetStreams(tOCT_SHELL_OBJ f_shell,
                       FILE           *f_fdInput,
                       FILE           *f_fdOutput)
{
    if (f_shell && f_fdInput && f_fdOutput)
    {
        f_shell->fdInput  = f_fdInput;
        f_shell->fdOutput = f_fdOutput;
        return 1;
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellSetContext

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellSetContext(tOCT_SHELL_OBJ f_shell,
                       void           *f_pvContext)
{
    if (f_shell && f_pvContext)
    {
        f_shell->pvContext = f_pvContext;
        return 1;
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellSetVariable

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellSetVariable(tOCT_SHELL_OBJ f_shell,
                        char           *f_pszName,
                        char           *f_pszValue)
{
    char *n = NULL;
    char *v = NULL;

    if (f_shell && f_pszName && f_pszValue)
    {
        n = strdup(f_pszName);
        v = strdup(f_pszValue);
        if (!(n && v) || !OctHashInsert(f_shell->hashVars, n, v))
        {
            if (n) free(n);
            if (v) free(v);
            return 0;
        }
        return 1;
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellUnsetVariable

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellUnsetVariable(tOCT_SHELL_OBJ f_shell,
                          char           *f_pszName)
{
    if (f_shell && f_pszName)
    {
        if (!OctHashDelete(f_shell->hashVars, f_pszName))
        {
            return 0;
        }
        return 1;
    }
    return 0;     
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellGetVariable

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellGetVariable(tOCT_SHELL_OBJ f_shell,
                        char           *f_pszName,
                        char           **f_ppszValue)
{
    if (f_shell && f_pszName && f_ppszValue)
    {
        if (!OctHashFind(f_shell->hashVars, (void *)f_pszName, (void **)f_ppszValue, NULL))
        {
            *f_ppszValue = NULL;
            return 0;
        }
        return 1;
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellWrite_va

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellWrite_va(tOCT_SHELL_OBJ f_shell,
                     const char     *f_psz,
                     ...)
{
    va_list ap;

    if (f_shell && f_psz)
    {
        va_start(ap, f_psz);
        vfprintf(f_shell->fdOutput, f_psz, ap);
        va_end(ap);
        fflush(f_shell->fdOutput);
        return 1;
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellAddCommand

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellAddCommand(tOCT_SHELL_OBJ                 f_shell,
                       tOCT_SHELL_COMMAND_CALLBACK_FN f_pfnCallback,
                       const char                     *f_pszToken,
                       const char                     *f_pszUsage,
                       const char                     *f_pszHelp,
                       tOCT_UINT32                    f_ulParamMask)
{
    tPOCT_SHELL_COMMAND pCommand = NULL;

    if (f_shell && f_pfnCallback && f_pszToken)
    {
        if (NULL == (pCommand = (tPOCT_SHELL_COMMAND)malloc(sizeof(tOCT_SHELL_COMMAND))))
        {
            return 0;
        }

        strncpy(pCommand->szToken, f_pszToken, cOCT_SHELL_TOKEN_SIZE);
        pCommand->szToken[cOCT_SHELL_TOKEN_SIZE] = '\0';
        pCommand->pfnCallback                    = f_pfnCallback;
        pCommand->ulParamMask                    = f_ulParamMask;

        if (f_pszUsage)
        {
            pCommand->pszUsage = (char *)strdup(f_pszUsage);
        }

        if (f_pszHelp)
        {
            pCommand->pszHelp = (char *)strdup(f_pszHelp);
        }

        pCommand->pLink  = f_shell->pCommand;
        f_shell->pCommand = pCommand;
        f_shell->ulCommands++;
        return 1;
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellRun

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellRun(tOCT_SHELL_OBJ f_shell)
{
    char szCommand[cOCT_SHELL_COMMAND_SIZE + 1];

    if (f_shell)
    {
        while (1)
        {
            OctShellWrite_va(f_shell, "%s", f_shell->szPrompt);
            if (NULL == fgets(szCommand, cOCT_SHELL_COMMAND_SIZE, f_shell->fdInput))
            {
                return cOCT_SHELL_SESSION_FATAL;
            }
            switch (ShellProcessCommand(f_shell, szCommand))
            {
                case cOCT_SHELL_SESSION_QUIT:
                    return 1;
                case cOCT_SHELL_SESSION_FATAL:
                    return 0;
                case cOCT_SHELL_SESSION_CONTINUE:
                default:
                    break;
            }
        }
        return 1;
    }
    return 0;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellCommandSet

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellCommandSet(tOCT_SHELL_OBJ f_shell,
                       char           *f_papszToken[],
                       tOCT_UINT32    f_ulTokens,
                       void           *f_pvContext)
{
    /* Unreferenced parameter. */
    (void)f_pvContext;

    if (1 == f_ulTokens)
    {
        OctHashTraverse(f_shell->hashVars, ShellVariableTraverse, f_shell);
    }
    else if (3 == f_ulTokens)
    {
        if (!OctShellSetVariable(f_shell, f_papszToken[1], f_papszToken[2]))
        {
            OctShellWrite_va(f_shell, "Error: could not set variable \"%s\"\n", f_papszToken[1]);
        }
    }
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellCommandUnset

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellCommandUnset(tOCT_SHELL_OBJ f_shell,
                         char           *f_papszToken[],
                         tOCT_UINT32    f_ulTokens,
                         void           *f_pvContext)
{
    /* Unreferenced parameter. */
    (void)f_pvContext;

    if (2 == f_ulTokens)
    {
        if (!OctShellUnsetVariable(f_shell, f_papszToken[1]))
        {
            OctShellWrite_va(f_shell, "Error: unable to unset \"%s\"\n", f_papszToken[1]);
        }
    }
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellCommandEcho

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellCommandEcho(tOCT_SHELL_OBJ f_shell,
                        char           *f_papszToken[],
                        tOCT_UINT32    f_ulTokens,
                        void           *f_pvContext)
{
    tOCT_UINT32 i;

    /* Unreferenced parameter. */
    (void)f_pvContext;

    for (i = 1; i < f_ulTokens; i++)
    {
        OctShellWrite_va(f_shell, "%s ", f_papszToken[i]);
    }
    OctShellWrite_va(f_shell, "\n");
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellCommandPrompt

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellCommandPrompt(tOCT_SHELL_OBJ f_shell,
                          char           *f_papszToken[],
                          tOCT_UINT32    f_ulTokens,
                          void           *f_pvContext)
{
    /* Unreferenced parameters. */
    (void)f_ulTokens;
    (void)f_pvContext;

    OctShellSetPrompt(f_shell, f_papszToken[1]);
    return cOCT_SHELL_SESSION_CONTINUE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellCommandSource

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellCommandSource(tOCT_SHELL_OBJ f_shell,
                          char           *f_papszToken[],
                          tOCT_UINT32    f_ulTokens,
                          void           *f_pvContext)
{
    FILE *stream  = NULL;
    char szCommand[cOCT_SHELL_COMMAND_SIZE + 1];
    char *pch     = NULL;
    int  nRetCode = cOCT_SHELL_SESSION_CONTINUE;

    /* Unreferenced parameters. */
    (void)f_ulTokens;
    (void)f_pvContext;

    /*
     * Try to open the source file for reading.
     */
    if (NULL == (stream = fopen(f_papszToken[1], "r")))
    {
        OctShellWrite_va(f_shell, "Error: %s: %s\n", f_papszToken[1], strerror(errno));
    }
    /*
     * File was succesfully opened, so while there are commands in it, read
     * them and execute them.
     */
    else while (!feof(stream))
    {
        if (NULL == fgets(szCommand, cOCT_SHELL_COMMAND_SIZE, stream))
        {
            break;
        }

        for (pch = szCommand; *pch && isspace(*pch); pch++);
        if ('#' == *pch) continue;

        nRetCode = ShellProcessCommand(f_shell, szCommand);
        if (cOCT_SHELL_SESSION_CONTINUE != nRetCode)
        {
            break;
        }
    }

    /* 
     * Cleanup.
     */
    if (stream)
    {
        fclose(stream);
    }
    return nRetCode;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellCommandQuit

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellCommandQuit(tOCT_SHELL_OBJ f_shell,
                        char           *f_papszToken[],
                        tOCT_UINT32    f_ulTokens,
                        void           *f_pvContext)
{
    /* Unreferenced parameters. */
    (void)f_papszToken;
    (void)f_ulTokens;
    (void)f_pvContext;

    OctShellWrite_va(f_shell, "Goodbye ...\n");
    return cOCT_SHELL_SESSION_QUIT;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctShellCommandHelp

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctShellCommandHelp(tOCT_SHELL_OBJ f_shell,
                        char           *f_papszToken[],
                        tOCT_UINT32    f_ulTokens,
                        void           *f_pvContext)
{
    tPOCT_SHELL_COMMAND pCommand = f_shell->pCommand;

    /* Unreferenced parameter */
    (void)f_pvContext;

    if (2 == f_ulTokens)
    {
        while (pCommand)
        {
            if (0 == strcmp(f_papszToken[1], pCommand->szToken))
            {
                OctShellWrite_va(f_shell, "Command: %s\nUsage: %s\nDescription: %s\n",
                               pCommand->szToken, pCommand->pszUsage, pCommand->pszHelp);
                break;
            }
            pCommand = pCommand->pLink;
        }
        if (NULL == pCommand)
        {
            OctShellWrite_va(f_shell,"Error: %s: Command not found\n", f_papszToken[1]);
        }
    }
    else
    {
        pCommand = f_shell->pCommand;
        while (pCommand)
        {
            OctShellWrite_va(f_shell, "%-35s  %s\n", pCommand->szToken, pCommand->pszUsage);
            pCommand = pCommand->pLink;
        }
    }
    return cOCT_SHELL_SESSION_CONTINUE;
}


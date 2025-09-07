/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: oct_common_conio.c

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description:

    Utility functions for performing console input and output.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Octasic Application Development Framework OCTADF-02.02.03-B1350 (2014/12/03)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/***************************  INCLUDE FILES  *********************************/
#include "../../../software/include/octdev_types.h"
#ifndef OCT_ENV_TYPE_WINDOWS
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>
#else
#include <conio.h>
#endif

/* Octasic applications' common header files */
#include "../include/oct_common_conio.h"

/***************************  PUBLIC FUNCTIONS  ******************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctKbhit

Description:    Returns a nonzero value if a key has been pressed. Otherwise,
                it returns 0.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int OctKbhit(void)
{
#ifndef OCT_ENV_TYPE_WINDOWS
    struct termios old_tio;
    struct termios new_tio;
    fd_set         readfds;
    struct timeval tv;
    int            rc = 0;

    /*
     * Get the terminal settings for stdin.
     */
    tcgetattr(STDIN_FILENO, &old_tio);

    /*
     * We want to keep the old settings to restore them at the end.
     */
    new_tio = old_tio;

    /*
     * Disable canonical mode (buffered I/O) and local echo.
     */
    new_tio.c_lflag &= ~(ICANON | ECHO);

    /*
     * Set the new settings immediately.
     */
    tcsetattr(STDIN_FILENO, TCSANOW, &new_tio);

    /*
     * Watch stdin to see if it has input.
     */
    FD_ZERO(&readfds);
    FD_SET(STDIN_FILENO, &readfds);

    tv.tv_sec  = 0;
    tv.tv_usec = 0;

    if (0 < select(1, &readfds, NULL, NULL, &tv))
    {
        rc = 1;
    }

    /*
     * Restore the former settings.
     */
    tcsetattr(STDIN_FILENO, TCSANOW, &old_tio);

    return rc;
#else
    return _kbhit();
#endif
}


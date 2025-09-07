/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: octvocsamples_hexdump.c

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 27374 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/***************************  INCLUDE FILES  *********************************/

#include <stdio.h>

/* Vocallo samples' common header files */
#include "octvocsamples_hexdump.h"

/***************************  PUBLIC FUNCTIONS  ******************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesHexDump

Description:    Displays specified input in hexadecimal format.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

void OctVocSamplesHexDump(const tOCT_UINT8 f_pabyData[],
                          tOCT_UINT32      f_ulDataSize,
                          const char       *f_pszStartLineText,
                          const char       *f_pszEndOfLineText)
{
    tOCT_UINT32 ulNumRows;
    tOCT_UINT32 ulRowIndex;

    ulNumRows = (f_ulDataSize + 15) / 16;
    for (ulRowIndex = 0; ulRowIndex < ulNumRows; ulRowIndex++)
    {
        tOCT_UINT32 ulNumBytes;
        tOCT_UINT32 ulByteIndex;
    
        ulNumBytes = f_ulDataSize - (ulRowIndex * 16);
        if (ulNumBytes > 16)
        {
            ulNumBytes = 16;
        }

        if (f_pszStartLineText)
        {
            printf("%s", f_pszStartLineText);
        }

        printf("[%08x] ", ulRowIndex * 16);

        for (ulByteIndex = 0; ulByteIndex < ulNumBytes; ulByteIndex++)
        {
            printf("%02x ", f_pabyData[ulByteIndex]);
        }
        f_pabyData += 16;

        if (f_pszEndOfLineText)
        {
            printf("%s", f_pszEndOfLineText);
        }

        printf("\n");
    }
}


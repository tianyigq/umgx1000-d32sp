/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: octvocsamples_string_utils.c

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

    String utility functions.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 37787 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/***************************  INCLUDE FILES  *********************************/

#include <stdio.h>
#include <string.h>

/* Vocallo samples' common header files */
#include "octvocsamples_string_utils.h"

/***************************  PUBLIC FUNCTIONS  ******************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesStr2Handle

Description:    Converts a string to an handle.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

void OctVocStr2Handle(tOCTVC1_HANDLE *f_pHandle,
                      const char     *f_pszHandle)
{
    sscanf(f_pszHandle, "%x-%x-%x",
           &f_pHandle->aulHandle[0],
           &f_pHandle->aulHandle[1],
           &f_pHandle->aulHandle[2]);
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesMacAddr2Str

Description:    Converts a MAC address to a string.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

void OctVocSamplesMacAddr2Str(char             *f_pszMacAddr,
                              const tOCT_UINT8 f_abyMacAddr[6])
{
    sprintf(f_pszMacAddr, "%02x:%02x:%02x:%02x:%02x:%02x",
            f_abyMacAddr[0],
            f_abyMacAddr[1],
            f_abyMacAddr[2],
            f_abyMacAddr[3],
            f_abyMacAddr[4],
            f_abyMacAddr[5]);
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesMacAddr2Str

Description:    Converts a string to aMAC address.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

void OctVocSamplesStr2MacAddr(tOCT_UINT8 f_abyMacAddr[6],
                              const char *f_pszMacAddr)
{
	if( f_pszMacAddr )
	{
		if( f_pszMacAddr[2] == ':' )
		{
			sscanf(f_pszMacAddr, "%02x:%02x:%02x:%02x:%02x:%02x",
				&f_abyMacAddr[0],
				&f_abyMacAddr[1],
				&f_abyMacAddr[2],
				&f_abyMacAddr[3],
				&f_abyMacAddr[4],
				&f_abyMacAddr[5]);
		}
		else if( f_pszMacAddr[2] == '-' )
		{
			sscanf(f_pszMacAddr, "%02x-%02x-%02x-%02x-%02x-%02x",
				&f_abyMacAddr[0],
				&f_abyMacAddr[1],
				&f_abyMacAddr[2],
				&f_abyMacAddr[3],
				&f_abyMacAddr[4],
				&f_abyMacAddr[5]);
		}
	}
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesIpAddr2Str

Description:    Converts an IP address to a string.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

void OctVocSamplesIpAddr2Str(char                     *f_pszIpAddr,
                             const tOCTVC1_IP_ADDRESS *f_pIpAddr)
{
    unsigned int auiIpv6Fields[8];
    unsigned int i,uiSemiColonRequiredBeforeNextField, uiIpv6AddressPrintOffset,
        uiLongestZeroIpv6FieldSequenceLength,uiLongestZeroIpv6FieldSequenceStartPos,
        uiCurrentZeroIpv6FieldSequenceLength,uiCurrentZeroIpv6FieldSequenceStartPos;
        
    switch (f_pIpAddr->ulIpVersion)
    {
        /* IPv4 address */
        case cOCTVC1_IP_VERSION_ENUM_4:
            sprintf(f_pszIpAddr, "%d.%d.%d.%d",
                    ((f_pIpAddr->aulIpAddress[0] >> 24) & 0xFF),
                    ((f_pIpAddr->aulIpAddress[0] >> 16) & 0xFF),
                    ((f_pIpAddr->aulIpAddress[0] >> 8)  & 0xFF),
                    ((f_pIpAddr->aulIpAddress[0])       & 0xFF));
            break;
        /* IPv6 address */
        case cOCTVC1_IP_VERSION_ENUM_6:

            uiLongestZeroIpv6FieldSequenceLength = 0;
            uiCurrentZeroIpv6FieldSequenceLength = 0;
            for(i = 0; i < 8; i++)
            {
                auiIpv6Fields[i] =( f_pIpAddr->aulIpAddress[i/2] >> (16 * ((i + 1) & 1))) & 0xFFFF;
                if(auiIpv6Fields[i] == 0)
                {
                    if(uiCurrentZeroIpv6FieldSequenceLength == 0)
                    {
                        uiCurrentZeroIpv6FieldSequenceStartPos = i;
                    }
                    uiCurrentZeroIpv6FieldSequenceLength += 1;

                    if(uiCurrentZeroIpv6FieldSequenceLength > uiLongestZeroIpv6FieldSequenceLength)
                    {
                        uiLongestZeroIpv6FieldSequenceLength = uiCurrentZeroIpv6FieldSequenceLength;
                        uiLongestZeroIpv6FieldSequenceStartPos = uiCurrentZeroIpv6FieldSequenceStartPos;
                    }
                }
                else
                {
                    uiCurrentZeroIpv6FieldSequenceLength = 0;
                }
            }

            uiSemiColonRequiredBeforeNextField = 0;
            uiIpv6AddressPrintOffset = 0;
            uiIpv6AddressPrintOffset += sprintf(f_pszIpAddr, "[");
            for(i = 0; i < 8; i++)
            {
                if(uiLongestZeroIpv6FieldSequenceLength > 1 && i == uiLongestZeroIpv6FieldSequenceStartPos)
                {
                    uiIpv6AddressPrintOffset += sprintf(f_pszIpAddr + uiIpv6AddressPrintOffset, "::");
                    uiSemiColonRequiredBeforeNextField = 0;
                }
                if(uiLongestZeroIpv6FieldSequenceLength <= 1 || i < uiLongestZeroIpv6FieldSequenceStartPos ||
                    i >= (uiLongestZeroIpv6FieldSequenceStartPos + uiLongestZeroIpv6FieldSequenceLength))
                {
                    if(uiSemiColonRequiredBeforeNextField)
                    {
                        uiIpv6AddressPrintOffset += sprintf(f_pszIpAddr + uiIpv6AddressPrintOffset, ":");
                    }
                    uiIpv6AddressPrintOffset += sprintf(f_pszIpAddr + uiIpv6AddressPrintOffset, "%x",auiIpv6Fields[i]);
                    uiSemiColonRequiredBeforeNextField = 1;
                }
            }
            break;
        /* Invalid address */
        default:
            f_pszIpAddr[0] = '\0';
            break;
    };
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesUdpAddr2Str

Description:    Converts an UDP address to a string.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

void OctVocSamplesUdpAddr2Str(char                      *f_pszUdpAddr,
                              const tOCTVC1_UDP_ADDRESS *f_pUdpAddr)
{
    unsigned int auiIpv6Fields[8];
    unsigned int i,uiSemiColonRequiredBeforeNextField, uiIpv6AddressPrintOffset,
        uiLongestZeroIpv6FieldSequenceLength,uiLongestZeroIpv6FieldSequenceStartPos,
        uiCurrentZeroIpv6FieldSequenceLength,uiCurrentZeroIpv6FieldSequenceStartPos;
        
    switch (f_pUdpAddr->IpAddress.ulIpVersion)
    {
        /* IPv4 address */
        case cOCTVC1_IP_VERSION_ENUM_4:
            sprintf(f_pszUdpAddr, "%d.%d.%d.%d:%d",
                    ((f_pUdpAddr->IpAddress.aulIpAddress[0] >> 24) & 0xFF),
                    ((f_pUdpAddr->IpAddress.aulIpAddress[0] >> 16) & 0xFF),
                    ((f_pUdpAddr->IpAddress.aulIpAddress[0] >> 8)  & 0xFF),
                    ((f_pUdpAddr->IpAddress.aulIpAddress[0])       & 0xFF),
                    f_pUdpAddr->ulUdpPort);
            break;
        /* IPv6 address */
        case cOCTVC1_IP_VERSION_ENUM_6:

            uiLongestZeroIpv6FieldSequenceLength = 0;
            uiCurrentZeroIpv6FieldSequenceLength = 0;
            for(i = 0; i < 8; i++)
            {
                auiIpv6Fields[i] =( f_pUdpAddr->IpAddress.aulIpAddress[i/2] >> (16 * ((i + 1) & 1))) & 0xFFFF;
                if(auiIpv6Fields[i] == 0)
                {
                    if(uiCurrentZeroIpv6FieldSequenceLength == 0)
                    {
                        uiCurrentZeroIpv6FieldSequenceStartPos = i;
                    }
                    uiCurrentZeroIpv6FieldSequenceLength += 1;

                    if(uiCurrentZeroIpv6FieldSequenceLength > uiLongestZeroIpv6FieldSequenceLength)
                    {
                        uiLongestZeroIpv6FieldSequenceLength = uiCurrentZeroIpv6FieldSequenceLength;
                        uiLongestZeroIpv6FieldSequenceStartPos = uiCurrentZeroIpv6FieldSequenceStartPos;
                    }
                }
                else
                {
                    uiCurrentZeroIpv6FieldSequenceLength = 0;
                }
            }

            uiSemiColonRequiredBeforeNextField = 0;
            uiIpv6AddressPrintOffset = 0;
            uiIpv6AddressPrintOffset += sprintf(f_pszUdpAddr, "[");
            for(i = 0; i < 8; i++)
            {
                if(uiLongestZeroIpv6FieldSequenceLength > 1 && i == uiLongestZeroIpv6FieldSequenceStartPos)
                {
                    uiIpv6AddressPrintOffset += sprintf(f_pszUdpAddr + uiIpv6AddressPrintOffset, "::");
                    uiSemiColonRequiredBeforeNextField = 0;
                }
                if(uiLongestZeroIpv6FieldSequenceLength <= 1 || i < uiLongestZeroIpv6FieldSequenceStartPos ||
                    i >= (uiLongestZeroIpv6FieldSequenceStartPos + uiLongestZeroIpv6FieldSequenceLength))
                {
                    if(uiSemiColonRequiredBeforeNextField)
                    {
                        uiIpv6AddressPrintOffset += sprintf(f_pszUdpAddr + uiIpv6AddressPrintOffset, ":");
                    }
                    uiIpv6AddressPrintOffset += sprintf(f_pszUdpAddr + uiIpv6AddressPrintOffset, "%x",auiIpv6Fields[i]);
                    uiSemiColonRequiredBeforeNextField = 1;
                }
            }
            
            sprintf(f_pszUdpAddr + uiIpv6AddressPrintOffset, "]:%d",f_pUdpAddr->ulUdpPort);
            break;
        /* Invalid address */
        default:
            f_pszUdpAddr[0] = '\0';
            break;
    };
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesDtmfToneId2Str

Description:    Converts a DTMF tone ID to a string.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

void OctVocSamplesDtmfToneId2Str(char                 *f_pszDtmfTone,
                                 tOCTVC1_TONE_ID_ENUM f_ulDtmfToneId)
{
    switch (f_ulDtmfToneId)
    {
        /* DTMF 0 */
        case cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_0:
            strcpy(f_pszDtmfTone, "DTMF 0");
            break;
        /* DTMF 1 */
        case cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_1:
            strcpy(f_pszDtmfTone, "DTMF 1");
            break;
        /* DTMF 2 */
        case cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_2:
            strcpy(f_pszDtmfTone, "DTMF 2");
            break;
        /* DTMF 3 */
        case cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_3:
            strcpy(f_pszDtmfTone, "DTMF 3");
            break;
        /* DTMF 4 */
        case cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_4:
            strcpy(f_pszDtmfTone, "DTMF 4");
            break;
        /* DTMF 5 */
        case cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_5:
            strcpy(f_pszDtmfTone, "DTMF 5");
            break;
        /* DTMF 6 */
        case cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_6:
            strcpy(f_pszDtmfTone, "DTMF 6");
            break;
        /* DTMF 7 */
        case cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_7:
            strcpy(f_pszDtmfTone, "DTMF 7");
            break;
        /* DTMF 8 */
        case cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_8:
            strcpy(f_pszDtmfTone, "DTMF 8");
            break;
        /* DTMF 9 */
        case cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_9:
            strcpy(f_pszDtmfTone, "DTMF 9");
            break;
        /* DTMF * */
        case cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_STAR:
            strcpy(f_pszDtmfTone, "DTMF *");
            break;
        /* DTMF # */
        case cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_POUND:
            strcpy(f_pszDtmfTone, "DTMF #");
            break;
        /* DTMF A */
        case cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_A:
            strcpy(f_pszDtmfTone, "DTMF A");
            break;
        /* DTMF B */
        case cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_B:
            strcpy(f_pszDtmfTone, "DTMF B");
            break;
        /* DTMF C */
        case cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_C:
            strcpy(f_pszDtmfTone, "DTMF C");
            break;
        /* DTMF D */
        case cOCTVC1_TONE_ID_ENUM_TYPE_DTMF_D:
            strcpy(f_pszDtmfTone, "DTMF D");
            break;
        /* Unknown DTMF */
        default:
            strcpy(f_pszDtmfTone, "Unknown DTMF");
            break;
    };
}


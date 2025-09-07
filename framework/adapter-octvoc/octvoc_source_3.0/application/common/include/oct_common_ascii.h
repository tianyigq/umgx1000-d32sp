/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: oct_common_ascii.h

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

  American Standard Code for Information Interchange.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCT_COMMON_ASCII_H__
#define __OCT_COMMON_ASCII_H__

#ifdef __cplusplus
extern "C" {                                    /* Assume C declarations for C++ */
#endif /* __cplusplus */

/***************************  DEFINES  ***************************************/

#define cOCT_ASCII_NUL   0x00   /* Null */
#define cOCT_ASCII_SOH   0x01   /* Start of heading */
#define cOCT_ASCII_STX   0x02   /* Start of text */
#define cOCT_ASCII_ETX   0x03   /* End of text */
#define cOCT_ASCII_EOT   0x04   /* End of transmission */
#define cOCT_ASCII_ENQ   0x05   /* Enquiry */
#define cOCT_ASCII_ACK   0x06   /* Acknowledge */
#define cOCT_ASCII_BEL   0x07   /* Bell */
#define cOCT_ASCII_BS    0x08   /* Backspace */
#define cOCT_ASCII_TAB   0x09   /* Horizontal tab */
#define cOCT_ASCII_LF    0x0a   /* NL line feed, new line */
#define cOCT_ASCII_VT    0x0b   /* Vertical tab */
#define cOCT_ASCII_FF    0x0c   /* NP form feed, new page */
#define cOCT_ASCII_CR    0x0d   /* Carriage return */
#define cOCT_ASCII_SO    0x0e   /* Shift out */
#define cOCT_ASCII_SI    0x0f   /* Shift in */
#define cOCT_ASCII_DLE   0x10   /* Data link escape */
#define cOCT_ASCII_DC1   0x11   /* Device control 1 */
#define cOCT_ASCII_DC2   0x12   /* Device control 2 */
#define cOCT_ASCII_DC3   0x13   /* Device control 3 */
#define cOCT_ASCII_DC4   0x14   /* Device control 4 */
#define cOCT_ASCII_NAK   0x15   /* Negative acknowledge */
#define cOCT_ASCII_SYN   0x16   /* Synchronous idle */
#define cOCT_ASCII_ETB   0x17   /* End of trans. block */
#define cOCT_ASCII_CAN   0x18   /* Cancel */
#define cOCT_ASCII_EM    0x19   /* End of medium */
#define cOCT_ASCII_SUB   0x1a   /* Substitute */
#define cOCT_ASCII_ESC   0x1b   /* Escape */
#define cOCT_ASCII_FS    0x1c   /* File separator */
#define cOCT_ASCII_GS    0x1d   /* Group separator */
#define cOCT_ASCII_RS    0x1e   /* Record separator */
#define cOCT_ASCII_US    0x1f   /* Unit separator */
#define cOCT_ASCII_SPACE 0x20   /* Space */
#define cOCT_ASCII_DEL   0x7f   /* Del */

#define cOCT_ASCII_F1    0x3b
#define cOCT_ASCII_F2    0x3c
#define cOCT_ASCII_F3    0x3d
#define cOCT_ASCII_F4    0x3e
#define cOCT_ASCII_F5    0x3f
#define cOCT_ASCII_F6    0x40
#define cOCT_ASCII_F7    0x41
#define cOCT_ASCII_F8    0x42
#define cOCT_ASCII_F9    0x43
#define cOCT_ASCII_F10   0x44
#define cOCT_ASCII_F11   0x45
#define cOCT_ASCII_F12   0x46

#ifdef __cplusplus
}                                               /* End of extern "C" { */
#endif /* __cplusplus */

#endif /* __OCT_COMMON_ASCII_H__ */


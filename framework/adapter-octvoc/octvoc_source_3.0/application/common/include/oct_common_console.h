/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: oct_common_console.h

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

    Utility functions for performing console cursor manipulation.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCT_COMMON_CONSOLE_H__
#define __OCT_COMMON_CONSOLE_H__

#include "../../../software/include/octdev_types.h"

#ifdef __cplusplus
extern "C" {                                    /* Assume C declarations for C++ */
#endif /* __cplusplus */


/************************  COMMON DEFINITIONS  *******************************/

#define cOCTCONSOLE_KEY_FNC_NONE			0x00000000
#define cOCTCONSOLE_KEY_FNC_LEFT_CTRL		0x00000001
#define cOCTCONSOLE_KEY_FNC_RIGHT_CTRL		0x00000002
#define cOCTCONSOLE_KEY_FNC_CTRL			(cOCTCONSOLE_KEY_FNC_RIGHT_CTRL | cOCTCONSOLE_KEY_FNC_LEFT_CTRL)
#define cOCTCONSOLE_KEY_FNC_SHIFT			0x00000004
#define cOCTCONSOLE_KEY_FNC_LEFT_ALT		0x00000008
#define cOCTCONSOLE_KEY_FNC_RIGHT_ALT		0x00000010
#define cOCTCONSOLE_KEY_FNC_ALT				(cOCTCONSOLE_KEY_FNC_LEFT_ALT | cOCTCONSOLE_KEY_FNC_RIGHT_ALT)


#ifndef _WIN32
#define cOCTCONSOLE_END_OF_LINE_STR			"\n\r"
#else
#define cOCTCONSOLE_END_OF_LINE_STR			"\n"
#endif

/*** key values ... already defined in cursor.h for linux porting ***/
#ifdef _WIN32

#define KEY_UP           0402
#define KEY_DOWN         0403
#define KEY_LEFT         0404
#define KEY_RIGHT        0405
#define KEY_HOME         0406
#define KEY_BACKSPACE    0407

#define KEY_DC			 0512
#define KEY_IC		     0513

#define KEY_ESC          0x1B

#define KEY_STAB	     0524
#define KEY_TAB			 9

#define KEY_ENTER        0527
#define KEY_RETURN		 10

#define KEY_END          0550
#define KEY_PAGE_UP      0522
#define KEY_PAGE_DOWN    0523

#define KEY_SLEFT        0611
#define KEY_SRIGHT       0622

#endif /* WIN32 */

#ifndef _WIN32
#define KEY_VK		27
#define KEY_VK2		91
#define KEY_ESC     0x1B
#define KEY_RETURN	10
#define KEY_TAB		9
#endif /* _WIN32 */

#define KEY_NONE	0

/***************************  Global Variable  ***************************/

extern int g_fOctConsoleInsertMode;
extern int g_iOctConsoleMinCursorPosX;
extern int g_iOctConsoleMaxCursorPosX;
extern int g_iOctConsoleCursorPosX;
extern int g_iOctConsoleCursorPromptPosY;

/***************************  FUNCTION PROTOTYPES  ***************************/


extern void OctConsoleInit( int f_fCharInput );
extern void OctConsoleTerminate( void );
extern void OctConsolePutc( unsigned char f_ch );
extern void OctConsolePuts( const char *f_pStr );
extern void OctConsoleGets( char *f_pStr, int f_ulSize ); 
extern void OctConsoleToggleInsertMode( void );
extern void OctConsoleCursorSetPos( int iPos );
extern void OctConsoleCursorGetPos( tOCT_BOOL32 f_fSetPrompt );
extern void OctConsoleCursorLeft( void );
extern void OctConsoleCursorRight( void );
extern void OctConsoleLineAppend( const char *f_pStr );
extern void OctConsoleLineClear( void );
extern void OctConsoleLineClearRight( int iPos );
extern void OctConsoleLineUpdate( const char * f_pStr );
extern tOCT_BOOL32 OctConsoleProcessKbInput( int *f_pKeyIn, unsigned long *f_pulKeyFnc );

#ifdef __cplusplus
}                                               /* End of extern "C" { */
#endif /* __cplusplus */

#endif /* __OCT_COMMON_CONSOLE_H__ */


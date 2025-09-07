/*
*Copyright (C) 2004.9,        Jason.zhao
*All rights reserved.
*
*Name:                analyse.h
*Version:        1.1
*Date:                2004/9/9
*/

#ifndef STR_ANALYSE_H
#define STR_ANALYSE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#define COMMENT_FLAG                  0x3b   /* .config/.ini file comment symbol  ; 3b  # 23 */

#define SECTION_START_FLAG          0x5B
#define SECTION_END_FLAG          0x5D   /* .config/.ini file section symbol []*/

#define KEY_FLAG                 0x3D   /* .config/.ini file key symbol =     */

int strAnalyse(char *pcName, char *pcValue, char *pcComment, const char *pcSource, int maxlength);

#endif

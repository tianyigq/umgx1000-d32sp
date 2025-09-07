/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: oct2200_boot_img_gen.c

Copyright (c) 2013 Octasic Inc. All rights reserved.

Description:	

	This file contains the main function of the OCT2200 boot image
	creation utility. The utility takes in a csv-formatted file to
	generate a boot image acceptable by the OCT2200. Input file format
	is simplified CSV: quotes are ignored and a '#' marks a comment
	until the end of the line.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: OCT2200-KERNEL-01.01.02-B21-BETA (2013/06/28)

Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/stat.h>
#ifndef _MSC_VER
#include <unistd.h>
#endif /* _MSC_VER */

#define cOCTBOOT_VERSION_MAJOR			1
#define cOCTBOOT_VERSION_MINOR			0
#define cOCTBOOT_VERSION_MAINTENANCE	0
#define cOCTBOOT_VERSION_BUILD			6

#define cOCTBOOT_COPYRIGHT 				"Copyright (c) 2011-2012 Octasic Inc. All rights reserved."

#define mOCTBOOT_ENUM_VALUE_DESC( _name )	{ _name, sizeof(_name) }
#define mOCTBOOT_ENUM_END()	{ NULL, 0 }

typedef struct _tOCTBOOT_ENUM_VALUE_
{
	char *			szName;
	unsigned int	ulNameLength;

} tOCTBOOT_ENUM_VALUE, *tPOCTBOOT_ENUM_VALUE;



#define cMAIN_OPUS_APP_FLAG					(1 << 31)
#define cOPUS_APP_INSTANCE_COUNT_SHIFT		(8)
#define cOPUS_APP_SATELLITE_AFFINITY_MASK	((1 << 6) - 1)

#define mOCTBOOT_TLV_DESC( _f_byId, _f_szName, _f_pfnEmitTv, _f_paValues )	\
	{ _f_byId, _f_szName, sizeof(_f_szName), _f_pfnEmitTv, _f_paValues }

#define mOCTBOOT_TLV_END() { 0, NULL, 0, NULL, NULL }

typedef struct _tOCTBOOT_TAG_ENTRY_
{
	unsigned char	ulId;
	char *			szName;
	unsigned int	ulNameLength;
	int (*pfnEmitTv) (struct _tOCTBOOT_TAG_ENTRY_ *f_pTag, FILE *f_pImgFile, char *szDescFileName, int nLineId);
	tPOCTBOOT_ENUM_VALUE	paValue;

} tOCTBOOT_TAG_ENTRY, *tPOCTBOOT_TAG_ENTRY;


static int EmitScriptFileNoTv(tPOCTBOOT_TAG_ENTRY f_pTag, FILE *f_pImgFile, char *szDescFileName, int nLineId);
static int EmitOpusAppTv(tPOCTBOOT_TAG_ENTRY f_pTag, FILE *f_pImgFile, char *szDescFileName, int nLineId);
static int EmitMainAppTv(tPOCTBOOT_TAG_ENTRY f_pTag, FILE *f_pImgFile, char *szDescFileName, int nLineId);
static int EmitDataSectionTv(tPOCTBOOT_TAG_ENTRY f_pTag, FILE *f_pImgFile, char *szDescFileName, int nLineId);
static int EmitScriptFilePgpTv(tPOCTBOOT_TAG_ENTRY f_pTag, FILE *f_pImgFile, char *szDescFileName, int nLineId);




static tOCTBOOT_TAG_ENTRY g_TagTable[] =
{


	/* Image components */



	mOCTBOOT_TLV_DESC( 17, "opus_app",				EmitOpusAppTv,		NULL ),
	mOCTBOOT_TLV_DESC( 17, "main_opus_app",			EmitMainAppTv,		NULL ),
	mOCTBOOT_TLV_DESC( 18, "data_section",			EmitDataSectionTv,	NULL ),
	mOCTBOOT_TLV_DESC( 19, "main_opus_app-pgp-oct",	EmitMainAppTv,		NULL ),
	mOCTBOOT_TLV_DESC( 19, "opus_app-pgp-oct",		EmitOpusAppTv,		NULL ),
	mOCTBOOT_TLV_DESC( 20, "script-pgp-oct",		EmitScriptFilePgpTv,NULL ),
	mOCTBOOT_TLV_DESC( -1, "script",				EmitScriptFileNoTv,	NULL ),
	mOCTBOOT_TLV_END()
};

/* Config file structure */
#define cOCT_COMMENT_CHAR	('#')
#define cOCT_DELIMITORS		(",\r\n")

/* Description file sections validation info:                          */

/* The validation is based on the position of the main application in the */
/* description file: typically a script appears before the main application */
/* and data sections, when specified, must appear after the main application. */

#define cOCTBOOT_DESCR_VALID_NUL					0	/* Initial state */
#define cOCTBOOT_DESCR_VALID_PRE_MAIN_APP_SCRIPT	1	/* Script appearing before the main application. */
#define cOCTBOOT_DESCR_VALID_MAIN_APP				2   /* Main appilcation specified. */

unsigned int	g_ulDescrSectValid = cOCTBOOT_DESCR_VALID_NUL;

/* Helper macros */

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-* \

	Function: Trim

	Desciption: Remove leading and trailing whitespace. Returns NULL if input
	string is NULL or empty.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
static char *Trim( char * f_szString )
{
	int i;

	if( !f_szString )
		return NULL;
	
	/* Skip leading whitespace */
	for ( ; isspace( *f_szString ); f_szString++ );

	/* look for string end */
	for( i = 0; f_szString[i] != 0; i++ );

	/* look for last non-whitespace character */
	while( i-- )
	{
		if( !isspace( f_szString[i] ) )
		{
			break;
		}
	}

	f_szString[ i + 1 ] = 0;
	
	return ((i == -1) ? NULL : f_szString);
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-* \

	Function: EmitTvHeader

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
static void EmitTvHeader(unsigned int f_ulTagId, unsigned int f_ulLength, FILE *f_pImgFile)
{
	/* Do this byte-by-byte to ignore any endianness issues */
	fputc((int)f_ulTagId,			f_pImgFile);
	fputc((int)f_ulLength >> 16,	f_pImgFile);
	fputc((int)f_ulLength >>  8,	f_pImgFile);
	fputc((int)f_ulLength >>  0,	f_pImgFile);
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-* \

	Function: EmitUint32Value

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
static void EmitUint32Value(unsigned int f_ulValue, FILE *f_pImgFile)
{
	/* Do this byte-by-byte to ignore any endianness issues */
	fputc((int)f_ulValue >> 24,	f_pImgFile);
	fputc((int)f_ulValue >> 16,	f_pImgFile);
	fputc((int)f_ulValue >>  8,	f_pImgFile);
	fputc((int)f_ulValue >>  0,	f_pImgFile);
}



/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-* \

	Function: EmitUint32FileTvEx

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
static int EmitUint32FileTvEx(	tPOCTBOOT_TAG_ENTRY f_pTag,
								FILE *f_pImgFile,
								char *szDescFileName,
								int nLineId,
								unsigned int f_fMainApp,
								unsigned int f_fApp,
								unsigned int f_fTvHeader,
								unsigned int f_fSizeBytes )
{
	int nRc = -1;

	/* Get the tag's value */
	char *pchNavigator = Trim( strtok( NULL, cOCT_DELIMITORS ) );
	if( pchNavigator  )
	{
		struct stat StatBuff;
		FILE * pInputFile = fopen( pchNavigator, "rb" );

		if( !stat(pchNavigator, &StatBuff) && pInputFile )
		{
			unsigned char abyBuff[512];
			unsigned int ulSubHeader = 0; // There is no subheader until further notice
			int nCount, nMaxCount, nFileSize;
			unsigned int ulTvSize;
			int nOutputBytes = 0;

			nFileSize = StatBuff.st_size;
			ulTvSize = (nFileSize + 3) / 4; // at a minimum, data must be a multiple of a dword.

			if( f_fMainApp )
			{
				ulSubHeader =	cMAIN_OPUS_APP_FLAG |	/* This is intended to be the main application */
								(1 << cOPUS_APP_INSTANCE_COUNT_SHIFT) |	/* ... with only one instance */
								cOPUS_APP_SATELLITE_AFFINITY_MASK;	/* deployed on any core of any of the 6 satellite busses */
				ulTvSize++; // make room for this subheader
			}
			else if( f_fApp )
			{
				/* Keep parsing for additional arguments */
				pchNavigator = Trim( strtok( NULL, cOCT_DELIMITORS ) );
				if( pchNavigator )
				{
					ulSubHeader = strtoul( pchNavigator, NULL, 0 ) << cOPUS_APP_INSTANCE_COUNT_SHIFT;
					pchNavigator = Trim( strtok( NULL, cOCT_DELIMITORS ) );
				}
				else
				{
					ulSubHeader = (1 << cOPUS_APP_INSTANCE_COUNT_SHIFT);
				}

				if( pchNavigator )
				{
					ulSubHeader |= strtoul( pchNavigator, NULL, 0 ) & cOPUS_APP_SATELLITE_AFFINITY_MASK;
				}
				else
				{
					ulSubHeader |= cOPUS_APP_SATELLITE_AFFINITY_MASK;
				}

				ulTvSize++; // make room for this subheader
			}
			else if( f_fSizeBytes )
			{
				// subheader is the real byte size of the file (will occupy 2 dwords)
				ulSubHeader = StatBuff.st_size;

				ulTvSize += 2; // make room for the subheader,

				//... then pad to 32 bytes, since this subheader makes its way to external mem
				ulTvSize = (ulTvSize + 7) & ~7;
			}

			if( f_fTvHeader )
			{
				EmitTvHeader(f_pTag->ulId, ulTvSize, f_pImgFile);
			}

			if(ulSubHeader)
			{
				if( f_fSizeBytes )
				{
					// When the subheader contains a byte size, the bytes size is encoded in 2 dwords (total)
					// Prepend the first dword, which is set to 0
					fwrite( "\0\0\0\0", 1, 4, f_pImgFile);
					nOutputBytes += 4;
				}

				EmitUint32Value(ulSubHeader, f_pImgFile);
				nOutputBytes += 4;
			}

			do
			{
				nMaxCount = sizeof(abyBuff) < nFileSize ? sizeof(abyBuff): nFileSize;
				nCount = fread(abyBuff, 1, nMaxCount, pInputFile );
				fwrite(abyBuff, 1, nCount, f_pImgFile );
				nFileSize -= nCount;
				nOutputBytes += nCount;
			}
			while( ( nFileSize > 0 ) && ( nCount > 0 ) );

			/* Fill to reach a dword aligned size. */
			for( nOutputBytes; nOutputBytes < (int)(ulTvSize * 4); nOutputBytes++ )
			{
				fputc( 0, f_pImgFile );
			}

			nRc = 0;
			fclose( pInputFile );
		}
		else
		{
			fprintf( stderr, "Error: %s(%d), unable to open file %s.\n", szDescFileName, nLineId, pchNavigator );
		}
	}
	else
	{
		fprintf( stderr, "Error: %s(%d), missing value for tag \"%s\".\n", szDescFileName, nLineId, f_pTag->szName );
	}

	return nRc;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-* \

	Function: EmitScriptFileNoTv

	Description: This function simply copies a clear-text script file, without 
				 adding any tv header. It is assumed that the contents of the 
				 file is already tv-encoded.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
static int EmitScriptFileNoTv(tPOCTBOOT_TAG_ENTRY f_pTag, FILE *f_pImgFile, char *szDescFileName, int nLineId )
{
	/* Keep track of the first script when appearing before the main application. */

	if ( g_ulDescrSectValid < cOCTBOOT_DESCR_VALID_MAIN_APP )
	{
		g_ulDescrSectValid = cOCTBOOT_DESCR_VALID_PRE_MAIN_APP_SCRIPT;
	}

	return EmitUint32FileTvEx(f_pTag, f_pImgFile, szDescFileName, nLineId, 0, 0, 0, 0 );
}



/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-* \

	Function: EmitDataSectionTv

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
static int EmitDataSectionTv(tPOCTBOOT_TAG_ENTRY f_pTag, FILE *f_pImgFile, char *szDescFileName, int nLineId)
{
	int	nRc = -1;

	/* Data sections must always appear after the main application. */

	if ( g_ulDescrSectValid >= cOCTBOOT_DESCR_VALID_MAIN_APP )
	{
		nRc = EmitUint32FileTvEx( f_pTag, f_pImgFile, szDescFileName, nLineId, 0, 0, 1, 1 );
	}
	else
	{
		fprintf( stderr, "Error: %s(%d), section %s must appear after main application tag.\n", szDescFileName, nLineId, f_pTag->szName );
	}

	return nRc;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-* \

	Function: EmitScriptFilePgpTv

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
static int EmitScriptFilePgpTv(tPOCTBOOT_TAG_ENTRY f_pTag, FILE *f_pImgFile, char *szDescFileName, int nLineId)
{
	/* Keep track of the first script when appearing before the main application. */

	if ( g_ulDescrSectValid < cOCTBOOT_DESCR_VALID_MAIN_APP )
	{
		g_ulDescrSectValid = cOCTBOOT_DESCR_VALID_PRE_MAIN_APP_SCRIPT;
	}

	return EmitUint32FileTvEx( f_pTag, f_pImgFile, szDescFileName, nLineId, 0, 0, 1, 0 );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-* \

	Function: EmitMainAppTv

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
static int EmitMainAppTv(tPOCTBOOT_TAG_ENTRY f_pTag, FILE *f_pImgFile, char *szDescFileName, int nLineId )
{
	int nRc = -1;

	/* Typically, the main application is preceeded by at least one */
	/* script that configures the external memory.  Display a warning */
	/* if this isn't the case. */

	if ( g_ulDescrSectValid < cOCTBOOT_DESCR_VALID_PRE_MAIN_APP_SCRIPT )
	{
		fprintf( stderr, "Warning: %s(%d), typically a script to configure \n\r", szDescFileName, nLineId );
		fprintf( stderr, "the external memory preceedes the main application tag.\n\n");
	}

	/* The description file must at most contain one main application. */

	if ( g_ulDescrSectValid < cOCTBOOT_DESCR_VALID_MAIN_APP )
	{
		g_ulDescrSectValid = cOCTBOOT_DESCR_VALID_MAIN_APP;
		nRc = EmitUint32FileTvEx( f_pTag, f_pImgFile, szDescFileName, nLineId, 1, 0, 1, 0 );
	}
	else
	{
		fprintf( stderr, "Error: %s(%d), contains multiple main application tags.\n", szDescFileName, nLineId );
	}

	return nRc;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-* \

	Function: EmitOpusAppTv

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
static int EmitOpusAppTv(tPOCTBOOT_TAG_ENTRY f_pTag, FILE *f_pImgFile, char *szDescFileName, int nLineId )
{
	return EmitUint32FileTvEx(	f_pTag, f_pImgFile, szDescFileName, nLineId, 0, 1, 1, 0);
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-* \

	Function: LookupTag

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
static tPOCTBOOT_TAG_ENTRY LookupTag( char * f_szTag )
{
	tPOCTBOOT_TAG_ENTRY pNavigator;
	
	if( *f_szTag )
	{
		for( pNavigator = g_TagTable; pNavigator->szName; pNavigator++ )
		{
			if ( !memcmp( f_szTag, pNavigator->szName, pNavigator->ulNameLength ) )
			{
				return pNavigator;
			}
		}
	}

	return NULL;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: DisplayUsage

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

void DisplayUsage( FILE *f_pOutFile )
{
	fprintf( f_pOutFile, "Usage:  oct2200_boot_img_gen description_file image_file [?] [-h]\n" );
	fprintf( f_pOutFile, "\n");
	fprintf( f_pOutFile, "Parameters:\n");
	fprintf( f_pOutFile, "   description_file  File that includes the components to create the\n");
	fprintf( f_pOutFile, "                     boot image.  If '-', read from stdin.\n");
	fprintf( f_pOutFile, "   image_file        Image file used to boot the oct2200 device. If '-',\n");
	fprintf( f_pOutFile, "                     write to stdout.\n");
	fprintf( f_pOutFile, "\n");
	fprintf( f_pOutFile, "Options:\n");
    fprintf( f_pOutFile, "   -? or h           Print this menu\n");

}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: DisplayVersion

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

void DisplayVersion( FILE *f_pOutFile )
{
    fprintf( f_pOutFile, 
			"oct2200_boot_img_gen Version %02d.%02d.%02d.%02d " \
            "(Built on %s at %s)\n%s\n\n",
            cOCTBOOT_VERSION_MAJOR,
            cOCTBOOT_VERSION_MINOR,
            cOCTBOOT_VERSION_MAINTENANCE,
			cOCTBOOT_VERSION_BUILD,
            __DATE__, __TIME__,
			cOCTBOOT_COPYRIGHT );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: main

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int main(int argc, char * argv[])
{
	int 					nRc = 0;
	FILE					*pDescFile = NULL;
	FILE					*pImgFile = NULL;
	char					szLine[256];
	char					*szDescFileName = "stdin";

	DisplayVersion( stderr );

	if( argc != 3 )
	{
		DisplayUsage( stderr );
		return -1;
	}

	if( memcmp( argv[1], "-", 2 ) )
	{
		szDescFileName = argv[1];
		pDescFile = fopen( argv[1], "r" );

		if( pDescFile == NULL )
		{
			fprintf( stderr, "Error: unable to open file %s for reading.\n", argv[1] );
			nRc = -1;
		}
	}
	else
	{
		pDescFile = stdin;
	}

	if( nRc == 0 )
	{
		if( memcmp( argv[2], "-", 2 ) )
		{
			pImgFile = fopen( argv[2], "wb" );

			if( pImgFile == NULL )
			{
				fprintf( stderr, "Error: unable to open file %s for writing.\n", argv[2] );
				nRc = -1;
			}
		}
		else
		{
			pImgFile = stdout;
		}
	}

	if( nRc == 0 )
	{
		int nLineId;
		
		for( nLineId = 1; fgets( szLine, sizeof(szLine), pDescFile ) && nRc == 0; nLineId++ )
		{
			char * pchNavigator;
			
			/* Remove comments */
			pchNavigator = strchr( szLine, cOCT_COMMENT_CHAR );
			if( pchNavigator )
			{
				*pchNavigator = 0;
			}
			
			/* Tokenize the line */
			pchNavigator = Trim( strtok( szLine, cOCT_DELIMITORS ) );

			/* First token is the tag to be */
			if( pchNavigator )
			{
				tPOCTBOOT_TAG_ENTRY pTag = LookupTag( pchNavigator );

				if ( pTag )
				{
					nRc = pTag->pfnEmitTv(pTag, pImgFile, szDescFileName, nLineId);
				}
				else
				{
					nRc = -1;
					fprintf( stderr, "Error: %s(%d), unknown tag \"%s\".\n", szDescFileName, nLineId, pchNavigator );
				}
			}
		}

		/* Emit end of stream tag (0), indicating the end of the stream has been reached. */
		EmitTvHeader(0, 0, pImgFile);
	}

	/* Check to make sure that there is at least one main application entry in the description file. */

	if ( nRc == 0 && g_ulDescrSectValid < cOCTBOOT_DESCR_VALID_MAIN_APP )
	{
		nRc = -1;
		fprintf( stderr, "Error: description file %s doesn't include a main application tag.\n", szDescFileName );
	}

	if( pImgFile != stdout && pImgFile != NULL )
	{
		fclose( pImgFile );

		if( nRc && pImgFile != stdout )
		{
#ifndef _MSC_VER
			unlink( argv[2] );
#else
			_unlink( argv[2] );
#endif /* _MSC_VER */
		}
	}

	if( pDescFile != stdin && pDescFile != NULL )
	{
		fclose( pDescFile );
	}
	
	if ( nRc == 0 )
	{
		fprintf( stderr, "Boot image created successfully.\n" );
	}

	return nRc;
}

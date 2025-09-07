/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCT2200DUMP.c

Copyright (c) 2011 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit OCTVOC-02.00.02-B6-PR (2013/08/14)

$Revision: 16295 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/


/*****************************  INCLUDE FILES  *******************************/
#include "oct2200dump.h"
#include "oct2200dump_version.h"


/*****************************  GLOBALS  *************************************/

static const char *g_szProgName = "OCT2200 Dump Tool";
static const char *g_szCopyright = "Copyright (c) 2011-2013 Octasic Inc. All rights reserved.";

char		g_szFileName[256]= "oct2200.dump";

/*****************************  PROTOTYPES ***********************************/
void	Usage( void );


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: main

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int main(int argc, char * argv[])
{
	int			iRetStat;
	unsigned 	ulRemIpAddr;
	unsigned 	ulRemTcp;
	unsigned	ulDeviceIndex=0;
	tPOCTPODAPI_SESS	pPodSession;

	printf("\n%s\nVersion %s\n%s\n\n", g_szProgName, cOCT2200DUMP_VERSION_STRING, g_szCopyright );


	/* Parse and retrieve arguments */
	{
		char		szRemIpAddr[128] = "192.168.0.200:0xcafe";	
		unsigned	fError=0;
		int			i;

		for( i=1; i<argc; i++ )
		{
			if ( 0 )
			{
			}
			else if (strcmp(argv[i], "-r")  == 0) 
			{
				i++;
				if ( i <argc )
				{
					strcpy( szRemIpAddr, argv[i] );
				}
				else
				{
					fError = 1;
				}
			}
			else if (strcmp(argv[i], "-d")  == 0) 
			{
				i++;
				if ( i <argc )
				{
					sscanf( argv[i], "%i", &ulDeviceIndex );
				}
				else
				{
					fError = 1;
				}
			}
			else if ( strcmp( argv[i], "-f") == 0 )
			{
				if ( i <argc )
				{
					if ( strlen(argv[i+1]) < sizeof(g_szFileName) )
					{
						strcpy( g_szFileName, argv[i+1] );		// get the filename for dump file
						i++;
					}
					else
					{
						fError = 1;
					}
				}
				else
				{
					fError = 1;
				}
			}
			else
			{
				fError = 1;
			}
		}

		/* Convert Address from string to integer format */
		{
			unsigned int ulIp0, ulIp1, ulIp2, ulIp3; 

			sscanf( szRemIpAddr, "%u.%u.%u.%u:%x", &ulIp0, &ulIp1, &ulIp2, &ulIp3, &ulRemTcp );
			ulRemIpAddr = (ulIp0 << 24) | (ulIp1 << 16) | (ulIp2 << 8) | (ulIp3 << 0);
		}

		if ( fError )
		{
            Usage();
			iRetStat = 1;
			goto _clean_exit;
		}
	}

	/* Init POD API */
	iRetStat = InitOctPodApi( ulRemIpAddr, ulRemTcp, &pPodSession );
	if ( iRetStat != 0 )
	{
		printf( "\nERROR: cannot connect to POD (0x%0X).\n", iRetStat );
		goto _clean_exit;
	}

	/* Perform the actual dump */
	iRetStat = Oct2200DumpChip( g_szFileName, pPodSession, ulDeviceIndex );


	printf( "\nDone.\n");
	TerminateOctPodApi( pPodSession );

_clean_exit:

	return iRetStat;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: Usage

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

void	Usage( void )
{
	/* Print program name and copyright */
	printf( "\n%s\nVersion %s\n%s\n\n", g_szProgName, cOCT2200DUMP_VERSION_STRING, g_szCopyright );

	printf( "\nOCT2200DUMP [-r ip:tcp] [-d device] [-b] [-f file_name]\n" );

	printf( "\n\t-r ip:tcp\tPOD Remote Address, format=a.b.c.d:0x9999" );
	printf( "\n\t\t\tdefault: 192.168.0.200:0xcafe" );
	printf( "\n\t-d device\tSpecifies oct2224 device index (0..15), default=0" );
	printf( "\n\t-f file_name\tDump file name, default=%s.", g_szFileName );

	printf( "\n\n");
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: PODIF.c

Copyright (c) 2011 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit OCTVOC-02.00.02-B6-PR (2013/08/14)

$Revision: 14438 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/


/*****************************  INCLUDE FILES  *******************************/
#include "oct2200dump.h"

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: InitOctPodApi

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int InitOctPodApi( unsigned f_ulIpAddr, unsigned f_ulTcpPort, tPOCTPODAPI_SESS * f_ppSession )
{
	tOCTPODAPI_SESS_GET_SIZE_PARMS	SessionGetSizeParms;
	tOCTPODAPI_SESS_OPEN_PARMS		SessionOpen;
	tPOCTPODAPI_SESS				pSession;
	int								iRc;

	mOCTPODAPI_SESS_OPEN_PARMS_DEF(&SessionOpen);

#ifdef cOCTPODAPI_CONTROL_HOST 
	SessionOpen.TcpAddress.IpAddress.aulIpAddress[0]	= f_ulIpAddr;
	SessionOpen.TcpAddress.ulTcpPort					= f_ulTcpPort;
#endif

	SessionGetSizeParms.pSessionOpenParms = &SessionOpen;

	OctPodApiSessGetSize( &SessionGetSizeParms );
	pSession = (tPOCTPODAPI_SESS) malloc( SessionGetSizeParms.ulRequiredSize );
	if( pSession  != NULL)
	{
		/* Open the Session */
		iRc = OctPodApiSessOpen( pSession, &SessionOpen );
	}
	else
	{
		iRc = cOCTPODAPI_RC_BAD_PARAM;
	}

	*f_ppSession = pSession;
	
    return iRc;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: TerminateOctPodApi

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int TerminateOctPodApi( tPOCTPODAPI_SESS f_pSession )
{
	int								iRc;
	tOCTPODAPI_SESS_CLOSE_PARMS		Parms;


	mOCTPODAPI_SESS_CLOSE_PARMS_DEF(&Parms);

	iRc = OctPodApiSessClose( f_pSession, &Parms );

	free( f_pSession );

	return iRc;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: Oct2200IoRead

	Note: On return, f_pulReadData is encoded in Little Endian format.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int Oct2200IoRead(	tPOCTPODAPI_SESS	f_pSession, 
					unsigned			f_ulDeviceIndex, 
					unsigned			f_ulAddressByte, 
					unsigned *			f_pulReadData )
{
	tOCTPODAPI_DEVICE_IO_READ_PARMS	Parms;
	int iRc;

	mOCTPODAPI_DEVICE_IO_READ_PARMS_DEF( &Parms );

	Parms.ulDeviceIndex		= f_ulDeviceIndex;
	Parms.ulAddress			= f_ulAddressByte;
	Parms.ulNumDword		= 1;

	// OctPodApiDeviceIoRead: input and output field values encoded using Endian format 
	// of target on which it runs.
	iRc = OctPodApiDeviceIoRead( f_pSession, &Parms );

	if( iRc == 0 )
	{
		*f_pulReadData = Parms.aulData[0];
	}

	return iRc;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: Oct2200IoWrite

	Note: Endian format for f_ulWriteData is defined by target on which it runs.  
          This means that PodApi porting must make sure this value ends up 
		  encoded in Big Endian format on Oct2200 device.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int Oct2200IoWrite(	tPOCTPODAPI_SESS	f_pSession, 
					unsigned			f_ulDeviceIndex, 
					unsigned			f_ulAddressByte, 
					unsigned 			f_ulWriteData )
{
	tOCTPODAPI_DEVICE_IO_WRITE_PARMS	Parms;
	int iRc;

	mOCTPODAPI_DEVICE_IO_WRITE_PARMS_DEF( &Parms );

	Parms.ulDeviceIndex		= f_ulDeviceIndex;
	Parms.ulAddress			= f_ulAddressByte;
	Parms.aulData[0]		= f_ulWriteData;
	Parms.ulNumDword		= 1;

	// OctPodApiDeviceIoWrite: input values encoded using Endian format 
	// of target on which it runs.
	iRc = OctPodApiDeviceIoWrite( f_pSession, &Parms );

	return iRc;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: Oct2200MemRead

	Note: Dwords in f_pulReadData are encoded in Little Endian format.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int Oct2200MemRead(	tPOCTPODAPI_SESS	f_pSession, 
					unsigned			f_ulDeviceIndex, 
					unsigned			f_ulAddressByte, 
					unsigned			f_ulSizeDword,
					unsigned *			f_pulReadData )
{
	tOCTPODAPI_DEVICE_MEM_READ_PARMS		Parms;

	unsigned ulCopySizeDw;
	unsigned ulSizeLeftDw;
	unsigned ulCurOffsetDw;
	int		 iRc;

	mOCTPODAPI_DEVICE_MEM_READ_PARMS_DEF( &Parms );

	ulSizeLeftDw = f_ulSizeDword;
	ulCurOffsetDw = 0;

	while( ulSizeLeftDw != 0 )
	{
		ulCopySizeDw = (ulSizeLeftDw > (sizeof(Parms.abyData)/sizeof(unsigned))) ? sizeof(Parms.abyData)/sizeof(unsigned) : ulSizeLeftDw;
		
		// Mem Read.
		Parms.ulDeviceIndex		= f_ulDeviceIndex;
		Parms.ulAddress			= f_ulAddressByte + (ulCurOffsetDw*sizeof(unsigned));
		Parms.fPlaintext		= 1;
		Parms.ulNumByte			= ulCopySizeDw * sizeof(unsigned);

		// OctPodApiDeviceMemRead: Input values Endian encoding defined by target
		// on which it runs.  Output values are always in Little Endian.
		iRc = OctPodApiDeviceMemRead( f_pSession, &Parms );

		if( iRc == 0 )
		{
			unsigned i;

			if( (ulCopySizeDw * sizeof(unsigned)) != Parms.ulNumByte )
			{
				printf( "\nMEM READ ERROR: Read Size not as expected.\n" );
				return -1;
			}

			memcpy( &f_pulReadData[ulCurOffsetDw], &Parms.abyData[0], Parms.ulNumByte );

			// SWAP
			for( i=0; i<ulCopySizeDw; i++ )
			{
				f_pulReadData[ulCurOffsetDw+i] = BSWAP_IFLE( f_pulReadData[ulCurOffsetDw+i] );
			}
		}

		ulSizeLeftDw -= ulCopySizeDw;
		ulCurOffsetDw += ulCopySizeDw;
	}

	return iRc;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: Oct2200MemWrite

	Note: Dwords in f_pulReadData are encoded in Little Endian format.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int Oct2200MemWrite(	tPOCTPODAPI_SESS	f_pSession, 
					unsigned			f_ulDeviceIndex, 
					unsigned			f_ulAddressByte, 
					unsigned			f_ulSizeDword,
					unsigned *			f_pulWriteData )
{
	tOCTPODAPI_DEVICE_MEM_WRITE_PARMS		Parms;

	unsigned ulCopySizeDw;
	unsigned ulSizeLeftDw;
	unsigned ulCurOffsetDw;
	unsigned ulCount;
	unsigned *pulData;
	int		 iRc;

	mOCTPODAPI_DEVICE_MEM_WRITE_PARMS_DEF( &Parms );

	ulSizeLeftDw = f_ulSizeDword;
	ulCurOffsetDw = 0;

	while( ulSizeLeftDw != 0 )
	{
		ulCopySizeDw = (ulSizeLeftDw > (sizeof(Parms.abyData)/sizeof(unsigned))) ? sizeof(Parms.abyData)/sizeof(unsigned) : ulSizeLeftDw;
		
		// Mem Write.
		Parms.ulDeviceIndex		= f_ulDeviceIndex;
		Parms.ulAddress			= f_ulAddressByte + (ulCurOffsetDw*sizeof(unsigned));
		Parms.fPlaintext		= 1;
		Parms.ulMulticastMask	= 0;
		Parms.ulNumByte			= ulCopySizeDw * sizeof(unsigned);

		// Copy'n SWAP
		for( ulCount = 0, pulData = (unsigned *)&Parms.abyData[0]; ulCount < ulCopySizeDw; ulCount++, pulData++ )
		{
			*pulData = BSWAP_IFLE( f_pulWriteData[ulCurOffsetDw+ulCount] );
		}

		// OctPodApiDeviceMemWrite: Input values Endian encoding defined by target
		// on which it runs.  Output values are always in Little Endian.
		iRc = OctPodApiDeviceMemWrite( f_pSession, &Parms );

		ulSizeLeftDw -= ulCopySizeDw;
		ulCurOffsetDw += ulCopySizeDw;
	}

	return iRc;
}



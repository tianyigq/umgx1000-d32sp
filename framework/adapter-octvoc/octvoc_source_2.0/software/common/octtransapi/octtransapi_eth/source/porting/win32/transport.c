#ifdef WIN32
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: TRANSPORT.c

Copyright (c) 2013 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit OCTVOC-02.00.02-B6-PR (2013/08/14)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/
#define	HAVE_REMOTE
#define	WPCAP

#include <stdio.h>

#include "pcap.h"
#include "packet32.h"
#include "ntddndis.h"

/* Porting interface */
#include "../../../include/octtransapi_eth.h"

#pragma comment( lib, "packet.lib" )
#pragma comment( lib, "wpcap.lib" )

#include "transport_ext.h"
#include <winsock2.h>

#pragma comment( lib, "ws2_32.lib" )


/*********************************  MACROS ************************************/
#ifndef mMIN
#define mMIN( a, b ) ((a>b)?b:a)
#endif
#ifndef mMAX
#define mMAX( a, b ) ((a<b)?b:a)
#endif

#define cTRANSAPI_ETH_LOOPBACK_MSG_BLOCK_MAX	(16)
#define cTRANSAPI_ETH_LOOPBACK_MSG_SIZE_MAX		(256)

/*******************************  STRUCTURE ***********************************/
#define tTRANSAPI_ETH_SOCKET_TYPE_ENUM				tOCT_UINT32
#define cTRANSAPI_ETH_SOCKET_TYPE_ENUM_LOOPBACK	(0)
#define cTRANSAPI_ETH_SOCKET_TYPE_ENUM_PCAP		(1)
#define cTRANSAPI_ETH_SOCKET_TYPE_ENUM_INVALID		(2)


typedef struct
{
	unsigned			ulSize;
	unsigned char		abyBuffer[cTRANSAPI_ETH_LOOPBACK_MSG_SIZE_MAX+1];

} tTRANSAPI_ETH_SOCKET_LOOPBACK_MSG;

typedef struct
{
	tTRANSAPI_ETH_SOCKET_TYPE_ENUM	ulType;

	HANDLE		hEvent;
	union
	{
		struct
		{
			HANDLE						hLock;				/* Protect ourself */
			int							iReadBlock;			/* Read block index */
			int							iWriteBlock;		/* Write block index */
			tTRANSAPI_ETH_SOCKET_LOOPBACK_MSG	aMsgBlock[cTRANSAPI_ETH_LOOPBACK_MSG_BLOCK_MAX+1];	
															/* Array of available message block */
		} Loopback;

		struct
		{
			pcap_t *		pInstance;
			unsigned int	fUseSelect;
			unsigned int	fSleepOnRecv;

		} Pcap;

	} Data;
	
	
} tTRANSAPI_ETH_SOCKET, *tPTRANSAPI_ETH_SOCKET;


typedef DWORD ( __stdcall * tNtQueryTimerResolution)( PULONG, PULONG, PULONG );

static tNtQueryTimerResolution _NtQueryTimerResolution = NULL;
static ULONG l_ulTimerResolution = 16;		/* set to default timer resolution == 15.6 */

/****************************  STATIC FUNCTION ********************************/
/*--------------------------------------------------------------------------
	_TransApiEthInterfaceGetAddress
----------------------------------------------------------------------------*/
static int	_TransApiEthInterfaceGetAddress(
	char *				f_pszInterfaceName,
	unsigned char		f_abyInterfaceMacAddr[6] )
{
	int					iRc = cOCTTRANSAPI_RC_ERROR_NONE;
	char *				pszTempName;
	LPADAPTER			lpAdapter;
	PPACKET_OID_DATA	OidData;

	/* Retrieve the adapter MAC querying the NIC driver	*/
	pszTempName = strstr(f_pszInterfaceName, "\\Device");

	lpAdapter =   PacketOpenAdapter( pszTempName );

	if (!lpAdapter || (lpAdapter->hFile == INVALID_HANDLE_VALUE))
		return cOCTTRANSAPI_RC_ERROR_PORTING;
	
	OidData = malloc( 6 + sizeof(PACKET_OID_DATA) );
	if (OidData == NULL) 
	{
		PacketCloseAdapter(lpAdapter);
		return cOCTTRANSAPI_RC_ERROR_PORTING;
	}
	
	OidData->Oid = OID_802_3_CURRENT_ADDRESS;
	OidData->Length = 6;
	ZeroMemory( OidData->Data, 6 );	
	if( PacketRequest( lpAdapter, FALSE, OidData ) )
	{
		memcpy( f_abyInterfaceMacAddr, OidData->Data, 6 );
	}
	else
	{
		iRc = cOCTTRANSAPI_RC_ERROR_PORTING;
	}						

	PacketCloseAdapter(lpAdapter);
	free(OidData);

	return iRc;
}
/***************************  INTERNAL FUNCTION *******************************/

/****************************  USER INTERFACE *********************************/
/*--------------------------------------------------------------------------
	_TransApiEthGetLocalMac
----------------------------------------------------------------------------*/
static int _TransApiEthGetLocalMac( 
	void *				f_Context,
	unsigned			f_uiIndex,
	tOCT_INT8			*f_pszInterfaceName,
	tOCTTRANSAPI_MAC_ADDRESS *f_pMacAddress )
{
	char				szErrbuf[PCAP_ERRBUF_SIZE];
	pcap_if_t*			pAlldevs;
	pcap_if_t*			pDeviceNavigator;
	unsigned			iIndex = 0;
	
	/* Retrieve the device list on the local machine */
	if ( -1 == pcap_findalldevs(	
							&pAlldevs, 
							szErrbuf) )
	{
		return cOCTTRANSAPI_RC_ERROR_PORTING;
	}

	pDeviceNavigator = pAlldevs;

	while( NULL != pDeviceNavigator )
	{
		/* Found a valid device */
		unsigned char		abyInterfaceMacAddr[6];

		if( 0 == _TransApiEthInterfaceGetAddress( pDeviceNavigator->name, abyInterfaceMacAddr ) )
		{
			/*  Selection base on interface index or interface name */
			/* In win32 .. we should considere index but for compatibility reason with other platform we test name. 
				The application will select by index when running in Windows */
			if( ( (f_pszInterfaceName == NULL) && ( iIndex == f_uiIndex ) ) ||
				( f_pszInterfaceName != NULL ) && ( strcmp( f_pszInterfaceName, pDeviceNavigator->name ) == 0 ) )
			{
				f_pMacAddress->abyReserved[0] = 0;
				f_pMacAddress->abyReserved[1] = 0;
				memcpy( f_pMacAddress->abyMacAddress, abyInterfaceMacAddr, 6 );
				break;		
			}
			iIndex++;
		}

		pDeviceNavigator = pDeviceNavigator->next;
	} 

	/* At this point, we no longer need the device list. Free it */
	pcap_freealldevs( pAlldevs );

	if( pDeviceNavigator == NULL )
	{
		return cOCTTRANSAPI_RC_ERROR_PORTING;
	}
	
	return cOCTTRANSAPI_RC_ERROR_NONE;
}

/*--------------------------------------------------------------------------
	OctTransApiEthGetLocalMac
----------------------------------------------------------------------------*/
int OctTransApiEthGetLocalMac( 
	void *				f_Context,
	unsigned			f_uiIndex,
	tOCTTRANSAPI_MAC_ADDRESS *f_pMacAddress )
{
	if( f_pMacAddress == NULL )
		return cOCTTRANSAPI_RC_ERROR_PARAM;

	return _TransApiEthGetLocalMac( f_Context, f_uiIndex, NULL, f_pMacAddress );
}
/*--------------------------------------------------------------------------
	OctTransApiEthGetLocalMacByName
----------------------------------------------------------------------------*/
int	OctTransApiEthGetLocalMacByName( tOCTTRANSAPI_CONTEXT f_Context,
											  tOCT_INT8		*f_pszInterfaceName, 
											  tOCTTRANSAPI_MAC_ADDRESS *f_pMacAddress )
{
	if(( f_pMacAddress == NULL ) || ( f_pszInterfaceName == NULL ) )
		return cOCTTRANSAPI_RC_ERROR_PARAM;

	return _TransApiEthGetLocalMac( f_Context, 0, f_pszInterfaceName, f_pMacAddress );
}


/*--------------------------------------------------------------------------
	_TransApiEthOpen
----------------------------------------------------------------------------*/
static tOCT_INT32	_TransApiEthOpen( tOCTTRANSAPI_CONTEXT f_Context,
							   tPOCTTRANSAPI_ETH_OPEN f_pParm,
							   tOCT_INT8	*f_pszInterfaceName,
							   tOCTTRANSAPI_HANDLE *f_phTransport )

{
	int						iRc = cOCTTRANSAPI_RC_ERROR_PORTING;
	tPTRANSAPI_ETH_SOCKET	pSocket;

	char				szErrbuf[PCAP_ERRBUF_SIZE];
	pcap_if_t*			pAlldevs;
	pcap_if_t*			pDeviceNavigator;
	char				szFilterExpr[PCAP_ERRBUF_SIZE];
	struct bpf_program	fcode;


	/* Get tick resolution */
	if( _NtQueryTimerResolution == NULL )
	{
		ULONG ulMinResolution;
		ULONG ulMaxResolution;
		ULONG ulActualResolution;
		HMODULE hl = LoadLibrary( "ntdll.dll" );
 
		if( hl != NULL )
		{
			_NtQueryTimerResolution = (tNtQueryTimerResolution)GetProcAddress(hl, "NtQueryTimerResolution");
			if( _NtQueryTimerResolution != NULL )
			{
				/* Get resolution in 100ns .. convert to ms */
				if( _NtQueryTimerResolution( &ulMinResolution, &ulMaxResolution, &ulActualResolution ) == 0 )
				{
					l_ulTimerResolution = mMAX( 1, ulActualResolution/10000 );
				}			 
			}
			FreeLibrary( hl );
		}
	}

	/* Retrieve the device list on the local machine */
	if ( -1 == pcap_findalldevs(	
							&pAlldevs, 
							szErrbuf) )
	{
		return cOCTTRANSAPI_RC_ERROR_PORTING;
	}

#ifndef OCTTRANSAPI_OPT_SELECT
	/* Test for compiler options */
	if( f_pParm->fUseSelect )
		return cOCTTRANSAPI_RC_ERROR_PORTING;
#endif /* OCTTRANSAPI_OPT_SELECT */

	pDeviceNavigator = pAlldevs;

	while( NULL != pDeviceNavigator )
	{
		/* Found a valid device */
		unsigned char		abyInterfaceMacAddr[6];

		if( 0 == _TransApiEthInterfaceGetAddress( pDeviceNavigator->name, abyInterfaceMacAddr ) )
		{
			/* Verify if this is the desired Mac Address or name */
			if( ( ( f_pszInterfaceName == NULL ) && ( 0 == memcmp( f_pParm->MacAddress.abyMacAddress, abyInterfaceMacAddr, 6) ) ) ||
				( ( f_pszInterfaceName != NULL ) && ( 0 == strcmp( pDeviceNavigator->name, f_pszInterfaceName ) ) ) )
			{
				if( f_pszInterfaceName != NULL )
					memcpy( f_pParm->MacAddress.abyMacAddress, abyInterfaceMacAddr, 6);
				break;
			}
		}
		pDeviceNavigator = pDeviceNavigator->next;
	} 
	
	if( pDeviceNavigator == NULL )
	{
		pcap_freealldevs( pAlldevs );
		return cOCTTRANSAPI_RC_ERROR_PORTING;
	}

	/* Find local interface, create socket */
	pSocket = (tPTRANSAPI_ETH_SOCKET)malloc( sizeof(*pSocket) );
	if( NULL == pSocket )
	{
		pcap_freealldevs( pAlldevs );
		return cOCTTRANSAPI_RC_ERROR_PORTING;
	}

	pSocket->ulType = cTRANSAPI_ETH_SOCKET_TYPE_ENUM_PCAP;

	/* From now on, default is failure */
	iRc = -1;
	/* Open the output adapter */
	pSocket->Data.Pcap.pInstance = pcap_open_live(
									pDeviceNavigator->name,		/* Interface name */
									65536,						/* length of the packet that has to be retained */
									TRUE,						/* promiscuous mode */
									/* !+!wiada check for 0 ms timeout value (i.e. non-blocking) */
									1,							/* read timeout in milliseconds */
									szErrbuf);
	if ( NULL != pSocket->Data.Pcap.pInstance )
	{
		char *	pszFilter = NULL;
		
		/* Prepare filter */
		if ( NULL == f_pParm->pLocalContext )
		{
			if ( f_pParm->usEtherType )
			{
				if( ( f_pParm->ulCtrlProtoType == cOCTPKT_HDR_CONTROL_PROTOCOL_TYPE_ENUM_NONE ) ||
					( (f_pParm->ulCtrlProtoType & ~cOCTPKT_HDR_FORMAT_PROTO_TYPE_LEN_MASK_CONTROL_PROTOCOL_TYPE_BIT_MASK) != 0 ) )
				{
					sprintf(szFilterExpr, "ether dst host %02lX:%02lX:%02lX:%02lX:%02lX:%02lX and ether proto 0x%04x", 
						f_pParm->MacAddress.abyMacAddress[0], 
						f_pParm->MacAddress.abyMacAddress[1], 
						f_pParm->MacAddress.abyMacAddress[2], 
						f_pParm->MacAddress.abyMacAddress[3], 
						f_pParm->MacAddress.abyMacAddress[4], 
						f_pParm->MacAddress.abyMacAddress[5],
						f_pParm->usEtherType );
				}
				else
				{
					/* Added filter on cOCTPKT_HDR_CONTROL_PROTOCOL_TYPE_ENUM_ */
					sprintf(szFilterExpr, "ether dst host %02lX:%02lX:%02lX:%02lX:%02lX:%02lX and ether proto 0x%04x and (ether[16] & 0x78 == 0x%x)",
						f_pParm->MacAddress.abyMacAddress[0], 
						f_pParm->MacAddress.abyMacAddress[1], 
						f_pParm->MacAddress.abyMacAddress[2], 
						f_pParm->MacAddress.abyMacAddress[3], 
						f_pParm->MacAddress.abyMacAddress[4], 
						f_pParm->MacAddress.abyMacAddress[5],
						f_pParm->usEtherType,
						f_pParm->ulCtrlProtoType << 3);
				}
			}
			else
			{
				sprintf(szFilterExpr, "ether dst host %02lX:%02lX:%02lX:%02lX:%02lX:%02lX", 
					f_pParm->MacAddress.abyMacAddress[0], 
					f_pParm->MacAddress.abyMacAddress[1], 
					f_pParm->MacAddress.abyMacAddress[2], 
					f_pParm->MacAddress.abyMacAddress[3], 
					f_pParm->MacAddress.abyMacAddress[4], 
					f_pParm->MacAddress.abyMacAddress[5] );
			}

			pszFilter = szFilterExpr;
		}
		else
		{
			tPOCTTRANSAPI_ETH_CONTEXT_PCAP_ENDPOINT	pContextPcap = (tPOCTTRANSAPI_ETH_CONTEXT_PCAP_ENDPOINT)f_pParm->pLocalContext;
			pszFilter = pContextPcap->pszFilter;
		}

		/* Compile capture filter */
		iRc = pcap_compile( pSocket->Data.Pcap.pInstance, &fcode, pszFilter, TRUE, 0 );

		if( 0 == iRc )
		{
			/* set the filter */
			iRc = pcap_setfilter( pSocket->Data.Pcap.pInstance, &fcode );
			pcap_freecode( &fcode );
			if( 0 == iRc )
			{
				if( f_pParm->ulMinRxBufferSize )
				{
					SYSTEM_INFO sysinfo;
					tOCT_INT32 size;

					GetSystemInfo( &sysinfo );

					/* default kernel buffer is 1M
					   Implementation in kernel is strange for 4.1.0.2001
					   buffer size is divided by number of cpu... does not allow to handle burst of 500K sec
					   We patch it this way; */
					if( sysinfo.dwNumberOfProcessors )
						size = ( f_pParm->ulMinRxBufferSize * sysinfo.dwNumberOfProcessors );
					else
						size = f_pParm->ulMinRxBufferSize;

					if( pcap_setbuff( pSocket->Data.Pcap.pInstance, size ) < 0 )
						iRc = cOCTTRANSAPI_RC_ERROR_PORTING;
				}

				if( 0 == iRc )
				{
#ifdef OCTTRANSAPI_OPT_SELECT
					if( f_pParm->fUseSelect )
					{
						pSocket->hEvent = pcap_getevent( pSocket->Data.Pcap.pInstance );
						pcap_setnonblock( pSocket->Data.Pcap.pInstance, 1, szErrbuf );
						pcap_setmintocopy( pSocket->Data.Pcap.pInstance, 1 );
						/* Sleep is done until select is called */
						pSocket->Data.Pcap.fSleepOnRecv = cOCT_TRUE;
					}
#endif /* OCTTRANSAPI_OPT_SELECT */
					if( !f_pParm->fUseSelect )
					{
						pcap_setnonblock( pSocket->Data.Pcap.pInstance, 0, szErrbuf );
						/* Sleep is done in Pcap */
						pSocket->Data.Pcap.fSleepOnRecv = cOCT_FALSE;
					}
					pSocket->Data.Pcap.fUseSelect = f_pParm->fUseSelect;
					
				}
			}
		}	
	}

	/* At this point, we no longer need the device list. Free it */
	pcap_freealldevs( pAlldevs );

	if ( 0 != iRc )
	{
		iRc = cOCTTRANSAPI_RC_ERROR_PORTING;
		if ( NULL != pSocket )
		{
			OctTransApiEthClose( pSocket );
		}
	}
	else
	{
		*f_phTransport = pSocket;
	}

	return iRc;
}

/*--------------------------------------------------------------------------
	OctTransApiEthOpenByName

		This function opens a transport object.

  f_Context				: IN Pointer to Transport porting layer context.
  f_pParm				: IN Pointer to tOCTTRANSAPI_ETH_OPEN_BY_NAME structure.
  f_phTransport			: OUT Pointer to opened transport handle.

Return :	0 means success
			Negative value means error.			
----------------------------------------------------------------------------*/
extern tOCT_INT32	OctTransApiEthOpenByName( tOCTTRANSAPI_CONTEXT f_Context, 
									   tPOCTTRANSAPI_ETH_OPEN_BY_NAME f_pParm, 
									   tOCTTRANSAPI_HANDLE *f_phTransport )
{
	tOCTTRANSAPI_ETH_OPEN EthOpen;
	tOCT_INT32 iRc; 

	if( (NULL == f_pParm) || (NULL == f_phTransport) )
	{
		return cOCTTRANSAPI_RC_ERROR_PARAM;
	}

	if( f_pParm->pszInterfaceName == NULL )
		return cOCTTRANSAPI_RC_ERROR_PARAM;

	/* Use intermediare struct for backward compatibility reason */
	EthOpen.pLocalContext	= f_pParm->pLocalContext;
	EthOpen.ulCtrlProtoType = f_pParm->ulCtrlProtoType;
	EthOpen.usEtherType		= f_pParm->usEtherType;
	EthOpen.fUseSelect		= f_pParm->fUseSelect;

	iRc = _TransApiEthOpen( f_Context, &EthOpen, f_pParm->pszInterfaceName, f_phTransport );

	if( iRc == cOCTTRANSAPI_RC_ERROR_NONE )
	{
		memcpy( &f_pParm->MacAddress, &EthOpen.MacAddress, sizeof( f_pParm->MacAddress ));
	}
	return iRc;
}

/*--------------------------------------------------------------------------
	OctTransApiEthOpen
----------------------------------------------------------------------------*/
tOCT_INT32	OctTransApiEthOpen( tOCTTRANSAPI_CONTEXT f_Context,
							   tPOCTTRANSAPI_ETH_OPEN f_pParm, 
							   tOCTTRANSAPI_HANDLE *f_phTransport )
{
	if( (NULL == f_pParm) || (NULL == f_phTransport) )
		return cOCTTRANSAPI_RC_ERROR_PARAM;

	return _TransApiEthOpen( f_Context, f_pParm, NULL, f_phTransport );
}

/*--------------------------------------------------------------------------
	OctTransApiEthClose
----------------------------------------------------------------------------*/
int			OctTransApiEthClose(
	tOCTTRANSAPI_HANDLE	f_hTransport )
{
	int				iRc = cOCTTRANSAPI_RC_ERROR_NONE;
	tPTRANSAPI_ETH_SOCKET	pSocket;

	if( f_hTransport == NULL )
		return cOCTTRANSAPI_RC_ERROR_PARAM;

	pSocket = (tPTRANSAPI_ETH_SOCKET)f_hTransport;

	switch( pSocket->ulType )
	{
		case cTRANSAPI_ETH_SOCKET_TYPE_ENUM_PCAP		:
			if(  pSocket->Data.Pcap.pInstance )
				pcap_close( pSocket->Data.Pcap.pInstance );
			pSocket->Data.Pcap.pInstance = NULL;
			pSocket->hEvent = NULL;
			break;
#ifdef OCTTRANSAPI_OPT_SELECT
		case cTRANSAPI_ETH_SOCKET_TYPE_ENUM_LOOPBACK	:
			if( pSocket->hEvent )
				CloseHandle( pSocket->hEvent );
			pSocket->hEvent = NULL;
			if( pSocket->Data.Loopback.hLock )
				CloseHandle( pSocket->Data.Loopback.hLock );
			pSocket->Data.Loopback.hLock = NULL;
			break;
#endif /* OCTTRANSAPI_OPT_SELECT */
		default :
			iRc = cOCTTRANSAPI_RC_ERROR_PARAM;
			break;
	}

	if ( cOCTTRANSAPI_RC_ERROR_NONE == iRc )
	{
		pSocket->ulType = cTRANSAPI_ETH_SOCKET_TYPE_ENUM_INVALID;
		free( pSocket );
	}

	return iRc;
}

/*--------------------------------------------------------------------------
	OctTransApiEthSend
----------------------------------------------------------------------------*/
int			OctTransApiEthSend(
	tOCTTRANSAPI_HANDLE	f_hTransport,
	tOCTTRANSAPI_CONTEXT	f_RemoteContext,
	void *				f_pBuffer,
	unsigned int		f_ulBufferLength )
{
	int						iRc = cOCTTRANSAPI_RC_ERROR_NONE;
	tPTRANSAPI_ETH_SOCKET	pSocket;

	if( f_hTransport == NULL )
		return cOCTTRANSAPI_RC_ERROR_PARAM;

	pSocket = (tPTRANSAPI_ETH_SOCKET)f_hTransport;

	switch( pSocket->ulType )
	{
		default:
			iRc = cOCTTRANSAPI_RC_ERROR_PARAM;
			break;

		case cTRANSAPI_ETH_SOCKET_TYPE_ENUM_PCAP		:
			iRc = pcap_sendpacket(
							pSocket->Data.Pcap.pInstance, 
							f_pBuffer, 
							f_ulBufferLength);
			if ( 0 == iRc )
			{
				iRc = f_ulBufferLength;
			}
			break;
#ifdef OCTTRANSAPI_OPT_SELECT
		case cTRANSAPI_ETH_SOCKET_TYPE_ENUM_LOOPBACK	:
			if ( WAIT_OBJECT_0 == WaitForSingleObject( 
										pSocket->Data.Loopback.hLock, 
										INFINITE ) )
			{
				int	iNextWrite;
				/* Calculate next write index */
				iNextWrite = pSocket->Data.Loopback.iWriteBlock;
				iNextWrite++;
				if ( iNextWrite > cTRANSAPI_ETH_LOOPBACK_MSG_BLOCK_MAX )
				{
					iNextWrite = 0;
				}

				/* Room to store a new one ? */
				if ( pSocket->Data.Loopback.iReadBlock != iNextWrite )
				{
					memcpy( pSocket->Data.Loopback.aMsgBlock[pSocket->Data.Loopback.iWriteBlock].abyBuffer,f_pBuffer,
									mMIN( cTRANSAPI_ETH_LOOPBACK_MSG_SIZE_MAX, f_ulBufferLength ) );
					pSocket->Data.Loopback.aMsgBlock[pSocket->Data.Loopback.iWriteBlock].ulSize 
								= mMIN( cTRANSAPI_ETH_LOOPBACK_MSG_SIZE_MAX, f_ulBufferLength );
					iRc = pSocket->Data.Loopback.aMsgBlock[pSocket->Data.Loopback.iWriteBlock].ulSize;
					pSocket->Data.Loopback.iWriteBlock = iNextWrite;
				}
				else
				{
					iRc = cOCTTRANSAPI_RC_ERROR_PORTING;
				}
				ReleaseSemaphore( pSocket->Data.Loopback.hLock, 1, NULL );
				/* Signal a new msg in Q */
				SetEvent( pSocket->hEvent );
			}
			else
			{
				iRc = cOCTTRANSAPI_RC_ERROR_NONE;
			}
			break;
#endif /* OCTTRANSAPI_OPT_SELECT */

	}

	return iRc;
}

/*--------------------------------------------------------------------------
	OctTransApiEthRecv
----------------------------------------------------------------------------*/
int			OctTransApiEthRecv(
	tOCTTRANSAPI_HANDLE	f_hTransport,
	unsigned int			f_ulTimeoutMs,
	void *					f_pBuffer,
	unsigned int			f_ulMaxBufferLength )
{
	int						iRc = cOCTTRANSAPI_RC_ERROR_NONE;
	tPTRANSAPI_ETH_SOCKET	pSocket;

	if( f_hTransport == NULL )
		return cOCTTRANSAPI_RC_ERROR_PARAM;

	pSocket = (tPTRANSAPI_ETH_SOCKET)f_hTransport;

	switch( pSocket->ulType )
	{
		default:
			iRc = cOCTTRANSAPI_RC_ERROR_PARAM;
			break;

		case cTRANSAPI_ETH_SOCKET_TYPE_ENUM_PCAP		:
			{
 				struct pcap_pkthdr *	pPktHeader;
				unsigned char*			pRecBuf;
				unsigned int			ulTimeout;

				ulTimeout = f_ulTimeoutMs;

				do
				{
					iRc = pcap_next_ex( 
									pSocket->Data.Pcap.pInstance, 
									&pPktHeader, 
									&pRecBuf );

					if ( 1 == iRc )
					{
						memcpy( f_pBuffer, pRecBuf, mMIN( pPktHeader->len, f_ulMaxBufferLength) );
						iRc = pPktHeader->len;
						/* Patch for PCAP not signaling on a packet basis:
							Signal again the sync event */
						if( pSocket->Data.Pcap.fUseSelect )
							SetEvent( pSocket->hEvent );
					}
					else
					{
						if ( 0 == iRc )
						{
							
							/* Timeout ...
							   When used with select .. the socket is set none blocking. 
							   When use without select .. socket is blocking  
							   use pcap timeout set to 1ms pcap_open_live but rounded to time tick (10-15ms) by Win32. 
							   timeout is wait before reading to allow min number of packet to be received
							   and we sleep here Max wait is 15.6 */
							unsigned int	ulSleepTime;
							ulSleepTime = mMIN( l_ulTimerResolution, ulTimeout );
							ulTimeout -= ulSleepTime;

							if ( ulTimeout && pSocket->Data.Pcap.fSleepOnRecv )
								Sleep( ulSleepTime );
								
						}
						else
						{
							/* Error */
							iRc = cOCTTRANSAPI_RC_ERROR_PORTING;
						}
					}

				} while ( iRc <= 0 && ulTimeout );
			}
			break;
#ifdef OCTTRANSAPI_OPT_SELECT
		case cTRANSAPI_ETH_SOCKET_TYPE_ENUM_LOOPBACK	:
			if ( WAIT_OBJECT_0 == WaitForSingleObject( 
										pSocket->Data.Loopback.hLock, 
										(cOCTTRANSAPI_TIMEOUT_FOREVER == f_ulTimeoutMs)
											?INFINITE
											:f_ulTimeoutMs ) )
			{
				if ( pSocket->Data.Loopback.iReadBlock != pSocket->Data.Loopback.iWriteBlock )
				{
					memcpy( f_pBuffer, pSocket->Data.Loopback.aMsgBlock[pSocket->Data.Loopback.iReadBlock].abyBuffer,
									mMIN( pSocket->Data.Loopback.aMsgBlock[pSocket->Data.Loopback.iReadBlock].ulSize, f_ulMaxBufferLength) );
					iRc = pSocket->Data.Loopback.aMsgBlock[pSocket->Data.Loopback.iReadBlock].ulSize;

					pSocket->Data.Loopback.aMsgBlock[pSocket->Data.Loopback.iReadBlock].ulSize = 0;
					pSocket->Data.Loopback.iReadBlock++;
					if ( pSocket->Data.Loopback.iReadBlock > cTRANSAPI_ETH_LOOPBACK_MSG_BLOCK_MAX )
					{
						pSocket->Data.Loopback.iReadBlock = 0;
					}
				}
				ReleaseSemaphore( pSocket->Data.Loopback.hLock, 1, NULL );

			}
			else
			{
				iRc = cOCTTRANSAPI_RC_ERROR_NONE;
			}
			break;
#endif /* OCTTRANSAPI_OPT_SELECT */
	}

	return iRc;
}

#ifdef OCTTRANSAPI_OPT_SELECT

/*--------------------------------------------------------------------------
	OctTransApiEthLoopbackOpen
----------------------------------------------------------------------------*/
int OctTransApiEthLoopbackOpen( 
	tOCTTRANSAPI_CONTEXT	f_Context,
	tOCTTRANSAPI_HANDLE	*f_phTransport )
{
	int						iRc = cOCTTRANSAPI_RC_ERROR_NONE;
	tPTRANSAPI_ETH_SOCKET	pSocket;

	if( f_phTransport == NULL )
		return cOCTTRANSAPI_RC_ERROR_PARAM;

	pSocket = (tPTRANSAPI_ETH_SOCKET)malloc(sizeof(*pSocket));
	memset( pSocket, 0x0, sizeof(*pSocket) );

	pSocket->ulType = cTRANSAPI_ETH_SOCKET_TYPE_ENUM_LOOPBACK;
	pSocket->Data.Loopback.iReadBlock	= 0;
	pSocket->Data.Loopback.iWriteBlock	= 0;
	pSocket->Data.Loopback.hLock		= CreateSemaphore( NULL, 1, 1, NULL );
	pSocket->hEvent = CreateEvent( NULL, FALSE, FALSE, NULL );

	*f_phTransport = pSocket;
	return iRc;
}

/*--------------------------------------------------------------------------
	OctTransApiEthSelect
----------------------------------------------------------------------------*/
int			OctTransApiEthSelect(
	tOCTTRANSAPI_CONTEXT	f_Context,
	unsigned int			f_ulTimeoutMs,
	unsigned int			f_ulTransportCnt,
	tOCTTRANSAPI_HANDLE	f_ahTransport[],
	unsigned int			f_aulState[] )
{
	int				iRc = cOCTTRANSAPI_RC_ERROR_PORTING;
	unsigned int	ulIndex;
	tPTRANSAPI_ETH_SOCKET	pSocket;
	HANDLE			aHandles[32];
	DWORD			dwRc;

	memset( aHandles, 0x0, sizeof(aHandles) );

	for ( ulIndex=0; ulIndex<f_ulTransportCnt;ulIndex++ )
	{
		pSocket = (tPTRANSAPI_ETH_SOCKET)f_ahTransport[ulIndex];

		if( pSocket->ulType == cTRANSAPI_ETH_SOCKET_TYPE_ENUM_PCAP )
			pSocket->Data.Pcap.fSleepOnRecv=cOCT_FALSE;

		/* Store event handle */
		aHandles[ulIndex] = pSocket->hEvent;
		/* State is not ready */
		f_aulState[ulIndex] = cOCTTRANSAPI_SELECT_STATE_NONE;
	}

	/* Wait for something to happen */
	dwRc = WaitForMultipleObjects(
					f_ulTransportCnt,
					aHandles,
					FALSE,
					(cOCTTRANSAPI_TIMEOUT_FOREVER == f_ulTimeoutMs)
						?INFINITE
						:f_ulTimeoutMs );

	if ( WAIT_TIMEOUT == dwRc )
	{
		iRc = cOCTTRANSAPI_RC_ERROR_NONE;
	}
	else if ( WAIT_OBJECT_0 <= dwRc && WAIT_OBJECT_0 + f_ulTransportCnt > dwRc )
	{
		/* Fill the state array (only retrieve one event at a time) */
		f_aulState[dwRc - WAIT_OBJECT_0] = cOCTTRANSAPI_SELECT_STATE_RECV;
		iRc = 1;
	}
	else if ( WAIT_ABANDONED_0 <= dwRc && WAIT_ABANDONED_0 + f_ulTransportCnt > dwRc )
	{
		/* Probably a close handle or socket */
		iRc = cOCTTRANSAPI_RC_ERROR_NONE;
	}
	else
	{
		iRc = cOCTTRANSAPI_RC_ERROR_TRANSPORT;
	}

	return iRc;
}


#endif /* OCTTRANSAPI_OPT_SELECT */

#endif /* WIN32 */

#if defined( _WIN32 ) || defined( _WIN64 ) || defined( WIN32 ) || defined( WIN64 )
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: TRANSPORT.c

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Octasic System Development Framework OCTSYSTEM-02.02.00-B243 (2014/12/01)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/
#include <stdio.h>

/* Porting interface */
#include "../../../include/octtransapi_tcp.h"
#include <winsock2.h>

#pragma comment( lib, "ws2_32.lib" )


/*********************************  MACROS ************************************/
#ifndef mMIN
#define mMIN( a, b ) ((a>b)?b:a)
#endif

#define cTRANSAPI_TCP_LOOPBACK_MSG_BLOCK_MAX	(16)
#define cTRANSAPI_TCP_LOOPBACK_MSG_SIZE_MAX		(256)

/*******************************  STRUCTURE ***********************************/
#define tTRANSAPI_TCP_SOCKET_TYPE_ENUM				tOCT_UINT32
#define cTRANSAPI_TCP_SOCKET_TYPE_ENUM_LOOPBACK	(0)
#define cTRANSAPI_TCP_SOCKET_TYPE_ENUM_TCP			(1)
#define cTRANSAPI_TCP_SOCKET_TYPE_ENUM_INVALID		(2)

typedef struct
{
	unsigned			ulSize;
	unsigned char		abyBuffer[cTRANSAPI_TCP_LOOPBACK_MSG_SIZE_MAX+1];

} tTRANSAPI_TCP_SOCKET_LOOPBACK_MSG;

typedef struct
{
	tTRANSAPI_TCP_SOCKET_TYPE_ENUM	ulType;

#ifdef OCTTRANSAPI_OPT_SELECT
	HANDLE		hEvent;
#endif /* OCTTRANSAPI_OPT_SELECT */

	union
	{
		struct
		{
			HANDLE						hLock;				/* Protect ourself */
			int							iReadBlock;			/* Read block index */
			int							iWriteBlock;		/* Write block index */
			tTRANSAPI_TCP_SOCKET_LOOPBACK_MSG	aMsgBlock[cTRANSAPI_TCP_LOOPBACK_MSG_BLOCK_MAX+1];	
															/* Array of available message block */
		} Loopback;

		struct
		{
			SOCKET						hSocket;			/* Socket handle */
			tOCT_UINT32					ulTimeout;			/* Last applied timeout value */
		} Tcp;

	} Data;
	
} tTRANSAPI_TCP_SOCKET, *tPTRANSAPI_TCP_SOCKET;

/****************************  STATIC FUNCTION ********************************/


/*--------------------------------------------------------------------------
	OctTransApiTcpOpen
----------------------------------------------------------------------------*/
tOCT_INT32	OctTransApiTcpOpen( tOCTTRANSAPI_CONTEXT f_Context,
							   tPOCTTRANSAPI_TCP_OPEN f_pParms, 
							   tOCTTRANSAPI_HANDLE *f_phTransport )

{
	int						iRc = cOCTTRANSAPI_RC_ERROR_PORTING;
	tPTRANSAPI_TCP_SOCKET	pSocket;

	WORD	wVersionRequested;
	WSADATA wsaData;

	if( (NULL == f_pParms) || (NULL == f_phTransport) )
		return cOCTTRANSAPI_RC_ERROR_PARAM;

	if(( f_pParms->LocalTcpAddress.IpAddress.ulIpVersion != cOCTTRANSAPI_IP_VERSION_ENUM_4 ) ||
	   ( f_pParms->RemoteTcpAddress.IpAddress.ulIpVersion != cOCTTRANSAPI_IP_VERSION_ENUM_4 ) )
		return cOCTTRANSAPI_RC_ERROR_PARAM;

	wVersionRequested = MAKEWORD(2, 2);

	if ( 0 == WSAStartup( wVersionRequested, &wsaData ) )
	{
		if ( 2 == LOBYTE(wsaData.wVersion) 
			&& 
			2 == HIBYTE(wsaData.wVersion) ) 
		{
			struct sockaddr_in InetAddr;

			/* Allocate socket structure */
			pSocket = (tPTRANSAPI_TCP_SOCKET)malloc( sizeof(*pSocket) );
			if ( NULL != pSocket )
			{
				HANDLE		hConnectEvent;
				hConnectEvent = WSACreateEvent();

#ifdef OCTTRANSAPI_OPT_SELECT
				pSocket->hEvent = WSACreateEvent();
#endif /* OCTTRANSAPI_OPT_SELECT */

				pSocket->ulType = cTRANSAPI_TCP_SOCKET_TYPE_ENUM_TCP;

				/* Create socket stuff */
				pSocket->Data.Tcp.hSocket = socket( AF_INET, SOCK_STREAM, IPPROTO_TCP );

				/* Unless told otherwise, the socket will block indefinitely */
				pSocket->Data.Tcp.ulTimeout = cOCTTRANSAPI_TIMEOUT_FOREVER;

#ifdef OCTTRANSAPI_OPT_SELECT
				if ( NULL != hConnectEvent && NULL != pSocket->hEvent && 0 != pSocket->Data.Tcp.hSocket )
#else
				if ( NULL != hConnectEvent && 0 != pSocket->Data.Tcp.hSocket )
#endif /* OCTTRANSAPI_OPT_SELECT */
				{
					/* Our porting may use select */
					if ( 0 == WSAEventSelect( pSocket->Data.Tcp.hSocket, hConnectEvent, FD_CONNECT | FD_CLOSE ) )
					{
						InetAddr.sin_family			= AF_INET;
						InetAddr.sin_addr.s_addr	= htonl(f_pParms->LocalTcpAddress.IpAddress.aulIpAddress[0]);
						InetAddr.sin_port			= htons(f_pParms->LocalTcpAddress.ulTcpPort);

						iRc = bind(pSocket->Data.Tcp.hSocket, (SOCKADDR *) &InetAddr, sizeof(InetAddr));

						if( iRc >= 0 )
						{
							InetAddr.sin_family			= AF_INET;
							InetAddr.sin_addr.s_addr	= htonl(f_pParms->RemoteTcpAddress.IpAddress.aulIpAddress[0]);
							InetAddr.sin_port			= htons(f_pParms->RemoteTcpAddress.ulTcpPort);

							iRc = connect(pSocket->Data.Tcp.hSocket, (SOCKADDR *) &InetAddr, sizeof(InetAddr));

							if(iRc < 0)
							{
								if( WSAGetLastError() == WSAEWOULDBLOCK )
								{
									DWORD dwTi = WSA_INFINITE;

									if( f_pParms->ulTimeoutMs != cOCTTRANSAPI_TIMEOUT_FOREVER )
										dwTi = f_pParms->ulTimeoutMs;

									/* Wait for the connection to be established */
									if( WSAWaitForMultipleEvents( 1, &hConnectEvent, FALSE, dwTi, FALSE) == WSA_WAIT_EVENT_0 )
									{
										unsigned long ulValue = 0;
										
										/* Make sure socket is blocking */
										WSAEventSelect(pSocket->Data.Tcp.hSocket, NULL, 0 );						
										ioctlsocket( pSocket->Data.Tcp.hSocket, FIONBIO, &ulValue );
										iRc = 0;
									}
								}
							}
						}
						if(iRc < 0)
						{
							switch( WSAGetLastError() )
							{
								case WSAEINVAL:
								case WSAEADDRINUSE:
								case WSAEWOULDBLOCK:
								case WSAEADDRNOTAVAIL:
								case WSAEFAULT:
									iRc = cOCTTRANSAPI_RC_ERROR_TRANSPORT;
									break;
								default:					/* PORTING ERROR */
									iRc = cOCTTRANSAPI_RC_ERROR_PORTING;
									break;
							}
						}
					}

#ifndef OCTTRANSAPI_OPT_SELECT
					{
						unsigned long ulValue = 0;
						
						/* Make sure socket is blocking */
						WSAEventSelect(pSocket->Data.Tcp.hSocket, NULL, 0 );						
						ioctlsocket( pSocket->Data.Tcp.hSocket, FIONBIO, &ulValue );

					}
#endif /* OCTTRANSAPI_OPT_SELECT */

					WSACloseEvent( hConnectEvent );
				}
			}
			else
			{
				WSACleanup();
			}
		}
		else
		{
			WSACleanup();
		}
	}

	if ( cOCTTRANSAPI_RC_ERROR_NONE != iRc )
	{
		if ( NULL != pSocket )
		{
			OctTransApiTcpClose( pSocket );
		}
	}
	else
	{
		*f_phTransport = pSocket;
	}

	return iRc;
}

/*--------------------------------------------------------------------------
	OctTransApiTcpClose
----------------------------------------------------------------------------*/
int			OctTransApiTcpClose( 
		tOCTTRANSAPI_HANDLE	f_hTransport )
{
	int						iRc = cOCTTRANSAPI_RC_ERROR_NONE;
	tPTRANSAPI_TCP_SOCKET	pSocket;


	if( f_hTransport == NULL )
		return cOCTTRANSAPI_RC_ERROR_PARAM;

	pSocket = (tPTRANSAPI_TCP_SOCKET)f_hTransport;

	switch( pSocket->ulType )
	{
		case cTRANSAPI_TCP_SOCKET_TYPE_ENUM_TCP		:
			closesocket( pSocket->Data.Tcp.hSocket );
			pSocket->Data.Tcp.hSocket = 0;
#ifdef OCTTRANSAPI_OPT_SELECT
			WSACloseEvent( pSocket->hEvent );
			pSocket->hEvent = NULL;
#endif /* OCTTRANSAPI_OPT_SELECT */
			/* Clean up */
			WSACleanup();
			break;

#ifdef OCTTRANSAPI_OPT_SELECT
		case cTRANSAPI_TCP_SOCKET_TYPE_ENUM_LOOPBACK	:
			CloseHandle( pSocket->hEvent );
			pSocket->hEvent = NULL;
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
		pSocket->ulType = cTRANSAPI_TCP_SOCKET_TYPE_ENUM_INVALID;
		free( pSocket );
	}
	return iRc;
}

/*--------------------------------------------------------------------------
	OctTransApiTcpRecv
----------------------------------------------------------------------------*/
int			OctTransApiTcpRecv(
	tOCTTRANSAPI_HANDLE		f_hTransport,
	unsigned int			f_ulTimeoutMs,
	void *					f_pBuffer,
	unsigned int			f_ulMaxBufferLength )
{
	int						iRc = cOCTTRANSAPI_RC_ERROR_NONE;
	tPTRANSAPI_TCP_SOCKET	pSocket;

	if( f_hTransport == NULL )
		return cOCTTRANSAPI_RC_ERROR_PARAM;

	pSocket = (tPTRANSAPI_TCP_SOCKET)f_hTransport;

	switch( pSocket->ulType )
	{
		default:
			iRc = cOCTTRANSAPI_RC_ERROR_PARAM;
			break;

		case cTRANSAPI_TCP_SOCKET_TYPE_ENUM_TCP	:
			{
				WSABUF			RecvBuff;
				DWORD			ulRecvLen;
				DWORD			ulFlags;
				DWORD			ulCumulDataLength;

				RecvBuff.buf	= f_pBuffer;
				RecvBuff.len	= f_ulMaxBufferLength;
				ulFlags = 0;

				/* Adjust the timeout if different */
				if ( pSocket->Data.Tcp.ulTimeout != f_ulTimeoutMs )
				{
					DWORD dwOptVal = (cOCTTRANSAPI_TIMEOUT_FOREVER == f_ulTimeoutMs) ? 0 : f_ulTimeoutMs;

					setsockopt( pSocket->Data.Tcp.hSocket, SOL_SOCKET, SO_RCVTIMEO, (char*)&dwOptVal, sizeof(dwOptVal) );
					pSocket->Data.Tcp.ulTimeout = f_ulTimeoutMs;
				}

				for( ulCumulDataLength = 0; ulCumulDataLength < f_ulMaxBufferLength; ulCumulDataLength += ulRecvLen )
				{
					iRc = WSARecv(
							pSocket->Data.Tcp.hSocket, 
							&RecvBuff,
							1,
							&ulRecvLen,
							&ulFlags,
							NULL,
							NULL );
					if( iRc < 0 )
					{
						switch( WSAGetLastError() )
						{
							case WSAECONNABORTED:
							case WSAENETUNREACH:			
							case WSAECONNRESET:			
								iRc = cOCTTRANSAPI_RC_ERROR_TRANSPORT;
								break;

							case WSAETIMEDOUT:	
								/* May have to reset ulCumulDataLength to return 0 as timeout */
								iRc = 0;
								break;

							default:					/* PORTING ERROR */
								iRc = cOCTTRANSAPI_RC_ERROR_PORTING;
								break;
						}

						break;
					}
					else if ( 0 == iRc && 0 == ulRecvLen )
					{
					  /* Remote end disconnected */
					  iRc = cOCTTRANSAPI_RC_ERROR_TRANSPORT;
					  break;
					}
					else
					{
						/* Get ready for following data */
						RecvBuff.buf += ulRecvLen;
						RecvBuff.len -= ulRecvLen;
						/* Should test tOCTTRANSAPI_TCP_OPEN.fRecvByPacket and break */
					}
				}

				if ( 0 == iRc )
				{
					iRc = ulCumulDataLength;
				}
			}
			break;
#ifdef OCTTRANSAPI_OPT_SELECT
		case cTRANSAPI_TCP_SOCKET_TYPE_ENUM_LOOPBACK	:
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
					if ( pSocket->Data.Loopback.iReadBlock > cTRANSAPI_TCP_LOOPBACK_MSG_BLOCK_MAX )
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

/*--------------------------------------------------------------------------
	OctTransApiTcpSend
----------------------------------------------------------------------------*/
int			OctTransApiTcpSend(
	tOCTTRANSAPI_HANDLE	f_hTransport,
	void *				f_pTransportRemoteContext,
	void *				f_pBuffer,
	unsigned int		f_ulBufferLength )
{
	int						iRc = cOCTTRANSAPI_RC_ERROR_NONE;
	tPTRANSAPI_TCP_SOCKET	pSocket;

	if(  f_hTransport == NULL )
		return cOCTTRANSAPI_RC_ERROR_PARAM;

	pSocket = (tPTRANSAPI_TCP_SOCKET)f_hTransport;

	switch( pSocket->ulType )
	{
		default:
			return cOCTTRANSAPI_RC_ERROR_PARAM;
		case cTRANSAPI_TCP_SOCKET_TYPE_ENUM_TCP :
			{
				iRc = send( 
						pSocket->Data.Tcp.hSocket, 
						f_pBuffer,
						f_ulBufferLength,
						0);

				if ( iRc < 0 )
				{
					switch( WSAGetLastError() )
					{
						case WSAENETRESET:
						case WSAECONNRESET:
						case WSAEADDRNOTAVAIL:
						case WSAEDESTADDRREQ:
						case WSAETIMEDOUT:
							iRc = cOCTTRANSAPI_RC_ERROR_TRANSPORT;
							break;
						default:
							iRc = cOCTTRANSAPI_RC_ERROR_PORTING;
							break;
					}
				}
			}
			break;

#ifdef OCTTRANSAPI_OPT_SELECT
		case cTRANSAPI_TCP_SOCKET_TYPE_ENUM_LOOPBACK	:
			if ( WAIT_OBJECT_0 == WaitForSingleObject( 
										pSocket->Data.Loopback.hLock, 
										INFINITE ) )
			{
				int	iNextWrite;
				/* Calculate next write index */
				iNextWrite = pSocket->Data.Loopback.iWriteBlock;
				iNextWrite++;
				if ( iNextWrite > cTRANSAPI_TCP_LOOPBACK_MSG_BLOCK_MAX )
				{
					iNextWrite = 0;
				}

				/* Room to store a new one ? */
				if ( pSocket->Data.Loopback.iReadBlock != iNextWrite )
				{
					memcpy( pSocket->Data.Loopback.aMsgBlock[pSocket->Data.Loopback.iWriteBlock].abyBuffer,f_pBuffer,
									mMIN( cTRANSAPI_TCP_LOOPBACK_MSG_SIZE_MAX, f_ulBufferLength ) );
					pSocket->Data.Loopback.aMsgBlock[pSocket->Data.Loopback.iWriteBlock].ulSize 
								= mMIN( cTRANSAPI_TCP_LOOPBACK_MSG_SIZE_MAX, f_ulBufferLength );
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
	OctTransApiTcpLoopbackOpen
----------------------------------------------------------------------------*/
int OctTransApiTcpLoopbackOpen( 
	tOCTTRANSAPI_CONTEXT	f_Context,
	tOCTTRANSAPI_HANDLE	*f_phTransport )
{
	int						iRc = cOCTTRANSAPI_RC_ERROR_NONE;
	tPTRANSAPI_TCP_SOCKET	pSocket;

	pSocket = (tPTRANSAPI_TCP_SOCKET)malloc(sizeof(*pSocket));
	memset( pSocket, 0x0, sizeof(*pSocket) );

	pSocket->ulType = cTRANSAPI_TCP_SOCKET_TYPE_ENUM_LOOPBACK;
	pSocket->Data.Loopback.iReadBlock	= 0;
	pSocket->Data.Loopback.iWriteBlock	= 0;
	pSocket->Data.Loopback.hLock		= CreateSemaphore( NULL, 1, 1, NULL );

#ifdef OCTTRANSAPI_OPT_SELECT
	pSocket->hEvent = CreateEvent( NULL, FALSE, FALSE, NULL );
#endif /* OCTTRANSAPI_OPT_SELECT */

	*f_phTransport = pSocket;
	return iRc;
}

#ifdef OCTTRANSAPI_OPT_SELECT
/*--------------------------------------------------------------------------
	OctTransApiTcpSelect
----------------------------------------------------------------------------*/
int			OctTransApiTcpSelect(
	tOCTTRANSAPI_CONTEXT f_Context,
	unsigned int			f_ulTimeoutMs,
	unsigned int			f_ulTransportCnt,
	tOCTTRANSAPI_HANDLE	f_ahTransport[],
	unsigned int			f_aulState[] )
{
	int				iRc = cOCTTRANSAPI_RC_ERROR_NONE;
	unsigned int	ulIndex;
	tPTRANSAPI_TCP_SOCKET	pSocket;
	HANDLE			aHandles[32];
	DWORD			dwRc;

	memset( aHandles, 0x0, sizeof(aHandles) );

	for ( ulIndex=0; ulIndex<f_ulTransportCnt;ulIndex++ )
	{
		pSocket = (tPTRANSAPI_TCP_SOCKET)f_ahTransport[ulIndex];
		if( pSocket == NULL )
			return cOCTTRANSAPI_RC_ERROR_PARAM;

		if( pSocket->ulType == cTRANSAPI_TCP_SOCKET_TYPE_ENUM_TCP )
		{
			/* Associate socket with evt */
			if ( 0 != WSAEventSelect( pSocket->Data.Tcp.hSocket, pSocket->hEvent, FD_READ ) )
				return cOCTTRANSAPI_RC_ERROR_PORTING;
		}

		/* Store event handle */
		aHandles[ulIndex] = pSocket->hEvent;
		/* State is not ready */
		f_aulState[ulIndex] = cOCTTRANSAPI_TCP_SELECT_STATE_NONE;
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
		pSocket = (tPTRANSAPI_TCP_SOCKET)f_ahTransport[dwRc-WAIT_OBJECT_0];

		/*  socket activity on udp ... not local */
		if( pSocket->ulType == cTRANSAPI_TCP_SOCKET_TYPE_ENUM_TCP )
		{
			WSANETWORKEVENTS networkEvents;
			iRc = WSAEnumNetworkEvents( pSocket->Data.Tcp.hSocket, pSocket->hEvent, &networkEvents );
			if(( iRc != 0 ) || ((networkEvents.lNetworkEvents & FD_READ) != FD_READ) )
				iRc = cOCTTRANSAPI_RC_ERROR_PORTING;
		}

		/* Fill the state array (only retrieve one event at a time) */
		if( iRc == cOCTTRANSAPI_RC_ERROR_NONE )
		{
			f_aulState[dwRc - WAIT_OBJECT_0] = cOCTTRANSAPI_TCP_SELECT_STATE_RECV;
			/* Tell that there is activity */
			iRc = 1;
		}
	}
	else if ( WAIT_ABANDONED_0 <= dwRc && WAIT_ABANDONED_0 + f_ulTransportCnt > dwRc )
	{
		/* Probably a close handle or socket */
		iRc = cOCTTRANSAPI_RC_ERROR_NONE;
	}
	else
	{
		iRc = cOCTTRANSAPI_RC_ERROR_PORTING;
	}

	for ( ulIndex=0; ulIndex<f_ulTransportCnt;ulIndex++ )
	{
		pSocket = (tPTRANSAPI_TCP_SOCKET)f_ahTransport[ulIndex];

		if( pSocket->ulType == cTRANSAPI_TCP_SOCKET_TYPE_ENUM_TCP )
		{
			unsigned long ulValue = 0;

			/* De-Associate socket from evt */
			if ( 0 != WSAEventSelect( pSocket->Data.Tcp.hSocket, NULL, 0 ) )
				return cOCTTRANSAPI_RC_ERROR_PORTING;

			ioctlsocket( pSocket->Data.Tcp.hSocket, FIONBIO, &ulValue );
		}
	}

	return iRc;
}


#endif /* OCTTRANSAPI_OPT_SELECT */
#endif /* WIN32 */

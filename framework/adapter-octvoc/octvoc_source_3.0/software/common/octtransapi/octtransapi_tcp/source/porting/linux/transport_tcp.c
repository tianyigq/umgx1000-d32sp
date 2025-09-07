#if defined( _LINUX_ ) || defined( __linux__ )
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: transport.c

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: TCP linux porting transport

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Octasic System Development Framework OCTSYSTEM-02.02.00-B243 (2014/12/01)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <linux/if.h>
#include <linux/if_packet.h>
#include <linux/if_ether.h>
#include <linux/if_arp.h>
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <unistd.h>

/* Porting interface */
#include "../../../include/octtransapi_tcp.h"

/*********************************  MACROS ************************************/
#ifndef mMIN
#define mMIN( a, b ) ((a>b)?b:a)
#endif

#define cTRANSAPI_TCP_LOOPBACK_MSG_BLOCK_MAX	(16)
#define cTRANSAPI_TCP_LOOPBACK_MSG_SIZE_MAX		(256)

#define cTRANSAPI_TCP_SEARCHED_INTERFACES		(32)

/*******************************  STRUCTURE ***********************************/

#define tTRANSAPI_TCP_SOCKET_TYPE_ENUM				tOCT_UINT32
#define cTRANSAPI_TCP_SOCKET_TYPE_ENUM_LOOPBACK		(0)
#define cTRANSAPI_TCP_SOCKET_TYPE_ENUM_TCP			(1)
#define cTRANSAPI_TCP_SOCKET_TYPE_ENUM_INVALID		(2)


typedef struct
{
	tTRANSAPI_TCP_SOCKET_TYPE_ENUM	ulType;

	union
	{
		struct
		{
			int iReadSocket;
			int iWriteSocket;

		} Loopback;

		struct
		{
			int							iSocket;			/* Socket handle */
			tOCT_UINT32					ulTimeout;			/* Last applied timeout value */
		} Tcp;

		int iSelectableSocket;

	} Data;

} tTRANSAPI_TCP_SOCKET, *tPTRANSAPI_TCP_SOCKET;

/****************************  USER INTERFACE *********************************/


/*--------------------------------------------------------------------------
	OctTransApiTcpOpen
----------------------------------------------------------------------------*/
tOCT_INT32	OctTransApiTcpOpen( tOCTTRANSAPI_CONTEXT f_Context,
							   tPOCTTRANSAPI_TCP_OPEN f_pParms,
							   tOCTTRANSAPI_HANDLE *f_phTransport )

{
	int						iRc = cOCTTRANSAPI_RC_ERROR_PORTING;
	tPTRANSAPI_TCP_SOCKET	pSocket;
	struct sockaddr_in		InetAddr;

	if( (NULL == f_pParms) || (NULL == f_phTransport) )
		return cOCTTRANSAPI_RC_ERROR_PARAM;

	if( (NULL == f_pParms) || (NULL == f_phTransport) )
		return cOCTTRANSAPI_RC_ERROR_PARAM;

	if(( f_pParms->LocalTcpAddress.IpAddress.ulIpVersion != cOCTTRANSAPI_IP_VERSION_ENUM_4 ) ||
	   ( f_pParms->RemoteTcpAddress.IpAddress.ulIpVersion != cOCTTRANSAPI_IP_VERSION_ENUM_4 ) )
		return cOCTTRANSAPI_RC_ERROR_PARAM;


	/* Allocate socket structure */
	pSocket = (tPTRANSAPI_TCP_SOCKET)malloc( sizeof(*pSocket) );
	if( pSocket == NULL )
	{
		return cOCTTRANSAPI_RC_ERROR_PORTING;
	}
	/* Unless told otherwise, the socket will block indefinitely */
	pSocket->Data.Tcp.ulTimeout = cOCTTRANSAPI_TIMEOUT_FOREVER;
	pSocket->ulType = cTRANSAPI_TCP_SOCKET_TYPE_ENUM_TCP;

	pSocket->Data.Tcp.iSocket = socket( AF_INET, SOCK_STREAM, IPPROTO_TCP );

	if ( pSocket->Data.Tcp.iSocket < 0 )
	{
		free(pSocket);
		return cOCTTRANSAPI_RC_ERROR_TRANSPORT;
	}
	{
#ifdef OCTTRANSAPI_OPT_SELECT
		fd_set			rfds;
		struct timeval	tv = { 5, 0 };

		FD_ZERO(&rfds);
		FD_SET(pSocket->Data.Tcp.iSocket, &rfds);

		iRc = select(	FD_SETSIZE, &rfds, NULL, NULL, &tv );

		if ( iRc > 0 )
		{
#endif /* OCTTRANSAPI_OPT_SELECT */

			/* Bind listening socket */
			InetAddr.sin_family			= AF_INET;
			InetAddr.sin_addr.s_addr	= htonl(f_pParms->LocalTcpAddress.IpAddress.aulIpAddress[0]);
			InetAddr.sin_port			= htons((unsigned short)f_pParms->LocalTcpAddress.ulTcpPort);
			iRc = bind(pSocket->Data.Tcp.iSocket, (struct sockaddr *) &InetAddr, sizeof(InetAddr));
			if( iRc >= 0 )
			{
				InetAddr.sin_family			= AF_INET;
				InetAddr.sin_addr.s_addr	= htonl(f_pParms->RemoteTcpAddress.IpAddress.aulIpAddress[0]);
				InetAddr.sin_port			= htons(f_pParms->RemoteTcpAddress.ulTcpPort);

				iRc = connect(pSocket->Data.Tcp.iSocket, (struct sockaddr *) &InetAddr, sizeof(InetAddr));

				if(iRc < 0)
				{
					if( errno == EWOULDBLOCK )
					{
#ifdef OCTTRANSAPI_OPT_SELECT
						struct timeval	tv = { f_pParms->ulTimeoutMs / 1000, (f_pParms->ulTimeoutMs % 1000) * 1000 };
						FD_ZERO(&rfds);
						FD_SET(pSocket->Data.Tcp.iSocket, &rfds);


						iRc = select(	FD_SETSIZE,
										&rfds, NULL, NULL,
										cOCTTRANSAPI_TIMEOUT_FOREVER == f_pParms->ulTimeoutMs ? NULL : &tv );
						if( iRc < 0 )
							iRc = cOCTTRANSAPI_RC_ERROR_TRANSPORT;
#else
						iRc = cOCTTRANSAPI_RC_ERROR_NONE;
#endif /* OCTTRANSAPI_OPT_SELECT */

					}
				}
			}

			if( iRc < 0 )
			{
				switch( errno )
				{
					case EINVAL:
					case EADDRINUSE:
					case EADDRNOTAVAIL:
					case EFAULT:
						iRc = cOCTTRANSAPI_RC_ERROR_TRANSPORT;
						break;
					default:					/* PORTING ERROR */
						iRc = cOCTTRANSAPI_RC_ERROR_PORTING;
						break;
				}
			}
#ifdef OCTTRANSAPI_OPT_SELECT
		}
		else
		{
			/* Nothing else than a PORTING error */
			iRc = cOCTTRANSAPI_RC_ERROR_PORTING;
		}
#endif /* OCTTRANSAPI_OPT_SELECT */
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
	OctTransApiTcpGetLocalAddress
----------------------------------------------------------------------------*/
tOCT_INT32	OctTransApiTcpGetLocalAddress( 	tOCT_UINT32			f_ulLocalHostIndex,
											tOCTDEV_IP_ADDRESS*	f_pIp,
											tOCTDEV_IP_ADDRESS*	f_pNetmask )

{
	struct ifreq	InterfaceRequest;
	int				iInterfaceIndex;
	int				iSocket;
	unsigned		uiIndex = 0;
	
	/* Create socket. */
	iSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if ( iSocket < 0 )
	{
		return cOCTTRANSAPI_RC_ERROR_TRANSPORT;
	}


	for (iInterfaceIndex = 0; iInterfaceIndex < cTRANSAPI_TCP_SEARCHED_INTERFACES; iInterfaceIndex++)
	{
		/* Get the interface name as the Os uses it */
		InterfaceRequest.ifr_ifindex = iInterfaceIndex;

		if ( 0 == ioctl(iSocket, SIOCGIFNAME, &InterfaceRequest) )
		{
			/* Filter out non-ethernet interfaces */
			ioctl(iSocket, SIOCGIFHWADDR, &InterfaceRequest);

			if ( ARPHRD_ETHER == InterfaceRequest.ifr_hwaddr.sa_family )
			{
				if( uiIndex == f_ulLocalHostIndex )
				{
					f_pIp->ulIpVersion				= cOCTTRANSAPI_IP_VERSION_ENUM_4;
					f_pIp->aulIpAddress[0]			= ntohl(((struct sockaddr_in *)&InterfaceRequest.ifr_addr)->sin_addr.s_addr);

					f_pNetmask->ulIpVersion			= cOCTTRANSAPI_IP_VERSION_ENUM_4;
					f_pNetmask->aulIpAddress[0]		= ntohl(((struct sockaddr_in *)&InterfaceRequest.ifr_netmask)->sin_addr.s_addr);
					break;		
				}
				uiIndex++;
			}
		}
	}

	/* This socket is no longer needed */
	close( iSocket );

	/* Has the interface been found ? */
	if( cTRANSAPI_TCP_SEARCHED_INTERFACES == iInterfaceIndex )
	{
		return cOCTTRANSAPI_RC_ERROR_PORTING;
	}
	
	return cOCTTRANSAPI_RC_ERROR_NONE;
}


/*--------------------------------------------------------------------------
	OctTransApiTcpClose
----------------------------------------------------------------------------*/
int			OctTransApiTcpClose(
	tOCTTRANSAPI_HANDLE	f_hTransport )
{
	int				iRc = cOCTTRANSAPI_RC_ERROR_NONE;
	tPTRANSAPI_TCP_SOCKET	pSocket;

	if( f_hTransport == NULL )
		return cOCTTRANSAPI_RC_ERROR_PARAM;

	pSocket = (tPTRANSAPI_TCP_SOCKET)f_hTransport;

	switch( pSocket->ulType )
	{
		case cTRANSAPI_TCP_SOCKET_TYPE_ENUM_TCP		:
			close( pSocket->Data.Tcp.iSocket );
			pSocket->Data.Tcp.iSocket = -1;
			break;

#ifdef OCTTRANSAPI_OPT_SELECT

		case cTRANSAPI_TCP_SOCKET_TYPE_ENUM_LOOPBACK	:
			close( pSocket->Data.Loopback.iReadSocket );
			close( pSocket->Data.Loopback.iWriteSocket );
			pSocket->Data.Loopback.iReadSocket = -1;
			pSocket->Data.Loopback.iWriteSocket = -1;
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
	OctTransApiTcpSend
----------------------------------------------------------------------------*/
tOCT_INT32	OctTransApiTcpSend(
			tOCTTRANSAPI_HANDLE			f_hTransport,
			tOCTTRANSAPI_CONTEXT		f_pRemoteTcpAddress,
			void *						f_pBuffer,
			unsigned int				f_ulBufferLength )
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
					pSocket->Data.Tcp.iSocket,
					f_pBuffer,
					f_ulBufferLength,
					0 );

		}
		break;

#ifdef OCTTRANSAPI_OPT_SELECT
	case cTRANSAPI_TCP_SOCKET_TYPE_ENUM_LOOPBACK	:
			iRc = send (	pSocket->Data.Loopback.iWriteSocket,
							f_pBuffer,
							f_ulBufferLength,
					  		0 );
			break;
#endif /* OCTTRANSAPI_OPT_SELECT */
	}

	if( iRc < 0)
	{
		switch( iRc )
		{
			case ENETRESET:
			case ECONNRESET:
			case EADDRNOTAVAIL:
			case EDESTADDRREQ:
			case ETIMEDOUT:
				iRc = cOCTTRANSAPI_RC_ERROR_TRANSPORT;
				break;
			default:
				iRc = cOCTTRANSAPI_RC_ERROR_PORTING;
				break;
		}
	}

	return iRc;
}

/*--------------------------------------------------------------------------
	OctTransApiTcpRecv
----------------------------------------------------------------------------*/
tOCT_INT32	OctTransApiTcpRecv(
	tOCTTRANSAPI_HANDLE	f_hTransport,
	unsigned int			f_ulTimeoutMs,
	void *					f_pBuffer,
	unsigned int			f_ulMaxBufferLength )
{
	int				iRc = cOCTTRANSAPI_RC_ERROR_NONE;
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

				unsigned int ulCumulDataLength;
				void * pBuffer = f_pBuffer;
				size_t len = (size_t)f_ulMaxBufferLength;

				/* Adjust the timeout if different */
				if ( pSocket->Data.Tcp.ulTimeout != f_ulTimeoutMs )
				{
					int iOptVal = (cOCTTRANSAPI_TIMEOUT_FOREVER == f_ulTimeoutMs) ? 0 : f_ulTimeoutMs;

					setsockopt( pSocket->Data.Tcp.iSocket, SOL_SOCKET, SO_RCVTIMEO, (char*)&iOptVal, sizeof(iOptVal) );
					pSocket->Data.Tcp.ulTimeout = f_ulTimeoutMs;
				}

				for( ulCumulDataLength = 0; ulCumulDataLength < f_ulMaxBufferLength;  )
				{
					iRc = recv( pSocket->Data.Tcp.iSocket,
								pBuffer,
								len,
								0 );

					if( 0 < iRc )
					{
						/* Get ready for following data */
						ulCumulDataLength += iRc;
						pBuffer += iRc;
						len		-= iRc;

						/* Should test tOCTTRANSAPI_TCP_OPEN.fRecvByPacket and break */

					}
					else if ( iRc == 0 )
					{
						/* Connection close by peer */
						iRc = cOCTTRANSAPI_RC_ERROR_TRANSPORT;
						break;
					}
					else
					{
						switch( errno )
						{
							case ENETRESET:
							case ECONNRESET:
							case EADDRNOTAVAIL:
							case EDESTADDRREQ:
								iRc = cOCTTRANSAPI_RC_ERROR_TRANSPORT;
								break;

							case ETIMEDOUT:
							case EWOULDBLOCK:	/* Timeout */
								iRc =0;
								break;

							default:
								iRc = cOCTTRANSAPI_RC_ERROR_PORTING;
								break;
						}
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
			{
				iRc = recv ( 	pSocket->Data.Loopback.iReadSocket,
								f_pBuffer,
								f_ulMaxBufferLength,
								0 );
				if( iRc < 0 )
				{
					switch( errno )
					{
						case ENETRESET:
						case ECONNRESET:
						case EADDRNOTAVAIL:
						case EDESTADDRREQ:
							iRc = cOCTTRANSAPI_RC_ERROR_TRANSPORT;
							break;

						case ETIMEDOUT:
						case EWOULDBLOCK:	/* Timeout */
							iRc =0;
							break;

						default:
							iRc = cOCTTRANSAPI_RC_ERROR_PORTING;
							break;
					}
				}
			}
			break;
#endif /* OCTTRANSAPI_OPT_SELECT */

	}


	return iRc;
}


#ifdef OCTTRANSAPI_OPT_SELECT
/*--------------------------------------------------------------------------
	OctTransApiTcpLoopbackOpen
----------------------------------------------------------------------------*/
int OctTransApiTcpLoopbackOpen(
	tOCTTRANSAPI_CONTEXT	f_Context,
	tOCTTRANSAPI_HANDLE	*f_phTransport )
{
	tPTRANSAPI_TCP_SOCKET	pSocket;
	int				sv[2];


	pSocket = (tPTRANSAPI_TCP_SOCKET)malloc(sizeof(*pSocket));
	memset( pSocket, 0x0, sizeof(*pSocket) );

	pSocket->ulType = cTRANSAPI_TCP_SOCKET_TYPE_ENUM_LOOPBACK;

	if ( socketpair( PF_LOCAL, SOCK_DGRAM, 0, sv ) < 0 )
	{
		free ( pSocket );
		return cOCTTRANSAPI_RC_ERROR_PORTING;
	}
	
	pSocket->Data.Loopback.iReadSocket	= sv[0];
	pSocket->Data.Loopback.iWriteSocket	= sv[1];

	*f_phTransport = pSocket;

	return cOCTTRANSAPI_RC_ERROR_NONE;
}

/*--------------------------------------------------------------------------
	OctTransApiTcpSelect
----------------------------------------------------------------------------*/
int			OctTransApiTcpSelect(
	tOCTTRANSAPI_CONTEXT	f_Context,
	unsigned int			f_ulTimeoutMs,
	unsigned int			f_ulTransportCnt,
	tOCTTRANSAPI_HANDLE	f_ahTransport[],
	unsigned int			f_aulState[] )
{
	int				iRc = cOCTTRANSAPI_RC_ERROR_NONE;
	unsigned int	ulIndex;
	tPTRANSAPI_TCP_SOCKET	pSocket;
	fd_set			rfds;
	struct timeval	tv = { f_ulTimeoutMs / 1000, (f_ulTimeoutMs % 1000) * 1000 };

	FD_ZERO(&rfds);

	for ( ulIndex=0; ulIndex<f_ulTransportCnt;ulIndex++ )
	{
		pSocket = (tPTRANSAPI_TCP_SOCKET)f_ahTransport[ulIndex];

		/* Set FD in preparation of select operation */
		FD_SET(pSocket->Data.iSelectableSocket, &rfds);
	}

	iRc = select(	FD_SETSIZE,
					&rfds, NULL, NULL,
					cOCTTRANSAPI_TIMEOUT_FOREVER == f_ulTimeoutMs ? NULL : &tv );

	if( iRc < 0 )
		iRc = cOCTTRANSAPI_RC_ERROR_TRANSPORT;
	else
	{
		for ( ulIndex=0; ulIndex<f_ulTransportCnt;ulIndex++ )
		{
			pSocket = (tPTRANSAPI_TCP_SOCKET)f_ahTransport[ulIndex];

			/* Set FD in preparation of select operation */
			f_aulState[ulIndex] =	FD_ISSET(pSocket->Data.iSelectableSocket, &rfds) ?
										cOCTTRANSAPI_TCP_SELECT_STATE_RECV :
										cOCTTRANSAPI_TCP_SELECT_STATE_NONE ;
		}
	}

	return iRc;
}


#endif /* OCTTRANSAPI_OPT_SELECT */
#endif /* __linux__ */

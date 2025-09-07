#ifndef WIN32
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: TRANSPORT.c

Copyright (c) 2015 Octasic Inc. All rights reserved.

Description: ETH linux porting transport

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release. 

Release: Vocallo Software Development Kit OCTVOC-02.01.10-B5-PR (2015/09/03)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <linux/if.h>
#include <linux/if_packet.h>
#include <linux/if_ether.h>
#include <linux/if_arp.h>
#include <linux/filter.h>
#include <arpa/inet.h>
#include <errno.h>
#include <unistd.h>
#include <sys/sysctl.h>
#include <linux/sysctl.h>

/* Porting interface */
#include "../../../include/octtransapi_eth.h"

/*********************************  MACROS ************************************/
#ifndef mMIN
#define mMIN( a, b ) ((a>b)?b:a)
#endif

#ifndef cTRANSAPI_ETH_SEARCHED_INTERFACES 
#define cTRANSAPI_ETH_SEARCHED_INTERFACES		(32)
#endif


/*******************************  STRUCTURE ***********************************/
#define tTRANSAPI_ETH_SOCKET_TYPE_ENUM			tOCT_UINT32
#define cTRANSAPI_ETH_SOCKET_TYPE_RAW			(0)
#define cTRANSAPI_ETH_SOCKET_TYPE_LOOPBACK		(1)

typedef struct
{
	tTRANSAPI_ETH_SOCKET_TYPE_ENUM	ulType;

	union
	{
		struct
		{
			int iReadSocket;
			int iWriteSocket;
		} Loopback;

		struct
		{
			int iSocket;
			struct sockaddr_ll SocketLink;
			unsigned int ulTimeout;
			unsigned int fUseSelect;
            unsigned int fSleepOnRecv;
            unsigned int iSocketFlags;
		} Raw;

		int iSelectableSocket;

	} Data;

} tTRANSAPI_ETH_SOCKET, *tPTRANSAPI_ETH_SOCKET;

/****************************  USER INTERFACE *********************************/

/*--------------------------------------------------------------------------
	OctTransApiEthGetLocalMac
----------------------------------------------------------------------------*/
int OctTransApiEthGetLocalMac(
	void *				f_pTransportContext,
	unsigned			f_uiIndex,
	tOCTTRANSAPI_MAC_ADDRESS *f_pMacAddress )
{
	struct ifreq	InterfaceRequest;
	int				iInterfaceIndex;
	int				iSocket;
	unsigned		uiIndex = 0;

	/* Create socket. */
	iSocket = socket(PF_PACKET, SOCK_RAW, htons( ETH_P_ALL ));
	if ( iSocket < 0 )
	{
		return cOCTTRANSAPI_RC_ERROR_PORTING;
	}

	for (iInterfaceIndex = 0; iInterfaceIndex < cTRANSAPI_ETH_SEARCHED_INTERFACES; iInterfaceIndex++)
	{
		/* Get the interface name as the Os uses it */
		InterfaceRequest.ifr_ifindex = iInterfaceIndex;

		if ( 0 == ioctl(iSocket, SIOCGIFNAME, &InterfaceRequest) )
		{
			/* BRIDGE_PATCH 
			Filter out ethernet bridges for compatibility reason ...
			New API OctTransApiEthGetLocalMacByName should be use */
			if( 0 != memcmp( InterfaceRequest.ifr_name, "br", 2 ) )
			{
				/* Filter out non-ethernet interfaces */
				ioctl(iSocket, SIOCGIFHWADDR, &InterfaceRequest);

				if ( ARPHRD_ETHER == InterfaceRequest.ifr_hwaddr.sa_family )
				{
					if( uiIndex == f_uiIndex )
					{
						f_pMacAddress->abyReserved[0] = 0;
						f_pMacAddress->abyReserved[1] = 0;
						memcpy( f_pMacAddress->abyMacAddress, InterfaceRequest.ifr_hwaddr.sa_data, 6 );
						break;
					}
					uiIndex++;
				}
			}
		}
	}

	/* This socket is no longer needed */
	close( iSocket );

	/* Has the interface been found ? */
	if( cTRANSAPI_ETH_SEARCHED_INTERFACES == iInterfaceIndex )
	{
		return cOCTTRANSAPI_RC_ERROR_PORTING;
	}

	return cOCTTRANSAPI_RC_ERROR_NONE;
}



/*--------------------------------------------------------------------------
	OctTransApiEthGetLocalMacByName
----------------------------------------------------------------------------*/
int OctTransApiEthGetLocalMacByName(
	void *					f_pTransportContext,
	tOCT_INT8				*f_pszInterfaceName,
	tOCTTRANSAPI_MAC_ADDRESS *f_pMacAddress )
{
	struct ifreq	InterfaceRequest;
	int				iInterfaceIndex;
	int				iSocket;

	if( f_pszInterfaceName == NULL )
		return cOCTTRANSAPI_RC_ERROR_PARAM;

	/* Create socket. */
	iSocket = socket(PF_PACKET, SOCK_RAW, htons( ETH_P_ALL ));
	if ( iSocket < 0 )
	{
		return cOCTTRANSAPI_RC_ERROR_PORTING;
	}

	for (iInterfaceIndex = 0; iInterfaceIndex < cTRANSAPI_ETH_SEARCHED_INTERFACES; iInterfaceIndex++)
	{
		/* Get the interface name as the Os uses it */
		InterfaceRequest.ifr_ifindex = iInterfaceIndex;

		if ( 0 == ioctl(iSocket, SIOCGIFNAME, &InterfaceRequest) )
		{
			if( 0 == strcmp( InterfaceRequest.ifr_name, f_pszInterfaceName ) )
			{
				/* Filter out non-ethernet interfaces */
				ioctl(iSocket, SIOCGIFHWADDR, &InterfaceRequest);

				if ( ARPHRD_ETHER == InterfaceRequest.ifr_hwaddr.sa_family )
				{
					f_pMacAddress->abyReserved[0] = 0;
					f_pMacAddress->abyReserved[1] = 0;
					memcpy( f_pMacAddress->abyMacAddress, InterfaceRequest.ifr_hwaddr.sa_data, 6 );
					break;
				}
			}
		}
	}

	/* This socket is no longer needed */
	close( iSocket );

	/* Has the interface been found ? */
	if( cTRANSAPI_ETH_SEARCHED_INTERFACES == iInterfaceIndex )
	{
		return cOCTTRANSAPI_RC_ERROR_TRANSPORT;
	}

	return cOCTTRANSAPI_RC_ERROR_NONE;
}


/*--------------------------------------------------------------------------
	_TransApiEthOpen
----------------------------------------------------------------------------*/
static tOCT_INT32	_TransApiEthOpen( tOCTTRANSAPI_CONTEXT f_Context,
							   tPOCTTRANSAPI_ETH_OPEN f_pParm,
							   tOCT_INT8	*f_pszInterfaceName,
							   tOCTTRANSAPI_HANDLE *f_phTransport )
{
	tPTRANSAPI_ETH_SOCKET			pSocket;
	struct ifreq			InterfaceRequest;
	int						iInterfaceIndex;
	static unsigned int		l_ulMinRxBufferSize = 0;
	static unsigned int		l_lRxDefaultBufferSize = 0;

#ifndef OCTTRANSAPI_OPT_SELECT
	/* Test for compiler options */
	if( f_pParm->fUseSelect )
		return cOCTTRANSAPI_RC_ERROR_PORTING;
#endif /* OCTTRANSAPI_OPT_SELECT */


    /* Make sure that the maximum receive buffer size is big enough */
    if( l_ulMinRxBufferSize < f_pParm->ulMinRxBufferSize  )
	{
        int lValue;
        tOCT_BOOL32 fUseSysCtl=cOCT_TRUE;

        FILE *pfileProcSysNet = fopen( "/proc/sys/net/core/rmem_max", "r");
        if( pfileProcSysNet )
        {
            if( fscanf( pfileProcSysNet, "%ld", &lValue ) == 1 )
            {
                if( lValue < (int)f_pParm->ulMinRxBufferSize )
                {
                    fclose( pfileProcSysNet );

                    pfileProcSysNet = fopen( "/proc/sys/net/core/rmem_max", "w");
                    if( pfileProcSysNet && ( fprintf( pfileProcSysNet, "%d", f_pParm->ulMinRxBufferSize ) > 0 ) )
                        fUseSysCtl=cOCT_FALSE;
                }
                else
                    fUseSysCtl=cOCT_FALSE;
            }
        }
        if( pfileProcSysNet )
            fclose( pfileProcSysNet );

        /* Test if have to use old way */
        if( fUseSysCtl )
        {

            int sysctl_args[] = { CTL_NET, NET_CORE,NET_CORE_RMEM_MAX };
            size_t iOptLen=sizeof( int );

            if (sysctl ( sysctl_args,
                          sizeof (sysctl_args) / sizeof (sysctl_args[0]),
                          (void *)&lValue, &iOptLen, (void *)NULL, 0) < 0)
                return cOCTTRANSAPI_RC_ERROR_PORTING;

            if( lValue < (int)f_pParm->ulMinRxBufferSize )
            {
                lValue = (int)f_pParm->ulMinRxBufferSize;
                iOptLen=sizeof( int );

                if (sysctl ( sysctl_args,
                          sizeof (sysctl_args) / sizeof (sysctl_args[0]),
                          (void *)NULL, 0, (void *)&lValue, iOptLen) < 0)
                    return cOCTTRANSAPI_RC_ERROR_PORTING;
            }

        }

        l_ulMinRxBufferSize = f_pParm->ulMinRxBufferSize;

	}


	if( l_lRxDefaultBufferSize == 0 )
	{
        tOCT_BOOL32 fUseSysCtl=cOCT_TRUE;

        FILE *pfileProcSysNet = fopen( "/proc/sys/net/core/rmem_default", "r");
        if( pfileProcSysNet )
        {
            if( fscanf( pfileProcSysNet, "%ld", &l_lRxDefaultBufferSize ) == 1 )
                fUseSysCtl=cOCT_FALSE;

            fclose( pfileProcSysNet );
        }

        /* Test if have to use old way */
        if( fUseSysCtl )
        {

            /* Read default buffer size */
            int sysctl_args[] = { CTL_NET, NET_CORE,NET_CORE_RMEM_DEFAULT };
            size_t iOptLen=sizeof( int );

            if (sysctl ( sysctl_args,
                          sizeof (sysctl_args) / sizeof (sysctl_args[0]),
                          (void *)&l_lRxDefaultBufferSize, &iOptLen, (void *)NULL, 0) < 0)
                return cOCTTRANSAPI_RC_ERROR_PORTING;
        }
	}

	/* Create socket */
	pSocket = (tPTRANSAPI_ETH_SOCKET)malloc( sizeof(*pSocket) );
	memset( pSocket, 0, sizeof(*pSocket));

	pSocket->ulType = cTRANSAPI_ETH_SOCKET_TYPE_RAW;

	/* Create socket. */
	/* BRIDGE_PATCH 
	pSocket->Data.Raw.iSocket = socket(PF_PACKET, SOCK_RAW, htons( f_pParms->usEtherType )); */
	pSocket->Data.Raw.iSocket = socket(PF_PACKET, SOCK_RAW, htons( ETH_P_ALL ));
	

	if ( pSocket->Data.Raw.iSocket < 0 )
	{
		free(pSocket);
		return cOCTTRANSAPI_RC_ERROR_TRANSPORT;
	}

	for (iInterfaceIndex = 0; iInterfaceIndex < cTRANSAPI_ETH_SEARCHED_INTERFACES; iInterfaceIndex++)
	{
		/* Get the interface name as the Os uses it */
		InterfaceRequest.ifr_ifindex = iInterfaceIndex;

		if ( 0 == ioctl(pSocket->Data.Raw.iSocket, SIOCGIFNAME, &InterfaceRequest) )
		{
			/* BRIDGE_PATCH Filter out ethernet bridges */
			if( ( ( f_pszInterfaceName == NULL ) && ( 0 != memcmp( InterfaceRequest.ifr_name, "br", 2 ) ) ) ||
				( ( f_pszInterfaceName != NULL ) && ( 0 == strcmp( InterfaceRequest.ifr_name, f_pszInterfaceName ) ) ) )
			{
				/* Filter out non-ethernet interfaces */
				ioctl(pSocket->Data.Raw.iSocket, SIOCGIFHWADDR, &InterfaceRequest);

				if ( ARPHRD_ETHER == InterfaceRequest.ifr_hwaddr.sa_family )
				{
					/* Verify if this is the desired Mac Address */
					if( ( f_pszInterfaceName == NULL ) && ( 0 == memcmp(f_pParm->MacAddress.abyMacAddress, InterfaceRequest.ifr_hwaddr.sa_data, 6) ) )
						break;
					else if( f_pszInterfaceName != NULL )
					{
						memcpy( f_pParm->MacAddress.abyMacAddress, InterfaceRequest.ifr_hwaddr.sa_data, 6);
						break;
					}
				}
			}
		}
	}

	/* Has the interface been found ? */
	if( cTRANSAPI_ETH_SEARCHED_INTERFACES == iInterfaceIndex )
	{
		close( pSocket->Data.Raw.iSocket );
		free( pSocket );
		return cOCTTRANSAPI_RC_ERROR_PORTING;
	}

	/* Get the socket flags. */
    pSocket->Data.Raw.iSocketFlags = fcntl( pSocket->Data.Raw.iSocket, F_GETFL, 0 );
    if ( pSocket->Data.Raw.iSocketFlags < 0 )
	{
		close( pSocket->Data.Raw.iSocket );
		free( pSocket );
		return cOCTTRANSAPI_RC_ERROR_PORTING;
	}

#ifdef OCTTRANSAPI_OPT_SELECT
	/* Set socket to non-blocking mode. */
	if( f_pParm->fUseSelect )
	{
        pSocket->Data.Raw.iSocketFlags |= O_NONBLOCK;
        if( fcntl( pSocket->Data.Raw.iSocket, F_SETFL, pSocket->Data.Raw.iSocketFlags ) < 0 )
		{
			close( pSocket->Data.Raw.iSocket );
			free( pSocket );
			return cOCTTRANSAPI_RC_ERROR_PORTING;
		}
        /* Select will reset this flag */
        pSocket->Data.Raw.fSleepOnRecv=cOCT_TRUE;
	}
#endif
	if( !f_pParm->fUseSelect )
	{
		/* Set blocking socket */
        pSocket->Data.Raw.iSocketFlags &= ~O_NONBLOCK;

        if ( fcntl( pSocket->Data.Raw.iSocket, F_SETFL, pSocket->Data.Raw.iSocketFlags ) < 0 )
		{
			close( pSocket->Data.Raw.iSocket );
			free( pSocket );
			return cOCTTRANSAPI_RC_ERROR_PORTING;
		}
        pSocket->Data.Raw.fSleepOnRecv=cOCT_TRUE;
	}
	pSocket->Data.Raw.fUseSelect = (unsigned int)f_pParm->fUseSelect;
    pSocket->Data.Raw.ulTimeout = 0xCAFEDECA;

	/* Prepare the link layer socket address structure */
	pSocket->Data.Raw.SocketLink.sll_family   = PF_PACKET;
	/* BRIDGE_PATCH 
	pSocket->Data.Raw.SocketLink.sll_protocol = htons( f_pParms->usEtherType ); */
	pSocket->Data.Raw.SocketLink.sll_protocol = htons( ETH_P_ALL );
	pSocket->Data.Raw.SocketLink.sll_ifindex  = iInterfaceIndex;
	pSocket->Data.Raw.SocketLink.sll_hatype   = ARPHRD_ETHER;
	pSocket->Data.Raw.SocketLink.sll_pkttype  = PACKET_OTHERHOST;
	pSocket->Data.Raw.SocketLink.sll_halen    = ETH_ALEN;

	/* Bind the socket to the interface and the protocol */
	if ( bind(	pSocket->Data.Raw.iSocket, ( struct sockaddr * )&pSocket->Data.Raw.SocketLink, sizeof( pSocket->Data.Raw.SocketLink ) ) < 0)
	{
		close( pSocket->Data.Raw.iSocket );
		free( pSocket );
		return cOCTTRANSAPI_RC_ERROR_TRANSPORT;
	}

	/* Chck if have to filter on Octasic PktHdr proto */
	/* BRIDGE_PATCH 
	if( (f_pParms->ulCtrlProtoType & ~cOCTPKT_HDR_FORMAT_PROTO_TYPE_LEN_MASK_CONTROL_PROTOCOL_TYPE_BIT_MASK) == 0 ) */
	{

		if( f_pParm->ulCtrlProtoType != cOCTPKT_HDR_CONTROL_PROTOCOL_TYPE_ENUM_NONE )
		{
			static struct sock_filter aFilterProto[]= {
				BPF_STMT(BPF_LD+BPF_H+BPF_ABS,12), /* Ethertype */
				BPF_JUMP(BPF_JMP+BPF_JEQ+BPF_K,0x5200,0,4),
				BPF_STMT(BPF_LD+BPF_B+BPF_ABS,16), /* Octasic Proto */
				BPF_STMT(BPF_ALU+BPF_AND+BPF_K,0x78),
				BPF_JUMP(BPF_JMP+BPF_JEQ+BPF_K,0x0,0,1),
				BPF_STMT(BPF_RET+BPF_K,-1), /* Keep packet */
				BPF_STMT(BPF_RET+BPF_K,0), /* Drop packet */
			};
			static struct sock_fprog aProgram = {.len=sizeof(aFilterProto)/sizeof(aFilterProto[0]), .filter = aFilterProto };

			aFilterProto[1].k = f_pParm->usEtherType;
			aFilterProto[4].k = f_pParm->ulCtrlProtoType << 3;

			/* Apply the packet filter */
			if ( setsockopt(pSocket->Data.Raw.iSocket, SOL_SOCKET, SO_ATTACH_FILTER, &aProgram, sizeof(aProgram)) < 0)
			{
				close( pSocket->Data.Raw.iSocket );
				free( pSocket );
				return cOCTTRANSAPI_RC_ERROR_TRANSPORT;
			}
		}
		else
		{
			static struct sock_filter aFilterNoProto[]= {
				BPF_STMT(BPF_LD+BPF_H+BPF_ABS,12), /* Ethertype */
				BPF_JUMP(BPF_JMP+BPF_JEQ+BPF_K,0x5200,0,1),
				BPF_STMT(BPF_RET+BPF_K,-1), /* Keep packet */
				BPF_STMT(BPF_RET+BPF_K,0), /* Drop packet */
			};
			static struct sock_fprog aProgram = {.len=sizeof(aFilterNoProto)/sizeof(aFilterNoProto[0]), .filter = aFilterNoProto };

			aFilterNoProto[1].k = f_pParm->usEtherType;

			/* Apply the packet filter */
			if ( setsockopt(pSocket->Data.Raw.iSocket, SOL_SOCKET, SO_ATTACH_FILTER, &aProgram, sizeof(aProgram)) < 0)
			{
				close( pSocket->Data.Raw.iSocket );
				free( pSocket );
				return cOCTTRANSAPI_RC_ERROR_TRANSPORT;
			}

		}
	}

	/* Set buffer size if need more than default */
	if( f_pParm->ulMinRxBufferSize > l_lRxDefaultBufferSize )
	{
		int iLen = f_pParm->ulMinRxBufferSize;

		if ( setsockopt(pSocket->Data.Raw.iSocket, SOL_SOCKET, SO_RCVBUF, &iLen, sizeof(int)) < 0)
		{
			close( pSocket->Data.Raw.iSocket );
			free( pSocket );
			return cOCTTRANSAPI_RC_ERROR_TRANSPORT;
		}

	}
	*f_phTransport = pSocket;

	return cOCTTRANSAPI_RC_ERROR_NONE;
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
	EthOpen.ulMinRxBufferSize = f_pParm->ulMinRxBufferSize;
    EthOpen.fUseSelect        = f_pParm->fUseSelect;

	iRc = _TransApiEthOpen( f_Context, &EthOpen, f_pParm->pszInterfaceName, f_phTransport );

	if( iRc == cOCTTRANSAPI_RC_ERROR_NONE )
	{
		memcpy( &f_pParm->MacAddress, &EthOpen.MacAddress, sizeof( f_pParm->MacAddress ));
	}
	return iRc;
}


/*--------------------------------------------------------------------------
	OctTransApiEthGetPrimitiveHandle
----------------------------------------------------------------------------*/
int	OctTransApiEthGetPrimitiveHandle( tOCTTRANSAPI_HANDLE		f_hTransport )
{
	tPTRANSAPI_ETH_SOCKET	pSocket;

	if( f_hTransport == NULL )
		return cOCTTRANSAPI_RC_ERROR_PARAM;

	pSocket = (tPTRANSAPI_ETH_SOCKET)f_hTransport;

	switch( pSocket->ulType )
	{
		case cTRANSAPI_ETH_SOCKET_TYPE_RAW		:
			{

				return( pSocket->Data.Raw.iSocket );
			}
			break;
		case cTRANSAPI_ETH_SOCKET_TYPE_LOOPBACK	:
			{
				return( pSocket->Data.Loopback.iReadSocket );
			}
			break;
	}

	return cOCTTRANSAPI_RC_ERROR_PARAM;
}

/*--------------------------------------------------------------------------
	OctTransApiEthClose
----------------------------------------------------------------------------*/
int			OctTransApiEthClose(
	void *				f_hTransport )
{
	int				iRc = 0;
	tPTRANSAPI_ETH_SOCKET	pSocket;

	if( f_hTransport == NULL )
		return cOCTTRANSAPI_RC_ERROR_PARAM;

	pSocket = (tPTRANSAPI_ETH_SOCKET)f_hTransport;

	switch( pSocket->ulType )
	{
		case cTRANSAPI_ETH_SOCKET_TYPE_RAW		:
			close( pSocket->Data.Raw.iSocket );
			pSocket->Data.Raw.iSocket = -1;
			break;
#ifdef OCTTRANSAPI_OPT_SELECT
		case cTRANSAPI_ETH_SOCKET_TYPE_LOOPBACK	:
			close( pSocket->Data.Loopback.iReadSocket );
			close( pSocket->Data.Loopback.iWriteSocket );
			pSocket->Data.Loopback.iReadSocket = -1;
			pSocket->Data.Loopback.iWriteSocket = -1;
			break;
#endif /* OCTTRANSAPI_OPT_SELECT */
		default :
			iRc = cOCTTRANSAPI_RC_ERROR_PORTING;
			break;
	}

	if ( 0 == iRc )
	{
		free( pSocket );
	}
	return iRc;
}

/*--------------------------------------------------------------------------
	OctTransApiEthSend
----------------------------------------------------------------------------*/
int			OctTransApiEthSend(
	void *				f_hTransport,
	void *				f_pTransportRemoteContext,
	void *				f_pBuffer,
	unsigned int		f_ulBufferLength )
{
	int				iRc = 0;
	tPTRANSAPI_ETH_SOCKET	pSocket;

	if( f_hTransport == NULL )
		return cOCTTRANSAPI_RC_ERROR_PARAM;

	pSocket = (tPTRANSAPI_ETH_SOCKET)f_hTransport;

	switch( pSocket->ulType )
	{
		case cTRANSAPI_ETH_SOCKET_TYPE_RAW		:
			iRc = sendto (	pSocket->Data.Raw.iSocket,
							f_pBuffer,
							f_ulBufferLength,
							0,
							(struct sockaddr *)&pSocket->Data.Raw.SocketLink,
							sizeof(pSocket->Data.Raw.SocketLink) );
							
#ifdef OCTTRANSAPI_OPT_SELECT
			if( iRc < 0 )
			{
				/* Test if socket would block */
				if( pSocket->Data.Raw.fUseSelect && 
					(( pSocket->Data.Raw.iSocketFlags & O_NONBLOCK ) == O_NONBLOCK ) &&
					(( errno == EAGAIN ) || ( errno == EWOULDBLOCK )) )
				{
					fd_set			sfds;
					int 			nfds = 0;
					int				iRcSel = 0;
					/* Allow MAX 1ms to send previous packet */
					struct timeval	tv = { 0, 1000 };	
					FD_ZERO(&sfds);
					FD_SET(pSocket->Data.Raw.iSocket, &sfds);
					
					nfds = pSocket->Data.Raw.iSocket;
					iRcSel = select( nfds+1, NULL, &sfds, NULL, &tv );
					if( iRcSel < 0) 
						return cOCTTRANSAPI_RC_ERROR_PORTING;
						
					if (FD_ISSET(pSocket->Data.Raw.iSocket, &sfds)) 
						iRc = sendto (	pSocket->Data.Raw.iSocket,
										f_pBuffer,
										f_ulBufferLength,
										0,
										(struct sockaddr *)&pSocket->Data.Raw.SocketLink,
										sizeof(pSocket->Data.Raw.SocketLink) );
				}
			}
#endif /* OCTTRANSAPI_OPT_SELECT */
			break;
#ifdef OCTTRANSAPI_OPT_SELECT
		case cTRANSAPI_ETH_SOCKET_TYPE_LOOPBACK	:
			iRc = send (	pSocket->Data.Loopback.iWriteSocket,
							f_pBuffer,
							f_ulBufferLength,
					  		0 );
			break;
#endif /* OCTTRANSAPI_OPT_SELECT */
		default								:
			iRc = cOCTTRANSAPI_RC_ERROR_PORTING;
			break;
	}

	return iRc;
}

/*--------------------------------------------------------------------------
	OctTransApiEthRecv
----------------------------------------------------------------------------*/
int			OctTransApiEthRecv(
	void *				f_hTransport,
	unsigned int		f_ulTimeoutMs,
	void *				f_pBuffer,
	unsigned int		f_ulMaxBufferLength )
{
	int				iRc = 0;
	tPTRANSAPI_ETH_SOCKET	pSocket;

	if( f_hTransport == NULL )
		return cOCTTRANSAPI_RC_ERROR_PARAM;

	pSocket = (tPTRANSAPI_ETH_SOCKET)f_hTransport;


	switch( pSocket->ulType )
	{
		case cTRANSAPI_ETH_SOCKET_TYPE_RAW		:
			{
				socklen_t			FromLen;
				FromLen = (socklen_t)sizeof( pSocket->Data.Raw.SocketLink );

#ifdef OCTTRANSAPI_OPT_SELECT
                /* Adjust the timeout if different */
                if ( pSocket->Data.Raw.fSleepOnRecv &&
                     (pSocket->Data.Raw.ulTimeout != f_ulTimeoutMs ))
                {
                    struct timeval timeout;

                    if( cOCTTRANSAPI_TIMEOUT_FOREVER == f_ulTimeoutMs )
                    {
                        timeout.tv_sec = 0xFFFFFFFF;
                        timeout.tv_usec = 0;
                    }
                    else if( 0 == f_ulTimeoutMs ) /* Can't be 0 */
                    {
                        timeout.tv_sec = 0;
                        timeout.tv_usec = 10;
                    }
                    else
                    {
                        timeout.tv_sec = f_ulTimeoutMs/1000;
                        timeout.tv_usec = f_ulTimeoutMs%1000;
                    }

                    setsockopt( pSocket->Data.Raw.iSocket, SOL_SOCKET, SO_RCVTIMEO, (char *)&timeout, sizeof(timeout) );
                    pSocket->Data.Raw.ulTimeout = f_ulTimeoutMs;

                    /* Set socket blocking mode. if have to*/
                    if( pSocket->Data.Raw.fUseSelect &&
                       ( ( pSocket->Data.Raw.iSocketFlags & O_NONBLOCK ) == O_NONBLOCK ) )
                    {
                        pSocket->Data.Raw.iSocketFlags &= ~O_NONBLOCK;

                        if ( fcntl( pSocket->Data.Raw.iSocket, F_SETFL, pSocket->Data.Raw.iSocketFlags ) < 0 )
                            return cOCTTRANSAPI_RC_ERROR_PORTING;
                    }

                }
#endif

                while( iRc == 0 )
                {
                    iRc = recvfrom( pSocket->Data.Raw.iSocket,
								f_pBuffer,
								f_ulMaxBufferLength,
								0,
								(struct sockaddr *)&pSocket->Data.Raw.SocketLink,
								&FromLen );

                    if( ( iRc == -1 ) && pSocket->Data.Raw.fSleepOnRecv )
                    {
                        if(( errno == EAGAIN ) ||
                           ( errno == EWOULDBLOCK ) )
                            iRc =0;
                    }

                    if( cOCTTRANSAPI_TIMEOUT_FOREVER != f_ulTimeoutMs )
                        break;
                }

			}
			break;
		case cTRANSAPI_ETH_SOCKET_TYPE_LOOPBACK	:
			{
				iRc = recv ( 	pSocket->Data.Loopback.iReadSocket,
								f_pBuffer,
								f_ulMaxBufferLength,
								0 );
			}
			break;
	}

	return iRc;
}

#ifdef OCTTRANSAPI_OPT_SELECT

/*--------------------------------------------------------------------------
	OctTransApiEthLoopbackOpen
----------------------------------------------------------------------------*/
int OctTransApiEthLoopbackOpen(
	void *				f_pTransportContext,
	void **				f_phTransport )
{
	int				sv[2];
	tPTRANSAPI_ETH_SOCKET	pSocket;

	if( f_phTransport == NULL )
		return cOCTTRANSAPI_RC_ERROR_PARAM;

	pSocket = (tPTRANSAPI_ETH_SOCKET)malloc(sizeof(*pSocket));
	memset( pSocket, 0x0, sizeof(*pSocket) );

	pSocket->ulType = cTRANSAPI_ETH_SOCKET_TYPE_LOOPBACK;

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
	OctTransApiEthSelect
----------------------------------------------------------------------------*/
int			OctTransApiEthSelect(
	void *				f_pTransportContext,
	unsigned int		f_ulTimeoutMs,
	unsigned int		f_ulTransportCnt,
	void *				f_ahTransport[],
	unsigned int		f_aulState[] )
{
	fd_set			rfds;
	struct timeval	tv = { f_ulTimeoutMs / 1000, (f_ulTimeoutMs % 1000) * 1000 };
	unsigned int	ulIndex;
	tPTRANSAPI_ETH_SOCKET	pSocket;
	int 			iRc;

	FD_ZERO(&rfds);

	for ( ulIndex=0; ulIndex<f_ulTransportCnt;ulIndex++ )
	{
		pSocket = (tPTRANSAPI_ETH_SOCKET)f_ahTransport[ulIndex];

        if( pSocket->ulType == cTRANSAPI_ETH_SOCKET_TYPE_RAW )
        {
            /* test if should use select */
            if( !pSocket->Data.Raw.fUseSelect )
                return cOCTTRANSAPI_RC_ERROR_PORTING;

            /* test if did recv before select */
            if( pSocket->Data.Raw.fSleepOnRecv &&
               ( ( pSocket->Data.Raw.iSocketFlags & O_NONBLOCK ) != O_NONBLOCK ) )
            {
                pSocket->Data.Raw.iSocketFlags |= O_NONBLOCK;

                if ( fcntl( pSocket->Data.Raw.iSocket, F_SETFL, pSocket->Data.Raw.iSocketFlags ) < 0 )
                    return cOCTTRANSAPI_RC_ERROR_PORTING;
            }

            pSocket->Data.Raw.fSleepOnRecv=cOCT_FALSE;
        }

		/* Set FD in preparation of select operation */
		FD_SET(pSocket->Data.iSelectableSocket, &rfds);
	}

	iRc = select(	FD_SETSIZE,
					&rfds, NULL, NULL,
					cOCTTRANSAPI_TIMEOUT_FOREVER == f_ulTimeoutMs ? NULL : &tv );

	for ( ulIndex=0; ulIndex<f_ulTransportCnt;ulIndex++ )
	{
		pSocket = (tPTRANSAPI_ETH_SOCKET)f_ahTransport[ulIndex];

		/* Set FD in preparation of select operation */
		f_aulState[ulIndex] =	FD_ISSET(pSocket->Data.iSelectableSocket, &rfds) ?
									cOCTTRANSAPI_SELECT_STATE_RECV :
									cOCTTRANSAPI_SELECT_STATE_NONE ;
	}

	return iRc;
}


#endif /* OCTTRANSAPI_OPT_SELECT */
#endif /* WIN32 */

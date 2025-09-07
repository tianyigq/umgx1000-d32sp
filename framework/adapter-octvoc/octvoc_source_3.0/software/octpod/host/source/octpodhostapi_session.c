/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTPODHOSTAPI_SESSION.c

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Octasic System Development Framework OCTSYSTEM-02.02.00-B264 (2014/12/01)

$Revision: 6442 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/
#include <stdlib.h> 
#include <string.h> 
#include <stdio.h> 

#include "../../include/octpodapi.h"
#include "../../include/octpodapi_rc.h"
#include "../include/octpod_session.h"
#include "../local_include/octpodapi_transactions.h"

#include "../../../include/octdev_macro.h"
#include "../../../common/octtransapi/octtransapi_udp/include/octtransapi_udp.h"
#include "../../../common/octtransapi/octtransapi_tcp/include/octtransapi_tcp_default.h"

/*****************************  DEFINES	 *************************************/

#define cNUM_DISCOVERY_PACKETS	(3)

/*****************************  GLOBALS	 *************************************/

/*****************************  LOCAL FUNCTIONS	 *********************************/


/*****************************  FUNCTIONS	 *************************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiDiscover

	Description:	This function will search a given network interface for all
					reachable PODs.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 OctPodApiDiscover(						
								tPOCTPODAPI_DISCOVER_PARMS				f_pParms
								)
{
	tOCT_UINT32					ulRc = cOCTPODAPI_RC_OK;
	tOCTDEV_IP_ADDRESS			LocalIp;
	tOCTDEV_IP_ADDRESS			LocalNetmask;
	tOCTTRANSAPI_UDP_ADDRESS	BroadcastAddress;
	tOCTTRANSAPI_UDP_OPEN		UdpOpenParms;
	tOCTTRANSAPI_HANDLE			hUdpTransport;

	/* a blank IPv4 address and port */
	memset( &UdpOpenParms, 0, sizeof(UdpOpenParms) );

	/* Start by finding out who we are */
	if( OctTransApiUdpGetLocalAddress(	f_pParms->ulLocalHostIndex,
										&LocalIp,
										&LocalNetmask ) < 0 )
	{
		ulRc = cOCTPODAPI_RC_UDP_TRANSPORT_ERROR;
	}

	if( cOCTPODAPI_RC_OK == ulRc )
	{
		/* Use this local IP */
		if( OctTransApiUdpOpen( f_pParms->UdpContext, &UdpOpenParms, &hUdpTransport ) >=0 )
		{
			{
				tOCT_UINT32		ulIdentifier = mOCT_SWAP32_IF_LE(cOCTPOD_PROTO_IDENTIFIER);
				tOCT_UINT32		ulPacketCount;

				/* Get the broadcast address for this interface */
				BroadcastAddress.IpAddress.ulIpVersion		= LocalIp.ulIpVersion;
				BroadcastAddress.IpAddress.aulIpAddress[0]	= LocalIp.aulIpAddress[0] | ~LocalNetmask.aulIpAddress[0];
				BroadcastAddress.ulUdpPort					= cOCTPOD_TCP_PORT_DEFAULT;

				/* Send out the discovery packets */
				for(ulPacketCount = 0; ulPacketCount < cNUM_DISCOVERY_PACKETS; ulPacketCount++)
				{
					if( OctTransApiUdpSendTo(	hUdpTransport,
												&BroadcastAddress,
												&ulIdentifier,
												sizeof(ulIdentifier) ) < 0 )
					{
						ulRc = cOCTPODAPI_RC_UDP_TRANSPORT_ERROR;
						break;
					}
				}
			}

			/* Wait for responses to come in */
			if( cOCTPODAPI_RC_OK == ulRc )
			{
				/* Store all responses until we no longer have room for more or until we are done waiting */
				f_pParms->ulNumPods = 0;
				do
				{
#ifdef OCTTRANSAPI_OPT_SELECT
					unsigned int				ulState;
					int	iRc = OctTransApiUdpSelect(	f_pParms->UdpContext,
													f_pParms->ulTimeoutMs,
													1,
													&hUdpTransport,
													&ulState );
					if(	iRc == 1 && ulState == cOCTTRANSAPI_UDP_SELECT_STATE_RECV )
					{
#endif /* OCTTRANSAPI_OPT_SELECT */
						tOCTTRANSAPI_UDP_ADDRESS	RemoteUdpAddress;
						int nRxPacketSize = OctTransApiUdpRecvFrom(	hUdpTransport,
																	&RemoteUdpAddress,
																	f_pParms->ulTimeoutMs,
																	f_pParms->aPod[f_pParms->ulNumPods].szInfo,
																	sizeof(f_pParms->aPod[f_pParms->ulNumPods].szInfo) );

						if ( nRxPacketSize > 0 )
						{
							tOCT_UINT32 i;

							for( i = 0; i < f_pParms->ulNumPods; i++ )
							{
								/* Have we already received an answer from this pod? */
								if( memcmp(	&f_pParms->aPod[i].TcpAddress.IpAddress,
											&RemoteUdpAddress.IpAddress,
											sizeof(RemoteUdpAddress.IpAddress)) == 0)
									break;
							}

							/* Was there no other pod found at this IP address? */
							if( i >= f_pParms->ulNumPods )
							{
								/* On more pod was successfully discovered */

								/* The pod will have opened a server TCP socket on the same port number; copy verbatim */
								f_pParms->aPod[f_pParms->ulNumPods].TcpAddress.IpAddress = RemoteUdpAddress.IpAddress;
								f_pParms->aPod[f_pParms->ulNumPods].TcpAddress.ulTcpPort = RemoteUdpAddress.ulUdpPort;
								f_pParms->ulNumPods++;
							}
						}
						else if ( nRxPacketSize < 0 )
							iRc = cOCTPODAPI_RC_UDP_TRANSPORT_ERROR;
#ifdef OCTTRANSAPI_OPT_SELECT
					}
					else
					{
						/* Was there a transport error ? */
						if (iRc < 0)
						{
							ulRc = cOCTPODAPI_RC_UDP_TRANSPORT_ERROR;
						}
						else /* if iRc == 0) */
						{
							/* No receive event; this is not considered an error because
							   there could very well be no pod attached to the interface */
						}

						/* Stop receiving if we timed out or if there was an error */
						break;
					}
#endif /* OCTTRANSAPI_OPT_SELECT */
				} while ( f_pParms->ulNumPods < cOCTPOD_MAX_DISCOVERED_PODS );
			}

			OctTransApiUdpClose( hUdpTransport );
		}
		else
		{
			ulRc = cOCTPODAPI_RC_UDP_TRANSPORT_ERROR;
		}
	}

	return ulRc;
}
																			

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiSessGetSize

	Description:	This function must be called prior to any other function of
					the OctPodApi. The user application must allocate a block
					of memory of the returned size on behalf of OctPodApi.
					This function returns the size in bytes of the OctPodApi
					session context.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/


tOCT_UINT32 OctPodApiSessGetSize (						
								tPOCTPODAPI_SESS_GET_SIZE_PARMS				f_pParms
								)
{
	f_pParms->ulRequiredSize = 	sizeof(tOCTPODHOSTAPI_SESS);

	return( cOCTPODAPI_RC_OK );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiSessOpen

	Description:	This function must be called prior to any other function of
					the host OctPodApi. This function will initialize the
					provided OctPodApi session context, previously allocated
					to the size provided by OctPodHostApiSessGetSize. The TCP
					session context is assumed to have been appropriately
					initialized when this function is called.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiSessOpen(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_SESS_OPEN_PARMS				f_pParms
								)
{
	tPOCTPODHOSTAPI_SESS pSession = (tPOCTPODHOSTAPI_SESS)f_pSession;
	tOCT_UINT32	ulRc = cOCTPODAPI_RC_OK;

	mOCTTRANSAPI_TCP_OPEN_DEF( &pSession->TcpOpenParms );

	pSession->TcpOpenParms.pLocalContext	= f_pParms->pUserContext;
	pSession->TcpOpenParms.RemoteTcpAddress	= f_pParms->TcpAddress;
	pSession->TcpOpenParms.ulTimeoutMs		= f_pParms->ulTimeoutMs;

	if( OctTransApiTcpOpen( f_pParms->pUserContext, 
							&pSession->TcpOpenParms, 
							&pSession->hTcpTransport ) >= 0)
	{
		pSession->TransportContext = f_pParms->pUserContext;
	}
	else
	{
		ulRc = cOCTPODAPI_RC_TCP_TRANSPORT_ERROR;
	}

	return( ulRc );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiSessClose

	Description:	This function is used to terminate pod usage. Note that
	                this function will leave the SPI and GPIO pins in their
					current state. That is, the state of the SPI and GPIO
					interfaces prior to the call to OctPodApiSessOpen is _NOT_
					restored.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiSessClose(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_SESS_CLOSE_PARMS			f_pParms
								)
{
	tPOCTPODHOSTAPI_SESS pSession = (tPOCTPODHOSTAPI_SESS)f_pSession;
	tOCT_UINT32	ulRc = cOCTPODAPI_RC_OK;

	if( OctTransApiTcpClose( pSession->hTcpTransport ) < 0)
	{
		ulRc = cOCTPODAPI_RC_TCP_TRANSPORT_ERROR;
	}

	return( ulRc );
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTPODHOSTAPI.c

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Octasic System Development Framework OCTSYSTEM-02.02.00-B264 (2014/12/01)

$Revision: 10888 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "../../../include/octdev_macro.h"
#include "../../include/octpodapi.h"
#include "../../include/octpodapi_version.h"
#include "../../include/octpodapi_rc.h"
#include "../include/octpod_session.h"
#include "../local_include/octpodapi_transactions.h"


/*****************************  DEFINES	 *************************************/

#define mCOUNTOF(_x)	sizeof(_x)/sizeof(_x[0])
#define mMIN(a,b) ((a)<(b)?(a):(b))
#define mPORTING_2_LOCAL_RC( _PortingRc )													\
( (_PortingRc) == cOCTTRANSAPI_RC_ERROR_TRANSPORT	? cOCTPODAPI_RC_TCP_TRANSPORT_ERROR :	\
( (_PortingRc) <  0									? cOCTPODAPI_RC_TCP_PORTING_ERROR :		\
													  cOCTPODAPI_RC_OK ))
#define cOCT22XX_ID_CFG_REG_ADDRESS		0x9000F814
#define cOCT22XX_ID_CFG_REG_VALUE		0x00000007

#define cOCTPODAPI_TCP_TIMEOUT_VALUE	(5000)	/* the pod has 5000ms to answer */

/*****************************  GLOBALS	 *************************************/
#ifdef OCTTRANSAPI_TCP_OPT_SELECT 
#	error( OCTTRANSAPI_TCP_OPT_SELECT must NOT be defined )
#endif /* OCTTRANSAPI_TCP_OPT_SELECT */

/*****************************  LOCAL FUNCTIONS	 *********************************/

static tOCT_UINT32 _OctPodApiWaitAndProcessResponse (	tPOCTPODHOSTAPI_SESS	f_pSession,
														tPOCTPOD_PROTO_HEADER	f_pRequest,
														tPOCTPOD_PROTO_HEADER	f_pResponse,
														tOCT_UINT16				*f_pusResponseSize,
														tOCT_UINT32				f_ulTransactionId)
{
	tOCT_UINT32	ulRc = cOCTPODAPI_RC_OK;
	tOCT_INT32	iPortingRc;

	/* Receive the response header */
	iPortingRc = OctTransApiTcpRecv(f_pSession->hTcpTransport,
									cOCTPODAPI_TCP_TIMEOUT_VALUE,
									f_pResponse,
									sizeof(*f_pResponse) );
	ulRc = mPORTING_2_LOCAL_RC( iPortingRc );

	if( cOCTPODAPI_RC_OK == ulRc)
	{
		if(cOCTPOD_PROTO_IDENTIFIER != mOCT_SWAP32_IF_LE(f_pResponse->ulIdentifier) )
		{
			ulRc = cOCTPODAPI_RC_PROTOCOL_INVALID;
		}
	}
	
	if( cOCTPODAPI_RC_OK == ulRc)
	{
		if(	f_pRequest->usCommandId		!= f_pResponse->usCommandId ||
			f_ulTransactionId			!= f_pResponse->ulUser )
		{
			ulRc = cOCTPODAPI_RC_COMMAND_MISMATCH;
		}
	}

	if( cOCTPODAPI_RC_OK == ulRc)
	{
		tOCT_UINT16	usReportedRspSize = mOCT_SWAP16_IF_LE(f_pResponse->usPacketSize);

		/* Is the provided response buffer big enough? */
		if(usReportedRspSize <= *f_pusResponseSize)
		{
			iPortingRc = OctTransApiTcpRecv(	f_pSession->hTcpTransport,
												cOCTPODAPI_TCP_TIMEOUT_VALUE,
												f_pResponse + 1,
												usReportedRspSize - sizeof(*f_pResponse) );
			if( iPortingRc < 0 )
			{
				ulRc = mPORTING_2_LOCAL_RC( iPortingRc );
			}
			else
			{
				*f_pusResponseSize = iPortingRc + sizeof(*f_pResponse);
			}
		}
		else
		{
			/* Provided buffer is too small; Retrieve what we have room for */
			iPortingRc = OctTransApiTcpRecv(f_pSession->hTcpTransport,
											cOCTPODAPI_TCP_TIMEOUT_VALUE,
											f_pResponse + 1,
											*f_pusResponseSize - sizeof(*f_pResponse) );
			ulRc = mPORTING_2_LOCAL_RC( iPortingRc );

			/* Flush the stream so we don't loose sync */
			while( usReportedRspSize-- != 0 && ulRc == cOCTPODAPI_RC_OK )
			{
				tOCT_UINT8	byBuffer;
			
				iPortingRc = OctTransApiTcpRecv(f_pSession->hTcpTransport,
												cOCTPODAPI_TCP_TIMEOUT_VALUE,
												&byBuffer,
												1 );
				ulRc = mPORTING_2_LOCAL_RC( iPortingRc );
			}

			ulRc = cOCTPODAPI_RC_INTERNAL_ERROR;
		}
	}

	return ulRc;
}


static tOCT_UINT32 _OctPodApiRequestExecuteSingle (	tPOCTPODHOSTAPI_SESS	f_pSession,
													tPOCTPOD_PROTO_HEADER	f_pRequest,
													tOCT_UINT16				f_usRequestSize,
													tPOCTPOD_PROTO_HEADER	f_pResponse,
													tOCT_UINT16				*f_pusResponseSize)

{
	tPOCTPODHOSTAPI_SESS pSession = (tPOCTPODHOSTAPI_SESS)f_pSession;
	tOCT_UINT32	ulRc = cOCTPODAPI_RC_OK;
	tOCT_INT32	iPortingRc;

	f_pRequest->ulUser			= ++pSession->ulTransactionId;	/* Need not be swapped; returned verbatim by the pod */

	iPortingRc = OctTransApiTcpSend(pSession->hTcpTransport,
									pSession->TransportContext,
									f_pRequest,
									f_usRequestSize );
	ulRc = mPORTING_2_LOCAL_RC( iPortingRc );

	if( f_pResponse )
	{
		if( cOCTPODAPI_RC_OK == ulRc)
		{
			ulRc = _OctPodApiWaitAndProcessResponse (	pSession,
														f_pRequest,
														f_pResponse,
														f_pusResponseSize,
														pSession->ulTransactionId);
		}
	}

	return ulRc;
}

static tOCT_UINT32 _OctPodApiRequestExecute ( tPOCTPODAPI_SESS		f_pSession,
											  tOCT_UINT16			f_usCommandId,
											  tPOCTPOD_PROTO_HEADER	f_pRequest,
											  tOCT_UINT16			f_usRequestSize,
											  tPOCTPOD_PROTO_HEADER	f_pResponse,
											  tOCT_UINT16			*f_pusResponseSize)
{
	tPOCTPODHOSTAPI_SESS pSession = (tPOCTPODHOSTAPI_SESS)f_pSession;
	tOCT_UINT32	ulRc;

	/* Populate the request header */
	f_pRequest->ulIdentifier	= mOCT_SWAP32_IF_LE(cOCTPOD_PROTO_IDENTIFIER);
	f_pRequest->usCommandId		= mOCT_SWAP16_IF_LE(f_usCommandId);
	f_pRequest->usPacketSize	= mOCT_SWAP16_IF_LE(f_usRequestSize);
	f_pRequest->ulFlags			= mOCT_SWAP32_IF_LE(cOCTPOD_PROTO_CMD_TYPE_REQUEST);

	ulRc = _OctPodApiRequestExecuteSingle ( pSession, f_pRequest, f_usRequestSize, f_pResponse, f_pusResponseSize);

	/* If connection has been reset */
	if( ulRc == cOCTPODAPI_RC_TCP_TRANSPORT_ERROR )
	{
		/* Attempt to reconnect automatically */
		if( OctTransApiTcpClose( pSession->hTcpTransport ) >= 0)
		{
			ulRc = cOCTPODAPI_RC_OK;
		}

		if( cOCTPODAPI_RC_OK == ulRc )
		{
			if( OctTransApiTcpOpen( pSession->TransportContext, 
									&pSession->TcpOpenParms, 
									&pSession->hTcpTransport ) >= 0)
			{
				ulRc = cOCTPODAPI_RC_OK;
			}
			else
			{
				ulRc = cOCTPODAPI_RC_TCP_TRANSPORT_ERROR;
			}
		}

		if( cOCTPODAPI_RC_OK == ulRc )
		{
			ulRc = _OctPodApiRequestExecuteSingle ( pSession, f_pRequest, f_usRequestSize, f_pResponse, f_pusResponseSize);
		}
	}

	return ulRc;
}


/*****************************  FUNCTIONS	 *************************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiVersionGet

	Description:	This function is used to retreieve the Pod API version, as
	                well as the remote POD's embedded API version.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiVersionGet(
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_VERSION_GET_PARMS			f_pParms
								)
{
	tOCT_UINT32	ulRc = cOCTPODAPI_RC_OK;

	/* Parameter validation */
	if ( NULL == f_pParms )
	{
		return cOCTPODAPI_RC_BAD_PARAM;
	}

	strncpy( (char *)f_pParms->szVersion, "OctPodHostApi=" cOCTPODAPI_VERSION_STRING ";", sizeof(f_pParms->szVersion));

	if( NULL != f_pSession )
	{
		tOCTPOD_PROTO_VERSION_GET_REQ	Req;
		tPOCTPOD_PROTO_VERSION_GET_RSP	pRsp;
		tOCT_UINT8						abyRspBuff[sizeof(*pRsp) + sizeof(f_pParms->szVersion)];
		tOCT_UINT16						usResponseSize = sizeof(abyRspBuff);

		pRsp = (tPOCTPOD_PROTO_VERSION_GET_RSP)abyRspBuff;
		
		ulRc = _OctPodApiRequestExecute ( f_pSession,
										  cOCTPOD_PROTO_CMD_ID_VERSION_GET,
										  &Req.Header,		sizeof(Req),
										  &pRsp->Header,	&usResponseSize);

		if( cOCTPODAPI_RC_OK == ulRc )
		{
			strncat( (char *)f_pParms->szVersion, (char *)pRsp->szVersion, sizeof(f_pParms->szVersion) );
		}
	}
	
	return( ulRc );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiSpiTransaction

	Description:	This function requests that the POD performs a full duplex
	                SPI transaction to the provided device index.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiSpiTransaction(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_SPI_TRANSACTION_PARMS		f_pParms
								)
{
	tOCT_UINT32							ulRc = cOCTPODAPI_RC_OK;
	tPOCTPOD_PROTO_SPI_TRANSACTION_REQ	pReq;
	tPOCTPOD_PROTO_SPI_TRANSACTION_RSP	pRsp;
	tOCT_UINT8							abyBuff[sizeof(*pReq) + sizeof(f_pParms->ausData)];
	tOCT_UINT16							usResponseSize = sizeof(abyBuff);
	tOCT_UINT32							i;

	/* Parameter validation */
	if ( NULL == f_pSession || NULL == f_pParms ||
		f_pParms->ulNumWord == 0 || f_pParms->ulNumWord > mCOUNTOF(f_pParms->ausData)  )
	{
		return cOCTPODAPI_RC_BAD_PARAM;
	}

	pReq = (tPOCTPOD_PROTO_SPI_TRANSACTION_REQ)abyBuff;
	pRsp = (tPOCTPOD_PROTO_SPI_TRANSACTION_RSP)abyBuff;

	pReq->ulDeviceIndex = mOCT_SWAP32_IF_LE(f_pParms->ulDeviceIndex);

	for(i = 0; i < f_pParms->ulNumWord; i++)
	{
		pReq->ausData[i] = mOCT_SWAP16_IF_LE(f_pParms->ausData[i]);
	}
		
	ulRc = _OctPodApiRequestExecute ( f_pSession,
									  cOCTPOD_PROTO_CMD_ID_SPI_TRANSACTION,
									  &pReq->Header,	sizeof(*pReq) + f_pParms->ulNumWord * sizeof(f_pParms->ausData[0]),
									  &pRsp->Header,	&usResponseSize);

	if( cOCTPODAPI_RC_OK == ulRc )
	{
		f_pParms->ulNumWord	= (usResponseSize - sizeof(*pRsp)) / sizeof( f_pParms->ausData[0] );

		for(i = 0; i < f_pParms->ulNumWord; i++)
		{
			f_pParms->ausData[i] = mOCT_SWAP16_IF_LE(pRsp->ausData[i]);
		}
	}
	
	return( ulRc );
}
	
																			
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiSpiConfigure

	Description:	This function will configure a SPI port's physical
					characteristics.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiSpiConfigure(						
								tPOCTPODAPI_SESS					f_pSession,
								tPOCTPODAPI_SPI_CONFIGURE_PARMS		f_pParms
								)
{
	tOCTPOD_PROTO_SPI_CONFIGURE_REQ	Req;
	tOCTPOD_PROTO_SPI_CONFIGURE_RSP	Rsp;
	tOCT_UINT16						usResponseSize = sizeof(Rsp);

	/* Parameter validation */
	if ( NULL == f_pSession || NULL == f_pParms )
	{
		return cOCTPODAPI_RC_BAD_PARAM;
	}

	Req.ulPolarity	= mOCT_SWAP32_IF_LE(f_pParms->ulPolarity);
	Req.ulPhase		= mOCT_SWAP32_IF_LE(f_pParms->ulPhase);
	Req.ulClockKhz	= mOCT_SWAP32_IF_LE(f_pParms->ulClockKhz);

	return _OctPodApiRequestExecute ( f_pSession,
									  cOCTPOD_PROTO_CMD_ID_SPI_CONFIGURE,
									  &Req.Header,	sizeof(Req),
									  &Rsp.Header,	&usResponseSize);
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiGpioRead

	Description:	This function returns the current value of the specified
	                GPIO bank's pins.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiGpioRead(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_GPIO_READ_PARMS				f_pParms
								)
{
	tOCT_UINT32						ulRc = cOCTPODAPI_RC_OK;
	tOCTPOD_PROTO_GPIO_READ_REQ		Req;
	tOCTPOD_PROTO_GPIO_READ_RSP		Rsp;
	tOCT_UINT16						usResponseSize = sizeof(Rsp);

	/* Parameter validation */
	if ( NULL == f_pSession || NULL == f_pParms )
	{
		return cOCTPODAPI_RC_BAD_PARAM;
	}
	Req.ulBankIndex	= mOCT_SWAP32_IF_LE(f_pParms->ulBankIndex);

	ulRc = _OctPodApiRequestExecute ( f_pSession,
									  cOCTPOD_PROTO_CMD_ID_GPIO_READ,
									  &Req.Header,	sizeof(Req),
									  &Rsp.Header,	&usResponseSize);

	if( cOCTPODAPI_RC_OK == ulRc )
	{
		f_pParms->ulValue = mOCT_SWAP32_IF_LE(Rsp.ulValue);
	}
	
	return( ulRc );
}

																			
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: 	OctPodApiGpioWrite

	Description:	This function sets the value of the specified gpio bank's
	                pins, under control of the provided pin mask.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiGpioWrite(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_GPIO_WRITE_PARMS			f_pParms
								)
{
	tOCTPOD_PROTO_GPIO_WRITE_REQ	Req;
	tOCTPOD_PROTO_GPIO_WRITE_RSP	Rsp;
	tOCT_UINT16						usResponseSize = sizeof(Rsp);

	/* Parameter validation */
	if ( NULL == f_pSession || NULL == f_pParms )
	{
		return cOCTPODAPI_RC_BAD_PARAM;
	}

	Req.ulBankIndex		= mOCT_SWAP32_IF_LE(f_pParms->ulBankIndex);
	Req.ulValue			= mOCT_SWAP32_IF_LE(f_pParms->ulValue);
	Req.ulPinMask		= mOCT_SWAP32_IF_LE(f_pParms->ulPinMask);

	return _OctPodApiRequestExecute ( f_pSession,
									  cOCTPOD_PROTO_CMD_ID_GPIO_WRITE,
									  &Req.Header,	sizeof(Req),
									  &Rsp.Header,	&usResponseSize);
}

																			
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiGpioConfigure

	Description:	This function is used to configure the direction and type
	                of each of the GPIO bank's pins.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiGpioConfigure(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_GPIO_CONFIGURE_PARMS		f_pParms
								)
{
	tOCTPOD_PROTO_GPIO_CONFIG_REQ	Req;
	tOCTPOD_PROTO_GPIO_CONFIG_RSP	Rsp;
	tOCT_UINT16						usResponseSize = sizeof(Rsp);

	/* Parameter validation */
	if ( NULL == f_pSession || NULL == f_pParms )
	{
		return cOCTPODAPI_RC_BAD_PARAM;
	}

	Req.ulBankIndex		= mOCT_SWAP32_IF_LE(f_pParms->ulBankIndex);
	Req.ulDirection		= mOCT_SWAP32_IF_LE(f_pParms->ulDirection);
	Req.ulOpenDrain		= mOCT_SWAP32_IF_LE(f_pParms->ulOpenDrain);
	Req.ulPinMask		= mOCT_SWAP32_IF_LE(f_pParms->ulPinMask);

	return _OctPodApiRequestExecute ( f_pSession,
									  cOCTPOD_PROTO_CMD_ID_GPIO_CONFIG,
									  &Req.Header,	sizeof(Req),
									  &Rsp.Header,	&usResponseSize);
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiInfoGet

	Description:	This function Retrieves details about the attached pod's
	                capabilities

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiInfoGet(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_INFO_GET_PARMS				f_pParms
								)
{
	tOCT_UINT32						ulRc = cOCTPODAPI_RC_OK;
	tOCTPOD_PROTO_INFO_GET_REQ		Req;
	tPOCTPOD_PROTO_INFO_GET_RSP		pRsp;
	tOCT_UINT8						abyBuff[sizeof(*pRsp) + sizeof(f_pParms->szInfo)];
	tOCT_UINT16						usResponseSize = sizeof(abyBuff);

	/* Parameter validation */
	if ( NULL == f_pSession || NULL == f_pParms )
	{
		return cOCTPODAPI_RC_BAD_PARAM;
	}

	pRsp = (tPOCTPOD_PROTO_INFO_GET_RSP)abyBuff;

	ulRc = _OctPodApiRequestExecute ( f_pSession,
									  cOCTPOD_PROTO_CMD_ID_INFO_GET,
									  &Req.Header,		sizeof(Req),
									  &pRsp->Header,	&usResponseSize);

	if( cOCTPODAPI_RC_OK == ulRc )
	{
		f_pParms->ulLastDeviceIndex = mOCT_SWAP32_IF_LE(pRsp->ulLastDeviceIndex);
		f_pParms->ulLastBankIndex   = mOCT_SWAP32_IF_LE(pRsp->ulLastBankIndex  );

		memcpy( f_pParms->szInfo, pRsp->szInfo, usResponseSize - sizeof(*pRsp) );
	}
	
	return( ulRc );
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiLockAcquire

	Description:	This function is used to acquire exclusive ownership of
	                the attached POD's resources. Use this with before calling
					OctPodApiSpiTransaction and/or OctPodApiGpioWrite to avoid
					being interrupted by other pod users, when performing
					accesses made of multiple calls.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiLockAcquire(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_LOCK_ACQUIRE_PARMS			f_pParms
								)
{
	tOCT_UINT32						ulRc = cOCTPODAPI_RC_OK;
	tOCTPOD_PROTO_LOCK_ACQUIRE_REQ	Req;
	tOCTPOD_PROTO_LOCK_ACQUIRE_RSP	Rsp;
	tOCT_UINT16						usResponseSize = sizeof(Rsp);

	/* Parameter validation */
	if ( NULL == f_pSession || NULL == f_pParms )
	{
		return cOCTPODAPI_RC_BAD_PARAM;
	}

	Req.fForce = mOCT_SWAP32_IF_LE(f_pParms->fForce);

	ulRc = _OctPodApiRequestExecute ( f_pSession,
									  cOCTPOD_PROTO_CMD_ID_LOCK_ACQUIRE,
									  &Req.Header,	sizeof(Req),
									  &Rsp.Header,	&usResponseSize);

	if( cOCTPODAPI_RC_OK == ulRc )
	{
		ulRc = Rsp.fAcquired ? cOCTPODAPI_RC_OK : cOCTPODAPI_RC_LOCK_ACQUISITION_FAILED;
	}
	
	return( ulRc );
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiLockRelease

	Description:	This function is used to relinquish exclusive ownership of
	                the POD's resources.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiLockRelease(
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_LOCK_RELEASE_PARMS			f_pParms
								)
{
	tOCTPOD_PROTO_LOCK_RELEASE_REQ	Req;
	tOCTPOD_PROTO_LOCK_RELEASE_RSP	Rsp;
	tOCT_UINT16						usResponseSize = sizeof(Rsp);

	/* Parameter validation */
	if ( NULL == f_pSession || NULL == f_pParms )
	{
		return cOCTPODAPI_RC_BAD_PARAM;
	}

	return _OctPodApiRequestExecute ( f_pSession,
									  cOCTPOD_PROTO_CMD_ID_LOCK_RELEASE,
									  &Req.Header,	sizeof(Req),
									  &Rsp.Header,	&usResponseSize);
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiDeviceInfoGet

	Description:	Use this function ti identify the type of device that can
	                be found at a given SPI device index.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiDeviceInfoGet(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_DEVICE_INFO_GET_PARMS		f_pParms
								)
{
	tOCT_UINT32							ulRc = cOCTPODAPI_RC_OK;
	tOCTPODAPI_DEVICE_IO_READ_PARMS		IoReadParms;

	IoReadParms.ulDeviceIndex	= f_pParms->ulDeviceIndex;
	IoReadParms.ulAddress		= cOCT22XX_ID_CFG_REG_ADDRESS;
	IoReadParms.ulNumDword		= 1;

	ulRc = OctPodApiDeviceIoRead( f_pSession, &IoReadParms );

	if( cOCTPODAPI_RC_OK == ulRc )
	{
		switch(IoReadParms.aulData[0])
		{
		case cOCT22XX_ID_CFG_REG_VALUE:
			f_pParms->DeviceType = cOCTPODAPI_DEVICE_TYPE_ENUM_OCT2224;
			break;
		default:
			f_pParms->DeviceType = cOCTPODAPI_DEVICE_TYPE_ENUM_UNKNOWN;
			break;
		}
	}

	return ulRc;
}

																			
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiDeviceMemRead

	Description:	This function reads from a region on the memory DMA bus.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiDeviceMemRead(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_DEVICE_MEM_READ_PARMS		f_pParms
								)
{
	tOCT_UINT32							ulRc = cOCTPODAPI_RC_OK;
	tOCTPOD_PROTO_MEM_READ_REQ			Req;
	tPOCTPOD_PROTO_MEM_READ_RSP			pRsp;
	tOCT_UINT8							abyBuff[sizeof(*pRsp) + sizeof(f_pParms->abyData)];
	tOCT_UINT16							usResponseSize = sizeof(abyBuff);

	/* Parameter validation */
	if ( NULL == f_pSession || NULL == f_pParms ||
		f_pParms->ulNumByte == 0 || f_pParms->ulNumByte > mCOUNTOF(f_pParms->abyData) )
	{
		return cOCTPODAPI_RC_BAD_PARAM;
	}

	pRsp = (tPOCTPOD_PROTO_MEM_READ_RSP)abyBuff;

	Req.Header.ulDeviceIndex	= mOCT_SWAP32_IF_LE(f_pParms->ulDeviceIndex);
	Req.ulNumByte				= mOCT_SWAP32_IF_LE(f_pParms->ulNumByte);
	Req.ulAddress				= mOCT_SWAP32_IF_LE(f_pParms->ulAddress);
	Req.ulFlags					= f_pParms->fPlaintext ? mOCT_SWAP32_IF_LE(cOCTPOD_PROTO_MEM_READ_FLAGS_PLAINTEXT) : 0;
		
	ulRc = _OctPodApiRequestExecute ( f_pSession,
									  cOCTPOD_PROTO_CMD_ID_MEM_READ,
									  &Req.Header.Common,		sizeof(Req),
									  &pRsp->Header.Common,	&usResponseSize);

	if( cOCTPODAPI_RC_OK == ulRc )
	{
		ulRc = mOCT_SWAP32_IF_LE(pRsp->Header.ulReturnCode);
		
		f_pParms->ulNumByte	= usResponseSize - sizeof(*pRsp);
		memcpy( f_pParms->pbyData == NULL ? f_pParms->abyData : f_pParms->pbyData, pRsp->abyData, f_pParms->ulNumByte );
	}
	
	return( ulRc );
}

																			
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiDeviceMemWrite

	Description:	This function writes to a region on the memory DMA bus.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiDeviceMemWrite(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_DEVICE_MEM_WRITE_PARMS		f_pParms
								)
{
	tPOCTPODHOSTAPI_SESS				pSession = (tPOCTPODHOSTAPI_SESS)f_pSession;
	tOCT_UINT32							ulRc = cOCTPODAPI_RC_OK;
	tPOCTPOD_PROTO_MEM_WRITE_REQ		pReq;
	tOCTPOD_PROTO_MEM_WRITE_RSP			Rsp;
	tOCT_UINT8							abyBuff[sizeof(*pReq) + sizeof(f_pParms->abyData)];
	tOCT_UINT8							*pbyData;
	tOCT_UINT16							usResponseSize = sizeof(Rsp);
	tOCT_UINT32							ulDataIndex = 0;
	tOCT_UINT32							ulTransactionSize;
	tOCT_UINT32							ulTransferedBytes = 0;
	tOCT_UINT32							ulNumByte;
	tOCT_UINT32							ulAddress;

	/* Parameter validation */
	if ( NULL == f_pSession || NULL == f_pParms  ||
		f_pParms->ulNumByte == 0 || 
		(f_pParms->pbyData == NULL && f_pParms->ulNumByte > mCOUNTOF(f_pParms->abyData)))
	{
		return cOCTPODAPI_RC_BAD_PARAM;
	}

	// get local copies of input parameters we'll be modifying
	ulNumByte = f_pParms->ulNumByte;
	ulAddress = f_pParms->ulAddress;


	pReq = (tPOCTPOD_PROTO_MEM_WRITE_REQ)abyBuff;

	pReq->Header.ulDeviceIndex	= mOCT_SWAP32_IF_LE(f_pParms->ulDeviceIndex);
	pReq->ulAddress				= mOCT_SWAP32_IF_LE(f_pParms->ulAddress);
	pReq->ulMulticastMask		= mOCT_SWAP32_IF_LE(f_pParms->ulMulticastMask);
	pReq->ulFlags				= f_pParms->fPlaintext ? mOCT_SWAP32_IF_LE(cOCTPOD_PROTO_MEM_READ_FLAGS_PLAINTEXT) : 0;

	pbyData = (f_pParms->pbyData == NULL ? f_pParms->abyData : f_pParms->pbyData);

	ulTransactionSize = mMIN(ulNumByte, sizeof(f_pParms->abyData));
	memcpy( pReq->abyData, &pbyData[ulDataIndex], ulTransactionSize );
	ulNumByte	-=ulTransactionSize;
	ulDataIndex	+= ulTransactionSize;
	ulAddress	+= ulTransactionSize;

	ulRc = _OctPodApiRequestExecute ( f_pSession,
									  cOCTPOD_PROTO_CMD_ID_MEM_WRITE,
									  &pReq->Header.Common,	sizeof(*pReq) + ulTransactionSize,
									  NULL,	&usResponseSize);

	// Have one outstanding request
	while(( cOCTPODAPI_RC_OK == ulRc ) && ulNumByte)
	{
		pReq->ulAddress				= mOCT_SWAP32_IF_LE(ulAddress);
		ulTransactionSize = mMIN(ulNumByte, sizeof(f_pParms->abyData));
		memcpy( pReq->abyData, &pbyData[ulDataIndex], ulTransactionSize );
		ulNumByte	-=ulTransactionSize;
		ulDataIndex	+= ulTransactionSize;
		ulAddress	+= ulTransactionSize;

		ulRc = _OctPodApiRequestExecute ( f_pSession,
										  cOCTPOD_PROTO_CMD_ID_MEM_WRITE,
										  &pReq->Header.Common,	sizeof(*pReq) + ulTransactionSize,
										  NULL,	&usResponseSize);

		if( cOCTPODAPI_RC_OK == ulRc )
		{
			ulRc = _OctPodApiWaitAndProcessResponse (	pSession,
														&pReq->Header.Common,
														&Rsp.Header.Common,
														&usResponseSize,
														pSession->ulTransactionId - 1);

			if( cOCTPODAPI_RC_OK == ulRc )
			{
				ulRc = mOCT_SWAP32_IF_LE(Rsp.Header.ulReturnCode);
	
				ulTransferedBytes += mOCT_SWAP32_IF_LE(Rsp.ulNumByte);
			}
		}
	}

	if( cOCTPODAPI_RC_OK == ulRc )
	{
		ulRc = _OctPodApiWaitAndProcessResponse (	pSession,
													&pReq->Header.Common,
													&Rsp.Header.Common,
													&usResponseSize,
													pSession->ulTransactionId );

		if( cOCTPODAPI_RC_OK == ulRc )
		{
			ulRc = mOCT_SWAP32_IF_LE(Rsp.Header.ulReturnCode);

			ulTransferedBytes += mOCT_SWAP32_IF_LE(Rsp.ulNumByte);
		}
	}

	f_pParms->ulNumByte	= ulTransferedBytes;
	
	return( ulRc );
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiDeviceIoRead

	Description:	This function reads from a region on the IO DMA bus.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiDeviceIoRead(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_DEVICE_IO_READ_PARMS		f_pParms
								)
{
	tOCT_UINT32							ulRc = cOCTPODAPI_RC_OK;
	tOCTPOD_PROTO_IO_READ_REQ			Req;
	tPOCTPOD_PROTO_IO_READ_RSP			pRsp;
	tOCT_UINT8							abyBuff[sizeof(*pRsp) + sizeof(f_pParms->aulData)];
	tOCT_UINT16							usResponseSize = sizeof(abyBuff);
	tOCT_UINT32							i;

	/* Parameter validation */
	if ( NULL == f_pSession || NULL == f_pParms ||
		f_pParms->ulNumDword == 0 || f_pParms->ulNumDword > mCOUNTOF(f_pParms->aulData))
	{
		return cOCTPODAPI_RC_BAD_PARAM;
	}

	pRsp = (tPOCTPOD_PROTO_IO_READ_RSP)abyBuff;

	Req.Header.ulDeviceIndex	= mOCT_SWAP32_IF_LE(f_pParms->ulDeviceIndex);
	Req.ulNumDword				= mOCT_SWAP32_IF_LE(f_pParms->ulNumDword);
	Req.ulAddress				= mOCT_SWAP32_IF_LE(f_pParms->ulAddress);

	ulRc = _OctPodApiRequestExecute ( f_pSession,
									  cOCTPOD_PROTO_CMD_ID_IO_READ,
									  &Req.Header.Common,		sizeof(Req),
									  &pRsp->Header.Common,	&usResponseSize);

	if( cOCTPODAPI_RC_OK == ulRc )
	{
		ulRc = mOCT_SWAP32_IF_LE(pRsp->Header.ulReturnCode);
		
		f_pParms->ulNumDword = (usResponseSize - sizeof(*pRsp)) / sizeof(pRsp->aulData[0]);

		for( i = 0; i < f_pParms->ulNumDword; i++ )
		{
			f_pParms->aulData[i] = mOCT_SWAP32_IF_LE(pRsp->aulData[i]);
		}
	}
	
	return( ulRc );
}

																			
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiDeviceIoWrite

	Description:	This function writes to a region on the IO DMA bus.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiDeviceIoWrite(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_DEVICE_IO_WRITE_PARMS		f_pParms
								)
{
	tOCT_UINT32							ulRc = cOCTPODAPI_RC_OK;
	tPOCTPOD_PROTO_IO_WRITE_REQ			pReq;
	tOCTPOD_PROTO_IO_WRITE_RSP			Rsp;
	tOCT_UINT8							abyBuff[sizeof(*pReq) + sizeof(f_pParms->aulData)];
	tOCT_UINT16							usResponseSize = sizeof(Rsp);
	tOCT_UINT32							i;

	/* Parameter validation */
	if ( NULL == f_pSession || NULL == f_pParms ||
		f_pParms->ulNumDword == 0 || f_pParms->ulNumDword > mCOUNTOF(f_pParms->aulData) )
	{
		return cOCTPODAPI_RC_BAD_PARAM;
	}

	pReq = (tPOCTPOD_PROTO_IO_WRITE_REQ)abyBuff;

	pReq->Header.ulDeviceIndex	= mOCT_SWAP32_IF_LE(f_pParms->ulDeviceIndex);
	pReq->ulAddress				= mOCT_SWAP32_IF_LE(f_pParms->ulAddress);

	for( i = 0; i < f_pParms->ulNumDword; i++ )
	{
		pReq->aulData[i] = mOCT_SWAP32_IF_LE(f_pParms->aulData[i]);
	}
	
	ulRc = _OctPodApiRequestExecute ( f_pSession,
									  cOCTPOD_PROTO_CMD_ID_IO_WRITE,
									  &pReq->Header.Common,	sizeof(*pReq) + f_pParms->ulNumDword * sizeof(f_pParms->aulData[0]),
									  &Rsp.Header.Common,		&usResponseSize);

	if( cOCTPODAPI_RC_OK == ulRc )
	{
		ulRc = mOCT_SWAP32_IF_LE(Rsp.Header.ulReturnCode);
		
		f_pParms->ulNumDword = mOCT_SWAP32_IF_LE(Rsp.ulNumDword);
	}
	
	return( ulRc );
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiDeviceReset

	Description:	This function Is used to reset the targeted device.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiDeviceReset(
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_DEVICE_RESET_PARMS			f_pParms
								)
{
	tOCT_UINT32					ulRc = cOCTPODAPI_RC_OK;
	tOCTPOD_PROTO_RESET_REQ		Req;
	tOCTPOD_PROTO_RESET_RSP		Rsp;
	tOCT_UINT16					usResponseSize = sizeof(Rsp);

	/* Parameter validation */
	if ( NULL == f_pSession || NULL == f_pParms )
	{
		return cOCTPODAPI_RC_BAD_PARAM;
	}

	Req.Header.ulDeviceIndex	= mOCT_SWAP32_IF_LE(f_pParms->ulDeviceIndex);
	Req.ulFlags		=	(f_pParms->fDevice				? cOCTPOD_PROTO_RESET_FLAGS_DEVICE : 0) | 
						(f_pParms->fBdi					? cOCTPOD_PROTO_RESET_FLAGS_BDI    : 0) | 
						(f_pParms->fOctasicMaintenance  ? cOCTPOD_PROTO_RESET_FLAGS_OCT_MA : 0) | 
						(f_pParms->fCustomerMaintenance ? cOCTPOD_PROTO_RESET_FLAGS_CST_MA : 0) ;
	Req.ulFlags		= mOCT_SWAP32_IF_LE(Req.ulFlags);
		
	ulRc = _OctPodApiRequestExecute ( f_pSession,
									  cOCTPOD_PROTO_CMD_ID_RESET,
									  &Req.Header.Common,	sizeof(Req),
									  &Rsp.Header.Common,	&usResponseSize);

	if( cOCTPODAPI_RC_OK == ulRc )
	{
		ulRc = mOCT_SWAP32_IF_LE(Rsp.Header.ulReturnCode);
	}
	
	return( ulRc );
}


																			
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiDeviceStatusGet

	Description:	This function retrieves the targeted device's core status.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiDeviceStatusGet(
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_DEVICE_STATUS_GET_PARMS		f_pParms
								)
{
	tOCT_UINT32							ulRc = cOCTPODAPI_RC_OK;
	tOCTPOD_PROTO_STATUS_GET_REQ		Req;
	tOCTPOD_PROTO_STATUS_GET_RSP		Rsp;
	tOCT_UINT16							usResponseSize = sizeof(Rsp);
	tOCT_UINT32							i;

	/* Parameter validation */
	if ( NULL == f_pSession || NULL == f_pParms )
	{
		return cOCTPODAPI_RC_BAD_PARAM;
	}

	Req.Header.ulDeviceIndex	= mOCT_SWAP32_IF_LE(f_pParms->ulDeviceIndex);
		
	ulRc = _OctPodApiRequestExecute ( f_pSession,
									  cOCTPOD_PROTO_CMD_ID_STATUS_GET,
									  &Req.Header.Common,	sizeof(Req),
									  &Rsp.Header.Common,	&usResponseSize);

	if( cOCTPODAPI_RC_OK == ulRc )
	{
		ulRc = mOCT_SWAP32_IF_LE(Rsp.Header.ulReturnCode);

		f_pParms->fReset = Rsp.fReset != 0;
		
		for( i = 0; i < mCOUNTOF(Rsp.aCore); i++ )
		{
			f_pParms->aCore[i].State			= mOCT_SWAP32_IF_LE(Rsp.aCore[i].ulState);
			f_pParms->aCore[i].ulProgramCounter	= mOCT_SWAP32_IF_LE(Rsp.aCore[i].ulPc);
		}
	}
	
	return( ulRc );
}

																			
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiDeviceKeySet

	Description:	This function Provides a key (either octasik key or
	                customer key), so as to allow debug functionality. This
					must match the target device's expectation, as set via the
					OctPodApiDeviceReset call.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiDeviceKeySet(
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_DEVICE_KEY_SET_PARMS		f_pParms
								)
{
	tOCT_UINT32						ulRc = cOCTPODAPI_RC_OK;
	tOCTPOD_PROTO_KEY_SET_REQ		Req;
	tOCTPOD_PROTO_KEY_SET_RSP		Rsp;
	tOCT_UINT16						usResponseSize = sizeof(Rsp);

	/* Parameter validation */
	if ( NULL == f_pSession || NULL == f_pParms )
	{
		return cOCTPODAPI_RC_BAD_PARAM;
	}

	Req.Header.ulDeviceIndex	= mOCT_SWAP32_IF_LE(f_pParms->ulDeviceIndex);
	Req.ulKeyHigh				= mOCT_SWAP32_IF_LE(f_pParms->Key.ulMostSignificant);
	Req.ulKeyLow				= mOCT_SWAP32_IF_LE(f_pParms->Key.ulLeastSignificant);
		
	ulRc = _OctPodApiRequestExecute ( f_pSession,
									  cOCTPOD_PROTO_CMD_ID_KEY_SET,
									  &Req.Header.Common,	sizeof(Req),
									  &Rsp.Header.Common,	&usResponseSize);

	if( cOCTPODAPI_RC_OK == ulRc )
	{
		ulRc = mOCT_SWAP32_IF_LE(Rsp.Header.ulReturnCode);
	}
	
	return( ulRc );
}

																			

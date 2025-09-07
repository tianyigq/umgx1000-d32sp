/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: PKTAPI_CNCT.c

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
#include <memory.h> 
#include <stdlib.h> 

/* User interface */
#include "../../include/vocallo/pkt_api/octvc1_pkt_api.h"
#include "../../include/vocallo/pkt_api/octvc1_pkt_api_default.h"

/* Module interface */
#include "../include/pktapi_inst.h"
#include "../include/pktapi_cnct.h"

/****************************  STATIC FUNCTION ********************************/

/*--------------------------------------------------------------------------
	_PktApiCnctOpen
----------------------------------------------------------------------------*/
static tOCT_UINT32	_PktApiCnctOpen(
	tPKTAPI_INST_INF *								f_pInst,
	tPOCTVC1_PKT_API_CNCT_OPEN_PARMS				f_pParms )
{
	tOCT_UINT32				Result = cOCTVC1_PKT_API_RC_INST_CNCT_NOMORE;
	unsigned				ulIndex;
	tPKTAPI_CNCT_INF *		pCnctInf = NULL;

	f_pParms->pConnection = NULL;

#ifdef OCTVC1_PKT_API_OS_OPT_MULTI_THREAD
	/* Unlock the instance */
	while ( 0 != mPKTAPI_INST_RECVMUTEX_TIMED_SEIZE( f_pInst, 50 ) )
	{
		PktApiInstUnlock( f_pInst, cPKTAPI_INST_UNLOCK_REASON_CNCT_OPEN );
	};
#endif /* OCTVC1_PKT_API_OS_OPT_MULTI_THREAD */

    mPKTAPI_INST_MUTEX_SEIZE(f_pInst);

    /* Check if connection not already opened */
    for ( ulIndex=0; ulIndex<f_pInst->ulCnctCnt; ulIndex++ )
    {
        /* Compare connection remote MAC */
        if ( 0 == memcmp( f_pInst->paCnctInf[ulIndex].abyRemoteMac, f_pParms->abyRemoteMac, cOCTVC1_PKT_API_MAC_ADDR_SIZE ) )
        {
            /* Connection already opened */
            f_pParms->pConnection = &f_pInst->paCnctInf[ulIndex];
            f_pParms->pTransportRemoteContext = f_pInst->paCnctInf[ulIndex].pTransportRemoteContext;
            f_pParms->pUserConnectionContext = f_pInst->paCnctInf[ulIndex].pUserContext;

            /* Unlock the instance */
            mPKTAPI_INST_MUTEX_RELEASE(f_pInst);
            mPKTAPI_INST_RECVMUTEX_RELEASE( f_pInst );
            return cOCTVC1_PKT_API_RC_CNCT_ALREADY_OPEN;
        }
    }
    /* Find a free connection */
    for ( ulIndex=0; ulIndex<f_pInst->ulCnctCnt; ulIndex++ )
    {
        /* Find a connection with a NULL remote MAC */
        if ( 0 == memcmp( f_pInst->paCnctInf[ulIndex].abyRemoteMac, g_abyPktApiMacAddrNull, cOCTVC1_PKT_API_MAC_ADDR_SIZE ) )
        {
            pCnctInf = &f_pInst->paCnctInf[ulIndex];
            break;
        }
    }

    if ( NULL != pCnctInf )
    {
        /* reserve it at instance level */
        f_pInst->Stats.ulOpenConnectionCnt++;

        /* Prepare the connection */
        Result = PktApiCnctPrepare( pCnctInf, f_pParms );
    }

    /* Unlock the instance */
    mPKTAPI_INST_MUTEX_RELEASE(f_pInst);
    mPKTAPI_INST_RECVMUTEX_RELEASE( f_pInst );

	if ( cOCTVC1_PKT_API_RC_OK != Result && cOCTVC1_PKT_API_RC_INST_CNCT_NOMORE != Result )
	{
		/* Close connection */
		tOCTVC1_PKT_API_CNCT_CLOSE_PARMS	CloseParms;
		mOCTVC1_PKT_API_CNCT_CLOSE_PARMS_DEF( &CloseParms );
		CloseParms.fForce = cOCT_TRUE;
		OctVc1PktApiCnctClose( (tPOCTVC1_PKT_API_CNCT)pCnctInf, &CloseParms );
	}


	return Result;
}


/***************************  INTERNAL FUNCTION *******************************/
/*--------------------------------------------------------------------------
	PktApiCnctPrepare
----------------------------------------------------------------------------*/
tOCT_UINT32 PktApiCnctPrepare(
	tPKTAPI_CNCT_INF *					f_pCnctInf,
	tPOCTVC1_PKT_API_CNCT_OPEN_PARMS	f_pParms )
{
	tOCT_UINT32	Result = cOCTVC1_PKT_API_RC_OK;

	/* Some assertions */
#ifdef OCTVC1_PKT_API_OS_OPT_MULTI_THREAD
	mOCTOSAL_ASSERT( NULL != f_pCnctInf->hMutex );
#endif /* OCTVC1_PKT_API_OS_OPT_MULTI_THREAD */

	/* Prepare the connection */
	memcpy( f_pCnctInf->abyRemoteMac, f_pParms->abyRemoteMac, cOCTVC1_PKT_API_MAC_ADDR_SIZE );
	f_pCnctInf->pTransportRemoteContext	= f_pParms->pTransportRemoteContext;
	f_pCnctInf->pUserContext				= f_pParms->pUserConnectionContext;
	/* Set pointer to routing header misaligned at the begining (ethernet header) in order
	to have aligned payload pointer */
	mOCTOSAL_ASSERT( 0 == ((tOCTOSAL_UINT_PTR)f_pCnctInf->abyMemory) % 4 );
	f_pCnctInf->pabyRoutingHeader = &f_pCnctInf->abyMemory[cPKTAPI_PAYLOAD_ALIGNMENT_PADDING];

	/* Assume everything is going well */
	Result = cOCTVC1_PKT_API_RC_OK;

	if ( cOCTVC1_PKT_API_RC_OK == Result )
	{
		/* Prepare the routing headers */
		f_pCnctInf->ulRoutingHeaderLen = cPKTAPI_ETH_II_HEADER_SIZE + sizeof(tOCTVOCNET_PKT_HEADER);
		/* Destination MAC */
		memcpy( 
				&f_pCnctInf->pabyRoutingHeader[0],
					f_pCnctInf->abyRemoteMac, cOCTVC1_PKT_API_MAC_ADDR_SIZE );
		/* Source MAC */
		memcpy( 
				&f_pCnctInf->pabyRoutingHeader[6],
				f_pCnctInf->pInst->abyLocalMac,
				cOCTVC1_PKT_API_MAC_ADDR_SIZE );

		/* EtherType */
		f_pCnctInf->pabyRoutingHeader[12] = (cOCTVOCNET_PKT_ETHERTYPE>>8)& 0xFF;
		f_pCnctInf->pabyRoutingHeader[13] = (cOCTVOCNET_PKT_ETHERTYPE)& 0xFF;

		/* Set connection pointer */
		f_pParms->pConnection = f_pCnctInf;
	}

	return Result;
}

/*--------------------------------------------------------------------------
	PktApiCnctPktSend
----------------------------------------------------------------------------*/
tOCT_UINT32 PktApiCnctPktSend(
	tPKTAPI_CNCT_INF *					f_pCnctInf,
	unsigned int						f_ulQIndex,
	unsigned int						f_ulPktQType,
	unsigned int						f_ulFormat,
	tPKTAPI_PKT_INF *					f_pPktInf )
{
	int						iRc;
	tOCT_UINT32	Result = cOCTVC1_PKT_API_RC_OK;
	tOCTVOCNET_PKT_HEADER *	pVocnetPktHeader;
	tOCT_UINT32				ul_Format_Trace_Length;
	int						iPacketLen;

	/* Is this a control packet ? */
	if ( f_ulFormat == cOCTVOCNET_PKT_FORMAT_CTRL )
	{
		/* Update transaction ID, session and user info */
		tOCTVC1_MSG_HEADER *		pMsgHeader;
		tOCT_UINT32					ulTypeRCmd;

		/* Now move to message header */
		pMsgHeader = (tOCTVC1_MSG_HEADER *)(
						(unsigned char *)f_pPktInf->RecvParms.pPayload 
						+ f_pCnctInf->ulRoutingHeaderLen
						+ sizeof(tOCTVOCNET_PKT_CTL_HEADER));

		pMsgHeader->ulTransactionId	= mOCTVC1_SWAP32_IF_LE( f_pPktInf->ulTransactionId );
		pMsgHeader->ulSessionId		= mOCTVC1_SWAP32_IF_LE( f_pPktInf->ulSessionId );

		/* Remove resynch flag to header */
		ulTypeRCmd = mOCTVC1_SWAP32_IF_LE( pMsgHeader->ul_Type_R_CmdId ) 
										& ~(cOCTVC1_MSG_RESYNCH_BIT_MASK << cOCTVC1_MSG_RESYNCH_BIT_OFFSET)
										& ~(cOCTVC1_MSG_RETRANSMIT_FLAG); 

		/* Test if retransmit */
		if (( f_pPktInf->ulFlag & cPKTAPI_PKT_INF_FLAG_MASK_RETRANSMIT ) == 0 )
		{
			/* Store the user information */
			f_pPktInf->ulUserInfo		= pMsgHeader->ulUserInfo;
			/* Set our user information */
			pMsgHeader->ulUserInfo		= f_ulPktQType;
		}
		else
		{
			ulTypeRCmd |= (cOCTVC1_MSG_RETRANSMIT_FLAG);
		}

		/* Test Re-synch */
		if(( f_pPktInf->ulFlag & cPKTAPI_PKT_INF_FLAG_MASK_RESYNC ) == cPKTAPI_PKT_INF_FLAG_MASK_RESYNC )
			ulTypeRCmd |= (cOCTVC1_MSG_RESYNCH_BIT_MASK << cOCTVC1_MSG_RESYNCH_BIT_OFFSET);

		pMsgHeader->ul_Type_R_CmdId = mOCTVC1_SWAP32_IF_LE( ulTypeRCmd );

	}

	/* CHck if pkt is already set */
	if (( f_pPktInf->ulFlag & cPKTAPI_PKT_INF_FLAG_MASK_RETRANSMIT ) ==  0 )
	{
		/* Copy routing header in packet */
		memcpy( f_pPktInf->RecvParms.pPayload, f_pCnctInf->pabyRoutingHeader, f_pCnctInf->ulRoutingHeaderLen );

		/* Create the vocnet packet header */
		ul_Format_Trace_Length = (f_ulFormat & cOCTVOCNET_PKT_FORMAT_BIT_MASK)<<cOCTVOCNET_PKT_FORMAT_BIT_OFFSET;

		/* Create length and trace dword (add the packet header in length) */
		ul_Format_Trace_Length = ul_Format_Trace_Length 
				| ( 
					((f_pPktInf->RecvParms.ulRcvPayloadLength + sizeof(tOCTVOCNET_PKT_HEADER)) & cOCTVOCNET_PKT_LENGTH_BIT_MASK )
					<< cOCTVOCNET_PKT_LENGTH_BIT_OFFSET );

		pVocnetPktHeader = (tOCTVOCNET_PKT_HEADER *)(
								(unsigned char *)f_pPktInf->RecvParms.pPayload 
								+ f_pCnctInf->ulRoutingHeaderLen - sizeof(tOCTVOCNET_PKT_HEADER) );

		pVocnetPktHeader->ul_Format_Trace_Length = mOCTVC1_SWAP32_IF_LE( ul_Format_Trace_Length );

		/* Adjust the payload size */
		f_pPktInf->RecvParms.ulRcvPayloadLength += f_pCnctInf->ulRoutingHeaderLen;
	}

	/* Local copy of packet len value */
	iPacketLen = f_pPktInf->RecvParms.ulRcvPayloadLength;

	/* Only valid packet type are queued */
	if ( cOCTVC1_PKT_API_PKT_TYPE_ENUM_INVALID != f_ulPktQType )
	{
		/* Put in Q */
		PktApiPktQueuePut(
					f_ulQIndex,
					&f_pCnctInf->pInst->paPktQ[f_ulPktQType],
					f_pPktInf );

	}

	/* Send on transport */
	iRc = f_pCnctInf->pInst->TransportFunc.pfnTransportApiSend(
						f_pCnctInf->pInst->hTransport,
						f_pCnctInf->pTransportRemoteContext,
						f_pPktInf->RecvParms.pPayload,
						iPacketLen );

	if ( iRc > 0
		&&
		iPacketLen == iRc )
	{
		f_pCnctInf->Stats.ulTotalPktSentCnt++;
		f_pCnctInf->pInst->Stats.ulTotalPktSentCnt++;
	}
	else
	{
		if ( cOCTVC1_PKT_API_PKT_TYPE_ENUM_INVALID != f_ulPktQType )
		{
			/* Extract from the Q */
			/* Returning error will take care of the packet */
			PktApiPktQueueExtract(
									f_ulQIndex,
									&f_pCnctInf->pInst->paPktQ[f_ulPktQType],
									f_pPktInf->ulSessionId,
									f_pPktInf->ulTransactionId );

		}

		Result = cOCTVC1_PKT_API_RC_TRANSPORT_ERROR;
	}

	return Result;
}

/****************************  USER INTERFACE *********************************/

/*--------------------------------------------------------------------------
	OctVc1PktApiCnctOpen
----------------------------------------------------------------------------*/
tOCT_UINT32	OctVc1PktApiCnctOpen(
	tPOCTVC1_PKT_API_INST							f_pInstance,
	tPOCTVC1_PKT_API_CNCT_OPEN_PARMS				f_pParms )
{
	tOCT_UINT32	Result = cOCTVC1_PKT_API_RC_INST_CNCT_NOMORE;
	tPKTAPI_INST_INF *		pInst;

	/* Validate parameters */
	mOCTOSAL_ASSERT( NULL != f_pInstance );
	mOCTOSAL_ASSERT( NULL != f_pParms );
	mOCTOSAL_ASSERT( 0 != memcmp( f_pParms->abyRemoteMac, g_abyPktApiMacAddrBroadcast, cOCTVC1_PKT_API_MAC_ADDR_SIZE ) );
	mOCTOSAL_ASSERT( 0 != memcmp( f_pParms->abyRemoteMac, g_abyPktApiMacAddrNull, cOCTVC1_PKT_API_MAC_ADDR_SIZE ) );

	pInst = (tPKTAPI_INST_INF *)f_pInstance;
	mOCTOSAL_ASSERT( cPKTAPI_MAGIC_INST == pInst->ulMagic );

	Result = _PktApiCnctOpen( pInst, f_pParms );

	return Result;
}

/*--------------------------------------------------------------------------
	OctVc1PktApiCnctClose
----------------------------------------------------------------------------*/
tOCT_UINT32	OctVc1PktApiCnctClose(
	tPOCTVC1_PKT_API_CNCT							f_pConnection,
	tPOCTVC1_PKT_API_CNCT_CLOSE_PARMS				f_pParms )
{
	tOCT_UINT32				Result = cOCTVC1_PKT_API_RC_OK;
	tPKTAPI_CNCT_INF *		pCnctInf = NULL;

	/* Validate parameters */
	mOCTOSAL_ASSERT( NULL != f_pConnection );
	mOCTOSAL_ASSERT( NULL != f_pParms );

	pCnctInf = (tPKTAPI_CNCT_INF *)f_pConnection;

	mOCTOSAL_ASSERT( cPKTAPI_MAGIC_CNCT == pCnctInf->ulMagic );
	mOCTOSAL_ASSERT( NULL != pCnctInf->pInst );

	/* Lock the connection */
	mPKTAPI_CNCT_MUTEX_SEIZE( pCnctInf );

	/* test if cnct is close */
	if ( 0 == memcmp( pCnctInf->abyRemoteMac, g_abyPktApiMacAddrNull, cOCTVC1_PKT_API_MAC_ADDR_SIZE ) )
		Result = cOCTVC1_PKT_API_RC_CNCT_CLOSE;

	/* Release lock */
	mPKTAPI_CNCT_MUTEX_RELEASE( pCnctInf );

	if( Result != cOCTVC1_PKT_API_RC_OK )
		return Result;

	/* Unlock select (if needed) */
#ifdef OCTVC1_PKT_API_OS_OPT_MULTI_THREAD
	/* Unlock the instance */
	while ( 0 != mPKTAPI_INST_RECVMUTEX_TIMED_SEIZE( pCnctInf->pInst, 50 ) )
	{
		PktApiInstUnlock( pCnctInf->pInst, cPKTAPI_INST_UNLOCK_REASON_CNCT_CLOSE );
	};
#endif /* OCTVC1_PKT_API_OS_OPT_MULTI_THREAD */


	/* Do we have sessions opened ? */
	if ( 0 != pCnctInf->Stats.ulOpenSessionCnt )
	{
		if ( f_pParms->fForce )
		{
			unsigned int	ulIndex;

			for ( ulIndex=0; ulIndex<pCnctInf->ulSessCnt; ulIndex++ )
			{
				if ( cPKTAPI_SESS_SESSION_INVALID != pCnctInf->paSessInf[ulIndex].hSession )
				{
					tOCTVC1_PKT_API_SESS_CLOSE_PARMS	CloseParms;
					mOCTVC1_PKT_API_SESS_CLOSE_PARMS_DEF( &CloseParms );
					CloseParms.fForce = cOCT_TRUE;

					Result = OctVc1PktApiSessClose( (tPOCTVC1_PKT_API_SESS)&pCnctInf->paSessInf[ulIndex], &CloseParms );

					if ( cOCTVC1_PKT_API_RC_OK != Result )
						break;
				}
			}
		}
		else
		{
			Result = cOCTVC1_PKT_API_RC_CNCT_SESS_DEP;
		}
	}

	if ( cOCTVC1_PKT_API_RC_OK == Result )
	{
		/* Lock the connection */
		mPKTAPI_CNCT_MUTEX_SEIZE( pCnctInf );

		/* Clean up MAC */
		memset( pCnctInf->abyRemoteMac, 0x0, sizeof(pCnctInf->abyRemoteMac) );
		/* Clean up stats */
		memset( &pCnctInf->Stats, 0x0, sizeof(pCnctInf->Stats) );

		/* Release lock */
		mPKTAPI_CNCT_MUTEX_RELEASE( pCnctInf );

		mPKTAPI_INST_MUTEX_SEIZE( pCnctInf->pInst );

		/* Update instance stats */
		pCnctInf->pInst->Stats.ulOpenConnectionCnt--;

		/* Unlock the instance */
		mPKTAPI_INST_MUTEX_RELEASE( pCnctInf->pInst );
	}

	mPKTAPI_INST_RECVMUTEX_RELEASE( pCnctInf->pInst );

	return Result;
}


/*--------------------------------------------------------------------------
	OctVc1PktApiCnctInfo
----------------------------------------------------------------------------*/
tOCT_UINT32	OctVc1PktApiCnctInfo(
	tPOCTVC1_PKT_API_CNCT							f_pConnection,
	tPOCTVC1_PKT_API_CNCT_INFO_PARMS				f_pParms)
{
	tOCT_UINT32				Result = cOCTVC1_PKT_API_RC_OK;
	tPKTAPI_CNCT_INF *		pCnctInf = NULL;

	/* Validate parameters */
	mOCTOSAL_ASSERT( NULL != f_pConnection );
	mOCTOSAL_ASSERT( NULL != f_pParms );

	pCnctInf = (tPKTAPI_CNCT_INF *)f_pConnection;

	mOCTOSAL_ASSERT( cPKTAPI_MAGIC_CNCT == pCnctInf->ulMagic );
	mOCTOSAL_ASSERT( NULL != pCnctInf->pInst );

	mPKTAPI_CNCT_MUTEX_SEIZE( pCnctInf );

	/* test if cnct is close */
	if ( 0 == memcmp( pCnctInf->abyRemoteMac, g_abyPktApiMacAddrNull, cOCTVC1_PKT_API_MAC_ADDR_SIZE ) )
		Result = cOCTVC1_PKT_API_RC_CNCT_CLOSE;

	if( Result == cOCTVC1_PKT_API_RC_OK )
	{
		/* Transfer the connection info */
		memcpy( &f_pParms->abyRemoteMac, &pCnctInf->abyRemoteMac, sizeof( f_pParms->abyRemoteMac ));
		f_pParms->pTransportRemoteContext	= pCnctInf->pTransportRemoteContext;
		f_pParms->pUserConnectionContext	= pCnctInf->pUserContext;
	}

	mPKTAPI_CNCT_MUTEX_RELEASE( pCnctInf );

	return Result;
}

/*--------------------------------------------------------------------------
	OctVc1PktApiCnctModify
----------------------------------------------------------------------------*/
tOCT_UINT32	OctVc1PktApiCnctModify(
	tPOCTVC1_PKT_API_CNCT							f_pConnection,
	tPOCTVC1_PKT_API_CNCT_MODIFY_PARMS			f_pParms )
{
	tOCT_UINT32				Result = cOCTVC1_PKT_API_RC_OK;
	tPKTAPI_CNCT_INF *		pCnctInf = NULL;

	/* Validate parameters */
	mOCTOSAL_ASSERT( NULL != f_pConnection );
	mOCTOSAL_ASSERT( NULL != f_pParms );

	pCnctInf = (tPKTAPI_CNCT_INF *)f_pConnection;

	mOCTOSAL_ASSERT( cPKTAPI_MAGIC_CNCT == pCnctInf->ulMagic );

	mOCTOSAL_ASSERT( 0 != memcmp( f_pParms->abyRemoteMac, g_abyPktApiMacAddrBroadcast, cOCTVC1_PKT_API_MAC_ADDR_SIZE ) );
	mOCTOSAL_ASSERT( 0 != memcmp( f_pParms->abyRemoteMac, g_abyPktApiMacAddrNull, cOCTVC1_PKT_API_MAC_ADDR_SIZE ) );

	mPKTAPI_CNCT_MUTEX_SEIZE( pCnctInf );

	/* test if cnct is close */
	if ( 0 == memcmp( pCnctInf->abyRemoteMac, g_abyPktApiMacAddrNull, cOCTVC1_PKT_API_MAC_ADDR_SIZE ) )
		Result = cOCTVC1_PKT_API_RC_CNCT_CLOSE;

	if( Result == cOCTVC1_PKT_API_RC_OK )
	{
		/* Prepare the connection */
		memcpy( &pCnctInf->abyRemoteMac, &f_pParms->abyRemoteMac, sizeof( f_pParms->abyRemoteMac ));
		pCnctInf->pTransportRemoteContext	= f_pParms->pTransportRemoteContext;
		pCnctInf->pUserContext				= f_pParms->pUserConnectionContext;

		/* Destination MAC */
		memcpy( &pCnctInf->pabyRoutingHeader[0], pCnctInf->abyRemoteMac, cOCTVC1_PKT_API_MAC_ADDR_SIZE );
	}
	mPKTAPI_CNCT_MUTEX_RELEASE( pCnctInf );

	return Result;
}

/*--------------------------------------------------------------------------
	OctVc1PktApiCnctStats
----------------------------------------------------------------------------*/
tOCT_UINT32	OctVc1PktApiCnctStats(
	tPOCTVC1_PKT_API_CNCT							f_pConnection,
	tPOCTVC1_PKT_API_CNCT_STATS_PARMS				f_pParms )
{
	tOCT_UINT32				Result = cOCTVC1_PKT_API_RC_OK;
	tPKTAPI_CNCT_INF *		pCnctInf = NULL;
	tOCT_UINT32				fClear;

	/* Validate parameters */
	mOCTOSAL_ASSERT( NULL != f_pConnection );
	mOCTOSAL_ASSERT( NULL != f_pParms );

	pCnctInf = (tPKTAPI_CNCT_INF *)f_pConnection;

	mOCTOSAL_ASSERT( cPKTAPI_MAGIC_CNCT == pCnctInf->ulMagic );

	mPKTAPI_CNCT_MUTEX_SEIZE( pCnctInf );

	/* test if cnct is close */
	if ( 0 == memcmp( pCnctInf->abyRemoteMac, g_abyPktApiMacAddrNull, cOCTVC1_PKT_API_MAC_ADDR_SIZE ) )
		Result = cOCTVC1_PKT_API_RC_CNCT_CLOSE;

	if( Result == cOCTVC1_PKT_API_RC_OK )
	{
		fClear = f_pParms->fClear;

		memcpy( f_pParms, &pCnctInf->Stats, sizeof(pCnctInf->Stats) );

		if ( cOCT_TRUE == fClear )
		{
			tOCT_UINT32		ulOpenSessionCnt;

			/* Latch open counters */
			ulOpenSessionCnt	= pCnctInf->Stats.ulOpenSessionCnt; 

			/* Clear the stats */
			memset( &pCnctInf->Stats, 0x0, sizeof(pCnctInf->Stats) );
			/* Copy back the open counters */
			pCnctInf->Stats.ulOpenSessionCnt		= ulOpenSessionCnt;

		}
	}
	mPKTAPI_CNCT_MUTEX_RELEASE( pCnctInf );
	return Result;
}

/*--------------------------------------------------------------------------
	OctVc1PktApiCnctDataSend
----------------------------------------------------------------------------*/
tOCT_UINT32	OctVc1PktApiCnctDataSend(
	tPOCTVC1_PKT_API_CNCT						f_pConnection,
	tPOCTVC1_PKT_API_DATA_SEND_PARMS			f_pParms )
{
	tOCT_UINT32	Result = cOCTVC1_PKT_API_RC_OK;
	tPKTAPI_CNCT_INF *		pCnctInf = NULL;

	/* Validate parameters */
	mOCTOSAL_ASSERT( NULL != f_pConnection );
	mOCTOSAL_ASSERT( NULL != f_pParms );
	mOCTOSAL_ASSERT( NULL != f_pParms->pData );
	mOCTOSAL_ASSERT( 0 != f_pParms->ulLength );
	mOCTOSAL_ASSERT( cOCTVOCNET_PKT_FORMAT_CTRL != f_pParms->ulFormat );

	pCnctInf = (tPKTAPI_CNCT_INF *)f_pConnection;

	mOCTOSAL_ASSERT( cPKTAPI_MAGIC_CNCT == pCnctInf->ulMagic );
	mOCTOSAL_ASSERT( (cPKTAPI_PAYLOAD_MAX -(cPKTAPI_ETH_II_HEADER_SIZE + sizeof(tOCTVOCNET_PKT_HEADER))) > f_pParms->ulLength );

	/* Lock the connection to exclusively use the static packet */
    mPKTAPI_CNCT_MUTEX_SEIZE( pCnctInf );

    /* test if cnct is close */
    if ( 0 == memcmp( pCnctInf->abyRemoteMac, g_abyPktApiMacAddrNull, cOCTVC1_PKT_API_MAC_ADDR_SIZE ) )
        Result = cOCTVC1_PKT_API_RC_CNCT_CLOSE;

    if( Result == cOCTVC1_PKT_API_RC_OK )
    {
        /* Copy data payload */
        memcpy( (unsigned char *)pCnctInf->StaticPktInf.RecvParms.pPayload + pCnctInf->ulRoutingHeaderLen,
                (unsigned char *)f_pParms->pData,
                f_pParms->ulLength );

        /* Set payload size */
        pCnctInf->StaticPktInf.RecvParms.ulRcvPayloadLength = f_pParms->ulLength;

        /* Send the packet without Queuing info */
        Result = PktApiCnctPktSend(
                    pCnctInf,
                    cPKTAPI_Q_INVALID,
                    cOCTVC1_PKT_API_PKT_TYPE_ENUM_INVALID,
                    f_pParms->ulFormat,
                    &pCnctInf->StaticPktInf );

        if( Result != cOCTVC1_PKT_API_RC_OK )
        {
            /* Return to owner */
            PktApiPktQueuePut(
                        cPKTAPI_Q_FREE,
                        &pCnctInf->pInst->paPktQ[pCnctInf->StaticPktInf.ulOwnerQ],
                        &pCnctInf->StaticPktInf );
        }

    }
    /* unlock the connection */
    mPKTAPI_CNCT_MUTEX_RELEASE( pCnctInf );

	return Result;
}





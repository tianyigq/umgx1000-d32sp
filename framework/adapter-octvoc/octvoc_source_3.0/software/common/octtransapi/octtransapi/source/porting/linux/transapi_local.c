#if defined( _LINUX_ ) || defined( __linux__ )
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: transapi_local.c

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
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <errno.h>
#include <unistd.h>

#include "../../../include/transapi_local.h"

/*******************************  STRUCTURE ***********************************/
#define cTRANSAPI_LOCAL_MSG_BLOCK_MAX	(16)
#define cTRANSAPI_LOCAL_MSG_SIZE_MAX	(256)

typedef struct
{
	tTRANSAPI_LOCAL_CTX	TransLocalCtx;		/* MUST BE FIRST */

    int iReadSocket;
    int iWriteSocket;



} tTRANSAPI_LOCAL_SOCKET, *tPTRANSAPI_LOCAL_SOCKET;

/*--------------------------------------------------------------------------
	OctTransApiLocalOpen
----------------------------------------------------------------------------*/
tOCT_INT32	OctTransApiLocalOpen( tPOCTTRANSAPI_LOCAL_OPEN_PARMS f_pParm, 
							   tOCTTRANSAPI_HANDLE *f_phTransport )
{
	int								iRc = cOCTTRANSAPI_RC_ERROR_NONE;
	tPTRANSAPI_LOCAL_SOCKET			pSocket;
	tTRANSAPI_TRANSPORT_INSTANCE *	pTransInst;
    int                             sv[2];

#ifndef OCT_OPT_REMOVE_FNC_PARAM_VALIDATION
	if( (NULL == f_pParm) || (NULL == f_phTransport) )
		return cOCTTRANSAPI_RC_ERROR_PARAM;
#endif /* OCT_OPT_REMOVE_FNC_PARAM_VALIDATION */

	pSocket = (tPTRANSAPI_LOCAL_SOCKET)malloc(sizeof(tTRANSAPI_LOCAL_SOCKET));
	if( NULL == pSocket )
		return cOCTTRANSAPI_RC_ERROR_MEMORY_ALLOC;

	if(( iRc = TransApiInstanceSeize( &pTransInst ) ) != cOCTTRANSAPI_RC_ERROR_NONE )
	{
		/* At this point, we no longer need the device list. Free it */
		free( pSocket );
		return iRc;
	}

    memset( pSocket, 0, sizeof( tTRANSAPI_LOCAL_SOCKET ) );

	mTRANSAPI_MUTEX_SEIZE( pTransInst->hMutex, cOCTOSAL_TIMEOUT_FOREVER, return cOCTTRANSAPI_RC_ERROR_PORTING; )

	TransApiLocalInitCtx( &pSocket->TransLocalCtx );

    if( socketpair( PF_LOCAL, SOCK_DGRAM, 0, sv ) >= 0 )
    {
        pSocket->iReadSocket	= sv[0];
        pSocket->iWriteSocket	= sv[1];

        pSocket->TransLocalCtx.TransCtx.hSelectable = (tTRANSAPI_SELECTABLE_HANDLE)(intptr_t)pSocket->iReadSocket;
        pTransInst->pTransApiCtx = (tTRANSAPI_CTX*)pSocket;
        *f_phTransport = pTransInst;
    }
    else
    {
        free ( pSocket );
        iRc = cOCTTRANSAPI_RC_ERROR_PORTING;
    }
    mTRANSAPI_MUTEX_RELEASE( pTransInst->hMutex );

    if( iRc != cOCTTRANSAPI_RC_ERROR_NONE )
        TransApiInstanceRelease( pTransInst );

	return iRc;
}
/*--------------------------------------------------------------------------
	TransApiLocalClose

----------------------------------------------------------------------------*/
tOCTTRANSAPI_RC_ERROR	TransApiLocalClose( tTRANSAPI_CTX * f_pTransCtx )
{
    tPTRANSAPI_LOCAL_SOCKET		pSocket = (tPTRANSAPI_LOCAL_SOCKET)f_pTransCtx;
    if( f_pTransCtx->ulTransportType != cOCTTRANSAPI_TRANSPORT_TYPE_ENUM_LOCAL )
		return cOCTTRANSAPI_RC_ERROR_TRANSPORT_TYPE;

    if( pSocket->iWriteSocket )
        close( pSocket->iWriteSocket );
    pSocket->iWriteSocket = -1;
    if( pSocket->iReadSocket )
        close( pSocket->iReadSocket );
    pSocket->iReadSocket = -1;

	free( pSocket );
	return cOCTTRANSAPI_RC_ERROR_NONE;
}
/*--------------------------------------------------------------------------
	OctTransApiLocalClose

----------------------------------------------------------------------------*/
tOCTTRANSAPI_RC_ERROR	OctTransApiLocalClose( tOCTTRANSAPI_HANDLE f_hTransport )
{

	int				iRc = cOCTTRANSAPI_RC_ERROR_NONE;
	tTRANSAPI_TRANSPORT_INSTANCE	*	pTransInst;
	tTRANSAPI_CTX *			pTransCtx;


#ifndef OCT_OPT_REMOVE_FNC_PARAM_VALIDATION
	if( ( NULL == f_hTransport ) )
		return cOCTTRANSAPI_RC_ERROR_PARAM;
#endif /* OCT_OPT_REMOVE_FNC_PARAM_VALIDATION */

	pTransInst = (tTRANSAPI_TRANSPORT_INSTANCE *)f_hTransport;
	mTRANSAPI_MUTEX_SEIZE( pTransInst->hMutex, cOCTOSAL_TIMEOUT_FOREVER, return cOCTTRANSAPI_RC_ERROR_PORTING; )
	pTransCtx = (tTRANSAPI_CTX *)pTransInst->pTransApiCtx;

#ifndef OCT_OPT_REMOVE_FNC_PARAM_VALIDATION
	if( ( pTransInst->pTransApiCtx == NULL ) )
		iRc = cOCTTRANSAPI_RC_ERROR_NOT_INIT;
	else if( ( pTransCtx->ulMagicId != cTRANSAPI_MAGIC_ID ) )
		iRc = cOCTTRANSAPI_RC_ERROR_PARAM;
	
	if( iRc !=  cOCTTRANSAPI_RC_ERROR_NONE )
	{
        mTRANSAPI_MUTEX_RELEASE( pTransInst->hMutex );
		return iRc;
	}
#endif /* OCT_OPT_REMOVE_FNC_PARAM_VALIDATION */

    iRc = TransApiLocalClose( (tTRANSAPI_CTX *)pTransInst->pTransApiCtx );

	pTransInst->pTransApiCtx = NULL;
    mTRANSAPI_MUTEX_RELEASE( pTransInst->hMutex );
	TransApiInstanceRelease( pTransInst );

	return iRc;
}

/*--------------------------------------------------------------------------
	OctTransApiLocalSend

		This function sends a buffer on a transport object.

----------------------------------------------------------------------------*/
tOCT_INT32	OctTransApiLocalSend( tOCTTRANSAPI_HANDLE f_hTransport, 
									   void * f_pBuffer, 
									   tOCT_UINT32 f_ulBufferLength  )
{
	int						iRc = cOCTTRANSAPI_RC_ERROR_NONE;
	tTRANSAPI_TRANSPORT_INSTANCE	*	pTransInst;
	tPTRANSAPI_LOCAL_SOCKET				pSocket;

#ifndef OCT_OPT_REMOVE_FNC_PARAM_VALIDATION
	if( ( NULL == f_hTransport ) )
		return cOCTTRANSAPI_RC_ERROR_PARAM;
#endif /* OCT_OPT_REMOVE_FNC_PARAM_VALIDATION */

    pTransInst = (tTRANSAPI_TRANSPORT_INSTANCE *)f_hTransport;

    iRc = TransApiInstanceUsed(pTransInst);
    if( iRc != cOCTTRANSAPI_RC_ERROR_NONE )
        return iRc;

	pSocket = (tPTRANSAPI_LOCAL_SOCKET)pTransInst->pTransApiCtx;

#ifndef OCT_OPT_REMOVE_FNC_PARAM_VALIDATION
	if( ( pTransInst->pTransApiCtx == NULL ) )
		iRc = cOCTTRANSAPI_RC_ERROR_NOT_INIT;
	else if( ( pSocket->TransLocalCtx.TransCtx.ulMagicId != cTRANSAPI_MAGIC_ID ) )
		iRc = cOCTTRANSAPI_RC_ERROR_PARAM;
	else if( ( pSocket->TransLocalCtx.TransCtx.ulTransportType != cOCTTRANSAPI_TRANSPORT_TYPE_ENUM_LOCAL ) )
		iRc = cOCTTRANSAPI_RC_ERROR_TRANSPORT_TYPE;
	
	if( iRc != cOCTTRANSAPI_RC_ERROR_NONE )
	{
        TransApiInstanceUnused( pTransInst );
        return iRc;
	}
#endif /* OCT_OPT_REMOVE_FNC_PARAM_VALIDATION */


    iRc = send(	pSocket->iWriteSocket, f_pBuffer, f_ulBufferLength, 0 );
    if( iRc < 0)
        pSocket->TransLocalCtx.TransCtx.ulLastError = errno;

    TransApiInstanceUnused( pTransInst );

	return iRc;
}

/*--------------------------------------------------------------------------
	OctTransApiLocalRecv

  Return :		Size of the received buffer in bytes.
				0 means no data,
				Negative value means error.
				
----------------------------------------------------------------------------*/
extern tOCT_INT32	OctTransApiLocalRecv( tOCTTRANSAPI_HANDLE f_hTransport, 
									   tOCT_UINT32 f_ulTimeoutMs, 
									   void * f_pBuffer, 
									   tOCT_UINT32 f_ulMaxBufferLength )
{
    int                             iRc = cOCTTRANSAPI_RC_ERROR_NONE;
    tPTRANSAPI_LOCAL_SOCKET			pSocket;
    tTRANSAPI_TRANSPORT_INSTANCE*	pTransInst;

#ifndef OCT_OPT_REMOVE_FNC_PARAM_VALIDATION
	if( ( NULL == f_hTransport ) ||
		( NULL == f_pBuffer  ) ||
		( 0 == f_ulMaxBufferLength ) )
		return cOCTTRANSAPI_RC_ERROR_PARAM;
#endif /* OCT_OPT_REMOVE_FNC_PARAM_VALIDATION */


	pTransInst = (tTRANSAPI_TRANSPORT_INSTANCE *)f_hTransport;
    iRc = TransApiInstanceUsed(pTransInst);
    if( iRc != cOCTTRANSAPI_RC_ERROR_NONE )
        return iRc;

	pSocket = (tPTRANSAPI_LOCAL_SOCKET)pTransInst->pTransApiCtx;

#ifndef OCT_OPT_REMOVE_FNC_PARAM_VALIDATION
	if( ( pTransInst->pTransApiCtx == NULL ) )
		iRc = cOCTTRANSAPI_RC_ERROR_NOT_INIT;
	else if( (pSocket->TransLocalCtx.TransCtx.ulMagicId != cTRANSAPI_MAGIC_ID ) )
		iRc = cOCTTRANSAPI_RC_ERROR_PARAM;
	else if( pSocket->TransLocalCtx.TransCtx.ulTransportType != cOCTTRANSAPI_TRANSPORT_TYPE_ENUM_LOCAL )
		iRc = cOCTTRANSAPI_RC_ERROR_TRANSPORT_TYPE;

    if( iRc != cOCTTRANSAPI_RC_ERROR_NONE )
    {
        TransApiInstanceUnused( pTransInst );
        return iRc;
    }

#endif /* OCT_OPT_REMOVE_FNC_PARAM_VALIDATION */


    iRc = recv ( 	pSocket->iReadSocket,
                    f_pBuffer,
                    f_ulMaxBufferLength,
                    0 );
    if( iRc < 0)
    {
        pSocket->TransLocalCtx.TransCtx.ulLastError = errno;
        iRc = cOCTTRANSAPI_RC_ERROR_PORTING;
    }

    TransApiInstanceUnused( pTransInst );

	return iRc;
}

#endif /* __linux__ */

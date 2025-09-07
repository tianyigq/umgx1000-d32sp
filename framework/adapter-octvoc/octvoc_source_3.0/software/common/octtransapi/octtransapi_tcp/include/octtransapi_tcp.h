/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTTRANSAPI_TCP.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Octasic System Development Framework OCTSYSTEM-02.02.00-B243 (2014/12/01)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTTRANSAPI_TCP_H__
#define __OCTTRANSAPI_TCP_H__

/*****************************  INCLUDE FILES  *******************************/
#include "../../include/octtransapi.h"

/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
extern "C" {
#endif

/*****************************  DEFINES **************************************/


#ifdef OCTTRANSAPI_OPT_SELECT

#define cOCTTRANSAPI_TCP_SELECT_MAX			(32)

/*----------------------------------------------------------------------------
	Transport object is not ready for a non-blocking operation
----------------------------------------------------------------------------*/
#define cOCTTRANSAPI_TCP_SELECT_STATE_NONE		(0)

/*----------------------------------------------------------------------------
	Transport object is ready for a non-blocking receive operation
----------------------------------------------------------------------------*/
#define cOCTTRANSAPI_TCP_SELECT_STATE_RECV		(1)

/*----------------------------------------------------------------------------
	Transport object is in error
----------------------------------------------------------------------------*/
#define cOCTTRANSAPI_TCP_SELECT_STATE_ERROR		(2)

#endif /* OCTTRANSAPI_OPT_SELECT */



/*----------------------------------------------------------------------------
	Transport open
----------------------------------------------------------------------------*/
typedef struct _OCTTRANSAPI_TCP_OPEN_
{
	tOCTTRANSAPI_TCP_ADDRESS	LocalTcpAddress;		/* IN Local TCP Address .. */
	tOCTTRANSAPI_TCP_ADDRESS	RemoteTcpAddress;		/* IN Remote TCP Address */
	void	*					pLocalContext;			/* IN Transport local porting context */
	tOCT_UINT32					ulTimeoutMs;			/* IN Maximum time in milliseconds to wait */
}tOCTTRANSAPI_TCP_OPEN, *tPOCTTRANSAPI_TCP_OPEN;

/*****************************  FUNCTIONS ************************************/
/*--------------------------------------------------------------------------
	OctTransApiTcpOpen

		This function opens a transport object.

  f_Context				: IN Pointer to Transport porting layer context.
  f_pParm				: IN Pointer to tOCTTRANSAPI_TCP_OPEN structure.
  f_phTransport			: OUT Pointer to opened transport handle.

Return :	0 means success
			Negative value means error.			
----------------------------------------------------------------------------*/
extern tOCT_INT32	OctTransApiTcpOpen( tOCTTRANSAPI_CONTEXT f_Context, 
									   tPOCTTRANSAPI_TCP_OPEN f_pParm, 
									   tOCTTRANSAPI_HANDLE *f_phTransport );

/*--------------------------------------------------------------------------
	OctTransApiTcpClose

		This function closes a transport object.

	f_hTransport		: IN transport object handle.

Return :	0 means success
			Negative value means error.

----------------------------------------------------------------------------*/
extern tOCT_INT32	OctTransApiTcpClose( 	tOCTTRANSAPI_HANDLE		f_hTransport );



/*--------------------------------------------------------------------------
	OctTransApiTcpRecv

		This function receives a buffer from a transport object.

  f_hTransport			: IN The transport handle.
  f_ulTimeoutMs			: IN Maximum time in milliseconds to wait.
  f_pBuffer				: IN Pointer to buffer.
  f_ulBufferLength		: IN Buffer length in bytes.

  Return :		Size of the received buffer in bytes.
				0 means no data,
				Negative value means error.
				
----------------------------------------------------------------------------*/
extern tOCT_INT32	OctTransApiTcpRecv( tOCTTRANSAPI_HANDLE f_hTransport, 
									   tOCT_UINT32 f_ulTimeoutMs, 
									   void * f_pBuffer, 
									   tOCT_UINT32 f_ulBufferLength );


/*--------------------------------------------------------------------------
	OctTransApiTcpSend

		This function sends a buffer to a transport object.

  f_Context					: IN Pointer to Transport porting layer context.
  f_pTransportRemoteContext : IN Remote end context.
  f_pBuffer				    : IN Pointer to buffer.
  f_ulBufferLength		    : IN Buffer length in bytes.

  Return :		Numnber of bytes sent.
				Negative value means error.
				
----------------------------------------------------------------------------*/
extern tOCT_INT32	OctTransApiTcpSend(	tOCTTRANSAPI_HANDLE	f_hTransport,
									   tOCTTRANSAPI_CONTEXT	f_pTransportRemoteContext,
										void *				f_pBuffer,
										tOCT_UINT32			f_ulBufferLength );


#ifdef OCTTRANSAPI_OPT_SELECT

/*--------------------------------------------------------------------------
	OctTransApiTcpLoopbackOpen
		This function creates a loop-back transport object.
		The loop-back transport object is used to send and receive
		data internally.

  f_Context				: IN Pointer to Transport porting layer context.
  f_phTransport			: OUT Pointer The transport handle.

Return :	0 means success
			Negative value means error.			
----------------------------------------------------------------------------*/
extern tOCT_INT32	OctTransApiTcpLoopbackOpen( tOCTTRANSAPI_CONTEXT f_Context,
											   tOCTTRANSAPI_HANDLE	*f_phTransport );

/*--------------------------------------------------------------------------
	OctTransApiTcpSelect
		This function monitors multiple transport objects, waiting until 
		one or more object become ready for a non-blocking operation. 

  f_Context				: IN Pointer to Transport porting layer context.
  f_ulTimeoutMs			: IN Maximum time in milliseconds to wait.
  f_ulTransportCnt		: IN Count of transport object in f_ahTransport,
							and count of state in f_aulState.
  f_ahTransport			: IN Array of pointer to the transport object.
  f_aulState			: OUT Array of transport object state.

Return :		Number of transport object in a ready state.
				0 means no transport object ready,
				Negative value means error.
				
----------------------------------------------------------------------------*/

extern tOCT_INT32	OctTransApiTcpSelect( tOCTTRANSAPI_CONTEXT f_Context, 
										 tOCT_UINT32 f_ulTimeoutMs, 
										 tOCT_UINT32 f_ulTransportCnt,
										 tOCTTRANSAPI_HANDLE f_ahTransport[], 
										 tOCT_UINT32 f_aulState[] );

#endif /* OCTTRANSAPI_OPT_SELECT */
/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif /* __OCTTRANSAPI_TCP_H__*/



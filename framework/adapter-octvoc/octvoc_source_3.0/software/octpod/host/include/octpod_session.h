/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTPOD_SESSION.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Octasic System Development Framework OCTSYSTEM-02.02.00-B264 (2014/12/01)

$Revision: 6274 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTPOD_SESSION_H__
#define __OCTPOD_SESSION_H__

/*****************************  INCLUDE FILES  *******************************/

#include "../../include/octpodapi.h"
#include "../../../common/octtransapi/octtransapi_tcp/include/octtransapi_tcp.h"

/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
extern "C" {
#endif


/*****************************  DEFINES **************************************/

/*--------------------------------------------------------------------------
	Structures
----------------------------------------------------------------------------*/

typedef struct _OCTPODHOSTAPI_SESS_
{
	tOCTTRANSAPI_CONTEXT	TransportContext;
	tOCTTRANSAPI_HANDLE		hTcpTransport;

	tOCT_UINT32				ulTransactionId;

	tOCTTRANSAPI_TCP_OPEN	TcpOpenParms;

} tOCTPODHOSTAPI_SESS, *tPOCTPODHOSTAPI_SESS;


/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif


#endif /* __OCTPOD_SESSION_H__*/

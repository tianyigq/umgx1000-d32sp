/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTPODREMOTEAPI_TRANSACTIONS.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: Transactions to be conveyed over TCP, to the remote POD, over
             the debug link.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Octasic System Development Framework OCTSYSTEM-02.02.00-B264 (2014/12/01)

$Revision: 6274 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTPODREMOTEAPI_TRANSACTIONS_H__
#define __OCTPODREMOTEAPI_TRANSACTIONS_H__

/*****************************  INCLUDE FILES  *******************************/

/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
extern "C" {
#endif


/***************************  DEFINITIONS ************************************/
#define cOCTPOD_PROTO_API_LOW_LEVEL		(1 << 15)
#define cOCTPOD_PROTO_API_HIGH_LEVEL	(0 << 15)

/** Command identifiers **/
/* Low-level API */
#define cOCTPOD_PROTO_CMD_ID_VERSION_GET		( 0 + cOCTPOD_PROTO_API_LOW_LEVEL )
#define cOCTPOD_PROTO_CMD_ID_GPIO_READ			( 1 + cOCTPOD_PROTO_API_LOW_LEVEL )
#define cOCTPOD_PROTO_CMD_ID_GPIO_WRITE			( 2 + cOCTPOD_PROTO_API_LOW_LEVEL )
#define cOCTPOD_PROTO_CMD_ID_GPIO_CONFIG		( 3 + cOCTPOD_PROTO_API_LOW_LEVEL )
#define cOCTPOD_PROTO_CMD_ID_SPI_TRANSACTION	( 4 + cOCTPOD_PROTO_API_LOW_LEVEL )
#define cOCTPOD_PROTO_CMD_ID_LOCK_ACQUIRE		( 5 + cOCTPOD_PROTO_API_LOW_LEVEL )
#define cOCTPOD_PROTO_CMD_ID_LOCK_RELEASE		( 6 + cOCTPOD_PROTO_API_LOW_LEVEL )
#define cOCTPOD_PROTO_CMD_ID_INFO_GET			( 7 + cOCTPOD_PROTO_API_LOW_LEVEL )
#define cOCTPOD_PROTO_CMD_ID_SPI_CONFIGURE		( 8 + cOCTPOD_PROTO_API_LOW_LEVEL )

/* High-level API */
#define cOCTPOD_PROTO_CMD_ID_MEM_READ			( 0 + cOCTPOD_PROTO_API_HIGH_LEVEL )
#define cOCTPOD_PROTO_CMD_ID_MEM_WRITE			( 1 + cOCTPOD_PROTO_API_HIGH_LEVEL )
#define cOCTPOD_PROTO_CMD_ID_IO_READ			( 2 + cOCTPOD_PROTO_API_HIGH_LEVEL )
#define cOCTPOD_PROTO_CMD_ID_IO_WRITE			( 3 + cOCTPOD_PROTO_API_HIGH_LEVEL )
#define cOCTPOD_PROTO_CMD_ID_RESET				( 4 + cOCTPOD_PROTO_API_HIGH_LEVEL )
#define cOCTPOD_PROTO_CMD_ID_STATUS_GET			( 5 + cOCTPOD_PROTO_API_HIGH_LEVEL )
#define cOCTPOD_PROTO_CMD_ID_KEY_SET			( 6 + cOCTPOD_PROTO_API_HIGH_LEVEL )

/** Packet type **/
#define cOCTPOD_PROTO_CMD_TYPE_REQUEST			( 1 )
#define cOCTPOD_PROTO_CMD_TYPE_RESPONSE			( 2 )
#define cOCTPOD_PROTO_CMD_TYPE_NOTIFICATION		( 3 )
	
/***************************  STRUCTURES *************************************/

/*==========================================================================
	Generic header
============================================================================*/

#define cOCTPOD_PROTO_IDENTIFIER	(('O'  << 24) | ('D' << 16) | ('B' << 8 ) | ('G' << 0))
	
typedef struct _OCTPOD_PROTO_HEADER_
{
	tOCT_UINT32	ulIdentifier;
	tOCT_UINT16	usPacketSize;
	tOCT_UINT16	usCommandId;
	tOCT_UINT32	ulFlags;
	tOCT_UINT32	ulUser;
	
} tOCTPOD_PROTO_HEADER, *tPOCTPOD_PROTO_HEADER;

/*==========================================================================
	Low-level protocol
============================================================================*/

/*--------------------------------------------------------------------------
	Version Get command 
----------------------------------------------------------------------------*/

typedef struct
{
	tOCTPOD_PROTO_HEADER	Header;

	/* Voluntarily empty */

} tOCTPOD_PROTO_VERSION_GET_REQ, *tPOCTPOD_PROTO_VERSION_GET_REQ;

typedef struct
{
	tOCTPOD_PROTO_HEADER	Header;

	tOCT_UINT8				szVersion[0];
	
} tOCTPOD_PROTO_VERSION_GET_RSP, *tPOCTPOD_PROTO_VERSION_GET_RSP;
	
/*--------------------------------------------------------------------------
	SPI Transaction command 
----------------------------------------------------------------------------*/

typedef struct
{
	tOCTPOD_PROTO_HEADER	Header;
	
	tOCT_UINT32	ulDeviceIndex;
	tOCT_UINT16	ausData[0];

} tOCTPOD_PROTO_SPI_TRANSACTION_REQ, *tPOCTPOD_PROTO_SPI_TRANSACTION_REQ;

typedef struct
{
	tOCTPOD_PROTO_HEADER	Header;
	
	tOCT_UINT32	ulDeviceIndex;
	tOCT_UINT16	ausData[0];

} tOCTPOD_PROTO_SPI_TRANSACTION_RSP, *tPOCTPOD_PROTO_SPI_TRANSACTION_RSP;

/*--------------------------------------------------------------------------
	SPI Configure command 
----------------------------------------------------------------------------*/

typedef struct
{
	tOCTPOD_PROTO_HEADER	Header;
	
	tOCT_UINT32		ulPolarity;
	tOCT_UINT32		ulPhase;
	tOCT_UINT32		ulClockKhz;

} tOCTPOD_PROTO_SPI_CONFIGURE_REQ, *tPOCTPOD_PROTO_SPI_CONFIGURE_REQ;

typedef struct
{
	tOCTPOD_PROTO_HEADER	Header;
	
} tOCTPOD_PROTO_SPI_CONFIGURE_RSP, *tPOCTPOD_PROTO_SPI_CONFIGURE_RSP;

/*--------------------------------------------------------------------------
	GPIO Read command 
----------------------------------------------------------------------------*/

typedef struct
{
	tOCTPOD_PROTO_HEADER	Header;

	tOCT_UINT32	ulBankIndex;

} tOCTPOD_PROTO_GPIO_READ_REQ, *tPOCTPOD_PROTO_GPIO_READ_REQ;

typedef struct
{
	tOCTPOD_PROTO_HEADER	Header;

	tOCT_UINT32	ulValue;

} tOCTPOD_PROTO_GPIO_READ_RSP, *tPOCTPOD_PROTO_GPIO_READ_RSP;

/*--------------------------------------------------------------------------
	GPIO Write command 
----------------------------------------------------------------------------*/

typedef struct
{
	tOCTPOD_PROTO_HEADER	Header;

	tOCT_UINT32	ulBankIndex;
	tOCT_UINT32	ulPinMask;
	tOCT_UINT32	ulValue;

} tOCTPOD_PROTO_GPIO_WRITE_REQ, *tPOCTPOD_PROTO_GPIO_WRITE_REQ;
	
typedef struct
{
	tOCTPOD_PROTO_HEADER	Header;

	/* Voluntarily empty */

} tOCTPOD_PROTO_GPIO_WRITE_RSP, *tPOCTPOD_PROTO_GPIO_WRITE_RSP;
	
/*--------------------------------------------------------------------------
	GPIO Configuration command 
----------------------------------------------------------------------------*/

typedef struct
{
	tOCTPOD_PROTO_HEADER	Header;

	tOCT_UINT32	ulBankIndex;
	tOCT_UINT32	ulDirection;
	tOCT_UINT32	ulOpenDrain;
	tOCT_UINT32	ulPinMask;

} tOCTPOD_PROTO_GPIO_CONFIG_REQ, *tPOCTPOD_PROTO_GPIO_CONFIG_REQ;
	
typedef struct
{
	tOCTPOD_PROTO_HEADER	Header;

	/* Voluntarily empty */

} tOCTPOD_PROTO_GPIO_CONFIG_RSP, *tPOCTPOD_PROTO_GPIO_CONFIG_RSP;
	
/*--------------------------------------------------------------------------
	Lock Acquire command 
----------------------------------------------------------------------------*/

typedef struct
{
	tOCTPOD_PROTO_HEADER	Header;

	tOCT_UINT32	fForce;

} tOCTPOD_PROTO_LOCK_ACQUIRE_REQ, *tPOCTPOD_PROTO_LOCK_ACQUIRE_REQ;
	
typedef struct
{
	tOCTPOD_PROTO_HEADER	Header;

	tOCT_UINT32	fAcquired;

} tOCTPOD_PROTO_LOCK_ACQUIRE_RSP, *tPOCTPOD_PROTO_LOCK_ACQUIRE_RSP;
	

/*--------------------------------------------------------------------------
	Lock Release command 
----------------------------------------------------------------------------*/

typedef struct
{
	tOCTPOD_PROTO_HEADER	Header;

	/* Voluntarily empty */

} tOCTPOD_PROTO_LOCK_RELEASE_REQ, *tPOCTPOD_PROTO_LOCK_RELEASE_REQ;

typedef struct
{
	tOCTPOD_PROTO_HEADER	Header;

	/* Voluntarily empty */

} tOCTPOD_PROTO_LOCK_RELEASE_RSP, *tPOCTPOD_PROTO_LOCK_RELEASE_RSP;
	
	
/*--------------------------------------------------------------------------
	Info command 
----------------------------------------------------------------------------*/

typedef struct
{
	tOCTPOD_PROTO_HEADER	Header;

	/* Voluntarily empty */

} tOCTPOD_PROTO_INFO_GET_REQ, *tPOCTPOD_PROTO_INFO_GET_REQ;

typedef struct
{
	tOCTPOD_PROTO_HEADER	Header;

	tOCT_UINT32		ulLastDeviceIndex;
	tOCT_UINT32		ulLastBankIndex;

	tOCT_UINT8		szInfo[0];

} tOCTPOD_PROTO_INFO_GET_RSP, *tPOCTPOD_PROTO_INFO_GET_RSP;
	
/*==========================================================================
	High-level protocol
============================================================================*/

/*--------------------------------------------------------------------------
	Request Header
----------------------------------------------------------------------------*/

typedef struct _OCTPOD_PROTO_HIGH_LEVEL_REQ_HEADER_
{
	tOCTPOD_PROTO_HEADER	Common;

	tOCT_UINT32	ulDeviceIndex;
	tOCT_UINT32	ulReserved; /* ...So request and response have the same size */
	
} tOCTPOD_PROTO_HIGH_LEVEL_REQ_HEADER, *tPOCTPOD_PROTO_HIGH_LEVEL_REQ_HEADER;

/*--------------------------------------------------------------------------
	Response Header
----------------------------------------------------------------------------*/

typedef struct _OCTPOD_PROTO_HIGH_LEVEL_RSP_HEADER_
{
	tOCTPOD_PROTO_HEADER	Common;

	tOCT_UINT32	ulDeviceIndex;
	tOCT_UINT32	ulReturnCode;
	
} tOCTPOD_PROTO_HIGH_LEVEL_RSP_HEADER, *tPOCTPOD_PROTO_HIGH_LEVEL_RSP_HEADER;


/*--------------------------------------------------------------------------
	Memory Read command 
----------------------------------------------------------------------------*/

#define cOCTPOD_PROTO_MEM_READ_FLAGS_PLAINTEXT	( 1 << 0 )

typedef struct
{
	tOCTPOD_PROTO_HIGH_LEVEL_REQ_HEADER	Header;

	tOCT_UINT32	ulAddress;
	tOCT_UINT32	ulFlags;
	tOCT_UINT32	ulNumByte;

} tOCTPOD_PROTO_MEM_READ_REQ, *tPOCTPOD_PROTO_MEM_READ_REQ;

typedef struct
{
	tOCTPOD_PROTO_HIGH_LEVEL_RSP_HEADER	Header;

	tOCT_UINT32	ulNumByte;
	tOCT_UINT8	abyData[0];

} tOCTPOD_PROTO_MEM_READ_RSP, *tPOCTPOD_PROTO_MEM_READ_RSP;

/*--------------------------------------------------------------------------
	Memory Write command 
----------------------------------------------------------------------------*/

#define cOCTPOD_PROTO_MEM_WRITE_FLAGS_PLAINTEXT	( 1 << 0 )
	
typedef struct
{
	tOCTPOD_PROTO_HIGH_LEVEL_REQ_HEADER	Header;

	tOCT_UINT32	ulAddress;
	tOCT_UINT32	ulFlags;	
	tOCT_UINT32	ulMulticastMask;	
	tOCT_UINT8	abyData[0];

} tOCTPOD_PROTO_MEM_WRITE_REQ, *tPOCTPOD_PROTO_MEM_WRITE_REQ;

typedef struct
{
	tOCTPOD_PROTO_HIGH_LEVEL_RSP_HEADER	Header;

	tOCT_UINT32	ulNumByte;

} tOCTPOD_PROTO_MEM_WRITE_RSP, *tPOCTPOD_PROTO_MEM_WRITE_RSP;


/*--------------------------------------------------------------------------
	Io Read command 
----------------------------------------------------------------------------*/

typedef struct
{
	tOCTPOD_PROTO_HIGH_LEVEL_REQ_HEADER	Header;

	tOCT_UINT32	ulNumDword;
	tOCT_UINT32	ulAddress;

} tOCTPOD_PROTO_IO_READ_REQ, *tPOCTPOD_PROTO_IO_READ_REQ;

typedef struct
{
	tOCTPOD_PROTO_HIGH_LEVEL_RSP_HEADER	Header;

	tOCT_UINT32	ulNumDword;
	tOCT_UINT32	aulData[0];

} tOCTPOD_PROTO_IO_READ_RSP, *tPOCTPOD_PROTO_IO_READ_RSP;

/*--------------------------------------------------------------------------
	Io Write command 
----------------------------------------------------------------------------*/

typedef struct
{
	tOCTPOD_PROTO_HIGH_LEVEL_REQ_HEADER	Header;

	tOCT_UINT32	ulAddress;
	tOCT_UINT32	aulData[0];

} tOCTPOD_PROTO_IO_WRITE_REQ, *tPOCTPOD_PROTO_IO_WRITE_REQ;

typedef struct
{
	tOCTPOD_PROTO_HIGH_LEVEL_RSP_HEADER	Header;

	tOCT_UINT32	ulNumDword;

} tOCTPOD_PROTO_IO_WRITE_RSP, *tPOCTPOD_PROTO_IO_WRITE_RSP;


/*--------------------------------------------------------------------------
	Reset command 
----------------------------------------------------------------------------*/

#define cOCTPOD_PROTO_RESET_FLAGS_OCT_MA	( 1 << 0 )
#define cOCTPOD_PROTO_RESET_FLAGS_CST_MA	( 1 << 1 )
#define cOCTPOD_PROTO_RESET_FLAGS_BDI		( 1 << 2 )
#define cOCTPOD_PROTO_RESET_FLAGS_DEVICE	( 1 << 3 )
	
typedef struct
{
	tOCTPOD_PROTO_HIGH_LEVEL_REQ_HEADER	Header;

	tOCT_UINT32	ulFlags;

} tOCTPOD_PROTO_RESET_REQ, *tPOCTPOD_PROTO_RESET_REQ;

typedef struct
{
	tOCTPOD_PROTO_HIGH_LEVEL_RSP_HEADER	Header;

	/* Voluntarily empty */

} tOCTPOD_PROTO_RESET_RSP, *tPOCTPOD_PROTO_RESET_RSP;

/*--------------------------------------------------------------------------
	Status Get command 
----------------------------------------------------------------------------*/

/* TODO #define cOCTPOD_PROTO_STATUS_FLAGS_NOTIFY	( 1 << 0 ) */
	
typedef struct
{
	tOCTPOD_PROTO_HIGH_LEVEL_REQ_HEADER	Header;

	tOCT_UINT32	ulFlags;

} tOCTPOD_PROTO_STATUS_GET_REQ, *tPOCTPOD_PROTO_STATUS_GET_REQ;

typedef struct
{
	tOCTPOD_PROTO_HIGH_LEVEL_RSP_HEADER	Header;

	tOCT_UINT32	fReset;

	struct
	{
		tOCT_UINT32	ulState;
		tOCT_UINT32	ulPc;

	} aCore[ cOCTPOD_MAX_CORES ];
	
} tOCTPOD_PROTO_STATUS_GET_RSP, *tPOCTPOD_PROTO_STATUS_GET_RSP;
	

/*--------------------------------------------------------------------------
	Key Set Command
----------------------------------------------------------------------------*/

typedef struct
{
	tOCTPOD_PROTO_HIGH_LEVEL_REQ_HEADER	Header;

	tOCT_UINT32	ulKeyHigh;
	tOCT_UINT32	ulKeyLow;

} tOCTPOD_PROTO_KEY_SET_REQ, *tPOCTPOD_PROTO_KEY_SET_REQ;

typedef struct
{
	tOCTPOD_PROTO_HIGH_LEVEL_RSP_HEADER	Header;

	/* Voluntarily empty */
	
} tOCTPOD_PROTO_KEY_SET_RSP, *tPOCTPOD_PROTO_KEY_SET_RSP;


/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif


#endif /* __OCTPODREMOTEAPI_TRANSACTIONS_H__*/

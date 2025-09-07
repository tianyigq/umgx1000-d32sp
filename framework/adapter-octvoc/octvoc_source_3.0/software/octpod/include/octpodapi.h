/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTPODAPI.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description:


This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Octasic System Development Framework OCTSYSTEM-02.02.00-B264 (2014/12/01)

$Revision: 8098 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTPODAPI_H__
#define __OCTPODAPI_H__

/*****************************  INCLUDE FILES  *******************************/
#include "octpodapi_rc.h"
#include "../../include/octdev_types.h"

#ifdef cOCTPODAPI_CONTROL_HOST
#include "../../common/octtransapi/include/octtransapi.h"
#endif /*  cOCTPODAPI_CONTROL_HOST */

/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
extern "C" {
#endif


/*****************************  DEFINES **************************************/

/*----------------------------------------------------------------------------
	Limits
----------------------------------------------------------------------------*/
#define cOCTPOD_MAX_READ_BYTES				(248*sizeof(tOCT_UINT32))
#define cOCTPOD_MAX_WRITE_BYTES				(248*sizeof(tOCT_UINT32))
#define cOCTPOD_MAX_SPI_TRANSACTION_BYTES	(0x400)

#define cOCTPOD_MAX_CORES		(24)

/* The size for string responses */
#define cOCTPOD_STRING_RESPONSE_SIZE	(512)

/* Maximum number of PODs that may be discovered at once */
#define cOCTPOD_MAX_DISCOVERED_PODS	(32)

/*----------------------------------------------------------------------------
	API Defaults
----------------------------------------------------------------------------*/
#define cOCTPOD_IP_ADDRESS_DEFAULT	(0xC0A800C8)
#define cOCTPOD_TCP_PORT_DEFAULT	(51966)

/*----------------------------------------------------------------------------
	API Device controled
----------------------------------------------------------------------------*/
#define tOCTPODAPI_DEVICE_TYPE_ENUM				tOCT_UINT32
#define cOCTPODAPI_DEVICE_TYPE_ENUM_UNKNOWN		0
#define cOCTPODAPI_DEVICE_TYPE_ENUM_OCT2224		1

/*----------------------------------------------------------------------------
	API Session type
----------------------------------------------------------------------------*/

typedef void			*tPOCTPODAPI_SESS;

/*----------------------------------------------------------------------------
	API Constants
----------------------------------------------------------------------------*/

/*	SPI port settings */
#define cOCTPOD_SPI_PORT_SPEED_HIGH		(0xfffffffe)	/* Request that the porting
															   uses its high clock rate */
	
/*----------------------------------------------------------------------------
	Enumerated values
----------------------------------------------------------------------------*/

/* Core states */
#define tOCTPOD_CORE_STATE_ENUM				tOCT_UINT32
#define cOCTPOD_CORE_STATE_ENUM_RUNNING		(0)
#define cOCTPOD_CORE_STATE_ENUM_RESET		(1)
#define cOCTPOD_CORE_STATE_ENUM_HALTED		(2)
#define cOCTPOD_CORE_STATE_ENUM_TRAP		(3)

 

/***************************  STRUCTURES *************************************/
/*==========================================================================
	Porting layer pointers
============================================================================*/

#ifdef cOCTPODAPI_EMBEDDED
typedef struct _OCTPODAPI_SIGNAL_
{
	tOCT_UINT32	ulBankIndex;
	tOCT_UINT32	ulPinMask;
	
} tOCTPODAPI_SIGNAL, *tPOCTPODAPI_SIGNAL;

#endif /* cOCTPODAPI_EMBEDDED */


/*==========================================================================
	API call parameters
============================================================================*/

#ifdef cOCTPODAPI_CONTROL_HOST
/*--------------------------------------------------------------------------
	Pod discovery Parameters (host API)
----------------------------------------------------------------------------*/
typedef struct 
{
	tOCTTRANSAPI_TCP_ADDRESS	TcpAddress;		/* Pod Tcp Address */
	tOCT_UINT8					szInfo[cOCTPOD_STRING_RESPONSE_SIZE];	/* Discovered POD information string */

} tOCTPODAPI_DISCOVERED_POD, *tPOCTPODAPI_DISCOVERED_POD;

typedef struct
{
	/* IN */
	tOCTTRANSAPI_CONTEXT		UdpContext;			/* Udp transport context */
	tOCT_UINT32					ulLocalHostIndex;	/* Local host (i.e. IP address) index on which pod discovery should be performed */
	tOCT_UINT32					ulTimeoutMs;		/* The amout of time we wait for responses to come in */

	/* OUT */
	tOCT_UINT32					ulNumPods;			/* Number of pods discovered */
	tOCTPODAPI_DISCOVERED_POD	aPod[ cOCTPOD_MAX_DISCOVERED_PODS ];

} tOCTPODAPI_DISCOVER_PARMS, *tPOCTPODAPI_DISCOVER_PARMS;
#endif /* cOCTPODAPI_CONTROL_HOST */


#ifdef cOCTPODAPI_EMBEDDED
/*--------------------------------------------------------------------------
	Open API Session Parameters (embedded API)
----------------------------------------------------------------------------*/

typedef struct
{
	/* Porting contexts */
	void * pSpiPortContext;
	void * pGpioContext;
	void * pOctOsalContext;

	/* Board-specific pin descriptions */
	tOCTPODAPI_SIGNAL		OctasicMaintenanceSignal;
	tOCTPODAPI_SIGNAL		CustomerMaintenanceSignal;
	tOCTPODAPI_SIGNAL		ResetSignal;

	tOCT_UINT32				ulBdiTimeoutMs; /* The amout of time we wait for the BDI interface to become available */
	
} tOCTPODAPI_SESS_OPEN_PARMS, *tPOCTPODAPI_SESS_OPEN_PARMS;
#endif /* cOCTPODAPI_EMBEDDED */

#ifdef cOCTPODAPI_CONTROL_HOST
/*--------------------------------------------------------------------------
	Open API Session Parameters (control host API)
----------------------------------------------------------------------------*/

typedef struct
{
	void *						pUserContext;	/* Application User Context */
	tOCTTRANSAPI_TCP_ADDRESS	TcpAddress;		/* Destination Tcp Address: 
													Default address: 192.168.0.200:2224 */

	tOCT_UINT32					ulTimeoutMs;

} tOCTPODAPI_SESS_OPEN_PARMS, *tPOCTPODAPI_SESS_OPEN_PARMS;
#endif /* cOCTPODAPI_CONTROL_HOST */

#if !defined( cOCTPODAPI_CONTROL_HOST ) && !defined( cOCTPODAPI_EMBEDDED )
#	error( cOCTPODAPI_CONTROL_HOST or cOCTPODAPI_EMBEDDED must be defined )
#endif

/*--------------------------------------------------------------------------
	API Get Instance Size Parameters 
----------------------------------------------------------------------------*/

typedef struct
{
	/* IN */
	tPOCTPODAPI_SESS_OPEN_PARMS		pSessionOpenParms;	/* Pointer to the tOCTPODAPI_SESS_OPEN_PARMS structure supplied to the OctPodApiSessOpen() function. */

	/* OUT */
	tOCT_UINT32						ulRequiredSize;		/* Size in bytes of the OCTPODAPI session context. */

} tOCTPODAPI_SESS_GET_SIZE_PARMS, *tPOCTPODAPI_SESS_GET_SIZE_PARMS;

/*--------------------------------------------------------------------------
	Close API Session Parameters 
----------------------------------------------------------------------------*/

typedef struct
{
	tOCT_UINT32		ulUnused;

} tOCTPODAPI_SESS_CLOSE_PARMS, *tPOCTPODAPI_SESS_CLOSE_PARMS;

/*--------------------------------------------------------------------------
	Version Get API Session Parameters 
----------------------------------------------------------------------------*/

typedef struct
{
	tOCT_UINT8		szVersion[cOCTPOD_STRING_RESPONSE_SIZE];	/* String containing version number of all relevant components */

} tOCTPODAPI_VERSION_GET_PARMS, *tPOCTPODAPI_VERSION_GET_PARMS;

/*--------------------------------------------------------------------------
	Spi transaction Parameters 
----------------------------------------------------------------------------*/

typedef struct
{
	/* IN */
	tOCT_UINT32		ulDeviceIndex;	/* Targeted SPI device */
	tOCT_UINT32		ulNumWord;		/* Number of UINT16s in ausData[] */

	/* IN/OUT */
	tOCT_UINT16		ausData[cOCTPOD_MAX_SPI_TRANSACTION_BYTES/sizeof(tOCT_UINT16) + 2];	/* Transaction data */

} tOCTPODAPI_SPI_TRANSACTION_PARMS, *tPOCTPODAPI_SPI_TRANSACTION_PARMS;

/*--------------------------------------------------------------------------
	Spi Configure Parameters
----------------------------------------------------------------------------*/

typedef struct
{
	/* IN */
	tOCT_UINT32		ulPolarity;	/* Polarity - '0' indicates SPI clock is low between transactions
								              '1' indicates SPI clock is high between transactions. */
	tOCT_UINT32		ulPhase;	/* Phase - '0' indicates that the first bit of a transaction begins
								               with the falling edge of the chip select signal
										   '1' indicates that the first bit of a transaction begins
										       with the first transition of the clock signal */
	tOCT_UINT32		ulClockKhz;	/* The requested SPI clock rate, in kilohertz. Set this field to
								   cOCTPOD_SPI_PORT_SPEED_HIGH to request that te porting uses
								   its high clock speed */

} tOCTPODAPI_SPI_CONFIGURE_PARMS, *tPOCTPODAPI_SPI_CONFIGURE_PARMS;


/*--------------------------------------------------------------------------
	Gpio Read Parameters 
----------------------------------------------------------------------------*/

typedef struct
{
	/* IN */
	tOCT_UINT32		ulBankIndex;	/* Targeted GPIO bank */

	/* OUT */
	tOCT_UINT32		ulValue;	/* Read Value */

} tOCTPODAPI_GPIO_READ_PARMS, *tPOCTPODAPI_GPIO_READ_PARMS;

/*--------------------------------------------------------------------------
	Gpio Write Parameters 
----------------------------------------------------------------------------*/

typedef struct
{
	/* IN */
	tOCT_UINT32		ulBankIndex;/* Targeted GPIO bank */
	tOCT_UINT32		ulValue;	/* Write Value */
	tOCT_UINT32		ulPinMask;	/* Write mask - a bit set to 1 indicates that
								   the corresponding pin is to be written to;
								   other pins are left untouched */

} tOCTPODAPI_GPIO_WRITE_PARMS, *tPOCTPODAPI_GPIO_WRITE_PARMS;


/*--------------------------------------------------------------------------
	Gpio Configure Parameters
----------------------------------------------------------------------------*/

typedef struct
{
	/* IN */
	tOCT_UINT32		ulBankIndex;/* Targeted GPIO bank */
	tOCT_UINT32		ulDirection;/* Direction for the corresponding pin - '1'
								   indicates an output, '0' indicates an input */
	tOCT_UINT32		ulOpenDrain;/* For output pins, a 1 indicates that the
								   corresponding pin is to be an open drain
								   type */
	tOCT_UINT32		ulPinMask;	/* mask - a bit set to 1 indicates that the
								   corresponding pin is to be configrued;
								   other pins are left untouched */

} tOCTPODAPI_GPIO_CONFIGURE_PARMS, *tPOCTPODAPI_GPIO_CONFIGURE_PARMS;


/*--------------------------------------------------------------------------
	Info Get Parameters
----------------------------------------------------------------------------*/

typedef struct
{
	/* OUT */
	tOCT_UINT32		ulLastDeviceIndex;	/* Highest value that may be accepted for an SPI device index */
	tOCT_UINT32		ulLastBankIndex;	/* Highest value that may be accepted for a GPIO bank index */
	tOCT_UINT8		szInfo[cOCTPOD_STRING_RESPONSE_SIZE];		/* Addinitonal information string */

} tOCTPODAPI_INFO_GET_PARMS, *tPOCTPODAPI_INFO_GET_PARMS;


#ifdef cOCTPODAPI_CONTROL_HOST
/*--------------------------------------------------------------------------
	Lock Acquire Parameters
----------------------------------------------------------------------------*/

typedef struct
{
	/* IN */
	tOCT_UINT32		fForce;	/* Forcibly acquire the lock, interrupting any
							   ongoing transaction */

} tOCTPODAPI_LOCK_ACQUIRE_PARMS, *tPOCTPODAPI_LOCK_ACQUIRE_PARMS;


/*--------------------------------------------------------------------------
	Lock Release Parameters
----------------------------------------------------------------------------*/

typedef struct
{
	tOCT_UINT32		ulUnused;

} tOCTPODAPI_LOCK_RELEASE_PARMS, *tPOCTPODAPI_LOCK_RELEASE_PARMS;


#endif /* cOCTPODAPI_CONTROL_HOST */

/*--------------------------------------------------------------------------
	Device Info Get Parameters
----------------------------------------------------------------------------*/

typedef struct
{
	/* IN */
	tOCT_UINT32		ulDeviceIndex;	/* Targeted device */
	/* OUT */
	tOCTPODAPI_DEVICE_TYPE_ENUM		DeviceType;	/* The type of device that can be reached at that device index */

} tOCTPODAPI_DEVICE_INFO_GET_PARMS, *tPOCTPODAPI_DEVICE_INFO_GET_PARMS;

/*--------------------------------------------------------------------------
	Device Mem Read Parameters
----------------------------------------------------------------------------*/

typedef struct
{
	/* IN */
	tOCT_UINT32		ulDeviceIndex;	/* Targeted device */
	tOCT_UINT32		ulAddress;		/* Targeted address, within the device */
	tOCT_UINT32		fPlaintext;		/* Access is to be read as plaintext */

	/* IN/OUT */
	tOCT_UINT32		ulNumByte;	/* In: requested byte count, Out: returned byte count */

	/* OUT */
	tOCT_UINT8		*pbyData;			/* Data read (zero-copy variant); will proceed if pbyData is not NULL. must be at least size ulNumByte */
	tOCT_UINT8		abyData[cOCTPOD_MAX_READ_BYTES];	/* Data read */

} tOCTPODAPI_DEVICE_MEM_READ_PARMS, *tPOCTPODAPI_DEVICE_MEM_READ_PARMS;

/*--------------------------------------------------------------------------
	Device Mem Write Parameters
----------------------------------------------------------------------------*/

typedef struct
{
	/* IN */
	tOCT_UINT32		ulDeviceIndex;		/* Targeted device */
	tOCT_UINT32		ulAddress;			/* Targeted address, within the device */
	tOCT_UINT32		fPlaintext;			/* Access is to be written plaintext */
	tOCT_UINT32		ulMulticastMask;	/* BitMask of the slaves to multicast to. 0 if multicasting is not to be used. */
	tOCT_UINT8		*pbyData;			/* Data to write (zero-copy variant); will proceed if pbyData is not NULL */
	tOCT_UINT8		abyData[cOCTPOD_MAX_WRITE_BYTES];	/* Data to write */

	/* IN/OUT */
	tOCT_UINT32		ulNumByte;	/* In: requested byte count, Out: returned byte count */

} tOCTPODAPI_DEVICE_MEM_WRITE_PARMS, *tPOCTPODAPI_DEVICE_MEM_WRITE_PARMS;


/*--------------------------------------------------------------------------
	Device Io Read Parameters
----------------------------------------------------------------------------*/

typedef struct
{
	/* IN */
	tOCT_UINT32		ulDeviceIndex;	/* Targeted device */
	tOCT_UINT32		ulAddress;		/* Targeted address, within the device */

	/* IN/OUT */
	tOCT_UINT32		ulNumDword;		/* In: requested dword count, Out: returned dword count */

	/* OUT */
	tOCT_UINT32		aulData[cOCTPOD_MAX_READ_BYTES/sizeof(tOCT_UINT32)];	/* Data read */

} tOCTPODAPI_DEVICE_IO_READ_PARMS, *tPOCTPODAPI_DEVICE_IO_READ_PARMS;

/*--------------------------------------------------------------------------
	Device Io Write Parameters
----------------------------------------------------------------------------*/

typedef struct
{
	/* IN */
	tOCT_UINT32		ulDeviceIndex;	/* Targeted device */
	tOCT_UINT32		ulAddress;		/* Targeted address, within the device */
	tOCT_UINT32		aulData[cOCTPOD_MAX_WRITE_BYTES/sizeof(tOCT_UINT32)];	/* Data to write */

	/* IN/OUT */
	tOCT_UINT32		ulNumDword;		/* In: requested dword count, Out: returned dword count */

} tOCTPODAPI_DEVICE_IO_WRITE_PARMS, *tPOCTPODAPI_DEVICE_IO_WRITE_PARMS;

/*--------------------------------------------------------------------------
	Device Reset Parameters
----------------------------------------------------------------------------*/

typedef struct
{
	/* IN */
	tOCT_UINT32		ulDeviceIndex;			/* Targeted device */
	tOCT_UINT32		fDevice;				/* Perform a device reset by asserting the reset pin */
	tOCT_UINT32		fBdi;					/* Reset the device's debug interface by sending a reset command */
	tOCT_UINT32		fOctasicMaintenance;	/* Assert the Octasic maintenance access pin */
	tOCT_UINT32		fCustomerMaintenance;	/* Assert the customer maintenance access pin */

} tOCTPODAPI_DEVICE_RESET_PARMS, *tPOCTPODAPI_DEVICE_RESET_PARMS;

/*--------------------------------------------------------------------------
	Device Status Get Parameters
----------------------------------------------------------------------------*/
typedef struct
{
	tOCTPOD_CORE_STATE_ENUM	State;
	tOCT_UINT32				ulProgramCounter;

} tOCTPOD_CORE_STATE, *tPOCTPOD_CORE_STATE;


typedef struct
{
	/* IN */
	tOCT_UINT32		ulDeviceIndex;	/* Targeted device */

	/* OUT */
	tOCT_UINT32			fReset;		/* True when device reset is asserted */
	tOCTPOD_CORE_STATE	aCore[cOCTPOD_MAX_CORES];


} tOCTPODAPI_DEVICE_STATUS_GET_PARMS, *tPOCTPODAPI_DEVICE_STATUS_GET_PARMS;

/*--------------------------------------------------------------------------
	Device Key Set Parameters
----------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	ulMostSignificant;
	tOCT_UINT32	ulLeastSignificant;

} tOCTPOD_DEVICE_KEY, *tPOCTPOD_DEVICE_KEY;


typedef struct
{
	/* IN */
	tOCT_UINT32		ulDeviceIndex;	/* Targeted device */
	tOCTPOD_DEVICE_KEY	Key;

} tOCTPODAPI_DEVICE_KEY_SET_PARMS, *tPOCTPODAPI_DEVICE_KEY_SET_PARMS;



/*****************************  FUNCTIONS ************************************/

#ifdef cOCTPODAPI_CONTROL_HOST
tOCT_UINT32 OctPodApiDiscover(						
								tPOCTPODAPI_DISCOVER_PARMS				f_pParms
								);											
#endif /* cOCTPODAPI_CONTROL_HOST */
																			
tOCT_UINT32 OctPodApiSessGetSize (						
								tPOCTPODAPI_SESS_GET_SIZE_PARMS			f_pParms
								);											
																			
tOCT_UINT32 OctPodApiSessOpen(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_SESS_OPEN_PARMS				f_pParms
								);											
																			
tOCT_UINT32 OctPodApiSessClose(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_SESS_CLOSE_PARMS			f_pParms
								);											

/* NOTE: f_pSession is optional for this call */
tOCT_UINT32 OctPodApiVersionGet(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_VERSION_GET_PARMS			f_pParms
								);											
																			
tOCT_UINT32 OctPodApiSpiTransaction(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_SPI_TRANSACTION_PARMS		f_pParms
								);
																			
tOCT_UINT32 OctPodApiSpiConfigure(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_SPI_CONFIGURE_PARMS			f_pParms
								);

tOCT_UINT32 OctPodApiGpioRead(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_GPIO_READ_PARMS				f_pParms
								);
																			
tOCT_UINT32 OctPodApiGpioWrite(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_GPIO_WRITE_PARMS			f_pParms
								);
																			
tOCT_UINT32 OctPodApiGpioConfigure(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_GPIO_CONFIGURE_PARMS		f_pParms
								);

tOCT_UINT32 OctPodApiInfoGet(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_INFO_GET_PARMS				f_pParms
								);

#ifdef cOCTPODAPI_CONTROL_HOST
tOCT_UINT32 OctPodApiLockAcquire(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_LOCK_ACQUIRE_PARMS			f_pParms
								);

tOCT_UINT32 OctPodApiLockRelease(
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_LOCK_RELEASE_PARMS			f_pParms
								);

#endif /* cOCTPODAPI_CONTROL_HOST */

tOCT_UINT32 OctPodApiDeviceInfoGet(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_DEVICE_INFO_GET_PARMS		f_pParms
								);
																			
tOCT_UINT32 OctPodApiDeviceMemRead(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_DEVICE_MEM_READ_PARMS		f_pParms
								);
																			
tOCT_UINT32 OctPodApiDeviceMemWrite(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_DEVICE_MEM_WRITE_PARMS		f_pParms
								);

tOCT_UINT32 OctPodApiDeviceIoRead(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_DEVICE_IO_READ_PARMS		f_pParms
								);
																			
tOCT_UINT32 OctPodApiDeviceIoWrite(						
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_DEVICE_IO_WRITE_PARMS		f_pParms
								);

tOCT_UINT32 OctPodApiDeviceReset(
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_DEVICE_RESET_PARMS			f_pParms
								);
																			
tOCT_UINT32 OctPodApiDeviceStatusGet(
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_DEVICE_STATUS_GET_PARMS		f_pParms
								);
																			
tOCT_UINT32 OctPodApiDeviceKeySet(
								tPOCTPODAPI_SESS						f_pSession,
								tPOCTPODAPI_DEVICE_KEY_SET_PARMS		f_pParms
								);
																			



/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif


#endif /* __OCTPODAPI_H__*/

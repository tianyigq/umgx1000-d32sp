/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTPOD_SYS_BDI.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: Structures and definitions of system BDI commands

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Octasic System Development Framework OCTSYSTEM-02.02.00-B264 (2014/12/01)

$Revision: 10895 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTPOD_SYS_BDI_H__
#define __OCTPOD_SYS_BDI_H__

/*****************************  INCLUDE FILES  *******************************/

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
#define cOCTPOD_SYS_BDI_BUFFER_SIZE_BYTES	(256*4)
#define cMAX_SYS_BDI_TRANSACTION_SIZE		(cOCTPOD_SYS_BDI_BUFFER_SIZE_BYTES + sizeof(tOCTPOD_SYS_BDI_CMD_READ_BUFFER) + sizeof(tOCTPOD_SYS_BDI_STATUS))

#ifndef cOCTPOD_SYS_BDI_COMMAND_TIMEOUT
#	define cOCTPOD_SYS_BDI_COMMAND_TIMEOUT	(500) // in milliseconds
#endif
#define cOCTPOD_SYS_BDI_RESET_TIMEOUT		(500) // in milliseconds

/*----------------------------------------------------------------------------
	Fields
----------------------------------------------------------------------------*/

/* System BDI commands */
#define tOCTPOD_SYS_BDI_CMD						tOCT_UINT16
#define cOCTPOD_SYS_BDI_CMD_IDLE				(0x0000)
#define cOCTPOD_SYS_BDI_CMD_SET_KEY				(0x2000)
#define cOCTPOD_SYS_BDI_CMD_READ_BUFFER			(0x4000)
#define cOCTPOD_SYS_BDI_CMD_WRITE_BUFFER		(0x6000)
#define cOCTPOD_SYS_BDI_CMD_IODMA_WRITE			(0xf000)
#define cOCTPOD_SYS_BDI_CMD_IODMA_READ_EXECUTE	(0xf400)
#define cOCTPOD_SYS_BDI_CMD_IODMA_READ_DATA		(0xf800)
#define cOCTPOD_SYS_BDI_CMD_RESET				(0xe65a)
#define cOCTPOD_SYS_BDI_CMD_MEMDMA_EXECUTE		(0xecff)

/* System BDI status fields */
#define tOCTPOD_SYS_BDI_STATUS					tOCT_UINT16
#define cOCTPOD_SYS_BDI_STATUS_HEADER_VALUE		(0xc000)					
#define cOCTPOD_SYS_BDI_STATUS_HEADER_MASK		(0xe000)					
#define cOCTPOD_SYS_BDI_STATUS_SOURCE_SPI		(0x1000)					
#define cOCTPOD_SYS_BDI_STATUS_ERROR_BUFFER		(0x0800)					
#define cOCTPOD_SYS_BDI_STATUS_ERROR_BUSY		(0x0400)					
#define cOCTPOD_SYS_BDI_STATUS_ERROR_DMA		(0x0200)					
#define cOCTPOD_SYS_BDI_STATUS_BUSY				(0x0100)					


/* Mem DMA commands */
#define cOCTPOD_DMA_CMD_TYPE_READ_PLAINTEXT		(0x02)
#define cOCTPOD_DMA_CMD_TYPE_READ				(0x04)
#define cOCTPOD_DMA_CMD_TYPE_CORE_TO_CORE_READ	(0x08)
#define cOCTPOD_DMA_CMD_TYPE_CORE_TO_CORE_WRITE	(0x09)
#define cOCTPOD_DMA_CMD_TYPE_WRITE_PLAINTEXT	(0x13)
#define cOCTPOD_DMA_CMD_TYPE_WRITE				(0x15)

/* DMA bus widths */
#define cOCTPOD_DMA_CMD_BUS_WIDTH_16BITS		(2)
#define cOCTPOD_DMA_CMD_BUS_WIDTH_32BITS		(3)


/* Mem Dma command field bit positions */
#define cOCTPOD_DMA_CMD_TYPE_POSITION			(0)
#define cOCTPOD_DMA_CMD_BUS_WIDTH_POSITION		(5)
#define cOCTPOD_DMA_CMD_SIZE_BIT_POSITION		(7)
#define cOCTPOD_DMA_CMD_MULTICAST_POSITION		(26)
#define cOCTPOD_DMA_CMD_COMPLEX_ADD_POSITION	(27)
#define cOCTPOD_DMA_CMD_REPORT_ERRORS_POSITION	(29)


/*----------------------------------------------------------------------------
	Well-known memory addresses
----------------------------------------------------------------------------*/

#define cOCT22XX_MEMDMA_BASE			(0x80000000)
#define cOCT22XX_IOMAP_BASE				(0x90000000)
#define cOCTPOD_SYS_BDI_BUFFER_BASE 	(0x88020000)
#define cOCT22XX_CORE_EN_REG			(0x9003C054)
#define cOCT22XX_ALT_CORE_EN_REG		(0x9003C058)
#define cOCT22XX_ID_CFG_REG				(0x9000F814)

#define cOCT22XX_CORE0_REGS_BASE		cOCT22XX_IOMAP_BASE
#define cOCT22XX_CORE_REGS_SIZE			(0x200)
	

#define cOCT2224_REV0_ID_CFG_VALUE		(0x0007)

/*----------------------------------------------------------------------------
	Macros
----------------------------------------------------------------------------*/

#define mSPI_PORTING_RC_2_PODAPI_RC( _PortingRc )									\
	((_PortingRc) >= cOCTSPI_RC_OK			? cOCTPODAPI_RC_OK :					\
	((_PortingRc) == cOCTSPI_RC_TIMEOUT 	? cOCTPODAPI_RC_SPI_PORTING_TIMEOUT :	\
	((_PortingRc) == cOCTSPI_RC_BAD_PARAM 	? cOCTPODAPI_RC_BAD_PARAM :				\
											  cOCTPODAPI_RC_SPI_PORTING_ERROR )))
	
#define mOCTPOD_DMA_BUILD_COMMAND( _f_Command, _f_ulDmaCommand, _f_ulSizeByte, _f_fMulticast ) \
do { 																												\
	(_f_Command).usHigh = (tOCT_UINT16)	( 1              << (cOCTPOD_DMA_CMD_REPORT_ERRORS_POSITION - 16)) |		\
										((_f_fMulticast) << (cOCTPOD_DMA_CMD_COMPLEX_ADD_POSITION - 16)) |			\
										((_f_fMulticast) << (cOCTPOD_DMA_CMD_MULTICAST_POSITION   - 16)) |			\
										((_f_ulSizeByte) >> (6)) ;													\
	(_f_Command).usLow  = (tOCT_UINT16)((_f_ulSizeByte) << (cOCTPOD_DMA_CMD_SIZE_BIT_POSITION + 3)) | 				\
										(cOCTPOD_DMA_CMD_BUS_WIDTH_32BITS << cOCTPOD_DMA_CMD_BUS_WIDTH_POSITION) |	\
										((_f_ulDmaCommand) << (cOCTPOD_DMA_CMD_TYPE_POSITION)) ;					\
} while(0)

/***************************  STRUCTURES *************************************/

typedef struct
{
	tOCT_UINT16	usHigh;
	tOCT_UINT16	usLow;

} tOCTPOD_SYS_BDI_UINT32, *tPOCTPOD_SYS_BDI_UINT32;

/*==========================================================================
	mem DMA commands
============================================================================*/

typedef struct
{
	tOCTPOD_SYS_BDI_UINT32	Command;

	tOCTPOD_SYS_BDI_UINT32	ExternalAddress;
	tOCTPOD_SYS_BDI_UINT32	InternalAddress;

	tOCTPOD_SYS_BDI_UINT32	Unused0[3];

	tOCTPOD_SYS_BDI_UINT32	MulticastMask;

	tOCTPOD_SYS_BDI_UINT32	Unused1;

} tOCTPOD_DMA_CMD, *tPOCTPOD_DMA_CMD;



/*==========================================================================
	System BDI commands
============================================================================*/

/*--------------------------------------------------------------------------
	Idle Command
----------------------------------------------------------------------------*/

typedef struct
{
	/* IN */
	tOCTPOD_SYS_BDI_CMD		Command;

	/* OUT */
	tOCTPOD_SYS_BDI_STATUS	Status;

} tOCTPOD_SYS_BDI_CMD_IDLE, *tPOCTPOD_SYS_BDI_CMD_IDLE;

/*--------------------------------------------------------------------------
	Set Key Command
----------------------------------------------------------------------------*/

typedef struct
{
	/* IN */
	tOCTPOD_SYS_BDI_CMD		Command;
	tOCT_UINT16				ausKey[4];	/* The 64-bit ket, MSB first */

} tOCTPOD_SYS_BDI_CMD_SET_KEY, *tPOCTPOD_SYS_BDI_CMD_SET_KEY;


/*--------------------------------------------------------------------------
	Read Buffer Command
----------------------------------------------------------------------------*/

typedef struct
{
	/* IN */
	tOCTPOD_SYS_BDI_CMD		Command;
	tOCT_UINT16				usReserved;

	/* OUT */
	tOCTPOD_SYS_BDI_UINT32	aData[0];

} tOCTPOD_SYS_BDI_CMD_READ_BUFFER, *tPOCTPOD_SYS_BDI_CMD_READ_BUFFER;

/*--------------------------------------------------------------------------
	Write Buffer Command
----------------------------------------------------------------------------*/

typedef struct
{
	/* IN */
	tOCTPOD_SYS_BDI_CMD		Command;

	tOCTPOD_SYS_BDI_UINT32	aData[0];

} tOCTPOD_SYS_BDI_CMD_WRITE_BUFFER, *tPOCTPOD_SYS_BDI_CMD_WRITE_BUFFER;

/*--------------------------------------------------------------------------
	IODMA write Command
----------------------------------------------------------------------------*/

typedef struct
{
	/* IN */
	tOCTPOD_SYS_BDI_CMD		Command;

	tOCTPOD_SYS_BDI_UINT32	Address;
	tOCTPOD_SYS_BDI_UINT32	Data;

} tOCTPOD_SYS_BDI_CMD_IODMA_WRITE, *tPOCTPOD_SYS_BDI_CMD_IODMA_WRITE;

/*--------------------------------------------------------------------------
	IODMA read execute Command
----------------------------------------------------------------------------*/

typedef struct
{
	/* IN */
	tOCTPOD_SYS_BDI_CMD		Command;

	tOCTPOD_SYS_BDI_UINT32	Address;

} tOCTPOD_SYS_BDI_CMD_IODMA_READ_EXECUTE, *tPOCTPOD_SYS_BDI_CMD_IODMA_READ_EXECUTE;

/*--------------------------------------------------------------------------
	IODMA read data Command
----------------------------------------------------------------------------*/

typedef struct
{
	/* IN */
	tOCTPOD_SYS_BDI_CMD		Command;

	tOCT_UINT16				usUnused;

	/* OUT */
	tOCTPOD_SYS_BDI_UINT32	Data;

} tOCTPOD_SYS_BDI_CMD_IODMA_READ_DATA, *tPOCTPOD_SYS_BDI_CMD_IODMA_READ_DATA;

/*--------------------------------------------------------------------------
	Reset Command
----------------------------------------------------------------------------*/

typedef struct
{
	/* IN */

	/* There are additional reset commands since the BDI could have been stuck in the middle of a transaction */
	tOCTPOD_SYS_BDI_CMD		aCommands[cOCTPOD_SYS_BDI_BUFFER_SIZE_BYTES/sizeof(tOCTPOD_SYS_BDI_CMD)];

} tOCTPOD_SYS_BDI_CMD_RESET, *tPOCTPOD_SYS_BDI_CMD_RESET;

/*--------------------------------------------------------------------------
	MemDma execute Command
----------------------------------------------------------------------------*/

typedef struct
{
	/* IN */
	tOCTPOD_SYS_BDI_CMD		Command;

	tOCTPOD_DMA_CMD			DmaCommand;

} tOCTPOD_SYS_BDI_CMD_MEMDMA_EXECUTE, *tPOCTPOD_SYS_BDI_CMD_MEMDMA_EXECUTE;

/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif


#endif /* __OCTPOD_SYS_BDI_H__*/

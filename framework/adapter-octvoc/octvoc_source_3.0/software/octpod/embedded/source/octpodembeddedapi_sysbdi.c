/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTPODEMBEDDEDAPI_SYSBDI.c

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Octasic System Development Framework OCTSYSTEM-02.02.00-B264 (2014/12/01)

$Revision: 10896 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/
#include <stdlib.h> 
#include <string.h> 
#include <stdio.h> 

#include "../../../common/octosal/include/octosal.h"
#include "../../include/octpodapi.h"
#include "../../include/octpodapi_default.h"
#include "../../../hwdeviceapi/spi/include/octspi.h"
#include "../../../hwdeviceapi/gpio/include/octgpio.h"
#include "../include/octpod_sys_bdi.h"
#include "../include/octpod_session.h"

/*****************************  DEFINES	 *************************************/

#define mOCTPOD_CORE_REG( _f_ulCoreIndex )	(cOCT22XX_CORE0_REGS_BASE + (_f_ulCoreIndex) * cOCT22XX_CORE_REGS_SIZE)

#define mCOUNTOF(_f_array)	(sizeof(_f_array) / sizeof(_f_array[0]))

#define mOCTPOD_DECLARE_SPI_BDI_COMMAND( _f_Command, _f_VarLengthDataSize )										\
	tOCTPOD_SYS_BDI_CMD_##_f_Command *pBdiCommand = (tOCTPOD_SYS_BDI_CMD_##_f_Command *)pSession->ausSpiBuffer;	\
	tOCTPOD_SYS_BDI_STATUS *pBdiStatus = (tOCTPOD_SYS_BDI_STATUS *)&pSession->ausSpiBuffer[(sizeof(tOCTPOD_SYS_BDI_CMD_##_f_Command) + _f_VarLengthDataSize) / sizeof(tOCT_UINT16)]; \
	memset(pSession->ausSpiBuffer, 0, (sizeof(tOCTPOD_SYS_BDI_CMD_##_f_Command) + _f_VarLengthDataSize + sizeof(tOCT_UINT16)));	\
	pBdiCommand->Command = cOCTPOD_SYS_BDI_CMD_##_f_Command
	
#define mOCTPOD_SPI_BDI_TRANSACTION_SIZE	((tOCT_UINT16*)pBdiStatus - pSession->ausSpiBuffer)

#define mPACK_OCTPOD_UINT32( _f_OctPodUint32, _f_ulValue )			\
	(_f_OctPodUint32).usHigh = (tOCT_UINT16)((_f_ulValue) >> 16);	\
	(_f_OctPodUint32).usLow  = (tOCT_UINT16)((_f_ulValue) >>  0)

#define mPACK_OCTPOD_UINT8( _f_OctPodUint32, _f_abyValue )			\
	(_f_OctPodUint32).usHigh = ((tOCT_UINT16)((_f_abyValue)[0]) << 8 | ((tOCT_UINT16)((_f_abyValue)[1]))); \
	(_f_OctPodUint32).usLow  = ((tOCT_UINT16)((_f_abyValue)[2]) << 8 | ((tOCT_UINT16)((_f_abyValue)[3])))

#define mUNPACK_OCTPOD_UINT32( _f_OctPodUint32, _f_ulValue )			\
	(_f_ulValue) = (tOCT_UINT32)((_f_OctPodUint32).usHigh) << 16 | (_f_OctPodUint32).usLow

#define mUNPACK_OCTPOD_UINT8( _f_OctPodUint32, _f_abyValue )	\
	((_f_abyValue)[0]) = (tOCT_UINT8)((_f_OctPodUint32).usHigh >> 8);	\
	((_f_abyValue)[1]) = (tOCT_UINT8)((_f_OctPodUint32).usHigh >> 0);	\
	((_f_abyValue)[2]) = (tOCT_UINT8)((_f_OctPodUint32).usLow >> 8);	\
	((_f_abyValue)[3]) = (tOCT_UINT8)((_f_OctPodUint32).usLow >> 0)

/* Upon reset release, we look for 3 consecutive status words with the same value */
#define cOCTPOD_NUM_CONSECUTIVE_STATUSES	(3)

/*****************************  GLOBALS	 *************************************/

/*****************************  LOCAL FUNCTIONS	 *********************************/

static tOCT_UINT32 _OctPodApiSendBdiCommandNoWait(
								tPOCTPODEMBEDDEDAPI_SESS	f_pSession,
								tOCT_UINT32					f_ulDeviceIndex,
								tOCT_UINT32					f_ulCommandSize
								)
{
	int			nPortingRc;
	tOCT_UINT32	ulRc = cOCTPODAPI_RC_OK;

	/* Terminate the command with an additional idle (so as to get the status) */
	tOCTPOD_SYS_BDI_STATUS *pBdiStatus = &f_pSession->ausSpiBuffer[ f_ulCommandSize ];
	*pBdiStatus = cOCTPOD_SYS_BDI_CMD_IDLE;

	/* Send the command */
	if( (nPortingRc = OctSpiPortTransaction( f_pSession->pSpiPortContext,
											 f_ulDeviceIndex,
											 f_ulCommandSize + 1,
											 f_pSession->ausSpiBuffer ) )< 0 )
	{
		ulRc = mSPI_PORTING_RC_2_PODAPI_RC(nPortingRc);
	}
	else if( (*pBdiStatus & cOCTPOD_SYS_BDI_STATUS_HEADER_MASK) != cOCTPOD_SYS_BDI_STATUS_HEADER_VALUE )
	{
		ulRc = cOCTPODAPI_RC_SYS_BDI_RESPONSE_INVALID;
	}
	else if( *pBdiStatus & cOCTPOD_SYS_BDI_STATUS_ERROR_DMA )
	{
		ulRc = cOCTPODAPI_RC_SYS_BDI_DMA_ERROR;
	}	
	else if( *pBdiStatus & cOCTPOD_SYS_BDI_STATUS_ERROR_BUFFER )
	{
		ulRc = cOCTPODAPI_RC_SYS_BDI_BUFFER_ERROR;
	}

	/* Clear up any errors as they only belong to the current command;
	   we don't want any upcoming command to fail because of what happened with the current command */
	if( *pBdiStatus & (cOCTPOD_SYS_BDI_STATUS_ERROR_BUFFER | cOCTPOD_SYS_BDI_STATUS_ERROR_DMA) )
	{
		tOCTPOD_SYS_BDI_CMD	ResetCommand = {cOCTPOD_SYS_BDI_CMD_RESET};

		if( ( nPortingRc = OctSpiPortTransaction( f_pSession->pSpiPortContext,
												  f_ulDeviceIndex,
												  sizeof(ResetCommand) / sizeof(tOCT_UINT16),
												  (tOCT_UINT16*)&ResetCommand ) ) < 0 )
		{
			ulRc = mSPI_PORTING_RC_2_PODAPI_RC(nPortingRc);
		}
	}

	return( ulRc );
}


static tOCT_UINT32 _OctPodApiSendBdiCommand(
								tPOCTPODEMBEDDEDAPI_SESS	f_pSession,
								tOCT_UINT32					f_ulDeviceIndex,
								tOCT_UINT32					f_ulCommandSize
								)
{
	int			nPortingRc;
	tOCT_UINT32	ulRc = cOCTPODAPI_RC_OK;
	tOCT_UINT32	ulStartTimeMs = OctOsalGetTimeMs();
	tOCTPOD_SYS_BDI_STATUS LastBdiStatus;
	tOCTPOD_SYS_BDI_CMD_IDLE IdleCommand;

	do
	{
		IdleCommand.Command = cOCTPOD_SYS_BDI_CMD_IDLE;
		IdleCommand.Status = 0;

		if( ( nPortingRc = OctSpiPortTransaction( f_pSession->pSpiPortContext,
												f_ulDeviceIndex,
												sizeof(IdleCommand) / sizeof(tOCT_UINT16),
												(tOCT_UINT16*)&IdleCommand ) ) < 0 )
		{
			ulRc = mSPI_PORTING_RC_2_PODAPI_RC(nPortingRc);
			break;
		}
		else if( (IdleCommand.Status & cOCTPOD_SYS_BDI_STATUS_HEADER_MASK) != cOCTPOD_SYS_BDI_STATUS_HEADER_VALUE )
		{
			ulRc = cOCTPODAPI_RC_SYS_BDI_RESPONSE_INVALID;
			break;
		}
		else if( (OctOsalGetTimeMs() - ulStartTimeMs) > f_pSession->ulBdiTimeoutMs )
		{
			ulRc = cOCTPODAPI_RC_SYS_BDI_TIMEOUT;
			break;
		}

	} while ((IdleCommand.Status & (cOCTPOD_SYS_BDI_STATUS_SOURCE_SPI | cOCTPOD_SYS_BDI_STATUS_BUSY)) != cOCTPOD_SYS_BDI_STATUS_SOURCE_SPI );

	LastBdiStatus = IdleCommand.Status;
	
	if( cOCTPODAPI_RC_OK == ulRc )
	{
		/* Was there a busy error while polling? */
		if( LastBdiStatus & cOCTPOD_SYS_BDI_STATUS_ERROR_BUSY )
		{
			tOCTPOD_SYS_BDI_CMD	ResetCommand = {cOCTPOD_SYS_BDI_CMD_RESET};

			if(( nPortingRc = OctSpiPortTransaction( f_pSession->pSpiPortContext,
														   f_ulDeviceIndex,
														   sizeof(ResetCommand) / sizeof(tOCT_UINT16),
														   (tOCT_UINT16*)&ResetCommand ) ) < 0 )
			{
				ulRc = mSPI_PORTING_RC_2_PODAPI_RC(nPortingRc);
			}
		}
	}

	if( cOCTPODAPI_RC_OK == ulRc )
	{
		ulRc = _OctPodApiSendBdiCommandNoWait( f_pSession, f_ulDeviceIndex, f_ulCommandSize);
	}

	return( ulRc );
}



static tOCT_UINT32 _OctPodApiWaitBdiCommandResult(
								tPOCTPODEMBEDDEDAPI_SESS	f_pSession,
								tOCT_UINT32					f_ulDeviceIndex	)
{
	int			nPortingRc;
	tOCT_UINT32	ulRc = cOCTPODAPI_RC_OK;
	tOCT_UINT32	ulStartTimeMs = OctOsalGetTimeMs();
	tOCTPOD_SYS_BDI_STATUS LastBdiStatus;
	tOCTPOD_SYS_BDI_CMD_IDLE IdleCommand;

	do
	{
		IdleCommand.Command = cOCTPOD_SYS_BDI_CMD_IDLE;
		IdleCommand.Status = 0;

		if( ( nPortingRc = OctSpiPortTransaction( f_pSession->pSpiPortContext,
												f_ulDeviceIndex,
												sizeof(IdleCommand) / sizeof(tOCT_UINT16),
												(tOCT_UINT16*)&IdleCommand ) ) < 0 )
		{
			ulRc = mSPI_PORTING_RC_2_PODAPI_RC(nPortingRc);
			break;
		}
		else if( (IdleCommand.Status & cOCTPOD_SYS_BDI_STATUS_HEADER_MASK) != cOCTPOD_SYS_BDI_STATUS_HEADER_VALUE )
		{
			ulRc = cOCTPODAPI_RC_SYS_BDI_RESPONSE_INVALID;
			break;
		}
		else if( (OctOsalGetTimeMs() - ulStartTimeMs) > f_pSession->ulBdiTimeoutMs )
		{
			ulRc = cOCTPODAPI_RC_SYS_BDI_TIMEOUT;
			break;
		}

	} while ((IdleCommand.Status & (cOCTPOD_SYS_BDI_STATUS_SOURCE_SPI | cOCTPOD_SYS_BDI_STATUS_BUSY)) != cOCTPOD_SYS_BDI_STATUS_SOURCE_SPI );

	LastBdiStatus = IdleCommand.Status;
	
	if( cOCTPODAPI_RC_OK == ulRc )
	{
		if( LastBdiStatus & cOCTPOD_SYS_BDI_STATUS_ERROR_DMA )
		{
			ulRc = cOCTPODAPI_RC_SYS_BDI_DMA_ERROR;
		}	
		else if( LastBdiStatus & cOCTPOD_SYS_BDI_STATUS_ERROR_BUFFER )
		{
			ulRc = cOCTPODAPI_RC_SYS_BDI_BUFFER_ERROR;
		}
	}

	/* Clear up any errors as they only belong to the current command;
	   we don't want any upcoming command to fail because of what happened with the current command */
	if( LastBdiStatus & (cOCTPOD_SYS_BDI_STATUS_ERROR_BUFFER | cOCTPOD_SYS_BDI_STATUS_ERROR_DMA) )
	{
		tOCTPOD_SYS_BDI_CMD	ResetCommand = {cOCTPOD_SYS_BDI_CMD_RESET};

		if( ( nPortingRc = OctSpiPortTransaction( f_pSession->pSpiPortContext,
												  f_ulDeviceIndex,
												  sizeof(ResetCommand) / sizeof(tOCT_UINT16),
												  (tOCT_UINT16*)&ResetCommand ) ) < 0 )
		{
			ulRc = mSPI_PORTING_RC_2_PODAPI_RC(nPortingRc);
		}
	}

	
	return( ulRc );
}



/*****************************  FUNCTIONS	 *************************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiDeviceInfoGet

	Description:	This function return device information.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiDeviceInfoGet(						
								tPOCTPODAPI_SESS								f_pSession,
								tPOCTPODAPI_DEVICE_INFO_GET_PARMS				f_pParms
								)
{
	tOCTPODAPI_DEVICE_IO_READ_PARMS		IoReadParms;
	tOCT_UINT32	ulRc = cOCTPODAPI_RC_OK;

	mOCTPODAPI_DEVICE_IO_READ_PARMS_DEF(&IoReadParms);

	IoReadParms.ulDeviceIndex	= f_pParms->ulDeviceIndex;
	IoReadParms.ulAddress		= cOCT22XX_ID_CFG_REG;
	IoReadParms.ulNumDword		= 1;

	if( cOCTPODAPI_RC_OK			== OctPodApiDeviceIoRead(	f_pSession, &IoReadParms )  &&
		cOCT2224_REV0_ID_CFG_VALUE	== IoReadParms.aulData[0] )
	{
		f_pParms->DeviceType = cOCTPODAPI_DEVICE_TYPE_ENUM_OCT2224;
	}
	else
	{
		f_pParms->DeviceType = cOCTPODAPI_DEVICE_TYPE_ENUM_UNKNOWN;
	}
	
	return( ulRc );
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiDeviceMemRead

	Description:	This function will perform a read in the targeted device,
					taking into account the targeted address range to determine
					which transaction type is to be performed.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiDeviceMemRead(						
								tPOCTPODAPI_SESS								f_pSession,
								tPOCTPODAPI_DEVICE_MEM_READ_PARMS				f_pParms
								)
{
	tPOCTPODEMBEDDEDAPI_SESS pSession = (tPOCTPODEMBEDDEDAPI_SESS)f_pSession;
	tOCT_UINT32	ulRc = cOCTPODAPI_RC_OK;

	/* Memory DMA transaction */

	tOCT_UINT16 usDmaTransactionType;
		
	if( f_pParms->ulAddress < cOCT22XX_MEMDMA_BASE )
	{
		/* Access is done to external RAM; use the appropriate transaction */
		if( f_pParms->fPlaintext )
		{
			usDmaTransactionType = cOCTPOD_DMA_CMD_TYPE_READ_PLAINTEXT;
		}
		else
		{
			usDmaTransactionType = cOCTPOD_DMA_CMD_TYPE_READ;
		}
	}
	else
	{
		/* Access is performed to internal MemDMA */
		if( f_pParms->fPlaintext )
		{
			usDmaTransactionType = cOCTPOD_DMA_CMD_TYPE_CORE_TO_CORE_READ;
		}
		else
		{
			ulRc = cOCTPODAPI_RC_UNSUPPORTED_OPTION;
		}
	}

#ifdef cOCTPOD_OPT_CLEAR_BUFFER
	/* Clear the on-chip buffer, so we know that the data we read wasn't just something that happened to be there */
	if( cOCTPODAPI_RC_OK == ulRc )
	{
		mOCTPOD_DECLARE_SPI_BDI_COMMAND( WRITE_BUFFER, cOCTPOD_SYS_BDI_BUFFER_SIZE_BYTES );

		pBdiCommand->Command += (tOCT_UINT16)(cOCTPOD_SYS_BDI_BUFFER_SIZE_BYTES >> 2);

		memset( pBdiCommand->aData, 0x7e, cOCTPOD_SYS_BDI_BUFFER_SIZE_BYTES );
		
		ulRc =  _OctPodApiSendBdiCommand( pSession, f_pParms->ulDeviceIndex, mOCTPOD_SPI_BDI_TRANSACTION_SIZE );
	}
#endif /* cOCTPOD_OPT_CLEAR_BUFFER */

	/* Build and send the DMA read command */
	if( cOCTPODAPI_RC_OK == ulRc )
	{
		mOCTPOD_DECLARE_SPI_BDI_COMMAND( MEMDMA_EXECUTE, 0 );

		/* Set the first 4 uint32s to a known value; we don't care about the 4 others,
		   since we don't set the extended command bit here */
		mOCTPOD_DMA_BUILD_COMMAND( pBdiCommand->DmaCommand.Command, usDmaTransactionType, f_pParms->ulNumByte, 0 );
		mPACK_OCTPOD_UINT32( pBdiCommand->DmaCommand.ExternalAddress, f_pParms->ulAddress );
		mPACK_OCTPOD_UINT32( pBdiCommand->DmaCommand.InternalAddress, cOCTPOD_SYS_BDI_BUFFER_BASE );
		mPACK_OCTPOD_UINT32( pBdiCommand->DmaCommand.Unused0[0], 0 );
			
		ulRc =  _OctPodApiSendBdiCommand( pSession, f_pParms->ulDeviceIndex, mOCTPOD_SPI_BDI_TRANSACTION_SIZE );
	}

	/* Retrieve the now-populated data buffer */
	if( cOCTPODAPI_RC_OK == ulRc )
	{
		mOCTPOD_DECLARE_SPI_BDI_COMMAND( READ_BUFFER, ((f_pParms->ulNumByte + 3) & ~3) );

		pBdiCommand->Command += (tOCT_UINT16)((f_pParms->ulNumByte + 3) >> 2);

		/* We actually need to set the last word to an Idle here, since
		   the structure already contains padding to compensate for the misalignment
		   of Tx and Rx buffer words. */
		pBdiStatus[-1] = cOCTPOD_SYS_BDI_CMD_IDLE;

		ulRc =  _OctPodApiSendBdiCommand( pSession, f_pParms->ulDeviceIndex, mOCTPOD_SPI_BDI_TRANSACTION_SIZE );

		if( cOCTPODAPI_RC_OK == ulRc )
		{
			tOCT_UINT32	ulNumByte;
			tOCT_UINT8  *pbyData = f_pParms->pbyData == NULL ? f_pParms->abyData : f_pParms->pbyData;

			/* Copy back the results */
			for( ulNumByte = 0; ulNumByte < f_pParms->ulNumByte; ulNumByte +=4 )
			{
				mUNPACK_OCTPOD_UINT8( pBdiCommand->aData[ulNumByte/4], &pbyData[ulNumByte] );
			}
		}
	}

	return( ulRc );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiDeviceMemWrite

	Description:	This function will perform a write to the targeted device,
					taking into account the targeted address range to determine
					which transaction type is to be performed.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiDeviceMemWrite(						
								tPOCTPODAPI_SESS								f_pSession,
								tPOCTPODAPI_DEVICE_MEM_WRITE_PARMS				f_pParms
								)
{
	tPOCTPODEMBEDDEDAPI_SESS pSession = (tPOCTPODEMBEDDEDAPI_SESS)f_pSession;
	tOCT_UINT32	ulRc = cOCTPODAPI_RC_OK;

	/* Memory DMA transaction */

	tOCT_UINT16 usDmaTransactionType;
		
	if( f_pParms->ulAddress < cOCT22XX_MEMDMA_BASE )
	{
		/* Access is done to external RAM; use the appropriate transaction */
		if( f_pParms->fPlaintext )
		{
			usDmaTransactionType = cOCTPOD_DMA_CMD_TYPE_WRITE_PLAINTEXT;
		}
		else
		{
			usDmaTransactionType = cOCTPOD_DMA_CMD_TYPE_WRITE;
		}

		/* Multicast is possible on internal memory bus only */
		if( f_pParms->ulMulticastMask )
		{
			ulRc = cOCTPODAPI_RC_UNSUPPORTED_OPTION;
		}
	}
	else
	{
		/* Access is performed to internal MemDMA */
		if( f_pParms->fPlaintext )
		{
			usDmaTransactionType = cOCTPOD_DMA_CMD_TYPE_CORE_TO_CORE_WRITE;
		}
		else
		{
			/* Can't do encrypted transfers on memDMA */
			ulRc = cOCTPODAPI_RC_UNSUPPORTED_OPTION;
		}
	}

	/* Fill the on-chip buffer */
	if( cOCTPODAPI_RC_OK == ulRc )
	{
		tOCT_UINT32 ulNumByte;
		tOCT_UINT8  *pbyData = f_pParms->pbyData == NULL ? f_pParms->abyData : f_pParms->pbyData;

		mOCTPOD_DECLARE_SPI_BDI_COMMAND( WRITE_BUFFER, ((f_pParms->ulNumByte + 3) & ~3) );

		pBdiCommand->Command += (tOCT_UINT16)((f_pParms->ulNumByte + 3) >> 2);

		for( ulNumByte = 0; ulNumByte < f_pParms->ulNumByte; ulNumByte +=4 )
		{
			mPACK_OCTPOD_UINT8( pBdiCommand->aData[ulNumByte/4], &pbyData[ulNumByte] );
		}
		
		ulRc =  _OctPodApiSendBdiCommand( pSession, f_pParms->ulDeviceIndex, mOCTPOD_SPI_BDI_TRANSACTION_SIZE );
	}

	/* Build and send the DMA write command */
	if( cOCTPODAPI_RC_OK == ulRc )
	{
		tOCT_UINT32 fMulticastFlag = (f_pParms->ulMulticastMask != 0 );
		
		mOCTPOD_DECLARE_SPI_BDI_COMMAND( MEMDMA_EXECUTE, 0 );

		mOCTPOD_DMA_BUILD_COMMAND( pBdiCommand->DmaCommand.Command, usDmaTransactionType, f_pParms->ulNumByte, fMulticastFlag );
		mPACK_OCTPOD_UINT32( pBdiCommand->DmaCommand.ExternalAddress, f_pParms->ulAddress );
		mPACK_OCTPOD_UINT32( pBdiCommand->DmaCommand.InternalAddress, cOCTPOD_SYS_BDI_BUFFER_BASE );
		mPACK_OCTPOD_UINT32( pBdiCommand->DmaCommand.MulticastMask, f_pParms->ulMulticastMask );

		/* Set unused fields to a known value so we don't confuse the DMA controller */
		mPACK_OCTPOD_UINT32( pBdiCommand->DmaCommand.Unused0[0], 0 );
		mPACK_OCTPOD_UINT32( pBdiCommand->DmaCommand.Unused0[1], 0 );
		mPACK_OCTPOD_UINT32( pBdiCommand->DmaCommand.Unused0[2], 0 );
		mPACK_OCTPOD_UINT32( pBdiCommand->DmaCommand.Unused1,    0 );
			
		ulRc =  _OctPodApiSendBdiCommandNoWait( pSession, f_pParms->ulDeviceIndex, mOCTPOD_SPI_BDI_TRANSACTION_SIZE );
	}

	/* Wait for the DMA transaction to complete... */
	if( cOCTPODAPI_RC_OK == ulRc )
	{
		ulRc = _OctPodApiWaitBdiCommandResult( pSession, f_pParms->ulDeviceIndex );
	}

	return( ulRc );
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiDeviceIoRead

	Description:	This function will perform a read in the targeted device,
					taking into account the targeted address range to determine
					which transaction type is to be performed.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiDeviceIoRead(						
								tPOCTPODAPI_SESS								f_pSession,
								tPOCTPODAPI_DEVICE_IO_READ_PARMS				f_pParms
								)
{
	tPOCTPODEMBEDDEDAPI_SESS pSession = (tPOCTPODEMBEDDEDAPI_SESS)f_pSession;
	tOCT_UINT32	ulRc = cOCTPODAPI_RC_OK;
	tOCT_UINT32	ulAddress = f_pParms->ulAddress;
	tOCT_UINT32	ulNumDword;

	for( ulNumDword = 0; (ulNumDword < f_pParms->ulNumDword) && (cOCTPODAPI_RC_OK == ulRc); ulNumDword++, ulAddress+=4 )
	{
		if( cOCTPODAPI_RC_OK == ulRc )
		{
			mOCTPOD_DECLARE_SPI_BDI_COMMAND( IODMA_READ_EXECUTE, 0 );

			mPACK_OCTPOD_UINT32( pBdiCommand->Address, ulAddress );
		
			ulRc =  _OctPodApiSendBdiCommand( pSession, f_pParms->ulDeviceIndex, mOCTPOD_SPI_BDI_TRANSACTION_SIZE );
		}

		if( cOCTPODAPI_RC_OK == ulRc )
		{
			mOCTPOD_DECLARE_SPI_BDI_COMMAND( IODMA_READ_DATA, 0 );

			/* We actually need to set the last word to an Idle here, since
			   the structure already contains padding to compensate for the misalignment
			   of Tx and Rx buffer words. */
			pBdiStatus[-1] = cOCTPOD_SYS_BDI_CMD_IDLE;

			ulRc =  _OctPodApiSendBdiCommand( pSession, f_pParms->ulDeviceIndex, mOCTPOD_SPI_BDI_TRANSACTION_SIZE );

			mUNPACK_OCTPOD_UINT32( pBdiCommand->Data,f_pParms->aulData[ulNumDword] );
		}
	}

	f_pParms->ulNumDword = ulNumDword;

	return( ulRc );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiDeviceIoWrite

	Description:	This function will perform a write to the targeted device,
					taking into account the targeted address range to determine
					which transaction type is to be performed.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiDeviceIoWrite(						
								tPOCTPODAPI_SESS								f_pSession,
								tPOCTPODAPI_DEVICE_IO_WRITE_PARMS				f_pParms
								)
{
	tPOCTPODEMBEDDEDAPI_SESS pSession = (tPOCTPODEMBEDDEDAPI_SESS)f_pSession;
	tOCT_UINT32	ulRc = cOCTPODAPI_RC_OK;
	tOCT_UINT32	ulAddress = f_pParms->ulAddress;
	tOCT_UINT32	ulNumDword;

	for( ulNumDword = 0; (ulNumDword < f_pParms->ulNumDword) && (cOCTPODAPI_RC_OK == ulRc); ulNumDword++, ulAddress += 4 )
	{
		{
			mOCTPOD_DECLARE_SPI_BDI_COMMAND( IODMA_WRITE, 0 );

			mPACK_OCTPOD_UINT32( pBdiCommand->Address, ulAddress );
			mPACK_OCTPOD_UINT32( pBdiCommand->Data, f_pParms->aulData[ulNumDword] );

			ulRc =  _OctPodApiSendBdiCommand( pSession, f_pParms->ulDeviceIndex, mOCTPOD_SPI_BDI_TRANSACTION_SIZE );
		}

		if( cOCTPODAPI_RC_OK == ulRc )
		{
			ulRc = _OctPodApiWaitBdiCommandResult( pSession, f_pParms->ulDeviceIndex );
		}
	}

	f_pParms->ulNumDword = ulNumDword;

	return( ulRc );
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiDeviceReset

	Description:	This function will reset the targeted device.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiDeviceReset(
								tPOCTPODAPI_SESS								f_pSession,
								tPOCTPODAPI_DEVICE_RESET_PARMS					f_pParms
								)
{
	tPOCTPODEMBEDDEDAPI_SESS pSession = (tPOCTPODEMBEDDEDAPI_SESS)f_pSession;
	tOCT_UINT32	ulRc = cOCTPODAPI_RC_OK;
	int			nPortingRc;

	/* Set the maintenance acces pins as requested */
	if( OctGpioBankWrite( pSession->pGpioContext,
											 pSession->OctasicMaintenanceSignal.ulBankIndex,
											 f_pParms->fOctasicMaintenance ? pSession->OctasicMaintenanceSignal.ulPinMask : 0,
											 pSession->OctasicMaintenanceSignal.ulPinMask ) < 0 )
	{	
		ulRc = cOCTPODAPI_RC_GPIO_PORTING_ERROR;
	}

	if( cOCTPODAPI_RC_OK == ulRc )
	{
		if( OctGpioBankWrite( pSession->pGpioContext,
												 pSession->CustomerMaintenanceSignal.ulBankIndex,
												 f_pParms->fCustomerMaintenance ? pSession->CustomerMaintenanceSignal.ulPinMask : 0,
												 pSession->CustomerMaintenanceSignal.ulPinMask ) < 0 )
		{	
			ulRc = cOCTPODAPI_RC_GPIO_PORTING_ERROR;
		}
	}


	/* Perform a hard reset of the attached device(s)? */
	if( f_pParms->fDevice )
	{
		if( cOCTPODAPI_RC_OK == ulRc )
		{
			/* Assert reset */
			if( OctGpioBankWrite( pSession->pGpioContext,
								  pSession->ResetSignal.ulBankIndex,
								  0,
								  pSession->ResetSignal.ulPinMask ) < 0 )
			{	
				ulRc = cOCTPODAPI_RC_GPIO_PORTING_ERROR;
			}
		}

		if( cOCTPODAPI_RC_OK == ulRc )
		{
			tOCTPOD_SYS_BDI_CMD_IDLE IdleCommand;

			/* Send an idle transaction so the proper chip select lines toggle,
			   while the reset signal is asserted. This allows for board designs
			   that are able to reset single devices, controlled by the SPI chip
			   select lines. Bdi return status is ignored since the chip is
			   in reset while we do this.*/
			IdleCommand.Command = cOCTPOD_SYS_BDI_CMD_IDLE;
			IdleCommand.Status = 0;

			if( (nPortingRc = OctSpiPortTransaction( pSession->pSpiPortContext,
									   f_pParms->ulDeviceIndex,
									   sizeof(IdleCommand) / sizeof(tOCT_UINT16),
									   (tOCT_UINT16*)&IdleCommand ) )< 0 )
			{
				ulRc = mSPI_PORTING_RC_2_PODAPI_RC(nPortingRc);
			}
		}

		if( cOCTPODAPI_RC_OK == ulRc )
		{
			/* ... and deassert */
			if( OctGpioBankWrite( pSession->pGpioContext,
								  pSession->ResetSignal.ulBankIndex,
								  pSession->ResetSignal.ulPinMask,
								  pSession->ResetSignal.ulPinMask ) < 0 )
			{	
				ulRc = cOCTPODAPI_RC_GPIO_PORTING_ERROR;
			}
		}

		if( cOCTPODAPI_RC_OK == ulRc )
		{
			/* Unless maintenance is to be performed, make sure the debug interface comes back up after the reset */
			if( !f_pParms->fOctasicMaintenance )
			{
				int i;
				tOCTPOD_SYS_BDI_CMD_RESET *pBdiCommand = (tOCTPOD_SYS_BDI_CMD_RESET *)pSession->ausSpiBuffer;
				tOCT_UINT32	ulStartTimeMs;
				tOCT_UINT32	ulNumValidStatus = 0;

				ulStartTimeMs = OctOsalGetTimeMs();

				/* Unless there are indications to the contrary, we exit the loop due to a timeout */
				ulRc = cOCTPODAPI_RC_RESET_TIMEOUT;

				/* Send multiple single idle coomands, witing for the interface to become available */
				do
				{
					pBdiCommand->aCommands[0] = cOCTPOD_SYS_BDI_CMD_IDLE;

					if( (nPortingRc = OctSpiPortTransaction( pSession->pSpiPortContext,
															 f_pParms->ulDeviceIndex,
															 1,
															 pSession->ausSpiBuffer )) < 0 )
					{
						ulRc = mSPI_PORTING_RC_2_PODAPI_RC(nPortingRc);
						break;
					}

					if( (pBdiCommand->aCommands[0] & (cOCTPOD_SYS_BDI_STATUS_HEADER_MASK |
													  cOCTPOD_SYS_BDI_STATUS_SOURCE_SPI  |
													  cOCTPOD_SYS_BDI_STATUS_BUSY)) == (cOCTPOD_SYS_BDI_STATUS_HEADER_VALUE |
																						cOCTPOD_SYS_BDI_STATUS_SOURCE_SPI) )
					{
						if (++ulNumValidStatus > cOCTPOD_NUM_CONSECUTIVE_STATUSES)
						{
							ulRc = cOCTPODAPI_RC_OK;
						}
					}
					else
					{
						ulNumValidStatus = 0;
					}

				} while ( (cOCTPODAPI_RC_RESET_TIMEOUT == ulRc) &&
						  ((OctOsalGetTimeMs() - ulStartTimeMs) < cOCTPOD_SYS_BDI_RESET_TIMEOUT) );

				/* Next, send multiple reset commands, waiting for the status to clear. We do not
				   update ulStartTimeMs since we want the reset timeout to apply to both steps. */
				ulNumValidStatus = 0;
				while ( (cOCTPODAPI_RC_RESET_TIMEOUT == ulRc) &&
						((OctOsalGetTimeMs() - ulStartTimeMs) < cOCTPOD_SYS_BDI_RESET_TIMEOUT) )
				{
					pBdiCommand->aCommands[0] = cOCTPOD_SYS_BDI_CMD_RESET;

					if( (nPortingRc = OctSpiPortTransaction( pSession->pSpiPortContext,
															 f_pParms->ulDeviceIndex,
															 1,
															 pSession->ausSpiBuffer )) < 0 )
					{
						ulRc = mSPI_PORTING_RC_2_PODAPI_RC(nPortingRc);
						break;
					}

					if( pBdiCommand->aCommands[0] == (cOCTPOD_SYS_BDI_STATUS_HEADER_VALUE | cOCTPOD_SYS_BDI_STATUS_SOURCE_SPI) )
					{
						if (++ulNumValidStatus > cOCTPOD_NUM_CONSECUTIVE_STATUSES)
						{
							ulRc = cOCTPODAPI_RC_OK;
						}
					}
					else
					{
						ulNumValidStatus = 0;
					}
				}
			}
		}
	}

	/* Reset the on-chip system BDI port? */
	if( cOCTPODAPI_RC_OK == ulRc )
	{
		if( f_pParms->fBdi )
		{
			int i;
			tOCTPOD_SYS_BDI_CMD_RESET *pBdiCommand = (tOCTPOD_SYS_BDI_CMD_RESET *)pSession->ausSpiBuffer;

			for( i = 0; i < mCOUNTOF(pBdiCommand->aCommands); i++ )
			{
				pBdiCommand->aCommands[i] = cOCTPOD_SYS_BDI_CMD_RESET;
			}

			/* This one is sent directly to the porting layer, rather than through _OctPodApiSendBdiCommand, so
			   we are not dependent on any previous state */
			if( (nPortingRc = OctSpiPortTransaction( pSession->pSpiPortContext,
									   f_pParms->ulDeviceIndex,
									   sizeof(*pBdiCommand)/sizeof(pSession->ausSpiBuffer[0]),
									   pSession->ausSpiBuffer )) < 0 )
			{
				ulRc = mSPI_PORTING_RC_2_PODAPI_RC(nPortingRc);
			}

		}
	}

	return( ulRc );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiDeviceStatusGet

	Description:	This function will retrieve the targeted device's cores'
					status.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiDeviceStatusGet(
	tPOCTPODAPI_SESS								f_pSession,
	tPOCTPODAPI_DEVICE_STATUS_GET_PARMS				f_pParms
									 )
{
	tPOCTPODEMBEDDEDAPI_SESS pSession = (tPOCTPODEMBEDDEDAPI_SESS)f_pSession;
	tOCT_UINT32	ulRc = cOCTPODAPI_RC_OK;
	tOCT_UINT32	ulCoreIndex;
	tOCT_UINT32	ulCoreMask;
	tOCT_UINT32	ulIceReg;
	tOCT_UINT32	ulGpioVal;

	/* Get the pin's reset status */
	if( OctGpioBankRead( pSession->pGpioContext,
						 pSession->ResetSignal.ulBankIndex,
						 &ulGpioVal ) < 0 )
	{	
		ulRc = cOCTPODAPI_RC_GPIO_PORTING_ERROR;
	}
	else
	{
		f_pParms->fReset = !(ulGpioVal & pSession->ResetSignal.ulPinMask);
	}

	/* Read the device's core mask */
	if( cOCTPODAPI_RC_OK == ulRc )
	{
		mOCTPOD_DECLARE_SPI_BDI_COMMAND( IODMA_READ_EXECUTE, 0 );

		mPACK_OCTPOD_UINT32( pBdiCommand->Address, cOCT22XX_CORE_EN_REG );
		
		ulRc =  _OctPodApiSendBdiCommand( pSession, f_pParms->ulDeviceIndex, mOCTPOD_SPI_BDI_TRANSACTION_SIZE );

		if( cOCTPODAPI_RC_OK == ulRc )
		{
			mOCTPOD_DECLARE_SPI_BDI_COMMAND( IODMA_READ_DATA, 0 );

			pBdiStatus[-1] = cOCTPOD_SYS_BDI_CMD_IDLE;
			ulRc =  _OctPodApiSendBdiCommand( pSession, f_pParms->ulDeviceIndex, mOCTPOD_SPI_BDI_TRANSACTION_SIZE );

			mUNPACK_OCTPOD_UINT32( pBdiCommand->Data, ulCoreMask );
		}
	}
	if( cOCTPODAPI_RC_OK != ulRc || ulCoreMask == 0 )
	{
		mOCTPOD_DECLARE_SPI_BDI_COMMAND( IODMA_READ_EXECUTE, 0 );

		mPACK_OCTPOD_UINT32( pBdiCommand->Address, cOCT22XX_ALT_CORE_EN_REG );
		
		ulRc =  _OctPodApiSendBdiCommand( pSession, f_pParms->ulDeviceIndex, mOCTPOD_SPI_BDI_TRANSACTION_SIZE );

		if( cOCTPODAPI_RC_OK == ulRc )
		{
			mOCTPOD_DECLARE_SPI_BDI_COMMAND( IODMA_READ_DATA, 0 );

			pBdiStatus[-1] = cOCTPOD_SYS_BDI_CMD_IDLE;
			ulRc =  _OctPodApiSendBdiCommand( pSession, f_pParms->ulDeviceIndex, mOCTPOD_SPI_BDI_TRANSACTION_SIZE );

			mUNPACK_OCTPOD_UINT32( pBdiCommand->Data, ulCoreMask );
		}
	}


	if( cOCTPODAPI_RC_OK == ulRc )
	{
		for( ulCoreIndex = 0; (ulCoreIndex < cOCTPOD_MAX_CORES) && (ulCoreMask & (1 << ulCoreIndex)) && (cOCTPODAPI_RC_OK == ulRc); ulCoreIndex++ )
		{
			/* Read the core's ICE register */
			{
				mOCTPOD_DECLARE_SPI_BDI_COMMAND( IODMA_READ_EXECUTE, 0 );

				mPACK_OCTPOD_UINT32( pBdiCommand->Address, mOCTPOD_CORE_REG( ulCoreIndex ) );
			
				ulRc =  _OctPodApiSendBdiCommand( pSession, f_pParms->ulDeviceIndex, mOCTPOD_SPI_BDI_TRANSACTION_SIZE );
			}

			if( cOCTPODAPI_RC_OK == ulRc )
			{
				mOCTPOD_DECLARE_SPI_BDI_COMMAND( IODMA_READ_DATA, 0 );

				pBdiStatus[-1] = cOCTPOD_SYS_BDI_CMD_IDLE;

				ulRc =  _OctPodApiSendBdiCommand( pSession, f_pParms->ulDeviceIndex, mOCTPOD_SPI_BDI_TRANSACTION_SIZE );

				mUNPACK_OCTPOD_UINT32( pBdiCommand->Data, ulIceReg );
			}

			if( cOCTPODAPI_RC_OK == ulRc )
			{
				if( (ulIceReg & 0xc0000000) != 0xc0000000 )
				{
					f_pParms->aCore[ulCoreIndex].State = cOCTPOD_CORE_STATE_ENUM_RESET;
				}
				else if( ulIceReg & (1 << 26) )
				{
					f_pParms->aCore[ulCoreIndex].State = cOCTPOD_CORE_STATE_ENUM_TRAP;
				}
				else if( ulIceReg & (3 << 21) )
				{
					f_pParms->aCore[ulCoreIndex].State = cOCTPOD_CORE_STATE_ENUM_HALTED;
				}
				else
				{
					f_pParms->aCore[ulCoreIndex].State = cOCTPOD_CORE_STATE_ENUM_RUNNING;
				}

				f_pParms->aCore[ulCoreIndex].ulProgramCounter	= (ulIceReg << 4) & 0x7ffffc;
			}
		}
	}


	return( ulRc );
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: OctPodApiDeviceSetKey

	Description:	This function will sends a key to the device to unlock
					accesses.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctPodApiDeviceKeySet(
								tPOCTPODAPI_SESS								f_pSession,
								tPOCTPODAPI_DEVICE_KEY_SET_PARMS				f_pParms
								)
{
	tPOCTPODEMBEDDEDAPI_SESS pSession = (tPOCTPODEMBEDDEDAPI_SESS)f_pSession;
	tOCT_UINT32	ulRc = cOCTPODAPI_RC_OK;


	if( cOCTPODAPI_RC_OK == ulRc )
	{
		mOCTPOD_DECLARE_SPI_BDI_COMMAND( SET_KEY, 0 );

		pBdiCommand->ausKey[0] = (tOCT_UINT16)(f_pParms->Key.ulMostSignificant  >> 16);
		pBdiCommand->ausKey[1] = (tOCT_UINT16)(f_pParms->Key.ulMostSignificant  >>  0);
		pBdiCommand->ausKey[2] = (tOCT_UINT16)(f_pParms->Key.ulLeastSignificant >> 16);
		pBdiCommand->ausKey[3] = (tOCT_UINT16)(f_pParms->Key.ulLeastSignificant >>  0);

		ulRc =  _OctPodApiSendBdiCommand( pSession, f_pParms->ulDeviceIndex, mOCTPOD_SPI_BDI_TRANSACTION_SIZE );
	}

	return( ulRc );
}

																			

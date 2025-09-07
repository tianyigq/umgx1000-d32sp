/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTSPI.c

Copyright (c) 2013 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit OCTVOC-02.00.02-B6-PR (2013/08/14)

$Revision: 7647 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/

#include "FreeRTOS.h"

#include "config.h"

#include "octstr9x_spi.h"


/*******************************  STRUCTURE ***********************************/


/* Device ID to pin conversion table */
struct _OCTSPI_DEVICE_ID_
{
	u32 ulGpio3Pin;
	u32 ulGpio6Pin;

} m_DevicePin[] = 
{
	[ 0] = {.ulGpio3Pin = GPIO_Pin_7 << 2													   			},
	[ 1] = {								.ulGpio6Pin = (GPIO_Pin_2						   ) << 2	},
	[ 2] = {								.ulGpio6Pin = (GPIO_Pin_1						   ) << 2	},
	[ 3] = {								.ulGpio6Pin = (GPIO_Pin_0						   ) << 2	},
	[ 4] = {.ulGpio3Pin = GPIO_Pin_7 << 2,	.ulGpio6Pin = (GPIO_Pin_2						   ) << 2	},
	[ 5] = {.ulGpio3Pin = GPIO_Pin_7 << 2,	.ulGpio6Pin = (GPIO_Pin_1						   ) << 2	},
	[ 6] = {								.ulGpio6Pin = (GPIO_Pin_1 | GPIO_Pin_2			   ) << 2	},
	[ 7] = {.ulGpio3Pin = GPIO_Pin_7 << 2,	.ulGpio6Pin = (GPIO_Pin_1 | GPIO_Pin_2			   ) << 2	},
	[ 8] = {.ulGpio3Pin = GPIO_Pin_7 << 2,	.ulGpio6Pin = (GPIO_Pin_0						   ) << 2	},
	[ 9] = {								.ulGpio6Pin = (GPIO_Pin_0 | GPIO_Pin_2			   ) << 2	},
	[10] = {.ulGpio3Pin = GPIO_Pin_7 << 2,	.ulGpio6Pin = (GPIO_Pin_0 | GPIO_Pin_2			   ) << 2	},
	[11] = {								.ulGpio6Pin = (GPIO_Pin_0 | GPIO_Pin_1			   ) << 2	},
	[12] = {.ulGpio3Pin = GPIO_Pin_7 << 2,	.ulGpio6Pin = (GPIO_Pin_0 | GPIO_Pin_1			   ) << 2	},
	[13] = {								.ulGpio6Pin = (GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_2) << 2	},
	[14] = {.ulGpio3Pin = GPIO_Pin_7 << 2,	.ulGpio6Pin = (GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_2) << 2	},
	[15] = {}
};


#define cOCTSPIPORT_FIFO_DEPTH	(8)	// 8-locations-deep FIFO according to reference manual

/****************************  USER INTERFACE *********************************/

/*--------------------------------------------------------------------------
	OctSpiPortOpen
----------------------------------------------------------------------------*/
int OctSpiPortOpen( void *			f_pSpiPortContext )
{
	tPOCTSTR9X_SPI_PORT_CONTEXT	pSpiPort = (tPOCTSTR9X_SPI_PORT_CONTEXT)f_pSpiPortContext;
	SSP_InitTypeDef			SSP_InitStructure;

	/* This porting layer always interacts with SSP1 */
	pSpiPort->pSspPort = SSP1;

	/* SSP1 configuration */
	SSP_DeInit(pSpiPort->pSspPort);
	SSP_InitStructure.SSP_FrameFormat	 = SSP_FrameFormat_Motorola;
	SSP_InitStructure.SSP_Mode			 = SSP_Mode_Master;
	SSP_InitStructure.SSP_CPOL			 = SSP_CPOL_High;
	SSP_InitStructure.SSP_CPHA			 = SSP_CPHA_1Edge;
	SSP_InitStructure.SSP_DataSize		 = SSP_DataSize_16b;
	SSP_InitStructure.SSP_ClockRate		 = 0;
	SSP_InitStructure.SSP_ClockPrescaler = g_OctPodConfig.ulPrescaler;
	SSP_Init(pSpiPort->pSspPort, &SSP_InitStructure);

	/* SSP1 enable */
	SSP_Cmd(pSpiPort->pSspPort, ENABLE);

	pSpiPort->Mutex = xSemaphoreCreateMutex();
	
	return cOCTSPI_RC_OK;
}

/*--------------------------------------------------------------------------
	OctSpiPortConfigure
----------------------------------------------------------------------------*/
int OctSpiPortConfigure( void *			f_pSpiPortContext,
						 tOCT_UINT32	f_ulPolarity,
						 tOCT_UINT32	f_ulPhase,
						 tOCT_UINT32	f_ulClockKhz )
{
	tPOCTSTR9X_SPI_PORT_CONTEXT	pSpiPort = (tPOCTSTR9X_SPI_PORT_CONTEXT)f_pSpiPortContext;
	SSP_InitTypeDef			SSP_InitStructure;
	unsigned				ulPrescaler;

	xSemaphoreTake( pSpiPort->Mutex, portMAX_DELAY );

	if( cOCTSPI_SPEED_HIGH == f_ulClockKhz )
	{
		ulPrescaler = g_OctPodConfig.ulPrescaler;
	}
	else
	{
		ulPrescaler = (((48*1024) / f_ulClockKhz) + 1) & ~1;
		
		/* STR912 requires a minimum of 2, but there are known problems qith the str912 when running at
		   24Mhz; next increment is 12 Mhz. */
		if ( ulPrescaler > 254 ) ulPrescaler = 254;
		if ( ulPrescaler < 4   ) ulPrescaler = 4;
	}

	/* This porting layer always interacts with SSP1 */
	pSpiPort->pSspPort = SSP1;

	/* SSP1 configuration */
	SSP_DeInit(pSpiPort->pSspPort);
	SSP_InitStructure.SSP_FrameFormat	 = SSP_FrameFormat_Motorola;
	SSP_InitStructure.SSP_Mode			 = SSP_Mode_Master;
	SSP_InitStructure.SSP_CPOL			 = f_ulPolarity ? SSP_CPOL_High : SSP_CPOL_Low;
	SSP_InitStructure.SSP_CPHA			 = f_ulPhase ? SSP_CPHA_2Edge : SSP_CPHA_1Edge;
	SSP_InitStructure.SSP_DataSize		 = SSP_DataSize_16b;
	SSP_InitStructure.SSP_ClockRate		 = 0;
	SSP_InitStructure.SSP_ClockPrescaler = ulPrescaler;
	SSP_Init(pSpiPort->pSspPort, &SSP_InitStructure);

	/* SSP1 enable */
	SSP_Cmd(pSpiPort->pSspPort, ENABLE);

	xSemaphoreGive( pSpiPort->Mutex );

	return cOCTSPI_RC_OK;
}

/*--------------------------------------------------------------------------
	OctSpiPortClose
----------------------------------------------------------------------------*/
int OctSpiPortClose( void *		f_pSpiPortContext )
{
	/* nothing to do */
	return cOCTSPI_RC_OK;
}

/*--------------------------------------------------------------------------
	OctSpiPortTransaction
----------------------------------------------------------------------------*/
int OctSpiPortTransaction( void *			f_pSpiPortContext,
						   tOCT_UINT32		f_ulDeviceId,
						   tOCT_UINT32		f_ulDataSize,
						   tOCT_UINT16 *	f_pusData )
{
	tPOCTSTR9X_SPI_PORT_CONTEXT	pSpiPort = f_pSpiPortContext;
	int i;
	int nRc = cOCTSPI_RC_OK;
	tOCT_UINT32	ulHalfwordsRemaining;
	tOCT_UINT32	ulFifoFill;

	/* Avoid buffer overflows */
	if( f_ulDeviceId >= (sizeof(m_DevicePin)/sizeof(m_DevicePin[0])) )
		return cOCTSPI_RC_BAD_PARAM;
	
	xSemaphoreTake( pSpiPort->Mutex, portMAX_DELAY );

	/* Close the SPI activity LED (will get re-light by the vSpiLedTask) */
    /* ... and Assert chip select (active low) */
	GPIO3->DR[m_DevicePin[f_ulDeviceId].ulGpio3Pin | (GPIO_Pin_1 << 2)] = GPIO_Pin_1;
	GPIO6->DR[m_DevicePin[f_ulDeviceId].ulGpio6Pin] = 0;

	/* Clock out the data */
	for( ulHalfwordsRemaining = f_ulDataSize; ulHalfwordsRemaining && (cOCTSPI_RC_OK == nRc); ulHalfwordsRemaining -= ulFifoFill, f_pusData += ulFifoFill)
	{
		ulFifoFill = ( ulHalfwordsRemaining > cOCTSPIPORT_FIFO_DEPTH ? cOCTSPIPORT_FIFO_DEPTH : ulHalfwordsRemaining);

		/* Fill up the Fifo in one go */
		for( i=0; i < ulFifoFill; i++ )
			SSP_SendData(pSpiPort->pSspPort, f_pusData[i]);

		/* Fetch the corresponding data */
		for( i=0; (i < ulFifoFill) && (cOCTSPI_RC_OK == nRc); i++ )
		{
			int nLoopCount = 0;
			
			/* Wait for "Rx Fifo not empty" to go up */
			while( (pSpiPort->pSspPort->SR & 0x4) == 0)
			{
				if( nLoopCount++ > 4096 )
				{
					nRc = cOCTSPI_RC_TIMEOUT;
					break;
				}
			}

			/* .. and get the accompanying data */
			f_pusData[i] = SSP_ReceiveData(pSpiPort->pSspPort);
		}

		if( pSpiPort->fInterruptTransaction )
		{
			// Simply break, to make sure the semaphore gets released
			nRc = cOCTSPI_RC_ERROR;
		}
	}

	/* Deassert chip select */
	GPIO3->DR[m_DevicePin[f_ulDeviceId].ulGpio3Pin] = 0xff;
	GPIO6->DR[m_DevicePin[f_ulDeviceId].ulGpio6Pin] = 0xff;

	xSemaphoreGive( pSpiPort->Mutex );

	if( cOCTSPI_RC_OK != nRc )
		return nRc;
	else
		return f_ulDataSize - ulHalfwordsRemaining;
}

/*--------------------------------------------------------------------------
	OctSpiPortInfoGet

	Retruns information about the porting's capabilities
----------------------------------------------------------------------------*/
int OctSpiPortInfoGet( void *			f_pSpiPortContext,
					   tOCT_UINT32 *	f_pulLastDeviceIndex )
{
	/* Last device index is determined at pod bootup rather than at every call
	   to OctSpiPortInfoGet, so as to avoid toggling the GPIOs at run time */
	*f_pulLastDeviceIndex = g_OctPodConfig.ulLastDeviceIndex;
	
	return cOCTSPI_RC_OK;
}


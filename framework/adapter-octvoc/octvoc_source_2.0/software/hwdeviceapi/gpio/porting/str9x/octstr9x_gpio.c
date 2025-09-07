/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: GPIO.c

Copyright (c) 2013 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit OCTVOC-02.00.02-B6-PR (2013/08/14)

$Revision: 6276 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/

#include "FreeRTOS.h"

#include "octstr9x_gpio.h"

#define mGPIO_FROM_BANK_ID( _ulBank )				\
	( (_ulBank) == 0 ? GPIO0 :						\
	( (_ulBank) == 1 ? GPIO1 :						\
	( (_ulBank) == 2 ? GPIO2 :						\
	( (_ulBank) == 3 ? GPIO3 :						\
	( (_ulBank) == 4 ? GPIO4 :						\
	( (_ulBank) == 5 ? GPIO5 :						\
	( (_ulBank) == 6 ? GPIO6 :						\
	( (_ulBank) == 7 ? GPIO7 :						\
	( (_ulBank) == 8 ? GPIO8 :						\
	( (_ulBank) == 9 ? GPIO9 : NULL ))))))))))		\


/****************************  USER INTERFACE *********************************/


/*--------------------------------------------------------------------------
	OctGpioOpen
----------------------------------------------------------------------------*/
int OctGpioOpen( void *	f_pGpioContext )
{
	/* Useless in this porting */
	return 0;
}

/*--------------------------------------------------------------------------
	OctGpioOpen
----------------------------------------------------------------------------*/
int OctGpioClose( void * f_pGpioContext )
{
	/* Useless in this porting */
	return 0;
}

/*--------------------------------------------------------------------------
	OctGpioBankConfigure
----------------------------------------------------------------------------*/
int OctGpioBankConfigure( void *		f_pGpioContext,
						  tOCT_UINT32	f_ulBankId,
						  tOCT_UINT32	f_ulDirection,
						  tOCT_UINT32	f_ulOpenDrain,
						  tOCT_UINT32	f_ulPinMask)
{
	GPIO_TypeDef *pGpio = mGPIO_FROM_BANK_ID( f_ulBankId );

	if( NULL != pGpio )
	{
		GPIO_InitTypeDef GPIO_InitStructure;

		/* Isolate the pins that need to be configured */
		u8 byOutputPins = (u8)( f_ulDirection & f_ulPinMask);
		u8 byInputPins  = (u8)(~f_ulDirection & f_ulPinMask);

		/* Set the output pins */
		if( byOutputPins )
		{
			u8 byOpenDrain = (u8)( f_ulOpenDrain & byOutputPins);
			u8 byNormal    = (u8)(~f_ulOpenDrain & byOutputPins);

			/* .. That are "normal" */
			if( byNormal )
			{
				GPIO_StructInit(&GPIO_InitStructure);
				GPIO_InitStructure.GPIO_Direction   = GPIO_PinOutput;
				GPIO_InitStructure.GPIO_Pin         = byNormal;
				GPIO_InitStructure.GPIO_Type        = GPIO_Type_PushPull ;
				GPIO_InitStructure.GPIO_Alternate   = GPIO_OutputAlt1  ;
				GPIO_Init (pGpio, &GPIO_InitStructure);
			}

			/* .. That are of open drain type */
			if( byOpenDrain )
			{
				GPIO_StructInit(&GPIO_InitStructure);
				GPIO_InitStructure.GPIO_Direction   = GPIO_PinOutput;
				GPIO_InitStructure.GPIO_Pin         = byOpenDrain;
				GPIO_InitStructure.GPIO_Type        = GPIO_Type_OpenCollector ;
				GPIO_InitStructure.GPIO_Alternate   = GPIO_OutputAlt1  ;
				GPIO_Init (pGpio, &GPIO_InitStructure);
			}
		}

		/* Input pins */
		if( byInputPins )
		{
			GPIO_StructInit(&GPIO_InitStructure);
			GPIO_InitStructure.GPIO_Direction   = GPIO_PinInput;
			GPIO_InitStructure.GPIO_Pin         = byInputPins;
			GPIO_Init (pGpio, &GPIO_InitStructure);
		}

		return 0;
	}
	else
	{
		return -1;
	}
}

/*--------------------------------------------------------------------------
	OctGpioBankRead
----------------------------------------------------------------------------*/
int OctGpioBankRead( void *			f_pGpioContext,
					 tOCT_UINT32	f_ulBankId,
					 tOCT_UINT32	*f_pulValue)
{
	GPIO_TypeDef *pGpio = mGPIO_FROM_BANK_ID( f_ulBankId );

	if( NULL != pGpio )
	{
		*f_pulValue = GPIO_Read( pGpio );

		return 0;
	}
	else
	{
		return -1;
	}
}

/*--------------------------------------------------------------------------
	OctGpioBankWrite
----------------------------------------------------------------------------*/
int OctGpioBankWrite( void *		f_pGpioContext,
					  tOCT_UINT32	f_ulBankId,
					  tOCT_UINT32	f_ulValue,
					  tOCT_UINT32	f_ulPinMask)
{
	GPIO_TypeDef *pGpio = mGPIO_FROM_BANK_ID( f_ulBankId );

	if( NULL != pGpio )
	{
		u8 byBitsToSet   = (u8)( f_ulValue & f_ulPinMask);
		u8 byBitsToClear = (u8)(~f_ulValue & f_ulPinMask);

		if( byBitsToSet )	GPIO_WriteBit( pGpio, byBitsToSet,   Bit_SET   );
		if( byBitsToClear )	GPIO_WriteBit( pGpio, byBitsToClear, Bit_RESET );

		return 0;
	}
	else
	{
		return -1;
	}
}

/*--------------------------------------------------------------------------
	OctGpioInfoGet
----------------------------------------------------------------------------*/
int OctGpioInfoGet( void *			f_pSpiPortContext,
				   tOCT_UINT32 *	f_pulLastBankIndex )
{
	*f_pulLastBankIndex = 9;

	return 0;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           MediaStreamH264Common.cpp

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:    

This section defines the intent of the file.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 14959 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/

#include "../_include/_MediaStreamEngine.h"
#include "../porting/MediaOs.h"
#include "../_include/_MediaStreamH264CommonDefine.h"

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       FindNextStartCodeAndNalUnit
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 FindNextStartCodeAndNalUnit( 
					tOCT_UINT32			 * fio_pulPreviousNbZeros, 													
					tOCT_UINT8			 * fi_pabyBufferStart, 
					tOCT_UINT8			 * fi_pabyBufferEnd, 
					tOCT_UINT8			** fo_ppabyStartCodeAddr, 
					tRFC3984_NAL_UNIT   ** fo_pptNalUnit, 
					tOCT_UINT8			** fo_ppbyFirstMbInSlice)
{
	tOCT_UINT32 ulChunkPos			= 0;
	tOCT_UINT32 ulNbZero			= 0;
	tOCT_UINT32 ulDataSize			= fi_pabyBufferEnd - fi_pabyBufferStart;
	tOCT_UINT32	bStartCodeDetected	= cOCT_FALSE;

	if( fio_pulPreviousNbZeros )
	{
		ulNbZero = *fio_pulPreviousNbZeros;
	}


	*fo_ppabyStartCodeAddr	= NULL;
	*fo_pptNalUnit			= NULL;
	*fo_ppbyFirstMbInSlice	= NULL;

	/* Loop through all data to find start code */
	for(ulChunkPos = 0 ;  (ulChunkPos < ulDataSize) && (cOCT_FALSE == bStartCodeDetected) ; ulChunkPos++)
	{
		tOCT_UINT8 ubyCurByte = fi_pabyBufferStart[ulChunkPos];

		/*If we found a start code*/
		if((cH264_NB_ZERO_IN_START_CODE <= ulNbZero) && (cH264_START_CODE_VALUE == ubyCurByte))
		{
			bStartCodeDetected		= cOCT_TRUE;

			*fo_ppabyStartCodeAddr	= &fi_pabyBufferStart[(ulChunkPos - ulNbZero)];

			/* If we have access to the Nal Unit header*/
			if((ulChunkPos + 1) < ulDataSize)
			{
				*fo_pptNalUnit	= (tRFC3984_NAL_UNIT *)(&fi_pabyBufferStart[(ulChunkPos + 1)]);

				/* A data slice type is SLICE (1) or IDR (5) */
				if((cNALU_TYPE_SLICE	==	(*fo_pptNalUnit)->ubyNalUnitType) || (cNALU_TYPE_IDR ==	(*fo_pptNalUnit)->ubyNalUnitType))
				{
					/* If we can have access to the first_mb_in_slice, return it*/
					if((ulChunkPos + 2) < ulDataSize)
					{
						*fo_ppbyFirstMbInSlice = &fi_pabyBufferStart[(ulChunkPos + 2)];
					}
				}
			}	
		}
		
		/* If the current byte is a 0 update the number of subsequents 0 found */
		ulNbZero = (ubyCurByte == 0) ? (ulNbZero + 1) : (0);		
	}

	if( fio_pulPreviousNbZeros )
	{
		*fio_pulPreviousNbZeros = ulNbZero;
	}

	return (*fo_ppabyStartCodeAddr == NULL) ? cOCT_FALSE : cOCT_TRUE;
}


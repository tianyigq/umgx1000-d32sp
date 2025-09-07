/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           MediaStreamPacketH264.cpp

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:    Class

This section defines the intent of the file.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 14959 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/


#include "../../include/vocallo/octvocnet_pkt.h"
#include "../_include/_MediaStreamEngine.h"
#include "../_include/_MediaStreamPacketH264.h"
#include "../_include/_MediaStreamH264CommonDefine.h"

using namespace Octasic::Media;


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       CMsoPacketH264
*                   
*   Description:    Create a CMsoPacketH264 object and initialise its data
*
*   Return:         nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMsoPacketH264::CMsoPacketH264(
		CTrackBuffer * f_poTrackBuffer ) : 
	CMsoPacket(f_poTrackBuffer, TRUE)
{
    m_ulPayloadType         = cOCTVOCNET_PKT_D_TYPE_ENUM_H264_RTP_RFC3984;		
    m_ulMaxPacketSize       = cMAX_PACKET_PAYLOAD_SIZE;
    m_fMarkTimestampChanges = TRUE;

    m_ulSamplingRate        = 15;
    m_ulClockFrequency      = cMEDIA_STREAM_VIDEO_CLOCK_FREQUENCY;
    m_ulSampleSize          = 0;
	m_NbSendData			= 0;

	m_ulStartCodeDetectionZeroCnt		 = 0;

	/* Clear RFC 3984 Info structutre */
    memset(&m_Rfc3984Info, 0, sizeof(tRFC3984_INFO) );
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ~CMsoPacketH264
*                   
*   Description:    destroy a CMsoPacketH264 object, delete all created buffer
*	
*   Return:			nothing         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMsoPacketH264::~CMsoPacketH264() 
{ 
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:    WritePackets   
*                   
*   Description: Get data from the file I/O buffer, packetize it and send the
*				 packet to the mediastreamer   
*
*   Return:		 the size of the data to free    
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoPacketH264::WritePackets(
	tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor,
    tOCT_BOOL32               f_bChunkComplete)
{
    tOCT_UINT32                           ulDataLeftToWrite    = f_pMemDescriptor->ulSize;
    tOCT_UINT32                           ulTotalNbDataToWrite = f_pMemDescriptor->ulSize;
    tOCT_UINT8                          * pbyDataToWrite       = f_pMemDescriptor->pbyBuffer;

    mMEDIA_DEBUG_ASSERT(0 != m_ulSamplingRate);

    if( m_fCompleteSampleAtLastWrite )
    {
	    m_fCompleteSampleAtLastWrite = cOCT_FALSE;
        m_fStartingNewSample         = cOCT_TRUE; 
    } 
	else 
	{
        m_fStartingNewSample         = cOCT_FALSE;
    }
    
    while(0 != ulDataLeftToWrite)
    {			
		tOCT_BOOL32 bNeedToSaveInTempBuffer = cOCT_FALSE;

		/* Analyse the Rfc3984 chunk and initialise the info structure */
		AnalyseRfc3984Chunk( pbyDataToWrite, ulDataLeftToWrite, f_bChunkComplete, &m_Rfc3984Info);
		
		/*We need to save the data in the temporary buffer only if : 
		  1 -> There is less than one packet in the current chunk part (no sps or pps or sei)
		  2 -> we doesn't have a complete chunk 
		  3 -> and the chunk is lower than the maximum size for a packet */
		bNeedToSaveInTempBuffer = ((cOCT_FALSE == m_Rfc3984Info.bMoreThanOnePkt)&&
								   (cOCT_FALSE == f_bChunkComplete)				&& 
								   ((ulDataLeftToWrite + m_ulBufferSize) <= m_ulMaxPacketSize));

		if(cOCT_TRUE == bNeedToSaveInTempBuffer)
		{
			/* Need to copy all the data from the buffer to avoid wrap arround*/
			/* We must assure that only the data goes in the buffer, no Nal Unit*/
			memcpy(	m_abyPacketBuffer, 
					m_Rfc3984Info.pubyData, 
					m_Rfc3984Info.ulDataSize);
			
			m_ulBufferSize = m_Rfc3984Info.ulDataSize;

			/* free all the data */
			m_NbSendData += ulTotalNbDataToWrite;

            return ulTotalNbDataToWrite;   

        }
        
        /* Verify that there is not enough space into output buffers*/
        if( VerifyBufferingSpace() != cOCTVC1_RC_OK )
        {
            /* free only the writen memory*/
			m_NbSendData +=(ulTotalNbDataToWrite - ulDataLeftToWrite);

			return (ulTotalNbDataToWrite - ulDataLeftToWrite);
        }

		WriteRfc3984Packet(&m_Rfc3984Info);

		/* Update the Mem pointer and Size*/
        pbyDataToWrite    +=  m_Rfc3984Info.ulSizeInChunk;
        ulDataLeftToWrite -=  m_Rfc3984Info.ulSizeInChunk;

		/* Is there a marker present update timing data */
		if(m_Rfc3984Info.bMarker)
		{
			m_ulTimestamp	        			+= (cMEDIA_STREAM_VIDEO_CLOCK_FREQUENCY / m_ulSamplingRate);
			m_dPrecisionLoss                    += ((1000.0 * 1000.0) / m_ulSamplingRate);
			m_tTrackHeaderPktIf.ulTimestampUs   += (tOCT_UINT32)m_dPrecisionLoss;
			m_dPrecisionLoss                    -= (tOCT_UINT32)m_dPrecisionLoss;

			while(m_tTrackHeaderPktIf.ulTimestampUs >= (1000 * 1000))
			{
				m_tTrackHeaderPktIf.ulTimestampUs -= (1000 * 1000);
				m_tTrackHeaderPktIf.ulTimestampS++;
			}
		} 
    } /* END while(0 != ulDataLeftToWrite) */

	/* should free all the memory (ulDataLeftToWrite = 0)*/
	m_NbSendData +=(ulTotalNbDataToWrite - ulDataLeftToWrite);
    return (ulTotalNbDataToWrite - ulDataLeftToWrite); 
}

/*###########################################################################*\
                               PRIVATE FUNCTION
\*###########################################################################*/
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:    AnalyseRfc3984Chunk    
*                   
*   Description: Function that analyse the chunk and initialise the info struct
*
*   Return:		 nothing       
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMsoPacketH264::AnalyseRfc3984Chunk(
	tOCT_UINT8		* fi_pbyDataToWrite,
	tOCT_UINT32		  fi_ulDataLeftToWrite,
	tOCT_BOOL32		  fi_IsChunkComplete,
	tRFC3984_INFO	* fio_Rfc3984Info)
{
	tOCT_UINT32 ulBufferSize			= 0;


	tOCT_UINT32	ulDataStartOffset		= 0;				/* Offset in the buffer without Start code and Nal Unit*/

	//TODO rename m_ulBufferSize to m_ulRemainBufferSize

	tOCT_BOOL32 bNextStartCodeDetected	= cOCT_FALSE;
	tOCT_BOOL32 bBufferEndDetected		= cOCT_FALSE;
	tOCT_BOOL32	bSliceIsComplete		= cOCT_FALSE;
	tOCT_UINT32	ulChunkPos				= 0;

	fio_Rfc3984Info->pubyData			= &fi_pbyDataToWrite[ulBufferSize];
	fio_Rfc3984Info->bMoreThanOnePkt	= cOCT_FALSE;

	/*******************************************************************************************/
	/* 1 : Explore the file in order to find if there is more than 1 packet (sps, pps, sei,...)*/
	{
		tOCT_BOOL32 bFindFirstNalUnit			= cOCT_FALSE;

		tOCT_UINT32	  bIsDataLeftInSegment		= cOCT_TRUE;
		tOCT_UINT8  * ptNalUnit					= NULL;
		tOCT_UINT8  * pbyDataStart				= NULL;
		tOCT_UINT8	* pabyStartCodeAddr			= NULL;
		tOCT_UINT8  * pabyFileStart				= fi_pbyDataToWrite;
		tOCT_UINT8  * pabyFile					= pabyFileStart;	
		tOCT_UINT8  * pbyBufferEnd				= pabyFileStart + fi_ulDataLeftToWrite;
		

		/* Analyze start code into temp buffer */
		if( m_ulBufferSize )
		{
			bIsDataLeftInSegment = FindNextStartCodeAndNalUnit(	&m_ulStartCodeDetectionZeroCnt, 
			 													m_abyPacketBuffer,
																m_abyPacketBuffer + m_ulBufferSize,
																&pabyStartCodeAddr,
																(tRFC3984_NAL_UNIT **)&ptNalUnit,
																&pbyDataStart);
			mMEDIA_DEBUG_ASSERT( pbyDataStart == NULL );
			mMEDIA_DEBUG_ASSERT( pabyStartCodeAddr == NULL );
			mMEDIA_DEBUG_ASSERT( ptNalUnit == NULL );
		}

	
		do
		{

			/* Find the next start code in the file chunk */
			bIsDataLeftInSegment  = FindNextStartCodeAndNalUnit(	&m_ulStartCodeDetectionZeroCnt, 
																	pabyFile,
																	pbyBufferEnd,
																	&pabyStartCodeAddr,
																	(tRFC3984_NAL_UNIT **)&ptNalUnit,
																	&pbyDataStart);
			if(cOCT_TRUE == bIsDataLeftInSegment)
			{
				ulChunkPos			= (tOCT_UINT32)(pabyStartCodeAddr - pabyFileStart);

				bFindFirstNalUnit	= (NULL != ptNalUnit) && ((ulChunkPos + m_ulBufferSize) == 0 );

				
				/* We found a start code at the start of the chunk in the previous
				   iteration so the nal unit is for the current packet */
				if(cOCT_TRUE == bFindFirstNalUnit)
				{
					/* Set the NAL unit and Reset the Frag Unit*/
					fio_Rfc3984Info->nalUnit.ubyNalUnit		= *ptNalUnit;
					fio_Rfc3984Info->fragUnit.ubyFragUnit	= 0;
					
					/*Reset the fragmented flag*/
					fio_Rfc3984Info->bIsFragmented			= cOCT_FALSE;

					/* if there is a start code at the start of the chunk, the data start rigth after the nal unit*/
					ulDataStartOffset = (tOCT_UINT32)(ptNalUnit - pabyFileStart) + 1 ;
				
				}
				else
				{
					bNextStartCodeDetected = cOCT_TRUE;
					
					/* We detect an other start code, so we are too far in the current buffer */
					ulBufferSize = ulChunkPos;

					/*If we find an other start code, we must see if we found an other first macrobloc in slice*/
					if(pbyDataStart != NULL)
					{
						bSliceIsComplete	= ((cFIRST_MB_IN_SLICE_IS_0_MASK & *pbyDataStart) != 0);
						
						fio_Rfc3984Info->bMoreThanOnePkt = cOCT_TRUE;
					}
				}
				pabyFile = ptNalUnit;
			}
			else
			{
				ulBufferSize = fi_ulDataLeftToWrite;
			}
		} while(cOCT_FALSE == bNextStartCodeDetected &&  cOCT_TRUE == bIsDataLeftInSegment);
	} 

	bBufferEndDetected	= (ulBufferSize >= fi_ulDataLeftToWrite);
	
	/* If we are at the end of a chunk the slice is completed*/
	if(cOCT_TRUE == bBufferEndDetected && cOCT_TRUE == fi_IsChunkComplete)
	{
		bSliceIsComplete	= cOCT_TRUE;
	}

	fio_Rfc3984Info->pubyData		= &fi_pbyDataToWrite[ulDataStartOffset];
	fio_Rfc3984Info->ulDataSize		= ulBufferSize - ulDataStartOffset;
	
	fio_Rfc3984Info->ulSizeInChunk	= ulBufferSize;


	/*******************************************************************************************/
	/* 2 : If the size is bigger than one packet, we need to fragment the packet. for that we  */
	/*     must copy the NAL type and set it into the Frag Type, and then set the NAL type to  */
	/*	   FU-A :																			   */
	/*            Before [F][NRI][NalType] => After [F][NRI][FU-A][S][E][R][NalType]		   */
	{
		tOCT_UINT32	ulMaxPacketSize = cMAX_PACKET_PAYLOAD_SIZE + ulDataStartOffset;
		
		/*If we need to fragment the frame*/
		if(ulMaxPacketSize <= (ulBufferSize + m_ulBufferSize ))
		{
			/* the size of the packet in this case is the maximum size wihtout the remaining size*/
			fio_Rfc3984Info->ulDataSize		= (ulMaxPacketSize - m_ulBufferSize) - ulDataStartOffset;
			fio_Rfc3984Info->ulSizeInChunk	= (ulMaxPacketSize - m_ulBufferSize);
			ulBufferSize					= (ulMaxPacketSize - m_ulBufferSize);

			/* If the Nal Unit was prensent, it means it is the first Packet, init the fragmented unit*/
			if(cOCT_FALSE == fio_Rfc3984Info->bIsFragmented)
			{
				fio_Rfc3984Info->fragUnit.fragUnitValues.ubyFragUnitEnd			= cOCT_FALSE;
				fio_Rfc3984Info->fragUnit.fragUnitValues.ubyFragUnitReserved	= cOCT_FALSE;
				fio_Rfc3984Info->fragUnit.fragUnitValues.ubyFragUnitStart		= cOCT_TRUE;
				fio_Rfc3984Info->fragUnit.fragUnitValues.ubyFragUnitType		= fio_Rfc3984Info->nalUnit.nalUnitValues.ubyNalUnitType;
				fio_Rfc3984Info->nalUnit.nalUnitValues.ubyNalUnitType			= cRFC3984_TYPE_FU_A;
			}
			/*The fragmented packet is too big , but it is not the firts one*/
			else 
			{			
				fio_Rfc3984Info->fragUnit.fragUnitValues.ubyFragUnitStart		= cOCT_FALSE;
			}
			fio_Rfc3984Info->bIsFragmented = cOCT_TRUE;
		}
		else /*Even if the size is lower than the maximum , the frame can still be fragmented*/
		{			
			/*if the chunk is complete and it is a fragmented unit, it is the last fragmented unit*/
			if(cOCT_TRUE == fio_Rfc3984Info->bIsFragmented)
			{
				fio_Rfc3984Info->fragUnit.fragUnitValues.ubyFragUnitEnd		= cOCT_TRUE;
				fio_Rfc3984Info->fragUnit.fragUnitValues.ubyFragUnitStart	= cOCT_FALSE;
			}
		}
	}
	/*******************************************************************************************/
	/* 3 : Finally, if we have the frame complete flag and we finish all the data , we should  */
	/*     set a marker bit.																   */
	{
		/* A frame is a Chunk, so if we have a complete chunk and we look at all its data, we set the marker*/
		tOCT_BOOL32	bIsChunkFinish = (cOCT_TRUE == fi_IsChunkComplete) && (ulBufferSize == fi_ulDataLeftToWrite);

		/*We only have a marker bit if the nal unit is a slice, and IDR or the last paket of a fragmented frame*/
		if(cOCT_TRUE == bIsChunkFinish)
		{
			fio_Rfc3984Info->bMarker = cOCT_TRUE;
		}
		else
		{
			fio_Rfc3984Info->bMarker = cOCT_FALSE;
		}
	}
}
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:     WriteRfc3984Packet  
*                   
*   Description:  Function write everything that should be in the packet 
*
*   Return:		  nothing      
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMsoPacketH264::WriteRfc3984Packet(
	tRFC3984_INFO	* fio_Rfc3984Info)
{        
	tOCT_UINT8 					  * pbyTrackHdr			=	(tOCT_UINT8 *)&m_tTrackHeaderPktIf;
	tOCT_UINT8 					  * pbyDataToWrite		=   fio_Rfc3984Info->pubyData;
	tOCT_UINT32						ulDataSize			=	fio_Rfc3984Info->ulDataSize;
	tOCT_BOOL32						bMarker				=	fio_Rfc3984Info->bMarker;
	tOCT_BOOL32						bIsFragmented		=	fio_Rfc3984Info->bIsFragmented;
	tOCT_UINT8						ubyNalUnit			=   fio_Rfc3984Info->nalUnit.ubyNalUnit;
	tOCT_UINT8						ubyFragUnit			=   fio_Rfc3984Info->fragUnit.ubyFragUnit;
	tOCTVOCNET_PKT_DATA_D_HEADER	VocnetDataPktDHeader;
	
	/* Set Packet Header */
    memset(&VocnetDataPktDHeader, 0xAB, sizeof(tOCTVOCNET_PKT_DATA_D_HEADER) );
    VocnetDataPktDHeader.VocNetHeader.hLogicalObj.aulHandle[0] = 0xAAAAAAAA;
    VocnetDataPktDHeader.VocNetHeader.hLogicalObj.aulHandle[1] = 0xBBBBBBBB;
    VocnetDataPktDHeader.VocNetHeader.hLogicalObj.aulHandle[2] = 0xCCCCCCCC;

    VocnetDataPktDHeader.ul_Rtp_PktType_Pad_Offset			   = m_ulPayloadType << 22;
    VocnetDataPktDHeader.aulRtp[0]							   = 0xFFFF;
    VocnetDataPktDHeader.aulRtp[1]							   = m_ulTimestamp;
    VocnetDataPktDHeader.aulRtp[2]							   = 0;
    
	/* Set the marker bit if there is one*/
	if(cOCT_TRUE == bMarker)
	{
		VocnetDataPktDHeader.aulRtp[0] |= (1 << 23);

		/* For a Video Packet, complete sample => a packet with a marker bit */
		m_fCompleteSampleAtLastWrite = cOCT_TRUE;
	}

    /* Update the track info prior to write it into track buffer */
    m_tTrackHeaderPktIf.ulSize  = sizeof( tOCTVOCNET_PKT_DATA_D_HEADER);
    m_tTrackHeaderPktIf.ulSize += ((ulDataSize + m_ulBufferSize) + cH264_NAL_UNIT_SIZE_IN_BYTES);

	/*if the packet is fragmented, we need to add a other byte for the fragmented unit*/
	if(cOCT_TRUE == bIsFragmented)
	{
		/* Make sure that the packet we send is a fragmented packet */
		mMEDIA_DEBUG_ASSERT( cRFC3984_TYPE_FU_A  ==  fio_Rfc3984Info->nalUnit.nalUnitValues.ubyNalUnitType );

		m_tTrackHeaderPktIf.ulSize += cH264_FRAG_UNIT_SIZE_IN_BYTES;
	}

    /* Write tTRACK_FIFO_HEADER */
	{
		/* set marker flag */
		m_tTrackHeaderPktIf.bMarkerFlag = bMarker;

		/* write in video track buffer */
		m_poTrackBuffer->WriteAndCommit(pbyTrackHdr, sizeof(tTRACK_FIFO_HEADER));

		/* reset resynch flag? */
		if(m_tTrackHeaderPktIf.bResyncFlag)
		{
			m_tTrackHeaderPktIf.bResyncFlag = FALSE;
		}
	}

	/* Write D Pkt header */
    m_poTrackBuffer->WriteAndCommit((tOCT_UINT8 *)&VocnetDataPktDHeader, sizeof( tOCTVOCNET_PKT_DATA_D_HEADER));

    /* Write the NAL Unit */
	m_poTrackBuffer->WriteAndCommit(&ubyNalUnit,cH264_NAL_UNIT_SIZE_IN_BYTES);
	
	/* Write the Frag Unit (if fragmented) */
	if(cOCT_TRUE == bIsFragmented)
	{
		m_poTrackBuffer->WriteAndCommit(&ubyFragUnit,cH264_FRAG_UNIT_SIZE_IN_BYTES);
	}
	
	/* Write the remaining buffer (if there is data inside) */
    if(0 != m_ulBufferSize)
    {
        m_poTrackBuffer->WriteAndCommit(m_abyPacketBuffer, m_ulBufferSize);

		/* Data is writen , we no longer need this buffer */
        m_ulBufferSize  = 0;

    }
    /* Write payload */
    m_poTrackBuffer->WriteAndCommit(pbyDataToWrite, ulDataSize);
	
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           MediaStreamFileParserH264.cpp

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

#include "../_include/_MediaStreamEngine.h"
#include "../porting/MediaOs.h"
#include "../_include/_MediaStreamFileParserH264.h"
#include "../_include/_MediaStreamH264CommonDefine.h"
using namespace Octasic::Media;


/********************************  DEFINES  **********************************/

/*###########################################################################*\
                               H264 FILE PARSING
\*###########################################################################*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       CMsoFileParserH264
*                   
*   Description:    Creator of the CMsoFileParserH264 object
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMsoFileParserH264::CMsoFileParserH264(CFileIoBuffer	* f_pFileIo, 
                                       tOCT_UINT32		  f_ulRate2x): 
    CMsoFileParser(f_pFileIo)
{ 
    /*Initialise variable*/
	m_eMediaType						= eMEDIA_TYPE_VIDEO;

	/*Frame Rate is not given by the Raw H264*/
	m_VideoConfig.ulRate        		= f_ulRate2x>>1;

	m_VideoConfig.ulPayloadType 		= cOCTVOCNET_PKT_D_TYPE_ENUM_H264_RTP_RFC3984;
	m_VideoConfig.ulStreamId			= 0;

	/* Private variable initialisation */
	m_ulFileDataLeftToProcess			= 0;	
	m_bChunkSizeIsKnown					= cOCT_FALSE;
	m_ulFrameSize						= cUNKNOWN_CHUNK_SIZE;
	m_bFirstMbOfFrameAlreadyDetected	= cOCT_FALSE;
	m_ulFileDataProcessed				= 0;
	m_pubyLastFilePositionWatch			= NULL;

	m_ulStartCodeDetectionZeroCnt		 = 0;
    return;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:        GetChunkSizeAndType
*                   
*   Description:    
*
*   Return:         Return the size of the next chunk to be process    
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParserH264::GetChunkSizeAndType(tMEDIA_TYPE * f_peMediaType) 
{

	/*Set the media type*/
	*f_peMediaType =  m_eMediaType;
    
	/*if you finished the file, you can't do anything*/
	if( 0 == m_ulFileDataLeftToProcess )
    {
		return 0;
	}

	/*if you still have data to process return this data*/
	if( 0 != m_ulDataLeftToProcess )
    {
		return m_ulDataLeftToProcess;
	}
    
	/* Get the size of the next chunk (if you can find the end of a chunk)*/
	m_bChunkSizeIsKnown = GetFrameSizeInByte(m_poFileIoBuffer, &m_ulDataLeftToProcess);

	/*If you don't know the size of a chunk , that means you are in a 
	  wrap arround case in the buffer, or the file has not been read 
	  yet to the end of the current frame. In both case, we should
	  return the size of the data read in order to process it.*/
	if(cOCT_TRUE == m_bChunkSizeIsKnown)
	{
		m_ulFrameSize = m_ulDataLeftToProcess;
	}
	else
	{
		m_ulFrameSize = cUNKNOWN_CHUNK_SIZE;
	}
  
    /*return the data left to process in the current frame*/
    return m_ulDataLeftToProcess;

}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       GetFileChunk
*                   
*   Description:    
*
*   Return:         If the memory descriptor tOCT_SEGMENT_DESCRIPTOR returns 
*                   the complete chunk it returns TRUE else it returns FALSE
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParserH264::GetFileChunk(tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor)
{
	mMEDIA_DEBUG_ASSERT( m_ulDataLeftToProcess < cOCTMEDIA_FSE_FILE_IO_BUFFER_SIZE );

    /* Retrieve a memory descriptor from circular buffer */ 
	tOCT_BOOL32	bIsChunkCompleted	= cOCT_FALSE;

	/* Get the size of a continuous segment in memory */
    m_poFileIoBuffer->GetDataSegmentDescriptor(f_pMemDescriptor);

    /* If there are more than one chunk in the memory, set the size to the current chunk*/
    if(f_pMemDescriptor->ulSize >= m_ulDataLeftToProcess)
	{
        f_pMemDescriptor->ulSize = m_ulDataLeftToProcess;
	}

	/*Make sure that we are trying to process a chunk (or what we have found)*/
	mMEDIA_DEBUG_ASSERT(f_pMemDescriptor->ulSize <= m_ulDataLeftToProcess);
	
	/* if the chunk size is known , the chunk is completed */
	bIsChunkCompleted = (	( cOCT_TRUE					== m_bChunkSizeIsKnown	 )	&& 
							( f_pMemDescriptor->ulSize	== m_ulDataLeftToProcess )	&&
							( 0							!= m_ulDataLeftToProcess ));
    
    return  bIsChunkCompleted;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       FreeFileChunk    
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMsoFileParserH264::FreeFileChunk( tOCT_UINT32 f_ulNbBytes )
{
	if( m_poFileIoBuffer->GetLevelInBytes() == 0 )
		return;

	mMEDIA_DEBUG_ASSERT( m_poFileIoBuffer->GetLevelInBytes() >= f_ulNbBytes );

	mMEDIA_DEBUG_ASSERT( (m_ulDataLeftToProcess - f_ulNbBytes) < cOCTMEDIA_FSE_FILE_IO_BUFFER_SIZE );

	
	/* Update the read pointer */   
	mMEDIA_DEBUG( tOCT_UINT32 ulRc = ) m_poFileIoBuffer->UpdateReadPtr( f_ulNbBytes );

	mMEDIA_DEBUG_ASSERT( ulRc == cOCTMEDIA_FSE_RC_OK );

	/* change the File and the Frame size left to process */
    m_ulDataLeftToProcess       -= f_ulNbBytes;
    m_ulFileDataLeftToProcess	-= f_ulNbBytes;
	m_ulFileDataProcessed		+= f_ulNbBytes;


	mMEDIA_DEBUG_ASSERT( m_ulDataLeftToProcess < cOCTMEDIA_FSE_FILE_IO_BUFFER_SIZE );

	/* Make sure we are not reading data outside of the file*/
	mMEDIA_DEBUG_ASSERT( m_poFileIoBuffer->GetFileSize() >= m_ulFileDataProcessed );

}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ParseHeader
*                   
*   Description:    Parse the H264 header
*
*   Return:         return the resulting error code of the header parsing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParserH264::ParseHeader(void)
{
		
    m_ulFileDataLeftToProcess   =	m_poFileIoBuffer->GetFileSize();
	
	/* Frame in Raw H264 have variable size, so we
	   cannot know the size without looking at the file*/
	m_ulFrameSize = cUNKNOWN_CHUNK_SIZE;
	

    //No header to parser... RAW H264 file doesn't have header
	return cOCTVC1_RC_OK;

}

/*###########################################################################*\
                               H264 FILE GENERATION
\*###########################################################################*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       WriteHeader    
*                   
*   Description:    Raw H264 file don't have file header
*
*   Return:         Ok
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParserH264::WriteHeader( CMediaStreamRemote *   f_aRemote,  
                                             tOCT_UINT32            f_ulNbRemote, 
                                             tOCT_BOOL32            f_fUpdateSize )
{
	
	mOCTMEDIA_UNREFERENCED_PARAMETER(f_aRemote);
	mOCTMEDIA_UNREFERENCED_PARAMETER(f_ulNbRemote);
	mOCTMEDIA_UNREFERENCED_PARAMETER(f_fUpdateSize);
    return cOCTVC1_RC_OK;
}



/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       WriteFileChunk    
*                   
*   Description:    Set the start code of the Raw h264 stream and remove the
*					FU-A type
*
*   Return:			The size of the data read from the packet
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 CMsoFileParserH264::WriteFileChunk ( tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor,
                                                 tMEDIA_TYPE               f_eTrackType,
                                                 tOCT_BOOL32               f_fChunkStart,
                                                 tOCT_BOOL32               f_fChunkEnd   )
{
	tOCT_UINT32 ulWriteSize					= 0;

    mMEDIA_DEBUG_ASSERT( f_eTrackType != cOCTMEDIA_FSE_TRACK_TYPE_ENUM_INVALID ) ;

	/* Verify that there is enough place in the buffer to write the entire packet with the start code */ 
    tOCT_UINT32 ulFreeSegmentSize = m_poFileIoBuffer->GetFreeSizeInBytes();

	
	mOCTMEDIA_UNREFERENCED_PARAMETER(f_fChunkStart);
	mOCTMEDIA_UNREFERENCED_PARAMETER(f_fChunkEnd);

    if( ulFreeSegmentSize <  f_pMemDescriptor->ulSize + cH264_START_CODE_SIZE_IN_BYTES )
    {
        return 0;
    }

    mMEDIA_DEBUG_ASSERT( f_eTrackType == m_eMediaType );
    if( f_eTrackType != m_eMediaType )
        return f_pMemDescriptor->ulSize; //We must drop this sample


    mMEDIA_DEBUG_ASSERT( cOCTVOCNET_PKT_D_TYPE_ENUM_H264_RTP_RFC3984 == m_VideoConfig.ulPayloadType );
	
	/* If the packet is not empty */
	if(0 < f_pMemDescriptor->ulSize)
	{

		tOCT_UINT8 ubyNalUnit = f_pMemDescriptor->pbyBuffer[0];
		tOCT_UINT8 aubyStartCode[4]	=	{00,00,00,01};
		/*If we have a Fragmented unit (Type = FU-A (28))*/
		if((ubyNalUnit & cNAL_TYPE_MASK) == cRFC3984_TYPE_FU_A)
		{
			tOCT_UINT8	 ubyFragUnit = f_pMemDescriptor->pbyBuffer[1];
			tOCT_UINT8 * pubyData	 = f_pMemDescriptor->pbyBuffer	+ 2;
			tOCT_UINT32	 ulDataSize  = f_pMemDescriptor->ulSize		- 2;
			
			/* we must ulWriteSize increment of the size we read from the packet*/
			ulWriteSize += 2;

			/* if the start bit is 1, we need to set the NAL*/
			if((ubyFragUnit & cNAL_START_BIT_MASK) == cNAL_START_BIT)
			{
				tOCT_UINT32	ulNbBitWritten = 0;
				/*                      0_______2 3____7 8__10_11__15 
				 * FU-A Type (16 bits): [F] [NRI] [FU-A] [SER] [TYPE]
				 *                      0_______2              4____8 
				 * Needed val (8 bits): [F] [NRI] [REMOVE PART][TYPE] 
				 */ 
				ubyNalUnit = (ubyNalUnit & (~cNAL_TYPE_MASK)) + (ubyFragUnit & cNAL_TYPE_MASK);
				
				/* Put the H.264 NAL Bytestream start code (used in file mode only) */
				ulNbBitWritten = m_poFileIoBuffer->WriteAndCommit( aubyStartCode, 4);
				mMEDIA_DEBUG_ASSERT(4 == ulNbBitWritten);
				/* Write Start code*/
				ulNbBitWritten = m_poFileIoBuffer->WriteAndCommit( &ubyNalUnit, 1);
				mMEDIA_DEBUG_ASSERT(1 == ulNbBitWritten);

			}

			/* we must ulWriteSize increment of the size we read from the packet*/
			ulWriteSize += m_poFileIoBuffer->WriteAndCommit(pubyData, ulDataSize);
		}
		else
		{
			/* Put the H.264 NAL Bytestream start code (used in file mode only) */
			m_poFileIoBuffer->WriteAndCommit( aubyStartCode, 4);

			/* we must ulWriteSize increment of the size we read from the packet*/
			ulWriteSize = m_poFileIoBuffer->WriteAndCommit(f_pMemDescriptor->pbyBuffer, f_pMemDescriptor->ulSize);
			
			
		}
	}
  
	/* If we had enough place to set the entire packet, the entire packet should be written*/
    mMEDIA_DEBUG_ASSERT( ulWriteSize == f_pMemDescriptor->ulSize );

    return ulWriteSize;
}

/*###########################################################################*\
                               PRIVATE FUNCTION
\*###########################################################################*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       GetNextFrameSizeInByte    
*                   
*   Description:    Give the size in byte of the next frame to be send
*
*   Return:			1 if the end of a frame has been detected, 0 if not	
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParserH264::GetFrameSizeInByte(CFileIoBuffer * fi_pFileIoBuffer, tOCT_UINT32 * fo_pulFrameSize)
{
	/* Flag */
	tOCT_BOOL32				  bEndOfFrameDetected		= cOCT_FALSE;
	tOCT_BOOL32				  bLastSegmentOfFile		= cOCT_FALSE;
	
	/* File and segment Position and size, The Segment stat with an offset corresponding to the start code size and the nal unit size*/
	tOCT_UINT32				  ulSegmentSize				= 0;
	tOCT_UINT32				  ulFileSize				= 0;

	/* Memory Pointer */
	tOCT_UINT8				* pubyMemorySegmentStart	= NULL;
    tOCT_SEGMENT_DESCRIPTOR	  MemDescriptor;

	size_t				  ulFrameSize				= 0;
	/* Get Position in file */
    fi_pFileIoBuffer->GetDataSegmentDescriptor(&MemDescriptor);

	/* Init variables */
	pubyMemorySegmentStart	=	MemDescriptor.pbyBuffer;
	ulSegmentSize			=	MemDescriptor.ulSize;
	ulFileSize				=   fi_pFileIoBuffer->GetFileSize();


	
	/* If the File size is lower or equal to the data processed and 
	   the remain segment size, we are processing the last segment. */
	bLastSegmentOfFile	=  (ulFileSize <= (m_ulFileDataProcessed + ulSegmentSize));
	
	{

		tRFC3984_NAL_UNIT *	ptNalUnit				= NULL;
		tOCT_UINT32			bIsDataLeftInSegment	= cOCT_TRUE;
		tOCT_UINT8		  *	pbyFirstMbInSlice		= NULL;
		tOCT_UINT8		  *	pabyStartCodeAddr		= NULL;
		tOCT_UINT8		  * pabyMemorySegment		= pubyMemorySegmentStart;
		tOCT_UINT8		  * pubyMemorySegmentEnd	= NULL; 


		while(cOCT_FALSE == bEndOfFrameDetected && cOCT_TRUE == bIsDataLeftInSegment)
		{

			mMEDIA_DEBUG_ASSERT( ( pubyMemorySegmentStart + ulSegmentSize -1 ) <= fi_pFileIoBuffer->GetEndPtr() );

			pubyMemorySegmentEnd = pabyMemorySegment + ulSegmentSize;

			if( pubyMemorySegmentEnd > fi_pFileIoBuffer->GetEndPtr() )
				pubyMemorySegmentEnd = fi_pFileIoBuffer->GetEndPtr();

			bIsDataLeftInSegment = FindNextStartCodeAndNalUnit(	&m_ulStartCodeDetectionZeroCnt, 
																pabyMemorySegment,
																pubyMemorySegmentEnd,
																&pabyStartCodeAddr, 
																&ptNalUnit, 
																&pbyFirstMbInSlice );


			/* If we found a slice we have acces to the first Mb in slice THEN we can verify where in the frame we are*/
			if(NULL != pbyFirstMbInSlice)
			{
				/* If we have a data slice, if the next bit after the nal is 1 , we have the first macrobloc of the frame*/	
				tOCT_BOOL32 bIsFirstSlice = (0 != (cFIRST_MB_IN_SLICE_IS_0_MASK & *pbyFirstMbInSlice));

				if(cOCT_TRUE == bIsFirstSlice)
				{
					/* If we found a first Macrobloc in a frame THEN we set a flag, and we continue to search*/
					if(cOCT_FALSE == m_bFirstMbOfFrameAlreadyDetected)
					{
						m_bFirstMbOfFrameAlreadyDetected = cOCT_TRUE;
					}
					/* if we found a second first macrobloc in a frame or a non data slice, we know the size of the chunk*/
					else
					{
						bEndOfFrameDetected		= cOCT_TRUE;
						ulFrameSize				= pabyStartCodeAddr - pubyMemorySegmentStart;
					}
				}
			}
			/* In the case where we have a configuration packet, we also have a new frame, */
			else if( NULL != ptNalUnit)
			{
				tOCT_BOOL32 bNextPacketIsConfigForNewFrames =  (cNALU_TYPE_SEI == ptNalUnit->ubyNalUnitType)   || \
															   (cNALU_TYPE_SPS == ptNalUnit->ubyNalUnitType)   || \
															   (cNALU_TYPE_PPS == ptNalUnit->ubyNalUnitType);

				/* We only have a new frame is the first one is already detected */
				if( cOCT_TRUE == m_bFirstMbOfFrameAlreadyDetected && bNextPacketIsConfigForNewFrames )
				{
					bEndOfFrameDetected		= cOCT_TRUE;
					ulFrameSize				= pabyStartCodeAddr - pubyMemorySegmentStart;
				}
			}

			/* IF there is still data and we didn't find the end of the frame THEN continue in the file */
			if((NULL != ptNalUnit) && (cOCT_FALSE == bEndOfFrameDetected))
			{
				pabyMemorySegment = (tOCT_UINT8 *)ptNalUnit;
			}

			/* IF There is no more data and we didn't find the end of the frame THEN set the frame size to the total of data */
			if(cOCT_FALSE == bIsDataLeftInSegment)
			{
				ulFrameSize = ulSegmentSize;
			}

		}
	}

	/*if the current position is higher than the segment size, and we are at the end of file we must have a frame end*/
	bEndOfFrameDetected	  |= (( ulFrameSize	>= ulSegmentSize ) && ( cOCT_TRUE == bLastSegmentOfFile ) && (0 != ulFrameSize));

	/*If we found the end of the frame, we can reset the flag*/
	if(cOCT_TRUE == bEndOfFrameDetected)
	{
		m_bFirstMbOfFrameAlreadyDetected = cOCT_FALSE;
	}

	m_pubyLastFilePositionWatch = pubyMemorySegmentStart;

	mMEDIA_DEBUG_ASSERT( ulFrameSize < cOCTMEDIA_FSE_FILE_IO_BUFFER_SIZE );

	*fo_pulFrameSize = ulFrameSize;

	return bEndOfFrameDetected;
}

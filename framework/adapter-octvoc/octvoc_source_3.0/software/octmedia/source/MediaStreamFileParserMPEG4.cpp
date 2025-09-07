/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           MediaStreamFileParserMPEG4.cpp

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
#include "../_include/_MediaStreamFileParserMPEG4.h"

using namespace Octasic::Media;


/********************************  DEFINES  **********************************/

/*###########################################################################*\
                               MPEG4 FILE PARSING
\*###########################################################################*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       CMsoFileParserMPEG4
*                   
*   Description:    Creator of the CMsoFileParserMPEG4 object
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMsoFileParserMPEG4::CMsoFileParserMPEG4(CFileIoBuffer	* f_pFileIo, 
                                       tOCT_UINT32		  f_ulRate2x): 
    CMsoFileParser(f_pFileIo)
{ 
    /*Initialise variable*/
	m_eMediaType						= eMEDIA_TYPE_VIDEO;

	/*Frame Rate is not given by the Raw MPEG4*/
	m_VideoConfig.ulRate        		= f_ulRate2x>>1;

	m_VideoConfig.ulPayloadType 		= cOCTVOCNET_PKT_D_TYPE_ENUM_MPEG4_RTP_RFC3016;
	m_VideoConfig.ulStreamId			= 0;

	/* Private variable initialisation */
	m_ulFileDataLeftToProcess			= 0;	
	m_bChunkSizeIsKnown					= cOCT_FALSE;
	m_ulFrameSize						= cUNKNOWN_CHUNK_SIZE;
	m_bStartCodeAlreadyDetected			= cOCT_FALSE;
	m_ulFileDataProcessed				= 0;
	m_pubyLastFilePositionWatch			= NULL;
	m_ulDataLeftToProcess				= 0;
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
tOCT_UINT32 CMsoFileParserMPEG4::GetChunkSizeAndType(tMEDIA_TYPE * f_peMediaType) 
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

	/* Make sure there is no data left to process*/
	mMEDIA_DEBUG_ASSERT(0 == m_ulDataLeftToProcess);
    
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
tOCT_UINT32 CMsoFileParserMPEG4::GetFileChunk(tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor)
{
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
	mMEDIA_DEBUG_ASSERT(f_pMemDescriptor->ulSize == m_ulDataLeftToProcess);
	
	/* if the chunk size is known , the chunk is completed */
	bIsChunkCompleted = (	(cOCT_TRUE					== m_bChunkSizeIsKnown)		&& 
							(f_pMemDescriptor->ulSize	== m_ulDataLeftToProcess)	&&
							(0							!= m_ulDataLeftToProcess));
    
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
void CMsoFileParserMPEG4::FreeFileChunk( tOCT_UINT32 f_ulNbBytes )
{
	/* Update the read pointer */   
	mMEDIA_DEBUG( tOCT_UINT32 ulRc = ) m_poFileIoBuffer->UpdateReadPtr( f_ulNbBytes );

	mMEDIA_DEBUG_ASSERT( ulRc == cOCTMEDIA_FSE_RC_OK );

	/* change the File and the Frame size left to process */
    m_ulDataLeftToProcess       -= f_ulNbBytes;
    m_ulFileDataLeftToProcess	-= f_ulNbBytes;
	m_ulFileDataProcessed		+= f_ulNbBytes;

	/* Make sure we are not reading data outside of the file*/
	mMEDIA_DEBUG_ASSERT( m_poFileIoBuffer->GetFileSize() >= m_ulFileDataProcessed );

}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ParseHeader
*                   
*   Description:    Parse the MPEG4 header
*
*   Return:         return the resulting error code of the header parsing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParserMPEG4::ParseHeader(void)
{
		
    m_ulFileDataLeftToProcess   =	m_poFileIoBuffer->GetFileSize();
	
	/* Frame in Raw MPEG4 have variable size, so we
	   cannot know the size without looking at the file*/
	m_ulFrameSize = cUNKNOWN_CHUNK_SIZE;
	

    //No header to parser... RAW MPEG4 file doesn't have header
	return cOCTVC1_RC_OK;

}

/*###########################################################################*\
                               MPEG4 FILE GENERATION
\*###########################################################################*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       WriteHeader    
*                   
*   Description:    Raw MPEG4 file don't have file header
*
*   Return:         Ok
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParserMPEG4::WriteHeader( CMediaStreamRemote *   f_aRemote,  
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
*   Description:    Raw MPEG4 write function
*
*   Return:			The size of the data read from the packet
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 CMsoFileParserMPEG4::WriteFileChunk ( tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor,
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

    if( ulFreeSegmentSize <  f_pMemDescriptor->ulSize)
    {
        return 0;
    }

    mMEDIA_DEBUG_ASSERT( f_eTrackType == m_eMediaType );
    if( f_eTrackType != m_eMediaType )
        return f_pMemDescriptor->ulSize; //We must drop this sample


    mMEDIA_DEBUG_ASSERT( cOCTVOCNET_PKT_D_TYPE_ENUM_MPEG4_RTP_RFC3016 == m_VideoConfig.ulPayloadType );
	
	/* If the packet is not empty */
	if(0 < f_pMemDescriptor->ulSize)
	{
		/* we must ulWriteSize increment of the size we read from the packet*/
		ulWriteSize = m_poFileIoBuffer->WriteAndCommit(f_pMemDescriptor->pbyBuffer, f_pMemDescriptor->ulSize);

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
tOCT_UINT32 CMsoFileParserMPEG4::GetFrameSizeInByte(CFileIoBuffer * fi_pFileIoBuffer, tOCT_UINT32 * fo_pulFrameSize)
{

	/* Flag */
	tOCT_BOOL32				  bEndOfFrameDetected		= cOCT_FALSE;
	tOCT_BOOL32				  bLastSegmentOfFile		= cOCT_FALSE;

	/* File and segment Position and size, The Segment stat with an offset corresponding to the start code size and the nal unit size*/
	tOCT_UINT32				  ulSegmentCurPos			= 0;
	tOCT_UINT32				  ulSegmentSize				= 0;
	tOCT_UINT32				  ulFileSize				= 0;
	tOCT_UINT32				  ulLastPosBeforeStartCode	= 0;
	/* Memory Pointer */
	tOCT_UINT8				* pubyFileData				= NULL;
	tOCT_UINT32				  ulNbZero					= 0;
	tOCT_UINT32				  ulChunkPos				= 0;
			  
    tOCT_SEGMENT_DESCRIPTOR	  MemDescriptor;

	/* Get Position in file */
    fi_pFileIoBuffer->GetDataSegmentDescriptor(&MemDescriptor);

	/* Init variables */
	pubyFileData		=	MemDescriptor.pbyBuffer;
	ulSegmentSize		=	MemDescriptor.ulSize;
	ulFileSize			=   fi_pFileIoBuffer->GetFileSize();

	
	/* If the File size is lower or equal to the data processed and 
	   the remain segment size, we are processing the last segment. */
	bLastSegmentOfFile	=  (ulFileSize <= (m_ulFileDataProcessed + ulSegmentSize));
	
	{
		tOCT_BOOL32	bStartCodeDetected = cOCT_FALSE;

		for(ulChunkPos = 0 ; (!bEndOfFrameDetected && (ulChunkPos < ulSegmentSize)) ; ulChunkPos++)
		{
			tOCT_UINT8 ubyCurByte = pubyFileData[ulChunkPos];	

			if(cOCT_TRUE == bStartCodeDetected)
			{
				/* if we found a second start code in a frame we know the size of the chunk*/
				if(cOCT_TRUE == m_bStartCodeAlreadyDetected)
				{
					bEndOfFrameDetected = cOCT_TRUE;
					ulSegmentCurPos = ulLastPosBeforeStartCode;
				}
				else
				{
					if(cMPEG4_VOP_CODE == ubyCurByte)
					{
						m_bStartCodeAlreadyDetected = cOCT_TRUE;
					}
				}

				/* Reset the current start code flag*/
				bStartCodeDetected = cOCT_FALSE;
			}

			/*If we found a first start code*/
			if((cMPEG4_NB_ZERO_IN_START_CODE <= ulNbZero) && (cMPEG4_START_CODE == ubyCurByte ))
			{
				
				bStartCodeDetected			= cOCT_TRUE;
				ulLastPosBeforeStartCode	= ulSegmentCurPos - cMPEG4_START_CODE_SIZE_IN_BYTES;

				
			}
			
			/* If the current byte is a 0 update the number of subsequents 0 found */
			ulNbZero = (ubyCurByte == 0) ? (ulNbZero + 1) : (0);		

			ulSegmentCurPos++; 
		}
	}

	/*if the current position is higher than the segment size, and we are at the end of file we must have a frame end*/
	bEndOfFrameDetected	  |= (	( ulSegmentCurPos	>= ulSegmentSize		)	&&
								( cOCT_TRUE			== bLastSegmentOfFile	)	&&
								( 0					!= ulSegmentCurPos		));

	/*If we found the end of the frame, we can reset the flag*/
	if(cOCT_TRUE == bEndOfFrameDetected)
	{
		m_bStartCodeAlreadyDetected = cOCT_FALSE;
	}

	m_pubyLastFilePositionWatch = pubyFileData;

	*fo_pulFrameSize = ulSegmentCurPos;

	return bEndOfFrameDetected;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           MediaStreamFileRiffParser.cpp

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
#include "../_include/_MediaStreamFileParserYuv.h"
#include "../porting/MediaOs.h"

using namespace Octasic::Media;


/********************************  DEFINES  **********************************/

/*###########################################################################*\
                               YUV FILE PARSING
\*###########################################################################*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       CMsoFileParserYuv
*                   
*   Description:    Creator of the CMsoFileParserYuv object
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMsoFileParserYuv::CMsoFileParserYuv(CFileIoBuffer * f_pFileIo,
									 tOCT_UINT32	 fi_ulRate2x,
									 tOCT_UINT32	 fi_ulHeight,
									 tOCT_UINT32	 fi_ulWidth,
									 tOCT_BOOL32	 fi_bIsPlayer) : 
    CMsoFileParser(f_pFileIo),
    m_ulImageSizeInByte(0),				
    m_ulImageDataLeftToProcess(0)
{	
	/*Initialise variable*/
    m_eMediaType                = eMEDIA_TYPE_VIDEO;
    m_VideoConfig.ulPayloadType = cOCTVOCNET_PKT_D_TYPE_ENUM_RAW_YUV_EXTENDED;
    m_VideoConfig.ulStreamId	= 0;
    m_VideoConfig.ulRate		= fi_ulRate2x >> 1;
	m_bIsPlayer					= fi_bIsPlayer;
	
	m_ulWidthInMb		= (fi_ulWidth  + (cYUV_MB_WIDTH  - 1)) / cYUV_MB_WIDTH;
    m_ulHeightInMb		= (fi_ulHeight + (cYUV_MB_HEIGHT - 1)) / cYUV_MB_HEIGHT;
	m_ulImageSizeInByte	= (m_ulHeightInMb * m_ulWidthInMb) * cYUV_MB_SIZE;

	
	/* Initialize Recorder variable*/ 
	m_ulFrameBufferLevel			= 0;
	m_bFrameReady				= cOCT_FALSE;
	m_pabyFrameBuffer			= (cOCT_FALSE == fi_bIsPlayer)? new tOCT_UINT8 [m_ulImageSizeInByte] : NULL ;

	m_ulHorzMbIdx				= 0;
	m_ulVertMbIdx				= 0;
    m_ulYOffset					= 0;
	m_ulCbOffset				= (m_ulWidthInMb * m_ulHeightInMb) * (cYUV_MB_WIDTH * cYUV_MB_HEIGHT);
	m_ulCrOffset				= m_ulCbOffset + ((m_ulWidthInMb * m_ulHeightInMb )  * (cYUV_BLOCK_WIDTH * cYUV_BLOCK_HEIGHT));
   
    return;
}
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       CMsoFileParserYuv
*                   
*   Description:    Destructor of the CMsoFileParserYuv object
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMsoFileParserYuv::~CMsoFileParserYuv()
{
    if(NULL !=  m_pabyFrameBuffer)
	{
        delete [] m_pabyFrameBuffer;
	}
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:        GetChunkSizeAndType
*                   
*   Description:    
*
*   Return:         Return the size of the next chunk to be process    
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParserYuv::GetChunkSizeAndType(tMEDIA_TYPE * f_peMediaType) 
{
    *f_peMediaType =  m_eMediaType;

	mMEDIA_DEBUG_ASSERT( m_ulDataLeftToProcess >= m_ulImageDataLeftToProcess );

    if( m_ulDataLeftToProcess )
    {
		/* If you have finish to process your image, get the size of a new one*/
        if( m_ulImageDataLeftToProcess == 0 )
        {
            mMEDIA_DEBUG_ASSERT( m_ulDataLeftToProcess >= m_ulImageSizeInByte );
            /* Process next image*/
            m_ulImageDataLeftToProcess = m_ulImageSizeInByte;
        }
        
        /*return the data left to process*/
        return m_ulImageDataLeftToProcess;

    } else 
        return 0;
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
tOCT_UINT32 CMsoFileParserYuv::GetFileChunk(tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor)
{
    /* Retrieve a memory descriptor from circular buffer */ 
    tOCT_UINT32 ulResult = m_poFileIoBuffer->GetDataSegmentDescriptor(f_pMemDescriptor, m_ulImageDataLeftToProcess );
   
    if(cOCTMEDIA_FSE_RC_BUFFER_NO_DATA == ulResult)
    {
        /* No data in file Io buffer */
        mMEDIA_DEBUG_ASSERT(0 == f_pMemDescriptor->ulSize);
        return FALSE;
    }

    /* If the memory descriptor returned by circular buffer is bigger then the data to process,
       reduce the size of the descriptor to return only the data chunk to be proceessed */
    if(f_pMemDescriptor->ulSize >= m_ulImageDataLeftToProcess)
	{
		f_pMemDescriptor->ulSize = m_ulImageDataLeftToProcess;
		/* The chunk is complete */
        return  TRUE;
	} 

    /* The chunk is incomplete */
    return FALSE;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       FreeFileChunk    
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMsoFileParserYuv::FreeFileChunk( tOCT_UINT32 f_ulNbBytes )
{
	mMEDIA_DEBUG_ASSERT( f_ulNbBytes <= m_ulDataLeftToProcess );
	mMEDIA_DEBUG_ASSERT( f_ulNbBytes <= m_ulImageDataLeftToProcess );

    m_poFileIoBuffer->UpdateReadPtr( f_ulNbBytes );
    m_ulDataLeftToProcess       -= f_ulNbBytes;
    m_ulImageDataLeftToProcess  -= f_ulNbBytes;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ParseHeader
*                   
*   Description:    Parse the YUV header
*
*   Return:         return the resulting error code of the header parsing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParserYuv::ParseHeader(void)
{

    m_ulDataLeftToProcess      = m_poFileIoBuffer->GetFileSize();
    m_ulImageDataLeftToProcess = m_ulImageSizeInByte;

	if( m_ulImageSizeInByte == 0 )
		return cOCTMEDIA_FSE_RC_PLAYER_YUV_INVALID_SIZE;
    
    /*If there is not enought data to do full all full frame, the video must be
      bad or not the good type, so we return an error*/
    if( m_ulDataLeftToProcess % ( m_ulImageSizeInByte ) )
        return cOCTMEDIA_FSE_RC_PLAYER_YUV_INCOMPLETE_FRAME;
		
	
    //No header to parser... YUV file doesn't have header
	return cOCTVC1_RC_OK;
}

/*###########################################################################*\
                               YUV FILE GENERATION
\*###########################################################################*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       WriteHeader    
*                   
*   Description:    Write the header of the yuv file, which is ... Nothing
*
*   Return:         ERROR
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParserYuv::WriteHeader( CMediaStreamRemote *   f_aRemote,  
                                             tOCT_UINT32            f_ulNbRemote, 
                                             tOCT_BOOL32            f_fUpdateSize )
{
    /* 
	 * No Header, Nothing to write, only return Ok
	 */
	
	mOCTMEDIA_UNREFERENCED_PARAMETER(f_aRemote);
	mOCTMEDIA_UNREFERENCED_PARAMETER(f_ulNbRemote);
	mOCTMEDIA_UNREFERENCED_PARAMETER(f_fUpdateSize);
    return cOCTVC1_RC_OK;
}



/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       WriteFileChunk    
*                   
*   Description:    Write the packet data into the file Io buffer (using a 
*					temporary buffer
*
*   Return:			the size of the data read
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParserYuv::WriteFileChunk ( tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor,
                                                 tMEDIA_TYPE               f_eTrackType,
                                                 tOCT_BOOL32               f_fChunkStart,
                                                 tOCT_BOOL32               f_fChunkEnd   )
{
	tOCT_UINT32	ulReadMemSize = 0;

	mOCTMEDIA_UNREFERENCED_PARAMETER(f_eTrackType);

	/* if the buffer level is higher than a frame we may have lost a marker packet, so the trame is ready */
	m_bFrameReady = (m_ulFrameBufferLevel >=  m_ulImageSizeInByte)				? cOCT_TRUE : m_bFrameReady;

	/* if we receive a new chunk start and the buffer level is not 0, free the buffer*/
	m_bFrameReady = ((cOCT_TRUE == f_fChunkStart) && (0 != m_ulFrameBufferLevel))	? cOCT_TRUE : m_bFrameReady;

	/*
	 * #1 Fill the temporary buffer : retreive all the data of one frame from the 
	 *	  packets and reorganise the data in order to have a planar frame
	 */
	{
		if(cOCT_FALSE == m_bFrameReady)
		{
			while(cYUV_MB_SIZE <= (f_pMemDescriptor->ulSize - ulReadMemSize))
			{
				SetOneMacroBlocFromMbTiledToPlanar(
					(&f_pMemDescriptor->pbyBuffer[ulReadMemSize]),
					m_pabyFrameBuffer,
					m_ulHorzMbIdx,
					m_ulVertMbIdx,
					(m_ulWidthInMb * cYUV_MB_WIDTH));

				/* update memory level*/
				ulReadMemSize			+= cYUV_MB_SIZE;
				m_ulFrameBufferLevel	+= cYUV_MB_SIZE;

				/* ajust the horizontal and vertical index for the next macrobloc */
				m_ulHorzMbIdx = ((m_ulHorzMbIdx + 1)	>= m_ulWidthInMb)	? 0					: m_ulHorzMbIdx + 1;
				m_ulVertMbIdx = (0						== m_ulHorzMbIdx)	? m_ulVertMbIdx + 1 : m_ulVertMbIdx;
				m_ulVertMbIdx = ((m_ulVertMbIdx + 1)	<= m_ulHeightInMb)	? m_ulVertMbIdx		: 0;
			
				/* If both index return to 0, the next macrobloc is for an other frame*/
				if((0 == m_ulVertMbIdx) && (0 == m_ulHorzMbIdx))
				{
					m_bFrameReady = cOCT_TRUE;
				}

			}
		}
	}

	/* If we have a chunk end but the frame is not ready, that means we lost packet, 
	 * so we set the frame ready in order to free the temporary buffer and to restart a new frame
	 */
	m_bFrameReady = (cOCT_TRUE == f_fChunkEnd) ? cOCT_TRUE : m_bFrameReady;

	/*
	 *	#2 Empty the temporary buffer : give the the file io buffer the current frame
  	 */
	{
		if(cOCT_TRUE == m_bFrameReady)
		{
			tOCT_UINT8 * pabyCurPos = NULL;	

			/* If the index are not a 0, we have a frame concealed. In order to 
			 * survive to a packet lost , we set the size to the frame size
			 */
			m_ulFrameBufferLevel = (0 != m_ulHorzMbIdx || 0 != m_ulVertMbIdx) ? m_ulImageSizeInByte : m_ulFrameBufferLevel;

			/* reset the index */
			m_ulHorzMbIdx = 0;
			m_ulVertMbIdx = 0;

			/* the current position is the */
			pabyCurPos			 =	&m_pabyFrameBuffer[m_ulImageSizeInByte - m_ulFrameBufferLevel];
			m_ulFrameBufferLevel -=	m_poFileIoBuffer->WriteAndCommit(pabyCurPos , m_ulFrameBufferLevel );

			/* The buffer is empty, we can load an other frame*/
			if(0 >= m_ulFrameBufferLevel)
			{
				/*verify that the buffer is not in the negative part*/
				mMEDIA_DEBUG_ASSERT(0x80000000 >= m_ulFrameBufferLevel);

				m_ulFrameBufferLevel =	0;
				m_bFrameReady		=	cOCT_FALSE;
			}

		}
	}
	/* return the number of bits read from the packet*/
    return ulReadMemSize;
}


/*###########################################################################*\
                               PRIVATE FUNCTION
\*###########################################################################*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       GetOneMacroBlocFromPlanarToMbTiled
*                   
*   Description:    this function get data from a planar frame buffer and set 
*					the specified macrobloc in an output buffer. 
*
*
*   Return:         nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMsoFileParserYuv::SetOneMacroBlocFromMbTiledToPlanar(
	tOCT_UINT8  * fi_pabySrc,	
	tOCT_UINT8  * fio_pabyDst, 
	tOCT_UINT32   fi_ulMbHorzIndex, 
	tOCT_UINT32   fi_ulMbVertIndex,
	tOCT_UINT32   fi_ulFrameWidth)
{
	tOCT_UINT32 ulMbTilePos			= 0;
	tOCT_UINT32 ulPlanarPos			= 0;
    tOCT_UINT32 ulVertIdx			= 0;	
    tOCT_UINT32 ulHorzIdx			= 0;

	tOCT_UINT32	ulCurMbLumaOffset	= ((fi_ulMbHorzIndex + (fi_ulMbVertIndex * fi_ulFrameWidth)) * cYUV_MB_WIDTH);
    tOCT_UINT32	ulCurMbChromaOffset = ((fi_ulMbHorzIndex + (fi_ulMbVertIndex * fi_ulFrameWidth>>1)) * cYUV_BLOCK_WIDTH);

	mMEDIA_DEBUG_ASSERT(fi_ulMbHorzIndex < m_ulWidthInMb);
	mMEDIA_DEBUG_ASSERT(fi_ulMbVertIndex < m_ulHeightInMb);
	
	/*Get the Luma part of the macrobloc*/
	for( ulVertIdx = 0;  ulVertIdx < cYUV_MB_HEIGHT ; ulVertIdx++ )
	{
		for(ulHorzIdx = 0;  ulHorzIdx < cYUV_MB_WIDTH ; ulHorzIdx++)
		{
			/*Get the position where to get and place the pixel*/
			ulPlanarPos = ulCurMbLumaOffset + (ulVertIdx * fi_ulFrameWidth) + (ulHorzIdx);
			ulMbTilePos = ulHorzIdx + ulVertIdx * cYUV_MB_WIDTH;

			fio_pabyDst[ulPlanarPos + m_ulYOffset] = fi_pabySrc[cINDEX_Y  + ulMbTilePos];
		}

	}
	/*Get the chroma part of the macrobloc*/
	for( ulVertIdx = 0;  ulVertIdx < cYUV_BLOCK_HEIGHT ; ulVertIdx++ )
	{
		for(ulHorzIdx = 0;  ulHorzIdx < cYUV_BLOCK_WIDTH ; ulHorzIdx++)
		{
			/*Get the position where to get and place the pixel*/
			ulPlanarPos = ulCurMbChromaOffset + ( ulVertIdx * fi_ulFrameWidth >> 1 ) + (ulHorzIdx);
			ulMbTilePos = ulHorzIdx + (ulVertIdx * cYUV_BLOCK_WIDTH);

			fio_pabyDst[ulPlanarPos + m_ulCbOffset ] = fi_pabySrc[cINDEX_Cb + ulMbTilePos];
			fio_pabyDst[ulPlanarPos + m_ulCrOffset ] = fi_pabySrc[cINDEX_Cr + ulMbTilePos];
		}

	}
}
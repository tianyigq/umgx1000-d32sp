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

$Revision: 40758 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/

#include "../_include/_MediaStreamEngine.h"
#include "../_include/_MediaStreamFileParserRgb.h"
#include "../porting/MediaOs.h"

using namespace Octasic::Media;


/********************************  DEFINES  **********************************/

/*###########################################################################*\
                               RGB FILE PARSING
\*###########################################################################*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       
*                   
*   Description:    
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMsoFileParserRgb::CMsoFileParserRgb(   CFileIoBuffer * f_pFileIo,
                                        tOCT_UINT32 fi_ulRate2x,
                                        tOCT_UINT32 fi_ulHeigh, 
                                        tOCT_UINT32 fi_ulWidth )
: CMsoFileParser(f_pFileIo)
{ 
    /*Initialise variable*/
    m_eMediaType                = eMEDIA_TYPE_VIDEO;
    m_VideoConfig.ulPayloadType = cOCTVOCNET_PKT_D_TYPE_ENUM_RAW_RGB;
    m_VideoConfig.ulStreamId	= 0;
    m_VideoConfig.ulRate		= fi_ulRate2x >> 1;
	m_ulImageSize = m_ulWidth*m_ulHeight*3;
	m_ulHeight	  = fi_ulHeigh;
    m_ulWidth	  = fi_ulWidth;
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
tOCT_UINT32 CMsoFileParserRgb::GetChunkSizeAndType(tMEDIA_TYPE * f_peMediaType) 
{
    *f_peMediaType =  m_eMediaType;

	mMEDIA_DEBUG_ASSERT( m_ulDataLeftToProcess >= m_ulImageDataLeftToProcess );

    if( m_ulDataLeftToProcess )
    {
		/* If you have finish to process your image, get the size of a new one*/
        if( m_ulImageDataLeftToProcess == 0 )
        {
            mMEDIA_DEBUG_ASSERT( m_ulDataLeftToProcess >= m_ulImageSize );
            /* Process next image*/
            m_ulImageDataLeftToProcess = m_ulImageSize;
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
tOCT_UINT32 CMsoFileParserRgb::GetFileChunk(tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor)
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
void CMsoFileParserRgb::FreeFileChunk( tOCT_UINT32 f_ulNbBytes )
{
    m_poFileIoBuffer->UpdateReadPtr( f_ulNbBytes );
    m_ulDataLeftToProcess       -= f_ulNbBytes;
    m_ulImageDataLeftToProcess  -= f_ulNbBytes;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ParseHeader
*                   
*   Description:    Parse the Riff header (Wav and AVI)
*
*   Return:         return the resulting error code of the header parsing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParserRgb::ParseHeader(void)
{
    m_ulImageSize              = m_ulWidth*m_ulHeight*3;
    m_ulDataLeftToProcess      = m_poFileIoBuffer->GetFileSize();
    m_ulImageDataLeftToProcess = m_ulImageSize;

	if( m_ulImageSize == 0 )
		return cOCTMEDIA_FSE_RC_PLAYER_RGB_INVALID_SIZE;
    
    /*If there is not enought data to do full all full frame, the video must be
      bad or not the good type, so we return an error*/
    if( m_ulDataLeftToProcess % ( m_ulImageSize ) )
        return cOCTMEDIA_FSE_RC_PLAYER_RGB_INCOMPLETE_FRAME;
    
    //No header to parser... 
	return cOCTMEDIA_FSE_RC_OK;
}

/*###########################################################################*\
                               RGB FILE GENERATION
\*###########################################################################*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       WriteHeader    
*                   
*   Description:    Not Supported
*
*   Return:         ERROR
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParserRgb::WriteHeader( CMediaStreamRemote *   f_aRemote,  
                                             tOCT_UINT32            f_ulNbRemote, 
                                             tOCT_BOOL32            f_fUpdateSize )
{
	
	mOCTMEDIA_UNREFERENCED_PARAMETER(f_aRemote);
	mOCTMEDIA_UNREFERENCED_PARAMETER(f_ulNbRemote);
	mOCTMEDIA_UNREFERENCED_PARAMETER(f_fUpdateSize);
    mMEDIA_DEBUG_ASSERT( 0 ); //Not supported
    return ((tOCT_UINT32)~cOCTMEDIA_FSE_RC_OK);
}



/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       WriteFileChunk    
*                   
*   Description:    Not Supported
*
*   Return:        The number of bytes written  
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParserRgb::WriteFileChunk ( tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor,
                                                 tMEDIA_TYPE               f_eTrackType,
                                                 tOCT_BOOL32               f_fChunkStart,
                                                 tOCT_BOOL32               f_fChunkEnd   )
{
	
	mOCTMEDIA_UNREFERENCED_PARAMETER(f_eTrackType);
	mOCTMEDIA_UNREFERENCED_PARAMETER(f_fChunkStart);
	mOCTMEDIA_UNREFERENCED_PARAMETER(f_fChunkEnd);
    mMEDIA_DEBUG_ASSERT( 0 ); //Not supported
    return f_pMemDescriptor->ulSize;
}

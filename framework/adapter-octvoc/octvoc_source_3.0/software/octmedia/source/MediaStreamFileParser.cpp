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
#include "../_include/_MediaStreamFileParser.h"
#include "../porting/MediaOs.h"

using namespace Octasic::Media;

tOCT_UINT32 g_ulNbOpenParser = 0;

/********************************  DEFINES  **********************************/



/*---------------------------------------------------------------------------*\
                                CMsoFileParser
\*---------------------------------------------------------------------------*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       Constructor
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMsoFileParser::CMsoFileParser( CFileIoBuffer * f_pFileIo  ) :
    m_poFileIoBuffer(f_pFileIo),
    m_eMediaType(eMEDIA_TYPE_NONE),
    m_ulDataLeftToProcess(0),
    m_ulLastReadSize(0),
    m_ulAudioLength(0),
    m_ulNbFrames(0)
{
    memset((void *)&m_AudioConfig, 0, sizeof(m_AudioConfig));
    memset((void *)&m_VideoConfig, 0, sizeof(m_VideoConfig));
    
  	m_AudioConfig.ulStreamId	   = 0xFFFFFFFF;
	m_AudioConfig.ulRate           = cMEDIA_STREAM_AUDIO_CLOCK_FREQUENCY;
	m_AudioConfig.ulClockFrequency = cMEDIA_STREAM_AUDIO_CLOCK_FREQUENCY;
    m_AudioConfig.ulSampleSize     = 1;
    m_AudioConfig.ulPayloadType    = cOCTMEDIA_INVALID_PAYLOAD_TYPE;

    m_VideoConfig.ulStreamId        = 0xFFFFFFFF;
	m_VideoConfig.ulRate            = 15;
	m_VideoConfig.ulClockFrequency  = cMEDIA_STREAM_VIDEO_CLOCK_FREQUENCY;
    m_VideoConfig.ulSampleSize      = 0;
    m_VideoConfig.ulPayloadType     = cOCTMEDIA_INVALID_PAYLOAD_TYPE;

    g_ulNbOpenParser++;

}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       Destructor
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMsoFileParser::~CMsoFileParser(void)
{
    g_ulNbOpenParser--;
    return;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       SetDataType
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMsoFileParser::SetDataType(   tOCT_UINT32 f_ulPayloadType,
                                    tMEDIA_TYPE f_eDataType  )
{
    tMEDIA_STREAMER_CONFIG * pStreamerCfg = NULL;
    if( f_eDataType == eMEDIA_TYPE_VIDEO )
    {
         pStreamerCfg = &m_VideoConfig;
    } else {
         pStreamerCfg = &m_AudioConfig;
    }

    if( pStreamerCfg->ulPayloadType == cOCTMEDIA_INVALID_PAYLOAD_TYPE )
    {
        pStreamerCfg->ulPayloadType = f_ulPayloadType;
    }

    mMEDIA_DEBUG_ASSERT( pStreamerCfg->ulPayloadType == f_ulPayloadType );
}

/*---------------------------------------------------------------------------*\
                                CMsoFileParserRaw
\*---------------------------------------------------------------------------*/

/*-------------------------------------------------------------------------------------
	            READ INTERFACE
-------------------------------------------------------------------------------------*/
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMsoFileParserRaw::CMsoFileParserRaw(CFileIoBuffer  *   f_pFileIo,
									 tOCT_UINT32		f_ulPayloadType )
: CMsoFileParser(f_pFileIo)
{  
    m_eMediaType                = eMEDIA_TYPE_AUDIO;
    m_AudioConfig.ulPayloadType = f_ulPayloadType;
    m_AudioConfig.ulStreamId	= 0;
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
tOCT_UINT32 CMsoFileParserRaw::ParseHeader( void )
{ 
    m_ulDataLeftToProcess = m_poFileIoBuffer->GetFileSize();
    return 0; 

} 
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:        GetChunkSizeAndType
*                   
*   Description:    
*
*   Return:         Return the size of the next chunk to be process    
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParserRaw::GetChunkSizeAndType(tMEDIA_TYPE * f_peMediaType) 
{
    *f_peMediaType =  m_eMediaType;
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
tOCT_UINT32 CMsoFileParserRaw::GetFileChunk(tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor)
{
    /* Retrieve a memory descriptor from circular buffer */ 
    tOCT_UINT32 ulResult = m_poFileIoBuffer->GetDataSegmentDescriptor(f_pMemDescriptor, m_ulDataLeftToProcess);
   
    if(cOCTMEDIA_FSE_RC_BUFFER_NO_DATA == ulResult)
    {
        /* No data in file Io buffer */
        mMEDIA_DEBUG_ASSERT(0 == f_pMemDescriptor->ulSize);
        return FALSE;
    }

    /* If the memory descriptor returned by circular buffer is bigger then the data to process,
       reduce the size of the descriptor to return only the data chunk to be proceessed */
    if(f_pMemDescriptor->ulSize > m_ulDataLeftToProcess)
	{
        f_pMemDescriptor->ulSize = m_ulDataLeftToProcess;
	}

    if(0                        == m_ulDataLeftToProcess ||
	   f_pMemDescriptor->ulSize == m_ulDataLeftToProcess)
	{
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
void CMsoFileParserRaw::FreeFileChunk( tOCT_UINT32 f_ulNbBytes )
{
    m_poFileIoBuffer->UpdateReadPtr( f_ulNbBytes );
    m_ulDataLeftToProcess -= f_ulNbBytes;
}

/*-------------------------------------------------------------------------------------
	            WRITE INTERFACE
-------------------------------------------------------------------------------------*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:        WriteHeader
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParserRaw::WriteHeader(  CMediaStreamRemote *   f_aRemote,  
                                             tOCT_UINT32            f_ulNbRemote,
                                             tOCT_BOOL32            f_fUpdateSize )
{ 
	mOCTMEDIA_UNREFERENCED_PARAMETER(f_aRemote);
	mOCTMEDIA_UNREFERENCED_PARAMETER(f_ulNbRemote);
	mOCTMEDIA_UNREFERENCED_PARAMETER(f_fUpdateSize);
    return 0; 
} 

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:        WriteFileChunk
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParserRaw::WriteFileChunk( tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor,
                                               tMEDIA_TYPE               f_eMediaType,
                                               tOCT_BOOL32               f_fChunkStart,
                                               tOCT_BOOL32               f_fChunkEnd   )
{
	mOCTMEDIA_UNREFERENCED_PARAMETER(f_eMediaType);
	mOCTMEDIA_UNREFERENCED_PARAMETER(f_fChunkStart);
	mOCTMEDIA_UNREFERENCED_PARAMETER(f_fChunkEnd);
    return m_poFileIoBuffer->WriteAndCommit( f_pMemDescriptor->pbyBuffer , f_pMemDescriptor->ulSize );
}

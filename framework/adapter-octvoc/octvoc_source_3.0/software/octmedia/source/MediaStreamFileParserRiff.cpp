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
#include "../_include/_MediaStreamFileParserRiff.h"
#include "../_include/_MediaStreamH264CommonDefine.h"
#include "../porting/MediaOs.h"

using namespace Octasic::Media;


/********************************  DEFINES  **********************************/

#ifndef OCT_OPT_REMOVE_INTERNAL_COMMENTS

/* This debugging tools is remove in the client version */

//#define cOCT_PLAYREC_DEBUG

#ifdef cOCT_PLAYREC_DEBUG
#define cOCT_PLAYREC_LOG_DEBUG
#endif /* cOCT_PLAYREC_DEBUG */

#ifdef cOCT_PLAYREC_LOG_DEBUG
tOCT_UINT32 ulIndex = 0;
#define mOCT_DEBUG_LOG_RESET_INDEX 							ulIndex = 0
#define mOCT_DEBUG_LOG_INCREASE_INDEX 						ulIndex++
#define mOCT_DEBUG_LOG_DECREASE_INDEX 						ulIndex--
#define mOCT_DEBUG_LOG_4CCTAG( __fccTag, __Size )			OctAviPrintTag( __fccTag, __Size, ulIndex )
#define mOCT_DEBUG_LOG_LIST_TAG( __List, __fccTag, __Size )	OctAviPrintListTag( __List,__fccTag, __Size, ulIndex )
#define mOCT_DEBUG_LOG_MSG1( _arg, __data )					printf( _arg, __data )
#define mOCT_DEBUG_LOG_MSG2( _arg, __data, __data2 )		printf( _arg, __data, __data2 )
#define	mOCT_DEBUG_LOG( __Debug )							__Debug

#else  /* !cOCT_PLAYREC_LOG_DEBUG */
#define mOCT_DEBUG_LOG_RESET_INDEX 			    			
#define mOCT_DEBUG_LOG_INCREASE_INDEX 		          		
#define mOCT_DEBUG_LOG_DECREASE_INDEX 		        		
#define mOCT_DEBUG_LOG_4CCTAG( __fccTag, __Size ) 			
#define mOCT_DEBUG_LOG_LIST_TAG( __List, __fccTag, __Size ) 
#define mOCT_DEBUG_LOG_MSG1( _arg, __data )                 
#define mOCT_DEBUG_LOG_MSG2( _arg, __data, __data2 )        
#define	mOCT_DEBUG_LOG( _arg )

#endif /* cOCT_PLAYREC_LOG_DEBUG */
#endif /* OCT_OPT_REMOVE_INTERNAL_COMMENTS */

#ifdef OCT_OPT_REMOVE_INTERNAL_COMMENTS

#define mOCT_DEBUG_LOG_RESET_INDEX 			    			
#define mOCT_DEBUG_LOG_INCREASE_INDEX 		          		
#define mOCT_DEBUG_LOG_DECREASE_INDEX 		        		
#define mOCT_DEBUG_LOG_4CCTAG( __fccTag, __Size ) 			
#define mOCT_DEBUG_LOG_LIST_TAG( __List, __fccTag, __Size ) 
#define mOCT_DEBUG_LOG_MSG1( _arg, __data )                 
#define mOCT_DEBUG_LOG_MSG2( _arg, __data, __data2 )        
#define	mOCT_DEBUG_LOG( _arg )

#endif /* OCT_OPT_REMOVE_INTERNAL_COMMENTS */

/*****************************  LOCAL FUNCTIONS	 *****************************/

#ifndef OCT_OPT_REMOVE_INTERNAL_COMMENTS
#ifdef cOCT_PLAYREC_DEBUG
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
	Function: OctAviPrintTag
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 OctAviPrintTag( tOCT_AVI_FCC f_ulFcc, tOCT_UINT32 f_ulSize, tOCT_UINT32 f_ulIndex )
{
	tOCT_UINT8 achFCC[5] = "XXXX";
	tOCT_UINT32	i;
	memcpy( achFCC, (tOCT_INT8*)&f_ulFcc, 4 );
	
	for( i=0; i<4; i++ )
		printf( "0x%02X,", achFCC[i] );

	for( i=0; i< f_ulIndex ; i++ )
		printf( "\t" );
	
	for( i=0; i<4; i++ )
	{
		if( achFCC[i] < 20 )
			printf( "." );
		else
			printf( "%c", achFCC[i] );
	}
	return printf( ": size=0x%08X\n", f_ulSize );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
	Function: OctAviPrintTag
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 OctAviPrintListTag(tOCT_AVI_FCC f_ulListTag, tOCT_AVI_FCC f_ulFcc, tOCT_UINT32 f_ulSize, tOCT_UINT32 f_ulIndexing )
{
	tOCT_UINT8 achFCC[5] = "XXXX";
	tOCT_UINT32	i;
	
	memcpy( achFCC, (tOCT_INT8*)&f_ulListTag, 4 );
	for( i=0; i<4; i++ )
		printf( "0x%02X,", achFCC[i] );

	for( i=0; i< f_ulIndexing ; i++ )
		printf( "\t" );


	for( i=0; i<4; i++ )
	{
		if( achFCC[i] < 20 )
			printf( "." );
		else
			printf( "%c", achFCC[i] );
	}

	printf( ": size=0x%08X", f_ulSize );
	printf( " ---> ", f_ulSize );

	memcpy( achFCC, (tOCT_INT8*)&f_ulFcc, 4 );
	for( i=0; i<4; i++ )
	{
		if( achFCC[i] < 20 )
			printf( "." );
		else
			printf( "%c", achFCC[i] );
	}
	printf( " <---\n", f_ulSize );
	return 0;
}
#endif /* cOCT_PLAYREC_DEBUG */
#endif /* OCT_OPT_REMOVE_INTERNAL_COMMENTS */

/*###########################################################################*\
                               RIFF FILE PARSING
\*###########################################################################*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMsoFileParserRiff::CMsoFileParserRiff(CFileIoBuffer * f_pFileIo) : 
    CMsoFileParser(f_pFileIo),
    m_pbyChunkStartPtr(NULL),
    m_ulChunkSize(0),
    m_bIndexIsPresent(0),
    m_ulAviMoviOffset(0),
    m_ulAviIdx1Offset(0),
    m_ulAviEndFileOffset(0)
{ 
    m_AudioConfig.ulStreamId        = 0;
    m_VideoConfig.ulStreamId        = 0;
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
tOCT_UINT32 CMsoFileParserRiff::GetChunkSizeAndType(tMEDIA_TYPE * f_peMediaType) 
{
    tOCT_SEGMENT_DESCRIPTOR   MemDescriptor;
    tOCT_UINT8                abyAviChunkHeader[8];
    tOCT_UINT32               ulNbByteRead         = 0;
    tOCT_UINT8              * pbyAviParsePtr       = NULL;
	tOCT_UINT32               ulTotalBytesLeftInFile = 0;

    if(0 != m_ulDataLeftToProcess)
    {   
        /* If a RIFF chunk header is being process
         * just skip this operation and return the previously read information
         */
        *f_peMediaType = m_eMediaType;
        return m_ulDataLeftToProcess; 
    }

    mMEDIA_DEBUG_ASSERT( m_ulDataLeftToProcess == 0 );

    /* Read the avi chunk Header */
    m_poFileIoBuffer->GetDataSegmentDescriptor( &MemDescriptor, 8 );
	if(0 == MemDescriptor.ulSize)
	{
		ulTotalBytesLeftInFile = m_poFileIoBuffer->GetFilePosition() - m_poFileIoBuffer->GetFileSize();
		ulTotalBytesLeftInFile += m_poFileIoBuffer->GetLevelInBytes();

		/*Verify that there is enough data left to read a complet chunk header */
		if( ulTotalBytesLeftInFile < 8 )
		{			
			/* we go to the end of the file */
			m_poFileIoBuffer->UpdateReadPtr( ulTotalBytesLeftInFile );
			m_ulChunkSize = 0;
			m_eMediaType = eMEDIA_TYPE_NONE;
			*f_peMediaType = m_eMediaType;
			return 0;
		}

    	/* No data available */
		return 0;
	} 
	else if( MemDescriptor.ulSize > 8 )
	{
		MemDescriptor.ulSize = 8;
	} 

    
    /* Get the header into multiple access if it is incomplete */
    if( MemDescriptor.ulSize != 8 )
    {
        /* Buffer information prior to read information */
        memcpy(&abyAviChunkHeader[0], 
               MemDescriptor.pbyBuffer, 
               MemDescriptor.ulSize);

        ulNbByteRead += MemDescriptor.ulSize;

		/* Tell the FileIoBuffer that we are done with the data */
        m_poFileIoBuffer->UpdateReadPtr( MemDescriptor.ulSize );
            
        /* Get the second chunk 
         */
        m_poFileIoBuffer->GetDataSegmentDescriptor(&MemDescriptor, (8 - ulNbByteRead));
        if(MemDescriptor.ulSize > (8 - ulNbByteRead))
		{
			MemDescriptor.ulSize = 8 - ulNbByteRead;
		}

        memcpy(&abyAviChunkHeader[ulNbByteRead], 
               MemDescriptor.pbyBuffer, 
               MemDescriptor.ulSize );

        ulNbByteRead += MemDescriptor.ulSize;
        mMEDIA_DEBUG_ASSERT( MemDescriptor.ulSize != 0 );

        pbyAviParsePtr = &abyAviChunkHeader[0];

    }
	else
	{
        pbyAviParsePtr = MemDescriptor.pbyBuffer;
    }

    /* Read the AVI chunk header */
    tOCT_UINT32 ulFccTag;
    ulFccTag      = mOCT_AVI_READ_NEXT_TAG_STEP_TO_NEXT( pbyAviParsePtr );
    m_ulChunkSize = mOCT_AVI_READ_NEXT_U32_STEP_TO_NEXT( pbyAviParsePtr );   

	/* Tell the FileIoBuffer that we are done with the data */
    m_poFileIoBuffer->UpdateReadPtr( MemDescriptor.ulSize );
    
    mOCT_DEBUG_LOG_4CCTAG( ulFccTag, m_ulChunkSize );

    /* Parse tag and get media type */
	{
		m_eMediaType = eMEDIA_TYPE_NONE;

		if((ulFccTag & 0xFFFF0000) == mOCT_RIFF_TAG( 0, 0, 'd','c' ))
		{
			m_eMediaType = eMEDIA_TYPE_VIDEO;
		}
        else if( ulFccTag == mOCT_RIFF_TAG( 'd','a','t','a') ||
		    (ulFccTag & 0xFFFF0000) == mOCT_RIFF_TAG(  0 , 0 ,'w','b') )
		{
			m_eMediaType    = eMEDIA_TYPE_AUDIO;
		}
		else if( ulFccTag == mOCT_AVI_TAG_LIST || 
            ulFccTag == mOCT_AVI_TAG_IDX1 )
		{
			m_eMediaType = eMEDIA_TYPE_DATA; // Index information
		}
		else 
		{
			ulTotalBytesLeftInFile = m_poFileIoBuffer->GetFilePosition() - m_poFileIoBuffer->GetFileSize();
			ulTotalBytesLeftInFile += m_poFileIoBuffer->GetLevelInBytes();
			m_eMediaType = eMEDIA_TYPE_DATA;

			if( m_ulChunkSize > ulTotalBytesLeftInFile )
			{
				/*We just skip the rest of the file */
				m_ulChunkSize = ulTotalBytesLeftInFile;
			}
		}
	    
		*f_peMediaType = m_eMediaType;
	}

    /* Initialize context for chunk data read */    
    m_ulDataLeftToProcess = m_ulChunkSize;

    mMEDIA_DEBUG_ASSERT(eMEDIA_TYPE_NONE != *f_peMediaType);
	
    return m_ulChunkSize;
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
tOCT_UINT32 CMsoFileParserRiff::GetFileChunk(tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor)
{
    tOCT_UINT32 ulResult = m_poFileIoBuffer->GetDataSegmentDescriptor(f_pMemDescriptor, m_ulDataLeftToProcess);

    if(cOCTMEDIA_FSE_RC_BUFFER_NO_DATA == ulResult)
    {
        mMEDIA_DEBUG_ASSERT(0 == f_pMemDescriptor->ulSize);
        return FALSE;
    }

    if(f_pMemDescriptor->ulSize > m_ulDataLeftToProcess)
	{
        f_pMemDescriptor->ulSize = m_ulDataLeftToProcess;
	}

    if(0                        == m_ulDataLeftToProcess ||
	   f_pMemDescriptor->ulSize == m_ulDataLeftToProcess)
	{
        return  TRUE;
	}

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
void CMsoFileParserRiff::FreeFileChunk( tOCT_UINT32 f_ulNbBytes )
{
    tOCT_UINT32 ulNbByteToFree;
    
    ulNbByteToFree          = f_ulNbBytes;
    m_ulDataLeftToProcess  -= ulNbByteToFree;
   
    /* ChunkSize are Word align. We have to free  */
    if((m_ulDataLeftToProcess == 0) && (m_ulChunkSize % 2))
	{
        ulNbByteToFree++;
	}
  
    m_poFileIoBuffer->UpdateReadPtr(ulNbByteToFree);
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ParseHeader
*                   
*   Description:    Parse the Riff header (Wav and AVI)
*
*   Return:         return the resulting error code of the header parsing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParserRiff::ParseHeader(void)
{
   	tOCT_INT32				   ulRc                   = 0;
	tMEDIA_AVI_MAIN_HEADER	 * pAVIHeader			  = NULL;
	tMEDIA_AVI_STREAM_HEADER * apAVIStreamHeader[2]	  = { NULL , NULL };
	tMEDIA_AVI_AUDIO_FORMAT	 * pAVIAudioStream		  = NULL;
	tMEDIA_AVI_VIDEO_FORMAT	 * pAVIVideoStream		  = NULL;
	tMEDIA_WAVE_FMT_HEADER	 * pWaveInfo			  = NULL;
	
	tOCT_UINT8				 * pbyAviParsePtr		  = NULL;
	tOCT_UINT8				 * pbyAviEndFilePtr		  = NULL;
	tOCT_UINT8				 * pbyAviMoviPtr		  = NULL;
	
#ifdef cOCT_PLAYREC_LOG_DEBUG	
	tOCT_UINT8				 * apbyListExpectedEnd[4] = { NULL, NULL, NULL, NULL };
#endif /* cOCT_PLAYREC_LOG_DEBUG */
	
	tOCT_UINT32				   ulNbStream	          = 0;
	tOCT_UINT32				   ulStreamIndex	      = (tOCT_UINT32)-1;
	tOCT_UINT32				   ulAviSreamTypeTag   	  = mOCT_AVI_TAG_NONE;
	tOCT_UINT32				   ulExpectNextAviFccTag  = mOCT_AVI_TAG_RIFF;
	
	tOCT_UINT32				   ulFccTag;
	tOCT_UINT32				   ulFileSize;
	tOCT_UINT32				   ulChunkSize;
	tOCT_UINT32				   ulListSize = 0;
	tOCT_UINT32				   ulVideoIdx;
	tOCT_UINT32				   ulAudioIdx;

    tOCT_SEGMENT_DESCRIPTOR    MemDescriptor;

    m_poFileIoBuffer->GetDataSegmentDescriptor(&MemDescriptor);
	
	ulVideoIdx = ulAudioIdx = ((tOCT_UINT32)-1);

	if(NULL == MemDescriptor.pbyBuffer)
	{
		return cOCTMEDIA_FSE_RC_PLAYER_AVI_INTERNAL_ERROR;
	}
	
	pbyAviParsePtr = MemDescriptor.pbyBuffer;
	
	mOCT_DEBUG_LOG_RESET_INDEX;

	while(NULL == pbyAviMoviPtr)
	{
		mOCT_DEBUG_LOG( tOCT_AVI_FCC ulListTypeTag ); 

		ulFccTag	= mOCT_AVI_READ_NEXT_TAG_STEP_TO_NEXT( pbyAviParsePtr );
		ulChunkSize	= mOCT_AVI_READ_NEXT_U32( pbyAviParsePtr );

		if((ulExpectNextAviFccTag != ulFccTag         ) && 
		   (ulExpectNextAviFccTag != mOCT_AVI_TAG_NONE))
		{
			return cOCTMEDIA_FSE_RC_PLAYER_RIFF_SYNTAX_NOT_SUPPORTED;
		}

		ulExpectNextAviFccTag = mOCT_AVI_TAG_NONE;

		switch(ulFccTag)
		{
			case mOCT_AVI_TAG_RIFF:
				{
					ulFileSize	=	mOCT_AVI_READ_NEXT_TAG_STEP_TO_NEXT(pbyAviParsePtr);
					if( m_poFileIoBuffer->GetFileSize() != ulFileSize + 8)
						return cOCTMEDIA_FSE_RC_PLAYER_AVI_SYNTAX_INCORRECT;
					
					pbyAviEndFilePtr = &MemDescriptor.pbyBuffer[m_poFileIoBuffer->GetFileSize()];
				}
				break;

			case mOCT_AVI_TAG_LIST:
				{
					ulListSize	  = mOCT_AVI_READ_NEXT_TAG_STEP_TO_NEXT(pbyAviParsePtr);

#ifdef cOCT_PLAYREC_LOG_DEBUG
					ulListTypeTag = mOCT_AVI_READ_NEXT_TAG(pbyAviParsePtr);
					{
						/* Expected End of this actual list */
						tOCT_UINT8 * byLastListExpectedEnd;
						tOCT_UINT8 * byActualListExpectedEnd = pbyAviParsePtr + ulListSize + 8;

						if(ulIndex)
						{
							byLastListExpectedEnd = apbyListExpectedEnd[ulIndex -1];
						}
						else
						{
							byLastListExpectedEnd = NULL;
						}
						
						/* We know that another list is now terminated */
						while(ulIndex)
						{
							if( pbyAviParsePtr >= byLastListExpectedEnd )
							{
								apbyListExpectedEnd[ulIndex] = NULL;

								ulIndex--;
								
								byLastListExpectedEnd = apbyListExpectedEnd[ulIndex -1];
							}
							else
							{
								break;
							}
						}

						apbyListExpectedEnd[ulIndex] = byActualListExpectedEnd;
						
						ulIndex++;
					}
					mOCT_DEBUG_LOG_LIST_TAG( mOCT_AVI_TAG_LIST, ulListTypeTag, ulListSize );
#endif /* cOCT_PLAYREC_LOG_DEBUG */
					
				}
				break;

			case mOCT_AVI_TAG_HDRL:
				{
					if(pAVIHeader)
					{
						return cOCTMEDIA_FSE_RC_PLAYER_AVI_SYNTAX_INCORRECT;			// This tag should only be ounce
					}

					pAVIHeader = (tMEDIA_AVI_MAIN_HEADER *)pbyAviParsePtr;

					mOCT_AVI_SEEK_FWD( pbyAviParsePtr, sizeof(tMEDIA_AVI_MAIN_HEADER) );
					
					ulChunkSize = 0;
				}
				break;

			case mOCT_AVI_TAG_WAVE:	
				ulExpectNextAviFccTag = mOCT_AVI_TAG_FMT;
			case mOCT_AVI_TAG_AVIH:
			case mOCT_AVI_TAG_AVI:	
				ulChunkSize = 0;
				break;

			case mOCT_AVI_TAG_STRH:
				{
					ulNbStream++;
					ulExpectNextAviFccTag = mOCT_AVI_TAG_STRF;
				}
				break;

			case mOCT_AVI_TAG_STRL:
				{
					ulStreamIndex++;

					if(apAVIStreamHeader[ulStreamIndex])
					{
						return cOCTMEDIA_FSE_RC_PLAYER_AVI_SYNTAX_INCORRECT;
					}

					apAVIStreamHeader[ulStreamIndex] = (tMEDIA_AVI_STREAM_HEADER *)pbyAviParsePtr;
					
					if((apAVIStreamHeader[ulStreamIndex]->ulStructSize + 8) != sizeof(tMEDIA_AVI_STREAM_HEADER))
					{
						return cOCTMEDIA_FSE_RC_PLAYER_AVI_SYNTAX_INCORRECT;
					}

					mOCT_AVI_SEEK_FWD(pbyAviParsePtr, sizeof(tMEDIA_AVI_STREAM_HEADER));
					
					ulChunkSize = 0;
				}
				break;

			case mOCT_AVI_TAG_STRF:
				{
					ulChunkSize = mOCT_AVI_READ_NEXT_TAG_STEP_TO_NEXT( pbyAviParsePtr );

					mOCT_DEBUG_LOG_4CCTAG(apAVIStreamHeader[ulStreamIndex]->achType,    -1);
					mOCT_DEBUG_LOG_4CCTAG(apAVIStreamHeader[ulStreamIndex]->achHandler, -1);
					
					ulAviSreamTypeTag = apAVIStreamHeader[ulStreamIndex]->achType;
					
					switch(ulAviSreamTypeTag)
					{
						case mOCT_AVI_TAG_STR_TYPE_VIDEO:
							pAVIVideoStream = (tMEDIA_AVI_VIDEO_FORMAT*)pbyAviParsePtr;
							break;

						case mOCT_AVI_TAG_STR_TYPE_AUDIO:
							pAVIAudioStream = (tMEDIA_AVI_AUDIO_FORMAT*)pbyAviParsePtr;
							break;

						case mOCT_AVI_TAG_STR_TYPE_DATA:
						default:
							return cOCTMEDIA_FSE_RC_PLAYER_AVI_SYNTAX_NOT_SUPPORTED;
					}

					mOCT_AVI_SEEK_FWD( pbyAviParsePtr, ulChunkSize );
				}
				break;

			case mOCT_AVI_TAG_FMT:
				{
					pWaveInfo = (tMEDIA_WAVE_FMT_HEADER*)pbyAviParsePtr;
					
                    mOCT_AVI_SEEK_FWD(pbyAviParsePtr, (pWaveInfo->ulStructSize + 4));

                    if( pWaveInfo->usAudioFormat == mOCT_AVI_TAG_FORMAT_ALAW  ||
                        pWaveInfo->usAudioFormat == mOCT_AVI_TAG_FORMAT_MULAW )
                        break;

					if(pWaveInfo->usExtraParamSize)
					{
						return cOCTMEDIA_FSE_RC_PLAYER_WAVE_SYNTAX_NOT_SUPPORTED; 
					}


				}
				break;

			case mOCT_AVI_TAG_ISFT:			
			case mOCT_AVI_TAG_VPRP:
			case mOCT_AVI_TAG_JUNK:
			case mOCT_AVI_TAG_FACT:
				{
					/* Skip unused data in header */
					ulChunkSize = mOCT_AVI_READ_NEXT_TAG_STEP_TO_NEXT(pbyAviParsePtr);

					mOCT_AVI_SEEK_FWD(pbyAviParsePtr, ulChunkSize);
				}
				break;

			case mOCT_AVI_TAG_INFO:
				{
					ulChunkSize = 0;
				}
				break;

			case mOCT_AVI_TAG_DATA:
				ulListSize = ulChunkSize + 8;
			case mOCT_AVI_TAG_MOVI:
				{
					pbyAviMoviPtr = (tOCT_UINT8*)(((tOCT_AVI_FCC*)pbyAviParsePtr) - 1);

					/* Verify is Index is present */
					if((pbyAviMoviPtr + ulListSize) > pbyAviEndFilePtr)
					{
						m_bIndexIsPresent = cOCT_FALSE;
						break;
					}
					
					ulFccTag          = mOCT_AVI_TAG_NONE;
					m_bIndexIsPresent = cOCT_TRUE;
				}
				break;

			case mOCT_AVI_TAG_IDX1:			
				return cOCTMEDIA_FSE_RC_PLAYER_AVI_SYNTAX_INCORRECT;	// This tag should only be at the end ( after the movi tag )

			default:
				break;

		} /* END switch(ulFccTag) */
		
		if(mOCT_AVI_TAG_LIST != ulFccTag)
		{
			mOCT_DEBUG_LOG_4CCTAG(ulFccTag, ulChunkSize);
		}

		if(ulNbStream > 2)
		{
			return cOCTMEDIA_FSE_RC_PLAYER_AVI_SYNTAX_NOT_SUPPORTED;	// We do not support more then 2 streams for now 
		}

		if((pbyAviParsePtr + 1) >= pbyAviEndFilePtr)
		{
			return cOCTMEDIA_FSE_RC_PLAYER_AVI_INTERNAL_ERROR;		// Ptr corruption
		}

	} /* END while(NULL == pbyAviMoviPtr) */

	m_ulAviMoviOffset	 = (tOCT_UINT32)(pbyAviMoviPtr    - MemDescriptor.pbyBuffer);
	m_ulAviEndFileOffset = (tOCT_UINT32)(pbyAviEndFilePtr - MemDescriptor.pbyBuffer);

 	if(pWaveInfo)
	{
		m_AudioConfig.ulSampleSize	   = pWaveInfo->usBitsPerSample/8;
		m_AudioConfig.ulRate           = pWaveInfo->ulSampleRate;
		m_AudioConfig.ulClockFrequency = pWaveInfo->ulSampleRate;
        m_AudioConfig.ulPayloadType    = pWaveInfo->usAudioFormat;
	}

	if(apAVIStreamHeader[0] && apAVIStreamHeader[1])
	{
        /*Support of 1 audio and 1 video*/
		if((apAVIStreamHeader[0]->achType == mOCT_AVI_TAG_STR_TYPE_VIDEO) &&
		   (apAVIStreamHeader[1]->achType == mOCT_AVI_TAG_STR_TYPE_AUDIO))
		{
			ulVideoIdx = 0;
			ulAudioIdx = 1;
		}
		else if((apAVIStreamHeader[1]->achType == mOCT_AVI_TAG_STR_TYPE_VIDEO) &&
				(apAVIStreamHeader[0]->achType == mOCT_AVI_TAG_STR_TYPE_AUDIO))
		{
			ulVideoIdx = 0;
			ulAudioIdx = 1;
		}
		else
		{
			return cOCTMEDIA_FSE_RC_PLAYER_AVI_SYNTAX_NOT_SUPPORTED;
		}

		/* Video */
		if(apAVIStreamHeader[ulVideoIdx])
		{
			m_VideoConfig.ulStreamId	   = ulVideoIdx;
			m_VideoConfig.ulRate           = apAVIStreamHeader[ulVideoIdx]->ulRate/apAVIStreamHeader[ulVideoIdx]->ulScale; 
            m_VideoConfig.ulSampleSize     = apAVIStreamHeader[ulVideoIdx]->ulSampleSize; 
            m_VideoConfig.ulClockFrequency = cMEDIA_STREAM_VIDEO_CLOCK_FREQUENCY; 

			if( pAVIVideoStream )
            {
                m_VideoConfig.ulPayloadType    = pAVIVideoStream->ulCompression;
            }
            else 
			{
                m_VideoConfig.ulPayloadType    = apAVIStreamHeader[ulVideoIdx]->achHandler;
			}


            mMEDIA_DEBUG_ASSERT(  apAVIStreamHeader[ulVideoIdx]->ulInitialFrames == 0 );
		}
		else
		{
			m_VideoConfig.ulStreamId	   = (tOCT_UINT32)-1;
			m_VideoConfig.ulRate           = 0;
            m_VideoConfig.ulClockFrequency = cMEDIA_STREAM_VIDEO_CLOCK_FREQUENCY;
            m_VideoConfig.ulSampleSize     = 0;
		}

		/* Audio */
		if(apAVIStreamHeader[ulAudioIdx])
		{
			m_AudioConfig.ulStreamId	   = ulAudioIdx;
			m_AudioConfig.ulRate           = apAVIStreamHeader[ulAudioIdx]->ulRate/apAVIStreamHeader[ulAudioIdx]->ulScale;
			m_AudioConfig.ulClockFrequency = pAVIAudioStream->ulSamplesPerSec;
            m_AudioConfig.ulSampleSize     = pAVIAudioStream->usBitsPerSample >> 3;
            m_AudioConfig.ulPayloadType    = pAVIAudioStream->usFormatTag; 

            mMEDIA_DEBUG_ASSERT(  m_AudioConfig.ulSampleSize != 0 );
            mMEDIA_DEBUG_ASSERT(  apAVIStreamHeader[ulAudioIdx]->ulInitialFrames == 0 );
		}
		else
		{
			m_AudioConfig.ulStreamId	   = (tOCT_UINT32)-1;
			m_AudioConfig.ulRate           = 0;
			m_AudioConfig.ulClockFrequency = cMEDIA_STREAM_AUDIO_CLOCK_FREQUENCY;
            m_AudioConfig.ulSampleSize     = 1;
		}
	} 
	else
	{

		if(apAVIStreamHeader[0]) 
		{
			m_AudioConfig.ulStreamId = (tOCT_UINT32)-1;
			m_VideoConfig.ulStreamId = (tOCT_UINT32)-1;

			if(mOCT_AVI_TAG_STR_TYPE_VIDEO == apAVIStreamHeader[0]->achType)
			{
				ulVideoIdx                     = 0;
				m_VideoConfig.ulStreamId	   = 0;
				m_VideoConfig.ulRate           = apAVIStreamHeader[0]->ulRate/apAVIStreamHeader[0]->ulScale; 
                m_VideoConfig.ulSampleSize     = apAVIStreamHeader[0]->ulSampleSize; 
                m_VideoConfig.ulClockFrequency = cMEDIA_STREAM_VIDEO_CLOCK_FREQUENCY; 

				if( pAVIVideoStream )
                {
                    m_VideoConfig.ulPayloadType    = pAVIVideoStream->ulCompression;
                }
                else 
				{
                    m_VideoConfig.ulPayloadType    = apAVIStreamHeader[0]->achHandler;
				}

			}

			if(mOCT_AVI_TAG_STR_TYPE_AUDIO == apAVIStreamHeader[0]->achType)
			{
                mMEDIA_DEBUG_ASSERT( pAVIAudioStream != 0 );
				m_AudioConfig.ulStreamId	   = 0;
				m_AudioConfig.ulRate           = apAVIStreamHeader[0]->ulRate/apAVIStreamHeader[0]->ulScale;
				m_AudioConfig.ulClockFrequency = pAVIAudioStream->ulSamplesPerSec;
                m_AudioConfig.ulSampleSize     = pAVIAudioStream->usBitsPerSample >> 3;

                if( pAVIAudioStream )
                {
                    m_AudioConfig.ulPayloadType    = pAVIAudioStream->usFormatTag;
                }
                else 
				{
                    m_AudioConfig.ulPayloadType    = apAVIStreamHeader[0]->achHandler;
				}

			}
		}
	}

    if( pWaveInfo )
        m_poFileIoBuffer->UpdateReadPtr( m_ulAviMoviOffset );
    else 
        m_poFileIoBuffer->UpdateReadPtr( m_ulAviMoviOffset + sizeof( tOCT_AVI_FCC ) );

    /* Convert AVI Data type into vocallo payload type */
    switch( m_AudioConfig.ulPayloadType )
    {
        case mOCT_AVI_TAG_FORMAT_MULAW:
            m_AudioConfig.ulPayloadType = cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_U_LAW;
			break;
        case mOCT_AVI_TAG_FORMAT_ALAW:
            m_AudioConfig.ulPayloadType = cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW;
			break;
        case -1:
            break;
        default:
            mMEDIA_DEBUG_ASSERT(0);
            m_AudioConfig.ulPayloadType = cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW;
            
    }

    /* Convert AVI Data type into vocallo payload type */
    switch( m_VideoConfig.ulPayloadType )
    {
    case mOCT_AVI_TAG_FORMAT_D263:
    case mOCT_AVI_TAG_FORMAT_H263:	
    case mOCT_AVI_TAG_FORMAT_i263:	
    case mOCT_AVI_TAG_FORMAT_M263:	
    case mOCT_AVI_TAG_FORMAT_VDOW_263:
    case mOCT_AVI_TAG_FORMAT_VIVO_263:
    case mOCT_AVI_TAG_FORMAT_x263:
        m_VideoConfig.ulPayloadType = cOCTVOCNET_PKT_D_TYPE_ENUM_H263_RTP_RFC2429;
        break;
    case mOCT_AVI_TAG_FORMAT_H264:
	case mOCT_AVI_TAG_FORMAT_x264:
	case mOCT_AVI_TAG_FORMAT_X264:
        m_VideoConfig.ulPayloadType = cOCTVOCNET_PKT_D_TYPE_ENUM_H264_RTP_RFC3984;
        break;
    case mOCT_AVI_TAG_FORMAT_MPEG4_LMP4:
    case mOCT_AVI_TAG_FORMAT_MPEG4_M4CC:
    case mOCT_AVI_TAG_FORMAT_MPEG4_m4cc:
    case mOCT_AVI_TAG_FORMAT_MPEG4_M4S2:
    case mOCT_AVI_TAG_FORMAT_MPEG4_MPG4:
    case mOCT_AVI_TAG_FORMAT_MPEG4_FF:
    case mOCT_AVI_TAG_FORMAT_MPEG4:
        m_VideoConfig.ulPayloadType = cOCTVOCNET_PKT_D_TYPE_ENUM_MPEG4_RTP_RFC3016;
        break;
    case -1:
        break;
     default:
        mMEDIA_DEBUG_ASSERT(0);
        m_VideoConfig.ulPayloadType = cOCTVOCNET_PKT_D_TYPE_ENUM_H263_RTP_RFC2429;

    }
	return ulRc;
}

/*###########################################################################*\
                               RIFF FILE GENERATION
\*###########################################################################*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       WriteHeader    
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParserRiff::WriteHeader( CMediaStreamRemote *   f_aRemote,  
                                             tOCT_UINT32            f_ulNbRemote, 
                                             tOCT_BOOL32            f_fUpdateSize )
{
    tOCT_UINT32	ulWriteSize, ulActualWriteSize;
    tOCT_UINT32 ulStreams = 0;
	tOCT_UINT32	ulStrlListIndex = 0;
    tOCT_UINT32 ulRemoteCnt;
    tOCT_AVI_FCC achVideoHandler = mOCT_AVI_TAG_FORMAT_H263;

	
    tOCT_UINT8      abyAviHeader[10000];
	tOCT_UINT8  *   pbyAviWritePtr = &abyAviHeader[0];

	mOCTMEDIA_UNREFERENCED_PARAMETER(f_fUpdateSize);

    CMediaStreamRemote *  pAudioRemote = NULL;
    CMediaStreamRemote *  pVideoRemote = NULL;
    for( ulRemoteCnt = 0; ulRemoteCnt < f_ulNbRemote; ulRemoteCnt++ )
    {
        CMediaStreamRemote *  pRemote = &f_aRemote[ulRemoteCnt];
            
        if( cOCTMEDIA_FSE_TRACK_TYPE_ENUM_AUDIO == pRemote->GetMediaType() )
        {
            pAudioRemote = &f_aRemote[ulRemoteCnt];
            ulStreams++;
        } 
        else if( cOCTMEDIA_FSE_TRACK_TYPE_ENUM_VIDEO == pRemote->GetMediaType() )
        {
            pVideoRemote = &f_aRemote[ulRemoteCnt];
            ulStreams++;
        }
    }
    mMEDIA_DEBUG_ASSERT( ulStreams != 0 );

    if( ulStreams == 2 )
        m_AudioConfig.ulStreamId++;
    
    tOCT_UINT32 ulAviRate = 30;
    if( pVideoRemote )
        ulAviRate = pVideoRemote->GetRatePerSecond2x() >> 1;
    else if( pAudioRemote )
        ulAviRate = pAudioRemote->GetRatePerSecond2x() >> 1;
    

    tOCT_UINT32    ulFileSize = m_poFileIoBuffer->GetFileSize();

   	mOCT_AVI_WRITE_TAG(	pbyAviWritePtr, mOCT_AVI_TAG_RIFF );
	mOCT_AVI_WRITE_U32(	pbyAviWritePtr, ulFileSize - 8  );
	mOCT_AVI_WRITE_TAG(	pbyAviWritePtr, mOCT_AVI_TAG_AVI );
	mOCT_AVI_WRITE_LIST(pbyAviWritePtr, m_ulHdrlListSize, mOCT_AVI_TAG_HDRL );

    /* The list size does not include the "LIST" Label and the size field, but does include the label id field */
	m_ulHdrlListSize = 4;  

	/* write tMEDIA_AVI_MAIN_HEADER */
	mOCT_AVI_SET( pbyAviWritePtr, 0, sizeof(tMEDIA_AVI_MAIN_HEADER) );
	mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_MAIN_HEADER, achFCC,				mOCT_AVI_TAG_AVIH );
	mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_MAIN_HEADER, ulStructSize,			sizeof(tMEDIA_AVI_MAIN_HEADER) - 8 );
	mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_MAIN_HEADER, ulMicroSecPerFrame,	1000000/ulAviRate );
	mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_MAIN_HEADER, ulMaxBytesPerSec,		666*1024 );
	mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_MAIN_HEADER, ulPaddingGranularity,	0);
	mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_MAIN_HEADER, ulFlags,				0);
	mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_MAIN_HEADER, ulTotalFrames,		m_ulNbFrames );
	mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_MAIN_HEADER, ulInitialFrames,		0);
	mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_MAIN_HEADER, ulStreams,			ulStreams );
	mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_MAIN_HEADER, ulSuggestedBufferSize,0x10000 );
    
    if( pVideoRemote )
    {
	    mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_MAIN_HEADER, ulWidth,			    pVideoRemote->GetWidth()   );
	    mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_MAIN_HEADER, ulHeight,			    pVideoRemote->GetHeight() );

    } else {
            
   	    mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_MAIN_HEADER, ulWidth,			0 );
	    mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_MAIN_HEADER, ulHeight,			0 );
    }
    mOCT_AVI_SEEK_FWD(	pbyAviWritePtr,	sizeof(tMEDIA_AVI_MAIN_HEADER) );

	m_ulHdrlListSize += sizeof(tMEDIA_AVI_MAIN_HEADER);

    if( pVideoRemote )
	{
        

        switch( m_VideoConfig.ulPayloadType )
        {
        case cOCTVOCNET_PKT_D_TYPE_ENUM_H263_RTP_RFC2429:
            achVideoHandler = mOCT_AVI_TAG_FORMAT_H263; 
            break;
        case cOCTVOCNET_PKT_D_TYPE_ENUM_MPEG4_RTP_RFC3016:
            achVideoHandler = mOCT_AVI_TAG_FORMAT_MPEG4; 
            break;
        case cOCTVOCNET_PKT_D_TYPE_ENUM_H264_RTP_RFC3984:
            achVideoHandler = mOCT_AVI_TAG_FORMAT_H264; 
            break;
		case cOCTVOCNET_PKT_D_TYPE_ENUM_RAW_YUV:
            achVideoHandler = mOCT_AVI_TAG_FORMAT_YUVMB; 
            break;
		case cOCTMEDIA_INVALID_PAYLOAD_TYPE:
			break;
		default:
			mMEDIA_DEBUG_ASSERT(0);
			break;
        }
		/* strl List Data */
		mOCT_AVI_WRITE_LIST( pbyAviWritePtr, m_aulStrlListSize[ulStrlListIndex], mOCT_AVI_TAG_STRL );
		m_aulStrlListSize[ulStrlListIndex]	= 4;
		m_ulHdrlListSize                    += 8;
		
		/* write tMEDIA_AVI_STREAM_HEADER for Video */
		mOCT_AVI_SET(			pbyAviWritePtr, 0xFE , sizeof(tMEDIA_AVI_STREAM_HEADER) );
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, achFCC,		    mOCT_AVI_TAG_STRH );
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, ulStructSize,	    sizeof( tMEDIA_AVI_STREAM_HEADER) - 8 ); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, achType,	        mOCT_AVI_TAG_STR_TYPE_VIDEO ); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, achHandler,	   achVideoHandler  ); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, ulFlags,	        0); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, usPriority,	    0); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, usLanguage,	    0); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, ulInitialFrames,	0); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, ulScale,	        1 ); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, ulRate,	        pVideoRemote->GetRatePerSecond2x() >> 1 ); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, ulStart,  	    0 ); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, ulLength,	        m_ulNbFrames ); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, ulSuggestedBufferSize, 0x00100000); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, ulQuality,	    (tOCT_UINT32)-1 ); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, ulSampleSize,     0 ); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, usleft,       	0 ); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, ustop,        	0 ); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, usright,          (tOCT_UINT16)pVideoRemote->GetWidth() ); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, usbottom,	        (tOCT_UINT16)pVideoRemote->GetHeight() ); 
		mOCT_AVI_SEEK_FWD(		pbyAviWritePtr, sizeof( tMEDIA_AVI_STREAM_HEADER ) );

		m_aulStrlListSize[ulStrlListIndex] += sizeof( tMEDIA_AVI_STREAM_HEADER );

		/* mOCT_AVI_TAG_STRF */		
		mOCT_AVI_WRITE_TAG( pbyAviWritePtr, mOCT_AVI_TAG_STRF );
		mOCT_AVI_WRITE_U32( pbyAviWritePtr, sizeof(tMEDIA_AVI_VIDEO_FORMAT) );
		m_aulStrlListSize[ulStrlListIndex] += 8;

		/* write tMEDIA_AVI_VIDEO_FORMAT */
		mOCT_AVI_SET( pbyAviWritePtr, 0xFD, sizeof(tMEDIA_AVI_VIDEO_FORMAT) );		
		mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_VIDEO_FORMAT, ulSize,			sizeof(tMEDIA_AVI_VIDEO_FORMAT) ); 
		mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_VIDEO_FORMAT, ulWidth,			pVideoRemote->GetWidth()   ); 
		mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_VIDEO_FORMAT, ulHeight,		pVideoRemote->GetHeight() ); 
		mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_VIDEO_FORMAT, usPlanes,		1 ); 
		mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_VIDEO_FORMAT, usBitCount,		24 ); 
        mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_VIDEO_FORMAT, ulCompression,	achVideoHandler  ); 
		mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_VIDEO_FORMAT, ulSizeImage,		(tOCT_UINT32)-1 ); 
		mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_VIDEO_FORMAT, ulXPelsPerMeter,	0 ); 
		mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_VIDEO_FORMAT, ulYPelsPerMeter,	0 ); 
		mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_VIDEO_FORMAT, ulClrUsed,		0 ); 
		mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_VIDEO_FORMAT, ulClrImportant,	0 ); 
		mOCT_AVI_SEEK_FWD( pbyAviWritePtr, sizeof( tMEDIA_AVI_VIDEO_FORMAT ) );
		m_aulStrlListSize[ulStrlListIndex] += sizeof( tMEDIA_AVI_VIDEO_FORMAT );
    	m_ulHdrlListSize += m_aulStrlListSize[ulStrlListIndex];
		ulStrlListIndex++;
    }
    if( pAudioRemote )
    {
    	/* mOCT_AVI_TAG_STRL */
		mOCT_AVI_WRITE_LIST( pbyAviWritePtr, m_aulStrlListSize[ulStrlListIndex], mOCT_AVI_TAG_STRL );
		m_aulStrlListSize[ulStrlListIndex]	= 4;
		m_ulHdrlListSize					+= 8;
		
		/* write tMEDIA_AVI_STREAM_HEADER for Audio */
		mOCT_AVI_SET( pbyAviWritePtr, 0xFC , sizeof(tMEDIA_AVI_STREAM_HEADER) ); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, achFCC,		mOCT_AVI_TAG_STRH );
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, ulStructSize,	sizeof( tMEDIA_AVI_STREAM_HEADER) - 8 ); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, achType,	        mOCT_AVI_TAG_STR_TYPE_AUDIO ); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, achHandler,	    mOCT_AVI_TAG_FORMAT_ALAW8 ); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, ulFlags,	        0); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, usPriority,	    0); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, usLanguage,	    0); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, ulInitialFrames,	0); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, ulScale,	        1 ); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, ulRate,	        pAudioRemote->GetRatePerSecond2x() >> 1 ); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, ulStart,  	    0 ); 
        mOCT_AVI_WRITE_FIELD(   pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, ulLength,		    m_ulAudioLength );
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, ulSuggestedBufferSize, 0x00100000); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, ulQuality,	    (tOCT_UINT32)-1 ); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, ulSampleSize,     1 ); 
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, usleft,       	0 );    // 0 for Audio stream
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, ustop,        	0 );    // 0 for Audio stream
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, usright,          0 );    // 0 for Audio stream
        mOCT_AVI_WRITE_FIELD(	pbyAviWritePtr, tMEDIA_AVI_STREAM_HEADER, usbottom,	        0 );    // 0 for Audio stream
		mOCT_AVI_SEEK_FWD(		pbyAviWritePtr, sizeof( tMEDIA_AVI_STREAM_HEADER ) );
		m_aulStrlListSize[ulStrlListIndex] += sizeof( tMEDIA_AVI_STREAM_HEADER );

		/* mOCT_AVI_TAG_STRF */
		mOCT_AVI_WRITE_TAG( pbyAviWritePtr, mOCT_AVI_TAG_STRF );
		mOCT_AVI_WRITE_U32( pbyAviWritePtr, sizeof(tMEDIA_AVI_AUDIO_FORMAT) );
		m_aulStrlListSize[ulStrlListIndex] += 8;

		/*write tMEDIA_AVI_AUDIO_FORMAT */
		mOCT_AVI_SET( pbyAviWritePtr, 0xFB, sizeof(tMEDIA_AVI_AUDIO_FORMAT) );		
        if( m_AudioConfig.ulPayloadType == cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW )
	    	mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_AUDIO_FORMAT, usFormatTag,		    mOCT_AVI_TAG_FORMAT_ALAW ); 
    	else
            mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_AUDIO_FORMAT, usFormatTag,		    mOCT_AVI_TAG_FORMAT_MULAW ); 

		mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_AUDIO_FORMAT, usChannels,		    1 ); 
        mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_AUDIO_FORMAT, ulSamplesPerSec,	    pAudioRemote->GetRatePerSecond2x() >> 1 ); 
		mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_AUDIO_FORMAT, ulAvgBytesPerSec,    pAudioRemote->GetRatePerSecond2x() >> 1 ); 
		mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_AUDIO_FORMAT, usBlockAlign,		1 ); 
		mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_AUDIO_FORMAT, usBitsPerSample,	    8 ); 
		mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_AVI_AUDIO_FORMAT, usSizeOfExtraInfo,	0 );  
		mOCT_AVI_SEEK_FWD( pbyAviWritePtr, sizeof( tMEDIA_AVI_AUDIO_FORMAT ) );
		m_aulStrlListSize[ulStrlListIndex] += sizeof( tMEDIA_AVI_AUDIO_FORMAT );
		m_ulHdrlListSize += m_aulStrlListSize[ulStrlListIndex];
		ulStrlListIndex++;

	}

	mOCT_AVI_WRITE_LIST( pbyAviWritePtr, m_ulMoviListSize, mOCT_AVI_TAG_MOVI );
	m_ulMoviListSize = 0;

	
    /* Write the header into the file */
    ulWriteSize = (tOCT_UINT32)(pbyAviWritePtr - abyAviHeader);
    ulActualWriteSize = m_poFileIoBuffer->WriteAndCommit( abyAviHeader, ulWriteSize );
	if( ulWriteSize != ulActualWriteSize )
		return  cOCTMEDIA_FSE_RC_RECORDER_CANNOT_WRITE_AVI_FILE;

    m_ulAudioLength       = 0;
    m_ulNbFrames          = 0;

	return cOCTMEDIA_FSE_RC_OK;
}



/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       WriteFileChunk    
*                   
*   Description:    
*
*   Return:        The number of bytes written  
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParserRiff::WriteFileChunk ( tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor,
                                                 tMEDIA_TYPE               f_eTrackType,
                                                 tOCT_BOOL32               f_fChunkStart,
                                                 tOCT_BOOL32               f_fChunkEnd   )
{
    tOCT_AVI_FCC achFCC[2];
    tOCT_UINT32 ulWriteSize					= 0;
    tOCT_UINT32	ulSupplementalStartCodeSize = 0;
    mMEDIA_DEBUG_ASSERT( f_eTrackType != cOCTMEDIA_FSE_TRACK_TYPE_ENUM_INVALID ) ;

    tOCT_UINT32 ulFreeSegmentSize = m_poFileIoBuffer->GetFreeSizeInBytes();

	/* if we are in H264 we need to remember that we will add 4 bytes for the start code */
	if( (eMEDIA_TYPE_VIDEO							 == f_eTrackType				) && 
		(cOCTVOCNET_PKT_D_TYPE_ENUM_H264_RTP_RFC3984 == m_VideoConfig.ulPayloadType	))
	{
		ulSupplementalStartCodeSize	= cH264_START_CODE_SIZE_IN_BYTES;
	}

    if( ulFreeSegmentSize <  f_pMemDescriptor->ulSize + ulSupplementalStartCodeSize + 2*sizeof(tOCT_AVI_FCC) )
    {
        return ulWriteSize;
    }
    
    if( f_fChunkStart )
    {
        mMEDIA_DEBUG_ASSERT( m_ulChunkSize == 0  );
        /*Save a pointer to chunk's beginning*/ 
        m_pbyChunkStartPtr = m_poFileIoBuffer->GetWritePtr();


        /* write a temporary chunk header */
   	    achFCC[0] = mOCT_AVI_TAG_JUNK;
        achFCC[1] = (tOCT_UINT32)-1;
       
        ulWriteSize        = m_poFileIoBuffer->Write( (tOCT_UINT8*)&achFCC[0], 2*sizeof(tOCT_AVI_FCC) );
        m_eMediaType       = f_eTrackType;

        mMEDIA_DEBUG_ASSERT( ulWriteSize == 2*sizeof(tOCT_AVI_FCC) );
    }

    
    mMEDIA_DEBUG_ASSERT( f_eTrackType == m_eMediaType );
    if( f_eTrackType != m_eMediaType )
        return f_pMemDescriptor->ulSize; //We must drop this sample

    
    m_ulChunkSize   += f_pMemDescriptor->ulSize;
    
    /* For avi make the chunkSize Word align */
    if( f_fChunkEnd && (m_ulChunkSize % 2) )
        f_pMemDescriptor->ulSize++; 

	/* Processs data if necessary */
	if( f_pMemDescriptor->pbyBuffer )
	{
		if(f_eTrackType == eMEDIA_TYPE_VIDEO )
		{
			switch(m_VideoConfig.ulPayloadType)
			{
			/* we must process the packet if it is a H264 packet*/
			case cOCTVOCNET_PKT_D_TYPE_ENUM_H264_RTP_RFC3984 :
				{			
					tOCT_UINT8 ubyNalUnit = f_pMemDescriptor->pbyBuffer[0];
					tOCT_UINT8 aubyStartCode[4]	=	{00,00,00,01};
					/*If we have a Fragmented unit (Type = FU-A (28))*/
					if((ubyNalUnit & cNAL_TYPE_MASK) == cRFC3984_TYPE_FU_A)
					{
						tOCT_UINT8	 ubyFragUnit = f_pMemDescriptor->pbyBuffer[1];
						tOCT_UINT8 * pubyData	 = f_pMemDescriptor->pbyBuffer	+ 2;
						tOCT_UINT32	 ulDataSize  = f_pMemDescriptor->ulSize		- 2;
						
						/* we don't need the Nal unit or the Header*/
						m_ulChunkSize -= 2;

						/* we must ulWriteSize increment of the size we read from the packet*/
						ulWriteSize = 2;

						/* if the start bit is 1, we need to set the NAL*/
						if((ubyFragUnit & cNAL_START_BIT_MASK) == cNAL_START_BIT)
						{
							/*                      0_______2 3____7 8__10_11__15 
							 * FU-A Type (16 bits): [F] [NRI] [FU-A] [SER] [TYPE]
							 *                      0_______2              4____8 
							 * Needed val (8 bits): [F] [NRI] [REMOVE PART][TYPE] 
							 */ 
							ubyNalUnit = (ubyNalUnit & (~cNAL_TYPE_MASK)) + (ubyFragUnit & cNAL_TYPE_MASK);
							
							/* Write Start code*/
							m_ulChunkSize += 4;
							m_poFileIoBuffer->Write( aubyStartCode, 4);

							/* write the header*/
							m_ulChunkSize += 1;
							m_poFileIoBuffer->Write( &ubyNalUnit, 1);
							
						}

						/* we must ulWriteSize increment of the size we read from the packet*/
						ulWriteSize += m_poFileIoBuffer->Write(pubyData, ulDataSize);

					}
					else
					{
						/* Put the H.264 NAL Bytestream start code (used in file mode only) */
						m_ulChunkSize += 4;
						m_poFileIoBuffer->Write( aubyStartCode, 4);

						/* we must ulWriteSize increment of the size we read from the packet*/
						ulWriteSize = m_poFileIoBuffer->Write(f_pMemDescriptor->pbyBuffer, f_pMemDescriptor->ulSize);

						
					}
				}
				break;
			default:
				ulWriteSize     =  m_poFileIoBuffer->Write( f_pMemDescriptor->pbyBuffer, f_pMemDescriptor->ulSize );
				break;
			}
		}
		else if(f_eTrackType == eMEDIA_TYPE_AUDIO )
		{
			ulWriteSize  =  m_poFileIoBuffer->Write( f_pMemDescriptor->pbyBuffer, f_pMemDescriptor->ulSize );
		}
		 
		mMEDIA_DEBUG_ASSERT( ulWriteSize == f_pMemDescriptor->ulSize );
	} 
	else if( f_pMemDescriptor->ulSize == 1 && f_fChunkEnd && (m_ulChunkSize % 2) ) 
	{
		/* In RIFF file the chunk sizes must be multiple of 2
		If no data provided and f_fChunkEnd is signaled we must fill the chunk */
		tOCT_UINT8 FillingDigit = 'X';
		f_pMemDescriptor->pbyBuffer = &FillingDigit;
		
		m_poFileIoBuffer->Write( f_pMemDescriptor->pbyBuffer, f_pMemDescriptor->ulSize );

	}/* END IF( f_pMemDescriptor->pbyBuffer ) */

    if( f_fChunkEnd )
    {
        /* Prepare the chunk header to rewrite */
        tOCT_UINT8 Digit1, Digit2, Digit3, Digit4;

   	    if( f_eTrackType == eMEDIA_TYPE_VIDEO )
	    {
            Digit1 = '0';
            Digit2 = '0' + (tOCT_UINT8)m_VideoConfig.ulStreamId;
   		    Digit3 = 'd';
		    Digit4 = 'c';
            m_ulNbFrames ++;
	    } 
        else 
        {
            Digit1 = '0';
            Digit2 = '0' + (tOCT_UINT8)m_AudioConfig.ulStreamId;
  		    Digit3 = 'w';
		    Digit4 = 'b';
            m_ulAudioLength += m_ulChunkSize;
	    }

        achFCC[0] = mOCT_RIFF_TAG( Digit1, Digit2, Digit3, Digit4 );
    	achFCC[1] = m_ulChunkSize;

        if( (m_pbyChunkStartPtr + 7) <= m_poFileIoBuffer->GetEndPtr() )
        {
            /* Update chunk header information */
            memcpy( m_pbyChunkStartPtr,(tOCT_UINT8*)&achFCC[0], 2*sizeof(tOCT_AVI_FCC) );

        } else {

            /*The chunk header is in the wrap around */
            tOCT_UINT8 * pbyEndPtr = m_poFileIoBuffer->GetEndPtr();
            tOCT_UINT8 * pbyBasePtr = m_poFileIoBuffer->GetBasePtr();
            tOCT_UINT8 * pbyAviHdrPtr = (tOCT_UINT8 *)&achFCC[0];
            tOCT_UINT32 ulFirstCopySize  = (pbyEndPtr + 1) - m_pbyChunkStartPtr;
            tOCT_UINT32 ulSecondCopySize = 8 - ulFirstCopySize;

            mMEDIA_DEBUG_ASSERT( ulFirstCopySize < 8 );
            mMEDIA_DEBUG_ASSERT( ulSecondCopySize < 8 );
            mMEDIA_DEBUG_ASSERT( ulFirstCopySize + ulSecondCopySize == 8 );
            
            memcpy( m_pbyChunkStartPtr, pbyAviHdrPtr, ulFirstCopySize );
            pbyAviHdrPtr += ulFirstCopySize;
            memcpy( pbyBasePtr, pbyAviHdrPtr, ulSecondCopySize );

        }

         /* For avi make the chunkSize Word align */
        if( m_ulChunkSize % 2 )
            m_ulChunkSize++; 

        /* Make data available for the read command*/
        m_poFileIoBuffer->CommitWritePtr( m_ulChunkSize + 2*sizeof(tOCT_AVI_FCC) );
        m_ulMoviListSize += m_ulChunkSize + 2*sizeof(tOCT_AVI_FCC);
        m_eMediaType    = eMEDIA_TYPE_NONE;
        m_ulChunkSize   = 0;

    }
   
    return ulWriteSize;
}

/*###########################################################################*\
                               WAVE FILE 
\*###########################################################################*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       CMsoFileParserWave
*                   
*   Description:    Constructor
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMsoFileParserWave::CMsoFileParserWave(CFileIoBuffer * f_pFileIo) 
:CMsoFileParserRiff(f_pFileIo)
{ return; }




/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       FreeFileChunk    
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMsoFileParserWave::FreeFileChunk( tOCT_UINT32 f_ulNbBytes )
{
    m_poFileIoBuffer->UpdateReadPtr( f_ulNbBytes );
    m_ulDataLeftToProcess -= f_ulNbBytes;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:        WriteFileChunk
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParserWave::WriteFileChunk( tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor,
                                                tMEDIA_TYPE               f_eTrackType,
                                                tOCT_BOOL32               f_fChunkStart,
                                                tOCT_BOOL32               f_fChunkEnd   )
{
	
	mOCTMEDIA_UNREFERENCED_PARAMETER(f_eTrackType);
	mOCTMEDIA_UNREFERENCED_PARAMETER(f_fChunkEnd);
	mOCTMEDIA_UNREFERENCED_PARAMETER(f_fChunkStart);
    m_ulAudioLength += f_pMemDescriptor->ulSize;
    return m_poFileIoBuffer->WriteAndCommit( f_pMemDescriptor->pbyBuffer , f_pMemDescriptor->ulSize );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       CMsoFileParserWave
*                   
*   Description:    Constructor
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParserWave::WriteHeader( CMediaStreamRemote *   f_aRemote,  
                                             tOCT_UINT32            f_ulNbRemote,
                                             tOCT_BOOL32            f_fUpdateSize )
{
   	tOCT_UINT32	ulWriteSize, ulActualWriteSize, ulFileSize;

    /* Temporary buffer for Header */
    tOCT_UINT8      abyWaveHeader[200];
	tOCT_UINT8  *   pbyAviWritePtr = &abyWaveHeader[0];

	mOCTMEDIA_UNREFERENCED_PARAMETER(f_fUpdateSize);

    /* Find the first valid audio remote */
    CMediaStreamRemote * pAudioRemote = NULL;
    for( tOCT_UINT32 i= 0; i < f_ulNbRemote; i++ )
    {
        if( f_aRemote[i].GetMediaType() == cOCTMEDIA_FSE_TRACK_TYPE_ENUM_AUDIO )
        {
            pAudioRemote = &f_aRemote[i];
            break;
        }
    }
    mMEDIA_DEBUG_ASSERT( pAudioRemote != NULL );

    if( pAudioRemote )
    {
        m_AudioConfig.ulRate            = pAudioRemote->GetRatePerSecond2x() >> 1;
        m_AudioConfig.ulSampleSize      = 1;
        m_AudioConfig.ulClockFrequency  = cMEDIA_STREAM_AUDIO_CLOCK_FREQUENCY;

    } else 
        return ((tOCT_UINT32)~cOCTMEDIA_FSE_RC_OK);

    ulFileSize = m_poFileIoBuffer->GetFileSize() - 8;

    /* Write the header */
	mOCT_AVI_WRITE_TAG( pbyAviWritePtr	, mOCT_AVI_TAG_RIFF );
	mOCT_AVI_WRITE_U32( pbyAviWritePtr	, ulFileSize  );
	mOCT_AVI_WRITE_TAG( pbyAviWritePtr	, mOCT_AVI_TAG_WAVE );
	mOCT_AVI_WRITE_TAG( pbyAviWritePtr	, mOCT_AVI_TAG_FMT );

	mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_WAVE_FMT_HEADER, ulStructSize,	0x12 ); 

	if( m_AudioConfig.ulPayloadType == cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW )
		mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_WAVE_FMT_HEADER, usAudioFormat,		mOCT_AVI_TAG_FORMAT_ALAW ); 
	else
		mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_WAVE_FMT_HEADER, usAudioFormat,		mOCT_AVI_TAG_FORMAT_MULAW ); 

	mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_WAVE_FMT_HEADER, usNumChannel,	 1 ); 
    mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_WAVE_FMT_HEADER, ulSampleRate,	 m_AudioConfig.ulRate ); 
	
	mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_WAVE_FMT_HEADER, ulByteRate,		 m_AudioConfig.ulRate/m_AudioConfig.ulSampleSize ); 
	mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_WAVE_FMT_HEADER, usBlockAlign,	 1 ); //NumChannels * BitsPerSample/8
	mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_WAVE_FMT_HEADER, usBitsPerSample, (tOCT_UINT16)(8 * m_AudioConfig.ulSampleSize) ); 

	mOCT_AVI_WRITE_FIELD( pbyAviWritePtr, tMEDIA_WAVE_FMT_HEADER, usExtraParamSize, 0 ); 
	mOCT_AVI_SEEK_FWD( pbyAviWritePtr, sizeof( tMEDIA_WAVE_FMT_HEADER ) - 2 );

	mOCT_AVI_WRITE_TAG( pbyAviWritePtr	, mOCT_AVI_TAG_FACT );
	mOCT_AVI_WRITE_U32( pbyAviWritePtr	, 4 );	//Chunk size
	mOCT_AVI_WRITE_U32( pbyAviWritePtr	, m_ulAudioLength );

	mOCT_AVI_WRITE_TAG( pbyAviWritePtr	, mOCT_AVI_TAG_DATA );
	mOCT_AVI_WRITE_U32( pbyAviWritePtr	, m_ulAudioLength );
	
	/* Write the header into the file */
    ulWriteSize = (tOCT_UINT32)(pbyAviWritePtr - abyWaveHeader);
    ulActualWriteSize = m_poFileIoBuffer->WriteAndCommit( abyWaveHeader, ulWriteSize );
	if( ulWriteSize != ulActualWriteSize )
		return  cOCTMEDIA_FSE_RC_RECORDER_CANNOT_WRITE_AVI_FILE;

	return cOCTMEDIA_FSE_RC_OK;
}

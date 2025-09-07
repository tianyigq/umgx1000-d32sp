/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           _MediaStreamFileParser.h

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

#ifndef __OCTMEDIA_FSE_LIB_MSO_FILE_PARSER_H__
#define __OCTMEDIA_FSE_LIB_MSO_FILE_PARSER_H__

/*****************************  INCLUDE FILES  *******************************/

#include "../_include/_FileIoBuffer.h"
#include "../_include/_MediaStreamRemote.h"


#define cOCTMEDIA_INVALID_PAYLOAD_TYPE  (0xFFFFFFFF)

#define cOCTMEDIA_INVALID_STREAM_ID		(0xFFFFFFFF)

#define cUNKNOWN_CHUNK_SIZE				((tOCT_UINT32)-1)

namespace Octasic
{
	namespace Media
	{
        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           tMEDIA_TYPE

            Description:    

        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        typedef enum {

            eMEDIA_TYPE_NONE  =	0,
            eMEDIA_TYPE_AUDIO =	1,
            eMEDIA_TYPE_VIDEO =	2,
            eMEDIA_TYPE_DATA  =	3

        } tMEDIA_TYPE;

        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           tMEDIA_STREAMER_CONFIG

            Description:    

        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        typedef struct
        {
	        //! The stream id in container file
	        tOCT_UINT32						ulStreamId;
            
            /* Timing and synchronization information */

	        //! Video -> Fps, Audio -> sampling rate
	        tOCT_UINT32						ulRate;

	        //! This is used to increment timestamp
	        tOCT_UINT32						ulClockFrequency;

	        //! The size of a single sample of data. This is set to zero if the samples can vary in size.
	        tOCT_UINT32						ulSampleSize;

            /* Data */

	        //! Data pkt type
            tOCT_UINT32             		ulPayloadType;
	        
	      
        } tMEDIA_STREAMER_CONFIG;

        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           CMsoFileParser
                            
            Description:    
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        class CMsoFileParser
        {
        public:
            //! Constructor
            CMsoFileParser( CFileIoBuffer * f_pFileIo  );

            //! Destructor
            virtual ~CMsoFileParser(void);

            /*-------------------------------------------------------------------------------------
	            READ INTERFACE
            -------------------------------------------------------------------------------------*/
            //! Retrieve information from AVI/WAVE file
            virtual tOCT_UINT32 ParseHeader( void )                                        = 0;

            //! Return the size of the next chunk into the file FileIoBuffer. Returns also the media type 
            virtual tOCT_UINT32 GetChunkSizeAndType( OUT tMEDIA_TYPE * f_peMediaType )     = 0;
            
            //! Return the memory pointers of data chunk 
            virtual tOCT_UINT32 GetFileChunk( tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor ) = 0;   

            //! Free data chunk. The user has to specifies the number of byte to free
            virtual void FreeFileChunk( IN tOCT_UINT32 f_ulNbBytes )                       = 0;

            /*-------------------------------------------------------------------------------------
	            WRITE INTERFACE
            -------------------------------------------------------------------------------------*/

            //! Write header information of a given file
            virtual tOCT_UINT32 WriteHeader( CMediaStreamRemote *   f_aRemote, 
                                             tOCT_UINT32            f_ulNbRemote ,
                                             tOCT_BOOL32            f_fUpdateSize = FALSE ) = 0;
            
            //! Write data chunk into the file  
           virtual tOCT_UINT32 WriteFileChunk( tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor,
                                               tMEDIA_TYPE               f_eMediaType,
                                               tOCT_BOOL32               f_fChunkStart,
                                               tOCT_BOOL32               f_fChunkEnd)       = 0;

           /*-------------------------------------------------------------------------------------
	            HELPER FUNCTIONS
            -------------------------------------------------------------------------------------*/

            //! Return TRUE if video stream is present in the file
            virtual tOCT_BOOL32 IsVideoPresent( void ) { return (m_VideoConfig.ulStreamId != cOCTMEDIA_INVALID_STREAM_ID); }
            
            //! Return TRUE if audio stream is present in the file
            virtual tOCT_BOOL32 IsAudioPresent( void ) { return (m_AudioConfig.ulStreamId != cOCTMEDIA_INVALID_STREAM_ID); }

            //! Set the Data type for the given type of file
            virtual void SetDataType(   tOCT_UINT32 f_ulPayloadType,
                                        tMEDIA_TYPE f_eDataType  );

        
//     protected:

            //! \todo Put m_VideoConfig and m_VideoConfig protected
            tMEDIA_STREAMER_CONFIG   m_AudioConfig;
            tMEDIA_STREAMER_CONFIG   m_VideoConfig;

        protected:
            //! Pointer to the FILO IO buffer for read(play) and write(record) */
            CFileIoBuffer          * m_poFileIoBuffer;
            //! Media type being processed ( audio/video/data )
            tMEDIA_TYPE             m_eMediaType;

            /* Read information  */            
            //! Number of bytes left to process for actual chunk of data
            tOCT_UINT32             m_ulDataLeftToProcess;
            //! The size of the last read from the file IO 
            tOCT_UINT32             m_ulLastReadSize;

            /* Write information */
            //! Number of audio bytes write into FileIoBuffer (For Header update )
            tOCT_UINT32             m_ulAudioLength;
            //! Number of vidoe frames write into FileIoBuffer (For Header update )
            tOCT_UINT32             m_ulNbFrames;
            

        };


        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           CMsoFileParser
                            
            Description:    
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        class CMsoFileParserRaw: public CMsoFileParser
        {
        public:
            //! Constructor
            CMsoFileParserRaw( CFileIoBuffer * f_pFileIo,
							   tOCT_UINT32		ulPayloadType  );

            //! Destructor
            ~CMsoFileParserRaw(void) {}

            /* READ */

            //! Retrieve information from header
            tOCT_UINT32 ParseHeader( void );

            //! Return the size of the next chunk into the file FileIoBuffer
            tOCT_UINT32 GetChunkSizeAndType( tMEDIA_TYPE * f_peMediaType );
            
            //! Return  TRUE if the memory descriptor tOCT_SEGMENT_DESCRIPTOR contains the complete chunk else it returns FALSE 
            tOCT_UINT32 GetFileChunk( tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor );   

            //! Free the previously read data chunk
            void FreeFileChunk( tOCT_UINT32 f_ulNbBytes );

            /* WRITE */
        
            //! Write header of raw file (write nothing!)
             tOCT_UINT32 WriteHeader( CMediaStreamRemote *   f_aRemote,  
                                      tOCT_UINT32            f_ulNbRemote,
                                      tOCT_BOOL32            f_fUpdateSize );
            
            //! Write information from AVI/WAVE file
            tOCT_UINT32 WriteFileChunk( tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor,
                                        tMEDIA_TYPE               f_eMediaType,
                                        tOCT_BOOL32               f_fChunkStart,
                                        tOCT_BOOL32               f_fChunkEnd   );
        };

    } /* END namespace Media */

} /* END namespace Octasic */

#endif /* __OCTMEDIA_FSE_LIB_MSO_FILE_PARSER_H__ */

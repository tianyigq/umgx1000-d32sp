/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           _MediaStreamFileParserH263.h

Copyright (c) 2013 Octasic Inc. All rights reserved.
    
Description:    Class

This section defines the intent of the file.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit OCTVOC-02.00.02-B6-PR (2013/08/14)

$Revision: 14959 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTMEDIA_FSE_LIB_MSO_FILE_H263_PARSER_H__
#define __OCTMEDIA_FSE_LIB_MSO_FILE_H263_PARSER_H__

/*****************************  INCLUDE FILES  *******************************/

#include "../_include/_MediaStreamFileParser.h"


/********************************** DEFINE ***********************************/
#define cUNKNOWN_CHUNK_SIZE				-1	
#define cH263_START_CODE_SIZE_IN_BYTES	 3
#define cH263_NB_ZERO_IN_START_CODE		 2
#define cH263_START_CODE				 0x80
#define cH263_START_CODE_MASK			 0xFC


namespace Octasic
{
	namespace Media
	{     
       /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           CMsoFileParserH263
                            
            Description:    
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        class CMsoFileParserH263: public CMsoFileParser
        {
        public:
            //! Constructor
            CMsoFileParserH263(	CFileIoBuffer	* f_pFileIo,
								tOCT_UINT32		  f_ulRate2x);

            //! Destructor
            ~CMsoFileParserH263(void) {}

            /* READ INTERFACE */

            //! Retrieve information from H263 file
            tOCT_UINT32 ParseHeader(void);

            //! Return the size of the next chunk into the file FileIoBuffer
            tOCT_UINT32 GetChunkSizeAndType( tMEDIA_TYPE * f_peMediaType );
            
            //! Return the memory pointers of data chunk 
            tOCT_UINT32 GetFileChunk( tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor );

            //! Free the previously read data chunk
            void FreeFileChunk( tOCT_UINT32 f_ulNbBytes );

            /* WRITE INTERFACE */

            //! Write information from H263 file
            tOCT_UINT32 WriteHeader(    CMediaStreamRemote *   f_aRemote,  
                                        tOCT_UINT32            f_ulNbRemote,
                                        tOCT_BOOL32            f_fUpdateSize );

            //! Write information from H263 file
            tOCT_UINT32 WriteFileChunk( tOCT_SEGMENT_DESCRIPTOR	* f_pMemDescriptor,
                                                tMEDIA_TYPE       f_eTrackType,
                                                tOCT_BOOL32       f_fChunkStart,
                                                tOCT_BOOL32       f_fChunkEnd   );            
        private:
			tOCT_UINT32			m_ulFileDataLeftToProcess;
			tOCT_UINT32			m_ulFileDataProcessed;
			tOCT_BOOL32			m_bChunkSizeIsKnown;
			tOCT_UINT32			m_ulFrameSize;
			tOCT_BOOL32			m_bStartCodeAlreadyDetected;
			tOCT_UINT8		  * m_pubyLastFilePositionWatch;
			
			tOCT_UINT32 GetFrameSizeInByte(CFileIoBuffer	* fi_pFileIoBuffer, 
											   tOCT_UINT32		* fo_pulFrameSize);
        };

    } /* END namespace Media */

} /* END namespace Octasic */

#endif /* __OCTMEDIA_FSE_LIB_MSO_FILE_H263_PARSER_H__ */

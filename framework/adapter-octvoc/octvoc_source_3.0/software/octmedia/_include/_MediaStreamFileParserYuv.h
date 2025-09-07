/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           _MediaStreamFileParserYuv.h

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

#ifndef __OCTMEDIA_FSE_LIB_MSO_FILE_YUV_PARSER_H__
#define __OCTMEDIA_FSE_LIB_MSO_FILE_YUV_PARSER_H__

/*****************************  INCLUDE FILES  *******************************/

#include "../_include/_MediaStreamFileParser.h"
#include "../_include/_MediaStreamYUVCommonDefine.h"
namespace Octasic
{
	namespace Media
	{     
       /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           CMsoFileParserYuv
                            
            Description:    
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        class CMsoFileParserYuv: public CMsoFileParser
        {
        public:
            //! Constructor
            CMsoFileParserYuv(	CFileIoBuffer * f_pFileIo,
								tOCT_UINT32  fi_ulRate2x,
								tOCT_UINT32	 fi_ulHeight,
								tOCT_UINT32	 fi_ulWidth,
								tOCT_BOOL32  fi_bIsPlayer);

            //! Destructor
            ~CMsoFileParserYuv(void);

            /* READ INTERFACE */

            //! Retrieve information from YUV file
            tOCT_UINT32 ParseHeader(void);

            //! Return the size of the next chunk into the file FileIoBuffer
            tOCT_UINT32 GetChunkSizeAndType( tMEDIA_TYPE * f_peMediaType );
            
            //! Return the memory pointers of data chunk 
            tOCT_UINT32 GetFileChunk( tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor );

            //! Free the previously read data chunk
            void FreeFileChunk( tOCT_UINT32 f_ulNbBytes );

            /* WRITE INTERFACE */

            //! Write information from YUV file
            tOCT_UINT32 WriteHeader(    CMediaStreamRemote *   f_aRemote,  
                                        tOCT_UINT32            f_ulNbRemote,
                                        tOCT_BOOL32            f_fUpdateSize );

            //! Write information from YUV file
            tOCT_UINT32 WriteFileChunk( tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor,
                                                tMEDIA_TYPE               f_eTrackType,
                                                tOCT_BOOL32               f_fChunkStart,
                                                tOCT_BOOL32               f_fChunkEnd   );            
        private:

			
			tOCT_UINT32 	m_ulImageSizeInByte;
            tOCT_UINT32 	m_ulImageDataLeftToProcess; 
            tOCT_UINT32 	m_ulWidthInMb;
            tOCT_UINT32 	m_ulHeightInMb;
			tOCT_BOOL32		m_bIsPlayer;

			/* Recorder variables */
			tOCT_UINT32		m_ulFrameBufferLevel;
			tOCT_UINT32		m_ulHorzMbIdx;
			tOCT_UINT32		m_ulVertMbIdx;

			tOCT_BOOL32		m_bFrameReady;
    		tOCT_UINT8	  * m_pabyFrameBuffer;	
			tOCT_UINT32		m_ulYOffset;	
			tOCT_UINT32		m_ulCbOffset;
			tOCT_UINT32		m_ulCrOffset;

            void SetOneMacroBlocFromMbTiledToPlanar(
								tOCT_UINT8  * fi_src,	
								tOCT_UINT8  * fio_dst, 
								tOCT_UINT32   fi_MbHorzIndex, 
								tOCT_UINT32   fi_MbVertIndex,
								tOCT_UINT32   fi_FrameWidth);
           
        };

    } /* END namespace Media */

} /* END namespace Octasic */

#endif /* __OCTMEDIA_FSE_LIB_MSO_FILE_YUV_PARSER_H__ */

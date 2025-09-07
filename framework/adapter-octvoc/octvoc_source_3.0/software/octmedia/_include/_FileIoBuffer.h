/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           _FileIoBuffer.h

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:    File buffering utility

This section defines the intent of the file.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 27374 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTMEDIA_FSE_LIB_FILE_IO_BUFFER_H__
#define __OCTMEDIA_FSE_LIB_FILE_IO_BUFFER_H__

/*****************************  INCLUDE FILES  *******************************/

#include "../porting/MediaOs.h"
#include "../_include/_LogService.h"
#include "../_include/_CircBuffer.h"
#include "../include/fse/octmedia_fse_api.h"


/********************************  DEFINES  **********************************/

#define FILEIO_MAX_TRANSFER_SIZE		1024


namespace Octasic
{
	namespace Media
	{
        class CMediaStream;

		static const tOCT_UINT32   cFILEIO_BUFFER_MEMORY_SIZE       = cOCTMEDIA_FSE_FILE_IO_BUFFER_SIZE;
		static const float         cFILEIO_BUFFER_MIN_LEVEL_PERCENT = 0.20f;
		static const float         cFILEIO_BUFFER_MAX_LEVEL_PERCENT = 0.85f;

        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           eFILE_IO_OPEN_MODE

            Description:    

        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

        typedef enum
        {
            eFILE_IO_OPEN_MODE_READ					= 0,
            eFILE_IO_OPEN_MODE_WRITE				= 1,
            eFILE_IO_OPEN_MODE_READ_WRITE   		= 2
            
        } eFILE_IO_OPEN_MODE;


		/**
		* @class CFileIoBuffer
		* @brief Provides methods to manage file bu
		*/
		class CFileIoBuffer: public CCircBuffer, public CLogService
		{
		public:
            //! Constructor
			CFileIoBuffer( void );

            //! Destructor
            virtual ~CFileIoBuffer( void );

            //! Get the number of bytes contained into the file
            tOCT_UINT32 GetFileSize( void ) { return m_ulFileSize; }

            //! Get the number of bytes read from the open file */
            tOCT_UINT32  GetFilePosition( void ) { return m_ulFilePosition; }
		
			//! Open a file with the given path and file name 
            tOCT_UINT32 OpenFile(   tOCT_UINT8 * f_szPathAndFileName, 
                                    eFILE_IO_OPEN_MODE f_ulOpenMode = eFILE_IO_OPEN_MODE_READ );

			//! Close the file and free bindings that buffer may have
			void CloseFile();
			
			//! Copy file data into buffer
			void FileToBufferTransfer( void );

            //! Copy file data into buffer
			tOCT_UINT32 BufferToFileTransfer( bool f_bForce = cOCT_FALSE );

			//! Is the current file processed by the file IO buffer completed?
            tOCT_BOOL32 IsFileCompleted( void );

			/*-------------------------------------------------------------------------------------
	            MODIFY
            -------------------------------------------------------------------------------------*/
			//! Set parent Media Stream Object (MSO)
			void SetParentMso(CMediaStream * fi_poParentMso);

            void SetDataHandlers( tOCTMEDIA_FSE_IO_HANDLER * fi_pDataHandlers );

        private:
            /* The memory used by the circular buffer */
			tOCT_UINT8     m_abyFileIoBufferMemory[cFILEIO_BUFFER_MEMORY_SIZE];

            /* File name of the file being proccessed */
			tOCT_INT8	   m_szFileName[cOCTMEDIA_FSE_FILE_NAME_MAX_STRING_LENGTH];

            /* Number of bytes contained into the previously open file */
			tOCT_UINT32	   m_ulFileSize;

            /* Number of bytes read from the previously open file */
            tOCT_UINT32    m_ulFilePosition;

            /* File handle of the previously open file. If no file open the field is NULL */
			tOCT_INT32  *  m_hFile;
 
			CMediaStream * m_poParentMso;			// Parent Media Streamer Object (MSO).

			/* New file detection */
			tOCT_UINT8   * m_byCurWritePtrOfNewFile;
			tOCT_UINT8   * m_byLastWritePtrOfNewFile;

            tOCT_BOOL32                     m_bUserDataHandler;
            tPFN_OCTMEDIA_FSE_FOPEN			m_pfnOpen;
	        tPFN_OCTMEDIA_FSE_FCLOSE		m_pfnClose;
	        tPFN_OCTMEDIA_FSE_FREAD_FWRITE	m_pfnRead;
	        tPFN_OCTMEDIA_FSE_FREAD_FWRITE	m_pfnWrite;
	        tPFN_OCTMEDIA_FSE_STAT			m_pfnStat;

		};

	 } /* END namespace Media */

} /* END namespace Octasic */

#endif /* __OCTMEDIA_FSE_LIB_FILE_IO_BUFFER_H__ */

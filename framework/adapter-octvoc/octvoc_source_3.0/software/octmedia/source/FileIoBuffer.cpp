/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           FileIoBuffer.cpp

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:    Class

This section defines the intent of the file.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 38827 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/

#include "../_include/_MediaStreamEngine.h"
#include "../_include/_FileIoBuffer.h"

#include <errno.h>
#include <sys/stat.h>

using namespace Octasic::Media;


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       CFileIoBuffer
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CFileIoBuffer::CFileIoBuffer( void ) : 
    CCircBuffer(
		cFILEIO_BUFFER_MEMORY_SIZE, 
		m_abyFileIoBufferMemory,
		cFILEIO_BUFFER_MAX_LEVEL_PERCENT,
		cFILEIO_BUFFER_MIN_LEVEL_PERCENT), 
	m_ulFileSize(0), 
	m_hFile(NULL),
	m_byCurWritePtrOfNewFile(NULL), 
	m_byLastWritePtrOfNewFile(NULL)
{ 

    m_pfnOpen   = NULL; 
    m_pfnClose  = NULL; 
    m_pfnRead   = NULL; 
    m_pfnWrite  = NULL; 
    m_pfnStat   = NULL;  

    m_bUserDataHandler = cOCT_FALSE;

    return; 

}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ~CFileIoBuffer
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CFileIoBuffer::~CFileIoBuffer() 
{ 
    CloseFile();
    return; 
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       OpenFile
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CFileIoBuffer::OpenFile(tOCT_UINT8 * f_szPathAndFileName, 
                                    eFILE_IO_OPEN_MODE f_ulOpenMode ) 
{
    char szOpenMode[5] = "rb";

    if( f_ulOpenMode == eFILE_IO_OPEN_MODE_WRITE )
    {
        /* Erase file if exist */
        strcpy( szOpenMode, "wb" );
    } 
    else if( f_ulOpenMode == eFILE_IO_OPEN_MODE_READ_WRITE )
    {
        /* append/modify existing file */
        strcpy( szOpenMode, "r+b" );
    }
        

    /* If a file was already open close it */
    if( m_hFile ) {

        if(f_szPathAndFileName == NULL )
            f_szPathAndFileName = (tOCT_UINT8*)&m_szFileName[0];
     
        CloseFile();
    }

    /*Verify that path and file name parameter is set */    
	if(f_szPathAndFileName == NULL )
	{
        return cOCTMEDIA_FSE_RC_OS_ERROR_CANNOT_OPEN_FILE;
    }


    /* Open the file */
	m_hFile = m_pfnOpen((tOCT_INT8*)f_szPathAndFileName, szOpenMode );
	if(NULL == m_hFile) 
    {
        if( errno == EMFILE )
            return cOCTMEDIA_FSE_RC_OS_ERROR_TOO_MANY_FILE_OPEN;
   		return cOCTMEDIA_FSE_RC_OS_ERROR_CANNOT_OPEN_FILE;
	}

    /* Save the path and file name if a valid file can be found */
    strcpy(m_szFileName, reinterpret_cast<char *>(f_szPathAndFileName));

    /* Retrieve the number of bytes into the file */

    struct stat FileStat;

    m_pfnStat((tOCT_INT8*)m_szFileName , &FileStat );
    m_ulFileSize = FileStat.st_size;

    m_ulFilePosition    = 0;   

  	return cOCTMEDIA_FSE_RC_OK;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       CloseFile
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CFileIoBuffer::CloseFile() 
{
	if(m_hFile)
	{
		m_pfnClose(m_hFile);
		m_hFile             = NULL;
		m_ulFileSize        = 0;
        m_ulFilePosition    = 0;
	}

    //! \todo With playlist bigger then 1 we cannot flush the FileIoBuffer at CloseFile fct

    /* Flush the circular buffer */
    Flush();
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       IsFileCompleted
*                   
*   Description:    Is the current file processed by the file IO buffer completed?
*
*   Return:         1 indicates that the current file is completed
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_BOOL32 CFileIoBuffer::IsFileCompleted( void )
{ 
    //! \todo This function has to be review when playlist is bigger then 1
	if(0 == GetLevelInBytes())
	{
        return (m_ulFileSize == m_ulFilePosition);
    }

    return FALSE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       SetParentMso
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CFileIoBuffer::SetParentMso(CMediaStream * fi_poParentMso)
{
    m_poParentMso = fi_poParentMso;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       SetDataHandlers
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CFileIoBuffer::SetDataHandlers( tOCTMEDIA_FSE_IO_HANDLER * fi_pDataHandlers )
{
    
    if( fi_pDataHandlers->pfnOpen  && 
        fi_pDataHandlers->pfnClose &&
        fi_pDataHandlers->pfnWrite &&
        fi_pDataHandlers->pfnRead  &&
        fi_pDataHandlers->pfnStat  )
    {
        m_pfnOpen   = fi_pDataHandlers->pfnOpen;
        m_pfnClose  = fi_pDataHandlers->pfnClose;
        m_pfnRead   = fi_pDataHandlers->pfnRead;
        m_pfnWrite  = fi_pDataHandlers->pfnWrite;
        m_pfnStat   = fi_pDataHandlers->pfnStat;
		
		m_bUserDataHandler = cOCT_TRUE;

    } else {

        m_pfnOpen   = (tPFN_OCTMEDIA_FSE_FOPEN)  fopen;
        m_pfnClose  = (tPFN_OCTMEDIA_FSE_FCLOSE) fclose;
        m_pfnRead   = (tPFN_OCTMEDIA_FSE_FREAD_FWRITE) fread;
        m_pfnWrite  = (tPFN_OCTMEDIA_FSE_FREAD_FWRITE) fwrite;
        m_pfnStat   = (tPFN_OCTMEDIA_FSE_STAT) stat;

		m_bUserDataHandler = cOCT_FALSE;
    }
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       FileToBufferTransfer
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CFileIoBuffer::FileToBufferTransfer() 
{
	tOCT_UINT32             ulReadLength;
    tOCT_UINT32             ulTransferSize;
	tOCT_SEGMENT_DESCRIPTOR tSegDesc;

    //! \todo should this function return the number of bytes read.
    //! \todo should we be able to set the number of byte to read from the file by a parameter

	/* Is file opened? */
	if(m_hFile)
	{
		/* Get memory available for buffering */
        GetFreeSegmentDescriptor( &tSegDesc );

        /* Get the number of bytes left to read into the file */
        ulTransferSize = ( m_ulFileSize - m_ulFilePosition );

		if((tSegDesc.ulSize > 0) || (ulTransferSize > 0))
		{
			/* Read from file and write directly to buffer*/
			ulReadLength = m_pfnRead(   tSegDesc.pbyBuffer,
						                sizeof(tOCT_UINT8),
						                MIN(tSegDesc.ulSize, ulTransferSize),
						                m_hFile );
			CommitWritePtr(ulReadLength);

            /* Increase file position */
            m_ulFilePosition += ulReadLength;

			/* log message */
			m_poParentMso->Log(eLOG_MSO_FILE_IO_STATE_STATUS,
				"MSO type: Player | Index: %03d | File IO Buffer | File size: %d | Bytes left: % d | Space available: %d | Read length: %d",
				m_poParentMso->GetMsoArrayIdx(),
				m_ulFileSize,
				ulTransferSize,
				tSegDesc.ulSize,
				ulReadLength);
		}
	}
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       BufferToFileTransfer
*                   
*   Description:    
*
*   Return:         The number of bytes written to disk
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CFileIoBuffer::BufferToFileTransfer( bool f_bForce ) 
{
	tOCT_UINT32             ulWriteLength;
    tOCT_UINT32             ulTransferSize = 0;
    tOCT_UINT32             ulNbBytesSaved = 0;
	tOCT_SEGMENT_DESCRIPTOR tSegDesc;

    //! \todo should this function return the number of bytes read.
    //! \todo should we be able to set the number of byte to read from the file by a parameter

	/* Is file opened? */
	if(m_hFile)
	{
         
        
        if( f_bForce != cOCT_TRUE )
        {
            /* If Nothing to process return */
            if( IsBufferLevelBelowMinLevel() )
                return ulTransferSize;
        }

        /* Get to total number of bytes that can be saved into file */    
        ulTransferSize = GetLevelInBytes();
            
	        
        /* Get the first contigeous data chunk*/
        GetDataSegmentDescriptor( &tSegDesc, ulTransferSize );
        
        if( tSegDesc.ulSize > ulTransferSize )
            tSegDesc.ulSize = ulTransferSize;

        /* Write to file*/
		ulWriteLength = m_pfnWrite(  tSegDesc.pbyBuffer,
					                sizeof(tOCT_UINT8),
                                    tSegDesc.ulSize,
						                m_hFile );
		/*Free read memory*/
        UpdateReadPtr(ulWriteLength);

        ulNbBytesSaved = ulWriteLength;

        if( ulNbBytesSaved != ulTransferSize )
        { 
            ulTransferSize -= ulNbBytesSaved;
            	
            GetDataSegmentDescriptor( &tSegDesc, ulTransferSize );

            if( tSegDesc.ulSize > ulTransferSize )
                tSegDesc.ulSize = ulTransferSize;
        
            /* Read from file and write directly to buffer*/
		    ulWriteLength = m_pfnWrite(  tSegDesc.pbyBuffer,
						            sizeof(tOCT_UINT8),
                                    tSegDesc.ulSize,
						            m_hFile );

            ulNbBytesSaved += ulWriteLength;
    		
            UpdateReadPtr(ulWriteLength);

            mMEDIA_DEBUG_ASSERT( ulWriteLength == ulTransferSize );

        }

        /* Increase file position */
        m_ulFilePosition += ulTransferSize;

		/* log message */
		m_poParentMso->Log(eLOG_MSO_FILE_IO_STATE_STATUS,
			"MSO type: Recorder | Index: %03d | File IO Buffer | File size: %d | Bytes left: % d | Space available: %d | Read length: %d",
			m_poParentMso->GetMsoArrayIdx(),
			m_ulFileSize,
			ulTransferSize,
			tSegDesc.ulSize,
			ulWriteLength);
    }

    return ulNbBytesSaved;
	
}

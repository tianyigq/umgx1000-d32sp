/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           MediaStreamRecorder.cpp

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
#include "../_include/_MediaStreamFileParserYuv.h"
#include "../_include/_MediaStreamFileParserH264.h"
#include "../_include/_MediaStreamFileParserH263.h"
#include "../_include/_MediaStreamFileParserMPEG4.h"
#include "../_include/_MediaStreamPacketVideo.h"
#include "../_include/_MediaStreamPacketAudio.h"
#include "../_include/_MediaStreamPacketYuv.h"
#include "../_include/_MediaStreamPacketH264.h"
#include "../../include/vocallo/octvc1_macro.h"

using namespace Octasic::Media;


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       MediaStreamRecorder
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMediaStreamRecorder::CMediaStreamRecorder()
{ 
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );
    strcpy( (char*)m_tRecordFile.MediaFile.szFileName , "out.pcm" );
    m_tRecordFile.MediaFile.ulFileType = cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_ALAW;

    /* initialize the File IO Buffer */
	{
		/* hook the File IO Buffer to this parent MSO */
		m_oFileIoBuffer.SetParentMso(this);

		/* set log service */
		m_oFileIoBuffer.SetLogOutput(this->GetLogOutput());
		m_oFileIoBuffer.SetLogMask(this->GetLogMask());
	}
    m_eFileIoProcessState = eMSO_PROCESS_STATE_INIT;
    
    /*Set the new sequence flags*/
    for(int i = 0; i< cOCTMEDIA_FSE_AUDIO_MAX_TRACK;i++)
		m_aoAudioTrackBuffer[i].SetNewSequenceFlag(TRUE);
	
	m_oVideoTrackBuffer.SetNewSequenceFlag(TRUE);

	m_ulEofStartTimeout = 0;
	
    return; 
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       Destructor
*                   
*   Description:    
*
*   Return:         N/A
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMediaStreamRecorder::~CMediaStreamRecorder()
{ 
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );
    return; 
}
   

/*-------------------------------------------------------------------------------------
    RECORDER MODIFY
-------------------------------------------------------------------------------------*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       Record
*                   
*   Description:    
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamRecorder::SetMediaFile(tOCTMEDIA_FSE_RECORDFILE * fi_tRecordFile)
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );
	m_tRecordFile.MediaFile	=	fi_tRecordFile->MediaFile;
	m_tRecordFile.ulHeight	=	fi_tRecordFile->ulHeight;
	m_tRecordFile.ulWidth	=	fi_tRecordFile->ulWidth;
}


/*-------------------------------------------------------------------------------------
    RECORDER INFO
-------------------------------------------------------------------------------------*/
void CMediaStreamRecorder::GetMediaFile(tOCTMEDIA_FSE_RECORDFILE * fo_tMediaFile)
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );
	fo_tMediaFile->MediaFile		=	m_tRecordFile.MediaFile;
	fo_tMediaFile->ulHeight			=	m_tRecordFile.ulHeight;
	fo_tMediaFile->ulWidth			=	m_tRecordFile.ulWidth;
}


/*-------------------------------------------------------------------------------------
    THREADS PROCESSING
-------------------------------------------------------------------------------------*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ProcessFileIO
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMediaStreamRecorder::ProcessFileIO()
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );
    tOCT_UINT32 ulRc;
    eMSO_PROCESS_STATE eCurrentState = m_eFileIoProcessState;
    
	/* File IO Finite State Machine (FSM) */
    switch(m_eFileIoProcessState)
    {
    case eMSO_PROCESS_STATE_INIT:
    {
		
		if(  m_ePacketProcessState != eMSO_PROCESS_STATE_IDLE )
        {
            /*Packet State Machine\nis no more in IDLE state*/
            m_eFileIoProcessState = eMSO_PROCESS_STATE_OPEN;
        } 
		break;
    }
    case eMSO_PROCESS_STATE_OPEN:
        {
            m_oFileIoBuffer.SetDataHandlers( &m_tRecordFile.MediaFile.IoHandlers );

		    ulRc = m_oFileIoBuffer.OpenFile( m_tRecordFile.MediaFile.szFileName, eFILE_IO_OPEN_MODE_WRITE );
            if( ulRc )
            {
                /*Unable to\nopen the file*/
                m_eFileIoProcessState = eMSO_PROCESS_STATE_ERROR;

                PostErrorEvent( ulRc );

            } 
            else
            {
                /*File is open*/
                m_eFileIoProcessState = eMSO_PROCESS_STATE_IDLE;
            }
		}
		break;
    case eMSO_PROCESS_STATE_IDLE:
        {
            /* Start creating file when then T2 has been activated */
            if( m_ePacketProcessState == eMSO_PROCESS_STATE_READ_WRITE )
            {
	        	/* read from buffer and write to file */
	        	m_oFileIoBuffer.BufferToFileTransfer();
	        	
	        	/*Wait Packet Proccess start \n (T2 signal) */
	        	m_eFileIoProcessState = eMSO_PROCESS_STATE_READ_WRITE;
            }
        }
        break;
    case eMSO_PROCESS_STATE_READ_WRITE:
        {
            if( m_ePacketProcessState == eMSO_PROCESS_STATE_UPDATE_FILE_HEADER)
            {
                 /*T2 signal state\nupdate file header*/
                 m_eFileIoProcessState = eMSO_PROCESS_STATE_FILE_COMPLETED;
            } 

            Log(eLOG_MSO_FILE_IO_STATE_BUFFER_FULLNESS,
		        "MSO type: Recorder | Index: %03d | File Io Buffer | File Io buffer %d/%d",
                GetMsoArrayIdx(),
		        m_oFileIoBuffer.GetLevelInBytes(),
		        m_oFileIoBuffer.GetSizeInBytes() );
    
            /* read from buffer and write to file */
            tOCT_UINT32 ulNbBytesWriteToDisk = m_oFileIoBuffer.BufferToFileTransfer( m_ePacketProcessState == eMSO_PROCESS_STATE_SEARCH_EOF );

            if( ulNbBytesWriteToDisk )
        	{
		        GetLog( eLOG_MSO_FILE_IO_STATE_STATUS )
			        << "MSO type: Recorder | Index: " << GetMsoArrayIdx()
			        << " | Nb byte write to disk: " << ulNbBytesWriteToDisk << endl;
		        ReleaseLog(eLOG_MSO_FILE_IO_STATE_STATUS);
            }



        }
        break;
    case eMSO_PROCESS_STATE_FILE_COMPLETED:
        {
            if( m_ePacketProcessState == eMSO_PROCESS_STATE_IDLE )
            {
                m_oFileIoBuffer.CloseFile();
                /*T2 Signal State\nIdle*/
                m_eFileIoProcessState = eMSO_PROCESS_STATE_INIT;
            }
        }
        break;
    case eMSO_PROCESS_STATE_ERROR:
        {
            mMEDIA_DEBUG_ASSERT(0);
        }
    default:
        /* Error */
        break;

    } /* END switch(m_eFileIoProcessState) */

    	/* Log message */
    if(eCurrentState != m_eFileIoProcessState)
	{
		GetLog(eLOG_MSO_PACKET_IO_STATE_PROCESS_NEW_STATE)
			<< "MSO type: Recorder | Index: " << GetMsoArrayIdx()
			<< " | Process: File IO | New state: " << mOCTMEDIA_FSE_LIB_MSO_STATE2STRING(m_eFileIoProcessState) << endl;
		ReleaseLog(eLOG_MSO_PACKET_IO_STATE_PROCESS_NEW_STATE);
	}

	return cOCTVC1_RC_OK;

}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ProcessPacketIO
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMediaStreamRecorder::ProcessPacketIO()
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );
    tOCT_UINT32 ulRc = cOCTVC1_RC_OK;
    tOCT_UINT32 i;
    eMSO_PROCESS_STATE eCurrentState  = m_ePacketProcessState;
    eMSO_ACTIONS       eCurrentAction = m_eActualAction;

	/* Process Request Queue of command */
    if(m_eRequestedAction == m_eActualAction)
    {
        /* We are in steady mode we can process a new cmd */
		        
        /* Get InputCmd in API cmd FIFO */
        if(!QueueReqActionIsEmpty())
        {
            m_eRequestedAction = QueueReqActionGet();

			/* log message */
			GetLog(eLOG_MSO_PACKET_IO_STATE_PROCESS_REQUEST_ACTION)
				<< "MSO type: Recorder | Index: " << GetMsoArrayIdx()
				<< " | Process: Packet IO | Queue size: " << QueueReqActionSize() << " | Reading Request Queue" << endl
				<< "\t---> Requested action: " << mOCTMEDIA_FSE_LIB_MSO_ACTION2STRING(m_eRequestedAction) << endl;
			ReleaseLog(eLOG_MSO_PACKET_IO_STATE_PROCESS_REQUEST_ACTION);

        }
    }
    
    /* New Request command to process? */
    if(m_eRequestedAction != m_eActualAction)
    {
		/* log message */
		GetLog(eLOG_MSO_PACKET_IO_STATE_PROCESS_REQUEST_ACTION)
			<< "MSO type: Recorder | Index: " << GetMsoArrayIdx()
			<< " | Process: Packet IO | Queue size: " << QueueReqActionSize() << endl
			<< "\t---> Requested action: " << mOCTMEDIA_FSE_LIB_MSO_ACTION2STRING(m_eRequestedAction) << endl
			<< "\t---> Actual    action: " << mOCTMEDIA_FSE_LIB_MSO_ACTION2STRING(m_eActualAction) << endl
			<< "\t---> Current   state:  " << mOCTMEDIA_FSE_LIB_MSO_STATE2STRING(m_ePacketProcessState) << endl;
		ReleaseLog(eLOG_MSO_PACKET_IO_STATE_PROCESS_REQUEST_ACTION);
    }

	/* Packet IO Finite State Machine (FSM) */
    switch(m_ePacketProcessState)
    {
        case eMSO_PROCESS_STATE_IDLE:
        {
           	switch(m_eRequestedAction)
			{
			case eMSO_ACTION_NONE:
            case eMSO_ACTION_RECORD_INIT:
            case eMSO_ACTION_STOP:

                m_eActualAction         = m_eRequestedAction;
                break;
             
            case eMSO_ACTION_RECORD:
            	/*RECORD*/
                m_ePacketProcessState   = eMSO_PROCESS_STATE_OPEN;
                m_eActualAction         = m_eRequestedAction;
                
                /*Set the new sequence flags*/
				for(i = 0; i< cOCTMEDIA_FSE_AUDIO_MAX_TRACK;i++)
					m_aoAudioTrackBuffer[i].SetNewSequenceFlag(TRUE);
					
				m_oVideoTrackBuffer.SetNewSequenceFlag(TRUE);
				
                break;
			default:
				mMEDIA_DEBUG_ASSERT(0);
				break;
            }
        }
        break;
        case eMSO_PROCESS_STATE_OPEN:

			/*Allocate proper parser and packetizer */
			ulRc = AttachParserAndPacketizer();
	        if( ulRc )
            {
				/* File unsupported */
                m_ePacketProcessState = eMSO_PROCESS_STATE_ERROR;
                Log( eLOG_MSO_ERROR_FILETYPE_NOT_SUPPORTED,
						"MSO type: Recorder | Index: %03d | Process: Packet IO | File not supported ",
						GetMsoArrayIdx());

				break;
			}

			mMEDIA_DEBUG_ASSERT( m_poAudioPacketizer != NULL || m_poVideoPacketizer != NULL );

            if( m_eRequestedAction == eMSO_ACTION_RECORD )
            {
                /*Parser and Paketiser allocation done */
                m_ePacketProcessState   = eMSO_PROCESS_STATE_READ_WRITE;
                m_eActualAction         = m_eRequestedAction;
                m_bFileIoNeedSignaling  = TRUE;
            }
            break;
        case eMSO_PROCESS_STATE_READ_WRITE:

			if( m_poAudioPacketizer == NULL && m_poVideoPacketizer == NULL )
			{
				/*Avoid infinit loop */
				mMEDIA_DEBUG_ASSERT( 0 );
				/* No packetizer */
				m_ePacketProcessState = eMSO_PROCESS_STATE_ERROR;
				break;

			} else {

	            /* Read input fifos and build the output container file */
		        DepacketizeAndWriteContainer();
			}

            if(m_eRequestedAction == eMSO_ACTION_STOP )
            {
                /*STOP*/
                m_ePacketProcessState = eMSO_PROCESS_STATE_SEARCH_EOF;
            }

            if( m_eFileIoProcessState == eMSO_PROCESS_STATE_ERROR )
            {
                /*Error in\nfile IO thread*/
                m_ePacketProcessState = eMSO_PROCESS_STATE_ERROR;
            }

            break;
        case eMSO_PROCESS_STATE_SEARCH_EOF:
			//! \todo Syncronize voice and video

			if( m_ulEofStartTimeout == 0 )
			{
				/* Initialise timer for END OF FRAME timeout */
				m_ulEofStartTimeout = MediaOsGetTimeMs();
				m_ulNbRunDuringTimeout = 1;
			} 

			/* Verify timeout */
			{
				tOCT_INT32 ulDeltaTime = MediaOsGetTimeMs() - m_ulEofStartTimeout;
				m_ulNbRunDuringTimeout++;
				if( ABS( ulDeltaTime ) > cMEDIA_STREAM_ENGINE_WAIT_TIME_EOF )
				{
					tOCT_INT32 ulAudioTrackBufferLevelInBytes	= m_aoAudioTrackBuffer[0].GetLevelInBytes();
					tOCT_INT32 ulVideoTrackBufferLevelInBytes	= m_oVideoTrackBuffer.GetLevelInBytes();
					tOCT_INT32 ulFileIoBufferLevelInBytes		= m_oFileIoBuffer.GetLevelInBytes();
					if( ulAudioTrackBufferLevelInBytes ||
						ulVideoTrackBufferLevelInBytes ||
						ulFileIoBufferLevelInBytes	)
					{
						/*Timeout*/
						Log(eLOG_MSO_ERROR_WAITING_EOF_TIMEOUT,
							"MSO type: Recorder | Index: %03d | EOF Timeout | Audio track buffer Level %d/%d",
							GetMsoArrayIdx(),
							ulAudioTrackBufferLevelInBytes,
							m_aoAudioTrackBuffer[0].GetSizeInBytes() );

						Log(eLOG_MSO_ERROR_WAITING_EOF_TIMEOUT,
							"MSO type: Recorder | Index: %03d | EOF Timeout | Video track buffer Level %d/%d",
							GetMsoArrayIdx(),
							ulVideoTrackBufferLevelInBytes,
							m_oVideoTrackBuffer.GetSizeInBytes() );

						Log(eLOG_MSO_ERROR_WAITING_EOF_TIMEOUT,
							"MSO type: Recorder | Index: %03d | EOF Timeout | FileIoBuffer level %d/%d",
							GetMsoArrayIdx(),
							ulFileIoBufferLevelInBytes,
							m_oFileIoBuffer.GetSizeInBytes() );
					}
					
					
					if( m_bSampleComplete == FALSE )
					{
						/* Force Chunk/Sample completion */
						DepacketizeAndWriteContainer( TRUE );
						mMEDIA_DEBUG_ASSERT( m_bSampleComplete == TRUE );
					}
					if( m_bSampleComplete                 == TRUE &&
						m_oFileIoBuffer.GetLevelInBytes() == 0    )
					{
						m_ePacketProcessState = eMSO_PROCESS_STATE_UPDATE_FILE_HEADER;
					}

				} else {

					DepacketizeAndWriteContainer();

					if(	m_aoAudioTrackBuffer[0].GetLevelInBytes() == 0    &&
						m_oVideoTrackBuffer.GetLevelInBytes()     == 0    &&
						m_oFileIoBuffer.GetLevelInBytes()		  == 0    &&
						m_bSampleComplete                         == TRUE )
					{
						m_ePacketProcessState = eMSO_PROCESS_STATE_UPDATE_FILE_HEADER;
					}
				} 
			}
			
		
			if(	m_ePacketProcessState == eMSO_PROCESS_STATE_UPDATE_FILE_HEADER )
			{
				/*Reset timout */
				m_ulEofStartTimeout		= 0;
				m_ulNbRunDuringTimeout	= 0;

	            /* flush all data not used comming from network */
                m_oVideoTrackBuffer.Flush();
                for(i = 0;  i < cOCTMEDIA_FSE_AUDIO_MAX_TRACK; i++ )
                {
                    m_aoAudioTrackBuffer[0].Flush();
                }
			}
            break;
        case eMSO_PROCESS_STATE_UPDATE_FILE_HEADER:

            if( m_eFileIoProcessState == eMSO_PROCESS_STATE_FILE_COMPLETED )
            {
                mMEDIA_DEBUG_ASSERT( m_oFileIoBuffer.GetLevelInBytes() == 0 );
                
                 /* Open or Reopen the file to update the header */
                ulRc = m_oFileIoBuffer.OpenFile( NULL, eFILE_IO_OPEN_MODE_READ_WRITE );
                if( ulRc )
                {
                   /*Unable to\nopen the file*/
                    m_ePacketProcessState = eMSO_PROCESS_STATE_ERROR;

                    PostErrorEvent( ulRc );

                    break;
                }                    

                /* Write the header into the buffer */
                if( m_poFileParser )
                {

                    ulRc = m_poFileParser->WriteHeader(  m_aoRemote, 
                                                         cOCTMEDIA_FSE_AUDIO_MAX_REMOTE + cOCTMEDIA_FSE_VIDEO_MAX_REMOTE,
                                                         TRUE ); //Update Size
                }
                else
                {
                    mMEDIA_DEBUG_ASSERT( 0 );
                    ulRc = (tOCT_UINT32)~cOCTMEDIA_FSE_RC_OK;
                }
            
                if( ulRc )
                {
                    /*Error writing\nthe file header*/
                    m_ePacketProcessState = eMSO_PROCESS_STATE_ERROR;

                    PostErrorEvent( ulRc );
                    
                    break;
                }                    
                
                /* Update header in the file */
                m_oFileIoBuffer.BufferToFileTransfer( cOCT_TRUE );

                /* Close the file */
                m_oFileIoBuffer.CloseFile();
 

                mMEDIA_DEBUG_ASSERT( m_oFileIoBuffer.GetLevelInBytes() == 0 );

                DetachParserAndPacketizer();

                /*Update header */
                //! \todo Close file and update header
                

                /* File completed*/
                m_ePacketProcessState   = eMSO_PROCESS_STATE_IDLE;
                m_eActualAction         = m_eRequestedAction;
                m_bFileIoNeedSignaling  = TRUE;
            } 
            break;

        case eMSO_PROCESS_STATE_ERROR:

            DetachParserAndPacketizer();

            m_eRequestedAction      = eMSO_ACTION_NONE;
            m_eActualAction         = eMSO_ACTION_NONE;
            
            /*System reinitialized*/
            m_ePacketProcessState   = eMSO_PROCESS_STATE_IDLE;
            m_eFileIoProcessState   = eMSO_PROCESS_STATE_IDLE;

            m_oVideoTrackBuffer.Flush();
            for( i = 0;  i < cOCTMEDIA_FSE_AUDIO_MAX_TRACK; i++ )
            {
                m_aoAudioTrackBuffer[0].Flush();
            }
            m_oFileIoBuffer.CloseFile();
            break;
        default:
            break;

    } /* END switch(m_ePacketProcessState) */


    /* Log message */
	{
		if(eCurrentAction != m_eActualAction)
		{
			GetLog(eLOG_MSO_PACKET_IO_STATE_PROCESS_NEW_ACTION)
				<< "MSO type: Recorder | Index: " << GetMsoArrayIdx()
				<< " | Process: Packet IO | Queue size: " << QueueReqActionSize()
				<< " | New action: " << mOCTMEDIA_FSE_LIB_MSO_ACTION2STRING(m_eActualAction) << endl;
			ReleaseLog(eLOG_MSO_PACKET_IO_STATE_PROCESS_NEW_ACTION);
		}

		if(eCurrentState != m_ePacketProcessState)
		{
			GetLog(eLOG_MSO_PACKET_IO_STATE_PROCESS_NEW_STATE)
				<< "MSO type: Recorder | Index: " << GetMsoArrayIdx()
				<< " | Process: Packet IO | Queue size: " << QueueReqActionSize()
				<< " | New state: " << mOCTMEDIA_FSE_LIB_MSO_STATE2STRING(m_ePacketProcessState) << endl;
			ReleaseLog(eLOG_MSO_PACKET_IO_STATE_PROCESS_NEW_ACTION);
		}
	}
    return cOCTVC1_RC_OK;

}
/*-------------------------------------------------------------------------------------
    SIGNALING AND PROCESSING CONDITIONS
-------------------------------------------------------------------------------------*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       IsFileIoInTransitionState
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

bool CMediaStreamRecorder::IsFileIoInTransitionState( void )
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );
    bool bMsoInTransitState;

    /* If the MSO is in a transitory state, there is no need to sleep, 
	 * we should complete the transition to a stable state 
	 */
	bMsoInTransitState = !( m_eFileIoProcessState == eMSO_PROCESS_STATE_IDLE || 
	                        m_eFileIoProcessState == eMSO_PROCESS_STATE_READ_WRITE );

    return bMsoInTransitState;

}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       IsPacketIoInTransitionState
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

bool CMediaStreamRecorder::IsPacketIoInTransitionState( void )
{
   mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );
   return !(    m_ePacketProcessState == eMSO_PROCESS_STATE_IDLE        || 
                m_ePacketProcessState == eMSO_PROCESS_STATE_READ_WRITE  );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       IsFileIoSignalRequired
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
bool CMediaStreamRecorder::IsFileIoSignalRequired( void ) 
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );

    bool bFileIoSignal      = FALSE;

    if( m_ePacketProcessState == eMSO_PROCESS_STATE_SEARCH_EOF ) 
    {
		bool bDataLeftInTrackBuffer = false;
		for( int i = 0;  i < cOCTMEDIA_FSE_AUDIO_MAX_TRACK; i++ )
		{
			bDataLeftInTrackBuffer |= ( m_aoAudioTrackBuffer[i].GetLevelInBytes() != 0 );
		}
		bDataLeftInTrackBuffer	|= ( m_oVideoTrackBuffer.GetLevelInBytes() != 0 );

        bFileIoSignal		|=  ( m_oFileIoBuffer.GetLevelInBytes() != 0	&&  
								( bDataLeftInTrackBuffer			== false ) );

    } else if ( m_ePacketProcessState == eMSO_PROCESS_STATE_UPDATE_FILE_HEADER ) {

        bFileIoSignal = TRUE;

	} else {

		bFileIoSignal			= m_bFileIoNeedSignaling;
	    m_bFileIoNeedSignaling  = FALSE;

		bFileIoSignal		    |= m_oFileIoBuffer.IsBufferLevelAboveMaxLevel();
	}

    return bFileIoSignal;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       IsPacketIoSignalRequired
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
bool CMediaStreamRecorder::IsPacketIoSignalRequired( void ) 
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );
    bool bSignalRequired = false;

    for( int i = 0;  i < cOCTMEDIA_FSE_AUDIO_MAX_TRACK; i++ )
    {
        bSignalRequired |= m_aoAudioTrackBuffer[0].IsBufferLevelAboveMaxLevel();
    }
    bSignalRequired |= (m_oVideoTrackBuffer.IsBufferLevelAboveMaxLevel());


    if( m_ePacketProcessState == eMSO_PROCESS_STATE_SEARCH_EOF && 
        m_ePacketProcessState == eMSO_PROCESS_STATE_UPDATE_FILE_HEADER ) 
    {
        bSignalRequired = true;
    }
    
    return bSignalRequired;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       IsFileIoSignalRequired
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
bool CMediaStreamRecorder::IsMsoNeedsProcessing( void ) 
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );
    bool    bMsoNeedProcessing = false;
  
    if( m_ePacketProcessState == eMSO_PROCESS_STATE_IDLE )
        return false;

    for( int i = 0;  i < cOCTMEDIA_FSE_AUDIO_MAX_TRACK; i++ )
    {
        bMsoNeedProcessing |= !m_aoAudioTrackBuffer[i].IsBufferLevelBelowMinLevel();
    }
    bMsoNeedProcessing |= !m_oVideoTrackBuffer.IsBufferLevelBelowMinLevel();

	
	if( m_ePacketProcessState == eMSO_PROCESS_STATE_SEARCH_EOF ) 
	{
		for( int i = 0;  i < cOCTMEDIA_FSE_AUDIO_MAX_TRACK; i++ )
		{
			bMsoNeedProcessing |= (m_aoAudioTrackBuffer[i].GetLevelInBytes() != 0 );
		}
		bMsoNeedProcessing	|=  (m_oVideoTrackBuffer.GetLevelInBytes() != 0);
	}

    return bMsoNeedProcessing;
}


/*-------------------------------------------------------------------------------------
    DEPACKETIZATION
-------------------------------------------------------------------------------------*/
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       SavePkt
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMediaStreamRecorder::SavePkt(
	tOCT_UINT8                    * f_abyBuffer, 
    tOCT_UINT32                     f_ulBufferSize,  
    tOCTMEDIA_FSE_TRACK_TYPE_ENUM   f_ulTrackType,
    tOCTMEDIA_FSE_TRACK_ID          f_ulTrackId )
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );

	tTRACK_FIFO_HEADER TrackHeader;
	tOCT_UINT32        ulNbBytesWritten			= 0;  
    tOCT_UINT32      *   pulRxPktCnt			= NULL;  
	tOCT_UINT32      *   pulInvalidPktSeqNumCnt = NULL;  
    CTrackBuffer * pTrackBuffer = NULL;

    mMEDIA_DEBUG_ASSERT(0 == f_ulTrackId);

	/* Fill the track header */
    TrackHeader.ulMagicHeader = mOCT_MAGIC_TAG('T','R','A','C');
    TrackHeader.ulTimestampS  = 0;
    TrackHeader.ulTimestampUs = 0;
    TrackHeader.usSequence    = 0;
    TrackHeader.bSequenceJmp  = 0;
    TrackHeader.bMarkerFlag   = 0;							// Not used for now
    TrackHeader.bResyncFlag   = 0;							// Not used for now

    TrackHeader.ulSize        = f_ulBufferSize;

    /* Select appropriate track buffer */
    if(cOCTMEDIA_FSE_TRACK_TYPE_ENUM_VIDEO == f_ulTrackType)
    {
        mMEDIA_DEBUG_ASSERT(0 == f_ulTrackId);
        if(0 != f_ulTrackId)
		{
			//! \todo return "wrong ID return code" */
            return cOCTVC1_RC_OK;
		}
        
        pTrackBuffer			 = &m_oVideoTrackBuffer;
        pulRxPktCnt				 = &m_ulVideoRxPktCnt;
		pulInvalidPktSeqNumCnt	 = &m_ulInvalidVideoRxPktSeqNumCnt;
	
    } 
    else if(cOCTMEDIA_FSE_TRACK_TYPE_ENUM_AUDIO == f_ulTrackType)
    {
        mMEDIA_DEBUG_ASSERT(f_ulTrackId < cOCTMEDIA_FSE_AUDIO_MAX_TRACK);
        if(f_ulTrackId >= cOCTMEDIA_FSE_AUDIO_MAX_TRACK)
		{
			//! \todo return "wrong ID return code" */
            return cOCTVC1_RC_OK;
		}

        pTrackBuffer			= &m_aoAudioTrackBuffer[f_ulTrackId];
        pulRxPktCnt				= &m_ulAudioRxPktCnt;
		pulInvalidPktSeqNumCnt	= &m_ulInvalidAudioRxPktSeqNumCnt;
    }
	else
	{
        mMEDIA_DEBUG_ASSERT(0);
        return cOCTVC1_RC_OK; 
    }


    /* Verify Sequence Number */
	tOCTVOCNET_PKT_DATA_D_HEADER * pVocnetPktDataDHeader = (tOCTVOCNET_PKT_DATA_D_HEADER *)f_abyBuffer;
    tOCT_UINT32 ulRtp_0                                  = mOCTVC1_SWAP32_IF_LE(pVocnetPktDataDHeader->aulRtp[0]);
    TrackHeader.bMarkerFlag                              = ((ulRtp_0 & (1 << 23)) != 0);    //.bit[23]    = Marker
	TrackHeader.usSequence                               = ulRtp_0 & 0xFFFF;	            //.bits[15:0] = Sequence Number
    tOCT_UINT16                    usLastSequence        = pTrackBuffer->GetSequence();

    if( pVocnetPktDataDHeader->VocNetHeader.hLogicalObj.aulHandle[0] != mOCTVC1_SWAP32_IF_LE(cMEDIA_STREAM_ENGINE_MAGIC_HANDLE) )
    {
        mMEDIA_DEBUG_ASSERT(0);
        return cOCTVC1_RC_OK; //Internal corruption just drop
    }
    
    /* Initial resync */
	if(pTrackBuffer->IsNewSequence() == TRUE)
	{
		usLastSequence = (tOCT_UINT16)(TrackHeader.usSequence - 1);
		pTrackBuffer->SetNewSequenceFlag(FALSE);
	}

    TrackHeader.bSequenceJmp = !(((tOCT_UINT16)(usLastSequence + 1)) == TrackHeader.usSequence);

#ifdef cVERIFY_SEQUENCE
    mMEDIA_DEBUG_ASSERT( TrackHeader.bSequenceJmp == 0 );
#else  // !OCTMEDIA_OPT_ASSERT
	if( TrackHeader.bSequenceJmp )
	{
		/* log message */
		GetLog(eLOG_ENGINE_CAPTURE_THREAD_STATUS)
			<< "MSO type: Recorder | Index: " << GetMsoArrayIdx()
			<< " | MSO: 0x" << hex << this 
			<< " | Sequence jump from " << usLastSequence << " to " << TrackHeader.usSequence << endl;
		ReleaseLog(eLOG_ENGINE_CAPTURE_THREAD_STATUS);

		/* updates statistics */
		(*pulInvalidPktSeqNumCnt)++;
	}
#endif // cVERIFY_SEQUENCE

    /* If a corresponding track buffer is found save the packet*/
    /* Verify that there is enough place before writing the packet */
    if(pTrackBuffer->GetFreeSizeInBytes() <= (f_ulBufferSize + sizeof(tTRACK_FIFO_HEADER)))
    {
        return ((tOCT_UINT32)~cOCTVC1_RC_OK);
    }
    
    /*Update the sequence number*/  
	pTrackBuffer->SetSequence( TrackHeader.usSequence );
	
    TrackHeader.ulTimestampS  = (tOCT_UINT32)((double)MediaOsGetTimeMs())/1000;
    TrackHeader.ulTimestampUs = MediaOsGetTimeUs();
    /* Write packet in buffer (Header + Payload) */
    ulNbBytesWritten = pTrackBuffer->WriteAndCommit((tOCT_UINT8 *)&TrackHeader, sizeof(tTRACK_FIFO_HEADER));
    mMEDIA_DEBUG_ASSERT(ulNbBytesWritten == sizeof(tTRACK_FIFO_HEADER));

    ulNbBytesWritten = pTrackBuffer->WriteAndCommit(f_abyBuffer, f_ulBufferSize);
    mMEDIA_DEBUG_ASSERT(ulNbBytesWritten == f_ulBufferSize);

    /* updates statistics */
	if(ulNbBytesWritten == f_ulBufferSize)
	{
		/*If the packet contain a marker flag, that means we found the end of a frame*/
		if(cOCTMEDIA_FSE_TRACK_TYPE_ENUM_VIDEO == f_ulTrackType && TrackHeader.bMarkerFlag == TRUE)
		{
			m_ulVideoRxFrmCnt++;
		}	
		(*pulRxPktCnt)++;
	}

    return cOCTVC1_RC_OK; 
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       DepacketizeAndWriteContainer
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamRecorder::DepacketizeAndWriteContainer( tOCT_BOOL32 f_bForceEndOfFrame )
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );
    tOCT_SEGMENT_DESCRIPTOR         MemDescriptor;
    tOCT_UINT32                     ulReadSize 	= 0;
    tOCT_UINT32                     ulWriteSize = 0;
    tOCT_BOOL32                     bStartOfChunk = cOCT_TRUE;
    tOCT_BOOL32                     bEndOfChunk   = cOCT_TRUE;


    if( m_bSampleComplete == FALSE )
    {
        /* If in middle of a frame get the rest of the frame first*/
        mMEDIA_DEBUG_ASSERT( m_poPacketizerInUse != 0 );
        if( m_poPacketizerInUse == NULL )
        {
            /*If no packetizer just mark as complete and continue */
            mMEDIA_DEBUG_ASSERT( 0 );
            m_bSampleComplete = TRUE;
            return;
        } 
		else if( f_bForceEndOfFrame == TRUE )
		{
			MemDescriptor.pbyBuffer = NULL;
			MemDescriptor.ulSize	= 0;

			m_poFileParser->WriteFileChunk( &MemDescriptor, m_eDataTypeBeingProcessed, cOCT_FALSE, cOCT_TRUE );

			m_bSampleComplete = TRUE;
			return;
		}

    }
    else
    {
        tOCT_UINT32 ulAudioPktSize = 0; 
        tOCT_UINT32 ulVideoPktSize = 0; 

        if( m_poAudioPacketizer )
            ulAudioPktSize = m_poAudioPacketizer->ReadTrackHeader();
        if( m_poVideoPacketizer )
            ulVideoPktSize = m_poVideoPacketizer->ReadTrackHeader();
        
        if( ulAudioPktSize && ulVideoPktSize )
        {
            /* Chose the older packet */
            if( m_poAudioPacketizer->IsPacketOlderThen( m_poVideoPacketizer ) )
            {
                m_eDataTypeBeingProcessed   = eMEDIA_TYPE_AUDIO;
                m_poPacketizerInUse         = m_poAudioPacketizer;
            } else {
                
                m_eDataTypeBeingProcessed   = eMEDIA_TYPE_VIDEO;
                m_poPacketizerInUse         = m_poVideoPacketizer;
            }

        } else if ( ulVideoPktSize ) {
                m_eDataTypeBeingProcessed   = eMEDIA_TYPE_VIDEO;
                m_poPacketizerInUse         = m_poVideoPacketizer;
        } else {
                m_eDataTypeBeingProcessed   = eMEDIA_TYPE_AUDIO;
                m_poPacketizerInUse         = m_poAudioPacketizer;
        }

        /* No valid packetizer */
       //mMEDIA_DEBUG_ASSERT( m_poPacketizerInUse != NULL );

        if( m_poPacketizerInUse == NULL )
            return;
    }

    Log( eLOG_MSO_PACKET_IO_DEPACKETIZE_AND_WRITE_RECORD,
         "MSO type: Recorder | Index: %03d | Depacketize and Write Container | processing %s data",
		 GetMsoArrayIdx(),
		 m_eDataTypeBeingProcessed == eMEDIA_TYPE_AUDIO ? "AUDIO": "VIDEO" );
    
    /* Read track header */    
    ulReadSize = m_poPacketizerInUse->ReadTrackHeader();
    
    Log(eLOG_MSO_PACKET_IO_DEPACKETIZE_AND_WRITE_RECORD,
        "MSO type: Recorder | Index: %03d | ReadTrackHeader size: %d",
        GetMsoArrayIdx(),
        ulReadSize );

    /*If no packet available, just return */
    if( ulReadSize == 0 )
        return;

	/*Read the network packet following the track header */
    ulReadSize = m_poPacketizerInUse->ReadPacket( &MemDescriptor );
    
    Log(eLOG_MSO_PACKET_IO_DEPACKETIZE_AND_WRITE_RECORD,
        "MSO type: Recorder | Index: %03d | ReadPacket size: %d",
        GetMsoArrayIdx(),
        ulReadSize );
	
    /*If no data, return  */
    if( ulReadSize == 0 )
        return;

    /* Is the last read packet is a beginning and/or end of a frame */
    bStartOfChunk = m_poPacketizerInUse->IsSampleStarting();
    bEndOfChunk   = m_poPacketizerInUse->IsSampleCompleted();

    m_poFileParser->SetDataType( m_poPacketizerInUse->GetPayloadType(), m_eDataTypeBeingProcessed );
    
    Log(eLOG_MSO_PACKET_IO_DEPACKETIZE_AND_WRITE_RECORD,
         "MSO type: Recorder | Index: %03d | Depacketize and Write Container | Nb Bytes read: %d (%s, Start: %s, End: %s )",
		    GetMsoArrayIdx(),
		    MemDescriptor.ulSize,
            m_eDataTypeBeingProcessed == eMEDIA_TYPE_AUDIO ? "AUDIO": "VIDEO",
            bStartOfChunk? "TRUE":"FALSE",
            bEndOfChunk? "TRUE":"FALSE");

    Log(eLOG_MSO_PACKET_IO_DEPACKETIZE_AND_WRITE_RECORD,
		"MSO type: Recorder | Index: %03d | Depacketize and Write Container | Audio track buffer Level %d/%d",
        GetMsoArrayIdx(),
		m_aoAudioTrackBuffer[0].GetLevelInBytes(),
		m_aoAudioTrackBuffer[0].GetSizeInBytes() );

    Log(eLOG_MSO_PACKET_IO_DEPACKETIZE_AND_WRITE_RECORD,
		"MSO type: Recorder | Index: %03d | Depacketize and Write Container | Video track buffer Level %d/%d",
        GetMsoArrayIdx(),
		m_oVideoTrackBuffer.GetLevelInBytes(),
		m_oVideoTrackBuffer.GetSizeInBytes() );

	Log(eLOG_MSO_PACKET_IO_DEPACKETIZE_AND_WRITE_RECORD,
		"MSO type: Recorder | Index: %03d | Depacketize and Write Container | FileIoBuffer level %d/%d",
        GetMsoArrayIdx(),
		m_oFileIoBuffer.GetLevelInBytes(),
		m_oFileIoBuffer.GetSizeInBytes() );

    /* Write file chunk into the container file */
    ulWriteSize = m_poFileParser->WriteFileChunk( &MemDescriptor, m_eDataTypeBeingProcessed, bStartOfChunk, bEndOfChunk );
    if( ulWriteSize == 0 )
        return;

    Log(eLOG_MSO_PACKET_IO_DEPACKETIZE_AND_WRITE_RECORD,
		"MSO type: Recorder | Index: %03d | Depacketize and Write Container | Packet released",
        GetMsoArrayIdx() );
    
    /* The packet has been process, it can be deleted*/
    m_poPacketizerInUse->ReleasePacket();

    
    /* If a complete sample was written, exit this loop
	 */
    m_bSampleComplete = m_poPacketizerInUse->IsSampleCompleted();



}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       AttachParserAndPacketizer
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMediaStreamRecorder::AttachParserAndPacketizer( void )
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );
    if(NULL == m_poFileParser)
    {
        tOCTMEDIA_FSE_FILE_TYPE_ENUM    eFileType = m_tRecordFile.MediaFile.ulFileType;
		tOCT_UINT32 ulPayloadType = cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW;
       
        mMEDIA_DEBUG_ASSERT(cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID != eFileType);

        /* Allocate FileParser for the detected file type */
        switch(eFileType)
        {
        case cOCTMEDIA_FSE_FILE_TYPE_ENUM_AVI:
			m_poFileParser = new CMsoFileParserRiff( &m_oFileIoBuffer );
            break;

        case cOCTMEDIA_FSE_FILE_TYPE_ENUM_WAVE:
            m_poFileParser = new CMsoFileParserWave( &m_oFileIoBuffer );
            break;

        case cOCTMEDIA_FSE_FILE_TYPE_ENUM_PCAP:
            m_poFileParser = NULL; // Not supported
            break;

        case cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_ALAW:
			ulPayloadType = cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW;
            m_poFileParser = new CMsoFileParserRaw(	&m_oFileIoBuffer,
													ulPayloadType );
            break;

        case cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_ULAW:
			ulPayloadType = cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_U_LAW;
            m_poFileParser = new CMsoFileParserRaw(	&m_oFileIoBuffer,
													ulPayloadType);
            break;

        case cOCTMEDIA_FSE_FILE_TYPE_ENUM_YUV:
			m_poFileParser = new CMsoFileParserYuv(	&m_oFileIoBuffer,
													0,
												    m_tRecordFile.ulHeight,
												    m_tRecordFile.ulWidth,
													cOCT_FALSE);
            break;
		
		case cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_H264:
			m_poFileParser = new CMsoFileParserH264( &m_oFileIoBuffer,
													 0 );
            break;
		case cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_H263:
			m_poFileParser = new CMsoFileParserH263( &m_oFileIoBuffer,
													 0 );
            break;
		case cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_MPEG4:
			m_poFileParser = new CMsoFileParserMPEG4( &m_oFileIoBuffer,
													 0 );
            break;
        default:
            m_poFileParser = NULL; // Not supported
            break;
        }

        if( NULL == m_poFileParser )
        {
            return cOCTMEDIA_FSE_RC_PLAYER_FILE_FORMAT_UNSUPPORTED;
        }

        /* Generate file header */
        {
            tOCT_UINT32 ulResult = m_poFileParser->WriteHeader( m_aoRemote, 
                                                                cOCTMEDIA_FSE_AUDIO_MAX_REMOTE + cOCTMEDIA_FSE_VIDEO_MAX_REMOTE );
            if( ulResult )
            {
                /* Cannot generate the requested output for the present remotes
                 */
                delete m_poFileParser;
                m_poFileParser = NULL;
                return cOCTMEDIA_FSE_RC_PLAYER_FILE_FORMAT_UNSUPPORTED;

            }
        }

        /* Allocate packetizer */
        switch(eFileType)
        {
        case cOCTMEDIA_FSE_FILE_TYPE_ENUM_AVI:
			{
				if(m_poFileParser->IsVideoPresent() && m_poFileParser->IsAudioPresent())
				{
					if(NULL == m_poVideoPacketizer)
					{
						m_poVideoPacketizer = new CMsoVideoPacket( &m_oVideoTrackBuffer );
					}

					if(NULL == m_poAudioPacketizer)
					{
						m_poAudioPacketizer = new CMsoAudioPacket( &m_aoAudioTrackBuffer[0] );
					}
				}
				else if(m_poFileParser->IsVideoPresent())
				{
					/* Allocate */
					if(NULL == m_poVideoPacketizer)
					{
						m_poVideoPacketizer = new CMsoVideoPacket( &m_oVideoTrackBuffer );
					}
	                
					/* Dettach audio parser, if any*/
					if(m_poAudioPacketizer)
					{
						delete m_poAudioPacketizer;
						m_poAudioPacketizer = NULL;
					}
				}
				else if(m_poFileParser->IsAudioPresent())
				{
					if(NULL == m_poAudioPacketizer)
					{
						m_poAudioPacketizer = new CMsoAudioPacket( &m_aoAudioTrackBuffer[0] );
					}

					/* Dettach video parser, if any*/
					if(m_poVideoPacketizer)
					{
						delete m_poVideoPacketizer;
						m_poVideoPacketizer = NULL;
					}
				}
            }
            break;
		case cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_ULAW:
        case cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_ALAW:
        case cOCTMEDIA_FSE_FILE_TYPE_ENUM_WAVE:
			{
				if(NULL == m_poAudioPacketizer)
				{
					m_poAudioPacketizer = new CMsoAudioPacket( &m_aoAudioTrackBuffer[0] );
				}

                /* Dettach video parser, if any */
				if(m_poVideoPacketizer)
				{
					delete m_poVideoPacketizer;
					m_poVideoPacketizer = NULL;
				}
			}
            break;

        case cOCTMEDIA_FSE_FILE_TYPE_ENUM_YUV:
			{
				if(NULL == m_poVideoPacketizer)
				{
					m_poVideoPacketizer = new CMsoPacketYuv( &m_oVideoTrackBuffer,
                                                             0,
                                                             m_tRecordFile.ulHeight,
                                                             m_tRecordFile.ulWidth,
															 cOCT_FALSE);
				}
				/* Dettach Audio parser, if any */
				if(m_poAudioPacketizer)
				{
					delete m_poAudioPacketizer;
					m_poAudioPacketizer = NULL;
				}
			}
			break;
		case cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_H264:
			{
				if(NULL == m_poVideoPacketizer)
				{
					m_poVideoPacketizer = new CMsoPacketH264( &m_oVideoTrackBuffer );
				}
				/* Dettach Audio parser, if any */
				if(m_poAudioPacketizer)
				{
					delete m_poAudioPacketizer;
					m_poAudioPacketizer = NULL;
				}
			}
			break;
		case cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_H263:
		case cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_MPEG4:
			{
				if(NULL == m_poVideoPacketizer)
				{
					m_poVideoPacketizer = new CMsoVideoPacket( &m_oVideoTrackBuffer );
				}
				/* Dettach Audio parser, if any */
				if(m_poAudioPacketizer)
				{
					delete m_poAudioPacketizer;
					m_poAudioPacketizer = NULL;
				}
			}
			break;
        case cOCTMEDIA_FSE_FILE_TYPE_ENUM_PCAP:
        default:
			{
				/* Not supported */
				m_poFileParser = NULL;

				return cOCTMEDIA_FSE_RC_PLAYER_FILE_FORMAT_UNSUPPORTED;
			}
            break;

        } /* END switch(eFileType) */

        /* Configure parser */
		{
			if(m_poVideoPacketizer)
			{
				m_poVideoPacketizer->SetPacketizationParam(&m_poFileParser->m_VideoConfig);
			}

			if(m_poAudioPacketizer)
			{
				m_poAudioPacketizer->SetPacketizationParam(&m_poFileParser->m_AudioConfig);
			}
		}

    } /* END if((NULL == m_poFileParser) && (m_oFileIoBuffer.GetLevelInBytes() > cMEDIA_MIN_HEADER_SIZE)) */

	/*Verify that at least one packetizer have been initialized */
	if( m_poAudioPacketizer == NULL && m_poVideoPacketizer == NULL )
	{
		return cOCTMEDIA_FSE_RC_RECORDER_FILE_TYPE_INVALID;
	}
 
    return cOCTMEDIA_FSE_RC_OK; 
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       DetachParserAndPacketizer
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamRecorder::DetachParserAndPacketizer( void )
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );
    m_poPacketizerInUse = NULL;
    CMediaStream::DetachParserAndPacketizer();
 
}


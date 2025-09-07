/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           MediaStreamPlayer.cpp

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
#include "../_include/_MediaStreamPlayer.h"
#include "../_include/_FileIoBuffer.h"

/*Include File Parser */
#include "../_include/_MediaStreamFileParserRiff.h"
#include "../_include/_MediaStreamFileParserRgb.h"
#include "../_include/_MediaStreamFileParserH263.h"
#include "../_include/_MediaStreamFileParserMPEG4.h"
#include "../_include/_MediaStreamFileParserH264.h"
#include "../_include/_MediaStreamFileParserYuv.h"
/*Include data packetizer */
#include "../_include/_MediaStreamPacketVideo.h"
#include "../_include/_MediaStreamPacketAudio.h"
#include "../_include/_MediaStreamPacketAudio.h"
#include "../_include/_MediaStreamPacketRgb.h"
#include "../_include/_MediaStreamPacketYuv.h"
#include "../_include/_MediaStreamPacketH264.h"
#include "../porting/MediaOs.h"

using namespace Octasic::Media;


/********************************  DEFINES  **********************************/

//#define cOCT_MEDIA_PLAYER_TIMING_DISABLED

#ifdef cOCTMEDIA_VERIFY_JITTER


//#define cOCT_MEDIA_PLAYER_VIDEO_TIMING_DEBUG
#define cOCT_MEDIA_PLAYER_VIDEO_MAX_JITTER  (100)

//#define cOCT_MEDIA_PLAYER_AUDIO_TIMING_DEBUG
#define cOCT_MEDIA_PLAYER_AUDIO_MAX_JITTER  (200)

#define mMEDIA_DEBUG_JITTER_ASSERT(__Condition ) mMEDIA_DEBUG_ASSERT(__Condition )
#else 
#define mMEDIA_DEBUG_JITTER_ASSERT(__Condition )
#endif


#define cNO_DATA_RECEIVED (0xFFFFFFFF)


/*********************************  MACRO  **********************************/


/******************************  STRUCTURE  *********************************/

/*--------------------------------------------------------------------------*\
	tPCAP_FILE_HEADER		 pcap_hdr_t from LibpcapFileFormat
\*--------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32 ulMagicNumber;		//! magic number 
	tOCT_UINT16 usVersionMajor;		//! major version number 
	tOCT_UINT16 usVersionMinor;		//! minor version number 
	tOCT_INT32  iThisZone;			//! GMT to local correction 
	tOCT_UINT32 ulSigfigs;			//! accuracy of timestamps 
	tOCT_UINT32 ulSnapLen;			//! max length of captured packets, in octets 
	tOCT_UINT32 ulNetwork;			//! data link type 

} tPCAP_FILE_HEADER;


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       AutoDetectFileType
*                   
*   Description:    
*
*   Return:         tMEDIA_FILE_TYPE
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_FILE_TYPE_ENUM AutoDetectFileType(CFileIoBuffer * f_pFileIo)
{
    tOCT_SEGMENT_DESCRIPTOR MemDescriptor;

    f_pFileIo->GetDataSegmentDescriptor(&MemDescriptor);
	if( NULL == MemDescriptor.pbyBuffer || MemDescriptor.ulSize < 4 )
	{
		return cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID;
	}
    
	/* Determine wich type of file it is */
	if(mOCT_AVI_TAG_RIFF == *((tOCT_AVI_FCC *)MemDescriptor.pbyBuffer))
	{
		tOCT_AVI_FCC * pParserPtr = ((tOCT_AVI_FCC *)MemDescriptor.pbyBuffer) + 1;
		tOCT_UINT32    ulFileSize = *(pParserPtr)++;

		if(f_pFileIo->GetFileSize() != (ulFileSize + 8))
		{
			return cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID;
		}

		if(mOCT_AVI_TAG_AVI == *(pParserPtr))
		{
			return cOCTMEDIA_FSE_FILE_TYPE_ENUM_AVI;
		}
		else if(mOCT_AVI_TAG_WAVE == *(pParserPtr))
		{
			return cOCTMEDIA_FSE_FILE_TYPE_ENUM_WAVE;
		}
		else
		{
			return cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID;
		}
	}
    else if(0xA1B2C3D4 == ((tPCAP_FILE_HEADER*)MemDescriptor.pbyBuffer)->ulMagicNumber)
    {		
		return cOCTMEDIA_FSE_FILE_TYPE_ENUM_PCAP;
	}
    else
	{
		return cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_ALAW;
	}
}


/*---------------------------------------------------------------------------*\
                                CMediaStreamPlayer
\*---------------------------------------------------------------------------*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       Constructor
*                   
*   Description:    
*
*   Return:         N/A
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMediaStreamPlayer::CMediaStreamPlayer() :
	m_eStreamerProcessState(eMSO_PROCESS_STATE_IDLE),
    m_bLoopFile(0), 
	m_lPlaylistFileIdx(cMEDIA_PLAYLIST_FILE_IDX_INVALID),
    m_bVideoEndOfFileSignalReceived(cNO_DATA_RECEIVED),
    m_bHasStarted(FALSE),
	m_bIsStopped(TRUE),
	m_bUpdateDeltaTime(FALSE),
    m_bFlushFileIoBuffer(0),
	m_bAutoStopIsReached(0),
	m_bFlushStreamerIoBuffer(0),
    m_ulResyncSystemTimeMs(0),          /* synchronization parameters */
	m_bIsFirstPktOfSequence(TRUE),
	m_bIsTempBufferEmpty(TRUE)
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );
    
	m_tStreamerFlowCtrl.ulVideoRemoteBufferSizeInBytes = 0;
	m_tStreamerFlowCtrl.ulNbBytesInRemoteBuffer		= 0;
	m_tStreamerFlowCtrl.ulNbFramesInRemoteBuffer	= 0;
	m_tStreamerFlowCtrl.ulNbPacketsInRemoteBuffer	= 0;
	
	
	/* set media playlist invalid */
    m_tMediaPlaylist.ulNumFiles = 0;

    m_abAudioEndOfFileSignalReceived[0] = cNO_DATA_RECEIVED;

	/* initialize the File IO Buffer */
	{
		/* hook the File IO Buffer to this parent MSO */
		m_oFileIoBuffer.SetParentMso(this);

		/* set log service */
		m_oFileIoBuffer.SetLogOutput(this->GetLogOutput());
		m_oFileIoBuffer.SetLogMask(this->GetLogMask());
	}

	/* initialize all Track Buffer */
	{
		/* Video */
		{
			/* hook the File IO Buffer to this parent MSO */
			m_oVideoTrackBuffer.SetParentMso(this);

			/* set log service */
			m_oVideoTrackBuffer.SetLogOutput(this->GetLogOutput());
			m_oVideoTrackBuffer.SetLogMask(this->GetLogMask());
		}

		/* Audio */
		for(int iTrackIdx = 0; iTrackIdx < cOCTMEDIA_FSE_AUDIO_MAX_TRACK; iTrackIdx++)
		{
			/* hook the File IO Buffer to this parent MSO */
			m_aoAudioTrackBuffer[iTrackIdx].SetParentMso(this);

			/* set log service */
			m_aoAudioTrackBuffer[iTrackIdx].SetLogOutput(this->GetLogOutput());
			m_aoAudioTrackBuffer[iTrackIdx].SetLogMask(this->GetLogMask());
		}
	}

	/* initialise Asynchronous mode variables */
	if( MediaOsCreateLock( &m_hFrameSentQLock ) )
    {
        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_OS_ERROR;
    }

	/* DEBUG */
	m_iMaxDiff = 0;
	m_iMinDiff = 1<<30;
	m_iTotDiff = 0;
	m_iDiffCnt = 0;
	m_iTotCnt  = 0;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       Destructor
*                   
*   Description:    
*
*   Return:         N/A
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMediaStreamPlayer::~CMediaStreamPlayer()
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );

#if (defined(cOCT_MEDIA_PLAYER_VIDEO_TIMING_DEBUG) || defined(cOCT_MEDIA_PLAYER_AUDIO_TIMING_DEBUG))
	if(m_iTotCnt!=0)
	{
		if(m_iDiffCnt!=0)
		{
			printf("\nCMediaStreamPlayer::~CMediaStreamPlayer [%p]: "
				"\n\tm_iMaxDiff %d, m_iMinDiff %d, m_iTotDiff %d, m_iDiffCnt %d, m_iTotCnt %d"
				"\n\tAvg Diff         %.3f"
				"\n\tAvg Diff of late %.3f"
				"\n\tLate             %.2f%%\n",
				this,
				m_iMaxDiff, 
				m_iMinDiff, 
				m_iTotDiff, 
				m_iDiffCnt, 
				m_iTotCnt, 
				(m_iDiffCnt)?((float)m_iTotDiff/(float)m_iTotCnt) : 0, 
				(m_iDiffCnt)?((float)m_iTotDiff/(float)m_iDiffCnt) : 0, 
				(m_iTotCnt)?((float)m_iDiffCnt/(float)m_iTotCnt)*100.0: 0);
		}
		else
		{
			printf("\nCMediaStreamPlayer::~CMediaStreamPlayer [%p]: "
				"\n\tm_iTotDiff %d, m_iDiffCnt %d, m_iTotCnt %d",
				this,
				m_iTotDiff, 
				m_iDiffCnt, 
				m_iTotCnt);
		}
	}
#endif /* defined(cOCT_MEDIA_PLAYER_VIDEO_TIMING_DEBUG) || defined(cOCT_MEDIA_PLAYER_AUDIO_TIMING_DEBUG) */


    if( MediaOsFreeLock( m_hFrameSentQLock ) )
    {
          //! todo\ log error
    }
	m_hFrameSentQLock = cMEDIA_OS_INVALID_LOCK;


}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       InitAllBufferWithLogService
*                   
*   Description:    Initialize every buffer with the log service.
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamPlayer::InitAllBufferWithLogService()
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );
	/* File IO Buffer */
	m_oFileIoBuffer.SetLogOutput(this->GetLogOutput());
	m_oFileIoBuffer.SetLogMask(this->GetLogMask());

	/* Video Track Buffer */
	m_oVideoTrackBuffer.SetLogOutput(this->GetLogOutput());
	m_oVideoTrackBuffer.SetLogMask(this->GetLogMask());

	/* Audio Track Buffer */
	for(int iTrackIdx = 0; iTrackIdx < cOCTMEDIA_FSE_AUDIO_MAX_TRACK; iTrackIdx++)
	{
		m_aoAudioTrackBuffer[iTrackIdx].SetLogOutput(this->GetLogOutput());
		m_aoAudioTrackBuffer[iTrackIdx].SetLogMask(this->GetLogMask());
	}
}


/*-------------------------------------------------------------------------------------
    PLAYER MODIFY
-------------------------------------------------------------------------------------*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       SetPlayerConfig
*                   
*   Description:    Set all player config.
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamPlayer::SetPlayerConfig( tOCTMEDIA_FSE_PLAYER * fi_ptPlayerCfg )
{
    m_bLoopFile											= fi_ptPlayerCfg->ulLoopFlag;
	m_bAsynchronousMode									= fi_ptPlayerCfg->ulAsyncModeFlag;
	m_tStreamerFlowCtrl.ulVideoRemoteBufferSizeInBytes	= fi_ptPlayerCfg->ulVideoRxFifoSizeInOwords * 16;
    m_tMediaPlaylist									= fi_ptPlayerCfg->Playlist;

	SetLogMask(  fi_ptPlayerCfg->ulLogMask );

	m_ulEventMask										= fi_ptPlayerCfg->ulEventMask;
    m_pMsoUserContext									= fi_ptPlayerCfg->pMsoUserContext;
	m_abAudioEndOfFileSignalReceived[0] 				= cNO_DATA_RECEIVED;
	m_bVideoEndOfFileSignalReceived     				= cNO_DATA_RECEIVED;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       UpdateFrameDecodedEvt
*                   
*   Description:    TODO
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamPlayer::UpdateFrameDecodedEvt(	tOCT_UINT32 fi_ulRemoteId, 
												tOCT_UINT32 fi_ulRtpTimestamp )
{
	tFRAME_INFO FrameInfo    = {0,0}; 
	tOCT_BOOL32 bQueueEmpty;
	tOCT_INT32  iRtpDeltaTime;
	
	mOCTMEDIA_UNREFERENCED_PARAMETER(fi_ulRemoteId);

	do{
		
		MediaOsWaitLock(m_hFrameSentQLock,  cMEDIA_OS_WAIT_FOREVER );
		
		bQueueEmpty									 = m_oQueueFrameSent.empty();
		if( !bQueueEmpty )
		{
			FrameInfo = m_oQueueFrameSent.front();
			
			iRtpDeltaTime = (tOCT_INT32)(FrameInfo.ulRtpTimestamp - fi_ulRtpTimestamp);
			if( iRtpDeltaTime <= 0 )
			{
				m_oQueueFrameSent.pop();
				m_tStreamerFlowCtrl.ulNbBytesInRemoteBuffer -= FrameInfo.ulSizeInBytes;
				m_tStreamerFlowCtrl.ulNbFramesInRemoteBuffer = m_oQueueFrameSent.size();
			}
			
			Log(eLOG_MSO_PLAYER_TIMING_ASYNCHRONOUS_BUFFER,
								"MSO type: Player | Index: %03d | Process: User Thread | Track: video | %d bytes Received | buffer: %d/%d", 
								GetMsoArrayIdx(),
								 FrameInfo.ulSizeInBytes,
								 m_tStreamerFlowCtrl.ulNbBytesInRemoteBuffer,
								 m_tStreamerFlowCtrl.ulVideoRemoteBufferSizeInBytes );

		}

		MediaOsReleaseLock(m_hFrameSentQLock);

	}while( fi_ulRtpTimestamp != FrameInfo.ulRtpTimestamp  && !bQueueEmpty );


}

/*-------------------------------------------------------------------------------------
    PLAYER INFO
-------------------------------------------------------------------------------------*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       GetMediaPlaylist
*                   
*   Description:    
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamPlayer::GetMediaPlaylist(tOCTMEDIA_FSE_PLAYLIST * fo_ptMediaPlayList)
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );

    *fo_ptMediaPlayList = m_tMediaPlaylist;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       GetPlayerConfig
*                   
*   Description:    Get all player config
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamPlayer::GetPlayerConfig( tOCTMEDIA_FSE_PLAYER * fo_ptPlayerCfg )
{
    fo_ptPlayerCfg->ulLoopFlag					= m_bLoopFile;
	fo_ptPlayerCfg->ulAsyncModeFlag				= m_bAsynchronousMode;
	fo_ptPlayerCfg->ulVideoRxFifoSizeInOwords	= m_tStreamerFlowCtrl.ulVideoRemoteBufferSizeInBytes / 16;
    fo_ptPlayerCfg->Playlist         			= m_tMediaPlaylist;
    fo_ptPlayerCfg->ulLogMask        			= GetLogMask();
    fo_ptPlayerCfg->ulEventMask      			= m_ulEventMask;
    fo_ptPlayerCfg->pMsoUserContext  			= m_pMsoUserContext;
}



/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       PostFileCompletedEvent
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamPlayer::PostFileCompletedEvent( void )
{
    if( ( m_ulEventMask & cOCTMEDIA_FSE_EVENT_MASK_FILE_COMPLETED ) == 0 )
        return;

    tOCTMEDIA_FSE_MSG_PLAYER_FILE_COMPLETED_EVT Event;
  
    Event.Header.ulLength            = sizeof( tOCTMEDIA_FSE_MSG_PLAYER_FILE_COMPLETED_EVT );
    Event.Header.ulEventId           = cOCTMEDIA_FSE_MSG_PLAYER_FILE_COMPLETED_EID;
    Event.Header.ulUserEventId       = m_ulUserEventId;

    Event.StreamerInfo.hObject       = (tOCTMEDIA_FSE_STREAMER_HANDLE) this;
    Event.StreamerInfo.pMsoUserContext = m_pMsoUserContext;

    Event.ulFileType                 = m_tMediaPlaylist.aMediaFiles[m_lPlaylistFileIdx].ulFileType;
    memcpy(     Event.szFileName,
                m_tMediaPlaylist.aMediaFiles[m_lPlaylistFileIdx].szFileName,
                sizeof( Event.szFileName ) );
    
    CMediaStreamEngine * Engine = reinterpret_cast<CMediaStreamEngine*>(GetMsoMediaInstanceOwner());

    if( Engine->PostEvent( (tOCTMEDIA_EVENT_HEADER*)&Event ) != cOCTVC1_RC_OK )
    { 
        m_ulEventDropCnt++;
    }
    
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       PostFileFlushCompletedEvent
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamPlayer::PostFileFlushCompletedEvent( void )
{
    if( ( m_ulEventMask & cOCTMEDIA_FSE_EVENT_MASK_FILE_FLUSH_COMPLETED ) == 0 )
        return;

    tOCTMEDIA_FSE_MSG_PLAYER_FILE_FLUSH_COMPLETED_EVT Event;
  
    Event.Header.ulLength            = sizeof( tOCTMEDIA_FSE_MSG_PLAYER_FILE_FLUSH_COMPLETED_EVT );
    Event.Header.ulEventId           = cOCTMEDIA_FSE_MSG_PLAYER_FILE_FLUSH_COMPLETED_EID;
    Event.Header.ulUserEventId       = m_ulUserEventId;

    Event.StreamerInfo.hObject       = (tOCTMEDIA_FSE_STREAMER_HANDLE) this;
    Event.StreamerInfo.pMsoUserContext = m_pMsoUserContext;

    Event.ulFileType                 = m_tMediaPlaylist.aMediaFiles[m_lPlaylistFileIdx].ulFileType;
    memcpy(     Event.szFileName,
                m_tMediaPlaylist.aMediaFiles[m_lPlaylistFileIdx].szFileName,
                sizeof( Event.szFileName ) );
    
    CMediaStreamEngine * Engine = reinterpret_cast<CMediaStreamEngine*>(GetMsoMediaInstanceOwner());

    if( Engine->PostEvent( (tOCTMEDIA_EVENT_HEADER*)&Event ) != cOCTVC1_RC_OK )
    { 
        m_ulEventDropCnt++;
    }
    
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
tOCT_UINT32 CMediaStreamPlayer::ProcessFileIO()
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );

    eMSO_PROCESS_STATE eCurrentState = m_eFileIoProcessState;
    tOCT_UINT32 ulReturnCode = cOCTVC1_RC_OK;
    
	/* File IO Finite State Machine (FSM) */
    switch(m_eFileIoProcessState)
    {
    case eMSO_PROCESS_STATE_IDLE:
        {
            /* Does T2 has signaled to flush the IO buffer? */
            if(TRUE == m_bFlushFileIoBuffer)
            {
                /* set next state */
                /* T2 signal */
                m_eFileIoProcessState = eMSO_PROCESS_STATE_AUTO_STOP;
            }

            if((cMEDIA_PLAYLIST_FILE_IDX_INVALID != m_lPlaylistFileIdx         ) && 
               (0                                != m_tMediaPlaylist.ulNumFiles) &&
               ((eMSO_ACTION_BUFFERING == m_eActualAction) || (eMSO_ACTION_PLAY == m_eActualAction)))
            {
                /* set next state */
                /* BUFFERING or PLAY */
                m_eFileIoProcessState = eMSO_PROCESS_STATE_OPEN;
            }
        }
        break;

    case eMSO_PROCESS_STATE_OPEN:
        {
            mMEDIA_DEBUG_ASSERT(cMEDIA_PLAYLIST_FILE_IDX_INVALID != m_lPlaylistFileIdx);

			/* set auto-stop IS NOT reached */
			m_bAutoStopIsReached    = 0;
            m_ulUserEventId         = m_tMediaPlaylist.aMediaFiles[m_lPlaylistFileIdx].ulUserEventId;

            m_oFileIoBuffer.SetDataHandlers( &m_tMediaPlaylist.aMediaFiles[m_lPlaylistFileIdx].IoHandlers );

			if( m_poFileParser )
				  break;

            /* open next file of Playlist */
            ulReturnCode = m_oFileIoBuffer.OpenFile(m_tMediaPlaylist.aMediaFiles[m_lPlaylistFileIdx].szFileName);
            if( cOCTMEDIA_FSE_RC_OS_ERROR_TOO_MANY_FILE_OPEN == ulReturnCode )
            {
                GetLog(eLOG_MSO_ERROR_TOO_MANY_OPEN_FILE)
                << "MSO type: Player | Index: " << GetMsoArrayIdx()
    			<< " | Error opening file : " << m_tMediaPlaylist.aMediaFiles[m_lPlaylistFileIdx].szFileName
                << " ---> Open error return by operating system " << endl;
                ReleaseLog(eLOG_MSO_ERROR_TOO_MANY_OPEN_FILE);

            } 
            else if( ulReturnCode )
            {
                GetLog(eLOG_MSO_ERROR_CANNOT_OPEN_FILE)
                << "MSO type: Player | Index: " << GetMsoArrayIdx()
				<< " | Error opening file : " << m_tMediaPlaylist.aMediaFiles[m_lPlaylistFileIdx].szFileName << endl;
                ReleaseLog(eLOG_MSO_ERROR_CANNOT_OPEN_FILE);
			}
            else 
            {
                /* file open */
                m_eFileIoProcessState = eMSO_PROCESS_STATE_READ_WRITE;

				/* log message */
				GetLog(eLOG_MSO_PLAYER_EVENT_MOVED_TO_NXT_FILE_IN_PLAYLIST)
					<< "MSO type: Player | Index: " << GetMsoArrayIdx()
					<< " | Moved to playlist file index: " << m_lPlaylistFileIdx << endl;
				ReleaseLog(eLOG_MSO_PLAYER_EVENT_MOVED_TO_NXT_FILE_IN_PLAYLIST);
            }

			if( ulReturnCode )
			{
                PostErrorEvent( ulReturnCode );
            
			    /* Cannot open file */
                m_eFileIoProcessState = eMSO_PROCESS_STATE_ERROR;
			}
        }
        break;

    case eMSO_PROCESS_STATE_READ_WRITE:
        {
            /* Does T2 has signaled to flush the IO buffer? */
            if(TRUE == m_bFlushFileIoBuffer)
            {
                /* T2 signal flush */ 
                m_eFileIoProcessState = eMSO_PROCESS_STATE_FLUSH;
            }
            else
            {
				if(m_oFileIoBuffer.IsBufferLevelAboveMaxLevel() == cOCT_FALSE)
				{
					/* read from file and write to buffer */
					m_oFileIoBuffer.FileToBufferTransfer();

					/* file finished? */
					if(m_oFileIoBuffer.IsFileCompleted())
					{
						/* update playlist's file index */
						m_lPlaylistFileIdx += 1;

						/* Set next state */
                        /* file completed */
						m_eFileIoProcessState = eMSO_PROCESS_STATE_FILE_COMPLETED;
	    			}
                    Log(eLOG_MSO_FILE_IO_STATE_BUFFER_FULLNESS,
		                "MSO type: Player | Index: %03d | File Io | buffer fullness %d/%d",
                        GetMsoArrayIdx(),
		                m_oFileIoBuffer.GetLevelInBytes(),
		                m_oFileIoBuffer.GetSizeInBytes() );

				}
            }
        }
        break;

    case eMSO_PROCESS_STATE_FILE_COMPLETED:
        {
			bool fNextStateOpen = false;
            /* Close the current file */
            m_oFileIoBuffer.CloseFile();

			/* update statistics */
			m_ulTxPlayedFileCnt++;

            /* we have reach the end of playlist? */
            if(m_lPlaylistFileIdx >= (int)m_tMediaPlaylist.ulNumFiles)
            {
				/* log message */
				GetLog(eLOG_MSO_PLAYER_EVENT_END_OF_PLAYLIST)
					<< "MSO type: Player | Index: " << GetMsoArrayIdx()
					<< " | End of playlist" << endl;
				ReleaseLog(eLOG_MSO_PLAYER_EVENT_END_OF_PLAYLIST);

                ResetPlaylistFileIdx();

                if(m_bLoopFile)
                {
                    /* Looping */
					fNextStateOpen = true;

					/* update statistics */
					m_ulTxLoopedInPlaylistCnt++;

					/* log message */
					GetLog(eLOG_MSO_PLAYER_EVENT_LOOPED)
						<< "MSO type: Player | Index: " << GetMsoArrayIdx()
						<< " | Looped in playlist" << endl;
					ReleaseLog(eLOG_MSO_PLAYER_EVENT_LOOPED);
                }
                else
                {
					/* Set auto-stop IS reached */
					m_bAutoStopIsReached = 1;

                    /* Set next state */
                    /* Nothing else to play */
                    m_eFileIoProcessState = eMSO_PROCESS_STATE_AUTO_STOP;

					/* log message */
					GetLog(eLOG_MSO_PLAYER_EVENT_REACHED_AUTO_STOP)
						<< "MSO type: Player | Index: " << GetMsoArrayIdx()
						<< " | Reached auto-stop" << endl;
					ReleaseLog(eLOG_MSO_PLAYER_EVENT_REACHED_AUTO_STOP);
                }
            }
            else
            {
                /* Open Next file of list */
				fNextStateOpen = true;
            }

			if( fNextStateOpen )
			{
				/* Next file of list \n Looping */
				m_eFileIoProcessState = eMSO_PROCESS_STATE_OPEN;
			}
        }
        break;

    case eMSO_PROCESS_STATE_FLUSH:
        {
            mMEDIA_DEBUG_ASSERT(TRUE == m_bFlushFileIoBuffer);

            /* Flush the IO buffer */
            m_oFileIoBuffer.Flush();

            /* Close the current file */
            m_oFileIoBuffer.CloseFile();

            ResetPlaylistFileIdx();

            /* */
            m_eFileIoProcessState = eMSO_PROCESS_STATE_IDLE;

            /* Signal to T2 that the flush is over */
			Log(eLOG_MSO_FILE_IO_STATE_FLUSH_TERMINATE,
				"MSO type: Player | Index: %03d | Process: File IO | Signal flush over to T2",
				GetMsoArrayIdx());
            m_bFlushFileIoBuffer = FALSE;
        }
        break;

    case eMSO_PROCESS_STATE_AUTO_STOP:
        {
            /* Does T2 has signaled to flush the IO buffer? */
            if( TRUE == m_bFlushFileIoBuffer )
            {
                /* Set next state */
                /* T2 has signaled to flush */
                m_eFileIoProcessState = eMSO_PROCESS_STATE_IDLE;

                /* Signal to T2 that the flush is over */
				Log(eLOG_MSO_FILE_IO_STATE_FLUSH_TERMINATE,
					"MSO type: Player | Index: %03d | Process: File IO | Signal flush over to T2",
					GetMsoArrayIdx());
                m_bFlushFileIoBuffer = FALSE;
            }
        }
        break;

    case eMSO_PROCESS_STATE_ERROR:
        {
            m_ulUserEventId         = 0;
        }
    default:
        /* Error */
        break;

    } /* END switch(m_eFileIoProcessState) */

	/* Log message */
    if(eCurrentState != m_eFileIoProcessState)
	{
		GetLog(eLOG_MSO_FILE_IO_STATE_PROCESS_NEW_STATE)
			<< "MSO type: Player | Index: " << GetMsoArrayIdx()
			<< " | Process: File IO | New state: " << mOCTMEDIA_FSE_LIB_MSO_STATE2STRING(m_eFileIoProcessState) << endl;
		ReleaseLog(eLOG_MSO_FILE_IO_STATE_PROCESS_NEW_STATE);

		m_eLastFileIoProcessState = eCurrentState;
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
tOCT_UINT32 CMediaStreamPlayer::ProcessPacketIO()
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );

    eMSO_PROCESS_STATE eCurrentState  = m_ePacketProcessState;
    eMSO_ACTIONS       eCurrentAction = m_eActualAction;
    tOCT_UINT32 i;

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
				<< "MSO type: Player | Index: " << GetMsoArrayIdx()
				<< " | Process: Packet IO | Queue size: " << QueueReqActionSize() << " | Reading Request Queue" << endl
				<< "\t---> Requested action: " << mOCTMEDIA_FSE_LIB_MSO_ACTION2STRING(m_eRequestedAction) << endl;
			ReleaseLog(eLOG_MSO_PACKET_IO_STATE_PROCESS_REQUEST_ACTION);

            /* Trap two modify cmd or an open directly follow of a modify cmd */
            if((m_eActualAction    == eMSO_ACTION_BUFFERING) &&
               (m_eRequestedAction == eMSO_ACTION_BUFFERING))
            {
				mMEDIA_DEBUG_ASSERT(0);

                /* Flush cleanly previously  loaded file */
                m_ePacketProcessState = eMSO_PROCESS_STATE_SEARCH_EOF;
            }
        }
    }

    /* New Request command to process? */
    if(m_eRequestedAction != m_eActualAction)
    {
		/* log message */
		GetLog(eLOG_MSO_PACKET_IO_STATE_PROCESS_REQUEST_ACTION)
			<< "MSO type: Player | Index: " << GetMsoArrayIdx()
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
			case eMSO_ACTION_PAUSE:
				break;

			case eMSO_ACTION_BUFFERING:
				{
					m_eActualAction = m_eRequestedAction;
				}
				break;

			case eMSO_ACTION_PLAY:
				{
                    /* Save the Os time of this Play request */
					m_ulStartTimeMs     = MediaOsGetTimeMs();
                    m_bUpdateDeltaTime  = TRUE;

					if(FALSE == m_bHasStarted)
					{
						/* If very first start THEN set m_ulReferenceTimeMs = m_ulStartTimeMs */
						m_ulReferenceTimeMs = m_ulStartTimeMs;
						m_bHasStarted       = TRUE;
					}

					Log(eLOG_MSO_PLAYER_TIMING_PACKET_IO_DELTA_TIME,
						"MSO type: Player | Index: %03d | Process: Packet IO | Delta: %dms | Start: %dms | Reference: %dms",
						GetMsoArrayIdx(),
						m_ulDeltaTimeMs,
						m_ulStartTimeMs,
						m_ulReferenceTimeMs);

					m_bIsStopped          = FALSE;
                    m_eActualAction       = eMSO_ACTION_PLAY;

                    /* PLAY */
					m_ePacketProcessState = eMSO_PROCESS_STATE_READ_WRITE;
				}
				break;

			case eMSO_ACTION_STOP:
				{
					if(eMSO_ACTION_NONE == m_eActualAction)
					{
						m_eRequestedAction = eMSO_ACTION_NONE;
					}
					else if(eMSO_ACTION_STOP != m_eActualAction)
					{
						m_eActualAction       = eMSO_ACTION_STOP;

                        /* STOP */
						m_ePacketProcessState = eMSO_PROCESS_STATE_SIGNAL_IO_THREAD;
					}
				}
				break;

			default:
				mMEDIA_DEBUG_ASSERT(0);
				break;
			}
        }
        break;

        case eMSO_PROCESS_STATE_READ_WRITE:
			{
				tOCT_UINT32 ulRc					= AttachParserAndPacketizer();
                if( ulRc )
                {
                    /* File unsupported */
                    m_ePacketProcessState = eMSO_PROCESS_STATE_ERROR;

                    PostErrorEvent( ulRc );

                    Log( eLOG_MSO_ERROR_FILETYPE_NOT_SUPPORTED,
						"MSO type: Player | Index: %03d | Process: Packet IO | File not supported ",
						GetMsoArrayIdx());
					break;
                }
				
				ParseAndPacketize( cOCT_TRUE );

				if( m_oFileIoBuffer.IsFileCompleted() == TRUE )
				{
					m_bIsTempBufferEmpty = FALSE;
				}
				
					
				if( m_bIsTempBufferEmpty  == FALSE  )
				{
					m_bIsTempBufferEmpty = TRUE;
					if( m_poAudioPacketizer )
                    {
                        Log( eLOG_MSO_PACKET_IO_STATE_EMPTY_BUFFER,
	    					 "MSO type: Player | Index: %03d | Process: Packet IO | Empty Audio Buffer",
		    				 GetMsoArrayIdx());

						if( m_poAudioPacketizer->EmptyInputBuffers() != cOCTMEDIA_FSE_RC_OK )
							m_bIsTempBufferEmpty = cOCT_FALSE;
                    }
                    if( m_poVideoPacketizer )
                    {
                        Log( eLOG_MSO_PACKET_IO_STATE_EMPTY_BUFFER,
	    					"MSO type: Player | Index: %03d | Process: Packet IO | Empty Video Buffer",
		    				GetMsoArrayIdx());

                        if(m_poVideoPacketizer->EmptyInputBuffers() != cOCTMEDIA_FSE_RC_OK)
							m_bIsTempBufferEmpty = cOCT_FALSE;
                    }

					if( m_bIsTempBufferEmpty == cOCT_TRUE ) 
					{
						if( m_poFileParser )
						{
							Log( eLOG_MSO_PLAYER_EVENT_END_OF_PLAYLIST,
	    						"MSO type: Player | Index: %03d | Process: Packet IO | File Completed",
		    					GetMsoArrayIdx());

							if( m_poAudioPacketizer )
							{
								m_poAudioPacketizer->SignalEndOfFile();
							} 
							if( m_poVideoPacketizer )
							{
								m_poVideoPacketizer->SignalEndOfFile();
							}
						}
						DetachParser();
					}
				}
			
				if( ( eMSO_PROCESS_STATE_AUTO_STOP      == m_eFileIoProcessState) &&
				    ( m_oFileIoBuffer.IsFileCompleted() == TRUE					) && 
					( m_bIsTempBufferEmpty				== cOCT_TRUE			) )
				{
					/* set next state */
                    if(m_bIsTempBufferEmpty == cOCT_TRUE)
                    {
						/* AUTO_STOP */
						m_ePacketProcessState = eMSO_PROCESS_STATE_IDLE;
						m_bFlushFileIoBuffer = TRUE; //No need for a real flush
                    }
    			}

              
                if( m_ePacketProcessState == eMSO_PROCESS_STATE_IDLE )
				{
                    /*AUTO STOP*/
                    m_eActualAction    = eMSO_ACTION_NONE;
					m_eRequestedAction = eMSO_ACTION_STOP;
				}
                else if( m_eRequestedAction == eMSO_ACTION_PAUSE )
                {
                    m_eActualAction       = eMSO_ACTION_PAUSE;

                    /* PAUSE */
                    m_ePacketProcessState = eMSO_PROCESS_STATE_IDLE;
                } 
                else if( m_eRequestedAction == eMSO_ACTION_STOP )
				{
                    /* STOP */
					m_ePacketProcessState = eMSO_PROCESS_STATE_SEARCH_EOF;
				}
			}
            break;

		//Search end of Frame
        case eMSO_PROCESS_STATE_SEARCH_EOF: 
			{
                /*If the sample is already complete there is no need to continue parsing*/
                if( !m_bSampleComplete )
                {
                    /*Continue parsing to reach the end of the sample */
                    ParseAndPacketize( cOCT_FALSE );
                    
                } else {
                        
                    /* If the sample is complete we can process the requested action */
                    if( eMSO_ACTION_STOP == m_eRequestedAction )
                    {
                        /*If audio present we need to purge the temporary buffer for data
                          which did not fill a complete packet */
                        if( m_poAudioPacketizer )
                        {
                	        /* Audio temp buffer empty  */
                            if( m_poAudioPacketizer->EmptyInputBuffers() != cOCTMEDIA_FSE_RC_OK )
                            {
                                //! \todo log error
                            } 
                        }   

                        /* STOP */
                        m_ePacketProcessState = eMSO_PROCESS_STATE_SIGNAL_IO_THREAD;
                        m_eActualAction 	  = eMSO_ACTION_STOP;
                    }
                }
            }
            break;

        case eMSO_PROCESS_STATE_SIGNAL_IO_THREAD:
			{
				/* Signal T1 */
				if(FALSE == m_bFlushFileIoBuffer)
				{
					Log(eLOG_MSO_PACKET_IO_STATE_SIGNAL_FLUSH,
						"MSO type: Player | Index: %03d | Process: Packet IO | Sending signal to flush to T1",
						GetMsoArrayIdx());
					m_bFlushFileIoBuffer = TRUE;
				}

				/* Signal T3 */
				if((FALSE == m_bFlushStreamerIoBuffer) && (eMSO_PROCESS_STATE_AUTO_STOP != m_eFileIoProcessState))
				{
					Log(eLOG_MSO_PACKET_IO_STATE_SIGNAL_FLUSH,
						"MSO type: Player | Index: %03d | Process: Packet IO | Sending signal to flush to T3",
						GetMsoArrayIdx());
					m_bFlushStreamerIoBuffer = TRUE;
				}
	                
				DetachParser();

				/* signal done */
				m_ePacketProcessState = eMSO_PROCESS_STATE_WAIT_IO_THREAD;
			}
            break;

        case eMSO_PROCESS_STATE_WAIT_IO_THREAD:
			{
                /* Wait that both threads (T1 and t3) have finish there buffer flush*/
				if((FALSE == m_bFlushFileIoBuffer) && (FALSE == m_bFlushStreamerIoBuffer))
				{
					Log(eLOG_MSO_PACKET_IO_STATE_SIGNAL_FLUSH,
						"MSO type: Player | Index: %03d | Process: Packet IO | Signal flush from T1 and T3 received",
						GetMsoArrayIdx());

					/* reset video to NOT present in the current stream */
					m_bVideoIsPresentInStream = FALSE;
					m_bIsStopped              = TRUE;

					/* T1 and T3 flush \n completed */
					m_ePacketProcessState = eMSO_PROCESS_STATE_IDLE;

					PostFileFlushCompletedEvent();

					Log( eLOG_MSO_PLAYER_EVENT_FILE_FLUSH_COMPLETE,
	    					"MSO type: Player | Index: %03d | Process: Packet IO | FileFlush is completed\n",
		    				GetMsoArrayIdx());

					break;
				}

				if( m_bFlushFileIoBuffer )
				{
					Log( eLOG_MSO_PACKET_IO_STATE_SIGNAL_FLUSH,
	    					"MSO type: Player | Index: %d | Process: Packet IO | Waiting Flush from FileIo\n",
		    				GetMsoArrayIdx());
				}
				if( m_bFlushStreamerIoBuffer )
				{
					Log( eLOG_MSO_PACKET_IO_STATE_SIGNAL_FLUSH,
	    					"MSO type: Player | Index: %d | Process: Packet IO | Waiting Flush from Streamer\n",
		    				GetMsoArrayIdx());
				}
			}
            break;

        case eMSO_PROCESS_STATE_ERROR:
			{
                DetachParserAndPacketizer();

                /* On an error reinitialise all states and actions */
                m_eRequestedAction      = eMSO_ACTION_NONE;
                m_eActualAction         = eMSO_ACTION_NONE;
                m_eFileIoProcessState   = eMSO_PROCESS_STATE_IDLE;
                m_eStreamerProcessState = eMSO_PROCESS_STATE_READ_WRITE;

                /* Flush all buffers */
                m_oVideoTrackBuffer.Flush();
                for( i = 0;  i < cOCTMEDIA_FSE_AUDIO_MAX_TRACK; i++ )
                {
                    m_aoAudioTrackBuffer[0].Flush();
                }
                m_oFileIoBuffer.CloseFile();

                /* System \n reinitialized */
                m_ePacketProcessState   = eMSO_PROCESS_STATE_IDLE;
                
			}
        default:
            break;

    } /* END switch(m_ePacketProcessState) */

	/* Log message */
	{
		if(eCurrentAction != m_eActualAction)
		{
			GetLog(eLOG_MSO_PACKET_IO_STATE_PROCESS_NEW_ACTION)
				<< "MSO type: Player | Index: " << GetMsoArrayIdx()
				<< " | Process: Packet IO | Queue size: " << QueueReqActionSize()
				<< " | New action: " << mOCTMEDIA_FSE_LIB_MSO_ACTION2STRING(m_eActualAction) << endl;
			ReleaseLog(eLOG_MSO_PACKET_IO_STATE_PROCESS_NEW_ACTION);
		}

		if(eCurrentState != m_ePacketProcessState)
		{
			GetLog(eLOG_MSO_PACKET_IO_STATE_PROCESS_NEW_STATE)
				<< "MSO type: Player | Index: " << GetMsoArrayIdx()
				<< " | Process: Packet IO | Queue size: " << QueueReqActionSize()
				<< " | New state: " << mOCTMEDIA_FSE_LIB_MSO_STATE2STRING(m_ePacketProcessState) << endl;
			ReleaseLog(eLOG_MSO_PACKET_IO_STATE_PROCESS_NEW_ACTION);

			m_eLastPacketProcessState = eCurrentState;
		}
	}

    return cOCTVC1_RC_OK;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ProcessStreamerIO
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMediaStreamPlayer::ProcessStreamerIO(tOCT_UINT32 f_ulSystemTimeMs, tOCT_UINT32 f_ulMaxProcTime )
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );

	eMSO_PROCESS_STATE   eCurrentState          = m_eStreamerProcessState;
    CMediaStreamRemote * poRemote               = GetRemote(cOCTMEDIA_FSE_TRACK_TYPE_ENUM_VIDEO);
	tOCT_UINT32          ulNextSendSystemTimeMs = f_ulSystemTimeMs + cMAX_STREAMER_THREAD_SLEEP_TIME_MS;
    tOCT_UINT32          ulTrackOffsetMs        = 0;

	tOCT_UINT32          ulActualSystemTimeMs	= MediaOsGetTimeMs();
	tOCT_UINT32          ulTimoutSystemTimeMs   = ulActualSystemTimeMs + f_ulMaxProcTime;
	
	tOCT_UINT32          ulPacketSize;
	tOCT_UINT32          ulSendSystemTimeMs;
	tOCT_UINT32          ulNbPktSentInThisPass;
	tOCT_UINT32          ulTotalNbPktSent = 0;
	tOCT_UINT32          ulRc;

#if cOCTMEDIA_FSE_VIDEO_MAX_TRACK > 1
#error "ERROR: Number of video tracks not supported"
#endif /* cOCTMEDIA_FSE_VIDEO_MAX_TRACK > 1 */

	switch(m_eStreamerProcessState)
    {
    case eMSO_PROCESS_STATE_IDLE:

        /* User can request a stop during the system is in pause */
        if(TRUE == m_bFlushStreamerIoBuffer)
        {
             /* Flush requested \n (STOP) */
            m_eStreamerProcessState = eMSO_PROCESS_STATE_FLUSH;
        }

        /* If T2 is in play mode start sending data */
        if( m_eActualAction == eMSO_ACTION_PLAY )
        {
            /* Calculate the sending offset */
           	Log(eLOG_ENGINE_STREAMER_THREAD_STATUS, 
				"MSO type: Player | Index: %03d | Process: Streamer IO | pause delta %d ",
				GetMsoArrayIdx(),
				m_ulDeltaTimeMs );

            // PLAY
            m_eStreamerProcessState = eMSO_PROCESS_STATE_READ_WRITE;
        }
        break;
	case eMSO_PROCESS_STATE_READ_WRITE:
		{
			if( m_bFlushStreamerIoBuffer )
			{
				Log(eLOG_MSO_PACKET_IO_STATE_SIGNAL_FLUSH, 
					"MSO type: Player | Index: %03d | Process: Streamer IO | Flush requested\n",
					GetMsoArrayIdx() );
			}


			do  /* while( ulNbPktSentInThisPass != 0 ) */
			{
				ulNbPktSentInThisPass = 0;

				/* Process Video Track */
				{
					ulPacketSize = m_oVideoTrackBuffer.ReadTrackHeader( &m_bVideoEndOfFileSignalReceived );
					if(0 == ulPacketSize)
					{
                        /* No video data is present */
						break;
					}

					/* Track Header found, synchronize to system time? */
					if(m_oVideoTrackBuffer.IsResyncFlag())
					{
						m_ulResyncSystemTimeMs = f_ulSystemTimeMs;
					}

					/* sendtime = resynctime + track offset */
					ulTrackOffsetMs    = m_oVideoTrackBuffer.GetTrackResyncOffsetMs();
                    if( m_bUpdateDeltaTime )
                    {
                        m_ulDeltaTimeMs			 = f_ulSystemTimeMs - m_ulResyncSystemTimeMs - ulTrackOffsetMs;
                        m_bUpdateDeltaTime       = cOCT_FALSE; 
                    }
                    
                    ulSendSystemTimeMs = m_ulResyncSystemTimeMs + ulTrackOffsetMs + m_ulDeltaTimeMs;

					Log(eLOG_MSO_PLAYER_TIMING_PACKET_IO_DELTA_TIME, 
						"MSO type: Player | Index: %03d | Process: Streamer IO | Track: Video | Resync: %dms | Offset: %dms | Send: %dms | Sys: %ds",
						GetMsoArrayIdx(),
						m_ulResyncSystemTimeMs,
						ulTrackOffsetMs,
						ulSendSystemTimeMs,
						f_ulSystemTimeMs);

#ifdef cOCT_MEDIA_PLAYER_TIMING_DISABLED
					ulSendSystemTimeMs = f_ulSystemTimeMs;
#endif /* cOCT_MEDIA_PLAYER_TIMING_DISABLED */

					/* Asynchronous Mode */
					if( m_bAsynchronousMode )
					{
						Log(eLOG_MSO_PACKET_IO_FLOW_CONTROL_LEVEL,
							"MSO type: Player | Index: %03d | Flow control level | ulNbBytesInRemoteBuffer: %d/%d",
					        GetMsoArrayIdx(),
							m_tStreamerFlowCtrl.ulNbBytesInRemoteBuffer,
							m_tStreamerFlowCtrl.ulVideoRemoteBufferSizeInBytes );

						/* Verify that remote buffer can accept more data */
						if( m_tStreamerFlowCtrl.ulNbBytesInRemoteBuffer + cMEDIA_STREAM_ETH_MAX_PACKET_SIZE	< m_tStreamerFlowCtrl.ulVideoRemoteBufferSizeInBytes && 
							m_tStreamerFlowCtrl.ulNbFramesInRemoteBuffer									< cMEDIA_STREAM_ASYNCHRONOUS_MAX_NB_FRAMES			 &&
							m_tStreamerFlowCtrl.ulNbPacketsInRemoteBuffer									< cMEDIA_STREAM_ASYNCHRONOUS_MAX_NB_PACKETS		      ) 
						{
							ulSendSystemTimeMs = f_ulSystemTimeMs;

							mMEDIA_DEBUG_ASSERT( m_tStreamerFlowCtrl.ulNbBytesInRemoteBuffer <= m_tStreamerFlowCtrl.ulVideoRemoteBufferSizeInBytes );
						} 
						else if( m_bResyncAsynchronousAtStop )
						{
							ulSendSystemTimeMs = ulSendSystemTimeMs;
						}
						else if( GetMainProcessState()		== eMSO_PROCESS_STATE_WAIT_IO_THREAD	||
								 GetMainProcessState()		== eMSO_PROCESS_STATE_SEARCH_EOF		||
								 GetStreamerProcessState()	== eMSO_PROCESS_STATE_FLUSH				)
						{
							/* If a main thread is stopping we must resynch to avoid overflowing the RX_TERM term*/
							m_ulResyncSystemTimeMs	= f_ulSystemTimeMs - ulTrackOffsetMs - m_ulDeltaTimeMs;
		                    ulSendSystemTimeMs		= m_ulResyncSystemTimeMs + ulTrackOffsetMs + m_ulDeltaTimeMs + 1;

							m_bResyncAsynchronousAtStop = cOCT_TRUE;
						}
						else
						{
							/* Do not send data to Remote */
							ulSendSystemTimeMs = f_ulSystemTimeMs + 1;  
						}
					}

					if(ulSendSystemTimeMs <= f_ulSystemTimeMs)
					{
						ulPacketSize = m_oVideoTrackBuffer.ReadPacket();
						if(0 == ulPacketSize)
						{
							break;
						}
						m_tStreamerFlowCtrl.CurrentFrameInfo.ulSizeInBytes	+= ulPacketSize;
						m_tStreamerFlowCtrl.ulNbBytesInRemoteBuffer			+= ulPacketSize;

						poRemote = GetRemote(cOCTMEDIA_FSE_TRACK_TYPE_ENUM_VIDEO);
						ulRc = m_oVideoTrackBuffer.SendPacket(poRemote, m_ulDeltaTimeMs, &m_tStreamerFlowCtrl );
						ulNbPktSentInThisPass++;


						Log(eLOG_MSO_PACKET_IO_PARSE_AND_PACKETIZE_PLAY,
							"MSO type: Player | Index: %03d | Streamer send Packet | Video track buffer Level %d/%d",
					        GetMsoArrayIdx(),
							m_oVideoTrackBuffer.GetLevelInBytes(),
							m_oVideoTrackBuffer.GetSizeInBytes() );

						/* update statistics */
						if(NULL != poRemote)
						{
							if(TRUE == m_oVideoTrackBuffer.GetMarkerFlag())
							{
								if( m_bAsynchronousMode )
								{
									MediaOsWaitLock(m_hFrameSentQLock,  cMEDIA_OS_WAIT_FOREVER );
									m_oQueueFrameSent.push( m_tStreamerFlowCtrl.CurrentFrameInfo );
									m_tStreamerFlowCtrl.ulNbFramesInRemoteBuffer++;

									mMEDIA_DEBUG_ASSERT( m_tStreamerFlowCtrl.ulNbFramesInRemoteBuffer == m_oQueueFrameSent.size() );

									Log(eLOG_MSO_PLAYER_TIMING_ASYNCHRONOUS_BUFFER,
											"MSO type: Player | Index: %03d | Process: Streamer IO | Track: video | %d Sent bytes | buffer: %d/%d", 
											GetMsoArrayIdx(),
											 m_tStreamerFlowCtrl.CurrentFrameInfo.ulSizeInBytes,
											 m_tStreamerFlowCtrl.ulNbBytesInRemoteBuffer,
											 m_tStreamerFlowCtrl.ulVideoRemoteBufferSizeInBytes );
										
									MediaOsReleaseLock(m_hFrameSentQLock);

									m_tStreamerFlowCtrl.CurrentFrameInfo.ulSizeInBytes = 0;
								}

								m_ulVideoTxFrmCnt++;
							}
							if( ulRc )
								m_ulVideoTxPktDropCnt++;
							else
								m_ulVideoTxPktCnt++;
						}

#ifdef cOCT_MEDIA_PLAYER_VIDEO_TIMING_DEBUG
						if(ulSendSystemTimeMs != f_ulSystemTimeMs)
						{
							/* LATE! */
							tOCT_INT32 iDiff = (f_ulSystemTimeMs - ulSendSystemTimeMs);
							m_iMaxDiff = (iDiff>m_iMaxDiff) ? iDiff : m_iMaxDiff;
							m_iMinDiff = (iDiff<m_iMinDiff) ? iDiff : m_iMinDiff;
							m_iTotDiff+= iDiff;
							m_iDiffCnt++;
						}
						m_iTotCnt++;
#endif /* cOCT_MEDIA_PLAYER_VIDEO_TIMING_DEBUG */

						if((TRUE == m_bIsFirstPktOfSequence) && (TRUE == m_bVideoIsPresentInStream))
						{
							Log(eLOG_MSO_PLAYER_EVENT_MARKER_FOUND_ON_STOP, 
								"MSO type: Player | Index: %03d | Process: Streamer IO | Track: Video | Sending first packet of sequence",
								GetMsoArrayIdx());

							m_bIsFirstPktOfSequence = FALSE;
						}

						Log(eLOG_MSO_PLAYER_TIMING_VIDEO_TIMING, 
							"MSO type: Player | Index: %03d | Process: Streamer IO | Track: Video | Sys: %d | Send: %d | Offset: %d | Jitter: %d",
							GetMsoArrayIdx(),
							f_ulSystemTimeMs,
							ulSendSystemTimeMs,
							ulTrackOffsetMs,
							f_ulSystemTimeMs - ulSendSystemTimeMs);

						m_ulMaxVideoJitterMs = MAX( m_ulMaxVideoJitterMs, f_ulSystemTimeMs - ulSendSystemTimeMs );

						mMEDIA_DEBUG_JITTER_ASSERT(m_ulMaxVideoJitterMs < cOCT_MEDIA_PLAYER_VIDEO_MAX_JITTER);
					}
					else
					{
						ulNextSendSystemTimeMs = MIN(ulNextSendSystemTimeMs, ulSendSystemTimeMs);
					}

				}

				/* Do we need to quit AND go to the FLUSH state? */
				if((TRUE == m_bFlushStreamerIoBuffer) && (TRUE == m_oVideoTrackBuffer.GetMarkerFlag()) && (TRUE == m_bVideoIsPresentInStream))
				{
					Log(eLOG_MSO_PLAYER_EVENT_MARKER_FOUND_ON_STOP, 
						"MSO type: Player | Index: %03d | Process: Streamer IO | Track: Video | Marker found on stop | Timestamp: %d",
						GetMsoArrayIdx(),
						ulTrackOffsetMs * 90);

					/* Flush requested \n (Video & Mark present )*/
					m_eStreamerProcessState = eMSO_PROCESS_STATE_FLUSH;

					break;
				}
			    
				/* Process every Audio Tracks */
				for(int i = 0; i < cOCTMEDIA_FSE_AUDIO_MAX_TRACK; i++)
				{
					ulPacketSize = m_aoAudioTrackBuffer[i].ReadTrackHeader( &m_abAudioEndOfFileSignalReceived[i] );
					if(0 == ulPacketSize)
					{
						continue;
					}

					/* Track Header found, synchronize to system time? */
					if(m_aoAudioTrackBuffer[i].IsResyncFlag())
					{
						m_ulResyncSystemTimeMs = f_ulSystemTimeMs;
					}

					/* sendtime = resynctime + track offset */
					ulTrackOffsetMs    = m_aoAudioTrackBuffer[i].GetTrackResyncOffsetMs();
                    
                    /* if the streamer was idle resync the streamer */
                    if( m_bUpdateDeltaTime )
                    {
                        m_ulDeltaTimeMs     = f_ulSystemTimeMs - m_ulResyncSystemTimeMs - ulTrackOffsetMs;
                        m_bUpdateDeltaTime  = cOCT_FALSE; 
                    }
                    
                    ulSendSystemTimeMs = m_ulResyncSystemTimeMs + ulTrackOffsetMs + m_ulDeltaTimeMs;
                    

					Log(eLOG_MSO_PLAYER_TIMING_PACKET_IO_DELTA_TIME, 
						"MSO type: Player | Index: %03d | Process: Streamer IO | Track: Audio, idx: %d | Resync: %dms | Offset: %dms | Send: %dms | Sys: %ds",
						GetMsoArrayIdx(),
						i,
						m_ulResyncSystemTimeMs,
						ulTrackOffsetMs,
						ulSendSystemTimeMs,
						f_ulSystemTimeMs);

#ifdef cOCT_MEDIA_PLAYER_TIMING_DISABLED
					ulSendSystemTimeMs = f_ulSystemTimeMs;
#endif /* cOCT_MEDIA_PLAYER_TIMING_DISABLED */
	 
					if(ulSendSystemTimeMs <= f_ulSystemTimeMs)
					{
						ulPacketSize = m_aoAudioTrackBuffer[i].ReadPacket( );
						if(0 == ulPacketSize)
						{
							continue;
						}
						poRemote = GetRemote(cOCTMEDIA_FSE_TRACK_TYPE_ENUM_AUDIO, i);
                        ulRc = m_aoAudioTrackBuffer[i].SendPacket( poRemote, m_ulDeltaTimeMs, NULL );
						ulNbPktSentInThisPass++;

						Log(eLOG_MSO_PACKET_IO_PARSE_AND_PACKETIZE_PLAY,
							"MSO type: Player | Index: %03d | Streamer send Packet | Audio track buffer Level %d/%d",
							GetMsoArrayIdx(),
							m_aoAudioTrackBuffer[0].GetLevelInBytes(),
							m_aoAudioTrackBuffer[0].GetSizeInBytes() );


						/* update statistics */
						if(NULL != poRemote)
						{
							if( ulRc )
								m_ulAudioTxPktDropCnt++;
							else
								m_ulAudioTxPktCnt++;
						}

#ifdef cOCT_MEDIA_PLAYER_AUDIO_TIMING_DEBUG
						if(ulSendSystemTimeMs != f_ulSystemTimeMs)
						{
							/* LATE! */
							tOCT_INT32 iDiff = (f_ulSystemTimeMs - ulSendSystemTimeMs);
							m_iMaxDiff = (iDiff>m_iMaxDiff) ? iDiff : m_iMaxDiff;
							m_iMinDiff = (iDiff<m_iMinDiff) ? iDiff : m_iMinDiff;
							m_iTotDiff+= iDiff;
							m_iDiffCnt++;
						}
						m_iTotCnt++;
#endif /* cOCT_MEDIA_PLAYER_AUDIO_TIMING_DEBUG */

						if(TRUE == m_bIsFirstPktOfSequence)
						{
							Log(eLOG_MSO_PLAYER_EVENT_MARKER_FOUND_ON_STOP, 
								"MSO type: Player | Index: %03d | Process: Streamer IO | Track: Audio, idx: %d | Sending first packet of sequence",
								GetMsoArrayIdx(),
								i);

							m_bIsFirstPktOfSequence = FALSE;
						}

						Log(eLOG_MSO_PLAYER_TIMING_AUDIO_TIMING,
							"MSO type: Player | Index: %03d | Process: Streamer IO | Track: Audio, idx: %d | Sys: %d | Send: %d | Offset: %d | Jitter: %d",
							GetMsoArrayIdx(),
							i,
							f_ulSystemTimeMs,
							ulSendSystemTimeMs,
							ulTrackOffsetMs,
							f_ulSystemTimeMs - ulSendSystemTimeMs);

						m_ulMaxAudioJitterMs = MAX( m_ulMaxAudioJitterMs, f_ulSystemTimeMs - ulSendSystemTimeMs );

						mMEDIA_DEBUG_JITTER_ASSERT( m_ulMaxAudioJitterMs < cOCT_MEDIA_PLAYER_AUDIO_MAX_JITTER);
					}
					else
					{
						ulNextSendSystemTimeMs = MIN(ulNextSendSystemTimeMs, ulSendSystemTimeMs);
					}

				} /* END for each audio track in player */

				/* Do we need to quit AND go to the FLUSH state? */
				if((TRUE == m_bFlushStreamerIoBuffer) && (FALSE == m_bVideoIsPresentInStream))
				{
					Log(eLOG_MSO_PLAYER_EVENT_MARKER_FOUND_ON_STOP, 
						"MSO type: Player | Index: %03d | Process: Streamer IO | Track: Audio | Marker found on stop | Timestamp: %d",
						GetMsoArrayIdx(),
						ulTrackOffsetMs * 90);

					/* Flush requested \n ( No video )*/
					m_eStreamerProcessState = eMSO_PROCESS_STATE_FLUSH;

					break;
				}

				/*If video is present wait for a marker bit (end of frame) before going to IDLE */
                if( (m_eActualAction == eMSO_ACTION_PAUSE) || (m_eActualAction == eMSO_ACTION_STOP) )
                {
                    /*If video is present, wait that a complete video frame is sent before changing the 
                    streamer state */
                    if( (TRUE == m_oVideoTrackBuffer.GetMarkerFlag() && TRUE == m_bVideoIsPresentInStream) ||
                        (FALSE == m_bVideoIsPresentInStream)                                                )
                    {
                                 
                        m_bUpdateDeltaTime               = cOCT_TRUE;

                       // PAUSE or STOP
                        m_eStreamerProcessState = eMSO_PROCESS_STATE_IDLE;
                        break;
                    }
                }

				ulTotalNbPktSent += ulNbPktSentInThisPass;
				/* Limit the time spent for one MSO */
				if( m_oVideoTrackBuffer.GetMarkerFlag() )
				{
					ulActualSystemTimeMs = MediaOsGetTimeMs();
					if(  ulActualSystemTimeMs > ulTimoutSystemTimeMs ) 
						break;
				}

			} while(    ulNbPktSentInThisPass != 0 &&
                        m_bVideoEndOfFileSignalReceived != cOCT_TRUE && 
                        m_abAudioEndOfFileSignalReceived[0] != cOCT_TRUE );

            

            if( m_bVideoEndOfFileSignalReceived     == cOCT_TRUE || 
                m_abAudioEndOfFileSignalReceived[0] == cOCT_TRUE )
            {
                tOCT_BOOL32 bSignalEndOfFile = FALSE;

				/* If there is no video*/
                if( m_bVideoEndOfFileSignalReceived == cNO_DATA_RECEIVED )
                {
                    /* Audio only */
					m_abAudioEndOfFileSignalReceived[0] = cNO_DATA_RECEIVED;
                    bSignalEndOfFile					= cOCT_TRUE;

                } 
				/* if there is no audio*/
                else if(m_abAudioEndOfFileSignalReceived[0] == cNO_DATA_RECEIVED )
                {
                    /* Video only */
					m_bVideoEndOfFileSignalReceived		= cNO_DATA_RECEIVED;
					bSignalEndOfFile					= cOCT_TRUE;
					
                } else {

                    /*Audio & video*/
					
					/* The file is considered completed at the end of video data */
                    if( m_bVideoEndOfFileSignalReceived == cOCT_TRUE )
                    {
                        bSignalEndOfFile                    = cOCT_TRUE;
                        m_bVideoEndOfFileSignalReceived     = cOCT_FALSE;
                    }
                    if( m_abAudioEndOfFileSignalReceived[0] == cOCT_TRUE )
                    {

                        m_abAudioEndOfFileSignalReceived[0] = cOCT_FALSE;
                    }

                }
                if( bSignalEndOfFile )
                {
                   Log( eLOG_MSO_PLAYER_EVENT_END_OF_PLAYLIST,
    					"MSO type: Player | Index: %03d | Process: Packet IO | FileCompletedEvent\n",
	    				GetMsoArrayIdx());

				   PostFileCompletedEvent();

				   Log( eLOG_MSO_PLAYER_EVENT_END_OF_PLAYLIST,
    					"MSO type: Player | Index: %03d | Process: Packet IO | FileCompletedEvent Call back done! \n",
	    				GetMsoArrayIdx());


                }
            }

            
		}
		break;

	case eMSO_PROCESS_STATE_FLUSH:
		{
			mMEDIA_DEBUG_ASSERT(TRUE == m_bFlushStreamerIoBuffer);

            /* Flush the Video Track buffer */
            m_oVideoTrackBuffer.CTrackBuffer::Flush();

			/* Flush each Audio Track buffer */
			for(int i = 0; i < cOCTMEDIA_FSE_AUDIO_MAX_TRACK; i++)
			{
				m_aoAudioTrackBuffer[i].CTrackBuffer::Flush();
			}
			/*Asynchronous mode reset */
			m_bResyncAsynchronousAtStop		= FALSE;

            /* Flush completed */
			m_eStreamerProcessState			= eMSO_PROCESS_STATE_IDLE;

            /* Signal to T2 that the flush is over */
            m_bFlushStreamerIoBuffer		= FALSE;

			/* Debug info */
			m_bIsFirstPktOfSequence			= TRUE;
		}
		break;
    default:
        mMEDIA_DEBUG_ASSERT( 0 );
        break;

	} /* END switch(m_eStreamerProcessState) */

	ulActualSystemTimeMs = MediaOsGetTimeMs();

	Log(eLOG_MSO_PLAYER_TIMING_STREAMER_PROC_INFO, 
		"MSO type: Player | Index: %03d | Process: Streamer IO | ulMaxProcTime %d , TotalNb Pkt = %d, Time before timeout = %d", 
		GetMsoArrayIdx(),
		f_ulMaxProcTime,
		ulTotalNbPktSent,
		ulTimoutSystemTimeMs - ulActualSystemTimeMs );

	/* Log message */
    if(eCurrentState != m_eStreamerProcessState)
	{
		Log(eLOG_MSO_PACKET_IO_STATE_PROCESS_NEW_STATE,
			"MSO type: Player | Index: %03d | Process: Streamer IO | New state: %s",
			GetMsoArrayIdx(),
			mOCTMEDIA_FSE_LIB_MSO_STATE2STRING(m_eStreamerProcessState));
	}

    return ulNextSendSystemTimeMs;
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
bool CMediaStreamPlayer::IsFileIoInTransitionState( void )
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );

    bool bMsoInTransitState;

    /* If the MSO is in a transitory state, there is no need to sleep, 
	 * we should complete the transition to a stable state 
	 */
	bMsoInTransitState = !( m_eFileIoProcessState == eMSO_PROCESS_STATE_IDLE || 
	                        m_eFileIoProcessState == eMSO_PROCESS_STATE_READ_WRITE );

    /*Make sure the buffering is finished*/
    bMsoInTransitState |=  ( m_eActualAction == eMSO_ACTION_BUFFERING  && 
                             m_oFileIoBuffer.IsBufferLevelBelowMinLevel() &&
							 m_oFileIoBuffer.GetLevelInBytes() != m_oFileIoBuffer.GetFileSize() );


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
bool CMediaStreamPlayer::IsPacketIoInTransitionState( void )
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );

    /*  eMSO_PROCESS_STATE_IDLE, 
        eMSO_PROCESS_STATE_READ_WRITE, 
        eMSO_PROCESS_STATE_SEARCH_EOF 
            are steady states 
    */
    return !(m_ePacketProcessState == eMSO_PROCESS_STATE_IDLE       || 
             m_ePacketProcessState == eMSO_PROCESS_STATE_READ_WRITE ||
             m_ePacketProcessState == eMSO_PROCESS_STATE_SEARCH_EOF);
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       IsFileIoSignalRequired
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
bool CMediaStreamPlayer::IsFileIoSignalRequired( void ) 
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );

    bool               bSignalFileIoThread     = false;
    bool               bInputBufferAlmostEmpty = false;
    bool               bMoreDataToReadFromFile = true;
    
    bool               bThreadStateNeedFileIoSignaling     = false;
    
    /* Verify if we should signal the FileIO thread to fill our input buffers */

    /*First verify that we are not running out of data */
    bInputBufferAlmostEmpty  = m_oFileIoBuffer.IsBufferLevelBelowMinLevel();

    /*Second, verify that the file reading is not already finished*/
    bMoreDataToReadFromFile  =  m_oFileIoBuffer.GetFilePosition() != m_oFileIoBuffer.GetFileSize()  ||
                                m_oFileIoBuffer.GetFilePosition() == 0                              ||                               
                                m_oFileIoBuffer.GetLevelInBytes() == 0;

      
                                

    bInputBufferAlmostEmpty  = ( bInputBufferAlmostEmpty && bMoreDataToReadFromFile );
 

	/* If the packet threads is idle, there is no need to wake the FileIoThread, there is nothing to do */
    bThreadStateNeedFileIoSignaling =  ( m_ePacketProcessState != eMSO_PROCESS_STATE_IDLE  ||
							           ( m_eActualAction       == eMSO_ACTION_BUFFERING    &&
                                         bInputBufferAlmostEmpty                        )   );

	bSignalFileIoThread = (( bInputBufferAlmostEmpty && bThreadStateNeedFileIoSignaling )  || 
                           ( m_ePacketProcessState == eMSO_PROCESS_STATE_SIGNAL_IO_THREAD) || 
                           ( m_ePacketProcessState == eMSO_PROCESS_STATE_WAIT_IO_THREAD && m_eFileIoProcessState != eMSO_PROCESS_STATE_IDLE )    ); 

   	Log(eLOG_MSO_PACKET_IO_PARSE_AND_PACKETIZE_PLAY,
            "MSO type: Player | Index: %03d | IsFileIoSignalRequired()= %d | bThreadStateNeedFileIoSignaling=%d, bInputBufferAlmostEmpty=%d",
		    GetMsoArrayIdx(),
            bSignalFileIoThread,
			bThreadStateNeedFileIoSignaling,
		    bInputBufferAlmostEmpty );



    return bSignalFileIoThread;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       IsMsoNeedsProcessing
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
bool CMediaStreamPlayer::IsMsoNeedsProcessing( void ) 
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );

    bool bAllOutputsAreFull = true;
  
    if( eMSO_PROCESS_STATE_IDLE != m_ePacketProcessState &&
        eMSO_PROCESS_STATE_IDLE != m_eStreamerProcessState )
	{
		bAllOutputsAreFull &= m_oVideoTrackBuffer.IsBufferLevelAboveMaxLevel();

		for(int iAudioTrackIdx = 0; iAudioTrackIdx < cOCTMEDIA_FSE_AUDIO_MAX_TRACK; iAudioTrackIdx++)
		{
			bAllOutputsAreFull &= m_aoAudioTrackBuffer[iAudioTrackIdx].IsBufferLevelAboveMaxLevel();
		}
	}


	bool IsMsoNeedsProc =	( bAllOutputsAreFull != TRUE ) && 
							( m_ePacketProcessState != eMSO_PROCESS_STATE_SEARCH_EOF) && 
							( m_bIsEnoughBufferingSpace == TRUE) ;

 	Log(eLOG_MSO_PACKET_IO_PARSE_AND_PACKETIZE_PLAY,
            "MSO type: Player | Index: %03d | IsMsoNeedsProcessing()= %d | m_ePacketProcessState=%d, bAllOutputsAreFull=%d,  m_bIsEnoughBufferingSpace=%d",
		    GetMsoArrayIdx(),
            IsMsoNeedsProc,
			m_ePacketProcessState,
		    bAllOutputsAreFull,
		    m_bIsEnoughBufferingSpace);

	/* 
	* This MSO needs processing only if one of its outputs are not full, if Process State is not SEARCH_EOF
	* and if there's enough output buffering space available. 
	*/
    return IsMsoNeedsProc;
}


/*-------------------------------------------------------------------------------------
    PACKETIZATION
-------------------------------------------------------------------------------------*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ParseAndPacketize
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamPlayer::ParseAndPacketize( tOCT_BOOL32 fi_bVerifyLevel )
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );

    tOCT_SEGMENT_DESCRIPTOR   MemDescriptor  = {NULL, 0};
    tOCT_BOOL32               bChunkComplete = FALSE;
    CMsoPacket              * poPacketizer   = NULL;
    tMEDIA_TYPE               eMediaType     = eMEDIA_TYPE_NONE;
	tOCT_UINT32               ulResult;
    tOCT_UINT32               ulNextChunkSize;
    tOCT_UINT32               ulNbBytesWritten;
    tOCT_UINT32               ulTotalNbBytesWritten = 0;

	/* Assume that we have enough output buffering space */
    m_bIsEnoughBufferingSpace = TRUE;

    if(NULL == m_poFileParser)
	{
		m_bSampleComplete = TRUE;
        return;
	}

   	/* sanity check (m_poFileParser is valid?) */
    mMEDIA_DEBUG_ASSERT((NULL != m_poVideoPacketizer) || (NULL != m_poAudioPacketizer));
	
    /* Get the next chunk information */
    ulNextChunkSize = m_poFileParser->GetChunkSizeAndType( &eMediaType );
    if(0 == ulNextChunkSize)
	{
        return;
	}

    if(eMEDIA_TYPE_VIDEO == eMediaType)
    {
        mMEDIA_DEBUG_ASSERT(NULL != m_poVideoPacketizer);
		
		if( m_poVideoPacketizer )
			poPacketizer = m_poVideoPacketizer;
    }
    else if(eMEDIA_TYPE_AUDIO == eMediaType)
    {
		if( m_poAudioPacketizer )
	        poPacketizer = m_poAudioPacketizer;
    } 
    else if(eMEDIA_TYPE_DATA == eMediaType)
    {
        /* Skip this data */
        do
		{
            /* If the memory descriptor tOCT_SEGMENT_DESCRIPTOR returns 
               the complete chunk it returns TRUE else it returns FALSE */
            bChunkComplete = m_poFileParser->GetFileChunk(&MemDescriptor);
            if(0 == MemDescriptor.ulSize)
			{
                return;
			}

            m_poFileParser->FreeFileChunk( MemDescriptor.ulSize );

        } while(TRUE != bChunkComplete);

        return;
    }
	else
	{
		//! \todo: add function ResynchOnBadFileStructure() 
        mMEDIA_DEBUG_ASSERT(FALSE);
    }

    if(poPacketizer)
    {
        /* Verify if the parser can write all the chunk */
        ulResult = poPacketizer->VerifyBufferingSpace( fi_bVerifyLevel );
        if(ulResult)
		{
			/* There's not enough output buffering space. We should not process this MSO until enough output buffering space is available. */
			m_bIsEnoughBufferingSpace = FALSE;
            return;
		}
    }

    /* Get the File Chunk from the fileIo buffer */
    do
	{
        /* If the memory descriptor tOCT_SEGMENT_DESCRIPTOR returns 
           the complete chunk it returns TRUE else it returns FALSE */
        bChunkComplete = m_poFileParser->GetFileChunk(&MemDescriptor);

	    Log(eLOG_MSO_PACKET_IO_PARSE_AND_PACKETIZE_PLAY,
            "MSO type: Player | Index: %03d | Parse and Packetize | Nb Bytes read: %d (%s, Chunk completed: %s)",
		    GetMsoArrayIdx(),
		    MemDescriptor.ulSize,
            eMediaType == eMEDIA_TYPE_AUDIO ? "AUDIO": "VIDEO",
            bChunkComplete? "TRUE":"FALSE" );


        if(0 == MemDescriptor.ulSize)
		{
            /* No data available */
            return;
		}

        if(poPacketizer)
        {
            /* If Packetizer cannot packetize the complete chunk we 
             * we leave the data into the buffer, so we can try again the next time
             */
            ulNbBytesWritten = poPacketizer->WritePackets(&MemDescriptor, bChunkComplete);
			
			/* The chunk is complete only if GetFileChunk() returned all the
			 * data for the chunk and that WritePackets wrote all the data in 
			 * the chunk 
			 */
			bChunkComplete  = bChunkComplete && (ulNbBytesWritten == MemDescriptor.ulSize);

			/* If a complete sample was written, exit this loop
			 */
			m_bSampleComplete = poPacketizer->IsSampleCompleted();

			/* Free the part of the chunk that was used 
			 */
            m_poFileParser->FreeFileChunk( ulNbBytesWritten );


            Log(eLOG_MSO_PACKET_IO_PARSE_AND_PACKETIZE_PLAY,
    		"MSO type: Player | Index: %03d | Parse and Packetize | Nb Bytes written: %d, Chunk completed: %s, Sample completed: %s ",
	    	GetMsoArrayIdx(),
		    ulNbBytesWritten,
            bChunkComplete? "TRUE":"FALSE",
            m_bSampleComplete? "TRUE":"FALSE" );

            ulTotalNbBytesWritten += ulNbBytesWritten;

        }
        else 
        {
            /*  There is not packetizer available for this type of data
             *  We just drop it!
             */
            m_poFileParser->FreeFileChunk( MemDescriptor.ulSize );

            return;
        }
        
	} while(TRUE != bChunkComplete && 0 != ulNbBytesWritten && cOCT_FALSE == m_bSampleComplete);

	Log(eLOG_MSO_PACKET_IO_PARSE_AND_PACKETIZE_PLAY,
		"MSO type: Player | Index: %03d | Parse and Packetize | Total nb Bytes written: %d",
		GetMsoArrayIdx(),
		ulTotalNbBytesWritten );

    Log(eLOG_MSO_PACKET_IO_PARSE_AND_PACKETIZE_PLAY,
		"MSO type: Player | Index: %03d | Parse and Packetize | Audio track buffer Level %d/%d",
        GetMsoArrayIdx(),
		m_aoAudioTrackBuffer[0].GetLevelInBytes(),
		m_aoAudioTrackBuffer[0].GetSizeInBytes() );
    
    Log(eLOG_MSO_PACKET_IO_PARSE_AND_PACKETIZE_PLAY,
		"MSO type: Player | Index: %03d | Parse and Packetize | Video track buffer Level %d/%d",
        GetMsoArrayIdx(),
		m_oVideoTrackBuffer.GetLevelInBytes(),
		m_oVideoTrackBuffer.GetSizeInBytes() );
  
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       AttachParserAndPacketizer
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMediaStreamPlayer::AttachParserAndPacketizer()
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );

    /* We Allocate a parser only if no parser have been already allocated                           */
    /* We also wait that enough data have been gathered ( > cMEDIA_MIN_HEADER_SIZE ) in file io or  */
    /*      that all the file have been read.                                                       */
    if( (NULL == m_poFileParser) && 
        (( m_oFileIoBuffer.GetLevelInBytes() >= cMEDIA_MIN_HEADER_SIZE        ) ||
         ( m_oFileIoBuffer.GetLevelInBytes() == m_oFileIoBuffer.GetFileSize() && m_oFileIoBuffer.GetFileSize() != 0 )))
    {
        tOCTMEDIA_FSE_PLAYLIST          tMediaPlayList;
        tOCTMEDIA_FSE_FILE_TYPE_ENUM    eFileType;
        tOCT_UINT32             		ulPayloadType = cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW;
        
        GetMediaPlaylist( &tMediaPlayList );

        eFileType = tMediaPlayList.aMediaFiles[m_lPlaylistFileIdx].ulFileType;
        if(	cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID == eFileType										 && 
			tMediaPlayList.aMediaFiles[m_lPlaylistFileIdx].IoHandlers.pfnOpen  == cOCTMEDIA_FSE_NULL &&
			tMediaPlayList.aMediaFiles[m_lPlaylistFileIdx].IoHandlers.pfnClose == cOCTMEDIA_FSE_NULL  )
        {
           /* Auto detect the file type */
           eFileType = AutoDetectFileType(& m_oFileIoBuffer );
        }
        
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
        case cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_ULAW:
            ulPayloadType = cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_U_LAW;
        case cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_ALAW:
            m_poFileParser = new CMsoFileParserRaw(	&m_oFileIoBuffer, 
													ulPayloadType );

            m_poFileParser->m_AudioConfig.ulPayloadType = ulPayloadType;
            break;
		case cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_H263:
            m_poFileParser = new CMsoFileParserH263(&m_oFileIoBuffer,
													 tMediaPlayList.ulRate2x );
            break;
		case cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_MPEG4:
            m_poFileParser = new CMsoFileParserMPEG4(&m_oFileIoBuffer,
													 tMediaPlayList.ulRate2x );
            break;
		case cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_H264:
            m_poFileParser = new CMsoFileParserH264(&m_oFileIoBuffer,
													 tMediaPlayList.ulRate2x );
            break;
        case cOCTMEDIA_FSE_FILE_TYPE_ENUM_RGB:
            m_poFileParser = new CMsoFileParserRgb( &m_oFileIoBuffer,
                                                    tMediaPlayList.ulRate2x, 
                                                    tMediaPlayList.ulHeight,
                                                    tMediaPlayList.ulWidth );
            break;
        case cOCTMEDIA_FSE_FILE_TYPE_ENUM_YUV:
            m_poFileParser = new CMsoFileParserYuv( &m_oFileIoBuffer,
													tMediaPlayList.ulRate2x,
												    tMediaPlayList.ulHeight,
												    tMediaPlayList.ulWidth,
													cOCT_TRUE);
            break;
        case cOCTMEDIA_FSE_FILE_TYPE_ENUM_PCAP:
        default:
            m_poFileParser = NULL; // Not supported
            break;
        }

        if(NULL == m_poFileParser)
        {
            return cOCTMEDIA_FSE_RC_PLAYER_FILE_FORMAT_UNSUPPORTED;
        }

        /* Parse file header */
        {
            tOCT_UINT32 ulResult = m_poFileParser->ParseHeader();
            if( ulResult )
            {
                /* If parser can't handle the file 
                 * this is unsuported
                 */
                delete m_poFileParser;
                m_poFileParser = NULL;
                return ulResult;
            }
            
        }

		//Avoid invalid frame rate, width and size
		if( tMediaPlayList.ulRate2x == 0 ) 
			tMediaPlayList.ulRate2x = 60;
		if( tMediaPlayList.ulHeight == 0 ) 
			tMediaPlayList.ulHeight = 288;
		if( tMediaPlayList.ulWidth == 0 ) 
			tMediaPlayList.ulWidth = 352;

		if( m_bAsynchronousMode )
			m_poFileParser->m_AudioConfig.ulStreamId = cOCTMEDIA_INVALID_STREAM_ID;

        /* Allocate packetizer */
        switch(eFileType)
        {
        case cOCTMEDIA_FSE_FILE_TYPE_ENUM_AVI:
			{
				if(m_poFileParser->IsVideoPresent() && m_poFileParser->IsAudioPresent())
				{
					if(NULL == m_poVideoPacketizer)
					{
						/*If the codec is a H264*/
						if(cOCTVOCNET_PKT_D_TYPE_ENUM_H264_RTP_RFC3984 == m_poFileParser->m_VideoConfig.ulPayloadType)
						{
							m_poVideoPacketizer = new CMsoPacketH264( &m_oVideoTrackBuffer );
						}
						else
						{
							m_poVideoPacketizer = new CMsoVideoPacket( &m_oVideoTrackBuffer );
						}
					}

					if(NULL == m_poAudioPacketizer)
					{
						m_poAudioPacketizer = new CMsoAudioPacket( &m_aoAudioTrackBuffer[0] );
					}

					/* Is Video present in the current stream? */
					m_bVideoIsPresentInStream = (NULL != GetRemote(cOCTMEDIA_FSE_TRACK_TYPE_ENUM_VIDEO));
				}
				else if(m_poFileParser->IsVideoPresent())
				{
					/* Allocate */
					if(NULL == m_poVideoPacketizer)
					{
						/*If the codec is a H264*/
						if(cOCTVOCNET_PKT_D_TYPE_ENUM_H264_RTP_RFC3984 == m_poFileParser->m_VideoConfig.ulPayloadType)
						{
							m_poVideoPacketizer = new CMsoPacketH264(&m_oVideoTrackBuffer);
						}
						else
						{
							m_poVideoPacketizer = new CMsoVideoPacket(&m_oVideoTrackBuffer);
						}
					}
	                
					/* Dettach audio parser */
					if(m_poAudioPacketizer)
					{
						delete m_poAudioPacketizer;
						m_poAudioPacketizer = NULL;
					}

					/* Is Video present in the current stream? */
					m_bVideoIsPresentInStream = (NULL != GetRemote(cOCTMEDIA_FSE_TRACK_TYPE_ENUM_VIDEO));
				}
				else if(m_poFileParser->IsAudioPresent())
				{
					if(NULL == m_poAudioPacketizer)
					{
    					m_poAudioPacketizer = new CMsoAudioPacket( &m_aoAudioTrackBuffer[0] );
					}

					// If we are playing a playlist and one of the video don't have audio we should keep 
					// the system time and the timestamp in order to resynchronise the audio and the video
					// for the next Audio/Video file

					/* Dettach video parser */
					if(m_poVideoPacketizer)
					{
						delete m_poVideoPacketizer;
						m_poVideoPacketizer = NULL;
					}

					/* Video IS NOT present in the current stream */
					m_bVideoIsPresentInStream = FALSE;
				}
            }
            break;

        case cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_ALAW:
        case cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_ULAW:
        case cOCTMEDIA_FSE_FILE_TYPE_ENUM_WAVE:
			{
				if(NULL == m_poAudioPacketizer)
				{
					m_poAudioPacketizer = new CMsoAudioPacket( &m_aoAudioTrackBuffer[0] );
				}

                /*Delete video packetizer for audio only files*/
				if(m_poVideoPacketizer)
				{
					delete m_poVideoPacketizer;
					m_poVideoPacketizer = NULL;
				}

				/* Video IS NOT present in the current stream */
				m_bVideoIsPresentInStream = FALSE;
			}
            break;

		case cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_H264:
			{
				if(NULL == m_poVideoPacketizer)
				{
					m_poVideoPacketizer = new CMsoPacketH264( &m_oVideoTrackBuffer);
				}

                /*Delete audio packetizer for video only files*/
				if(m_poAudioPacketizer)
				{
					delete m_poAudioPacketizer;
					m_poAudioPacketizer = NULL;
				}

				/* Video present in the current stream */
				m_bVideoIsPresentInStream = TRUE;
			}
            break;
		case cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_H263:
		case cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_MPEG4:
			{
				if(NULL == m_poVideoPacketizer)
				{
					m_poVideoPacketizer = new CMsoVideoPacket( &m_oVideoTrackBuffer);
				}

                /*Delete audio packetizer for video only files*/
				if(m_poAudioPacketizer)
				{
					delete m_poAudioPacketizer;
					m_poAudioPacketizer = NULL;
				}

				/* Video present in the current stream */
				m_bVideoIsPresentInStream = TRUE;
			}
            break;
        case cOCTMEDIA_FSE_FILE_TYPE_ENUM_RGB:
			{
				if(NULL == m_poVideoPacketizer)
				{
					m_poVideoPacketizer = new CMsoPacketRgb( &m_oVideoTrackBuffer,
                                                             tMediaPlayList.ulRate2x,
                                                             tMediaPlayList.ulHeight,
                                                             tMediaPlayList.ulWidth );
                  
                    
				}

                /*Delete audio packetizer for video only files*/
				if(m_poAudioPacketizer)
				{
					delete m_poAudioPacketizer;
					m_poAudioPacketizer = NULL;
				}

				/* Video present in the current stream */
				m_bVideoIsPresentInStream = TRUE;
			}
            break;
		case cOCTMEDIA_FSE_FILE_TYPE_ENUM_YUV:
			{
				if(NULL == m_poVideoPacketizer)
				{
					m_poVideoPacketizer = new CMsoPacketYuv( &m_oVideoTrackBuffer,
                                                             tMediaPlayList.ulRate2x,
                                                             tMediaPlayList.ulHeight,
                                                             tMediaPlayList.ulWidth ,
															 cOCT_TRUE);
                  
                    
				}

                /*Delete audio packetizer for video only files*/
				if(m_poAudioPacketizer)
				{
					delete m_poAudioPacketizer;
					m_poAudioPacketizer = NULL;
				}

				/* Video present in the current stream */
				m_bVideoIsPresentInStream = TRUE;
			}
            break;
        case cOCTMEDIA_FSE_FILE_TYPE_ENUM_PCAP:
        default:
			{
				/* Not supported */
				m_poFileParser = NULL;

				/* Video IS NOT present in the current stream */
				m_bVideoIsPresentInStream = FALSE;

				return cOCTMEDIA_FSE_RC_PLAYER_FILE_FORMAT_UNSUPPORTED;
			}
            break;

        } /* END switch(eFileType) */

        /* Configure parser */
		{
			if(m_poVideoPacketizer)
			{
                /* init log service */
			    m_poVideoPacketizer->SetLogOutput(GetLogOutput());
			    m_poVideoPacketizer->SetLogMask(GetLogMask());
			    m_poVideoPacketizer->SetParentMso(this);

				m_poVideoPacketizer->SetPacketizationParam(&m_poFileParser->m_VideoConfig);
			}

			if(m_poAudioPacketizer)
			{
                /* init log service */
				m_poAudioPacketizer->SetLogOutput(GetLogOutput());
				m_poAudioPacketizer->SetLogMask(GetLogMask());
				m_poAudioPacketizer->SetParentMso(this);

				m_poAudioPacketizer->SetPacketizationParam(&m_poFileParser->m_AudioConfig);
			}
		}

    } /* END if((NULL == m_poFileParser) && (m_oFileIoBuffer.GetLevelInBytes() > cMEDIA_MIN_HEADER_SIZE)) */
 
    return cOCTMEDIA_FSE_RC_OK; 
}


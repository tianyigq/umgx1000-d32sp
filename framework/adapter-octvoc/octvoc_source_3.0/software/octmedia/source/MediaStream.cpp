/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           MediaStream.cpp

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:    Class

This section defines the intent of the file.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 27374 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/

#include "../_include/_MediaStreamEngine.h"
#include "../_include/_MediaStream.h"

using namespace Octasic::Media;


const char * octmedia_fse_lib_mso_state2string(tOCT_UINT32 _f_eState)
{
	switch(_f_eState)
	{ 
	case eMSO_PROCESS_STATE_IDLE:
		return "eMSO_PROCESS_STATE_IDLE";
	case eMSO_PROCESS_STATE_INIT:
		return "eMSO_PROCESS_STATE_INIT";	
	case eMSO_PROCESS_STATE_OPEN:
		return "eMSO_PROCESS_STATE_OPEN";
	case eMSO_PROCESS_STATE_READ_WRITE:
		return "eMSO_PROCESS_STATE_READ_WRITE";
	case eMSO_PROCESS_STATE_SEARCH_EOF:
		return "eMSO_PROCESS_STATE_SEARCH_EOF";
	case eMSO_PROCESS_STATE_SIGNAL_IO_THREAD:
		return "eMSO_PROCESS_STATE_SIGNAL_IO_THREAD";
	case eMSO_PROCESS_STATE_WAIT_IO_THREAD:
		return "eMSO_PROCESS_STATE_WAIT_IO_THREAD";
	case eMSO_PROCESS_STATE_FLUSH:
    	return "eMSO_PROCESS_STATE_FLUSH";
	case eMSO_PROCESS_STATE_FILE_COMPLETED:
		return "eMSO_PROCESS_STATE_FILE_COMPLETED";
    case eMSO_PROCESS_STATE_UPDATE_FILE_HEADER:
		return "eMSO_PROCESS_STATE_UPDATE_FILE_HEADER";
	case eMSO_PROCESS_STATE_AUTO_STOP:
		return "eMSO_PROCESS_STATE_AUTO_STOP";
	case eMSO_PROCESS_STATE_ERROR:
		return "eMSO_PROCESS_STATE_ERROR";
	default:
        mMEDIA_DEBUG_ASSERT( 0 );
		return "eMSO_PROCESS_STATE_???";
	}
}


const char * octmedia_fse_lib_mso_action2string(tOCT_UINT32 _f_eAction)
{
	switch(_f_eAction)
	{
	case eMSO_ACTION_NONE:
        return "eMSO_ACTION_NONE";
    case eMSO_ACTION_BUFFERING:
        return "eMSO_ACTION_BUFFERING";
    case eMSO_ACTION_PLAY:
        return "eMSO_ACTION_PLAY";
    case eMSO_ACTION_STOP:
        return "eMSO_ACTION_STOP";
    case eMSO_ACTION_PAUSE:
        return "eMSO_ACTION_PAUSE";
    case eMSO_ACTION_RECORD_INIT:
        return "eMSO_ACTION_RECORD_INIT";
    case eMSO_ACTION_RECORD:
        return "eMSO_ACTION_RECORD";
    default:
        mMEDIA_DEBUG_ASSERT( 0 );
        return "eMSO_ACTION_???";
	}
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       CMediaStream
*                   
*   Description:    Constructor
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMediaStream::CMediaStream() :
    m_ulMagicNum(cMEDIA_STREAM_OBJECT_MAGIC_NUMBER), 
    m_eLastRequestAction(eMSO_ACTION_NONE),
    m_eRequestedAction  (eMSO_ACTION_NONE),
    m_eActualAction     (eMSO_ACTION_NONE),
    m_eFileIoProcessState(eMSO_PROCESS_STATE_IDLE),
	m_ePacketProcessState(eMSO_PROCESS_STATE_IDLE),
    m_poFileParser(NULL),
    m_poAudioPacketizer(NULL),
    m_poVideoPacketizer(NULL),
	m_ulAudioTxPktCnt(0),
	m_ulAudioTxPktDropCnt(0),
	m_ulAudioRxPktCnt(0),
	m_ulAudioRxFifoFullPktDropCnt(0),
	m_ulInvalidAudioRxPktSeqNumCnt(0),
	m_ulVideoTxPktCnt(0),
	m_ulVideoTxPktDropCnt(0),
	m_ulVideoTxFrmCnt(0),
	m_ulVideoRxPktCnt(0),
	m_ulVideoRxFrmCnt(0),
	m_ulVideoRxFifoFullPktDropCnt(0),
	m_ulInvalidVideoRxPktSeqNumCnt(0),
	m_ulUnusedRxPktDropCnt(0),
	m_ulMaxAudioJitterMs(0),
	m_ulMaxVideoJitterMs(0),
	m_ulTxLoopedInPlaylistCnt(0),
	m_ulTxPlayedFileCnt(0),
    m_ulEventDropCnt(0),
    m_pMsoUserContext(NULL),
    m_ulUserEventId(0),
    m_ulEventMask(0),
    m_ulStreamType(cOCTMEDIA_FSE_STREAMER_TYPE_ENUM_INVALID),
    m_hMediaFseInst((tOCTMEDIA_FSE_HANDLE)NULL),
    m_lMsoArrayIdx(-1)
{
    MediaOsCreateLock( &m_hRequestQLock );

    /* No sample is being process at the beginning */
    m_bSampleComplete     = TRUE;

    /* init remote array */
    for(unsigned long ulRemoteIdx = 0; ulRemoteIdx < (cOCTMEDIA_FSE_AUDIO_MAX_REMOTE + cOCTMEDIA_FSE_VIDEO_MAX_REMOTE); ulRemoteIdx++)
    {
        /* Set remote to INVALID */
		m_aoRemote[ulRemoteIdx].SetRemoteId(cOCTMEDIA_FSE_REMOTE_ID_INVALID);

		/* Hook remote child to this parent MSO */
		m_aoRemote[ulRemoteIdx].m_poParentMso = this;

		/* Set log service */
		m_aoRemote[ulRemoteIdx].SetLogOutput(this->GetLogOutput());
		m_aoRemote[ulRemoteIdx].SetLogMask(this->GetLogMask());
    }
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ~CMediaStream
*                   
*   Description:    Destructor
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMediaStream::~CMediaStream()
{
    DetachParser();
    DetachPacketizer();

    m_ulMagicNum = 0;

    mMEDIA_DEBUG_ASSERT( QueueReqActionIsEmpty() );

    MediaOsFreeLock( m_hRequestQLock );
    m_hRequestQLock = cMEDIA_OS_INVALID_LOCK;
}

/*-------------------------------------------------------------------------------------
    REQUEST ACTION MANAGEMENT
-------------------------------------------------------------------------------------*/
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       QueueReqActionIsEmpty
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_BOOL32 CMediaStream::QueueReqActionIsEmpty() 
{ 
    tOCT_BOOL32 bEmpty;
    tOCT_UINT32 ulRc;
    
    ulRc = MediaOsWaitLock( m_hRequestQLock, cMEDIA_MSO_LOCK_TIMEOUT );
    bEmpty = m_oQueueRequestAction.empty(); 
    ulRc |= MediaOsReleaseLock( m_hRequestQLock );
    
    mMEDIA_DEBUG_ASSERT(ulRc == cOCTMEDIA_FSE_RC_OK );
    
    return bEmpty;
}
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       QueueReqActionIsEmpty
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_BOOL32 CMediaStream::QueueReqActionIsFull()
{
    tOCT_BOOL32 bFull;
    tOCT_UINT32 ulRc;

    ulRc = MediaOsWaitLock( m_hRequestQLock, cMEDIA_MSO_LOCK_TIMEOUT );
    bFull = (m_oQueueRequestAction.size() >= cMEDIA_STREAM_OBJECT_MAX_QUEUE_ACTION);
    ulRc |= MediaOsReleaseLock( m_hRequestQLock );
    
    mMEDIA_DEBUG_ASSERT(ulRc == cOCTMEDIA_FSE_RC_OK );
    
    return bFull;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       QueueReqActionSize
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32  CMediaStream::QueueReqActionSize()
{

    size_t ulSize;
    tOCT_UINT32 ulRc;
    
    ulRc = MediaOsWaitLock( m_hRequestQLock, cMEDIA_MSO_LOCK_TIMEOUT );
    ulSize = m_oQueueRequestAction.size(); 
    ulRc |= MediaOsReleaseLock( m_hRequestQLock );
    
    mMEDIA_DEBUG_ASSERT(ulRc == cOCTMEDIA_FSE_RC_OK );
    
    return ulSize;
}
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       QueueReqActionPush
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMediaStream::QueueReqActionPush( eMSO_ACTIONS f_eMsoAction)
{
    tOCT_UINT32 ulRc;
    
    ulRc = MediaOsWaitLock( m_hRequestQLock, cMEDIA_MSO_LOCK_TIMEOUT );
    m_oQueueRequestAction.push(f_eMsoAction);
    ulRc |= MediaOsReleaseLock( m_hRequestQLock );
    
    mMEDIA_DEBUG_ASSERT(ulRc == cOCTMEDIA_FSE_RC_OK );
    return ulRc;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       QueueReqActionGet
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
eMSO_ACTIONS CMediaStream::QueueReqActionGet()
{
    tOCT_UINT32 ulRc = cOCTMEDIA_FSE_RC_OK;

    ulRc = MediaOsWaitLock( m_hRequestQLock, cMEDIA_MSO_LOCK_TIMEOUT );

    eMSO_ACTIONS eRequestedAction = m_oQueueRequestAction.front();
    m_oQueueRequestAction.pop();

    ulRc |= MediaOsReleaseLock( m_hRequestQLock );

    mMEDIA_DEBUG_ASSERT(ulRc == cOCTMEDIA_FSE_RC_OK );
    return eRequestedAction;
}

/*-------------------------------------------------------------------------------------
    CONTAINERS AND PACKETS
-------------------------------------------------------------------------------------*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       DetachParserAndPacketizer
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStream::DetachParserAndPacketizer()
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );

    DetachParser();
    DetachPacketizer();
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       DetachParser
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStream::DetachParser()
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );

    if( m_poFileParser )
        delete m_poFileParser;

    m_poFileParser      = NULL;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       DetachPacketizer
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStream::DetachPacketizer()
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );

    if( m_poVideoPacketizer )
        delete m_poVideoPacketizer;

    if( m_poAudioPacketizer )
        delete m_poAudioPacketizer;

    m_poVideoPacketizer = NULL;
    m_poAudioPacketizer = NULL;
}


/*-------------------------------------------------------------------------------------
    MSO STATS
-------------------------------------------------------------------------------------*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       GetStatistics
*                   
*   Description:    Get the Media Streamer Object (MSO)'s statistics.
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStream::GetStatistics(
	tOCT_BOOL32                            fi_bResetStatsFlag,
	tOCTMEDIA_FSE_MSG_STREAMER_STATS_RSP * fo_ptMsoStats)
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );

	fo_ptMsoStats->ulAudioTxPktCnt              = m_ulAudioTxPktCnt;
	fo_ptMsoStats->ulAudioTxPktDropCnt          = m_ulAudioTxPktDropCnt;
	fo_ptMsoStats->ulAudioRxPktCnt              = m_ulAudioRxPktCnt;
	fo_ptMsoStats->ulAudioRxFifoFullPktDropCnt  = m_ulAudioRxFifoFullPktDropCnt;
	fo_ptMsoStats->ulInvalidAudioRxPktSeqNumCnt = m_ulInvalidAudioRxPktSeqNumCnt;
	fo_ptMsoStats->ulVideoTxPktCnt              = m_ulVideoTxPktCnt;
	fo_ptMsoStats->ulVideoTxPktDropCnt          = m_ulVideoTxPktDropCnt;
	fo_ptMsoStats->ulVideoTxFrmCnt              = m_ulVideoTxFrmCnt;
	fo_ptMsoStats->ulVideoRxPktCnt              = m_ulVideoRxPktCnt;
	fo_ptMsoStats->ulVideoRxFrmCnt              = m_ulVideoRxFrmCnt;
	fo_ptMsoStats->ulVideoRxFifoFullPktDropCnt  = m_ulVideoRxFifoFullPktDropCnt;
	fo_ptMsoStats->ulInvalidVideoRxPktSeqNumCnt = m_ulInvalidVideoRxPktSeqNumCnt;
	fo_ptMsoStats->ulUnusedRxPktDropCnt         = m_ulUnusedRxPktDropCnt;
	fo_ptMsoStats->ulMaxAudioJitterMs           = m_ulMaxAudioJitterMs;
	fo_ptMsoStats->ulMaxVideoJitterMs           = m_ulMaxVideoJitterMs;
	fo_ptMsoStats->ulTxLoopedInPlaylistCnt      = m_ulTxLoopedInPlaylistCnt;
	fo_ptMsoStats->ulTxPlayedFileCnt            = m_ulTxPlayedFileCnt;
    fo_ptMsoStats->ulEventDropCnt               = m_ulEventDropCnt;


	if(fi_bResetStatsFlag)
	{
		m_ulAudioTxPktCnt              = 0;
		m_ulAudioTxPktDropCnt          = 0;
		m_ulAudioRxPktCnt              = 0;
		m_ulAudioRxFifoFullPktDropCnt  = 0;
		m_ulInvalidAudioRxPktSeqNumCnt = 0;
		m_ulVideoTxPktCnt              = 0;
		m_ulVideoTxPktDropCnt          = 0;
		m_ulVideoTxFrmCnt              = 0;
		m_ulVideoRxPktCnt              = 0;
		m_ulVideoRxFrmCnt              = 0;
		m_ulVideoRxFifoFullPktDropCnt  = 0;
		m_ulInvalidVideoRxPktSeqNumCnt = 0;
		m_ulUnusedRxPktDropCnt         = 0;
	    m_ulMaxAudioJitterMs           = 0;
	    m_ulMaxVideoJitterMs           = 0;
		m_ulTxLoopedInPlaylistCnt      = 0;
		m_ulTxPlayedFileCnt            = 0;
        m_ulEventDropCnt               = 0;
	}
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       PostErrorEvent
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStream::PostErrorEvent( tOCT_UINT32 f_ulErrorCode )
{
    if( ( m_ulEventMask & cOCTMEDIA_FSE_EVENT_MASK_ERROR ) == 0 )
        return;

    tOCTMEDIA_FSE_MSG_PLAYER_ERROR_EVT Event;
  
    Event.Header.ulLength            = sizeof( tOCTMEDIA_FSE_MSG_PLAYER_ERROR_EVT );
    Event.Header.ulEventId           = cOCTMEDIA_FSE_MSG_PLAYER_ERROR_EID;
    Event.Header.ulUserEventId       = m_ulUserEventId;

    Event.StreamerInfo.hObject       = (tOCTMEDIA_FSE_STREAMER_HANDLE) this;
    Event.StreamerInfo.pMsoUserContext = m_pMsoUserContext;

    Event.ulErrorCode                = f_ulErrorCode;

    CMediaStreamEngine * Engine = reinterpret_cast<CMediaStreamEngine*>(GetMsoMediaInstanceOwner());

    if( Engine->PostEvent( (tOCTMEDIA_EVENT_HEADER*)&Event ) != cOCTVC1_RC_OK )
    { 
        m_ulEventDropCnt++;
    }
    
}

/*-------------------------------------------------------------------------------------
    REMOTE CHILD
-------------------------------------------------------------------------------------*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       AddRemote
*                   
*   Description:    Add a Remote child.
*
*   Return:         Remote ID
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_REMOTE_ID CMediaStream::AddRemote(tOCTMEDIA_FSE_REMOTE * fi_ptRemote)
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );

    tOCTMEDIA_FSE_REMOTE_ID ulRemoteId = cOCTMEDIA_FSE_REMOTE_ID_INVALID;

    /* Search for the first available Audio/Video remote */
    if(cOCTMEDIA_FSE_TRACK_TYPE_ENUM_AUDIO == fi_ptRemote->ulMediaTrackType)
    {
        for(unsigned long ulRemoteIdx = 0; ulRemoteIdx < cOCTMEDIA_FSE_AUDIO_MAX_REMOTE; ulRemoteIdx++)
        {
            if(cOCTMEDIA_FSE_REMOTE_ID_INVALID == m_aoRemote[ulRemoteIdx].GetRemoteId())
            {
                ulRemoteId = ulRemoteIdx;
                break;
            }
        }
    }
    else if(cOCTMEDIA_FSE_TRACK_TYPE_ENUM_VIDEO == fi_ptRemote->ulMediaTrackType)
    {
        for(unsigned long ulRemoteIdx = cOCTMEDIA_FSE_AUDIO_MAX_REMOTE; ulRemoteIdx < (cOCTMEDIA_FSE_AUDIO_MAX_REMOTE + cOCTMEDIA_FSE_VIDEO_MAX_REMOTE); ulRemoteIdx++)
        {
            if(cOCTMEDIA_FSE_REMOTE_ID_INVALID == m_aoRemote[ulRemoteIdx].GetRemoteId())
            {
                ulRemoteId = ulRemoteIdx;
                break;
            }
        }
    }

    /* Set Remote config parameters */
    if(cOCTMEDIA_FSE_REMOTE_ID_INVALID != ulRemoteId)
    {
        m_aoRemote[ulRemoteId].m_ulMediaTrackType   = fi_ptRemote->ulMediaTrackType;
        m_aoRemote[ulRemoteId].m_ulMediaTrackId     = fi_ptRemote->ulMediaTrackId;
        m_aoRemote[ulRemoteId].m_hTerm.aulHandle[0] = fi_ptRemote->hTerm.aulHandle[0];
        m_aoRemote[ulRemoteId].m_hTerm.aulHandle[1] = fi_ptRemote->hTerm.aulHandle[1];
        m_aoRemote[ulRemoteId].m_hTerm.aulHandle[2] = fi_ptRemote->hTerm.aulHandle[2];
        m_aoRemote[ulRemoteId].m_ulDestFifoId       = fi_ptRemote->ulDestFifoId;
        m_aoRemote[ulRemoteId].m_hPktApiCnct        = fi_ptRemote->hPktApiCnct;

        if( cOCTMEDIA_FSE_RATE_AUTOSET == fi_ptRemote->ulRate2x )
        {
            if( m_aoRemote[ulRemoteId].m_ulMediaTrackType == cOCTMEDIA_FSE_TRACK_TYPE_ENUM_AUDIO )
            {
                m_aoRemote[ulRemoteId].m_ulRatePerSecond2x = 16000;
            }
            else if( m_aoRemote[ulRemoteId].m_ulMediaTrackType == cOCTMEDIA_FSE_TRACK_TYPE_ENUM_VIDEO )
            {
                m_aoRemote[ulRemoteId].m_ulRatePerSecond2x = cOCTMEDIA_FSE_RATE_AUTOSET;
            }

        } else {

            m_aoRemote[ulRemoteId].m_ulRatePerSecond2x  = fi_ptRemote->ulRate2x;
        }
        m_aoRemote[ulRemoteId].m_ulWidth            = fi_ptRemote->ulWidth;
        m_aoRemote[ulRemoteId].m_ulHeight           = fi_ptRemote->ulHeight;

		
		/* set remote to VALID */
		m_aoRemote[ulRemoteId].SetRemoteId(ulRemoteId);

		/* Log message */
		m_aoRemote[ulRemoteId].GetLog(eLOG_MSO_API_CMD_ADD_REMOTE) 
			<< "MSO type: Generic | Index: " << m_aoRemote[ulRemoteId].m_poParentMso->GetMsoArrayIdx() << endl
			<< "\tRemote ID: 0x" << hex << m_aoRemote[ulRemoteId].GetRemoteId()
			<< " | Track type: 0x" << hex << m_aoRemote[ulRemoteId].m_ulMediaTrackType
			<< " | Add remote" << endl;
		m_aoRemote[ulRemoteId].ReleaseLog(eLOG_MSO_API_CMD_ADD_REMOTE);
    }

    return ulRemoteId;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       RemoveRemote
*                   
*   Description:    Remove a Remote child.
*
*   Return:         Remote ID
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_REMOTE_ID CMediaStream::RemoveRemote(tOCTMEDIA_FSE_REMOTE_ID fi_ulRemoteId)
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );

    tOCTMEDIA_FSE_REMOTE_ID ulRemoteId = cOCTMEDIA_FSE_REMOTE_ID_INVALID;

    if( (cOCTMEDIA_FSE_AUDIO_MAX_REMOTE + cOCTMEDIA_FSE_VIDEO_MAX_REMOTE) > fi_ulRemoteId )
    {
        ulRemoteId = fi_ulRemoteId;

        /* set remote to INVALID */
        m_aoRemote[fi_ulRemoteId].SetRemoteId(cOCTMEDIA_FSE_REMOTE_ID_INVALID);
        m_aoRemote[fi_ulRemoteId].SetMediaType(cOCTMEDIA_FSE_TRACK_TYPE_ENUM_INVALID);

		/* Log message */
		m_aoRemote[ulRemoteId].GetLog(eLOG_MSO_API_CMD_REMOVE_REMOTE) 
			<< "MSO type: Generic | Index: " << m_aoRemote[ulRemoteId].m_poParentMso->GetMsoArrayIdx() << endl
			<< "\tRemote ID: 0x" << hex << m_aoRemote[ulRemoteId].GetRemoteId()
			<< " | Track type: 0x" << hex << m_aoRemote[ulRemoteId].m_ulMediaTrackType
			<< " | Remove remote" << endl;
		m_aoRemote[ulRemoteId].ReleaseLog(eLOG_MSO_API_CMD_REMOVE_REMOTE);
    }

    return ulRemoteId;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ModifyRemote
*                   
*   Description:    Modify a Remote child.
*
*   Return:         Remote ID
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_REMOTE_ID CMediaStream::ModifyRemote(
    tOCTMEDIA_FSE_REMOTE_ID   fi_ulRemoteId,
    tOCTMEDIA_FSE_REMOTE    * fi_ptRemote)
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );

    tOCTMEDIA_FSE_REMOTE_ID ulRemoteId = cOCTMEDIA_FSE_REMOTE_ID_INVALID;
    if((cOCTMEDIA_FSE_AUDIO_MAX_REMOTE + cOCTMEDIA_FSE_VIDEO_MAX_REMOTE) > fi_ulRemoteId)
    {
        if(cOCTMEDIA_FSE_REMOTE_ID_INVALID != m_aoRemote[fi_ulRemoteId].GetRemoteId())
        {
            ulRemoteId = fi_ulRemoteId;

            /* Set Remote config parameters */
            m_aoRemote[fi_ulRemoteId].m_ulMediaTrackId     = fi_ptRemote->ulMediaTrackId;
            m_aoRemote[fi_ulRemoteId].m_hTerm.aulHandle[0] = fi_ptRemote->hTerm.aulHandle[0];
            m_aoRemote[fi_ulRemoteId].m_hTerm.aulHandle[1] = fi_ptRemote->hTerm.aulHandle[1];
            m_aoRemote[fi_ulRemoteId].m_hTerm.aulHandle[2] = fi_ptRemote->hTerm.aulHandle[2];
            m_aoRemote[fi_ulRemoteId].m_ulDestFifoId       = fi_ptRemote->ulDestFifoId;
            m_aoRemote[fi_ulRemoteId].m_hPktApiCnct        = fi_ptRemote->hPktApiCnct;

			/* Log message */
			m_aoRemote[ulRemoteId].GetLog(eLOG_MSO_API_CMD_MODIFY_REMOTE) 
				<< "MSO type: Generic | Index: " << m_aoRemote[ulRemoteId].m_poParentMso->GetMsoArrayIdx() << endl
				<< "\tRemote ID: 0x" << hex << m_aoRemote[ulRemoteId].GetRemoteId()
				<< " | Track type: 0x" << hex << m_aoRemote[ulRemoteId].m_ulMediaTrackType
				<< " | Modify remote" << endl;
			m_aoRemote[ulRemoteId].ReleaseLog(eLOG_MSO_API_CMD_MODIFY_REMOTE);
        }
    }

    return ulRemoteId;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       InfoRemote
*                   
*   Description:    Info on a Remote child.
*
*   Return:         Remote ID
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_REMOTE_ID CMediaStream::InfoRemote(
    tOCTMEDIA_FSE_REMOTE_ID   fi_ulRemoteId,
    tOCTMEDIA_FSE_REMOTE    * fo_ptRemote)
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );

    tOCTMEDIA_FSE_REMOTE_ID ulRemoteId = cOCTMEDIA_FSE_REMOTE_ID_INVALID;
    if((cOCTMEDIA_FSE_AUDIO_MAX_REMOTE + cOCTMEDIA_FSE_VIDEO_MAX_REMOTE) > fi_ulRemoteId)
    {
        if(cOCTMEDIA_FSE_REMOTE_ID_INVALID != m_aoRemote[fi_ulRemoteId].GetRemoteId())
        {
            ulRemoteId = fi_ulRemoteId;

            /* Get Remote config parameters */
            fo_ptRemote->ulMediaTrackType   = m_aoRemote[fi_ulRemoteId].m_ulMediaTrackType;
            fo_ptRemote->ulMediaTrackId     = m_aoRemote[fi_ulRemoteId].m_ulMediaTrackId;
            fo_ptRemote->hTerm.aulHandle[0] = m_aoRemote[fi_ulRemoteId].m_hTerm.aulHandle[0];
            fo_ptRemote->hTerm.aulHandle[1] = m_aoRemote[fi_ulRemoteId].m_hTerm.aulHandle[1];
            fo_ptRemote->hTerm.aulHandle[2] = m_aoRemote[fi_ulRemoteId].m_hTerm.aulHandle[2];
            fo_ptRemote->ulDestFifoId       = m_aoRemote[fi_ulRemoteId].m_ulDestFifoId;
            fo_ptRemote->hPktApiCnct        = m_aoRemote[fi_ulRemoteId].m_hPktApiCnct;
            fo_ptRemote->ulWidth 			= m_aoRemote[fi_ulRemoteId].m_ulWidth;
            fo_ptRemote->ulHeight			= m_aoRemote[fi_ulRemoteId].m_ulHeight;
            fo_ptRemote->ulRate2x			= m_aoRemote[fi_ulRemoteId].m_ulRatePerSecond2x;
			/* Log message */
			m_aoRemote[ulRemoteId].GetLog(eLOG_MSO_API_CMD_INFO_REMOTE) 
				<< "MSO type: Generic | Index: " << m_aoRemote[ulRemoteId].m_poParentMso->GetMsoArrayIdx() << endl
				<< "\tRemote ID: 0x" << hex << m_aoRemote[ulRemoteId].GetRemoteId()
				<< " | Track type: 0x" << hex << m_aoRemote[ulRemoteId].m_ulMediaTrackType
				<< " | Info remote" << endl;
			m_aoRemote[ulRemoteId].ReleaseLog(eLOG_MSO_API_CMD_INFO_REMOTE);
        }
    }

    return ulRemoteId;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       GetRemote
*                   
*   Description:    Get a Remote child.
*
*   Return:         Remote child pointer (NULL when invalid)
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMediaStreamRemote* CMediaStream::GetRemote(
    tOCTMEDIA_FSE_TRACK_TYPE_ENUM fi_eTrackType,
    tOCT_UINT32                   fi_ulRemoteIdx)
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );

    CMediaStreamRemote * ptRemote = NULL;

    /* Update input video remote index */
    if(cOCTMEDIA_FSE_TRACK_TYPE_ENUM_VIDEO == fi_eTrackType)
    {
        fi_ulRemoteIdx += cOCTMEDIA_FSE_AUDIO_MAX_REMOTE;
    }

    /* Get Remote pointer */
    if((cOCTMEDIA_FSE_AUDIO_MAX_REMOTE + cOCTMEDIA_FSE_VIDEO_MAX_REMOTE) > fi_ulRemoteIdx)
    {
        if(cOCTMEDIA_FSE_TRACK_TYPE_ENUM_INVALID != m_aoRemote[fi_ulRemoteIdx].m_ulMediaTrackType)
        {
            ptRemote = &m_aoRemote[fi_ulRemoteIdx];

            if( ptRemote->GetRemoteId() ==  cOCTMEDIA_FSE_REMOTE_ID_INVALID )
                ptRemote = NULL;
            else
                ptRemote = ptRemote;
        }

    }
    return ptRemote;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       GetNbValidRemote
*                   
*   Description:    Return the number of valid remote
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMediaStream::GetNbValidRemote()
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );

	tOCT_UINT32 ulNbValidRemote = 0;
	
	/* Set log service */
    for(unsigned long ulRemoteIdx = 0; ulRemoteIdx < (cOCTMEDIA_FSE_AUDIO_MAX_REMOTE + cOCTMEDIA_FSE_VIDEO_MAX_REMOTE); ulRemoteIdx++)
    {
		if(m_aoRemote[ulRemoteIdx].GetRemoteId() != cOCTMEDIA_FSE_REMOTE_ID_INVALID)
		{
			ulNbValidRemote += 1;
		}
    }
    return ulNbValidRemote;
}
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       InitAllRemoteWithLogService
*                   
*   Description:    Initialize all Remote childs with the log service.
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStream::InitAllRemoteWithLogService()
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_OBJECT_MAGIC_NUMBER );
	/* Set log service */
    for(unsigned long ulRemoteIdx = 0; ulRemoteIdx < (cOCTMEDIA_FSE_AUDIO_MAX_REMOTE + cOCTMEDIA_FSE_VIDEO_MAX_REMOTE); ulRemoteIdx++)
    {
		m_aoRemote[ulRemoteIdx].SetLogOutput(this->GetLogOutput());
		m_aoRemote[ulRemoteIdx].SetLogMask(this->GetLogMask());
    }
}
